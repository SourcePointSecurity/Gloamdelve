#include "Hero/GloamLens.h"

#include "Hero/GloamBossFrame.h"
#include "Hero/GloamFeel.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamQuality.h"
#include "World/GloamAtmosphere.h"
#include "World/GloamUsable.h"
#include "GloamController.h"
#include "GloamCreature.h"
#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"

#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"

namespace GloamViewLocal
{
	TAutoConsoleVariable<int32> CameraSwitch(TEXT("Gloam.Look.Camera"), 1,
		TEXT("1: the camera leans toward danger, opens for crowds, closes in on a great fall and shows doors, treasure and regions. 0: as before"));
	TAutoConsoleVariable<int32> ImpactSwitch(TEXT("Gloam.Look.Impact"), 1, TEXT("1: blows have four strengths with layers of their own. 0: as before"));
	TAutoConsoleVariable<int32> MarksSwitch(TEXT("Gloam.Look.FloorMarks"), 1, TEXT("1: scorch, frost, water, ink and cuts are decals. 0: the flat scars as before"));
	TAutoConsoleVariable<int32> RippleSwitch(TEXT("Gloam.Look.Ripple"), 1, TEXT("1: great blows send a ripple through the picture and blur its edges. 0: nothing"));

	constexpr float RippleSeconds = 0.30f;
	constexpr float RippleReach = 0.42f;            // share of the height of the picture
	constexpr float MarkDepth = 26.f;               // cm above and below the floor: feet and low edges, not bodies
	constexpr float MarkEvery = 0.09f;              // seconds between two marks of blows
	constexpr float ShakeWaySeconds = 0.5f;
	constexpr int32 GlowMost = 4;

	const TCHAR* StainNames[] = { TEXT("M_DecalScorch"), TEXT("M_DecalFrost"), TEXT("M_DecalWater"), TEXT("M_DecalInk"), TEXT("M_DecalCut"), TEXT("M_DecalFork") };
	static_assert(UE_ARRAY_COUNT(StainNames) == static_cast<int32>(EGloamStain::Count), "A name for every kind of mark");
	// Wet things lie under burnt ones, and cuts go through all of them.
	constexpr int32 StainOrder[] = { 2, 3, 0, 1, 5, 4 };
	static_assert(UE_ARRAY_COUNT(StainOrder) == static_cast<int32>(EGloamStain::Count), "A place for every kind of mark");

	UMaterialInterface* FindSkin(const TCHAR* Name)
	{
		const FString Package = FString::Printf(TEXT("/Game/Fx/%s"), Name);
		return FPackageName::DoesPackageExist(Package)
			? LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, Name), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	}

	FVector OnGround(const FVector& At) { return FVector(At.X, At.Y, 0.0); }

	// The directions of the picture on the floor.
	FVector UpInPicture() { return FRotator(0.f, GloamConst::CameraYaw, 0.f).Vector(); }

	float Ease(float Share)
	{
		const float X = FMath::Clamp(Share, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}

	// Written by Weigh, read in the same frame by the number and by the flash.
	EGloamForce LastForce = EGloamForce::Light;
	uint64 LastForceFrame = 0;
}

// ---------------------------------------------------------------- Rules

GloamViewRules::FShot GloamViewRules::ShotOf(EGloamShot What)
{
	FShot Out;
	switch (What)
	{
	case EGloamShot::Door:   Out = { 1.3f, 0.75f, 420.f, -0.03f, 0.f }; break;
	case EGloamShot::Chest:  Out = { 1.4f, 0.80f, 440.f, -0.07f, 0.f }; break;
	case EGloamShot::Region: Out = { 2.6f, 0.f, 0.f, 0.18f, PitchMost }; break;
	case EGloamShot::Hatch:  Out = { 1.6f, 0.80f, 480.f, 0.02f, 0.f }; break;
	default: break;
	}
	return Out;
}

float GloamViewRules::ShotCurve(EGloamShot What, float Age, float Seconds)
{
	if (What == EGloamShot::None || Seconds <= 0.f || Age >= Seconds)
	{
		return 0.f;
	}
	if (What == EGloamShot::Region)
	{
		return 1.f - GloamViewLocal::Ease(Age / Seconds);      // it begins far off, while the cover lifts, and comes home
	}
	return FMath::Min(GloamViewLocal::Ease(Age / 0.35f), GloamViewLocal::Ease((Seconds - Age) / 0.45f));
}

float GloamViewRules::Open(int32 FoesNear, bool bBoss)
{
	const float Crowd = OpenCrowd * GloamViewLocal::Ease((FoesNear - 5) / 15.f);
	return bBoss ? FMath::Max(OpenBoss, Crowd) : Crowd;
}

FVector GloamViewRules::Keep(const FVector& Lead, float Arm, bool bEntrance)
{
	const FVector Up = GloamViewLocal::UpInPicture();
	const FVector Right(-Up.Y, Up.X, 0.0);
	const double Far = Lead | Up;
	const double Aside = Lead | Right;
	const float Size = FMath::Clamp(Arm, 0.5f, 2.f);
	const double Tall = Size * (Far > 0.0 ? (bEntrance ? ShowUp : MostUp) : (bEntrance ? ShowDown : MostDown));
	const double Wide = Size * (bEntrance ? ShowSide : MostSide);
	const double Over = FMath::Sqrt(FMath::Square(Far / Tall) + FMath::Square(Aside / Wide));
	return (Up * Far + Right * Aside) / FMath::Max(Over, 1.0);
}

float GloamViewRules::FinishCurve(float Age, float Seconds)
{
	if (Age < 0.f || Seconds <= 0.f || Age >= Seconds)
	{
		return 0.f;
	}
	const float In = FMath::Min(0.12f, Seconds * 0.3f);
	return Age < In ? GloamViewLocal::Ease(Age / In) : 1.f - GloamViewLocal::Ease((Age - In) / (Seconds - In));
}

const GloamViewRules::FForce& GloamViewRules::ForceOf(EGloamForce How)
{
	//                              stop    kick   shake  light  secs   ripple   mark   body  size  life   thump secs   buzz  secs   echo
	static const FForce Rows[] = {
		{ 0.f,    0.f,   0.f,   0.f,   0.f,   0.f,     0.f,   0.4f, 20.f, 0.80f, 0.f,  0.f,   0.f,  0.f,   0.f },
		{ 0.028f, 0.30f, 0.f,   28.f,  0.14f, 0.f,     48.f,  0.7f, 22.f, 0.85f, 0.18f, 0.05f, 0.35f, 0.06f, 0.f },
		{ 0.045f, 0.60f, 0.30f, 85.f,  0.22f, 0.0040f, 92.f,  0.9f, 28.f, 1.00f, 0.60f, 0.10f, 0.30f, 0.14f, 0.f },
		{ 0.075f, 1.00f, 0.60f, 210.f, 0.42f, 0.0085f, 165.f, 1.f,  38.f, 1.25f, 1.f,  0.16f, 0.50f, 0.30f, 0.45f },
	};
	static_assert(UE_ARRAY_COUNT(Rows) == static_cast<int32>(EGloamForce::Count), "A row for every strength");
	return Rows[FMath::Clamp(static_cast<int32>(How), 0, static_cast<int32>(EGloamForce::Count) - 1)];
}

EGloamForce GloamViewRules::StrengthOf(float Share, bool bCrit, bool bHeavy, bool bFellsGreat)
{
	if (bFellsGreat)
	{
		return EGloamForce::Great;
	}
	// The share alone never makes a blow heavy: small foes fall to one stroke, and then every stroke would shake the picture.
	if (bHeavy)
	{
		return EGloamForce::Heavy;
	}
	return bCrit ? (Share > 0.02f ? EGloamForce::Firm : EGloamForce::Light) : EGloamForce::Light;
}

EGloamStain GloamViewRules::StainOf(EGloamElement Element, EGloamBiome Biome, float Dice)
{
	switch (Element)
	{
	case EGloamElement::Ember: return EGloamStain::Scorch;
	case EGloamElement::Volt:  return EGloamStain::Fork;
	case EGloamElement::Brine:
		if (Biome == EGloamBiome::FrostedPumps) { return EGloamStain::Frost; }
		if (Biome == EGloamBiome::InkArchive && Dice > 0.75f) { return EGloamStain::Ink; }
		return Dice < 0.5f ? EGloamStain::Frost : EGloamStain::Water;
	default:
		return Biome == EGloamBiome::InkArchive && Dice > 0.7f ? EGloamStain::Ink : EGloamStain::Cut;
	}
}

float FGloamCalm::Ask(bool bMust)
{
	if (Rest > 0.f && !bMust)
	{
		return 0.f;
	}
	const float Out = bMust ? FMath::Max(1.f / (1.f + Load), 0.6f) : 1.f / (1.f + Load);
	Load += 1.f;
	Rest = Apart;
	return Out;
}

void FGloamCalm::Age(float DeltaTime)
{
	Rest = FMath::Max(Rest - DeltaTime, 0.f);
	Load = FMath::Max(Load - DeltaTime * 1.6f, 0.f);
}

// ---------------------------------------------------------------- Subsystem

UGloamView* UGloamView::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamView>() : nullptr;
}

TStatId UGloamView::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamView, STATGROUP_Tickables);
}

bool UGloamView::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UGloamView::Deinitialize()
{
	TakePictureOff();
	Rig = nullptr;                                             // goes with its world
	Decals.Reset();
	DecalSkins.Reset();
	Glows.Reset();
	Marks.Reset();
	GlowStates.Reset();
	Super::Deinitialize();
}

float UGloamView::Comfort() const
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	return Game ? FMath::Clamp(Game->GetOptions().ShakeScale, 0.f, 1.f) : 1.f;
}

int32 UGloamView::MostMarks()
{
	const int32 Level = GloamQuality::Level();
	return Level <= 0 ? 24 : Level == 1 ? 56 : 96;
}

float UGloamView::MarkSeconds()
{
	const int32 Level = GloamQuality::Level();
	return Level <= 0 ? 14.f : Level == 1 ? 26.f : 40.f;
}

bool UGloamView::Prepare()
{
	if (IsValid(Rig))
	{
		return true;
	}
	UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || !FApp::CanEverRender())
	{
		return false;
	}
	Decals.Reset();
	DecalSkins.Reset();
	Glows.Reset();
	Marks.Reset();
	GlowStates.Reset();

	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Rig = World->SpawnActor<AActor>(Params);
	if (!Rig)
	{
		return false;
	}
	USceneComponent* Root = NewObject<USceneComponent>(Rig);
	Root->SetMobility(EComponentMobility::Movable);
	Rig->SetRootComponent(Root);
	Root->RegisterComponent();
	for (int32 Index = 0; Index < GloamViewLocal::GlowMost; ++Index)
	{
		UPointLightComponent* Glow = NewObject<UPointLightComponent>(Rig);
		Glow->SetMobility(EComponentMobility::Movable);
		Glow->SetupAttachment(Root);
		Glow->SetCastShadows(false);
		Glow->SetIntensityUnits(ELightUnits::Candelas);
		Glow->SetSourceRadius(18.f);
		Glow->SetVolumetricScatteringIntensity(0.4f);
		Glow->SetVisibility(false);
		Glow->RegisterComponent();
		Glows.Add(Glow);
	}
	GlowStates.SetNum(GloamViewLocal::GlowMost);

	if (!bLookedForSkins)
	{
		bLookedForSkins = true;
		for (const TCHAR* Name : GloamViewLocal::StainNames)
		{
			StainBases.Add(GloamViewLocal::FindSkin(Name));
		}
		PictureBase = GloamViewLocal::FindSkin(TEXT("M_FxPicture"));
	}
	return true;
}

void UGloamView::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* World = GetWorld();
	if (!World || World->IsPaused())
	{
		return;
	}
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && !Mode->IsFloorReady())
	{
		WipeFloor();                                           // the floor they lay on is being taken away
	}
	RippleCalm.Age(DeltaTime);
	FlashCalm.Age(DeltaTime);
	KickRest = FMath::Max(KickRest - DeltaTime, 0.f);
	MarkRest = FMath::Max(MarkRest - DeltaTime, 0.f);
	ShakeWayLeft = FMath::Max(ShakeWayLeft - DeltaTime, 0.f);
	TickRumble(DeltaTime);
	TickPicture(DeltaTime);
	if (IsValid(Rig))
	{
		TickGlows(DeltaTime);
		TickMarks(DeltaTime);
	}
}

// ---------------------------------------------------------------- Camera

void UGloamView::Look(const AGloamWizard& Hero, bool bBusy)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector Here = Hero.GetActorLocation();
	int32 Near = 0;
	bool bBoss = false;
	bQuiet = true;
	FVector Pull = FVector::ZeroVector;
	double Weights = 0.0;
	if (Mode)
	{
		for (const TWeakObjectPtr<AGloamFoe>& Each : Mode->GetFoes())
		{
			const AGloamFoe* Foe = Each.Get();
			if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsUnaware())
			{
				continue;
			}
			const FVector Gap = GloamViewLocal::OnGround(Foe->GetActorLocation() - Here);
			const double Far = Gap.Size2D();
			if (Far < GloamFeel::CrowdReach)
			{
				++Near;
				bBoss |= Foe->IsBoss();
			}
			bQuiet &= Far > GloamViewRules::QuietReach;
			// Those close by are seen anyway, and those far away do not matter yet. The ones in between pull.
			const double Weight = FMath::Clamp(Far / 450.0, 0.0, 1.0) * FMath::Clamp((GloamViewRules::DangerReach * (Foe->IsBoss() ? 1.6 : 1.0) - Far) / 500.0, 0.0, 1.0)
				* (Foe->IsBoss() ? 2.2 : Foe->IsElite() ? 1.6 : 1.0);
			Pull += Gap.GetSafeNormal2D() * Weight;
			Weights += Weight;
		}
	}
	OpenWish = GloamViewRules::Open(Near, bBoss);
	bBossNear = bBoss;
	DangerWish = Hero.IsUp() ? Pull / FMath::Max(Weights, 1.0) * (bBoss ? GloamViewRules::DangerBoss : GloamViewRules::DangerMost) : FVector::ZeroVector;
	// The picture shows less of what lies towards the camera, so it leans further that way.
	const FVector Up = GloamViewLocal::UpInPicture();
	const double Toward = DangerWish | Up;
	if (Toward < 0.0)
	{
		DangerWish += Up * Toward * 0.4;
	}
	FrameBoss(Hero, Mode ? Mode->GetBoss() : nullptr);

	Watched.RemoveAllSwap([](FWatched& Each)
	{
		Each.Age += 0.15f;                                     // as often as this runs
		if (!Each.bHadThing)
		{
			return false;
		}
		const AGloamUsable* Usable = ::Cast<AGloamUsable>(Each.Thing.Get());
		return !Each.Thing.IsValid() || (Usable && Each.Age > 1.f && !Usable->CanUse());
	});
	if (ShotNow != EGloamShot::None || ShotRestLeft > 0.f || !bQuiet || bBusy || !Hero.IsUp() || Watched.Num() == 0)
	{
		return;
	}
	for (int32 Index = 0; Index < Watched.Num(); ++Index)
	{
		const FWatched One = Watched[Index];
		const FVector At = One.Thing.IsValid() ? One.Thing->GetActorLocation() : One.At;
		const double Far = FVector::Dist2D(At, Here);
		if (Far > GloamViewRules::ShotReach)
		{
			continue;
		}
		if (Far < 240.0)
		{
			Watched.RemoveAtSwap(Index--);                     // the hero stands in front of it already
			continue;
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamShotSight), false, &Hero);
		if (One.Thing.IsValid())
		{
			Params.AddIgnoredActor(One.Thing.Get());
		}
		FHitResult Block;
		const FVector Eye(Here.X, Here.Y, 70.0);
		// A door is a wall itself, so the look ends a little before it.
		const FVector Goal = FVector(At.X, At.Y, 70.0) - GloamViewLocal::OnGround(At - Here).GetSafeNormal2D() * (One.What == EGloamShot::Door ? 170.0 : 40.0);
		if (GetWorld()->LineTraceSingleByObjectType(Block, Eye, Goal, FCollisionObjectQueryParams(ECC_WorldStatic), Params) && !Block.bStartPenetrating)
		{
			continue;
		}
		Watched.RemoveAtSwap(Index);
		Begin(At, One.What, 0.f);
		return;
	}
}

// The boss of the floor is not one danger among others: he and the hero belong in one picture. See GloamBossFrame.
void UGloamView::FrameBoss(const AGloamWizard& Hero, const AGloamFoe* Boss)
{
	const FVector Here = GloamViewLocal::OnGround(Hero.GetActorLocation());
	const float Taken = Boss && Hero.IsUp() ? GloamBossFrame::Weight(FVector::Dist2D(Boss->GetActorLocation(), Here)) : 0.f;
	if (Taken <= 0.f)
	{
		Framed = 0.f;
		return;
	}
	const FVector There = GloamViewLocal::OnGround(Boss->GetActorLocation());
	FramedAt = Framed > 0.f && FramedBoss.Get() == Boss ? GloamBossFrame::Follow(FramedAt, There) : There;
	FramedBoss = Boss;
	Framed = Taken;
	const float Calm = Comfort();
	const GloamBossFrame::FPictureHold Frame = GloamBossFrame::Of(FramedAt - Here, TallOf(*Boss), OpenWish, false);
	DangerWish = FMath::Lerp(DangerWish, Frame.Lead, Taken);
	OpenWish = FMath::Lerp(OpenWish, FMath::Max(OpenWish, Frame.Open), Taken * Calm);
}

float UGloamView::TallOf(const AGloamFoe& Boss)
{
	return FMath::Clamp(Boss.GetSimpleCollisionHalfHeight() * 2.2f, 260.f, 420.f);
}

void UGloamView::Begin(const FVector& At, EGloamShot What, float Wait)
{
	ShotNow = What;
	ShotAt = GloamViewLocal::OnGround(At);
	ShotAge = -FMath::Max(Wait, 0.f);
	ShotLeave = 0.f;
	ShotTaken = What == EGloamShot::Region ? 1.f : 0.f;
	ShotPatience = 1.5f;
}

void UGloamView::Watch(AActor* Thing, const FVector& At, EGloamShot What)
{
	if (What == EGloamShot::None || GloamViewLocal::CameraSwitch.GetValueOnGameThread() == 0)
	{
		return;
	}
	if (Watched.Num() >= 16)
	{
		Watched.RemoveAt(0);
	}
	FWatched& One = Watched.AddDefaulted_GetRef();
	One.Thing = Thing;
	One.bHadThing = Thing != nullptr;
	One.At = At;
	One.What = What;
}

void UGloamView::Show(const FVector& At, EGloamShot What, float Wait)
{
	// A region is never cut short by a door behind it, but a hatch comes before a door.
	if (What == EGloamShot::None || GloamViewLocal::CameraSwitch.GetValueOnGameThread() == 0
		|| ShotNow == EGloamShot::Region || ShotNow == EGloamShot::Hatch)
	{
		return;
	}
	const float Taken = ShotTaken;
	Begin(At, What, Wait);
	ShotTaken = What == EGloamShot::Region ? 1.f : Taken;
}

void UGloamView::Arrived(EGloamBiome Biome, bool bHome)
{
	WipeFloor();
	// The chests of the new floor have told about themselves already. What belonged to the old one is gone.
	Watched.RemoveAllSwap([](const FWatched& Each) { return !Each.Thing.IsValid(); });
	ShotNow = EGloamShot::None;
	ShotTaken = 0.f;
	ShotRestLeft = GloamViewRules::ShotRest;
	Danger = DangerWish = DangerRate = FVector::ZeroVector;
	OpenNow = OpenRate = OpenWish = 0.f;
	Framed = 0.f;
	FinishAge = 10.f;
	ShakeWayLeft = 0.f;
	const bool bNew = !bAnyFloor || Biome != LastBiome || bHome != bLastHome;
	bAnyFloor = true;
	LastBiome = Biome;
	bLastHome = bHome;
	if (bNew && GloamViewLocal::CameraSwitch.GetValueOnGameThread() != 0)
	{
		Begin(FVector::ZeroVector, EGloamShot::Region, 0.25f);     // the cover takes a moment to lift
	}
}

bool UGloamView::Guide(const AGloamWizard& Hero, float DeltaTime, bool bPad, bool bBusy, const AActor* Entering, float EntranceShare, FVector& Lead, float& Spring)
{
	if (GloamViewLocal::CameraSwitch.GetValueOnGameThread() == 0)
	{
		ArmNow = 1.f;
		ShotNow = EGloamShot::None;
		ShotTaken = 0.f;
		return false;
	}
	const float Calm = Comfort();
	const FVector Here = GloamViewLocal::OnGround(Hero.GetActorLocation());
	ShotRestLeft = FMath::Max(ShotRestLeft - DeltaTime, 0.f);
	LookClock -= DeltaTime;
	if (LookClock <= 0.f)
	{
		LookClock = 0.15f;
		Look(Hero, bBusy);
	}

	// Towards danger. With the mouse only half as much, because the cursor stands on what the camera moves.
	const bool bShows = Entering && EntranceShare < GloamFeel::ShowUntil;
	// A boss is held in full with the mouse too: it is he who moves the camera then and not the cursor, so nothing chases itself.
	const float Whole = FMath::Lerp(bPad ? 1.f : 0.5f, 1.f, Framed);
	const float Lean = Framed > 0.5f ? (bPad ? GloamBossFrame::Spring : GloamBossFrame::SpringMouse) : GloamViewRules::DangerSpring;
	// While a boss makes its entrance the fight's own lean is made ready, so that the camera goes there at once and not home first.
	GloamFeel::Settle(Danger, DangerRate, bShows && Framed <= 0.f ? FVector::ZeroVector : DangerWish * (Calm * Whole), DeltaTime, Lean);
	float OpenGoal = OpenWish;
	if (bShows)
	{
		OpenGoal = GloamViewRules::OpenEntrance;
		if (const AGloamFoe* Great = ::Cast<AGloamFoe>(Entering))
		{
			const GloamBossFrame::FPictureHold Frame = GloamBossFrame::Of(GloamViewLocal::OnGround(Great->GetActorLocation()) - Here, TallOf(*Great), OpenGoal, true);
			Lead = Frame.Lead;
			OpenGoal = Frame.Open;
		}
	}
	else
	{
		Lead = Lead * FMath::Lerp(1.f, GloamBossFrame::OwnLead, Framed * Calm) + Danger;
	}
	GloamFeel::Settle(OpenNow, OpenRate, OpenGoal, DeltaTime, bShows ? 0.4f : GloamViewRules::OpenSpring);

	// A moment for something worth seeing.
	const GloamViewRules::FShot Shot = GloamViewRules::ShotOf(ShotNow);
	if (ShotNow != EGloamShot::None)
	{
		if (Entering || !Hero.IsUp())
		{
			ShotLeave = 1.f;
		}
		ShotAge += DeltaTime;
		if (ShotNow != EGloamShot::Region)
		{
			if (ShotAge - DeltaTime < 0.f && ShotAge >= 0.f && bBusy)
			{
				// It is due, but the player is in the middle of something. It waits a little, and then it is not shown at all.
				ShotAge = -0.001f;
				ShotPatience -= DeltaTime;
				ShotLeave = ShotPatience <= 0.f ? 1.f : ShotLeave;
			}
			else if (ShotAge > 0.f)
			{
				const FVector Gap = ShotAt - Here;
				const bool bLeaves = (Hero.GetVelocity().GetSafeNormal2D() | Gap.GetSafeNormal2D()) < -0.35 && Hero.GetVelocity().Size2D() > 150.0;
				if (bBusy || bLeaves || !bQuiet)
				{
					ShotLeave = 1.f;
				}
			}
		}
		const float Wish = ShotLeave > 0.f || (ShotAge < 0.f && ShotNow != EGloamShot::Region)
			? 0.f : GloamViewRules::ShotCurve(ShotNow, FMath::Max(ShotAge, 0.f), Shot.Seconds);
		ShotTaken = FMath::FInterpConstantTo(ShotTaken, Wish, DeltaTime, ShotLeave > 0.f ? 5.f : 8.f);
		if (Shot.Most > 0.f && ShotTaken > 0.f)
		{
			const FVector There = ((ShotAt - Here) * Shot.Share).GetClampedToMaxSize(Shot.Most);
			Lead = FMath::Lerp(Lead, There, ShotTaken * Calm);
			Spring = FMath::Lerp(Spring, 0.26f, ShotTaken * Calm);
		}
		if (ShotTaken <= 0.001f && (ShotLeave > 0.f || ShotAge >= Shot.Seconds))
		{
			ShotNow = EGloamShot::None;
			ShotRestLeft = GloamViewRules::ShotRest;
		}
	}

	// The fall of something great.
	FinishAge += DeltaTime;
	const float Close = GloamViewRules::FinishCurve(FinishAge, FinishSeconds) * Calm;
	if (Close > 0.f && !bBusy)
	{
		Lead += ((FinishAt - Here) * 0.35).GetClampedToMaxSize(130.0) * Close;
	}

	ArmNow = (1.f + OpenNow) * (1.f + Shot.Arm * ShotTaken * Calm) * (1.f - FinishDepth * Close);
	if (bShows)
	{
		return true;                                           // the picture belongs to the boss for these two seconds
	}
	Lead = Framed > 0.f ? GloamBossFrame::Hold(Lead, ArmNow) : GloamViewRules::Keep(Lead, ArmNow, bBossNear || (ShotTaken > 0.05f && Shot.Most > 0.f));
	return true;
}

float UGloamView::Pitch() const
{
	return GloamConst::CameraPitch + GloamViewRules::ShotOf(ShotNow).Pitch * ShotTaken * Comfort();
}

void UGloamView::Tremble(const FRotator& Boom, float Clock, float Swing, FVector& Offset) const
{
	if (ShakeWayLeft <= 0.f || Swing <= 0.f || ShakeWay.IsNearlyZero() || GloamViewLocal::ImpactSwitch.GetValueOnGameThread() == 0)
	{
		return;
	}
	const FVector Along = Boom.UnrotateVector(ShakeWay);
	const FVector Across(0.0, -Along.Z, Along.Y);
	const FVector Turned = (Along * (FMath::PerlinNoise1D(Clock * 19.f) * 1.25f) + Across * (FMath::PerlinNoise1D(Clock * 19.f + 71.f) * 0.35f)) * Swing;
	Offset = FMath::Lerp(Offset, Turned, FMath::Min(ShakeWayLeft / 0.2f, 1.f));
}

void UGloamView::ShakeAlong(const FVector& Way)
{
	const FVector Flat = Way.GetSafeNormal2D();
	if (!Flat.IsNearlyZero())
	{
		ShakeWay = Flat;
		ShakeWayLeft = GloamViewLocal::ShakeWaySeconds;
	}
}

void UGloamView::Finish(const FVector& At, bool bBoss)
{
	FinishAt = GloamViewLocal::OnGround(At);
	FinishAge = 0.f;
	FinishSeconds = bBoss ? 1.1f : 0.5f;
	FinishDepth = bBoss ? 0.20f : 0.09f;
}

// ---------------------------------------------------------------- Blows

void UGloamView::Strike(AGloamWizard& Hero, AGloamCreature* Victim, const FVector& At, const FVector& Way, EGloamElement Element, EGloamForce How)
{
	if (How == EGloamForce::Light)
	{
		return;                                                // the flash of the body and the number are enough
	}
	const GloamViewRules::FForce& Force = GloamViewRules::ForceOf(How);
	const int32 Level = GloamQuality::Level();
	const FVector Flat = Way.GetSafeNormal2D(UE_SMALL_NUMBER, Hero.GetAim());
	const FLinearColor Colour = GloamElementColour(Element);

	Hero.HitStop(Force.Stop * Comfort(), Victim);
	if (KickRest <= 0.f || Force.Kick > KickHeld)
	{
		KickRest = GloamFeel::KickEvery;
		KickHeld = Force.Kick;
		ShakeAlong(Flat);
		Hero.KickCamera(Flat, Force.Kick);                     // these two look at the option themselves
		if (Force.Shake > 0.f)
		{
			Hero.Shake(Force.Shake);
		}
	}
	if (How >= EGloamForce::Heavy || Level >= GloamQuality::High)
	{
		Flash(FVector(At.X, At.Y, 85.0) - Flat * 45.0, FMath::Lerp(Colour, FLinearColor(1.f, 0.93f, 0.82f), 0.3f), Force.Light, Force.LightSeconds);
	}
	if (How == EGloamForce::Great || (How == EGloamForce::Heavy && Level >= GloamQuality::High))
	{
		Ripple(At, Force.Ripple);
	}
	if (How == EGloamForce::Great)
	{
		EdgeBlow(0.55f, FLinearColor(Colour.R, Colour.G, Colour.B, 0.35f));
	}
	if (MarkRest <= 0.f || How == EGloamForce::Great)
	{
		MarkRest = GloamViewLocal::MarkEvery;
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		const EGloamStain What = GloamViewRules::StainOf(Element, Mode ? Mode->GetFloorInfo().Biome : EGloamBiome::DrownedHalls, FMath::FRand());
		const float Radius = Force.Mark * FMath::FRandRange(0.85f, 1.15f);
		const float Heading = static_cast<float>(Flat.Rotation().Yaw);
		const FVector Spot = At + Flat * FMath::FRandRange(0.f, 30.f);
		if (What == EGloamStain::Cut)
		{
			// Blades cut across, arrows tear along, and what is blunt breaks the stone.
			const EGloamHeroClass Who = Hero.HeroClass();
			const bool bBlade = Who == EGloamHeroClass::Wickblade;
			const bool bArrow = Who == EGloamHeroClass::Harrier;
			const float Turn = bBlade ? Heading + 90.f + FMath::FRandRange(-35.f, 35.f) : bArrow ? Heading + FMath::FRandRange(-8.f, 8.f) : FMath::FRandRange(0.f, 360.f);
			Stain(Spot, bBlade || bArrow ? Radius * 0.55f : Radius, What, Element, Turn, bBlade ? 2.4f : bArrow ? 2.8f : 1.f, bBlade || bArrow ? 0.f : 1.f);
		}
		else
		{
			Stain(Spot, Radius, What, Element, Heading);
		}
	}
	Rumble(How);
}

void UGloamView::Flash(const FVector& At, const FLinearColor& Colour, float Candela, float Seconds)
{
	const float Scale = Candela > 0.f && Seconds > 0.f && Comfort() > 0.f && Prepare() ? FlashCalm.Ask(Candela >= GloamViewRules::ForceOf(EGloamForce::Great).Light) * FMath::Lerp(0.35f, 1.f, Comfort()) : 0.f;
	if (Scale <= 0.05f)
	{
		return;
	}
	// The spell has a light of its own at the same spot (UGloamFx::FlashLight). Given to the same lamps, the two become one, under one limit
	// for glare; 1.6 and 1.35 undo what AddSpell puts on top. Without Gloam.Look.AirSpells the lights below serve, as before.
	const float Reach = FMath::Clamp(420.f + Candela * 2.6f, 420.f, 1100.f);
	if (AGloamAtmosphere::SpellLight(this, At, Colour, Reach / 1.35f, Candela * Scale / 1.6f, Seconds))
	{
		return;
	}
	const int32 Level = GloamQuality::Level();
	const int32 Many = FMath::Min(2 + Level, Glows.Num());
	int32 Best = INDEX_NONE;
	float Least = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Many; ++Index)
	{
		const float Now = GlowStates[Index].Left > 0.f ? GlowStates[Index].Peak * GlowStates[Index].Left / GlowStates[Index].Life : 0.f;
		if (Now < Least)
		{
			Least = Now;
			Best = Index;
		}
	}
	if (Best == INDEX_NONE || !IsValid(Glows[Best]) || Least > Candela * Scale)
	{
		return;
	}
	FGlow& State = GlowStates[Best];
	State.Peak = Candela * Scale;
	State.Life = State.Left = Seconds;
	UPointLightComponent* Glow = Glows[Best];
	Glow->SetWorldLocation(At);
	Glow->SetLightColor(Colour);
	Glow->SetAttenuationRadius(Reach);
	Glow->SetCastShadows(Level >= GloamQuality::Ultra && Candela >= 150.f);
	Glow->SetIntensity(State.Peak);
	Glow->SetVisibility(true);
}

void UGloamView::TickGlows(float DeltaTime)
{
	for (int32 Index = 0; Index < Glows.Num() && Index < GlowStates.Num(); ++Index)
	{
		FGlow& State = GlowStates[Index];
		if (State.Left <= 0.f || !IsValid(Glows[Index]))
		{
			continue;
		}
		State.Left -= DeltaTime;
		if (State.Left <= 0.f)
		{
			Glows[Index]->SetVisibility(false);
			continue;
		}
		Glows[Index]->SetIntensity(State.Peak * FMath::Square(State.Left / State.Life));
	}
}

void UGloamView::Rumble(EGloamForce How, float Scale)
{
	const GloamViewRules::FForce& Force = GloamViewRules::ForceOf(How);
	if (How == EGloamForce::Light || Scale <= 0.f || (RumbleRest > 0.f && How <= RumbleHow))
	{
		return;
	}
	AGloamController* Pad = AGloamController::Find(this);
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	if (!Pad || !Pad->IsUsingPad() || !Game || !Game->GetOptions().bRumble)
	{
		return;
	}
	RumbleRest = FMath::Max(GloamFeel::RumbleEvery, Force.ThumpSeconds);
	RumbleHow = How;
	// Left large, left small, right large, right small. A pad has a slow heavy motor and a quick light one.
	Pad->PlayDynamicForceFeedback(FMath::Min(Force.Thump * Scale, 1.f), Force.ThumpSeconds, true, false, true, false);
	Pad->PlayDynamicForceFeedback(FMath::Min(Force.Buzz * Scale, 1.f), Force.BuzzSeconds, false, true, false, true);
	if (Force.Echo > 0.f)
	{
		EchoWait = Force.ThumpSeconds + 0.09f;
		EchoStrength = Force.Echo * Scale;
	}
}

void UGloamView::TickRumble(float DeltaTime)
{
	RumbleRest = FMath::Max(RumbleRest - DeltaTime, 0.f);
	if (EchoWait <= 0.f)
	{
		return;
	}
	EchoWait -= DeltaTime;
	if (EchoWait > 0.f)
	{
		return;
	}
	AGloamController* Pad = AGloamController::Find(this);
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	if (Pad && Pad->IsUsingPad() && Game && Game->GetOptions().bRumble)
	{
		Pad->PlayDynamicForceFeedback(FMath::Min(EchoStrength, 1.f), 0.13f, true, false, true, false);
	}
}

// ---------------------------------------------------------------- The picture

void UGloamView::Ripple(const FVector& At, float Strength)
{
	if (Strength <= 0.f || GloamViewLocal::RippleSwitch.GetValueOnGameThread() == 0)
	{
		return;
	}
	const float Scale = RippleCalm.Ask(Strength >= GloamViewRules::ForceOf(EGloamForce::Great).Ripple) * Comfort();
	if (Scale <= 0.1f)
	{
		return;
	}
	RippleAt = FVector(At.X, At.Y, 60.0);
	RippleAge = 0.f;
	RippleSize = Strength * Scale;
}

void UGloamView::EdgeBlow(float Strength, const FLinearColor& Tint)
{
	const float Wanted = FMath::Clamp(Strength, 0.f, 1.f) * Comfort();
	if (Wanted > EdgeNow && GloamViewLocal::RippleSwitch.GetValueOnGameThread() != 0)
	{
		EdgeNow = Wanted;
		EdgeTint = Tint;
	}
}

void UGloamView::TakePictureOff()
{
	if (UCameraComponent* Eye = PictureOn.Get())
	{
		if (Picture)
		{
			Eye->RemoveBlendable(Picture.Get());
		}
	}
	PictureOn.Reset();
}

void UGloamView::TickPicture(float DeltaTime)
{
	RippleAge += DeltaTime;
	EdgeNow = FMath::Max(EdgeNow - DeltaTime * (0.6f + 1.6f * EdgeNow), 0.f);
	const bool bWave = RippleAge < GloamViewLocal::RippleSeconds && RippleSize > 0.f;
	if (!bWave && EdgeNow <= 0.01f)
	{
		TakePictureOff();                                      // no pass at all while nothing happens
		return;
	}
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	UCameraComponent* Eye = Pawn ? Pawn->FindComponentByClass<UCameraComponent>() : nullptr;
	if (!Eye || !Prepare() || !PictureBase)
	{
		TakePictureOff();
		return;
	}
	if (!Picture)
	{
		Picture = UMaterialInstanceDynamic::Create(PictureBase, this);
	}
	if (PictureOn.Get() != Eye)
	{
		TakePictureOff();
		PictureOn = Eye;
		Eye->AddOrUpdateBlendable(Picture.Get(), 1.f);         // all of it or nothing: how much is said by its own numbers
	}

	int32 Wide = 0;
	int32 High = 0;
	Player->GetViewportSize(Wide, High);
	FLinearColor Wave(0.5f, 0.5f, 0.f, 0.f);
	FVector2D Pixel = FVector2D::ZeroVector;
	if (bWave && Wide > 0 && High > 0 && Player->ProjectWorldLocationToScreen(RippleAt, Pixel, true))
	{
		const float Part = RippleAge / GloamViewLocal::RippleSeconds;
		Wave = FLinearColor(static_cast<float>(Pixel.X / Wide), static_cast<float>(Pixel.Y / High),
			GloamViewLocal::RippleReach * (1.f - FMath::Square(1.f - Part)), RippleSize * FMath::Square(1.f - Part));
	}
	Picture->SetVectorParameterValue(TEXT("Wave"), Wave);
	Picture->SetVectorParameterValue(TEXT("Edge"), FLinearColor(EdgeNow, EdgeNow * EdgeTint.A, High > 0 ? static_cast<float>(Wide) / High : 1.778f, 0.f));
	Picture->SetVectorParameterValue(TEXT("EdgeTint"), FLinearColor(EdgeTint.R, EdgeTint.G, EdgeTint.B, 1.f));
}

// ---------------------------------------------------------------- Marks on the floor

bool UGloamView::ScarFor(const FVector& At, float Radius, EGloamElement Element)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const EGloamStain What = GloamViewRules::StainOf(Element, Mode ? Mode->GetFloorInfo().Biome : EGloamBiome::DrownedHalls, FMath::FRand());
	return Stain(At, Radius, What, Element, FMath::FRandRange(0.f, 360.f), 1.f, 1.f);
}

bool UGloamView::Stain(const FVector& At, float Radius, EGloamStain What, EGloamElement Element, float Yaw, float Long, float Shape)
{
	const int32 Kind = static_cast<int32>(What);
	if (GloamViewLocal::MarksSwitch.GetValueOnGameThread() == 0 || Radius < 5.f || Kind < 0 || Kind >= static_cast<int32>(EGloamStain::Count)
		|| !Prepare() || !StainBases.IsValidIndex(Kind) || !StainBases[Kind])
	{
		return false;
	}
	const FVector Spot = GloamViewLocal::OnGround(At);
	const float Life = MarkSeconds() * FMath::FRandRange(0.85f, 1.15f);

	// A place that is burnt again burns again, it does not get a second mark on top.
	int32 Slot = INDEX_NONE;
	for (int32 Index = 0; Index < Marks.Num(); ++Index)
	{
		const FMark& Old = Marks[Index];
		if (Old.bUsed && Old.What == What && What != EGloamStain::Cut && Old.Radius >= Radius * 0.75f && FVector::DistSquared2D(Old.At, Spot) < FMath::Square(Old.Radius * 0.35f))
		{
			Marks[Index].Age = FMath::Min(Marks[Index].Age, 0.5f);
			Marks[Index].Life = Life;
			TellMark(Index);
			return true;
		}
	}

	// A free place, best one that wore the same material. Then a new one. Then the one that has faded furthest.
	const int32 Most = MostMarks();
	int32 Free = INDEX_NONE;
	int32 Oldest = INDEX_NONE;
	int32 Used = 0;
	for (int32 Index = 0; Index < Marks.Num(); ++Index)
	{
		if (Marks[Index].bUsed)
		{
			++Used;
			if (Oldest == INDEX_NONE || Marks[Index].Age / Marks[Index].Life > Marks[Oldest].Age / Marks[Oldest].Life) { Oldest = Index; }
		}
		else if (Marks[Index].What == What && Slot == INDEX_NONE) { Slot = Index; }
		else if (Free == INDEX_NONE) { Free = Index; }
	}
	if (Used >= Most)
	{
		Slot = Oldest;
	}
	else if (Slot == INDEX_NONE && Marks.Num() < Most)
	{
		UDecalComponent* Fresh = NewObject<UDecalComponent>(Rig);
		Fresh->SetupAttachment(Rig->GetRootComponent());
		Fresh->FadeScreenSize = 0.004f;
		Fresh->SetVisibility(false);
		Fresh->RegisterComponent();
		Decals.Add(Fresh);
		DecalSkins.Add(nullptr);
		Slot = Marks.AddDefaulted();
	}
	else if (Slot == INDEX_NONE)
	{
		Slot = Free;
	}
	if (!Marks.IsValidIndex(Slot) || !IsValid(Decals[Slot]))
	{
		return false;
	}

	FMark& Mark = Marks[Slot];
	UDecalComponent* Decal = Decals[Slot];
	if (Mark.What != What || !DecalSkins[Slot])
	{
		DecalSkins[Slot] = UMaterialInstanceDynamic::Create(StainBases[Kind], this);
	}
	Mark.What = What;
	Mark.bUsed = true;
	Mark.Age = 0.f;
	Mark.Life = Life;
	Mark.Seed = FMath::FRand();
	Mark.Shape = Shape;
	Mark.Radius = Radius;
	Mark.At = Spot;
	const FLinearColor Colour = GloamElementColour(Element);
	DecalSkins[Slot]->SetVectorParameterValue(TEXT("Tint"), Colour);
	DecalSkins[Slot]->SetScalarParameterValue(TEXT("Long"), Long);
	TellMark(Slot);
	// Its X looks down, its Z runs along Yaw and is the U of the material, its Y is the V.
	Decal->SortOrder = GloamViewLocal::StainOrder[Kind];
	Decal->DecalSize = FVector(GloamViewLocal::MarkDepth, Radius, Radius * Long);
	Decal->SetWorldLocationAndRotation(Spot, FRotator(-90.f, Yaw, 0.f));
	Decal->SetVisibility(true);
	Decal->SetDecalMaterial(DecalSkins[Slot]);                 // last: this also sends size and order to the renderer
	return true;
}

void UGloamView::TellMark(int32 Index)
{
	FMark& Mark = Marks[Index];
	Mark.Shown = Mark.Age;
	if (DecalSkins[Index])
	{
		DecalSkins[Index]->SetVectorParameterValue(TEXT("Life"), FLinearColor(Mark.Seed, FMath::Clamp(Mark.Age / Mark.Life, 0.f, 1.f), Mark.Age, Mark.Shape));
	}
}

void UGloamView::TickMarks(float DeltaTime)
{
	int32 Used = 0;
	int32 Oldest = INDEX_NONE;
	for (int32 Index = 0; Index < Marks.Num(); ++Index)
	{
		FMark& Mark = Marks[Index];
		if (!Mark.bUsed)
		{
			continue;
		}
		Mark.Age += DeltaTime;
		if (Mark.Age >= Mark.Life || !IsValid(Decals[Index]))
		{
			Mark.bUsed = false;
			if (IsValid(Decals[Index])) { Decals[Index]->SetVisibility(false); }
			continue;
		}
		++Used;
		if (Mark.Life - Mark.Age > 0.7f && (Oldest == INDEX_NONE || Mark.Age > Marks[Oldest].Age)) { Oldest = Index; }
		// The first two seconds glow and grow, so they are told every frame. After that ten times a second is plenty.
		if (Mark.Age < 2.f || Mark.Age - Mark.Shown > 0.1f || Mark.Life - Mark.Age < 1.f)
		{
			TellMark(Index);
		}
	}
	// Close to the limit the oldest one is asked to leave early, so that none has to vanish at once.
	if (Used > MostMarks() - 3 && Oldest != INDEX_NONE)
	{
		Marks[Oldest].Age = Marks[Oldest].Life - FMath::Min(0.7f, Marks[Oldest].Life * 0.4f);
	}
}

void UGloamView::WipeFloor()
{
	for (int32 Index = 0; Index < Marks.Num(); ++Index)
	{
		if (Marks[Index].bUsed)
		{
			Marks[Index].bUsed = false;
			if (IsValid(Decals[Index])) { Decals[Index]->SetVisibility(false); }
		}
	}
}

FString UGloamView::Report() const
{
	int32 Used = 0;
	int32 Skins = 0;
	for (const FMark& Mark : Marks) { Used += Mark.bUsed ? 1 : 0; }
	for (const TObjectPtr<UMaterialInterface>& Base : StainBases) { Skins += Base ? 1 : 0; }
	return FString::Printf(TEXT("arm %.2f, pitch %.1f, danger %.0f cm, boss %.2f, shot %d taken %.2f, waiting to be shown %d, marks %d of %d, their materials %d of %d, picture %s, comfort %.2f, level %d"),
		ArmNow, Pitch(), Danger.Size2D(), Framed, static_cast<int32>(ShotNow), ShotTaken, Watched.Num(), Used, MostMarks(), Skins, static_cast<int32>(EGloamStain::Count),
		PictureBase ? (PictureOn.IsValid() ? TEXT("on") : TEXT("ready")) : TEXT("missing"), Comfort(), GloamQuality::Level());
}

// ---------------------------------------------------------------- What the rest of the game calls

bool GloamImpact::IsOn()
{
	return GloamViewLocal::ImpactSwitch.GetValueOnGameThread() != 0;
}

void GloamImpact::Weigh(const AGloamCreature& Victim, const FGloamHit& Hit, float Dealt)
{
	const float Share = Dealt / FMath::Max(Victim.GetMaxHealth(), 1.f);
	EGloamForce How = EGloamForce::Light;
	if (Victim.GetTeam() == EGloamTeam::Hero)
	{
		How = Share >= 0.3f ? EGloamForce::Great : Share >= 0.16f ? EGloamForce::Heavy : Share >= 0.08f ? EGloamForce::Firm : EGloamForce::Light;
	}
	else if (Hit.bStatus)
	{
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(&Victim);
		const bool bHeavy = Hit.bStagger || FMath::Abs(Hit.PushSpeed) >= GloamFeel::HeavyPush;
		How = GloamViewRules::StrengthOf(Share, Hit.bCrit, bHeavy, Foe && Victim.GetHealth() <= 0.f && (Foe->IsElite() || Foe->IsBoss()));
	}
	GloamViewLocal::LastForce = How;
	GloamViewLocal::LastForceFrame = GFrameCounter;
}

EGloamForce GloamImpact::Now()
{
	return GloamViewLocal::LastForceFrame == GFrameCounter ? GloamViewLocal::LastForce : EGloamForce::Light;
}

float GloamImpact::BodyFlash()
{
	return IsOn() && GloamViewLocal::LastForceFrame == GFrameCounter ? GloamViewRules::ForceOf(GloamViewLocal::LastForce).Body : 1.f;
}

void GloamImpact::StyleNumber(EGloamForce How, bool bCrit, bool bOnHero, float& Size, float& Life)
{
	if (bOnHero || !IsOn())
	{
		return;
	}
	const GloamViewRules::FForce& Force = GloamViewRules::ForceOf(How);
	Size = bCrit ? FMath::Max(Size, Force.Figure) : Force.Figure;
	Life = FMath::Max(Life, Force.FigureLife);
}

bool GloamImpact::Landed(AGloamWizard& Hero, AGloamCreature& Victim, const FGloamHit& Hit, float Share, bool bHeavy, bool bGreat, bool bOwnHands)
{
	UGloamView* View = IsOn() ? UGloamView::Get(&Hero) : nullptr;
	if (!View)
	{
		return false;
	}
	const EGloamForce How = GloamViewRules::StrengthOf(Share, Hit.bCrit, bHeavy, bGreat);
	const FVector At = Victim.GetActorLocation();
	if (bOwnHands)
	{
		View->Strike(Hero, &Victim, At, At - Hero.GetActorLocation(), Hit.Element, How);
	}
	else
	{
		View->Rumble(How, 0.6f);
	}
	if (bGreat)
	{
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(&Victim);
		View->Finish(At, Foe && Foe->IsBoss());
	}
	return true;
}

bool GloamImpact::HeroStruck(AGloamWizard& Hero, const FGloamHit& Hit, float Share)
{
	UGloamView* View = IsOn() ? UGloamView::Get(&Hero) : nullptr;
	if (!View)
	{
		return false;
	}
	const FVector Way = Hero.GetActorLocation() - Hit.Origin;
	View->ShakeAlong(Way);
	Hero.KickCamera(Way, FMath::Clamp(0.25f + Share * 1.5f, 0.f, 0.9f));
	if (Share >= 0.16f)
	{
		Hero.HitStop(0.045f * View->Comfort(), nullptr);
		View->EdgeBlow(0.35f + Share * 1.4f, FLinearColor(0.f, 0.f, 0.f, 0.f));        // the red edges are drawn by the HUD already
	}
	View->Rumble(Share >= 0.3f ? EGloamForce::Great : Share >= 0.12f ? EGloamForce::Heavy : EGloamForce::Firm);
	return true;
}

void GloamShots::Treasure(AActor* Thing, EGloamRarity Rarity)
{
	if (!Thing || GloamRarityRank(Rarity) < GloamRarityRank(EGloamRarity::Storied))
	{
		return;
	}
	if (UGloamView* View = UGloamView::Get(Thing))
	{
		View->Watch(Thing, Thing->GetActorLocation(), EGloamShot::Chest);
	}
}

void GloamShots::DoorOpened(const UObject* WorldContext, const FVector& At)
{
	if (UGloamView* View = UGloamView::Get(WorldContext)) { View->Show(At, EGloamShot::Door, 0.05f); }
}

void GloamShots::HatchOpened(const UObject* WorldContext, const FVector& At)
{
	if (UGloamView* View = UGloamView::Get(WorldContext)) { View->Show(At, EGloamShot::Hatch, 1.5f); }     // after the fall of the boss
}

void GloamShots::Arrived(const UObject* WorldContext, const FGloamFloorInfo& Info, const FVector* Gate)
{
	if (UGloamView* View = UGloamView::Get(WorldContext))
	{
		View->Arrived(Info.Biome, Info.IsMooring());
		if (Gate) { View->Watch(nullptr, *Gate, EGloamShot::Door); }
	}
}

// ---------------------------------------------------------------- Console, for tours

#if !UE_BUILD_SHIPPING

struct FGloamViewCommands
{
	static FVector Ahead(const AGloamWizard& Hero, double Far, double Aside = 0.0)
	{
		const FVector Up = GloamViewLocal::UpInPicture();
		return GloamViewLocal::OnGround(Hero.GetActorLocation()) + Up * Far + FVector(-Up.Y, Up.X, 0.0) * Aside;
	}

	// Gloam.ShowForce <0..3> [Force|Ember|Brine|Volt]: one blow of that strength where the hero aims, without the blow.
	static void ShowForce(const TArray<FString>& Args, UWorld* World)
	{
		AGloamWizard* Hero = AGloamWizard::Find(World);
		UGloamView* View = UGloamView::Get(World);
		if (!Hero || !View) { return; }
		const int32 How = FMath::Clamp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 3, 0, 3);
		const int64 Element = Args.Num() > 1 ? StaticEnum<EGloamElement>()->GetValueByNameString(Args[1]) : 0;
		AGloamCreature* Whom = ::Cast<AGloamCreature>(Hero->GetAimTarget());
		const FVector At = Whom ? Whom->GetActorLocation() : Hero->GetActorLocation() + Hero->GetAim() * 260.0;
		View->Strike(*Hero, Whom, At, At - Hero->GetActorLocation(), Element == INDEX_NONE ? EGloamElement::Force : static_cast<EGloamElement>(Element), static_cast<EGloamForce>(How));
		if (How == 3) { View->Finish(At, false); }
	}

	// Gloam.ShowMarks: all kinds in two rows in front of the hero.
	static void ShowMarks(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		UGloamView* View = UGloamView::Get(World);
		if (!Hero || !View) { return; }
		constexpr EGloamElement Of[] = { EGloamElement::Ember, EGloamElement::Brine, EGloamElement::Brine, EGloamElement::Force, EGloamElement::Force, EGloamElement::Volt };
		int32 Drawn = 0;
		for (int32 Kind = 0; Kind < static_cast<int32>(EGloamStain::Count); ++Kind)
		{
			const FVector At = Ahead(*Hero, Kind < 3 ? 260.0 : -190.0, (Kind % 3 - 1) * 290.0);
			Drawn += View->Stain(At, 115.f, static_cast<EGloamStain>(Kind), Of[Kind], 40.f * Kind, 1.f, 1.f) ? 1 : 0;
		}
		View->Stain(Ahead(*Hero, 40.0, 330.0), 50.f, EGloamStain::Cut, EGloamElement::Force, 20.f, 2.4f, 0.f);
		UE_LOG(LogGloam, Display, TEXT("Gloam.ShowMarks: %d of %d kinds drawn"), Drawn, static_cast<int32>(EGloamStain::Count));
	}

	// Gloam.ShowShot <1 door, 2 treasure, 3 region, 4 hatch>: as if it stood 700 cm away.
	static void ShowShot(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		UGloamView* View = UGloamView::Get(World);
		if (Hero && View)
		{
			View->Show(Ahead(*Hero, 400.0, 560.0), static_cast<EGloamShot>(FMath::Clamp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1, 1, 4)));
		}
	}

	static void State(const TArray<FString>& Args, UWorld* World)
	{
		if (const UGloamView* View = UGloamView::Get(World)) { UE_LOG(LogGloam, Display, TEXT("Gloam.View: %s"), *View->Report()); }
	}
};

static FAutoConsoleCommandWithWorldAndArgs GloamShowForceCommand(TEXT("Gloam.ShowForce"), TEXT("Gloam.ShowForce <0..3> [element]: all layers of one blow of that strength."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamViewCommands::ShowForce));
static FAutoConsoleCommandWithWorldAndArgs GloamShowMarksCommand(TEXT("Gloam.ShowMarks"), TEXT("Draws every kind of mark on the floor around the hero."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamViewCommands::ShowMarks));
static FAutoConsoleCommandWithWorldAndArgs GloamShowShotCommand(TEXT("Gloam.ShowShot"), TEXT("Gloam.ShowShot <1 door, 2 treasure, 3 region, 4 hatch>: one look of the camera."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamViewCommands::ShowShot));
static FAutoConsoleCommandWithWorldAndArgs GloamViewCommand(TEXT("Gloam.View"), TEXT("Logs what the camera, the marks and the picture do."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamViewCommands::State));

#endif

// ---------------------------------------------------------------- Tests

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamViewCameraTest, "Gloamdelve.View.Camera",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamViewCameraTest::RunTest(const FString& Parameters)
{
	using namespace GloamViewRules;
	TestTrue(TEXT("Few foes do not move it"), Open(4, false) <= 0.f);
	TestTrue(TEXT("More foes open it further"), Open(10, false) > 0.f && Open(20, false) > Open(10, false) && Open(60, false) <= OpenCrowd + 0.001f);
	TestTrue(TEXT("A boss opens it"), Open(1, true) >= OpenBoss);

	// What the lens of 50 degrees sees of the floor at 16 to 9, from the arm at its usual angle.
	const float Steep = FMath::DegreesToRadians(-GloamConst::CameraPitch);
	const float Half = FMath::Atan(FMath::Tan(FMath::DegreesToRadians(25.f)) * 9.f / 16.f);
	const float Height = GloamFeel::ArmLength * FMath::Sin(Steep);
	const float Away = GloamFeel::ArmLength * FMath::Cos(Steep);
	const float Below = Away - Height / FMath::Tan(Steep + Half);
	const float Above = Height / FMath::Tan(Steep - Half) - Away;
	const FVector Up = FRotator(0.f, GloamConst::CameraYaw, 0.f).Vector();
	const FVector Right(-Up.Y, Up.X, 0.0);
	for (const bool bShow : { false, true })
	{
		TestTrue(TEXT("The hero never leaves below"), (Keep(Up * 5000.0, 1.f, bShow) | Up) < Below * 0.85f);
		TestTrue(TEXT("Nor above"), -(Keep(Up * -5000.0, 1.f, bShow) | Up) < Above * 0.85f);
		TestTrue(TEXT("Nor to the side"), (Keep(Right * 5000.0, 1.f, bShow) | Right) < GloamFeel::ArmLength * FMath::Tan(FMath::DegreesToRadians(25.f)) * 0.85f);
	}
	TestTrue(TEXT("A small lead stays as it is"), Keep(Up * 90.0 + Right * 60.0, 1.f, false).Equals(Up * 90.0 + Right * 60.0, 0.01));

	for (const EGloamShot What : { EGloamShot::Door, EGloamShot::Chest, EGloamShot::Region, EGloamShot::Hatch })
	{
		const FShot Shot = ShotOf(What);
		TestTrue(TEXT("Short"), Shot.Seconds > 0.f && Shot.Seconds <= 3.f);
		TestTrue(TEXT("Over at the end"), ShotCurve(What, Shot.Seconds, Shot.Seconds) <= 0.f && ShotCurve(What, Shot.Seconds - 0.02f, Shot.Seconds) < 0.05f);
		TestTrue(TEXT("Seen in the middle"), ShotCurve(What, Shot.Seconds * 0.4f, Shot.Seconds) > 0.4f);
	}
	TestTrue(TEXT("Closing in begins and ends at nothing"), FinishCurve(0.f, 1.f) <= 0.f && FinishCurve(1.f, 1.f) <= 0.f && FinishCurve(0.12f, 1.f) > 0.99f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamViewForceTest, "Gloamdelve.View.Force",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamViewForceTest::RunTest(const FString& Parameters)
{
	using namespace GloamViewRules;
	for (int32 How = 1; How < static_cast<int32>(EGloamForce::Count); ++How)
	{
		const FForce& Less = ForceOf(static_cast<EGloamForce>(How - 1));
		const FForce& More = ForceOf(static_cast<EGloamForce>(How));
		TestTrue(TEXT("Every layer grows with the strength"), More.Stop > Less.Stop && More.Kick > Less.Kick && More.Shake >= Less.Shake && More.Light > Less.Light
			&& More.Ripple >= Less.Ripple && More.Mark > Less.Mark && More.Body > Less.Body && More.Figure > Less.Figure && More.Thump > Less.Thump);
	}
	TestTrue(TEXT("The stop stays short"), ForceOf(EGloamForce::Great).Stop <= 0.1f);
	TestTrue(TEXT("Even a stroke that fells a small foe is light"), StrengthOf(1.f, false, false, false) == EGloamForce::Light);
	TestTrue(TEXT("Crit, heavy, great"), StrengthOf(0.2f, true, false, false) == EGloamForce::Firm && StrengthOf(0.2f, true, true, false) == EGloamForce::Heavy
		&& StrengthOf(0.01f, false, false, true) == EGloamForce::Great);

	// A volley of forty blows in two seconds: the lights may not flicker.
	FGloamCalm Calm;
	int32 Flashes = 0;
	float Last = 2.f;
	for (int32 Step = 0; Step < 40; ++Step)
	{
		const float One = Calm.Ask();
		if (One > 0.f)
		{
			++Flashes;
			Last = One;
		}
		Calm.Age(0.05f);
	}
	TestTrue(TEXT("At most five in a second"), Flashes <= 10);
	TestTrue(TEXT("And the late ones are weak"), Last < 0.25f);

	for (int32 Element = 0; Element < GloamCount<EGloamElement>(); ++Element)
	{
		for (int32 Biome = 0; Biome < GloamCount<EGloamBiome>(); ++Biome)
		{
			for (const float Dice : { 0.f, 0.49f, 0.8f, 1.f })
			{
				TestTrue(TEXT("Every element leaves a mark"), StainOf(static_cast<EGloamElement>(Element), static_cast<EGloamBiome>(Biome), Dice) < EGloamStain::Count);
			}
		}
	}
	TestTrue(TEXT("Fire burns"), StainOf(EGloamElement::Ember, EGloamBiome::GlassReef, 0.5f) == EGloamStain::Scorch);
	return true;
}

#endif
