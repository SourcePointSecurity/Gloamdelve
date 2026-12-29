// Shared targeting, projectiles and persistent ground effects of the Vigil.
#include "Rules/GloamReach.h"
#include "Hero/GloamVigilKit.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSpellCaster.h"

UGloamVigilKit::FTargets UGloamVigilKit::Nearby(const FVector& At, float Radius) const
{
	FTargets Targets;
	if (Active())
	{
		Caster->Gather(At, Radius, Targets);
		Targets.RemoveAll([this, &At](const AGloamCreature* Foe) { return !Caster->CanSee(At, Foe); });
		Targets.Sort([&At](const AGloamCreature& Left, const AGloamCreature& Right)
		{
			return FVector::DistSquared2D(At, Left.GetActorLocation()) < FVector::DistSquared2D(At, Right.GetActorLocation());
		});
	}
	return Targets;
}

void UGloamVigilKit::DrawIn(const FVector& At, float Radius, float Speed) const
{
	FGloamHit Pull;
	Pull.bStatus = false;
	Pull.Origin = At;
	Pull.PushSpeed = -Speed;
	for (AGloamCreature* Foe : Nearby(At, Radius))
	{
		if (GloamKitLib::CanBeMoved(Foe)) { Foe->TakeHit(Pull, Hero()); }
	}
}

void UGloamVigilKit::Pulse(const FVector& At, float Radius, const FGloamHit& Hit, bool bHeavy) const
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(At, Radius, bHeavy ? 0.33f : 0.21f, Hit.Element);
		if (bHeavy) { Fx->Burst(At, Radius * 0.64f, Hit.Element, 1.15f); }
	}
	if (bHeavy) { GloamKitLib::Buzz(this, 0.4f, 0.12f); }
}

void UGloamVigilKit::Ray(const FVector& From, const FVector& To, const FGloamHit& Hit, float Width) const
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Beam(UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(To), Width, 0.19f, Hit.Element);
	}
}

UGloamVigilKit::FTargets UGloamVigilKit::Across(const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit) const
{
	Ray(From, To, Hit, FMath::Clamp(HalfWidth * 0.32f, 6.f, 40.f));
	GloamKitLib::SmashAlong(Caster, From, To, HalfWidth);
	FTargets Targets = GloamKitLib::FoesOnLine(Caster, From, To, HalfWidth);
	for (AGloamCreature* Foe : Targets) { GloamKitLib::Strike(Caster, Foe, Hit); }
	return Targets;
}

void UGloamVigilKit::Bolts(const FSkill& Skill, int32 Count, float Spread, float Speed, int32 Pierce, bool bReturns, int32 SideArrows)
{
	using S = EGloamSpell;
	const bool bReach = GloamReach::Is(Skill.Spell);
	const bool bBasic = Skill.Spell == S::SaltNeedle || Skill.Spell == S::BriarArrow || (bReach && GloamReach::Seat(Skill.Spell)==0);
	FGloamBarbPlan Plan;
	Plan.Speed = Speed;
	Plan.Range = Skill.N.Range;
	Plan.Width = 22.f;
	Plan.Pierce = Pierce;
	Plan.FocusPerHit = FMath::Max(0.f, -Skill.N.Mana);
	Plan.bReturns = bReturns;
	Plan.Colour = GloamRules::Class(Calling).GaugeColour;
	Plan.Glow = 3.f;
	Plan.bTrail = true;
	Plan.Hit = Skill.Hit;
	Plan.Hit.PushSpeed = bBasic ? 35.f : 90.f;
	if (bReach)
	{
		using F=GloamReach::EForm;
		const F Form=GloamReach::Technique(Skill.Spell).Form;
		if (Form==F::Arrow && Skill.First())
		{
			Plan.OnHit=[](AGloamCreature* Foe,const FVector&)
			{
				if (IsValid(Foe)&&Foe->IsUp()) { Foe->ChillFor(1.7f); }
			};
		}
		if (Form==F::Spark)
		{
			Plan.MeshScale=FVector(1.34,1.48,1.48);
			Plan.Roll=585.f;
			Plan.Hit.bStagger=Skill.Second();
			if (Skill.First())
			{
				const TWeakObjectPtr<UGloamVigilKit> Hand(this);
				const uint32 Started=Generation;
				Plan.OnHit=[Hand,Started,Skill](AGloamCreature* Foe,const FVector& At)
				{
					UGloamVigilKit* Owner=Hand.Get();
					if (!Owner || !Owner->Active() || Owner->Generation!=Started) { return; }
					for (auto* Other:Owner->Nearby(At,420.f))
					{
						if (Other==Foe) { continue; }
						Owner->Ray(At,GloamKitLib::FeetOf(Other),Skill.Hit,11.f);
						GloamKitLib::Strike(Owner->Caster,Other,Skill.Blow(.45f));
						break;
					}
				};
			}
		}
		if (Form==F::Fan) { Plan.Roll=660.f; Plan.MeshScale=FVector(2.15,1.15,.63); }
	}
	if (Skill.Spell == S::SaltNeedle && Skill.Rank >= 10)
	{
		Plan.OnHit = [](AGloamCreature* Foe, const FVector&)
		{
			if (IsValid(Foe) && Foe->IsUp() && Foe->IsChilled()) { Foe->Root(1.f); }
		};
	}
	if (Skill.Spell == S::CinderFan)
	{
		Plan.MeshScale = FVector(1.7, 1.3, 1.3);
		Plan.Roll = 520.f;
	}
	if (Skill.Spell == S::PaleRiders)
	{
		Plan.Width = 47.f;
		Plan.MeshScale = FVector(4.6, 2.5, 2.9);
		Plan.Colour = FLinearColor(0.61f, 0.78f, 1.f);
		if (Skill.Rank >= 10 && !Skill.bElementLens)
		{
			Plan.Hit.Element = EGloamElement::Brine;
		}
	}
	if (bBasic)
	{
		UGloamPowers4::DressBolt(Caster, Plan);
		Spread = UGloamPowers4::Spread(Caster, Spread);
	}
	const FVector Aim = bReach && !bBasic ? Skill.Way.GetSafeNormal2D(UE_SMALL_NUMBER,FVector::ForwardVector)
		: GloamKitLib::ShotAim(Caster, Plan.Speed);
	const int32 Total = FMath::Clamp(Count + SideArrows, 1, 18);
	const float Base = Plan.Hit.Amount;
	for (int32 i = 0; i < Total; ++i)
	{
		const float Angle = (i - 0.5f * (Total - 1)) * Spread;
		Plan.Direction = Aim.RotateAngleAxis(Angle, FVector::UpVector);
		Plan.From = GloamKitLib::Muzzle(Caster, Plan.Direction);
		Plan.Hit.Amount = Base * (i < SideArrows / 2 || i >= Total - SideArrows / 2 ? (bReach?.45f:.65f) : 1.f);
		AGloamBarb::Shoot(Caster, Plan);
	}
}

// Schedule against the original cast time. A slow frame must not stretch the pool's lifetime.
// Store actor references weakly, and only when tracking entry to one particular bed of thorns.
void UGloamVigilKit::Field(const FSkill& Skill, const FVector& At, float Interval, bool bFollows)
{
	using S = EGloamSpell;
	const bool bVortex = Skill.Spell == S::Undertow;
	const int32 Beats = bVortex ? (Skill.Second() ? 5 : 3) :
		FMath::Clamp(FMath::RoundToInt(Skill.N.Seconds / FMath::Max(Interval, 0.1f)), 1, 48);
	const float Step = Skill.N.Seconds / (Beats - (bVortex ? 1 : 0));
	const FVector Centre = bFollows ? Feet() : At;
	UGloamFx* Fx = UGloamFx::Get(this);
	const int32 Pool = Fx ? Fx->Pool(Centre, Skill.N.Radius, Skill.N.Seconds, Skill.Hit.Element) : 0;
	if (Pool)
	{
		Pools.Add(Pool);
		Soon(Skill.N.Seconds, [this, Pool]() { Pools.Remove(Pool); });
	}
	TSharedPtr<FRoots> Inside;
	if (Skill.Spell == S::BramblePatch) { Inside = MakeShared<FRoots>(); }
	for (int32 Beat = 0; Beat < Beats; ++Beat)
	{
		auto Tick = [this, Skill, At, bFollows, Pool, Beat, Beats, Inside]()
		{
			const float T = static_cast<float>(Beat) / FMath::Max(1, Beats - 1);
			FVector Here = bFollows ? Feet() : At;
			if (Skill.Spell == S::Undertow && Skill.First())
			{
				Here = GloamKitLib::StopAtWall(Caster, At, FMath::Lerp(At, Feet(), T));
			}
			if (Skill.Spell == S::BallLightning)
			{
				const FVector Offset = Skill.First()
					? Skill.Way.RotateAngleAxis(540.f * T, FVector::UpVector) * (0.36f * Skill.N.Range)
					: Skill.Way * (Skill.N.Range * T);
				Here = GloamKitLib::StopAtWall(Caster, At, At + Offset);
			}
			if (Pool)
			{
				if (UGloamFx* Effects = UGloamFx::Get(this)) { Effects->MovePool(Pool, Here); }
			}
			FieldBeat(Skill, Here, Beat, Beats, Inside.Get());
		};
		if (Beat == 0) { Tick(); }
		else { Soon(Beat * Step, MoveTemp(Tick)); }
	}
}

void UGloamVigilKit::FieldBeat(const FSkill& Skill, const FVector& At, int32 Beat, int32 Beats, FRoots* Inside)
{
	using S = EGloamSpell;
	const S Spell = Skill.Spell;
	const float Radius = Skill.N.Radius;
	const bool bLast = Beat + 1 == Beats;
	const bool bFirst = Beat == 0;
	FGloamHit Hit = Skill.Hit;
	Hit.Origin = At;
	if (Spell == S::WildOrchard)
	{
		const FTargets Found = Nearby(At, Radius);
		for (int32 i = 0; i < FMath::Min(Skill.Second() ? 2 : 1, Found.Num()); ++i)
		{
			AGloamCreature* Foe = Found[i];
			if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
			Ray(At, Foe->GetActorLocation(), Hit, 6.f);
			GloamKitLib::Strike(Caster, Foe, Hit);
			Seed(Foe);
			if (Skill.Rank >= 10 && Active()) { Hero()->Heal(Hero()->GetMaxHealth() * 0.01f * Skill.Gift); }
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Leaf, At, FVector::UpVector, 6, 170.f, 0.7f, 1.f, GloamRules::Class(Calling).GaugeColour);
		}
		return;
	}

	if (Spell == S::Undertow) { Hit.PushSpeed = -760.f; }
	if (Spell == S::BramblePatch && Skill.Second()) { Hit.PushSpeed = -370.f; }
	if (Spell == S::MourningPool && Skill.First()) { Hit.PushSpeed = -410.f; }
	if (Spell == S::FurnaceMarch && Skill.Rank >= 10 && (Beat + 1) % 3 == 0) { Hit.bStagger = true; }
	if (Spell == S::BallLightning)
	{
		if (Skill.Rank >= 5) { Hit.PushSpeed = -430.f; }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Burst(UGloamSpellCaster::Raised(At), 85.f, Hit.Element, 0.8f); }
	}

	Pulse(At, Radius, Hit, bLast && Spell == S::Undertow);
	const FTargets Found = GloamKitLib::StrikeRound(Caster, At, Radius, Hit);
	FRoots Next;
	for (AGloamCreature* Foe : Found)
	{
		if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
		switch (Spell)
		{
		case S::Undertow:
			if (bFirst && Skill.Rank >= 5) { Foe->Weaken(0.25f, 4.f); }
			if (bLast && Skill.Rank >= 10) { Foe->Root(2.f); }
			break;
		case S::Crucible:
			if (bFirst && Skill.Rank >= 10) { Foe->Root(1.5f); }
			break;
		case S::BramblePatch:
			if (Inside && !Inside->Contains(Foe)) { Foe->Root(1.7f); }
			Next.Add(Foe);
			if (Skill.Rank >= 10) { Seed(Foe); }
			break;
		case S::MourningPool:
			if (bFirst && Skill.Rank >= 10) { Foe->Root(2.f); }
			break;
		default: break;
		}
	}
	if (!Active()) { return; }
	if (Inside) { *Inside = MoveTemp(Next); }
	if (Spell == S::Moonwell && !Skill.Second() && FVector::Dist2D(Feet(), At) <= Radius && GloamKitLib::OpenBetween(this, Feet(), At))
	{
		Hero()->Heal(Hero()->GetMaxHealth() * 0.02f * Skill.Gift);
		if (Skill.Rank >= 10) { Caster->GainMana(3.f * Skill.Gift); }
	}
	if (Spell == S::MourningPool && Found.Num()) { Hero()->Heal(Hero()->GetMaxHealth() * 0.01f * Skill.Gift); }
	const bool bBlast = bLast && ((Spell == S::Crucible && Skill.Second()) || (Spell == S::BallLightning && Skill.Rank >= 10));
	const bool bTrail = Spell == S::FurnaceMarch && Skill.First() && (Beat + 1) % 2 == 0;
	if (bBlast || bTrail || (Spell == S::MourningPool && Skill.Second()))
	{
		Soon(bBlast ? 0.32f : 0.23f, [this, Skill, At, bBlast, Radius]()
		{
			const FGloamHit Extra = Skill.Blow(bBlast ? 3.f : 1.f, bBlast ? 240.f : 0.f);
			Pulse(At, Radius, Extra, bBlast);
			GloamKitLib::StrikeRound(Caster, At, Radius, Extra);
		});
	}
}
