#include "Rules/GloamManner.h"

#define LOCTEXT_NAMESPACE "GloamManner"

namespace GloamMannerLocal
{
	FVector Along(const FVector& From, float Degrees, float Far)
	{
		const double Turn = static_cast<double>(Degrees) * UE_DOUBLE_TWO_PI / 360.0;
		return FVector(From.X + FMath::Cos(Turn) * Far, From.Y + FMath::Sin(Turn) * Far, From.Z);
	}

	double Dot2D(const FVector& A, const FVector& B) { return A.X * B.X + A.Y * B.Y; }
}

const GloamManner::FNumbers& GloamManner::Numbers(EGloamManner Manner)
{
	static const FNumbers All[] = {
		{},
		{ 270.f, 130.f, 980.f, 1150.f, 1.0e6f, 0.7f, 640.f, 0.5f, 120.f },
		{ -330.f, 190.f, 780.f, 820.f, 300.f, 0.95f, 430.f, 0.35f },
	};
	static_assert(UE_ARRAY_COUNT(All) == static_cast<int32>(EGloamManner::Count), "Numbers for each");
	return All[Manner < EGloamManner::Count ? static_cast<int32>(Manner) : 0];
}

EGloamManner GloamManner::FromId(FName Id)
{
	static const FName Ahead(TEXT("Ahead"));
	static const FName Away(TEXT("Away"));
	return Id == Ahead ? EGloamManner::Ahead : Id == Away ? EGloamManner::Away : EGloamManner::Near;
}

FName GloamManner::IdOf(EGloamManner Manner) { return Manner == EGloamManner::Ahead ? FName(TEXT("Ahead")) : Manner == EGloamManner::Away ? FName(TEXT("Away")) : FName(TEXT("Near")); }

FText GloamManner::Name(EGloamManner Manner)
{
	switch (Manner)
	{
	case EGloamManner::Ahead: return LOCTEXT("Ahead", "Goes ahead");
	case EGloamManner::Away:  return LOCTEXT("Away", "Keeps away");
	default:                  return LOCTEXT("Near", "Stays near");
	}
}

FText GloamManner::Does(EGloamManner Manner)
{
	switch (Manner)
	{
	case EGloamManner::Ahead: return LOCTEXT("AheadDoes", "Walks in front and takes on foes further out. Finds them first, and is found first.");
	case EGloamManner::Away:  return LOCTEXT("AwayDoes", "Holds back and only fights who comes close or whom you hold with R3. Takes less harm.");
	default:                  return LOCTEXT("NearDoes", "Walks a little behind you and fights beside you.");
	}
}

FText GloamManner::Answer(EGloamManner Manner, int32 Who)
{
	static const FText All[6][3] = {
		{ LOCTEXT("W0", "Right behind you. Door and all."), LOCTEXT("W1", "I will knock, then."), LOCTEXT("W2", "Hanging back. Shout if you need a door.") },
		{ LOCTEXT("I0", "Close by. Share the rope."), LOCTEXT("I1", "I go first. I hear the floor better."), LOCTEXT("I2", "Good. Room to throw.") },
		{ LOCTEXT("C0", "A pleasure to be beside you."), LOCTEXT("C1", "After me, then. How novel."), LOCTEXT("C2", "I shall keep out of everybody's way.") },
		{ LOCTEXT("B0", "(Leans against your leg.)"), LOCTEXT("B1", "(Is already three doors ahead.)"), LOCTEXT("B2", "(Trots behind. Pretends it was his idea.)") },
		{ LOCTEXT("N0", "(Closes up. Clicks once.)"), LOCTEXT("N1", "(Pushes past you. It was in her way.)"), LOCTEXT("N2", "(Lets you make your own mistakes.)") },
		{ LOCTEXT("Y0", "(Comes and stands on your shadow.)"), LOCTEXT("Y1", "(Is off, looking back once.)"), LOCTEXT("Y2", "(Drops behind and watches you.)") },
	};
	return All[Who >= 0 && Who < 5 ? Who : 5][Manner < EGloamManner::Count ? static_cast<int32>(Manner) : 0];
}

bool GloamManner::IsDoorway(const FVector& At, FMayStand MayStand)
{
	// A doorway has walls on two opposite sides and is open across. Eight directions make four such pairs.
	for (int32 Pair = 0; Pair < 4; ++Pair)
	{
		const float Turn = 45.f * Pair;
		const auto Shut = [&](float Degrees) { return !MayStand(GloamMannerLocal::Along(At, Degrees, DoorHalf)); };
		if (!Shut(Turn) || !Shut(Turn + 180.f)) { continue; }
		const auto Open = [&](float Degrees) { return MayStand(GloamMannerLocal::Along(At, Degrees, DoorHalf)) || MayStand(GloamMannerLocal::Along(At, Degrees, DoorHalf * 0.5f)); };
		if (Open(Turn + 90.f) || Open(Turn + 270.f)) { return true; }
	}
	return false;
}

FVector GloamManner::Place(EGloamManner Manner, const FVector& Hero, const FVector& Way, const FVector& Speed, float Side, FMayStand MayStand, FMayWalk MayWalk)
{
	const FNumbers& Own = Numbers(Manner);
	const FVector Across(-Way.Y, Way.X, 0.0);
	const FVector Lead(Speed.X * 0.18, Speed.Y * 0.18, 0.0);
	const auto At = [&](float Fore, float Aside) { return Hero + Way * Fore + Across * (Aside * Side) + Lead; };
	const auto Fits = [&](const FVector& Spot) { return MayStand(Spot) && MayWalk(Hero, Spot) && !IsDoorway(Spot, MayStand); };
	// Its own place, then nearer to the hero, then the other side. In a passage everything is a doorway: then beside the hero's line,
	// and right on it only behind his back.
	for (const float Share : { 1.f, 0.7f, 0.45f })
	{
		for (const float Hand : { 1.f, -1.f })
		{
			const FVector Spot = At(Own.Fore * Share, Own.Aside * Hand);
			if (Fits(Spot)) { return Spot; }
		}
	}
	for (const float Fore : { Own.Fore, -175.f, -90.f })
	{
		for (const float Aside : { OffLine, -OffLine, 0.f })
		{
			const FVector Spot = At(Fore, Aside);
			if ((Aside != 0.f || Fore < 0.f) && MayStand(Spot) && MayWalk(Hero, Spot)) { return Spot; }
		}
	}
	return Hero;
}

FVector GloamManner::PlaceFrom(EGloamManner Manner, const FVector& Here, const FVector& Hero, const FVector& Way, const FVector& Speed, float Side, FMayStand MayStand, FMayWalk MayWalk)
{
	if (Manner != EGloamManner::Ahead) { return Place(Manner, Hero, Way, Speed, Side, MayStand, MayWalk); }
	const FVector Across(-Way.Y, Way.X, 0.0);
	const FVector Off = Here - Hero;
	const double Fore = GloamMannerLocal::Dot2D(Off, Way);
	const double Aside = GloamMannerLocal::Dot2D(Off, Across);
	if (Fore > 90.0 || Fore < -DoorClear) { return Place(Manner, Hero, Way, Speed, Side, MayStand, MayWalk); }
	const float Hand = Aside < 0.0 ? -1.f : 1.f;
	if (FMath::Abs(Aside) >= PassAside) { return Place(Manner, Hero, Way, Speed, Hand, MayStand, MayWalk); }
	// Right behind him or right before his feet: first to the side.
	const FVector Lead(Speed.X * 0.18, Speed.Y * 0.18, 0.0);
	for (const float Turn : { Hand, -Hand })
	{
		const FVector Spot = Hero + Lead + Way * FMath::Clamp(Fore + 80.0, -200.0, 160.0) + Across * (OffLine * Turn);
		if (MayStand(Spot) && MayWalk(Hero, Spot)) { return Spot; }
	}
	return Place(EGloamManner::Near, Hero, Way, Speed, Side, MayStand, MayWalk);
}

bool GloamManner::ClearDoor(const FVector& Here, const FVector& OwnSpeed, const FVector& Hero, const FVector& HeroSpeed, FMayStand MayStand, FMayWalk MayWalk, FVector& OutGoal)
{
	using namespace GloamMannerLocal;
	const FVector To = Here - Hero;
	const double Far = To.Size2D();
	if (Far > DoorClear || Far < 1.0 || HeroSpeed.Size2D() < 60.0) { return false; }
	// Coming, not going: it may stand in the door behind the hero's back.
	const FVector Line = HeroSpeed.GetSafeNormal2D();
	if (Dot2D(OwnSpeed, Line) >= HeroSpeed.Size2D() * 0.95) { return false; }
	if (Dot2D(To, Line) < Far * 0.35 || !IsDoorway(Here, MayStand)) { return false; }
	// Out of the doorway; in a long passage at least out of the way, to one side.
	for (const bool bOut : { true, false })
	{
		double Best = 1.0e9;
		for (int32 Turn = 0; Turn < 16; ++Turn)
		{
			for (const float Step : { 110.f, 200.f, 320.f, 440.f })
			{
				const FVector Spot = Along(Here, 22.5f * Turn, Step);
				if (!MayStand(Spot) || !MayWalk(Here, Spot) || (bOut && IsDoorway(Spot, MayStand))) { continue; }
				const FVector From = Spot - Hero;
				const double Off = FMath::Abs(From.X * Line.Y - From.Y * Line.X);
				if (!bOut && Off < OffLine) { continue; }
				// Rather through the door than back past the hero, and out of the way.
				const double Cost = Step + (Off < OffLine ? 260.0 : 0.0) + (Dot2D(Spot - Here, Line) < 0.0 ? 160.0 : 0.0);
				if (Cost < Best) { Best = Cost; OutGoal = Spot; }
			}
		}
		if (Best < 1.0e8) { return true; }
	}
	return false;
}

float GloamManner::Outside(const FMark& Mark, const FVector& At)
{
	double Gap;
	if (Mark.bLane)
	{
		const FVector Way(Mark.To.X - Mark.From.X, Mark.To.Y - Mark.From.Y, 0.0);
		const FVector Off(At.X - Mark.From.X, At.Y - Mark.From.Y, 0.0);
		const double Long = Way.SizeSquared2D();
		const double Share = Long > 1.0 ? FMath::Clamp(GloamMannerLocal::Dot2D(Off, Way) / Long, 0.0, 1.0) : 0.0;
		Gap = (Off - Way * Share).Size2D();
	}
	else { Gap = FVector::Dist2D(At, Mark.From); }
	return static_cast<float>(Gap) - Mark.Half;
}

bool GloamManner::IsWarned(TConstArrayView<FMark> Marks, const FVector& At, float Body)
{
	for (const FMark& Mark : Marks) { if (Outside(Mark, At) < Body) { return true; } }
	return false;
}

bool GloamManner::LeaveMarks(TConstArrayView<FMark> Marks, const FVector& Here, float Body, FMayStand MayStand, FMayWalk MayWalk, FVector& OutGoal)
{
	bool bNoticed = false;
	for (const FMark& Mark : Marks) { bNoticed = bNoticed || (Mark.Age >= NoticeSeconds && Outside(Mark, Here) < Body); }
	if (!bNoticed) { return false; }
	double Best = 1.0e9;
	for (int32 Ring = 1; Ring <= 12 && Best > 1.0e8; ++Ring)
	{
		const float Step = 55.f * Ring;
		for (int32 Turn = 0; Turn < 24; ++Turn)
		{
			const FVector Spot = GloamMannerLocal::Along(Here, 15.f * Turn, Step);
			if (!MayStand(Spot) || IsWarned(Marks, Spot, Body + 8.f) || !MayWalk(Here, Spot)) { continue; }
			// Of the places on this ring the one that is furthest from every mark.
			double Room = 400.0;
			for (const FMark& Mark : Marks) { Room = FMath::Min(Room, static_cast<double>(Outside(Mark, Spot))); }
			if (-Room < Best) { Best = -Room; OutGoal = Spot; }
		}
	}
	if (Best < 1.0e8) { return true; }
	double Furthest = -1.0e9;
	for (int32 Turn = 0; Turn < 24; ++Turn)
	{
		const FVector Spot = GloamMannerLocal::Along(Here, 15.f * Turn, 240.f);
		if (!MayStand(Spot) || !MayWalk(Here, Spot)) { continue; }
		double Room = 1.0e9;
		for (const FMark& Mark : Marks) { Room = FMath::Min(Room, static_cast<double>(Outside(Mark, Spot))); }
		if (Room > Furthest) { Furthest = Room; OutGoal = Spot; }
	}
	return Furthest > -1.0e8;
}

#undef LOCTEXT_NAMESPACE
