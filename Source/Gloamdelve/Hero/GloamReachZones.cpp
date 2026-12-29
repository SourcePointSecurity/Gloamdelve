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

void UGloamVigilKit::ReachEffect(const FSkill& Skill, const FVector& Centre, float Radius, float Seconds,
	TFunction<FVector(float)> Travel, TFunction<void(const FVector&,int32,int32)> Action, int32 Times)
{
	UGloamFx* Fx=UGloamFx::Get(this);
	const int32 Pool=Fx ? Fx->Pool(Centre,Radius,Seconds+.08f,Skill.Hit.Element) : 0;
	if (Pool)
	{
		Pools.Add(Pool);
		Soon(Seconds+.1f,[this,Pool]() { Pools.Remove(Pool); });
	}
	ReachTicks(Seconds,Times,[this,Travel,Action,Pool](int32 I,int32 N)
	{
		const FVector P=Travel(static_cast<float>(I)/FMath::Max(1,N-1));
		if (Pool)
		{
			if (auto* Effects=UGloamFx::Get(this)) { Effects->MovePool(Pool,P); }
		}
		Action(P,I,N);
	});
}

void UGloamVigilKit::ReachZone(const FSkill& Skill)
{
	using F=GloamReach::EForm;
	const auto Form=GloamReach::Technique(Skill.Spell).Form;
	const float Duration=Skill.N.Seconds;
	const float Radius=Skill.N.Radius;
	const bool A=Skill.First(), B=Skill.Second();
	const FVector At=Skill.N.Range>0.f ? AimSpot(Skill,.15f) : Feet();
	const FVector Way=Skill.Way;
	if (Form==F::Turret)
	{
		for (int32 J=0; J<(A?2:1); ++J)
		{
			const FVector Offset=FVector::CrossProduct(FVector::UpVector,Way)*(J==0?-113.f:113.f);
			const FVector Tower=A?GloamKitLib::StopAtWall(Caster,At,At+Offset):At;
			ReachEffect(Skill,Tower,90.f,Duration,[Tower](float){return Tower;},[this,Skill,B,Radius](const FVector& P,int32 I,int32 Total)
			{
				const auto Found=Nearby(P,Radius);
				const FVector Head=P+FVector(0,0,114);
				if (auto* Fx=UGloamFx::Get(this))
				{
					Fx->Beam(P,Head,24.f,.61f,Skill.Hit.Element);
					Fx->Motes(EGloamMote::Star,Head,FVector::UpVector,6,52.f,1.9f,1.1f,GloamReach::Crew(Calling).Tint);
				}
				if (Found.Num()>0)
				{
					const FVector Target=GloamKitLib::FeetOf(Found[0]);
					if (B)
					{
						const FVector End=GloamKitLib::StopAtWall(Caster,P,P+(Target-P).GetSafeNormal2D()*Radius);
						Across(P,End,54.f,Skill.Hit);
					}
					else
					{
						Ray(Head-FVector(0,0,56),Target,Skill.Hit,14.f);
						GloamKitLib::Strike(Caster,Found[0],Skill.Hit);
					}
				}
				if (I+1==Total && B) { ReachRing(P,Radius*.44f,Skill.Blow(1.8f,260.f,true),true); }
			},FMath::RoundToInt(Duration/.52f)+1);
		}
		return;
	}
	if (Form==F::Trap)
	{
		const float Time=B?Duration*.48f:Duration;
		for (int32 J=A?-1:0; J<=(A?1:0); ++J)
		{
			const FVector Trap=GloamKitLib::StopAtWall(Caster,At,At+FVector::CrossProduct(FVector::UpVector,Way)*J*(Radius*.86f));
			const TSharedRef<bool> Fired=MakeShared<bool>(false);
			auto* Effects=UGloamFx::Get(this);
			const int32 Pool=Effects?Effects->Pool(Trap,Radius*.62f,Time+.12f,Skill.Hit.Element):0;
			if (Pool) { Pools.Add(Pool); }
			const int32 Scans=FMath::Clamp(FMath::CeilToInt(Time/.17f),2,52);
			for (int32 Scan=1; Scan<=Scans; ++Scan)
			{
				Soon(Time*Scan/Scans,[this,Skill,Trap,Radius,Fired,Pool,Scan,Scans,B]()
				{
					if (*Fired || (Scan<Scans && Nearby(Trap,Radius*.72f).IsEmpty())) { return; }
					*Fired=true;
					if (Pool)
					{
						if (auto* Fx=UGloamFx::Get(this)) { Fx->EndPool(Pool); }
						Pools.Remove(Pool);
					}
					ReachRing(Trap,Radius,Skill.Blow(1.f,245.f,true),true);
					GloamKitLib::Say(this,EGloamCue::BlastSmall,Trap,1.13f);
					if (B) { Soon(.4f,[this,Skill,Trap,Radius](){ ReachRing(Trap,Radius,Skill.Blow(.5f)); }); }
				});
			}
		}
		return;
	}
	if (Form==F::Snare)
	{
		for (int32 J=0; J<(B?2:1); ++J)
		{
			const FVector Knot=J?Skill.From:At;
			for (auto* Foe:ReachRing(Knot,Radius,Skill.Blow(.4f))) { if (IsValid(Foe)&&Foe->IsUp()) { Foe->Root(Duration); } }
			ReachEffect(Skill,Knot,Radius,Duration,[Knot](float){return Knot;},[this,Skill,Radius,A](const FVector& P,int32 I,int32 Total)
			{
				if (A && I+1<Total) { DrawIn(P,Radius*1.18f,650.f); }
				if (I+1==Total)
				{
					const auto Foes=ReachRing(P,Radius,Skill.Blow(1.f,65.f,true),true);
					if (A) { for (auto* Foe:Foes) { if (IsValid(Foe)&&Foe->IsUp()) { Foe->Root(1.52f); } } }
				}
			},5);
		}
		return;
	}
	if (Form==F::Orbit)
	{
		// Sample three positions per damage beat so a revolving light does not skip a target.
		const int32 Count=FMath::Clamp(Skill.N.Count+(A?2:0),1,10);
		const int32 Frames=FMath::Clamp(FMath::RoundToInt(Duration*8.f),8,64);
		const auto LastContact=MakeShared<TMap<TWeakObjectPtr<AGloamCreature>,int32>>();
		ReachTicks(Duration,Frames,[this,Skill,Radius,Count,LastContact,B](int32 I,int32 Total)
		{
			const FVector Here=Feet();
			if (B && I%4==0) { DrawIn(Here,Radius*1.36f,435.f); }
			const FTargets Around=Nearby(Here,Radius+65.f);
			auto* Fx=UGloamFx::Get(this);
			for (int32 J=0; J<Count; ++J)
			{
				const float Yaw=I*24.f+J*(360.f/Count);
				const float Length=Radius*(.71f+.12f*FMath::Sin((I+J)*.43f));
				const FVector P=GloamKitLib::StopAtWall(Caster,Here,Here+FRotator(0.f,Yaw,0.f).Vector()*Length);
				if (Fx)
				{
					const FVector High=P+FVector(0,0,65.f+FMath::Cos(I*.45f)*21.f);
					Fx->Motes(EGloamMote::Star,High,(P-Here).GetSafeNormal2D(),3,45.f,.3f,1.2f,GloamReach::Crew(Calling).Tint);
					Fx->Beam(High,High+FVector(0,0,25),22.f,.17f,Skill.Hit.Element);
				}
				for (auto* Foe:Around)
				{
					if (!IsValid(Foe)||!Foe->IsUp()||FVector::DistSquared2D(P,Foe->GetActorLocation())>FMath::Square(143.f)) { continue; }
					const int32* Last=LastContact->Find(Foe);
					if (Last && I-*Last<3) { continue; }
					LastContact->Add(Foe,I);
					GloamKitLib::Strike(Caster,Foe,Skill.Blow(1.f,45.f));
				}
			}
			if (B && I+1==Total) { ReachRing(Here,Radius*1.13f,Skill.Blow(1.75f,275.f,true),true); }
		});
		return;
	}

	// Vortices travel, the maelstrom can be fixed, and the field can be tethered.
	const bool Follow=(Form==F::Field && A) || (Form==F::Maelstrom && !A);
	const FVector Centre=Follow || Form==F::Cyclone ? Skill.From : At;
	if (Form==F::Field && A) { Haste(.23f,Duration); }
	if (Form==F::Maelstrom)
	{
		if (A) { StillStorm=Duration; StormCentre=Centre; StormRadius=Radius; }
		if (B) { Haste(.4f,Duration); }
	}
	const auto Position=[this,Centre,Follow,Form,Skill,Way,A,B](float T)
	{
		if (Follow) { return Feet(); }
		float Dist=0.f;
		if (Form==F::Cyclone) { Dist=Skill.N.Range*(A ? 1.f-FMath::Abs(2.f*T-1.f) : T); }
		if (Form==F::Vortex && B) { Dist=Skill.N.Range*.56f*T; }
		return Dist>0.f ? GloamKitLib::StopAtWall(Caster,Centre,Centre+Way*Dist) : Centre;
	};
	const auto Beat=[this,Skill,Radius,Form,A,B](const FVector& P,int32 I,int32 Total)
	{
		const bool End=I+1==Total;
		const bool Pull=Form!=F::Field || B;
		const bool Finale=End && ((Form==F::Maelstrom && B) || (Form==F::Vortex && A));
		const float Push=Finale?720.f:Pull?-465.f:0.f;
		const FTargets Found=ReachRing(P,Radius,Skill.Blow(Finale?3.f:1.f,Push,Finale),Finale);
		if (Pull)
		{
			for (auto* Foe:Found)
			{
				if (!IsValid(Foe)||!Foe->IsUp()) { continue; }
				if (Form==F::Vortex && B) { Foe->ChillFor(1.7f); }
				if (Form==F::Field && B && End) { Foe->Root(1.5f); }
			}
		}
		if (End && B && Form==F::Cyclone)
		{
			for (int32 J=1; J<=4; ++J)
			{ Soon(J*.53f,[this,Skill,P,Radius](){ ReachRing(P,Radius,Skill.Blow(.74f,-250.f)); }); }
		}
	};
	ReachEffect(Skill,Centre,Radius,Duration,Position,Beat,FMath::RoundToInt(Duration/.52f)+1);
}


// The aim of a volley is live. Ground effects snapshot the target once unless the
// player selects the hunting path, which can follow a moving enemy across the field.
void UGloamVigilKit::ReachSeries(const FSkill& Skill)
{
	using F=GloamReach::EForm;
	const F Form=GloamReach::Technique(Skill.Spell).Form;
	const bool A=Skill.First(), B=Skill.Second();
	const FVector At=AimSpot(Skill,.14f);
	const FVector Way=(At-Skill.From).GetSafeNormal2D(UE_SMALL_NUMBER,Skill.Way);
	const FVector End=GloamKitLib::StopAtWall(Caster,Skill.From,Skill.From+Way*Skill.N.Range);
	const float Size=Skill.N.Radius;
	int32 Times=Skill.N.Count;
	float Gap=.27f;
	switch (Form)
	{
	case F::Volley: Gap=.145f; break;
	case F::Bolts: Gap=.13f; Times+=A?3:0; break;
	case F::Hunt: Gap=.28f; Times+=B?2:0; break;
	case F::Star: Gap=.175f; Times+=A?3:0; break;
	case F::Quake: Gap=.29f; Times+=B?2:0; break;
	case F::Rain: Gap=.32f; Times+=B?3:0; break;
	case F::Wake: Gap=.215f; break;
	case F::SweepRay: Gap=.082f; Times+=B?2:0; break;
	default: return;
	}
	if (Form==F::Wake && B) { Caster->TimedWard(.16f*Skill.Gift,4.5f); }
	if (Form==F::Star && B) { DrawIn(At,Size*1.68f,920.f); }
	const bool Back=A && (Form==F::Wake || Form==F::SweepRay);
	const int32 Span=Back ? Times*2 : Times;
	const auto Mark=MakeShared<TWeakObjectPtr<AGloamCreature>>();
	ReachTicks((Span-1)*Gap,Span,[this,Skill,Form,Times,A,B,At,End,Way,Size,Mark](int32 Beat,int32)
	{
		const bool Reverse=Beat>=Times;
		const int32 I=Reverse?Times*2-1-Beat:Beat;
		const float T=static_cast<float>(I)/FMath::Max(Times-1,1);
		if (Form==F::Volley || Form==F::Bolts)
		{
			FSkill Flight=Skill;
			Flight.Way=GloamKitLib::ShotAim(Caster,2280.f);
			const bool Seeking=Form==F::Volley && A;
			if (Seeking)
			{
				const FVector Here=Feet();
				Flight.Way=(ReachFocus(Here,Skill.N.Range,Here+Flight.Way*300.f)-Here).GetSafeNormal2D(UE_SMALL_NUMBER,Flight.Way);
			}
			const int32 Shots=Form==F::Volley ? (B && I%3==2?5:1) : (B?2:1);
			Bolts(Flight,Shots,Shots==2?7.f:13.f,2280.f,Seeking?1:0,false);
		}
		else if (Form==F::SweepRay)
		{
			const FVector Axis=Way.RotateAngleAxis((T-.5f)*(B?48.f:96.f),FVector::UpVector);
			const FVector Target=GloamKitLib::StopAtWall(Caster,Skill.From,Skill.From+Axis*Skill.N.Range);
			Across(Skill.From,Target,Size,Skill.Blow(Reverse?.65f:1.f));
		}
		else if (Form==F::Hunt)
		{
			const auto Found=Nearby(Feet(),Skill.N.Range);
			if (!A || !Mark->IsValid() || !Mark->Get()->IsUp() || !Caster->CanSee(Feet(),Mark->Get()) ||
				FVector::DistSquared2D(Feet(),Mark->Get()->GetActorLocation())>FMath::Square(Skill.N.Range))
			{
				*Mark=Found.IsEmpty()?nullptr:Found[A?0:I%Found.Num()];
			}
			const FVector Here=Mark->IsValid()?GloamKitLib::FeetOf(Mark->Get()):At;
			Ray(Here+FVector(240,-60,365),Here,Skill.Hit,17.f);
			const auto Targets=ReachRing(Here,Size,Skill.Blow(1.f,65.f));
			if (B)
			{
				for (auto* Foe:Targets) { if (IsValid(Foe)&&Foe->IsUp()) { Foe->Weaken(.2f,3.f); } }
			}
		}
		else if (Form==F::Star)
		{
			const bool Last=I+1==Times;
			const FVector Dir=Way.RotateAngleAxis(360.f*I/FMath::Max(1,Times-1),FVector::UpVector);
			const FVector Here=Last?At:GloamKitLib::StopAtWall(Caster,At,At+Dir*(Size*.76f));
			if (!Last) { Ray(At,Here,Skill.Hit); }
			ReachSpark(Skill,Here,Size*(Last?1.19f:.74f),Last?(B?3.f:1.5f):1.f);
			if (B && !Last) { DrawIn(At,Size*1.44f,440.f); }
		}
		else if (Form==F::Rain)
		{
			const FVector Here=A?ReachFocus(At,Size*1.8f,At):At;
			ReachSpark(Skill,Here,Size,1.f);
			if (B && (I==0 || I+1==Times))
			{
				for (auto* Foe:Nearby(Here,Size)) { Foe->Root(1.3f); Foe->ChillFor(2.7f); }
			}
		}
		else
		{
			const bool Quake=Form==F::Quake;
			const FVector Here=Quake && A?At:FMath::Lerp(Skill.From,End,.18f+.82f*T);
			const auto Hits=ReachRing(Here,Size,Skill.Blow(Reverse?.6f:1.f,Quake?146.f:208.f,Quake),I+1==Times);
			if (B && !Quake) { for (auto* Foe:Hits) { if (IsValid(Foe)&&Foe->IsUp()) { Foe->ChillFor(2.55f); } } }
			if (Quake) { if (auto* Fx=UGloamFx::Get(this)) { Fx->Scar(Here,Size,Skill.Hit.Element); } }
		}
	});
}
