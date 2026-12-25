// Automation tests for round five: thirteen shapes, two of them in one floor, and slanted walls. They need no world and pass with
// -nullrhi, whatever the switches say. The same promises are proved for far more numbers by Core/Shapes5 without the engine.
#include "GloamLayoutCuts.h"
#include "GloamLayoutShapes4.h"
#include "GloamLayoutShapes5.h"
#include "Misc/AutomationTest.h"
// With r5-levels four floors in ten have several levels, each with a shape of its own. These tests are about flat ones.
#if __has_include("GloamLevels.h")
#include "GloamLevels.h"
#define GLOAM_FLAT_FLOORS5 const GloamLevels::FForce Flat5(1)
#else
#define GLOAM_FLAT_FLOORS5 static_assert(true)
#endif

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamShapes5TestsLocal
{
	constexpr EAutomationTestFlags Flags5 = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 ShapeCount5 = static_cast<int32>(EGloamShape5::Count);

	bool SameFloor5(const FGloamLayout& A, const FGloamLayout& B)
	{
		return A.Width == B.Width && A.Height == B.Height && A.Style == B.Style && A.Cells == B.Cells && A.Start == B.Start && A.Exit == B.Exit
			&& A.EventCell == B.EventCell && A.LampCells == B.LampCells && A.Rooms.Num() == B.Rooms.Num() && A.Tries == B.Tries
			&& A.ChestCells == B.ChestCells && A.HazardCells == B.HazardCells && A.Notes.Joins == B.Notes.Joins;
	}

	// The first broken promise, or nothing.
	FString Broken5(const FGloamLayout& Layout)
	{
		const FString Broken = GloamLayouts::Check(Layout);
		if (!Broken.IsEmpty()) { return Broken; }
		if (Layout.ChestCells.Num() == 0) { return TEXT("no chest"); }
		const FGloamLayout Opened = GloamLayouts::OpenAll(Layout, true);
		const TArray<int32> Steps = GloamLayouts::Distances(Opened, Opened.Start);
		for (int32 Index = 0; Index < Opened.Cells.Num(); ++Index)
		{
			if (Steps[Index] == INDEX_NONE && Opened.IsOpen(FIntPoint(Index % Opened.Width, Index / Opened.Width))) { return TEXT("cut in two once all is open"); }
		}
		return GloamCuts::Check(Layout, GloamCuts::Plan(Layout));
	}

	EGloamFloorStyle Rolled5(int32 Seed, int32 Floor)
	{
		FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0xE7u)));
		return GloamLayouts::PickStyle(Dice, Floor);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamShapes5PromisesTest, "Gloamdelve.World.Shapes5KeepTheirPromises", GloamShapes5TestsLocal::Flags5)
bool FGloamShapes5PromisesTest::RunTest(const FString& Parameters)
{
	using namespace GloamShapes5TestsLocal;
	GLOAM_FLAT_FLOORS5;
	constexpr int32 SeedCount = 120;
	for (int32 Index = 1; Index < ShapeCount5; ++Index)
	{
		const EGloamShape5 Shape = static_cast<EGloamShape5>(Index);
		const GloamShapes5::FForce Force(Shape);
		int32 Plain = 0;
		int32 Secrets = 0;
		int32 Vaults = 0;
		int32 Tries = 0;
		int32 Slants = 0;
		for (int32 Seed = 1; Seed <= SeedCount; ++Seed)
		{
			const FGloamLayout Layout = GloamLayouts::Make(Seed * 7331, EGloamFloorStyle::Hive, 1 + Seed % 60);
			const FString Broken = Broken5(Layout);
			if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("%s seed %d floor %d: %s"), GloamShapes5::ShapeName(Shape), Seed * 7331, Layout.Floor, *Broken)); }
			if (!Layout.bPlain && (Layout.Style != GloamShapes5::StyleOf(Shape) || Layout.Notes.First != Shape)) { AddError(FString::Printf(TEXT("%s has the wrong style or name"), GloamShapes5::ShapeName(Shape))); }
			Plain += Layout.bPlain ? 1 : 0;
			Secrets += Layout.Secrets.Num() > 0 ? 1 : 0;
			Vaults += Layout.Vault.IsValid() ? 1 : 0;
			Tries += Layout.Tries;
			Slants += GloamCuts::Plan(Layout).Num();
		}
		AddInfo(FString::Printf(TEXT("%s: %d plain, %d tries, %d with a secret, %d with a vault, %d corners for slanted walls in %d numbers"), GloamShapes5::ShapeName(Shape), Plain, Tries, Secrets, Vaults, Slants, SeedCount));
		TestTrue(TEXT("The plain layout is almost never needed"), Plain <= SeedCount / 100);
		TestTrue(TEXT("Nearly every floor has a secret"), Secrets >= SeedCount * 95 / 100);
		TestTrue(TEXT("Nearly every floor has a vault"), Vaults >= SeedCount * 90 / 100);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamShapes5PairsTest, "Gloamdelve.World.Shapes5TwoInOneFloor", GloamShapes5TestsLocal::Flags5)
bool FGloamShapes5PairsTest::RunTest(const FString& Parameters)
{
	using namespace GloamShapes5TestsLocal;
	GLOAM_FLAT_FLOORS5;
	int32 Floors = 0;
	int32 Plain = 0;
	for (int32 A = 1; A < ShapeCount5; ++A)
	{
		for (int32 B = 1; B < ShapeCount5; ++B)
		{
			const EGloamShape5 First = static_cast<EGloamShape5>(A);
			const EGloamShape5 Second = static_cast<EGloamShape5>(B);
			// FacesFor never lays ground over the deep as the larger half beside walls.
			if (A == B || (GloamShapes5::HasPads(First) && !GloamShapes5::HasPads(Second))) { continue; }
			const GloamShapes5::FForce Force(First, Second);
			for (int32 Seed = 1; Seed <= 8; ++Seed)
			{
				const FGloamLayout Layout = GloamLayouts::Make(Seed * 7331, EGloamFloorStyle::Rings, 6 + Seed * 7);
				const FString Broken = Broken5(Layout);
				if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("%s and %s seed %d: %s"), GloamShapes5::ShapeName(First), GloamShapes5::ShapeName(Second), Seed * 7331, *Broken)); }
				++Floors;
				Plain += Layout.bPlain ? 1 : 0;
				if (!Layout.bPlain && Layout.Notes.Joins.Num() < 2) { AddError(TEXT("Two shapes without a way between them")); }
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d floors of two shapes, %d plain"), Floors, Plain));
	TestTrue(TEXT("Nearly every pair fits together"), Plain <= Floors / 100);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamShapes5SwitchTest, "Gloamdelve.World.Shapes5StayOutUntilAsked", GloamShapes5TestsLocal::Flags5)
bool FGloamShapes5SwitchTest::RunTest(const FString& Parameters)
{
	using namespace GloamShapes5TestsLocal;
	{
		const GloamShapes5::FForce Never(EGloamShape5::None);
		FRandomStream Dice(99);
		EGloamFloorStyle Style = EGloamFloorStyle::Rings;
		TArray<EGloamCell> Cells;
		Cells.Init(EGloamCell::Void, GloamLayouts::MaxSide * GloamLayouts::MaxSide);
		TArray<FGloamRoom> Rooms;
		FGloamShapeNotes Notes;
		auto Old = [this](EGloamFloorStyle, FRandomStream&, int32, TArray<EGloamCell>&, TArray<FGloamRoom>&) { AddError(TEXT("Switched off, it still carves")); };
		TestFalse(TEXT("Switched off, it draws nothing"), GloamShapes5::Draw(7, Dice, 20, 9, Style, Cells, Rooms, Notes, Old));
		TestEqual(TEXT("and rolls no dice, so old floors stay as they were"), Dice.GetCurrentSeed(), FRandomStream(99).GetCurrentSeed());
		TestEqual(TEXT("and makes no room"), Rooms.Num(), 0);
		TestTrue(TEXT("and keeps the style"), Style == EGloamFloorStyle::Rings && Notes.First == EGloamShape5::None);
	}
	const GloamShapes5::FForce Always(EGloamShape5::Islands, EGloamShape5::Rings);
	TestTrue(TEXT("A boss keeps its arena"), GloamShapes5::FacesFor(5, EGloamFloorStyle::Arena, 10).First == EGloamShape5::None);
	TestTrue(TEXT("The harbor stays the harbor"), GloamShapes5::FacesFor(5, EGloamFloorStyle::Mooring, 0).First == EGloamShape5::None);
	TestTrue(TEXT("Every other floor has it"), GloamShapes5::FacesFor(5, EGloamFloorStyle::Rings, 7).First == EGloamShape5::Islands);
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		const FGloamLayout First = GloamLayouts::Make(Seed, EGloamFloorStyle::Hive, 6 + Seed % 50);
		if (!SameFloor5(First, GloamLayouts::Make(Seed, EGloamFloorStyle::Hive, 6 + Seed % 50))) { AddError(FString::Printf(TEXT("Seed %d gave two different floors"), Seed)); }
	}
	return true;
}

// No shape comes back within two floors, and the number that was taken in place of a stale one is the same each time.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamShapes5FreshTest, "Gloamdelve.World.Shapes5NeverTwiceRunning", GloamShapes5TestsLocal::Flags5)
bool FGloamShapes5FreshTest::RunTest(const FString& Parameters)
{
	using namespace GloamShapes5TestsLocal;
	int32 Known = 0;
	for (int32 Hero = 1; Hero <= 40; ++Hero)
	{
		FGloamFaces Last[2];
		for (int32 Floor = 1; Floor <= 60; ++Floor)
		{
			if (Floor % GloamConst::BossEvery == 0) { continue; }
			const int32 Seed = static_cast<int32>(HashCombine(static_cast<uint32>(Hero * 7919), static_cast<uint32>(Floor)));
			auto Rolls = [Floor](int32 Number) { return Rolled5(Number, Floor); };
			const int32 Fresh = GloamShapes5::FreshSeed(Seed, Floor, EGloamBiome::DrownedHalls, Last, Rolls);
			TestEqual(TEXT("The same number again"), GloamShapes5::FreshSeed(Seed, Floor, EGloamBiome::DrownedHalls, Last, Rolls), Fresh);
			const FGloamFaces Now = GloamShapes5::FacesFor(Fresh, Rolls(Fresh), Floor);
			if (GloamShapes5::IsStale(Now, Last)) { AddError(FString::Printf(TEXT("Hero %d meets %s again on floor %d"), Hero, GloamShapes5::ShapeName(Now.First), Floor)); }
			if (Floor < GloamShapes5::PairFromFloor && Now.Second != EGloamShape5::None) { AddError(TEXT("Two shapes too early")); }
			Known += Now.First != EGloamShape5::None ? 1 : 0;
			Last[1] = Last[0];
			Last[0] = Now;
		}
	}
	AddInfo(FString::Printf(TEXT("%d floors with a shape of round five (none while its switch is off)"), Known));
	return true;
}

#endif
