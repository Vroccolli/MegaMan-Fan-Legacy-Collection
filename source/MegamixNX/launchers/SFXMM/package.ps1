param([string]$Build='C:/devkitPro/msys2/tmp/megamixnx-sfxmm-test',
      [string]$Tools='C:/devkitPro/tools/bin')
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    $title='Street Fighter X Mega Man'
    $target='SD/switch/SFXMM'
    $profile='SD/switch/MegamixNX/games/SFXMM'
    New-Item -ItemType Directory -Force -Path $target,$profile | Out-Null
    & "$Tools/nacptool.exe" --create $title 'MegamixNX / gmRunner' '2.0-test' app.nacp
    if ($LASTEXITCODE) {throw 'NACP creation failed'}
    & "$Tools/elf2nro.exe" "$Build/MegamixNX.elf" "$target/SFXMM.nro" --icon=icon.jpg --nacp=app.nacp --romfsdir=romfs
    if ($LASTEXITCODE) {throw 'NRO creation failed'}
    Copy-Item game/gmrunner.ini $profile -Force
    $nro=[IO.File]::ReadAllBytes((Resolve-Path "$target/SFXMM.nro"))
    $start=[BitConverter]::ToUInt32($nro,24)
    if ([Text.Encoding]::ASCII.GetString($nro,16,4) -ne 'NRO0' -or
        [Text.Encoding]::ASCII.GetString($nro,$start,4) -ne 'ASET') {throw 'Bad NRO'}
    foreach($i in 0,1,2) {
        $pos=$start+[BitConverter]::ToUInt64($nro,($start+8+16*$i))
        $len=[BitConverter]::ToUInt64($nro,($start+16+16*$i))
        if ($pos+$len -gt $nro.Length) {throw 'Truncated NRO'}
        $asset=[Text.Encoding]::Latin1.GetString($nro,$pos,$len)
        $files=@('icon.jpg','app.nacp','romfs/setup.rgba')
        $expected=[Text.Encoding]::Latin1.GetString([IO.File]::ReadAllBytes((Resolve-Path $files[$i])))
        if (!$asset.Contains($expected)) {throw "Unexpected asset $i"}
        if ($i -eq 1 -and !$asset.StartsWith($title)) {throw 'Wrong title'}
        if ($i -eq 2 -and (!$asset.Contains('game.txt') -or !$asset.Contains('SFXMM'))) {throw 'Wrong game ID'}
    }
    Compress-Archive -Path SD/switch -DestinationPath SFXMM-Launcher.zip -Force
    Write-Output "Verified $title launcher, $($nro.Length) bytes"
} finally {Pop-Location}
