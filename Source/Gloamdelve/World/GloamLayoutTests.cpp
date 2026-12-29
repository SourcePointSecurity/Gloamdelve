// Automation tests for the pure world code. They need no world and pass with -nullrhi.
#include "GloamFlowGrid.h"
#include "GloamFolkOfMooring.h"
#include "GloamLayout.h"
#include "GloamLayoutShapes5.h"
#include "GloamLevels.h"
#include "GloamMooring.h"
#include "GloamOmens.h"
#include "GloamRules.h"
#include "GloamSetPieces.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamLayoutTestsLocal
{
	constexpr int32 SeedCount = 500;
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const EGloamFloorStyle Styles[] = { EGloamFloorStyle::Rings, EGloamFloorStyle::Galleries, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Arena,
		EGloamFloorStyle::Causeways, EGloamFloorStyle::Hive };

	// A spread of depths, so small and large floors are both covered.
	int32 FloorFor(EGloamFloorStyle Style, int32 Seed) { return Style == EGloamFloorStyle::Arena ? 5 + 5 * (Seed % 12) : 1 + Seed % 60; }

	bool Same(const FGloamLayout& A, const FGloamLayout& B)
	{
		return A.Width == B.Width && A.Height == B.Height && A.Cells == B.Cells && A.Start == B.Start && A.Exit == B.Exit
			&& A.EventCell == B.EventCell && A.LampCells == B.LampCells && A.Rooms.Num() == B.Rooms.Num() && A.Tries == B.Tries
			&& A.ChestCells == B.ChestCells && A.HazardCells == B.HazardCells && A.ShrineCell == B.ShrineCell && A.Secrets.Num() == B.Secrets.Num();
	}

	FGloamFloorInfo InfoOf(const FGloamLayout& Layout)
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

	// Whether a hero whose hand reaches this far gets at a thing. Foes walk round a whole cell where a thing stands in its middle,
	// but a hero walks in it, so from the place to stand on a straight way must lead to a cell that can be walked to.
	bool Reaches(const FGloamFlowGrid& Grid, const FGloamFloorInfo& Info, const FVector& At, double Hand)
	{
		for (int32 Index = 0; Index < 48; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * (Index % 16) / 16.0;
			const FVector Stand = At + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * (Hand * (0.5 + 0.22 * (Index / 16)));
			for (const FVector& Way : { FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), FVector(-1.0, 0.0, 0.0), FVector(0.0, -1.0, 0.0) })
			{
				for (double Far = 0.0; Far <= 400.0; Far += 40.0)
				{
					if (!Grid.IsFree(Stand + Way * Far, 34.f)) { break; }
					if (Grid.StepsAt(Info.WorldToCell(Stand + Way * Far)) != MAX_int32) { return true; }
				}
			}
		}
		return false;
	}

	// The ground of a floor as the game mode and the builder prepare it, and all version three furniture in it.
	struct FDressed
	{
		FGloamFlowGrid Grid;
		FGloamSetPlan Plan;
		TSet<FIntPoint> Taken;
		TSet<FIntPoint> KeepOpen;
		int32 Rooms = 0;

		FDressed(const FGloamLayout& Layout, EGloamBiome Biome, EGloamFoeKind Boss)
		{
			const FGloamLayout Opened = GloamLayouts::OpenAll(Layout, true);
			Grid.Load(InfoOf(Layout));
			if (Layout.Style != EGloamFloorStyle::Arena)
			{
				Grid.BlockCell(Layout.EventCell);
				for (const FIntPoint& Cell : Layout.LampCells) { Grid.BlockCell(Cell); }
				if (Layout.ShrineCell.X >= 0) { Grid.BlockCell(Layout.ShrineCell); }
			}
			for (const FIntPoint& C : { Opened.Start, Opened.Exit, Opened.BossCell, Opened.EventCell, Opened.ShrineCell }) { Taken.Add(C); }
			Taken.Append(Opened.LampCells);
			Taken.Append(Opened.ChestCells);
			for (const FGloamNook& Nook : Layout.Secrets) { Taken.Add(Nook.Door); }
			if (Layout.Vault.IsValid()) { Taken.Add(Layout.Vault.Door); }
			for (const FIntPoint& C : Opened.HazardCells)
			{
				Taken.Add(C);
				for (int32 Index = 0; Index < 9; ++Index) { KeepOpen.Add(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)); }
			}
			const FGloamFloorInfo Facts = InfoOf(Opened);
			FRandomStream Dice(Layout.Seed ^ 0x51);
			GloamSetPieces::FScene Scene{ Opened, Facts, Biome, Dice, Grid, Taken, KeepOpen };
			if (Layout.Style == EGloamFloorStyle::Arena) { GloamSetPieces::DressArena(Scene, Boss, Plan); }
			else { for (int32 Room = 0; Room < Opened.Rooms.Num(); ++Room) { Rooms += GloamSetPieces::Dress(Scene, Room, Plan) ? 1 : 0; } }
			Grid.FlowFrom(Layout.Start);
		}
	};

	// Empty, or what the furniture has spoilt.
	FString Spoilt(const FGloamLayout& Layout, const FDressed& Made)
	{
		const FGloamFloorInfo Info = InfoOf(Layout);
		if (!Made.Grid.IsWhole(Layout.Start)) { return TEXT("the floor is cut in two"); }
		auto Walked = [&Made](const FIntPoint& Cell) { return Made.Grid.StepsAt(Cell) != MAX_int32; };
		if (!Walked(Layout.Exit)) { return TEXT("no way to the hatch"); }
		for (const FIntPoint& Cell : Layout.ChestCells) { if (!Walked(Cell) && !Reaches(Made.Grid, Info, Info.CellToWorld(Cell), 200.0)) { return TEXT("no way to a chest"); } }
		for (const FGloamNook& Nook : Layout.Secrets) { if (!Walked(Nook.Door)) { return TEXT("no way to a secret"); } }
		if (Layout.Vault.IsValid() && !Walked(Layout.Vault.Door)) { return TEXT("no way to the vault"); }
		for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
		{
			const FIntPoint Cell(Index % Layout.Width, Index / Layout.Width);
			if (Layout.At(Cell) != EGloamCell::Room || Made.Taken.Contains(Cell) || Walked(Cell)) { continue; }
			for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) }) { if (Layout.At(Cell + Way) == EGloamCell::Passage) { return TEXT("something stands before a door"); } }
		}
		auto Beside = [&](const FIntPoint& Cell)
		{
			for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) }) { if (Info.IsOpen(Cell + Way) && Walked(Cell + Way)) { return true; } }
			return false;
		};
		if (Layout.Style != EGloamFloorStyle::Arena)
		{
			if (!Beside(Layout.EventCell)) { return TEXT("no way to the event"); }
			for (const FIntPoint& Cell : Layout.LampCells) { if (!Beside(Cell)) { return TEXT("no way to a lamp"); } }
			if (Layout.ShrineCell.X >= 0 && !Beside(Layout.ShrineCell)) { return TEXT("no way to the shrine"); }
		}
		for (const FGloamWork& One : Made.Plan.Works)
		{
			const FString Name = GloamSetPieces::WorkName(One.Kind);
			if (!Info.IsOpen(Info.WorldToCell(One.At))) { return Name + TEXT(" stands in rock"); }
			// The reach AGloamUsable gives itself: 130 beyond its sides.
			const double Hand = One.Kind == EGloamWork::Fountain ? 320.0 : (One.Kind == EGloamWork::Globe ? 245.0 : (One.Kind == EGloamWork::Organ ? 205.0 : 162.0));
			if (GloamSetPieces::IsUsed(One.Kind) && !Reaches(Made.Grid, Info, One.At, Hand)) { return Name + TEXT(" is out of reach"); }
			if (FVector::Dist2D(One.At, Info.CellToWorld(Layout.Start)) < 200.0) { return Name + TEXT(" stands on the arrival plate"); }
		}
		for (const FGloamSetThing& One : Made.Plan.Things)
		{
			if (One.bSolid && !Info.IsOpen(Info.WorldToCell(One.At))) { return One.Mesh.ToString() + TEXT(" stands in rock"); }
		}
		return FString();
	}

	TArray<EGloamFoeKind> Bosses()
	{
		TArray<EGloamFoeKind> Out;
		for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
		{
			if (GloamRules::Foe(static_cast<EGloamFoeKind>(Index)).bBoss) { Out.Add(static_cast<EGloamFoeKind>(Index)); }
		}
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldLayoutTest, "Gloamdelve.World.LayoutsKeepTheirPromises", GloamLayoutTestsLocal::Flags)
bool FGloamWorldLayoutTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	const GloamShapes5::FForce OldOnly(EGloamShape5::None);     // the shapes of round five have tests of their own
	for (const EGloamFloorStyle Style : Styles)
	{
		int32 Plain = 0;
		int32 Extra = 0;
		int32 Secrets = 0;
		for (int32 Seed = 1; Seed <= SeedCount; ++Seed)
		{
			const FGloamLayout Layout = GloamLayouts::Make(Seed * 7331, Style, FloorFor(Style, Seed));
			const FString Broken = GloamLayouts::Check(Layout);
			if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("Style %d seed %d: %s"), GloamIndex(Style), Seed * 7331, *Broken)); }
			Plain += Layout.bPlain ? 1 : 0;
			Extra += FMath::Max(0, Layout.Tries - 1);
			if (Layout.ChestCells.Num() == 0) { AddError(FString::Printf(TEXT("Style %d seed %d has no chest"), GloamIndex(Style), Seed * 7331)); }
			if (Layout.Width > GloamConst::MaxGrid || Layout.Height > GloamConst::MaxGrid) { AddError(TEXT("The floor is larger than the grid allows")); }
			Secrets += Layout.Secrets.Num() > 0 ? 1 : 0;
			// Everything opened must still be one floor, and every shut room must lie on it.
			const FGloamLayout Opened = GloamLayouts::OpenAll(Layout, true);
			const TArray<int32> Steps = GloamLayouts::Distances(Opened, Opened.Start);
			int32 Cut = 0;
			for (int32 Index = 0; Index < Opened.Cells.Num(); ++Index)
			{
				const FIntPoint Cell(Index % Opened.Width, Index / Opened.Width);
				Cut += Opened.IsOpen(Cell) && Steps[Index] == INDEX_NONE ? 1 : 0;
			}
			for (const FGloamNook& Nook : Layout.Secrets)
			{
				if (!Opened.IsOpen(Nook.Centre) || Layout.IsOpen(Nook.Centre)) { AddError(FString::Printf(TEXT("Style %d seed %d: a secret is open too early or never"), GloamIndex(Style), Seed * 7331)); }
			}
			if (Cut > 0) { AddError(FString::Printf(TEXT("Style %d seed %d: %d cells are cut off once all is open"), GloamIndex(Style), Seed * 7331, Cut)); }
			// The way down never leads over a hazard that has to be crossed.
			FGloamLayout Careful = Layout;
			for (const FIntPoint& Cell : Layout.HazardCells) { Careful.Cells[Cell.Y * Careful.Width + Cell.X] = EGloamCell::Blocked; }
			const TArray<int32> Safe = GloamLayouts::Distances(Careful, Careful.Start);
			if (Safe[Careful.Exit.Y * Careful.Width + Careful.Exit.X] == INDEX_NONE) { AddError(FString::Printf(TEXT("Style %d seed %d: hazards bar the way"), GloamIndex(Style), Seed * 7331)); }
			for (const FIntPoint& Cell : Layout.HazardCells)
			{
				const FIntPoint Off = Cell - Layout.Start;
				if (FMath::Square(Off.X) + FMath::Square(Off.Y) < 9) { AddError(TEXT("A hazard is too near the arrival plate")); }
			}
			if (!Layout.bPlain && Layout.Style != Style) { AddError(TEXT("The style changed without a reason")); }
		}
		AddInfo(FString::Printf(TEXT("Style %d: %d plain, %d extra tries in %d seeds"), GloamIndex(Style), Plain, Extra, SeedCount));
		TestTrue(TEXT("The plain layout is almost never needed"), Plain <= SeedCount / 100);
		TestTrue(TEXT("Nearly every floor has a secret"), Secrets >= SeedCount * 95 / 100);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldSameSeedTest, "Gloamdelve.World.SameSeedSameFloor", GloamLayoutTestsLocal::Flags)
bool FGloamWorldSameSeedTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	for (const EGloamFloorStyle Style : Styles)
	{
		int32 Repeats = 0;
		FGloamLayout Last;
		for (int32 Seed = 1; Seed <= SeedCount; ++Seed)
		{
			const FGloamLayout First = GloamLayouts::Make(Seed, Style, FloorFor(Style, Seed));
			const FGloamLayout Second = GloamLayouts::Make(Seed, Style, FloorFor(Style, Seed));
			if (!Same(First, Second)) { AddError(FString::Printf(TEXT("Style %d seed %d gave two different floors"), GloamIndex(Style), Seed)); }
			Repeats += Same(First, Last) ? 1 : 0;
			Last = First;
		}
		// The arena has one shape in two directions; everything else must vary.
		if (Style != EGloamFloorStyle::Arena) { TestEqual(TEXT("Neighboring seeds give different floors"), Repeats, 0); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldDepthTest, "Gloamdelve.World.FloorsGrowAndHaveSetPieces", GloamLayoutTestsLocal::Flags)
bool FGloamWorldDepthTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	const GloamShapes5::FForce OldOnly(EGloamShape5::None);     // the shapes of round five have tests of their own
	for (const EGloamFloorStyle Style : Styles)
	{
		if (Style == EGloamFloorStyle::Arena) { continue; }
		int32 Shallow = 0;
		int32 Deep = 0;
		int32 Rooms = 0;
		int32 Built = 0;
		for (int32 Seed = 1; Seed <= 40; ++Seed)
		{
			const FGloamLayout Low = GloamLayouts::Make(Seed * 53, Style, 1);
			const FGloamLayout High = GloamLayouts::Make(Seed * 53, Style, 41);
			Shallow += Low.Rooms.Num();
			Deep += High.Rooms.Num();
			for (const FGloamLayout* Layout : { &Low, &High })
			{
				for (const FGloamRoom& Room : Layout->Rooms) { ++Rooms; Built += Room.Set != EGloamRoomSet::None ? 1 : 0; }
			}
		}
		TestTrue(FString::Printf(TEXT("Style %d grows with depth (%d, then %d)"), GloamIndex(Style), Shallow, Deep), Deep > Shallow * 2);
		TestTrue(FString::Printf(TEXT("Style %d: a third of the rooms are built around something (%d of %d)"), GloamIndex(Style), Built, Rooms), Built * 3 >= Rooms);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldEdgeTest, "Gloamdelve.World.FurnitureNeverCutsTheFloor", GloamLayoutTestsLocal::Flags)
bool FGloamWorldEdgeTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	const FGloamLayout Layout = GloamLayouts::MakePlain(1, 3);
	const FGloamFloorInfo Info = InfoOf(Layout);
	FGloamFlowGrid Grid;
	Grid.Load(Info);
	TestTrue(TEXT("The empty floor is whole"), Grid.IsWhole(Info.Start));
	// Shut the arrival cell in on all sides, one edge at a time.
	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	FGloamFlowGrid::FMark Before = Grid.Save();
	for (int32 Side = 0; Side < 4; ++Side)
	{
		TestTrue(TEXT("Still whole with one side left"), Grid.IsWhole(Info.Start));
		if (Side == 3) { Before = Grid.Save(); }
		Grid.BlockEdge(Info.Start, Info.Start + Ways[Side]);
	}
	TestFalse(TEXT("A closed ring cuts the floor"), Grid.IsWhole(Info.Start));
	Grid.Restore(Before);
	TestTrue(TEXT("Taken back, it is whole again"), Grid.IsWhole(Info.Start));
	Grid.FlowFrom(Info.Start);
	TestEqual(TEXT("The flow goes round a shut edge"), Grid.StepsAt(Info.Start + Ways[0]) > 1, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldPlainTest, "Gloamdelve.World.PlainLayoutIsSound", GloamLayoutTestsLocal::Flags)
bool FGloamWorldPlainTest::RunTest(const FString& Parameters)
{
	const FGloamLayout Layout = GloamLayouts::MakePlain(1, 3);
	TestEqual(TEXT("Broken promise"), GloamLayouts::Check(Layout), FString());
	TestTrue(TEXT("There is a place for a boss"), Layout.IsOpen(Layout.BossCell));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldStyleTest, "Gloamdelve.World.StylesFollowTheFloor", GloamLayoutTestsLocal::Flags)
bool FGloamWorldStyleTest::RunTest(const FString& Parameters)
{
	int32 Counts[GloamCount<EGloamFloorStyle>()] = {};
	for (int32 Floor = 1; Floor <= 1000; ++Floor)
	{
		FRandomStream Rng(Floor * 31);
		const EGloamFloorStyle Style = GloamLayouts::PickStyle(Rng, Floor);
		TestEqual(TEXT("Arena exactly on boss floors"), Style == EGloamFloorStyle::Arena, Floor % GloamConst::BossEvery == 0);
		++Counts[GloamIndex(Style)];
	}
	for (int32 Style = 0; Style < GloamCount<EGloamFloorStyle>(); ++Style)
	{
		if (static_cast<EGloamFloorStyle>(Style) == EGloamFloorStyle::Mooring) { TestEqual(TEXT("Nobody falls into the Mooring by chance"), Counts[Style], 0); }
		else { TestTrue(TEXT("Every style turns up"), Counts[Style] > 40); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldSetPieceTest, "Gloamdelve.World.SetPiecesCutNothing", GloamLayoutTestsLocal::Flags)
bool FGloamWorldSetPieceTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	int32 Floors = 0;
	int32 Rooms = 0;
	int32 Works = 0;
	for (const EGloamFloorStyle Style : Styles)
	{
		if (Style == EGloamFloorStyle::Arena) { continue; }
		for (int32 Biome = 0; Biome < GloamCount<EGloamBiome>(); ++Biome)
		{
			for (int32 Try = 1; Try <= 14; ++Try)
			{
				const int32 Seed = Try * 911 + Biome * 37;
				const EGloamBiome Here = static_cast<EGloamBiome>(Biome);
				const FGloamLayout Layout = GloamLayouts::Make(Seed, Style, 1 + Try * 4, Here);
				FString Broken = GloamLayouts::Check(Layout);
				for (const FGloamRoom& Room : Layout.Rooms)
				{
					if (Room.Set >= EGloamRoomSet::Whale && !GloamLayouts::LivesIn(Room.Set, Here)) { Broken = FString::Printf(TEXT("%s does not belong here"), GloamLayouts::SetName(Room.Set)); }
				}
				const FDressed Made(Layout, Here, EGloamFoeKind::Count);
				if (Broken.IsEmpty()) { Broken = Spoilt(Layout, Made); }
				if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("Style %d biome %d floor %d seed %d: %s"), GloamIndex(Style), Biome, Layout.Floor, Seed, *Broken)); }
				++Floors;
				Rooms += Made.Rooms;
				Works += Made.Plan.Works.Num();
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d floors with %d rooms of version three and %d working parts"), Floors, Rooms, Works));
	TestTrue(TEXT("There are more than two such rooms on a floor"), Rooms > Floors * 2);
	TestTrue(TEXT("There is something that works on most floors"), Works > Floors);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldChestTest, "Gloamdelve.World.CausewayChest", GloamLayoutTestsLocal::Flags)
bool FGloamWorldChestTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	const GloamLevels::FForce Flat(1);
	constexpr EGloamBiome Here = EGloamBiome::ReefHunt;
	const FGloamLayout Layout = GloamLayouts::Make(8449, EGloamFloorStyle::Causeways, 29, Here);
	FDressed Made(Layout, Here, EGloamFoeKind::Count);
	TestTrue(TEXT("Every chest in the coral causeways is reachable"), Spoilt(Layout, Made).IsEmpty());
	TestFalse(TEXT("The regression floor has treasure"), Layout.ChestCells.IsEmpty());
	const FGloamFloorInfo Facts = InfoOf(Layout);
	FRandomStream Dice(8449);
	GloamSetPieces::FScene Scene{ Layout, Facts, Here, Dice, Made.Grid, Made.Taken, Made.KeepOpen };
	for (const FIntPoint& Chest : Layout.ChestCells)
	{
		TestFalse(TEXT("Centred fixtures cannot claim a reserved chest cell"),
			GloamSetPieces::Claim(Scene, FVector(140, 125, 220), Facts.CellToWorld(Chest), 23.f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldEverySetTest, "Gloamdelve.World.EverySetPieceFindsRoom", GloamLayoutTestsLocal::Flags)
bool FGloamWorldEverySetTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	for (int32 Index = static_cast<int32>(EGloamRoomSet::Whale); Index < static_cast<int32>(EGloamRoomSet::Count); ++Index)
	{
		const EGloamRoomSet Set = static_cast<EGloamRoomSet>(Index);
		const FString Name = GloamLayouts::SetName(Set);
		int32 Homes = 0;
		for (int32 Biome = 0; Biome < GloamCount<EGloamBiome>(); ++Biome)
		{
			const EGloamBiome Here = static_cast<EGloamBiome>(Biome);
			if (!GloamLayouts::LivesIn(Set, Here)) { continue; }
			++Homes;
			int32 Held = 0;
			int32 Things = 0;
			for (int32 Seed = 1; Seed <= 30 && Held < 5; ++Seed)
			{
				FGloamLayout Layout = GloamLayouts::Make(Seed * 641, Styles[Seed % 3], 20 + Seed, Here);
				for (FGloamRoom& Room : Layout.Rooms) { if (Room.Set >= EGloamRoomSet::Whale) { Room.Set = EGloamRoomSet::None; } }
				if (GloamLayouts::ForceSet(Layout, Set) == INDEX_NONE) { continue; }
				++Held;
				const FDressed Made(Layout, Here, EGloamFoeKind::Count);
				Things += Made.Plan.Things.Num() + Made.Plan.Works.Num() + Made.Plan.Region.Num();
				const FString Broken = Spoilt(Layout, Made);
				if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("%s in biome %d, seed %d: %s"), *Name, Biome, Seed * 641, *Broken)); }
			}
			TestTrue(FString::Printf(TEXT("%s finds a room in biome %d"), *Name, Biome), Held > 0);
			TestTrue(FString::Printf(TEXT("%s is not empty in biome %d (%d things in %d rooms)"), *Name, Biome, Things, Held), Things >= Held);
		}
		TestTrue(FString::Printf(TEXT("%s belongs somewhere"), *Name), Homes > 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldArenaTest, "Gloamdelve.World.EveryBossHasItsArena", GloamLayoutTestsLocal::Flags)
bool FGloamWorldArenaTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	const TArray<EGloamFoeKind> All = Bosses();
	TestTrue(TEXT("There are six bosses"), All.Num() >= 6);
	TArray<TArray<EGloamCell>> Shapes;
	for (const EGloamFoeKind Boss : All)
	{
		for (int32 Seed = 1; Seed <= 24; ++Seed)
		{
			const FGloamLayout Layout = GloamLayouts::Make(Seed * 173, EGloamFloorStyle::Arena, 5 * Seed, static_cast<EGloamBiome>(Seed % GloamCount<EGloamBiome>()), Boss);
			FString Broken = GloamLayouts::Check(Layout);
			const FDressed Made(Layout, static_cast<EGloamBiome>(Seed % GloamCount<EGloamBiome>()), Boss);
			if (Broken.IsEmpty()) { Broken = Spoilt(Layout, Made); }
			const FGloamFloorInfo Info = InfoOf(Layout);
			if (Broken.IsEmpty() && !Made.Grid.IsLineClear(Info.CellToWorld(Layout.GateInside), Info.CellToWorld(Layout.BossCell))) { Broken = TEXT("something stands between the gate and the boss"); }
			int32 Spots = 0;
			for (const FGloamWork& One : Made.Plan.Works) { Spots += One.Kind == EGloamWork::ArenaSpot ? 1 : 0; }
			if (Broken.IsEmpty() && Spots < 3) { Broken = TEXT("too little happens in the later phases"); }
			if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("Boss %d seed %d: %s"), GloamIndex(Boss), Seed * 173, *Broken)); }
			if (Seed == 1) { Shapes.AddUnique(Layout.Cells); }
		}
	}
	TestEqual(TEXT("No two bosses share an arena"), Shapes.Num(), All.Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldMooringTest, "Gloamdelve.World.TheMooringIsOpen", GloamLayoutTestsLocal::Flags)
bool FGloamWorldMooringTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	const FGloamLayout Layout = GloamLayouts::MakeMooring();
	TestEqual(TEXT("Broken promise"), GloamLayouts::Check(Layout), FString());
	FGloamFloorInfo Info = InfoOf(Layout);
	Info.Floor = 1;
	Info.Style = Layout.Style;
	FGloamFlowGrid Grid;
	Grid.Load(Info);
	FGloamSetPlan Plan;
	GloamMooring::Plan(Info, Plan);
	TSet<FIntPoint> Taken = { Layout.Start, Layout.Exit };
	TSet<FIntPoint> KeepOpen;
	FRandomStream Dice(1);
	GloamSetPieces::FScene Scene{ Layout, Info, EGloamBiome::DrownedHalls, Dice, Grid, Taken, KeepOpen };
	for (const FGloamSetThing& One : Plan.Things)
	{
		if (!One.bSolid || !Info.IsOpen(Info.WorldToCell(One.At))) { continue; }
		TestTrue(FString::Printf(TEXT("%s finds its ground"), *One.Mesh.ToString()), GloamSetPieces::Claim(Scene, One.Size, One.At, One.Yaw));
	}
	Grid.FlowFrom(Layout.Start);
	TestTrue(TEXT("The raft is whole"), Grid.IsWhole(Layout.Start));
	const TArray<FGloamFolkPlace> Folk = GloamMooring::Folk();
	TestEqual(TEXT("Everybody is home"), Folk.Num(), GloamCount<EGloamFolk>());
	for (const FGloamFolkPlace& One : Folk)
	{
		TestTrue(TEXT("Everybody can be spoken to"), Reaches(Grid, Info, One.At, 200.0));
		TestTrue(TEXT("Nobody stands inside the furniture"), Grid.IsFree(One.At, 10.f));
	}
	TestTrue(TEXT("The bell is in reach"), Reaches(Grid, Info, GloamMooring::BellAt(), 200.0));
	TestTrue(TEXT("The stash is in reach"), Reaches(Grid, Info, GloamMooring::StashAt(), 200.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldFolkTest, "Gloamdelve.World.FolkDoNotRepeatThemselves", GloamLayoutTestsLocal::Flags)
bool FGloamWorldFolkTest::RunTest(const FString& Parameters)
{
	FGloamHeroSave Life;
	Life.CurrentFloor = 1;
	Life.DeepestFloor = 1;
	for (int32 Index = 0; Index < GloamCount<EGloamFolk>(); ++Index)
	{
		const EGloamFolk Who = static_cast<EGloamFolk>(Index);
		TestTrue(TEXT("Everybody has at least eight lines"), GloamFolkLines::CountFor(Who) >= 8);
		FGloamFolkMemory Memory;
		const GloamFolkLines::FMood Mood{ Life, EGloamFoeKind::OldMeridian, 5 };
		FString Last;
		for (int32 Turn = 0; Turn < 40; ++Turn)
		{
			const FString Line = GloamFolkLines::Next(Who, Mood, Memory).ToString();
			if (Line.IsEmpty() || Line == Last) { AddError(FString::Printf(TEXT("Person %d says nothing, or the same twice"), Index)); break; }
			Last = Line;
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldBossOrderTest, "Gloamdelve.World.BossesTakeTurns", GloamLayoutTestsLocal::Flags)
bool FGloamWorldBossOrderTest::RunTest(const FString& Parameters)
{
	for (int32 Hero = 1; Hero <= 60; ++Hero)
	{
		EGloamFoeKind Last = EGloamFoeKind::Count;
		TSet<EGloamFoeKind> Met;
		for (int32 Floor = GloamConst::BossEvery; Floor <= 100; Floor += GloamConst::BossEvery)
		{
			const EGloamFoeKind Boss = GloamOmens::BossOf(Floor, Hero * 7919);
			if (!GloamRules::Foe(Boss).bBoss || Boss == Last) { AddError(FString::Printf(TEXT("Hero %d floor %d: not a boss, or the same again"), Hero, Floor)); }
			if (GloamOmens::BossOf(Floor - 2, Hero * 7919) != Boss) { AddError(TEXT("The chartmaker would be wrong")); }
			Last = Boss;
			Met.Add(Boss);
		}
		TestTrue(TEXT("A long life meets nearly all of them"), Met.Num() >= 5);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldFlowTest, "Gloamdelve.World.FlowReachesTheHero", GloamLayoutTestsLocal::Flags)
bool FGloamWorldFlowTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	for (const EGloamFloorStyle Style : Styles)
	{
		for (int32 Seed = 1; Seed <= 12; ++Seed)
		{
			const FGloamLayout Layout = GloamLayouts::Make(Seed * 97, Style, FloorFor(Style, Seed));
			const FGloamFloorInfo Info = InfoOf(Layout);
			FGloamFlowGrid Grid;
			Grid.Load(Info);
			Grid.FlowFrom(Info.Start);
			const FVector Goal = Info.CellToWorld(Info.Start);
			// Walk from every seventh open cell, off its middle, in steps like those of a running foe.
			for (int32 Index = 0; Index < Info.Cells.Num(); Index += 7)
			{
				const FIntPoint Cell(Index % Info.Width, Index / Info.Width);
				if (!Info.IsOpen(Cell)) { continue; }
				FVector At = Info.CellToWorld(Cell) + FVector(90.0, -70.0, 0.0);
				bool bArrived = false;
				for (int32 Step = 0; Step < 4000 && !bArrived; ++Step)
				{
					const FVector Way = Grid.Direction(At, Goal);
					if (Way.IsNearlyZero()) { break; }
					const FVector Next = At + Way * 20.0;
					if (!Info.IsOpen(Info.WorldToCell(Next))) { AddError(FString::Printf(TEXT("Style %d seed %d: the flow leads into a wall"), GloamIndex(Style), Seed * 97)); break; }
					At = Next;
					bArrived = FVector::Dist2D(At, Goal) < 60.0;
				}
				if (!bArrived) { AddError(FString::Printf(TEXT("Style %d seed %d: no way to the hero from cell %d, %d"), GloamIndex(Style), Seed * 97, Cell.X, Cell.Y)); break; }
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldClampTest, "Gloamdelve.World.ClampStaysOnTheFloor", GloamLayoutTestsLocal::Flags)
bool FGloamWorldClampTest::RunTest(const FString& Parameters)
{
	using namespace GloamLayoutTestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	FRandomStream Rng(4711);
	for (const EGloamFloorStyle Style : Styles)
	{
		const FGloamLayout Layout = GloamLayouts::Make(5150, Style, FloorFor(Style, 10));
		const FGloamFloorInfo Info = InfoOf(Layout);
		FGloamFlowGrid Grid;
		Grid.Load(Info);
		const FVector Prop = Info.CellToWorld(Info.Exit);
		Grid.AddDisc(Prop, 80.f);
		int32 Outside = 0;
		for (int32 Index = 0; Index < Info.Cells.Num(); ++Index)
		{
			const FIntPoint Cell(Index % Info.Width, Index / Info.Width);
			if (!Info.IsOpen(Cell) || Cell == Info.Exit) { continue; }
			for (int32 Try = 0; Try < 6; ++Try)
			{
				const double Angle = Rng.FRand() * UE_DOUBLE_TWO_PI;
				const FVector From = Info.CellToWorld(Cell) + FVector(0.0, 0.0, 90.0);
				const FVector To = From + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Rng.FRandRange(50.f, 2000.f);
				const FVector End = Grid.Clamp(From, To);
				if (!Grid.IsFree(End) || !Grid.IsFree(Grid.Inset(End))) { ++Outside; }
			}
		}
		TestEqual(TEXT("Clamped points off the floor"), Outside, 0);
		TestFalse(TEXT("A solid prop is not walkable"), Grid.IsFree(Prop));
		FVector Beside;
		TestTrue(TEXT("There is room beside the prop"), Grid.FindFreeNear(Prop, 40.f, Beside));

		if (Layout.GateInside.X >= 0)
		{
			const FVector Inside = Info.CellToWorld(Layout.GateInside);
			const FVector Beyond = Info.CellToWorld(Layout.GateOutside);
			TestTrue(TEXT("The open gate lets the hero through"), Grid.IsLineClear(Inside, Beyond));
			Grid.SetGate(Layout.GateInside, Layout.GateOutside, true);
			TestFalse(TEXT("The shut gate does not"), Grid.IsLineClear(Inside, Beyond));
			TestEqual(TEXT("A dodge stops at the shut gate"), Info.WorldToCell(Grid.Clamp(Inside, Beyond)), Layout.GateInside);
			Grid.FlowFrom(Layout.GateInside);
			TestEqual(TEXT("Nothing flows around the shut gate"), Grid.StepsAt(Info.Start), MAX_int32);
		}
	}
	return true;
}

// How much one hero's first twenty floors differ from another's, and one floor from the next.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWorldVarietyTest, "Gloamdelve.World.NoTwoWaysDownAreAlike", GloamLayoutTestsLocal::Flags)
bool FGloamWorldVarietyTest::RunTest(const FString& Parameters)
{
	constexpr int32 Heroes = 60;
	constexpr int32 Floors = 20;
	constexpr int32 FoeKinds = GloamCount<EGloamFoeKind>();
	TSet<uint32> Plans;
	TSet<uint32> FirstPlans;
	int32 Made = 0;
	int32 Plain = 0;
	int32 SameLeader = 0;
	int32 Pairs = 0;
	int32 Again = 0;
	int32 Pieces = 0;
	int32 TooFew = 0;
	for (int32 Hero = 1; Hero <= Heroes; ++Hero)
	{
		const int32 HeroSeed = static_cast<int32>(HashCombine(GetTypeHash(Hero), 0x5EEDu));
		int32 LastLeader = INDEX_NONE;
		uint64 Seen[2] = {};
		for (int32 Floor = 1; Floor <= Floors; ++Floor)
		{
			const int32 Seed = static_cast<int32>(HashCombine(HashCombine(static_cast<uint32>(HeroSeed), static_cast<uint32>(Floor)), static_cast<uint32>(Floor)));
			const EGloamBiome Biome = GloamRules::BiomeFor(Floor, HeroSeed);
			// Who is met most here, and whether there is enough to choose from.
			int32 Leader = INDEX_NONE;
			int32 Kinds = 0;
			float Most = 0.f;
			for (int32 Index = 0; Index < FoeKinds; ++Index)
			{
				const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(Index);
				const FGloamFoeInfo& Row = GloamRules::Foe(Kind);
				if (Row.bBoss || Row.SpawnWeight <= 0.f || Row.MinFloor > Floor || (Row.BiomeMask & FGloamBiomeMask::Bit(Biome)) == 0) { continue; }
				++Kinds;
				const float Share = Row.SpawnWeight * GloamOmens::FoeTaste(Seed, Kind);
				if (Share > Most) { Most = Share; Leader = Index; }
			}
			TooFew += Floor > GloamConst::BossEvery && Kinds < 7 ? 1 : 0;
			if (Floor % GloamConst::BossEvery == 0) { continue; }
			if (LastLeader != INDEX_NONE) { ++Pairs; SameLeader += Leader == LastLeader ? 1 : 0; }
			LastLeader = Leader;

			FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0xE7u)));
			const FGloamLayout Layout = GloamLayouts::Make(Seed, GloamLayouts::PickStyle(Rng, Floor), Floor, Biome, EGloamFoeKind::Count, Seen[0] | Seen[1]);
			++Made;
			Plain += Layout.bPlain ? 1 : 0;
			const uint32 Print = HashCombine(FCrc::MemCrc32(Layout.Cells.GetData(), Layout.Cells.Num() * sizeof(EGloamCell)), GetTypeHash(Layout.Width));
			Plans.Add(Print);
			if (Floor == 1) { FirstPlans.Add(Print); }
			const uint64 Now = GloamLayouts::SetsOf(Layout) >> GloamIndex(EGloamRoomSet::Whale) << GloamIndex(EGloamRoomSet::Whale);
			Pieces += static_cast<int32>(FMath::CountBits64(Now));
			Again += static_cast<int32>(FMath::CountBits64(Now & Seen[1]));
			Seen[0] = Seen[1];
			Seen[1] = GloamLayouts::SetsOf(Layout);
		}
	}
	AddInfo(FString::Printf(TEXT("%d floors: %d different plans, %d stand-ins. First floors: %d of %d differ. The commonest foe is that of the floor before on %d of %d. Room pieces of the floor before: %d of %d"),
		Made, Plans.Num(), Plain, FirstPlans.Num(), Heroes, SameLeader, Pairs, Again, Pieces));
	TestEqual(TEXT("No plan comes twice"), Plans.Num(), Made - FMath::Max(0, Plain - 1));
	TestEqual(TEXT("Every hero begins on another floor"), FirstPlans.Num(), Heroes);
	TestTrue(TEXT("The commonest foe changes from floor to floor"), SameLeader * 10 < Pairs * 4);
	TestTrue(TEXT("Rooms seldom repeat from one floor to the next"), Again * 10 < Pieces * 3);
	TestEqual(TEXT("There is a choice of foes on every floor below the first five"), TooFew, 0);
	return true;
}

#endif
