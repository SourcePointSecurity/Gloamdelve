#include "Rules/GloamPathRowsWizard.h"

#include "GloamRules.h"

#define LOCTEXT_NAMESPACE "GloamPathsWizard"

namespace GloamWizardWaysLocal
{
	constexpr float DartPeriod = 0.42f;       // seconds between two old darts
	constexpr float BurnOfStar = 3.f;         // W that the burning ground of the old star does to a foe that stays in it

	float Grown(int32 Rank)
	{
		return static_cast<float>(FMath::Clamp(Rank - GloamPaths::FirstRank, 0, GloamConst::MaxRank - GloamPaths::FirstRank));
	}

	float ByCase(EGloamWizardCase Case, float One, float Ring, float Line)
	{
		return Case == EGloamWizardCase::One ? One : (Case == EGloamWizardCase::Ring ? Ring : Line);
	}

	// Foes that a circle around them or around the hero catches.
	float Caught(EGloamWizardCase Case, float Radius)
	{
		return ByCase(Case, 1.f, FMath::Clamp(8.f * FMath::Square((Radius + 35.f) / 300.f), 1.f, 8.f),
			FMath::Clamp(2.f * (Radius + 35.f) / 200.f, 1.f, 6.f));
	}

	// A chain that loses 8% with each jump.
	float Chain(float Foes)
	{
		return (1.f - FMath::Pow(0.92f, Foes)) / 0.08f;
	}
}

FGloamWizardWay GloamWizardWays::Of(FName Id, int32 Rank)
{
	const float K = GloamWizardWaysLocal::Grown(Rank);
	const bool bTen = Rank >= 10;
	FGloamWizardWay W;
	if (Id == FName(TEXT("WaxSeals")))
	{
		W.Main = 0.80f;                // the dart
		W.Side = 0.50f + 0.006f * K;   // each seal, when it breaks
		W.Third = 0.5f;                // Broad: share of the burst that those beside the foe take
		W.Count = Rank >= 15 ? 6 : 5;  // seals on one foe
		W.Most = bTen ? 4 : 0;         // every so many hits leave two seals
		W.Seconds = 6.f;
		W.Radius = 90.f;               // with a Broad lens only
	}
	else if (Id == FName(TEXT("MothKeeping")))
	{
		W.Main = 1.08f + 0.005f * K;
		W.Side = 0.6f;                 // share of that for the second foe
		W.Third = bTen ? 0.25f : 0.f;  // the burst of each moth of a full five
		W.Count = 5;
		W.Every = 0.38f;               // one moth
		W.Rest = 1.5f;                 // a full five waits so long
		W.Reach = 1400.f;
		W.Radius = 120.f;
		W.Speed = 950.f;
		W.Turn = 220.f;
	}
	else if (Id == FName(TEXT("StandingWave")))
	{
		W.Main = 0.38f;                // a touch; the design has 0.6, but a foe that keeps coming takes three
		W.Third = bTen ? 0.6f : 0.f;   // the ring at the end
		W.Most = 3;                    // touches of one foe that hurt
		W.Seconds = 3.5f + 0.1f * K;
		W.Every = 1.f;
		W.Radius = 370.f;
		W.Reach = 260.f;               // the ring at the end runs so far beyond the wall
		W.Push = 500.f;
	}
	else if (Id == FName(TEXT("Breaker")))
	{
		W.Main = 0.75f;
		W.Side = 0.50f + 0.003f * K;   // against a wall
		W.Third = bTen ? 0.5f : 0.f;   // share of the second wave
		W.Rest = 0.5f;                 // after which it follows
		W.Wide = 540.f;
		W.Reach = 1100.f;
		W.Speed = 1000.f;
	}
	else if (Id == FName(TEXT("TiedLine")))
	{
		W.Main = 0.138f + 0.0004f * K; // each beat
		W.Count = Rank >= 14 ? 4 : 3;
		W.Seconds = 3.f;
		W.Every = 0.3f;
		W.Wide = 45.f;                 // half its width
		W.Reach = 1000.f;              // it breaks beyond that
	}
	else if (Id == FName(TEXT("Homeward")))
	{
		W.Main = 0.75f;
		W.Count = 9;                   // jumps
		W.Most = 8;                    // foes that count
		W.Bonus = 0.08f + 0.001f * K;  // for the next skill, for each foe
		W.Seconds = 4.f;               // within which that has to come
		W.Reach = 550.f;
	}
	else if (Id == FName(TEXT("DeepWater")))
	{
		W.Main = 1.f;
		W.Side = 1.20f;                // near the middle
		W.Seconds = 8.f;
		W.Every = 0.5f;
		W.Radius = 170.f;
		W.Wide = 80.f;                 // the middle
		W.Hold = 1.6f + 0.05f * K;
		W.Most = bTen ? 4 : 0;
	}
	else if (Id == FName(TEXT("Shallows")))
	{
		W.Main = 0.52f;                // the design has 0.35, which is under half of the old skill against one foe
		W.Seconds = 8.f;
		W.Every = 0.5f;
		W.Radius = 520.f;
		W.Wide = bTen ? 200.f : 0.f;   // the splash of a fall
		W.Walk = 1.20f + 0.005f * K;
	}
	else if (Id == FName(TEXT("StandingPane")))
	{
		W.Side = 0.27f;                // the hero's own ward, as a share of the old one
		W.Main = 1.05f;                // health of the pane, the same way
		W.Seconds = 6.f + 0.1f * K;
		W.Wide = 340.f;
		W.Reach = 130.f;               // in front of the hero
		W.Bonus = 0.18f + 0.004f * K + (bTen ? 0.08f : 0.f);
	}
	else if (Id == FName(TEXT("BrittleWard")))
	{
		W.Side = 0.53f;                // its ward, as a share of the old one
		W.Seconds = 5.f;
		W.Low = 1.2f;
		W.High = 4.f + 0.1f * K;
		W.Third = 0.5f;                // of the burst when nobody sets it off
		W.Radius = 300.f;
	}
	else if (Id == FName(TEXT("HungStar")))
	{
		W.Side = 0.55f;                // at once
		W.Main = 1.08f;                // fully grown
		W.Rest = 3.f;                  // seconds that takes
		W.Seconds = 4.f;               // then it falls by itself
		W.Every = 0.35f;               // the fall
		W.Radius = 220.f;
		W.Wide = 330.f;                // fully grown
		W.Burn = 0.5f;
		W.Hold = bTen ? 160.f : 0.f;   // cm: under it every hit is a critical one
	}
	else if (Id == FName(TEXT("StarRain")))
	{
		W.Main = 0.185f;
		W.Third = bTen ? 0.24f : 0.f;  // the last star
		W.Count = 7;
		W.Every = 0.3f;
		W.Radius = 215.f;
		W.Wide = 260.f;                // the last star
		W.Speed = 900.f;               // how fast the place moves
		W.Burn = 0.12f;
		W.Seconds = 1.5f;              // that a star burns
		W.Walk = 0.6f;
	}
	else if (Id == FName(TEXT("BreathingOrbit")))
	{
		W.Main = 0.80f;                // a pass on the wide orbit
		W.Every = 1.f;
		W.Side = 0.76f + 0.004f * K;   // a beat on the close one
		W.Hold = 0.45f;                // seconds between two of those
		W.Third = bTen ? 1.f : 0.f;    // the moons fly out at the end
		W.Wide = 400.f;
		W.Radius = 120.f;
		W.Count = 4;
		W.Seconds = 12.f;
		W.Rest = 0.6f;                 // between two presses
	}
	else if (Id == FName(TEXT("AppointedMoons")))
	{
		W.Main = 0.49f + 0.0005f * K;
		W.Side = 0.5f;                 // share of a second moon on the same foe
		W.Third = bTen ? 1.f : 0.f;    // the burst where its foe fell
		W.Count = 4;
		W.Seconds = 12.f;
		W.Every = 0.5f;
		W.Reach = 900.f;
		W.Radius = 160.f;
		W.Bonus = 0.15f;               // the foe deals this much less
		W.Speed = 1300.f;
	}
	return W;
}

void GloamWizardWays::AddRows(TArray<FGloamPathInfo>& Rows)
{
	const auto Put = [&Rows](EGloamSpell Spell, int32 Path, const TCHAR* Id, const FText& Name, const FText& Blurb) -> FGloamPathNumbers&
	{
		FGloamPathInfo& Row = Rows.AddDefaulted_GetRef();
		Row.Spell = Spell;
		Row.Path = Path;
		Row.Id = FName(Id);
		Row.Name = Name;
		Row.Blurb = Blurb;
		return Row.Numbers;
	};

	// The damage stays that of the old skill here, because a path has blows of several kinds and Of has a share for each. Only the
	// dart of Wax Seals is the old one, so it is made weaker right here.
	{
		FGloamPathNumbers& N = Put(EGloamSpell::LampDart, 1, TEXT("WaxSeals"), LOCTEXT("WaxSeals", "Wax Seals"),
			LOCTEXT("WaxSealsBlurb", "Each dart leaves a seal of hot wax on its foe. The first hit of any other skill breaks all of them at once."));
		N.Damage = Of(TEXT("WaxSeals"), GloamPaths::FirstRank).Main;
		N.Radius = 0.f;                // no fourth dart that bursts
	}
	{
		const FGloamWizardWay Way = Of(TEXT("MothKeeping"), GloamPaths::FirstRank);
		FGloamPathNumbers& N = Put(EGloamSpell::LampDart, 2, TEXT("MothKeeping"), LOCTEXT("MothKeeping", "Moth Keeping"),
			LOCTEXT("MothKeepingBlurb", "Hold the button to gather up to five moths of light around you. Let go, and they find their foes by themselves, even round a corner."));
		N.Cooldown = Way.Every / GloamWizardWaysLocal::DartPeriod;
	}
	Put(EGloamSpell::TidalRing, 1, TEXT("StandingWave"), LOCTEXT("StandingWave", "Standing Wave"),
		LOCTEXT("StandingWaveBlurb", "A round wall of water stands around the place where you cast it. Foes are thrown back from it, and shots that cross it lose half their harm. You walk through."));
	Put(EGloamSpell::TidalRing, 2, TEXT("Breaker"), LOCTEXT("Breaker", "Breaker"),
		LOCTEXT("BreakerBlurb", "One broad wave runs where you aim and takes foes along. If it meets a wall, they meet it too."));

	Put(EGloamSpell::VoltTether, 1, TEXT("TiedLine"), LOCTEXT("TiedLine", "Tied Line"),
		LOCTEXT("TiedLineBlurb", "The cord stays taut for three seconds, from you to one foe and on to the next. Walk so that it cuts through the others. It breaks if they get too far away."));
	{
		FGloamPathNumbers& N = Put(EGloamSpell::VoltTether, 2, TEXT("Homeward"), LOCTEXT("Homeward", "Homeward"),
			LOCTEXT("HomewardBlurb", "The first foe must be close. The cord leaps on and comes back to your hand, and your next other skill is stronger for each foe it found."));
		N.Range = Of(TEXT("Homeward"), GloamPaths::FirstRank).Reach / 900.f;
	}
	{
		FGloamPathNumbers& N = Put(EGloamSpell::StillPool, 1, TEXT("DeepWater"), LOCTEXT("DeepWater", "Deep Water"),
			LOCTEXT("DeepWaterBlurb", "A small, deep hole. It holds each foe that steps in for a moment and wears it down fast, fastest in the middle."));
		N.Radius = Of(TEXT("DeepWater"), GloamPaths::FirstRank).Radius / 300.f;
	}
	{
		FGloamPathNumbers& N = Put(EGloamSpell::StillPool, 2, TEXT("Shallows"), LOCTEXT("Shallows", "Shallows"),
			LOCTEXT("ShallowsBlurb", "Thin water over half a room. It does less harm, but foes are soaked for long, and you run faster on it."));
		N.Radius = Of(TEXT("Shallows"), GloamPaths::FirstRank).Radius / 300.f;
	}

	Put(EGloamSpell::LensWard, 1, TEXT("StandingPane"), LOCTEXT("StandingPane", "Standing Pane"),
		LOCTEXT("StandingPaneBlurb", "A pane of glass stands before you. Foes cannot pass it and their shots fly back, but your spells go through and come out stronger. Your own ward is small."));
	Put(EGloamSpell::LensWard, 2, TEXT("BrittleWard"), LOCTEXT("BrittleWard", "Brittle Ward"),
		LOCTEXT("BrittleWardBlurb", "A thinner ward. Press again and it bursts, harder the more it has taken. If nobody sets it off, it bursts at half strength."));
	Put(EGloamSpell::Lodestar, 1, TEXT("HungStar"), LOCTEXT("HungStar", "Hung Star"),
		LOCTEXT("HungStarBlurb", "The star hangs over the place and grows heavier. Press again and it falls."));
	Put(EGloamSpell::Lodestar, 2, TEXT("StarRain"), LOCTEXT("StarRain", "Star Rain"),
		LOCTEXT("StarRainBlurb", "Seven small stars, one after another. Lead them with the right stick while they fall."));
	Put(EGloamSpell::LittleOrrery, 1, TEXT("BreathingOrbit"), LOCTEXT("BreathingOrbit", "Breathing Orbit"),
		LOCTEXT("BreathingOrbitBlurb", "Press again to send the moons out wide or to draw them in close. Wide they touch many, close they grind."));
	Put(EGloamSpell::LittleOrrery, 2, TEXT("AppointedMoons"), LOCTEXT("AppointedMoons", "Appointed Moons"),
		LOCTEXT("AppointedMoonsBlurb", "Each moon takes a foe of its own, circles it and hampers it. When that foe falls, it looks for another."));
}

float GloamWizardWays::StarShare(const FGloamWizardWay& Way, float Hung)
{
	return FMath::Lerp(Way.Side, Way.Main, FMath::Clamp(Hung / FMath::Max(Way.Rest, 0.01f), 0.f, 1.f));
}

float GloamWizardWays::StarReach(const FGloamWizardWay& Way, float Hung)
{
	return FMath::Lerp(Way.Radius, Way.Wide, FMath::Clamp(Hung / FMath::Max(Way.Rest, 0.01f), 0.f, 1.f));
}

float GloamWizardWays::BurstShare(const FGloamWizardWay& Way, float Used)
{
	return FMath::Lerp(Way.Low, Way.High, FMath::Clamp(Used, 0.f, 1.f));
}

bool GloamWizardWays::LensWorks(FName Id, EGloamLens Lens)
{
	const auto Is = [Id](const TCHAR* Name) { return Id == FName(Name); };
	switch (Lens)
	{
	case EGloamLens::Broad:
		return !Is(TEXT("Homeward")) && !Is(TEXT("StandingPane")) && !Is(TEXT("BrittleWard"));
	case EGloamLens::Split:
		return Is(TEXT("WaxSeals")) || Is(TEXT("MothKeeping")) || Is(TEXT("TiedLine")) || Is(TEXT("Homeward")) || Is(TEXT("StarRain"))
			|| Is(TEXT("BreathingOrbit")) || Is(TEXT("AppointedMoons"));
	case EGloamLens::Gather:
		return !Is(TEXT("WaxSeals")) && !Is(TEXT("MothKeeping")) && !Is(TEXT("Homeward")) && !Is(TEXT("StandingPane")) && !Is(TEXT("BrittleWard"))
			&& !Is(TEXT("BreathingOrbit")) && !Is(TEXT("AppointedMoons"));
	case EGloamLens::Echo:
		return !Is(TEXT("StandingPane")) && !Is(TEXT("BrittleWard")) && !Is(TEXT("BreathingOrbit")) && !Is(TEXT("AppointedMoons"));
	default:
		return true;
	}
}

float GloamWizardWays::Worth(EGloamSpell Spell, int32 Path, int32 Rank, EGloamWizardCase Case)
{
	using namespace GloamWizardWaysLocal;
	const FGloamPathInfo& Row = GloamPaths::Row(Spell, Path);
	const FGloamWizardWay Way = Of(Row.Id, Rank);
	const bool bTen = Rank >= 10;
	switch (Spell)
	{
	case EGloamSpell::LampDart:                                // ten seconds of it, with a few blows of other skills in between
	{
		const float Pierced = ByCase(Case, 1.f, 1.5f, 2.f);
		const float Darts = 10.f / DartPeriod;
		const float Old = Darts * (Pierced + (bTen ? 0.25f * (Caught(Case, 150.f) - 1.f) : 0.f));
		if (Path == 1)
		{
			// Three times in ten seconds another skill breaks what is there.
			return (Darts * Way.Main * Pierced + FMath::Min(3.f * Way.Count * Pierced, Darts * 1.25f) * Way.Side) / Old;
		}
		const float One = Way.Main * ByCase(Case, 1.f, 1.f + Way.Side, 1.f + Way.Side) + Way.Third * (Caught(Case, Way.Radius) - 1.f);
		return 10.f / Way.Every * One / Old;
	}
	case EGloamSpell::TidalRing:
	{
		const float Old = (bTen ? 1.5f : 1.f) * Caught(Case, 520.f);
		if (Path == 1)
		{
			return (Way.Most * Way.Main + Way.Third) * Caught(Case, Way.Radius) / Old;
		}
		const float Walled = ByCase(Case, 1.f, 0.5f, 0.5f);    // how many are near enough to a wall; one foe is led there
		return (1.f + Way.Third) * (Way.Main + Walled * Way.Side) * ByCase(Case, 1.f, 4.5f, 6.f) / Old;
	}
	case EGloamSpell::VoltTether:
	{
		const float Old = ByCase(Case, 1.f, Chain(8.f), Chain(6.f));
		if (Path == 1)
		{
			const float Beats = 8.3f;                          // from one cast to the next, when the line is tied again
			return Beats * Way.Main * ByCase(Case, 1.f, Way.Count + 0.5f, Way.Count >= 4 ? 5.3f : 5.f) / Old;
		}
		const float NextSkill = ByCase(Case, 1.6f, 4.f, 4.f);  // what it does, in D
		return Way.Main + Way.Bonus * ByCase(Case, 1.f, FMath::Min(8, Way.Most), 6.f) * NextSkill / Old;
	}
	case EGloamSpell::StillPool:
	{
		// Beats that a foe takes while it walks through: 7.4 in the old pool.
		if (Path == 1)
		{
			return ByCase(Case, Way.Side, 0.61f * (Way.Main + 0.35f * (Way.Side - Way.Main)), Way.Main + 0.35f * (Way.Side - Way.Main));
		}
		return Way.Main * ByCase(Case, 1.f, 12.8f / 7.4f / 0.8f, 12.8f / 7.4f);
	}
	case EGloamSpell::Lodestar:
	{
		const float Burn = BurnOfStar / FMath::Max(GloamRules::SpellNumbers(Spell, Rank).Damage, 0.01f);
		const float Old = (1.f + Burn) * Caught(Case, 320.f);
		if (Path == 1)
		{
			return (StarShare(Way, Way.Rest) + Burn) * Caught(Case, StarReach(Way, Way.Rest)) / Old;
		}
		const int32 Small = Way.Count - (Way.Third > 0.f ? 1 : 0);
		return ((Small * Way.Main + 0.75f * Burn) * Caught(Case, Way.Radius) + Way.Third * Caught(Case, Way.Wide)) / Old;
	}
	case EGloamSpell::LittleOrrery:
	{
		const float Old = Way.Seconds / 0.65f * ByCase(Case, 1.f, 4.5f, 2.f);
		if (Path == 1)
		{
			// Against one foe always close, else half the time.
			const float Close = Way.Seconds / Way.Hold * Way.Side;
			const float Far = Way.Seconds / Way.Every * Way.Main;
			return ByCase(Case, Close, 0.5f * (Close * 2.9f + Far * 6.f), 0.5f * (Close * 1.5f + Far * 2.5f)) / Old;
		}
		return Way.Seconds / Way.Every * Way.Main * ByCase(Case, 1.f + Way.Side, static_cast<float>(Way.Count), static_cast<float>(Way.Count)) / Old;
	}
	default:
		return 1.f;
	}
}

#undef LOCTEXT_NAMESPACE
