#include "GloamRules.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Rules/GloamFinds.h"
#include "GloamHero.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCircuitProgression,"Gloamdelve.Vigil.CircuitProgression",EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamCircuitProgression::RunTest(const FString& Parameters)
{
	using namespace GloamRules;
	// Compare equal gear and the same build trained at 1.5 Insight per level.
	// Absolute weapon damage and enemy health still rise every floor.
	auto TargetTime=[](int32 Floor)
	{
		return double(GloamRules::FoeHealthScale(Floor))/(double(GloamRules::ItemOffence(Floor))*(1.+.015*(Floor-1)));
	};
	const double At100=TargetTime(100);
	float Previous=FoeHealthScale(99);
	for (int32 Floor=100; Floor<=900; ++Floor)
	{
		const float Current=FoeHealthScale(Floor);
		TestTrue(TEXT("Continuous health"),FMath::IsFinite(Current) && Current>Previous && Current<1.12*Previous);
		const double Relative=TargetTime(Floor)/At100;
		TestTrue(TEXT("No damage wall through two entire circuits"),Relative>=.99 && Relative<=1.42);
		TestTrue(TEXT("Defences keep pace"), FMath::IsNearlyEqual(FoeDamageScale(Floor)/ItemDefence(Floor),2.16f,.0001f));
		if (Floor%90==0 || Floor==100)
		{
			AddInfo(FString::Printf(TEXT("Floor %d, relative health per trained hit %.3f"),Floor,Relative));
		}
		Previous=Current;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFocusDrops,"Gloamdelve.Vigil.LootFocus",EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamFocusDrops::RunTest(const FString& Parameters)
{
	using namespace GloamFinds;
	using S=EGloamSlot;
	FGloamHeroSave Save;
	Save.HeroClass=EGloamHeroClass::Coralwright;
	Save.CurrentFloor=24;
	TestTrue(TEXT("Automatic on old saves"),Save.LootFocus==S::None);
	TestTrue(TEXT("Weapon fallback"),EyesOf(Save).CatchUp==S::Weapon);
	TestTrue(TEXT("Both rings supported"),ToggleFocus(Save,S::RingRight) && Save.LootFocus==S::RingLeft);
	TestTrue(TEXT("Toggle off"),ToggleFocus(Save,S::RingLeft) && Save.LootFocus==S::None);
	TestFalse(TEXT("Reject invalid entry"),ToggleFocus(Save,S::Count));
	Save.Worn.Add(S::Weapon,Roll(33,24,EGloamRarity::Etched,Save.HeroClass,nullptr,{},nullptr,S::Weapon));
	TestTrue(TEXT("Armor next"),EyesOf(Save).CatchUp==S::Chest);
	FRandomStream Rng(515865);
	FEyes Sample=EyesOf(Save);
	Sample.Focus=S::Boots;
	int32 Focused=0, Helped=0, Neutral=0;
	for (int32 I=0; I<50000; ++I)
	{
		switch (WeighSlot(Sample,Rng))
		{
			case S::Boots: ++Focused; break;
			case S::Chest: ++Helped; break;
			case S::None: ++Neutral; break;
			default: AddError(TEXT("Unexpected slot")); return false;
		}
	}
	TestTrue(TEXT("Chosen slot gets 24% of the draws"),Focused>11600 && Focused<12400);
	TestTrue(TEXT("Old gear receives some help"),Helped>11600 && Helped<12400);
	TestTrue(TEXT("More than half the draws remain unrestricted"),Neutral>25000);
	FGiver Chest;
	Chest.Kind=EGiver::Chest;
	Chest.Who=GloamDice::EWho::Chest;
	Chest.Count=2;
	FLoad Load;
	Load.Class=Save.HeroClass;
	Load.Floor=24;
	Load.Eyes=Sample;
	FKeeper Keeper;
	int32 Boots=0,OpenBoots=0;
	for (int32 I=0; I<720; ++I)
	{
		Load.Seed=1111+I*843;
		FLoad Free=Load;
		Free.Eyes.Focus=S::None;
		const FFound A=Open(Load,Chest,Keeper), B=Open(Free,Chest,Keeper);
		const FFound Repeat=Open(Load,Chest,Keeper);
		if (!TestEqual(TEXT("Same chest contents count"),A.Items.Num(),2) || A.Items.Num()!=B.Items.Num() || A.Items.Num()!=Repeat.Items.Num()) { return false; }
		for (int32 J=0; J<A.Items.Num(); ++J)
		{
			TestTrue(TEXT("No rarity inflation"),A.Items[J].Rarity==B.Items[J].Rarity);
			TestTrue(TEXT("Stable seeded focus"),A.Items[J].Base==Repeat.Items[J].Base && A.Items[J].Id==Repeat.Items[J].Id);
			Boots+=GloamRules::Fits(A.Items[J],S::Boots)?1:0;
			OpenBoots+=GloamRules::Fits(B.Items[J],S::Boots)?1:0;
		}
	}
	TestTrue(TEXT("Selected slot appears more often on actual drops"),Boots>OpenBoots+200);
	return true;
}
#endif
