// Tests of what is passed on: a young one from the den (6-B3) and the cards of heroes ashore (6-G6).
#include "Rules/GloamAshorePass.h"
#include "Rules/GloamDenYoung.h"

#include "Misc/AutomationTest.h"
#include "Rules/GloamTrails.h"
#include "Rules/GloamYoung.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamPassedOnTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	bool Known(FName Card) { return Card != FName(TEXT("Gone")); }
	FGloamAshore Ashore(uint32 Number, const TCHAR* Origin, const TCHAR* Habit)
	{
		FGloamAshore Out;
		Out.Id = FGuid(Number, 1, 1, 1);
		Out.Origin = FName(Origin);
		Out.Habit = FName(Habit);
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDenYoungTest, "Gloamdelve.Den.Young", GloamPassedOnTestsLocal::Flags)
bool FGloamDenYoungTest::RunTest(const FString& Parameters)
{
	using EKind = EGloamFoeKind;
	for (const EKind Body : { EKind::RustBoar, EKind::GutterEel, EKind::LanternCrab, EKind::StarOwl, EKind::KelpHound, EKind::CinderMoth, EKind::MirrorEelet, EKind::InkRay })
	{
		const FGloamYoungOne One = GloamDenYoung::Roll(77, Body, EGloamBiome::DrownedHalls);
		TestTrue(TEXT("Eight of the ten have a kind"), GloamYoung::Kind(One.Kind) != nullptr);
		TestTrue(TEXT("It is no egg, and it is somebody"), One.EggFloors == 0 && !One.Name.IsEmpty() && GloamYoung::Trait(One.TraitA) && GloamYoung::Trait(One.TraitB) && GloamYoung::Colour(One.Colour));
	}
	TestTrue(TEXT("Herons and urchins stay where they are"), GloamDenYoung::KindOf(EKind::GlassHeron).IsNone() && GloamDenYoung::KindOf(EKind::GlassUrchin).IsNone());
	TestTrue(TEXT("The same floor, the same one"), GloamDenYoung::Roll(5, EKind::StarOwl, EGloamBiome::StarVault).Name == GloamDenYoung::Roll(5, EKind::StarOwl, EGloamBiome::StarVault).Name);
	FGloamHeroSave Hero;
	const FName Beast = TEXT("ThreadOwl");
	TestFalse(TEXT("Without a kennel there is nowhere to take it"), GloamDenYoung::Waits(Hero, Beast, EKind::StarOwl, 0));
	TestTrue(TEXT("With one there is"), GloamDenYoung::Waits(Hero, Beast, EKind::StarOwl, 1));
	Hero.Trades.Beasts.Add(Beast, GloamTrails::Seen | GloamTrails::Calmed);
	GloamDenYoung::Taken(Hero, Beast);
	TestTrue(TEXT("Once for each beast"), !GloamDenYoung::Waits(Hero, Beast, EKind::StarOwl, 1) && GloamDenYoung::Waits(Hero, TEXT("SaltHound"), EKind::KelpHound, 1));
	TestEqual(TEXT("The other notes stay"), Hero.Trades.Beasts.FindRef(Beast), static_cast<int32>(GloamTrails::Seen | GloamTrails::Calmed | GloamTrails::YoungTaken));
	for (int32 Index = 0; Index < GloamYoung::Places(1); ++Index) { GloamYoung::Take(Hero, GloamDenYoung::Roll(Index, EKind::KelpHound, EGloamBiome::Maw), 1); }
	TestFalse(TEXT("A full kennel is full"), GloamDenYoung::Waits(Hero, TEXT("SaltHound"), EKind::KelpHound, 1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAshorePassTest, "Gloamdelve.Ashore.PassOn", GloamPassedOnTestsLocal::Flags)
bool FGloamAshorePassTest::RunTest(const FString& Parameters)
{
	using namespace GloamPassedOnTestsLocal;
	const TArray<FGloamAshore> All = { Ashore(1, TEXT("Diver"), TEXT("Packrat")), Ashore(2, TEXT("Nobody"), TEXT("Dancer")), Ashore(3, TEXT("Gone"), TEXT("Gone")) };
	FGloamHeroSave Hero;
	Hero.Id = FGuid(9, 1, 1, 1);
	Hero.HeroSeed = -12345;
	Hero.Life.Origins.Cards = { TEXT("Clerk"), TEXT("Smith"), TEXT("Nobody") };
	TestTrue(TEXT("His card lies there"), GloamAshore::PassOrigin(All, Hero, &Known) && Hero.Life.Origins.Cards[1] == FName(TEXT("Diver")));
	TestTrue(TEXT("The others stay"), Hero.Life.Origins.Cards.Num() == 3 && Hero.Life.Origins.Cards[0] == FName(TEXT("Clerk")) && Hero.Life.Origins.Cards[2] == FName(TEXT("Nobody")));
	TestFalse(TEXT("Looking again changes nothing"), GloamAshore::PassOrigin(All, Hero, &Known));
	TestTrue(TEXT("The page knows who"), GloamAshore::PassedBy(All, Hero, TEXT("Diver")) == &All[0] && !GloamAshore::PassedBy(All, Hero, TEXT("Clerk")) && !GloamAshore::PassedBy(All, Hero, TEXT("Nobody")));

	FGloamHeroSave Again = Hero;
	Again.Life.Origins.At = 1;
	Again.Life.Origins.Cards = { TEXT("Clerk"), TEXT("Smith"), TEXT("Nobody") };
	TestFalse(TEXT("Three others are three others"), GloamAshore::PassOrigin(All, Again, &Known));
	FGloamHeroSave Himself = Hero;
	Himself.Id = All[0].Id;
	Himself.Life.Origins.Cards = { TEXT("Clerk"), TEXT("Smith"), TEXT("Nobody") };
	TestFalse(TEXT("Nobody inherits from himself"), GloamAshore::PassOrigin(All, Himself, &Known));

	Hero.Life.Origin = TEXT("Diver");
	Hero.Life.HabitCards.Cards = { TEXT("Hasty"), TEXT("Thorough"), TEXT("Lucky") };
	TestTrue(TEXT("Then his habit"), GloamAshore::PassHabit(All, Hero, &Known) && Hero.Life.HabitCards.Cards.Last() == FName(TEXT("Packrat")) && !GloamAshore::PassHabit(All, Hero, &Known));
	FGloamHeroSave Other = Hero;
	Other.Life.Origin = TEXT("Clerk");
	Other.Life.HabitCards.Cards = { TEXT("Hasty") };
	TestFalse(TEXT("Not for somebody from elsewhere"), GloamAshore::PassHabit(All, Other, &Known));
	FGloamLifeHabit Has;
	Has.Level = 10;
	Hero.Life.Habits.Add(Has);
	Hero.Life.HabitCards.Cards = { TEXT("Hasty") };
	TestFalse(TEXT("Only the first habit"), GloamAshore::PassHabit(All, Hero, &Known));
	TestTrue(TEXT("What would be passed on"), GloamAshore::HabitToPass(Hero).IsNone());
	Has.Habit = TEXT("Dancer");
	Hero.Life.Habits.Add(Has);
	TestTrue(TEXT("The first that is one"), GloamAshore::HabitToPass(Hero) == FName(TEXT("Dancer")));
	return true;
}

#endif
