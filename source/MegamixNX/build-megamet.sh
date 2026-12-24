#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root="$PWD"
work=${MEGAMET_BUILD:-$(mktemp -d /tmp/megamet.XXXXXX)}
[[ "$work" =~ ^/tmp/megamet\.[a-zA-Z0-9]+$ && -d "$work" && ! -L "$work" ]]
echo "Build directory $work"
cp -Rp src third_party VERSION Makefile.switch "$work/"
cd "$work"
touch src/platform/sdl/{Main,TargetSwitch}.cpp src/runtime/{Audio,lib/DrawLib}.cpp
# Apply compatibility changes only in this game's private build tree.
sed -i '/^GMFN(audio_exists)/i GMFN(sound_exists) { return boolV(A.exists(I(0))); }
  s/GMREG(audio_exists);/GMREG(audio_exists); GMREG(sound_exists);/' src/runtime/lib/AudioInputLib.cpp
sed -i '/^GMFN(background_exists)/i GMFN(background_duplicate) {\n    auto\& list = rt.dw.backgrounds;\n    const size_t id = size_t(I(0));\n    if (id >= list.size()) return Value(-1.0);\n    const auto copy = list[id];\n    list.push_back(copy);\n    return Value(double(list.size() - 1));\n}
  s/GMREG(background_exists);/GMREG(background_exists); GMREG(background_duplicate);/' src/runtime/lib/InstanceLib.cpp
sed -i '/^GMFN(tile_layer_delete)/i GMFN(tile_layer_delete_at) {\n    const double depth = D(0), x = D(1), y = D(2);\n    auto hit = [=](const Tile\& t) {\n        return t.depth == depth \&\& x >= t.x \&\& y >= t.y \&\& x < t.x + t.width * t.xscale \&\& y < t.y + t.height * t.yscale;\n    };\n    rt.tiles.erase(std::remove_if(rt.tiles.begin(), rt.tiles.end(), hit), rt.tiles.end());\n    return Value();\n}
  s/GMREG(tile_layer_delete);/GMREG(tile_layer_delete); GMREG(tile_layer_delete_at);/' src/runtime/lib/InstanceLib.cpp
# The runner implements the FMOD stream interface internally.
sed -i '/^GMFN(file_exists)/s/return boolV(isFile/return boolV(S(0) == "GMFMODSimple.dll" || isFile/' src/runtime/lib/FileLib.cpp
if [[ ${1:-} == test ]]; then
    sed -i '1i#define MEGAMIXNX_LEVEL_TEST' src/platform/sdl/{Main,TargetSwitch}.cpp
    sed -i 's/if (opt.stats \&\& frame % 60/if (frame % 60/; s/frame >= 120 \&\& frame % 120/frame >= 60 \&\& frame % 60/; s/frame\/120/frame\/60/' src/platform/sdl/Main.cpp
    sed -i 's/if (rt.debugTrace) rt.log("\[music\]/rt.log("[music]/' src/runtime/lib/DrawLib.cpp
    sed -i '/int Audio::play(int sound/,/^}/s/rt_\.debugTrace/true/g' src/runtime/Audio.cpp
fi
mkdir -p switch/romfs
printf MegaMet > switch/romfs/game.txt
cp "$root/launchers/MegaMet/icon.jpg" switch/icon.jpg
make -j6 -f Makefile.switch TARGET=MegaMet APP_TITLE="Mega Met" APP_AUTHOR="BBLIR / gmRunner"
mkdir -p "$root/launchers/MegaMet"
if [[ ${1:-} == test ]]; then
    cp MegaMet.nro "$root/launchers/MegaMet/test/Probe.nro"
else
    cp MegaMet.nro "$root/launchers/MegaMet/"
fi
