// Finds our meshes, materials and icons by name. Whatever is missing gets a plain engine shape and a flat colour.
#include "GloamAssets.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Gloamdelve.h"
#include "Rules/GloamHdProps.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace GloamAssetsLocal
{
	enum class EPivot : uint8 { Base, Top, Centre };
	enum class EShape : uint8 { None, Box, Ball, Tube, Cone };
	enum class EBlock : uint8 { Off, Solid, Frame };

	struct FMeshRow
	{
		FName Name;
		FVector Size = FVector(100.0);
		EPivot Pivot = EPivot::Base;
		EShape Shape = EShape::Box;
		EGloamMat Mat = EGloamMat::Slate;
		EBlock Block = EBlock::Off;
	};

	// The list as plain data: thousands of calls to Add would be one function too large for the compiler.
	struct FListRow
	{
		const TCHAR* Name;
		float X, Y, Z;
		EPivot Pivot;
		EShape Shape;
		EGloamMat Mat;
		EBlock Block;
	};
	const FListRow ListRows[] =
	{
#define GLOAM_MESH(MeshName, SizeX, SizeY, SizeZ, PivotAt, StandIn, MainMat, Collision) \
		{ TEXT(#MeshName), static_cast<float>(SizeX), static_cast<float>(SizeY), static_cast<float>(SizeZ), EPivot::PivotAt, EShape::StandIn, EGloamMat::MainMat, EBlock::Collision },
#include "GloamMeshList.inl"
#include "GloamMeshListHarbour.inl"
#include "GloamMeshListCrew.inl"
#undef GLOAM_MESH
	};

	const TMap<FName, FMeshRow>& MeshRows()
	{
		static const TMap<FName, FMeshRow> Rows = []()
		{
			TMap<FName, FMeshRow> R;
			R.Reserve(UE_ARRAY_COUNT(ListRows));
			for (const FListRow& Row : ListRows)
			{
				const FName Name(Row.Name);
				R.Add(Name, FMeshRow{ Name, FVector(Row.X, Row.Y, Row.Z), Row.Pivot, Row.Shape, Row.Mat, Row.Block });
			}
			return R;
		}();
		return Rows;
	}

	FLinearColor StandInColour(EGloamMat Mat)
	{
		switch (Mat)
		{
		case EGloamMat::Slate: return FLinearColor(0.07f, 0.09f, 0.11f);
		case EGloamMat::Silt:  return FLinearColor(0.13f, 0.11f, 0.08f);
		case EGloamMat::Brass: return FLinearColor(0.55f, 0.38f, 0.14f);
		case EGloamMat::Amber: return FLinearColor(1.00f, 0.58f, 0.22f);
		case EGloamMat::Teal:  return FLinearColor(0.05f, 0.75f, 0.62f);
		case EGloamMat::Cloth: return FLinearColor(0.10f, 0.08f, 0.16f);
		case EGloamMat::Shell: return FLinearColor(0.34f, 0.29f, 0.25f);
		case EGloamMat::Glass: return FLinearColor(0.35f, 0.58f, 0.60f);
		case EGloamMat::Glow:  return FLinearColor(1.00f, 0.72f, 0.40f);
		case EGloamMat::Veil:  return FLinearColor(0.60f, 0.70f, 0.70f, 0.35f);
		case EGloamMat::Skin:  return FLinearColor(0.52f, 0.32f, 0.23f);
		case EGloamMat::Leather: return FLinearColor(0.17f, 0.09f, 0.05f);
		case EGloamMat::Steel: return FLinearColor(0.40f, 0.42f, 0.44f);
		case EGloamMat::Linen: return FLinearColor(0.46f, 0.41f, 0.33f);
		case EGloamMat::Fur:   return FLinearColor(0.21f, 0.155f, 0.11f);
		case EGloamMat::Wood:  return FLinearColor(0.225f, 0.13f, 0.07f);
		case EGloamMat::Bone:  return FLinearColor(0.62f, 0.55f, 0.43f);
		case EGloamMat::Rust:  return FLinearColor(0.30f, 0.14f, 0.07f);
		case EGloamMat::Kelp:  return FLinearColor(0.08f, 0.185f, 0.065f);
		case EGloamMat::Basalt: return FLinearColor(0.105f, 0.12f, 0.125f);
		case EGloamMat::Cinder: return FLinearColor(0.085f, 0.068f, 0.06f);
		case EGloamMat::Coral: return FLinearColor(0.58f, 0.48f, 0.45f);
		case EGloamMat::Crystal: return FLinearColor(0.42f, 0.36f, 0.86f);
		case EGloamMat::Starstone: return FLinearColor(0.06f, 0.068f, 0.115f);
		case EGloamMat::Water: return FLinearColor(0.04f, 0.15f, 0.16f, 0.6f);
		case EGloamMat::Paper: return FLinearColor(0.50f, 0.43f, 0.31f);
		case EGloamMat::Ink:   return FLinearColor(0.012f, 0.014f, 0.030f);
		case EGloamMat::Ice:   return FLinearColor(0.42f, 0.60f, 0.70f);
		case EGloamMat::Moss:  return FLinearColor(0.07f, 0.13f, 0.03f);
		default:               return FLinearColor::Gray;
		}
	}

	FString EnumText(EGloamMat Mat)
	{
		return StaticEnum<EGloamMat>()->GetNameStringByValue(static_cast<int64>(Mat));
	}

	// Null when there is no such asset. Checks first, because loading a missing path prints a warning each time.
	template <typename T>
	T* LoadOwn(const TCHAR* Folder, const FString& Name)
	{
		const FString Package = FString::Printf(TEXT("/Game/%s/%s"), Folder, *Name);
		if (FPackageName::IsValidLongPackageName(Package) && FPackageName::DoesPackageExist(Package))
		{
			if (T* Asset = LoadObject<T>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				return Asset;
			}
		}
		UE_LOG(LogGloam, Log, TEXT("%s is missing, using a stand-in."), *Package);
		return nullptr;
	}
}

static_assert(static_cast<int32>(EGloamMat::Count) == 29, "A new EGloamMat needs a color in StandInColor and a row in Tools/blender/kit_mats.py");

// ---------------------------------------------------------------- Stand-in material

void UGloamStandInMaterial::Build(UMaterialInterface* Base, const FLinearColor& Colour)
{
	VectorParameterValues.Reset();
	VectorParameterValues.Add(FVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), Colour));
	SetParentInternal(Base, false);          // also sends the colour to the renderer
}

// ---------------------------------------------------------------- Subsystem

UGloamAssets::UGloamAssets()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Tube(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Lit(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Veil(TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent"));
	BoxShape = Box.Object;
	BallShape = Ball.Object;
	TubeShape = Tube.Object;
	ConeShape = Cone.Object;
	LitBase = Lit.Object;
	GlowBase = Glow.Object;
	VeilBase = Veil.Object;
}

UGloamAssets* UGloamAssets::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* Game = World ? World->GetGameInstance() : nullptr;
	return Game ? Game->GetSubsystem<UGloamAssets>() : nullptr;
}

void UGloamAssets::Forget()
{
	Meshes.Empty();
	OwnMaterials.Empty();
	FloorMaterials.Empty();
}

FGloamMesh UGloamAssets::Find(FName MeshName)
{
	using namespace GloamAssetsLocal;

	FGloamMesh Result;
	if (MeshName.IsNone())
	{
		return Result;
	}
	const FName Asked = MeshName;
	MeshName = GloamHdProps::Plain(Asked);                     // a graded name has the size and the blocking of the old one
	const FMeshRow* Row = MeshRows().Find(MeshName);
	Result.bSolid = Row && Row->Block != EBlock::Off;
	if (UStaticMesh* Rich = GloamHdProps::Mesh(Asked, Meshes)) { Result.Mesh = Rich; return Result; }

	const TObjectPtr<UStaticMesh>* Known = Meshes.Find(MeshName);
	if (!Known)
	{
		// The lists know a size for what is missing. A shape that is there needs no row: the detailed stone has none.
		Known = &Meshes.Add(MeshName, LoadOwn<UStaticMesh>(TEXT("Meshes"), MeshName.ToString()));
		if (!Row && !*Known) { UE_LOG(LogGloam, Warning, TEXT("Mesh %s is not in GloamMeshList.inl or the lists it includes."), *MeshName.ToString()); }
	}
	if (*Known)
	{
		Result.Mesh = Known->Get();
		return Result;
	}
	if (!Row)
	{
		return Result;
	}

	switch (Row->Shape)
	{
	case EShape::Box:  Result.Mesh = BoxShape; break;
	case EShape::Ball: Result.Mesh = BallShape; break;
	case EShape::Tube: Result.Mesh = TubeShape; break;
	case EShape::Cone: Result.Mesh = ConeShape; break;
	default: break;
	}
	Result.bStandIn = true;
	if (!Result.Mesh)
	{
		return Result;
	}

	// Scale the shape to the listed size, then shift it so its pivot sits where our own mesh would have it.
	const FBox Bounds = Result.Mesh->GetBoundingBox();
	const FVector Full = Bounds.GetSize().ComponentMax(FVector(1.0));
	const FVector Scale = Row->Size / Full;
	FVector Shift = -Bounds.GetCenter() * Scale;
	if (Row->Pivot == EPivot::Base) { Shift.Z += Row->Size.Z * 0.5; }
	else if (Row->Pivot == EPivot::Top) { Shift.Z -= Row->Size.Z * 0.5; }
	Result.Fix = FTransform(FQuat::Identity, Shift, Scale);
	Result.Material = Material(Row->Mat);
	return Result;
}

void UGloamAssets::Dress(UStaticMeshComponent* Part, FName MeshName)
{
	if (!Part)
	{
		return;
	}
	const FGloamMesh Found = Find(MeshName);
	Part->EmptyOverrideMaterials();          // drops what an earlier mesh left behind
	Part->SetStaticMesh(Found.Mesh);
	if (Found.Material)
	{
		Part->SetMaterial(0, Found.Material);
	}
	Part->SetRelativeTransform(Found.Fix);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	Part->CanCharacterStepUpOn = ECB_No;
}

UMaterialInterface* UGloamAssets::Material(EGloamMat Mat)
{
	using namespace GloamAssetsLocal;

	if (Mat >= EGloamMat::Count)
	{
		return nullptr;
	}
	const TObjectPtr<UMaterialInterface>* Own = OwnMaterials.Find(Mat);
	if (!Own)
	{
		Own = &OwnMaterials.Add(Mat, LoadOwn<UMaterialInterface>(TEXT("Materials"), TEXT("MI_") + EnumText(Mat)));
	}
	if (*Own)
	{
		return Own->Get();
	}
	if (const TObjectPtr<UMaterialInterface>* Ready = StandIns.Find(Mat))
	{
		return Ready->Get();
	}
	UMaterialInterface* Base = Mat == EGloamMat::Glow ? GlowBase : Mat == EGloamMat::Veil || Mat == EGloamMat::Water ? VeilBase : LitBase;
	UMaterialInterface* Made = Base;
	if (Base)
	{
		UGloamStandInMaterial* Tinted = NewObject<UGloamStandInMaterial>(this);
		Tinted->Build(Base, StandInColour(Mat));
		Made = Tinted;
	}
	StandIns.Add(Mat, Made);
	return Made;
}

UMaterialInterface* UGloamAssets::FloorMaterial(EGloamMat Mat)
{
	using namespace GloamAssetsLocal;
	if (Mat >= EGloamMat::Count) { return nullptr; }
	const TObjectPtr<UMaterialInterface>* Laid = FloorMaterials.Find(Mat);
	if (!Laid) { Laid = &FloorMaterials.Add(Mat, LoadOwn<UMaterialInterface>(TEXT("Materials"), TEXT("MI_") + EnumText(Mat) + TEXT("_F"))); }
	return *Laid ? Laid->Get() : Material(Mat);
}

UMaterialInterface* UGloamAssets::SparkMaterial()
{
	UMaterialInterface* Glow = Material(EGloamMat::Glow);
	const TObjectPtr<UMaterialInterface>* Own = OwnMaterials.Find(EGloamMat::Glow);
	if (Own && *Own)
	{
		return Glow;
	}
	if (!LitGlow && LitBase)
	{
		UGloamStandInMaterial* Tinted = NewObject<UGloamStandInMaterial>(this);
		Tinted->Build(LitBase, GloamAssetsLocal::StandInColour(EGloamMat::Glow));
		LitGlow = Tinted;
	}
	return LitGlow;
}

void UGloamAssets::Paint(UMaterialInstanceDynamic* Mid, const FLinearColor& Tint, float Glow)
{
	if (!Mid)
	{
		return;
	}
	static const FName TintName(TEXT("Tint"));
	static const FName GlowName(TEXT("Glow"));
	static const FName ColourName(TEXT("Color"));
	Mid->SetVectorParameterValue(TintName, Tint);
	Mid->SetScalarParameterValue(GlowName, Glow);

	// The engine stand-ins only know "Color". Unlit ones show it as light, so it carries the glow; the lit one only gets brighter.
	const EBlendMode Blend = Mid->GetBlendMode();
	const float Strength = Blend == BLEND_Opaque || Blend == BLEND_Masked ? 1.f + FMath::Max(Glow, 0.f) : FMath::Max(Glow, 0.f);
	Mid->SetVectorParameterValue(ColourName, FLinearColor(Tint.R * Strength, Tint.G * Strength, Tint.B * Strength, Tint.A));
}

UTexture2D* UGloamAssets::Icon(FName IconName)
{
	if (IconName.IsNone())
	{
		return nullptr;
	}
	if (const TWeakObjectPtr<UTexture2D>* Known = Icons.Find(IconName))
	{
		// A missing package was explicitly null. A stale reference means the
		// old image has since been collected and can be loaded again.
		if (Known->IsExplicitlyNull()) { return nullptr; }
		if (UTexture2D* Live = Known->Get()) { return Live; }
	}
	UTexture2D* Picture = GloamAssetsLocal::LoadOwn<UTexture2D>(TEXT("Icons"), IconName.ToString());
	Icons.Add(IconName, TWeakObjectPtr<UTexture2D>(Picture));
	return Picture;
}

void UGloamAssets::SetGone(UPrimitiveComponent* Part, float Gone)
{
	if (Part)
	{
		Part->SetCustomPrimitiveDataFloat(0, FMath::Clamp(Gone, 0.f, 1.f));
	}
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamAssetsLocal
{
	const FName GalleryTag(TEXT("GloamGallery"));

	void ClearGallery(UWorld* World)
	{
		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(GalleryTag))
			{
				It->Destroy();
			}
		}
	}

	// Everything whose name holds one of the words, set out in rows ahead of the hero.
	void GalleryCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		ClearGallery(World);
		UGloamAssets* Assets = UGloamAssets::Get(World);
		const APlayerController* Player = World->GetFirstPlayerController();
		const APawn* Hero = Player ? Player->GetPawn() : nullptr;
		if (!Assets || !Hero || Args.Num() == 0)
		{
			return;                              // without a word it only clears the last gallery away
		}
		TArray<FString> Words;
		Args[0].ParseIntoArray(Words, TEXT(","));
		TArray<const FMeshRow*> Chosen;
		for (const TPair<FName, FMeshRow>& Entry : MeshRows())
		{
			const FString Name = Entry.Key.ToString();
			if (Words.ContainsByPredicate([&Name](const FString& Word) { return Name.Contains(Word); }))
			{
				Chosen.Add(&Entry.Value);
			}
		}
		const float Step = Args.Num() > 1 ? FMath::Clamp(FCString::Atof(*Args[1]), 40.f, 1000.f) : 420.f;
		const int32 Wide = FMath::Max(1, FMath::CeilToInt32(FMath::Sqrt(static_cast<float>(Chosen.Num()))));
		const FVector Middle(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
		for (int32 Index = 0; Index < Chosen.Num(); ++Index)
		{
			const FGloamMesh Found = Assets->Find(Chosen[Index]->Name);
			const double Side = (Index % Wide - (Wide - 1) * 0.5) * Step;
			const double Ahead = (Index / Wide - (Wide - 1) * 0.5) * Step;
			// Rows run across the picture; the camera looks along yaw 45, and fronts are turned to it.
			const FVector At = Middle + FRotator(0.0, 45.0, 0.0).RotateVector(FVector(Ahead, Side, 1.0 + (Chosen[Index]->Pivot == EPivot::Base ? 0.0 : Chosen[Index]->Size.Z)));
			AStaticMeshActor* Shown = World->SpawnActor<AStaticMeshActor>();
			if (!Shown || !Shown->GetStaticMeshComponent())
			{
				continue;
			}
			Shown->SetMobility(EComponentMobility::Movable);
			Shown->Tags.Add(GalleryTag);
			UStaticMeshComponent* Part = Shown->GetStaticMeshComponent();
			Part->SetStaticMesh(Found.Mesh);
			if (Found.Material)
			{
				Part->SetMaterial(0, Found.Material);
			}
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Shown->SetActorTransform(Found.Fix * FTransform(FRotator(0.0, 225.0, 0.0), At));
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Gallery: %d meshes"), Chosen.Num());
	}

	// One block of each surface, with the skin that things in motion use, the one of scenery and the one of floors behind each other.
	void SwatchCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		ClearGallery(World);
		const UGloamAssets* Assets = UGloamAssets::Get(World);
		const APlayerController* Player = World->GetFirstPlayerController();
		const APawn* Hero = Player ? Player->GetPawn() : nullptr;
		UStaticMesh* Block = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!Assets || !Hero || !Block || Args.Num() == 0)
		{
			return;
		}
		TArray<FString> Words;
		Args[0].ParseIntoArray(Words, TEXT(","));
		TArray<EGloamMat> Chosen;
		for (int32 Index = 0; Index < static_cast<int32>(EGloamMat::Count); ++Index)
		{
			const EGloamMat Mat = static_cast<EGloamMat>(Index);
			if (Words.Contains(FString(TEXT("All"))) || Words.Contains(EnumText(Mat)))
			{
				Chosen.Add(Mat);
			}
		}
		constexpr int32 WayCount = 3;
		const TCHAR* Ways[WayCount] = { TEXT(""), TEXT("_W"), TEXT("_F") };
		const int32 PerRow = 8;
		const FVector Middle(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
		for (int32 Index = 0; Index < Chosen.Num(); ++Index)
		{
			for (int32 Way = 0; Way < WayCount; ++Way)
			{
				UMaterialInterface* Skin = LoadOwn<UMaterialInterface>(TEXT("Materials"), TEXT("MI_") + EnumText(Chosen[Index]) + Ways[Way]);
				AStaticMeshActor* Shown = Skin ? World->SpawnActor<AStaticMeshActor>() : nullptr;
				if (!Shown || !Shown->GetStaticMeshComponent())
				{
					continue;                    // glow, veil and water have one skin only
				}
				const double Side = (Index % PerRow - (FMath::Min(Chosen.Num(), PerRow) - 1) * 0.5) * 170.0;
				const double Ahead = 330.0 - (Index / PerRow) * 520.0 - Way * 160.0;
				Shown->SetMobility(EComponentMobility::Movable);
				Shown->Tags.Add(GalleryTag);
				Shown->GetStaticMeshComponent()->SetStaticMesh(Block);
				Shown->GetStaticMeshComponent()->SetMaterial(0, Skin);
				Shown->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Shown->SetActorTransform(FTransform(FRotator(0.0, 45.0, 0.0), Middle + FRotator(0.0, 45.0, 0.0).RotateVector(FVector(Ahead, Side, 40.0)), FVector(1.4, 1.4, 0.7)));
			}
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Swatches: %d surfaces"), Chosen.Num());
	}

	void FadeCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		const float Gone = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.f;
		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(GalleryTag))
			{
				UGloamAssets::SetGone(It->GetStaticMeshComponent(), Gone);
			}
		}
	}

	FAutoConsoleCommandWithWorldAndArgs GalleryConsole(TEXT("Gloam.Gallery"),
		TEXT("Shows every mesh whose name holds a word: Gloam.Gallery <word[,word]> [spacing], e.g. Gloam.Gallery Kelp_ or Gloam.Gallery Lever,Valve 200. No word clears it."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GalleryCommand));
	FAutoConsoleCommandWithWorldAndArgs SwatchConsole(TEXT("Gloam.Swatches"),
		TEXT("Shows blocks of surfaces: Gloam.Swatches <All or names>, e.g. Gloam.Swatches Paper,Ink,Ice,Moss. No word clears them."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SwatchCommand));
	FAutoConsoleCommandWithWorldAndArgs FadeConsole(TEXT("Gloam.Fade"),
		TEXT("Thins out the gallery as scenery in front of the camera does: Gloam.Fade <0..1>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FadeCommand));
}
#endif

// ---------------------------------------------------------------- Tests
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Assets; Quit" -nullrhi

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "World/GloamFloorBuilder.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAssetsListTest, "Gloamdelve.Assets.MeshList",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamAssetsListTest::RunTest(const FString& Parameters)
{
	using namespace GloamAssetsLocal;
	const TMap<FName, FMeshRow>& Rows = MeshRows();
	const TCHAR* Parts[] = { TEXT("Floor"), TEXT("FloorAlt"), TEXT("FloorPath"), TEXT("Wall"), TEXT("WallAlt"), TEXT("WallLow"), TEXT("Pillar"),
		TEXT("Light"), TEXT("Big"), TEXT("Tall"), TEXT("Low"), TEXT("Clutter"), TEXT("Breakable") };
	for (const TCHAR* Set : { TEXT("Kelp"), TEXT("Boiler"), TEXT("Reef"), TEXT("Star"), TEXT("Ink"), TEXT("Frost"), TEXT("Town"), TEXT("Maw"), TEXT("Salt"), TEXT("Root") })
	{
		for (const TCHAR* Part : Parts)
		{
			const FString Name = FString::Printf(TEXT("SM_%s_%s"), Set, Part);
			TestTrue(Name, Rows.Contains(FName(*Name)));
		}
	}
	// The halls have the same parts under other names.
	for (const TCHAR* Part : { TEXT("Big"), TEXT("Tall"), TEXT("Low"), TEXT("Clutter"), TEXT("Breakable"), TEXT("Pillar"), TEXT("Light"), TEXT("Wall"), TEXT("WallAlt"), TEXT("WallLow") })
	{
		for (int32 Turn = 0; Turn < 3; ++Turn) { TestTrue(FString(TEXT("The halls have ")) + Part, Rows.Contains(AGloamFloorBuilder::HallsPart(Part, Turn))); }
	}
	for (const TPair<FName, FMeshRow>& Entry : Rows)
	{
		const FVector& Size = Entry.Value.Size;
		TestTrue(Entry.Key.ToString() + TEXT(" has a size"), Size.X > 0.0 && Size.Y > 0.0 && Size.Z > 0.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAssetsColourTest, "Gloamdelve.Assets.StandInColours",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamAssetsColourTest::RunTest(const FString& Parameters)
{
	using namespace GloamAssetsLocal;
	for (int32 Index = 0; Index < static_cast<int32>(EGloamMat::Count); ++Index)
	{
		const EGloamMat Mat = static_cast<EGloamMat>(Index);
		TestFalse(EnumText(Mat) + TEXT(" has a color of its own"), StandInColour(Mat).Equals(FLinearColor::Gray));
	}
	return true;
}
#endif
