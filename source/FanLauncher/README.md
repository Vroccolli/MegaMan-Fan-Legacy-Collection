# Rebuilding the 1.1.6 test launcher

Run commands from this directory on Windows with devkitPro installed at `C:/devkitPro`. The launcher uses libnx and the Switch FreeType, bzip2, HarfBuzz, PNG and zlib libraries.

Run `./build.ps1` in PowerShell to build `MegaManFanLegacy.nro` from the checked-in source and RomFS. Copy the result into `switch/MegaManFanLegacy/` at the repository root.

## Refreshing the artwork

1. Install Node.js, Playwright, Microsoft Edge and Python with Pillow. Run `node render.cjs` to render all 15 menu screens. The renderer uses the original 12-game HTML template and adds the last three entries.
2. Run `python pack.py` to rebuild the packed screens. Run `./build.ps1` again.
3. For an icon change, copy the rendered `Rockman8FC.jpg` to `../MMURecomp/rockman8/icon.jpg` before rebuilding the game. The collection uses the PNG and the standalone app embeds the JPEG.

## Mega Man 8 FC

Use Python with the dependencies in `../MMURecomp/tools/recomp/requirements.txt`. From `../MMURecomp/`, put your extracted 3.13b game files in a separate build directory under `sd/switch/Rockman8FC/game/`. Keep the original DLLs next to the executable. For example, with a work directory on drive D, run the following in PowerShell.

```powershell
python tools/recomp/rockman8.py D:/r8/sd/switch/Rockman8FC/game/Rockman8FC.exe D:/r8/gen
python rockman8/build.py D:/r8
```

The game build checks the executable hash and writes `R8.nro` in the work directory. Install it as `switch/Rockman8FC/Rockman8FC.nro`. Keep generated code and original game data outside the repository.
