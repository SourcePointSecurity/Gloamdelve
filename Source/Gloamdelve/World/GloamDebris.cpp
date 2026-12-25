#include "World/GloamDebris.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Hero/GloamBodyAnim.h"
#include "Rules/GloamQuality.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamGroundSkin.h"
#include "World/GloamPickup.h"
#include "Animation/AnimSequence.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"

namespace GloamDebrisLocal
{
	TAutoConsoleVariable<int32> ShardsSwitch(TEXT("Gloam.Look.Shards"), 1,
		TEXT("1: broken things fall into pieces of themselves, 0: the few splinters of before"));
	TAutoConsoleVariable<int32> SwingSwitch(TEXT("Gloam.Look.Swing"), 1,
		TEXT("1: chains, lamps, pennants and fronds hang on the walls and give way, 0: nothing hangs there. Takes effect on the next floor"));
	TAutoConsoleVariable<int32> ToppleSwitch(TEXT("Gloam.Look.Topple"), 1,
		TEXT("1: the fallen slide off in the direction of the last blow, 0: they drop where they stand"));
	TAutoConsoleVariable<int32> CracksSwitch(TEXT("Gloam.Look.Cracks"), 1,
		TEXT("1: heavy blows crack the floor for a while, 0: they leave no mark"));

	// ---- What may be there at once: small, high, ultra.
	constexpr int32 PiecesMost[GloamQuality::Levels] = { 40, 110, 220 };
	constexpr int32 PiecesAFrame[GloamQuality::Levels] = { 16, 36, 60 };
	constexpr int32 PiecesOfOne[GloamQuality::Levels] = { 6, 10, 24 };
	constexpr int32 PiecesOfWall[GloamQuality::Levels] = { 10, 16, 24 };
	constexpr float LieSeconds[GloamQuality::Levels] = { 6.f, 11.f, 18.f };
	constexpr int32 RopesMost[GloamQuality::Levels] = { 10, 20, 30 };
	constexpr float RopeReach[GloamQuality::Levels] = { 1500.f, 2200.f, 2800.f };       // further away they hang still
	constexpr float WindReach[GloamQuality::Levels] = { 900.f, 1600.f, 2200.f };
	constexpr int32 LampsMost[GloamQuality::Levels] = { 0, 2, 4 };
	constexpr int32 CracksMost[GloamQuality::Levels] = { 4, 10, 18 };
	constexpr float CrackSeconds[GloamQuality::Levels] = { 9.f, 16.f, 24.f };
	constexpr int32 SlabsOfOne[GloamQuality::Levels] = { 2, 4, 6 };

	constexpr int32 OrdersMost = 48;
	constexpr float LootRoom = 75.f;            // no piece stays this near to something that can be picked up
	constexpr float LinkLong = 24.f;            // as the art is made
	constexpr float HookHigh = 283.f;
	constexpr float HookOut = 52.f;
	constexpr double RopeBeat = 1.0 / 60.0;
	constexpr float ViewSlope = 1.28f;          // tangent of the camera pitch, as in the floor builder
	constexpr float HalfCell = GloamConst::CellSize * 0.5f;
	const FVector Down(0.0, 0.0, -1.0);
	const FName HangKey(TEXT("Hang"));
	const FName SlabKey(TEXT("SM_Slab"));

	int32 LevelNow() { return FMath::Clamp(GloamQuality::Level(), 0, GloamQuality::Levels - 1); }
	FVector OnFloor(const FVector& At) { return FVector(At.X, At.Y, 0.0); }

	// ---- What hangs on the walls. The end is one more link.
	struct FHang
	{
		const TCHAR* Link;
		const TCHAR* Sign;                      // in place of the second link, may be null
		const TCHAR* End;
		int32 Least;                            // links, with the end
		int32 Most;
		float Heavy;
		float Air;
		bool bLamp;
	};
	const FHang Hangs[] =
	{
		{ TEXT("SM_Hang_Chain"),    nullptr,                TEXT("SM_Hang_Hook"),     4, 6, 2.5f, 0.10f, false },   // 0
		{ TEXT("SM_Hang_Chain"),    nullptr,                TEXT("SM_Hang_Lamp"),     3, 5, 3.0f, 0.16f, true },    // 1
		{ TEXT("SM_Hang_Flag"),     TEXT("SM_Hang_FlagSign"), TEXT("SM_Hang_FlagTail"), 4, 6, 1.0f, 1.00f, false }, // 2
		{ TEXT("SM_Hang_Kelp"),     nullptr,                TEXT("SM_Hang_KelpTip"),  4, 7, 0.8f, 1.10f, false },   // 3
		{ TEXT("SM_Hang_Chain"),    nullptr,                TEXT("SM_Hang_Float"),    3, 5, 2.0f, 0.20f, false },   // 4
		{ TEXT("SM_Hang_Shells"),   nullptr,                TEXT("SM_Hang_Shells"),   4, 6, 1.0f, 0.45f, false },   // 5
		{ TEXT("SM_Hang_Chain"),    nullptr,                TEXT("SM_Hang_Planet"),   3, 5, 3.0f, 0.12f, false },   // 6
		{ TEXT("SM_Hang_Page"),     nullptr,                TEXT("SM_Hang_Page"),     4, 6, 0.6f, 1.30f, false },   // 7
		{ TEXT("SM_Hang_IceChain"), nullptr,                TEXT("SM_Hang_Hook"),     4, 6, 2.8f, 0.05f, false },   // 8
		{ TEXT("SM_Hang_IceChain"), nullptr,                TEXT("SM_Hang_Lamp"),     3, 5, 3.0f, 0.08f, true },    // 9
	};
	const TCHAR* const HangNames[] =
	{
		TEXT("Chain"), TEXT("IceChain"), TEXT("Hook"), TEXT("Lamp"), TEXT("Flag"), TEXT("FlagSign"), TEXT("FlagTail"), TEXT("Kelp"),
		TEXT("KelpTip"), TEXT("Page"), TEXT("Shells"), TEXT("Float"), TEXT("Planet"), TEXT("Bracket")
	};

	void HangsOf(EGloamBiome Biome, TArray<int32, TInlineAllocator<8>>& Out)      // a row that stands twice comes twice as often
	{
		switch (Biome)
		{
		case EGloamBiome::KelpGardens:  Out = { 3, 3, 3, 4 }; break;
		case EGloamBiome::BoilerDeeps:  Out = { 0, 0, 1 }; break;
		case EGloamBiome::GlassReef:    Out = { 5, 5, 4 }; break;
		case EGloamBiome::StarVault:    Out = { 6, 6, 2 }; break;
		case EGloamBiome::InkArchive:   Out = { 7, 7, 1 }; break;
		case EGloamBiome::FrostedPumps: Out = { 8, 8, 9 }; break;
		case EGloamBiome::Town:         Out = { 2, 2, 2, 1 }; break;     // washing and shop flags
		case EGloamBiome::Maw:          Out = { 3, 5, 4 }; break;        // what was swallowed with the sea
		case EGloamBiome::Salt:         Out = { 2, 2, 0 }; break;        // rags and chains of the ships
		case EGloamBiome::Rootwell:     Out = { 3, 3, 1 }; break;        // hair roots look like weed
		default:                        Out = { 2, 2, 0, 1 }; break;
		}
	}

	// ---- What stands or hangs there anyway and gives way. Long: from its origin to the free end, below zero it stands on it.
	struct FGiving { const TCHAR* Mesh; float Long; float Most; float Stiff; };
	const FGiving Givings[] =
	{
		{ TEXT("SM_PaperLantern"),    70.f,   0.55f, 14.f },
		{ TEXT("SM_Moor_LampString"), 60.f,   0.30f, 12.f },
		{ TEXT("SM_Kelp_Tall"),       -260.f, 0.24f, 26.f },
		{ TEXT("SM_StageCurtain"),    -330.f, 0.05f, 40.f },
	};
	const FGiving* GivingFor(FName Mesh)
	{
		for (const FGiving& Row : Givings) { if (Mesh == FName(Row.Mesh)) { return &Row; } }
		return nullptr;
	}

	// How a piece sounds when it comes down.
	EGloamSurface SoundOf(const FString& Source)
	{
		struct FRow { const TCHAR* Word; EGloamSurface Sound; };
		static const FRow Rows[] =
		{
			{ TEXT("Boiler"), EGloamSurface::Metal }, { TEXT("OilBarrel"), EGloamSurface::Metal }, { TEXT("Chandelier"), EGloamSurface::Metal },
			{ TEXT("Urn"), EGloamSurface::Metal }, { TEXT("Star_Breakable"), EGloamSurface::Metal }, { TEXT("Frost_Wall"), EGloamSurface::Metal },
			{ TEXT("Ice"), EGloamSurface::Ice }, { TEXT("icicle"), EGloamSurface::Ice }, { TEXT("Frost"), EGloamSurface::Ice },
			{ TEXT("Kelp_Breakable"), EGloamSurface::Kelp }, { TEXT("Maw_"), EGloamSurface::Kelp }, { TEXT("Town_Breakable"), EGloamSurface::Paper }, { TEXT("Book"), EGloamSurface::Paper }, { TEXT("Ink"), EGloamSurface::Wood },
			{ TEXT("Crate"), EGloamSurface::Wood }, { TEXT("RollBarrel"), EGloamSurface::Wood }, { TEXT("Cart"), EGloamSurface::Wood },
			{ TEXT("Nest"), EGloamSurface::Wood },
		};
		for (const FRow& Row : Rows) { if (Source.Contains(Row.Word)) { return Row.Sound; } }
		return EGloamSurface::Stone;
	}

	// Colours of a crack: the crumbled edge and the gap.
	bool CrackColours(EGloamSurface Ground, FLinearColor& Pale, FLinearColor& Deep)
	{
		switch (Ground)
		{
		case EGloamSurface::Stone: Pale = FLinearColor(0.105f, 0.105f, 0.100f); Deep = FLinearColor(0.006f, 0.007f, 0.008f); return true;
		case EGloamSurface::Wood:  Pale = FLinearColor(0.115f, 0.080f, 0.050f); Deep = FLinearColor(0.010f, 0.007f, 0.005f); return true;
		case EGloamSurface::Ice:   Pale = FLinearColor(0.330f, 0.400f, 0.440f); Deep = FLinearColor(0.020f, 0.045f, 0.060f); return true;
		case EGloamSurface::Glass: Pale = FLinearColor(0.170f, 0.150f, 0.180f); Deep = FLinearColor(0.012f, 0.010f, 0.020f); return true;
		default: return false;                  // mud, growth, water, paper and steel do not crack
		}
	}
}

// ---------------------------------------------------------------- For everybody else

bool GloamDebris::Shatter(const UObject* Context, FName Source, const FTransform& Where, const FVector& Way, float Strength)
{
	UGloamDebris* Debris = UGloamDebris::Get(Context);
	return Debris && Debris->Order(Source, Where, Way, Strength);
}

bool GloamDebris::ShatterPart(const UStaticMeshComponent* Body, const FVector& Way, float Strength)
{
	const UStaticMesh* Mesh = IsValid(Body) ? Body->GetStaticMesh() : nullptr;
	return Mesh && Body->IsVisible() && Shatter(Body, Mesh->GetFName(), Body->GetComponentTransform(), Way, Strength);
}

void GloamDebris::BlowLanded(const UObject* Context, const FVector& From, const FVector& To, float Radius, const FGloamHit& Hit)
{
	if (UGloamDebris* Debris = UGloamDebris::Get(Context)) { Debris->Blow(From, To, Radius, Hit); }
}

void GloamDebris::Crack(const UObject* Context, const FVector& At, float Radius)
{
	if (UGloamDebris* Debris = UGloamDebris::Get(Context)) { Debris->AddCrack(At, Radius); }
}

void GloamDebris::PushFallen(AGloamFoe* Who, const FVector& Way)
{
	if (UGloamDebris* Debris = UGloamDebris::Get(Who)) { Debris->AddFallen(Who, Way); }
}

bool GloamDebris::Sways(FName Mesh)
{
	return GloamDebrisLocal::SwingSwitch.GetValueOnGameThread() != 0 && GloamDebrisLocal::GivingFor(Mesh) != nullptr;
}

void GloamDebris::Sway(UInstancedStaticMeshComponent* Sheet, FName Mesh)
{
	if (UGloamDebris* Debris = UGloamDebris::Get(Sheet)) { Debris->AddSheet(Sheet, Mesh); }
}

void GloamDebris::SwayPart(UStaticMeshComponent* Body)
{
	if (UGloamDebris* Debris = UGloamDebris::Get(Body)) { Debris->AddPart(Body); }
}

// ---------------------------------------------------------------- Its life

UGloamDebris* UGloamDebris::Get(const UObject* Context)
{
	const UWorld* World = IsValid(Context) ? Context->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGloamDebris>() : nullptr;
}

TStatId UGloamDebris::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamDebris, STATGROUP_Tickables); }

bool UGloamDebris::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UGloamDebris::Deinitialize()
{
	// The world takes its components down itself; here only what points at them is let go.
	bFloor = false;
	Orders.Empty();
	Swaying.Empty();
	Ropes.Empty();
	Fallen.Empty();
	Sheets.Empty();
	SheetNames.Empty();
	Loads.Empty();
	LoadPaths.Empty();
	Sets.Empty();
	Bodies.Empty();
	Pieces.Empty();
	Marks.Empty();
	MarkSkins.Empty();
	Cracks.Empty();
	Lamps.Empty();
	Carrier = nullptr;
	Super::Deinitialize();
}

bool UGloamDebris::Ready()
{
	if (IsValid(Carrier)) { return true; }
	UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown) { return false; }
	// Whatever hung on an older carrier went with it.
	Bodies.Reset();
	Pieces.Reset();
	Marks.Reset();
	MarkSkins.Reset();
	Cracks.Reset();
	Lamps.Reset();
	Sheets.Reset();
	SheetNames.Reset();
	Ropes.Reset();
	FActorSpawnParameters How;
	How.ObjectFlags |= RF_Transient;
	How.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Carrier = World->SpawnActor<AActor>(How);
	return Carrier != nullptr;
}

void UGloamDebris::FloorCame(AGloamGameMode& Mode)
{
	using namespace GloamDebrisLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	bFloor = true;
	bRopesHung = false;
	FloorSeed = Info.Seed;
	Biome = Info.Biome;
	Broken = 0;
	Cracked = 0;
	if (!Ready()) { return; }

	// The shapes of this region and those that turn up everywhere. Other regions' are let go.
	const bool bHalls = Biome == EGloamBiome::DrownedHalls;
	const FString Region = GloamGroundSkins::SetOf(Biome);
	TArray<FName> Wanted = { TEXT("SM_SpecimenCrate"), TEXT("SM_Halls_Urn"), TEXT("SM_OilBarrel"), TEXT("SM_RollBarrel"), TEXT("SM_BookTower"), TEXT("SM_IceBlock"),
		TEXT("SM_Chandelier") };
	Wanted.Add(bHalls ? FName(TEXT("SM_WallSlate")) : FName(*FString::Printf(TEXT("SM_%s_Wall"), *Region)));
	if (!bHalls) { Wanted.Add(FName(*FString::Printf(TEXT("SM_%s_Breakable"), *Region))); }
	if (Biome == EGloamBiome::FrostedPumps) { Wanted.Add(TEXT("SM_HazardIcicle")); }
	if (Info.Event == EGloamEvent::Smuggler) { Wanted.Add(TEXT("SM_SmugglerCart")); }
	if (Info.Event == EGloamEvent::BeastNest) { Wanted.Add(TEXT("SM_BeastNest")); }
	if (CracksSwitch.GetValueOnGameThread() != 0) { Wanted.Add(SlabKey); }
	if (SwingSwitch.GetValueOnGameThread() != 0 && !Info.IsMooring()) { Wanted.Add(HangKey); }
	for (auto It = Sets.CreateIterator(); It; ++It) { if (!Wanted.Contains(It.Key())) { It.RemoveCurrent(); } }
	if (ShardsSwitch.GetValueOnGameThread() == 0) { Wanted.RemoveAll([](const FName& Name) { return Name != HangKey && Name != SlabKey; }); }
	for (const FName& Name : Wanted) { Want(Name); }
	if (!bCrackSkinSought && FPackageName::DoesPackageExist(TEXT("/Game/Materials/M_GloamCrack")))
	{
		CrackSkin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_GloamCrack.M_GloamCrack"));
	}
	bCrackSkinSought = true;
}

void UGloamDebris::FloorWent()
{
	bFloor = false;
	bRopesHung = false;
	Orders.Reset();
	Swaying.Reset();
	Fallen.Reset();
	Movers.Reset();
	Loot.Reset();
	for (int32 Index = 0; Index < Pieces.Num(); ++Index) { Release(Index); }
	for (int32 Index = 0; Index < Cracks.Num(); ++Index)
	{
		Cracks[Index].Age = -1.f;
		if (IsValid(Marks[Index])) { Marks[Index]->SetVisibility(false); }
	}
	for (const TObjectPtr<UInstancedStaticMeshComponent>& Sheet : Sheets) { if (IsValid(Sheet)) { Sheet->DestroyComponent(); } }
	Sheets.Reset();
	SheetNames.Reset();
	Ropes.Reset();
	for (const TObjectPtr<UPointLightComponent>& Lamp : Lamps) { if (IsValid(Lamp)) { Lamp->SetVisibility(false); } }
}

void UGloamDebris::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const bool bNow = Mode && Mode->IsFloorReady();
	if (bFloor && (!bNow || Mode->GetFloorInfo().Seed != FloorSeed)) { FloorWent(); }
	if (!bNow) { return; }
	if (!bFloor) { FloorCame(*Mode); }
	if (!IsValid(Carrier)) { return; }

	const float Step = FMath::Min(DeltaTime, 0.1f);
	Clock += Step;
	TapRest -= Step;
	CreakRest -= Step;
	CrackRest -= Step;
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	TickLoads();
	TickOrders();

	LootClock -= Step;
	if (LootClock <= 0.f)
	{
		LootClock = 0.35f;
		Loot.Reset();
		if (CountLive() > 0) { for (TActorIterator<AGloamPickup> It(GetWorld()); It; ++It) { Loot.Add(It->GetActorLocation()); } }
	}
	TickPieces(Step, Hero);
	if (Swaying.Num() > 0 || Ropes.Num() > 0)
	{
		GatherBodies(Hero, *Mode);
		TickSways(Step, Hero);
	}
	if (!bRopesHung && Loaded(GloamDebrisLocal::HangKey))
	{
		bRopesHung = true;
		HangRopes(*Mode);
	}
	if (Ropes.Num() > 0) { TickRopes(Step, Hero, *Mode); }
	TickLamps(Hero);
	TickFallen(Step, *Mode);
	TickCracks(Step);
	if (Hero) { HeroWas = Hero->GetActorLocation(); }
}

// ---------------------------------------------------------------- Finding the pieces

void UGloamDebris::Want(FName Source)
{
	using namespace GloamDebrisLocal;
	if (Absent.Contains(Source) || Sets.Contains(Source) || LoadPaths.Contains(Source)) { return; }
	TArray<FSoftObjectPath> Paths;
	auto Look = [&Paths](const FString& Name)
	{
		const FString Package = TEXT("/Game/Meshes/Shards/") + Name;
		if (!FPackageName::DoesPackageExist(Package)) { return false; }
		Paths.Add(FSoftObjectPath(Package + TEXT(".") + Name));
		return true;
	};
	if (Source == HangKey)
	{
		for (const TCHAR* Name : HangNames) { Look(FString(TEXT("SM_Hang_")) + Name); }
	}
	else
	{
		const FString Short = Source.ToString().RightChop(3);
		for (int32 Index = 0; Index < 32; ++Index) { if (!Look(FString::Printf(TEXT("SM_Sh_%s_%02d"), *Short, Index))) { break; } }
	}
	if (Paths.Num() == 0) { Absent.Add(Source); return; }
	Loads.Add(Source, UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths));
	LoadPaths.Add(Source, MoveTemp(Paths));
}

void UGloamDebris::TickLoads()
{
	for (auto It = LoadPaths.CreateIterator(); It; ++It)
	{
		const TSharedPtr<FStreamableHandle>* Handle = Loads.Find(It.Key());
		if (Handle && Handle->IsValid() && !(*Handle)->HasLoadCompleted() && !(*Handle)->WasCanceled()) { continue; }
		FGloamShardSet Set;
		for (const FSoftObjectPath& Path : It.Value())
		{
			if (UStaticMesh* Mesh = ::Cast<UStaticMesh>(Path.ResolveObject())) { Set.Meshes.Add(Mesh); }
		}
		if (Set.Meshes.Num() > 0) { Sets.Add(It.Key(), MoveTemp(Set)); }
		else { Absent.Add(It.Key()); }
		Loads.Remove(It.Key());
		It.RemoveCurrent();
	}
}

const TArray<TObjectPtr<UStaticMesh>>* UGloamDebris::Loaded(FName Source) const
{
	const FGloamShardSet* Set = Sets.Find(Source);
	return Set ? &Set->Meshes : nullptr;
}

// ---------------------------------------------------------------- Pieces

bool UGloamDebris::Order(FName Source, const FTransform& Where, const FVector& Way, float Strength)
{
	using namespace GloamDebrisLocal;
	if (!bFloor || ShardsSwitch.GetValueOnGameThread() == 0 || !IsValid(Carrier)) { return false; }
	if (!Loaded(Source)) { Want(Source); return false; }
	if (Orders.Num() >= OrdersMost) { return false; }
	FOrder& Made = Orders.AddDefaulted_GetRef();
	Made.Source = Source;
	Made.Where = Where;
	Made.Way = Way;
	Made.Strength = FMath::Clamp(Strength * (BlowFrame == GFrameCounter ? BlowStrength : 1.f), 0.4f, 2.6f);
	++Broken;
	return true;
}

int32 UGloamDebris::CountLive() const
{
	int32 Count = 0;
	for (const FPiece& Piece : Pieces) { Count += Piece.State != EPiece::Free ? 1 : 0; }
	return Count;
}

void UGloamDebris::TickOrders()
{
	using namespace GloamDebrisLocal;
	if (Orders.Num() == 0) { return; }
	const int32 Level = LevelNow();
	int32 Left = PiecesAFrame[Level];
	int32 Live = CountLive();
	int32 Finished = 0;
	for (FOrder& One : Orders)
	{
		if (Left <= 0) { break; }
		const TArray<TObjectPtr<UStaticMesh>>* Meshes = Loaded(One.Source);
		if (!Meshes) { ++Finished; continue; }
		const FString Name = One.Source.ToString();
		const bool bWall = Name.Contains(TEXT("Wall"));
		int32 Count = FMath::Min(Meshes->Num(), bWall ? PiecesOfWall[Level] : PiecesOfOne[Level]);
		// When much lies about already, the largest pieces have to do. They come first in every set.
		if (Live > PiecesMost[Level] * 7 / 10) { Count = FMath::Max(3, Count / 2); }
		FVector Middle = FVector::ZeroVector;
		for (const TObjectPtr<UStaticMesh>& Mesh : *Meshes) { Middle += Mesh ? One.Where.TransformPosition(Mesh->GetBounds().Origin) : FVector::ZeroVector; }
		Middle /= FMath::Max(1, Meshes->Num());
		const FVector Way = One.Way.GetSafeNormal();
		const EGloamSurface Sound = SoundOf(Name);
		while (One.Next < Count && Left > 0)
		{
			UStaticMesh* Mesh = (*Meshes)[One.Next++];
			if (!Mesh) { continue; }
			const int32 Index = TakePiece();
			if (Index == INDEX_NONE) { One.Next = Count; break; }
			const float Half = static_cast<float>(Mesh->GetBounds().SphereRadius * One.Where.GetMaximumAxisScale());
			const float Light = FMath::Clamp(26.f / FMath::Max(Half, 1.f), 0.55f, 1.25f);         // small ones fly further
			const FVector Off = (One.Where.TransformPosition(Mesh->GetBounds().Origin) - Middle).GetSafeNormal();
			const FVector Dir = (Way * 0.95 + Off * 0.65 + FVector(0.0, 0.0, FMath::FRandRange(0.25, 0.70))).GetSafeNormal();
			const float Fast = (140.f + 200.f * One.Strength) * FMath::FRandRange(0.70f, 1.25f) * Light * (bWall ? 0.8f : 1.f);
			const FVector Roll = FVector::CrossProduct(FVector::UpVector, Way) * (170.f * One.Strength) + FMath::VRand() * FMath::FRandRange(60.f, 340.f);
			Launch(Index, Mesh, One.Where, Dir * Fast, Roll * Light, Sound);
			--Left;
			++Live;
		}
		if (One.Next < Count) { break; }
		++Finished;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			// Dust goes along with the blow; the caller has made what hangs over the spot.
			Fx->Motes(EGloamMote::Dust, Middle, Way + FVector(0.0, 0.0, 0.25), bWall ? 18 : 5, 110.f + 110.f * One.Strength, 0.5f, bWall ? 2.f : 1.2f);
		}
	}
	Orders.RemoveAt(0, Finished);
}

int32 UGloamDebris::TakePiece()
{
	using namespace GloamDebrisLocal;
	const int32 Level = LevelNow();
	int32 Lying = INDEX_NONE;
	int32 Moving = INDEX_NONE;
	int32 Live = 0;
	int32 Unused = INDEX_NONE;
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		const FPiece& Piece = Pieces[Index];
		if (Piece.State == EPiece::Free) { Unused = Index; continue; }
		++Live;
		int32& Best = Piece.State == EPiece::Flying ? Moving : Lying;
		if (Best == INDEX_NONE || Piece.Rest < Pieces[Best].Rest) { Best = Index; }
	}
	if (Live >= PiecesMost[Level])
	{
		const int32 Old = Lying != INDEX_NONE ? Lying : (Moving != INDEX_NONE && Pieces[Moving].Age > 0.8f ? Moving : INDEX_NONE);
		if (Old != INDEX_NONE) { Release(Old); }
		return Old;
	}
	if (Unused != INDEX_NONE) { return Unused; }

	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(Carrier);
	Body->SetMobility(EComponentMobility::Movable);
	Body->SetCollisionObjectType(ECC_PhysicsBody);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetGenerateOverlapEvents(false);
	Body->SetCanEverAffectNavigation(false);
	Body->SetReceivesDecals(false);
	Body->SetAffectDynamicIndirectLighting(false);
	Body->CanCharacterStepUpOn = ECB_No;
	Body->BodyInstance.SetMaxDepenetrationVelocity(70.f);       // pieces that begin inside a wall must not shoot out of it
	Body->SetVisibility(false);
	Body->RegisterComponent();
	Body->SetLinearDamping(0.12f);
	Body->SetAngularDamping(0.8f);
	Bodies.Add(Body);
	return Pieces.AddDefaulted();
}

void UGloamDebris::Release(int32 Index)
{
	FPiece& Piece = Pieces[Index];
	if (Piece.State == EPiece::Free) { return; }
	Piece = FPiece();
	UStaticMeshComponent* Body = Bodies[Index];
	if (IsValid(Body))
	{
		if (Body->IsSimulatingPhysics()) { Body->SetSimulatePhysics(false); }
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Body->SetVisibility(false);
	}
}

void UGloamDebris::Launch(int32 Index, UStaticMesh* Mesh, const FTransform& Where, const FVector& Speed, const FVector& Spin, EGloamSurface Sound)
{
	using namespace GloamDebrisLocal;
	const int32 Level = LevelNow();
	UStaticMeshComponent* Body = Bodies[Index];
	FPiece& Piece = Pieces[Index];
	Piece = FPiece();
	if (!IsValid(Body)) { return; }
	Body->SetStaticMesh(Mesh);
	Body->SetWorldTransform(Where, false, nullptr, ETeleportType::ResetPhysics);
	Body->SetCastShadow(Level > GloamQuality::Small);
	Body->SetVisibleInRayTracing(Level > GloamQuality::Small);
	Body->SetCollisionResponseToChannel(ECC_PhysicsBody, Level >= GloamQuality::Ultra ? ECR_Block : ECR_Ignore);
	Body->SetVisibility(true);
	Piece.State = EPiece::Flying;
	Piece.Sound = Sound;
	Piece.Size = static_cast<float>(Mesh->GetBounds().SphereRadius * Where.GetMaximumAxisScale());
	Piece.Rest = LieSeconds[Level] * FMath::FRandRange(0.75f, 1.3f);
	Piece.Middle = Body->Bounds.Origin;
	Nudge(Index, Speed);
	Body->SetPhysicsAngularVelocityInDegrees(Spin);
}

void UGloamDebris::Nudge(int32 Index, const FVector& Speed)
{
	UStaticMeshComponent* Body = Bodies[Index];
	FPiece& Piece = Pieces[Index];
	Piece.State = EPiece::Flying;
	Piece.Age = 0.f;
	Piece.Still = 0.f;
	Piece.Drop = 0.f;
	Piece.bTapped = false;
	// Physics only: nothing in the game asks where these are, so no step, shot or look is ever stopped by one.
	Body->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	Body->SetSimulatePhysics(true);
	Body->SetPhysicsLinearVelocity(Speed);
}

void UGloamDebris::TickPieces(float DeltaTime, const AGloamWizard* Hero)
{
	using namespace GloamDebrisLocal;
	if (Pieces.Num() == 0) { return; }
	const int32 Level = LevelNow();
	const FVector Here = Hero ? Hero->GetActorLocation() : FVector(1.0e9);
	const FVector Gait = Hero && DeltaTime > UE_SMALL_NUMBER ? OnFloor((Here - HeroWas) / DeltaTime).GetClampedToMaxSize(900.0) : FVector::ZeroVector;
	const bool bWalks = Gait.SizeSquared() > FMath::Square(120.0) && Gait.SizeSquared() < FMath::Square(899.0);        // more than that is a jump through space
	const float Haste = CountLive() > PiecesMost[Level] * 3 / 4 ? 2.f : 1.f;
	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		FPiece& Piece = Pieces[Index];
		if (Piece.State == EPiece::Free) { continue; }
		UStaticMeshComponent* Body = Bodies[Index];
		if (!IsValid(Body)) { Piece.State = EPiece::Free; continue; }
		Piece.Age += DeltaTime;
		Piece.Rest -= DeltaTime * Haste;
		if (Piece.State == EPiece::Flying)
		{
			Piece.Middle = Body->Bounds.Origin;
			const FVector Speed = Body->GetPhysicsLinearVelocity();
			const float Falling = static_cast<float>(FMath::Max(0.0, -Speed.Z));
			if (Piece.Middle.Z < -350.0 || Piece.Age > 9.f) { Release(Index); continue; }
			if (!Piece.bTapped && Piece.Drop > 130.f && Falling < Piece.Drop * 0.45f)
			{
				Piece.bTapped = true;
				if (Fx && TapRest <= 0.f)
				{
					TapRest = 0.055f;
					Fx->Footstep(Piece.Middle, Piece.Sound, FMath::Clamp(Piece.Size / 75.f, 0.08f, 0.65f));
					if (Level > GloamQuality::Small && Piece.Size > 26.f) { Fx->Motes(EGloamMote::Dust, OnFloor(Piece.Middle) + FVector(0.0, 0.0, 5.0), FVector::UpVector, 2, 55.f, 0.95f, 0.8f); }
				}
			}
			Piece.Drop = Falling;
			Piece.Still = Speed.SizeSquared() < FMath::Square(14.0) ? Piece.Still + DeltaTime : 0.f;
			if (Piece.Still > 0.25f || (Piece.Age > 4.5f && FMath::Abs(Speed.Z) < 40.0))
			{
				Piece.State = EPiece::Lying;
				Body->SetSimulatePhysics(false);
				Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
			continue;
		}
		if (Piece.State == EPiece::Lying)
		{
			bool bOnLoot = false;
			for (const FVector& Find : Loot) { if (FVector::DistSquared2D(Find, Piece.Middle) < FMath::Square(LootRoom + Piece.Size * 0.5f)) { bOnLoot = true; break; } }
			if (bOnLoot || Piece.Rest <= 0.f) { Piece.State = EPiece::Sinking; continue; }
			// Whoever walks through them kicks them aside.
			if (bWalks && Piece.Middle.Z < Here.Z && FVector::DistSquared2D(Here, Piece.Middle) < FMath::Square(34.0 + Piece.Size * 0.5))
			{
				const FVector Side = OnFloor(Piece.Middle - Here).GetSafeNormal();
				Nudge(Index, Gait * FMath::FRandRange(0.35, 0.65) + Side * 90.0 + FVector(0.0, 0.0, FMath::FRandRange(50.0, 110.0)));
				Body->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 260.f);
			}
			continue;
		}
		const float Deep = static_cast<float>(Body->Bounds.BoxExtent.Z * 2.0) + 4.f;
		const float Step = FMath::Max(14.f, Deep / 1.6f) * DeltaTime;
		Piece.Sunk += Step;
		Body->AddWorldOffset(FVector(0.0, 0.0, -Step), false, nullptr, ETeleportType::TeleportPhysics);
		if (Piece.Sunk >= Deep) { Release(Index); }
	}
}

// ---------------------------------------------------------------- Blows

void UGloamDebris::Blow(const FVector& From, const FVector& To, float Radius, const FGloamHit& Hit)
{
	using namespace GloamDebrisLocal;
	if (!bFloor) { return; }
	const float Push = FMath::Max(Hit.PushSpeed, 0.f);
	BlowFrame = GFrameCounter;
	BlowStrength = FMath::Clamp(0.7f + Push / 420.f + (Hit.bCrit ? 0.2f : 0.f), 0.7f, 2.2f);
	if (!Hit.bStatus) { BlowStrength = 0.6f; return; }           // pools and other ticks stir nothing
	Stir(From, To, Radius, BlowStrength);

	const FVector A = OnFloor(From);
	const FVector B = OnFloor(To);
	int32 Left = 4 + 5 * LevelNow();
	for (int32 Index = 0; Index < Pieces.Num() && Left > 0; ++Index)
	{
		if (Pieces[Index].State != EPiece::Lying) { continue; }
		const FVector At = OnFloor(Pieces[Index].Middle);
		const FVector Near = FMath::ClosestPointOnSegment(At, A, B);
		if (FVector::DistSquared(At, Near) > FMath::Square(Radius)) { continue; }
		const FVector Way = (At - Near).GetSafeNormal(UE_SMALL_NUMBER, FMath::VRand().GetSafeNormal2D());
		Nudge(Index, Way * (130.0 * BlowStrength) + FVector(0.0, 0.0, FMath::FRandRange(90.0, 170.0) * BlowStrength));
		Bodies[Index]->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 300.f);
		--Left;
	}

	const bool bHeavy = (Radius >= 150.f && Push >= 240.f) || (Radius >= 200.f && Push >= 150.f) || (Hit.bStagger && Radius >= 140.f);
	if (bHeavy && FVector::DistSquared2D(From, To) < 1.0) { AddCrack(To, Radius); }
}

void UGloamDebris::AddCrack(const FVector& At, float Radius)
{
	using namespace GloamDebrisLocal;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!bFloor || CrackRest > 0.f || CracksSwitch.GetValueOnGameThread() == 0 || !IsValid(Carrier) || !Mode || !Mode->IsWalkable(At)) { return; }
	const EGloamSurface Ground = Mode->SurfaceAt(At);
	FLinearColor Pale;
	FLinearColor Deep;
	if (!CrackColours(Ground, Pale, Deep)) { return; }
	const int32 Level = LevelNow();
	const FVector Spot = OnFloor(At);
	// One mark is enough for a place that is struck again and again; it only stays longer.
	for (FCrackMark& Old : Cracks)
	{
		if (Old.Age >= 0.f && FVector::DistSquared(Old.At, Spot) < FMath::Square(110.0)) { Old.Age = FMath::Min(Old.Age, 0.3f); CrackRest = 0.3f; return; }
	}
	CrackRest = 0.4f;
	++Cracked;
	const float Half = FMath::Clamp(Radius * 0.95f, 130.f, 330.f);

	if (CrackSkin)
	{
		int32 Index = Cracks.IndexOfByPredicate([](const FCrackMark& Mark) { return Mark.Age < 0.f; });
		if (Index == INDEX_NONE && Cracks.Num() < CracksMost[Level])
		{
			UDecalComponent* Mark = NewObject<UDecalComponent>(Carrier);
			Mark->SetMobility(EComponentMobility::Movable);
			Mark->RegisterComponent();
			Mark->SetDecalMaterial(CrackSkin);
			Marks.Add(Mark);
			MarkSkins.Add(Mark->CreateDynamicMaterialInstance());
			Index = Cracks.AddDefaulted();
		}
		if (Index == INDEX_NONE)
		{
			Index = 0;
			for (int32 Other = 1; Other < Cracks.Num(); ++Other) { if (Cracks[Other].Age / Cracks[Other].Life > Cracks[Index].Age / Cracks[Index].Life) { Index = Other; } }
		}
		UDecalComponent* Mark = Marks[Index];
		UMaterialInstanceDynamic* Skin = MarkSkins[Index];
		if (IsValid(Mark) && Skin)
		{
			Cracks[Index].Age = 0.f;
			Cracks[Index].Life = CrackSeconds[Level] * FMath::FRandRange(0.85f, 1.2f);
			Cracks[Index].At = Spot;
			Skin->SetScalarParameterValue(TEXT("Which"), static_cast<float>(FMath::RandRange(0, 3)));
			Skin->SetScalarParameterValue(TEXT("Grow"), 0.15f);
			Skin->SetScalarParameterValue(TEXT("Fade"), 1.f);
			Skin->SetVectorParameterValue(TEXT("Pale"), Pale);
			Skin->SetVectorParameterValue(TEXT("Deep"), Deep);
			Mark->DecalSize = FVector(14.0, Half, Half);            // flat, so that it does not climb up whoever stands there
			Mark->SetFadeScreenSize(0.f);
			Mark->SetWorldLocationAndRotation(Spot, FRotator(-90.0, FMath::FRandRange(0.0, 360.0), 0.0));
			Mark->SetVisibility(true);
			Mark->MarkRenderStateDirty();
		}
	}

	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		const EGloamMote Flecks = Ground == EGloamSurface::Wood ? EGloamMote::Splinter : (Ground == EGloamSurface::Ice ? EGloamMote::Frost : EGloamMote::Chip);
		for (int32 Arm = 0; Arm < 5; ++Arm)
		{
			const FVector Way = FRotator(0.0, 72.0 * Arm + FMath::FRandRange(-20.0, 20.0), 0.0).Vector();
			Fx->Motes(EGloamMote::Dust, Spot + Way * (Half * 0.35) + FVector(0.0, 0.0, 6.0), Way + FVector(0.0, 0.0, 0.35), 3, 150.f, 0.4f, 1.3f);
		}
		Fx->Motes(Flecks, Spot + FVector(0.0, 0.0, 8.0), FVector::UpVector, 8 + 5 * Level, 340.f, 0.7f, 1.1f);
		Fx->Footstep(Spot, Ground, 1.f);
	}
	if (Ground != EGloamSurface::Stone) { return; }
	const TArray<TObjectPtr<UStaticMesh>>* Slabs = Loaded(SlabKey);
	const int32 Count = Slabs ? FMath::Min(SlabsOfOne[Level], Slabs->Num()) : 0;
	for (int32 Number = 0; Number < Count; ++Number)
	{
		UStaticMesh* Mesh = (*Slabs)[Slabs->Num() - 1 - Number];       // the small ones first
		const int32 Index = Mesh ? TakePiece() : INDEX_NONE;
		if (Index == INDEX_NONE) { break; }
		const FRotator Turn(FMath::FRandRange(-14.0, 14.0), 360.0 * Number / Count + FMath::FRandRange(-30.0, 30.0), FMath::FRandRange(-14.0, 14.0));
		const FVector Way = FRotator(0.0, Turn.Yaw, 0.0).Vector();
		Launch(Index, Mesh, FTransform(Turn, Spot + Way * (Half * FMath::FRandRange(0.28, 0.55)) + FVector(0.0, 0.0, 16.0), FVector(FMath::FRandRange(0.6, 0.95))),
			Way * FMath::FRandRange(60.0, 150.0) + FVector(0.0, 0.0, FMath::FRandRange(130.0, 230.0)), FMath::VRand() * 240.f, EGloamSurface::Stone);
	}
}

void UGloamDebris::TickCracks(float DeltaTime)
{
	for (int32 Index = 0; Index < Cracks.Num(); ++Index)
	{
		FCrackMark& Mark = Cracks[Index];
		if (Mark.Age < 0.f) { continue; }
		const float Before = Mark.Age;
		Mark.Age += DeltaTime;
		UMaterialInstanceDynamic* Skin = MarkSkins[Index];
		if (Before < 0.3f && Skin) { Skin->SetScalarParameterValue(TEXT("Grow"), 1.f - FMath::Cube(1.f - FMath::Clamp(0.15f + Mark.Age / 0.24f, 0.f, 1.f))); }
		const float Left = Mark.Life - Mark.Age;
		if (Left < 3.f && Skin) { Skin->SetScalarParameterValue(TEXT("Fade"), FMath::Clamp(Left / 3.f, 0.f, 1.f)); }
		if (Left <= 0.f)
		{
			Mark.Age = -1.f;
			if (IsValid(Marks[Index])) { Marks[Index]->SetVisibility(false); }
		}
	}
}

// ---------------------------------------------------------------- The fallen

void UGloamDebris::AddFallen(AGloamFoe* Who, const FVector& Way)
{
	using namespace GloamDebrisLocal;
	const FVector Flat = OnFloor(Way);
	const double Hard = Flat.Size();
	if (!bFloor || !IsValid(Who) || ToppleSwitch.GetValueOnGameThread() == 0 || Hard < 60.0 || Who->IsBoss() || Fallen.Num() >= 24) { return; }
	const float Wide = Who->GetSimpleCollisionRadius();
	const float Light = FMath::Clamp(42.f / FMath::Max(Wide, 20.f), 0.5f, 1.2f) * (Who->IsElite() ? 0.8f : 1.f);
	FFallen& One = Fallen.AddDefaulted_GetRef();
	One.Who = Who;
	One.Speed = Flat / Hard * FMath::Min(Hard * 1.15 * Light, 680.0);
	One.HopSpeed = Hard > 330.0 && Light > 0.85f ? 60.f + static_cast<float>(Hard) * 0.22f : 0.f;

	// Struck from the front it goes over backwards, struck from behind it goes on its face. It turns the little that is missing.
	const FVector Dir = Flat / Hard;
	const bool bBackwards = (Who->GetActorForwardVector() | Dir) < 0.0;
	One.Yaw = static_cast<float>((bBackwards ? -Dir : Dir).Rotation().Yaw);
	UGloamBody* Figure = Who->FindComponentByClass<UGloamBody>();
	const UGloamBodyAnim* Anim = Figure ? ::Cast<UGloamBodyAnim>(Figure->GetAnimInstance()) : nullptr;
	if (!Anim) { return; }
	const FGloamBodyLayer* Shown = nullptr;
	for (const FGloamBodyLayer& Layer : Anim->GetDrive().Layers) { if (Layer.Act == EGloamAct::Fall && !Layer.bLeaving && Layer.Clip) { Shown = &Layer; } }
	if (!Shown) { return; }
	// Two clips take turns, so asking once more gives the other one. Any other clip is left alone.
	const FString Clip = Shown->Clip->GetName();
	const float Seconds = Shown->Seconds;
	const float Strike = Shown->Strike;
	if (Clip.Contains(bBackwards ? TEXT("FallFront") : TEXT("FallBack"))) { Figure->Act(EGloamAct::Fall, Seconds, Strike); }
}

void UGloamDebris::TickFallen(float DeltaTime, AGloamGameMode& Mode)
{
	using namespace GloamDebrisLocal;
	constexpr double Slow = 780.0;              // cm/s lost in a second on the floor
	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 Index = Fallen.Num() - 1; Index >= 0; --Index)
	{
		// A copy: what it smashes may let others fall, and the list grows.
		FFallen One = Fallen[Index];
		AGloamFoe* Who = One.Who.Get();
		if (!Who || One.Age > 1.6f) { Fallen.RemoveAtSwap(Index); continue; }
		One.Age += DeltaTime;
		const FVector Here = Who->GetActorLocation();
		const double Base = Here.Z - One.Hop;
		if (One.HopSpeed > 0.f || One.Hop > 0.f)
		{
			One.HopSpeed -= 980.f * DeltaTime;
			One.Hop = FMath::Max(0.f, One.Hop + One.HopSpeed * DeltaTime);
			if (One.Hop <= 0.f)
			{
				One.HopSpeed = 0.f;
				if (Fx) { Fx->Motes(EGloamMote::Dust, FVector(Here.X, Here.Y, 6.0), One.Speed.GetSafeNormal() + FVector(0.0, 0.0, 0.4), 6, 120.f, 0.8f, 1.2f); }
			}
		}
		const double Fast = One.Speed.Size();
		const double Next = One.Hop > 0.f ? Fast : FMath::Max(0.0, Fast - Slow * DeltaTime);
		const FVector Dir = Fast > 1.0 ? One.Speed / Fast : FVector::ZeroVector;
		const double Step = Next * DeltaTime;
		FVector There = Here;
		One.Speed = Dir * Next;
		if (Step > 0.05)
		{
			const FVector Got = Mode.ClampToFloor(Here, Here + Dir * Step);
			if (((Got - Here) | Dir) < Step * 0.3)
			{
				// Against a wall, or at the edge of the deep: it stops there.
				if (Next > 220.0 && Fx)
				{
					Fx->Motes(EGloamMote::Dust, Here + Dir * 40.0, FVector::UpVector - Dir * 0.6, 10, 170.f, 0.8f, 1.4f);
					Fx->Footstep(Here, EGloamSurface::Stone, 1.f);
				}
				One.Speed = Dir * -FMath::Min(Next * 0.15, 60.0);
			}
			else { There = FVector(Got.X, Got.Y, Here.Z); }
		}
		There.Z = Base + One.Hop;
		const FRotator Turn = FMath::RInterpTo(Who->GetActorRotation(), FRotator(0.0, One.Yaw, 0.0), DeltaTime, 13.f);
		Who->SetActorLocationAndRotation(There, Turn, false, nullptr, ETeleportType::TeleportPhysics);
		One.Trail -= DeltaTime;
		if (Fx && One.Trail <= 0.f && Next > 170.0 && One.Hop <= 0.f)
		{
			One.Trail = 0.06f;
			Fx->Motes(EGloamMote::Dust, FVector(There.X, There.Y, 5.0), FVector::UpVector - Dir * 0.5, 2, 60.f, 0.8f, 0.9f);
		}
		One.Smash -= DeltaTime;
		const bool bSmash = Next > 250.0 && One.Smash <= 0.f;
		if (bSmash) { One.Smash = 0.08f; }
		const bool bDone = Next < 8.0 && One.Hop <= 0.f && One.Age > 0.35f;
		if (bDone) { Fallen.RemoveAtSwap(Index); } else { Fallen[Index] = One; }
		// It takes crates and urns along. Nobody is named as the cause, as with hazards, so it opens no secret.
		if (bSmash)
		{
			BlowFrame = GFrameCounter;
			BlowStrength = 1.1f;
			Mode.SmashCircle(OnFloor(There), Who->GetSimpleCollisionRadius() + 8.f, nullptr);
			if (!bFloor || Fallen.Num() == 0) { return; }
			Index = FMath::Min(Index, Fallen.Num());
		}
	}
}

// ---------------------------------------------------------------- Things that give way

void UGloamDebris::AddSheet(UInstancedStaticMeshComponent* Sheet, FName Mesh)
{
	const GloamDebrisLocal::FGiving* Row = GloamDebrisLocal::GivingFor(Mesh);
	if (!Row || !IsValid(Sheet)) { return; }
	for (int32 Index = 0; Index < Sheet->GetInstanceCount(); ++Index)
	{
		FTransform Where;
		if (!Sheet->GetInstanceTransform(Index, Where, true)) { continue; }
		FSway& One = Swaying.AddDefaulted_GetRef();
		One.Sheet = Sheet;
		One.Index = Index;
		One.Rest = Where.GetRotation();
		One.At = Where.GetTranslation();
		One.Long = Row->Long * static_cast<float>(Where.GetScale3D().Z);
		One.Most = Row->Most;
		One.Stiff = Row->Stiff;
	}
}

void UGloamDebris::AddPart(UStaticMeshComponent* Body)
{
	if (!IsValid(Body) || GloamDebrisLocal::SwingSwitch.GetValueOnGameThread() == 0) { return; }
	FSway& One = Swaying.AddDefaulted_GetRef();
	One.Part = Body;
	One.Rest = Body->GetComponentQuat();
	One.At = Body->GetComponentLocation();
	One.Long = 160.f;
	One.Most = 0.22f;
	One.Stiff = 7.f;                            // heavy, so it swings slowly
}

void UGloamDebris::GatherBodies(const AGloamWizard* Hero, const AGloamGameMode& Mode)
{
	Movers.Reset();
	if (!Hero) { return; }
	const FVector Here = Hero->GetActorLocation();
	Movers.Add({ Here, Hero->GetVelocity(), 34.f });
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBuried()) { continue; }
		if (FVector::DistSquared2D(Foe->GetActorLocation(), Here) > FMath::Square(1600.0)) { continue; }
		Movers.Add({ Foe->GetActorLocation(), Foe->GetVelocity(), Foe->GetSimpleCollisionRadius() });
		if (Movers.Num() >= 24) { break; }
	}
}

void UGloamDebris::Stir(const FVector& From, const FVector& To, float Radius, float Strength)
{
	using namespace GloamDebrisLocal;
	const FVector A = OnFloor(From);
	const FVector B = OnFloor(To);
	bool bHeard = false;
	FVector Where = FVector::ZeroVector;
	for (FSway& One : Swaying)
	{
		const FVector At = OnFloor(One.At);
		const FVector Near = FMath::ClosestPointOnSegment(At, A, B);
		const double Far = FVector::Dist(At, Near);
		const double Reach = Radius + 130.0;
		if (Far > Reach) { continue; }
		const FVector Way = (At - Near).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		One.Speed += FVector2D(Way.X, Way.Y) * (Strength * One.Most * 4.5 * (1.0 - 0.6 * Far / Reach));
		One.bAwake = true;
	}
	for (FRope& Rope : Ropes)
	{
		const FVector At = OnFloor(Rope.At[0]);
		const FVector Near = FMath::ClosestPointOnSegment(At, A, B);
		if (FVector::DistSquared(At, Near) > FMath::Square(Radius + 90.0)) { continue; }
		const FVector Way = (At - Near).GetSafeNormal(UE_SMALL_NUMBER, Rope.Out);
		for (int32 Knot = 1; Knot <= Rope.Links; ++Knot) { Rope.Was[Knot] -= (Way + Rope.Out * 0.3) * (4.2 * Strength * Knot / Rope.Links); }
		Rope.bAwake = true;
		Rope.Still = 0.f;
		bHeard = true;
		Where = Rope.At[Rope.Links];
	}
	if (bHeard && CreakRest <= 0.f)
	{
		CreakRest = 0.25f;
		const bool bSoft = Biome == EGloamBiome::KelpGardens || Biome == EGloamBiome::InkArchive || Biome == EGloamBiome::Town || Biome == EGloamBiome::Maw || Biome == EGloamBiome::Rootwell;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Footstep(Where, bSoft ? EGloamSurface::Kelp : EGloamSurface::Metal, 0.3f); }
	}
}

void UGloamDebris::TickSways(float DeltaTime, const AGloamWizard* Hero)
{
	using namespace GloamDebrisLocal;
	if (!Hero) { return; }
	const int32 Level = LevelNow();
	const FVector Here = Hero->GetActorLocation();
	const bool bWind = Level > GloamQuality::Small;
	for (int32 Index = Swaying.Num() - 1; Index >= 0; --Index)
	{
		FSway& One = Swaying[Index];
		UInstancedStaticMeshComponent* Sheet = One.Sheet.Get();
		UStaticMeshComponent* Part = One.Part.Get();
		if (!Sheet && !Part) { Swaying.RemoveAtSwap(Index); continue; }
		if (Part)
		{
			// A chandelier that comes down is no longer ours.
			if (!Part->IsVisible() || Part->GetComponentLocation().Z < One.At.Z - 25.0)
			{
				const USceneComponent* Seat = Part->GetAttachParent();
				if (Seat) { Part->SetRelativeRotation(FQuat::Identity); }
				Swaying.RemoveAtSwap(Index);
				continue;
			}
		}
		const double Far = FVector::DistSquared2D(One.At, Here);
		if (Far > FMath::Square(double(RopeReach[Level])) && !One.bAwake) { continue; }

		FVector2D Pull = One.Tip * -One.Stiff - One.Speed * (One.Long < 0.f ? 2.6 : 0.7);
		const double Reach = One.Long < 0.f ? 85.0 : 65.0;
		for (const FMover& Mover : Movers)
		{
			const FVector2D Off(One.At.X - Mover.At.X, One.At.Y - Mover.At.Y);
			const double Gap = Off.Size();
			const double Room = Reach + Mover.Radius;
			if (Gap >= Room) { continue; }
			// It leans away from whoever pushes past, and is dragged along a little.
			const FVector2D Drag(Mover.Speed.X * 0.004, Mover.Speed.Y * 0.004);
			Pull += (Off / FMath::Max(Gap, 1.0) * 1.2 + Drag) * (One.Most * One.Stiff * (1.0 - Gap / Room));
			One.bAwake = true;
		}
		if (bWind && Far < FMath::Square(double(WindReach[Level])))
		{
			const double Phase = One.At.X * 0.011 + One.At.Y * 0.017;
			Pull += FVector2D(FMath::Sin(Clock * 0.83 + Phase), FMath::Cos(Clock * 0.67 + Phase * 1.3)) * (One.Most * One.Stiff * 0.11);
			One.bAwake = true;
		}
		if (!One.bAwake) { continue; }
		One.Speed += Pull * DeltaTime;
		One.Tip += One.Speed * DeltaTime;
		const double Size = One.Tip.Size();
		if (Size > One.Most) { One.Tip *= One.Most / Size; One.Speed *= 0.6; }
		if (Size < 0.0015 && One.Speed.SizeSquared() < 0.00004 && !(bWind && Far < FMath::Square(double(WindReach[Level])))) { One.Tip = FVector2D::ZeroVector; One.Speed = FVector2D::ZeroVector; One.bAwake = false; }

		const FQuat Lean = One.Long < 0.f
			? FQuat::FindBetweenNormals(FVector::UpVector, FVector(One.Tip.X, One.Tip.Y, 1.0).GetSafeNormal())
			: FQuat::FindBetweenNormals(Down, FVector(One.Tip.X, One.Tip.Y, -1.0).GetSafeNormal());
		if (Part)
		{
			Part->SetWorldRotation(Lean * One.Rest);
			continue;
		}
		// Only the turn is ours: the floor builder lowers tall things that hide the hero.
		FTransform Now;
		if (!Sheet->GetInstanceTransform(One.Index, Now, true) || Now.GetScale3D().IsNearlyZero()) { continue; }
		Now.SetRotation(Lean * One.Rest);
		Sheet->UpdateInstanceTransform(One.Index, Now, true, false, false);
	}
}

// ---------------------------------------------------------------- Ropes

int32 UGloamDebris::SheetFor(const TCHAR* Name)
{
	using namespace GloamDebrisLocal;
	const FName Wanted(Name);
	const int32 Known = SheetNames.IndexOfByKey(Wanted);
	if (Known != INDEX_NONE) { return Known; }
	const TArray<TObjectPtr<UStaticMesh>>* Meshes = Loaded(HangKey);
	const TObjectPtr<UStaticMesh>* Mesh = Meshes ? Meshes->FindByPredicate([Wanted](const TObjectPtr<UStaticMesh>& One) { return One && One->GetFName() == Wanted; }) : nullptr;
	if (!Mesh) { return INDEX_NONE; }
	UInstancedStaticMeshComponent* Sheet = NewObject<UInstancedStaticMeshComponent>(Carrier);
	Sheet->SetMobility(EComponentMobility::Movable);
	Sheet->SetStaticMesh(*Mesh);
	Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sheet->SetGenerateOverlapEvents(false);
	Sheet->SetCanEverAffectNavigation(false);
	Sheet->SetReceivesDecals(false);
	Sheet->SetCastShadow(LevelNow() > GloamQuality::Small);
	Sheet->RegisterComponent();
	Sheets.Add(Sheet);
	SheetNames.Add(Wanted);
	return Sheets.Num() - 1;
}

void UGloamDebris::AddRope(int32 Row, const FVector& Hook, const FVector& Out, FRandomStream& Dice)
{
	using namespace GloamDebrisLocal;
	const FHang& Hang = Hangs[Row];
	FRope Rope;
	Rope.Links = FMath::Min(Dice.RandRange(Hang.Least, Hang.Most), Knots - 1);
	Rope.Out = Out;
	Rope.Heavy = Hang.Heavy;
	Rope.Air = Hang.Air;
	Rope.bLamp = Hang.bLamp;
	Rope.Phase = Dice.FRandRange(0.f, 40.f);
	for (int32 Knot = 0; Knot < Knots; ++Knot) { Rope.At[Knot] = Rope.Was[Knot] = Hook - FVector(0.0, 0.0, LinkLong * Knot); }
	const int32 Bracket = SheetFor(TEXT("SM_Hang_Bracket"));
	for (int32 Link = 0; Link < Rope.Links; ++Link)
	{
		const TCHAR* Name = Link == Rope.Links - 1 ? Hang.End : (Link == 1 && Hang.Sign ? Hang.Sign : Hang.Link);
		Rope.Kind[Link] = SheetFor(Name);
		if (Rope.Kind[Link] == INDEX_NONE) { return; }           // part of the art is missing: better nothing than a broken chain
	}
	for (int32 Link = 0; Link < Rope.Links; ++Link) { Rope.Slot[Link] = Sheets[Rope.Kind[Link]]->AddInstance(FTransform(Rope.At[Link]), true); }
	if (Bracket != INDEX_NONE) { Rope.Hook = Sheets[Bracket]->AddInstance(FTransform(Out.Rotation(), Hook - Out * HookOut + FVector(0.0, 0.0, 2.5)), true); }
	DrawRope(Rope);
	Ropes.Add(Rope);
}

void UGloamDebris::HangRopes(const AGloamGameMode& Mode)
{
	using namespace GloamDebrisLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	// A floor of islands has rails in place of walls.
	if (SwingSwitch.GetValueOnGameThread() == 0 || Info.IsMooring() || Info.Style == EGloamFloorStyle::Causeways) { return; }
	const AGloamFloorBuilder* Builder = nullptr;
	if (TActorIterator<AGloamFloorBuilder> It(GetWorld()); It) { Builder = *It; }
	if (!Builder) { return; }

	// The middle of straight pieces of the two walls that the camera sees from inside.
	struct FPlace { FVector Hook; FVector Out; };
	TArray<FPlace> Places;
	FRandomStream Dice(Info.Seed ^ 0x51DE);
	auto IsWall = [&Info](const FIntPoint& Cell, const FIntPoint& Way)
	{
		const FIntPoint Behind = Cell + Way;
		return Info.IsOpen(Cell) && !Info.IsOpen(Behind) && !(Info.InGrid(Behind) && Info.Cells[Info.ToIndex(Behind)] == EGloamCell::Blocked);
	};
	for (int32 Y = 0; Y < Info.Height; ++Y)
	{
		for (int32 X = 0; X < Info.Width; ++X)
		{
			const FIntPoint Cell(X, Y);
			if (!Info.IsOpen(Cell) || Info.Cells[Info.ToIndex(Cell)] != EGloamCell::Room) { continue; }
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const FIntPoint Way = Side == 0 ? FIntPoint(1, 0) : FIntPoint(0, 1);
				const FIntPoint Along(Way.Y, Way.X);
				if (!IsWall(Cell, Way) || !IsWall(Cell + Along, Way) || !IsWall(Cell - Along, Way)) { continue; }
				const FVector To(Way.X, Way.Y, 0.0);
				const FVector Beside(Along.X, Along.Y, 0.0);
				FPlace& Place = Places.AddDefaulted_GetRef();
				Place.Out = -To;
				Place.Hook = Info.CellToWorld(Cell) + To * (HalfCell - 1.0 - HookOut) + Beside * Dice.FRandRange(-110.f, 110.f) + FVector(0.0, 0.0, HookHigh);
			}
		}
	}
	for (int32 Index = Places.Num() - 1; Index > 0; --Index) { Places.Swap(Index, Dice.RandRange(0, Index)); }

	TArray<int32, TInlineAllocator<8>> Rows;
	HangsOf(Biome, Rows);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamHang), false);
	const int32 Most = RopesMost[LevelNow()];
	for (const FPlace& Place : Places)
	{
		if (Ropes.Num() >= Most) { break; }
		const FVector& Hook = Place.Hook;
		if (Ropes.ContainsByPredicate([&Hook](const FRope& Rope) { return FVector::DistSquared2D(Rope.At[0], Hook) < FMath::Square(560.0); })) { continue; }
		if (Builder->LampSpots().ContainsByPredicate([&Hook](const FVector& Lamp) { return FVector::DistSquared2D(Lamp, Hook) < FMath::Square(150.0); })) { continue; }
		bool bDoor = false;
		for (int32 Nook = 0; Nook < Builder->NumNooks() && !bDoor; ++Nook) { bDoor = FVector::DistSquared2D(Builder->NookWall(Nook), Hook) < FMath::Square(330.0); }
		if (bDoor) { continue; }
		// Not where a shelf or a pillar stands. The box stays clear of the wall and the floor.
		if (GetWorld()->OverlapBlockingTestByChannel(FVector(Hook.X, Hook.Y, 150.0), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeBox(FVector(34.0, 34.0, 90.0)), Params)) { continue; }
		AddRope(Rows[Dice.RandRange(0, Rows.Num() - 1)], Hook, Place.Out, Dice);
	}
}

void UGloamDebris::TickRopes(float DeltaTime, const AGloamWizard* Hero, const AGloamGameMode& Mode)
{
	using namespace GloamDebrisLocal;
	if (!Hero) { return; }
	const int32 Level = LevelNow();
	const FVector Here = Hero->GetActorLocation();
	RopeStep = FMath::Min(RopeStep + DeltaTime, 0.05f);
	int32 Steps = 0;
	while (RopeStep >= RopeBeat) { RopeStep -= static_cast<float>(RopeBeat); ++Steps; }
	const double Yaw = FMath::DegreesToRadians(double(GloamConst::CameraYaw));
	const FVector2D Toward(-FMath::Cos(Yaw), -FMath::Sin(Yaw));

	for (FRope& Rope : Ropes)
	{
		const double Far = FVector::DistSquared2D(Rope.At[0], Here);
		if (Far > FMath::Square(double(RopeReach[Level]))) { continue; }

		// The wall it hangs on sinks when it hides the hero, and it goes down with it.
		const FVector2D Face(-Rope.Out.X, -Rope.Out.Y);
		const FVector Wall = Rope.At[0] - Rope.Out * (HookOut + 21.0);
		const FVector2D Off(Wall.X - Here.X, Wall.Y - Here.Y);
		const double Closing = Toward | Face;
		const double Cross = FMath::Abs(Closing) > 0.1 ? (Off | Face) / Closing : -1.0;
		const double Beside = FMath::Abs((Off - Toward * Cross) ^ Face);
		const float Goal = Cross > 0.0 && Cross < 420.0 && Beside < HalfCell + 130.0
			? static_cast<float>(FMath::Max(0.0, GloamConst::WallHeight - FMath::Max(55.0, (Cross - 60.0) * ViewSlope))) : 0.f;
		const float Before = Rope.Sunk;
		if (!FMath::IsNearlyEqual(Rope.Sunk, Goal, 0.5f)) { Rope.Sunk = FMath::FInterpConstantTo(Rope.Sunk, Goal, DeltaTime, Goal > Rope.Sunk ? 1500.f : 700.f); }
		if (Rope.Sunk != Before && Rope.Hook != INDEX_NONE)
		{
			const int32 Bracket = SheetNames.IndexOfByKey(FName(TEXT("SM_Hang_Bracket")));
			if (Bracket != INDEX_NONE) { Sheets[Bracket]->UpdateInstanceTransform(Rope.Hook, FTransform(Rope.Out.Rotation(), Rope.At[0] - Rope.Out * HookOut + FVector(0.0, 0.0, 2.5 - Rope.Sunk)), true, false, false); }
		}

		const bool bWind = Far < FMath::Square(double(WindReach[Level]));
		if (bWind) { Rope.bAwake = true; }
		for (const FMover& Mover : Movers)
		{
			if (!Rope.bAwake && FVector::DistSquared2D(Mover.At, Rope.At[0]) < FMath::Square(120.0)) { Rope.bAwake = true; Rope.Still = 0.f; }
		}
		if (!Rope.bAwake)
		{
			if (Rope.Sunk != Before) { DrawRope(Rope); }
			continue;
		}

		const FVector Along(-Rope.Out.Y, Rope.Out.X, 0.0);
		double Moved = 0.0;
		for (int32 Beat = 0; Beat < Steps; ++Beat)
		{
			const double Time = Clock + Beat * RopeBeat + Rope.Phase;
			FVector Pull(0.0, 0.0, -980.0);
			if (bWind) { Pull += (Rope.Out * (FMath::Sin(Time * 0.9) * 0.6 + FMath::Sin(Time * 2.3) * 0.3) + Along * (FMath::Sin(Time * 0.7 + 1.9) * 0.5)) * (95.0 * Rope.Air); }
			for (int32 Knot = 1; Knot <= Rope.Links; ++Knot)
			{
				const FVector Go = ((Rope.At[Knot] - Rope.Was[Knot]) * 0.986).GetClampedToMaxSize(14.0);
				Rope.Was[Knot] = Rope.At[Knot];
				Rope.At[Knot] += Go + Pull * (RopeBeat * RopeBeat);
				for (const FMover& Mover : Movers)
				{
					if (Rope.At[Knot].Z - Rope.Sunk > Mover.At.Z + 100.0) { continue; }
					FVector Gap = OnFloor(Rope.At[Knot] - Mover.At);
					const double Room = Mover.Radius + 12.0;
					const double Dist = Gap.Size();
					if (Dist >= Room) { continue; }
					Gap = Dist > 1.0 ? Gap / Dist : Rope.Out;
					Rope.At[Knot] += Gap * FMath::Min(Room - Dist, 6.0);
				}
				// It does not go into the wall behind it.
				const double Into = ((Rope.At[Knot] - Rope.At[0]) | Rope.Out) + HookOut - 9.0;
				if (Into < 0.0) { Rope.At[Knot] -= Rope.Out * Into; }
			}
			for (int32 Pass = 0; Pass < 7; ++Pass)
			{
				for (int32 Knot = 0; Knot < Rope.Links; ++Knot)
				{
					const FVector Gap = Rope.At[Knot + 1] - Rope.At[Knot];
					const double Dist = FMath::Max(Gap.Size(), 0.01);
					const FVector Fix = Gap * ((Dist - LinkLong) / Dist);
					const double Upper = Knot == 0 ? 0.0 : 1.0;
					const double Lower = Knot + 1 == Rope.Links ? 1.0 / Rope.Heavy : 1.0;
					Rope.At[Knot] += Fix * (Upper / (Upper + Lower));
					Rope.At[Knot + 1] -= Fix * (Lower / (Upper + Lower));
				}
			}
			for (int32 Knot = 1; Knot <= Rope.Links; ++Knot) { Moved = FMath::Max(Moved, FVector::DistSquared(Rope.At[Knot], Rope.Was[Knot])); }
		}
		if (Steps > 0) { Rope.Still = Moved < 0.0025 ? Rope.Still + DeltaTime : 0.f; }
		if (!bWind && Rope.Still > 0.8f) { Rope.bAwake = false; }
		if (Steps > 0 || Rope.Sunk != Before) { DrawRope(Rope); }
	}
}

void UGloamDebris::DrawRope(const FRope& Rope)
{
	using namespace GloamDebrisLocal;
	const FQuat Facing = Rope.Out.ToOrientationQuat();
	for (int32 Link = 0; Link < Rope.Links; ++Link)
	{
		const FVector Dir = (Rope.At[Link + 1] - Rope.At[Link]).GetSafeNormal(UE_SMALL_NUMBER, Down);
		const FTransform Where(FQuat::FindBetweenNormals(Down, Dir) * Facing, Rope.At[Link] - FVector(0.0, 0.0, Rope.Sunk));
		if (Sheets.IsValidIndex(Rope.Kind[Link]) && IsValid(Sheets[Rope.Kind[Link]])) { Sheets[Rope.Kind[Link]]->UpdateInstanceTransform(Rope.Slot[Link], Where, true, false, false); }
	}
}

void UGloamDebris::TickLamps(const AGloamWizard* Hero)
{
	using namespace GloamDebrisLocal;
	const int32 Most = Hero ? LampsMost[LevelNow()] : 0;
	if (Most == 0 && Lamps.Num() == 0) { return; }
	constexpr double Reach = 1500.0;
	struct FNear { double Far; int32 Rope; };
	TArray<FNear, TInlineAllocator<32>> Near;
	for (int32 Index = 0; Index < Ropes.Num() && Most > 0; ++Index)
	{
		const double Far = FVector::Dist2D(Ropes[Index].At[0], Hero->GetActorLocation());
		if (Ropes[Index].bLamp && Far < Reach) { Near.Add({ Far, Index }); }
	}
	Near.Sort([](const FNear& A, const FNear& B) { return A.Far < B.Far; });
	while (Lamps.Num() < FMath::Min(Most, Near.Num()))
	{
		UPointLightComponent* Lamp = NewObject<UPointLightComponent>(Carrier);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetLightColor(FLinearColor(1.f, 0.60f, 0.26f));
		Lamp->SetAttenuationRadius(420.f);
		Lamp->SetSourceRadius(6.f);
		Lamp->SetCastShadows(false);
		Lamp->SetVolumetricScatteringIntensity(0.5f);
		Lamp->RegisterComponent();
		Lamps.Add(Lamp);
	}
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		UPointLightComponent* Lamp = Lamps[Index];
		if (!IsValid(Lamp)) { continue; }
		const bool bOn = Index < FMath::Min(Most, Near.Num());
		if (Lamp->IsVisible() != bOn) { Lamp->SetVisibility(bOn); }
		if (!bOn) { continue; }
		// When there are more lamps than lights, the last light is dark at the moment it changes over.
		const double End = Near.Num() > Most ? Near[Most].Far : Reach;
		const FRope& Rope = Ropes[Near[Index].Rope];
		const FVector Dir = (Rope.At[Rope.Links] - Rope.At[Rope.Links - 1]).GetSafeNormal(UE_SMALL_NUMBER, Down);
		Lamp->SetWorldLocation(Rope.At[Rope.Links - 1] + Dir * 38.0 - FVector(0.0, 0.0, Rope.Sunk));
		Lamp->SetIntensity(static_cast<float>(9.0 * FMath::Clamp((End - Near[Index].Far) / 250.0, 0.0, 1.0)));
	}
}

// ---------------------------------------------------------------- For the console and the tours

void UGloamDebris::TryAll(const FVector& At, float Strength)
{
	int32 Number = 0;
	for (const TPair<FName, FGloamShardSet>& Entry : Sets)
	{
		if (Entry.Key == GloamDebrisLocal::HangKey || Entry.Key == GloamDebrisLocal::SlabKey) { continue; }
		const FVector Way = FRotator(0.0, 47.0 * Number, 0.0).Vector();
		Order(Entry.Key, FTransform(FRotator(0.0, 31.0 * Number, 0.0), GloamDebrisLocal::OnFloor(At) + Way * (180.0 + 40.0 * (Number % 3))), Way, Strength);
		++Number;
	}
}

FString UGloamDebris::Report() const
{
	int32 Moving = 0;
	for (const FPiece& Piece : Pieces) { Moving += Piece.State == EPiece::Flying ? 1 : 0; }
	int32 Awake = 0;
	for (const FRope& Rope : Ropes) { Awake += Rope.bAwake ? 1 : 0; }
	FString Missing;
	for (const FName& Name : Absent) { Missing += Name.ToString() + TEXT(" "); }
	return FString::Printf(TEXT("debris: level %d, %d sets loaded, %d still loading, missing: %s| broken %d, pieces %d of %d (%d moving) | ropes %d (%d awake), giving things %d | cracks %d, crack material %s | fallen on their way %d"),
		GloamDebrisLocal::LevelNow(), Sets.Num(), LoadPaths.Num(), Missing.IsEmpty() ? TEXT("none ") : *Missing, Broken, CountLive(), Pieces.Num(), Moving, Ropes.Num(), Awake, Swaying.Num(),
		Cracked, CrackSkin ? TEXT("there") : TEXT("missing"), Fallen.Num());
}

#if !UE_BUILD_SHIPPING
namespace GloamDebrisLocal
{
	float NumberOr(const TArray<FString>& Args, float Else) { return Args.Num() > 0 ? FCString::Atof(*Args[0]) : Else; }

	void TryBreakCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamDebris* Debris = UGloamDebris::Get(World);
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		if (Debris && Hero) { Debris->TryAll(Hero->GetActorLocation(), NumberOr(Args, 1.f)); }
	}
	void TryCrackCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamDebris* Debris = UGloamDebris::Get(World);
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		if (Debris && Hero) { Debris->AddCrack(Hero->GetActorLocation() + Hero->GetActorForwardVector() * 230.0, NumberOr(Args, 220.f)); }
	}
	void TrySwingCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Hero) { return; }
		FGloamHit Hit;
		Hit.PushSpeed = 60.f;
		GloamDebris::BlowLanded(World, Hero->GetActorLocation(), Hero->GetActorLocation(), NumberOr(Args, 900.f), Hit);
	}
	void DebrisReportCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (const UGloamDebris* Debris = UGloamDebris::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Debris->Report()); }
	}

	FAutoConsoleCommandWithWorldAndArgs TryBreakConsole(TEXT("Gloam.Debris.Break"), TEXT("Breaks one of each thing this floor has pieces for, round the hero: Gloam.Debris.Break [strength 0.4..2.6]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TryBreakCommand));
	FAutoConsoleCommandWithWorldAndArgs TryCrackConsole(TEXT("Gloam.Debris.Crack"), TEXT("Cracks the floor before the hero: Gloam.Debris.Crack [radius]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TryCrackCommand));
	FAutoConsoleCommandWithWorldAndArgs TrySwingConsole(TEXT("Gloam.Debris.Stir"), TEXT("Sets swinging what hangs near the hero: Gloam.Debris.Stir [radius]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TrySwingCommand));
	FAutoConsoleCommandWithWorldAndArgs DebrisReportConsole(TEXT("Gloam.Debris.Report"), TEXT("Logs pieces, ropes and cracks, and what art is missing"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DebrisReportCommand));
}
#endif
