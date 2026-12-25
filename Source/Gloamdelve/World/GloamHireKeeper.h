// Hired hands in the world, 6-F6: takes on whoever knelt and was offered work, brings them along from floor to floor, picks whom they
// go for, and says goodbye when the boss has fallen. They fight as the helpers of the powers do (EGloamDuty::Helper), without an end
// after some seconds. The contract is in Rules/GloamHire.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamHire.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamHireKeeper.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
class UGloamHero;

UCLASS()
class UGloamHireKeeper : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamHireKeeper* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// For the talk of those who kneel.
	static FString PriceLine(const UObject* WorldContext);
	static FString WhyNot(const UObject* WorldContext);         // empty: he can be taken on
	bool TakeOn(EGloamFoeKind Kind, const FVector& At);

	bool Adopt(const AGloamFoe& By, AGloamFoe& New);            // somebody whom a hired singer has raised. False: he is none of ours
	void EndContract();                                         // the boss has fallen
	bool FellOne();                                             // the console: the first of them falls
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FBody
	{
		TWeakObjectPtr<AGloamFoe> Who;
		FGloamHiredHand Contract;
		bool bRaised = false;                                   // called by a singer: no contract, gone with the floor
		float Look = 0.f;
		float Lost = 0.f;                                       // seconds that he is far from the hero
		float Turn = 4.f;                                       // until somebody turns on him
	};

	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void Arrive();
	void Leave();                                               // whoever is here goes home now
	AGloamFoe* Raise(AGloamGameMode& Mode, const FGloamHiredHand& Who, const FVector& At);
	void Enlist(AGloamGameMode& Mode, AGloamFoe& Foe, const FGloamHiredHand& Who, bool bRaised);
	void HandleFallen(AGloamCreature* Who, AActor* Causer);
	void Aim(AGloamGameMode& Mode, const AGloamWizard& Wizard, FBody& One);
	void KeepUp(AGloamGameMode& Mode, const AGloamWizard& Wizard, FBody& One, float Seconds) const;
	bool PlaceBeside(const AGloamGameMode& Mode, const AGloamWizard& Wizard, int32 Which, FVector& Out) const;
	UGloamHero* Hero() const;                                   // null for the lent hero of the daily floor

	TArray<FBody> Bodies;
	FDelegateHandle Hearing;
	float ArriveIn = -1.f;                                      // below zero: nobody is awaited
	float GoIn = -1.f;                                          // until they leave, once they have said goodbye
	float Beat = 0.f;
	bool bToldWaits = false;                                    // on this descent: who is on his pay stays behind
};
