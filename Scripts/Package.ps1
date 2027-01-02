# Builds a Windows version that runs without the editor into Packaged\New, starts it there and checks it. Only if it works does it take the
# place of the game in Packaged\Windows, and never while that one is being played: then it waits, and -SwapOnly puts it in place later.
# It only writes to this folder. It uploads nothing. -Config Development keeps the log, -CheckOnly checks the game that is in place.
param([ValidateSet('Shipping', 'Development')][string]$Config = 'Shipping', [switch]$CheckOnly, [switch]$SwapOnly)
. "$PSScriptRoot\Common.ps1"
$Root = Split-Path $Project
$Out = Join-Path $Root 'Packaged'
# The same queue as Check.ps1: working copies on one computer take turns.
$Turn = New-Object System.Threading.Mutex($false, 'FiveBellsCheck')
try { [void]$Turn.WaitOne() } catch [System.Threading.AbandonedMutexException] { }

$Here = "$Out\Windows"
$New = "$Out\New"

function Move-NewIntoPlace {
    $Played = @(Get-Process FiveRings, FiveBells* -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith("$Here\", 'OrdinalIgnoreCase') })
    if ($Played.Count -gt 0) {
        Write-Output "The game in $Here is being played, so it was left alone. The new one waits in $New\Windows. Run Package.ps1 -SwapOnly later."
        return
    }
    if (Test-Path "$Out\Old") { Remove-Item -Recurse -Force "$Out\Old" -Confirm:$false }
    if (Test-Path $Here) {
        # A folder with an open file in it cannot be renamed, so this either works as a whole or changes nothing.
        try { Rename-Item $Here 'Old' -ErrorAction Stop } catch {
            Write-Output "Something is using $Here, so it was left alone. The new one waits in $New\Windows. Run Package.ps1 -SwapOnly later."
            return
        }
    }
    Move-Item "$New\Windows" $Here
    Remove-Item -Recurse -Force "$Out\Old", $New -Confirm:$false -ErrorAction SilentlyContinue
    Write-Output "The new game is in $Here."
}

if ($SwapOnly) {
    # Packaged\New\Checked is written only after every check has passed.
    if (-not (Test-Path "$New\Checked")) { Write-Output "There is no checked game in $New"; exit 1 }
    Move-NewIntoPlace
    exit 0
}
if (-not $CheckOnly) {
    if (Test-Path $New) { Remove-Item -Recurse -Force $New -Confirm:$false }
    New-Item -ItemType Directory -Force $New | Out-Null
    & "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Project" -platform=Win64 "-clientconfig=$Config" -build -cook -stage -pak -prereqs -nodebuginfo -archive "-archivedirectory=$New" -nop4 -utf8output -unattended > "$Out\Package.log"
    if ($LASTEXITCODE -ne 0) {
        Select-String -Path "$Out\Package.log" -Pattern 'error|failed' | Select-Object -First 20 | ForEach-Object { $_.Line }
        Write-Output "Packaging failed. See $Out\Package.log"
        exit 1
    }
    # The small program that starts the game carries the name players know. The rest keeps its own.
    Rename-Item "$New\Windows\FiveBells.exe" 'FiveRings.exe'
}
$Tried = if ($CheckOnly) { $Here } else { "$New\Windows" }
$Exe = "$Tried\FiveRings.exe"
if (-not (Test-Path $Exe)) { Write-Output "$Exe is missing"; exit 1 }
$Size = (Get-ChildItem $Tried -Recurse -File | Measure-Object Length -Sum).Sum / 1MB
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
if (-not $CheckOnly) {
    New-Item -ItemType File "$New\Checked" | Out-Null
    Move-NewIntoPlace
}
exit 0
