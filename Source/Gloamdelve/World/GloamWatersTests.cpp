// Shallow and deep water: the plain rules, the ponds, and the grid that takes cells out and puts them back.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "GloamTypes.h"
#include "Rules/GloamBelow.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamLayout.h"
#include "World/GloamLevels.h"
#include "World/GloamWaters.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamWatersTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWatersRulesTest, "Gloamdelve.Waters.Rules", GloamWatersTestsLocal::Flags)
bool FGloamWatersRulesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Ankle-deep slows nobody"), GloamBelow::Pace(EGloamWater::Ankle, false), 1.f);
	TestEqual(TEXT("Knee-deep takes an eighth"), GloamBelow::Pace(EGloamWater::Knee, false), GloamBelow::KneePace);
	TestEqual(TEXT("But not from the large"), GloamBelow::Pace(EGloamWater::Knee, true), 1.f);
	for (int32 Lie = 0; Lie < static_cast<int32>(EGloamLie::Count); ++Lie)
	{
		const EGloamLie One = static_cast<EGloamLie>(Lie);
		TestEqual(TEXT("What has a surface is water"), GloamWaters::HeightOf(One) > 0.f, GloamWaters::WaterOf(One) != EGloamWater::Dry);
		if (GloamWaters::WaterOf(One) == EGloamWater::Deep) { TestTrue(TEXT("Deep water is no way"), GloamWaters::IsShut(One)); }
	}
	TestFalse(TEXT("One can cross fog"), GloamWaters::IsShut(EGloamLie::Fog));
	TestFalse(TEXT("A raft carries"), GloamWaters::IsShut(EGloamLie::Raft));
	TestTrue(TEXT("There is time to leave a cell before it is shut"), (GloamWaters::ShutWarn - 0.5f) * 500.f * GloamBelow::KneePace >= GloamConst::CellSize * 0.5f + 45.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWatersPondsTest, "Gloamdelve.Waters.Ponds", GloamWatersTestsLocal::Flags)
bool FGloamWatersPondsTest::RunTest(const FString& Parameters)
{
	int32 With = 0;
	constexpr int32 Floors = 300;
	for (int32 Number = 0; Number < Floors; ++Number)
	{
		const int32 Seed = 500 + Number * 613;
		const EGloamFloorStyle Style = Number % 3 == 0 ? EGloamFloorStyle::Rings : Number % 3 == 1 ? EGloamFloorStyle::Galleries : EGloamFloorStyle::SiltCaves;
		const FGloamLayout Layout = GloamLayouts::Make(Seed, Style, 7, EGloamBiome::DrownedHalls);
		const FGloamLies Lies = GloamWaters::Ponds(Layout, EGloamBiome::DrownedHalls, 7, Seed, INDEX_NONE, false);
		if (Lies.IsEmpty() || !Lies.First.Contains(EGloamLie::Deep)) { continue; }
		++With;
		FGloamLayout Shut = Layout;
		for (int32 Index = 0; Index < Shut.Cells.Num(); ++Index)
		{
			if (!Lies.IsShut(Index)) { continue; }
			Shut.Cells[Index] = EGloamCell::Blocked;
			if (Lies.First[Index] != EGloamLie::Deep) { AddError(TEXT("Something is shut without deep water")); }
		}
		const TArray<int32> Steps = GloamLevels::Distances(Shut, Shut.Start);
		for (int32 Index = 0; Index < Shut.Cells.Num(); ++Index)
		{
			if (Shut.IsOpen(FIntPoint(Index % Shut.Width, Index / Shut.Width)) && Steps[Index] == INDEX_NONE) { AddError(FString::Printf(TEXT("Seed %d: a pond cuts the floor in two"), Seed)); break; }
		}
	}
	AddInfo(FString::Printf(TEXT("%d of %d floors have a pond"), With, Floors));
	TestTrue(TEXT("Some floors have a pond, most do not"), With > Floors / 10 && With < Floors / 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWatersShoreTest, "Gloamdelve.Waters.Shore", GloamWatersTestsLocal::Flags)
bool FGloamWatersShoreTest::RunTest(const FString& Parameters)
{
	// Seven by five cells, void round the rim, water in the three on the right of the middle row and those beside it.
	constexpr int32 Width = 7;
	constexpr int32 Height = 5;
	TArray<float> Shares;
	for (int32 Index = 0; Index < Width * Height; ++Index)
	{
		const int32 X = Index % Width;
		const int32 Y = Index / Width;
		Shares.Add(X == 0 || Y == 0 || X == Width - 1 || Y == Height - 1 ? -1.f : X >= 3 ? 1.f : 0.f);
	}
	TArray<FColor> Out;
	GloamWaters::PaintShore(Width, Height, Shares, 1234, Out);
	constexpr int32 Dots = GloamWaters::ShoreDots;
	TestEqual(TEXT("One dot for each metre"), Out.Num(), Width * Dots * Height * Dots);
	const auto Red = [&Out](double CellX, double CellY) { return Out[FMath::FloorToInt32(CellY * Dots) * Width * Dots + FMath::FloorToInt32(CellX * Dots)].R / 255.f; };
	TestTrue(TEXT("Far out it is all water"), Red(4.5, 2.5) > 0.97f);
	TestTrue(TEXT("Water goes on to the foot of a wall"), Red(5.9, 2.5) > 0.97f);
	TestTrue(TEXT("Dry far inland"), Red(1.4, 2.5) < 0.03f);
	TestTrue(TEXT("The shore runs near the border of the cells"), FMath::Abs((Red(2.9, 2.5) + Red(3.1, 2.5)) * 0.5f - 0.5f) < 0.16f);
	for (const FColor& Dot : Out) { if (Dot.B != 128 || Dot.A != 128) { AddError(TEXT("A current where there is none")); break; } }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWatersGridTest, "Gloamdelve.Waters.Grid", GloamWatersTestsLocal::Flags)
bool FGloamWatersGridTest::RunTest(const FString& Parameters)
{
	// A corridor of nine cells with a second lane beside its middle.
	FGloamFloorInfo Info;
	Info.Width = 11;
	Info.Height = 5;
	Info.Cells.Init(EGloamCell::Void, Info.Width * Info.Height);
	for (int32 X = 1; X < 10; ++X) { Info.Cells[Info.ToIndex(FIntPoint(X, 1))] = EGloamCell::Room; }
	for (int32 X = 3; X < 8; ++X) { Info.Cells[Info.ToIndex(FIntPoint(X, 2))] = EGloamCell::Passage; }
	Info.Start = FIntPoint(1, 1);
	Info.Exit = FIntPoint(9, 1);
	FGloamFlowGrid Grid;
	Grid.Load(Info);
	Grid.FlowFrom(Info.Start);
	const int32 Straight = Grid.StepsAt(Info.Exit);
	const FIntPoint Middle(5, 1);
	const FIntPoint Aside(5, 2);
	Grid.SetDeep(Middle, true);
	Grid.SetDeep(Middle, true);
	Grid.FlowFrom(Info.Start);
	TestTrue(TEXT("There is a way round, and it is longer"), Grid.StepsAt(Info.Exit) != MAX_int32 && Grid.StepsAt(Info.Exit) > Straight);
	TestFalse(TEXT("Nobody stands in deep water"), Grid.IsFree(Info.CellToWorld(Middle)));
	Grid.SetDeep(Aside, true);
	Grid.FlowFrom(Info.Start);
	TestTrue(TEXT("Both lanes shut: no way"), Grid.StepsAt(Info.Exit) == MAX_int32);
	Grid.SetDeep(Middle, false);
	Grid.SetDeep(Middle, false);
	Grid.SetDeep(Aside, false);
	Grid.SetDeep(FIntPoint(0, 0), false);
	Grid.FlowFrom(Info.Start);
	TestEqual(TEXT("As before"), Grid.StepsAt(Info.Exit), Straight);
	Grid.BlockCell(Middle);
	Grid.FreeCell(Middle);
	Grid.FlowFrom(Info.Start);
	TestEqual(TEXT("A cell can be freed again"), Grid.StepsAt(Info.Exit), Straight);
	TestTrue(TEXT("And stood on"), Grid.IsFree(Info.CellToWorld(Middle)));
	return true;
}

#endif
