$ErrorActionPreference='Stop'
$tempBuild=Join-Path $env:TEMP ('FanLegacy-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $tempBuild | Out-Null
foreach ($item in 'source','romfs','icon.jpg'){Copy-Item -LiteralPath "$PSScriptRoot\$item" -Destination $tempBuild -Recurse}
Copy-Item -LiteralPath 'C:\devkitPro\examples\switch\templates\application\Makefile' -Destination $tempBuild
Push-Location $tempBuild
try {
 & 'C:\devkitPro\msys2\usr\bin\bash.exe' -c 'export C_INCLUDE_PATH=/opt/devkitpro/portlibs/switch/include/freetype2; export DEVKITPRO=/opt/devkitpro DEVKITA64=/opt/devkitpro/devkitA64 PATH=/opt/devkitpro/tools/bin:/usr/bin:$PATH; make TARGET=MegaManFanLegacy APP_TITLE="MegaMan Fan Legacy Collection" APP_AUTHOR="Fan Collection" APP_VERSION=1.1.0 ROMFS=romfs LIBS="-lfreetype -lbz2 -lharfbuzz -lpng16 -lfreetype -lz -lstdc++ -lm -lnx" INCLUDES="/opt/devkitpro/portlibs/switch/include/freetype2"'
 if($LASTEXITCODE){throw "Build failed in $tempBuild"}
 Copy-Item -LiteralPath MegaManFanLegacy.nro -Destination $PSScriptRoot
} finally {Pop-Location}

