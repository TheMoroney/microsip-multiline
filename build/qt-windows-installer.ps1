param(
    [string]$InputDirectory = (Join-Path $PSScriptRoot '..\out-qt'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\dist')
)
$ErrorActionPreference = 'Stop'

$portable = Join-Path $PSScriptRoot '..\portable'
$script = Join-Path $PSScriptRoot '..\installer\qt-microsip.nsi'
$compiler = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'NSIS\makensis.exe'
if (!(Test-Path -LiteralPath $compiler -PathType Leaf)) {
    throw 'NSIS is required.'
}

New-Item -ItemType Directory -Force -Path $portable, $OutputDirectory | Out-Null
Remove-Item -LiteralPath $portable -Recurse -Force
New-Item -ItemType Directory -Force -Path $portable | Out-Null
Copy-Item -LiteralPath (Join-Path $InputDirectory '*') -Destination $portable -Recurse -Force

& $compiler /V3 /WX $script
if ($LASTEXITCODE -ne 0) {
    throw "NSIS failed with exit code $LASTEXITCODE."
}

$setup = Join-Path $OutputDirectory 'MicroSIPUniversal-Setup.exe'
if (!(Test-Path -LiteralPath $setup -PathType Leaf)) {
    throw 'The Windows installer was not created.'
}
$hash = (Get-FileHash -LiteralPath $setup -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  MicroSIPUniversal-Setup.exe" |
    Set-Content -LiteralPath (Join-Path $OutputDirectory 'SHA256SUMS.txt') -Encoding ascii
