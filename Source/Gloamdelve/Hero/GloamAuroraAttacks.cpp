#include "Hero/GloamVigilKit.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamReach.h"

// A moving target can change direction or leave play between two pulses. Only the
// first target is tracked, and a cut can never extend through the intervening wall.
FVector UGloamVigilKit::VisiblePoint(const FVector& From, const FVector& Destination) const
{
	return GloamKitLib::StopAtWall(Caster,From,Destination);
}

UGloamVigilKit::FTargets UGloamVigilKit::AuroraLine(const FVector& From,const FVector& To,float Radius,const FGloamHit& Hit) const
{
	const FVector Last=VisiblePoint(From,To);
	if (FVector::DistSquared2D(From,Last)<25.f)
	{
		Pulse(From,Radius,Hit);
		return GloamKitLib::StrikeRound(Caster,From,Radius,Hit);
	}
	return Across(From,Last,Radius,Hit);
}

void UGloamVigilKit::MarkImpact(const FSkill& Skill,const FVector& Spot,float Radius,float Seconds) const
{
	if (UGloamFx* Fx=UGloamFx::Get(this))
	{
		Fx->Ring(Spot,Radius,Seconds,Skill.Hit.Element);
		const FVector Up(0,0,1);
		Fx->Beam(Spot+Up*6.f,Spot+Up*112.f,11.f,Seconds,Skill.Hit.Element);
	}
}

bool UGloamVigilKit::AuroraAttack(const FSkill& Skill)
{
	using F=GloamReach::EForm;
	const F Form=GloamReach::Technique(Skill.Spell).Form;
	const auto& N=Skill.N;
	const bool A=Skill.First(), B=Skill.Second();
	const FVector From=Skill.From, Way=Skill.Way;
	const FVector Side(-Way.Y,Way.X,0);
	const FVector At=N.Range>0.f?AimSpot(Skill,.09f):From;
	const float R=N.Radius;
	const auto Living=[](const AGloamCreature* Foe){ return IsValid(Foe) && Foe->IsUp(); };
	switch (Form)
	{
	case F::Fork:
		for (int32 I=-1; I<=1; ++I)
		{
			if (!A && I==0) { continue; }
			const FVector End=VisiblePoint(From,From+Way.RotateAngleAxis(I*10.f,FVector::UpVector)*N.Range);
			if (B)
			{
				const auto Victims=AuroraLine(End,From,R,Skill.Hit);
				for (AGloamCreature* Foe:Victims)
				{
					if (Living(Foe)) { Foe->Root(.45f); }
				}
			}
			else { AuroraLine(From,End,R,Skill.Blow(I?1.f:.75f)); }
		}
		if (B) { DrawIn(From,N.Range,590.f); }
		break;
	case F::Scissor:
		for (float S:{-1.f,1.f})
		{
			const FVector Axis=(Way+Side*(.86f*S)).GetSafeNormal2D();
			const FVector Left=VisiblePoint(At,At-Axis*325.f);
			const FVector Right=VisiblePoint(At,At+Axis*325.f);
			AuroraLine(Left,Right,A?R*2.f:R,Skill.Blow(1.f,60.f));
		}
		if (B) { Soon(.22f,[this,Skill,At](){ ReachRing(At,205.f,Skill.Blow(.8f,150.f,true)); }); }
		break;
	case F::Cascade:
	case F::Execution:
	{
		const bool Finish=Form==F::Execution;
		const TWeakObjectPtr<AGloamCreature> Target=GloamKitLib::Quarry(Caster,N.Range,65.f);
		const int32 Extra=Finish?(B?3:0):(A?2:0);
		ReachTicks(N.Seconds,N.Count+Extra,[this,Skill,Target,At,Finish,B,A,Living](int32 Beat,int32 Total)
		{
			const FGloamCredit Credit(Caster,Skill.Spell);
			const bool Last=Beat+1==Total;
			FVector Spot=At;
			if (Target.IsValid() && Living(Target.Get()) && Caster->CanSee(Feet(),Target.Get()) &&
				FVector::DistSquared2D(Feet(),Target->GetActorLocation())<FMath::Square(Skill.N.Range*1.3f))
			{
				Spot=GloamKitLib::FeetOf(Target.Get());
			}
			else if (B || !Finish) { Spot=ReachFocus(Feet(),Skill.N.Range,At); }
			if (Finish)
			{
				const FVector D=Skill.Way.RotateAngleAxis(Beat*137.5f,FVector::UpVector);
				Ray(Spot+D*192.f+FVector(0,0,124),Spot-D*68.f,Skill.Hit,17.f);
				ReachRing(Spot,Skill.N.Radius,Skill.Blow(Last?3.f:1.f,Last?288.f:0.f,Last),Last);
				if (A && Last) { Caster->Blast(Spot,445.f,.32f,Skill.Blow(1.3f,375.f,true)); }
			}
			else
			{
				ReachSpark(Skill,Spot,Skill.N.Radius,1.f);
				if (B)
				{
					for (auto* Next:Nearby(Spot,455.f))
					{
						if (Next==Target.Get() || !Living(Next)) { continue; }
						Ray(Spot,GloamKitLib::FeetOf(Next),Skill.Hit,10.f);
						GloamKitLib::Strike(Caster,Next,Skill.Blow(.6f));
						break;
					}
				}
			}
		});
		break;
	}
	case F::Tether:
	case F::Stake:
	{
		const bool Fixed=Form==F::Stake;
		const TWeakObjectPtr<AGloamCreature> Target=Fixed?nullptr:GloamKitLib::Quarry(Caster,N.Range,66.f);
		if (Fixed) { MarkImpact(Skill,At,125.f,N.Seconds); }
		ReachTicks(N.Seconds,N.Count,[this,Skill,Fixed,Target,At,Side,A,B,Living](int32 I,int32 Total)
		{
			const FGloamCredit Credit(Caster,Skill.Spell);
			const FVector Here=Feet();
			FVector End=Target.IsValid() && Target->IsUp()?GloamKitLib::FeetOf(Target.Get()):At;
			if (FVector::DistSquared2D(Here,End)>FMath::Square(Skill.N.Range*1.5f)) { return; }
			End=VisiblePoint(Here,End);
			for (auto* Foe:AuroraLine(Here,End,Skill.N.Radius,Skill.Blow(1.f,!Fixed && A?-340.f:0.f)))
			{
				if (Fixed && A && Living(Foe)) { Foe->Root(1.34f); }
			}
			if (B && I==Total-1)
			{
				if (Fixed)
				{
					for (float S:{-1.f,1.f})
					{
						const FVector Dir=Side.RotateAngleAxis(S*43.f,FVector::UpVector)*326.f;
						AuroraLine(VisiblePoint(End,End-Dir),End+Dir,Skill.N.Radius,Skill.Blow(.9f));
					}
				}
				else { ReachRing(End,292.f,Skill.Blow(2.f,165.f,true),true); }
			}
		});
		break;
	}
	case F::Ricochet:
	{
		const int32 Hits=N.Count+(A?2:0);
		const float Span=A?690.f:501.f;
		const TSharedRef<TWeakObjectPtr<AGloamCreature>> Previous=MakeShared<TWeakObjectPtr<AGloamCreature>>();
		const TSharedRef<FVector> Last=MakeShared<FVector>(From);
		ReachTicks(.136f*(Hits-1),Hits,[this,Skill,At,Previous,Last,B,Span](int32 I,int32 Total)
		{
			const FGloamCredit Credit(Caster,Skill.Spell);
			AGloamCreature* Target=I==0?GloamKitLib::Quarry(Caster,Skill.N.Range,63.f):nullptr;
			if (!Target)
			{
				for (auto* Foe:Nearby(*Last,I==0?Skill.N.Range:Span))
				{
					if (Foe!=Previous->Get()) { Target=Foe; break; }
				}
			}
			if (!IsValid(Target))
			{
				if (!I) { Ray(*Last,At,Skill.Hit,14.f); *Last=At; }
				if (B && I==Total-1) { ReachRing(*Last,275.f,Skill.Hit); }
				return;
			}
			const FVector Here=GloamKitLib::FeetOf(Target);
			Ray(*Last,Here,Skill.Hit,16.f);
			*Last=Here;
			*Previous=Target;
			if (B && I==Total-1) { ReachRing(Here,275.f,Skill.Hit); }
			else { GloamKitLib::Strike(Caster,Target,Skill.Blow(1.f,80.f)); }
		});
		break;
	}
	case F::Cairn:
	case F::Mine:
	{
		const bool Rock=Form==F::Cairn;
		MarkImpact(Skill,At,R,N.Seconds);
		if (Rock)
		{
			Ray(At,At+FVector(0,0,257),Skill.Hit,46.f);
			for (auto* Foe:ReachRing(At,R,Skill.Blow(.28f,0.f,true)))
			{ if (A && Living(Foe)) { Foe->Root(N.Seconds+.21f); } }
		}
		else if (B) { DrawIn(At,R*1.55f,730.f); }
		Soon(N.Seconds,[this,Skill,Rock,At,R,A,B,Way,Living]()
		{
			const FGloamCredit Credit(Caster,Skill.Spell);
			for (auto* Foe:ReachRing(At,R,Skill.Blow(1.f,Rock?135.f:B?0.f:557.f,true),true))
			{ if (!Rock && B && Living(Foe)) { Foe->Root(2.22f); } }
			if (Rock && B)
			{
				for (int32 I=0; I<8; ++I)
				{
					const FVector D=Way.RotateAngleAxis(I*45.f,FVector::UpVector);
					AuroraLine(VisiblePoint(At,At+D*125.f),At+D*(R+260.f),52.f,Skill.Blow(.32f,91.f));
				}
			}
			if (!Rock && A)
			{
				for (int32 I=0; I<3; ++I)
				{
					const FVector Next=VisiblePoint(At,At+Way.RotateAngleAxis(120.f*I,FVector::UpVector)*R*.63f);
					Soon(.18f+.08f*I,[this,Skill,Next,R](){ ReachRing(Next,R*.69f,Skill.Blow(.42f,90.f)); });
				}
			}
		});
		break;
	}
	case F::Harvest:
	{
		int32 Harvested=0;
		for (AGloamCreature* Foe:Nearby(From,A?R*1.36f:R))
		{
			if (!Living(Foe)) { continue; }
			const FVector Spot=GloamKitLib::FeetOf(Foe);
			Ray(Spot,From,Skill.Hit,14.f);
			GloamKitLib::Strike(Caster,Foe,Skill.Blow(1.f,A?-492.f:0.f));
			++Harvested;
			if (B)
			{
				const TWeakObjectPtr<AGloamCreature> Weak=Foe;
				Soon(.27f,[this,Skill,Weak]()
				{
					if (!Weak.IsValid() || !Weak->IsUp() || !Caster->CanSee(Feet(),Weak.Get())) { return; }
					const FGloamCredit Credit(Caster,Skill.Spell);
					Ray(Feet(),GloamKitLib::FeetOf(Weak.Get()),Skill.Hit,11.f);
					GloamKitLib::Strike(Caster,Weak.Get(),Skill.Blow(.6f));
				});
			}
		}
		Pulse(From,A?R*1.36f:R,Skill.Hit);
		if (Harvested>0) { Hero()->Heal(Hero()->GetMaxHealth()*.02f*Skill.Gift*FMath::Min(Harvested,5)); }
		break;
	}
	case F::Blossom:
	case F::Nest:
	{
		const bool Hive=Form==F::Nest;
		MarkImpact(Skill,At,R,N.Seconds);
		ReachTicks(N.Seconds,N.Count+(Hive&&A?2:0),[this,Skill,At,R,From,Hive,A,B,Living](int32 Beat,int32 Total)
		{
			const FGloamCredit Credit(Caster,Skill.Spell);
			const bool Last=Beat==Total-1;
			if (Hive)
			{
				const auto Targets=Nearby(At,774.f);
				if (!Targets.IsEmpty())
				{
					auto* Foe=Targets[Beat%Targets.Num()];
					Ray(At+FVector(0,0,93),GloamKitLib::FeetOf(Foe),Skill.Hit,13.f);
					GloamKitLib::Strike(Caster,Foe,Skill.Hit);
				}
				else { Pulse(At,R*.55f,Skill.Hit); }
				if (B && Last) { ReachRing(At,R*1.47f,Skill.Blow(2.28f,260.f,true)); }
			}
			else
			{
				for (auto* Foe:ReachRing(At,R,Skill.Blow(B&&Last?3.f:1.f)))
				{ if (B && Last && Living(Foe)) { Foe->Root(2.f); } }
				if (A) { ReachRing(From,R,Skill.Blow(.5f)); }
				Hero()->Heal(.01f*Hero()->GetMaxHealth()*Skill.Gift);
			}
		});
		break;
	}
	case F::Flood:
		ReachTicks(N.Seconds,N.Count,[this,Skill,From,Way,R,A,B](int32 I,int32 Total)
		{
			const FGloamCredit Credit(Caster,Skill.Spell);
			const float T=static_cast<float>(I+1)/Total;
			const FVector Spot=VisiblePoint(From,From+Way*Skill.N.Range*T);
			const bool Finish=B && I==Total-1;
			ReachRing(Spot,R,Skill.Blow(Finish?2.f:1.f,Finish?390.f:182.f,Finish));
			if (A)
			{
				const FVector Back=VisiblePoint(From,From+Way*Skill.N.Range*(1.f-T));
				Soon(Skill.N.Seconds,[this,Skill,Back,R](){ ReachRing(Back,R,Skill.Blow(.6f,-100.f)); });
			}
		});
		break;
	case F::Jaw:
		if (!Hero()->Rush(Way,N.Range,.18f,true)) { return false; }
		SafeLeft=FMath::Max(SafeLeft,.28f);
		for (auto* Foe:ReachRing(From,A?R*1.68f:R,Skill.Hit))
		{ if (A && Living(Foe)) { Foe->Root(1.85f); } }
		Soon(.208f,[this,Skill,From,R,B]()
		{
			const FGloamCredit Credit(Caster,Skill.Spell);
			const auto Foes=AuroraLine(Feet(),From,R*.72f,Skill.Blow(1.f,90.f,true));
			if (B && !Foes.IsEmpty()) { Hero()->Heal(.05f*Hero()->GetMaxHealth()*Skill.Gift); }
		});
		break;
	default:
		AuroraGreat(Skill);
		break;
	}
	return true;
}
