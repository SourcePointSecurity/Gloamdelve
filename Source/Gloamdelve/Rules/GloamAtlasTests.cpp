// Atlas progression, migration and generated floors. These tests use the game's rules without a renderer.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamAtlas.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamFish.h"
#include "Rules/GloamJobs.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/UnrealType.h"
#include "Rules/GloamParts.h"
#include "World/GloamFloorPlan.h"
#include "World/GloamHatches.h"
#include "World/GloamHazards.h"
#include "World/GloamLayout.h"
#include "World/GloamOmens.h"
#include "World/GloamVigils.h"
#include "World/GloamWaters.h"
#include "InputCoreTypes.h"
#include "Ui/GloamAtlasGrid.h"
#include "Ui/GloamWidgets.h"

namespace GloamAtlasTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 Count = GloamCount<EGloamBiome>();

	FGloamHeroSave NewHero(int32 Seed)
	{
		FGloamHeroSave Hero;
		Hero.HeroSeed = Seed;
		Hero.Below.LandsFrom = 1;
		Hero.Below.AtlasFrom = GloamChart::RegionsFrom;
		Hero.Level = 38;
		return Hero;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAtlasRouteTest, "Gloamdelve.Atlas.RouteAndRewards", GloamAtlasTestsLocal::Flags)
bool FGloamAtlasRouteTest::RunTest(const FString& Parameters)
{
	using namespace GloamAtlasTestsLocal;
	using namespace GloamChart;
	int32 Promises = 0;
	int32 Crossings = 0;
	TSet<EGloamBiome> Introductions;
	for (int32 Seed = 1; Seed <= 24; ++Seed)
	{
		FGloamHeroSave Hero = NewHero(Seed * 7919);
		TArray<EGloamBiome> Arrived;
		FGloamBiomeMask Seen = 0u;
		for (int32 At = 1; At <= Count * 3; ++At)
		{
			const int32 Last = LastFloorOf(At);
			const int32 First = Last - Floors + 1;
			Roll(Hero, At, 3);
			if (Hero.Chart.Offers.Num() < 3) { AddError(TEXT("Missing roads")); return false; }
			if (At == RegionsFrom)
			{
				int32 New = 0;
				for (const EGloamRoad Road : Hero.Chart.Offers)
				{
					const EGloamBiome Land = BiomeOf(Hero, Last, Road);
					if (GloamAtlas::IsDeep(Land)) { Introductions.Add(Land); ++New; }
				}
				TestTrue(TEXT("The first choice includes an atlas destination"), New >= 1);
			}
			const bool bAutomatic = (At + Seed) % 7 == 0;
			const EGloamRoad Choice = bAutomatic ? EGloamRoad::Still : Hero.Chart.Offers[(Seed + At) % Hero.Chart.Offers.Num()];
			EGloamBiome Expected = BiomeOf(Hero, Last, Choice);
			EGloamFoeKind Promised = GloamOmens::BossOf(Hero, Last, Choice);
			if (!bAutomatic && !Take(Hero, Choice)) { AddError(TEXT("Rejected a listed road")); return false; }
			for (int32 Floor = First; Floor <= Last; ++Floor)
			{
				Hero.CurrentFloor = Hero.DeepestFloor = Floor;
				Settle(Hero, Floor);
				if (BiomeAt(Hero, Floor) != Expected) { AddError(TEXT("A floor failed to honour the road")); return false; }
				if ((At + Seed) % 13 == 0 && StepOf(Floor) == 3)
				{
					const EGloamRoad Other = Hero.Chart.Offers[Hero.Chart.Offers[0] == Choice ? 1 : 0];
					Expected = BiomeOf(Hero, Last, Other);
					Promised = GloamOmens::BossOf(Hero, Last, Other);
					if (!Cross(Hero, Other)) { AddError(TEXT("A legal crossing was refused")); return false; }
					++Crossings;
				}
			}
			if (Expected >= EGloamBiome::Count || GloamAtlas::Cleared(Seen, Expected) || (Arrived.Num() > 0 && Arrived.Last() == Expected))
			{
				AddError(FString::Printf(TEXT("Seed %d repeats a region on stretch %d"), Seed, At));
				return false;
			}
			Seen |= GloamAtlas::Seal(Expected);
			Arrived.Add(Expected);
			if (At % Count == 0)
			{
				TestTrue(TEXT("Each circuit reaches all regions"), Seen == GloamAtlas::All);
				Seen = 0u;
			}
			if (GloamOmens::BossOf(Hero, Last) != Promised || !GloamRules::Foe(Promised).bBoss) { AddError(TEXT("The promised boss changed")); return false; }
			++Promises;
			const FReward Paid = BossFelled(Hero, Last, Promised, 3);
			TestEqual(TEXT("Only previously unsealed regions pay"), Paid.AtlasSeals, At <= Count ? At : 0);
			const int32 Stock = At == Count ? 3 : At < Count && At % GloamAtlas::SealsPerChest == 0 ? 1 : 0;
			TestEqual(TEXT("Sixth seals supply the bag"), Paid.AtlasStock, Stock);
			if (At % 9 == 0) { GloamBelow::Repair(Hero); }
		}
		TestTrue(TEXT("All visits survive rollover of the forty-road log"), BossRegions(Hero, Arrived.Num()) == Arrived);
		TestTrue(TEXT("All regions are sealed"), Hero.Below.Seals() == GloamAtlas::All);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			TestTrue(TEXT("The final chest contains a stock of every regional material"),
				GloamParts::Have(Hero, GloamParts::OfRegion(static_cast<EGloamBiome>(Index))) >= 3);
		}
	}
	TestTrue(TEXT("Heroes see different introductions"), Introductions.Num() >= 6);
	AddInfo(FString::Printf(TEXT("%d five-floor roads including %d crossings, three complete circuits per hero"), Promises, Crossings));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAtlasOldSaveTest, "Gloamdelve.Atlas.LegacyPromises", GloamAtlasTestsLocal::Flags)
bool FGloamAtlasOldSaveTest::RunTest(const FString& Parameters)
{
	using namespace GloamAtlasTestsLocal;
	using namespace GloamChart;
	FGloamHeroSave Hero = NewHero(732749);
	Hero.Below.AtlasFrom = 0;
	constexpr int32 Booked = 16;
	for (int32 At = 1; At <= Booked; ++At)
	{
		Roll(Hero, At, 3);
		Take(Hero, Hero.Chart.Offers[At % 3]);
	}
	Hero.CurrentFloor = Hero.DeepestFloor = LastFloorOf(Booked - 1);
	const TArray<EGloamBiome> Original = BossRegions(Hero, Booked);
	const EGloamFoeKind OriginalBoss = GloamOmens::BossOf(Hero, LastFloorOf(Booked));
	GloamBelow::Repair(Hero);
	TestEqual(TEXT("Honour the road chosen at the bell"), Hero.Below.AtlasFrom, Booked + 1);
	TestTrue(TEXT("Previous regions did not move"), BossRegions(Hero, Booked) == Original);
	TestTrue(TEXT("The promised boss kept its booking"), GloamOmens::BossOf(Hero, LastFloorOf(Booked)) == OriginalBoss);
	for (int32 At = Booked + 1; At < Booked + MostWalked + 8; ++At)
	{
		Roll(Hero, At, 3);
		Take(Hero, Hero.Chart.Offers[0]);
		Hero.CurrentFloor = Hero.DeepestFloor = LastFloorOf(At);
		if (At == Booked + 1) { TestTrue(TEXT("The next stretch enters the atlas"), GloamAtlas::IsDeep(BiomeAt(Hero, Hero.CurrentFloor))); }
	}
	GloamBelow::Repair(Hero);
	TestTrue(TEXT("Rollover did not displace the old visits"), BossRegions(Hero, Booked) == Original);
	Hero.Below.AtlasRoute.SetNumZeroed(TopStretch + 50);
	Hero.Below.AtlasRoute[0] = 1;
	Hero.Below.AtlasRoute[Booked] = 255;
	Hero.Below.AtlasSeals = (1u << 30) - 1u;
	Hero.Below.AtlasSealsHigh = 0;
	GloamBelow::Repair(Hero);
	TestEqual(TEXT("The first thirty seals survive migration"), GloamAtlas::ClearedCount(Hero.Below.Seals()), 30);
	TestFalse(TEXT("An old save has no unearned seals"), GloamAtlas::Cleared(Hero.Below.Seals(), EGloamBiome::SunkenThrone));
	Hero.Below.AtlasSeals = ~0u;
	Hero.Below.AtlasSealsHigh = 15;
	Hero.Below.AtlasSealsOuter = 0;
	GloamBelow::Repair(Hero);
	TestTrue(TEXT("All 36 earlier stamps survive and no new stamp is invented"), Hero.Below.Seals() == FGloamBiomeMask::FirstN(36));
	Hero.Below.SetSeals(GloamAtlas::Seal(EGloamBiome::SwordGarden) | GloamAtlas::Seal(EGloamBiome::WorldAnchor));
	GloamBelow::Repair(Hero);
	TestTrue(TEXT("Both ends of the third word survive without aliasing the first"), Hero.Below.Seals() == FGloamBiomeMask(0, 129));
	Hero.Below.SetSeals(FGloamBiomeMask::Full());
	GloamBelow::Repair(Hero);
	TestTrue(TEXT("Invalid high bits are stripped"), Hero.Below.Seals() == GloamAtlas::All);
	TestEqual(TEXT("Bounded history"), Hero.Below.AtlasRoute.Num(), TopStretch);
	TestTrue(TEXT("Corrupt pins are removed"), Hero.Below.AtlasRoute[0] == 0 && Hero.Below.AtlasRoute[Booked] == 0);

	// Recreate complete earlier charts, including their old one-based destination
	// pins. A returning player should discover the remaining ports on this circuit.
	for (const int32 Previous : { 30, 36 })
	{
		FGloamHeroSave Returning = NewHero(77341 + Previous);
		TArray<EGloamBiome> Pinned = BossRegions(Returning, RegionsFrom - 1);
		for (int32 Id = Previous - 1; Id >= 0; --Id) { Pinned.AddUnique(static_cast<EGloamBiome>(Id)); }
		if (Pinned.Num() != Previous) { AddError(TEXT("Bad legacy route fixture")); return false; }
		for (int32 At = 1; At <= Previous; ++At)
		{
			Roll(Returning, At, 3);
			if (Returning.Chart.Offers.IsEmpty() || !Take(Returning, Returning.Chart.Offers[0]))
			{
				AddError(TEXT("Missing road on an earlier chart"));
				return false;
			}
			if (At >= RegionsFrom)
			{
				Returning.Below.AtlasRoute[At - 1] = static_cast<uint8>(1 + GloamIndex(Pinned[At - 1]));
			}
			Returning.CurrentFloor = Returning.DeepestFloor = LastFloorOf(At);
		}
		Returning.Below.SetSeals(FGloamBiomeMask::FirstN(Previous));
		GloamBelow::Repair(Returning);
		TestTrue(TEXT("All earlier destinations survive loading"), BossRegions(Returning, Previous) == Pinned);
		for (int32 At = Previous + 1; At <= Count; ++At)
		{
			const int32 Last = LastFloorOf(At);
			Roll(Returning, At, 3);
			for (const EGloamRoad Offer : Returning.Chart.Offers)
			{
				TestFalse(TEXT("Only unvisited ports are offered after upgrading"), GloamAtlas::Cleared(Returning.Below.Seals(), BiomeOf(Returning, Last, Offer)));
			}
			if (Returning.Chart.Offers.IsEmpty() || !Take(Returning, Returning.Chart.Offers.Last()))
			{
				AddError(TEXT("Could not continue the upgraded chart"));
				return false;
			}
			Returning.CurrentFloor = Returning.DeepestFloor = Last;
			const FReward Paid = BossFelled(Returning, Last, GloamOmens::BossOf(Returning, Last), 3);
			TestEqual(TEXT("Every new port grants its own seal"), Paid.AtlasSeals, At);
			if (At == Count) { TestEqual(TEXT("Final supplies on a continued chart"), Paid.AtlasStock, 3); }
			GloamBelow::Repair(Returning);
		}
		TestTrue(TEXT("Earlier pins still resolve after the road log rolls over"), BossRegions(Returning, Previous) == Pinned);
		TestTrue(TEXT("A returning hero can seal the whole expanded atlas"), Returning.Below.Seals() == GloamAtlas::All);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAtlasFloorsTest, "Gloamdelve.Atlas.FloorsAndConditions", GloamAtlasTestsLocal::Flags)
bool FGloamAtlasFloorsTest::RunTest(const FString& Parameters)
{
	using namespace GloamAtlasTestsLocal;
	TSet<FName> States;
	TSet<FName> Vigils;
	TSet<FName> Lamps;
	TSet<EGloamMote> Flecks;
	TSet<int32> ShapePairs;
	TestEqual(TEXT("Seventy-two distinct stretches make one circuit"), GloamChart::LastFloorOf(Count), 360);
	TestTrue(TEXT("The first circuit ends at floor 360"), GloamChart::StepOf(360) == 5 && GloamChart::StretchOf(360) == Count);
	TestTrue(TEXT("A new circuit opens at 361"), GloamChart::StepOf(361) == 1 && GloamChart::StretchOf(361) == Count + 1);
	TestTrue(TEXT("The 64th seal uses the top bit of the first word"), GloamAtlas::Seal(EGloamBiome::DyeWorks) == FGloamBiomeMask(1ull << 63, 0));
	TestTrue(TEXT("The 65th seal starts the second word"), GloamAtlas::Seal(EGloamBiome::SwordGarden) == FGloamBiomeMask(0, 1));
	TestTrue(TEXT("The 72nd seal never aliases an earlier harbour"), GloamAtlas::Seal(EGloamBiome::WorldAnchor) == FGloamBiomeMask(0, 128));
	TestTrue(TEXT("The harbour sea never overlaps a region"), (GloamFish::Sea & GloamAtlas::All) == 0ull);
	TestTrue(TEXT("Unspecified regions cannot grant a seal"), GloamAtlas::Seal(EGloamBiome::Count) == 0ull);
	for (int32 Region = 0; Region < Count; ++Region)
	{
		const EGloamBiome Biome = static_cast<EGloamBiome>(Region);
		const auto Local = GloamConditions::In(Biome);
		const FGloamBiomeMask Own = GloamAtlas::Seal(Biome);
		TestEqual(TEXT("An individual seal is one bit"), GloamAtlas::ClearedCount(Own), 1);
		TestTrue(TEXT("Every high bit has its own habitat"), (GloamAtlas::Mask(Biome) & Own) == Own);
		GloamFish::FPlace Water;
		Water.Biome = Biome;
		Water.bHarbour = false;
		TestTrue(TEXT("Fishing in the deep regions retains all bits"), GloamFish::RegionBit(Water) == GloamAtlas::Mask(Biome));
		for (int32 Id = 0; Id < Count; ++Id)
		{
			const EGloamBiome Other = static_cast<EGloamBiome>(Id);
			if (GloamAtlas::Belongs(Biome, Other) != GloamAtlas::Cleared(GloamAtlas::Extend(GloamAtlas::Seal(Other)), Biome))
			{
				AddError(TEXT("Creature habitats and physical regions disagree"));
				return false;
			}
		}
		TestEqual(TEXT("Three conditions per region"), Local.Num(), GloamConditions::EachRegion);
		TestTrue(TEXT("The field book knows the region"), GloamFieldBook::Find(GloamFieldBook::IdOf(Biome)) != nullptr);
		TestTrue(TEXT("Regional parts go both ways"), GloamParts::BiomeOf(GloamParts::OfRegion(Biome)) == Biome);
		FGloamFloorInfo Info;
		Info.Biome = Biome;
		Info.Floor = 36;
		const GloamAtlas::FLand* Land = GloamAtlas::Find(Biome);
		if (Land)
		{
			TestTrue(TEXT("The palette and habitat belong to this land"), Land->Biome == Biome && GloamAtlas::ClearedCount(GloamAtlas::Mask(Biome)) == 3);
			TestTrue(TEXT("Distinct floor silhouettes"), Land->First != Land->Second);
			ShapePairs.Add(GloamIndex(Land->First) * GloamCount<EGloamShape5>() + GloamIndex(Land->Second));
			Vigils.Add(GloamAtlas::Landmark(Biome));
			Lamps.Add(GloamAtlas::Sconce(Biome));
			Flecks.Add(GloamAtlas::Drift(Biome));
			const EGloamHazard Early = AGloamHazards::KindFor(Biome, Info);
			Info.Floor = 39;
			const EGloamHazard Late = AGloamHazards::KindFor(Biome, Info);
			TestTrue(TEXT("Two hazard families, without unplanned blocking cells"), Early != Late && Early != EGloamHazard::Coil && Late != EGloamHazard::Coil);
		}
		for (const GloamConditions::FRow* Row : Local)
		{
			TestTrue(TEXT("Conditions can be saved by name"), GloamConditions::Find(Row->Id) == Row && !Row->Name.IsEmpty() && !Row->Line.IsEmpty() && !Row->Under.IsEmpty());
			TestTrue(TEXT("A physical rule exists"), GloamConditions::Of(Row->Rule).Rule == Row->Rule);
			States.Add(Row->Id);
			if (!Land) { continue; }
			for (const GloamConditions::FTaste& Foe : Row->Foes)
			{
				TestTrue(*Row->Id.ToString(), (GloamRules::Foe(Foe.Kind).BiomeMask & GloamAtlas::Seal(Biome)) != 0u);
			}
			Info.Seed = 9973 * States.Num();
			Info.Style = GloamHatches::StyleOf(Info.Floor, Info.Seed);
			Info.Way.Condition = Row->Id;
			FGloamLayout Layout = GloamLayouts::Make(Info.Seed, Info.Style, Info.Floor, Biome);
			const FString Bad = GloamLayouts::Check(Layout);
			if (!Bad.IsEmpty()) { AddError(Row->Id.ToString() + TEXT("  ") + Bad); }
			Info.Width = Layout.Width;
			Info.Height = Layout.Height;
			FGloamLayout Repeat = Layout;
			GloamFloorPlans::Shape(Layout, Info, 1);
			GloamFloorPlans::Shape(Repeat, Info, 1);
			TestTrue(TEXT("The condition is applied reproducibly"), Layout.Ways.Condition == Row->Id && Layout.Ways.Soak == Repeat.Ways.Soak
				&& Layout.Ways.Spots == Repeat.Ways.Spots && Layout.Cells == Repeat.Cells && Layout.ChestCells == Repeat.ChestCells);
		}
	}
	TestEqual(TEXT("All region conditions have distinct save names"), States.Num(), Count * GloamConditions::EachRegion);
	TestEqual(TEXT("One landmark per new region"), Vigils.Num(), GloamAtlas::NewRegions);
	TestEqual(TEXT("Every land favours a different combination of floor plans"), ShapePairs.Num(), GloamAtlas::NewRegions);
	TestEqual(TEXT("Each land has a distinct sculpted light"), Lamps.Num(), GloamAtlas::NewRegions);
	TestTrue(TEXT("Each lamp and statue has a mesh name"), !Lamps.Contains(FName()) && !Vigils.Contains(FName()));
	TestTrue(TEXT("The animation around a lantern varies with its region"), Flecks.Num() >= 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAtlasVigilTest, "Gloamdelve.Atlas.OptionalVigils", GloamAtlasTestsLocal::Flags)
bool FGloamAtlasVigilTest::RunTest(const FString& Parameters)
{
	using namespace GloamVigils;
	TSet<EMotion> Motions;
	for (int32 Seed = 1; Seed <= 128; ++Seed)
	{
		const EMotion Pattern = Motion(Seed);
		Motions.Add(Pattern);
		const EMotion Legacy = static_cast<EMotion>(HashCombine(static_cast<uint32>(Seed), 0x4C414D50u) % 3u);
		TestTrue(TEXT("Old saves keep their path"), SavedMotion(Pattern, 0) == Legacy);
		TestTrue(TEXT("Unknown paths use the old route"), SavedMotion(Pattern, 10000) == Legacy);
		TestTrue(TEXT("A new path persists independently of its replacement seed"), SavedMotion(Motion(Seed + 1), static_cast<int32>(Pattern) + 1) == Pattern);
		float Held = 0.f;
		int32 Waves = 0;
		FVector Earlier = Circle(Pattern, Held).Offset;
		// Fixed steps include a two-second exit to heal. Neither a save nor an exit
		// may call in the first wave again, or push a moving circle out of reach.
		for (int32 Frame = 0; Frame < 120 && Held < Duration; ++Frame)
		{
			const bool bInside = Frame < 35 || Frame >= 55;
			const float Now = Advance(Held, 0.1f, bInside);
			if (!bInside && Held != Now) { AddError(TEXT("Time kept advancing outside the light")); return false; }
			const FCircle Area = Circle(Pattern, Now);
			const double Outer = Area.Offset.Size2D() + Area.Radius;
			if (Area.GoldRadius() < 130.f || Area.GoldRadius() >= Area.Radius || Outer > 1.5 * GloamConst::CellSize || FVector::Dist2D(Earlier, Area.Offset) > GloamFair::WalkSpeed * 0.1)
			{
				AddError(TEXT("Ring escaped the reserved square or moved faster than a walk"));
				return false;
			}
			Earlier = Area.Offset;
			Held = Now;
			Waves += WavesDue(Held) > Waves ? 1 : 0;
		}
		TestEqual(TEXT("The vigil finishes after returning"), Held, Duration);
		TestEqual(TEXT("Two waves in each motion"), Waves, 2);
		TestEqual(TEXT("A finished vigil stays finished"), Advance(Held, 1.f, true), Duration);
	}
	TestEqual(TEXT("Every motion occurs"), Motions.Num(), static_cast<int32>(EMotion::Count));
	TestEqual(TEXT("An old save has the original award"), Stock(0.f), Materials);
	TestEqual(TEXT("Leaving the gold early keeps the base reward"), Stock(BonusTime - 0.01f), Materials);
	TestEqual(TEXT("Five seconds of precise movement earns a bonus"), Stock(BonusTime), Materials + 1);
	TestEqual(TEXT("An extra long hold cannot duplicate the reward"), Stock(200.f), Materials + 1);
	TestEqual(TEXT("A reopened vigil cannot have banked more than elapsed time"), Credit(3.f, 100.f), 3.f);
	TestEqual(TEXT("Malformed negative credit is discarded"), Credit(1.f, -5.f), 0.f);

	FGloamFloorInfo Bay;
	Bay.Width = 5;
	Bay.Height = 5;
	const FIntPoint Middle(2, 2);
	TestEqual(TEXT("Dry vigil sits just above the floor"), RingHeight(Bay, Middle), 12.f);
	Bay.Below.Water.Init(EGloamWater::Dry, 25);
	Bay.Below.Water[0] = EGloamWater::Deep;
	TestEqual(TEXT("Distant water cannot move a ring"), RingHeight(Bay, Middle), 12.f);
	for (int32 Cell = 0; Cell < 9; ++Cell)
	{
		const int32 At = Bay.ToIndex(Middle + FIntPoint(Cell % 3 - 1, Cell / 3 - 1));
		Bay.Below.Water[At] = EGloamWater::Knee;
		TestTrue(TEXT("Knee water leaves the full area readable"), RingHeight(Bay, Middle) > GloamWaters::HeightOf(EGloamLie::Knee));
		Bay.Below.Water[At] = EGloamWater::Deep;
		TestTrue(TEXT("A machine raising the tide cannot hide the ring"), RingHeight(Bay, Middle) > GloamWaters::HeightOf(EGloamLie::Deep));
		Bay.Below.Water[At] = EGloamWater::Ankle;
		TestEqual(TEXT("Draining the bay lowers the indicator"), RingHeight(Bay, Middle), 12.f);
	}

	int32 Fitted = 0;
	constexpr int32 Across = GloamAtlas::NewRegions * 3;
	for (int32 Id = 0; Id < Across; ++Id)
	{
		const EGloamBiome Biome = static_cast<EGloamBiome>(GloamAtlas::OldRegions + Id % GloamAtlas::NewRegions);
		const int32 Seed = 5279 * (Id + 1);
		const FGloamLayout Layout = GloamLayouts::Make(Seed, GloamHatches::StyleOf(38, Seed), 38, Biome);
		TSet<FIntPoint> Taken;
		Taken.Append(Layout.HazardCells);
		Taken.Append(Layout.ChestCells);
		Taken.Append(Layout.LampCells);
		Taken.Add(Layout.ShrineCell);
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
		{
			const FSite Site = Fit(Layout, Room, Taken);
			if (!Site.Found()) { continue; }
			++Fitted;
			const FSite Again = Fit(Layout, Room, Taken, Site.Centre);
			TestTrue(TEXT("The saved seat gives back the same entry points"), Again.Found() && Again.Edges == Site.Edges);
			for (int32 Side = 0; Side < 9; ++Side)
			{
				const FIntPoint Cell = Site.Centre + FIntPoint(Side % 3 - 1, Side / 3 - 1);
				TestTrue(TEXT("The entire lit square fits on clear floor"), Layout.IsOpen(Cell) && !Taken.Contains(Cell) && Layout.Levels.IsSame(Site.Centre, Cell));
				TestTrue(TEXT("No hazard or level entrance inside or alongside a moving ring"),
					!GloamWaters::NearHazard(Layout, Cell) && !Layout.Levels.IsMouth(Cell, 1) &&
					!Layout.Ways.Hatches.Contains(Cell) && !Layout.Ways.Kept.Contains(Cell));
			}
			Taken.Add(Site.Centre);
			TestFalse(TEXT("No room for a second beacon on that cell"), Fit(Layout, Room, Taken, Site.Centre).Found());
			break;
		}
	}
	AddInfo(FString::Printf(TEXT("%d of %d third-floor layouts have clear sites before other optional events"), Fitted, Across));
	TestTrue(TEXT("Most layouts have an optional site"), Fitted > Across / 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAtlasControllerTest, "Gloamdelve.Atlas.Controller", GloamAtlasTestsLocal::Flags)
bool FGloamAtlasControllerTest::RunTest(const FString& Parameters)
{
	using namespace GloamAtlasGrid;
	const auto Key = [](const FKey& Which) { return GloamNav::KeyFor(Which, false); };
	TestTrue(TEXT("Open the atlas from the chart"), Key(EKeys::Gamepad_LeftShoulder) == EGloamKey::Prev && Key(EKeys::Q) == EGloamKey::Prev);
	TestTrue(TEXT("Turn to the second page"), Key(EKeys::Gamepad_FaceButton_Top) == EGloamKey::Mark && Key(EKeys::F) == EGloamKey::Mark);
	TestTrue(TEXT("Toggle field notes"), Key(EKeys::Gamepad_FaceButton_Left) == EGloamKey::Act && Key(EKeys::X) == EGloamKey::Act);
	TestTrue(TEXT("Find the next empty seal"), Key(EKeys::Gamepad_RightShoulder) == EGloamKey::Next && Key(EKeys::E) == EGloamKey::Next);
	TestTrue(TEXT("Face buttons show or leave the road"), Key(EKeys::Gamepad_FaceButton_Bottom) == EGloamKey::Accept && Key(EKeys::Gamepad_FaceButton_Right) == EGloamKey::Back);
	TestTrue(TEXT("All four D-pad directions"), Key(EKeys::Gamepad_DPad_Right) == EGloamKey::Right && Key(EKeys::Gamepad_DPad_Up) == EGloamKey::Up
		&& Key(EKeys::Gamepad_DPad_Left) == EGloamKey::Left && Key(EKeys::Gamepad_DPad_Down) == EGloamKey::Down);
	for (int32 Start = 0; Start < Regions; ++Start)
	{
		int32 At = Start;
		const int32 OtherPage = TurnPage(Start);
		TestTrue(TEXT("Both charts retain the same cell without losing focus"),
			OtherPage % PerPage == Start % PerPage && Page(OtherPage) != Page(Start) && TurnPage(OtherPage) == Start);
		FGloamBiomeMask Seen = 0u;
		for (int32 Row = 0; Row < Down; ++Row)
		{
			for (int32 Column = 0; Column < Across; ++Column)
			{
				Seen |= GloamAtlas::Seal(static_cast<EGloamBiome>(At));
				At = Step(At, 1, 0);
			}
			At = Step(At, 0, 1);
		}
		TestTrue(TEXT("A full trip sees each region and returns to the start"), Seen == GloamAtlas::All && At == Start);
		TestTrue(TEXT("A closed collection never loops endlessly"), NextMissing(Start, Seen) == Start);
		TestTrue(TEXT("Movement is reversible even in a corner"), Step(Step(Start, -1, 0), 1, 0) == Start && Step(Step(Start, 0, -1), 0, 1) == Start);
		for (int32 Missing = 0; Missing < Regions; ++Missing)
		{
			const FGloamBiomeMask OneLeft = GloamAtlas::All ^ GloamAtlas::Seal(static_cast<EGloamBiome>(Missing));
			if (NextMissing(Start, OneLeft) != Missing) { AddError(TEXT("RB skipped the final empty seal")); return false; }
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAtlasCargoTest, "Gloamdelve.Atlas.CompanionCargo", GloamAtlasTestsLocal::Flags)
bool FGloamAtlasCargoTest::RunTest(const FString& Parameters)
{
	using namespace GloamAtlasTestsLocal;
	using namespace GloamJobs;
	FGloamHeroSave Hero = NewHero(13817);
	Hero.DeepestFloor = Count * 5;
	Hero.With = EGloamCompanion::Wenna;
	Hero.Companions.FindOrAdd(EGloamCompanion::Biscuit).bKnown = true;
	FWho Scout;
	Scout.Who = EGloamCompanion::Biscuit;
	const auto Depart = [&Hero, &Scout](FGloamBiomeMask Seals, int32 Seed)
	{
		Hero.Below.SetSeals(Seals);
		Hero.Company.Jobs.Reset();
		FGloamJobOffer& Offer = Hero.Company.Offers.AddDefaulted_GetRef();
		Offer.Row = TEXT("Stones");
		Offer.Seed = Seed;
		return GloamJobs::Send(Hero, 0, Scout);
	};
	// A sparse or migrated map can have a single seal in either word. Every location must pay its own part.
	for (int32 I = 0; I < Count; ++I)
	{
		const EGloamBiome Here = static_cast<EGloamBiome>(I);
		if (!Depart(GloamAtlas::Seal(Here), I + 1)) { AddError(TEXT("Could not send Biscuit")); return false; }
		const FGloamJobRun& Run = Hero.Company.Jobs[0];
		const FPay Pay = PayOf(Hero, Run);
		const GloamJobs::FRow* Job = GloamJobs::Row(Run.Row);
		const EGloamPart LocalPart = GloamParts::OfRegion(Here);
		if (!Job || !GloamJobs::Promise(*Job, Hero, Run.Seed).ToString().Contains(GloamParts::Name(LocalPart).ToString()) ||
			Run.RegionalCargo != I + 1 || Run.BiscuitCargo != I + 1 || Pay.Parts.Num() != 2 || Pay.Parts.FindRef(LocalPart) < 3)
		{
			AddError(FString::Printf(TEXT("Bad cargo for seal %d"), I + 1));
			return false;
		}
	}
	// Write an actual tagged legacy archive omitting both new properties, then read it with today's struct.
	struct FBeforeAtlas final : FObjectAndNameAsStringProxyArchive
	{
		explicit FBeforeAtlas(FArchive& Under) : FObjectAndNameAsStringProxyArchive(Under, false) {}
		virtual bool ShouldSkipProperty(const FProperty* Prop) const override
		{
			if (Prop && (Prop->GetFName() == GET_MEMBER_NAME_CHECKED(FGloamJobRun, RegionalCargo) ||
				Prop->GetFName() == GET_MEMBER_NAME_CHECKED(FGloamJobRun, BiscuitCargo))) { return true; }
			return FObjectAndNameAsStringProxyArchive::ShouldSkipProperty(Prop);
		}
	};
	const auto Reload = [](FGloamJobRun Original, FGloamJobRun& Loaded, bool bOld)
	{
		TArray<uint8> Bytes;
		{
			FMemoryWriter Plain(Bytes, true);
			FBeforeAtlas Old(Plain);
			FObjectAndNameAsStringProxyArchive Now(Plain, false);
			FArchive& Writer = bOld ? static_cast<FArchive&>(Old) : static_cast<FArchive&>(Now);
			FGloamJobRun::StaticStruct()->SerializeTaggedProperties(Writer, reinterpret_cast<uint8*>(&Original), FGloamJobRun::StaticStruct(), nullptr);
			if (Writer.IsError()) { return false; }
		}
		FMemoryReader Plain(Bytes, true);
		FObjectAndNameAsStringProxyArchive Reader(Plain, false);
		FGloamJobRun::StaticStruct()->SerializeTaggedProperties(Reader, reinterpret_cast<uint8*>(&Loaded), FGloamJobRun::StaticStruct(), nullptr);
		return !Reader.IsError() && !Plain.IsError();
	};
	FGloamJobRun Original = Hero.Company.Jobs[0];
	Original.Floors = 0;
	const FPay Start = PayOf(Hero, Original);
	Hero.Below.SetSeals(GloamAtlas::All);
	FGloamJobRun Now;
	if (!TestTrue(TEXT("Reload today's job"), Reload(Original, Now, false))) { return false; }
	TestTrue(TEXT("Seals won afterwards leave both destination rolls unchanged"),
		Now.RegionalCargo == Count && Now.BiscuitCargo == Count && PayOf(Hero, Now).Parts.OrderIndependentCompareEqual(Start.Parts));
	FGloamJobRun Old;
	if (!TestTrue(TEXT("Read a job with no cargo properties"), Reload(Original, Old, true))) { return false; }
	TestTrue(TEXT("An older save retains its job, outcome and original dice"), Old.Row == Original.Row && Old.End == Original.End &&
		Old.Seed == Original.Seed && Old.Level == Original.Level && !Old.RegionalCargo && !Old.BiscuitCargo);
	const FPay Legacy = PayOf(Hero, Old);
	for (const auto& Drop : Legacy.Parts)
	{
		if (GloamParts::GroupOf(Drop.Key) == GloamParts::EGroup::Region)
		{
			TestTrue(TEXT("Legacy run keeps its first-seven reward"), GloamIndex(GloamParts::BiomeOf(Drop.Key)) < 7);
		}
		else { TestEqual(TEXT("Unrelated dice were untouched"), Start.Parts.FindRef(Drop.Key), Drop.Value); }
	}
	Old.RegionalCargo = Old.BiscuitCargo = 255;
	Hero.Company.Jobs[0] = Old;
	GloamJobs::Repair(Hero);
	if (Hero.Company.Jobs.Num() != 1) { AddError(TEXT("Repair discarded the returning job")); return false; }
	const FGloamJobRun& Fixed = Hero.Company.Jobs[0];
	TestTrue(TEXT("A broken destination falls back to legacy roll"), !Fixed.RegionalCargo && !Fixed.BiscuitCargo &&
		PayOf(Hero, Fixed).Parts.OrderIndependentCompareEqual(Legacy.Parts));
	if (!Depart(0u, Original.Seed)) { AddError(TEXT("Could not send a companion before the first seal")); return false; }
	Hero.Company.Jobs[0].Floors = 0;
	TestTrue(TEXT("First jobs without any seals keep their familiar materials"),
		PayOf(Hero, Hero.Company.Jobs[0]).Parts.OrderIndependentCompareEqual(Legacy.Parts));
	TSet<uint8> Main;
	TSet<uint8> Extra;
	for (int32 I = 1; I <= 1600; ++I)
	{
		if (!Depart(GloamAtlas::All, I)) { AddError(TEXT("Failed to send another job")); return false; }
		Main.Add(Hero.Company.Jobs[0].RegionalCargo);
		Extra.Add(Hero.Company.Jobs[0].BiscuitCargo);
	}
	TestTrue(TEXT("Every seal is in both reward pools"), Main.Num() == Count && Extra.Num() == Count && !Main.Contains(0) && !Extra.Contains(0));
	return true;
}

#endif
