<img align="left" src="source/FanLauncher/icon.jpg" width="112" height="112" alt="Winking Mega Man on a blue cartridge">

# Mega Man Fan Legacy Collection

**Nintendo Switch homebrew** · [Download the current build](https://github.com/Vroccolli/MegaMan-Fan-Legacy-Collection/archive/refs/heads/main.zip) · [Credits](CREDITS.md)

<br clear="left">

The **1.1.6 test launcher** lists **15 games**. The first 12 keep their original slots. The download includes the launcher, all 15 Switch executables and the controller profiles. Most games also need files from your Windows copy.

![Mega Man 8 FC selected in the 15-game collection](source/FanLauncher/14.png)

## New games in slots 13–15

| Slot | Game | Files to supply |
| --- | --- | --- |
| 13 | <img src="source/MegamixNX/launchers/SFXMM/icon.jpg" width="48" alt=""> [Street Fighter X Mega Man](source/FanLauncher/12.png) | Copy the imported v2 `data.win` into `/switch/MegamixNX/games/SFXMM/`. |
| 14 | <img src="source/MegamixNX/launchers/MMForce/icon.jpg" width="48" alt=""> [Mega Man Literal Force](source/FanLauncher/13.png) | Copy the extracted Windows game files into `/switch/MegamixNX/games/MMForce/`. Keep its subfolders intact. |
| 15 | <img src="source/FanLauncher/Rockman8FC.png" width="48" alt=""> [Mega Man 8 FC](source/FanLauncher/14.png) | Copy the contents of `Rockman8FC_v313b/` into `/switch/Rockman8FC/game/`. Keep the included English opening captions. |

### Installing or updating

1. Download the current build above and extract it on your computer. Back up your game folders, saves and settings.
2. Merge the extracted `switch/` and `flashnx/` folders into the root of your SD card. Replace the launcher and game executables. Keep your existing saves, `menu.cfg` (favorites) and `notes.tsv` (notes).
3. Add the game files listed below for each title you want to play. All 15 icons appear even when game data is missing.
4. Open **MegaMan Fan Legacy Collection** from hbmenu in full application mode.

If you already installed Mega Man 8 FC Test 04 and only want the updated icon, replace [the launcher](switch/MegaManFanLegacy/MegaManFanLegacy.nro) and [Rockman8FC.nro](switch/Rockman8FC/Rockman8FC.nro). Leave your `game/` folder intact.

**Testing status** — Literal Force reached the intro in Yuzu. Some music may be missing because the runner lacks support for the game's audio queues. Mega Man 8 FC Test 04 reached the title screen after the English opening in Yuzu. The title logo remains Japanese. Gameplay and audio for both games still need verification on Switch hardware.

## Shared controls

The collection uses the same two action buttons in every game, so you can switch games without relearning the basics.

| Switch button | In-game action |
| --- | --- |
| **B** | Jump |
| **Y** | Shoot and hold to charge when available |

Keep the included controller profiles and the original in-game bindings for this layout. Menu controls and special moves vary by game.

| Game | Other controls |
| --- | --- |
| Street Fighter X Mega Man | **A** or **+** sends Enter. **−** sends Escape. |
| Mega Man Literal Force | **A** slides, **X** fires the secondary weapon, **L/R** switch weapons and **+** pauses. |
| Mega Man 8 FC | **Down + B** slides, **+** opens the menu, **L/R** switch weapons, **L + R** selects the buster and **−** exits. |

## Games outside MegamixNX

| Game website | SD card folder | What to put there |
| --- | --- | --- |
| Mega Man 8 FC (Test 04) | `/switch/Rockman8FC/` | Keep `Rockman8FC.nro` beside the `game/` folder. Check that `game/Rockman8FC.exe` and `game/image/mm8optxt2.bmp` are present. The latter contains the English opening captions. Keep `English-Intro.txt` and `libpxtone-LICENSE.txt` with the port. |
| [Mega Man W](https://jumpdashevade.itch.io/mega-man-w) | `/switch/Mega Man W/` | Add only `Mega Man W.pck` beside `Mega Man W.nro`. The included [`player.stat`](switch/Mega%20Man%20W/player.stat) is a blank starter save with all 54 gameplay counters at zero. The package also includes `cntrl.cnf`, `opt.cnf` and `timetrials.stat`. **If updating, keep your existing copies of these four files** to preserve controls, settings and progress. |
| [Mega Man Unlimited](https://gamebanana.com/mods/47641) | `/switch/mmu_recomp/game/` | Copy the contents of the Windows game folder, including `MMU.exe`, DLLs and `Assets/` with all eight `.mmu` files. Keep the included `options.xopts`. |
| [Mega Man Rock N Roll](https://dennisengelhard.com/rock-n-roll/) | `/switch/RockNRoll/` | Copy `data.pck` from the Windows v1.3 download beside `RockNRoll.nro`. |
| [Rokko Chan](https://king-soukutu.com/flash/rokko.html) | `/switch/Rokko_Chan/` | All five SWFs are included in this repository. Copy the entire [Rokko_Chan folder](switch/Rokko_Chan/) to `/switch/` and launch it from the collection. English is selected by default. You can switch to Japanese using **LANG** on the startup screen. |

## GameMaker games inside MegamixNX

Copy the **contents** of each extracted game folder into the matching path below. Keep each game's `.nro`, `gmrunner.ini` and `data.win` together. For example, `/switch/MegamixNX/games/MMRF/` contains `MMRF.nro`, `gmrunner.ini` and `data.win`. Keep the original subfolders, including music, levels and costumes. If the download is an installer, unpack it on your computer first.

| Game website | SD card folder |
| --- | --- |
| [Mega Man Rock Force](https://gamebanana.com/mods/400111) | `/switch/MegamixNX/games/MMRF/` |
| [Mega Man Super Fighting Robot](https://gamebanana.com/mods/47640) | `/switch/MegamixNX/games/MMSFR/` |
| [Mega Met](https://bblir.itch.io/mega-met) | `/switch/MegamixNX/games/MegaMet/` |
| [Make a Good Mega Man Level 1 Remastered](https://magmmlcontest.com/magmml1remastered.php) | `/switch/MegamixNX/games/MaGMML1R/` |
| [Make a Good Mega Man Level 2](https://magmmlcontest.com/magmml2.php) | `/switch/MegamixNX/games/MaGMML2/` |
| [Make a Good Mega Man Level 3](https://magmmlcontest.com/magmml3.php) | `/switch/MegamixNX/games/MaGMML3/` |
| [Make a Good Mega Man Level: Episode Zero](https://magmmlcontest.com/episodeZero.php) | `/switch/MegamixNX/games/MaGMMLEZ/` |
| [Make a Good 48 Hour Mega Man Level](https://magmmlcontest.com/48h.php) | `/switch/MegamixNX/games/MaG48HMML/` |
| Street Fighter X Mega Man | `/switch/MegamixNX/games/SFXMM/` |
| [Mega Man Literal Force](https://gamejolt.com/games/mega-man-literal-force/1019135) | `/switch/MegamixNX/games/MMForce/` |

For **Literal Force**, keep `MMForce.nro`, `gmrunner.ini`, `data.win` and `options.ini` together with the `Levels/`, `Music/`, `Recordings/` and `UnitTests/` folders. The Windows installer does not run on Switch.

For **Street Fighter X Mega Man**, keep `SFXMM.nro`, `gmrunner.ini` and the imported `data.win` together in `SFXMM/`.

### GameMaker saves

Choose the same Switch user each time. Back up `/switch/MegamixNX/profiles/` and, if present, `/switch/MegamixNX/saves/`. No save migration is needed.

| Save type | SD card folder |
| --- | --- |
| Switch user | `/switch/MegamixNX/profiles/<account ID>/<game>/` |
| Shared or no user selected | `/switch/MegamixNX/saves/<game>/` |

Each account folder contains a `profile.txt` identifying the player. A game's save folder can have a different name from its install folder, such as `MaGMML1_Remastered` for `MaGMML1R`.

[Original creators and credits](CREDITS.md)
