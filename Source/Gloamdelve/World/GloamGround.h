// Who is wet, which ground is wet, and the shocks that run through both. The rules are in Rules\GloamReactions.
// A TRIAL behind Gloam.Trial.Reactions: with that off none of this does anything. Nothing is saved.
// (The class is not called after the file: a spell already has the name AGloamGround.)
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamReactions.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamGround.generated.h"

class AActor;
class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;

UCLASS()
class UGloamWetGround : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamWetGround* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	// What the rest of the game tells it. All of these are safe at any time.
	static void CreatureStruck(AGloamCreature& Who, const FGloamHit& Hit, float Raw, AActor* Causer);     // every hit that landed
	static void FoeStruckFloor(AGloamFoe& Foe, const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit);
	static void PuddleLaid(const AActor* On, float Radius, EGloamElement Element, bool bHeroMade);        // lasts and moves as the actor does
	static void PuddleLaidAt(const UObject* WorldContext, const FVector& At, float Radius, float Seconds, EGloamElement Element, bool bHeroMade);

	bool IsWet(const AGloamFoe& Foe) const;                    // struck by brine a moment ago, or standing in it
	bool IsWetAt(const FVector& At, bool bHeroMade) const;     // water of the floor or a puddle of brine. bHeroMade: the hero's own count
	void MakeWet(AGloamFoe& Foe, float Seconds, bool bShown);
	FString Report() const;                                    // for the console

private:
	struct FPuddle
	{
		TWeakObjectPtr<const AActor> On;
		FVector At = FVector::ZeroVector;
		float Radius = 0.f;
		double Until = 0.0;                 // only without an actor
		bool bOnActor = false;
		bool bHeroMade = false;
	};
	struct FWetness
	{
		double Until = 0.0;
		double NextDrip = 0.0;
	};
	struct FShock
	{
		TArray<GloamReactions::FStep> Way;
		TArray<FVector> Spots;                          // these two by node
		TArray<TWeakObjectPtr<AGloamFoe>> Bodies;       // null for ground
		TArray<float> Sizes;                            // of ground: how wide it lights up
		TWeakObjectPtr<AActor> Causer;
		float Amount = 0.f;
		float StepSeconds = 0.08f;
		float Age = 0.f;
		int32 Next = 1;
		int32 Sounded = 0;
	};
	// A foe's volt on its way to the hero.
	struct FLive
	{
		TArray<FVector> Way;
		TWeakObjectPtr<AActor> Causer;
		FVector At = FVector::ZeroVector;
		float Amount = 0.f;
		float Age = 0.f;                    // since it began to run, then since the mark appeared
		float NextSpark = 0.f;
		int32 Next = 1;
		int32 Warning = 0;
		bool bMarked = false;
	};
	struct FJoin
	{
		int32 Handle = 0;
		float Left = 0.f;
	};

	void React(AGloamFoe& Foe, const FGloamHit& Hit, float Raw, AActor* Causer);
	bool Run(const GloamReactions::FRow& Row, AGloamFoe& Foe, float Raw, AActor* Causer);     // false: this row does nothing here
	bool StartShock(const GloamReactions::FRow& Row, AGloamFoe& Foe, float Raw, AActor* Causer);
	void Land(FShock& Shock, int32 Index);
	void RunToHero(AGloamFoe& Foe, const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit);
	bool TickLive(FLive& One, float DeltaTime);                // false once it is over
	void TickWet();
	void AddGround(const FVector& Around, float Reach, bool bHeroMade, TArray<GloamReactions::FNode>& Out) const;
	bool MayPass(const GloamReactions::FNode& A, const GloamReactions::FNode& B) const;
	bool Wades(const AGloamFoe& Foe) const;
	void AddPuddle(FPuddle&& One);
	bool IsThere(const FPuddle& One) const;
	static FVector MiddleOf(const FPuddle& One);
	void Join(AActor* From, const FVector& FromAt, AActor* To, const FVector& ToAt);           // the visible leap
	void Clear(bool bPuddles);
	double Clock() const;                   // seconds of play

	TArray<FPuddle> Puddles;
	TMap<TWeakObjectPtr<AGloamFoe>, FWetness> Wets;
	TMap<TWeakObjectPtr<AGloamFoe>, double> StunAfter;
	TArray<FShock> Shocks;
	TArray<FLive> Lives;
	TArray<FJoin> Joins;
	float HeroRest = 0.f;                   // one shock a second for the hero's side, one for everything else
	float FloorRest = 0.f;
	float LiveRest = 0.f;
	float LookLeft = 0.f;
	bool bLanding = false;                  // a shock never sets off another
};
