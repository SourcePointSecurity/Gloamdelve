// The Long Walker (round five, 5-G3): three legs as high as masts cross an open floor, twice, each time on another way. It sees
// nobody and cannot be beaten. Where a foot comes down is shown before; whatever is there then breaks. When and where is in
// Foes/GloamPassing. The part of the floor that owns it is in the .cpp.
#pragma once

#include "Foes/GloamPassing.h"
#include "World/GloamFloorExtras.h"
#include "GloamLongWalker.generated.h"

namespace GloamFloorCodec { class FReader; class FWriter; }

UCLASS(NotPlaceable, Transient)
class AGloamLongWalker : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	AGloamLongWalker();

	static AGloamLongWalker* Find(const UObject* WorldContext) { return GloamFindOne<AGloamLongWalker>(WorldContext); }
	static bool IsWalker(const AActor* Who);                // for GloamSides: what it fells was not felled by the hero

	void Arrive(AGloamGameMode& InMode);                    // behind the cover
	void Begin();                                           // after what was kept has been read
	void Step(float DeltaTime);                             // from the part

	void Write(GloamFloorCodec::FWriter& Out) const;
	void Read(const GloamFloorCodec::FReader& In);
	uint32 Mark() const;
	void AddMarks(TArray<FVector>& Out) const;

	// ---- For the console.
	void Call();                                            // the next crossing begins now
	bool SkipTo(bool bCellar, FVector& Out);                // two seconds before the next step on open floor, or the next cellar
	FString Report() const;

private:
	struct FLeg { USceneComponent* Seat = nullptr; FVector At = FVector::ZeroVector; };
	struct FCellar { USceneComponent* Shut = nullptr; USceneComponent* Open = nullptr; UPointLightComponent* Light = nullptr; bool bOpen = false; };

	void Skip();                                            // to the crossing and the step that belong to Clock
	void Stand(int32 Leg, const FVector& Foot, const FVector& Body);
	void Tread(const GloamWalkerRules::FCrossing& Way, int32 Number);
	void OpenCellar(int32 Number);
	void ShowCellar(int32 Number);

	TArray<GloamWalkerRules::FCrossing> Ways;
	TArray<FCellar> Cellars;                                // one for each way; empty when that way has none
	FLeg Legs[GloamWalkerRules::Legs];
	USceneComponent* Shadow = nullptr;                      // Parts of the base class keeps these alive
	float Clock = 0.f;
	int32 Way = 0;
	int32 NextTread = 0;                                    // of this way
	int32 Warned = INDEX_NONE;
	bool bCalled = false;
	bool bShown = false;
};
