// Made-up heroes who walk down with numbers only, for the variety meter: by the rules of round four, and by those of the book.
// For the tests, for Gloam.Variety and for the console program in Ahead/Core/Dice. The game itself does not need it.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamVariety.h"

namespace GloamWalks
{
	enum class EHow : uint8
	{
		RoundFour,      // shapes are rolled up to four times, events leave out the last four, rooms look at the last two floors
		Plain,          // own dice, the first number that comes: what the tables say when nobody chooses
		Book,           // 5-A2: the best of GloamRoadPick::LoneTries numbers for each floor
		Roads           // 8-A6: the numbers of the road that was taken
	};

	struct FSetup
	{
		int32 Heroes = 60;
		int32 Floors = 30;
		int32 Tide = 0;
		bool bBuild = true;                             // makes the floor plans too: half a millisecond each
		int32 Tries = 0;                                // numbers to look at; 0: as many as the game does
		int32 FirstHero = 1;
	};
	TArray<GloamVariety::FWalk> Walk(EHow How, const FSetup& Setup);

	// Of the forecasts that were made on the way: how many said something else than what was built. Borrowed: floors, those of a boss left
	// out, where fewer than GloamRecipes::FewestMiddles of their own hand found a room, so that they took some of another; that is no fault.
	struct FTruth { int32 Floors = 0; int32 WrongEvents = 0; int32 WrongRooms = 0; int32 Borrowed = 0; double PickSeconds = 0.0; double WorstPick = 0.0; int32 Picks = 0; };
	const FTruth& LastTruth();

	TArray<FName> Lists();                              // all of today's
	TArray<FName> Face();                               // what makes a floor look like another one

	FString Report(int32 Heroes, int32 Floors, bool bBuild);       // all four side by side, in words
}
