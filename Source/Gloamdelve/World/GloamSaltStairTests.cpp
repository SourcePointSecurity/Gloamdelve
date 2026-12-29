// Tests of the Salt Stair's rules, 5-B3. They need no world and no content.
#include "GloamSaltStair.h"

#include "GloamFlowGrid.h"
#include "GloamLayout.h"
#include "GloamLevels.h"
#include "GloamRules.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamParts.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamSaltStairTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const EGloamFloorStyle Styles[] = { EGloamFloorStyle::Rings, EGloamFloorStyle::Galleries, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Causeways, EGloamFloorStyle::Hive };

	// A floor as the game makes it, before the furniture, and what stands on it already.
	struct FFloor
	{
		FGloamLayout Layout;
		TSet<FIntPoint> Taken;
		TSet<FIntPoint> Open;
		int32 Seed = 0;

		explicit FFloor(int32 Number) : Seed(Number * 7919)
		{
			Layout = GloamLayouts::Make(Seed, Styles[Number % UE_ARRAY_COUNT(Styles)], 36 + Number % 4, EGloamBiome::Salt);
			for (const FIntPoint& C : { Layout.Start, Layout.Exit, Layout.EventCell, Layout.ShrineCell }) { Taken.Add(C); }
			for (const FIntPoint& C : Layout.ChestCells) { Taken.Add(C); }
			for (const FIntPoint& C : Layout.LampCells) { Taken.Add(C); }
			for (const FIntPoint& C : Layout.HazardCells)
			{
				Taken.Add(C);
				for (int32 Index = 0; Index < 9; ++Index) { Open.Add(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)); }
			}
		}
		GloamSaltStair::FAsk Ask() const { return GloamSaltStair::FAsk{ Layout, Seed, Taken, Open, Layout.HazardCells }; }
	};

	bool Same(const GloamSaltStair::FPlan& A, const GloamSaltStair::FPlan& B)
	{
		if (A.Side != B.Side || A.Crust != B.Crust || A.Vanes != B.Vanes || A.Ships.Num() != B.Ships.Num() || A.Buried.Num() != B.Buried.Num()) { return false; }
		for (int32 Index = 0; Index < A.Ships.Num(); ++Index)
		{
			if (A.Ships[Index].Hull != B.Ships[Index].Hull || A.Ships[Index].Middle != B.Ships[Index].Middle || A.Ships[Index].Along != B.Ships[Index].Along || A.Ships[Index].bTurned != B.Ships[Index].bTurned) { return false; }
		}
		for (int32 Index = 0; Index < A.Buried.Num(); ++Index) { if (A.Buried[Index].What != B.Buried[Index].What || A.Buried[Index].Cell != B.Buried[Index].Cell) { return false; } }
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSaltFairTest, "Gloamdelve.Salt.EveryWarningCanBeLeft", GloamSaltStairTestsLocal::Flags)
bool FGloamSaltFairTest::RunTest(const FString& Parameters)
{
	using namespace GloamSaltStair;
	TestTrue(TEXT("All of them together"), AllFair());
	TestTrue(TEXT("The crust, from its middle"), SinkWarn >= GloamFair::Needs(GloamFair::OutOfLine(CellHalf)));
	TestTrue(TEXT("The boom, from its mast"), BoomWarn >= GloamFair::Needs(GloamFair::OutOfCircle(BoomReach)));
	TestTrue(TEXT("The nets"), NetWarn >= GloamFair::Needs(GloamFair::OutOfCircle(NetReach)));
	TestTrue(TEXT("The gun"), ShotWarn >= GloamFair::Needs(GloamFair::OutOfLine(ShotHalf)));
	TestTrue(TEXT("The powder"), PowderWarn >= GloamFair::Needs(GloamFair::OutOfCircle(PowderReach)));
	TestTrue(TEXT("The gust sings before it comes"), GustWarn >= 1.f && GustFirst > GustWarn + GustSeconds);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSaltCrustTest, "Gloamdelve.Salt.CrustHoldsTwoSteps", GloamSaltStairTestsLocal::Flags)
bool FGloamSaltCrustTest::RunTest(const FString& Parameters)
{
	using namespace GloamSaltStair;
	TestEqual(TEXT("It sinks at the third step"), HoldsNow(false), 3);
	TestEqual(TEXT("and holds twice as long after a night of frost"), HoldsNow(true), 6);
	TestEqual(TEXT("The hero counts once"), StepsOf(32.f, true), 1);
	TestEqual(TEXT("Small ones are too light"), StepsOf(LightBody - 1.f, false), 0);
	TestEqual(TEXT("Large ones count twice"), StepsOf(90.f, false), 2);
	// Corner to corner: it gives way behind whoever keeps walking, and before whoever follows.
	const float Left = CellHalf * 2.f * UE_SQRT_2 - StepEvery * (Holds - 1);
	TestTrue(TEXT("Whoever walks on is over before it goes"), Left / GloamFair::WalkSpeed < SinkWarn);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSaltPlanTest, "Gloamdelve.Salt.NoFloorIsCut", GloamSaltStairTestsLocal::Flags)
bool FGloamSaltPlanTest::RunTest(const FString& Parameters)
{
	using namespace GloamSaltStair;
	using namespace GloamSaltStairTestsLocal;
	int32 Ships[4] = {};
	int32 Hulls[static_cast<int32>(EHull::Count)] = {};
	int32 Finds[static_cast<int32>(EFind::Count)] = {};
	int32 Winds[Sides] = {};
	constexpr int32 Floors = 120;
	for (int32 Number = 1; Number <= Floors; ++Number)
	{
		const FFloor Floor(Number);
		const FAsk Ask = Floor.Ask();
		const FPlan Plan = Make(Ask);
		const FString Name = FString::Printf(TEXT("Number %d: "), Floor.Seed);
		TestEqual(Name + TEXT("keeps its promises"), Check(Ask, Plan), FString());
		TestTrue(Name + TEXT("the same number gives the same floor"), Same(Plan, Make(Ask)));
		++Ships[FMath::Min(Plan.Ships.Num(), 3)];
		++Winds[Plan.Side % Sides];
		TestTrue(Name + TEXT("crust enough to notice"), Plan.Crust.Num() >= LeastCrust && Plan.Crust.Num() < MostCrust + MostPatch);
		TestTrue(Name + TEXT("something to dig out"), Plan.Buried.Num() >= 3);
		TestEqual(Name + TEXT("each vane has a wall"), Plan.Vanes.Num(), Plan.VaneWalls.Num());
		for (const FShip& Ship : Plan.Ships) { ++Hulls[static_cast<int32>(Ship.Hull)]; }
		for (const FBuried& One : Plan.Buried) { ++Finds[static_cast<int32>(One.What)]; }

		// The grid of the game agrees when all the crust has gone and every ship and mound stands there.
		FGloamFloorInfo Info;
		Info.Floor = Floor.Layout.Floor;
		Info.Seed = Floor.Seed;
		Info.Width = Floor.Layout.Width;
		Info.Height = Floor.Layout.Height;
		Info.Cells = Floor.Layout.Cells;
		Info.Start = Floor.Layout.Start;
		Info.Exit = Floor.Layout.Exit;
		FGloamFlowGrid Grid;
		Grid.Load(Info);
		Grid.SetRoots(GloamLevels::Roots(Floor.Layout));
		for (const FIntPoint& C : Floor.Layout.HazardCells) { Grid.BlockCell(C); }
		if (!Grid.IsWhole(Info.Start)) { continue; }
		for (const FIntPoint& C : Plan.Crust) { Grid.BlockCell(C); }
		for (const FBuried& One : Plan.Buried) { if (One.Crust == INDEX_NONE && One.Ship == INDEX_NONE) { Grid.BlockCell(One.Cell); } }
		for (const FShip& Ship : Plan.Ships)
		{
			for (int32 Index = -1; Index <= 1; ++Index) { for (const int32 Side : { -1, 1 }) { Grid.BlockEdge(Ship.Cell(Index), Ship.Cell(Index) + FIntPoint(Ship.TallWay().X * Side, Ship.TallWay().Y * Side)); } }
		}
		TestTrue(Name + TEXT("everything can still be walked to"), Grid.IsWhole(Info.Start));
	}
	AddInfo(FString::Printf(TEXT("%d floors: %d without a ship, %d with one, %d with two, %d with three"), Floors, Ships[0], Ships[1], Ships[2], Ships[3]));
	TestEqual(TEXT("There is always a ship"), Ships[0], 0);
	TestTrue(TEXT("One, two and three of them all happen"), Ships[1] > 0 && Ships[2] > 0 && Ships[3] > 0);
	for (const int32 Count : Hulls) { TestTrue(TEXT("Every hull comes"), Count > 0); }
	for (const int32 Count : Finds) { TestTrue(TEXT("Every find comes"), Count > 0); }
	for (const int32 Count : Winds) { TestTrue(TEXT("The wind comes from every side"), Count > 0); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSaltShipTest, "Gloamdelve.Salt.ShipsKnowBowAndStern", GloamSaltStairTestsLocal::Flags)
bool FGloamSaltShipTest::RunTest(const FString& Parameters)
{
	using namespace GloamSaltStair;
	for (int32 Turn = 0; Turn < 4; ++Turn)
	{
		FShip Ship;
		Ship.Middle = FIntPoint(10, 10);
		Ship.Along = Turn < 2 ? FIntPoint(1, 0) : FIntPoint(0, 1);
		Ship.bTurned = Turn % 2 == 1;
		const FVector Bow = Ship.ToWorld(FVector::ZeroVector, FVector(400.0, 0.0, 0.0));
		const FIntPoint Cell = Ship.KeelCell(1) - Ship.Middle;
		TestTrue(TEXT("The cell of the bow lies where its things stand"), Bow.Equals(FVector(Cell.X * 400.0, Cell.Y * 400.0, 0.0), 1.0));
		const FVector Tall = Ship.ToWorld(FVector::ZeroVector, FVector(0.0, 200.0, 0.0));
		TestTrue(TEXT("The tall side is away from the camera"), Tall.X + Tall.Y > 199.0);
		TestTrue(TEXT("and TallWay says so"), Tall.Equals(FVector(Ship.TallWay().X * 200.0, Ship.TallWay().Y * 200.0, 0.0), 1.0));
	}
	for (const FHullPart& Part : HullParts())
	{
		TestTrue(TEXT("It stands on its ship or just before it"), FMath::Abs(Part.X) <= 700.f && FMath::Abs(Part.Y) <= 200.f);
		// The way along the keel: nothing blocks the middle, half a metre and the hero's own width to each side.
		if (Part.BlockX > 0.f) { TestTrue(FString(Part.Mesh) + TEXT(" leaves the way free"), Part.Y - Part.BlockY * 0.5f >= 32.f); }
	}
	for (int32 Hull = 0; Hull < static_cast<int32>(EHull::Count); ++Hull)
	{
		const EHull Which = static_cast<EHull>(Hull);
		TestEqual(TEXT("Rows stand in the order of the enum"), static_cast<int32>(Of(Which).Hull), Hull);
		TestFalse(TEXT("It has a name"), HullName(Which).IsEmpty());
		TestTrue(TEXT("What can be used says what it does"), Of(Which).Uses == 0 || (!HullVerb(Which).IsEmpty() && !HullLine(Which).IsEmpty()));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSaltFindsTest, "Gloamdelve.Salt.FindsAreFoundAgain", GloamSaltStairTestsLocal::Flags)
bool FGloamSaltFindsTest::RunTest(const FString& Parameters)
{
	using namespace GloamSaltStair;
	for (int32 Index = 0; Index < static_cast<int32>(EFind::Count); ++Index)
	{
		const EFind What = static_cast<EFind>(Index);
		TestEqual(TEXT("Rows stand in the order of the enum"), static_cast<int32>(Of(What).What), Index);
		TestEqual(TEXT("The word in a save leads back"), static_cast<int32>(FindOf(Of(What).Id)), Index);
		TestTrue(TEXT("It has a name, a chance and pulls"), !FindName(What).IsEmpty() && Of(What).Weight > 0 && Of(What).Pulls > 0);
	}
	TestEqual(TEXT("A word nobody knows"), static_cast<int32>(FindOf("Nonsense")), static_cast<int32>(EFind::Count));
	TestEqual(TEXT("No word at all"), static_cast<int32>(FindOf(nullptr)), static_cast<int32>(EFind::Count));
	for (int32 Seed = -5; Seed < 20; ++Seed) { TestFalse(TEXT("The log says something"), LogLine(Seed).IsEmpty()); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSaltLandTest, "Gloamdelve.Salt.TheRegionIsWhole", GloamSaltStairTestsLocal::Flags)
bool FGloamSaltLandTest::RunTest(const FString& Parameters)
{
	using namespace GloamSaltStair;
	TestTrue(TEXT("Always under the sky"), GloamBelow::IsAlwaysOpen(EGloamBiome::Salt));
	int32 Kinds = 0;
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
	{
		const FGloamFoeInfo& Foe = GloamRules::Foe(static_cast<EGloamFoeKind>(Index));
		Kinds += !Foe.bBoss && (Foe.BiomeMask & (1ull << GloamIndex(EGloamBiome::Salt))) != 0 ? 1 : 0;
	}
	TestTrue(TEXT("Seven kinds of foes at least"), Kinds >= 7);
	TestTrue(TEXT("Its crafting part"), GloamParts::OfRegion(EGloamBiome::Salt) == EGloamPart::StairSalt);
	TestTrue(TEXT("The region has its page"), GloamFieldBook::Find(GloamFieldBook::IdOf(EGloamBiome::Salt)) != nullptr);
	for (const FName& Id : { GloamFieldBook::Place::ThinCrust, GloamFieldBook::Place::Boom, GloamFieldBook::Place::Hulk }) { TestTrue(Id.ToString() + TEXT(" has a page"), GloamFieldBook::Find(Id) != nullptr); }
	for (const EGloamRoomSet Set : { EGloamRoomSet::StrandedShip, EGloamRoomSet::SaltMill, EGloamRoomSet::SaltPans, EGloamRoomSet::DigSite }) { TestTrue(TEXT("Its rooms are known"), GloamLayouts::LivesIn(Set, EGloamBiome::Salt)); }
	int32 States = 0;
	for (const GloamConditions::FRow& Row : GloamConditions::Rows()) { States += Row.Biome == EGloamBiome::Salt ? 1 : 0; }
	TestEqual(TEXT("Three states"), States, 3);
	const FWind Plain = WindIn(NAME_None);
	const FWind Dust = WindIn(TEXT("DustWind"));
	const FWind Film = WindIn(TEXT("Mirror"));
	TestTrue(TEXT("The dust has the strongest wind, the mirror the weakest"), Dust.Steady > Plain.Steady && Film.Steady < Plain.Steady && Film.Gust > Film.Steady);
	for (int32 Side = -9; Side < 17; ++Side) { TestTrue(TEXT("Every side is level and one long"), FMath::IsNearlyEqual(WayOf(Side).Size2D(), 1.0, 0.001) && WayOf(Side).Z == 0.0); }
	// The tiles the land lays itself are forgotten with the floor.
	SetTiles({ FIntPoint(3, 4) });
	TestTrue(TEXT("The builder leaves this one out"), OwnsTile(FIntPoint(3, 4)) && !OwnsTile(FIntPoint(4, 3)));
	SetTiles(TArray<FIntPoint>());
	TestFalse(TEXT("and lays it again on the next floor"), OwnsTile(FIntPoint(3, 4)));
	return true;
}

#endif
