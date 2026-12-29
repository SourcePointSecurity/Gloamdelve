// Chained strikes and retargeting volleys. Each shot is credited to its own spell.
#include "Hero/GloamVigilKit.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSpellCaster.h"
#include "World/GloamBookWatch.h"

void UGloamVigilKit::ArcChain(const FSkill& Skill, AGloamCreature* First)
{
	// Pick the full chain before applying any blows, so even the last available foe
	// in a short chain receives the finishing critical.
	FTargets Chain;
	Chain.Add(First);
	while (Chain.Num() < FMath::Clamp(Skill.N.Count, 1, 18))
	{
		AGloamCreature* Next = nullptr;
		for (AGloamCreature* Other : Nearby(GloamKitLib::FeetOf(Chain.Last()), Skill.N.Radius))
		{
			if (!Chain.Contains(Other)) { Next = Other; break; }
		}
		if (!Next) { break; }
		Chain.Add(Next);
	}

	FVector Start = Skill.From;
	if (UGloamBookWatch* Book = UGloamBookWatch::Get(this)) { Book->ReachGoal(TEXT("ForkedRoad"), Chain.Num()); }
	for (int32 i = 0; i < Chain.Num() && Active(); ++i)
	{
		AGloamCreature* Victim = Chain[i];
		if (!IsValid(Victim) || !Victim->IsUp()) { continue; }
		const FVector Stop = GloamKitLib::FeetOf(Victim);
		FGloamHit Bolt = Skill.Hit;
		Bolt.Origin = Start;
		Ray(Start, Stop, Bolt, 13.f);
		GloamKitLib::Strike(Caster, Victim, Bolt, Skill.Rank >= 10 && i + 1 == Chain.Num());
		if (Skill.First() && IsValid(Victim) && Victim->IsUp()) { Victim->Weaken(0.22f, 3.f); }
		Start = Stop;
	}
	if (Skill.Second() && Active() && IsValid(First) && First->IsUp())
	{
		// Travel back along the unbroken chain. Avoid drawing a line through a corner.
		const TWeakObjectPtr<AGloamCreature> ReturnTo(First);
		const FVector Last = Chain.Num() > 1 ? GloamKitLib::FeetOf(Chain[1]) : Skill.From;
		Soon(0.18f, [this, Skill, ReturnTo, Last]()
		{
			AGloamCreature* Target = ReturnTo.Get();
			if (!Target || !Target->IsUp() || !Caster->CanSee(Last, Target)) { return; }
			const FGloamHit ReturnHit = Skill.Blow(2.f);
			Ray(Last, Target->GetActorLocation(), ReturnHit, 18.f);
			GloamKitLib::Strike(Caster, Target, ReturnHit);
		});
	}
}

void UGloamVigilKit::Volley(const FSkill& Skill, int32 Count, float Interval)
{
	using S = EGloamSpell;
	struct FFlight
	{
		TWeakObjectPtr<AGloamCreature> Target;
		FVector Centre;
		int32 Streak = 0;
	};
	const TSharedRef<FFlight> Flight = MakeShared<FFlight>();
	const bool bStorm = Skill.Spell == S::DrowningSky;
	Flight->Centre = bStorm && !Skill.Second() ? AimSpot(Skill) : Skill.From;
	Flight->Target = GloamKitLib::Quarry(Caster, Skill.N.Range, 130.f);
	const int32 Shots = FMath::Clamp(Count, 1, 24);
	const int32 Total = bStorm && Skill.First() ? 1 : Shots;
	if (bStorm) { Pulse(Flight->Centre, Skill.N.Radius, Skill.Hit); }

	for (int32 i = 0; i < Total; ++i)
	{
		auto Shot = [this, Skill, Flight, i, Total, Shots, bStorm]()
		{
			const bool bLast = i + 1 == Total;
			const bool bFinish = bLast && Skill.Rank >= 10;
			const FVector Origin = bStorm && !Skill.Second() ? Flight->Centre : Feet();
			const FTargets Found = Nearby(Origin, bStorm ? Skill.N.Radius : Skill.N.Range);
			AGloamCreature* Chosen = nullptr;
			if (!Found.IsEmpty())
			{
				const bool bFixed = Skill.Spell == S::SkyBreak && Skill.Second();
				if (!bStorm && (i == 0 || bFixed) && Found.Contains(Flight->Target.Get()))
				{
					Chosen = Flight->Target.Get();
				}
				else
				{
					const int32 Last = Found.IndexOfByKey(Flight->Target.Get());
					Chosen = bStorm || Last == INDEX_NONE ? Found[0] : Found[(Last + 1) % Found.Num()];
				}
			}
			if (!Chosen && !bStorm) { return; }
			Flight->Streak = Chosen && Flight->Target.Get() == Chosen && i > 0 ? Flight->Streak + 1 : 0;
			Flight->Target = Chosen;

			const FVector At = Chosen && !(bStorm && Skill.First()) ? GloamKitLib::FeetOf(Chosen) : Origin;
			FGloamHit Hit = Skill.Hit;
			if (Skill.Spell == S::SporeFlight)
			{
				if (Skill.Second() && !Skill.bElementLens)
				{
					Hit.Element = EGloamElement::Ember;
				}
				Ray(Origin, At, Hit, 5.f);
				if (UGloamFx* Fx = UGloamFx::Get(this))
				{
					Fx->Motes(EGloamMote::Spore, At, FVector::UpVector, 9, 185.f, 0.82f, 1.f, GloamRules::Class(Calling).GaugeColour);
				}
				GloamKitLib::Strike(Caster, Chosen, Hit);
				Seed(Chosen);
				if (Skill.Rank >= 10 && IsValid(Chosen) && Chosen->IsUp()) { Chosen->Root(1.f); }
				return;
			}

			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Beam(At + FVector(0, 0, 720), At, bStorm ? 55.f : 21.f, 0.16f, Hit.Element);
				if (bStorm) { Fx->Motes(EGloamMote::Splash, At, FVector::UpVector, 15, 320.f, 1.1f, 1.1f); }
			}
			if (bStorm)
			{
				Hit.Amount *= Skill.First() ? static_cast<float>(Shots + (bFinish ? 1 : 0)) : (bFinish ? 2.f : 1.f);
				Hit.bStagger = true;
				Hit.PushSpeed = bFinish || Skill.Second() ? -640.f : 0.f;
				const float Radius = Skill.N.Radius * (Skill.First() ? 1.f : 0.51f);
				Pulse(At, Radius, Hit, bLast);
				GloamKitLib::StrikeRound(Caster, At, Radius, Hit);
			}
			else
			{
				if (Skill.Second()) { Hit.Amount *= 1.f + 0.08f * Flight->Streak; }
				if (bFinish)
				{
					Hit.Amount *= 2.f;
					Pulse(At, 255.f, Hit, true);
					GloamKitLib::StrikeRound(Caster, At, 255.f, Hit);
				}
				else { GloamKitLib::Strike(Caster, Chosen, Hit); }
			}
			if (bLast) { GloamKitLib::Say(this, EGloamCue::ThunderStrike, At, 0.92f); }
		};
		if (i == 0) { Shot(); }
		else { Soon(Interval * i, MoveTemp(Shot)); }
	}
}
