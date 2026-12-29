#include "Rules/GloamFindSounds.h"

#include "GloamFx.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"

namespace GloamFindSoundsLocal
{
	GloamFindSounds::FThrow Air;
	TWeakObjectPtr<const UWorld> AirOf;
	double QuietUntil = -100.0;                                 // seconds of the machine
	double RingsUntil = -100.0;

	constexpr double ChimeSeconds[] = { 1.8, 2.4, 3.2 };        // how long the music waits for a Storied, a Matched and an Abyssal find
}

EGloamCue GloamFindSounds::LandCue(EGloamRarity Rarity)
{
	switch (Rarity)
	{
	case EGloamRarity::Etched:  return EGloamCue::LandEtched;
	case EGloamRarity::Gilded:  return EGloamCue::LandGilded;
	case EGloamRarity::Moonlit: return EGloamCue::LandMoonlit;
	case EGloamRarity::Storied: return EGloamCue::LandStoried;
	case EGloamRarity::Matched: return EGloamCue::LandMatched;
	case EGloamRarity::Abyssal: return EGloamCue::LandAbyssal;
	default:                    return EGloamCue::ItemLands;
	}
}

EGloamCue GloamFindSounds::TakeCue(EGloamRarity Rarity)
{
	const int32 Rank = GloamRarityRank(Rarity);
	if (Rank >= GloamRarityRank(EGloamRarity::Storied)) { return EGloamCue::TakeGrand; }
	if (Rank >= GloamRarityRank(EGloamRarity::Moonlit)) { return EGloamCue::PickupStoried; }
	return Rank >= GloamRarityRank(EGloamRarity::Etched) ? EGloamCue::TakeFine : EGloamCue::Pickup;
}

// Whole steps of the scale, so a better one is also a higher one.
float GloamFindSounds::TakePitch(EGloamRarity Rarity)
{
	switch (Rarity)
	{
	case EGloamRarity::Gilded:  return 1.1225f;
	case EGloamRarity::Matched: return 1.1225f;
	case EGloamRarity::Abyssal: return 1.3348f;
	default:                    return 1.f;
	}
}

EGloamCue GloamFindSounds::BlowCue(EGloamFoeKind Who)
{
	switch (Who)
	{
	case EGloamFoeKind::KilnCaptain: return EGloamCue::Hit;
	case EGloamFoeKind::OrchardWidow: return EGloamCue::HitWood;
	case EGloamFoeKind::FerrymanOfRime: return EGloamCue::HitWood;
	case EGloamFoeKind::MoonBroker: return EGloamCue::Hit;
	case EGloamFoeKind::OssuarySaint: return EGloamCue::HitShell;
	case EGloamFoeKind::WireMother: return EGloamCue::Hit;
	case EGloamFoeKind::PageTurner: return EGloamCue::HitPaper;
	case EGloamFoeKind::CombRegent: return EGloamCue::HitShell;
	case EGloamFoeKind::ChainStar: return EGloamCue::HitGlass;
	case EGloamFoeKind::MireBeacon: return EGloamCue::HitSoft;
	case EGloamFoeKind::RibKing: return EGloamCue::HitShell;
	case EGloamFoeKind::WellSinger: return EGloamCue::HitGlass;
	case EGloamFoeKind::ShardHeron: return EGloamCue::HitGlass;
	case EGloamFoeKind::TarAdmiral: return EGloamCue::HitWood;
	case EGloamFoeKind::EclipseTwin: return EGloamCue::Hit;
	case EGloamFoeKind::LastAurora: return EGloamCue::HitSoft;
	case EGloamFoeKind::AshGunner: return EGloamCue::Hit;
	case EGloamFoeKind::ThornDrone: return EGloamCue::HitSoft;
	case EGloamFoeKind::RimeOarsman: return EGloamCue::HitWood;
	case EGloamFoeKind::GiltDecoy: return EGloamCue::Hit;
	case EGloamFoeKind::WireMite: return EGloamCue::HitShell;
	case EGloamFoeKind::PaperKite: return EGloamCue::HitPaper;
	case EGloamFoeKind::BoneLancer: return EGloamCue::HitShell;
	case EGloamFoeKind::TarLeech: return EGloamCue::HitSoft;
	case EGloamFoeKind::SableMaw: return EGloamCue::HitSoft;
	case EGloamFoeKind::FacetWarden: return EGloamCue::HitGlass;
	case EGloamFoeKind::GaleRook: return EGloamCue::HitSoft;
	case EGloamFoeKind::RootGovernor: return EGloamCue::HitWood;
	case EGloamFoeKind::CenserBear: return EGloamCue::HitSoft;
	case EGloamFoeKind::TideEmpress: return EGloamCue::HitShell;
	case EGloamFoeKind::BellDiver: return EGloamCue::HitShell;
	case EGloamFoeKind::TangleHart: return EGloamCue::HitWood;
	case EGloamFoeKind::PistonDrake: return EGloamCue::Hit;
	case EGloamFoeKind::GlassScorpion: return EGloamCue::HitGlass;
	case EGloamFoeKind::MoonHarvester: return EGloamCue::HitShell;
	case EGloamFoeKind::BlackQuill: return EGloamCue::HitPaper;
	case EGloamFoeKind::WhiteCrucible: return EGloamCue::Hit;
	case EGloamFoeKind::SaltMatron: return EGloamCue::HitShell;
	case EGloamFoeKind::OrchidHydra: return EGloamCue::HitSoft;
	case EGloamFoeKind::SapphireJudge: return EGloamCue::HitGlass;
	case EGloamFoeKind::BronzeAbbot: return EGloamCue::Hit;
	case EGloamFoeKind::FlourTitan: return EGloamCue::HitWood;
	case EGloamFoeKind::NightPorter: return EGloamCue::HitWood;
	case EGloamFoeKind::SpoolHound: return EGloamCue::Hit;
	case EGloamFoeKind::RoyalDrone: return EGloamCue::HitShell;
	case EGloamFoeKind::FenOracle: return EGloamCue::HitSoft;
	case EGloamFoeKind::IvoryCarver: return EGloamCue::HitShell;
	case EGloamFoeKind::KeeperOfDawn: return EGloamCue::HitGlass;
	case EGloamFoeKind::SiltSkater: return EGloamCue::HitSoft;
	case EGloamFoeKind::OpalCrab: return EGloamCue::HitGlass;
	case EGloamFoeKind::RiggingWasp: return EGloamCue::HitShell;
	case EGloamFoeKind::VineSaw: return EGloamCue::HitWood;
	case EGloamFoeKind::RimeAcolyte: return EGloamCue::HitPaper;
	case EGloamFoeKind::PearlGuard: return EGloamCue::HitShell;
	case EGloamFoeKind::DepthCharge: return EGloamCue::Hit;
	case EGloamFoeKind::Mossback: return EGloamCue::HitWood;
	case EGloamFoeKind::CoalWorm: return EGloamCue::HitSoft;
	case EGloamFoeKind::StarMoth: return EGloamCue::HitSoft;
	case EGloamFoeKind::InkSnail: return EGloamCue::HitShell;
	case EGloamFoeKind::ChoirMask: return EGloamCue::Hit;
	case EGloamFoeKind::BaleenMonarch: return EGloamCue::HitSoft;
	case EGloamFoeKind::VerdigrisLord: return EGloamCue::HitShell;
	case EGloamFoeKind::SkiffOfMirrors: return EGloamCue::HitSoft;
	case EGloamFoeKind::PottersBull: return EGloamCue::HitSoft;
	case EGloamFoeKind::ScarletSleeper: return EGloamCue::HitSoft;
	case EGloamFoeKind::NorthDuelist: return EGloamCue::Hit;
	case EGloamFoeKind::DustCantor: return EGloamCue::HitSoft;
	case EGloamFoeKind::MotherTallow: return EGloamCue::HitPaper;
	case EGloamFoeKind::HookMarshal: return EGloamCue::Hit;
	case EGloamFoeKind::DynamoRay: return EGloamCue::HitSoft;
	case EGloamFoeKind::ReedBaron: return EGloamCue::HitSoft;
	case EGloamFoeKind::NoonJackal: return EGloamCue::HitSoft;
	case EGloamFoeKind::FoamSculptor: return EGloamCue::HitShell;
	case EGloamFoeKind::BasaltAlbatross: return EGloamCue::HitSoft;
	case EGloamFoeKind::SulfurWyrm: return EGloamCue::HitSoft;
	case EGloamFoeKind::ScrewPine: return EGloamCue::HitWood;
	case EGloamFoeKind::RubyBehemoth: return EGloamCue::HitShell;
	case EGloamFoeKind::FoldedAdmiral: return EGloamCue::HitPaper;
	case EGloamFoeKind::JarBearer: return EGloamCue::HitShell;
	case EGloamFoeKind::ReefSmith: return EGloamCue::Hit;
	case EGloamFoeKind::IronHarpoon: return EGloamCue::HitWood;
	case EGloamFoeKind::LaceWeaver: return EGloamCue::HitPaper;
	case EGloamFoeKind::SpineColossus: return EGloamCue::HitShell;
	case EGloamFoeKind::FossilQueen: return EGloamCue::Hit;
	case EGloamFoeKind::FossilRam: return EGloamCue::HitSoft;
	case EGloamFoeKind::UmbraOracle: return EGloamCue::HitShell;
	case EGloamFoeKind::CinderIsle: return EGloamCue::HitShell;
	case EGloamFoeKind::IndigoSpinner: return EGloamCue::HitShell;
	case EGloamFoeKind::BladeHeron: return EGloamCue::Hit;
	case EGloamFoeKind::FloeBreaker: return EGloamCue::Hit;
	case EGloamFoeKind::SpiralSinger: return EGloamCue::HitShell;
	case EGloamFoeKind::SawtoothKing: return EGloamCue::HitSoft;
	case EGloamFoeKind::CageMother: return EGloamCue::Hit;
	case EGloamFoeKind::LightningStag: return EGloamCue::Hit;
	case EGloamFoeKind::EmeraldMeteor: return EGloamCue::HitShell;
	case EGloamFoeKind::WorldChain: return EGloamCue::HitSoft;
	case EGloamFoeKind::SootHound: return EGloamCue::HitSoft;
	case EGloamFoeKind::ThornBride: return EGloamCue::HitSoft;
	case EGloamFoeKind::OssifiedWhaler: return EGloamCue::HitSoft;
	case EGloamFoeKind::WardenOfGlass: return EGloamCue::HitGlass;
	case EGloamFoeKind::Sailmaker: return EGloamCue::HitSoft;
	case EGloamFoeKind::DrownedHeir: return EGloamCue::HitGlass;
	case EGloamFoeKind::BoneNavigator: return EGloamCue::HitSoft;
	case EGloamFoeKind::WestViper: return EGloamCue::HitSoft;
	case EGloamFoeKind::WhiteNarwhal: return EGloamCue::HitGlass;
	case EGloamFoeKind::StarCradle: return EGloamCue::HitShell;
	case EGloamFoeKind::PetalRonin: return EGloamCue::HitShell;
	case EGloamFoeKind::SunBelow: return EGloamCue::Hit;
	case EGloamFoeKind::BonePilot: return EGloamCue::HitSoft;
	case EGloamFoeKind::PennySlug: return EGloamCue::HitShell;
	case EGloamFoeKind::EchoSailor: return EGloamCue::HitShell;
	case EGloamFoeKind::GlazeTick: return EGloamCue::HitShell;
	case EGloamFoeKind::DrowseBat: return EGloamCue::HitSoft;
	case EGloamFoeKind::CompassSquire: return EGloamCue::Hit;
	case EGloamFoeKind::HushMoth: return EGloamCue::HitSoft;
	case EGloamFoeKind::WaxDrifter: return EGloamCue::HitPaper;
	case EGloamFoeKind::ChainHauler: return EGloamCue::Hit;
	case EGloamFoeKind::BatteryFry: return EGloamCue::HitGlass;
	case EGloamFoeKind::LilyHopper: return EGloamCue::HitSoft;
	case EGloamFoeKind::SunScarab: return EGloamCue::Hit;
	case EGloamFoeKind::SoapJelly: return EGloamCue::HitGlass;
	case EGloamFoeKind::CliffGull: return EGloamCue::HitSoft;
	case EGloamFoeKind::VentImp: return EGloamCue::HitSoft;
	case EGloamFoeKind::SpindleCrab: return EGloamCue::HitShell;
	case EGloamFoeKind::GarnetBorer: return EGloamCue::HitSoft;
	case EGloamFoeKind::PaperSwift: return EGloamCue::HitPaper;
	case EGloamFoeKind::ChainPot: return EGloamCue::HitShell;
	case EGloamFoeKind::CoralAnvil: return EGloamCue::HitShell;
	case EGloamFoeKind::NetRunner: return EGloamCue::HitWood;
	case EGloamFoeKind::SailKite: return EGloamCue::HitPaper;
	case EGloamFoeKind::BarbCreeper: return EGloamCue::HitShell;
	case EGloamFoeKind::ResinWasp: return EGloamCue::Hit;
	case EGloamFoeKind::ChalkCrawler: return EGloamCue::HitShell;
	case EGloamFoeKind::ShadowFry: return EGloamCue::HitSoft;
	case EGloamFoeKind::RaftLouse: return EGloamCue::HitShell;
	case EGloamFoeKind::DyeLeech: return EGloamCue::HitSoft;
	case EGloamFoeKind::SedgeMantis: return EGloamCue::HitSoft;
	case EGloamFoeKind::IceOtter: return EGloamCue::HitSoft;
	case EGloamFoeKind::TrumpetSnail: return EGloamCue::HitShell;
	case EGloamFoeKind::RazorFin: return EGloamCue::HitSoft;
	case EGloamFoeKind::OysterKnight: return EGloamCue::Hit;
	case EGloamFoeKind::RodKnight: return EGloamCue::HitGlass;
	case EGloamFoeKind::MeteorWisp: return EGloamCue::HitGlass;
	case EGloamFoeKind::AnchorKeeper: return EGloamCue::Hit;
	case EGloamFoeKind::AshProwler: return EGloamCue::HitSoft;
	case EGloamFoeKind::RotBud: return EGloamCue::HitSoft;
	case EGloamFoeKind::GraveDiver: return EGloamCue::HitShell;
	case EGloamFoeKind::PrismJailer: return EGloamCue::HitGlass;
	case EGloamFoeKind::CordWasp: return EGloamCue::HitShell;
	case EGloamFoeKind::FrostPage: return EGloamCue::HitGlass;
	case EGloamFoeKind::BluePilot: return EGloamCue::HitGlass;
	case EGloamFoeKind::RibbonAdder: return EGloamCue::HitGlass;
	case EGloamFoeKind::SpearFry: return EGloamCue::HitSoft;
	case EGloamFoeKind::OrbitWisp: return EGloamCue::Hit;
	case EGloamFoeKind::StoneDueller: return EGloamCue::HitShell;
	case EGloamFoeKind::AnchorSeraph: return EGloamCue::HitSoft;
	case EGloamFoeKind::BrassUsher: case EGloamFoeKind::OldMeridian: case EGloamFoeKind::Lampwright: case EGloamFoeKind::OrphanEngine:
	case EGloamFoeKind::MayorOfTin: case EGloamFoeKind::TinWarden:
		return EGloamCue::Hit;
	case EGloamFoeKind::LanternCrab: case EGloamFoeKind::MotherNacre: case EGloamFoeKind::RustBoar: case EGloamFoeKind::PearlDigger: case EGloamFoeKind::ChimeTender:
		return EGloamCue::HitShell;
	case EGloamFoeKind::GlassHeron: case EGloamFoeKind::GlassUrchin: case EGloamFoeKind::MirrorEelet:
		return EGloamCue::HitGlass;
	case EGloamFoeKind::ShieldBailiff: case EGloamFoeKind::Shutterback:
		return EGloamCue::HitWood;
	case EGloamFoeKind::Siltling: case EGloamFoeKind::Swellcap: case EGloamFoeKind::Underbloom: case EGloamFoeKind::BellJelly: case EGloamFoeKind::WickPriest:
	case EGloamFoeKind::WaxDancer: case EGloamFoeKind::ClingLamprey: case EGloamFoeKind::Dreamcalf:
		return EGloamCue::HitSoft;
	case EGloamFoeKind::CinderMoth: case EGloamFoeKind::StarOwl: case EGloamFoeKind::ChoirmasterEbb: case EGloamFoeKind::TheDream: case EGloamFoeKind::InkRay:
		return EGloamCue::HitPaper;
	default:
		return EGloamCue::HitFlesh;                              // animals and people
	}
}

void GloamFindSounds::FThrow::Add(double Now, int32 Rank)
{
	if (Now - Last > Together || Now < Last) { Best = -1; bRung = false; }
	Last = Now;
	if (Rank > Best) { Best = Rank; bRung = false; }
}

bool GloamFindSounds::FThrow::Rings(int32 Rank)
{
	if (Rank != Best || bRung) { return false; }
	bRung = true;
	return true;
}

void GloamFindSounds::Thrown(const UObject* WorldContext, EGloamRarity Rarity)
{
	using namespace GloamFindSoundsLocal;
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) { return; }
	if (AirOf.Get() != World) { Air = FThrow(); AirOf = World; }
	const bool bQuiet = FPlatformTime::Seconds() < QuietUntil;
	Air.Add(World->GetTimeSeconds(), bQuiet ? -1 : GloamRarityRank(Rarity));
}

void GloamFindSounds::Landed(const UObject* WorldContext, const FVector& At, EGloamRarity Rarity)
{
	using namespace GloamFindSoundsLocal;
	UGloamFx* Fx = UGloamFx::Get(WorldContext);
	if (!Fx) { return; }
	const int32 Rank = GloamRarityRank(Rarity);
	if (Rank < GloamRarityRank(EGloamRarity::Etched) || !Air.Rings(Rank)) { Fx->Cue(EGloamCue::ItemLands, At); return; }
	Fx->Cue(LandCue(Rarity), At);
	const int32 Great = Rank - GloamRarityRank(EGloamRarity::Storied);
	if (Great >= 0) { RingsUntil = FPlatformTime::Seconds() + ChimeSeconds[FMath::Min<int32>(Great, UE_ARRAY_COUNT(ChimeSeconds) - 1)]; }
}

void GloamFindSounds::Taken(const UObject* WorldContext, const FVector& At, EGloamRarity Rarity)
{
	if (UGloamFx* Fx = UGloamFx::Get(WorldContext)) { Fx->Cue(TakeCue(Rarity), At, TakePitch(Rarity)); }
}

void GloamFindSounds::PutDown() { GloamFindSoundsLocal::QuietUntil = FPlatformTime::Seconds() + 0.05; }

float GloamFindSounds::MusicShare() { return FPlatformTime::Seconds() < GloamFindSoundsLocal::RingsUntil ? 0.35f : 1.f; }
