// Console commands for the second calling, so that it can be shown without choosing anything by hand. They change the hero
// that is being played: use Gloam.PlayAs first, which makes a throw-away one.
#include "Rules/GloamCalling.h"

#if !UE_BUILD_SHIPPING

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamPaths.h"

#include "HAL/IConsoleManager.h"

namespace GloamCallingCommands
{
	template <typename TEnum>
	bool ReadWord(const FString& Word, TEnum& Out)
	{
		const int64 Value = StaticEnum<TEnum>()->GetValueByNameString(Word);
		if (Value < 0 || Value >= GloamCount<TEnum>()) { return false; }
		Out = static_cast<TEnum>(Value);
		return true;
	}

	template <typename TEnum>
	FString NameOf(TEnum Value) { return StaticEnum<TEnum>()->GetNameStringByValue(static_cast<int64>(Value)); }

	UGloamHero* HeroOrWord(UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { UE_LOG(LogGloam, Warning, TEXT("Gloam.Calling: no hero is being played")); }
		return Hero;
	}

	void Pairs(const TArray<FString>& Args, UWorld* World)
	{
		for (const GloamCalling::FPair& Row : GloamCalling::Pairs())
		{
			UE_LOG(LogGloam, Display, TEXT("%s + %s = %s, cost x%.2f, damage x%.2f. %s"), *NameOf(Row.First), *NameOf(Row.Second), *Row.Name.ToString(), Row.Gauge, Row.Damage, *Row.Knot.ToString());
		}
	}

	void Show(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = HeroOrWord(World);
		if (!Hero) { return; }
		const FGloamHeroSave& Data = Hero->Data();
		UE_LOG(LogGloam, Display, TEXT("CALLING level %d, %d spell points free of %d ever given, second calling %s (%s), a change costs %d of %d filings"), Data.Level, Data.SpellPoints,
			GloamCalling::SpellPointsFor(Data), Data.Calling < EGloamHeroClass::Count ? *NameOf(Data.Calling) : TEXT("none"), *GloamCalling::Of(Data).Name.ToString(), GloamCalling::Cost(Data), Data.Filings);
		for (int32 Place = 0; Place < GloamCalling::Places; ++Place)
		{
			const EGloamSpell Spell = Hero->SecondOn(Place);
			if (Spell == EGloamSpell::None) { continue; }
			const int32 Rank = Data.SpellRanks.FindRef(Spell);
			const FGloamSpellNumbers Plain = GloamRules::SpellNumbers(Spell, Rank);
			const FGloamSpellNumbers Lent = GloamRules::Tuned(Data, Spell, Rank);
			UE_LOG(LogGloam, Display, TEXT("  %d: %s rank %d of %d, path %d, cost %.1f (own class %.1f), damage %.2f (own class %.2f)"), Place + 1, *NameOf(Spell), Rank,
				GloamCalling::TopRank(Data, Spell), Hero->PathOf(Spell), Lent.Mana, Plain.Mana, Lent.Damage, Plain.Damage);
		}
	}

	// Gloam.Calling.Choose <class> [three skills] [rank]. Level and filings are given when they are missing.
	void Choose(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroOrWord(World);
		if (!Hero) { return; }
		EGloamHeroClass Which = EGloamHeroClass::Count;
		if (Args.Num() == 0 || !ReadWord(Args[0], Which))
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Calling.Choose <Wizard|Bellwarden|Harrier|Wickblade|Clockwright> [skill skill skill] [rank]"));
			return;
		}
		TArray<EGloamSpell> Three;
		int32 Rank = 1;
		for (int32 Index = 1; Index < Args.Num(); ++Index)
		{
			EGloamSpell Spell = EGloamSpell::None;
			if (Args[Index].IsNumeric()) { Rank = FMath::Clamp(FCString::Atoi(*Args[Index]), 1, GloamCalling::TopBorrowed); }
			else if (ReadWord(Args[Index], Spell)) { Three.Add(Spell); }
			else { UE_LOG(LogGloam, Warning, TEXT("Gloam.Calling.Choose: there is no skill %s"), *Args[Index]); }
		}
		for (const EGloamSpell Each : GloamCalling::Lends(Which))
		{
			if (Three.Num() < GloamCalling::Places && !GloamCalling::IsGreat(Each)) { Three.AddUnique(Each); }
		}

		FGloamHeroSave Copy = Hero->Data();
		if (Copy.Level < GloamCalling::FirstLevel)
		{
			Copy.Level = GloamCalling::FirstLevel;
			Hero->LoadFrom(Copy);                       // gives the points of those levels
		}
		const bool bDone = Hero->Change([Which, &Three](FGloamHeroSave& Data)
		{
			const int32 Lacks = FMath::Max(GloamCalling::PriceOf(Data, Which, Three) - Data.Filings, 0);
			Data.Filings += Lacks;
			if (GloamCalling::Choose(Data, Which, Three)) { return true; }
			Data.Filings -= Lacks;
			return false;
		});
		if (!bDone)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Calling.Choose: %s"), *GloamCalling::WhyNot(Hero->Data(), Which, Three).ToString());
			return;
		}
		for (const EGloamSpell Each : Three)
		{
			while (Hero->Data().SpellRanks.FindRef(Each) < Rank && Hero->SpendSpellPoint(Each)) {}
		}
		Show(Args, World);
	}

	void Points(const TArray<FString>& Args, UWorld* World)
	{
		for (const int32 Level : { 1, 10, 29, 30, 31, 40, 50, 60 })
		{
			FGloamHeroSave Data;
			Data.Level = Level;
			Data.PointsGivenTo = Level;
			UE_LOG(LogGloam, Display, TEXT("level %d: %d spell points in all"), Level, GloamCalling::SpellPointsFor(Data));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs PairsCommand(TEXT("Gloam.Calling.Pairs"), TEXT("Lists the twenty pairs with their factors and knots"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Pairs));
	FAutoConsoleCommandWithWorldAndArgs ShowCommand(TEXT("Gloam.Calling.Show"), TEXT("What the hero has borrowed, with cost and damage beside those of the first class"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Show));
	FAutoConsoleCommandWithWorldAndArgs ChooseCommand(TEXT("Gloam.Calling.Choose"), TEXT("Gloam.Calling.Choose <class> [skill skill skill] [rank]: changes the hero; level 30 and the filings are given"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Choose));
	FAutoConsoleCommandWithWorldAndArgs PointsCommand(TEXT("Gloam.Calling.Points"), TEXT("Spell points a hero has been given by some levels"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Points));
}
#endif
