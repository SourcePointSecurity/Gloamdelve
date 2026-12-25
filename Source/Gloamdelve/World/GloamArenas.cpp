#include "World/GloamArenas.h"

#include "Gloamdelve.h"
#include "GloamCreature.h"
#include "GloamFlowGrid.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamLayout.h"
#include "GloamLevels.h"
#include "GloamRules.h"
#include "GloamSetPieces.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamBossBody.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamArenaThings.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamFloorParts.h"
#include "World/GloamFloorPlan.h"
#include "World/GloamFloorState.h"
#include "World/GloamForecast.h"
#include "HAL/IConsoleManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamArenas"

namespace GloamArenasLocal
{
	using GloamConditions::ERule;

	const FIntPoint Sides[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	const float Facing[4] = { 180.f, -90.f, 0.f, 90.f };          // of what leans on the wall of that side

	int32 ForcedHall = INDEX_NONE;                                 // both of the console
	FName ForcedState;

	int32 Apart(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }
	int32 FarSquared(const FIntPoint& A, const FIntPoint& B) { return FMath::Square(A.X - B.X) + FMath::Square(A.Y - B.Y); }
	FVector Turned(float Degrees, double Away) { return FRotator(0.f, Degrees, 0.f).Vector() * Away; }

	bool IsHall(const FGloamLayout& Layout)
	{
		return Layout.Style == EGloamFloorStyle::Arena && !Layout.bPlain && Layout.Rooms.Num() >= 5 && Layout.InGrid(Layout.GateInside) && Layout.InGrid(Layout.BossCell);
	}
	int32 ReachOf(const FGloamLayout& Layout) { return Apart(Layout.GateInside, Layout.BossCell); }

	bool TouchesPassage(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (const FIntPoint& Way : Sides) { if (Layout.At(C + Way) == EGloamCell::Passage) { return true; } }
		return false;
	}
	bool HasWall(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (const FIntPoint& Way : Sides) { if (!Layout.IsOpen(C + Way)) { return true; } }
		return false;
	}

	template <typename T>
	void Mix(TArray<T>& List, FRandomStream& Rng) { for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Rng.RandRange(0, Index)); } }

	// ------------------------------------------------------------ The things of a hall

	struct FHall
	{
		GloamSetPieces::FScene& S;
		FGloamSetPlan& Out;
		const FGloamRoom& Room;
		FVector Heart = FVector::ZeroVector;
		float GateYaw = 0.f;
		double Rim = 0.0;                   // as in the first halls: where things stood that kept to the walls
		double Least = 0.0;                 // nothing solid nearer to the heart than this

		FHall(GloamSetPieces::FScene& InScene, FGloamSetPlan& InOut) : S(InScene), Out(InOut), Room(InScene.Plan.Rooms[0])
		{
			Heart = S.Facts.CellToWorld(S.Plan.BossCell);
			const FVector Gate = S.Facts.CellToWorld(S.Plan.GateInside) - Heart;
			GateYaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Gate.Y, Gate.X)));
			Rim = Gate.Size2D() - 160.0;
			Least = Gate.Size2D() - 300.0;
			// The way in, and the ground around the hatch.
			const FIntPoint In = S.Plan.BossCell - S.Plan.GateInside;
			const FIntPoint Step(FMath::Sign(In.X), FMath::Sign(In.Y));
			const FIntPoint Aside(Step.Y, Step.X);
			for (int32 Deep = 0; Deep < 2; ++Deep) { for (int32 Side = -1; Side <= 1; ++Side) { S.KeepOpen.Add(S.Plan.GateInside + Step * Deep + Aside * Side); } }
			for (int32 Index = 0; Index < 9; ++Index) { S.KeepOpen.Add(S.Plan.Exit + FIntPoint(Index % 3 - 1, Index / 3 - 1)); }
		}

		FVector At(float Angle, double Away) const { return Heart + Turned(GateYaw + Angle, Away); }
		bool IsMine(const FVector& Where) const { const FIntPoint Cell = S.Facts.WorldToCell(Where); return S.Plan.IsOpen(Cell) && Room.Cells.Contains(Cell); }

		// How far the floor goes from the heart that way.
		double Edge(float Angle) const
		{
			double Away = Rim * 0.5;
			while (Away < 4000.0 && IsMine(At(Angle, Away + 20.0))) { Away += 20.0; }
			return Away;
		}

		// A place at the wall for something so deep and so wide, near the wished angle.
		template <typename TPut>
		bool Seat(float Angle, const FVector& Size, TPut&& PutOne) const
		{
			for (const float Aside : { 0.f, 8.f, -8.f, 16.f, -16.f, 24.f, -24.f, 32.f, -32.f })
			{
				const double Far = Edge(Angle + Aside) - Size.X * 0.5 - 30.0;
				const FVector Across = Turned(GateYaw + Angle + Aside + 90.f, FMath::Max(0.0, Size.Y * 0.5 - 20.0));
				for (const double Back : { 0.0, 90.0, 180.0, 300.0 })
				{
					if (Far - Back < Least) { break; }
					const FVector Where = At(Angle + Aside, Far - Back);
					if (!IsMine(Where + Across) || !IsMine(Where - Across) || S.Taken.Contains(S.Facts.WorldToCell(Where))) { continue; }
					if (PutOne(Where, GateYaw + Angle + Aside + 180.f)) { return true; }
				}
			}
			return false;
		}

		void Note(const TCHAR* Mesh, const FVector& Size, const FVector& Where, float Yaw, float Scale, bool bSolid)
		{
			FGloamSetThing& Made = Out.Things.AddDefaulted_GetRef();
			Made.Mesh = Mesh;
			Made.At = Where;
			Made.Yaw = Yaw;
			Made.Scale = FVector(Scale);
			Made.Size = Size * Scale;
			Made.bSolid = bSolid;
		}

		void Stand(const TCHAR* Mesh, const FVector& Size, std::initializer_list<float> Angles, float Scale = 1.f)
		{
			for (const float Angle : Angles)
			{
				Seat(Angle, Size * Scale, [&](const FVector& Where, float Yaw)
				{
					if (!GloamSetPieces::Claim(S, Size * Scale, Where, Yaw)) { return false; }
					Note(Mesh, Size, Where, Yaw, Scale, true);
					return true;
				});
			}
		}

		void Lie(const TCHAR* Mesh, const FVector& Size, std::initializer_list<float> Angles)
		{
			for (const float Angle : Angles)
			{
				const FVector Where = At(Angle, FMath::Max(Least, Edge(Angle) - Size.X * 0.5 - 30.0));
				if (IsMine(Where)) { Note(Mesh, Size, Where, GateYaw + Angle * 3.f, 1.f, false); }
			}
		}

		void AddWork(EGloamWork Kind, const FVector& Where, float Yaw, int32 Group, float Reach)
		{
			FGloamWork& Made = Out.Works.AddDefaulted_GetRef();
			Made.Kind = Kind;
			Made.At = Where;
			Made.Yaw = Yaw;
			Made.Group = Group;
			Made.Reach = Reach;
		}

		void Works(EGloamWork Kind, const FVector& Size, std::initializer_list<float> Angles, float Reach = 0.f)
		{
			for (const float Angle : Angles)
			{
				Seat(Angle, Size, [&](const FVector& Where, float Yaw)
				{
					if (!GloamSetPieces::Claim(S, Size, Where, Yaw)) { return false; }
					AddWork(Kind, Where, Kind == EGloamWork::RollBarrel || Kind == EGloamWork::OilBarrel ? 0.f : Yaw, INDEX_NONE, Reach);
					return true;
				});
			}
		}

		// Share: of the way to where the pillars of the first halls stood.
		void Spots(std::initializer_list<float> Angles, double Share, float Reach)
		{
			for (const float Angle : Angles) { if (IsMine(At(Angle, Rim * Share))) { AddWork(EGloamWork::ArenaSpot, At(Angle, Rim * Share), Angle, INDEX_NONE, FMath::Min(Reach, GloamArenas::SpotMost)); } }
		}
		// In a bay, so that nobody waits there for the end of the fight.
		void SpotsDeep(std::initializer_list<float> Angles, float Reach)
		{
			for (const float Angle : Angles)
			{
				const double Away = Edge(Angle) - 330.0;
				if (Away > Rim * 0.8 + 260.0 && IsMine(At(Angle, Away))) { AddWork(EGloamWork::ArenaSpot, At(Angle, Away), Angle, INDEX_NONE, Reach); }
			}
		}

		void Hang(std::initializer_list<float> Angles, double Share, int32 Group)
		{
			for (const float Angle : Angles) { if (IsMine(At(Angle, Rim * Share))) { AddWork(EGloamWork::Chandelier, At(Angle, Rim * Share), S.Dice.FRandRange(0.f, 360.f), Group, 240.f); } }
		}

		struct FWallSeat { FIntPoint Cell; int32 Side = 0; double Off = 0.0; };
		// Cells of the hall with a wall, the nearest to the wished angle first.
		TArray<FWallSeat> Walls(float Angle, bool bTallOnly) const
		{
			TArray<FWallSeat> Found;
			for (const FIntPoint& Cell : Room.Cells)
			{
				if (S.Taken.Contains(Cell) || S.KeepOpen.Contains(Cell) || TouchesPassage(S.Plan, Cell)) { continue; }
				for (int32 Side = 0; Side < (bTallOnly ? 2 : 4); ++Side)
				{
					if (S.Plan.At(Cell + Sides[Side]) != EGloamCell::Void) { continue; }
					const FVector Off = S.Facts.CellToWorld(Cell) - Heart;
					const float Yaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Off.Y, Off.X)));
					// The camera looks at the tall walls: the low ones come last.
					Found.Add({ Cell, Side, FMath::Abs(FMath::FindDeltaAngleDegrees(GateYaw + Angle, Yaw)) + (Side < 2 ? 0.0 : 90.0) });
				}
			}
			Found.Sort([](const FWallSeat& A, const FWallSeat& B)
			{
				if (A.Off != B.Off) { return A.Off < B.Off; }
				return A.Cell.Y != B.Cell.Y ? A.Cell.Y < B.Cell.Y : A.Cell.X != B.Cell.X ? A.Cell.X < B.Cell.X : A.Side < B.Side;
			});
			return Found;
		}
		FVector AtWall(const FWallSeat& Wall, double Depth) const
		{
			return S.Facts.CellToWorld(Wall.Cell) + FVector(Sides[Wall.Side].X, Sides[Wall.Side].Y, 0.0) * (GloamConst::CellSize * 0.5 - 12.0 - Depth * 0.5);
		}

		bool Lean(const TCHAR* Mesh, const FVector& Size, float Angle, float Scale = 1.f)
		{
			for (const FWallSeat& Wall : Walls(Angle, true))
			{
				const FVector Where = AtWall(Wall, Size.X * Scale);
				if ((Where - Heart).Size2D() < Least || !GloamSetPieces::Claim(S, Size * Scale, Where, Facing[Wall.Side])) { continue; }
				Note(Mesh, Size, Where, Facing[Wall.Side], Scale, true);
				S.Taken.Add(Wall.Cell);
				return true;
			}
			return false;
		}

		// A thing for the hand. They go in before everything else, and the ground before them stays free.
		bool Handle(EGloamWork Kind, const FVector& Size, float Angle, int32 Group)
		{
			S.Grid.FlowFrom(S.Facts.Start);
			for (const FWallSeat& Wall : Walls(Angle, false))
			{
				const FIntPoint Before = Wall.Cell - Sides[Wall.Side];
				const FVector Where = AtWall(Wall, 60.0);
				if (!S.Plan.IsOpen(Before) || S.Grid.StepsAt(Before) == MAX_int32 || (Where - Heart).Size2D() < Least) { continue; }
				if (!GloamSetPieces::Claim(S, Size, Where, Facing[Wall.Side])) { continue; }
				AddWork(Kind, Where, Facing[Wall.Side], Group, 0.f);
				S.Taken.Add(Wall.Cell);
				for (const FIntPoint& Way : Sides) { S.KeepOpen.Add(Wall.Cell + Way); }
				return true;
			}
			return false;
		}

		void Glow(std::initializer_list<float> Angles)
		{
			for (const float Angle : Angles) { Out.Glows.Add({ At(Angle, Edge(Angle) - 200.0) + FVector(0.0, 0.0, 235.0), 16.f, 700.f }); }
		}
	};

	const FVector Oil(84.0, 84.0, 110.0);
	const FVector Roll(84.0, 84.0, 130.0);
	const FVector Books(150.0, 150.0, 300.0);
	const FVector Ice(160.0, 160.0, 160.0);
	const FVector Coil(100.0, 100.0, 150.0);
	const FVector Lever(60.0, 60.0, 120.0);
	const FVector Valve(60.0, 90.0, 120.0);
	const FVector Growth(90.0, 90.0, 220.0);
	const FVector Pillar(90.0, 90.0, 320.0);
	const FVector Pipes(90.0, 360.0, 340.0);
	const FVector Gears(60.0, 340.0, 320.0);
	const FVector Mirror(40.0, 180.0, 280.0);

	void DressMeridian(FHall& H, int32 Hall)
	{
		if (Hall == 1)
		{
			// The Dial: four bays stand between the strokes of the hours, a pillar beside each.
			for (const float Angle : { 90.f, 270.f })
			{
				const int32 Group = H.Out.Groups++;
				if (H.Handle(EGloamWork::Lever, Lever, Angle - 30.f, Group)) { H.Hang({ Angle }, 0.55, Group); }
			}
			H.Lean(TEXT("SM_ClockTower"), FVector(240.0, 240.0, 460.0), 90.f, 0.9f);
			H.Stand(TEXT("SM_Pillar"), Pillar, { 40.f, 140.f, 220.f, 320.f });
			H.Spots({ 30.f, 90.f, 150.f, 210.f, 270.f, 330.f }, 0.62, 190.f);
			H.SpotsDeep({ 62.f, 118.f, 242.f, 298.f }, 180.f);
		}
		else
		{
			// The Pendulum: the hall swings out behind him. One lever lets all three lights go.
			const int32 Group = H.Out.Groups++;
			if (H.Handle(EGloamWork::Lever, Lever, 60.f, Group)) { H.Hang({ 60.f, 180.f, 300.f }, 0.55, Group); }
			H.Lean(TEXT("SM_Gears"), Gears, 120.f);
			H.Stand(TEXT("SM_Pillar"), Pillar, { 75.f, 125.f, 235.f, 285.f });
			H.Spots({ 0.f, 45.f, 110.f, 250.f, 315.f }, 0.66, 190.f);
			H.SpotsDeep({ 150.f, 210.f }, 190.f);
		}
	}

	void DressUnderbloom(FHall& H, int32 Hall)
	{
		if (Hall == 1)
		{
			// The Long Bed: rows of growth at both ends, and oil for whoever wants to clear it.
			H.Works(EGloamWork::OilBarrel, Oil, { 78.f, 282.f });
			H.Stand(TEXT("SM_GrowthTall"), Growth, { 60.f, 98.f, 120.f, 240.f, 262.f, 300.f }, 1.2f);
			H.Spots({ 35.f, 90.f, 145.f, 215.f, 270.f, 325.f }, 0.72, 190.f);
			H.SpotsDeep({ 75.f, 105.f, 255.f, 285.f }, 180.f);
		}
		else
		{
			// The Clover Pit: three deep leaves to stand in, and none of them is safe.
			H.Works(EGloamWork::RollBarrel, Roll, { 80.f, 280.f });
			H.Stand(TEXT("SM_GrowthTall"), Growth, { 45.f, 135.f, 225.f, 315.f }, 1.2f);
			H.Spots({ 50.f, 130.f, 230.f, 310.f }, 0.7, 190.f);
			H.SpotsDeep({ 90.f, 270.f, 180.f }, 190.f);
		}
	}

	void DressLampwright(FHall& H, int32 Hall)
	{
		if (Hall == 1)
		{
			// The Four Stores: he keeps his oil in the corners.
			H.Works(EGloamWork::OilBarrel, Oil, { 45.f, 135.f, 225.f, 315.f, 58.f, 238.f });
			H.Lean(TEXT("SM_Halls_Bookcase"), FVector(60.0, 220.0, 260.0), 90.f);
			H.Spots({ 90.f, 270.f, 150.f, 210.f, 30.f, 330.f }, 0.7, 190.f);
			H.SpotsDeep({ 48.f, 132.f, 228.f, 312.f }, 190.f);
		}
		else
		{
			// The Dock: a light that turns over the quay, and barrels that roll.
			H.Works(EGloamWork::TurnLight, FVector(130.0, 130.0, 300.0), { 112.f }, 950.f);
			H.Works(EGloamWork::OilBarrel, Oil, { 80.f, 230.f, 300.f });
			H.Works(EGloamWork::RollBarrel, Roll, { 60.f, 262.f });
			H.Stand(TEXT("SM_AnchorFallen"), FVector(320.0, 220.0, 120.0), { 280.f }, 0.8f);
			H.Spots({ 60.f, 120.f, 180.f, 240.f, 300.f }, 0.72, 190.f);
			H.SpotsDeep({ 85.f, 275.f }, 190.f);
		}
	}

	void DressNacre(FHall& H, int32 Hall)
	{
		if (Hall == 1)
		{
			// The Fan: the wide side lies behind her, with three coils in the water.
			H.Works(EGloamWork::VoltCoil, Coil, { 70.f, 128.f, 232.f }, 420.f);
			H.Works(EGloamWork::IceBlock, Ice, { 95.f, 265.f, 292.f });
			H.Spots({ 50.f, 110.f, 180.f, 250.f, 310.f }, 0.75, 200.f);
			H.SpotsDeep({ 140.f, 220.f }, 190.f);
		}
		else
		{
			// The Twin Pools: a coil at the end of each.
			H.Works(EGloamWork::VoltCoil, Coil, { 90.f, 270.f }, 420.f);
			H.Works(EGloamWork::IceBlock, Ice, { 60.f, 120.f, 240.f, 300.f });
			H.Spots({ 30.f, 90.f, 150.f, 210.f, 270.f, 330.f }, 0.72, 200.f);
			H.SpotsDeep({ 75.f, 285.f }, 190.f);
		}
	}

	void DressEbb(FHall& H, int32 Hall)
	{
		if (Hall == 1)
		{
			// The Apse: the pipes stand in a half round behind him, the hymn books along the nave.
			H.Lean(TEXT("SM_OrganPipes"), Pipes, 100.f);
			H.Lean(TEXT("SM_OrganPipes"), Pipes, 250.f);
			H.Works(EGloamWork::BookTower, Books, { 50.f, 130.f, 230.f, 310.f });
			H.Spots({ 0.f, 60.f, 120.f, 180.f, 240.f, 300.f }, 0.75, 180.f);
		}
		else
		{
			// The Transept: a light over each arm, and a lever beside it.
			for (const float Angle : { 90.f, 270.f })
			{
				const int32 Group = H.Out.Groups++;
				if (H.Handle(EGloamWork::Lever, Lever, Angle, Group)) { H.Hang({ Angle }, 0.7, Group); }
			}
			H.Hang({ 180.f }, 0.5, H.Out.Groups++);        // nobody has a lever for this one: he lets it fall himself
			H.Lean(TEXT("SM_OrganPipes"), Pipes, 75.f);
			H.Lean(TEXT("SM_ChoirBell"), FVector(130.0, 130.0, 260.0), 110.f);
			H.Stand(TEXT("SM_Pillar"), Pillar, { 62.f, 118.f, 242.f, 298.f });
			H.Spots({ 40.f, 140.f, 220.f, 320.f }, 0.75, 180.f);
			H.SpotsDeep({ 90.f, 270.f }, 190.f);
		}
	}

	void DressEngine(FHall& H, int32 Hall)
	{
		if (Hall == 1)
		{
			// The Turntable: three sidings, and barrels that somebody forgot to lash.
			H.Lean(TEXT("SM_Gears"), Gears, 60.f);
			H.Lean(TEXT("SM_Gears"), Gears, 130.f);
			H.Works(EGloamWork::RollBarrel, Roll, { 45.f, 135.f, 225.f, 315.f });
			H.Spots({ 0.f, 60.f, 120.f, 180.f, 240.f, 300.f }, 0.7, 190.f);
			H.SpotsDeep({ 90.f, 270.f }, 190.f);
		}
		else
		{
			// The Boiler Hall: one valve for four vents, and oil in the stalls.
			const int32 Group = H.Out.Groups++;
			if (H.Handle(EGloamWork::Valve, Valve, 90.f, Group))
			{
				for (const float Angle : { 45.f, 135.f, 225.f, 315.f }) { H.AddWork(EGloamWork::Vent, H.At(Angle, H.Rim * 0.5), 0.f, Group, 170.f); }
			}
			H.Lean(TEXT("SM_PressEngine"), FVector(300.0, 220.0, 260.0), 120.f, 0.9f);
			H.Works(EGloamWork::OilBarrel, Oil, { 55.f, 305.f });
			H.Stand(TEXT("SM_Pillar"), Pillar, { 125.f, 235.f });
			H.Spots({ 20.f, 90.f, 160.f, 200.f, 270.f, 340.f }, 0.82, 190.f);
			H.SpotsDeep({ 60.f, 240.f }, 180.f);
		}
	}

	void DressMayor(FHall& H, int32 Hall)
	{
		using GloamBossBody::Thing;
		if (!GloamBossBody::Best(TEXT("SM_MayorArena_Medallion")).IsNone()) { H.Note(Thing(TEXT("SM_MayorArena_Medallion"), TEXT("SM_FxDisc")), FVector(560.0, 560.0, 4.0), H.Heart, H.GateYaw, 1.f, false); }
		const TCHAR* Rostrum = Thing(TEXT("SM_MayorArena_Rostrum"), TEXT("SM_Halls_Table"));
		const TCHAR* Post = Thing(TEXT("SM_MayorArena_WindPost"), TEXT("SM_Town_Light"));
		const TCHAR* Statue = Thing(TEXT("SM_MayorArena_Statue"), TEXT("SM_Halls_Statue"));
		const TCHAR* Ballot = Thing(TEXT("SM_MayorArena_BallotBox"), TEXT("SM_Town_Breakable"));
		const TCHAR* Railing = Thing(TEXT("SM_MayorArena_Railing"), TEXT("SM_Town_Low"));
		if (Hall == 1)
		{
			// The Terraces: seats rise on all sides, and he speaks from one of them.
			H.Lean(TEXT("SM_ClockTower"), FVector(240.0, 240.0, 460.0), 60.f, 0.9f);
			H.Stand(Rostrum, FVector(260.0, 300.0, 200.0), { 135.f }, 0.9f);
			H.Stand(Post, FVector(70.0, 70.0, 170.0), { 40.f, 110.f, 250.f, 320.f });
			H.Works(EGloamWork::BookTower, Books, { 78.f, 282.f });
			H.Stand(Railing, FVector(20.0, 200.0, 100.0), { 95.f, 265.f });
			H.Stand(Ballot, FVector(80.0, 80.0, 110.0), { 225.f });
			H.Spots({ 30.f, 90.f, 150.f, 210.f, 270.f, 330.f }, 0.78, 180.f);
			H.SpotsDeep({ 90.f, 270.f }, 180.f);
		}
		else
		{
			// The Long Square: his fathers in office stand along it.
			H.Stand(Rostrum, FVector(260.0, 300.0, 200.0), { 155.f }, 0.9f);
			H.Stand(Statue, FVector(120.0, 120.0, 300.0), { 50.f, 130.f, 230.f, 310.f }, 0.9f);
			H.Works(EGloamWork::RollBarrel, Roll, { 65.f, 215.f, 295.f });
			H.Stand(Ballot, FVector(80.0, 80.0, 110.0), { 205.f });
			H.Spots({ 0.f, 60.f, 120.f, 240.f, 300.f }, 0.76, 180.f);
			H.SpotsDeep({ 165.f, 195.f }, 180.f);
		}
	}

	void DressDream(FHall& H, int32 Hall)
	{
		using GloamBossBody::Thing;
		H.Note(Thing(TEXT("SM_DreamArena_Pool"), TEXT("SM_DreamPool")), FVector(420.0, 420.0, 6.0), H.Heart, H.GateYaw, 1.f, false);
		const TCHAR* Bed = Thing(TEXT("SM_DreamArena_Bed"), TEXT("SM_Halls_Table"));
		const TCHAR* Stair = Thing(TEXT("SM_DreamArena_Stair"), TEXT("SM_Halls_Bookcase"));
		const TCHAR* Door = Thing(TEXT("SM_DreamArena_Door"), TEXT("SM_TallMirror"));
		const TCHAR* Window = Thing(TEXT("SM_DreamArena_Window"), TEXT("SM_TallMirror"));
		const TCHAR* Drift = Thing(TEXT("SM_DreamArena_Drift"), TEXT("SM_Town_Clutter"));
		if (Hall == 1)
		{
			// Two Rooms that were never in one house.
			H.Stand(Bed, FVector(240.0, 160.0, 130.0), { 235.f });
			H.Stand(Stair, FVector(260.0, 140.0, 260.0), { 55.f }, 0.9f);
			H.Stand(Door, FVector(40.0, 160.0, 270.0), { 100.f, 265.f });
			H.Stand(Window, FVector(40.0, 200.0, 240.0), { 75.f });
			H.Works(EGloamWork::BookTower, Books, { 120.f, 300.f });
			H.Lie(Drift, FVector(200.0, 160.0, 40.0), { 40.f, 90.f, 150.f, 215.f, 250.f });
			H.Spots({ 0.f, 72.f, 144.f, 216.f, 288.f }, 0.72, 180.f);
			H.SpotsDeep({ 65.f, 245.f, 115.f, 295.f }, 180.f);       // the rooms lie the other way round when the hall is turned
		}
		else
		{
			// The Snail: the wall runs away from whoever follows it.
			H.Lean(TEXT("SM_TallMirror"), Mirror, 40.f);
			H.Lean(TEXT("SM_TallMirror"), Mirror, 100.f);
			H.Lean(TEXT("SM_TallMirror"), Mirror, 160.f);
			H.Hang({ 120.f, 300.f }, 0.6, H.Out.Groups++);
			H.Stand(Bed, FVector(240.0, 160.0, 130.0), { 235.f });
			H.Stand(Door, FVector(40.0, 160.0, 270.0), { 130.f, 290.f });
			H.Lie(Drift, FVector(200.0, 160.0, 40.0), { 30.f, 110.f, 200.f, 260.f, 330.f });
			H.Spots({ 36.f, 108.f, 180.f, 252.f, 324.f }, 0.74, 180.f);
			H.SpotsDeep({ 220.f, 250.f }, 180.f);
		}
	}

	// ------------------------------------------------------------ The state of the region

	struct FLayer
	{
		FGloamLayout& Layout;
		FGloamFloorPlan& Ways;
		FRandomStream Rng;
		int32 Reach;

		FLayer(FGloamLayout& InLayout, const FGloamFloorInfo& Info) : Layout(InLayout), Ways(InLayout.Ways), Rng(GloamDice::Stream(Info.Seed, GloamDice::EWho::Arena, 200)), Reach(ReachOf(InLayout)) {}

		bool IsFreeCell(const FIntPoint& C) const
		{
			if (Layout.At(C) != EGloamCell::Room || TouchesPassage(Layout, C) || Ways.Kept.Contains(C) || Layout.ChestCells.Contains(C)) { return false; }
			if (C == Layout.BossCell || C == Layout.EventCell || C == Layout.ShrineCell || Apart(C, Layout.Start) < 2) { return false; }
			if (Apart(C, Layout.GateInside) < 2 || Apart(C, Layout.Exit) < 2) { return false; }
			for (const FGloamNook& Nook : Layout.Secrets) { if (Nook.Door == C) { return false; } }
			return true;
		}

		// Along the walls of the hall. More: cells further out than where the first halls ended.
		TArray<FIntPoint> RimCells(bool bWall, int32 Least) const
		{
			TArray<FIntPoint> Found;
			for (const FIntPoint& C : Layout.Rooms[0].Cells)
			{
				if (FarSquared(C, Layout.BossCell) >= Least && IsFreeCell(C) && (!bWall || HasWall(Layout, C))) { Found.Add(C); }
			}
			return Found;
		}

		void Spots(int32 Most, int32 Gap, TArray<FIntPoint>& Into, int32 MostAside)
		{
			TArray<FIntPoint> Good = RimCells(true, FMath::Square(Reach - 1));
			Mix(Good, Rng);
			auto Take = [&](const TArray<FIntPoint>& From, int32 Limit)
			{
				for (const FIntPoint& C : From)
				{
					if (Into.Num() >= Limit) { return; }
					if (Into.ContainsByPredicate([&C, Gap](const FIntPoint& Other) { return Apart(Other, C) < Gap; })) { continue; }
					Into.Add(C);
					Ways.Kept.AddUnique(C);
				}
			};
			Take(Good, Most);
			TArray<FIntPoint> Aside;
			for (int32 Room = 3; Room < 5; ++Room) { for (const FIntPoint& C : Layout.Rooms[Room].Cells) { if (IsFreeCell(C) && HasWall(Layout, C)) { Aside.Add(C); } } }
			Mix(Aside, Rng);
			Take(Aside, Into.Num() + MostAside);
		}

		void Lie(const FIntPoint& C, EGloamSoak What) { const int32 Index = C.Y * Layout.Width + C.X; if (Ways.Soak.IsValidIndex(Index)) { Ways.Soak[Index] = What; } }

		// Pools along the wall. The middle of the hall stays dry.
		void Pools(EGloamSoak What, float Share)
		{
			TArray<FIntPoint> Ground;
			for (const FIntPoint& C : Layout.Rooms[0].Cells) { if (Layout.At(C) == EGloamCell::Room && FarSquared(C, Layout.BossCell) >= FMath::Square(Reach - 1) && Apart(C, Layout.GateInside) > 1 && Apart(C, Layout.Exit) > 1) { Ground.Add(C); } }
			const int32 Wanted = FMath::RoundToInt32(Ground.Num() * Share);
			TArray<FIntPoint> Wet;
			while (Wet.Num() < Wanted)
			{
				TArray<FIntPoint> Dry;
				for (const FIntPoint& C : Ground) { if (!Wet.Contains(C)) { Dry.Add(C); } }
				if (Dry.Num() == 0) { break; }
				const int32 First = Wet.Num();
				Wet.Add(Dry[Rng.RandHelper(Dry.Num())]);
				const int32 Size = Rng.RandRange(5, 9);
				for (int32 From = First; From < Wet.Num() && Wet.Num() - First < Size && Wet.Num() < Wanted; ++From)
				{
					for (int32 Side = 0; Side < 4; ++Side)
					{
						const FIntPoint Next = Wet[From] + Sides[Side];
						if (Ground.Contains(Next) && !Wet.Contains(Next) && Wet.Num() < Wanted) { Wet.Add(Next); }
					}
				}
			}
			for (const FIntPoint& C : Wet) { Lie(C, What); }
			for (const FIntPoint& C : Layout.Rooms[3 + Rng.RandHelper(2)].Cells) { if (Layout.At(C) == EGloamCell::Room) { Lie(C, What); } }
		}

		// Heaps of three, with free ground between them.
		void Patches(EGloamSoak What, int32 Heaps)
		{
			TArray<FIntPoint> Ground = RimCells(false, FMath::Square(Reach - 1));
			Mix(Ground, Rng);
			for (const FIntPoint& First : Ground)
			{
				if (Heaps <= 0) { return; }
				if (Ways.Patches.ContainsByPredicate([&First](const FIntPoint& Other) { return Apart(Other, First) < 4; })) { continue; }
				--Heaps;
				Ways.Patches.Add(First);
				Lie(First, What);
				int32 More = 2;
				for (const FIntPoint& Way : Sides)
				{
					if (More > 0 && Ground.Contains(First + Way)) { Ways.Patches.Add(First + Way); Lie(First + Way, What); --More; }
				}
			}
		}

		// The passages to the two side rooms, each with the way into the room.
		TArray<FGloamBar> SideDoors() const
		{
			TArray<FGloamBar> Found;
			for (int32 Y = 1; Y < Layout.Height - 1; ++Y)
			{
				for (int32 X = 1; X < Layout.Width - 1; ++X)
				{
					const FIntPoint C(X, Y);
					if (Layout.At(C) != EGloamCell::Passage) { continue; }
					for (const FIntPoint& Way : Sides)
					{
						for (int32 Room = 3; Room < 5; ++Room)
						{
							const TArray<FIntPoint>& Cells = Layout.Rooms[Room].Cells;
							if (!Cells.Contains(C + Way) || Cells.Contains(Layout.ShrineCell) || Cells.Contains(Layout.EventCell)) { continue; }
							FGloamBar& Bar = Found.AddDefaulted_GetRef();
							Bar.Cells.Add(C);
							Bar.Way = Way;
						}
					}
				}
			}
			return Found;
		}

		// A side room of this hall has rock behind it only now and then. The hall itself gets no door: it would stand open in the fight.
		bool Dig(FGloamNook& Nook)
		{
			FGloamLayout Copy = Layout;
			Copy.Rooms[0].Cells.Reset();
			return GloamFloorPlans::DigNook(Copy, Rng, Nook);
		}

		void BareRoom()
		{
			FGloamNook Nook;
			if (!Dig(Nook))
			{
				if (Layout.Secrets.Num() == 0) { return; }
				Nook = Layout.Secrets[0];                // then the hidden one lies open
				Layout.Secrets.RemoveAt(0);
			}
			GloamLayouts::OpenNook(Layout, Nook);
			FGloamRoom& Room = Layout.Rooms.AddDefaulted_GetRef();
			Room.Centre = Nook.Centre;
			Room.Cells = Nook.Cells;
			Ways.Bare.Add(Layout.Rooms.Num() - 1);
			Layout.ChestCells.AddUnique(Nook.Centre);
		}

		bool HasRound(const FIntPoint& C) const
		{
			for (int32 Index = 0; Index < 9; ++Index) { if (!Layout.IsOpen(C + FIntPoint(Index % 3 - 1, Index / 3 - 1))) { return false; } }
			return true;
		}

		void Beam()
		{
			TArray<FIntPoint> Good;
			for (const FIntPoint& C : RimCells(false, FMath::Square(Reach) + 1)) { if (HasRound(C)) { Good.Add(C); } }
			if (Good.Num() == 0) { for (int32 Room = 3; Room < 5; ++Room) { if (IsFreeCell(Layout.Rooms[Room].Centre) && HasRound(Layout.Rooms[Room].Centre)) { Good.Add(Layout.Rooms[Room].Centre); } } }
			if (Good.Num() == 0) { return; }
			Ways.Beams.Add(Good[Rng.RandHelper(Good.Num())]);
			Ways.Kept.AddUnique(Ways.Beams.Last());
		}

		// It came down through the roof of a side room.
		void Star()
		{
			TArray<int32> Good;
			for (int32 Room = 3; Room < 5; ++Room)
			{
				const FGloamRoom& One = Layout.Rooms[Room];
				if (HasRound(One.Centre) && !One.Cells.Contains(Layout.ShrineCell) && !One.Cells.Contains(Layout.EventCell)) { Good.Add(Room); }
			}
			if (Good.Num() == 0) { return; }
			const int32 Which = Good[Rng.RandHelper(Good.Num())];
			FGloamRoom& Room = Layout.Rooms[Which];
			Room.Set = EGloamRoomSet::None;
			Layout.ChestCells.RemoveAll([&Room](const FIntPoint& C) { return Room.Cells.Contains(C); });
			Ways.Crater = Which;
			Ways.Star = Room.Centre;
			Layout.ChestCells.Add(Room.Centre);
			for (int32 Index = 0; Index < 9; ++Index) { Ways.Kept.AddUnique(Room.Centre + FIntPoint(Index % 3 - 1, Index / 3 - 1)); }
		}

		// Round the stone in the room before the hall. Behind the gate nothing pulls.
		void Current()
		{
			TArray<FGloamCurrent> Runs;
			for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1) })
			{
				for (const FIntPoint& C : Layout.Rooms[1].Cells)
				{
					auto Flows = [this](const FIntPoint& Cell) { return Layout.Rooms[1].Cells.Contains(Cell) && Layout.At(Cell) == EGloamCell::Room && Apart(Cell, Layout.Start) >= 3 && !Layout.ChestCells.Contains(Cell) && Cell != Layout.ShrineCell && Cell != Layout.EventCell; };
					if (!Flows(C) || Flows(C - Way)) { continue; }
					FGloamCurrent Run;
					Run.Way = Way;
					for (FIntPoint At = C; Flows(At); At += Way) { Run.Cells.Add(At); }
					if (Run.Cells.Num() >= 3) { Runs.Add(Run); }
				}
			}
			if (Runs.Num() == 0) { return; }
			FGloamCurrent Run = Runs[Rng.RandHelper(Runs.Num())];
			if (Rng.FRand() < 0.5f) { Run.Way = FIntPoint(-Run.Way.X, -Run.Way.Y); }
			Ways.Currents.Add(Run);
		}

		// The water of the cracked bell goes round the hall and leaves its middle dry.
		void Spread()
		{
			TArray<FIntPoint> Work = Ways.Patches;
			for (int32 At = 0; At < Work.Num(); ++At)
			{
				const int32 Turn = Rng.RandHelper(4);
				for (int32 Side = 0; Side < 4; ++Side)
				{
					const FIntPoint Next = Work[At] + Sides[(Side + Turn) % 4];
					if (Work.Contains(Next) || !Layout.Rooms[0].Cells.Contains(Next) || FarSquared(Next, Layout.BossCell) < FMath::Square(Reach - 2)) { continue; }
					Work.Add(Next);
					Ways.Spread.Add(Next);
				}
			}
		}
	};
}

// ---------------------------------------------------------------- Shapes

bool GloamArenas::IsCore(const FIntPoint& Off, int32 Reach)
{
	if (Off.X > Reach) { return false; }
	if (Off.X * Off.X + Off.Y * Off.Y <= (Reach - 0.5) * (Reach - 0.5)) { return true; }
	// Before the gate, and round the hatch on the other side.
	return FMath::Abs(Off.Y) <= 1 && ((Off.X >= Reach - 1 && Off.X <= Reach) || (Off.X >= -Reach && Off.X <= 2 - Reach));
}

bool GloamArenas::Holds(EGloamFoeKind Boss, int32 Hall, const FIntPoint& Off, int32 Reach)
{
	const int32 X = Off.X;
	const int32 Y = Off.Y;
	const int32 AX = FMath::Abs(X);
	const int32 AY = FMath::Abs(Y);
	const int32 R = Reach;
	if (X > R || X < -(R + 2) || AY > R + 2) { return false; }
	if (IsCore(Off, R)) { return true; }
	const bool bFirst = Hall == 1;
	auto InDisc = [X, Y](int32 AtX, int32 AtY, double Radius) { return FMath::Square(X - AtX) + FMath::Square(Y - AtY) <= Radius * Radius; };
	switch (Boss)
	{
	case EGloamFoeKind::Underbloom:
		if (bFirst) { return AX <= R - 1 && AX + AY <= 2 * R; }
		return InDisc(-R, 0, 2.45) || InDisc(0, R, 2.45) || InDisc(0, -R, 2.45);
	case EGloamFoeKind::Lampwright:
		if (bFirst) { return AX >= R - 3 && AX <= R && AY >= R - 3 && AY <= R + 1; }
		return 2 * AX + AY <= 2 * R + 3;
	case EGloamFoeKind::MotherNacre:
		if (bFirst) { return 2 * AY <= 6 + R - X; }
		return InDisc(0, 3, R - 0.3) || InDisc(0, -3, R - 0.3);
	case EGloamFoeKind::ChoirmasterEbb:
		if (bFirst) { return (X >= 2 - R && AY <= R - 1) || InDisc(2 - R, 0, 4.4); }
		return AY <= 3 || AX <= 3;
	case EGloamFoeKind::OrphanEngine:
		if (bFirst) { return InDisc(0, 0, R + 0.3) || (X <= 0 && AY <= 1) || AX <= 1; }
		return AY <= R + 1 && (AX <= R - 1 || (AX == R && AY % 4 != 3));
	case EGloamFoeKind::MayorOfTin:
		if (bFirst) { return AX + AY <= R + 3; }
		return AY <= R - 2 || (AY == R - 1 && X > -(R + 1));
	case EGloamFoeKind::TheDream:
		if (bFirst) { return (X >= -R && X <= 1 && Y <= 2) || (X >= -1 && Y >= -2); }
		// Each quarter reaches further than the one before; the last cells of a quarter are cut straight, so that no spur is left.
		if (X > 0) { return Y > 0 ? false : AX <= R && AY <= R && AX + AY <= R + R / 2 + 1; }
		return Y > 0 ? AX <= R + 1 && AY <= R && AX + AY <= R + R / 2 + 2 : AX <= R + 2 && AY <= R + 2 && AX + AY <= R + R / 2 + 4;
	default:
		if (bFirst) { return InDisc(0, 0, R + 0.5) || (AX >= 2 && AX <= 4 && AY <= R + 1); }
		return InDisc(-2, 0, R + 0.5) || (X > 0 && AY <= 2);
	}
}

FText GloamArenas::Name(EGloamFoeKind Boss, int32 Hall)
{
	const int32 Which = FMath::Clamp(Hall, 0, HallsEach - 1);
	switch (Boss)
	{
	case EGloamFoeKind::Underbloom:     return Which == 0 ? LOCTEXT("Bloom0", "The Leaf") : Which == 1 ? LOCTEXT("Bloom1", "The Long Bed") : LOCTEXT("Bloom2", "The Clover Pit");
	case EGloamFoeKind::Lampwright:     return Which == 0 ? LOCTEXT("Lamp0", "The Eight Walls") : Which == 1 ? LOCTEXT("Lamp1", "The Four Stores") : LOCTEXT("Lamp2", "The Dry Dock");
	case EGloamFoeKind::MotherNacre:    return Which == 0 ? LOCTEXT("Nacre0", "The Shell") : Which == 1 ? LOCTEXT("Nacre1", "The Fan") : LOCTEXT("Nacre2", "The Twin Pools");
	case EGloamFoeKind::ChoirmasterEbb: return Which == 0 ? LOCTEXT("Ebb0", "The Listening Hall") : Which == 1 ? LOCTEXT("Ebb1", "The Apse") : LOCTEXT("Ebb2", "The Transept");
	case EGloamFoeKind::OrphanEngine:   return Which == 0 ? LOCTEXT("Engine0", "The Engine Shed") : Which == 1 ? LOCTEXT("Engine1", "The Turntable") : LOCTEXT("Engine2", "The Boiler Hall");
	case EGloamFoeKind::MayorOfTin:     return Which == 0 ? LOCTEXT("Mayor0", "The Market Square") : Which == 1 ? LOCTEXT("Mayor1", "The Terraces") : LOCTEXT("Mayor2", "The Long Square");
	case EGloamFoeKind::TheDream:       return Which == 0 ? LOCTEXT("Dream0", "The Bedroom") : Which == 1 ? LOCTEXT("Dream1", "Two Rooms at Once") : LOCTEXT("Dream2", "The Snail");
	default:                            return Which == 0 ? LOCTEXT("Clock0", "The Round Hall") : Which == 1 ? LOCTEXT("Clock1", "The Dial") : LOCTEXT("Clock2", "The Pendulum");
	}
}

int32 GloamArenas::HallOf(const FGloamFloorInfo& Info) { return Info.bBossFloor ? FMath::Clamp(static_cast<int32>(Info.Below.Arena), 0, HallsEach - 1) : 0; }

// ---------------------------------------------------------------- Furniture

bool GloamArenas::Dress(GloamSetPieces::FScene& Scene, EGloamFoeKind Boss, FGloamSetPlan& Out)
{
	using namespace GloamArenasLocal;
	const int32 Hall = HallOf(Scene.Facts);
	if (Hall == 0 || Scene.Plan.Rooms.Num() == 0 || !Scene.Plan.InGrid(Scene.Plan.GateInside)) { return false; }
	FHall H(Scene, Out);
	switch (Boss)
	{
	case EGloamFoeKind::Underbloom:     DressUnderbloom(H, Hall); break;
	case EGloamFoeKind::Lampwright:     DressLampwright(H, Hall); break;
	case EGloamFoeKind::MotherNacre:    DressNacre(H, Hall); break;
	case EGloamFoeKind::ChoirmasterEbb: DressEbb(H, Hall); break;
	case EGloamFoeKind::OrphanEngine:   DressEngine(H, Hall); break;
	case EGloamFoeKind::MayorOfTin:     DressMayor(H, Hall); break;
	case EGloamFoeKind::TheDream:       DressDream(H, Hall); break;
	default:                            DressMeridian(H, Hall); break;
	}
	H.Glow({ 90.f, 270.f });
	return true;
}

// ---------------------------------------------------------------- The state of the region

void GloamArenas::Lay(FGloamLayout& Layout, const FGloamFloorInfo& Info)
{
	using namespace GloamArenasLocal;
	const GloamConditions::FRow* Row = GloamConditions::Find(Layout.Ways.Condition);
	if (!Row || Row->Biome != Info.Biome || !IsHall(Layout)) { return; }
	FLayer Layer(Layout, Info);
	switch (Row->Rule)
	{
	case ERule::LowWater:     Layer.BareRoom(); break;
	case ERule::Broken:       { FGloamNook Nook; if (Layer.Dig(Nook)) { Layout.Secrets.Add(MoveTemp(Nook)); } break; }
	case ERule::Silted:
	{
		TArray<FGloamBar> Doors = Layer.SideDoors();
		if (Doors.Num() > 0) { Layout.Ways.Silt.Add(Doors[Layer.Rng.RandHelper(Doors.Num())]); }
		break;
	}
	case ERule::Overgrown:    Layout.Ways.Curtains = Layer.SideDoors(); break;
	case ERule::Overpressure: Layer.Spots(1, 3, Layout.Ways.Valves, 0); break;
	case ERule::Singing:      Layer.Spots(8, 3, Layout.Ways.Spots, 2); break;
	case ERule::Milky:        Layer.Spots(8, 3, Layout.Ways.Spots, 2); break;
	case ERule::LampsLit:
	case ERule::LampsOut:     Layer.Spots(6, 4, Layout.Ways.Spots, 2); break;
	case ERule::Turning:      Layer.Beam(); break;
	case ERule::FallenStar:   Layer.Star(); break;
	case ERule::PumpsRunning: Layer.Current(); break;
	case ERule::DyingBack:
	case ERule::Leaking:
	case ERule::Drought:      Layer.Patches(Row->Soak, 3); break;
	case ERule::CrackedBell:  Layer.Patches(Row->Soak, 2); Layer.Spread(); break;
	case ERule::HighWater:
	case ERule::InkFlood:
	case ERule::Thaw:
	case ERule::Mirror:       Layer.Pools(Row->Soak, FMath::Clamp(Row->SoakShare + 0.1f, 0.35f, 0.65f)); break;
	default: break;           // the others are a number, a light, or something that needs no place
	}
	const TArray<int32> Steps = GloamLevels::Distances(Layout, Layout.Start);
	int32 Most = -1;
	for (const FIntPoint& C : Layout.ChestCells)
	{
		const int32 Far = Steps[C.Y * Layout.Width + C.X];
		if (Far > Most) { Most = Far; Layout.Ways.LastChest = C; }
	}
}

FString GloamArenas::CheckLaid(const FGloamLayout& Layout, const FGloamFloorInfo& Info)
{
	using namespace GloamArenasLocal;
	if (!IsHall(Layout)) { return TEXT("no hall"); }
	const FGloamFloorPlan& Plan = Layout.Ways;
	const int32 Reach = ReachOf(Layout);
	if (Plan.Hatches.Num() > 0) { return TEXT("a second hatch in the hall of a boss"); }
	for (const TArray<FIntPoint>* List : { &Plan.Spots, &Plan.Valves, &Plan.Beams })
	{
		for (const FIntPoint& C : *List)
		{
			if (!Layout.IsOpen(C)) { return TEXT("something stands in rock"); }
			if (FarSquared(C, Layout.BossCell) < FMath::Square(Reach - 1)) { return TEXT("something stands where he fights"); }
			if (Apart(C, Layout.GateInside) < 2 || Apart(C, Layout.Exit) < 2 || Layout.ChestCells.Contains(C)) { return TEXT("something stands before the gate, the hatch or a chest"); }
		}
	}
	for (const FIntPoint& C : Plan.Patches) { if (!Layout.IsOpen(C) || FarSquared(C, Layout.BossCell) < FMath::Square(Reach - 1)) { return TEXT("something that burns lies where he fights"); } }
	for (const FGloamCurrent& Run : Plan.Currents) { for (const FIntPoint& C : Run.Cells) { if (!Layout.Rooms[1].Cells.Contains(C)) { return TEXT("a current in the hall"); } } }
	const TArray<int32> Steps = GloamFloorPlans::StepsPastSilt(Layout, Layout.Start);
	for (const FIntPoint& C : { Layout.BossCell, Layout.Exit, Layout.GateInside }) { if (Steps[C.Y * Layout.Width + C.X] == INDEX_NONE) { return TEXT("the way to him is shut"); } }
	const TArray<int32> Dug = GloamLevels::Distances(Layout, Layout.Start);
	for (const FIntPoint& C : Layout.ChestCells) { if (!Layout.IsOpen(C) || Dug[C.Y * Layout.Width + C.X] == INDEX_NONE) { return TEXT("a chest nobody can reach"); } }
	if (Layout.ChestCells.Num() > 0 && !Layout.ChestCells.Contains(Plan.LastChest)) { return TEXT("the last chest is not there"); }
	return FString();
}

TArray<FIntPoint> GloamArenas::Buds(const FGloamLayout& Layout, const FGloamFloorInfo& Info)
{
	using namespace GloamArenasLocal;
	TArray<FIntPoint> Out;
	const GloamConditions::FRow* Row = GloamConditions::Find(Info.Way.Condition);
	if (!Row || Row->Rule != ERule::InBud || Row->Biome != Info.Biome || !IsHall(Layout)) { return Out; }
	FRandomStream Rng = GloamDice::Stream(Info.Seed, GloamDice::EWho::Arena, 201);
	TArray<FIntPoint> Good;
	for (const FIntPoint& C : Layout.Rooms[0].Cells)
	{
		if (FarSquared(C, Layout.BossCell) >= FMath::Square(ReachOf(Layout) - 1) && !TouchesPassage(Layout, C) && Apart(C, Layout.GateInside) > 1 && Apart(C, Layout.Exit) > 1) { Good.Add(C); }
	}
	Mix(Good, Rng);
	for (const FIntPoint& C : Good)
	{
		if (Out.Num() >= BudsInHall) { break; }
		if (!Out.ContainsByPredicate([&C](const FIntPoint& Other) { return Apart(Other, C) < 5; })) { Out.Add(C); }
	}
	return Out;
}

float GloamArenas::SpotPace(const AActor* Who)
{
	const AGloamFloorState* State = AGloamFloorState::Find(Who);
	if (!State || !State->GetRow()) { return 1.f; }
	return State->IsPeace() ? 0.f : FMath::Clamp(State->GetRow()->Hazards, 0.6f, 1.5f);
}

// ---------------------------------------------------------------- The buds

AGloamArenaBuds::AGloamArenaBuds() { PrimaryActorTick.bCanEverTick = true; }

void AGloamArenaBuds::Fill(AGloamGameMode& InMode, const TArray<FIntPoint>& Cells)
{
	Mode = &InMode;
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	for (const FIntPoint& Cell : Cells)
	{
		FBud& One = Buds.AddDefaulted_GetRef();
		One.At = Info.CellToWorld(Cell);
		One.Body = Put(TEXT("SM_Root_BudOpen"), One.At, static_cast<float>(GetTypeHash(Cell) % 360u));
		One.Light = MakeLight(nullptr, One.At + FVector(0.0, 0.0, 120.0), FLinearColor(1.f, 0.66f, 0.34f), 7.f, 420.f);
	}
}

void AGloamArenaBuds::Eat(int32 Index, bool bQuiet)
{
	if (!Buds.IsValidIndex(Index) || Buds[Index].bEaten) { return; }
	FBud& One = Buds[Index];
	One.bEaten = true;
	if (USceneComponent* Seat = One.Body ? One.Body->GetAttachParent() : nullptr) { Seat->SetRelativeScale3D(FVector(1.0, 1.0, 0.35)); }
	if (One.Light) { One.Light->SetVisibility(false); }
	if (bQuiet) { return; }
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Motes(EGloamMote::Glint, One.At + FVector(0.0, 0.0, 70.0), FVector::UpVector, 20, 220.f, 0.8f, 1.2f, FLinearColor(1.f, 0.7f, 0.4f));
		Fx->Cue(EGloamCue::BudOpen, One.At);
	}
}

uint32 AGloamArenaBuds::Eaten() const
{
	uint32 Bits = 0;
	for (int32 Index = 0; Index < Buds.Num() && Index < 32; ++Index) { if (Buds[Index].bEaten) { Bits |= 1u << Index; } }
	return Bits;
}

void AGloamArenaBuds::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AGloamWizard* Hero = GetHero();
	if (!Hero || !Mode || !Mode->IsFloorReady()) { return; }
	const FVector Here = Hero->GetActorLocation();
	for (int32 Index = 0; Index < Buds.Num(); ++Index)
	{
		// Whoever is whole leaves it for later.
		if (Buds[Index].bEaten || Hero->HealthFraction() >= 0.995f || FVector::DistSquared2D(Buds[Index].At, Here) > FMath::Square(110.0)) { continue; }
		Hero->Heal(Hero->GetMaxHealth() * GloamConditions::BudHeals);
		Eat(Index, false);
	}
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamArenasLocal
{
	struct FArenasPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartArenas"; }
		virtual void Opens() override { GloamBelow::Open(GloamBelow::EPart::Arena); }

		virtual bool Make(AGloamGameMode& Mode) override
		{
			FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			if (!Info.bBossFloor) { return false; }
			if (const GloamConditions::FRow* State = GloamConditions::Find(ForcedState); State && State->Biome == Info.Biome && !FGloamExtrasHand::IsReopening(Mode)) { Info.Way.Condition = State->Id; }
			if (ForcedHall != INDEX_NONE && !FGloamExtrasHand::IsReopening(Mode)) { Info.Below.Arena = ForcedHall; }
			Info.Below.Arena = FMath::Clamp(static_cast<int32>(Info.Below.Arena), 0, GloamArenas::HallsEach - 1);
			if (Info.Below.Arena == 0) { return false; }
			FGloamLayout Other = GloamLayouts::Make(Info.Seed, EGloamFloorStyle::Arena, Info.Floor, Info.Biome, Info.BossKind, GloamForecast::AsideOf(Info.Seed, Info.Biome), Info.Below.Arena);
			if (Other.bPlain || !IsHall(Other))
			{
				UE_LOG(LogGloam, Warning, TEXT("Hall %d of boss %d did not pass on seed %d: the first one stands in"), static_cast<int32>(Info.Below.Arena), static_cast<int32>(Info.BossKind), Info.Seed);
				Info.Below.Arena = 0;
				return false;
			}
			if (const UGloamErrands* Errands = UGloamErrands::Get(&Mode)) { Errands->ShapeFloor(Other, Info.Floor, Info.Biome); }
			FGloamExtrasHand::Layout(Mode) = MoveTemp(Other);
			return true;
		}

		virtual void Shape(AGloamGameMode& Mode) override
		{
			const FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			if (Info.bBossFloor) { GloamArenas::Lay(FGloamExtrasHand::Layout(Mode), Info); }
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			const FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			UWorld* World = Mode.GetWorld();
			if (!Info.bBossFloor || !World) { return; }
			const TArray<FIntPoint> Cells = GloamArenas::Buds(FGloamExtrasHand::Layout(Mode), Info);
			if (Cells.Num() == 0) { return; }
			if (AGloamArenaBuds* Buds = World->SpawnActor<AGloamArenaBuds>()) { Buds->Fill(Mode, Cells); }
		}

		virtual void Ready(AGloamGameMode& Mode) override
		{
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			if (!Info.bBossFloor || Info.IsMooring() || FGloamExtrasHand::IsInside(&Mode) || FGloamExtrasHand::IsReopening(Mode)) { return; }
			if (UGloamUi* Ui = UGloamUi::Get(&Mode)) { Ui->Toast(GloamArenas::Name(Info.BossKind, GloamArenas::HallOf(Info)), FLinearColor(1.f, 0.78f, 0.45f)); }
		}

		virtual uint32 Mark(const AGloamGameMode& Mode) const override { const AGloamArenaBuds* Buds = GloamFindOne<AGloamArenaBuds>(&Mode); return Buds ? Buds->Eaten() : 0; }
		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
		{
			const AGloamArenaBuds* Buds = GloamFindOne<AGloamArenaBuds>(&Mode);
			if (!Buds) { return; }
			Out.Row();
			Out.Int("Buds", Buds->Eaten());
		}
		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override
		{
			AGloamArenaBuds* Buds = GloamFindOne<AGloamArenaBuds>(&Mode);
			const int32 Bits = In.Row(Id(), 0).Int32("Buds");
			for (int32 Index = 0; Buds && Index < GloamArenas::BudsInHall; ++Index) { if (Bits & (1 << Index)) { Buds->Eat(Index, true); } }
		}
	};
	FArenasPart ArenasPart;
}

// ---------------------------------------------------------------- Console

namespace GloamArenasConsole
{
	void Hall(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1) { UE_LOG(LogGloam, Display, TEXT("Gloam.Arenas.Hall 0|1|2, or off: as the floor says. From the next boss floor on")); return; }
		GloamArenasLocal::ForcedHall = Args[0].IsNumeric() ? FMath::Clamp(FCString::Atoi(*Args[0]), 0, GloamArenas::HallsEach - 1) : INDEX_NONE;
	}

	void Go(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1 || !GEngine) { UE_LOG(LogGloam, Display, TEXT("Gloam.Arenas.Go <boss> [0|1|2]")); return; }
		if (Args.Num() > 1) { Hall({ Args[1] }, World); }
		GEngine->Exec(World, *FString::Printf(TEXT("Gloam.Boss %s"), *Args[0]));
	}

	// The floor is made again in the region that knows the state, so on a boss floor this shows it at once.
	void State(const TArray<FString>& Args, UWorld* World)
	{
		const GloamConditions::FRow* Row = Args.Num() > 0 ? GloamConditions::Find(FName(*Args[0])) : nullptr;
		GloamArenasLocal::ForcedState = Row ? Row->Id : NAME_None;
		if (!Row || !GEngine)
		{
			FString Known;
			for (const GloamConditions::FRow& One : GloamConditions::Rows()) { Known += TEXT(" ") + One.Id.ToString(); }
			UE_LOG(LogGloam, Display, TEXT("Gloam.Arenas.State <id>, or off. Known:%s"), *Known);
			return;
		}
		GEngine->Exec(World, *FString::Printf(TEXT("Gloam.Biome %s"), *StaticEnum<EGloamBiome>()->GetNameStringByValue(static_cast<int64>(Row->Biome))));
	}

	void Look(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Mode || !Hero || !Mode->IsFloorReady() || !GloamArenasLocal::IsHall(FGloamExtrasHand::Layout(*Mode))) { return; }
		const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Mode);
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		const FVector Heart = Info.CellToWorld(Layout.BossCell);
		const FVector Gate = Info.CellToWorld(Layout.GateInside) - Heart;
		const float Angle = static_cast<float>(Gate.Rotation().Yaw) + (Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.f);
		FVector Spot;
		if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(Heart + GloamArenasLocal::Turned(Angle, Gate.Size2D() * (Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.7f)), 45.f, Spot)) { return; }
		Spot.Z = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		Hero->TeleportTo(Spot, Hero->GetActorRotation(), false, true);
	}

	void Report(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		if (!Info.bBossFloor) { UE_LOG(LogGloam, Display, TEXT("ARENA floor %d has no boss"), Info.Floor); return; }
		const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Mode);
		const AGloamFloorState* Below = AGloamFloorState::Find(Mode);
		const FString Bad = GloamArenas::CheckLaid(Layout, Info);
		UE_LOG(LogGloam, Display, TEXT("ARENA floor %d, seed %d: %s, hall %d \"%s\", %d cells; state %s; marked places run at %.2f; %s"), Info.Floor, Info.Seed, *GloamRules::Foe(Info.BossKind).Name.ToString(), GloamArenas::HallOf(Info),
			*GloamArenas::Name(Info.BossKind, GloamArenas::HallOf(Info)).ToString(), Layout.Rooms.Num() > 0 ? Layout.Rooms[0].Cells.Num() : 0, Below ? *Below->Report() : TEXT("none"), GloamArenas::SpotPace(Mode), Bad.IsEmpty() ? TEXT("sound") : *Bad);
	}

	FAutoConsoleCommandWithWorldAndArgs HallCommand(TEXT("Gloam.Arenas.Hall"), TEXT("Which hall every boss gets from the next boss floor on: Gloam.Arenas.Hall 0|1|2|off"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Hall));
	FAutoConsoleCommandWithWorldAndArgs GoCommand(TEXT("Gloam.Arenas.Go"), TEXT("To a boss in one of his halls: Gloam.Arenas.Go <boss> [0|1|2]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Go));
	FAutoConsoleCommandWithWorldAndArgs StateCommand(TEXT("Gloam.Arenas.State"), TEXT("A state of a region in the hall of a boss: Gloam.Arenas.State <id>|off"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&State));
	FAutoConsoleCommandWithWorldAndArgs LookCommand(TEXT("Gloam.Arenas.Look"), TEXT("Into the hall: Gloam.Arenas.Look <degrees from the gate> [share of the way to the wall]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Look));
	FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Arenas.Report"), TEXT("Which hall this is, and what the state of the region has put into it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Report));
}

#undef LOCTEXT_NAMESPACE
