// Where the parts of a floor lie: it hears what the hero does (Rules/GloamDeeds.h) and lets the region's part fall out of
// chests, hidden rooms and broken things, a foe's part out of foes, and the token out of a boss. The numbers and why they are
// what they are: Rules/GloamParts.h. It also remembers what was picked up last, for the line in the HUD.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamPartsBelow.generated.h"

class AGloamGameMode;
struct FGloamDeed;

// The region's share of one floor and how it is handed out. Plain, so that the tests can walk through floors.
struct FGloamPartsShare
{
	int32 Left = 0;

	int32 FromChest();                                      // two, or half of what is there
	int32 FromSecret() { return FromChest(); }
	int32 FromBroken(FRandomStream& Rng);                   // now and then one
	int32 FromBoss();                                       // everything that is still there
};

UCLASS()
class UGloamPartsBelow : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamPartsBelow* Get(const UObject* WorldContext);
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void Drop(EGloamPart Part, int32 Count, const FVector& At);

	// For the HUD.
	struct FNews
	{
		EGloamPart Part = EGloamPart::None;
		int32 Count = 0;
		float Age = 0.f;
		FString Words;                                      // written once, when it changes
		FName Icon;
		FLinearColor Colour = FLinearColor::White;
	};
	const TArray<FNews>& News() const { return Latest; }
	static constexpr float NewsLife = 4.f;

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void NewFloor(const AGloamGameMode& Mode);
	void Note(EGloamPart Part, int32 Count);

	FGloamPartsShare Share;
	FRandomStream Rng;
	TArray<FNews> Latest;                                   // three at most
	FDelegateHandle Listening;
};
