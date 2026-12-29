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

// Instant attacks. All paths respect the same wall and line-of-sight checks as the original kits.
void UGloamVigilKit::ReachArc(const FSkill& Skill, int32 Links, float Gap, bool bSnapBack)
{
	TSet<TWeakObjectPtr<AGloamCreature>> Struck;
	FVector At = Skill.From;
	const auto Start=GloamKitLib::Quarry(Caster,Skill.N.Range,60.f);
	for (int32 I=0; I<Links; ++I)
	{
		AGloamCreature* Target=I==0 ? Start : nullptr;
		if (!Target)
		{
			for (auto* Foe:Nearby(At,I==0?Skill.N.Range:Gap))
			{
				if (!Struck.Contains(Foe)) { Target=Foe; break; }
			}
		}
		if (!Target) { break; }
		Struck.Add(Target);
		const FVector Next=GloamKitLib::FeetOf(Target);
		Ray(At,Next,Skill.Hit,16.f-I*.64f);
		const bool bLast=I+1==Links || !Nearby(Next,Gap).ContainsByPredicate([&Struck](AGloamCreature* Foe){return !Struck.Contains(Foe);});
		GloamKitLib::Strike(Caster,Target,Skill.Blow(bLast?1.45f:1.f,45.f,bLast));
		At=Next;
		if (bLast) { break; }
	}
	if (bSnapBack && Struck.Num()>0) { Across(At,Skill.From,85.f,Skill.Blow(.78f)); }
	if (Struck.IsEmpty()) { Ray(At,AimSpot(Skill),Skill.Hit,8.f); }
}

bool UGloamVigilKit::ReachStrike(const FSkill& Skill)
{
	using F=GloamReach::EForm;
	const auto Form=GloamReach::Technique(Skill.Spell).Form;
	const auto& N=Skill.N;
	const FVector From=Skill.From;
	const bool A=Skill.First(), B=Skill.Second();
	const FVector Aim=GloamKitLib::ShotAim(Caster,16000.f);
	const FVector To=GloamKitLib::StopAtWall(Caster,From,From+Aim*N.Range);
	const bool bThird=Combo==0;
	switch (Form)
	{
	case F::Ray:
	{
		const int32 Beams=A?2:1;
		for (int32 I=0; I<Beams; ++I)
		{
			const FVector End=A?GloamKitLib::StopAtWall(Caster,From,From+Aim.RotateAngleAxis(I==0?-8.f:8.f,FVector::UpVector)*N.Range):To;
			const FTargets Foes=Across(From,End,N.Radius,Skill.Hit);
			if (Foes.Num()>0)
			{
				Caster->GainMana(-N.Mana*FMath::Min(Foes.Num(),3));
				if (B && IsValid(Foes[0])) { ReachRing(GloamKitLib::FeetOf(Foes[0]),180.f,Skill.Blow(.55f)); }
			}
		}
		break;
	}
	case F::Needle: Bolts(Skill,N.Count+(B?1:0),B?9.f:14.f,2730.f,1,A); break;
	case F::Arrow: Bolts(Skill,N.Count,14.f,2380.f,A?3:0,false,B?2:0); break;
	case F::Spark: Bolts(Skill,N.Count,13.f,2130.f,B?2:0,false); break;
	case F::Sweep:
	case F::Twin:
	{
		const bool Twin=Form==F::Twin;
		if (Twin && A && !Skill.bEcho) { Hero()->Rush(Skill.Way,55.f,.085f,true); }
		const float Force=UGloamPowers4::Push(Caster,Twin?31.f:bThird?255.f:91.f);
		const float Span=Twin?117.f:A?360.f:B?83.f:146.f;
		FTargets Foes=ReachSweep(Skill,Span,N.Range,Skill.Blow(1.f,Force,bThird));
		if (Foes.Num()>0)
		{
			Caster->GainMana(-N.Mana * FMath::Min(Foes.Num(),3));
			if (Twin && B && bThird && !Skill.bEcho) { Hero()->Heal(.02f*Hero()->GetMaxHealth()); }
		}
		if (bThird)
		{
			if (Twin)
			{
				Soon(.075f,[this,Skill,Span]()
				{
					FSkill Echo=Skill; Echo.From=Feet();
					ReachSweep(Echo,Span,Skill.N.Range,Skill.Blow(1.f,110.f));
				});
			}
			else { ReachRing(From,N.Range*.96f,Skill.Blow(.48f,120.f,true),true); }
		}
		break;
	}
	case F::Fan:
	{
		FSkill CastNow=Skill;
		CastNow.Way=GloamKitLib::ShotAim(Caster,2080.f);
		Bolts(CastNow,N.Count+(A?3:0),B?6.75f:13.f,2080.f,B?2:0,false);
		break;
	}
	case F::Line:
		Across(From,To,N.Radius,Skill.Blow(1.f,135.f));
		if (A) { Soon(.32f,[this,Skill,To](){ Across(To,Skill.From,Skill.N.Radius,Skill.Blow(.65f,-130.f)); }); }
		if (B) { ReachRing(To,268.f,Skill.Blow(.85f,245.f,true),true); }
		break;
	case F::Piercer:
	{
		Ray(From,To,Skill.Hit,18.f);
		GloamKitLib::SmashAlong(Caster,From,To,N.Radius);
		int32 Struck=0;
		for (auto* Foe:GloamKitLib::FoesOnLine(Caster,From,To,N.Radius))
		{
			const FVector Spot=GloamKitLib::FeetOf(Foe);
			const float Weight=B?FMath::Min(2.f,1.f+.28f*Struck):1.f;
			GloamKitLib::Strike(Caster,Foe,Skill.Blow(Weight,155.f));
			if (A && Struck==0) { ReachRing(Spot,275.f,Skill.Blow(.6f,135.f),true); }
			++Struck;
		}
		break;
	}
	case F::Chain: ReachArc(Skill,N.Count+(A?3:0),N.Radius,B); break;
	case F::Hook:
	{
		FGloamHit Hit=Skill.Blow(1.f,A?-2200.f:-1650.f,true);
		Hit.Origin=From;
		const FTargets Foes=Across(From,To,N.Radius,Hit);
		if (A)
		{
			for (auto* Foe:Foes) { if (IsValid(Foe)&&Foe->IsUp()) { Foe->Root(1.8f); } }
		}
		if (B) { Soon(.28f,[this,Skill](){ ReachRing(Feet(),325.f,Skill.Blow(.7f,135.f),true); }); }
		break;
	}
	case F::Cone:
	{
		for (auto* Foe:ReachSweep(Skill,102.f,N.Range,Skill.Blow(1.f,A?-830.f:560.f,true)))
		{
			if (A && IsValid(Foe)&&Foe->IsUp()) { Foe->ExposeFor(3.f); }
		}
		if (B) { Soon(.3f,[this,Skill](){ ReachSweep(Skill,112.f,Skill.N.Range*1.34f,Skill.Blow(.6f,445.f)); }); }
		break;
	}
	case F::Cross:
	{
		const FVector Side=FVector::CrossProduct(FVector::UpVector,Aim);
		const FVector Middle=From+Aim*N.Range*.51f;
		for (const int32 Sign:{-1,1})
		{
			const FVector Shift=Side*Sign*(B?195.f:136.f);
			const FVector End=GloamKitLib::StopAtWall(Caster,From,To-Shift);
			const FVector Begin=GloamKitLib::StopAtWall(Caster,From,From+Shift);
			for (auto* Foe:Across(Begin,End,N.Radius,Skill.Hit))
			{ if (B && IsValid(Foe)&&Foe->IsUp()) { Foe->ChillFor(2.3f); } }
		}
		if (A) { ReachRing(GloamKitLib::StopAtWall(Caster,From,Middle),185.f,Skill.Blow(.92f,170.f,true)); }
		break;
	}
	case F::Slam:
	{
		const FVector At=AimSpot(Skill,.15f);
		ReachRing(At,N.Radius,Skill.Blow(1.f,175.f,true),true);
		if (A) { Soon(.43f,[this,Skill,At](){ ReachRing(At,Skill.N.Radius,Skill.Blow(.72f,220.f,true),true); }); }
		if (B) { Across(At,From,155.f,Skill.Blow(.55f,120.f)); }
		break;
	}
	case F::Ring:
	{
		const FTargets Found=ReachRing(From,N.Radius,Skill.Blow(1.f,A?-860.f:460.f,true),true);
		if (A) { Soon(.34f,[this,Skill,From](){ ReachRing(From,Skill.N.Radius*.86f,Skill.Blow(.5f,-220.f)); }); }
		if (B && !Found.IsEmpty())
		{
			for (auto* Foe:Found) { if (IsValid(Foe)&&Foe->IsUp()) { Foe->Weaken(.22f,4.f); } }
			Caster->TimedWard(.055f*FMath::Min(5,Found.Num())*Skill.Gift,4.f);
		}
		break;
	}
	default: return false;
	}
	return true;
}

bool UGloamVigilKit::ReachManeuver(const FSkill& Skill)
{
	using F=GloamReach::EForm;
	const auto Form=GloamReach::Technique(Skill.Spell).Form;
	const bool A=Skill.First(),B=Skill.Second();
	const FVector Way=Form==F::Retreat?-Skill.Way:Skill.Way;
	const float Duration=Form==F::Blink?.088f:Form==F::Dash?.16f:.245f;
	if (!Hero()->Rush(Way,Skill.N.Range,Duration,true)) { return false; }
	SafeLeft=FMath::Max(SafeLeft,Duration+(Form==F::Blink && B?.55f:.07f));
	if (Form==F::Retreat || Form==F::Blink || (Form==F::Jump && A))
	{
		FGloamHit Hit=Skill.Blow(Form==F::Jump?.75f:1.f,65.f);
		if (Form==F::Jump) { Hit.Element=EGloamElement::Ember; }
		for (auto* Foe:ReachRing(Skill.From,Skill.N.Radius,Hit))
		{
			if (!IsValid(Foe)||!Foe->IsUp()) { continue; }
			if (Form==F::Retreat) { Foe->Root(1.35f); }
			if (Form==F::Blink && B) { Foe->Weaken(.27f,3.3f); }
		}
		if (Form==F::Retreat && A)
		{
			Soon(.43f,[this,Skill](){ ReachRing(Skill.From,Skill.N.Radius*1.45f,Skill.Blow(.78f,-1170.f)); });
		}
	}
	Soon(Duration+.016f,[this,Form,Skill,A,B]()
	{
		const FVector Land=Feet();
		if (Form==F::Dash)
		{
			Across(Skill.From,Land,Skill.N.Radius,Skill.Hit);
			if (A) { ReachRing(Land,252.f,Skill.Blow(.65f,210.f),true); }
			if (B) { Soon(.42f,[this,Skill,Land](){ Across(Skill.From,Land,Skill.N.Radius,Skill.Blow(.85f)); }); }
		}
		else if (Form==F::Retreat)
		{
			if (B)
			{
				Haste(.35f,2.75f);
				FSkill Return=Skill;
				Return.N.Range=1010.f;
				Bolts(Return,3,16.f,2400.f,1,false);
			}
		}
		else
		{
			if (Form==F::Lunge && A) { Across(Skill.From,Land,Skill.N.Radius*.69f,Skill.Blow(.82f,460.f,true)); }
			if (Form==F::Lunge && B) { Caster->TimedWard(.12f*Skill.Gift,4.f); }
			for (auto* Foe:ReachRing(Land,Skill.N.Radius,Skill.Blow(1.f,145.f,true),true))
			{
				if (!IsValid(Foe)||!Foe->IsUp()) { continue; }
				if (Form==F::Lunge && B) { Foe->Root(1.8f); }
				if (Form==F::Blink && B) { Foe->Weaken(.27f,3.3f); }
			}
			if (Form==F::Blink && A) { Soon(.34f,[this,Skill,Land](){ Across(Land,Skill.From,99.f,Skill.Blow(.85f)); }); }
			if (Form==F::Jump && B)
			{
				Soon(.26f,[this,Skill,Land]()
				{
					ReachRing(GloamKitLib::StopAtWall(Caster,Land,Land+Skill.Way*253.f),Skill.N.Radius,Skill.Blow(.78f,230.f,true),true);
				});
			}
		}
	});
	return true;
}
