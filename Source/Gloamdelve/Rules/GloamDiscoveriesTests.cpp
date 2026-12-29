#include "Rules/GloamDiscoveries.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamSkillHits.h"
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDiscoveriesTest,"Gloamdelve.Elements.Discoveries",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamDiscoveriesTest::RunTest(const FString& Parameters)
{
	using namespace GloamDiscoveries;
	FGloamFloorInfo Here;
	TestFalse(TEXT("Before arrival"),Eligible(Here,false));
	Here.Floor = 4;
	TestTrue(TEXT("An ordinary foe"),Eligible(Here,false));
	TestFalse(TEXT("Summoned copies"),Eligible(Here,true));
	Here.bPractice = true;
	TestFalse(TEXT("Raft"),Eligible(Here,false));
	Here.bPractice = false;
	Here.Style = EGloamFloorStyle::Mooring;
	TestFalse(TEXT("Harbour"),Eligible(Here,false));
	TestNull(TEXT("A water shock is not also a discovered pair"),FromEvent(TEXT("Shock")));

	FGloamHeroSave Save;
	Save.Id = FGuid::NewGuid();
	Save.HeroName = TEXT("Prism");
	Save.HeroSeed = 3001;
	Save.HeroClass = EGloamHeroClass::Wizard;
	Save.Level = 35;
	UGloamHero* Owner = NewObject<UGloamHero>(GetTransientPackage());
	UGloamHero* Full = NewObject<UGloamHero>(GetTransientPackage());
	Owner->LoadFrom(Save);
	GloamLife::Count(Save,TEXT("React.Shock"), 64);
	FGloamLens Spare;
	Spare.Kind = EGloamLens::Long;
	Save.Lenses.Init(Spare,GloamConst::LensTray);
	Full->LoadFrom(Save);
	TestEqual(TEXT("Old water history earns no lenses"),Total(Full->Data()),0);
	TestEqual(TEXT("Full tray is represented"),Full->Data().Lenses.Num(),GloamConst::LensTray);

	int32 N = 0;
	int32 Value = Full->Data().Filings;
	TSet<FName> Keys;
	for (const auto& Pair : GloamElements::All())
	{
		++N;
		const auto* Other = GloamElements::Find(Pair.B,Pair.A);
		TestTrue(TEXT("Stored event resolves once"),FromEvent(Event(Pair))==&Pair && Other==&Pair);
		if (!Other) { return false; }
		Keys.Add(Event(Pair));
		TestTrue(TEXT("Standard bonus"),FMath::IsNearlyEqual(Extra(Pair,1.f), Pair.Extra));
		TestTrue(TEXT("Daily doubles the bonus"),FMath::IsNearlyEqual(Extra(Pair,2.f),2.f*Pair.Extra));
		TestTrue(TEXT("Daily text reflects damage"),Hint(Pair.A,Pair.B,2.f).Contains(
			FString::Printf(TEXT("+%d%%"),FMath::RoundToInt(Pair.Extra*200.f))));
		const auto Winner = Record(*Owner,Pair);
		const auto Packed = Record(*Full,Pair);
		TestEqual(TEXT("First encounter"),Winner.Number,N);
		TestEqual(TEXT("Tray space does not change progress"),Packed.Number,N);
		TestTrue(TEXT("Same seed, same gift"),Winner.Gift==Packed.Gift);
		TestEqual(TEXT("No filings for ordinary lens"),Winner.Filings,0);
		TestTrue(TEXT("Notice includes reaction"),Notice(Pair,Winner).ToString().Contains(Pair.Name));
		TestTrue(TEXT("Exactly every fifth discovery"),Winner.Gift.IsValid()==(N%Interval==0));
		if (Winner.Gift.IsValid())
		{
			const int32 Quality = 1+(N-5)/10;
			TestEqual(TEXT("Milestone quality"),Winner.Gift.Quality,Quality);
			TestEqual(TEXT("Tray compensation"),Packed.Filings,GloamRules::GrindPrice(Quality));
			Value += Packed.Filings;
		}
		TestEqual(TEXT("Reverse order never pays"),Record(*Owner,*Other).Number,0);
		TestEqual(TEXT("Repeated full tray never pays"),Record(*Full,*Other).Filings,0);
		TestEqual(TEXT("Tally is per hero and order-independent"),Times(Owner->Data(),*Other),2);
		TestEqual(TEXT("One lens per milestone"),Owner->Data().Lenses.Num(),N/5);
		TestEqual(TEXT("Filled tray stays full"),Full->Data().Lenses.Num(),GloamConst::LensTray);
		TestEqual(TEXT("Filing total"),Full->Data().Filings,Value);
	}
	TestEqual(TEXT("All saved keys distinct"),Keys.Num(),45);
	TestNull(TEXT("No default pin"), Pinned(Owner->Data()));
	TestFalse(TEXT("No pin on two equal elements"), TogglePin(*Owner,EGloamElement::Earth,EGloamElement::Earth));
	for (const auto& Pair : GloamElements::All())
	{
		EGloamElement Lead = EGloamElement::Count;
		TestTrue(TEXT("Pin any pair"), TogglePin(*Owner,Pair.B,Pair.A));
		TestTrue(TEXT("Pin preserves first element"), Pinned(Owner->Data(),&Lead)==&Pair && Lead==Pair.B);
		TestTrue(TEXT("Reverse unpins"),TogglePin(*Owner,Pair.A,Pair.B) && Pinned(Owner->Data())==nullptr);
	}
	const auto* Sand = GloamElements::Find(EGloamElement::Earth,EGloamElement::Wind);
	TogglePin(*Owner,EGloamElement::Force,EGloamElement::Ember);
	TogglePin(*Owner,EGloamElement::Earth,EGloamElement::Wind);
	TestTrue(TEXT("One pin per hero, no progress changed"),Pinned(Owner->Data())==Sand && !Pinned(Full->Data()) && Total(Owner->Data())==45);
	// Save the whole hero through the engine's tagged property serializer.
	TArray<uint8> Bytes;
	FGloamHeroSave Original = Owner->Data(), Back;
	{
		FMemoryWriter Memory(Bytes,true);
		FObjectAndNameAsStringProxyArchive Writer(Memory,false);
		FGloamHeroSave::StaticStruct()->SerializeTaggedProperties(Writer,reinterpret_cast<uint8*>(&Original),FGloamHeroSave::StaticStruct(),nullptr);
	}
	{
		FMemoryReader Memory(Bytes,true);
		FObjectAndNameAsStringProxyArchive Reader(Memory,false);
		FGloamHeroSave::StaticStruct()->SerializeTaggedProperties(Reader,reinterpret_cast<uint8*>(&Back),FGloamHeroSave::StaticStruct(),nullptr);
		TestFalse(TEXT("Clean read"),Reader.IsError());
	}
	Owner->LoadFrom(Back);
	TestTrue(TEXT("Pinned pair survives tagged save and load"), Pinned(Owner->Data())==Sand);
	TestEqual(TEXT("All discoveries survive save and reopen"),Total(Owner->Data()),45);
	TestEqual(TEXT("All nine rewards survive save and reopen"),Owner->Data().Lenses.Num(),9);
	for (const auto& Pair : GloamElements::All())
	{
		TestEqual(TEXT("No reward on reload"),Record(*Owner,Pair).Number,0);
		TestEqual(TEXT("One more use after reload"),Times(Owner->Data(),Pair),3);
	}
	TestTrue(TEXT("No rerolls"),Owner->Data().Lenses==Original.Lenses);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPaletteTest, "Gloamdelve.Elements.EveryClassEveryPair",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamPaletteTest::RunTest(const FString& Parameters)
{
	using E = EGloamElement;
	using L = EGloamLens;
	using S = EGloamSpell;
	static_assert(static_cast<int32>(L::Guard)==14, "Keep old lens ids stable.");
	TestTrue(TEXT("No lens for an empty element"),GloamRules::LensForElement(E::Count)==L::None);
	int32 OrderedPairs = 0;
	for (const S Skill : {S::SeedBurst, S::ArcKnife, S::ForgeBlow, S::HoundCall})
	{
		const bool bWeapon = Skill==S::ArcKnife || Skill==S::ForgeBlow;
		const E Mature = Skill==S::ArcKnife ? E::Volt : E::Ember;
		TestTrue(TEXT("Unlensed opening strike"),GloamRules::HitElement(Skill,4,E::Count)==E::Force);
		TestTrue(TEXT("Unlensed third hit"),GloamRules::HitElement(Skill,4,E::Count,true)==(bWeapon?Mature:E::Force));
		TestTrue(TEXT("Rank five conversion"),GloamRules::HitElement(Skill,5,E::Count)==Mature);
		for (int32 J=0; J<GloamCount<E>(); ++J)
		{
			const E Tint=static_cast<E>(J);
			for (const int32 Rank : {1,4,5,10,40})
			{
				TestTrue(TEXT("Lens before rank and cadence"),GloamRules::HitElement(Skill,Rank,Tint)==Tint && GloamRules::HitElement(Skill,Rank,Tint,true)==Tint);
			}
		}
	}
	for (int32 I=0; I<GloamCount<EGloamHeroClass>(); ++I)
	{
		FGloamHeroSave Save;
		Save.Id = FGuid::NewGuid();
		Save.HeroClass = static_cast<EGloamHeroClass>(I);
		const auto& ClassInfo = GloamRules::Class(Save.HeroClass);
		Save.HeroName = ClassInfo.Name.ToString();
		Save.HeroSeed = I+1;
		Save.Level = 35;
		UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
		const S First = ClassInfo.Spells[0];
		S Other = S::None;
		for (S Skill : ClassInfo.Spells)
		{
			if (Skill!=First && GloamRules::DealsHarm(Skill)) { Other=Skill; break; }
		}
		if (!GloamRules::DealsHarm(First) || Other==S::None) { AddError(Save.HeroName+TEXT(" is short an attack")); return false; }
		Save.SpellRanks.Add(First,1);
		Save.SpellRanks.Add(Other,1);
		Save.Filings = GloamCount<E>()*GloamRules::GrindPrice(1);
		Hero->LoadFrom(Save);
		for (int32 J=0; J<GloamCount<E>(); ++J)
		{
			const E Element = static_cast<E>(J);
			const L Kind = GloamRules::LensForElement(Element);
			const auto& Info = GloamRules::Lens(Kind);
			if (Kind==L::None || Info.Element!=Element || !Hero->GrindLens(Kind))
			{
				AddError(Save.HeroName+TEXT(" could not grind lens ")+Info.Name.ToString());
				return false;
			}
			for (S Skill : ClassInfo.Spells)
			{
				TestTrue(TEXT("Only attacks can be converted"), GloamRules::LensFits(Kind,Skill)==GloamRules::DealsHarm(Skill));
			}
		}
		TestEqual(TEXT("Pell charges for ten lenses"),Hero->Data().Filings,0);
		const auto Equip = [&](S Skill,E Element)
		{
			const L Wanted = GloamRules::LensForElement(Element);
			const int32 Slot = Hero->Data().Lenses.IndexOfByPredicate([Wanted](const FGloamLens& Glass){return Glass.Kind==Wanted;});
			return Hero->SetLens(Skill,0,Slot);
		};
		for (const auto& Pair : GloamElements::All())
		{
			for (int32 Reverse=0; Reverse<2; ++Reverse)
			{
				const E A = Reverse ? Pair.B : Pair.A;
				const E B = Reverse ? Pair.A : Pair.B;
				const FString Where = FString::Printf(TEXT("%s / %s / %d"),*Save.HeroName,Pair.Name,Reverse);
				if (!Equip(First,A) || !Equip(Other,B)) { AddError(Where+TEXT(" could not fit both lenses")); return false; }
				FGloamLensEffect X,Y;
				const auto N1 = GloamRules::Tuned(Hero->Data(),First,1,&X);
				const auto N2 = GloamRules::Tuned(Hero->Data(),Other,1,&Y);
				if (X.Element!=A || Y.Element!=B || GloamElements::Find(X.Element,Y.Element)!=&Pair ||
					X.DamageScale<=1.f || Y.DamageScale<=1.f || N1.Damage<=0.f || N2.Damage<=0.f)
				{
					AddError(Where+TEXT(" element pair or damage failed"));
					return false;
				}
				if (!Hero->TakeLens(First,0) || !Hero->TakeLens(Other,0) || Hero->Data().Lenses.Num()!=GloamCount<E>())
				{
					AddError(Where+TEXT(" did not recover ten loose lenses"));
					return false;
				}
				++OrderedPairs;
			}
		}
	}
	TestEqual(TEXT("60 classes, 45 pairs, both orders"),OrderedPairs,5400);
	return true;
}
#endif
