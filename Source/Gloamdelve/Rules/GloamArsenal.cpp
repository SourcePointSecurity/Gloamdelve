// Rows and rules of the arsenal. The numbers were weighed with Merit below: every weapon is among the best somewhere and
// none is the best everywhere; GloamArsenalTests.cpp holds them to that.
#include "Rules/GloamArsenal.h"
#include "Rules/GloamReach.h"
#include "Rules/GloamReachGear.h"
#include "Rules/GloamVigil.h"
#include "Rules/GloamArmouryLooks.h"
#include "Rules/GloamFamilies.h"

#define LOCTEXT_NAMESPACE "GloamArsenal"

namespace GloamArsenalLocal
{
	using namespace GloamArsenal;
	using GloamRulesInner::FAffixRow;
	using GloamRulesInner::FPowerRow;

	constexpr uint32 Bit(EGloamSlot Slot) { return GloamRulesInner::SlotBit(Slot); }
	constexpr uint32 OnWeapon = Bit(EGloamSlot::Weapon);
	constexpr uint32 OnOffhand = Bit(EGloamSlot::Offhand);
	constexpr uint32 OnHelmet = Bit(EGloamSlot::Helmet);
	constexpr uint32 OnChest = Bit(EGloamSlot::Chest);
	constexpr uint32 OnGloves = Bit(EGloamSlot::Gloves);
	constexpr uint32 OnBoots = Bit(EGloamSlot::Boots);
	constexpr uint32 OnAmulet = Bit(EGloamSlot::Amulet);
	constexpr uint32 OnRings = Bit(EGloamSlot::RingLeft);

	// What a base has besides its numbers.
	struct FExtra
	{
		FName Base;
		FName Icon;                                     // the older base whose picture stands in
		EWeight Weight = EWeight::None;
		EKnack Knack = EKnack::None;
	};

	const TArray<FExtra>& Extras()
	{
		using K = EKnack;
		using W = EWeight;
		static const TArray<FExtra> Rows = {
			{ TEXT("WeatherGlass"), TEXT("HandLens"), W::None, K::AfterSkill },
			{ TEXT("FerryLedger"), TEXT("Logbook"), W::None, K::Alms },
			{ TEXT("HarbourDoor"), TEXT("TowerPlate"), W::None, K::Bulwark },
			{ TEXT("SpikedFender"), TEXT("BrassBuckler"), W::None, K::Thorns },
			{ TEXT("GullGlove"), TEXT("HuntersHorn"), W::None, K::Surprise },
			{ TEXT("OiledQuiver"), TEXT("BarbQuiver"), W::None, K::Stitch },
			{ TEXT("MirrorDirk"), TEXT("HookKnives"), W::None, K::Finisher },
			{ TEXT("SmokePouch"), TEXT("ThrowingBelt"), W::None, K::Wake },
			{ TEXT("SpareBoiler"), TEXT("GearCase"), W::None, K::Vent },
			{ TEXT("MagnetBoard"), TEXT("ToolRoll"), W::None, K::Crew },

			{ TEXT("GullMask"), TEXT("WickCap"), W::Light, K::None },
			{ TEXT("ChartCap"), TEXT("ReadingHood"), W::Middle, K::None },
			{ TEXT("KettleHelm"), TEXT("BarnacleHelm"), W::Heavy, K::Brace },
			{ TEXT("SailclothJerkin"), TEXT("NetmendersVest"), W::Light, K::None },
			{ TEXT("SignalCoat"), TEXT("UshersCoat"), W::Middle, K::None },
			{ TEXT("BulkheadPlate"), TEXT("BoilerplateCoat"), W::Heavy, K::Thorns },
			{ TEXT("ThimbleGloves"), TEXT("WaxedGloves"), W::Light, K::None },
			{ TEXT("SplicingGloves"), TEXT("LinesmansGrips"), W::Middle, K::None },
			{ TEXT("ViceGauntlets"), TEXT("HaulersGauntlets"), W::Heavy, K::Drum },
			{ TEXT("ReedSlippers"), TEXT("FeltSlippers"), W::Light, K::None },
			{ TEXT("DocksideBoots"), TEXT("SiltWaders"), W::Middle, K::None },
			{ TEXT("BallastBoots"), TEXT("LeadSoles"), W::Heavy, K::None },

			{ TEXT("TallyWhistle"), TEXT("PlumbPendant"), W::None, K::Alms },
			{ TEXT("SaltLocket"), TEXT("CordedVial"), W::None, K::Brace },
			{ TEXT("BrokenCompass"), TEXT("PlumbPendant"), W::None, K::Opener },
			{ TEXT("KnottedRing"), TEXT("HawserRing"), W::None, K::Bulwark },
			{ TEXT("CinderBand"), TEXT("CogRing"), W::None, K::AfterSkill },
			{ TEXT("TwinBand"), TEXT("CogRing"), W::None, K::Finisher },
			{ TEXT("TarRing"), TEXT("KelpBand"), W::None, K::Bleed },

			{ TEXT("HarbourCrook"), TEXT("Lampstaff") }, { TEXT("PrismFan"), TEXT("TuningFork") },
			{ TEXT("NeedleWand"), TEXT("BrassRod") }, { TEXT("MothLantern"), TEXT("SnuffLamp") },
			{ TEXT("PierPike"), TEXT("AnchorHook") }, { TEXT("TideFlail"), TEXT("ClapperMaul") },
			{ TEXT("PairedClappers"), TEXT("BellHammer") }, { TEXT("CapstanSledge"), TEXT("ClapperMaul") },
			{ TEXT("LongArbalest"), TEXT("HarpoonGun") }, { TEXT("ScatterBow"), TEXT("TwinCrossbow") },
			{ TEXT("HomingGaff"), TEXT("ReelBow") }, { TEXT("ReelRepeater"), TEXT("TwinCrossbow") },
			{ TEXT("LongTaper"), TEXT("GlassStilettos") }, { TEXT("ReapingSickles"), TEXT("HookKnives") },
			{ TEXT("PaperRazors"), TEXT("WickKnives") }, { TEXT("ChainLamps"), TEXT("SnuffLamp") },
			{ TEXT("BoilerMortar"), TEXT("SpringHammer") }, { TEXT("SparkWelder"), TEXT("RivetGun") },
			{ TEXT("SprungSlinger"), TEXT("WindingKey") }, { TEXT("ForemansBaton"), TEXT("SpringHammer") },
		};
		return Rows;
	}

	const FExtra* ExtraOf(FName Base)
	{
		return Base.IsNone() ? nullptr : Extras().FindByPredicate([Base](const FExtra& Each) { return Each.Base == Base; });
	}

	FWeapon Kind(const TCHAR* Base, EGloamHeroClass Who, float Damage, float Every, float Reach, EKnack Knack)
	{
		FWeapon Row;
		Row.Base = FName(Base);
		Row.Who = Who;
		Row.Damage = Damage;
		Row.Every = Every;
		Row.Reach = Reach;
		Row.Knack = Knack;
		return Row;
	}

	const TArray<FWeapon>& Weapons()
	{
		static const TArray<FWeapon> Rows = []()
		{
			TArray<FWeapon> R;
			using K = EKnack;
			using H = EGloamHeroClass;

			// ---- The Wizard: Lamp Dart.
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("HarbourCrook"), H::Wizard, 1.5f, 1.65f, 0.8f, K::Swell)); W.Speed = 0.75f; W.Size = 1.8f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("PrismFan"), H::Wizard, 0.37f, 1.1f, 0.5f, K::Near)); W.Shots = 2; W.Spread = 12.f; W.Size = 0.8f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("NeedleWand"), H::Wizard, 0.62f, 0.62f, 1.f, K::Stitch)); W.Pierce = 1; W.Speed = 1.4f; W.Size = 0.6f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("MothLantern"), H::Wizard, 0.92f, 1.f, 0.9f, K::Ricochet)); W.Speed = 0.9f; }

			// ---- The Bellwarden: Maul Swing.
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("PierPike"), H::Bellwarden, 0.95f, 0.95f, 1.6f, K::Tip)); W.Arc = 0.35f; W.Round = 0.8f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("TideFlail"), H::Bellwarden, 0.72f, 0.9f, 1.f, K::Whirl)); W.Arc = 3.f; W.Round = 1.1f; W.Push = 0.4f; W.Combo = 4; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("PairedClappers"), H::Bellwarden, 0.66f, 0.6f, 0.85f, K::Drum)); W.Round = 0.8f; W.Push = 0.4f; W.Combo = 4; W.Last = 0.8f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("CapstanSledge"), H::Bellwarden, 1.4f, 1.65f, 1.05f, K::Shockline)); W.Arc = 1.1f; W.Round = 1.3f; W.Push = 1.6f; W.Combo = 2; W.Last = 1.1f; }

			// ---- The Harrier: Barb Shot.
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("LongArbalest"), H::Harrier, 1.7f, 2.f, 1.35f, K::Far)); W.Pierce = 2; W.Speed = 1.4f; W.Size = 1.5f; W.Push = 7.f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("ScatterBow"), H::Harrier, 0.25f, 1.2f, 0.4f, K::Near)); W.Shots = 4; W.Spread = 9.f; W.Size = 0.8f; W.Push = 2.5f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("HomingGaff"), H::Harrier, 0.66f, 1.2f, 0.6f, K::Returns)); W.Pierce = 8; W.Speed = 0.7f; W.Size = 1.3f; W.bReturns = true; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("ReelRepeater"), H::Harrier, 0.56f, 0.55f, 0.8f, K::Salvo)); W.Size = 0.8f; }

			// ---- The Wickblade: Wick Cut.
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("LongTaper"), H::Wickblade, 1.05f, 1.2f, 1.6f, K::Opener)); W.Arc = 0.35f; W.Combo = 3; W.Last = 0.8f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("ReapingSickles"), H::Wickblade, 0.82f, 1.15f, 0.95f, K::Drag)); W.Arc = 3.2f; W.Push = -2.2f; W.Combo = 3; W.Last = 0.75f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("PaperRazors"), H::Wickblade, 0.66f, 0.7f, 0.9f, K::Bleed)); W.Arc = 0.9f; W.Push = 0.3f; W.Last = 0.75f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("ChainLamps"), H::Wickblade, 0.95f, 1.35f, 1.9f, K::Swell)); W.Arc = 0.9f; W.Combo = 2; W.Last = 0.6f; }

			// ---- The Clockwright: Rivet Shot.
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("BoilerMortar"), H::Clockwright, 1.6f, 1.9f, 0.75f, K::Swell)); W.Speed = 0.6f; W.Size = 2.f; W.Push = 5.f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("SparkWelder"), H::Clockwright, 0.44f, 0.5f, 0.35f, K::Near)); W.Pierce = 1; W.Size = 0.7f; W.Push = 0.3f; }
			{ FWeapon& W = R.Add_GetRef(Kind(TEXT("SprungSlinger"), H::Clockwright, 0.92f, 1.f, 0.85f, K::Ricochet)); W.Size = 1.1f; }
			R.Add(Kind(TEXT("ForemansBaton"), H::Clockwright, 0.8f, 0.9f, 0.9f, K::Foreman));
			GloamVigil::AddWeapons(R);
			GloamReachGear::AddWeapons(R);
			return R;
		}();
		return Rows;
	}

	EGloamSpell BasicOf(EGloamHeroClass Who)
	{
		return Who < EGloamHeroClass::Count ? GloamRules::Class(Who).Spells[0] : EGloamSpell::None;
	}

	// How a class strikes with its basic attack, for the sheet and for Merit.
	struct FStyle
	{
		float Range = 1400.f;
		bool bMelee = false;
		float Degrees = 0.f;
		int32 Combo = 1;
		float Last = 1.f;
	};

	FStyle StyleOf(EGloamHeroClass Who)
	{
		switch (GloamReach::Parent(Who))
		{
		case EGloamHeroClass::Ashsmith:    return { 210.f, true, 125.f, 1, 1.f };
		case EGloamHeroClass::Stormrunner: return { 175.f, true, 110.f, 1, 1.f };
		case EGloamHeroClass::Bellwarden:  return { 200.f, true, 120.f, 3, 1.6f };
		case EGloamHeroClass::Harrier:     return { 1500.f, false, 0.f, 1, 1.f };
		case EGloamHeroClass::Wickblade:   return { 170.f, true, 110.f, 4, 1.6f / 0.7f };
		case EGloamHeroClass::Clockwright: return { 1300.f, false, 0.f, 1, 1.f };
		default:                           return FStyle();
		}
	}

	float RowShare(const FStyle& Style, const FWeapon& Weapon)
	{
		const float Blows = static_cast<float>(Weapon.Combo > 0 ? Weapon.Combo : Style.Combo);
		return ((Blows - 1.f) + Style.Last * (Style.Combo > 1 ? Weapon.Last : 1.f)) / Blows;
	}
}

// ---------------------------------------------------------------- Lookups

const GloamArsenal::FWeapon& GloamArsenal::WeaponOf(FName Base)
{
	static const FWeapon Neutral;
	const FWeapon* Row = Base.IsNone() ? nullptr
		: GloamArsenalLocal::Weapons().FindByPredicate([Base](const FWeapon& Each) { return Each.Base == Base; });
	return Row ? *Row : Neutral;
}

const GloamArsenal::FWeapon& GloamArsenal::WeaponWorn(const FGloamHeroSave& Hero)
{
	const FGloamItem* Item = Hero.Worn.Find(EGloamSlot::Weapon);
	const FWeapon& Row = WeaponOf(Item && Item->IsValid() ? Item->Base : FName());
	return Row.Who == Hero.HeroClass ? Row : WeaponOf(FName());
}

GloamArsenal::EKnack GloamArsenal::KnackOf(FName Base)
{
	const FWeapon& Weapon = WeaponOf(Base);
	if (Weapon.Knack != EKnack::None)
	{
		return Weapon.Knack;
	}
	const GloamArsenalLocal::FExtra* Extra = GloamArsenalLocal::ExtraOf(Base);
	return Extra ? Extra->Knack : EKnack::None;
}

GloamArsenal::EWeight GloamArsenal::WeightOf(FName Base)
{
	const GloamArsenalLocal::FExtra* Extra = GloamArsenalLocal::ExtraOf(Base);
	return Extra ? Extra->Weight : EWeight::None;
}

FName GloamArsenal::IconBase(FName Base)
{
	const GloamArsenalLocal::FExtra* Extra = GloamArsenalLocal::ExtraOf(Base);
	return Extra ? Extra->Icon : GloamArmouryLooks::Older(Base);
}

int32 GloamArsenal::CountWeight(const FGloamHeroSave& Hero, EWeight Weight)
{
	int32 Count = 0;
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
	{
		Count += Weight != EWeight::None && Pair.Value.IsValid() && WeightOf(Pair.Value.Base) == Weight ? 1 : 0;
	}
	return Count;
}

uint32 GloamArsenal::KnacksWorn(const FGloamHeroSave& Hero)
{
	uint32 Mask = 0;
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
	{
		if (Pair.Key != EGloamSlot::Weapon && Pair.Value.IsValid())
		{
			Mask |= 1u << static_cast<uint32>(KnackOf(Pair.Value.Base));
		}
	}
	return Mask & ~1u;                                          // without None
}

// ---------------------------------------------------------------- What the skills take from it

void GloamArsenal::Shape(const FGloamHeroSave& Hero, EGloamSpell Which, FGloamSpellNumbers& Numbers)
{
	if (Which == EGloamSpell::None)
	{
		return;
	}
	if (Which != GloamArsenalLocal::BasicOf(Hero.HeroClass))
	{
		if (Numbers.Mana > 0.f && CountWeight(Hero, EWeight::Middle) >= PiecesForWeight)
		{
			Numbers.Mana *= MiddleCost;
		}
		return;
	}
	const FWeapon& Weapon = WeaponWorn(Hero);
	if (Weapon.Base.IsNone())
	{
		return;                                                 // an older weapon: nothing changes, not even by rounding
	}
	Numbers.Damage *= Weapon.Damage;
	Numbers.Cooldown *= Weapon.Every;
	Numbers.Range *= Weapon.Reach;
	Numbers.Radius *= Weapon.Round;
	Numbers.Count += Weapon.Shots;
	// What a hit gives back follows the time it takes. Lamp Dart shares it among its darts by itself.
	const float Among = Which == EGloamSpell::LampDart ? 1.f : static_cast<float>(1 + Weapon.Shots);
	Numbers.Mana *= Weapon.Every / Among;
}

float GloamArsenal::BlowShare(const FGloamHeroSave& Hero, EGloamSpell Basic)
{
	const FWeapon& Weapon = WeaponWorn(Hero);
	if (Weapon.Base.IsNone() || Basic != GloamArsenalLocal::BasicOf(Hero.HeroClass))
	{
		return Basic == GloamArsenalLocal::BasicOf(Hero.HeroClass) ? GloamFamilies::SheetShare(Hero) : 1.f;
	}
	const GloamArsenalLocal::FStyle Style = GloamArsenalLocal::StyleOf(Hero.HeroClass);
	float More = GloamArsenalLocal::RowShare(Style, Weapon) / GloamArsenalLocal::RowShare(Style, WeaponOf(FName()));
	More *= 1.f + 0.7f * static_cast<float>(Weapon.Shots);      // some of a fan goes past
	switch (Weapon.Knack)
	{
	case EKnack::Near:    return More * 1.25f;
	case EKnack::Far:     return More * 1.2f;
	case EKnack::Tip:     return More * 1.1f;
	case EKnack::Salvo:   return More * 7.f / 6.f;
	case EKnack::Opener:  return More * 1.08f;
	case EKnack::Returns: return More * 1.5f;
	case EKnack::Foreman: return More * 1.1f;
	case EKnack::Stitch:
	case EKnack::Bleed:
	case EKnack::Drum:    return More * 1.15f;
	default:              return More;
	}
}

float GloamArsenal::WeightCut(const FGloamHeroSave& Hero)
{
	return CountWeight(Hero, EWeight::Heavy) >= PiecesForWeight ? HeavyCut : 0.f;
}

float GloamArsenal::Merit(const FGloamItemBase& Base, EGloamHeroClass Who, EPlace Place)
{
	using namespace GloamArsenalLocal;
	const FWeapon& W = WeaponOf(Base.Id);
	const FStyle Style = StyleOf(Who);
	float Weapon = 0.f;
	float Cast = 0.f;
	float Crit = 0.f;
	float Rest = 0.f;
	for (const FGloamAffix& Line : Base.Stats)
	{
		Weapon += Line.Stat == EGloamStat::WeaponDamage ? Line.Value : 0.f;
		Cast += Line.Stat == EGloamStat::CastSpeed ? Line.Value : 0.f;
		Crit += Line.Stat == EGloamStat::CritChance ? Line.Value : 0.f;
		Rest += Line.Stat == EGloamStat::CooldownCut ? Line.Value : 0.f;
	}
	const float PerBlow = Weapon * (1.f + Cast) / W.Every;      // a plain weapon blow, as often as it strikes
	const float Main = PerBlow * W.Damage * (1.f + 0.5f * Crit) * (1.f + 0.5f * Rest) * RowShare(Style, W);
	const float Reach = Style.Range * W.Reach;
	const float Shots = static_cast<float>(1 + W.Shots);

	switch (Place)
	{
	case EPlace::Duel:
	{
		float Sum = Main * Shots;
		Sum *= W.Knack == EKnack::Near ? 1.35f : W.Knack == EKnack::Returns ? 1.7f : W.Knack == EKnack::Salvo ? 7.f / 6.f
			: W.Knack == EKnack::Foreman ? 1.15f : W.Knack == EKnack::Opener ? 1.08f : 1.f;
		Sum += W.Knack == EKnack::Stitch ? PerBlow * 1.f / 5.f : 0.f;
		Sum += W.Knack == EKnack::Drum ? PerBlow * 0.6f / 4.f : 0.f;
		Sum += W.Knack == EKnack::Bleed ? PerBlow * 0.9f / 4.f : 0.f;
		return Sum;
	}
	case EPlace::Crowd:
	{
		float Foes = Shots * (1.f + 0.7f * static_cast<float>(FMath::Min(W.Pierce, 3)));
		if (Style.bMelee)
		{
			const float Around = FMath::Min(FMath::Min(Style.Degrees * W.Arc, 360.f) / 300.f, 1.f);
			Foes = 1.f + 4.f * Around * FMath::Min(1.f, 0.6f + 0.4f * W.Reach);
		}
		Foes = W.bReturns ? 4.f : FMath::Min(Foes, 5.f);
		float Sum = Main * Foes;
		Sum *= W.Knack == EKnack::Near ? 1.3f : W.Knack == EKnack::Ricochet ? 1.6f : W.Knack == EKnack::Salvo ? 7.f / 6.f
			: W.Knack == EKnack::Foreman || W.Knack == EKnack::Opener ? 1.15f : W.Knack == EKnack::Tip ? 1.1f : 1.f;
		Sum += W.Knack == EKnack::Swell ? PerBlow * 0.45f * 3.f : 0.f;
		Sum += W.Knack == EKnack::Shockline ? PerBlow * 0.7f : 0.f;                       // every third blow, three foes
		return Sum;
	}
	default:
	{
		float Sum = Style.bMelee ? Main * W.Reach : Reach >= 900.f ? Main : Main * 0.5f * Reach / 900.f;
		Sum *= W.Knack == EKnack::Far ? 1.4f : W.Knack == EKnack::Tip ? 1.3f : W.Knack == EKnack::Salvo ? 7.f / 6.f
			: W.Knack == EKnack::Foreman ? 1.15f : W.Knack == EKnack::Opener ? 1.08f : 1.f;
		Sum += W.Knack == EKnack::Shockline ? PerBlow * 0.7f * 0.8f / 3.f : 0.f;
		return Sum;
	}
	}
}

// ---------------------------------------------------------------- Words

FText GloamArsenal::KnackBlurb(EKnack Knack)
{
	switch (Knack)
	{
	case EKnack::Swell:      return LOCTEXT("Swell", "Its hits burst for 45% weapon damage, 1.5 meters around.");
	case EKnack::Stitch:     return LOCTEXT("Stitch", "Every fifth hit in a row on the same foe deals 100% weapon damage on top.");
	case EKnack::Ricochet:   return LOCTEXT("Ricochet", "Each hit leaps on to another foe within 4.5 meters for 60% of its damage.");
	case EKnack::Near:       return LOCTEXT("Near", "35% more damage to foes within 3 meters.");
	case EKnack::Tip:        return LOCTEXT("Tip", "30% more damage to foes more than 2 meters away: strike with the tip.");
	case EKnack::Far:        return LOCTEXT("Far", "The farther the foe, the harder it hits: up to 40% more at 10 meters.");
	case EKnack::Drum:       return LOCTEXT("Drum", "Every fourth hit in a row on the same foe staggers it and deals 60% weapon damage on top.");
	case EKnack::Shockline:  return LOCTEXT("Shockline", "Every third blow sends a crack 6.5 meters ahead for 70% weapon damage.");
	case EKnack::Salvo:      return LOCTEXT("Salvo", "Every sixth attack goes off twice.");
	case EKnack::Opener:     return LOCTEXT("Opener", "50% more damage to foes above 90% health.");
	case EKnack::Bleed:      return LOCTEXT("Bleed", "Every fourth hit in a row on the same foe opens a wound: 90% weapon damage over 3 seconds.");
	case EKnack::Foreman:    return LOCTEXT("Foreman", "Marks what it hits: your machines deal 25% more to it for 4 seconds.");
	case EKnack::Drag:       return LOCTEXT("Drag", "Cuts all around you and drags foes closer.");
	case EKnack::Whirl:      return LOCTEXT("Whirl", "Swings all the way around you, four blows to a row.");
	case EKnack::Returns:    return LOCTEXT("Returns", "Passes through everything, turns at the end of its line and strikes again on the way home.");
	case EKnack::AfterSkill: return LOCTEXT("AfterSkill", "After any other skill, your next basic hit deals 60% more damage.");
	case EKnack::Alms:       return LOCTEXT("Alms", "Every foe you fell gives back 4 of your gauge.");
	case EKnack::Bulwark:    return LOCTEXT("Bulwark", "You take 15% less harm while you stand your ground.");
	case EKnack::Thorns:     return LOCTEXT("Thorns", "A foe that strikes you from within 3.5 meters takes 80% weapon damage.");
	case EKnack::Surprise:   return LOCTEXT("Surprise", "Your first hit within 2 seconds of a dodge deals 80% more damage.");
	case EKnack::Finisher:   return LOCTEXT("Finisher", "20% more damage to foes below 30% health.");
	case EKnack::Wake:       return LOCTEXT("Wake", "A dodge leaves sparks where it began: 90% weapon damage, 2 meters around.");
	case EKnack::Vent:       return LOCTEXT("Vent", "Every fifth skill lets off steam: 130% weapon damage, 2.6 meters around you.");
	case EKnack::Crew:       return LOCTEXT("Crew", "Every working machine takes 2% off all harm to you, up to five of them.");
	case EKnack::Brace:      return LOCTEXT("Brace", "You take 15% less harm while below 35% health.");
	default:                 return FText::GetEmpty();
	}
}

FText GloamArsenal::TraitText(FName Base)
{
	const FText Knack = KnackBlurb(KnackOf(Base));
	switch (WeightOf(Base))
	{
	case EWeight::Light:
		return FText::Format(LOCTEXT("LightTrait", "Light. Three light pieces: a dodge makes you 25% faster for 1.5 seconds. {0}"), Knack);
	case EWeight::Middle:
		return FText::Format(LOCTEXT("MiddleTrait", "Middle weight. Three middle pieces: your skills cost 10% less. {0}"), Knack);
	case EWeight::Heavy:
		return FText::Format(LOCTEXT("HeavyTrait", "Heavy. Three heavy pieces: 8% off all harm. {0}"), Knack);
	default:
		break;
	}
	const FWeapon& Weapon = WeaponOf(Base);
	if (Weapon.Base.IsNone())
	{
		return Knack;
	}
	const FText Pace = Weapon.Every >= 1.5f ? LOCTEXT("PaceSlow", "Slow and heavy") : Weapon.Every >= 1.1f ? LOCTEXT("PaceCalm", "Unhurried")
		: Weapon.Every <= 0.75f ? LOCTEXT("PaceQuick", "Very quick") : LOCTEXT("PaceEven", "Even paced");
	const FText Reach = Weapon.Reach >= 1.3f ? LOCTEXT("ReachLong", "long reach") : Weapon.Reach <= 0.65f ? LOCTEXT("ReachShort", "short reach")
		: LOCTEXT("ReachPlain", "common reach");
	return FText::Format(LOCTEXT("WeaponTrait", "{0}, {1}. {2}"), Pace, Reach, Knack);
}

// ---------------------------------------------------------------- Rows for the item tables

void GloamArsenal::AddBases(TArray<FGloamItemBase>& Rows)
{
	using S = EGloamStat;
	using P = TPair<EGloamStat, float>;
	const auto Put = [&Rows](const TCHAR* Id, EGloamSlot Slot, const FText& Name, std::initializer_list<P> Stats,
		const TCHAR* Held = nullptr, EGloamHeroClass Who = EGloamHeroClass::Count)
	{
		FGloamItemBase& Row = Rows.AddDefaulted_GetRef();
		Row.Id = FName(Id);
		Row.Slot = Slot;
		Row.Name = Name;
		for (const P& Stat : Stats)
		{
			FGloamAffix& Line = Row.Stats.AddDefaulted_GetRef();
			Line.Stat = Stat.Key;
			Line.Value = Stat.Value;
		}
		Row.HeldMesh = Held ? FName(Held) : NAME_None;
		Row.ClassMask = Who < EGloamHeroClass::Count ? GloamRulesInner::ClassBit(Who) : ~0ull;
	};
	constexpr EGloamHeroClass Wizard = EGloamHeroClass::Wizard;
	constexpr EGloamHeroClass Bellwarden = EGloamHeroClass::Bellwarden;
	constexpr EGloamHeroClass Harrier = EGloamHeroClass::Harrier;
	constexpr EGloamHeroClass Wickblade = EGloamHeroClass::Wickblade;
	constexpr EGloamHeroClass Clockwright = EGloamHeroClass::Clockwright;
	constexpr EGloamSlot Hand = EGloamSlot::Weapon;
	constexpr EGloamSlot Off = EGloamSlot::Offhand;

	GloamVigil::AddBases(Rows);
	GloamReachGear::AddBases(Rows);
	// ---- Weapons. What each does to the basic attack stands in Weapons() above.
	Put(TEXT("HarbourCrook"), Hand, LOCTEXT("HarbourCrook", "Harbor Crook"), { P(S::WeaponDamage, 12.f) }, TEXT("SM_HeldLampstaff"), Wizard);
	Put(TEXT("PrismFan"), Hand, LOCTEXT("PrismFan", "Prism Fan"), { P(S::WeaponDamage, 11.f) }, TEXT("SM_HeldTuningFork"), Wizard);
	Put(TEXT("NeedleWand"), Hand, LOCTEXT("NeedleWand", "Needle Wand"), { P(S::WeaponDamage, 10.5f) }, TEXT("SM_HeldBrassRod"), Wizard);
	Put(TEXT("MothLantern"), Hand, LOCTEXT("MothLantern", "Moth Lantern"), { P(S::WeaponDamage, 11.5f) }, TEXT("SM_HeldSnuffLamp"), Wizard);
	Put(TEXT("PierPike"), Hand, LOCTEXT("PierPike", "Pier Pike"), { P(S::WeaponDamage, 12.f) }, TEXT("SM_HeldAnchorHook"), Bellwarden);
	Put(TEXT("TideFlail"), Hand, LOCTEXT("TideFlail", "Tide Flail"), { P(S::WeaponDamage, 11.5f) }, TEXT("SM_HeldClapperMaul"), Bellwarden);
	Put(TEXT("PairedClappers"), Hand, LOCTEXT("PairedClappers", "Paired Clappers"), { P(S::WeaponDamage, 11.5f) }, TEXT("SM_HeldBellHammer"), Bellwarden);
	Put(TEXT("CapstanSledge"), Hand, LOCTEXT("CapstanSledge", "Capstan Sledge"), { P(S::WeaponDamage, 12.5f) }, TEXT("SM_HeldClapperMaul"), Bellwarden);
	Put(TEXT("LongArbalest"), Hand, LOCTEXT("LongArbalest", "Long Arbalest"), { P(S::WeaponDamage, 12.f) }, TEXT("SM_HeldHarpoonGun"), Harrier);
	Put(TEXT("ScatterBow"), Hand, LOCTEXT("ScatterBow", "Scatter Bow"), { P(S::WeaponDamage, 11.f) }, TEXT("SM_HeldTwinCrossbow"), Harrier);
	Put(TEXT("HomingGaff"), Hand, LOCTEXT("HomingGaff", "Homing Gaff"), { P(S::WeaponDamage, 11.f) }, TEXT("SM_HeldReelBow"), Harrier);
	Put(TEXT("ReelRepeater"), Hand, LOCTEXT("ReelRepeater", "Reel Repeater"), { P(S::WeaponDamage, 11.f) }, TEXT("SM_HeldTwinCrossbow"), Harrier);
	Put(TEXT("LongTaper"), Hand, LOCTEXT("LongTaper", "Long Taper"), { P(S::WeaponDamage, 12.f) }, TEXT("SM_HeldGlassStilettos"), Wickblade);
	Put(TEXT("ReapingSickles"), Hand, LOCTEXT("ReapingSickles", "Reaping Sickles"), { P(S::WeaponDamage, 11.5f) }, TEXT("SM_HeldHookKnives"), Wickblade);
	Put(TEXT("PaperRazors"), Hand, LOCTEXT("PaperRazors", "Paper Razors"), { P(S::WeaponDamage, 11.5f) }, TEXT("SM_HeldWickKnives"), Wickblade);
	Put(TEXT("ChainLamps"), Hand, LOCTEXT("ChainLamps", "Chain Lamps"), { P(S::WeaponDamage, 11.5f) }, TEXT("SM_HeldSnuffLamp"), Wickblade);
	Put(TEXT("BoilerMortar"), Hand, LOCTEXT("BoilerMortar", "Boiler Mortar"), { P(S::WeaponDamage, 12.f) }, TEXT("SM_HeldSpringHammer"), Clockwright);
	Put(TEXT("SparkWelder"), Hand, LOCTEXT("SparkWelder", "Spark Welder"), { P(S::WeaponDamage, 11.f) }, TEXT("SM_HeldRivetGun"), Clockwright);
	Put(TEXT("SprungSlinger"), Hand, LOCTEXT("SprungSlinger", "Sprung Slinger"), { P(S::WeaponDamage, 11.5f) }, TEXT("SM_HeldWindingKey"), Clockwright);
	Put(TEXT("ForemansBaton"), Hand, LOCTEXT("ForemansBaton", "Foreman's Baton"), { P(S::WeaponDamage, 11.5f) }, TEXT("SM_HeldSpringHammer"), Clockwright);

	// ---- Off-hands, each with a trait of its own.
	Put(TEXT("WeatherGlass"), Off, LOCTEXT("WeatherGlass", "Weather Glass"), { P(S::SpellPower, 0.04f), P(S::Mana, 8.f) }, TEXT("SM_HeldLens"), Wizard);
	Put(TEXT("FerryLedger"), Off, LOCTEXT("FerryLedger", "Ferry Ledger"), { P(S::CooldownCut, 0.03f), P(S::Health, 5.f) }, TEXT("SM_HeldLogbook"), Wizard);
	Put(TEXT("HarbourDoor"), Off, LOCTEXT("HarbourDoor", "Harbor Door"), { P(S::Armour, 17.f), P(S::MoveSpeed, -0.04f) }, TEXT("SM_HeldTowerPlate"), Bellwarden);
	Put(TEXT("SpikedFender"), Off, LOCTEXT("SpikedFender", "Spiked Fender"), { P(S::Armour, 6.f), P(S::CritDamage, 0.08f) }, TEXT("SM_HeldBrassBuckler"), Bellwarden);
	Put(TEXT("GullGlove"), Off, LOCTEXT("GullGlove", "Gull Glove"), { P(S::DodgeRecharge, 0.08f), P(S::CritChance, 0.02f) }, TEXT("SM_HeldHuntersHorn"), Harrier);
	Put(TEXT("OiledQuiver"), Off, LOCTEXT("OiledQuiver", "Oiled Quiver"), { P(S::CastSpeed, 0.04f), P(S::Mana, 6.f) }, TEXT("SM_HeldBarbQuiver"), Harrier);
	Put(TEXT("MirrorDirk"), Off, LOCTEXT("MirrorDirk", "Mirror Dirk"), { P(S::CritChance, 0.03f) }, TEXT("SM_HeldHookKnives"), Wickblade);
	Put(TEXT("SmokePouch"), Off, LOCTEXT("SmokePouch", "Smoke Pouch"), { P(S::DodgeRecharge, 0.12f) }, TEXT("SM_HeldThrowingBelt"), Wickblade);
	Put(TEXT("SpareBoiler"), Off, LOCTEXT("SpareBoiler", "Spare Boiler"), { P(S::EmberPower, 0.08f) }, TEXT("SM_HeldGearCase"), Clockwright);
	Put(TEXT("MagnetBoard"), Off, LOCTEXT("MagnetBoard", "Magnet Board"), { P(S::Armour, 4.f), P(S::Mana, 8.f) }, TEXT("SM_HeldToolRoll"), Clockwright);

	// ---- Armour in three weights: light gives speed and little armour, heavy much armour and takes something for it.
	Put(TEXT("GullMask"), EGloamSlot::Helmet, LOCTEXT("GullMask", "Gull Mask"), { P(S::Armour, 2.f), P(S::DodgeRecharge, 0.07f) });
	Put(TEXT("ChartCap"), EGloamSlot::Helmet, LOCTEXT("ChartCap", "Chart Cap"), { P(S::Armour, 5.f), P(S::CooldownCut, 0.03f) });
	Put(TEXT("KettleHelm"), EGloamSlot::Helmet, LOCTEXT("KettleHelm", "Kettle Helm"), { P(S::Armour, 14.f), P(S::DodgeRecharge, -0.06f) });
	Put(TEXT("SailclothJerkin"), EGloamSlot::Chest, LOCTEXT("SailclothJerkin", "Sailcloth Jerkin"), { P(S::Armour, 4.f), P(S::MoveSpeed, 0.05f) });
	Put(TEXT("SignalCoat"), EGloamSlot::Chest, LOCTEXT("SignalCoat", "Signal Coat"), { P(S::Armour, 9.f), P(S::Mana, 10.f) });
	Put(TEXT("BulkheadPlate"), EGloamSlot::Chest, LOCTEXT("BulkheadPlate", "Bulkhead Plate"), { P(S::Armour, 21.f), P(S::MoveSpeed, -0.05f) });
	Put(TEXT("ThimbleGloves"), EGloamSlot::Gloves, LOCTEXT("ThimbleGloves", "Thimble Gloves"), { P(S::Armour, 1.f), P(S::CastSpeed, 0.06f) });
	Put(TEXT("SplicingGloves"), EGloamSlot::Gloves, LOCTEXT("SplicingGloves", "Splicing Gloves"), { P(S::Armour, 4.f), P(S::Mana, 7.f) });
	Put(TEXT("ViceGauntlets"), EGloamSlot::Gloves, LOCTEXT("ViceGauntlets", "Vice Gauntlets"), { P(S::Armour, 11.f), P(S::CastSpeed, -0.04f) });
	Put(TEXT("ReedSlippers"), EGloamSlot::Boots, LOCTEXT("ReedSlippers", "Reed Slippers"), { P(S::Armour, 1.f), P(S::MoveSpeed, 0.08f) });
	Put(TEXT("DocksideBoots"), EGloamSlot::Boots, LOCTEXT("DocksideBoots", "Dockside Boots"), { P(S::Armour, 5.f), P(S::MoveSpeed, 0.03f) });
	Put(TEXT("BallastBoots"), EGloamSlot::Boots, LOCTEXT("BallastBoots", "Ballast Boots"), { P(S::Armour, 13.f), P(S::MoveSpeed, -0.05f) });

	// ---- Neck and fingers.
	Put(TEXT("TallyWhistle"), EGloamSlot::Amulet, LOCTEXT("TallyWhistle", "Tally Whistle"), { P(S::Luck, 0.05f) });
	Put(TEXT("SaltLocket"), EGloamSlot::Amulet, LOCTEXT("SaltLocket", "Salt Locket"), { P(S::Health, 9.f) });
	Put(TEXT("BrokenCompass"), EGloamSlot::Amulet, LOCTEXT("BrokenCompass", "Broken Compass"), { P(S::MoveSpeed, 0.03f), P(S::CritDamage, 0.06f) });
	Put(TEXT("KnottedRing"), EGloamSlot::RingLeft, LOCTEXT("KnottedRing", "Knotted Ring"), { P(S::Armour, 4.f) });
	Put(TEXT("CinderBand"), EGloamSlot::RingLeft, LOCTEXT("CinderBand", "Cinder Band"), { P(S::EmberPower, 0.05f) });
	Put(TEXT("TwinBand"), EGloamSlot::RingLeft, LOCTEXT("TwinBand", "Twin Band"), { P(S::CritChance, 0.015f) });
	Put(TEXT("TarRing"), EGloamSlot::RingLeft, LOCTEXT("TarRing", "Tar Ring"), { P(S::Health, 5.f) });
}

void GloamArsenal::AddAffixes(TArray<GloamRulesInner::FAffixRow>& Rows)
{
	using namespace GloamArsenalLocal;
	using S = EGloamStat;
	const auto Put = [&Rows](EGloamStat Stat, float Low, float High, float Grow, uint32 Slots, const TCHAR* Word, const FText& Label)
	{
		if (!Rows.IsValidIndex(GloamIndex(Stat)))
		{
			return;
		}
		FAffixRow& Row = Rows[GloamIndex(Stat)];
		Row.Stat = Stat;
		Row.Low = Low;
		Row.High = High;
		Row.Grow = Grow;
		Row.Curve = GloamRulesInner::ECurve::Steps;
		Row.Slots = Slots;
		Row.bPercent = true;
		Row.Word = Word;
		Row.Label = Label;
	};
	// Each asks for something, so each gives about twice what a line of plain damage would.
	Put(S::VersusOpen, 0.12f, 0.22f, 0.0010f, OnWeapon | OnGloves | OnRings, TEXT("Prying"), LOCTEXT("StatVersusOpen", "Damage to Staggered or Rooted Foes"));
	Put(S::AfterDodge, 0.10f, 0.18f, 0.0008f, OnBoots | OnAmulet | OnWeapon, TEXT("Light-Footed"), LOCTEXT("StatAfterDodge", "Damage for 2 s after a Dodge"));
	Put(S::PerFoeNear, 0.02f, 0.04f, 0.0002f, OnChest | OnWeapon | OnHelmet, TEXT("Thronged"), LOCTEXT("StatPerFoeNear", "Damage per Foe within 4 m, up to 5"));
	Put(S::LowGauge, 0.10f, 0.20f, 0.0008f, OnOffhand | OnRings, TEXT("Thirsty"), LOCTEXT("StatLowGauge", "Damage while Gauge is below 1/3"));
	Put(S::FullGauge, 0.08f, 0.16f, 0.0008f, OnOffhand | OnHelmet, TEXT("Topped-Up"), LOCTEXT("StatFullGauge", "Damage while Gauge is above 2/3"));
	Put(S::VersusLone, 0.12f, 0.22f, 0.0010f, OnWeapon | OnAmulet, TEXT("Duelling"), LOCTEXT("StatVersusLone", "Damage to a Foe on its own"));
	Put(S::VersusFar, 0.08f, 0.16f, 0.0008f, OnWeapon | OnHelmet | OnGloves, TEXT("Far-Sighted"), LOCTEXT("StatVersusFar", "Damage to Foes beyond 7 m"));
	Put(S::VersusClose, 0.07f, 0.14f, 0.0007f, OnWeapon | OnHelmet | OnGloves, TEXT("Elbowing"), LOCTEXT("StatVersusClose", "Damage to Foes within 2.5 m"));
	Put(S::VersusAiling, 0.05f, 0.09f, 0.0005f, OnOffhand | OnGloves | OnRings, TEXT("Meddling"), LOCTEXT("StatVersusAiling", "Damage per Ailment on the Foe"));
	Put(S::LowHealth, 0.12f, 0.24f, 0.0010f, OnChest | OnAmulet, TEXT("Cornered"), LOCTEXT("StatLowHealth", "Damage while below 40% Health"));
	Put(S::StillGuard, 0.05f, 0.09f, 0.0003f, OnChest | OnBoots | OnHelmet, TEXT("Immovable"), LOCTEXT("StatStillGuard", "Harm taken while standing still"));
	Put(S::Weave, 0.14f, 0.26f, 0.0010f, OnGloves | OnRings | OnOffhand, TEXT("Weaving"), LOCTEXT("StatWeave", "Skill Damage after 3 basic Hits"));
}

void GloamArsenal::AddPowers(TArray<GloamRulesInner::FPowerRow>& Rows)
{
	using namespace GloamArsenalLocal;
	using P = EGloamPower;
	EGloamHeroClass Who = EGloamHeroClass::Wizard;
	const auto Put = [&Rows, &Who](EGloamPower Which, uint32 Slots, const FText& Name, const FText& Blurb)
	{
		if (!Rows.IsValidIndex(GloamIndex(Which)))
		{
			return;
		}
		FPowerRow& Row = Rows[GloamIndex(Which)];
		Row.Power = Which;
		Row.Slots = Slots;
		Row.ClassMask = GloamRulesInner::ClassBit(Who);
		Row.Name = Name;
		Row.Blurb = Blurb;
	};

	Put(P::ThawingDart, OnWeapon | OnGloves, LOCTEXT("ThawingDart", "Thawing Dart"), LOCTEXT("ThawingDartBlurb", "A Lamp Dart that hits a chilled foe takes half a second off Glass Lance."));
	Put(P::ShatterLine, OnWeapon | OnOffhand, LOCTEXT("ShatterLine", "Shatter Line"), LOCTEXT("ShatterLineBlurb", "Chilled foes struck by Glass Lance burst into ice: 120% weapon damage to those 2 meters around."));
	Put(P::TurningTide, OnBoots | OnRings, LOCTEXT("TurningTide", "Turning Tide"), LOCTEXT("TurningTideBlurb", "A Tidal Ring that strikes four foes makes Volt Tether ready at once."));
	Put(P::KiteSparks, OnGloves | OnAmulet, LOCTEXT("KiteSparks", "Kite Sparks"), LOCTEXT("KiteSparksBlurb", "Every foe struck by Volt Tether throws a volt dart at another foe for 50% weapon damage."));
	Put(P::FallingHour, OnHelmet | OnChest, LOCTEXT("FallingHour", "Falling Hour"), LOCTEXT("FallingHourBlurb", "Each foe that Lodestar strikes takes one second off its cooldown, five at most."));

	Who = EGloamHeroClass::Bellwarden;
	Put(P::TollingAnchor, OnGloves | OnWeapon, LOCTEXT("TollingAnchor", "Tolling Anchor"), LOCTEXT("TollingAnchorBlurb", "Whatever Anchor Toss strikes rings half a second later: 150% weapon damage, 2.2 meters around."));
	Put(P::SurfBreaker, OnBoots | OnRings, LOCTEXT("SurfBreaker", "Surf Breaker"), LOCTEXT("SurfBreakerBlurb", "Every eighth hit of Riptide sends out a wave: 120% weapon damage, 4 meters around you."));
	Put(P::ClosedGate, OnOffhand | OnChest, LOCTEXT("ClosedGate", "Closed Gate"), LOCTEXT("ClosedGateBlurb", "The first Maul Swing within 6 seconds of Brass Guard also slams all around you for 250% weapon damage and staggers."));
	Put(P::HungryFault, OnWeapon | OnAmulet, LOCTEXT("HungryFault", "Hungry Fault"), LOCTEXT("HungryFaultBlurb", "Every foe that falls to Fault Line gives 15 Pressure and takes 1.5 seconds off its cooldown."));
	Put(P::ReliefBell, OnHelmet | OnRings, LOCTEXT("ReliefBell", "Relief Bell"), LOCTEXT("ReliefBellBlurb", "A Bell Slam that strikes three foes heals 6% of your health."));

	Who = EGloamHeroClass::Harrier;
	Put(P::HarpoonersDebt, OnWeapon | OnAmulet, LOCTEXT("HarpoonersDebt", "Harpooner's Debt"), LOCTEXT("HarpoonersDebtBlurb", "Whatever Pinning Harpoon struck bursts 3 seconds later: 200% weapon damage, 2.2 meters around."));
	Put(P::BackwardQuiver, OnOffhand | OnBoots, LOCTEXT("BackwardQuiver", "Backward Quiver"), LOCTEXT("BackwardQuiverBlurb", "Fan Volley within 1.5 seconds of a dodge also fires five barbs behind you at 60% damage."));
	Put(P::StrayGull, OnHelmet | OnRings, LOCTEXT("StrayGull", "Stray Gull"), LOCTEXT("StrayGullBlurb", "Every fifth hit of Barb Shot calls down a gull: 130% weapon damage as volt."));
	Put(P::ThornSnare, OnGloves | OnBoots, LOCTEXT("ThornSnare", "Thorn Snare"), LOCTEXT("ThornSnareBlurb", "When Reel Snare shuts, barbs rain on it for 2 seconds."));
	Put(P::RainMark, OnChest | OnWeapon, LOCTEXT("RainMark", "Rain Mark"), LOCTEXT("RainMarkBlurb", "Foes struck by Barb Rain take 60% more from the next Barb Shot."));

	Who = EGloamHeroClass::Wickblade;
	Put(P::BurntShadow, OnBoots | OnChest, LOCTEXT("BurntShadow", "Burned Shadow"), LOCTEXT("BurntShadowBlurb", "Flicker Step leaves a shadow that bursts after a moment: 150% weapon damage, 2.2 meters around."));
	Put(P::WideNet, OnGloves | OnOffhand, LOCTEXT("WideNet", "Wide Net"), LOCTEXT("WideNetBlurb", "Hook and Pull also draws in foes within 3 meters of the one it caught, for 110% weapon damage."));
	Put(P::ShortFuse, OnWeapon | OnRings, LOCTEXT("ShortFuse", "Short Fuse"), LOCTEXT("ShortFuseBlurb", "Every Wick Cut on a burning foe takes 0.4 seconds off Thousand Wicks."));
	Put(P::EmptyRoom, OnHelmet | OnAmulet, LOCTEXT("EmptyRoom", "Empty Room"), LOCTEXT("EmptyRoomBlurb", "After Gutter Out your first three hits splash: 90% weapon damage, 2 meters around the foe."));
	Put(P::OpenCurtain, OnWeapon | OnChest, LOCTEXT("OpenCurtain", "Open Curtain"), LOCTEXT("OpenCurtainBlurb", "A kill with Thousand Wicks makes Flicker Step and Heel Turn ready at once."));

	Who = EGloamHeroClass::Clockwright;
	Put(P::ForemansChalk, OnWeapon | OnGloves, LOCTEXT("ForemansChalk", "Foreman's Chalk"), LOCTEXT("ForemansChalkBlurb", "Your machines deal 30% more to the foe you last hit with Rivet Shot, for 3 seconds."));
	Put(P::MouseKing, OnHelmet | OnAmulet, LOCTEXT("MouseKing", "Mouse King"), LOCTEXT("MouseKingBlurb", "Foes that fall to Clockwork Mice burst as well: 100% weapon damage, 2 meters around."));
	Put(P::SalvageCrank, OnRings | OnBoots, LOCTEXT("SalvageCrank", "Salvage Crank"), LOCTEXT("SalvageCrankBlurb", "Magnet Crank scorches every foe it catches, and each gives 4 Tension."));
	Put(P::WarmGears, OnChest | OnWeapon, LOCTEXT("WarmGears", "Warm Gears"), LOCTEXT("WarmGearsBlurb", "For 6 seconds after Overwind, Rivet Shot deals 40% more damage."));
	Put(P::PocketOrbit, OnOffhand | OnAmulet, LOCTEXT("PocketOrbit", "Pocket Orbit"), LOCTEXT("PocketOrbitBlurb", "Hits of Great Orrery take 0.15 seconds off your other cooldowns, one second each second at most."));
}

#undef LOCTEXT_NAMESPACE
