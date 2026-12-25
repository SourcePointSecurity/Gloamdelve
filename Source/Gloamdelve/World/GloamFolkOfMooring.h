// The people of the Mooring: their bodies, their places and what they say. Private to package 5.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamFolkOfMooring.generated.h"

class AGloamWizard;
class UCapsuleComponent;
class UGloamBody;
class UStaticMeshComponent;
class UTextRenderComponent;

// What has been said already, so that nobody repeats himself before he has said everything he has to say.
struct FGloamFolkMemory
{
	TArray<int32> Told[static_cast<int32>(EGloamFolk::Count)];
	int32 Last[static_cast<int32>(EGloamFolk::Count)];

	FGloamFolkMemory() { for (int32& One : Last) { One = INDEX_NONE; } }
};

namespace GloamFolkLines
{
	// What a line may depend on.
	struct FMood
	{
		const FGloamHeroSave& Life;
		EGloamFoeKind NextBoss;
		int32 NextBossFloor;
	};

	FText Next(EGloamFolk Who, const FMood& Mood, FGloamFolkMemory& Memory);
	FText Welcome(const FGloamHeroSave& Life, int32 Step);     // Orla on the first visit; empty when she has said it all
	FText ByTheFire(int32 Roll);                               // the hero's other selves
	int32 CountFor(EGloamFolk Who);                            // all lines, for the tests
}

UCLASS(NotPlaceable, Transient)
class AGloamMooringPerson : public AActor
{
	GENERATED_BODY()

public:
	AGloamMooringPerson();
	virtual void Tick(float DeltaTime) override;

	void BeFolk(EGloamFolk InWho);
	void BeHero(const FGloamHeroSummary& Summary);             // sits by the fire with a name over the head
	bool IsHero() const { return bHero; }
	EGloamFolk GetWho() const { return Who; }
	const FText& GetFullName() const { return FullName; }
	void Speak(float Seconds);                                 // moves the hands and murmurs

private:
	void Wear(FName Mesh, FName Else, FName Last);

	UPROPERTY() TObjectPtr<UCapsuleComponent> Trunk;
	UPROPERTY() TObjectPtr<UGloamBody> Figure;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> StandIn;      // when no body is there
	UPROPERTY() TObjectPtr<UTextRenderComponent> Label;
	EGloamFolk Who = EGloamFolk::Orla;
	FText FullName;
	bool bHero = false;
	bool bLooking = false;
	bool bHomeKnown = false;
	float HomeYaw = 0.f;
	float ActClock = 2.f;
	float TalkLeft = 0.f;
};
