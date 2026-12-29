#include "GloamSetPieces.h"
#include "GloamArenas.h"
#include "GloamLevelLinks.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBookWatch.h"
#include "GloamCreature.h"
#include "GloamDebris.h"
#include "GloamFlowGrid.h"
#include "GloamFloorBuilder.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamGround.h"
#include "GloamPickup.h"
#include "GloamRegionRooms.h"
#include "GloamRootRooms.h"
#include "GloamRules.h"
#include "GloamSaltRooms.h"
#include "GloamTell.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamBossBody.h"
#include "Foes/GloamGatekeepers.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Scene.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamSetPieces"

namespace GloamSetPiecesLocal
{
	using GloamSetPieces::FScene;

	constexpr float HalfCell = GloamConst::CellSize * 0.5f;
	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	const float FacingYaw[4] = { 180.f, -90.f, 0.f, 90.f };

	struct FSpot { FIntPoint Cell; int32 Side; };       // a cell and the wall it leans on

	FVector Round(float Degrees, double Away) { return FRotator(0.f, Degrees, 0.f).Vector() * Away; }

	// Dresses one room. Whatever does not fit is left out; nothing here can fail the floor.
	struct FDresser
	{
		FScene& S;
		const FGloamRoom& Room;
		FGloamSetPlan& Out;
		TArray<FSpot> Far;                  // along the tall walls
		TArray<FSpot> Near;                 // along the low ones
		FVector Heart;
		float Span = 0.f;                   // about the distance from the middle to the walls

		FDresser(FScene& InScene, const FGloamRoom& InRoom, FGloamSetPlan& InOut) : S(InScene), Room(InRoom), Out(InOut)
		{
			Heart = S.Facts.CellToWorld(Room.Centre);
			Span = FMath::Sqrt(Room.Cells.Num() / UE_PI) * GloamConst::CellSize;
			for (const FIntPoint& Cell : Room.Cells)
			{
				if (S.Taken.Contains(Cell) || IsDoorway(Cell)) { continue; }
				for (int32 Side = 0; Side < 4; ++Side)
				{
					if (S.Plan.At(Cell + Ways[Side]) != EGloamCell::Void) { continue; }
					(Side < 2 ? Far : Near).Add({ Cell, Side });
					break;
				}
			}
			for (TArray<FSpot>* List : { &Far, &Near })
			{
				for (int32 Index = List->Num() - 1; Index > 0; --Index) { List->Swap(Index, S.Dice.RandRange(0, Index)); }
			}
		}

		bool IsDoorway(const FIntPoint& Cell) const
		{
			for (const FIntPoint& Way : Ways) { if (S.Plan.At(Cell + Way) == EGloamCell::Passage) { return true; } }
			return false;
		}
		bool IsMine(const FVector& At) const { return Room.Cells.Contains(S.Facts.WorldToCell(At)) && S.Plan.IsOpen(S.Facts.WorldToCell(At)); }

		FVector StandAt(const FSpot& Spot, float Depth, float Aside = 0.f) const
		{
			const FIntPoint Way = Ways[Spot.Side];
			return S.Facts.CellToWorld(Spot.Cell) + FVector(Way.X, Way.Y, 0.0) * (HalfCell - 12.f - Depth * 0.5f) + FVector(Way.Y, Way.X, 0.0) * Aside;
		}

		bool Put(const TCHAR* Mesh, const FVector& Size, const FVector& At, float Yaw, float Scale = 1.f, bool bSolid = true)
		{
			if (!IsMine(At) || (bSolid && !GloamSetPieces::Claim(S, Size * Scale, At, Yaw))) { return false; }
			FGloamSetThing& Made = Out.Things.AddDefaulted_GetRef();
			Made.Mesh = Mesh;
			Made.At = At;
			Made.Yaw = Yaw;
			Made.Scale = FVector(Scale);
			Made.Size = Size * Scale;
			Made.bSolid = bSolid;
			return true;
		}

		// Size zero: nothing solid, so it needs no ground of its own.
		bool Work(EGloamWork Kind, const FVector& Size, const FVector& At, float Yaw = 0.f, int32 Group = INDEX_NONE, float Reach = 0.f)
		{
			if (!IsMine(At) || (!Size.IsZero() && !GloamSetPieces::Claim(S, Size, At, Yaw))) { return false; }
			FGloamWork& Made = Out.Works.AddDefaulted_GetRef();
			Made.Kind = Kind;
			Made.At = At;
			Made.Yaw = Yaw;
			Made.Group = Group;
			Made.Reach = Reach;
			return true;
		}

		bool Lean(const TCHAR* Mesh, const FVector& Size, float Scale = 1.f)
		{
			for (const FSpot& Spot : Far)
			{
				if (S.Taken.Contains(Spot.Cell) || !Put(Mesh, Size, StandAt(Spot, Size.X * Scale), FacingYaw[Spot.Side], Scale)) { continue; }
				S.Taken.Add(Spot.Cell);
				return true;
			}
			return false;
		}

		// Nothing solid may be put beside a thing for the hand later. The middle of the room stays usable for what it works.
		void KeepWay(const FIntPoint& Cell)
		{
			for (const FIntPoint& Way : Ways) { if (S.Facts.CellToWorld(Cell + Way).Equals(FVector(Heart.X, Heart.Y, S.Facts.CellToWorld(Cell + Way).Z), 10.0)) { continue; } S.KeepOpen.Add(Cell + Way); }
		}

		// Whether a hero can come to this place now: from a cell beside it that can be walked to, straight up to an arm's length.
		// The middle of the room does not count, since something may still hang or stand there.
		bool CanComeTo(const FVector& At) const
		{
			const FIntPoint Cell = S.Facts.WorldToCell(At);
			for (const FIntPoint& Way : Ways)
			{
				const FIntPoint Beside = Cell + Way;
				if (Beside == Room.Centre || !S.Plan.IsOpen(Beside) || S.Grid.StepsAt(Beside) == MAX_int32) { continue; }
				const FVector From = S.Facts.CellToWorld(Beside);
				const FVector Gap(At.X - From.X, At.Y - From.Y, 0.0);
				const double Last = Gap.Size2D() - 120.0;
				bool bFree = true;
				for (double Step = 0.0; bFree && Step <= Last; Step += 40.0) { bFree = S.Grid.IsFree(From + Gap.GetSafeNormal2D() * Step, 34.f); }
				if (bFree) { return true; }
			}
			return false;
		}

		// A thing for the hand: at a tall wall, else at a low one, else free in the room.
		bool Handle(EGloamWork Kind, const FVector& Size, int32 Group = INDEX_NONE)
		{
			S.Grid.FlowFrom(S.Facts.Start);          // with all that stands here so far
			for (const TArray<FSpot>* List : { &Far, &Near })
			{
				for (const FSpot& Spot : *List)
				{
					if (S.Taken.Contains(Spot.Cell) || !CanComeTo(StandAt(Spot, FMath::Max<float>(Size.X, 60.f))) || !Work(Kind, Size, StandAt(Spot, FMath::Max<float>(Size.X, 60.f)), FacingYaw[Spot.Side], Group)) { continue; }
					S.Taken.Add(Spot.Cell);
					KeepWay(Spot.Cell);
					return true;
				}
			}
			for (int32 Index = 0; Index < 8; ++Index)
			{
				const FVector At = Heart + Round(45.f * Index + 22.f, 430.0);
				if (!S.Taken.Contains(S.Facts.WorldToCell(At)) && CanComeTo(At) && Work(Kind, Size, At, 225.f, Group)) { S.Taken.Add(S.Facts.WorldToCell(At)); KeepWay(S.Facts.WorldToCell(At)); return true; }
			}
			return false;
		}

		void Glow(const FVector& At, float Candela, float Radius) { Out.Glows.Add({ At, Candela, Radius }); }

		// Count things evenly around the middle, each as far out as the room allows.
		template <typename TPut>
		int32 Circle(int32 Count, float Away, TPut&& PutOne)
		{
			int32 Done = 0;
			const float Turn = S.Dice.FRandRange(0.f, 360.f);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float Angle = Turn + 360.f * Index / Count + S.Dice.FRandRange(-12.f, 12.f);
				for (float Try = Away; Try > 230.f; Try -= 110.f)
				{
					const FVector At = Heart + Round(Angle, Try);
					if (!IsMine(At) || S.Taken.Contains(S.Facts.WorldToCell(At)) || IsDoorway(S.Facts.WorldToCell(At))) { continue; }
					if (PutOne(At, Angle)) { ++Done; break; }
				}
			}
			return Done;
		}

		bool Steam(int32 Vents)
		{
			const int32 Group = Out.Groups++;
			if (!Handle(EGloamWork::Valve, FVector(60.0, 90.0, 120.0), Group)) { return false; }
			Circle(Vents, FMath::Min(Span * 0.62f, 620.f), [this, Group](const FVector& At, float) { return Work(EGloamWork::Vent, FVector::ZeroVector, At, 0.f, Group, 170.f); });
			return true;
		}

		bool Hang(const FVector& At, int32 Group) { return Work(EGloamWork::Chandelier, FVector::ZeroVector, At, S.Dice.FRandRange(0.f, 360.f), Group, 240.f); }
	};

	const FVector BarrelSize(84.0, 84.0, 110.0);
	const FVector LeverSize(60.0, 60.0, 120.0);
	const FVector TowerSize(150.0, 150.0, 300.0);
}

// ---------------------------------------------------------------- Planning

bool GloamSetPieces::IsWet(EGloamRoomSet Set) { return Set == EGloamRoomSet::Pool || Set == EGloamRoomSet::TiltRaft || Set == EGloamRoomSet::VoltBath; }

bool GloamSetPieces::IsUsed(EGloamWork Kind) { return Kind >= EGloamWork::Lever && Kind < EGloamWork::Count; }

const TCHAR* GloamSetPieces::WorkName(EGloamWork Kind)
{
	static const TCHAR* Names[] = { TEXT("OilBarrel"), TEXT("RollBarrel"), TEXT("BookTower"), TEXT("InkVat"), TEXT("IceBlock"), TEXT("Chandelier"), TEXT("VoltCoil"),
		TEXT("Vent"), TEXT("Lift"), TEXT("TurnLight"), TEXT("TiltRaft"), TEXT("ArenaSpot"), TEXT("Lever"), TEXT("Valve"), TEXT("Fountain"), TEXT("Organ"), TEXT("Globe") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamWork::Count), "One name for each kind");
	return Kind < EGloamWork::Count ? Names[static_cast<int32>(Kind)] : TEXT("?");
}

bool GloamSetPieces::Claim(FScene& Scene, const FVector& Size, const FVector& At, float Yaw)
{
	const FIntPoint Cell = Scene.Facts.WorldToCell(At);
	// The centre of a claimed prop may be a cell its own recipe reserved.
	// Chests are independent of the recipe and always need their own cell.
	if (!Scene.Plan.IsOpen(Cell) || Scene.KeepOpen.Contains(Cell) || Scene.Plan.ChestCells.Contains(Cell)) { return false; }
	// Which cell middles it covers, with room for a body.
	const FGloamFlowGrid::FMark Before = Scene.Grid.Save();
	const FRotator Back(0.f, -Yaw, 0.f);
	TArray<FIntPoint, TInlineAllocator<25>> Covered;
	const int32 Wide = Size.GetMax() > 560.0 ? 2 : 1;       // a stage lies over more than its neighbours
	for (int32 DY = -Wide; DY <= Wide; ++DY)
	{
		for (int32 DX = -Wide; DX <= Wide; ++DX)
		{
			const FIntPoint Near = Cell + FIntPoint(DX, DY);
			const FVector Off = Back.RotateVector(Scene.Facts.CellToWorld(Near) - At);
			if (FMath::Abs(Off.X) >= Size.X * 0.5 + 42.0 || FMath::Abs(Off.Y) >= Size.Y * 0.5 + 42.0 || !Scene.Plan.IsOpen(Near)) { continue; }
			if ((Scene.Taken.Contains(Near) && Near != Cell) || Near == Scene.Facts.Start || Near == Scene.Facts.Exit || Scene.KeepOpen.Contains(Near)) { return false; }
			Covered.Add(Near);
		}
	}
	// A floor has loops, so it can stay whole with furniture before one of its doors. Nothing stands there all the same, nor
	// before a shut room, which the grid does not know yet.
	for (const FIntPoint& Near : Covered)
	{
		for (const FIntPoint& Way : GloamSetPiecesLocal::Ways) { if (Scene.Plan.At(Near + Way) == EGloamCell::Passage) { return false; } }
	}
	for (const FIntPoint& Near : Covered) { Scene.Grid.BlockCell(Near); }
	if (Covered.Num() > 0 && !Scene.Grid.IsWhole(Scene.Facts.Start)) { Scene.Grid.Restore(Before); return false; }

	// A row of discs along the longer side.
	const bool bLongX = Size.X > Size.Y;
	const double Short = FMath::Min(Size.X, Size.Y);
	const double Long = FMath::Max(Size.X, Size.Y);
	const FVector Along = FRotator(0.f, Yaw, 0.f).RotateVector(bLongX ? FVector::ForwardVector : FVector::RightVector);
	const int32 Discs = FMath::Clamp(FMath::CeilToInt32(Long / FMath::Max(Short, 60.0)), 1, 5);
	for (int32 Index = 0; Index < Discs; ++Index)
	{
		const double Off = Discs > 1 ? FMath::Lerp(-0.5, 0.5, double(Index) / (Discs - 1)) * (Long - Short) : 0.0;
		Scene.Grid.AddDisc(At + Along * Off, static_cast<float>(Short * 0.5));
	}
	return true;
}

bool GloamSetPieces::Dress(FScene& Scene, int32 RoomIndex, FGloamSetPlan& Out)
{
	using namespace GloamSetPiecesLocal;
	if (!Scene.Plan.Rooms.IsValidIndex(RoomIndex)) { return false; }
	const FGloamRoom& Room = Scene.Plan.Rooms[RoomIndex];
	if (Room.Set < EGloamRoomSet::Whale || Room.Set >= EGloamRoomSet::Count) { return false; }
	if (GloamRegionRooms::Owns(Room.Set)) { return GloamRegionRooms::Dress(Scene, RoomIndex, Out); }
	if (GloamSaltRooms::Owns(Room.Set)) { return GloamSaltRooms::Dress(Scene, RoomIndex, Out); }
	if (GloamRootRooms::Owns(Room.Set)) { return GloamRootRooms::Dress(Scene, RoomIndex, Out); }
	FDresser D(Scene, Room, Out);
	FRandomStream& Dice = Scene.Dice;
	const bool bAlongX = [&Room]()
	{
		FIntPoint Low(MAX_int32, MAX_int32);
		FIntPoint High(-1, -1);
		for (const FIntPoint& C : Room.Cells)
		{
			Low = FIntPoint(FMath::Min(Low.X, C.X), FMath::Min(Low.Y, C.Y));
			High = FIntPoint(FMath::Max(High.X, C.X), FMath::Max(High.Y, C.Y));
		}
		return High.X - Low.X >= High.Y - Low.Y;
	}();
	const FVector Axis = bAlongX ? FVector::ForwardVector : FVector::RightVector;
	const FVector Cross = bAlongX ? FVector::RightVector : FVector::ForwardVector;
	const float AxisYaw = bAlongX ? 0.f : 90.f;

	switch (Room.Set)
	{
	case EGloamRoomSet::Whale:
	{
		D.Put(TEXT("SM_WhaleSkull"), FVector(460.0, 260.0, 220.0), D.Heart - Axis * 560.0, AxisYaw + 180.f);
		int32 Feet = 0;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			// Only the feet of a rib stand in the way; the hero walks under it.
			const FVector At = D.Heart + Axis * (-190.0 + 300.0 * Index);
			if (!D.IsMine(At) || !D.IsMine(At + Cross * 185.0) || !D.IsMine(At - Cross * 185.0)) { continue; }
			const float Scale = 1.05f - 0.09f * Index;
			if (!D.Put(TEXT("SM_WhaleRib"), FVector(60.0, 420.0, 420.0), At, AxisYaw, Scale, false)) { continue; }
			for (const double Side : { -1.0, 1.0 }) { Scene.Grid.AddDisc(At + Cross * (Side * 188.0 * Scale), 30.f); }
			++Feet;
		}
		D.Glow(D.Heart + FVector(0.0, 0.0, 130.0), 16.f, 900.f);
		// The gut stones of a whale are worth a look: things that roll.
		if (Feet > 0) { D.Circle(2, D.Span * 0.8f, [&D](const FVector& At, float) { return D.Work(EGloamWork::RollBarrel, BarrelSize, At); }); }
		break;
	}

	case EGloamRoomSet::TiltRaft:
		D.Work(EGloamWork::TiltRaft, FVector::ZeroVector, D.Heart, AxisYaw, INDEX_NONE, 390.f);
		D.Work(EGloamWork::RollBarrel, BarrelSize, D.Heart + FVector(250.0, 250.0, 0.0));
		D.Work(EGloamWork::OilBarrel, BarrelSize, D.Heart + FVector(-250.0, 260.0, 0.0));
		D.Glow(D.Heart + FVector(0.0, 0.0, 110.0), 16.f, 900.f);
		break;

	case EGloamRoomSet::Lift:
	{
		const int32 Group = Out.Groups++;
		if (D.Handle(EGloamWork::Lever, LeverSize, Group))
		{
			D.Work(EGloamWork::Lift, FVector::ZeroVector, D.Heart, 0.f, Group, 420.f);
			D.Glow(D.Heart + FVector(0.0, 0.0, 90.0), 14.f, 900.f);
		}
		break;
	}

	case EGloamRoomSet::TurnLight:
		if (D.Work(EGloamWork::TurnLight, FVector(130.0, 130.0, 300.0), D.Heart, 0.f, INDEX_NONE, 950.f)) { Scene.Taken.Add(Room.Centre); }
		break;

	case EGloamRoomSet::Theatre:
	{
		// The stage needs two cells side by side at the same tall wall.
		for (const FSpot& Spot : D.Far)
		{
			const FIntPoint Aside(Ways[Spot.Side].Y, Ways[Spot.Side].X);
			const FIntPoint Next = Spot.Cell + Aside;
			if (Scene.Taken.Contains(Spot.Cell) || Scene.Taken.Contains(Next) || !Room.Cells.Contains(Next) || D.IsDoorway(Next)
				|| Scene.Plan.At(Next + Ways[Spot.Side]) != EGloamCell::Void) { continue; }
			const FVector Shift = FVector(Aside.X, Aside.Y, 0.0) * HalfCell;
			const FVector Back(Ways[Spot.Side].X, Ways[Spot.Side].Y, 0.0);
			const FVector At = D.StandAt(Spot, 300.f) + Shift;
			// Its long side is X, so it lies along the wall.
			if (!D.Put(TEXT("SM_Stage"), FVector(800.0, 400.0, 60.0), At, FacingYaw[Spot.Side] + 90.f, 0.74f)) { continue; }
			Scene.Taken.Add(Spot.Cell);
			Scene.Taken.Add(Next);
			const FVector Drape = D.StandAt(Spot, 40.f) + Shift;
			for (const double Side : { -1.0, 1.0 }) { D.Put(TEXT("SM_StageCurtain"), FVector(40.0, 400.0, 340.0), Drape + FVector(Aside.X, Aside.Y, 0.0) * (Side * 170.0), FacingYaw[Spot.Side], 0.85f, false); }
			for (int32 Row = 0; Row < 2; ++Row)
			{
				for (const double Side : { -1.0, 1.0 })
				{
					D.Put(TEXT("SM_SeatRow"), FVector(90.0, 360.0, 90.0), At - Back * (480.0 + 300.0 * Row) + FVector(Aside.X, Aside.Y, 0.0) * (Side * 260.0), FacingYaw[Spot.Side] + 180.f, 0.8f);
				}
			}
			break;
		}
		const int32 Group = Out.Groups++;
		if (D.Handle(EGloamWork::Lever, LeverSize, Group)) { D.Hang(D.Heart, Group); }
		D.Glow(D.Heart + FVector(0.0, 0.0, 200.0), 20.f, 900.f);
		break;
	}

	case EGloamRoomSet::FrozenFountain:
		if (D.Put(TEXT("SM_FrozenFountain"), FVector(360.0, 360.0, 280.0), D.Heart, 45.f, 0.95f)) { Scene.Taken.Add(Room.Centre); }
		D.Glow(D.Heart + FVector(-200.0, -200.0, 120.0), 22.f, 850.f);
		D.Circle(3, D.Span * 0.8f, [&D](const FVector& At, float Angle) { return D.Work(EGloamWork::IceBlock, FVector(150.0, 150.0, 160.0), At, Angle); });
		break;

	case EGloamRoomSet::Fountain:
		if (D.Work(EGloamWork::Fountain, FVector(340.0, 340.0, 240.0), D.Heart)) { Scene.Taken.Add(Room.Centre); }
		D.Glow(D.Heart + FVector(-190.0, -190.0, 110.0), 18.f, 800.f);
		break;

	case EGloamRoomSet::OrganLoft:
		D.Handle(EGloamWork::Organ, FVector(90.0, 340.0, 340.0));
		for (int32 Index = 0; Index < 2; ++Index) { D.Lean(TEXT("SM_SeatRow"), FVector(90.0, 360.0, 90.0), 0.9f); }
		break;

	case EGloamRoomSet::GearHall:
		for (int32 Index = 0; Index < FMath::Clamp(Room.Cells.Num() / 12, 1, 3); ++Index) { D.Lean(TEXT("SM_Gears"), FVector(60.0, 340.0, 320.0)); }
		D.Steam(3);
		break;

	case EGloamRoomSet::BookTowers:
		D.Circle(FMath::Clamp(Room.Cells.Num() / 5, 3, 6), D.Span * 0.72f, [&D](const FVector& At, float Angle) { return D.Work(EGloamWork::BookTower, TowerSize, At, Angle); });
		break;

	case EGloamRoomSet::PressRoom:
		if (D.Put(TEXT("SM_PressEngine"), FVector(300.0, 220.0, 260.0), D.Heart, 225.f)) { Scene.Taken.Add(Room.Centre); }
		D.Glow(D.Heart + FVector(-200.0, -200.0, 120.0), 16.f, 750.f);
		D.Steam(3);
		D.Circle(1, D.Span * 0.8f, [&D](const FVector& At, float) { return D.Work(EGloamWork::InkVat, FVector(200.0, 200.0, 130.0), At); });
		break;

	case EGloamRoomSet::PumpHall:
		if (D.Put(TEXT("SM_PumpEngine"), FVector(320.0, 260.0, 300.0), D.Heart, 225.f)) { Scene.Taken.Add(Room.Centre); }
		D.Glow(D.Heart + FVector(-210.0, -210.0, 120.0), 18.f, 800.f);
		D.Steam(4);
		break;

	case EGloamRoomSet::InkVats:
		D.Circle(FMath::Clamp(Room.Cells.Num() / 7, 2, 4), D.Span * 0.6f, [&D](const FVector& At, float Angle) { return D.Work(EGloamWork::InkVat, FVector(200.0, 200.0, 130.0), At, Angle); });
		D.Glow(D.Heart + FVector(0.0, 0.0, 130.0), 12.f, 700.f);
		break;

	case EGloamRoomSet::GlobeRoom:
		if (D.Work(EGloamWork::Globe, FVector(190.0, 190.0, 240.0), D.Heart)) { Scene.Taken.Add(Room.Centre); }
		D.Glow(D.Heart + FVector(-150.0, -150.0, 150.0), 18.f, 750.f);
		break;

	case EGloamRoomSet::DiveStore:
	{
		// A row of suits on their stands, all along one wall.
		int32 Left = FMath::Clamp(Room.Cells.Num() / 4, 2, 6);
		while (Left > 0 && D.Lean(TEXT("SM_DivingSuit"), FVector(90.0, 90.0, 200.0))) { --Left; }
		break;
	}

	case EGloamRoomSet::AnchorYard:
		if (D.Put(TEXT("SM_AnchorFallen"), FVector(320.0, 220.0, 120.0), D.Heart, Dice.FRandRange(0.f, 360.f), 1.1f)) { Scene.Taken.Add(Room.Centre); }
		D.Circle(3, D.Span * 0.75f, [&D](const FVector& At, float) { return D.Work(EGloamWork::RollBarrel, BarrelSize, At); });
		break;

	case EGloamRoomSet::ChandelierHall:
		for (const double Side : { -1.0, 1.0 })
		{
			const int32 Group = Out.Groups++;
			if (D.Handle(EGloamWork::Lever, LeverSize, Group) && !D.Hang(D.Heart + Axis * (Side * FMath::Min(D.Span * 0.45f, 460.f)), Group)) { D.Hang(D.Heart, Group); }
		}
		D.Glow(D.Heart + FVector(0.0, 0.0, 260.0), 22.f, 1000.f);
		break;

	case EGloamRoomSet::BarrelRun:
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const FVector At = D.Heart + Axis * (Index % 2 == 0 ? 130.0 : -130.0) + Cross * (-520.0 + 260.0 * Index);
			if (!Scene.Taken.Contains(Scene.Facts.WorldToCell(At))) { D.Work(EGloamWork::RollBarrel, BarrelSize, At); }
		}
		break;

	case EGloamRoomSet::OilStore:
		D.Circle(FMath::Clamp(Room.Cells.Num() / 4, 3, 6), D.Span * 0.66f, [&D](const FVector& At, float) { return D.Work(EGloamWork::OilBarrel, BarrelSize, At); });
		break;

	case EGloamRoomSet::VoltBath:
		if (D.Work(EGloamWork::VoltCoil, FVector(100.0, 100.0, 150.0), D.Heart, 0.f, INDEX_NONE, FMath::Clamp(D.Span, 500.f, 1000.f))) { Scene.Taken.Add(Room.Centre); }
		D.Glow(D.Heart + FVector(0.0, 0.0, 175.0), 16.f, 850.f);
		break;

	case EGloamRoomSet::ValveRoom:
		D.Steam(5);
		D.Lean(TEXT("SM_Gears"), FVector(60.0, 340.0, 320.0));
		break;

	case EGloamRoomSet::IceHouse:
		D.Circle(FMath::Clamp(Room.Cells.Num() / 4, 3, 6), D.Span * 0.66f, [&D](const FVector& At, float Angle) { return D.Work(EGloamWork::IceBlock, FVector(150.0, 150.0, 160.0), At, Angle); });
		D.Glow(D.Heart + FVector(0.0, 0.0, 110.0), 14.f, 800.f);
		break;

	case EGloamRoomSet::LanternWalk:
	{
		int32 Lit = 0;
		for (const FSpot& Spot : D.Far)
		{
			for (int32 Index = -1; Index <= 1; ++Index)
			{
				FVector At = D.StandAt(Spot, 90.f, 125.f * Index);
				At.Z = 295.0 - 22.0 * FMath::Abs(Index);
				if (!D.Put(TEXT("SM_PaperLantern"), FVector(60.0, 60.0, 80.0), At, 40.f * Index, 1.f, false)) { continue; }
				Out.Things.Last().bHangs = true;
			}
			if (Lit++ < 4) { D.Glow(D.StandAt(Spot, 190.f) + FVector(0.0, 0.0, 235.0), 16.f, 650.f); }
		}
		break;
	}

	case EGloamRoomSet::MirrorHall:
	{
		int32 Left = FMath::Clamp(Room.Cells.Num() / 5, 3, 8);
		while (Left > 0 && D.Lean(TEXT("SM_TallMirror"), FVector(40.0, 180.0, 280.0))) { --Left; }
		D.Glow(D.Heart + FVector(0.0, 0.0, 150.0), 16.f, 900.f);
		break;
	}

	default:
		break;
	}
	return true;
}

void GloamSetPieces::DressArena(FScene& Scene, EGloamFoeKind Boss, FGloamSetPlan& Out)
{
	using namespace GloamSetPiecesLocal;
	if (Scene.Plan.GateInside.X < 0 || Scene.Plan.Rooms.Num() == 0) { return; }
	if (GloamArenas::Dress(Scene, Boss, Out)) { return; }          // the second and the third hall of each
	const FGloamRoom& Room = Scene.Plan.Rooms[0];
	FDresser D(Scene, Room, Out);
	const FVector Heart = Scene.Facts.CellToWorld(Scene.Plan.BossCell);
	D.Heart = Heart;
	const FVector Gate = Scene.Facts.CellToWorld(Scene.Plan.GateInside) - Heart;
	const float GateYaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Gate.Y, Gate.X)));
	const double Rim = Gate.Size2D() - 160.0;               // near the walls, so the fight keeps its floor
	auto At = [&](float Angle, double Away) { return Heart + Round(GateYaw + Angle, Away); };
	auto Spots = [&](std::initializer_list<float> Angles, double Away, float Reach)
	{
		for (const float Angle : Angles) { D.Work(EGloamWork::ArenaSpot, FVector::ZeroVector, At(Angle, Away), Angle, INDEX_NONE, Reach); }
	};
	auto Solid = [&](const TCHAR* Mesh, const FVector& Size, std::initializer_list<float> Angles, double Away, float Scale)
	{
		for (const float Angle : Angles) { D.Put(Mesh, Size, At(Angle, Away), GateYaw + Angle + 180.f, Scale); }
	};

	switch (Boss)
	{
	case EGloamFoeKind::Underbloom:
		Solid(TEXT("SM_GrowthTall"), FVector(90.0, 90.0, 220.0), { 45.f, 135.f, 225.f, 315.f }, Rim + 300.0, 1.2f);
		Spots({ 40.f, 90.f, 140.f, 220.f, 270.f, 320.f }, Rim * 0.72, 190.f);
		break;
	case EGloamFoeKind::Lampwright:
		for (const float Angle : { 50.f, 130.f, 230.f, 310.f }) { D.Work(EGloamWork::OilBarrel, BarrelSize, At(Angle, Rim)); }
		Spots({ 90.f, 270.f, 145.f, 215.f, 35.f, 325.f }, Rim * 0.7, 190.f);
		break;
	case EGloamFoeKind::MotherNacre:
		D.Work(EGloamWork::VoltCoil, FVector(100.0, 100.0, 150.0), At(90.f, Rim + 420.0), 0.f, INDEX_NONE, 420.f);
		D.Work(EGloamWork::VoltCoil, FVector(100.0, 100.0, 150.0), At(270.f, Rim + 420.0), 0.f, INDEX_NONE, 420.f);
		Spots({ 60.f, 120.f, 240.f, 300.f, 90.f, 270.f }, Rim * 0.75, 200.f);
		break;
	case EGloamFoeKind::ChoirmasterEbb:
		D.Lean(TEXT("SM_OrganPipes"), FVector(90.0, 360.0, 340.0));
		D.Lean(TEXT("SM_OrganPipes"), FVector(90.0, 360.0, 340.0));
		for (const float Angle : { 90.f, 270.f, 150.f }) { D.Hang(At(Angle, Rim * 0.62), Out.Groups); }
		++Out.Groups;
		Spots({ 45.f, 135.f, 225.f, 315.f }, Rim * 0.8, 180.f);
		break;
	case EGloamFoeKind::OrphanEngine:
	{
		D.Lean(TEXT("SM_Gears"), FVector(60.0, 340.0, 320.0));
		D.Lean(TEXT("SM_Gears"), FVector(60.0, 340.0, 320.0));
		const int32 Group = Out.Groups++;
		if (D.Handle(EGloamWork::Valve, FVector(60.0, 90.0, 120.0), Group))
		{
			for (const float Angle : { 60.f, 180.f, 300.f }) { D.Work(EGloamWork::Vent, FVector::ZeroVector, At(Angle, Rim * 0.5), 0.f, Group, 180.f); }
		}
		Spots({ 30.f, 90.f, 150.f, 210.f, 270.f, 330.f }, Rim * 0.8, 190.f);
		break;
	}
	case EGloamFoeKind::MayorOfTin:
		// The square before his town hall. The things of the room keep to the rim: rails and pavings need the floor.
		if (!GloamBossBody::Best(TEXT("SM_MayorArena_Medallion")).IsNone()) { D.Put(GloamBossBody::Thing(TEXT("SM_MayorArena_Medallion"), TEXT("SM_FxDisc")), FVector(560.0, 560.0, 4.0), Heart, GateYaw, 1.f, false); }
		Solid(GloamBossBody::Thing(TEXT("SM_MayorArena_Rostrum"), TEXT("SM_Halls_Table")), FVector(260.0, 300.0, 200.0), { 158.f }, Rim + 60.0, 0.9f);
		Solid(GloamBossBody::Thing(TEXT("SM_MayorArena_WindPost"), TEXT("SM_Town_Light")), FVector(70.0, 70.0, 170.0), { 45.f, 135.f, 225.f, 315.f }, Rim + 60.0, 1.f);
		Solid(GloamBossBody::Thing(TEXT("SM_MayorArena_Statue"), TEXT("SM_Halls_Statue")), FVector(120.0, 120.0, 300.0), { 202.f }, Rim + 60.0, 0.9f);
		Solid(GloamBossBody::Thing(TEXT("SM_MayorArena_BallotBox"), TEXT("SM_Town_Breakable")), FVector(80.0, 80.0, 110.0), { 65.f, 295.f }, Rim + 60.0, 1.f);
		D.Lean(TEXT("SM_ClockTower"), FVector(240.0, 240.0, 460.0), 0.9f);
		Spots({ 60.f, 120.f, 240.f, 300.f }, Rim * 0.8, 180.f);
		break;
	case EGloamFoeKind::TheDream:
		// Somebody's bedroom, as far as it can be remembered.
		D.Put(GloamBossBody::Thing(TEXT("SM_DreamArena_Pool"), TEXT("SM_DreamPool")), FVector(420.0, 420.0, 6.0), Heart, GateYaw, 1.f, false);
		Solid(GloamBossBody::Thing(TEXT("SM_DreamArena_Bed"), TEXT("SM_Halls_Table")), FVector(240.0, 160.0, 130.0), { 160.f }, Rim + 60.0, 1.f);
		Solid(GloamBossBody::Thing(TEXT("SM_DreamArena_Stair"), TEXT("SM_Halls_Bookcase")), FVector(260.0, 140.0, 260.0), { 52.f }, Rim + 80.0, 0.9f);
		Solid(GloamBossBody::Thing(TEXT("SM_DreamArena_Door"), TEXT("SM_TallMirror")), FVector(40.0, 160.0, 270.0), { 98.f, 232.f }, Rim + 60.0, 1.f);
		Solid(GloamBossBody::Thing(TEXT("SM_DreamArena_Window"), TEXT("SM_TallMirror")), FVector(40.0, 200.0, 240.0), { 305.f }, Rim + 60.0, 1.f);
		for (const float Angle : { 25.f, 130.f, 200.f, 270.f, 335.f }) { D.Put(GloamBossBody::Thing(TEXT("SM_DreamArena_Drift"), TEXT("SM_Town_Clutter")), FVector(200.0, 160.0, 40.0), At(Angle, Rim + 30.0), GateYaw + Angle * 3.f, 1.f, false); }
		Spots({ 45.f, 115.f, 180.f, 250.f, 320.f }, Rim * 0.72, 180.f);
		break;
	default:
		// Old Meridian: pillars to hide behind, two chandeliers, and a lever for whoever is quicker than the clock.
		Solid(TEXT("SM_Pillar"), FVector(90.0, 90.0, 320.0), { 45.f, 135.f, 225.f, 315.f }, Rim, 1.f);
		for (const float Angle : { 90.f, 270.f })
		{
			const int32 Group = Out.Groups++;
			D.Hang(At(Angle, Rim * 0.55), Group);
			D.Handle(EGloamWork::Lever, LeverSize, Group);
		}
		Spots({ 0.f, 120.f, 180.f, 240.f }, Rim * 0.6, 190.f);
		break;
	}
}

// ---------------------------------------------------------------- The working parts

namespace GloamSetPiecesLocal
{
	enum EState : uint8 { Waiting, Warned, Running, Spent };

	constexpr float Awake = 2600.f;             // further from the hero than this nothing runs
	constexpr float HangTop = 480.f;
	constexpr float FireSeconds = 5.f;
	constexpr float FireReach = 230.f;
	constexpr float InkReach = 260.f;
	constexpr float InkSeconds = 7.f;
	constexpr float SteamSeconds = 6.f;
	constexpr float LiftHigh = 1500.f;

	const TCHAR* MeshOf(EGloamWork Kind, EGloamFoeKind Boss)
	{
		switch (Kind)
		{
		case EGloamWork::OilBarrel:  return TEXT("SM_OilBarrel");
		case EGloamWork::RollBarrel: return TEXT("SM_RollBarrel");
		case EGloamWork::BookTower:  return TEXT("SM_BookTower");
		case EGloamWork::InkVat:     return TEXT("SM_InkVat");
		case EGloamWork::IceBlock:   return TEXT("SM_IceBlock");
		case EGloamWork::Chandelier: return TEXT("SM_Chandelier");
		case EGloamWork::VoltCoil:   return TEXT("SM_HazardCoil");
		case EGloamWork::Vent:       return TEXT("SM_HazardVent");
		case EGloamWork::Lift:       return TEXT("SM_LiftDeck");
		case EGloamWork::TurnLight:  return TEXT("SM_TurnLight");
		case EGloamWork::TiltRaft:   return TEXT("SM_TiltRaft");
		case EGloamWork::ArenaSpot:  return Boss == EGloamFoeKind::Underbloom ? TEXT("SM_HazardSnare") : TEXT("SM_HazardVent");
		default:                     return TEXT("");
		}
	}

	FVector SolidOf(EGloamWork Kind)
	{
		switch (Kind)
		{
		case EGloamWork::OilBarrel:  return FVector(78.0, 78.0, 110.0);
		case EGloamWork::RollBarrel: return FVector(84.0, 84.0, 130.0);
		case EGloamWork::BookTower:  return FVector(140.0, 140.0, 300.0);
		case EGloamWork::InkVat:     return FVector(200.0, 200.0, 130.0);
		case EGloamWork::IceBlock:   return FVector(160.0, 160.0, 160.0);
		case EGloamWork::VoltCoil:   return FVector(88.0, 88.0, 150.0);
		case EGloamWork::TurnLight:  return FVector(120.0, 120.0, 300.0);
		default:                     return FVector::ZeroVector;
		}
	}

	EGloamUsable UsableOf(EGloamWork Kind)
	{
		switch (Kind)
		{
		case EGloamWork::Valve:    return EGloamUsable::Valve;
		case EGloamWork::Fountain: return EGloamUsable::Fountain;
		case EGloamWork::Organ:    return EGloamUsable::Organ;
		case EGloamWork::Globe:    return EGloamUsable::Globe;
		default:                   return EGloamUsable::Lever;
		}
	}

	bool IsStruck(EGloamWork Kind) { return Kind <= EGloamWork::IceBlock || Kind == EGloamWork::VoltCoil; }
	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
}

AGloamSetPieces::AGloamSetPieces()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	Beam = CreateDefaultSubobject<USpotLightComponent>(TEXT("Beam"));
	Beam->SetupAttachment(Base);
	Beam->SetMobility(EComponentMobility::Movable);
	Beam->SetIntensityUnits(ELightUnits::Candelas);
	Beam->SetIntensity(900.f);
	Beam->SetLightColor(FLinearColor(1.f, 0.86f, 0.62f));
	Beam->SetAttenuationRadius(1300.f);
	Beam->SetInnerConeAngle(7.f);
	Beam->SetOuterConeAngle(13.f);
	Beam->SetVolumetricScatteringIntensity(2.5f);
	Beam->SetCastShadows(false);
	Beam->SetVisibility(false);
}

void AGloamSetPieces::Fill(AGloamGameMode* InMode, const TArray<FGloamWork>& Plan)
{
	Mode = InMode;
	if (!Mode) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	Boss = Info.bBossFloor ? Info.BossKind : EGloamFoeKind::Count;
	Dice.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x5E7u)));
	Works.SetNum(Plan.Num());
	for (int32 Index = 0; Index < Plan.Num(); ++Index)
	{
		FWork& One = Works[Index];
		One.Plan = Plan[Index];
		One.Now = One.Plan.At;
		One.Clock = Dice.FRandRange(0.f, 2.f);
		if (!GloamSetPieces::IsUsed(One.Plan.Kind)) { Make(One); continue; }
		AGloamUsable* Thing = Mode->PlaceUsable(GloamSetPiecesLocal::UsableOf(One.Plan.Kind), One.Plan.At);
		if (!Thing) { continue; }
		if (One.Plan.Kind != EGloamWork::Fountain && One.Plan.Kind != EGloamWork::Globe) { Thing->SetActorRotation(FRotator(0.f, One.Plan.Yaw, 0.f)); }
		Thing->OnUsed.BindUObject(this, &AGloamSetPieces::Pulled, Index);
		Thing->SetLight(FLinearColor(1.f, 0.72f, 0.36f), 9.f, 420.f);
		One.Handle = Thing;
	}
}

void AGloamSetPieces::Make(FWork& One)
{
	using namespace GloamSetPiecesLocal;
	const EGloamWork Kind = One.Plan.Kind;
	FVector At = One.Plan.At;
	if (Kind == EGloamWork::Chandelier) { At.Z = HangTop; }
	if (Kind == EGloamWork::RollBarrel) { At.Z = 65.0; }
	if (Kind == EGloamWork::Lift) { At.Z = 3.0; }
	if (Kind == EGloamWork::TiltRaft) { At.Z = 9.0; }

	USceneComponent* Seat = NewObject<USceneComponent>(this);
	Seat->SetMobility(EComponentMobility::Movable);
	Seat->SetupAttachment(Base);
	Seat->SetRelativeLocationAndRotation(At, FRotator(0.f, One.Plan.Yaw, 0.f));
	Seat->RegisterComponent();
	Parts.Add(Seat);
	One.Seat = Seat;

	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
	Body->SetMobility(EComponentMobility::Movable);
	Body->SetupAttachment(Seat);
	Body->RegisterComponent();
	Parts.Add(Body);
	One.Body = Body;
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, MeshOf(Kind, Boss)); }
	if (Kind == EGloamWork::Chandelier) { GloamDebris::SwayPart(Body); }

	const FVector Size = SolidOf(Kind);
	if (Size.IsZero()) { return; }
	UBoxComponent* Block = NewObject<UBoxComponent>(this);
	Block->SetupAttachment(Base);
	Block->SetRelativeLocationAndRotation(One.Plan.At + FVector(0.0, 0.0, Size.Z * 0.5), FRotator(0.f, One.Plan.Yaw, 0.f));
	Block->SetBoxExtent(Size * 0.5, false);
	Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Block->SetGenerateOverlapEvents(false);
	Block->SetCanEverAffectNavigation(true);
	Block->RegisterComponent();
	Parts.Add(Block);
	One.Block = Block;
}

bool AGloamSetPieces::FindFire(const FVector& At, float Within, FVector& Out) const
{
	double Best = FMath::Square(static_cast<double>(Within));
	bool bFound = false;
	for (const FWork& One : Works)
	{
		if (One.Plan.Kind != EGloamWork::OilBarrel || One.State != GloamSetPiecesLocal::Waiting) { continue; }
		const double Far = FVector::DistSquared2D(One.Plan.At, At);
		if (Far < Best) { Best = Far; Out = One.Plan.At; bFound = true; }
	}
	return bFound;
}

bool AGloamSetPieces::FindNear(const FVector& At, FVector& Out, EGloamWork& OutKind) const
{
	double Best = TNumericLimits<double>::Max();
	for (const FWork& One : Works)
	{
		const double Far = FVector::DistSquared2D(One.Plan.At, At);
		if (Far < Best) { Best = Far; Out = One.Plan.At; OutKind = One.Plan.Kind; }
	}
	return Best < TNumericLimits<double>::Max();
}

void AGloamSetPieces::SetOffAll()
{
	for (int32 Index = 0; Index < Works.Num(); ++Index)
	{
		if (GloamSetPiecesLocal::IsStruck(Works[Index].Plan.Kind)) { Hit(Index, FVector(-0.7, 0.7, 0.0)); }
		else if (!GloamSetPieces::IsUsed(Works[Index].Plan.Kind)) { Trigger(Index); }
	}
}

// Foes have far more health than the hero deals with, so the same blow counts for more on them.
void AGloamSetPieces::Hurt(const FVector& At, float Radius, float HeroShare, float FoeShare, EGloamElement Element, float Push, FWork* Once)
{
	if (!Mode) { return; }
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	const FVector Middle = GloamSetPiecesLocal::Flat(At);
	FGloamHit Blow;
	Blow.Element = Element;
	Blow.PushSpeed = Push;
	Blow.Origin = Middle;
	if (HeroShare > 0.f)
	{
		Blow.Amount = 9.f * HeroShare * GloamRules::FoeDamageScale(Floor);
		AGloamCreature::HitCircle(GetWorld(), Middle, Radius, Blow, EGloamTeam::Hero, nullptr);
	}
	if (FoeShare <= 0.f) { return; }
	const FWork* From = Once ? Once : Works.IsValidIndex(Telling) ? &Works[Telling] : nullptr;
	Blow.Amount = 22.f * FoeShare * GloamRules::FoeHealthScale(Floor) * (From ? GloamBook::PlaceStrength(this, From->Plan.Kind) : 1.f);
	Blow.bStagger = true;
	if (!Once)
	{
		const TArray<AGloamCreature*> Reached = AGloamCreature::HitCircle(GetWorld(), Middle, Radius, Blow, EGloamTeam::Foe, nullptr);
		if (Works.IsValidIndex(Telling)) { GloamTell::PlaceStruck(this, Works[Telling].Plan, Reached); }
		return;
	}

	// Something that moves strikes each body once only.
	const TArray<TWeakObjectPtr<AGloamFoe>> Now = Mode->GetFoes();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Now)
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBuried() || Once->Struck.Contains(TWeakObjectPtr<AGloamCreature>(Foe))) { continue; }
		if (FVector::DistSquared2D(Foe->GetActorLocation(), Middle) > FMath::Square(Radius + Foe->GetSimpleCollisionRadius())) { continue; }
		Once->Struck.Add(Foe);
		Foe->TakeHit(Blow, nullptr);
		AGloamCreature* const Body = Foe;
		GloamTell::PlaceStruck(this, Once->Plan, MakeArrayView(&Body, 1));
	}
}

void AGloamSetPieces::Free(FWork& One)
{
	if (!One.Block) { return; }
	One.Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	One.Block->SetCanEverAffectNavigation(false);
	One.Block = nullptr;
	if (Mode) { Mode->Flow.RemoveDisc(One.Plan.At); }
}

void AGloamSetPieces::Hide(FWork& One)
{
	// Oil goes up in all directions, everything else follows the blow.
	const bool bOil = One.Plan.Kind == EGloamWork::OilBarrel;
	GloamDebris::ShatterPart(One.Body, bOil ? FVector::UpVector : One.Way, bOil ? 1.9f : 1.2f);
	if (One.Body) { One.Body->SetVisibility(false); }
}

int32 AGloamSetPieces::Smash(const FVector& A, const FVector& B, float Reach, const AActor* Causer)
{
	using namespace GloamSetPiecesLocal;
	if (!Causer || bQuiet) { return 0; }
	int32 Count = 0;
	const FVector From = Flat(A);
	const FVector To = Flat(B);
	for (int32 Index = 0; Index < Works.Num(); ++Index)
	{
		const FWork& One = Works[Index];
		if (One.State != Waiting || !IsStruck(One.Plan.Kind)) { continue; }
		const FVector At = Flat(One.Plan.At);
		if (FMath::PointDistToSegmentSquared(At, From, To) > FMath::Square(Reach + SolidOf(One.Plan.Kind).X * 0.5)) { continue; }
		// Away from whoever struck it, not from the middle of the blow: that is what a player expects.
		FVector Way = Flat(At - Causer->GetActorLocation()).GetSafeNormal();
		if (Way.IsNearlyZero()) { Way = Flat(Causer->GetActorForwardVector()).GetSafeNormal(); }
		Hit(Index, Way);
		++Count;
	}
	return Count;
}

void AGloamSetPieces::Hit(int32 Index, const FVector& Way, float More)
{
	using namespace GloamSetPiecesLocal;
	FWork& One = Works[Index];
	if (One.State != Waiting) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector At = One.Plan.At;
	One.Way = Way;
	One.Clock = -More;
	One.Beat = 0.f;
	One.State = Warned;
	GloamTell::PlaceBegan(this, One.Plan);
	switch (One.Plan.Kind)
	{
	case EGloamWork::OilBarrel:
		// A short fuse: time to step back, or to lure somebody close.
		if (Fx)
		{
			One.Pool = Fx->WarnCircle(At, FireReach, 0.5f + More);
			Fx->Motes(EGloamMote::Ember, At + FVector(0.0, 0.0, 100.0), FVector::UpVector, 14, 260.f, 0.5f);
			Fx->Cue(EGloamCue::HazardWarn, At, 1.2f);
		}
		break;
	case EGloamWork::RollBarrel:
		One.State = Running;
		One.Speed = 980.f;
		Free(One);
		if (Fx) { Fx->Cue(EGloamCue::BarrelRoll, At); }
		break;
	case EGloamWork::BookTower:
		if (Fx)
		{
			One.Pool = Fx->WarnLine(At, At + Way * 330.0, 170.f, 0.45f);
			Fx->Cue(EGloamCue::PageRustle, At);
			Fx->Motes(EGloamMote::Page, At + FVector(0.0, 0.0, 200.0), Way, 14, 220.f, 0.7f);
		}
		break;
	case EGloamWork::InkVat:
		One.State = Running;
		UGloamWetGround::PuddleLaidAt(this, At, InkReach, InkSeconds, EGloamElement::Brine, false);
		if (Fx)
		{
			One.Pool = Fx->Pool(At, InkReach, InkSeconds, EGloamElement::Brine);
			Fx->Motes(EGloamMote::Splash, At + FVector(0.0, 0.0, 110.0), Way + FVector(0.0, 0.0, 1.0), 40, 420.f, 0.6f, 1.4f, FLinearColor(0.02f, 0.02f, 0.06f));
			Fx->Cue(EGloamCue::SmashPot, At, 0.7f);
		}
		break;
	case EGloamWork::IceBlock:
	{
		One.State = Spent;
		Free(One);
		Hide(One);
		if (Fx)
		{
			Fx->Motes(EGloamMote::Frost, At + FVector(0.0, 0.0, 80.0), FVector::UpVector, 34, 380.f, 0.9f, 1.3f);
			Fx->Motes(EGloamMote::Chip, At + FVector(0.0, 0.0, 80.0), Way, 22, 460.f, 0.8f, 1.4f, FLinearColor(0.7f, 0.9f, 1.f));
			Fx->Cue(EGloamCue::IceCrack, At);
		}
		if (!Mode) { break; }
		const float Roll = Dice.FRand();
		if (Roll < 0.30f) { Mode->DropLoot(At, 1, 0.f); }
		else if (Roll < 0.55f) { Mode->SpawnPack(At, 0.f, 160.f, 1.f, true); }
		else if (Roll < 0.80f) { Mode->DropLoose(EGloamPickup::Mote, 1, At); }
		Mode->ThingBroke(At, EGloamBreakable::Native, false, true);
		break;
	}
	case EGloamWork::VoltCoil:
		if (Fx)
		{
			One.Pool = Fx->WarnCircle(At, One.Plan.Reach, 0.8f);
			Fx->Motes(EGloamMote::Spark, At + FVector(0.0, 0.0, 150.0), FVector::UpVector, 14, 200.f, 0.9f, 1.f, GloamElementColour(EGloamElement::Volt));
			Fx->Cue(EGloamCue::HazardWarn, At, 1.4f);
		}
		break;
	default:
		break;
	}
}

void AGloamSetPieces::Pulled(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamSetPiecesLocal;
	if (!Works.IsValidIndex(Index) || !Mode || !Thing) { return; }
	FWork& One = Works[Index];
	UGloamFx* Fx = UGloamFx::Get(this);
	UGloamUi* Ui = UGloamUi::Get(this);
	const FVector At = One.Plan.At;
	Thing->SetReady(false);
	One.State = Running;
	One.Clock = 0.f;
	GloamTell::PlaceBegan(this, One.Plan);
	TGuardValue<int32> Whose(Telling, Index);
	switch (One.Plan.Kind)
	{
	case EGloamWork::Lever:
		Thing->OpenLid();
		if (Fx) { Fx->Cue(EGloamCue::Lever, At); }
		break;
	case EGloamWork::Valve:
		Thing->OpenLid();
		if (Fx) { Fx->Cue(EGloamCue::Lever, At, 0.8f); }
		break;
	case EGloamWork::Fountain:
		if (Wizard) { Wizard->Heal(Wizard->GetMaxHealth() * 0.45f * GloamBook::PlaceStrength(this, EGloamWork::Fountain)); }
		Thing->SetLight(FLinearColor::White, 0.f);
		if (Fx)
		{
			Fx->Cue(EGloamCue::Tonic, At);
			Fx->Motes(EGloamMote::Splash, At + FVector(0.0, 0.0, 120.0), FVector::UpVector, 26, 300.f, 0.6f);
		}
		if (Ui) { Ui->Toast(LOCTEXT("Drank", "The water is clean. There was one drink in it."), FLinearColor(0.35f, 0.85f, 0.95f)); }
		break;
	case EGloamWork::Organ:
	{
		if (Fx)
		{
			Fx->Cue(EGloamCue::DeepToll, At, 0.7f);
			Fx->Ring(At, 1100.f, 0.8f, EGloamElement::Force);
		}
		Hurt(At, 1100.f, 0.f, 0.4f, EGloamElement::Force, 0.f);
		const TArray<TWeakObjectPtr<AGloamFoe>> Now = Mode->GetFoes();
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Now)
		{
			AGloamFoe* Foe = Entry.Get();
			if (Foe && Foe->IsUp() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(1100.0)) { Foe->Root(2.5f * GloamBook::PlaceStrength(this, EGloamWork::Organ)); }
		}
		break;
	}
	case EGloamWork::Globe:
	{
		// The hatch and the ground around it go onto the map.
		const FIntPoint Exit = Mode->Info.Exit;
		const int32 Wide = GloamBook::PlaceStrength(this, EGloamWork::Globe) > 1.f ? 2 : 1;
		for (int32 DY = -Wide; DY <= Wide; ++DY)
		{
			for (int32 DX = -Wide; DX <= Wide; ++DX)
			{
				const FIntPoint Cell = Exit + FIntPoint(DX, DY);
				if (Mode->Info.InGrid(Cell) && Mode->Info.Seen.IsValidIndex(Mode->Info.ToIndex(Cell))) { Mode->Info.Seen[Mode->Info.ToIndex(Cell)] = true; }
			}
		}
		if (Fx) { Fx->Cue(EGloamCue::OrreryPass, At); }
		if (Ui) { Ui->Toast(LOCTEXT("Globe", "Somebody marked the hatch on the globe. It is on your map now."), FLinearColor(1.f, 0.78f, 0.42f)); }
		break;
	}
	default:
		break;
	}
	if (One.Plan.Group == INDEX_NONE) { return; }
	for (int32 Other = 0; Other < Works.Num(); ++Other)
	{
		if (Other != Index && Works[Other].Plan.Group == One.Plan.Group && !GloamSetPieces::IsUsed(Works[Other].Plan.Kind)) { Trigger(Other); }
	}
}

void AGloamSetPieces::Trigger(int32 Index, float More)
{
	using namespace GloamSetPiecesLocal;
	FWork& One = Works[Index];
	if (One.State != Waiting) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector At = One.Plan.At;
	One.Clock = -More;
	One.Beat = 0.f;
	GloamTell::PlaceBegan(this, One.Plan);
	switch (One.Plan.Kind)
	{
	case EGloamWork::Chandelier:
		One.State = Warned;
		if (Fx)
		{
			One.Pool = Fx->WarnCircle(At, One.Plan.Reach, 0.75f + More);
			Fx->Motes(EGloamMote::Dust, At + FVector(0.0, 0.0, 380.0), -FVector::UpVector, 16, 120.f, 0.7f);
			Fx->Cue(EGloamCue::HazardWarn, At, 0.8f);
		}
		break;
	case EGloamWork::Vent:
		One.State = Running;
		One.Beat = 0.25f * (Index % 4);     // one after the other, so there is a way through
		break;
	case EGloamWork::Lift:
		One.State = Running;
		if (Fx) { Fx->Cue(EGloamCue::DoorGrind, At, 0.8f); }
		break;
	default:
		break;
	}
}

void AGloamSetPieces::TickBarrel(FWork& One, float DeltaTime)
{
	using namespace GloamSetPiecesLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	One.Speed = FMath::Max(0.f, One.Speed - 230.f * DeltaTime);
	const FVector Next = One.Now + One.Way * One.Speed * DeltaTime;
	One.Clock += DeltaTime;
	const bool bStopped = One.Speed < 60.f || !Mode->Flow.IsFree(Next + One.Way * 48.0, 6.f) || !Mode->Flow.IsLineClear(One.Now, Next + One.Way * 48.0);
	if (!bStopped)
	{
		One.Now = Next;
		// Lying across its way and turning over it.
		const FQuat Lying = FRotationMatrix::MakeFromZX(FVector::CrossProduct(FVector::UpVector, One.Way), One.Way).ToQuat();
		const FQuat Spin(FVector::CrossProduct(FVector::UpVector, One.Way), static_cast<double>(One.Clock) * 9.0 * (One.Speed / 980.0));
		One.Seat->SetRelativeLocationAndRotation(One.Now + FVector(0.0, 0.0, 51.0), Spin * Lying);
		Hurt(One.Now, 62.f, 0.f, 1.9f, EGloamElement::Force, 620.f, &One);
		// It knocks over what stands in the way.
		for (int32 Index = 0; Index < Works.Num(); ++Index)
		{
			if (&Works[Index] != &One && Works[Index].State == Waiting && IsStruck(Works[Index].Plan.Kind)
				&& FVector::DistSquared2D(Works[Index].Plan.At, One.Now) < FMath::Square(110.0 + SolidOf(Works[Index].Plan.Kind).X * 0.5)) { Hit(Index, One.Way); }
		}
		return;
	}
	One.State = Spent;
	Hide(One);
	// Over the rim of a hole: it bursts on the level below, where it falls on somebody's head.
	FVector Below;
	const bool bFell = AGloamLevelsKeeper::FallsDown(this, One.Now + One.Way * 90.0, Below);
	if (bFell) { One.Now = Below; }
	Hurt(One.Now, bFell ? 230.f : 150.f, 0.f, bFell ? 2.4f : 1.f, EGloamElement::Force, 300.f);
	if (Fx)
	{
		Fx->Motes(EGloamMote::Splinter, One.Now + FVector(0.0, 0.0, 55.0), One.Way * 0.4 + FVector(0.0, 0.0, 1.0), 30, 420.f, 0.8f, 1.3f);
		Fx->Cue(EGloamCue::SmashWood, One.Now, 0.8f);
	}
	Mode->ThingBroke(One.Now, EGloamBreakable::Crate, false, true);
}

void AGloamSetPieces::TickLift(FWork& One, float DeltaTime)
{
	using namespace GloamSetPiecesLocal;
	// Up and out of sight, a pause, then down again with whoever was waiting for it.
	constexpr float Up = 1.6f;
	constexpr float Gone = 1.4f;
	constexpr float Down = 1.8f;
	UGloamFx* Fx = UGloamFx::Get(this);
	One.Clock += DeltaTime;
	const FVector At = One.Plan.At;
	float Height = 3.f;
	if (One.Clock < Up) { Height += LiftHigh * FMath::Square(One.Clock / Up); }
	else if (One.Clock < Up + Gone) { Height += LiftHigh; One.Body->SetVisibility(false); }
	else
	{
		const float Share = FMath::Clamp((One.Clock - Up - Gone) / Down, 0.f, 1.f);
		Height += LiftHigh * FMath::Square(1.f - Share);
		One.Body->SetVisibility(true);
		if (One.Beat <= 0.f)
		{
			One.Beat = 1.f;
			if (Fx) { Fx->WarnCircle(At, One.Plan.Reach, Down); Fx->Cue(EGloamCue::DoorGrind, At, 0.65f); }
		}
		if (Share >= 1.f)
		{
			One.State = Spent;
			Height = 3.f;
			Hurt(At, One.Plan.Reach * 0.8f, 1.f, 1.5f, EGloamElement::Force, 500.f);
			if (Fx)
			{
				Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 40, 320.f, 1.f, 1.8f);
				Fx->Cue(EGloamCue::ChandelierFall, At, 0.7f);
			}
			Mode->SpawnPack(At, 60.f, 330.f, 4.f, true);
			Mode->PlaceChest(At, 2, EGloamRarity::Etched);
		}
	}
	One.Seat->SetRelativeLocation(FVector(At.X, At.Y, Height));
}

void AGloamSetPieces::TickLight(FWork& One, float DeltaTime, const AGloamWizard* Hero)
{
	using namespace GloamSetPiecesLocal;
	One.Clock += DeltaTime;
	const float Yaw = FMath::Fmod(One.Clock * 46.f, 360.f);
	const FVector Way = Round(Yaw, 1.0);
	// One lamp serves them all; two of these rooms are never on the screen together.
	if (FVector::DistSquared2D(One.Plan.At, Hero->GetActorLocation()) < FMath::Square(2000.0))
	{
		Beam->SetVisibility(true);
		Beam->SetRelativeLocationAndRotation(One.Plan.At + FVector(0.0, 0.0, 268.0) + Way * 60.0, FRotator(-17.f, Yaw, 0.f));
	}
	One.Beat -= DeltaTime;
	if (One.Beat > 0.f) { return; }
	One.Beat = 0.12f;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBoss() || Foe->IsBuried()) { continue; }
		const FVector Off = Flat(Foe->GetActorLocation() - One.Plan.At);
		const double Away = Off.Size();
		if (Away > One.Plan.Reach || Away < 1.0 || (Off / Away | Way) < 0.975) { continue; }
		if (Foe->IsRootedNow() || !Mode->Flow.IsLineClear(One.Plan.At + Way * 110.0, Foe->GetActorLocation())) { continue; }
		GloamTell::PlaceCaught(this, One.Plan, Foe);
		const float More = GloamBook::PlaceStrength(this, EGloamWork::TurnLight);
		Foe->Root(0.9f * More);
		Foe->Weaken(0.35f * More, 2.f);
	}
}

void AGloamSetPieces::SetStage(int32 Wanted)
{
	if (Wanted <= Stage || bQuiet) { return; }
	Stage = FMath::Min(Wanted, 2);
	ArenaClock = 1.2f;
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (UGloamFx* Fx = Hero ? UGloamFx::Get(this) : nullptr) { Fx->Cue(EGloamCue::DoorGrind, Hero->GetActorLocation(), 0.6f); }
	// One chandelier each time, and half of the barrels.
	bool bFell = false;
	int32 Barrels = 0;
	for (int32 Index = 0; Index < Works.Num(); ++Index)
	{
		if (Works[Index].State != GloamSetPiecesLocal::Waiting) { continue; }
		if (Works[Index].Plan.Kind == EGloamWork::Chandelier && (!bFell || (Stage == 2 && Boss == EGloamFoeKind::ChoirmasterEbb))) { Trigger(Index, GloamArenas::DropMore); GloamTell::PlaceNotByHero(this, Works[Index].Plan); bFell = true; }
		if (Works[Index].Plan.Kind == EGloamWork::OilBarrel && Boss == EGloamFoeKind::Lampwright && Barrels++ < 2) { Hit(Index, FVector::ForwardVector, GloamArenas::FuseMore); GloamTell::PlaceNotByHero(this, Works[Index].Plan); }
	}
}

void AGloamSetPieces::Quiet()
{
	bQuiet = true;
	UGloamFx* Fx = UGloamFx::Get(this);
	for (FWork& One : Works)
	{
		if (One.Plan.Kind != EGloamWork::ArenaSpot && One.Plan.Kind != EGloamWork::Vent) { continue; }
		if (Fx && One.State == GloamSetPiecesLocal::Warned) { Fx->CancelWarning(One.Pool); }
		One.State = GloamSetPiecesLocal::Spent;
	}
}

// Every few seconds some of the marked places go off. Always one near the hero, so standing still is never the answer.
void AGloamSetPieces::TickArena(float DeltaTime, const AGloamWizard* Hero)
{
	using namespace GloamSetPiecesLocal;
	if (Stage == 0 || bQuiet || !Hero->IsUp()) { return; }
	ArenaClock -= DeltaTime * GloamArenas::SpotPace(this);           // the state of the region holds here too
	if (ArenaClock > 0.f) { return; }
	ArenaClock = Stage == 1 ? 6.5f : 4.6f;
	TArray<int32, TInlineAllocator<8>> Ready;
	for (int32 Index = 0; Index < Works.Num(); ++Index)
	{
		if (Works[Index].Plan.Kind == EGloamWork::ArenaSpot && Works[Index].State == Waiting) { Ready.Add(Index); }
	}
	const FVector Here = Hero->GetActorLocation();
	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 Left = Stage + 1; Left > 0 && Ready.Num() > 0; --Left)
	{
		int32 Pick = Dice.RandRange(0, Ready.Num() - 1);
		if (Left == Stage + 1)
		{
			for (int32 Index = 0; Index < Ready.Num(); ++Index)
			{
				if (FVector::DistSquared2D(Works[Ready[Index]].Plan.At, Here) < FVector::DistSquared2D(Works[Ready[Pick]].Plan.At, Here)) { Pick = Index; }
			}
		}
		FWork& One = Works[Ready[Pick]];
		Ready.RemoveAtSwap(Pick);
		One.State = Warned;
		One.Clock = 0.f;
		if (Fx)
		{
			One.Pool = Fx->WarnCircle(One.Plan.At, One.Plan.Reach, 1.15f);
			Fx->Cue(EGloamCue::HazardWarn, One.Plan.At, 0.9f);
		}
	}
}

void AGloamSetPieces::ArenaStrike(FWork& One)
{
	EGloamElement Element = EGloamElement::Force;
	EGloamMote Mote = EGloamMote::Dust;
	EGloamCue Sound = EGloamCue::HazardHit;
	switch (Boss)
	{
	case EGloamFoeKind::Underbloom:     Element = EGloamElement::Brine; Mote = EGloamMote::Spore; break;
	case EGloamFoeKind::Lampwright:     Element = EGloamElement::Ember; Mote = EGloamMote::Ember; break;
	case EGloamFoeKind::MotherNacre:    Element = EGloamElement::Volt;  Mote = EGloamMote::Glint; break;
	case EGloamFoeKind::ChoirmasterEbb: Element = EGloamElement::Brine; Mote = EGloamMote::Splash; break;
	case EGloamFoeKind::OrphanEngine:   Element = EGloamElement::Ember; Mote = EGloamMote::Steam; break;
	case EGloamFoeKind::MayorOfTin:     Element = EGloamElement::Volt;  Mote = EGloamMote::Spark; Sound = EGloamCue::CoilHum; break;
	case EGloamFoeKind::TheDream:       Mote = EGloamMote::Feather; Sound = EGloamCue::OmenToll; break;
	default:                            Sound = EGloamCue::ChandelierFall; break;
	}
	if (const auto* Gate = GloamGatekeepers::Find(Boss))
	{
		Element = Gate->Element;
		Mote = Gate->Mote;
		if (Element == EGloamElement::Volt) { Sound = EGloamCue::CoilHum; }
		if (Element == EGloamElement::Brine) { Sound = EGloamCue::IceCrack; }
	}
	// The boss knows its own room: only the hero's side is hurt here.
	Hurt(One.Plan.At, One.Plan.Reach, 1.35f, 0.f, Element, 260.f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(One.Plan.At + FVector(0.0, 0.0, 30.0), One.Plan.Reach, Element, 0.8f);
		Fx->Motes(Mote, One.Plan.At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 36, 640.f, 0.35f, 1.6f);
		Fx->Cue(Sound, One.Plan.At, 0.9f);
	}
}

void AGloamSetPieces::TickOne(int32 Index, float DeltaTime, const AGloamWizard* Hero)
{
	using namespace GloamSetPiecesLocal;
	FWork& One = Works[Index];
	const EGloamWork Kind = One.Plan.Kind;
	const FVector At = One.Plan.At;
	UGloamFx* Fx = UGloamFx::Get(this);
	TGuardValue<int32> Whose(Telling, Index);


	if (Kind == EGloamWork::Chandelier && One.State <= Warned)
	{
		// Out of the picture while it would hang between the hero and the camera.
		const FVector2D Off = FVector2D(At) - FVector2D(Hero->GetActorLocation());
		const FVector2D Toward(-UE_DOUBLE_INV_SQRT_2, -UE_DOUBLE_INV_SQRT_2);
		const double Along = Off | Toward;
		const bool bHides = Along > 60.0 && Along < 560.0 && FMath::Abs(Off ^ Toward) < 190.0;
		const float Goal = bHides && One.State == Waiting ? 900.f : 0.f;
		One.Lift = FMath::FInterpConstantTo(One.Lift, Goal, DeltaTime, 2400.f);
		if (One.State == Waiting && One.Seat)
		{
			const float Sway = 1.6f * FMath::Sin(One.Clock * 0.9f);
			One.Clock += DeltaTime;
			One.Seat->SetRelativeLocationAndRotation(At + FVector(0.0, 0.0, HangTop + One.Lift), FRotator(Sway, One.Plan.Yaw, Sway * 0.6f));
		}
	}

	switch (Kind)
	{
	case EGloamWork::OilBarrel:
		if (One.State == Warned)
		{
			One.Clock += DeltaTime;
			if (One.Clock < 0.5f) { break; }
			One.State = Running;
			One.Clock = 0.f;
			One.Beat = 0.5f;
			Free(One);
			Hide(One);
			Hurt(At, FireReach, 1.3f, 2.4f, EGloamElement::Ember, 380.f);
			if (Fx)
			{
				Fx->Burst(At + FVector(0.0, 0.0, 60.0), FireReach, EGloamElement::Ember, 1.2f);
				One.Pool = Fx->Pool(At, FireReach * 0.85f, FireSeconds, EGloamElement::Ember);
				Fx->Scar(At, FireReach, EGloamElement::Ember);
				Fx->Haze(At, FireReach, FireSeconds);
				Fx->Cue(EGloamCue::HazardHit, At, 0.7f);
			}
			Mode->ThingBroke(At, EGloamBreakable::Crate, false, true);
			// Oil lights oil.
			for (int32 Other = 0; Other < Works.Num(); ++Other)
			{
				if (Works[Other].State == Waiting && Works[Other].Plan.Kind == EGloamWork::OilBarrel && FVector::DistSquared2D(Works[Other].Plan.At, At) < FMath::Square(420.0)) { Hit(Other, FVector::ForwardVector, Boss == EGloamFoeKind::Lampwright ? GloamArenas::FuseMore : 0.f); }
			}
		}
		else if (One.State == Running)
		{
			One.Clock += DeltaTime;
			One.Beat -= DeltaTime;
			if (One.Beat <= 0.f) { One.Beat = 0.5f; Hurt(At, FireReach * 0.85f, 0.35f, 0.5f, EGloamElement::Ember, 0.f); }
			if (One.Clock >= FireSeconds) { One.State = Spent; }
		}
		break;

	case EGloamWork::RollBarrel:
		if (One.State == Running) { TickBarrel(One, DeltaTime); }
		break;

	case EGloamWork::BookTower:
		if (One.State != Warned && One.State != Running) { break; }
		One.Clock += DeltaTime;
		if (One.State == Warned && One.Clock >= 0.15f) { One.State = Running; Free(One); }
		if (One.State == Running && One.Seat)
		{
			const float Share = FMath::Clamp((One.Clock - 0.15f) / 0.35f, 0.f, 1.f);
			const FQuat Tip(FVector::CrossProduct(FVector::UpVector, One.Way), FMath::DegreesToRadians(86.0) * Share * Share);
			One.Seat->SetRelativeLocationAndRotation(At + One.Way * (40.0 * Share) + FVector(0.0, 0.0, 30.0 * Share), Tip * FRotator(0.f, One.Plan.Yaw, 0.f).Quaternion());
			if (Share >= 1.f)
			{
				One.State = Spent;
				Hide(One);
				for (const double Away : { 110.0, 260.0 }) { Hurt(At + One.Way * Away, 105.f, 0.7f, 2.2f, EGloamElement::Force, 260.f); }
				if (Fx)
				{
					Fx->Motes(EGloamMote::Page, At + One.Way * 190.0 + FVector(0.0, 0.0, 40.0), FVector::UpVector, 60, 380.f, 0.9f, 1.4f);
					Fx->Motes(EGloamMote::Dust, At + One.Way * 190.0, FVector::UpVector, 24, 180.f, 1.f, 1.6f);
					Fx->Cue(EGloamCue::SmashWood, At, 0.6f);
				}
				Mode->ThingBroke(At + One.Way * 190.0, EGloamBreakable::Native, false, true);
			}
		}
		break;

	case EGloamWork::InkVat:
		// Whoever wades through it is slow for a while. The hero can walk round.
		if (One.State != Running) { break; }
		One.Clock += DeltaTime;
		One.Beat -= DeltaTime;
		if (One.Beat <= 0.f) { One.Beat = 0.6f; Hurt(At, InkReach, 0.f, 0.3f, EGloamElement::Brine, 0.f); }
		if (One.Clock >= InkSeconds) { One.State = Spent; }
		break;

	case EGloamWork::Chandelier:
	{
		if (One.State != Warned && One.State != Running) { break; }
		One.Clock += DeltaTime;
		constexpr float Fuse = 0.55f;
		constexpr float Drop = 0.20f;
		if (One.Clock < Fuse || !One.Seat) { break; }
		One.State = Running;
		const float Share = FMath::Clamp((One.Clock - Fuse) / Drop, 0.f, 1.f);
		One.Seat->SetRelativeLocationAndRotation(At + FVector(0.0, 0.0, FMath::Lerp(HangTop, 92.f, Share * Share)), FRotator(7.f * Share, One.Plan.Yaw, 5.f * Share));
		if (Share < 1.f) { break; }
		One.State = Spent;
		if (GloamDebris::ShatterPart(One.Body, FVector::UpVector, 1.1f)) { One.Body->SetVisibility(false); }
		One.Seat->SetRelativeScale3D(FVector(1.0, 1.0, 0.6));      // a heap of brass that can be stepped over
		Hurt(At, One.Plan.Reach, 1.7f, 4.f, EGloamElement::Force, 420.f);
		if (Fx)
		{
			Fx->Burst(At + FVector(0.0, 0.0, 40.0), One.Plan.Reach, EGloamElement::Ember, 0.9f);
			Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 46, 520.f, 0.9f, 1.2f, FLinearColor(1.f, 0.8f, 0.45f));
			Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 26, 240.f, 1.f, 1.7f);
			Fx->Scar(At, One.Plan.Reach, EGloamElement::Force);
			Fx->Cue(EGloamCue::ChandelierFall, At);
		}
		break;
	}

	case EGloamWork::VoltCoil:
		if (One.State == Warned)
		{
			One.Clock += DeltaTime;
			if (One.Clock < 0.8f) { break; }
			One.State = Running;
			One.Clock = 0.f;
			Hurt(At, One.Plan.Reach, 1.1f, 2.6f, EGloamElement::Volt, 0.f);
			if (Fx)
			{
				const FVector Tip = At + FVector(0.0, 0.0, 150.0);
				for (int32 Arm = 0; Arm < 6; ++Arm) { Fx->Beam(Tip, At + Round(60.f * Arm + 17.f, One.Plan.Reach * 0.8) + FVector(0.0, 0.0, 8.0), 9.f, 0.3f, EGloamElement::Volt); }
				Fx->Ring(At, One.Plan.Reach, 0.35f, EGloamElement::Volt);
				Fx->Cue(EGloamCue::HazardHit, At, 1.2f);
			}
		}
		else if (One.State == Running)
		{
			One.Clock += DeltaTime;
			if (One.Clock >= 5.f) { One.State = Waiting; }        // it fills again
		}
		break;

	case EGloamWork::Vent:
		if (One.State != Running) { break; }
		One.Clock += DeltaTime;
		One.Beat -= DeltaTime;
		if (One.Beat <= 0.f && One.Speed <= 0.f)
		{
			if (One.Clock >= SteamSeconds) { One.State = Waiting; break; }
			One.Speed = 1.f;                // a jet is on its way
			One.Beat = 0.6f;
			if (Fx) { One.Pool = Fx->WarnCircle(At, One.Plan.Reach, 0.6f); }
		}
		else if (One.Beat <= 0.f)
		{
			One.Speed = 0.f;
			One.Beat = 0.7f;
			Hurt(At, One.Plan.Reach, 0.9f, 1.7f, EGloamElement::Ember, 300.f);
			if (Fx)
			{
				Fx->Motes(EGloamMote::Steam, At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 38, 760.f, 0.16f, 2.1f);
				Fx->Cue(EGloamCue::HazardHit, At, 0.9f);
			}
		}
		break;

	case EGloamWork::Lift:
		if (One.State == Running && One.Seat && One.Body) { TickLift(One, DeltaTime); }
		break;

	case EGloamWork::TurnLight:
		TickLight(One, DeltaTime, Hero);
		break;

	case EGloamWork::TiltRaft:
	{
		// It gives a little under the hero's weight.
		const FVector Off = Flat(Hero->GetActorLocation() - At);
		const bool bOn = FMath::Abs(Off.X) < 390.0 && FMath::Abs(Off.Y) < 390.0;
		One.Clock += DeltaTime;
		if (bOn && One.Beat <= 0.f) { One.Beat = 1.f; GloamTell::PlaceBegan(this, One.Plan); }      // once a floor
		const FVector Goal = bOn ? Off / 390.0 : FVector::ZeroVector;
		One.Way = FMath::VInterpTo(One.Way, Goal, DeltaTime, 2.2f);
		if (One.Seat) { One.Seat->SetRelativeRotation(FRotator(-1.1 * One.Way.X + 0.35 * FMath::Sin(One.Clock * 1.1f), 0.0, 1.1 * One.Way.Y + 0.3 * FMath::Sin(One.Clock * 0.8f + 1.f))); }
		break;
	}

	case EGloamWork::ArenaSpot:
		if (One.State != Warned) { break; }
		One.Clock += DeltaTime;
		if (One.Clock < 1.15f) { break; }
		One.State = Waiting;
		ArenaStrike(One);
		break;

	case EGloamWork::Valve:
	case EGloamWork::Organ:
		// Both can be used again after a rest.
		if (One.State != Running) { break; }
		One.Clock += DeltaTime;
		if (One.Clock >= (Kind == EGloamWork::Valve ? 14.f : 45.f))
		{
			One.State = Waiting;
			if (AGloamUsable* Thing = One.Handle.Get()) { Thing->ShutLid(); Thing->SetReady(true); }
		}
		break;

	default:
		break;
	}
}

void AGloamSetPieces::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Hero || !Mode->IsFloorReady()) { return; }
	const FVector Here = Hero->GetActorLocation();
	bool bBeam = false;
	const bool bHaze = (HazeClock -= DeltaTime) <= 0.f;
	if (bHaze) { HazeClock = 2.f; }
	UGloamFx* Fx = bHaze ? UGloamFx::Get(this) : nullptr;
	for (int32 Index = 0; Index < Works.Num(); ++Index)
	{
		const FWork& One = Works[Index];
		const double Far = FVector::DistSquared2D(One.Plan.At, Here);
		bBeam |= One.Plan.Kind == EGloamWork::TurnLight && Far < FMath::Square(2000.0);
		if (Fx && One.Plan.Kind == EGloamWork::Vent && One.State == GloamSetPiecesLocal::Running && Far < FMath::Square(1500.0)) { Fx->Haze(One.Plan.At + FVector(0.0, 0.0, 80.0), 160.f, 3.f); }
		// What has begun is finished; what waits far away costs nothing.
		if (One.State == GloamSetPiecesLocal::Spent || (One.State == GloamSetPiecesLocal::Waiting && Far > FMath::Square(double(GloamSetPiecesLocal::Awake)))) { continue; }
		TickOne(Index, DeltaTime, Hero);
	}
	if (!bBeam && Beam->IsVisible()) { Beam->SetVisibility(false); }
	if (Boss != EGloamFoeKind::Count) { TickArena(DeltaTime, Hero); }
}

#undef LOCTEXT_NAMESPACE
