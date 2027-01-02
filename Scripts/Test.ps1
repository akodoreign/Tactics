# Runs the automation tests without a window. Fails if any test fails or if none ran.
# -Filter FiveBells.Chapters.OnEveryDifficulty -Extra '-BalanceOnly=Side16 -BalanceRuns=200' looks closely at one battle.
param([string]$Filter = 'FiveBells', [string]$Extra = '')
. "$PSScriptRoot\Common.ps1"
$Report = Join-Path (Split-Path $Project) 'Saved\TestReport'
Remove-Item "$Report\index.json" -ErrorAction SilentlyContinue
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project "-ExecCmds=Automation RunTests $Filter;Quit" "-ReportExportPath=$Report" -unattended -nopause -nosplash -nullrhi -nosound -stdout @($Extra -split " " | Where-Object { $_ }) | Out-Null
if (-not (Test-Path "$Report\index.json")) { Write-Output 'No test report was written. See Saved\Logs\FiveBells.log.'; exit 1 }
$Result = Get-Content "$Report\index.json" -Raw | ConvertFrom-Json
foreach ($Test in $Result.tests) {
    Write-Output ("{0,-8} {1}" -f $Test.state, $Test.fullTestPath)
    foreach ($Entry in $Test.entries) {
        if ($Entry.event.type -ne 'Info' -or $Entry.event.message -like 'Balance:*') { Write-Output "           $($Entry.event.type): $($Entry.event.message)" }
    }
}
$Passed = $Result.succeeded + $Result.succeededWithWarnings
Write-Output "$Passed passed, $($Result.failed) failed"
if ($Result.failed -gt 0 -or $Passed -eq 0) { exit 1 }
exit 0
