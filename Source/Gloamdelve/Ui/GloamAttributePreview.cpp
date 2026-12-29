#include "Ui/GloamAttributePreview.h"

#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamSkillHits.h"
#include "Rules/GloamLife.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamStyle.h"
#include "Ui/GloamWidgets.h"

namespace GloamAttributePreview
{
	using E = EGloamAttribute;

	FString Blurb(const UGloamHero& Hero, E Attribute)
	{
		const bool bFromBlows = GloamRules::Class(Hero.HeroClass()).bGaugeStartsEmpty;
		const FString Gauge = GloamClassText::Gauge(Hero.HeroClass());
		switch (Attribute)
		{
		case E::Insight:    return TEXT("Increases damage across all ten elements.");
		case E::Vigor:      return TEXT("Raises maximum health. Gear and floor depth affect the gain.");
		case E::Clarity:    return bFromBlows ? FString::Printf(TEXT("Adds 2 to your maximum %s."), *Gauge)
			: FString::Printf(TEXT("Raises your maximum %s and refills it faster."), *Gauge);
		case E::Reflex:     return TEXT("Raises critical chance and shortens the wait between Slipsteps.");
		case E::Might:      return TEXT("Increases weapon damage and the damage of attacks that use it.");
		case E::Spirit:     return bFromBlows ? FString::Printf(TEXT("%s comes from combat. Spirit gives no passive refill."), *Gauge)
			: FString::Printf(TEXT("Increases the amount of %s restored each second."), *Gauge);
		case E::Fortitude:  return TEXT("Adds armor and increases the protection you get from it.");
		case E::Fortune:    return TEXT("Improves your luck when finding loot.");
		case E::Cunning:    return TEXT("Increases the extra damage dealt by critical hits.");
		case E::Discipline: return TEXT("Shortens skill cooldowns, up to a 40% reduction.");
		case E::Agility:    return TEXT("Increases movement speed and shortens the wait between Slipsteps.");
		case E::Bond:       return TEXT("Strengthens your familiar and companions.");
		default:            return FString();
		}
	}

	FString SpendLabel(int32 Count)
	{
		return Count > 0 ? FString::Printf(TEXT("Spend %d"), Count) : FString(TEXT("No points"));
	}

	FString Value(EUnit Unit, float Number)
	{
		if (Unit == EUnit::Points) { return FString::FromInt(FMath::RoundToInt32(Number)); }
		const double Shown = Unit == EUnit::Percent ? 100. * Number : static_cast<double>(Number);
		FString Digits;
		if (FMath::Abs(Shown) >= 10000.) { Digits = GloamStyle::Short(Shown); }
		else
		{
			Digits = Unit == EUnit::Seconds ? FString::Printf(TEXT("%.3f"), Shown) : FString::Printf(TEXT("%.2f"), Shown);
			while (Digits.EndsWith(TEXT("0"))) { Digits.LeftChopInline(1, EAllowShrinking::No); }
			Digits.RemoveFromEnd(TEXT("."));
			if (Digits == TEXT("-0")) { Digits = TEXT("0"); }
		}
		if (Unit == EUnit::Percent) { Digits += TEXT("%"); }
		else if (Unit == EUnit::Seconds) { Digits += TEXT(" s"); }
		return Digits;
	}

	FString Change(const FLine& Line, float After)
	{
		if (Line.Now == After) { return Line.bAtLimit ? TEXT("Limit") : TEXT("Same"); }
		const float Delta = After - Line.Now;
		const float Small = Line.Unit == EUnit::Percent ? .0001f : Line.Unit == EUnit::Seconds ? .001f : .01f;
		FString Amount;
		if (Line.Unit != EUnit::Points && FMath::Abs(Delta) < Small * .5f)
		{
			Amount = FString(TEXT("<")) + Value(Line.Unit, Small);
		}
		else { Amount = Value(Line.Unit, FMath::Abs(Delta)); }
		return (Delta > 0.f ? FString(TEXT("+")) : FString(TEXT("-"))) + Amount;
	}

	FString FPreview::Note() const
	{
		if (Attribute == E::Spirit && bGaugeFromBlows) { return TEXT("This gauge fills in combat. A point in Spirit gives no passive refill."); }
		if (bNoGain)
		{
			bool bAtLimit = Lines.Num() > 1;
			for (int32 I = 1; I < Lines.Num(); ++I) { bAtLimit &= Lines[I].bAtLimit; }
			return bAtLimit ? TEXT("These stats are at their limit. Spending points here would not improve them.")
				: TEXT("These stats would stay the same with your current build.");
		}
		if (!OneCost) { return TEXT("No points available. The next point is shown at your current level."); }
		if (NextMark > 0)
		{
			const int32 Left = NextMark - Own;
			return Left == 1 ? FString::Printf(TEXT("One more point opens the mark at %d. Choose it in Your life."), NextMark)
				: FString::Printf(TEXT("%d more points open the mark at %d. Bonuses do not count."), Left, NextMark);
		}
		if (Attribute == E::Clarity && bGaugeFromBlows) { return TEXT("A larger gauge lets you store more between attacks."); }
		if (Attribute == E::Discipline) { return TEXT("Cooldown time is the share of the base wait. Lower is faster."); }
		if (Attribute == E::Fortitude) { return TEXT("Armor protection depends on your current floor."); }
		if (ManyCost == 1) { return TEXT("You have one point left. Either button spends it."); }
		return FString::Printf(TEXT("Spend 1 and keep %d, or spend %d and keep %d."), Available - OneCost, ManyCost, Available - ManyCost);
	}

	FPreview Calculate(const UGloamHero& Hero, E Attribute)
	{
		FPreview Out;
		if (Attribute >= E::Count) { return Out; }
		const FGloamHeroSave& Save = Hero.Data();
		const FGloamSheet& Now = Hero.Sheet();
		const int32 Index = GloamIndex(Attribute);
		Out.Attribute = Attribute;
		Out.Own = Save.Attributes.FindRef(Attribute);
		Out.Bonus = Now.Attributes[Index] - Out.Own;
		Out.Available = FMath::Max(0, Save.AttributePoints);
		Out.OneCost = Cost(Out.Available, 1);
		Out.ManyCost = Cost(Out.Available, Batch);
		const FGloamClassInfo& Kind = GloamRules::Class(Hero.HeroClass());
		Out.bGaugeFromBlows = Kind.bGaugeStartsEmpty;
		for (const GloamLife::FMark& Mark : GloamLife::Marks())
		{
			if (Mark.Attribute == Attribute && Mark.Points > Out.Own && (!Out.NextMark || Mark.Points < Out.NextMark))
			{
				Out.NextMark = Mark.Points;
			}
		}

		// Work only on a copy. The full save keeps class, depth, gear, sets,
		// lenses, masteries and marks. SheetFor also applies temporary boons
		// and the permanent bonuses the current hero is already receiving.
		FGloamHeroSave Trial = Save;
		int32& Points = Trial.Attributes.FindOrAdd(Attribute, GloamAttributeBase(Attribute));
		++Points;
		Trial.AttributePoints = Out.Available - Out.OneCost;
		const FGloamSheet One = Hero.SheetFor(Trial);
		FGloamSheet More;
		if (Out.ManyCost > 1)
		{
			Points += Out.ManyCost - 1;
			Trial.AttributePoints = Out.Available - Out.ManyCost;
			More = Hero.SheetFor(Trial);
		}
		const FGloamSheet& Many = Out.ManyCost > 1 ? More : One;
		const FString Gauge = GloamClassText::Gauge(Hero.HeroClass());
		Out.Lines.Reserve(4);
		Out.Lines.Add({ GloamRules::AttributeName(Attribute).ToString(), EUnit::Points, static_cast<float>(Now.Attributes[Index]),
			static_cast<float>(One.Attributes[Index]), static_cast<float>(Many.Attributes[Index]) });
		auto Stat = [&](const FString& Name, EUnit Unit, float FGloamSheet::*Field, bool bLower = false, bool bLimit = false)
		{
			Out.Lines.Add({ Name, Unit, Now.*Field, One.*Field, Many.*Field, bLower, bLimit });
		};
		auto Basic = [&]() { Stat(TEXT("Basic attack DPS"), EUnit::Amount, &FGloamSheet::DamagePerSecond); };
		auto Slipstep = [&]() { Stat(TEXT("Slipstep wait"), EUnit::Seconds, &FGloamSheet::DodgeCooldown, true, Now.DodgeCooldown <= 1.f); };
		auto Refill = [&]() { Stat(Gauge + TEXT(" per second"), EUnit::Amount, &FGloamSheet::ManaPerSecond); };
		switch (Attribute)
		{
		case E::Insight:
		{
			const EGloamSpell Spell = Kind.Spells[0];
			FGloamLensEffect Lens;
			const int32 BasicRank = FMath::Max(1, Save.SpellRanks.FindRef(Spell)) + Now.BonusRanks;
			GloamRules::Tuned(Save, Spell, BasicRank, &Lens);
			const EGloamElement Element = GloamRules::HitElement(Spell,BasicRank,Lens.Element);
			const int32 At = FMath::Clamp(GloamIndex(Element), 0, GloamCount<EGloamElement>() - 1);
			Out.Lines.Add({ FString(GloamHeroParts::ElementName(Element)) + TEXT(" damage"), EUnit::Percent,
				Now.ElementScale[At], One.ElementScale[At], Many.ElementScale[At] });
			Basic();
			break;
		}
		case E::Vigor:
			Stat(TEXT("Max health"), EUnit::Amount, &FGloamSheet::MaxHealth);
			Stat(TEXT("Toughness"), EUnit::Amount, &FGloamSheet::Toughness);
			break;
		case E::Clarity:
			Stat(TEXT("Max ") + Gauge, EUnit::Amount, &FGloamSheet::MaxMana);
			if (!Out.bGaugeFromBlows) { Refill(); }
			break;
		case E::Reflex:
			Stat(TEXT("Critical chance"), EUnit::Percent, &FGloamSheet::CritChance, false, Now.CritChance >= .60f);
			Slipstep();
			Basic();
			break;
		case E::Might:
			Stat(TEXT("Weapon damage"), EUnit::Amount, &FGloamSheet::WeaponDamage);
			Basic();
			break;
		case E::Spirit:
			Refill();
			break;
		case E::Fortitude:
			Stat(TEXT("Armor"), EUnit::Amount, &FGloamSheet::Armour);
			Out.Lines.Add({ FString::Printf(TEXT("Blocked on floor %d"), Save.CurrentFloor), EUnit::Percent,
				GloamRules::ArmourCut(Now.Armour, Save.CurrentFloor), GloamRules::ArmourCut(One.Armour, Save.CurrentFloor),
				GloamRules::ArmourCut(Many.Armour, Save.CurrentFloor) });
			Stat(TEXT("Toughness"), EUnit::Amount, &FGloamSheet::Toughness);
			break;
		case E::Fortune:
			Stat(TEXT("Loot luck"), EUnit::Percent, &FGloamSheet::Luck);
			break;
		case E::Cunning:
			Stat(TEXT("Critical bonus"), EUnit::Percent, &FGloamSheet::CritDamage);
			Basic();
			break;
		case E::Discipline:
			Stat(TEXT("Cooldown time"), EUnit::Percent, &FGloamSheet::CooldownScale, true, Now.CooldownScale <= .60f);
			break;
		case E::Agility:
			Stat(TEXT("Move speed"), EUnit::Percent, &FGloamSheet::MoveScale, false, Now.MoveScale >= 1.40f);
			Slipstep();
			break;
		case E::Bond:
			Stat(TEXT("Companion power"), EUnit::Percent, &FGloamSheet::CompanionScale);
			break;
		default: break;
		}
		Out.bNoGain = true;
		for (int32 I = 1; I < Out.Lines.Num(); ++I)
		{
			const FLine& Line = Out.Lines[I];
			if (Line.Now != Line.One || Line.Now != Line.Many) { Out.bNoGain = false; break; }
		}
		return Out;
	}

	void FCache::Detach()
	{
		if (UGloamHero* Previous = Owner.Get()) { Previous->OnChanged.Remove(Handle); }
		Owner.Reset();
		Handle.Reset();
	}

	FCache::~FCache() { Detach(); }

	const FPreview& FCache::Get(UGloamHero& Hero, E Attribute)
	{
		if (Owner.Get() != &Hero)
		{
			Detach();
			Owner = &Hero;
			Handle = Hero.OnChanged.AddRaw(this, &FCache::Invalidate);
			bDirty = true;
		}
		if (bDirty || Cached.Attribute != Attribute)
		{
			Cached = Calculate(Hero, Attribute);
			bDirty = false;
		}
		return Cached;
	}
}
