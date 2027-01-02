# The full check: build, then the rules tests and a scripted play-through side by side.
. "$PSScriptRoot\Common.ps1"
$Root = Split-Path $Project
# Several working copies may be checked on one computer. They take turns, so memory and timing stay sound.
$Turn = New-Object System.Threading.Mutex($false, 'FiveBellsCheck')
try { [void]$Turn.WaitOne() } catch [System.Threading.AbandonedMutexException] { }
powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\Build.ps1" | Select-String -Pattern 'error|warning C|Result:' | Select-Object -First 30 | ForEach-Object { $_.Line }
if ($LASTEXITCODE -ne 0) { exit 1 }
$Shots = Join-Path $Root 'Saved\Shots'
Remove-Item "$Shots\*.png" -ErrorAction SilentlyContinue
$Tour = Start-Job { powershell -NoProfile -ExecutionPolicy Bypass -File $using:PSScriptRoot\Play.ps1 -Shots $using:Shots -Seed 7; $LASTEXITCODE }
powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\Test.ps1"
$TestExit = $LASTEXITCODE
$TourExit = Receive-Job $Tour -Wait | Select-Object -Last 1
$Log = Get-ChildItem "$Root\Saved\Logs\FiveBells*.log" | Where-Object { Select-String -Path $_ -Pattern 'AutoShot' -Quiet } | Sort-Object LastWriteTime | Select-Object -Last 1
$Lines = @(Select-String -Path $Log.FullName -Pattern 'LogFiveBells|Fatal error|Ensure condition' | ForEach-Object { $_.Line -replace '^\[[^\]]*\]\[[^\]]*\]', '' })
$Lines
$Taken = (Get-ChildItem "$Shots\*.png").Count
Write-Output "tests exit $TestExit, play-through exit $TourExit, $Taken of 100 screenshots"
if ($TestExit -ne 0 -or $TourExit -ne 0 -or $Taken -ne 100 -or ($Lines -match 'FAILED|Error|Fatal|Ensure')) { exit 1 }
exit 0
