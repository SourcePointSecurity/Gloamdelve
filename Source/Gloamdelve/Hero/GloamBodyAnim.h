// Turns "walk this way, swing now, look there" into a pose for UGloamBody. Everything that decides is done on the game
// thread and kept in FGloamBodyDrive; the proxy in the .cpp reads a copy of it on a worker and builds the pose.
// OWNER: package 8.
#pragma once

#include "GloamTypes.h"
#include "GloamBody.h"
#include "Animation/AnimInstance.h"
#include "GloamBodyAnim.generated.h"

class UAnimSequence;

// How the hands are used. Follows from the stance and from what is held.
enum class EGloamHands : uint8 { Staff, Maul, Bow, Gun, Spear, Lamp, Knives, Tool, Shield, Barrel, Free, Count };

struct FGloamActRow;

// One clip laid over the walk.
struct FGloamBodyLayer
{
	const FGloamActRow* Row = nullptr;
	const UAnimSequence* Clip = nullptr;
	EGloamAct Act = EGloamAct::None;
	bool bIdle = false;             // the body's own idea while nobody asks anything of it; never counts as busy
	float Age = 0.f;
	float Seconds = 1.f;
	float Strike = 0.45f;
	float FadeIn = 0.08f;
	float FadeOut = 0.15f;
	bool bLeaving = false;          // being replaced, or stopped
	float Leaving = 0.f;            // seconds left of that
	float LeaveWhole = 0.12f;
	float Way = 0.f;                // which way the figure is turned while a dash or roll carries it, radians
	bool bWaySet = false;
	// Worked out every frame for the pose.
	float ClipTime = 0.f;
	float Weight = 0.f;
	float Turn = 0.f;
};

struct FGloamBodyDrive
{
	const UAnimSequence* Stance = nullptr;
	float StanceTime = 0.f;
	const UAnimSequence* Walk[8] = {};
	const UAnimSequence* Jog[8] = {};
	float Phase = 0.f;              // strides; whole numbers are where the left foot comes down
	int32 DirA = 0;
	int32 DirB = 0;
	float DirMix = 0.f;
	float JogMix = 0.f;
	float Moving = 0.f;             // 0 stands, 1 walks
	float LegTurn = 0.f;            // hips lag behind when turning on the spot, radians to the right
	FVector Lean = FVector::ZeroVector;   // turn vector in the figure's space
	float AimYaw = 0.f;             // radians to the right and down
	float AimPitch = 0.f;
	FVector2D Jolt = FVector2D::ZeroVector;
	float SwaySpine = 1.f;          // share of the walk that spine and arms keep
	float SwayLeft = 1.f;
	float SwayRight = 1.f;
	float LookYaw = 0.f;            // the head alone, towards whoever is looked at
	float LookPitch = 0.f;
	bool bStill = false;            // a hit pause: cloth waits as well
	bool bAfloat = false;           // under water: cloth and hair rise
	bool bStand = false;            // the feet keep their places on the floor and step after the body
	TArray<FGloamBodyLayer, TInlineAllocator<4>> Layers;
};

UCLASS(Transient, NotBlueprintable)
class UGloamBodyAnim : public UAnimInstance
{
	GENERATED_BODY()

public:
	// False when the clips needed to stand and walk are missing.
	bool SetHands(EGloamHands Now, FName BodyName);
	EGloamHands GetHands() const { return Hands; }
	static void Needs(EGloamHands Which, FName BodyName, TArray<FString>& Packages);      // the clips SetHands will load

	// False when no clip fits; the caller then behaves as if the act were done.
	bool Start(EGloamAct What, float Seconds, float Strike);
	void Leave(float Seconds);                                  // fades every act out
	bool IsBusy() const;                                        // an act is playing that is not on its way out
	bool IsWhole() const;                                       // and it uses the legs too
	EGloamAct Doing() const;                                    // the newest act that is not on its way out
	float DrawFraction() const;                                  // 0 to 1, or -1 outside the draw
	void Kick(const FVector2D& Way) { JoltSpeed += Way; }
	void Freeze(float Seconds) { FrozenLeft = FMath::Max(FrozenLeft, FMath::Min(Seconds, 0.3f)); }
	void LookAt(const FVector& Where) { LookWhere = Where; bLooking = true; }
	void LookAway() { bLooking = false; }

	void Step(float DeltaTime, const FVector& Velocity, const FVector& Aim, float Pace);
	void Forget();                                              // cloth starts from rest, after a teleport or a new mesh

	const FGloamBodyDrive& GetDrive() const { return Drive; }
	bool TakeForget() { const bool bWas = bForget; bForget = false; return bWas; }

	struct FStepDown { bool bRight; FVector At; };
	TArray<FStepDown> StepsDown;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
	virtual void NativePostEvaluateAnimation() override;

private:
	const UAnimSequence* Find(const TCHAR* Name);
	void StepLayers(float DeltaTime, const FVector& Local);
	void StepIdle(float DeltaTime, float Going);
	void StepLook(float DeltaTime, const FTransform& Place, double Size);

	UPROPERTY() TMap<FName, TObjectPtr<UAnimSequence>> Clips;    // keeps them loaded while the pose reads them

	FGloamBodyDrive Drive;
	EGloamHands Hands = EGloamHands::Count;
	FName StyleMesh = NAME_None;
	FVector Speed = FVector::ZeroVector;
	FVector2D JoltSpeed = FVector2D::ZeroVector;
	double FootYaw = 0.0;
	bool bFootYawSet = false;
	FVector SlowSpeed = FVector::ZeroVector;                     // trails Speed; the difference is what the body leans against
	FVector LookWhere = FVector::ZeroVector;
	bool bLooking = false;
	bool bLookBack = false;                                     // whoever is looked at stands behind
	float FrozenLeft = 0.f;
	float FrozenOwed = 0.f;                                     // time a hit pause took, given back quickly afterwards
	float RestTime = 0.f;
	float RestUntil = 6.f;
	bool bForget = true;
	int32 LastPick = 0;
	const FGloamActRow* LastFall = nullptr;
};
