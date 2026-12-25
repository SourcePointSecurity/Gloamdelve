// Round five, 5-B6: on the first floor after a boss two regions may grow into each other: ice among the kelp, paper lanterns in the
// boiler room. A third of the rooms belongs to the region that lies above: it lends six pieces, its hazard and three kinds of foes.
// Whether a floor is one is decided by GloamBelow (Info.Below.Border). Its large textures are not loaded for that: what is borrowed
// wears surfaces that every region has.
//
// The plan is pure. World/GloamBorderThings puts it there.
#pragma once

#include "GloamTypes.h"

struct FGloamLayout;

namespace GloamBorders
{
	inline constexpr int32 PieceKinds = 6;
	inline constexpr int32 FoeKinds = 3;
	inline constexpr int32 MostPieces = 40;
	inline constexpr float MostDeep = 146.f;            // from the wall: then the middle of the cell stays free to walk

	enum class EPattern : uint8 { Front, Side, Band, Pockets, Count };      // which rooms: the first ones, one side of the floor, a belt across, here and there

	struct FPiece
	{
		const TCHAR* Mesh = nullptr;
		FVector Size = FVector::ZeroVector;             // as it stands there: X away from the wall
		float Scale = 1.f;
		bool bTurned = false;                           // a quarter: its long side lies along the wall
		bool bSolid = true;
		EGloamMat Skin = EGloamMat::Slate;              // a surface that is loaded in every region
		FLinearColor Tint = FLinearColor::White;
	};
	TArray<FPiece> Pieces(EGloamBiome Old);             // PieceKinds of them, the light first
	FLinearColor LightOf(EGloamBiome Old);

	struct FSeat
	{
		FIntPoint Cell = FIntPoint(-1, -1);
		int32 Piece = 0;
		FVector Off = FVector::ZeroVector;              // from the middle of the cell
		float Yaw = 0.f;
	};

	struct FPlan
	{
		EGloamBiome Old = EGloamBiome::Count;           // Count: no border here
		EPattern Pattern = EPattern::Front;
		TArray<int32> Rooms;
		TArray<FIntPoint> Hazards;                      // the ones that belong to the old region now
		TArray<FIntPoint> Home;                         // every cell of those rooms: the rift of the Star Vault keeps to it
		TArray<FSeat> Seats;
		TArray<EGloamFoeKind> Foes;

		bool IsThere() const { return Old < EGloamBiome::Count && Rooms.Num() > 0; }
	};

	FPlan PlanFor(const FGloamLayout& Layout, const FGloamFloorInfo& Info);        // before Apply
	void Apply(FGloamLayout& Layout, const FPlan& Plan);                           // hazards change hands, no furniture on our cells
	TArray<EGloamFoeKind> Lent(EGloamBiome Old, EGloamBiome New, int32 Floor, FRandomStream& Rng);
	// Who was to live in those rooms makes room for the lent kinds. Groups with a leader, elites and animals of the wild stay what they are.
	int32 LendFoes(const FPlan& Plan, const FGloamLayout& Layout, const FGloamFloorInfo& Info, TArray<FGloamFoeSpawn>& Waiting);
	// The same with the plan of the floor that is being built, for the game mode.
	void LendFoes(const FGloamLayout& Layout, const FGloamFloorInfo& Info, TArray<FGloamFoeSpawn>& Waiting);
	// Empty when the plan keeps its promises, else the first broken one. For the tests.
	FString Check(const FPlan& Plan, const FGloamLayout& Layout, const FGloamFloorInfo& Info);
	const TCHAR* PatternName(EPattern Pattern);
}
