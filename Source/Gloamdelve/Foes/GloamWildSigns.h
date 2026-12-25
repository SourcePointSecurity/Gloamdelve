// What animals leave behind: prints, gnawed bones, feathers. Three signs for a kind, one to three rooms from its nest, so that a
// look at the floor says who lives ahead. Where they lie is decided in GloamWildRules::LaySigns (Core/Wild tests it).
// Whoever finds one reads what it is, and the field book counts it: FGloamFieldPage::Signs.
#pragma once

#include "Foes/GloamWildRules.h"
#include "GameFramework/Actor.h"
#include "GloamWildSigns.generated.h"

class AGloamGameMode;
class UInstancedStaticMeshComponent;
class USceneComponent;

UCLASS(NotPlaceable, Transient)
class AGloamWildSigns : public AActor
{
	GENERATED_BODY()

public:
	AGloamWildSigns();
	virtual void Tick(float DeltaTime) override;

	static void Shapes(TArray<const TCHAR*>& Out);          // all that a sign may be made of: loaded behind the cover, for they are laid in the first moment of play
	void Lay(AGloamGameMode& Mode, const GloamWildRules::FGround& Ground, const TArray<int32>& RoomOf, const TArray<GloamWildRules::FNest>& Nests, uint64 Known);
	uint64 KeepFound() const;               // one bit for each kind and sign, for a floor that is kept. Known above: those that were read before it was left
	int32 NumFound() const { return Found; }
	int32 NumLaid() const { return Signs.Num(); }

private:
	struct FLaid
	{
		GloamWildRules::ESort Sort = GloamWildRules::ESort::Siltling;
		int32 Which = 0;
		FVector At = FVector::ZeroVector;
		bool bFound = false;
	};

	void Put(FName Mesh, const FTransform& Where);
	void Find(FLaid& Sign);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sheets;
	TArray<FName> SheetNames;
	TArray<FTransform> Fixes;
	TArray<FLaid> Signs;
	uint32 Told = 0;                        // sorts whose words have been shown on this floor
	float GlintIn = 1.f;
	int32 Found = 0;
};
