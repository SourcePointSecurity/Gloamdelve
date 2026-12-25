#include "Hero/GloamLockOn.h"

#include "Hero/GloamFlow4.h"
#include "Hero/GloamSpellCaster.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamWizard.h"
#include "World/GloamSky.h"

#include "Components/CapsuleComponent.h"

namespace GloamLockOnLocal
{
	constexpr float TakeReach = 1400.f;       // cm; about the edge of the screen
	constexpr float KeepReach = 2100.f;       // let go beyond this
	constexpr float NextReach = 700.f;        // from a fallen one to the next
	constexpr float NearReach = 900.f;        // around the hero, when nobody stood by the fallen one
	constexpr float FlickReach = 1300.f;
	constexpr float HiddenMost = 1.5f;        // seconds out of sight before it is given up
	constexpr float FlickOut = 0.6f;          // tilt of the stick, 0..1
	constexpr float FlickHome = 0.3f;
	constexpr float FlickNarrow = 0.35f;      // cosine: a foe further off the flick than this is not meant

	FVector Flat(const FVector& At)
	{
		return FVector(At.X, At.Y, 0.0);
	}
}

// ---------------------------------------------------------------- Choices

int32 GloamLock::First(TConstArrayView<FGloamLockChoice> Choices, const FVector& From, const FVector& Aim)
{
	int32 Best = INDEX_NONE;
	float BestScore = TNumericLimits<float>::Max();
	const FVector Way = Aim.GetSafeNormal2D();
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		const FGloamLockChoice& Each = Choices[Index];
		const FVector Gap = GloamLockOnLocal::Flat(Each.At - From);
		const float Distance = static_cast<float>(Gap.Size());
		float Off = 0.f;
		if (Distance > 5.f && !Way.IsNearlyZero())
		{
			// To the edge of the body, so that a big or a near one is easy to mean.
			Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>((Gap / Distance) | Way), -1.f, 1.f)))
				- FMath::RadiansToDegrees(FMath::Atan2(Each.Radius, Distance));
		}
		// At most 9 with the sleep, so that a rank always counts for more than the place.
		const float Score = FMath::Max(Off, 0.f) / 45.f + FMath::Min(Distance / 700.f, 3.f) - 10.f * Each.Rank + (Each.bAwake ? 0.f : 2.f);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Index;
		}
	}
	return Best;
}

int32 GloamLock::Beside(TConstArrayView<FGloamLockChoice> Choices, const FVector& Held, const FVector& Way)
{
	int32 Best = INDEX_NONE;
	float BestScore = TNumericLimits<float>::Max();
	const FVector Side = Way.GetSafeNormal2D();
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		const FVector Gap = GloamLockOnLocal::Flat(Choices[Index].At - Held);
		const float Distance = static_cast<float>(Gap.Size());
		if (Distance < 1.f)
		{
			continue;
		}
		const float Facing = static_cast<float>((Gap / Distance) | Side);
		if (Facing < GloamLockOnLocal::FlickNarrow)
		{
			continue;
		}
		const float Score = Distance * (1.f + (1.f - Facing) * 1.5f);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Index;
		}
	}
	return Best;
}

int32 GloamLock::Next(TConstArrayView<FGloamLockChoice> Choices, const FVector& Fell, float Reach, const FVector& Hero, const FVector& Aim)
{
	int32 Best = INDEX_NONE;
	float BestScore = TNumericLimits<float>::Max();
	const FVector Way = Aim.GetSafeNormal2D();
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		const FGloamLockChoice& Each = Choices[Index];
		const float Distance = static_cast<float>(GloamLockOnLocal::Flat(Each.At - Fell).Size());
		if (Distance > (Each.bAwake ? Reach : Reach * 0.5f))
		{
			continue;
		}
		float Score = Distance + (Each.bAwake ? 0.f : Reach);
		if (!Way.IsNearlyZero())
		{
			const FVector Gap = GloamLockOnLocal::Flat(Each.At - Hero);
			const float Far = static_cast<float>(Gap.Size());
			const float Facing = Far > 1.f ? static_cast<float>((Gap / Far) | Way) : 1.f;
			Score += Far * 0.6f + (1.f - Facing) * 250.f;      // half a turn is worth 500 cm
		}
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Index;
		}
	}
	return Best;
}

bool FGloamFlick::Step(const FVector& Look)
{
	const double Tilt = Look.Size2D();
	if (bOut)
	{
		bOut = Tilt > GloamLockOnLocal::FlickHome;
		return false;
	}
	bOut = Tilt >= GloamLockOnLocal::FlickOut;
	return bOut;
}

void FGloamFlick::Rest(const FVector& Look)
{
	bOut = Look.Size2D() > GloamLockOnLocal::FlickHome;
}

// ---------------------------------------------------------------- The lock

AGloamCreature* FGloamLockOn::Get() const
{
	AGloamCreature* Whom = Held.Get();
	return Whom && Whom->IsUp() ? Whom : nullptr;
}

void FGloamLockOn::Collect(const AGloamWizard& Hero, const FVector& Around, float Reach, const AGloamCreature* Skip,
	TArray<AGloamCreature*>& OutFoes, TArray<FGloamLockChoice>& OutChoices)
{
	OutFoes.Reset();
	OutChoices.Reset();
	const UGloamSpellCaster* Caster = Hero.GetCaster();
	if (!Caster)
	{
		return;
	}
	Caster->Gather(Around, Reach, OutFoes);
	const FVector Eyes = GloamLockOnLocal::Flat(Hero.GetActorLocation());
	for (int32 Index = OutFoes.Num() - 1; Index >= 0; --Index)
	{
		const AGloamCreature* Each = OutFoes[Index];
		const AGloamFoe* Foe = Cast<AGloamFoe>(Each);
		if (Each == Skip || (Foe && !Foe->MayBeLocked()) || !Caster->CanSee(Eyes, Each)
			|| !GloamSky::InSight(Eyes, GloamLockOnLocal::Flat(Each->GetActorLocation()), Foe && Foe->IsBoss()))
		{
			OutFoes.RemoveAt(Index);
		}
	}
	for (const AGloamCreature* Each : OutFoes)
	{
		const AGloamFoe* Foe = Cast<AGloamFoe>(Each);
		FGloamLockChoice& Choice = OutChoices.AddDefaulted_GetRef();
		Choice.At = Each->GetActorLocation();
		Choice.Radius = Each->GetCapsuleComponent()->GetScaledCapsuleRadius();
		Choice.Rank = Foe && Foe->IsBoss() ? 2 : (Foe && Foe->IsElite() ? 1 : 0);
		Choice.bAwake = !Foe || Foe->IsAwake() || !GloamFlow4::IsOn();
	}
}

bool FGloamLockOn::TakeNear(AGloamWizard& Hero, const AGloamCreature* Skip)
{
	if (!GloamFlow4::IsOn())
	{
		return false;
	}
	TArray<AGloamCreature*> Foes;
	TArray<FGloamLockChoice> Choices;
	Collect(Hero, Hero.GetActorLocation(), GloamLockOnLocal::NearReach, Skip, Foes, Choices);
	for (int32 Index = Foes.Num() - 1; Index >= 0; --Index)
	{
		if (!Choices[Index].bAwake)
		{
			Foes.RemoveAt(Index);
			Choices.RemoveAt(Index);
		}
	}
	const int32 Best = GloamLock::First(Choices, Hero.GetActorLocation(), Hero.GetAim());
	if (!Foes.IsValidIndex(Best))
	{
		return false;
	}
	Take(Hero, Foes[Best], true);
	return true;
}

void FGloamLockOn::Press(AGloamWizard& Hero, const FVector& Look)
{
	if (Get())
	{
		Drop(&Hero, true);
		return;
	}
	const UGloamGameInstance* Game = UGloamGameInstance::Get(&Hero);
	if (Game && !Game->GetOptions().bLockOn)
	{
		return;
	}
	TArray<AGloamCreature*> Foes;
	TArray<FGloamLockChoice> Choices;
	Collect(Hero, Hero.GetActorLocation(), GloamLockOnLocal::TakeReach, nullptr, Foes, Choices);
	const int32 Best = GloamLock::First(Choices, Hero.GetActorLocation(), Look.IsNearlyZero(0.05) ? Hero.GetAim() : Look);
	if (Foes.IsValidIndex(Best))
	{
		Flick.Rest(Look);
		Take(Hero, Foes[Best], true);
	}
	else if (UGloamFx* Fx = UGloamFx::Get(&Hero))
	{
		Fx->CueUi(EGloamCue::Denied);
	}
}

void FGloamLockOn::Take(AGloamWizard& Hero, AGloamCreature* Whom, bool bSay)
{
	Unmark(&Hero);
	Held = Whom;
	bHolds = true;
	Hidden = 0.f;
	LastAt = Whom->GetActorLocation();
	if (UGloamFx* Fx = UGloamFx::Get(&Hero))
	{
		Mark = Fx->LockMark(Whom->GetCapsuleComponent(), Whom->GetCapsuleComponent()->GetScaledCapsuleRadius() * 1.35f + 22.f);
		if (bSay)
		{
			Fx->CueUi(EGloamCue::LockOn);
		}
	}
}

void FGloamLockOn::Unmark(const UObject* Context)
{
	if (Mark != 0)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Context))
		{
			Fx->EndPool(Mark);
		}
		Mark = 0;
	}
}

void FGloamLockOn::Drop(const UObject* Context, bool bSay)
{
	if (!bHolds)
	{
		return;
	}
	Unmark(Context);
	Held.Reset();
	bHolds = false;
	Hidden = 0.f;
	if (UGloamFx* Fx = bSay ? UGloamFx::Get(Context) : nullptr)
	{
		Fx->CueUi(EGloamCue::LockOff);
	}
}

void FGloamLockOn::Step(AGloamWizard& Hero, const FVector& Look, float DeltaTime)
{
	if (!bHolds)
	{
		return;
	}
	const UGloamGameInstance* Game = UGloamGameInstance::Get(&Hero);
	if (Game && !Game->GetOptions().bLockOn)
	{
		Drop(&Hero, false);
		return;
	}

	TArray<AGloamCreature*> Foes;
	TArray<FGloamLockChoice> Choices;
	AGloamCreature* Whom = Get();
	if (!Whom)
	{
		// It fell. One near it that the hero nearly faces is next, then anyone who comes at him, and without one the lock ends.
		Collect(Hero, LastAt, GloamLockOnLocal::NextReach, nullptr, Foes, Choices);
		const int32 Best = GloamLock::Next(Choices, LastAt, GloamLockOnLocal::NextReach, Hero.GetActorLocation(),
			GloamFlow4::IsOn() ? Hero.GetAim() : FVector::ZeroVector);
		if (Foes.IsValidIndex(Best))
		{
			Take(Hero, Foes[Best], true);
		}
		else if (!TakeNear(Hero, nullptr))
		{
			Drop(&Hero, true);
		}
		return;
	}
	LastAt = Whom->GetActorLocation();

	const AGloamFoe* Foe = Cast<AGloamFoe>(Whom);
	if (Foe && !Foe->MayBeLocked())
	{
		Drop(&Hero, true);                  // nothing reaches it under the floor, so the aim must not stay on it
		return;
	}
	const UGloamSpellCaster* Caster = Hero.GetCaster();
	const FVector Eyes = GloamLockOnLocal::Flat(Hero.GetActorLocation());
	const bool bSeen = Caster && Caster->CanSee(Eyes, Whom) && GloamSky::InSight(Eyes, GloamLockOnLocal::Flat(LastAt), Foe && Foe->IsBoss());
	Hidden = bSeen ? 0.f : Hidden + DeltaTime;
	if (Hidden > GloamLockOnLocal::HiddenMost || FVector::Dist2D(Eyes, LastAt) > GloamLockOnLocal::KeepReach)
	{
		if (!TakeNear(Hero, Whom)) { Drop(&Hero, true); }
		return;
	}

	if (Flick.Step(Look))
	{
		Collect(Hero, LastAt, GloamLockOnLocal::FlickReach, Whom, Foes, Choices);
		const int32 Best = GloamLock::Beside(Choices, LastAt, Look);
		if (Foes.IsValidIndex(Best))
		{
			Take(Hero, Foes[Best], true);
		}
	}
}
