#include "World/GloamBargeRules.h"

#include "Foes/GloamFoeTools.h"
#include "Rules/GloamDice.h"

namespace GloamBargeRulesLocal
{
	using namespace GloamBargeRules;
	constexpr int32 Kinds = static_cast<int32>(EStretch::Count);
	constexpr int32 DicePlan = 100;                     // of EWho::Journey, which GloamBelow uses up to 1
	constexpr int32 DiceLoose = 101;
}

const GloamBargeRules::FRow& GloamBargeRules::RowOf(EStretch Kind)
{
	// Kind, name, sign, words; share, waves, most, health, elite; blow, every; thing, every; light, healing.
	static const FRow List[] =
	{
		{ EStretch::Boarders, TEXT("Boarders"), TEXT("Boarders"), TEXT("They come over the rail"), 0.30f, 3, 6, 1.f, false, EBlow::None, 0.f, EThing::Crate, 17.f, 1.f, 0.f },
		{ EStretch::Captain, TEXT("Captain"), TEXT("Their captain"), TEXT("Something heavy climbs on board"), 0.10f, 2, 3, 1.f, true, EBlow::None, 0.f, EThing::None, 0.f, 1.f, 0.f },
		{ EStretch::Harpoons, TEXT("Harpoons"), TEXT("Harpoons on the bank"), TEXT("Strike the posts and the harpoons fall silent"), 0.18f, 2, 5, 1.f, false, EBlow::Harpoon, 3.f, EThing::Post, 12.f, 1.f, 0.f },
		{ EStretch::Toll, TEXT("Toll"), TEXT("A chain across the canal"), TEXT("The chain holds you until they are down"), 0.30f, 2, 7, 1.f, false, EBlow::None, 0.f, EThing::None, 0.f, 1.f, 0.f },
		{ EStretch::Swarm, TEXT("Swarm"), TEXT("A nest under the arches"), TEXT("Many, and small ones"), 0.26f, 4, 9, 0.5f, false, EBlow::None, 0.f, EThing::None, 0.f, 1.f, 0.f },
		{ EStretch::Wreck, TEXT("Wreck"), TEXT("A wreck in the way"), TEXT("Its cargo floats, and its crew has woken"), 0.22f, 2, 6, 1.f, false, EBlow::None, 0.f, EThing::Crate, 6.f, 0.8f, 0.f },
		{ EStretch::Dark, TEXT("Dark"), TEXT("A dark reach"), TEXT("The lamps go down. Listen"), 0.24f, 3, 5, 1.f, false, EBlow::None, 0.f, EThing::Lamp, 14.f, 0.35f, 0.f },
		{ EStretch::Beams, TEXT("Beams"), TEXT("Low beams"), TEXT("Beams, low over the deck"), 0.08f, 1, 3, 1.f, false, EBlow::Beam, 3.8f, EThing::Crate, 19.f, 1.f, 0.f },
		{ EStretch::Cargo, TEXT("Cargo"), TEXT("Lost cargo"), TEXT("Strike the crates as they go by"), 0.06f, 1, 3, 1.f, false, EBlow::None, 0.f, EThing::Crate, 4.f, 1.f, 0.f },
		{ EStretch::Quiet, TEXT("Quiet"), TEXT("Quiet water"), TEXT("Nothing but water. You catch your breath"), 0.f, 0, 0, 1.f, false, EBlow::None, 0.f, EThing::Crate, 22.f, 0.9f, 0.2f },
		{ EStretch::Rockfall, TEXT("Rockfall"), TEXT("Falling rock"), TEXT("The roof is coming down"), 0.08f, 1, 3, 1.f, false, EBlow::Rock, 2.2f, EThing::Crate, 15.f, 0.9f, 0.f },
		{ EStretch::Wheels, TEXT("Wheels"), TEXT("The old wheelworks"), TEXT("Paddles across the deck"), 0.06f, 1, 3, 1.f, false, EBlow::Wheel, 2.8f, EThing::Crate, 16.f, 1.f, 0.f },
		{ EStretch::Narrows, TEXT("Narrows"), TEXT("The narrows"), TEXT("Keep away from the rail"), 0.08f, 1, 3, 1.f, false, EBlow::Wall, 4.6f, EThing::None, 0.f, 0.8f, 0.f },
		{ EStretch::Lamps, TEXT("Lamps"), TEXT("A row of dead lamps"), TEXT("Strike every lamp as it goes by. All six, and it pays"), 0.06f, 1, 3, 1.f, false, EBlow::None, 0.f, EThing::Lamp, 6.f, 0.7f, 0.f },
	};
	static_assert(UE_ARRAY_COUNT(List) == GloamBargeRulesLocal::Kinds, "One row for each stretch");
	return List[FMath::Clamp(static_cast<int32>(Kind), 0, GloamBargeRulesLocal::Kinds - 1)];
}

GloamBargeRules::EStretch GloamBargeRules::FindStretch(const FString& Id)
{
	for (int32 Index = 0; Index < GloamBargeRulesLocal::Kinds; ++Index) { if (Id.Equals(RowOf(static_cast<EStretch>(Index)).Id, ESearchCase::IgnoreCase)) { return static_cast<EStretch>(Index); } }
	return EStretch::Count;
}

float GloamBargeRules::WaveAt(const FRow& Of, int32 Wave)
{
	return 3.f + Wave * (ArmSeconds - 20.f) / FMath::Max(1, Of.Waves);
}

const GloamBargeRules::FBlowRow& GloamBargeRules::BlowOf(EBlow Kind)
{
	static const FBlowRow List[] =
	{
		{ 0.f, 1.f, 0.f, 0.f, false, false, 0.f },
		{ 300.f, 1.9f, 0.18f, 700.f, false, false, 4200.f },        // Beam
		{ 180.f, 2.0f, 0.15f, 500.f, false, false, 2600.f },        // Wall: only ever along a rail
		{ 160.f, 1.5f, 0.16f, 600.f, true, false, 0.f },            // Wheel
		{ 90.f, 1.3f, 0.10f, 250.f, true, false, 0.f },             // Harpoon
		{ 230.f, 1.4f, 0.14f, 300.f, false, true, 0.f },            // Rock
	};
	static_assert(UE_ARRAY_COUNT(List) == static_cast<int32>(EBlow::Count), "One row for each blow");
	return List[FMath::Clamp(static_cast<int32>(Kind), 0, static_cast<int32>(UE_ARRAY_COUNT(List)) - 1)];
}

float GloamBargeRules::WayOut(EBlow Kind)
{
	const FBlowRow& One = BlowOf(Kind);
	if (Kind == EBlow::None) { return 0.f; }
	// Out of a circle there is always a way along the deck. Out of a band by a rail there is only the one side.
	return One.bCircle ? GloamFair::OutOfCircle(One.Half) : One.Half + GloamFair::OutOfLine(One.Half);
}

float GloamBargeRules::LaneOf(EBlow Kind, float HeroAside, float Dice)
{
	const float Half = BlowOf(Kind).Half;
	if (Kind == EBlow::Wall) { return (HeroAside >= 0.f ? 1.f : -1.f) * (HalfWide - Half); }
	return FMath::Clamp(HeroAside + FMath::Lerp(-160.f, 160.f, FMath::Clamp(Dice, 0.f, 1.f)), -HalfWide + Half, HalfWide - Half);
}

// ---------------------------------------------------------------- The way through the tunnels

GloamBargeRules::FPlan GloamBargeRules::MakePlan(int32 Seed)
{
	using namespace GloamBargeRulesLocal;
	FPlan Out;
	FRandomStream Rng = GloamDice::Stream(Seed, GloamDice::EWho::Journey, DicePlan);
	int32 Order[Kinds];
	for (int32 Index = 0; Index < Kinds; ++Index) { Order[Index] = Index; }
	// The fights among themselves, then the rest: no stretch twice in one ride, on whichever side.
	for (int32 Index = Fights - 1; Index > 0; --Index) { Swap(Order[Index], Order[Rng.RandHelper(Index + 1)]); }
	for (int32 Index = Kinds - 1; Index > Fights; --Index) { Swap(Order[Index], Order[Fights + Rng.RandHelper(Index - Fights + 1)]); }
	for (int32 Fork = 0; Fork < Forks; ++Fork)
	{
		const bool bFightRight = Rng.FRand() < 0.5f;
		Out.Arms[Fork * 2 + (bFightRight ? 1 : 0)] = static_cast<EStretch>(Order[Fork]);
		Out.Arms[Fork * 2 + (bFightRight ? 0 : 1)] = static_cast<EStretch>(Order[Fights + Fork]);
	}
	Out.bRudderRight = Rng.FRand() < 0.5f;
	Out.bAlongX = Rng.FRand() < 0.5f;
	return Out;
}

FString GloamBargeRules::CheckPlan(const FPlan& Plan)
{
	TSet<int32> Met;
	for (int32 Index = 0; Index < Forks * 2; ++Index)
	{
		if (Plan.Arms[Index] >= EStretch::Count) { return TEXT("an arm without a stretch"); }
		Met.Add(static_cast<int32>(Plan.Arms[Index]));
	}
	if (Met.Num() != Forks * 2) { return TEXT("the same stretch twice"); }
	for (int32 Fork = 0; Fork < Forks; ++Fork) { if (IsFight(ArmOf(Plan, Fork, false)) == IsFight(ArmOf(Plan, Fork, true))) { return TEXT("a fork without a choice"); } }
	return FString();
}

// ---------------------------------------------------------------- The deck

FIntPoint GloamBargeRules::DeckCell(int32 Along, int32 Aside, bool bAlongX)
{
	// To the right of +X lies +Y, to the right of +Y lies -X.
	return bAlongX ? FIntPoint(Water + Along, Water + Aside) : FIntPoint(Water + Wide - 1 - Aside, Water + Along);
}

FVector GloamBargeRules::DeckPoint(const FVector& Middle, double Along, double Aside, bool bAlongX)
{
	return Middle + (bAlongX ? FVector(Along, Aside, 0.0) : FVector(-Aside, Along, 0.0));
}

FGloamLayout GloamBargeRules::Deck(int32 Seed, int32 Floor, bool bAlongX)
{
	FGloamLayout Out;
	Out.Seed = Seed;
	Out.Floor = Floor;
	Out.Style = EGloamFloorStyle::Causeways;            // a rail all round, and water beyond it
	Out.Width = (bAlongX ? Long : Wide) + Water * 2;
	Out.Height = (bAlongX ? Wide : Long) + Water * 2;
	Out.Cells.Init(EGloamCell::Void, Out.Width * Out.Height);
	// Two rooms, stern and bow, so that whoever looks for another room than the first one finds it.
	Out.Rooms.SetNum(2);
	for (int32 Along = 0; Along < Long; ++Along)
	{
		for (int32 Aside = 0; Aside < Wide; ++Aside)
		{
			const FIntPoint One = DeckCell(Along, Aside, bAlongX);
			Out.Cells[One.Y * Out.Width + One.X] = EGloamCell::Room;
			Out.Rooms[Along < 5 ? 0 : 1].Cells.Add(One);
		}
	}
	for (FGloamRoom& Room : Out.Rooms) { Room.bHub = true; }                // no set, no recipe, no pillars: a deck
	Out.Rooms[0].Centre = DeckCell(2, 1, bAlongX);
	Out.Rooms[1].Centre = DeckCell(6, 1, bAlongX);
	Out.Start = DeckCell(2, 2, bAlongX);
	Out.Exit = DeckCell(7, 2, bAlongX);
	Out.StartRoom = 0;
	Out.ExitRoom = 1;
	return Out;
}

TArray<FIntPoint> GloamBargeRules::LooseCells(int32 Seed, bool bAlongX)
{
	FRandomStream Rng = GloamDice::Stream(Seed, GloamDice::EWho::Journey, GloamBargeRulesLocal::DiceLoose);
	TArray<FIntPoint> Out;
	// Not beside the rudder, the start or the hatch, and not in the corners with the lamps: those are at 0, 2, 7 and 8.
	for (const int32 Along : { 1, 4, 6 }) { Out.Add(DeckCell(Along, Rng.FRand() < 0.5f ? 0 : Wide - 1, bAlongX)); }
	return Out;
}

// ---------------------------------------------------------------- The clock

GloamBargeRules::EStretch GloamBargeRules::FClock::Now(const FPlan& Plan) const
{
	if (Taken <= 0 || IsNear()) { return EStretch::Count; }
	const int32 Fork = FMath::Min(Taken, Forks) - 1;
	return ArmOf(Plan, Fork, (Turns & (1u << Fork)) != 0);
}

bool GloamBargeRules::FClock::Step(float DeltaTime, bool bHeld)
{
	const float Time = FMath::IsFinite(DeltaTime) ? FMath::Clamp(DeltaTime, 0.f, 0.25f) : 0.f;
	if (bHeld) { Hold += Time; return false; }
	Ride = FMath::Min(Ride + Time, RideSeconds);
	if (Taken >= Forks || Ride < ForkAt(Taken)) { return false; }
	if (bRight) { Turns |= static_cast<uint8>(1u << Taken); }
	++Taken;
	Hold = 0.f;
	return true;
}

void GloamBargeRules::FClock::Repair()
{
	Ride = FMath::IsFinite(Ride) ? FMath::Clamp(Ride, 0.f, RideSeconds) : 0.f;
	Hold = FMath::IsFinite(Hold) ? FMath::Clamp(Hold, 0.f, TollMost) : 0.f;
	// The forks behind it follow from the clock alone.
	Taken = 0;
	while (Taken < Forks && Ride >= ForkAt(Taken)) { ++Taken; }
	Turns &= static_cast<uint8>((1u << Taken) - 1u);
}
