// Lenses: what each one does, which skill it can do it to, and the numbers of a skill with its lenses in.
// Docs/DESIGN_V3.md section 3.
#include "GloamRules.h"
#include "Rules/GloamArsenal.h"
#include "Rules/GloamCalling.h"
#include "Foes/GloamCompanion.h"

#define LOCTEXT_NAMESPACE "GloamLenses"

namespace GloamLensesLocal
{
	// What a skill has that a lens can work on, already at rank 1. A size or a number that only comes with rank 5 or 10
	// does not count: the lens would do nothing until then.
	enum EHook : uint32
	{
		None = 0,
		Area = 1 << 0,        // Radius is a size on the floor, or half the width of a line: Broad
		Sweep = 1 << 1,         // a sweep with a fixed angle: Broad, through AreaScale
		Reach = 1 << 2,       // Range: Long
		Time = 1 << 3,        // Seconds is how long it lasts, not a delay or a pace: Long
		Jumps = 1 << 4,       // Radius is the length of a jump: Long
		Bodies = 1 << 5,      // Count is bolts, bodies, machines or jumps: Split
		Twin = 1 << 6,        // one thing is thrown and Count means something else: Split, through Extra
		Harm = 1 << 7,        // its blows hurt: Hungry, Shatter, the three elements
		Strength = 1 << 8,    // Damage matters at all: Heavy
		Again = 1 << 9,       // may go off a second time by itself: Echo
		Middle = 1 << 10,     // strikes a place and not a body: Gather
		Cover = 1 << 11,      // used now and then, so a ward each time is fair: Guard
	};
	constexpr uint32 Blow = Harm | Strength;

	struct FHooks
	{
		uint32 Of[GloamCount<EGloamSpell>()] = {};
	};

	FHooks MakeHooks()
	{
		FHooks H;
		const auto Put = [&H](EGloamSpell Spell, uint32 Bits) { H.Of[GloamIndex(Spell)] = Bits; };
		using S = EGloamSpell;

		Put(S::LampDart,       Blow | Reach | Bodies | Again);
		Put(S::GlassLance,     Blow | Area | Reach | Again | Cover);
		Put(S::TidalRing,      Blow | Area | Middle | Again | Cover);
		Put(S::VoltTether,     Blow | Reach | Jumps | Bodies | Again | Cover);
		Put(S::StillPool,      Blow | Area | Reach | Time | Middle | Again | Cover);
		Put(S::LensWard,       Strength | Time);                                    // is a ward already, and hurts nobody
		Put(S::Lodestar,       Blow | Area | Reach | Middle | Again | Cover);       // Seconds is the fall
		Put(S::LittleOrrery,   Blow | Area | Time | Bodies | Cover);                // a second one would only replace the first

		Put(S::MaulSwing,      Blow | Area | Sweep | Reach | Middle | Again);
		Put(S::AnchorToss,     Blow | Area | Reach | Bodies | Again | Cover);
		Put(S::BellSlam,       Blow | Area | Middle | Again | Cover);               // Count is how often it rings
		Put(S::BreakerCharge,  Blow | Area | Reach | Cover);                        // nobody wants to be thrown forward twice
		Put(S::BrassGuard,     Blow | Time | Cover);
		Put(S::Riptide,        Blow | Area | Middle | Cover);                       // Seconds is one turn
		Put(S::DeepToll,       Blow | Area | Time | Middle | Again | Cover);
		Put(S::FaultLine,      Blow | Area | Reach | Bodies | Middle | Again | Cover);

		Put(S::BarbShot,       Blow | Reach | Bodies | Again);
		Put(S::FanVolley,      Blow | Reach | Bodies | Again | Cover);
		Put(S::ReelSnare,      Blow | Area | Reach | Time | Middle | Again | Cover);        // Count is how many may lie about
		Put(S::HoundCall,      Blow | Reach | Time | Again | Cover);
		Put(S::SmokeLamp,      Area | Time | Cover);
		Put(S::PinningHarpoon, Blow | Area | Reach | Time | Twin | Again | Cover);
		Put(S::GullFlock,      Blow | Reach | Time | Bodies | Again | Cover);
		Put(S::BarbRain,       Blow | Area | Reach | Time | Middle | Again | Cover);

		Put(S::WickCut,        Blow | Sweep | Reach | Again);
		Put(S::FlickerStep,    Blow | Reach | Cover);
		Put(S::LampToss,       Blow | Area | Reach | Time | Bodies | Middle | Again | Cover);
		Put(S::HeelTurn,       Blow | Reach | Bodies | Cover);
		Put(S::GutterOut,      Strength | Time | Cover);                            // Damage is what the next hit gains
		Put(S::HookAndPull,    Blow | Area | Reach | Bodies | Cover);
		Put(S::ThousandWicks,  Blow | Reach | Cover);                               // Seconds is the pace, Count the cuts
		Put(S::LastLight,      Blow | Reach | Time | Bodies | Again | Cover);

		Put(S::RivetShot,      Blow | Reach | Bodies | Again);
		Put(S::SpitterTurret,  Blow | Reach | Time | Bodies | Again | Cover);
		Put(S::ClockworkMice,  Blow | Area | Reach | Time | Bodies | Middle | Again | Cover);
		Put(S::CoilPost,       Blow | Area | Reach | Time | Bodies | Again | Cover);
		Put(S::Overwind,       Time | Cover);
		Put(S::WalkingEngine,  Blow | Time | Bodies | Cover);
		Put(S::MagnetCrank,    Blow | Area | Reach | Time | Again | Cover);         // gathers by itself
		Put(S::GreatOrrery,    Blow | Area | Time | Bodies | Cover);
		return H;
	}

	uint32 HooksOf(EGloamSpell Spell)
	{
		static const FHooks All = MakeHooks();
		const int32 Index = GloamIndex(Spell);
		return Index > 0 && Index < GloamCount<EGloamSpell>() ? All.Of[Index] : 0u;
	}

	const TArray<FGloamLensInfo>& Rows()
	{
		static const TArray<FGloamLensInfo> All = []()
		{
			TArray<FGloamLensInfo> R;
			R.SetNum(GloamCount<EGloamLens>());                     // entry 0 stays empty: EGloamLens::None
			const auto Put = [&R](EGloamLens Kind, float First, float Step, const FLinearColor& Colour, const FText& Name)
			{
				FGloamLensInfo& Row = R[GloamIndex(Kind)];
				Row.Kind = Kind;
				Row.Name = Name;
				Row.First = First;
				Row.Step = Step;
				Row.Colour = Colour;
			};
			// Split, Swift and Thrifty take something away, so their amounts are below zero.
			Put(EGloamLens::Broad,    0.15f,  0.05f, FLinearColor(0.45f, 0.80f, 0.55f), LOCTEXT("Broad", "Broad"));
			Put(EGloamLens::Long,     0.20f,  0.05f, FLinearColor(0.45f, 0.65f, 0.90f), LOCTEXT("Long", "Long"));
			Put(EGloamLens::Split,   -0.18f,  0.04f, FLinearColor(0.80f, 0.60f, 0.95f), LOCTEXT("Split", "Split"));
			Put(EGloamLens::Swift,   -0.10f, -0.03f, FLinearColor(0.95f, 0.90f, 0.45f), LOCTEXT("Swift", "Swift"));
			Put(EGloamLens::Heavy,    0.18f,  0.05f, FLinearColor(0.75f, 0.35f, 0.25f), LOCTEXT("Heavy", "Heavy"));
			Put(EGloamLens::Thrifty, -0.20f, -0.06f, FLinearColor(0.35f, 0.75f, 0.75f), LOCTEXT("Thrifty", "Thrifty"));
			Put(EGloamLens::Hungry,   0.015f, 0.005f, FLinearColor(0.90f, 0.25f, 0.40f), LOCTEXT("Hungry", "Hungry"));
			Put(EGloamLens::Echo,     0.12f,  0.04f, FLinearColor(0.70f, 0.80f, 0.95f), LOCTEXT("Echo", "Echo"));
			Put(EGloamLens::Ember,    0.06f,  0.04f, GloamElementColour(EGloamElement::Ember), LOCTEXT("Ember", "Ember"));
			Put(EGloamLens::Brine,    0.06f,  0.04f, GloamElementColour(EGloamElement::Brine), LOCTEXT("Brine", "Brine"));
			Put(EGloamLens::Volt,     0.06f,  0.04f, GloamElementColour(EGloamElement::Volt), LOCTEXT("Volt", "Volt"));
			Put(EGloamLens::Gather, 120.f,   40.f,   FLinearColor(0.30f, 0.45f, 0.75f), LOCTEXT("Gather", "Gather"));
			Put(EGloamLens::Shatter,  0.60f,  0.20f, FLinearColor(0.90f, 0.95f, 1.00f), LOCTEXT("Shatter", "Shatter"));
			Put(EGloamLens::Guard,    0.03f,  0.015f, FLinearColor(0.85f, 0.70f, 0.35f), LOCTEXT("Guard", "Guard"));
			return R;
		}();
		return All;
	}

	constexpr float HeavyCost = 1.25f;
	constexpr int32 TopQuality = GloamConst::LensQualities;

	EGloamElement ElementOf(EGloamLens Kind)
	{
		switch (Kind)
		{
		case EGloamLens::Ember: return EGloamElement::Ember;
		case EGloamLens::Brine: return EGloamElement::Brine;
		case EGloamLens::Volt:  return EGloamElement::Volt;
		default:                return EGloamElement::Count;
		}
	}

	// Puts one lens into the numbers and the effect.
	void Apply(const FGloamLens& Glass, uint32 Hooks, FGloamSpellNumbers& N, FGloamLensEffect& Out)
	{
		const float Amount = GloamRules::LensAmount(Glass);
		switch (Glass.Kind)
		{
		case EGloamLens::Broad:
			Out.AreaScale *= 1.f + Amount;
			if (Hooks & Area) { N.Radius *= 1.f + Amount; }
			break;
		case EGloamLens::Long:
			Out.LengthScale *= 1.f + Amount;
			if (Hooks & Reach) { N.Range *= 1.f + Amount; }
			if (Hooks & Time) { N.Seconds *= 1.f + Amount; }
			if (Hooks & Jumps) { N.Radius *= 1.f + Amount; }
			break;
		case EGloamLens::Split:
			Out.Extra += 1;
			if (Hooks & Bodies) { N.Count += 1; }
			Out.DamageScale *= 1.f + Amount;
			N.Damage *= 1.f + Amount;
			break;
		case EGloamLens::Swift:
			N.Cooldown *= 1.f + Amount;
			break;
		case EGloamLens::Heavy:
			Out.DamageScale *= 1.f + Amount;
			N.Damage *= 1.f + Amount;
			if (N.Mana > 0.f) { N.Mana *= HeavyCost; }
			break;
		case EGloamLens::Thrifty:
			N.Mana *= 1.f + Amount;                 // only set where Mana is a cost
			break;
		case EGloamLens::Hungry:
			Out.Leech += Amount;
			break;
		case EGloamLens::Echo:
			Out.EchoChance += Amount;
			break;
		case EGloamLens::Ember:
		case EGloamLens::Brine:
		case EGloamLens::Volt:
			Out.Element = ElementOf(Glass.Kind);
			Out.DamageScale *= 1.f + Amount;
			N.Damage *= 1.f + Amount;
			break;
		case EGloamLens::Gather:
			Out.Gather += Amount;
			break;
		case EGloamLens::Shatter:
			Out.Shatter += Amount;
			break;
		case EGloamLens::Guard:
			Out.Ward += Amount;
			break;
		default:
			break;
		}
	}
}

// ---------------------------------------------------------------- Table

const FGloamLensInfo& GloamRules::Lens(EGloamLens Kind)
{
	const TArray<FGloamLensInfo>& Rows = GloamLensesLocal::Rows();
	return Rows[Rows.IsValidIndex(GloamIndex(Kind)) ? GloamIndex(Kind) : 0];
}

float GloamRules::LensAmount(const FGloamLens& Glass)
{
	const FGloamLensInfo& Row = Lens(Glass.Kind);
	return Row.First + Row.Step * static_cast<float>(FMath::Clamp(Glass.Quality, 1, GloamLensesLocal::TopQuality) - 1);
}

FText GloamRules::LensBlurb(const FGloamLens& Glass)
{
	const float Amount = LensAmount(Glass);
	// One digit after the point only where there is one: 1.5% but 20%.
	const auto Digits = [](float Value)
	{
		const float Tenths = FMath::RoundToFloat(FMath::Abs(Value) * 10.f) / 10.f;
		return FText::AsCultureInvariant(FMath::IsNearlyEqual(Tenths, FMath::RoundToFloat(Tenths), 0.01f)
			? FString::Printf(TEXT("%.0f"), Tenths) : FString::Printf(TEXT("%.1f"), Tenths));
	};
	const FText Share = Digits(Amount * 100.f);
	switch (Glass.Kind)
	{
	case EGloamLens::Broad:   return FText::Format(LOCTEXT("BroadBlurb", "Area and arc +{0}%."), Share);
	case EGloamLens::Long:    return FText::Format(LOCTEXT("LongBlurb", "Range and duration +{0}%."), Share);
	case EGloamLens::Split:   return FText::Format(LOCTEXT("SplitBlurb", "One more bolt, body, machine or jump. All of them deal {0}% less damage."), Share);
	case EGloamLens::Swift:   return FText::Format(LOCTEXT("SwiftBlurb", "Cooldown -{0}%."), Share);
	case EGloamLens::Heavy:   return FText::Format(LOCTEXT("HeavyBlurb", "Damage +{0}%, but costs 25% more."), Share);
	case EGloamLens::Thrifty: return FText::Format(LOCTEXT("ThriftyBlurb", "Costs {0}% less."), Share);
	case EGloamLens::Hungry:  return FText::Format(LOCTEXT("HungryBlurb", "{0}% of the damage comes back to you as health."), Share);
	case EGloamLens::Echo:    return FText::Format(LOCTEXT("EchoBlurb", "{0}% chance to go off again for nothing, a moment later."), Share);
	case EGloamLens::Ember:   return FText::Format(LOCTEXT("EmberBlurb", "Turns the skill to Ember. Damage +{0}%."), Share);
	case EGloamLens::Brine:   return FText::Format(LOCTEXT("BrineBlurb", "Turns the skill to Brine. Damage +{0}%."), Share);
	case EGloamLens::Volt:    return FText::Format(LOCTEXT("VoltBlurb", "Turns the skill to Volt. Damage +{0}%."), Share);
	case EGloamLens::Gather:  return FText::Format(LOCTEXT("GatherBlurb", "Pulls foes {0} meters toward the middle of the hit."), Digits(Amount / 100.f));
	case EGloamLens::Shatter: return FText::Format(LOCTEXT("ShatterBlurb", "Foes that fall to this skill burst for {0}% weapon damage, 2 meters around."), Share);
	case EGloamLens::Guard:   return FText::Format(LOCTEXT("GuardBlurb", "Each use puts up a ward of {0}% of your health for 4 seconds."), Share);
	default:                  return FText::GetEmpty();
	}
}

bool GloamRules::LensFits(EGloamLens Kind, EGloamSpell Which)
{
	using namespace GloamLensesLocal;
	const uint32 Hooks = HooksOf(Which);
	if (Hooks == 0)
	{
		return false;
	}
	switch (Kind)
	{
	case EGloamLens::Broad:   return (Hooks & (Area | Sweep)) != 0;
	case EGloamLens::Long:    return (Hooks & (Reach | Time | Jumps)) != 0;
	case EGloamLens::Split:   return (Hooks & (Bodies | Twin)) != 0;
	case EGloamLens::Swift:   return true;                                       // for a basic attack it is the time between blows
	case EGloamLens::Heavy:   return (Hooks & Strength) != 0;
	case EGloamLens::Thrifty: return SpellNumbers(Which, 1).Mana > 0.f;
	case EGloamLens::Echo:    return (Hooks & Again) != 0;
	case EGloamLens::Gather:  return (Hooks & Middle) != 0;
	case EGloamLens::Guard:   return (Hooks & Cover) != 0;
	case EGloamLens::Hungry:
	case EGloamLens::Shatter:
	case EGloamLens::Ember:
	case EGloamLens::Brine:
	case EGloamLens::Volt:    return (Hooks & Harm) != 0;
	default:                  return false;
	}
}

int32 GloamRules::LensPlaces(int32 Rank)
{
	return Rank <= 0 ? 0 : Rank < GloamConst::SecondLensRank ? 1 : 2;
}

// ---------------------------------------------------------------- The numbers with lenses in

FGloamSpellNumbers GloamRules::Tuned(const FGloamHeroSave& Hero, EGloamSpell Which, int32 Rank, FGloamLensEffect* OutEffect)
{
	FGloamSpellNumbers N = SpellNumbers(Which, Rank);
	FGloamLensEffect Effect;
	if (const FGloamLensRack* Rack = Hero.SetLenses.Find(Which))
	{
		const uint32 Hooks = GloamLensesLocal::HooksOf(Which);
		const int32 Places = LensPlaces(FMath::Max(Rank, 1));
		if (Rack->First.IsValid() && LensFits(Rack->First.Kind, Which))
		{
			GloamLensesLocal::Apply(Rack->First, Hooks, N, Effect);
		}
		// Of two element lenses the second one decides what the skill is; the damage of both counts.
		if (Places > 1 && Rack->Second.IsValid() && Rack->Second.Kind != Rack->First.Kind && LensFits(Rack->Second.Kind, Which))
		{
			GloamLensesLocal::Apply(Rack->Second, Hooks, N, Effect);
		}
	}
	GloamCalling::Shape(Hero, Which, N, Effect);             // a borrowed skill: cost and damage of the pair
	GloamArsenal::Shape(Hero, Which, N);                     // the worn weapon's way with the basic attack, and middle armour
	N.Range *= GloamCompanions::RangeShare(Hero);            // Isolt's rope
	if (OutEffect)
	{
		*OutEffect = Effect;
	}
	return N;
}

float GloamRules::TunedDamage(const FGloamSheet& Sheet, const FGloamHeroSave& Hero, EGloamSpell Which, int32 Rank)
{
	FGloamLensEffect Effect;
	const FGloamSpellNumbers Numbers = Tuned(Hero, Which, Rank, &Effect);
	if (Which == EGloamSpell::LensWard)
	{
		return Sheet.MaxHealth * Numbers.Damage;
	}
	const EGloamElement Element = Effect.Element < EGloamElement::Count ? Effect.Element : Spell(Which).Element;
	return Sheet.WeaponDamage * Numbers.Damage * Sheet.ElementScale[FMath::Clamp(GloamIndex(Element), 0, GloamCount<EGloamElement>() - 1)];
}

// ---------------------------------------------------------------- Finding and grinding

FGloamLens GloamRules::RollLens(FRandomStream& Rng, int32 Floor, float Luck)
{
	FGloamLens Found;
	Found.Kind = static_cast<EGloamLens>(1 + Rng.RandHelper(GloamCount<EGloamLens>() - 1));
	// Better glass lies deeper: quality 2 from floor 6, 3 from floor 14, 4 from 24, 5 from 36. Each step up is one chance in four or so.
	const int32 From[GloamConst::LensQualities] = { 1, 6, 14, 24, 36 };
	const float Lucky = FMath::IsFinite(Luck) ? FMath::Clamp(1.f + 0.5f * Luck, 0.5f, 2.f) : 1.f;
	const float Chance = FMath::Min((0.20f + 0.002f * static_cast<float>(FMath::Clamp(Floor, 1, 100))) * Lucky, 0.6f);
	while (Found.Quality < GloamConst::LensQualities && Floor >= From[Found.Quality] && Rng.GetFraction() < Chance)
	{
		++Found.Quality;
	}
	return Found;
}

int32 GloamRules::GrindPrice(int32 Quality)
{
	// Two of a kind make the next quality, so a price a little over double keeps joining worth the trouble.
	return FMath::RoundToInt32(40.f * FMath::Pow(2.2f, static_cast<float>(FMath::Clamp(Quality, 1, GloamConst::LensQualities) - 1)));
}

int32 GloamRules::LensWorth(int32 Quality)
{
	return 10 * (1 << (FMath::Clamp(Quality, 1, GloamConst::LensQualities) - 1));
}

#undef LOCTEXT_NAMESPACE
