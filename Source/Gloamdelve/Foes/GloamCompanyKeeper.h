// Round six's half of the company: hears what the hero does and what the five think of it, lets them speak of themselves, warn,
// leave and come back, puts nests on floors and guards before what a job could not bring home, and pays out jobs. It stands
// beside UGloamCompanionKeeper, which still brings the companion along and shows round four's likes; both share one limit a floor.
// The rules are in Rules/GloamTrust, GloamYoung, GloamJobs and GloamNotice.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamJobs.h"
#include "Rules/GloamManner.h"
#include "Rules/GloamNotice.h"
#include "Rules/GloamTrust.h"
#include "Rules/GloamYoung.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamCompanyKeeper.generated.h"

class AActor;
class AGloamCompanion;
class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class UGloamHero;

UCLASS()
class UGloamCompanyKeeper : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamCompanyKeeper* Get(const UObject* WorldContext);
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- For other parts. All of them may be called at any time and do nothing when there is nobody to hear it.
	// Something the companion may mention within the next minute, or for the whole floor: GloamNotice::Subjects(). A habit says
	// "Hasty" or "Thorough", a new scar "Scar", an answer in a talk "Answer".
	static void Notice(const UObject* WorldContext, FName Subject, bool bLasts = false);
	// One of the twelve deeds was done in a way that tells no EGloamDeed: a choice at a crossing, for instance.
	static void Did(const UObject* WorldContext, FName DeedId);
	// A calmed beast has left its young one behind (6-B3). False: there is none for this hero.
	static bool LeaveYoung(const UObject* WorldContext, FName Beast, EGloamFoeKind Body, const FVector& At);
	// What an answer costs or gives with whoever is along, in points. The limit of a floor holds.
	static void Moved(const UObject* WorldContext, float By);
	static bool SaidLately(const UObject* WorldContext);
	// The hero sits by a fire with them: their secret if it is time, else a word about something. False: they have nothing to say.
	bool TalkAtCamp();
	// While somebody else puts the guards of a job on the floor (a crossing), no guards appear by themselves.
	bool bGuardsElsewhere = false;

	// ---- For the page and the camp. Each saves, and says why not.
	bool Order(EGloamCompanion Who, EGloamManner Manner);
	bool BringYoung(int32 Id, FText& OutWhy);
	bool Send(int32 Offer, const GloamJobs::FWho& Who, FText& OutWhy, int32 FloorsLess = 0);
	int32 Shorter() const;                                     // floors that a job of the board takes less, thanks to somebody at home
	bool Collect(int32 Job, FText& OutWhat);                   // OutWhat: what came, or why not
	bool Tell(EGloamCompanion Who);                            // the secret, now
	bool End(EGloamCompanion Who, int32 Which);
	int32 Pair(int32 A, int32 B, FText& OutWhy);
	bool LetGo(int32 Id);
	bool NameYoung(int32 Id, const FString& Name);
	bool AtHome() const;
	int32 KennelStage() const;

	// ---- For a floor that is kept (Foes/GloamCompanyKept.cpp): where the other half of a job lies, and who of its guards still stands.
	struct FKeptGuards
	{
		int32 Seed = 0;                                        // of the job. 0: nothing was kept
		FVector At = FVector::ZeroVector;
		bool bFelled = false;
		TArray<int32> Numbers;                                 // of the foes
	};
	FKeptGuards KeepGuards() const;
	void RaiseGuards(const FKeptGuards& Kept) { KeptGuards = Kept; }

	// ---- For the console and the tours.
	bool PutNest();                                            // here, whatever the floor says
	bool PutGuards();
	bool WalkToBundle() const;                                 // beside the other half of a job
	void PassFloors(int32 Count);                              // as if they had been walked
	bool RemarkNow();
	bool RemarkOn(FName Subject);                              // this one, whether it was said or not, and nothing is written down
	FString Noticed() const;                                   // what they could speak about here and now
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FHeard
	{
		FGloamDeed Deed;
		bool bNobodyUp = false;                                // for a floor that ends: counted when it was heard
	};
	struct FWord
	{
		EGloamCompanion Who = EGloamCompanion::None;
		FText Line;
	};

	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void Judge(const FHeard& Told);
	void Do(FName DeedId);
	void ShowMove(EGloamCompanion Who, const GloamTrust::FMoved& Move, int32 OpenBefore, bool bGiftBefore);
	void Arrive();
	void FloorBehind();
	void StepWords(float DeltaTime);
	void StepLeaving();
	void StepGuards();
	void StepRemark(float DeltaTime);
	void StepPlaces(float Seconds);
	bool Remark();
	bool IsPeace(float Seconds) const;                         // no blow for so long, nobody awake near, nothing open
	void Say(EGloamCompanion Who, const TArray<FText>& Lines);
	void ToastNow(const FText& Line, bool bGood = true) const;
	AActor* PutLook(const FVector& At, FName Mesh, FName Fallback, float Scale) const;

	bool FindCell(int32 Which, FVector& OutAt) const;          // 0 for nests, 1 for guards: never the same cell
	void PlanNest();
	bool SetNest(const FVector& At, const FGloamYoungOne& One);
	FName NestBeast;                                           // of the trail whose den it lies in; None: any other nest
	void OnNest(AGloamUsable* Thing, AGloamWizard* Wizard);
	void PlanGuards();
	bool SetGuards(const FVector& At, int32 Job, const FKeptGuards* Kept = nullptr);
	void OnBundle(AGloamUsable* Thing, AGloamWizard* Wizard);
	void ShowKennel();

	UGloamHero* Hero() const;                                  // null also for the lent hero of the daily floor: nothing of his is kept
	AGloamGameMode* Mode() const;
	void SaveNow() const;

	FDelegateHandle Hearing;
	TArray<FHeard> Waiting;
	bool bArrives = false;
	float ArriveIn = 0.f;

	// This floor
	TMap<FName, int32> Times;
	int32 Felled = 0;
	int32 FelledLow = 0;
	int32 Parts = 0;
	float FloorFor = 0.f;
	float SinceBlow = 100.f;
	bool bLowNoted = false;
	float CheckRest = 0.f;

	// Words
	TArray<FWord> Queue;
	float QueueRest = 0.f;
	TArray<FText> LikedNow;
	TArray<FText> DislikedNow;
	EGloamCompanion OpinionOf = EGloamCompanion::None;
	GloamNotice::FNow Now;
	int32 InRoom = INDEX_NONE;                                 // of the layout, and for how many seconds
	float RoomFor = 0.f;
	float NoticeRest = 20.f;
	float SaidAgo = 1000.f;
	TArray<FName> NextFloor;                                   // what is still worth a word on the floor after this one
	TArray<FText> Later;                                       // news of a floor that ended, for when the next one can be seen
	float LaterRest = 0.f;
	int32 OfHero = 0;                                          // whose news they are

	// Things
	TWeakObjectPtr<AGloamUsable> Nest;
	TWeakObjectPtr<AActor> NestLook;
	FGloamYoungOne NestOne;
	TWeakObjectPtr<AGloamUsable> Bundle;
	TWeakObjectPtr<AActor> BundleLook;
	TArray<TWeakObjectPtr<AGloamFoe>> Guards;
	int32 GuardsOf = 0;                                        // the seed of the job
	FKeptGuards KeptGuards;                                    // read from a kept floor, until PlanGuards has used it
	bool bGuarded = false;
	TArray<TWeakObjectPtr<AActor>> Kennel;
};
