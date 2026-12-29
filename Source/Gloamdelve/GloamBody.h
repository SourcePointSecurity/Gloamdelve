// A skinned person on the engine's mannequin skeleton, driven by motion capture clips. Used by all three hero classes
// and by the foes that are people. Falls back to the puppet when its mesh is missing, so play never stops.
// OWNER: package 8. Public section is frozen; the owner may add private members.
#pragma once

#include "GloamTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "GloamBody.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;

// What the body is asked to do. Each has several clips or variants; one is picked at random.
UENUM()
enum class EGloamAct : uint8
{
	None, SwingA, SwingB, SwingC, HeavySwing, Slam, Thrust, Throw, CastOne, CastBoth, CastUp, Shoot, Volley, Place, Shout, Guard,
	Spin, Dash, Roll, HurtLight, HurtHeavy, Stagger, Fall, Rise, Drink, Use,
	CutA, CutB, CutC, CrossCut, KnifeFan, Blink, Flurry, Hook, Build, Crank, KeySwing, Kneel, Cheer, Fidget, Talk, Sit, Conduct,
	ShieldBash, CarryRun, Count UMETA(Hidden)
};

// How the hands and the idle look between acts.
UENUM()
enum class EGloamStance : uint8 { Staff, TwoHanded, Bow, Unarmed, Lurch, Knives, OneHanded, Shield, Barrel, Count UMETA(Hidden) };

UCLASS()
class UGloamBody : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	UGloamBody();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick) override;

	// MeshName is a skinned mesh in /Game/Bodies, for example "SK_Wizard". False when it or the clips are missing.
	bool Dress(FName MeshName, EGloamStance Stance, float Height = 1.f);
	bool IsDressed() const { return bDressed; }
	static void Needs(FName MeshName, EGloamStance Stance, TArray<FString>& Packages);      // what Dress will load, to have it there before

	// Hands: static meshes from the mesh list. None empties the hand.
	void Hold(bool bRight, FName MeshName, EGloamRarity Rarity = EGloamRarity::Plain);    // the rarity colours the metal, see GloamHdProps::Gild
	USceneComponent* HandPoint(bool bRight) const;              // tip of what the hand holds, else the palm

	// Seconds is the whole length; Strike is the share of it at which the blow lands, so clip and damage agree.
	// Acts on the upper body mix with walking legs, except Slam, Spin, Dash, Roll, Stagger, Fall and Rise.
	void Act(EGloamAct What, float Seconds, float Strike = 0.45f);
	void StopAct(float BlendSeconds = 0.15f);
	EGloamAct Acting() const { return ActNow; }

	// Walking is read from the owner's velocity every frame. Facing is the aim, so the legs strafe by themselves.
	void SetAim(const FVector& Direction);                      // turns chest and head towards it
	void SetPace(float Rate);                                   // chill and haste; scales every clip

	void Flash();
	void SetGlow(const FLinearColor& Colour, float Amount);
	void Dissolve(float Seconds);                               // fades out after a fall
	void Undissolve();
	void Freeze(float Seconds);                                 // hit stop: holds the pose, then goes on
	void LookAt(const AActor* Whom);                            // head and chest; null lets go

	TMulticastDelegate<void(bool /*bRight*/, const FVector& /*At*/)> OnFootDown;   // for steps, dust and splashes

private:
	friend class UGloamBodyAnim;
	friend class UGloamSecondHand;                              // hangs a tool of light in the fist
	friend class UGloamVisibleGear;                             // reads GoneAge: the worn armour goes with the body

	// One thing in or on the body: where it hangs, its shape and its tip.
	void Hang(bool bRight, FName MeshName);
	void Carry();                                               // what this figure holds as long as nobody says otherwise
	void ShowTwin();                                            // the second of a pair of knives
	void StepArrow(float DeltaTime);
	bool StartString();
	void StepString(float Amount, float DeltaTime);
	void RestString();
	UStaticMeshComponent* Extra(TObjectPtr<UStaticMeshComponent>& Made, USceneComponent* Under);
	void Kick(const FVector2D& Way);                            // a jolt that the spine swings out of by itself
	void StepShade(float DeltaTime);
	void Shade();                                               // sends flash, glow and dissolve to the materials
	const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Skins();

	UPROPERTY() TObjectPtr<USceneComponent> Palm[2];            // 0 left, 1 right: the middle of the closed fist
	UPROPERTY() TObjectPtr<USceneComponent> Mount[2];           // carries the held thing, on a hand or elsewhere on the body
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Thing[2];
	UPROPERTY() TObjectPtr<USceneComponent> Tip[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Twin;          // in the left hand, when what the right holds comes in twos
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Arrow;         // on the string while a bow is drawn
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BowLines[2];   // one strand to each nock
	UPROPERTY() TObjectPtr<UMaterialInterface> BowThread;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ClearCord;
	FTransform BowHome = FTransform::Identity;
	FVector BowPivot = FVector::ZeroVector;
	FVector BowTips[2] = {FVector::ZeroVector, FVector::ZeroVector};
	FVector BowNock = FVector::ZeroVector;
	FVector PulledTo = FVector::ZeroVector;
	FVector ArrowNock = FVector::ZeroVector;
	int32 BowSide = INDEX_NONE;
	int32 BowSlot = INDEX_NONE;
	float DrawAmount = 0.f;
	bool bTracedDraw = false;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Mids;

	FVector AimNow = FVector::ZeroVector;
	FName Shown;
	FName Held[2];
	EGloamRarity Metal[2] = { EGloamRarity::Plain, EGloamRarity::Plain };
	bool bAsked[2] = { false, false };                          // somebody has said what this hand holds
	bool bWorn[2] = { false, false };                           // it hangs on the body and the hand itself is free
	bool bPair = false;
	bool bTwin = false;
	TWeakObjectPtr<const AActor> Watched;
	EGloamStance StanceNow = EGloamStance::Staff;
	float PaceNow = 1.f;
	float FlashLeft = 0.f;
	FLinearColor GlowTint = FLinearColor::White;
	float GlowAmount = 0.f;
	float GoneAge = -1.f;                                       // seconds since Dissolve, below 0 when whole
	float GoneSeconds = 1.f;
	bool bShadeOld = false;
	bool bDressed = false;
	EGloamAct ActNow = EGloamAct::None;
};
