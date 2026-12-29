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

// Fourth-cast effects are credited separately and never grant another charge.
// Their power depends on the sheet, not on whether a cheap jab or a costly ward set them off.
void UGloamVigilKit::ReachSpecial(const FSkill& Trigger)
{
	using C=EGloamHeroClass;
	using E=EGloamElement;
	const FGloamCredit Credit(Caster,EGloamSpell::None);
	const auto& Crew=GloamReach::Crew(Calling);
	const bool Master=Has(GloamReach::KeyFor(Calling,0));
	const FVector Here=Feet();
	const FVector Quarry=ReachFocus(Here,1110.f,Here);
	FSkill Spark;
	Spark.From=Here;
	Spark.Way=Trigger.Way;
	Spark.N.Range=1250.f;
	Spark.Hit.Element=Crew.Primary;
	Spark.Hit.Origin=Here;
	Spark.Hit.Amount=Caster->PowerDamage(1.28f,Spark.Hit.Element);
	const auto Mend=[this](float Share) { Hero()->Heal(Hero()->GetMaxHealth()*Share); };
	if (auto* Fx=UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Glint,Here+FVector(0,0,18),FVector::UpVector,18,335.f,.68f,1.26f,Crew.Tint);
	}
	GloamKitLib::Say(this,EGloamCue::AirBell,Here,.88f+.02f*(GloamReach::Index(Calling)%16));
	if (Calling >= C::Cloudbinder && Calling < C::Count)
	{
		AuroraSignature(Spark,Quarry,Master);
		return;
	}
	switch (Calling)
	{
	case C::Sunweaver:
		ReachSpark(Spark,Quarry,240.f,1.f);
		Mend(.035f);
		if (Master) { Soon(.4f,[this,Spark,Quarry](){ ReachSpark(Spark,Quarry,240.f,1.f); }); }
		break;
	case C::Anchorite:
	{
		const auto Foes=ReachRing(Here,Steady>.55f?652.f:326.f,Spark.Blow(1.f,360.f,true),true);
		if (Master) { for (auto* Foe:Foes) { if (IsValid(Foe)&&Foe->IsUp()) { Foe->Root(2.f); } } }
		break;
	}
	case C::Falconer:
	{
		const FVector Way=(Quarry-Here).GetSafeNormal2D(UE_SMALL_NUMBER,Trigger.Way);
		const FVector End=GloamKitLib::StopAtWall(Caster,Here,Here+Way*1160.f);
		Across(Here,End,143.f,Spark.Blow(1.f,185.f));
		if (auto* Fx=UGloamFx::Get(this))
		{
			const FVector Side=FVector::CrossProduct(FVector::UpVector,Way)*125.f;
			for (int32 J=0; J<8; ++J)
			{
				const FVector P=FMath::Lerp(Here,End,J/8.f)+FVector(0,0,76.f+165.f*FMath::Square(1.f-J/8.f));
				Fx->Motes(EGloamMote::Leaf,P,Way,4,300.f,.34f,1.2f,Crew.Tint);
				for (int32 Sign:{-1,1}) { Fx->Beam(P,P+Side*Sign-Way*75.f,8.f,.075f+.022f*J,E::Wind); }
			}
		}
		if (Master) { Soon(.24f,[this,Spark,End,Here](){ Across(End,Here,143.f,Spark.Hit); }); }
		break;
	}
	case C::Rimeblade:
		for (auto* Foe:ReachRing(Here,385.f,Spark.Blow(.79f)))
		{
			if (!IsValid(Foe)||!Foe->IsUp()) { continue; }
			Foe->Root(Master?2.4f:1.2f);
			Foe->ChillFor(Master?4.f:2.f);
		}
		break;
	case C::Glasswright:
		Spark.Hit.Amount*=.58f;
		Bolts(Spark,7,15.f,2120.f,3,Master);
		break;
	case C::Mistseer:
		Spark.Hit.Element=E::Venom;
		DrawIn(Quarry,466.f,835.f);
		ReachTicks(1.5f,4,[this,Spark,Quarry,Master](int32,int32)
		{
			ReachSpark(Spark,Quarry,280.f,.39f);
			if (Master) { for (auto* Foe:Nearby(Quarry,280.f)) { Foe->Weaken(.25f,5.f); } }
		});
		break;
	case C::Wreckdiver:
		if (ReachRing(Here,565.f,Spark.Blow(.73f,-1620.f,true),true).Num() && Master) { Mend(.07f); }
		Caster->TimedWard(.11f,3.5f);
		break;
	case C::Dunestalker:
		for (auto* Foe:Nearby(Quarry,271.f)) { Foe->Root(2.f); }
		Pulse(Quarry,271.f,Spark.Hit);
		Soon(.55f,[this,Spark,Quarry](){ ReachRing(Quarry,271.f,Spark.Blow(1.2f,110.f,true),true); });
		if (Master) { Soon(.87f,[this,Spark,Quarry](){ ReachRing(Quarry,271.f,Spark.Hit); }); }
		break;
	case C::Mothdancer:
	{
		const auto Foes=ReachRing(Here,380.f,Spark.Blow(.85f,-190.f));
		Mend(FMath::Min(4,Foes.Num())*(Master?.042f:.021f));
		break;
	}
	case C::Sparkmason:
		Spark.Hit.Amount*=.68f;
		ReachArc(Spark,Master?7:4,466.f,false);
		break;
	case C::Starcaller:
		DrawIn(Quarry,520.f,1150.f);
		Pulse(Quarry,520.f,Spark.Hit);
		Soon(.38f,[this,Spark,Quarry](){ ReachRing(Quarry,274.f,Spark.Blow(1.32f,0.f,true),true); });
		if (Master) { Soon(.73f,[this,Spark,Quarry](){ ReachRing(Quarry,365.f,Spark.Hit,true); }); }
		break;
	case C::Saltknight:
		Caster->TimedWard(Master?.31f:.155f,4.2f);
		Soon(.04f,[this](){ Caster->GainMana(16.f); });
		Pulse(Here,278.f,Spark.Hit);
		break;
	case C::Marshwarden:
	{
		const float Size=Master?526.f:345.f;
		for (auto* Foe:ReachRing(Here,Size,Spark.Blow(.65f)))
		{
			if (IsValid(Foe)&&Foe->IsUp()) { Foe->Root(Master?3.2f:1.6f); }
		}
		Soon(.5f,[this,Spark,Here,Size]()
		{
			Pulse(Here,Size,Spark.Hit);
			for (auto* Foe:Nearby(Here,Size))
			{
				if (Foe->IsRootedNow()) { GloamKitLib::Strike(Caster,Foe,Spark.Blow(.9f)); }
			}
		});
		break;
	}
	case C::Emberfox:
		Spark.N.Range=545.f;
		Spark.Hit.Amount*=.58f;
		Bolts(Spark,12,30.f,1450.f,1,false);
		if (Master)
		{
			Soon(.22f,[this,Spark]() mutable
			{
				Spark.N.Range=880.f;
				Spark.Way=Spark.Way.RotateAngleAxis(15.f,FVector::UpVector);
				Bolts(Spark,12,30.f,1680.f,1,false);
			});
		}
		break;
	case C::Brewkeeper:
		Mend(Master?.12f:.06f);
		ReachRing(Here,280.f,Spark.Blow(.71f));
		Soon(.51f,[this,Spark,Here](){ ReachRing(Here,340.f,Spark.Blow(.52f)); });
		break;
	case C::Hymnist:
		ReachTicks(Master?.52f:.26f,Master?3:2,[this,Spark,Here](int32 I,int32)
		{
			ReachRing(Here,304.f+175.f*I,Spark.Blow(.69f,120.f),I==2);
			GloamKitLib::Say(this,EGloamCue::WispChime,Here,.91f+.12f*I);
		});
		break;
	case C::Ironclad:
		Hardened=Master?5.1f:2.1f;
		ReachRing(Here,367.f,Spark.Blow(.83f,350.f,true));
		if (auto* Fx=UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Steam,Here,FVector::UpVector,28,270.f,1.85f,1.5f); }
		break;
	case C::Moonhunter:
		Ray(Here,Quarry,Spark.Hit,19.f);
		ReachSpark(Spark,Quarry,Master?352.f:199.f,1.22f);
		if (Master) { for (auto* Foe:Nearby(Quarry,352.f)) { Foe->Root(1.75f); } }
		break;
	case C::Revenant:
	{
		const FTargets Foes=Nearby(Here,690.f);
		for (int32 I=0; I<FMath::Min(Foes.Num(),Master?3:1); ++I)
		{
			Ray(GloamKitLib::FeetOf(Foes[I]),Here,Spark.Hit,16.f);
			if (GloamKitLib::Strike(Caster,Foes[I],Spark.Blow(1.f,-230.f))>0.f) { Mend(.048f); }
		}
		break;
	}
	case C::Runesmith:
		Pulse(Quarry,302.f,Spark.Hit);
		if (auto* Fx=UGloamFx::Get(this)) { Fx->Scar(Quarry,271.f,E::Volt); }
		Soon(.7f,[this,Spark,Quarry](){ ReachRing(Quarry,302.f,Spark.Blow(1.5f,195.f,true),true); });
		if (Master) { Soon(1.05f,[this,Spark,Quarry](){ ReachRing(Quarry,302.f,Spark.Blow(1.5f,195.f,true),true); }); }
		break;
	default: break;
	}
}
