// Borders where two regions grow into each other: the plan, the pieces and the lent foes. No map and no content.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "GloamFlowGrid.h"
#include "GloamLayout.h"
#include "GloamLevels.h"
#include "GloamRules.h"
#include "Rules/GloamBelow.h"
#include "World/GloamBorders.h"
#include "World/GloamFloorPlan.h"
#include "World/GloamForecast.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamBordersTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 Regions = static_cast<int32>(EGloamBiome::Count);

	struct FFloor
	{
		FGloamLayout Layout;
		FGloamFloorInfo Info;
	};

	FFloor FloorFor(EGloamBiome Old, EGloamBiome New, int32 Index)
	{
		FFloor Out;
		const int32 Seed = 104729 * (Index + 1) + 17 * GloamIndex(Old) + GloamIndex(New);
		const int32 Floor = 6 + 5 * (Index % 8);
		Out.Layout = GloamLayouts::Make(Seed, GloamForecast::StyleOf(Seed, Floor), Floor, New);
		Out.Info.Floor = Floor;
		Out.Info.Seed = Seed;
		Out.Info.Style = Out.Layout.Style;
		Out.Info.Biome = New;
		Out.Info.Below.Border = Old;
		Out.Info.Start = Out.Layout.Start;
		Out.Info.Exit = Out.Layout.Exit;
		GloamFloorPlans::Shape(Out.Layout, Out.Info, 1);
		Out.Info.Width = Out.Layout.Width;
		Out.Info.Height = Out.Layout.Height;
		Out.Info.Cells = Out.Layout.Cells;
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBordersPlanTest, "Gloamdelve.Borders.Plan", GloamBordersTestsLocal::Flags)
bool FGloamBordersPlanTest::RunTest(const FString& Parameters)
{
	using namespace GloamBordersTestsLocal;
	int32 Patterns[static_cast<int32>(GloamBorders::EPattern::Count)] = {};
	int32 Floors = 0;
	int32 WithHazard = 0;
	int32 WithSix = 0;
	for (int32 Old = 0; Old < Regions; ++Old)
	{
		for (int32 New = 0; New < Regions; ++New)
		{
			if (Old == New) { continue; }
			for (int32 Index = 0; Index < 3; ++Index)
			{
				FFloor One = FloorFor(static_cast<EGloamBiome>(Old), static_cast<EGloamBiome>(New), Index);
				const FString Here = FString::Printf(TEXT("region %d in %d, seed %d"), Old, New, One.Info.Seed);
				if (One.Layout.bPlain) { continue; }                                 // the tests of the plans say so
				const GloamBorders::FPlan Plan = GloamBorders::PlanFor(One.Layout, One.Info);
				const GloamBorders::FPlan Again = GloamBorders::PlanFor(One.Layout, One.Info);
				if (Plan.Rooms != Again.Rooms || Plan.Hazards != Again.Hazards || Plan.Foes != Again.Foes || Plan.Seats.Num() != Again.Seats.Num()) { AddError(Here + TEXT(": two plans from one number")); }
				const int32 Before = One.Layout.HazardCells.Num();
				GloamBorders::Apply(One.Layout, Plan);
				const FString Bad = GloamBorders::Check(Plan, One.Layout, One.Info);
				if (!Bad.IsEmpty()) { AddError(Here + TEXT(": ") + Bad); continue; }
				if (One.Layout.HazardCells.Num() + Plan.Hazards.Num() > Before + 1) { AddError(Here + TEXT(": more than one hazard on top")); }
				// Coils block the cell they stand on.
				FGloamFlowGrid Grid;
				Grid.Load(One.Info);
				Grid.SetRoots(GloamLevels::Roots(One.Layout));
				for (const FIntPoint& C : Plan.Hazards) { Grid.BlockCell(C); }
				if (!Grid.IsWhole(One.Info.Start)) { AddError(Here + TEXT(": the lent hazards cut the floor")); }
				++Floors;
				++Patterns[static_cast<int32>(Plan.Pattern)];
				WithHazard += Plan.Hazards.Num() > 0;
				TSet<int32> Kinds;
				for (const GloamBorders::FSeat& Seat : Plan.Seats) { Kinds.Add(Seat.Piece); }
				WithSix += Kinds.Num() == GloamBorders::PieceKinds;
			}
		}
	}
	TestTrue(FString::Printf(TEXT("a hazard on nearly every border: %d of %d"), WithHazard, Floors), WithHazard * 10 >= Floors * 9);
	TestTrue(FString::Printf(TEXT("all six pieces on most of them: %d of %d"), WithSix, Floors), WithSix * 10 >= Floors * 6);
	for (const int32 Times : Patterns) { TestTrue(TEXT("each pattern turns up"), Times * 10 > Floors); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBordersPiecesTest, "Gloamdelve.Borders.Pieces", GloamBordersTestsLocal::Flags)
bool FGloamBordersPiecesTest::RunTest(const FString& Parameters)
{
	using namespace GloamBordersTestsLocal;
	for (int32 Old = 0; Old < Regions; ++Old)
	{
		const TArray<GloamBorders::FPiece> Kinds = GloamBorders::Pieces(static_cast<EGloamBiome>(Old));
		TestEqual(FString::Printf(TEXT("six pieces of region %d"), Old), Kinds.Num(), GloamBorders::PieceKinds);
		TSet<FString> Names;
		for (const GloamBorders::FPiece& One : Kinds)
		{
			Names.Add(One.Mesh);
			TestTrue(FString::Printf(TEXT("%s leaves the middle of its cell free"), One.Mesh), !One.bSolid || One.Size.X <= GloamBorders::MostDeep);
			TestTrue(FString::Printf(TEXT("%s fits into a cell"), One.Mesh), One.Size.Y <= 300.0);
			// Surfaces that belong to one region only would bring its large textures along.
			const bool bOwn = One.Skin == EGloamMat::Kelp || One.Skin == EGloamMat::Basalt || One.Skin == EGloamMat::Rust || One.Skin == EGloamMat::Coral || One.Skin == EGloamMat::Starstone || One.Skin == EGloamMat::Ice || One.Skin == EGloamMat::Paper || One.Skin == EGloamMat::Count;
			TestFalse(FString::Printf(TEXT("%s wears a shared surface"), One.Mesh), bOwn);
		}
		TestEqual(TEXT("each of them another one"), Names.Num(), GloamBorders::PieceKinds);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBordersFoesTest, "Gloamdelve.Borders.Foes", GloamBordersTestsLocal::Flags)
bool FGloamBordersFoesTest::RunTest(const FString& Parameters)
{
	using namespace GloamBordersTestsLocal;
	int32 Changed = 0;
	for (int32 Old = 0; Old < Regions; ++Old)
	{
		const EGloamBiome New = static_cast<EGloamBiome>((Old + 3) % Regions);
		const FFloor One = FloorFor(static_cast<EGloamBiome>(Old), New, Old);
		const GloamBorders::FPlan Plan = GloamBorders::PlanFor(One.Layout, One.Info);
		TestEqual(TEXT("three kinds"), Plan.Foes.Num(), GloamBorders::FoeKinds);
		for (const EGloamFoeKind Kind : Plan.Foes)
		{
			const FGloamFoeInfo& Row = GloamRules::Foe(Kind);
			TestTrue(TEXT("one that lives in the old region and may be met this far down"), !Row.bBoss && Row.MinFloor <= One.Info.Floor && (Row.BiomeMask & FGloamBiomeMask::Bit(Old)) != 0);
		}
		TArray<FGloamFoeSpawn> Waiting;
		for (int32 Room = 0; Room < One.Layout.Rooms.Num(); ++Room)
		{
			for (int32 Member = 0; Member < 6; ++Member)
			{
				FGloamFoeSpawn& Spawn = Waiting.AddDefaulted_GetRef();
				Spawn.Kind = Member < 3 ? EGloamFoeKind::Siltling : EGloamFoeKind::BrassUsher;
				Spawn.Floor = One.Info.Floor;
				Spawn.Location = One.Info.CellToWorld(One.Layout.Rooms[Room].Cells[Member % One.Layout.Rooms[Room].Cells.Num()]);
				if (Member == 5) { Spawn.Pack = 1; Spawn.bLeader = true; }
			}
		}
		const TArray<FGloamFoeSpawn> Before = Waiting;
		TArray<FGloamFoeSpawn> Again = Waiting;
		const int32 Done = GloamBorders::LendFoes(Plan, One.Layout, One.Info, Waiting);
		GloamBorders::LendFoes(Plan, One.Layout, One.Info, Again);
		Changed += Done > 0;
		TestEqual(TEXT("nobody is lost"), Waiting.Num(), Before.Num());
		for (int32 Index = 0; Index < Waiting.Num(); ++Index)
		{
			if (Waiting[Index].Kind != Again[Index].Kind) { AddError(TEXT("two answers from one number")); }
			if (Waiting[Index].Kind == Before[Index].Kind) { continue; }
			if (Before[Index].Pack > 0 || !Plan.Foes.Contains(Waiting[Index].Kind) || !Plan.Home.Contains(One.Info.WorldToCell(Waiting[Index].Location))) { AddError(TEXT("the wrong one has changed")); }
		}
	}
	TestTrue(FString::Printf(TEXT("foes change on nearly every border: %d of %d"), Changed, Regions), Changed >= Regions - 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBordersShareTest, "Gloamdelve.Borders.Share", GloamBordersTestsLocal::Flags)
bool FGloamBordersShareTest::RunTest(const FString& Parameters)
{
	const bool bWasOpen = GloamBelow::IsOpen(GloamBelow::EPart::Border);
	GloamBelow::Open(GloamBelow::EPart::Border);
	int32 Count = 0;
	for (int32 Index = 0; Index < 1000; ++Index)
	{
		GloamBelow::FAsk Ask;
		Ask.Floor = 11;
		Ask.Seed = 7717 * (Index + 1);
		Ask.Biome = EGloamBiome::KelpGardens;
		Ask.Before = EGloamBiome::FrostedPumps;
		Count += GloamBelow::Of(Ask).Border == EGloamBiome::FrostedPumps;
		Ask.Floor = 12;
		if (GloamBelow::Of(Ask).Border != EGloamBiome::Count) { AddError(TEXT("a border on the second floor of a region")); }
	}
	TestTrue(FString::Printf(TEXT("forty of a hundred: %d of 1000"), Count), Count > 340 && Count < 460);
	if (!bWasOpen) { GloamBelow::Shut(GloamBelow::EPart::Border); }
	return true;
}

#endif
