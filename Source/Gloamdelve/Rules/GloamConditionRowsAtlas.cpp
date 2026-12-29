// The atlas combines a proven physical rule with a local change in routes, movement or pressure.
// Rule is shared by the runtime simulation and sound. The save, journal and floor preview use the unique Id.
#include "Rules/GloamConditionRows.h"

#define LOCTEXT_NAMESPACE "GloamConditionRowsAtlas"

void GloamConditionRows::FillAtlas(TArray<GloamConditions::FRow>& R)
{
	using namespace GloamConditions;
	using K = EGloamFoeKind;
	check(R.Num() == static_cast<int32>(ERule::Count));
	R.Reserve(GloamCount<EGloamBiome>() * EachRegion);

	// Copy before appending. The first block of rows is indexed by ERule.
#define GLOAM_CURRENT(Region, Title, Key, Base, First, Second, Local, Description, Arrival) \
	{ \
		FRow Entry = R[static_cast<int32>(ERule::Base)]; \
		Entry.Id = TEXT(#Key); \
		Entry.Biome = EGloamBiome::Region; \
		Entry.Name = LOCTEXT(#Key, Title); \
		Entry.After = LOCTEXT(#Key "After", Title); \
		Entry.Line = LOCTEXT(#Key "Line", Description); \
		Entry.Under = LOCTEXT(#Key "Under", Arrival); \
		Entry.Foes = { { K::First, 2.35f }, { K::Second, 1.75f } }; \
		Entry.Local; \
		R.Add(MoveTemp(Entry)); \
	}

	GLOAM_CURRENT(AshQuay, "Black Snow", BlackSnow, InFlower, AshGunner, CinderMoth, MoreSecrets = 1,
		"Ash cuts sight on both sides. Search the extra hidden room.", "Ash, still warm on the tongue.")
	GLOAM_CURRENT(AshQuay, "Fire Watch", FireWatch, GoodOrder, TinWarden, AshGunner, Hazards = 0.65f,
		"The watch walks its rounds. Traps fire a third less often.", "Wait for the last set of boots.")
	GLOAM_CURRENT(AshQuay, "Coal Tide", CoalTide, Leaking, BombRunner, TarLeech, Wake = 0.72f,
		"Smoke hides you. Spilt oil burns and seeps back.", "Do you smell lamp oil?")

	GLOAM_CURRENT(PearlCourt, "Nacre Mist", NacreMist, Milky, MirrorEelet, BellJelly, MoreSecrets = 1,
		"Watch crystals glow near intruders. Check for an extra hidden room.", "A pearl lights when a stranger draws breath.")
	GLOAM_CURRENT(PearlCourt, "Bright Verdict", BrightVerdict, Turning, GiltDecoy, ShieldBailiff, FoePace = 0.85f,
		"Rotating beams dazzle. Court guards move slowly in their finery.", "Dance with the light.")
	GLOAM_CURRENT(PearlCourt, "Open Session", OpenSession, LowWater, TinWarden, RimeOarsman, Wake = 1.2f,
		"Two secret rooms stand open. Guards see you from farther away.", "All eyes are on the door.")

	GLOAM_CURRENT(BlackOrchard, "Blossom Fall", BlossomFall, InFlower, ThornDrone, StarOwl, FoePace = 0.83f,
		"Pollen hides you and slows pursuers.", "Even the owls are sneezing.")
	GLOAM_CURRENT(BlackOrchard, "Briar Gate", BriarGate, Overgrown, KelpHound, ThornDrone, MoreSecrets = 1,
		"Cut through the hanging vines. An extra room hides in the thorns.", "Something is breathing behind that curtain.")
	GLOAM_CURRENT(BlackOrchard, "Dry Harvest", DryHarvest, DyingBack, CinderMoth, TarLeech, SoakShare = 0.18f,
		"Deep drifts of leaves burn from patch to patch. Lure foes into them.", "One spark would clear a path.")

	GLOAM_CURRENT(WhiteFerry, "Hard Crossing", HardCrossing, DeepFreeze, RimeOarsman, KelpHound, BareRooms = 1,
		"Ice makes you slide and slows your foes. One hidden berth lies open.", "Turn before the rail.")
	GLOAM_CURRENT(WhiteFerry, "Undertow", Undertow, PumpsRunning, RimeOarsman, LanternCrab, Wake = 0.7f,
		"Currents pull through passages. The roar masks your approach.", "Let the water carry you.")
	GLOAM_CURRENT(WhiteFerry, "Low Crossing", LowCrossing, LowWater, BoneLancer, RustBoar, Hazards = 0.5f,
		"Two hidden holds open. Traps run at half speed.", "Her keel is on the stones.")

	GLOAM_CURRENT(BrassAbbey, "Vow of Stillness", VowofStillness, Stopped, BrassUsher, GiltDecoy, BareRooms = 1,
		"Leave brass foes untouched to keep them asleep. A secret chapel stands open.", "Even the clappers are still.")
	GLOAM_CURRENT(BrassAbbey, "Call to Prayer", CalltoPrayer, Restless, WickPriest, ChimeTender, FoePace = 0.85f,
		"Sound carries twice as far. Slow pursuers bunch at doorways.", "One boot, a whole procession.")
	GLOAM_CURRENT(BrassAbbey, "Sun Choir", SunChoir, Singing, WireMite, CinderMoth, Hazards = 0.6f,
		"Volt leaps between crystals. Other traps fire less often.", "Stay clear of the ringing glass.")

	GLOAM_CURRENT(MoonMarket, "Shutter Hour", ShutterHour, LampsOut, LampThief, StarOwl, MoreSecrets = 1,
		"Light lamps for one minute of cover. Search for a hidden stall.", "Count the stalls again.")
	GLOAM_CURRENT(MoonMarket, "Watch Parade", WatchParade, GoodOrder, TinWarden, GiltDecoy, BareRooms = 1,
		"A storeroom stands open on the watch patrol route.", "The watch knows every shortcut.")
	GLOAM_CURRENT(MoonMarket, "Ink Auction", InkAuction, InkFlood, InkRay, PaperKite, FoePace = 0.72f,
		"Ink slows you a little and your foes nearly three times as much.", "Keep them knee-deep.")

	GLOAM_CURRENT(CoralGrave, "Red Bloom", RedBloom, Overgrown, ThornDrone, BellJelly, Wake = 0.75f,
		"Cut veils of weed to see through. Foes notice you later.", "Every grave has a curtain.")
	GLOAM_CURRENT(CoralGrave, "Reef Choir", ReefChoir, Singing, GlassUrchin, WireMite, MoreSecrets = 1,
		"Volt travels between crystals. Look for an extra hidden crypt.", "The dead sing in glass.")
	GLOAM_CURRENT(CoralGrave, "Sinking Graves", SinkingGraves, CrackedBell, RimeOarsman, GutterEel, SoakShare = 0.18f,
		"Water spreads from flooded graves. Traps fire more often.", "There was dry ground here a moment ago.")

	GLOAM_CURRENT(StormLoom, "Short Circuit", ShortCircuit, Thaw, WireMite, RimeOarsman, SoakShare = 0.63f,
		"Most of the floor conducts Volt through pools of water.", "Keep a dry boot on the shuttle.")
	GLOAM_CURRENT(StormLoom, "Full Tension", FullTension, Overpressure, AshGunner, WickPriest, Wake = 0.7f,
		"Traps fire twice as often. Valves buy ten seconds and the noise hides you.", "Take the red wheel.")
	GLOAM_CURRENT(StormLoom, "Snapped Thread", SnappedThread, GoneCold, GiltDecoy, WireMite, MoreSecrets = 1,
		"Traps stand idle. Search in the dark for another hidden room.", "Find where the thread broke.")

	GLOAM_CURRENT(PaleLibrary, "Running Ink", RunningInk, InkFlood, PaperKite, InkRay, SoakShare = 0.72f,
		"Wide pools of ink slow friend and foe by a tenth.", "That was a map, once.")
	GLOAM_CURRENT(PaleLibrary, "Loose Leaves", LooseLeaves, Burnt, PaperKite, CinderMoth, BareRooms = 1,
		"Books tumble from the shelves. One sealed stack lies open.", "Stand clear of the dictionaries.")
	GLOAM_CURRENT(PaleLibrary, "Winter Index", WinterIndex, DeepFreeze, RimeOarsman, GlassUrchin, Wake = 0.78f,
		"Ice makes you slide. Foes are slower and less alert.", "Glide softly between the shelves.")

	GLOAM_CURRENT(Hive, "Wax Spill", WaxSpill, Leaking, TarLeech, ThornDrone, FoePace = 0.76f,
		"Sticky oil slows foes, catches fire and wells up again.", "Lead them across the wax.")
	GLOAM_CURRENT(Hive, "Swarm Call", SwarmCall, Restless, ThornDrone, ClingLamprey, BareRooms = 1,
		"Every call travels twice as far. A hidden cell has split open.", "One buzz wakes a hundred wings.")
	GLOAM_CURRENT(Hive, "Brood Heat", BroodHeat, Feverish, CinderMoth, PearlDigger, Wake = 0.72f,
		"Steam masks you between bursts. Fire hits everyone 15% harder.", "Watch for bubbles underfoot.")

	GLOAM_CURRENT(StarPrison, "Jailbreak", Jailbreak, Broken, WireMite, MirrorEelet, Wake = 1.25f,
		"Guards spot you farther away. Look for an extra hidden cell.", "Somebody left a way out.")
	GLOAM_CURRENT(StarPrison, "Searchlights", Searchlights, Turning, GiltDecoy, StarOwl, MoreSecrets = 1,
		"Avoid the sweeping beams and find a second escape behind the wall.", "Walk behind the light.")
	GLOAM_CURRENT(StarPrison, "Meteor Fall", MeteorFall, FallenStar, WickPriest, CinderMoth, FoePace = 0.88f,
		"A burning star guards treasure. Its pull slows pursuers.", "Wait for the fire to ebb.")

	GLOAM_CURRENT(EmberMill, "Red Boiler", RedBoiler, Overpressure, AshGunner, BombRunner, BareRooms = 1,
		"Valves quiet double-speed traps for ten seconds. One hidden room is open.", "The foreman left in a hurry.")
	GLOAM_CURRENT(EmberMill, "Soot Choke", SootChoke, Silted, TarLeech, RustBoar, Wake = 0.65f,
		"Soot hides you. Three hits clear a clogged passage.", "Dig before the dust settles.")
	GLOAM_CURRENT(EmberMill, "Newsprint Fire", NewsprintFire, Burnt, PaperKite, WickPriest, Hazards = 0.5f,
		"Falling books strike without help. Other traps run at half speed.", "The evening edition has arrived.")

	GLOAM_CURRENT(LanternFen, "Glowfly Night", GlowflyNight, LampsLit, ThornDrone, KelpHound, BareRooms = 1,
		"Lit lamps deter shy creatures. One hidden den is open.", "Walk in the little pools of gold.")
	GLOAM_CURRENT(LanternFen, "Black Water", BlackWater, HighWater, GutterEel, TarLeech, FoePace = 0.7f,
		"Water slows you by 12% and small foes by 30%. Large ones wade freely.", "Save the shallows for yourself.")
	GLOAM_CURRENT(LanternFen, "Reed Fire", ReedFire, DyingBack, ThornDrone, ClingLamprey, MoreSecrets = 1,
		"Dry reeds catch from each other. Search behind them for another hidden den.", "Watch which way the sparks go.")

	GLOAM_CURRENT(BoneFlats, "Buried Road", BuriedRoad, Silted, BoneLancer, RustBoar, MoreSecrets = 1,
		"Three blows clear a buried road. An extra chamber hides in the bank.", "The first blow sounds like teeth.")
	GLOAM_CURRENT(BoneFlats, "Rib Echo", RibEcho, Restless, BoneLancer, PearlDigger, Wake = 0.65f,
		"They see poorly here, but each shout carries twice as far.", "Stay quiet between the ribs.")
	GLOAM_CURRENT(BoneFlats, "Salt Break", SaltBreak, LowWater, AshGunner, LanternCrab, FoePace = 1.12f,
		"Two buried rooms lie open. Foes run faster on the hard crust.", "That is the sound of feet on salt.")

	GLOAM_CURRENT(EchoWells, "Double Voice", DoubleVoice, Singing, WireMite, ChimeTender, BareRooms = 1,
		"Crystal strikes travel in chains. A secret chamber stands open.", "The well answers in lightning.")
	GLOAM_CURRENT(EchoWells, "Root Curtain", RootCurtain, Overgrown, ThornDrone, PaperKite, FoePace = 0.82f,
		"Cut the hanging weed for a view. Roots slow pursuers.", "A blade makes a window.")
	GLOAM_CURRENT(EchoWells, "Cold Shaft", ColdShaft, Milky, GiltDecoy, StarOwl, Hazards = 0.5f,
		"Look for glowing crystals in the fog. Traps run at half speed.", "See that glow on the far side?")

	GLOAM_CURRENT(NeedleSea, "Shattered Floe", ShatteredFloe, Broken, GlassUrchin, RimeOarsman, FoePace = 0.84f,
		"Shards slow foes. An extra room hides behind the ice.", "Follow the longest crack.")
	GLOAM_CURRENT(NeedleSea, "Ice Run", IceRun, DeepFreeze, RimeOarsman, WireMite, MoreSecrets = 1,
		"You slide on the ice. Turn early to reach an extra hidden room.", "Give yourself room to stop.")
	GLOAM_CURRENT(NeedleSea, "Live Melt", LiveMelt, Thaw, WireMite, GlassUrchin, FoePace = 0.78f,
		"Meltwater conducts Volt and slows foes.", "Leave a little ice between you.")

	GLOAM_CURRENT(TarWharf, "Pitch Leak", PitchLeak, Leaking, TarLeech, BombRunner, SoakShare = 0.18f,
		"Pitch covers nearly a fifth of the wharf. Burnt pools refill.", "The boards are sweating black.")
	GLOAM_CURRENT(TarWharf, "Dock Curfew", DockCurfew, LampsOut, LampThief, KelpHound, Wake = 0.75f,
		"Darkness masks you. Light a lamp for a minute to deter hounds.", "Save one match for the way out.")
	GLOAM_CURRENT(TarWharf, "Spring Tide", SpringTide, CrackedBell, AshGunner, TinWarden, BareRooms = 1,
		"Water spreads over the planks and one hidden warehouse stands open.", "The water has lifted a latch.")

	GLOAM_CURRENT(TideClock, "Slack Hour", SlackHour, Stopped, BrassUsher, GiltDecoy, MoreSecrets = 1,
		"Brass foes sleep until struck. Check the still gears for a hidden room.", "Leave the spring alone.")
	GLOAM_CURRENT(TideClock, "Fast Hand", FastHand, Turning, PaperKite, MirrorEelet, Hazards = 1.35f,
		"Beams sweep the dial and traps fire more often.", "Mind the second hand.")
	GLOAM_CURRENT(TideClock, "Flood Hour", FloodHour, PumpsRunning, RimeOarsman, BoneLancer, BareRooms = 1,
		"Currents carry you down the halls. A hidden room is open.", "Catch the tide before it turns.")

	GLOAM_CURRENT(LastLight, "Long Dusk", LongDusk, LampsLit, KelpHound, StarOwl, MoreSecrets = 1,
		"Stay in lamplight to escape shy hunters. An extra chamber lies hidden.", "The wick points towards the wall.")
	GLOAM_CURRENT(LastLight, "Dawn Fog", DawnFog, InFlower, ThornDrone, TarLeech, BareRooms = 1,
		"A bright haze masks you. A secret room lies open.", "The horizon has come indoors.")
	GLOAM_CURRENT(LastLight, "Falling Sun", FallingSun, FallenStar, AshGunner, PaperKite, Hazards = 0.55f,
		"Wait for the fallen star to cool and claim its prize. Traps run slowly.", "One last pocket of daylight.")

	GLOAM_CURRENT(SableDelta, "Squid Run", SquidRun, InkFlood, SiltSkater, InkRay, BareRooms = 1,
		"Wading through ink slows both sides. A storehouse stands open on the bank.", "Ink on the reeds, ink on your cuffs.")
	GLOAM_CURRENT(SableDelta, "Mud Season", MudSeason, Silted, SiltSkater, ThornDrone, Hazards = 0.72f,
		"Three strikes break the mud across a path. Traps fire more slowly.", "The bank gave way last night.")
	GLOAM_CURRENT(SableDelta, "Salt Wedge", SaltWedge, PumpsRunning, GutterEel, SiltSkater, MoreSecrets = 1,
		"Let currents sweep you towards the bends. An extra chamber lies hidden.", "The river has turned on itself.")

	GLOAM_CURRENT(OpalMine, "Fire Vein", FireVein, Singing, OpalCrab, GlassUrchin, Wake = 0.68f,
		"Strikes leap from crystal to crystal. Foes are slow to notice you.", "A little music under every step.")
	GLOAM_CURRENT(OpalMine, "Wheel of Glass", WheelOfGlass, Turning, MirrorEelet, OpalCrab, BareRooms = 1,
		"Beams sweep the shafts. A hidden chamber stands open.", "They left the great saw turning.")
	GLOAM_CURRENT(OpalMine, "Cave In", OpalCaveIn, Broken, OpalCrab, RustBoar, Hazards = 1.28f,
		"Sharp flakes slow pursuers. Traps fire more often.", "The pillars have begun to split.")

	GLOAM_CURRENT(CrowsNest, "Squall Watch", SquallWatch, Restless, RiggingWasp, StarOwl, FoePace = 1.12f,
		"The squall obscures you. A shout travels twice as far and foes close fast.", "Mind the crosswind above the rail.")
	GLOAM_CURRENT(CrowsNest, "Black Pennant", BlackPennant, LampsOut, KelpHound, RiggingWasp, BareRooms = 1,
		"Relight a lamp to keep the hounds back. The signal loft stands open.", "Every flag flies at half mast.")
	GLOAM_CURRENT(CrowsNest, "Blue Meteor", BlueMeteor, FallenStar, RiggingWasp, CinderMoth, MoreSecrets = 1,
		"A fallen star holds a prize once it cools. Search for another hidden room.", "Something has punched a hole in the sail.")

	GLOAM_CURRENT(VerdantEngine, "Vine Belt", VineBelt, Overgrown, VineSaw, ThornDrone, Hazards = 0.66f,
		"Cut the creepers to see beyond them. Roots delay the traps.", "Those runners are driving the engine.")
	GLOAM_CURRENT(VerdantEngine, "Steam Orchard", SteamOrchard, Overpressure, VineSaw, AshGunner, MoreSecrets = 1,
		"Turn a valve to quiet fast traps for ten seconds. Look for a hidden room.", "Green steam bleeds from the bark.")
	GLOAM_CURRENT(VerdantEngine, "Resin Fire", ResinFire, DyingBack, VineSaw, BombRunner, FoePace = 1.14f,
		"Burning brush spreads fire. Enemies run faster on the dry ground.", "The sap smells of lamp oil.")

	GLOAM_CURRENT(RimeTemple, "Mirror Steps", MirrorSteps, DeepFreeze, RimeAcolyte, RimeOarsman, FoePace = 0.78f,
		"You coast on the ice. Your pursuers take shorter steps.", "Even the steps have frozen smooth.")
	GLOAM_CURRENT(RimeTemple, "Incense Hour", IncenseHour, InFlower, RimeAcolyte, StarOwl, Wake = 0.6f,
		"Incense dulls sight and masks the sound of your approach.", "Somebody has lit the censers.")
	GLOAM_CURRENT(RimeTemple, "Votive Melt", VotiveMelt, Thaw, MirrorEelet, RimeAcolyte, BareRooms = 1,
		"Volt travels over meltwater. The offering room stands open.", "Thin rivers run down the altar.")

	GLOAM_CURRENT(SunkenThrone, "King Tide", KingTide, HighWater, PearlGuard, LanternCrab, MoreSecrets = 1,
		"Water slows small foes more than you. Find another chamber below the dais.", "Gold coins wash up on the stairs.")
	GLOAM_CURRENT(SunkenThrone, "Pearl Divers", PearlDivers, LowWater, PearlGuard, RimeOarsman, Wake = 0.64f,
		"Two chambers emerge at low tide. Guards are slow to notice you.", "The tide has taken the floor away.")
	GLOAM_CURRENT(SunkenThrone, "Crown Light", CrownLight, LampsLit, KelpHound, PearlGuard, Hazards = 1.23f,
		"Lit lamps ward off hounds. Traps spring faster near the throne.", "One pearl in the crown still burns.")

	GLOAM_CURRENT(WhaleRoad, "The Long Dive", WhaleRoadTheLongDive, HighWater, BonePilot, ClingLamprey, Wake = 0.57f,
		"The whales drown out your footsteps. Small foes wade slowly.", "Hold your breath. Here they come.")
	GLOAM_CURRENT(WhaleRoad, "Rib Passage", WhaleRoadRibPassage, Silted, BoneLancer, BonePilot, BareRooms = 1,
		"Break the silt with three blows. One rib chamber stands open.", "A jawbone arches over the road.")
	GLOAM_CURRENT(WhaleRoad, "Spout Tide", WhaleRoadSpoutTide, PumpsRunning, BonePilot, BellJelly, Hazards = 0.61f,
		"Currents carry you through passages. Traps spring less often.", "The road itself is moving.")

	GLOAM_CURRENT(CopperMarsh, "Green Tarnish", CopperMarshGreenTarnish, Overgrown, PennySlug, ThornDrone, MoreSecrets = 1,
		"Cut through the reeds and search the hidden copper shed.", "The reeds ring like little coins.")
	GLOAM_CURRENT(CopperMarsh, "Firewater", CopperMarshFirewater, Leaking, TarLeech, PennySlug, FoePace = 0.81f,
		"Oil burns and wells back up. Your pursuers move slowly.", "Keep a lid on that lantern.")
	GLOAM_CURRENT(CopperMarsh, "Wire Grass", CopperMarshWireGrass, Singing, PennySlug, WireMite, Wake = 1.23f,
		"Volt leaps between crystals. Foes can hear you from farther off.", "The grass stands straight up.")

	GLOAM_CURRENT(MirrorDock, "Other Shore", MirrorDockOtherShore, Milky, EchoSailor, MirrorEelet, MoreSecrets = 1,
		"Look for crystals stirring in the fog and a room behind the quay.", "There's another boat in the glass.")
	GLOAM_CURRENT(MirrorDock, "Splinter Fleet", MirrorDockSplinterFleet, Broken, OpalCrab, EchoSailor, Wake = 0.68f,
		"Beware loose glass on the way to a secret room. The crash hides you.", "Someone has thrown a stone.")
	GLOAM_CURRENT(MirrorDock, "Borrowed Sun", MirrorDockBorrowedSun, Turning, EchoSailor, WaxDancer, Hazards = 0.64f,
		"Moving beams dazzle. Traps take longer to reset.", "Count your shadows.")

	GLOAM_CURRENT(KilnBay, "First Firing", KilnBayFirstFiring, Overpressure, GlazeTick, BombRunner, BareRooms = 1,
		"Turn a valve to calm the vents. The kiln store lies open.", "The glazes are beginning to run.")
	GLOAM_CURRENT(KilnBay, "Clay Dust", KilnBayClayDust, InFlower, CoalWorm, GlazeTick, FoePace = 0.8f,
		"Dust hides you and your foes. Enemies drag their feet in the clay.", "Even the air is terracotta.")
	GLOAM_CURRENT(KilnBay, "Dead Kilns", KilnBayDeadKilns, GoneCold, GlazeTick, RustBoar, MoreSecrets = 1,
		"The dark kilns are safe. Search the cooling chamber for a hidden room.", "The potters left without their cups.")

	GLOAM_CURRENT(PoppyBanks, "Deep Sleep", PoppyBanksDeepSleep, InFlower, DrowseBat, StarOwl, Wake = 0.55f,
		"The haze limits sight and dulls the senses of sleeping foes.", "A red petal lands on your tongue.")
	GLOAM_CURRENT(PoppyBanks, "Oil Seed", PoppyBanksOilSeed, DyingBack, CinderMoth, DrowseBat, BareRooms = 1,
		"Fire spreads between dry plants. The seed store stands open.", "The pods rattle when you pass.")
	GLOAM_CURRENT(PoppyBanks, "Petal Curtain", PoppyBanksPetalCurtain, Overgrown, DrowseBat, Mossback, Hazards = 0.5f,
		"Cut the vines to see through doorways. Traps strike half as often.", "The flowers grew across the way.")

	GLOAM_CURRENT(CompassCourt, "True North", CompassCourtTrueNorth, Stopped, CompassSquire, TinWarden, Wake = 1.31f,
		"Leave brass constructs untouched. A single strike wakes them. Sound carries.", "Every needle points at you.")
	GLOAM_CURRENT(CompassCourt, "Four Winds", CompassCourtFourWinds, Turning, RiggingWasp, CompassSquire, FoePace = 0.79f,
		"Sweep around the turning lights. The court guards move slowly.", "The court has lost its bearings.")
	GLOAM_CURRENT(CompassCourt, "Magnetic Rain", CompassCourtMagneticRain, FallenStar, CompassSquire, GiltDecoy, MoreSecrets = 1,
		"Search the fallen star after it cools and find a hidden vault nearby.", "Even your buckles strain toward the crater.")

	GLOAM_CURRENT(MothBelfry, "Soft Wings", MothBelfrySoftWings, InFlower, HushMoth, StarMoth, Hazards = 0.58f,
		"Wing dust veils the belfry. The trap clock runs slowly.", "Listen for the wings between strokes.")
	GLOAM_CURRENT(MothBelfry, "Sounding Hour", MothBelfrySoundingHour, Restless, WickPriest, HushMoth, BareRooms = 1,
		"Noise rouses nearby sleepers. One chamber beneath the bells is open.", "The first stroke knocks down a feather.")
	GLOAM_CURRENT(MothBelfry, "Fire Moths", MothBelfryFireMoths, Burnt, HushMoth, CinderMoth, FoePace = 1.14f,
		"Watch for falling books and fast enemies among the embers.", "A prayer book opens in midair.")

	GLOAM_CURRENT(CandleDrift, "Last Taper", CandleDriftLastTaper, LampsOut, WaxDrifter, LanternCrab, Wake = 0.62f,
		"Light lamps for a minute of shelter. Enemies are slow to notice you.", "One flame waits behind the glass.")
	GLOAM_CURRENT(CandleDrift, "Melt Run", CandleDriftMeltRun, Leaking, InkRay, WaxDrifter, Hazards = 0.54f,
		"Spilled oil burns and seeps back. Traps have a long recovery.", "Wax trails into the gutters.")
	GLOAM_CURRENT(CandleDrift, "Procession", CandleDriftProcession, GoodOrder, WaxDrifter, BellJelly, MoreSecrets = 1,
		"Dodge the patrols in the bright aisles. A secret room holds more lights.", "The candles are drifting in pairs.")

	GLOAM_CURRENT(JettyNine, "Lift Shift", JettyNineLiftShift, GoodOrder, ChainHauler, TinWarden, Wake = 1.29f,
		"The watch walks in full light. Guards spot intruders early.", "The cranes have changed hands.")
	GLOAM_CURRENT(JettyNine, "Rust Leak", JettyNineRustLeak, Leaking, RustBoar, ChainHauler, FoePace = 0.76f,
		"Oil creeps back after burning. Rust slows the work crew.", "The ninth crane has begun to weep.")
	GLOAM_CURRENT(JettyNine, "Brake Failure", JettyNineBrakeFailure, Overpressure, ChainHauler, WireMite, MoreSecrets = 1,
		"A valve silences the vents for ten seconds. Check for a hidden shed.", "Stay clear of the whistling pipes.")

	GLOAM_CURRENT(EelRun, "Flash Shoal", EelRunFlashShoal, Singing, BatteryFry, GutterEel, FoePace = 1.13f,
		"Volt jumps between crystals and the shoal moves quickly.", "White streaks race along the channel.")
	GLOAM_CURRENT(EelRun, "Sluice Rush", EelRunSluiceRush, PumpsRunning, DepthCharge, BatteryFry, BareRooms = 1,
		"Ride the currents toward an open storeroom.", "Water tugs at your ankles.")
	GLOAM_CURRENT(EelRun, "Slack Current", EelRunSlackCurrent, GoneCold, BatteryFry, KelpHound, Wake = 0.54f,
		"Cold vents stand silent. Slip past the sleepy eels in darkness.", "The eels are tying themselves in knots.")

	GLOAM_CURRENT(LilySteps, "Lotus Fog", LilyStepsLotusFog, InFlower, LilyHopper, BellJelly, MoreSecrets = 1,
		"Pollen hides both sides. Search the terraces for a hidden room.", "Every blossom has opened at once.")
	GLOAM_CURRENT(LilySteps, "Pads Afloat", LilyStepsPadsAfloat, HighWater, GutterEel, LilyHopper, Hazards = 0.6f,
		"Flooded steps slow small foes. Traps take longer between strikes.", "You can hear frogs above you.")
	GLOAM_CURRENT(LilySteps, "Empty Pond", LilyStepsEmptyPond, LowWater, LilyHopper, MirrorEelet, FoePace = 1.12f,
		"Two rooms lie exposed. The hunters are quick on dry stone.", "Only the lily roots are left.")

	GLOAM_CURRENT(Sundial, "White Noon", SundialWhiteNoon, Turning, SunScarab, GiltDecoy, Wake = 0.63f,
		"Turning sunlight dazzles. Guards lose sight of you easily.", "All the shadows have moved.")
	GLOAM_CURRENT(Sundial, "Stone Minute", SundialStoneMinute, Stopped, PearlGuard, SunScarab, BareRooms = 1,
		"Striking a brass machine starts it again. One chamber lies open.", "A bird hangs still above the dial.")
	GLOAM_CURRENT(Sundial, "Starfall Sand", SundialStarfallSand, FallenStar, SunScarab, AshGunner, Hazards = 0.62f,
		"A burning star guards a prize. Traps reset slowly in the sand.", "Fresh glass underfoot.")

	GLOAM_CURRENT(MarbleBaths, "Foam Flood", MarbleBathsFoamFlood, HighWater, SoapJelly, BellJelly, Wake = 0.6f,
		"Wade slowly in the pools. Foam masks your approach.", "The tubs are boiling over.")
	GLOAM_CURRENT(MarbleBaths, "Bathhouse Steam", MarbleBathsBathhouseSteam, Milky, LanternCrab, SoapJelly, FoePace = 0.74f,
		"Look for glowing crystals in the steam. The bathers move slowly.", "A warm bead settles on your nose.")
	GLOAM_CURRENT(MarbleBaths, "Dry Mosaic", MarbleBathsDryMosaic, LowWater, SoapJelly, PearlGuard, Hazards = 1.24f,
		"Two rooms have drained. The trap clock runs fast on dry land.", "A mosaic gleams beneath the scum.")

	GLOAM_CURRENT(GullRookery, "Nesting Hour", GullRookeryNestingHour, Restless, CliffGull, StarOwl, MoreSecrets = 1,
		"One cry rouses the flock. Look for another nest behind a wall.", "A hundred heads turn.")
	GLOAM_CURRENT(GullRookery, "Down Storm", GullRookeryDownStorm, InFlower, PaperKite, CliffGull, FoePace = 0.77f,
		"Drifting feathers hide you and slow pursuers.", "A white feather brushes your eyelid.")
	GLOAM_CURRENT(GullRookery, "Watch Eggs", GullRookeryWatchEggs, GoodOrder, CliffGull, KelpHound, Hazards = 0.66f,
		"Patrols guard the bright nests. Traps fire less often.", "Tiny tracks circle every nest.")

	GLOAM_CURRENT(Fumarole, "Yellow Smoke", FumaroleYellowSmoke, Milky, VentImp, ClingLamprey, Wake = 0.67f,
		"Glowing crystals give away movement. Sulfur dulls the hunters' senses.", "Breathe through your sleeve.")
	GLOAM_CURRENT(Fumarole, "Pressure Drop", FumarolePressureDrop, GoneCold, DepthCharge, VentImp, FoePace = 1.15f,
		"Dormant vents leave a dark route. Foes cross it fast.", "Even the steam has gone to ground.")
	GLOAM_CURRENT(Fumarole, "Fever Pit", FumaroleFeverPit, Feverish, VentImp, CoalWorm, MoreSecrets = 1,
		"Fire hurts everyone more. Search for a chamber beyond the steam.", "The rock is hot enough to cook on.")

	GLOAM_CURRENT(SpindleWood, "Knotted Paths", SpindleWoodKnottedPaths, Overgrown, SpindleCrab, VineSaw, Hazards = 0.68f,
		"Cut kelp curtains at the doors. Vines slow the traps.", "Branches tie themselves in knots.")
	GLOAM_CURRENT(SpindleWood, "Bark Tinder", SpindleWoodBarkTinder, DyingBack, TarLeech, SpindleCrab, FoePace = 0.84f,
		"One spark can light a row of dry heaps. Foes move slowly.", "The trees are peeling.")
	GLOAM_CURRENT(SpindleWood, "Seed Cloud", SpindleWoodSeedCloud, InFlower, SpindleCrab, ThornDrone, BareRooms = 1,
		"Seeds obscure the view. One nursery stands open.", "Little wings turn as they fall.")

	GLOAM_CURRENT(RubyFissure, "Rose Fracture", RubyFissureRoseFracture, Broken, GarnetBorer, OpalCrab, Hazards = 0.65f,
		"Shards cover a hidden approach. Traps have a slower rhythm.", "A hairline crack races up the wall.")
	GLOAM_CURRENT(RubyFissure, "Facet Choir", RubyFissureFacetChoir, Singing, WireMite, GarnetBorer, Wake = 1.26f,
		"Volt travels down the seams. Enemies notice distant movement.", "The whole seam hums in tune.")
	GLOAM_CURRENT(RubyFissure, "Red Furnace", RubyFissureRedFurnace, Feverish, GarnetBorer, CinderMoth, FoePace = 0.78f,
		"Fire burns harder. Even the quarry crew keeps a slower pace.", "The rubies glow from within.")

	GLOAM_CURRENT(PaperFleet, "Black Sails", PaperFleetBlackSails, InkFlood, PaperSwift, InkRay, Wake = 0.62f,
		"Wading through ink slows both sides. Sails hide your approach.", "Black letters run into the water.")
	GLOAM_CURRENT(PaperFleet, "Crease Fire", PaperFleetCreaseFire, Burnt, PaperKite, PaperSwift, MoreSecrets = 1,
		"Falling books make the deck dangerous. Look for the hidden hold.", "The paper hulls are curling up.")
	GLOAM_CURRENT(PaperFleet, "Letter Tide", PaperFleetLetterTide, PumpsRunning, PaperSwift, InkSnail, Hazards = 0.72f,
		"Moving water carries you through channels. Traps take longer to reset.", "A letter swims past you.")

	GLOAM_CURRENT(Cistern, "Broken Bridle", CisternBrokenBridle, CrackedBell, ChainPot, RustBoar, FoePace = 0.72f,
		"Water spreads across the floor. Enemies struggle to keep pace.", "A great chain falls into the water.")
	GLOAM_CURRENT(Cistern, "Last Cup", CisternLastCup, LowWater, LanternCrab, ChainPot, Wake = 1.27f,
		"Two rooms stand empty of water. Voices travel across the dry tanks.", "A drop strikes the bottom.")
	GLOAM_CURRENT(Cistern, "Pendulum", CisternPendulum, Turning, ChainPot, TinWarden, MoreSecrets = 1,
		"Moving beams dazzle. Search behind the water jars for a hidden room.", "The shadows swing like a pendulum.")

	GLOAM_CURRENT(CoralKilns, "Breath of Glass", CoralKilnsBreathofGlass, Overpressure, CoralAnvil, GlassUrchin, BareRooms = 1,
		"Calm the vents at a valve. One workshop stands open.", "The blowpipes begin to whistle.")
	GLOAM_CURRENT(CoralKilns, "Molten Reeds", CoralKilnsMoltenReeds, DyingBack, KelpHound, CoralAnvil, Wake = 0.73f,
		"Fire travels through the dry heaps. Smoke helps you pass unseen.", "Copper sparks fall from every frond.")
	GLOAM_CURRENT(CoralKilns, "Grotto Prism", CoralKilnsGrottoPrism, Singing, CoralAnvil, MirrorEelet, Hazards = 0.57f,
		"Volt leaps from crystal to crystal. Traps leave you more time.", "The flame has split into seven colours.")

	GLOAM_CURRENT(ReefHunt, "Drive Hunt", ReefHuntDriveHunt, Restless, NetRunner, BoneLancer, FoePace = 1.11f,
		"The hunters run fast. Disturbing one brings others.", "A horn sounds across the camp.")
	GLOAM_CURRENT(ReefHunt, "Empty Nets", ReefHuntEmptyNets, Overgrown, ClingLamprey, NetRunner, MoreSecrets = 1,
		"Slice the green screens across doorways to find a hidden room.", "Something still stirs in the nets.")
	GLOAM_CURRENT(ReefHunt, "Lantern Hunt", ReefHuntLanternHunt, LampsOut, NetRunner, Shutterback, BareRooms = 1,
		"Relight lamps for brief shelter. The old bait store stands open.", "The watch has doused its lights.")

	GLOAM_CURRENT(WindFarm, "Pitch Change", WindFarmPitchChange, Turning, SailKite, RiggingWasp, FoePace = 0.78f,
		"Turning beams blind. Guards walk into the wind slowly.", "The sails turn against the wind.")
	GLOAM_CURRENT(WindFarm, "Seized Axle", WindFarmSeizedAxle, Stopped, TinWarden, SailKite, MoreSecrets = 1,
		"The brass machinery sleeps until hit. Check the mill for a hidden room.", "A gull has landed on a blade.")
	GLOAM_CURRENT(WindFarm, "Flour Wind", WindFarmFlourWind, Silted, SailKite, KelpHound, Hazards = 0.68f,
		"Three blows clear a packed passage. The trap wheels turn slowly.", "The mill has ground up the road.")

	GLOAM_CURRENT(UrchinBed, "Spine Break", UrchinBedSpineBreak, Broken, BarbCreeper, GlassUrchin, FoePace = 0.74f,
		"Loose shards hide a secret route. Enemies pick their way through.", "Mind the purple points.")
	GLOAM_CURRENT(UrchinBed, "Purple Veil", UrchinBedPurpleVeil, Milky, BellJelly, BarbCreeper, BareRooms = 1,
		"Glowing crystals betray anyone nearby. A poolside room lies open.", "The pool has clouded over.")
	GLOAM_CURRENT(UrchinBed, "Seed Pearls", UrchinBedSeedPearls, Singing, BarbCreeper, OpalCrab, Wake = 0.61f,
		"Volt arcs from crystal to crystal. The echo hides your steps.", "A prickling sound runs along the reef.")

	GLOAM_CURRENT(AmberWake, "Resin Smoke", AmberWakeResinSmoke, InFlower, ResinWasp, ThornDrone, Hazards = 0.64f,
		"A sweet haze veils both sides. Resin slows the traps.", "The air tastes of honey.")
	GLOAM_CURRENT(AmberWake, "Long Sleep", AmberWakeLongSleep, LampsLit, Dreamcalf, ResinWasp, Wake = 0.52f,
		"Lit lamps ward off hunters. Move while the guards are drowsy.", "An eyelid flutters in the amber.")
	GLOAM_CURRENT(AmberWake, "Pitch Bleed", AmberWakePitchBleed, Leaking, ResinWasp, TarLeech, BareRooms = 1,
		"Burning oil returns. One chamber in the resin is open.", "Black drops swell under the gold.")

	GLOAM_CURRENT(ChalkMaze, "Soft Walls", ChalkMazeSoftWalls, Silted, ChalkCrawler, SiltSkater, MoreSecrets = 1,
		"Three hits clear a blocked corridor. Search for a hidden fossil room.", "Scratch the wall with a nail.")
	GLOAM_CURRENT(ChalkMaze, "Whiteout", ChalkMazeWhiteout, Milky, MirrorEelet, ChalkCrawler, Wake = 0.56f,
		"Crystals glow through the haze. Hunters see very little.", "The air has turned to chalk.")
	GLOAM_CURRENT(ChalkMaze, "Fossil Dust", ChalkMazeFossilDust, InFlower, ChalkCrawler, InkSnail, FoePace = 0.82f,
		"Dust hides the paths. Enemies cross the maze slowly.", "Tiny shells tumble out of the walls.")

	GLOAM_CURRENT(MoonPool, "Black Moon", MoonPoolBlackMoon, LampsOut, ShadowFry, WickPriest, MoreSecrets = 1,
		"Light a lamp for a minute of shelter. Search for another chamber.", "A shadow swallows the moon.")
	GLOAM_CURRENT(MoonPool, "Twin Moon", MoonPoolTwinMoon, FallenStar, StarMoth, ShadowFry, FoePace = 0.75f,
		"Wait for the fallen star to cool. Enemies move slowly in its wake.", "There are two moons in the water.")
	GLOAM_CURRENT(MoonPool, "Silver Lens", MoonPoolSilverLens, Turning, ShadowFry, MirrorEelet, Wake = 1.23f,
		"Sweeping beams dazzle. Guards see farther along the rim.", "The moon is following you.")

	GLOAM_CURRENT(PumiceReach, "Stone Rafts", PumiceReachStoneRafts, PumpsRunning, RaftLouse, RimeOarsman, Wake = 0.65f,
		"Currents drag you down the passages. Their rumble hides your steps.", "A boulder bumps against the bank.")
	GLOAM_CURRENT(PumiceReach, "Steam Crack", PumiceReachSteamCrack, Overpressure, BombRunner, RaftLouse, BareRooms = 1,
		"Open a valve to stop the jets briefly. The quarry store lies open.", "Small stones jump before the steam.")
	GLOAM_CURRENT(PumiceReach, "Ash Banks", PumiceReachAshBanks, Silted, RaftLouse, AshGunner, FoePace = 0.79f,
		"Strike silt three times to clear it. Enemies move slowly through ash.", "Dust settles in the shallows.")

	GLOAM_CURRENT(DyeWorks, "Midnight Blue", DyeWorksMidnightBlue, InkFlood, DyeLeech, InkRay, MoreSecrets = 1,
		"Ink slows every step. Look for a secret room behind the dye vats.", "The vats have overflowed.")
	GLOAM_CURRENT(DyeWorks, "Drying Lines", DyeWorksDryingLines, Overgrown, PaperKite, DyeLeech, Wake = 0.59f,
		"Cut the curtains at each doorway. The dyers rarely see you coming.", "The washing has turned green.")
	GLOAM_CURRENT(DyeWorks, "Dye Boilers", DyeWorksDyeBoilers, Feverish, DyeLeech, WaxDancer, Hazards = 0.71f,
		"Fire burns hotter. The pressure slows the other traps.", "Violet bubbles break the surface.")

	GLOAM_CURRENT(SwordGarden, "Steel Thicket", SwordGardenSteelThicket, Overgrown, SedgeMantis, VineSaw, FoePace = 0.74f,
		"Clear each doorway with a cut. Slow hunters follow behind.", "The reeds have grown an edge.")
	GLOAM_CURRENT(SwordGarden, "Razor Rain", SwordGardenRazorRain, Broken, BoneLancer, SedgeMantis, Wake = 0.71f,
		"Step around shards to a hidden room. The rain masks your footsteps.", "Every fallen blade points east.")
	GLOAM_CURRENT(SwordGarden, "Blade Bloom", SwordGardenBladeBloom, InFlower, SedgeMantis, StarOwl, Hazards = 1.32f,
		"Pollen hides both sides. Traps spring quickly in the flower beds.", "Steel flowers open with a click.")

	GLOAM_CURRENT(Icebreaker, "Pack Ice", IcebreakerPackIce, DeepFreeze, IceOtter, RimeOarsman, MoreSecrets = 1,
		"Coast across the ice and search for the hidden crew cabin.", "The whole hull is frozen in place.")
	GLOAM_CURRENT(Icebreaker, "Free Passage", IcebreakerFreePassage, Thaw, WireMite, IceOtter, FoePace = 1.12f,
		"Volt spreads across the meltwater. Raiders move fast.", "Snow slides off the bow.")
	GLOAM_CURRENT(Icebreaker, "Distress Call", IcebreakerDistressCall, CrackedBell, IceOtter, Shutterback, Wake = 1.24f,
		"Water spreads from the leaking bell. The crew hears you from afar.", "A bell rings below the waterline.")

	GLOAM_CURRENT(ConchHall, "Spiral Echo", ConchHallSpiralEcho, Restless, TrumpetSnail, WickPriest, BareRooms = 1,
		"Waking one listener can rouse the hall. A sound chamber is open.", "Your footsteps return in a different key.")
	GLOAM_CURRENT(ConchHall, "Shell Chorus", ConchHallShellChorus, Singing, BellJelly, TrumpetSnail, FoePace = 0.8f,
		"Volt jumps along the crystals. Listeners are slow on their feet.", "A distant voice finds its harmony.")
	GLOAM_CURRENT(ConchHall, "Pearl Smoke", ConchHallPearlSmoke, Milky, TrumpetSnail, InkRay, MoreSecrets = 1,
		"Watch the crystals for movement in the mist. Search for a hidden room.", "Something is singing in the fog.")

	GLOAM_CURRENT(SharkTeeth, "Blood Scent", SharkTeethBloodScent, Restless, RazorFin, ClingLamprey, FoePace = 1.14f,
		"Hunters move quickly. A single noise can stir a whole pack.", "Something big circles below.")
	GLOAM_CURRENT(SharkTeeth, "Tooth Fall", SharkTeethToothFall, Broken, GlassUrchin, RazorFin, Hazards = 0.58f,
		"Shards surround a hidden chamber. Traps strike less often.", "A white point clatters to the floor.")
	GLOAM_CURRENT(SharkTeeth, "Feeding Tide", SharkTeethFeedingTide, HighWater, RazorFin, LanternCrab, Wake = 1.22f,
		"Deep water slows small foes. Hunters notice you from farther away.", "The water is turning red.")

	GLOAM_CURRENT(OysterBanks, "Empty Cages", OysterBanksEmptyCages, LowWater, OysterKnight, PearlGuard, FoePace = 0.82f,
		"Two rooms have drained. The pickers are slow between the cages.", "The beds lie open to the sky.")
	GLOAM_CURRENT(OysterBanks, "Milky Spawn", OysterBanksMilkySpawn, Milky, OpalCrab, OysterKnight, Hazards = 0.57f,
		"Near intruders make crystals glow. Traps take longer to reset.", "A cloud rises from the oyster beds.")
	GLOAM_CURRENT(OysterBanks, "Night Pickers", OysterBanksNightPickers, LampsOut, OysterKnight, KelpHound, MoreSecrets = 1,
		"Relight lamps to deter hounds. Search the banks for a hidden store.", "Distant lights vanish one by one.")

	GLOAM_CURRENT(ThunderHead, "Forked Current", ThunderHeadForkedCurrent, Thaw, RodKnight, WireMite, Wake = 0.59f,
		"Volt spreads over meltwater. Thunder covers your footsteps.", "A blue flash splits the ice.")
	GLOAM_CURRENT(ThunderHead, "Ball Lightning", ThunderHeadBallLightning, FallenStar, DepthCharge, RodKnight, BareRooms = 1,
		"Take a prize when the star cools. A tower room stands open.", "A ball of light skips across the floor.")
	GLOAM_CURRENT(ThunderHead, "Static Field", ThunderHeadStaticField, Singing, RodKnight, StarMoth, FoePace = 1.14f,
		"Volt leaps along the crystals. Hunters close in quickly.", "Your hair stands on end.")

	GLOAM_CURRENT(GlassComet, "Green Impact", GlassCometGreenImpact, FallenStar, MeteorWisp, OpalCrab, Hazards = 0.65f,
		"A cooling star hides a prize. Traps reset slowly in the crater.", "Green sparks drift up like snow.")
	GLOAM_CURRENT(GlassComet, "Glass Hail", GlassCometGlassHail, Broken, MirrorEelet, MeteorWisp, Wake = 0.68f,
		"Follow the shards to a secret room. Hail masks your approach.", "The sky is breaking apart.")
	GLOAM_CURRENT(GlassComet, "Tail Light", GlassCometTailLight, Turning, MeteorWisp, StarOwl, FoePace = 0.83f,
		"Avoid the sweeping lights. Enemies struggle to keep up.", "A bright tail sweeps over the horizon.")

	GLOAM_CURRENT(WorldAnchor, "Great Haul", WorldAnchorGreatHaul, PumpsRunning, AnchorKeeper, PearlGuard, MoreSecrets = 1,
		"Ride the currents. Search the chain locker for a hidden room.", "The links are moving.")
	GLOAM_CURRENT(WorldAnchor, "Sunless Deep", WorldAnchorSunlessDeep, LampsOut, BoneLancer, AnchorKeeper, Wake = 0.58f,
		"Relight a lamp to ward off hunters. The dark hides your approach.", "The last light above you goes out.")
	GLOAM_CURRENT(WorldAnchor, "Anchor Watch", WorldAnchorAnchorWatch, GoodOrder, AnchorKeeper, ChoirMask, Hazards = 1.32f,
		"Guards patrol the lit causeways. The traps keep a fast rhythm.", "Boots beat time with the chain.")

#undef GLOAM_CURRENT
}

#undef LOCTEXT_NAMESPACE
