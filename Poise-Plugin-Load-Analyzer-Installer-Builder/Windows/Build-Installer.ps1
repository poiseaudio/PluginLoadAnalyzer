param([string]$ProjectDir = $env:POISE_SOURCE_DIR, [switch]$Rebuild)
$ErrorActionPreference = 'Stop'
$builderDir = Split-Path -Parent $PSScriptRoot
if (-not $ProjectDir) { $ProjectDir = Split-Path -Parent $builderDir }
$ProjectDir = (Resolve-Path -LiteralPath $ProjectDir).ProviderPath
$cmakeFile = Join-Path $ProjectDir 'CMakeLists.txt'
if (-not (Test-Path -LiteralPath $cmakeFile)) {
    throw 'Put this builder folder inside the extracted 1.2.4 source folder, or pass -ProjectDir.'
}
$match = [regex]::Match((Get-Content -LiteralPath $cmakeFile -Raw), 'project\s*\(\s*PluginLoadAnalyzer\s+VERSION\s+(\d+\.\d+\.\d+)')
if (-not $match.Success) { throw 'Could not read the application version.' }
$version = $match.Groups[1].Value
$compiler = $null
$found = Get-Command makensis.exe -ErrorAction SilentlyContinue
if ($found) { $compiler = $found.Source }
foreach ($base in @(${env:ProgramFiles(x86)}, $env:ProgramFiles)) {
    if (-not $compiler -and $base) {
        $candidate = Join-Path $base 'NSIS\makensis.exe'
        if (Test-Path -LiteralPath $candidate) { $compiler = $candidate }
    }
}
if (-not $compiler) { throw 'Install NSIS 3 from https://nsis.sourceforge.io/Download, then run this builder again.' }
$payload = Join-Path $ProjectDir 'Windows'
if ($Rebuild -or -not (Test-Path -LiteralPath (Join-Path $payload 'Poise Plugin Load Analyzer.exe'))) {
    $env:POISE_NO_LAUNCH = '1'; $env:POISE_NO_PAUSE = '1'
    $buildCommand = Join-Path $ProjectDir 'Build-Windows.cmd'
    & $buildCommand
    if ($LASTEXITCODE -ne 0) { throw 'Application build failed.' }
    $payload = Join-Path $ProjectDir "dist\Poise-Plugin-Load-Analyzer-$version-Windows-x64"
}
foreach ($file in @('Poise Plugin Load Analyzer.exe', 'PoiseScanWorker.exe')) {
    if (-not (Test-Path -LiteralPath (Join-Path $payload $file))) { throw "Required file missing: $file" }
}
$binaryVersion = (Get-Item -LiteralPath (Join-Path $payload 'Poise Plugin Load Analyzer.exe')).VersionInfo.FileVersion
$actual = [version]$binaryVersion; $expected = [version]$version
if ($actual.Major -ne $expected.Major -or $actual.Minor -ne $expected.Minor -or $actual.Build -ne $expected.Build) {
    throw 'Windows executable version differs from source. Run this builder with -Rebuild.'
}
$output = Join-Path $ProjectDir 'dist\Installers'
if ($env:POISE_INSTALLER_OUTPUT) { $output = $env:POISE_INSTALLER_OUTPUT }
New-Item -ItemType Directory -Path $output -Force | Out-Null
$output = (Resolve-Path -LiteralPath $output).ProviderPath
$target = Join-Path $output "Poise-Plugin-Load-Analyzer-$version-Windows-x64-Setup.exe"
$script = Join-Path $PSScriptRoot 'Installer.nsi'
& $compiler '/V3' "/DPROJECT_DIR=$ProjectDir" "/DPAYLOAD_DIR=$payload" "/DAPP_VERSION=$version" "/DOUTPUT_FILE=$target" $script
if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $target)) { throw 'Installer compilation failed.' }
Write-Host "`nCreated installer:`n$target"
Write-Host 'The installer has not been run.'
