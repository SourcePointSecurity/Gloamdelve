// Writes MPC_GloamSurface. See the header, and the text at the top of Tools/ue_surfaces.py for what each number means.
#include "Rules/GloamSurfaces.h"

#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "Rules/GloamQuality.h"
#include "UObject/UObjectIterator.h"

namespace GloamSurfacesLocal
{
	TAutoConsoleVariable<int32> SurfaceSwitch(TEXT("Gloam.Look.Surfaces"), 1,
		TEXT("1: the surface materials of round four. 0: as before them. Works while the floor stands"));
	TAutoConsoleVariable<int32> TouchSwitch(TEXT("Gloam.Look.Touches"), 1,
		TEXT("1: fire, water and frost change the surfaces they hit for a while. 0: they do not"));

	const TCHAR* const CollectionPath = TEXT("/Game/Materials/MPC_GloamSurface");

	const FName& PlaceName(int32 Index, bool bWhat)
	{
		static const TArray<FName> Names = []()
		{
			TArray<FName> Made;
			for (int32 Each = 0; Each < GloamSurfaces::Places; ++Each) { Made.Add(FName(*FString::Printf(TEXT("At%d"), Each))); }
			for (int32 Each = 0; Each < GloamSurfaces::Places; ++Each) { Made.Add(FName(*FString::Printf(TEXT("Do%d"), Each))); }
			return Made;
		}();
		return Names[Index + (bWhat ? GloamSurfaces::Places : 0)];
	}
}

// ---------------------------------------------------------------- Arithmetic

float GloamSurfaces::ShareAt(float Age, float Seconds)
{
	if (Age < 0.f || Seconds <= 0.f || Age >= Seconds)
	{
		return 0.f;
	}
	const float Come = FMath::SmoothStep(0.f, FMath::Min(0.30f, Seconds * 0.25f), Age);
	const float Go = 1.f - FMath::SmoothStep(Seconds * 0.55f, Seconds, Age);
	return Come * Go;
}

float GloamSurfaces::HeatAt(float Age)
{
	// A steady dying down and no flicker. Gone after three seconds, so that it is never taken for a warning.
	return Age < 0.f ? 0.f : FMath::Square(FMath::Clamp(1.f - Age / 3.f, 0.f, 1.f));
}

// ---------------------------------------------------------------- For everybody

void GloamSurfaces::Touch(const UObject* WorldContext, EGloamTouch Kind, const FVector& At, float Radius, float Amount, float Seconds)
{
	if (UGloamSurfaces* Surfaces = UGloamSurfaces::Get(WorldContext))
	{
		Surfaces->Add(Kind, At, Radius, Amount, Seconds);
	}
}

void GloamSurfaces::Strike(const UObject* WorldContext, const FVector& At, float Radius, EGloamElement Element, float Strength)
{
	const float Force = FMath::Clamp(Strength, 0.f, 2.f);
	if (At.Z > 260.0 || Radius < 30.f)               // high in the air, or a mere spark
	{
		return;
	}
	const FVector Low(At.X, At.Y, FMath::Min(At.Z, 25.0));      // a burst at chest height reaches the floor as well
	switch (Element)
	{
	case EGloamElement::Ember: Touch(WorldContext, EGloamTouch::Burnt, Low, Radius * 0.85f, 0.55f + 0.25f * Force, 16.f); break;
	case EGloamElement::Brine: Touch(WorldContext, EGloamTouch::Wet, Low, Radius * 1.05f, 0.65f + 0.25f * Force, 13.f); break;
	case EGloamElement::Volt:  Touch(WorldContext, EGloamTouch::Burnt, Low, Radius * 0.45f, 0.40f + 0.12f * Force, 8.f); break;
	default: break;
	}
}

void GloamSurfaces::Lie(const UObject* WorldContext, const FVector& At, float Radius, float Seconds, EGloamElement Element)
{
	if (Seconds > 60.f)                              // a ring that lies there for a whole fight is a sign to read, and no puddle
	{
		return;
	}
	const float Long = Seconds > 0.f ? FMath::Min(Seconds, 20.f) + 6.f : 14.f;
	switch (Element)
	{
	case EGloamElement::Ember: Touch(WorldContext, EGloamTouch::Burnt, At, Radius, 0.7f, Long); break;
	case EGloamElement::Brine: Touch(WorldContext, EGloamTouch::Wet, At, Radius * 1.1f, 0.9f, Long); break;
	default: break;                                  // the mark of the pool itself says enough
	}
}

void GloamSurfaces::Forget(const UObject* WorldContext)
{
	if (UGloamSurfaces* Surfaces = UGloamSurfaces::Get(WorldContext))
	{
		Surfaces->Clear();
	}
}

// ---------------------------------------------------------------- The world's own

UGloamSurfaces* UGloamSurfaces::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamSurfaces>() : nullptr;
}

bool UGloamSurfaces::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UGloamSurfaces::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamSurfaces, STATGROUP_Tickables);
}

void UGloamSurfaces::Deinitialize()
{
	Kept.Reset();
	Numbers = nullptr;
	Super::Deinitialize();
}

bool UGloamSurfaces::Prepare()
{
	if (!bLooked)
	{
		bLooked = true;
		if (FApp::CanEverRender() && FPackageName::DoesPackageExist(GloamSurfacesLocal::CollectionPath))
		{
			Numbers = LoadObject<UMaterialParameterCollection>(nullptr, *FString::Printf(TEXT("%s.MPC_GloamSurface"), GloamSurfacesLocal::CollectionPath),
				nullptr, LOAD_NoWarn | LOAD_Quiet);
		}
		UE_LOG(LogGloam, Log, TEXT("Surfaces: %s"), Numbers ? TEXT("the materials of round four listen") : TEXT("no MPC_GloamSurface, so the materials stay as they are"));
	}
	return Numbers != nullptr;
}

void UGloamSurfaces::Clear()
{
	Kept.Reset();
}

void UGloamSurfaces::Add(EGloamTouch Kind, const FVector& At, float Radius, float Amount, float Seconds)
{
	if (Radius < 5.f || Amount <= 0.f || Seconds <= 0.f || At.ContainsNaN() || !Prepare())
	{
		return;
	}
	const float Much = FMath::Min(Amount, 1.f);

	// What lies there already answers.
	FPlace* Same = nullptr;
	for (FPlace& Each : Kept)
	{
		const double Apart = FVector::Dist2D(Each.At, At);
		if (Apart < (Each.Radius + Radius) * 0.6)
		{
			if (Kind == EGloamTouch::Burnt)
			{
				Each.Wet = FMath::Max(Each.Wet * 0.3f, Each.Frozen * 0.8f);      // thawed ground is wet
				Each.Frozen = 0.f;
			}
			else
			{
				Each.Hot = 100.f;                    // no coals under water or ice
				if (Kind == EGloamTouch::Frozen) { Each.Wet *= 0.5f; }
			}
		}
		const float Had = Kind == EGloamTouch::Wet ? Each.Wet : Kind == EGloamTouch::Burnt ? Each.Burnt : Each.Frozen;
		if (!Same && Had > 0.05f && Apart < FMath::Max(Each.Radius, Radius) * 0.4 && FMath::Abs(Each.Radius - Radius) < 0.4f * FMath::Max(Each.Radius, Radius))
		{
			Same = &Each;
		}
	}
	if (!Same)
	{
		if (Kept.Num() >= GloamSurfaces::MostKept)
		{
			int32 Weakest = 0;                       // the one that is nearest to its end
			for (int32 Index = 1; Index < Kept.Num(); ++Index)
			{
				if (Kept[Index].Seconds - Kept[Index].Age < Kept[Weakest].Seconds - Kept[Weakest].Age) { Weakest = Index; }
			}
			Kept.RemoveAtSwap(Weakest);
		}
		Same = &Kept.AddDefaulted_GetRef();
		Same->At = At;
	}
	else
	{
		Same->Age = FMath::Min(Same->Age, 0.30f);    // it is there, so it does not come once more
	}
	Same->Radius = FMath::Max(Same->Radius, Radius);
	Same->Seconds = FMath::Max(Same->Seconds, Seconds);
	float& Which = Kind == EGloamTouch::Wet ? Same->Wet : Kind == EGloamTouch::Burnt ? Same->Burnt : Same->Frozen;
	Which = FMath::Max(Which, Much);
	if (Kind == EGloamTouch::Burnt)
	{
		Same->Hot = 0.f;
	}
}

void UGloamSurfaces::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Prepare())
	{
		return;
	}
	for (int32 Index = Kept.Num() - 1; Index >= 0; --Index)
	{
		Kept[Index].Age += DeltaTime;
		Kept[Index].Hot += DeltaTime;
		if (Kept[Index].Age >= Kept[Index].Seconds)
		{
			Kept.RemoveAtSwap(Index);
		}
	}

	UMaterialParameterCollectionInstance* Written = GetWorld() ? GetWorld()->GetParameterCollectionInstance(Numbers) : nullptr;
	if (!Written)
	{
		return;
	}
	const bool bOn = GloamSurfacesLocal::SurfaceSwitch.GetValueOnGameThread() != 0;
	const float Level = static_cast<float>(FMath::Clamp(GloamQuality::Level(), 0, 2));
	if (LastOn != (bOn ? 1.f : 0.f))
	{
		LastOn = bOn ? 1.f : 0.f;
		Written->SetScalarParameterValue(TEXT("On"), LastOn);
	}
	if (LastLevel != Level)
	{
		LastLevel = Level;
		Written->SetScalarParameterValue(TEXT("Level"), Level);
	}
	WritePlaces(bOn && GloamSurfacesLocal::TouchSwitch.GetValueOnGameThread() != 0);
	KeepFineTextures(DeltaTime, bOn && Level > 1.5f);
}

void UGloamSurfaces::WritePlaces(bool bShow)
{
	UMaterialParameterCollectionInstance* Written = GetWorld()->GetParameterCollectionInstance(Numbers);
	TArray<int32, TInlineAllocator<GloamSurfaces::MostKept>> Order;
	if (bShow)
	{
		for (int32 Index = 0; Index < Kept.Num(); ++Index) { Order.Add(Index); }
	}
	if (Order.Num() > GloamSurfaces::Places)
	{
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		const APawn* Hero = Player ? Player->GetPawn() : nullptr;
		const FVector Middle = Hero ? Hero->GetActorLocation() : FVector::ZeroVector;
		const TArray<FPlace>& All = Kept;
		Order.Sort([&All, &Middle](int32 A, int32 B)
		{
			return FVector::DistSquared2D(All[A].At, Middle) < FVector::DistSquared2D(All[B].At, Middle);
		});
		Order.SetNum(GloamSurfaces::Places);
	}
	for (int32 Slot = 0; Slot < Order.Num(); ++Slot)
	{
		const FPlace& Each = Kept[Order[Slot]];
		const float Share = GloamSurfaces::ShareAt(Each.Age, Each.Seconds);
		Written->SetVectorParameterValue(GloamSurfacesLocal::PlaceName(Slot, false),
			FLinearColor(static_cast<float>(Each.At.X), static_cast<float>(Each.At.Y), static_cast<float>(Each.At.Z), Each.Radius));
		Written->SetVectorParameterValue(GloamSurfacesLocal::PlaceName(Slot, true),
			FLinearColor(Each.Wet * Share, Each.Burnt * Share, Each.Frozen * Share, Each.Burnt * GloamSurfaces::HeatAt(Each.Hot)));
	}
	if (LastCount == Order.Num())
	{
		return;
	}
	// The materials look at all twelve as soon as there is one, so those that are free now have to be empty.
	for (int32 Slot = Order.Num(); Slot < FMath::Max(LastCount, 0); ++Slot)
	{
		Written->SetVectorParameterValue(GloamSurfacesLocal::PlaceName(Slot, true), FLinearColor(0.f, 0.f, 0.f, 0.f));
	}
	LastCount = Order.Num();
	Written->SetScalarParameterValue(TEXT("Count"), static_cast<float>(LastCount));
}

// The finest level of the 2048 textures is stored as a level for close looks, which the engine leaves on the disk until asked.
// Asking has to be repeated, and the wish runs out by itself when the quality goes down.
void UGloamSurfaces::KeepFineTextures(float DeltaTime, bool bWanted)
{
	FineRest -= DeltaTime;
	if (!bWanted || FineRest > 0.f)
	{
		return;
	}
	FineRest = 4.f;
	FineCount = 0;
	constexpr int32 Groups = (1 << TEXTUREGROUP_World) | (1 << TEXTUREGROUP_WorldNormalMap);
	for (TObjectIterator<UTexture2D> It; It; ++It)
	{
		if (It->NumCinematicMipLevels > 0 && It->GetPathName().StartsWith(TEXT("/Game/Textures/")))
		{
			It->SetForceMipLevelsToBeResident(9.f, Groups);
			++FineCount;
		}
	}
}

FString UGloamSurfaces::Report() const
{
	return FString::Printf(TEXT("Surfaces: %s, look %d, quality %d, %d places kept, %d drawn, %d fine textures wanted"),
		Numbers ? TEXT("ready") : TEXT("no collection"), FMath::RoundToInt32(LastOn), FMath::RoundToInt32(LastLevel), Kept.Num(), FMath::Max(LastCount, 0), FineCount);
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamSurfacesLocal
{
	void TouchCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamSurfaces* Surfaces = UGloamSurfaces::Get(World);
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* Hero = Player ? Player->GetPawn() : nullptr;
		if (!Surfaces || !Hero)
		{
			return;
		}
		const float Radius = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 220.f;
		const float Seconds = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 20.f;
		const float Amount = Args.Num() > 3 ? FCString::Atof(*Args[3]) : 1.f;
		const FVector Floor(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
		const FVector Across = FRotator(0.0, 45.0, 0.0).RotateVector(FVector(0.0, Radius * 2.2, 0.0));       // from left to right in the picture
		const FString What = Args.Num() > 0 ? Args[0] : FString(TEXT("all"));
		if (What.Equals(TEXT("clear"), ESearchCase::IgnoreCase))
		{
			Surfaces->Clear();
		}
		else if (What.Equals(TEXT("all"), ESearchCase::IgnoreCase))
		{
			Surfaces->Add(EGloamTouch::Wet, Floor - Across, Radius, Amount, Seconds);
			Surfaces->Add(EGloamTouch::Burnt, Floor, Radius, Amount, Seconds);
			Surfaces->Add(EGloamTouch::Frozen, Floor + Across, Radius, Amount, Seconds);
		}
		else
		{
			const EGloamTouch Kind = What.StartsWith(TEXT("b")) ? EGloamTouch::Burnt : What.StartsWith(TEXT("f")) ? EGloamTouch::Frozen : EGloamTouch::Wet;
			Surfaces->Add(Kind, Floor, Radius, Amount, Seconds);
		}
		UE_LOG(LogGloam, Display, TEXT("%s"), *Surfaces->Report());
	}

	FAutoConsoleCommandWithWorldAndArgs TouchConsole(TEXT("Gloam.Touch"),
		TEXT("Changes the surfaces round the hero: Gloam.Touch <all|wet|burnt|frozen|clear> [radius] [seconds] [amount]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TouchCommand));
}
#endif

// ---------------------------------------------------------------- Tests
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Surfaces; Quit" -nullrhi

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSurfacesFadeTest, "Gloamdelve.Surfaces.Fade",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamSurfacesFadeTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("nothing at the start"), GloamSurfaces::ShareAt(0.f, 10.f), 0.f);
	TestEqual(TEXT("all of it after a moment"), GloamSurfaces::ShareAt(1.f, 10.f), 1.f);
	TestEqual(TEXT("gone at the end"), GloamSurfaces::ShareAt(10.f, 10.f), 0.f);
	TestEqual(TEXT("no length, no touch"), GloamSurfaces::ShareAt(0.f, 0.f), 0.f);
	float Before = 1.f;
	for (float Age = 5.5f; Age <= 10.f; Age += 0.1f)
	{
		const float Now = GloamSurfaces::ShareAt(Age, 10.f);
		TestTrue(TEXT("it only gets less"), Now <= Before + UE_KINDA_SMALL_NUMBER);
		Before = Now;
	}
	TestEqual(TEXT("hot at first"), GloamSurfaces::HeatAt(0.f), 1.f);
	TestEqual(TEXT("cold after three seconds"), GloamSurfaces::HeatAt(3.f), 0.f);
	return true;
}
#endif
