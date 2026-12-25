// Runs the delve: builds floors, places foes, events and loot, and moves the hero down.
// OWNER: package 5. Public section is frozen; the owner may add private members.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/GameModeBase.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFinds.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamForecast.h"
#include "World/GloamLayout.h"
#include "World/GloamRecipes.h"
#include "World/GloamSightRules.h"
#include "World/GloamLayoutShapes5.h"
#include "World/GloamOmens.h"
#include "Templates/SubclassOf.h"
#include "GloamGameMode.generated.h"

class AGloamBoss;
class AGloamBreakables;
class AGloamCreature;
class AGloamCritters;
class AGloamFoe;
class AGloamFloorBuilder;
class AGloamHazards;
class AGloamMooring;
class AGloamNavBounds;
class AGloamPlants;
class AGloamSetPieces;
class AGloamUsable;
class AGloamWizard;
class UGloamFloorEvent;
class UGloamHero;
class UGloamWild;
struct FGloamFolkMemory;
enum class EGloamBreakable : uint8;
enum class EGloamPickup : uint8;
enum class EGloamUsable : uint8;

UCLASS()
class AGloamGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGloamGameMode();
	virtual void BeginPlay() override;                         // opens the title screen
	virtual void Tick(float DeltaTime) override;

	static AGloamGameMode* Get(const UObject* WorldContext);

	// Flow. The UI calls these; a hero must be selected first.
	void BeginDelve(int32 Floor);                              // from hero select
	void Descend();                                            // next floor
	void RetryFloor();                                         // after death: same depth, new layout
	void ReturnToTitle();                                      // saves and clears the floor
	void GoToMooring();                                        // the harbour; the hero's floor does not change
	bool IsAtMooring() const { return Info.IsMooring(); }
	bool MayTravelTo(int32 Floor) const;                       // the current floor, or any fifth floor already reached
	void TravelTo(int32 Floor);                                // the bell goes down
	bool IsFloorReady() const { return bReady; }
	FSimpleMulticastDelegate OnFloorReady;

	// Floor facts for the HUD, map, AI and spells.
	const FGloamFloorInfo& GetFloorInfo() const { return Info; }
	FText GetObjective() const;                                // one short line, may be empty
	float GetObjectiveProgress() const;                        // 0..1, negative when there is no bar
	const TArray<EGloamOmen>& GetOmens() const { return Info.Omens; }
	bool GetBeastPlace(FVector& OutAt) const;                  // where the marked beast is, for the map
	void GetMarks(TArray<FVector>& OutAt) const;               // other places the current event wants shown
	FText NextFolkLine(EGloamFolk Who);                        // never the same one twice running
	AGloamFoe* GetBoss() const;                                // null unless a boss is awake
	const TArray<TWeakObjectPtr<AGloamFoe>>& GetFoes() const { return Foes; }  // may hold stale or fallen entries
	bool IsWalkable(const FVector& At) const;
	FVector ClampToFloor(const FVector& From, const FVector& To) const;        // last walkable point on the line
	FVector FlowToHero(const FVector& From) const;             // unit direction from the grid, zero if unreachable

	// Foes.
	float GetWakeScale() const;                                // multiplies the wake distance; Murky Font can raise it
	AGloamFoe* SpawnFoe(const FGloamFoeSpawn& Spawn);          // the only way to spawn one
	float FoeHealthShare() const;                              // what SpawnFoe multiplies in by itself: tide, omens and event
	float FoeDamageShare() const;
	float FoeSpeedShare() const;                               // Swift Tide; SpawnFoe does not know it, the foes walk by it
	bool TakeAttackToken(AGloamFoe* Foe);                      // limits simultaneous melee attackers
	void ReturnAttackToken(AGloamFoe* Foe);

	// Rewards and events. Foe deaths are handled here through OnFallen; foes do not drop loot themselves.
	void DropItem(const FGloamItem& Item, const FVector& At);
	void DropLoot(const FVector& At, int32 Count, float ExtraLuck, EGloamRarity AtLeast = EGloamRarity::Plain);
	void HeroFell(AGloamWizard* Wizard, AActor* Causer);
	FText GetFellBy() const;                                   // name for the death screen, may be empty

	// Things that break: crates, urns, nests, crystals. Hero attacks call these; HitCircle and HitLine already do.
	int32 SmashCircle(const FVector& At, float Radius, AActor* Causer);      // returns how many broke
	int32 SmashLine(const FVector& From, const FVector& To, float HalfWidth, AActor* Causer);

	// Side goal and trader.
	const FGloamBountyState& GetBounty() const { return Bounty; }
	const TArray<FGloamTraderOffer>& GetOffers() const { return Offers; }
	bool BuyOffer(int32 Index);                                // takes filings and fills the pack; false when it cannot
	EGloamSurface SurfaceAt(const FVector& At) const;          // for footsteps
	float GetDanger() const;                                   // 0..1, awake foes near the hero; drives the music

	// For the things on the floor themselves.
	void ThingBroke(const FVector& At, EGloamBreakable Kind, bool bOpened, bool bEmpty);   // counts it and drops what was inside
	void ShowCrateHint();                                      // once per session
	float FilingsScale() const;                                // 2 while a shrine doubles them
	void DimLights(float Scale, float Seconds);                // room lights only

	// Interaction. The nearest usable thing within reach of the wizard.
	bool GetInteractPrompt(const AGloamWizard* Wizard, FText& OutVerb) const;
	bool Interact(AGloamWizard* Wizard);                       // false when nothing is in reach

protected:
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;  // no pawn until a floor is ready

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	friend class UGloamFloorEvent;
	friend class AGloamSetPieces;
	friend class AGloamRegionHazards;
	friend class AGloamRegionRooms;
	friend class AGloamRoomPieces;
	friend class UGloamMeetings;
	friend class AGloamLevelsKeeper;                          // round five: World/GloamLevelLinks.h
	friend class AGloamLevelLink;
	friend struct FGloamRegionCommands;
	friend class AGloamMooring;
	friend class AGloamHarbourRafts;
	friend class UGloamPartsBelow;
	friend class UGloamErrands;
	friend class UGloamLifeHand;                              // hidden rooms, the vault and traps: Hero/GloamLifeHand.h
	friend struct FGloamHomeHand;
	friend class UGloamCompanionKeeper;
	friend class UGloamCompanyKeeper;
	friend struct FGloamWorldCommands;
	friend struct FGloamExtrasHand;                           // doors, wings, rest rooms, side delves: World/GloamFloorExtras.h
	friend struct FGloamTradesHand;                            // round six: World/GloamTradesHand.h
	friend struct FGloamBookHand;                             // the field book and the daily floor: World/GloamBookWatch.h
	friend struct FGloamChoicesHand;                          // what an answer does to the floor: World/GloamChoicesHand.h
	friend struct FGloamPracticeHand;                         // the practice raft: World/GloamPractice.h
	friend class AGloamPlants;                                // round five, the living delve
	friend class AGloamWildSigns;
	friend class UGloamWild;
	friend class UGloamPowers;                                // round six, the three powers
	friend class UGloamHunters;
	friend class UGloamHireKeeper;                             // hired hands: World/GloamHireKeeper.h
	friend class UGloamCommissions;
	friend struct FGloamWaysHand;                             // hatches, states of the regions and pasts: World/GloamWaysHand.h

	enum class ELoad : uint8 { Idle, Cover, Clear, Build, Raise, Dress, Settle, Paths, Foes, Finish };
	enum class EKin : uint8 { Any, Old, New, Animal };       // which foes a pick may come from

	// Loading. One step per tick at most, so the cover is drawn first and nothing blocks for long.
	void StartLoad(int32 Floor, bool bHome = false);
	void TickLoad();
	void ClearFloor();
	void MakeFloor();
	void MakeRest();                                           // the second half of it, one picture later
	void MakeMooring();
	void OpenMooring();                                        // the people and their things
	void PassBoss();                                           // whoever has beaten a boss goes on from the floor below it
	bool DressFloor(double Seconds);                           // some steps of it; true when all stands
	bool ArePathsReady() const;
	void SpawnWizard();
	void FinishLoad();
	EGloamEvent RollEvent(int32 Floor);

	// Foes.
	void QueueFoes();
	bool PickKind(FRandomStream& Rng, int32 Floor, float MaxCost, bool bAllowSupport, EKin Kin, EGloamFoeKind& Out) const;
	EGloamFoeKind PickBoss(int32 Floor);
	AGloamFoe* SpawnAs(const FGloamFoeSpawn& Spawn, TSubclassOf<AGloamFoe> Type);          // null: the class that belongs to its kind
	void SpawnSoon(FGloamFoeSpawn Spawn);                      // in one of the next pictures. Its dice are thrown now
	void SpawnComing(bool bAll);
	int32 QueueChampions(FRandomStream& Rng, const TArray<FIntPoint>& Home);               // three elites of one kind that share their traits
	TArray<EGloamTrait> RollTraits(FRandomStream& Rng, int32 Count, bool bForBoss) const;
	int32 SpawnPack(const FVector& Around, float Nearest, float Furthest, float Budget, bool bAwake, bool bAnimals = false, bool bNoRewards = false);
	AGloamFoe* SpawnElite(const FVector& At, bool bAwake);
	void HandleFoeFallen(AGloamCreature* Who, AActor* Causer);
	void BossFell(AGloamFoe* Foe, UGloamHero* Hero);
	void BossTurned(AGloamBoss* Who, int32 Stage);             // the arena changes with it
	void TickBoss(const AGloamWizard* Wizard);
	void OpenHatch(bool bQuiet);
	int32 CountAwakeNear(const FVector& At, float Radius) const;

	// Things on the floor.
	AGloamUsable* PlaceUsable(EGloamUsable What, const FVector& At);
	void PlaceChest(const FVector& At, int32 Count, EGloamRarity AtLeast);
	void OnShrineUsed(AGloamUsable* Thing, AGloamWizard* Wizard);
	void TickShrine(float DeltaTime, AGloamWizard* Wizard);
	void EndShrine();
	void OpenNook(int32 Index);                                // a secret's wall broke, or the vault's door sinks
	void OpenVault();
	int32 SmashOthers(const FVector& A, const FVector& B, float Reach, AActor* Causer);    // cracked walls and nests along a line
	void SpawnHelpers();
	void SpawnHelper(int32 Step);                              // the same one by one
	void DressWays();                                          // the steps of DressFloor: this, the helpers, and the rest
	bool DressMore(int32 Step);                                // false: that was the last
	static constexpr int32 HelperSteps = 10;
	void OnHatchUsed(AGloamUsable* Thing, AGloamWizard* Wizard);
	void OnChestUsed(AGloamUsable* Thing, AGloamWizard* Wizard, GloamFinds::FGiver Chest);
	void DropLoose(EGloamPickup What, int32 Amount, const FVector& At);
	void DropLens(const FVector& At, float ExtraLuck = 0.f);
	float LuckNow(float Extra) const;                          // read once, when the floor begins: see Holds

	// Own dice for everything that gives something: World/GloamGameModeFinds.cpp.
	void FillFinds();
	void SlotsOfPast();                                        // what the past of the floor likes to give; nothing without r5-hatches
	void ShowLid(AGloamUsable& Chest, const GloamFinds::FGiver& Giver);
	void NumberFoe(FGloamFoeSpawn& Spawn);
	void Give(const GloamFinds::FGiver& Giver, const FVector& At);
	void GiveItem(const FGloamItem& Item, const FVector& At);  // a find: counts for the end of bad luck
	void GiveOfFoe(const AGloamFoe& Foe, const FVector& At);
	void GiveOfBounty(const FVector& At);
	void LayLens(const FGloamLens& Lens, const FVector& At);
	void NoteFloor();                                          // into the hero's book against repeats
	void OnHomeBellUsed(AGloamUsable* Thing, AGloamWizard* Wizard);
	FVector Scatter(const FVector& At, float Least, float Most) const;
	FVector BesideHero(const FVector& Spot) const;             // for solid things that turn up during play: never on top of the hero
	AGloamUsable* NearestUsable(const AGloamWizard* Wizard) const;

	// Side goal, trader, streaks.
	void RollBounty();
	void AddBounty(EGloamBounty Kind, int32 Count = 1);
	void FinishBounty();
	void TickBounty(float DeltaTime, const AGloamWizard* Wizard);
	void RollOffers(int32 Stock);
	void ContractDone(const FGloamContractState& Contract);
	void CountOmens(UGloamHero& Hero) const;                   // the floor is behind the hero
	void TickOmens(float DeltaTime, AGloamWizard* Wizard);
	void CountStreak(const FVector& At);
	void TickMood(float DeltaTime, const AGloamWizard* Wizard);

	void OpenFirstScreen();
	void TickPlay(float DeltaTime);
	void Reveal(const FIntPoint& Cell);
	void RescueFallen();

	FGloamFloorInfo Info;
	FGloamBountyState Bounty;
	TArray<FGloamTraderOffer> Offers;
	TArray<TWeakObjectPtr<AGloamFoe>> Foes;
	bool bReady = false;

	UPROPERTY() TObjectPtr<AGloamFloorBuilder> Builder;
	UPROPERTY() TObjectPtr<AGloamNavBounds> Bounds;
	UPROPERTY() TObjectPtr<UGloamFloorEvent> Event;
	UPROPERTY() TObjectPtr<AGloamBreakables> Breakables;       // these three live as long as the floor
	UPROPERTY() TObjectPtr<AGloamHazards> Hazards;
	UPROPERTY() TObjectPtr<AGloamCritters> Critters;
	UPROPERTY() TObjectPtr<AGloamSetPieces> SetPieces;
	UPROPERTY() TObjectPtr<AGloamMooring> Mooring;
	FGloamLayout Layout;
	TArray<FGloamRoomRecipe> Recipes;           // one for each room of the layout, or none: the Mooring
	FGloamSightWork Sight;
	FGloamFlowGrid Flow;
	FRandomStream LootRng;                      // of whoever's turn it is, see GloamDice::FTurn
	FRandomStream EventRng;
	GloamDice::FCup Cup;
	GloamForecast::FAsk FloorAsk;               // what this floor was chosen by
	GloamFinds::FLoad Holds;                    // Seed 0: nobody has looked what lies here yet
	GloamFinds::FKeeper OneStoried;
	struct FShutChest { TWeakObjectPtr<AGloamUsable> Thing; GloamFinds::FGiver Giver; };
	TArray<FShutChest> ShutChests;              // placed while loading, their lids are dressed by FillFinds
	TArray<TWeakObjectPtr<AGloamUsable>> Usables;
	TArray<TWeakObjectPtr<AGloamFoe>> TokenHolders;
	TArray<FGloamFoeSpawn> Waiting;             // foes still to be spawned while loading

	ELoad Phase = ELoad::Idle;
	int32 LoadFloor = 1;
	bool bLoadHome = false;
	int32 DressNext = 0;                        // the step of DressFloor and of Paths that comes next: World/GloamArrival.h measures them
	bool bRestWaits = false;                    // the floor has a plan, and what stands in it is still to be chosen: MakeRest
	int32 KeepRoom = INDEX_NONE;                // a room somebody has asked for; MakeRest leaves it as it is
	TArray<FGloamFoeSpawn> Coming;              // of a pack that came in play: one more in each picture, so that none has to bear them all
	bool bFirstVisit = false;                   // to the Mooring
	int32 LoadTicks = 0;
	double PathsSince = 0.0;
	bool bNeedsScreen = true;                   // the title waits for the first local player
	int32 ScreenTicks = 0;

	TWeakObjectPtr<AGloamFoe> Boss;
	TWeakObjectPtr<AGloamUsable> Hatch;
	bool bBossSeen = false;
	bool bGateShut = false;
	bool bHatchOpen = false;
	bool bHeroDown = false;
	float DeathClock = 0.f;
	FText FellBy;
	float WakeScale = 1.f;
	int32 KillsTowardTonic = 0;
	FIntPoint HeroCell = FIntPoint(-1, -1);
	float FlowClock = 0.f;
	float RescueClock = 0.f;

	// Side goal.
	FGloamFoeSpawn BeastSpawn;                  // the marked animal of a Beast Hunt
	bool bBeastWaits = false;
	TWeakObjectPtr<AGloamFoe> Beast;

	// Shrines: a boon for a minute, then the same boon taken away again.
	int32 ShrineKind = INDEX_NONE;              // 0 speed, 1 damage, 2 healing, 3 filings
	float ShrineLeft = 0.f;
	FGloamAffix ShrineBoon;

	int32 Streak = 0;
	float StreakLeft = 0.f;
	float Danger = 0.f;
	float MoodClock = 0.f;
	float LastDodge = 0.f;
	float DodgeLeft = 0.f;                      // seconds in which a dodge breaks what it runs into
	bool bCrateHintShown = false;
	double BuildBegan = 0.0;

	// Omens, contracts and the people.
	GloamOmens::FHunger Hunger;
	TArray<TWeakObjectPtr<AGloamFoe>> Wetted;   // jolted on a flooded floor: the volt has jumped from these already
	float WetClock = 0.f;
	EGloamSpell LastSkill = EGloamSpell::None;  // what the hero did last, for the contract that asks for one skill
	bool bTonicTaken = false;                   // since the boss woke
	int32 TonicsSeen = 0;
	TSharedPtr<FGloamFolkMemory> FolkMemory;

	// Set by console commands.
	int32 ForcedSet = INDEX_NONE;               // one room set on the next floor
	int32 ForcedOmen = 0;                       // for every floor, 0 = none
	EGloamFoeKind ForcedBoss = EGloamFoeKind::Count;
	int32 ForcedBiome = INDEX_NONE;
	int32 ForcedStyle = INDEX_NONE;
	EGloamBounty ForcedBounty = EGloamBounty::None;
	int32 ForcedSeed = 0;                       // 0 = none
	EGloamEvent ForcedEvent = EGloamEvent::None;
	int32 DivesLeft = 0;
	float DiveClock = 0.f;
};
