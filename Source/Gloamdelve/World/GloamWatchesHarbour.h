// 5-H3: the harbour by the hour and in its weather. Light over the rafts, their lamps, the gulls of the morning, and a word on arrival
// about what the weather is good for. Rain, snow and wind themselves are AGloamSky's, their noise UGloamSoundscape's.
// Private to World/GloamWatches.
#pragma once

#include "World/GloamFloorExtras.h"
#include "World/GloamWatches.h"
#include "GloamWatchesHarbour.generated.h"

class AGloamFloorBuilder;

UCLASS(NotPlaceable, Transient)
class AGloamHarbourHours : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static AGloamHarbourHours* Arrive(AGloamGameMode& InMode);
	void Hurry() { Step = 0.4f; }                       // for the console: the light changes in two seconds

private:
	static constexpr int32 MostGulls = 6;
	struct FGull { USceneComponent* Seat = nullptr; double Angle = 0.0; double Turn = 0.0; double Wide = 0.0; double High = 0.0; };      // Seat is kept by Parts

	void Begin();
	void SendLook();

	UPROPERTY() TObjectPtr<AGloamFloorBuilder> Builder;
	FGull Gulls[MostGulls];
	GloamWatches::FHomeLook From;
	GloamWatches::FHomeLook Look;
	GloamWatches::FHomeLook Goal;
	EGloamWatch Watch = EGloamWatch::Still;
	EGloamWeather Weather = EGloamWeather::None;
	float Turned = 1.f;                                 // 0 to 1, from From to Goal
	float Step = 0.05f;                                 // of it, a second
	float LookIn = 0.f;
	float Flock = 0.f;                                  // 0: no gull of the morning is here
	float CryIn = 2.f;
	float WordIn = 3.5f;
};
