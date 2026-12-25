// Automation tests for the two floor shapes of round four. They need no world and pass with -nullrhi, whatever Gloam.Trial.Shapes says.
#include "GloamFlowGrid.h"
#include "GloamLayoutShapes4.h"
#include "GloamLevels.h"
#include "GloamSetPieces.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamShapes4TestsLocal
{
	constexpr int32 SeedCount4 = 500;
	constexpr EAutomationTestFlags Flags4 = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const EGloamShape4 Shapes4[] = { EGloamShape4::LongCut, EGloamShape4::Quarter };

	bool SameFloor4(const FGloamLayout& A, const FGloamLayout& B)
	{
		return A.Width == B.Width && A.Height == B.Height && A.Style == B.Style && A.Cells == B.Cells && A.Start == B.Start && A.Exit == B.Exit
			&& A.EventCell == B.EventCell && A.LampCells == B.LampCells && A.Rooms.Num() == B.Rooms.Num() && A.Tries == B.Tries
			&& A.ChestCells == B.ChestCells && A.HazardCells == B.HazardCells && A.ShrineCell == B.ShrineCell && A.Secrets.Num() == B.Secrets.Num();
	}

	FGloamFloorInfo FactsOf4(const FGloamLayout& Layout)
	{
		FGloamFloorInfo Info;
		Info.Floor = Layout.Floor;
		Info.Width = Layout.Width;
		Info.Height = Layout.Height;
		Info.Cells = Layout.Cells;
		Info.Start = Layout.Start;
		Info.Exit = Layout.Exit;
		return Info;
	}

	int32 CountOf4(const FGloamLayout& Layout, EGloamCell Kind)
	{
		int32 Found = 0;
		for (const EGloamCell Cell : Layout.Cells) { Found += Cell == Kind ? 1 : 0; }
		return Found;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamShapes4PromisesTest, "Gloamdelve.World.Shapes4KeepTheirPromises", GloamShapes4TestsLocal::Flags4)
bool FGloamShapes4PromisesTest::RunTest(const FString& Parameters)
{
	using namespace GloamShapes4TestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	for (const EGloamShape4 Shape : Shapes4)
	{
		const GloamShapes4::FForce Force(Shape);
		int32 Plain = 0;
		int32 Extra = 0;
		int32 Secrets = 0;
		int32 Vaults = 0;
		int32 Blocked = 0;
		int32 Loops = 0;
		for (int32 Seed = 1; Seed <= SeedCount4; ++Seed)
		{
			const FGloamLayout Layout = GloamLayouts::Make(Seed * 7331, EGloamFloorStyle::Hive, 1 + Seed % 60);
			const FString Name = FString::Printf(TEXT("%s seed %d floor %d"), GloamShapes4::ShapeName(Shape), Seed * 7331, Layout.Floor);
			const FString Broken = GloamLayouts::Check(Layout);
			if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("%s: %s"), *Name, *Broken)); }
			Plain += Layout.bPlain ? 1 : 0;
			Extra += FMath::Max(0, Layout.Tries - 1);
			Secrets += Layout.Secrets.Num() > 0 ? 1 : 0;
			Vaults += Layout.Vault.IsValid() ? 1 : 0;
			Blocked += CountOf4(Layout, EGloamCell::Blocked);
			Loops += GloamLayouts::CountLoops(Layout);
			if (Layout.ChestCells.Num() == 0) { AddError(Name + TEXT(" has no chest")); }
			if (Layout.Width > GloamConst::MaxGrid || Layout.Height > GloamConst::MaxGrid) { AddError(Name + TEXT(" is larger than the grid allows")); }
			if (!Layout.bPlain && Layout.Style != (Shape == EGloamShape4::LongCut ? EGloamFloorStyle::Galleries : EGloamFloorStyle::Hive)) { AddError(Name + TEXT(" has the wrong style")); }
			// With everything opened it is still one floor.
			const FGloamLayout Opened = GloamLayouts::OpenAll(Layout, true);
			const TArray<int32> Steps = GloamLayouts::Distances(Opened, Opened.Start);
			for (int32 Index = 0; Index < Opened.Cells.Num(); ++Index)
			{
				if (Steps[Index] == INDEX_NONE && Opened.IsOpen(FIntPoint(Index % Opened.Width, Index / Opened.Width))) { AddError(Name + TEXT(" is cut in two once all is open")); break; }
			}
		}
		AddInfo(FString::Printf(TEXT("%s: %d plain, %d extra tries, %d vaults, %d loops, %d cells of channel in %d seeds"), GloamShapes4::ShapeName(Shape), Plain, Extra, Vaults, Loops, Blocked, SeedCount4));
		TestTrue(TEXT("The plain layout is almost never needed"), Plain <= SeedCount4 / 100);
		TestTrue(TEXT("Nearly every floor has a secret"), Secrets >= SeedCount4 * 95 / 100);
		TestTrue(TEXT("There is more than one way round"), Loops >= SeedCount4 * 2);
		if (Shape == EGloamShape4::LongCut) { TestTrue(TEXT("The channel is long"), Blocked >= SeedCount4 * 50); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamShapes4SeedTest, "Gloamdelve.World.Shapes4SameSeedSameFloor", GloamShapes4TestsLocal::Flags4)
bool FGloamShapes4SeedTest::RunTest(const FString& Parameters)
{
	using namespace GloamShapes4TestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	for (const EGloamShape4 Shape : Shapes4)
	{
		const GloamShapes4::FForce Force(Shape);
		int32 Repeats = 0;
		int32 Shallow = 0;
		int32 Deep = 0;
		FGloamLayout Last;
		for (int32 Seed = 1; Seed <= 120; ++Seed)
		{
			const FGloamLayout First = GloamLayouts::Make(Seed, EGloamFloorStyle::Hive, 1 + Seed % 60);
			const FGloamLayout Second = GloamLayouts::Make(Seed, EGloamFloorStyle::Hive, 1 + Seed % 60);
			if (!SameFloor4(First, Second)) { AddError(FString::Printf(TEXT("%s seed %d gave two different floors"), GloamShapes4::ShapeName(Shape), Seed)); }
			Repeats += SameFloor4(First, Last) ? 1 : 0;
			Last = First;
			Shallow += GloamLayouts::Make(Seed * 53, EGloamFloorStyle::Hive, 1).Rooms.Num();
			Deep += GloamLayouts::Make(Seed * 53, EGloamFloorStyle::Hive, 41).Rooms.Num();
		}
		TestEqual(TEXT("Neighboring seeds give different floors"), Repeats, 0);
		TestTrue(FString::Printf(TEXT("%s grows with depth (%d, then %d)"), GloamShapes4::ShapeName(Shape), Shallow, Deep), Deep > Shallow * 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamShapes4SwitchTest, "Gloamdelve.World.Shapes4StayOutUntilAsked", GloamShapes4TestsLocal::Flags4)
bool FGloamShapes4SwitchTest::RunTest(const FString& Parameters)
{
	using namespace GloamShapes4TestsLocal;
	{
		const GloamShapes4::FForce Never(EGloamShape4::None);
		FRandomStream Dice(99);
		const FRandomStream Untouched = Dice;
		EGloamFloorStyle Style = EGloamFloorStyle::Rings;
		TArray<EGloamCell> Cells;
		Cells.Init(EGloamCell::Void, GloamLayouts::MaxSide * GloamLayouts::MaxSide);
		TArray<FGloamRoom> Rooms;
		TestFalse(TEXT("Switched off, it draws nothing"), GloamShapes4::Draw(7, Dice, 20, Style, Cells, Rooms));
		TestEqual(TEXT("and rolls no dice, so old floors stay as they were"), Dice.GetCurrentSeed(), Untouched.GetCurrentSeed());
		TestEqual(TEXT("and makes no room"), Rooms.Num(), 0);
		TestTrue(TEXT("and keeps the style"), Style == EGloamFloorStyle::Rings);
	}
	for (const EGloamShape4 Shape : Shapes4)
	{
		const GloamShapes4::FForce Always(Shape);
		TestTrue(TEXT("A boss keeps its arena"), GloamShapes4::ShapeFor(5, EGloamFloorStyle::Arena) == EGloamShape4::None);
		TestTrue(TEXT("The harbor stays the harbor"), GloamShapes4::ShapeFor(5, EGloamFloorStyle::Mooring) == EGloamShape4::None);
		TestTrue(TEXT("Every other floor has it"), GloamShapes4::ShapeFor(5, EGloamFloorStyle::Rings) == Shape);
	}
	return true;
}

// The furniture of the set pieces must leave every floor whole, and the chests, the hatch and the event within reach.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamShapes4FurnitureTest, "Gloamdelve.World.Shapes4HoldTheirFurniture", GloamShapes4TestsLocal::Flags4)
bool FGloamShapes4FurnitureTest::RunTest(const FString& Parameters)
{
	using namespace GloamShapes4TestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	for (const EGloamShape4 Shape : Shapes4)
	{
		const GloamShapes4::FForce Force(Shape);
		int32 Floors = 0;
		int32 Built = 0;
		for (int32 Biome = 0; Biome < GloamCount<EGloamBiome>(); ++Biome)
		{
			for (int32 Try = 1; Try <= 14; ++Try)
			{
				const int32 Seed = Try * 911 + Biome * 37;
				const FGloamLayout Layout = GloamLayouts::Make(Seed, EGloamFloorStyle::Hive, 1 + Try * 4, static_cast<EGloamBiome>(Biome));
				const FString Name = FString::Printf(TEXT("%s biome %d seed %d floor %d"), GloamShapes4::ShapeName(Shape), Biome, Seed, Layout.Floor);
				const FGloamLayout Opened = GloamLayouts::OpenAll(Layout, true);
				FGloamFlowGrid Grid;
				Grid.Load(FactsOf4(Layout));
				Grid.BlockCell(Layout.EventCell);
				for (const FIntPoint& Cell : Layout.LampCells) { Grid.BlockCell(Cell); }
				if (Layout.ShrineCell.X >= 0) { Grid.BlockCell(Layout.ShrineCell); }
				TSet<FIntPoint> Taken;
				TSet<FIntPoint> KeepOpen;
				for (const FIntPoint& C : { Opened.Start, Opened.Exit, Opened.EventCell, Opened.ShrineCell }) { Taken.Add(C); }
				Taken.Append(Opened.LampCells);
				Taken.Append(Opened.ChestCells);
				for (const FGloamNook& Nook : Layout.Secrets) { Taken.Add(Nook.Door); }
				if (Layout.Vault.IsValid()) { Taken.Add(Layout.Vault.Door); }
				for (const FIntPoint& C : Opened.HazardCells)
				{
					Taken.Add(C);
					for (int32 Index = 0; Index < 9; ++Index) { KeepOpen.Add(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)); }
				}
				const FGloamFloorInfo Facts = FactsOf4(Opened);
				FRandomStream Dice(Seed ^ 0x51);
				FGloamSetPlan Plan;
				GloamSetPieces::FScene Scene{ Opened, Facts, static_cast<EGloamBiome>(Biome), Dice, Grid, Taken, KeepOpen };
				for (int32 Room = 0; Room < Opened.Rooms.Num(); ++Room) { Built += GloamSetPieces::Dress(Scene, Room, Plan) ? 1 : 0; }
				Grid.FlowFrom(Layout.Start);
				++Floors;
				if (!Grid.IsWhole(Layout.Start)) { AddError(Name + TEXT(": the floor is cut in two")); }
				if (Grid.StepsAt(Layout.Exit) == MAX_int32) { AddError(Name + TEXT(": no way to the hatch")); }
				bool bEvent = false;
				for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) }) { bEvent |= Grid.StepsAt(Layout.EventCell + Way) != MAX_int32; }
				if (!bEvent) { AddError(Name + TEXT(": no way to the event")); }
				for (const FGloamNook& Nook : Layout.Secrets) { if (Grid.StepsAt(Nook.Door) == MAX_int32) { AddError(Name + TEXT(": no way to a secret")); } }
			}
		}
		AddInfo(FString::Printf(TEXT("%s: %d floors with %d rooms of version three"), GloamShapes4::ShapeName(Shape), Floors, Built));
		TestTrue(TEXT("There is more than one such room on a floor"), Built > Floors);
	}
	return true;
}

#endif
