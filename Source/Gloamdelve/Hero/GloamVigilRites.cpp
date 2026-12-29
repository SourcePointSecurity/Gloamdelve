// Gravebinder. Rites reserve their souls at cast time. Later kills belong to the next rite.
#include "Hero/GloamVigilKit.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSpellCaster.h"
#include "World/GloamBookWatch.h"

bool UGloamVigilKit::Gravebinder(const FSkill& Skill)
{
	using S = EGloamSpell;
	const FGloamSpellNumbers& N = Skill.N;
	auto SpendSouls = [this, &Skill]()
	{
		if (Skill.bEcho) { return 1.f; }
		const int32 Offering = Souls;
		Souls = Skill.Spell == S::LastRites && Skill.Second() ? (Offering + 1) / 2 : 0;
		if (UGloamBookWatch* Book = UGloamBookWatch::Get(this)) { Book->ReachGoal(TEXT("SoulOffering"), Offering - Souls); }
		if (Offering - Souls >= 3 && Has(EGloamKeystone::Pallbearer))
		{
			Hero()->Heal(Hero()->GetMaxHealth() * 0.12f);
			FGloamHit Cold = Skill.Blow(0.24f, 135.f);
			Cold.Element = EGloamElement::Brine;
			Pulse(Skill.From, 405.f, Cold);
			GloamKitLib::StrikeRound(Caster, Skill.From, 405.f, Cold);
		}
		return 1.f + Offering * (Has(EGloamKeystone::LongVigil) ? 0.15f : 0.1f);
	};
	switch (Skill.Spell)
	{
	case S::SoulThread:
	{
		const int32 Rays = FMath::Clamp(1 + N.Count + (Skill.Second() ? 1 : 0), 1, 12);
		const float Spread = UGloamPowers4::Spread(Caster, 6.f);
		const FVector Aim = GloamKitLib::ShotAim(Caster, 16000.f);
		FGloamBarbPlan Shape;
		Shape.Width = N.Radius;
		Shape.Hit = Skill.Hit;
		Shape.Hit.PushSpeed = 25.f;
		Shape.Pierce = Skill.Rank >= 5 ? 1 : 0;
		UGloamPowers4::DressBolt(Caster, Shape);
		for (int32 i = 0; i < Rays; ++i)
		{
			const float Turn = (i - 0.5f * (Rays - 1)) * Spread;
			const FVector Way = Aim.RotateAngleAxis(Turn, FVector::UpVector);
			FVector To = GloamKitLib::StopAtWall(Caster, Skill.From, Skill.From + Way * N.Range);
			int32 Landed = 0;
			for (AGloamCreature* Foe : GloamKitLib::FoesOnLine(Caster, Skill.From, To, Shape.Width))
			{
				if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
				const FVector At = GloamKitLib::FeetOf(Foe);
				if (GloamKitLib::Strike(Caster, Foe, Shape.Hit) > 0.f) { Caster->GainMana(-N.Mana); }
				if (!Skill.First() && ++Landed > Shape.Pierce) { To = At; break; }
			}
			GloamKitLib::SmashAlong(Caster, Skill.From, To, Shape.Width);
			Ray(Skill.From, To, Shape.Hit, 9.f * Shape.Size);
			if (Shape.bReturns)
			{
				Soon(0.16f, [this, Skill, To, Width = Shape.Width, Hit = Shape.Hit]()
				{
					const FTargets Return = Across(To, Skill.From, Width, Hit);
					Caster->GainMana(-Skill.N.Mana * Return.Num());
				});
			}
		}
		return true;
	}
	case S::WakeFlame:
	{
		auto Kindle = [this, Skill](const FVector& At)
		{
			FGloamHit Fire = Skill.Hit;
			Fire.Origin = At;
			Pulse(At, Skill.N.Radius, Fire, true);
			GloamKitLib::SmashAround(Caster, At, Skill.N.Radius);
			for (AGloamCreature* Foe : Nearby(At, Skill.N.Radius))
			{
				if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
				const bool bRepeat = Foe->IsScorched();
				GloamKitLib::Strike(Caster, Foe, Fire);
				if (!IsValid(Foe) || !Foe->IsUp())
				{
					if (Skill.Rank >= 10) { Bind(1); }
				}
				else if (bRepeat)
				{
					const TWeakObjectPtr<AGloamCreature> Host(Foe);
					Soon(0.23f, [this, Skill, Fire, Host]()
					{
						AGloamCreature* Target = Host.Get();
						if (!Target || !Target->IsUp()) { return; }
						Pulse(GloamKitLib::FeetOf(Target), 98.f, Fire);
						GloamKitLib::Strike(Caster, Target, Fire);
						if (Skill.Rank >= 10 && (!IsValid(Target) || !Target->IsUp())) { Bind(1); }
					});
				}
			}
		};
		const FVector At = AimSpot(Skill);
		if (Skill.Second())
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(At, N.Radius, 0.5f, Skill.Hit.Element); }
			Soon(0.5f, [At, Kindle]() { Kindle(At); });
		}
		else
		{
			Kindle(At);
			if (Skill.First()) { Kindle(Skill.From); }
		}
		return true;
	}
	case S::BoneChime:
	{
		auto Chime = [this, Skill](const FVector& At, float Part)
		{
			const FGloamHit Hit = Skill.Blow(Part, 110.f, true);
			Pulse(At, Skill.N.Radius, Hit, true);
			const FTargets Affected = GloamKitLib::StrikeRound(Caster, At, Skill.N.Radius, Hit);
			if (!Affected.IsEmpty()) { Bind(Skill.Rank >= 10 ? 2 : 1); }
			if (Skill.Rank >= 5)
			{
				for (AGloamCreature* Foe : Affected)
				{
					if (IsValid(Foe) && Foe->IsUp()) { Foe->Weaken(0.2f, 4.f); }
				}
			}
		};
		const FVector At = Skill.First() ? GloamKitLib::StopAtWall(Caster, Skill.From, Caster->PickGround(880.f, 0.f)) : Skill.From;
		Chime(At, 1.f);
		if (Skill.Second())
		{
			Soon(0.68f, [this, Chime]()
			{
				GloamKitLib::Say(this, EGloamCue::Bell, Feet(), 0.79f);
				Chime(Feet(), 0.65f);
			});
		}
		return true;
	}
	case S::PaleRiders:
		Bolts(Skill, N.Count + (Skill.Second() ? 2 : 0), 9.f, 1600.f, 128, Skill.First());
		return true;
	case S::Shroud:
		Guard(Skill);
		return true;
	case S::MourningPool:
		Field(Skill, AimSpot(Skill), 0.5f, Skill.First());
		return true;
	case S::LastRites:
	{
		FTargets Candidates = Nearby(Skill.From, N.Range);
		if (Candidates.IsEmpty()) { return false; }
		const FVector Mark = AimSpot(Skill);
		const float PickRadius = FMath::Max(N.Radius, 420.f);
		Candidates.Sort([&Mark, PickRadius](const AGloamCreature& A, const AGloamCreature& B)
		{
			const double Da = FVector::Dist2D(Mark, A.GetActorLocation());
			const double Db = FVector::Dist2D(Mark, B.GetActorLocation());
			if ((Da <= PickRadius) != (Db <= PickRadius)) { return Da <= PickRadius; }
			if (A.GetHealth() == B.GetHealth()) { return Da < Db; }
			return A.GetHealth() < B.GetHealth();
		});
		const float Power = SpendSouls();
		int32 Strikes = 0;
		for (AGloamCreature* Victim : Candidates)
		{
			if (!Active() || Strikes >= (Skill.First() ? 2 : 1)) { break; }
			if (!IsValid(Victim) || !Victim->IsUp()) { continue; }
			++Strikes;
			const FVector At = GloamKitLib::FeetOf(Victim);
			const FGloamHit Bolt = Skill.Blow(Power * (Victim->HealthFraction() < 0.5f ? 1.6f : 1.f));
			Ray(Skill.From, At, Bolt, 22.f);
			Pulse(At, N.Radius, Bolt, true);
			GloamKitLib::Strike(Caster, Victim, Bolt);
			if (Skill.Rank >= 10 && (!IsValid(Victim) || !Victim->IsUp())) { Bind(2); }
			if (Skill.Rank >= 5)
			{
				FGloamHit Shock;
				Shock.Origin = At;
				Shock.Element = EGloamElement::Volt;
				for (AGloamCreature* Near : Nearby(At, N.Radius))
				{
					if (Near != Victim) { Near->TakeHit(Shock, Hero()); }
				}
			}
		}
		return true;
	}
	case S::FuneralPyre:
	{
		const float Power = SpendSouls();
		const FVector Mark = Skill.First() ? Skill.From : AimSpot(Skill);
		DrawIn(Mark, N.Radius * 1.23f, 1050.f);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(Mark, N.Radius, N.Seconds, Skill.Hit.Element); }
		auto Erupt = [this, Skill, Mark, Power](float Part, bool bFirst)
		{
			const FVector At = Skill.First() ? Feet() : Mark;
			const FGloamHit Hit = Skill.Blow(Power * Part, -350.f);
			Pulse(At, Skill.N.Radius, Hit, bFirst);
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Motes(EGloamMote::Ash, At, FVector::UpVector, 32, 430.f, 1.2f, 1.4f, GloamRules::Class(Calling).GaugeColour);
				Fx->Beam(At, At + FVector(0, 0, 480), 95.f, 0.36f, Hit.Element);
			}
			const FTargets Fallen = GloamKitLib::StrikeRound(Caster, At, Skill.N.Radius, Hit);
			if (bFirst && Skill.Rank >= 10) { Bind(FMath::Min(Fallen.Num(), 3)); }
			if (bFirst) { GloamKitLib::Say(this, EGloamCue::FurnaceLight, At, 0.72f); }
		};
		Soon(N.Seconds, [Erupt]() { Erupt(1.f, true); });
		if (Skill.Rank >= 5) { Soon(N.Seconds + 0.46f, [Erupt]() { Erupt(0.5f, false); }); }
		if (Skill.Second()) { Soon(N.Seconds + 1.f, [Erupt]() { Erupt(0.65f, false); }); }
		return true;
	}
	default: return false;
	}
}
