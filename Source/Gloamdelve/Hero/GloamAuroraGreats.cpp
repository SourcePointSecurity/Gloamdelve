#include "Hero/GloamVigilKit.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamReach.h"

// Each great skill has two distinct alterations. Timed attacks all travel through
// ReachTicks / Soon so death, a floor change, or switching kits retires the old pattern.
void UGloamVigilKit::AuroraGreat(const FSkill& Skill)
{
	using F=GloamReach::EForm;
	const F Form=GloamReach::Technique(Skill.Spell).Form;
	const auto& N=Skill.N;
	const bool A=Skill.First(), B=Skill.Second();
	const float R=N.Radius;
	const FVector From=Skill.From, Way=Skill.Way;
	const FVector Side(-Way.Y,Way.X,0.f);
	const FVector At=N.Range>0.f?AimSpot(Skill,.21f):From;
	if (Form==F::Meteor)
	{
		MarkImpact(Skill,At,R,N.Seconds);
		Soon(N.Seconds*.63f,[this,Skill,At,Way,R]()
		{
			const FVector High=At-Way*317.f+FVector(0,0,760);
			if (UGloamFx* Fx=UGloamFx::Get(this))
			{
				Fx->Beam(High,At,R*.14f,.38f,Skill.Hit.Element);
				Fx->Motes(EGloamMote::Chip,High,(At-High).GetSafeNormal(),22,1755.f,.14f,1.75f,GloamReach::Crew(Calling).Tint);
			}
		});
		Soon(N.Seconds,[this,Skill,At,R,Way,A,B]()
		{
			const FGloamCredit Credit(Caster,Skill.Spell);
			ReachRing(At,R,Skill.Blow(1.f,309.f,true),true);
			GloamKitLib::Say(this,EGloamCue::ThunderFar,At,.88f);
			if (A)
			{
				MarkImpact(Skill,At,R,.77f);
				Soon(.77f,[this,Skill,At,R](){ ReachSpark(Skill,At,R,.65f); });
			}
			if (B)
			{
				for (int32 I=0; I<3; ++I)
				{
					const FVector Fringe=VisiblePoint(At,At+Way.RotateAngleAxis(120.f*I,FVector::UpVector)*R*.75f);
					Soon(.22f+.155f*I,[this,Skill,Fringe,R](){ ReachSpark(Skill,Fringe,R*.81f,.4f); });
				}
			}
		});
		return;
	}
	if (Form==F::Haven && A) { Caster->TimedWard(.16f*Skill.Gift,N.Seconds); }
	if (Form==F::Haven || Form==F::Garden || Form==F::Lattice)
	{
		MarkImpact(Skill,At,Form==F::Garden?R*1.7f:R,.42f);
	}
	const int32 Hits=N.Count+(Form==F::Lattice && B?2:0);
	ReachTicks(N.Seconds,Hits,[this,Skill,Form,At,From,Way,Side,A,B,R](int32 I,int32 Total)
	{
		const FGloamCredit Credit(Caster,Skill.Spell);
		const FVector Here=Feet();
		const float Fraction=static_cast<float>(I)/(Total-1);
		const bool Last=I==Total-1;
		switch (Form)
		{
		case F::Hurricane:
		{
			const FVector D=Way.RotateAngleAxis(I*95.f,FVector::UpVector);
			AuroraLine(Here,Here+D*R,147.f,Skill.Blow(1.f,-170.f));
			if (A) { AuroraLine(Here,Here-D*R,147.f,Skill.Blow(.7f,-170.f)); }
			if (Last && B) { ReachRing(Here,R,Skill.Blow(3.f,445.f,true),true); }
			break;
		}
		case F::Barrage:
		{
			const float Offset=B?61.f:390.f;
			const FVector Aim=VisiblePoint(At,At+Side*(Fraction*2.f-1.f)*Offset+Way*((I%2==0?1.f:-1.f)*R*.35f));
			ReachSpark(Skill,Aim,R,1.f);
			if (A)
			{
				const FVector Back=VisiblePoint(At,At-Side*(Fraction*2.f-1.f)*Offset);
				Soon(Skill.N.Seconds,[this,Skill,Back,R](){ ReachSpark(Skill,Back,R,.5f); });
			}
			break;
		}
		case F::Garden:
		{
			const int32 Flowers=A?4:3;
			for (int32 J=0; J<Flowers; ++J)
			{
				const FVector Flower=J==3?At:VisiblePoint(At,At+Way.RotateAngleAxis(J*120.f,FVector::UpVector)*R*.87f);
				for (auto* Foe:ReachRing(Flower,R,Skill.Hit))
				{
					if (!B || !IsValid(Foe) || !Foe->IsUp()) { continue; }
					if (!I) { Foe->Root(2.66f); }
					if (Last) { Foe->Weaken(.32f,4.7f); }
				}
			}
			break;
		}
		case F::Meridian:
		{
			const FVector Offset=Side*(Fraction*2.f-1.f)*272.f;
			const FVector Start=VisiblePoint(From,From+Offset);
			const bool Middle=B && I==Total/2;
			AuroraLine(Start,Start+Way*Skill.N.Range,Middle?2.f*R:R,Skill.Blow(Middle?3.f:1.f,95.f,Middle));
			if (A)
			{
				const FVector Return=VisiblePoint(From,From-Offset);
				Soon(Skill.N.Seconds,[this,Skill,Return,R,Way](){ AuroraLine(Return,Return+Way*Skill.N.Range,R,Skill.Blow(.6f)); });
			}
			break;
		}
		case F::Orrery:
		{
			const FVector Offset=Way.RotateAngleAxis(137.5f*I,FVector::UpVector)*R;
			const FVector Point=VisiblePoint(Here,Here+Offset);
			Pulse(Point,61.f,Skill.Hit);
			if (B) { DrawIn(Here,R*1.4f,233.f); }
			AuroraLine(Point,A?Here-Offset:Here,115.f,Skill.Hit);
			if (B && Last) { ReachRing(Here,R,Skill.Blow(2.4f,160.f,true),true); }
			break;
		}
		case F::Avalanche:
		{
			const FVector Ahead=From+Way*((.15f+.85f*Fraction)*Skill.N.Range);
			const float Gap=R*1.24f*(A?Fraction:1.f-Fraction);
			for (float S:{-1.f,1.f})
			{
				const FVector Spot=VisiblePoint(From,Ahead+Side*S*Gap);
				for (auto* Foe:ReachRing(Spot,R,Skill.Blow(1.f,100.f,Last)))
				{
					if (A && IsValid(Foe) && Foe->IsUp()) { Foe->Root(1.43f); }
				}
			}
			if (Last && B) { ReachRing(VisiblePoint(From,Ahead),R*1.75f,Skill.Blow(2.f,290.f,true),true); }
			break;
		}
		case F::Lattice:
		{
			if (A && !I) { for (auto* Foe:Nearby(At,R)) { Foe->Root(2.1f); } }
			for (float Turn:{0.f,90.f})
			{
				const FVector Arm=Way.RotateAngleAxis(Turn+I*24.f,FVector::UpVector)*R;
				AuroraLine(VisiblePoint(At,At-Arm),VisiblePoint(At,At+Arm),B?111.f:75.f,Skill.Blow(1.f,-52.f));
			}
			break;
		}
		case F::Haven:
		{
			const FVector Centre=B?Here:From;
			const float Radius=A?R*1.3f:R;
			ReachRing(Centre,Radius,Skill.Blow(B?.85f:1.f));
			if (FVector::DistSquared2D(Here,Centre)<=FMath::Square(Radius))
			{ Hero()->Heal(.02f*Hero()->GetMaxHealth()*Skill.Gift); }
			break;
		}
		default:
			ensureMsgf(false,TEXT("Unimplemented Aurora pattern %d"),static_cast<int32>(Form));
			break;
		}
	});
}
