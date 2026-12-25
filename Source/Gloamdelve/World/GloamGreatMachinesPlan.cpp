// What a great machine changes on a floor: pure, see GloamGreatMachines.h.
#include "World/GloamGreatMachines.h"

#include "GloamLayout.h"
#include "GloamLevels.h"
#include "GloamRecipes.h"
#include "GloamWings.h"
#include "Rules/GloamDice.h"

namespace GloamMachinePlanLocal
{
	struct FPair { EGloamLie Before; EGloamLie After; };

	// How this machine opens a way, and how it takes one.
	FPair Opens(EGloamMachineKind Kind, bool bHot)
	{
		if (Kind == EGloamMachineKind::Sluice) { return { EGloamLie::Deep, EGloamLie::Ankle }; }
		if (Kind == EGloamMachineKind::Fan) { return { EGloamLie::Deep, EGloamLie::Raft }; }
		return bHot ? FPair{ EGloamLie::Clinker, EGloamLie::Dry } : FPair{ EGloamLie::Ice, EGloamLie::Ankle };
	}

	FPair Shuts(EGloamMachineKind Kind, bool bHot)
	{
		if (Kind == EGloamMachineKind::Sluice) { return { EGloamLie::Ankle, EGloamLie::Deep }; }
		if (Kind == EGloamMachineKind::Fan) { return { EGloamLie::Raft, EGloamLie::Deep }; }
		return bHot ? FPair{ EGloamLie::Crust, EGloamLie::Molten } : FPair{ EGloamLie::Frozen, EGloamLie::Deep };
	}

	int32 Gap(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }
	int32 Near(const TArray<FIntPoint>& Cells, const FIntPoint& Cell)
	{
		int32 Best = MAX_int32;
		for (const FIntPoint& One : Cells) { Best = FMath::Min(Best, Gap(One, Cell)); }
		return Best;
	}

	void Shuffle(TArray<int32>& List, FRandomStream& Dice) { for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Dice.RandRange(0, Index)); } }

	// Builds one plan. Everything it needs in one place, so that the steps below stay short.
	struct FMaker
	{
		const FGloamLayout& Layout;
		FGloamGreatMachinePlan& Out;
		FGloamGround Ground;
		FRandomStream Dice;
		int32 ShutLeft = GloamGreatMachines::MostShut;

		FMaker(const FGloamLayout& InLayout, FGloamGreatMachinePlan& InOut, int32 Seed)
			: Layout(InLayout), Out(InOut), Ground(InLayout), Dice(GloamDice::Stream(Seed, GloamDice::EWho::Machine, 100)) {}

		int32 At(const FIntPoint& Cell) const { return Cell.Y * Layout.Width + Cell.X; }

		void Lay(const TArray<FIntPoint>& Cells, bool bAfter)
		{
			const FPair Pair = bAfter ? Shuts(Out.Kind, Out.bHot) : Opens(Out.Kind, Out.bHot);
			for (const FIntPoint& Cell : Cells) { Out.Lies.First[At(Cell)] = Pair.Before; Out.Lies.Other[At(Cell)] = Pair.After; }
			ShutLeft -= Cells.Num();
		}

		// Shallow things only, and never over what lies there already.
		void Soft(const FIntPoint& Cell, EGloamLie Before, EGloamLie After)
		{
			if (!Layout.IsOpen(Cell) || Out.Lies.Has(At(Cell)) || GloamMachinePlanLocal::Gap(Cell, Out.Cell) <= 2 || GloamWaters::NearHazard(Layout, Cell)) { return; }
			const EGloamSoak Soak = Layout.Ways.SoakAt(At(Cell));
			if ((Soak != EGloamSoak::None && Soak != EGloamSoak::Water) || Layout.Notes.Fords.Contains(Cell) || Layout.HazardCells.Contains(Cell)) { return; }
			const auto Thin = [&](EGloamLie Lie) { return Lie == EGloamLie::Knee && Ground.IsNeeded(Cell) ? EGloamLie::Ankle : Lie; };
			Out.Lies.First[At(Cell)] = Thin(Before);
			Out.Lies.Other[At(Cell)] = Thin(After);
		}

		bool Hide(const TArray<FIntPoint>& Mouth, int32 Most, bool bAfter, const FIntPoint& Want)
		{
			TArray<FIntPoint> Behind;
			if (Mouth.Num() == 0 || Mouth.Num() > ShutLeft || !Ground.ShutOff(Mouth, Most, Behind)) { return false; }
			Lay(Mouth, bAfter);
			FGloamMachineGroup& Group = Out.Groups.AddDefaulted_GetRef();
			Group.bAfter = bAfter;
			for (const FIntPoint& Cell : Mouth) { Group.Mouth.Add(At(Cell)); }
			for (const FIntPoint& Cell : Behind) { Group.Behind.Add(At(Cell)); }
			(bAfter ? Out.Small : Out.Chest) = Behind.Contains(Want) ? Want : Behind[0];
			return true;
		}

		// A whole room: all its doorways at once.
		bool HideRoom(int32 Room, const TArray<FGloamDoorway>& Doors, bool bAfter)
		{
			TArray<FIntPoint> Mouth;
			for (const FGloamDoorway& Door : Doors) { if (Door.Room == Room) { for (const FIntPoint& Cell : Door.Outside) { Mouth.AddUnique(Cell); } } }
			return Mouth.Num() <= 8 && Hide(Mouth, Layout.Rooms[Room].Cells.Num() + 6, bAfter, Layout.Rooms[Room].Centre);
		}

		// One cell at a wall, best in a corner, with everything around it shut.
		bool HidePocket(int32 Room, bool bAfter)
		{
			const FGloamRoom& One = Layout.Rooms[Room];
			TArray<TPair<int32, int32>> Best;                    // worth, cell of the room
			for (int32 Index = 0; Index < One.Cells.Num(); ++Index)
			{
				if (!Ground.IsFirm(One.Cells[Index]) || Ground.IsNeeded(One.Cells[Index]) || GloamWaters::TouchesPassage(Layout, One.Cells[Index])) { continue; }
				int32 Walls = 0;
				for (const FIntPoint& Way : GloamWaters::Ways) { Walls += Layout.IsOpen(One.Cells[Index] + Way) ? 0 : 1; }
				if (Walls > 0) { Best.Add({ Walls * 100 + Dice.RandHelper(100), Index }); }
			}
			Best.Sort([](const TPair<int32, int32>& A, const TPair<int32, int32>& B) { return A.Key != B.Key ? A.Key > B.Key : A.Value < B.Value; });
			for (int32 Try = 0; Try < Best.Num() && Try < 8; ++Try)
			{
				const FIntPoint Cell = One.Cells[Best[Try].Value];
				TArray<FIntPoint> Mouth;
				for (int32 Y = -1; Y <= 1; ++Y) { for (int32 X = -1; X <= 1; ++X) { if ((X != 0 || Y != 0) && Layout.IsOpen(Cell + FIntPoint(X, Y))) { Mouth.Add(Cell + FIntPoint(X, Y)); } } }
				if (Hide(Mouth, 1, bAfter, Cell)) { return true; }
			}
			return false;
		}
	};
}

FName GloamGreatMachines::PieceOf(EGloamMachineKind Kind)
{
	switch (Kind)
	{
	case EGloamMachineKind::Sluice:  return TEXT("SluiceGate");
	case EGloamMachineKind::Furnace: return TEXT("Furnace");
	case EGloamMachineKind::Fan:     return TEXT("GreatFan");
	default:                         return NAME_None;
	}
}

bool GloamGreatMachines::IsHot(EGloamBiome Biome) { return Biome == EGloamBiome::BoilerDeeps || Biome == EGloamBiome::Town || Biome == EGloamBiome::Maw || Biome == EGloamBiome::Salt; }
float GloamGreatMachines::SpeedFor(float Furthest) { return FMath::Max(WaveSpeed, Furthest / WaveMost); }

FGloamGreatMachinePlan GloamGreatMachines::Plan(const FGloamLayout& Layout, EGloamMachineKind Kind, EGloamBiome Biome, int32 Seed, int32 SunkLevel)
{
	using namespace GloamMachinePlanLocal;
	FGloamGreatMachinePlan Out;
	if (Kind == EGloamMachineKind::None || Kind >= EGloamMachineKind::Count || Layout.Style == EGloamFloorStyle::Arena || Layout.Style == EGloamFloorStyle::Mooring) { return Out; }
	FMaker Maker(Layout, Out, Seed);
	if (!Maker.Ground.IsSound()) { return Out; }
	FRandomStream& Dice = Maker.Dice;

	// ---- Where it stands.
	TArray<int32> Rooms;
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		const FGloamRoom& One = Layout.Rooms[Room];
		if (Room == Layout.StartRoom || One.Set == EGloamRoomSet::Bridge || Layout.Levels.HasShaftIn(Room) || One.Cells.Num() < 6) { continue; }
		if (SunkLevel != INDEX_NONE && Layout.Levels.LevelOf(One.Centre) == SunkLevel) { continue; }
		Rooms.Add(Room);
	}
	Shuffle(Rooms, Dice);
	GloamRecipes::FWish All;
	All.bMachines = true;
	const FGloamRecipeRow* Row = GloamRecipes::Find(EGloamRoomPart::Middle, PieceOf(Kind));
	for (const int32 Room : Rooms) { if (Row && Out.Room == INDEX_NONE && GloamRecipes::MayHold(Layout, Room, *Row, Biome, All)) { Out.Room = Room; Out.bPiece = true; } }
	for (const int32 Room : Rooms)
	{
		if (Out.Room != INDEX_NONE) { break; }
		const FIntPoint Middle = Layout.Rooms[Room].Centre;
		bool bFree = !Layout.Rooms[Room].bHub && Room != Layout.ExitRoom && Middle != Layout.EventCell && Middle != Layout.ShrineCell && !Layout.LampCells.Contains(Middle);
		for (int32 Y = -1; bFree && Y <= 1; ++Y) { for (int32 X = -1; X <= 1; ++X) { bFree &= Layout.IsOpen(Middle + FIntPoint(X, Y)) && !Layout.ChestCells.Contains(Middle + FIntPoint(X, Y)); } }
		if (bFree) { Out.Room = Room; }
	}
	if (Out.Room == INDEX_NONE) { return Out; }
	Out.Cell = Layout.Rooms[Out.Room].Centre;
	Out.Kind = Kind;
	Out.bHot = Kind == EGloamMachineKind::Furnace && IsHot(Biome);
	Out.Lies.Begin(Layout);
	GloamWaters::RunFords(Layout, Biome, Seed, Out.Lies);
	Maker.Ground.Keep(Out.Cell, 2);
	const TArray<int32> Steps = GloamLevels::Distances(Layout, Out.Cell);

	// ---- Which rooms change. Water: one corner of the floor falls dry and the other fills. Else anywhere.
	Rooms.Remove(Out.Room);
	const int32 Least = FMath::CeilToInt32(Layout.Rooms.Num() * LeastShare);
	const int32 Most = FMath::Max(1, FMath::FloorToInt32(Layout.Rooms.Num() * MostShare));
	const int32 Count = FMath::Min(Dice.RandRange(FMath::Min(Least, Most), Most), Rooms.Num());
	TArray<bool> High;                                          // under water before, dry after
	if (Kind == EGloamMachineKind::Sluice && Rooms.Num() > 1)
	{
		const auto Away = [&Layout](int32 A, int32 B) { const FIntPoint Between = Layout.Rooms[A].Centre - Layout.Rooms[B].Centre; return Between.X * Between.X + Between.Y * Between.Y; };
		const int32 First = Rooms[0];
		int32 Last = Rooms[1];
		for (const int32 Room : Rooms) { if (Away(First, Room) > Away(First, Last)) { Last = Room; } }
		const int32 Bases[2] = { First, Last };
		TArray<int32> Left = Rooms;
		while (Out.Changed.Num() < Count)
		{
			const int32 Side = Out.Changed.Num() % 2;
			int32 Pick = 0;
			for (int32 Index = 1; Index < Left.Num(); ++Index) { if (Away(Bases[Side], Left[Index]) < Away(Bases[Side], Left[Pick])) { Pick = Index; } }
			Out.Changed.Add(Left[Pick]);
			High.Add(Side == 0);
			Left.RemoveAt(Pick);
		}
	}
	else
	{
		for (int32 Index = 0; Index < Count; ++Index) { Out.Changed.Add(Rooms[Index]); High.Add(Index % 2 == 0); }
	}

	// ---- The dead ends. The good chest first: a whole room if one can be had, else a corner, first where something changes anyway.
	const TArray<FGloamDoorway> Doors = GloamWings::Doorways(Layout);
	TArray<int32> Wanted;
	for (int32 Index = 0; Index < Out.Changed.Num(); ++Index) { if (High[Index]) { Wanted.Add(Out.Changed[Index]); } }
	for (const int32 Room : Out.Changed) { Wanted.AddUnique(Room); }
	const int32 Mine = Wanted.Num();
	for (const int32 Room : Rooms) { Wanted.AddUnique(Room); }
	const bool bRoomFirst = Dice.FRand() < 0.65f;
	for (int32 Turn = 0; Turn < 4 && Out.Chest.X < 0; ++Turn)
	{
		const bool bRoom = (Turn % 2 == 0) == bRoomFirst;
		for (int32 Index = Turn < 2 ? 0 : Mine; Index < (Turn < 2 ? Mine : Wanted.Num()) && Out.Chest.X < 0; ++Index)
		{
			if (bRoom) { Maker.HideRoom(Wanted[Index], Doors, false); }
			else { Maker.HidePocket(Wanted[Index], false); }
		}
	}
	if (Dice.FRand() < 0.5f)
	{
		for (int32 Index = 0; Index < Out.Changed.Num() && Out.Small.X < 0; ++Index) { if (!High[Index]) { Maker.HidePocket(Out.Changed[Index], true); } }
	}

	// ---- Passages that come and go. Only where there is another way round.
	TArray<int32> Halls;
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index) { if (Layout.Cells[Index] == EGloamCell::Passage && Steps.IsValidIndex(Index) && Steps[Index] != INDEX_NONE) { Halls.Add(Index); } }
	int32 PatchLeft = 3;
	for (int32 Try = 0; Try < 24 && PatchLeft > 0 && Halls.Num() > 0; ++Try)
	{
		const int32 Pick = Halls[Dice.RandHelper(Halls.Num())];
		const FIntPoint Middle(Pick % Layout.Width, Pick / Layout.Width);
		if (SunkLevel != INDEX_NONE && Layout.Levels.LevelOf(Middle) == SunkLevel) { continue; }
		TArray<FIntPoint> Patch;
		for (int32 Y = -1; Y <= 1; ++Y) { for (int32 X = -1; X <= 1; ++X) { if (Layout.At(Middle + FIntPoint(X, Y)) == EGloamCell::Passage) { Patch.Add(Middle + FIntPoint(X, Y)); } } }
		if (Patch.Num() > Maker.ShutLeft - 12 || !Maker.Ground.Shut(Patch)) { continue; }
		const bool bAfter = PatchLeft % 2 == 0;
		Maker.Lay(Patch, bAfter);
		--PatchLeft;
		if (Kind != EGloamMachineKind::Sluice) { continue; }
		// The water runs along the passage while it moves, away from the machine.
		const FIntPoint Off = Middle - Out.Cell;
		const uint8 Way = static_cast<uint8>(FMath::Abs(Off.X) >= FMath::Abs(Off.Y) ? (Off.X >= 0 ? 1 : 3) : (Off.Y >= 0 ? 2 : 4));
		for (int32 Y = -4; Y <= 4; ++Y)
		{
			for (int32 X = -4; X <= 4; ++X)
			{
				const FIntPoint Cell = Middle + FIntPoint(X, Y);
				if (Layout.At(Cell) != EGloamCell::Passage || !Maker.Ground.IsFirm(Cell)) { continue; }
				const EGloamLie Wet = Near(Patch, Cell) <= 1 ? EGloamLie::Knee : EGloamLie::Ankle;
				Maker.Soft(Cell, bAfter ? EGloamLie::Dry : Wet, bAfter ? Wet : EGloamLie::Dry);
				if (Out.Lies.Has(Maker.At(Cell))) { Out.Lies.Runs[Maker.At(Cell)] = Way; }
			}
		}
	}

	// ---- The rooms themselves.
	for (int32 Index = 0; Index < Out.Changed.Num(); ++Index)
	{
		const FGloamRoom& One = Layout.Rooms[Out.Changed[Index]];
		TArray<FIntPoint> Deep;
		for (int32 Turn = 0; Turn < (Kind == EGloamMachineKind::Sluice ? 1 : 2); ++Turn)
		{
			for (int32 Try = 0; Try < 4; ++Try)
			{
				const TArray<FIntPoint> Some = GloamWaters::Blob(Layout, Maker.Ground, Dice, One, Dice.RandRange(2, FMath::Clamp(One.Cells.Num() / 8, 2, 5)));
				if (Some.Num() == 0 || Some.Num() > Maker.ShutLeft || !Maker.Ground.Shut(Some)) { continue; }
				Maker.Lay(Some, Kind == EGloamMachineKind::Sluice ? !High[Index] : Turn == 0);
				Deep.Append(Some);
				break;
			}
		}
		for (const FIntPoint& Cell : One.Cells)
		{
			if (Out.Lies.Has(Maker.At(Cell)) || Maker.Ground.IsShut(Cell)) { continue; }
			const int32 Gone = Near(Deep, Cell);
			if (Kind == EGloamMachineKind::Sluice)
			{
				const EGloamLie Wet = Gone <= 1 ? EGloamLie::Knee : EGloamLie::Ankle;
				Maker.Soft(Cell, High[Index] ? Wet : EGloamLie::Dry, High[Index] ? EGloamLie::Dry : Wet);
			}
			else if (Kind == EGloamMachineKind::Furnace && !Out.bHot && Gone <= 2) { Maker.Soft(Cell, Gone <= 1 ? EGloamLie::Frozen : EGloamLie::Dry, EGloamLie::Ankle); }
			else if (Kind == EGloamMachineKind::Furnace && Out.bHot && Gone <= 1) { Maker.Soft(Cell, EGloamLie::Ankle, EGloamLie::Dry); }
			else if (Kind == EGloamMachineKind::Fan && Gone <= 1) { Maker.Soft(Cell, EGloamLie::Ankle, EGloamLie::Ankle); }
		}
	}

	// ---- Fog that lies still. One can cross it, but there is always a way round.
	if (Kind == EGloamMachineKind::Fan)
	{
		FGloamGround Around = Maker.Ground;
		for (const int32 Room : Out.Changed)
		{
			const TArray<FIntPoint> Cloud = GloamWaters::Blob(Layout, Around, Dice, Layout.Rooms[Room], Dice.RandRange(4, 9));
			TArray<FIntPoint> Bare;
			for (const FIntPoint& Cell : Cloud) { if (!Out.Lies.Has(Maker.At(Cell))) { Bare.Add(Cell); } }
			if (Bare.Num() == 0 || !Around.Shut(Bare)) { continue; }
			for (const FIntPoint& Cell : Bare) { Maker.Soft(Cell, EGloamLie::Fog, EGloamLie::Dry); }
		}
	}

	Maker.Ground.Write(Out.Lies);
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index) { if (Out.Lies.First[Index] != Out.Lies.Other[Index]) { Out.Order.Add(Index); } }
	const auto FarOf = [&Steps](int32 Index) { return Steps.IsValidIndex(Index) && Steps[Index] != INDEX_NONE ? Steps[Index] : 0; };
	Out.Order.Sort([&FarOf](int32 A, int32 B) { return FarOf(A) != FarOf(B) ? FarOf(A) < FarOf(B) : A < B; });
	for (const int32 Index : Out.Order) { Out.Far.Add(FarOf(Index) * static_cast<float>(GloamConst::CellSize)); }
	return Out;
}
