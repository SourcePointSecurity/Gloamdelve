#include "GloamTour.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "GloamFx.h"
#include "Dev/GloamSlotTrial.h"
#include "Foes/GloamNacreLane.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Engine/Engine.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Rules/GloamFast.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "UnrealClient.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "World/GloamPickup.h"
#include "GloamBody.h"
#endif

namespace GloamTourLocal
{
	constexpr uint64 ShotFrames = 6;          // the one that asks, the one that is taken, and those that measure it: the picture is packed on the way
	uint64 LastShot = 0;

	bool FileFromLine(FString& Out) { return FParse::Value(FCommandLine::Get(), TEXT("-GloamTour="), Out) && !Out.IsEmpty(); }

#if !UE_BUILD_SHIPPING
	// Archive a live creature's pose with the same light, materials and skinning
	// used by the game. Only the isolated Development tour can request this eye.
	bool Portrait(UWorld* World, const FString& Name)
	{
		AGloamGameMode* Game = AGloamGameMode::Get(World);
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		AGloamWizard* Hero = AGloamWizard::Find(World);
		UGloamUi* Ui = UGloamUi::Get(World);
		if (!Game || !Player || !Hero || !Ui) { return false; }
		const FName Mark(TEXT("GloamFoePortrait"));
		const FName Hidden(TEXT("GloamFoePortraitOffstage"));
		if (Name.Equals(TEXT("end")))
		{
			ACameraActor* Eye = Cast<ACameraActor>(Player->GetViewTarget());
			if (!Eye || !Eye->ActorHasTag(Mark)) { return false; }
			Player->SetViewTarget(Hero);
			Hero->SetActorHiddenInGame(false);
			for (int32 I=Player->HiddenActors.Num()-1;I>=0;--I)
			{
				AActor* Actor=Player->HiddenActors[I];
				if (IsValid(Actor) && Actor->Tags.Remove(Hidden)) { Player->HiddenActors.RemoveAtSwap(I); }
			}
			Ui->ShowHud(true);
			for (const auto& Other : Game->GetFoes())
			{
				if (Other.IsValid() && Other->Tags.Remove(Mark)) { Other->CustomTimeDilation=1.f; }
			}
			Eye->Destroy();
			return true;
		}
		AGloamFoe* Model = nullptr;
		for (const auto& Candidate : Game->GetFoes())
		{
			if (!Candidate.IsValid() || !Candidate->IsUp()) { continue; }
			if (StaticEnum<EGloamFoeKind>()->GetNameStringByValue(int64(Candidate->GetKind()))==Name) { Model=Candidate.Get(); break; }
		}
		if (!Model) { return false; }
		const auto Hide = [Player,Hidden](AActor* Other)
		{
			if (!Player->HiddenActors.Contains(Other))
			{
				Other->Tags.Add(Hidden);
				Player->HiddenActors.Add(Other);
			}
		};
		for (TActorIterator<AGloamFoe> Other(World);Other;++Other) { if (*Other!=Model) { Hide(*Other); } }
		for (TActorIterator<AGloamPickup> Loot(World);Loot;++Loot) { Hide(*Loot); }
		const FVector Front = (Hero->GetActorLocation()-Model->GetActorLocation()).GetSafeNormal2D();
		Model->SetActorRotation(Front.Rotation());
		// Measure only solid geometry. Including a warning disc or a trail
		// would move the subject to the edge of the photograph.
		FBox Box(ForceInit);
		for (const UGloamBody* Skin : TInlineComponentArray<UGloamBody*>(Model))
		{
			if (Skin->GetSkeletalMeshAsset() && Skin->IsVisible()) { Box+=Skin->Bounds.GetBox(); }
		}
		for (const UStaticMeshComponent* Piece : TInlineComponentArray<UStaticMeshComponent*>(Model))
		{
			if (!Piece->GetStaticMesh() || !Piece->IsVisible()) { continue; }
			const FString Shape=Piece->GetStaticMesh()->GetName();
			if (Shape.StartsWith(TEXT("SM_")) && !Shape.StartsWith(TEXT("SM_Fx"))) { Box+=Piece->Bounds.GetBox(); }
		}
		if (!Box.IsValid || Box.GetExtent().GetMax()>340.0)
		{
			Box=Model->GetCapsuleComponent()->Bounds.GetBox();
		}
		const FVector Focus = Box.GetCenter();
		const FRotator Aim(-22.0,(-Front).Rotation().Yaw+41.0,0.0);
		const FVector Forward=Aim.Vector(), Right=Aim.RotateVector(FVector::RightVector), Up=Aim.RotateVector(FVector::UpVector);
		constexpr float Angle = 42.f;
		const double Slope = FMath::Tan(FMath::DegreesToRadians(double(Angle)*0.5));
		double Range = 145.0;
		for (int32 I=0;I<8;++I)
		{
			const FVector Corner((I&1)?Box.Max.X:Box.Min.X,(I&2)?Box.Max.Y:Box.Min.Y,(I&4)?Box.Max.Z:Box.Min.Z);
			const FVector P=Corner-Focus;
			const double Width=FMath::Abs(P|Right), Height=FMath::Abs(P|Up)*16./9.;
			Range=FMath::Max(Range,FMath::Max(Width,Height)/(Slope*0.88)-(P|Forward));
		}
		ACameraActor* Eye=World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(),Focus-Forward*Range,Aim);
		if (!Eye) { return false; }
		Eye->Tags.Add(Mark);
		Eye->GetCameraComponent()->SetFieldOfView(Angle);
		Model->Tags.Add(Mark);
		Model->CustomTimeDilation=0.005f;
		Ui->ShowHud(false);
		Hero->SetActorHiddenInGame(true);
		Player->SetViewTarget(Eye);
		UE_LOG(LogGloam, Display, TEXT("PORTRAIT %s eye %.1f bounds %s"), *Name,Range,*Box.GetExtent().ToString());
		return true;
	}

	// Find two clear lengths on either side of a real wall contact. Only
	// position the actors. The boss still aims, finds the wall, marks the
	// floor and travels under its own AI with normal collision.
	bool NacreBank(UWorld* World, bool bOtherSide)
	{
		const AGloamGameMode* Game = AGloamGameMode::Get(World);
		AGloamFoe* Boss = Game ? Game->GetBoss() : nullptr;
		AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Boss || Boss->GetKind() != EGloamFoeKind::MotherNacre || !Hero || !Hero->IsUp()) { return false; }
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(GloamNacreBank), false);
		const FCollisionObjectQueryParams Static(ECC_WorldStatic);
		const float Radius = Boss->GetSimpleCollisionRadius();
		const FCollisionShape Probe = FCollisionShape::MakeSphere(Radius);
		// A little spare room keeps a second wall out of this isolated
		// single-bounce case as the creature settles after teleporting.
		const FCollisionShape Body = FCollisionShape::MakeSphere(Radius + 5.f);
		const FVector Lift(0., 0., 5.);
		constexpr float Setback = 14.f;
		FVector Origin = Boss->GetActorLocation();
		Origin.Z = Radius + 5.f;
		for (int32 Try = 0; Try < 96; ++Try)
		{
			const int32 I = Try % 32;
			// At 22 degrees from normal a flat wall has a clear angle of
			// return and no random head-on deflection.
			const float Sign = ((I / 4) % 2 == 0) != bOtherSide ? 1.f : -1.f;
			const float Yaw = (bOtherSide ? 180.f : 0.f) + I % 4 * 90.f + Sign * (22.f - I / 8 * 1.5f);
			const FVector Along = FRotator(0.f, Yaw, 0.f).Vector();
			// Room for a second approach even after a turn near a corner.
			const FVector From = Origin + FVector(-Along.Y, Along.X, 0.) * (Try < 32 ? 0. : (Try < 64 ? 310. : -310.));
			FHitResult Hit;
			if (!World->SweepSingleByObjectType(Hit, From, From + Along * 6200., FQuat::Identity, Static, Probe, Query)
				|| Hit.bStartPenetrating || Hit.Distance < 1280.f + Setback) { continue; }
			const FVector Normal = Hit.ImpactNormal.GetSafeNormal2D();
			const double Into = -(Normal | Along);
			if (Into < .89 || Into > .96) { continue; }
			const FVector Turn = From + Along * (Hit.Distance - Setback);
			const FVector Return = Along + Normal * (2. * Into);
			FHitResult Again;
			if (World->SweepSingleByObjectType(Again, Turn, Turn + Return * 1660., FQuat::Identity, Static, Probe, Query)) { continue; }
			FVector Start = Turn - Along * 1100.;
			if (World->SweepSingleByObjectType(Again, Start + Lift, Turn + Lift, FQuat::Identity, Static, Body, Query)
				|| World->SweepSingleByObjectType(Again, Turn + Lift, Turn + Lift + Return * 1530., FQuat::Identity, Static, Body, Query)) { continue; }
			FVector Target = Turn - Along * 490.;
			if (!Game->IsWalkable(Start) || !Game->IsWalkable(Target) || !Game->IsWalkable(Turn + Return * 1470.)) { continue; }
			Start.Z = Boss->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3.f;
			Target.Z = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3.f;
			if (!Hero->TeleportTo(Target, (-Along).Rotation()) || !Boss->TeleportTo(Start, Along.Rotation())) { continue; }
			if (FVector::Dist2D(Hero->GetActorLocation(), Target) > 1. || FVector::Dist2D(Boss->GetActorLocation(), Start) > 1.) { continue; }
			Boss->GetCharacterMovement()->StopMovementImmediately();
			Hero->GetCharacterMovement()->StopMovementImmediately();
			UE_LOG(LogGloam, Display, TEXT("NACRE BANK %.3f %.3f %.6f %.6f"), Turn.X, Turn.Y, Normal.X, Normal.Y);
			return true;
		}
		return false;
	}

	// Sample after the actor update. A projected turn alone is not evidence
	// of a rebound. Compare the visible lane to the live shell position.
	bool NacreTrack(const AGloamGameMode* Game)
	{
		const AGloamFoe* Boss = Game ? Game->GetBoss() : nullptr;
		if (!Boss || Boss->GetKind() != EGloamFoeKind::MotherNacre) { return false; }
		const UGloamFx* Fx = UGloamFx::Get(Boss);
		if (!Fx) { return false; }
		const FVector At = Boss->GetActorLocation();
		int32 Count = 0;
		float Early = 0.f, Late = 0.f;
		FVector Turn = FVector::ZeroVector;
		Fx->EachWarning([&](const FVector& From, const FVector& To, float Half, bool bLine, float, float Remaining)
		{
			if (!bLine || FMath::Abs(Half - GloamNacreLane::HalfWidth(Boss->GetSimpleCollisionRadius())) > .1f) { return; }
			if (Count == 0 || Remaining < Early) { Early = Remaining; }
			if (Count == 0 || Remaining > Late) { Late = Remaining; Turn = From + GloamNacreLane::Cap(From, To, Half); }
			++Count;
		});
		UE_LOG(LogGloam, Display, TEXT("NACRE RUN %.4f %.4f %d %.6f %.6f %.4f %.4f %.2f"),
			At.X, At.Y, Count, Early, Late, Turn.X, Turn.Y, Boss->CustomTimeDilation);
		return true;
	}
#endif
}

bool UGloamTour::JustShot()
{
	return GloamTourLocal::LastShot != 0 && GFrameCounter <= GloamTourLocal::LastShot + GloamTourLocal::ShotFrames;
}

bool UGloamTour::ShouldCreateSubsystem(UObject* Outer) const
{
#if UE_BUILD_SHIPPING
	return false;
#else
	FString File;
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->WorldType == EWorldType::Game && GloamTourLocal::FileFromLine(File) && Super::ShouldCreateSubsystem(Outer);
#endif
}

TStatId UGloamTour::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamTour, STATGROUP_Tickables); }

void UGloamTour::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	FString File;
	GloamTourLocal::FileFromLine(File);
	if (!FFileHelper::LoadFileToStringArray(Steps, *File))
	{
		UE_LOG(LogGloam, Error, TEXT("TOUR cannot read %s"), *File);
		Finish(3);
		return;
	}
	// The window is off screen and never active, so pad input would be thrown away.
	if (FSlateApplication::IsInitialized()) { FSlateApplication::Get().SetHandleDeviceInputWhenApplicationNotActive(true); }
	// Nor may the game stop because of that.
	if (IConsoleVariable* Guard = IConsoleManager::Get().FindConsoleVariable(TEXT("Gloam.Trial.PadGuard"))) { Guard->Set(0, ECVF_SetByCode); }
	bRunning = true;
	UE_LOG(LogGloam, Log, TEXT("TOUR begins: %s"), *File);
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(),TEXT("GloamHeadlessPad")))
	{
		UE_LOG(LogGloam,Display,TEXT("TOUR headless controller test. Events start at PlayerController and use Enhanced Input."));
	}
#endif
}

void UGloamTour::Finish(int32 Code)
{
	bRunning = false;
	UE_LOG(LogGloam, Log, TEXT("TOUR ends with %d"), Code);
	FPlatformMisc::RequestExitWithStatus(false, static_cast<uint8>(Code));
}

void UGloamTour::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bRunning) { return; }
#if !UE_BUILD_SHIPPING
	// Fixed-step tours need a separate wall-clock ceiling. No simulation
	// time is lost, even while a GPU-limited workstation is drawing slowly.
	static const double MinFrameTime = []()
	{
		int32 Cap = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("-GloamTourCap="), Cap) && Cap > 0
			? 1.0 / FMath::Clamp(Cap, 10, 240) : 0.0;
	}();
	if (MinFrameTime > 0.)
	{
		static double Previous = 0.;
		const double Rest = Previous + MinFrameTime - FPlatformTime::Seconds();
		if (Rest > .0005) { FPlatformProcess::Sleep(static_cast<float>(Rest)); }
		Previous = FPlatformTime::Seconds();
	}
#endif
	const float Real = static_cast<float>(FApp::GetDeltaTime());
	++Frames;
	FrameSum += Real;
	FrameWorst = FMath::Max(FrameWorst, static_cast<double>(Real));
	GloamFast::AddClocks();

	if (!Mode.IsEmpty())
	{
		Left -= Real;
		const AGloamGameMode* Game = AGloamGameMode::Get(this);
		if (Mode == TEXT("ready"))
		{
			if (Game && Game->IsFloorReady()) { Mode.Empty(); }
			else if (Left <= 0.f) { UE_LOG(LogGloam, Error, TEXT("TOUR no floor became ready")); Finish(4); return; }
		}
#if !UE_BUILD_SHIPPING
		else if (Mode == TEXT("nacretrack"))
		{
			if (!GloamTourLocal::NacreTrack(Game)) { UE_LOG(LogGloam, Error, TEXT("TOUR lost Mother Nacre")); Finish(9); return; }
		}
		else if (Mode == TEXT("nacre"))
		{
			// Inspect the actual marks. A straight run has one lane,
			// a ricochet can announce up to two more.
			const AGloamFoe* Boss = Game ? Game->GetBoss() : nullptr;
			int32 Seen = 0;
			if (Boss && Boss->GetKind() == EGloamFoeKind::MotherNacre)
			{
				if (const UGloamFx* Fx = UGloamFx::Get(this))
				{
					Fx->EachWarning([&](const FVector& From, const FVector& To, float Half, bool bLine, float Age, float Remaining)
					{
						if (bLine && Age < .3f && FMath::Abs(Half - GloamNacreLane::HalfWidth(Boss->GetSimpleCollisionRadius())) < .1f)
						{
							const FVector Cap = GloamNacreLane::Cap(From, To, Half);
							const FVector Start = From + Cap;
							const FVector End = To - Cap;
							++Seen;
							UE_LOG(LogGloam, Display, TEXT("NACRE MARK %.3f %.3f %.3f %.3f %.6f %.6f"),
								Start.X, Start.Y, End.X, End.Y, Age, Remaining);
						}
					});
				}
			}
			if (Seen > 0) { Mode.Empty(); }
			else if (Left <= 0.f) { UE_LOG(LogGloam, Error, TEXT("TOUR no Nacre charge lanes")); Finish(9); return; }
		}
		else if (Mode == TEXT("arming"))
		{
			// The isolated runner takes a randomized approach. Wait for
			// its actual circle before starting the timed guard input.
			bool bShown = false;
			if (const UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->EachWarning([&](const FVector&, const FVector&, float Radius, bool bLine, float, float LeftOnMark)
				{
					if (!bLine && FMath::IsNearlyEqual(Radius, 260.f) && LeftOnMark > .9f) { bShown = true; }
				});
			}
			if (bShown) { Mode.Empty(); }
			else if (Left <= 0.f) { UE_LOG(LogGloam, Error, TEXT("TOUR no fresh barrel circle")); Finish(8); return; }
		}
#endif
		else if (Mode == TEXT("hunt")) { Hunt(Real); }
		else if (Mode == TEXT("exit"))
		{
			const AGloamWizard* Wizard = AGloamWizard::Find(this);
			if (Game && Game->IsFloorReady() && Wizard && Wizard->IsUp())
			{
				const FVector Goal = Game->GetFloorInfo().CellToWorld(Game->GetFloorInfo().Exit);
				if (FVector::Dist2D(Goal, Wizard->GetActorLocation()) < 120.0)
				{
					UE_LOG(LogGloam, Log, TEXT("TOUR reached the hatch"));
					Left = 0.f;
				}
				else { WalkTo(*Wizard, Goal); }
			}
		}
		if (!Mode.IsEmpty() && Left <= 0.f)
		{
			if (Mode == TEXT("tap")) { Button(Tapped, false); }
			if (Mode == TEXT("hunt") || Mode == TEXT("exit")) { Calm(); }
			Mode.Empty();
		}
	}
	SendAxes();
	if (!Mode.IsEmpty()) { return; }
	if (Next >= Steps.Num()) { Finish(0); return; }
	Begin(Steps[Next++].TrimStartAndEnd());
}

void UGloamTour::Begin(const FString& Line)
{
	if (Line.IsEmpty() || Line.StartsWith(TEXT("#"))) { return; }
	TArray<FString> Words;
	Line.ParseIntoArrayWS(Words);
	const FString Word = Words[0].ToLower();
	const FString One = Words.Num() > 1 ? Words[1] : FString();
	const float Number = Words.Num() > 1 ? FCString::Atof(*One) : 0.f;
	UE_LOG(LogGloam, Log, TEXT("TOUR > %s"), *Line);

	if (Word == TEXT("ready")) { Mode = Word; Left = Number > 0.f ? Number : 90.f; }
#if !UE_BUILD_SHIPPING
	else if (Word == TEXT("portrait"))
	{
		if (!GloamTourLocal::Portrait(GetWorld(), One)) { UE_LOG(LogGloam, Error, TEXT("TOUR cannot frame %s"),*One); Finish(9); }
	}
	else if (Word == TEXT("nacrebank"))
	{
		if (!GloamTourLocal::NacreBank(GetWorld(), Number == 2.f)) { UE_LOG(LogGloam, Error, TEXT("TOUR no clear wall for Nacre")); Finish(9); }
	}
	else if (Word == TEXT("nacretrack")) { Mode = Word; Left = Number > 0.f ? Number : 4.f; }
	else if (Word == TEXT("nacre")) { Mode = Word; Left = Number > 0.f ? Number : 10.f; }
	else if (Word == TEXT("arming")) { Mode = Word; Left = Number > 0.f ? Number : 5.f; }
	// A failed guard stops the tour here, before it can send any destructive menu inputs.
	else if (Word == TEXT("slottrial")) { if (!GloamSlotTrial::Step(GetWorld(), One)) { Finish(7); } }
	// QA uses the actual public hit entry point in a running world. A fresh foe
	// each round isolates status lifetimes without adding test-only combat logic.
	else if (Word==TEXT("strike"))
	{
		const AGloamGameMode* Game=AGloamGameMode::Get(this);
		AGloamWizard* Dealer=AGloamWizard::Find(this);
		AGloamFoe* Target=nullptr;
		if (Dealer && Game)
		{
			for (const TWeakObjectPtr<AGloamFoe>& Foe : Game->GetFoes())
			{
				if (!Foe.IsValid() || !Foe->IsUp()) { continue; }
				if (!Target || Dealer->GetDistanceTo(Foe.Get())<Dealer->GetDistanceTo(Target)) { Target=Foe.Get(); }
			}
		}
		const int32 Element=FCString::Atoi(*One);
		if (!Target || !Dealer || Element<0 || Element>=GloamCount<EGloamElement>())
		{
			UE_LOG(LogGloam,Error,TEXT("TOUR Strike missing target, hero or element"));
			Finish(9);
			return;
		}
		FGloamHit Hit;
		Hit.Amount=21.f;
		Hit.Element=static_cast<EGloamElement>(Element);
		Hit.Origin=Dealer->GetActorLocation();
		Hit.bStatus=Words.Num()<3 || Words[2]!=TEXT("tick");
		const float Lost=Target->TakeHit(Hit,Dealer);
		UE_LOG(LogGloam,Display,TEXT("TOUR Strike %d status %d dealt %.3f"),Element,Hit.bStatus?1:0,Lost);
	}
#endif
	else if (Word == TEXT("wait") || Word == TEXT("hunt") || Word == TEXT("exit")) { Mode = Word; Left = Number; SpellClock = 0.f; }
	else if (Word == TEXT("tap"))
	{
		Tapped = FName(*One);
		Button(Tapped, true);
		Mode = Word;
		Left = Words.Num() > 2 ? FCString::Atof(*Words[2]) : 0.08f;
	}
	else if (Word == TEXT("down")) { Button(FName(*One), true); }
	else if (Word == TEXT("up")) { Button(FName(*One), false); }
	else if (Word == TEXT("axis")) { Axes.Add(FName(*One), Words.Num() > 2 ? FCString::Atof(*Words[2]) : 0.f); }
	else if (Word == TEXT("calm")) { Calm(); }
	else if (Word == TEXT("report")) { Report(); }
	else if (Word == TEXT("shot"))
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Tour") / (One + TEXT(".png"))), !One.StartsWith(TEXT("close_")), false);
		GloamTourLocal::LastShot = GFrameCounter;
		Mode = TEXT("wait");
		Left = 0.4f;
	}
	else if (GEngine) { GEngine->Exec(GetWorld(), *Line); }
}

void UGloamTour::Button(FName Key, bool bDown)
{
#if !UE_BUILD_SHIPPING
	// A -NullRHI test has no Slate viewport. Use the engine's simulated input
	// entry point for gameplay coverage. Rendered tests still go through Slate.
	if (FParse::Param(FCommandLine::Get(),TEXT("GloamHeadlessPad")))
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			if (bDown) { Buttons.Add(Key); }
			else if (!Buttons.Remove(Key)) { return; }
			const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(Key),bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f,1,Device));
		}
		return;
	}
#endif
	if (!FSlateApplication::IsInitialized()) { return; }
	const IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	FSlateApplication& Slate = FSlateApplication::Get();
	if (bDown)
	{
		Buttons.Add(Key);
		Slate.OnControllerButtonPressed(Key, Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), false);
	}
	else if (Buttons.Remove(Key) > 0)
	{
		Slate.OnControllerButtonReleased(Key, Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), false);
	}
}

void UGloamTour::SendAxes()
{
#if !UE_BUILD_SHIPPING
	if (Axes.IsEmpty()) { return; }
	if (FParse::Param(FCommandLine::Get(),TEXT("GloamHeadlessPad")))
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
			for (auto It = Axes.CreateIterator(); It; ++It)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(It.Key()),IE_Axis,It.Value(),1,Device));
				if (It.Value() == 0.f) { It.RemoveCurrent(); }
			}
		}
		return;
	}
#endif
	if (!FSlateApplication::IsInitialized()) { return; }
	const IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	for (auto It = Axes.CreateIterator(); It; ++It)
	{
		FSlateApplication::Get().OnControllerAnalog(It.Key(), Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), It.Value());
		if (It.Value() == 0.f) { It.RemoveCurrent(); }          // the zero has been sent once
	}
}

void UGloamTour::Calm()
{
	for (TPair<FName, float>& Axis : Axes) { Axis.Value = 0.f; }
	for (const FName& Key : Buttons.Array()) { Button(Key, false); }
}

void UGloamTour::Report()
{
	const AGloamGameMode* Game = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const UGloamUi* Ui = UGloamUi::Get(this);
	if (Hero)
	{
		const FGloamHeroSave& Data = Hero->Data();
		FString Bar;
		for (EGloamSpell Spell : Data.Buttons) { Bar += TEXT(" ") + StaticEnum<EGloamSpell>()->GetNameStringByValue(GloamIndex(Spell)); }
		UE_LOG(LogGloam, Display, TEXT("TOUR loadout %s pet %d crests %d bar%s"), *StaticEnum<EGloamHeroClass>()->GetNameStringByValue(GloamIndex(Data.HeroClass)),
			int32(Data.Familiar), Data.Crests.Num(), *Bar);
		UE_LOG(LogGloam, Display, TEXT("TOUR loot %d"),GloamIndex(Data.LootFocus));
		UE_LOG(LogGloam,Display,TEXT("TOUR stats %d points %d filings %d familiar %d vigor"),
			Data.AttributePoints, Data.Filings, int32(Data.Familiar), Data.Attributes.FindRef(EGloamAttribute::Vigor));
	}
	int32 Standing = 0;
	if (Game)
	{
		for (const TWeakObjectPtr<AGloamFoe>& Foe : Game->GetFoes()) { Standing += Foe.IsValid() && Foe->IsUp() ? 1 : 0; }
	}
	int32 Carried = 0;
	if (Hero)
	{
		for (const FGloamItem& Item : Hero->Data().Pack) { Carried += Item.IsValid() ? 1 : 0; }
	}
	UE_LOG(LogGloam, Log, TEXT("TOUR facts: floor %d, at %s, health %.0f/%.0f, mana %.0f, level %d, xp %.0f, kills %d, items %d, foes standing %d, screen %d, paused %d"),
		Game ? Game->GetFloorInfo().Floor : -1, Wizard ? *Wizard->GetActorLocation().ToCompactString() : TEXT("nowhere"),
		Wizard ? Wizard->GetHealth() : 0.f, Wizard ? Wizard->GetMaxHealth() : 0.f, Wizard ? Wizard->GetMana() : 0.f,
		Hero ? Hero->Data().Level : 0, Hero ? Hero->Data().Xp : 0.f, Hero ? Hero->Data().Kills : 0, Carried, Standing,
		Ui ? static_cast<int32>(Ui->GetScreen()) : -1, GetWorld()->IsPaused() ? 1 : 0);
	UE_LOG(LogGloam, Log, TEXT("TOUR aim %.2f %.2f; frames: %d, average %.1f ms, worst %.1f ms"), Wizard ? Wizard->GetAim().X : 0.0, Wizard ? Wizard->GetAim().Y : 0.0, Frames, Frames > 0 ? FrameSum / Frames * 1000.0 : 0.0, FrameWorst * 1000.0);
	UE_LOG(LogGloam, Log, TEXT("TOUR %s"), *GloamFast::ClockLine());
	UE_LOG(LogGloam, Log, TEXT("TOUR %s"), *GloamFast::CountLine());
	Frames = 0;
	FrameSum = FrameWorst = 0.0;
}

void UGloamTour::Stick(const TCHAR* Side, const FVector& Direction)
{
	const FRotationMatrix Camera(FRotator(0.f, GloamConst::CameraYaw, 0.f));
	Axes.Add(FName(*FString::Printf(TEXT("Gamepad_%sX"), Side)), static_cast<float>(Direction | Camera.GetUnitAxis(EAxis::Y)));
	Axes.Add(FName(*FString::Printf(TEXT("Gamepad_%sY"), Side)), static_cast<float>(Direction | Camera.GetUnitAxis(EAxis::X)));
}

void UGloamTour::WalkTo(const AGloamWizard& Wizard, const FVector& Goal)
{
	const FVector Here = Wizard.GetActorLocation();
	FVector Toward = Goal;
	const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), Here, Goal);
	if (Path)
	{
		for (int32 Index = 1; Index < Path->PathPoints.Num(); ++Index)
		{
			Toward = Path->PathPoints[Index];
			if (FVector::Dist2D(Toward, Here) > 60.0) { break; }
		}
	}
	Stick(TEXT("Left"), (Toward - Here).GetSafeNormal2D());
}

void UGloamTour::Hunt(float DeltaTime)
{
	const AGloamGameMode* Game = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Game || !Wizard || !Wizard->IsUp()) { Calm(); return; }
	const FVector Here = Wizard->GetActorLocation();
	const AGloamFoe* Prey = nullptr;
	double Best = TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<AGloamFoe>& Foe : Game->GetFoes())
	{
		if (!Foe.IsValid() || !Foe->IsUp()) { continue; }
		const double Far = FVector::Dist2D(Foe->GetActorLocation(), Here);
		if (Far < Best) { Best = Far; Prey = Foe.Get(); }
	}
	if (!Prey) { Calm(); return; }

	const FVector Way = (Prey->GetActorLocation() - Here).GetSafeNormal2D();
	const FName Trigger(TEXT("Gamepad_RightTriggerAxis"));
	const FName TriggerKey(TEXT("Gamepad_RightTrigger"));
	SpellClock -= DeltaTime;
	FHitResult Wall;
	const FVector Eye(Here.X, Here.Y, 90.0);
	const FVector Mark(Prey->GetActorLocation().X, Prey->GetActorLocation().Y, 90.0);
	const bool bBlocked = GetWorld()->LineTraceSingleByObjectType(Wall, Eye, Mark, FCollisionObjectQueryParams(ECC_WorldStatic));
	// Those who fight hand to hand have to be near enough to land a blow.
	const bool bClose = Wizard->HeroClass() == EGloamHeroClass::Bellwarden || Wizard->HeroClass() == EGloamHeroClass::Wickblade;
	if (Best > (bClose ? 170.0 : 850.0) || bBlocked)
	{
		WalkTo(*Wizard, Prey->GetActorLocation());
		Stick(TEXT("Right"), FVector::ZeroVector);
		Axes.Add(Trigger, 0.f);
		if (Buttons.Contains(TriggerKey)) { Button(TriggerKey, false); }
		return;
	}
	// Fight on the move: circle, and give ground when something is close.
	const FVector Side(-Way.Y, Way.X, 0.0);
	Stick(TEXT("Left"), (Best < (bClose ? 90.0 : 380.0) ? -Way : FVector::ZeroVector) * 0.8 + Side * 0.45);
	Stick(TEXT("Right"), Way);
	Axes.Add(Trigger, 1.f);
	if (!Buttons.Contains(TriggerKey)) { Button(TriggerKey, true); }
	const FName Lance(TEXT("Gamepad_FaceButton_Left"));
	if (SpellClock <= 0.f)
	{
		Button(Lance, !Buttons.Contains(Lance));
		SpellClock = 0.15f;
	}
}
