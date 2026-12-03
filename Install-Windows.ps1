param([switch]$Elevated)
$ErrorActionPreference = 'Stop'
$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$admin = ([Security.Principal.WindowsPrincipal]$identity).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) {
    $argumentList = '-NoProfile -ExecutionPolicy Bypass -File "{0}" -Elevated' -f $PSCommandPath
    $child = Start-Process -FilePath 'powershell.exe' -ArgumentList $argumentList -Verb RunAs -Wait -PassThru
    exit $child.ExitCode
}
$source = Join-Path $PSScriptRoot 'Windows'
$exe = Join-Path $source 'Poise Plugin Load Analyzer.exe'
$worker = Join-Path $source 'PoiseScanWorker.exe'
if (-not (Test-Path -LiteralPath $exe) -or -not (Test-Path -LiteralPath $worker)) {
    throw 'Extract the complete package, including its Windows folder, before installing.'
}
$target = Join-Path ([Environment]::GetFolderPath('ProgramFiles')) 'Poise Audio\Plugin Load Analyzer'
$running = Get-Process -Name 'Poise Plugin Load Analyzer','PoiseScanWorker' -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -and ([IO.Path]::GetDirectoryName($_.Path) -eq $target) }
if ($running) { throw 'Quit Plugin Load Analyzer before installing this update.' }
New-Item -ItemType Directory -Path $target -Force | Out-Null
Copy-Item -LiteralPath $exe,$worker -Destination $target -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'LICENSE'),(Join-Path $PSScriptRoot 'THIRD-PARTY-NOTICES.md'),(Join-Path $PSScriptRoot 'Uninstall-Windows.ps1') -Destination $target -Force
Copy-Item -LiteralPath (Join-Path $source 'Licenses') -Destination $target -Recurse -Force
& icacls.exe $target /grant '*S-1-5-32-545:(OI)(CI)RX' /T /Q | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'Could not grant all users permission to run the application.' }
$sharedMenu = Join-Path ([Environment]::GetFolderPath('CommonPrograms')) 'Poise Audio'
New-Item -ItemType Directory -Path $sharedMenu -Force | Out-Null
$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut((Join-Path $sharedMenu 'Poise Plugin Load Analyzer.lnk'))
$shortcut.TargetPath = Join-Path $target 'Poise Plugin Load Analyzer.exe'
$shortcut.WorkingDirectory = $target
$shortcut.IconLocation = $shortcut.TargetPath
$shortcut.Save()
$key = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\PoisePluginLoadAnalyzer'
New-Item -Path $key -Force | Out-Null
$uninstall = 'powershell.exe -NoProfile -ExecutionPolicy Bypass -File "{0}"' -f (Join-Path $target 'Uninstall-Windows.ps1')
@{ DisplayName='Poise Plugin Load Analyzer'; DisplayVersion='1.2.4'; Publisher='Poise Audio';
   InstallLocation=$target; DisplayIcon=$shortcut.TargetPath; UninstallString=$uninstall } |
    ForEach-Object { foreach ($item in $_.GetEnumerator()) { New-ItemProperty -Path $key -Name $item.Key -Value $item.Value -PropertyType String -Force | Out-Null } }
New-ItemProperty -Path $key -Name NoModify -Value 1 -PropertyType DWord -Force | Out-Null
New-ItemProperty -Path $key -Name NoRepair -Value 1 -PropertyType DWord -Force | Out-Null
Write-Host "Installed for all users: $target"
