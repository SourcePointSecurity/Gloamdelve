#include "GloamPuppet.h"
#include "GloamFoe.h"
#include "GloamFoeMotion.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "Hero/GloamLens.h"
#include "Rules/GloamFast.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameters.h"

namespace GloamPuppetLocal
{
	// What a joint does by itself, taken from its name.
	enum ERole : uint8 { Still, Body, Head, Arm, Leg, ManyLeg, Knee, Ankle, Wing, WingTip, Follow, Jaw, Pincer, Spin };

	// Pose channels. Angles in degrees, positive pitch lifts the front or swings a limb forward.
	enum EChannel : int32
	{
		BodyPitch, BodyRoll, BodyYaw, BodyLift, BodyPush, HeadPitch, ArmLeft, ArmRight, ArmOut, WingOut, LegTuck, Topple,
		Open, LookYaw, LookPitch,
		ChannelCount
	};

	constexpr float FlashSeconds = 0.12f;
	constexpr float SeenSeconds = 0.3f;
	constexpr float Gravity = 1050.f;
	const FLinearColor FlashColour(1.f, 0.94f, 0.85f);

	float Smooth(float T) { return T * T * (3.f - 2.f * T); }

	void ReadName(const FName& JointName, FGloamPuppetJoint& Out)
	{
		const FString Text = JointName.ToString();
		if (Text.IsEmpty()) { return; }
		const TCHAR Last = Text[Text.Len() - 1];
		Out.Number = FChar::IsDigit(Last) ? static_cast<int32>(Last - TEXT('0')) : 0;
		Out.Side = Last == TEXT('L') ? 1.f : (Last == TEXT('R') ? -1.f : 0.f);
		const bool bPair = Out.Side != 0.f;

		auto Hangs = [&Out](const FVector& Tip, float Stiff, float Damp, float Sway)
		{
			Out.Role = Follow;
			Out.TipLocal = Tip;
			Out.Stiffness = Stiff;
			Out.Damping = Damp;
			Out.Wag = Sway;
		};
		if (Text == TEXT("Body")) { Out.Role = Body; }
		else if (Text == TEXT("Head")) { Out.Role = Head; }
		else if (Text == TEXT("ArmL") || Text == TEXT("ArmR")) { Out.Role = Arm; }
		else if (Text == TEXT("LegL") || Text == TEXT("LegR")) { Out.Role = Leg; }
		else if (Text.StartsWith(TEXT("Leg")) && Out.Number > 0) { Out.Role = ManyLeg; }
		else if (Text.StartsWith(TEXT("Knee")) && (bPair || Out.Number > 0)) { Out.Role = Knee; }
		else if (Text.StartsWith(TEXT("Foot")) && (bPair || Out.Number > 0)) { Out.Role = Ankle; }
		else if (Text == TEXT("WingL") || Text == TEXT("WingR")) { Out.Role = Wing; }
		else if (Text == TEXT("WingTipL") || Text == TEXT("WingTipR")) { Out.Role = WingTip; }
		else if (Text.StartsWith(TEXT("Jaw"))) { Out.Role = Jaw; }
		else if (Text.StartsWith(TEXT("Pincer"))) { Out.Role = Pincer; }
		else if (Text.StartsWith(TEXT("Tail"))) { Hangs(FVector(-40.0, 0.0, 0.0), 80.f, 7.f, 12.f); }
		else if (Text.StartsWith(TEXT("Spine"))) { Hangs(FVector(-44.0, 0.0, 0.0), 150.f, 13.f, 7.f); }
		else if (Text.StartsWith(TEXT("Fin")))
		{
			Hangs(bPair ? FVector(-8.0, -Out.Side * 34.0, 0.0) : FVector(-24.0, 0.0, 10.0), 95.f, 8.f, 8.f);
		}
		else if (Text.StartsWith(TEXT("Feeler"))) { Hangs(FVector(34.0, 0.0, 6.0), 120.f, 7.f, 6.f); }
		else if (Text.StartsWith(TEXT("Hang"))) { Hangs(FVector(0.0, 0.0, -40.0), 60.f, 4.5f, 2.f); }
		else if (Text.StartsWith(TEXT("Spin"))) { Out.Role = Spin; }
		else { Out.Role = Still; }
	}

	FQuat AboutAxis(const FVector& Radians)
	{
		const double Angle = Radians.Size();
		return Angle < 1.e-6 ? FQuat::Identity : FQuat(Radians / Angle, Angle);
	}

	FVector Angles(FQuat Turn)
	{
		Turn.EnforceShortestArcWith(FQuat::Identity);
		return Turn.ToRotationVector();
	}

	// A sphere of the same reach is near enough for how hard a part is to turn.
	float Slowness(const FGloamPuppetPart& Part) { return Part.Mass * FMath::Max(static_cast<float>(Part.Half.SizeSquared()) * 0.3f, 20.f); }
}

UGloamPuppet::UGloamPuppet()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UGloamPuppet::SetGait(EGloamGait Gait, float StrideLength, float FullSpeed)
{
	GaitKind = Gait;
	Stride = FMath::Max(StrideLength, 10.f);
	TopSpeed = FMath::Max(FullSpeed, 10.f);
}

int32 UGloamPuppet::IndexOf(FName Joint) const
{
	return Joints.IndexOfByPredicate([Joint](const FGloamPuppetJoint& Entry) { return Entry.Name == Joint; });
}

USceneComponent* UGloamPuppet::FindJoint(FName Joint) const
{
	const int32 Index = IndexOf(Joint);
	return Index == INDEX_NONE ? nullptr : Joints[Index].Node.Get();
}

USceneComponent* UGloamPuppet::AddJoint(FName Joint, FName Parent, const FVector& Offset, const FRotator& Rest)
{
	bLegsMeasured = false;
	const int32 Known = IndexOf(Joint);
	if (Known != INDEX_NONE)
	{
		FGloamPuppetJoint& Entry = Joints[Known];
		Entry.Offset = Offset;
		Entry.Rest = Rest.Quaternion();
		if (Entry.Node) { Entry.Node->SetRelativeLocationAndRotation(Offset, Entry.Rest); }
		return Entry.Node;
	}

	AActor* Figure = GetOwner();
	if (!Figure || Joint.IsNone()) { return nullptr; }
	if (Joints.Num() == 0)
	{
		Clock = FMath::FRandRange(0.f, 10.f);       // so a pack does not breathe in step
		LastYaw = static_cast<float>(Figure->GetActorRotation().Yaw);
		SeatOnFeet();
	}

	USceneComponent* Above = this;
	int32 ParentIndex = INDEX_NONE;
	if (!Parent.IsNone())
	{
		ParentIndex = IndexOf(Parent);
		if (ParentIndex != INDEX_NONE && Joints[ParentIndex].Node) { Above = Joints[ParentIndex].Node; }
		else
		{
			UE_LOG(LogGloam, Warning, TEXT("Puppet of %s: joint %s has no parent %s yet"), *Figure->GetName(),
				*Joint.ToString(), *Parent.ToString());
			ParentIndex = INDEX_NONE;
		}
	}

	USceneComponent* Node = NewObject<USceneComponent>(Figure);
	Node->SetMobility(EComponentMobility::Movable);
	Node->SetupAttachment(Above);
	Node->SetRelativeLocationAndRotation(Offset, Rest);
	Node->RegisterComponent();

	FGloamPuppetJoint& Entry = Joints.AddDefaulted_GetRef();
	Entry.Node = Node;
	Entry.Name = Joint;
	Entry.Offset = Offset;
	Entry.Rest = Rest.Quaternion();
	Entry.Parent = ParentIndex;
	GloamPuppetLocal::ReadName(Joint, Entry);
	bRestless |= Entry.Role == GloamPuppetLocal::Spin;
	return Node;
}

UStaticMeshComponent* UGloamPuppet::AddPart(FName Joint, FName MeshName, bool bMirrorY)
{
	return AddPiece(Joint, MeshName, FTransform::Identity, bMirrorY);
}

UStaticMeshComponent* UGloamPuppet::AddPiece(FName Joint, FName MeshName, const FTransform& At, bool bMirrorY)
{
	AActor* Figure = GetOwner();
	const int32 Index = IndexOf(Joint);
	USceneComponent* Node = Index == INDEX_NONE ? nullptr : Joints[Index].Node.Get();
	if (!Figure || !Node || MeshName.IsNone())
	{
		if (!MeshName.IsNone())
		{
			UE_LOG(LogGloam, Warning, TEXT("Puppet of %s: no joint %s for %s"), *GetNameSafe(Figure), *Joint.ToString(),
				*MeshName.ToString());
		}
		return nullptr;
	}

	UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(Figure);
	Piece->SetMobility(EComponentMobility::Movable);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->SetGenerateOverlapEvents(false);
	Piece->SetCanEverAffectNavigation(false);
	Piece->SetupAttachment(Node);
	Piece->RegisterComponent();
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Piece, MeshName); }

	// Put together by hand: a transform with a negative scale does not multiply cleanly.
	const FVector Mirror(1.f, bMirrorY ? -1.f : 1.f, 1.f);
	const FVector Where = At.GetRotation().RotateVector(Piece->GetRelativeLocation() * Mirror * At.GetScale3D()) + At.GetLocation();
	Piece->SetRelativeScale3D(Piece->GetRelativeScale3D() * Mirror * At.GetScale3D());
	Piece->SetRelativeLocationAndRotation(Where, At.GetRotation() * Piece->GetRelativeRotation().Quaternion());

	FGloamPuppetPart& Entry = Parts.AddDefaulted_GetRef();
	Entry.Mesh = Piece;
	Entry.Joint = Joint;
	Entry.JointIndex = Index;
	Entry.Home = Piece->GetRelativeTransform();
	Entry.bBreathes = Joints[Index].Role == GloamPuppetLocal::Body;
	bLegsMeasured = false;
	if (GlowAmount > 0.f)
	{
		SkinPart(Entry, false);                     // whoever adds a part may paint it next, and only that one
		PaintSkins();
	}
	return Piece;
}

void UGloamPuppet::AddSpring(FName Joint, const FVector& TipLocal, float Stiffness, float Damping, float Wag)
{
	const int32 Index = IndexOf(Joint);
	if (Index == INDEX_NONE) { return; }
	FGloamPuppetJoint& Entry = Joints[Index];
	Entry.Role = GloamPuppetLocal::Follow;
	Entry.TipLocal = TipLocal;
	Entry.Stiffness = Stiffness;
	Entry.Damping = Damping;
	Entry.Wag = Wag;
}

void UGloamPuppet::SwapPart(FName Joint, FName MeshName)
{
	for (int32 i = Parts.Num() - 1; i >= 0; --i)
	{
		if (Parts[i].Joint != Joint) { continue; }
		const UStaticMeshComponent* Gone = Parts[i].Mesh;
		Dyes.RemoveAll([Gone](const FGloamPuppetSkin& Row) { return Gone && Row.Wearer.Get() == Gone; });
		if (Parts[i].Mesh) { Parts[i].Mesh->DestroyComponent(); }
		Parts.RemoveAt(i);
	}
	if (!MeshName.IsNone()) { AddPart(Joint, MeshName); }
}

void UGloamPuppet::LoseLeg(int32 Number)
{
	const FName HipName(*FString::Printf(TEXT("Leg%d"), Number));
	const int32 Index = IndexOf(HipName);
	if (Index == INDEX_NONE || Joints[Index].bLost) { return; }
	Joints[Index].bLost = true;
	Joints[Index].Knee = INDEX_NONE;
	SwapPart(FName(*FString::Printf(TEXT("Knee%d"), Number)), NAME_None);
	SwapPart(HipName, NAME_None);
	bLegsMeasured = false;
}

// ---------------------------------------------------------------- Colour

void UGloamPuppet::SkinPart(FGloamPuppetPart& Part, bool bShare)
{
	// While it is glass the real materials are put away; the colours must not be read from the veil.
	if (Part.bSkinned || bGlass || !Part.Mesh || !Part.Mesh->GetStaticMesh()) { return; }
	Part.bSkinned = true;
	for (int32 Slot = 0; Slot < Part.Mesh->GetNumMaterials(); ++Slot)
	{
		UMaterialInterface* Cloth = Part.Mesh->GetMaterial(Slot);
		if (!Cloth) { continue; }
		GloamFast::Note(GloamFast::ECount::SkinAsked);
		// A part that somebody has painted already keeps its own.
		const bool bCommon = bShare && GloamFast::Skins() && !Cloth->IsA<UMaterialInstanceDynamic>();
		if (bCommon)
		{
			if (const FGloamPuppetSkin* Same = Dyes.FindByPredicate([Cloth](const FGloamPuppetSkin& Row) { return Row.Cloth.Get() == Cloth; }))
			{
				Part.Mesh->SetMaterial(Slot, Same->Skin);
				GloamFast::Note(GloamFast::ECount::SkinSpared);
				continue;
			}
		}
		UMaterialInstanceDynamic* Skin = bCommon ? UMaterialInstanceDynamic::Create(Cloth, this) : Part.Mesh->CreateDynamicMaterialInstance(Slot);
		if (!Skin) { continue; }
		if (bCommon) { Part.Mesh->SetMaterial(Slot, Skin); }

		const UMaterialInterface* Source = Skin;
		FLinearColor Tint(0.5f, 0.5f, 0.5f);
		float Glow = 0.f;
		float Unused = 0.f;
		if (!Source->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Tint")), Tint))
		{
			Source->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), Tint);
		}
		if (!Source->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Glow")), Glow))
		{
			// A see-through stand-in shows its colour as light. Zero would switch it off at the first flash.
			const EBlendMode Blend = Skin->GetBlendMode();
			Glow = Blend == BLEND_Opaque || Blend == BLEND_Masked ? 0.f : 1.f;
		}
		FGloamPuppetSkin& Dye = Dyes.AddDefaulted_GetRef();
		Dye.Skin = Skin;
		Dye.Cloth = bCommon ? Cloth : nullptr;
		Dye.Wearer = bCommon ? nullptr : Part.Mesh.Get();
		Dye.Tint = Tint;
		Dye.Glow = Glow;
		Dye.bCanFlash = Source->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Flash")), Unused);
	}
}

void UGloamPuppet::PaintSkins()
{
	const float Bright = FMath::Clamp(FlashLeft / GloamPuppetLocal::FlashSeconds, 0.f, 1.f);
	// The colour of an elite sits on its edges. As plain light it drowned the figure, which then looked like a toy.
	const float Share = FMath::Clamp(GlowAmount, 0.f, 1.f) * 0.4f;
	static const FName FlashName(TEXT("Flash"));
	static const FMaterialParameterInfo RimName(TEXT("Rim"));
	for (const FGloamPuppetSkin& Dye : Dyes)
	{
		if (!Dye.Skin) { continue; }
		FLinearColor Tint = FMath::Lerp(Dye.Tint, GlowColour, Share);
		float Glow = Dye.Glow + GlowAmount * 0.08f;
		float Rim = 0.f;
		if (Dye.Skin->Parent && Dye.Skin->Parent->GetScalarParameterValue(RimName, Rim)) { Dye.Skin->SetScalarParameterValue(RimName.Name, FMath::Max(Rim, GlowAmount * 0.8f)); }
		if (Dye.bCanFlash) { Dye.Skin->SetScalarParameterValue(FlashName, Bright); }
		else
		{
			Tint = FMath::Lerp(Tint, GloamPuppetLocal::FlashColour, Bright * 0.85f);
			Glow += Bright * 1.5f;
		}
		UGloamAssets::Paint(Dye.Skin, Tint, Glow);
	}
}

void UGloamPuppet::Flash()
{
	if (bGlass || bCollapsing) { return; }
	for (FGloamPuppetPart& Part : Parts) { SkinPart(Part); }
	FlashLeft = GloamPuppetLocal::FlashSeconds * GloamImpact::BodyFlash();
	PaintSkins();
}

void UGloamPuppet::SetGlow(const FLinearColor& Colour, float Amount)
{
	GlowColour = Colour;
	GlowAmount = FMath::Max(Amount, 0.f);
	if (GlowAmount > 0.f)
	{
		for (FGloamPuppetPart& Part : Parts) { SkinPart(Part); }
	}
	PaintSkins();
}

void UGloamPuppet::SetGlass(bool bOn)
{
	if (bGlass == bOn) { return; }
	bGlass = bOn;
	if (bOn)
	{
		if (GlassSkins.Num() == 0)
		{
			UGloamAssets* Assets = UGloamAssets::Get(this);
			UMaterialInterface* Veil = Assets ? Assets->Material(EGloamMat::Veil) : nullptr;
			UMaterialInstanceDynamic* Skin = Veil ? UMaterialInstanceDynamic::Create(Veil, this) : nullptr;
			if (Skin) { UGloamAssets::Paint(Skin, FLinearColor(0.35f, 0.5f, 0.62f, 0.09f), 0.12f); }
			GlassSkins.Add(Skin);
		}
		for (FGloamPuppetPart& Part : Parts)
		{
			if (!Part.Mesh) { continue; }
			Part.Mesh->SetCastShadow(false);
			if (!GlassSkins[0])
			{
				Part.Mesh->SetVisibility(false);        // no veil to wear: simply gone
				continue;
			}
			// A translucent veil cannot render on the Nanite path. Use the imported
			// fallback only for the duration of the monster's glass state.
			Part.Mesh->SetForceDisableNanite(true);
			Part.Clothes.Reset();
			for (int32 Slot = 0; Slot < Part.Mesh->GetNumMaterials(); ++Slot)
			{
				Part.Clothes.Add(Part.Mesh->GetMaterial(Slot));
				Part.Mesh->SetMaterial(Slot, GlassSkins[0]);
			}
		}
		return;
	}
	for (FGloamPuppetPart& Part : Parts)
	{
		if (!Part.Mesh) { continue; }
		Part.Mesh->SetCastShadow(true);
		Part.Mesh->SetVisibility(true);
		for (int32 Slot = 0; Slot < Part.Clothes.Num(); ++Slot) { Part.Mesh->SetMaterial(Slot, Part.Clothes[Slot]); }
		Part.Mesh->SetForceDisableNanite(false);
		Part.Clothes.Reset();
	}
	if (GlowAmount > 0.f) { SetGlow(GlowColour, GlowAmount); }
}

void UGloamPuppet::SetShown(bool bOn)
{
	for (FGloamPuppetPart& Part : Parts)
	{
		if (Part.Mesh) { Part.Mesh->SetVisibility(bOn); }
	}
}

// ---------------------------------------------------------------- Poses

void UGloamPuppet::Play(EGloamPose Pose, float Seconds)
{
	if (bCollapsing) { Reassemble(); }
	if (Pose == EGloamPose::Fall && PoseNow != EGloamPose::Fall && !bTipped)
	{
		StandRotation = GetRelativeRotation().Quaternion();
		bTipped = true;
	}
	PoseNow = Pose;
	PoseTime = 0.f;
	PoseSeconds = FMath::Max(Seconds, 0.05f);
}

void UGloamPuppet::SetLook(const FVector& WorldPoint)
{
	LookPoint = WorldPoint;
	bLooking = true;
}

void UGloamPuppet::SetLift(float Height) { LiftGoal = Height; }
void UGloamPuppet::SetTurn(const FRotator& Extra) { TurnGoal = Extra.Quaternion(); }

void UGloamPuppet::Flinch(const FVector& WorldDirection, float Strength)
{
	using namespace GloamPuppetLocal;
	const FVector Way = GetComponentTransform().InverseTransformVectorNoScale(WorldDirection.GetSafeNormal2D());
	const float S = FMath::Clamp(Strength, 0.f, 1.f);
	const float Ahead = static_cast<float>(Way.X);
	const float Aside = static_cast<float>(Way.Y);
	MixSpeed[BodyPitch] -= Ahead * 170.f * S;
	MixSpeed[BodyRoll] += Aside * 170.f * S;
	MixSpeed[BodyPush] += Ahead * 110.f * S;
	MixSpeed[BodyYaw] += Aside * 120.f * S;
	MixSpeed[HeadPitch] += Ahead * 230.f * S;       // the head stays behind for a moment
	MixSpeed[Open] += 5.f * S;
}

void UGloamPuppet::SeatOnFeet()
{
	const ACharacter* Walker = Cast<ACharacter>(GetOwner());
	const UCapsuleComponent* Capsule = Walker ? Walker->GetCapsuleComponent() : nullptr;
	if (!Capsule || GetAttachParent() != Capsule) { return; }
	const FVector Now = GetRelativeLocation();
	const float Feet = LiftNow - Capsule->GetUnscaledCapsuleHalfHeight();
	if (!FMath::IsNearlyEqual(static_cast<float>(Now.Z), Feet, 0.05f)) { SetRelativeLocation(FVector(Now.X, Now.Y, Feet)); }
}

bool UGloamPuppet::IsCalm(float Speed, float Yaw) const
{
	if (PoseNow != EGloamPose::None || bTipped || bRestless || GaitKind == EGloamGait::Float || FlapBoost != 0.f || Speed > 5.f || GaitAmount > 0.02f
		|| FMath::Abs(FMath::FindDeltaAngleDegrees(LastYaw, Yaw)) > 0.2f || LiftNow != LiftGoal || FMath::Abs(SagNow - SagGoal) > 0.5f
		|| !TurnNow.Equals(TurnGoal, 0.002))
	{
		return false;
	}
	for (int32 i = 0; i < GloamPuppetLocal::ChannelCount; ++i)
	{
		if (FMath::Abs(MixSpeed[i]) > 3.f) { return false; }        // still swinging after a blow, or the head follows somebody
	}
	for (const FGloamPuppetJoint& Joint : Joints)
	{
		if (Joint.StepTime >= 0.f) { return false; }                // a foot is in the air
	}
	return true;
}

void UGloamPuppet::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick)
{
	Super::TickComponent(DeltaTime, TickType, ThisTick);
	const AActor* Figure = GetOwner();
	if (!Figure || Joints.Num() == 0) { return; }

	const float Passed = FMath::Min(DeltaTime, 0.1f);
	if (Passed <= 0.f) { return; }
	Clock += Passed;
	if (FlashLeft > 0.f)
	{
		FlashLeft = FMath::Max(FlashLeft - Passed, 0.f);
		PaintSkins();
	}
	if (bCollapsing)
	{
		Waited = 0.f;
		TickCollapse(Passed);
		return;
	}
	Waited += Passed;
	GloamFast::Note(GloamFast::ECount::PoseAsked);
	// Breath moves a chest by less than a dot of the screen in a frame. The capsule still carries the body, so nothing stays behind.
	if (GloamFast::Breath() && Waited < 0.08f && (GFrameCounter + GetUniqueID()) % GloamFast::BreathEvery != 0
		&& IsCalm(static_cast<float>(Figure->GetVelocity().Size2D()), static_cast<float>(Figure->GetActorRotation().Yaw)))
	{
		GloamFast::Note(GloamFast::ECount::PoseSpared);
		return;
	}
	const float Step = FMath::Min(Waited, 0.1f);
	Waited = 0.f;
	LiftNow = FMath::Abs(LiftGoal - LiftNow) < 0.5f ? LiftGoal : FMath::FInterpTo(LiftNow, LiftGoal, Step, 26.f);
	SagNow = FMath::FInterpTo(SagNow, SagGoal, Step, 6.f);
	SeatOnFeet();

	PoseTime += Step;
	const FVector Velocity = Figure->GetVelocity();
	const float Speed = static_cast<float>(Velocity.Size2D());
	GaitPhase = FMath::Fmod(GaitPhase + Speed * Step / Stride * UE_TWO_PI, UE_TWO_PI * 64.f);
	GaitAmount = FMath::FInterpTo(GaitAmount, FMath::Clamp(Speed / TopSpeed, 0.f, 1.f), Step, 9.f);

	// Lean into speed, further while speeding up, and back while braking.
	const float Forward = static_cast<float>(Velocity | Figure->GetActorForwardVector());
	const float Gain = FMath::Clamp((Speed - LastSpeed) / (Step * TopSpeed * 5.f), -1.f, 1.f);
	Lean = FMath::FInterpTo(Lean, (FMath::Clamp(Forward / TopSpeed, -1.f, 1.f) * -7.f - Gain * 6.f) * Style.LeanShare, Step, 7.f);
	LastSpeed = Speed;

	// Bank into turns, like anything that runs.
	const float Yaw = static_cast<float>(Figure->GetActorRotation().Yaw);
	const float TurnRate = FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / Step;
	LastYaw = Yaw;
	Bank = FMath::FInterpTo(Bank, FMath::Clamp(TurnRate * 0.045f, -13.f, 13.f) * (0.25f + 0.75f * GaitAmount) * Style.LeanShare, Step, 7.f);
	TurnNow = FQuat::Slerp(TurnNow, TurnGoal, 1.f - FMath::Exp(-Step * 18.f)).GetNormalized();

	SolvePose(Step);
	const bool bSeen = Figure->WasRecentlyRendered(GloamPuppetLocal::SeenSeconds);
	if (bSeen)
	{
		if (!bWasSeen)
		{
			// Whatever hung or stood before was left far behind.
			for (FGloamPuppetJoint& Joint : Joints) { Joint.bTipSet = Joint.bFootSet = false; }
		}
		if (!bLegsMeasured) { MeasureLegs(); }
		if (bHasKnees) { StepFeet(Step, Velocity); }
		ApplyPose(Step);
	}
	bWasSeen = bSeen;
}

void UGloamPuppet::SolvePose(float DeltaTime)
{
	using namespace GloamPuppetLocal;
	static_assert(ChannelCount <= ChannelRoom, "Give UGloamPuppet::Mix more room");

	float Goal[ChannelCount] = {};
	const float T = FMath::Clamp(PoseTime / PoseSeconds, 0.f, 1.f);
	const bool bLowBody = GaitKind == EGloamGait::Crawl || GaitKind == EGloamGait::Hop;
	// Each pose pulls on springs. Damping below 1 swings past the goal and back, which reads as weight.
	float Pull = 13.f;
	float Damp = 0.62f;

	switch (PoseNow)
	{
	case EGloamPose::Windup:
	{
		// Gather fast, then creep back and tremble: the eye sees the blow coming.
		const float E = Smooth(FMath::Min(T * 2.2f, 1.f)) * 0.82f + 0.18f * T;
		const float Shiver = T > 0.65f ? FMath::Sin(Clock * 46.f) * (T - 0.65f) * 3.f : 0.f;
		Goal[BodyPitch] = (bLowBody ? 17.f : 12.f) * E + Shiver;
		Goal[BodyYaw] = 20.f * E;
		Goal[BodyLift] = (bLowBody ? -11.f : -7.f) * E;
		Goal[BodyPush] = -13.f * E;
		Goal[HeadPitch] = -5.f * E;
		Goal[ArmRight] = 158.f * E + Shiver * 2.f;
		Goal[ArmLeft] = 108.f * E;
		Goal[ArmOut] = 14.f * E;
		Goal[WingOut] = 40.f * E;
		Goal[LegTuck] = -10.f * E;
		Goal[Open] = E;
		Pull = 17.f;
		Damp = 0.85f;
		if (PoseTime > PoseSeconds + 0.3f) { PoseNow = EGloamPose::None; }
		break;
	}
	case EGloamPose::Strike:
	{
		const float Snap = FMath::Min(T / 0.3f, 1.f);
		const float Ease = 1.f - Smooth(FMath::Clamp((T - 0.45f) / 0.55f, 0.f, 1.f));
		Goal[BodyPitch] = -20.f * Snap * Ease;
		Goal[BodyYaw] = -24.f * Snap * Ease;
		Goal[BodyLift] = -6.f * Snap * Ease;
		Goal[BodyPush] = 19.f * Snap * Ease;
		Goal[HeadPitch] = 5.f * Snap * Ease;
		Goal[ArmRight] = FMath::Lerp(158.f, 22.f, Snap) * Ease;
		Goal[ArmLeft] = FMath::Lerp(108.f, 14.f, Snap) * Ease;
		Goal[WingOut] = -16.f * Snap * Ease;
		Goal[LegTuck] = 14.f * Snap * Ease;
		Goal[Open] = T < 0.15f ? 1.f : -0.1f;
		Pull = 34.f;
		Damp = 0.5f;
		if (T >= 1.f) { PoseNow = EGloamPose::None; }
		break;
	}
	case EGloamPose::Cast:
	{
		const float E = T < 0.3f ? Smooth(T / 0.3f) : 1.f - Smooth((T - 0.3f) / 0.7f);
		Goal[BodyPitch] = -6.f * E;
		Goal[BodyYaw] = -10.f * E;
		Goal[BodyPush] = 6.f * E;
		Goal[ArmRight] = 95.f * E;
		Goal[ArmLeft] = 60.f * E;
		Goal[WingOut] = 24.f * E;
		Goal[Open] = E;
		Pull = 25.f;
		Damp = 0.55f;
		if (T >= 1.f) { PoseNow = EGloamPose::None; }
		break;
	}
	case EGloamPose::Dodge:
	{
		const float E = T < 0.15f ? T / 0.15f : 1.f - Smooth((T - 0.15f) / 0.85f);
		Goal[BodyPitch] = -36.f * E;
		Goal[BodyLift] = -20.f * E;
		Goal[HeadPitch] = 18.f * E;
		Goal[ArmLeft] = Goal[ArmRight] = -55.f * E;
		Goal[LegTuck] = -28.f * E;
		Pull = 30.f;
		Damp = 0.7f;
		if (T >= 1.f) { PoseNow = EGloamPose::None; }
		break;
	}
	case EGloamPose::Stagger:
	{
		// Thrown back, knees giving, then swaying on its feet until it finds itself again.
		const float Hit = 1.f - Smooth(FMath::Clamp(T / 0.35f, 0.f, 1.f));
		const float Daze = (1.f - T * T) * (1.f - Hit);
		Goal[BodyPitch] = 27.f * Hit - 9.f * Daze;
		Goal[BodyRoll] = FMath::Sin(Clock * 5.2f) * 9.f * Daze;
		Goal[BodyYaw] = FMath::Sin(Clock * 3.7f + 1.f) * 8.f * Daze;
		Goal[BodyLift] = -9.f * Hit - 13.f * Daze;
		Goal[BodyPush] = -14.f * Hit;
		Goal[HeadPitch] = 24.f * Hit - 20.f * Daze;
		Goal[ArmLeft] = -20.f * Hit + 12.f * Daze;
		Goal[ArmRight] = -34.f * Hit + 6.f * Daze;
		Goal[ArmOut] = 34.f * Hit + 14.f * Daze;
		Goal[WingOut] = 34.f * Hit - 12.f * Daze;
		Goal[Open] = 0.8f * Hit + 0.45f * Daze;
		Pull = Hit > 0.2f ? 24.f : 11.f;
		Damp = 0.45f;
		if (T >= 1.f) { PoseNow = EGloamPose::None; }
		break;
	}
	case EGloamPose::Fall:
		Goal[Topple] = 82.f * T * T;
		Goal[ArmLeft] = Goal[ArmRight] = 40.f * T;
		Goal[ArmOut] = 45.f * T;
		Pull = 26.f;
		Damp = 1.f;
		break;                                      // stays down until another pose is played
	default:
		break;
	}

	// Author per-species tells on the live joints, before their spring solve.
	// Leave non-foes (companions and scenery), stagger and death untouched.
	if (PoseNow == EGloamPose::Windup || PoseNow == EGloamPose::Strike || PoseNow == EGloamPose::Cast)
	{
		if (const AGloamFoe* Foe = Cast<AGloamFoe>(GetOwner()); Foe && Foe->GetKind() < EGloamFoeKind::Count)
		{
			const auto Phase = PoseNow == EGloamPose::Windup ? GloamFoeMotion::ETime::Windup
				: PoseNow == EGloamPose::Strike ? GloamFoeMotion::ETime::Strike : GloamFoeMotion::ETime::Cast;
			const auto& Key = GloamFoeMotion::Keys[GloamIndex(Foe->GetKind())];
			const auto Stroke = GloamFoeMotion::Sample(Key, Phase, T);
			Goal[BodyPitch] += Stroke.Pitch;
			Goal[BodyYaw] += Stroke.Yaw;
			Goal[BodyRoll] += Stroke.Roll;
			// Keep low creatures above the floor when a heavy rear compresses their stance.
			Goal[BodyLift] += bLowBody ? FMath::Max(-4.f, Stroke.Height) : Stroke.Height;
			Goal[BodyPush] += Stroke.Reach;
			Goal[HeadPitch] += Stroke.Head;
			Goal[ArmLeft] += Stroke.Left;
			Goal[ArmRight] += Stroke.Right;
			Goal[ArmOut] += Stroke.Spread;
			Goal[WingOut] += Stroke.Wing;
			Goal[LegTuck] += Stroke.Tuck;
			Goal[Open] = FMath::Clamp(Goal[Open] + Stroke.Jaw, -0.10f, 1.20f);
		}
	}

	Goal[BodyPitch] *= Style.Bend;
	Goal[BodyLift] *= Style.Bend;
	Goal[BodyPush] *= Style.Bend;
	Goal[BodyRoll] *= Style.Bend;
	Goal[BodyYaw] *= Style.Twist;
	Goal[ArmRight] *= Style.ArmRaise;
	Goal[ArmLeft] *= Style.ArmRaise;

	if (bLooking && PoseNow != EGloamPose::Stagger && PoseNow != EGloamPose::Fall)
	{
		const int32 HeadAt = Joints.IndexOfByPredicate([](const FGloamPuppetJoint& Entry) { return Entry.Role == Head; });
		if (HeadAt != INDEX_NONE)
		{
			const FTransform& Here = GetComponentTransform();
			const FVector To = Here.InverseTransformPosition(LookPoint) - Joints[HeadAt].Pose.GetLocation();
			const float Yaw = FMath::RadiansToDegrees(static_cast<float>(FMath::Atan2(To.Y, To.X)));
			const float Pitch = FMath::RadiansToDegrees(static_cast<float>(FMath::Atan2(To.Z, FMath::Max(To.Size2D(), 1.0))));
			if (FMath::Abs(Yaw) < 130.f)            // nothing looks straight behind itself
			{
				Goal[LookYaw] = FMath::Clamp(Yaw, -Style.HeadYaw, Style.HeadYaw);
				Goal[LookPitch] = FMath::Clamp(Pitch, -Style.HeadPitch, Style.HeadPitch);
			}
		}
	}

	const int32 Slices = FMath::Clamp(FMath::CeilToInt32(DeltaTime * Pull * 2.f), 1, 8);
	const float Slice = DeltaTime / Slices;
	for (int32 i = 0; i < ChannelCount; ++i)
	{
		const bool bLookPart = i == LookYaw || i == LookPitch;
		const float Rate = bLookPart ? 9.f : Pull;
		const float Slow = bLookPart ? 0.8f : Damp;
		for (int32 k = 0; k < Slices; ++k)
		{
			MixSpeed[i] += (Rate * Rate * (Goal[i] - Mix[i]) - 2.f * Slow * Rate * MixSpeed[i]) * Slice;
			Mix[i] += MixSpeed[i] * Slice;
		}
	}
}

// ---------------------------------------------------------------- Legs with knees

void UGloamPuppet::MeasureLegs()
{
	using namespace GloamPuppetLocal;
	bLegsMeasured = true;
	bHasKnees = false;
	TArray<FTransform, TInlineAllocator<48>> Rests;
	for (const FGloamPuppetJoint& Joint : Joints)
	{
		const FTransform Local(Joint.Rest, Joint.Offset);
		Rests.Add(Joint.Parent == INDEX_NONE ? Local : Local * Rests[Joint.Parent]);
	}
	for (int32 i = 0; i < Joints.Num(); ++i)
	{
		FGloamPuppetJoint& Hip = Joints[i];
		Hip.Pose = Rests[i];
		Hip.Knee = Hip.Ankle = INDEX_NONE;
		if ((Hip.Role != Leg && Hip.Role != ManyLeg) || Hip.bLost) { continue; }
		const int32 Below = Joints.IndexOfByPredicate([i](const FGloamPuppetJoint& Entry) { return Entry.Parent == i && Entry.Role == Knee; });
		if (Below == INDEX_NONE) { continue; }
		const int32 Sole = Joints.IndexOfByPredicate([Below](const FGloamPuppetJoint& Entry) { return Entry.Parent == Below && Entry.Role == Ankle; });

		float Lower = 0.f;
		if (Sole != INDEX_NONE) { Lower = static_cast<float>(Joints[Sole].Offset.Size()); }
		else
		{
			for (const FGloamPuppetPart& Part : Parts)
			{
				const UStaticMesh* Shape = Part.JointIndex == Below && Part.Mesh ? Part.Mesh->GetStaticMesh() : nullptr;
				if (!Shape) { continue; }
				const FBox Box = Shape->GetBoundingBox();
				const FVector End = Part.Home.TransformPosition(FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z));
				Lower = FMath::Max(Lower, static_cast<float>(-End.Z));
			}
		}
		const float Upper = static_cast<float>(Joints[Below].Offset.Size());
		if (Upper < 4.f || Lower < 4.f) { continue; }

		const FVector HipAt = Rests[i].GetLocation();
		const FVector KneeAt = Rests[Below].GetLocation();
		const FVector FootAt = Sole != INDEX_NONE ? Rests[Sole].GetLocation()
			: Rests[Below].TransformPosition(FVector(0.0, 0.0, -Lower));
		Hip.Knee = Below;
		Hip.Ankle = Sole;
		Hip.Upper = Upper;
		Hip.Lower = Lower;
		Hip.HipRest = Rests[i].GetRotation();
		Hip.KneeRest = Rests[Below].GetRotation();
		Hip.AnkleRest = Sole != INDEX_NONE ? Rests[Sole].GetRotation() : FQuat::Identity;
		Hip.UpperRest = (KneeAt - HipAt).GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
		Hip.LowerRest = (FootAt - KneeAt).GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
		Hip.HomeFoot = FootAt;
		if (Sole == INDEX_NONE && FMath::Abs(FootAt.Z) < 24.0) { Hip.HomeFoot.Z = 0.0; }   // small errors in the drawing
		const FVector Line = (FootAt - HipAt).GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
		const FVector Off = (KneeAt - HipAt) - Line * ((KneeAt - HipAt) | Line);
		Hip.Pole = Off.Size() > 1.0 ? Off.GetSafeNormal() : FVector::ForwardVector;
		Hip.bFootSet = false;
		bHasKnees = true;
	}
}

void UGloamPuppet::StepFeet(float DeltaTime, const FVector& Velocity)
{
	using namespace GloamPuppetLocal;
	const FTransform Here = GetComponentTransform();
	FTransform Ground = Here;
	const float Tall = static_cast<float>(FMath::Abs(Here.GetScale3D().Z));
	Ground.AddToTranslation(FVector(0.0, 0.0, -LiftNow * Tall));
	const bool bInAir = FMath::Abs(LiftNow) > 4.f || GaitKind == EGloamGait::Float || bTipped;

	const FVector Flat(Velocity.X, Velocity.Y, 0.0);
	const float Speed = static_cast<float>(Flat.Size());
	const FVector Way = Flat.GetSafeNormal();
	const float Scale = Tall;
	const bool bMoving = Speed > 14.f;
	// Half of the ground one foot covers while it carries weight. Short steps when slow.
	const float Reach = Stride * 0.25f * (0.45f + 0.55f * GaitAmount) * Scale;
	const float StepLength = bMoving ? FMath::Clamp(Reach * 1.75f / Speed, 0.075f, 0.3f) : 0.2f;

	auto GroupOf = [](const FGloamPuppetJoint& Joint) { return Joint.Side != 0.f ? (Joint.Side > 0.f ? 0 : 1) : Joint.Number % 2; };
	int32 Raised[2] = {};
	for (const FGloamPuppetJoint& Joint : Joints)
	{
		if (Joint.Knee != INDEX_NONE && Joint.StepTime >= 0.f) { ++Raised[GroupOf(Joint)]; }
	}

	float Lift = 0.f;
	float Roll = 0.f;
	int32 Legs = 0;
	for (FGloamPuppetJoint& Joint : Joints)
	{
		if (Joint.Knee == INDEX_NONE) { continue; }
		++Legs;
		const FVector Home = Ground.TransformPosition(Joint.HomeFoot);
		if (bInAir)
		{
			// Legs trail in a leap, drawn up to the belly.
			const FVector Tucked = Joint.HomeFoot + FVector(-0.18f * Joint.Upper, 0.f, 0.35f * (Joint.Upper + Joint.Lower));
			const FVector Goal = Here.TransformPosition(Tucked);
			Joint.Foot = Joint.bFootSet ? FMath::VInterpTo(Joint.Foot, Goal, DeltaTime, 16.f) : Goal;
			if (FVector::DistSquared(Joint.Foot, Goal) > FMath::Square(Joint.Upper + Joint.Lower)) { Joint.Foot = Goal; }
			Joint.bFootSet = true;
			Joint.StepTime = -1.f;
			continue;
		}
		if (!Joint.bFootSet || FVector::DistSquared2D(Joint.Foot, Home) > FMath::Square(Reach * 4.f + 120.f))
		{
			Joint.Foot = Home;
			Joint.bFootSet = true;
			Joint.StepTime = -1.f;
			continue;
		}

		const int32 Group = GroupOf(Joint);
		if (Joint.StepTime < 0.f)
		{
			FVector Off = Joint.Foot - Home;
			Off.Z = 0.0;
			const float Behind = static_cast<float>(Off.Size());
			const float Limit = bMoving ? Reach : FMath::Max(7.f, Joint.Upper * 0.2f) * Scale;
			// A foot just set down ahead of the body is not late, however far away it is.
			const bool bTrails = !bMoving || (Off | Way) < Reach * 0.2f;
			const bool bGo = bTrails && Behind > Limit * (Raised[Group] > 0 ? 0.35f : 1.f) && Raised[1 - Group] == 0;
			if (bGo || Behind > Limit * 1.9f)
			{
				Joint.StepFrom = Joint.Foot;
				Joint.StepTime = 0.f;
				Joint.StepSeconds = StepLength;
				++Raised[Group];
			}
			else { Joint.Foot.Z = Home.Z; }
		}
		if (Joint.StepTime >= 0.f)
		{
			Joint.StepTime += DeltaTime;
			const float T = FMath::Min(Joint.StepTime / Joint.StepSeconds, 1.f);
			const FVector Goal = Home + Flat * (Joint.StepSeconds * (1.f - T)) + Way * (bMoving ? Reach : 0.f);
			Joint.Foot = FMath::Lerp(Joint.StepFrom, Goal, static_cast<double>(Smooth(T)));
			const float High = FMath::Sin(T * UE_PI);
			Joint.Foot.Z = Home.Z + High * Style.StepHeight * (0.5f + 0.5f * GaitAmount) * Scale;
			Lift += High;
			Roll += High * (Joint.HomeFoot.Y < 0.0 ? 1.f : -1.f);     // the body sinks towards the raised side
			if (T >= 1.f)
			{
				Joint.StepTime = -1.f;
				FootLanded(Joint);
			}
		}
		if (Joint.Side != 0.f && Reach > 1.f)
		{
			const double Ahead = Ground.InverseTransformPosition(Joint.Foot).X - Joint.HomeFoot.X;
			ArmSwing[Joint.Side > 0.f ? 0 : 1] = FMath::Clamp(static_cast<float>(Ahead) * Scale / Reach, -1.2f, 1.2f);
		}
	}
	const float Share = Legs > 0 ? 2.f / Legs : 0.f;
	FootLift = FMath::FInterpTo(FootLift, FMath::Min(Lift * Share, 1.f), DeltaTime, 18.f);
	FootRoll = FMath::FInterpTo(FootRoll, FMath::Clamp(Roll * Share, -1.f, 1.f), DeltaTime, 14.f);
}

void UGloamPuppet::FootLanded(const FGloamPuppetJoint& Joint)
{
	if (Style.FootWeight <= 0.f) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	Fx->Footstep(Joint.Foot, Mode ? Mode->SurfaceAt(Joint.Foot) : EGloamSurface::Stone, Style.FootWeight);
	if (Style.FootWeight > 0.45f)
	{
		Fx->Motes(EGloamMote::Dust, Joint.Foot + FVector(0.0, 0.0, 6.0), FVector::UpVector, FMath::RoundToInt32(Style.FootWeight * 9.f),
			90.f, 0.95f, 0.8f + Style.FootWeight);
	}
}

void UGloamPuppet::BendLeg(int32 Index, FQuat& OutHip, FQuat& OutKnee) const
{
	const FGloamPuppetJoint& Hip = Joints[Index];
	const FTransform Above = Hip.Parent == INDEX_NONE ? FTransform::Identity : Joints[Hip.Parent].Pose;
	const FVector From = Above.TransformPosition(Hip.Offset);
	const FVector To = GetComponentTransform().InverseTransformPosition(Hip.Foot) - From;
	const double Upper = Hip.Upper;
	const double Lower = Hip.Lower;
	const FVector Line = To.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
	const double Far = FMath::Clamp(To.Size(), FMath::Abs(Upper - Lower) + 1.0, (Upper + Lower) * 0.996);

	const double Along = (Upper * Upper + Far * Far - Lower * Lower) / (2.0 * Far);
	const double High = FMath::Sqrt(FMath::Max(Upper * Upper - Along * Along, 0.0));
	const FVector Side = (Hip.Pole - Line * (Hip.Pole | Line)).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector KneeAt = Line * Along + Side * High;
	const FVector FootAt = Line * Far;
	OutHip = FQuat::FindBetweenNormals(Hip.UpperRest, KneeAt.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector)) * Hip.HipRest;
	OutKnee = FQuat::FindBetweenNormals(Hip.LowerRest, (FootAt - KneeAt).GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector)) * Hip.KneeRest;
}

// ---------------------------------------------------------------- Things that follow

FQuat UGloamPuppet::FollowTip(FGloamPuppetJoint& Joint, const FTransform& Above, const FQuat& Turned, float DeltaTime)
{
	const FTransform& Here = GetComponentTransform();
	const double Length = Joint.TipLocal.Size();
	if (Length < 1.0) { return Turned; }
	const double WorldLength = Length * FMath::Abs(Here.GetScale3D().Z);
	const FVector Rest = Turned.RotateVector(Joint.TipLocal) / Length;
	const FVector Root = Here.TransformPosition(Above.TransformPosition(Joint.Offset));
	const FVector Goal = Root + Here.TransformVectorNoScale(Rest) * WorldLength;
	if (!Joint.bTipSet || FVector::DistSquared(Joint.Tip, Goal) > FMath::Square(WorldLength * 3.0 + 200.0))
	{
		Joint.Tip = Goal;
		Joint.TipSpeed = FVector::ZeroVector;
		Joint.bTipSet = true;
		return Turned;
	}
	const int32 Slices = DeltaTime > 0.022f ? FMath::Min(FMath::CeilToInt32(DeltaTime / 0.018f), 6) : 1;
	const double Slice = DeltaTime / Slices;
	for (int32 i = 0; i < Slices; ++i)
	{
		Joint.TipSpeed += ((Goal - Joint.Tip) * Joint.Stiffness - Joint.TipSpeed * Joint.Damping) * Slice;
		Joint.Tip += Joint.TipSpeed * Slice;
	}
	FVector Way = Here.InverseTransformVectorNoScale(Joint.Tip - Root).GetSafeNormal(UE_SMALL_NUMBER, Rest);
	constexpr double MostTurn = 1.15;                // radians; further than this looks broken
	const double Angle = FMath::Acos(FMath::Clamp(Way | Rest, -1.0, 1.0));
	FQuat Bend = FQuat::FindBetweenNormals(Rest, Way);
	if (Angle > MostTurn)
	{
		Bend = FQuat::Slerp(FQuat::Identity, Bend, MostTurn / Angle);
		Way = Bend.RotateVector(Rest);
	}
	Joint.Tip = Root + Here.TransformVectorNoScale(Way) * WorldLength;
	return Bend * Turned;
}

// ---------------------------------------------------------------- Putting it all on the joints

void UGloamPuppet::ApplyPose(float DeltaTime)
{
	using namespace GloamPuppetLocal;

	if (bTipped)
	{
		if (PoseNow != EGloamPose::Fall && Mix[Topple] < 0.5f)
		{
			bTipped = false;
			SetRelativeRotation(StandRotation);
		}
		else { SetRelativeRotation(StandRotation * FRotator(Mix[Topple], 0.f, 0.f).Quaternion()); }
	}

	const float Wave = FMath::Sin(GaitPhase);
	const float Free = 1.f - FMath::Clamp(FMath::Abs(Mix[ArmRight]) / 60.f, 0.f, 1.f);  // posed arms do not swing
	const float Haste = 1.f + GaitAmount * 0.9f;
	FlapClock += DeltaTime * Style.FlapRate * (1.f + 0.6f * GaitAmount + FlapBoost);
	const float Air = FMath::Sin(Clock * 2.1f * Haste);         // breath

	// The gait's own share of the body.
	float Lift = Air * 1.6f * Style.Breath;
	float Pitch = Lean + Air * 0.7f * Style.Breath;
	float Roll = Bank;
	switch (GaitKind)
	{
	case EGloamGait::Walk:
		if (bHasKnees)
		{
			Lift += FootLift * 4.f - 2.5f * GaitAmount;
			Roll += FootRoll * 4.f;
		}
		else
		{
			Lift += FMath::Abs(FMath::Cos(GaitPhase)) * 5.f * GaitAmount;
			Roll += Wave * 2.5f * GaitAmount;
		}
		break;
	case EGloamGait::Crawl:
		if (bHasKnees)
		{
			Lift += FootLift * 2.5f + FMath::Sin(GaitPhase * 2.f) * 1.5f * GaitAmount;
			Roll += FootRoll * 5.f;
			Pitch += FMath::Sin(GaitPhase * 2.f + 0.8f) * 3.f * GaitAmount;
		}
		else
		{
			Lift += FMath::Abs(FMath::Cos(GaitPhase)) * 3.f * GaitAmount;
			Roll += Wave * 5.f * GaitAmount;
		}
		break;
	case EGloamGait::Float:
		Lift = FMath::Sin(Clock * 1.7f) * 7.f + Air * Style.Breath;
		Roll += FMath::Sin(Clock * 1.1f) * 3.f + Bank * 0.8f;
		Pitch = Lean * 1.3f + FMath::Sin(Clock * 1.7f + 1.2f) * 2.f;
		break;
	case EGloamGait::Hop:
		Lift += FMath::Abs(Wave) * 16.f * GaitAmount;
		Pitch += FMath::Sin(GaitPhase * 2.f) * 7.f * GaitAmount;
		break;
	case EGloamGait::Rooted:
		Lift = Air * 1.5f * Style.Breath;
		Pitch = FMath::Sin(Clock * 0.63f + 1.f) * 2.f;
		Roll = FMath::Sin(Clock * 0.8f) * 2.5f;
		break;
	}

	FQuat KneeTurn[10];
	FQuat SoleTurn[10];
	int32 Solved[10];
	int32 SolvedCount = 0;

	for (int32 i = 0; i < Joints.Num(); ++i)
	{
		FGloamPuppetJoint& Joint = Joints[i];
		if (!Joint.Node) { continue; }
		const FTransform Above = Joint.Parent == INDEX_NONE ? FTransform::Identity : Joints[Joint.Parent].Pose;
		if (Joint.Role == Still)
		{
			// Its owner moves it; only children need to know where it is.
			Joint.Pose = FTransform(Joint.Node->GetRelativeRotation().Quaternion(), Joint.Node->GetRelativeLocation()) * Above;
			continue;
		}

		FVector At = Joint.Offset;
		FRotator Turn = FRotator::ZeroRotator;
		FQuat Local = Joint.Rest;
		bool bReady = false;                    // Local is final already
		switch (Joint.Role)
		{
		case Body:
			At += FVector(Mix[BodyPush], 0.f, Mix[BodyLift] + Lift - SagNow);
			Local = TurnNow * FRotator(Mix[BodyPitch] + Pitch, Mix[BodyYaw], Mix[BodyRoll] + Roll).Quaternion() * Joint.Rest;
			bReady = true;
			break;
		case Head:
			Turn = FRotator(Mix[HeadPitch] - Pitch * 0.6f + Mix[LookPitch] + Air * 0.8f * Style.Breath,
				Mix[LookYaw] - Mix[BodyYaw] * 0.6f + FMath::Sin(Clock * 0.7f) * 4.f, -Roll * 0.5f);
			break;
		case Arm:
		{
			// Side is +1 on the left. Arms swing against the leg of the same side.
			const bool bLeft = Joint.Side > 0.f;
			const float Swing = bHasKnees ? ArmSwing[bLeft ? 1 : 0] * 20.f * GaitAmount * Free : -Joint.Side * Wave * 22.f * GaitAmount * Free;
			Turn = FRotator((bLeft ? Mix[ArmLeft] : Mix[ArmRight]) + Swing + Air * 1.4f * Style.Breath, 0.f,
				Joint.Side * (Mix[ArmOut] + 3.f + Air * 1.6f * Style.Breath));
			break;
		}
		case Leg:
		case ManyLeg:
			if (Joint.Knee != INDEX_NONE && SolvedCount < UE_ARRAY_COUNT(Solved))
			{
				FQuat HipTurn;
				BendLeg(i, HipTurn, KneeTurn[SolvedCount]);
				// The toes point down while the foot is in the air.
				const float Toes = Joint.StepTime >= 0.f ? FMath::Sin(FMath::Clamp(Joint.StepTime / Joint.StepSeconds, 0.f, 1.f) * UE_PI) * -22.f : 0.f;
				SoleTurn[SolvedCount] = FRotator(Toes, 0.f, 0.f).Quaternion() * Joint.AnkleRest;
				Solved[SolvedCount++] = i;
				Local = Above.GetRotation().Inverse() * HipTurn;
				bReady = true;
			}
			else if (Joint.Role == ManyLeg)
			{
				const float Phase = GaitPhase + (Joint.Number % 2) * UE_PI + (Joint.Number / 2) * 0.7f;
				At.Z += FMath::Max(FMath::Cos(Phase), 0.f) * 7.f * GaitAmount;
				Turn.Pitch = FMath::Sin(Phase) * 26.f * GaitAmount + Mix[LegTuck] * 0.5f;
			}
			else if (GaitKind == EGloamGait::Hop)
			{
				At.Z += FMath::Abs(Wave) * 15.f * GaitAmount;
				Turn.Pitch = FMath::Cos(GaitPhase * 2.f) * 28.f * GaitAmount + Mix[LegTuck];
			}
			else
			{
				At.Z += FMath::Max(Joint.Side * FMath::Cos(GaitPhase), 0.f) * 6.f * GaitAmount;
				Turn.Pitch = Joint.Side * Wave * 34.f * GaitAmount + Mix[LegTuck] * Joint.Side;
			}
			break;
		case Knee:
		case Ankle:
			for (int32 k = 0; k < SolvedCount; ++k)
			{
				const FGloamPuppetJoint& Hip = Joints[Solved[k]];
				if (Hip.Knee != i && Hip.Ankle != i) { continue; }
				Local = Above.GetRotation().Inverse() * (Hip.Knee == i ? KneeTurn[k] : SoleTurn[k]);
				bReady = true;
				break;
			}
			break;
		case Wing:
		{
			const float Flap = GaitKind == EGloamGait::Float ? FMath::Sin(FlapClock) * Style.FlapWidth : Air * 2.5f;
			Turn.Roll = Joint.Side * (Flap + Mix[WingOut]);
			break;
		}
		case WingTip:
		{
			// The tip comes after the root, which makes the beat a wave.
			const float Flap = GaitKind == EGloamGait::Float ? FMath::Sin(FlapClock - 1.1f) * Style.FlapWidth * 1.15f : 0.f;
			Turn.Roll = Joint.Side * (Flap + Mix[WingOut] * 0.6f);
			break;
		}
		case Jaw:
			Turn.Pitch = -Style.JawOpen * FMath::Clamp(Mix[Open] + 0.08f + 0.07f * Air, -0.1f, 1.3f);
			break;
		case Pincer:
			Turn.Pitch = Style.JawOpen * FMath::Clamp(Mix[Open] + 0.18f + 0.12f * FMath::Sin(Clock * 2.7f + Joint.Side * 1.4f), -0.05f, 1.3f);
			break;
		case Follow:
		{
			const float Sway = FMath::DegreesToRadians(Joint.Wag * (0.45f + 0.75f * GaitAmount))
				* FMath::Sin(Clock * (2.3f + 3.4f * GaitAmount) - Joint.Number * 0.95f + Joint.Side);
			const FQuat Turned = (FQuat(FVector::UpVector, Sway) * Above.GetRotation()) * Joint.Rest;
			Local = Above.GetRotation().Inverse() * FollowTip(Joint, Above, Turned, DeltaTime);
			bReady = true;
			break;
		}
		case Spin:
			Local = Joint.Rest * FRotator(0.f, FMath::Fmod(Clock * 48.f * ((Joint.Number % 2) == 0 ? 1.f : -1.f), 360.f), 0.f).Quaternion();
			bReady = true;
			break;
		default:
			break;
		}
		if (!bReady) { Local = Turn.Quaternion() * Joint.Rest; }
		Local.Normalize();
		Joint.Pose = FTransform(Local, At) * Above;
		// Written directly and passed on once at the end; each setter would update everything below it again.
		Joint.Node->SetRelativeLocation_Direct(At);
		Joint.Node->SetRelativeRotation_Direct(Local.Rotator());
	}

	if (Style.Breath > 0.f)
	{
		const FVector Chest(1.f + 0.012f * Air * Style.Breath, 1.f + 0.022f * Air * Style.Breath, 1.f + 0.022f * Air * Style.Breath);
		for (const FGloamPuppetPart& Part : Parts)
		{
			if (Part.bBreathes && Part.Mesh) { Part.Mesh->SetRelativeScale3D_Direct(Part.Home.GetScale3D() * Chest); }
		}
	}
	UpdateComponentToWorld();
}

// ---------------------------------------------------------------- Falling down

void UGloamPuppet::Collapse(float Seconds)
{
	using namespace GloamPuppetLocal;
	if (bCollapsing) { return; }
	bCollapsing = true;
	bAtRest = false;
	CollapseTime = 0.f;
	CollapseSeconds = FMath::Max(Seconds, 0.1f);
	CollapseSink = 20.f;

	const FVector Middle = GetComponentLocation();
	const FVector Push = BlowSpeed.GetClampedToMaxSize(620.0);
	const FVector Roll = (FVector::UpVector ^ Push.GetSafeNormal2D()) * FMath::Min(Push.Size() / 130.0, 4.0);
	for (FGloamPuppetPart& Part : Parts)
	{
		const UStaticMesh* Shape = Part.Mesh ? Part.Mesh->GetStaticMesh() : nullptr;
		Part.bDropping = Shape && Part.Mesh->IsVisible();
		Part.Above = INDEX_NONE;
		if (!Part.bDropping) { continue; }
		const FTransform Now = Part.Mesh->GetComponentTransform();
		const FBox Box = Shape->GetBoundingBox();
		Part.FallScale = Now.GetScale3D();
		Part.Heart = Box.GetCenter() * Part.FallScale;
		Part.Half = (Box.GetExtent() * Part.FallScale.GetAbs()).ComponentMax(FVector(1.5));
		Part.Turn = Now.GetRotation();
		Part.Middle = Now.TransformPosition(Box.GetCenter());
		Part.Mass = FMath::Clamp(static_cast<float>(Part.Half.X * Part.Half.Y * Part.Half.Z) / 2500.f, 0.4f, 14.f);
		Part.Speed = Push * FMath::FRandRange(0.7f, 1.f) + FVector(0.0, 0.0, FMath::FRandRange(40.f, 120.f));
		Part.Spin = Roll + FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f));
		CollapseSink = FMath::Max(CollapseSink, static_cast<float>(Part.Half.GetMax()) * 1.2f + 10.f);
	}

	auto FirstOn = [this](int32 JointIndex, int32 Before)
	{
		for (int32 k = 0; k < Parts.Num(); ++k)
		{
			if (k != Before && Parts[k].bDropping && Parts[k].JointIndex == JointIndex) { return k; }
		}
		return static_cast<int32>(INDEX_NONE);
	};
	const int32 BodyJoint = IndexOf(TEXT("Body"));
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		FGloamPuppetPart& Part = Parts[i];
		if (!Part.bDropping || !Joints.IsValidIndex(Part.JointIndex)) { continue; }
		const int32 Mate = FirstOn(Part.JointIndex, i);
		if (Mate != INDEX_NONE && Mate < i) { Part.Above = Mate; }
		for (int32 Up = Joints[Part.JointIndex].Parent; Part.Above == INDEX_NONE && Up != INDEX_NONE; Up = Joints[Up].Parent)
		{
			Part.Above = FirstOn(Up, i);
		}
		// Legs that stand on the floor by themselves still belong to the body.
		if (Part.Above == INDEX_NONE && BodyJoint != INDEX_NONE && Part.JointIndex != BodyJoint) { Part.Above = FirstOn(BodyJoint, i); }
		if (Part.Above == INDEX_NONE) { continue; }
		if (Mate == INDEX_NONE && FMath::FRand() < Style.Loose)
		{
			Part.Above = INDEX_NONE;
			Part.Speed += (Part.Middle - Middle).GetSafeNormal2D() * FMath::FRandRange(60.f, 190.f) + FVector(0.0, 0.0, FMath::FRandRange(60.f, 200.f));
			Part.Spin += FVector(FMath::FRandRange(-6.f, 6.f), FMath::FRandRange(-6.f, 6.f), FMath::FRandRange(-6.f, 6.f));
			continue;
		}
		const FGloamPuppetPart& Holder = Parts[Part.Above];
		const FVector Pin = Joints[Part.JointIndex].Node ? Joints[Part.JointIndex].Node->GetComponentLocation() : Part.Middle;
		Part.PinHere = Part.Turn.UnrotateVector(Pin - Part.Middle);
		Part.PinThere = Holder.Turn.UnrotateVector(Pin - Holder.Middle);
		Part.RestTurn = Holder.Turn.Inverse() * Part.Turn;
	}
}

// Position based: move everything, then put joints and floor right again, and read the speeds from what came out.
void UGloamPuppet::StepLoose(float DeltaTime, float Ground)
{
	using namespace GloamPuppetLocal;
	const int32 Count = Parts.Num();
	TArray<FVector, TInlineAllocator<48>> WasAt;
	TArray<FQuat, TInlineAllocator<48>> WasTurn;
	TArray<bool, TInlineAllocator<48>> Touches;
	WasAt.SetNum(Count);
	WasTurn.SetNum(Count);
	Touches.SetNumZeroed(Count);

	for (int32 i = 0; i < Count; ++i)
	{
		FGloamPuppetPart& Part = Parts[i];
		if (!Part.bDropping) { continue; }
		WasAt[i] = Part.Middle;
		WasTurn[i] = Part.Turn;
		Part.Speed.Z -= Gravity * DeltaTime;
		Part.Middle += Part.Speed * DeltaTime;
		Part.Turn = (AboutAxis(Part.Spin * DeltaTime) * Part.Turn).GetNormalized();
	}

	for (int32 Round = 0; Round < 3; ++Round)
	{
		for (int32 i = 0; i < Count; ++i)
		{
			FGloamPuppetPart& Part = Parts[i];
			if (!Part.bDropping || Part.Above == INDEX_NONE || !Parts[Part.Above].bDropping) { continue; }
			FGloamPuppetPart& Holder = Parts[Part.Above];
			const FVector ArmHere = Part.Turn.RotateVector(Part.PinHere);
			const FVector ArmThere = Holder.Turn.RotateVector(Part.PinThere);
			const FVector Gap = (Holder.Middle + ArmThere) - (Part.Middle + ArmHere);
			const double Wide = Gap.Size();
			if (Wide > 0.01)
			{
				const FVector Way = Gap / Wide;
				const FVector CrossHere = ArmHere ^ Way;
				const FVector CrossThere = ArmThere ^ Way;
				const double SlowHere = Slowness(Part);
				const double SlowThere = Slowness(Holder);
				const double Give = 1.0 / Part.Mass + CrossHere.SizeSquared() / SlowHere + 1.0 / Holder.Mass + CrossThere.SizeSquared() / SlowThere;
				const double Pull = Wide / Give;
				Part.Middle += Way * (Pull / Part.Mass);
				Part.Turn = (AboutAxis(CrossHere * (Pull / SlowHere)) * Part.Turn).GetNormalized();
				Holder.Middle -= Way * (Pull / Holder.Mass);
				Holder.Turn = (AboutAxis(CrossThere * (-Pull / SlowThere)) * Holder.Turn).GetNormalized();
			}
			// Tendons: loose near the pose it fell in, firm at the end of the joint's reach.
			const FVector Bent = Angles((Holder.Turn * Part.RestTurn) * Part.Turn.Inverse());
			const double Angle = Bent.Size();
			if (Angle > 0.02)
			{
				const double Back = Angle > 0.9 ? 0.02 + 0.35 * (Angle - 0.9) / Angle : 0.02;
				Part.Turn = (AboutAxis(Bent * Back) * Part.Turn).GetNormalized();
			}
		}
		for (int32 i = 0; i < Count; ++i)
		{
			FGloamPuppetPart& Part = Parts[i];
			if (!Part.bDropping || Part.Middle.Z - Part.Half.Size() > Ground) { continue; }
			for (int32 Corner = 0; Corner < 8; ++Corner)
			{
				const FVector Out((Corner & 1) ? 0.8 : -0.8, (Corner & 2) ? 0.8 : -0.8, (Corner & 4) ? 0.8 : -0.8);
				const FVector ArmHere = Part.Turn.RotateVector(Out * Part.Half);
				const double Deep = Ground + 0.5 - (Part.Middle.Z + ArmHere.Z);
				if (Deep <= 0.0) { continue; }
				Touches[i] = true;
				const FVector Cross = ArmHere ^ FVector::UpVector;
				const double Slow = Slowness(Part);
				const double Pull = Deep / (1.0 / Part.Mass + Cross.SizeSquared() / Slow);
				Part.Middle.Z += Pull / Part.Mass;
				Part.Turn = (AboutAxis(Cross * (Pull / Slow)) * Part.Turn).GetNormalized();
			}
		}
	}

	double Busy = 0.0;
	for (int32 i = 0; i < Count; ++i)
	{
		FGloamPuppetPart& Part = Parts[i];
		if (!Part.bDropping) { continue; }
		Part.Speed = ((Part.Middle - WasAt[i]) / DeltaTime).GetClampedToMaxSize(1400.0);
		Part.Spin = (Angles(Part.Turn * WasTurn[i].Inverse()) / DeltaTime).GetClampedToMaxSize(14.0) * 0.985;
		if (Touches[i])
		{
			Part.Speed.X *= 0.86;
			Part.Speed.Y *= 0.86;
			Part.Spin *= 0.84;
		}
		Busy = FMath::Max(Busy, Part.Speed.Size() + Part.Spin.Size() * 12.0);
	}
	if (CollapseTime > 0.5f && Busy < 16.0) { bAtRest = true; }
}

void UGloamPuppet::TickCollapse(float DeltaTime)
{
	CollapseTime += DeltaTime;
	const float T = FMath::Clamp(CollapseTime / CollapseSeconds, 0.f, 1.f);
	// It lies there for a while, then the silt takes it.
	const float Sink = GloamPuppetLocal::Smooth(FMath::Clamp((T - 0.62f) / 0.38f, 0.f, 1.f)) * CollapseSink;
	const float Ground = static_cast<float>(GetComponentLocation().Z) - LiftNow;

	const bool bMoved = !bAtRest || Sink > 0.f;
	if (!bAtRest)
	{
		const int32 Slices = DeltaTime > 0.012f ? FMath::Clamp(FMath::CeilToInt32(DeltaTime / 0.011f), 1, 4) : 1;
		for (int32 i = 0; i < Slices && !bAtRest; ++i) { StepLoose(DeltaTime / Slices, Ground); }
	}
	for (FGloamPuppetPart& Part : Parts)
	{
		if (!Part.bDropping || !Part.Mesh) { continue; }
		if (T >= 1.f)
		{
			Part.Mesh->SetVisibility(false);
			Part.bDropping = false;
			continue;
		}
		if (!bMoved) { continue; }
		if (Part.Middle.ContainsNaN() || Part.Turn.ContainsNaN())
		{
			Part.Mesh->SetVisibility(false);            // never hand a broken transform to the engine
			Part.bDropping = false;
			continue;
		}
		const FVector Pivot = Part.Middle - Part.Turn.RotateVector(Part.Heart) - FVector(0.0, 0.0, Sink);
		Part.Mesh->SetWorldTransform(FTransform(Part.Turn, Pivot, Part.FallScale));
	}
}

void UGloamPuppet::Reassemble()
{
	bCollapsing = false;
	bWasSeen = false;
	for (FGloamPuppetPart& Part : Parts)
	{
		if (!Part.Mesh) { continue; }
		Part.Mesh->SetRelativeTransform(Part.Home);
		if (Part.bDropping || CollapseTime >= CollapseSeconds) { Part.Mesh->SetVisibility(true); }
		Part.bDropping = false;
	}
}
