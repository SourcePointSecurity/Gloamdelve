// Identical actor curve checks in Unreal automation and Tools/pack_lab.py.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Foes/GloamAttackMotion.h"
#include "Foes/GloamKeeperMotion.h"
#include "Foes/GloamFoeMotion.h"
#include "Foes/GloamOuterFoes.h"
#include "Foes/GloamFoeTools.h"
#include "GloamRules.h"

namespace GloamMotionTests
{
	using namespace GloamFoeMotion;

	float Gap(const FStroke& A, const FStroke& B)
	{
		float High = 0.f;
		for (float V : { A.Pitch-B.Pitch, A.Yaw-B.Yaw, A.Roll-B.Roll, A.Height-B.Height, A.Reach-B.Reach, A.Head-B.Head,
			A.Left-B.Left, A.Right-B.Right, A.Spread-B.Spread, A.Wing-B.Wing, A.Tuck-B.Tuck, (A.Jaw-B.Jaw)*30.f })
		{
			if (!FMath::IsFinite(V)) { return 1.e7f; }
			High = FMath::Max(High, FMath::Abs(V));
		}
		return High;
	}

	const TCHAR* Character(EGloamFoeKind Kind, int32 Frames, int32& Samples)
	{
		const auto& Key = Keys[GloamIndex(Kind)];
		const auto Prep = Sample(Key, ETime::Windup, 1.f);
		const auto Start = Sample(Key, ETime::Strike, 0.f);
		const FStroke Base;
		if (Gap(Prep, Start) > 0.001f || Gap(Prep, Base) < 1.f) { return TEXT("Windup and strike do not meet"); }
		if (Gap(Sample(Key, ETime::Windup, -0.1f), Base) > 0.001f || Gap(Sample(Key, ETime::Strike, 1.2f), Base) > 0.001f)
		{
			return TEXT("Pose remains set after a hitch");
		}
		for (ETime Phase : { ETime::Windup, ETime::Strike, ETime::Cast })
		{
			float Peak = 0.f;
			FStroke Previous = Sample(Key, Phase, 0.f);
			for (int32 I = 0; I <= Frames; ++I)
			{
				const auto Current = Sample(Key, Phase, static_cast<float>(I)/Frames);
				++Samples;
				Peak = FMath::Max(Peak, Gap(Current, Base));
				if (Gap(Current, Previous) * Frames > 525.f) { return TEXT("Pose discontinuity"); }
				if (Peak > 64.f || FMath::Abs(Current.Height) > 36.f || FMath::Abs(Current.Jaw) > 0.65f)
				{
					return TEXT("Local pose out of bounds");
				}
				Previous = Current;
			}
			if (Peak < 1.f || (Phase != ETime::Windup && Gap(Previous, Base) > 0.001f)) { return TEXT("Unfinished pose"); }
		}
		for (int32 I = 0; I < 4; ++I)
		{
			const auto Step = Circle(Key, (I&1) != 0, (I&2) != 0);
			if (!(Step.Range >= 0.f && Step.Range <= 1.f && Step.Pace > 0.f && Step.Pace <= 1.f)) { return TEXT("Invalid orbit"); }
		}
		return nullptr;
	}

	const TCHAR* Keeper(EGloamFoeKind Kind, int32 Frames, int32& Samples)
	{
		using namespace GloamKeeperMotion;
		const int32 Index = GloamGatekeepers::Index(Kind);
		for (int32 Phase = 0; Phase < 3; ++Phase)
		{
			for (float Height : { 0.f, -128.f, 44.f, 397.f })
			{
				const float Travel = Height == 0.f ? 0.f : 0.68f;
				constexpr float Delay = 0.52f, Duration = 2.f;
				auto At = [&](float Seconds)
				{
					return Strike(Index, Phase, Phase != 0, Phase == 1 ? -1.f : 1.f, Seconds, Duration, Delay, Travel, Height);
				};
				auto Size = [](const FSignatureFrame& Frame)
				{
					return FMath::Abs(Frame.Pitch)+FMath::Abs(Frame.Yaw)+FMath::Abs(Frame.Roll)+FMath::Abs(Frame.Lift);
				};
				if (Size(At(0.f)) > 0.001f || Size(At(Duration)) > 0.001f || Size(At(Duration+0.2f)) > 0.001f)
				{
					return TEXT("Interrupted turn leaves an offset");
				}
				if (Travel > 0.f && (Size(At(Delay)) > 0.001f || Size(At(Delay + Travel)) > 0.001f
					|| FMath::Abs(At(Delay + Travel*0.5f).Lift-Height) > 0.01f))
				{
					return TEXT("Launch, apex or landing error");
				}
				float Peak = 0.f;
				for (int32 I = 0; I < 2*Frames; ++I)
				{
					const auto Frame = At(static_cast<float>(I)/Frames);
					++Samples;
					if (!FMath::IsFinite(Size(Frame)) || FMath::Abs(Frame.Roll) > 45.f || FMath::Abs(Frame.Yaw) > 144.f
						|| FMath::Abs(Frame.Pitch) > 40.f || Frame.Lift < -129.f || Frame.Lift > 398.f)
					{
						return TEXT("Invalid signature transform");
					}
					Peak = FMath::Max(Peak, Size(Frame));
				}
				if (Peak < 4.f) { return TEXT("Silent signature"); }
			}
		}
		return nullptr;
	}

	// Action playback is independent of travel. Verify both hands and the
	// frames after each possible stop, including overshooting the final frame.
	const TCHAR* Landing(int32 Attack, int32 Frames)
	{
		for (float Side : { -1.f, 1.f })
		{
			float Peak = 0.f;
			for (int32 I = 0; I <= Frames + 1; ++I)
			{
				const auto Pose = GloamAttackMotion::Sample(Attack, static_cast<float>(I)/Frames, Side);
				const float Total = FMath::Abs(Pose.Height) + FMath::Abs(Pose.Pitch) + FMath::Abs(Pose.Roll) + FMath::Abs(Pose.Yaw);
				if (!FMath::IsFinite(Total) || FMath::Abs(Pose.Height) > 165.f || FMath::Abs(Pose.Yaw) > 60.f)
				{
					return TEXT("Invalid local action pose");
				}
				if ((I == 0 || I >= Frames) && Total > 0.f) { return TEXT("Travel pose remained after landing"); }
				Peak = FMath::Max(Peak, Total);
			}
			if (Peak <= 4.f) { return TEXT("Missing local follow-through"); }
		}
		return nullptr;
	}

	// The first eight pairs have hand-written strikes. The twelve deep pairs
	// precede the ocean forms. Exercise both sides and support lockouts.
	const TCHAR* Earlier(EGloamFoeKind Kind, int32 Frames, int32& Attacks)
	{
		using namespace GloamOuterFoes;
		const int32 First = Kind >= EGloamFoeKind::SiltSkater
			? Slipstream + 2*(GloamIndex(Kind) - GloamIndex(EGloamFoeKind::SiltSkater))
			: Scatter + 2*(GloamIndex(Kind) - GloamIndex(EGloamFoeKind::AshGunner));
		if (const TCHAR* Failure = Landing(First, Frames)) { return Failure; }
		if (const TCHAR* Failure = Landing(First + 1, Frames)) { return Failure; }
		bool bSecond = false;
		int32 Hits[2] = {};
		float RallyLeft = 0.f, Exposed = 0.f;
		auto Run = [&](float Seconds)
		{
			for (float T = 0.f; T < Seconds; T += 1.f / Frames)
			{
				RallyLeft = FMath::Max(0.f, RallyLeft - 1.f / Frames);
				Exposed = FMath::Max(0.f, Exposed - 1.f / Frames);
			}
		};
		for (int32 Pass = 0; Pass < 5; ++Pass)
		{
			for (float Distance : { 110.f, 180.f, 280.f, 380.f, 511.f, 380.f, 840.f, 965.f, 1330.f })
			{
				const bool bReady = RallyLeft <= 0.f;
				if (Pick(Kind, Distance, false, bSecond, bReady).Id != Wait) { return TEXT("Planned through a wall"); }
				const auto Plan = Pick(Kind, Distance, true, bSecond, bReady);
				if (Plan.Id == Wait)
				{
					if (Distance <= 380.f) { return TEXT("Stalled at close range"); }
					Run(0.15f);
					continue;
				}
				if (Plan.Id < First || Plan.Id > First + 1 || Plan.Span <= 0.f || Plan.Rest <= 0.f || Distance > 1200.f)
				{
					return TEXT("Wrong attack or invalid range");
				}
				if (Exposed > 0.f) { return TEXT("Struck while exposed"); }
				const auto* Shape = Pattern(Plan.Id);
				const bool bLine = Shape
					? Shape->Shape == EMark::Line || Shape->Shape == EMark::Rush || Shape->Shape == EMark::Fork
					: Plan.Id == Thrust || Plan.Id == Joust || Plan.Id == Sting || Plan.Id == FreezeWake;
				const float Far = bLine ? GloamFair::OutOfLine(Plan.Radius) : GloamFair::OutOfCircle(Plan.Radius);
				if (Plan.Warning < GloamFair::Needs(Far)) { return TEXT("Unavoidable attack"); }
				Run(Plan.Warning);
				if (Plan.Id == Rally || Plan.Id == CallToArms || Plan.Id == ColdPsalm)
				{
					if (!bReady) { return TEXT("Duplicate support on cooldown"); }
					RallyLeft = Plan.Id == CallToArms ? 8.5f : 10.f;
				}
				switch (Plan.Id)
				{
				case Joust: Exposed = 2.f; break;
				case ShieldDrive: case SawRoll: case BurstPlate: case MidnightDive: case JewelVice: Exposed = 1.96f; break;
				default: break;
				}
				++Attacks;
				++Hits[Plan.Id-First];
				bSecond = !bSecond;
				Run(Plan.Span);
				Run(Plan.Id == Joust || Plan.Id == SawRoll || Plan.Id == ShieldDrive || Plan.Id == BurstPlate ? 1.02f : 0.62f);
				Run(Plan.Rest);
			}
		}
		return Hits[0] >= 2 && Hits[1] >= 2 ? nullptr : TEXT("Missing one of the attack pair");
	}

	bool HasEarlierPair(EGloamFoeKind Kind)
	{
		return (Kind >= EGloamFoeKind::AshGunner && Kind <= EGloamFoeKind::TarLeech)
			|| (Kind >= EGloamFoeKind::SiltSkater && Kind <= EGloamFoeKind::ChoirMask);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAttackMotionTest, "Gloamdelve.Gatekeepers.Motion",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamAttackMotionTest::RunTest(const FString& Parameters)
{
	int32 Samples = 0, Attacks = 0;
	bool bGood = true;
	for (int32 I = 0; I < GloamCount<EGloamFoeKind>(); ++I)
	{
		const auto Kind = static_cast<EGloamFoeKind>(I);
		for (int32 Rate : { 24, 30, 60, 90, 120, 240 })
		{
			const TCHAR* Problem = GloamMotionTests::Character(Kind, Rate, Samples);
			if (!Problem && GloamGatekeepers::IsKeeper(Kind)) { Problem = GloamMotionTests::Keeper(Kind, Rate, Samples); }
			if (!Problem && GloamMotionTests::HasEarlierPair(Kind)) { Problem = GloamMotionTests::Earlier(Kind, Rate, Attacks); }
			if (Problem)
			{
				AddError(FString::Printf(TEXT("%s at %d fps. %s"), *GloamRules::Foe(Kind).Name.ToString(), Rate, Problem));
				bGood = false;
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d pose samples and %d classic attacks"), Samples, Attacks));
	return bGood;
}

#endif
