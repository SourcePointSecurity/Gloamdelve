#pragma once
#include "Components/SceneComponent.h"
#include "GloamTypes.h"
#include "GloamFamiliar.generated.h"

class AGloamWizard;
class UGloamHero;
class UStaticMeshComponent;

namespace GloamFamiliar
{
	inline constexpr int32 Rest = 5;
	int32 Active(const FGloamHeroSave& Save);
	int32 Rank(int32 Level);
	bool Cycle(FGloamHeroSave& Save);
	bool Previous(FGloamHeroSave& Save);
	FString Name(const FGloamHeroSave& Save);
	FString Detail(const FGloamHeroSave& Save);
	FName Icon(const FGloamHeroSave& Save);
	FString CallName(const FGloamHeroSave& Save);
	FString CallDetail(const FGloamHeroSave& Save);
	inline constexpr float SignalTime = .34f;
	// A hold must begin in play. Crossing a menu, collecting something
	// or releasing the button disarms it until another fresh press.
	struct FSignal
	{
		float Held = 0.f;
		bool bArmed = false;
		bool Step(bool bPressed, bool bDown, bool bFree, float Delta);
	};
}

// Moves after the hero, on the same game clock. No collision, AI controller or navigation cost.
UCLASS()
class UGloamFamiliar : public USceneComponent
{
	GENERATED_BODY()
public:
	void Follow(AGloamWizard& OwnerHero, const UGloamHero* Hero, float Delta, bool bCanAct);
	void Input(AGloamWizard& Me, bool bPressed, bool bDown, bool bFree, float Delta);
	float SignalProgress() const { return Signal.bArmed ? FMath::Clamp(Signal.Held / GloamFamiliar::SignalTime, 0.f, 1.f) : 0.f; }
	float Cooldown() const { return CallLeft; }
	float Fraction() const { return CallLeft / FMath::Max(1.f, CallSpan); }
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shape;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftWing;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> RightWing;
	int32 Shown = INDEX_NONE;
	float Clock = 0.f;
	float RestLeft = 0.f;
	GloamFamiliar::FSignal Signal;
	float CallLeft = 0.f;
	float CallSpan = 1.f;
	uint64 LastUseFrame = 0;
	bool Rally(AGloamWizard& Me, const UGloamHero& Hero);
	float Dive = 0.f;
	FVector Target = FVector::ZeroVector;
	FVector Position = FVector::ZeroVector;
	FGuid OwnerId;
	void Dress(int32 Choice);
	void Help(AGloamWizard& Me, const UGloamHero& Hero);
};
