// Keeps a floor that is half explored: when it is written, what it is written with, and how it stands again. The bytes are
// described in Rules/GloamFloorCodec.h, where they lie in Rules/GloamFloorSave.h.
//
// A floor comes back by making it again from its seed, with the choices of that time pinned down, and then putting back what
// has changed since. The table of what is kept, made again and let go is in Join/r5-save.md.
//
// The rules that must never be broken:
//   1. Hero and floor are always of one moment. Nothing writes the hero alone while a floor is open (Postpones, Append).
//   2. A floor is taken between two frames, never from inside a blow or a purchase.
//   3. Whatever is wrong with a floor, the hero loads and plays: a new floor of the same depth, and what lay there is handed over.
//   4. Opening a floor again gives nothing: no counter, no gift and no dice are different afterwards.
#pragma once

#include "GloamTypes.h"
#include "Containers/Ticker.h"
#include "Rules/GloamFinds.h"
#include "Rules/GloamFloorCodec.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GloamFloorKeeper.generated.h"

class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class UGloamGameInstance;
class UGloamHero;

UCLASS()
class UGloamFloorKeeper : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UGloamFloorKeeper* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- For the game instance.
	static void HeroRead(UGloamGameInstance& Game, const FGuid& Id, const TArray<uint8>& File);     // in SelectHero, before the hero is there
	static void HeroLeft(UGloamGameInstance& Game);                              // first of all in Detach, while the hero is still there
	// True: do not write now, it is done at the end of this frame. In WriteHero, before anything is packed.
	static bool Postpones(UGloamGameInstance& Game, bool bBlocking);
	static void Append(UGloamGameInstance& Game, const FGuid& Id, TArray<uint8>& File);             // in WriteHero, behind Pack

	// ---- For the game mode.
	static void Leaving(AGloamGameMode& Mode);                                   // to the title page, while everything still stands

	// ---- For the console.
	void SaveNow();
	FString Report() const;

private:
	friend struct FGloamFloorHand;
	friend struct FGloamExtrasHand;

	struct FChest
	{
		TWeakObjectPtr<AGloamUsable> Thing;
		GloamFinds::FGiver Giver;                    // whose dice it has: what lies in it follows from them
	};

	// What has to be known of a floor from the moment it was made, because it cannot be seen any more later.
	struct FNotes
	{
		uint32 Plan = 0;
		uint32 Furniture = 0;
		TArray<int32> Sets;                          // of the rooms, as the plan was given them: recipes and wings change them later, and would do it twice
		TArray<FChest> Chests;
		TMap<FGuid, TArray<uint8>> Things;           // items on the ground, written once each
		FVector Door = FVector::ZeroVector;          // where the hero came into the room he is in
		FIntPoint Cell = FIntPoint(-1, -1);          // of the hero when he was last looked at
		int32 Room = INDEX_NONE;                     // the one that cell is in
		TSet<int32> Rooms;                           // entered already
	};

	// While a floor is being made again.
	struct FPending
	{
		GloamFloorCodec::FReader Floor;
		FGloamHeroSave Hero;                         // exactly as it was read: arriving counts things, and must not count them twice
		int32 NextFoe = 0;
		TMap<int32, int32> Packs;                    // number of a group then, and now
		TArray<TWeakObjectPtr<AGloamFoe>> Foes;      // by row; null for one that could not come back
		bool bBad = false;                           // something in it is unknown here
	};

	bool Tick(float DeltaTime);
	bool IsOpen(const AGloamGameMode* Mode) const;   // a floor of the own hero, ready to be written
	AGloamGameMode* Mode() const;
	UGloamGameInstance* Owner() const;
	void WorldEnds(UWorld* World);
	void GiveUp(AGloamGameMode& Delve, UGloamHero& Hero, const TCHAR* Why);

	std::vector<uint8> Held;                         // the floor that is written while none is open; empty: none
	FNotes Notes;
	TUniquePtr<FPending> Pending;
	TArray<FGloamItem> Owed;                         // from a floor that could not come back, for which the pack had no room
	bool bOwesWords = false;
	GloamFloorCodec::FWriter Writer;                 // keeps its memory

	FTSTicker::FDelegateHandle Ticker;
	FDelegateHandle EndHandle;
	TWeakObjectPtr<UWorld> Ended;                    // its last pair is written, nothing may follow
	bool bEnded = false;
	bool bAsked = false;                             // somebody wanted to save in this frame
	bool bDue = false;                               // something worth a save has happened
	bool bWriting = false;
	uint32 LastMarks = 0;
	double LastWrite = 0.0;
	double DueSince = 0.0;
	double LastCost = 0.0;                           // milliseconds, for the console
	double WorstCost = 0.0;
	size_t LastSize = 0;
	bool bGuards = false;                            // the three seconds in which nothing hurts
};

// The one door into the private parts of everything that stands on a floor. Each class it touches says "friend struct FGloamFloorHand;".
struct FGloamFloorHand
{
	// Taking. False when the floor is too big or something is not there; then none is kept.
	static bool Write(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, std::vector<uint8>& Out);

	// Making again, in the order the game mode calls them. For a new floor each does nothing but take notes.
	static bool Begins(AGloamGameMode& Mode, UGloamHero& Hero);                  // true: this floor was open already, so it is not entered anew
	static int32 KeptSeed(const AGloamGameMode& Mode);                           // the number it was made from; 0: a new floor, which gets one of its own
	static void Pins(AGloamGameMode& Mode, UGloamHero& Hero);                    // the choices of that time
	static bool PinsBelow(AGloamGameMode& Mode);                                 // sky, weather, hour and the like; true: this floor is made again
	static bool Differs(AGloamGameMode& Mode);                                   // true: the plan is another one. MakeFloor has to begin again
	static bool PlacesChests(AGloamGameMode& Mode);
	static void NoteChest(AGloamGameMode& Mode, AGloamUsable& Chest, const GloamFinds::FGiver& Giver);
	static bool QueuesFoes(AGloamGameMode& Mode);
	static bool Raises(AGloamGameMode& Mode, double Seconds);                    // true while foes are still to come
	static void Settles(AGloamGameMode& Mode);
	static void Opened(AGloamGameMode& Mode);

	// Small looks for the keeper.
	static uint32 Marks(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper);        // another number: something worth a save has happened
	static bool IsOver(const AGloamGameMode& Mode);                              // on the way home, at the harbour, or the hero is down
	static bool Guards(AGloamWizard& Wizard);                                    // the first seconds, which end with the hero's first blow

	static uint32 PlanMark(const AGloamGameMode& Mode);
	static FString PlanParts(const AGloamGameMode& Mode);
	static uint32 FurnitureMark(const AGloamGameMode& Mode);

private:
	friend class UGloamFloorKeeper;
	using FRow = GloamFloorCodec::FRow;
	using FWriter = GloamFloorCodec::FWriter;
	using FReader = GloamFloorCodec::FReader;

	static void WriteFloor(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, FWriter& Out, bool bBossFight);
	static void WriteFinds(const AGloamGameMode& Mode, FWriter& Out);
	static void WriteLater(AGloamGameMode& Mode, FWriter& Out);                  // states, pasts, animals, plants
	static void WriteHero(const AGloamGameMode& Mode, const UGloamFloorKeeper& Keeper, FWriter& Out, bool bBossFight);
	static void WriteFoes(AGloamGameMode& Mode, FWriter& Out, bool bBossFight);
	static void WriteThings(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, FWriter& Out);
	static void WriteEvent(AGloamGameMode& Mode, FWriter& Out);
	static void WriteWorks(AGloamGameMode& Mode, FWriter& Out, bool bBossFight);
	static void WriteOthers(AGloamGameMode& Mode, FWriter& Out);

	static void WriteLook(const AGloamUsable& Thing, FWriter& Out);
	static void ReadLook(AGloamUsable& Thing, const FRow& Row, bool bMove);

	static void SetFinds(AGloamGameMode& Mode, const FReader& In);
	static void SetLater(AGloamGameMode& Mode, const FReader& In);
	static AGloamFoe* RaiseOne(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, const FRow& Row);
	static void OpenNooks(AGloamGameMode& Mode, const FReader& In);
	static void BreakThings(AGloamGameMode& Mode, const FReader& In);
	static void SetWorks(AGloamGameMode& Mode, const FReader& In);
	static void SetEvent(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, const FReader& In);
	static void LayLoot(AGloamGameMode& Mode, const FReader& In, const FGloamHeroSave& Hero);
	static void PlaceChest(AGloamGameMode& Mode, const FRow& Row);
	static void SetHero(AGloamGameMode& Mode, const FReader& In);
	static void SetErrands(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, const FReader& In);
	static void SetCompanion(AGloamGameMode& Mode, const FReader& In);
	static void HandOver(UGloamFloorKeeper& Keeper, UGloamHero& Hero, const FReader& In);
};
