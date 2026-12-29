#include "World/GloamPasts.h"

#include "GloamLayout.h"
#include "GloamLevels.h"
#include "GloamRules.h"
#include "Rules/GloamDice.h"
#include "World/GloamPastRows.h"

#define LOCTEXT_NAMESPACE "GloamPasts"

namespace GloamPastsLocal
{
	using namespace GloamPasts;

	FRandomStream DiceFor(int32 Seed, uint32 Salt) { return FRandomStream(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), Salt))); }

	int32 Apart(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }

	FVector MiddleOf(const FGloamLayout& Layout, const FIntPoint& C)      // FGloamFloorInfo::CellToWorld, before there is one
	{
		return FVector((C.X + 0.5 - Layout.Width * 0.5) * GloamConst::CellSize, (C.Y + 0.5 - Layout.Height * 0.5) * GloamConst::CellSize, 0.0);
	}

	template <typename T, typename TAlloc>
	void Shuffle(TArray<T, TAlloc>& List, FRandomStream& Rng)
	{
		for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Rng.RandHelper(Index + 1)); }
	}

	bool IsBusy(const FGloamLayout& Layout, const FIntPoint& C, const TArray<FIntPoint>& Kept)
	{
		if (C == Layout.Start || C == Layout.Exit || C == Layout.EventCell || C == Layout.ShrineCell || Kept.Contains(C)) { return true; }
		if (Layout.LampCells.Contains(C) || Layout.ChestCells.Contains(C)) { return true; }
		for (const FGloamNook& Nook : Layout.Secrets) { if (Nook.Door == C) { return true; } }
		if (Layout.Vault.IsValid() && Layout.Vault.Door == C) { return true; }
		if (Layout.Levels.IsMouth(C, 1)) { return true; }
		for (const FIntPoint& Hazard : Layout.HazardCells) { if (Apart(Hazard, C) <= 1) { return true; } }
		return false;
	}

	bool TouchesPassage(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) }) { if (Layout.At(C + Way) == EGloamCell::Passage) { return true; } }
		return false;
	}

	// The way to the nearest wall. The two tall ones first: what leans there is seen from its front.
	bool WallOf(const FGloamLayout& Layout, const FIntPoint& C, FIntPoint& Out)
	{
		for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) }) { if (!Layout.IsOpen(C + Way)) { Out = Way; return true; } }
		return false;
	}

	FVector Round(float Degrees, float Far)
	{
		const float Angle = Degrees * (UE_PI / 180.f);
		return FVector(FMath::Cos(Angle) * Far, FMath::Sin(Angle) * Far, 0.0);
	}
}

const TArray<GloamPasts::FRow>& GloamPasts::Rows()
{
	static const TArray<FRow> List = []()
	{
		TArray<FRow> R;
		R.Reserve(Many);
		GloamPastRows::Fill(R);
		return R;
	}();
	return List;
}

const GloamPasts::FRow* GloamPasts::Find(FName Id)
{
	return Id.IsNone() ? nullptr : Rows().FindByPredicate([Id](const FRow& Row) { return Row.Id == Id; });
}

FName GloamPasts::Pick(int32 Floor, int32 Seed)
{
	if (Floor < 1 || Floor % GloamConst::BossEvery == 0) { return NAME_None; }
	// Dealt like a card and not rolled: the five floors of a road are hands of one deck, so none of them has the past of another.
	return Rows()[GloamDice::Deal(Seed, GloamDice::EWho::Past, Rows().Num())].Id;
}

FText GloamPasts::FloorName(FName Past, int32 Seed)
{
	const FRow* Row = Find(Past);
	if (!Row || Row->Words.Num() == 0 || Row->Nouns.Num() == 0) { return FText::GetEmpty(); }
	FRandomStream Rng = GloamPastsLocal::DiceFor(Seed, 0x4E414D45u);
	Rng.FRand();
	const FText Word = Row->Words[Rng.RandHelper(Row->Words.Num())];
	const FText Noun = Row->Nouns[Rng.RandHelper(Row->Nouns.Num())];
	return FText::Format(LOCTEXT("FloorName", "The {0} {1}"), Word, Noun);
}

TArray<EGloamFoeKind, TInlineAllocator<2>> GloamPasts::Leans(FName Past, EGloamBiome Biome, int32 Floor)
{
	TArray<EGloamFoeKind, TInlineAllocator<2>> Out;
	const FRow* Row = Find(Past);
	if (!Row) { return Out; }
	for (const EGloamFoeKind Kind : Row->Foes)
	{
		const FGloamFoeInfo& Info = GloamRules::Foe(Kind);
		const bool bLives = Biome >= EGloamBiome::Count || (Info.BiomeMask & FGloamBiomeMask::Bit(Biome)) != 0;
		if (bLives && Info.MinFloor <= Floor && Info.SpawnWeight > 0.f && Out.Num() < 2) { Out.Add(Kind); }
	}
	return Out;
}

float GloamPasts::FoeTaste(FName Past, EGloamBiome Biome, int32 Floor, EGloamFoeKind Kind)
{
	return !Past.IsNone() && Leans(Past, Biome, Floor).Contains(Kind) ? FoeShare : 1.f;
}

EGloamSlot GloamPasts::LootSlot(FName Past, FRandomStream& Rng)
{
	const FRow* Row = Find(Past);
	if (!Row || Row->Loot.Num() == 0 || Rng.FRand() >= LootShare) { return EGloamSlot::None; }
	return Row->Loot[Rng.RandHelper(Row->Loot.Num())];
}

int32 GloamPasts::PackSize(FName Past, int32 Usual, int32 Least)
{
	const FRow* Row = Find(Past);
	if (!Row) { return Usual; }
	if (Row->Manner == EManner::Pairs) { return FMath::Max(Least, Usual <= 4 ? 2 : 4); }
	if (Row->Manner == EManner::Gathered) { return Usual + (Usual >= 3 ? 2 : 1); }
	return Usual;
}

float GloamPasts::WakeReach(FName Past, float Usual)
{
	const FRow* Row = Find(Past);
	return Row && Row->Manner == EManner::OneByOne ? Usual * 0.3f : Usual;
}

int32 GloamPasts::PriceOf(int32 Floor) { return FMath::Clamp(30 + Floor * 9, 30, 900); }

// ---------------------------------------------------------------- The plan

TArray<GloamPasts::FProp> GloamPasts::Arrange(const FClue& Clue, const FVector& At, const FVector& WallWay, FRandomStream& Rng)
{
	using namespace GloamPastsLocal;
	TArray<FProp> Out;
	auto Put = [&Out, &At](FName Mesh, const FVector& Off, float Yaw) { if (!Mesh.IsNone()) { Out.Add({ Mesh, At + Off, Yaw }); } };
	const float Turn = Rng.RandHelper(4) * 90.f;
	const FVector Along = Round(Turn, 1.f);
	const FVector Aside(-Along.Y, Along.X, 0.0);
	switch (Clue.Way)
	{
	case EWay::Ring:
		// Something in the middle and the rest around it, all looking in. One has been moved: people were here.
		Put(Clue.Middle, FVector::ZeroVector, Turn);
		for (int32 Index = 0; Index < Clue.Count; ++Index)
		{
			const float Angle = Turn + 360.f * Index / FMath::Max(1, Clue.Count) + Rng.FRandRange(-7.f, 7.f);
			const bool bMoved = Index == Clue.Count - 1;
			Put(Clue.Around, Round(Angle, bMoved ? 190.f : 145.f), Angle + 180.f + (bMoved ? 50.f : 0.f));
		}
		break;
	case EWay::Pair:
		Put(Clue.Middle, Along * -120.0, Turn);
		Put(Clue.Middle, Along * 120.0, Turn + 180.f);
		for (int32 Index = 0; Index < Clue.Count; ++Index) { Put(Clue.Around, Aside * ((Index % 2 == 0 ? 1.0 : -1.0) * (Index / 2 + (Clue.Count > 1 ? 1 : 0)) * 90.0), Turn + 90.f * Index); }
		break;
	case EWay::Row:
		for (int32 Index = 0; Index < 3; ++Index) { Put(Clue.Middle, Along * ((Index - 1) * 150.0) + Aside * Rng.FRandRange(-12.f, 12.f), Turn + Rng.FRandRange(-5.f, 5.f)); }
		for (int32 Index = 0; Index < Clue.Count; ++Index) { Put(Clue.Around, Along * (Clue.Count > 1 ? (Index * 300.0 / (Clue.Count - 1) - 150.0) : 0.0) + Aside * 115.0, Turn + Rng.FRandRange(-30.f, 30.f)); }
		break;
	case EWay::Heap:
		Put(Clue.Middle, Round(Rng.FRandRange(0.f, 360.f), 40.f), Rng.FRandRange(0.f, 360.f));
		for (int32 Index = 0; Index < Clue.Count; ++Index) { Put(Clue.Around, Round(Index * 137.5f + Turn, 95.f + 18.f * (Index % 4)), Rng.FRandRange(0.f, 360.f)); }
		break;
	case EWay::Wall:
	{
		// The back to the wall, whatever belongs to it beside it and before it.
		const FVector Side(-WallWay.Y, WallWay.X, 0.0);
		const float Back = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(-WallWay.Y), static_cast<float>(-WallWay.X)));
		Put(Clue.Middle, WallWay * 120.0, Back);
		for (int32 Index = 0; Index < Clue.Count; ++Index)
		{
			const double Off = (Index % 2 == 0 ? 1.0 : -1.0) * (60.0 + 55.0 * (Index / 2));
			Put(Clue.Around, WallWay * -10.0 + Side * Off, Back + Rng.FRandRange(-25.f, 25.f));
		}
		break;
	}
	default:
		Put(Clue.Middle, FVector::ZeroVector, Turn);
		for (int32 Index = 0; Index < Clue.Count; ++Index) { Put(Clue.Around, Round(Turn + 60.f + 100.f * Index, 165.f), Turn + 40.f * Index); }
		break;
	}
	return Out;
}

GloamPasts::FPlan GloamPasts::PlanFor(const FGloamLayout& Layout, const FGloamFloorInfo& Info, FName Past, const TArray<FIntPoint>& Kept)
{
	using namespace GloamPastsLocal;
	FPlan Out;
	const FRow* Row = Find(Past);
	if (!Row || Info.bBossFloor || Layout.Style == EGloamFloorStyle::Arena || Info.IsMooring()) { return Out; }
	Out.Past = Past;
	FRandomStream Rng = DiceFor(Info.Seed, 0x434C5545u);

	// Rooms with nothing special in them come first: two ideas in one room are none.
	TArray<int32> Order;
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		const FGloamRoom& One = Layout.Rooms[Room];
		if (Room == Layout.StartRoom || Room == Layout.ExitRoom || One.bHub || Room == Layout.Ways.Crater || One.Cells.Num() < 4 || One.Cells.Contains(Layout.EventCell)) { continue; }
		Order.Add(Room);
	}
	Shuffle(Order, Rng);
	Order.StableSort([&Layout](int32 A, int32 B)
	{
		auto Rank = [&Layout](int32 Room) { const EGloamRoomSet Set = Layout.Rooms[Room].Set; return Set == EGloamRoomSet::None ? 0 : Set == EGloamRoomSet::Store || Set == EGloamRoomSet::Nest ? 1 : GloamLayouts::TakesMiddle(Set) || Set == EGloamRoomSet::Bridge ? 3 : 2; };
		return Rank(A) < Rank(B);
	});

	// The two with a line, then the others in the order of the dice.
	TArray<int32> Clues;
	for (int32 Index = 0; Index < Row->Clues.Num(); ++Index) { if (!Row->Clues[Index].Say.IsEmpty()) { Clues.Add(Index); } }
	TArray<int32> Quiet;
	for (int32 Index = 0; Index < Row->Clues.Num(); ++Index) { if (Row->Clues[Index].Say.IsEmpty()) { Quiet.Add(Index); } }
	Shuffle(Quiet, Rng);
	Clues.Append(Quiet);
	const int32 Wanted = FMath::Min(Clues.Num(), Rng.RandRange(LeastClues, MostClues));

	TArray<FIntPoint> Used = Kept;
	for (const int32 Room : Order)
	{
		if (Out.Scenes.Num() >= Wanted) { break; }
		const FClue& Clue = Row->Clues[Clues[Out.Scenes.Num()]];
		TArray<FIntPoint> Good;
		for (const FIntPoint& C : Layout.Rooms[Room].Cells)
		{
			if (Layout.At(C) != EGloamCell::Room || IsBusy(Layout, C, Used) || TouchesPassage(Layout, C)) { continue; }
			if (C == Layout.Rooms[Room].Centre && GloamLayouts::TakesMiddle(Layout.Rooms[Room].Set)) { continue; }
			FIntPoint Wall;
			if (Clue.Way == EWay::Wall && !WallOf(Layout, C, Wall)) { continue; }
			Good.Add(C);
		}
		if (Good.Num() == 0) { continue; }
		FScene& Scene = Out.Scenes.AddDefaulted_GetRef();
		Scene.Room = Room;
		Scene.Clue = Clues[Out.Scenes.Num() - 1];
		Scene.Cell = Clue.Way != EWay::Wall && Good.Contains(Layout.Rooms[Room].Centre) ? Layout.Rooms[Room].Centre : Good[Rng.RandHelper(Good.Num())];
		FIntPoint Wall(1, 0);
		WallOf(Layout, Scene.Cell, Wall);
		Scene.Props = Arrange(Clue, MiddleOf(Layout, Scene.Cell), FVector(Wall.X, Wall.Y, 0.0), Rng);
		Used.Add(Scene.Cell);
	}

	// The thing to find. Several of them lie in rooms of their own, as far from each other as the dice allow.
	const FFind& Seek = Row->Find;
	if (Seek.Kind == EFind::Marked) { return Out; }
	const int32 Places = Seek.Kind == EFind::Gather || Seek.Kind == EFind::Pair ? Seek.Count : 1;
	const TArray<int32> Steps = GloamLevels::Distances(Layout, Layout.Start);
	struct FSeat { FIntPoint Cell; int32 Room; int32 Far; };
	TArray<FSeat> Seats;
	Shuffle(Order, Rng);
	for (const int32 Room : Order)
	{
		TArray<FIntPoint> Good;
		for (const FIntPoint& C : Layout.Rooms[Room].Cells)
		{
			if (Layout.At(C) == EGloamCell::Room && !IsBusy(Layout, C, Used) && !TouchesPassage(Layout, C) && !(C == Layout.Rooms[Room].Centre && GloamLayouts::TakesMiddle(Layout.Rooms[Room].Set))) { Good.Add(C); }
		}
		if (Good.Num() == 0) { continue; }
		const FIntPoint C = Good[Rng.RandHelper(Good.Num())];
		Seats.Add({ C, Room, Steps[C.Y * Layout.Width + C.X] });
	}
	if (Seats.Num() == 0) { return Out; }
	if (Seek.Kind == EFind::Pair)
	{
		Seats.StableSort([](const FSeat& A, const FSeat& B) { return A.Far < B.Far; });
		Out.Finds.Add(Seats[0].Cell);
		if (Seats.Num() > 1) { Out.Finds.Add(Seats.Last().Cell); }
		return Out;
	}
	// One: somewhere in the further half. Several: each as far as it can be from the others.
	Seats.StableSort([](const FSeat& A, const FSeat& B) { return A.Far > B.Far; });
	Out.Finds.Add(Seats[Rng.RandHelper(FMath::Max(1, Seats.Num() / 2))].Cell);
	while (Out.Finds.Num() < Places)
	{
		int32 Best = INDEX_NONE;
		int32 Most = 0;
		for (int32 Index = 0; Index < Seats.Num(); ++Index)
		{
			int32 Nearest = MAX_int32;
			for (const FIntPoint& C : Out.Finds) { Nearest = FMath::Min(Nearest, Apart(C, Seats[Index].Cell)); }
			if (Nearest > Most) { Most = Nearest; Best = Index; }
		}
		if (Best == INDEX_NONE) { break; }
		Out.Finds.Add(Seats[Best].Cell);
	}
	return Out;
}

#undef LOCTEXT_NAMESPACE
