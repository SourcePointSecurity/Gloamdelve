// Tests of the hired hands, 6-F6.
#include "Rules/GloamHire.h"

#include "GloamRules.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamHireTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using EKind = EGloamFoeKind;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHireContractTest, "Gloamdelve.Hire.Contract", GloamHireTestsLocal::Flags)
bool FGloamHireContractTest::RunTest(const FString& Parameters)
{
	using namespace GloamHireTestsLocal;
	using namespace GloamHire;
	FGloamHeroSave Hero;
	Hero.Filings = Fee(12) - 1;
	TestFalse(TEXT("Nobody works for less"), Take(Hero, EKind::ShieldBailiff, 12, 5));
	TestTrue(TEXT("And nothing has happened"), Hero.Filings == Fee(12) - 1 && HasRoom(Hero) && Hero.Hire.Hired == 0);
	Hero.Filings = Fee(12) * 3;
	TestFalse(TEXT("A Siltling is no worker"), Take(Hero, EKind::Siltling, 12, 5));
	TestTrue(TEXT("A Bailiff is"), Take(Hero, EKind::ShieldBailiff, 12, 5));
	TestTrue(TEXT("Paid once"), Hero.Filings == Fee(12) * 2 && Hero.Hire.Here.Num() == 1);
	TestFalse(TEXT("One contract at a time"), Take(Hero, EKind::DrownedDiver, 12, 5) || HasRoom(Hero));
	TestEqual(TEXT("Until the boss falls"), Part(Hero), 1);
	TestTrue(TEXT("Two for the fee of one"), Take(Hero, EKind::BombRunner, 12, -7, 2) && Hero.Hire.Here.Num() == 2 && Hero.Filings == Fee(12));
	TestTrue(TEXT("The runner has put the bomb down, and brings a thief"), KindOf(Hero.Hire.Here[0].Kind) == EKind::HookMan && KindOf(Hero.Hire.Here[1].Kind) == EKind::LampThief);
	TestFalse(TEXT("Two people, two names"), NameOf(Hero.Hire.Here[0]).EqualTo(NameOf(Hero.Hire.Here[1])));
	FGloamHiredHand Who;
	TestTrue(TEXT("One falls for good"), Fell(Hero, 0, &Who) && KindOf(Who.Kind) == EKind::HookMan && Hero.Hire.Here.Num() == 1 && Hero.Hire.Lost == 1);
	TestFalse(TEXT("Nobody falls twice"), Fell(Hero, 1));
	TestTrue(TEXT("Whoever has sworn nothing may take somebody along"), MayWalk(Hero));
#if __has_include("Rules/GloamVows.h")
	Part(Hero);
	FGloamVowOath Alone;
	Alone.Vow = TEXT("OwnFeet");
	Hero.Vows.Sworn.Add(Alone);
	Hero.Filings = Fee(12);
	TestFalse(TEXT("Whoever swore to go alone does not hire anybody"), MayWalk(Hero) || Take(Hero, EKind::HookMan, 12, 5));
	TestEqual(TEXT("And keeps his money"), Hero.Filings, Fee(12));
#endif
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHireStrengthTest, "Gloamdelve.Hire.Strength", GloamHireTestsLocal::Flags)
bool FGloamHireStrengthTest::RunTest(const FString& Parameters)
{
	using namespace GloamHireTestsLocal;
	using namespace GloamHire;
	for (const EKind Each : { EKind::ShieldBailiff, EKind::BrassUsher, EKind::TideCantor, EKind::DrownedDiver, EKind::WickPriest, EKind::HookMan, EKind::LampThief })
	{
		TestTrue(TEXT("The word leads back to the kind"), KindOf(WordOf(Each)) == Each);
		TestTrue(TEXT("His mate works too"), !WordOf(MateOf(Each)).IsNone());
		TestTrue(TEXT("Everybody has something to say"), !Greeting(Each).IsEmpty() && !Farewell(Each).IsEmpty() && !LastWords(Each).IsEmpty());
		for (const int32 Floor : { 7, 25, 60, 100 })
		{
			const float Blow = GloamRules::Foe(Each).Damage * GloamRules::FoeDamageScale(Floor) * DamageShare(Each, Floor);
			const float Health = GloamRules::Foe(Each).Health * GloamRules::FoeHealthScale(Floor) * HealthShare(Each, Floor);
			TestTrue(*FString::Printf(TEXT("Twelve blows fell a common foe on floor %d"), Floor), FMath::IsNearlyEqual(62.f * GloamRules::FoeHealthScale(Floor) / Blow, BlowsToFell, 0.1f));
			TestTrue(*FString::Printf(TEXT("Twelve blows of a common foe fell him on floor %d"), Floor), FMath::IsNearlyEqual(Health / (13.f * GloamRules::FoeDamageScale(Floor)), BlowsToFall, 0.1f));
		}
	}
	TestTrue(TEXT("The fee grows with the floor"), Fee(1) == FeeAtOne && Fee(40) > Fee(10) && Fee(10) > Fee(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHireRepairTest, "Gloamdelve.Hire.Repair", GloamHireTestsLocal::Flags)
bool FGloamHireRepairTest::RunTest(const FString& Parameters)
{
	using namespace GloamHireTestsLocal;
	FGloamHeroSave Hero;
	for (const TCHAR* Kind : { TEXT("HookMan"), TEXT("SomebodyLater"), TEXT("LampThief"), TEXT("HookMan") })
	{
		FGloamHiredHand One;
		One.Kind = FName(Kind);
		One.Called = 99;
		Hero.Hire.Here.Add(One);
	}
	Hero.Hire.Lost = 50;
	GloamHire::Repair(Hero);
	TestTrue(TEXT("Two at most, and only those that are known"), Hero.Hire.Here.Num() == 2 && Hero.Hire.Here[1].Kind == FName(TEXT("LampThief")));
	TestTrue(TEXT("Numbers within reason"), Hero.Hire.Here[0].Called < GloamHire::Names && Hero.Hire.Lost <= Hero.Hire.Hired);
	const FGloamHeroSave Once = Hero;
	GloamHire::Repair(Hero);
	TestTrue(TEXT("Twice changes nothing"), Hero.Hire.Here.Num() == Once.Hire.Here.Num() && Hero.Hire.Hired == Once.Hire.Hired);
	return true;
}

#endif
