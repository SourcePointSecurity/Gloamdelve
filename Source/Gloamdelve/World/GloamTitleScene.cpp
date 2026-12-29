#include "World/GloamTitleScene.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Rules/GloamQuality.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamFolkOfMooring.h"
#include "World/GloamLayout.h"
#include "World/GloamMooring.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "PipelineStateCache.h"

namespace GloamTitleSceneLocal
{
	TAutoConsoleVariable<int32> SceneSwitch(TEXT("Gloam.Title.Scene"), 1, TEXT("1: the harbor stands behind the title. 0: the flat drawing. From the next time the title comes up"));

	constexpr double BuildSlice = 0.004;                // seconds of building in one picture: the menu has to stay quick
	constexpr float FadeSeconds = 1.4f;
	constexpr float SettleLeast = 0.6f;                 // the eye gets used to the dark, and the first pictures sharpen
	constexpr float SettleMost = 12.f;                  // shaders that are still being made
	constexpr float LoadMost = 40.f;                    // a disk slower than this keeps the flat drawing
	constexpr double SeaLevel = -42.0;

	enum class EStep : uint8 { Off, Load, Build, People, Settle, Shown };

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		EStep Step = EStep::Off;
		TSharedPtr<FStreamableHandle> Art;
		FGloamLayout Layout;
		FGloamFloorInfo Info;
		FGloamFlowGrid Grid;
		FGloamHeroSummary Who;
		bool bWho = false;
		TWeakObjectPtr<ACameraActor> Camera;
		TWeakObjectPtr<UGloamBody> Hero;
		TArray<TWeakObjectPtr<AActor>> Things;          // everything that has to go again
		float InStep = 0.f;
		float Share = 0.f;
		double Seconds = 0.0;
		float ActClock = 4.f;
		double Began = 0.0;
	};
	FState State;

	// Set by the console, to find a better place for the camera. Added to nothing: they replace the shot.
	bool bOwnShot = false;
	GloamTitleScene::FShot OwnShot;

	// What cannot be done without. The rest may be missing, as anywhere in the game.
	const TCHAR* const Needed[] = { TEXT("SM_Moor_Raft"), TEXT("SM_Moor_Water"), TEXT("SM_Moor_Bell"), TEXT("SM_Moor_Rail"), TEXT("SM_Moor_Gantry") };
	const TCHAR* const Wanted[] = { TEXT("SM_Moor_RaftWorn"), TEXT("SM_Moor_LampString"), TEXT("SM_Moor_Post"), TEXT("SM_Moor_Boat"), TEXT("SM_Moor_Barrels"), TEXT("SM_Moor_Nets"),
		TEXT("SM_Moor_ChartTable"), TEXT("SM_Moor_LensBench"), TEXT("SM_Moor_Forge"), TEXT("SM_Moor_Hut"), TEXT("SM_Moor_Stall"), TEXT("SM_Moor_FirePit"), TEXT("SM_Moor_Seat"),
		TEXT("SM_Moor_Gramophone") };
	const TCHAR* const Detailed[] = { TEXT("SM_Moor_Bell"), TEXT("SM_Moor_Stall") };        // each has a version for the quality level, see GloamHdProps

	// Tours that are not about the title start a floor at once: for them it would only be work.
	bool IsWanted()
	{
		FString Tour;
		if (SceneSwitch.GetValueOnGameThread() == 0 || !FApp::CanEverRender()) { return false; }
		return !FParse::Value(FCommandLine::Get(), TEXT("-GloamTour="), Tour) || Tour.Contains(TEXT("title")) || Tour.Contains(TEXT("first"));
	}

	FString PathOf(const FString& Package) { return Package + TEXT(".") + FPackageName::GetShortName(Package); }

	AGloamFloorBuilder* BuilderOf(UWorld* World)
	{
		TActorIterator<AGloamFloorBuilder> It(World);
		return It ? *It : nullptr;
	}

	FActorSpawnParameters Always()
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return Params;
	}

	// One mesh somewhere, on an actor of the engine's own.
	AActor* Put(UWorld* World, FName Mesh, const FVector& At, float Yaw, float Scale, bool bShadow)
	{
		UGloamAssets* Assets = UGloamAssets::Get(World);
		if (!Assets || Assets->Find(Mesh).bStandIn || !Assets->Find(Mesh).Mesh) { return nullptr; }
		AActor* Holder = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Always());
		if (!Holder) { return nullptr; }
		USceneComponent* Joint = NewObject<USceneComponent>(Holder, TEXT("Joint"));
		Joint->SetMobility(EComponentMobility::Movable);
		Holder->SetRootComponent(Joint);
		Joint->RegisterComponent();
		Joint->SetWorldTransform(FTransform(FRotator(0.f, Yaw, 0.f), At, FVector(Scale)));
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Holder, TEXT("Part"));
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetupAttachment(Joint);
		Part->RegisterComponent();
		Assets->Dress(Part, Mesh);
		Part->SetCastShadow(bShadow);
		State.Things.Add(Holder);
		return Holder;
	}

	void Light(AActor* Holder, const FVector& Above, float Candela, float Radius, const FLinearColor& Tone)
	{
		if (!Holder) { return; }
		UPointLightComponent* Lamp = NewObject<UPointLightComponent>(Holder, TEXT("Lamp"));
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetupAttachment(Holder->GetRootComponent());
		Lamp->RegisterComponent();
		Lamp->SetRelativeLocation(Above);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(Candela);
		Lamp->SetAttenuationRadius(Radius);
		Lamp->SetLightColor(Tone);
		Lamp->SetCastShadows(false);
	}

	void StandHero(UWorld* World)
	{
		if (!State.bWho) { return; }
		const FTransform Spot = GloamTitleScene::HeroSpot();
		AActor* Holder = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Always());
		if (!Holder) { return; }
		State.Things.Add(Holder);
		USceneComponent* Joint = NewObject<USceneComponent>(Holder, TEXT("Joint"));
		Joint->SetMobility(EComponentMobility::Movable);
		Holder->SetRootComponent(Joint);
		Joint->RegisterComponent();
		Joint->SetWorldTransform(Spot);
		UGloamBody* Body = NewObject<UGloamBody>(Holder, TEXT("Hero"));
		Body->SetupAttachment(Joint);
		Body->RegisterComponent();
		FName Figure;
		EGloamStance Stance = EGloamStance::Unarmed;
		AGloamWizard::FigureOf(State.Who.HeroClass, Figure, Stance);
		if (!Body->Dress(Figure, Stance)) { return; }       // the bell alone is a picture too
		State.Hero = Body;
	}

	void Arrange(UWorld* World)
	{
		// The rails end the raft at 2400, and the builder's water ends at 6000: from here one looks further. One great sheet a hand
		// lower goes on to where the fog has taken everything.
		Put(World, TEXT("SM_Moor_Water"), FVector(23000.0, 23000.0, SeaLevel - 8.0), 0.f, 12.f, false);
		AActor* Bell = Put(World, TEXT("SM_Moor_Bell"), GloamMooring::BellAt(), 0.f, 1.f, true);
		Light(Bell, FVector(-190.0, -60.0, 215.0), 14.f, 700.f, FLinearColor(1.f, 0.62f, 0.30f));
		// Others are out tonight.
		struct FBoat { FVector At; float Yaw; float Candela; };
		const FBoat Boats[] = { { FVector(4300.0, 3050.0, -48.0), 118.f, 30.f }, { FVector(5200.0, 6900.0, -48.0), 20.f, 46.f }, { FVector(9800.0, 6200.0, -48.0), 75.f, 80.f } };
		for (const FBoat& One : Boats) { Light(Put(World, TEXT("SM_Moor_Boat"), One.At, One.Yaw, 1.f, false), FVector(0.0, 0.0, 190.0), One.Candela, 1400.f, FLinearColor(1.f, 0.58f, 0.25f)); }

		StandHero(World);
		// Orla at her charts, on the far side of the menu's edge.
		for (const FGloamFolkPlace& Place : GloamMooring::Folk())
		{
			if (Place.Who != EGloamFolk::Orla) { continue; }
			AGloamMooringPerson* Person = World->SpawnActor<AGloamMooringPerson>(AGloamMooringPerson::StaticClass(), Place.At + FVector(0.0, 0.0, 90.0), FRotator(0.f, Place.Yaw, 0.f), Always());
			if (Person) { Person->BeFolk(Place.Who); State.Things.Add(Person); }
		}
	}

	void MoveCamera()
	{
		ACameraActor* Camera = State.Camera.Get();
		if (!Camera) { return; }
		const GloamTitleScene::FShot Shot = bOwnShot ? OwnShot : GloamTitleScene::ShotAt(State.Seconds);
		Camera->SetActorLocationAndRotation(Shot.At, Shot.Look);
		if (UCameraComponent* Lens = Camera->GetCameraComponent()) { Lens->SetFieldOfView(Shot.Wide); }
	}

	bool TakeView(UWorld* World)
	{
		APlayerController* Player = World->GetFirstPlayerController();
		ACameraActor* Camera = Player ? World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Always()) : nullptr;
		if (!Camera) { return false; }
		State.Camera = Camera;
		State.Things.Add(Camera);
		if (UCameraComponent* Lens = Camera->GetCameraComponent()) { Lens->SetConstraintAspectRatio(false); }
		MoveCamera();
		Player->SetViewTarget(Camera);
		return true;
	}

	void To(EStep Step) { State.Step = Step; State.InStep = 0.f; }

	void Drop()
	{
		for (const TWeakObjectPtr<AActor>& One : State.Things) { if (AActor* Thing = One.Get()) { Thing->Destroy(); } }
		if (State.Art.IsValid()) { State.Art->CancelHandle(); }      // lets go of what is loaded as well; whoever wears it keeps it
		State = FState();
	}

	void GiveUp(const TCHAR* Why)
	{
		UE_LOG(LogGloam, Log, TEXT("The title keeps its flat drawing: %s"), Why);
		UWorld* World = State.World.Get();
		if (AGloamFloorBuilder* Builder = World ? BuilderOf(World) : nullptr) { Builder->Clear(); }
		Drop();
	}
}

GloamTitleScene::FShot GloamTitleScene::ShotAt(double Seconds)
{
	FShot Out;
	// Three slow swings that never meet again, so it does not look like a loop. At 0 it stands in the middle and is on its way.
	const auto Swing = [Seconds](double Period, double Reach) { return Reach * FMath::Sin(UE_DOUBLE_TWO_PI * Seconds / Period); };
	const FRotator Level(0.0, 39.8, 0.0);
	Out.At = FVector(330.0, 120.0, 232.0) + Level.RotateVector(FVector(Swing(71.0, 45.0), Swing(53.0, 60.0), Swing(37.0, 9.0)));
	Out.Look = FRotator(1.4 + Swing(61.0, 0.35), Level.Yaw - Swing(53.0, 1.6), 0.0);
	return Out;
}

FTransform GloamTitleScene::HeroSpot()
{
	const FRotator Level(0.0, 39.8, 0.0);
	return FTransform(FRotator(0.0, 252.0, 0.0), GloamMooring::BellAt() + Level.RotateVector(FVector(-190.0, -175.0, 0.0)));
}

float GloamTitleScene::AcrossAt(const FShot& Shot, const FVector& Point)
{
	const FVector Seen = Shot.Look.UnrotateVector(Point - Shot.At);
	if (Seen.X <= 1.0) { return -1.f; }
	return static_cast<float>(0.5 + 0.5 * Seen.Y / Seen.X / FMath::Tan(FMath::DegreesToRadians(Shot.Wide * 0.5)));
}

float GloamTitleScene::Share(const UObject* WorldContext)
{
	using namespace GloamTitleSceneLocal;
	if (State.Step != EStep::Shown || !WorldContext || State.World.Get() != WorldContext->GetWorld()) { return 0.f; }
	return FMath::SmoothStep(0.f, 1.f, State.Share);
}

void GloamTitleScene::Newest(const UObject* WorldContext, const FGloamHeroSummary* Who)
{
	using namespace GloamTitleSceneLocal;
	if (State.Step == EStep::Off || !WorldContext || State.World.Get() != WorldContext->GetWorld()) { return; }
	const bool bSame = Who ? State.bWho && State.Who.Id == Who->Id : !State.bWho;
	State.bWho = Who != nullptr;
	if (Who) { State.Who = *Who; }
	if (bSame || State.Step < EStep::Settle) { return; }        // not there yet: the right one will be put there
	if (UGloamBody* Body = State.Hero.Get()) { if (AActor* Holder = Body->GetOwner()) { Holder->Destroy(); } }
	State.Hero.Reset();
	StandHero(State.World.Get());
}

void GloamTitleScene::Leave(AGloamGameMode& Mode)
{
	using namespace GloamTitleSceneLocal;
	if (State.Step != EStep::Off) { Drop(); }           // the raft itself goes with the builder's Clear
}

void GloamTitleScene::Open(AGloamGameMode& Mode)
{
	using namespace GloamTitleSceneLocal;
	Drop();
	if (!IsWanted()) { return; }
	State.World = Mode.GetWorld();
	State.Began = FPlatformTime::Seconds();
	if (const UGloamGameInstance* Game = UGloamGameInstance::Get(&Mode))
	{
		for (const FGloamHeroSummary& One : Game->ListHeroes()) { if (!One.bDamaged) { State.Who = One; State.bWho = true; break; } }
	}
	// A new game has nobody to preview. Keep the illustrated observatory and
	// avoid streaming the entire harbor on first launch.
	if (!State.bWho) { Drop(); return; }
	TArray<FSoftObjectPath> Paths;
	const auto Ask = [&Paths](const FString& Package) { if (FPackageName::DoesPackageExist(Package)) { Paths.Add(FSoftObjectPath(PathOf(Package))); return true; } return false; };
	for (const TCHAR* Name : Needed)
	{
		if (!Ask(FString(TEXT("/Game/Meshes/")) + Name)) { UE_LOG(LogGloam, Log, TEXT("The title keeps its flat drawing: %s is missing"), Name); Drop(); return; }
	}
	for (const TCHAR* Name : Wanted) { Ask(FString(TEXT("/Game/Meshes/")) + Name); }
	for (const TCHAR* Name : Detailed) { Ask(FString(TEXT("/Game/Meshes/")) + Name + (GloamQuality::Level() == GloamQuality::Small ? TEXT("_LT") : TEXT("_HD"))); }
	TArray<FString> Bodies;
	UGloamBody::Needs(TEXT("SK_Orla"), EGloamStance::Unarmed, Bodies);
	if (State.bWho)
	{
		FName Figure;
		EGloamStance Stance = EGloamStance::Unarmed;
		AGloamWizard::FigureOf(State.Who.HeroClass, Figure, Stance);
		UGloamBody::Needs(Figure, Stance, Bodies);
	}
	for (const FString& Package : Bodies) { Ask(Package); }
	State.Art = UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths), FStreamableDelegate(), FStreamableManager::DefaultAsyncLoadPriority);
	To(EStep::Load);
}

void GloamTitleScene::Tick(AGloamGameMode& Mode, float DeltaTime)
{
	using namespace GloamTitleSceneLocal;
	UWorld* World = Mode.GetWorld();
	if (State.Step == EStep::Off || State.World.Get() != World) { return; }
	State.InStep += DeltaTime;
	switch (State.Step)
	{
	case EStep::Load:
		if (State.Art.IsValid() && State.Art->IsLoadingInProgress())
		{
			if (State.InStep > LoadMost) { GiveUp(TEXT("reading its pieces takes too long")); }
			return;
		}
		{
			AGloamFloorBuilder* Builder = BuilderOf(World);
			if (!Builder) { GiveUp(TEXT("nobody builds")); return; }
			State.Layout = GloamLayouts::MakeMooring();
			State.Info.Floor = 1;
			State.Info.Seed = 1;
			State.Info.Style = State.Layout.Style;
			State.Info.Biome = EGloamBiome::DrownedHalls;
			State.Info.Width = State.Layout.Width;
			State.Info.Height = State.Layout.Height;
			State.Info.Cells = State.Layout.Cells;
			State.Info.Seen.Init(true, State.Info.Cells.Num());
			State.Info.Start = State.Layout.Start;
			State.Info.Exit = State.Layout.Exit;
			State.Grid.Load(State.Info);
			Builder->Begin(State.Layout, State.Info, false);
			To(EStep::Build);
		}
		return;
	case EStep::Build:
		{
			AGloamFloorBuilder* Builder = BuilderOf(World);
			if (!Builder) { GiveUp(TEXT("nobody builds")); return; }
			if (Builder->Step(State.Grid, BuildSlice)) { To(EStep::People); }
		}
		return;
	case EStep::People:
		Arrange(World);
		if (!TakeView(World)) { GiveUp(TEXT("there is no camera")); return; }
		To(EStep::Settle);
		return;
	case EStep::Settle:
		MoveCamera();
		if (State.InStep < SettleLeast || (State.InStep < SettleMost && PipelineStateCache::NumActivePrecacheRequests() > 0)) { return; }
		UE_LOG(LogGloam, Log, TEXT("The title: the harbor stood after %.1f s"), FPlatformTime::Seconds() - State.Began);
		To(EStep::Shown);
		return;
	default:
		break;
	}
	State.Share = FMath::Min(1.f, State.Share + DeltaTime / FadeSeconds);
	State.Seconds += DeltaTime;
	MoveCamera();
	State.ActClock -= DeltaTime;
	if (State.ActClock <= 0.f)
	{
		if (UGloamBody* Body = State.Hero.Get()) { Body->Act(EGloamAct::Fidget, 3.4f, 0.5f); }
		State.ActClock = FMath::FRandRange(9.f, 17.f);
	}
}

#if !UE_BUILD_SHIPPING
namespace GloamTitleSceneLocal
{
	FAutoConsoleCommandWithWorldAndArgs ViewCommand(TEXT("Gloam.Title.View"),
		TEXT("Gloam.Title.View <x> <y> <z> <yaw> <pitch> <degrees wide>: puts the title's camera there and holds it. Without numbers it drifts as usual"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			bOwnShot = Args.Num() >= 5;
			if (!bOwnShot) { return; }
			const auto Number = [&Args](int32 Index) { return FCString::Atod(*Args[Index]); };
			OwnShot.At = FVector(Number(0), Number(1), Number(2));
			OwnShot.Look = FRotator(Number(4), Number(3), 0.0);
			OwnShot.Wide = Args.Num() > 5 ? FMath::Clamp(static_cast<float>(Number(5)), 10.f, 120.f) : 58.f;
		}));

	FAutoConsoleCommand StateCommand(TEXT("Gloam.Title.State"), TEXT("Says how far the title's scene has come"), FConsoleCommandDelegate::CreateLambda([]()
	{
		static const TCHAR* const Names[] = { TEXT("off"), TEXT("reading"), TEXT("building"), TEXT("people"), TEXT("settling"), TEXT("shown") };
		UE_LOG(LogGloam, Display, TEXT("Title scene: %s, %.1f s in this step, share %.2f, hero %s"), Names[static_cast<int32>(State.Step)], State.InStep, State.Share, State.Hero.IsValid() ? *State.Who.HeroName : TEXT("none"));
	}));
}
#endif

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTitleSceneShotTest, "Gloamdelve.Title.Shot", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamTitleSceneShotTest::RunTest(const FString& Parameters)
{
	const FGloamLayout Raft = GloamLayouts::MakeMooring();
	FGloamFloorInfo Info;
	Info.Width = Raft.Width;
	Info.Height = Raft.Height;
	Info.Cells = Raft.Cells;
	const FVector Hero = GloamTitleScene::HeroSpot().GetLocation();
	TestTrue(TEXT("The hero stands on planks"), Raft.IsOpen(Info.WorldToCell(Hero)));
	TestTrue(TEXT("Beside the bell, not in it"), FVector::Dist2D(Hero, GloamMooring::BellAt()) > 190.0);
	for (double At = 0.0; At < 600.0; At += 3.0)
	{
		const GloamTitleScene::FShot Shot = GloamTitleScene::ShotAt(At);
		// The menu ends at 742 of 1920. Both stay clear of it and inside the picture, wherever the camera drifts.
		const float HeroAt = GloamTitleScene::AcrossAt(Shot, Hero);
		const float BellAt = GloamTitleScene::AcrossAt(Shot, GloamMooring::BellAt());
		if (HeroAt < 0.45f || HeroAt > 0.70f || BellAt < 0.58f || BellAt > 0.80f || HeroAt > BellAt)
		{
			AddError(FString::Printf(TEXT("After %.0f s the hero is at %.2f and the bell at %.2f of the picture's width"), At, HeroAt, BellAt));
			break;
		}
		if (!Raft.IsOpen(Info.WorldToCell(Shot.At))) { AddError(TEXT("The camera has left the raft")); break; }
	}
	return true;
}

#endif
