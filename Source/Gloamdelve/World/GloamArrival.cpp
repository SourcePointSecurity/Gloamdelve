#include "World/GloamArrival.h"
#include "Rules/GloamAtlas.h"
#include "World/GloamArchitecture.h"

#include "GloamAssets.h"
#include "Dev/GloamTour.h"
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamBody.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Hero/GloamFlow4.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamHdProps.h"
#include "Rules/GloamHdStone.h"
#include "Rules/GloamQuality.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamForecast.h"
#include "World/GloamGroundSkin.h"
#include "World/GloamHatchesBelow.h"
#include "World/GloamSideDelves.h"

#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableRenderAsset.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

namespace GloamArrivalLocal
{
	TAutoConsoleVariable<int32> ArriveSwitch(TEXT("Gloam.Arrive.On"), 1,
		TEXT("1: the next region is read near a hatch, and everything on a floor is drawn once behind the cover. 0: as it was before. The meter runs either way."));

	constexpr double MegaByte = 1024.0 * 1024.0;
	constexpr float PaceMs = 1.5f;                      // of a picture for what is read during play; the engine would take 5
	constexpr int32 PlayBatch = 6;                      // things asked for at once during play
	constexpr int32 CoverBatch = 32;
	constexpr float CalmFrame = 0.022f;                 // seconds; a frame longer than this has enough to do
	constexpr float HarborFrame = 0.045f;               // where nobody fights a slower computer reads ahead too
	constexpr float CalmDanger = 0.3f;
	constexpr double SettleSeconds = 3.0;               // of play before anything is read ahead
	constexpr double ReadMost = 0.6;                    // seconds the cover may wait for what is still being read
	constexpr double LookMost = 0.9;                    // seconds the eye may take, without the waiting for the graphics card (GloamCoverWait.h)
	constexpr double FirstLookMost = 2.5;               // the first time since the program began
	constexpr int32 StandLeast = 4;                     // pictures of the hero behind the cover: made, dressed, ordered, drawn
	constexpr double StandMost = 4.0;                   // seconds he may stand there. His figure was held up before, so it is nearly always there
	constexpr double TitleCalm = 0.7;                   // seconds of the title before anything is read
	constexpr double HarborEvery = 4.0;                 // seconds between two looks at where the harbor leads
	constexpr int32 MostViews = 8;
	constexpr double ViewReach = 850.0;                 // cm around a spot that the eye sees whole
	constexpr double EyeArm = 2300.0;
	constexpr int32 MostShapes = 64;                    // held up on one arrival
	constexpr int32 ShapesAtOnce = 16;
	constexpr int32 SpotsPerSheet = 96;                 // of one mesh with many instances
	constexpr double CleanSpacing = 30.0;               // seconds between two clean-ups of memory in the dark
	constexpr float AfterMinute = 15.f;                 // the regular clean-up comes this much after the first minute
	constexpr double CoverLongest = 180.0;              // no cover lasts so long
	constexpr double PlanMost = 6.0;                    // seconds until a floor has its plan. Whoever waits longer has gone back to the title

	const FName HomePlace(TEXT("Mooring"));
	const FName CommonPlace(TEXT("Hero"));              // no region; nothing is learned for it

	bool bAllSeen = false;                              // the first arrival of the program is over
	TSet<FName> HeldUp;                                 // shapes that were held up once: their shaders stay
	FGloamWorkBook Work;                                // game thread only
	bool bPlaying = false;                              // what is measured now is play
	float PaceWas = -1.f;                               // the engine's own time for loading, while ours holds

	FString BookFile() { return FPaths::ProjectSavedDir() / TEXT("Gloam") / TEXT("Arrivals.txt"); }
	// What our own play has learned comes with the game, so that the very first floor of a new installation is read ahead too.
	FString FirstBookFile() { return FPaths::ProjectContentDir() / TEXT("Learned") / TEXT("Arrivals.txt"); }

	FName PlaceName(EGloamBiome Biome) { return FName(*StaticEnum<EGloamBiome>()->GetNameStringByValue(static_cast<int64>(Biome))); }

	EGloamBiome BiomeOfPlace(FName Place)
	{
		const int64 Value = StaticEnum<EGloamBiome>()->GetValueByNameString(Place.ToString());
		return Value >= 0 && Value < GloamCount<EGloamBiome>() ? static_cast<EGloamBiome>(Value) : EGloamBiome::Count;
	}

	// The region the hero comes to on this floor, asked the way the game mode asks when it makes the floor.
	FName PlaceBelow(const UObject* Context, int32 Floor)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(Context);
		return Hero ? PlaceName(GloamForecast::Of(Hero->Data(), Floor, GloamChart::RoadAt(Hero->Data(), Floor)).Biome) : FName(NAME_None);
	}

	// Every plain shape of the lists that bears the name of a region, by that name: Halls, Kelp and so on.
	const TArray<FString>* ShapesOf(const FString& Set)
	{
		static const TMap<FString, TArray<FString>> All = []()
		{
			// Plain data: thousands of calls in one function take the compiler many minutes.
			static const TCHAR* const Names[] =
			{
#define GLOAM_MESH(MeshName, SizeX, SizeY, SizeZ, PivotAt, StandIn, MainMat, Collision) TEXT(#MeshName),
#include "GloamMeshList.inl"
#undef GLOAM_MESH
			};
			TMap<FString, TArray<FString>> Made;
			for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index)
			{
				const FString Word = GloamGroundSkins::SetOf(static_cast<EGloamBiome>(Index));
				if (Made.Contains(Word)) { continue; }
				TArray<FString>& Mine = Made.Add(Word);
				if (Index == GloamIndex(EGloamBiome::DrownedHalls))
				{
					for (const TCHAR* Role : GloamArchitecture::Roles)
					{
						const FString Mesh = GloamArchitecture::PartFor(EGloamBiome::DrownedHalls, Role).ToString();
						if (!Mesh.StartsWith(TEXT("SM_Halls_"))) { Mine.AddUnique(Mesh); }
					}
				}
				for (const TCHAR* const Each : Names) { const FString Name(Each); if (Name.StartsWith(TEXT("SM_") + Word + TEXT("_"), ESearchCase::CaseSensitive)) { Mine.Add(Name); } }
			}
			return Made;
		}();
		return All.Find(Set);
	}

	// While play goes on, loading gets a small part of each picture, and takes longer for it.
	void SetPace(bool bGentle)
	{
		static IConsoleVariable* Limit = IConsoleManager::Get().FindConsoleVariable(TEXT("s.AsyncLoadingTimeLimit"));
		if (!Limit || bGentle == (PaceWas >= 0.f)) { return; }
		if (bGentle)
		{
			PaceWas = Limit->GetFloat();
			if (PaceWas > PaceMs) { Limit->Set(PaceMs, ECVF_SetByCode); }
			return;
		}
		if (PaceWas > PaceMs) { Limit->Set(PaceWas, ECVF_SetByCode); }
		PaceWas = -1.f;
	}

	// A shape and how it is drawn: the same shape as one of many instances, or in other colours, has shaders of its own.
	uint32 KeyOf(const UObject* Shape, const UPrimitiveComponent& Part)
	{
		uint32 Key = HashCombineFast(GetTypeHash(Shape), GetTypeHash(Part.GetClass()));
		for (int32 Slot = 0; Slot < FMath::Min(Part.GetNumMaterials(), 4); ++Slot)
		{
			const UMaterialInterface* Skin = Part.GetMaterial(Slot);
			Key = HashCombineFast(Key, GetTypeHash(static_cast<const UObject*>(Skin ? Skin->GetMaterial() : nullptr)));
		}
		return Key;
	}

	UObject* ShapeOf(const UPrimitiveComponent& Part)
	{
		if (const UStaticMeshComponent* Still = ::Cast<UStaticMeshComponent>(&Part)) { return Still->GetStaticMesh().Get(); }
		if (const USkeletalMeshComponent* Skinned = ::Cast<USkeletalMeshComponent>(&Part)) { return Skinned->GetSkeletalMeshAsset(); }
		return nullptr;
	}

	// Of the package a shape came from. None for what was made at run time.
	FName PackageOf(const UObject* Shape)
	{
		const UPackage* From = Shape ? Shape->GetOutermost() : nullptr;
		return From && GloamArrivalRules::IsOurs(From->GetName()) ? From->GetFName() : FName(NAME_None);
	}
}

// ---------------------------------------------------------------- One line for everybody else

bool GloamArrival::IsOn() { return GloamArrivalLocal::ArriveSwitch.GetValueOnGameThread() != 0; }

void GloamArrival::Crossing(AGloamGameMode& Mode, int32 Floor, bool bHome) { if (UGloamArrival* Me = UGloamArrival::Get(&Mode)) { Me->Crossing(Mode, Floor, bHome); } }
void GloamArrival::Stands(AGloamGameMode& Mode) { if (UGloamArrival* Me = UGloamArrival::Get(&Mode)) { Me->Stands(Mode); } }
void GloamArrival::Dark(const UObject* Context) { if (UGloamArrival* Me = UGloamArrival::Get(Context)) { Me->Dark(); } }
void GloamArrival::Soon(const UObject* Context, FName Mesh) { if (UGloamArrival* Me = UGloamArrival::Get(Context)) { Me->Soon(Mesh); } }

bool GloamArrival::Shown(AGloamGameMode& Mode)
{
	UGloamArrival* Me = UGloamArrival::Get(&Mode);
	return !Me || Me->Shown(Mode);
}

bool GloamArrival::Stood(AGloamGameMode& Mode)
{
	UGloamArrival* Me = UGloamArrival::Get(&Mode);
	return !Me || Me->Stood(Mode);
}

GloamArrival::FStep::FStep(const ANSICHAR* InName) : Name(InName), Began(FPlatformTime::Seconds()) {}

GloamArrival::FStep::~FStep()
{
	if (IsInGameThread()) { GloamArrivalLocal::Work.Add(Name, (FPlatformTime::Seconds() - Began) * 1000.0, GloamArrivalLocal::bPlaying); }
}

// ---------------------------------------------------------------- The eye behind the cover

AGloamArrivalEye::AGloamArrivalEye()
{
	PrimaryActorTick.bCanEverTick = false;
	Lens = CreateDefaultSubobject<UCameraComponent>(TEXT("Lens"));
	Lens->SetFieldOfView(70.f);
	Lens->bConstrainAspectRatio = false;
	SetRootComponent(Lens);
	SetActorEnableCollision(false);
}

void AGloamArrivalEye::LookAt(const FVector2D& Spot)
{
	const FRotator Heading(-62.0, GloamConst::CameraYaw, 0.0);          // steeper than in play, so that no wall hides what stands behind it
	SetActorLocationAndRotation(FVector(Spot.X, Spot.Y, 0.0) - Heading.Vector() * GloamArrivalLocal::EyeArm, Heading);
}

int32 AGloamArrivalEye::Show(const TArray<TWeakObjectPtr<UObject>>& Shapes, int32 From, int32 Most)
{
	int32 Taken = 0;
	int32 Place = 0;
	for (int32 Index = FMath::Max(From, 0); Index < Shapes.Num() && Place < Most; ++Index, ++Taken)
	{
		UStaticMesh* Still = ::Cast<UStaticMesh>(Shapes[Index].Get());
		USkeletalMesh* Skinned = ::Cast<USkeletalMesh>(Shapes[Index].Get());
		UPrimitiveComponent* Part = nullptr;
		FBoxSphereBounds Size(ForceInit);
		if (Still)
		{
			UStaticMeshComponent* Made = NewObject<UStaticMeshComponent>(this);
			Made->SetStaticMesh(Still);
			Size = Still->GetBounds();
			Part = Made;
		}
		else if (Skinned)
		{
			USkeletalMeshComponent* Made = NewObject<USkeletalMeshComponent>(this);
			Made->SetSkeletalMeshAsset(Skinned);
			Size = Skinned->GetBounds();
			Part = Made;
		}
		else { continue; }
		// Four rows of eight, small, each the same size to the eye.
		const double Scale = 34.0 / FMath::Max(Size.SphereRadius, 1.0);
		const FVector At(650.0, (Place % 8 - 3.5) * 92.0, (1.5 - Place / 8) * 88.0);
		++Place;
		Part->SetupAttachment(Lens);
		Part->SetRelativeTransform(FTransform(FQuat::Identity, At - Size.Origin * Scale, FVector(Scale)));
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCanEverAffectNavigation(false);
		Part->RegisterComponent();
		Held.Add(Part);
	}
	return Taken;
}

void AGloamArrivalEye::PutAway()
{
	for (UPrimitiveComponent* Part : Held) { if (Part) { Part->DestroyComponent(); } }
	Held.Reset();
}

// ---------------------------------------------------------------- The subsystem

UGloamArrival* UGloamArrival::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamArrival>() : nullptr;
}

TStatId UGloamArrival::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamArrival, STATGROUP_Tickables); }
bool UGloamArrival::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

void UGloamArrival::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	FCoreDelegates::OnSyncLoadPackage.AddUObject(this, &UGloamArrival::LoadSeen);
	FCoreUObjectDelegates::GetPostGarbageCollect().AddWeakLambda(this, [this]()
	{
		CleanedAt = FPlatformTime::Seconds();
		if (bCover) { FMemory::Trim(false); }                   // what the old floor left goes back to Windows, where nobody sees the time it takes
	});
	CleanedAt = FPlatformTime::Seconds();
	ReadBook();
}

void UGloamArrival::Deinitialize()
{
	FCoreDelegates::OnSyncLoadPackage.RemoveAll(this);
	FCoreUObjectDelegates::GetPostGarbageCollect().RemoveAll(this);
	if (bBookNew) { WriteBook(); }
	Drop(Now);
	Drop(Ahead);
	Drop(Common);
	Primer.Clear();
	GloamPipelines::Hurry(false, false);
	GloamArrivalLocal::SetPace(false);
	GloamArrivalLocal::bPlaying = false;
	Super::Deinitialize();
}

void UGloamArrival::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	using namespace GloamArrivalLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const bool bReadyNow = Mode && Mode->IsFloorReady();
	const double Clock = FPlatformTime::Seconds();
	if (bReadyNow && !bWasReady)
	{
		bCover = false;
		SetHurry(false);
		GloamPipelines::Hurry(false, false);
		GloamPipelines::MadeInPlay();                           // from here on they are counted
		Drop(Common);                                          // the floor and the hero wear it
		HarborLook = 0.0;
		if (AGloamArrivalEye* Lid = Eye.Get()) { Lid->Destroy(); }          // the hero has the camera now
		Look = ELook::None;
		PlaySince = Clock;
		if (CoverSince > 0.0)
		{
			LastReady = Clock - CoverSince;
			WorstReady = FMath::Max(WorstReady, LastReady);
			++Arrivals;
			UE_LOG(LogGloam, Log, TEXT("ARRIVE %s, floor %d: ready after %.2f s, %d things held (%.0f MB), %d of them read ahead, %d views, %d shapes held up"),
				*Now.Place.ToString(), Mode->GetFloorInfo().Floor, LastReady, Now.Things, Now.Mb, FoundAhead, ViewsMade, ShapesShown);
			UE_LOG(LogGloam, Log, TEXT("ARRIVE waited %.2f s for the graphics card, %d things made meanwhile%s; %d shapes asked for early; %d objects in memory"), Patience.Waited(), Patience.Made(),
				Patience.GaveUp() ? TEXT(", and gave up before all were there") : TEXT(""), Primer.Asked(), GUObjectArray.GetObjectArrayNumMinusAvailable());
		}
		CoverSince = 0.0;
		AwayClock = 0.f;
		// Nothing has piled up yet, so the first minute goes by without a clean-up of memory.
		if (GloamArrival::IsOn() && GEngine) { GEngine->SetTimeUntilNextGarbageCollection(GloamArrivalRules::FirstMinute + AfterMinute); }
	}
	bWasReady = bReadyNow;
	bPlaying = bReadyNow;
	if (bReadyNow)
	{
		MeasurePlay();
		if (GloamArrival::IsOn()) { ReadAhead(DeltaTime); }
	}
	else if (bCover)
	{
		const double Since = Clock - CoverSince;
		if (Since > CoverLongest || (Since > PlanMost && (!Mode || Mode->GetFloorInfo().Cells.Num() == 0)))
		{
			bCover = false;
			GloamPipelines::Hurry(false, false);
		}
		else
		{
			ReadCover();
			if (Look == ELook::First && StepLook()) { Look = ELook::Between; }
		}
	}
	else if (Mode && Mode->GetFloorInfo().Cells.Num() == 0) { AtTitle(); }          // in the first pictures of a cover the old floor still stands
	if (bReadyNow || bCover) { TitleSince = 0.0; }
	if (!bCover && GloamArrival::IsOn()) { Primer.Step(*GetWorld()); }
	Work.BeginFrame();
	LastTick = GFrameCounter;
}

// ---------------------------------------------------------------- Reading

void UGloamArrival::LoadSeen(const FString& Package)
{
	if (bCover && IsInGameThread() && LoadedNow.Num() < 600 && GloamArrivalRules::IsOurs(Package)) { LoadedNow.Add(FName(*Package)); }
}

void UGloamArrival::Drop(FHeld& Set) const
{
	if (Set.Running.IsValid()) { Set.Running->CancelHandle(); }
	Set = FHeld();                                      // whoever still wears a thing keeps it; the rest goes with the next clean-up
}

void UGloamArrival::Begin(FHeld& Set, FName Place, bool bAhead) const
{
	using namespace GloamArrivalLocal;
	Drop(Set);
	if (Place.IsNone()) { return; }
	Set.Place = Place;
	Set.Level = GloamQuality::Level();
	TSet<FName> In;
	for (const FName& Package : GloamArrivalRules::Known(Book, Place, Set.Level, GloamArrivalRules::RowsPerPlace))
	{
		In.Add(Package);
		Set.Wanted.Add({ Package, NAME_None });
	}
	Set.Sure = Set.Wanted.Num();
	const EGloamBiome Biome = BiomeOfPlace(Place);
	if (!bAhead || Biome == EGloamBiome::Count) { return; }

	// Then what bears its name. A region nobody has been to has nothing else.
	const auto Add = [&Set, &In](const FString& Name, const FString& Plain)
	{
		const FName Package(*(TEXT("/Game/Meshes/") + Name));
		bool bThere = false;
		In.Add(Package, &bThere);
		if (!bThere) { Set.Wanted.Add({ Package, Plain.IsEmpty() ? FName(NAME_None) : FName(*(TEXT("/Game/Meshes/") + Plain)) }); }
	};
	const TArray<FString>* Shapes = ShapesOf(GloamGroundSkins::SetOf(Biome));
	const TCHAR* Rich = !GloamHdProps::IsOn() ? TEXT("") : (Set.Level == GloamQuality::Small ? TEXT("_LT") : TEXT("_HD"));
	for (int32 Index = 0; Shapes && Index < Shapes->Num(); ++Index)
	{
		const FString& Plain = (*Shapes)[Index];
		const FName Simple(*Plain);
		bool bStone = false;
		for (int32 Kind = 1; Kind <= 3; ++Kind)
		{
			const FName Better = GloamHdStone::Named(Simple, Kind);
			if (Better != Simple) { Add(Better.ToString(), FString()); bStone = true; }
		}
		if (!bStone) { Add(Plain + Rich, Rich[0] != TEXT('\0') ? Plain : FString()); }
	}
	// In the new lands only these six pieces come from the neighbouring kit.
	if (GloamAtlas::IsDeep(Biome))
	{
		for (const TCHAR* Part : GloamArchitecture::Borrowed)
		{
			const FName Simple = GloamArchitecture::PartFor(Biome, Part);
			const FString Name = Simple.ToString();
			const FName Better = GloamHdStone::Named(Simple, 1);
			if (Better != Simple) { Add(Better.ToString(), Name); }
			else { Add(Name + Rich, Rich[0] != TEXT('\0') ? Name : FString()); }
		}
	}
	const FName Sconce = GloamHdStone::Sconce(Biome);
	if (!Sconce.IsNone()) { Add(Sconce.ToString(), FString()); }
	const FName Landmark = GloamHdStone::Landmark(Biome);
	if (!Landmark.IsNone()) { Add(Landmark.ToString(), FString()); }
}

// One small order at a time: the next goes out when the last has come.
void UGloamArrival::Read(FHeld& Set, int32 Batch, bool bAhead)
{
	using namespace GloamArrivalLocal;
	if (Set.Running.IsValid())
	{
		if (Set.Running->IsLoadingInProgress()) { return; }
		TArray<UObject*> Came;
		Set.Running->GetLoadedAssets(Came);
		for (UObject* One : Came)
		{
			if (!One) { continue; }
			++Set.Things;
			if (bAhead) { Primer.Add(One); }           // behind the cover the things themselves ask
			if (One->IsA<UStreamableRenderAsset>()) { Set.Mb += One->GetResourceSizeBytes(EResourceSizeMode::Exclusive) / MegaByte; }
		}
		Set.Handles.Add(Set.Running);
		Set.Running.Reset();
	}
	if (Set.bFull || Set.Next >= Set.Wanted.Num()) { return; }
	const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();
	if (!GloamArrivalRules::HasRoom(Memory.AvailablePhysical / MegaByte, Memory.AvailableVirtual / MegaByte, Set.Mb, Set.Things, bAhead))
	{
		Set.bFull = true;                               // the floor loads the rest itself, as it always did
		return;
	}
	TArray<FSoftObjectPath> Paths;
	while (Set.Next < Set.Wanted.Num() && Paths.Num() < Batch)
	{
		const FWant& Want = Set.Wanted[Set.Next++];
		for (const FName& Package : { Want.Package, Want.Instead })
		{
			if (Package.IsNone()) { continue; }
			const FString Name = Package.ToString();
			if (!FindPackage(nullptr, *Name) && !FPackageName::DoesPackageExist(Name)) { continue; }
			Paths.Add(FSoftObjectPath(Name + TEXT(".") + FPackageName::GetShortName(Name)));
			break;
		}
	}
	if (Paths.Num() > 0) { Set.Running = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths); }
}

void UGloamArrival::SetHurry(bool bOn) const
{
	AWorldSettings* Settings = GetWorld() ? GetWorld()->GetWorldSettings(false, false) : nullptr;
	if (Settings) { Settings->bHighPriorityLoadingLocal = bOn; }
}

void UGloamArrival::ReadCover()
{
	using namespace GloamArrivalLocal;
	// The clean-up comes first. The plan of the floor then says for certain where it lies.
	if (!GloamArrival::IsOn() || GFrameCounter < CoverFrame + 3) { return; }
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (Info.Cells.Num() > 0)
	{
		const FName Place = Info.IsMooring() ? HomePlace : PlaceName(Info.Biome);
		if (Now.Place != Place) { FoundAhead = 0; Begin(Now, Place, false); }
	}
	Read(Now, CoverBatch, false);
	SetHurry(Now.Running.IsValid());
}

// The title. A player who goes on comes to the harbor first, nearly always, and whoever has a hero takes the last one. So the seconds
// before the first button are used for them. All of it a little at a time: the title has a picture of its own to draw.
void UGloamArrival::AtTitle()
{
	using namespace GloamArrivalLocal;
	const double Clock = FPlatformTime::Seconds();
	if (TitleSince <= 0.0)
	{
		TitleSince = Clock;
		ReadClock = 0.f;
		Drop(Now);
		Drop(Ahead);
		Drop(Common);
		SetHurry(false);
		SetPace(false);
		if (AGloamArrivalEye* Lid = Eye.Get()) { Lid->Destroy(); }
		Look = ELook::None;
		// What is asked for here is a guess about later. Whoever waits for the picture of the title must not wait for it as well.
		GloamPipelines::Hurry(true, false);
	}
	if (!GloamArrival::IsOn() || !FApp::CanEverRender() || Clock - TitleSince < TitleCalm || UGloamGameInstance::HeroOf(this)) { return; }
	ReadClock -= static_cast<float>(FApp::GetDeltaTime());
	if (ReadClock > 0.f) { return; }
	ReadClock = 0.1f;
	if (Common.Place.IsNone()) { BeginCommon(); }
	// Nobody has a hero yet: the first one begins on floor 1, and that lies in the halls for everybody (GloamRules::BiomeFor).
	else if (Ahead.Place.IsNone()) { Begin(Ahead, Common.bNobody ? PlaceName(GloamRules::BiomeFor(1, 0)) : HomePlace, true); }
	else if (!Common.IsDone()) { Read(Common, PlayBatch, true); }
	else { Read(Ahead, PlayBatch, true); }
	SetPace(Common.Running.IsValid() || Ahead.Running.IsValid());
}

void UGloamArrival::BeginCommon()
{
	using namespace GloamArrivalLocal;
	Drop(Common);
	Common.Place = CommonPlace;
	Common.Level = GloamQuality::Level();
	TArray<FString> Packages;
	EGloamHeroClass Who = EGloamHeroClass::Count;
	if (const UGloamGameInstance* Game = UGloamGameInstance::Get(this))
	{
		for (const FGloamHeroSummary& One : Game->ListHeroes()) { if (!One.bDamaged) { Who = One.HeroClass; break; } }
	}
	if (Who < EGloamHeroClass::Count)
	{
		FName Figure;
		EGloamStance Stance = EGloamStance::Staff;
		AGloamWizard::FigureOf(Who, Figure, Stance);
		UGloamBody::Needs(Figure, Stance, Packages);
	}
	Common.bNobody = Who == EGloamHeroClass::Count;
	GloamPipelines::CommonShapes(Who, Packages);
	for (const FString& Package : Packages) { Common.Wanted.Add({ FName(*Package), NAME_None }); }
	Common.Sure = Common.Wanted.Num();
}

// The region behind the hatch the hero stands near, or None.
FName UGloamArrival::DoorNear(AGloamGameMode& Mode, const AGloamWizard& Hero, bool& bOutAway) const
{
	using namespace GloamArrivalLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(Mode);
	const AGloamHatchesBelow* Plates = AGloamHatchesBelow::Find(this);
	const int32 Count = Plates ? Plates->Num() : 0;
	TArray<GloamArrivalRules::FDoor, TInlineAllocator<4>> Doors;
	for (int32 Index = 0; Index < FMath::Clamp(Count, 1, 4); ++Index)
	{
		if (Index > 0 && !Info.MoreExits.IsValidIndex(Index - 1)) { break; }
		const FIntPoint Cell = Index == 0 ? Info.Exit : Info.MoreExits[Index - 1];
		GloamArrivalRules::FDoor& Door = Doors.AddDefaulted_GetRef();
		Door.Far = FVector::Dist2D(Hero.GetActorLocation(), Info.CellToWorld(Cell));
		// At the harbour nobody hunts, so the grid is not walked there.
		Door.Steps = Info.IsMooring() ? 0 : Flow.StepsAt(Cell);
		if (Door.Far > GloamArrivalRules::HatchLeave) { continue; }
		Door.Place = Count > 1 ? PlaceName(Plates->PlateOf(Index).Biome) : PlaceBelow(this, Info.IsMooring() ? Info.Floor : Info.Floor + 1);
	}
	const int32 Best = GloamArrivalRules::PickDoor(Doors, Ahead.Place);
	bOutAway = Best == INDEX_NONE;
	return Best != INDEX_NONE ? Doors[Best].Place : FName(NAME_None);
}

void UGloamArrival::ReadAhead(float DeltaTime)
{
	using namespace GloamArrivalLocal;
	ReadClock -= DeltaTime;
	if (ReadClock > 0.f) { return; }
	const float Waited = 0.1f;
	ReadClock = Waited;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const bool bHarbor = Mode && Mode->GetFloorInfo().IsMooring();
	const bool bCalm = Mode && Hero && Hero->IsUp() && Mode->GetDanger() < CalmDanger && FApp::GetDeltaTime() < (bHarbor ? HarborFrame : CalmFrame) && FPlatformTime::Seconds() - PlaySince > SettleSeconds;
	const GloamArrival::FStep Step("read ahead");

	// What came is counted at any time; new orders only go out in calm moments.
	const bool bBusy = Now.Running.IsValid() || Ahead.Running.IsValid();
	if (!bCalm)
	{
		SetPace(bBusy);
		return;
	}
	bool bAway = true;
	// Out of a side delve one comes back to the floor above, whose region is held already.
	FName Near = !Forced.IsNone() ? Forced : FGloamExtrasHand::IsInside(this) ? FName(NAME_None) : DoorNear(*Mode, *Hero, bAway);
	// From the harbor the way goes down in the end, wherever the hero stands now, and nobody fights here.
	if (Near.IsNone() && bHarbor && !Mode->GetFloorInfo().bPractice)
	{
		if (HarborLook <= 0.0 || FPlatformTime::Seconds() - HarborLook > HarborEvery || Ahead.Place.IsNone())
		{
			HarborLook = FPlatformTime::Seconds();
			Near = PlaceBelow(this, Mode->GetFloorInfo().Floor);
		}
		else { Near = Ahead.Place; }
	}
	if (Near.IsNone())
	{
		AwayClock = Ahead.Place.IsNone() ? 0.f : AwayClock + Waited;
		if (AwayClock > GloamArrivalRules::AwayMost) { Drop(Ahead); AwayClock = 0.f; }
	}
	else
	{
		AwayClock = 0.f;
		// The same region again is there already.
		if (Near == Now.Place && Now.Level == GloamQuality::Level()) { if (!Ahead.Place.IsNone()) { Drop(Ahead); } }
		else if (Near != Ahead.Place || Ahead.Level != GloamQuality::Level()) { Begin(Ahead, Near, true); }
	}
	if (!Now.IsDone()) { Read(Now, PlayBatch, false); }
	else if (!Ahead.Place.IsNone() && !Near.IsNone()) { Read(Ahead, PlayBatch, true); }
	SetPace(Now.Running.IsValid() || Ahead.Running.IsValid());
}

// ---------------------------------------------------------------- Between two floors

void UGloamArrival::Crossing(AGloamGameMode& Mode, int32 Floor, bool bHome)
{
	using namespace GloamArrivalLocal;
	bCover = true;
	CoverFrame = GFrameCounter;
	CoverSince = FPlatformTime::Seconds();
	SetPace(false);
	Primer.Clear();
	Patience.Begin(!bAllSeen);
	Told = -1;
	StandPictures = 0;
	GloamPipelines::Hurry(GloamArrival::IsOn(), !bAllSeen);
	if (bBookNew) { WriteBook(); }
	Look = ELook::None;
	Views.Reset();
	Parade.Reset();
	Unseen.Reset();
	SeenKeys.Reset();
	SeenPackages.Reset();
	Standing.Reset();
	Later.Reset();
	LoadedNow.Reset();
	NextView = NextShape = Hold = ViewsMade = ShapesShown = LeftOver = 0;
	FoundAhead = 0;
	const FName Asked = Forced;                         // by the console, which may also have forced the region of the floor
	Forced = NAME_None;
	if (!GloamArrival::IsOn()) { Drop(Now); Drop(Ahead); Drop(Common); return; }

	// Two regions are never held through the clean-up: the one that comes stays, whether it was here or ahead.
	// A wrong guess costs nothing but time: ReadCover asks the floor itself once it has a plan.
	const FName Place = bHome ? HomePlace : !Asked.IsNone() ? Asked : PlaceBelow(&Mode, Floor);
	const int32 Level = GloamQuality::Level();
	const auto Fits = [Place, Level](const FHeld& Set) { return !Place.IsNone() && Set.Place == Place && Set.Level == Level; };
	if (Fits(Now)) { ++Reused; }
	else if (Fits(Ahead))
	{
		Drop(Now);
		Now = MoveTemp(Ahead);
		Ahead = FHeld();
		FoundAhead = Now.Things;
		++Reused;
		// What only bears the name of the region is not worth waiting for: the floor takes what it uses.
		Now.Wanted.SetNum(FMath::Max(Now.Next, FMath::Min(Now.Sure, Now.Wanted.Num())));
		Now.bFull = false;
	}
	else { Drop(Now); }
	Drop(Ahead);
}

void UGloamArrival::Stands(AGloamGameMode& Mode)
{
	if (GloamArrival::IsOn() && bCover && Look == ELook::None) { BeginLook(false); }
}

bool UGloamArrival::Shown(AGloamGameMode& Mode)
{
	using namespace GloamArrivalLocal;
	if (!GloamArrival::IsOn() || !bCover || Look == ELook::Done) { return true; }
	if (Look != ELook::Last) { BeginLook(true); }
	if (!StepLook()) { return false; }
	if (!Now.IsDone() && FPlatformTime::Seconds() - LookSince < ReadMost) { return false; }
	if (Making()) { return false; }
	EndLook();
	return true;
}

// The hero is the last to come, and the one everybody looks for. Until this he came in the picture that opened the cover, so his figure was
// loaded and his pipelines were made while the player already looked at the empty place.
bool UGloamArrival::Stood(AGloamGameMode& Mode)
{
	using namespace GloamArrivalLocal;
	if (!GloamArrival::IsOn() || !bCover) { return true; }
	if (StandPictures++ == 0)
	{
		StandSince = FPlatformTime::Seconds();
		Patience.Stage();
		return false;
	}
	if (StandPictures <= StandLeast) { return false; }
	return !Making() || FPlatformTime::Seconds() - StandSince > StandMost;
}

bool UGloamArrival::Making()
{
	if (!Patience.Holds(FPlatformTime::Seconds(), GloamPipelines::Left(*GetWorld()))) { return false; }
	if (Patience.ShouldTell() && Told != Patience.Percent())
	{
		Told = Patience.Percent();
		// A line that begins with a new line goes below the one that is there.
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->SetLoading(true, FText::FromString(TEXT("\n") + GloamPipelines::Words(Patience.IsFirst(), Told).ToString())); }
	}
	return true;
}

// ---------------------------------------------------------------- Everything seen once

// Every shape that stands on the floor, and where. Runs behind the cover only.
void UGloamArrival::Gather(TArray<GloamArrivalRules::FStood>& Out)
{
	using namespace GloamArrivalLocal;
	Unseen.Reset();
	TSet<const UObject*> Hidden;
	TInlineComponentArray<UPrimitiveComponent*> Parts;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (*It == Eye.Get()) { continue; }
		Parts.Reset();
		It->GetComponents(Parts);
		for (const UPrimitiveComponent* Part : Parts)
		{
			UObject* Shape = Part->IsRegistered() ? ShapeOf(*Part) : nullptr;
			if (!Shape) { continue; }
			if (const FName Package = PackageOf(Shape); !Package.IsNone()) { SeenPackages.Add(Package); }
			if (It->IsHidden() || !Part->IsVisible())
			{
				bool bThere = false;
				Hidden.Add(Shape, &bThere);
				if (!bThere) { Unseen.Add(Shape); }
				continue;
			}
			Standing.Add(Shape);
			const uint32 Key = KeyOf(Shape, *Part);
			const UInstancedStaticMeshComponent* Sheet = ::Cast<UInstancedStaticMeshComponent>(Part);
			if (!Sheet)
			{
				Out.Add({ Key, FVector2D(Part->Bounds.Origin) });
				continue;
			}
			const int32 Count = Sheet->GetInstanceCount();
			const int32 Stride = FMath::Max(1, Count / SpotsPerSheet);
			for (int32 Index = 0; Index < Count; Index += Stride)
			{
				FTransform Spot;
				if (Sheet->GetInstanceTransform(Index, Spot, true)) { Out.Add({ Key, FVector2D(Spot.GetLocation()) }); }
			}
		}
	}
}

void UGloamArrival::BeginLook(bool bLast)
{
	using namespace GloamArrivalLocal;
	const GloamArrival::FStep Step("cover: looking for shapes");
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	Look = bLast ? ELook::Last : ELook::First;
	LookSince = FPlatformTime::Seconds();
	LookSpent = 0.0;
	Patience.Stage();
	Hold = 0;
	if (!Mode) { return; }
	// Places the first round had no time for come first.
	Views.RemoveAt(0, FMath::Min(NextView, Views.Num()));
	NextView = 0;
	TArray<GloamArrivalRules::FStood> Things;
	Gather(Things);
	TSet<uint32> All = SeenKeys;
	for (const GloamArrivalRules::FStood& Thing : Things) { All.Add(Thing.Key); }
	Views.Append(GloamArrivalRules::PickViews(Things, ViewReach, FMath::Max(1, MostViews - Views.Num()), SeenKeys));
	LeftOver = All.Num() - SeenKeys.Num();
	if (!FApp::CanEverRender()) { Views.Reset(); return; }

	if (!Eye.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Eye = GetWorld()->SpawnActor<AGloamArrivalEye>(AGloamArrivalEye::StaticClass(), FTransform::Identity, Params);
		APlayerController* Player = GetWorld()->GetFirstPlayerController();
		if (Eye.IsValid() && Player) { Player->SetViewTarget(Eye.Get()); }
	}
	if (!bLast) { return; }

	// Where the hero will stand comes last: its pictures are sharp when the cover opens.
	Views.Add(FVector2D(Mode->GetFloorInfo().CellToWorld(Mode->GetFloorInfo().Start)));
	Parade.Reset();
	NextShape = 0;
	const auto Add = [this](UObject* Shape)
	{
		if (!Shape || Parade.Num() >= MostShapes || Standing.Contains(Shape) || (!Shape->IsA<UStaticMesh>() && !Shape->IsA<USkeletalMesh>())) { return; }
		const FName Package = PackageOf(Shape);
		if (Package.IsNone() || HeldUp.Contains(Package) || Parade.Contains(Shape)) { return; }
		Parade.Add(Shape);
	};
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { for (const FName& Name : Later) { Add(Assets->Find(Name).Mesh); } }
	for (const TWeakObjectPtr<UObject>& Shape : Unseen) { Add(Shape.Get()); }
	TArray<UObject*> Loaded;
	if (const UGloamFlow4* Smooth = UGloamFlow4::Get(this)) { Smooth->Ready(Loaded); }
	for (UObject* Shape : Loaded) { Add(Shape); }
	for (const TSharedPtr<FStreamableHandle>& Handle : Now.Handles)
	{
		if (Parade.Num() >= MostShapes) { break; }
		Loaded.Reset();
		if (Handle.IsValid()) { Handle->GetLoadedAssets(Loaded); }
		for (UObject* Shape : Loaded) { Add(Shape); }
	}
}

bool UGloamArrival::StepLook()
{
	using namespace GloamArrivalLocal;
	AGloamArrivalEye* Lid = Eye.Get();
	if (!Lid) { return true; }
	if (Hold > 0) { --Hold; return false; }
	// What has no pipeline yet is left out of a picture, so the eye stays where it is until they are made.
	if (Making())
	{
		LookSpent += FApp::GetDeltaTime();
		return false;
	}
	if (FPlatformTime::Seconds() - LookSince - LookSpent > (bAllSeen ? LookMost : FirstLookMost)) { return true; }
	if (Look == ELook::Last && NextShape < Parade.Num())
	{
		Lid->PutAway();
		const int32 Taken = Lid->Show(Parade, NextShape, ShapesAtOnce);
		if (NextView < Views.Num() && ViewsMade == 0) { Lid->LookAt(Views[NextView]); }
		for (int32 Index = NextShape; Index < NextShape + Taken; ++Index) { if (Parade[Index].IsValid()) { HeldUp.Add(PackageOf(Parade[Index].Get())); ++ShapesShown; } }
		NextShape += Taken;
		Hold = 2;
		return false;
	}
	Lid->PutAway();
	if (NextView >= Views.Num()) { return true; }
	Lid->LookAt(Views[NextView++]);
	++ViewsMade;
	Hold = 2;
	return false;
}

void UGloamArrival::EndLook()
{
	using namespace GloamArrivalLocal;
	Look = ELook::Done;
	bAllSeen = true;
	if (AGloamArrivalEye* Lid = Eye.Get()) { Lid->PutAway(); }          // it keeps the camera until the hero takes it
	// A side delve has a part of its region only: nothing is learned from it, or the rest would be forgotten.
	const UGloamSideDelves* Sides = UGloamSideDelves::Get(this);
	if (Now.Place.IsNone() || (Sides && Sides->IsBuilding())) { return; }
	SeenPackages.Append(LoadedNow);
	GloamArrivalRules::Learn(Book, Now.Place, Now.Level, SeenPackages);
	bBookNew = true;
	// What stands here is held too, so that the next floor of the same region finds it. It costs nothing while the floor wears it.
	TSet<FName> In;
	for (const FWant& Want : Now.Wanted) { In.Add(Want.Package); }
	for (const FName& Package : SeenPackages)
	{
		if (Now.Wanted.Num() >= GloamArrivalRules::HeldThings) { break; }
		if (!In.Contains(Package)) { Now.Wanted.Add({ Package, NAME_None }); }
	}
}

// ---------------------------------------------------------------- Memory and the meter

void UGloamArrival::Dark()
{
	using namespace GloamArrivalLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const double Clock = FPlatformTime::Seconds();
	if (!GloamArrival::IsOn() || !GEngine || !Mode || Mode->GetDanger() > CalmDanger || Clock - CleanedAt < CleanSpacing || IsIncrementalPurgePending()) { return; }
	GEngine->ForceGarbageCollection(false);
	CleanedAt = Clock;
}

// The time the engine gives for this frame is the length of the one before, so its work is looked for there.
void UGloamArrival::MeasurePlay()
{
	using namespace GloamArrivalLocal;
	const float Took = static_cast<float>(FApp::GetDeltaTime() * 1000.0);
	const double Since = FPlatformTime::Seconds() - PlaySince;
	if (LastTick + 1 == GFrameCounter && !UGloamTour::JustShot() && Since > 0.05 && Since < GloamArrivalRules::FirstMinute)
	{
		LongPictures += Took > GloamArrivalRules::PictureGoal ? 1 : 0;
		if (Took > WorstPicture)
		{
			WorstPicture = Took;
			WorstWork = TopWas;
			WorstWorkMs = TopWasMs;
		}
	}
	TopWas = Work.TopName();
	TopWasMs = Work.TopTime();
}

void UGloamArrival::ResetMeter()
{
	GloamArrivalLocal::Work.Reset();
	LongPictures = 0;
	WorstPicture = 0.f;
	WorstWork = TopWas = nullptr;
	WorstWorkMs = TopWasMs = WorstReady = 0.0;
	Arrivals = Reused = 0;
}

void UGloamArrival::Report() const
{
	using namespace GloamArrivalLocal;
	const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();
	UE_LOG(LogGloam, Log, TEXT("ARRIVE report. Arriving without a stutter is %s. %d arrivals, %d found their region there already. The last floor was ready after %.2f s, the slowest after %.2f s (goal %.1f s)"),
		GloamArrival::IsOn() ? TEXT("on") : TEXT("off"), Arrivals, Reused, LastReady, WorstReady, GloamArrivalRules::ReadyGoal);
	UE_LOG(LogGloam, Log, TEXT("ARRIVE first minutes: longest picture %.1f ms (goal %.0f ms), %d over the goal; the longest work in it: %s, %.1f ms"),
		WorstPicture, GloamArrivalRules::PictureGoal, LongPictures, WorstWork ? ANSI_TO_TCHAR(WorstWork) : TEXT("nothing that is measured"), WorstWorkMs);
	const auto Line = [](const TCHAR* Word, const FHeld& Set)
	{
		UE_LOG(LogGloam, Log, TEXT("ARRIVE %s: %s, picture level %d, %d of %d things asked for, %d there, %.1f MB%s%s"), Word, Set.Place.IsNone() ? TEXT("nothing") : *Set.Place.ToString(), Set.Level,
			Set.Next, Set.Wanted.Num(), Set.Things, Set.Mb, Set.Running.IsValid() ? TEXT(", reading") : TEXT(""), Set.bFull ? TEXT(", stopped to save memory") : TEXT(""));
	};
	Line(TEXT("held"), Now);
	Line(TEXT("ahead"), Ahead);
	UE_LOG(LogGloam, Log, TEXT("ARRIVE the graphics card made %d pipelines late since the last report or cover"), GloamPipelines::MadeInPlay());
	UE_LOG(LogGloam, Log, TEXT("ARRIVE seen behind the cover: %d views, %d shapes held up, %d sorts left over, %d things learned in all. Free: %.0f MB, and %.0f MB to promise"),
		ViewsMade, ShapesShown, LeftOver, Book.Num(), Memory.AvailablePhysical / MegaByte, Memory.AvailableVirtual / MegaByte);
	for (const bool bPlay : { false, true })
	{
		for (const FGloamWorkBook::FRow& Row : Work.Longest(bPlay, bPlay ? 12 : 16))
		{
			UE_LOG(LogGloam, Log, TEXT("ARRIVE %s: %s, longest %.2f ms, on average %.2f ms, %d times"), bPlay ? TEXT("in play") : TEXT("behind the cover"),
				ANSI_TO_TCHAR(Row.Name), Row.Worst, Row.Sum / FMath::Max(Row.Count, 1), Row.Count);
		}
	}
}

// ---------------------------------------------------------------- What the regions need

void UGloamArrival::ReadBook()
{
	Book.Reset();
	bBookNew = false;
	const auto ReadOne = [](const FString& File)
	{
		TArray<GloamArrivalRules::FNeed> Out;
		TArray<FString> Lines;
		if (!FPaths::FileExists(File) || !FFileHelper::LoadFileToStringArray(Lines, *File)) { return Out; }
		for (const FString& Line : Lines)
		{
			GloamArrivalRules::FNeed Need;
			if (Out.Num() < GloamArrivalRules::RowsMost && GloamArrivalRules::ReadNeed(Line, Need)) { Out.Add(Need); }
		}
		return Out;
	};
	Book = ReadOne(GloamArrivalLocal::BookFile());
	// A player's own list says nothing yet about regions he has not been to. For those, what came with the game counts.
	GloamArrivalRules::AddUnknown(Book, ReadOne(GloamArrivalLocal::FirstBookFile()));
}

void UGloamArrival::WriteBook()
{
	bBookNew = false;
	TArray<FString> Lines;
	Lines.Reserve(Book.Num());
	for (const GloamArrivalRules::FNeed& Need : Book) { Lines.Add(GloamArrivalRules::WriteNeed(Need)); }
	FFileHelper::SaveStringArrayToFile(Lines, *GloamArrivalLocal::BookFile(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void UGloamArrival::ListLearned() const
{
	TMap<FName, int32> Counts;
	for (const GloamArrivalRules::FNeed& Need : Book) { ++Counts.FindOrAdd(FName(*FString::Printf(TEXT("%s, picture level %d"), *Need.Place.ToString(), Need.Level))); }
	for (const TPair<FName, int32>& Row : Counts) { UE_LOG(LogGloam, Log, TEXT("ARRIVE learned: %s: %d things"), *Row.Key.ToString(), Row.Value); }
	UE_LOG(LogGloam, Log, TEXT("ARRIVE %d things are known. A region is read ahead by this list and by the shapes that bear its name."), Book.Num());
}

void UGloamArrival::ForgetLearned()
{
	Book.Reset();
	WriteBook();
}

void UGloamArrival::HoldUp()
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Player) { return; }
	TArray<TWeakObjectPtr<UObject>> Shapes;
	for (const FHeld* Set : { &Ahead, &Now })
	{
		for (const TSharedPtr<FStreamableHandle>& Handle : Set->Handles)
		{
			TArray<UObject*> Loaded;
			if (Handle.IsValid()) { Handle->GetLoadedAssets(Loaded); }
			for (UObject* Shape : Loaded) { if (Shape && Shapes.Num() < 32 && (Shape->IsA<UStaticMesh>() || Shape->IsA<USkeletalMesh>())) { Shapes.Add(Shape); } }
		}
	}
	FVector From;
	FRotator Way;
	Player->GetPlayerViewPoint(From, Way);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamArrivalEye* Tray = GetWorld()->SpawnActor<AGloamArrivalEye>(AGloamArrivalEye::StaticClass(), From, Way, Params);
	if (!Tray) { return; }
	Tray->Show(Shapes, 0, 32);
	Tray->SetLifeSpan(6.f);
	UE_LOG(LogGloam, Log, TEXT("ARRIVE holds up %d shapes for 6 seconds"), Shapes.Num());
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamArrivalLocal
{
	void ReportCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamArrival* Me = UGloamArrival::Get(World);
		if (!Me) { return; }
		Me->Report();
		if (Args.Num() > 0 && Args[0] == TEXT("reset")) { Me->ResetMeter(); }
	}

	void AheadCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamArrival* Me = UGloamArrival::Get(World);
		if (!Me) { return; }
		const EGloamBiome Biome = Args.Num() > 0 ? BiomeOfPlace(FName(*Args[0])) : EGloamBiome::Count;
		Me->Force(Biome != EGloamBiome::Count ? PlaceName(Biome) : FName(NAME_None));
		UE_LOG(LogGloam, Display, TEXT("ARRIVE %s"), Biome != EGloamBiome::Count ? *FString::Printf(TEXT("reads %s now, a few things at a time"), *Args[0]) : TEXT("reads what lies behind a hatch again"));
	}

	void LearnedCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamArrival* Me = UGloamArrival::Get(World);
		if (!Me) { return; }
		if (Args.Num() > 0 && Args[0] == TEXT("forget")) { Me->ForgetLearned(); }
		Me->ListLearned();
	}

	void ShapesCommand(const TArray<FString>& Args, UWorld* World) { if (UGloamArrival* Me = UGloamArrival::Get(World)) { Me->HoldUp(); } }

	FAutoConsoleCommandWithWorldAndArgs ReportConsole(TEXT("Gloam.Arrive.Report"),
		TEXT("Writes how long floors took, what is held and read ahead, the longest picture of the first minute, and the longest pieces of work. Gloam.Arrive.Report reset: and begins anew."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ReportCommand));
	FAutoConsoleCommandWithWorldAndArgs AheadConsole(TEXT("Gloam.Arrive.Ahead"),
		TEXT("Reads a region as if a hatch to it were near: Gloam.Arrive.Ahead FrostedPumps. Without a name: the hatches decide again."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&AheadCommand));
	FAutoConsoleCommandWithWorldAndArgs LearnedConsole(TEXT("Gloam.Arrive.Learned"),
		TEXT("Lists for how many things each region is known to ask. Gloam.Arrive.Learned forget: begins anew."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&LearnedCommand));
	FAutoConsoleCommandWithWorldAndArgs ShapesConsole(TEXT("Gloam.Arrive.Shapes"),
		TEXT("Holds up to 32 shapes that were read before the camera for six seconds, the way the eye behind the cover sees them."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShapesCommand));
}
#endif
