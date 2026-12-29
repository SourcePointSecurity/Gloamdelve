// See GloamCabin.h.
#include "GloamCabin.h"

#include "GloamHome.h"
#include "GloamRules.h"
#include "Math/RandomStream.h"
#include "Rules/GloamParts.h"

#define LOCTEXT_NAMESPACE "GloamCabin"

namespace GloamCabinLocal
{
	constexpr int32 TopBank = 1000000000;
	// Trophies that have to hang before each thing after the first three comes: a new one with every trophy at first, then slower.
	constexpr int32 Steps[] = { 1, 2, 3, 4, 6, 8, 10 };

	struct FRoom { const TCHAR* Set; FText Name; };
	const TArray<FRoom>& RoomRows()
	{
		static const TArray<FRoom> Rows =
		{
			{ TEXT("Theatre"),       LOCTEXT("RoomTheatre", "a theater with a chandelier") },
			{ TEXT("Fountain"),      LOCTEXT("RoomFountain", "a fountain, good for one drink") },
			{ TEXT("GearHall"),      LOCTEXT("RoomGearHall", "a hall of gears and steam") },
			{ TEXT("OrganLoft"),     LOCTEXT("RoomOrganLoft", "an organ loft") },
			{ TEXT("OilStore"),      LOCTEXT("RoomOilStore", "a store of oil barrels") },
			{ TEXT("GlobeRoom"),     LOCTEXT("RoomGlobeRoom", "a globe that knows the way down") },
			{ TEXT("Lift"),          LOCTEXT("RoomLift", "a lift that comes back with company and a chest") },
			{ TEXT("TurnLight"),     LOCTEXT("RoomTurnLight", "a turning light that dazzles") },
			{ TEXT("ChandelierHall"), LOCTEXT("RoomChandelierHall", "a hall of chandeliers") },
			{ TEXT("VoltBath"),      LOCTEXT("RoomVoltBath", "a bath with volt in it") },
			{ TEXT("BarrelRun"),     LOCTEXT("RoomBarrelRun", "barrels that roll away from a blow") },
			{ TEXT("BookTowers"),    LOCTEXT("RoomBookTowers", "towers of books that fall") },
		};
		return Rows;
	}
}

const GloamCabin::FThing* GloamCabin::Find(FName Id)
{
	return Id.IsNone() ? nullptr : Things().FindByPredicate([Id](const FThing& Row) { return Row.Id == Id; });
}

bool GloamCabin::HasCabin(const FGloamHeroSave& Hero) { return Hero.BossesFelled > 0; }

TArray<FName> GloamCabin::OrderOf(int32 HeroSeed)
{
	TArray<FName> Names;
	for (const FThing& Row : Things()) { Names.Add(Row.Id); }
	FGloamHeroSave Born;
	Born.HeroSeed = HeroSeed;
	FRandomStream Rng(GloamHome::Dice(Born, TEXT("Cabin")));
	for (int32 Index = Names.Num() - 1; Index > 0; --Index) { Names.Swap(Index, Rng.RandRange(0, Index)); }
	return Names;
}

int32 GloamCabin::NextAt(const FGloamHeroSave& Hero)
{
	const int32 Have = Hero.Home.Things.Num() - FirstThings;
	if (Have < 0) { return 0; }
	return Hero.Home.Things.Num() < Things().Num() && Have < static_cast<int32>(UE_ARRAY_COUNT(GloamCabinLocal::Steps)) ? GloamCabinLocal::Steps[Have] : 0;
}

bool GloamCabin::Grow(FGloamHeroSave& Hero)
{
	if (!HasCabin(Hero)) { return false; }
	int32 Due = FirstThings;
	for (const int32 Step : GloamCabinLocal::Steps) { Due += Hero.Home.Trophies.Num() >= Step ? 1 : 0; }
	bool bCame = false;
	for (const FName& Id : OrderOf(Hero.HeroSeed))
	{
		if (Hero.Home.Things.Num() >= Due) { break; }
		if (Hero.Home.Things.Contains(Id)) { continue; }
		Hero.Home.Things.Add(Id);
		if (Hero.Home.Standing.Num() < Places) { Hero.Home.Standing.Add(Id); }       // as long as there is room, nobody has to carry anything
		bCame = true;
	}
	return bCame;
}

bool GloamCabin::Stand(FGloamHeroSave& Hero, FName Thing, int32 Place)
{
	TArray<FName>& Standing = Hero.Home.Standing;
	if (Place < 0 || Place >= Places || !Find(Thing) || !Hero.Home.Things.Contains(Thing) || Standing.Contains(Thing)) { return false; }
	if (Standing.IsValidIndex(Place))
	{
		// What has begun to come true stays until the descent is over, or one thing would give two choices.
		if (Hero.Home.Spent.Contains(Standing[Place])) { return false; }
		Pick(Hero, Standing[Place], NAME_None);
		Standing[Place] = Thing;
	}
	else { Standing.Add(Thing); }
	return true;
}

bool GloamCabin::PutAway(FGloamHeroSave& Hero, FName Thing)
{
	if (!Stands(Hero, Thing) || Hero.Home.Spent.Contains(Thing)) { return false; }
	Pick(Hero, Thing, NAME_None);
	return Hero.Home.Standing.Remove(Thing) > 0;
}

bool GloamCabin::Stands(const FGloamHeroSave& Hero, FName Thing) { return Find(Thing) && Hero.Home.Standing.Contains(Thing); }

// ---------------------------------------------------------------- Trophies

FName GloamCabin::TrophyOf(EGloamFoeKind Boss)
{
	switch (Boss)
	{
	case EGloamFoeKind::OldMeridian:    return TEXT("OldMeridian");
	case EGloamFoeKind::Underbloom:     return TEXT("Underbloom");
	case EGloamFoeKind::Lampwright:     return TEXT("Lampwright");
	case EGloamFoeKind::MotherNacre:    return TEXT("MotherNacre");
	case EGloamFoeKind::ChoirmasterEbb: return TEXT("ChoirmasterEbb");
	case EGloamFoeKind::OrphanEngine:   return TEXT("OrphanEngine");
	case EGloamFoeKind::MayorOfTin:     return TEXT("MayorOfTin");
	case EGloamFoeKind::TheDream:       return TEXT("TheDream");
	case EGloamFoeKind::KilnCaptain:      return TEXT("KilnCaptain");
	case EGloamFoeKind::OrchardWidow:     return TEXT("OrchardWidow");
	case EGloamFoeKind::FerrymanOfRime:   return TEXT("FerrymanOfRime");
	case EGloamFoeKind::MoonBroker:       return TEXT("MoonBroker");
	case EGloamFoeKind::OssuarySaint:     return TEXT("OssuarySaint");
	case EGloamFoeKind::WireMother:       return TEXT("WireMother");
	case EGloamFoeKind::PageTurner:       return TEXT("PageTurner");
	case EGloamFoeKind::CombRegent:       return TEXT("CombRegent");
	case EGloamFoeKind::ChainStar:        return TEXT("ChainStar");
	case EGloamFoeKind::MireBeacon:       return TEXT("MireBeacon");
	case EGloamFoeKind::RibKing:          return TEXT("RibKing");
	case EGloamFoeKind::WellSinger:       return TEXT("WellSinger");
	case EGloamFoeKind::ShardHeron:       return TEXT("ShardHeron");
	case EGloamFoeKind::TarAdmiral:       return TEXT("TarAdmiral");
	case EGloamFoeKind::EclipseTwin:      return TEXT("EclipseTwin");
	case EGloamFoeKind::LastAurora:       return TEXT("LastAurora");
	case EGloamFoeKind::SableMaw: return TEXT("SableMaw");
	case EGloamFoeKind::FacetWarden: return TEXT("FacetWarden");
	case EGloamFoeKind::GaleRook: return TEXT("GaleRook");
	case EGloamFoeKind::RootGovernor: return TEXT("RootGovernor");
	case EGloamFoeKind::CenserBear: return TEXT("CenserBear");
	case EGloamFoeKind::TideEmpress: return TEXT("TideEmpress");
	case EGloamFoeKind::BellDiver: return TEXT("BellDiver");
	case EGloamFoeKind::TangleHart: return TEXT("TangleHart");
	case EGloamFoeKind::PistonDrake: return TEXT("PistonDrake");
	case EGloamFoeKind::GlassScorpion: return TEXT("GlassScorpion");
	case EGloamFoeKind::MoonHarvester: return TEXT("MoonHarvester");
	case EGloamFoeKind::BlackQuill: return TEXT("BlackQuill");
	case EGloamFoeKind::WhiteCrucible: return TEXT("WhiteCrucible");
	case EGloamFoeKind::SaltMatron: return TEXT("SaltMatron");
	case EGloamFoeKind::OrchidHydra: return TEXT("OrchidHydra");
	case EGloamFoeKind::SapphireJudge: return TEXT("SapphireJudge");
	case EGloamFoeKind::BronzeAbbot: return TEXT("BronzeAbbot");
	case EGloamFoeKind::FlourTitan: return TEXT("FlourTitan");
	case EGloamFoeKind::NightPorter: return TEXT("NightPorter");
	case EGloamFoeKind::SpoolHound: return TEXT("SpoolHound");
	case EGloamFoeKind::RoyalDrone: return TEXT("RoyalDrone");
	case EGloamFoeKind::FenOracle: return TEXT("FenOracle");
	case EGloamFoeKind::IvoryCarver: return TEXT("IvoryCarver");
	case EGloamFoeKind::KeeperOfDawn: return TEXT("KeeperOfDawn");
	case EGloamFoeKind::BaleenMonarch: return TEXT("BaleenMonarch");
	case EGloamFoeKind::VerdigrisLord: return TEXT("VerdigrisLord");
	case EGloamFoeKind::SkiffOfMirrors: return TEXT("SkiffOfMirrors");
	case EGloamFoeKind::PottersBull: return TEXT("PottersBull");
	case EGloamFoeKind::ScarletSleeper: return TEXT("ScarletSleeper");
	case EGloamFoeKind::NorthDuelist: return TEXT("NorthDuelist");
	case EGloamFoeKind::DustCantor: return TEXT("DustCantor");
	case EGloamFoeKind::MotherTallow: return TEXT("MotherTallow");
	case EGloamFoeKind::HookMarshal: return TEXT("HookMarshal");
	case EGloamFoeKind::DynamoRay: return TEXT("DynamoRay");
	case EGloamFoeKind::ReedBaron: return TEXT("ReedBaron");
	case EGloamFoeKind::NoonJackal: return TEXT("NoonJackal");
	case EGloamFoeKind::FoamSculptor: return TEXT("FoamSculptor");
	case EGloamFoeKind::BasaltAlbatross: return TEXT("BasaltAlbatross");
	case EGloamFoeKind::SulfurWyrm: return TEXT("SulfurWyrm");
	case EGloamFoeKind::ScrewPine: return TEXT("ScrewPine");
	case EGloamFoeKind::RubyBehemoth: return TEXT("RubyBehemoth");
	case EGloamFoeKind::FoldedAdmiral: return TEXT("FoldedAdmiral");
	case EGloamFoeKind::JarBearer: return TEXT("JarBearer");
	case EGloamFoeKind::ReefSmith: return TEXT("ReefSmith");
	case EGloamFoeKind::IronHarpoon: return TEXT("IronHarpoon");
	case EGloamFoeKind::LaceWeaver: return TEXT("LaceWeaver");
	case EGloamFoeKind::SpineColossus: return TEXT("SpineColossus");
	case EGloamFoeKind::FossilQueen: return TEXT("FossilQueen");
	case EGloamFoeKind::FossilRam: return TEXT("FossilRam");
	case EGloamFoeKind::UmbraOracle: return TEXT("UmbraOracle");
	case EGloamFoeKind::CinderIsle: return TEXT("CinderIsle");
	case EGloamFoeKind::IndigoSpinner: return TEXT("IndigoSpinner");
	case EGloamFoeKind::BladeHeron: return TEXT("BladeHeron");
	case EGloamFoeKind::FloeBreaker: return TEXT("FloeBreaker");
	case EGloamFoeKind::SpiralSinger: return TEXT("SpiralSinger");
	case EGloamFoeKind::SawtoothKing: return TEXT("SawtoothKing");
	case EGloamFoeKind::CageMother: return TEXT("CageMother");
	case EGloamFoeKind::LightningStag: return TEXT("LightningStag");
	case EGloamFoeKind::EmeraldMeteor: return TEXT("EmeraldMeteor");
	case EGloamFoeKind::WorldChain: return TEXT("WorldChain");
	case EGloamFoeKind::SootHound: return TEXT("SootHound");
	case EGloamFoeKind::ThornBride: return TEXT("ThornBride");
	case EGloamFoeKind::OssifiedWhaler: return TEXT("OssifiedWhaler");
	case EGloamFoeKind::WardenOfGlass: return TEXT("WardenOfGlass");
	case EGloamFoeKind::Sailmaker: return TEXT("Sailmaker");
	case EGloamFoeKind::DrownedHeir: return TEXT("DrownedHeir");
	case EGloamFoeKind::BoneNavigator: return TEXT("BoneNavigator");
	case EGloamFoeKind::WestViper: return TEXT("WestViper");
	case EGloamFoeKind::WhiteNarwhal: return TEXT("WhiteNarwhal");
	case EGloamFoeKind::StarCradle: return TEXT("StarCradle");
	case EGloamFoeKind::PetalRonin: return TEXT("PetalRonin");
	case EGloamFoeKind::SunBelow: return TEXT("SunBelow");
	default:                            return NAME_None;
	}
}

FText GloamCabin::TrophyName(FName Trophy)
{
	if (Trophy == FName(TEXT("OldMeridian")))    { return LOCTEXT("TrophyMeridian", "The hour hand of Old Meridian"); }
	if (Trophy == FName(TEXT("Underbloom")))     { return LOCTEXT("TrophyBloom", "A pressed petal, as long as an arm"); }
	if (Trophy == FName(TEXT("Lampwright")))     { return LOCTEXT("TrophyLampwright", "The Lampwright's snuffer"); }
	if (Trophy == FName(TEXT("MotherNacre")))    { return LOCTEXT("TrophyNacre", "One half of a shell"); }
	if (Trophy == FName(TEXT("ChoirmasterEbb"))) { return LOCTEXT("TrophyEbb", "The last page of the hymn"); }
	if (Trophy == FName(TEXT("OrphanEngine")))   { return LOCTEXT("TrophyOrphan", "A furnace door that still ticks"); }
	if (Trophy == FName(TEXT("MayorOfTin")))     { return LOCTEXT("TrophyMayor", "A tin hat with a dent in it"); }
	if (Trophy == FName(TEXT("TheDream")))       { return LOCTEXT("TrophyDream", "A window that shows another room"); }
	if (Trophy == FName(TEXT("KilnCaptain"))) { return LOCTEXT("TrophyKilnCaptain", "A helmet with the smell of hot pennies"); }
	if (Trophy == FName(TEXT("OrchardWidow"))) { return LOCTEXT("TrophyOrchardWidow", "A mask carved from one black seed"); }
	if (Trophy == FName(TEXT("FerrymanOfRime"))) { return LOCTEXT("TrophyFerrymanOfRime", "An oar with frost on both sides"); }
	if (Trophy == FName(TEXT("MoonBroker"))) { return LOCTEXT("TrophyMoonBroker", "One scale that weighs the moon"); }
	if (Trophy == FName(TEXT("OssuarySaint"))) { return LOCTEXT("TrophyOssuarySaint", "A skull crowned in coral"); }
	if (Trophy == FName(TEXT("WireMother"))) { return LOCTEXT("TrophyWireMother", "A spindle with a live thread"); }
	if (Trophy == FName(TEXT("PageTurner"))) { return LOCTEXT("TrophyPageTurner", "An owl with the last word"); }
	if (Trophy == FName(TEXT("CombRegent"))) { return LOCTEXT("TrophyCombRegent", "The gilded face behind the veil"); }
	if (Trophy == FName(TEXT("ChainStar"))) { return LOCTEXT("TrophyChainStar", "A star that blinks when you look away"); }
	if (Trophy == FName(TEXT("MireBeacon"))) { return LOCTEXT("TrophyMireBeacon", "A little lamp hungry for moths"); }
	if (Trophy == FName(TEXT("RibKing"))) { return LOCTEXT("TrophyRibKing", "A skull older than the desert"); }
	if (Trophy == FName(TEXT("WellSinger"))) { return LOCTEXT("TrophyWellSinger", "A crown that hums with the well"); }
	if (Trophy == FName(TEXT("ShardHeron"))) { return LOCTEXT("TrophyShardHeron", "A beak that cuts glass"); }
	if (Trophy == FName(TEXT("TarAdmiral"))) { return LOCTEXT("TrophyTarAdmiral", "A tarred hat that never dries"); }
	if (Trophy == FName(TEXT("EclipseTwin"))) { return LOCTEXT("TrophyEclipseTwin", "Eight moons on a hoop of glass"); }
	if (Trophy == FName(TEXT("LastAurora"))) { return LOCTEXT("TrophyLastAurora", "A fluke full of stars"); }
	if (Trophy == FName(TEXT("SableMaw"))) { return LOCTEXT("TrophySableMaw", "Jaw that still drips ink"); }
	if (Trophy == FName(TEXT("FacetWarden"))) { return LOCTEXT("TrophyFacetWarden", "A drill tipped with opal"); }
	if (Trophy == FName(TEXT("GaleRook"))) { return LOCTEXT("TrophyGaleRook", "Feathers that rattle before a storm"); }
	if (Trophy == FName(TEXT("RootGovernor"))) { return LOCTEXT("TrophyRootGovernor", "The green engine saw"); }
	if (Trophy == FName(TEXT("CenserBear"))) { return LOCTEXT("TrophyCenserBear", "A censer of cold smoke"); }
	if (Trophy == FName(TEXT("TideEmpress"))) { return LOCTEXT("TrophyTideEmpress", "The golden trident"); }
	if (Trophy == FName(TEXT("BellDiver"))) { return LOCTEXT("TrophyBellDiver", "The helmet of the drowned"); }
	if (Trophy == FName(TEXT("TangleHart"))) { return LOCTEXT("TrophyTangleHart", "An antler still in leaf"); }
	if (Trophy == FName(TEXT("PistonDrake"))) { return LOCTEXT("TrophyPistonDrake", "One warm iron tail"); }
	if (Trophy == FName(TEXT("GlassScorpion"))) { return LOCTEXT("TrophyGlassScorpion", "A stinger full of splinters"); }
	if (Trophy == FName(TEXT("MoonHarvester"))) { return LOCTEXT("TrophyMoonHarvester", "A sickle carved from moonlight"); }
	if (Trophy == FName(TEXT("BlackQuill"))) { return LOCTEXT("TrophyBlackQuill", "The pen that wrote the floods"); }
	if (Trophy == FName(TEXT("WhiteCrucible"))) { return LOCTEXT("TrophyWhiteCrucible", "A frost-caked exhaust"); }
	if (Trophy == FName(TEXT("SaltMatron"))) { return LOCTEXT("TrophySaltMatron", "A claw with a taste for salt"); }
	if (Trophy == FName(TEXT("OrchidHydra"))) { return LOCTEXT("TrophyOrchidHydra", "A hungry orchid"); }
	if (Trophy == FName(TEXT("SapphireJudge"))) { return LOCTEXT("TrophySapphireJudge", "The mallet of final appeal"); }
	if (Trophy == FName(TEXT("BronzeAbbot"))) { return LOCTEXT("TrophyBronzeAbbot", "A bell beaten into a hood"); }
	if (Trophy == FName(TEXT("FlourTitan"))) { return LOCTEXT("TrophyFlourTitan", "The last millstone"); }
	if (Trophy == FName(TEXT("NightPorter"))) { return LOCTEXT("TrophyNightPorter", "A key to every midnight"); }
	if (Trophy == FName(TEXT("SpoolHound"))) { return LOCTEXT("TrophySpoolHound", "A leash of live wire"); }
	if (Trophy == FName(TEXT("RoyalDrone"))) { return LOCTEXT("TrophyRoyalDrone", "A sting dipped in gold"); }
	if (Trophy == FName(TEXT("FenOracle"))) { return LOCTEXT("TrophyFenOracle", "The lantern of second sight"); }
	if (Trophy == FName(TEXT("IvoryCarver"))) { return LOCTEXT("TrophyIvoryCarver", "An ivory carving tool"); }
	if (Trophy == FName(TEXT("KeeperOfDawn"))) { return LOCTEXT("TrophyKeeperOfDawn", "The wheel of the first sunrise"); }
	if (Trophy == FName(TEXT("BaleenMonarch"))) { return LOCTEXT("TrophyBaleenMonarch", "Baleen Crown from the Baleen Monarch"); }
	if (Trophy == FName(TEXT("VerdigrisLord"))) { return LOCTEXT("TrophyVerdigrisLord", "Green Penny from the Verdigris Lord"); }
	if (Trophy == FName(TEXT("SkiffOfMirrors"))) { return LOCTEXT("TrophySkiffOfMirrors", "Silver Oar from the Skiff of Mirrors"); }
	if (Trophy == FName(TEXT("PottersBull"))) { return LOCTEXT("TrophyPottersBull", "Porcelain Horn from the Potter's Bull"); }
	if (Trophy == FName(TEXT("ScarletSleeper"))) { return LOCTEXT("TrophyScarletSleeper", "Poppy Pistil from the Scarlet Sleeper"); }
	if (Trophy == FName(TEXT("NorthDuelist"))) { return LOCTEXT("TrophyNorthDuelist", "North Foil from the North Duelist"); }
	if (Trophy == FName(TEXT("DustCantor"))) { return LOCTEXT("TrophyDustCantor", "Velvet Antenna from the Dust Cantor"); }
	if (Trophy == FName(TEXT("MotherTallow"))) { return LOCTEXT("TrophyMotherTallow", "Votive Halo from Mother Tallow"); }
	if (Trophy == FName(TEXT("HookMarshal"))) { return LOCTEXT("TrophyHookMarshal", "Crane Hook from the Hook Marshal"); }
	if (Trophy == FName(TEXT("DynamoRay"))) { return LOCTEXT("TrophyDynamoRay", "Dynamo Fin from the Dynamo Ray"); }
	if (Trophy == FName(TEXT("ReedBaron"))) { return LOCTEXT("TrophyReedBaron", "Lily Tongue from the Reed Baron"); }
	if (Trophy == FName(TEXT("NoonJackal"))) { return LOCTEXT("TrophyNoonJackal", "Noon Fang from the Noon Jackal"); }
	if (Trophy == FName(TEXT("FoamSculptor"))) { return LOCTEXT("TrophyFoamSculptor", "Marble Chisel from the Foam Sculptor"); }
	if (Trophy == FName(TEXT("BasaltAlbatross"))) { return LOCTEXT("TrophyBasaltAlbatross", "Basalt Plume from the Basalt Albatross"); }
	if (Trophy == FName(TEXT("SulfurWyrm"))) { return LOCTEXT("TrophySulfurWyrm", "Sulfur Gland from the Sulfur Wyrm"); }
	if (Trophy == FName(TEXT("ScrewPine"))) { return LOCTEXT("TrophyScrewPine", "Spiral Cone from the Screw Pine"); }
	if (Trophy == FName(TEXT("RubyBehemoth"))) { return LOCTEXT("TrophyRubyBehemoth", "Ruby Spine from the Ruby Behemoth"); }
	if (Trophy == FName(TEXT("FoldedAdmiral"))) { return LOCTEXT("TrophyFoldedAdmiral", "Folded Flag from the Folded Admiral"); }
	if (Trophy == FName(TEXT("JarBearer"))) { return LOCTEXT("TrophyJarBearer", "Brimming Jar from the Jar Bearer"); }
	if (Trophy == FName(TEXT("ReefSmith"))) { return LOCTEXT("TrophyReefSmith", "Glass Anvil from the Reef Smith"); }
	if (Trophy == FName(TEXT("IronHarpoon"))) { return LOCTEXT("TrophyIronHarpoon", "Whalers Barb from the Iron Harpoon"); }
	if (Trophy == FName(TEXT("LaceWeaver"))) { return LOCTEXT("TrophyLaceWeaver", "Sail Spindle from the Lace Weaver"); }
	if (Trophy == FName(TEXT("SpineColossus"))) { return LOCTEXT("TrophySpineColossus", "Urchin Sceptre from the Spine Colossus"); }
	if (Trophy == FName(TEXT("FossilQueen"))) { return LOCTEXT("TrophyFossilQueen", "Amber Wing from the Fossil Queen"); }
	if (Trophy == FName(TEXT("FossilRam"))) { return LOCTEXT("TrophyFossilRam", "Chalk Horn from the Fossil Ram"); }
	if (Trophy == FName(TEXT("UmbraOracle"))) { return LOCTEXT("TrophyUmbraOracle", "Eclipse Lens from the Umbra Oracle"); }
	if (Trophy == FName(TEXT("CinderIsle"))) { return LOCTEXT("TrophyCinderIsle", "Pumice Core from the Cinder Isle"); }
	if (Trophy == FName(TEXT("IndigoSpinner"))) { return LOCTEXT("TrophyIndigoSpinner", "Indigo Bobbin from the Indigo Spinner"); }
	if (Trophy == FName(TEXT("BladeHeron"))) { return LOCTEXT("TrophyBladeHeron", "Reed Sabre from the Blade Heron"); }
	if (Trophy == FName(TEXT("FloeBreaker"))) { return LOCTEXT("TrophyFloeBreaker", "Frost Prow from the Floe Breaker"); }
	if (Trophy == FName(TEXT("SpiralSinger"))) { return LOCTEXT("TrophySpiralSinger", "Singing Conch from the Spiral Singer"); }
	if (Trophy == FName(TEXT("SawtoothKing"))) { return LOCTEXT("TrophySawtoothKing", "Sawtooth Crown from the Sawtooth King"); }
	if (Trophy == FName(TEXT("CageMother"))) { return LOCTEXT("TrophyCageMother", "Oyster Latch from the Cage Mother"); }
	if (Trophy == FName(TEXT("LightningStag"))) { return LOCTEXT("TrophyLightningStag", "Antler Rod from the Lightning Stag"); }
	if (Trophy == FName(TEXT("EmeraldMeteor"))) { return LOCTEXT("TrophyEmeraldMeteor", "Comet Shard from the Emerald Meteor"); }
	if (Trophy == FName(TEXT("WorldChain"))) { return LOCTEXT("TrophyWorldChain", "World Link from the World Chain"); }
	if (Trophy == FName(TEXT("SootHound"))) { return LOCTEXT("TrophySootHound", "Soot Collar from the Soot Hound"); }
	if (Trophy == FName(TEXT("ThornBride"))) { return LOCTEXT("TrophyThornBride", "Thorn Veil from the Thorn Bride"); }
	if (Trophy == FName(TEXT("OssifiedWhaler"))) { return LOCTEXT("TrophyOssifiedWhaler", "Bone Whistle from the Ossified Whaler"); }
	if (Trophy == FName(TEXT("WardenOfGlass"))) { return LOCTEXT("TrophyWardenOfGlass", "Prison Lens from the Warden of Glass"); }
	if (Trophy == FName(TEXT("Sailmaker"))) { return LOCTEXT("TrophySailmaker", "Sail Needle from the Sailmaker"); }
	if (Trophy == FName(TEXT("DrownedHeir"))) { return LOCTEXT("TrophyDrownedHeir", "Sunken Diadem from the Drowned Heir"); }
	if (Trophy == FName(TEXT("BoneNavigator"))) { return LOCTEXT("TrophyBoneNavigator", "Baleen Sextant from the Bone Navigator"); }
	if (Trophy == FName(TEXT("WestViper"))) { return LOCTEXT("TrophyWestViper", "West Needle from the West Viper"); }
	if (Trophy == FName(TEXT("WhiteNarwhal"))) { return LOCTEXT("TrophyWhiteNarwhal", "Spiral Tusk from the White Narwhal"); }
	if (Trophy == FName(TEXT("StarCradle"))) { return LOCTEXT("TrophyStarCradle", "Astral Egg from the Star Cradle"); }
	if (Trophy == FName(TEXT("PetalRonin"))) { return LOCTEXT("TrophyPetalRonin", "Stone Katana from the Petal Ronin"); }
	if (Trophy == FName(TEXT("SunBelow"))) { return LOCTEXT("TrophySunBelow", "Lost Sun from the Sun Below"); }
	return Trophy.IsNone() ? FText::GetEmpty() : LOCTEXT("TrophyOther", "Something large, under a cloth");       // of a boss that a later build knows
}

bool GloamCabin::MayTake(const FGloamHeroSave& Hero, FName Trophy) { return !Trophy.IsNone() && !Hero.Home.Trophies.Contains(Trophy); }

bool GloamCabin::Hang(FGloamHeroSave& Hero, FName Trophy)
{
	if (!MayTake(Hero, Trophy)) { return false; }
	Hero.Home.Trophies.Add(Trophy);
	Grow(Hero);
	return true;
}

// ---------------------------------------------------------------- Choices

bool GloamCabin::MayPick(const FGloamHeroSave& Hero, FName Thing) { return Stands(Hero, Thing) && !Hero.Home.Spent.Contains(Thing); }

bool GloamCabin::Pick(FGloamHeroSave& Hero, FName Thing, FName Answer)
{
	if (!MayPick(Hero, Thing)) { return false; }
	// What was heard cannot be unheard: one floor, or trying all three would tell of all three.
	if (Thing == FName(TEXT("Radio")) && !Picked(Hero, Thing).IsNone()) { return false; }
	const bool bBox = Thing == FName(TEXT("Strongbox"));
	if (Answer.IsNone())
	{
		if (bBox && Hero.Home.Banked > 0)
		{
			Hero.Filings = static_cast<int32>(FMath::Min(static_cast<int64>(Hero.Filings) + Hero.Home.Banked, static_cast<int64>(2000000000)));
			Hero.Home.Banked = 0;
		}
		return Hero.Home.Picks.Remove(Thing) > 0;
	}
	if (!Find(Thing)->Answers.ContainsByPredicate([Answer](const FAnswer& One) { return One.Id == Answer; })) { return false; }
	if (bBox)
	{
		Pick(Hero, Thing, NAME_None);                   // first everything back, so that half is always half of all
		const int32 Put = FMath::Min(Hero.Filings / (Answer == FName(TEXT("Half")) ? 2 : 10), GloamCabinLocal::TopBank);
		if (Put <= 0) { return false; }
		Hero.Filings -= Put;
		Hero.Home.Banked = Put;
	}
	Hero.Home.Picks.Add(Thing, Answer);
	Hero.Home.PicksFor = Hero.Home.Descent;
	if (Thing == FName(TEXT("TackleBox"))) { Hero.Home.Doubled = DoubledFinds; }
	return true;
}

FName GloamCabin::Picked(const FGloamHeroSave& Hero, FName Thing)
{
	const FName* Found = Hero.Home.PicksFor == Hero.Home.Descent && MayPick(Hero, Thing) ? Hero.Home.Picks.Find(Thing) : nullptr;
	return Found ? *Found : FName(NAME_None);
}

int32 GloamCabin::Unpicked(const FGloamHeroSave& Hero)
{
	int32 Count = 0;
	for (const FName& Thing : Hero.Home.Standing) { Count += MayPick(Hero, Thing) && Picked(Hero, Thing).IsNone() ? 1 : 0; }
	return Count;
}

bool GloamCabin::Spend(FGloamHeroSave& Hero, FName Thing)
{
	if (Picked(Hero, Thing).IsNone()) { return false; }
	Hero.Home.Spent.Add(Thing);
	return true;
}

int32 GloamCabin::FloorOf(FName Answer)
{
	const TCHAR* Names[] = { TEXT("One"), TEXT("Two"), TEXT("Three"), TEXT("Four") };
	for (int32 Index = 0; Index < 4; ++Index) { if (Answer == FName(Names[Index])) { return Index + 1; } }
	return 0;
}

const TArray<FName>& GloamCabin::Rooms()
{
	static const TArray<FName> Names = []
	{
		TArray<FName> Out;
		for (const GloamCabinLocal::FRoom& Row : GloamCabinLocal::RoomRows()) { Out.Add(FName(Row.Set)); }
		return Out;
	}();
	return Names;
}

FText GloamCabin::RoomName(FName Room)
{
	for (const GloamCabinLocal::FRoom& Row : GloamCabinLocal::RoomRows()) { if (Room == FName(Row.Set)) { return Row.Name; } }
	return FText::GetEmpty();
}

FName GloamCabin::RoomFor(const FGloamHeroSave& Hero, FName Answer)
{
	const int32 Which = Answer == FName(TEXT("A")) ? 0 : Answer == FName(TEXT("B")) ? 1 : Answer == FName(TEXT("C")) ? 2 : INDEX_NONE;
	if (Which == INDEX_NONE) { return NAME_None; }
	TArray<FName> Hat = Rooms();
	FRandomStream Rng(GloamHome::Dice(Hero, TEXT("MapTable"), Hero.Home.Descent));
	for (int32 Index = Hat.Num() - 1; Index > 0; --Index) { Hat.Swap(Index, Rng.RandRange(0, Index)); }
	return Hat[Which];
}

FText GloamCabin::AnswerText(const FGloamHeroSave& Hero, const FThing& Thing, const FAnswer& Answer)
{
	if (Thing.Id == FName(TEXT("MapTable"))) { return RoomName(RoomFor(Hero, Answer.Id)); }
	if (Thing.Id == FName(TEXT("Strongbox")))
	{
		const int32 All = static_cast<int32>(FMath::Min(static_cast<int64>(Hero.Filings) + Hero.Home.Banked, static_cast<int64>(1000000000)));
		const int32 Put = All / (Answer.Id == FName(TEXT("Half")) ? 2 : 10);
		return FText::Format(LOCTEXT("Bank", "{0}: {1} now, {2} after the boss"), Answer.Words, Put, Put + Put / 6);
	}
	return Answer.Words;
}

EGloamPart GloamCabin::Doubles(const FGloamHeroSave& Hero, EGloamPart Found)
{
	const FName Answer = Picked(Hero, TEXT("TackleBox"));
	if (Answer.IsNone() || Hero.Home.Doubled <= 0) { return EGloamPart::None; }
	const GloamParts::EGroup Wanted = Answer == FName(TEXT("Foe")) ? GloamParts::EGroup::Foe : GloamParts::EGroup::Region;
	return GloamParts::GroupOf(Found) == Wanted ? Found : EGloamPart::None;
}

void GloamCabin::NoteDouble(FGloamHeroSave& Hero)
{
	if (--Hero.Home.Doubled > 0) { return; }
	Hero.Home.Doubled = 0;
	Spend(Hero, TEXT("TackleBox"));
}

FGloamAffix GloamCabin::BiteLine(const FGloamHeroSave& Hero)
{
	FGloamAffix Out;
	const FName Answer = Picked(Hero, TEXT("Whetstone"));
	if (Answer.IsNone()) { return Out; }
	Out.Stat = Answer == FName(TEXT("Ember")) ? EGloamStat::EmberPower : Answer == FName(TEXT("Brine")) ? EGloamStat::BrinePower
		: Answer == FName(TEXT("Volt")) ? EGloamStat::VoltPower : EGloamStat::ForcePower;
	Out.Value = Bite;
	return Out;
}

void GloamCabin::EndDescent(FGloamHeroSave& Hero)
{
	FGloamHome& Home = Hero.Home;
	if (Home.Banked > 0)
	{
		Hero.Filings = static_cast<int32>(FMath::Min(static_cast<int64>(Hero.Filings) + Home.Banked + Home.Banked / 6, static_cast<int64>(2000000000)));
		Home.Banked = 0;
	}
	Home.Picks.Empty();
	Home.Spent.Empty();
	Home.Doubled = 0;
	Home.PicksFor = Home.Descent;
	Grow(Hero);
}

#undef LOCTEXT_NAMESPACE
