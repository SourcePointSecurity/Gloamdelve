#include "Rules/GloamWardenPathRules.h"

#define LOCTEXT_NAMESPACE "GloamWardenPaths"

namespace GloamWardenWaysLocal
{
	using ECase = GloamWardenWays::ECase;

	// How many foes a shape finds. Ring: eight within 350 on all sides. Line: six, 200 apart. Real: five within 300, mostly ahead.
	float Most(ECase Case)
	{
		switch (Case)
		{
		case ECase::Ring: return 8.f;
		case ECase::Line: return 6.f;
		case ECase::Real: return 5.f;
		default:          return 1.f;
		}
	}

	float InDisc(ECase Case, float Radius, bool bAhead = false)
	{
		const float Wide = Radius + 35.f;
		float Found = 1.f;
		switch (Case)
		{
		case ECase::Ring: Found = 8.f * FMath::Square(Wide / 350.f) * (bAhead ? 0.8f : 1.f); break;
		case ECase::Line: Found = bAhead ? 2.f * Wide / 200.f : (Radius - 65.f) / 200.f + 1.f; break;
		case ECase::Real: Found = 5.f * FMath::Square(Wide / 300.f) * (bAhead ? 1.5f : 1.f); break;
		default: break;
		}
		return FMath::Clamp(Found, 1.f, Most(Case));
	}

	float InArc(ECase Case, float Radius, float Degrees)
	{
		const float Part = Degrees / 360.f;
		float Found = 1.f;
		switch (Case)
		{
		case ECase::Ring: Found = 8.f * FMath::Square((Radius + 35.f) / 350.f) * Part; break;
		case ECase::Line: Found = (Radius - 65.f) / 200.f + 1.f; break;
		case ECase::Real: Found = 5.f * FMath::Square((Radius + 35.f) / 300.f) * Part * 1.5f; break;
		default: break;
		}
		return FMath::Clamp(Found, 1.f, Most(Case));
	}

	float InLine(ECase Case, float Length, float HalfWidth)
	{
		const float Wide = 2.f * (HalfWidth + 35.f);
		float Found = 1.f;
		switch (Case)
		{
		case ECase::Ring: Found = 12.f * FMath::Min(Length, 350.f) * Wide / (UE_PI * 350.f * 350.f); break;
		case ECase::Line: Found = Length / 200.f; break;
		case ECase::Real: Found = 5.f * FMath::Min(Length, 650.f) * Wide / (UE_PI * 300.f * 300.f); break;
		default: break;
		}
		return FMath::Clamp(Found, 1.f, Most(Case));
	}

	float Pick(ECase Case, float One, float Ring, float Line, float Real)
	{
		return Case == ECase::Ring ? Ring : (Case == ECase::Line ? Line : (Case == ECase::Real ? Real : One));
	}
}

int32 GloamWardenWays::Beyond(int32 Learned)
{
	return FMath::Clamp(Learned - GloamPaths::FirstRank, 0, 14);
}

float GloamWardenWays::IronShare(int32 Learned, float Raised)
{
	return FMath::Lerp(SlowIron::Tap, SlowIron::Full.At(Beyond(Learned)), FMath::Clamp(Raised, 0.f, 1.f));
}

float GloamWardenWays::BlowSeconds(int32 Blow)
{
	return FMath::Lerp(Marching::Slow, Marching::Quick, FMath::Clamp(Blow / static_cast<float>(Marching::Blows - 1), 0.f, 1.f));
}

float GloamWardenWays::HaulEach(int32 Learned, int32 Chained)
{
	const int32 Foes = FMath::Max(Chained, 1);
	return DroppedAnchor::Haul.At(Beyond(Learned)) * (1.f + DroppedAnchor::More * FMath::Min(Foes - 1, 2)) / Foes;
}

float GloamWardenWays::SwingShare(int32 Learned, int32 Anchors, int32 Before)
{
	const float One = SwungAnchor::Each.At(Beyond(Learned)) * FMath::Pow(SwungAnchor::Keep, static_cast<float>(FMath::Max(Before, 0)));
	return Anchors <= 1 ? One : One * SwungAnchor::Many / Anchors;
}

float GloamWardenWays::RingAt(float Seconds, float Reach)
{
	const float Run = Seconds * ReturningToll::Speed;
	return Run <= Reach ? Run : 2.f * Reach - Run;
}

void GloamWardenWays::AddRows(TArray<FGloamPathInfo>& Rows)
{
	const auto Put = [&Rows](EGloamSpell Spell, int32 Path, const TCHAR* Id, const FText& Name, const FText& Blurb) -> FGloamPathNumbers&
	{
		FGloamPathInfo& Row = Rows.AddDefaulted_GetRef();
		Row.Spell = Spell;
		Row.Path = Path;
		Row.Id = FName(Id);
		Row.Name = Name;
		Row.Blurb = Blurb;
		Row.Way = EGloamPathWay::Old;                           // the sums of this class are in Worth, below
		return Row.Numbers;
	};

	Put(EGloamSpell::MaulSwing, 1, TEXT("SlowIron"), LOCTEXT("SlowIron", "Slow Iron"),
		LOCTEXT("SlowIronBlurb", "Hold to raise the maul. The longer, the harder it falls. While it is raised you take less harm and cannot be staggered.")).Walk = 0.6f;
	Put(EGloamSpell::MaulSwing, 2, TEXT("MarchingBlows"), LOCTEXT("MarchingBlows", "Marching Blows"),
		LOCTEXT("MarchingBlowsBlurb", "Every swing is a step forward: five blows, each quicker than the last. Nothing stands in your way for long.")).Cooldown = 0.618f;

	Put(EGloamSpell::AnchorToss, 1, TEXT("DroppedAnchor"), LOCTEXT("DroppedAnchor", "Dropped Anchor"),
		LOCTEXT("DroppedAnchorBlurb", "The anchor stays, and foes near it are chained. Press again to haul them in."));
	Put(EGloamSpell::AnchorToss, 2, TEXT("SwungAnchor"), LOCTEXT("SwungAnchor", "Swung Anchor"),
		LOCTEXT("SwungAnchorBlurb", "You swing the anchor round you on its chain and walk on inside the ring. It strikes at the rim, not close to you."));

	Put(EGloamSpell::BellSlam, 1, TEXT("ReturningToll"), LOCTEXT("ReturningToll", "Returning Toll"),
		LOCTEXT("ReturningTollBlurb", "The ring of sound runs far, turns, and comes back to you. A wall turns it sooner."));
	Put(EGloamSpell::BellSlam, 2, TEXT("StandingBell"), LOCTEXT("StandingBell", "Standing Bell"),
		LOCTEXT("StandingBellBlurb", "You set a bell on the floor. Any blow rings it, yours or theirs."));

	Put(EGloamSpell::BreakerCharge, 1, TEXT("LongHaul"), LOCTEXT("LongHaul", "Long Haul"),
		LOCTEXT("LongHaulBlurb", "Hold to keep charging. You steer, and foes pile up before you. A wall ends it, and hurts them most.")).Mana = LongHaul::Pressure / 15.f;
	Put(EGloamSpell::BreakerCharge, 2, TEXT("ShortSteps"), LOCTEXT("ShortSteps", "Three Short Steps"),
		LOCTEXT("ShortStepsBlurb", "Three short charges. Press again for each, and change your way each time."));

	{
		FGloamPathNumbers& N = Put(EGloamSpell::BrassGuard, 1, TEXT("RingingAnswer"), LOCTEXT("RingingAnswer", "Ringing Answer"),
			LOCTEXT("RingingAnswerBlurb", "Raise the shield in the last moment. The blow does nothing, and rings back at all who stand near."));
		N.Mana = RingingAnswer::Cost / 20.f;
		N.Cooldown = RingingAnswer::Miss / 13.3f;            // what the skill rests at rank 6, where the path opens
	}
	Put(EGloamSpell::BrassGuard, 2, TEXT("CallToArms"), LOCTEXT("CallToArms", "Call to Arms"),
		LOCTEXT("CallToArmsBlurb", "All eyes on you. Every blow you take fills you with Pressure, and at the end you give back what you stopped."));

	Put(EGloamSpell::Riptide, 1, TEXT("RisingWater"), LOCTEXT("RisingWater", "Rising Water"),
		LOCTEXT("RisingWaterBlurb", "Stand and turn. The water rises, widens, and draws them in.")).Walk = RisingWater::Walk;
	Put(EGloamSpell::Riptide, 2, TEXT("Skimming"), LOCTEXT("Skimming", "Skimming"),
		LOCTEXT("SkimmingBlurb", "Skate through them on a thread of water. It leaves a wet track behind you.")).Mana = Skimming::Pressure / 12.f;

	Put(EGloamSpell::DeepToll, 1, TEXT("ForTheLiving"), LOCTEXT("ForTheLiving", "For the Living"),
		LOCTEXT("ForTheLivingBlurb", "A slow bell hangs over this place and mends you while you stay, and more for every foe that hears it.")).Radius = ForTheLiving::Radius / 700.f;
	Put(EGloamSpell::DeepToll, 2, TEXT("ForTheDead"), LOCTEXT("ForTheDead", "For the Dead"),
		LOCTEXT("ForTheDeadBlurb", "Who falls while the note sounds tolls for the rest."));

	Put(EGloamSpell::FaultLine, 1, TEXT("OpenSeam"), LOCTEXT("OpenSeam", "Open Seam"),
		LOCTEXT("OpenSeamBlurb", "The crack stays open. Foes that cross it stumble and burn."));
	Put(EGloamSpell::FaultLine, 2, TEXT("ClosingWalls"), LOCTEXT("ClosingWalls", "Closing Walls"),
		LOCTEXT("ClosingWallsBlurb", "Two slabs rise beside your aim and slam together.")).Range = ClosingWalls::Length;
}

// Everything below is an estimate for the tests. Cooldowns and damage are those of the row of each skill, without gear.
float GloamWardenWays::Worth(EGloamSpell Spell, int32 Path, int32 Rank, ECase Case)
{
	using namespace GloamWardenWaysLocal;
	const int32 K = Beyond(Rank);
	const bool bTen = Rank >= 10;
	const bool bFirst = Path == 1;
	const float Harm = Pick(Case, 1.6f, 6.f, 3.f, 5.f) / 3.f;     // health lost in a second, in blows of a toll
	const float Blows = Pick(Case, 0.5f, 2.f, 1.f, 1.5f);          // that the hero takes in a second
	constexpr float Gauge = 0.06f;                                  // a point of Pressure, in the same
	float Old = 1.f;
	float New = 1.f;
	switch (Spell)
	{
	case EGloamSpell::MaulSwing:                                    // for a second
	{
		Old = (2.f * InArc(Case, 200.f, 120.f) + 1.6f * InDisc(Case, 220.f, true)) / 3.f / 0.55f * (bTen ? 1.35f : 1.f);
		if (bFirst)
		{
			New = IronShare(Rank, 1.f) * (1.f + (InDisc(Case, SlowIron::Radius, true) - 1.f) * SlowIron::Rim)
				/ (SlowIron::Lead + SlowIron::Gather + 0.55f) * (bTen ? 1.f + SlowIron::Again : 1.f);
		}
		else
		{
			// Foes that are pushed ahead stand closer together.
			const float Swept = FMath::Clamp(InArc(Case, 200.f, Marching::Degrees) * (Case == ECase::One ? 1.f : 1.3f), 1.f, 8.f);
			float Round = 0.f;
			for (int32 Blow = 0; Blow < Marching::Blows; ++Blow)
			{
				Round += BlowSeconds(Blow);
			}
			New = ((Marching::Blows - 1) * Marching::Each * Swept + Marching::Last.At(K) * InDisc(Case, Marching::LastRadius, true))
				/ Round * (bTen ? 1.f + Marching::Again : 1.f);
		}
		break;
	}
	case EGloamSpell::AnchorToss:
		Old = InLine(Case, 900.f, 60.f);
		if (bFirst)
		{
			const float Foes = InDisc(Case, DroppedAnchor::Radius, true);
			const float Chained = FMath::Min(Foes, DroppedAnchor::Chains + (K >= 7 ? 1.f : 0.f));
			New = DroppedAnchor::Landing * Foes + DroppedAnchor::Haul.At(K) * (1.f + DroppedAnchor::More * FMath::Min(Chained - 1.f, 2.f));
		}
		else
		{
			// Half of a large foe's time is spent at the rim, and more of a line's.
			const float Foes = FMath::Max(InDisc(Case, SwungAnchor::Outer) - InDisc(Case, SwungAnchor::Inner) * 0.5f, 1.f);
			const float Sum = (1.f - FMath::Pow(SwungAnchor::Keep, Foes)) / (1.f - SwungAnchor::Keep);
			New = SwungAnchor::Seconds / SwungAnchor::Turn * SwungAnchor::Each.At(K) * Sum * (Case == ECase::Line ? 0.75f : 0.5f) * (bTen ? SwungAnchor::Many : 1.f);
		}
		break;
	case EGloamSpell::BellSlam:
		Old = InDisc(Case, 430.f) * (bTen ? 1.5f : 1.f);
		if (bFirst)
		{
			New = (ReturningToll::Out + ReturningToll::Back.At(K)) * InDisc(Case, ReturningToll::Way)
				+ (bTen ? ReturningToll::Again * InDisc(Case, ReturningToll::AgainRadius) : 0.f);
		}
		else
		{
			// One bell for each cooldown, so it is struck about four times.
			New = InDisc(Case, StandingBell::Radius) * (StandingBell::Set + StandingBell::Ring.At(K) * 4.f + (bTen ? StandingBell::Last * 0.6f : 0.f));
		}
		break;
	case EGloamSpell::BreakerCharge:                                // for a second, the way included
		Old = (InLine(Case, 900.f, 90.f) + (bTen ? InDisc(Case, 300.f) : 0.f)) / 7.1f;
		if (bFirst)
		{
			const float Load = FMath::Min3(InLine(Case, 1500.f, 90.f) * Pick(Case, 1.f, 1.3f, 1.f, 1.3f), static_cast<float>(LongHaul::Carries), Most(Case));
			New = ((LongHaul::Touch + 0.6f * LongHaul::Wall.At(K)) * Load + (bTen ? LongHaul::Burst * InDisc(Case, LongHaul::BurstRadius) : 0.f)) / 8.2f;
		}
		else
		{
			New = (ShortSteps::Steps * ShortSteps::Each.At(K) * InLine(Case, ShortSteps::Length * 1.6f, 90.f)
				+ (bTen ? ShortSteps::Burst * InDisc(Case, ShortSteps::BurstRadius) : 0.f)) / 7.3f;
		}
		break;
	case EGloamSpell::BrassGuard:                                   // for a second
	{
		const float Stood = 4.f + 0.1f * (Rank - 1);
		const float Stopped = 3.f * Harm * 0.1f / 0.8f;             // in blows of the guard: what comes back at the end of it
		Old = (FMath::Min(Blows * Stood, 8.f) + 0.6f * Stood * Harm + (bTen ? FMath::Min(0.6f * Stood * Stopped, 7.5f) * InDisc(Case, 340.f) : 0.f)) / 14.05f;
		if (bFirst)
		{
			const float Meets = FMath::Min(0.35f + 0.2f * Blows, 0.75f);
			New = Meets * (RingingAnswer::Answer.At(K) * (1.f + RingingAnswer::Rim * (InDisc(Case, RingingAnswer::Radius) - 1.f))
				+ Harm / Blows + (bTen ? 1.6f * InDisc(Case, 430.f) : 0.f))
				/ (RingingAnswer::Hit * Meets + RingingAnswer::Miss * (1.f - Meets) + 0.5f);
		}
		else
		{
			// More of them strike, because all of them come.
			const float Lasts = CallToArms::Seconds.At(K);
			const float Taken = FMath::Min(Blows * 1.3f, 3.f) * Lasts;
			New = (Taken * CallToArms::Back + CallToArms::Cut * Lasts * Harm * 1.3f + Taken * CallToArms::Pressure * Gauge
				+ (bTen ? FMath::Min(CallToArms::Cut * Lasts * Stopped * 1.3f, CallToArms::Most) * InDisc(Case, CallToArms::BurstRadius) : 0.f)) / 14.05f;
		}
		break;
	}
	case EGloamSpell::Riptide:                                      // for a full gauge
		Old = 33.3f * (bTen ? 0.7f * InDisc(Case, 230.f) + 0.3f * InDisc(Case, 330.f) : InDisc(Case, 230.f));
		if (bFirst)
		{
			New = 33.3f * RisingWater::Beat.At(K) * (0.36f * InDisc(Case, 280.f) + 0.64f * InDisc(Case, RisingWater::Outer));
		}
		else
		{
			// It passes through them, so in half a second it meets those on a strip as well.
			const float Wide = Skimming::Radius + 35.f;
			const float Swept = UE_PI * Wide * Wide + 380.f * Wide;
			const float Foes = Pick(Case, 0.85f,
				FMath::Clamp(8.f * Swept / (UE_PI * 350.f * 350.f), 1.f, 8.f),
				FMath::Clamp((Skimming::Radius - 65.f) / 200.f + 1.95f, 1.f, 6.f),
				FMath::Clamp(5.f * Swept / (UE_PI * 300.f * 300.f), 1.f, 5.f));
			New = 40.f * Skimming::Beat.At(K) * Foes + (bTen ? 3.f * Skimming::Throw * InLine(Case, Skimming::ThrowLength, 80.f) : 0.f);
		}
		break;
	case EGloamSpell::DeepToll:
	{
		const float Weakened = 0.3f * 6.f * Harm * 0.8f;
		Old = InDisc(Case, 700.f) * 2.f + 30.f * Gauge + Weakened;
		if (bFirst)
		{
			const float Near = FMath::Min(InDisc(Case, ForTheLiving::Radius), static_cast<float>(ForTheLiving::FoesMost));
			const float Inside = ForTheLiving::Seconds * 0.8f;
			New = (ForTheLiving::Mends.At(K) + ForTheLiving::EachFoe * Near) / 3.f * Inside + ForTheLiving::Cut * Inside * Harm * 1.3f
				+ ForTheLiving::Pressure * Gauge + 0.5f;
		}
		else
		{
			const float Falls = Pick(Case, 0.f, 4.f, 2.f, 2.f);
			New = ForTheDead::First * InDisc(Case, 700.f) + 0.8f * ForTheDead::Toll.At(K) * Falls * FMath::Max(InDisc(Case, ForTheDead::Radius, true) - 1.f, 0.f)
				+ 30.f * Gauge + Weakened;
		}
		break;
	}
	case EGloamSpell::FaultLine:
	{
		constexpr float Burns = 0.215f;                             // of the old skill, for a foe that walks out of it half way
		const float Foes = FMath::Min(InLine(Case, 1200.f, 110.f) * (bTen ? Pick(Case, 1.f, 1.6f, 1.f, 1.6f) : 1.f), Most(Case));
		Old = Foes * (1.f + Burns);
		if (bFirst)
		{
			New = Foes * (OpenSeam::Cut + OpenSeam::Tick * 2.f * OpenSeam::Seconds.At(K) * 1.4f * 0.5f);
		}
		else
		{
			// A large foe can step out of it now and then.
			const float Between = Pick(Case, 0.9f, 3.1f, 3.4f, 3.f);
			const float Crush = ClosingWalls::Crush.At(K) + ClosingWalls::EachMore * FMath::Clamp(Between - 1.f, 0.f, 2.f);
			New = Between * (Crush + Burns) + (bTen ? 0.7f * Between * ClosingWalls::Second * Crush : 0.f);
		}
		break;
	}
	default:
		return 0.f;
	}
	return New / FMath::Max(Old, 0.001f);
}

#undef LOCTEXT_NAMESPACE
