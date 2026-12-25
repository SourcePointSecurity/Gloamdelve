<p align="center"><img src="Docs/Images/banner.jpg" alt="Gloamdelve, the endless action RPG" width="100%"></p>

<h1 align="center">Gloamdelve</h1>

<p align="center"><b>The sea came in. The machine still turns. Go down.</b><br>
An endless action RPG for Windows, made for a controller. Every floor is random, and there is always another one below.</p>

<p align="center">
<a href="https://github.com/SourcePointSecurity/Gloamdelve/releases/tag/v1.0"><img alt="Download 1.0" src="https://img.shields.io/badge/DOWNLOAD-1.0-ffc478?style=for-the-badge"></a>
<img alt="Windows" src="https://img.shields.io/badge/Windows-10%20%2F%2011-2b5f8a?style=for-the-badge">
<img alt="Unreal Engine 5.9" src="https://img.shields.io/badge/Unreal%20Engine-5.9-333?style=for-the-badge">
<img alt="Controller" src="https://img.shields.io/badge/Controller-ready-3a7d44?style=for-the-badge">
</p>

<p align="center"><img src="Docs/Images/action.webp" alt="Skills in action" width="720"></p>

## What it is

The Hollowmere Observatory was dug downward, to study lights that move beneath the world. Then the sea came in. The great mechanism at the bottom still turns, and each turn rearranges the floors above it.

You pick a hero, go down, fight, find better gear, and go deeper. There is no last floor.

- **5 heroes** with 8 skills each, and two paths for every skill
- **11 regions** with their own foes, dangers and weather
- **8 bosses**, one on every fifth floor
- **Loot in 7 rarities**, item sets, cursed finds and a forge
- **Random every time:** floors, foes, events, items and bosses
- **Mix two classes** from level 30 on
- **A harbor of your own** that grows, with people who remember what you did
- **No internet needed.** The game sends nothing anywhere

<p align="center"><img src="Docs/Images/play.jpg" alt="Playing the Wizard in the Glass Reef" width="100%"></p>

## Download and play

You need Windows 10 or 11 (64-bit), a graphics card with about 2.5 GB of free memory, and about 15 GB of free disk space while installing. The game itself takes 4.5 GB.

1. Open the [**1.0 release**](https://github.com/SourcePointSecurity/Gloamdelve/releases/tag/v1.0) and download these four files **into the same folder**:
   - `Gloamdelve-1.0.zip.001`
   - `Gloamdelve-1.0.zip.002`
   - `Gloamdelve-1.0.zip.003`
   - `Put-Gloamdelve-together.bat`
2. Double-click **`Put-Gloamdelve-together.bat`**. It joins the three parts, checks that nothing is damaged, and unpacks the game.
3. Open the new folder **`Gloamdelve 1.0`** and start **`Gloamdelve.exe`**.

You can delete the downloaded parts afterwards. To remove the game, delete its folder.

<details>
<summary><b>Windows shows a blue "Windows protected your PC" box</b></summary>
<br>
The game is not signed with a paid certificate, so Windows may warn about it the first time. If you downloaded it from this page, choose <b>More info</b>, then <b>Run anyway</b>.
</details>

<details>
<summary><b>I would rather not run a .bat file</b></summary>
<br>
Install <a href="https://www.7-zip.org">7-Zip</a>, right-click <code>Gloamdelve-1.0.zip.001</code> and extract it. 7-Zip finds the other two parts by itself.
</details>

<details>
<summary><b>It runs slowly or does not start</b></summary>
<br>
<ul>
<li>Under Options, set Picture quality to Small, and close other programs that use the graphics card.</li>
<li>Update the driver of your graphics card.</li>
<li>If Windows says a file named VCRUNTIME or MSVCP is missing, run <code>Engine\Extras\Redist\en-us\vc_redist.x64.exe</code> in the game's folder once.</li>
</ul>
</details>

## Controls

Plug in an Xbox controller, before or during play. Keyboard and mouse work too.

| Controller | Does | Keyboard |
|---|---|---|
| Left stick / right stick | Move / aim | W A S D / mouse |
| RT | Basic attack | Left click |
| X, Y, RB, LB, LT | Your five skills | Right click, 1, 2, 3, 4 |
| B | Dodge | Space |
| A | Use, talk, pick up | E |
| D-pad up / down | Drink a tonic / map | Q / Tab |
| D-pad left / right | Skills / attributes | K / C |
| Back / Start | Satchel / pause | I / Esc |

The full guide, with everything about lenses, the forge, item colors and tides, is in **[HOW TO PLAY](HOW%20TO%20PLAY.md)**.

## The heroes

| | |
|---|---|
| <img src="Docs/Images/hero_wizard.jpg" alt="Wizard"> | <img src="Docs/Images/hero_bellwarden.jpg" alt="Bellwarden"> |
| **Wizard.** Strikes hard and wide from afar, breaks easily | **Bellwarden.** Wades in with a great maul |
| <img src="Docs/Images/hero_harrier.jpg" alt="Harrier"> | <img src="Docs/Images/hero_wickblade.jpg" alt="Wickblade"> |
| **Harrier.** Always moving, with a bow, traps and a hound | **Wickblade.** Two burning knives, in and out |
| <img src="Docs/Images/hero_clockwright.jpg" alt="Clockwright"> | <img src="Docs/Images/satchel.jpg" alt="The satchel"> |
| **Clockwright.** Builds small machines and stands behind them | **The satchel.** Every item shows what it would change |

## The regions

<p align="center"><img src="Docs/Images/regions.jpg" alt="The eleven regions" width="100%"></p>

## The bosses

<p align="center"><img src="Docs/Images/bosses.jpg" alt="The eight bosses" width="100%"></p>

## For developers

The game is written in C++ for Unreal Engine 5.9. Its models, textures and icons are made by scripts for Blender 5.3.

| Folder | Holds |
|---|---|
| `Source` | The C++ code of the game |
| `Config` | Project settings |
| `Art` | Models (FBX) and textures (PNG) |
| `Tools` | Blender and import scripts, packaging, and the test tours that play the game by themselves |
| `Docs` | Design documents and pictures |
| `Content` | The map, stories and small data files. The large Unreal files are separate, see below |

**To open the project in Unreal**

1. Clone this repository.
2. Download the five `Project-art-….zip` files from the [release](https://github.com/SourcePointSecurity/Gloamdelve/releases/tag/v1.0) and unpack them into the project folder, so that they fill `Content`.
3. Add Unreal's own Mannequin sample characters (they come with the Third Person template) as `Content/Characters/Mannequins`.
4. Open `Gloamdelve.uproject` with Unreal Engine 5.9 and let it build. The scripts in `Tools` expect the engine in `C:\Program Files\Epic Games\UE_5.9`; change the path at the top of a script if yours is elsewhere.

**What is left out:** Epic's sample characters, and the movement clips built from them (`Content/Bodies/Clips`). They are part of the finished game, but are not shared here as separate files. Without the clips the people in a project built from this source will not move as they do in the finished game. Opening the project from a fresh copy of this repository has not been tested yet.

## Credits and license

Gloamdelve is an original game: its name, world, creatures, items and sounds are its own. Made with Unreal Engine and Blender.

No open source license has been chosen for the code and art, so normal copyright applies: please ask before you reuse them. The software of others inside the game is listed with its licenses in [LICENSES.txt](LICENSES.txt).

Gloamdelve uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 - 2026, Epic Games, Inc. All rights reserved.
