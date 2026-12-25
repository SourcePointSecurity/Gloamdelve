// Foes who kneel (6-C4). When its leader has fallen, one of the last two of a group may drop its weapon and go down on its knees for
// eight seconds. Whoever goes to it decides; whoever strikes it, fells it; whoever walks on, lets it run. People only, once a floor.
//
// Whether a group has somebody who would kneel is decided by the floor's number and the group's, not by a die in the fight.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamStoryCore.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamKneel.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;

UCLASS()
class UGloamKneel : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamKneel* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void Arrived();                                     // a new floor: nobody is known
	bool Force();                                       // the nearest foe that has knees goes down on them, for the console
	bool IsKneeling(const AGloamFoe& Foe) const { return Who.Get() == &Foe; }

	static bool HasKnees(EGloamFoeKind Kind);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Look(AGloamGameMode& Mode);
	void Kneel(AGloamGameMode& Mode, AGloamFoe& Foe);
	void Hold(AGloamGameMode& Mode, float Seconds);
	void Used(AGloamUsable* Thing, AGloamWizard* Wizard);
	FString Decided(GloamStoryCore::EKneel What);
	void Done(AGloamGameMode& Mode);                    // what was decided happens
	void Struck(AGloamCreature* Creature, float Amount, const FGloamHit& Hit);
	void Runs(AGloamGameMode& Mode);
	void LetPromptGo();

	TSet<int32> Led;                                    // groups whose leader has been seen upright
	TWeakObjectPtr<AGloamFoe> Who;
	TWeakObjectPtr<AGloamUsable> Use;
	std::vector<GloamStoryCore::EKneel> Offered;
	FDelegateHandle Blow;
	uint32 Seed = 0;
	float Left = 0.f;
	float Since = 0.f;
	float HadHealth = 0.f;
	float Beat = 0.f;
	int32 Answer = INDEX_NONE;                          // GloamStoryCore::EKneel, once it has been given
	bool bStruck = false;
	bool bShown = false;                                // the breath of grace is over
	bool bDone = false;                                 // somebody has knelt on this floor
};
