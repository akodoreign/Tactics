# Builds a FiveBells target. Usage: Scripts\Build.ps1 [-Target FiveBellsEditor] [-Config Development]
param([string]$Target = 'FiveBellsEditor', [string]$Config = 'Development')
. "$PSScriptRoot\Common.ps1"
& "$UE\Engine\Build\BatchFiles\Build.bat" $Target Win64 $Config "-Project=$Project" -WaitMutex -NoHotReload
exit $LASTEXITCODE
