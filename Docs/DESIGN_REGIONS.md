# Gloamdelve: two more regions and two more floor shapes

Regions eight and nine, after the Frosted Pumps. All names and looks are the game's own.

What exists already: the two floor shapes in C++ (off, not compiled yet) and 40 modelled pieces with FBX files.
What does not exist yet: the rules in the engine, the six foes as models and code, and any look at it inside the game. Part 6 lists what has to be joined.

| | Bellglass Town (set `Town`) | The Sleeper (set `Maw`) |
|---|---|---|
| Floors | 36 to 40, then again in later rounds | 41 to 45, then again |
| In a word | bright, dry, square, man-made, wound up | soft, round, warm, grown, breathing |
| Unlike the others because | the only place with a sky, streets and doors; its machines are punctual, so you can use them | the ground itself moves; nothing is built, except what was swallowed |
| Floor shape it favours | The Quarter (40%) | The Long Cut (40%) |
| You learn | to lure foes under a timetable | to walk with the breath and not against it |

## 1. Bellglass Town

An old town stands dry under a glass bell as wide as a bay. Behind the glass hangs a clockwork sun that has been stuck at evening for a hundred years. The people left by the last boat. The clockwork stayed, and went on making whatever ran out: trees of tin, pears of wax, and in the end townsfolk too.

### Light and colour
- Long warm evening light from one side, plum-blue shade. It is the brightest region and the only one where the sun does more than the lamps.
- Ground cool lilac-grey, house fronts cream, shutters dark green, awnings red and cream, windows honey. Coral warnings stand out on the grey setts; **no pink on the ground**.
- Every third lamp burns sea-green: those are the ones that were mended.
- Air nearly clear, with slow dust in the sun. No drips except at a leak.
- Sound: a far carillon that is a quarter tone flat, tram bells, clockwork ticking that stops when foes notice you.

### Pieces (modelled)
| Piece | Name | What it is |
|---|---|---|
| Floor | `SM_Town_Floor` | pillowed setts with sand between |
| Second floor | `SM_Town_FloorAlt` | pale eight-sided flags, for squares |
| Path | `SM_Town_FloorPath` | a lane with wheel flags and gutters |
| Wall | `SM_Town_Wall` | house front, one window lit, one dark, slate eaves |
| Second wall | `SM_Town_WallAlt` | hat shop with striped awning and a door |
| Low wall | `SM_Town_WallLow` | garden wall with tin flowers |
| Pillar | `SM_Town_Pillar` | round kiosk with peeling bills |
| Light | `SM_Town_Light` | crooked street lamp with a bell-shaped lantern |
| Big | `SM_Town_Big` | market stall with wax fruit |
| Tall | `SM_Town_Tall` | tin tree with a winding key |
| Low | `SM_Town_Low` | stone trough of tin tulips |
| Clutter | `SM_Town_Clutter` | spilled basket, hat, letters |
| Breakable | `SM_Town_Breakable` | stack of hat boxes |

### Two hazards
**Night Tram.** Rails cross a room or a lane on a straight run of four or more open cells. Every 11 to 16 s (by seed) a tram comes through with nobody in it.
- Warning 1.4 s: bell, then a coral band on the rails, half width 80. Leaving the band needs 0.70 s (way 101).
- It drives at 1500 cm/s. Hurts whoever stands on the rails: heroes 2.2 x hazard share, foes 5 x, and throws them off to the side. So one stands on the rails on purpose and steps off late.
- Rails are always visible, also between trams. The tram may not run while a chest or usable thing stands within 150 cm of the rails.
- Pieces: `SM_HazardTramRail` once per cell, `SM_HazardTram` one moving copy. `SM_HazardTram` is 320 long along X, both ends alike.

**Leak.** The glass has a crack above a worn stone ring. Every 7 to 10 s the sea comes in.
- Warning 1.0 s: drops, then a growing round shadow. Circle 170, needs 0.86 s (way 180).
- The column stands 0.5 s: 1.4 x share, water, push 420 outwards, leaves targets wet. Foes the same with the foes' share.
- Leaves a puddle of radius 170 for 8 s. Wet ground should count as water for the reactions trial (storm carries through it).
- Pieces: `SM_HazardLeak` always on the floor, `SM_HazardLeakJet` only while it falls (scale up from the top in 0.12 s).

### Four rooms with something to use
1. **Carousel** (`SM_Carousel`, room of at least 4 x 4 cells, once per floor). Pull the lever: after 0.8 s the horses swing out and go round for 6 s. Foes within 300 are hit every 0.5 s for 1.0 x a normal blow and thrown outwards; the hero is pushed but not hurt. Then 25 s rest. Foes shy away from a turning carousel for 2 s after the first hit, so luring them near is the trick.
2. **Clock tower** (`SM_ClockTower`, squares of the Quarter first). Pull the chain, once per floor: it strikes. Clockwork foes (Brass Usher, Chime Tender, Tin Warden, Wax Dancers) stand still for 3 s, all others are slowed by 30% for 3 s, bosses for 1 s. The hands then show the direction of the way out for the rest of the floor.
3. **Post tubes** (two `SM_PostTube`, at least 8 cells apart by the shortest way). Step in at one, 0.6 s, step out at the other. Not while a foe is within 250 of the mouth you use. Foes that chase you have to walk round. On arrival a puff pushes foes within 220 away.
4. **The Tin Orchestra** (`SM_Bandstand`, 520 wide, open towards +X, no collision of its own: build it from one low box). Wind the key: 8 s of music. A hero on the stage attacks 20% faster; every foe within 2000 comes to listen. When the music ends and nothing is left alive within 1200, a chest one rarity better stands on the stage. May be left alone without loss.

### Who lives here
People that live anywhere, plus Kelp Hound, Star Owl, Cinder Moth (the lamps draw it) and Rust Boar. No jellies, eels, crabs or urchins: it is dry.

New rows, in the order of the foe table:

| Foe | health | hit | xp | speed | radius | half height | weight | cost | from floor | animal |
|---|---|---|---|---|---|---|---|---|---|---|
| Tin Warden | 88 | 14 | 13 | 250 | 40 | 95 | 1.0 | 1.8 | 36 | no |
| Shutterback | 150 | 19 | 15 | 300 | 58 | 60 | 0.9 | 2.2 | 36 | yes |
| Wax Dancers (each of two) | 64 | 12 | 9 | 360 | 34 | 92 | 0.9 | 1.2 | 37 | no |

"Needs" below is reaction plus the way out at 500 cm/s from `GloamFair`, for the normal foe and for an elite with growth 1.2. The warning is never shorter than the elite's need.

**Tin Warden.** A tall tin constable with a lamp for a face. Walks a fixed round. The cone of its lamp (900 long, 50 degrees) lies on the floor. Outside the cone it does not see you.
- *Whistle*, when it sees you, once: 1.2 s, no harm; then up to four foes within 1400 know where you are. Any stagger stops it. The best foe to kill first or to walk round.
- *Baton*: circle 150. Needs 0.82 / 0.88 s, warns 0.95 s.
- *Lantern dash*: line 700 long, half width 60. Needs 0.66 / 0.69 s, warns 0.80 s. Afterwards it winds itself up for 1.4 s and can be struck freely.

**Shutterback.** A broad beast that carries a little house. Sitting still it is a doorway or a pile of hat boxes: only two eyes behind the shutters give it away, and the ticking of the town is missing round it.
- *Good evening*: when you come within 320 or strike it, the shutters fly open, 0.9 s without harm.
- *Slates*: three slates from its roof, circles of 90 at and beside you, 0.25 s apart. Needs 0.70 / 0.74 s, warns 0.85 s each.
- *Bite*: a lunge of 380. Needs 0.72 / 0.74 s, warns 0.85 s.
- *Shut*: closes for 2.5 s, 60% less harm from the front. The back door never shuts.
- Never disguised within 500 of the arrival point or beside a chest.

**Wax Dancers.** Always two, joined by a thread of light. One of them moves so that you stay between them.
- *Thread*: the line between them, half width 40, only if they are 300 to 900 apart. Needs 0.62 / 0.64 s, warns 0.80 s, burns 0.5 s. Step out sideways, or stand so that a wall is between them: the thread does not go through walls.
- *Pirouette*: circle 130 round one of them, the other rests. Needs 0.78 / 0.83 s, warns 0.90 s.
- Ember makes them soft: 3 s, 30% more harm, 30% slower, no thread. Frost makes them brittle in the reactions trial.
- When one falls, the other bows for 1.5 s, then dances alone and 20% faster, without the thread.

## 2. The Sleeper

Below the pumps something lies asleep that is older than the sea wall. It swallowed the way down, and nobody has noticed that they walk through it now. It is well. It is not hurt by what happens in it, and the picture never shows blood, wounds or slime: folds, pearl, ivory and honey light.

### Light and colour
- Light comes from inside the walls: honey behind thin skin. No flames. Soft plum shade, hardly any sun.
- Lining plum and rose, ribs ivory, floor darkest of all, so that coral warnings stand out.
- **Breath**: every 16 s, 2 s in, 2 s out, then still. While it breathes, mist and loose things drift along the long side of the floor. Whoever walks with it is 12% faster, against it 12% slower, foes too. Lamps brighten by 15% on the way in. It starts 1 s after a deep sound, never during a boss.
- Sound: one heartbeat every 4 s, muffled footsteps, now and then a word that is almost a word.

### Pieces (modelled)
| Piece | Name | What it is |
|---|---|---|
| Floor | `SM_Maw_Floor` | dark pads pressed together |
| Second floor | `SM_Maw_FloorAlt` | small pads with pearls between |
| Path | `SM_Maw_FloorPath` | ivory slats over a trough |
| Wall | `SM_Maw_Wall` | hanging folds, two ribs, light in the creases |
| Second wall | `SM_Maw_WallAlt` | a window of thin skin with branching vessels |
| Low wall | `SM_Maw_WallLow` | a ridge with blunt ivory pegs |
| Pillar | `SM_Maw_Pillar` | five cords twisted together |
| Light | `SM_Maw_Light` | nodding stalk with three drops of light |
| Big | `SM_Maw_Big` | bow of a swallowed boat |
| Tall | `SM_Maw_Tall` | fronds of baleen |
| Low | `SM_Maw_Low` | stomach stones, some turned to pearl |
| Clutter | `SM_Maw_Clutter` | a boot, a spoon, a bottle, coins, small bones |
| Breakable | `SM_Maw_Breakable` | a sac that keeps a dream |

### Two hazards
**Gulp** (`SM_HazardGulp`). A rosette of folds in the floor with ivory pegs round it.
- It opens when anyone comes within 260, then rests 6 s. For 1.6 s it pulls towards the middle at 140 cm/s within 260 (coral circle 150 fills up), then snaps: 1.6 x share within 150.
- Way out from the middle 160. Against the pull 360 cm/s are left, so it needs 0.95 s of the 1.6 s.
- Foes caught take five times that; small ones (weight class of a Siltling) are swallowed and come out 1 s later, thrown at whoever is nearest, dazed 1.5 s.
- Every third snap spits something out: coins, a flask, very rarely an item.

**Sour Spring** (`SM_HazardSour`). Little craters that well up. Pale green, never coral, because it is ground to avoid and not a blow.
- The pool grows from 60 to 220 in 2.5 s (64 cm/s, so walking is enough), stays 3 s, shrinks in 1.5 s, rests 5 s.
- 0.35 x share every 0.5 s; armour 20% lower for 4 s, for foes too. A foe softened in the pool is the reason to fight beside it.

### Four rooms with something to use
1. **Sleeping Heart** (`SM_SleeperHeart`, room of at least 4 x 4 cells, once per floor). Strike it: one beat. Everything within 420 is pushed out, foes take 1.2 x a normal blow and are staggered 0.6 s. At most one beat every 3 s; it can be struck as often as you like. The best place on the floor for a last stand.
2. **Nerve Harp** (`SM_NerveHarp`). Stroke it, once: every hidden wall within 3000 lights up on the map and in the wall, and foes behind it cry out. If there is none, the way to the nearest chest is shown instead.
3. **Swallowed Ferry** (`SM_SwallowedFerry`, 640 long, needs a room of at least 5 x 4). Blow the horn, once: the Sleeper coughs. Foes within 900 are staggered for 2 s, loose things slide, and a chest falls from the dark beside the ship. After 6 s the noise brings a group of foes worth 1.5 x a normal one.
4. **Dream Pool** (`SM_DreamPool`, flat, one can walk through it). Look into it, once per floor: a mist copy of the hero steps out and fights beside you for 15 s with 40% of your harm. It uses the last skill you used. It may reuse the copy of the mirror duel, on the hero's side.

### Who lives here
People that live anywhere, plus Bell Jelly, Lantern Crab, Gutter Eel, Glass Urchin and Ink Ray. No hounds, boars, owls or moths.

| Foe | health | hit | xp | speed | radius | half height | weight | cost | from floor | animal |
|---|---|---|---|---|---|---|---|---|---|---|
| Cling Lamprey | 34 | 8 | 5 | 400 | 28 | 26 | 1.5 | 0.7 | 41 | yes |
| Pearl Digger | 84 | 15 | 13 | 240 | 40 | 90 | 0.9 | 1.9 | 41 | no |
| Dreamcalf | 120 | 10 | 14 | 120 | 60 | 70 | 0.6 | 1.8 | 42 | yes |

**Cling Lamprey.** A ribbon with a round mouth and a pearl for an eye. Comes in threes along the walls.
- *Leap*: circle 80 where it lands. Needs 0.68 / 0.71 s, warns 0.80 s. If it misses it lies on its back for 1.2 s.
- *Cling*: no harm at once; the hero is 15% slower for each one that holds on (three at most) and loses 0.25 x its hit each second. A dodge shakes all of them off, so does any hit that staggers. After 4 s it lets go by itself. The hint on the screen is the dodge button.

**Pearl Digger.** One of the people who came to mine the Sleeper for pearls and stayed. Lamp on the cap, a sack of stones.
- *Lob*: a stomach stone, circle 130 at your place. Needs 0.78 / 0.83 s, warns 1.0 s in flight. The stone stays and can be struck: it rolls 600 in the direction of the blow and hits foes for 1.0 x a normal blow.
- *Down and up*: dives into the folds (0.4 s, may be hit), a hump follows you at 420 cm/s for at most 2.5 s, then stops: circle 150. Needs 0.82 / 0.88 s, warns 0.95 s after it has stopped.
- *Nacre*: gives another foe a shell worth 20% of its health for 8 s. Storm breaks it at once.

**Dreamcalf.** A pale young thing that walks in its sleep. Harmless, no warning colour, no lock-on until it is hit.
- If it is hit it wakes: three echoes, each with a quarter of its health. Only one casts a shadow. Strike that one and all three are gone.
- *Rush* of an echo: needs 0.72 / 0.75 s, warns 0.90 s, one echo at a time.
- *Sigh*: circle 200, only the one with the shadow. Needs 0.92 / 1.0 s, warns 1.1 s; slows by 40% for 2 s, little harm.
- **Left alone** until its room is clear, it lies down and leaves a pearl: a charm or gem one rarity better than the floor would give. A choice, and written nowhere but in its codex page.

## 3. Bosses
No new boss is asked for here. Until there is one, let the Orphan Engine and the Lampwright come first in the town, Mother Nacre and Choirmaster Ebb first in the Sleeper. Two ideas for later: the **Mayor of Tin**, who plays the town's four machines against you; the **Dream**, a room in which the floors you have already seen come back out of order.

## 4. Two new floor shapes, for every region
In `World/GloamLayoutShapes4.*`. They take the place of an older shape on some plain floors, never of boss floors or moorings.

**The Long Cut.** A channel two to three cells wide winds through the whole floor. Quays on both banks, two to five bridges two cells wide, a room at each end of every bridge, on large floors a basin with an island. One can see and shoot across and not walk across. In the town a canal, in the Sleeper a gullet, in the Boiler Deeps a stream of fire, in the Star Vault a gap.

**The Quarter.** Blocks and lanes: three to six by three to six blocks, lanes two cells wide with bends and some missing, squares at crossings, houses inside the blocks with one or two doors. Many ways round, so one can always break a chase and be surrounded too.

`Gloam.Trial.Shapes`: 0 off, as in round three (default). 1 mixes them in by seed: half of the Long Galleries become a Long Cut, half of the Hives a Quarter. 2 shows only the Long Cut, 3 only the Quarter. The same seed always gives the same floor for the same setting.

Checked with a Python copy of both recipes, 300 seeds each on floors 1, 8, 20, 41 and 60: all connected, all with a loop, enough rooms, a far exit, a secret and a vault. That is a check of the recipe, not of the C++.

| average, floor 1 to floor 60 | rooms | loops | open cells |
|---|---|---|---|
| Long Cut | 9.3 to 30 | 2.8 to 5.4 | 358 to 883 |
| Quarter | 9.3 to 30 | 6.3 to 28.8 | 454 to 1486 |

## 5. Looks, ready to paste
Rows for `Looks[]` in `World/GloamFloorBuilder.cpp`. First guesses; not seen in the engine. Pale ground needs little exposure (compare the Glass Reef), so begin with these and move only `Bias` and `KeyLux`.

```cpp
			// Bellglass Town: a low warm sun and plum shade; the sun does more than the lamps.
			{ TEXT("Town"), FLinearColor(0.030f, 0.020f, 0.034f), FColor(226, 204, 196), 0.014f,
				FLinearColor(1.00f, 0.72f, 0.36f), FLinearColor(0.45f, 0.85f, 0.80f), 62.f, FLinearColor(1.00f, 0.62f, 0.25f), FLinearColor(0.20f, 0.30f, 0.62f),
				FLinearColor(0.46f, 0.46f, 0.80f), 2.2f, FLinearColor(1.00f, 0.78f, 0.50f), 3.6f,
				FVector4(1.06, 1.06, 1.06, 1.0), FVector4(1.05, 1.05, 1.05, 1.0), FVector4(1.02, 1.0, 0.99, 1.0), 0.65f, 0.3f,
				EGloamSurface::Stone, EGloamSurface::Stone, EGloamSurface::Stone },
			// The Sleeper: honey light from inside the walls, hardly any sun.
			{ TEXT("Maw"), FLinearColor(0.026f, 0.012f, 0.020f), FColor(226, 190, 188), 0.036f,
				FLinearColor(1.00f, 0.70f, 0.38f), FLinearColor(1.00f, 0.56f, 0.52f), 78.f, FLinearColor(1.00f, 0.66f, 0.34f), FLinearColor(0.62f, 0.34f, 0.14f),
				FLinearColor(0.66f, 0.50f, 0.72f), 2.3f, FLinearColor(1.00f, 0.86f, 0.80f), 1.2f,
				FVector4(1.10, 1.10, 1.10, 1.0), FVector4(1.04, 1.04, 1.04, 1.0), FVector4(1.03, 0.99, 1.0, 1.0), 1.00f, 0.7f,
				EGloamSurface::Silt, EGloamSurface::Silt, EGloamSurface::Wood },
```

All pieces use materials that exist. If graphics memory ever allows two more, these would gain most: **Plaster** (cream, hand-smoothed; today Shell) and **Lining** (plum, softly shining; today Coral, which looks a little grey on the art sheets).

## 6. How to switch the regions on
Nothing below is done. In this order:

1. **Pieces.** Copy the 40 FBX files from `Art/Export4` to where the importer looks, and include `GloamMeshListWorld4.inl` wherever `GloamMeshListWorld3.inl` is included. Do the same in `read_mesh_list` of `kit_common.py`, or the older checks do not know them.
2. **Enum.** `EGloamBiome`: `BellglassTown, TheSleeper` before `Count`, at the end. Saved numbers of the present seven do not move.
3. **Tables that must have one row for each region**: `Looks` and the wet share in `GloamFloorBuilder.cpp`; voices in `Rules/GloamVoices.cpp`; weather in `Rules/GloamMotes.cpp`; three places in `Rules/GloamFx.cpp`; `World/GloamBreakables.cpp` (two places); `World/GloamCritters.cpp` (two places); region names in `Rules/GloamTables.cpp`. Two of them stop the compiler if a row is missing, the others do not: search for `EGloamBiome::FrostedPumps`.
4. **Which floors.** `BiomeFor` in `Rules/GloamRules.cpp` counts with `Count`. With nine regions the present round of 35 floors becomes 45: **heroes who are past floor 35 will find other regions on their next floors.** Nothing saved breaks, but say it to the player. `GloamRulesTests.cpp` near line 1144 expects seven. DESIGN_V4 lets the chart choose the region from floor 36 on, one for each road. If that comes, the two new ones should be guaranteed on one of the first three roads after floor 35, and the counting in `BiomeFor` can stay at seven.
5. **Rooms.** `InAll` in `GloamLayout.cpp` is 127 for seven regions, 511 for nine. The eight new rooms are rows of their own: town bit 128, Sleeper bit 256.
6. **Hazards.** Today one kind per region. Two kinds each need a choice by seed in `Fill` of `World/GloamHazards.cpp`. The tram needs a straight run of four open cells and moves; it should be an actor of its own.
7. **Foes.** Six kinds at the end of `EGloamFoeKind`, rows from the tables above, models, attacks. The old animals get `| Town` or `| Maw` as listed.
   DESIGN_V4 also wants for each region a part to collect, a page in the codex and at least one foe group. Suggested parts: **Town Tin** (sure line: attack speed) and **Sleeper Pearl** (sure line: life on kill). Groups: a Tin Warden with four Brass Ushers; a Pearl Digger with three Cling Lampreys and a Lantern Crab.
8. **Name of the floor.** `StyleLine` in `GloamGameMode.cpp` still says "The Long Galleries" and "The Hive" for the new shapes. `GloamShapes4::ShapeFor` and `ShapeName` give the right words.
9. **Tall things.** Carousel, clock tower, bandstand, ferry and heart are higher than 170 and can hide the hero: they must fade like tall props do, or stand on the far side of the room.

## 7. The pieces
`Tools/blender/kit_world4.py` draws them, `Tools/blender/make_kit4.py` builds them (its head explains the options), `Art/Export4/manifest_world4.json` has the numbers, `Docs/ArtSheets/sheet_region_*.png` the pictures. Floors have 2,800 to 8,400 triangles, walls 3,200 to 7,000, props 2,000 to 9,100, things to use 4,900 to 14,900, hazards 1,400 to 10,300. The limit of the kit is 15,000.
