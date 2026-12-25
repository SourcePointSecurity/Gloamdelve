// The body and the mind of a companion. The skills are in GloamCompanionSkills.cpp, the rules in GloamCompanionRules.cpp.
#include "Foes/GloamCompanion.h"

#include "Foes/GloamCompanionThings.h"
#include "Foes/GloamFoeTools.h"
#include "Foes/GloamYoungBody.h"
#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamErrands.h"
#include "World/GloamHomeBelow.h"
#include "World/GloamAir.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace GloamCompanionLocal
{
	struct FGloamRigRow
	{
		const TCHAR* Joint;
		const TCHAR* Above;
		FVector At;
		FRotator Rest;
		const TCHAR* Mesh;
		bool bMirror;
	};

	void Rig(UGloamPuppet& Puppet, TConstArrayView<FGloamRigRow> Rows)
	{
		for (const FGloamRigRow& Row : Rows)
		{
			Puppet.AddJoint(Row.Joint, Row.Above ? FName(Row.Above) : NAME_None, Row.At, Row.Rest);
			Puppet.AddPart(Row.Joint, Row.Mesh, Row.bMirror);
		}
	}

	constexpr float MarkedLeash = 1350.f;      // from the hero, for a foe he has pointed out. The rest is in Rules/GloamManner.h
	constexpr float LostAt = 1500.f;
	constexpr float MendAfter = 4.f;
	constexpr float MendShare = 0.06f;         // of its health, each second out of a fight
	constexpr float JumpBack = 720.f;          // about where the lower edge of the picture is
	constexpr float BlowLands = 0.30f;
	constexpr float StepUp = 2.f;              // a little off the floor when it is put somewhere
	const FLinearColor DustTint(0.42f, 0.38f, 0.32f);

	// The one beside the hero. There is never more than one, and one world.
	TWeakObjectPtr<AGloamCompanion> TheOne;

	// Art of its own if it is there, else the shapes of the foes it comes from.
	FName Shape(const UObject* Context, const TCHAR* Own, const TCHAR* Old) { return GloamKitLib::MeshOr(Context, FName(Own), FName(Old)); }
}

// ---------------------------------------------------------------- Coming and going

AGloamCompanion::AGloamCompanion(const FObjectInitializer& Init)
	: Super(Init)
{
	Team = EGloamTeam::Hero;
	AutoPossessAI = EAutoPossessAI::Disabled;                   // it needs no controller, see bRunPhysicsWithNoController

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->SetCapsuleSize(30.f, 88.f);
	// Everybody walks through it, and it never stands in the way of a shot or of the aim.
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

	UCharacterMovementComponent* Walk = GetCharacterMovement();
	Walk->bRunPhysicsWithNoController = true;
	Walk->bOrientRotationToMovement = false;
	Walk->bUseControllerDesiredRotation = false;
	Walk->bEnablePhysicsInteraction = false;
	Walk->bCanWalkOffLedges = false;
	Walk->MaxAcceleration = 3600.f;
	Walk->BrakingDecelerationWalking = 2600.f;
}

float AGloamCompanion::HalfHeight(EGloamCompanion InWho)
{
	switch (InWho)
	{
	case EGloamCompanion::Biscuit: return 38.f;
	case EGloamCompanion::OldNan:  return 44.f;
	case EGloamCompanion::Young:   return GloamYoungBody::HalfHeight();
	default:                       return 88.f;
	}
}

AGloamCompanion* AGloamCompanion::Bring(UWorld* World, EGloamCompanion InWho, EPost InPost, const FVector& Floor, float Yaw)
{
	if (!World || !GloamCompanions::IsReal(InWho)) { return nullptr; }
	if (InWho == EGloamCompanion::Young && !GloamYoungBody::Refresh(World)) { return nullptr; }     // nobody has been chosen
	const bool bBeside = InPost == EPost::Along || InPost == EPost::Guest;
	if (bBeside)
	{
		if (AGloamCompanion* Before = With(World)) { Before->Destroy(); }      // one at a time
	}
	const FTransform Where(FRotator(0.f, Yaw, 0.f), Floor + FVector(0.0, 0.0, HalfHeight(InWho) + GloamCompanionLocal::StepUp));
	AGloamCompanion* Friend = World->SpawnActorDeferred<AGloamCompanion>(StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Friend) { return nullptr; }
	Friend->Who = InWho;
	Friend->Post = InPost;
	if (InWho == EGloamCompanion::Young) { Friend->Young = GloamYoungBody::Along(); }
	Friend->FinishSpawning(Where);
	if (bBeside) { GloamCompanionLocal::TheOne = Friend; }
	return Friend;
}

AGloamCompanion* AGloamCompanion::With(const UObject* WorldContext)
{
	AGloamCompanion* Friend = GloamCompanionLocal::TheOne.Get();
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return Friend && World && Friend->GetWorld() == World && !Friend->IsActorBeingDestroyed() ? Friend : nullptr;
}

void AGloamCompanion::BeginPlay()
{
	Super::BeginPlay();
	const bool bHound = Who == EGloamCompanion::Biscuit;
	const bool bCrab = Who == EGloamCompanion::OldNan;
	const float Wide = Who == EGloamCompanion::Young ? YoungKind().BodyRadius * GloamYoung::SizeOf(Young) : 30.f;
	GetCapsuleComponent()->SetCapsuleSize(bHound ? 28.f : bCrab ? 36.f : Wide, HalfNow());
	if (Puppet) { Puppet->SetRelativeLocation(FVector(0.0, 0.0, -HalfNow())); }
	const FVector Here = GetActorLocation();
	Dice.Initialize(static_cast<int32>(HashCombine(GetTypeHash(GloamIndex(Who)), GetTypeHash(FMath::RoundToInt32(Here.X) * 31 + FMath::RoundToInt32(Here.Y)))));
	BuildBody();
	Regear();
	SetMaxHealth(MaxHealth, true);
	SetCanBeDamaged(IsAlong());                                 // the others are no friend that a foe could hunt: AGloamCreature::HeroSide
	WantedYaw = static_cast<float>(GetActorRotation().Yaw);
	bHasWantedYaw = true;
	ActRest = Dice.FRandRange(1.f, 5.f);
	if (Post == EPost::Model)
	{
		// The page pauses the game, and this one breathes all the same.
		SetActorEnableCollision(false);
		GetCharacterMovement()->DisableMovement();
		if (Puppet) { Puppet->PrimaryComponentTick.bTickEvenWhenPaused = true; }
		if (Figure)
		{
			Figure->PrimaryComponentTick.bTickEvenWhenPaused = true;
			Figure->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		}
	}
	for (float& Each : SkillClock) { Each = Dice.FRandRange(1.f, 3.f); }       // they do not all go off in the first second
}

void AGloamCompanion::EndPlay(const EEndPlayReason::Type Reason)
{
	EndSkills();
	if (GloamCompanionLocal::TheOne.Get() == this) { GloamCompanionLocal::TheOne.Reset(); }
	Super::EndPlay(Reason);
}

void AGloamCompanion::BecomeGuest()
{
	if (Post != EPost::Waits) { return; }
	if (AGloamCompanion* Before = With(this)) { if (Before != this) { Before->Destroy(); } }
	Post = EPost::Guest;
	SetCanBeDamaged(true);
	GloamCompanionLocal::TheOne = this;
	Regear();
	SetMaxHealth(MaxHealth, true);
	if (Figure) { Figure->StopAct(0.3f); }
	bRests = false;
}

void AGloamCompanion::Regear()
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return; }
	ReadBond(Hero->Data());
	Power = GloamCompanions::Strength(Hero->Data(), Who);
	SkillsOpen = GloamCompanions::SkillsOpen(Hero->Data(), Who);
	const float Wanted = FMath::Max(Hero->Sheet().MaxHealth * GloamCompanions::Row(Who).Health * Power.Health, 1.f);
	if (FMath::IsNearlyEqual(Wanted, MaxHealth, 0.5f)) { return; }
	SetMaxHealth(Wanted, false);
	if (bFallen) { Health = 0.f; }
}

// ---------------------------------------------------------------- The body

bool AGloamCompanion::TryDress(FName MeshName, EGloamStance Stance)
{
	UGloamBody* Skinned = NewObject<UGloamBody>(this);
	Skinned->SetupAttachment(GetCapsuleComponent());
	Skinned->SetRelativeLocation(FVector(0.0, 0.0, -HalfHeight(Who)));
	Skinned->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Skinned->SetGenerateOverlapEvents(false);
	Skinned->SetCanEverAffectNavigation(false);
	Skinned->RegisterComponent();
	if (!Skinned->Dress(MeshName, Stance))
	{
		Skinned->DestroyComponent();
		return false;
	}
	Figure = Skinned;
	Figure->OnFootDown.AddWeakLambda(this, [this](bool bRight, const FVector& At)
	{
		UGloamFx* Fx = UGloamFx::Get(this);
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		if (Fx && !bFallen && Post != EPost::Model) { Fx->Footstep(At, Mode ? Mode->SurfaceAt(At) : EGloamSurface::Stone, 0.25f); }
	});
	if (Puppet) { Puppet->SetComponentTickEnabled(false); }
	return true;
}

void AGloamCompanion::BuildBody()
{
	using namespace GloamCompanionLocal;
	switch (Who)
	{
	case EGloamCompanion::Wenna:
	{
		const bool bOwn = TryDress(TEXT("SK_Wenna"), EGloamStance::Shield);
		if (bOwn || TryDress(TEXT("SK_Bailiff"), EGloamStance::Shield) || TryDress(TEXT("SK_Diver"), EGloamStance::Shield))
		{
			Figure->Hold(false, Shape(this, TEXT("SM_WennaDoor"), TEXT("SM_BailiffDoor")));
			Figure->Hold(true, Shape(this, TEXT("SM_WennaKnocker"), TEXT("SM_BailiffClub")));
			if (!bOwn) { Figure->SetGlow(FLinearColor(0.10f, 0.42f, 0.28f), 0.12f); }      // told apart from the bailiffs she left
			break;
		}
		if (!Puppet) { break; }
		GloamFoeTools::BuildPerson(*Puppet, RunSpeed());
		Puppet->AddJoint(TEXT("Door"), TEXT("Body"), FVector(52.f, -12.f, 14.f));
		Puppet->AddPart(TEXT("Door"), Shape(this, TEXT("SM_WennaDoor"), TEXT("SM_BailiffDoor")));
		Puppet->AddJoint(TEXT("Club"), TEXT("ArmR"), FVector(8.f, 0.f, -74.f), FRotator(-70.f, 0.f, 0.f));
		Puppet->AddPart(TEXT("Club"), Shape(this, TEXT("SM_WennaKnocker"), TEXT("SM_BailiffClub")));
		Puppet->SetGlow(FLinearColor(0.10f, 0.42f, 0.28f), 0.12f);
		break;
	}
	case EGloamCompanion::Isolt:
	{
		const bool bOwn = TryDress(TEXT("SK_Isolt"), EGloamStance::Staff);
		if (bOwn || TryDress(TEXT("SK_Diver"), EGloamStance::Staff))
		{
			Figure->Hold(true, Shape(this, TEXT("SM_IsoltHarpoon"), TEXT("SM_DiverHarpoon")));
			if (!bOwn) { Figure->SetGlow(FLinearColor(0.10f, 0.34f, 0.62f), 0.12f); }
			break;
		}
		if (!Puppet) { break; }
		GloamFoeTools::BuildPerson(*Puppet, RunSpeed());
		Puppet->AddJoint(TEXT("Spear"), TEXT("ArmR"), FVector(8.f, 0.f, -70.f), FRotator(-80.f, 0.f, 0.f));
		Puppet->AddPart(TEXT("Spear"), Shape(this, TEXT("SM_IsoltHarpoon"), TEXT("SM_DiverHarpoon")));
		Puppet->SetGlow(FLinearColor(0.10f, 0.34f, 0.62f), 0.12f);
		break;
	}
	case EGloamCompanion::Corvin:
	{
		const bool bOwn = TryDress(TEXT("SK_Corvin"), EGloamStance::Staff);
		if (bOwn || TryDress(TEXT("SK_Priest"), EGloamStance::Staff) || TryDress(TEXT("SK_Cantor"), EGloamStance::Staff))
		{
			Figure->Hold(true, Shape(this, TEXT("SM_CorvinPole"), TEXT("SM_PriestCrook")));
			if (!bOwn) { Figure->SetGlow(FLinearColor(0.55f, 0.50f, 0.36f), 0.12f); }
			break;
		}
		if (!Puppet) { break; }
		Puppet->SetGait(EGloamGait::Walk, 125.f, RunSpeed());
		Puppet->Style.Breath = 1.6f;
		Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 6.f));
		Puppet->AddPart(TEXT("Body"), TEXT("SM_ChimeRobe"));
		Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(2.f, 0.f, 116.f));
		Puppet->AddPart(TEXT("Head"), TEXT("SM_ChimeHead"));
		Puppet->AddJoint(TEXT("ArmL"), TEXT("Body"), FVector(0.f, -24.f, 104.f), FRotator(24.f, 0.f, 0.f));
		Puppet->AddPart(TEXT("ArmL"), TEXT("SM_ChimeArm"), true);
		Puppet->AddJoint(TEXT("ArmR"), TEXT("Body"), FVector(0.f, 24.f, 104.f), FRotator(58.f, 0.f, 0.f));
		Puppet->AddPart(TEXT("ArmR"), TEXT("SM_ChimeArm"));
		Puppet->AddJoint(TEXT("Crook"), TEXT("ArmR"), FVector(0.f, 0.f, -62.f), FRotator(-58.f, 0.f, 0.f));
		Puppet->AddPart(TEXT("Crook"), Shape(this, TEXT("SM_CorvinPole"), TEXT("SM_PriestCrook")));
		Puppet->SetGlow(FLinearColor(0.55f, 0.50f, 0.36f), 0.12f);
		break;
	}
	case EGloamCompanion::Biscuit: BuildHound(); break;
	case EGloamCompanion::OldNan:  BuildCrab(); break;
	case EGloamCompanion::Young:   BuildYoung(); break;
	default: break;
	}
}

// The joints of the Kelp Hound. His own parts are drawn smaller; the borrowed ones are made so.
void AGloamCompanion::BuildHound()
{
	using namespace GloamCompanionLocal;
	if (!Puppet) { return; }
	const bool bOwn = !Shape(this, TEXT("SM_BiscuitChest"), TEXT("None")).IsNone();
	Puppet->SetGait(EGloamGait::Walk, 170.f, RunSpeed());
	Puppet->Style.StepHeight = 15.f;
	Puppet->Style.LeanShare = 1.5f;
	Puppet->Style.Breath = 1.8f;
	Puppet->Style.Twist = 0.35f;
	Puppet->Style.HeadYaw = 75.f;
	Puppet->Style.JawOpen = 34.f;

	if (bOwn)
	{
		// The joints his pieces were drawn round (Docs/ART_V4B.md): every pivot is the joint itself. The white ear is the left one.
		Puppet->SetGait(EGloamGait::Walk, 130.f, RunSpeed());
		Puppet->Style.StepHeight = 11.f;
		static const FGloamRigRow Rows[] =
		{
			{ TEXT("Body"),    nullptr,        FVector(0.f, 0.f, 38.f),      FRotator::ZeroRotator,      TEXT("SM_BiscuitChest"),    false },
			{ TEXT("Spine1"),  TEXT("Body"),   FVector(-6.f, 0.f, 1.f),      FRotator::ZeroRotator,      TEXT("SM_BiscuitHaunch"),   false },
			{ TEXT("Neck"),    TEXT("Body"),   FVector(20.f, 0.f, 8.f),      FRotator(40.f, 0.f, 0.f),   TEXT("SM_BiscuitNeck"),     false },
			{ TEXT("Head"),    TEXT("Neck"),   FVector(12.5f, 0.f, 1.f),     FRotator(-38.f, 0.f, 0.f),  TEXT("SM_BiscuitHead"),     false },
			{ TEXT("Jaw"),     TEXT("Head"),   FVector(9.5f, 0.f, -1.6f),    FRotator(-9.f, 0.f, 0.f),   TEXT("SM_BiscuitJaw"),      false },
			{ TEXT("FeelerL"), TEXT("Head"),   FVector(1.f, -6.4f, 9.6f),    FRotator::ZeroRotator,      TEXT("SM_BiscuitEarWhite"), false },
			{ TEXT("FeelerR"), TEXT("Head"),   FVector(1.f, 6.4f, 10.2f),    FRotator::ZeroRotator,      TEXT("SM_BiscuitEarBrown"), false },
			{ TEXT("Leg1"),    TEXT("Body"),   FVector(14.f, -8.2f, -4.f),   FRotator(-22.f, 0.f, 0.f),  TEXT("SM_BiscuitArm"),      true  },
			{ TEXT("Knee1"),   TEXT("Leg1"),   FVector(0.f, 0.f, -16.f),     FRotator(28.f, 0.f, 0.f),   TEXT("SM_BiscuitFore"),     true  },
			{ TEXT("Leg2"),    TEXT("Body"),   FVector(14.f, 8.2f, -4.f),    FRotator(-22.f, 0.f, 0.f),  TEXT("SM_BiscuitArm"),      false },
			{ TEXT("Knee2"),   TEXT("Leg2"),   FVector(0.f, 0.f, -16.f),     FRotator(28.f, 0.f, 0.f),   TEXT("SM_BiscuitFore"),     false },
			{ TEXT("Leg3"),    TEXT("Spine1"), FVector(-16.f, 7.6f, -1.f),   FRotator(28.f, 0.f, 0.f),   TEXT("SM_BiscuitThigh"),    false },
			{ TEXT("Knee3"),   TEXT("Leg3"),   FVector(0.f, 0.f, -18.f),     FRotator(-42.f, 0.f, 0.f),  TEXT("SM_BiscuitShank"),    false },
			{ TEXT("Leg4"),    TEXT("Spine1"), FVector(-16.f, -7.6f, -1.f),  FRotator(28.f, 0.f, 0.f),   TEXT("SM_BiscuitThigh"),    true  },
			{ TEXT("Knee4"),   TEXT("Leg4"),   FVector(0.f, 0.f, -18.f),     FRotator(-42.f, 0.f, 0.f),  TEXT("SM_BiscuitShank"),    true  },
			{ TEXT("Tail1"),   TEXT("Spine1"), FVector(-28.f, 0.f, 6.f),     FRotator::ZeroRotator,      TEXT("SM_BiscuitTail"),     false },
		};
		Rig(*Puppet, Rows);
		Puppet->AddSpring(TEXT("Spine1"), FVector(-28.f, 0.f, 0.f), 170.f, 15.f, 5.f);
		Puppet->AddSpring(TEXT("FeelerL"), FVector(1.f, 14.f, 3.f), 150.f, 9.f, 3.f);
		Puppet->AddSpring(TEXT("FeelerR"), FVector(0.f, -3.f, -14.f), 150.f, 9.f, 3.f);
		return;
	}

	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 62.f));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_KelpChest"), FTransform(FVector(16.f, 0.f, 1.f)));
	Puppet->AddJoint(TEXT("Spine1"), TEXT("Body"), FVector(-8.f, 0.f, 2.f));
	Puppet->AddPiece(TEXT("Spine1"), TEXT("SM_KelpHaunch"), FTransform(FVector(-24.f, 0.f, -2.f)));
	Puppet->AddSpring(TEXT("Spine1"), FVector(-44.f, 0.f, 0.f), 170.f, 15.f, 6.f);

	Puppet->AddJoint(TEXT("Neck"), TEXT("Body"), FVector(38.f, 0.f, 9.f), FRotator(30.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Neck"), TEXT("SM_KelpNeck"), FTransform(FVector(11.f, 0.f, 0.f)));
	Puppet->AddJoint(TEXT("Head"), TEXT("Neck"), FVector(27.f, 0.f, 4.f), FRotator(-34.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Head"), TEXT("SM_KelpHead"), FTransform(FVector(16.f, 0.f, 3.f)));
	Puppet->AddJoint(TEXT("Jaw"), TEXT("Head"), FVector(6.f, 0.f, -6.f));
	Puppet->AddPiece(TEXT("Jaw"), TEXT("SM_KelpJaw"), FTransform(FVector(14.f, 0.f, -3.f)));


	static const FName Legs[4] = { TEXT("Leg1"), TEXT("Leg2"), TEXT("Leg3"), TEXT("Leg4") };
	static const FName Knees[4] = { TEXT("Knee1"), TEXT("Knee2"), TEXT("Knee3"), TEXT("Knee4") };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const bool bFront = Index < 2;
		const float Right = (Index == 0 || Index == 3) ? -1.f : 1.f;           // diagonal pairs trot together
		Puppet->AddJoint(Legs[Index], bFront ? TEXT("Body") : TEXT("Spine1"),
			bFront ? FVector(26.f, 12.f * Right, -4.f) : FVector(-28.f, 11.f * Right, -2.f), FRotator(bFront ? -22.f : 28.f, 0.f, 0.f));
		Puppet->AddPart(Legs[Index], bFront ? TEXT("SM_KelpArm") : TEXT("SM_KelpThigh"), Right < 0.f);
		Puppet->AddJoint(Knees[Index], Legs[Index], FVector(0.f, 0.f, bFront ? -30.f : -32.f), FRotator(bFront ? 28.f : -42.f, 0.f, 0.f));
		Puppet->AddPart(Knees[Index], bFront ? TEXT("SM_KelpFore") : TEXT("SM_KelpShank"), Right < 0.f);
	}

	static const FName Brush = TEXT("SM_KelpTail");
	Puppet->AddJoint(TEXT("Tail1"), TEXT("Spine1"), FVector(-51.f, 0.f, 8.f), FRotator(24.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Tail1"), Brush, FTransform(FVector(-15.f, 0.f, 0.f)));
	Puppet->AddJoint(TEXT("Tail2"), TEXT("Tail1"), FVector(-31.f, 0.f, 0.f), FRotator(-12.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Tail2"), Brush, FTransform(FQuat::Identity, FVector(-13.f, 0.f, 0.f), FVector(0.85f)));
	Puppet->SetRelativeScale3D(FVector(0.78f));                 // young: the joints are those of a grown hound
	Puppet->SetGlow(FLinearColor(0.62f, 0.45f, 0.24f), 0.16f);
}

// The joints of the Lantern Crab. Hers is a cask on the back and one claw much bigger than the other.
void AGloamCompanion::BuildCrab()
{
	using namespace GloamCompanionLocal;
	if (!Puppet) { return; }
	const bool bOwn = !Shape(this, TEXT("SM_NanShell"), TEXT("None")).IsNone();
	Puppet->SetGait(EGloamGait::Crawl, 112.f, RunSpeed());
	Puppet->Style.StepHeight = 13.f;
	Puppet->Style.LeanShare = 0.4f;
	Puppet->Style.ArmRaise = 0.5f;
	Puppet->Style.Twist = 0.3f;
	Puppet->Style.JawOpen = 30.f;
	Puppet->Style.FootWeight = 0.15f;
	Puppet->Style.Loose = 0.3f;

	if (bOwn)
	{
		// The joints her pieces were drawn round (Docs/ART_V4B.md): every pivot is the joint itself.
		static const FGloamRigRow Rows[] =
		{
			{ TEXT("Body"), nullptr, FVector(0.f, 0.f, 40.f), FRotator::ZeroRotator, TEXT("SM_NanShell"), false },
			{ TEXT("HangLamp"), TEXT("Body"), FVector(45.f, 0.f, 64.f), FRotator::ZeroRotator, TEXT("SM_NanLamp"), false },
			{ TEXT("FeelerL"), TEXT("Body"), FVector(39.f, -12.5f, 12.f), FRotator(-8.f, -8.f, -10.f), TEXT("SM_NanEye"), true },
			{ TEXT("ArmL"), TEXT("Body"), FVector(28.f, -32.f, -5.f), FRotator(6.f, -34.f, 0.f), TEXT("SM_NanArm"), true },
			{ TEXT("ClawL"), TEXT("ArmL"), FVector(29.f, 0.f, 0.f), FRotator(2.f, 64.f, 30.f), TEXT("SM_NanHand"), true },
			{ TEXT("PincerL"), TEXT("ClawL"), FVector(15.5f, 0.f, 7.f), FRotator(10.f, 0.f, 0.f), TEXT("SM_NanThumb"), true },
			{ TEXT("FeelerR"), TEXT("Body"), FVector(39.f, 12.5f, 12.f), FRotator(-8.f, 8.f, 10.f), TEXT("SM_NanEye"), false },
			{ TEXT("ArmR"), TEXT("Body"), FVector(28.f, 32.f, -5.f), FRotator(6.f, 34.f, 0.f), TEXT("SM_NanArm"), false },
			{ TEXT("ClawR"), TEXT("ArmR"), FVector(29.f, 0.f, 0.f), FRotator(2.f, -64.f, -42.f), TEXT("SM_NanClaw"), false },
			{ TEXT("PincerR"), TEXT("ClawR"), FVector(24.f, 0.f, 13.f), FRotator(10.f, 0.f, 0.f), TEXT("SM_NanPincer"), false },
			{ TEXT("Leg1"), TEXT("Body"), FVector(16.f, -30.f, -8.f), FRotator(0.f, 28.f, 108.f), TEXT("SM_NanThigh"), true },
			{ TEXT("Knee1"), TEXT("Leg1"), FVector(0.f, 0.f, -29.f), FRotator(0.f, 0.f, -94.f), TEXT("SM_NanShin"), true },
			{ TEXT("Leg2"), TEXT("Body"), FVector(16.f, 30.f, -8.f), FRotator(0.f, -28.f, -108.f), TEXT("SM_NanThigh"), false },
			{ TEXT("Knee2"), TEXT("Leg2"), FVector(0.f, 0.f, -29.f), FRotator(0.f, 0.f, 94.f), TEXT("SM_NanShin"), false },
			{ TEXT("Leg3"), TEXT("Body"), FVector(-4.f, 30.f, -8.f), FRotator(0.f, 0.f, -108.f), TEXT("SM_NanThigh"), false },
			{ TEXT("Knee3"), TEXT("Leg3"), FVector(0.f, 0.f, -29.f), FRotator(0.f, 0.f, 94.f), TEXT("SM_NanShin"), false },
			{ TEXT("Leg4"), TEXT("Body"), FVector(-4.f, -30.f, -8.f), FRotator(0.f, 0.f, 108.f), TEXT("SM_NanThigh"), true },
			{ TEXT("Knee4"), TEXT("Leg4"), FVector(0.f, 0.f, -29.f), FRotator(0.f, 0.f, -94.f), TEXT("SM_NanShin"), true },
			{ TEXT("Leg5"), TEXT("Body"), FVector(-24.f, -30.f, -8.f), FRotator(0.f, -28.f, 108.f), TEXT("SM_NanThigh"), true },
			{ TEXT("Knee5"), TEXT("Leg5"), FVector(0.f, 0.f, -29.f), FRotator(0.f, 0.f, -94.f), TEXT("SM_NanShin"), true },
			{ TEXT("Leg6"), TEXT("Body"), FVector(-24.f, 30.f, -8.f), FRotator(0.f, 28.f, -108.f), TEXT("SM_NanThigh"), false },
			{ TEXT("Knee6"), TEXT("Leg6"), FVector(0.f, 0.f, -29.f), FRotator(0.f, 0.f, 94.f), TEXT("SM_NanShin"), false },
		};
		Rig(*Puppet, Rows);
		Puppet->AddPiece(TEXT("Body"), TEXT("SM_NanCask"), FTransform::Identity);
		Puppet->AddSpring(TEXT("HangLamp"), FVector(0.f, 0.f, -18.f), 60.f, 4.f, 2.f);
		for (const TCHAR* Eye : { TEXT("FeelerL"), TEXT("FeelerR") }) { Puppet->AddSpring(Eye, FVector(0.f, 0.f, 16.f), 190.f, 9.f, 3.f); }
		return;
	}

	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 44.f));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_CrabShell"), FTransform(FVector(0.f, 0.f, 6.f)));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_CrabLantern"), FTransform(FVector(-10.f, 0.f, 24.f)));
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Eye = bLeft ? TEXT("FeelerL") : TEXT("FeelerR");
		Puppet->AddJoint(Eye, TEXT("Body"), FVector(40.f, 14.f * Right, 12.f), FRotator(-14.f, 0.f, -8.f * Right));
		Puppet->AddPart(Eye, TEXT("SM_CrabEye"), bLeft);
		Puppet->AddSpring(Eye, FVector(0.f, 0.f, 24.f), 190.f, 9.f, 4.f);

		const FName Arm = bLeft ? TEXT("ArmL") : TEXT("ArmR");
		const FName Claw = bLeft ? TEXT("ClawL") : TEXT("ClawR");
		const FName Pincer = bLeft ? TEXT("PincerL") : TEXT("PincerR");
		const float Size = bLeft ? 0.75f : 1.3f;                  // the borrowed claws are both the same
		Puppet->AddJoint(Arm, TEXT("Body"), FVector(34.f, 42.f * Right, 0.f), FRotator(4.f, 32.f * Right, 0.f));
		Puppet->AddPiece(Arm, TEXT("SM_CrabArm"), FTransform(FVector(18.f, 0.f, 0.f)), bLeft);
		Puppet->AddJoint(Claw, Arm, FVector(38.f, 0.f, 0.f), FRotator(-6.f, -62.f * Right, 0.f));
		Puppet->AddPiece(Claw, TEXT("SM_CrabClaw"),
			FTransform(FQuat::Identity, FVector(30.f, 0.f, 0.f), FVector(Size)), bLeft);
		Puppet->AddJoint(Pincer, Claw, FVector(27.f, 0.f, 10.f));
		Puppet->AddPiece(Pincer, TEXT("SM_CrabPincer"),
			FTransform(FQuat::Identity, FVector(19.f, 0.f, 3.f), FVector(Size)), bLeft);
	}
	static const FName Legs[6] = { TEXT("Leg1"), TEXT("Leg2"), TEXT("Leg3"), TEXT("Leg4"), TEXT("Leg5"), TEXT("Leg6") };
	static const FName Knees[6] = { TEXT("Knee1"), TEXT("Knee2"), TEXT("Knee3"), TEXT("Knee4"), TEXT("Knee5"), TEXT("Knee6") };
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const int32 Pair = Index / 2;
		const float Right = ((Index % 2 == 0) == (Pair % 2 == 0)) ? -1.f : 1.f;
		const float Fore = 1.f - static_cast<float>(Pair);
		Puppet->AddJoint(Legs[Index], TEXT("Body"), FVector(26.f * Fore - 6.f, 44.f * Right, -6.f), FRotator(0.f, -30.f * Fore * Right, -108.f * Right));
		Puppet->AddPart(Legs[Index], TEXT("SM_CrabThigh"), Right < 0.f);
		Puppet->AddJoint(Knees[Index], Legs[Index], FVector(0.f, 0.f, -39.f), FRotator(0.f, 0.f, 92.f * Right));
		Puppet->AddPart(Knees[Index], TEXT("SM_CrabShin"), Right < 0.f);
	}
	Puppet->SetRelativeScale3D(FVector(1.12f));
	Puppet->SetGlow(FLinearColor(0.60f, 0.52f, 0.34f), 0.14f);
}

void AGloamCompanion::Play(EGloamAct What, float Seconds, float Lands)
{
	if (Figure) { Figure->Act(What, FMath::Max(Seconds, 0.05f), FMath::Clamp(Lands, 0.f, 1.f)); }
	else if (Puppet) { Puppet->Play(EGloamPose::Windup, FMath::Max(Seconds * Lands, 0.05f)); }
}

void AGloamCompanion::Say(EGloamVoice What) const
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	switch (Who)
	{
	case EGloamCompanion::Biscuit:
		// A small dog, not the thing that hunts in the kelp.
		Fx->Cue(What == EGloamVoice::Attack ? EGloamCue::HoundBite : EGloamCue::HoundBark, GetActorLocation(), What == EGloamVoice::Fall ? 0.95f : FMath::FRandRange(1.35f, 1.55f));
		break;
	case EGloamCompanion::OldNan: Fx->Voice(EGloamFoeKind::LanternCrab, What, GetActorLocation()); break;
	case EGloamCompanion::Young:  Fx->Voice(YoungKind().Foe, What, GetActorLocation()); break;
	case EGloamCompanion::Wenna:  Fx->Murmur(EGloamFolk::Orla, GetActorLocation()); break;
	case EGloamCompanion::Isolt:  Fx->Murmur(EGloamFolk::Pell, GetActorLocation()); break;
	case EGloamCompanion::Corvin: Fx->Murmur(EGloamFolk::Tobit, GetActorLocation()); break;
	default: break;
	}
}

FVector AGloamCompanion::HandAt() const
{
	const FVector Out = GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Here = GetActorLocation();
	return FVector(Here.X, Here.Y, 95.0) + Out * 40.0;          // in front of the body: never behind a wall it stands at
}

// ---------------------------------------------------------------- Harm

float AGloamCompanion::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	if (!IsAlong()) { return -1.f; }                            // whoever only stands about is left in peace
	if (UGloamHomeBelow::Blocks(*this)) { return -1.f; }        // Osk's drill
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const int32 Floor = Mode ? FMath::Max(Mode->GetFloorInfo().Floor, 1) : 1;
	const FGloamSheet& Sheet = GloamKitLib::SheetOf(this);
	float Final = Hit.Amount * (1.f - FMath::Clamp(Sheet.DamageCut, 0.f, 0.5f)) * (1.f - GloamRules::ArmourCut(Sheet.Armour + Power.Armour, Floor));
	if (Causer != this) { Final *= Keeps.Care * TakesShare(); }                // what the crab took over arrives whole
	SinceFight = 0.f;
	if (Final > 0.f && Hit.Element == EGloamElement::Ember) { ++Singed; }
	if (Final > 0.f && Hit.Element == EGloamElement::Volt) { ++Jolted; }
	if (StopsShots() && GloamCompanions::IsShot(*this, Hit, Causer)) { Final = 0.f; }
	if (Final >= Health && StandsOnce(Final)) { Final = 0.f; }
	if (Hit.bStatus)
	{
		// The rest of TakeHit would sound as if the hero had been hurt. The look of the blow is done here instead.
		Hit.bStatus = false;
		if (Final > 0.f)
		{
			if (Figure) { Figure->Flash(); }
			if (Puppet) { Puppet->Flash(); }
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				const bool bShell = Who == EGloamCompanion::OldNan;
				Fx->Motes(bShell ? EGloamMote::Chip : EGloamMote::Dust, GetActorLocation(), (GetActorLocation() - Hit.Origin).GetSafeNormal2D(), 5, 200.f, 0.6f, 0.8f);
			}
			if (VoiceRest <= 0.f && GloamCompanions::Row(Who).bAnimal)
			{
				VoiceRest = 1.2f;
				Say(EGloamVoice::Hurt);
			}
		}
	}
	return Final;
}

void AGloamCompanion::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	EndSkills();
	Super::Fall(Causer);
	if (Puppet) { Puppet->Play(EGloamPose::None, 0.1f); }       // sits down by its own means and does not come apart
	Prey.Reset();
	bBlowOn = false;
	BusyLeft = 0.f;
	HelpFor = 0.f;
	HelpShown = 0.f;
	DownFor = 0.f;
	LeaveFor = LureLeft = RushLeft = 0.f;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	RiseLeft = Hero ? GloamErrands::FriendUpSeconds(Hero->Data(), GloamCompanions::DownSeconds) : GloamCompanions::DownSeconds;
	Say(EGloamVoice::Fall);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Dust, GloamKitLib::FeetOf(this), FVector::UpVector, 14, 170.f, 1.f, 1.4f, GloamCompanionLocal::DustTint);
	}
	FGloamDeed Deed;
	Deed.What = EGloamDeed::FriendDown;
	Deed.At = GetActorLocation();
	Deed.Id = FName(*StaticEnum<EGloamCompanion>()->GetNameStringByValue(static_cast<int64>(Who)));
	GloamDeeds::Tell(this, Deed);
	OnDown.Broadcast(*this, true);
}

void AGloamCompanion::GetUp()
{
	if (!bFallen) { return; }
	bFallen = false;
	RiseLeft = 0.f;
	SetMaxHealth(MaxHealth, true);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	StuckFor = 0.f;
	BusyLeft = 0.35f;
	SinceFight = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(GloamKitLib::FeetOf(this), 120.f, 0.4f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 14, 170.f, 1.f);
		Fx->Cue(EGloamCue::LampLit, GetActorLocation(), 1.2f);
	}
	if (GloamCompanions::Row(Who).bAnimal) { Say(EGloamVoice::Alert); }
	FGloamDeed Deed;
	Deed.What = EGloamDeed::FriendUp;
	Deed.At = GetActorLocation();
	Deed.Id = FName(*StaticEnum<EGloamCompanion>()->GetNameStringByValue(static_cast<int64>(Who)));
	GloamDeeds::Tell(this, Deed);
	OnDown.Broadcast(*this, false);
}

void AGloamCompanion::StepDown(float DeltaTime)
{
	RiseLeft -= DeltaTime;
	const AGloamWizard* Me = Master();
	const bool bHelped = Me && Me->IsUp() && FVector::DistSquared2D(Me->GetActorLocation(), GetActorLocation()) < FMath::Square(GloamCompanions::StandByReach);
	HelpFor = bHelped ? HelpFor + DeltaTime : FMath::Max(HelpFor - DeltaTime * 2.f, 0.f);
	HelpShown -= DeltaTime;
	if (bHelped && HelpShown <= 0.f)
	{
		HelpShown = 0.5f;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Ring(GloamKitLib::FeetOf(this), GloamCompanions::StandByReach, 0.5f, EGloamElement::Ember);
			Fx->Motes(EGloamMote::Ember, GloamKitLib::FeetOf(this) + FVector(0.0, 0.0, 20.0), FVector::UpVector, 6, 120.f, 0.8f, 0.8f);
		}
	}
	DownFor += DeltaTime;
	// Nobody dies. Whoever was struck down lies until the fight is over, at the longest as long as before.
	if (RiseLeft <= 0.f || HelpFor >= GloamCompanions::StandBySeconds || (DownFor > 2.f && FightIsOver())) { GetUp(); }
}

// ---------------------------------------------------------------- Blows

bool AGloamCompanion::MayStrike(const AGloamFoe* Foe)
{
	return Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsBuried() && !Foe->IsUnaware() && !Foe->IsEntering() && !Foe->IsActorBeingDestroyed();
}

float AGloamCompanion::Hurt(AGloamFoe* Foe, float Multiple, EGloamElement Element, float Push, bool bStagger, float StaggerPoints)
{
	const AGloamWizard* Me = Master();
	UGloamSpellCaster* From = Me ? Me->GetCaster() : nullptr;
	if (!From || !MayStrike(Foe)) { return 0.f; }
	const FGloamSheet& Sheet = GloamKitLib::SheetOf(this);
	// It belongs to no skill of the hero, so no lens and no path works on it.
	const FGloamCredit Credit(From, EGloamSpell::None);
	FGloamHit Hit;
	Hit.Element = Element;
	Hit.Amount = From->PowerDamage(Multiple, Element) * Power.Damage * DealtScale();
	Hit.bCrit = FMath::FRand() < Sheet.CritChance + Power.CritChance;
	if (Hit.bCrit) { Hit.Amount *= 1.f + Sheet.CritDamage; }
	Hit.Origin = GetActorLocation();
	Hit.PushSpeed = Push;
	Hit.bStagger = bStagger;
	Hit.StaggerExtra = StaggerPoints;
	SinceFight = 0.f;
	From->NoteFight();
	++Blows;
	const float Before = Foe->GetHealth();
	const float Dealt = Foe->TakeHit(Hit, this);                // last: it may end the fight
	DealtAll += FMath::Min(Dealt, Before);
	return Dealt;
}

int32 AGloamCompanion::HurtRound(const FVector& At, float Radius, float Multiple, EGloamElement Element, float Push, bool bStagger, float StaggerPoints)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return 0; }
	// Chosen first: whoever splits off under the blow is not struck by it as well.
	TArray<TWeakObjectPtr<AGloamFoe>, TInlineAllocator<24>> Near;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!MayStrike(Foe)) { continue; }
		const FVector There = Foe->GetActorLocation();
		if (FVector::DistSquared2D(There, At) > FMath::Square(Radius + GloamKitLib::RadiusOf(Foe)) || !GloamKitLib::OpenBetween(this, At, There)) { continue; }
		Near.Add(Foe);
	}
	int32 Count = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Near)
	{
		if (AGloamFoe* Foe = Entry.Get()) { Hurt(Foe, Multiple, Element, Push, bStagger, StaggerPoints); ++Count; }
	}
	return Count;
}

void AGloamCompanion::Strike(AGloamFoe* Foe)
{
	const FGloamCompanionRow& R = GloamCompanions::Row(Who);
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Way = (Foe->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	if (Puppet && !Figure) { Puppet->Play(EGloamPose::Strike, 0.3f); }
	switch (Who)
	{
	case EGloamCompanion::Isolt:
	{
		const bool bWet = WetShots > 0;
		if (bWet) { --WetShots; }
		ThrowHarpoon(Way, R.Blow * Trained.Blow, bWet, false);
		break;
	}
	case EGloamCompanion::Corvin:
	{
		FGloamCompanionThrowPlan Plan;
		Plan.From = HandAt();
		Plan.Way = Way;
		Plan.Speed = 1300.f;
		Plan.Range = R.Reach + 120.f;
		Plan.Multiple = R.Blow * Trained.Blow;
		Plan.Element = EGloamElement::Ember;
		Plan.Mesh = TEXT("SM_FxDart");
		Plan.MeshScale = FVector(1.1f);
		Plan.Glow = 5.f;
		AGloamCompanionThrow::Throw(*this, Plan);
		GloamKitLib::Say(this, EGloamCue::DartCast, HandAt(), 0.75f);
		break;
	}
	case EGloamCompanion::Young: StrikeYoung(Foe, Way); break;
	default:
	{
		const FVector At = GloamKitLib::FeetOf(this) + Way * 70.0 + FVector(0.0, 0.0, FMath::Min(HalfHeight(Who) + 10.f, 80.f));
		if (Fx)
		{
			Fx->Arc(At, Way, R.Reach * 0.8f, 120.f, 0.13f, R.Element);
			Fx->Sparks(At, Way, 4, R.Element);
			if (Who == EGloamCompanion::Wenna) { Fx->Cue(EGloamCue::MaulHit, At, FMath::FRandRange(1.25f, 1.4f)); }
			else if (Who == EGloamCompanion::OldNan) { Fx->Cue(EGloamCue::GuardHit, At, FMath::FRandRange(0.65f, 0.75f)); }
			else { Say(EGloamVoice::Attack); }
		}
		Hurt(Foe, R.Blow * Trained.Blow, R.Element, Who == EGloamCompanion::OldNan ? 160.f : 70.f);
		break;
	}
	}
}

void AGloamCompanion::StepBlow(float DeltaTime)
{
	BlowRest -= DeltaTime;
	if (!bBlowOn) { return; }
	BlowLeft -= DeltaTime;
	if (BlowLeft > 0.f) { return; }
	bBlowOn = false;
	AGloamFoe* Foe = Prey.Get();
	if (MayStrike(Foe) && RoomTo(Foe) < GloamCompanions::Row(Who).Reach + 70.f && Sees(Foe->GetActorLocation())) { Strike(Foe); }
}

// ---------------------------------------------------------------- Mind

AGloamWizard* AGloamCompanion::Master() const { return AGloamWizard::Find(this); }

bool AGloamCompanion::IsRanged() const { return Who == EGloamCompanion::Isolt || Who == EGloamCompanion::Corvin || (Who == EGloamCompanion::Young && YoungKind().bThrows); }

float AGloamCompanion::RunSpeed() const { return Who == EGloamCompanion::Biscuit ? 760.f : Who == EGloamCompanion::Young ? YoungKind().Run : 660.f; }

bool AGloamCompanion::Sees(const FVector& Point) const { return GloamKitLib::OpenBetween(this, GetActorLocation(), Point); }

float AGloamCompanion::RoomTo(const AGloamCreature* Other) const
{
	return Other ? static_cast<float>(FVector::Dist2D(Other->GetActorLocation(), GetActorLocation())) - GloamKitLib::RadiusOf(Other) - GetSimpleCollisionRadius() : 1.0e6f;
}

AGloamFoe* AGloamCompanion::Nearest(const FVector& At, float Reach, TFunctionRef<bool(const AGloamFoe&)> Fits) const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	AGloamFoe* Best = nullptr;
	double Closest = FMath::Square(static_cast<double>(Reach));
	if (!Mode) { return nullptr; }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!MayStrike(Foe)) { continue; }
		const double Gap = FVector::DistSquared2D(Foe->GetActorLocation(), At);
		if (Gap < Closest && Fits(*Foe))
		{
			Closest = Gap;
			Best = Foe;
		}
	}
	return Best;
}

int32 AGloamCompanion::CountNear(const FVector& At, float Reach) const
{
	int32 Count = 0;
	Nearest(At, Reach, [&Count](const AGloamFoe&) { ++Count; return false; });
	return Count;
}

FVector AGloamCompanion::MiddleOfFoes(const FVector& At, float Reach) const
{
	FVector Sum = FVector::ZeroVector;
	int32 Count = 0;
	Nearest(At, Reach, [&Sum, &Count](const AGloamFoe& Foe) { Sum += Foe.GetActorLocation(); ++Count; return false; });
	return Count > 0 ? GloamKitLib::Flat(Sum / Count) : GloamKitLib::Flat(At);
}

void AGloamCompanion::Think()
{
	using namespace GloamCompanionLocal;
	const AGloamWizard* Me = Master();
	if (!Me) { return; }
	const FVector Home = Me->GetActorLocation();
	// What the hero holds with R3 goes first.
	AGloamFoe* Marked = ::Cast<AGloamFoe>(Me->GetLocked());
	bMarked = MayStrike(Marked) && FVector::DistSquared2D(Marked->GetActorLocation(), Home) < FMath::Square(MarkedLeash);
	if (bMarked)
	{
		if (Prey.Get() != Marked) { UnseenFor = 0.f; }
		Prey = Marked;
		return;
	}
	const AGloamFoe* Now = Prey.Get();
	if (MayStrike(Now) && UnseenFor < 1.5f && FVector::DistSquared2D(Now->GetActorLocation(), Home) < FMath::Square(Keeps.Leash * 0.9f)) { return; }
	const bool bHad = Prey.IsValid();
	Prey.Reset();
	UnseenFor = 0.f;
	const FVector Here = GetActorLocation();
	const float Notice = GloamAir::SightOf(Keeps.Notice);          // no better eyes in fog than the hero
	Prey = Nearest(Here, Notice * 2.f, [this, &Home, Notice](const AGloamFoe& Foe)
	{
		return FVector::DistSquared2D(Foe.GetActorLocation(), Home) < FMath::Square(Notice) && RoomTo(&Foe) < Keeps.Own && Sees(Foe.GetActorLocation());
	});
	if (Prey.IsValid() && !bHad && VoiceRest <= 0.f && GloamCompanions::Row(Who).bAnimal)
	{
		VoiceRest = 3.f;
		Say(EGloamVoice::Alert);
	}
}

void AGloamCompanion::Turn(const FVector& Way, float DeltaTime)
{
	if (Way.IsNearlyZero()) { return; }
	const float Yaw = FMath::FixedTurn(static_cast<float>(GetActorRotation().Yaw), static_cast<float>(Way.Rotation().Yaw), 620.f * DeltaTime);
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
	if (Figure) { Figure->SetAim(Way.GetSafeNormal2D()); }
}

void AGloamCompanion::Go(const FVector& Goal, float Speed, float DeltaTime)
{
	const FVector Here = GloamKitLib::FeetOf(this);
	FVector Way = (Goal - Here).GetSafeNormal2D();
	if (!Sees(Goal))
	{
		// Round the corner: the same grid that leads the foes to the hero, and whatever it wants is near the hero.
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		const FVector Flow = Mode && Mode->IsFloorReady() ? Mode->FlowToHero(Here) : FVector::ZeroVector;
		if (!Flow.IsNearlyZero()) { Way = Flow; }
	}
	if (Way.IsNearlyZero()) { return; }
	Way = GloamKitLib::Steer(this, Here, Way, 110.f, Side < 0.f);
	if (HoldsBack(Here, Way))
	{
		Turn(Way, DeltaTime);                                   // it waits at the edge until the blow has landed
		StuckFor = 0.f;
		return;
	}
	GetCharacterMovement()->MaxWalkSpeed = FMath::Max(Speed * SpeedFactor(), 1.f);
	AddMovementInput(Way, 1.f);
	Turn(Way, DeltaTime);
	StuckFor = GetVelocity().SizeSquared2D() < FMath::Square(60.0) && !IsRootedNow() ? StuckFor + DeltaTime : 0.f;
}

void AGloamCompanion::Follow(float DeltaTime)
{
	using namespace GloamCompanionLocal;
	const AGloamWizard* Me = Master();
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector Home = GloamKitLib::FeetOf(Me);
	if (!Sees(Home))
	{
		Go(Home, RunSpeed() + 160.f, DeltaTime);
		return;
	}
	const FVector Speed = Me->GetVelocity();
	const float Pace = static_cast<float>(Speed.Size2D());
	const FVector Goal = Home + PlaceOff;                       // ThinkManners looks for it five times a second
	const float Off = static_cast<float>(FVector::Dist2D(Goal, Here));
	// While the hero stands it does not shuffle about to keep its place.
	if (Off > (IdleFor > 0.4f ? 210.f : 45.f))
	{
		const float Catch = RunSpeed() + (Off > Keeps.HurryAt ? 220.f : 0.f);
		Go(Goal, FMath::Clamp(FMath::Max(Off * 3.2f, Pace), 170.f, FMath::Max(Catch, Pace + 90.f)), DeltaTime);
	}
	else
	{
		StuckFor = 0.f;
		// It looks about by itself: at the hero when it is spoken to, else the way the hero looks.
		if (Pace < 30.f) { Turn(TalkLeft > 0.f ? Home - Here : Me->GetActorForwardVector(), DeltaTime * 0.3f); }
	}
}

void AGloamCompanion::Fight(float DeltaTime)
{
	using namespace GloamCompanionLocal;
	AGloamFoe* Foe = Prey.Get();
	const AGloamWizard* Me = Master();
	const FGloamCompanionRow& R = GloamCompanions::Row(Who);
	const FVector There = GloamKitLib::FeetOf(Foe);
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector Home = GloamKitLib::FeetOf(Me);
	const float Room = RoomTo(Foe);
	const bool bClear = Sees(There);
	UnseenFor = bClear ? 0.f : UnseenFor + DeltaTime;
	const float FromHome = static_cast<float>(FVector::Dist2D(Here, Home));
	if (FromHome > (bMarked ? FMath::Max(MarkedLeash, Keeps.Leash) : Keeps.Leash))
	{
		Follow(DeltaTime);
		return;
	}
	const FVector Way = (There - Here).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	if (bBlowOn)
	{
		Turn(Way, DeltaTime);
		return;                                                 // both feet on the floor for the blow
	}
	if (BlowRest <= 0.f && bClear && Room < R.Reach)
	{
		const float Pace = FMath::Max(Power.Pace, 0.5f);
		bBlowOn = true;
		BlowLeft = BlowLands / Pace;
		BlowRest = R.Every / Pace;
		const EGloamAct Blow = Who == EGloamCompanion::Isolt ? EGloamAct::Throw : Who == EGloamCompanion::Corvin ? EGloamAct::CastOne
			: Dice.FRand() < 0.35f ? EGloamAct::ShieldBash : EGloamAct::SwingA;
		Play(Blow, 0.62f / Pace, BlowLands / 0.62f);
		Turn(Way, DeltaTime * 2.f);
		return;
	}
	if (IsRanged())
	{
		// Stands off, near the hero, with a clear line. Steps back from whoever comes close, but never away from the hero.
		if (!bClear || Room > R.Reach * Keeps.Stand) { Go(There, RunSpeed(), DeltaTime); }
		else if (Room < 230.f)
		{
			const FVector Back = (-Way + (Home - Here).GetSafeNormal2D() * 0.7).GetSafeNormal2D(UE_SMALL_NUMBER, -Way);
			Go(GloamKitLib::Footing(this, Here, Here + Back * 200.0), 420.f, DeltaTime);
			Turn(Way, DeltaTime * 2.f);
		}
		else if (FromHome > Keeps.FromHero) { Go(Home, RunSpeed(), DeltaTime); }
		else
		{
			StuckFor = 0.f;
			Turn(Way, DeltaTime);
		}
		return;
	}
	if (Room > R.Reach * 0.75f || !bClear)
	{
		// Comes in a little to its own side, so that it does not stand between the hero and the foe.
		const float Curve = FMath::Clamp(Room / 700.f, 0.f, 1.f) * 18.f * Side;
		Go(bClear ? Here + FRotator(0.f, Curve, 0.f).RotateVector(Way) * FMath::Min(Room + 20.f, 260.f) : There, RunSpeed(), DeltaTime);
	}
	else
	{
		StuckFor = 0.f;
		Turn(Way, DeltaTime);
	}
}

void AGloamCompanion::Fetch()
{
	using namespace GloamCompanionLocal;
	const AGloamWizard* Me = Master();
	if (!Me) { return; }
	const FVector Home = GloamKitLib::FeetOf(Me);
	// Behind the camera, so that it comes running into the picture instead of appearing in it.
	FVector Look = FRotator(0.f, GloamConst::CameraYaw, 0.f).Vector();
	if (const APlayerController* Player = GetWorld()->GetFirstPlayerController())
	{
		FVector EyeAt;
		FRotator EyeTurn;
		Player->GetPlayerViewPoint(EyeAt, EyeTurn);
		Look = FRotator(0.0, EyeTurn.Yaw, 0.0).Vector();
	}
	FVector Place = Home - Look * JumpBack;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && Mode->IsFloorReady()) { Place = Mode->ClampToFloor(Home, Place); }
	SetActorLocation(FVector(Place.X, Place.Y, Me->GetActorLocation().Z - Me->GetSimpleCollisionHalfHeight() + HalfHeight(Who) + StepUp), false, nullptr,
		ETeleportType::TeleportPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	SetActorRotation(FRotator(0.f, static_cast<float>((Home - Place).Rotation().Yaw), 0.f));
	StuckFor = 0.f;
	LostFor = 0.f;
	UnseenFor = 0.f;
	Prey.Reset();
	bBlowOn = false;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Dust, Place + FVector(0.0, 0.0, 30.0), FVector::UpVector, 10, 160.f, 1.f, 1.4f, DustTint);
	}
}

void AGloamCompanion::Settle(float DeltaTime)
{
	const AGloamWizard* Me = Master();
	const FVector Here = GetActorLocation();
	const bool bNear = Me && FVector::DistSquared2D(Me->GetActorLocation(), Here) < FMath::Square(430.0);
	if (bSits)
	{
		if (bHasWantedYaw) { SetActorRotation(FRotator(0.f, WantedYaw, 0.f)); }
	}
	else if (bNear) { Turn(Me->GetActorLocation() - Here, DeltaTime * 0.35f); }
	else if (bHasWantedYaw) { Turn(FRotator(0.f, WantedYaw, 0.f).Vector(), DeltaTime * 0.35f); }
	if (Figure) { Figure->LookAt(bNear ? Me : nullptr); }

	ActRest -= DeltaTime;
	if (ActRest > 0.f || bSits) { return; }
	ActRest = Dice.FRandRange(5.f, 11.f);
	if (Figure) { Figure->Act(TalkLeft > 0.f ? EGloamAct::Talk : EGloamAct::Fidget, 3.2f, 0.5f); }
	else if (GloamCompanions::Row(Who).bAnimal && bNear && Dice.FRand() < 0.4f) { Say(EGloamVoice::Idle); }
}

// ---------------------------------------------------------------- Each frame

void AGloamCompanion::Animate(float DeltaTime)
{
	// Down, at the fire, or asleep beside the hero who has stood still for a while.
	const bool bAnimal = GloamCompanions::Row(Who).bAnimal;
	const bool bLong = bAnimal && IsAlong() && IdleFor > 5.f && TalkLeft <= 0.f;
	const bool bDownNow = bFallen || bSits || bLong || (Post == EPost::Home && bAnimal && TalkLeft <= 0.f && IdleFor > 3.f);
	Seated = FMath::FInterpTo(Seated, bDownNow ? 1.f : 0.f, DeltaTime, bFallen ? 9.f : 5.f);
	if (Figure)
	{
		Figure->SetPace(FMath::Max(SpeedFactor(), 0.2f));
		if (bDownNow)
		{
			// Long, and begun again a little early, so that nobody stands up in between.
			if (!bRests || ActRest <= 0.f)
			{
				Figure->Act(EGloamAct::Sit, 40.f, 0.5f);
				ActRest = 34.f;
			}
			else if (bFallen) { ActRest -= DeltaTime; }
		}
		else if (bRests) { Figure->StopAct(0.3f); }
		// Nobody sits on air: whoever goes down brings a stool.
		const bool bStool = bFallen;
		if (bStool && !Stool)
		{
			Stool = NewObject<UStaticMeshComponent>(this);
			USceneComponent* Seat = NewObject<USceneComponent>(this);
			Seat->SetupAttachment(GetCapsuleComponent());
			Seat->SetRelativeLocation(FVector(0.0, 0.0, -HalfHeight(Who)));
			Seat->RegisterComponent();
			Stool->SetupAttachment(Seat);
			Stool->SetMobility(EComponentMobility::Movable);
			Stool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Stool->RegisterComponent();
			if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Stool, TEXT("SM_Moor_Seat")); }
		}
		if (Stool && Stool->IsVisible() != bStool) { Stool->SetVisibility(bStool); }
	}
	else if (Puppet)
	{
		Puppet->SetSag(Seated * (Who == EGloamCompanion::Biscuit ? 23.f : Who == EGloamCompanion::OldNan ? 15.f : Who == EGloamCompanion::Young ? HalfNow() * 0.55f : 38.f));
		Puppet->SetTurn(FRotator(Who == EGloamCompanion::Biscuit && !bFallen ? 14.f * Seated : 0.f, 0.f, bFallen && bAnimal ? 10.f * Seated : 0.f));
		const AGloamFoe* Foe = Prey.Get();
		const AGloamWizard* Me = Master();
		if (bFallen || (!Foe && !Me)) { Puppet->ClearLook(); }
		else { Puppet->SetLook(Foe ? Foe->GetActorLocation() : Me->GetActorLocation()); }
	}
	bRests = bDownNow;
}

void AGloamCompanion::Tick(float DeltaTime)
{
	using namespace GloamCompanionLocal;
	Super::Tick(DeltaTime);
	if (Post == EPost::Model || IsActorBeingDestroyed()) { return; }
	const float Step = FMath::Min(DeltaTime, 0.1f);
	TalkLeft = FMath::Max(TalkLeft - Step, 0.f);
	VoiceRest = FMath::Max(VoiceRest - Step, 0.f);
	IdleFor = GetVelocity().SizeSquared2D() < FMath::Square(25.0) ? IdleFor + Step : 0.f;
	if (!IsAlong())
	{
		Settle(Step);
		Animate(Step);
		return;
	}

	const AGloamWizard* Me = Master();
	if (!Me) { return; }                                        // the hero is on the way: the floor has only just been laid
	AlongFor += Step;
	SinceFight += Step;
	for (float& Each : SkillClock) { Each = FMath::Max(Each - Step, 0.f); }
	SideRest -= Step;
	if (GetActorLocation().Z < -160.0) { Fetch(); }             // off the edge of a causeway
	if (bFallen)
	{
		StepDown(Step);
		Animate(Step);
		return;
	}
	if (ShellOwed > 0.f)
	{
		FGloamHit Owed;
		Owed.Amount = ShellOwed;
		Owed.bStatus = false;
		Owed.Origin = GetActorLocation() - GetActorForwardVector() * 10.0;
		ShellOwed = 0.f;
		TakeHit(Owed, this);
		if (bFallen) { return; }
	}
	if (SinceFight > MendAfter) { Heal(MaxHealth * MendShare * Step); }

	ThinkLeft -= Step;
	const bool bThinks = ThinkLeft <= 0.f;
	if (bThinks)
	{
		ThinkLeft = GloamManner::ThinkEvery;
		Think();
		ThinkManners();
		if (Dice.FRand() < 0.2f) { Regear(); }                  // about once a second: nothing here changes in a hurry
	}
	StepSkills(Step);
	StepBlow(Step);
	if (bFallen || IsActorBeingDestroyed()) { return; }

	const float FromHome = static_cast<float>(FVector::Dist2D(GetActorLocation(), Me->GetActorLocation()));
	LostFor = FromHome > LostAt ? LostFor + Step : 0.f;
	if (LostFor > 0.4f || (StuckFor > 1.2f && FromHome > 330.f))
	{
		Fetch();
		Animate(Step);
		return;
	}
	const bool bHunts = MayStrike(Prey.Get()) && Me->IsUp();
	if (bThinks && BusyLeft <= 0.f && !bBlowOn && TrySkills()) { bBlowOn = false; }

	if (StepManners(Step)) {}                                  // on its way out of a warning or a doorway
	else if (BusyLeft > 0.f) { BusyLeft -= Step; }
	else if (RushLeft > 0.f) { StepRush(Step); }
	else if (ShieldLeft > 0.f) { StepShield(Step); }
	else if (HerdLeft > 0.f) { StepHerd(Step); }
	else if (bFetching && !bHunts) { StepFetch(Step); }
	else if (bHunts) { Fight(Step); }
	else { Follow(Step); }
	Animate(Step);
}

FString AGloamCompanion::Report() const
{
	const TCHAR* Now = bFallen ? TEXT("down") : ShieldLeft > 0.f ? TEXT("holds the door") : HerdLeft > 0.f ? TEXT("herds") : bFetching ? TEXT("fetches")
		: Prey.IsValid() ? (bMarked ? TEXT("fights the marked foe") : TEXT("fights")) : TEXT("follows");
	const AGloamWizard* Me = Master();
	return GloamManner::IdOf(Manner).ToString() + FString::Printf(TEXT(" COMPANION %s: %s, health %.0f of %.0f, %.0f cm from the hero, %d blows, %.0f damage, held %.0f, skills %d/%d/%d of %d open, along for %.0f s"),
		*GloamCompanions::Row(Who).Short.ToString(), Now, Health, MaxHealth, Me ? FVector::Dist2D(Me->GetActorLocation(), GetActorLocation()) : -1.0,
		Blows, DealtAll, HeroHeld, SkillsUsed[0], SkillsUsed[1], SkillsUsed[2], SkillsOpen, AlongFor);
}
