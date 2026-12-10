# Build the voice-only MicroSIP 3.23.7 baseline on Visual Studio 2022.
param(
    [string]$BuildRoot = (Join-Path ([IO.Path]::GetTempPath()) 'microsip-build'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\out'),
    [switch]$MultiLine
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
$vs = Invoke-Checked $vswhere @('-latest', '-products', '*', '-version', '[17.0,18.0)', '-requires', 'Microsoft.VisualStudio.Component.VC.ATLMFC', '-property', 'installationPath')
if (!$vs) { throw 'Visual Studio 2022 with C++, ATL and MFC is required.' }
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'
$sdk = Get-ChildItem -LiteralPath (Join-Path $programFiles 'Windows Kits\10\Include') -Directory |
    Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'um\Windows.h') } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (!$sdk) { throw 'A Windows SDK is required.' }
Write-Host "Visual Studio: $vs; Windows SDK: $($sdk.Name)"

New-Item -ItemType Directory -Force -Path $BuildRoot, $OutputDirectory | Out-Null
$BuildRoot = (Resolve-Path -LiteralPath $BuildRoot).Path
$OutputDirectory = (Resolve-Path -LiteralPath $OutputDirectory).Path
$pj = Join-Path $BuildRoot 'pjproject'
$vcpkg = Join-Path $BuildRoot 'vcpkg'
$source = (Resolve-Path (Join-Path $PSScriptRoot '..\vendor\microsip')).Path
$dependencies = Join-Path $vcpkg 'installed\x86-windows-static'
if (!(Test-Path -LiteralPath (Join-Path $source 'microsip.vcxproj') -PathType Leaf)) {
    throw 'Vendored MicroSIP source is missing or incomplete.'
}

Write-Host 'Verifying upstream MicroSIP source'
Get-PinnedGitSource 'https://github.com/pjsip/pjproject.git' '90430876c76170353b501b1e28e22a2038ec9159' $pj
$artifactName = 'MicroSIP-3.23.7-voice-baseline'
if ($MultiLine) {
    $patch = (Resolve-Path (Join-Path $PSScriptRoot '..\patches\multiline.patch')).Path
    $repository = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
    & $gitExe @('-C', $repository, 'apply', '--ignore-space-change', '--directory=vendor/microsip', '--check', $patch)
    if ($LASTEXITCODE -eq 0) {
        Invoke-Checked $gitExe @('-C', $repository, 'apply', '--ignore-space-change', '--directory=vendor/microsip', $patch)
    }
    else {
        & $gitExe @('-C', $repository, 'apply', '--ignore-space-change', '--directory=vendor/microsip', '--reverse', '--check', $patch)
        if ($LASTEXITCODE -ne 0) { throw 'Vendored MicroSIP source is neither clean nor already patched.' }
    }
    $artifactName = 'MicroSIP-MultiLine'
}
Get-PinnedGitSource 'https://github.com/microsoft/vcpkg.git' '2750401336fb7c95f6619657a46a7e798661341c' $vcpkg

Write-Host 'Building static codec, TLS and database dependencies'

$triplets = Join-Path $BuildRoot 'triplets'
New-Item -ItemType Directory -Force -Path $triplets | Out-Null
@'
set(VCPKG_TARGET_ARCHITECTURE x86)
set(VCPKG_CRT_LINKAGE static)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_BUILD_TYPE release)
'@ | Set-Content -LiteralPath "$triplets\x86-windows-static.cmake" -Encoding ascii

if (!(Test-Path -LiteralPath "$vcpkg\vcpkg.exe")) {
    Invoke-Checked "$vcpkg\bootstrap-vcpkg.bat" @('-disableMetrics')
}
Invoke-Checked "$vcpkg\vcpkg.exe" @('install', 'opus:x86-windows-static', 'openssl:x86-windows-static', 'sqlitecpp:x86-windows-static', "--overlay-triplets=$triplets", '--disable-metrics')

Write-Host 'Building PJSIP'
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
$props = Join-Path $BuildRoot 'ci-dependency-paths.props'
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
$buildOptions = @('/m:4', '/p:Platform=Win32', '/p:PlatformToolset=v143', '/p:BuildToolset=v143',
    "/p:PlatformVersion=$($sdk.Name)", "/p:WindowsTargetPlatformVersion=$($sdk.Name)", '/v:minimal', '/nologo')
Invoke-Checked $msbuild (@($aggregateFile, '/p:Configuration=Release-Static', "/p:ForceImportBeforeCppTargets=$props", "/p:DependencyDir=$dependencies") + $buildOptions)

Write-Host "Building $artifactName"
$const = Join-Path $source 'const.h'
$utf8 = [Text.UTF8Encoding]::new($false, $true)
$constantText = [IO.File]::ReadAllText($const, $utf8)
$voiceConstants = $constantText -replace '(?m)^#define _GLOBAL_VIDEO[ \t]*(?=\r?$)', '// Video disabled for the Windows voice baseline.'
if ($voiceConstants -eq $constantText) { throw 'The upstream video setting was not found.' }
[IO.File]::WriteAllText($const, $voiceConstants, $utf8)

$projectFile = Join-Path $source 'microsip.vcxproj'
[xml]$project = Get-Content -LiteralPath $projectFile -Raw
$release = $project.Project.ItemDefinitionGroup | Where-Object Condition -eq '''$(Configuration)|$(Platform)''==''Release|Win32'''
if (!$release) { throw 'The upstream Win32 Release configuration was not found.' }
$oldWinRt = 'c:\Program Files (x86)\Windows Kits\10\Include\10.0.19041.0\winrt;'
$release.ClCompile.AdditionalIncludeDirectories = $release.ClCompile.AdditionalIncludeDirectories.Replace($oldWinRt, "$($sdk.FullName)\winrt;$dependencies\include;")
$release.Link.AdditionalLibraryDirectories = "$dependencies\lib;" + $release.Link.AdditionalLibraryDirectories
$release.Link.AdditionalDependencies = 'opus.lib;libssl.lib;libcrypto.lib;Wtsapi32.lib;winmm.lib;ws2_32.lib;ole32.lib;uuid.lib;crypt32.lib;bcrypt.lib;secur32.lib;iphlpapi.lib;strmiids.lib;dmoguids.lib;wmcodecdspuuid.lib;msdmo.lib;%(AdditionalDependencies)'
$project.Save($projectFile)
Invoke-Checked $msbuild (@($projectFile, '/p:Configuration=Release', "/p:OutDir=$OutputDirectory\") + $buildOptions)
$exe = Join-Path $OutputDirectory 'microsip.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Application build did not produce $exe." }
Rename-Item -LiteralPath $exe -NewName "$artifactName.exe" -Force
$artifact = Join-Path $OutputDirectory "$artifactName.exe"
$hash = (Get-FileHash -LiteralPath $artifact -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  $(Split-Path -Leaf $artifact)" | Set-Content -LiteralPath (Join-Path $OutputDirectory 'SHA256SUMS.txt') -Encoding ascii
