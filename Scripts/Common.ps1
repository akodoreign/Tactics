# Finds the project and the engine. Set UE_ROOT to override the engine folder.
$Project = (Resolve-Path "$PSScriptRoot\..\FiveBells.uproject").Path
$UE = $env:UE_ROOT
if (-not $UE) {
    $Version = (Get-Content $Project -Raw | ConvertFrom-Json).EngineAssociation
    $UE = (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).$Version
    if (-not $UE) { $UE = (Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$Version" -ErrorAction SilentlyContinue).InstalledDirectory }
}
if (-not $UE) { throw 'Unreal Engine not found. Set UE_ROOT to the engine folder.' }
