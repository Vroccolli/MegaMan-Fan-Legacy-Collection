<img align="left" src="source/FanLauncher/icon.jpg" width="112" height="112" alt="Winking Mega Man on a blue cartridge">

# Mega Man Fan Legacy Collection

**Nintendo Switch homebrew** · [Download the latest release](https://github.com/Vroccolli/MegaMan-Fan-Legacy-Collection/releases/latest) · [Credits](CREDITS.md)

<br clear="left">

Copy the **switch** folder to the root of your SD card. Merge folders and keep your existing saves. All 13 NROs are included. Click a game below to find its original files. Use the Windows version where available.

## Shared controls across all 12 games

The collection uses the same two action buttons in every game, so you can switch games without relearning the basics.

| Switch button | In-game action |
| --- | --- |
| **B** | Jump |
| **Y** |    Shoot & Charge (when available)     |
|  |

Keep the included controller profiles and the original in-game bindings for this layout. Menu controls and special moves vary by game.

## Games outside MegamixNX

| Game website | SD card folder | What to put there |
| --- | --- | --- |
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


### GameMaker saves

Choose the same Switch user each time. Back up `/switch/MegamixNX/profiles/` and, if present, `/switch/MegamixNX/saves/`. No save migration is needed.

| Save type | SD card folder |
| --- | --- |
| Switch user | `/switch/MegamixNX/profiles/<account ID>/<game>/` |
| Shared or no user selected | `/switch/MegamixNX/saves/<game>/` |

Each account folder contains a `profile.txt` identifying the player. A game's save folder can have a different name from its install folder, such as `MaGMML1_Remastered` for `MaGMML1R`.

Open **MegaMan Fan Legacy Collection** from hbmenu in full application mode.

[Original creators and credits](CREDITS.md)
