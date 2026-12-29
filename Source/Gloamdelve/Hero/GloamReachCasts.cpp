#include "Hero/GloamVigilKit.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamReach.h"
#include "World/GloamBookWatch.h"

// A delayed strike retains the skill, damage and route of the original cast.
// Generation checks prevent a lingering field from following a hero into a new floor.
void UGloamVigilKit::ReachDelay(float After, TFunction<void()> Do)
{
	if (After > UE_SMALL_NUMBER) { Soon(After,MoveTemp(Do)); }
	else if (Active()) { Do(); }
}

void UGloamVigilKit::ReachTicks(float Seconds, int32 Times, TFunction<void(int32,int32)> Tick)
{
	const int32 Limit = FMath::Clamp(Times,1,64);
	for (int32 I=0; I<Limit; ++I)
	{
		ReachDelay(Seconds * I / FMath::Max(1,Limit-1),[Tick,I,Limit]() { Tick(I,Limit); });
	}
}

UGloamVigilKit::FTargets UGloamVigilKit::ReachRing(const FVector& Centre, float Radius, FGloamHit Hit, bool Heavy)
{
	Hit.Origin = Centre;
	Pulse(Centre,Radius,Hit,Heavy);
	return GloamKitLib::StrikeRound(Caster,Centre,Radius,Hit);
}

UGloamVigilKit::FTargets UGloamVigilKit::ReachSweep(const FSkill& Skill, float Degrees, float Reach, const FGloamHit& Hit)
{
	float Arc=GloamKitLib::ArcOf(Caster,Skill.Spell,Degrees);
	if (GloamReach::Seat(Skill.Spell)==0) { Arc=UGloamPowers4::Arc(Caster,Arc); }
	const FVector Face = GloamKitLib::MeleeAim(Caster,Reach);
	if (UGloamFx* Fx=UGloamFx::Get(this)) { Fx->Arc(Skill.From,Face,Reach,Arc,.23f,Hit.Element); }
	return GloamKitLib::StrikeArc(Caster,Skill.From,Face,Reach,Arc,Hit);
}

FVector UGloamVigilKit::ReachFocus(const FVector& Centre, float Radius, FVector Fallback) const
{
	const FTargets Found=Nearby(Centre,Radius);
	return Found.IsEmpty()?Fallback:GloamKitLib::FeetOf(Found[0]);
}

void UGloamVigilKit::ReachSpark(const FSkill& Skill, const FVector& At, float Radius, float Share)
{
	if (UGloamFx* Fx=UGloamFx::Get(this))
	{
		Fx->Beam(At+FVector(0,0,460),At+FVector(0,0,15),20.f,.18f,Skill.Hit.Element);
		Fx->Burst(At,Radius*.48f,Skill.Hit.Element,.9f);
	}
	ReachRing(At,Radius,Skill.Blow(Share,75.f));
}

bool UGloamVigilKit::ReachCast(FSkill Skill)
{
	using F=GloamReach::EForm;
	const F Form=GloamReach::Technique(Skill.Spell).Form;
	const int32 Seat=GloamReach::Seat(Skill.Spell);
	if (HiddenEdge>0.f && Seat!=4 && !Skill.bEcho)
	{
		Skill.Hit.Amount*=1.5f;
		HiddenEdge=0.f;
	}
	if (!Seat && !Skill.bEcho)
	{
		Combo=(Combo+1)%3;
		ComboLeft=2.15f;
		if (Combo==0)
		{
			Skill.Hit.Amount*=(Skill.Rank>=10?1.4f:1.f)*UGloamPowers4::LastBlow(Caster);
			Skill.Hit.StaggerExtra+=8.f;
		}
	}
	switch (Form)
	{
	case F::Mantle: case F::Shell: case F::Parry: case F::Veil:
		ReachGuard(Skill);
		break;
	case F::Dash: case F::Lunge: case F::Blink: case F::Retreat: case F::Jump:
		if (!ReachManeuver(Skill)) { return false; }
		break;
	case F::Field: case F::Vortex: case F::Cyclone: case F::Turret: case F::Orbit:
	case F::Trap: case F::Snare: case F::Maelstrom:
		ReachZone(Skill);
		break;
	case F::Star: case F::Wake: case F::Volley: case F::Hunt: case F::Bolts:
	case F::Quake: case F::Rain: case F::SweepRay:
		ReachSeries(Skill);
		break;
	default:
		if (Form >= F::Avalanche)
		{
			if (!AuroraAttack(Skill)) { return false; }
		}
		else if (!ReachStrike(Skill)) { return false; }
		break;
	}
	if (Skill.bEcho || !Active()) { return true; }
	if (Skill.Rank>=10)
	{
		if (Seat==3) { Haste(.3f,3.f); }
		if (Seat==4) { Hero()->Heal(Hero()->GetMaxHealth()*.07f*Skill.Gift); }
		if (Seat>=6) { Caster->TimedWard(.18f*Skill.Gift,5.f); }
	}
	if (IsSecond()) { return true; }
	const int32 I=GloamReach::Index(Calling);
	if (Seat==4 && Has(GloamReach::KeyFor(Calling,1)))
	{
		switch (I%5)
		{
		case 0: Caster->TimedWard(.13f,4.f); break;
		case 1: Soon(.04f,[this](){ Caster->GainMana(16.f); }); break;
		case 2: for (auto* Foe:Nearby(Feet(),400.f)) { Foe->Root(1.6f); } break;
		case 3: for (auto* Foe:Nearby(Feet(),500.f)) { Foe->Weaken(.24f,4.f); } break;
		default: Hero()->Heal(.08f*Hero()->GetMaxHealth()); break;
		}
	}
	if (Seat>=6 && Has(GloamReach::KeyFor(Calling,2)))
	{
		const int32 Gift=(I+I/5+1)%5;
		if (Gift<=1)
		{
			const FGloamCredit Credit(Caster,EGloamSpell::None);
			FGloamHit Hit;
			Hit.Element=GloamReach::Crew(Calling).Secondary;
			Hit.Amount=Caster->PowerDamage(2.5f,Hit.Element);
			Hit.PushSpeed=Gift==0?220.f:-900.f;
			ReachRing(Feet(),520.f,Hit,true);
		}
		if (Gift==2) { Soon(.04f,[this](){ Caster->GainMana(22.f); }); }
		if (Gift==3) { Haste(.4f,5.f); }
		if (Gift==4) { Hero()->Heal(.1f*Hero()->GetMaxHealth()); }
	}
	if (++Waves>=4)
	{
		Waves=0;
		ReachSpecial(Skill);
		if (Caster->HasSet(GloamReach::Oath(Calling)))
		{
			Caster->TimedWard(.12f,4.f);
			Soon(.05f,[this](){ Caster->GainMana(10.f); });
		}
		if (auto* Book=UGloamBookWatch::Get(this)) { Book->AddGoal(GloamReach::Goal(Calling,TEXT("Surge"))); }
	}
	return true;
}

void UGloamVigilKit::ReachGuard(const FSkill& Skill)
{
	using F=GloamReach::EForm;
	const auto Form=GloamReach::Technique(Skill.Spell).Form;
	if (GuardLeft>0.f) { EndGuard(); }
	GuardCast=Skill;
	GuardLeft=Skill.N.Seconds;
	bGuardHit=false;
	CounterLeft=0.f;
	if (Form==F::Shell)
	{
		Caster->TimedWard((Skill.First()?.36f:.24f)*Skill.Gift,GuardLeft);
		if (Skill.Second())
		{
			for (auto* Foe: ReachRing(Skill.From,Skill.N.Radius,Skill.Hit))
			{ if (IsValid(Foe)&&Foe->IsUp()) { Foe->Root(1.45f); } }
		}
	}
	if (Form==F::Veil)
	{
		SafeLeft=FMath::Max(SafeLeft,(Skill.First()?1.45f:.725f)*Skill.Gift);
		Haste(Skill.Second()?.46f:.31f,GuardLeft);
		if (Skill.First()) { ReachRing(Skill.From,Skill.N.Radius,Skill.Blow(.72f,240.f)); }
		if (Skill.Second()) { HiddenEdge=GuardLeft; }
	}
	if (Form==F::Mantle)
	{
		if (Skill.First()) { Caster->TimedWard(.12f*Skill.Gift,GuardLeft); }
		if (Skill.Second()) { Haste(.36f,GuardLeft); }
	}
	if (auto* Fx=UGloamFx::Get(this))
	{
		Fx->Ring(Skill.From,171.f,.36f,Skill.Hit.Element);
		Fx->Motes(EGloamMote::Glint,Skill.From,FVector::UpVector,22,335.f,.57f,1.32f,GloamReach::Crew(Calling).Tint);
	}
}

float UGloamVigilKit::ReachBlock(FGloamHit& Hit)
{
	if (Hit.Amount<=0.f) { return Hit.Amount; }
	using F=GloamReach::EForm;
	const bool bDefending=GuardLeft>0.f && GloamReach::Is(GuardCast.Spell);
	if (bDefending && !IsSecond() && Hit.bStatus)
	{
		if (auto* Book=UGloamBookWatch::Get(this)) { Book->AddGoal(GloamReach::Goal(Calling,TEXT("Guard"))); }
	}
	if (SafeLeft>0.f) { Hit.bStatus=false; Hit.bStagger=false; Hit.PushSpeed=0.f; return 0.f; }
	float Taken=Hit.Amount;
	if (Hardened>0.f) { Taken*=.68f; }
	if (StillStorm>0.f && FVector::DistSquared2D(StormCentre,Feet())<=FMath::Square(StormRadius)) { Taken*=.6f; }
	if (!bDefending) { return Taken; }
	const auto Form=GloamReach::Technique(GuardCast.Spell).Form;
	if (Form==F::Parry)
	{
		if (Hit.bStatus && (!bGuardHit || (GuardCast.First() && CounterLeft<=0.f)))
		{
			bGuardHit=true; CounterLeft=1.f;
			Hit.bStatus=false; Hit.bStagger=false; Hit.PushSpeed=0.f;
			const FSkill CastNow=GuardCast;
			Soon(.015f,[this,CastNow]()
			{
				const FGloamCredit Credit(Caster,CastNow.Spell);
				ReachRing(Feet(),CastNow.N.Radius,CastNow.Blow(CastNow.Second()?2.f:1.f,395.f,true),true);
				if (CastNow.Second()) { Hero()->Heal(Hero()->GetMaxHealth()*.07f*CastNow.Gift); }
			});
			return 0.f;
		}
		return Taken*.7f;
	}
	if (Form==F::Mantle)
	{
		if (GuardCast.Second() && Hit.bStatus && CounterLeft<=0.f)
		{
			CounterLeft=.25f;
			const FSkill CastNow=GuardCast;
			Soon(.015f,[this,CastNow]()
			{
				const FGloamCredit Credit(Caster,CastNow.Spell);
				ReachRing(Feet(),CastNow.N.Radius*.7f,CastNow.Blow(.45f,115.f));
			});
		}
		return Taken*(GuardCast.First()?.45f:.65f);
	}
	if (Form==F::Shell && GuardCast.First()) { Hit.PushSpeed=0.f; Hit.bStagger=false; return Taken*.85f; }
	return Form==F::Veil?Taken*.84f:Taken;
}
