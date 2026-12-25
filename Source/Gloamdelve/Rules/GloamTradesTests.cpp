#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamTypes.h"
#include "Rules/GloamCampRules.h"
#include "Rules/GloamKitchen.h"
#include "Rules/GloamLockFeel.h"
#include "Rules/GloamTrades.h"
#include "Rules/GloamTrails.h"

// The long trials, on thousands of real floors, are in Core/Trades. These look at what only the engine can say: names, text, saves.
namespace GloamTradesTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTradesTableTest, "Gloamdelve.Trades.Tables", GloamTradesTestsLocal::Flags)
bool FGloamTradesTableTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("trades"), GloamTrades::All().Num(), 6);
	TestEqual(TEXT("kinds of places"), GloamTrades::Kinds().Num(), 30);
	for (const GloamTrades::FKind& Kind : GloamTrades::Kinds())
	{
		if (!GloamTrades::Find(Kind.Trade)) { AddError(FString::Printf(TEXT("%s belongs to no trade"), *Kind.Id.ToString())); }
		if (Kind.Mesh.IsNone() || Kind.Gives.IsEmpty()) { AddError(FString::Printf(TEXT("%s has no mesh or no words"), *Kind.Id.ToString())); }
	}
	TestEqual(TEXT("visitors"), GloamCampRules::Visitors().Num(), 12);
	TestEqual(TEXT("dishes and brews"), GloamKitchen::Meals().Num(), 28);
	TestEqual(TEXT("beasts"), GloamTrails::Beasts().Num(), 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTradesSaveTest, "Gloamdelve.Trades.Save", GloamTradesTestsLocal::Flags)
bool FGloamTradesSaveTest::RunTest(const FString& Parameters)
{
	// An old hero has none of this: he knows nothing, and nothing breaks.
	FGloamHeroSave Old;
	Old.Trades.Repair();
	TestEqual(TEXT("an old hero knows nothing yet"), GloamTrades::GradeOf(Old.Trades, GloamTrades::Locks), 0);
	TestEqual(TEXT("and pays what everybody pays"), GloamTrades::PriceShare(Old.Trades), 1.f);

	FGloamTradesSave Save;
	GloamTrades::SetOwn(Save, GloamTrades::Bargaining, GloamTrades::Locks, false);
	GloamTrades::Learn(Save, GloamTrades::Bargaining, 1000);
	GloamTrades::Learn(Save, GloamTrades::Listening, 1000);
	TestEqual(TEXT("his own goes on to the top"), GloamTrades::GradeOf(Save, GloamTrades::Bargaining), GloamTrades::TopGrade);
	TestEqual(TEXT("others stop at three"), GloamTrades::GradeOf(Save, GloamTrades::Listening), GloamTrades::TopOfOthers);

	// A broken save is mended and stays below its limits.
	for (int32 Index = 0; Index < 60; ++Index) { Save.Lately.Add(FName(*FString::Printf(TEXT("Gone%d"), Index))); Save.Flasks.Add(TEXT("Gone")); }
	Save.Larder.Add(TEXT("Gone"), -4);
	Save.Repair();
	TestTrue(TEXT("lists are cut"), Save.Lately.Num() <= FGloamTradesSave::MostLately && Save.Flasks.Num() <= FGloamTradesSave::MostFlasks);
	TestTrue(TEXT("nobody has less than nothing"), GloamKitchen::Have(Save, TEXT("Gone")) >= 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTradesLockTest, "Gloamdelve.Trades.Locks", GloamTradesTestsLocal::Flags)
bool FGloamTradesLockTest::RunTest(const FString& Parameters)
{
	// Whoever lets go exactly there opens it at the first try; whoever lets go opposite does not.
	for (int32 Seed = 1; Seed < 60; ++Seed)
	{
		GloamLockFeel::FPick Pick;
		const GloamLockFeel::FLock Lock = GloamLockFeel::Make(Seed, 1, 1);
		Pick.Begin(Lock);
		GloamLockFeel::ESaid Said = GloamLockFeel::ESaid::Nothing;
		for (int32 Catch = 0; Catch < Lock.Catches && Said != GloamLockFeel::ESaid::Open; ++Catch)
		{
			const double At = FMath::DegreesToRadians(double(Lock.Places[Catch]));
			for (int32 Frame = 0; Frame < 30; ++Frame) { Pick.Step(FVector2D(FMath::Sin(At), FMath::Cos(At)), true, 0.016f); }
			for (int32 Frame = 0; Frame < 10 && Said != GloamLockFeel::ESaid::Open; ++Frame) { Said = Pick.Step(FVector2D::ZeroVector, true, 0.016f); }
		}
		if (Said != GloamLockFeel::ESaid::Open || Pick.Misses() > 0) { AddError(FString::Printf(TEXT("lock %d did not open"), Seed)); return false; }
	}
	return true;
}

namespace GloamTradesTestsLocal
{
	// A model of a hand: it sweeps, slows down where it hums, turns round when the hum grows weaker, notices the full hum a moment late,
	// and the thumb slips a little while it lets go.
	struct FHand { double Speed; double Reaction; double Slip; const TCHAR* Name; };
	struct FTried { double Opened = 0.0; double Median = 0.0; double Late = 0.0; };

	double Bell(FRandomStream& Rng) { double Sum = 0.0; for (int32 Index = 0; Index < 12; ++Index) { Sum += Rng.FRand(); } return Sum - 6.0; }

	FTried Try(const FHand& Hand, int32 Kind, int32 Tries)
	{
		using namespace GloamLockFeel;
		TArray<double> Times;
		for (int32 Seed = 0; Seed < Tries; ++Seed)
		{
			FRandomStream Rng(Seed * 31 + Kind);
			FPick Pick;
			Pick.Begin(Make(Seed * 101 + 5, Kind, Kind));
			const double Frame = Seed % 2 ? 1.0 / 60.0 : 1.0 / 30.0;
			double Clock = 0.0, At = 0.0, Way = Rng.FRand() < 0.5f ? 1.0 : -1.0, Rest = 0.25, Best = 0.0, Felt = -1.0, Wait = 0.0;
			ESaid Said = ESaid::Nothing;
			const auto Hold = [&](double Degrees) { const double Angle = FMath::DegreesToRadians(Degrees); return Pick.Step(FVector2D(FMath::Sin(Angle), FMath::Cos(Angle)), true, static_cast<float>(Frame)); };
			while (Clock < 60.0 && Said != ESaid::Open && Said != ESaid::Lost)
			{
				Clock += Frame;
				if (Rest > 0.0) { Rest -= Frame; Best = 0.0; Felt = -1.0; Said = Pick.Step(FVector2D::ZeroVector, true, static_cast<float>(Frame)); continue; }
				const double Hum = Pick.Hum();
				if (Hum > 0.8) { if (Felt < 0.0) { Felt = Clock; Wait = FMath::Max(0.08, Hand.Reaction * (1.0 + 0.3 * Bell(Rng))); } }
				else if (Felt >= 0.0) { Felt = -1.0; Way = -Way; Best = Hum; }                       // ran past it
				else if (Best > 0.2 && Hum < Best - 0.12) { Way = -Way; Best = Hum; }
				Best = FMath::Max(Best, Hum);
				if (Felt >= 0.0 && Clock - Felt > Wait)
				{
					At += Hand.Slip * Bell(Rng);
					for (double Slid = 0.0; Slid < Slack + 0.02; Slid += Frame) { Hold(At); }
					Rest = 0.28;
					continue;
				}
				At += Way * Hand.Speed * (Hum > 0.35 ? 0.42 : 1.0) * Frame;
				Said = Hold(At);
			}
			if (Said == ESaid::Open) { Times.Add(Clock); }
		}
		Times.Sort();
		FTried Out;
		Out.Opened = double(Times.Num()) / Tries;
		if (Times.Num() > 0) { Out.Median = Times[Times.Num() / 2]; Out.Late = Times[Times.Num() * 95 / 100]; }
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTradesLockHandsTest, "Gloamdelve.Trades.LockHands", GloamTradesTestsLocal::Flags)
bool FGloamTradesLockHandsTest::RunTest(const FString& Parameters)
{
	using namespace GloamTradesTestsLocal;
	// The plan asks for four to nine seconds, and for a jam or an alarm now and then.
	double Last = 1.1;
	for (const FHand& Hand : { FHand{ 95, 0.20, 3, TEXT("steady") }, FHand{ 140, 0.25, 5, TEXT("ordinary") }, FHand{ 170, 0.33, 8, TEXT("first time") } })
	{
		FTried All[3];
		const int32 Kinds[3] = { 0, 1, 3 };                     // two, three and four catches
		for (int32 Index = 0; Index < 3; ++Index)
		{
			All[Index] = Try(Hand, Kinds[Index], 1500);
			AddInfo(FString::Printf(TEXT("%ls hand, %d catches: %.1f%% opened, half within %.1f s, 95%% within %.1f s"), Hand.Name, Index + 2, 100.0 * All[Index].Opened, All[Index].Median, All[Index].Late));
		}
		TestTrue(FString(Hand.Name) + TEXT(": more catches are harder and take longer"), All[0].Median < All[1].Median && All[1].Median < All[2].Median && All[0].Opened >= All[2].Opened);
		TestTrue(FString(Hand.Name) + TEXT(": who is worse at it opens fewer"), All[2].Opened <= Last);
		Last = All[2].Opened;
		if (Hand.Speed == 140.0)
		{
			TestTrue(TEXT("an ordinary hand takes from about four to nine seconds"), All[0].Median >= 3.0 && All[2].Median <= 9.0);
			TestTrue(TEXT("it opens nearly all of the simple ones"), All[0].Opened >= 0.96);
			TestTrue(TEXT("and nearly all of the hard ones"), All[2].Opened >= 0.93);
		}
		if (Hand.Speed == 170.0)
		{
			TestTrue(TEXT("the first time it goes wrong now and then"), All[2].Opened >= 0.7 && All[2].Opened <= 0.93);
			TestTrue(TEXT("and takes no longer than the plan has it"), All[2].Median <= 9.3);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTradesKitchenTest, "Gloamdelve.Trades.Kitchen", GloamTradesTestsLocal::Flags)
bool FGloamTradesKitchenTest::RunTest(const FString& Parameters)
{
	int32 Alike = 0;
	for (const GloamKitchen::FMeal& Meal : GloamKitchen::Meals())
	{
		const FName Second = GloamKitchen::SecondOf(12345, Meal.Id);
		TestTrue(TEXT("the recipe makes the meal"), GloamKitchen::MealOf(12345, Meal.First, Second) == Meal.Id && GloamKitchen::MealOf(12345, Second, Meal.First) == Meal.Id);
		Alike += Second == GloamKitchen::SecondOf(54321, Meal.Id);
	}
	TestTrue(TEXT("another hero has other recipes"), Alike < GloamKitchen::Meals().Num() / 2);
	return true;
}

#endif
