# Models the people on the board from the formulas in Tools\Portraits into Content\Data\Figures. Only needed after changing one.
# The same needs as MakePortraits.ps1. -Who sayo,gorou makes only those.
param([string[]]$Who)
$ErrorActionPreference = 'Stop'
$Tools = Join-Path (Split-Path $PSScriptRoot) 'Tools\Portraits'
$Out = Join-Path (Split-Path $PSScriptRoot) 'Content\Data\Figures'
# key in Units.json: file, class, what they hold, and whether they ride
$People = [ordered]@{
    sayo = 'kanae Kanae sword'; gorou = 'company Gorou club'; nagi = 'company Nagi spear'; itsuki = 'company Itsuki bow'; fumi = 'company Fumi lantern'; haruka = 'company Haruka lance --mounted'
    rokuta = 'joined Rokuta harpoon'; sumire = 'joined Sumire knives'; hatsu = 'joined Hatsu shield'; jinpachi = 'joined Jinpachi slips'; suzu = 'joined Suzu bow --mounted'; tsuzura = 'joined Tsuzura sword'
    orie = 'joined Orie chime'; kanbei = 'joined Kanbei halberd'; uzen = 'joined Uzen brush'
    levy = 'foes Levy spear'; archer = 'foes Archer bow'; warden = 'foes Warden maul'; outrider = 'foes Outrider lance --mounted'; wrecker = 'foes Wrecker hook'; smoke = 'foes Smoke censer'
    skirmisher = 'foes Skirmisher bow --mounted'; reeve = 'foes Reeve halberd'; sealbow = 'foes Sealbow bow'; ridge_guard = 'foes RidgeGuard maul'; ridge_captain = 'foes RidgeCaptain halberd'
    tide_spear = 'foes TideSpear spear'; tide_captain = 'foes TideCaptain spear'; silk_bow = 'foes SilkBow bow'; silk_captain = 'foes SilkCaptain sword'; unrested = 'foes Unrested none'
    kiyo = 'lowfields Kiyo spade'; chota = 'lowfields Chota drum'; sode = 'lowfields Sode lantern'
    runner = 'foes Runner stick'; bulwark = 'foes Bulwark tower'; duellist = 'foes Duellist sword'; drummer = 'foes Drummer drum'
    natsuko = 'travelers Natsuko fists'; rensei = 'travelers Rensei long'; gendo = 'travelers Gendo notes'; shizue = 'travelers Shizue fan'; haruki = 'travelers Haruki silent'; mitsue = 'travelers Mitsue parasol'; tamotsu = 'travelers Tamotsu pack'; barge_sayo = 'travelers Sayo herbs'; yosai = 'travelers Yosai ladle'
}
$Python = if ($env:PORTRAIT_PYTHON) { $env:PORTRAIT_PYTHON } else { (Get-Command python).Source }
$Blender = if ($env:BLENDER) { $env:BLENDER } else { Get-ChildItem "$env:LOCALAPPDATA\Programs\Blender\*\blender.exe", "$env:ProgramFiles\Blender Foundation\*\blender.exe" -ErrorAction SilentlyContinue | Sort-Object FullName | Select-Object -Last 1 -ExpandProperty FullName }
if (-not $Blender) { Write-Output 'Blender was not found. Set BLENDER to blender.exe.'; exit 1 }
New-Item -ItemType Directory -Force $Out | Out-Null
foreach ($Key in $(if ($Who) { $Who -split ',' } else { @($People.Keys) })) {
    $Module, $Class, $Holds, $Ride = $People[$Key] -split ' '
    $Work = Join-Path $env:TEMP "FiveBellsFigures\$Key"
    & $Python (@('-B', "$Tools\figure.py", $Module, $Class, $Holds, $Work) + $(if ($Ride) { $Ride }))
    if ($LASTEXITCODE -ne 0) { Write-Output "$Key could not be modelled"; exit 1 }
    & $Blender -b --python-exit-code 1 -P "$Tools\figure_blender.py" -- $Work "$Out\$Key.fig" "$Work\look.png" | Select-String '^FIGURE' | ForEach-Object { $_.Line }
    if ($LASTEXITCODE -ne 0) { Write-Output "$Key could not be finished"; exit 1 }
    Copy-Item "$Work\sheet.png" "$Out\$Key.png"
}
exit 0
