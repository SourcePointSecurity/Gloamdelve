// A preview actor with no stats or gameplay hooks. Only the local page owns its lifetime.
#pragma once
#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamHeroStage.generated.h"

class UGloamBody;
class UGloamHero;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneCaptureComponent2D;
class UStaticMeshComponent;
class UTextureRenderTarget2D;
enum class EGloamAct : uint8;

namespace GloamShowcase
{
	// The studio and its actor use this clock even if a slow capture
	// stretches a frame beyond a short wind-up or release.
	inline float FrameSeconds(float Dt) { return FMath::Clamp(Dt, 0.f, .1f); }

	struct FMotion
	{
		EGloamAct Act;
		float Length;
		float Release;
	};
	FMotion Motion(EGloamSpell Spell);
}

UCLASS(Transient, NotPlaceable)
class AGloamHeroStage : public AActor
{
	GENERATED_BODY()

public:
	static constexpr int32 Size=1152;
	AGloamHeroStage();
	static AGloamHeroStage* Open(UWorld* World);
	bool Show(EGloamHeroClass Who, const UGloamHero* Equipped=nullptr);
	void Step(float Dt, int32 Skill, bool bPerform, float Rotation);
	void Turn(float Degrees);
	void Zoom(float Rate);
	UTextureRenderTarget2D* Picture() const { return bReady?Target.Get():nullptr; }

private:
	UPROPERTY() TObjectPtr<UGloamBody> Body;
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Eye;
	UPROPERTY() TObjectPtr<UPointLightComponent> Edge;
	UPROPERTY() TObjectPtr<UPointLightComponent> KeyLamp;
	UPROPERTY() TObjectPtr<UPointLightComponent> Bounce;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Target;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Plinth;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Backdrop;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Sky;
	float Moment=0.f;
	EGloamHeroClass Shown=EGloamHeroClass::Count;
	EGloamSpell Current=EGloamSpell::None;
	float Yaw=-22.f;
	float Frame=0.f;
	float NextStream=0.f;
	float Since=0.f;
	float Length=0.f;
	float HitAt=0.f;
	float Next=.25f;
	float Scale=1.f;
	FVector2f Framing=FVector2f::ZeroVector;
	FVector2f FramingStart=FVector2f::ZeroVector;
	float FramingAge=0.f;
	bool bReady=false;
#if !UE_BUILD_SHIPPING
	FVector HandStart[2]={FVector::ZeroVector,FVector::ZeroVector};
	double Travel=0.;
	bool bCheckMotion=false;
#endif
};
