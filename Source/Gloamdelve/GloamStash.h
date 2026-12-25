// The chest of Old Tobit at the Mooring: items shared by all heroes. Kept in its own file with a backup.
// OWNER: package 1.
//
// An item moves between two files, and the power can go out between the two writes. So a move is noted in the stash file
// first, then the hero is written, then the stash is written again without the note. A note that is still there on loading
// is settled by looking into the hero's file: if the hero has the item the stash does not, and the other way round.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/SaveGame.h"
#include "UObject/Object.h"
#include "GloamStash.generated.h"

class UGloamGameInstance;
class UGloamHero;

// A move that was begun. Which way it went does not matter: the hero's file decides who has the item.
USTRUCT()
struct FGloamStashMove
{
	GENERATED_BODY()

	UPROPERTY() FGuid Hero;
	UPROPERTY() FGloamItem Item;
};

UCLASS()
class UGloamStashSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 0;
	UPROPERTY() TArray<FGloamItem> Items;
	UPROPERTY() TArray<FGloamStashMove> Moves;                           // begun, not yet known to be finished
};

UCLASS()
class UGloamStash : public UObject
{
	GENERATED_BODY()

public:
	FSimpleMulticastDelegate OnChanged;

	const TArray<FGloamItem>& Items() const { return Cells; }            // StashSize long, or longer after Grow; empty items fill the gaps
	void Grow(int32 Room);                                               // Tobit has made more room, for all heroes and for good. Never smaller
	int32 FreeCells() const;
	bool IsUsable() const { return !bRefused; }                          // false when the file cannot even be copied aside: nothing goes in or out
	bool WasUnreadable() const { return bWasUnreadable; }                // the file was damaged when it was loaded

	// An item is always in exactly one place: both files are written before either move is final.
	bool PutIn(UGloamHero* Hero, int32 PackIndex);                       // false when full or locked in place
	bool TakeOut(UGloamHero* Hero, int32 Index);                         // false when the pack is full
	bool Move(int32 From, int32 To);
	void Sort();

	void Load();                                                         // falls back to the backup; never overwrites a file it cannot read
	bool Save(bool bBlocking);

	// For the game instance.
	bool Holds(const FGuid& ItemId) const;
	const FString& SlotName() const { return Slot; }
	void EndPlayAlong();                                                 // a temporary hero has gone: back to what is on the disk

	// For tests only: another file, and a power cut after the first or the second write of a move.
	void UseSlot(const FString& Name) { Slot = Name; }
	int32 StopAfterWrite = 0;

private:
	UGloamGameInstance* Game() const;
	bool MayMove(const UGloamHero* Hero) const;
	bool SetAside();                                                     // copies unreadable files to a name of their own
	bool Finish(UGloamHero* Hero);                                       // the hero's file, then the stash without the note

	TArray<FGloamItem> Cells;
	TArray<FGloamStashMove> Moves;
	FString Slot = TEXT("Stash");
	bool bUnreadable = false;                                            // then the old file is kept aside before the first write
	bool bWasUnreadable = false;
	bool bRefused = false;
	bool bPlayAlong = false;                                             // a temporary hero has touched it: nothing is written until it has gone
};
