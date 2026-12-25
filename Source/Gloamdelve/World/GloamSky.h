// Floors under open sky (5-D3) and weather (5-F3): one comes out into light. Low rails take the place of the outer walls, the sea lies
// far below, and at the gaps in a rail whoever is small is pushed off for good. The hero never falls. The rules are in
// World/GloamSkyRules, what one sees is AGloamSky in World/GloamSkyThings, the part of the floor that runs it all is in GloamSky.cpp.
//
// Everybody else asks here, one line each. All answers are ready numbers, cheap enough for every tick, and on a floor under a roof
// they are what they always were. The weather is the weather where the hero stands: on a lower level he has a roof over him, and then
// nobody is rained on. Wind and sight come from World/GloamAir, so the Salt Stair, the Sleeper and the great fan move shots, gas
// and fire by the same lines.
#pragma once

#include "GloamTypes.h"

class AGloamCreature;
class AGloamFoe;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
struct FHitResult;

namespace GloamSky
{
	// ---- Rules, asked by shots, ground, foes and the hero's aim.
	EGloamWeather Now();                                        // None under a roof and at the harbour, where weather is only seen
	bool IsWet();                                               // it rains on everybody
	float Stay(EGloamElement Element, float Seconds);           // how long something on the floor lasts in this weather
	FVector Carry(const FVector& Flight);                       // cm a second that the wind adds to a shot; nothing for a fast one
	bool Drift(AActor& Lying, EGloamElement Element, float DeltaTime);          // moves fire and gas with the wind, never into a wall. True: it moved
	bool InSight(const FVector& From, const FVector& To, bool bAlways);         // the air lets one see so far
	float FoeTaste(const FGloamFloorInfo& Info, EGloamFoeKind Kind);            // a weight, when a floor is filled

	// ---- The edge.
	bool IsEdge(const FIntPoint& Cell);                         // open air where rock was. Marked Blocked in the plan
	bool IsGap(const FIntPoint& Cell, int32 Side);              // the rail on this side of the cell is broken away. Sides as in GloamSkyRules::Ways
	bool IsOutside();                                           // this floor lies under open sky
	// From AGloamCreature::TickPush, when something stopped a push. True: it is over the edge and gone, loot and all.
	bool PushedOver(AGloamCreature& Who, const FHitResult& Block, const FVector& Push);
	bool IsGoingOver(const AGloamFoe& Who);                     // its body is on its way down: nobody else moves it

	// ---- The picture.
	// From AGloamFloorBuilder::SetLook and SendLamps, after everybody else has had a say in the look of the region.
	void Tone(bool bHome, UExponentialHeightFogComponent& Fog, UPostProcessComponent& Post, UDirectionalLightComponent& Fill, UDirectionalLightComponent& Key);
	void Suns(bool bHome, float Soft, float TuneFill, float TuneKey, UDirectionalLightComponent& Fill, UDirectionalLightComponent& Key);
	float WarnGlow();                                           // warnings shine through fog and dust
	inline constexpr float CloudTile = 6200.f;                  // cm: the shade of clouds that crosses the floor
	inline constexpr float CloudDepth = 0.38f;
	inline constexpr float CloudSpeed = 0.10f;
}
