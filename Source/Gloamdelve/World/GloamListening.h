// Listening at a doorway (6-B4). Who stands still in one for a second hears the room behind it: how many sleep there, who leads
// them, and with practice what they guard. The hero's signs over their heads are drawn by Ui/GloamTradeDial for three seconds.
#pragma once

#include "World/GloamFloorExtras.h"
#include "GloamListening.generated.h"

UCLASS(NotPlaceable, Transient)
class AGloamListening : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static constexpr float StandSeconds = 1.f;
	static constexpr float ShowSeconds = 3.f;
	static constexpr float DoorReach = 190.f;

	static AGloamListening* Find(const UObject* WorldContext);
	static void Arrive(AGloamGameMode& InMode);
	virtual void Tick(float DeltaTime) override;

	enum class EWho : uint8 { Sleeps, Waits, Leads };
	struct FShape { FVector At = FVector::ZeroVector; float High = 180.f; EWho Who = EWho::Sleeps; };
	const TArray<FShape>& GetShapes() const { return Shapes; }
	float Strength() const { return FMath::Clamp(ShowLeft / 0.6f, 0.f, 1.f); }         // fades out at the end
	float StoodShare() const { return bAtDoor ? FMath::Clamp(StoodFor / StandSeconds, 0.f, 1.f) : 0.f; }
	bool Hear(int32 Room);                                 // also for the console. False: nobody is in there

private:
	struct FDoor { FVector At = FVector::ZeroVector; FVector Way = FVector::ZeroVector; int32 Room = INDEX_NONE; int32 Beyond = INDEX_NONE; };
	TArray<FDoor> Doors;
	TArray<FShape> Shapes;
	TArray<TWeakObjectPtr<AGloamFoe>> Dull;                // Listening 5: they strike weakly when they get up
	TMap<int32, double> Heard;                             // when each room was listened to
	float ShowLeft = 0.f;
	float StoodFor = 0.f;
	float LookClock = 0.f;
	bool bAtDoor = false;
};
