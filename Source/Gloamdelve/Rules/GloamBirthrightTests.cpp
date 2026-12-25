// What the joining of round six tied together: origins with the harbour, the forge and the young animals, a fourth card, and the doctor's scars.
#include "GloamRules.h"
#include "Misc/AutomationTest.h"
#include "Rules/GloamBirthright.h"
#include "Rules/GloamForge.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamYoung.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamBirthrightTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FGloamHeroSave Born(const TCHAR* Origin, int32 Seed = 77)
	{
		FGloamHeroSave Out;
		Out.HeroSeed = Seed;
		Out.Level = 10;
		Out.DeepestFloor = 10;
		Out.Filings = 1000000;
		Out.Pack.SetNum(GloamConst::PackSize);
		Out.Life.Origin = FName(Origin);
		GloamBirthright::Give(Out);
		return Out;
	}

	bool MovesIn(FGloamHeroSave& Hero, const TCHAR* Id, int32 Step)
	{
		FGloamHomePerson& New = Hero.Home.People.AddDefaulted_GetRef();
		New.Id = FName(Id);
		New.Where = GloamHome::Waits;
		const bool bIn = GloamHome::TakeIn(Hero, New.Id);
		if (FGloamHomePerson* State = GloamHome::StateOf(Hero, FName(Id))) { State->Step = Step; }
		return bIn;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBirthrightOriginsTest, "Gloamdelve.Birthright.Origins", GloamBirthrightTestsLocal::Flags)
bool FGloamBirthrightOriginsTest::RunTest(const FString& Parameters)
{
	using namespace GloamBirthrightTestsLocal;
	GloamBirthright::Introduce();
	// The other parts speak for themselves when a game begins (UGloamTradeHands, UGloamCrossings, UGloamPowers).
	for (const EGloamLifeNeed Need : { EGloamLifeNeed::Beds, EGloamLifeNeed::Forge, EGloamLifeNeed::Beasts }) { TestTrue(TEXT("beds, forge and beasts are there"), GloamLife::IsThere(Need)); }

	const FGloamHeroSave Friend = Born(TEXT("BeastFriend"));
	const FGloamHeroSave Same = Born(TEXT("BeastFriend"));
	const FGloamHeroSave Clerk = Born(TEXT("Clerk"));
	TestEqual(TEXT("one young animal"), Friend.Company.Young.Num(), 1);
	TestTrue(TEXT("it walks along"), Friend.With == EGloamCompanion::Young);
	TestTrue(TEXT("no egg"), Friend.Company.Young.Num() == 1 && GloamYoung::StageOf(Friend.Company.Young[0]) >= 1);
	TestTrue(TEXT("the same one for the same hero"), Same.Company.Young.Num() == 1 && Friend.Company.Young.Num() == 1 && Same.Company.Young[0].Kind == Friend.Company.Young[0].Kind);
	TestEqual(TEXT("nobody else has one"), Clerk.Company.Young.Num(), 0);
	TestTrue(TEXT("he leaves the filings of animals"), !GloamBirthright::TakesFilings(Friend, EGloamFoeKind::KelpHound) && GloamBirthright::TakesFilings(Friend, EGloamFoeKind::BrassUsher));
	TestTrue(TEXT("others do not"), GloamBirthright::TakesFilings(Clerk, EGloamFoeKind::KelpHound));

	FGloamHeroSave Smith = Born(TEXT("Apprentice"));
	TestTrue(TEXT("the forge below"), GloamForge::OpenAt(Smith, false) && GloamForge::OpenAt(Clerk, true) && !GloamForge::OpenAt(Clerk, false));
	GloamForge::FPlan Plan;
	Plan.Frame = TEXT("ReadingHood");
	Plan.Core = TEXT("HallBrass");
	Smith.Parts.Add(EGloamPart::HallBrass, 100);
	const FGloamItem First = GloamForge::Forge(Smith, Plan);
	const FGloamItem Second = GloamForge::Forge(Smith, Plan);
	TestTrue(TEXT("his first piece is cursed"), First.IsValid() && GloamForge::IsCursed(First));
	TestTrue(TEXT("a quick one after it is not"), Second.IsValid() && !GloamForge::IsCursed(Second));

	FGloamHeroSave Nobody = Born(TEXT("Nobody"));
	FGloamHeroSave Somebody = Born(TEXT("Clerk"));
	for (FGloamHeroSave* Each : { &Nobody, &Somebody }) { for (const FName Id : GloamHome::MeetsOf(Each->HeroSeed)) { GloamHome::Meet(*Each, Id); } }
	TestTrue(TEXT("somebody was met"), Nobody.Home.People.Num() > 0 && Nobody.Home.People.Num() == Somebody.Home.People.Num());
	for (const FGloamHomePerson& One : Nobody.Home.People) { TestEqual(TEXT("a step cooler"), One.Step, -1); }
	for (const FGloamHomePerson& One : Somebody.Home.People) { TestEqual(TEXT("as always"), One.Step, 0); }
	TestEqual(TEXT("the raft child has a bed more"), GloamHome::BedsOf(Born(TEXT("RaftChild"))), GloamHome::BedsOf(Clerk) + 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBirthrightHouseTest, "Gloamdelve.Birthright.House", GloamBirthrightTestsLocal::Flags)
bool FGloamBirthrightHouseTest::RunTest(const FString& Parameters)
{
	using namespace GloamBirthrightTestsLocal;
	GloamBirthright::Introduce();
	FGloamHeroSave Hero = Born(TEXT("Clerk"));
	TestEqual(TEXT("three cards"), GloamLife::HabitCards(Hero).Num(), 3);
	FGloamHeroSave Heard = Born(TEXT("Clerk"));
	TestTrue(TEXT("Bettany moves in"), MovesIn(Heard, TEXT("Bettany"), GloamHome::Highest));
	TestEqual(TEXT("four with Bettany"), GloamLife::HabitCards(Heard).Num(), 4);

	TestTrue(TEXT("the doctor moves in"), MovesIn(Heard, TEXT("Pallas"), GloamHome::Highest));
	const FName Id(TEXT("BurnedHand"));
	TestFalse(TEXT("no scar, nothing to open"), GloamLife::DeepenScar(Heard, Id));
	FGloamLifeScar Scar;
	Scar.Scar = Id;
	Heard.Life.Scars.Add(Scar);
	const FGloamLifeNow Before = GloamLife::Of(Heard);
	TestTrue(TEXT("opened again"), GloamLife::DeepenScar(Heard, Id) && GloamLife::IsDeep(Heard, Id));
	TestFalse(TEXT("only once"), GloamLife::DeepenScar(Heard, Id));
	const FGloamLifeNow After = GloamLife::Of(Heard);
	if (TestTrue(TEXT("the same lines"), Before.Effects.Num() > 0 && Before.Effects.Num() == After.Effects.Num()))
	{
		float Moved = 0.f;
		for (int32 Index = 0; Index < Before.Effects.Num(); ++Index) { Moved += FMath::Abs(After.Effects[Index].Value) - FMath::Abs(Before.Effects[Index].Value); }
		TestTrue(TEXT("both sides grew"), Moved > 0.f);
	}
	TestTrue(TEXT("once in a descent"), GloamHome::Use(Heard, TEXT("Scar")) && !GloamHome::Use(Heard, TEXT("Scar")));
	TestTrue(TEXT("healed, and nothing stays behind"), GloamLife::HealScar(Heard, Id) && !GloamLife::IsDeep(Heard, Id) && Heard.Life.Scars.Num() == 0);
	return true;
}

#endif
