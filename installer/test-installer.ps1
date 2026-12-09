param([Parameter(Mandatory)][string]$SetupPath, [Parameter(Mandatory)][string]$PayloadPath)

$ErrorActionPreference = 'Stop'
$setup = (Resolve-Path -LiteralPath $SetupPath).Path
$payload = (Resolve-Path -LiteralPath $PayloadPath).Path
$install = Join-Path $env:LOCALAPPDATA 'Programs\MicroSIP Multi-Line'
$app = Join-Path $install 'MicroSIP-MultiLine.exe'
$uninstall = Join-Path $install 'Uninstall.exe'
$profile = Join-Path $env:APPDATA 'MicroSIP Multi-Line\MicroSIP-MultiLine.ini'
$desktopPrograms = [Environment]::GetFolderPath('Programs')
$shortcut = Join-Path $desktopPrograms 'MicroSIP Multi-Line.lnk'
$appKey = 'HKCU:\Software\MicroSIP Multi-Line'
$uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\MicroSIP-MultiLine'

function Run-Setup([string]$Exe, [string]$Arguments) {
    $process = Start-Process -FilePath $Exe -ArgumentList $Arguments -Wait -PassThru
    if ($process.ExitCode -ne 0) {
        throw "Process exited with code $($process.ExitCode): $Exe"
    }
}

Run-Setup $setup '/S'
if ((Get-FileHash -LiteralPath $app -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $payload -Algorithm SHA256).Hash) {
    throw 'Installed executable differs from the verified portable executable.'
}
$registeredPath = (Get-Item -LiteralPath $appKey).GetValue('')
if ($registeredPath -ne $install) { throw "Incorrect application registration: $registeredPath" }
$uninstallEntry = Get-ItemProperty -LiteralPath $uninstallKey
if ($uninstallEntry.DisplayName -ne 'MicroSIP Multi-Line' -or $uninstallEntry.InstallLocation -ne $install) {
    throw 'Installed Apps entry is missing or incorrect.'
}
$shell = New-Object -ComObject WScript.Shell
if (!(Test-Path -LiteralPath $shortcut) -or $shell.CreateShortcut($shortcut).TargetPath -ne $app) {
    throw 'The Start menu shortcut does not point at the installed executable.'
}

$process = Start-Process -FilePath $app -ArgumentList '/minimized' -PassThru
try {
    $deadline = (Get-Date).AddSeconds(20)
    while (!(Test-Path -LiteralPath $profile)) {
        if ($process.HasExited -or (Get-Date) -gt $deadline) {
            throw 'The installed app did not create its separate settings file on launch.'
        }
        Start-Sleep -Milliseconds 250
    }
} finally {
    if (!$process.HasExited) {
        Stop-Process -Id $process.Id -Force
        $process.WaitForExit()
    }
}
$fixture = Join-Path (Split-Path -Parent $profile) 'installer-test-marker.txt'
Set-Content -LiteralPath $fixture -Value 'Disposable settings preservation test'
Run-Setup $setup '/S'
if (!(Test-Path -LiteralPath $profile) -or !(Test-Path -LiteralPath $fixture)) {
    throw 'Reinstall removed profile data.'
}

Run-Setup $uninstall '/S'
$deadline = (Get-Date).AddSeconds(15)
while ((Test-Path -LiteralPath $uninstall) -and (Get-Date) -lt $deadline) {
    Start-Sleep -Milliseconds 250
}
if ((Test-Path -LiteralPath $app) -or (Test-Path -LiteralPath $uninstall) -or
    (Test-Path -LiteralPath $shortcut) -or (Test-Path -LiteralPath $uninstallKey)) {
    throw 'Uninstall left the app, shortcut, or Installed Apps entry behind.'
}
if (!(Test-Path -LiteralPath $profile) -or !(Test-Path -LiteralPath $fixture)) {
    throw 'Uninstall removed profile data.'
}
Write-Host 'PASS: per-user install, exact executable, app launch, Start menu shortcut, reinstall and uninstall with profile retained.'
