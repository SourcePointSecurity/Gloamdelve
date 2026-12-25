#include "GloamPieceRules.h"

#include "GloamFlowGrid.h"
#include "GloamRecipes.h"
#include "GloamSetPieces.h"

namespace GloamPieceRulesLocal
{
	using S = EGloamPieceShape;
	using E = EGloamElement;

	// Id, shape, warn, act, rest, uses, foe, hero, reach, length, push, element, strikes, mesh now, mesh wanted, size of the body.
	const FGloamPieceRow AllRows[] =
	{
		// The machines of F1. Alone they do something small to the room; F1 hears of every use and changes the floor.
		{ TEXT("SluiceGate"),   S::Line,   1.3f, 2.0f, 15.f, 0, 2.0f, 1.0f, 150.f,  900.f, 700.f, E::Brine, true,  TEXT("SM_VaultDoor"),     TEXT("SM_Piece_SluiceGate"),   FVector(60.0, 400.0, 320.0) },
		{ TEXT("Furnace"),      S::Circle, 1.4f, 4.0f, 15.f, 0, 2.4f, 1.2f, 320.f,    0.f,   0.f, E::Ember, true,  TEXT("SM_Moor_Forge"),    TEXT("SM_Piece_Furnace"),      FVector(200.0, 260.0, 240.0) },
		{ TEXT("GreatFan"),     S::Line,   1.2f, 3.0f, 15.f, 0, 2.0f, 0.8f, 190.f, 1100.f, 900.f, E::Force, true,  TEXT("SM_Gears"),         TEXT("SM_Piece_GreatFan"),     FVector(60.0, 340.0, 320.0) },
		// The ways of D1.
		{ TEXT("WindingStair"), S::None,   0.f,  0.f,   1.f, 0, 0.f,  0.f,   0.f,    0.f,   0.f, E::Force, false, TEXT("SM_DescentHatch"),  TEXT("SM_Piece_WindingStair"), FVector::ZeroVector },
		{ TEXT("LadderWell"),   S::None,   0.f,  0.f,   1.f, 0, 0.f,  0.f,   0.f,    0.f,   0.f, E::Force, false, TEXT("SM_DescentHatch"),  TEXT("SM_Piece_LadderWell"),   FVector::ZeroVector },
		{ TEXT("Hole"),         S::None,   0.f,  0.f,   1.f, 0, 0.f,  0.f,   0.f,    0.f,   0.f, E::Force, false, TEXT("SM_SiltMound"),     TEXT("SM_Piece_Hole"),         FVector::ZeroVector },
		{ TEXT("GreatScale"),   S::Circle, 1.0f, 1.0f, 10.f, 0, 2.2f, 1.0f, 170.f,    0.f, 300.f, E::Force, true,  TEXT("SM_Pillar"),        TEXT("SM_Piece_ScalePost"),    FVector(90.0, 90.0, 320.0) },
		{ TEXT("Slipway"),      S::Line,   1.3f, 2.2f,  0.f, 1, 4.0f, 1.8f, 120.f, 2000.f, 900.f, E::Force, true,  TEXT("SM_Moor_Boat"),     TEXT("SM_Piece_Hull"),         FVector(460.0, 180.0, 130.0) },
		{ TEXT("BellFoundry"),  S::Line,   1.2f, 4.0f, 14.f, 0, 3.0f, 1.6f,  70.f, 1000.f,   0.f, E::Ember, true,  TEXT("SM_InkVat"),        TEXT("SM_Piece_Crucible"),     FVector(220.0, 220.0, 130.0) },
		{ TEXT("RockingCrane"), S::Spots,  1.2f, 1.6f,  8.f, 0, 3.0f, 1.5f, 150.f,  380.f, 800.f, E::Force, true,  TEXT("SM_Moor_Gantry"),   TEXT("SM_Piece_CraneMast"),    FVector(120.0, 120.0, 300.0) },
		{ TEXT("NetYard"),      S::Circle, 1.3f, 3.0f, 20.f, 0, 0.f,  0.f,  320.f,    0.f,   0.f, E::Force, false, TEXT("SM_Moor_Nets"),     TEXT("SM_Piece_DropNet"),      FVector::ZeroVector },
		{ TEXT("RopeBridge"),   S::Circle, 1.0f, 0.6f, 20.f, 0, 4.0f, 1.5f, 200.f,    0.f,   0.f, E::Force, true,  TEXT("SM_Moor_RaftWorn"), TEXT("SM_Piece_RopeBridge"),   FVector::ZeroVector },
		{ TEXT("GrainSilo"),    S::Circle, 1.1f, 14.f,  0.f, 1, 2.0f, 0.8f, 260.f,    0.f,   0.f, E::Force, true,  TEXT("SM_OilBarrel"),  TEXT("SM_Piece_GrainSilo"),    FVector(160.0, 160.0, 260.0) },
		{ TEXT("Skylight"),     S::Circle, 1.2f, 25.f,  0.f, 1, 2.0f, 1.0f, 300.f,    0.f,   0.f, E::Force, true,  TEXT("SM_HazardShards"),  TEXT("SM_Piece_SkylightFrame"), FVector::ZeroVector },
		{ TEXT("StackedCages"), S::None,   1.0f, 12.f,  0.f, 1, 0.f,  0.f,    0.f,    0.f,   0.f, E::Force, false, TEXT("SM_BeastNest"), TEXT("SM_Piece_StackedCages"), FVector(240.0, 160.0, 200.0) },
		{ TEXT("DryDock"),      S::None,   1.5f, 3.0f, 15.f, 0, 0.f,  0.f,    0.f,    0.f, 120.f, E::Brine, false, TEXT("SM_ValveWheel"),    TEXT("SM_Piece_DockGate"),     FVector::ZeroVector },
		{ TEXT("EelRace"),      S::Line,   1.0f, 0.4f, 4.2f, 0, 2.6f, 1.2f,  95.f, 1800.f,   0.f, E::Volt,  true,  TEXT("SM_FloorGrate"),    TEXT("SM_Piece_EelChannel"),   FVector::ZeroVector },
		{ TEXT("LoomHall"),     S::Circle, 1.0f, 0.5f,  0.f, 1, 3.2f, 1.6f, 200.f,    0.f, 400.f, E::Force, true,  TEXT("SM_Moor_Rail"),     TEXT("SM_Piece_Loom"),         FVector(60.0, 220.0, 180.0) },
		{ TEXT("FlowerClock"),  S::None,   0.f,  0.5f,  0.f, 0, 0.f,  0.f,    0.f,    0.f,   0.f, E::Force, false, TEXT("SM_GrowthCluster"), TEXT("SM_Piece_FlowerClock"),  FVector::ZeroVector },
		{ TEXT("KiteLoft"),     S::None,   0.f,  1.5f,  0.f, 1, 0.f,  0.f,    0.f, 3200.f,   0.f, E::Force, false, TEXT("SM_StageCurtain"),  TEXT("SM_Piece_Kite"),         FVector::ZeroVector },
		{ TEXT("LongTable"),    S::Line,   1.0f, 0.8f, 1.5f, 3, 2.2f, 0.9f, 170.f,  560.f, 700.f, E::Force, true,  TEXT("SM_Halls_Table"),   TEXT("SM_Piece_LongTable"),    FVector(110.0, 320.0, 90.0) },
		{ TEXT("WaxWorks"),     S::None,   1.2f, 1.5f,  0.f, 1, 0.f,  0.f,    0.f,    0.f,   0.f, E::Ember, false, TEXT("SM_Halls_Statue"),  TEXT("SM_Piece_WaxFigure"),    FVector(90.0, 90.0, 240.0) },
		{ TEXT("EchoDome"),     S::None,   0.f,  0.7f,  0.f, 0, 0.f,  0.f,  260.f,    0.f,   0.f, E::Force, false, TEXT("SM_ArrivalPlate"),  TEXT("SM_Piece_EchoPlate"),    FVector::ZeroVector },
		{ TEXT("CandleChapel"), S::None,   1.0f, 0.5f,  0.f, 1, 0.f,  0.f,    0.f,    0.f,   0.f, E::Ember, false, TEXT("SM_VigilLamp"),     TEXT("SM_Piece_TallCandle"),   FVector(70.0, 70.0, 200.0) },
	};
	static_assert(UE_ARRAY_COUNT(AllRows) == GloamPieceRules::Count, "One row for each piece");

	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	const float FacingYaw[4] = { 180.f, -90.f, 0.f, 90.f };
	constexpr double Half = GloamConst::CellSize * 0.5;
	const FVector HandleSize(60.0, 60.0, 120.0);

	FVector Flat(const FIntPoint& Way) { return FVector(Way.X, Way.Y, 0.0); }

	// Lays one piece out. Everything it takes from the grid is given back when the piece does not fit after all.
	struct FLayer
	{
		GloamSetPieces::FScene& Scene;
		const FGloamPieceRow& Row;
		const FGloamRoom& Room;
		FGloamSetPlan& Out;
		FGloamPieceWork Work;
		FVector Heart;
		FIntPoint Low, High;                // the straight runs through the middle: Low.X to High.X, Low.Y to High.Y

		FLayer(GloamSetPieces::FScene& InScene, const FGloamPieceRow& InRow, int32 RoomIndex, FGloamSetPlan& InOut)
			: Scene(InScene), Row(InRow), Room(InScene.Plan.Rooms[RoomIndex]), Out(InOut)
		{
			Heart = Scene.Facts.CellToWorld(Room.Centre);
			Work.Id = FName(Row.Id);
			Work.Room = RoomIndex;
			Work.At = Heart;
			Work.To = Heart;
			Low = High = Room.Centre;
			while (IsMine(FIntPoint(Low.X - 1, Room.Centre.Y))) { --Low.X; }
			while (IsMine(FIntPoint(High.X + 1, Room.Centre.Y))) { ++High.X; }
			while (IsMine(FIntPoint(Room.Centre.X, Low.Y - 1))) { --Low.Y; }
			while (IsMine(FIntPoint(Room.Centre.X, High.Y + 1))) { ++High.Y; }
		}

		bool IsMine(const FIntPoint& Cell) const { return Room.Cells.Contains(Cell) && Scene.Plan.IsOpen(Cell); }
		bool IsMine(const FVector& At) const { return IsMine(Scene.Facts.WorldToCell(At)); }
		bool IsDoorway(const FIntPoint& Cell) const
		{
			for (const FIntPoint& Way : Ways) { if (Scene.Plan.At(Cell + Way) == EGloamCell::Passage) { return true; } }
			return false;
		}
		bool IsAlongX() const { return High.X - Low.X >= High.Y - Low.Y; }
		// How far one can go from the middle before the wall: whole cells and the half of the last one.
		double RunTo(const FIntPoint& Way) const
		{
			const int32 Cells = Way.X > 0 ? High.X - Room.Centre.X : Way.X < 0 ? Room.Centre.X - Low.X : Way.Y > 0 ? High.Y - Room.Centre.Y : Room.Centre.Y - Low.Y;
			return Cells * GloamConst::CellSize + Half;
		}
		double Narrow() const { return FMath::Min(FMath::Min(RunTo(Ways[0]), RunTo(Ways[1])), FMath::Min(RunTo(Ways[2]), RunTo(Ways[3]))); }

		bool Claim(const FVector& Size, const FVector& At, float Yaw) { return IsMine(At) && GloamSetPieces::Claim(Scene, Size, At, Yaw); }
		void Take(const FVector& At) { Scene.Taken.Add(Scene.Facts.WorldToCell(At)); }
		void Thing(const TCHAR* Mesh, const FVector& Size, const FVector& At, float Yaw, const FVector& Scale = FVector::OneVector, bool bSolid = false, bool bHangs = false)
		{
			FGloamSetThing& Made = Out.Things.AddDefaulted_GetRef();
			Made.Mesh = Mesh;
			Made.At = At;
			Made.Yaw = Yaw;
			Made.Scale = Scale;
			Made.Size = Size;
			Made.bSolid = bSolid;
			Made.bHangs = bHangs;
		}
		void Glow(const FVector& At, float Candela, float Radius) { Out.Glows.Add({ At, Candela, Radius }); }

		// Nothing solid may be put into the way of what moves here later.
		void KeepLine(const FVector& From, const FVector& To, double Wide)
		{
			const FVector Way = To - From;
			const FVector Side = FVector(-Way.Y, Way.X, 0.0).GetSafeNormal();
			const int32 Steps = FMath::Max(1, FMath::CeilToInt32(Way.Size2D() / 150.0));
			for (int32 Step = 0; Step <= Steps; ++Step) { for (const double Off : { -Wide, 0.0, Wide }) { KeepAt(From + Way * (double(Step) / Steps) + Side * Off); } }
		}
		void KeepAt(const FVector& At)
		{
			const FIntPoint Cell = Scene.Facts.WorldToCell(At);
			if (IsMine(Cell)) { Scene.KeepOpen.Add(Cell); }
		}
		void KeepCircle(const FVector& At, double Reach)
		{
			KeepAt(At);
			for (int32 Index = 0; Index < 8; ++Index) { KeepAt(At + FRotator(0.f, 45.f * Index, 0.f).Vector() * Reach); }
		}

		// Whether a hero can come to an arm's length of this from a cell beside it, with all that stands here so far.
		bool CanComeTo(const FVector& At) const
		{
			const FIntPoint Cell = Scene.Facts.WorldToCell(At);
			for (const FIntPoint& Way : Ways)
			{
				if (!Scene.Plan.IsOpen(Cell + Way) || Scene.Grid.StepsAt(Cell + Way) == MAX_int32) { continue; }
				const FVector From = Scene.Facts.CellToWorld(Cell + Way);
				const FVector Gap(At.X - From.X, At.Y - From.Y, 0.0);
				bool bFree = true;
				for (double Step = 0.0; bFree && Step <= Gap.Size2D() - 120.0; Step += 40.0) { bFree = Scene.Grid.IsFree(From + Gap.GetSafeNormal2D() * Step, 34.f); }
				if (bFree) { return true; }
			}
			return false;
		}

		// A lever: at a wall, as near to Near as it can be but not inside the blow, else free in the room.
		bool Handle(const FVector& Near, double Least)
		{
			Scene.Grid.FlowFrom(Scene.Facts.Start);
			struct FSpot { FVector At; float Yaw; double Far; };
			TArray<FSpot> Spots;
			for (const FIntPoint& Cell : Room.Cells)
			{
				if (!IsMine(Cell) || Scene.Taken.Contains(Cell) || Scene.KeepOpen.Contains(Cell) || IsDoorway(Cell)) { continue; }
				for (int32 Side = 0; Side < 4; ++Side)
				{
					if (Scene.Plan.At(Cell + Ways[Side]) != EGloamCell::Void) { continue; }
					const FVector At = Scene.Facts.CellToWorld(Cell) + Flat(Ways[Side]) * (Half - 12.0 - HandleSize.X * 0.5);
					Spots.Add({ At, FacingYaw[Side], FVector::Dist2D(At, Near) + (Side < 2 ? 0.0 : 150.0) });     // the tall walls show it better
					break;
				}
				Spots.Add({ Scene.Facts.CellToWorld(Cell), 225.f, FVector::Dist2D(Scene.Facts.CellToWorld(Cell), Near) + 900.0 });
			}
			Spots.StableSort([](const FSpot& A, const FSpot& B) { return A.Far < B.Far; });
			for (int32 Turn = 0; Turn < 2; ++Turn)
			{
				for (const FSpot& Spot : Spots)
				{
					// First only places outside the blow; in a small room the hero has to step away after pulling, for which the warning is long enough.
					if ((Turn == 0 && DistToBlow(Spot.At) < Least) || !CanComeTo(Spot.At) || !Claim(HandleSize, Spot.At, Spot.Yaw)) { continue; }
					Work.HandleAt = Spot.At;
					Work.HandleYaw = Spot.Yaw;
					Work.bHandle = true;
					Take(Spot.At);
					const FIntPoint Cell = Scene.Facts.WorldToCell(Spot.At);
					for (const FIntPoint& Way : Ways) { Scene.KeepOpen.Add(Cell + Way); }
					return true;
				}
			}
			return false;
		}
		double DistToBlow(const FVector& At) const
		{
			if (Row.Shape == EGloamPieceShape::Line) { return FMath::PointDistToSegment(At, Work.At, Work.To); }
			double Best = FVector::Dist2D(At, Work.At);
			for (const FVector& Spot : Work.Spots) { Best = FMath::Min(Best, FVector::Dist2D(At, Spot)); }
			return Best;
		}

		// Places around the middle, as far out as the room allows, each on its own cell.
		int32 Circle(int32 Count, double Away, const FVector& Size, TArray<FVector>& Into)
		{
			const float Turn = Scene.Dice.FRandRange(0.f, 360.f);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float Angle = Turn + 360.f * Index / Count;
				for (double Try = Away; Try > 200.0; Try -= 90.0)
				{
					const FVector At = Heart + FRotator(0.f, Angle, 0.f).Vector() * Try;
					const FIntPoint Cell = Scene.Facts.WorldToCell(At);
					if (!IsMine(Cell) || Scene.Taken.Contains(Cell) || IsDoorway(Cell) || (!Size.IsZero() && !Claim(Size, At, Angle + 180.f))) { continue; }
					Scene.Taken.Add(Cell);
					Into.Add(At);
					break;
				}
			}
			return Into.Num();
		}

		// A line through the middle, from wall to wall, as long as the row allows. Four ways: along the longer side first, either way round.
		void LineThrough(double Margin, double Longest, int32 Try = 0)
		{
			const bool bX = IsAlongX() == (Try < 2);
			const FVector Axis = bX ? FVector(1.0, 0.0, 0.0) : FVector(0.0, 1.0, 0.0);
			const double Ahead = RunTo(Ways[bX ? 0 : 1]) - Margin;
			const double Back = RunTo(Ways[bX ? 2 : 3]) - Margin;
			const bool bTurn = Try % 2 != 0;
			Work.At = Heart + Axis * (bTurn ? Ahead : -Back);
			Work.To = Heart + Axis * (bTurn ? -Back : Ahead);
			const FVector Way = (Work.To - Work.At).GetSafeNormal2D();
			if (FVector::Dist2D(Work.At, Work.To) > Longest) { Work.To = Work.At + Way * Longest; }
			Work.Yaw = static_cast<float>(Way.Rotation().Yaw);
		}

		// The same with a body at its beginning. A door or a chest at one end is no reason to give up.
		bool LineWithBody(double Margin, double Longest, double Shortest)
		{
			const int32 First = Scene.Dice.RandRange(0, 1);
			for (int32 Try = 0; Try < 4; ++Try)
			{
				LineThrough(Margin, Longest, Try < 2 ? (Try + First) % 2 : 2 + (Try + First) % 2);
				// A little off the wall if it has to be.
				for (const double Off : { 0.0, 120.0, 240.0 })
				{
					const FVector From = Work.At + (Work.To - Work.At).GetSafeNormal2D() * Off;
					if (FVector::Dist2D(From, Work.To) < Shortest || !Claim(Row.Size, From, Work.Yaw)) { continue; }
					Work.At = From;
					return true;
				}
			}
			return false;
		}

		// Something at a tall wall that blows, pours or runs into the room.
		bool AtWall(const FVector& Size)
		{
			TArray<FIntPoint> Cells = Room.Cells;
			for (int32 Index = Cells.Num() - 1; Index > 0; --Index) { Cells.Swap(Index, Scene.Dice.RandRange(0, Index)); }
			for (int32 Side = 0; Side < 2; ++Side)
			{
				for (const FIntPoint& Cell : Cells)
				{
					if (!IsMine(Cell) || Scene.Taken.Contains(Cell) || IsDoorway(Cell) || Scene.Plan.At(Cell + Ways[Side]) != EGloamCell::Void) { continue; }
					int32 Free = 0;
					while (Free < 6 && IsMine(Cell - Ways[Side] * (Free + 1))) { ++Free; }
					if (Free < 2) { continue; }
					const FVector At = Scene.Facts.CellToWorld(Cell) + Flat(Ways[Side]) * (Half - 12.0 - Size.X * 0.5);
					if (!Claim(Size, At, FacingYaw[Side])) { continue; }
					Take(At);
					Work.At = At;
					Work.Yaw = FacingYaw[Side];
					Work.To = At - Flat(Ways[Side]) * FMath::Min<double>(Row.Length > 0.f ? Row.Length : 400.0, Free * GloamConst::CellSize + Half);
					return true;
				}
			}
			return false;
		}
	};
}

const TArray<FGloamPieceRow>& GloamPieceRules::Rows()
{
	static const TArray<FGloamPieceRow> List(GloamPieceRulesLocal::AllRows, UE_ARRAY_COUNT(GloamPieceRulesLocal::AllRows));
	return List;
}

const FGloamPieceRow* GloamPieceRules::Find(FName Id)
{
	for (const FGloamPieceRow& Row : GloamPieceRulesLocal::AllRows) { if (Id == FName(Row.Id)) { return &Row; } }
	return nullptr;
}

float GloamPieceRules::NeedsWarning(const FGloamPieceRow& Row, float Reach) { return Row.Shape == EGloamPieceShape::None || Reach <= 0.f ? 0.f : LookUp + (Reach + HeroRadius) / WalkSpeed; }

bool GloamPieceRules::IsFlowerOpen(int32 Number, float FloorSeconds) { return FMath::Fmod(FloorSeconds + (Number * 23) % 60, FlowerMinute) >= FlowerMinute - FlowerOpen; }

bool FGloamPieceClock::Start(const FGloamPieceRow& Row)
{
	if (State != EGloamPieceState::Ready || (Row.Uses > 0 && Used >= Row.Uses)) { return false; }
	State = EGloamPieceState::Warned;
	Clock = 0.f;
	++Used;
	return true;
}

uint8 FGloamPieceClock::Step(const FGloamPieceRow& Row, float DeltaTime)
{
	uint8 Events = GloamPieceEvent::None;
	if (State == EGloamPieceState::Warned && Clock <= 0.f) { Events |= GloamPieceEvent::Warns; }
	if (State != EGloamPieceState::Ready && State != EGloamPieceState::Spent) { Clock += FMath::Max(DeltaTime, 0.0001f); }
	// What is left of a frame runs on in the next state, so a hitch neither skips a blow nor makes a warning shorter.
	if (State == EGloamPieceState::Warned && Clock >= Row.Warn) { State = EGloamPieceState::Acting; Clock -= Row.Warn; Events |= GloamPieceEvent::Strikes; }
	if (State == EGloamPieceState::Acting && Clock >= Row.Act)
	{
		Clock -= Row.Act;
		State = Row.Uses > 0 && Used >= Row.Uses ? EGloamPieceState::Spent : EGloamPieceState::Resting;
		Events |= GloamPieceEvent::Ends;
	}
	if (State == EGloamPieceState::Resting && Clock >= Row.Rest) { State = EGloamPieceState::Ready; Clock = 0.f; Events |= GloamPieceEvent::IsBack; }
	return Events;
}

bool GloamPieceRules::Dress(GloamSetPieces::FScene& Scene, int32 RoomIndex, FName Id, FGloamSetPlan& Out, TArray<FGloamPieceWork>& Works)
{
	using namespace GloamPieceRulesLocal;
	const FGloamPieceRow* Found = Find(Id);
	if (!Found || !Scene.Plan.Rooms.IsValidIndex(RoomIndex)) { return false; }
	const FGloamPieceRow& Row = *Found;

	// The grid cannot give single discs back, so the whole room is tried on a copy of what is taken, and undone when it fails.
	const FGloamFlowGrid GridBefore = Scene.Grid;
	const TSet<FIntPoint> TakenBefore = Scene.Taken;
	const TSet<FIntPoint> KeptBefore = Scene.KeepOpen;
	const int32 Things = Out.Things.Num();
	const int32 Glows = Out.Glows.Num();
	const int32 Before = Works.Num();

	FLayer L(Scene, Row, RoomIndex, Out);
	const FGloamRoom& Room = Scene.Plan.Rooms[RoomIndex];
	FGloamPieceWork& Work = L.Work;
	Work.Reach = Row.Reach;
	const FVector Front = FRotator(0.f, 225.f, 0.f).Vector();              // towards the camera
	bool bMade = false;
	const auto IdIs = [&Row](const TCHAR* Name) { return FCString::Strcmp(Row.Id, Name) == 0; };

	if (IdIs(TEXT("SluiceGate")) || IdIs(TEXT("GreatFan")))
	{
		bMade = L.AtWall(Row.Size) && (L.KeepLine(Work.At, Work.To, Row.Reach * 0.6), L.Handle(Work.At, Row.Reach + 60.0));
	}
	else if (IdIs(TEXT("Furnace")))
	{
		if (L.AtWall(Row.Size))
		{
			// The heat comes out of its mouth.
			const FVector Mouth = Work.At + FRotator(0.f, Work.Yaw, 0.f).Vector() * (Row.Size.X * 0.5 + 40.0);
			Work.To = Mouth;
			bMade = L.Handle(Work.At, Row.Reach + 20.0);
			L.Glow(Mouth + FVector(0.0, 0.0, 90.0), 14.f, 650.f);
		}
	}
	else if (IdIs(TEXT("WindingStair")) || IdIs(TEXT("LadderWell")) || IdIs(TEXT("Hole")))
	{
		Work.HandleAt = L.Heart;
		Work.bHandle = true;
		L.KeepCircle(L.Heart, 300.0);
		L.Take(L.Heart);
		L.Glow(L.Heart + FVector(0.0, 0.0, 60.0), 9.f, 520.f);
		bMade = true;
	}
	else if (IdIs(TEXT("GreatScale")))
	{
		// The post in the middle, a pan on each side along the longer way.
		const FVector Axis = L.IsAlongX() ? FVector(1.0, 0.0, 0.0) : FVector(0.0, 1.0, 0.0);
		const double Away = FMath::Min(360.0, FMath::Min(L.RunTo(Ways[L.IsAlongX() ? 0 : 1]), L.RunTo(Ways[L.IsAlongX() ? 2 : 3])) - 170.0);
		if (Away >= 260.0 && L.Claim(Row.Size, L.Heart, 0.f))
		{
			Work.Yaw = L.IsAlongX() ? 0.f : 90.f;
			Work.Spots = { L.Heart + Axis * Away, L.Heart - Axis * Away };
			for (const FVector& Pan : Work.Spots) { L.KeepAt(Pan); L.Take(Pan); }
			L.Take(L.Heart);
			L.Glow(L.Heart + Front * 160.0 + FVector(0.0, 0.0, 150.0), 14.f, 750.f);
			bMade = true;
		}
	}
	else if (IdIs(TEXT("Slipway")))
	{
		if (L.LineWithBody(Row.Size.X * 0.5 + 20.0, Row.Length, 700.0))
		{
			L.KeepLine(Work.At, Work.To, Row.Reach);
			L.Take(Work.At);
			// The chocks are knocked out from the side, beside the bow.
			bMade = L.Handle(Work.At, Row.Reach + 50.0);
		}
	}
	else if (IdIs(TEXT("BellFoundry")))
	{
		if (L.LineWithBody(Row.Size.X * 0.5 + 10.0, Row.Length, 600.0))
		{
			L.KeepLine(Work.At, Work.To, Row.Reach + 40.0);
			L.Take(Work.At);
			L.Glow(Work.At + FVector(0.0, 0.0, 170.0), 16.f, 700.f);
			L.Glow(Work.To + FVector(0.0, 0.0, 60.0), 6.f, 380.f);
			bMade = L.Handle(Work.At, Row.Reach + 60.0);
		}
	}
	else if (IdIs(TEXT("RockingCrane")))
	{
		const double Arm = FMath::Min<double>(Row.Length, L.Narrow() - Row.Reach * 0.55);
		if (Arm >= 260.0 && L.Claim(Row.Size, L.Heart, 0.f))
		{
			// The load hangs on one side and swings round the back to the other.
			const float Turn = 90.f * Scene.Dice.RandRange(0, 3) + 45.f;
			for (int32 Index = 0; Index < 5; ++Index) { Work.Spots.Add(L.Heart + FRotator(0.f, Turn + 45.f * Index, 0.f).Vector() * Arm); }
			for (const FVector& Spot : Work.Spots) { L.KeepAt(Spot); }
			Work.Yaw = Turn;
			L.Take(L.Heart);
			bMade = L.Handle(L.Heart - FRotator(0.f, Turn + 90.f, 0.f).Vector() * 500.0, Row.Reach + 40.0);
		}
	}
	else if (IdIs(TEXT("NetYard")) || IdIs(TEXT("Skylight")) || IdIs(TEXT("GrainSilo")))
	{
		Work.Reach = FMath::Min<float>(Row.Reach, static_cast<float>(L.Narrow() + 60.0));
		bool bStands = true;
		if (!Row.Size.IsZero())
		{
			// The silo stands beside the place where the grain comes down, on the side away from the camera.
			Work.To = L.Heart;
			const FVector Beside = L.Heart - Front * 330.0;
			bStands = L.Claim(Row.Size, Beside, 225.f);
			Work.At = Beside;
			Work.Yaw = 225.f;
			if (bStands) { L.Take(Beside); }
		}
		L.KeepCircle(L.Heart, Work.Reach * 0.7);
		L.Glow(L.Heart + FVector(0.0, 0.0, 180.0), 9.f, 620.f);
		if (bStands)
		{
			const FVector Body = Work.At;
			Work.At = L.Heart;                                              // for the distance of the lever
			bMade = L.Handle(L.Heart, Work.Reach + 30.0);
			Work.At = Body;
		}
	}
	else if (IdIs(TEXT("RopeBridge")))
	{
		Work.Cell = GloamRecipes::RopeCell(Scene.Plan, RoomIndex);
		if (Work.Cell.X >= 0)
		{
			// With the furniture that stands by now the way round must still be there.
			const FGloamFlowGrid::FMark Mark = Scene.Grid.Save();
			Scene.Grid.BlockCell(Work.Cell);
			bMade = Scene.Grid.IsWhole(Scene.Facts.Start);
			Scene.Grid.Restore(Mark);
			Work.At = Work.To = Scene.Facts.CellToWorld(Work.Cell);
			const bool bAlongX = Scene.Plan.At(Work.Cell + FIntPoint(1, 0)) == EGloamCell::Room;
			Work.Yaw = bAlongX ? 0.f : 90.f;
			Scene.Taken.Add(Work.Cell);
			for (const FIntPoint& Way : Ways) { Scene.KeepOpen.Add(Work.Cell + Way); }
			Scene.KeepOpen.Add(Work.Cell);
			// The rope is made fast at a post on either bank, so it can be cut from both.
			const FVector Axis = bAlongX ? FVector(1.0, 0.0, 0.0) : FVector(0.0, 1.0, 0.0);
			const FVector Cross(-Axis.Y, Axis.X, 0.0);
			for (const double Side : { -1.0, 1.0 }) { Work.Spots.Add(Work.At + Axis * (Side * 250.0) + Cross * (Side * 130.0)); }
		}
	}
	else if (IdIs(TEXT("StackedCages")))
	{
		if (L.Claim(Row.Size, L.Heart, 225.f))
		{
			Work.Yaw = 225.f;
			L.Take(L.Heart);
			Work.HandleAt = L.Heart + Front * 150.0;
			Work.bHandle = true;
			L.KeepAt(L.Heart + Front * 300.0);
			for (int32 Index = 0; Index < 3; ++Index) { Work.Spots.Add(L.Heart + FRotator(0.f, 180.f + 45.f * Index, 0.f).Vector() * 230.0); }
			bMade = true;
		}
	}
	else if (IdIs(TEXT("DryDock")))
	{
		for (const FIntPoint& Cell : Room.Cells) { if (L.IsMine(Cell) && !L.IsDoorway(Cell)) { Work.Spots.Add(Scene.Facts.CellToWorld(Cell)); } }
		L.KeepAt(L.Heart);                                                  // the chest that the water hides
		L.Take(L.Heart);
		bMade = Work.Spots.Num() >= 8 && L.Handle(L.Heart, 0.0);
	}
	else if (IdIs(TEXT("EelRace")))
	{
		L.LineThrough(0.0, Row.Length, Scene.Dice.RandRange(0, 1));
		L.KeepLine(Work.At, Work.To, Row.Reach);
		const FVector Way = (Work.To - Work.At).GetSafeNormal2D();
		const double Long = FVector::Dist2D(Work.At, Work.To);
		for (double Step = Half; Step < Long; Step += GloamConst::CellSize) { L.Thing(Row.Mesh, FVector(400.0, 200.0, 4.0), Work.At + Way * Step + FVector(0.0, 0.0, 3.0), Work.Yaw, FVector(1.0, 0.5, 1.0)); }
		L.Glow((Work.At + Work.To) * 0.5 + FVector(0.0, 0.0, 70.0), 9.f, 620.f);
		bMade = Long >= 800.0;
	}
	else if (IdIs(TEXT("LoomHall")))
	{
		// Three looms in a row at the back, a weight over the floor before each.
		const bool bX = L.IsAlongX();
		const FVector Axis = bX ? FVector(1.0, 0.0, 0.0) : FVector(0.0, 1.0, 0.0);
		const FVector Back = bX ? FVector(0.0, 1.0, 0.0) : FVector(1.0, 0.0, 0.0);
		for (const double Side : { -1.0, 0.0, 1.0 })
		{
			const FVector At = L.Heart + Axis * (Side * 430.0) + Back * 230.0;
			const FVector Under = L.Heart + Axis * (Side * 430.0) - Back * 160.0;
			if (!L.IsMine(Under) || !L.Claim(Row.Size, At, bX ? -90.f : 180.f)) { continue; }
			L.Take(At);
			L.KeepAt(Under);
			FGloamPieceWork One = Work;
			One.At = At;
			One.Yaw = bX ? -90.f : 180.f;
			One.To = Under;
			One.Number = Works.Num();
			Works.Add(One);
		}
		L.Glow(L.Heart + FVector(0.0, 0.0, 200.0), 12.f, 800.f);
		bMade = Works.Num() - Before >= 2;
	}
	else if (IdIs(TEXT("FlowerClock")) || IdIs(TEXT("EchoDome")))
	{
		Work.HandleAt = L.Heart;
		Work.bHandle = IdIs(TEXT("FlowerClock"));
		L.KeepCircle(L.Heart, 260.0);
		L.Take(L.Heart);
		L.Glow(L.Heart + FVector(0.0, 0.0, 90.0), 10.f, 600.f);
		bMade = true;
	}
	else if (IdIs(TEXT("KiteLoft")))
	{
		// Over the longest way round that is short through the air. Never next to the hatch: a kite is no way past the floor.
		Scene.Grid.FlowFrom(Room.Centre);
		double Best = 0.0;
		for (int32 Index = 0; Index < Scene.Plan.Cells.Num(); ++Index)
		{
			const FIntPoint Cell(Index % Scene.Plan.Width, Index / Scene.Plan.Width);
			const FIntPoint Off = Cell - Room.Centre;
			const double Air = FMath::Sqrt(static_cast<double>(Off.X * Off.X + Off.Y * Off.Y));
			const int32 Steps = Scene.Grid.StepsAt(Cell);
			const FIntPoint ToExit = Cell - Scene.Plan.Exit;
			if (Scene.Plan.At(Cell) != EGloamCell::Room || Steps == MAX_int32 || Air < 3.0 || Air * GloamConst::CellSize > Row.Length || L.IsDoorway(Cell) || Scene.Taken.Contains(Cell)) { continue; }
			if (FMath::Abs(ToExit.X) <= 4 && FMath::Abs(ToExit.Y) <= 4) { continue; }
			const double Saved = Steps - Air;
			if (Saved > Best && Scene.Grid.IsFree(Scene.Facts.CellToWorld(Cell), 45.f)) { Best = Saved; Work.To = Scene.Facts.CellToWorld(Cell); }
		}
		Scene.Grid.FlowFrom(Scene.Facts.Start);
		Work.HandleAt = L.Heart;
		Work.bHandle = true;
		Work.Yaw = static_cast<float>((Work.To - L.Heart).Rotation().Yaw);
		L.KeepCircle(L.Heart, 200.0);
		L.Take(L.Heart);
		Scene.KeepOpen.Add(Scene.Facts.WorldToCell(Work.To));
		L.Glow(L.Heart + FVector(0.0, 0.0, 120.0), 9.f, 560.f);
		bMade = Best >= 3.0;                                                // it has to be worth the trouble
	}
	else if (IdIs(TEXT("LongTable")))
	{
		// It lies across the longer way, so that it has room to slide.
		Work.Yaw = L.IsAlongX() ? 0.f : 90.f;
		if (L.Claim(Row.Size, L.Heart, Work.Yaw))
		{
			L.Take(L.Heart);
			const FVector Axis = L.IsAlongX() ? FVector(1.0, 0.0, 0.0) : FVector(0.0, 1.0, 0.0);
			L.KeepLine(L.Heart - Axis * 560.0, L.Heart + Axis * 560.0, 130.0);
			Work.To = L.Heart + Axis * 560.0;
			Work.HandleAt = L.Heart;
			Work.bHandle = true;
			L.Glow(L.Heart + FVector(0.0, 0.0, 190.0), 10.f, 650.f);
			bMade = true;
		}
	}
	else if (IdIs(TEXT("WaxWorks")))
	{
		L.KeepAt(L.Heart);
		L.Take(L.Heart);
		Work.HandleAt = L.Heart;                                            // the brazier
		Work.bHandle = true;
		L.Glow(L.Heart + FVector(0.0, 0.0, 90.0), 8.f, 520.f);
		bMade = L.Circle(6, FMath::Min(L.Narrow() + 120.0, 620.0), Row.Size, Work.Spots) >= 4;
	}
	else if (IdIs(TEXT("CandleChapel")))
	{
		// The wall that opens, then five candles before it.
		if (L.AtWall(FVector(150.0, 380.0, 300.0)))
		{
			const FVector Wall = Work.At;
			const float WallYaw = Work.Yaw;
			bMade = L.Circle(Candles, FMath::Min(L.Narrow() + 60.0, 540.0), Row.Size, Work.Spots) == Candles;
			Work.At = Wall;
			Work.Yaw = WallYaw;
			L.Glow(Wall + FRotator(0.f, WallYaw, 0.f).Vector() * 220.0 + FVector(0.0, 0.0, 160.0), 10.f, 620.f);
		}
	}

	if (bMade)
	{
		// Every thing for the hand can be reached with all that this piece has put down.
		Scene.Grid.FlowFrom(Scene.Facts.Start);
		bMade = !Work.bHandle || L.CanComeTo(Work.HandleAt);
		if (IdIs(TEXT("CandleChapel"))) { for (const FVector& Spot : Work.Spots) { bMade = bMade && L.CanComeTo(Spot); } }
	}
	if (!bMade)
	{
		Scene.Grid = GridBefore;
		Scene.Taken = TakenBefore;
		Scene.KeepOpen = KeptBefore;
		Out.Things.SetNum(Things);
		Out.Glows.SetNum(Glows);
		Works.SetNum(Before);
		return false;
	}
	if (!IdIs(TEXT("LoomHall")))
	{
		Work.Number = Works.Num();
		Works.Add(Work);
	}
	return true;
}
