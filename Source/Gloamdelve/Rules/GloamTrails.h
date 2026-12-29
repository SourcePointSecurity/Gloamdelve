// Tracks and rare beasts (6-B3). One ordinary floor in three has a trail of five to eight marks. At each mark the hero says where
// it goes on. Every beast has one habit, told at the first mark: who has read it can always tell the right way from the wrong one.
// A wrong turn costs one mark, two end the trail. Rules and tables; World/GloamTracks lays it on the floor.
#pragma once

#include "CoreMinimal.h"
#include "GloamTradesSave.h"
#include "Rules/GloamBiomeMask.h"

struct FGloamLayout;
enum class EGloamFoeKind : uint8;

namespace GloamTrails
{
	inline constexpr int32 FromFloor = 3;
	inline constexpr float Share = 1.f / 3.f;
	inline constexpr int32 LeastMarks = 5;
	inline constexpr int32 MostMarks = 8;
	inline constexpr int32 MostWrong = 2;               // this one ends it
	inline constexpr float CalmSeconds = 4.f;
	inline constexpr float CalmReach = 330.f;
	inline constexpr float Startles = 340.f;            // cm/s: who comes faster than this frightens it
	inline constexpr int32 Learns = 3;                  // Fieldcraft, for a trail that was followed to its end

	bool IsDue(int32 HeroSeed, int32 Floor, bool bBoss);     // asked of the floor menu when the floor before is left

	// What a beast needs of a floor. A floor whose rule fits calls its beast twice as often as the others.
	enum class ERule : uint8 { Any, Dark, Flooded, Cold, Crowded, Deep };
	struct FFacts { int32 Biome = 0; int32 Floor = 1; bool bDark = false; bool bFlooded = false; bool bCrowded = false; };
	bool Fits(ERule Rule, const FFacts& Facts);

	struct FSign { FText Right; FText Wrong; };         // what a mark shows on the two ways
	struct FBeast
	{
		FName Id;                                       // saved. Never rename
		FText Name;
		FText Habit;                                    // one sentence, told at the first mark and kept on the screen
		FText Hide;                                     // what the forge gets from it
		EGloamFoeKind Body = EGloamFoeKind(0);          // it moves and fights like this kind until it has a body of its own
		ERule Rule = ERule::Any;
		FGloamBiomeMask Regions = 0;                             // one bit for each EGloamBiome
		FLinearColor Colour = FLinearColor::White;
		float Health = 2.4f;                            // of its kind
		FSign Signs[4];
	};
	const TArray<FBeast>& Beasts();                     // ten
	const FBeast* Find(FName Id);
	FName Pick(const FFacts& Facts, int32 Seed, const FGloamTradesSave& Save);     // what was met last stays away

	struct FFork
	{
		FIntPoint Mark = FIntPoint(-1, -1);             // where the hero reads it
		FIntPoint Wrong = FIntPoint(-1, -1);            // where the wrong way leads; the right one leads to the next mark
		int32 Sign = 0;
		bool bRightFirst = true;                        // which of the two is offered first
	};
	struct FTrail
	{
		FName Beast;
		TArray<FFork> Marks;                            // five to eight; the last one lies one room before the den
		FIntPoint Den = FIntPoint(-1, -1);
		bool IsValid() const { return Marks.Num() >= LeastMarks && Den.X >= 0; }
	};
	// Not on every floor: a small one may have no room for it. Then there is none, and the floor has one extra less.
	FTrail Lay(const FGloamLayout& Layout, FName Beast, int32 Seed, const TSet<FIntPoint>& Avoid);

	// ---- Following it. bForgiven: Fieldcraft 3, the first wrong turn is noticed in time.
	enum class EStep : uint8 { On, Wrong, Forgiven, Lost, Den };
	void Begin(FGloamTradesSave& Save, int32 FloorSeed);          // a floor that was begun before goes on where it was
	EStep Choose(FGloamTradesSave& Save, const FTrail& Trail, bool bRight, bool bForgiven);
	int32 MarksLeft(const FGloamTradesSave& Save, const FTrail& Trail);

	enum EMet : int32 { Seen = 1, Hunted = 2, Calmed = 4, YoungTaken = 8 };
	void Met(FGloamTradesSave& Save, FName Beast, int32 How);
	int32 HidesOf(const FGloamTradesSave& Save, FName Beast);
	bool PayHides(FGloamTradesSave& Save, FName Beast, int32 Count);      // for the forge (6-E2)
}
