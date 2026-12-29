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
#include "Foes/GloamGatekeepers.h"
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

	// Each side has three four-hundred centimetre bays. Read a group of three bits
	// as left, middle, right. Groups are north, south, then behind the hatch.
	// The fighting floor stays clear and every bay is three cells wide and deep.
	struct FKeeperHall
	{
		uint16 Bays[3];
		const TCHAR* PillarMesh;
		FVector Size;
	};

	const FKeeperHall KeeperHalls[] = {
		{ { 0b010'010'010, 0b000'111'000, 0b010'111'010 }, TEXT("SM_Boiler_Pillar"), Pillar }, // KilnCaptain
		{ { 0b101'101'101, 0b111'101'010, 0b011'101'111 }, TEXT("SM_GrowthTall"), Growth }, // OrchardWidow
		{ { 0b000'000'111, 0b101'000'101, 0b011'000'111 }, TEXT("SM_Frost_Light"), FVector(60., 60., 220.) }, // FerrymanOfRime
		{ { 0b101'010'111, 0b010'010'101, 0b100'111'100 }, TEXT("SM_Town_Light"), FVector(60., 60., 220.) }, // MoonBroker
		{ { 0b010'111'111, 0b111'010'111, 0b010'010'111 }, TEXT("SM_Reef_Pillar"), Pillar }, // OssuarySaint
		{ { 0b101'010'101, 0b011'100'011, 0b110'001'110 }, TEXT("SM_Boiler_Light"), FVector(60., 60., 220.) }, // WireMother
		{ { 0b000'111'111, 0b111'101'111, 0b111'010'010 }, TEXT("SM_Ink_Light"), FVector(60., 60., 220.) }, // PageTurner
		{ { 0b101'101'111, 0b111'100'101, 0b101'111'101 }, TEXT("SM_VigilLamp"), FVector(90., 90., 200.) }, // CombRegent
		{ { 0b010'001'010, 0b010'011'010, 0b100'000'101 }, TEXT("SM_Star_Pillar"), Pillar }, // ChainStar
		{ { 0b011'111'011, 0b100'110'110, 0b110'001'001 }, TEXT("SM_Kelp_Pillar"), Pillar }, // MireBeacon
		{ { 0b111'101'101, 0b001'010'100, 0b111'111'010 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // RibKing
		{ { 0b101'010'010, 0b010'101'111, 0b010'101'010 }, TEXT("SM_OrganPipes"), Pipes }, // WellSinger
		{ { 0b010'001'101, 0b101'100'001, 0b100'001'110 }, TEXT("SM_Frost_Pillar"), Pillar }, // ShardHeron
		{ { 0b100'111'101, 0b111'111'000, 0b111'000'011 }, TEXT("SM_Boiler_Pillar"), Pillar }, // TarAdmiral
		{ { 0b010'110'010, 0b001'100'001, 0b011'110'011 }, TEXT("SM_Star_Light"), FVector(60., 60., 220.) }, // EclipseTwin
		{ { 0b111'111'001, 0b110'111'111, 0b111'110'100 }, TEXT("SM_Reef_Pillar"), Pillar }, // LastAurora
		{ { 0b111'010'100, 0b110'000'101, 0b101'100'100 }, TEXT("SM_Ink_Light"), FVector(60., 60., 220.) }, // SableMaw
		{ { 0b111'000'111, 0b011'001'110, 0b000'010'011 }, TEXT("SM_Reef_Pillar"), Pillar }, // FacetWarden
		{ { 0b111'011'001, 0b110'011'110, 0b001'011'101 }, TEXT("SM_Star_Light"), FVector(60., 60., 220.) }, // GaleRook
		{ { 0b111'001'111, 0b001'100'101, 0b100'111'011 }, TEXT("SM_GrowthTall"), Growth }, // RootGovernor
		{ { 0b100'111'110, 0b010'101'101, 0b011'000'001 }, TEXT("SM_Frost_Pillar"), Pillar }, // CenserBear
		{ { 0b100'010'011, 0b101'111'001, 0b100'011'011 }, TEXT("SM_Reef_Pillar"), Pillar }, // TideEmpress
		{ { 0b101'110'100, 0b000'111'101, 0b100'101'011 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // BellDiver
		{ { 0b000'110'111, 0b011'010'111, 0b101'010'001 }, TEXT("SM_GrowthTall"), Growth }, // TangleHart
		{ { 0b011'011'010, 0b101'000'111, 0b000'110'100 }, TEXT("SM_Boiler_Pillar"), Pillar }, // PistonDrake
		{ { 0b101'101'001, 0b101'010'011, 0b001'010'101 }, TEXT("SM_Reef_Pillar"), Pillar }, // GlassScorpion
		{ { 0b100'010'001, 0b100'100'100, 0b001'111'001 }, TEXT("SM_Star_Pillar"), Pillar }, // MoonHarvester
		{ { 0b110'110'010, 0b101'100'000, 0b011'110'010 }, TEXT("SM_Ink_Light"), FVector(60., 60., 220.) }, // BlackQuill
		{ { 0b001'101'101, 0b101'000'011, 0b111'010'101 }, TEXT("SM_Frost_Light"), FVector(60., 60., 220.) }, // WhiteCrucible
		{ { 0b001'000'101, 0b101'001'111, 0b100'110'000 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // SaltMatron
		{ { 0b110'010'010, 0b010'010'110, 0b101'101'110 }, TEXT("SM_GrowthTall"), Growth }, // OrchidHydra
		{ { 0b100'010'010, 0b101'100'011, 0b010'111'001 }, TEXT("SM_Reef_Pillar"), Pillar }, // SapphireJudge
		{ { 0b011'111'000, 0b111'010'001, 0b000'101'010 }, TEXT("SM_OrganPipes"), Pipes }, // BronzeAbbot
		{ { 0b111'100'001, 0b110'010'111, 0b000'001'110 }, TEXT("SM_Boiler_Light"), FVector(60., 60., 220.) }, // FlourTitan
		{ { 0b100'001'011, 0b111'001'110, 0b110'110'011 }, TEXT("SM_Town_Light"), FVector(60., 60., 220.) }, // NightPorter
		{ { 0b010'100'110, 0b011'100'100, 0b101'110'011 }, TEXT("SM_Boiler_Pillar"), Pillar }, // SpoolHound
		{ { 0b110'011'000, 0b001'010'011, 0b000'011'011 }, TEXT("SM_VigilLamp"), FVector(90., 90., 200.) }, // RoyalDrone
		{ { 0b100'010'101, 0b011'010'110, 0b011'001'000 }, TEXT("SM_Kelp_Pillar"), Pillar }, // FenOracle
		{ { 0b010'100'101, 0b011'101'110, 0b111'101'000 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // IvoryCarver
		{ { 0b111'100'011, 0b001'111'101, 0b011'010'000 }, TEXT("SM_Star_Pillar"), Pillar }, // KeeperOfDawn
		{ { 0b000'010'101, 0b110'100'010, 0b010'100'011 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // BaleenMonarch
		{ { 0b001'111'010, 0b110'101'001, 0b100'101'000 }, TEXT("SM_GrowthTall"), Growth }, // VerdigrisLord
		{ { 0b010'011'101, 0b101'110'000, 0b000'100'110 }, TEXT("SM_Ink_Light"), FVector(60., 60., 220.) }, // SkiffOfMirrors
		{ { 0b110'001'111, 0b110'101'100, 0b100'011'100 }, TEXT("SM_Boiler_Pillar"), Pillar }, // PottersBull
		{ { 0b001'000'111, 0b101'011'110, 0b001'011'001 }, TEXT("SM_Kelp_Pillar"), Pillar }, // ScarletSleeper
		{ { 0b110'011'001, 0b101'100'110, 0b111'001'010 }, TEXT("SM_Star_Pillar"), Pillar }, // NorthDuelist
		{ { 0b011'111'010, 0b010'011'111, 0b100'101'101 }, TEXT("SM_OrganPipes"), Pipes }, // DustCantor
		{ { 0b100'100'010, 0b010'110'000, 0b011'100'111 }, TEXT("SM_VigilLamp"), FVector(90., 90., 200.) }, // MotherTallow
		{ { 0b110'110'101, 0b111'101'110, 0b001'001'101 }, TEXT("SM_Town_Light"), FVector(60., 60., 220.) }, // HookMarshal
		{ { 0b011'010'011, 0b011'000'011, 0b101'010'000 }, TEXT("SM_Boiler_Light"), FVector(60., 60., 220.) }, // DynamoRay
		{ { 0b001'000'011, 0b110'000'110, 0b110'101'000 }, TEXT("SM_GrowthTall"), Growth }, // ReedBaron
		{ { 0b110'101'010, 0b011'000'101, 0b101'000'001 }, TEXT("SM_Star_Light"), FVector(60., 60., 220.) }, // NoonJackal
		{ { 0b000'011'010, 0b101'011'011, 0b101'111'110 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // FoamSculptor
		{ { 0b111'110'000, 0b001'010'010, 0b110'010'000 }, TEXT("SM_Town_Light"), FVector(60., 60., 220.) }, // BasaltAlbatross
		{ { 0b010'110'111, 0b110'100'001, 0b110'000'010 }, TEXT("SM_Boiler_Pillar"), Pillar }, // SulfurWyrm
		{ { 0b110'010'001, 0b111'000'001, 0b010'111'011 }, TEXT("SM_Kelp_Pillar"), Pillar }, // ScrewPine
		{ { 0b101'010'110, 0b110'110'001, 0b011'001'100 }, TEXT("SM_Reef_Pillar"), Pillar }, // RubyBehemoth
		{ { 0b110'100'100, 0b011'001'101, 0b101'111'100 }, TEXT("SM_Ink_Light"), FVector(60., 60., 220.) }, // FoldedAdmiral
		{ { 0b101'001'000, 0b010'000'111, 0b110'101'011 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // JarBearer
		{ { 0b101'011'101, 0b001'011'110, 0b111'100'110 }, TEXT("SM_Boiler_Light"), FVector(60., 60., 220.) }, // ReefSmith
		{ { 0b100'110'010, 0b100'100'111, 0b011'111'110 }, TEXT("SM_Reef_Pillar"), Pillar }, // IronHarpoon
		{ { 0b101'110'101, 0b111'001'001, 0b110'111'001 }, TEXT("SM_Town_Light"), FVector(60., 60., 220.) }, // LaceWeaver
		{ { 0b111'010'110, 0b110'100'000, 0b100'111'111 }, TEXT("SM_GrowthTall"), Growth }, // SpineColossus
		{ { 0b010'011'011, 0b011'010'001, 0b000'010'110 }, TEXT("SM_Star_Light"), FVector(60., 60., 220.) }, // FossilQueen
		{ { 0b010'001'001, 0b111'011'010, 0b000'110'110 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // FossilRam
		{ { 0b000'011'001, 0b101'001'101, 0b010'010'011 }, TEXT("SM_Star_Pillar"), Pillar }, // UmbraOracle
		{ { 0b111'101'100, 0b111'100'010, 0b001'111'111 }, TEXT("SM_Boiler_Pillar"), Pillar }, // CinderIsle
		{ { 0b110'011'011, 0b100'011'001, 0b100'100'011 }, TEXT("SM_Ink_Light"), FVector(60., 60., 220.) }, // IndigoSpinner
		{ { 0b100'110'011, 0b100'000'111, 0b011'101'010 }, TEXT("SM_Kelp_Pillar"), Pillar }, // BladeHeron
		{ { 0b110'011'010, 0b010'101'100, 0b101'111'010 }, TEXT("SM_Frost_Pillar"), Pillar }, // FloeBreaker
		{ { 0b101'111'000, 0b110'111'010, 0b100'100'110 }, TEXT("SM_OrganPipes"), Pipes }, // SpiralSinger
		{ { 0b110'000'111, 0b100'100'101, 0b010'001'111 }, TEXT("SM_Reef_Pillar"), Pillar }, // SawtoothKing
		{ { 0b110'101'111, 0b101'100'010, 0b110'010'100 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // CageMother
		{ { 0b011'101'011, 0b000'110'001, 0b011'001'001 }, TEXT("SM_Star_Pillar"), Pillar }, // LightningStag
		{ { 0b111'110'011, 0b100'011'000, 0b110'100'110 }, TEXT("SM_Star_Light"), FVector(60., 60., 220.) }, // EmeraldMeteor
		{ { 0b000'101'011, 0b101'011'000, 0b010'110'011 }, TEXT("SM_Ink_Light"), FVector(60., 60., 220.) }, // WorldChain
		{ { 0b011'111'100, 0b001'010'111, 0b000'111'100 }, TEXT("SM_Boiler_Light"), FVector(60., 60., 220.) }, // SootHound
		{ { 0b001'110'110, 0b100'001'111, 0b010'100'111 }, TEXT("SM_GrowthTall"), Growth }, // ThornBride
		{ { 0b010'100'001, 0b100'110'111, 0b011'000'010 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // OssifiedWhaler
		{ { 0b000'100'111, 0b011'010'010, 0b001'011'011 }, TEXT("SM_Star_Pillar"), Pillar }, // WardenOfGlass
		{ { 0b011'100'000, 0b010'100'010, 0b100'111'001 }, TEXT("SM_Town_Light"), FVector(60., 60., 220.) }, // Sailmaker
		{ { 0b100'101'001, 0b001'110'001, 0b110'111'110 }, TEXT("SM_Frost_Pillar"), Pillar }, // DrownedHeir
		{ { 0b001'111'000, 0b010'011'001, 0b011'101'101 }, TEXT("SM_Frost_Light"), FVector(60., 60., 220.) }, // BoneNavigator
		{ { 0b001'111'110, 0b101'011'001, 0b111'101'001 }, TEXT("SM_Boiler_Light"), FVector(60., 60., 220.) }, // WestViper
		{ { 0b100'000'110, 0b010'011'000, 0b010'110'110 }, TEXT("SM_Frost_Pillar"), Pillar }, // WhiteNarwhal
		{ { 0b001'100'010, 0b011'111'101, 0b011'011'011 }, TEXT("SM_Star_Light"), FVector(60., 60., 220.) }, // StarCradle
		{ { 0b011'001'011, 0b110'101'110, 0b010'010'100 }, TEXT("SM_Halls_Statue"), FVector(120., 120., 300.) }, // PetalRonin
		{ { 0b101'110'001, 0b001'111'011, 0b110'011'111 }, TEXT("SM_VigilLamp"), FVector(90., 90., 200.) }, // SunBelow
	};
	static_assert(UE_ARRAY_COUNT(KeeperHalls) == GloamGatekeepers::Count);

	bool KeeperBay(const FKeeperHall& Room, int32 Hall, int32 X, int32 Y, int32 Reach)
	{
		if (FMath::Abs(X) < Reach && FMath::Abs(Y) < Reach) { return true; }
		const int32 Bits = Room.Bays[FMath::Clamp(Hall, 0, 2)];
		const int32 Along = X <= -Reach ? Y : X;
		const int32 Shift = X <= -Reach ? 0 : (Y >= Reach ? 6 : 3);
		if (X >= Reach || FMath::Abs(Along) >= Reach) { return false; }
		if (FMath::Abs(Along) <= 1) { return (Bits & (2 << Shift)) != 0; }
		return FMath::Abs(Along) >= Reach - 3 && (Bits & ((Along < 0 ? 4 : 1) << Shift)) != 0;
	}

	void DressKeeper(FHall& H, const GloamGatekeepers::FEntry& Gate, int32 Hall)
	{
		const FKeeperHall& Room = KeeperHalls[GloamGatekeepers::Index(Gate.Kind)];
		const float Turn = (GloamGatekeepers::Index(Gate.Kind) % 4 - 1.5f) * 7.f;
		// A lever in the second hall can drop a chandelier into the fight.
		if (Hall == 1)
		{
			const int32 Group = H.Out.Groups++;
			if (H.Handle(EGloamWork::Lever, Lever, 42.f + Turn, Group)) { H.Hang({ 54.f + Turn, 234.f + Turn }, 0.54, Group); }
		}
		switch (Gate.Element)
		{
		case EGloamElement::Ember:
			H.Works(EGloamWork::OilBarrel, Oil, { 58.f + Turn, 228.f + Turn });
			H.Works(EGloamWork::RollBarrel, Roll, { 124.f, 311.f });
			break;
		case EGloamElement::Brine:
			H.Works(EGloamWork::IceBlock, Ice, { 55.f, 132.f, 228.f, 305.f });
			break;
		case EGloamElement::Volt:
			H.Works(EGloamWork::VoltCoil, Coil, { 101.f + Turn, 281.f + Turn }, 420.f);
			H.Works(EGloamWork::TurnLight, FVector(130., 130., 300.), { 53.f }, 940.f);
			break;
		case EGloamElement::Venom:
			H.Works(EGloamWork::InkVat, Oil, { 48.f + Turn, 136.f + Turn, 224.f + Turn, 312.f + Turn });
			H.Works(EGloamWork::OilBarrel, Oil, { 92.f, 267.f });
			break;
		case EGloamElement::Shade:
			H.Works(EGloamWork::BookTower, Books, { 69.f + Turn, 130.f + Turn, 227.f + Turn, 291.f + Turn });
			H.Works(EGloamWork::InkVat, Oil, { 172.f, 322.f });
			break;
		case EGloamElement::Frost:
			H.Works(EGloamWork::IceBlock, Ice, { 70.f, 151.f, 219.f, 294.f });
			H.Works(EGloamWork::RollBarrel, Roll, { 117.f + Turn, 251.f + Turn });
			break;
		case EGloamElement::Radiance:
			H.Works(EGloamWork::TurnLight, FVector(130., 130., 300.), { 70.f + Turn, 250.f + Turn }, 910.f);
			H.Works(EGloamWork::VoltCoil, Coil, { 123.f, 301.f }, 360.f);
			H.Glow({ 42.f, 136.f, 230.f, 316.f });
			break;
		case EGloamElement::Wind:
			H.Works(EGloamWork::RollBarrel, Roll, { 50.f + Turn, 94.f + Turn, 142.f + Turn, 225.f + Turn, 268.f + Turn, 315.f + Turn });
			H.Works(EGloamWork::VoltCoil, Coil, { 171.f }, 405.f);
			break;
		case EGloamElement::Earth:
			H.Works(EGloamWork::BookTower, Books, { 62.f + Turn, 128.f + Turn, 235.f + Turn });
			H.Works(EGloamWork::RollBarrel, Roll, { 102.f, 278.f, 318.f });
			break;
		default:
			H.Works(EGloamWork::RollBarrel, Roll, { 56.f + Turn, 134.f + Turn, 236.f + Turn, 314.f + Turn });
			break;
		}
		H.Stand(Room.PillarMesh, Room.Size, { 42.f, 72.f, 113.f, 144.f, 217.f, 252.f, 287.f, 318.f }, 0.93f);
		if (Hall == 0)
		{
			H.Spots({ 30.f + Turn, 90.f + Turn, 150.f + Turn, 210.f + Turn, 270.f + Turn, 330.f + Turn }, 0.66, 170.f);
		}
		else if (Hall == 1)
		{
			H.Spots({ 0.f, 120.f, 240.f }, 0.48, 166.f);
			H.Spots({ 60.f, 180.f, 300.f }, 0.76, 190.f);
		}
		else
		{
			H.Spots({ 36.f, 108.f, 180.f, 252.f, 324.f }, 0.72, 180.f);
			H.SpotsDeep({ 62.f, 90.f, 118.f, 180.f, 242.f, 270.f, 298.f }, 178.f);
		}
	}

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
	if (GloamGatekeepers::IsKeeper(Boss))
	{
		return GloamArenasLocal::KeeperBay(GloamArenasLocal::KeeperHalls[GloamGatekeepers::Index(Boss)], Hall, X, Y, R);
	}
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
	case EGloamFoeKind::KilnCaptain: return Which == 0 ? LOCTEXT("GateKilnCaptain0", "Cinder Basin") : Which == 1 ? LOCTEXT("GateKilnCaptain1", "The Chain Pier") : LOCTEXT("GateKilnCaptain2", "The Long Crucible");
	case EGloamFoeKind::OrchardWidow: return Which == 0 ? LOCTEXT("GateOrchardWidow0", "The Graft") : Which == 1 ? LOCTEXT("GateOrchardWidow1", "The Eight Arbours") : LOCTEXT("GateOrchardWidow2", "Sickle Grove");
	case EGloamFoeKind::FerrymanOfRime: return Which == 0 ? LOCTEXT("GateFerrymanOfRime0", "The Last Crossing") : Which == 1 ? LOCTEXT("GateFerrymanOfRime1", "The Ice Lock") : LOCTEXT("GateFerrymanOfRime2", "Driftwood Moorings");
	case EGloamFoeKind::MoonBroker: return Which == 0 ? LOCTEXT("GateMoonBroker0", "The Auction Block") : Which == 1 ? LOCTEXT("GateMoonBroker1", "The Scale House") : LOCTEXT("GateMoonBroker2", "The Open Purse");
	case EGloamFoeKind::OssuarySaint: return Which == 0 ? LOCTEXT("GateOssuarySaint0", "The Ossuary") : Which == 1 ? LOCTEXT("GateOssuarySaint1", "The Coral Nave") : LOCTEXT("GateOssuarySaint2", "The Open Tomb");
	case EGloamFoeKind::WireMother: return Which == 0 ? LOCTEXT("GateWireMother0", "The Loom House") : Which == 1 ? LOCTEXT("GateWireMother1", "The Broken Circuit") : LOCTEXT("GateWireMother2", "The Crooked Shuttle");
	case EGloamFoeKind::PageTurner: return Which == 0 ? LOCTEXT("GatePageTurner0", "The Index") : Which == 1 ? LOCTEXT("GatePageTurner1", "The Open Book") : LOCTEXT("GatePageTurner2", "The Uncut Folio");
	case EGloamFoeKind::CombRegent: return Which == 0 ? LOCTEXT("GateCombRegent0", "The Amber Cell") : Which == 1 ? LOCTEXT("GateCombRegent1", "The Swarm Chamber") : LOCTEXT("GateCombRegent2", "The Wax Palace");
	case EGloamFoeKind::ChainStar: return Which == 0 ? LOCTEXT("GateChainStar0", "The Solitary") : Which == 1 ? LOCTEXT("GateChainStar1", "The Cruciform Gaol") : LOCTEXT("GateChainStar2", "Ward Nine");
	case EGloamFoeKind::MireBeacon: return Which == 0 ? LOCTEXT("GateMireBeacon0", "Lantern Island") : Which == 1 ? LOCTEXT("GateMireBeacon1", "The Drowned Causeway") : LOCTEXT("GateMireBeacon2", "The Sinking House");
	case EGloamFoeKind::RibKing: return Which == 0 ? LOCTEXT("GateRibKing0", "The Rib Cage") : Which == 1 ? LOCTEXT("GateRibKing1", "The Bone Road") : LOCTEXT("GateRibKing2", "The Hollow Skull");
	case EGloamFoeKind::WellSinger: return Which == 0 ? LOCTEXT("GateWellSinger0", "The Sounding Board") : Which == 1 ? LOCTEXT("GateWellSinger1", "The Double Well") : LOCTEXT("GateWellSinger2", "The Lower Choir");
	case EGloamFoeKind::ShardHeron: return Which == 0 ? LOCTEXT("GateShardHeron0", "The Cold Nest") : Which == 1 ? LOCTEXT("GateShardHeron1", "The Shears") : LOCTEXT("GateShardHeron2", "The Split Floe");
	case EGloamFoeKind::TarAdmiral: return Which == 0 ? LOCTEXT("GateTarAdmiral0", "The Burning Slip") : Which == 1 ? LOCTEXT("GateTarAdmiral1", "The Oil Pans") : LOCTEXT("GateTarAdmiral2", "The Broken Breakwater");
	case EGloamFoeKind::EclipseTwin: return Which == 0 ? LOCTEXT("GateEclipseTwin0", "The Solar Court") : Which == 1 ? LOCTEXT("GateEclipseTwin1", "The Long Shadow") : LOCTEXT("GateEclipseTwin2", "The False Midnight");
	case EGloamFoeKind::LastAurora: return Which == 0 ? LOCTEXT("GateLastAurora0", "The Bright Shore") : Which == 1 ? LOCTEXT("GateLastAurora1", "The Lighthouse Floor") : LOCTEXT("GateLastAurora2", "The Far Horizon");
	case EGloamFoeKind::SableMaw: return Which == 0 ? LOCTEXT("GateSableMaw0", "Flood Table") : Which == 1 ? LOCTEXT("GateSableMaw1", "Black Run") : LOCTEXT("GateSableMaw2", "The Sluice Mouth");
	case EGloamFoeKind::FacetWarden: return Which == 0 ? LOCTEXT("GateFacetWarden0", "The Broken Geode") : Which == 1 ? LOCTEXT("GateFacetWarden1", "The Mine Face") : LOCTEXT("GateFacetWarden2", "The Split Vein");
	case EGloamFoeKind::GaleRook: return Which == 0 ? LOCTEXT("GateGaleRook0", "Ropewalk") : Which == 1 ? LOCTEXT("GateGaleRook1", "High Mast") : LOCTEXT("GateGaleRook2", "The Crows Roost");
	case EGloamFoeKind::RootGovernor: return Which == 0 ? LOCTEXT("GateRootGovernor0", "The Mill of Roots") : Which == 1 ? LOCTEXT("GateRootGovernor1", "Mossy Clutch") : LOCTEXT("GateRootGovernor2", "The Heartwood Gate");
	case EGloamFoeKind::CenserBear: return Which == 0 ? LOCTEXT("GateCenserBear0", "The Incense Steps") : Which == 1 ? LOCTEXT("GateCenserBear1", "Winter Altar") : LOCTEXT("GateCenserBear2", "Bluebell Shrine");
	case EGloamFoeKind::TideEmpress: return Which == 0 ? LOCTEXT("GateTideEmpress0", "The Shell Dais") : Which == 1 ? LOCTEXT("GateTideEmpress1", "Crown Landing") : LOCTEXT("GateTideEmpress2", "The Empty Throne");
	case EGloamFoeKind::BellDiver: return Which == 0 ? LOCTEXT("GateBellDiver0", "The Drowned Parade") : Which == 1 ? LOCTEXT("GateBellDiver1", "The Sounding Line") : LOCTEXT("GateBellDiver2", "The Pressure Vault");
	case EGloamFoeKind::TangleHart: return Which == 0 ? LOCTEXT("GateTangleHart0", "Deer Path") : Which == 1 ? LOCTEXT("GateTangleHart1", "The Split Antler") : LOCTEXT("GateTangleHart2", "Thorny Canopy");
	case EGloamFoeKind::PistonDrake: return Which == 0 ? LOCTEXT("GatePistonDrake0", "The Dragon Pit") : Which == 1 ? LOCTEXT("GatePistonDrake1", "Firing Floor") : LOCTEXT("GatePistonDrake2", "The Open Kiln");
	case EGloamFoeKind::GlassScorpion: return Which == 0 ? LOCTEXT("GateGlassScorpion0", "The Broken Lens") : Which == 1 ? LOCTEXT("GateGlassScorpion1", "Venom Sink") : LOCTEXT("GateGlassScorpion2", "Glass Galleries");
	case EGloamFoeKind::MoonHarvester: return Which == 0 ? LOCTEXT("GateMoonHarvester0", "Harvest Moon") : Which == 1 ? LOCTEXT("GateMoonHarvester1", "The Silver Cut") : LOCTEXT("GateMoonHarvester2", "The Lost Crescent");
	case EGloamFoeKind::BlackQuill: return Which == 0 ? LOCTEXT("GateBlackQuill0", "Scriptorium") : Which == 1 ? LOCTEXT("GateBlackQuill1", "The Broken Spine") : LOCTEXT("GateBlackQuill2", "Hall of Last Words");
	case EGloamFoeKind::WhiteCrucible: return Which == 0 ? LOCTEXT("GateWhiteCrucible0", "Rime Vents") : Which == 1 ? LOCTEXT("GateWhiteCrucible1", "The Thaw") : LOCTEXT("GateWhiteCrucible2", "The Frozen Ladle");
	case EGloamFoeKind::SaltMatron: return Which == 0 ? LOCTEXT("GateSaltMatron0", "Salt Fingers") : Which == 1 ? LOCTEXT("GateSaltMatron1", "The Cured Stair") : LOCTEXT("GateSaltMatron2", "The Graven Table");
	case EGloamFoeKind::OrchidHydra: return Which == 0 ? LOCTEXT("GateOrchidHydra0", "Three Wells") : Which == 1 ? LOCTEXT("GateOrchidHydra1", "The Hanging Garden") : LOCTEXT("GateOrchidHydra2", "Venom Terrace");
	case EGloamFoeKind::SapphireJudge: return Which == 0 ? LOCTEXT("GateSapphireJudge0", "Lower Court") : Which == 1 ? LOCTEXT("GateSapphireJudge1", "Hall of Appeals") : LOCTEXT("GateSapphireJudge2", "The Silent Jury");
	case EGloamFoeKind::BronzeAbbot: return Which == 0 ? LOCTEXT("GateBronzeAbbot0", "Outer Cloister") : Which == 1 ? LOCTEXT("GateBronzeAbbot1", "Oratory") : LOCTEXT("GateBronzeAbbot2", "The Last Procession");
	case EGloamFoeKind::FlourTitan: return Which == 0 ? LOCTEXT("GateFlourTitan0", "Milling Yard") : Which == 1 ? LOCTEXT("GateFlourTitan1", "Grain Loft") : LOCTEXT("GateFlourTitan2", "The Iron Hopper");
	case EGloamFoeKind::NightPorter: return Which == 0 ? LOCTEXT("GateNightPorter0", "Night Gate") : Which == 1 ? LOCTEXT("GateNightPorter1", "Lost Property") : LOCTEXT("GateNightPorter2", "The Empty Arcade");
	case EGloamFoeKind::SpoolHound: return Which == 0 ? LOCTEXT("GateSpoolHound0", "The Threading Hall") : Which == 1 ? LOCTEXT("GateSpoolHound1", "Loom Walk") : LOCTEXT("GateSpoolHound2", "Shuttle Gate");
	case EGloamFoeKind::RoyalDrone: return Which == 0 ? LOCTEXT("GateRoyalDrone0", "The Brood Yard") : Which == 1 ? LOCTEXT("GateRoyalDrone1", "The Wax Pit") : LOCTEXT("GateRoyalDrone2", "The Amber Nursery");
	case EGloamFoeKind::FenOracle: return Which == 0 ? LOCTEXT("GateFenOracle0", "The Reed Beds") : Which == 1 ? LOCTEXT("GateFenOracle1", "Smoky Landing") : LOCTEXT("GateFenOracle2", "Candle Marsh");
	case EGloamFoeKind::IvoryCarver: return Which == 0 ? LOCTEXT("GateIvoryCarver0", "The White Workshop") : Which == 1 ? LOCTEXT("GateIvoryCarver1", "Tusk Yard") : LOCTEXT("GateIvoryCarver2", "The Mammoth Grave");
	case EGloamFoeKind::KeeperOfDawn: return Which == 0 ? LOCTEXT("GateKeeperOfDawn0", "Morning Well") : Which == 1 ? LOCTEXT("GateKeeperOfDawn1", "The Sun Dial") : LOCTEXT("GateKeeperOfDawn2", "Horizon Gate");
	case EGloamFoeKind::BaleenMonarch: return Which == 0 ? LOCTEXT("GateBaleenMonarch0", "The Palace Afloat") : Which == 1 ? LOCTEXT("GateBaleenMonarch1", "Baleen Passage") : LOCTEXT("GateBaleenMonarch2", "The Old Song");
	case EGloamFoeKind::VerdigrisLord: return Which == 0 ? LOCTEXT("GateVerdigrisLord0", "Penny Landing") : Which == 1 ? LOCTEXT("GateVerdigrisLord1", "The Green Mint") : LOCTEXT("GateVerdigrisLord2", "Copper Flats");
	case EGloamFoeKind::SkiffOfMirrors: return Which == 0 ? LOCTEXT("GateSkiffOfMirrors0", "The Quicksilver Bend") : Which == 1 ? LOCTEXT("GateSkiffOfMirrors1", "Reflection Pool") : LOCTEXT("GateSkiffOfMirrors2", "The Other Quay");
	case EGloamFoeKind::PottersBull: return Which == 0 ? LOCTEXT("GatePottersBull0", "Potters Gate") : Which == 1 ? LOCTEXT("GatePottersBull1", "The Kiln Mouth") : LOCTEXT("GatePottersBull2", "The Clay Ring");
	case EGloamFoeKind::ScarletSleeper: return Which == 0 ? LOCTEXT("GateScarletSleeper0", "The Scarlet Bed") : Which == 1 ? LOCTEXT("GateScarletSleeper1", "Poppy Dream") : LOCTEXT("GateScarletSleeper2", "The Last Drowse");
	case EGloamFoeKind::NorthDuelist: return Which == 0 ? LOCTEXT("GateNorthDuelist0", "The Needle Court") : Which == 1 ? LOCTEXT("GateNorthDuelist1", "North Dais") : LOCTEXT("GateNorthDuelist2", "The Compass Rose");
	case EGloamFoeKind::DustCantor: return Which == 0 ? LOCTEXT("GateDustCantor0", "Moth Chapel") : Which == 1 ? LOCTEXT("GateDustCantor1", "The High Bell") : LOCTEXT("GateDustCantor2", "The Velvet Choir");
	case EGloamFoeKind::MotherTallow: return Which == 0 ? LOCTEXT("GateMotherTallow0", "The Candle Train") : Which == 1 ? LOCTEXT("GateMotherTallow1", "The Wax Grotto") : LOCTEXT("GateMotherTallow2", "Light Harbour");
	case EGloamFoeKind::HookMarshal: return Which == 0 ? LOCTEXT("GateHookMarshal0", "The Ninth Winch") : Which == 1 ? LOCTEXT("GateHookMarshal1", "The Cargo Hold") : LOCTEXT("GateHookMarshal2", "Broken Gantry");
	case EGloamFoeKind::DynamoRay: return Which == 0 ? LOCTEXT("GateDynamoRay0", "The Electric Lock") : Which == 1 ? LOCTEXT("GateDynamoRay1", "Ray Station") : LOCTEXT("GateDynamoRay2", "Copper Raceway");
	case EGloamFoeKind::ReedBaron: return Which == 0 ? LOCTEXT("GateReedBaron0", "Long Lily Dam") : Which == 1 ? LOCTEXT("GateReedBaron1", "Baron Pool") : LOCTEXT("GateReedBaron2", "The Pad Garden");
	case EGloamFoeKind::NoonJackal: return Which == 0 ? LOCTEXT("GateNoonJackal0", "Dog Star Rise") : Which == 1 ? LOCTEXT("GateNoonJackal1", "The Noon Gate") : LOCTEXT("GateNoonJackal2", "The Shadow Clock");
	case EGloamFoeKind::FoamSculptor: return Which == 0 ? LOCTEXT("GateFoamSculptor0", "The Foam Quarry") : Which == 1 ? LOCTEXT("GateFoamSculptor1", "The Sculptors Bath") : LOCTEXT("GateFoamSculptor2", "The Marble Rim");
	case EGloamFoeKind::BasaltAlbatross: return Which == 0 ? LOCTEXT("GateBasaltAlbatross0", "The Basalt Perch") : Which == 1 ? LOCTEXT("GateBasaltAlbatross1", "The Black Aerie") : LOCTEXT("GateBasaltAlbatross2", "The Long Drop");
	case EGloamFoeKind::SulfurWyrm: return Which == 0 ? LOCTEXT("GateSulfurWyrm0", "Sulfur Wells") : Which == 1 ? LOCTEXT("GateSulfurWyrm1", "The Yellow Vein") : LOCTEXT("GateSulfurWyrm2", "The Smoking Throat");
	case EGloamFoeKind::ScrewPine: return Which == 0 ? LOCTEXT("GateScrewPine0", "The Twisted Root") : Which == 1 ? LOCTEXT("GateScrewPine1", "The Pine Seat") : LOCTEXT("GateScrewPine2", "Thorn Terrace");
	case EGloamFoeKind::RubyBehemoth: return Which == 0 ? LOCTEXT("GateRubyBehemoth0", "Ruby Gorge") : Which == 1 ? LOCTEXT("GateRubyBehemoth1", "The Red Mine") : LOCTEXT("GateRubyBehemoth2", "The Splinter Hall");
	case EGloamFoeKind::FoldedAdmiral: return Which == 0 ? LOCTEXT("GateFoldedAdmiral0", "The Origami Yard") : Which == 1 ? LOCTEXT("GateFoldedAdmiral1", "Admiralty Fold") : LOCTEXT("GateFoldedAdmiral2", "The Paper Shore");
	case EGloamFoeKind::JarBearer: return Which == 0 ? LOCTEXT("GateJarBearer0", "The Hanging Spring") : Which == 1 ? LOCTEXT("GateJarBearer1", "The Cistern Floor") : LOCTEXT("GateJarBearer2", "The Broken Well");
	case EGloamFoeKind::ReefSmith: return Which == 0 ? LOCTEXT("GateReefSmith0", "The Red Forge") : Which == 1 ? LOCTEXT("GateReefSmith1", "Breakers Anvil") : LOCTEXT("GateReefSmith2", "The Glass Foundry");
	case EGloamFoeKind::IronHarpoon: return Which == 0 ? LOCTEXT("GateIronHarpoon0", "The Harpoon Rack") : Which == 1 ? LOCTEXT("GateIronHarpoon1", "The Hunter Hide") : LOCTEXT("GateIronHarpoon2", "The Blood Channel");
	case EGloamFoeKind::LaceWeaver: return Which == 0 ? LOCTEXT("GateLaceWeaver0", "The Wind Loom") : Which == 1 ? LOCTEXT("GateLaceWeaver1", "The Great Sail") : LOCTEXT("GateLaceWeaver2", "The Lace Bridge");
	case EGloamFoeKind::SpineColossus: return Which == 0 ? LOCTEXT("GateSpineColossus0", "The Spiny Bed") : Which == 1 ? LOCTEXT("GateSpineColossus1", "The Black Pin") : LOCTEXT("GateSpineColossus2", "The Thorn Crown");
	case EGloamFoeKind::FossilQueen: return Which == 0 ? LOCTEXT("GateFossilQueen0", "The Golden Hive") : Which == 1 ? LOCTEXT("GateFossilQueen1", "Amber Chamber") : LOCTEXT("GateFossilQueen2", "The Resin Spring");
	case EGloamFoeKind::FossilRam: return Which == 0 ? LOCTEXT("GateFossilRam0", "The Chalk Arch") : Which == 1 ? LOCTEXT("GateFossilRam1", "The Horn Maze") : LOCTEXT("GateFossilRam2", "White Canyon");
	case EGloamFoeKind::UmbraOracle: return Which == 0 ? LOCTEXT("GateUmbraOracle0", "The Lunar Mirror") : Which == 1 ? LOCTEXT("GateUmbraOracle1", "The Black Halo") : LOCTEXT("GateUmbraOracle2", "Night Observatory");
	case EGloamFoeKind::CinderIsle: return Which == 0 ? LOCTEXT("GateCinderIsle0", "The Floating Crag") : Which == 1 ? LOCTEXT("GateCinderIsle1", "Ash Basin") : LOCTEXT("GateCinderIsle2", "The Stone Raft");
	case EGloamFoeKind::IndigoSpinner: return Which == 0 ? LOCTEXT("GateIndigoSpinner0", "The Indigo Loom") : Which == 1 ? LOCTEXT("GateIndigoSpinner1", "The Dyewell") : LOCTEXT("GateIndigoSpinner2", "Blue Crescent");
	case EGloamFoeKind::BladeHeron: return Which == 0 ? LOCTEXT("GateBladeHeron0", "Sedge Palace") : Which == 1 ? LOCTEXT("GateBladeHeron1", "The Reed Duel") : LOCTEXT("GateBladeHeron2", "The Heron Walk");
	case EGloamFoeKind::FloeBreaker: return Which == 0 ? LOCTEXT("GateFloeBreaker0", "The Frozen Bow") : Which == 1 ? LOCTEXT("GateFloeBreaker1", "The Broken Wake") : LOCTEXT("GateFloeBreaker2", "The Lost Hold");
	case EGloamFoeKind::SpiralSinger: return Which == 0 ? LOCTEXT("GateSpiralSinger0", "The Resonance Hall") : Which == 1 ? LOCTEXT("GateSpiralSinger1", "The Spiral Stair") : LOCTEXT("GateSpiralSinger2", "The Empty Shell");
	case EGloamFoeKind::SawtoothKing: return Which == 0 ? LOCTEXT("GateSawtoothKing0", "The Feeding Ground") : Which == 1 ? LOCTEXT("GateSawtoothKing1", "The Tooth Gate") : LOCTEXT("GateSawtoothKing2", "The Red Shoal");
	case EGloamFoeKind::CageMother: return Which == 0 ? LOCTEXT("GateCageMother0", "Oyster Landing") : Which == 1 ? LOCTEXT("GateCageMother1", "The White Pearl") : LOCTEXT("GateCageMother2", "The Cage Garden");
	case EGloamFoeKind::LightningStag: return Which == 0 ? LOCTEXT("GateLightningStag0", "The Antler Grove") : Which == 1 ? LOCTEXT("GateLightningStag1", "The Sky Rod") : LOCTEXT("GateLightningStag2", "The Thunder Vault");
	case EGloamFoeKind::EmeraldMeteor: return Which == 0 ? LOCTEXT("GateEmeraldMeteor0", "The Comet Heart") : Which == 1 ? LOCTEXT("GateEmeraldMeteor1", "The Fallen Star") : LOCTEXT("GateEmeraldMeteor2", "The Green Scar");
	case EGloamFoeKind::WorldChain: return Which == 0 ? LOCTEXT("GateWorldChain0", "The Last Shackle") : Which == 1 ? LOCTEXT("GateWorldChain1", "The Chain Pit") : LOCTEXT("GateWorldChain2", "The World Well");
	case EGloamFoeKind::SootHound: return Which == 0 ? LOCTEXT("GateSootHound0", "The Soot Den") : Which == 1 ? LOCTEXT("GateSootHound1", "The Furnace Walk") : LOCTEXT("GateSootHound2", "The Hound Pit");
	case EGloamFoeKind::ThornBride: return Which == 0 ? LOCTEXT("GateThornBride0", "The Wedding Arch") : Which == 1 ? LOCTEXT("GateThornBride1", "The Fallen Veil") : LOCTEXT("GateThornBride2", "The Thorn Ring");
	case EGloamFoeKind::OssifiedWhaler: return Which == 0 ? LOCTEXT("GateOssifiedWhaler0", "A Mariners Grave") : Which == 1 ? LOCTEXT("GateOssifiedWhaler1", "The Rib Dock") : LOCTEXT("GateOssifiedWhaler2", "The Final Crossing");
	case EGloamFoeKind::WardenOfGlass: return Which == 0 ? LOCTEXT("GateWardenOfGlass0", "The Mirrored Cell") : Which == 1 ? LOCTEXT("GateWardenOfGlass1", "The Crystal Lock") : LOCTEXT("GateWardenOfGlass2", "The Prism Court");
	case EGloamFoeKind::Sailmaker: return Which == 0 ? LOCTEXT("GateSailmaker0", "The Tailors Loft") : Which == 1 ? LOCTEXT("GateSailmaker1", "The Ripped Sail") : LOCTEXT("GateSailmaker2", "The Cord Bridge");
	case EGloamFoeKind::DrownedHeir: return Which == 0 ? LOCTEXT("GateDrownedHeir0", "The Cold Throne") : Which == 1 ? LOCTEXT("GateDrownedHeir1", "The Sunken Court") : LOCTEXT("GateDrownedHeir2", "The Ice Crown");
	case EGloamFoeKind::BoneNavigator: return Which == 0 ? LOCTEXT("GateBoneNavigator0", "The Blue Passage") : Which == 1 ? LOCTEXT("GateBoneNavigator1", "The Northern Sky") : LOCTEXT("GateBoneNavigator2", "The Ivory Reach");
	case EGloamFoeKind::WestViper: return Which == 0 ? LOCTEXT("GateWestViper0", "The Snake Court") : Which == 1 ? LOCTEXT("GateWestViper1", "The Western Gate") : LOCTEXT("GateWestViper2", "The Crooked Dial");
	case EGloamFoeKind::WhiteNarwhal: return Which == 0 ? LOCTEXT("GateWhiteNarwhal0", "The Ivory Run") : Which == 1 ? LOCTEXT("GateWhiteNarwhal1", "The Frozen Hunt") : LOCTEXT("GateWhiteNarwhal2", "The Spiral Scar");
	case EGloamFoeKind::StarCradle: return Which == 0 ? LOCTEXT("GateStarCradle0", "The New Star") : Which == 1 ? LOCTEXT("GateStarCradle1", "The Hanging Cradle") : LOCTEXT("GateStarCradle2", "The Silver Nest");
	case EGloamFoeKind::PetalRonin: return Which == 0 ? LOCTEXT("GatePetalRonin0", "The Stone Duel") : Which == 1 ? LOCTEXT("GatePetalRonin1", "The Last Petal") : LOCTEXT("GatePetalRonin2", "The Sword Altar");
	case EGloamFoeKind::SunBelow: return Which == 0 ? LOCTEXT("GateSunBelow0", "The Second Sky") : Which == 1 ? LOCTEXT("GateSunBelow1", "The First Dawn") : LOCTEXT("GateSunBelow2", "The Root of Light");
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
	const auto* Gate = GloamGatekeepers::Find(Boss);
	if ((!Gate && Hall == 0) || Scene.Plan.Rooms.Num() == 0 || !Scene.Plan.InGrid(Scene.Plan.GateInside)) { return false; }
	FHall H(Scene, Out);
	if (Gate)
	{
		DressKeeper(H, *Gate, Hall);
		H.Glow({ 90.f, 270.f });
		return true;
	}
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
