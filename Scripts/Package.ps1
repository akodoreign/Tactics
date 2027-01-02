# Builds a Windows version that runs without the editor into Packaged\Windows, then starts it and checks it.
# It only writes to this folder. It uploads nothing. -Config Development keeps the log, -CheckOnly skips the build.
param([ValidateSet('Shipping', 'Development')][string]$Config = 'Shipping', [switch]$CheckOnly)
. "$PSScriptRoot\Common.ps1"
$Root = Split-Path $Project
$Out = Join-Path $Root 'Packaged'
# The same queue as Check.ps1: working copies on one computer take turns.
$Turn = New-Object System.Threading.Mutex($false, 'FiveBellsCheck')
try { [void]$Turn.WaitOne() } catch [System.Threading.AbandonedMutexException] { }

if (-not $CheckOnly) {
    if (Test-Path "$Out\Windows") { Remove-Item -Recurse -Force "$Out\Windows" -Confirm:$false }
    New-Item -ItemType Directory -Force $Out | Out-Null
    & "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Project" -platform=Win64 "-clientconfig=$Config" -build -cook -stage -pak -prereqs -nodebuginfo -archive "-archivedirectory=$Out" -nop4 -utf8output -unattended > "$Out\Package.log"
    if ($LASTEXITCODE -ne 0) {
        Select-String -Path "$Out\Package.log" -Pattern 'error|failed' | Select-Object -First 20 | ForEach-Object { $_.Line }
        Write-Output "Packaging failed. See $Out\Package.log"
        exit 1
    }
    # The small program that starts the game carries the name players know. The rest keeps its own.
    Rename-Item "$Out\Windows\FiveBells.exe" 'FiveRings.exe'
}
$Exe = "$Out\Windows\FiveRings.exe"
if (-not (Test-Path $Exe)) { Write-Output "$Exe is missing"; exit 1 }
$Size = (Get-ChildItem "$Out\Windows" -Recurse -File | Measure-Object Length -Sum).Sum / 1MB
Write-Output ("{0} build, {1:N0} MB" -f $Config, $Size)

# Everything the check writes, saves included, goes to a folder of its own. Volume 1 of 10 keeps it quiet.
$User = "$Out\Check"
if (Test-Path $User) { Remove-Item -Recurse -Force $User -Confirm:$false }
New-Item -ItemType Directory -Force "$User\Saved" | Out-Null
[IO.File]::WriteAllText("$User\Saved\Settings.json", '{"master_volume": 1, "music_volume": 10, "effects_volume": 10}')
$Failed = $false
foreach ($Run in 'first', 'second', 'every') {
    $Result = "$User\$Run.txt"
    $Arguments = @("`"-UserDir=$User`"", "`"-ReleaseCheck=$Result`"", '-RenderOffScreen', '-windowed', '-ResX=1600', '-ResY=900', '-unattended')
    $Most = 5
    if ($Run -eq 'every') {
        # Every chapter and side road, played by itself. In a folder of its own, for a game without a save.
        New-Item -ItemType Directory -Force "$User\Every\Saved" | Out-Null
        Copy-Item "$User\Saved\Settings.json" "$User\Every\Saved\Settings.json"
        $Arguments = @("`"-UserDir=$User\Every`"", '-EveryBattle') + $Arguments[1..($Arguments.Count - 1)]
        $Most = 25
    }
    $Game = Start-Process $Exe $Arguments -PassThru
    if (-not $Game.WaitForExit($Most * 60000)) {
        taskkill /PID $Game.Id /T /F | Out-Null
        Write-Output "The $Run run did not finish in $Most minutes and was stopped."
        $Failed = $true
    }
    Write-Output "--- $Run run, exit $($Game.ExitCode)"
    $Lines = @(if (Test-Path $Result) { Get-Content $Result })
    $Lines
    if ($Lines -match '^FAILED' -or -not ($Lines -match '^ok\s+done') -or $Game.ExitCode -ne 0) { $Failed = $true }
}
if ($Failed) { Write-Output 'The packaged game has a problem.'; exit 1 }
Write-Output 'The packaged game works.'
exit 0
