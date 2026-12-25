// Hunters and helpers, 6-D4. A power that hates the hero (-60 or less) sends one with a name and two others after him, with two
// traits against what he does most; he is told one floor before. A power that trusts him (+60 or more) sends three of its people
// when he is in need, once each descent.
// Rules: Foes/GloamPowerRules (when, who, which traits). What is on its way stands in the save (FGloamHuntSave), so that loading
// again sends the same one. Behind the switch of the powers, Gloam.Trial.Powers.
#pragma once

#include "GloamTypes.h"
#include "Foes/GloamPowerRules.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamHunters.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
class UGloamHero;

UCLASS()
class UGloamHunters : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	using EPower = GloamPowerRules::EPower;

	static UGloamHunters* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	static void LeaveFloor(const UObject* WorldContext);        // from ClearFloor
	void Adopt(const AGloamFoe& By, AGloamFoe& New);            // somebody a helper has called: it helps as long as he does
	const AGloamFoe* Hunter() const { return Leader.Get(); }    // for the HUD; null when none is there

	// For the console and tests.
	bool ForceHunt(EPower Power);                               // on this floor, at once
	bool ForceHelp(EPower Power);
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FHelper
	{
		TWeakObjectPtr<AGloamFoe> Who;
		float Look = 0.f;
	};

	void Plan(UGloamHero& Hero, int32 Floor);                   // once on each floor: who is told, who comes
	void TickHunt(AGloamGameMode& Mode, UGloamHero& Hero, const AGloamWizard& Wizard, float DeltaTime);
	bool Come(AGloamGameMode& Mode, UGloamHero& Hero, const AGloamWizard& Wizard);
	bool FindWayIn(const AGloamGameMode& Mode, const AGloamWizard& Wizard, FVector& Out) const;
	void TickHelp(AGloamGameMode& Mode, UGloamHero& Hero, const AGloamWizard& Wizard, float DeltaTime);
	bool SendHelp(AGloamGameMode& Mode, const AGloamWizard& Wizard, EPower Power);
	void Enlist(AGloamGameMode& Mode, AGloamFoe& Foe);
	void DismissAll();
	void HandleHunterFallen(AGloamCreature* Who, AActor* Causer);

	TWeakObjectPtr<AGloamFoe> Leader;
	TArray<FHelper> Helpers;
	EPower From = EPower::Count;                                // whose hunter it is
	EPower HelpFrom = EPower::Count;
	bool bPlanned = false;
	bool bTell = false;                                         // there is something to say on this floor
	bool bHere = false;                                         // the hunt is for this floor
	float Clock = 0.f;                                          // since the floor was ready
	float Horn = -1.f;                                          // seconds until they are there, once the horn has sounded
	float HelpLeft = 0.f;
	float Owed = 0.f;
};
