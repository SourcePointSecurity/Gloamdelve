// The four places of the growing harbour as they stand on the water round the Mooring: garden, kennel, dock and museum, three
// stages each. The Mooring's own deck stays as it was; the places lie beyond its rails, and are used from inside.
// What a stage costs and gives stands in Rules/GloamHarbour.h. Private to package 5.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamHarbourRafts.generated.h"

class AGloamGameMode;
class AGloamMooring;
class AGloamUsable;
class AGloamWizard;
class UBoxComponent;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

namespace GloamHarbourRafts
{
	FTransform PlaceAt(EGloamPlace Place);                  // the middle of its raft on deck level, front towards the harbour
	FVector UseAt(EGloamPlace Place);                       // inside the rail, where a press opens its page
	FVector BoardAt();                                      // the noticeboard next to the fire
	EGloamFolk SpeakerOf(EGloamPlace Place);                // who says something when it has grown
	FText LineFor(EGloamPlace Place, int32 Stage);
	FName Pick(const FString& Mesh);                        // the rich or the light version, whichever is there; None when neither is
	EGloamPlace& LookingAt();                               // the page opens with this one
	void LeaveFloor(AGloamGameMode* Mode, bool bGoingHome); // from AGloamGameMode::ClearFloor, before everything goes: what is left lying
}

UCLASS(NotPlaceable, Transient)
class AGloamHarbourRafts : public AActor
{
	GENERATED_BODY()

public:
	AGloamHarbourRafts();
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static void Open(AGloamGameMode* Mode, AGloamMooring* Mooring);         // one line in AGloamGameMode::OpenMooring

	void PlayNow(EGloamPlace Place);                        // for the console: the scene of its present stage

private:
	enum class EMotion : uint8 { Still, Sway, Turn, Swing, Gate };

	struct FPiece
	{
		EGloamPlace Place = EGloamPlace::Garden;
		int32 Step = 0;
		EMotion Motion = EMotion::Still;
		FTransform Rest;                                    // against the place
	};

	void Begin(AGloamGameMode* InMode, AGloamMooring* InMooring);
	void Rebuild(EGloamPlace Place);
	void AddPiece(EGloamPlace Place, int32 Step, FName Mesh, const FTransform& Rest, EMotion Motion);
	void AddCases();
	void SetRise(EGloamPlace Place, int32 Step, float Share);               // 0: under water, 1: stands
	void HarbourChanged();
	void OnPlace(AGloamUsable* Thing, AGloamWizard* Wizard, EGloamPlace Place);
	void OnBoard(AGloamUsable* Thing, AGloamWizard* Wizard);
	void OpenPage();
	void Arrive();                                          // the dive, the gull, what is new
	void TickScene(float DeltaTime, const AGloamWizard& Wizard);
	void TickGull(float DeltaTime, const AGloamWizard& Wizard);
	int32 ShownStage(EGloamPlace Place) const;

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<UBoxComponent> BoardBlock;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TObjectPtr<AGloamMooring> Mooring;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;                 // one for each piece, same order as Facts
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Meshes;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;             // one for each place
	UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> CatLabels;
	UPROPERTY() TObjectPtr<USceneComponent> GullJoint;
	TArray<FPiece> Facts;
	int32 Built[static_cast<int32>(EGloamPlace::Count)] = {};
	uint32 BuiltShown = 0;                                  // what the cases held when they were built
	FDelegateHandle Listening;

	EGloamPlace ScenePlace = EGloamPlace::Count;            // Count: none plays
	int32 SceneStage = 0;
	float SceneAge = 0.f;
	int32 SceneBeat = 0;
	float QuietFor = 0.f;
	bool bTold = false;                                     // the hero has heard that something is new
	bool bArrived = false;
	float GullAge = -1.f;                                   // below zero: it does not fly
	FVector GullFrom = FVector::ZeroVector;
	FVector GullTo = FVector::ZeroVector;
	float Clock = 0.f;
};
