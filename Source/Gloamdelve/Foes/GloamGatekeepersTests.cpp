// Each boss is individually runnable under Gloamdelve.Gatekeepers.Fights in the editor.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Foes/GloamFoeTools.h"
#include "Foes/GloamGateActors.h"
#include "Foes/GloamGatekeepers.h"
#include "Foes/GloamOuterFoes.h"
#include "GloamRules.h"
#include "Kismet/GameplayStatics.h"
#include "Rules/GloamCabin.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"
#include "World/GloamOmens.h"

namespace GloamGateTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	struct FSignature
	{
		EGloamFoeKind Kind;
		int32 Move;
		int32 Counts[3];
	};

	const FSignature Fights[] =
	{
		{ EGloamFoeKind::KilnCaptain, GloamBossMove::AnchorFall, { 6, 8, 10 } },
		{ EGloamFoeKind::OrchardWidow, GloamBossMove::SilkCradle, { 7, 7, 8 } },
		{ EGloamFoeKind::FerrymanOfRime, GloamBossMove::FerryWake, { 3, 5, 7 } },
		{ EGloamFoeKind::MoonBroker, GloamBossMove::Counterweight, { 5, 7, 9 } },
		{ EGloamFoeKind::OssuarySaint, GloamBossMove::BoneChoir, { 5, 6, 6 } },
		{ EGloamFoeKind::WireMother, GloamBossMove::Shuttle, { 6, 8, 10 } },
		{ EGloamFoeKind::PageTurner, GloamBossMove::Blotter, { 3, 4, 4 } },
		{ EGloamFoeKind::CombRegent, GloamBossMove::BroodCells, { 7, 7, 7 } },
		{ EGloamFoeKind::ChainStar, GloamBossMove::LockChain, { 4, 5, 6 } },
		{ EGloamFoeKind::MireBeacon, GloamBossMove::FenLures, { 6, 7, 7 } },
		{ EGloamFoeKind::RibKing, GloamBossMove::Stampede, { 3, 4, 5 } },
		{ EGloamFoeKind::WellSinger, GloamBossMove::Undertone, { 21, 30, 40 } },
		{ EGloamFoeKind::ShardHeron, GloamBossMove::SpearDive, { 4, 6, 8 } },
		{ EGloamFoeKind::TarAdmiral, GloamBossMove::BlackFleet, { 7, 9, 11 } },
		{ EGloamFoeKind::EclipseTwin, GloamBossMove::BlackNoon, { 4, 6, 8 } },
		{ EGloamFoeKind::LastAurora, GloamBossMove::ColourTide, { 12, 14, 16 } },
		{ EGloamFoeKind::SableMaw, GloamBossMove::InkSpill, { 5, 7, 9 } },
		{ EGloamFoeKind::FacetWarden, GloamBossMove::DiamondCut, { 5, 6, 7 } },
		{ EGloamFoeKind::GaleRook, GloamBossMove::RopeStorm, { 5, 7, 9 } },
		{ EGloamFoeKind::RootGovernor, GloamBossMove::LogSaw, { 7, 9, 11 } },
		{ EGloamFoeKind::CenserBear, GloamBossMove::IncenseTrail, { 6, 8, 10 } },
		{ EGloamFoeKind::TideEmpress, GloamBossMove::ImperialTide, { 6, 8, 10 } },
		{ EGloamFoeKind::BellDiver, GloamBossMove::Descent, { 7, 9, 11 } },
		{ EGloamFoeKind::TangleHart, GloamBossMove::AntlerLock, { 7, 9, 11 } },
		{ EGloamFoeKind::PistonDrake, GloamBossMove::KilnBlast, { 5, 7, 9 } },
		{ EGloamFoeKind::GlassScorpion, GloamBossMove::TwinClaws, { 5, 7, 9 } },
		{ EGloamFoeKind::MoonHarvester, GloamBossMove::HalfMoon, { 7, 9, 11 } },
		{ EGloamFoeKind::BlackQuill, GloamBossMove::CrossHatch, { 6, 8, 10 } },
		{ EGloamFoeKind::WhiteCrucible, GloamBossMove::PressureLeak, { 6, 8, 10 } },
		{ EGloamFoeKind::SaltMatron, GloamBossMove::SaltFingers, { 7, 9, 11 } },
		{ EGloamFoeKind::OrchidHydra, GloamBossMove::TripleBloom, { 6, 7, 8 } },
		{ EGloamFoeKind::SapphireJudge, GloamBossMove::FinalAppeal, { 5, 6, 7 } },
		{ EGloamFoeKind::BronzeAbbot, GloamBossMove::Procession, { 7, 10, 13 } },
		{ EGloamFoeKind::FlourTitan, GloamBossMove::Millstones, { 7, 9, 11 } },
		{ EGloamFoeKind::NightPorter, GloamBossMove::GateLatch, { 5, 7, 9 } },
		{ EGloamFoeKind::SpoolHound, GloamBossMove::Tripwire, { 6, 8, 10 } },
		{ EGloamFoeKind::RoyalDrone, GloamBossMove::HoneyBomb, { 7, 9, 11 } },
		{ EGloamFoeKind::FenOracle, GloamBossMove::ReedMaze, { 7, 9, 11 } },
		{ EGloamFoeKind::IvoryCarver, GloamBossMove::ChiselStroke, { 6, 8, 10 } },
		{ EGloamFoeKind::KeeperOfDawn, GloamBossMove::Sunrise, { 8, 11, 14 } },
		{ EGloamFoeKind::BaleenMonarch, GloamBossMove::SpoutRun, { 5, 7, 9 } },
		{ EGloamFoeKind::VerdigrisLord, GloamBossMove::PennyRain, { 7, 9, 11 } },
		{ EGloamFoeKind::SkiffOfMirrors, GloamBossMove::GhostRace, { 4, 6, 8 } },
		{ EGloamFoeKind::PottersBull, GloamBossMove::KilnRush, { 4, 5, 6 } },
		{ EGloamFoeKind::ScarletSleeper, GloamBossMove::SleepWalk, { 7, 9, 11 } },
		{ EGloamFoeKind::NorthDuelist, GloamBossMove::TrueNorth, { 5, 6, 7 } },
		{ EGloamFoeKind::DustCantor, GloamBossMove::BellDust, { 7, 8, 9 } },
		{ EGloamFoeKind::MotherTallow, GloamBossMove::WaxWake, { 6, 8, 10 } },
		{ EGloamFoeKind::HookMarshal, GloamBossMove::HookSwing, { 5, 7, 9 } },
		{ EGloamFoeKind::DynamoRay, GloamBossMove::PowerLoop, { 7, 9, 11 } },
		{ EGloamFoeKind::ReedBaron, GloamBossMove::LongTongue, { 4, 5, 6 } },
		{ EGloamFoeKind::NoonJackal, GloamBossMove::NoonShadow, { 6, 8, 10 } },
		{ EGloamFoeKind::FoamSculptor, GloamBossMove::BasinFlow, { 6, 8, 10 } },
		{ EGloamFoeKind::BasaltAlbatross, GloamBossMove::Breakwater, { 6, 8, 10 } },
		{ EGloamFoeKind::SulfurWyrm, GloamBossMove::VentRake, { 7, 9, 11 } },
		{ EGloamFoeKind::ScrewPine, GloamBossMove::SpiralRoot, { 7, 9, 11 } },
		{ EGloamFoeKind::RubyBehemoth, GloamBossMove::RedRift, { 6, 8, 10 } },
		{ EGloamFoeKind::FoldedAdmiral, GloamBossMove::PaperSquall, { 6, 8, 10 } },
		{ EGloamFoeKind::JarBearer, GloamBossMove::HangingJars, { 7, 10, 13 } },
		{ EGloamFoeKind::ReefSmith, GloamBossMove::CoralForge, { 6, 8, 10 } },
		{ EGloamFoeKind::IronHarpoon, GloamBossMove::SpearCast, { 5, 7, 9 } },
		{ EGloamFoeKind::LaceWeaver, GloamBossMove::WindRose, { 6, 8, 10 } },
		{ EGloamFoeKind::SpineColossus, GloamBossMove::PinCushion, { 7, 9, 11 } },
		{ EGloamFoeKind::FossilQueen, GloamBossMove::AmberDrop, { 6, 8, 10 } },
		{ EGloamFoeKind::FossilRam, GloamBossMove::RamGate, { 5, 7, 9 } },
		{ EGloamFoeKind::UmbraOracle, GloamBossMove::BlackHalo, { 8, 10, 12 } },
		{ EGloamFoeKind::CinderIsle, GloamBossMove::IslandDrift, { 6, 9, 12 } },
		{ EGloamFoeKind::IndigoSpinner, GloamBossMove::DyeThread, { 7, 9, 11 } },
		{ EGloamFoeKind::BladeHeron, GloamBossMove::ReedFencing, { 5, 7, 9 } },
		{ EGloamFoeKind::FloeBreaker, GloamBossMove::BowWave, { 7, 9, 11 } },
		{ EGloamFoeKind::SpiralSinger, GloamBossMove::EchoChamber, { 9, 12, 15 } },
		{ EGloamFoeKind::SawtoothKing, GloamBossMove::FrenzyRun, { 6, 8, 10 } },
		{ EGloamFoeKind::CageMother, GloamBossMove::IronBasket, { 6, 8, 10 } },
		{ EGloamFoeKind::LightningStag, GloamBossMove::SkyBranch, { 7, 10, 13 } },
		{ EGloamFoeKind::EmeraldMeteor, GloamBossMove::StarCrash, { 7, 9, 11 } },
		{ EGloamFoeKind::WorldChain, GloamBossMove::WorldSink, { 8, 10, 12 } },
		{ EGloamFoeKind::SootHound, GloamBossMove::SootTrail, { 6, 8, 10 } },
		{ EGloamFoeKind::ThornBride, GloamBossMove::WeddingCircle, { 7, 9, 11 } },
		{ EGloamFoeKind::OssifiedWhaler, GloamBossMove::DeadWater, { 7, 10, 13 } },
		{ EGloamFoeKind::WardenOfGlass, GloamBossMove::GlassBars, { 6, 8, 10 } },
		{ EGloamFoeKind::Sailmaker, GloamBossMove::CanvasRip, { 6, 8, 10 } },
		{ EGloamFoeKind::DrownedHeir, GloamBossMove::FrostDecree, { 7, 9, 11 } },
		{ EGloamFoeKind::BoneNavigator, GloamBossMove::BluePassage, { 6, 9, 12 } },
		{ EGloamFoeKind::WestViper, GloamBossMove::CompassCoil, { 8, 10, 12 } },
		{ EGloamFoeKind::WhiteNarwhal, GloamBossMove::IvoryRush, { 5, 7, 9 } },
		{ EGloamFoeKind::StarCradle, GloamBossMove::FirstLight, { 7, 10, 13 } },
		{ EGloamFoeKind::PetalRonin, GloamBossMove::StoneDraw, { 5, 7, 9 } },
		{ EGloamFoeKind::SunBelow, GloamBossMove::FirstDawn, { 10, 13, 16 } },
	};
	static_assert(UE_ARRAY_COUNT(Fights) == GloamGatekeepers::Count);
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FGloamGateSignatureTest, "Gloamdelve.Gatekeepers.Fights", GloamGateTests::Flags)
void FGloamGateSignatureTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (int32 I = 0; I < GloamGatekeepers::Count; ++I)
	{
		Names.Add(StaticEnum<EGloamFoeKind>()->GetNameStringByValue(GloamIndex(GloamGateTests::Fights[I].Kind)));
		Commands.Add(FString::FromInt(I));
	}
}

bool FGloamGateSignatureTest::RunTest(const FString& Parameters)
{
	using namespace GloamBossMove;
	const int32 Index = FCString::Atoi(*Parameters);
	if (Index < 0 || Index >= GloamGatekeepers::Count) { return false; }
	const auto& Case = GloamGateTests::Fights[Index];
	const auto* Entry = GloamGatekeepers::Find(Case.Kind);
	if (!TestNotNull(TEXT("An entry in the chart"), Entry)) { return false; }
	TestTrue(TEXT("This region belongs to this boss"), GloamGatekeepers::HomeOf(Entry->Region) == Case.Kind || GloamGatekeepers::RivalOf(Entry->Region) == Case.Kind);
	TestTrue(TEXT("Its retinue can spawn as ordinary foes"), !GloamRules::Foe(Entry->Minion).bBoss && GloamRules::Foe(Entry->Minion).SpawnWeight > 0.f);
	TestEqual(TEXT("Correct signature"), Entry->Signature, Case.Move);
	TestTrue(TEXT("Chart element matches the boss's standard marks"), Entry->Element == GloamGatekeepers::SignatureElement(Case.Kind));
	TArray<TArray<int32>> Sets;
	GloamBossMoods::AllSets(Case.Kind, Sets);
	TestEqual(TEXT("All possible combinations"), Sets.Num(), 14);
	for (const auto& Set : Sets)
	{
		TestTrue(TEXT("The signature and at least one other exclusive move"), Set.Num() == 5 && Set.Contains(Case.Move)
			&& (Set.Contains(Case.Move + 1) || Set.Contains(Case.Move + 2)));
	}
	for (int32 Stage = 0; Stage < 3; ++Stage)
	{
		FGloamScoreIn In;
		In.Stage = Stage;
		In.Body = GloamRules::Foe(Case.Kind).CapsuleRadius;
		In.Boss = FVector(225., -176., 0.);
		In.Hero = In.Boss + FVector(810., 0., 0.);
		TArray<FGloamFuse> Marks;
		GloamBossMoods::Write(Case.Move, In, FRandomStream(100 + Stage), Marks);
		if (!TestEqual(FString::Printf(TEXT("Stage %d shape"), Stage + 1), Marks.Num(), Case.Counts[Stage])) { return false; }
		int32 Lines = 0, Oils = 0, Waters = 0, Tracks = 0, Patches = 0;
		for (const FGloamFuse& Mark : Marks)
		{
			Lines += Mark.bLane;
			Oils += Mark.Lays == EGloamBossFloor::Oil;
			Waters += Mark.Lays == EGloamBossFloor::Water;
			Tracks += Mark.bAtHero;
			Patches += Mark.Lays == EGloamBossFloor::None && Mark.PatchSeconds > 0.f;
			TestTrue(TEXT("All marks belong to the signature"), Mark.Tag == Case.Move);
		}
		const auto& First = Marks[0];
		const auto& Last = Marks.Last();
		switch (Case.Move)
		{
		case AnchorFall:
			TestTrue(TEXT("The flukes follow the anchor and chain"), First.At.Equals(In.Hero) && !First.bLane
				&& Marks[1].At.Equals(In.Boss) && Marks[1].bLane && Marks[2].Delay > First.Delay && Lines == Marks.Num() - 1);
			break;
		case SilkCradle:
			TestTrue(TEXT("Two eggs on opposite edges, four sides of silk"), Lines == 4 && First.Radius == 126.f
				&& ((First.At + Marks[3].At) * 0.5).Equals(In.Hero) && Tracks == (Stage == 2 ? 1 : 0));
			break;
		case FerryWake:
			TestTrue(TEXT("The moving keel leaves parallel banks behind it"), Lines == Marks.Num() && First.To.X > In.Hero.X
				&& ((Marks[1].At + Marks[2].At) * 0.5).Equals(In.Boss) && Last.Delay > First.Delay);
			break;
		case Counterweight:
			TestTrue(TEXT("The beam tips both ways before the pivot drops"), Lines == Stage + 2
				&& ((First.At + Marks[2].At) * 0.5).Equals(In.Hero) && Last.At.Equals(In.Hero) && Last.Delay > Marks[2].Delay);
			break;
		case BoneChoir:
			TestTrue(TEXT("Two pairs of graves open before the crossing"), First.Delay == Marks[2].Delay && Marks[1].Delay == Marks[3].Delay
				&& First.Delay < Marks[1].Delay && Marks[4].Delay > Marks[3].Delay && Lines == (Stage ? 2 : 1));
			break;
		case Shuttle:
			TestTrue(TEXT("Alternating spools light before the wire spans the loom"), Lines == Stage + 3
				&& Marks[1].At.Equals(First.At) && Marks[1].Delay > First.Delay && (Marks[2].At.Y - In.Hero.Y) * (First.At.Y - In.Hero.Y) < 0.);
			break;
		case Blotter:
			TestTrue(TEXT("The centre stays blank until the blot follows the hero"), Lines == 2 && Tracks == (Stage ? 2 : 1)
				&& Last.bAtHero && First.At.Y < In.Hero.Y && Marks[1].At.Y > In.Hero.Y);
			break;
		case BroodCells:
			TestTrue(TEXT("Three full cells hatch first, the rally is central"), First.Radius == Marks[2].Radius
				&& First.Radius == Marks[4].Radius && First.Radius > Marks[1].Radius && Last.At.Equals(In.Hero) && Last.Delay > Marks[1].Delay);
			break;
		case LockChain:
			TestTrue(TEXT("The chain winds back to the seal"), Lines == 3 + Stage && First.At.X > Marks[1].At.X
				&& First.Radius == 61.f && Last.At.Equals(In.Boss) && Last.Radius == 269.f);
			break;
		case FenLures:
			TestTrue(TEXT("Three lights leave pools and inward beams"), Patches == 3 && Lines == 3 && Marks[1].To.Equals(In.Hero)
				&& Marks[3].To.Equals(In.Hero) && Marks[5].To.Equals(In.Hero));
			break;
		case Stampede:
			TestTrue(TEXT("Ribs rise across the charge after it passes"), First.To.X > In.Hero.X && First.Radius > Marks[1].Radius
				&& Marks[1].At.X == Marks[1].To.X && Last.At.X > Marks[1].At.X && Last.Delay > Marks[1].Delay);
			break;
		case Undertone:
			TestTrue(TEXT("The echo expands in successive rings"), Lines == 0 && Last.Delay > First.Delay
				&& FMath::IsNearlyEqual(FVector::Dist2D(Last.At, In.Boss), 275. + (2 + Stage) * 216., 0.01));
			break;
		case SpearDive:
			TestTrue(TEXT("The landing is clear of the splinter fan"), !First.bLane && First.At.Equals(In.Hero)
				&& Lines == 3 + Stage * 2 && Last.Delay > First.Delay && FVector::Dist2D(Last.At, First.At) > 180.);
			break;
		case BlackFleet:
			TestTrue(TEXT("Mines oil the ground before the broadside"), Oils == Stage + 3 && First.At.Equals(Marks[1].At)
				&& First.Fuse < Marks[1].Delay + Marks[1].Fuse && Last.bAtHero);
			break;
		case BlackNoon:
			TestTrue(TEXT("Two hands cross before the moving shadow"), Lines == 3 + Stage && Tracks == 1 + Stage && Last.bAtHero
				&& First.At.Y == First.To.Y && Marks[1].At.X == Marks[1].To.X);
			break;
		case ColourTide:
			TestTrue(TEXT("Brine and volt pass through water and the last wave burns"), Waters == Stage + 2 && Lines == Waters
				&& Marks[1].Element == EGloamElement::Brine && Marks[3].Element == EGloamElement::Volt
				&& Last.bOwnElement && Last.Element == (Stage == 2 ? EGloamElement::Ember : EGloamElement::Volt));
			break;
		case InkSpill:
			TestTrue(TEXT("Cross the wake before the jaws meet"), First.bLane && First.To.X > In.Hero.X && Lines == 3 && Patches == 2 + Stage * 2 && Last.To.Equals(In.Hero));
			break;
		case DiamondCut:
			TestTrue(TEXT("Leave the diamond through a corner"), Lines == 4 && First.At.Equals(Marks[3].To) && Tracks == Stage && Marks[4].At.Equals(In.Hero));
			break;
		case RopeStorm:
			TestTrue(TEXT("Step between the paired ropes"), Lines == 5 + 2 * Stage && First.At.Y < In.Hero.Y && Marks[1].At.Y > In.Hero.Y && Last.bOwnElement && Last.Element == EGloamElement::Volt);
			break;
		case LogSaw:
			TestTrue(TEXT("Stay inside the turning saw"), Lines == 1 && First.bLane && Last.At.Equals(In.Boss) && Last.Radius == 254.f && Marks[1].Delay < Marks[2].Delay);
			break;
		case IncenseTrail:
			TestTrue(TEXT("Cross the trail after each paw lands"), Patches == 3 + Stage && Lines == 0 && Marks[1].At.X > First.At.X && Last.PatchSeconds > 0.f);
			break;
		case ImperialTide:
			TestTrue(TEXT("Follow the gap in the two wave fronts"), Lines == 4 + Stage * 2 && First.To.Y < Marks[1].At.Y && Last.At.X > In.Hero.X && Last.Element == EGloamElement::Radiance);
			break;
		case Descent:
			TestTrue(TEXT("Wait for the bell, then move into the splash"), First.At.Equals(In.Hero) && Lines == 0 && First.Radius == 216.f && Marks[1].Delay > First.Delay && Last.bAtHero);
			break;
		case AntlerLock:
			TestTrue(TEXT("Sidestep the charge, then follow a horn"), First.bLane && First.To.X > In.Hero.X && Lines == Marks.Num() && Marks[1].At.Y < In.Hero.Y && Marks[2].At.Y > In.Hero.Y);
			break;
		case KilnBlast:
			TestTrue(TEXT("Stand beside the jaws as the breath widens"), Lines == 3 + 2 * Stage && Patches == 2 && First.At.X > In.Boss.X && Last.PatchSeconds > 0.f);
			break;
		case TwinClaws:
			TestTrue(TEXT("Stay between the claws, dodge the sting"), Lines == 4 + 2 * Stage && Tracks == 1 && First.To.Y < In.Hero.Y && Marks[1].To.Y > In.Hero.Y && Last.bAtHero);
			break;
		case HalfMoon:
			TestTrue(TEXT("Follow the sickle through the open crescent"), Lines == 1 && Last.bLane && Last.At.X == Last.To.X && FMath::IsNearlyEqual(FVector::Dist2D(First.At, In.Hero), 394., 0.01));
			break;
		case CrossHatch:
			TestTrue(TEXT("Walk into the squares between the strokes"), Lines == Marks.Num() && First.To.X > First.At.X && First.To.Y == First.At.Y && Marks[1].To.X == Marks[1].At.X);
			break;
		case PressureLeak:
			TestTrue(TEXT("Go behind the leaking valve"), Waters == 3 + Stage && Lines == Waters && First.At.Equals(Marks[1].At) && Last.Element == EGloamElement::Frost);
			break;
		case SaltFingers:
			TestTrue(TEXT("Step around the ends of the salt fingers"), Lines == 3 + Stage && Marks[1].At.Equals(First.To) && Last.At.Equals(In.Hero) && Last.Radius > 180.f);
			break;
		case TripleBloom:
			TestTrue(TEXT("Dodge three blooms and leave the pools"), Patches == 3 && Lines == 3 && Tracks == Stage && First.PatchSeconds > 0.f && Marks[1].To.Equals(First.At));
			break;
		case FinalAppeal:
			TestTrue(TEXT("Leave the stand before the verdict lands"), First.bLane && Lines == 2 && Last.At.Equals(In.Hero) && Last.Share > 1.3f && Last.Delay > Marks[2].Delay);
			break;
		case Procession:
			TestTrue(TEXT("Keep to one side of the procession"), Lines == 1 + Stage && Last.bLane && Marks[1].At.Y > First.At.Y && Marks[2].At.X > First.At.X);
			break;
		case Millstones:
			TestTrue(TEXT("Cross the rollers before they grind together"), Lines == 1 && Last.bLane && First.At.Y < Marks[1].At.Y && Marks[2].At.Y > First.At.Y && Last.Delay > First.Delay);
			break;
		case GateLatch:
			TestTrue(TEXT("Pass through the swinging doorway"), First.At.Equals(Marks[1].At) && Lines == 4 + 2 * Stage && Last.At.Equals(First.At) && Last.Share > 1.f);
			break;
		case Tripwire:
			TestTrue(TEXT("Step over the thread after the hound passes"), Lines == Marks.Num() && First.To.X > In.Hero.X && Marks[1].At.X == Marks[1].To.X && Marks[2].Delay > Marks[1].Delay);
			break;
		case HoneyBomb:
			TestTrue(TEXT("Leave the oil before the wax ignites"), Oils == 3 + Stage && First.At.Equals(Marks[1].At) && Marks[1].Element == EGloamElement::Ember && Last.bAtHero);
			break;
		case ReedMaze:
			TestTrue(TEXT("Go around the short ends of the reeds"), Lines == 6 + Stage * 2 && Last.bAtHero && First.To.Y < In.Hero.Y && Marks[1].To.Y > In.Hero.Y);
			break;
		case ChiselStroke:
			TestTrue(TEXT("Stand beside the chisel as the tusk splits"), First.bLane && Lines == 5 + 2 * Stage && Marks[1].At.Equals(First.To) && Last.At.Equals(First.To));
			break;
		case Sunrise:
			TestTrue(TEXT("Move into the hub as the sun rises"), Lines == 5 + 2 * Stage && Tracks == 1 + Stage && First.At.Equals(In.Boss) && Last.At.Equals(In.Boss) && Marks[1].At.X > In.Boss.X);
			break;
		case SpoutRun:
			TestTrue(TEXT("Cross behind a spout, then leave the tail lane"), Lines == 1 && Last.bLane && First.At.Y < In.Hero.Y && Marks[1].At.Y > In.Hero.Y);
			break;
		case PennyRain:
			TestTrue(TEXT("Leave the coin ring before the middle turns green"), Patches == 1 && First.At.X > In.Hero.X && Marks[5 + Stage].At.Equals(In.Hero) && Tracks == Stage);
			break;
		case GhostRace:
			TestTrue(TEXT("Let the twin skiffs pass, then cross the middle"), Lines == 3 + Stage && First.At.Y < In.Boss.Y && Marks[1].At.Y > In.Boss.Y && Marks[2].At.Equals(In.Boss));
			break;
		case KilnRush:
			TestTrue(TEXT("Step aside, then follow the bull through fired clay"), First.bLane && First.At.Equals(In.Boss) && First.To.X > In.Hero.X && Lines == 1 && Last.Delay > Marks[1].Delay);
			break;
		case SleepWalk:
			TestTrue(TEXT("Trace the path between the poppies. Keep moving"), Patches == 4 + Stage && Tracks == 2 + Stage && Last.bAtHero);
			break;
		case TrueNorth:
			TestTrue(TEXT("Stand between the compass points. Turn with the foil"), First.bLane && Lines == Marks.Num() && Last.At.Equals(In.Boss) && Last.Delay > Marks[3].Delay);
			break;
		case BellDust:
			TestTrue(TEXT("Move into the quiet half when the bell tilts"), Lines == 1 && Last.bLane && Tracks == 1 && Marks[5 + Stage].bAtHero);
			break;
		case WaxWake:
			TestTrue(TEXT("Leave each candle behind before it burns through"), Oils == 3 + Stage && Marks[1].At.Equals(First.At) && Last.bOwnElement && Last.Element == EGloamElement::Ember);
			break;
		case HookSwing:
			TestTrue(TEXT("Circle past the hook as its chain swings back"), Lines == 3 + Stage && First.To.Equals(In.Hero) && Last.bLane && Last.Delay > First.Delay);
			break;
		case PowerLoop:
			TestTrue(TEXT("Walk out of the wet circuit before it sparks"), Waters == 3 + Stage && Lines == 3 + Stage && Last.At.Equals(In.Hero) && Marks[1].Element == EGloamElement::Volt);
			break;
		case LongTongue:
			TestTrue(TEXT("Move off the tongue, then slip between the lily pads"), Lines == 2 && First.To.X > In.Hero.X && Last.To.Equals(In.Boss) && Last.Delay > Marks[1].Delay);
			break;
		case NoonShadow:
			TestTrue(TEXT("Follow the shadow. Leave it when the jackal bites"), Lines == 3 + Stage && Patches == 3 + Stage && First.At.X > In.Boss.X && Last.PatchSeconds > 0.f);
			break;
		case BasinFlow:
			TestTrue(TEXT("Cross each basin behind the receding wave"), Waters == 3 + Stage && Lines == Waters && Marks[1].At.X < Last.At.X && Last.To.Y > Last.At.Y);
			break;
		case Breakwater:
			TestTrue(TEXT("Shelter in the lee. Cross when the wings fold"), Lines == 2 && First.To.Y < In.Hero.Y && Marks[1].To.Y > In.Hero.Y && Last.Delay > Marks[2].Delay);
			break;
		case VentRake:
			TestTrue(TEXT("Pass between vents after the ground cools"), Oils == 3 + Stage && Lines == Oils && Marks[1].Element == EGloamElement::Ember && Last.bAtHero);
			break;
		case SpiralRoot:
			TestTrue(TEXT("Slip through the spiral as the roots grow"), Patches == 5 + 2 * Stage && First.At.Equals(In.Boss) && Last.At.Equals(In.Hero) && Marks[1].Radius < Marks[3].Radius);
			break;
		case RedRift:
			TestTrue(TEXT("Dodge the fissure, then step inside the broken edge"), Lines == Marks.Num() - 1 && First.At.Equals(In.Boss) && Marks[1].At.Equals(Marks[2].At) && Last.At.Equals(First.To));
			break;
		case PaperSquall:
			TestTrue(TEXT("Walk behind the paper birds as they dive"), Lines == 3 + Stage && Marks[1].At.Equals(First.To) && Marks[3].At.Equals(Marks[2].To) && First.At.Y < Marks[2].At.Y);
			break;
		case HangingJars:
			TestTrue(TEXT("Leave the shadow of each jar before it breaks"), Lines == 2 + Stage && Waters == Lines && First.To.Equals(Marks[1].At) && Last.bAtHero);
			break;
		case CoralForge:
			TestTrue(TEXT("Wait beside the anvil, then dodge the flying sparks"), First.At.Equals(In.Hero) && Last.At.Equals(In.Hero) && Lines == 4 + 2 * Stage && Last.Share > 1.f);
			break;
		case SpearCast:
			TestTrue(TEXT("Cross over the cable while the spear comes back"), First.bLane && Lines == Marks.Num() - 1 && Marks[1].At.Equals(First.To) && Last.At.Equals(First.To) && Last.To.Equals(In.Boss));
			break;
		case WindRose:
			TestTrue(TEXT("Move between the turning blades. Leave the hub last"), Lines == 5 + 2 * Stage && Last.At.Equals(In.Boss) && First.At.X > In.Boss.X && Marks[3].Delay == 0.f);
			break;
		case PinCushion:
			TestTrue(TEXT("Step outside the pins before the centre bristles"), Lines == 6 + 2 * Stage && First.At.X > First.To.X && Last.PatchSeconds > 0.f && Last.At.Equals(In.Hero));
			break;
		case AmberDrop:
			TestTrue(TEXT("Lead the queen away from the honeyed ground"), Patches == 3 + Stage && Tracks == Patches && First.At.X > In.Hero.X && Last.bAtHero);
			break;
		case RamGate:
			TestTrue(TEXT("Stand beyond a horn. Cross the chalk at the gap"), Lines == Marks.Num() - 1 && First.To.X > In.Hero.X && Marks[1].To.Y < Marks[2].At.Y && Last.At.Equals(First.To));
			break;
		case BlackHalo:
			TestTrue(TEXT("Step outside one moon before the next one falls"), Tracks == 1 + Stage && Lines == 0 && First.At.X > In.Hero.X && Marks[6 + Stage].At.Equals(In.Hero) && Last.bAtHero);
			break;
		case IslandDrift:
			TestTrue(TEXT("Step off the smoking islands before they collide"), Patches == 2 + Stage && Lines == Patches && First.At.Y < In.Hero.Y && Marks[1].To.Equals(Marks[2].At));
			break;
		case DyeThread:
			TestTrue(TEXT("Cross a wet thread after it snaps. Avoid the dye"), Lines == 3 + Stage && Patches == Lines && First.At.Y < First.To.Y && Marks[1].At.Equals(First.To) && Last.bAtHero);
			break;
		case ReedFencing:
			TestTrue(TEXT("Sidestep a thrust, then move inside the scissor cut"), Lines == 4 + 2 * Stage && First.To.Equals(In.Hero) && Marks[1].At.Equals(In.Hero) && Last.At.Equals(In.Boss));
			break;
		case BowWave:
			TestTrue(TEXT("Slip behind the prow and follow the widening wake"), Lines == 1 && First.To.X > In.Hero.X && Marks[1].At.Y < In.Boss.Y && Last.At.X > Marks[2].At.X);
			break;
		case EchoChamber:
			TestTrue(TEXT("Step between echoes as the note travels out"), Lines == 0 && First.At.X > In.Boss.X && Marks[3].At.X > First.At.X && Last.Delay > Marks[3].Delay);
			break;
		case FrenzyRun:
			TestTrue(TEXT("Dodge the first bite, then move away from the wake"), Lines == Marks.Num() - 1 && First.To.X > In.Hero.X && Marks[1].At.Y < Marks[2].At.Y && Last.At.Equals(First.To));
			break;
		case IronBasket:
			TestTrue(TEXT("Leave the cage through its open face"), Lines == 3 + Stage && Tracks == 1 + Stage && First.To.Equals(Marks[1].At) && Marks[1].To.Equals(Marks[2].At) && Last.bAtHero);
			break;
		case SkyBranch:
			TestTrue(TEXT("Duck between the antlers. Leave the wet branches"), Lines == 5 + 2 * Stage && Waters == 2 + Stage && First.At.Equals(In.Boss) && Last.bOwnElement && Last.Element == EGloamElement::Volt);
			break;
		case StarCrash:
			TestTrue(TEXT("Leave the impact. Return inside its green flare"), Lines == 1 && Tracks == Stage && First.At.Equals(In.Hero) && First.Radius > 200.f && Marks[1].To.Equals(In.Hero));
			break;
		case WorldSink:
			TestTrue(TEXT("Step between the chains before the anchor drops"), Lines == 3 + Stage && Patches == 1 && First.To.Equals(In.Hero) && Marks[1].At.Equals(First.At) && Last.At.Equals(In.Hero) && Last.Share > 1.4f);
			break;
		case SootTrail:
			TestTrue(TEXT("Stay upwind. Turn into the trail after it burns"), Lines == 1 && Oils == 2 + Stage && First.To.X > In.Hero.X && Marks[1].At.Equals(Marks[2].At) && Last.bAtHero);
			break;
		case WeddingCircle:
			TestTrue(TEXT("Slip out of the wreath before the petals fall"), Patches == 5 + Stage && Tracks == 1 + Stage && First.PatchSeconds > 0.f && Marks[5 + Stage].At.Equals(In.Hero));
			break;
		case DeadWater:
			TestTrue(TEXT("Walk out of the wake before the bones rise"), Waters == 2 + Stage && Lines == Waters + 1 && Marks[1].At.Y < First.At.Y && Marks[2].At.Equals(First.At) && Last.To.Equals(In.Boss));
			break;
		case GlassBars:
			TestTrue(TEXT("Follow the gap as the bars slide across the cell"), Lines == 5 + 2 * Stage && First.To.Y < Marks[1].At.Y && Last.At.Equals(In.Hero) && Last.Share > 1.1f);
			break;
		case CanvasRip:
			TestTrue(TEXT("Move alongside the seam as each stitch tears"), Lines == Marks.Num() && First.At.Equals(In.Boss) && Marks[1].At.Y < Marks[1].To.Y && Marks[2].At.Y > Marks[2].To.Y && Last.To.Equals(In.Boss));
			break;
		case FrostDecree:
			TestTrue(TEXT("Leave the crown before the ice seals the court"), Lines == 1 && Patches == 2 + Stage && First.At.Equals(In.Hero) && Last.bLane && Last.To.Equals(In.Hero));
			break;
		case BluePassage:
			TestTrue(TEXT("Enter the blue channel and pass the sounding line"), Lines == 4 + 2 * Stage && Tracks == 2 + Stage && First.At.Y < Marks[1].At.Y && Last.bAtHero);
			break;
		case CompassCoil:
			TestTrue(TEXT("Circle out from the fangs as the coil tightens"), Lines == 2 && First.At.X > In.Hero.X && Marks[5 + 2 * Stage].Radius < First.Radius && Last.To.Equals(In.Hero));
			break;
		case IvoryRush:
			TestTrue(TEXT("Duck behind the tusk. Follow its spiral"), Lines == Marks.Num() && First.To.X > In.Hero.X && Marks[1].At.Equals(First.To) && Last.To.Equals(In.Boss));
			break;
		case FirstLight:
			TestTrue(TEXT("Wait in the dark between the orbiting stars"), Lines == 3 + Stage && Tracks == 1 + Stage && First.At.Equals(Marks[1].At) && Last.bAtHero);
			break;
		case StoneDraw:
			TestTrue(TEXT("Leave the blade line, then turn with the petals"), Lines == 3 + Stage && First.To.X > In.Hero.X && Last.At.Equals(In.Hero) && Last.Share > First.Share);
			break;
		case FirstDawn:
			TestTrue(TEXT("Wait by the sun, then escape through a dark spoke"), Lines == 4 + Stage && Tracks == 1 + Stage && First.At.X > In.Boss.X && Last.At.Equals(In.Boss) && Last.Share > 1.4f);
			break;
		default: AddError(TEXT("Missing signature exercise")); return false;
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamOuterGroupsTest, "Gloamdelve.Gatekeepers.PackAttacks", GloamGateTests::Flags)
bool FGloamOuterGroupsTest::RunTest(const FString& Parameters)
{
	using namespace GloamOuterFoes;
	TSet<int32> All;
	for (int32 I = GloamIndex(EGloamFoeKind::AshGunner); I < GloamCount<EGloamFoeKind>(); ++I)
	{
		if (GloamGatekeepers::IsKeeper(static_cast<EGloamFoeKind>(I))) { continue; }
		const auto Kind = static_cast<EGloamFoeKind>(I);
		const auto& Row = GloamRules::Foe(Kind);
		TSet<int32> Own;
		TestTrue(TEXT("A habitat, a cost and a drop"), Row.BiomeMask != 0 && Row.PackCost > 0.f && Row.SpawnWeight > 0.f && GloamParts::OfFoe(Kind) != EGloamPart::None);
		for (float Range : { 110.f, 380.f, 700.f, 1090.f, 1460.f })
		{
			for (int32 State = 0; State < 4; ++State)
			{
				TestTrue(TEXT("Walls block attack selection"), Pick(Kind, Range, false, (State & 1) != 0, (State & 2) != 0).Id == Wait);
				const auto Plan = Pick(Kind, Range, true, (State & 1) != 0, (State & 2) != 0);
				if (Plan.Id == Wait) { continue; }
				const FPattern* Shape = Pattern(Plan.Id);
				const bool bLine = Shape
					? Shape->Shape == EMark::Line || Shape->Shape == EMark::Rush || Shape->Shape == EMark::Fork
					: Plan.Id == Thrust || Plan.Id == Joust || Plan.Id == Sting || Plan.Id == FreezeWake;
				if (Shape)
				{
					TestTrue(TEXT("Pattern references a real attack and element"), Shape->Plan.Id == Plan.Id && Shape->Element < EGloamElement::Count);
					if (Shape->Shape == EMark::Fork) { TestTrue(TEXT("Fork fits its telegraphs"), Shape->Shots >= 2 && Shape->Shots <= 3); }
				}
				const float Exit = bLine ? GloamFair::OutOfLine(Plan.Radius) : GloamFair::OutOfCircle(Plan.Radius);
				TestTrue(Row.Name.ToString() + TEXT(" can be evaded on foot"), Plan.Warning >= GloamFair::Needs(Exit));
				TestTrue(TEXT("No distant attacks or stalled states"), Range < 1400.f && Plan.Span > 0.f && Plan.Rest > 0.f);
				Own.Add(Plan.Id);
				All.Add(Plan.Id);
			}
		}
		TestEqual(Row.Name.ToString() + TEXT(" has two different attacks"), Own.Num(), 2);
	}
	TestEqual(TEXT("Every attack can be used"), All.Num(), static_cast<int32>(AttackCount) - 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamGateAtlasTest, "Gloamdelve.Gatekeepers.FirstCircuit", GloamGateTests::Flags)
bool FGloamGateAtlasTest::RunTest(const FString& Parameters)
{
	using Foe = EGloamFoeKind;
	using Element = EGloamElement;
	for (const Foe Kind : { Foe::Underbloom, Foe::MotherNacre, Foe::ChoirmasterEbb })
	{
		TestTrue(TEXT("Brine on the chart"), GloamGatekeepers::SignatureElement(Kind) == Element::Brine);
	}
	for (const Foe Kind : { Foe::Lampwright, Foe::OrphanEngine })
	{
		TestTrue(TEXT("Ember on the chart"), GloamGatekeepers::SignatureElement(Kind) == Element::Ember);
	}
	for (const Foe Kind : { Foe::OldMeridian, Foe::MayorOfTin, Foe::TheDream })
	{
		TestTrue(TEXT("Force on the chart"), GloamGatekeepers::SignatureElement(Kind) == Element::Force);
	}

	for (int32 Seed = 1; Seed <= 24; ++Seed)
	{
		FGloamHeroSave Hero;
		Hero.HeroSeed = Seed * 7717;
		Hero.Below.LandsFrom = 1;
		Hero.Below.AtlasFrom = GloamChart::RegionsFrom;
		TSet<EGloamFoeKind> Met;
		for (int32 At = 1; At <= 2 * GloamCount<EGloamBiome>(); ++At)
		{
			const int32 Last = GloamChart::LastFloorOf(At);
			GloamChart::Roll(Hero, At, 3);
			if (Hero.Chart.Offers.IsEmpty()) { AddError(TEXT("A stretch has no roads")); return false; }
			const auto Choice = Hero.Chart.Offers[(Seed + At) % Hero.Chart.Offers.Num()];
			const auto Promised = GloamOmens::BossOf(Hero, Last, Choice);
			if (!GloamChart::Take(Hero, Choice)) { AddError(TEXT("Cannot select offered road")); return false; }
			for (int32 Floor = Last - GloamChart::Floors + 1; Floor <= Last; ++Floor)
			{
				Hero.CurrentFloor = Hero.DeepestFloor = Floor;
				GloamChart::Settle(Hero, Floor);
			}
			const auto Boss = GloamOmens::BossOf(Hero, Last);
			const auto Region = GloamChart::BiomeAt(Hero, Last);
			const auto Host = GloamGatekeepers::HomeOf(Region);
			const auto Rival = GloamGatekeepers::RivalOf(Region);
			TestTrue(TEXT("Road preview is reliable"), Boss == Promised);
			TestTrue(TEXT("A gatekeeper cannot leave its home"), !GloamGatekeepers::IsKeeper(Boss) || Boss == Host || Boss == Rival);
			if (At <= GloamCount<EGloamBiome>())
			{
				TestTrue(TEXT("Introductions are guaranteed"), Host == EGloamFoeKind::Count || Host == Boss);
				TestTrue(TEXT("Rivals wait for a return"), Rival != Boss);
			}
			else { TestTrue(TEXT("Rival on the return trip"), Rival == EGloamFoeKind::Count || Rival == Boss); }
			Met.Add(Boss);
			if (At == GloamCount<EGloamBiome>()) { TestEqual(TEXT("Original eight and primary keepers"), Met.Num(), 8 + GloamGatekeepers::Primaries); }
			GloamChart::BossFelled(Hero, Last, Boss, 3);
		}
		TestEqual(FString::Printf(TEXT("All bosses in two circuits for seed %d"), Seed), Met.Num(), GloamCabin::TrophyCount);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamGateCrownTest, "Gloamdelve.Gatekeepers.MuseumCrown", GloamGateTests::Flags)
bool FGloamGateCrownTest::RunTest(const FString& Parameters)
{
	UGloamHarbourFile* Save = NewObject<UGloamHarbourFile>();
	FGloamHarbourSave& Harbour = Save->Harbour;
	Harbour.Stages.Add(EGloamPlace::Museum, 2);
	FGloamHeroSave Hero;
	for (int32 I = 0; I < GloamCount<EGloamFoeKind>(); ++I)
	{
		const auto Kind = static_cast<EGloamFoeKind>(I);
		if (!GloamRules::Foe(Kind).bBoss) { continue; }
		const auto Token = GloamParts::OfBoss(Kind);
		const FName Trophy = GloamCabin::TrophyOf(Kind);
		TestTrue(TEXT("A named trophy and a token"), GloamParts::GroupOf(Token) == GloamParts::EGroup::Boss
			&& GloamCabin::Hang(Hero, Trophy) && !GloamCabin::TrophyName(Trophy).IsEmpty());
		TestFalse(TEXT("A trophy is unique"), GloamCabin::Hang(Hero, Trophy));
		if (GloamGatekeepers::IsKeeper(Kind))
		{
			TestTrue(TEXT("Each token has its own pickup and icon"), GloamParts::Mesh(Token).ToString().StartsWith(TEXT("SM_GK_Token"))
				&& !GloamParts::Icon(Token).IsNone());
		}
		TestFalse(TEXT("Missing a token locks the crown"), GloamHarbour::HasGateCrown(Harbour) || GloamHarbour::ToggleGateCrown(Harbour));
		Harbour.Tokens.AddUnique(Token);
	}
	TestEqual(TEXT("Different trophies"), Hero.Home.Trophies.Num(), GloamCabin::TrophyCount);
	TestTrue(TEXT("Complete collection unlocks the visible crown"), GloamHarbour::HasGateCrown(Harbour) && !Harbour.bHideGateCrown);
	TestTrue(TEXT("The owner can put it away"), GloamHarbour::ToggleGateCrown(Harbour) && Harbour.bHideGateCrown);
	TArray<uint8> Bytes;
	if (!UGameplayStatics::SaveGameToMemory(Save, Bytes)) { AddError(TEXT("Could not serialize museum")); return false; }
	UGloamHarbourFile* Loaded = Cast<UGloamHarbourFile>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!Loaded) { AddError(TEXT("Could not load museum")); return false; }
	GloamHarbour::Repair(Loaded->Harbour);
	TestTrue(TEXT("Ownership and preference persist"), GloamHarbour::HasGateCrown(Loaded->Harbour) && Loaded->Harbour.bHideGateCrown);
	TestTrue(TEXT("The owner can wear it again"), GloamHarbour::ToggleGateCrown(Loaded->Harbour) && !Loaded->Harbour.bHideGateCrown);
	for (int32 Missing = 0; Missing < Harbour.Tokens.Num(); ++Missing)
	{
		const EGloamPart Saved = Harbour.Tokens[Missing];
		Harbour.Tokens[Missing] = Harbour.Tokens[(Missing + 1) % Harbour.Tokens.Num()];
		TestFalse(FString::Printf(TEXT("Duplicate cannot stand in for token %d"), Missing + 1), GloamHarbour::HasGateCrown(Harbour));
		Harbour.Tokens[Missing] = Saved;
	}
	return true;
}

#endif
