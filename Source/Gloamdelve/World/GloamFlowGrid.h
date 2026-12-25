// Walking answers from the floor grid: what is open, how far a step may go, and which way leads to the hero.
// Needs no navmesh, so foes always have a way to move. Private to package 5.
#pragma once

#include "GloamTypes.h"

class FGloamFlowGrid
{
public:
	void Reset();
	void Load(const FGloamFloorInfo& Info);
	bool IsLoaded() const { return Map.Width > 0; }

	// Solid things that stand on the floor.
	void AddDisc(const FVector& At, float Radius);
	void RemoveDisc(const FVector& At);                       // the disc nearest to this point, within 50 cm
	void BlockCell(const FIntPoint& Cell);                    // foes walk around this cell; it still counts as open
	void FreeCell(const FIntPoint& Cell);                     // and it is gone again
	void SetDeep(const FIntPoint& Cell, bool bDeep);          // no way at all for a while, like a cell that was never open: water, ice, slag
	void BlockCorner(const FIntPoint& Corner);                // no diagonal steps over this grid corner (a pillar stands there)
	void BlockEdge(const FIntPoint& A, const FIntPoint& B);   // something long stands on the line between two cells: foes walk round it
	void FreeEdge(const FIntPoint& A, const FIntPoint& B) { PutEdge(A, B, BitEdgeX, BitEdgeY, false); }      // and it is gone again
	void SetGate(const FIntPoint& Inside, const FIntPoint& Outside, bool bShut);
	bool IsGateShut(const FIntPoint& A, const FIntPoint& B) const { return HasEdge(A, B, BitGateX, BitGateY); }          // for the map, like the next one
	bool IsEdgeShut(const FIntPoint& A, const FIntPoint& B) const { return HasEdge(A, B, BitEdgeX, BitEdgeY); }
	void OpenCells(const TArray<FIntPoint>& Cells, EGloamCell As);   // a hidden room has been found

	// For furnishing: everything a set piece blocks can be taken back when it would cut the floor in two.
	struct FMark { TArray<uint8> Shut; };
	FMark Save() const { return { Shut }; }
	void Restore(const FMark& Mark) { Shut = Mark.Shut; }
	bool IsWhole(const FIntPoint& From) const;                // every open, unblocked cell can still be walked to
	void SetRoots(const TArray<FIntPoint>& Cells) { Roots = Cells; }    // floors with levels: one cell on each of the others. After Load

	bool IsFree(const FVector& At, float Margin = 0.f) const; // open cell, and not inside a solid thing
	FVector Inset(const FVector& At) const;                   // moved off nearby walls by the width of a body
	FVector Clamp(const FVector& From, const FVector& To) const;
	bool FindFreeNear(const FVector& Wanted, float Margin, FVector& Out) const;  // nearest free point, searching outward
	bool IsLineClear(const FVector& From, const FVector& To) const;

	// Flow toward the hero.
	void FlowFrom(const FIntPoint& HeroCell);                 // recomputes all distances
	int32 StepsAt(const FIntPoint& Cell) const;               // MAX_int32 when unreachable
	FVector Direction(const FVector& From, const FVector& HeroAt) const;

private:
	struct FDisc { FVector2D At; float Radius; };

	enum EShut : uint8 { BitCell = 1, BitCorner = 2, BitEdgeX = 4, BitEdgeY = 8, BitGateX = 16, BitGateY = 32 };   // edges belong to the cell before them

	bool Has(const FIntPoint& C, uint8 Bits) const { return Map.InGrid(C) && (Shut[Map.ToIndex(C)] & Bits) != 0; }
	bool HasEdge(const FIntPoint& A, const FIntPoint& B, uint8 X, uint8 Y) const;
	void PutEdge(const FIntPoint& A, const FIntPoint& B, uint8 X, uint8 Y, bool bOn);
	bool CanCross(const FIntPoint& A, const FIntPoint& B) const;   // for a straight line between touching cells
	bool CanStep(const FIntPoint& A, const FIntPoint& B) const;    // for a body walking from middle to middle

	FGloamFloorInfo Map;
	TArray<int32> Steps;
	TArray<FIntPoint> Roots;
	TMap<int32, EGloamCell> Under;                            // what the cells are that SetDeep has shut
	TArray<uint8> Shut;                                       // EShut bits for each cell
	TMap<int32, TArray<FDisc, TInlineAllocator<4>>> Discs;    // by cell, so a point only looks at its own neighbourhood
};
