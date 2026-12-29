// Tidecaller and Ashsmith. All three paths of each spell use the same tuned numbers.
#include "Hero/GloamVigilKit.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSpellCaster.h"
#include "World/GloamBookWatch.h"

bool UGloamVigilKit::Tidecaller(const FSkill& Skill)
{
	using S = EGloamSpell;
	const FGloamSpellNumbers& N = Skill.N;
	switch (Skill.Spell)
	{
	case S::SaltNeedle:
		Bolts(Skill, N.Count + (Skill.Second() ? 2 : 0), 8.f, 2200.f, Skill.Rank >= 5 ? 1 : 0, Skill.First());
		return true;
	case S::BoreWave:
	{
		const int32 Runs = Skill.Second() ? 2 : 1;
		for (int32 i = 0; i < Runs; ++i)
		{
			const FVector Way = Skill.Way.RotateAngleAxis((2 * i - Runs + 1) * 13.f, FVector::UpVector);
			const FVector To = GloamKitLib::StopAtWall(Caster, Skill.From, Skill.From + Way * N.Range);
			Across(Skill.From, To, N.Radius, Skill.Blow(1.f, Skill.First() ? -890.f : 770.f));
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				for (int32 j = 1; j <= 4; ++j)
				{
					Fx->Motes(EGloamMote::Splash, FMath::Lerp(Skill.From, To, j * 0.25f), Way + FVector::UpVector, 8, 260.f, 0.75f, 1.25f);
				}
			}
			if (Skill.Rank >= 10)
			{
				Soon(0.42f, [this, Skill, To]()
				{
					Across(To, Skill.From, Skill.N.Radius, Skill.Blow(0.62f, -810.f));
					GloamKitLib::Say(this, EGloamCue::WaterDrain, To);
				});
			}
		}
		return true;
	}
	case S::SoundingBell:
	{
		auto Toll = [this, Skill](const FVector& At, float Part)
		{
			FGloamHit Hit = Skill.Blow(Part, 100.f, true);
			Hit.Origin = At;
			Pulse(At, Skill.N.Radius, Hit, true);
			GloamKitLib::SmashAround(Caster, At, Skill.N.Radius);
			for (AGloamCreature* Foe : Nearby(At, Skill.N.Radius))
			{
				if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
				FGloamHit One = Hit;
				if (Foe->IsChilled()) { One.Amount *= 2.f; }
				GloamKitLib::Strike(Caster, Foe, One);
				if (Skill.Rank >= 5 && IsValid(Foe) && Foe->IsUp())
				{
					FGloamHit Jolt;
					Jolt.Element = EGloamElement::Volt;
					Jolt.Origin = At;
					Foe->TakeHit(Jolt, Hero());
				}
			}
		};
		const FVector Mark = AimSpot(Skill);
		Toll(Mark, 1.f);
		if (Skill.First()) { Toll(Skill.From, 1.f); }
		if (Skill.Rank >= 10)
		{
			Soon(0.48f, [this, Skill, Mark, Toll]()
			{
				GloamKitLib::Say(this, EGloamCue::Bell, Mark, 1.14f);
				Toll(Mark, 0.5f);
				if (Skill.First()) { Toll(Skill.From, 0.5f); }
			});
		}
		return true;
	}
	case S::Undertow:
		Field(Skill, AimSpot(Skill), 1.f);
		return true;
	case S::FoamMantle:
		Guard(Skill);
		return true;
	case S::RimeLattice:
	{
		auto Freeze = [this, Skill](const FVector& At)
		{
			const float Duration = Skill.N.Seconds * (Skill.Second() ? 2.f : 1.f);
			Pulse(At, Skill.N.Radius, Skill.Hit, true);
			for (AGloamCreature* Foe : GloamKitLib::StrikeRound(Caster, At, Skill.N.Radius, Skill.Hit))
			{
				if (IsValid(Foe) && Foe->IsUp()) { Foe->Root(Duration); }
			}
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				for (int32 i = 0; i < 10; ++i)
				{
					const FVector Base = At + Skill.Way.RotateAngleAxis(i * 36.f, FVector::UpVector) * (Skill.N.Radius * 0.88f);
					Fx->Beam(Base, Base + FVector(0, 0, 132), 16.f, Duration, Skill.Hit.Element);
				}
			}
			if (Skill.Rank >= 10)
			{
				Soon(Duration, [this, Skill, At]()
				{
					Pulse(At, Skill.N.Radius, Skill.Hit, true);
					GloamKitLib::StrikeRound(Caster, At, Skill.N.Radius, Skill.Blow(1.f, 380.f));
					GloamKitLib::Say(this, EGloamCue::CrustCrack, At);
				});
			}
		};
		Freeze(AimSpot(Skill));
		if (Skill.First()) { Freeze(Skill.From); }
		return true;
	}
	case S::Moonwell:
		Field(Skill, AimSpot(Skill), Skill.Second() ? 0.3f : 0.6f, Skill.First());
		return true;
	case S::DrowningSky:
		Volley(Skill, N.Count, 0.24f);
		return true;
	default: return false;
	}
}

bool UGloamVigilKit::Ashsmith(const FSkill& Skill)
{
	using S = EGloamSpell;
	const FGloamSpellNumbers& N = Skill.N;
	switch (Skill.Spell)
	{
	case S::ForgeBlow:
	{
		if (!Skill.bEcho) { ++Combo; ++Blows; ComboLeft = 1.75f; }
		const bool bThird = Combo % 3 == 0;
		const bool bSlam = Has(EGloamKeystone::HammerSong) && Blows % 4 == 0;
		const FVector Way = GloamKitLib::MeleeAim(Caster, N.Range);
		const float Degrees = Skill.Second() || bSlam ? 360.f : UGloamPowers4::Arc(Caster, GloamKitLib::ArcOf(Caster, Skill.Spell, 128.f));
		auto Swing = [this, Skill, Way, Degrees, bThird, bSlam](bool bFollow)
		{
			const FVector At = Feet();
			const float Reach = Skill.N.Range * (bSlam ? 1.52f : 1.f);
			FGloamHit Hit = Skill.Blow(bSlam ? 2.f : 1.f, UGloamPowers4::Push(Caster, bSlam ? 450.f : 90.f), bSlam);
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Arc(At, Way, Reach, Degrees, 0.22f, Hit.Element); }
			if (bSlam) { Pulse(At, Reach, Hit, true); }
			const FTargets HitList = GloamKitLib::StrikeArc(Caster, At, Way, Reach, Degrees, Hit);
			if (!HitList.IsEmpty() && Active())
			{
				Caster->GainMana(-Skill.N.Mana * HitList.Num());
				if (bThird && !bFollow && !Skill.bEcho && Skill.Rank >= 10) { Hero()->Heal(0.05f * Hero()->GetMaxHealth()); }
				GloamKitLib::Say(this, EGloamCue::MaulHit, At, bThird ? 0.83f : 1.f);
			}
		};
		Swing(false);
		if (Skill.First()) { Soon(0.18f, [Swing]() { Swing(true); }); }
		return true;
	}
	case S::Crucible:
		Field(Skill, AimSpot(Skill), 0.5f, Skill.First());
		return true;
	case S::CinderFan:
		Bolts(Skill, N.Count, Skill.Second() ? 5.f : 11.f, 1730.f, Skill.Rank >= 10 ? 1 : 0, Skill.First());
		return true;
	case S::AnvilDrop:
	{
		const FVector Mark = Skill.First() ? Skill.From : AimSpot(Skill, N.Seconds * 0.55f);
		const FVector Aside = FVector::CrossProduct(FVector::UpVector, Skill.Way) * (N.Radius * 0.58f);
		auto Fall = [this, Skill](const FVector& At)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(At, Skill.N.Radius, Skill.N.Seconds, Skill.Hit.Element); }
			Soon(Skill.N.Seconds, [this, Skill, At]()
			{
				const float Radius = Skill.N.Radius;
				if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Beam(At + FVector(0, 0, 480), At, 90.f, 0.12f, Skill.Hit.Element); }
				Pulse(At, Radius, Skill.Hit, true);
				GloamKitLib::Say(this, EGloamCue::MaulHit, At, 0.72f);
				GloamKitLib::SmashAround(Caster, At, Radius);
				bool bHit = false;
				for (AGloamCreature* Foe : Nearby(At, Radius))
				{
					if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
					FGloamHit Hit = Skill.Blow(Foe->IsScorched() ? 1.5f : 1.f, 300.f, true);
					Hit.Origin = At;
					const bool bCentre = FVector::Dist2D(At, Foe->GetActorLocation()) <= Radius * 0.35f + GloamKitLib::RadiusOf(Foe);
					bHit |= GloamKitLib::Strike(Caster, Foe, Hit, Skill.Rank >= 10 && bCentre) > 0.f;
				}
				if (bHit && Skill.First() && Active()) { Hero()->Heal(Hero()->GetMaxHealth() * 0.08f * Skill.Gift); }
			});
		};
		if (Skill.Second())
		{
			Fall(GloamKitLib::StopAtWall(Caster, Mark, Mark + Aside));
			Fall(GloamKitLib::StopAtWall(Caster, Mark, Mark - Aside));
		}
		else { Fall(Mark); }
		return true;
	}
	case S::IronApron:
		Guard(Skill);
		return true;
	case S::Quench:
	{
		auto Douse = [this, Skill](bool bFirst)
		{
			const FVector At = Feet();
			Pulse(At, Skill.N.Radius, Skill.Hit, true);
			GloamKitLib::SmashAround(Caster, At, Skill.N.Radius);
			int32 Quenched = 0;
			for (AGloamCreature* Foe : Nearby(At, Skill.N.Radius))
			{
				if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
				const bool bHot = Foe->IsScorched();
				if (bHot) { ++Quenched; }
				FGloamHit Hit = Skill.Blow(bHot ? 2.f : 1.f, Skill.Second() && bHot ? -880.f : 0.f);
				Hit.Origin = At;
				GloamKitLib::Strike(Caster, Foe, Hit);
				if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
				if (Skill.Rank >= 5) { Foe->Weaken(0.25f, 4.f); }
				if (Skill.Second() && bHot) { Foe->Root(3.f); }
			}
			if (bFirst && Quenched > 0 && Active())
			{
				Caster->GainMana(Quenched * 5.f * Skill.Gift);
				if (UGloamBookWatch* Book = UGloamBookWatch::Get(this)) { Book->ReachGoal(TEXT("SteamRoom"), Quenched); }
				if (Skill.Rank >= 10) { Hero()->Heal(Hero()->GetMaxHealth() * 0.03f * FMath::Min(5, Quenched) * Skill.Gift); }
			}
		};
		Douse(true);
		if (Skill.First()) { Soon(0.5f, [Douse]() { Douse(false); }); }
		return true;
	}
	case S::FurnaceMarch:
		Haste(Skill.Second() ? 0.55f : 0.25f, N.Seconds);
		Field(Skill, Skill.From, 0.5f, true);
		return true;
	case S::WhiteHeat:
	{
		if (Skill.Rank >= 5) { DrawIn(Skill.From, N.Radius * 1.22f, 1150.f); }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(Skill.From, N.Radius, N.Seconds, Skill.Hit.Element); }
		const int32 Count = Skill.Second() ? 4 : 1;
		for (int32 i = 0; i < Count; ++i)
		{
			Soon(N.Seconds + i * 0.24f, [this, Skill, i, Count]()
			{
				const FVector At = Feet();
				Pulse(At, Skill.N.Radius, Skill.Hit, i == 0);
				GloamKitLib::StrikeRound(Caster, At, Skill.N.Radius, Skill.Hit);
				if (i == 0) { GloamKitLib::Say(this, EGloamCue::BlastSmall, At, 0.68f); }
				if (Skill.First() && FVector::Dist2D(At, Skill.From) > 100.f)
				{
					Pulse(Skill.From, Skill.N.Radius, Skill.Hit, true);
					GloamKitLib::StrikeRound(Caster, Skill.From, Skill.N.Radius, Skill.Hit);
				}
				if (Skill.Rank >= 10 && i + 1 == Count && Active())
				{
					FSkill Scorch = Skill;
					Scorch.N.Seconds = 3.f;
					Scorch.Hit.Amount *= 0.085f * Count;
					Field(Scorch, At, 0.5f);
				}
			});
		}
		return true;
	}
	default: return false;
	}
}
