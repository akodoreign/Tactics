# Plays the game in a window. -Shots <folder> plays by itself, saves screenshots there and quits.
param([string]$Shots, [int]$Seed = -1)
. "$PSScriptRoot\Common.ps1"
$Arguments = @("`"$Project`"", '-game', '-windowed', '-ResX=1600', '-ResY=900', '-nosplash')
if ($Seed -ge 0) { $Arguments += "-BattleSeed=$Seed" }
if ($Shots) {
    New-Item -ItemType Directory -Force $Shots | Out-Null
    $Arguments += @("`"-AutoShot=$((Resolve-Path $Shots).Path)`"", '-RenderOffScreen', '-unattended', '-nosound')
    $Game = Start-Process "$UE\Engine\Binaries\Win64\UnrealEditor.exe" $Arguments -PassThru
    if (-not $Game.WaitForExit(240000)) { $Game.Kill(); Write-Output 'The game did not finish in 4 minutes and was stopped.'; exit 1 }
    exit $Game.ExitCode
}
& "$UE\Engine\Binaries\Win64\UnrealEditor.exe" @Arguments
