#include "Hero/GloamVigilKit.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamReach.h"

// The fourth cast is a separate effect. It costs no gauge and cannot trigger
// another cast. Pressure spent on trash enemies still counts toward a boss.
void UGloamVigilKit::AuroraSignature(const FSkill& Spark,const FVector& Quarry,bool Master)
{
	using C=EGloamHeroClass;
	using E=EGloamElement;
	const FVector Here=Spark.From;
	const FVector Ahead=(Quarry-Here).GetSafeNormal2D(1.e-4,Spark.Way);
	const FVector Side(-Ahead.Y,Ahead.X,0);
	const FVector Mark=FVector::DistSquared2D(Here,Quarry)<400.f?VisiblePoint(Here,Here+Ahead*342.f):Quarry;
	const auto Pure=[](FSkill Skill,E Kind)
	{
		Skill.Hit.Element=Kind;
		return Skill;
	};
	const auto Living=[](const AGloamCreature* Foe){ return IsValid(Foe) && Foe->IsUp(); };
	const auto Pin=[Living](const FTargets& Foes,float Duration)
	{
		for (auto* Foe:Foes) { if (Living(Foe)) { Foe->Root(Duration); } }
	};
	switch (Calling)
	{
	case C::Cloudbinder:
	{
		const FSkill Bolt=Pure(Spark,E::Volt);
		ReachTicks(Master?2.3f:1.26f,Master?5:3,[this,Mark,Bolt](int32 I,int32)
		{
			const FVector Target=ReachFocus(Mark,608.f,Mark);
			ReachSpark(Bolt,Target,173.f,.59f);
			if (auto* Fx=UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Smoke,Target+FVector(0,0,342),FVector::UpVector,8+I,120.f,.73f,1.83f); }
		});
		break;
	}
	case C::Tuskguard:
		for (float S:{-1.f,1.f})
		{
			const FVector Origin=VisiblePoint(Here,Here+Side*(157.f*S));
			const FVector End=VisiblePoint(Origin,Mark+Ahead*287.f-Side*109.f*S);
			AuroraLine(Origin,End,95.f,Spark.Blow(.74f,160.f,true));
			if (Master) { Soon(.42f,[this,Origin,End,Spark](){ AuroraLine(End,Origin,107.f,Spark.Blow(.73f)); }); }
		}
		Pin(Nearby(Mark,161.f),1.2f);
		break;
	case C::Kitewarden:
		ReachTicks(Master?3.7f:2.1f,Master?7:4,[this,Spark,Mark,Ahead](int32 I,int32)
		{
			const FVector Kite=Mark+Ahead.RotateAngleAxis(69.f*I,FVector::UpVector)*198.f+FVector(0,0,223);
			Ray(Kite,Mark,Spark.Hit,8.f);
			DrawIn(Mark,438.f,449.f);
			ReachRing(Mark,245.f,Spark.Blow(.43f));
		});
		break;
	case C::Thornveil:
		for (int32 I=1; I<=3; ++I)
		{
			const FVector Spot=VisiblePoint(Here,Here+Spark.Way*160.f*I);
			Soon(.095f*I,[this,Spark,Spot,Master,Pin]()
			{
				const float Radius=Master?210.f:145.f;
				auto Targets=ReachRing(Spot,Radius,Spark.Blow(.69f));
				Pin(Targets,1.72f);
				if (!Targets.IsEmpty()) { Caster->GainMana(Master?6.f:2.f); HiddenEdge=3.f; }
			});
		}
		break;
	case C::Sandwright:
	{
		const float Time=Master?2.34f:1.17f;
		MarkImpact(Spark,Mark,262.f,Time);
		Pin(Nearby(Mark,262.f),Time+.05f);
		Soon(Time,[this,Mark,Spark](){ ReachRing(Mark,266.f,Spark.Blow(1.52f,161.f,true),true); });
		break;
	}
	case C::Dreamteller:
	{
		const auto Foes=ReachRing(Mark,322.f,Spark.Blow(.9f));
		Pin(Foes,1.85f);
		for (auto* Foe:Foes) { if (Living(Foe)) { Foe->Weaken(.31f,5.f); } }
		if (Master) { Soon(1.79f,[this,Mark,Spark](){ ReachRing(Mark,322.f,Spark.Hit); }); }
		break;
	}
	case C::Pearlguard:
	{
		int32 Held=0;
		for (auto* Foe:Nearby(Here,570.f))
		{
			if (!Living(Foe)) { continue; }
			Ray(GloamKitLib::FeetOf(Foe),Here,Spark.Hit,12.f);
			GloamKitLib::Strike(Caster,Foe,Spark.Blow(.76f));
			if (++Held>=5) { break; }
		}
		Pulse(Here,271.f,Spark.Hit);
		if (Held>0) { Caster->TimedWard(Held*(Master?.065f:.0325f),4.1f); }
		break;
	}
	case C::Flintlock:
		for (int32 I=0; I<(Master?2:1); ++I)
		{
			const FVector Spot=VisiblePoint(Mark,Mark+Ahead*224.f*I);
			const float Time=.64f+.29f*I;
			MarkImpact(Spark,Spot,310.f,Time);
			Soon(Time,[this,Spot,Spark](){ ReachRing(Spot,310.f,Spark.Blow(1.37f,651.f,true),true); });
		}
		break;
	case C::Oathbreaker:
	{
		Ray(Here,Mark,Spark.Hit,17.f);
		if (!ReachRing(Mark,152.f,Spark.Blow(.81f)).IsEmpty())
		{ Hero()->Heal(Hero()->GetMaxHealth()*(Master?.09f:.045f)); }
		const auto Flame=Pure(Spark,E::Ember);
		Soon(.38f,[this,Mark,Flame](){ ReachSpark(Flame,ReachFocus(Mark,321.f,Mark),164.f,.81f); });
		break;
	}
	case C::Swarmkeeper:
		ReachTicks(1.34f,Master?9:5,[this,Spark,Ahead](int32 I,int32)
		{
			const FVector Drone=Feet()+Ahead.RotateAngleAxis(I*133.f,FVector::UpVector)*154.f+FVector(0,0,127);
			const auto Group=Nearby(Feet(),751.f);
			if (!Group.IsEmpty())
			{
				auto* Target=Group[I%Group.Num()];
				Ray(Drone,GloamKitLib::FeetOf(Target),Spark.Hit,8.f);
				GloamKitLib::Strike(Caster,Target,Spark.Blow(.39f));
			}
			else { Ray(Feet(),Drone,Spark.Hit,7.f); }
		});
		break;
	case C::Cometseer:
		for (int32 I=0; I<(Master?2:1); ++I)
		{
			const FSkill Bright=Pure(Spark,E::Radiance);
			MarkImpact(Spark,Mark,260.f,.41f);
			Soon(.41f+.68f*I,[this,Mark,Spark,Bright]()
			{
				ReachSpark(Spark,Mark,188.f,.98f);
				Caster->Blast(Mark,382.f,.46f,Bright.Blow(.63f,211.f));
			});
		}
		break;
	case C::Basaltborn:
	{
		const FSkill Fire=Pure(Spark,E::Ember);
		for (int32 I=0; I<(Master?2:1); ++I)
		{
			const FVector Dir=I?-Ahead:Ahead;
			const FVector End=VisiblePoint(Here,Here+Dir*716.f);
			AuroraLine(Here,End,103.f,Spark.Blow(.68f));
			ReachTicks(.96f,4,[this,End,Here,Fire](int32 J,int32){ ReachSpark(Fire,FMath::Lerp(End,Here,(J+.5f)*.25f),163.f,.48f); });
		}
		break;
	}
	case C::Fenrider:
	{
		const float Radius=Master?397.f:292.f;
		Pin(ReachRing(Mark,Radius,Pure(Spark,E::Brine).Blow(.53f)),Master?3.f:1.5f);
		ReachTicks(1.92f,4,[this,Mark,Radius,Spark](int32,int32){ ReachRing(Mark,Radius,Spark.Blow(.36f)); });
		break;
	}
	case C::Mirage:
		AuroraLine(Here,Mark,125.f,Spark.Blow(.88f));
		for (int32 I=0; I<(Master?2:1); ++I)
		{
			const FVector Reflection=VisiblePoint(Mark,Mark+(I?Side:Ahead)*385.f);
			Soon(.14f+.2f*I,[this,Reflection,Mark,Spark](){ AuroraLine(Reflection,Mark,149.f,Spark.Blow(.95f)); });
		}
		break;
	case C::Wirewalker:
		ReachTicks(Master?1.2f:.5f,Master?4:2,[this,Spark,Mark](int32,int32)
		{ AuroraLine(Feet(),Mark,123.f,Spark.Blow(.81f)); });
		break;
	case C::Orchidist:
		ReachTicks(Master?3.6f:1.2f,Master?4:2,[this,Here,Spark](int32 I,int32)
		{
			const auto Foes=ReachRing(Here,331.f,Spark.Blow(.78f));
			if (!I || !Foes.IsEmpty()) { Hero()->Heal(Hero()->GetMaxHealth()*.03f); }
		});
		break;
	case C::Galeheart:
		DrawIn(Mark,544.f,637.f);
		Ray(Here,Mark,Spark.Hit,36.f);
		Soon(.45f,[this,Spark,Here,Mark,Ahead,Master,Pin]()
		{
			auto Group=AuroraLine(Here,Mark+Ahead*341.f,202.f,Spark.Blow(1.22f,615.f,Master));
			if (Master) { Pin(Group,1.f); }
		});
		break;
	case C::Stagcaller:
		for (int32 J=Master?-2:-1; J<=(Master?2:1); ++J)
		{
			const FVector Origin=VisiblePoint(Here,Here+Side*165.f*J);
			Soon(.07f+.11f*FMath::Abs(J),[this,Spark,Origin,Ahead,J]()
			{
				const FVector End=VisiblePoint(Origin,Origin+Ahead*921.f);
				Ray(Origin+FVector(0,0,93),End,Spark.Hit,29.f);
				AuroraLine(Origin,End,111.f,Spark.Blow(J?.73f:1.07f,243.f,!J));
			});
		}
		break;
	case C::Cuttleblade:
		SafeLeft=FMath::Max(SafeLeft,Master?1.32f:.58f);
		for (auto* Foe:ReachRing(Here,447.f,Pure(Spark,E::Shade).Blow(.73f)))
		{
			if (!Living(Foe)) { continue; }
			Foe->Weaken(.31f,4.1f);
			if (Master) { Foe->ChillFor(3.2f); }
		}
		break;
	case C::Starforger:
		ReachTicks(1.51f,Master?4:2,[this,Spark,Ahead](int32 I,int32)
		{
			const FVector Star=Feet()+Ahead.RotateAngleAxis(I*152.f,FVector::UpVector)*127.f+FVector(0,0,176);
			const FVector Spot=ReachFocus(Feet(),862.f,Feet());
			Ray(Star,Spot,Spark.Hit,17.f);
			ReachSpark(Spark,Spot,187.f,.78f);
		});
		break;
	case C::Tollkeeper:
	{
		int32 Paid=0;
		for (auto* Foe:Nearby(Here,737.f))
		{
			if (!Living(Foe)) { continue; }
			Ray(GloamKitLib::FeetOf(Foe),Here,Spark.Hit,14.f);
			GloamKitLib::Strike(Caster,Foe,Spark.Blow(.62f,-442.f));
			if (++Paid>=(Master?7:4)) { break; }
		}
		Soon(.07f,[this,Paid,Master](){ Caster->GainMana(Paid*(Master?5.f:3.f)); });
		break;
	}
	case C::Glacierborn:
	{
		const FVector Start=VisiblePoint(Mark,Mark-Side*385.f), End=VisiblePoint(Mark,Mark+Side*385.f);
		Pin(AuroraLine(Start,End,148.f,Spark.Blow(.66f)),1.23f);
		for (int32 I=0; I<(Master?2:1); ++I)
		{
			Soon(1.17f+.36f*I,[this,Spark,Start,End,Living]()
			{
				for (auto* Foe:AuroraLine(Start,End,175.f,Spark.Blow(.9f,192.f,true)))
				{ if (Living(Foe)) { Foe->ChillFor(3.f); } }
			});
		}
		break;
	}
	case C::Spindrifter:
	{
		const FVector End=VisiblePoint(Here,Here+Ahead*894.f);
		AuroraLine(Here,End,147.f,Spark.Blow(.77f,167.f));
		Soon(.41f,[this,Spark,End,Here,Master](){ AuroraLine(End,Here,Master?281.f:166.f,Spark.Blow(Master?1.62f:.81f,-379.f)); });
		break;
	}
	case C::Scorchwing:
		Haste(.32f,Master?4.1f:2.1f);
		for (float S:{-1.f,1.f})
		{
			const FVector End=VisiblePoint(Here,Here+(Ahead+Side*.82f*S)*513.f);
			AuroraLine(Here,End,144.f,Spark.Blow(.76f));
			if (Master) { Soon(.59f,[this,Spark,End](){ ReachRing(End,293.f,Spark.Hit); }); }
		}
		break;
	case C::Gravetinker:
		MarkImpact(Spark,Mark,123.f,3.f);
		ReachTicks(Master?4.4f:2.2f,Master?9:5,[this,Spark,Mark](int32 I,int32)
		{
			const auto Group=Nearby(Mark,721.f);
			if (Group.IsEmpty()) { return; }
			auto* Foe=Group[I%Group.Num()];
			Ray(Mark+FVector(0,0,124),GloamKitLib::FeetOf(Foe),Spark.Hit,11.f);
			GloamKitLib::Strike(Caster,Foe,Spark.Blow(.42f));
		});
		break;
	case C::Aurorist:
	{
		const FVector Start=VisiblePoint(Mark,Mark-Side*445.f), End=VisiblePoint(Mark,Mark+Side*445.f);
		const auto Bolt=Pure(Spark,E::Volt);
		AuroraLine(Start,End,171.f,Spark.Blow(.67f));
		Soon(.22f,[this,Start,End,Bolt](){ AuroraLine(Start,End,177.f,Bolt.Blow(.89f)); });
		if (Master) { Soon(.55f,[this,Start,End,Bolt](){ AuroraLine(End,Start,192.f,Bolt.Hit); }); }
		break;
	}
	case C::Goldhand:
		Caster->TimedWard(Master?.24f:.12f,3.7f);
		ReachTicks(.76f,Master?9:6,[this,Spark,Here,Ahead](int32 I,int32 Total)
		{
			const FVector Spot=VisiblePoint(Here,Here+Ahead.RotateAngleAxis(360.f*I/Total,FVector::UpVector)*237.f);
			ReachRing(Spot,183.f,Spark.Blow(.55f,265.f));
		});
		break;
	case C::Nightjar:
	{
		const FVector End=VisiblePoint(Here,Mark+Ahead*355.f);
		for (auto* Foe:AuroraLine(Here,End,155.f,Spark.Blow(1.12f)))
		{ if (Living(Foe)) { Foe->ExposeFor(4.22f); } }
		if (Master) { Soon(.33f,[this,End,Here,Spark](){ AuroraLine(End,Here,174.f,Spark.Hit); }); }
		break;
	}
	case C::Stormscar:
	{
		FSkill Arc=Spark;
		Arc.Hit.Amount*=.55f;
		ReachArc(Arc,Master?7:4,466.f,true);
		Caster->TimedWard(Master?.16f:.08f,3.4f);
		break;
	}
	case C::Coralwright:
		Pin(Nearby(Mark,318.f),2.18f);
		ReachTicks(1.89f,Master?6:4,[this,Spark,Mark](int32 I,int32 Total)
		{ const bool Last=I==Total-1; ReachRing(Mark,Last?392.f:318.f,Spark.Blow(Last?.92f:.31f,Last?261.f:0.f,Last),Last); });
		break;
	default: ensureMsgf(false,TEXT("Missing class signature (%d)"),GloamIndex(Calling)); break;
	}
}
