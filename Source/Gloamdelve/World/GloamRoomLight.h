// Light with a purpose: one main light for each room, darker edges, and one bright thing to walk towards, chosen by dice from
// what the room holds. A TRIAL (plan 1.2) behind Gloam.Trial.Light, off by default. It only changes looks. Nothing is saved.
// The plan of a floor is always made, so that the switch works while the floor stands and the tour finds the same places.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"
#include "UObject/Object.h"
#include "GloamRoomLight.generated.h"

class AActor;
class USceneComponent;
class USpotLightComponent;

namespace GloamRoomLights
{
	inline constexpr float EdgeDark = 0.42f;    // how much darker the ground is at the walls while the trial is on

	bool IsOn();                                // Gloam.Trial.Light

	// Something in a room that could be the bright one.
	struct FOffer
	{
		FName What;
		FVector At = FVector::ZeroVector;       // on the floor
		float High = 100.f;
		float Weight = 1.f;
	};
	// How much a mesh deserves it; 0: never. High is how tall it stands.
	float WeightOf(FName Mesh, float& High);

	struct FBeam
	{
		FVector At = FVector::ZeroVector;       // what it shines on
		FVector From = FVector::ZeroVector;
		FLinearColor Colour = FLinearColor::White;
		float Lux = 0.f;                        // at the thing
		float Angle = 30.f;                     // half of the cone, in degrees
		float Haze = 1.f;                       // how well the beam itself is seen
	};
	struct FRoom
	{
		FVector Middle = FVector::ZeroVector;
		float Radius = 600.f;                   // from the middle to the farthest cell
		bool bMain = true;                      // small rooms and walks round a well have none
		bool bArena = false;                    // a boss fight needs an even floor and nothing that draws the eye
		TArray<FOffer> Offers;
		// Filled by Plan.
		bool bFocus = false;
		FName Bright;
		int32 Mood = 0;
		FBeam Main;
		FBeam Focus;
	};
	struct FColours
	{
		FLinearColor Lamp = FLinearColor::White;
		FLinearColor LampB = FLinearColor::White;
		FLinearColor Key = FLinearColor::White;
		FLinearColor Glow = FLinearColor::White;
	};
	inline constexpr int32 Moods = 5;
	const TCHAR* MoodName(int32 Mood);
	void Plan(TArray<FRoom>& Rooms, const FColours& Colours, int32 Seed);     // pure: the same seed gives the same light
}

UCLASS(Transient)
class UGloamRoomLight : public UObject
{
	GENERATED_BODY()

public:
	void Begin(TArray<GloamRoomLights::FRoom>&& InRooms, const GloamRoomLights::FColours& Colours, int32 Seed);
	bool IsStale() const;                       // the switch or a dial was turned since Apply
	void Apply(AActor& Owner, USceneComponent& Base);   // makes or removes the lights
	void Send(float Share);                     // the floor's own dimming, as for all lamps
	void Clear();

	// For the lights that were there before. 1 while the trial is off.
	float LampShare(float Candela) const;
	float FillShare() const;
	float KeyShare() const;

	const TArray<GloamRoomLights::FRoom>& Rooms() const { return Plan; }
	FString Report() const;

private:
	void Add(AActor& Owner, USceneComponent& Base, const GloamRoomLights::FBeam& Beam, bool bFocus);

	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Beams;
	TArray<float> Strengths;                    // candela, in step with Beams
	TArray<GloamRoomLights::FRoom> Plan;
	float LastShare = 1.f;
	int32 SeenDials = INDEX_NONE;
	bool bLit = false;
};
