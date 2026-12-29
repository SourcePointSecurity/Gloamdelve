// Floor marks for the gatekeepers. Keep timing independent of range and seed so
// ScoreSeconds is an upper bound even when a charge stops at a wall or a mark is clipped.
// The brain reads these same points for movement. The drawing is the hit test.
#include "GloamGatekeepers.h"

#include "GloamFoeTools.h"

namespace GloamGateScoreLocal
{
	// Lines never meet a moving target. The only retargeting is the small round mark that
	// visibly fixes its position at the start of its own full warning (bAtHero).
	struct FWriter
	{
		int32 Tag;
		TArray<FGloamFuse>& Marks;
		FVector Boss;
		FVector Hero;
		FVector Aim;
		FVector Side;
		float Yaw;
		float Sign;
		int32 Stage;

		FWriter(int32 Move, const FGloamScoreIn& In, const FRandomStream& Dice, TArray<FGloamFuse>& Out)
			: Tag(Move), Marks(Out), Boss(In.Boss.X, In.Boss.Y, 0.), Hero(In.Hero.X, In.Hero.Y, 0.)
		{
			Aim = (Hero - Boss).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
			Side = FVector(-Aim.Y, Aim.X, 0.);
			Yaw = static_cast<float>(Aim.Rotation().Yaw);
			Sign = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
			Stage = FMath::Clamp(In.Stage, 0, 2);
		}

		FVector Ray(float Degrees) const { return GloamFoeTools::Way(Yaw + Degrees * Sign); }

		FGloamFuse& Add(const FVector& At, float Radius, float Delay, float Fuse, float Share)
		{
			FGloamFuse& Mark = Marks.AddDefaulted_GetRef();
			Mark.At = At;
			Mark.Radius = Radius;
			Mark.Tag = Tag;
			Mark.Delay = Delay;
			Mark.Fuse = Fuse;
			Mark.Share = Share;
			return Mark;
		}

		FGloamFuse& Dot(const FVector& At, float Radius, float Delay, float Share = 0.86f)
		{
			return Add(At, Radius, Delay, FMath::Max(1.0f, GloamFair::Needs(GloamFair::OutOfCircle(Radius)) + 0.24f), Share);
		}

		FGloamFuse& Line(const FVector& From, const FVector& To, float Half, float Delay, float Share = 0.96f)
		{
			FGloamFuse& Mark = Add(From, Half, Delay, 1.16f, Share);
			Mark.To = To;
			Mark.bLane = true;
			return Mark;
		}

		void Track(float Radius, float Delay)
		{
			Dot(Hero, Radius, Delay, 0.82f).bAtHero = true;
		}

		void Pour(const FVector& At, float Radius, float Delay, EGloamBossFloor Floor)
		{
			FGloamFuse& Mark = Add(At, Radius, Delay, 0.52f, 0.f);
			Mark.Lays = Floor;
			Mark.PatchSeconds = 6.f;
		}

		void Across(const FVector& At, const FVector& Axis, float Span, float Half, float Delay)
		{
			Line(At - Axis * Span, At + Axis * Span, Half, Delay);
		}

		void Wheel(const FVector& At, float Ring, int32 Count, float Radius, float Turn, float Delay, float Step = 0.f)
		{
			for (int32 I = 0; I < Count; ++I)
			{
				Dot(At + Ray(Turn + I * 360.f / Count) * Ring, Radius, Delay + I * Step);
			}
		}

		// A fan with a hollow hub. At melee range the gap stays a safe place to counter.
		void Fan(const FVector& At, float From, float Reach, int32 Count, float Half, float Turn, float Step, float Delay, float Beat)
		{
			for (int32 I = 0; I < Count; ++I)
			{
				const FVector Arm = Ray(Turn + I * Step);
				Line(At + Arm * From, At + Arm * Reach, Half, Delay + Beat * I);
			}
		}

		// Leave only a short, weak patch under the announced circle.
		void Pool(const FVector& At, float Radius, float Delay, float Seconds)
		{
			Dot(At, Radius, Delay, 0.20f).PatchSeconds = Seconds;
		}

		// For waves that sweep a partial arc rather than a complete ring.
		void Arc(const FVector& At, float Ring, int32 Count, float Radius, float Turn, float Step, float Delay, float Beat)
		{
			for (int32 I = 0; I < Count; ++I)
			{
				Dot(At + Ray(Turn + I * Step) * Ring, Radius, Delay + I * Beat);
			}
		}

		void Element(EGloamElement Which)
		{
			Marks.Last().bOwnElement = true;
			Marks.Last().Element = Which;
		}

		// Simultaneous blows should make a single sound even if the first one is behind a wall.
		void Finish(int32 First) const
		{
			for (int32 I = First; I < Marks.Num(); ++I)
			{
				FGloamFuse& A = Marks[I];
				for (int32 J = First; J < I; ++J)
				{
					const FGloamFuse& B = Marks[J];
					if (!B.bQuiet && B.Lays == A.Lays && FMath::Abs(A.Fuse + A.Delay - B.Fuse - B.Delay) < 0.18f)
					{
						A.bQuiet = true;
						break;
					}
				}
			}
		}
	};
}

void GloamGatekeepers::Write(int32 Move, const FGloamScoreIn& In, const FRandomStream& Dice, TArray<FGloamFuse>& Out)
{
	using namespace GloamBossMove;
	const int32 First = Out.Num();
	GloamGateScoreLocal::FWriter W(Move, In, Dice, Out);
	const FVector& B = W.Boss;
	const FVector& H = W.Hero;
	const FVector& D = W.Aim;
	const FVector& S = W.Side;
	const int32 Stage = W.Stage;
	const float Hand = W.Sign;
	const double Distance = FVector::Dist2D(B, H);

	switch (Move)
	{
	// Ash Quay. A hot anchor drops at the end of its chain. Step across the chain
	// after it falls to avoid the two flukes, which draw back towards the captain.
	case AnchorFall:
		W.Dot(H, 210.f, 0.f, 1.26f);
		W.Line(B, H + D * 120., 68.f, 0.f, 1.15f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Stem = H - D * (I * 195.);
			for (int32 Way : { -1, 1 })
			{
				W.Line(Stem, Stem + D * 175. + S * (Way * 245.), 55.f, 0.85f + I * 0.33f);
			}
		}
		break;
	case CinderTrain:
		for (int32 I = 0; I < 5 + Stage; ++I)
		{
			W.Dot(H - D * (380. - I * 190.) + S * (I % 2 ? Hand * 120. : 0.), 136.f, I * 0.30f);
		}
		W.Track(166.f, 1.85f + Stage * 0.24f);
		break;
	case CrucibleMouth:
		for (int32 Way : { -1, 1 })
		{
			const FVector Bank = H + S * (Way * 294.);
			W.Pour(Bank, 142.f, 0.f, EGloamBossFloor::Oil);
			W.Across(Bank, D, 710.f, 76.f, 0.4f);
		}
		W.Across(H, S, 760.f, 106.f, 1.3f);
		if (Stage) { W.Track(175.f, 2.1f); }
		break;

	// Black Orchard. The silk at the outer joints hatches drones. Cutting close
	// before the six threads appear gives room to slip between them.
	case SilkCradle:
		for (int32 Way : { -1, 1 })
		{
			const FVector Nest = H + S * (Way * 390.);
			W.Dot(Nest, 126.f, 0.f);
			W.Line(Nest, H + D * (Way * 330.), 48.f, 0.68f);
			W.Line(Nest, H - D * (Way * 330.), 48.f, 0.68f);
		}
		W.Dot(H, 182.f, 1.48f);
		if (Stage == 2) { W.Track(124.f, 2.3f); }
		break;
	case BlackOrchard:
		for (int32 Row = -1; Row <= 1; ++Row)
		{
			for (int32 I = -1 - Stage / 2; I <= 1 + Stage / 2; ++I)
			{
				const FVector At = H + S * (I * 345. + (Row ? 140. : 0.)) + D * (Row * 355.);
				W.Dot(At, 120.f, (Row + 1) * 0.53f).PatchSeconds = 2.15f;
			}
		}
		break;
	case CrookedWeb:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Across = W.Ray(46.f * I + 15.f);
			W.Across(H, Across, 740.f, 53.f, I * 0.65f);
			W.Across(H, W.Ray(46.f * I + 105.f), 740.f, 53.f, I * 0.65f);
		}
		break;

	// White Ferry. Its keel drives up the middle and the wake splits into two banks.
	case FerryWake:
	{
		const FVector To = B + D * FMath::Clamp(Distance + 175., 540., 1440.);
		W.Line(B, To, 127.f, 0.f, 1.15f);
		for (int32 Wave = 1; Wave <= Stage + 1; ++Wave)
		{
			for (int32 Way : { -1, 1 })
			{
				const FVector Off = S * (Way * 278. * Wave);
				W.Line(B + Off, To + Off, 77.f, 0.8f * Wave);
			}
		}
		break;
	}
	case OarsDown:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Bank = S * (I % 2 == 0 ? Hand : -Hand);
			const FVector Pivot = H - Bank * 96. + D * (I * 130. - 120.);
			W.Line(Pivot, Pivot + Bank * 880. - D * 324., 90.f, I * 0.64f);
		}
		break;
	case PackIce:
		W.Wheel(H, 522.f, 7 + Stage, 134.f, 20.f, 0.f);
		W.Wheel(H, 316.f, 5, 103.f, 37.f, 0.85f);
		W.Dot(H, 151.f, 1.72f, 1.13f);
		break;

	// Moon Market. A marked scale drops one side after the other. The fulcrum
	// between the two stays low until the last weight.
	case Counterweight:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Scale = I < 2 ? S : D;
			const FVector End = Scale * (I % 2 == 0 ? Hand : -Hand);
			W.Dot(H + End * 390., 221.f, I * 0.72f, 1.12f);
			W.Line(H, H + End * 355., 61.f, I * 0.72f);
		}
		W.Dot(H, 186.f, (2 + Stage) * 0.72f);
		break;
	case SilverRain:
		for (int32 I = 0; I < 5 + Stage; ++I)
		{
			if (I % 2 == 0) { W.Track(110.f, I * 0.36f); }
			else { W.Wheel(H, 395.f, 4, 96.f, 41.f * I, I * 0.36f); }
		}
		break;
	case DebtCollector:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector A = B + W.Ray(34.f * (I - 1)) * 375.;
			W.Line(A, H + (H - A).GetSafeNormal2D() * 260., 70.f, I * 0.61f);
		}
		break;

	// Coral Grave. Four opened tombs break in pairs. The Saint calls its guard
	// from the first pair. The long axis between them is dangerous on the third beat.
	case BoneChoir:
		for (int32 I = 0; I < 4; ++I)
		{
			W.Dot(H + W.Ray(I * 90.f) * 440., 130.f, I % 2 == 0 ? 0.f : 0.72f);
		}
		W.Across(H, D, 680.f, 87.f, 1.5f);
		if (Stage) { W.Across(H, S, 680.f, 87.f, 2.18f); }
		break;
	case Pallbearers:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Step = H + D * (280. * (I - 1));
			W.Dot(Step + S * (I % 2 ? 122. : -122.) * Hand, 147.f, 0.42f * I);
			W.Dot(Step + S * (I % 2 ? -416. : 416.) * Hand, 147.f, 0.42f * I);
		}
		break;
	case LastRites:
		W.Across(H, D, 870.f, 72.f, 0.f);
		W.Across(H + D * 225., S, 560.f, 72.f, 0.64f);
		W.Wheel(H + D * 225., 310.f, 6, 100.f, 30.f, 1.29f);
		W.Track(132.f + 15.f * Stage, 2.05f);
		break;

	// Storm Loom. The shuttle lays a live thread across each pair of spools.
	case Shuttle:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Centre = H + D * (275. * (I - 1));
			const FVector Bank = S * (I % 2 == 0 ? Hand : -Hand);
			W.Dot(Centre + Bank * 572., 104.f, I * 0.48f);
			W.Line(Centre + Bank * 572., Centre - Bank * 572. + D * 128., 67.f, I * 0.48f + 0.34f);
		}
		break;
	case SplitCircuit:
		for (int32 I = 0; I <= Stage + 1; ++I)
		{
			const FVector Node = H + W.Ray(90.f + I * 120.f) * 376.;
			W.Pour(Node, 124.f, 0.f, EGloamBossFloor::Water);
			W.Line(B, Node, 56.f, 0.38f + I * 0.62f);
			W.Line(Node, H, 56.f, 0.73f + I * 0.62f);
		}
		break;
	case CopperWarp:
		for (int32 I = -2; I <= 2; ++I)
		{
			const FVector Line = H + S * (320. * I);
			W.Across(Line, D, 780.f, 59.f, 0.f);
			W.Across(Line + S * 160., D, 780.f, 56.f, 0.94f);
		}
		if (Stage) { W.Across(H, S, 850.f, 82.f, 1.92f); }
		break;

	// Pale Library. Quills strike their margins, then pass through the blank line.
	case Blotter:
		for (int32 Row : { -1, 1 })
		{
			W.Across(H + S * (Row * 290.), D, 590.f, 110.f, 0.f);
		}
		W.Track(156.f, 1.04f);
		if (Stage) { W.Track(130.f, 1.84f); }
		break;
	case TurnLeaf:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Spine = H - D * 286.;
			W.Line(Spine, Spine + W.Ray(-60.f + 30.f * I) * 940., 77.f, I * 0.50f);
		}
		break;
	case Redaction:
		for (int32 Row = 0; Row < 4 + Stage; ++Row)
		{
			const FVector Start = H + D * (242. * (Row - 2));
			const FVector Gap = Start + S * ((Row % 3 - 1) * 215. * Hand);
			W.Line(Start - S * 820., Gap - S * 204., 88.f, Row * 0.44f);
			W.Line(Gap + S * 204., Start + S * 820., 88.f, Row * 0.44f);
		}
		break;

	// Hive. Six wax cells around a central brood. Only full cells hatch.
	case BroodCells:
		for (int32 I = 0; I < 6; ++I)
		{
			W.Dot(H + W.Ray(30.f + I * 60.f) * 425., I % 2 ? 104.f : 142.f, I % 2 ? 0.86f : 0.f);
		}
		W.Dot(H, 176.f, 1.62f);
		break;
	case WaxHive:
		for (int32 I = 0; I < 6; ++I)
		{
			const FVector A = H + W.Ray(I * 60.f) * 490.;
			const FVector C = H + W.Ray(I * 60.f + 60.f) * 490.;
			W.Line(A, C, 58.f, (I % 2) * 0.58f);
		}
		for (int32 I = 0; I <= Stage; ++I) { W.Track(138.f, 1.35f + I * 0.58f); }
		break;
	case StingFlight:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Start = H + W.Ray(I * 137.f) * 708.;
			W.Line(Start, H + (H - Start) * 0.33, 52.f, I * 0.38f);
		}
		break;

	// Star Prison. Step over one link at a time while the chains are winding in.
	case LockChain:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector At = B + D * FMath::Max(210., Distance - I * 205.);
			W.Across(At, S, 290.f + 120.f * I, 61.f, I * 0.49f);
		}
		W.Dot(B, 269.f, 1.68f + 0.4f * Stage, 1.25f);
		break;
	case PrisonBars:
		for (int32 I = 0; I < 3; ++I)
		{
			const FVector Off = S * (720. - 290. * I);
			W.Across(H - Off, D, 885.f, 72.f, 0.56f * I);
			W.Across(H + Off, D, 885.f, 72.f, 0.56f * I);
		}
		W.Across(H, S, 880.f, 75.f, 1.92f);
		break;
	case BlackOrbit:
		for (int32 I = 0; I < 6 + Stage; ++I)
		{
			const FVector Orb = W.Ray(36.f * I) * FMath::Clamp(Distance, 335., 820.);
			W.Dot(B + Orb, 133.f, I * 0.31f);
			W.Dot(B - Orb, 133.f, I * 0.31f);
		}
		break;

	// Lantern Fen. When the lights sink, something else crawls up.
	case FenLures:
		for (int32 I = 0; I < 3; ++I)
		{
			const FVector Light = H + W.Ray(I * 120.f + 60.f) * 462.;
			W.Dot(Light, 141.f, I * 0.42f).PatchSeconds = 2.7f;
			W.Line(Light, H, 57.f, 0.68f + I * 0.42f);
		}
		if (Stage) { W.Track(132.f, 2.34f); }
		break;
	case MarshGas:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Dot(H + S * (I * 270. - 270.) * Hand, 148.f, I * 0.45f).PatchSeconds = 2.4f;
		}
		W.Track(168.f, 1.72f + 0.41f * Stage);
		break;
	case WickTrail:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			W.Track(108.f, 0.46f * I);
			W.Element(I % 2 == 0 ? EGloamElement::Brine : EGloamElement::Volt);
		}
		break;

	// Bone Flats. The skull draws a lane, then a broken row of ribs wakes up on both sides.
	case Stampede:
	{
		const FVector End = B + D * FMath::Clamp(Distance + 265., 745., 1510.);
		W.Line(B, End, 144.f, 0.f, 1.4f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Rib = FMath::Lerp(B, End, (I + 1.) / (2. + Stage));
			W.Across(Rib, S, 440.f, 64.f, 0.84f + I * 0.37f);
		}
		break;
	}
	case JawTrap:
		for (int32 Way : { -1, 1 })
		{
			for (int32 Tooth = -1; Tooth <= 1; ++Tooth)
			{
				W.Dot(H + S * (Tooth * 284.) + D * (Way * 306.), 113.f, Way < 0 ? 0.f : 0.68f);
			}
		}
		W.Across(H, S, 480.f, 119.f, 1.5f);
		if (Stage == 2) { W.Track(153.f, 2.37f); }
		break;
	case Vertebrae:
		for (int32 I = 0; I < 5 + Stage; ++I)
		{
			W.Dot(B + D * (I * 202. + 226.), 141.f, 0.27f * I, 1.08f);
		}
		W.Across(H, S, 662.f, 80.f, 1.9f + 0.22f * Stage);
		break;

	// Echo Wells. The singer's sound goes out in rings. Follow after each ring.
	case Undertone:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Wheel(B, 275.f + 216.f * I, 6 + I, 102.f, 22.f * I, 0.55f * I);
		}
		break;
	case SoundWaves:
		for (int32 I = 0; I < 4; ++I)
		{
			const FVector Crest = H + D * (I * 312. - 312.);
			W.Across(Crest, S, 712.f, 90.f, 0.51f * I);
			if (Stage) { W.Dot(Crest, 156.f, 1.74f + 0.51f * (3 - I)); }
		}
		break;
	case Counterpoint:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Track(124.f, I * 0.83f);
			W.Across(B, W.Ray(I * 68.f), 1375.f, 59.f, 0.44f + I * 0.83f);
		}
		break;

	// Needle Sea. The Heron marks its landing, rises and leaves a splintered fan behind it.
	case SpearDive:
		W.Dot(H, 223.f, 0.f, 1.32f);
		for (int32 I = -1 - Stage; I <= 1 + Stage; ++I)
		{
			const FVector Ray = W.Ray(I * 35.f);
			W.Line(H + Ray * 184., H + Ray * 735., 51.f, 0.92f);
		}
		break;
	case IcePins:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Offset = (I % 2 ? D : S) * (I < 2 ? 376. : 208.);
			W.Dot(H + Offset, 115.f, I * 0.56f);
			W.Dot(H - Offset, 115.f, I * 0.56f);
		}
		W.Track(142.f, 0.56f * (4 + Stage));
		break;
	case CrystalFan:
		for (int32 I = -2; I <= 2; ++I)
		{
			const FVector A = W.Ray(30.f * I);
			const FVector C = W.Ray(30.f * I + 15.f);
			W.Line(B + A * 242., B + A * 1220., 47.f, 0.f);
			W.Line(B + C * 242., B + C * 1220., 47.f, 0.88f);
		}
		if (Stage) { W.Dot(B, 260.f, 1.86f); }
		break;

	// Tar Wharf. A broadside sweeps the harbour. Tar is harmless until hit by fire.
	case BlackFleet:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Mine = H + S * (I * 298. - 298.) * Hand;
			W.Pour(Mine, 138.f, I * 0.22f, EGloamBossFloor::Oil);
			W.Dot(Mine, 162.f, 0.52f + 0.34f * I, 1.08f);
		}
		W.Track(176.f, 1.86f + 0.28f * Stage);
		break;
	case BilgeFire:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Off = W.Ray(70.f * I) * 328.;
			W.Pour(H + Off, 124.f, 0.f, EGloamBossFloor::Oil);
			W.Pour(H - Off, 124.f, 0.f, EGloamBossFloor::Oil);
			W.Line(H + Off * 1.8, H - Off * 1.8, 58.f, 0.66f + I * 0.71f);
		}
		break;
	case Broadside:
		for (int32 I = -2; I <= 2; ++I)
		{
			const FVector Port = B + S * (I * 232.);
			W.Line(Port, Port + D * 1460., 74.f, 0.35f * (2.f + I * Hand));
		}
		if (Stage) { W.Track(164.f, 2.f); }
		break;

	// Tide Clock. Two hands cross at the old shadow. On the second pass the shadow moves.
	case BlackNoon:
		W.Across(H, D, 1220.f, 70.f, 0.f);
		W.Across(H, S, 1220.f, 70.f, 0.f);
		for (int32 I = 1; I <= 1 + Stage; ++I)
		{
			W.Across(H, W.Ray(I * 35.f), 1050.f, 63.f, I * 0.86f);
			W.Track(131.f, I * 0.86f + 0.33f);
		}
		break;
	case TwinHands:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Line(B, B + W.Ray(25.f * I) * 1460., 60.f, I * 0.62f);
			W.Line(B, B + W.Ray(180.f - I * 25.f) * 1150., 52.f, I * 0.62f);
		}
		break;
	case Sundown:
		W.Wheel(H, 430.f, 8, 108.f, 0.f, 0.f, 0.25f);
		W.Dot(H, 221.f, 1.98f, 1.28f);
		if (Stage) { W.Wheel(H, 460.f, 8, 112.f, 22.5f, 2.91f); }
		break;

	// Last Light. The tide gains colours with each stage. Water, lightning and
	// ember take their turns. The discharge only follows once the water is down.
	case ColourTide:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Centre = H + D * (340. * (I - 1));
			W.Pour(Centre, 141.f, 0.f, EGloamBossFloor::Water);
			W.Across(Centre, S, 855.f, 96.f, I * 0.56f);
			W.Element(I % 2 == 0 ? EGloamElement::Brine : EGloamElement::Volt);
		}
		W.Wheel(H, 419.f, 7, 122.f, Stage * 20.f, 1.32f + Stage * 0.56f);
		W.Track(163.f, 2.21f + Stage * 0.56f);
		W.Element(Stage == 2 ? EGloamElement::Ember : EGloamElement::Volt);
		break;
	case SkyRibbon:
		for (int32 I = 0; I < 7 + Stage; ++I)
		{
			const FVector Crest = H + S * ((I - 3) * 197.) + D * (FMath::Sin((I - 3) * 1.2f) * 390.);
			W.Dot(Crest, 143.f, I * 0.28f);
			W.Element(I % 2 ? EGloamElement::Brine : EGloamElement::Volt);
		}
		break;
	case StarNursery:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector StarAt = H + W.Ray(I * 144.f + 30.f) * 515.;
			W.Dot(StarAt, 143.f, I * 0.55f);
			W.Line(StarAt, H + (H - StarAt) * 0.35, 52.f, I * 0.55f + 0.43f);
		}
		break;
#include "GloamDeepScores.inl"
#include "GloamSeaScores.inl"
	default: break;
	}
	W.Finish(First);
}
