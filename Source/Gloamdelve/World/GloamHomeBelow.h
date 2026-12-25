// What the people of a hero's house have to do with the floors below. Round six, G1, G2 and G4: finds a place for whoever is to be met
// on this floor and lets the hero help; counts what the house will have an opinion about; and lets those things happen that
// somebody of the house, or something in the cabin, has promised. The rules, and every figure, are in Rules/GloamHome and GloamCabin.
//
// Nothing here is saved but what the rules save. A floor that is opened again has the same person in the same place.
// A hero that was lent for the daily floor has no house: then all of this keeps still.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"
#include "Rules/GloamHome.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamHomeBelow.generated.h"

class AGloamCompanion;
class AGloamErrandThing;
class AGloamFoe;
class AGloamGameMode;
class AGloamHomeCat;
class AGloamHomeFigure;
class AGloamUsable;
class AGloamWizard;
class UGloamHero;
struct FGloamDeed;
struct FGloamWork;
enum class EGloamUsable : uint8;

// A friend of the game mode: everything of its inside that the house needs goes through here.
struct FGloamHomeHand
{
	static AGloamUsable* Place(AGloamGameMode& Mode, EGloamUsable What, const FVector& At);
	static AGloamErrandThing* Lay(AGloamGameMode& Mode, FName Mesh, float Largest, const FVector& At, float Lift = 0.f, float Yaw = 0.f);
	static void Stand(AGloamGameMode& Mode, const FVector& At, float Radius);              // foes and cats walk round it
	static void Leave(AGloamGameMode& Mode, const FVector& At);
	static void Forget(AGloamGameMode& Mode, AGloamUsable* Thing);
	static bool FindSpot(AGloamGameMode& Mode, FRandomStream& Rng, FVector& OutAt);
	static FVector FreeNear(const AGloamGameMode& Mode, const FVector& At, float Margin);
	static int32 Ambush(AGloamGameMode& Mode, const FVector& At, float Budget);
	static bool Collectors(AGloamGameMode& Mode, const FVector& At);
	static void ForceRoom(AGloamGameMode& Mode, FName Room, bool& bOutDone);
	static bool HideRoom(AGloamGameMode& Mode);
	static void AskForBeast(AGloamGameMode& Mode);
	static void EaseGoal(AGloamGameMode& Mode, const FGloamHeroSave& Hero);
	static void OpenMap(AGloamGameMode& Mode);
	static void DropLens(AGloamGameMode& Mode, const FVector& At);
	static void OtherGoods(AGloamGameMode& Mode);                                          // Marrow's, for Dunn and Dunn
	static FVector ShrineAt(const AGloamGameMode& Mode, bool& bOutThere);
	static TArray<AGloamUsable*> Chests(const AGloamGameMode& Mode);
	struct FWall { FVector At = FVector::ZeroVector; FVector Outward = FVector::ForwardVector; };
	static TArray<FWall> Walls(const AGloamGameMode& Mode);                                // before rooms nobody has found yet
	static TArray<FVector> BarrelSpots(AGloamGameMode& Mode, FRandomStream& Rng, int32 Count);
};

UCLASS()
class UGloamHomeBelow : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamHomeBelow* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	static UGloamHero* HeroWithHouse(const UObject* WorldContext);                         // null without a hero, and for a lent one

	// ---- Seams of the game mode. Each does nothing when nobody at home asks for it.
	static void ShapeFloor(AGloamGameMode& Mode, int32 Seed, bool bKept);                  // after the layout: the map table
	static void HideRooms(AGloamGameMode& Mode);                                           // after the road has shaped it: one more hidden room
	static TArray<FGloamWork> Works(AGloamGameMode& Mode, const TArray<FGloamWork>& Plan); // barrels in the boss hall
	static void BeforeGoal(AGloamGameMode& Mode);                                          // around RollBounty: bait, and a shorter goal
	static void AfterGoal(AGloamGameMode& Mode);
	static void SawLid(AGloamGameMode& Mode, AGloamUsable& Chest, int32 Rank);             // a chest shows what it is worth
	static float RoomLight(const UObject* WorldContext, float Share);
	static float WakeShare(const UObject* WorldContext);
	static void AddMarks(const UObject* WorldContext, TArray<FVector>& OutAt);
	static bool Blocks(AGloamCompanion& Friend);                                           // Osk's drill: true, and this blow has not happened

	// ---- For the page and for the voices of the harbour.
	// What is certain about a floor that nobody has seen yet, each a line. Empty when its number is not drawn yet.
	static TArray<FText> Truths(const FGloamHeroSave& Hero, int32 Floor, int32 Most);
	void Flush();                                                                          // writes down what was counted
	void Met(FName Id);                                                                    // for the console too
	const FVector& WaitingAt() const { return PersonAt; }
	FName Waiting() const { return Here; }                                                 // who is on this floor; None

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	enum class EMeeting : uint8 { None, Waits, Fight, Walks, Thanks };

	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void ComeBack(const UGloamHero& Hero);
	void Note(FName Source, float By = 1.f);
	void Forget();
	void Arrive(AGloamGameMode& Mode, UGloamHero& Hero);
	void Promises(AGloamGameMode& Mode, UGloamHero& Hero, AGloamWizard& Wizard);
	void PlacePerson(AGloamGameMode& Mode, const FGloamHeroSave& Hero);
	void OnPerson(AGloamUsable* Thing, AGloamWizard* Wizard);
	void DressVerb(const FGloamHeroSave& Hero);
	void TickMeeting(float Seconds, AGloamGameMode& Mode, const AGloamWizard& Wizard);
	void TickFoes(AGloamGameMode& Mode, UGloamHero& Hero, AGloamWizard& Wizard);
	void BossFell(AGloamGameMode& Mode, UGloamHero& Hero, const FGloamDeed& Deed);
	void OnTrophy(AGloamUsable* Thing, AGloamWizard* Wizard, FName Trophy);

	TMap<FName, float> Pending;                     // counted, not written down yet
	float SinceWritten = 0.f;
	FDelegateHandle Ear;
	float Beat = 0.f;

	// The one who is met here.
	FName Here;
	EMeeting Meeting = EMeeting::None;
	TWeakObjectPtr<AGloamHomeFigure> Person;
	TWeakObjectPtr<AGloamUsable> Talk;
	TWeakObjectPtr<AGloamErrandThing> Prop;
	FVector PersonAt = FVector::ZeroVector;
	int32 Pulls = 0;
	float Quiet = 0.f;

	// What happens once on each floor.
	bool bArrive = false;                           // a floor is ready: place things on the next beat, after everybody else has
	bool bPrimed = false;
	bool bSang = false;
	bool bLastNote = false;
	bool bBossSeen = false;
	bool bPersonDone = false;
	float DrillRest = 0.f;
	float Wake = 1.f;                               // of the distance at which foes wake, on this floor
	TWeakObjectPtr<AGloamUsable> Best;
	TWeakObjectPtr<AGloamUsable> BestSeen;          // found while the floor was loading
	int32 BestRank = 0;
	bool bAside = false;                            // in a side delve
	int32 PrimedOn = 0;                             // the seed of the floor these were last used on; Forget leaves them alone
	int32 SangOn = 0;
	TWeakObjectPtr<AGloamHomeCat> Cat;
	TArray<FVector> Shown;                          // places that stand on the map from the start
};
