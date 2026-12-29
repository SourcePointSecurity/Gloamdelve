// Hero slots, saving and options.
// OWNER: package 1. Public section is frozen; the owner may add private members.
#pragma once

#include "GloamTypes.h"
#include "Engine/GameInstance.h"
#include "GameFramework/SaveGame.h"
#include "Containers/Ticker.h"
#include "Templates/SharedPointer.h"
#include "GloamGameInstance.generated.h"

class FGloamBackups;
class FGloamSaveDisk;
class UGloamHarbour;
class UGloamHero;
class UGloamStash;

UCLASS()
class UGloamSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 0;      // written explicitly as GloamConst::SaveVersion
	UPROPERTY() FGloamHeroSave Hero;
};

UCLASS()
class UGloamOptionsSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 0;
	UPROPERTY() FGloamOptions Options;
};

// An older copy of a hero, as read from its file. Also used for the present state, to compare with.
struct FGloamHeroCopy
{
	int32 Number = 0;                                            // which copy of this hero; 0 for the present state
	FDateTime Taken = FDateTime(0);                              // UTC
	FGloamHeroSummary Who;                                       // bDamaged: there is nothing to read
	int32 Filings = 0;
	int32 BossesFelled = 0;
};

UCLASS()
class UGloamGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	static UGloamGameInstance* Get(const UObject* WorldContext);
	static UGloamHero* HeroOf(const UObject* WorldContext);      // null on the title screen

	virtual void Init() override;
	virtual void Shutdown() override;                            // blocking save

	TArray<FGloamHeroSummary> ListHeroes() const;                // newest first
	TArray<FGloamHeroSummary> ListHeroSlots() const;             // stable display order, including empty slots
	void RequestHeroSlot(int32 Number) { RequestedHeroSlot = Number; }
	int32 TakeHeroSlot() { const int32 Number = RequestedHeroSlot; RequestedHeroSlot = 0; return Number; }
	bool CreateHero(const FString& Name, bool bTemporary = false, EGloamHeroClass Class = EGloamHeroClass::Wizard, int32 SlotNumber = 0);
	bool SelectHero(const FGuid& Id);                            // falls back to the backup slot
	bool DeleteHero(const FGuid& Id);                            // its copies stay, and one of the last state is added

	// Dated copies in SaveGames/Backups: made when a hero is chosen, after a boss and every fifth level. Only after Init, so tests make none.
	TArray<FGloamHeroCopy> ListCopies(const FGuid& Id) const;    // newest first; damaged ones are left out
	TArray<FGloamHeroCopy> ListLostHeroes() const;               // the newest good copy of every hero without a save that can be read
	FGloamHeroCopy PresentState(const FGuid& Id) const;
	bool RestoreHero(const FGuid& Id, int32 Number);             // for the title screen. Keeps the present state as a copy first; the stash stays as it is
	void ReleaseHero();                                          // save, then no hero is selected
	UGloamHero* GetHero() const { return Hero; }
	void SaveHero(bool bBlocking);                               // no-op without a hero
	// A lent hero, for the daily floor. It lives in memory only: while it is there, SaveHero writes nothing at all, and the own hero
	// lies written and unchanged beside it. Whatever ends the lent hero (release, another hero, quitting) leaves the own one as it was.
	bool LendHero(const FGloamHeroSave& Lent);                   // false without a hero, with one lent already, or when the own one cannot be written
	bool ReturnHero();                                           // the own hero again, as it was; false when none was lent
	bool IsTemporary() const { return bTemporaryHero; }          // never saved: made for a look, or lent
	bool IsLent() const { return OwnHero.IsValid(); }
	const FGloamHeroSave* OwnData() const { return OwnHero.Get(); }          // null unless a hero is lent
	UGloamStash* GetStash() const { return Stash; }              // shared by all heroes; never null after Init
	UGloamHarbour* GetHarbour() const { return Harbour; }        // the same; Rules/GloamHarbour.h

	const FGloamOptions& GetOptions() const { return Options; }
	void SetOptions(const FGloamOptions& InOptions);             // stores, saves and broadcasts
	FSimpleMulticastDelegate OnOptionsChanged;

private:
	friend struct FGloamDoctorVisit;                             // Rules/GloamSaveDoctor.h: waits for the disk and lets go of what was mended
	friend class UGloamStash;                                    // writes through the same queue, and needs the hero's file written at once
	friend class UGloamHarbour;                                  // the same
	FGloamSaveDisk& Disk() const;                                // made on first use; writes run in order on a worker
	void Attach(const FGloamHeroSave& Data, bool bTemporary);
	void Detach();
	bool WriteHero(bool bBlocking);
	void LoadOptions();
	void WriteOptions();
	void OnHeroChanged();                                        // gear and points: one save within 2 seconds
	void OnHeroLevelUp(int32 NewLevel);
	void NoteSaveFailed();
	void KeepCopies(const FString& HeroSlot, TArray<uint8> Bytes) const;     // of the hero and of the stash; runs on the worker
	void StopTimers();
	void RememberSlots(TArray<FGloamHeroSummary> Slots) const;
	int32 RequestedHeroSlot = 0;

	UPROPERTY() TObjectPtr<UGloamHero> Hero;
	UPROPERTY() TObjectPtr<UGloamStash> Stash;
	UPROPERTY() TObjectPtr<UGloamHarbour> Harbour;
	UPROPERTY() FGloamOptions Options;
	mutable TSharedPtr<FGloamSaveDisk> DiskPtr;
	TSharedPtr<const FGloamBackups> Backups;                     // null before Init
	FTSTicker::FDelegateHandle HeroTimer;
	FTSTicker::FDelegateHandle OptionsTimer;
	bool bTemporaryHero = false;
	TSharedPtr<FGloamHeroSave> OwnHero;                          // set aside while a lent one plays
	bool bOwnTemporary = false;
	bool bOptionsDirty = false;
	int32 CopiedLevel = 1;                                       // as of the last copy, to tell when the next one is due
	int32 CopiedBosses = 0;
};
