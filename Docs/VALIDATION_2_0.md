# Gloamdelve 2.0 · Windows verification

[Release notes](RELEASE_2_0.md) · [Guide](2_0/README.md) · [Build instructions](BUILD_2_0.md)

## Test scope

The Windows game uses Unreal Engine 5.9. The art pipeline uses Blender 5.3. Tests used disposable heroes in separate save directories on this PC. Gamepad drivers sent simulated events directly to Unreal and to offline browser test pages.

The official game package is the Win64 Shipping build. We tested additional scenarios with a Development build and the Unreal editor, where we could drive characters, inspect inventory and measure animation. The tour driver is disabled in Shipping. The packaged launch check requires an explicit test flag and a marked, isolated user directory.

## Loot and character progression

[Compare all 60 classes by floor range](https://sourcepointsecurity.github.io/Gloamdelve/book/LOOT.html) or [browse their weapons, buttons and skills](2_0/Classes.md).

The 100-floor loot test used 16 seeds for each class, for 96,000 simulated floor visits. It equipped improvements based on damage and toughness. It used normal attacks, level gains and items found along the way. Crafting, tides, player skill and full rotations can change the experience.

| Mean across classes | Floors 1–10 | Floors 41–50 | Floors 91–100 |
| --- | ---: | ---: | ---: |
| Equipment finds per floor | 9.1 | 16.4 | 19.1 |
| Upgrades equipped per floor | 2.18 | 1.37 | 1.23 |
| Plain share | 63.5% | 19.0% | 7.6% |
| Moonlit share | 0.4% | 16.6% | 23.1% |
| Abyssal share | 0% | 1.4% | 4.9% |

- The longest stretch without an improvement in this simulation was four floors. Estimates average rounded values from the game logs.
- **ClassGear** generated 42,000 items for each of 60 classes. All 2,520,000 rolls passed fit, power and stat checks. Each class received every base it can wear. A separate check within the same test previewed and attempted to equip every starter weapon on every class.
- **PlaceLeans** compared a regional item pool with a neutral one. In samples of 6,000 Storied finds, 603 carried the target region’s names there and 268 elsewhere. In a separate comparison across 6,000 simulated floors, a boss yielded 1,593 of its named items and an elite yielded 399. Individual drops vary.
- **Fitting room** covered nine openings, 16 gear swaps, eight inventory comparisons and 16 checks of the live model in motion. **Attributes** covered 12 distinct forecasts, spending, a cancelled refund and a return from the menu.

## Gameplay and visual checks

| Area | Coverage | Local test log names |
| --- | --- | --- |
| Heroes | All 60 classes and 480 skill views. Checked the order of selections and 72 full HD captures. | VigilRecheckLooks.log |
| Casting | Starting and alternate bars at rank 1, then both paths at ranks 6 and 40. All 2,400 button sequences released the intended skills. | VigilMatrix42Checks.log |
| Motion | Verified 480 gestures and 60 pose pairs across 146 frames. Minimum framing margin was 33 pixels in a 609-pixel character panel. | LooksStageTests.log, LooksStage_motion.csv |
| Paths | Visited 960 path cards and all 60 mastery previews. Checked 121 captures. The largest retained preview cache after trimming was 320 MiB. | LooksStudyAllTests.log |
| Bosses | Four phase checks per boss across all 96 bosses. | VigilRecheckVigil.log, VigilRecheckDeep.log |
| Other enemies | All 97 types including three summons. Observed 135 completed moves, 109 distinct moves and 55 interruptions. Checked close-ups and action shots. | DeepFoesTests.log, ProofEncountersTests.log, FaceCloseupsTests.log, FaceSurfaceTests.log |
| Regions | All 72 arrivals produced distinct walkable grids and distinct 1920 × 1080 images. The optional monument is outside the initial view at Ember Mill, the Moth Belfry and the Sea Fans in these seeds. | VigilRecheckWorld.log |
| Reactions | Tested converted Forge Blow, Arc Knife and Seed Burst, plus Pocket Sun with Frost on three Orrery paths. Checked pinned reactions, cooldown fallback, first discovery, repeated pairs and daily score isolation. | Live41ElementHitsTests.log, Live42PinLimitTests.log, Live41DiscoveriesTests.log, Live41DailyMixTests.log |
| Pets | Used all five pet commands and checked tap, repeat hold, cooldown and rest behavior. | V31RallyTests.log |
| Regional events | Confirmed that leaving the circle pauses the timer and that a completed vigil only pays once. Interacted with 18 different instruments and checked their spatial audio. | Play38RitesTests.log, Retry37InstrumentsTests.log |
| Music | Traced four layers around the world cycle, on floors 357 through 362. The boss layer rises during the encounter and fades on victory. | Retry37MusicTests.log |
| Image quality | Inspected 9,598 Unreal textures. The 274 body textures and 1,447 environment and equipment textures start at 2048 pixels. All 7,877 icons have at least 1080 pixels on their shorter side. At 1920 × 1080 all three quality presets ran at 100% internal resolution with TSR and 16× anisotropic filtering. | VigilTextures42Verify.log, Play33QualityTests.log |
| Controller | Exercised all 18 gameplay inputs, both stick circles in eight directions, both triggers at 100%, menu navigation and independent turning and selection in the live preview. | Play37ControllerTests.log, Play38SticksTests.log |
| Interruptions | Simulated controller loss, switching to another window and resuming after sleep. | Play37GuardTests.log |
| Slots | Checked 15 different hero IDs and ten checkpoints including a short press, cancel, confirmation, vacancy, replacement and restart. | VigilSlots33Test.log |

## Unreal automation

The complete project run passed 627 tests in 89 groups. Of these, 623 were clean. Four passed with a warning about a timed-out editor HTTP connectivity probe. No test failed or was skipped. The aggregate test duration was 601.58 seconds. Detailed logs and screenshots stay in the local test directory. The repository includes the test code.

## Windows distribution

Unreal processed 20,734 packages with no errors. The cooker included 20,727 and excluded seven by platform. Six warnings concerned graphics preset priorities. The project retained its settings for temporal super resolution, fog depth, Lumen mesh distance fields, two Lumen lighting settings and anisotropy.

The Windows Shipping executable was compiled again from the public C++ checkout. The cooked game data comes from the complete development project. Both executables identify as 2.0. The 1920 × 1080 splash matches the release artwork.

| Download check | Result |
| --- | --- |
| Installed game | 7,595 files and 15,538,868,999 bytes |
| Assembled ZIP64 | 15,540,322,983 bytes |
| Archive SHA-256 | `daedc2c4fa5e95e894f2727a470292539df2e8a46f9714b0f7d46f0865c18558` |
| Installation | Assembled the eight pieces locally with the installer, checked every slice and the full archive, then compared all 7,595 extracted files against the original hashes. |
| Interrupted downloads | Small test archives exercised missing data, damaged parts, restart and existing installs. |
| Upgrade | An isolated 1.0 hero retained identity, equipment, options, skill names and currency through two launches. Damage to the test save triggered recovery. The five files in the pre-upgrade snapshot were identical to the originals. |

### Packaged menus

Seven pairs of launches exercised 98 menu captures and 168 simulated button transitions. NVIDIA tests used 1024 × 768, 1280 × 720, 1920 × 1080, 2560 × 1080 and 2560 × 1440. Intel tests used 1280 × 720 and 1920 × 1080. At 1080p the GeForce RTX 5090 Laptop GPU reached the test limit of 36 fps on High. Intel Graphics recorded 17–18 fps on Small. These are short checks on a single computer.

## Save compatibility

Fifteen independent launches of 1.0 created heroes with the same name and distinct IDs. Four launches of 2.0 preserved all 15 IDs and a single copy of the 33 original files in the pre-upgrade archive. Three selected heroes passed upgrade and recovery tests. The other 12 stayed untouched. Separate simulated controller runs selected slots 1, 8 and 15. Each loaded only the expected ID and saved its upgraded skill bar.

## Guides

The five pages passed all twelve offline checks in the player folder. All 7,562 external illustrations decoded. They include 7,010 transparent Field Guide pictures, 240 Atlas images, 193 combat captures, 97 alternate portraits and the 22 screens of the illustrated introduction. The build step also compared each Field Guide alpha mask with the corresponding original export.

| Check | Result |
| --- | --- |
| Character and equipment catalog | All 60 hero bodies and all 60 starter weapons are distinct. The catalog confirmed 535 weapon models, 250 off-hands and 667 armor castings, plus 160 rings and 108 amulets. |
| Reaction recommendations | 2,700 starting combinations and 2,700 advanced combinations across the 60 classes and 45 pairs. |
| Second callings | Tested all 3,540 ordered pairs of different classes. The planner accepted 637,200 eligible button orders and rejected 106,200 ineligible orders. |
| Outfits | Checked 68,120 compatible choices across nine slots per class and 159 coordinated armor families. |
| Navigation | Checked keyboard and simulated Xbox inputs, filters, inspection, returning to a selection and controller recovery. Browser layouts included 1920 × 1080, 1280 × 720, 1024 × 768 and phone widths. |

The three 90-second films each have 2,700 frames of 1920 × 1080 H.264 video and a 48 kHz stereo AAC soundtrack. The high-bitrate and browser copies were decoded in full. Their audio matched after decoding. Interactive browser tests covered all 129 timestamp links, all 480 skill links, all 60 class equipment and reaction pages, six page widths and direct playback of the three films.

## Repeating the checks

With the source checkout, Windows downloads and browser dependencies available, run the commands below in the project folder. Supply the directory that contains the launcher. The menu test opens an isolated profile.

```powershell
$game = Read-Host 'Gloamdelve 2.0 folder'
python -B Tools/check_release.py "$game" --files
python -B Tools/check_release.py "$game" --pad --keep --size 1920x1080 --cap 36
python -B Tools/release/test_installer.py
python -B Tools/release/test_get_project.py
```

Run the `Gloamdelve` test group in Unreal Automation after [preparing the editor and the local assets](BUILD_2_0.md). The interactive tour scripts need the editor or a Development build. Several source checks also require the original build outputs, art or captures. The tests run on isolated profiles, so results do not describe the contents of your own saves.

## Limits

- The connected Xbox controller was polled at rest. In a two-minute sample it returned 14,400 readings without a disconnect or error. Full button presses, stick extremes, hot-plug and focus changes were simulated. Hand feel and rumble strength still require a player.
- A cold shader or pipeline cache can cause a noticeable pause, especially after changing quality. Measurements on this computer do not predict every other GPU.
- The image reviews check dimensions, loading, framing and sampling. Some older art has been resampled. Resolution alone cannot measure original detail.
- Scripted runs cover representative paths through the procedural world. Other rolls, save histories and hardware configurations can produce different results.
