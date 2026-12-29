// Pure timing exercises also run from Tools/pack_lab.py. Use the actor tour
// alongside these tests to catch asset, collision and rendering regressions.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Foes/GloamFoeTools.h"
#include "Foes/GloamGatekeepers.h"
#include "Foes/GloamImpactBudget.h"
#include "Foes/GloamOuterFoes.h"
#include "GloamRules.h"

namespace GloamSeaCombat
{
	using namespace GloamOuterFoes;

	struct FCounters
	{
		int32 Attacks = 0;
		int32 Rallies = 0;
		int32 Openings = 0;
		int32 Stops = 0;
		int32 Marks = 0;
	};

	// Use changing ranges, including every attack's overlap distance. Retry
	// plans without committing to simulate a stalled token or obscured line
	// of sight. Wind-up consumes the alternation, striking starts the clocks.
	const TCHAR* Exercise(EGloamFoeKind Kind, int32 Frames, FCounters& Totals)
	{
		const int32 First = BaleenFlight + (GloamIndex(Kind) - GloamIndex(EGloamFoeKind::BonePilot)) * 2;
		if (!IsSeaFoe(Kind) || !IsSeaAttack(First + 1)) { return TEXT("Unknown attack pair"); }
		constexpr float Range[] = {110.f, 110.f, 380.f, 380.f, 510.f, 510.f, 805.f, 1230.f};
		bool bSecond = false;
		int32 Chosen[2] = {};
		int32 Support = 0;
		float RallyLeft = 0.f;
		float Opening = 0.f;
		const float Dt = 1.f / Frames;
		auto Tick = [&](float Span)
		{
			// Rest starts only after recovery. Round up to complete frames as the mind does.
			for (float Time = 0.f; Time < Span; Time += Dt)
			{
				RallyLeft = FMath::Max(0.f, RallyLeft - Dt);
				Opening = FMath::Max(0.f, Opening - Dt);
			}
		};
		for (int32 Pass = 0; Pass < 4; ++Pass)
		{
			for (float Distance : Range)
			{
				const bool bReady = RallyLeft <= 0.f;
				if (Pick(Kind, Distance, false, bSecond, bReady).Id != Wait) { return TEXT("Ignored a wall"); }
				const FPlan Plan = Pick(Kind, Distance, true, bSecond, bReady);
				const FPlan Again = Pick(Kind, Distance, true, bSecond, bReady);
				if (Plan.Id != Again.Id || Plan.Warning != Again.Warning || Plan.Range != Again.Range) { return TEXT("Replanning consumed state"); }
				if (Plan.Id == Wait)
				{
					if (Distance <= 380.f) { return TEXT("Stalled in contact range"); }
					Tick(0.15f);
					++Totals.Stops;
					continue;
				}
				if (Distance > 1200.f || Plan.Id < First || Plan.Id > First + 1) { return TEXT("Wrong attack or out of range"); }
				const FPattern* Form = Pattern(Plan.Id);
				if (!Form || Form->Plan.Id != Plan.Id || Form->Share <= 0.f || Form->Element >= EGloamElement::Count
					|| Form->Cue >= EGloamCue::Count || Plan.Span <= 0.f || Plan.Rest <= 0.f) { return TEXT("Invalid committed plan"); }
				const bool bFan = Form->Shape == EMark::Fan;
				const bool bFork = Form->Shape == EMark::Fork;
				const bool bLine = bFork || Form->Shape == EMark::Rush || Form->Shape == EMark::Line;
				if (bFork && (Form->Shots < 2 || Form->Shots > 3)) { return TEXT("More lanes than warning slots"); }
				if (bFan && (Form->Shots < 2 || Form->Speed < 1.f || Form->Spread <= 0.f || Plan.Range > 975.f)) { return TEXT("Invalid projectile flight"); }
				if ((Form->Follow == EFollow::Return && !bFan) || (Form->Follow == EFollow::Pool && (bLine || bFan))) { return TEXT("Unreachable follow-up"); }
				const float Exit = bLine ? GloamFair::OutOfLine(Plan.Radius) : GloamFair::OutOfCircle(Plan.Radius);
				if (Plan.Warning < GloamFair::Needs(Exit)) { return TEXT("Too little time to step out"); }
				if (RallyCooldown(*Form) > 0.f && !bReady) { return TEXT("Used a rally on cooldown"); }
				if (Opening > 0.f) { return TEXT("Chained a new attack while exposed"); }
				bSecond = !bSecond;
				++Chosen[Plan.Id - First];
				++Totals.Attacks;
				Totals.Marks += (bFan || bFork) ? Form->Shots : (Form->Shape == EMark::Arch ? 3
					: (Form->Shape == EMark::Pair || Form->Shape == EMark::Pinch ? 2 : 1));
				Tick(Plan.Warning);
				if (RallyCooldown(*Form) > 0.f)
				{
					RallyLeft = RallyCooldown(*Form);
					++Support;
					++Totals.Rallies;
				}
				Opening = ExposedSeconds(*Form);
				if (Opening > 0.f)
				{
					if (bFan || Opening < Plan.Span + 0.5f) { return TEXT("Cannot punish the opening"); }
					++Totals.Openings;
				}
				Tick(Plan.Span);
				Tick(RecoverySeconds(*Form));
				Tick(Plan.Rest);
			}
		}
		if (Chosen[0] < 2 || Chosen[1] < 2) { return TEXT("Did not repeat both attacks"); }
		if ((RallyCooldown(*Pattern(First)) > 0.f || RallyCooldown(*Pattern(First + 1)) > 0.f) && Support < 2)
		{
			return TEXT("Support did not come back after cooldown");
		}
		return nullptr;
	}

	// Check the actual per-species numbers, including a stacked veteran and
	// two simultaneous branch modifiers. This catches overflow on the body
	// even when the common multiplier alone remains finite.
	const TCHAR* Progression(float Health, float Damage, float Xp, bool bBoss)
	{
		using namespace GloamRules;
		if (!(Health > 0.f && Damage > 0.f && Xp > 0.f)) { return TEXT("Missing combat or reward values"); }
		const float HealthFactor = bBoss ? 2.25f : 2.25f * 2.6f * 1.7f;
		const float HitFactor = bBoss ? 1.6f : 1.6f * 1.25f;
		float PreviousHealth = 0.f, PreviousHit = 0.f, PreviousXp = 0.f;
		for (int32 Floor = 1; Floor <= 900; ++Floor)
		{
			const float Life = Health * FoeHealthScale(Floor) * HealthFactor;
			const float Hit = Damage * FoeDamageScale(Floor) * HitFactor;
			const float Prize = Xp * FoeXpScale(Floor) * 2.f;
			if (!FMath::IsFinite(Life) || !FMath::IsFinite(Hit) || !FMath::IsFinite(Prize)
				|| Life <= PreviousHealth || Hit <= PreviousHit || Prize <= PreviousXp) { return TEXT("Growth stalled or overflowed"); }
			// Every third survives rounding even after a max-rank elite boost.
			if (!(Life * 0.33f > 0.f && Life * 0.66f > Life * 0.33f && Life > Life * 0.66f)) { return TEXT("Collapsed phase thresholds"); }
			if (Floor >= 100)
			{
				const double DefenceCost = static_cast<double>(Hit) / ItemDefence(Floor);
				const double TrainedHit = static_cast<double>(ItemOffence(Floor)) * (1.0 + 0.015 * (Floor - 1));
				const double At100 = static_cast<double>(Health) * HealthFactor * FoeHealthScale(100) / (2.485 * ItemOffence(100));
				const double Burden = Life / TrainedHit / At100;
				if (Burden < 0.99 || Burden > 1.42 || FMath::Abs(DefenceCost / (Damage * HitFactor) - 2.16) > 0.0001)
				{
					return TEXT("Training and equal-level equipment cannot keep pace");
				}
			}
			PreviousHealth = Life;
			PreviousHit = Hit;
			PreviousXp = Prize;
		}
		if (FoeHealthScale(9999) != FoeHealthScale(900) || FoeDamageScale(9999) != FoeDamageScale(900)
			|| FoeXpScale(9999) != FoeXpScale(900)) { return TEXT("Non-finite risk past the supported rank"); }
		return nullptr;
	}

	// Run long bursts and intermittent damage at fixed refresh rates. Every
	// real mark still lands. Only the emphatic impact and the damage edge are gated.
	const TCHAR* Flashes(int32 Frames)
	{
		const float Dt = 1.f / Frames;
		FGloamImpactCadence Impacts;
		FGloamDamageEdge Edge;
		double LastImpact = -1., LastEdge = -1.;
		int32 ImpactCount = 0, EdgeCount = 0;
		for (int32 Frame = 0; Frame < Frames * 16; ++Frame)
		{
			const double Now = static_cast<double>(Frame) / Frames;
			for (int32 Mark = 0; Mark < 24; ++Mark)
			{
				if (Impacts.Take(Now))
				{
					if (Mark != 0 || Now - LastImpact < 0.425 - 1.e-8) { return TEXT("Burst triggered a second strong impact"); }
					LastImpact = Now;
					++ImpactCount;
				}
			}
			const float Before = Edge.Strength;
			const float Loss = Frame % 7 == 0 ? 1.f : 0.05f;
			if (Edge.Tick(Dt, Loss, Now))
			{
				if (Now - LastEdge < 0.425 - 1.e-8) { return TEXT("Damage edge retriggered early"); }
				LastEdge = Now;
				++EdgeCount;
			}
			if (Edge.Strength < 0.f || Edge.Strength > 0.18f || Edge.Strength - Before > 1.6f * Dt + 0.00001f
				|| Before - Edge.Strength > 0.49f * Dt + 0.00001f) { return TEXT("Damage edge exceeded the ramp limit"); }
			const float Low = Edge.Alpha(0.f, Now);
			const float Full = Edge.Alpha(1.f, Now);
			if (!(Low >= Full && Full >= 0.f && Full <= 0.18f && Low <= 0.31f)) { return TEXT("Damage edge opacity exceeds the cap"); }
		}
		if (ImpactCount < 33 || ImpactCount > 38 || EdgeCount != ImpactCount) { return TEXT("Cadence drifted under repeated impacts"); }
		for (int32 Frame = 0; Frame < Frames; ++Frame) { Edge.Tick(Dt, 0.f, 16. + static_cast<double>(Frame) / Frames); }
		if (Edge.Alpha(1.f, 17.) != 0.f || Edge.Tick(Dt, 0.006f, 17.)) { return TEXT("Damage edge did not settle"); }
		Edge.bPreview = true;
		if (Edge.Alpha(1.f, 17.) <= 0.f || Edge.Strength != 0.f || Edge.Goal != 0.f) { return TEXT("Preview consumed a hit"); }
		Edge.bPreview = false;
		if (!Edge.Tick(20.f, 1.f, 37.) || Edge.Strength > 0.081f) { return TEXT("Unpausing skipped the ramp"); }
		return nullptr;
	}
}

namespace GloamSeaTestFlags
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSeaPackCycle, "Gloamdelve.Gatekeepers.SeaPacks", GloamSeaTestFlags::Flags)
bool FGloamSeaPackCycle::RunTest(const FString& Parameters)
{
	GloamSeaCombat::FCounters Totals;
	bool bPassed = true;
	for (int32 Offset = 0; Offset < 48; ++Offset)
	{
		const auto Kind = static_cast<EGloamFoeKind>(GloamIndex(EGloamFoeKind::BonePilot) + Offset);
		const auto Keeper = static_cast<EGloamFoeKind>(GloamIndex(EGloamFoeKind::BaleenMonarch) + Offset);
		const auto& Guard = GloamRules::Foe(Kind);
		const auto& Boss = GloamRules::Foe(Keeper);
		const auto* Gate = GloamGatekeepers::Find(Keeper);
		if (!Gate || Gate->Minion != Kind || !Boss.bBoss || Guard.bBoss || Boss.SpawnWeight != 0.f
			|| Guard.SpawnWeight <= 0.f || (Guard.BiomeMask & FGloamBiomeMask::Bit(Gate->Region)) == 0
			|| (Boss.BiomeMask & FGloamBiomeMask::Bit(Gate->Region)) == 0)
		{
			AddError(Guard.Name.ToString() + TEXT(" and its boss need to share their home region"));
			bPassed = false;
		}
		for (int32 Rate : { 24, 30, 60, 90, 120, 240 })
		{
			if (const TCHAR* Issue = GloamSeaCombat::Exercise(Kind, Rate, Totals))
			{
				AddError(FString::Printf(TEXT("%s at %d fps. %s"), *Guard.Name.ToString(), Rate, Issue));
				bPassed = false;
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d attacks, %d planned marks, %d rallies, %d openings, %d holds"),
		Totals.Attacks, Totals.Marks, Totals.Rallies, Totals.Openings, Totals.Stops));
	return bPassed;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSeaProgression, "Gloamdelve.Gatekeepers.Endgame", GloamSeaTestFlags::Flags)
bool FGloamSeaProgression::RunTest(const FString& Parameters)
{
	bool bPassed = true;
	int32 Checked = 0;
	for (int32 I = 0; I < GloamCount<EGloamFoeKind>(); ++I)
	{
		const auto& Row = GloamRules::Foe(static_cast<EGloamFoeKind>(I));
		if (const TCHAR* Issue = GloamSeaCombat::Progression(Row.Health, Row.Damage, Row.Xp, Row.bBoss))
		{
			AddError(Row.Name.ToString() + TEXT(". ") + Issue);
			bPassed = false;
		}
		++Checked;
	}
	AddInfo(FString::Printf(TEXT("%d creatures across 900 equipment ranks"), Checked));
	return bPassed;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSeaImpacts, "Gloamdelve.Gatekeepers.ImpactBudget", GloamSeaTestFlags::Flags)
bool FGloamSeaImpacts::RunTest(const FString& Parameters)
{
	bool bPassed = true;
	for (int32 Rate : { 24, 30, 60, 90, 120, 240 })
	{
		if (const TCHAR* Issue = GloamSeaCombat::Flashes(Rate))
		{
			AddError(FString::Printf(TEXT("At %d fps. %s"), Rate, Issue));
			bPassed = false;
		}
	}
	return bPassed;
}

#endif
