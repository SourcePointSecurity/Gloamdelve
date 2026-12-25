// See GloamBoxing.h.
#include "GloamBoxing.h"

#include "Math/RandomStream.h"

namespace GloamBoxingLocal
{
	using namespace GloamBoxing;

	constexpr float Spare = 0.08f;                      // on top of what is needed: a frame or two of the pad and the picture

	FBlow Throw(EBlow What, float Size, float Rest, float Slack)
	{
		FBlow Out;
		Out.What = What;
		Out.Size = Size;
		Out.Seconds = LeastSeconds(What, Size) + Spare + Slack;
		Out.Rest = Rest;
		return Out;
	}
}

float GloamBoxing::LeastSeconds(EBlow What, float Size)
{
	float Way = 0.f;
	switch (What)
	{
	case EBlow::Jab:                                    // he stands in its middle
	case EBlow::Straight: Way = Size + HeroWide; break; // and may step to either side
	case EBlow::Round:    Way = Size + HeroWide - (BoWide + HeroWide); break;       // nobody stands nearer to Bo than two bodies
	default:              return 0.8f;
	}
	return React + FMath::Max(0.f, Way) / Pace;
}

int32 GloamBoxing::BlowsOfRound(bool bHard) { return bHard ? 8 : 6; }

TArray<GloamBoxing::FBlow> GloamBoxing::Plan(int32 Seed, bool bHard)
{
	using namespace GloamBoxingLocal;
	TArray<FBlow> Out;
	FRandomStream Rng(Seed);
	for (int32 Round = 0; Round < Rounds; ++Round)
	{
		// Each round is a little quicker than the one before, down to what is needed and never below it.
		const float Slack = (bHard ? 0.12f : 0.3f) * (Rounds - 1 - Round) / static_cast<float>(Rounds - 1);
		const int32 Count = BlowsOfRound(bHard);
		int32 SinceOpen = 0;
		EBlow Last = EBlow::Open;
		int32 Same = 0;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			// An opening after two or three blows, and always one at the end of a round.
			if (Index == Count - 1 || SinceOpen >= 3 || (SinceOpen == 2 && Index < Count - 2 && Rng.FRand() < 0.6f))
			{
				FBlow& One = Out.AddDefaulted_GetRef();
				One.What = EBlow::Open;
				One.Seconds = bHard ? 1.15f : 1.5f;
				One.Size = OpenReach;
				One.Rest = Index == Count - 1 ? 1.6f : 0.5f;
				SinceOpen = 0;
				Last = EBlow::Open;
				continue;
			}
			EBlow What = static_cast<EBlow>(Rng.RandHelper(3));
			Same = What == Last ? Same + 1 : 0;
			if (Same >= 1) { What = static_cast<EBlow>((static_cast<int32>(What) + 1 + Rng.RandHelper(2)) % 3); Same = 0; }
			Last = What;
			const float Size = What == EBlow::Jab ? 105.f : What == EBlow::Straight ? 62.f : 250.f;
			Out.Add(Throw(What, Size, bHard ? 0.18f : 0.32f, Slack));
			++SinceOpen;
		}
	}
	return Out;
}

int32 GloamBoxing::Needed(const FScore& Score, bool bHard) { return FMath::Max(1, bHard ? FMath::CeilToInt32(Score.Openings * 0.75f) : FMath::CeilToInt32(Score.Openings * 0.5f)); }
bool GloamBoxing::IsOut(const FScore& Score) { return Score.Struck > MostStruck; }
bool GloamBoxing::HasWon(const FScore& Score, bool bHard) { return !IsOut(Score) && Score.Used >= Needed(Score, bHard); }

bool GloamBoxing::Lands(const FBlow& Blow, const FVector& BoAt, const FVector& Mark, const FVector& HeroAt)
{
	switch (Blow.What)
	{
	case EBlow::Jab:   return FVector::Dist2D(Mark, HeroAt) < Blow.Size + HeroWide;
	case EBlow::Round: return FVector::Dist2D(BoAt, HeroAt) < Blow.Size + HeroWide;
	case EBlow::Straight:
	{
		const FVector Way = (Mark - BoAt).GetSafeNormal2D();
		const FVector To = HeroAt - BoAt;
		const double Along = To.X * Way.X + To.Y * Way.Y;
		return Along > -HeroWide && Along < RingWide && FMath::Abs(To.X * Way.Y - To.Y * Way.X) < Blow.Size + HeroWide;
	}
	default:           return false;
	}
}
