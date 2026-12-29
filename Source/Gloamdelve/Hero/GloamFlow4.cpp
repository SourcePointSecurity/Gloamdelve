#include "Hero/GloamFlow4.h"

#include "Dev/GloamTour.h"
#include "Foes/GloamWildSigns.h"
#include "Fx/GloamSparks.h"
#include "Hero/GloamFeel.h"
#include "Hero/GloamLens.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamController.h"
#include "GloamCreature.h"
#include "Gloamdelve.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Rules/GloamHdProps.h"
#include "Rules/GloamQuality.h"
#include "World/GloamPipelines.h"

#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"

namespace GloamFlow4Local
{
	TAutoConsoleVariable<int32> SmoothSwitch(TEXT("Gloam.Feel.Smooth"), 1,
		TEXT("1: kept presses, calm sticks, soft aim help, even camera, things made ready behind the cover. 0: as it was before. The meter runs either way."));

	constexpr float SlowFrame = 0.025f;                 // seconds; a frame longer than this is written down
	constexpr int32 SlowMost = 12;
	constexpr double LostAfter = 1.0;                   // seconds; no press waits this long, so it came to nothing
	constexpr double WarmMost = 0.8;                    // seconds the cover may wait for what is still loading
	constexpr double SliceMost = 0.025;                 // seconds of building in one frame
	constexpr int32 SameMost = 4;                       // floors in a row that may keep their art; then everything is cleared once
	constexpr float PutOffMost = 150.f;                 // seconds a clean-up of memory may wait for the end of a fight
	constexpr float PutOffDanger = 0.3f;
	constexpr int32 UsesMost = 1600;                    // lines in the file: five classes, a dozen regions
	constexpr int32 UsesFloor = 120;                    // things made ready for one floor because of it
	constexpr float LowHealth = 0.3f;
	constexpr float LowOver = 0.4f;

	bool bAllThrown = false;                            // every effect has been made once since the game began

	const TCHAR* const HandNames[] = { TEXT("dodge"), TEXT("skill"), TEXT("blow"), TEXT("use"), TEXT("tonic") };
	static_assert(UE_ARRAY_COUNT(HandNames) == static_cast<int32>(EGloamHand::Count), "a name for each EGloamHand");

	const TCHAR* const TellNames[] = { TEXT("refused"), TEXT("ready"), TEXT("took"), TEXT("drink"), TEXT("low"), TEXT("level") };
	static_assert(UE_ARRAY_COUNT(TellNames) == static_cast<int32>(EGloamTell::Count), "a name for each EGloamTell");

	// One push of the pad: when, how hard on the slow heavy motor, how hard on the quick light one, how long.
	struct FBeat
	{
		EGloamTell What;
		float Wait;
		float Thump;
		float Buzz;
		float Seconds;
	};
	constexpr FBeat Beats[] =
	{
		{ EGloamTell::Refused,   0.00f, 0.00f, 0.35f, 0.04f },      // two dry ticks: no
		{ EGloamTell::Refused,   0.08f, 0.00f, 0.35f, 0.04f },
		{ EGloamTell::Ready,     0.00f, 0.00f, 0.32f, 0.05f },      // one: now
		{ EGloamTell::Took,      0.00f, 0.00f, 0.40f, 0.05f },      // a click and a weight in the hand
		{ EGloamTell::Took,      0.06f, 0.30f, 0.00f, 0.07f },
		{ EGloamTell::Drink,     0.00f, 0.12f, 0.10f, 0.20f },      // a slow swell
		{ EGloamTell::Drink,     0.20f, 0.22f, 0.14f, 0.24f },
		{ EGloamTell::LowHealth, 0.00f, 0.50f, 0.00f, 0.08f },      // two heartbeats
		{ EGloamTell::LowHealth, 0.17f, 0.34f, 0.00f, 0.10f },
		{ EGloamTell::LowHealth, 0.78f, 0.50f, 0.00f, 0.08f },
		{ EGloamTell::LowHealth, 0.95f, 0.34f, 0.00f, 0.10f },
		{ EGloamTell::Level,     0.00f, 0.25f, 0.20f, 0.09f },      // three steps upwards
		{ EGloamTell::Level,     0.13f, 0.42f, 0.36f, 0.09f },
		{ EGloamTell::Level,     0.26f, 0.65f, 0.60f, 0.30f }
	};
	constexpr float TellRests[] = { 0.3f, 0.5f, 0.12f, 0.5f, 6.f, 1.f };
	static_assert(UE_ARRAY_COUNT(TellRests) == static_cast<int32>(EGloamTell::Count), "a rest for each EGloamTell");

	// What every hero meets in play and no floor stands up by itself: loot, the shapes of effects, splinters.
	const TCHAR* const AllMeshes[] =
	{
		TEXT("SM_LootSatchel"), TEXT("SM_LootFilings"), TEXT("SM_LootTonic"), TEXT("SM_LootLens"), TEXT("SM_WarmMote"),
		TEXT("SM_FxBeam"), TEXT("SM_FxDisc"), TEXT("SM_FxRing"), TEXT("SM_FxShard"), TEXT("SM_FxShell"), TEXT("SM_FxDart"), TEXT("SM_FxOrreryBall"),
		TEXT("SM_FxLodestar"), TEXT("SM_BitStone"), TEXT("SM_BitWood"), TEXT("SM_BitPot"), TEXT("SM_BitMetal"), TEXT("SM_BitGlass")
	};

	// What the skills of each class make.
	struct FClassMesh
	{
		EGloamHeroClass Class;
		const TCHAR* Name;
	};
	const FClassMesh ClassMeshes[] =
	{
		{ EGloamHeroClass::Wizard, TEXT("SM_CritterMoth") }, { EGloamHeroClass::Wizard, TEXT("SM_WizLantern") },
		{ EGloamHeroClass::Bellwarden, TEXT("SM_HeldAnchorHook") }, { EGloamHeroClass::Bellwarden, TEXT("SM_AnchorFallen") },
		{ EGloamHeroClass::Bellwarden, TEXT("SM_ChimeBell") }, { EGloamHeroClass::Bellwarden, TEXT("SM_ChoirBell") }, { EGloamHeroClass::Bellwarden, TEXT("SM_WallSlate") },
		{ EGloamHeroClass::Harrier, TEXT("SM_HeldArrow") }, { EGloamHeroClass::Harrier, TEXT("SM_Gull") }, { EGloamHeroClass::Harrier, TEXT("SM_HeronWing") },
		{ EGloamHeroClass::Harrier, TEXT("SM_HoundBody") }, { EGloamHeroClass::Harrier, TEXT("SM_HoundHead") }, { EGloamHeroClass::Harrier, TEXT("SM_HoundLegB") },
		{ EGloamHeroClass::Harrier, TEXT("SM_HoundLegF") }, { EGloamHeroClass::Harrier, TEXT("SM_HoundTail") },
		{ EGloamHeroClass::Wickblade, TEXT("SM_FxChainLink") }, { EGloamHeroClass::Wickblade, TEXT("SM_FxHook") }, { EGloamHeroClass::Wickblade, TEXT("SM_FxKnife") },
		{ EGloamHeroClass::Wickblade, TEXT("SM_FxLamp") }, { EGloamHeroClass::Wickblade, TEXT("SM_HeldWickKnives") },
		{ EGloamHeroClass::Clockwright, TEXT("SM_MachTurretBase") }, { EGloamHeroClass::Clockwright, TEXT("SM_MachTurretHead") },
		{ EGloamHeroClass::Clockwright, TEXT("SM_MachMouse") }, { EGloamHeroClass::Clockwright, TEXT("SM_MachCoilPost") }, { EGloamHeroClass::Clockwright, TEXT("SM_MachMagnet") },
		{ EGloamHeroClass::Clockwright, TEXT("SM_MachPlanet") }, { EGloamHeroClass::Clockwright, TEXT("SM_MachEngineBody") },
		{ EGloamHeroClass::Clockwright, TEXT("SM_MachEngineArm") }, { EGloamHeroClass::Clockwright, TEXT("SM_MachEngineLeg") }
	};

	// People with skinned bodies. An event may call any that lives in the region, also one that did not stand on the floor before.
	struct FKindBody
	{
		EGloamFoeKind Kind;
		const TCHAR* Name;
	};
	const FKindBody KindBodies[] =
	{
		{ EGloamFoeKind::BrassUsher, TEXT("SK_Usher") }, { EGloamFoeKind::ChimeTender, TEXT("SK_Chime") }, { EGloamFoeKind::DrownedDiver, TEXT("SK_Diver") },
		{ EGloamFoeKind::TideCantor, TEXT("SK_Cantor") }, { EGloamFoeKind::ShieldBailiff, TEXT("SK_Bailiff") }, { EGloamFoeKind::WickPriest, TEXT("SK_Priest") },
		{ EGloamFoeKind::BombRunner, TEXT("SK_Runner") }, { EGloamFoeKind::HookMan, TEXT("SK_HookMan") }, { EGloamFoeKind::LampThief, TEXT("SK_LampThief") }
	};

	// The file a shape is taken from: the rich or the light one, where there is one.
	FString PackageOf(const TCHAR* Name)
	{
		const TCHAR* Rich = !GloamHdProps::IsOn() ? TEXT("") : (GloamQuality::Level() == GloamQuality::Small ? TEXT("_LT") : TEXT("_HD"));
		const FString Plain = FString(TEXT("/Game/Meshes/")) + Name;
		const FString Better = Plain + Rich;
		return Rich[0] != TEXT('\0') && FPackageName::DoesPackageExist(Better) ? Better : Plain;
	}

	// Degrees from one direction to another on the floor, -180..180.
	float Between(const FVector& From, const FVector& To)
	{
		return static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(From.X * To.Y - From.Y * To.X, From.X * To.X + From.Y * To.Y)));
	}

	FString UsesFile() { return FPaths::ProjectSavedDir() / TEXT("Gloam") / TEXT("FirstUses.txt"); }
	FString FirstUsesFile() { return FPaths::ProjectContentDir() / TEXT("Learned") / TEXT("FirstUses.txt"); }      // comes with the game

	const TCHAR* const HomeWord = TEXT("-1");               // the Mooring, in the file of first uses

	bool IsOurs(const FString& Package)
	{
		return Package.StartsWith(TEXT("/Game/")) && !Package.StartsWith(TEXT("/Game/Maps/"));
	}

	// Everything of one sort that came from a file of ours. What was made at run time lies inside an actor and must go with it.
	template <typename T>
	void HoldAll(TArray<TObjectPtr<UObject>>& Into)
	{
		for (TObjectIterator<T> It; It; ++It)
		{
			T* Each = *It;
			const UObject* Under = IsValid(Each) ? Each->GetOuter() : nullptr;
			if (!Under || !Under->IsA<UPackage>() || Each->HasAnyFlags(RF_NeedLoad | RF_NeedPostLoad)) { continue; }
			if (IsOurs(Under->GetName())) { Into.Add(Each); }
		}
	}
}

// ---------------------------------------------------------------- Rules

float GloamFlow4Rules::KeepDodge(float RestLeft)
{
	const float Rest = FMath::Max(RestLeft, 0.f);
	return Rest > GloamFeel::PressSeconds + DodgeStretch ? 0.f : FMath::Max(GloamFeel::PressSeconds, Rest + 0.06f);
}

bool GloamFlow4Rules::NearlyPaid(float Have, float Cost, float PerSecond, float Most)
{
	return Cost - Have <= FMath::Max(FMath::Max(PerSecond, 0.f) * GloamFeel::PressSeconds, FMath::Max(Most, 0.f) * 0.03f);
}

FVector2D GloamFlow4Rules::Ease(const FVector2D& Tilt)
{
	return Tilt * (0.8 + 0.2 * FMath::Min(Tilt.Size(), 1.0));
}

float GloamFlow4Rules::AimPull(float Past, float Full, float Fade)
{
	if (Past <= Full) { return 1.f; }
	const float Part = Fade > 0.01f ? FMath::Min((Past - Full) / Fade, 1.f) : 1.f;
	return 1.f - Part * Part * (3.f - 2.f * Part);
}

FVector GloamFlow4Rules::Follow(const FVector& At, const FVector& GoalWas, const FVector& GoalNow, float Speed, float DeltaTime, float Furthest)
{
	if (DeltaTime <= 0.f || Speed <= 0.f) { return DeltaTime <= 0.f ? At : GoalNow; }
	// The answer to: my speed is Speed times my distance from a goal that itself goes evenly.
	const double Fade = FMath::Exp(-static_cast<double>(Speed) * DeltaTime);
	const FVector Behind = (GoalNow - GoalWas) / (static_cast<double>(Speed) * DeltaTime);
	FVector Now = GoalNow - Behind * (1.0 - Fade) + (At - GoalWas) * Fade;
	if (Furthest > 0.f) { Now = GoalNow + (Now - GoalNow).GetClampedToMaxSize(Furthest); }
	return Now;
}

bool GloamFlow4Rules::ReadUse(const FString& Line, FGloamFirstUse& Out)
{
	TArray<FString> Parts;
	Line.TrimStartAndEnd().ParseIntoArray(Parts, TEXT("|"));
	if (Parts.Num() != 3 || !Parts[0].IsNumeric() || !Parts[1].IsNumeric()) { return false; }
	Out.Class = FCString::Atoi(*Parts[0]);
	Out.Biome = Parts[1] == GloamFlow4Local::HomeWord ? GloamCount<EGloamBiome>() : FCString::Atoi(*Parts[1]);
	Out.Package = Parts[2];
	return Out.Class >= 0 && Out.Class < GloamCount<EGloamHeroClass>() && Out.Biome >= 0 && Out.Biome <= GloamCount<EGloamBiome>()
		&& Out.Package.Len() < 200 && GloamFlow4Local::IsOurs(Out.Package) && FPackageName::IsValidLongPackageName(Out.Package);
}

FString GloamFlow4Rules::WriteUse(const FGloamFirstUse& Use)
{
	// The Mooring stands behind the last region in memory, but not in the file: that place moves with every new region.
	return FString::Printf(TEXT("%d|%s|%s"), Use.Class, Use.Biome >= GloamCount<EGloamBiome>() ? GloamFlow4Local::HomeWord : *FString::FromInt(Use.Biome), *Use.Package);
}

TArray<FString> GloamFlow4Rules::UsesFor(const TArray<FGloamFirstUse>& All, int32 Class, int32 Biome, int32 Most)
{
	TArray<FString> Out;
	for (int32 Index = All.Num() - 1; Index >= 0 && Out.Num() < Most; --Index)          // the newest first
	{
		const FGloamFirstUse& One = All[Index];
		if (One.Class != Class || Out.Contains(One.Package)) { continue; }
		const bool bHere = One.Biome == Biome || All.ContainsByPredicate([&One](const FGloamFirstUse& Other)
		{
			return Other.Class == One.Class && Other.Biome != One.Biome && Other.Package == One.Package;
		});
		if (bHere) { Out.Add(One.Package); }
	}
	return Out;
}

FVector2D FGloamStickCalm::Step(const FVector2D& Raw, float DeltaTime)
{
	constexpr double Out = 0.75;                        // of the way to the rim
	constexpr double Falling = 6.0;                     // tilt per second: a thumb that lets go, not one that eases off
	constexpr float Settles = 0.15f;                    // seconds until the spring of a stick is at rest
	const double Tilt = Raw.Size();
	const double Was = Last.Size();
	Last = Raw;
	SinceOut = Tilt > Out ? 0.f : FMath::Min(SinceOut + DeltaTime, 10.f);
	if (Tilt < 0.02)
	{
		if (SinceOut > Settles) { Way = FVector2D::ZeroVector; }
		return Raw;
	}
	const FVector2D Now = Raw / Tilt;
	if (SinceOut > 0.f && SinceOut < Settles && !Way.IsNearlyZero())
	{
		const double Along = Now | Way;
		if (Along > 0.0 && Was - Tilt > Falling * DeltaTime) { return Way * Tilt; }      // on its way home it wanders; the hero does not
		if (Along < -0.2 && Tilt < 0.5) { return FVector2D::ZeroVector; }                // swung past the middle. A real turn goes on to the rim
	}
	Way = Now;
	return Raw;
}

FVector FGloamAimBend::Step(const FVector& Raw, const FVector& Gap, float Radius, uint32 Whom, float Full, float Help, bool bNow, float DeltaTime)
{
	using namespace GloamFlow4Local;
	const FVector Stick = Raw.GetSafeNormal2D();
	if (Stick.IsNearlyZero()) { return Raw; }
	const float Turned = RawWas.IsNearlyZero() ? 180.f : Between(RawWas, Stick);
	const bool bJump = FMath::Abs(Turned) > 25.f;       // a new direction: nothing old may hang on to it
	const double Far = Gap.Size2D();
	const uint32 Foe = Far > 5.0 && Help > 0.f ? Whom : 0;
	const float Angle = Foe != 0 ? Between(Stick, Gap) : 0.f;

	float Wish = 0.f;
	if (Foe != 0)
	{
		const float Pace = FMath::Abs(Turned) / FMath::Max(DeltaTime, 0.001f);
		const bool bAway = !bNow && !bJump && Turned * Angle < 0.f && Pace > GloamFlow4Rules::AimLeave;
		Leaving = bNow ? 0.f : FMath::FInterpConstantTo(Leaving, bAway ? 1.f : 0.f, DeltaTime, bAway ? 12.f : 5.f);
		const float Past = FMath::Abs(Angle) - static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(static_cast<double>(Radius), Far)));
		Wish = GloamFlow4Rules::AimPull(Past, Full * (1.f - 0.5f * Leaving), GloamFlow4Rules::AimEdge * Help);
	}
	else
	{
		Leaving = 0.f;
	}

	const bool bOther = Foe != Held;
	if (bNow || bJump || bOther)
	{
		Pull = Wish;
		PullRate = 0.f;
	}
	else
	{
		GloamFeel::Settle(Pull, PullRate, Wish, DeltaTime, GloamFlow4Rules::AimSpring);
	}
	const FVector Bent = Stick.RotateAngleAxis(Angle * FMath::Clamp(Pull, 0.f, 1.f) * FMath::Clamp(Help, 0.f, 1.f), FVector::UpVector);
	if (bNow || bJump || AimWas.IsNearlyZero())
	{
		Rest = 0.f;
		RestRate = 0.f;
	}
	else if (bOther)
	{
		Rest = FMath::Clamp(Between(Bent, AimWas), -30.f, 30.f);                         // begin where it pointed, and glide over
		RestRate = 0.f;
	}
	else
	{
		GloamFeel::Settle(Rest, RestRate, 0.f, DeltaTime, GloamFlow4Rules::AimSpring);
	}
	Held = Foe;
	RawWas = Stick;
	AimWas = Bent.RotateAngleAxis(Rest, FVector::UpVector).GetSafeNormal2D();
	return AimWas;
}

// ---------------------------------------------------------------- The arm of the camera

// The engine's own follower asks for a share of the way in each frame. The length of a frame is then in the distance it keeps, and a
// long frame between short ones throws the picture forward and back. This one goes the way it would go with endless short frames.
void UGloamBoom4::UpdateDesiredArmLocation(bool bDoTrace, bool bDoLocationLag, bool bDoRotationLag, float DeltaTime)
{
	const FVector Wanted = GetComponentLocation() + TargetOffset;
	if (!bDoLocationLag || !GloamFlow4::IsOn())
	{
		Following = WantedWas = Wanted;
		bStarted = false;
		Super::UpdateDesiredArmLocation(bDoTrace, bDoLocationLag, bDoRotationLag, DeltaTime);
		return;
	}
	if (!bStarted)
	{
		// Go on from where the arm was, so that switching over does not jump.
		Following = PreviousDesiredLoc.IsZero() ? Wanted : Wanted + (PreviousDesiredLoc - Wanted).GetClampedToMaxSize(CameraLagMaxDistance);
		WantedWas = Wanted;
		bStarted = true;
	}
	Following = GloamFlow4Rules::Follow(Following, WantedWas, Wanted, CameraLagSpeed, DeltaTime, CameraLagMaxDistance);
	WantedWas = Wanted;

	const FVector Asked = TargetOffset;
	TargetOffset += Following - Wanted;
	Super::UpdateDesiredArmLocation(bDoTrace, false, bDoRotationLag, DeltaTime);
	TargetOffset = Asked;
}

// ---------------------------------------------------------------- The subsystem

UGloamFlow4* UGloamFlow4::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamFlow4>() : nullptr;
}

TStatId UGloamFlow4::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamFlow4, STATGROUP_Tickables);
}

bool UGloamFlow4::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UGloamFlow4::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	SpawnHandle = GetWorld()->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UGloamFlow4::ActorCame));
	FCoreDelegates::OnSyncLoadPackage.AddUObject(this, &UGloamFlow4::LoadSeen);
	FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddUObject(this, &UGloamFlow4::CleanBegins);
	FCoreUObjectDelegates::GetPostGarbageCollect().AddUObject(this, &UGloamFlow4::CleanEnds);
}

void UGloamFlow4::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	for (TActorIterator<AGloamCreature> It(&InWorld); It; ++It) { Roster.AddUnique(*It); }
	ReadUses();
}

void UGloamFlow4::Deinitialize()
{
	if (bUsesNew) { SaveUses(); }
	if (const UWorld* World = GetWorld()) { World->RemoveOnActorSpawnedHandler(SpawnHandle); }
	FCoreDelegates::OnSyncLoadPackage.RemoveAll(this);
	FCoreUObjectDelegates::GetPreGarbageCollectDelegate().RemoveAll(this);
	FCoreUObjectDelegates::GetPostGarbageCollect().RemoveAll(this);
	Warm.Reset();
	Held.Reset();
	Roster.Reset();
	Super::Deinitialize();
}

void UGloamFlow4::ActorCame(AActor* Who)
{
	if (AGloamCreature* Creature = ::Cast<AGloamCreature>(Who)) { Roster.Add(Creature); }
}

void UGloamFlow4::Gather(const FVector& Centre, float Radius, TArray<AGloamCreature*>& Out) const
{
	Out.Reset();
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Roster)
	{
		AGloamCreature* Each = Entry.Get();
		if (!GloamSides::IsFoe(Each) || !Each->IsUp()) { continue; }
		const UCapsuleComponent* Capsule = Each->GetCapsuleComponent();
		const float Body = Capsule ? Capsule->GetScaledCapsuleRadius() : 30.f;
		if (FVector::DistSquared2D(Each->GetActorLocation(), Centre) <= FMath::Square(static_cast<double>(Radius) + Body)) { Out.Add(Each); }
	}
}

void UGloamFlow4::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	using namespace GloamFlow4Local;
	const double Now = FPlatformTime::Seconds();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const bool bReadyNow = Mode && Mode->IsFloorReady();

	if (bReadyNow && !bWasReady)
	{
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		BiomeNow = Info.IsMooring() ? GloamCount<EGloamBiome>() : GloamIndex(Info.Biome);
		LastLoad = LoadBegan > 0.0 ? static_cast<float>(Now - LoadBegan) : 0.f;
		LastRestart = FellAt > 0.0 && !Info.IsMooring() ? static_cast<float>(Now - FellAt) : 0.f;
		++Loads;
		if (LastRestart > 0.f) { UE_LOG(LogGloam, Log, TEXT("FEEL up again: %.2f s after the fall, of these %.2f s of loading"), LastRestart, LastLoad); }
		LoadBegan = FellAt = 0.0;
		Held.Reset();                                          // the new floor holds what it uses
		bLowTold = false;
		bWaitsForDodge = false;
	}
	else if (!bReadyNow && bWasReady)
	{
		LoadBegan = Now;
	}

	if (!bReadyNow)
	{
		// The clean-up between two floors comes first, or it would take away what has just been loaded.
		if (bWarmWanted && GFrameCounter >= WarmFrom && Mode && Mode->GetFloorInfo().Cells.Num() > 0) { BeginWarm(Mode->GetFloorInfo()); }
		for (FTimes& Each : Times) { Each.Since = 0.0; }
		bWasReady = false;
		return;
	}

	if (bWasReady && LastTick + 1 == GFrameCounter) { MeasureFrame(Mode->GetFloorInfo().Floor); }
	LastTick = GFrameCounter;
	bWasReady = true;

	for (int32 Index = 0; Index < static_cast<int32>(EGloamHand::Count); ++Index)
	{
		if (Times[Index].Since > 0.0 && Now - Times[Index].Since > LostAfter)
		{
			Times[Index].Since = 0.0;
			// A blow that never fell belongs to a skill that never began or was broken off by a dodge; the skill counts it.
			Times[Index].Lost += Index != static_cast<int32>(EGloamHand::Blow) ? 1 : 0;
		}
	}

	RosterClock -= DeltaTime;
	if (RosterClock <= 0.f)
	{
		RosterClock = 1.f;
		Roster.RemoveAll([](const TWeakObjectPtr<AGloamCreature>& Entry) { return !Entry.IsValid(); });      // in order, so that ties fall as before
	}
	if (AGloamWizard* Hero = AGloamWizard::Find(this))
	{
		if (!Hero->IsUp() && FellAt <= 0.0) { FellAt = Now; }
		HeroClassNow = GloamIndex(Hero->HeroClass());
		if (const UGloamBody* Body = Hero->GetBody()) { HeroShape = Body->GetSkeletalMeshAsset(); }
		WatchHero(*Hero);
	}
	PlayPulses(DeltaTime);

	// Memory is cleaned once a minute, and that can cost a long frame. In a fight it waits; the first calm moment is soon enough.
	const bool bFight = Mode->GetDanger() > PutOffDanger;
	if (GloamFlow4::IsOn() && bFight && CleanPutOff < PutOffMost && GEngine && !IsIncrementalPurgePending() && !IsIncrementalReachabilityAnalysisPending())
	{
		CleanPutOff += DeltaTime;
		GEngine->DelayGarbageCollection();
	}

	if (StutterLeft > 0.f)
	{
		StutterLeft -= static_cast<float>(FApp::GetDeltaTime());
		if (GFrameCounter % 3 == 0) { FPlatformProcess::Sleep(StutterBy); }
	}
}

// ---------------------------------------------------------------- The meter

void UGloamFlow4::Press(EGloamHand What)
{
	const int32 Index = static_cast<int32>(What);
	if (Index >= static_cast<int32>(EGloamHand::Count)) { return; }
	FTimes& Mine = Times[Index];
	if (Mine.Since > 0.0) { return; }                          // pressed again while the first still waits: count from the first
	++Mine.Presses;
	Mine.Since = FApp::GetCurrentTime();                       // the pad is read at the start of a frame
	Mine.Frame = GFrameCounter;
}

void UGloamFlow4::Act(EGloamHand What)
{
	const int32 Index = static_cast<int32>(What);
	if (Index >= static_cast<int32>(EGloamHand::Count) || Times[Index].Since <= 0.0) { return; }
	FTimes& Mine = Times[Index];
	const float Took = static_cast<float>(FMath::Max(FPlatformTime::Seconds() - Mine.Since, 0.0));
	Mine.Since = 0.0;
	Mine.Ring[Mine.Answers % FTimes::Room] = Took;
	++Mine.Answers;
	Mine.Later += Mine.Frame != GFrameCounter ? 1 : 0;
	Mine.Worst = FMath::Max(Mine.Worst, Took);
}

// The skill has begun, and its blow is timed from the same press.
void UGloamFlow4::Begun()
{
	const FTimes& Skill = Times[static_cast<int32>(EGloamHand::Skill)];
	FTimes& Blow = Times[static_cast<int32>(EGloamHand::Blow)];
	if (Skill.Since > 0.0)
	{
		++Blow.Presses;
		Blow.Since = Skill.Since;
		Blow.Frame = Skill.Frame;
	}
}

void UGloamFlow4::Refuse(EGloamHand What)
{
	const int32 Index = static_cast<int32>(What);
	if (Index >= static_cast<int32>(EGloamHand::Count) || Times[Index].Since <= 0.0) { return; }
	Times[Index].Since = 0.0;
	++Times[Index].Refused;
}

void UGloamFlow4::LoadSeen(const FString& Package)
{
	if (!IsInGameThread()) { return; }
	FNote& Note = Notes[NextNote];
	NextNote = (NextNote + 1) % NoteRoom;
	Note.Frame = GFrameCounter;
	Note.Package = Package;
	if (!bWasReady || !bUsesRead || !GloamFlow4Local::IsOurs(Package)) { return; }
	FGloamFirstUse Use;
	Use.Class = HeroClassNow;
	Use.Biome = BiomeNow;
	Use.Package = Package;
	if (Uses.Contains(Use)) { return; }
	if (Uses.Num() >= GloamFlow4Local::UsesMost) { Uses.RemoveAt(0); }
	Uses.Add(MoveTemp(Use));
	bUsesNew = true;
}

void UGloamFlow4::CleanBegins()
{
	CleanSince = FPlatformTime::Seconds();
}

void UGloamFlow4::CleanEnds()
{
	CleanSeconds = CleanSince > 0.0 ? static_cast<float>(FPlatformTime::Seconds() - CleanSince) : 0.f;
	CleanFrame = GFrameCounter;
	CleanPutOff = 0.f;
}

// The time the engine gives for this frame is the length of the one before, so its loads are looked for there.
void UGloamFlow4::MeasureFrame(int32 Floor)
{
	using namespace GloamFlow4Local;
	if (UGloamTour::JustShot()) { return; }
	const float Took = static_cast<float>(FApp::GetDeltaTime());
	++Frames;
	FrameSum += Took;
	FrameWorst = FMath::Max(FrameWorst, Took);
	++FrameBars[FMath::Clamp(FMath::FloorToInt32(Took * 1000.f), 0, Bars - 1)];
	if (Took < SlowFrame) { return; }

	int32 Place = INDEX_NONE;
	if (Slow.Num() < SlowMost) { Place = Slow.AddDefaulted(); }
	else
	{
		for (int32 Index = 0; Index < Slow.Num(); ++Index)
		{
			if (Slow[Index].Seconds < Took && (Place == INDEX_NONE || Slow[Index].Seconds < Slow[Place].Seconds)) { Place = Index; }
		}
	}
	if (Place == INDEX_NONE) { return; }
	FSlow& One = Slow[Place];
	One.Seconds = Took;
	One.At = static_cast<float>(FrameSum);
	One.Floor = Floor;
	One.Clean = CleanFrame + 1 == GFrameCounter ? FMath::Min(CleanSeconds, Took) : 0.f;
	One.Loads.Reset();
	for (int32 Step = 0; Step < NoteRoom; ++Step)
	{
		const FNote& Note = Notes[(NextNote + Step) % NoteRoom];
		if (Note.Frame != 0 && Note.Frame + 1 == GFrameCounter)
		{
			if (!One.Loads.IsEmpty()) { One.Loads += TEXT(", "); }
			One.Loads += Note.Package;
		}
	}
}

void UGloamFlow4::ResetMeter()
{
	for (FTimes& Each : Times) { Each = FTimes(); }
	for (int32& Each : FrameBars) { Each = 0; }
	Slow.Reset();
	Frames = 0;
	FrameSum = 0.0;
	FrameWorst = 0.f;
}

void UGloamFlow4::Report() const
{
	using namespace GloamFlow4Local;
	UE_LOG(LogGloam, Log, TEXT("FEEL report. Smooth play is %s. Times run from the start of the frame that read the button; the pad's own delay and the screen come on top."), GloamFlow4::IsOn() ? TEXT("on") : TEXT("off"));
	for (int32 Index = 0; Index < static_cast<int32>(EGloamHand::Count); ++Index)
	{
		const FTimes& Mine = Times[Index];
		TArray<float> Sorted;
		const int32 Known = FMath::Min(Mine.Answers, FTimes::Room);
		Sorted.Append(Mine.Ring, Known);
		Sorted.Sort();
		UE_LOG(LogGloam, Log, TEXT("FEEL %s: %d presses, %d answered (%d in a later frame), typical %.1f ms, one in ten over %.1f ms, worst %.1f ms, %d refused, %d came to nothing"),
			HandNames[Index], Mine.Presses, Mine.Answers, Mine.Later, Known > 0 ? Sorted[Known / 2] * 1000.f : 0.f, Known > 0 ? Sorted[Known * 9 / 10] * 1000.f : 0.f,
			Mine.Worst * 1000.f, Mine.Refused, Mine.Lost);
	}
	int32 Beyond = 0;
	int32 Hundredth = Bars - 1;
	for (; Hundredth > 0 && Beyond + FrameBars[Hundredth] <= Frames / 100; --Hundredth) { Beyond += FrameBars[Hundredth]; }
	int32 Long = 0;
	for (int32 Bar = 25; Bar < Bars; ++Bar) { Long += FrameBars[Bar]; }
	UE_LOG(LogGloam, Log, TEXT("FEEL frames: %d in play, average %.1f ms, ninety-nine in a hundred within %d ms, worst %.1f ms, %d over 25 ms"),
		Frames, Frames > 0 ? FrameSum / Frames * 1000.0 : 0.0, Hundredth + 1, FrameWorst * 1000.f, Long);
	TArray<FSlow> Worst = Slow;
	Worst.Sort([](const FSlow& A, const FSlow& B) { return A.Seconds > B.Seconds; });
	for (const FSlow& One : Worst)
	{
		UE_LOG(LogGloam, Log, TEXT("FEEL long frame: %.1f ms, %.1f s into play, floor %d, clean-up %.1f ms, loaded: %s"), One.Seconds * 1000.f, One.At, One.Floor,
			One.Clean * 1000.f, One.Loads.IsEmpty() ? TEXT("nothing") : *One.Loads);
	}
	UE_LOG(LogGloam, Log, TEXT("FEEL floors: %d loaded, the last in %.2f s; the last fall was followed by play after %.2f s"), Loads, LastLoad, LastRestart);
	int32 Standing = 0;
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Roster) { Standing += Entry.IsValid() && Entry->IsUp() ? 1 : 0; }
	UE_LOG(LogGloam, Log, TEXT("FEEL made ready: %d things for this floor, %d first uses known, %d creatures in the list"), WarmMeshes.Num(), Uses.Num(), Standing);
}

void UGloamFlow4::Stutter(float Milliseconds, float Seconds)
{
	StutterBy = FMath::Clamp(Milliseconds, 0.f, 60.f) * 0.001f;
	StutterLeft = StutterBy > 0.f ? FMath::Clamp(Seconds, 0.f, 20.f) : 0.f;
}

// ---------------------------------------------------------------- Rumble

bool UGloamFlow4::Tell(EGloamTell What)
{
	using namespace GloamFlow4Local;
	const int32 Kind = static_cast<int32>(What);
	const AGloamController* Pad = AGloamController::Find(this);
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	if (Kind >= static_cast<int32>(EGloamTell::Count) || !GloamFlow4::IsOn() || !Pad || !Pad->IsUsingPad() || !Game || !Game->GetOptions().bRumble) { return false; }
	if (TellRest[Kind] > 0.f) { return true; }
	TellRest[Kind] = TellRests[Kind];
	for (const FBeat& Beat : Beats)
	{
		if (Beat.What != What) { continue; }
		for (FPulse& Free : Pulses)
		{
			if (Free.Seconds > 0.f) { continue; }
			Free.Wait = Beat.Wait;
			Free.Thump = Beat.Thump;
			Free.Buzz = Beat.Buzz;
			Free.Seconds = Beat.Seconds;
			break;
		}
	}
	PlayPulses(0.f);                                           // the first one at once
	return true;
}

void UGloamFlow4::PlayPulses(float DeltaTime)
{
	for (float& Each : TellRest) { Each = FMath::Max(Each - DeltaTime, 0.f); }
	AGloamController* Pad = nullptr;
	for (FPulse& Each : Pulses)
	{
		if (Each.Seconds <= 0.f || (Each.Wait -= DeltaTime) > 0.f) { continue; }
		if (!Pad) { Pad = AGloamController::Find(this); }
		if (Pad)
		{
			// Left large, left small, right large, right small.
			if (Each.Thump > 0.f) { Pad->PlayDynamicForceFeedback(Each.Thump, Each.Seconds, true, false, true, false); }
			if (Each.Buzz > 0.f) { Pad->PlayDynamicForceFeedback(Each.Buzz, Each.Seconds, false, true, false, true); }
		}
		Each = FPulse();
	}
}

// Things that nobody has to report: they are seen by looking at the hero.
void UGloamFlow4::WatchHero(const AGloamWizard& Hero)
{
	using namespace GloamFlow4Local;
	const float Share = Hero.HealthFraction();
	if (Share > LowOver) { bLowTold = false; }
	else if (Share < LowHealth && Hero.IsUp() && !bLowTold)
	{
		bLowTold = true;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::HeartBeat); }       // with or without a pad that shakes
		Tell(EGloamTell::LowHealth);
	}
	if (bWaitsForDodge && Hero.DodgeFraction() <= 0.f)
	{
		bWaitsForDodge = false;
		if (Hero.IsUp()) { Tell(EGloamTell::Ready); }
	}
}

// ---------------------------------------------------------------- Between two floors

bool UGloamFlow4::HoldArt(int32 Floor, bool bHome)
{
	using namespace GloamFlow4Local;
	const double Now = FPlatformTime::Seconds();
	if (LoadBegan <= 0.0 || Now - LoadBegan > 0.5) { LoadBegan = Now; }                  // from the title nobody else saw it begin
	if (bUsesNew) { SaveUses(); }
	Warm.Reset();
	Held.Reset();
	WarmMeshes.Reset();
	const bool bSame = GloamFlow4::IsOn() && !bHome && !bLastHome && Floor == LastFloor && SameFloor < SameMost;
	SameFloor = bSame ? SameFloor + 1 : 0;
	LastFloor = Floor;
	bLastHome = bHome;
	if (!GloamFlow4::IsOn()) { return false; }

	// The clips and the figure of the hero are needed on every floor, but between two floors nobody wears them.
	HoldAll<UAnimSequence>(Held);
	if (HeroShape) { Held.Add(HeroShape); }
	if (bSame)
	{
		HoldAll<UStaticMesh>(Held);
		HoldAll<USkeletalMesh>(Held);
		HoldAll<UMaterialInterface>(Held);
		HoldAll<UTexture>(Held);
	}
	bWarmWanted = true;
	WarmFrom = GFrameCounter + 3;
	WarmWaits = 0.0;
	return bSame;
}

void UGloamFlow4::BeginWarm(const FGloamFloorInfo& Info)
{
	using namespace GloamFlow4Local;
	bWarmWanted = false;
	const UGloamHero* Life = UGloamGameInstance::HeroOf(this);
	if (!Life) { return; }
	HeroClassNow = GloamIndex(Life->HeroClass());
	TArray<FString> Packages;
	auto Mesh = [this, &Packages](const TCHAR* Name)
	{
		Packages.AddUnique(PackageOf(Name));
		WarmMeshes.AddUnique(FName(Name));
	};
	// The hero is made in the moment the cover opens. The figure, its clips and what it holds must be there by then.
	{
		FName Figure;
		EGloamStance Stance = EGloamStance::Staff;
		AGloamWizard::FigureOf(Life->HeroClass(), Figure, Stance);
		UGloamBody::Needs(Figure, Stance, Packages);
		UGloamBody::Needs(Figure, EGloamStance::Unarmed, Packages);          // the people of a floor, who hold nothing
		for (const EGloamSlot Slot : { EGloamSlot::Weapon, EGloamSlot::Offhand })
		{
			const FGloamItem& Item = Life->Worn(Slot);
			const FGloamItemBase* Base = Item.IsValid() ? GloamRules::FindBase(Item.Base) : nullptr;
			const FName Shape = Base ? GloamHdProps::Held(*Base, Item) : FName();
			if (!Shape.IsNone()) { Mesh(*Shape.ToString()); }
		}
	}
	for (const TCHAR* Name : AllMeshes) { Mesh(Name); }
	for (const FClassMesh& Row : ClassMeshes)
	{
		if (Row.Class == Life->HeroClass() || Row.Class == Life->Data().Calling) { Mesh(Row.Name); }
	}
	// The page of skills and the row of buttons show these in the first picture of play.
	const UEnum* Words = StaticEnum<EGloamSpell>();
	for (const EGloamSpell Spell : GloamRules::Class(Life->HeroClass()).Spells)
	{
		if (Life->RankOf(Spell) > 0) { Packages.AddUnique(TEXT("/Game/Icons/T_Spell_") + Words->GetNameStringByValue(static_cast<int64>(Spell))); }
	}
	Packages.AddUnique(TEXT("/Game/Icons/T_Spell_Slipstep"));
	if (!Info.IsMooring() && !Info.bBossFloor && GloamIndex(Info.Biome) < GloamCount<EGloamBiome>())
	{
		TArray<const TCHAR*> Signs;
		AGloamWildSigns::Shapes(Signs);
		for (const TCHAR* Name : Signs) { Mesh(Name); }
		const FGloamBiomeMask Here = FGloamBiomeMask::Bit(Info.Biome);
		for (const FKindBody& Row : KindBodies)
		{
			const FGloamFoeInfo& Kind = GloamRules::Foe(Row.Kind);
			if (Kind.MinFloor <= Info.Floor && (Kind.BiomeMask & Here) != 0) { Packages.AddUnique(FString(TEXT("/Game/Bodies/")) + Row.Name); }
		}
	}
	const int32 Place = Info.IsMooring() ? GloamCount<EGloamBiome>() : GloamIndex(Info.Biome);
	for (const FString& Learned : GloamFlow4Rules::UsesFor(Uses, HeroClassNow, Place, UsesFloor)) { Packages.AddUnique(Learned); }

	TArray<FSoftObjectPath> Paths;
	for (const FString& Package : Packages)
	{
		if (FPackageName::DoesPackageExist(Package)) { Paths.Add(FSoftObjectPath(Package + TEXT(".") + FPackageName::GetShortName(Package))); }
	}
	if (Paths.Num() > 0) { Warm = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths); }
}

// The first time an effect is made its shaders and its simulation are set up. All of them once, small and dark, while nobody can see it.
bool UGloamFlow4::ThrowSome()
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!FApp::CanEverRender() || !Player) { return true; }
	FVector Eye;
	FRotator Look;
	Player->GetPlayerViewPoint(Eye, Look);
	const FVector Way = Look.Vector();
	const FVector Seen = Eye + Way * (Way.Z < -0.05 && Eye.Z > 0.0 ? -Eye.Z / Way.Z : 600.0);

	constexpr int32 Sprays = static_cast<int32>(EGloamSpray::Count);
	const int32 Kinds = GloamCount<EGloamMote>();
	constexpr int32 Stains = static_cast<int32>(EGloamStain::Count);
	for (int32 Now = 0; Now < 3; ++Now, ++ThrowNext)
	{
		int32 Index = ThrowNext;
		if (Index < Sprays)
		{
			if (UGloamSparks* Real = UGloamSparks::Get(this))
			{
				FGloamSpray Small;
				Small.Tint = FLinearColor(0.02f, 0.02f, 0.02f, 0.02f);
				Small.Glow = 0.02f;
				Small.Count = 2.f;
				Small.Mass = 2.f;
				Small.Speed = 40.f;
				Small.Life = 0.12f;
				Small.Reach = FVector(0.0, 0.0, 60.0);
				Real->Throw(static_cast<EGloamSpray>(Index), FVector(0.0, 0.0, 40.0), Small, 3);        // no hero has stood anywhere yet, so near is the middle of the world
			}
			continue;
		}
		Index -= Sprays;
		if (Index < Kinds)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(static_cast<EGloamMote>(Index), Seen + FVector(0.0, 0.0, 300.0), FVector::UpVector, 1, 20.f, 0.1f, 0.2f); }
			continue;
		}
		Index -= Kinds;
		if (Index < Stains)
		{
			// The view takes all marks away again while no floor is ready.
			if (UGloamView* View = UGloamView::Get(this)) { View->Stain(Seen, 20.f, static_cast<EGloamStain>(Index), EGloamElement::Force, 0.f); }
			continue;
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Beam(Seen, Seen + FVector(0.0, 0.0, 40.0), 4.f, 0.05f, EGloamElement::Force);
			Fx->Haze(Seen, 40.f, 0.05f);
			Fx->EndPool(Fx->LootBeam(Seen, EGloamRarity::Etched));
		}
		return true;
	}
	return false;
}

bool UGloamFlow4::WarmUp()
{
	using namespace GloamFlow4Local;
	const double Now = FPlatformTime::Seconds();
	if (WarmWaits <= 0.0) { WarmWaits = Now; }
	if (!bAllThrown)
	{
		bAllThrown = ThrowSome();
		return false;
	}
	const bool bLoads = bWarmWanted || (Warm.IsValid() && !Warm->HasLoadCompleted() && !Warm->WasCanceled());
	if (bLoads && Now - WarmWaits < WarmMost) { return false; }
	bWarmWanted = false;
	if (UGloamAssets* Assets = bLoads ? nullptr : UGloamAssets::Get(this))
	{
		// They are in memory now, so this only writes them into the book that everybody asks.
		for (const FName& Name : WarmMeshes) { Assets->Find(Name); }
		Assets->Material(EGloamMat::Glow);
		Assets->Material(EGloamMat::Veil);
	}
	return true;
}

// ---------------------------------------------------------------- What play has loaded before

void UGloamFlow4::ReadUses()
{
	Uses.Reset();
	bUsesNew = false;
	bUsesRead = true;
	// What came with the game first and the player's own after it: the newest are the last in the list.
	for (const FString& File : { GloamFlow4Local::FirstUsesFile(), GloamFlow4Local::UsesFile() })
	{
		TArray<FString> Lines;
		if (!FPaths::FileExists(File) || !FFileHelper::LoadFileToStringArray(Lines, *File)) { continue; }
		for (const FString& Line : Lines)
		{
			FGloamFirstUse Use;
			if (Uses.Num() < GloamFlow4Local::UsesMost && GloamFlow4Rules::ReadUse(Line, Use)) { Uses.AddUnique(Use); }
		}
	}
}

// For the title, where no hero is chosen and no floor is known yet.
void GloamPipelines::CommonShapes(EGloamHeroClass Who, TArray<FString>& Packages)
{
	for (const TCHAR* Name : GloamFlow4Local::AllMeshes) { Packages.AddUnique(GloamFlow4Local::PackageOf(Name)); }
	for (const GloamFlow4Local::FClassMesh& Row : GloamFlow4Local::ClassMeshes) { if (Row.Class == Who) { Packages.AddUnique(GloamFlow4Local::PackageOf(Row.Name)); } }
}

void UGloamFlow4::SaveUses()
{
	bUsesNew = false;
	TArray<FString> Lines;
	for (const FGloamFirstUse& Use : Uses) { Lines.Add(GloamFlow4Rules::WriteUse(Use)); }
	FFileHelper::SaveStringArrayToFile(Lines, *GloamFlow4Local::UsesFile(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void UGloamFlow4::ListUses() const
{
	for (const FGloamFirstUse& Use : Uses)
	{
		const FText Region = Use.Biome < GloamCount<EGloamBiome>() ? GloamRules::BiomeName(static_cast<EGloamBiome>(Use.Biome)) : FText::FromString(TEXT("The Mooring"));
		UE_LOG(LogGloam, Log, TEXT("FEEL first use: %s, %s: %s"), *StaticEnum<EGloamHeroClass>()->GetNameStringByValue(Use.Class), *Region.ToString(), *Use.Package);
	}
	UE_LOG(LogGloam, Log, TEXT("FEEL %d first uses are known. They are loaded behind the cover from the next floor on."), Uses.Num());
}

void UGloamFlow4::ForgetUses()
{
	Uses.Reset();
	SaveUses();
}

// ---------------------------------------------------------------- One line for everybody else

bool GloamFlow4::IsOn()
{
	return GloamFlow4Local::SmoothSwitch.GetValueOnGameThread() != 0;
}

void GloamFlow4::Pressed(const UObject* Context, EGloamHand What)
{
	if (UGloamFlow4* Flow = UGloamFlow4::Get(Context))
	{
		Flow->Press(What);
	}
}

void GloamFlow4::Acted(const UObject* Context, EGloamHand What)
{
	UGloamFlow4* Flow = UGloamFlow4::Get(Context);
	if (!Flow) { return; }
	if (What == EGloamHand::Skill) { Flow->Begun(); }
	Flow->Act(What);
	if (What == EGloamHand::Use) { Flow->Tell(EGloamTell::Took); }
	if (What == EGloamHand::Tonic) { Flow->Tell(EGloamTell::Drink); }
}

void GloamFlow4::Refused(const UObject* Context, EGloamHand What)
{
	if (UGloamFlow4* Flow = UGloamFlow4::Get(Context))
	{
		Flow->Refuse(What);
		Flow->Tell(EGloamTell::Refused);
	}
}

bool GloamFlow4::Tell(const UObject* Context, EGloamTell What)
{
	UGloamFlow4* Flow = UGloamFlow4::Get(Context);
	return Flow && Flow->Tell(What);
}

float GloamFlow4::DodgePressed(const UObject* Context, float RestLeft)
{
	Pressed(Context, EGloamHand::Dodge);
	if (!IsOn()) { return GloamFeel::PressSeconds; }
	const float Keep = GloamFlow4Rules::KeepDodge(RestLeft);
	if (Keep <= 0.f)
	{
		Refused(Context, EGloamHand::Dodge);
		if (UGloamFlow4* Flow = UGloamFlow4::Get(Context)) { Flow->DodgeMissed(); }
	}
	return Keep;
}

bool GloamFlow4::NearlyPaid(float Have, float Cost, float PerSecond, float Most)
{
	return IsOn() && GloamFlow4Rules::NearlyPaid(Have, Cost, PerSecond, Most);
}

FVector GloamFlow4::BendAim(const AGloamWizard& Hero, const FVector& Raw, const AActor* Full, const AActor* Edge, float Degrees, float Help, bool bNow, float DeltaTime)
{
	UGloamFlow4* Flow = IsOn() ? UGloamFlow4::Get(&Hero) : nullptr;
	const AActor* Foe = Flow ? Edge : Full;
	const FVector Gap = Foe ? FVector(Foe->GetActorLocation().X - Hero.GetActorLocation().X, Foe->GetActorLocation().Y - Hero.GetActorLocation().Y, 0.0) : FVector::ZeroVector;
	if (Flow)
	{
		return Flow->Bend.Step(Raw, Gap, Foe ? Foe->GetSimpleCollisionRadius() : 0.f, Foe ? Foe->GetUniqueID() + 1u : 0u, Degrees, Help, bNow, DeltaTime);
	}
	if (!Foe) { return Raw; }
	const FVector Bent = FMath::Lerp(Raw, Gap.GetSafeNormal(), Help).GetSafeNormal();
	return Bent.IsNearlyZero() ? Raw : Bent;
}

bool GloamFlow4::Gather(const UWorld* World, const FVector& Centre, float Radius, TArray<AGloamCreature*>& Out)
{
	const UGloamFlow4* Flow = World ? World->GetSubsystem<UGloamFlow4>() : nullptr;
	if (!Flow) { return false; }
	Flow->Gather(Centre, Radius, Out);
	return true;
}

bool GloamFlow4::FallSkipped(const UObject* Context, float Since)
{
	if (!IsOn() || Since < GloamFlow4Rules::FallLeast) { return false; }
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	if (!Player) { return false; }
	for (const FKey& Key : { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_Special_Right, EKeys::Enter, EKeys::SpaceBar, EKeys::E })
	{
		if (Player->WasInputKeyJustPressed(Key)) { return true; }
	}
	return false;
}

bool GloamFlow4::HoldArt(const UObject* Context, int32 Floor, bool bHome)
{
	UGloamFlow4* Flow = UGloamFlow4::Get(Context);
	return Flow && Flow->HoldArt(Floor, bHome);
}

double GloamFlow4::LoadSlice(double Usual)
{
	return IsOn() ? FMath::Max(Usual, GloamFlow4Local::SliceMost) : Usual;
}

bool GloamFlow4::WarmUp(const UObject* Context)
{
	UGloamFlow4* Flow = IsOn() ? UGloamFlow4::Get(Context) : nullptr;
	return !Flow || Flow->WarmUp();
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamFlow4Local
{
	void ReportCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamFlow4* Flow = UGloamFlow4::Get(World);
		if (!Flow) { return; }
		Flow->Report();
		if (Args.Num() > 0 && Args[0] == TEXT("reset")) { Flow->ResetMeter(); }
	}

	void LearnedCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamFlow4* Flow = UGloamFlow4::Get(World);
		if (!Flow) { return; }
		if (Args.Num() > 0 && Args[0] == TEXT("forget")) { Flow->ForgetUses(); }
		Flow->ListUses();
	}

	void TellCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamFlow4* Flow = UGloamFlow4::Get(World);
		for (int32 Index = 0; Flow && Args.Num() > 0 && Index < static_cast<int32>(EGloamTell::Count); ++Index)
		{
			if (Args[0] != TellNames[Index]) { continue; }
			const bool bFelt = Flow->Tell(static_cast<EGloamTell>(Index));
			UE_LOG(LogGloam, Log, TEXT("FEEL the pad says %s%s"), TellNames[Index], bFelt ? TEXT("") : TEXT(", but there is no pad in use or rumble is off"));
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Feel.Tell refused|ready|took|drink|low|level"));
	}

	void StutterCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (UGloamFlow4* Flow = UGloamFlow4::Get(World)) { Flow->Stutter(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 12.f, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 6.f); }
	}

	FAutoConsoleCommandWithWorldAndArgs ReportConsole(TEXT("Gloam.Feel.Report"),
		TEXT("Writes button-to-act times, the longest frames and what was loaded in them, and how long the last floor took. Gloam.Feel.Report reset: and begins anew."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ReportCommand));
	FAutoConsoleCommandWithWorldAndArgs LearnedConsole(TEXT("Gloam.Feel.Learned"),
		TEXT("Lists what play had to load in the middle of a floor; from then on it is loaded behind the cover. Gloam.Feel.Learned forget: begins anew."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&LearnedCommand));
	FAutoConsoleCommandWithWorldAndArgs TellConsole(TEXT("Gloam.Feel.Tell"),
		TEXT("Plays one rumble on the pad: refused, ready, took, drink, low or level."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TellCommand));
	FAutoConsoleCommandWithWorldAndArgs StutterConsole(TEXT("Gloam.Feel.Stutter"),
		TEXT("Makes every third frame longer, to see whether the camera stays calm: Gloam.Feel.Stutter <ms> [seconds]."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&StutterCommand));
}
#endif
