// The scores of round four, second half: one attack more for each of the six old bosses, in two steps (something harmless is poured
// out, then the blow that answers it), the seven of the Mayor of Tin and the seven of the Dream. Where and when each mark falls,
// worked out without a world, and checked by Gloamdelve.Foes.BossPatterns.
#include "GloamBossMoods.h"

#include "GloamBosses.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "World/GloamGround.h"

namespace GloamBossScoresLocal
{
	// What is poured out is shown for this long before it lies there, and hurts nobody.
	constexpr float PourFuse = 0.7f;
	constexpr float LiesFor = 6.5f;             // seconds; the last blow falls 4.9 s after the first drop at most

	// Live level
	constexpr float LevelRadius = 165.f;
	constexpr float LevelAt = 390.f;
	constexpr float LevelFuse = 1.15f;
	constexpr float LevelBeat = 0.35f;
	// Sap fire
	constexpr float SapRadius = 125.f;
	constexpr float SapGap = 215.f;
	constexpr float SapFuse = 1.1f;
	constexpr float SapBeat = 0.2f;
	// Ring of oil
	constexpr float OilRadius = 120.f;
	constexpr float OilAt = 330.f;
	constexpr float OilFuse = 1.05f;
	constexpr float OilBeat = 0.12f;
	constexpr float OilLamp = 185.f;
	constexpr float OilLampFuse = 1.15f;
	// Streams
	constexpr float StreamHalf = 85.f;
	constexpr float StreamFuse = 1.1f;
	constexpr float StreamBeat = 0.85f;
	// High tide
	constexpr float TideHalf = 330.f;
	constexpr float TideFuse = 1.6f;
	constexpr float TideNote = 150.f;
	constexpr float TideNoteFuse = 1.15f;
	constexpr float TideNoteBeat = 0.4f;
	// Quench
	constexpr float QuenchCoal = 120.f;
	constexpr float QuenchFuse = 1.05f;
	constexpr float QuenchSteam = 180.f;
	constexpr float QuenchAt = 440.f;
	constexpr float QuenchBeat = 0.14f;
	// The tram
	constexpr float TramHalf = 80.f;
	constexpr float TramFuse = 1.4f;
	constexpr float TramPiece = 400.f;          // it lands piece by piece, at the speed of the tram
	constexpr int32 TramPieces = 8;
	constexpr float TramNext = 0.9f;
	// The hands of the clock
	constexpr float MinuteHalf = 45.f;
	constexpr float HourHalf = 65.f;
	constexpr float HandFuse = 1.15f;
	constexpr float HandBeat = 0.8f;
	// Carousel
	constexpr float HorseInner = 110.f;
	constexpr float HorseOuter = 120.f;
	constexpr float HorseFuse = 1.1f;
	constexpr float HorseBeat = 0.85f;
	// Overture
	constexpr float DrumRadius = 105.f;
	constexpr float DrumFuse = 0.95f;
	constexpr float DrumBeat = 0.55f;
	constexpr float BrassHalf = 50.f;
	constexpr float BrassFuse = 1.05f;
	// By-law
	constexpr float LawHalf = 150.f;
	constexpr float LawGap = 300.f;
	constexpr float LawFuse = 2.2f;
	constexpr float LawBeat = 1.95f;
	constexpr float LawReach = 760.f;
	constexpr float LawEnd = 280.f;             // from the middle of the free paving to the end of the mark beside it
	// March
	constexpr float MarchFoot = 160.f;
	constexpr float MarchLast = 200.f;
	constexpr float MarchFuse = 1.f;
	constexpr float MarchLastFuse = 1.15f;
	constexpr float MarchBeat = 0.5f;
	// Wires
	constexpr float WireHalf = 42.f;
	constexpr float WireFuse = 1.15f;
	constexpr float WireBeat = 0.65f;
	// Folding walls
	constexpr float FoldHalf = 75.f;
	constexpr float FoldFuse = 1.2f;
	constexpr float FoldBeat = 0.6f;
	// Open door
	constexpr float DoorHalf = 120.f;
	constexpr float DoorGap = 250.f;
	constexpr float DoorFuse = 2.1f;
	constexpr float DoorBeat = 1.9f;
	// Tossed things
	constexpr float TossHalf = 46.f;
	constexpr float TossFuse = 1.05f;
	constexpr float TossBeat = 0.4f;
	// Memories
	constexpr float PastRadius = 155.f;
	constexpr float PastFuse = 1.1f;
	constexpr float PastBeat = 0.4f;
	// Breath
	constexpr float InRadius = 420.f;
	constexpr float InFuse = 1.75f;
	constexpr float OutHalf = 150.f;
	constexpr float OutFuse = 1.5f;
	constexpr float BreathBeat = 1.4f;
	// Lullaby
	constexpr float LullRadius = 200.f;
	constexpr float LullFuse = 1.4f;
	constexpr float LullBeat = 0.8f;

	using namespace GloamFair;
	static_assert(LevelFuse >= Needs(OutOfCircle(LevelRadius)), "Live level: 175, 0.85 of 1.15 s");
	static_assert(SapFuse >= Needs(OutOfCircle(SapRadius)), "Sap fire: 135, 0.77 of 1.10 s");
	static_assert(OilFuse >= Needs(OutOfCircle(OilRadius)), "Burning oil: 130, 0.76 of 1.05 s");
	static_assert(OilLampFuse >= Needs(OutOfCircle(OilLamp)), "The lamp in the ring: 195, 0.89 of 1.15 s");
	static_assert(StreamFuse >= Needs(OutOfLine(StreamHalf)), "Streams: 106, 0.71 of 1.10 s");
	static_assert(TideFuse >= Needs(OutOfLine(TideHalf)), "High tide: 351, 1.20 of 1.60 s");
	static_assert(TideNoteFuse >= Needs(OutOfCircle(TideNote)), "Live notes: 160, 0.82 of 1.15 s");
	static_assert(QuenchFuse >= Needs(OutOfCircle(QuenchSteam)), "Steam: 190, 0.88 of 1.05 s");
	static_assert(TramFuse >= Needs(OutOfLine(TramHalf)), "Tram: 101, 0.70 of 1.40 s");
	static_assert(HandFuse >= Needs(OutOfLine(HourHalf)), "Clock hands: 86, 0.67 of 1.15 s");
	static_assert(HorseFuse >= Needs(OutOfCircle(HorseOuter)), "Carousel: 130, 0.76 of 1.10 s");
	static_assert(DrumFuse >= Needs(OutOfCircle(DrumRadius)), "Drum: 115, 0.73 of 0.95 s");
	static_assert(WalkSpeed * DrumFuse > 2.f * OutOfCircle(DrumRadius), "Drums: whoever walks on leaves the last one 475 behind, 115 are needed");
	static_assert(BrassFuse >= Needs(OutOfLine(BrassHalf) * 2.f), "Brass: 71, twice that close to him, 0.78 of 1.05 s");
	static_assert(LawFuse >= Needs((LawGap + OutOfLine(LawHalf)) * 1.42f), "By-law: at most 669 on the slant to the next free paving, 1.84 of 2.20 s");
	static_assert(LawEnd > OutOfLine(LawHalf) + 60.f && LawGap > OutOfLine(LawHalf) + 60.f, "By-law: the free paving is 218 by 258 for the middle of a body");
	static_assert(MarchFuse >= Needs(OutOfCircle(MarchFoot)), "March: 170, 0.84 of 1.00 s");
	static_assert(MarchLastFuse >= Needs(OutOfCircle(MarchLast)), "The last step: 210, 0.92 of 1.15 s");
	static_assert(WireFuse >= Needs(OutOfLine(WireHalf)), "Wires: 63, 0.63 of 1.15 s");
	static_assert(FoldFuse >= Needs(OutOfLine(FoldHalf) * 1.2f), "Folding walls: 115 in a corner, 0.73 of 1.20 s");
	static_assert(DoorFuse >= Needs(DoorGap + DoorGap + OutOfLine(DoorHalf)), "Doors: two doors along at most, 641, 1.78 of 2.10 s");
	static_assert(DoorGap > OutOfLine(DoorHalf) + 60.f, "Doors: the open one is 218 wide for the middle of a body");
	static_assert(TossFuse >= Needs(OutOfLine(TossHalf)), "Things that fly: 67, 0.63 of 1.05 s");
	static_assert(PastFuse >= Needs(OutOfCircle(PastRadius)), "Memories: 165, 0.83 of 1.10 s");
	static_assert(InFuse >= Needs(OutOfCircle(InRadius)), "Breathing in: 430, 1.36 of 1.75 s");
	static_assert(OutFuse >= Needs(OutOfLine(OutHalf) * 1.2f), "Breathing out: 206 in a corner, 0.91 of 1.50 s");
	static_assert(LullFuse >= Needs(OutOfCircle(LullRadius)), "Lullaby: 210, 0.92 of 1.40 s");
	static_assert(WalkSpeed * LullFuse > 2.f * OutOfCircle(LullRadius), "Lullaby: whoever walks on leaves each one 700 behind, 210 are needed");

	FVector Across(const FVector& Along) { return FVector(-Along.Y, Along.X, 0.0); }
	float OneWay(const FRandomStream& Dice) { return Dice.RandHelper(2) == 0 ? 1.f : -1.f; }

	// Writes marks into a list, all with the number of their attack.
	struct FPen
	{
		TArray<FGloamFuse>& Out;
		int32 Move;

		FGloamFuse& Put(FGloamFuse Mark)
		{
			Mark.Tag = Move;
			// Of those that land close together only the first is heard.
			for (const FGloamFuse& Other : Out)
			{
				if (!Other.bQuiet && FMath::Abs(Other.Delay + Other.Fuse - Mark.Delay - Mark.Fuse) < 0.2f) { Mark.bQuiet = true; break; }
			}
			Out.Add(Mark);
			return Out.Last();
		}
		FGloamFuse& Circle(const FVector& At, float Radius, float Delay, float Fuse, float Share)
		{
			FGloamFuse Mark;
			Mark.At = At;
			Mark.Radius = Radius;
			Mark.Delay = Delay;
			Mark.Fuse = Fuse;
			Mark.Share = Share;
			return Put(Mark);
		}
		FGloamFuse& Lane(const FVector& From, const FVector& To, float Half, float Delay, float Fuse, float Share)
		{
			FGloamFuse Mark;
			Mark.bLane = true;
			Mark.At = From;
			Mark.To = To;
			Mark.Radius = Half;
			Mark.Delay = Delay;
			Mark.Fuse = Fuse;
			Mark.Share = Share;
			return Put(Mark);
		}
		void Pour(const FVector& At, float Radius, float Delay, EGloamBossFloor What)
		{
			FGloamFuse& Mark = Circle(At, Radius, Delay, PourFuse, 0.f);
			Mark.Lays = What;
			Mark.PatchSeconds = LiesFor;
			Mark.bQuiet = true;
		}
		void PourLane(const FVector& From, const FVector& To, float Half, float Delay, EGloamBossFloor What)
		{
			FGloamFuse& Mark = Lane(From, To, Half, Delay, PourFuse, 0.f);
			Mark.Lays = What;
			Mark.PatchSeconds = LiesFor;
			Mark.bQuiet = true;
		}
	};

	void Of(FGloamFuse& Mark, EGloamElement Element)
	{
		Mark.bOwnElement = true;
		Mark.Element = Element;
	}

	EGloamElement LooksOf(EGloamBossFloor What) { return What == EGloamBossFloor::Water ? EGloamElement::Brine : EGloamElement::Ember; }
	const FLinearColor OilDark(0.09f, 0.06f, 0.04f);
}

bool GloamBossMoods::WriteLater(int32 Move, const FGloamScoreIn& In, const FRandomStream& Dice, TArray<FGloamFuse>& Out)
{
	using namespace GloamBossScoresLocal;
	using GloamFoeTools::Way;
	const FVector Here(In.Boss.X, In.Boss.Y, 0.0);
	const FVector Hero(In.Hero.X, In.Hero.Y, 0.0);
	const FVector Off = Hero - Here;
	const float Far = static_cast<float>(Off.Size2D());
	const float ToHero = Far > 1.f ? static_cast<float>(Off.Rotation().Yaw) : 0.f;
	const int32 Stage = FMath::Clamp(In.Stage, 0, 2);
	FPen Pen{ Out, Move };
	switch (Move)
	{
	case GloamBossMove::LiveLevel:
	{
		// Pools round the hero and one under him, then a live weight into each, one after the other.
		const int32 Round = 3 + Stage;
		const float Turn = Dice.FRandRange(0.f, 360.f);
		TArray<FVector> Pools;
		for (int32 i = 0; i < Round; ++i) { Pools.Add(Hero + Way(Turn + i * 360.f / Round) * LevelAt); }
		Pools.Add(Hero);
		for (const FVector& At : Pools) { Pen.Pour(At, LevelRadius, 0.f, EGloamBossFloor::Water); }
		for (int32 i = 0; i < Pools.Num(); ++i) { Of(Pen.Circle(Pools[i], LevelRadius, 0.9f + i * LevelBeat, LevelFuse, 0.9f), EGloamElement::Volt); }
		break;
	}
	case GloamBossMove::SapFire:
	{
		// The fire begins at the far end of each row and comes home.
		constexpr int32 Drops = 6;
		const int32 Rows = 2 + FMath::Min(Stage, 1);
		for (int32 Which = 0; Which < Rows; ++Which)
		{
			const FVector Along = Way(ToHero + Which * 360.f / Rows);
			for (int32 i = 0; i < Drops; ++i)
			{
				const FVector At = Here + Along * (In.Body + 140.0 + i * SapGap);
				Pen.Pour(At, SapRadius, i * 0.05f, EGloamBossFloor::Oil);
				Of(Pen.Circle(At, SapRadius, 1.f + (Drops - 1 - i) * SapBeat + Which * 0.12f, SapFuse, 0.85f), EGloamElement::Ember);
			}
		}
		break;
	}
	case GloamBossMove::OilRing:
	{
		// Seven of ten places round the hero burn, so there is always a way out. Then the lamp comes down in the middle.
		constexpr int32 Drops = 7;
		const float Turn = Dice.FRandRange(0.f, 360.f);
		const float Step = OneWay(Dice) * 36.f;
		for (int32 i = 0; i < Drops; ++i)
		{
			const FVector At = Hero + Way(Turn + i * Step) * OilAt;
			Pen.Pour(At, OilRadius, i * 0.05f, EGloamBossFloor::Oil);
			Pen.Circle(At, OilRadius, 0.95f + i * OilBeat, OilFuse, 0.85f);
		}
		Pen.Circle(Hero, OilLamp, 1.6f, OilLampFuse, 1.f);
		if (Stage >= 1) { Pen.Circle(Hero + Way(Turn + 8.f * Step) * OilAt, 150.f, 2.3f, 1.1f, 0.9f); }
		if (Stage >= 2) { Pen.Circle(Hero, OilLamp, 3.f, OilLampFuse, 1.f); }
		break;
	}
	case GloamBossMove::Streams:
		for (int32 i = 0; i < 2; ++i)
		{
			const FVector Along = Way(ToHero + 45.f + i * 90.f);
			Pen.PourLane(Hero - Along * 1000.0, Hero + Along * 1000.0, StreamHalf, 0.f, EGloamBossFloor::Water);
		}
		for (int32 Bar = 0; Bar < 2 + Stage; ++Bar)
		{
			const FVector Along = Way(ToHero + 45.f + (Bar % 2) * 90.f);
			Of(Pen.Lane(Hero - Along * 1000.0, Hero + Along * 1000.0, StreamHalf, 1.1f + Bar * StreamBeat, StreamFuse, 0.95f), EGloamElement::Volt);
		}
		break;
	case GloamBossMove::HighTide:
	{
		const FVector Along = Way(Dice.FRandRange(0.f, 180.f));
		Pen.Lane(Hero - Along * 1700.0, Hero + Along * 1700.0, TideHalf, 0.f, TideFuse, 1.2f);
		for (int32 i = -2; i <= 2; ++i)
		{
			// Where it broke, water stays.
			Pen.Pour(Hero + Along * (i * 360.0), 190.f, TideFuse - PourFuse, EGloamBossFloor::Water);
		}
		const int32 Order[] = { 0, 1, -1, 2, -2 };
		for (int32 i = 0; i < 3 + Stage; ++i) { Of(Pen.Circle(Hero + Along * (Order[i] * 360.0), TideNote, 2.1f + i * TideNoteBeat, TideNoteFuse, 0.85f), EGloamElement::Volt); }
		break;
	}
	case GloamBossMove::Quench:
	{
		const int32 Round = 4 + FMath::Min(Stage, 1);
		const float Turn = Dice.FRandRange(0.f, 360.f);
		for (int32 i = 0; i <= Round; ++i)
		{
			const FVector At = i == 0 ? Hero : Hero + Way(Turn + (i - 1) * 360.f / Round) * QuenchAt;
			const float Begins = 0.9f + i * QuenchBeat;
			Pen.Pour(At, 160.f, 0.f, EGloamBossFloor::Water);
			Pen.Circle(At, QuenchCoal, Begins, QuenchFuse, 0.8f);
			Of(Pen.Circle(At, QuenchSteam, Begins + QuenchFuse + 0.1f, QuenchFuse, 0.9f), EGloamElement::Brine);     // the steam is wider than the coal
		}
		break;
	}

	// ---------------------------------------------------------------- The Mayor of Tin
	case GloamBossMove::TramLine:
	{
		// Rails lie straight or on the slant, nothing between. The whole line is shown at once and struck as the tram runs along it.
		const FVector Rail = Way(FMath::RoundToFloat(ToHero / 45.f) * 45.f);
		const double Beside[] = { 0.0, 310.0, -310.0 };
		for (int32 Tram = 0; Tram <= Stage; ++Tram)
		{
			const FVector Along = Rail * (Tram % 2 == 0 ? 1.0 : -1.0);
			const FVector Through = Hero + Across(Rail) * Beside[Tram];
			for (int32 i = 0; i < TramPieces; ++i)
			{
				const double From = -0.5 * TramPieces * TramPiece + i * TramPiece;
				Pen.Lane(Through + Along * From, Through + Along * (From + TramPiece), TramHalf, Tram * TramNext, TramFuse + i * TramPiece / 1500.f, 1.1f);
			}
		}
		break;
	}
	case GloamBossMove::ClockHands:
	{
		// The minute hand goes by 40 degrees, the hour hand by 20 the other way. From the second third on, the minute hand has a tail as long.
		const float Step = OneWay(Dice);
		for (int32 Bar = 0; Bar < 5 + Stage; ++Bar)
		{
			const FVector Minute = Way(ToHero + 90.f + Step * Bar * 40.f);
			const FVector Hour = Way(ToHero + 180.f - Step * Bar * 20.f);
			Pen.Lane(Here + Minute * 60.0, Here + Minute * 1250.0, MinuteHalf, Bar * HandBeat, HandFuse, 0.9f);
			if (Stage >= 1) { Pen.Lane(Here - Minute * 60.0, Here - Minute * 1250.0, MinuteHalf, Bar * HandBeat, HandFuse, 0.9f); }
			Pen.Lane(Here + Hour * 60.0, Here + Hour * 700.0, HourHalf, Bar * HandBeat, HandFuse, 1.f);
		}
		break;
	}
	case GloamBossMove::Carousel:
	{
		const float Turn = ToHero + 36.f;       // the hero begins in a gap of the inner ring
		const float Step = OneWay(Dice);
		for (int32 Bar = 0; Bar < 3 + Stage; ++Bar)
		{
			for (int32 i = 0; i < 5; ++i) { Pen.Circle(Here + Way(Turn + i * 72.f + Step * Bar * 24.f) * 400.0, HorseInner, Bar * HorseBeat, HorseFuse, 0.85f); }
			for (int32 i = 0; i < 8; ++i) { Pen.Circle(Here + Way(Turn + i * 45.f - Step * Bar * 15.f) * 760.0, HorseOuter, Bar * HorseBeat, HorseFuse, 0.85f); }
		}
		break;
	}
	case GloamBossMove::Overture:
		for (int32 i = 0; i < 4 + Stage; ++i) { Pen.Circle(Hero, DrumRadius, i * DrumBeat, DrumFuse, 0.7f).bAtHero = true; }
		for (int32 Bar = 0; Bar < (Stage >= 2 ? 3 : 2); ++Bar)
		{
			const int32 Count = Bar % 2 == 0 ? 3 : 4;
			for (int32 i = 0; i < Count; ++i)
			{
				const FVector Along = Way(ToHero + (i - (Count - 1) * 0.5f) * 34.f);
				Pen.Lane(Here + Along * 60.0, Here + Along * 1050.0, BrassHalf, 0.45f + Bar, BrassFuse, 0.9f);
			}
		}
		break;
	case GloamBossMove::ByLaw:
	{
		// Five rows of paving. One stays open beside the one where the hero stands; the next notice opens one beside that.
		const FVector Along = Way(Dice.FRandRange(0.f, 90.f));
		const FVector Side = Across(Along);
		int32 X = 0;
		int32 Y = 0;
		for (int32 Bar = 0; Bar <= Stage; ++Bar)
		{
			TArray<FIntPoint> Next;
			for (int32 i = FMath::Max(X - 1, -1); i <= FMath::Min(X + 1, 1); ++i)
			{
				for (int32 j = FMath::Max(Y - 1, -1); j <= FMath::Min(Y + 1, 1); ++j)
				{
					// Never the one he stands on himself.
					const FVector At = Hero + Along * (i * LawGap) + Side * (j * LawGap);
					if ((i != X || j != Y) && FVector::Dist2D(At, Here) > In.Body + 260.0) { Next.Add(FIntPoint(i, j)); }
				}
			}
			if (Next.Num() > 0)
			{
				const FIntPoint Open = Next[Dice.RandHelper(Next.Num())];
				X = Open.X;
				Y = Open.Y;
			}
			for (int32 Line = -2; Line <= 2; ++Line)
			{
				const FVector Middle = Hero + Side * (Line * LawGap);
				if (Line != Y)
				{
					Pen.Lane(Middle - Along * LawReach, Middle + Along * LawReach, LawHalf, Bar * LawBeat, LawFuse, 1.f);
					continue;
				}
				Pen.Lane(Middle - Along * LawReach, Middle + Along * (X * LawGap - LawEnd), LawHalf, Bar * LawBeat, LawFuse, 1.f);
				Pen.Lane(Middle + Along * (X * LawGap + LawEnd), Middle + Along * LawReach, LawHalf, Bar * LawBeat, LawFuse, 1.f);
			}
		}
		break;
	}
	case GloamBossMove::March:
	{
		const int32 Steps = 3 + Stage;
		const double Long = FMath::Clamp(Far, 300.f, 900.f) + 60.0;
		for (int32 i = 0; i < Steps; ++i)
		{
			const bool bLast = i == Steps - 1;
			Pen.Circle(Here + Way(ToHero) * ((i + 1) * Long / Steps), bLast ? MarchLast : MarchFoot, i * MarchBeat, bLast ? MarchLastFuse : MarchFuse, bLast ? 1.1f : 0.85f);
		}
		break;
	}
	case GloamBossMove::WireFall:
	{
		const float Turn = Dice.FRandRange(0.f, 360.f);
		for (int32 i = 0; i < 4; ++i) { Pen.Pour(Hero + Way(Turn + i * 90.f) * 330.0, 150.f, 0.f, EGloamBossFloor::Water); }
		Pen.Pour(Hero, 150.f, 0.f, EGloamBossFloor::Water);
		const double Beside[] = { 0.0, 120.0, -120.0 };
		for (int32 Bar = 0; Bar < 3 + Stage; ++Bar)
		{
			const FVector Along = Way(Turn + Bar * 60.f);
			const FVector Middle = Hero + Across(Along) * Beside[Bar % 3];
			Of(Pen.Lane(Middle - Along * 900.0, Middle + Along * 900.0, WireHalf, 0.9f + Bar * WireBeat, WireFuse, 0.9f), EGloamElement::Volt);
		}
		break;
	}

	// ---------------------------------------------------------------- The Dream
	case GloamBossMove::FoldingWalls:
	{
		// Six walls about it, one is missing. They come in, each time with the open side next to where it was.
		const float Turn = ToHero + Dice.FRandRange(0.f, 60.f);
		const float Step = OneWay(Dice);
		const double Reach[] = { 1000.0, 690.0, 380.0, 690.0, 1000.0 };
		for (int32 Bar = 0; Bar < 3 + Stage; ++Bar)
		{
			for (int32 i = 0; i < 5; ++i)
			{
				const float Corner = Turn + (Step * Bar + i) * 60.f;
				Pen.Lane(Here + Way(Corner) * Reach[Bar], Here + Way(Corner + 60.f) * Reach[Bar], FoldHalf, Bar * FoldBeat, FoldFuse, 0.9f);
			}
		}
		break;
	}
	case GloamBossMove::OpenDoor:
	{
		const FVector Along = Way(ToHero);
		const FVector Side = Across(Along);
		int32 Open = 0;                         // the hero stands at the middle one, and that is never the first to open
		for (int32 Bar = 0; Bar <= Stage; ++Bar)
		{
			TArray<int32> Next;
			for (int32 i = -1; i <= 1; ++i)
			{
				if (i != Open) { Next.Add(i); }
			}
			Open = Next[Dice.RandHelper(Next.Num())];
			for (int32 i = -2; i <= 2; ++i)
			{
				if (i == Open) { continue; }
				const FVector Middle = Hero + Side * (i * DoorGap);
				Pen.Lane(Middle - Along * 1100.0, Middle + Along * 1100.0, DoorHalf, Bar * DoorBeat, DoorFuse, 1.f);
			}
		}
		break;
	}
	case GloamBossMove::TossedThings:
	{
		const float Turn = Dice.FRandRange(0.f, 360.f);
		for (int32 i = 0; i < 5 + Stage; ++i)
		{
			const FVector Along = Way(Turn + i * 144.f + (i >= 5 ? 18.f : 0.f));
			Pen.Lane(Hero + Along * 700.0, Hero - Along * 700.0, TossHalf, i * TossBeat, TossFuse, 0.9f);
		}
		break;
	}
	case GloamBossMove::Memories:
	{
		// Every other time it remembers water and a storm, else oil and a fire.
		const bool bWet = Dice.RandHelper(2) == 0;
		const int32 Round = 4 + Stage;
		const float Turn = Dice.FRandRange(0.f, 360.f);
		for (int32 i = 0; i <= Round; ++i)
		{
			const FVector At = i == 0 ? Hero : Hero + Way(Turn + (i - 1) * 360.f / Round) * (Stage == 0 ? 400.0 : (Stage == 1 ? 420.0 : 460.0));
			Pen.Pour(At, PastRadius, i * 0.06f, bWet ? EGloamBossFloor::Water : EGloamBossFloor::Oil);
			Of(Pen.Circle(At, PastRadius, 1.f + i * PastBeat, PastFuse, 0.85f), bWet ? EGloamElement::Volt : EGloamElement::Ember);
		}
		break;
	}
	case GloamBossMove::Breath:
	{
		const float Turn = ToHero + Dice.FRandRange(0.f, 60.f);
		for (int32 Bar = 0; Bar < 2 + Stage; ++Bar)
		{
			if (Bar % 2 == 0)
			{
				Pen.Circle(Here, InRadius, Bar * BreathBeat, InFuse, 1.1f);
				continue;
			}
			for (int32 i = 0; i < 6; ++i)
			{
				Pen.Lane(Here + Way(Turn + i * 60.f) * 720.0, Here + Way(Turn + (i + 1) * 60.f) * 720.0, OutHalf, Bar * BreathBeat, OutFuse, 1.f);
			}
		}
		break;
	}
	case GloamBossMove::Lullaby:
		for (int32 i = 0; i < 4 + Stage; ++i) { Pen.Circle(Hero, LullRadius, i * LullBeat, LullFuse, 0.9f).bAtHero = true; }
		break;
	default:
		return false;                           // MistCall has no marks
	}
	return true;
}

// ---------------------------------------------------------------- What lies on the floor

// It begins: drops and a soft ring, nothing coral, because it is no blow.
void AGloamBoss::PourBegins(const FGloamFuse& Fuse)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const bool bWater = Fuse.Lays == EGloamBossFloor::Water;
	const FVector Up(0.0, 0.0, 26.0);
	const int32 Places = Fuse.bLane ? 5 : 1;
	Fx->Cue(EGloamCue::OilPour, Fuse.bLane ? (Fuse.At + Fuse.To) * 0.5 : Fuse.At, bWater ? 1.5f : 1.f);
	for (int32 i = 0; i < Places; ++i)
	{
		const FVector At = Fuse.bLane ? FMath::Lerp(Fuse.At, Fuse.To, (i + 0.5) / Places) : Fuse.At;
		Fx->Motes(bWater ? EGloamMote::Splash : EGloamMote::Bubble, At + Up, FVector::UpVector, 7, 190.f, 0.7f, 1.2f, bWater ? FLinearColor::White : GloamBossScoresLocal::OilDark);
	}
	if (!Fuse.bLane) { Fx->Ring(Fuse.At, Fuse.Radius, Fuse.Fuse, GloamBossScoresLocal::LooksOf(Fuse.Lays)); }
}

// Now it lies there. Water is water for everybody: a live blow runs on through it (World/GloamGround). Oil is only what the fire
// that comes for it was told about.
void AGloamBoss::PourFloor(const FGloamFuse& Fuse)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	const bool bWater = Fuse.Lays == EGloamBossFloor::Water;
	const double Long = Fuse.bLane ? FVector::Dist2D(Fuse.At, Fuse.To) : 0.0;
	const int32 Places = Fuse.bLane ? FMath::Clamp(FMath::CeilToInt32(Long / (Fuse.Radius * 1.7)), 1, 12) : 1;
	for (int32 i = 0; i < Places; ++i)
	{
		const FVector At = Fuse.bLane ? FMath::Lerp(Fuse.At, Fuse.To, (i + 0.5) / Places) : Fuse.At;
		if (bWater)
		{
			UGloamWetGround::PuddleLaidAt(this, At, Fuse.Radius, Fuse.PatchSeconds, EGloamElement::Brine, false);
			if (Fx) { Fx->Pool(At, Fuse.Radius, Fuse.PatchSeconds, EGloamElement::Brine); }
		}
		else if (Fx)
		{
			// No pool of the fire element: that one looks as if it burned already.
			Fx->Scar(At, Fuse.Radius, EGloamElement::Ember);
			Fx->Motes(EGloamMote::Bubble, At + FVector(0.0, 0.0, 12.0), FVector::UpVector, 6, 90.f, 0.8f, 1.5f, GloamBossScoresLocal::OilDark);
		}
	}
	if (Fx && !Fuse.bLane) { Fx->Motes(bWater ? EGloamMote::Splash : EGloamMote::Smoke, Fuse.At + FVector(0.0, 0.0, 16.0), FVector::UpVector, 5, 160.f, 0.8f, 1.2f); }
}
