param(
    [string]$BuildRoot = (Join-Path ([IO.Path]::GetTempPath()) 'microsip-qt-build'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\out-qt'),
    [string]$QtRoot = 'C:\Qt\6.8.3\msvc2022_64'
)
$ErrorActionPreference = 'Stop'

function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program exited with code $LASTEXITCODE." }
}

$gitCommand = Get-Command git.exe -ErrorAction SilentlyContinue
$gitExe = if ($gitCommand) { $gitCommand.Source } else { 'C:\Program Files\Git\cmd\git.exe' }
if (!(Test-Path -LiteralPath $gitExe -PathType Leaf)) { throw 'Git is required.' }

function Get-PinnedGitSource([string]$Url, [string]$Revision, [string]$Destination) {
    if (!(Test-Path -LiteralPath $Destination)) {
        Invoke-Checked $gitExe @('init', $Destination)
        Invoke-Checked $gitExe @('-C', $Destination, 'fetch', '--depth=1', $Url, $Revision)
        Invoke-Checked $gitExe @('-C', $Destination, 'checkout', '--detach', 'FETCH_HEAD')
    }
    $actual = Invoke-Checked $gitExe @('-C', $Destination, 'rev-parse', 'HEAD')
    if ($actual -ne $Revision) { throw "Unexpected Git revision in $Destination." }
}

$programFiles = [Environment]::GetFolderPath('ProgramFilesX86')
$vswhere = Join-Path $programFiles 'Microsoft Visual Studio\Installer\vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio 2022 is required.' }
$vs = Invoke-Checked $vswhere @('-latest', '-products', '*', '-version', '[17.0,18.0)', '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath')
if (!$vs) { throw 'Visual Studio 2022 with C++ is required.' }
$env:VCINSTALLDIR = "$vs\"
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'
$sdk = Get-ChildItem -LiteralPath (Join-Path $programFiles 'Windows Kits\10\Include') -Directory |
    Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'um\Windows.h') } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (!$sdk) { throw 'A Windows SDK is required.' }

$cmake = 'C:\Program Files\CMake\bin\cmake.exe'
if (!(Test-Path -LiteralPath $cmake -PathType Leaf)) { throw 'CMake is required.' }
$windeployqt = Join-Path $QtRoot 'bin\windeployqt.exe'
if (!(Test-Path -LiteralPath $windeployqt -PathType Leaf)) { throw "Qt 6.8.3 is required at $QtRoot." }

New-Item -ItemType Directory -Force -Path $BuildRoot, $OutputDirectory | Out-Null
$BuildRoot = (Resolve-Path -LiteralPath $BuildRoot).Path
$OutputDirectory = (Resolve-Path -LiteralPath $OutputDirectory).Path
$pj = Join-Path $BuildRoot 'pjproject'
$vcpkg = Join-Path $BuildRoot 'vcpkg'
$dependencies = Join-Path $vcpkg 'installed\x64-windows-static'

Get-PinnedGitSource 'https://github.com/pjsip/pjproject.git' '90430876c76170353b501b1e28e22a2038ec9159' $pj
Get-PinnedGitSource 'https://github.com/microsoft/vcpkg.git' '2750401336fb7c95f6619657a46a7e798661341c' $vcpkg

Write-Host 'Building PJSIP x64 static dependencies'
$triplets = Join-Path $BuildRoot 'triplets'
New-Item -ItemType Directory -Force -Path $triplets | Out-Null
@'
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE static)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_BUILD_TYPE release)
'@ | Set-Content -LiteralPath "$triplets\x64-windows-static.cmake" -Encoding ascii

if (!(Test-Path -LiteralPath "$vcpkg\vcpkg.exe")) {
    Invoke-Checked "$vcpkg\bootstrap-vcpkg.bat" @('-disableMetrics')
}
Invoke-Checked "$vcpkg\vcpkg.exe" @('install', 'opus:x64-windows-static', 'openssl:x64-windows-static', 'sqlitecpp:x64-windows-static', "--overlay-triplets=$triplets", '--disable-metrics')

@'
#pragma once
#define PJMEDIA_HAS_VIDEO 0
#define PJMEDIA_HAS_OPUS_CODEC 1
#define PJMEDIA_HAS_WEBRTC_AEC 1
#define PJ_HAS_SSL_SOCK 1
#define PJMEDIA_HAS_SRTP 1
#define PJMEDIA_SRTP_HAS_DTLS 1
#define PJMEDIA_AUDIO_DEV_HAS_WMME 1
#define PJMEDIA_AUDIO_DEV_HAS_WASAPI 0
'@ | Set-Content -LiteralPath "$pj\pjlib\include\pj\config_site.h" -Encoding ascii

$aggregateFile = Join-Path $pj 'pjsip-apps\build\libpjproject.vcxproj'
[xml]$aggregate = Get-Content -LiteralPath $aggregateFile -Raw
$unusedCodec = $aggregate.SelectSingleNode("//*[local-name()='ProjectReference' and contains(@Include, '\g7221\')]")
if ($unusedCodec) {
    [void]$unusedCodec.ParentNode.RemoveChild($unusedCodec)
    $aggregate.Save($aggregateFile)
}

$props = Join-Path $BuildRoot 'qt-dependency-paths.props'
@'
<Project xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemDefinitionGroup>
    <ClCompile><AdditionalIncludeDirectories>$(DependencyDir)\include;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories></ClCompile>
    <Lib><AdditionalLibraryDirectories>$(DependencyDir)\lib;%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories></Lib>
    <Link><AdditionalLibraryDirectories>$(DependencyDir)\lib;%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories></Link>
  </ItemDefinitionGroup>
</Project>
'@ | Set-Content -LiteralPath $props -Encoding ascii

$env:INCLUDE = "$dependencies\include;$env:INCLUDE"
$env:LIB = "$dependencies\lib;$env:LIB"
$buildOptions = @('/m:4', '/p:Platform=x64', '/p:PlatformToolset=v143', '/p:BuildToolset=v143',
    "/p:PlatformVersion=$($sdk.Name)", "/p:WindowsTargetPlatformVersion=$($sdk.Name)", '/v:minimal', '/nologo')
Invoke-Checked $msbuild (@($aggregateFile, '/p:Configuration=Release-Static', "/p:ForceImportBeforeCppTargets=$props", "/p:DependencyDir=$dependencies") + $buildOptions)

Write-Host 'Building MicroSIP Universal Qt application'
$qtBuild = Join-Path $BuildRoot 'qt-build'
$repository = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$qtSource = Join-Path $repository 'qt'
$qtCmake = Join-Path $QtRoot 'lib\cmake\Qt6'
Invoke-Checked $cmake @('-S', $qtSource, '-B', $qtBuild, '-G', 'Visual Studio 17 2022', '-A', 'x64',
    "-DQt6_DIR=$qtCmake", "-DPJSIP_ROOT=$pj", "-DPJSIP_DEPENDENCY_DIR=$dependencies")
Invoke-Checked $cmake @('--build', $qtBuild, '--config', 'Release', '--parallel')

$exe = Join-Path $qtBuild 'bin\Release\MicroSIPUniversal.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Qt build did not produce $exe." }
Invoke-Checked $windeployqt @('--release', '--compiler-runtime', "--dir=$OutputDirectory", $exe)
Copy-Item -LiteralPath $exe -Destination $OutputDirectory -Force
$msvcRoot = Get-ChildItem -LiteralPath (Join-Path $vs 'VC\Tools\MSVC') -Directory |
    Sort-Object Name -Descending | Select-Object -First 1
if (!$msvcRoot) { throw 'Visual C++ runtime files were not found.' }
$runtimeDirectory = Join-Path $msvcRoot.FullName 'bin\Hostx64\x64'
$runtimeFiles = Get-ChildItem -LiteralPath $runtimeDirectory -File |
    Where-Object Name -Match '^(msvcp140|vcruntime140).*\.dll$'
if (!$runtimeFiles) { throw 'Visual C++ runtime DLLs were not found.' }
Copy-Item -LiteralPath $runtimeFiles.FullName -Destination $OutputDirectory -Force
$artifact = Join-Path $OutputDirectory 'MicroSIPUniversal.exe'
$hash = (Get-FileHash -LiteralPath $artifact -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  MicroSIPUniversal.exe" | Set-Content -LiteralPath (Join-Path $OutputDirectory 'SHA256SUMS.txt') -Encoding ascii
