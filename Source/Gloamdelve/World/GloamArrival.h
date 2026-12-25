// Round five, 5-A3: arriving without a stutter.
//   Ahead:  near a hatch, in a calm moment, the art of the region behind it is read a few things at a time.
//   Held:   what the next floor needs lives through the clean-up between two floors; everything else goes. One region at a time.
//   Shown:  behind the cover an eye goes round the floor until every shape on it has been drawn once, and holds up the things that
//           only come later: loot, foes of an event, what a secret hides.
//   Learned: what a region needs is written down by looking at its floors (Saved/Gloam/Arrivals.txt), so new art needs no list.
//   Waits:  the cover stays until nothing that stands on the floor waits for its pipelines any more, and says so (GloamCoverWait.h).
//   Early:  on the title the harbor and the last hero are read, at the harbor the region below it, and their pipelines are asked for.
//   Meter:  Gloam.Arrive.Report names the longest pieces of work, behind the cover and in play. A new one: GloamArrival::FStep.
// Gloam.Arrive.On 0 is the way before all this. Nothing here changes what lies on a floor or how it plays.
#pragma once

#include "GloamTypes.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "World/GloamArrivalRules.h"
#include "World/GloamCoverWait.h"
#include "World/GloamPipelines.h"
#include "GloamArrival.generated.h"

class AGloamGameMode;
class AGloamWizard;
class UCameraComponent;
class UPrimitiveComponent;

// ---------------------------------------------------------------- What the rest of the game calls

namespace GloamArrival
{
	bool IsOn();                                        // Gloam.Arrive.On

	// Loading, in this order. All of them do nothing when the switch is off.
	void Crossing(AGloamGameMode& Mode, int32 Floor, bool bHome);   // the old floor is gone, the clean-up comes next
	void Stands(AGloamGameMode& Mode);                  // walls and things stand: the eye may begin while the paths are worked out
	bool Shown(AGloamGameMode& Mode);                   // the last step before the hero comes: false while there is more to draw
	bool Stood(AGloamGameMode& Mode);                   // the hero stands there, still behind the cover: false until he can be drawn too

	// The picture is black for a moment: memory that is due to be cleaned up is cleaned up now.
	void Dark(const UObject* Context);

	// Shapes that somebody will put on this floor later. Call it while the floor is dressed; they are drawn once behind the cover.
	void Soon(const UObject* Context, FName Mesh);

	// Measures the block it stands in. Name: a literal.
	struct FStep
	{
		explicit FStep(const ANSICHAR* InName);
		~FStep();
		FStep(const FStep&) = delete;
		FStep& operator=(const FStep&) = delete;

	private:
		const ANSICHAR* Name;
		double Began;
	};
}

// ---------------------------------------------------------------- The eye behind the cover

UCLASS(NotPlaceable, Transient)
class AGloamArrivalEye : public AActor
{
	GENERATED_BODY()

public:
	AGloamArrivalEye();
	void LookAt(const FVector2D& Spot);
	// Holds up to Most of these shapes before itself, beginning with From. How many it has taken from the list.
	int32 Show(const TArray<TWeakObjectPtr<UObject>>& Shapes, int32 From, int32 Most);
	void PutAway();

private:
	UPROPERTY() TObjectPtr<UCameraComponent> Lens;
	UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Held;
};

// ---------------------------------------------------------------- In the world

UCLASS()
class UGloamArrival : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamArrival* Get(const UObject* WorldContext);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void Crossing(AGloamGameMode& Mode, int32 Floor, bool bHome);
	void Stands(AGloamGameMode& Mode);
	bool Shown(AGloamGameMode& Mode);
	bool Stood(AGloamGameMode& Mode);
	void Dark();
	void Soon(FName Mesh) { if (!Later.Contains(Mesh) && Later.Num() < 64) { Later.Add(Mesh); } }

	// ---- For the console.
	void Report() const;
	void ResetMeter();
	void Force(FName Place) { Forced = Place; }         // as if a hatch to this region were near; None: look again
	void ListLearned() const;
	void ForgetLearned();
	void HoldUp();                                      // the parade before the hero, for a picture

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FWant
	{
		FName Package;
		FName Instead;                                  // when the first is not there; None: nothing
	};
	// The art of one region, held by its handles.
	struct FHeld
	{
		FName Place;
		int32 Level = 0;
		TArray<FWant> Wanted;
		int32 Sure = 0;                                 // the first ones were seen on its floors; the rest only bears its name
		int32 Next = 0;
		TArray<TSharedPtr<FStreamableHandle>> Handles;
		TSharedPtr<FStreamableHandle> Running;
		int32 Things = 0;
		double Mb = 0.0;
		bool bFull = false;                             // memory said stop
		bool bNobody = false;                           // read on the title of a player who has no hero yet

		bool IsDone() const { return !Running.IsValid() && (bFull || Next >= Wanted.Num()); }
	};

	void LoadSeen(const FString& Package);
	void Begin(FHeld& Set, FName Place, bool bAhead) const;
	void Drop(FHeld& Set) const;
	void Read(FHeld& Set, int32 Batch, bool bAhead);
	void ReadAhead(float DeltaTime);
	FName DoorNear(AGloamGameMode& Mode, const AGloamWizard& Hero, bool& bOutAway) const;
	void ReadCover();
	void AtTitle();
	void BeginCommon();                                 // what the hero who played last wears and throws, for the first floor of the program
	bool Making();                                      // once in each picture behind the cover: true while it has to stay for the graphics card
	void SetHurry(bool bOn) const;                      // more time for loading in each frame, while the cover is up
	void MeasurePlay();

	void Gather(TArray<GloamArrivalRules::FStood>& Out);
	void BeginLook(bool bLast);
	bool StepLook();                                    // true when there is nothing more to see
	void EndLook();
	void ReadBook();
	void WriteBook();

	FHeld Now;                                          // of the floor that is played or being made
	FHeld Ahead;                                        // of the one behind the hatch
	FName Forced;
	FHeld Common;                                       // from the title until the first floor stands
	FGloamPrimer Primer;
	double TitleSince = 0.0;                            // 0: not on the title
	double HarborLook = 0.0;                            // when the region below the harbor was asked for last
	float ReadClock = 0.f;
	float AwayClock = 0.f;

	// Loading.
	bool bCover = false;
	bool bWasReady = false;
	uint64 CoverFrame = 0;
	double CoverSince = 0.0;
	double LastReady = 0.0;                             // seconds the last floor took
	double WorstReady = 0.0;
	double PlaySince = 0.0;
	double CleanedAt = 0.0;
	int32 Arrivals = 0;
	int32 Reused = 0;                                   // arrivals that found the art there already
	int32 FoundAhead = 0;                               // things of the last floor that had been read ahead

	// Waiting for the graphics card.
	FGloamCoverWait Patience;
	int32 Told = -1;                                    // the share that the line on the cover says
	int32 StandPictures = 0;                            // since the hero stands behind the cover
	double StandSince = 0.0;

	// The eye.
	enum class ELook : uint8 { None, First, Between, Last, Done };
	ELook Look = ELook::None;
	TWeakObjectPtr<AGloamArrivalEye> Eye;
	TArray<FVector2D> Views;
	TArray<TWeakObjectPtr<UObject>> Parade;
	TArray<TWeakObjectPtr<UObject>> Unseen;             // stands on the floor, but hidden
	TSet<uint32> SeenKeys;
	TSet<FName> SeenPackages;
	TSet<const UObject*> Standing;                      // only compared, never followed
	TArray<FName> Later;
	int32 NextView = 0;
	int32 NextShape = 0;
	int32 Hold = 0;
	double LookSince = 0.0;
	double LookSpent = 0.0;
	int32 ViewsMade = 0;
	int32 ShapesShown = 0;
	int32 LeftOver = 0;                                 // sorts that no view had time for

	// What the regions need.
	TArray<GloamArrivalRules::FNeed> Book;
	TSet<FName> LoadedNow;                              // behind this cover, one after another
	bool bBookNew = false;

	// The first minute of a floor.
	uint64 LastTick = 0;
	int32 LongPictures = 0;                             // over the goal, in the first minutes of all floors
	float WorstPicture = 0.f;                           // ms, first minute
	const ANSICHAR* WorstWork = nullptr;
	double WorstWorkMs = 0.0;
	const ANSICHAR* TopWas = nullptr;                   // of the frame before: its length is known one frame later
	double TopWasMs = 0.0;
};
