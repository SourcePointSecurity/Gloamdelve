# GLOAMDELVE version three

This adds to `DESIGN.md` and `DESIGN_V2.md`; where they differ, this file wins. `DESIGN.md` section 14 (rules for all packages) still applies, and so does the rule that everything is our own: do not name, copy, trace or imitate anything from an existing game.

Status when written: version two is built, tested and packaged. It must keep working. **Heroes saved by versions one and two must still load with everything they own.** Saved enums and node ids are saved by name: add at the end, never rename. SaveVersion stays 1; new fields load as their defaults and `Repair` fills them.

## 0. What the player asked for

"Add more complexity and make the game better and better ... more characters, art, animation, better graphics, more fluid controls, more and more stuff."

What testing version two showed to be weakest, which this round also fixes:
- Between bosses there is no place to breathe, spend, store or meet anybody.
- Two heroes of one class play alike: skills grow, but there is no choice in how a skill works.
- Skills wait for one another, and a blow has little weight.
- Bosses share one empty arena. Their entrance has no moment.
- The Harrier's draw hand sits high with no arrow in it. The Wizard's rear heel goes slightly through the robe at a jog. Heat haze is missing. The beast hunt has no map marker. Sparks and smoke inside a burst are hard to see. The Boiler floor's orange can hide coral warnings. The Reef looks pale. Masteries have no direct button in play.

## 1. Fluid controls (package 2, with 7 and 8)

The aim: the hero does what the thumb says at once, and nothing pressed is lost.

- **Every press is remembered** for 0.25 s, dodge and skills alike. The newest press wins.
- **Cancel windows**: each cast has a wind-up, a strike and a recovery. Dodge cancels all of it except the strike frame. Any other skill, and walking, cancels the recovery. `FGloamSpellNumbers` is unchanged; the times live in the kits and the caster.
- **Walking while casting**: 70% speed during a cast instead of standing, 100% as soon as the strike is out. Heavy skills that rush, spin or slam keep their own movement.
- **Start and stop**: full speed within 0.10 s, stopped within 0.12 s, turning within 0.08 s, without sliding feet.
- **Hold to repeat** works for every skill that has no cooldown running, not only the basic attack.
- **Lock-on**: pressing the right stick (R3, keyboard T) locks the nearest foe to the aim, elites and bosses first. A small ring marks it. A flick of the right stick moves the lock, R3 again lets go, and it goes to the next foe within 700 when the target falls. Soft aim assist stays for those who do not use it.
- **L3** (keyboard X) opens Masteries when points are unspent, else shows the map for as long as it is held.
- **Weight**: hit stop of 0.03 s on a crit or a heavy blow and 0.06 s on an elite's fall, only on the hero and the victim and never on the whole world; at most one every 0.15 s. Camera kick along the blow. Rumble by weight. Options: `bHitStop`, `bLockOn`.
- **Camera**: leads 180 cm toward the aim, pulls back 12% when more than 10 foes are awake near the hero, or at a boss; springs without wobble.

## 2. Two new classes (package 3; bodies by 8; icons by 6)

Same rules as in V2 section 1: package 1 writes the text and numbers, package 3 implements exactly that text.

### 2.1 The Wickblade (fast melee)
A lamp thief with two hooked knives whose edges burn. Gauge: **Flow**, 0..100, starts empty; +8 for each skill that differs from the one before it, +2 per hit; drains 8 per second after 3 s without a hit. Damage +0.4% per point of Flow. BaseHealth 92, 9 per level, speed 575. Weapon: Wick Knives (both hands, hold `Knives`).

| Skill | Unlock | Element | Damage | Flow | Cooldown | Shape | Rank 5 | Rank 10 |
|---|---|---|---|---|---|---|---|---|
| Wick Cut (basic) | 1 | Ember | 0.7 | builds | 0.26 s per cut | four-cut combo, arc 170 long, 110 degrees; the fourth crosses both knives for 1.6 | the fourth scorches | cuts reach 60 further at 60 Flow or more |
| Flicker Step | 1 | Force | 1.6 | 10 | 4 | blink behind the target within 700 and strike; cannot be hurt on the way | resets if it kills | leaves a double that repeats the strike |
| Lamp Toss | 2 | Ember | 0.9 | 15 | 5 | throws a lamp 900 that spins in place 2 s, radius 160, hits every 0.4 s | the lamp returns through foes | two lamps |
| Heel Turn | 4 | Force | 2.2 | 15 | 6 | leap back 420 and throw 5 knives over 60 degrees | knives bleed: 0.2 per 0.5 s for 3 s | gives 1 s of +50% crit chance |
| Gutter Out | 6 | Volt | - | 20 | 14 | unseen for 3 s; the next hit is a crit for +100% | foes left within 250 are chilled | kills while unseen add 1 s |
| Hook and Pull | 8 | Brine | 1.8 | 15 | 7 | chain 1000: small foes fly to the hero, large ones pull the hero to them | staggers | then an arc of 1.5 at the end |
| Thousand Wicks | 11 | Ember | 0.55 a cut | 40 | 16 | 10 cuts in 1.2 s jumping among foes within 500; cannot be hurt | 14 cuts | the last cut bursts, circle 260 of 2.0 |
| Last Light | 14 | Ember | 5.0 | 60 | 18 | marks a foe for 4 s, then bursts for 5.0 plus 30% of the damage it took meanwhile | marks 3 foes | the burst spreads scorch to all in 400 |

### 2.2 The Clockwright (builder and summoner)
A repairer of the great orrery who fights through small machines. Gauge: **Tension**, 0..100, starts full, +7 per second, +4 when a machine kills. BaseHealth 95, 10 per level, speed 510. Weapon: Winding Key (one hand). At most **6 machines** at once, the oldest folds up first. Machines are `AGloamMachine` (package 3): cheap, no navigation for the standing ones, and they count `CompanionScale`.

| Skill | Unlock | Element | Damage | Tension | Cooldown | Shape | Rank 5 | Rank 10 |
|---|---|---|---|---|---|---|---|---|
| Rivet Shot (basic) | 1 | Force | 0.95 | gives 3 per hit | 0.36 s | bolt 2000 cm/s, range 1300; machines favour what it hits | rivets stick, three burst for 1.0 | every fourth shot also winds a machine: +30% rate for 3 s |
| Spitter Turret | 1 | Force | 0.5 a shot | 25 | 5 | stands 20 s, shoots every 0.5 s within 900 | twin barrels | the last shot of its life is a 240 burst of 2.0 |
| Clockwork Mice | 2 | Ember | 1.7 each | 20 | 6 | 3 mice run at foes and burst, circle 160 | 5 mice | burst mice leave embers 3 s |
| Coil Post | 4 | Volt | 0.8 per 0.8 s | 25 | 8 | a post for 15 s; an arc joins posts within 800 and strikes all between | arcs slow | three posts close a triangle that hurts all inside |
| Overwind | 6 | Force | - | 30 | 16 | 6 s: machines work 60% faster and the hero casts 25% faster | heals machines fully | at the end machines give a burst of 1.2 each |
| Walking Engine | 8 | Force | 1.6 a blow | 40 | 20 | a waist-high walker follows and fights for 25 s, health 80% of the hero's | also stomps, circle 220 | stays until it falls |
| Magnet Crank | 11 | Brine | 1.2 per 0.5 s | 30 | 12 | pulls foes in 450 to a point for 2.5 s | also pulls loose items to the hero | ends with a slam of 3.0 |
| Great Orrery | 14 | Volt | 0.9 a pass | 60 | 20 | brass planets circle the hero for 8 s in three rings, up to radius 520 | five planets | the planets fall at the end, 4 bursts of 2.5 |

### 2.3 Masteries for them
As in V2 section 2: three branches of five stat nodes, a keystone and an endless node.

| Class | Branch | Keystone |
|---|---|---|
| Wickblade | Edge | Bleeding Light: a crit makes the foe take 15% more damage for 4 s |
| | Shadow | Afterimage: Slipstep leaves a double that foes attack for 1.5 s |
| | Flow | Never the Same: five different skills in a row make the sixth free and +60% |
| Clockwright | Works | Second Shift: a machine that ends its life has a 30% chance to stay again |
| | Spring | Tight Spring: at full Tension the next machine is built twice |
| | Orrery | Common Centre: +4% damage for each machine standing |

### 2.4 New Storied powers
FourthKnife (Wickblade weapon): Heel Turn throws 9 knives. WarmShadow (boots): Flicker Step has two charges. TwinWicks (gloves): Lamp Toss follows the hero. LongFuse (chest): Last Light's burst also heals 10%. SpareParts (Clockwright weapon): turrets drop a mouse when they end. IronNursery (chest): two Walking Engines. LiveWire (gloves): Coil Post arcs jolt. PocketSun (helmet): Great Orrery scorches.

## 3. Lenses: choose how a skill works (packages 1, 2, 3, 6)

The answer to "more complexity". A **lens** is ground glass set into a skill. Each skill has **one lens place, a second at rank 8**. Lenses drop from elites, bosses, chests and bounties, and can be ground from filings at the Mooring. They are kept in a tray (`FGloamHeroSave::Lenses`, at most 60), not in the pack. Two of one kind and quality join into the next quality (1 to 5). Setting and taking out are free. No skill takes two of one kind.

| Lens | Effect at quality 1, then per quality |
|---|---|
| Broad | area and arc +15%, +5 |
| Long | range and duration +20%, +5 |
| Split | +1 projectile, body, machine or jump, damage of all -18%, +4 |
| Swift | cooldown -10%, -3 |
| Heavy | damage +18%, +5; cost +25% |
| Thrifty | cost -20%, -6 |
| Hungry | 1.5% of damage dealt comes back as health, +0.5 |
| Echo | 12% chance to cast again for nothing after 0.3 s, +4 |
| Ember, Brine, Volt | the skill changes to that element, damage +6%, +4 |
| Gather | pulls foes 120 toward the middle of the hit, +40 |
| Shatter | foes that fall to this skill burst for 0.6, +0.2, circle 200 |
| Guard | casting gives a ward of 3% of health for 4 s, +1.5 |

`GloamRules::Tuned(const FGloamHeroSave&, EGloamSpell, int32 Rank)` returns `FGloamSpellNumbers` with number lenses applied plus an `FGloamLensEffect` for the rest. Every cast in every kit goes through it. A lens that can do nothing for a skill (Split on a shout, say) is refused by `GloamRules::LensFits`, which the screen shows greyed out.

## 4. Item sets and deeper gear (packages 1 and 6)

- **Sets**: rarity `Matched` (deep teal), from floor 10. Eight sets of 4 pieces; 2 worn give a stat bonus, all 4 give a power (`EGloamSetPower`). Two sets for everybody: *The Night Watch* (4: a kill at full health gives 3 s of +25% damage), *Salvor's Luck* (4: chests and elites drop one more item). One per class: *Astronomer's Vigil* (Wizard: Lodestar drops a second star), *Drowned Choir* (Bellwarden: Bell Slam repeats Deep Toll at 40%), *Old Huntress* (Harrier: the hound strikes with every Fan Volley), *Snuffed Lamp* (Wickblade: Gutter Out resets Flicker Step), *Master's Bench* (Clockwright: at most 9 machines), and *Kelp King's Court* for everybody (4: a third of the chill, scorch and jolt damage dealt to the hero is dealt back).
- **Bench**: may also re-roll one line of an item (price grows each time) and raise an item to the hero's level.
- **Compare**: the satchel shows damage per second and toughness up or down for the marked item, not only single stats.
- New bases: `WickKnives`, `HookKnives`, `GlassStilettos`; `WindingKey`, `RivetGun`, `SpringHammer`; off-hands `SnuffLamp`, `ThrowingBelt`, `ToolRoll`, `GearCase`. Held meshes `SM_Held<Id>` by package 8.

## 5. The Mooring: a home with people in it (packages 5, 4, 6, 9)

A small harbour of rafts, ropes, lamps and an old diving bell hanging over dark water, built by hand in code as its own layout (`EGloamFloorStyle::Mooring`, floor number stays the hero's, no foes, no hazards). The hero starts there on Continue and New Hero, may return from the Pause screen when no foe is awake within 1500, and passes through it after each boss. The bell goes down: to the current floor, or to any fifth floor already reached. Loading it must take under a second. It is optional: from the hatch the player may always go straight on.

People (all on `UGloamBody`; each has idle acts, turns to look at the hero, and 8 to 12 short lines of our own shown as captions, picked without repeating, some depending on depth, class, last death or last boss):
| Who | Does |
|---|---|
| Orla Quill, chart keeper | the bell: choose where to go; the Tide (section 6) |
| Bram Copperwright, smith | the bench: raise, re-roll, salvage all |
| Pell, lens grinder | grind and join lenses |
| Marrow, ragpicker | trader with 8 offers, and buys nothing: salvage is Bram's |
| Old Tobit, diver | stash of 120 places **shared by all heroes** (own save file `Stash.sav`, with a backup, never lost when a hero is deleted), tells about the next boss |
| Your other heroes | up to 3 of the player's other saved heroes sit by the fire with their names |

Also there: cats, gulls, fish that jump, a fire, a gramophone that plays the generative music, weather over the water.

## 6. Tides: how hard, and why go deeper (packages 1, 5, 6)

- **Tide 0 to 10**, chosen at the Mooring; tide N+1 opens after a boss is beaten at N. Each: foes +22% health, +12% damage, xp +15%, luck +8%. From tide 2, one **omen** per floor, from tide 6 two.
- **Omens** (`EGloamOmen`): FloodedFloor (all wet: brine +30%, volt jumps), LongNight (dark, bright elites, +25% xp), Swarming (+40% foes, -25% health), GlassBones (all damage +40%, dealt and taken), HungryDark (standing still for 3 s hurts), IronShoal (one trait more on every elite, one item more from each), SwiftTide (foes 20% faster, hero 10%), QuietBells (cooldowns +20%, damage +25%). Shown on arrival and on the map.
- **Contracts**: three at Orla's, each over several floors (fell 5 elites with one skill, take a boss without a tonic, find 3 secrets, reach floor N in tide T). Rewards: lenses, matched items, filings. New ones each time one is done.

## 7. Foes, bosses and places

### 7.1 Foes (package 4)
| Foe | Health | Damage | Xp | Speed | Radius / half height | Cost | From | Biomes | Behaviour |
|---|---|---|---|---|---|---|---|---|---|
| Bell Jelly (animal) | 44 | 11 | 8 | 180 | 50 / 80 | 1.1 | 4 | Halls, Kelp, Reef | floats, trails threads that jolt; when struck, drifts away and stings in a ring |
| Rust Boar (animal) | 130 | 20 | 13 | 380 | 58 / 60 | 2.0 | 8 | Boiler, Halls | paws the ground 0.8 s, charges 1100; stunned for 1.5 s when it meets a wall |
| Mirror Eelets (animal) | 18 | 8 | 4 | 460 | 22 / 24 | 0.5 | 13 | Reef, Star | a school that moves as one; copies the hero's last element as resistance |
| Star Owl (animal) | 58 | 14 | 11 | 420 | 44 / 90 | 1.5 | 17 | Star, Kelp | perches out of reach, swoops in a line, silent; its shadow is the warning |
| Shield Bailiff (person) | 120 | 14 | 14 | 220 | 42 / 94 | 2.2 | 7 | all | door shield stops shots from the front and covers those behind; shield bash |
| Wick Priest (person) | 62 | 12 | 15 | 240 | 36 / 92 | 2.0 | 12 | Boiler, Star | links to two foes: they take 60% less until a link is broken by felling or staggering the priest |
| Bomb Runner (person) | 30 | 24 | 8 | 420 | 34 / 88 | 1.0 | 10 | Boiler, Halls | runs in with a barrel, burst 260 after 0.9 s; hurts foes too; knock it back at them |
| Choirmaster Ebb (boss) | 2000 | 21 | 100 | 240 | 80 / 170 | - | boss | all | conducts: four phases of patterned rings, cones and lines to a beat that quickens; sings back the fallen |
| The Orphan Engine (boss) | 2300 | 23 | 100 | 200 | 170 / 200 | - | boss | all | a walking boiler: vents steam lanes, throws coal, its legs can be broken one by one and each changes how it moves; core opens after |

New traits: **Mirrored** (every 6 s throws back shots for 1.5 s, clearly shining), **Volatile** (bursts 1.2 s after its fall, circle 260), **Chained** (two elites joined by a burning line). Champions: packs of 3 elites from floor 12.

**Bosses, all of them**: an entrance of at most 2.5 s (name, camera, roar; A skips it), arenas with their own shape and pieces that change at 66% and 33%, warnings that can always be escaped at base speed, and a shower of loot. Drops at least one lens.

### 7.2 Places (packages 5 and 9)
- **Two biomes**: `InkArchive` (flooded stacks of books, paper lanterns, falling pages, ink that moves; hazard: ink hand that grabs a foot) and `FrostedPumps` (iced pumps and pipes, breath in the air, aurora through a cracked roof; hazard: ice that slides and icicles that fall). Floors 26 to 35, then mixed with the others.
- **Rooms worth stopping in**: at least 20 new set pieces, in all biomes, among them a tilting raft room, a lift that goes down while foes come, a whale skeleton, a room with a turning light that wakes what it touches, a theatre, a frozen fountain. Objects more than props: switches, valves, oil that burns, water that carries volt, barrels that roll, chandeliers that fall when shot.
- **New events**: `DrownedChoir` (keep three bells ringing), `Smuggler` (guard a cart to the hatch), `MirrorDuel` (a copy of the hero with the hero's skills), `Cartographer` (find 3 marks, the map opens).
- Beast hunt marker and Boiler warning contrast as in section 0.

## 8. Look, sound, animation

- **Light and surfaces** (9): wet stone that mirrors lamps, moss and grime in corners by curvature, three kinds of trim per biome, decals (cracks, puddles, stains, symbols) scattered by rule. Reef darker with stronger crystals. Steam and heat haze by refraction. Prefer richer materials to more textures: **graphics memory is nearly full on this computer**. New textures together at most 180 MB as cooked, 1024 unless a body needs 2048; the pools in `DefaultEngine.ini` stay as they are.
- **Effects** (7): each skill gets its own shape and rhythm, not a coloured disc. Foes fall in ways that fit the killing element (ash, ice chips, sparks, thrown bodies). Elite fall: slow bright burst. Loot beams by rarity. Blood stays off.
- **Animation** (8): turn in place, start and stop steps, lean, cast poses per skill family, knife combos, idle acts after 6 s, victory act after a boss, getting up. Fix the draw hand, the arrow and the robe heel. New bodies: `SK_Wickblade`, `SK_Clockwright`, `SK_Bailiff`, `SK_Priest`, `SK_Runner`, `SK_Choirmaster`, `SK_Orla`, `SK_Bram`, `SK_Pell`, `SK_Marrow`, `SK_Tobit`. The five of the Mooring may share one base with different heads, clothes and proportions.
- **Sound** (7): as V2 section 6 for all new skills, foes, people (wordless murmurs), the Mooring's own music and water.

## 9. Frame time, memory, loading

As V2: at most 12 ms at 1600 x 900 with 40 awake foes, floor load under 2.5 s. Art of a region is released on every floor change (`UGloamAssets::Forget`); hold no mesh or material pointers of your own past `ClearFloor`. Growth of process memory over 20 floors under 150 MB.

## 10. Work packages

As in V2 section 8: same nine packages, same owned files, same rule that nobody runs the compiler and nobody touches files of another. New files belong to the package whose section names them:

| # | Also owns |
|---|---|
| 1 | `Rules\GloamLenses.cpp`, `Rules\GloamSets.cpp`, `Rules\GloamStash.cpp`, `GloamStash.h` |
| 2 | `Hero\GloamLockOn.*` |
| 3 | `Hero\GloamWickKit.*`, `Hero\GloamWrightKit.*`, `Hero\GloamMachine.*` |
| 4 | new files in `Foes\` |
| 5 | `World\GloamMooring.*`, `World\GloamFolkOfMooring.*`, `World\GloamSetPieces.*`, `World\GloamOmens.*` |
| 6 | new files in `Ui\` for the lens tray, the bell, the stash and contracts |
| 7, 8, 9 | as before |

The lead writes `GloamTypes.h`, `GloamMeshList.inl` and the shared declarations first, so all names in this file exist before the packages start.

Every package that writes C++ also adds automation tests named `Gloamdelve.<Area>.<Name>` for its rules where they can run without graphics, and one console command per new thing so that a tour can show it.

## 11. Names and seams, so nobody waits

- World pieces and machines: `GloamMeshListWorld3.inl` (frozen). Biome sets are `Ink` (InkArchive) and `Frost` (FrostedPumps). `make_kit.py` reads rows as text, so it must also read that file. Package 9 makes every row in it, package 5 and package 3 place them, the stand-ins show until they exist. If time runs short, package 9 makes the biome sets and the Mooring first, then the machines, then room pieces.
- Foe parts: package 4 in `GloamMeshListFoes.inl`. Held things: package 8 in `GloamMeshListHeroes.inl`. Icons by package 6: `T_Spell_<Enum>` for 16 skills, `T_Lens_<Enum>`, `T_Class_<Enum>`, `T_Item_<Id>`, `T_Omen_<Enum>`, `T_Tab_<Screen>`.
- Bodies of people: `SK_Wickblade`, `SK_Clockwright`, `SK_Bailiff`, `SK_Priest`, `SK_Runner`, `SK_Choirmaster`, `SK_Orla`, `SK_Bram`, `SK_Pell`, `SK_Marrow`, `SK_Tobit`. When `Dress` returns false use a body that exists (`SK_Wizard`, `SK_Diver`, `SK_Cantor`). `BodyMesh` in the class rows of package 1 names the first two.
- Colours when a lens changes an element: take the element from the hit, never from the skill row.
- **Who applies what.** Package 1: lens numbers, set stats, `SetMask`, tide and omen formulas, saves. Package 2: echo, leech, ward, gather and shatter lenses for every class in `UGloamSpellCaster::Strike` and `Release`; hit stop, camera, lock-on; the Wizard's set power. Package 3: `Split` in its own kits where `Count` is not used; set powers of the other four classes; `NightWatch` and `KelpKing` belong to package 2. Package 4: `Mirrored`, `Volatile`, `Chained`; `SpawnFoe` still multiplies tide and omen shares in (package 5). Package 5: `SalvorsLuck`, omens on the floor, contracts from the world, lens drops, the Mooring's flow. Package 6: screens call the functions of `UGloamHero`, `UGloamStash` and `AGloamGameMode` only.
- `EGloamFloorStyle::Mooring` must never come out of a random pick, and events of version three only from floor 6.
- `EGloamRarity::Matched` comes after `Storied` in the list but salvage-all never takes it, and code that means "Storied or better" keeps working.
- The first start after this update: a hero from an earlier version starts at the Mooring with a short line from Orla about what is new.
- Whoever adds an enum entry's case also checks every table with a `static_assert` on that enum in their own files: classes 5, biomes 7, foes 27, traits 13, rarities 5, surfaces 9, cues, motes, mats, acts and stances have all grown.
