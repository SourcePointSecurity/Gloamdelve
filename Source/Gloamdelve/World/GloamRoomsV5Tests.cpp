// Automation tests for the rooms of round five: Gloamdelve.Rooms.*. They need no world and pass with -nullrhi. The long runs, with
// shares, times and pictures, are in Core/Rooms.
#include "GloamFlowGrid.h"
#include "GloamLayout.h"
#include "GloamLevels.h"
#include "GloamMeetRules.h"
#include "GloamPieceRules.h"
#include "GloamRecipes.h"
#include "GloamSetPieces.h"
#include "GloamSightRules.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamRoomsV5TestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	struct FMade
	{
		FGloamLayout Layout;
		FGloamFloorInfo Info;
		TArray<FGloamRoomRecipe> Recipes;
		FGloamSightWork Sight;
	};

	FMade Make(int32 Seed)
	{
		FMade Out;
		const EGloamBiome Biome = static_cast<EGloamBiome>(Seed % 7);
		int32 Floor = 1 + (Seed * 11) % 60;
		if (Floor % GloamConst::BossEvery == 0) { ++Floor; }
		FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0xE7u)));
		Out.Layout = GloamLayouts::Make(Seed, GloamLayouts::PickStyle(Dice, Floor), Floor, Biome);
		Out.Recipes = GloamRecipes::Deal(Out.Layout, Biome);
		GloamSightRules::Pick(Out.Layout, Biome, Out.Recipes, Out.Sight);
		Out.Info.Floor = Floor;
		Out.Info.Seed = Seed;
		Out.Info.Biome = Biome;
		Out.Info.Width = Out.Layout.Width;
		Out.Info.Height = Out.Layout.Height;
		Out.Info.Cells = Out.Layout.Cells;
		Out.Info.Start = Out.Layout.Start;
		Out.Info.Exit = Out.Layout.Exit;
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRoomsRecipesTest, "Gloamdelve.Rooms.Recipes", GloamRoomsV5TestsLocal::Flags)
bool FGloamRoomsRecipesTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 120; ++Seed)
	{
		const GloamRoomsV5TestsLocal::FMade One = GloamRoomsV5TestsLocal::Make(Seed * 7919);
		const GloamRoomsV5TestsLocal::FMade Two = GloamRoomsV5TestsLocal::Make(Seed * 7919);
		for (int32 Room = 0; Room < One.Recipes.Num(); ++Room)
		{
			TestEqual(TEXT("no rule is broken"), GloamRecipes::Check(One.Recipes[Room]), FString());
			for (int32 Place = 0; Place < static_cast<int32>(EGloamRoomPart::Count); ++Place)
			{
				TestTrue(TEXT("the same number gives the same rooms"), One.Recipes[Room].Parts[Place] == Two.Recipes[Room].Parts[Place]);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRoomsPiecesTest, "Gloamdelve.Rooms.Pieces", GloamRoomsV5TestsLocal::Flags)
bool FGloamRoomsPiecesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("twenty-four"), GloamPieceRules::Rows().Num(), 24);
	for (const FGloamPieceRow& Row : GloamPieceRules::Rows())
	{
		TestTrue(TEXT("each is a middle"), GloamRecipes::IsPiece(FName(Row.Id)));
		if (Row.Shape != EGloamPieceShape::None) { TestTrue(*FString::Printf(TEXT("%s can be left"), Row.Id), Row.Warn >= GloamPieceRules::NeedsWarning(Row, Row.Reach) - 0.001f); }
	}
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		const GloamRoomsV5TestsLocal::FMade One = GloamRoomsV5TestsLocal::Make(Seed * 104729);
		FGloamFlowGrid Grid;
		Grid.Load(One.Info);
		Grid.SetRoots(GloamLevels::Roots(One.Layout));          // as the game mode does: each level is whole by itself
		TSet<FIntPoint> Taken = { One.Layout.Start, One.Layout.Exit };
		TSet<FIntPoint> Open;
		FRandomStream Dice(Seed);
		FGloamSetPlan Plan;
		TArray<FGloamPieceWork> Works;
		GloamSetPieces::FScene Scene{ One.Layout, One.Info, One.Info.Biome, Dice, Grid, Taken, Open };
		for (int32 Room = 0; Room < One.Recipes.Num(); ++Room)
		{
			const FName Middle = One.Recipes[Room].Of(EGloamRoomPart::Middle);
			if (GloamRecipes::IsPiece(Middle)) { GloamPieceRules::Dress(Scene, Room, Middle, Plan, Works); }
		}
		TestTrue(TEXT("the floor stays whole"), Grid.IsWhole(One.Info.Start));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRoomsMeetingsTest, "Gloamdelve.Rooms.Meetings", GloamRoomsV5TestsLocal::Flags)
bool FGloamRoomsMeetingsTest::RunTest(const FString& Parameters)
{
	for (const FGloamMeetRow& Row : GloamMeetRules::Rows()) { TestNotNull(TEXT("each has a share"), GloamRecipes::Find(EGloamRoomPart::Meet, FName(Row.Id))); }
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		const GloamRoomsV5TestsLocal::FMade One = GloamRoomsV5TestsLocal::Make(Seed * 15485863);
		FGloamFlowGrid Grid;
		Grid.Load(One.Info);
		FRandomStream Dice(Seed);
		for (int32 Room = 0; Room < One.Layout.Rooms.Num(); ++Room)
		{
			const FVector At = One.Info.CellToWorld(One.Layout.Rooms[Room].Cells[0]);
			if (Room == One.Layout.StartRoom || FVector::Dist2D(At, One.Info.CellToWorld(One.Info.Start)) < 2200.0) { continue; }
			TArray<FGloamMeetFoe> Foes;
			for (int32 Index = 0; Index < 5; ++Index)
			{
				FGloamMeetFoe& Foe = Foes.AddDefaulted_GetRef();
				Foe.Index = Index;
				Foe.Kind = Index < 3 ? EGloamFoeKind::Siltling : EGloamFoeKind::RustBoar;
				Foe.Cost = Index == 4 ? 3.f : 1.f;
				Foe.At = At + FVector(40.0 * Index - 80.0, 0.0, 0.0);
			}
			for (const FGloamMeetRow& Row : GloamMeetRules::Rows())
			{
				FGloamMeeting Meeting;
				TestTrue(TEXT("placed"), GloamMeetRules::Place(One.Layout, One.Info, Grid, Room, FName(Row.Id), Foes, Dice, Meeting));
				TestEqual(TEXT("nobody is lost"), Meeting.Posts.Num(), Foes.Num());
				for (const FGloamMeetPost& Post : Meeting.Posts) { TestTrue(TEXT("on the floor"), One.Info.IsOpen(One.Info.WorldToCell(Post.At))); }
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRoomsSightsTest, "Gloamdelve.Rooms.Sights", GloamRoomsV5TestsLocal::Flags)
bool FGloamRoomsSightsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("sixteen"), GloamSightRules::Rows().Num(), 16);
	int32 With = 0;
	int32 Floors = 0;
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		GloamRoomsV5TestsLocal::FMade One = GloamRoomsV5TestsLocal::Make(Seed * 7919);
		if (One.Info.Floor < GloamSightRules::FromFloor) { TestTrue(TEXT("none so early"), One.Sight.Id.IsNone()); continue; }
		const bool bBossWaits = One.Layout.Floor % GloamConst::BossEvery == 0;
		Floors += bBossWaits ? 0 : 1;
		if (One.Sight.Id.IsNone()) { continue; }
		if (bBossWaits) { TestTrue(TEXT("a boss has his hall to himself"), One.Sight.Room != One.Layout.ExitRoom); }
		With += bBossWaits ? 0 : 1;
		FGloamFlowGrid Grid;
		Grid.Load(One.Info);
		Grid.SetRoots(GloamLevels::Roots(One.Layout));          // as the game mode does: each level is whole by itself
		TSet<FIntPoint> Taken;
		TSet<FIntPoint> Open;
		FRandomStream Dice(Seed);
		GloamSetPieces::FScene Scene{ One.Layout, One.Info, One.Info.Biome, Dice, Grid, Taken, Open };
		TestTrue(TEXT("it finds its place"), GloamSightRules::Dress(Scene, One.Sight));
		TestTrue(TEXT("the floor stays whole"), Grid.IsWhole(One.Info.Start));
	}
	TestTrue(TEXT("nine floors in ten have one"), With * 10 >= Floors * 9);
	return true;
}

#endif
