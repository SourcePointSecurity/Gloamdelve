// The practice raft (round six, G5): a boat from the harbour takes the hero to a raft with a crowd, one large foe and one that strikes
// back, and a sign that counts. Nothing is won or lost there. The meter: Rules/GloamPracticeCore, the dummies: Foes/GloamDummy.
//
// On the raft plays a LENT COPY of the hero (UGloamGameInstance::LendHero, as for Today's Dive), with a purse that pays for
// everything. So skills, paths, masteries, callings and lenses are free to try, up to three builds can be set aside and compared, and
// leaving by any way puts all back: the copy is never written.
//
// For the rest of the game the raft is the harbour (the style of the floor is Mooring) with FGloamFloorInfo::bPractice set. So nothing
// that belongs to a floor below ever begins here.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "Rules/GloamPracticeCore.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "World/GloamLayout.h"
#include "GloamPractice.generated.h"

class AGloamCreature;
class AGloamDummy;
class AGloamGameMode;
class AGloamMooring;
class AGloamSetPieces;
class AGloamUsable;
class AGloamWizard;
class UGloamHero;
class UGloamSpellCaster;
class USceneComponent;
class UTextRenderComponent;
struct FGloamSetPlan;

namespace GloamPractice
{
	const FIntPoint BoatCell(2, 3);                         // no rail here: the boat back lies alongside
	constexpr int32 BoatSide = 2;                           // -X, as at the harbour

	FGloamLayout MakeLayout();                              // an eight-sided raft, wide enough for the largest boss
	void Plan(const FGloamFloorInfo& Facts, FGloamSetPlan& Out);    // from AGloamFloorBuilder::BuildMooring
	bool IsGap(const FIntPoint& Cell, int32 Side);
	FVector LandingAt();                                    // at the harbour, where the boat waits
	FVector BoatAt();                                       // on the raft
	FVector BenchAt();
	FVector DeskAt();                                       // where the page opens
	FVector SignAt();
}

// The inside of the game mode and of the caster, for the raft.
struct FGloamPracticeHand
{
	static bool Make(AGloamGameMode& Mode);                 // true: the raft was built instead of the harbour
	static bool Open(AGloamGameMode& Mode);                 // true: and furnished
	static void SetOut(AGloamGameMode& Mode, bool bHome);
	static void KeepShelf(const AGloamGameMode& Mode, TArray<FGloamTraderOffer>& Out);
	static void FillShelf(AGloamGameMode& Mode, const TArray<FGloamTraderOffer>& Goods);
	static AGloamDummy* Put(AGloamGameMode& Mode, GloamPracticeCore::EDummy Which, const FVector& At, int32 Floor);
	static AGloamUsable* PutThing(AGloamGameMode& Mode, bool bBench, const FVector& At);
	static void SetWorks(AGloamGameMode& Mode, AGloamSetPieces* Works);
	static EGloamSpell SkillOf(const UGloamSpellCaster* Caster, const AGloamCreature& Victim);      // whose blow is landing on it right now
	static bool IsIdle(const AGloamGameMode& Mode);
};

UCLASS()
class UGloamPractice : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UGloamPractice* Get(const UObject* WorldContext);

	// ---- Going and coming
	bool Begin(FString& OutWhyNot);                         // from the harbour only
	bool IsOn() const;                                      // also false once the lent hero is gone by another way
	void End();                                             // the own hero again, and the boat home
	static bool Leaving(const UObject* WorldContext);       // true: somebody was on the raft and is on the way home now
	static bool ComesBack(const UObject* WorldContext);     // the harbour is loaded again after the raft: still the same visit
	static void AtHarbour(AGloamGameMode& Mode);            // the boat at the pier, and the trader's shelf as it was

	// ---- What may be chosen there. Everything holds for the next blow.
	GloamPracticeCore::EState State() const { return Condition; }
	void SetState(GloamPracticeCore::EState Wanted);
	int32 CrowdSize() const { return GloamPracticeCore::CrowdSizes[CrowdAt]; }
	void TurnCrowd(int32 By);
	int32 DummyFloor() const { return Floor; }
	void SetDummyFloor(int32 Wanted);
	bool Strikes() const { return bStrikes; }
	void SetStrikes(bool bWanted) { bStrikes = bWanted; SyncTargets(); }
	int32 Build() const { return Meter.Build(); }
	void SetBuild(int32 Which);                             // sets the present one aside and puts on the other; a new one begins as a copy
	bool HasBuild(int32 Which) const { return Builds[Which].IsValid() || Which == Meter.Build(); }
	bool MayGrow() const;
	void Grow();                                            // next practice milestone with its earned points
	int32 NextLevel() const;
	bool TakeBack();                                        // all points of the build

	const GloamPracticeCore::FMeter& Counts() const { return Meter; }
	FString Report() const;                                 // for the console and the machine test
	void Clear()
	{
		// Clearing the board must not re-label a borrowed B or C as build A.
		const int32 Which = Meter.Build();
		Meter.Clear();
		Meter.SetBuild(Which);
		SyncTargets();
	}

	// ---- Hooks
	static void DummyHurt(AGloamDummy& Who, float Amount, float Wasted, const FGloamHit& Hit, bool bEnds);
	void HeroHurt(float Amount, bool bDeadly) { Meter.Took(Clock, Amount, bDeadly); }
	void BarFull() { Meter.Opened(Clock); }
	void Step(float DeltaTime);                             // from the raft, in play only
	uint32 Changed() const { return Changes; }              // goes up when the dummies have to be put up anew

private:
	void Put(int32 Which);
	void SyncTargets() { Meter.SetTargets({Floor, CrowdSize(), Condition, bStrikes}); }

	bool bOn = false;
	bool bBack = false;
	TArray<FGloamTraderOffer> Shelf;
	TSharedPtr<FGloamHeroSave> Builds[GloamPracticeCore::Builds];       // set aside; none for the one that is worn
	GloamPracticeCore::FMeter Meter;
	GloamPracticeCore::EState Condition = GloamPracticeCore::EState::Plain;
	EGloamCompanion Friend = EGloamCompanion::None;
	int32 CrowdAt = 1;
	int32 Floor = 1;
	bool bStrikes = true;
	uint32 Changes = 0;
	double Clock = 0.0;                                     // seconds of play on the raft

	friend class AGloamPracticeRaft;
};

// What stands on the raft and what the sign says.
UCLASS(NotPlaceable, Transient)
class AGloamPracticeRaft : public AActor
{
	GENERATED_BODY()

public:
	AGloamPracticeRaft();
	virtual void Tick(float DeltaTime) override;
	void Fill(AGloamGameMode* InMode);

private:
	friend class UGloamPractice;

	struct FPlace
	{
		GloamPracticeCore::EDummy Which = GloamPracticeCore::EDummy::Crowd;
		FVector At = FVector::ZeroVector;
		TWeakObjectPtr<AGloamDummy> Who;
		float Rest = 0.f;                                   // until the next one stands up
		bool bOpen = false;                                 // its bar was full a moment ago
	};

	void OnBoat(AGloamUsable* Thing, AGloamWizard* Wizard);
	void OnSign(AGloamUsable* Thing, AGloamWizard* Wizard);
	void WizardHurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit);
	void PutUp();                                           // all dummies anew
	void TickOil(float DeltaTime);
	void TickSign(float DeltaTime);
	void Piece(FName Mesh, const FVector& At, float Yaw = GloamConst::CameraYaw + 180.f);
	UTextRenderComponent* Line(const FVector& At, float Size, const FColor& Colour);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Lines;
	UPROPERTY() TObjectPtr<AGloamSetPieces> Oil;
	TArray<FPlace> Places;
	TWeakObjectPtr<AGloamWizard> Bound;                     // whose blows taken are heard
	uint32 Seen = MAX_uint32;
	float OilAge = 0.f;
	float SignRest = 0.f;
	float SavedRest = 0.f;                                  // until it may say again that the hero would have fallen
	bool bWelcomed = false;
};
