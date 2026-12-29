// A hundred floors on paper, for every class: what is found, how much of it is worn, and how long the hero and his foes last with it.
// The heroes wear what they find and nothing else. No raising, no craft, no tides: whoever uses the bench is stronger than these.
#include "Misc/AutomationTest.h"
#include "Gloamdelve.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Rules/GloamFinds.h"

namespace GloamDescentLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using GloamFinds::EGiver;
	using GloamFinds::FGiver;

	constexpr int32 Floors = 100;
	constexpr int32 Heroes = 16;                         // of each class
	constexpr int32 Band = 10;
	constexpr int32 Bands = Floors / Band;
	constexpr double Better = 0.01;                      // whoever sees less than this in the numbers does not change

	struct FBand
	{
		int32 Finds = 0;
		int32 Worn = 0;                                  // finds that were better than what he had on
		int32 Dry = 0;                                   // the longest way without one, in floors
		int32 Of[GloamCount<EGloamRarity>()] = {};
		double Fell = 0.0;                               // seconds of plain blows for a foe of middling size
		double Last = 0.0;                               // blows of such a foe until the hero falls
		double Rank = 0.0;
		double Behind = 0.0;                             // floors by which what he wears is older than where he stands
	};

	// About how a floor is filled: foes for its budget, an elite for every nine of them, two chests and a bounty. A boss has half the crowd.
	TArray<FGiver> Fill(int32 Floor)
	{
		TArray<FGiver> Out;
		const bool bBoss = Floor % GloamConst::BossEvery == 0;
		const int32 Foes = FMath::RoundToInt32(GloamRules::FoeBudget(Floor) / (bBoss ? 3.2f : 1.6f));
		for (int32 Index = 1; Index <= Foes; ++Index)
		{
			FGiver& One = Out.AddDefaulted_GetRef();
			One.Which = Index;
			One.Kind = Floor > 1 && Index % 9 == 0 ? EGiver::Elite : EGiver::Foe;
		}
		if (bBoss)
		{
			FGiver& One = Out.AddDefaulted_GetRef();
			One.Which = 1000;
			One.Kind = EGiver::Boss;
		}
		for (int32 Index = 0; Index < (bBoss ? 1 : 2); ++Index)
		{
			FGiver& One = Out.AddDefaulted_GetRef();
			One.Who = GloamDice::EWho::Chest;
			One.Which = Index;
			One.Kind = EGiver::Chest;
			One.Count = 2;
		}
		return Out;
	}

	double Score(const FGloamHeroSave& Hero)
	{
		const FGloamSheet Sheet = GloamRules::BuildSheet(Hero, {});
		return 0.6 * FMath::Loge(FMath::Max(1.0, static_cast<double>(Sheet.DamagePerSecond))) + 0.4 * FMath::Loge(FMath::Max(1.0, static_cast<double>(Sheet.Toughness)));
	}

	bool TryOn(FGloamHeroSave& Hero, const FGloamItem& Item, double& Now)
	{
		EGloamSlot Best = EGloamSlot::None;
		double Most = Now + Better;
		for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
		{
			const EGloamSlot Slot = static_cast<EGloamSlot>(Index);
			if (!GloamRules::Fits(Item, Slot)) { continue; }
			FGloamHeroSave With = Hero;
			With.Worn.Add(Slot, Item);
			if (const double Is = Score(With); Is > Most) { Most = Is; Best = Slot; }
		}
		if (Best == EGloamSlot::None) { return false; }
		Hero.Worn.Add(Best, Item);
		Now = Most;
		return true;
	}

	void Grow(FGloamHeroSave& Hero, float Xp)
	{
		Hero.Xp += Xp;
		while (Hero.Xp >= GloamRules::XpToNext(Hero.Level)) { Hero.Xp -= GloamRules::XpToNext(Hero.Level); ++Hero.Level; }
		const int32 Gained = Hero.Level - 1;
		Hero.Attributes.Add(EGloamAttribute::Insight, 5 + Gained * 3 / 2);
		Hero.Attributes.Add(EGloamAttribute::Vigor, 5 + Gained);
		Hero.Attributes.Add(EGloamAttribute::Clarity, 5);
		Hero.Attributes.Add(EGloamAttribute::Reflex, 5 + Gained / 2);
		Hero.SpellRanks.Add(GloamRules::Class(Hero.HeroClass).Spells[0], FMath::Min(20, 1 + Gained / 5));
	}

	void Go(EGloamHeroClass Class, int32 Seed, FBand (&Out)[Bands], bool bTrace=false)
	{
		const FGloamClassInfo& Info = GloamRules::Class(Class);
		FGloamHeroSave Hero;
		Hero.HeroClass = Class;
		Hero.HeroSeed = Seed;
		Hero.Level = 1;
		Hero.Buttons = { Info.Spells[1], Info.Spells[2], Info.Spells[3], EGloamSpell::None, EGloamSpell::None };
		Hero.Worn.Add(EGloamSlot::Weapon, GloamRulesInner::PlainItem(Info.StartWeapon, 1));
		Grow(Hero, 0.f);
		int32 Without = 0;
		for (int32 Floor = 1; Floor <= Floors; ++Floor)
		{
			Hero.CurrentFloor = Hero.DeepestFloor = Floor;
			FBand& Row = Out[(Floor - 1) / Band];
			const FGloamSheet Sheet = GloamRules::BuildSheet(Hero, {});
			Row.Fell += 46.0 * GloamRules::FoeHealthScale(Floor) / FMath::Max(0.1f, Sheet.DamagePerSecond);
			Row.Last += Sheet.Toughness / (9.0 * GloamRules::FoeDamageScale(Floor));
			for (const TPair<EGloamSlot, FGloamItem>& One : Hero.Worn) { Row.Behind += static_cast<double>(Floor - One.Value.ItemLevel) / Hero.Worn.Num(); }

			GloamFinds::FLoad Load;
			Load.Seed = GloamDice::Number(Seed, GloamDice::EWho::Foe, Floor);
			Load.Floor = Floor;
			Load.bBossFloor = Floor % GloamConst::BossEvery == 0;
			Load.Class = Class;
			Load.Luck = Sheet.Luck;
			Load.Eyes = GloamFinds::EyesOf(Hero);
			const TArray<FGiver> Givers = Fill(Floor);
			GloamFinds::FKeeper Keeper;
			Keeper.Fill(Load, Givers);
			double Now = Score(Hero);
			bool bAny = false;
			FString Choices;
			const double StartedAt=Now;
			const bool bReview=bTrace && Without>=3;
			for (const FGiver& Giver : Givers)
			{
				for (const FGloamItem& Item : GloamFinds::Open(Load, Giver, Keeper).Items)
				{
					++Row.Finds;
					++Row.Of[GloamIndex(Item.Rarity)];
					if (bReview && Giver.Kind==EGiver::Chest)
					{
						const auto* Base=GloamRules::FindBase(Item.Base);
						if (Base)
						{
							const FGloamItem* Worn=Hero.Worn.Find(Base->Slot);
							FGloamHeroSave Try=Hero;
							Try.Worn.Add(Base->Slot,Item);
							Choices+=FString::Printf(TEXT("  %s%d%s vs %s%d@%d%s %.4f"),
								*Item.Base.ToString(),GloamIndex(Item.Rarity),GloamFinds::Tempered(Item)?TEXT("+"):TEXT(""),
								Worn?*Worn->Base.ToString():TEXT("-"),Worn?GloamIndex(Worn->Rarity):0,Worn?Worn->ItemLevel:0,
								Worn && GloamFinds::Tempered(*Worn)?TEXT("+"):TEXT(""),Score(Try)-Now);
						}
					}
					Row.Rank += GloamRarityRank(Item.Rarity);
					if (TryOn(Hero, Item, Now)) { ++Row.Worn; bAny = true; }
				}
			}
			Without = bAny ? 0 : Without + 1;
			Row.Dry = FMath::Max(Row.Dry, Without);
			if (bReview)
			{
				UE_LOG(LogGloam,Display,TEXT("FIND-DIAG %d floor %d gap %d gain %.3f stale %d slot %d%s"),Seed,Floor,Without,Now-StartedAt,
					Load.Eyes.bFallenBehind,GloamIndex(Load.Eyes.Protection),*Choices);
			}
			// Half of the crowd's budget again comes from elites, events and what the floors' ends give.
			Grow(Hero, 1.35f * 5.f * GloamRules::FoeBudget(Floor) * GloamRules::FoeXpScale(Floor));
		}
	}
}

// A shorter reproducer for a late-game equipment plateau. This runs the
// same rolled gear, decisions and pass condition as the full class sweep.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDryRunTest,"Gloamdelve.Finds.LateGear",GloamDescentLocal::Flags)
bool FGloamDryRunTest::RunTest(const FString& Parameters)
{
	using namespace GloamDescentLocal;
	FBand Sum[Bands];
	for (int32 Seed=1;Seed<=Heroes;++Seed) { Go(EGloamHeroClass::Orchidist,7000+Seed*131,Sum,true); }
	for (int32 I=0;I<Bands;++I)
	{
		TestTrue(FString::Printf(TEXT("Useful find within four floors across band %d (worst %d)"),I+1,Sum[I].Dry),Sum[I].Dry<=4);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDescentTest, "Gloamdelve.Finds.HundredFloors", GloamDescentLocal::Flags)
bool FGloamDescentTest::RunTest(const FString& Parameters)
{
	using namespace GloamDescentLocal;
	for (int32 Who = 0; Who < GloamCount<EGloamHeroClass>(); ++Who)
	{
		const EGloamHeroClass Class = static_cast<EGloamHeroClass>(Who);
		const FString Name = GloamRules::Class(Class).Name.ToString();
		FBand Sum[Bands];
		for (int32 Seed = 1; Seed <= Heroes; ++Seed) { Go(Class, 7000 + Seed * 131, Sum); }
		double LastRank = -1.0;
		for (int32 Index = 0; Index < Bands; ++Index)
		{
			const FBand& Row = Sum[Index];
			const double Visits = Heroes * Band;
			const double Share = static_cast<double>(Row.Worn) / FMath::Max(1, Row.Finds);
			const double Rank = Row.Rank / FMath::Max(1, Row.Finds);
			FString Line = FString::Printf(TEXT("%s, floors %d to %d: %.1f finds a floor, %.0f%% of them worn (%.1f a floor, at most %d floors without), worn things %.1f floors old, a foe falls in %.1f s, he stands %.1f blows, finds:"),
				*Name, Index * Band + 1, (Index + 1) * Band, Row.Finds / Visits, 100.0 * Share, Row.Worn / Visits, Row.Dry, Row.Behind / Visits, Row.Fell / Visits, Row.Last / Visits);
			for (int32 Kind = 0; Kind < GloamCount<EGloamRarity>(); ++Kind)
			{
				Line += FString::Printf(TEXT(" %s %.1f%%"), *GloamRules::RarityName(static_cast<EGloamRarity>(Kind)).ToString(), 100.0 * Row.Of[Kind] / FMath::Max(1, Row.Finds));
			}
			AddInfo(Line);
			const FString Here = FString::Printf(TEXT("%s, floors %d to %d: "), *Name, Index * Band + 1, (Index + 1) * Band);
			TestTrue(Here + TEXT("better kinds than higher up"), Rank > LastRank);
			TestTrue(Here + TEXT("a find is worn now and then, and not all the time"), Share > 0.05 && Share < 0.4);
			TestTrue(Here + TEXT("every few floors something is worth a change"), Row.Dry <= 4);
			LastRank = Rank;
			if (Index == 0) { continue; }
			// No wall and no walk-over: from one ten to the next the blows never change by more than a third.
			const FBand& Above = Sum[Index - 1];
			TestTrue(Here + TEXT("foes stand about as long as before"), Row.Fell > 0.67 * Above.Fell && Row.Fell < 1.34 * Above.Fell);
			TestTrue(Here + TEXT("the hero stands about as long as before"), Row.Last > 0.66 * Above.Last && Row.Last < 1.34 * Above.Last);
			TestTrue(Here + TEXT("and nowhere falls to a handful of blows"), Row.Last > 6.0 * Visits);
		}
	}
	return true;
}

#endif
