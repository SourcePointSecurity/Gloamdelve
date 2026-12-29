#include "GloamWizard.h"
#include "Rules/GloamReach.h"
#include "Rules/GloamCrests.h"
#include "Hero/GloamFamiliar.h"
#include "Hero/GloamGateCrown.h"

#include "Foes/GloamBosses.h"
#include "Foes/GloamCompanion.h"
#include "Foes/GloamFoeHand.h"
#include "Fx/GloamSparks.h"
#include "Hero/GloamBrews.h"
#include "Hero/GloamTradeHands.h"
#include "Hero/GloamCrossHand.h"
#include "Hero/GloamLifeHand.h"
#include "Hero/GloamVowHand.h"
#include "Hero/GloamFeel.h"
#include "Hero/GloamFlow4.h"
#include "Hero/GloamForgeHand.h"
#include "Hero/GloamLens.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamPathsWizard.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSecondHand.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamVisibleGear.h"
#include "GloamAssets.h"
#include "GloamController.h"
#include "Gloamdelve.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamFoe.h"
#include "GloamHero.h"
#include "GloamKit.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamHdProps.h"
#include "World/GloamDailyDive.h"
#include "World/GloamFloorState.h"
#include "World/GloamTell.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"

namespace GloamWizardLocal
{
	constexpr float WalkSpeed = 520.f;          // when the class table has no answer
	constexpr float TonicShare = 0.4f;
	constexpr float TonicSeconds = 1.5f;
	constexpr float AssistDegrees = 14.f;
	constexpr float AssistRange = 1400.f;
	constexpr float LanternCandela = 52.f;      // room lamps are 70
	constexpr float HandCandela = 46.f;
	constexpr float QuietReach = 1500.f;        // no foe awake within this: the hero may be called home
	const FLinearColor LanternColour(1.f, 0.72f, 0.44f);

	// The next floor makes a new hero. It gets up from the floor when the one before it fell.
	bool bGetUp = false;

	FVector Flat(const FVector& At)
	{
		return FVector(At.X, At.Y, 0.0);
	}

	const FGloamClassInfo& ClassRow(const AGloamWizard* Wizard)
	{
		return GloamRules::Class(Wizard->HeroClass());
	}

	float BaseSpeed(const AGloamWizard* Wizard)
	{
		const float Listed = ClassRow(Wizard).MoveSpeed;
		return Listed > 0.f ? Listed : WalkSpeed;
	}

	// How heavily each class treads, 0..1.
	float Tread(EGloamHeroClass Which)
	{
		switch (Which)
		{
		case EGloamHeroClass::Bellwarden:  return 1.f;
		case EGloamHeroClass::Harrier:     return 0.35f;
		case EGloamHeroClass::Wickblade:   return 0.28f;
		case EGloamHeroClass::Clockwright: return 0.6f;
		default:                           return 0.5f;
		}
	}

	// The puppet knows five poses, so each act is given the nearest one.
	EGloamPose PoseFor(EGloamAct What)
	{
		switch (What)
		{
		case EGloamAct::None:       return EGloamPose::None;
		case EGloamAct::SwingA:
		case EGloamAct::SwingB:
		case EGloamAct::SwingC:
		case EGloamAct::HeavySwing:
		case EGloamAct::Slam:
		case EGloamAct::Thrust:
		case EGloamAct::CutA:
		case EGloamAct::CutB:
		case EGloamAct::CutC:
		case EGloamAct::CrossCut:
		case EGloamAct::Flurry:
		case EGloamAct::KeySwing:
		case EGloamAct::Spin:       return EGloamPose::Strike;
		case EGloamAct::Blink:
		case EGloamAct::Dash:
		case EGloamAct::Roll:       return EGloamPose::Dodge;
		case EGloamAct::HurtHeavy:
		case EGloamAct::Stagger:    return EGloamPose::Stagger;
		case EGloamAct::HurtLight:
		case EGloamAct::Drink:
		case EGloamAct::Use:
		case EGloamAct::Rise:       return EGloamPose::None;
		case EGloamAct::Fall:       return EGloamPose::Fall;
		default:                    return EGloamPose::Cast;
		}
	}
}

AGloamWizard::AGloamWizard(const FObjectInitializer& Init)
	: Super(Init)
{
	Team = EGloamTeam::Hero;
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->InitCapsuleSize(32.f, 90.f);
	GetCapsuleComponent()->SetGenerateOverlapEvents(true);

	UCharacterMovementComponent* Walk = GetCharacterMovement();
	Walk->bOrientRotationToMovement = false;                   // UpdateFacing turns the wizard
	Walk->bUseControllerDesiredRotation = false;
	Walk->MaxWalkSpeed = GloamWizardLocal::WalkSpeed;
	// RefreshSpeed sets how fast it starts and stops, because both follow from the speed of the class.
	Walk->MaxAcceleration = GloamWizardLocal::WalkSpeed / GloamFeel::StartSeconds;
	Walk->BrakingDecelerationWalking = GloamWizardLocal::WalkSpeed * GloamFeel::StopPull;
	Walk->GroundFriction = GloamFeel::TurnGrip;
	Walk->bUseSeparateBrakingFriction = true;
	Walk->BrakingFriction = GloamFeel::StopFriction;
	Walk->BrakingFrictionFactor = 1.f;
	Walk->MinAnalogWalkSpeed = 90.f;
	Walk->bEnablePhysicsInteraction = false;

	Boom = CreateDefaultSubobject<UGloamBoom4>(TEXT("Boom"));
	Boom->SetupAttachment(GetCapsuleComponent());
	Boom->SetUsingAbsoluteRotation(true);
	Boom->SetRelativeRotation(FRotator(GloamConst::CameraPitch, GloamConst::CameraYaw, 0.f));
	Boom->TargetArmLength = GloamFeel::ArmLength;
	Boom->bDoCollisionTest = false;
	Boom->bUsePawnControlRotation = false;
	Boom->bEnableCameraLag = true;
	Boom->CameraLagSpeed = 7.5f;
	Boom->CameraLagMaxDistance = 230.f;

	Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
	Eye->SetupAttachment(Boom, USpringArmComponent::SocketName);
	Eye->bUsePawnControlRotation = false;
	Eye->SetFieldOfView(50.f);

	Ears = CreateDefaultSubobject<USceneComponent>(TEXT("Ears"));
	Ears->SetupAttachment(GetCapsuleComponent());
	Ears->SetUsingAbsoluteRotation(true);
	Ears->SetRelativeRotation(FRotator(0.f, GloamConst::CameraYaw, 0.f));

	// Above the head, so the wizard's own shadow stays at the feet.
	LanternLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LanternLight"));
	LanternLight->SetupAttachment(GetCapsuleComponent());
	LanternLight->SetRelativeLocation(FVector(20.0, -20.0, 150.0));
	LanternLight->SetIntensityUnits(ELightUnits::Candelas);
	LanternLight->SetIntensity(GloamWizardLocal::LanternCandela);
	LanternLight->SetLightColor(GloamWizardLocal::LanternColour, false);
	LanternLight->SetAttenuationRadius(1500.f);
	LanternLight->SetSourceRadius(12.f);
	LanternLight->SetCastShadows(true);

	HandLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("HandLight"));
	HandLight->SetupAttachment(GetCapsuleComponent());
	HandLight->SetRelativeLocation(FVector(50.0, 30.0, 40.0));
	HandLight->SetIntensityUnits(ELightUnits::Candelas);
	HandLight->SetIntensity(0.f);
	HandLight->SetAttenuationRadius(620.f);
	HandLight->SetCastShadows(false);
	HandLight->SetVisibility(false);

	WardPivot = CreateDefaultSubobject<USceneComponent>(TEXT("WardPivot"));
	WardPivot->SetupAttachment(GetCapsuleComponent());
	WardShell = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WardShell"));
	WardShell->SetupAttachment(WardPivot);
	WardShell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WardShell->SetGenerateOverlapEvents(false);
	WardShell->SetCanEverAffectNavigation(false);
	WardShell->SetCastShadow(false);
	WardShell->SetVisibility(false);

	Familiar = CreateDefaultSubobject<UGloamFamiliar>(TEXT("Familiar"));
	Familiar->SetupAttachment(GetRootComponent());
	Familiar->SetAbsolute(true,true,true);
	Caster = CreateDefaultSubobject<UGloamSpellCaster>(TEXT("Caster"));
	HandTwo = CreateDefaultSubobject<UGloamSecondHand>(TEXT("SecondHand"));
}

AGloamWizard* AGloamWizard::Find(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return nullptr;
	}
	if (const APlayerController* Player = World->GetFirstPlayerController())
	{
		if (AGloamWizard* Driven = Cast<AGloamWizard>(Player->GetPawn()))
		{
			return Driven;
		}
	}
	TActorIterator<AGloamWizard> It(World);
	return It ? *It : nullptr;
}

// Only the console sets it. A new floor or class makes a new wizard, and a tour must not lose the switch by that.
static bool GloamGodKept = false;

void AGloamWizard::BeginPlay()
{
	Super::BeginPlay();
	bGod = GloamGodKept;
	OnHurt.AddUObject(this, &AGloamWizard::Hurt);
	FaceYaw = GetActorRotation().Yaw;
	BindHero();
	if (DressedAs == EGloamHeroClass::Count)
	{
		DressClass();                                          // no hero yet: stand there as a Wizard
	}
	LastSafe = GetActorLocation();
	Restore();
	UGloamGateCrown::Bind(*this);
}

void AGloamWizard::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamHero* Hero = BoundHero.Get())
	{
		Hero->OnChanged.Remove(HeroHandle);
		Hero->OnLevelUp.Remove(LevelHandle);
	}
	BoundHero.Reset();
	Lock.Drop(this, false);
	ThawPuppets();
	if (Caster)
	{
		Caster->Reset();                                       // pools and darts do not outlive their wizard
	}
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Body

void AGloamWizard::BuildBody()
{
	if (bBodyBuilt || !Puppet)
	{
		return;
	}
	bBodyBuilt = true;

	// The waist is 80 above the floor. Left is -Y.
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.0, 0.0, 80.0));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_WizTorso"));
	Puppet->AddJoint(TEXT("Skirt"), TEXT("Body"), FVector(0.0, 0.0, 5.0));
	Puppet->AddPart(TEXT("Skirt"), TEXT("SM_WizSkirt"));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(2.0, 0.0, 59.0));
	Puppet->AddPart(TEXT("Head"), TEXT("SM_WizHead"));
	Puppet->AddJoint(TEXT("Hood"), TEXT("Head"), FVector(-3.0, 0.0, -3.0));
	Puppet->AddPart(TEXT("Hood"), TEXT("SM_WizHood"));

	Puppet->AddJoint(TEXT("LegL"), NAME_None, FVector(0.0, -12.0, 80.0));
	Puppet->AddPart(TEXT("LegL"), TEXT("SM_WizLeg"), true);
	Puppet->AddJoint(TEXT("LegR"), NAME_None, FVector(0.0, 12.0, 80.0));
	Puppet->AddPart(TEXT("LegR"), TEXT("SM_WizLeg"));

	// Both forearms are held a little forward; the hand joints turn back so that what they hold stands upright.
	Puppet->AddJoint(TEXT("ArmL"), TEXT("Body"), FVector(0.0, -31.0, 55.0), FRotator(18.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("ArmL"), TEXT("SM_WizArm"), true);
	Puppet->AddJoint(TEXT("ArmR"), TEXT("Body"), FVector(0.0, 31.0, 55.0), FRotator(32.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("ArmR"), TEXT("SM_WizArm"));
	Puppet->AddJoint(TEXT("HandL"), TEXT("ArmL"), FVector(4.0, 0.0, -56.0), FRotator(-18.f, 0.f, 0.f));
	Puppet->AddJoint(TEXT("HandR"), TEXT("ArmR"), FVector(4.0, 0.0, -54.0), FRotator(-32.f, 0.f, 0.f));

	Puppet->AddJoint(TEXT("Lantern"), TEXT("Body"), FVector(12.0, -33.0, 4.0));
	Puppet->AddPart(TEXT("Lantern"), TEXT("SM_WizLantern"));
}

void AGloamWizard::FigureOf(EGloamHeroClass Which, FName& Figure, EGloamStance& Stance)
{
	const TCHAR* Usual = TEXT("SK_Wizard");
	Stance = EGloamStance::Staff;
	switch (GloamReach::Parent(Which))
	{
	case EGloamHeroClass::Bellwarden:  Stance = EGloamStance::TwoHanded; Usual = TEXT("SK_Bellwarden"); break;
	case EGloamHeroClass::Harrier:     Stance = EGloamStance::Bow; Usual = TEXT("SK_Harrier"); break;
	case EGloamHeroClass::Wickblade:   Stance = EGloamStance::Knives; Usual = TEXT("SK_Wickblade"); break;
	case EGloamHeroClass::Clockwright: Stance = EGloamStance::OneHanded; Usual = TEXT("SK_Clockwright"); break;
	case EGloamHeroClass::Tidecaller:  Stance = EGloamStance::Staff; Usual = TEXT("SK_Tidecaller"); break;
	case EGloamHeroClass::Ashsmith:    Stance = EGloamStance::TwoHanded; Usual = TEXT("SK_Ashsmith"); break;
	case EGloamHeroClass::Thornkeeper: Stance = EGloamStance::Bow; Usual = TEXT("SK_Thornkeeper"); break;
	case EGloamHeroClass::Stormrunner: Stance = EGloamStance::Knives; Usual = TEXT("SK_Stormrunner"); break;
	case EGloamHeroClass::Gravebinder: Stance = EGloamStance::Staff; Usual = TEXT("SK_Gravebinder"); break;
	default: break;
	}
	Figure = GloamRules::Class(Which).BodyMesh;
	if (Figure.IsNone()) { Figure = Usual; }
}

void AGloamWizard::DressClass()
{
	const EGloamHeroClass Now = HeroClass();
	if (Now == DressedAs)
	{
		return;
	}
	const bool bFirst = DressedAs == EGloamHeroClass::Count;
	DressedAs = Now;
	if (bFirst)
	{
		if (UGloamAssets* Assets = UGloamAssets::Get(this))
		{
			Assets->Dress(WardShell, TEXT("SM_FxShell"));
			WardShell->SetCastShadow(false);
			UGloamSpellCaster::Tint(WardShell, GloamElementColour(EGloamElement::Force), 0.35f);
		}
	}

	if (!Body)
	{
		Body = NewObject<UGloamBody>(this);
		Body->SetupAttachment(GetCapsuleComponent());
		Body->SetRelativeLocation(FVector(0.0, 0.0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Body->SetGenerateOverlapEvents(false);
		Body->SetCanEverAffectNavigation(false);
		Body->RegisterComponent();
		AddInstanceComponent(Body);
		Body->OnFootDown.AddUObject(this, &AGloamWizard::FootDown);
	}
	FName Figure;
	EGloamStance Stance = EGloamStance::Staff;
	FigureOf(Now, Figure, Stance);
	// A body that is not there yet borrows the Wizard's: a person in the wrong coat is better than a puppet.
	const FName Spare(Now == EGloamHeroClass::Ashsmith ? TEXT("SK_Bellwarden")
		: Now == EGloamHeroClass::Thornkeeper ? TEXT("SK_Harrier")
		: Now == EGloamHeroClass::Stormrunner ? TEXT("SK_Wickblade") : TEXT("SK_Wizard"));
	bool bDressed = Body->Dress(Figure, Stance);
	if (!bDressed && Figure != Spare)
	{
		UE_LOG(LogGloam, Log, TEXT("No skinned body %s, so the hero borrows %s"), *Figure.ToString(), *Spare.ToString());
		bDressed = Body->Dress(Spare, Stance);
	}
	if (!bDressed)
	{
		UE_LOG(LogGloam, Log, TEXT("No skinned body %s, so the hero is a puppet"), *Figure.ToString());
		Body->DestroyComponent();
		Body = nullptr;
		BuildBody();
	}
	if (Puppet)
	{
		Puppet->SetGait(EGloamGait::Walk, 150.f, GloamWizardLocal::BaseSpeed(this));
		Puppet->SetVisibility(Body == nullptr, true);
		Puppet->SetComponentTickEnabled(Body == nullptr);
	}
	WornStaff = NAME_None;                                     // hang the held things on the new hands
	WornOffhand = NAME_None;
	TintShown = 0;
	DressHands();
}

void AGloamWizard::DressHands()
{
	const UGloamHero* Hero = BoundHero.Get();
	if (!Hero || (!Body && !Puppet))
	{
		return;
	}
	UGloamVisibleGear::Wear(Body, Hero);                       // the armour that is worn, on the body; does nothing for a puppet
	auto MeshOf = [Hero](EGloamSlot Slot)
	{
		const FGloamItem& Item = Hero->Worn(Slot);
		const FGloamItemBase* Base = Item.IsValid() ? GloamRules::FindBase(Item.Base) : nullptr;
		return Base ? GloamHdProps::Held(*Base, Item) : FName();
	};
	const FName Staff = MeshOf(EGloamSlot::Weapon);
	const EGloamRarity Metal[2] = { Hero->Worn(EGloamSlot::Offhand).Rarity, Hero->Worn(EGloamSlot::Weapon).Rarity };
	if (Staff != WornStaff || Metal[1] != WornMetal[1])
	{
		WornStaff = Staff;
		WornMetal[1] = Metal[1];
		if (Body)
		{
			Body->Hold(true, Staff, Metal[1]);
		}
		else
		{
			Puppet->SwapPart(TEXT("HandR"), Staff);
		}
	}
	// One mesh is one knife. In the stance Knives the body puts the second one into the left hand by itself,
	// and what the off-hand slot holds hangs on the belt.
	const FName Offhand = MeshOf(EGloamSlot::Offhand);
	if (Offhand != WornOffhand || Metal[0] != WornMetal[0])
	{
		WornOffhand = Offhand;
		WornMetal[0] = Metal[0];
		if (Body)
		{
			Body->Hold(false, Offhand, Metal[0]);
		}
		else
		{
			Puppet->SwapPart(TEXT("HandL"), Offhand);
		}
	}
}

void AGloamWizard::Perform(EGloamAct What, float Seconds, float Strike)
{
	if (Body)
	{
		Body->Act(What, FMath::Max(Seconds, 0.05f), FMath::Clamp(Strike, 0.f, 1.f));
		return;
	}
	const EGloamPose Pose = GloamWizardLocal::PoseFor(What);
	if (Puppet && Pose != EGloamPose::None)
	{
		Puppet->Play(Pose, FMath::Max(Seconds, 0.05f));
	}
}

FVector AGloamWizard::HandAt(bool bRight) const
{
	const USceneComponent* Point = Body ? Body->HandPoint(bRight) : (Puppet ? Puppet->FindJoint(bRight ? TEXT("HandR") : TEXT("HandL")) : nullptr);
	return Point ? Point->GetComponentLocation() : GetActorLocation() + GetActorForwardVector() * 40.0 + FVector(0.0, 0.0, 20.0);
}

void AGloamWizard::GlowHand(EGloamElement Element, float Strength)
{
	HandColour = GloamElementColour(Element);
	HandGlow = FMath::Clamp(FMath::Max(HandGlow, Strength), 0.f, 1.f);
}

void AGloamWizard::FaceFor(const FVector& Direction, float Seconds)
{
	const FVector Way = Direction.GetSafeNormal2D();
	if (Way.IsNearlyZero() || Seconds <= 0.f || bFallen)
	{
		return;
	}
	FaceWay = Way;
	FaceLeft = Seconds;
	FaceLook = Intent.Look;
	FaceCursor = FVector2D::ZeroVector;
	if (const APlayerController* Player = Cast<APlayerController>(GetController()))
	{
		Player->GetMousePosition(FaceCursor.X, FaceCursor.Y);
	}
}

// Only a stick or a cursor that has moved since counts: a blink behind a foe turns the aim round without the player doing anything.
bool AGloamWizard::AimsElsewhere() const
{
	if (!Intent.bPad)
	{
		FVector2D Now = FVector2D::ZeroVector;
		const APlayerController* Player = Cast<APlayerController>(GetController());
		return Player && Player->GetMousePosition(Now.X, Now.Y) && FVector2D::Distance(Now, FaceCursor) > GloamFeel::FaceMouse;
	}
	if (Intent.Look.IsNearlyZero(0.01))
	{
		return false;
	}
	const FVector Look = Intent.Look.GetSafeNormal2D();
	const bool bMoved = FaceLook.IsNearlyZero(0.01) || (Look | FaceLook.GetSafeNormal2D()) < GloamFeel::FaceElsewhere;
	return bMoved && (Look | FaceWay) < GloamFeel::FaceElsewhere;
}

// ---------------------------------------------------------------- Steps

void AGloamWizard::FootDown(bool bRight, const FVector& At)
{
	const UWorld* World = GetWorld();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!World || !Mode || !Fx || bFallen || bDodging)
	{
		return;
	}
	// Two clips that blend can both report the same foot.
	double& Last = LastStep[bRight ? 1 : 0];
	const double Now = World->GetTimeSeconds();
	if (Now - Last < 0.14)
	{
		return;
	}
	Last = Now;

	const FVector Spot(At.X, At.Y, 2.0);
	const EGloamSurface Ground = Mode->SurfaceAt(Spot);
	const float Pace = FMath::Clamp(static_cast<float>(GetVelocity().Size2D()) / 520.f, 0.f, 1.2f);
	const float Weight = FMath::Clamp(GloamWizardLocal::Tread(HeroClass()) * (0.55f + 0.45f * Pace), 0.f, 1.f);
	Fx->Footstep(Spot, Ground, Weight);

	if (Pace < 0.35f)
	{
		return;
	}
	const FVector Kick = (FVector::UpVector * 0.8 - GetVelocity().GetSafeNormal2D()).GetSafeNormal();
	const int32 More = Weight > 0.7f ? 3 : 0;
	switch (Fx->Underfoot(Ground))
	{
	case EGloamSurface::Water: Fx->Motes(EGloamMote::Splash, Spot, FVector::UpVector, 6 + More * 2, 170.f, 0.55f, 0.8f); break;
	case EGloamSurface::Silt:  Fx->Motes(EGloamMote::Dust, Spot, Kick, 4 + More, 80.f, 0.7f, 1.1f, FLinearColor(0.42f, 0.36f, 0.27f)); break;
	case EGloamSurface::Kelp:  Fx->Motes(EGloamMote::Leaf, Spot, Kick, 1 + More / 3, 90.f, 0.8f, 0.6f); break;
	case EGloamSurface::Glass: Fx->Motes(EGloamMote::Glint, Spot, FVector::UpVector, 2 + More / 3, 90.f, 0.8f, 0.5f); break;
	case EGloamSurface::Salt:  Fx->Motes(EGloamMote::Dust, Spot, Kick, 3 + More, 70.f, 0.7f, 0.8f, FLinearColor(0.82f, 0.80f, 0.76f)); break;
	case EGloamSurface::Snow:  Fx->Motes(EGloamMote::Frost, Spot, Kick, 2 + More / 2, 90.f, 0.7f, 0.6f); break;
	case EGloamSurface::Flesh: break;                 // it only gives
	case EGloamSurface::Metal:
		if (Weight > 0.7f)
		{
			Fx->Motes(EGloamMote::Spark, Spot, Kick, 2, 120.f, 0.8f, 0.4f);
		}
		break;
	default:                   Fx->Motes(EGloamMote::Dust, Spot, Kick, 2 + More, 60.f, 0.7f, 0.7f, FLinearColor(0.38f, 0.40f, 0.42f)); break;
	}
}

void AGloamWizard::StepPuppetFeet(float DeltaTime)
{
	if (Body)
	{
		return;                                                // the body reports its own feet
	}
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	if (Speed < 60.f || !GetCharacterMovement()->IsMovingOnGround())
	{
		StepLeft = 40.f;
		return;
	}
	StepLeft -= Speed * DeltaTime;
	if (StepLeft <= 0.f)
	{
		StepLeft = 75.f + Speed * 0.12f;
		bStepRight = !bStepRight;
		FootDown(bStepRight, FloorPoint() + GetActorRightVector() * (bStepRight ? 12.0 : -12.0));
	}
}

// ---------------------------------------------------------------- A new level

void AGloamWizard::LevelUp(int32 NewLevel)
{
	if (bFallen || LevelGlow > 0.85f)
	{
		return;                                                // several levels at once are one moment
	}
	LevelGlow = 1.f;
	LevelPulse = 0.f;
	const FVector Feet = FloorPoint();
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(GetActorLocation(), 260.f, EGloamElement::Ember, 1.3f);
		Fx->Ring(Feet, 420.f, 0.7f, EGloamElement::Ember);
		if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->LevelUp(FVector(Feet.X, Feet.Y, 0.0)); }
		Fx->Motes(EGloamMote::Star, Feet + FVector(0.0, 0.0, 10.0), FVector::UpVector, 46, 330.f, 0.35f, 1.2f, FLinearColor(1.f, 0.78f, 0.36f));
		Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 28, 420.f, 1.f, 1.f, FLinearColor(1.f, 0.9f, 0.65f));
	}
	GlowHand(EGloamElement::Ember, 1.f);
	Shake(0.35f);
	if (AGloamController* Pad = Cast<AGloamController>(GetController()))
	{
		if (!GloamFlow4::Tell(this, EGloamTell::Level)) { Pad->Rumble(0.6f, 0.35f); }
	}
	if (!Caster->CastRecently() && !bDodging && !bRushing)
	{
		Perform(EGloamAct::CastUp, 1.f, 0.35f);
	}
}

// ---------------------------------------------------------------- The hero behind the body

EGloamHeroClass AGloamWizard::HeroClass() const
{
	const UGloamHero* Hero = BoundHero.Get();
	return Hero ? Hero->HeroClass() : EGloamHeroClass::Wizard;
}

const FGloamSheet& AGloamWizard::SheetNow() const
{
	static const FGloamSheet Blank;
	const UGloamHero* Hero = BoundHero.Get();
	return Hero ? Hero->Sheet() : Blank;
}

void AGloamWizard::BindHero()
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (Hero == BoundHero.Get())
	{
		return;
	}
	if (UGloamHero* Old = BoundHero.Get())
	{
		Old->OnChanged.Remove(HeroHandle);
		Old->OnLevelUp.Remove(LevelHandle);
	}
	BoundHero = Hero;
	if (Hero)
	{
		HeroHandle = Hero->OnChanged.AddUObject(this, &AGloamWizard::HeroChanged);
		LevelHandle = Hero->OnLevelUp.AddUObject(this, &AGloamWizard::LevelUp);
		HeroChanged();
	}
}

void AGloamWizard::HeroChanged()
{
	DressClass();
	Caster->SetHeroClass(HeroClass());
	if (HandTwo) { HandTwo->HeroChanged(); }
	const FGloamSheet& Sheet = SheetNow();
	if (!FMath::IsNearlyEqual(MaxHealth, Sheet.MaxHealth))
	{
		SetMaxHealth(Sheet.MaxHealth, false);
		if (bFallen)
		{
			Health = 0.f;
		}
	}
	if (LastMaxMana > 0.f && !FMath::IsNearlyEqual(LastMaxMana, Sheet.MaxMana))
	{
		Mana *= Sheet.MaxMana / LastMaxMana;
	}
	LastMaxMana = Sheet.MaxMana;
	Mana = FMath::Clamp(Mana, 0.f, Sheet.MaxMana);
	DressHands();
	if (UGloamKit* Kit = Caster->GetKit())
	{
		Kit->SheetChanged();
	}
	if (UGloamKit* Lent = Caster->GetSecondKit()) { Lent->SheetChanged(); }
	RefreshSpeed();
}

void AGloamWizard::RefreshSpeed()
{
	const UGloamKit* Kit = Caster ? Caster->GetKit() : nullptr;
	const float Own = (Kit ? FMath::Clamp(Kit->MoveFactor(), 0.f, 2.f) : UGloamWizardPath::WalkShare(Caster)) * UGloamSecondHand::WalkShare(Caster);
	const float Goal = Caster ? Caster->WalkShare() : 1.f;
	const UWorld* World = GetWorld();
	WalkShare = FMath::FInterpConstantTo(WalkShare, Goal, World ? World->GetDeltaSeconds() : 0.f,
		1.f / (Goal < WalkShare ? GloamFeel::WalkDown : GloamFeel::WalkUp));
	// A kit that slows the hero already means the same slowness, so the two do not multiply.
	const float Share = Own < 1.f ? FMath::Min(Own, WalkShare) : Own * WalkShare;
	const float Full = GloamWizardLocal::BaseSpeed(this) * SheetNow().MoveScale * SpeedFactor() * GloamHeroBonds::SpeedShare(*this);
	UCharacterMovementComponent* Walk = GetCharacterMovement();
	Walk->MaxWalkSpeed = Full * Share * UGloamPowers4::MoveShare(Caster) * GloamLifeWorld::SpeedShare(*this);
	Walk->MaxWalkSpeed *= UGloamForgeHand::MoveShare(Caster);
	Walk->MinAnalogWalkSpeed = FMath::Min(90.f, Walk->MaxWalkSpeed);
	const float Pull = FMath::Max(Full, 150.f);
	// In deep frost he slides: it takes him longer to run and longer to stand.
	Walk->MaxAcceleration = Pull / (GloamFeel::StartSeconds * GloamState::StartShare(this));
	Walk->BrakingDecelerationWalking = Pull * GloamFeel::StopPull / GloamState::StopShare(this);
	if (Body)
	{
		Body->SetPace(SpeedFactor());
	}
}

bool AGloamWizard::HoldsStill() const
{
	const UGloamKit* Kit = Caster ? Caster->GetKit() : nullptr;
	const UGloamKit* Lent = Caster ? Caster->GetSecondKit() : nullptr;
	return bRushing || StillLeft > 0.f || IsRootedNow() || (Kit && Kit->BlocksMove()) || (Lent && Lent->BlocksMove());
}

void AGloamWizard::TickGauge(float DeltaTime)
{
	const FGloamSheet& Sheet = SheetNow();
	if (bFreeMana)
	{
		Mana = Sheet.MaxMana;
	}
	else if (GloamWizardLocal::ClassRow(this).bGaugeStartsEmpty)
	{
		// Nothing comes back by itself. Pressure leaks away once the fight is over, Flow as soon as the blows stop.
		const bool bFlow = HeroClass() == EGloamHeroClass::Wickblade;
		if (bFlow ? Caster->SinceLanded() > GloamFeel::FlowHolds : !Caster->InFight())
		{
			Mana = FMath::Max(Mana - (bFlow ? GloamFeel::FlowDrain : GloamFeel::PressureDrain) * UGloamCrossHand::DrainShare(Caster) * DeltaTime, 0.f);
		}
	}
	else if (Caster->HeldSkill() == EGloamSpell::None)
	{
		Mana = FMath::Min(Mana + Sheet.ManaPerSecond * DeltaTime, Sheet.MaxMana);
	}
}

// ---------------------------------------------------------------- Input

void AGloamWizard::TakeIntent(const FGloamIntent& In)
{
	Intent = In;
	if (!bInputOn || bFallen)
	{
		Intent = FGloamIntent();
		Intent.bPad = In.bPad;
		return;
	}

	RefreshSpeed();
	if (Intent.bLockOn)
	{
		Lock.Press(*this, Intent.Look);
	}
	if (Intent.bDodge)
	{
		// Kept until the dodge is there again, if that is soon. If not, a skill that waits is not thrown away for it.
		const float Rest = FMath::Max(bDodging ? GloamFeel::DodgeSeconds - DodgeTime : 0.f, DodgesReady > 0 ? 0.f : DodgeLeft);
		const float Keep = GloamFlow4::DodgePressed(this, Rest);
		if (Keep > 0.f) { Caster->Memory.NoteDodge(Keep); }
	}
	// At the blow itself the dodge waits two or three frames. While a rush carries the hero the blow is long under way.
	if (Caster->Memory.WantsDodge() && (bRushing || Caster->Casting.Allows(EGloamWish::Dodge)) && TryDodge())
	{
		Caster->Memory.Forget();
	}
	if (!bDodging && !HoldsStill() && !Intent.Move.IsNearlyZero())
	{
		AddMovementInput(Intent.Move.GetSafeNormal2D(), static_cast<float>(Intent.Move.Size2D()));
	}
	if (Intent.bTonic)
	{
		if (TryTonic()) { GloamFlow4::Acted(this, EGloamHand::Tonic); }
		else { GloamFlow4::Refused(this, EGloamHand::Tonic); }
	}
	for (int32 Bit = 0; Bit <= GloamConst::SpellButtons; ++Bit)
	{
		if ((Intent.Pressed & (1u << Bit)) != 0)
		{
			Caster->Press(Bit);
		}
	}
	Intent.Pressed = 0;
	Intent.bDodge = false;
	Intent.bTonic = false;
	Intent.bLockOn = false;
}

void AGloamWizard::SetInputEnabled(bool bEnabled)
{
	bInputOn = bEnabled;
	if (!bEnabled)
	{
		StopEverything();
	}
	else if (GloamWizardLocal::bGetUp)
	{
		GloamWizardLocal::bGetUp = false;
		StillLeft = Body ? 0.7f : 0.f;
		if (Body)
		{
			Perform(EGloamAct::Rise, 1.1f, 0.5f);
		}
	}
}

void AGloamWizard::StopEverything()
{
	const bool bPad = Intent.bPad;
	Intent = FGloamIntent();
	Intent.bPad = bPad;
	if (bDodging)
	{
		EndDodge();
	}
	if (bRushing)
	{
		EndRush();
	}
	if (Caster)
	{
		Caster->Memory.Forget();
		Caster->Interrupt();
	}
	FaceLeft = 0.f;
	ConsumeMovementInputVector();
	GetCharacterMovement()->StopMovementImmediately();
}

// ---------------------------------------------------------------- Each frame

void AGloamWizard::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);                                    // statuses and pushes
	Clock += DeltaTime;
	BindHero();

	SafeLeft = FMath::Max(SafeLeft - DeltaTime, 0.f);
	StillLeft = FMath::Max(StillLeft - DeltaTime, 0.f);
	const int32 MostDodges = Caster->HasStone(EGloamKeystone::QuickReel) ? 2 : 1;
	DodgesReady = FMath::Min(DodgesReady, MostDodges);
	if (DodgesReady < MostDodges)
	{
		DodgeLeft = FMath::Max(DodgeLeft - DeltaTime, 0.f);
		if (DodgeLeft <= 0.f)
		{
			++DodgesReady;
			DodgeTotal = FMath::Max(SheetNow().DodgeCooldown, 0.1f);
			DodgeLeft = DodgesReady < MostDodges ? DodgeTotal : 0.f;
		}
	}
	UpdateFeel(DeltaTime);
	UpdateCamera(DeltaTime);
	Familiar->Follow(*this,BoundHero.Get(),DeltaTime,bInputOn);
	if (bFallen)
	{
		return;
	}

	if (bDodging)
	{
		StepDodge(DeltaTime);
	}
	else if (bRushing)
	{
		StepRush(DeltaTime);
	}
	else if (bGhost)
	{
		// Solid again as soon as no foe stands in the same place.
		GhostLeft -= DeltaTime;
		TArray<AGloamCreature*> Touching;
		Caster->Gather(GetActorLocation(), GetCapsuleComponent()->GetScaledCapsuleRadius(), Touching);
		if ((Touching.Num() == 0 && !GloamLifeWorld::WalksThrough(*this)) || GhostLeft <= 0.f)
		{
			SetGhost(false);
		}
	}
	KeepOnFloor();

	TickGauge(DeltaTime);
	StepPuppetFeet(DeltaTime);
	if (TonicLeft > 0.f)
	{
		const float Part = FMath::Min(DeltaTime, TonicLeft);
		TonicLeft -= Part;
		Heal(TonicPerSecond * Part);
	}

	if (bInputOn)
	{
		UpdateAim(DeltaTime);
	}
	if (FaceLeft > 0.f && AimsElsewhere())
	{
		FaceLeft = 0.f;
	}
	if (Body)
	{
		Body->SetAim(FaceLeft > 0.f ? FaceWay : Aim);          // else the chest would turn back at once
	}
	Caster->Step(DeltaTime, bInputOn ? Intent.Held : 0u, bInputOn && !bDodging && !bRushing);
	if (!bFallen)
	{
		UpdateFacing(DeltaTime);
	}
}

void AGloamWizard::KeepOnFloor()
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || !Mode->IsFloorReady())
	{
		return;
	}
	const FVector Here = GetActorLocation();
	if (Here.Z < -250.0)
	{
		UE_LOG(LogGloam, Warning, TEXT("The wizard left the floor at %s and was put back."), *Here.ToCompactString());
		GetCharacterMovement()->StopMovementImmediately();
		SetActorLocation(LastSafe, false, nullptr, ETeleportType::TeleportPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	else if (!bDodging && !bRushing && Mode->IsWalkable(Here) && GetCharacterMovement()->IsMovingOnGround())
	{
		LastSafe = Here;
	}
}

// ---------------------------------------------------------------- Aim

FVector AGloamWizard::FloorPoint() const
{
	return GloamWizardLocal::Flat(GetActorLocation());
}

bool AGloamWizard::ReadCursor(FVector& OutFloor, AActor*& OutFoe) const
{
	OutFoe = nullptr;
	const APlayerController* Player = Cast<APlayerController>(GetController());
	FVector Origin;
	FVector Ray;
	if (!Player || !Player->DeprojectMousePositionToWorld(Origin, Ray) || Ray.Z > -0.05)
	{
		return false;                                          // the cursor is outside the window
	}
	OutFloor = Origin + Ray * (-Origin.Z / Ray.Z);
	OutFloor.Z = 0.0;

	// Tall bodies hide the floor behind them, so a cursor on a body means that foe and not the floor.
	TArray<AGloamCreature*> Found;
	Caster->Gather(GetActorLocation(), 2600.f, Found);
	double Nearest = TNumericLimits<double>::Max();
	for (AGloamCreature* Each : Found)
	{
		const FVector Middle = Each->GetActorLocation();
		const float Radius = Each->GetCapsuleComponent()->GetScaledCapsuleRadius();
		const float Half = FMath::Max(Each->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - Radius, 0.f);
		FVector OnRay;
		FVector OnBody;
		FMath::SegmentDistToSegmentSafe(Origin, OutFloor, Middle - FVector(0.0, 0.0, Half), Middle + FVector(0.0, 0.0, Half),
			OnRay, OnBody);
		const double Gap = FVector::Dist(OnRay, OnBody) - Radius;
		if (Gap < 14.0 && Gap < Nearest)
		{
			Nearest = Gap;
			OutFoe = Each;
		}
	}
	return true;
}

AActor* AGloamWizard::AssistTarget(const FVector& Direction, float MaxDegrees) const
{
	if (AActor* Held = GetLocked())
	{
		return Held;
	}
	const FVector From = FloorPoint();
	TArray<AGloamCreature*> Found;
	Caster->Gather(From, GloamWizardLocal::AssistRange, Found);

	AActor* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (AGloamCreature* Each : Found)
	{
		const FVector Gap = GloamWizardLocal::Flat(Each->GetActorLocation()) - From;
		const float Distance = static_cast<float>(Gap.Size());
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(Each);
		if (Distance < 5.f || (Foe && (!Foe->MayBeLocked() || Foe->GetDuty() == EGloamDuty::Peace)))      // no blow goes to people at peace by itself
		{
			continue;
		}
		// Measured to the edge of the body, so that big and near foes are easy to pick.
		const float Radius = Each->GetCapsuleComponent()->GetScaledCapsuleRadius();
		const float Degrees = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>((Gap / Distance) | Direction), -1.f, 1.f)));
		const float Off = FMath::Max(Degrees - FMath::RadiansToDegrees(FMath::Atan2(Radius, Distance)), 0.f);
		if (Off > MaxDegrees)
		{
			continue;
		}
		// The present target is favoured a little, so the aim does not flicker between two foes.
		const float Score = Off / GloamWizardLocal::AssistDegrees + Distance / GloamWizardLocal::AssistRange * 0.4f
			- (Each == AimTarget.Get() ? 0.2f : 0.f);
		if (Score < BestScore && Caster->CanSee(From, Each))
		{
			BestScore = Score;
			Best = Each;
		}
	}
	return Best;
}

AActor* AGloamWizard::GetLocked() const
{
	return Lock.Get();
}

void AGloamWizard::UpdateAim(float DeltaTime)
{
	Lock.Step(*this, Intent.Look, DeltaTime);
	if (const AGloamCreature* Held = Lock.Get())
	{
		// The right stick only flicks to another foe now; it does not steer the aim.
		const FVector Gap = GloamWizardLocal::Flat(Held->GetActorLocation()) - FloorPoint();
		if (Gap.Size() > 5.0)
		{
			Aim = Gap.GetSafeNormal();
			RawAim = Aim;
		}
		AimTarget = Lock.Get();
		CursorPoint = GloamWizardLocal::Flat(Held->GetActorLocation());
		LookHold = Intent.bPad ? GloamFeel::LookSeconds : 0.f;
		return;
	}
	if (!Intent.bPad)
	{
		FVector Floor;
		AActor* Foe = nullptr;
		if (ReadCursor(Floor, Foe))
		{
			CursorPoint = Floor;
			AimTarget = Foe;
			const FVector Gap = GloamWizardLocal::Flat(Foe ? Foe->GetActorLocation() : Floor) - FloorPoint();
			if (Gap.Size() > 25.0)
			{
				Aim = Gap.GetSafeNormal();
				RawAim = Aim;
			}
		}
		LookHold = 0.f;
		return;
	}

	const bool bLooking = !Intent.Look.IsNearlyZero(0.01);
	const bool bWalking = !Intent.Move.IsNearlyZero(0.05);
	bool bSteered = true;
	if (bLooking)
	{
		RawAim = Intent.Look.GetSafeNormal2D();
		LookHold = GloamFeel::LookSeconds;
	}
	else
	{
		LookHold = FMath::Max(LookHold - DeltaTime, 0.f);
		if (LookHold <= 0.f && bWalking)
		{
			RawAim = Intent.Move.GetSafeNormal2D();
		}
		else
		{
			bSteered = false;
		}
	}

	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	const float Help = Game ? FMath::Clamp(Game->GetOptions().AimAssist, 0.f, 1.f) : 1.f;
	AActor* Target = AssistTarget(RawAim, GloamWizardLocal::AssistDegrees * Help);
	AimTarget = Target;
	// A foe just beside the help still draws a little, so that the aim does not jump at the edge. It is no target yet.
	const AActor* Edge = Target || Help <= 0.f || !GloamFlow4::IsOn() ? Target : AssistTarget(RawAim, (GloamWizardLocal::AssistDegrees + GloamFlow4Rules::AimEdge) * Help);
	Aim = GloamFlow4::BendAim(*this, RawAim, Target, Edge, GloamWizardLocal::AssistDegrees * Help, Help, Caster->IsWindingUp(), DeltaTime);
	if (Target)
	{
		if (!bSteered)
		{
			RawAim = Aim;                                      // with both sticks at rest, stay on a foe that moves
		}
	}
}

void AGloamWizard::UpdateFacing(float DeltaTime)
{
	FVector Want = FVector::ZeroVector;
	const bool bCasting = Caster->CastRecently();
	const bool bFaceAim = !Intent.bPad || !Intent.Look.IsNearlyZero(0.01) || LookHold > 0.f || bCasting || GetLocked() != nullptr;
	if (bDodging)
	{
		Want = DodgeDirection;
	}
	else if (bRushing)
	{
		Want = RushDirection;
	}
	else if (FaceLeft > 0.f)
	{
		Want = FaceWay;
	}
	else if (bFaceAim)
	{
		Want = Aim;
	}
	else if (!Intent.Move.IsNearlyZero(0.05))
	{
		Want = Intent.Move;
	}
	if (!Want.IsNearlyZero())
	{
		FaceYaw = static_cast<float>(Want.Rotation().Yaw);
	}

	FaceLeft = FMath::Max(FaceLeft - DeltaTime, 0.f);

	// A critically damped spring: it starts and stops softly and never swings past. Quicker when a blow has to go that way.
	const float Quick = bDodging || bRushing ? GloamFeel::FaceDodge : (bCasting ? GloamFeel::FaceCast : GloamFeel::FaceWalk);
	float Off = FMath::FindDeltaAngleDegrees(FaceYaw, static_cast<float>(GetActorRotation().Yaw));
	GloamFeel::Settle(Off, FaceRate, 0.f, DeltaTime, Quick);
	SetActorRotation(FRotator(0.f, FaceYaw + Off, 0.f));
}

// ---------------------------------------------------------------- Camera

const AGloamBoss* AGloamWizard::EnteringBoss() const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode)
	{
		return nullptr;
	}
	for (const TWeakObjectPtr<AGloamFoe>& Each : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Each.Get();
		if (Foe && Foe->IsEntering() && Foe->IsUp() && Foe->IsAwake())
		{
			if (const AGloamBoss* Boss = Cast<AGloamBoss>(Foe))
			{
				return Boss;
			}
		}
	}
	return nullptr;
}

void AGloamWizard::UpdateCamera(float DeltaTime)
{
	CrowdClock -= DeltaTime;
	if (CrowdClock <= 0.f)
	{
		CrowdClock = 0.25f;
		int32 Near = 0;
		bool bBoss = false;
		if (const AGloamGameMode* Mode = AGloamGameMode::Get(this))
		{
			for (const TWeakObjectPtr<AGloamFoe>& Each : Mode->GetFoes())
			{
				const AGloamFoe* Foe = Each.Get();
				if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsUnaware() && FVector::Dist2D(Foe->GetActorLocation(), GetActorLocation()) < GloamFeel::CrowdReach)
				{
					++Near;
					bBoss |= Foe->IsBoss();
				}
			}
		}
		bStandsBack = GloamFeel::StandsBack(bStandsBack, Near, bBoss);
	}
	const AGloamBoss* Boss = bFallen ? nullptr : EnteringBoss();
	const bool bShows = Boss && Boss->EntranceShare() < GloamFeel::ShowUntil;
	GloamFeel::Settle(CrowdZoom, CrowdRate, bShows ? GloamFeel::ShowBack / GloamFeel::PullBack : bStandsBack ? 1.f : 0.f, DeltaTime, bShows ? GloamFeel::ShowSpring : GloamFeel::PullSpring);

	// With the mouse only walking leads: if the aim did as well, the camera would chase the cursor it moves.
	FVector Lead = FVector::ZeroVector;
	if (!bFallen)
	{
		const FVector Going = GloamWizardLocal::Flat(GetVelocity()).GetClampedToMaxSize(700.0);       // a dodge must not throw the camera
		Lead = Going * (Intent.bPad ? GloamFeel::LeadWalk : GloamFeel::LeadWalkMouse);
		const AActor* Held = GetLocked();
		if (Intent.bPad && (Held || !Intent.Look.IsNearlyZero(0.01) || LookHold > 0.f || Caster->InFight()))
		{
			// With a foe held, never further than half way to it.
			const double Most = Held ? FVector::Dist2D(Held->GetActorLocation(), GetActorLocation()) * 0.5 : GloamFeel::LeadAim;
			Lead += Aim * FMath::Min(Most, static_cast<double>(GloamFeel::LeadAim));
		}
	}
	if (const AGloamGameMode* Mode = AGloamGameMode::Get(this); Mode && Mode->GetFloorInfo().IsMooring())
	{
		Lead += FRotator(0.0, GloamConst::CameraYaw, 0.0).Vector() * GloamFeel::LeadHome;
	}
	// The entrance of a boss: over to it, and home again before it begins to fight. The camera keeps its heading, because
	// the directions of the stick hang on that.
	float Spring = GloamFeel::LeadSpring;
	if (Boss)
	{
		Spring = GloamFeel::ShowSpring;
		if (bShows)
		{
			const FVector Gap = GloamWizardLocal::Flat(Boss->GetActorLocation() - GetActorLocation());
			Lead = (Gap * GloamFeel::ShowPart).GetClampedToMaxSize(GloamFeel::ShowMost);
		}
	}
	UGloamView* View = UGloamView::Get(this);
	const bool bBusy = bDodging || bRushing || Caster->CastRecently() || Intent.Look.Size2D() > 0.3;
	const bool bGuided = View && View->Guide(*this, DeltaTime, Intent.bPad, bBusy, Boss, Boss ? Boss->EntranceShare() : 1.f, Lead, Spring);
	GloamFeel::Settle(CameraLead, LeadRate, Lead, DeltaTime, Spring);
	Boom->TargetOffset = CameraLead;
	Boom->TargetArmLength = GloamFeel::ArmLength * (1.f + GloamFeel::PullBack * CrowdZoom)
		- (bFallen ? 180.f : 0.f) * FMath::Min(FallTime / 1.5f, 1.f);
	if (bGuided)
	{
		Boom->TargetArmLength = GloamFeel::ArmLength * View->ArmScale() - (bFallen ? 180.f : 0.f) * FMath::Min(FallTime / 1.5f, 1.f);
	}
	const FRotator Heading(bGuided ? View->Pitch() : GloamConst::CameraPitch, GloamConst::CameraYaw, 0.f);
	if (!Boom->GetRelativeRotation().Equals(Heading, 0.01))
	{
		Boom->SetRelativeRotation(Heading);
	}
}

// ---------------------------------------------------------------- Slipstep

bool AGloamWizard::TryDodge()
{
	if (!bDodging && !bFallen && DodgesReady <= 0 && GloamLifeWorld::SecondDodge(*this)) { DodgesReady = 1; }      // the mark Twice as quick
	if (bDodging || bFallen || DodgesReady <= 0)
	{
		return false;
	}
	if (GloamVowWorld::Stops(this, EGloamVowAct::Dodge)) { return false; }
	DodgeDirection = Intent.Move.Size2D() > 0.1 ? Intent.Move.GetSafeNormal2D() : Aim;
	if (DodgeDirection.IsNearlyZero())
	{
		DodgeDirection = GetActorForwardVector().GetSafeNormal2D();
	}
	if (bRushing)
	{
		EndRush();
	}
	bDodging = true;
	DodgeTime = 0.f;
	StillLeft = 0.f;
	FaceLeft = 0.f;
	SafeLeft = GloamFeel::DodgeSafe;
	--DodgesReady;
	if (DodgeLeft <= 0.f)
	{
		DodgeTotal = FMath::Max(SheetNow().DodgeCooldown, 0.1f);
		DodgeLeft = DodgeTotal;
	}
	if (!GloamLifeWorld::KeepsHeld(*this)) { Caster->Interrupt(); }
	SetGhost(true);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	// Nothing moves by this while the mode is None, but the body and the foes' aim read it.
	GetCharacterMovement()->Velocity = DodgeDirection * (GloamFeel::DodgeLength / GloamFeel::DodgeSeconds);

	const FVector From = FloorPoint();
	Perform(HeroClass() == EGloamHeroClass::Harrier ? EGloamAct::Roll : EGloamAct::Dash,
		Body ? 0.38f : GloamFeel::DodgeSeconds * 1.25f, 0.4f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::Slipstep, From, FMath::FRandRange(0.96f, 1.05f));
		Fx->Sparks(UGloamSpellCaster::Raised(From), -DodgeDirection, 8, EGloamElement::Force);
		Fx->Motes(EGloamMote::Dust, From, -DodgeDirection + FVector(0.0, 0.0, 0.35), 9, 190.f, 0.55f, 1.3f, FLinearColor(0.4f, 0.42f, 0.44f));
	}
	if (AGloamController* Pad = Cast<AGloamController>(GetController()))
	{
		Pad->Rumble(0.22f, 0.08f);
	}
	GloamFlow4::Acted(this, EGloamHand::Dodge);
	Caster->SlipstepBegan(From);
	GloamGuard::DodgeBegan(*this, From);
	GloamHeroBonds::DodgeBegan(*this);          // shakes off what clings to him
	GloamDeeds::Tell(this, EGloamDeed::Dodge);
	return true;
}

bool AGloamWizard::CarryAlong(const FVector& Stride)
{
	const FVector Old = GetActorLocation();
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && Mode->IsFloorReady())
	{
		// Break what is in the way before the sweep meets it.
		Mode->SmashLine(Old, Old + Stride + Stride.GetSafeNormal2D() * 60.0, 45.f, this);
	}

	bool bFree = true;
	FHitResult Block;
	AddActorWorldOffset(Stride, true, &Block);
	if (Block.bBlockingHit)
	{
		// Slide along the wall with what is left, so that a dodge at a shallow angle is not lost.
		const FVector Side = Block.Normal.GetSafeNormal2D();
		const FVector Rest = FVector::VectorPlaneProject(Stride * (1.f - Block.Time), Side);
		if (!Side.IsNearlyZero() && !Rest.IsNearlyZero())
		{
			AddActorWorldOffset(FVector(Rest.X, Rest.Y, 0.0), true);
		}
		bFree = (Stride.GetSafeNormal2D() | Side) > -0.75;     // straight into it
	}

	// The sweep stops at walls; the grid stops everything else, such as a gap in a wall.
	const FVector Now = GetActorLocation();
	if (Mode && Mode->IsFloorReady() && Mode->IsWalkable(Old) && !Mode->IsWalkable(Now))
	{
		const FVector Held = Mode->ClampToFloor(Old, Now);
		SetActorLocation(FVector(Held.X, Held.Y, Old.Z));
		bFree = false;
	}
	return bFree;
}

void AGloamWizard::StepDodge(float DeltaTime)
{
	// Quick off the mark. It ends at about walking speed instead of at zero, so the run that follows has no hitch.
	auto Share = [](float Time)
	{
		const float Part = FMath::Clamp(Time / GloamFeel::DodgeSeconds, 0.f, 1.f);
		return 0.76f * (1.f - FMath::Square(1.f - Part)) + 0.24f * Part;
	};
	const float Before = Share(DodgeTime);
	DodgeTime += DeltaTime;
	CarryAlong(DodgeDirection * (GloamFeel::DodgeLength * (Share(DodgeTime) - Before)));
	if (bDodging && DodgeTime >= GloamFeel::DodgeSeconds)
	{
		EndDodge();
	}
}

void AGloamWizard::EndDodge()
{
	bDodging = false;
	GhostLeft = 0.6f;
	UCharacterMovementComponent* Walk = GetCharacterMovement();
	if (!bFallen)
	{
		Walk->SetMovementMode(MOVE_Walking);
		// Flow straight into a run instead of starting again from nothing.
		Walk->Velocity = Intent.Move.IsNearlyZero(0.05) ? DodgeDirection * 180.0 : Intent.Move * Walk->MaxWalkSpeed;
	}
}

// ---------------------------------------------------------------- Rush

bool AGloamWizard::Rush(const FVector& Direction, float Length, float Seconds, bool bPassFoes)
{
	const FVector Way = Direction.GetSafeNormal2D();
	if (bFallen || bDodging || Way.IsNearlyZero() || Length <= 0.f || Seconds <= 0.f)
	{
		return false;
	}
	bRushing = true;
	RushTime = 0.f;
	RushSeconds = Seconds;
	RushLength = Length;
	RushDirection = Way;
	StillLeft = 0.f;
	if (bPassFoes)
	{
		SetGhost(true);
	}
	UCharacterMovementComponent* Walk = GetCharacterMovement();
	Walk->StopMovementImmediately();
	Walk->SetMovementMode(MOVE_None);
	Walk->Velocity = RushDirection * (RushLength / RushSeconds);
	return true;
}

bool AGloamWizard::IsRushing() const
{
	return bRushing;
}

void AGloamWizard::StepRush(float DeltaTime)
{
	const float Part = FMath::Min(DeltaTime, RushSeconds - RushTime);
	RushTime += DeltaTime;
	const bool bFree = CarryAlong(RushDirection * (RushLength * FMath::Max(Part, 0.f) / RushSeconds));
	if (bRushing && (!bFree || RushTime >= RushSeconds))
	{
		EndRush();
	}
}

void AGloamWizard::EndRush()
{
	bRushing = false;
	GhostLeft = 0.6f;
	if (!bFallen)
	{
		UCharacterMovementComponent* Walk = GetCharacterMovement();
		Walk->SetMovementMode(MOVE_Walking);
		Walk->Velocity = RushDirection * 220.0;
	}
}

void AGloamWizard::SetGhost(bool bOn)
{
	bGhost = bOn;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, bOn ? ECR_Ignore : ECR_Block);
}

float AGloamWizard::DodgeFraction() const
{
	return DodgesReady <= 0 && DodgeTotal > 0.f ? FMath::Clamp(DodgeLeft / DodgeTotal, 0.f, 1.f) : 0.f;
}

// ---------------------------------------------------------------- Mana, ward and tonics

float AGloamWizard::GetMaxMana() const
{
	return SheetNow().MaxMana;
}

bool AGloamWizard::PayMana(float Cost)
{
	if (bFreeMana || Cost <= 0.f)
	{
		return true;
	}
	if (Mana + 0.01f < Cost)
	{
		return false;
	}
	Mana = FMath::Max(Mana - Cost, 0.f);
	return true;
}

void AGloamWizard::GainMana(float Amount)
{
	Mana = FMath::Clamp(Mana + Amount * (Amount > 0.f ? GloamLifeWorld::GaugeShare(*this) : 1.f), 0.f, GetMaxMana());
}

void AGloamWizard::RaiseWard(float Amount)
{
	Ward = FMath::Max(Amount, 0.f);
	WardFull = FMath::Max(Ward, 1.f);
	WardPulse = 1.f;
	WardShell->SetVisibility(Ward > 0.f);
}

void AGloamWizard::DropWard()
{
	Ward = 0.f;
	WardShell->SetVisibility(false);
}

bool AGloamWizard::TurnsShots() const
{
	const UGloamKit* Kit = Caster ? Caster->GetKit() : nullptr;
	const UGloamKit* Lent = Caster ? Caster->GetSecondKit() : nullptr;
	return (Ward > 0.f && Caster && Caster->WardTurnsShots()) || (Kit && Kit->TurnsShots()) || (Lent && Lent->TurnsShots());
}

void AGloamWizard::AddTonic(int32 Count)
{
	Tonics = FMath::Clamp(Tonics + Count, 0, FMath::Max(Tonics, UGloamHarbour::MostTonics(this)));      // the gift of a road may lie on top
}

bool AGloamWizard::TryTonic()
{
	if (TonicLeft <= 0.f && GloamVowWorld::Stops(this, EGloamVowAct::Tonic)) { return false; }
	if (const int32 Drunk = UGloamTradeHands::Drink(*this); Drunk != 0) { return Drunk > 0; }      // a brew of his own is in the row
	if (FGloamBrews::Drink(*this)) { return true; }
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Tonics <= 0 || TonicLeft > 0.f || Health >= MaxHealth - 0.5f)
	{
		if (Fx)
		{
			Fx->CueUi(EGloamCue::Denied);
		}
		return false;
	}
	--Tonics;
	const float Long = GloamWizardLocal::TonicSeconds + GloamLifeWorld::TonicMore(*this);
	TonicLeft = Long;
	const float Better = (BoundHero.IsValid() ? GloamErrands::TonicScale(BoundHero->Data()) : 1.f) * GloamLifeWorld::TonicShare(*this);
	TonicPerSecond = MaxHealth * GloamWizardLocal::TonicShare * Better / Long;
	if (Fx)
	{
		Fx->Cue(EGloamCue::Tonic, FloorPoint());
		Fx->Sparks(GetActorLocation(), FVector::UpVector, 10, EGloamElement::Ember);
		Fx->Motes(EGloamMote::Bubble, GetActorLocation(), FVector::UpVector, 14, 140.f, 0.6f, 0.9f, FLinearColor(1.f, 0.55f, 0.25f));
	}
	TonicPerSecond *= UGloamForgeHand::TonicShare(Caster);      // before anybody hears of it: "until you drink" still holds for this one
	GlowHand(EGloamElement::Ember, 0.6f);
	GloamDeeds::Tell(this, EGloamDeed::TonicDrunk);
	if (!Caster->CastRecently())
	{
		Perform(EGloamAct::Drink, 0.8f, 0.4f);
	}
	return true;
}

float AGloamWizard::CooldownLeft(EGloamSpell Spell) const
{
	return Caster ? Caster->CooldownLeft(Spell) : 0.f;
}

float AGloamWizard::CooldownFraction(EGloamSpell Spell) const
{
	return Caster ? Caster->CooldownFraction(Spell) : 0.f;
}

bool AGloamWizard::CanAfford(EGloamSpell Spell) const
{
	return Caster && Caster->CanAfford(Spell);
}

// ---------------------------------------------------------------- Harm

float AGloamWizard::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	LastCauser = Causer;
	if (bGod || SafeLeft > 0.f || !CanBeDamaged())             // the last: he stands behind the cover of a floor that is not open yet
	{
		if (SafeLeft > 0.f && Hit.bStatus) { GloamGuard::BlowPassed(*this); }
		Hit.bStatus = false;
		Hit.PushSpeed = 0.f;
		return 0.f;
	}

	// The class first (guards, shares of a blow), then the sheet's own cut, then armour, then what a ward holds.
	if (UGloamKit* Kit = Caster->GetKit())
	{
		const float Before = Hit.Amount;
		Hit.Amount = FMath::Max(Kit->FilterHit(Hit, Causer), 0.f);
		if (Before > 0.f && Hit.Amount <= 0.f)
		{
			return 0.f;
		}
	}
	if (UGloamKit* Lent = Caster->GetSecondKit())
	{
		const float Before = Hit.Amount;
		Hit.Amount = FMath::Max(Lent->FilterHit(Hit, Causer), 0.f);
		if (Before > 0.f && Hit.Amount <= 0.f)
		{
			return 0.f;
		}
	}
	const FGloamSheet& Sheet = SheetNow();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const int32 Floor = Mode ? FMath::Max(Mode->GetFloorInfo().Floor, 1) : 1;
	float Amount = Hit.Amount * (1.f - FMath::Clamp(Sheet.DamageCut, 0.f, 0.5f)) * (1.f - GloamRules::ArmourCut(Sheet.Armour, Floor));
	Amount *= UGloamPowers4::HurtShare(Caster);
	Amount *= GloamLifeWorld::HurtShare(*this, Hit, Causer);
	Amount *= UGloamForgeHand::HurtShare(Caster, &Hit);
	Amount *= GloamCompanions::HeroHarmShare(*this, Hit, Causer, Amount);
	UGloamTradeHands::Suffer(*this, Hit, Causer, Amount);
	if (Ward > 0.f && Amount > 0.f)
	{
		const float Taken = FMath::Min(Ward, Amount);
		Ward -= Taken;
		Amount -= Taken;
		WardPulse = 1.f;
		if (Hit.bStatus) { UGloamCrossHand::WardStruck(*this, Causer); }
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const FVector Toward = (Hit.Origin - GetActorLocation()).GetSafeNormal2D();
			Fx->Sparks(GetActorLocation(), Toward, 5, EGloamElement::Force);
			Fx->Motes(EGloamMote::Glint, GetActorLocation() + Toward * 70.0, Toward, 7, 210.f, 0.7f, 0.8f);
		}
		if (Ward <= 0.01f)
		{
			Caster->WardSpent();
		}
		if (Amount <= 0.01f)
		{
			Amount = 0.f;
			Hit.bStatus = false;                               // a held blow carries nothing through
			Hit.PushSpeed = 0.f;
		}
	}
	return GloamLifeWorld::LastWord(*this, Hit, Causer, Amount);
}

void AGloamWizard::Hurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit)
{
	Caster->AnswerKelp(LastCauser.Get(), Amount, Hit.Element, Hit.bStatus);
	GloamTell::HeroHurt(*this, Amount / FMath::Max(MaxHealth, 1.f), Hit.bStatus);
	if (Hit.bStatus) { UGloamDailyDive::BlowTaken(this); }
	if (!Hit.bStatus)
	{
		return;                                                // burning ticks do not shake the screen
	}
	const float Share = FMath::Clamp(Amount / FMath::Max(MaxHealth, 1.f), 0.f, 1.f);
	Shake(0.2f + Share * 1.5f);
	Caster->NoteFight();
	if (HeroClass() == EGloamHeroClass::Bellwarden)
	{
		GainMana(GloamFeel::PressureWhenHurt);
	}
	if (Body)
	{
		Body->Flash();
	}
	// A graze must not hide the cast it lands in; a blow worth a sixth of the hero always shows.
	const bool bHeavy = Share >= 0.16f;
	const EGloamAct Doing = Body ? Body->Acting() : EGloamAct::None;
	if (!bDodging && !bRushing && StillLeft <= 0.f && Health > 0.01f
		&& (bHeavy ? !Caster->IsWindingUp() : Doing == EGloamAct::None && !Caster->CastRecently()))
	{
		Perform(bHeavy ? EGloamAct::HurtHeavy : EGloamAct::HurtLight, bHeavy ? 0.5f : 0.3f, 0.2f);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector Out = (GetActorLocation() - Hit.Origin).GetSafeNormal2D() + FVector(0.0, 0.0, 0.5);
		Fx->Motes(EGloamMote::Blood, GetActorLocation() + FVector(0.0, 0.0, 20.0), Out, bHeavy ? 14 : 6, 230.f, 0.5f);
	}
	if (GloamImpact::HeroStruck(*this, Hit, Share))
	{
		return;
	}
	if (AGloamController* Pad = Cast<AGloamController>(GetController()))
	{
		Pad->Rumble(0.3f + Share * 2.f, 0.12f + Share * 0.3f);
	}
}

void AGloamWizard::Fall(AActor* Causer)
{
	if (bFallen)
	{
		return;
	}
	StopEverything();
	Caster->Reset();
	SetGhost(false);
	bInputOn = false;
	Lock.Drop(this, false);
	AimTarget.Reset();
	TonicLeft = 0.f;
	FallTime = 0.f;
	GloamWizardLocal::bGetUp = true;
	Super::Fall(Causer);                                       // the puppet falls in there
	if (Body)
	{
		Body->Act(EGloamAct::Fall, 1.5f, 0.5f);
	}

	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::HeroFall, FloorPoint());
	}
	Shake(0.8f);
	if (AGloamController* Pad = Cast<AGloamController>(GetController()))
	{
		Pad->Rumble(0.9f, 0.5f);
	}
	if (AGloamGameMode* Mode = AGloamGameMode::Get(this))
	{
		Mode->HeroFell(this, Causer);
	}
}

void AGloamWizard::Restore()
{
	BindHero();
	const bool bWasFallen = bFallen;
	StopEverything();
	Lock.Drop(this, false);
	ThawPuppets();
	LastCauser.Reset();
	StopGate = FGloamStopGate();
	KickNow = FVector::ZeroVector;
	KickRate = FVector::ZeroVector;
	WalkShare = 1.f;
	bFallen = false;
	if (Caster)
	{
		Caster->Reset();
	}
	SetGhost(false);
	if (bWasFallen)
	{
		// The same wizard may be used again after a fall.
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		if (Puppet)
		{
			Puppet->Play(EGloamPose::None, 0.1f);
		}
		if (Body)
		{
			Body->Undissolve();
			Body->StopAct(0.05f);
			Body->Act(EGloamAct::Rise, 1.f, 0.5f);
			StillLeft = 0.6f;
		}
		GloamWizardLocal::bGetUp = false;
		bInputOn = true;
	}

	const FGloamSheet& Sheet = SheetNow();
	SetMaxHealth(Sheet.MaxHealth, true);
	Mana = GloamWizardLocal::ClassRow(this).bGaugeStartsEmpty ? 0.f : Sheet.MaxMana;
	LastMaxMana = Sheet.MaxMana;
	Tonics = UGloamHarbour::MostTonics(this);
	ClearReactions();
	ChillLeft = 0.f;
	ScorchLeft = 0.f;
	ScorchPerSecond = 0.f;
	JoltLeft = 0.f;
	RootLeft = 0.f;
	WeakLeft = 0.f;
	DodgeLeft = 0.f;
	DodgesReady = 2;                                           // Tick cuts it to what the hero may have
	SafeLeft = 0.f;
	TonicLeft = 0.f;
	ShakeLevel = 0.f;
	LookHold = 0.f;
	LastSafe = GetActorLocation();
	RefreshSpeed();
}

// ---------------------------------------------------------------- Feel

void AGloamWizard::Shake(float Strength)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	const float Scale = Game ? Game->GetOptions().ShakeScale : 1.f;
	ShakeLevel = FMath::Max(ShakeLevel, FMath::Clamp(Strength, 0.f, 1.f) * FMath::Max(Scale, 0.f));
}

// Only the pictures of the hero and of those who were struck hold still. Time runs on, so nothing that is counted ever changes.
void AGloamWizard::HitStop(float Seconds, AGloamCreature* Victim)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	const float Hold = FMath::Clamp(Seconds, 0.f, 0.12f);
	if (Hold <= 0.f || (Game && !Game->GetOptions().bHitStop))
	{
		return;
	}
	const bool bThere = IsValid(Victim);
	const bool bNear = !bThere || FVector::Dist2D(Victim->GetActorLocation(), GetActorLocation()) < GloamFeel::StopReach;
	bool bHeroToo = false;
	if (!StopGate.Ask(Caster ? Caster->BlowNow() : GFrameCounter, Hold, bNear && !bDodging, bHeroToo))
	{
		return;
	}
	if (Body && bHeroToo)
	{
		Body->Freeze(Hold);
	}
	if (!bThere || Victim == this)
	{
		return;
	}
	UGloamBody* Figure = Victim->FindComponentByClass<UGloamBody>();
	if (Figure && Figure->IsDressed())
	{
		Figure->Freeze(Hold);
		return;
	}
	UGloamPuppet* Doll = Victim->GetPuppet();
	if (!Doll)
	{
		return;
	}
	if (FStilled* Held = Stilled.FindByPredicate([Doll](const FStilled& Each) { return Each.Doll.Get() == Doll; }))
	{
		Held->Left = FMath::Max(Held->Left, Hold);
	}
	else if (Doll->IsComponentTickEnabled())
	{
		Doll->SetComponentTickEnabled(false);
		FStilled& One = Stilled.AddDefaulted_GetRef();
		One.Doll = Doll;
		One.Left = Hold;
	}
}

void AGloamWizard::ThawPuppets()
{
	for (const FStilled& Each : Stilled)
	{
		if (UGloamPuppet* Doll = Each.Doll.Get())
		{
			Doll->SetComponentTickEnabled(true);
		}
	}
	Stilled.Reset();
}

void AGloamWizard::KickCamera(const FVector& Direction, float Strength)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	const float Scale = Game ? FMath::Clamp(Game->GetOptions().ShakeScale, 0.f, 2.f) : 1.f;
	const FVector Way = Direction.GetSafeNormal2D();
	// A push of this speed takes the spring exactly KickLength out before it turns round.
	const float Most = GloamFeel::KickLength * UE_EULERS_NUMBER / GloamFeel::KickPeak;
	KickRate = (KickRate + Way * (Most * Scale * FMath::Clamp(Strength, 0.f, 1.f))).GetClampedToMaxSize(Most * FMath::Max(Scale, 0.01f));
}

bool AGloamWizard::MayCallHome() const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || bFallen)
	{
		return false;
	}
	for (const TWeakObjectPtr<AGloamFoe>& Each : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Each.Get();
		if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsUnaware()
			&& FVector::Dist2D(Foe->GetActorLocation(), GetActorLocation()) < GloamWizardLocal::QuietReach)
		{
			return false;
		}
	}
	return true;
}

void AGloamWizard::UpdateFeel(float DeltaTime)
{
	StopGate.Age(DeltaTime);
	for (int32 Index = Stilled.Num() - 1; Index >= 0; --Index)
	{
		if ((Stilled[Index].Left -= DeltaTime) > 0.f)
		{
			continue;
		}
		if (UGloamPuppet* Doll = Stilled[Index].Doll.Get())
		{
			Doll->SetComponentTickEnabled(true);
		}
		Stilled.RemoveAtSwap(Index);
	}

	ShakeLevel = FMath::Max(ShakeLevel - DeltaTime * 2.4f, 0.f);
	const float Swing = ShakeLevel * ShakeLevel * 34.f;
	GloamFeel::Settle(KickNow, KickRate, FVector(0.0), DeltaTime, 2.f * GloamFeel::KickPeak);
	// The socket is turned with the boom, and it is not slowed by the boom's lag, so a kick is felt in the same frame.
	FVector Tremor(0.f, FMath::PerlinNoise1D(Clock * 19.f) * Swing, FMath::PerlinNoise1D(Clock * 19.f + 71.f) * Swing);
	if (const UGloamView* View = UGloamView::Get(this))
	{
		View->Tremble(Boom->GetComponentRotation(), Clock, Swing, Tremor);     // along the blow
	}
	Boom->SocketOffset = Tremor + Boom->GetComponentRotation().UnrotateVector(KickNow);

	FallTime += bFallen ? DeltaTime : 0.f;

	// A new level: the lantern flares, and motes keep rising around the hero for a while.
	if (LevelGlow > 0.f)
	{
		LevelGlow = FMath::Max(LevelGlow - DeltaTime * 0.6f, 0.f);
		LevelPulse -= DeltaTime;
		if (LevelPulse <= 0.f && LevelGlow > 0.15f)
		{
			LevelPulse = 0.12f;
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				const FVector Around = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(30.f, 95.f);
				Fx->Motes(EGloamMote::Glint, FloorPoint() + Around, FVector::UpVector, 4, 210.f, 0.15f, 1.f, FLinearColor(1.f, 0.8f, 0.42f));
			}
		}
	}

	const float Flicker = 1.f + FMath::PerlinNoise1D(Clock * 2.3f) * 0.07f + FMath::PerlinNoise1D(Clock * 9.f + 31.f) * 0.04f;
	LanternLight->SetIntensity(GloamWizardLocal::LanternCandela * Flicker * (bFallen ? 0.35f : 1.f) * (1.f + 2.2f * FMath::Square(LevelGlow)));

	HandGlow = FMath::Max(HandGlow - DeltaTime * 3.6f, 0.f);
	const bool bLit = HandGlow > 0.01f;
	if (HandLight->IsVisible() != bLit)
	{
		HandLight->SetVisibility(bLit);
	}
	if (bLit)
	{
		HandLight->SetWorldLocation(HandAt());
		HandLight->SetLightColor(HandColour, false);
		HandLight->SetIntensity(GloamWizardLocal::HandCandela * HandGlow);
	}

	if (Body)
	{
		const int32 Status = IsScorched() ? 1 : (IsChilled() ? 2 : (IsJolted() ? 3 : 0));
		if (Status != TintShown)
		{
			TintShown = Status;
			static constexpr EGloamElement Shades[] = { EGloamElement::Force, EGloamElement::Ember, EGloamElement::Brine, EGloamElement::Volt };
			Body->SetGlow(GloamElementColour(Shades[Status]), Status > 0 ? 0.35f : 0.f);
		}
	}

	WardPulse = FMath::Max(WardPulse - DeltaTime * 5.f, 0.f);
	if (Ward > 0.f)
	{
		const float Size = 1.95f + 0.2f * FMath::Clamp(Ward / WardFull, 0.f, 1.f) + 0.18f * WardPulse;
		WardPivot->SetRelativeScale3D(FVector(Size));
		WardPivot->SetRelativeRotation(FRotator(0.f, FMath::Fmod(Clock * 25.f, 360.f), 0.f));
	}
}

// ---------------------------------------------------------------- Console commands

#if !UE_BUILD_SHIPPING

struct FGloamWizardCommands
{
	static void God(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamWizard* Wizard = AGloamWizard::Find(World))
		{
			Wizard->bGod = !(Args.Num() > 0 && (Args[0] == TEXT("0") || Args[0] == TEXT("off")));
			GloamGodKept = Wizard->bGod;
			UE_LOG(LogGloam, Display, TEXT("Gloam.God %s"), Wizard->bGod ? TEXT("on") : TEXT("off"));
		}
	}

	static void FreeMana(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamWizard* Wizard = AGloamWizard::Find(World))
		{
			Wizard->bFreeMana = !Wizard->bFreeMana;
			UE_LOG(LogGloam, Display, TEXT("Gloam.Mana %s"), Wizard->bFreeMana ? TEXT("on") : TEXT("off"));
		}
	}

	// Gloam.Learn [rank] [page]: every skill of the hero's class at one rank. Page 2 puts the last two on the first buttons.
	static void Learn(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Learn needs a hero."));
			return;
		}
		const int32 Rank = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, GloamCrests::Limit(150)) : 1;
		const int32 Page = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 1;

		FGloamHeroSave Copy = Hero->Data();
		const EGloamSpell (&Own)[GloamConst::ClassSpellCount] = GloamRules::Class(Copy.HeroClass).Spells;
		Copy.Level = FMath::Max(Copy.Level, 1 + Rank * GloamConst::ClassSpellCount);    // enough points, or loading resets the ranks
		for (const EGloamSpell Spell : Own)
		{
			if (Spell != EGloamSpell::None)
			{
				Copy.SpellRanks.Add(Spell, Rank);
				Copy.Level = FMath::Max(Copy.Level, GloamRules::Spell(Spell).UnlockLevel);
			}
		}
		Copy.Buttons = Page >= 2
			? TArray<EGloamSpell>{ Own[6], Own[7], Own[1], Own[2], Own[3] }
			: TArray<EGloamSpell>{ Own[1], Own[2], Own[3], Own[4], Own[5] };
		Hero->LoadFrom(Copy);
		UE_LOG(LogGloam, Display, TEXT("Gloam.Learn: all skills at rank %d, page %d. This changes the saved hero."), Rank, Page);
	}

	template <typename TEnum>
	static bool ReadName(const FString& Word, TEnum& Out)
	{
		const UEnum* Names = StaticEnum<TEnum>();
		for (int32 Index = 0; Names && Index < GloamCount<TEnum>(); ++Index)
		{
			if (Word.Equals(Names->GetNameStringByValue(Index), ESearchCase::IgnoreCase))
			{
				Out = static_cast<TEnum>(Index);
				return true;
			}
		}
		return false;
	}

	// Gloam.PlayAs <class> [level]: a throw-away hero of that class, on the floor where you stand. The saved hero is let go first.
	static void PlayAs(const TArray<FString>& Args, UWorld* World)
	{
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		EGloamHeroClass Which = EGloamHeroClass::Wizard;
		if (!Game || Args.Num() == 0 || !ReadName(Args[0], Which))
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.PlayAs <hero class> [level]"));
			return;
		}
		if (!Game->CreateHero(TEXT("Tester"), true, Which) || !Game->GetHero())
		{
			return;
		}
		if (Args.Num() > 1)
		{
			FGloamHeroSave Copy = Game->GetHero()->Data();
			const int32 Wanted = FMath::Clamp(FCString::Atoi(*Args[1]), 1, 200);
			Copy.AttributePoints += 3 * FMath::Max(Wanted - Copy.Level, 0);
			Copy.SpellPoints += FMath::Max(Wanted - Copy.Level, 0);
			Copy.Level = Wanted;
			Game->GetHero()->LoadFrom(Copy);
		}
		if (AGloamWizard* Wizard = AGloamWizard::Find(World))
		{
			Wizard->Restore();                                 // binds the new hero
		}
	}

	// Gloam.Keystone <name|all|none>: keystones without the points, for testing.
	static void Keystone(const TArray<FString>& Args, UWorld* World)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Wizard || !Wizard->Caster)
		{
			return;
		}
		TSet<EGloamKeystone>& Mask = Wizard->Caster->DebugStones;
		for (const FString& Word : Args)
		{
			EGloamKeystone Stone = EGloamKeystone::None;
			if (Word.Equals(TEXT("all"), ESearchCase::IgnoreCase))
			{
				for (int32 i=1; i<GloamCount<EGloamKeystone>(); ++i) { Mask.Add(static_cast<EGloamKeystone>(i)); }
			}
			else if (ReadName(Word, Stone))
			{
				if (Stone == EGloamKeystone::None) { Mask.Reset(); } else { Mask.Add(Stone); }
			}
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Keystone known %d"), Mask.Num());
	}

	// Gloam.Cast <spell>: goes off at once, whatever its rank, cost and cooldown.
	static void CastNow(const TArray<FString>& Args, UWorld* World)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		EGloamSpell Spell = EGloamSpell::None;
		if (Wizard && Wizard->Caster && Args.Num() > 0 && ReadName(Args[0], Spell) && Spell != EGloamSpell::None)
		{
			Wizard->Caster->ForceCast(Spell);
		}
	}

	// Gloam.Act <name> [seconds] [strike 0..1]: one move of the body.
	static void Act(const TArray<FString>& Args, UWorld* World)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		EGloamAct What = EGloamAct::None;
		if (Wizard && Args.Num() > 0 && ReadName(Args[0], What))
		{
			Wizard->Perform(What, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 1.f, Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.45f);
		}
	}

	// Gloam.LevelMoment: the light and motes of a new level, without the level.
	static void LevelMoment(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamWizard* Wizard = AGloamWizard::Find(World))
		{
			Wizard->LevelGlow = 0.f;
			Wizard->LevelUp(0);
		}
	}

	// Gloam.Hurt [share of health]: one blow, to see it land.
	static void HurtMe(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamWizard* Wizard = AGloamWizard::Find(World))
		{
			FGloamHit Blow;
			Blow.Amount = Wizard->GetMaxHealth() * (Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.2f);
			Blow.Origin = Wizard->GetActorLocation() + Wizard->GetActorForwardVector() * 100.0;
			Wizard->TakeHit(Blow, nullptr);
			UE_LOG(LogGloam, Display, TEXT("HURT result %.0f of %.0f, standing %d"),
				Wizard->GetHealth(), Wizard->GetMaxHealth(), Wizard->IsUp() ? 1 : 0);
		}
	}

	// Gloam.Rush [length] [seconds]
	static void RushNow(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamWizard* Wizard = AGloamWizard::Find(World))
		{
			Wizard->Rush(Wizard->GetAim(), Args.Num() > 0 ? FCString::Atof(*Args[0]) : 900.f, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.45f, true);
		}
	}

	// Gloam.Power <name|all|none>: Storied powers without the items, for testing.
	static void Power(const TArray<FString>& Args, UWorld* World)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		const UEnum* Names = StaticEnum<EGloamPower>();
		if (!Wizard || !Wizard->Caster || !Names)
		{
			return;
		}
		FGloamPowerMask& Mask = Wizard->Caster->DebugPowers;
		for (const FString& Word : Args)
		{
			if (Word.Equals(TEXT("none"), ESearchCase::IgnoreCase))
			{
				Mask = FGloamPowerMask();
			}
			for (int32 Index = 1; Index < GloamCount<EGloamPower>(); ++Index)
			{
				if (Word.Equals(TEXT("all"), ESearchCase::IgnoreCase) || Word.Equals(Names->GetNameStringByValue(Index), ESearchCase::IgnoreCase))
				{
					Mask.Add(static_cast<EGloamPower>(Index));
				}
			}
		}
		for (int32 Index = 1; Index < GloamCount<EGloamPower>(); ++Index)
		{
			UE_LOG(LogGloam, Display, TEXT("  %s %s"), Mask.Has(static_cast<EGloamPower>(Index)) ? TEXT("[on] ") : TEXT("[off]"),
				*Names->GetNameStringByValue(Index));
		}
	}

	// Gloam.SetPower <name|all|none>: the power of a full set, without the set.
	static void SetPower(const TArray<FString>& Args, UWorld* World)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Wizard || !Wizard->Caster)
		{
			return;
		}
		TSet<EGloamSetPower>& Powers = Wizard->Caster->DebugSets;
		for (const FString& Word : Args)
		{
			EGloamSetPower Which = EGloamSetPower::None;
			if (Word.Equals(TEXT("all"), ESearchCase::IgnoreCase))
			{
				for (int32 I = 1; I < GloamCount<EGloamSetPower>(); ++I) { Powers.Add(static_cast<EGloamSetPower>(I)); }
			}
			else if (ReadName(Word, Which))
			{
				if (Which == EGloamSetPower::None) { Powers.Reset(); }
				else { Powers.Add(Which); }
			}
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.SetPower count %d"), Powers.Num());
	}

	// Gloam.Lens <skill> <lens|none> [quality] [lens] [quality]: sets the lenses of one skill. This changes the saved hero.
	static void SetLens(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		EGloamSpell Spell = EGloamSpell::None;
		FGloamLensRack Rack;
		if (!Hero || Args.Num() < 2 || !ReadName(Args[0], Spell) || Spell == EGloamSpell::None || !ReadName(Args[1], Rack.First.Kind))
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Lens <skill> <lens|none> [quality 1-5] [second lens] [quality 1-5]"));
			return;
		}
		Rack.First.Quality = Args.Num() > 2 ? FMath::Clamp(FCString::Atoi(*Args[2]), 1, GloamConst::LensQualities) : 1;
		if (Args.Num() > 3 && ReadName(Args[3], Rack.Second.Kind))
		{
			Rack.Second.Quality = Args.Num() > 4 ? FMath::Clamp(FCString::Atoi(*Args[4]), 1, GloamConst::LensQualities) : 1;
		}
		FGloamHeroSave Copy = Hero->Data();
		Copy.SetLenses.Add(Spell, Rack);
		Hero->LoadFrom(Copy);
		FGloamLensEffect Effect;
		const int32 Rank = FMath::Max(Hero->RankOf(Spell), 1);
		const FGloamSpellNumbers Now = GloamRules::Tuned(Hero->Data(), Spell, Rank, &Effect);
		UE_LOG(LogGloam, Display, TEXT("Gloam.Lens at rank %d: damage %.2f, cost %.1f, cooldown %.2f, radius %.0f, count %d; echo %.2f, leech %.3f, gather %.0f, shatter %.2f, ward %.3f. A lens that does not fit, or a second one below the rank for it, does nothing."),
			Rank, Now.Damage, Now.Mana, Now.Cooldown, Now.Radius, Now.Count, Effect.EchoChance, Effect.Leech, Effect.Gather, Effect.Shatter, Effect.Ward);
	}

	// Gloam.Lock: the same as R3 or T.
	static void LockNow(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamWizard* Wizard = AGloamWizard::Find(World))
		{
			Wizard->Lock.Press(*Wizard, FVector::ZeroVector);
			UE_LOG(LogGloam, Display, TEXT("Gloam.Lock: %s"), *GetNameSafe(Wizard->GetLocked()));
		}
	}

	// Gloam.Blow [strength 0..1]: the stop, the kick and the rumble of one blow along the aim, without the blow.
	static void BlowNow(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamWizard* Wizard = AGloamWizard::Find(World))
		{
			const float Strength = Args.Num() > 0 ? FMath::Clamp(FCString::Atof(*Args[0]), 0.f, 1.f) : 1.f;
			Wizard->HitStop(Strength > 0.6f ? GloamFeel::StopGreat : GloamFeel::StopHeavy, Cast<AGloamCreature>(Wizard->GetAimTarget()));
			Wizard->KickCamera(Wizard->GetAim(), Strength);
			if (AGloamController* Pad = AGloamController::Find(World))
			{
				Pad->Rumble(0.15f + 0.75f * Strength, 0.06f + 0.16f * Strength);
			}
		}
	}

	// Gloam.Feel: what the hero does right now, in numbers.
	static void FeelNow(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamWizard* Wizard = AGloamWizard::Find(World))
		{
			const UCharacterMovementComponent* Walk = Wizard->GetCharacterMovement();
			UE_LOG(LogGloam, Display, TEXT("Gloam.Feel: speed %.0f of %.0f, start %.0f and stop %.0f cm/s2, cast %s part %d at %.2f of %.2f s, camera lead %.0f back %.2f, home %s"),
				Wizard->GetVelocity().Size2D(), Walk->MaxWalkSpeed, Walk->MaxAcceleration, Walk->BrakingDecelerationWalking,
				*StaticEnum<EGloamSpell>()->GetNameStringByValue(static_cast<int64>(Wizard->Caster->CastingNow())),
				static_cast<int32>(Wizard->Caster->Casting.Part()), Wizard->Caster->Casting.Time, Wizard->Caster->Casting.End,
				Wizard->CameraLead.Size2D(), Wizard->CrowdZoom, Wizard->MayCallHome() ? TEXT("yes") : TEXT("no"));
		}
	}
};

static FAutoConsoleCommandWithWorldAndArgs GloamGodCommand(TEXT("Gloam.God"), TEXT("The hero cannot be hurt, on every floor from now on. Gloam.God 0 ends it."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::God));
static FAutoConsoleCommandWithWorldAndArgs GloamManaCommand(TEXT("Gloam.Mana"), TEXT("Toggles: spells are free."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::FreeMana));
static FAutoConsoleCommandWithWorldAndArgs GloamLearnCommand(TEXT("Gloam.Learn"), TEXT("Gloam.Learn [rank] [page 1 or 2]: all skills of the class at one rank."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::Learn));
static FAutoConsoleCommandWithWorldAndArgs GloamPowerCommand(TEXT("Gloam.Power"), TEXT("Gloam.Power <name|all|none>: Storied powers without items."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::Power));
static FAutoConsoleCommandWithWorldAndArgs GloamPlayAsCommand(TEXT("Gloam.PlayAs"), TEXT("Gloam.PlayAs <hero class> [level]: a throw-away hero."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::PlayAs));
static FAutoConsoleCommandWithWorldAndArgs GloamKeystoneCommand(TEXT("Gloam.Keystone"), TEXT("Gloam.Keystone <name|all|none>: keystones without points."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::Keystone));
static FAutoConsoleCommandWithWorldAndArgs GloamCastCommand(TEXT("Gloam.Cast"), TEXT("Gloam.Cast <spell name>: goes off at once, free."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::CastNow));
static FAutoConsoleCommandWithWorldAndArgs GloamActCommand(TEXT("Gloam.Act"), TEXT("Gloam.Act <name> [seconds] [strike]: one move of the hero's body."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::Act));
static FAutoConsoleCommandWithWorldAndArgs GloamLevelMomentCommand(TEXT("Gloam.LevelMoment"), TEXT("Shows the light and motes of a new level."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::LevelMoment));
static FAutoConsoleCommandWithWorldAndArgs GloamHurtCommand(TEXT("Gloam.Hurt"), TEXT("Gloam.Hurt [share of health]: one blow on the hero."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::HurtMe));
static FAutoConsoleCommandWithWorldAndArgs GloamSetPowerCommand(TEXT("Gloam.SetPower"), TEXT("Gloam.SetPower <name|all|none>: set powers without the set."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::SetPower));
static FAutoConsoleCommandWithWorldAndArgs GloamLensCommand(TEXT("Gloam.Lens"), TEXT("Gloam.Lens <skill> <lens|none> [quality] [second lens] [quality]: changes the saved hero."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::SetLens));
static FAutoConsoleCommandWithWorldAndArgs GloamLockCommand(TEXT("Gloam.Lock"), TEXT("Locks the aim on a foe, or lets go."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::LockNow));
static FAutoConsoleCommandWithWorldAndArgs GloamBlowCommand(TEXT("Gloam.Blow"), TEXT("Gloam.Blow [strength 0..1]: hit stop, camera kick and rumble of one blow."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::BlowNow));
static FAutoConsoleCommandWithWorldAndArgs GloamFeelCommand(TEXT("Gloam.Feel"), TEXT("Logs speed, the part of the cast and the camera."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::FeelNow));
static FAutoConsoleCommandWithWorldAndArgs GloamRushCommand(TEXT("Gloam.Rush"), TEXT("Gloam.Rush [length] [seconds]: carries the hero along the aim."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWizardCommands::RushNow));

#endif
