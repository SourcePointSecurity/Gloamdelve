#include "World/GloamBorders.h"
#include "Foes/GloamRoomPlan.h"
#include "Rules/GloamAtlas.h"

#include "GloamRules.h"
#include "Rules/GloamDice.h"
#include "World/GloamFloorPlan.h"
#include "World/GloamLayout.h"
#include "World/GloamLevels.h"

namespace GloamBordersLocal
{
	using namespace GloamBorders;

	const FIntPoint Sides[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	const float Facing[2] = { 180.f, -90.f };           // of what leans on one of the two tall walls

	int32 Apart(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }
	FGloamBiomeMask Bit(EGloamBiome Biome) { return FGloamBiomeMask::Bit(Biome); }

	template <typename T>
	void Mix(TArray<T>& List, FRandomStream& Rng) { for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Rng.RandRange(0, Index)); } }

	using GloamRoomPlan::IsSupport;
	using GloamRoomPlan::IsHeavy;
	// One comes in couples, the other wants to be left alone: neither fills a place in a pack.
	bool IsOdd(EGloamFoeKind Kind) { return Kind == EGloamFoeKind::WaxDancer || Kind == EGloamFoeKind::Dreamcalf; }

	bool TouchesPassage(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (const FIntPoint& Way : Sides) { if (Layout.At(C + Way) == EGloamCell::Passage) { return true; } }
		return false;
	}

	// Something of the floor stands here, or somebody needs the ground.
	bool IsUsed(const FGloamLayout& Layout, const FIntPoint& C)
	{
		if (C == Layout.Start || C == Layout.Exit || C == Layout.EventCell || C == Layout.ShrineCell || C == Layout.BossCell) { return true; }
		if (Layout.LampCells.Contains(C) || Layout.ChestCells.Contains(C) || Layout.Ways.Kept.Contains(C) || Layout.Ways.Hatches.Contains(C) || Layout.Levels.IsMouth(C, 1)) { return true; }
		for (const FGloamNook& Nook : Layout.Secrets) { if (Nook.Door == C) { return true; } }
		return Layout.Vault.IsValid() && Layout.Vault.Door == C;
	}

	bool IsRound(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (int32 Index = 0; Index < 9; ++Index) { if (Layout.At(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)) != EGloamCell::Room) { return false; } }
		return true;
	}

	void PickRooms(const FGloamLayout& Layout, FRandomStream& Rng, FPlan& Out)
	{
		TArray<int32> Open;
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room) { if (Room != Layout.StartRoom && !Layout.Rooms[Room].bHub) { Open.Add(Room); } }
		const int32 Wanted = FMath::Min(FMath::Max(1, FMath::RoundToInt32(Layout.Rooms.Num() / 3.f)), Open.Num());
		if (Wanted == 0) { return; }
		Out.Pattern = static_cast<EPattern>(Rng.RandHelper(static_cast<int32>(EPattern::Count)));
		TArray<double> Worth;                           // by room, the least first
		Worth.Init(0.0, Layout.Rooms.Num());
		switch (Out.Pattern)
		{
		case EPattern::Pockets:
		{
			// As far from each other as they come.
			TArray<int32> Left = Open;
			const int32 First = Rng.RandHelper(Left.Num());
			Out.Rooms.Add(Left[First]);
			Left.RemoveAt(First);
			while (Out.Rooms.Num() < Wanted)
			{
				int32 Best = 0;
				int32 BestFar = -1;
				for (int32 Index = 0; Index < Left.Num(); ++Index)
				{
					int32 Near = MAX_int32;
					for (const int32 Other : Out.Rooms) { Near = FMath::Min(Near, Apart(Layout.Rooms[Left[Index]].Centre, Layout.Rooms[Other].Centre)); }
					if (Near > BestFar) { BestFar = Near; Best = Index; }
				}
				Out.Rooms.Add(Left[Best]);
				Left.RemoveAt(Best);
			}
			return;
		}
		case EPattern::Front:
		{
			const TArray<int32> Steps = GloamLevels::Distances(Layout, Layout.Start);
			for (const int32 Room : Open)
			{
				const FIntPoint& C = Layout.Rooms[Room].Centre;
				const int32 Far = Steps[C.Y * Layout.Width + C.X];
				Worth[Room] = Far == INDEX_NONE ? 1.0e6 : Far;
			}
			break;
		}
		default:
		{
			const double Angle = Rng.FRandRange(0.f, UE_TWO_PI);
			for (const int32 Room : Open) { Worth[Room] = Layout.Rooms[Room].Centre.X * FMath::Cos(Angle) + Layout.Rooms[Room].Centre.Y * FMath::Sin(Angle); }
			if (Out.Pattern == EPattern::Band)
			{
				const double Middle = Worth[Open[Rng.RandHelper(Open.Num())]];
				for (const int32 Room : Open) { Worth[Room] = FMath::Abs(Worth[Room] - Middle); }
			}
			break;
		}
		}
		Open.Sort([&Worth](int32 A, int32 B) { return Worth[A] != Worth[B] ? Worth[A] < Worth[B] : A < B; });
		Open.SetNum(Wanted);
		Out.Rooms = MoveTemp(Open);
	}

	void PickHazards(const FGloamLayout& Layout, FRandomStream& Rng, FPlan& Out)
	{
		for (const FIntPoint& C : Layout.HazardCells) { if (Out.Home.Contains(C)) { Out.Hazards.Add(C); } }
		if (Out.Hazards.Num() > 0) { return; }
		// None fell into these rooms: one more, by the rules of the others.
		TArray<FIntPoint> Good;
		for (const FIntPoint& C : Out.Home)
		{
			const FIntPoint Off = C - Layout.Start;
			if (!IsRound(Layout, C) || Layout.Levels.IsMouth(C, 2) || Off.X * Off.X + Off.Y * Off.Y < GloamLayouts::HazardSafe * GloamLayouts::HazardSafe) { continue; }
			bool bFree = true;
			for (int32 Index = 0; bFree && Index < 9; ++Index) { bFree = !IsUsed(Layout, C + FIntPoint(Index % 3 - 1, Index / 3 - 1)); }
			for (const FIntPoint& Other : Layout.HazardCells) { bFree &= Apart(Other, C) >= 3; }
			for (const FGloamRoom& Room : Layout.Rooms) { bFree &= C != Room.Centre || !GloamLayouts::TakesMiddle(Room.Set); }
			if (bFree) { Good.Add(C); }
		}
		if (Good.Num() > 0) { Out.Hazards.Add(Good[Rng.RandHelper(Good.Num())]); }
	}

	void PickSeats(const FGloamLayout& Layout, FRandomStream& Rng, FPlan& Out)
	{
		const TArray<FPiece> Kinds = Pieces(Out.Old);
		// Every kind comes up before one comes again. The light is the first in every room.
		TArray<int32> Order;
		for (int32 Index = 1; Index < Kinds.Num(); ++Index) { Order.Add(Index); }
		Mix(Order, Rng);
		int32 Turn = 0;
		for (const int32 Room : Out.Rooms)
		{
			struct FWall { FIntPoint Cell; int32 Side; };
			TArray<FWall> Walls;
			for (const FIntPoint& C : Layout.Rooms[Room].Cells)
			{
				if (Layout.At(C) != EGloamCell::Room || TouchesPassage(Layout, C) || IsUsed(Layout, C)) { continue; }
				bool bNear = false;
				for (const FIntPoint& Hazard : Layout.HazardCells) { bNear |= Apart(Hazard, C) <= 1; }
				for (const FIntPoint& Hazard : Out.Hazards) { bNear |= Apart(Hazard, C) <= 1; }
				const bool bX = Layout.At(C + Sides[0]) == EGloamCell::Void;
				const bool bY = Layout.At(C + Sides[1]) == EGloamCell::Void;
				// A corner may get a slanted wall later.
				if (bNear || bX == bY || (bX && !Layout.IsOpen(C + Sides[2])) || (bY && !Layout.IsOpen(C + Sides[3]))) { continue; }
				Walls.Add({ C, bX ? 0 : 1 });
			}
			Mix(Walls, Rng);
			const int32 Wanted = FMath::Clamp(Layout.Rooms[Room].Cells.Num() / 4, 3, 7);
			for (int32 Index = 0; Index < Walls.Num() && Index < Wanted && Out.Seats.Num() < MostPieces; ++Index)
			{
				const FWall& Wall = Walls[Index];
				FSeat& Seat = Out.Seats.AddDefaulted_GetRef();
				Seat.Cell = Wall.Cell;
				Seat.Piece = Index == 0 ? 0 : Order[Turn++ % Order.Num()];
				const FPiece& Piece = Kinds[Seat.Piece];
				const FVector Way(Sides[Wall.Side].X, Sides[Wall.Side].Y, 0.0);
				const FVector Along(Way.Y, Way.X, 0.0);
				Seat.Off = Way * (GloamConst::CellSize * 0.5 - 12.0 - Piece.Size.X * 0.5) + Along * Rng.FRandRange(-40.f, 40.f);
				Seat.Yaw = Facing[Wall.Side] + (Piece.bTurned ? 90.f : 0.f);
			}
		}
	}
}

// ---------------------------------------------------------------- What a region lends

FLinearColor GloamBorders::LightOf(EGloamBiome Old)
{
	if (const GloamAtlas::FLand* Land = GloamAtlas::Find(Old)) { return Land->Lamp; }
	switch (Old)
	{
	case EGloamBiome::KelpGardens:  return FLinearColor(0.74f, 1.f, 0.80f);
	case EGloamBiome::BoilerDeeps:  return FLinearColor(1.f, 0.54f, 0.27f);
	case EGloamBiome::GlassReef:    return FLinearColor(0.42f, 0.78f, 1.f);
	case EGloamBiome::StarVault:    return FLinearColor(0.84f, 0.92f, 1.f);
	case EGloamBiome::InkArchive:   return FLinearColor(1.f, 0.74f, 0.42f);
	case EGloamBiome::FrostedPumps: return FLinearColor(0.66f, 0.88f, 1.f);
	case EGloamBiome::Town:         return FLinearColor(1.f, 0.72f, 0.36f);
	case EGloamBiome::Maw:          return FLinearColor(1.f, 0.70f, 0.38f);
	case EGloamBiome::Salt:         return FLinearColor(1.f, 0.80f, 0.50f);
	case EGloamBiome::Rootwell:     return FLinearColor(1.f, 0.66f, 0.34f);
	default:                        return FLinearColor(1.f, 0.58f, 0.22f);
	}
}

TArray<GloamBorders::FPiece> GloamBorders::Pieces(EGloamBiome Old)
{
	if (const GloamAtlas::FLand* Land = GloamAtlas::Find(Old))
	{
		TArray<FPiece> Mix = Pieces(Land->Stone);
		const TArray<FPiece> Guest = Pieces(Land->Guest);
		// Match the lamps, tall objects, breakables and clutter of the coast just left.
		for (const int32 Index : { 0, 1, 4, 5 })
		{
			if (Mix.IsValidIndex(Index) && Guest.IsValidIndex(Index)) { Mix[Index] = Guest[Index]; }
		}
		return Mix;
	}
	auto Make = [](const TCHAR* Mesh, const FVector& Own, float Scale, bool bTurned, bool bSolid, EGloamMat Skin, const FLinearColor& Tint)
	{
		FPiece One;
		One.Mesh = Mesh;
		One.Size = (bTurned ? FVector(Own.Y, Own.X, Own.Z) : Own) * Scale;
		One.Scale = Scale;
		One.bTurned = bTurned;
		One.bSolid = bSolid;
		One.Skin = Skin;
		One.Tint = Tint;
		return One;
	};
	// Every set of a region has the same parts in the same sizes.
	struct FNames { const TCHAR* Light; const TCHAR* Tall; const TCHAR* Big; const TCHAR* Low; const TCHAR* Breakable; const TCHAR* Clutter; };
	auto Set = [&Make](const FNames& Names, EGloamMat Main, const FLinearColor& MainTint, EGloamMat Other, const FLinearColor& OtherTint) -> TArray<FPiece>
	{
		return {
			Make(Names.Light, FVector(60.0, 60.0, 220.0), 1.f, false, true, Other, OtherTint),
			Make(Names.Tall, FVector(110.0, 110.0, 280.0), 1.f, false, true, Main, MainTint),
			Make(Names.Big, FVector(260.0, 200.0, 240.0), 0.7f, true, true, Main, MainTint),
			Make(Names.Low, FVector(160.0, 160.0, 70.0), 0.85f, false, true, Main, MainTint),
			Make(Names.Breakable, FVector(80.0, 80.0, 90.0), 1.f, false, true, Other, OtherTint),
			Make(Names.Clutter, FVector(120.0, 120.0, 30.0), 1.2f, false, false, Main, MainTint) };
	};
	const FLinearColor White = FLinearColor::White;
	switch (Old)
	{
	case EGloamBiome::KelpGardens:
		return Set({ TEXT("SM_Kelp_Light"), TEXT("SM_Kelp_Tall"), TEXT("SM_Kelp_Big"), TEXT("SM_Kelp_Low"), TEXT("SM_Kelp_Breakable"), TEXT("SM_Kelp_Clutter") }, EGloamMat::Cloth, FLinearColor(0.16f, 0.44f, 0.27f), EGloamMat::Cloth, FLinearColor(0.38f, 0.62f, 0.32f));
	case EGloamBiome::BoilerDeeps:
		return Set({ TEXT("SM_Boiler_Light"), TEXT("SM_Boiler_Tall"), TEXT("SM_Boiler_Big"), TEXT("SM_Boiler_Low"), TEXT("SM_Boiler_Breakable"), TEXT("SM_Boiler_Clutter") }, EGloamMat::Steel, FLinearColor(0.62f, 0.32f, 0.18f), EGloamMat::Brass, White);
	case EGloamBiome::GlassReef:
		return Set({ TEXT("SM_Reef_Light"), TEXT("SM_Reef_Tall"), TEXT("SM_Reef_Big"), TEXT("SM_Reef_Low"), TEXT("SM_Reef_Breakable"), TEXT("SM_Reef_Clutter") }, EGloamMat::Shell, FLinearColor(0.95f, 0.46f, 0.42f), EGloamMat::Shell, FLinearColor(0.52f, 0.84f, 0.95f));
	case EGloamBiome::StarVault:
		return Set({ TEXT("SM_Star_Light"), TEXT("SM_Star_Tall"), TEXT("SM_Star_Big"), TEXT("SM_Star_Low"), TEXT("SM_Star_Breakable"), TEXT("SM_Star_Clutter") }, EGloamMat::Slate, FLinearColor(0.42f, 0.46f, 0.78f), EGloamMat::Brass, White);
	case EGloamBiome::InkArchive:
		return Set({ TEXT("SM_Ink_Light"), TEXT("SM_Ink_Tall"), TEXT("SM_Ink_Big"), TEXT("SM_Ink_Low"), TEXT("SM_Ink_Breakable"), TEXT("SM_Ink_Clutter") }, EGloamMat::Wood, White, EGloamMat::Linen, FLinearColor(0.96f, 0.86f, 0.66f));
	case EGloamBiome::FrostedPumps:
		return Set({ TEXT("SM_Frost_Light"), TEXT("SM_Frost_Tall"), TEXT("SM_Frost_Big"), TEXT("SM_Frost_Low"), TEXT("SM_Frost_Breakable"), TEXT("SM_Frost_Clutter") }, EGloamMat::Shell, FLinearColor(0.64f, 0.86f, 1.f), EGloamMat::Steel, White);
	case EGloamBiome::Town:
		return Set({ TEXT("SM_Town_Light"), TEXT("SM_Town_Tall"), TEXT("SM_Town_Big"), TEXT("SM_Town_Low"), TEXT("SM_Town_Breakable"), TEXT("SM_Town_Clutter") }, EGloamMat::Shell, FLinearColor(0.86f, 0.84f, 0.92f), EGloamMat::Steel, White);
	case EGloamBiome::Maw:
		return Set({ TEXT("SM_Maw_Light"), TEXT("SM_Maw_Tall"), TEXT("SM_Maw_Big"), TEXT("SM_Maw_Low"), TEXT("SM_Maw_Breakable"), TEXT("SM_Maw_Clutter") }, EGloamMat::Shell, FLinearColor(0.88f, 0.52f, 0.50f), EGloamMat::Shell, FLinearColor(0.92f, 0.88f, 0.76f));
	case EGloamBiome::Salt:
		return Set({ TEXT("SM_Salt_Light"), TEXT("SM_Salt_Tall"), TEXT("SM_Salt_Big"), TEXT("SM_Salt_Low"), TEXT("SM_Salt_Breakable"), TEXT("SM_Salt_Clutter") }, EGloamMat::Shell, FLinearColor(1.f, 0.97f, 0.93f), EGloamMat::Wood, White);
	case EGloamBiome::Rootwell:
		return Set({ TEXT("SM_Root_Light"), TEXT("SM_Root_Tall"), TEXT("SM_Root_Big"), TEXT("SM_Root_Low"), TEXT("SM_Root_Breakable"), TEXT("SM_Root_Clutter") }, EGloamMat::Wood, FLinearColor(0.72f, 0.52f, 0.36f), EGloamMat::Wood, White);
	default:
		return {
			Make(TEXT("SM_LanternStand"), FVector(50.0, 50.0, 220.0), 1.f, false, true, EGloamMat::Brass, White),
			Make(TEXT("SM_Halls_Statue"), FVector(120.0, 120.0, 300.0), 1.f, false, true, EGloamMat::Slate, White),
			Make(TEXT("SM_Halls_Bookcase"), FVector(60.0, 220.0, 260.0), 1.f, false, true, EGloamMat::Wood, White),
			Make(TEXT("SM_Halls_Table"), FVector(200.0, 110.0, 90.0), 1.f, true, true, EGloamMat::Wood, White),
			Make(TEXT("SM_Halls_Urn"), FVector(60.0, 60.0, 90.0), 1.f, false, true, EGloamMat::Brass, White),
			Make(TEXT("SM_Halls_Rubble"), FVector(200.0, 200.0, 60.0), 0.7f, false, false, EGloamMat::Slate, White) };
	}
}

TArray<EGloamFoeKind> GloamBorders::Lent(EGloamBiome Old, EGloamBiome New, int32 Floor, FRandomStream& Rng)
{
	using namespace GloamBordersLocal;
	// First who does not live here at all, then who is at home in both, and last whoever goes everywhere.
	TArray<EGloamFoeKind> Ranks[3];
	if (Old >= EGloamBiome::Count || New >= EGloamBiome::Count) { return {}; }
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
	{
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(Index);
		const FGloamFoeInfo& Row = GloamRules::Foe(Kind);
		if (Row.bBoss || Row.SpawnWeight <= 0.f || Row.MinFloor > Floor || IsOdd(Kind) || (Row.BiomeMask & Bit(Old)) == 0) { continue; }
		Ranks[Row.BiomeMask == FGloamBiomeMask::Full() ? 2 : (Row.BiomeMask & Bit(New)) != 0 ? 1 : 0].Add(Kind);
	}
	TArray<EGloamFoeKind> Out;
	for (TArray<EGloamFoeKind>& Rank : Ranks)
	{
		Mix(Rank, Rng);
		for (const EGloamFoeKind Kind : Rank) { if (Out.Num() < FoeKinds) { Out.Add(Kind); } }
	}
	return Out;
}

// ---------------------------------------------------------------- The plan

GloamBorders::FPlan GloamBorders::PlanFor(const FGloamLayout& Layout, const FGloamFloorInfo& Info)
{
	using namespace GloamBordersLocal;
	FPlan Out;
	if (Info.bBossFloor || Info.IsMooring() || Info.Below.HasOwnPlan() || Info.Below.Border >= EGloamBiome::Count || Info.Below.Border == Info.Biome || Layout.Rooms.Num() < 3) { return Out; }
	Out.Old = Info.Below.Border;
	// Dice of its own for each, so that a change to one does not change the others.
	FRandomStream RoomDice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Border, 100);
	FRandomStream HazardDice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Border, 101);
	FRandomStream SeatDice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Border, 102);
	FRandomStream FoeDice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Border, 103);
	PickRooms(Layout, RoomDice, Out);
	for (const int32 Room : Out.Rooms) { for (const FIntPoint& C : Layout.Rooms[Room].Cells) { if (Layout.At(C) == EGloamCell::Room) { Out.Home.AddUnique(C); } } }
	PickHazards(Layout, HazardDice, Out);
	PickSeats(Layout, SeatDice, Out);
	Out.Foes = Lent(Out.Old, Info.Biome, Info.Floor, FoeDice);
	return Out;
}

void GloamBorders::Apply(FGloamLayout& Layout, const FPlan& Plan)
{
	if (!Plan.IsThere()) { return; }
	Layout.HazardCells.RemoveAll([&Plan](const FIntPoint& C) { return Plan.Hazards.Contains(C); });
	for (const FSeat& Seat : Plan.Seats) { Layout.Ways.Kept.AddUnique(Seat.Cell); }
	// The way round them, which the builder keeps free only for hazards it knows of.
	for (const FIntPoint& C : Plan.Hazards) { for (int32 Index = 0; Index < 9; ++Index) { Layout.Ways.Kept.AddUnique(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)); } }
}

int32 GloamBorders::LendFoes(const FPlan& Plan, const FGloamLayout& Layout, const FGloamFloorInfo& Info, TArray<FGloamFoeSpawn>& Waiting)
{
	using namespace GloamBordersLocal;
	if (!Plan.IsThere() || Plan.Foes.Num() == 0) { return 0; }
	int32 Done = 0;
	for (const int32 Room : Plan.Rooms)
	{
		if (!Layout.Rooms.IsValidIndex(Room)) { continue; }
		FRandomStream Rng = GloamDice::Stream(Info.Seed, GloamDice::EWho::Border, 104, Room);
		TArray<FGloamFoeSpawn*> Here;
		int32 Heavies = 0;
		int32 Supports = 0;
		for (FGloamFoeSpawn& Spawn : Waiting)
		{
			if (!Layout.Rooms[Room].Cells.Contains(Info.WorldToCell(Spawn.Location))) { continue; }
			const FGloamFoeInfo& Row = GloamRules::Foe(Spawn.Kind);
			if (Spawn.Pack > 0 || Spawn.bLeader || Spawn.Traits.Num() > 0 || Row.bBoss || Row.bAnimal || IsOdd(Spawn.Kind))
			{
				Heavies += IsHeavy(Spawn.Kind);
				Supports += IsSupport(Spawn.Kind);
				continue;
			}
			Here.Add(&Spawn);
		}
		// What was one kind stays one kind, so a pack is still a pack.
		TArray<EGloamFoeKind> From;
		TArray<EGloamFoeKind> To;
		for (FGloamFoeSpawn* Spawn : Here)
		{
			int32 Known = From.Find(Spawn->Kind);
			if (Known == INDEX_NONE)
			{
				const float Cost = GloamRules::Foe(Spawn->Kind).PackCost;
				EGloamFoeKind Best = Plan.Foes[0];
				float BestGap = MAX_flt;
				for (const EGloamFoeKind Kind : Plan.Foes)
				{
					// About as strong; a little chance, so that rooms differ.
					const float Gap = FMath::Abs(GloamRules::Foe(Kind).PackCost - Cost) + Rng.FRandRange(0.f, 0.9f) + (To.Contains(Kind) ? 0.7f : 0.f);
					if (Gap < BestGap) { BestGap = Gap; Best = Kind; }
				}
				Known = From.Add(Spawn->Kind);
				To.Add(Best);
			}
			EGloamFoeKind Kind = To[Known];
			if ((IsHeavy(Kind) && Heavies >= 2) || (IsSupport(Kind) && Supports >= 1))
			{
				// Another of the three, or he stays who he is.
				Kind = Spawn->Kind;
				for (const EGloamFoeKind Other : Plan.Foes) { if (!IsHeavy(Other) && !IsSupport(Other)) { Kind = Other; break; } }
			}
			// Dear ones for cheap ones would make the floor harder than its number says.
			if (GloamRules::Foe(Kind).PackCost > GloamRules::Foe(Spawn->Kind).PackCost + 1.f)
			{
				Kind = Spawn->Kind;
				for (const EGloamFoeKind Other : Plan.Foes) { if (!IsSupport(Other) && !IsHeavy(Other) && GloamRules::Foe(Other).PackCost <= GloamRules::Foe(Spawn->Kind).PackCost + 1.f) { Kind = Other; break; } }
			}
			Heavies += IsHeavy(Kind);
			Supports += IsSupport(Kind);
			Done += Kind != Spawn->Kind;
			Spawn->Kind = Kind;
		}
	}
	return Done;
}

FString GloamBorders::Check(const FPlan& Plan, const FGloamLayout& Layout, const FGloamFloorInfo& Info)
{
	using namespace GloamBordersLocal;
	if (!Plan.IsThere()) { return Info.Below.Border < EGloamBiome::Count ? FString(TEXT("a border without rooms")) : FString(); }
	const int32 Wanted = FMath::Max(1, FMath::RoundToInt32(Layout.Rooms.Num() / 3.f));
	if (Plan.Rooms.Num() > Wanted || Plan.Rooms.Contains(Layout.StartRoom)) { return TEXT("the wrong rooms"); }
	const TArray<FPiece> Kinds = Pieces(Plan.Old);
	if (Kinds.Num() != PieceKinds) { return TEXT("not six pieces"); }
	TSet<FIntPoint> Met;
	for (const FSeat& Seat : Plan.Seats)
	{
		if (!Kinds.IsValidIndex(Seat.Piece) || !Plan.Home.Contains(Seat.Cell) || TouchesPassage(Layout, Seat.Cell)) { return TEXT("a piece stands where it cannot"); }
		if (Seat.Cell == Layout.Start || Seat.Cell == Layout.Exit || Layout.ChestCells.Contains(Seat.Cell) || Layout.Levels.IsMouth(Seat.Cell, 1)) { return TEXT("a piece stands in the way"); }
		if (Met.Contains(Seat.Cell)) { return TEXT("two pieces in one place"); }
		Met.Add(Seat.Cell);
		// The middle of its cell stays free, so no floor is ever cut by one.
		const double Gap = FMath::Max(FMath::Abs(Seat.Off.X), FMath::Abs(Seat.Off.Y)) - Kinds[Seat.Piece].Size.X * 0.5;
		if (Kinds[Seat.Piece].bSolid && Gap < 34.0) { return TEXT("a piece stands on the way"); }
	}
	for (const FIntPoint& C : Plan.Hazards)
	{
		if (!Plan.Home.Contains(C) || !IsRound(Layout, C)) { return TEXT("no way round a hazard"); }
		if (Apart(C, Layout.Exit) < 2 || Layout.HazardCells.Contains(C)) { return TEXT("a hazard on the hatch, or one that is there twice"); }
	}
	if (Plan.Foes.Num() != FoeKinds) { return TEXT("not three kinds of foes"); }
	return FString();
}

const TCHAR* GloamBorders::PatternName(EPattern Pattern)
{
	static const TCHAR* Names[] = { TEXT("Front"), TEXT("Side"), TEXT("Band"), TEXT("Pockets") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EPattern::Count), "One name for each");
	return Pattern < EPattern::Count ? Names[static_cast<int32>(Pattern)] : TEXT("?");
}
