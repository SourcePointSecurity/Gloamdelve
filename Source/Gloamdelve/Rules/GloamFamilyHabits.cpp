// The habits of the thirty weapons that came last (round eleven's rows): what each one adds to its row. The ten older ones stand in
// GloamFamilies.cpp. Only rules; Hero/GloamForgeHandRows.cpp plays the deeds.
#include "Rules/GloamFamilies.h"

namespace GloamFamilyHabitsLocal
{
	constexpr float FogHolds = 2.5f;                // seconds that a foe stays in the fog of a censer
	constexpr float Together = 1.f;                 // seconds between two hits that count as a pair
	constexpr float OneShot = 0.12f;                // arrows that left the string together
	constexpr float OtherSide = 60.f;               // degrees
	constexpr float NetHolds = 4.f;
	constexpr float PinHolds = 0.8f;
	constexpr float FlameReach = 120.f;
	constexpr float NeighborReach = 200.f;
	constexpr float AwayFor = 0.7f;                 // seconds without a blow until the claws are up
	constexpr int32 TouchesKept = 32;
}

float FGloamRowHand::Sooner() const
{
	float Quick = 1.f;
	if (const FGloamArmWork* Quicker = Word(TEXT("quicken")))
	{
		Quick *= FMath::Pow(1.f - Quicker->A, static_cast<float>(FMath::Min(At, static_cast<int32>(Quicker->B))));
	}
	if (const FGloamArmWork* Fresh = Word(TEXT("newfoe"))) { Quick /= 1.f + FMath::Min(Fresh->A * Met.Num(), Fresh->B); }
	if (const FGloamArmWork* Catch = Word(TEXT("catch"))) { Quick /= 1.f + Catch->A * FMath::Min(Catches, static_cast<int32>(Catch->B)); }
	return FMath::Clamp(Quick, 0.5f, 1.f);
}

float FGloamRowHand::Wider() const
{
	const FGloamArmWork* Wide = Word(TEXT("wideafter"));
	return Wide && bAfterRing && Move().Shape == EGloamMove::Cut ? 1.f + Wide->A : 1.f;
}

float FGloamRowHand::Echoes() const
{
	const FGloamArmWork* Wall = Word(TEXT("wallback"));
	return Wall && Move().Shape == EGloamMove::Ring ? Wall->A : 0.f;
}

int32 FGloamRowHand::Bounces(float& OutMore) const
{
	const FGloamArmWork* Bounce = Word(TEXT("bounce"));
	OutMore = Bounce ? Bounce->B : 0.f;
	return Bounce && Move().Shape == EGloamMove::Toss ? static_cast<int32>(Bounce->A) : 0;
}

bool FGloamRowHand::ComesBack() const { return Move().Shape == EGloamMove::Toss && Word(TEXT("catch")) != nullptr; }
bool FGloamRowHand::IsSlowShot() const { return Word(TEXT("meet")) != nullptr; }

float FGloamRowHand::FrontGuard(float Clock) const
{
	const FGloamArmWork* Guard = Word(TEXT("frontguard"));
	const bool bUp = bStruck ? Clock - LastAt > GloamFamilyHabitsLocal::AwayFor : Number == 0;      // also before the first blow of a floor
	return Guard && bUp ? Guard->A : 0.f;
}

void FGloamRowHand::Walked(float More) { Meters = FMath::Min(Meters + FMath::Max(More, 0.f), 100.f); }
void FGloamRowHand::Caught() { ++Catches; }

bool FGloamRowHand::TwiceOn(uint32 Key) const
{
	// While the first foes of a blow are struck, This still holds those of the blow before.
	const bool bBegun = ThisAt == Number;
	return (bBegun ? LastAtNumber : ThisAt) == Number - 1 && Number > 0 && (bBegun ? Last : This).Contains(Key);
}

FGloamRowTouch FGloamRowHand::Touch(const FGloamRowSeen& Foe, float Clock) const
{
	FGloamRowTouch Out;
	if (!IsOn()) { return Out; }
	Out.Crit = More(Fogged, Foe.Key, Clock);
	if (const FGloamArmWork* Fourth = Word(TEXT("fourthcrit")))
	{
		const int32 First = static_cast<int32>(Fourth->A);
		if (At == First && RowHits - (LandedAt == Number ? 1 : 0) >= First) { Out.Crit = 1.f; }
	}
	if (const FGloamArmWork* Same = Word(TEXT("samefoe")); Same && TwiceOn(Foe.Key))
	{
		Out.bStagger = true;
		Out.StaggerExtra = Same->A;
	}
	return Out;
}

void FGloamRowHand::LandedMore(const FGloamRowSeen& Foe, float Clock, TArray<FGloamRowDeed>& Out)
{
	using namespace GloamFamilyHabitsLocal;
	using EWhat = FGloamRowDeed::EWhat;
	const auto Put = [&Out](EWhat What, float Reach, float Share, float Seconds)
	{
		FGloamRowDeed& Deed = Out.AddDefaulted_GetRef();
		Deed.What = What;
		Deed.Reach = Reach;
		Deed.Share = Share;
		Deed.Seconds = Seconds;
	};
	const auto Nth = [this](const FGloamArmWork* Of) { return Of && Of->A >= 1.f && Blows % static_cast<int32>(Of->A) == 0; };

	const bool bNewBlow = ThisAt != Number;
	if (bNewBlow)
	{
		Last = MoveTemp(This);
		LastAtNumber = ThisAt;
		This.Reset();
		ThisAt = Number;
	}
	This.AddUnique(Foe.Key);
	if (Met.Num() < TouchesKept) { Met.AddUnique(Foe.Key); }
	const bool bLast = IsLast();
	const EGloamMove Shape = Move().Shape;

	// Once for a blow.
	if (bNewBlow)
	{
		if (const FGloamArmWork* Flame = Word(TEXT("flame")); Nth(Flame)) { Put(EWhat::Flame, FlameReach, Flame->C * 0.5f, Flame->B); }
		if (const FGloamArmWork* Vent = Word(TEXT("vent")); Nth(Vent)) { Put(EWhat::RingHere, Vent->B, Vent->C, 0.f); }
	}

	// For every foe.
	if (const FGloamArmWork* Lift = Word(TEXT("lift")); Lift && At + 1 == static_cast<int32>(Lift->A) && !Foe.bLarge) { Put(EWhat::Lift, 0.f, 0.f, Lift->B); }
	if (const FGloamArmWork* Crack = Word(TEXT("crack"))) { Put(EWhat::Slow, 0.f, Crack->B, Crack->A); }
	if (const FGloamArmWork* Knock = Word(TEXT("knock"))) { Put(EWhat::Bump, 150.f, Knock->A, 0.f); }
	if (const FGloamArmWork* Drag = Word(TEXT("dragged")); Drag && Shape == EGloamMove::Pull) { Put(EWhat::Bump, 170.f, Drag->A, 0.f); }
	if (const FGloamArmWork* Loose = Word(TEXT("loose")); Loose && bLast) { Put(EWhat::Bump, 190.f, Loose->A, 0.f); }
	if (Word(TEXT("passon")) && bLast) { Put(EWhat::Pin, NeighborReach, 0.f, PinHolds); }
	if (const FGloamArmWork* Spread = Word(TEXT("spread")); Spread && bLast) { Put(EWhat::Spread, Spread->A, 0.f, 0.f); }
	if (const FGloamArmWork* Net = Word(TEXT("share")); Net && bLast) { Put(EWhat::Net, 0.f, Net->A, NetHolds); }
	if (Word(TEXT("feeds")) && Blows % 4 == 0) { Put(EWhat::Feed, 0.f, 0.f, 0.f); }
	if (const FGloamArmWork* Fog = Word(TEXT("fogcrit"))) { FGloamRowHand::Put(Fogged, Foe.Key, Clock + FogHolds, Fog->A, Clock); }
	if (const FGloamArmWork* Wear = Word(TEXT("wear")))
	{
		FGloamRowHand::Put(Worn, Foe.Key, Clock + Wear->C, FMath::Min(More(Worn, Foe.Key, Clock) + Wear->A, Wear->B), Clock);
	}

	// Two hits that belong together.
	const FGloamArmWork* Meet = Word(TEXT("meet"));
	const FGloamArmWork* Sides = Word(TEXT("twosides"));
	if (Meet || Sides)
	{
		const int32 Was = Touched.IndexOfByPredicate([&Foe](const FTouched& Each) { return Each.Key == Foe.Key; });
		bool bRings = false;
		if (Was != INDEX_NONE)
		{
			const float Ago = Clock - Touched[Was].At;
			const float Turned = FMath::Abs(FMath::FindDeltaAngleDegrees(Touched[Was].Bearing, Foe.Bearing));
			bRings = Ago <= Together && (Meet || Ago <= OneShot || Turned >= OtherSide);
			Touched.RemoveAt(Was);
		}
		if (bRings)
		{
			if (Meet) { Put(EWhat::RingAt, Meet->A, Meet->B, 0.f); }
			else { Put(EWhat::RingAt, 160.f, Sides->A, 0.f); }
		}
		else
		{
			if (Touched.Num() >= TouchesKept) { Touched.RemoveAt(0); }
			FTouched& New = Touched.AddDefaulted_GetRef();
			New.Key = Foe.Key;
			New.At = Clock;
			New.Bearing = Foe.Bearing;
		}
	}
}
