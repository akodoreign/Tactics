# Draws the portraits in Tools\Portraits into Content\Data\Portraits. Only needed after changing one.
# Python needs numpy and OpenCV. Set PORTRAIT_PYTHON and BLENDER if they are not found. -Draft is quick and coarse.
param([string[]]$Who = @('kanae'), [switch]$Draft)
$ErrorActionPreference = 'Stop'
$Tools = Join-Path (Split-Path $PSScriptRoot) 'Tools\Portraits'
$Out = Join-Path (Split-Path $PSScriptRoot) 'Content\Data\Portraits'
# file: class, name of the picture (the person's name in the game, small, with _ for spaces)
$People = @{ kanae = @('Kanae', 'arai_kanae') }
$Python = if ($env:PORTRAIT_PYTHON) { $env:PORTRAIT_PYTHON } else { (Get-Command python).Source }
$Blender = if ($env:BLENDER) { $env:BLENDER } else { Get-ChildItem "$env:LOCALAPPDATA\Programs\Blender\*\blender.exe", "$env:ProgramFiles\Blender Foundation\*\blender.exe" -ErrorAction SilentlyContinue | Sort-Object FullName | Select-Object -Last 1 -ExpandProperty FullName }
if (-not $Blender) { Write-Output 'Blender was not found. Set BLENDER to blender.exe.'; exit 1 }
New-Item -ItemType Directory -Force $Out | Out-Null
foreach ($Name in $Who -split ',') {
    $Class, $File = $People[$Name]
    $Work = Join-Path $env:TEMP "FiveBellsPortraits\$Name"
    $Arguments = @('-B', "$Tools\bust.py", $Name, $Class, $Work) + $(if ($Draft) { '--draft' })
    & $Python $Arguments
    if ($LASTEXITCODE -ne 0) { Write-Output "$Name could not be modelled"; exit 1 }
    # Turned to look to the right: the game mirrors whoever stands on the right.
    & $Blender -b --python-exit-code 1 -P "$Tools\render.py" -- $Work "$Out\$File.png" 800 960 -24 | Out-Null
    if ($LASTEXITCODE -ne 0) { Write-Output "$Name could not be drawn"; exit 1 }
    Write-Output "$File.png"
}
exit 0
