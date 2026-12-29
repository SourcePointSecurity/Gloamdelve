// Rooms put together from parts. A room has five places to fill, each picked by itself: the middle, the edge, the ground, the
// state and who is there. A list of rules forbids nonsense, at most two places are loud, and one room in five is nearly empty.
// Pure, like GloamLayout: no world, no actors. The same layout always gives the same recipes. Nothing here knows what a hero has
// seen: the book against repeats looks at Hand, which is cheap, and picks among floor numbers.
//
// Everything has a name instead of a number, so lists may grow in any place and nothing is lost in a save.
#pragma once

#include "GloamTypes.h"
#include "GloamLayout.h"

namespace GloamSetPieces { struct FScene; }
struct FGloamSetPlan;

enum class EGloamRoomPart : uint8 { Middle, Edge, Ground, State, Meet, Count };

// What an entry brings with it. Rules speak about these, so that a new entry needs no rules of its own.
namespace GloamTag
{
	enum EBits : uint32
	{
		Fire     = 1u << 0,       // burns, or is hot enough to
		Water    = 1u << 1,       // stands in water, or is water
		Cold     = 1u << 2,       // ice and what lives on it
		Oil      = 1u << 3,
		Volt     = 1u << 4,
		Paper    = 1u << 5,       // books, ink, wax: fine things that neither fire nor water would have left
		Wood     = 1u << 6,
		Plant    = 1u << 7,
		Cloth    = 1u << 8,
		Glass    = 1u << 9,
		Metal    = 1u << 10,
		Path     = 1u << 11,      // something runs, rolls or slides here and needs its way
		Hangs    = 1u << 12,      // falls from above: its mark on the floor must be seen
		Whole    = 1u << 13,      // fills the room from wall to wall
		Walls    = 1u << 14,      // needs the walls for itself
		Drop     = 1u << 15,      // a gap in the floor
		Light    = 1u << 16,      // works by its light
		Beasts   = 1u << 17,      // animals live in it
		People   = 1u << 18,      // somebody lives, works or prays here
		Slip     = 1u << 19,
		Loose    = 1u << 20,      // sand, rubble, ash
		Ruin     = 1u << 21,      // nobody has been here for long
		Shut     = 1u << 22,      // barricades
		Walks    = 1u << 23,      // foes that move through the room
		Lies     = 1u << 24,      // foes that lie or crouch on the floor
		Noise    = 1u << 25,
		Mark     = 1u << 26,      // its sign is small and on the floor
		Bare     = 1u << 27,      // the nearly empty room
		Steam    = 1u << 28,
		Fine     = 1u << 29,      // would not survive being wrecked
		Small    = 1u << 30,      // only in closets
		Ash      = 1u << 31       // it has burnt here
	};
}

struct FGloamRecipeRow
{
	const TCHAR* Id;
	EGloamRoomPart Place;
	int32 Share;                  // against the others of its place
	uint32 Tags;
	bool bLoud = false;
	int32 Least = 0;              // cells; middles only from here on
	bool bMiddle = false;         // something stands or happens in the middle
	FGloamBiomeMask Regions = FGloamBiomeMask::Full(); // one bit per EGloamBiome
	int32 From = 1;               // floor
	int32 Side = 0;               // cells the room must measure each way
	bool bMachine = false;        // only on floors that have a machine of F1
	bool bWay = false;            // only on floors with levels of D1
	bool bChasm = false;          // only where the layout has cut a chasm
};

struct FGloamRecipeRule
{
	EGloamRoomPart A;
	uint32 HasA;                  // any of these
	EGloamRoomPart B;
	uint32 HasB;                  // together with any of these
	const TCHAR* Why;
};

struct FGloamRoomRecipe
{
	FName Parts[static_cast<int32>(EGloamRoomPart::Count)];     // None: this place is left as the builder would have it

	FName Of(EGloamRoomPart Place) const { return Parts[static_cast<int32>(Place)]; }
	void Put(EGloamRoomPart Place, FName Id) { Parts[static_cast<int32>(Place)] = Id; }
	bool IsBare() const { return Of(EGloamRoomPart::Middle) == FName(TEXT("Bare")); }
};

namespace GloamRecipes
{
	// The levels of r5-levels (FGloamLayout::Levels), once they are joined. Without them every answer is no.
	template <typename TLayout>
	bool HasShaft(const TLayout& Layout, int32 Room)            // a hole one can fall through: the room is about that
	{
		if constexpr (requires { Layout.Levels.HasShaftIn(Room); }) { return Layout.Levels.HasShaftIn(Room); }
		else { return false; }
	}
	template <typename TLayout>
	bool IsMouth(const TLayout& Layout, const FIntPoint& Cell, int32 Reach)     // somebody steps out here
	{
		if constexpr (requires { Layout.Levels.IsMouth(Cell, Reach); }) { return Layout.Levels.IsMouth(Cell, Reach); }
		else { return false; }
	}

	// Hatches, clues and valves of r5-hatches (FGloamLayout::Ways), once they are joined: nothing large stands within Reach cells of one.
	template <typename TLayout>
	bool IsKept(const TLayout& Layout, const FIntPoint& Cell, int32 Reach)
	{
		if constexpr (requires { Layout.Ways.Kept; })
		{
			for (const FIntPoint& One : Layout.Ways.Kept) { if (FMath::Max(FMath::Abs(One.X - Cell.X), FMath::Abs(One.Y - Cell.Y)) <= Reach) { return true; } }
		}
		return false;
	}

	inline constexpr int32 MostLoud = 2;
	inline constexpr int32 BareEvery = 5;                       // one room in so many is kept nearly empty

	inline constexpr double OwnShare = 0.4;                     // of the middles of a region on one floor; one of 30 rooms would show nearly all of them otherwise
	inline constexpr int32 FewestMiddles = 4;                   // below this a floor borrows from the other hands

	inline constexpr int32 MostWalls = 3;                       // middles that only line the walls; there are nine of them, so more would come back at once

	struct FWish
	{
		FName Middle;                                           // console: the first room that can hold it gets this one
		FName Edge, Ground, State, Meet;                        // console: every room gets these, if its rules allow
		int32 KeepRoom = INDEX_NONE;                            // this room keeps the set it has: GloamLayouts::ForceSet, errands
		bool bMachines = false;                                 // the floor has a machine of F1
		bool bWays = false;                                     // the floor has levels of D1
		FName Machine;                                          // the great machine of this floor, and the room its plan has given it
		int32 MachineRoom = INDEX_NONE;
	};

	const TArray<FGloamRecipeRow>& Rows();
	const TArray<FGloamRecipeRule>& Rules();
	const FGloamRecipeRow* Find(EGloamRoomPart Place, FName Id);
	const TCHAR* PlaceName(EGloamRoomPart Place);
	EGloamRoomSet SetOf(FName Middle);                          // None when it is a piece of GloamRoomPieces, or Bare
	bool IsPiece(FName Middle);                                 // one of the twenty-four

	// Null when the two go together.
	const TCHAR* Quarrel(const FGloamRecipeRow& A, const FGloamRecipeRow& B);
	// Empty when the recipe keeps every rule.
	FString Check(const FGloamRoomRecipe& Recipe);
	int32 CountLoud(const FGloamRoomRecipe& Recipe);
	bool LivesIn(const FGloamRecipeRow& Row, EGloamBiome Biome);
	bool MayHold(const FGloamLayout& Layout, int32 Room, const FGloamRecipeRow& Row, EGloamBiome Biome, const FWish& Wish);

	// The crossing of a chasm that may go for a while: one cell wide, and the floor stays whole without it. (-1, -1) when there is none.
	FIntPoint RopeCell(const FGloamLayout& Layout, int32 Room);

	// The middles of a floor in the order in which they are laid out: the first ones that find a room are what the hero will see.
	// Costs a few microseconds, so the book against repeats can look at 64 floor numbers.
	// OutOwn: so many of them, the first ones, are the hand itself; a floor shows no others unless hardly any of them finds a room. It is
	// two fifths of what a region has. The floors of one road are hands of one deck (r5-dice), and hands that follow each other
	// have next to nothing in common.
	TArray<FName> Hand(int32 Seed, EGloamBiome Biome, int32 Floor, const FWish& Wish = FWish(), int32* OutOwn = nullptr);
	// How much of a hand was on the floors before: 0 none, 1 all of it. The first cards count for more.
	float Overlap(const TArray<FName>& Hand, const TArray<FName>& Before);

	// For the book against repeats: which of these floor numbers shows the least of what was on the floors before (the last floor first).
	// Hands sort out most of them; the best few are laid out whole, which costs one or two milliseconds each. The numbers are not changed and
	// nothing is bent: the same number stays the same floor.
	inline constexpr int32 LaidOut = 14;
	int32 Choose(const TArray<int32>& Seeds, EGloamBiome Biome, int32 Floor, const TArray<TArray<FName>>& Before,
		TFunctionRef<FGloamLayout(int32)> MakeLayout, const FWish& Wish = FWish());

	// One recipe for each room of the layout. Sets the rooms' sets to match, and takes hazards out of rooms whose middle is used now.
	TArray<FGloamRoomRecipe> Deal(FGloamLayout& Layout, EGloamBiome Biome, const FWish& Wish = FWish());

	// The names a hero has met on this floor, for the book against repeats and for GloamVariety.
	TArray<FName> MiddlesOf(const TArray<FGloamRoomRecipe>& Recipes);

	// ---- Dressing, called by the builder. All of it goes through GloamSetPieces::Claim, so none of it can cut a floor.
	struct FPart { const TCHAR* Name; FVector Size; bool bSolid; bool bNative; };       // bNative: Name is the end of SM_<Region>_
	using FPartName = TFunctionRef<FName(const TCHAR*)>;                                // SM_<Region>_<Name>, or its stand-in in the halls

	// The walls. False when the builder shall line them as it always did.
	bool DressEdge(GloamSetPieces::FScene& Scene, int32 Room, const FGloamRoomRecipe& Recipe, FPartName PartName, FGloamSetPlan& Out);
	// What lies about in this state, after the middle and before the walls.
	void DressState(GloamSetPieces::FScene& Scene, int32 Room, const FGloamRoomRecipe& Recipe, FPartName PartName, FGloamSetPlan& Out);
	bool IsWet(const FGloamRoomRecipe& Recipe);                 // shallow water in every cell

	// The ground that does something: patches of oil, ice, sand, grass or broken glass, on open cells away from the doors.
	struct FPatch { FName Ground; FVector At; float Radius; };
	void LayGround(const FGloamLayout& Layout, const FGloamFloorInfo& Facts, const TArray<FGloamRoomRecipe>& Recipes, TArray<FPatch>& Out);
}
