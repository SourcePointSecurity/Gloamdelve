#include "Rules/GloamGearRules.h"

#define LOCTEXT_NAMESPACE "GloamGearRules"

namespace GloamGearRulesLocal
{
	FString Percent(float Share)
	{
		const float Hundred = FMath::Abs(Share) * 100.f;
		const float Whole = FMath::RoundToFloat(Hundred);
		return FMath::Abs(Hundred - Whole) < 0.05f ? FString::Printf(TEXT("%d%%"), static_cast<int32>(Whole)) : FString::Printf(TEXT("%.1f%%"), Hundred);
	}

	FString Number(float Value)
	{
		const float Whole = FMath::RoundToFloat(Value);
		return FMath::Abs(Value - Whole) < 0.05f ? FString::FromInt(static_cast<int32>(Whole)) : FString::Printf(TEXT("%.1f"), Value);
	}

	FString Metres(float Cm) { return Number(Cm / 100.f); }

	const TCHAR* Of(EGloamElement Element)
	{
		switch (Element)
		{
		case EGloamElement::Ember: return TEXT(" fire");
		case EGloamElement::Brine: return TEXT(" water");
		case EGloamElement::Volt:  return TEXT(" lightning");
		default:                   return TEXT("");
		}
	}

	// "to foes beyond 7 metres", "while you stand still"
	FString If(const FGloamGearRule& Rule)
	{
		const float Ask = Rule.Ask;
		switch (Rule.If)
		{
		case EGloamIf::Far:         return FString::Printf(TEXT(" beyond %s meters"), *Metres(Ask));
		case EGloamIf::Near:        return FString::Printf(TEXT(" within %s meters"), *Metres(Ask));
		case EGloamIf::Fresh:       return FString::Printf(TEXT(" against foes above %s health"), *Percent(Ask));
		case EGloamIf::Failing:     return FString::Printf(TEXT(" against foes below %s health"), *Percent(Ask));
		case EGloamIf::Large:       return TEXT(" against elites and bosses");
		case EGloamIf::Small:       return TEXT(" against common foes");
		case EGloamIf::Ailing:      return TEXT(" against burning, chilled or jolted foes");
		case EGloamIf::Behind:      return TEXT(" from behind");
		case EGloamIf::Lone:        return TEXT(" with at most one foe near you");
		case EGloamIf::Crowded:     return FString::Printf(TEXT(" with %s foes near you"), *Number(Ask));
		case EGloamIf::Still:       return FString::Printf(TEXT(" after standing still for %s s"), *Number(Ask));
		case EGloamIf::Walking:     return FString::Printf(TEXT(" after walking for %s s"), *Number(Ask));
		case EGloamIf::Hale:        return FString::Printf(TEXT(" while above %s health"), *Percent(Ask));
		case EGloamIf::Hurting:     return FString::Printf(TEXT(" while below %s health"), *Percent(Ask));
		case EGloamIf::GaugeFull:   return FString::Printf(TEXT(" while your gauge is above %s"), *Percent(Ask));
		case EGloamIf::GaugeLow:    return FString::Printf(TEXT(" while your gauge is below %s"), *Percent(Ask));
		case EGloamIf::Dark:        return TEXT(" in the dark");
		case EGloamIf::Dodged:      return FString::Printf(TEXT(" within %s s of a dodge"), *Number(Ask));
		case EGloamIf::Skilled:     return FString::Printf(TEXT(" within %s s of a skill"), *Number(Ask));
		case EGloamIf::Dry:         return TEXT(" until you drink on this floor");
		case EGloamIf::FirstMinute: return FString::Printf(TEXT(" in the first %s s of a floor"), *Number(Ask));
		default:                    return FString();
		}
	}

	// "Every fifth skill" and so on; empty for what always holds.
	FString When(const FGloamGearRule& Rule)
	{
		const TCHAR* What = TEXT("");
		switch (Rule.When)
		{
		case EGloamWhen::Basic:       What = TEXT("basic hit"); break;
		case EGloamWhen::Skill:       What = TEXT("skill hit"); break;
		case EGloamWhen::Used:        What = TEXT("skill used"); break;
		case EGloamWhen::Crit:        What = TEXT("critical hit"); break;
		case EGloamWhen::Fall:        What = TEXT("foe felled"); break;
		case EGloamWhen::EliteFall:   What = TEXT("elite or boss felled"); break;
		case EGloamWhen::Dodge:       What = TEXT("dodge"); break;
		case EGloamWhen::LateDodge:   What = TEXT("dodge at the last moment"); break;
		case EGloamWhen::Hurt:        What = TEXT("blow you take"); break;
		case EGloamWhen::Tonic:       What = TEXT("tonic"); break;
		case EGloamWhen::Floor:       What = TEXT("new floor"); break;
		case EGloamWhen::FightBegins: What = TEXT("start of a fight"); break;
		case EGloamWhen::FightEnds:   What = TEXT("end of a fight"); break;
		case EGloamWhen::Beat:        return FString::Printf(TEXT("Every %s s of a fight%s: "), *Number(Rule.Rest), *If(Rule));
		default:                      return FString();
		}
		const FString Which = Rule.Nth > 1 ? FString::Printf(TEXT("Every %d%s "), Rule.Nth, Rule.Nth == 2 ? TEXT("nd") : Rule.Nth == 3 ? TEXT("rd") : TEXT("th")) : FString(TEXT("Each "));
		return Which + What + If(Rule) + TEXT(": ");
	}

	FString Upper(FString Text)
	{
		return Text.IsEmpty() ? Text : Text.Left(1).ToUpper() + Text.Mid(1);
	}

	FString Share(const FGloamGearRule& Rule, const TCHAR* More, const TCHAR* Less)
	{
		return Percent(Rule.A) + TEXT(" ") + (Rule.A >= 0.f ? More : Less);
	}

	FString Do(const FGloamGearRule& Rule)
	{
		const float A = Rule.A;
		switch (Rule.Do)
		{
		case EGloamDo::Harm:    return Share(Rule, TEXT("more damage"), TEXT("less damage"));
		case EGloamDo::Guard:   return Share(Rule, TEXT("less harm to you"), TEXT("more harm to you"));
		case EGloamDo::Pace:    return Share(Rule, TEXT("faster steps"), TEXT("slower steps"));
		case EGloamDo::Haste:   return Share(Rule, TEXT("faster basic attack"), TEXT("slower basic attack"));
		case EGloamDo::Size:    return Share(Rule, TEXT("larger skills"), TEXT("smaller skills"));
		case EGloamDo::Loud:    return Share(Rule, TEXT("louder: foes wake from farther away"), TEXT("quieter: foes notice you later"));
		case EGloamDo::Life:    return Share(Rule, TEXT("more health"), TEXT("less health"));
		case EGloamDo::Tonics:  return Share(Rule, TEXT("more from tonics"), TEXT("less from tonics"));
		case EGloamDo::Filings: return Share(Rule, TEXT("more filings"), TEXT("fewer filings"));
		case EGloamDo::Luck:    return Share(Rule, TEXT("more luck"), TEXT("less luck"));
		case EGloamDo::Round:   return FString::Printf(TEXT("a%s blast of %s meters round you, %s damage"), Of(Rule.Element), *Metres(Rule.Reach), *Percent(A));
		case EGloamDo::RoundAt: return FString::Printf(TEXT("a%s blast of %s meters round the foe, %s damage"), Of(Rule.Element), *Metres(Rule.Reach), *Percent(A));
		case EGloamDo::Bolt:    return FString::Printf(TEXT("a%s spark to the next foe, %s damage"), Of(Rule.Element), *Percent(A));
		case EGloamDo::Again:   return FString::Printf(TEXT("the foe is struck again for %s"), *Percent(A));
		case EGloamDo::Mend:    return FString::Printf(TEXT("mends %s health"), *Percent(A));
		case EGloamDo::Ward:    return FString::Printf(TEXT("a ward of %s health"), *Percent(A));
		case EGloamDo::Gauge:   return (A >= 0.f ? FString(TEXT("gives ")) : FString(TEXT("costs "))) + Percent(A) + TEXT(" of your gauge");
		case EGloamDo::Sooner:  return FString::Printf(TEXT("skills are ready %s s sooner"), *Number(A));
		case EGloamDo::Push:    return FString::Printf(TEXT("throws small foes back %s meters"), *Metres(A));
		case EGloamDo::Stagger: return TEXT("breaks off what the foe is doing");
		case EGloamDo::Hold:    return FString::Printf(TEXT("holds the foe for %s s"), *Number(A));
		case EGloamDo::Weaken:  return FString::Printf(TEXT("the foe does %s less harm"), *Percent(A));
		case EGloamDo::Tonic:   return A >= 0.f ? FString::Printf(TEXT("%s more tonic"), *Number(A)) : FString(TEXT("drinks one of your tonics"));
		case EGloamDo::Self:    return FString::Printf(TEXT("costs %s of your health"), *Percent(A));
		default:                return FString();
		}
	}
}

bool GloamGear::IsShare(EGloamDo What)
{
	switch (What)
	{
	case EGloamDo::Harm: case EGloamDo::Guard: case EGloamDo::Pace: case EGloamDo::Haste: case EGloamDo::Size:
	case EGloamDo::Tonics: case EGloamDo::Filings: case EGloamDo::Luck: case EGloamDo::Loud: case EGloamDo::Life:
		return true;
	default:
		return false;
	}
}

bool GloamGear::AsksFoe(EGloamIf What)
{
	switch (What)
	{
	case EGloamIf::Far: case EGloamIf::Near: case EGloamIf::Fresh: case EGloamIf::Failing: case EGloamIf::Large: case EGloamIf::Small:
	case EGloamIf::Ailing: case EGloamIf::Behind:
		return true;
	default:
		return false;
	}
}

bool GloamGear::Holds(const FGloamGearRule& Rule, const FGloamGearNow& Now, const FGloamGearFoe* Foe)
{
	if (AsksFoe(Rule.If) && !Foe)
	{
		return false;
	}
	switch (Rule.If)
	{
	case EGloamIf::Far:         return Foe->Gap > Rule.Ask;
	case EGloamIf::Near:        return Foe->Gap < Rule.Ask;
	case EGloamIf::Fresh:       return Foe->Health > Rule.Ask;
	case EGloamIf::Failing:     return Foe->Health < Rule.Ask;
	case EGloamIf::Large:       return Foe->bLarge;
	case EGloamIf::Small:       return !Foe->bLarge;
	case EGloamIf::Ailing:      return Foe->bAiling;
	case EGloamIf::Behind:      return Foe->bBehind;
	case EGloamIf::Lone:        return Now.Near <= 1;
	case EGloamIf::Crowded:     return Now.Near >= static_cast<int32>(Rule.Ask);
	case EGloamIf::Still:       return Now.StillFor >= Rule.Ask;
	case EGloamIf::Walking:     return Now.WalkFor >= Rule.Ask;
	case EGloamIf::Hale:        return Now.Health > Rule.Ask;
	case EGloamIf::Hurting:     return Now.Health < Rule.Ask;
	case EGloamIf::GaugeFull:   return Now.Gauge > Rule.Ask;
	case EGloamIf::GaugeLow:    return Now.Gauge < Rule.Ask;
	case EGloamIf::Dark:        return Now.bDark;
	case EGloamIf::Dodged:      return Now.SinceDodge < Rule.Ask;
	case EGloamIf::Skilled:     return Now.SinceSkill < Rule.Ask;
	case EGloamIf::Dry:         return Now.bDry;
	case EGloamIf::FirstMinute: return Now.OnFloor < Rule.Ask;
	default:                    return true;
	}
}

FText GloamGear::Words(const FGloamGearRule& Rule)
{
	using namespace GloamGearRulesLocal;
	FString Text = Do(Rule);
	if (Rule.When == EGloamWhen::Always)
	{
		Text = Upper(Text) + If(Rule);
	}
	else
	{
		// A share of basic hits or skills is no event: "Skills: 6% more damage against elites and bosses".
		if (IsShare(Rule.Do) && Rule.Seconds <= 0.f)
		{
			Text = (Rule.When == EGloamWhen::Basic ? FString(TEXT("Basic attack: ")) : FString(TEXT("Skills: "))) + Text + If(Rule);
		}
		else
		{
			Text = When(Rule) + Text;
		}
	}
	if (Rule.Seconds > 0.f) { Text += FString::Printf(TEXT(" for %s s"), *Number(Rule.Seconds)); }
	if (Rule.Rest > 0.f && Rule.When != EGloamWhen::Beat) { Text += FString::Printf(TEXT(", at most every %s s"), *Number(Rule.Rest)); }
	return FText::FromString(Text + TEXT("."));
}

FText GloamGear::Words(const TArray<FGloamGearRule>& Rules)
{
	FString All;
	for (const FGloamGearRule& Each : Rules)
	{
		All += (All.IsEmpty() ? FString() : FString(TEXT(" "))) + Words(Each).ToString();
	}
	return FText::FromString(All);
}

bool GloamGear::IsSound(const FGloamGearRule& Rule)
{
	const bool bShare = IsShare(Rule.Do);
	const bool bFoeThere = Rule.When == EGloamWhen::Basic || Rule.When == EGloamWhen::Skill || Rule.When == EGloamWhen::Crit
		|| Rule.When == EGloamWhen::Fall || Rule.When == EGloamWhen::EliteFall;
	const bool bAimed = Rule.Do == EGloamDo::RoundAt || Rule.Do == EGloamDo::Bolt || Rule.Do == EGloamDo::Again || Rule.Do == EGloamDo::Push
		|| Rule.Do == EGloamDo::Stagger || Rule.Do == EGloamDo::Hold || Rule.Do == EGloamDo::Weaken;
	if (Rule.Do != EGloamDo::Stagger && FMath::Abs(Rule.A) < 0.004f) { return false; }
	if (Rule.Nth < 1 || Rule.Rest < 0.f || Rule.Seconds < 0.f || Rule.When >= EGloamWhen::Count || Rule.Do >= EGloamDo::Count) { return false; }
	if (Rule.When == EGloamWhen::Always && !bShare) { return false; }                                        // an event needs a moment
	if (bShare && Rule.When != EGloamWhen::Always && Rule.Seconds <= 0.f && !(Rule.Do == EGloamDo::Harm && bFoeThere)) { return false; }
	if (Rule.Seconds > 0.f && (Rule.When == EGloamWhen::Always || (!bShare && Rule.Do != EGloamDo::Weaken))) { return false; }
	if (Rule.Do == EGloamDo::Weaken && Rule.Seconds <= 0.f) { return false; }
	if (bAimed && !bFoeThere) { return false; }                                                              // nobody there to do it to
	if (AsksFoe(Rule.If) && !bFoeThere && !(Rule.When == EGloamWhen::Always && Rule.Do == EGloamDo::Harm)) { return false; }
	if ((Rule.Do == EGloamDo::Round || Rule.Do == EGloamDo::RoundAt) && Rule.Reach < 100.f) { return false; }
	return Rule.When != EGloamWhen::Beat || Rule.Rest >= 1.f;
}

// ---------------------------------------------------------------- The hand

void FGloamGearHand::Clear()
{
	Before = Worn;
	Worn.Reset();
}

void FGloamGearHand::Add(FName Source, const TArray<FGloamGearRule>& Rules)
{
	for (const FGloamGearRule& Each : Rules)
	{
		FOne& One = Worn.AddDefaulted_GetRef();
		One.Rule = &Each;
		One.Source = Source;
		// Counts and rests go on, so taking a thing off and on again wins nothing. Two pieces with the same row keep one each.
		const int32 Old = Before.IndexOfByPredicate([&One](const FOne& Other) { return Other.Rule == One.Rule && Other.Source == One.Source; });
		if (Old != INDEX_NONE)
		{
			One = Before[Old];
			Before.RemoveAt(Old);
		}
	}
}

void FGloamGearHand::Settle()
{
	Before.Reset();
}

void FGloamGearHand::Reset()
{
	for (FOne& Each : Worn)
	{
		Each.Times = 0;
		Each.ReadyAt = Each.Until = -100.f;
	}
}

float FGloamGearHand::Shares(EGloamDo What, const FGloamGearNow& Now, const FGloamGearFoe* Foe, EGloamWhen Which) const
{
	float Sum = 0.f;
	for (const FOne& Each : Worn)
	{
		const FGloamGearRule& Rule = *Each.Rule;
		if (Rule.Do != What)
		{
			continue;
		}
		if (Rule.Seconds > 0.f)
		{
			Sum += Each.Until > Now.Clock ? Rule.A : 0.f;       // it was so when it began; it need not be so any more
		}
		else if ((Rule.When == EGloamWhen::Always || Rule.When == Which) && GloamGear::Holds(Rule, Now, Foe))
		{
			Sum += Rule.A;
		}
	}
	return Sum;
}

float FGloamGearHand::Harm(const FGloamGearNow& Now, const FGloamGearFoe& Foe, EGloamWhen Which) const
{
	return 1.f + FMath::Clamp(Shares(EGloamDo::Harm, Now, &Foe, Which), -GloamGear::PriceMost, GloamGear::HarmMost);
}

float FGloamGearHand::Taken(const FGloamGearNow& Now) const
{
	return 1.f - FMath::Clamp(Shares(EGloamDo::Guard, Now, nullptr, EGloamWhen::Always), -GloamGear::PriceMost, GloamGear::GuardMost);
}

float FGloamGearHand::Pace(const FGloamGearNow& Now) const
{
	return 1.f + FMath::Clamp(Shares(EGloamDo::Pace, Now, nullptr, EGloamWhen::Always), -GloamGear::PriceMost, GloamGear::PaceMost);
}

float FGloamGearHand::Haste(const FGloamGearNow& Now) const
{
	return 1.f + FMath::Clamp(Shares(EGloamDo::Haste, Now, nullptr, EGloamWhen::Always), -GloamGear::PriceMost, GloamGear::HasteMost);
}

float FGloamGearHand::Size(const FGloamGearNow& Now) const
{
	return 1.f + FMath::Clamp(Shares(EGloamDo::Size, Now, nullptr, EGloamWhen::Always), -0.25f, 0.25f);
}

float FGloamGearHand::Heard(const FGloamGearNow& Now) const
{
	return 1.f + FMath::Clamp(Shares(EGloamDo::Loud, Now, nullptr, EGloamWhen::Always), -0.5f, 1.f);
}

float FGloamGearHand::Sum(EGloamDo What, const FGloamGearNow& Now) const
{
	return Shares(What, Now, nullptr, EGloamWhen::Always);
}

void FGloamGearHand::Tell(EGloamWhen What, const FGloamGearNow& Now, const FGloamGearFoe* Foe, TArray<FGloamGearDeed>& Out)
{
	for (FOne& Each : Worn)
	{
		const FGloamGearRule& Rule = *Each.Rule;
		const bool bEvent = Rule.Seconds > 0.f || !GloamGear::IsShare(Rule.Do);
		if (Rule.When != What || !bEvent || !GloamGear::Holds(Rule, Now, Foe) || Each.ReadyAt > Now.Clock)
		{
			continue;
		}
		if (++Each.Times < Rule.Nth)
		{
			continue;
		}
		Each.Times = 0;
		Each.ReadyAt = Now.Clock + Rule.Rest;
		if (GloamGear::IsShare(Rule.Do))
		{
			Each.Until = Now.Clock + Rule.Seconds;
			continue;
		}
		FGloamGearDeed& Deed = Out.AddDefaulted_GetRef();
		Deed.Rule = &Rule;
		Deed.Source = Each.Source;
	}
}

void FGloamGearHand::Step(const FGloamGearNow& Now, TArray<FGloamGearDeed>& Out)
{
	for (FOne& Each : Worn)
	{
		const FGloamGearRule& Rule = *Each.Rule;
		if (Rule.When != EGloamWhen::Beat)
		{
			continue;
		}
		if (!Now.bFight)
		{
			Each.ReadyAt = Now.Clock + Rule.Rest;               // the first one comes a full beat after a fight began
			continue;
		}
		if (Each.ReadyAt > Now.Clock || !GloamGear::Holds(Rule, Now, nullptr))
		{
			continue;
		}
		Each.ReadyAt = Now.Clock + Rule.Rest;
		if (GloamGear::IsShare(Rule.Do))
		{
			Each.Until = Now.Clock + Rule.Seconds;
			continue;
		}
		FGloamGearDeed& Deed = Out.AddDefaulted_GetRef();
		Deed.Rule = &Rule;
		Deed.Source = Each.Source;
	}
}

#undef LOCTEXT_NAMESPACE
