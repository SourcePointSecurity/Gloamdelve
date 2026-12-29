<p align="center"><img src="Docs/Images/banner.jpg" alt="Gloamdelve" width="100%"></p>

<h1 align="center">Gloamdelve</h1>

<p align="center"><b>The sea came in. The machine still turns. Go down.</b><br>
A single-player action RPG for Windows, built for a controller.</p>

<p align="center">
<a href="https://sourcepointsecurity.github.io/Gloamdelve/"><b>Visit the game site</b></a> ·
<a href="Docs/RELEASE_2_0.md"><b>What’s new in 2.0</b></a> ·
<a href="https://sourcepointsecurity.github.io/Gloamdelve/reference/2_0/README.html"><b>Search the guide</b></a> ·
<a href="https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/Install-Gloamdelve.bat"><b>Download 2.0 for Windows x64</b></a>
</p>

The Hollowmere Observatory was dug downward to study lights that move beneath the world. Then the sea came in. Each turn of the mechanism below rearranges the floors above it. Pick a hero, fight your way to the next hatch and bring home enough salvage to build a harbor. There’s always another floor.

## Play Gloamdelve 2.0

Use **64-bit Windows**, an Xbox controller or keyboard and mouse, and a drive with **33 GB free**. The download is about 15.5 GB. The game and five illustrated guides work offline after installation.

1. Save [Install-Gloamdelve.bat](https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/Install-Gloamdelve.bat) in a new folder with a short path. The installer is an unsigned text file. [Review the script](Tools/release/Install-Gloamdelve.bat) before running it.
2. Run the installer. It downloads eight parts, checks their SHA-256 hashes and unpacks the game. If the connection drops, run it again in the same folder.
3. [Back up any 1.0 heroes](Docs/RELEASE_2_0.md#moving-from-10) before first launch. Open **`Gloamdelve 2.0\Gloamdelve.exe`** and choose **Hero slots**.

[All 2.0 downloads](https://github.com/SourcePointSecurity/Gloamdelve/releases/tag/v2.0) · [Manual or offline install](Docs/RELEASE_2_0.md#manual-and-offline-installation) · [Checksums](https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/SHA256SUMS.txt) · [Troubleshooting](Docs/2_0/README.md#if-something-is-wrong)

## Watch Gloamdelve 2.0

Select a picture to watch a 90-second film or open the [film guide](Docs/2_0/Films.md). The films feature music, rapid cuts and flashing effects.

| [![Combat and exploration](Docs/Images/v2/gameplay.jpg)](https://sourcepointsecurity.github.io/Gloamdelve/#gameplay) | [![The playable roster](Docs/Images/v2/heroes.jpg)](https://sourcepointsecurity.github.io/Gloamdelve/#heroes) | [![Spells and active skills](Docs/Images/v2/spells.jpg)](https://sourcepointsecurity.github.io/Gloamdelve/#spells) |
|:---:|:---:|:---:|
| **[Into the Deep](https://sourcepointsecurity.github.io/Gloamdelve/#gameplay)** | **[Sixty Heroes](https://sourcepointsecurity.github.io/Gloamdelve/#heroes)** | **[Spellcraft](https://sourcepointsecurity.github.io/Gloamdelve/#spells)** |
| Gameplay · [MP4](https://sourcepointsecurity.github.io/Gloamdelve/films/gameplay.mp4) | Characters · [MP4](https://sourcepointsecurity.github.io/Gloamdelve/films/heroes.mp4) | Skills · [MP4](https://sourcepointsecurity.github.io/Gloamdelve/films/spells.mp4) |

## Plan your descent

[Build a skill bar](https://sourcepointsecurity.github.io/Gloamdelve/book/FIELD_GUIDE.html) · [Try equipment](https://sourcepointsecurity.github.io/Gloamdelve/book/FIELD_GUIDE.html#All/Equipment) · [Open the atlas](https://sourcepointsecurity.github.io/Gloamdelve/book/ATLAS.html) · [See the bestiary](https://sourcepointsecurity.github.io/Gloamdelve/book/BESTIARY.html) · [Compare 100 floors of loot](https://sourcepointsecurity.github.io/Gloamdelve/book/LOOT.html)

Every class starts with a weapon, a basic attack and five more skills on the controller. Learn two more skills as you level. By level 30 you can borrow three from another class. A Wizard can borrow the Bellwarden’s Anchor Toss, drag a foe into range and follow with a spell.

| In 2.0 | Where to start |
| --- | --- |
| [60 heroes and 480 skills](Docs/2_0/Classes.md) | Compare starting weapons, two paths per skill, mastery trees, [12 attributes](Docs/2_0/README.md#attributes-and-points) and second callings. |
| [1,720 equipment bases](Docs/2_0/Armory.md) | Browse 535 weapons, 250 off-hands, 667 armor pieces, 160 rings and 108 amulets. |
| [10 elements and 45 reactions](Docs/2_0/Reactions.md) | Combine Ember and Force for Flashpoint. Use a lens to change an attack’s element. |
| [72 regions in a 360-floor circuit](Docs/2_0/Atlas.md) | Look up local hazards, crafting materials, waystations and the boss at the end of a road. |
| [96 bosses and 97 other enemies](Docs/2_0/Bestiary.md) | Learn which attack to dodge, when to strike and which weapon suits each hide. |
| [15 hero slots](Docs/2_0/README.md#saves-and-recovery) | Name your heroes, manage separate builds and recover an older save. They share a harbor and chest. |

**First run?** Start with the [controller and keyboard chart](Docs/2_0/README.md#controls), try the [Wizard’s opening combination](Docs/RELEASE_2_0.md#your-first-five-floors) or see [when each harbor service opens](Docs/2_0/README.md#the-first-half-hour). If you already play 1.0, [back up your heroes](Docs/RELEASE_2_0.md#moving-from-10) before opening them in 2.0.

The [offline guide and films](https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/Gloamdelve-2.0-Player-Guide.zip) work without the game. Extract the ZIP and open **index.html**. It includes the five illustrated manuals, a loot comparison, a searchable reference and all three 90-second films.

## Build from source

The [2.0 build guide](Docs/BUILD_2_0.md) covers Unreal Engine 5.9, Blender 5.3, the C++ project, twelve Unreal content archives and seven art source archives. Use all 19 archives for a [playable rebuild](Docs/BUILD_2_0.md#package-a-playable-windows-build). Epic’s sample characters and the movement clips derived from them are omitted from the source distribution. The Windows game includes the animations. Developers can [regenerate the 358 moves](Docs/ANIMATIONS_2_0.md) with their own copy of the licensed engine template.

[Read the test results](Docs/VALIDATION_2_0.md) for controller, save recovery, loot, graphics, installation and source checks.

## Looking for 1.0?

The original edition has five heroes, eleven regions and eight bosses. Use the [1.0 release](https://github.com/SourcePointSecurity/Gloamdelve/releases/tag/v1.0), [1.0 manual](https://github.com/SourcePointSecurity/Gloamdelve/blob/v1.0/HOW%20TO%20PLAY.md), [1.0 source and build notes](https://github.com/SourcePointSecurity/Gloamdelve/tree/v1.0) or [original trailer](https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v1.0/Gloamdelve-hype-video.mp4). Install each version in its own folder. Both versions share live saves, so keep upgraded heroes in 2.0.

## Credits and license

Gloamdelve is an original game made with Unreal Engine and Blender. The code and art carry no open-source license. Please ask before reusing them. See [LICENSES.txt](LICENSES.txt) for third-party notices.

Gloamdelve uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 - 2026, Epic Games, Inc. All rights reserved.
