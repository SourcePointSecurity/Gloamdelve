#include "Ui/GloamAttributePreview.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Rules/GloamSkillHits.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

namespace GloamAttributePreviewTests
{
	using Attr = EGloamAttribute;

	FGloamHeroSave Fixture(int32 Level, EGloamHeroClass Class = EGloamHeroClass::Wizard)
	{
		FGloamHeroSave Save;
		Save.HeroClass = Class;
		Save.Id = FGuid(0x41545452, 0x50524556, GloamIndex(Class), Level);
		Save.HeroName = TEXT("Point test");
		Save.HeroSeed = 4729;
		Save.Level = Level;
		Save.Filings = 0;
		return Save;
	}

	FGloamAffix Bonus(EGloamStat Stat, float Value)
	{
		FGloamAffix Line;
		Line.Stat = Stat;
		Line.Value = Value;
		return Line;
	}

	// Read back the actual living sheet after committing points. The fixtures
	// in this sweep have no lenses, so the basic uses its original element.
	TArray<float> ReadBack(const UGloamHero& Hero, Attr Which)
	{
		const FGloamSheet& S = Hero.Sheet();
		const FGloamClassInfo& Job = GloamRules::Class(Hero.HeroClass());
		TArray<float> Values = { static_cast<float>(S.Attributes[GloamIndex(Which)]) };
		switch (Which)
		{
		case Attr::Insight:
			Values.Add(S.ElementScale[GloamIndex(GloamRules::HitElement(Job.Spells[0],Hero.RankOf(Job.Spells[0]),EGloamElement::Count))]);
			Values.Add(S.DamagePerSecond);
			break;
		case Attr::Vigor: Values.Add(S.MaxHealth); Values.Add(S.Toughness); break;
		case Attr::Clarity:
			Values.Add(S.MaxMana);
			if (!Job.bGaugeStartsEmpty) { Values.Add(S.ManaPerSecond); }
			break;
		case Attr::Reflex: Values.Add(S.CritChance); Values.Add(S.DodgeCooldown); Values.Add(S.DamagePerSecond); break;
		case Attr::Might: Values.Add(S.WeaponDamage); Values.Add(S.DamagePerSecond); break;
		case Attr::Spirit: Values.Add(S.ManaPerSecond); break;
		case Attr::Fortitude:
			Values.Add(S.Armour);
			Values.Add(GloamRules::ArmourCut(S.Armour, Hero.Data().CurrentFloor));
			Values.Add(S.Toughness);
			break;
		case Attr::Fortune: Values.Add(S.Luck); break;
		case Attr::Cunning: Values.Add(S.CritDamage); Values.Add(S.DamagePerSecond); break;
		case Attr::Discipline: Values.Add(S.CooldownScale); break;
		case Attr::Agility: Values.Add(S.MoveScale); Values.Add(S.DodgeCooldown); break;
		case Attr::Bond: Values.Add(S.CompanionScale); break;
		default: break;
		}
		return Values;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPointForecastTest, "Gloamdelve.Ui.AttributePreview.Spending",
		EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

	bool FGloamPointForecastTest::RunTest(const FString& Parameters)
	{
		using namespace GloamAttributePreview;
		UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
		FRandomStream Rng(62741);
		const int32 Floors[] = { 1, 100, 175, 360, 720 };
		int32 Builds = 0;
		int32 Payments = 0;
		int32 Readings = 0;
		int32 Updates = 0;
		const FDelegateHandle Listener = Hero->OnChanged.AddLambda([&Updates]() { ++Updates; });
		for (int32 C = 0; C < GloamCount<EGloamHeroClass>(); ++C)
		{
			const EGloamHeroClass Job = static_cast<EGloamHeroClass>(C);
			const int32 Floor = Floors[C % UE_ARRAY_COUNT(Floors)];
			FGloamHeroSave Data = Fixture(FMath::Max(41, Floor), Job);
			Data.CurrentFloor = Floor;
			for (EGloamSlot Slot : { EGloamSlot::Weapon, EGloamSlot::Chest })
			{
				Data.Worn.Add(Slot, GloamRules::RollItem(Rng, Data.Level, EGloamRarity::Gilded, Slot, Job));
			}
			Hero->LoadFrom(Data);
			TestTrue(TEXT("Weapon and chest are equipped"), Hero->Worn(EGloamSlot::Weapon).IsValid() && Hero->Worn(EGloamSlot::Chest).IsValid());
			Hero->AddBoon(Bonus(EGloamStat::Vigor, 17.f));
			Hero->AddBoon(Bonus(EGloamStat::SpellPower, .081f));
			Hero->SetLasting({ Bonus(EGloamStat::Insight, 11.f), Bonus(EGloamStat::Health, 42.f) });
			for (int32 A = 0; A < GloamCount<Attr>(); ++A)
			{
				const Attr Which = static_cast<Attr>(A);
				const FString At = FString::Printf(TEXT("Class %d / floor %d / attribute %d "), C, Floor, A);
				const int32 Before = Updates;
				const int32 Balance = Hero->Data().AttributePoints;
				const int32 Owned = Hero->Data().Attributes.FindRef(Which);
				const FPreview P = Calculate(*Hero, Which);
				TestTrue(At + TEXT("read only"), Before == Updates && Balance == Hero->Data().AttributePoints
					&& Owned == Hero->Data().Attributes.FindRef(Which) && Hero->Boons().Num() == 2);
				TestTrue(At + TEXT("points and gear"), P.Own == Owned && P.Bonus + Owned == Hero->Sheet().Attributes[A]
					&& P.Available == Balance && P.OneCost == 1 && P.ManyCost == 10);
				TestTrue(At + TEXT("legible forecast"), P.Lines.Num() >= 2 && P.Lines.Num() <= 4 && !P.Note().IsEmpty() && !Blurb(*Hero, Which).IsEmpty());
				if (Which == Attr::Spirit)
				{
					TestEqual(At + TEXT("combat gauge warning"), P.bNoGain, GloamRules::Class(Job).bGaugeStartsEmpty);
				}
				// A is the first of the ten identical single spends made by X.
				for (int32 N = 0; N <= Batch; ++N)
				{
					if (N)
					{
						if (!Hero->SpendAttribute(Which)) { AddError(At + TEXT("spend failed")); break; }
						++Payments;
					}
					if (N != 0 && N != 1 && N != Batch) { continue; }
					const TArray<float> Real = ReadBack(*Hero, Which);
					TestEqual(At + TEXT("point balance"), Hero->Data().AttributePoints, Balance - N);
					if (Real.Num() != P.Lines.Num()) { AddError(At + TEXT("missing or extra stats")); break; }
					for (int32 I = 0; I < Real.Num(); ++I)
					{
						const FLine& Line = P.Lines[I];
						const float Expected = N == 0 ? Line.Now : N == 1 ? Line.One : Line.Many;
						if (Expected != Real[I] || !FMath::IsFinite(Expected) || Line.Name.IsEmpty() || Value(Line.Unit, Expected).IsEmpty())
						{
							AddError(At + FString::Printf(TEXT("after %d, %s predicted %.8g but got %.8g"), N, *Line.Name, Expected, Real[I]));
						}
						++Readings;
					}
				}
				++Builds;
			}
		}
		Hero->OnChanged.Remove(Listener);
		TestEqual(TEXT("All heroes and attributes"), Builds, GloamCount<EGloamHeroClass>() * GloamCount<Attr>());
		TestEqual(TEXT("All actual payments"), Payments, Builds * Batch);
		AddInfo(FString::Printf(TEXT("%d builds, %d individual payments, %d live stat comparisons"), Builds, Payments, Readings));
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPointBoundsTest, "Gloamdelve.Ui.AttributePreview.Bounds",
		EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

	bool FGloamPointBoundsTest::RunTest(const FString& Parameters)
	{
		using namespace GloamAttributePreview;
		UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
		FCache Cache;
		for (int32 Remaining : { 0, 1, 2, 3, 9, 10, 11, 12 })
		{
			FGloamHeroSave Data = Fixture(5);
			Data.Attributes.Add(Attr::Might, 12 - Remaining);
			Hero->LoadFrom(Data);
			const FPreview P = Cache.Get(*Hero, Attr::Vigor);
			const int32 Expected = FMath::Min(10, Remaining);
			TestEqual(TEXT("A spends one available point"), P.OneCost, Remaining ? 1 : 0);
			TestEqual(TEXT("X spends only what is left up to ten"), P.ManyCost, Expected);
			TestEqual(TEXT("Preview is current after load"), P.Available, Remaining);
			TestTrue(TEXT("Cost labels match input"), Remaining ? SpendLabel(P.ManyCost) == FString::Printf(TEXT("Spend %d"), Expected)
				: SpendLabel(P.ManyCost) == TEXT("No points"));
			if (!P.Lines.IsValidIndex(1)) { AddError(TEXT("Vigor preview is missing health")); continue; }
			if (!Remaining)
			{
				TestFalse(TEXT("A cannot spend with an empty bank"), Hero->SpendAttribute(Attr::Vigor));
				TestTrue(TEXT("The next point remains a labeled hypothetical"), P.Note().Contains(TEXT("No points")) && P.Lines[1].One > P.Lines[1].Now);
				continue;
			}
			for (int32 I = 0; I < Expected; ++I)
			{
				TestTrue(TEXT("Each payment fits the bank"), Hero->SpendAttribute(Attr::Vigor));
			}
			TestEqual(TEXT("X health forecast"), P.Lines[1].Many, Hero->Sheet().MaxHealth);
			TestEqual(TEXT("Spending invalidates cached totals"), Cache.Get(*Hero, Attr::Vigor).Available, Remaining - Expected);
		}

		FGloamHeroSave Mark = Fixture(25);
		Mark.Attributes.Add(Attr::Insight, 19);
		Hero->LoadFrom(Mark);
		Hero->SetLasting({ Bonus(EGloamStat::Insight, 9.f) });
		Hero->AddBoon(Bonus(EGloamStat::Insight, 8.f));
		Hero->AddBoon(Bonus(EGloamStat::EmberPower, .35f));
		FGloamLens Ember;
		Ember.Kind = EGloamLens::Ember;
		TestTrue(TEXT("Set an elemental lens on the basic"), Hero->AddLens(Ember) && Hero->SetLens(EGloamSpell::LampDart, 0, 0));
		const FPreview Before = Cache.Get(*Hero, Attr::Insight);
		TestTrue(TEXT("Mark ignores permanent and temporary bonuses"), Before.Own == 19 && Before.Bonus == 17 && Before.NextMark == 20);
		TestTrue(TEXT("Insight follows the tuned basic's element"), Before.Lines.IsValidIndex(1)
			&& Before.Lines[1].Now == Hero->Sheet().ElementScale[GloamIndex(EGloamElement::Ember)]);
		TestTrue(TEXT("Spend into the mark"), Hero->SpendAttribute(Attr::Insight));
		TestEqual(TEXT("Next mark updates on selection"), Cache.Get(*Hero, Attr::Insight).NextMark, 40);
		Hero->SetFloor(720);
		TestEqual(TEXT("Floor expiry removes only temporary effects"), Cache.Get(*Hero, Attr::Insight).Bonus, 9);
		Hero->AddBoon(Bonus(EGloamStat::Insight, 3.f));
		TestEqual(TEXT("Boon invalidates the preview"), Cache.Get(*Hero, Attr::Insight).Bonus, 12);

		FGloamHeroSave Limits = Fixture(400);
		Limits.Attributes.Add(Attr::Reflex, 600);
		Limits.Attributes.Add(Attr::Discipline, 300);
		Limits.Attributes.Add(Attr::Agility, 220);
		Hero->LoadFrom(Limits);
		for (Attr Which : { Attr::Reflex, Attr::Discipline, Attr::Agility })
		{
			const FPreview& P = Cache.Get(*Hero, Which);
			TestTrue(TEXT("A spending limit is distinct from a stat limit"), P.OneCost == 1 && P.ManyCost == 10 && P.bNoGain);
			TestTrue(TEXT("Capped stat has a limit label"), P.Lines.IsValidIndex(1) && P.Lines[1].bAtLimit && Change(P.Lines[1], P.Lines[1].One) == TEXT("Limit"));
		}
		UGloamHero* Other = NewObject<UGloamHero>(GetTransientPackage());
		Other->LoadFrom(Fixture(9));
		const FPreview& Fresh = Cache.Get(*Other, Attr::Agility);
		TestTrue(TEXT("Changing heroes detaches the old listener"), !Hero->OnChanged.IsBound() && Other->OnChanged.IsBound());
		TestTrue(TEXT("A shorter Slipstep wait counts as better"), Fresh.Lines.IsValidIndex(2)
			&& Fresh.Lines[2].Better(Fresh.Lines[2].One) && Change(Fresh.Lines[2], Fresh.Lines[2].One).StartsWith(TEXT("-")));
		TestEqual(TEXT("Critical chance is shown in percentage points"), Value(GloamAttributePreview::EUnit::Percent, .001f), FString(TEXT("0.1%")));
		TestEqual(TEXT("Short waits retain precision"), Value(GloamAttributePreview::EUnit::Seconds, .016f), FString(TEXT("0.016 s")));
		TestEqual(TEXT("Empty points cannot be overspent"), Cost(-5, Batch), 0);
		TestEqual(TEXT("Negative requests cannot grant points"), Cost(3, -1), 0);
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRefundForecastTest, "Gloamdelve.Ui.AttributePreview.Refund",
		EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

	bool FGloamRefundForecastTest::RunTest(const FString& Parameters)
	{
		UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
		Hero->LoadFrom(Fixture(32));
		const FGloamRefundQuote Empty = Hero->RefundQuote();
		TestTrue(TEXT("No refund available before spending"), !Empty.bHasPoints && !Empty.Attributes && !Empty.Skills && !Empty.Masteries);
		const int32 OriginalAttributes = Hero->Data().AttributePoints;
		const int32 OriginalSkills = Hero->Data().SpellPoints;
		const int32 OriginalMasteries = Hero->Data().MasteryPoints;
		TestTrue(TEXT("Commit two attributes"), Hero->SpendAttribute(Attr::Vigor) && Hero->SpendAttribute(Attr::Fortitude));
		TestTrue(TEXT("Commit one skill point"), Hero->SpendSpellPoint(EGloamSpell::TidalRing));
		for (const FGloamMasteryNode& Node : GloamRules::Masteries(Hero->HeroClass()))
		{
			if (Hero->SpendMastery(Node.Id)) { break; }
		}
		const FGloamRefundQuote Quote = Hero->RefundQuote();
		TestTrue(TEXT("All three point pools are priced and counted"), Quote.bHasPoints && Quote.Cost == 640
			&& Quote.Attributes == 2 && Quote.Skills == 1 && Quote.Masteries == 1);
		Hero->AddFilings(Quote.Cost - 1);
		TestFalse(TEXT("One filing short is insufficient"), Hero->RefundAll());
		TestTrue(TEXT("A failed refund preserves the bank and points"), Hero->Data().Filings == Quote.Cost - 1
			&& Hero->Data().AttributePoints + Quote.Attributes == OriginalAttributes
			&& Hero->Data().SpellPoints + Quote.Skills == OriginalSkills
			&& Hero->Data().MasteryPoints + Quote.Masteries == OriginalMasteries);
		Hero->AddFilings(1);
		TestTrue(TEXT("Pay the quoted price"), Hero->RefundAll());
		TestTrue(TEXT("All previewed pools restored exactly"), Hero->Data().AttributePoints == OriginalAttributes
			&& Hero->Data().SpellPoints == OriginalSkills && Hero->Data().MasteryPoints == OriginalMasteries && Hero->Data().Filings == 0);
		Hero->AddFilings(Quote.Cost);
		TestTrue(TEXT("No charge for a second refund"), !Hero->RefundQuote().bHasPoints && !Hero->RefundAll() && Hero->Data().Filings == Quote.Cost);
		return true;
	}
}
#endif
