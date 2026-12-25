// Shoals (round five, 5-G5): forty small animals run across the floor to their hole, and something is behind them. They hurt nobody.
// Whoever keeps up with them finds the hole and what they carried into it; whoever stands and watches meets the hunter.
// When, where and how fast is in Foes/GloamPassing. The part of the floor that owns it is in the .cpp.
#pragma once

#include "Foes/GloamPassing.h"
#include "World/GloamFloorExtras.h"
#include "GloamShoals.generated.h"

class UInstancedStaticMeshComponent;
namespace GloamFloorCodec { class FReader; class FWriter; }

UCLASS(NotPlaceable, Transient)
class AGloamShoal : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	AGloamShoal();

	static AGloamShoal* Find(const UObject* WorldContext) { return GloamFindOne<AGloamShoal>(WorldContext); }

	bool Arrive(AGloamGameMode& InMode);                    // behind the cover. False: this floor has no way for them
	void Step(float DeltaTime);                             // from the part

	void Write(GloamFloorCodec::FWriter& Out) const;
	void Read(const GloamFloorCodec::FReader& In);
	uint32 Mark() const;

	// ---- For the console.
	void Call();                                            // they are heard now
	FVector WhereHead() const;                              // the first of them, or where they will come from
	FVector WhereHole() const { return Run.Way.Num() > 0 ? Run.Way.Last() : FVector::ZeroVector; }
	FString Report() const;

private:
	struct FOne { float Late = 0.f; float Aside = 0.f; float Phase = 0.f; float Size = 1.f; };

	void Move();                                            // all forty
	void ShowHole(bool bShow);
	void FindHole();
	void SendHunter(float Along, bool bAwake);

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Sheet;

	GloamShoalRules::FRun Run;
	FOne List[GloamShoalRules::Count];
	FTransform Fix;
	USceneComponent* Hole = nullptr;                        // Parts of the base class keeps it alive
	float Clock = 0.f;
	float High = 0.f;                                       // cm above the floor: moths fly
	float MoveIn = 0.f;
	float SoundIn = 0.f;
	float LookIn = 0.f;
	bool bTold = false;
	bool bHole = false;                                     // it can be seen
	bool bFound = false;
	bool bHunter = false;                                   // it has come
	bool bAway = false;                                     // the animals are out of sight
};
