// Thornkeeper and Stormrunner. Marks belong to the casting hand, never to a global actor.
#include "Hero/GloamVigilKit.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSpellCaster.h"
#include "World/GloamBookWatch.h"

bool UGloamVigilKit::Thornkeeper(const FSkill& Skill)
{
	using S = EGloamSpell;
	const FGloamSpellNumbers& N = Skill.N;
	switch (Skill.Spell)
	{
	case S::BriarArrow:
	{
		if (!Skill.bEcho) { ++Blows; }
		const bool bHarvest = Has(EGloamKeystone::GreenHarvest) && Blows % 3 == 0;
		Bolts(Skill, N.Count + (Skill.First() ? 2 : 0), 9.f, 2610.f, Skill.Rank >= 5 ? 1 : 0, Skill.Second(), bHarvest ? 2 : 0);
		return true;
	}
	case S::BramblePatch:
		Field(Skill, AimSpot(Skill), 0.5f, Skill.First());
		return true;
	case S::SeedBurst:
	{
		// Snapshot the chosen positions before an explosion can kill the next host.
		TArray<FVector> Places;
		for (AGloamCreature* Foe : Nearby(Skill.From, N.Range))
		{
			if (Seeds.Remove(Foe) > 0) { Places.Add(GloamKitLib::FeetOf(Foe)); }
		}
		const int32 Harvest = Places.Num();
		if (UGloamBookWatch* Book = UGloamBookWatch::Get(this)) { Book->ReachGoal(TEXT("SeedGather"), Harvest); }
		if (Harvest == 0) { Places.Add(AimSpot(Skill)); }
		auto Bloom = [this, Skill, Places, Harvest]()
		{
			if (Harvest > 0 && Has(EGloamKeystone::WildGraft))
			{
				Hero()->Heal(Hero()->GetMaxHealth() * 0.04f * Harvest);
				Caster->GainMana(7.f * Harvest);
			}
			FGloamHit Hit = Skill.Hit;
			for (const FVector& At : Places)
			{
				if (!Active()) { break; }
				Pulse(At, Skill.N.Radius, Hit);
				GloamKitLib::StrikeRound(Caster, At, Skill.N.Radius, Hit);
				if (UGloamFx* Fx = UGloamFx::Get(this))
				{
					Fx->Motes(EGloamMote::Spore, At, FVector::UpVector, 12, 240.f, 0.9f, 1.36f, GloamRules::Class(Calling).GaugeColour);
				}
				if (Skill.Second())
				{
					Soon(0.36f, [this, At, Hit, Radius = Skill.N.Radius]()
					{
						FGloamHit After = Hit;
						After.Amount *= 0.6f;
						Pulse(At, Radius, After);
						GloamKitLib::StrikeRound(Caster, At, Radius, After);
					});
				}
			}
		};
		if (Skill.First()) { Soon(0.5f, MoveTemp(Bloom)); }
		else { Bloom(); }
		return true;
	}
	case S::SporeFlight:
		if (Nearby(Skill.From, N.Range).IsEmpty()) { return false; }
		Volley(Skill, N.Count + (Skill.First() ? 3 : 0), 0.13f);
		return true;
	case S::Barkskin:
		Guard(Skill);
		return true;
	case S::RootKnot:
	{
		const int32 Lines = Skill.First() ? 2 : 1;
		for (int32 i = 0; i < Lines; ++i)
		{
			const FVector Way = Skill.Way.RotateAngleAxis((2 * i - Lines + 1) * 11.f, FVector::UpVector);
			const FVector To = GloamKitLib::StopAtWall(Caster, Skill.From, Skill.From + Way * N.Range);
			Ray(Skill.From, To, Skill.Hit, 18.f);
			GloamKitLib::SmashAlong(Caster, Skill.From, To, N.Radius);
			for (AGloamCreature* Foe : GloamKitLib::FoesOnLine(Caster, Skill.From, To, N.Radius))
			{
				const bool bRipened = Skill.Rank >= 10 && Seeds.Contains(Foe);
				GloamKitLib::Strike(Caster, Foe, Skill.Blow(bRipened ? 1.5f : 1.f, Skill.Second() ? -890.f : 0.f));
				if (IsValid(Foe) && Foe->IsUp())
				{
					Foe->Root(N.Seconds);
					Seed(Foe);
					Pulse(GloamKitLib::FeetOf(Foe), 88.f, Skill.Hit);
				}
			}
		}
		return true;
	}
	case S::WildOrchard:
		Field(Skill, AimSpot(Skill), 0.5f, Skill.First());
		return true;
	case S::CanopyFall:
	{
		const FVector Centre = AimSpot(Skill, 0.15f);
		DrawIn(Centre, N.Radius * 1.18f, 1160.f);
		const int32 Count = Skill.First() ? 3 : 1;
		for (int32 i = 0; i < Count; ++i)
		{
			const FVector Offset = Skill.Way.RotateAngleAxis(120.f * i, FVector::UpVector) * (N.Radius * 0.36f);
			const FVector At = Skill.First() ? GloamKitLib::StopAtWall(Caster, Centre, Centre + Offset) : Centre;
			const float Radius = N.Radius * (Skill.First() ? 0.74f : 1.f);
			const float Delay = N.Seconds + i * 0.18f;
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(At, Radius, Delay, Skill.Hit.Element); }
			Soon(Delay, [this, Skill, At, Radius]()
			{
				Pulse(At, Radius, Skill.Hit, true);
				GloamKitLib::Say(this, EGloamCue::RootCreak, At, 0.85f);
				GloamKitLib::SmashAround(Caster, At, Radius);
				int32 Ripe = 0;
				for (AGloamCreature* Foe : Nearby(At, Radius))
				{
					const bool bSeed = Seeds.Contains(Foe);
					FGloamHit Hit = Skill.Blow(bSeed ? 1.75f : 1.f);
					Hit.Origin = At;
					if (GloamKitLib::Strike(Caster, Foe, Hit) > 0.f && bSeed) { ++Ripe; }
					if (Skill.Rank >= 5 && IsValid(Foe) && Foe->IsUp()) { Foe->Root(2.f); }
				}
				if (Ripe > 0 && Skill.Second() && Active())
				{
					Caster->GainMana(8.f * FMath::Min(Ripe, 5) * Skill.Gift);
					Hero()->Heal(Hero()->GetMaxHealth() * 0.03f * FMath::Min(Ripe, 5) * Skill.Gift);
				}
				if (Skill.Rank >= 10)
				{
					Soon(0.43f, [this, Skill, At, Radius]()
					{
						Pulse(At, Radius, Skill.Hit);
						GloamKitLib::StrikeRound(Caster, At, Radius, Skill.Blow(0.5f));
					});
				}
			});
		}
		return true;
	}
	default: return false;
	}
}

bool UGloamVigilKit::Stormrunner(const FSkill& Skill)
{
	using S = EGloamSpell;
	const FGloamSpellNumbers& N = Skill.N;
	switch (Skill.Spell)
	{
	case S::ArcKnife:
	{
		if (!Skill.bEcho) { ++Combo; ComboLeft = 1.4f; }
		const bool bThird = Combo % 3 == 0;
		const FVector Way = GloamKitLib::MeleeAim(Caster, N.Range);
		const float Degrees = Skill.Second() ? 360.f :
			UGloamPowers4::Arc(Caster, GloamKitLib::ArcOf(Caster, Skill.Spell, Skill.First() ? 62.f : 114.f));
		FGloamHit Hit = Skill.Blow(1.f, UGloamPowers4::Push(Caster, 52.f));
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Arc(Skill.From, Way, N.Range, Degrees, 0.15f, Hit.Element); }
		const FTargets Victims = GloamKitLib::StrikeArc(Caster, Skill.From, Way, N.Range, Degrees, Hit);
		if (Victims.IsEmpty() || !Active()) { return true; }
		Caster->GainMana(-N.Mana * Victims.Num());
		if (Skill.Rank >= 10 && bThird && IsValid(Victims[0]))
		{
			const FVector From = GloamKitLib::FeetOf(Victims[0]);
			for (AGloamCreature* Other : Nearby(From, 460.f))
			{
				if (Other == Victims[0]) { continue; }
				Ray(From, Other->GetActorLocation(), Hit, 11.f);
				GloamKitLib::Strike(Caster, Other, Hit);
				break;
			}
		}
		return true;
	}
	case S::ForkedSky:
	{
		AGloamCreature* First = GloamKitLib::Quarry(Caster, N.Range, 145.f);
		if (!First) { return false; }
		ArcChain(Skill, First);
		return true;
	}
	case S::Cloudburst:
	{
		const FVector Mark = Skill.First() ? Skill.From : AimSpot(Skill);
		Pulse(Mark, N.Radius, Skill.Hit);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Splash, Mark + FVector(0, 0, 230), -FVector::UpVector, 26, 490.f, 0.9f, 1.2f);
		}
		for (AGloamCreature* Foe : GloamKitLib::StrikeRound(Caster, Mark, N.Radius, Skill.Hit))
		{
			if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
			if (Skill.Rank >= 5) { Foe->Weaken(0.22f, 4.f); }
			if (Skill.Second()) { Foe->Root(2.f); }
		}
		Soon(0.5f, [this, Skill, Mark]()
		{
			const FVector At = Skill.First() ? Feet() : Mark;
			FGloamHit Bolt = Skill.Hit;
			Bolt.Origin = At;
			if (!Skill.bElementLens) { Bolt.Element = EGloamElement::Volt; }
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Beam(At + FVector(0, 0, 670), At, 26.f, 0.18f, Bolt.Element); }
			Pulse(At, Skill.N.Radius, Bolt, true);
			GloamKitLib::Say(this, EGloamCue::ThunderStrike, At, 1.17f);
			for (AGloamCreature* Foe : Nearby(At, Skill.N.Radius))
			{
				if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
				FGloamHit Hit = Bolt;
				if (Skill.Rank >= 10 && Foe->IsJolted()) { Hit.Amount *= 2.f; }
				GloamKitLib::Strike(Caster, Foe, Hit);
			}
		});
		return true;
	}
	case S::FlashLine:
	{
		const FVector To = GloamKitLib::Footing(this, Skill.From, Skill.From + Skill.Way * N.Range);
		const float Length = static_cast<float>(FVector::Dist2D(To, Skill.From));
		if (Length < 18.f || !Hero()->Rush(Skill.Way, Length, N.Seconds, true)) { return false; }
		if (Skill.Rank >= 5) { SafeLeft = N.Seconds; }
		Across(Skill.From, To, N.Radius, Skill.Hit);
		if (Skill.First() || Skill.Second() || Skill.Rank >= 10)
		{
			Soon(N.Seconds, [this, Skill, To]()
			{
				if (Skill.First())
				{
					const FVector End = GloamKitLib::StopAtWall(Caster, To, To + Skill.Way * 310.f);
					Across(To, End, Skill.N.Radius * 1.45f, Skill.Blow(1.f, 330.f));
				}
				if (Skill.Second())
				{
					Pulse(Skill.From, 270.f, Skill.Hit, true);
					GloamKitLib::StrikeRound(Caster, Skill.From, 270.f, Skill.Hit);
				}
				if (Skill.Rank >= 10) { Across(To, Skill.From, Skill.N.Radius, Skill.Hit); }
			});
		}
		return true;
	}
	case S::StaticVeil:
		Guard(Skill);
		return true;
	case S::Thunderclap:
	{
		auto Clap = [this, Skill]()
		{
			const FVector At = Feet();
			Pulse(At, Skill.N.Radius, Skill.Hit, true);
			GloamKitLib::SmashAround(Caster, At, Skill.N.Radius);
			for (AGloamCreature* Foe : Nearby(At, Skill.N.Radius))
			{
				if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
				FGloamHit Hit = Skill.Blow(Foe->IsJolted() ? 1.6f : 1.f, Skill.First() ? -1030.f : 1180.f, true);
				Hit.Origin = At;
				GloamKitLib::Strike(Caster, Foe, Hit);
				if (Skill.First() && IsValid(Foe) && Foe->IsUp()) { Foe->Root(1.f); }
			}
		};
		Clap();
		if (Skill.Rank >= 10) { Haste(0.3f, 3.f); }
		if (Skill.Second()) { Soon(0.52f, MoveTemp(Clap)); }
		return true;
	}
	case S::BallLightning:
		if (Skill.Second())
		{
			for (const float Turn : { -17.f, 17.f })
			{
				FSkill Half = Skill;
				Half.Way = Skill.Way.RotateAngleAxis(Turn, FVector::UpVector);
				Half.N.Radius *= 0.74f;
				Field(Half, Skill.From, 0.5f);
			}
		}
		else { Field(Skill, Skill.From, 0.5f); }
		return true;
	case S::SkyBreak:
		if (Nearby(Skill.From, N.Range).IsEmpty()) { return false; }
		Volley(Skill, N.Count + (Skill.First() ? 4 : 0), Skill.First() ? 0.086f : 0.145f);
		return true;
	default: return false;
	}
}
