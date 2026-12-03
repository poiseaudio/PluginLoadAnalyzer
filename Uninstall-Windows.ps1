param([switch]$Elevated)
$ErrorActionPreference = 'Stop'
$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$admin = ([Security.Principal.WindowsPrincipal]$identity).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) {
    $argumentList = '-NoProfile -ExecutionPolicy Bypass -File "{0}" -Elevated' -f $PSCommandPath
    $child = Start-Process -FilePath 'powershell.exe' -ArgumentList $argumentList -Verb RunAs -Wait -PassThru
    exit $child.ExitCode
}
$target = Join-Path ([Environment]::GetFolderPath('ProgramFiles')) 'Poise Audio\Plugin Load Analyzer'
$running = Get-Process -Name 'Poise Plugin Load Analyzer','PoiseScanWorker' -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -and ([IO.Path]::GetDirectoryName($_.Path) -eq $target) }
if ($running) { throw 'Quit Plugin Load Analyzer before uninstalling.' }
$shortcut = Join-Path ([Environment]::GetFolderPath('CommonPrograms')) 'Poise Audio\Poise Plugin Load Analyzer.lnk'
if (Test-Path -LiteralPath $shortcut) { Remove-Item -LiteralPath $shortcut -Force }
$key = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\PoisePluginLoadAnalyzer'
if (Test-Path -LiteralPath $key) { Remove-Item -LiteralPath $key -Recurse -Force }
if (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target -Recurse -Force }
Write-Host 'Removed Plugin Load Analyzer for all users. Per-user data and installed plugins are retained.'
