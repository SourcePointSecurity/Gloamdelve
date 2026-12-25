#include "Rules/GloamPathsWick.h"

#include "GloamRules.h"

#define LOCTEXT_NAMESPACE "GloamPathsWick"

namespace GloamWickWaysLocal
{
	constexpr float CutEvery = 0.26f;         // seconds between two old cuts
	constexpr float CutAverage = 1.32f;       // of the four cuts, the crossed one included

	// ---- Who is caught, by the shape of the blow and by the case.

	float InRound(EGloamWickCase Case, float Radius)
	{
		switch (Case)
		{
		case EGloamWickCase::Ring: return FMath::Clamp(8.f * FMath::Square((Radius + 35.f) / 300.f), 1.f, 8.f);
		case EGloamWickCase::Line: return FMath::Clamp(2.f * (Radius + 35.f) / 200.f, 1.f, 6.f);
		default:                   return 1.f;
		}
	}

	float OnWay(EGloamWickCase Case, float Length, float HalfWidth)
	{
		switch (Case)
		{
		case EGloamWickCase::Ring: return FMath::Clamp(8.f * FMath::Min(Length, 650.f) * 2.f * (HalfWidth + 35.f) / (UE_PI * 90000.f), 1.f, 8.f);
		case EGloamWickCase::Line: return 1.f + FMath::Min(Length / 200.f, 5.f) * FMath::Min((HalfWidth + 35.f) / 135.f, 1.f);
		default:                   return 1.f;
		}
	}

	float InArc(EGloamWickCase Case, float Reach, float Degrees)
	{
		switch (Case)
		{
		case EGloamWickCase::Ring:
			return FMath::Clamp(8.f * FMath::Min((Degrees + 30.f) / 360.f, 1.f) * FMath::Min(FMath::Square((Reach + 35.f) / 300.f), 1.f), 1.f, 8.f);
		case EGloamWickCase::Line: return 1.f + FMath::Clamp((Reach - 170.f) / 300.f, 0.f, 1.f);
		default:                   return 1.f;
		}
	}

	float Pick(EGloamWickCase Case, float One, float Ring, float Line)
	{
		return Case == EGloamWickCase::One ? One : (Case == EGloamWickCase::Ring ? Ring : Line);
	}

	// So many foes, each of whom takes this share of what the one before him took.
	float Fading(float Foes, float Share)
	{
		float Sum = 0.f;
		for (float Part = 1.f; Foes > 0.f; Foes -= 1.f, Part *= Share)
		{
			Sum += Part * FMath::Min(Foes, 1.f);
		}
		return Sum;
	}

	// A Gutter Out is worth what it makes of the next blow: here one of four times the weapon at rank 6.
	float Opening(int32 Rank)
	{
		return 4.f * (1.f + 0.11f * (Rank - 1)) / 1.55f;
	}

	float OldWorth(EGloamSpell Spell, int32 Rank, EGloamWickCase Case)
	{
		const bool bTen = Rank >= 10;
		switch (Spell)
		{
		case EGloamSpell::WickCut:       return InArc(Case, 170.f, 110.f) * (bTen ? 1.1f : 1.f);
		case EGloamSpell::FlickerStep:   return bTen ? 2.f : 1.f;
		case EGloamSpell::LampToss:      return (Case == EGloamWickCase::One ? 6.f : 5.f * InRound(Case, 160.f) * 0.7f + 2.f) * (bTen ? 1.6f : 1.f);
		case EGloamSpell::HeelTurn:      return Pick(Case, 1.5f, 3.f, 2.2f) * 1.45f;
		case EGloamSpell::GutterOut:     return Opening(Rank) * ((2.f + 0.06f * (Rank - 1)) * 1.5f - 1.f);
		case EGloamSpell::HookAndPull:   return Pick(Case, 1.f, 2.5f, 1.5f) + (bTen ? Pick(Case, 0.83f, 1.6f, 1.2f) : 0.f);
		case EGloamSpell::ThousandWicks: return 14.f + (bTen ? 3.6f * InRound(Case, 260.f) : 0.f);
		case EGloamSpell::LastLight:     return Pick(Case, 2.f, 3.9f, 3.9f) + (bTen ? 0.6f * (InRound(Case, 400.f) - 1.f) : 0.f);
		default:                         return 1.f;
		}
	}

	float NewWorth(const FGloamPathInfo& Row, int32 Rank, EGloamWickCase Case)
	{
		const FGloamWickWay W = GloamWickWays::Of(Row.Id, Rank);
		const bool bTen = Rank >= 10;
		const float Lamps = bTen ? 1.6f : 1.f;
		const bool bFirst = Row.Path == 1;
		switch (Row.Spell)
		{
		case EGloamSpell::WickCut:
		{
			if (!bFirst)
			{
				const float Crowd = InArc(EGloamWickCase::Ring, W.Reach, W.Degrees) * (0.6f * W.Main + 0.4f * W.Side);
				return Pick(Case, W.Side, Crowd, 0.5f * W.Main + W.Side) * CutEvery / W.Every * (bTen ? 1.07f : 1.f);
			}
			// Ten seconds on one foe, and whoever stands beside him takes plain cuts.
			constexpr int32 Cuts = 38;
			const int32 Each = bTen ? 2 : 1;
			float Sum = 0.f;
			for (int32 Hit = 0; Hit < Cuts * Each; ++Hit)
			{
				Sum += (1.f + FMath::Min(static_cast<float>(Hit), W.Most) * W.Growth) / (Cuts * Each);
			}
			return (Sum + InArc(Case, W.Reach, W.Degrees) - 1.f) * (bTen ? 1.05f : 1.f);
		}
		case EGloamSpell::FlickerStep:
			if (bFirst)
			{
				return W.Main * (bTen ? 2.f : 1.f) + W.Side * Fading(OnWay(Case, 350.f, W.Radius), W.Growth);
			}
			// The last part is what the blows of its friends do to it.
			return Pick(Case, W.Side, W.Main + (bTen ? 0.6f : 0.45f), W.Main + (bTen ? 0.25f : 0.2f));
		case EGloamSpell::LampToss:
			if (bFirst)
			{
				return W.Main * (W.Count + W.Side) * Pick(Case, 1.f, 0.75f, 0.9f) * InRound(Case, W.Radius) * Lamps;
			}
			return (W.Seconds / W.Every * W.Main * Pick(Case, 0.9f * W.Side, 0.95f, 0.75f) + W.Third * InRound(Case, 160.f)) * Lamps;
		case EGloamSpell::HeelTurn:
		{
			if (bFirst)
			{
				return W.Main * Pick(Case, 1.5f, 3.f, 2.2f) + W.Side * 1.45f * Pick(Case, 2.f, 3.5f, 2.8f);
			}
			const float Foes = Case == EGloamWickCase::Line ? 3.f : FMath::Min(OnWay(Case, W.Reach, W.Radius), static_cast<float>(W.Count));
			return (2.f * W.Main + (Foes - 1.f) * W.Side) * 1.45f;
		}
		case EGloamSpell::GutterOut:
			if (bFirst)
			{
				const float Blow = Opening(Rank) * (0.5f + W.Main);
				return Blow + W.Third * 0.05f * Opening(Rank) + (bTen ? Pick(Case, 0.f, 0.35f, 0.35f) * Blow : 0.f);
			}
			// One foe of each cut is struck again, and a tenth more comes from stabs.
			return W.Seconds / CutEvery * CutAverage * 0.7f * (1.f + 0.1f * (Rank - 1)) * W.Main * 1.09f + W.Third * InRound(Case, W.Radius);
		case EGloamSpell::HookAndPull:
			if (bFirst)
			{
				// A crossed cut instead of a plain one after each flight.
				return 2.f * (W.Main + W.Side * (InRound(Case, W.Radius) - 1.f)) + (bTen ? 0.98f * Pick(Case, 1.f, 1.45f, 1.f) : 0.f);
			}
			if (Case == EGloamWickCase::One)
			{
				return OldWorth(Row.Spell, Rank, Case);          // nobody to tie it to: the old hook
			}
			return W.Count * W.Main + W.Side / 0.3f * Pick(Case, 0.f, 1.2f, 0.75f) * Lamps;
		case EGloamSpell::ThousandWicks:
		{
			if (bFirst)
			{
				const int32 Foes = Case == EGloamWickCase::One ? 1 : (Case == EGloamWickCase::Ring ? 7 : 6);
				return GloamWickWays::LineShare(W, Foes) * Foes * Pick(Case, 2.f, 1.3f, 1.4f) + W.Third * InRound(Case, 260.f);
			}
			// It rests for less time than the old one, so it comes round more often.
			constexpr float Rest = 15.2f;
			const float Last = W.Side * 2.f * (W.Radius > 0.f ? InRound(Case, W.Radius) : 1.f);
			return (W.Seconds / W.Every * W.Main + Last) * Rest / (W.Seconds + Row.Numbers.Cooldown * Rest);
		}
		case EGloamSpell::LastLight:
			if (bFirst)
			{
				const float Lights = Case == EGloamWickCase::One ? W.Most : W.Count + (bTen ? 1.5f : 1.f);
				return Lights * W.Main * (1.f + (InRound(Case, W.Radius) - 1.f) * W.Side);
			}
			return W.Most * (1.f + (InRound(Case, W.Radius) - 1.f) * W.Side);
		default:
			return 0.f;
		}
	}
}

FGloamWickWay GloamWickWays::Of(FName Id, int32 Rank)
{
	const float K = static_cast<float>(FMath::Clamp(Rank - GloamPaths::FirstRank, 0, 14));
	const bool bTen = Rank >= 10;
	FGloamWickWay W;
	if (Id == FName(TEXT("CrossedWicks")))
	{
		W.Main = 1.f;
		W.Side = 0.50f;                // rank 10 at 60 Flow: each of the two cuts
		W.Growth = 0.024f + 0.0001f * K;     // for each hit on the same foe
		W.Most = 12.f;                 // hits that count
		W.Seconds = 2.f;               // kept so long without a hit
		W.Reach = 125.f;
		W.Degrees = 80.f;
	}
	else if (Id == FName(TEXT("LongWick")))
	{
		W.Main = 0.90f;
		W.Side = 1.22f + 0.002f * K;   // at the tip
		W.Radius = 90.f;               // length of the tip
		W.Reach = 320.f;
		W.Degrees = 50.f;
		W.Every = 0.34f;
		W.Third = 160.f;               // how far the fourth cut pulls small foes
	}
	else if (Id == FName(TEXT("TheWayBack")))
	{
		W.Main = 0.75f;                // also of the double at rank 10
		W.Side = (bTen ? 0.60f : 0.34f) + 0.003f * K;     // on the way back
		W.Growth = 0.5f;               // each further foe on that way takes so much of what the one before him took
		W.Radius = 60.f;
		W.Seconds = 3.f;
	}
	else if (Id == FName(TEXT("ChangedPlaces")))
	{
		W.Main = bTen ? 1.7f : 0.8f;   // whoever changes places. The blow of the old double at rank 10 is in it
		W.Side = bTen ? 2.2f : 1.2f;   // large ones, from behind
		W.Growth = 2.f;                // what the blows of other foes do to the dazed one
		W.Seconds = 1.f + 0.03f * K;   // dazed
		W.Rest = 1.f;                  // the double, from rank 10
		W.Reach = 750.f;
	}
	else if (Id == FName(TEXT("KickedLamp")))
	{
		W.Main = 1.7f + 0.004f * K;    // a burst
		W.Side = 0.5f;                 // of that, for the one after it has come back
		W.Count = 3;
		W.Seconds = 6.f;
		W.Reach = 650.f;
		W.Radius = 170.f;
		W.Speed = 1500.f;
	}
	else if (Id == FName(TEXT("HungLamp")))
	{
		W.Main = 0.50f + 0.002f * K;   // a tongue of flame
		W.Side = 0.5f;                 // of that, when there is nobody else to leap to
		W.Third = 1.7f;                // when it falls
		W.Every = 0.25f;
		W.Seconds = 4.5f + 0.03f * K;
		W.Reach = 380.f;
		W.Radius = 280.f;
		W.Rest = 160.f;                // radius of the fall
	}
	else if (Id == FName(TEXT("KnivesHome")))
	{
		W.Main = 0.62f;
		W.Side = 0.62f + 0.002f * K;   // on the way home
		W.Seconds = 4.f;
		W.Radius = 40.f;
		W.Speed = 2400.f;
	}
	else if (Id == FName(TEXT("OverTheShoulder")))
	{
		W.Main = 0.80f + 0.003f * K;   // each of the two knives for the foe that is leapt over
		W.Side = 0.45f + 0.003f * K;   // the one knife for everybody else
		W.Count = 5;
		W.Reach = 450.f;
		W.Radius = 200.f;
		W.Seconds = 0.2f;              // safe
	}
	else if (Id == FName(TEXT("LongDark")))
	{
		W.Main = 0.75f + 0.04f * K;    // added to the damage of a crit
		W.Third = 30.f;                // Flow
		W.Seconds = 6.f + 0.15f * K;
		W.Speed = 1.15f;               // of the pace
		W.Rest = 3.f;                  // the second darkness, rank 10
	}
	else if (Id == FName(TEXT("SecondShadow")))
	{
		W.Main = 0.37f + 0.005f * K;   // of the cut that it repeats
		W.Third = bTen ? 0.65f : 0.f;  // in W, the last cut
		W.Seconds = 5.f + 0.1f * K;
		W.Radius = 200.f;
	}
	else if (Id == FName(TEXT("SwingLine")))
	{
		W.Main = 0.60f + 0.003f * K;   // the kick
		W.Side = 0.25f;                // for the others around
		W.Reach = 1000.f;
		W.Radius = 180.f;
		W.Speed = 1500.f;
		W.Seconds = 0.15f;             // safe
	}
	else if (Id == FName(TEXT("TwoHooks")))
	{
		W.Main = 0.55f + 0.002f * K;   // the crash, each
		W.Side = 0.30f;                // of the harm done to one, for the others
		W.Count = bTen ? 3 : 2;
		W.Seconds = 5.f + 0.1f * K;
		W.Reach = 500.f;
	}
	else if (Id == FName(TEXT("OneLongLine")))
	{
		W.Main = 7.6f + 0.04f * K;     // one foe, one crossing
		W.Growth = 0.55f;              // the light is shared: see LineShare
		W.Third = bTen ? 3.f : 0.f;    // at the end of the line, radius 260
		W.Count = 2;                   // crossings that count
		W.Seconds = 1.8f;
		W.Radius = 90.f;
		W.Speed = 820.f;
	}
	else if (Id == FName(TEXT("AllForOne")))
	{
		W.Main = 0.45f + 0.002f * K;
		W.Side = bTen ? 1.7f : 0.8f;   // the last cut; twice that when no Flow is left
		W.Radius = bTen ? 200.f : 0.f; // of the last cut
		W.Every = 0.11f;
		W.Seconds = 3.f;
		W.Rest = 22.f;                 // Flow for each second
		W.Growth = 0.5f;               // share of harm that is kept off the hero
	}
	else if (Id == FName(TEXT("ShortFuse")))
	{
		W.Main = (bTen ? 0.46f : 0.40f) + 0.001f * K;
		W.Side = bTen ? 0.15f : 0.12f; // of the burst, for those around
		W.Radius = bTen ? 300.f : 180.f;
		W.Reach = 340.f;               // around the foe it is thrown at
		W.Seconds = 1.6f;
		W.Count = 8;
		W.Most = 3.f;                  // lights on one foe
		W.Third = 6.f;                 // handed on so often
	}
	else if (Id == FName(TEXT("SlowCandle")))
	{
		W.Main = 0.4f;
		W.Growth = 0.45f;              // of all harm meanwhile
		W.Most = 2.5f + 0.004f * K;    // together no more than this
		W.Side = bTen ? 0.2f : 0.15f;  // for those around
		W.Radius = bTen ? 400.f : 180.f;
		W.Seconds = 8.f;
		W.Rest = 2.f;                  // before the hand can put it out
	}
	return W;
}

void GloamWickWays::AddRows(TArray<FGloamPathInfo>& Rows)
{
	// Damage stays 1 where the class of the path takes its shares from Of. The two numbers below are those that the old skill's code reads.
	const auto Put = [&Rows](EGloamSpell Spell, int32 Path, const TCHAR* Id, EGloamPathWay Way, const FText& Name, const FText& Blurb) -> FGloamPathNumbers&
	{
		FGloamPathInfo& Row = Rows.AddDefaulted_GetRef();
		Row.Spell = Spell;
		Row.Path = Path;
		Row.Id = FName(Id);
		Row.Name = Name;
		Row.Blurb = Blurb;
		Row.Way = Way;
		return Row.Numbers;
	};
	const auto Tuned = [](const TCHAR* Id) { return Of(FName(Id), GloamPaths::FirstRank); };

	// ---- Wick Cut
	{
		FGloamPathNumbers& N = Put(EGloamSpell::WickCut, 1, TEXT("CrossedWicks"), EGloamPathWay::Old, LOCTEXT("CrossedWicks", "Crossed Wicks"),
			LOCTEXT("CrossedWicksBlurb", "Stay close to one foe. Each cut bites deeper."));
		N.Range = Tuned(TEXT("CrossedWicks")).Reach / 170.f;
	}
	{
		FGloamPathNumbers& N = Put(EGloamSpell::WickCut, 2, TEXT("LongWick"), EGloamPathWay::Old, LOCTEXT("LongWick", "Long Wick"),
			LOCTEXT("LongWickBlurb", "The knives fly on burning cords. You cut from further away."));
		N.Range = Tuned(TEXT("LongWick")).Reach / 170.f;
		N.Cooldown = Tuned(TEXT("LongWick")).Every / GloamWickWaysLocal::CutEvery;
	}

	// ---- Flicker Step
	{
		FGloamPathNumbers& N = Put(EGloamSpell::FlickerStep, 1, TEXT("TheWayBack"), EGloamPathWay::Old, LOCTEXT("TheWayBack", "The Way Back"),
			LOCTEXT("TheWayBackBlurb", "A small light stays where you were. Press again to be there."));
		N.Damage = Tuned(TEXT("TheWayBack")).Main;             // the first half is the old step
	}
	{
		FGloamPathNumbers& N = Put(EGloamSpell::FlickerStep, 2, TEXT("ChangedPlaces"), EGloamPathWay::Old, LOCTEXT("ChangedPlaces", "Changed Places"),
			LOCTEXT("ChangedPlacesBlurb", "You and the foe change places."));
		N.Range = Tuned(TEXT("ChangedPlaces")).Reach / 700.f;
	}

	// ---- Lamp Toss
	{
		FGloamPathNumbers& N = Put(EGloamSpell::LampToss, 1, TEXT("KickedLamp"), EGloamPathWay::Old, LOCTEXT("KickedLamp", "Kicked Lamp"),
			LOCTEXT("KickedLampBlurb", "The lamp lies there. Strike it, and it flies and bursts."));
		N.Radius = Tuned(TEXT("KickedLamp")).Radius / 160.f;
	}
	{
		FGloamPathNumbers& N = Put(EGloamSpell::LampToss, 2, TEXT("HungLamp"), EGloamPathWay::Old, LOCTEXT("HungLamp", "Hung Lamp"),
			LOCTEXT("HungLampBlurb", "The lamp hangs in the air and answers your cuts."));
		N.Radius = Tuned(TEXT("HungLamp")).Radius / 160.f;
	}

	// ---- Heel Turn
	Put(EGloamSpell::HeelTurn, 1, TEXT("KnivesHome"), EGloamPathWay::Old, LOCTEXT("KnivesHome", "Knives Home"),
		LOCTEXT("KnivesHomeBlurb", "The knives stay where they land. Press again to call them home."));
	Put(EGloamSpell::HeelTurn, 2, TEXT("OverTheShoulder"), EGloamPathWay::Old, LOCTEXT("OverTheShoulder", "Over the Shoulder"),
		LOCTEXT("OverTheShoulderBlurb", "You leap over the foe and drop knives as you pass."));

	// ---- Gutter Out
	Put(EGloamSpell::GutterOut, 1, TEXT("LongDark"), EGloamPathWay::Old, LOCTEXT("LongDark", "Long Dark"),
		LOCTEXT("LongDarkBlurb", "Unseen for long, until you strike."));
	Put(EGloamSpell::GutterOut, 2, TEXT("SecondShadow"), EGloamPathWay::Old, LOCTEXT("SecondShadow", "Second Shadow"),
		LOCTEXT("SecondShadowBlurb", "Your shadow stands up and fights beside you."));

	// ---- Hook and Pull
	Put(EGloamSpell::HookAndPull, 1, TEXT("SwingLine"), EGloamPathWay::Old, LOCTEXT("SwingLine", "Swing Line"),
		LOCTEXT("SwingLineBlurb", "The hook takes anything: a wall, a pillar, a foe. You fly to it."));
	Put(EGloamSpell::HookAndPull, 2, TEXT("TwoHooks"), EGloamPathWay::Old, LOCTEXT("TwoHooks", "Two Hooks"),
		LOCTEXT("TwoHooksBlurb", "Two foes, one chain."));

	// ---- Thousand Wicks
	Put(EGloamSpell::ThousandWicks, 1, TEXT("OneLongLine"), EGloamPathWay::Old, LOCTEXT("OneLongLine", "One Long Line"),
		LOCTEXT("OneLongLineBlurb", "You run a line of light. It cuts when you stop."));
	{
		// Way stays Old: the sums of GloamPaths::Against know nothing of a gauge that is empty after three seconds.
		FGloamPathNumbers& N = Put(EGloamSpell::ThousandWicks, 2, TEXT("AllForOne"), EGloamPathWay::Old, LOCTEXT("AllForOne", "All for One"),
			LOCTEXT("AllForOneBlurb", "Stay with one foe as long as your Flow lasts."));
		N.Mana = 0.5f;                 // 20 Flow to begin with; then see Of
		N.Cooldown = 0.65f;            // from letting go
	}

	// ---- Last Light
	Put(EGloamSpell::LastLight, 1, TEXT("ShortFuse"), EGloamPathWay::Old, LOCTEXT("ShortFuse", "Short Fuse"),
		LOCTEXT("ShortFuseBlurb", "A quick mark on many. Who falls hands it on."));
	Put(EGloamSpell::LastLight, 2, TEXT("SlowCandle"), EGloamPathWay::Old, LOCTEXT("SlowCandle", "Slow Candle"),
		LOCTEXT("SlowCandleBlurb", "One long mark that drinks all you do. Press again to blow it out."));
}

int32 GloamWickWays::Passes(const TArray<FVector>& Way, const FVector& Spot, float HalfWidth)
{
	if (Way.Num() == 1)
	{
		return FVector::Dist2D(Way[0], Spot) <= HalfWidth ? 1 : 0;
	}
	int32 Count = 0;
	bool bInside = false;
	for (int32 Index = 1; Index < Way.Num(); ++Index)
	{
		const FVector Flat(Spot.X, Spot.Y, Way[Index].Z);
		const FVector From(Way[Index - 1].X, Way[Index - 1].Y, Flat.Z);
		const double Gap = FVector::Dist2D(FMath::ClosestPointOnSegment(Flat, From, Way[Index]), Flat);
		if (!bInside && Gap <= HalfWidth)
		{
			bInside = true;
			++Count;
		}
		else if (bInside && Gap > HalfWidth * 1.35)
		{
			bInside = false;
		}
	}
	return Count;
}

float GloamWickWays::LineShare(const FGloamWickWay& Way, int32 Foes)
{
	return Way.Main / (1.f + Way.Growth * FMath::Max(Foes - 1, 0));
}

float GloamWickWays::Worth(EGloamSpell Spell, int32 Path, int32 Rank, EGloamWickCase Case)
{
	using namespace GloamWickWaysLocal;
	const FGloamPathInfo& Row = GloamPaths::Row(Spell, Path);
	return Row.Path == 0 ? 1.f : NewWorth(Row, Rank, Case) / FMath::Max(OldWorth(Spell, Rank, Case), 0.01f);
}

#undef LOCTEXT_NAMESPACE
