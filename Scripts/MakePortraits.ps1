# Draws the portraits in Tools\Portraits into Content\Data\Portraits. Only needed after changing one.
# Python needs numpy and OpenCV. Set PORTRAIT_PYTHON and BLENDER if they are not found. -Draft is quick and coarse.
# -Who Gorou,Nagi draws only those.
param([string[]]$Who = @('Kanae', 'Gorou', 'Nagi', 'Itsuki', 'Fumi', 'Haruka', 'Rokuta', 'Sumire', 'Hatsu', 'Jinpachi', 'Suzu', 'Tsuzura', 'Orie', 'Kanbei', 'Uzen', 'Levy', 'Archer', 'Warden', 'Outrider', 'Wrecker', 'Smoke', 'Skirmisher', 'Reeve', 'Sealbow', 'RidgeGuard',
    'RidgeCaptain', 'TideSpear', 'TideCaptain', 'SilkBow', 'SilkCaptain', 'Unrested', 'Kiyo', 'Chota', 'Sode', 'Runner', 'Bulwark', 'Duellist', 'Drummer', 'Natsuko'), [switch]$Draft)
$ErrorActionPreference = 'Stop'
$Tools = Join-Path (Split-Path $PSScriptRoot) 'Tools\Portraits'
$Out = Join-Path (Split-Path $PSScriptRoot) 'Content\Data\Portraits'
# class: its file, and the name of the picture (the person's name in the game, small, with _ for spaces)
$People = @{
    Kanae = @('kanae', 'arai_kanae'); Gorou = @('company', 'ishigane_gorou'); Nagi = @('company', 'shiomi_nagi')
    Itsuki = @('company', 'kurehana_itsuki'); Fumi = @('company', 'tomoshibi_fumi'); Haruka = @('company', 'nobori_haruka')
    Rokuta = @('joined', 'shiomi_rokuta'); Sumire = @('joined', 'kurehana_sumire'); Hatsu = @('joined', 'ishigane_hatsu'); Jinpachi = @('joined', 'tomoshibi_jinpachi')
    Suzu = @('joined', 'nobori_suzu'); Tsuzura = @('joined', 'tsuzura'); Orie = @('joined', 'naruko_orie'); Kanbei = @('joined', 'kanbei_roku'); Uzen = @('joined', 'chancellor_uzen')
    Natsuko = @('travelers', 'natsuko')
    Rensei = @('travelers', 'rensei')
    Gendo = @('travelers', 'gendo')
    Shizue = @('travelers', 'shizue')
    Haruki = @('travelers', 'haruki')
    Mitsue = @('travelers', 'mitsue')
    Tamotsu = @('travelers', 'tamotsu')
    Sayo = @('travelers', 'sayo')
    Yosai = @('travelers', 'yosai')
    # foes: named after their key in Units.json
    Levy = @('foes', 'levy'); Archer = @('foes', 'archer'); Warden = @('foes', 'warden'); Outrider = @('foes', 'outrider'); Wrecker = @('foes', 'wrecker'); Smoke = @('foes', 'smoke')
    Skirmisher = @('foes', 'skirmisher'); Reeve = @('foes', 'reeve'); Sealbow = @('foes', 'sealbow'); RidgeGuard = @('foes', 'ridge_guard'); RidgeCaptain = @('foes', 'ridge_captain')
    TideSpear = @('foes', 'tide_spear'); TideCaptain = @('foes', 'tide_captain'); SilkBow = @('foes', 'silk_bow'); SilkCaptain = @('foes', 'silk_captain'); Unrested = @('foes', 'unrested')
    Kiyo = @('lowfields', 'kiyo'); Chota = @('lowfields', 'chota'); Sode = @('lowfields', 'sode')
    Runner = @('foes', 'runner'); Bulwark = @('foes', 'bulwark'); Duellist = @('foes', 'duellist'); Drummer = @('foes', 'drummer')
}
$Python = if ($env:PORTRAIT_PYTHON) { $env:PORTRAIT_PYTHON } else { (Get-Command python).Source }
$Blender = if ($env:BLENDER) { $env:BLENDER } else { Get-ChildItem "$env:LOCALAPPDATA\Programs\Blender\*\blender.exe", "$env:ProgramFiles\Blender Foundation\*\blender.exe" -ErrorAction SilentlyContinue | Sort-Object FullName | Select-Object -Last 1 -ExpandProperty FullName }
if (-not $Blender) { Write-Output 'Blender was not found. Set BLENDER to blender.exe.'; exit 1 }
New-Item -ItemType Directory -Force $Out | Out-Null
foreach ($Name in $Who -split ',') {
    $Module, $File = $People[$Name]
    $Work = Join-Path $env:TEMP "FiveBellsPortraits\$Name"
    $Arguments = @('-B', "$Tools\bust.py", $Module, $Name, $Work) + $(if ($Draft) { '--draft' })
    & $Python $Arguments
    if ($LASTEXITCODE -ne 0) { Write-Output "$Name could not be modelled"; exit 1 }
    # Turned to look to the right: the game mirrors whoever stands on the right.
    & $Blender -b --python-exit-code 1 -P "$Tools\render.py" -- $Work "$Out\$File.png" 800 960 -24 | Out-Null
    if ($LASTEXITCODE -ne 0) { Write-Output "$Name could not be drawn"; exit 1 }
    & $Blender -b --python-exit-code 1 -P "$Tools\render.py" -- "$Work\shut" "$Work\shut.png" 800 960 -24 | Out-Null
    & $Python -B "$Tools\blink.py" "$Out\$File.png" "$Work\shut.png" "$Out\$($File)_blink.png"
    if ($LASTEXITCODE -ne 0) { Write-Output "$Name cannot blink"; exit 1 }
    & $Blender -b --python-exit-code 1 -P "$Tools\render.py" -- $Work "$Work\loose.png" 400 480 -24 loose | Out-Null
    foreach ($Sheet in 'bare', 'front', 'back') { & $Blender -b --python-exit-code 1 -P "$Tools\render.py" -- $Work "$Work\$Sheet.png" 800 960 -24 $Sheet | Out-Null }
    & $Python -B "$Tools\loose.py" "$Out\$File.png" $Work "$Out\$File"
    if ($LASTEXITCODE -ne 0) { Write-Output "$Name has hair that cannot move"; exit 1 }
    Copy-Item "$Work\guides.json" "$Out\$($File)_hair.json"
    Write-Output "$File.png"
}
exit 0
