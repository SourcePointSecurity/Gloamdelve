// Moves bodies made of separate meshes. Used by every animal and machine, and by people whose skinned body is missing.
// OWNER: package 4. Public section is frozen; the owner may add members.
#pragma once

#include "GloamTypes.h"
#include "Components/SceneComponent.h"
#include "GloamPuppet.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;

// One mesh on a joint, with what is needed to tint it and to put it back after a collapse.
USTRUCT()
struct FGloamPuppetPart
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Clothes;    // what it wore before it turned to glass
	FName Joint;
	int32 JointIndex = INDEX_NONE;
	FTransform Home = FTransform::Identity; // relative to the joint
	bool bSkinned = false;
	bool bBreathes = false;                 // sits on the Body joint

	// While fallen: a loose body, held to the part above it at the joint. World space.
	FVector Middle = FVector::ZeroVector;   // centre of mass
	FQuat Turn = FQuat::Identity;
	FVector Speed = FVector::ZeroVector;
	FVector Spin = FVector::ZeroVector;     // radians per second, about world axes
	FVector Half = FVector(5.0);            // box that touches the floor, in the part's own axes
	FVector Heart = FVector::ZeroVector;    // centre of mass seen from the part's pivot, own axes, scaled
	FVector PinHere = FVector::ZeroVector;  // the joint seen from Middle, own axes
	FVector PinThere = FVector::ZeroVector; // the same joint seen from the middle of the part above, its axes
	FQuat RestTurn = FQuat::Identity;       // turn against the part above when it fell
	FVector FallScale = FVector::OneVector;
	float Mass = 1.f;
	int32 Above = INDEX_NONE;               // index of the part it hangs on
	bool bDropping = false;
};

// A material that can be painted. All parts that wore the same stuff share one: a hit on a crowd then makes a few and not hundreds.
USTRUCT()
struct FGloamPuppetSkin
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Skin;
	UPROPERTY() TObjectPtr<UMaterialInterface> Cloth;       // what was worn before; null when the skin belongs to one part
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Wearer;    // that part; null when it is shared
	FLinearColor Tint = FLinearColor::White;
	float Glow = 0.f;
	bool bCanFlash = false;                 // the material has a Flash input
};

USTRUCT()
struct FGloamPuppetJoint
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<USceneComponent> Node;
	FName Name;
	FVector Offset = FVector::ZeroVector;
	FQuat Rest = FQuat::Identity;
	uint8 Role = 0;
	int32 Number = 0;                       // the digit at the end of the name
	float Side = 0.f;                       // +1 for ...L, -1 for ...R
	int32 Parent = INDEX_NONE;
	FTransform Pose = FTransform::Identity; // this frame, seen from the puppet

	// Springs: a point at the tip that lags behind.
	FVector TipLocal = FVector::ZeroVector; // where the tip rests, in the joint's own axes; zero = no spring
	FVector Tip = FVector::ZeroVector;      // world
	FVector TipSpeed = FVector::ZeroVector;
	float Stiffness = 90.f;
	float Damping = 9.f;
	float Wag = 0.f;                        // degrees it sways by itself
	bool bTipSet = false;

	// Legs with a knee.
	int32 Knee = INDEX_NONE;
	int32 Ankle = INDEX_NONE;
	float Upper = 0.f;
	float Lower = 0.f;
	FVector HomeFoot = FVector::ZeroVector; // seen from the puppet
	FVector Pole = FVector::ZeroVector;     // which way the knee points
	FQuat HipRest = FQuat::Identity;        // seen from the puppet
	FQuat KneeRest = FQuat::Identity;
	FQuat AnkleRest = FQuat::Identity;
	FVector UpperRest = FVector::DownVector;
	FVector LowerRest = FVector::DownVector;
	FVector Foot = FVector::ZeroVector;     // world
	FVector StepFrom = FVector::ZeroVector;
	float StepTime = -1.f;                  // below zero: planted
	float StepSeconds = 0.2f;
	bool bFootSet = false;
	bool bLost = false;                     // broken off: the stump only hangs there
};

enum class EGloamGait : uint8 { Walk, Crawl, Float, Hop, Rooted };
enum class EGloamPose : uint8 { None, Windup, Strike, Cast, Dodge, Stagger, Fall };

// How a body carries itself, on top of its gait. Change it once, when the body is built.
struct FGloamPuppetStyle
{
	float ArmRaise = 1.f;                   // share of the arms' swing in blows
	float Bend = 1.f;                       // share of the body's pitch and drop in poses
	float Twist = 1.f;                      // the body winds back and turns through a blow
	float LeanShare = 1.f;                  // leaning into speed and turns
	float Breath = 1.f;
	float StepHeight = 13.f;
	float FlapRate = 5.f;                   // wings, radians per second
	float FlapWidth = 18.f;                 // degrees
	float HeadYaw = 60.f;                   // how far the head follows what it looks at
	float HeadPitch = 25.f;
	float JawOpen = 28.f;                   // degrees, at the height of a wind-up
	float FootWeight = 0.f;                 // 0 = silent feet, 1 = the floor shakes
	float Loose = 0.15f;                    // how readily it comes apart when it falls: 0 flesh, 1 a stack of plates
};

// Joints with these names are animated automatically: Body, Head, ArmL, ArmR, LegL, LegR.
// Extra legs are Leg1..Leg8. Joints whose name starts with "Spin" turn steadily about their local Z.
// KneeL, KneeR, Knee1..8 below a leg, and FootL.. below a knee, give it two segments and a foot that stays where it was
// put down. The knee bends the way it is bent at rest. Odd and even numbers step in turn, as left and right do.
// Tail.., Spine.., Fin.., Feeler.. and Hang.. follow on springs; WingL, WingR, WingTipL, WingTipR flap;
// Jaw.. opens downwards and Pincer.. upwards before a blow. All other joints are left to their owner.
UCLASS()
class UGloamPuppet : public USceneComponent
{
	GENERATED_BODY()

public:
	UGloamPuppet();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick) override;

	void SetGait(EGloamGait Gait, float StrideLength, float FullSpeed);

	// Call at BeginPlay or later, parents first. Parent None attaches to the puppet (at the feet).
	USceneComponent* AddJoint(FName Joint, FName Parent, const FVector& Offset, const FRotator& Rest = FRotator::ZeroRotator);
	UStaticMeshComponent* AddPart(FName Joint, FName MeshName, bool bMirrorY = false);
	void SwapPart(FName Joint, FName MeshName);                 // None removes it (weapon and off-hand changes)
	USceneComponent* FindJoint(FName Joint) const;

	void Play(EGloamPose Pose, float Seconds);
	void Flash();                                               // brief hit flash
	void SetGlow(const FLinearColor& Colour, float Amount);     // elite tint; amount 0 clears it
	void Collapse(float Seconds);                               // parts fall and shrink

	// ---- Version two.
	FGloamPuppetStyle Style;

	// A part that does not sit straight on its joint. At is applied in the joint's axes, after the mirror.
	UStaticMeshComponent* AddPiece(FName Joint, FName MeshName, const FTransform& At, bool bMirrorY = false);
	void AddSpring(FName Joint, const FVector& TipLocal, float Stiffness, float Damping, float Wag = 0.f);

	void SetLook(const FVector& WorldPoint);                    // the head follows this point until ClearLook
	void ClearLook() { bLooking = false; }
	void SetLift(float Height);                                 // off the floor (a leap), or below it (a burrow)
	float GetLift() const { return LiftNow; }
	void SetTurn(const FRotator& Extra);                        // added to the body: a roll, a rear, a spin
	void Flinch(const FVector& WorldDirection, float Strength); // thrown that way by a blow, 0..1
	void SetBlow(const FVector& WorldSpeed) { BlowSpeed = WorldSpeed; }    // what the last blow does to the falling body
	void SetGlass(bool bOn);                                    // nearly invisible
	void SetShown(bool bOn);
	void Rush(float Share) { FlapBoost = Share; }               // wings beat this much faster

	// ---- Version three.
	void SetSag(float Depth) { SagGoal = Depth; }               // the body sinks this far while the feet stay on the floor
	void LoseLeg(int32 Number);                                 // Leg<Number> and its knee lose their parts and carry nothing any more

private:
	static constexpr int32 ChannelRoom = 16;

	int32 IndexOf(FName Joint) const;
	void SeatOnFeet();
	void SkinPart(FGloamPuppetPart& Part, bool bShare = true);
	bool IsCalm(float Speed, float Yaw) const;                  // it only breathes
	void PaintSkins();
	void SolvePose(float DeltaTime);
	void ApplyPose(float DeltaTime);
	void MeasureLegs();
	void StepFeet(float DeltaTime, const FVector& Velocity);
	void BendLeg(int32 Index, FQuat& OutHip, FQuat& OutKnee) const;
	FQuat FollowTip(FGloamPuppetJoint& Joint, const FTransform& Above, const FQuat& Turned, float DeltaTime);
	void FootLanded(const FGloamPuppetJoint& Joint);
	void TickCollapse(float DeltaTime);
	void StepLoose(float DeltaTime, float Ground);
	void Reassemble();

	UPROPERTY() TArray<FGloamPuppetJoint> Joints;
	UPROPERTY() TArray<FGloamPuppetPart> Parts;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> GlassSkins;
	UPROPERTY() TArray<FGloamPuppetSkin> Dyes;

	EGloamGait GaitKind = EGloamGait::Walk;
	float Stride = 140.f;
	float TopSpeed = 400.f;
	float GaitPhase = 0.f;
	float GaitAmount = 0.f;
	float Clock = 0.f;
	float Lean = 0.f;
	float Bank = 0.f;                       // roll into turns, degrees
	float LastYaw = 0.f;
	float LastSpeed = 0.f;
	float FootLift = 0.f;                   // 0..1, how high the stepping feet are
	float FootRoll = 0.f;                   // which side they are on
	float ArmSwing[2] = {};                 // left, right; -1..1
	bool bHasKnees = false;
	bool bLegsMeasured = false;
	bool bWasSeen = false;
	bool bRestless = false;                 // has wheels: they turn all the time
	float Waited = 0.f;                     // seconds since the last pose

	EGloamPose PoseNow = EGloamPose::None;
	float PoseTime = 0.f;
	float PoseSeconds = 1.f;
	float Mix[ChannelRoom] = {};            // pose channels on springs, see GloamPuppet.cpp
	float MixSpeed[ChannelRoom] = {};
	FQuat StandRotation = FQuat::Identity;  // the puppet's own rotation before a fall
	bool bTipped = false;

	FVector LookPoint = FVector::ZeroVector;
	bool bLooking = false;
	float LiftGoal = 0.f;
	float LiftNow = 0.f;
	float SagGoal = 0.f;
	float SagNow = 0.f;
	FQuat TurnGoal = FQuat::Identity;
	FQuat TurnNow = FQuat::Identity;
	float FlapBoost = 0.f;
	float FlapClock = 0.f;
	FVector BlowSpeed = FVector::ZeroVector;

	FLinearColor GlowColour = FLinearColor::White;
	float GlowAmount = 0.f;
	float FlashLeft = 0.f;
	bool bGlass = false;

	bool bCollapsing = false;
	bool bAtRest = false;
	float CollapseTime = 0.f;
	float CollapseSeconds = 1.f;
	float CollapseSink = 40.f;
};
