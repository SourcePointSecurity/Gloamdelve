// What the foes of each room were doing before the hero came (5-E4), at work: they are put into their places while the floor loads, act,
// walk and show a sign while they have not noticed anything, and leave all this behind when they wake. Where they stand is worked out in
// GloamMeetRules.
#pragma once

#include "GloamMeetRules.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamMeetings.generated.h"

class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
struct FGloamRoomRecipe;

UCLASS()
class UGloamMeetings : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamMeetings* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// At the end of AGloamGameMode::QueueFoes: moves those that wait to be spawned. Not on a floor that comes back out of a save.
	static void Arrange(AGloamGameMode& Mode, const TArray<FGloamRoomRecipe>& Recipes);
	// For AGloamBrain::LookOut: multiplies the distance at which a sleeping foe notices the hero. 1 for one that is in no meeting.
	static float WakeShare(const AGloamFoe& Foe);
	// Somebody has taken this one elsewhere (a rest room does): it leaves its meeting, comes out of hiding and is a plain sleeper.
	static void Leave(AGloamFoe& Foe);

	bool FindWay(FName Id, FVector& Out) const;             // for the console
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;    // play worlds only

private:
	struct FMember
	{
		FGloamMeetPost Post;
		EGloamFoeKind Kind = EGloamFoeKind::Siltling;
		TWeakObjectPtr<AGloamFoe> Foe;
		bool bWoke = false;
	};

	struct FGroup
	{
		FGloamMeeting Plan;
		const FGloamMeetRow* Row = nullptr;
		TArray<FMember> Members;
		float Clock = 0.f;
		float Gone = 0.f;                   // cm the first of a file has walked
		float Speed = 0.f;
		float Sign = 0.f;                   // until the next one
		int32 Beats = 0;
		bool bRuns = false;                 // a chase begins when somebody is there to see it
		bool bOver = false;
	};

	void Forget();
	void Bind(AGloamGameMode& Mode);        // the foes are there now: who is who
	void Walk(FGroup& One, float DeltaTime, bool bNear);
	void Show(FGroup& One, const AGloamWizard& Hero);       // the sign, and what they do
	void Woke(FGroup& One, FMember& Who, const AGloamWizard& Hero);
	void Finish(FGroup& One, AGloamGameMode& Mode);

	TArray<FGroup> Groups;
	TMap<TWeakObjectPtr<const AGloamFoe>, float> Shares;
	int32 Floor = 0;
	int32 Seed = 0;
	bool bBound = false;
	float Far = 0.f;                        // until the groups out of sight are moved again
};
