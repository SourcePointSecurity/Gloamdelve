// What of The Sleeper stands and moves on its floor: ribs, gates, the eye, knots of nerves, gill slits and warm springs, and the turn
// that throws everybody to one side. One actor for the floor; the part "PartSleeper" (GloamSleeperBody.cpp) lays it down, runs it and
// keeps it. The rules and the plan are in GloamSleeper.h.
#pragma once

#include "GloamFloorExtras.h"
#include "GloamSleeper.h"
#include "GloamSleeperBody.generated.h"

class AGloamCreature;
class AGloamUsable;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS(NotPlaceable, Transient)
class AGloamSleeperBody : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamSleeperBody* Find(const UObject* WorldContext);

	void Lay(AGloamGameMode& InMode);                       // once the walls stand
	void Begin();                                           // the hero is there, and what was kept has been read
	void Run(float DeltaTime);                              // from the part, once a frame
	void Hear(GloamSleeper::ENoise What, const FVector& At);
	int32 Strike(const FVector& From, const FVector& To, float Reach);     // a blow on the eye or a knot
	bool HearsNothing() const { return bOwnBlow || Phase != EPhase::Asleep; }
	void AddMarks(TArray<FVector>& Out) const;
	FText Line() const;
	float Bar() const;
	uint32 Mark() const;
	void Write(GloamFloorCodec::FWriter& Out) const;
	void Read(const GloamFloorCodec::FReader& In);

	// ---- For the console and the tour.
	void SetNoise(float Level);
	void TurnNow();
	bool FindPiece(GloamSleeper::EPiece Kind, const FVector& Near, FVector& Out) const;       // Count: any that can be stroked
	bool FindSlit(const FVector& Near, FVector& Out) const;
	bool FindSpring(const FVector& Near, FVector& Out) const;
	void SetSpringOff(const FVector& Near);
	bool Stroke(const FVector& Near);
	FString Report() const;

private:
	enum class EPhase : uint8 { Asleep, Warning, Sliding };
	enum class EWater : uint8 { Resting, Swelling, Warm };

	struct FStand
	{
		GloamSleeper::EPiece Kind = GloamSleeper::EPiece::Arch;
		FVector At = FVector::ZeroVector;
		float Yaw = 0.f;
		float High = 0.f;
		float Radius = 0.f;
		float Sunk = 0.f;                                   // cm, so that the camera sees the hero behind it
		float Rest = 0.f;                                   // seconds until stroking it helps again
		float Struck = 0.f;                                 // seconds until the next blow on it counts
		USceneComponent* Seat = nullptr;                    // Parts keeps all of these
		USceneComponent* Comb = nullptr;                    // of a gate
		UPointLightComponent* Lamp = nullptr;
		float Candela = 0.f;
		TWeakObjectPtr<AGloamUsable> Handle;
	};

	struct FGill
	{
		FVector At = FVector::ZeroVector;
		FVector Along = FVector::RightVector;               // its long side
		FVector Aside = FVector::ForwardVector;
		float Open = 0.f;                                   // 0 to 1
		USceneComponent* Lips[2] = { nullptr, nullptr };
		USceneComponent* Deep = nullptr;
	};

	struct FSpring
	{
		FVector At = FVector::ZeroVector;
		EWater State = EWater::Resting;
		float Clock = 0.f;
		float Rest = 10.f;
		float Beat = 0.f;
		int32 Given = 0;
		bool bGives = false;                                // this pool heals the hero
		bool bUsed = false;
		USceneComponent* Skin = nullptr;                    // what swells
	};

	void LayPiece(const GloamSleeper::FPiece& One);
	void LaySlit(const GloamSleeper::FSlit& One);
	void LaySpring(const FIntPoint& Cell, FRandomStream& Dice);
	UStaticMeshComponent* DressAs(USceneComponent* Seat, const TCHAR* Stem);        // false parts of the art fall back to a plain piece
	USceneComponent* MakeDisc(const FVector& At, float Yaw, const FVector2D& Size, const FLinearColor& Colour, float Glow);

	void Enter(const FVector& Hero);
	void BeginTurn(AGloamWizard& Hero);
	void BeginSlide(AGloamWizard& Hero);
	void EndSlide(AGloamWizard& Hero);
	void Slide(float DeltaTime, AGloamWizard& Hero);
	bool Swept(AGloamCreature& Who, const FVector& Step, float Clock);              // true: it is gone or was thrown against a wall
	void InSlit(AGloamCreature& Who, AGloamWizard& Hero);
	bool HoldsOn(const FVector& At) const;
	void TickStands(float DeltaTime, const FVector& Hero);
	void TickGills(float DeltaTime, const FVector& Hero);
	void TickSpring(FSpring& One, float DeltaTime, AGloamWizard& Hero);
	void Erupt(FSpring& One);
	void GiveLoose(int32 Turn);                             // what the first turns shake free
	void TickSleepGift(float DeltaTime, const FVector& Hero);
	void OnStroke(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void Soothe(FStand& One);
	void RenewWords();                                      // the line of the HUD is asked for every frame, so it lies ready
	FVector Beside(const FStand& One, double Far) const;
	bool IsNear(const FVector& At, const FVector& Hero, float Reach) const { return FVector::DistSquared2D(At, Hero) < FMath::Square(static_cast<double>(Reach)); }

	GloamSleeper::FNoise Ears;
	EPhase Phase = EPhase::Asleep;
	float PhaseClock = 0.f;
	FVector SlideWay = FVector::ForwardVector;
	int32 Turns = 0;
	int32 Gifts = 0;                                        // bits: 1 it slept through, 2 and 4 the first two turns
	int32 Visited = 0;                                      // bits by part: its name has been told
	float StateNoise = 1.f;                                 // Restless: twice as loud
	float GiftClock = 0.f;
	float ShakeLeft = 0.f;
	float MoteLeft = 0.f;
	bool bWantsTurn = false;
	bool bOwnBlow = false;                                  // our own blows wake nobody
	bool bHeroBitten = false;
	FVector Loose = FVector::ZeroVector;                    // where the last turn shook something free
	bool bLoose = false;

	TArray<FStand> Stands;
	TArray<FGill> Gills;
	TArray<FSpring> Springs;
	TArray<TWeakObjectPtr<AGloamCreature>> Bitten;          // in this turn, by a slit
	TArray<TWeakObjectPtr<AGloamCreature>> Crashed;         // in this turn, against a wall
	USceneComponent* Dent = nullptr;                        // under the feet of the hero: the floor gives a little
	FText WordsNext;
	FText WordsTurn;
};
