# Lets the simulated players loose on the whole campaign, one at a time, and sums up what they wrote down.
# -Runs campaigns for each player and difficulty. -Who one of Acorn, Scamper, Forager, Hoarder, OldGrey, or all.
# -Sweep 5 -From 3 plays only Harsh, with foes 3, 4, 5, 6 and 7 levels stronger, to find what each chapter needs.
# Raw data: Saved\Squirrels\*.csv. Build first.
param([int]$Runs = 10, [int]$Sweep = 0, [int]$From = 0, [string[]]$Who = @('Acorn', 'Scamper', 'Forager', 'Hoarder', 'OldGrey'))
. "$PSScriptRoot\Common.ps1"
$Root = Split-Path $Project
$Turn = New-Object System.Threading.Mutex($false, 'FiveBellsCheck')
try { [void]$Turn.WaitOne() } catch [System.Threading.AbandonedMutexException] { }
$Who = $Who -split ',' # called with -File, a list arrives as one string
foreach ($Name in $Who) {
    $Clock = [Diagnostics.Stopwatch]::StartNew()
    $Report = Join-Path $Root "Saved\Squirrels\report-$Name"
    Remove-Item "$Report\index.json" -ErrorAction SilentlyContinue
    & "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project "-ExecCmds=Automation RunTests Squirrels.$Name;Quit" "-ReportExportPath=$Report" "-SquirrelRuns=$Runs" "-SquirrelSweep=$Sweep" "-SquirrelFrom=$From" -unattended -nopause -nosplash -nullrhi -nosound | Out-Null
    $Result = if (Test-Path "$Report\index.json") { Get-Content "$Report\index.json" -Raw | ConvertFrom-Json }
    if (-not $Result -or $Result.succeeded + $Result.succeededWithWarnings -ne 1) { Write-Output "$Name did not finish. See Saved\Logs."; exit 1 }
    Write-Output ("{0} is done after {1:N0} s" -f $Name, $Clock.Elapsed.TotalSeconds)
}
$Folder = if ($Sweep) { "$Root\Saved\Squirrels\Sweep" } else { "$Root\Saved\Squirrels" }
$Battles = Get-ChildItem "$Folder\*-battles.csv" | ForEach-Object { Import-Csv $_.FullName }
foreach ($Level in $Battles.difficulty | Select-Object -Unique) {
    Write-Output "`n$Level, chapters won at the first try, in percent (and heroes forced out)"
    foreach ($Player in $Battles | Where-Object difficulty -eq $Level | Group-Object squirrel) {
        $Cells = $Player.Group | Where-Object try -eq 1 | Group-Object chapter | Sort-Object Name | ForEach-Object {
            '{0,3:N0} ({1:N1})' -f (100 * @($_.Group | Where-Object result -eq 'won').Count / $_.Count), ($_.Group | Measure-Object retreats -Average).Average
        }
        Write-Output ('{0,-10} {1}' -f $Player.Name, ($Cells -join '  '))
    }
}
exit 0
