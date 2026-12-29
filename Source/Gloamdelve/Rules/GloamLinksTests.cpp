#include "Rules/GloamLinks.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Rules/GloamCrossroads.h"
#include "Rules/GloamFinds.h"
#include "GloamRules.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVigilLinks,"Gloamdelve.Vigil.Crossroads",EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamVigilLinks::RunTest(const FString& Parameters)
{
	using namespace GloamLinks;
	using namespace GloamCrossroads;
	TSet<FName> Ids;
	TSet<FString> Titles;
	TSet<EGift> Effects;
	for (int32 I=0; I<GloamCount<EGloamHeroClass>(); ++I)
	{
		const auto Who=static_cast<EGloamHeroClass>(I);
		const auto& Kit=GloamRules::Class(Who);
		FGloamHeroSave Save;
		Save.HeroClass=Who;
		Save.MasteryPoints=Cost*PerClass;
		TestFalse(TEXT("Locked before spending"),Light(Save,0));
		for (const FGloamMasteryNode& Node:GloamRules::Masteries(Who))
		{
			const int32 Left=Needs-PointsIn(Save.Masteries,Who,Node.Branch);
			if (Left>0 && Node.Tier<3 && GloamRulesInner::MasteryOpen(Save.Masteries,Node))
			{
				Save.Masteries.Add(Node.Id,FMath::Min(Node.MaxRank,Left));
			}
		}
		const auto Original=Save.Masteries;
		TSet<int32> Pairs;
		for (int32 J=0;J<PerClass;++J)
		{
			const auto* Node=Row(Who,J);
			if (!TestNotNull(TEXT("Three nodes for every class"),Node)) { return false; }
			const FString At=Node->Id.ToString();
			Ids.Add(Node->Id);
			TestTrue(At+TEXT(" is available"),Node->Waits.IsEmpty() && !Node->Text.IsEmpty() && !Node->Name.IsEmpty());
			TestTrue(At+TEXT(" lights after two branches"),Light(Save,J));
			TestFalse(At+TEXT(" only once"),Light(Save,J));
			const auto* Link=Rule(Who,J);
			if (Who<EGloamHeroClass::Tidecaller)
			{
				TestNull(TEXT("Original heroes have bespoke passives"),Link);
				continue;
			}
			if (!TestNotNull(At,Link) || !TestTrue(At+TEXT(" valid slots"),Link->Start<8 && Link->End<8 && Link->Start!=Link->End)) { return false; }
			Titles.Add(FString(Link->Title));
			Effects.Add(Link->Gift);
			Pairs.Add(Link->Start*8+Link->End);
			const auto A=Kit.Spells[Link->Start];
			const auto B=Kit.Spells[Link->End];
			TestTrue(At+TEXT(" two active skills"),A!=B && A!=EGloamSpell::None && B!=EGloamSpell::None);
			TestTrue(At+TEXT(" tooltip"),Node->Text.ToString().Contains(GloamRules::Spell(A).Name.ToString()) && Node->Text.ToString().Contains(GloamRules::Spell(B).Name.ToString()));
			const uint8 Bit=uint8(1<<J);
			FSequence Seq;
			Seq.Released(Who,0,A,0.);
			Seq.Released(Who,Bit,B,1.);
			TestTrue(At+TEXT(" no disabled or reversed link"),Seq.Take()==0);
			Seq.Released(Who,Bit,A,2.);
			Seq.Released(Who,Bit,B,6.001);
			TestTrue(At+TEXT(" window elapsed"),Seq.Take()==0);
			Seq.Released(Who,Bit,A,7.);
			Seq.Released(Who,Bit,EGloamSpell::None,7.2);
			Seq.Released(Who,Bit,B,11.);
			TestTrue(At+TEXT(" inclusive deadline and single dispatch"),Seq.Take()==Bit && Seq.Take()==0);
			Seq.Released(Who,Bit,A,13.);
			Seq.Released(Who,Bit,B,16.99);
			TestTrue(At+TEXT(" cooldown"),Seq.Take()==0);
			Seq.Released(Who,Bit,A,16.995);
			Seq.Released(Who,Bit,B,17.);
			TestTrue(At+TEXT(" recharged"),Seq.Take()==Bit);
		}
		if (Who>=EGloamHeroClass::Tidecaller) { TestEqual(TEXT("Three different sequences"),Pairs.Num(),3); }
		TestTrue(TEXT("All three lit and paid for"),Lit(Save)==7 && Save.MasteryPoints==0);
		auto Repaired=Original;
		TestEqual(TEXT("Restored using existing mastery save format"),Keep(Save.Masteries,Who,Repaired),Cost*3);
		Repaired=Original;
		TestEqual(TEXT("Repair respects points"),Keep(Save.Masteries,Who,Repaired,Cost+1),Cost);
	}
	TestEqual(TEXT("180 separate save keys"),Ids.Num(),180);
	TestEqual(TEXT("165 named sequences"),Titles.Num(),165);
	TestEqual(TEXT("All effects used"),Effects.Num(),int32(EGift::Count));
	TestNull(TEXT("Invalid class"),Rule(EGloamHeroClass::Count,0));
	TestNull(TEXT("Invalid slot"),Rule(EGloamHeroClass::Tidecaller,3));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVigilTemper,"Gloamdelve.Vigil.Temper",EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamVigilTemper::RunTest(const FString& Parameters)
{
	using namespace GloamFinds;
	using S=EGloamSlot;
	for (int32 I=0; I<GloamCount<EGloamHeroClass>(); ++I)
	{
		FGloamHeroSave Hero;
		Hero.HeroClass=static_cast<EGloamHeroClass>(I);
		Hero.CurrentFloor=27;
		TestFalse(TEXT("Empty hands do not farm temper"),EyesOf(Hero).bFallenBehind);
		Hero.Worn.Add(S::Weapon,Roll(47,23,EGloamRarity::Etched,Hero.HeroClass,nullptr,{},nullptr,S::Weapon));
		FLoad Load;
		Load.Class=Hero.HeroClass;
		Load.Floor=Hero.CurrentFloor;
		Load.Eyes=EyesOf(Hero);
		TestTrue(TEXT("Entire loadout four floors behind"),Load.Eyes.bFallenBehind);
		TestTrue(TEXT("Give the first offer a chance"),Load.Eyes.Protection==S::None);
		++Hero.CurrentFloor;
		TestTrue(TEXT("If still behind the next offer includes the oldest armor"),EyesOf(Hero).Protection==S::Chest);
		--Hero.CurrentFloor;
		Hero.Worn.Add(S::Gloves,Roll(48,24,EGloamRarity::Etched,Hero.HeroClass,nullptr,{},nullptr,S::Gloves));
		TestFalse(TEXT("Recent equip opts out"),EyesOf(Hero).bFallenBehind);
		FGiver Chest;
		Chest.Kind=EGiver::Chest;
		Chest.Who=GloamDice::EWho::Chest;
		Chest.Count=2;
		FKeeper Keeper;
		for (int32 J=0;J<21;++J)
		{
			Load.Seed=42471+I*29+J*181;
			const FFound A=Open(Load,Chest,Keeper), B=Open(Load,Chest,Keeper);
			if (A.Items.Num()!=2 || B.Items.Num()!=2) { AddError(TEXT("Chest count")); return false; }
			const auto& Gift=A.Items[0];
			if (!TestTrue(TEXT("Seeded rescue weapon"),Tempered(Gift) && GloamRules::Fits(Gift,S::Weapon) && Gift.Id==B.Items[0].Id && Gift.ItemLevel==Load.Floor)) { return false; }
			FGloamItem Plain=Gift;
			Plain.Notes.RemoveAll([](const auto& Note){return Note.Kind==FName(TEXT("VigilTemper"));});
			const auto Now=GloamRules::BaseStats(Gift), Before=GloamRules::BaseStats(Plain);
			bool bScaled=false;
			for (int32 K=0;K<Now.Num();++K)
			{
				if (Now[K].Stat==EGloamStat::WeaponDamage) { bScaled=FMath::IsNearlyEqual(Now[K].Value/Before[K].Value,1.18f,.001f); }
			}
			TestTrue(TEXT("Damage bonus appears once"),bScaled);
		}
	}
	return true;
}
#endif
