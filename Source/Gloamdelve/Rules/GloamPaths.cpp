#include "Rules/GloamPaths.h"
#include "Rules/GloamReach.h"

#include "GloamRules.h"
#include "Rules/GloamPathsWick.h"
#include "Rules/GloamPathsWright.h"
#include "Rules/GloamPathRowsHarrier.h"
#include "Rules/GloamWardenPathRules.h"
#include "Rules/GloamPathRowsWizard.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamPaths"

namespace GloamPathsLocal
{
	TAutoConsoleVariable<bool> TrialSwitch(TEXT("Gloam.Trial.Paths"), true,
		TEXT("1: skills of rank 6 and more go the way chosen with Gloam.Trial.Path. 0: the old skills"));

	TArray<FGloamPathInfo> MakeRows()
	{
		TArray<FGloamPathInfo> Rows;
		const auto Put = [&Rows](EGloamSpell Spell, int32 Path, const TCHAR* Id, EGloamPathWay Way, const FText& Name, const FText& Blurb) -> FGloamPathNumbers&
		{
			FGloamPathInfo& Row = Rows.AddDefaulted_GetRef();
			Row.Spell = Spell;
			Row.Path = Path;
			Row.Id = FName(Id);
			Row.Name = Name;
			Row.Blurb = Blurb;
			Row.Way = Way;
			return Row.Numbers;
		};

		{
			FGloamPathNumbers& N = Put(EGloamSpell::GlassLance, 1, TEXT("HeldLight"), EGloamPathWay::Held,
				LOCTEXT("HeldLight", "Held Light"),
				LOCTEXT("HeldLightBlurb", "Hold the button: the lance stays in the air as a beam that bends slowly after your aim. It drinks mana for as long as it burns, and none comes back meanwhile. Lamp Dart goes on beside it."));
			N.Damage = 1.02f;
			N.Mana = 0.75f;         // the old lance regains mana between casts, this one does not
			N.Cooldown = 0.5f;
			N.Beats = 4;
			N.Walk = 0.65f;
			N.Near = 130.f;
			N.Far = 55.f;
		}
		{
			FGloamPathNumbers& N = Put(EGloamSpell::GlassLance, 2, TEXT("StandingGlass"), EGloamPathWay::Standing,
				LOCTEXT("StandingGlass", "Standing Glass"),
				LOCTEXT("StandingGlassBlurb", "The lance stays in the first foe or wall it meets. Press again and it bursts, harder the longer it stood, until it shines at its brightest."));
			N.Mana = 1.75f;         // about half as many are thrown
			N.Cooldown = 0.5f;
			N.First = 0.40f;
			N.Low = 0.10f;
			N.High = 1.45f;
			N.Full = 1.5f;
			N.Reach = 3.2f;
			N.Seconds = 5.f;
		}
		GloamHarrierWays::AddRows(Rows);
		GloamWickWays::AddRows(Rows);
		GloamWardenWays::AddRows(Rows);
		GloamWizardWays::AddRows(Rows);
		GloamPathsWright::AddRows(Rows);
#include "Rules/GloamVigilPaths.inl"
		for (const GloamReach::FTechnique& T : GloamReach::Techniques())
		{
			using Form = GloamReach::EForm;
			for (int32 I = 0; I < 2; ++I)
			{
				FGloamPathNumbers& N = Put(T.Spell, I + 1, T.Path[I], EGloamPathWay::Old,
					FText::FromString(T.Title[I]), FText::FromString(T.Details[I]));
				// Per-hit adjustments. Other route effects are applied in the kit, after this step.
				if (I == 0)
				{
					switch (T.Form)
					{
					case Form::Ray: case Form::Needle: case Form::Trap: N.Damage = .7f; break;
					case Form::Turret: N.Damage = .68f; break;
					case Form::Sweep: N.Damage = .85f; break;
					case Form::Twin: N.Range = 1.3f; break;
					case Form::Orbit: N.Radius = 1.18f; break;
					case Form::Chain: N.Radius = 1.3f; break;
					default: break;
					}
				}
				else
				{
					switch (T.Form)
					{
					case Form::Sweep: N.Damage = 1.45f; break;
					case Form::Needle: N.Damage = .65f; break;
					case Form::Bolts: N.Damage = .72f; break;
					case Form::Cross: case Form::Quake: N.Radius = 1.32f; break;
					default: break;
					}
				}
			}
		}
		return Rows;
	}
}

// ---------------------------------------------------------------- The choice

bool GloamPaths::IsThere(EGloamSpell Spell, int32 Path)
{
	return Path == 0 || (Path > 0 && Row(Spell, Path).Path == Path);
}

int32 GloamPaths::Chosen(const FGloamHeroSave& Hero, EGloamSpell Spell)
{
	const int32 Path = Hero.Paths.FindRef(Spell);
	return Path > 0 && IsThere(Spell, Path) ? Path : 0;
}

int32 GloamPaths::At(const FGloamHeroSave& Hero, EGloamSpell Spell)
{
	return Hero.SpellRanks.FindRef(Spell) >= FirstRank ? Chosen(Hero, Spell) : 0;
}

bool GloamPaths::IsOpen(const FGloamHeroSave& Hero, EGloamSpell Spell)
{
	return Hero.SpellRanks.FindRef(Spell) >= FirstRank && Skills().Contains(Spell);
}

bool GloamPaths::IsWaiting(const FGloamHeroSave& Hero, EGloamSpell Spell)
{
	return IsOpen(Hero, Spell) && Chosen(Hero, Spell) == 0;
}

FText GloamPaths::WhyNot(const FGloamHeroSave& Hero, EGloamSpell Spell, int32 Path, bool bAtMooring)
{
	if (!Skills().Contains(Spell) || !IsThere(Spell, Path))
	{
		return LOCTEXT("NoPath", "There is no such path.");
	}
	if (!IsOpen(Hero, Spell))
	{
		return FText::Format(LOCTEXT("TooLow", "A path opens at rank {0}. Ranks from gear do not count."), FirstRank);
	}
	const int32 Now = Chosen(Hero, Spell);
	if (Now == Path)
	{
		return Path > 0 ? LOCTEXT("SamePath", "This is the path you are on.") : LOCTEXT("NoneYet", "No path is taken yet.");
	}
	return Now > 0 && !bAtMooring ? LOCTEXT("OnlyHome", "A path can only be changed at the Mooring or at a bench. It costs nothing there.") : FText::GetEmpty();
}

bool GloamPaths::Choose(FGloamHeroSave& Hero, EGloamSpell Spell, int32 Path)
{
	if (Spell <= EGloamSpell::None || Spell >= EGloamSpell::Count || !IsThere(Spell, Path))
	{
		return false;
	}
	if (Path == 0)
	{
		Hero.Paths.Remove(Spell);
	}
	else
	{
		Hero.Paths.Add(Spell, Path);
	}
	return true;
}

void GloamPaths::Repair(FGloamHeroSave& Hero)
{
	for (auto It = Hero.Paths.CreateIterator(); It; ++It)
	{
		if (It->Key <= EGloamSpell::None || It->Key >= EGloamSpell::Count || It->Value <= 0 || !IsThere(It->Key, It->Value))
		{
			It.RemoveCurrent();
		}
	}
}

// ---------------------------------------------------------------- The table

bool GloamPaths::IsOn()
{
	return GloamPathsLocal::TrialSwitch.GetValueOnGameThread();
}

void GloamPaths::SwitchOn()
{
	GloamPathsLocal::TrialSwitch->Set(1, ECVF_SetByConsole);
}

const TArray<FGloamPathInfo>& GloamPaths::All()
{
	static const TArray<FGloamPathInfo> Rows = GloamPathsLocal::MakeRows();
	return Rows;
}

const TArray<EGloamSpell>& GloamPaths::Skills()
{
	static const TArray<EGloamSpell> Those = []()
	{
		TArray<EGloamSpell> Out;
		for (const FGloamPathInfo& Each : All())
		{
			Out.AddUnique(Each.Spell);
		}
		return Out;
	}();
	return Those;
}

const FGloamPathInfo& GloamPaths::Row(EGloamSpell Spell, int32 Path)
{
	static const FGloamPathInfo Old{};
	if (Path <= 0) { return Old; }
	const FGloamPathInfo* Found = All().FindByPredicate([Spell, Path](const FGloamPathInfo& Each) { return Each.Spell == Spell && Each.Path == Path; });
	return Found ? *Found : Old;
}

FGloamSpellNumbers GloamPaths::Shape(const FGloamPathInfo& Path, FGloamSpellNumbers Old)
{
	Old.Damage *= Path.Numbers.Damage;
	Old.Mana *= Old.Mana > 0.f ? Path.Numbers.Mana : 1.f;      // below zero it is given back
	Old.Cooldown *= Path.Numbers.Cooldown;
	Old.Range *= Path.Numbers.Range;
	Old.Radius *= Path.Numbers.Radius;
	return Old;
}

float GloamPaths::Turn(float OldCooldown, float Lead, float Rest)
{
	return FMath::Max(Lead + FMath::Max(OldCooldown, Rest), 0.1f);
}

float GloamPaths::BurstShare(const FGloamPathNumbers& Numbers, float Stood)
{
	return FMath::Lerp(Numbers.Low, Numbers.High, FMath::Clamp(Stood, 0.f, 1.f));
}

FGloamPathTally GloamPaths::Against(const FGloamSpellNumbers& Old, const FGloamPathInfo& Path, float Seconds, const FGloamPathPace& Pace)
{
	const FGloamPathNumbers& N = Path.Numbers;
	const FGloamSpellNumbers Own = Shape(Path, Old);
	const double Rate = FMath::Max(Pace.CastRate, 0.1f);
	const double Lead = Pace.Lead / Rate;
	const double Rest = Pace.Rest / Rate;
	const double Cooldown = static_cast<double>(Old.Cooldown) * Pace.CooldownScale;
	const double OneTurn = Turn(static_cast<float>(Cooldown), static_cast<float>(Lead), static_cast<float>(Rest));
	const double End = Seconds + 1.e-4;

	double Damage = 0.0;
	double Mana = 0.0;
	int32 Blows = 0;
	switch (Path.Way)
	{
	case EGloamPathWay::Held:
	{
		const int32 Beats = FMath::Max(N.Beats, 1);
		while (Lead + Blows * OneTurn / Beats <= End)
		{
			Damage += Own.Damage / Beats;
			++Blows;
		}
		// The first beat is paid for at once, or short taps would be nearly free.
		Mana = Blows > 0 ? Own.Mana * ((Seconds - Lead) / OneTurn + 1.0 / Beats) : 0.0;
		break;
	}
	case EGloamPathWay::Standing:
		for (double At = Lead; At <= End;)
		{
			Damage += Own.Damage * N.First;
			Mana += Own.Mana;
			++Blows;
			At += N.Full * Cooldown;
			if (At <= End)
			{
				Damage += Own.Damage * BurstShare(N, 1.f);
				++Blows;
			}
			At += FMath::Max(N.Cooldown * Cooldown, 0.0) + FMath::Max(Lead, 0.01);
		}
		break;
	default:
		for (double At = Lead; At <= End; At += OneTurn)
		{
			Damage += Own.Damage;
			Mana += Own.Mana;
			++Blows;
		}
		break;
	}

	FGloamPathTally Out;
	Out.Damage = static_cast<float>(Damage);
	Out.Mana = static_cast<float>(Mana);
	Out.Blows = Blows;
	return Out;
}

FString GloamPaths::Sums(EGloamSpell Spell, int32 Rank)
{
	const FGloamSpellNumbers Old = GloamRules::SpellNumbers(Spell, Rank);
	const FGloamPathTally Before = Against(Old, Row(Spell, 0), 10.f);
	FString Out = FString::Printf(TEXT("%s at rank %d, ten seconds, one foe: old %.1f x weapon damage in %d blows for %.0f mana"),
		*GloamRules::Spell(Spell).Name.ToString(), Rank, Before.Damage, Before.Blows, Before.Mana);
	for (const FGloamPathInfo& Each : All())
	{
		if (Each.Spell == Spell)
		{
			const FGloamPathTally Now = Against(Old, Each, 10.f);
			Out += FString::Printf(TEXT("; %d %s %.1f in %d for %.0f mana (%+.0f%% damage)"), Each.Path, *Each.Name.ToString(), Now.Damage, Now.Blows, Now.Mana,
				(Now.Damage / FMath::Max(Before.Damage, 0.01f) - 1.f) * 100.f);
		}
	}
	return Out;
}

#undef LOCTEXT_NAMESPACE
