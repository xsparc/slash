# Requires PowerShell 7, Python 3.11+, and a licensed Unreal Engine 5.8 install.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$EngineRoot, [string]$Python = 'python')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$engineRootPath = (Resolve-Path -LiteralPath $EngineRoot).Path
$version = Get-Content -LiteralPath (Join-Path $engineRootPath 'Engine/Build/Build.version') -Raw | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 8) {
    throw 'This verification profile requires Unreal Engine 5.8.'
}
$build = Join-Path $engineRootPath 'Engine/Build/BatchFiles/Build.bat'
$editor = Join-Path $engineRootPath 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$project = Join-Path $projectRoot 'Slash.uproject'
foreach ($target in @('SlashEditor', 'Slash')) {
    & $build $target Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -NoUBA
    if ($LASTEXITCODE -ne 0) { throw "$target build failed ($LASTEXITCODE)." }
}
# A new directory per execution prevents a stale passing report from satisfying a failed run.
$report = Join-Path $projectRoot ('Saved/Automation/' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $report | Out-Null
& $editor $project /Engine/Maps/Entry -unattended -nop4 -nosplash -NullRHI -NoSound -NoLiveCoding '-ExecCmds=Automation RunTests Slash.Actors' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$report" '-log=Automation.log'
if ($LASTEXITCODE -ne 0) { throw "Unreal automation process failed ($LASTEXITCODE)." }
& $Python (Join-Path $PSScriptRoot 'check_report.py') (Join-Path $report 'index.json')
if ($LASTEXITCODE -ne 0) { throw 'Unreal automation report failed verification.' }
Write-Output "Verified engine $($version.MajorVersion).$($version.MinorVersion).$($version.PatchVersion); report: $report"
