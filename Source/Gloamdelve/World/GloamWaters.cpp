#include "World/GloamWaters.h"

#include "Gloamdelve.h"
#include "GloamCreature.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamGameMode.h"
#include "GloamLayout.h"
#include "GloamLevels.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamFloorParts.h"

namespace GloamWatersLocal
{
	enum EState : uint8 { StateOpen = 1, StateNeeded = 2, StateShut = 4, StateBehind = 8 };

	// The floor that is being made or played. One at a time, like the floor itself.
	FGloamLies Plan;
	TArray<FIntPoint> Blocked;                  // cells our own things will stand on
	bool bNextPond = false;                     // the console wants one on the next floor

	constexpr int32 LargePond = 20;             // cells a room must have for a pond
	constexpr double FurthestSwim = 2600.0;     // cm

	bool IsFor(const FGloamLies& Lies, const FGloamLayout& Layout) { return Lies.Width == Layout.Width && Lies.First.Num() == Layout.Cells.Num(); }

	// Info.Below.Water in the state in which the floor is made; the actor keeps it up from there.
	void Note(AGloamGameMode& Mode)
	{
		FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
		const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
		const int32 Count = Layout.Cells.Num();
		TArray<EGloamWater>& Water = Info.Below.Water;
		Water.Init(EGloamWater::Dry, Count);
		bool bAny = false;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FIntPoint Cell(Index % Layout.Width, Index / Layout.Width);
			if (!Layout.IsOpen(Cell)) { continue; }
			if (Plan.Has(Index)) { Water[Index] = GloamWaters::WaterOf(Plan.First[Index]); }
			else if (Layout.Ways.SoakAt(Index) == EGloamSoak::Water || Layout.Notes.Fords.Contains(Cell)) { Water[Index] = EGloamWater::Ankle; }
			bAny |= Water[Index] != EGloamWater::Dry;
		}
		if (!bAny && Plan.IsEmpty()) { Water.Empty(); }
	}
}

const FIntPoint GloamWaters::Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

// ---------------------------------------------------------------- Plain rules

EGloamWater GloamWaters::WaterOf(EGloamLie Lie)
{
	switch (Lie)
	{
	case EGloamLie::Ankle: return EGloamWater::Ankle;
	case EGloamLie::Knee:  return EGloamWater::Knee;
	case EGloamLie::Deep:  return EGloamWater::Deep;
	default:               return EGloamWater::Dry;
	}
}

bool GloamWaters::IsShut(EGloamLie Lie) { return Lie == EGloamLie::Deep || Lie == EGloamLie::Ice || Lie == EGloamLie::Clinker || Lie == EGloamLie::Molten; }
bool GloamWaters::IsWet(EGloamLie Lie) { return GloamBelow::IsWet(WaterOf(Lie)); }

int32 GloamWaters::DepthOf(EGloamLie Lie)
{
	switch (Lie)
	{
	case EGloamLie::Ankle: return 1;
	case EGloamLie::Knee:  return 2;
	case EGloamLie::Deep:
	case EGloamLie::Raft:  return 3;
	default:               return 0;
	}
}

void GloamWaters::PaintShore(int32 Width, int32 Height, const TArray<float>& Shares, int32 Seed, TArray<FColor>& Out)
{
	const int32 Across = Width * ShoreDots;
	Out.SetNumUninitialized(Across * Height * ShoreDots);
	const FVector2D Off((Seed % 997) * 0.31, (Seed % 1009) * 0.47);
	for (int32 Y = 0; Y < Height * ShoreDots; ++Y)
	{
		const float CellY = (Y + 0.5f) / ShoreDots - 0.5f;
		const int32 LowY = FMath::FloorToInt32(CellY);
		for (int32 X = 0; X < Across; ++X)
		{
			const float CellX = (X + 0.5f) / ShoreDots - 0.5f;
			const int32 LowX = FMath::FloorToInt32(CellX);
			float Sum = 0.f;
			float Weight = 0.f;
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				const int32 AtX = LowX + Corner % 2;
				const int32 AtY = LowY + Corner / 2;
				if (AtX < 0 || AtY < 0 || AtX >= Width || AtY >= Height) { continue; }
				const float Share = Shares[AtY * Width + AtX];
				if (Share < 0.f) { continue; }
				const float Near = (Corner % 2 ? CellX - LowX : 1.f - CellX + LowX) * (Corner / 2 ? CellY - LowY : 1.f - CellY + LowY);
				Sum += Share * Near;
				Weight += Near;
			}
			float Wet = Weight > 0.001f ? Sum / Weight : 0.f;
			if (Wet > 0.f && Wet < 1.f) { Wet += FMath::PerlinNoise2D(FVector2D(CellX, CellY) * 1.3 + Off) * 0.5f * Wet * (1.f - Wet); }
			Out[Y * Across + X] = FColor(static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Wet * 255.f), 0, 255)), 255, 128, 128);        // far from walls, no current
		}
	}
}

float GloamWaters::HeightOf(EGloamLie Lie)
{
	switch (Lie)
	{
	case EGloamLie::Ankle: return 5.f;                  // as the builder's own water
	case EGloamLie::Knee:  return 26.f;
	case EGloamLie::Deep:  return 32.f;
	default:               return 0.f;
	}
}

const TCHAR* GloamWaters::NameOf(EGloamLie Lie)
{
	static const TCHAR* Names[] = { TEXT("dry"), TEXT("ankle-deep"), TEXT("knee-deep"), TEXT("too deep"), TEXT("ice"), TEXT("frozen"), TEXT("clinker"), TEXT("crust"), TEXT("molten"), TEXT("fog"), TEXT("raft") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamLie::Count), "one name for each");
	return Lie < EGloamLie::Count ? Names[static_cast<int32>(Lie)] : TEXT("?");
}

bool GloamWaters::Swims(EGloamFoeKind Kind)
{
	switch (Kind)
	{
	case EGloamFoeKind::KelpHound:
	case EGloamFoeKind::LanternCrab:
	case EGloamFoeKind::GutterEel:
	case EGloamFoeKind::DrownedDiver:
	case EGloamFoeKind::MirrorEelet:
	case EGloamFoeKind::ClingLamprey:
	case EGloamFoeKind::PearlDigger:
		return true;
	default:
		return false;
	}
}

bool GloamWaters::Flies(EGloamFoeKind Kind)
{
	return Kind == EGloamFoeKind::CinderMoth || Kind == EGloamFoeKind::StarOwl || Kind == EGloamFoeKind::InkRay || Kind == EGloamFoeKind::BellJelly;
}

bool GloamWaters::TouchesPassage(const FGloamLayout& Layout, const FIntPoint& Cell)
{
	for (const FIntPoint& Way : Ways) { if (Layout.At(Cell + Way) == EGloamCell::Passage) { return true; } }
	return false;
}

bool GloamWaters::NearHazard(const FGloamLayout& Layout, const FIntPoint& Cell)
{
	for (const FIntPoint& One : Layout.HazardCells) { if (FMath::Max(FMath::Abs(One.X - Cell.X), FMath::Abs(One.Y - Cell.Y)) <= 1) { return true; } }
	return false;
}

// ---------------------------------------------------------------- What may be shut

void FGloamLies::Begin(const FGloamLayout& Layout)
{
	*this = FGloamLies();
	Width = Layout.Width;
	const int32 Count = Layout.Cells.Num();
	First.Init(EGloamLie::Dry, Count);
	Other.Init(EGloamLie::Dry, Count);
	Shut.Init(0, Count);
	Behind.Init(0, Count);
	Out.Init(INDEX_NONE, Count);
}

FGloamGround::FGloamGround(const FGloamLayout& InLayout) : Layout(InLayout), Width(InLayout.Width)
{
	using namespace GloamWatersLocal;
	const int32 Count = Layout.Cells.Num();
	State.Init(0, Count);
	Seen.Init(0, Count);
	Queue.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (Layout.IsOpen(FIntPoint(Index % Width, Index / Width))) { State[Index] = StateOpen; ++Wanted; }
	}
	if (Layout.IsOpen(Layout.Start)) { From.Add(At(Layout.Start)); }
	for (const FIntPoint& Root : GloamLevels::Roots(Layout)) { if (Layout.IsOpen(Root)) { From.AddUnique(At(Root)); } }
	bSound = From.Num() > 0 && Walk() == Wanted;

	// Everything somebody has to get to, or that stands there already. What fills its cell keeps the ones around it too: that is the way round it.
	Keep(Layout.Start, 1);
	Keep(Layout.Exit, 1);
	for (const FIntPoint& One : Layout.Ways.Hatches) { Keep(One, 1); }
	for (const FIntPoint& One : Layout.Ways.Kept) { Keep(One, 0); }
	for (const FIntPoint& One : Layout.LampCells) { Keep(One, 1); }
	for (const FIntPoint& One : Layout.ChestCells) { Keep(One, 0); }
	for (const FIntPoint& One : Layout.HazardCells) { Keep(One, 1); }
	for (const FIntPoint& One : Layout.Ways.Valves) { Keep(One, 1); }
	for (const FIntPoint& One : Layout.Notes.Fords) { Keep(One, 0); }
	Keep(Layout.EventCell, 1);
	Keep(Layout.ShrineCell, 1);
	Keep(Layout.BossCell, 1);
	Keep(Layout.GateInside, 0);
	Keep(Layout.GateOutside, 0);
	Keep(Layout.Vault.Door, 1);
	for (const FGloamNook& Nook : Layout.Secrets) { Keep(Nook.Door, 1); }
	for (const FGloamLine5& Line : Layout.Notes.Lines) { Keep(Line.From, 0); Keep(Line.To, 0); }
	for (const FGloamLevelLink& Link : Layout.Levels.Links) { Keep(Link.Top, 2); Keep(Link.Foot, 2); }
	for (int32 Index = 0; Index < Layout.Ways.Soak.Num() && Index < Count; ++Index)
	{
		// Ink, oil and weed have rules of their own.
		const EGloamSoak Soak = Layout.Ways.Soak[Index];
		if (Soak != EGloamSoak::None && Soak != EGloamSoak::Water) { State[Index] |= StateNeeded; }
	}
}

void FGloamGround::Keep(const FIntPoint& Cell, int32 Reach)
{
	if (Cell.X < 0) { return; }
	for (int32 Y = -Reach; Y <= Reach; ++Y)
	{
		for (int32 X = -Reach; X <= Reach; ++X)
		{
			const FIntPoint One = Cell + FIntPoint(X, Y);
			if (Layout.InGrid(One)) { State[At(One)] |= GloamWatersLocal::StateNeeded; }
		}
	}
}

bool FGloamGround::IsNeeded(const FIntPoint& Cell) const { return !Layout.InGrid(Cell) || (State[At(Cell)] & GloamWatersLocal::StateNeeded) != 0; }
bool FGloamGround::IsShut(const FIntPoint& Cell) const { return Layout.InGrid(Cell) && (State[At(Cell)] & GloamWatersLocal::StateShut) != 0; }
bool FGloamGround::IsBehind(const FIntPoint& Cell) const { return Layout.InGrid(Cell) && (State[At(Cell)] & GloamWatersLocal::StateBehind) != 0; }

bool FGloamGround::IsFirm(const FIntPoint& Cell) const
{
	using namespace GloamWatersLocal;
	return Layout.InGrid(Cell) && (State[At(Cell)] & (StateOpen | StateShut | StateBehind)) == StateOpen;
}

int32 FGloamGround::Walk()
{
	using namespace GloamWatersLocal;
	FMemory::Memzero(Seen.GetData(), Seen.Num());
	Queue.Reset();
	const auto Step = [this](int32 Index)
	{
		if (!State.IsValidIndex(Index) || Seen[Index] || (State[Index] & (StateOpen | StateShut)) != StateOpen) { return; }
		Seen[Index] = 1;
		Queue.Add(Index);
	};
	for (const int32 One : From) { Step(One); }
	for (int32 Next = 0; Next < Queue.Num(); ++Next)
	{
		const int32 Here = Queue[Next];
		const int32 X = Here % Width;
		if (X + 1 < Width) { Step(Here + 1); }
		if (X > 0) { Step(Here - 1); }
		Step(Here + Width);
		Step(Here - Width);
	}
	return Queue.Num();
}

bool FGloamGround::Shut(const TArray<FIntPoint>& Cells)
{
	using namespace GloamWatersLocal;
	if (!bSound || Cells.Num() == 0) { return false; }
	int32 Fresh = 0;
	for (const FIntPoint& Cell : Cells) { if (!IsFirm(Cell) || IsNeeded(Cell)) { return false; } }
	for (const FIntPoint& Cell : Cells)
	{
		uint8& One = State[At(Cell)];
		if (!(One & StateShut)) { One |= StateShut; ++Fresh; }
	}
	// What lies behind another shut place is not counted: it is cut off already, and on purpose.
	if (Walk() == Wanted - Fresh) { Wanted -= Fresh; return true; }
	for (const FIntPoint& Cell : Cells) { State[At(Cell)] &= ~StateShut; }
	return false;
}

bool FGloamGround::ShutOff(const TArray<FIntPoint>& Cells, int32 Most, TArray<FIntPoint>& Out)
{
	using namespace GloamWatersLocal;
	Out.Reset();
	if (!bSound || Cells.Num() == 0) { return false; }
	for (const FIntPoint& Cell : Cells) { if (!IsFirm(Cell) || IsNeeded(Cell)) { return false; } }
	int32 Fresh = 0;
	for (const FIntPoint& Cell : Cells)
	{
		uint8& One = State[At(Cell)];
		if (!(One & StateShut)) { One |= StateShut; ++Fresh; }
	}
	const int32 Lost = Wanted - Fresh - Walk();
	bool bGood = Lost > 0 && Lost <= Most;
	for (int32 Index = 0; bGood && Index < State.Num(); ++Index)
	{
		if (Seen[Index] || (State[Index] & (StateOpen | StateShut | StateBehind)) != StateOpen) { continue; }
		bGood = (State[Index] & StateNeeded) == 0;
		Out.Add(FIntPoint(Index % Width, Index / Width));
	}
	// The way back in: from every part that lies behind, over the cells that will open, to ground that is never shut. One such cell for each
	// part stays as it is from now on. Otherwise the next place that is shut may lie right before this one, and it never opens.
	TArray<FIntPoint> Gates;
	TSet<FIntPoint> Met;
	for (int32 Part = 0; bGood && Part < Out.Num(); ++Part)
	{
		if (Met.Contains(Out[Part])) { continue; }
		TArray<FIntPoint> Line = { Out[Part] };
		Met.Add(Out[Part]);
		FIntPoint Gate(-1, -1);
		for (int32 Next = 0; Next < Line.Num(); ++Next)
		{
			for (const FIntPoint& Way : GloamWaters::Ways)
			{
				const FIntPoint There = Line[Next] + Way;
				if (Met.Contains(There)) { continue; }
				if (Cells.Contains(There) || Out.Contains(There)) { Met.Add(There); Line.Add(There); }
				else if (IsFirm(There) && (Gate.X < 0 || (IsNeeded(There) && !IsNeeded(Gate)))) { Gate = There; }
			}
		}
		bGood = Gate.X >= 0;
		Gates.Add(Gate);
	}
	if (!bGood)
	{
		for (const FIntPoint& Cell : Cells) { State[At(Cell)] &= ~StateShut; }
		Out.Reset();
		return false;
	}
	for (const FIntPoint& Cell : Out) { State[At(Cell)] |= StateBehind; }
	for (const FIntPoint& Cell : Gates) { Keep(Cell, 0); }
	Wanted -= Fresh + Out.Num();
	return true;
}

void FGloamGround::Write(FGloamLies& Lies) const
{
	using namespace GloamWatersLocal;
	TArray<int32> Line;
	Line.Reserve(State.Num());
	Lies.Shut.Init(0, State.Num());
	Lies.Behind.Init(0, State.Num());
	Lies.Out.Init(INDEX_NONE, State.Num());
	for (int32 Index = 0; Index < State.Num(); ++Index)
	{
		if (!(State[Index] & StateOpen)) { continue; }
		Lies.Shut[Index] = (State[Index] & StateShut) != 0 ? 1 : 0;
		Lies.Behind[Index] = (State[Index] & StateBehind) != 0 ? 1 : 0;
		if (!(State[Index] & (StateShut | StateBehind))) { Lies.Out[Index] = Index; Line.Add(Index); }
	}
	// From all firm ground at once, so whoever is caught is brought to the edge that is nearest over the way he would swim.
	for (int32 Next = 0; Next < Line.Num(); ++Next)
	{
		const FIntPoint Here(Line[Next] % Width, Line[Next] / Width);
		for (const FIntPoint& Way : GloamWaters::Ways)
		{
			const FIntPoint There = Here + Way;
			if (!Layout.IsOpen(There) || Lies.Out[At(There)] != INDEX_NONE) { continue; }
			Lies.Out[At(There)] = Lies.Out[Line[Next]];
			Line.Add(At(There));
		}
	}
	for (int32 Index = 0; Index < State.Num(); ++Index) { if (Lies.Out[Index] == Index) { Lies.Out[Index] = INDEX_NONE; } }
}

TArray<FIntPoint> GloamWaters::Blob(const FGloamLayout& Layout, const FGloamGround& Ground, FRandomStream& Dice, const FGloamRoom& Room, int32 Size)
{
	const auto IsGood = [&](const FIntPoint& Cell)
	{
		return Layout.At(Cell) == EGloamCell::Room && Ground.IsFirm(Cell) && !Ground.IsNeeded(Cell) && !TouchesPassage(Layout, Cell) && Room.Cells.Contains(Cell);
	};
	TArray<FIntPoint> Out;
	TArray<FIntPoint> Rim;
	for (const FIntPoint& Cell : Room.Cells) { if (IsGood(Cell)) { Rim.Add(Cell); } }
	if (Rim.Num() < 2) { return Out; }
	const FIntPoint First = Rim[Dice.RandHelper(Rim.Num())];
	Rim.Reset();
	Out.Add(First);
	for (int32 Next = 0; Out.Num() < Size;)
	{
		// The rim of what has been added last; each cell of it is as likely as the next.
		for (; Next < Out.Num(); ++Next) { for (const FIntPoint& Way : Ways) { if (IsGood(Out[Next] + Way) && !Out.Contains(Out[Next] + Way)) { Rim.AddUnique(Out[Next] + Way); } } }
		if (Rim.Num() == 0) { break; }
		const int32 Pick = Dice.RandHelper(Rim.Num());
		Out.Add(Rim[Pick]);
		Rim.RemoveAtSwap(Pick);
	}
	if (Out.Num() < 2) { Out.Reset(); }
	return Out;
}

// ---------------------------------------------------------------- Ponds

bool GloamWaters::RunFords(const FGloamLayout& Layout, EGloamBiome Biome, int32 Seed, FGloamLies& Lies)
{
	Lies.Runs.Init(0, Layout.Cells.Num());
	if (Biome == EGloamBiome::BoilerDeeps || Layout.Ways.Currents.Num() > 0) { return false; }       // fire runs there, or the floor has currents of its own
	bool bAny = false;
	for (const FIntPoint& Cell : Layout.Notes.Fords)
	{
		if (!Layout.IsOpen(Cell) || NearHazard(Layout, Cell)) { continue; }
		// Along its bed, and that is where it has closed cells beside the ford.
		const bool bX = Layout.At(Cell + FIntPoint(1, 0)) == EGloamCell::Blocked || Layout.At(Cell - FIntPoint(1, 0)) == EGloamCell::Blocked;
		const bool bY = Layout.At(Cell + FIntPoint(0, 1)) == EGloamCell::Blocked || Layout.At(Cell - FIntPoint(0, 1)) == EGloamCell::Blocked;
		if (bX == bY) { continue; }
		Lies.Runs[Cell.Y * Layout.Width + Cell.X] = static_cast<uint8>((bX ? 1 : 2) + ((Seed & 1) != 0 ? 2 : 0));
		bAny = true;
	}
	return bAny;
}

FGloamLies GloamWaters::Ponds(const FGloamLayout& Layout, EGloamBiome Biome, int32 Floor, int32 Seed, int32 SunkLevel, bool bForced)
{
	using namespace GloamWatersLocal;
	FGloamLies Lies;
	if (Layout.Style == EGloamFloorStyle::Arena || Layout.Style == EGloamFloorStyle::Mooring || Layout.Cells.Num() == 0) { return Lies; }
	Lies.Begin(Layout);
	bool bAny = RunFords(Layout, Biome, Seed, Lies);

	FRandomStream Dice = GloamDice::Stream(Seed, GloamDice::EWho::Pool, 100);
	const bool bWanted = bForced || (Floor >= PondsFrom && Dice.FRand() < PondShare);
	const bool bMay = Biome != EGloamBiome::BoilerDeeps && Biome != EGloamBiome::StarVault && Biome != EGloamBiome::Salt;
	FGloamGround Ground(Layout);
	if (bWanted && bMay && Ground.IsSound())
	{
		TArray<int32> Rooms;
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
		{
			const FGloamRoom& One = Layout.Rooms[Room];
			if (Room == Layout.StartRoom || Room == Layout.ExitRoom || One.bHub || One.Set == EGloamRoomSet::Bridge || One.Cells.Num() < LargePond || Layout.Levels.HasShaftIn(Room)) { continue; }
			if (SunkLevel != INDEX_NONE && Layout.Levels.LevelOf(One.Centre) == SunkLevel) { continue; }
			Rooms.Add(Room);
		}
		for (int32 Index = Rooms.Num() - 1; Index > 0; --Index) { Rooms.Swap(Index, Dice.RandRange(0, Index)); }
		int32 Left = Dice.RandRange(1, 2);
		for (const int32 Room : Rooms)
		{
			if (Left <= 0) { break; }
			const FGloamRoom& One = Layout.Rooms[Room];
			TArray<FIntPoint> Deep;
			for (int32 Try = 0; Try < 4; ++Try)
			{
				Deep = Blob(Layout, Ground, Dice, One, Dice.RandRange(3, FMath::Clamp(One.Cells.Num() / 6, 3, 8)));
				if (Deep.Num() >= 3 && Ground.Shut(Deep)) { break; }
				Deep.Reset();
			}
			if (Deep.Num() == 0) { continue; }
			for (const FIntPoint& Cell : One.Cells)
			{
				if (!Layout.IsOpen(Cell) || Ground.IsShut(Cell) || NearHazard(Layout, Cell) || Ground.IsNeeded(Cell)) { continue; }
				int32 Near = MAX_int32;
				for (const FIntPoint& Wet : Deep) { Near = FMath::Min(Near, FMath::Max(FMath::Abs(Wet.X - Cell.X), FMath::Abs(Wet.Y - Cell.Y))); }
				if (Near > 2) { continue; }
				Lies.First[Cell.Y * Layout.Width + Cell.X] = Near == 1 ? EGloamLie::Knee : EGloamLie::Ankle;
			}
			for (const FIntPoint& Cell : Deep) { Lies.First[Cell.Y * Layout.Width + Cell.X] = EGloamLie::Deep; }
			bAny = true;
			--Left;
		}
		Ground.Write(Lies);
	}
	if (!bAny) { return FGloamLies(); }
	Lies.Other = Lies.First;
	return Lies;
}

TArray<FIntPoint> GloamWaters::Islands(const FGloamLayout& Layout, const FGloamLies& Lies, const TArray<FIntPoint>& Blocked)
{
	TArray<FIntPoint> Out;
	if (!GloamWatersLocal::IsFor(Lies, Layout)) { return Out; }
	// Only what is behind a shut place can be an island: the rest hangs together, FGloamGround has seen to that.
	TArray<bool> Seen;
	Seen.Init(false, Layout.Cells.Num());
	const auto IsLand = [&](const FIntPoint& Cell)
	{
		return Layout.IsOpen(Cell) && Lies.IsBehind(Cell.Y * Layout.Width + Cell.X) && !Lies.IsShut(Cell.Y * Layout.Width + Cell.X) && !Seen[Cell.Y * Layout.Width + Cell.X] && !Blocked.Contains(Cell);
	};
	TArray<FIntPoint> Line;
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
	{
		const FIntPoint Cell(Index % Layout.Width, Index / Layout.Width);
		if (!IsLand(Cell)) { continue; }
		Out.Add(Cell);
		Line.Reset();
		Line.Add(Cell);
		Seen[Index] = true;
		for (int32 Next = 0; Next < Line.Num(); ++Next)
		{
			const FIntPoint Here = Line[Next];
			for (const FIntPoint& Way : Ways)
			{
				if (!IsLand(Here + Way)) { continue; }
				Seen[(Here + Way).Y * Layout.Width + (Here + Way).X] = true;
				Line.Add(Here + Way);
			}
		}
	}
	return Out;
}

FGloamLayout GloamWaters::Firm(const FGloamLayout& Layout, const FGloamLies& Lies)
{
	FGloamLayout Out = Layout;
	if (!GloamWatersLocal::IsFor(Lies, Layout)) { return Out; }
	for (int32 Index = 0; Index < Out.Cells.Num(); ++Index) { if (Lies.IsShut(Index) || Lies.IsBehind(Index)) { Out.Cells[Index] = EGloamCell::Blocked; } }
	const auto IsGone = [&](const FIntPoint& Cell) { return Lies.IsShut(Cell.Y * Layout.Width + Cell.X) || Lies.IsBehind(Cell.Y * Layout.Width + Cell.X); };
	for (FGloamRoom& Room : Out.Rooms) { Room.Cells.RemoveAll(IsGone); }        // a room behind a shut way is too small for anything
	Out.Ways.Kept.RemoveAll([&Out](const FIntPoint& Cell) { return !Out.IsOpen(Cell); });
	return Out;
}

FGloamLayout GloamWaters::Firm(const FGloamLayout& Layout) { return Firm(Layout, GloamWatersLocal::Plan); }

const FGloamLies& GloamWaters::Now() { return GloamWatersLocal::Plan; }
bool GloamWaters::IsOurs(int32 Index) { return GloamWatersLocal::Plan.Has(Index); }

void GloamWaters::Take(AGloamGameMode& Mode, FGloamLies&& Lies, const TArray<FIntPoint>& InBlocked)
{
	using namespace GloamWatersLocal;
	FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
	Plan = MoveTemp(Lies);
	Blocked = InBlocked;
	if (Plan.IsEmpty()) { Note(Mode); return; }
	// No furniture, no middle of a room, no door and no lock where a way comes and goes.
	for (int32 Index = 0; Index < Plan.Shut.Num(); ++Index)
	{
		if (!Plan.IsShut(Index)) { continue; }
		Layout.Ways.Kept.AddUnique(FIntPoint(Index % Layout.Width, Index / Layout.Width));
	}
	for (const FIntPoint& Cell : Blocked) { Layout.Ways.Kept.AddUnique(Cell); }
	// The water of the region's state gives way to ours, or two sheets would lie in one place and the old one would never run off.
	for (int32 Index = 0; Index < Layout.Ways.Soak.Num(); ++Index) { if (Plan.Has(Index) && Layout.Ways.Soak[Index] == EGloamSoak::Water) { Layout.Ways.Soak[Index] = EGloamSoak::None; } }
	Layout.Ways.Spread.RemoveAll([&Layout](const FIntPoint& Cell) { return Layout.InGrid(Cell) && Plan.Has(Cell.Y * Layout.Width + Cell.X); });
	Note(Mode);                                             // whoever looks for a place to fish asks right after this
}

// ---------------------------------------------------------------- Asked while it is played

float GloamWaters::Pace(const AGloamCreature& Who)
{
	if (GloamWatersLocal::Plan.IsEmpty()) { return 1.f; }
	const AGloamWaters* Water = AGloamWaters::Find(&Who);
	if (!Water) { return 1.f; }
	const EGloamWater Depth = WaterOf(Water->LieAt(Who.GetActorLocation()));
	if (Depth == EGloamWater::Dry || Depth == EGloamWater::Ankle) { return 1.f; }
	if (Water->IsCaught(Who)) { return GloamBelow::SwimPace; }
	if (const AGloamFoe* Foe = ::Cast<AGloamFoe>(&Who); Foe && (Foe->IsBoss() || Foe->IsBuried() || Swims(Foe->GetKind()) || Flies(Foe->GetKind()))) { return 1.f; }
	// While it still rises it is no more than knee-deep: there is time to get out.
	return GloamBelow::Pace(EGloamWater::Knee, Who.GetSimpleCollisionRadius() > GloamLevels::LargeRadius);
}

float GloamWaters::WarnShare(const AGloamFoe& Foe)
{
	if (GloamWatersLocal::Plan.IsEmpty()) { return 1.f; }
	const AGloamWaters* Water = AGloamWaters::Find(&Foe);
	const AGloamWizard* Hero = Water ? AGloamWizard::Find(&Foe) : nullptr;
	if (!Hero) { return 1.f; }
	FVector Way;
	return GloamConditions::WarnShare(Pace(*Hero), Water->PullAt(Hero->GetActorLocation(), Way) ? GloamBelow::Current : 0.f);
}

bool GloamWaters::IsHelpless(const AGloamFoe& Foe)
{
	if (GloamWatersLocal::Plan.IsEmpty()) { return false; }
	const AGloamWaters* Water = AGloamWaters::Find(&Foe);
	return Water && Water->IsCaught(Foe);
}

bool GloamWaters::SwimsTo(const AGloamFoe& Foe, const FVector& To)
{
	const EGloamFoeKind Kind = Foe.GetKind();
	const bool bFlies = Flies(Kind);
	if (GloamWatersLocal::Plan.IsEmpty() || (!bFlies && !Swims(Kind)) || Foe.IsBuried()) { return false; }
	const AGloamWaters* Water = AGloamWaters::Find(&Foe);
	const AGloamGameMode* Mode = AGloamGameMode::Get(&Foe);
	if (!Water || !Mode) { return false; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector Here = Foe.GetActorLocation();
	const double Far = FVector::Dist2D(Here, To);
	if (Far > GloamWatersLocal::FurthestSwim) { return false; }
	const FVector Aside = FVector::CrossProduct((To - Here).GetSafeNormal2D(), FVector::UpVector) * Foe.GetSimpleCollisionRadius();
	const int32 Steps = FMath::Max(1, FMath::CeilToInt32(Far / 70.0));
	bool bDeep = false;
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		const FVector Middle = FMath::Lerp(Here, To, static_cast<double>(Step) / Steps);
		for (const double Side : { 0.0, -1.0, 1.0 })
		{
			const FIntPoint Cell = Info.WorldToCell(Middle + Aside * Side);
			if (!Info.IsOpen(Cell)) { return false; }
			const int32 Index = Info.ToIndex(Cell);
			if (!Water->IsClosed(Index)) { continue; }
			const EGloamLie Lie = Water->LieOf(Index);
			if (Lie != EGloamLie::Deep && !(bFlies && Lie == EGloamLie::Molten)) { return false; }
			bDeep = true;
		}
	}
	return bDeep;
}

bool GloamWaters::IsWetAt(const UObject* WorldContext, const FVector& At)
{
	if (GloamWatersLocal::Plan.IsEmpty()) { return false; }
	const AGloamWaters* Water = AGloamWaters::Find(WorldContext);
	return Water && IsWet(Water->LieAt(At));
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamWatersLocal
{
	struct FPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartWaters"; }
		virtual int32 Order() const override { return 20; }

		virtual void Shape(AGloamGameMode& Mode) override
		{
			Leave(Mode);
			const FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
			if (Info.bBossFloor || Info.IsMooring() || Info.Below.HasOwnPlan() || Info.Width != Layout.Width) { return; }
			// A floor that was left before there were ponds comes back as it was. With a machine this part has nothing to say, see its own Shape.
			const bool bAgain = FGloamExtrasHand::IsReopening(Mode);
			const bool bMay = Info.Below.Machine == EGloamMachineKind::None && (!bAgain || FGloamExtrasHand::KeptInt(Mode, Id(), "Made") != 0);
			bWasForced = bAgain ? FGloamExtrasHand::KeptInt(Mode, Id(), "Asked") != 0 : bNextPond;
			if (!bAgain) { bNextPond = false; }
			bMade = bMay;
			if (bMay) { GloamWaters::Take(Mode, GloamWaters::Ponds(Layout, Info.Biome, Info.Floor, Info.Seed, Info.Below.SunkLevel, bWasForced), TArray<FIntPoint>()); }
			else { Note(Mode); }
		}

		// After all parts have shaped the floor: what the machine wants is in the plan by now.
		virtual void Keep(AGloamGameMode& Mode) override
		{
			if (Plan.IsEmpty()) { return; }
			const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
			FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(Mode);
			TArray<FIntPoint> Roots = GloamLevels::Roots(Layout);
			Roots.Append(GloamWaters::Islands(Layout, Plan, Blocked));
			TArray<FIntPoint> Hold = Blocked;
			for (int32 Index = 0; Index < Plan.Shut.Num(); ++Index) { if (Plan.IsShut(Index)) { Hold.Add(FIntPoint(Index % Layout.Width, Index / Layout.Width)); } }
			// While furniture goes in, everything counts as shut that ever will be: so nothing can close the way that is left then.
			for (const FIntPoint& Cell : Hold) { Flow.BlockCell(Cell); }
			Flow.SetRoots(Roots);
			FGloamExtrasHand::TakeCells(Mode, Hold);
			FGloamExtrasHand::TakeCells(Mode, Roots);
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			// The rooms the builder has laid under water by itself: pools, wet ground, the leaks of a flooded floor.
			for (int32 Index = 0; Index < Info.Cells.Num(); ++Index)
			{
				const FIntPoint Cell = FIntPoint(Index % Info.Width, Index / Info.Width);
				if (Plan.Has(Index) || !Info.IsOpen(Cell) || Mode.SurfaceAt(Info.CellToWorld(Cell)) != EGloamSurface::Water) { continue; }
				if (Info.Below.Water.Num() != Info.Cells.Num()) { Info.Below.Water.Init(EGloamWater::Dry, Info.Cells.Num()); }
				if (Info.Below.Water[Index] == EGloamWater::Dry) { Info.Below.Water[Index] = EGloamWater::Ankle; }
			}
			if (Plan.IsEmpty()) { return; }
			// Ways that were only held while the furniture went in are ways again; Ready shuts what is shut now.
			FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(Mode);
			for (int32 Index = 0; Index < Plan.Shut.Num(); ++Index) { if (Plan.IsShut(Index)) { Flow.FreeCell(FIntPoint(Index % Info.Width, Index / Info.Width)); } }
			for (const FIntPoint& Cell : Blocked) { Flow.FreeCell(Cell); }
			AGloamWaters::Arrive(Mode);
		}

		virtual void Ready(AGloamGameMode& Mode) override { if (AGloamWaters* Water = Plan.IsEmpty() ? nullptr : AGloamWaters::Find(&Mode)) { Water->Settle(); } }

		virtual void Leave(AGloamGameMode& Mode) override
		{
			Plan = FGloamLies();
			Blocked.Reset();
			bWasForced = false;
			bMade = false;
		}

		// Only whether this part had a say when the floor was made, and whether the console had asked for a pond. A machine that found no
		// room is gone from the facts by now, so the facts alone would let ponds appear that were not there.
		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
		{
			Out.Row();
			Out.Flag("Made", bMade);
			Out.Flag("Asked", bWasForced);
		}

		bool bMade = false;
		bool bWasForced = false;                            // by the console: a pond although the dice said none
	};
	static FPart Part;
}

void GloamWaters::AskForPond() { GloamWatersLocal::bNextPond = true; }
