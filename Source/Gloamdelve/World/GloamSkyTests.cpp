// Automation tests of the open sky (5-D3) and the weather (5-F3). They need no world, no map and no content:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Sky; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Foes/GloamFoeTools.h"
#include "World/GloamLayout.h"
#include "World/GloamLayoutShapes5.h"
#include "World/GloamLevels.h"
#include "World/GloamSkyRules.h"

namespace GloamSkyTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr EGloamFloorStyle Styles[] = { EGloamFloorStyle::Rings, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Causeways };

	void MarkEdges(FGloamLayout& Layout, const TArray<FIntPoint>& Edges)
	{
		for (const FIntPoint& C : Edges) { Layout.Cells[C.Y * Layout.Width + C.X] = EGloamCell::Blocked; }
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSkyEdgesTest, "Gloamdelve.Sky.EdgesTakeNoFloor", GloamSkyTestsLocal::Flags)
bool FGloamSkyEdgesTest::RunTest(const FString& Parameters)
{
	using namespace GloamSkyTestsLocal;
	int32 Taken = 0;
	int32 Alone = 0;
	int32 Deep = 0;
	int32 Changed = 0;
	int32 NearNook = 0;
	int32 Bare = 0;
	int32 Seen = 0;
	int32 OverTheDeep = 0;
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		const FGloamLayout Layout = GloamLayouts::Make(Seed * 7919, Styles[Seed % 2], 6 + Seed % 20, EGloamBiome::DrownedHalls);
		const TArray<FIntPoint> Edges = GloamSkyRules::Edges(Layout, Seed);
		Changed += Edges == GloamSkyRules::Edges(Layout, Seed) ? 0 : 1;
		// The Islands of round five take the place of any style and stand over the deep like a causeway: an edge all round already.
		if (Layout.Style == EGloamFloorStyle::Causeways) { ++OverTheDeep; TestEqual(TEXT("Ground over the deep is an edge already"), Edges.Num(), 0); }
		else { Bare += Edges.Num() == 0 ? 1 : 0; }
		const TSet<FIntPoint> All(Edges);
		Alone += All.Num() == Edges.Num() ? 0 : 1;
		for (const FIntPoint& C : Edges)
		{
			++Seen;
			Taken += Layout.At(C) == EGloamCell::Void ? 0 : 1;
			Deep += Layout.Levels.LevelOf(C) == 0 ? 0 : 1;
			for (const FGloamNook& Nook : Layout.Secrets)
			{
				if (!Nook.IsValid()) { continue; }
				NearNook += FMath::Max(FMath::Abs(Nook.Door.X - C.X), FMath::Abs(Nook.Door.Y - C.Y)) <= 1 ? 1 : 0;
			}
		}
	}
	TestTrue(TEXT("There are edges at all"), Seen > 200);
	TestTrue(TEXT("Most of these floors have walls to open"), OverTheDeep < 15);
	TestEqual(TEXT("Every floor with walls under open sky has some"), Bare, 0);
	TestEqual(TEXT("Only rock is opened, never a cell one walks on"), Taken, 0);
	TestEqual(TEXT("No cell twice"), Alone, 0);
	TestEqual(TEXT("Lower levels keep their walls"), Deep, 0);
	TestEqual(TEXT("The same number gives the same edge"), Changed, 0);
	TestEqual(TEXT("The wall of a hidden room stays"), NearNook, 0);
	// Asked for by name: the number alone may make another shape of it, or one half with walls, and those do have an edge to open.
	const GloamLevels::FForce Flat(1);
	const GloamShapes5::FForce Shape(EGloamShape5::Causeways);
	const FGloamLayout Pads = GloamLayouts::Make(4711, EGloamFloorStyle::Causeways, 12, EGloamBiome::DrownedHalls);
	TestTrue(TEXT("It is a causeway"), Pads.Style == EGloamFloorStyle::Causeways);
	TestEqual(TEXT("A causeway is an edge already"), GloamSkyRules::Edges(Pads, 5).Num(), 0);
	TestEqual(TEXT("and an empty plan has none"), GloamSkyRules::Edges(FGloamLayout(), 5).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSkyGapsTest, "Gloamdelve.Sky.GapsAreInTheRail", GloamSkyTestsLocal::Flags)
bool FGloamSkyGapsTest::RunTest(const FString& Parameters)
{
	using namespace GloamSkyTestsLocal;
	int32 Wrong = 0;
	int32 AtStart = 0;
	int32 None = 0;
	int32 Changed = 0;
	int32 Masts = 0;
	int32 BadMast = 0;
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		FGloamLayout Layout = GloamLayouts::Make(Seed * 6007, Styles[Seed % 3], 6 + Seed % 20, EGloamBiome::KelpGardens);
		const TArray<FIntPoint> Edges = GloamSkyRules::Edges(Layout, Seed);
		MarkEdges(Layout, Edges);
		const TSet<FIntPoint> Cells(Edges);
		const TMap<FIntPoint, uint8> Gaps = GloamSkyRules::Gaps(Layout, Cells, Seed);
		Changed += Gaps.OrderIndependentCompareEqual(GloamSkyRules::Gaps(Layout, Cells, Seed)) ? 0 : 1;
		None += Gaps.Num() == 0 ? 1 : 0;
		for (const TPair<FIntPoint, uint8>& Gap : Gaps)
		{
			AtStart += FMath::Max(FMath::Abs(Gap.Key.X - Layout.Start.X), FMath::Abs(Gap.Key.Y - Layout.Start.Y)) <= 1 ? 1 : 0;
			for (int32 Side = 0; Side < 4; ++Side)
			{
				if ((Gap.Value & GloamSkyRules::SideBit[Side]) == 0) { continue; }
				const FIntPoint Next = Gap.Key + GloamSkyRules::Ways[Side];
				Wrong += Layout.IsOpen(Gap.Key) && !Layout.IsOpen(Next) && (Layout.Style == EGloamFloorStyle::Causeways || Cells.Contains(Next)) ? 0 : 1;
			}
		}
		for (const FIntPoint& Mast : GloamSkyRules::Masts(Layout, Seed))
		{
			++Masts;
			BadMast += Layout.IsOpen(Mast) && Mast != Layout.Start && Mast != Layout.Exit && !Layout.ChestCells.Contains(Mast) ? 0 : 1;
		}
	}
	TestEqual(TEXT("A gap is where a rail was"), Wrong, 0);
	TestEqual(TEXT("None where one arrives"), AtStart, 0);
	TestTrue(TEXT("Nearly every floor has one"), None <= 3);
	TestEqual(TEXT("The same number gives the same gaps"), Changed, 0);
	TestTrue(TEXT("Masts stand somewhere"), Masts > 20);
	TestEqual(TEXT("but in nobody's way"), BadMast, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSkyRulesTest, "Gloamdelve.Sky.WeatherHasRules", GloamSkyTestsLocal::Flags)
bool FGloamSkyRulesTest::RunTest(const FString& Parameters)
{
	using namespace GloamSkyRules;
	TestEqual(TEXT("Fire in the rain lasts half as long"), Stay(EGloamWeather::Rain, EGloamElement::Ember, 6.f), 3.f);
	TestEqual(TEXT("and in a storm"), Stay(EGloamWeather::Storm, EGloamElement::Ember, 6.f), 3.f);
	TestEqual(TEXT("A second longer in the sun"), Stay(EGloamWeather::HotSun, EGloamElement::Ember, 6.f), 7.f);
	TestTrue(TEXT("where puddles dry"), Stay(EGloamWeather::HotSun, EGloamElement::Brine, 6.f) < 6.f);
	TestEqual(TEXT("Clear weather changes nothing"), Stay(EGloamWeather::None, EGloamElement::Ember, 6.f), 6.f);
	TestEqual(TEXT("Nothing stays nothing"), Stay(EGloamWeather::HotSun, EGloamElement::Ember, 0.f), 0.f);
	TestTrue(TEXT("Rain and storm make wet, snow does not"), Weather(EGloamWeather::Rain).bWet && Weather(EGloamWeather::Storm).bWet && !Weather(EGloamWeather::Snow).bWet);
	TestEqual(TEXT("Fog: six meters"), Weather(EGloamWeather::Fog).Sight, 600.f);
	TestEqual(TEXT("A number out of nowhere is clear weather"), Weather(static_cast<EGloamWeather>(200)).Lux, 1.f);
	for (int32 Index = 1; Index < static_cast<int32>(EGloamWeather::Count); ++Index) { TestFalse(TEXT("Every weather says what it does"), RuleOf(static_cast<EGloamWeather>(Index)).IsEmpty()); }
	for (int32 Index = 1; Index < static_cast<int32>(EGloamSkyLight::Count); ++Index)
	{
		const FLight& Row = Light(static_cast<EGloamSkyLight>(Index));
		TestTrue(TEXT("Every hour has a light from above"), Row.KeyLux > 0.f && Row.FillLux > 0.f && Row.Pitch < -10.f && Row.Pitch > -85.f);
	}

	const FVector Wind(200.0, 0.0, 0.0);
	TestTrue(TEXT("The wind has a slow shot"), Carry(Wind, 300.f).X > 90.0);
	TestTrue(TEXT("and not a fast one"), Carry(Wind, 1500.f).IsNearlyZero());
	TestTrue(TEXT("Fire goes with it, puddles stay"), GloamSkyRules::Drift(Wind, EGloamElement::Ember).X > 30.0 && GloamSkyRules::Drift(Wind, EGloamElement::Brine).IsZero());
	for (float Clock = 0.f; Clock < 60.f; Clock += 0.5f) { TestTrue(TEXT("A gust has its limits"), Gust(Clock) > 0.65f && Gust(Clock) < 1.25f); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSkyStrikeTest, "Gloamdelve.Sky.LightningIsFair", GloamSkyTestsLocal::Flags)
bool FGloamSkyStrikeTest::RunTest(const FString& Parameters)
{
	using namespace GloamSkyRules;
	TestTrue(TEXT("One can walk out of the mark"), GloamFair::Needs(GloamFair::OutOfCircle(StrikeReach)) <= StrikeWarn);
	TArray<FTall> All = { { FVector(500.0, 0.0, 0.0), 160.f }, { FVector(100.0, 0.0, 0.0), 160.f }, { FVector(900.0, 0.0, 0.0), 240.f }, { FVector(5000.0, 0.0, 0.0), 900.f } };
	TestEqual(TEXT("The highest in reach"), Highest(All, FVector::ZeroVector, StrikeFrom), 2);
	All.RemoveAt(2);
	TestEqual(TEXT("The nearest of equals"), Highest(All, FVector::ZeroVector, StrikeFrom), 1);
	TestEqual(TEXT("Nobody there"), Highest(All, FVector(0.0, 90000.0, 0.0), StrikeFrom), static_cast<int32>(INDEX_NONE));
	TestTrue(TEXT("A mast is above everybody who walks"), MastHigh > 300.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSkyOverTest, "Gloamdelve.Sky.OnlySmallOnesGoOver", GloamSkyTestsLocal::Flags)
bool FGloamSkyOverTest::RunTest(const FString& Parameters)
{
	using namespace GloamSkyRules;
	const float Small = GloamRules::Foe(EGloamFoeKind::Siltling).CapsuleRadius;
	TestTrue(TEXT("A push takes a small one over"), GoesOver(Small, 400.f, false));
	TestFalse(TEXT("A nudge does not"), GoesOver(Small, PushOver - 1.f, false));
	TestFalse(TEXT("An elite holds on"), GoesOver(Small, 900.f, true));
	TestFalse(TEXT("A large one is too heavy"), GoesOver(200.f, 900.f, false));
	for (int32 Hour = 0; Hour < static_cast<int32>(EGloamSkyLight::Count); ++Hour)
	{
		for (int32 Sky = 0; Sky < static_cast<int32>(EGloamWeather::Count); ++Sky)
		{
			for (int32 Kind = 0; Kind < GloamCount<EGloamFoeKind>(); ++Kind)
			{
				const float Taste = FoeTaste(static_cast<EGloamSkyLight>(Hour), static_cast<EGloamWeather>(Sky), static_cast<EGloamFoeKind>(Kind));
				if (Taste <= 0.f || Taste > 3.f || (Hour == 0 && Taste != 1.f)) { AddError(FString::Printf(TEXT("Taste %.2f of kind %d in hour %d and weather %d"), Taste, Kind, Hour, Sky)); }
			}
		}
	}
	return true;
}

#endif
