// Round five, 5-C1: hatches that show what waits. From floor 3 a floor has two hatches, on one floor in four three. A plate at each
// tells the region and its state, the shape, the danger and one gain. The hero takes one, the others close.
//
// THE PLATE IS ALWAYS TRUE. A plate is made from the number of the floor behind it (FGloamWayDown), and that floor is made from
// the same number. Before a plate is shown the game looks at 64 numbers and takes the one that repeats least of what this hero
// has seen; it never bends the dice of a floor afterwards.
//
// These are the rules. World/GloamHatchesBelow places the hatches, Ui/GloamHatchPage is the plate.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamFloorMenu.h"
#include "Rules/GloamWays.h"

struct FGloamLayout;
enum class EGloamShape4 : uint8;

namespace GloamHatches
{
	inline constexpr int32 FromFloor = 3;
	inline constexpr float ThreeShare = 0.25f;
	inline constexpr int32 Numbers = 64;                // looked at for each plate

	// ---- Danger, one word.
	extern const FName Quiet, Rough, Cruel;
	struct FDanger
	{
		FName Id;
		FText Name;
		FText Line;                                     // for the plate
		float Foes = 1.f;                               // how many
		float Luck = 0.f;
		bool bGilded = false;                           // at least one Gilded item in the last chest
		FLinearColor Colour = FLinearColor::White;
		int32 Marks = 1;                                // drawn beside the word, so that it can be read without colours
	};
	const TArray<FDanger>& Dangers();
	const FDanger& DangerOf(FName Id);                  // a floor without a word: as many foes as ever, no luck

	// ---- One gain.
	extern const FName GainChest, GainRoom, GainLens, GainParts, GainFilings, GainTonic, GainXp, GainTrader;
	struct FGain
	{
		FName Id;
		FText Line;                                     // for the plate. {0} is the crafting part of the region
		FName Icon;
		float Weight = 1.f;
	};
	const TArray<FGain>& Gains();
	const FGain* GainOf(FName Id);
	FText GainLine(FName Id, EGloamBiome Biome);
	inline constexpr float FilingsMore = 1.5f;
	inline constexpr float XpMore = 1.1f;
	inline constexpr int32 PartsMore = 3;

	// ---- Reading a number. Pure: nothing but the arguments decides, and the floor is built with exactly these.
	EGloamFloorStyle StyleOf(int32 Floor, int32 Seed);
	FName ShapeOf(int32 Floor, int32 Seed, EGloamBiome Biome);
	FName ShapeName(EGloamFloorStyle Style, EGloamShape4 Shape);
	FText ShapeLine(FName Shape);                       // "The Long Galleries"
	FGloamWayDown Read(int32 Floor, int32 Seed, EGloamBiome Biome);      // without danger and gain
	// What of it the hero has seen lately. 0: nothing. Beside: plates of the same choice.
	int32 Repeats(const FGloamWaysSave& Ways, EGloamBiome Biome, const FGloamWayDown& Way, const TArray<FGloamWayDown>& Beside);
	inline constexpr int32 Bearable = 300;              // below it a number may stay though it repeats a little: a front, a shape three floors back
	// Of so many numbers the one that repeats least, by this list and by the book of the dice (events, rooms, foes at the front).
	int32 LeastRepeated(const FGloamHeroSave& Hero, EGloamBiome Biome, int32 Floor, uint32 Dice, const TArray<FGloamWayDown>& Beside);

	// ---- The choice.
	int32 HowMany(int32 Floor, int32 Seed, int32 More = 0);             // hatches on this floor
	struct FPlate
	{
		FGloamWayDown Way;
		EGloamBiome Biome = EGloamBiome::DrownedHalls;
	};
	// The plates of the floor with this number, the exit first. Behind the exit lies what the road has planned (World/GloamRoadPick), if
	// that does not repeat anything by now. The same floor always shows the same ones: Settle writes them down. Empty where one hatch lies.
	TArray<FPlate> Offer(const FGloamHeroSave& Hero, int32 Floor, int32 Seed);
	// The same hatch if the hero crosses to another road first. From floor 36 on that road may lead through another region.
	FPlate Under(const FPlate& Plate, const FGloamHeroSave& Hero, EGloamRoad Road);

	// ---- The saved hero. All of these are for UGloamHero::Change.
	bool Take(FGloamHeroSave& Hero, const FPlate& Plate);
	// Before a floor is made, after the hero stands on it: finds its number. A floor chosen on a plate keeps it; one that is made
	// again after a fall keeps its place, its danger and its gain and gets other rooms. Without a plate the road says the number.
	// Wanted: the event an errand waits for on this floor.
	bool Settle(FGloamHeroSave& Hero, int32 Floor, EGloamEvent Wanted = EGloamEvent::None);

	// The extras of the floor the hero is on, with what was due. Settle strikes off what came once the hero goes on, and not before:
	// a floor that is made again after a fall still has it.
	GloamFloorMenu::FMenu MenuOf(const FGloamHeroSave& Hero, int32 Floor, int32 Seed);

	// ---- What danger and gain do. On top of the road; Quiet stays quiet on every road.
	float FoeCount(const FGloamFloorInfo& Info, float Before);
	float FoeTaste(const FGloamFloorInfo& Info, EGloamFoeKind Kind);     // of the state of the region and of the past
	float Luck(const FGloamFloorInfo& Info);
	float Filings(const FGloamFloorInfo& Info);
	float Xp(const FGloamFloorInfo& Info);
	EGloamEvent EventFor(const FGloamFloorInfo& Info, const FGloamLayout& Layout, EGloamEvent Before);
	EGloamRarity LeastIn(const FGloamFloorInfo& Info, const FGloamLayout& Layout, const FIntPoint& Chest);

	// ---- Words.
	// Where something lies, as one sees it on the screen: "up and to the left, a long way".
	FText Whither(const FVector& From, const FVector& To);
	FString Report(const FGloamWaysSave& Ways);
}
