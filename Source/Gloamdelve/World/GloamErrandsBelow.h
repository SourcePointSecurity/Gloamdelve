// The errands of the Mooring, as far as they happen in the world: puts what a task needs on the next floor that fits, marks
// it on the map, and counts by listening to what the game tells (Rules/GloamDeeds.h). Also what a few of the ends do below:
// Orla's marks and light, the bailiff's door, Tobit at the boss, what the bell brings home; and the things one sees beside
// the five from then on. The rules, and every figure, are in Rules/GloamErrands.h.
//
// Nothing here is saved. What was missed is gone with its floor, and stands on the next one again.
#pragma once

#include "GloamTypes.h"
#include "World/GloamUsable.h"
#include "Math/RandomStream.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamErrandsBelow.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamMooringPerson;
class UGloamHero;
struct FGloamDeed;
struct FGloamLayout;

// A small thing that belongs to an errand. It is dressed in any mesh of the list and made as large as it is wished.
UCLASS(NotPlaceable, Transient)
class AGloamErrandThing : public AGloamUsable
{
	GENERATED_BODY()

public:
	void Show(FName Mesh, float Largest, float Lift = 0.f);   // Largest: its longest side in cm. It stands on the floor, or this much above it
};

UCLASS()
class UGloamErrands : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamErrands* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- For the game mode.
	void ShapeFloor(FGloamLayout& Layout, int32 Floor, EGloamBiome Biome) const;       // before it is built: a room with barrels, for Bram
	EGloamEvent WantsEvent(int32 Floor) const;                                         // None: whatever the dice say
	void AddMarks(TArray<FVector>& OutAt) const;                                       // for the map
	float XpShare() const;                                                             // of foes on this floor
	void StepAside() { Forget(); }                                                     // into a side delve: its things stay on the floor above, which is kept
	void BringHome();                                                                  // the hero takes the bell: Tobit's second errand
	void HeronShot(const AGloamFoe& Heron);
	FText LineFor(EGloamFolk Who);                                                     // what they say since an errand ended; often empty

	// ---- For the pages.
	void Visit(EGloamFolk Who) { Visited = Who; }                                      // whom the hero talks to
	EGloamFolk Visiting() const { return Visited; }
	bool HasPage(EGloamFolk Who) const;                                                // the errand stands first when somebody is spoken to
	void Ended(FName Id, int32 Choice);                                                // after GloamErrands::End: tells it, saves it, shows it
	void SetTheTable();                                                                // the things beside the five, again
	bool OwnsCoat() const;                                                             // one of the player's heroes has kept it

	// ---- For the console and the tours.
	void PlaceAll();                                                                   // what all carried errands need, now
	bool WalkToNext();                                                                 // the hero stands beside the next thing

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	enum class EWhat : uint8 { Sheet, Depth, Parts, Lamp, Lock, Coat, Bell, Keepsake };

	struct FPlaced
	{
		EWhat What = EWhat::Sheet;
		FName Errand;
		TWeakObjectPtr<AGloamUsable> Thing;
		FVector At = FVector::ZeroVector;
		FVector MarkAt = FVector::ZeroVector;
		EGloamPart Part = EGloamPart::None;
		int32 Count = 1;
		int32 Nook = INDEX_NONE;                    // behind this wall, until it breaks
		float Stood = 0.f;
		bool bSpent = false;
	};

	struct FHunted
	{
		TWeakObjectPtr<AGloamFoe> Foe;
		FName Errand;
	};

	AGloamGameMode* Delve() const;
	UGloamHero* Hero() const;
	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void Did(FName Id, int32 By = 1);
	void Told(FName Id, bool bDone);
	void Forget();                                  // the floor is another one
	void ArriveBelow();
	void ArriveHome();
	void FellDown(const FGloamDeed& Deed);
	void HuntedFell(AGloamCreature* Who, AActor* Causer);

	void PlaceFor(AGloamGameMode& Mode, FName Id, FRandomStream& Rng);
	bool FindPlace(AGloamGameMode& Mode, FRandomStream& Rng, FVector& OutAt);
	AGloamErrandThing* Lay(AGloamGameMode& Mode, FName Mesh, float Largest, const FVector& At, float Lift = 0.f);
	FPlaced& Note(EWhat What, FName Id, AGloamUsable* Thing, const FVector& At);
	void PlaceParts(AGloamGameMode& Mode, FName Id, EGloamPart Part, int32 Count, FRandomStream& Rng);
	void PlaceHunted(AGloamGameMode& Mode, FName Id, FRandomStream& Rng);
	void Used(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	bool WasInWater(const FVector& At) const;

	void TickThings(float Seconds);
	void TickBoss(float Seconds);
	void TobitComes(AGloamGameMode& Mode, AGloamFoe& Boss);
	void WearCoat();

	TArray<FPlaced> Placed;
	TArray<FHunted> Hunted;
	TArray<FVector> Taken;                          // places that are in use on this floor
	TArray<FVector> Rung;                           // bells of this floor
	TArray<TWeakObjectPtr<AGloamFoe>> Shot;         // herons that have
	TWeakObjectPtr<AGloamMooringPerson> Guest;
	TWeakObjectPtr<class UStaticMeshComponent> Coat;
	TArray<TWeakObjectPtr<AActor>> Table;
	FDelegateHandle Ear;
	FName Saying;                                   // the errand whose line was said last
	EGloamFolk Visited = EGloamFolk::Count;
	int32 Calls[static_cast<int32>(EGloamFolk::Count)] = {};
	int32 FreshFloor = 0;                           // the first one after the Mooring
	bool bFromHome = false;
	bool bEventSeen = false;
	bool bWarned = false;                           // Tobit has told what he knows about this boss
	float Beat = 0.f;
	float FightFor = 0.f;
	float GuestLeft = 0.f;
};
