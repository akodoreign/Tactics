# Rebuilds the materials in Content\Art from Scripts\MakeMaterials.py. Only needed after changing that file.
. "$PSScriptRoot\Common.ps1"
$Log = Join-Path (Split-Path $Project) 'Saved\Logs\Materials.log'
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -run=pythonscript "-script=$PSScriptRoot\MakeMaterials.py" -unattended -nosplash -AllowCommandletRendering -nosound "-abslog=$Log" | Out-Null
Select-String -Path $Log -Pattern 'FiveBells made|materials done|LogPython: Error|Failed to compile Material|error X|\(Node ' | ForEach-Object { $_.Line }
if (-not (Select-String -Path $Log -Pattern 'FiveBells materials done' -Quiet)) { exit 1 }
exit 0
