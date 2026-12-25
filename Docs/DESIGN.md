# GLOAMDELVE: design for the first playable version

GLOAMDELVE is an original game. It belongs to the action RPG genre, but its name, world, creatures, spells, items, look, sound and layouts are our own. Do not name, copy, trace or imitate anything from an existing game, in the game or in code comments. If an idea feels borrowed, change it.

Status: design only. Nothing here has been compiled or played. All numbers are starting values.

## 1. The game in short

- **Place.** The Hollowmere Observatory was dug downward, to study lights that move beneath the world. The sea came in. The great mechanism at the bottom still turns, and each turn rearranges the floors above it.
- **Hero.** A Wizard with a lantern, going down to see what the lights are. There is no plot beyond that.
- **Loop.** Enter a floor, fight, take loot, find the hatch, go deeper. Floors never end and never repeat.
- **Boss** on every fifth floor. **Event** on about two floors in three.
- **Death** costs 10% of the current level's xp. The hero keeps everything else and retries the same depth on a new layout.

## 2. The Wizard

Start: level 1, Lamp Dart rank 1, Glass Lance rank 1, a Plain Lampstaff, 5 in every attribute.

### 2.1 Attributes and levelling

Each level gives 3 attribute points and 1 spell point. There is no level cap.

| Attribute | Each point gives |
|---|---|
| Insight | +1% spell damage |
| Vigor | +4 maximum health |
| Clarity | +2 maximum mana, +0.06 mana per second |
| Reflex | +0.1% crit chance, +0.4% dodge recharge |

Sheet formulas (`GloamRules::BuildSheet`):

- `ElementScale[e] = 1 + 0.01*Insight + SpellPower + ElementPower[e]`
- `MaxHealth = 80 + 8*Level + 4*Vigor + Health`
- `MaxMana = 90 + 2*Clarity + Mana`
- `ManaPerSecond = (4 + 0.06*Clarity) * (1 + ManaRegen)`
- `CritChance = 0.05 + 0.001*Reflex + CritChance`, cap 0.60. `CritDamage = 0.5 + CritDamage`
- `CastRate = 1 + CastSpeed`, cap 1.75. `CooldownScale = 1 - CooldownCut`, cut capped at 0.40
- `MoveScale = 1 + MoveSpeed`, cap 1.40. Base speed 520 cm/s
- `DodgeCooldown = 2.4 / (1 + 0.004*Reflex + DodgeRecharge)`, not below 1.0
- With no weapon, `WeaponDamage = 6 * ItemOffence(Level)`

Refunding all points costs `20 * Level` filings.

### 2.2 Spells

Hit damage before crit: `WeaponDamage * Numbers.Damage * ElementScale`.
Lamp Dart is always on RT. The other seven share five buttons, so the player must choose.
A spell point raises any spell whose unlock level has been reached. Ranks from points stop at 20; gear can add up to 5.

| Spell | Unlock | Element | Damage (rank 1) | Per rank | Mana | Cooldown | Shape |
|---|---|---|---|---|---|---|---|
| Lamp Dart (basic) | 1 | Ember | 1.00 | +10% | gives 4 per hit | 0.42 s between casts | bolt, 1600 cm/s, range 1400 |
| Glass Lance | 1 | Force | 2.6 | +12% | 16 | 0.9 | instant line, range 1100, half width 45, hits all |
| Tidal Ring | 2 | Brine | 1.8 | +11% | 22 | 5 | ring from the hero, radius 420, push 700 |
| Volt Tether | 4 | Volt | 1.6 | +11% | 20 | 2.5 | range 900, 5 jumps of up to 500, 8% less each |
| Still Pool | 6 | Brine | 0.55 per 0.5 s | +11% | 28 | 10 | radius 300, 6 s, placed up to 900 away |
| Lens Ward | 8 | Force | absorbs 30% of max health | +6% | 30 | 16 | 8 s |
| Lodestar | 11 | Ember | 6.5 | +12% | 45 | 12 | falls after 0.8 s, radius 320, staggers |
| Little Orrery | 14 | Force | 0.9 per touch | +11% | 40 | 18 | 3 brass bodies at radius 190 for 12 s, each foe at most once per 0.6 s |

Growth per rank is added, not compounded: `Damage * (1 + PerRank * (Rank - 1))`. Cooldowns fall 1% per rank, at most 20%.

| Spell | Rank 5 | Rank 10 |
|---|---|---|
| Lamp Dart | passes through one foe | every fourth dart bursts, radius 150, full damage |
| Glass Lance | half width 70 | also jolts everything it strikes |
| Tidal Ring | radius 520 | a second ring 0.5 s later at half damage |
| Volt Tether | 7 jumps | jolt from it lasts 6 s |
| Still Pool | lasts 8 s | a foe dying inside adds 1 s, at most 4 |
| Lens Ward | enemy shots that hit it fly back | +20% spell damage while it holds |
| Lodestar | leaves burning ground for 3 s, 0.5 per 0.5 s | a direct hit inside 120 cm always crits |
| Little Orrery | 4 bodies | bodies fly outward when it ends, 2.0 each |

**Slipstep (dodge, B).** 480 cm in 0.22 s along the stick, or along the aim if the stick is still. Cannot be hurt for 0.25 s. Passes through foes, never through walls (`ClampToFloor`). Cooldown 2.4 s.

**Tonics.** Up to 3. Each heals 40% of maximum health over 1.5 s. Refilled on every new floor, plus one per 25 kills.

**Input buffer.** A press during another cast is kept for 0.2 s. Slipstep interrupts any cast.

### 2.3 Statuses

| Element | Status |
|---|---|
| Ember | Scorch: 40% of the hit again over 3 s. The strongest one wins. |
| Brine | Chill: 35% slower for 2.5 s. Bosses 15%. |
| Volt | Jolt: takes 12% more damage for 3 s |
| Force | none; Lodestar and pushes can stagger |

### 2.4 Aiming

- Pad: the right stick aims. With it at rest, aim follows the left stick. A soft assist picks the foe nearest the aim line within 14 degrees and 1400 cm, scaled by the option.
- Mouse: project the cursor onto the floor plane at Z = 0.
- Ground spells land on the assisted target, else at 600 cm along the aim (pad), or at the cursor (mouse).
- Rotate stick input by the camera yaw of 45 degrees, so up on the stick is up on the screen.

## 3. Foes

Values at floor 1. Real health = Health * FoeHealthScale(floor); damage likewise.

| Foe | Health | Damage | Xp | Speed | Radius / half height | Weight | Cost | From floor | Behaviour |
|---|---|---|---|---|---|---|---|---|---|
| Siltling | 22 | 6 | 3 | 380 | 30 / 34 | 3.0 | 0.5 | 1 | four-legged silt crawler; swarms, short lunge with 0.35 s wind-up |
| Brass Usher | 70 | 14 | 8 | 230 | 40 / 95 | 2.0 | 1.5 | 1 | drowned brass attendant; maul slam, circle 180, 0.8 s wind-up |
| Wick Angler | 34 | 9 | 7 | 260 | 40 / 60 | 1.6 | 1.0 | 2 | floating fish with a lit lure; keeps 700 away, spits a slow ember shot |
| Swellcap | 30 | 20 | 5 | 330 | 42 / 56 | 1.2 | 0.8 | 3 | walking growth; runs in, swells 0.7 s, bursts in circle 260; also hurts foes at 50% |
| Chime Tender | 48 | 5 | 10 | 240 | 36 / 85 | 0.7 | 1.5 | 4 | robed bell carrier; rings every 6 s: foes within 700 heal 12% and move 25% faster for 4 s; flees |
| Glass Heron | 44 | 18 | 10 | 270 | 36 / 105 | 1.0 | 1.5 | 6 | brass wading bird with a lens head; line warning 1.0 s, then a beam, range 1300 |
| Old Meridian | 1600 | 22 | 90 | 200 | 120 / 200 | 0 | - | boss | section 3.2 |
| The Underbloom | 1800 | 20 | 90 | 0 | 170 / 200 | 0 | - | boss | section 3.2 |

Rules for all foes:
- Asleep until the hero is within 1100 cm with a clear line, or they are hurt, or a neighbour within 500 wakes.
- Every attack over 10 base damage shows a floor warning from `UGloamFx`. The aim point locks when the wind-up ends.
- Melee attackers need an attack token: 4 at once, 6 from floor 20.
- State machine: Dormant, Chase, Hold, Windup, Strike, Recover, Stagger. Think every 0.15 s, staggered.
- Move with `MoveToActor` and crowd following. Use `AGloamGameMode::FlowToHero` when a move fails, or on less than 30 cm of travel in 1 s of chasing.

### 3.1 Elites

One pack in six has an elite (one in four from floor 15). Health x2.6, damage x1.25, xp x4, size x1.2, and +35% health for each trait after the first. No elites on floor 1, except that Sealed Cabinet elites always get at least one trait. Trait count: 1 from floor 2, 2 from 12, 3 from 25, 4 from 45. Foes of any depth keep the same trait rules, so a hero learns them once.

| Trait | Effect |
|---|---|
| Kindled | leaves burning ground for 3 s behind it |
| Tidebound | every 5 s a ring of radius 350 with a 0.8 s warning; chills |
| Livewired | when hurt, at most once per second, throws 4 slow sparks |
| Plated | takes 60% less until it has taken 8 hits, then is staggered 2 s; plates return after 10 s |
| Twinned | on death splits into two copies with 35% health and no traits or rewards |
| Overwound | moves and attacks 35% faster; every 8 s it runs down and stops for 1.5 s |
| Siphoning | heals three times the damage it deals |

Elite names are rolled from two of our own word lists plus the foe name, for example "Harrow-Lit Usher". Glow colour comes from the first trait.

### 3.2 Bosses

Floors 5, 10, 15 and so on use the Arena layout with one boss picked at random. The hatch opens when it falls. From floor 15 a boss also rolls one elite trait (not Twinned), two from floor 35. Boss health is not multiplied for traits.

**Old Meridian.** A walking brass instrument on three legs, with two turning rings around an amber eye.
1. *Ring sweep*: two beams turn a full circle in 4 s; walk with the gap.
2. *Leg stamp*: three circle warnings of radius 220, one after another on the hero's position.
3. *Cast weights*: six orbs thrown outward in a fan, slow, returning after 1.5 s.
4. Below 50%: the rings tilt, sweeps have three beams, and it wakes four Siltlings every 20 s.
5. Every 25 s the eye opens for 4 s, and it takes 50% more damage.

**The Underbloom.** A rooted growth that fills the middle of the arena.
1. *Vine rows*: three line warnings, width 140, across the arena.
2. *Spore pools*: four circles of radius 200 that stay for 6 s.
3. *Swelling brood*: three Swellcaps. Their bursts hurt the boss as well.
4. Below 50%: it pulls the hero inward at 180 cm/s for 3 s, then bursts in circle 450.
5. At 66% and 33% it closes for 6 s, takes 80% less, and grows four vines (health 80 at floor 1). Killing all four ends it early and stuns it for 5 s.

## 4. Floor events

One roll per normal floor: 65% chance of one event, never the same twice running. The floor after a boss always has the Tinker's Bench.

| Event | What happens | Reward |
|---|---|---|
| Unwound Clock | wind it, then survive 45 s of waves as the hands turn | chest of 3 items, Etched or better |
| Sealed Cabinet | break the seal; two elites step out at once | 1 item, Gilded or better, and filings |
| Lamp Vigil | light three lamps in 75 s; each lamp wakes a pack | tonic, +15% damage for the floor, 2 items |
| Tinker's Bench | spend filings: reforge affixes, or raise an item to the deepest floor reached | better gear |
| Murky Font | drink once: a random boon for this floor and a smaller drawback | the boon |
| Lampfail | whole floor: lights dim to 45%, foes +25% health and damage | +50% xp, loot chance and Luck |

Font boons (drawback): +30% spell power (-15% maximum health as a flat amount), +25% cast speed (-20% mana regen), +20% move speed (-10% spell power), +40% Luck (foes wake from 1.5x as far).

## 5. Items

### 5.1 Slots and bases

Nine slots: weapon, off-hand, helmet, chest, gloves, boots, amulet, two rings. One item takes one backpack cell. The pack has 40 cells.
Values at item level 1. WeaponDamage scales with ItemOffence; Health and Armour with ItemDefence; the rest do not scale.

| Id | Slot | Name | Base stats | Held mesh |
|---|---|---|---|---|
| Lampstaff | Weapon | Lampstaff | WeaponDamage 12 | SM_HeldLampstaff |
| BrassRod | Weapon | Brass Rod | WeaponDamage 9.5, CastSpeed 15% | SM_HeldBrassRod |
| TuningFork | Weapon | Tuning Fork | WeaponDamage 10.5, CritChance 6% | SM_HeldTuningFork |
| HandLens | Offhand | Hand Lens | SpellPower 8% | SM_HeldLens |
| TideGlobe | Offhand | Tide Globe | Mana 18, ManaRegen 10% | SM_HeldTideGlobe |
| Logbook | Offhand | Water-Stained Logbook | CooldownCut 5%, Health 6 | SM_HeldLogbook |
| ReadingHood | Helmet | Reading Hood | Armour 4, Mana 10 | |
| DiversCowl | Helmet | Diver's Cowl | Armour 7, Health 6 | |
| OilclothRobe | Chest | Oilcloth Robe | Armour 7, Health 10 | |
| UshersCoat | Chest | Usher's Coat | Armour 11, Health 5 | |
| WaxedGloves | Gloves | Waxed Gloves | Armour 3, CastSpeed 4% | |
| WireMitts | Gloves | Wire Mitts | Armour 4, CritDamage 10% | |
| SiltWaders | Boots | Silt Waders | Armour 5, Health 5 | |
| FeltSlippers | Boots | Felt Slippers | Armour 2, MoveSpeed 6% | |
| PlumbPendant | Amulet | Plumb Pendant | SpellPower 6% | |
| CordedVial | Amulet | Corded Vial | Health 12, HealthOnKill 1 | |
| CogRing | RingLeft | Cog Ring | CooldownCut 3% | |
| KelpBand | RingLeft | Kelp Band | ManaRegen 12% | |

### 5.2 Rarity

| Rarity | Weight | Rolled affixes | Colour and frame |
|---|---|---|---|
| Plain | 62 | 0 | slate, square corners |
| Etched | 28 | 1 to 2 | verdigris, one notched corner |
| Gilded | 9 + 0.10 per floor, at most 16 | 3 to 4 | brass, double line |
| Storied | 1 + 0.04 per floor, at most 3 | 4, plus one power | coral, double line and a corner mark |

Luck multiplies the Gilded and Storied weights by `1 + Luck`. Item level equals the floor. Storied items need floor 3.
Drops: normal foe 14%, elite 1 to 2 items, boss 4 items with one Gilded or better. Filings: 25% of foes, `1 + floor/5`. Warm motes heal 8%: 10% of foes.
At most one Storied item per normal floor from random drops.

### 5.3 Affixes

No stat appears twice on an item. "Grows" adds that much per item level up to level 60, unless it scales with a curve.

| Stat | Range at level 1 | Grows | Slots |
|---|---|---|---|
| Health | 8 to 16 | ItemDefence | all but weapon |
| Armour | 3 to 7 | ItemDefence | helmet, chest, gloves, boots, off-hand |
| Mana | 6 to 12 | +0.3 | all |
| Insight, Vigor, Clarity, Reflex | 2 to 5 | +0.15 | all |
| SpellPower | 4 to 9% | +0.10% | weapon, off-hand, amulet, rings |
| ForcePower, EmberPower, BrinePower, VoltPower | 7 to 14% | +0.15% | weapon, off-hand, helmet, amulet, rings |
| CritChance | 2 to 5% | - | weapon, gloves, amulet, rings |
| CritDamage | 8 to 20% | +0.2% | weapon, gloves, amulet, rings |
| CastSpeed | 3 to 7% | - | weapon, gloves, rings |
| CooldownCut | 3 to 6% | - | off-hand, helmet, amulet |
| ManaRegen | 8 to 18% | - | off-hand, helmet, chest, rings |
| MoveSpeed | 4 to 8% | - | boots |
| DodgeRecharge | 6 to 14% | - | boots, chest |
| Luck | 5 to 12% | - | gloves, boots, amulet, rings |
| HealthOnKill | 1 to 3 | ItemDefence | weapon, chest, rings |
| SpellRanks | 1 | - | weapon, off-hand, amulet; Gilded or better; 1 in 12 rolls |

Names: Plain uses the base name. Etched and Gilded add a word chosen by the strongest affix ("Tidewise Kelp Band"). Storied items use the power's name with the base below it.

### 5.4 Storied powers

| Power | Name | Slot | Changes |
|---|---|---|---|
| SplitWick | Split Wick | weapon | Lamp Dart fires three darts in a fan at 45% damage each, each restoring 2 mana |
| ReturningGlass | Returning Glass | weapon, off-hand | Glass Lance turns back at its end and strikes again at 60% |
| UndertowKnot | Undertow Knot | rings | Tidal Ring pulls foes in, then deals 50% more to any within 200 cm |
| LongCircuit | The Long Circuit | gloves | Volt Tether may strike the same foe again after two jumps, and returns 3 mana per jump |
| WalkingPool | Walking Pool | boots | Still Pool follows the hero |
| BrokenMirror | Broken Mirror | chest, off-hand | when Lens Ward ends or breaks it bursts, radius 350, 3.0 damage |
| SecondSky | Second Sky | helmet, amulet | Lodestar calls two more, at 50% size and damage |
| BorrowedMoon | Borrowed Moon | amulet, rings | Little Orrery has two more bodies, and each fires a dart every 1.5 s at 0.5 |
| EchoStep | Echo Step | boots | Slipstep leaves a lantern that draws foes for 1.5 s, then bursts, radius 260, 2.0 damage |

### 5.5 Filings

Salvage gives `(1, 3, 8, 25 by rarity) * (1 + 0.1 * ItemLevel)`. Reforge costs `(-, 6, 15, 40) * (1 + 0.1 * ItemLevel)`; Plain items cannot be reforged. Raising costs `(2, 4, 8, 20)` per item level gained and keeps the affix rolls at the same point in their range.

## 6. Endless scaling

`f` is the floor, clamped to 1..900 inside the formulas. Boss health overflows a float near floor 930, so do not raise the limit without changing the type.

| Function | Formula |
|---|---|
| FoeHealthScale | `1.085^(f-1) * (1 + 0.06*(f-1)) * (1 + 0.35*m)` |
| FoeDamageScale | `1.055^(f-1) * (1 + 0.04*min(f-1, 29)) * (1 + 0.4*m)`: the added share stops at floor 30 (version 1.0), or whatever is found cannot keep up |
| FoeXpScale | `1.07^(f-1)` |
| ItemOffence | `1.07^(i-1)` |
| ItemDefence | `1.055^(i-1)` |
| XpToNext(L) | `90 * 1.07^(L-1) * (1 + 0.03*(L-1))` |
| ArmourCut | `A / (A + 60 * 1.055^(f-1))`, at most 0.75 |
| FoeBudget | `min(26 + f/2, 60)` |

Foe health grows faster than weapon damage, so the game always gets harder. Levels, ranks, affixes and powers are how a hero keeps up.

### Worked table

"Expected hero" is a simple model: clears every floor, half of all points in Insight and 30% in Vigor, gear from the floor before, ranks spread out, no Storied powers. It is a calculation, not a play test.
Usher columns use base health 70 and damage 14.

| Floor | Hero level | Health x | Damage x | Xp x | Foe budget | Traits | Usher health | Usher hit | Weapon damage | Lamp Dart average | Hero health | Armour cut | Darts per Usher | Usher hits to fall |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 1 | 1.0 | 1.0 | 1.0 | 26 | 0 | 70 | 14 | 10 | 10.8 | 138 | 17% | 6.5 | 11.8 |
| 5 | 9 | 1.9 | 1.6 | 1.3 | 28 | 1 | 132 | 22 | 12.3 | 21 | 250 | 22% | 5.8 | 15.9 |
| 10 | 16 | 4.3 | 3.1 | 1.8 | 31 | 1 | 303 | 43 | 17.2 | 42 | 369 | 28% | 5.3 | 16.6 |
| 25 | 33 | 23.3 | 9.9 | 5.1 | 38 | 3 | 1.6K | 139 | 47 | 247 | 788 | 39% | 4.9 | 13.0 |
| 50 | 58 | 252 | 36 | 28 | 51 | 4 | 17.6K | 500 | 257 | 2.2K | 1.9K | 39% | 6.7 | 7.7 |

Old Meridian's health at floors 5, 10, 25 and 50: 3.0K, 6.8K, 36.6K, 396K. For reference, floor 100 comes out at 18 darts per Usher and 5.1 hits to fall. Heroes who wear what they find, floor by floor and for all classes: test Gloamdelve.Finds.HundredFloors.
`m` is the rise of the middle floors: 0 up to floor 3, growing evenly to 1 on floor 10, 1 up to floor 40, back to 0 on floor 60. Floors 5 to 25 were too gentle: on 25 December the self-player at "new" skill lost under one life a floor on floors 1 to 17 with every class it was tried with, and never drank a tonic. The columns Darts per Usher and Usher hits to fall above are from before the rise: on floors 10 to 40 take 1.35 times the darts and 0.71 times the hits.

## 7. Floors

- Grid of 400 cm cells, at most 48 x 48, centred on the world origin, walking surface at Z = 0.
- Seed: `HashCombine(HeroSeed, Floor, FloorVisits)`. The same three numbers always give the same floor.
- **Rings**: rooms sit on one to three circles around a central well, joined by arcs and spokes. Our signature layout.
- **Galleries**: long parallel halls with side chambers and cross-passages.
- **Silt Caves**: cellular carving with the largest open region kept.
- **Arena**: one round room of 11 cells, a short approach, a gate that shuts behind the hero.
- Every layout: start and exit connected (checked by flood fill), exit at least 60% of the longest path away, at least one loop, 9 to 16 rooms, room count growing slowly with depth. If the check fails, try the next seed; after 10 tries use a plain fixed layout.
- Walls on the +X and +Y sides of a room are full height. Walls on the -X and -Y sides, which are nearest the camera, use the low pieces.
- Foes: spend `FoeBudget` in packs of 3 to 7 by weight and cost. None within 1400 cm of the start.
- Depth bands every 10 floors change fog tint, lantern hue, floor mix and growth density.
- Minimap cells are revealed within 3 cells of the hero.

Load order: cover on, clear old floor, layout, geometry, props and lights, navmesh bounds, two ticks, wait until the navmesh answers at start and exit (5 s limit), foes, wizard, cover off.

**Navmesh decision** (the notes offered two ways): subclass `ANavMeshBoundsVolume`, override `GetComponentsBoundingBox` to return the floor's box, and call `OnNavigationBoundsUpdated` per floor. Checked in source: the navigation system reads that function in every bounds path. Spawn it once at the origin.

**Damage decision**: `AGloamCreature::TakeHit` is the whole path. It does not call `AActor::TakeDamage`, which returns 0 in several cases and carries nothing we need.

## 8. Controls

| Action | Xbox 360 pad | Keyboard and mouse |
|---|---|---|
| Move | left stick | W A S D |
| Aim | right stick | mouse |
| Lamp Dart (hold) | RT | left button |
| Spell 1 | X | right button |
| Spell 2 | Y | 1 |
| Spell 3 | RB | 2 |
| Spell 4 | LB | 3 |
| Spell 5 | LT | 4 |
| Slipstep | B | Space |
| Use, pick up, descend | A | E |
| Tonic | D-pad up | Q |
| Map overlay | D-pad down | Tab |
| Spells screen | D-pad left | K |
| Attributes screen | D-pad right | C |
| Satchel | Back | I |
| Pause | Start | Escape |

In menus: left stick or D-pad moves, A accepts, B goes back, LB and RB change tab, X salvages (hold 0.4 s), Y locks an item, right stick scrolls. In the satchel, LT drops the item. R3 and L3 are unused.
Spells may be held; the cooldown gates the repeat. Dead zones, input mode, pausing and closing menus on key up follow `research-input-ui.md`.
Default buttons: Glass Lance on 1; each newly learned spell takes the next empty button.

## 9. Screens

Designed at 1920 x 1080 with a 48 px margin and body text of 18 or more. Look: dark slate plates, thin brass rules, amber focus frame, teal only for "good". No borrowed layouts: health and mana are **not** globes.

| Screen | Content |
|---|---|
| HUD | bottom left: lantern-shaped health column with mana as a thin curved gauge beside it and ward as an outer line. Bottom centre: xp rule. Bottom right: spell plates arranged like the pad's buttons, with cooldown sweep, mana shortage tint and badge. Top right: floor, objective, small map. Top centre: boss bar. Foe bars only when hurt |
| Title | game name, Continue, Heroes, Options, Quit |
| Hero select | list with level, floor and time played; Delve from the current floor, or from floor 1, 6, 11 and so on up to the deepest; Delete with a hold |
| New hero | name from our own list, X rerolls it, keyboard typing also works; class card: the Wizard |
| Satchel | nine worn slots around a figure, 8 x 5 cells, item card with a comparison to the worn item, filings, sort, salvage all Plain |
| Spells | eight spells with rank, next rank numbers and milestones; assign to a button by pressing it |
| Attributes | four attributes, spend points, full sheet, refund |
| Bench | pack items with reforge and raise costs |
| Pause | Resume, Satchel, Spells, Attributes, Options, Leave to title |
| Options | volumes, shake, rumble, damage numbers, aim assist, dead zones |
| Death | floor reached, what felled the hero, Try again, Leave |

Satchel, Spells and Attributes are tabs of one frame.

## 10. Saving

- One `UGloamSave` per hero: slot `Hero_<Guid>`, backup `Hero_<Guid>_bak`, holding `Version` and one `FGloamHeroSave`. Options in slot `Options`.
- Before each write, the last good data is written to the backup slot.
- Saved on: floor change, level up, gear change (delayed 2 s, merged), leaving to title, quitting (blocking).
- Loading: main slot, then backup, else the hero is listed as damaged. Never crash and never delete a file by itself.
- `UGloamHero::LoadFrom` repairs sizes, drops unknown item ids and clamps values.
- Floors are not saved. Loading rebuilds the current depth with a new layout.

## 11. Look and sound

**Look.** Wet slate, dull brass, silt. Two lights argue with each other: warm amber from lanterns and instruments, cold teal from living growth. The hero's lantern is the brightest warm thing on screen. Player effects are clean and geometric (rings, lines, spheres); foe warnings are always coral, so danger is never confused with the player's magic. Creatures read by silhouette from above.

Camera: spring arm 1500 cm, pitch -52, yaw 45, field of view 50, light lag. No rotation.

| Colour | Linear value |
|---|---|
| Slate | 0.07, 0.09, 0.11 |
| Silt | 0.13, 0.11, 0.08 |
| Brass | 0.55, 0.38, 0.14 |
| Amber light | 1.00, 0.58, 0.22 |
| Teal growth | 0.05, 0.75, 0.62 |
| Warning coral | 1.00, 0.25, 0.20 |

**Sound.** Everything is generated in code, with no samples and no quoted tunes. Glass taps and struck brass for the player, wet and hollow sounds for foes, bell tones for events. Ambience: a low drone, drips and a slow tick, with a heavier pulse for bosses. No melody in version one.
Every heavy wind-up has a rising tone, so it can be heard off screen.

## 12. Mesh assets

87 meshes, all at `/Game/Meshes/<Name>`. The source of truth is `Source/Gloamdelve/GloamMeshList.inl`; this table was generated from it. X is forward. Limbs hang from a top-centre pivot, which sits on the joint.

### Rooms

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_FloorSlate | 400 x 400 x 20 | top centre | Slate | Solid | Box |
| SM_FloorSilt | 400 x 400 x 20 | top centre | Silt | Solid | Box |
| SM_FloorGrate | 400 x 400 x 20 | top centre | Brass | Solid | Box |
| SM_WallSlate | 40 x 400 x 320 | bottom centre | Slate | Solid | Box |
| SM_WallPipes | 40 x 400 x 320 | bottom centre | Slate | Solid | Box |
| SM_WallLow | 40 x 400 x 60 | bottom centre | Slate | Solid | Box |
| SM_WallArch | 40 x 400 x 320 | bottom centre | Slate | Frame | None |
| SM_CornerPost | 56 x 56 x 330 | bottom centre | Slate | Solid | Box |
| SM_CornerLow | 56 x 56 x 70 | bottom centre | Slate | Solid | Box |
| SM_Pillar | 90 x 90 x 320 | bottom centre | Slate | Solid | Tube |
| SM_ArenaGate | 40 x 400 x 300 | bottom centre | Brass | Solid | Box |

### Props

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_LanternStand | 50 x 50 x 220 | bottom centre | Brass | Solid | Tube |
| SM_GrowthCluster | 120 x 120 x 90 | bottom centre | Teal | Off | Ball |
| SM_GrowthTall | 90 x 90 x 220 | bottom centre | Teal | Solid | Cone |
| SM_SiltMound | 180 x 180 x 40 | bottom centre | Silt | Off | Ball |
| SM_BookPile | 80 x 70 x 50 | bottom centre | Cloth | Off | Box |
| SM_BrokenDial | 160 x 160 x 60 | bottom centre | Brass | Solid | Tube |
| SM_Telescope | 240 x 120 x 200 | bottom centre | Brass | Solid | Box |
| SM_SpecimenCrate | 90 x 90 x 90 | bottom centre | Cloth | Solid | Box |

### Interactive

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_ArrivalPlate | 360 x 360 x 12 | bottom centre | Brass | Off | Tube |
| SM_DescentHatch | 360 x 360 x 60 | bottom centre | Brass | Off | Tube |
| SM_SeaChest | 80 x 120 x 55 | bottom centre | Brass | Solid | Box |
| SM_SeaChestLid | 80 x 120 x 28 | bottom centre | Brass | Off | Box |
| SM_SealedCabinet | 90 x 140 x 230 | bottom centre | Slate | Solid | Box |
| SM_UnwoundClock | 100 x 160 x 300 | bottom centre | Brass | Solid | Box |
| SM_VigilLamp | 90 x 90 x 200 | bottom centre | Brass | Solid | Tube |
| SM_TinkersBench | 110 x 220 x 120 | bottom centre | Cloth | Solid | Box |
| SM_MurkyFont | 160 x 160 x 110 | bottom centre | Slate | Solid | Tube |
| SM_LootSatchel | 40 x 40 x 30 | bottom centre | Cloth | Off | Box |
| SM_LootFilings | 30 x 30 x 16 | bottom centre | Brass | Off | Cone |
| SM_LootTonic | 18 x 18 x 36 | bottom centre | Amber | Off | Tube |
| SM_WarmMote | 24 x 24 x 24 | middle | Amber | Off | Ball |

### Effect shapes

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_FxShell | 100 x 100 x 100 | middle | Glow | Off | Ball |
| SM_FxRing | 100 x 100 x 4 | middle | Glow | Off | Tube |
| SM_FxDisc | 100 x 100 x 2 | middle | Veil | Off | Tube |
| SM_FxBeam | 100 x 100 x 100 | middle | Glow | Off | Box |
| SM_FxShard | 20 x 6 x 6 | middle | Glow | Off | Box |
| SM_FxDart | 46 x 18 x 18 | middle | Glow | Off | Ball |
| SM_FxLodestar | 120 x 120 x 120 | middle | Brass | Off | Ball |
| SM_FxOrreryBall | 44 x 44 x 44 | middle | Brass | Off | Ball |

### Wizard

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_WizTorso | 44 x 56 x 62 | bottom centre | Cloth | Off | Box |
| SM_WizSkirt | 60 x 64 x 78 | top centre | Cloth | Off | Cone |
| SM_WizHead | 30 x 28 x 34 | bottom centre | Shell | Off | Ball |
| SM_WizHood | 42 x 40 x 46 | bottom centre | Cloth | Off | Cone |
| SM_WizArm | 18 x 18 x 58 | top centre | Cloth | Off | Tube |
| SM_WizLeg | 20 x 20 x 80 | top centre | Cloth | Off | Tube |
| SM_WizLantern | 22 x 22 x 36 | top centre | Amber | Off | Tube |
| SM_HeldLampstaff | 26 x 26 x 170 | middle | Brass | Off | Tube |
| SM_HeldBrassRod | 12 x 12 x 90 | middle | Brass | Off | Tube |
| SM_HeldTuningFork | 10 x 24 x 110 | middle | Brass | Off | Box |
| SM_HeldLens | 8 x 36 x 52 | middle | Glass | Off | Tube |
| SM_HeldTideGlobe | 30 x 30 x 30 | middle | Glass | Off | Ball |
| SM_HeldLogbook | 10 x 30 x 38 | middle | Cloth | Off | Box |

### Siltling

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_SiltlingBody | 76 x 60 x 34 | middle | Silt | Off | Ball |
| SM_SiltlingLeg | 10 x 10 x 34 | top centre | Shell | Off | Tube |
| SM_SiltlingJaw | 28 x 32 x 16 | middle | Teal | Off | Box |

### Brass Usher

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_UsherBody | 50 x 72 x 82 | bottom centre | Brass | Off | Box |
| SM_UsherHead | 34 x 34 x 44 | bottom centre | Brass | Off | Tube |
| SM_UsherArm | 20 x 20 x 80 | top centre | Brass | Off | Tube |
| SM_UsherLeg | 22 x 22 x 84 | top centre | Brass | Off | Tube |
| SM_UsherMaul | 40 x 34 x 130 | middle | Slate | Off | Box |

### Wick Angler

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_AnglerBody | 112 x 70 x 72 | middle | Shell | Off | Ball |
| SM_AnglerFin | 50 x 44 x 6 | middle | Teal | Off | Box |
| SM_AnglerTail | 70 x 10 x 52 | middle | Shell | Off | Box |
| SM_AnglerLure | 64 x 14 x 44 | middle | Amber | Off | Ball |

### Chime Tender

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_ChimeRobe | 64 x 64 x 124 | bottom centre | Cloth | Off | Cone |
| SM_ChimeHead | 30 x 30 x 38 | bottom centre | Shell | Off | Ball |
| SM_ChimeArm | 16 x 16 x 66 | top centre | Cloth | Off | Tube |
| SM_ChimeBell | 46 x 46 x 58 | top centre | Brass | Off | Cone |

### Swellcap

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_SwellcapStem | 50 x 50 x 52 | bottom centre | Shell | Off | Tube |
| SM_SwellcapCap | 104 x 104 x 60 | bottom centre | Teal | Off | Ball |
| SM_SwellcapFoot | 26 x 18 x 16 | top centre | Shell | Off | Box |

### Glass Heron

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_HeronBody | 92 x 50 x 52 | middle | Brass | Off | Ball |
| SM_HeronNeck | 16 x 16 x 82 | bottom centre | Brass | Off | Tube |
| SM_HeronHead | 64 x 24 x 28 | middle | Glass | Off | Cone |
| SM_HeronLeg | 10 x 10 x 104 | top centre | Brass | Off | Tube |
| SM_HeronWing | 76 x 10 x 42 | middle | Glass | Off | Box |

### Old Meridian (boss)

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_MeridianCore | 160 x 160 x 160 | middle | Brass | Off | Ball |
| SM_MeridianRingOuter | 380 x 380 x 24 | middle | Brass | Off | None |
| SM_MeridianRingInner | 280 x 280 x 20 | middle | Brass | Off | None |
| SM_MeridianLeg | 56 x 56 x 210 | top centre | Brass | Off | Tube |
| SM_MeridianEye | 64 x 64 x 64 | middle | Amber | Off | Ball |

### The Underbloom (boss)

| Mesh | X x Y x Z (cm) | Pivot | Main material | Collision | Stand-in |
|---|---|---|---|---|---|
| SM_BloomRoot | 360 x 360 x 120 | bottom centre | Silt | Off | Ball |
| SM_BloomStalk | 130 x 130 x 260 | bottom centre | Shell | Off | Tube |
| SM_BloomCrown | 320 x 320 x 160 | bottom centre | Teal | Off | Cone |
| SM_BloomHeart | 90 x 90 x 90 | middle | Amber | Off | Ball |
| SM_BloomVine | 60 x 60 x 300 | bottom centre | Teal | Off | Cone |

SM_WallArch has an opening 220 wide and 260 high. Its stand-in is None, because a solid box would block the way. SM_FxRing is a flat ring with an inner diameter of 84. SM_FxBeam runs along X. The two Meridian rings are hollow, so their stand-in is also None.

## 13. Icons

Rendered by Blender to 128 x 128 PNG with a transparent background, imported to `/Game/Icons`. A missing icon draws a labelled box, so icons never block the build.
- Items: `T_Item_<Id>` for the 18 ids in section 5.1.
- Spells: `T_Spell_<Name>` for the 8 spells, named as in `EGloamSpell`, plus `T_Spell_Slipstep`.

## 14. Rules for all packages

1. The lead owns `GloamTypes.h`, `GloamMeshList.inl`, `Gloamdelve.h`, `Gloamdelve.cpp`, `Gloamdelve.Build.cs`, both `Target.cs` files and `Gloamdelve.uproject`. They are frozen for everyone else. Other contract headers have one owner, who may add private members, overrides and includes, but may not change what others call. Ask the lead for any change to a public line.
2. Write only the files you own. Your own extra classes go in your folder. Include across folders only through the contract headers in the module root.
3. The build merges .cpp files, so file-local helpers with the same name collide. Put them in a namespace named after the file, for example `namespace GloamBrainLocal`.
4. All pointers from `Get`, `Find` and `HeroOf` may be null. Check them.
5. Missing assets must never stop play. Log once under `LogGloam` and continue.
6. Use `FRandomStream` for layouts and loot. `FMath::Rand` is fine for effects only.
7. Keep C++ names unlike base class members; hiding a member is a compile error in this engine.
8. Follow the "avoid" tables in the four research notes. ASCII only in source.
9. Nobody compiles until the lead says so. Until then check calls against the engine headers.
10. Console commands go inside `#if !UE_BUILD_SHIPPING`.

## 15. Work split

Paths are under `C:\Games\Gloamdelve`. `Src` means `Source\Gloamdelve`.

### Package 1: Rules, saves, assets, effects and sound

Owns:
- `Src\GloamRules.h`, `Src\GloamHero.h`, `Src\GloamGameInstance.h`, `Src\GloamAssets.h`, `Src\GloamFx.h`
- `Src\Rules\GloamRules.cpp` (formulas, sheet, rolls, text), `Src\Rules\GloamTables.cpp` (tables of sections 2, 3 and 5)
- `Src\Rules\GloamHero.cpp`, `Src\Rules\GloamGameInstance.cpp`, `Src\Rules\GloamAssets.cpp`
- `Src\Rules\GloamFx.cpp`, `Src\Rules\GloamSoundBank.h`, `Src\Rules\GloamSoundBank.cpp`
- `Src\Rules\GloamRulesTests.cpp`

Calls: `UGloamUi::Banner` and `Toast` on level up. Nothing else outside its files.
Notes: hold the engine basic shapes and materials by hard reference in the `UGloamAssets` constructor so they are cooked. Fold `GloamMeshList.inl` into a table with a local macro. Effects need a pool with fixed counts (24 shells, 12 lights, one instanced spark set). The game instance does the level up and gear change saves of section 10 by listening to `OnLevelUp` and `OnChanged`. A temporary hero is never written. Commands: `Gloam.Item <rarity> [level]`, `Gloam.Level <n>`, `Gloam.Filings <n>`.
Done when: automation tests under `Gloamdelve.Rules` pass with `-nullrhi`: worked table values within 2%; 10,000 rolls respect slots, ranges, counts and weights; equip, swap, unequip with a full pack, salvage and lock never lose or copy an item; save and load round trip including a corrupt main slot; every enum entry has a table row and text.

### Package 2: Wizard, spells and input

Owns:
- `Src\GloamWizard.h`, `Src\GloamController.h`
- `Src\Hero\GloamWizard.cpp`, `Src\Hero\GloamController.cpp`
- `Src\Hero\GloamDeviceWatcher.h`, `Src\Hero\GloamDeviceWatcher.cpp`
- `Src\Hero\GloamSpellCaster.h`, `Src\Hero\GloamSpellCaster.cpp` (a component that runs all spells and powers)
- `Src\Hero\GloamSpellActors.h`, `Src\Hero\GloamSpellActors.cpp` (dart, pool, lodestar, orrery bodies, echo lantern)
- `Config\DefaultInput.ini`

Calls: `UGloamHero` (sheet, ranks, buttons, `OnChanged`), `GloamRules::SpellNumbers` and `SpellDamage`, `AGloamCreature` hits, `AGloamFoe::DrawTo` (Echo Step), `UGloamPuppet`, `UGloamAssets`, `UGloamFx`, `AGloamGameMode` (`GetFoes`, `ClampToFloor`, `Interact`, `HeroFell`), `UGloamUi` (`ToggleScreen`, `ToggleMap`, `IsPlayBlocked`).
Notes: the lantern light belongs to the wizard. Attach the audio listener to the wizard with `SetAudioListenerOverride`. Override `TurnsShots` for Lens Ward. Pass the causer on to `HeroFell`. Ignore play input while `IsPlayBlocked()`. Commands: `Gloam.God`, `Gloam.Mana`, `Gloam.Learn`.
Done when: all eight spells work at ranks 1, 5 and 10 and with each Storied power; dodge never leaves the floor; pad and mouse swap without flicker; the input tests 1 to 5 in the input notes pass.

### Package 3: Creatures, foes and bosses

Owns:
- `Src\GloamCreature.h`, `Src\GloamFoe.h`, `Src\GloamPuppet.h`
- `Src\Foes\GloamCreature.cpp`, `Src\Foes\GloamFoe.cpp`, `Src\Foes\GloamPuppet.cpp`
- `Src\Foes\GloamBrain.h`, `Src\Foes\GloamBrain.cpp` (AI controller)
- `Src\Foes\GloamFoeKinds.h`, `Src\Foes\GloamFoeKinds.cpp` (six foes, their bodies and attacks)
- `Src\Foes\GloamFoeShot.h`, `Src\Foes\GloamFoeShot.cpp`
- `Src\Foes\GloamTraits.h`, `Src\Foes\GloamTraits.cpp`
- `Src\Foes\GloamBosses.h`, `Src\Foes\GloamBosses.cpp`

Calls: `GloamRules::Foe` and the scale functions, `UGloamAssets`, `UGloamFx`, `UGloamUi::Number`, `AGloamGameMode` (`FlowToHero`, `SpawnFoe`, tokens, `GetFoes`, `IsWalkable`, `GetWakeScale`), `AGloamWizard::Find`.
Notes: write `GloamCreature.cpp` and `GloamPuppet.cpp` first, because package 2 depends on them. Foes never grant xp or loot. Before a shot hits it asks the victim `TurnsShots()`; if true it turns round and changes team, and the victim becomes its causer. Commands: `Gloam.Foe <kind> [traits]`, `Gloam.KillAll`.
Done when: each foe and trait behaves as in section 3 on a flat test floor; foes reach the hero with the navmesh forced off; both bosses can be beaten and every heavy attack is announced; 40 foes hold 60 frames per second on this machine.

### Package 4: World and game flow

Owns:
- `Src\GloamGameMode.h`
- `Src\World\GloamGameMode.cpp`
- `Src\World\GloamLayout.h`, `Src\World\GloamLayout.cpp` (pure layout code), `Src\World\GloamLayoutTests.cpp`
- `Src\World\GloamFloorBuilder.h`, `Src\World\GloamFloorBuilder.cpp` (geometry, props, lights, fog, post process)
- `Src\World\GloamNavBounds.h`, `Src\World\GloamNavBounds.cpp`
- `Src\World\GloamFlowGrid.h`, `Src\World\GloamFlowGrid.cpp`
- `Src\World\GloamUsable.h`, `Src\World\GloamUsable.cpp` (hatch, chest and event objects)
- `Src\World\GloamPickup.h`, `Src\World\GloamPickup.cpp`
- `Src\World\GloamEvents.h`, `Src\World\GloamEvents.cpp`
- `Config\DefaultEngine.ini`, `Config\DefaultGame.ini`

Calls: `UGloamGameInstance` (`GetHero`, `SaveHero`), `UGloamHero` (`AddXp`, `AddItem`, `AddFilings`, `CountKill`, `CountDeath`, `AddPlayTime`, `SetFloor`, boons), `GloamRules` rolls, `AGloamFoe::ClassFor` and `Setup`, `AGloamWizard` (`Restore`, `AddTonic`, `Heal`, `SetInputEnabled`), `UGloamAssets`, `UGloamFx`, `UGloamUi` (`OpenScreen`, `SetLoading`, `Banner`, `Toast`).
Notes: spawn and possess the wizard yourself; leave the default pawn class empty. On each foe kill, heal the wizard by `Totals[HealthOnKill]` of the sheet. `SpawnFoe` applies Lampfail to `HealthScale` and `DamageScale`; `GetWakeScale` serves the Murky Font drawback. Items need A to pick up; filings, motes and tonics are picked up by touch. Take config sections from the research notes, plus:

```ini
; DefaultEngine.ini
[/Script/EngineSettings.GameMapsSettings]
GameDefaultMap=/Game/Maps/L_Delve
EditorStartupMap=/Game/Maps/L_Delve
GlobalDefaultGameMode=/Script/Gloamdelve.GloamGameMode
GameInstanceClass=/Script/Gloamdelve.GloamGameInstance
[/Script/Engine.UserInterfaceSettings]
RenderFocusRule=Never
[/Script/AIModule.CrowdManager]
MaxAgents=128
MaxAgentRadius=200.0
```

Commands: `Gloam.Floor <n>`, `Gloam.Seed <n>`, `Gloam.Event <name>`, `Gloam.Reveal`. The switch `-GloamAuto=<floor>` skips the title with a temporary hero (`CreateHero(Name, true)`), for unattended screenshots.
Done when: tests under `Gloamdelve.World` pass (500 seeds per style: connected, start and exit open, same seed gives the same floor, inside 48 x 48); 20 descents in a row work without growing memory; navmesh is ready or the fallback takes over; every event can be started, won and failed; death and retry work.

### Package 5: Interface

Owns:
- `Src\GloamUi.h`
- `Src\Ui\GloamUi.cpp`
- `Src\Ui\GloamStyle.h`, `Src\Ui\GloamStyle.cpp` (colours, fonts, brushes, badges)
- `Src\Ui\GloamWidgets.h`, `Src\Ui\GloamWidgets.cpp` (button, item cell, item card, tab bar, screen base)
- `Src\Ui\GloamHud.h`, `Src\Ui\GloamHud.cpp` (HUD, map, damage numbers, foe bars, toasts, banner)
- `Src\Ui\GloamMenus.h`, `Src\Ui\GloamMenus.cpp` (title, hero select, new hero, pause, options, death, loading)
- `Src\Ui\GloamHeroScreens.h`, `Src\Ui\GloamHeroScreens.cpp` (satchel, spells, attributes, bench)

Calls: `UGloamGameInstance` (heroes, options), `UGloamHero` (all), `GloamRules` text, tables and costs, `AGloamWizard` getters, `AGloamController` (`IsUsingPad`, `OnDeviceChanged`, `ButtonLabel`), `AGloamGameMode` (flow, floor facts, boss, foes, `GetInteractPrompt`, `DropItem`, `GetFellBy`), `UGloamAssets::Icon`, `UGloamFx::CueUi`.
Notes: this package alone sets pause, input mode and cursor state for menus. Close on key up. Fixed cells, refreshed in place. An item must be dropped by `TakeFromPack` then `DropItem`, never the other way. Command: `Gloam.Screen <name>`.
Done when: every screen works with the pad alone and with the mouse alone; focus is always visible; input tests 2, 3, 5 and 6 pass; the satchel handles full, empty and locked cases; all text fits at 1280 x 720 and 1920 x 1080.

### Package 6: Blender art and import

Owns:
- `Tools\blender\make_kit.py` (entry point), `Tools\blender\kit_common.py`, `Tools\blender\kit_world.py`, `Tools\blender\kit_creatures.py`, `Tools\blender\kit_fx.py`, `Tools\blender\kit_icons.py`
- `Tools\ue_import.py` (materials, meshes, icons, map), `Tools\check_assets.py`
- `Art\Export\*` (generated FBX and PNG), `Content\Materials\*`, `Content\Meshes\*`, `Content\Icons\*`, `Content\Maps\L_Delve.umap` (all generated)

Calls: reads `Src\GloamMeshList.inl` as text. Calls no game code.
Materials: `M_GloamLit` (opaque), `M_GloamGlow` (additive, unlit), `M_GloamVeil` (translucent), each with `Tint`, `Rough`, `Metal`, `Glow` and `Flash` where they apply and with instanced mesh usage set; instances `MI_Slate`, `MI_Silt`, `MI_Brass`, `MI_Amber`, `MI_Teal`, `MI_Cloth`, `MI_Shell`, `MI_Glass`, `MI_Glow`, `MI_Veil` in `/Game/Materials`. Slate and silt get noise built from material nodes, not image files.
Notes: work in centimetres, forward +X, FBX, the import override from the pipeline notes, `--python-exit-code`. Slot names are the `EGloamMat` names. Limits: 3,000 triangles for props and parts, 12,000 for boss parts. `L_Delve` is empty: the game spawns everything. Shapes must be our own designs; no reference images of other games.
Done when: `check_assets.py` finds all listed meshes with size within 2 cm or 2%, the right pivot, slots and collision; all materials compile; a contact sheet render of every mesh has been looked at; `L_Delve` loads.

### Lead decisions (these override anything older in the notes)

1. Lampfail dims room lights only (package 4). The wizard's lantern stays at full strength (package 2).
2. Depth bands recolour wall lanterns only, never the wizard's lantern.
3. `FGloamHeroSave::HeroClass` exists so more classes can come later. The Wizard is the only one now.
4. Damage is `AGloamCreature::TakeHit`. Ignore `ReceiveHit` and `TakeDamage` in research-combat-ai.md.
5. The compiler is MSVC 14.44 and the contract headers compile. The lead runs every full build.

### Order of work

1. All six packages start together against the contract. The game runs on stand-in shapes, so code does not wait for art.
2. First build once the compiler is ready: packages 1 and 3 (`GloamCreature`, `GloamPuppet`), then everything.
3. First checks, in this order: input component class, navmesh on a spawned floor, generated sound repeated quickly, save round trip.
4. First playable: floor 1 with Siltlings and Ushers, Lamp Dart, Glass Lance, dodge, one drop, equip, descend. Then widen.
