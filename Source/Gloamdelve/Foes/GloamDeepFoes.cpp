// The deep routes. Attacks can be sampled by the brain and exercised by the pack tests
// without committing a roll, starting a cooldown or touching the world.
#include "GloamGateActors.h"

#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"

namespace GloamOuterFoes
{
	const FPattern* Pattern(int32 Attack)
	{
		static constexpr FPattern Forms[] =
		{
			{ { Slipstream, 0.88f, 0.39f, 1.56f, 58.f, 602.f, true },
				EMark::Rush, EGloamElement::Venom, EGloamCue::ShoalRush, 0.93f, 192.f, 0, 0.f, 0.f },
			{ { SiltScreen, 0.82f, 0.41f, 1.78f, 16.f, 852.f, false },
				EMark::Fan, EGloamElement::Venom, EGloamCue::SmokePuff, 0.52f, 80.f, 3, 24.f, 465.f },
			{ { JewelVice, 1.05f, 0.39f, 1.80f, 123.f, 111.f, true },
				EMark::Pinch, EGloamElement::Earth, EGloamCue::SnareSnap, 0.85f, 310.f, 0, 0.f, 0.f },
			{ { CrystalFork, 1.06f, 0.33f, 1.62f, 48.f, 785.f, false },
				EMark::Fork, EGloamElement::Earth, EGloamCue::SmashGlass, 0.78f, 121.f, 2, 31.f, 0.f },
			{ { CablePull, 0.94f, 0.39f, 1.57f, 55.f, 819.f, false },
				EMark::Line, EGloamElement::Wind, EGloamCue::HookThrow, 0.93f, -276.f, 0, 0.f, 0.f },
			{ { SquallFan, 0.96f, 0.32f, 1.71f, 16.f, 933.f, false },
				EMark::Fan, EGloamElement::Wind, EGloamCue::WindGust, 0.47f, 105.f, 4, 17.f, 653.f },
			{ { SawRoll, 1.02f, 0.52f, 1.75f, 85.f, 754.f, true },
				EMark::Rush, EGloamElement::Earth, EGloamCue::RootCreak, 1.12f, 284.f, 0, 0.f, 0.f },
			{ { RootShear, 1.05f, 0.44f, 1.64f, 202.f, 0.f, true },
				EMark::Self, EGloamElement::Earth, EGloamCue::SmashWood, 1.08f, 338.f, 0, 0.f, 0.f },
			{ { ColdPsalm, 1.04f, 0.48f, 1.94f, 205.f, 0.f, false },
				EMark::Self, EGloamElement::Frost, EGloamCue::GroundFreeze, 0.67f, 156.f, 0, 0.f, 0.f },
			{ { RimeSeal, 1.14f, 0.46f, 2.15f, 171.f, 995.f, false },
				EMark::Target, EGloamElement::Frost, EGloamCue::IceCrack, 0.88f, 130.f, 0, 0.f, 0.f },
			{ { ShieldDrive, 1.16f, 0.56f, 2.08f, 103.f, 648.f, true },
				EMark::Rush, EGloamElement::Radiance, EGloamCue::GuardHit, 1.27f, 432.f, 0, 0.f, 0.f },
			{ { SpearTriplet, 1.05f, 0.36f, 1.53f, 43.f, 498.f, true },
				EMark::Fork, EGloamElement::Radiance, EGloamCue::LanceCast, 0.61f, 191.f, 3, 39.f, 0.f },
			{ { Breach, 1.09f, 0.48f, 1.92f, 151.f, 639.f, true },
				EMark::Jump, EGloamElement::Brine, EGloamCue::Plunge, 0.91f, 352.f, 0, 0.f, 0.f },
			{ { BurstPlate, 1.13f, 0.56f, 2.08f, 229.f, 0.f, true },
				EMark::Self, EGloamElement::Brine, EGloamCue::BlastSmall, 1.24f, 609.f, 0, 0.f, 0.f },
			{ { MossPound, 1.18f, 0.51f, 1.72f, 201.f, 106.f, true },
				EMark::Self, EGloamElement::Earth, EGloamCue::StoneShake, 1.18f, 426.f, 0, 0.f, 0.f },
			{ { SeedBeds, 1.14f, 0.47f, 2.11f, 116.f, 719.f, false },
				EMark::Pair, EGloamElement::Venom, EGloamCue::BudOpen, 0.74f, 125.f, 0, 0.f, 0.f },
			{ { Underfire, 1.02f, 0.45f, 1.63f, 142.f, 624.f, true },
				EMark::Jump, EGloamElement::Ember, EGloamCue::CrustSink, 1.02f, 191.f, 0, 0.f, 0.f },
			{ { SlagSpit, 0.96f, 0.41f, 1.68f, 16.f, 851.f, false },
				EMark::Fan, EGloamElement::Ember, EGloamCue::FurnaceLight, 0.56f, 118.f, 3, 18.f, 469.f },
			{ { StarReturn, 0.91f, 0.36f, 1.84f, 16.f, 914.f, false },
				EMark::Fan, EGloamElement::Shade, EGloamCue::Flicker, 0.57f, 95.f, 2, 29.f, 614.f },
			{ { MidnightDive, 0.97f, 0.39f, 1.83f, 132.f, 727.f, true },
				EMark::Jump, EGloamElement::Shade, EGloamCue::OmenToll, 0.96f, 124.f, 0, 0.f, 0.f },
			{ { InkWake, 0.93f, 0.45f, 2.05f, 159.f, 60.f, true },
				EMark::Self, EGloamElement::Shade, EGloamCue::GutterOut, 0.81f, 255.f, 0, 0.f, 0.f },
			{ { SpiralJet, 1.16f, 0.54f, 2.03f, 105.f, 918.f, false },
				EMark::Arch, EGloamElement::Shade, EGloamCue::PoolCast, 0.68f, 135.f, 0, 0.f, 0.f },
			{ { CallToArms, 1.07f, 0.53f, 1.87f, 76.f, 861.f, false },
				EMark::Line, EGloamElement::Force, EGloamCue::Bell, 0.85f, 154.f, 0, 0.f, 0.f },
			{ { ChorusFall, 1.15f, 0.43f, 1.95f, 136.f, 947.f, false },
				EMark::Pair, EGloamElement::Force, EGloamCue::DeepToll, 0.91f, 240.f, 0, 0.f, 0.f },
#include "GloamSeaForms.inl"
		};
		static_assert(UE_ARRAY_COUNT(Forms) == AttackCount - Slipstream);
		static_assert(AttackCount - BaleenFlight == 2 * (GloamIndex(EGloamFoeKind::AnchorSeraph) - GloamIndex(EGloamFoeKind::BonePilot) + 1));
		return Attack >= Slipstream && Attack < AttackCount ? &Forms[Attack - Slipstream] : nullptr;
	}

	FPlan PickDeep(EGloamFoeKind Kind, float Distance, bool bSecond, bool bCanRally)
	{
		using K = EGloamFoeKind;
		if (IsSeaFoe(Kind))
		{
			// The second move alternates only when both moves can reach. If the
			// first is a contact attack, walk directly to that range when close.
			const int32 First = BaleenFlight + 2 * (GloamIndex(Kind) - GloamIndex(K::BonePilot));
			const auto& A = *Pattern(First);
			const auto& B = *Pattern(First + 1);
			auto Ready = [Distance, bCanRally](const FPattern& P)
			{
				if (RallyCooldown(P) > 0.f && !bCanRally) { return false; }
				if (P.Shape == EMark::Self) { return Distance < P.Plan.Radius + P.Plan.Range * 0.75f; }
				if (P.Shape == EMark::Pinch) { return Distance < P.Plan.Range + P.Plan.Radius * 0.60f; }
				return Distance <= P.Plan.Range;
			};
			const bool bA = Ready(A);
			const bool bB = Ready(B);
			if (!bA && !bB) { return {}; }
			if (!bB) { return A.Plan; }
			if (!bA) { return B.Plan; }
			if (A.Shape == EMark::Self || A.Shape == EMark::Pinch) { return A.Plan; }
			if (RallyCooldown(A) > 0.f) { return A.Plan; }
			if (RallyCooldown(B) > 0.f) { return B.Plan; }
			return bSecond ? B.Plan : A.Plan;
		}
		EAttack Choice = Wait;
		switch (Kind)
		{
		case K::SiltSkater: Choice = Distance < 216.f || Distance > 568.f || bSecond ? SiltScreen : Slipstream; break;
		case K::OpalCrab: Choice = Distance < 215.f ? JewelVice : CrystalFork; break;
		case K::RiggingWasp: Choice = Distance < 309.f || bSecond || Distance > 785.f ? SquallFan : CablePull; break;
		case K::VineSaw: Choice = Distance < 212.f ? RootShear : SawRoll; break;
		case K::RimeAcolyte: Choice = bCanRally && Distance < 576.f ? ColdPsalm : RimeSeal; break;
		case K::PearlGuard: Choice = Distance < 304.f || (Distance < 465.f && bSecond) ? SpearTriplet : ShieldDrive; break;
		case K::DepthCharge: Choice = Distance < 255.f ? BurstPlate : Breach; break;
		case K::Mossback: Choice = Distance < 258.f ? MossPound : SeedBeds; break;
		case K::CoalWorm: Choice = Distance < 246.f || Distance > 594.f || bSecond ? SlagSpit : Underfire; break;
		case K::StarMoth: Choice = Distance < 210.f || Distance > 671.f || bSecond ? StarReturn : MidnightDive; break;
		case K::InkSnail: Choice = Distance < 235.f ? InkWake : SpiralJet; break;
		case K::ChoirMask: Choice = bCanRally && Distance < 829.f ? CallToArms : ChorusFall; break;
		default: return {};
		}
		const FPattern* Selected = Pattern(Choice);
		if (!Selected || (Selected->Shape != EMark::Self && Selected->Shape != EMark::Pinch && Distance > Selected->Plan.Range))
		{
			return {};
		}
		return Selected->Plan;
	}
}

void AGloamOuterFoe::WarnDeep(const GloamOuterFoes::FPattern& Shape, float Seconds)
{
	using namespace GloamOuterFoes;
	const FPlan& Plan = Shape.Plan;
	const FVector Side(-Aim.Y, Aim.X, 0.);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	MarkCount = 0;
	auto Circle = [&](const FVector& Where)
	{
		if (MarkCount >= 3) { return; }
		const FVector At = Mode ? Mode->ClampToFloor(Start, Where) : Where;
		// Near a wall a pair could otherwise announce and land on the very same point.
		for (int32 I = 0; I < MarkCount; ++I)
		{
			if (FVector::DistSquared2D(Marks[I], At) < FMath::Square(Plan.Radius * 1.45f)) { return; }
		}
		Marks[MarkCount++] = At;
		WarnCircle(At, Plan.Radius, Seconds);
	};
	switch (Shape.Shape)
	{
	case EMark::Fan: TelegraphFan(Shape.Shots, Shape.Spread, Seconds); break;
	case EMark::Line: case EMark::Rush: case EMark::Fork:
		for (int32 I = 0, Count = Shape.Shape == EMark::Fork ? Shape.Shots : 1; I < Count; ++I)
		{
			const FVector Dir = Aim.RotateAngleAxis(Shape.Spread * (I - (Count - 1) * 0.5f), FVector::UpVector);
			End = StopAtWall(Start, Dir, Plan.Range);
			Marks[MarkCount++] = End;
			WarnLine(Start, End, Plan.Radius * 2.f, Seconds);
		}
		break;
	case EMark::Pinch:
		for (int32 Way : { -1, 1 }) { Circle(Start + Aim * Plan.Range + Side * (Way * 122.)); }
		break;
	case EMark::Pair:
		if (Plan.Id == SeedBeds || Plan.Id == DynamoPair || Plan.Id == BlueScales || Plan.Id == RiggingNet)
		{
			Circle(AimPoint);
			Circle(AimPoint + Side * (OrbitSign * 279.));
		}
		else
		{
			Circle(AimPoint);
			Circle(AimPoint - Aim * 338.);
		}
		break;
	case EMark::Arch:
		Circle(AimPoint);
		for (int32 Way : { -1, 1 }) { Circle(AimPoint + Side * (Way * 224.) - Aim * 146.); }
		break;
	case EMark::Jump: case EMark::Target: End = AimPoint; Circle(End); End = Marks[0]; break;
	case EMark::Self: Circle(Start + Aim * Plan.Range); break;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(Shape.Cue, Start, 0.66f);
		Fx->Sparks(Start + FVector(0., 0., 78.), FVector::UpVector, 5, Shape.Element);
	}
}

void AGloamOuterFoe::StrikeDeep(const GloamOuterFoes::FPattern& Shape)
{
	using namespace GloamOuterFoes;
	const FPlan& Plan = Shape.Plan;
	const EGloamElement Element = Shape.Element;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (RallyCooldown(Shape) > 0.f)
	{
		const bool bMending = Shape.Follow == EFollow::Mend;
		RallyIn = RallyCooldown(Shape);
		CheerNearby(bMending ? 603.f : 726.f, bMending ? 0.075f : 0.f, bMending ? 0.f : 0.16f, bMending ? 3.3f : 3.8f);
		if (Fx) { Fx->Cue(bMending ? EGloamCue::WispChime : EGloamCue::Bell, Start, 0.68f); }
	}
	auto Evade = [&]()
	{
		const bool bBack = Shape.Follow == EFollow::Withdraw;
		if (!bBack && Shape.Follow != EFollow::Sidestep) { return; }
		const FVector Side(-Aim.Y, Aim.X, 0.);
		const FVector Step = bBack ? -Aim : (Side * OrbitSign - Aim * 0.26).GetSafeNormal2D();
		End = StopAtWall(Start, Step, bBack ? 159.f : 204.f);
		bRunning = true;
	};
	if (Shape.Shape == EMark::Fan)
	{
		ThrowFan(Shape.Shots, Shape.Spread, Shape.Speed, Element, Shape.Share, Plan.Id == StarReturn || Shape.Follow == EFollow::Return);
		if (Plan.Id == StarReturn || Plan.Id == SiltScreen || Plan.Id == SquallFan)
		{
			// Move after loosing the shots. All damage stays on their announced paths.
			const FVector Side(-Aim.Y, Aim.X, 0.);
			const FVector Step = Plan.Id == SiltScreen ? -Aim : (Side * OrbitSign - Aim * 0.44).GetSafeNormal2D();
			End = StopAtWall(Start, Step, Plan.Id == SquallFan ? 224.f : 165.f);
			bRunning = true;
		}
		Evade();
		return;
	}
	bRunning = Shape.Shape == EMark::Rush || Shape.Shape == EMark::Jump;
	const bool bLane = Shape.Shape == EMark::Line || Shape.Shape == EMark::Rush || Shape.Shape == EMark::Fork;
	for (int32 I = 0; I < MarkCount && IsUp(); ++I)
	{
		const FVector At = Marks[I];
		if (bLane)
		{
			if (Fx) { Fx->Beam(Start + FVector(0., 0., 52.), At + FVector(0., 0., 52.), Plan.Radius, 0.24f, Element); }
			StrikeLine(Start, At, Plan.Radius, MakeHit(Shape.Share, Element, Shape.Push));
			continue;
		}
		if (Fx)
		{
			Fx->Ring(At, Plan.Radius, 0.33f, Element);
			Fx->Sparks(At, FVector::UpVector, 8, Element);
		}
		const float Taken = StrikeCircle(At, Plan.Radius, MakeHit(Shape.Share, Element, Shape.Push));
		if (Shape.Follow == EFollow::Siphon && Taken > 0.f && IsUp())
		{
			Heal(GetMaxHealth() * 0.11f);
			if (Fx) { Fx->Beam(At, GetActorLocation(), 12.f, 0.29f, Element); }
		}
		if (IsUp() && (Plan.Id == SeedBeds || Plan.Id == InkWake || Plan.Id == RimeSeal || Plan.Id == Underfire || Shape.Follow == EFollow::Pool))
		{
			const float Duration = Plan.Id == InkWake ? 3.55f : 2.43f;
			AGloamFoePatch::Lay(this, At, Plan.Radius * 0.73f, Duration, MakeHit(0.15f, Element));
		}
	}
	if (!IsUp()) { return; }
	Evade();
	if (ExposedSeconds(Shape) > 0.f)
	{
		OpenFor = ExposedSeconds(Shape);
		if (Fx) { Fx->Cue(EGloamCue::WardBreak, GetActorLocation(), 0.57f); }
	}
	switch (Plan.Id)
	{
	case ColdPsalm:
		RallyIn = 10.f;
		CheerNearby(591.f, 0.07f, 0.07f, 4.f);
		break;
	case CallToArms:
		RallyIn = 8.5f;
		CheerNearby(681.f, 0.f, 0.18f, 3.1f);
		break;
	case ShieldDrive: case SawRoll: case BurstPlate: case MidnightDive: case JewelVice:
		OpenFor = 1.96f;
		if (Fx) { Fx->Cue(EGloamCue::WardBreak, GetActorLocation(), 0.64f); }
		break;
	case InkWake:
		bRunning = true;
		End = StopAtWall(Start, -Aim, 153.f);
		break;
	default: break;
	}
}
