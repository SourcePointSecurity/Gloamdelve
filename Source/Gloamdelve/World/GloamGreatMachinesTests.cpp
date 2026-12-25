// What the great machines promise, without a map and without content: whatever is pulled, whenever, there is a way to every hatch.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "GloamTypes.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamGreatMachines.h"
#include "World/GloamHatches.h"
#include "World/GloamLayout.h"
#include "World/GloamLevels.h"
#include "World/GloamWaters.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamMachinesTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const EGloamMachineKind Kinds[] = { EGloamMachineKind::Sluice, EGloamMachineKind::Furnace, EGloamMachineKind::Fan };

	struct FCase
	{
		FGloamLayout Layout;
		FGloamFloorInfo Info;
		EGloamMachineKind Kind = EGloamMachineKind::None;
		FGloamGreatMachinePlan Plan;
		FString Name;
	};

	// The floor as the game mode builds it: number, state of the region, two or three hatches. Any region, any depth, with levels or without.
	FCase Make(int32 Number)
	{
		FCase Out;
		FGloamFloorInfo& Info = Out.Info;
		Info.Floor = 6 + (Number * 7) % 60;
		if (Info.Floor % GloamConst::BossEvery == 0) { ++Info.Floor; }
		Info.Seed = 1000 + Number * 7919;
		Info.Biome = static_cast<EGloamBiome>(Number % static_cast<int32>(EGloamBiome::Count));
		Info.Style = GloamHatches::StyleOf(Info.Floor, Info.Seed);
		Out.Layout = GloamLayouts::Make(Info.Seed, Info.Style, Info.Floor, Info.Biome);
		Info.Way = GloamHatches::Read(Info.Floor, Info.Seed, Info.Biome);
		Info.Width = Out.Layout.Width;
		Info.Height = Out.Layout.Height;
		GloamFloorPlans::Shape(Out.Layout, Info, GloamHatches::HowMany(Info.Floor, Info.Seed));
		Info.Cells = Out.Layout.Cells;
		Info.Start = Out.Layout.Start;
		Info.Exit = Out.Layout.Exit;
		Out.Kind = Kinds[Number % UE_ARRAY_COUNT(Kinds)];
		Out.Plan = GloamGreatMachines::Plan(Out.Layout, Out.Kind, Info.Biome, Info.Seed);
		Out.Name = FString::Printf(TEXT("number %d, floor %d, region %d, machine %d: "), Number, Info.Floor, static_cast<int32>(Info.Biome), static_cast<int32>(Out.Kind));
		return Out;
	}

	// Which cells are open now. State 0 before, 1 after, 2 the moment in which everything is shut that is ever shut.
	FGloamLayout In(const FCase& Case, int32 State)
	{
		FGloamLayout Out = Case.Layout;
		for (int32 Index = 0; Index < Out.Cells.Num(); ++Index)
		{
			const bool bShut = State == 2 ? Case.Plan.Lies.IsShut(Index) : GloamWaters::IsShut(State == 1 ? Case.Plan.Lies.Other[Index] : Case.Plan.Lies.First[Index]);
			if (bShut) { Out.Cells[Index] = EGloamCell::Blocked; }
		}
		return Out;
	}

	bool Reaches(const TArray<int32>& Steps, const FGloamLayout& Layout, const FIntPoint& Cell) { return Layout.InGrid(Cell) && Steps[Cell.Y * Layout.Width + Cell.X] != INDEX_NONE; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMachinesWaysTest, "Gloamdelve.Machines.WaysStayOpen", GloamMachinesTestsLocal::Flags)
bool FGloamMachinesWaysTest::RunTest(const FString& Parameters)
{
	using namespace GloamMachinesTestsLocal;
	constexpr int32 Plans = 2000;
	int32 Made = 0;
	int32 Chests = 0;
	int32 Pieces = 0;
	int32 Wrong = 0;
	for (int32 Number = 0; Number < Plans && Wrong < 20; ++Number)
	{
		const FCase Case = Make(Number);
		if (!Case.Plan.IsValid()) { continue; }
		++Made;
		Pieces += Case.Plan.bPiece ? 1 : 0;
		const TArray<int32> Ever = GloamLevels::Distances(Case.Layout, Case.Layout.Start);       // what the plan itself hides is not our fault
		for (int32 State = 0; State < 3; ++State)
		{
			const FGloamLayout Now = In(Case, State);
			const TArray<int32> Steps = GloamLevels::Distances(Now, Now.Start);
			const auto Need = [&](const FIntPoint& Cell, const TCHAR* What)
			{
				if (Reaches(Ever, Case.Layout, Cell) && !Reaches(Steps, Now, Cell)) { ++Wrong; AddError(FString::Printf(TEXT("%sstate %d: no way to %s"), *Case.Name, State, What)); }
			};
			Need(Now.Exit, TEXT("the first hatch"));
			for (const FIntPoint& Hatch : Now.Ways.Hatches) { Need(Hatch, TEXT("another hatch")); }
			for (const FIntPoint& Chest : Now.ChestCells) { Need(Chest, TEXT("a chest of the floor")); }
			Need(Now.EventCell, TEXT("the event"));
			Need(Now.ShrineCell, TEXT("the shrine"));
			Need(Case.Plan.Cell, TEXT("the machine"));
			if (Case.Plan.Chest.X >= 0 && Reaches(Steps, Now, Case.Plan.Chest) != (State == 1)) { ++Wrong; AddError(FString::Printf(TEXT("%sstate %d: the good chest is open at the wrong time"), *Case.Name, State)); }
			if (Case.Plan.Small.X >= 0 && Reaches(Steps, Now, Case.Plan.Small) != (State == 0)) { ++Wrong; AddError(FString::Printf(TEXT("%sstate %d: the small chest is open at the wrong time"), *Case.Name, State)); }
		}
		Chests += Case.Plan.Chest.X >= 0 ? 1 : 0;
	}
	AddInfo(FString::Printf(TEXT("%d of %d floors can hold their machine, %d as a piece; %d have a chest that needs the change"), Made, Plans, Pieces, Chests));
	TestTrue(TEXT("Nearly every floor can hold a machine"), Made >= Plans * 9 / 10);
	TestTrue(TEXT("Nearly every one of them has a chest that needs the change"), Chests >= Made * 95 / 100);
	return Wrong == 0;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMachinesSameTest, "Gloamdelve.Machines.SameNumberSamePlan", GloamMachinesTestsLocal::Flags)
bool FGloamMachinesSameTest::RunTest(const FString& Parameters)
{
	using namespace GloamMachinesTestsLocal;
	for (int32 Number = 0; Number < 60; ++Number)
	{
		const FCase A = Make(Number);
		const FCase B = Make(Number);
		TestTrue(*(A.Name + TEXT("the same again")), A.Plan.Cell == B.Plan.Cell && A.Plan.Order == B.Plan.Order && A.Plan.Lies.First == B.Plan.Lies.First && A.Plan.Lies.Other == B.Plan.Lies.Other && A.Plan.Chest == B.Plan.Chest);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMachinesShareTest, "Gloamdelve.Machines.ShareOfRooms", GloamMachinesTestsLocal::Flags)
bool FGloamMachinesShareTest::RunTest(const FString& Parameters)
{
	using namespace GloamMachinesTestsLocal;
	int32 Few = 0;
	int32 Made = 0;
	for (int32 Number = 0; Number < 300; ++Number)
	{
		const FCase Case = Make(Number);
		if (!Case.Plan.IsValid()) { continue; }
		++Made;
		const float Share = static_cast<float>(Case.Plan.Changed.Num()) / FMath::Max(1, Case.Layout.Rooms.Num());
		TestTrue(*(Case.Name + TEXT("not more than the most, or one room")), Share <= GloamGreatMachines::MostShare + 0.001f || Case.Plan.Changed.Num() == 1);
		Few += Share < GloamGreatMachines::LeastShare - 0.001f ? 1 : 0;
		TestFalse(*(Case.Name + TEXT("the room of the start stays")), Case.Plan.Changed.Contains(Case.Layout.StartRoom));
		TestTrue(*(Case.Name + TEXT("something changes")), Case.Plan.Order.Num() > 0);
		int32 Shut = 0;
		for (const uint8 One : Case.Plan.Lies.Shut) { Shut += One; }
		TestTrue(*(Case.Name + TEXT("few enough walls")), Shut <= GloamGreatMachines::MostShut);
		// From the machine outwards, and done in time.
		for (int32 Index = 1; Index < Case.Plan.Far.Num(); ++Index) { if (Case.Plan.Far[Index] < Case.Plan.Far[Index - 1]) { AddError(Case.Name + TEXT("the wave runs backwards")); break; } }
		if (Case.Plan.Far.Num() > 0) { TestTrue(*(Case.Name + TEXT("the wave ends in time")), Case.Plan.Far.Last() / GloamGreatMachines::SpeedFor(Case.Plan.Far.Last()) <= GloamGreatMachines::WaveMost + 0.01f); }
	}
	TestTrue(TEXT("A quarter of the rooms at least, but for a few floors of bridges and shafts"), Few * 10 <= Made);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMachinesOutTest, "Gloamdelve.Machines.NobodyIsCaught", GloamMachinesTestsLocal::Flags)
bool FGloamMachinesOutTest::RunTest(const FString& Parameters)
{
	using namespace GloamMachinesTestsLocal;
	for (int32 Number = 0; Number < 300; ++Number)
	{
		const FCase Case = Make(Number);
		if (!Case.Plan.IsValid()) { continue; }
		const FGloamLies& Lies = Case.Plan.Lies;
		const TArray<int32> Steps = GloamLevels::Distances(In(Case, 2), Case.Layout.Start);
		for (int32 Index = 0; Index < Case.Layout.Cells.Num(); ++Index)
		{
			if (!Lies.IsShut(Index) && !Lies.IsBehind(Index)) { continue; }
			const int32 Goal = Lies.Out[Index];
			if (Goal == INDEX_NONE || Lies.IsShut(Goal) || Lies.IsBehind(Goal) || Steps[Goal] == INDEX_NONE) { AddError(Case.Name + TEXT("somebody in deep water has nowhere to go")); break; }
		}
		for (const FGloamMachineGroup& Group : Case.Plan.Groups)
		{
			TestTrue(*(Case.Name + TEXT("a dead end has a mouth and something behind it")), Group.Mouth.Num() > 0 && Group.Behind.Num() > 0);
			for (const int32 Index : Group.Mouth) { TestTrue(*(Case.Name + TEXT("its mouth is open in the other state")), !GloamWaters::IsShut(Group.bAfter ? Lies.First[Index] : Lies.Other[Index])); }
		}
		// Nothing goes wrong under the feet of whoever stands at a hatch or at the machine.
		TestFalse(*(Case.Name + TEXT("the hatch stays dry")), Lies.IsShut(Case.Info.ToIndex(Case.Layout.Exit)));
		TestFalse(*(Case.Name + TEXT("the machine stays dry")), Lies.Has(Case.Info.ToIndex(Case.Plan.Cell)));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMachinesTenTest, "Gloamdelve.Machines.SwitchTenTimes", GloamMachinesTestsLocal::Flags)
bool FGloamMachinesTenTest::RunTest(const FString& Parameters)
{
	using namespace GloamMachinesTestsLocal;
	for (int32 Number = 0; Number < 30; ++Number)
	{
		const FCase Case = Make(Number);
		if (!Case.Plan.IsValid() || !Case.Layout.Levels.IsFlat()) { continue; }           // the grid does not know the links
		FGloamFlowGrid Grid;
		Grid.Load(Case.Info);
		Grid.FlowFrom(Case.Info.Start);
		TArray<int32> Before;
		const auto Set = [&](bool bAfter)
		{
			for (const int32 Index : Case.Plan.Order) { Grid.SetDeep(FIntPoint(Index % Case.Info.Width, Index / Case.Info.Width), GloamWaters::IsShut(bAfter ? Case.Plan.Lies.Other[Index] : Case.Plan.Lies.First[Index])); }
			Grid.FlowFrom(Case.Info.Start);
		};
		const auto Read = [&]()
		{
			TArray<int32> Out;
			for (int32 Index = 0; Index < Case.Info.Cells.Num(); ++Index) { Out.Add(Grid.StepsAt(FIntPoint(Index % Case.Info.Width, Index / Case.Info.Width))); }
			return Out;
		};
		Set(false);
		Before = Read();
		for (int32 Turn = 0; Turn < 10; ++Turn)
		{
			Set(Turn % 2 == 0);
			TestTrue(*(Case.Name + TEXT("the foes know a way from the hatch")), Grid.StepsAt(Case.Info.Exit) != MAX_int32);
		}
		TestTrue(*(Case.Name + TEXT("ten turns later everything is as it was")), Read() == Before);
	}
	return true;
}

#endif
