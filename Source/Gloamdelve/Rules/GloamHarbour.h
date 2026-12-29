// The harbour that grows: four places in three stages, built from what is brought home, and everything they give.
// It is one harbour for all heroes, in a file of its own with a backup, written like the stash. The field book and the
// daily floor keep their pages and days in the same file. Docs/DESIGN_V4.md 6.3.
//
// The rules are plain functions in the namespace GloamHarbour; UGloamHarbour owns the live harbour and its file.
// What is given stands in the harbour's file before it leaves the hero's.
#pragma once

#include "GloamTypes.h"
#include "Containers/Ticker.h"
#include "GameFramework/SaveGame.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamHomeSave.h"
#include "Templates/Function.h"
#include "UObject/Object.h"
#include "GloamHarbour.generated.h"

class UGloamGameInstance;
class UGloamHero;

// What the garden's pots can hold. Saved: never rename or move, new ones before Count.
UENUM()
enum class EGloamBrew : uint8 { Red, Blue, Still, Salt, Count UMETA(Hidden) };

// What has been brought for the next stage of one place.
USTRUCT()
struct FGloamGiven
{
	GENERATED_BODY()

	UPROPERTY() int32 Filings = 0;
	UPROPERTY() TMap<EGloamPart, int32> Parts;          // boss tokens too
};

// What the harbour remembers of one hero.
USTRUCT()
struct FGloamHarbourGuest
{
	GENERATED_BODY()

	UPROPERTY() int32 Stretch = 0;                      // the stretch the brews below were drunk on
	UPROPERTY() int32 Drunk = 0;
	UPROPERTY() int32 KillsAtDive = 0;                  // when Tobit came up last: he dives while the hero fights
	UPROPERTY() int32 Dives = 0;
};

USTRUCT()
struct FGloamHarbourSave
{
	GENERATED_BODY()

	UPROPERTY() TMap<EGloamPlace, int32> Stages;        // 0..3
	UPROPERTY() TMap<EGloamPlace, FGloamGiven> Given;   // toward the next stage
	UPROPERTY() TMap<EGloamPlace, int32> Seen;          // the stage whose arrival has been shown
	UPROPERTY() TArray<EGloamBrew> Brews;               // one for each pot; two after Repair
	UPROPERTY() TArray<EGloamPart> Tokens;              // shown in the museum, each once
	UPROPERTY() FGloamItem Hangs;                       // the Storied item under the dome
	UPROPERTY() EGloamPart DiveFor = EGloamPart::None;  // None: whatever Tobit likes
	UPROPERTY() TMap<FGuid, FGloamHarbourGuest> Guests; // by hero
	UPROPERTY() TArray<FName> HeardLines;
	// The field book and the daily floor write these.
	UPROPERTY() TMap<FName, FGloamFieldPage> Pages;
	UPROPERTY() TArray<FGloamDay> Days;
	UPROPERTY() TArray<FName> Crossings;       // the pile all heroes of this computer share: met ones go to the end
	UPROPERTY() TArray<FGloamAshore> Ashore;       // round six: heroes who live on the deck of the others
	UPROPERTY() TMap<FName, float> Fish;                // on the wall beside the museum: kind and weight, see Rules/GloamFish
	UPROPERTY() bool bHideGateCrown = false;           // player preference, ownership comes from Tokens
};

namespace GloamHarbour
{
	inline constexpr int32 TopStage = 3;
	inline constexpr int32 Pots = 2;
	inline constexpr int32 HangLevel = 40;              // from this level on the hung item's power counts
	inline constexpr float HungShare = 0.5f;            // of that power
	inline constexpr int32 KillsForDive = 12;           // so that walking in and out brings nothing

	// All lasting bonuses of harbour, errands, field book and companions together stay below these, whatever is built.
	inline constexpr float MostDamage = 0.08f;
	inline constexpr float MostHealth = 0.10f;
	inline constexpr float MostLuck = 0.15f;
	inline constexpr float MostSpeed = 0.06f;
	inline constexpr float MostArmour = 0.06f;
	inline constexpr float MostGauge = 6.f;             // points

	struct FCost
	{
		int32 Filings = 0;
		TMap<EGloamPart, int32> Parts;                  // of regions and foes
		int32 Tokens = 0;                               // boss tokens, all different
		bool IsNothing() const { return Filings <= 0 && Parts.Num() == 0 && Tokens <= 0; }
	};

	// Building.
	int32 Stage(const FGloamHarbourSave& Harbour, EGloamPlace Place);
	FCost CostOf(EGloamPlace Place, int32 Step);        // Step 1..3; nothing for any other
	FCost Missing(const FGloamHarbourSave& Harbour, EGloamPlace Place);     // for the next stage; nothing when all three stand
	float Progress(const FGloamHarbourSave& Harbour, EGloamPlace Place);    // 0..1 toward the next stage
	FCost WouldGive(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour, EGloamPlace Place, bool bFilings);
	bool Give(FGloamHeroSave& Hero, FGloamHarbourSave& Harbour, EGloamPlace Place, bool bFilings);   // all the hero has of what is missing; false when that is nothing
	void Repair(FGloamHarbourSave& Harbour);
	bool HasGateCrown(const FGloamHarbourSave& Harbour);
	bool ToggleGateCrown(FGloamHarbourSave& Harbour);
	void Repair(FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour);    // a hero never has what hangs under the dome as well

	// What the places give. Other parts ask here, nobody counts stages for himself.
	int32 TonicsMore(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour);      // to carry, on top of GloamConst::MaxTonics
	int32 BrewsAStretch(const FGloamHarbourSave& Harbour);                  // 0, 1 or 2
	int32 BrewsLeft(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour);
	EGloamBrew NextBrew(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour);   // Count when none is left
	bool MayBrew(const FGloamHarbourSave& Harbour, EGloamBrew Brew);        // Salt needs the glass roof
	bool AnimalsCome(const FGloamHarbourSave& Harbour);
	float AnimalLiking(const FGloamHarbourSave& Harbour);                   // factor on the liking animals gain: 1 or 1.5
	bool GullBrings(const FGloamHarbourSave& Harbour);
	bool BellStops(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour, int32 Floor);       // the third floor of a stretch already walked
	int32 RoadsOffered(const FGloamHarbourSave& Harbour);                   // 3, or 4 with the mast light
	float PlacePages(const FGloamHarbourSave& Harbour);                     // factor on what full pages of places give: 1 or 2
	EGloamPower HungPower(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour);             // None below the level, and for whoever owns one
	// What hangs under the dome, for the sheet and for the share of a power (GloamRules::BuildSheet, GloamCraft::PowerShare).
	// They know only the hero's save, so UGloamHarbour notes the item here when a hero comes or it changes. Game thread only.
	void NoteHung(const FGuid& HeroId, const FGloamHarbourSave* Harbour);    // null: forgotten
	FGloamPowerMask HungBits(const FGloamHeroSave& Hero);                            // for the PowerMask
	float HungPowerShare(const FGloamHeroSave& Hero, EGloamPower Power);    // 0.5 or 0
	TArray<EGloamPart> DiveChoices(const FGloamHeroSave& Hero);             // regions the hero has seen
	int32 StretchOf(const FGloamHeroSave& Hero);
	FText CatName(int32 Which);

	// The one place where lasting bonuses are added and held down. Here: the region the hero stands in, for the field book's
	// Luck; Count for none.
	struct FSum
	{
		float Damage = 0.f;                             // shares
		float Health = 0.f;
		float Luck = 0.f;
		float Speed = 0.f;
		float Armour = 0.f;
		float Gauge = 0.f;                              // points
	};
	FSum Uncapped(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour, EGloamBiome Here);
	FSum Capped(const FSum& All);
	TArray<FGloamAffix> Lasting(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour);       // as lines for the sheet
	TArray<FGloamAffix> Lasting(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour, EGloamBiome Here);

	// Words.
	FText Name(EGloamPlace Place);
	FText StageName(EGloamPlace Place, int32 Step);
	FText Gives(EGloamPlace Place, int32 Step);
	FText BrewName(EGloamBrew Brew);
	FText BrewBlurb(EGloamBrew Brew);
	FLinearColor BrewColour(EGloamBrew Brew);
}

UCLASS()
class UGloamHarbourFile : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 0;
	UPROPERTY() FGloamHarbourSave Harbour;
};

UCLASS()
class UGloamHarbour : public UObject
{
	GENERATED_BODY()

public:
	static UGloamHarbour* Get(const UObject* WorldContext);              // never null once the game runs
	static int32 MostTonics(const UObject* WorldContext);                // what the hero of this game can carry

	FSimpleMulticastDelegate OnChanged;
	TMulticastDelegate<void(EGloamPlace, int32 /*Stage*/)> OnStage;      // a stage has just been finished

	const FGloamHarbourSave& Data() const { return Now; }
	int32 Stage(EGloamPlace Place) const { return GloamHarbour::Stage(Now, Place); }
	bool Change(TFunctionRef<bool(FGloamHarbourSave&)> Edit);            // Edit returns false when it changed nothing. Written within two seconds
	bool IsUsable() const { return !bRefused; }                          // false when the file cannot even be copied aside: nothing is given then
	bool WasUnreadable() const { return bWasUnreadable; }

	// What takes something from the hero. Written at once, the harbour first.
	bool Give(UGloamHero* Hero, EGloamPlace Place, bool bFilings);
	bool ShowToken(UGloamHero* Hero, EGloamPart Token);
	bool Hang(UGloamHero* Hero, int32 PackIndex);                        // one Storied item; the one that hung there comes back
	bool TakeDown(UGloamHero* Hero);                                     // false when the pack is full

	// The gull of the kennel: the best thing that was left lying, until it is handed over.
	void NoteLeft(const FGloamItem& Item);
	FGloamItem TakeFound();
	void ForgetLeft() { Found.Clear(); }

	void Load();
	bool Save(bool bBlocking);
	void Flush(bool bBlocking) { if (bDirty) { Save(bBlocking); } }

	// For the game instance.
	void HeroCame(UGloamHero* Hero);                                     // keeps the lasting lines of the sheet up to date
	void HeroWent();
	const FString& SlotName() const { return Slot; }
	void RefreshLasting();                                               // after a new floor or page; changes of the hero are followed by themselves
	bool Holds(const FGuid& ItemId) const { return ItemId.IsValid() && Now.Hangs.IsValid() && Now.Hangs.Id == ItemId; }

	void UseSlot(const FString& InSlot) { Slot = InSlot; }               // for tests only: another file

private:
	UGloamGameInstance* Game() const;
	bool SetAside();
	void Touch(bool bAtOnce);
	bool MayTouch(const UGloamHero* Hero) const;
	bool WriteHero() const;
	void HeroChanged();

	UPROPERTY() FGloamHarbourSave Now;
	UPROPERTY() FGloamItem Found;
	TWeakObjectPtr<UGloamHero> Watched;
	FTSTicker::FDelegateHandle Timer;
	FString Slot = TEXT("Harbour");
	TArray<FGloamAffix> LastLines;
	bool bDirty = false;
	bool bUnreadable = false;                                            // then the old file is kept aside before the first write
	bool bWasUnreadable = false;
	bool bRefused = false;
	bool bPlayAlong = false;                                             // a temporary hero has touched it: nothing is written until it has gone
	bool bRefreshing = false;
};
