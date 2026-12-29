// Three halls for every boss: their shapes, what stands in them, and what a state of the region adds. No map and no content.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "GloamFlowGrid.h"
#include "GloamLayout.h"
#include "GloamRules.h"
#include "GloamSetPieces.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamConditions.h"
#include "World/GloamArenas.h"
#include "World/GloamFloorPlan.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamArenasTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 Seeds = 24;

	TArray<EGloamFoeKind> Bosses()
	{
		TArray<EGloamFoeKind> Out;
		for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index) { if (GloamRules::Foe(static_cast<EGloamFoeKind>(Index)).bBoss) { Out.Add(static_cast<EGloamFoeKind>(Index)); } }
		return Out;
	}

	int32 SeedOf(int32 Index) { return 7919 * (Index + 1) + 13; }
	int32 FloorOf(int32 Index) { return Index % 2 == 0 ? 10 : 40; }          // small halls and large ones

	FGloamLayout HallFor(EGloamFoeKind Boss, int32 Hall, int32 Index, EGloamBiome Biome = EGloamBiome::DrownedHalls)
	{
		return GloamLayouts::Make(SeedOf(Index), EGloamFloorStyle::Arena, FloorOf(Index), Biome, Boss, 0, Hall);
	}

	FGloamFloorInfo InfoOf(const FGloamLayout& Layout, EGloamFoeKind Boss, int32 Hall, EGloamBiome Biome)
	{
		FGloamFloorInfo Info;
		Info.Floor = Layout.Floor;
		Info.Seed = Layout.Seed;
		Info.Style = Layout.Style;
		Info.bBossFloor = true;
		Info.BossKind = Boss;
		Info.Biome = Biome;
		Info.Below.Arena = Hall;
		Info.Width = Layout.Width;
		Info.Height = Layout.Height;
		Info.Cells = Layout.Cells;
		Info.Start = Layout.Start;
		Info.Exit = Layout.Exit;
		return Info;
	}

	FString Where(EGloamFoeKind Boss, int32 Hall, int32 Index) { return FString::Printf(TEXT("boss %d, hall %d, seed %d"), GloamIndex(Boss), Hall, SeedOf(Index)); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArenasShapeTest, "Gloamdelve.Arenas.Shapes", GloamArenasTestsLocal::Flags)
bool FGloamArenasShapeTest::RunTest(const FString& Parameters)
{
	using namespace GloamArenasTestsLocal;
	TestEqual(TEXT("ninety-six bosses"), Bosses().Num(), 96);
	for (const int32 Reach : { 5, 6 })
	{
		TArray<TArray<FIntPoint>> Known;
		for (const EGloamFoeKind Boss : Bosses())
		{
			for (int32 Hall = 1; Hall < GloamArenas::HallsEach; ++Hall)
			{
				TArray<FIntPoint> Cells;
				for (int32 Y = -Reach - 3; Y <= Reach + 3; ++Y)
				{
					for (int32 X = -Reach - 3; X <= Reach + 3; ++X)
					{
						const FIntPoint C(X, Y);
						const bool bHeld = GloamArenas::Holds(Boss, Hall, C, Reach);
						if (bHeld) { Cells.Add(C); }
						if (GloamArenas::IsCore(C, Reach) && !bHeld) { AddError(FString::Printf(TEXT("boss %d, hall %d lacks a piece of the floor every hall has"), GloamIndex(Boss), Hall)); }
						if (bHeld && (X > Reach || X < -Reach - 2 || FMath::Abs(Y) > Reach + 2)) { AddError(TEXT("a hall is larger than its place")); }
					}
				}
				for (const FIntPoint& C : Cells)
				{
					bool bWide = false;
					for (int32 Corner = 0; Corner < 9 && !bWide; ++Corner)
					{
						bWide = true;
						for (int32 Part = 0; Part < 9; ++Part) { bWide &= Cells.Contains(C - FIntPoint(Corner % 3, Corner / 3) + FIntPoint(Part % 3, Part / 3)); }
					}
					if (!bWide) { AddError(FString::Printf(TEXT("boss %d, hall %d is narrow at %d, %d"), GloamIndex(Boss), Hall, C.X, C.Y)); }
				}
				TestFalse(FString::Printf(TEXT("boss %d, hall %d is a shape of its own"), GloamIndex(Boss), Hall), Known.Contains(Cells));
				Known.Add(MoveTemp(Cells));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArenasFloorTest, "Gloamdelve.Arenas.Floors", GloamArenasTestsLocal::Flags)
bool FGloamArenasFloorTest::RunTest(const FString& Parameters)
{
	using namespace GloamArenasTestsLocal;
	for (const EGloamFoeKind Boss : Bosses())
	{
		for (int32 Index = 0; Index < Seeds; ++Index)
		{
			const FGloamLayout Old = GloamLayouts::Make(SeedOf(Index), EGloamFloorStyle::Arena, FloorOf(Index), EGloamBiome::DrownedHalls, Boss);
			for (int32 Hall = 0; Hall < GloamArenas::HallsEach; ++Hall)
			{
				const FGloamLayout Layout = HallFor(Boss, Hall, Index);
				if (Layout.bPlain) { AddError(Where(Boss, Hall, Index) + TEXT(": no plan passed")); continue; }
				const FString Bad = GloamLayouts::Check(Layout);
				if (!Bad.IsEmpty()) { AddError(Where(Boss, Hall, Index) + TEXT(": ") + Bad); }
				if (Hall == 0 && Layout.Cells != Old.Cells) { AddError(Where(Boss, Hall, Index) + TEXT(": the first hall has changed")); }
				if (Layout.Cells != HallFor(Boss, Hall, Index).Cells) { AddError(Where(Boss, Hall, Index) + TEXT(": two plans from one number")); }
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArenasFurnitureTest, "Gloamdelve.Arenas.Furniture", GloamArenasTestsLocal::Flags)
bool FGloamArenasFurnitureTest::RunTest(const FString& Parameters)
{
	using namespace GloamArenasTestsLocal;
	for (const EGloamFoeKind Boss : Bosses())
	{
		for (int32 Hall = 1; Hall < GloamArenas::HallsEach; ++Hall)
		{
			for (int32 Index = 0; Index < Seeds; ++Index)
			{
				const FGloamLayout Layout = HallFor(Boss, Hall, Index);
				if (Layout.bPlain) { continue; }                                     // the test of the floors says so
				const FGloamFloorInfo Info = InfoOf(Layout, Boss, Hall, EGloamBiome::DrownedHalls);
				const FGloamLayout Open = GloamLayouts::OpenAll(Layout, true);
				FGloamFlowGrid Grid;
				Grid.Load(Info);
				FRandomStream Dice(SeedOf(Index));
				TSet<FIntPoint> Taken = { Layout.Start, Layout.Exit, Layout.BossCell };
				Taken.Append(Layout.ChestCells);
				TSet<FIntPoint> Keep;
				GloamSetPieces::FScene Scene{ Open, Info, EGloamBiome::DrownedHalls, Dice, Grid, Taken, Keep };
				FGloamSetPlan Plan;
				GloamSetPieces::DressArena(Scene, Boss, Plan);
				const FString Here = Where(Boss, Hall, Index);
				if (!Grid.IsWhole(Info.Start)) { AddError(Here + TEXT(": the furniture cuts the floor")); }
				const FVector Heart = Info.CellToWorld(Layout.BossCell);
				const FVector Gate = Info.CellToWorld(Layout.GateInside);
				const double Least = FVector::Dist2D(Gate, Heart) - 301.0;
				Grid.FlowFrom(Info.Start);
				int32 Spots = 0;
				int32 Solids = 0;
				TSet<int32> Driven;
				for (const FGloamSetThing& Thing : Plan.Things)
				{
					if (!Info.IsOpen(Info.WorldToCell(Thing.At))) { AddError(Here + TEXT(": a thing in the wall")); }
					if (!Thing.bSolid) { continue; }
					++Solids;
					if (FVector::Dist2D(Thing.At, Heart) < Least) { AddError(Here + TEXT(": a thing stands where he fights")); }
				}
				for (const FGloamWork& Work : Plan.Works)
				{
					if (!Info.IsOpen(Info.WorldToCell(Work.At))) { AddError(Here + TEXT(": a work in the wall")); }
					if (Work.Kind == EGloamWork::ArenaSpot) { ++Spots; if (Work.Reach > GloamArenas::SpotMost) { AddError(Here + TEXT(": a mark that is too wide")); } continue; }
					if (Work.Kind == EGloamWork::Vent || Work.Kind == EGloamWork::Chandelier) { continue; }
					++Solids;
					if (FVector::Dist2D(Work.At, Heart) < Least) { AddError(Here + TEXT(": a work stands where he fights")); }
					if (!GloamSetPieces::IsUsed(Work.Kind)) { continue; }
					Driven.Add(Work.Group);
					bool bNear = false;
					for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) }) { bNear |= Grid.StepsAt(Info.WorldToCell(Work.At) + Way) != MAX_int32; }
					if (!bNear) { AddError(Here + TEXT(": nobody comes to a lever")); }
				}
				if (Spots < 5) { AddError(FString::Printf(TEXT("%s: only %d marked places"), *Here, Spots)); }
				if (Solids < 4) { AddError(FString::Printf(TEXT("%s: only %d things"), *Here, Solids)); }
				if (!Grid.IsLineClear(Gate, Heart)) { AddError(Here + TEXT(": something stands between the gate and him")); }
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArenasFairTest, "Gloamdelve.Arenas.Fair", GloamArenasTestsLocal::Flags)
bool FGloamArenasFairTest::RunTest(const FString& Parameters)
{
	using namespace GloamFair;
	TestTrue(TEXT("a marked place can be left"), Needs(OutOfCircle(GloamArenas::SpotMost)) <= GloamArenas::SpotWarn);
	TestTrue(TEXT("a chandelier he lets fall can be left"), Needs(OutOfCircle(240.f)) <= 0.75f + GloamArenas::DropMore);
	TestTrue(TEXT("a barrel he sets off can be left"), Needs(OutOfCircle(230.f)) <= 0.5f + GloamArenas::FuseMore);
	TestEqual(TEXT("without a floor the clock runs as always"), GloamArenas::SpotPace(nullptr), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArenasStatesTest, "Gloamdelve.Arenas.States", GloamArenasTestsLocal::Flags)
bool FGloamArenasStatesTest::RunTest(const FString& Parameters)
{
	using namespace GloamArenasTestsLocal;
	using ERule = GloamConditions::ERule;
	const TArray<EGloamFoeKind> All = Bosses();
	for (const GloamConditions::FRow& Row : GloamConditions::Rows())
	{
		int32 Laid = 0;
		int32 Halls = 0;
		for (int32 Index = 0; Index < Seeds * 2; ++Index)
		{
			const EGloamFoeKind Boss = All[Index % All.Num()];
			const int32 Hall = (Index / All.Num()) % GloamArenas::HallsEach;
			FGloamLayout Layout = HallFor(Boss, Hall, Index, Row.Biome);
			if (Layout.bPlain) { continue; }
			FGloamFloorInfo Info = InfoOf(Layout, Boss, Hall, Row.Biome);
			Info.Way.Condition = Row.Id;
			GloamFloorPlans::Shape(Layout, Info, 1);
			const int32 Rooms = Layout.Rooms.Num();
			const int32 Secrets = Layout.Secrets.Num();
			FGloamLayout Again = Layout;
			GloamArenas::Lay(Layout, Info);
			GloamArenas::Lay(Again, Info);
			const FString Here = Row.Id.ToString() + TEXT(", ") + Where(Boss, Hall, Index);
			const FString Bad = GloamArenas::CheckLaid(Layout, Info);
			if (!Bad.IsEmpty()) { AddError(Here + TEXT(": ") + Bad); }
			const FGloamFloorPlan& Plan = Layout.Ways;
			if (Plan.Soak != Again.Ways.Soak || Plan.Spots != Again.Ways.Spots || Plan.Kept != Again.Ways.Kept || Layout.Cells != Again.Cells || Layout.ChestCells != Again.ChestCells) { AddError(Here + TEXT(": two plans from one number")); }
			++Halls;
			int32 Soaked = 0;
			for (const EGloamSoak One : Plan.Soak) { Soaked += One != EGloamSoak::None; }
			Laid += Soaked + Plan.Spots.Num() + Plan.Valves.Num() + Plan.Beams.Num() + Plan.Silt.Num() + Plan.Curtains.Num() + Plan.Currents.Num() + (Plan.Crater != INDEX_NONE)
				+ (Layout.Rooms.Num() - Rooms) + FMath::Max(0, Layout.Secrets.Num() - Secrets) + GloamArenas::Buds(Layout, Info).Num() > 0 ? 1 : 0;
		}
		bool bNeedsPlace = false;
		switch (Row.Rule)
		{
		case ERule::LowWater: case ERule::HighWater: case ERule::Silted: case ERule::DyingBack: case ERule::Overgrown: case ERule::Overpressure: case ERule::Leaking:
		case ERule::Singing: case ERule::Milky: case ERule::Turning: case ERule::FallenStar: case ERule::InkFlood: case ERule::Thaw: case ERule::PumpsRunning:
		case ERule::LampsLit: case ERule::LampsOut: case ERule::CrackedBell: case ERule::Mirror: case ERule::InBud: case ERule::Drought: bNeedsPlace = true; break;
		default: break;
		}
		// A hidden room more (Broken) needs rock behind a side room, which a hall does not always have.
		if (bNeedsPlace && Laid < Halls * 9 / 10) { AddError(FString::Printf(TEXT("%s left its mark on only %d of %d halls"), *Row.Id.ToString(), Laid, Halls)); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArenasPickTest, "Gloamdelve.Arenas.Pick", GloamArenasTestsLocal::Flags)
bool FGloamArenasPickTest::RunTest(const FString& Parameters)
{
	using namespace GloamArenasTestsLocal;
	const bool bWasOpen = GloamBelow::IsOpen(GloamBelow::EPart::Arena);
	GloamBelow::Open(GloamBelow::EPart::Arena);
	int32 Count[GloamArenas::HallsEach] = {};
	for (int32 Index = 0; Index < 600; ++Index)
	{
		GloamBelow::FAsk Ask;
		Ask.Floor = 10;
		Ask.Seed = SeedOf(Index);
		const int32 Hall = GloamBelow::Of(Ask).Arena;
		if (Hall < 0 || Hall >= GloamArenas::HallsEach) { AddError(TEXT("a hall that is none")); continue; }
		++Count[Hall];
	}
	for (const int32 One : Count) { TestTrue(TEXT("each hall about a third of the time"), One > 140 && One < 260); }
	TSet<FString> Names;
	for (const EGloamFoeKind Boss : Bosses()) { for (int32 Hall = 0; Hall < GloamArenas::HallsEach; ++Hall) { Names.Add(GloamArenas::Name(Boss, Hall).ToString()); } }
	TestEqual(TEXT("a name for each"), Names.Num(), Bosses().Num() * GloamArenas::HallsEach);
	if (!bWasOpen) { GloamBelow::Shut(GloamBelow::EPart::Arena); }
	return true;
}

#endif
