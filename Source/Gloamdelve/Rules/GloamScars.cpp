// Scars: what a fall may cost in place of a tenth of the level. What felled the hero deals two of eighteen. Each has a good side too.
#include "Rules/GloamLife.h"
#include "Rules/GloamLifeInner.h"
#include "GloamRules.h"

#define LOCTEXT_NAMESPACE "GloamScars"

namespace GloamScarsLocal
{
	using EWhat = EGloamLifeWhat;
	using EWhen = EGloamLifeWhen;
	using FScar = GloamLife::FScar;

	FScar Make(const TCHAR* Id, uint32 Causes, const FText& Name, const FText& Gift, const FText& Price, const TArray<FGloamLifeEffect>& Effects)
	{
		FScar Out;
		Out.Id = FName(Id);
		Out.Causes = Causes;
		Out.Name = Name;
		Out.Gift = Gift;
		Out.Price = Price;
		Out.Effects = Effects;
		return Out;
	}

	const TArray<FScar>& Table()
	{
		using namespace GloamLife;
		static const TArray<FScar> Rows =
		{
			Make(TEXT("BurnedHand"), ByEmber, LOCTEXT("BurnedHand", "Burned hand"), LOCTEXT("BurnedHandGift", "Ember from you strikes 10% harder"), LOCTEXT("BurnedHandPrice", "Everything heals you 10% less"),
				{ { EWhat::Strike, 0.10f, EWhen::Ember }, { EWhat::Heal, -0.10f } }),
			Make(TEXT("SingedBrow"), ByEmber, LOCTEXT("SingedBrow", "Singed brow"), LOCTEXT("SingedBrowGift", "Ember hurts you 14% less"), LOCTEXT("SingedBrowPrice", "Foes notice you from 20% further away"),
				{ { EWhat::Hurt, -0.14f, EWhen::Ember }, { EWhat::Wake, 0.20f } }),
			Make(TEXT("SaltCough"), ByBrine, LOCTEXT("SaltCough", "Salt cough"), LOCTEXT("SaltCoughGift", "Brine from you strikes 9% harder"), LOCTEXT("SaltCoughPrice", "A tonic takes 3 seconds longer to work"),
				{ { EWhat::Strike, 0.09f, EWhen::Brine }, { EWhat::TonicSeconds, 3.f } }),
			Make(TEXT("DrownersCalm"), ByBrine, LOCTEXT("DrownersCalm", "Drowner's calm"), LOCTEXT("DrownersCalmGift", "Your gauge fills 8% faster"), LOCTEXT("DrownersCalmPrice", "You walk 3% slower"),
				{ { EWhat::Gauge, 0.08f }, { EWhat::Speed, -0.03f } }),
			Make(TEXT("TwitchingFinger"), ByVolt, LOCTEXT("TwitchingFinger", "Twitching finger"), LOCTEXT("TwitchingFingerGift", "You cast and strike 4% faster"), LOCTEXT("TwitchingFingerPrice", "Your skills come back 4% later"),
				{ { EWhat::Cast, 0.04f }, { EWhat::Cooldown, 0.04f } }),
			Make(TEXT("HummingTooth"), ByVolt, LOCTEXT("HummingTooth", "Humming tooth"), LOCTEXT("HummingToothGift", "Volt from you strikes 10% harder"), LOCTEXT("HummingToothPrice", "Volt hurts you 12% more"),
				{ { EWhat::Strike, 0.10f, EWhen::Volt }, { EWhat::Hurt, 0.12f, EWhen::Volt } }),
			Make(TEXT("SetBone"), ByForce, LOCTEXT("SetBone", "A bone set badly"), LOCTEXT("SetBoneGift", "Blows push you half as far"), LOCTEXT("SetBonePrice", "Your dodge comes back 6% slower"),
				{ { EWhat::Push, -0.50f }, { EWhat::DodgeRest, 0.06f } }),
			Make(TEXT("CrackedRib"), ByForce, LOCTEXT("CrackedRib", "Cracked rib"), LOCTEXT("CrackedRibGift", "Force from you strikes 8% harder"), LOCTEXT("CrackedRibPrice", "Foes within arm's reach hurt you 6% more"),
				{ { EWhat::Strike, 0.08f, EWhen::Force }, { EWhat::Hurt, 0.06f, EWhen::Near } }),
			Make(TEXT("WaryStep"), ByHazard, LOCTEXT("WaryStep", "Wary step"), LOCTEXT("WaryStepGift", "Traps and hazards hurt you a third less"), LOCTEXT("WaryStepPrice", "You walk 2% slower"),
				{ { EWhat::HazardHero, -0.33f }, { EWhat::Speed, -0.02f } }),
			Make(TEXT("CrookedToe"), ByHazard, LOCTEXT("CrookedToe", "Crooked toe"), LOCTEXT("CrookedToeGift", "Traps and hazards hurt foes 40% more"), LOCTEXT("CrookedToePrice", "Your dodge comes back 7% slower"),
				{ { EWhat::HazardFoe, 0.40f }, { EWhat::DodgeRest, 0.07f } }),
			Make(TEXT("NamedGrudge"), ByElite, LOCTEXT("NamedGrudge", "A grudge"), LOCTEXT("NamedGrudgeGift", "Elites take 8% more from you"), LOCTEXT("NamedGrudgePrice", "And hurt you 7% more"),
				{ { EWhat::Strike, 0.08f, EWhen::Elite }, { EWhat::Hurt, 0.07f, EWhen::Elite } }),
			Make(TEXT("TornEar"), ByElite, LOCTEXT("TornEar", "A ring torn out"), LOCTEXT("TornEarGift", "Your luck with rare things is 8% better"), LOCTEXT("TornEarPrice", "You find 12% fewer filings"),
				{ { EWhat::Luck, 0.08f }, { EWhat::Filings, -0.12f } }),
			Make(TEXT("LongShadow"), ByBoss, LOCTEXT("LongShadow", "Long shadow"), LOCTEXT("LongShadowGift", "Bosses take 7% more from you"), LOCTEXT("LongShadowPrice", "Tonics heal you 10% less"),
				{ { EWhat::Strike, 0.07f, EWhen::Boss }, { EWhat::Tonic, -0.10f } }),
			Make(TEXT("BellInSkull"), ByBoss, LOCTEXT("BellInSkull", "A bell in the skull"), LOCTEXT("BellInSkullGift", "The last moment for a dodge is 0.03 seconds longer"), LOCTEXT("BellInSkullPrice", "Your gauge fills 5% slower"),
				{ { EWhat::LateWindow, 0.03f }, { EWhat::Gauge, -0.05f } }),
			Make(TEXT("TornCoat"), ByCrowd, LOCTEXT("TornCoat", "Torn on all sides"), LOCTEXT("TornCoatGift", "Among four foes or more you strike 8% harder"), LOCTEXT("TornCoatPrice", "A single foe hurts you 9% more"),
				{ { EWhat::Strike, 0.08f, EWhen::Crowd }, { EWhat::Hurt, 0.09f, EWhen::Alone } }),
			Make(TEXT("BittenCalf"), ByCrowd, LOCTEXT("BittenCalf", "Bitten calf"), LOCTEXT("BittenCalfGift", "Among four foes or more blows hurt you 9% less"), LOCTEXT("BittenCalfPrice", "While nobody is after you, you walk 5% slower"),
				{ { EWhat::Hurt, -0.09f, EWhen::Crowd }, { EWhat::Speed, -0.05f, EWhen::Calm } }),
			Make(TEXT("OneGoodEye"), ByShot, LOCTEXT("OneGoodEye", "One good eye"), LOCTEXT("OneGoodEyeGift", "Foes far away take 10% more from you"), LOCTEXT("OneGoodEyePrice", "Foes within arm's reach take 5% less"),
				{ { EWhat::Strike, 0.10f, EWhen::Far }, { EWhat::Strike, -0.05f, EWhen::Near } }),
			Make(TEXT("NickedNeck"), ByShot, LOCTEXT("NickedNeck", "Nicked neck"), LOCTEXT("NickedNeckGift", "Foes far away hurt you 14% less"), LOCTEXT("NickedNeckPrice", "Foes notice you from 12% further away"),
				{ { EWhat::Hurt, -0.14f, EWhen::Far }, { EWhat::Wake, 0.12f } }),
		};
		return Rows;
	}

	// Kept beside the gifts of a descent, so that no saved struct changes.
	FName DeepName(FName Id) { return FName(*(FString(TEXT("Deep.")) + Id.ToString())); }
}

const TArray<GloamLife::FScar>& GloamLife::Scars() { return GloamScarsLocal::Table(); }

const GloamLife::FScar* GloamLife::Scar(FName Id)
{
	return Id.IsNone() ? nullptr : Scars().FindByPredicate([Id](const FScar& One) { return One.Id == Id; });
}

FName GloamLife::CauseName(uint32 One)
{
	switch (One)
	{
	case ByForce:  return FName(TEXT("Fall.Force"));
	case ByEmber:  return FName(TEXT("Fall.Ember"));
	case ByBrine:  return FName(TEXT("Fall.Brine"));
	case ByVolt:   return FName(TEXT("Fall.Volt"));
	case ByHazard: return FName(TEXT("Fall.Hazard"));
	case ByElite:  return FName(TEXT("Fall.Elite"));
	case ByBoss:   return FName(TEXT("Fall.Boss"));
	case ByCrowd:  return FName(TEXT("Fall.Crowd"));
	case ByShot:   return FName(TEXT("Fall.Shot"));
	default:       return FName();
	}
}

void GloamLife::Fell(FGloamHeroSave& Hero, uint32 Causes, const FString& From, float Lost)
{
	for (uint32 One = ByForce; One <= ByShot; One <<= 1) { if ((Causes & One) != 0) { Count(Hero, CauseName(One)); } }
	FGloamLifeFall& Fall = Hero.Life.Fall;
	Fall = FGloamLifeFall();                                // a fall that nobody has answered has cost its tenth
	Fall.LostXp = FMath::IsFinite(Lost) ? FMath::Max(Lost, 0.f) : 0.f;
	Fall.Level = Hero.Level;
	Fall.Floor = Hero.CurrentFloor;
	Fall.From = From;
	if (Hero.Life.Scars.Num() >= MostScars) { return; }

	// One for each cause that has something to say first, then whatever is left; what the hero had before is seldom shown again.
	TArray<GloamLifeInner::FOne> List;
	for (const FScar& Each : Scars())
	{
		const FName Id = Each.Id;
		if (Hero.Life.Scars.ContainsByPredicate([Id](const FGloamLifeScar& One) { return One.Scar == Id; })) { continue; }
		GloamLifeInner::FOne One;
		One.Id = Id;
		One.Weight = (Each.Causes & Causes) != 0 ? 1.f : 0.0005f;
		if (Counted(Hero, FName(*(FString(TEXT("Scar.")) + Id.ToString()))) > 0) { One.Weight *= 0.2f; }
		List.Add(One);
	}
	FRandomStream Rng(static_cast<int32>(GloamLifeInner::Seed(Hero, TEXT("Scar"), Hero.Deaths)));
	Fall.Scars = GloamLifeInner::Deal(Rng, List, 2);
}

bool GloamLife::MayTakeScar(const FGloamHeroSave& Hero) { return Hero.Life.Fall.Scars.Num() > 0 && Hero.Life.Scars.Num() < MostScars; }

bool GloamLife::TakeScar(FGloamHeroSave& Hero, FName Id)
{
	const FGloamLifeFall Fall = Hero.Life.Fall;
	if (!MayTakeScar(Hero) || !Fall.Scars.Contains(Id) || !Scar(Id)) { return false; }
	FGloamLifeScar One;
	One.Scar = Id;
	One.From = Fall.From;
	One.Floor = Fall.Floor;
	Hero.Life.Scars.Add(One);
	Count(Hero, FName(*(FString(TEXT("Scar.")) + Id.ToString())));
	if (Fall.Level == Hero.Level) { Hero.Xp = FMath::Clamp(Hero.Xp + Fall.LostXp, 0.f, GloamRules::XpToNext(Hero.Level) * 0.999f); }
	Hero.Life.Fall = FGloamLifeFall();
	return true;
}

void GloamLife::LetGo(FGloamHeroSave& Hero) { Hero.Life.Fall = FGloamLifeFall(); }

bool GloamLife::HealScar(FGloamHeroSave& Hero, FName Id)
{
	Hero.Life.Used.Remove(GloamScarsLocal::DeepName(Id));
	return Hero.Life.Scars.RemoveAll([Id](const FGloamLifeScar& One) { return One.Scar == Id; }) > 0;
}

bool GloamLife::IsDeep(const FGloamHeroSave& Hero, FName Id) { return Hero.Life.Used.Contains(GloamScarsLocal::DeepName(Id)); }

bool GloamLife::DeepenScar(FGloamHeroSave& Hero, FName Id)
{
	if (IsDeep(Hero, Id) || !Hero.Life.Scars.ContainsByPredicate([Id](const FGloamLifeScar& One) { return One.Scar == Id; })) { return false; }
	Hero.Life.Used.Add(GloamScarsLocal::DeepName(Id), 1);
	return true;
}

#undef LOCTEXT_NAMESPACE
