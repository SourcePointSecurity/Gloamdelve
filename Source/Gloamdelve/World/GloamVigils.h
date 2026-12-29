// The third floor of a deep road can hold an optional small vigil. It never locks a door.
#pragma once

#include "World/GloamFloorExtras.h"
#include "GloamVigils.generated.h"

struct FGloamLayout;

namespace GloamVigils
{
	inline constexpr float Duration = 9.f;
	inline constexpr int32 Materials = 2;
	inline constexpr float BonusTime = 5.f;
	enum class EMotion : uint8 { Still, Closing, Orbit, Tide, Crossing, Pulse, Count };

	struct FSite
	{
		FIntPoint Centre = FIntPoint(-1, -1);
		TArray<FIntPoint> Edges;
		bool Found() const { return Centre.X >= 0 && Edges.Num() >= 2; }
	};

	struct FCircle
	{
		FVector Offset = FVector::ZeroVector;
		float Radius = 460.f;
		float GoldRadius() const { return FMath::Min(180.f, Radius * 0.61f); }
	};

	FSite Fit(const FGloamLayout& Layout, int32 RoomIndex, const TSet<FIntPoint>& Taken, FIntPoint Required = FIntPoint(-1, -1));
	float RingHeight(const FGloamFloorInfo& Info, FIntPoint Centre);
	EMotion Motion(int32 Seed);
	EMotion SavedMotion(EMotion Chosen, int32 Path);
	float Credit(float Total, float Gold);
	int32 Stock(float Gold);
	FCircle Circle(EMotion Pattern, float Held);
	float Advance(float Held, float Seconds, bool bInside);
	int32 WavesDue(float Held);
}

UCLASS(NotPlaceable, Transient)
class AGloamVigil : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	void PlaceIn(AGloamGameMode& InMode, const GloamVigils::FSite& Site);
	void Step(float Seconds);
	void Resume(float Seconds, int32 Waves, bool bWasLit, float Gold = 0.f);
	void ReadPath(int32 Path) { Pattern = GloamVigils::SavedMotion(Pattern, Path); }
	int32 PathId() const { return 1 + static_cast<int32>(Pattern); }
	float EarnedTime() const { return InGold; }
	uint32 Stamp() const;
	FText Objective() const;
	float Bar() const;
	bool Mark(FVector& Out) const;
	const FVector& CentrePoint() const { return Centre; }
	float HeldFor() const { return Held; }
	int32 WavesRaised() const { return Raised; }
	bool WasLit() const { return bLit; }

private:
	void Light(AGloamUsable* Thing, AGloamWizard* Wizard);
	void ShowCircle();
	void Rise(const FVector& HeroAt);
	void Finish();
	bool Active() const { return bLit && Held < GloamVigils::Duration; }

	UPROPERTY() TObjectPtr<AGloamUsable> Handle;
	UPROPERTY() TObjectPtr<USceneComponent> Halo;
	UPROPERTY() TObjectPtr<USceneComponent> Inner;
	UPROPERTY() TObjectPtr<USceneComponent> Figure;
	UPROPERTY() TObjectPtr<UPointLightComponent> Beacon;
	GloamVigils::EMotion Pattern = GloamVigils::EMotion::Still;
	FVector Centre = FVector::ZeroVector;
	TArray<FVector> Edges;
	FLinearColor LightColour = FLinearColor::White;
	float Held = 0.f;
	float InGold = 0.f;
	float Pulse = 0.f;
	float NextSpark = 0.f;
	float RingZ = 12.f;
	int32 Raised = 0;
	bool bLit = false;
	bool bNear = false;
	bool bInside = false;
};
