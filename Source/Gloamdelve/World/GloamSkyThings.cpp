#include "World/GloamSkyThings.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamFloorBuilder.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamQuality.h"
#include "World/GloamAir.h"
#include "World/GloamFloorState.h"
#include "World/GloamGroundSkin.h"
#include "World/GloamLayout.h"
#include "World/GloamSky.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace GloamSkyThingsLocal
{
	constexpr double CubeSize = 420.0;              // the cube is 100 cm wide: large enough to be culled nowhere
	constexpr float SeaTile = 1600.f;
	constexpr float SeaFar = 3200.f;                // beyond the last open cell. The camera sees 13 m to its corners
	constexpr float SeaFarLevels = 1900.f;          // another level begins 40 m on
	constexpr int32 RainCount[GloamQuality::Levels] = { 420, 800, 1400 };
	constexpr int32 SnowCount[GloamQuality::Levels] = { 380, 700, 1200 };
	constexpr int32 StreakCount[GloamQuality::Levels] = { 130, 240, 420 };
	constexpr int32 DriftCount[GloamQuality::Levels] = { 700, 1300, 2200 };
	constexpr float StepLength = 58.f;
	constexpr float SightOfPrints = 2600.f;
	constexpr float FlashSeconds = 0.34f;

	const FLinearColor SnowWhite(0.80f, 0.86f, 0.94f);
	const FLinearColor SnowLying(0.60f, 0.67f, 0.76f);          // darker than what falls, or the sun burns its grain away
	const FLinearColor PrintBlue(0.22f, 0.29f, 0.40f);

	FLinearColor AsVector(const FVector& From, float W = 0.f) { return FLinearColor(static_cast<float>(From.X), static_cast<float>(From.Y), static_cast<float>(From.Z), W); }

	// What walks on nothing leaves nothing in the snow, and does not fall either.
	bool Flies(EGloamFoeKind Kind) { return Kind == EGloamFoeKind::CinderMoth || Kind == EGloamFoeKind::StarOwl || Kind == EGloamFoeKind::InkRay || Kind == EGloamFoeKind::BellJelly; }
}

void FGloamSkyHand::Fell(AGloamCreature& Who, AActor* Causer) { Who.Fall(Causer); }

AGloamSky::AGloamSky()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SquareMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Cube = CubeMesh.Object;
	Square = SquareMesh.Object;
}

AGloamSky* AGloamSky::Find(const UObject* WorldContext) { return GloamFindOne<AGloamSky>(WorldContext); }

AGloamSky* AGloamSky::Arrive(AGloamGameMode& InMode, bool bAtHarbour)
{
	UWorld* World = InMode.GetWorld();
	AGloamSky* Sky = World ? World->SpawnActor<AGloamSky>() : nullptr;
	if (!Sky) { return nullptr; }
	Sky->Mode = &InMode;
	Sky->bHarbour = bAtHarbour;
	Sky->Talls.Reserve(320);
	if (!bAtHarbour)
	{
		Sky->MakeSea();
		Sky->MakeGulls();
		Sky->Flash = Sky->MakeLight(nullptr, FVector::ZeroVector, FLinearColor(0.72f, 0.80f, 1.f), 0.f, 2400.f);
		if (Sky->Flash) { Sky->Flash->SetVisibility(false); }
	}
	return Sky;
}

// ---------------------------------------------------------------- Making it

void AGloamSky::Quieten(UPrimitiveComponent& Part) const
{
	Part.SetMobility(EComponentMobility::Movable);
	Part.SetupAttachment(Base);
	Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part.SetGenerateOverlapEvents(false);
	Part.SetCanEverAffectNavigation(false);
	Part.SetCastShadow(false);
	Part.bReceivesDecals = false;
	Part.bAffectDynamicIndirectLighting = false;
	Part.bAffectDistanceFieldLighting = false;
	Part.bVisibleInRayTracing = false;
}

UMaterialInstanceDynamic* AGloamSky::SkinOf(const TCHAR* Name)
{
	const FString Package = FString(TEXT("/Game/Fx/")) + Name;
	if (!FPackageName::DoesPackageExist(Package)) { return nullptr; }
	UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UMaterialInstanceDynamic* Skin = Master ? UMaterialInstanceDynamic::Create(Master, this) : nullptr;
	if (Skin) { Skins.Add(Skin); }
	return Skin;
}

UInstancedStaticMeshComponent* AGloamSky::MakeSet(UStaticMesh* Mesh, UMaterialInterface* Look)
{
	if (!Mesh) { return nullptr; }
	UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
	Quieten(*Set);
	Set->SetStaticMesh(Mesh);
	if (Look) { Set->SetMaterial(0, Look); }
	Set->RegisterComponent();
	Parts.Add(Set);
	return Set;
}

// What lies below: a dark bed, so that nobody looks into nothing, and water over it. The Star Vault hangs over nothing at all.
void AGloamSky::MakeSea()
{
	using namespace GloamSkyThingsLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Mode);
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (!Assets || !Square || Info.Style == EGloamFloorStyle::Causeways || Info.Width <= 0) { return; }       // the causeways have their own water
	const bool bLevels = !Layout.Levels.IsFlat();
	FIntPoint Low(0, 0);
	FIntPoint High(Info.Width - 1, Info.Height - 1);
	if (bLevels) { Low = Layout.Levels.Levels[0].Low; High = Layout.Levels.Levels[0].High; }
	const double Far = bLevels ? SeaFarLevels : SeaFar;
	const FVector A = Info.CellToWorld(Low);
	const FVector B = Info.CellToWorld(High);
	const FBox2D Box(FVector2D(A) - FVector2D(Far, Far), FVector2D(B) + FVector2D(Far, Far));
	Middle = FVector(Box.GetCenter(), 0.0);
	if (Info.Biome == EGloamBiome::StarVault) { return; }

	const FVector2D Size = Box.GetSize();
	if (UInstancedStaticMeshComponent* Bed = MakeSet(Square, Assets->Material(EGloamMat::Silt)))
	{
		if (UMaterialInstanceDynamic* Dark = UMaterialInstanceDynamic::Create(Bed->GetMaterial(0), this))
		{
			UGloamAssets::Paint(Dark, FLinearColor(0.030f, 0.045f, 0.050f), 0.f);
			Bed->SetMaterial(0, Dark);
		}
		Bed->AddInstance(FTransform(FQuat::Identity, FVector(Middle.X, Middle.Y, -GloamSkyRules::SeaDepth - 70.0), FVector(Size.X / 100.0, Size.Y / 100.0, 1.0)), true);
	}
	if (UInstancedStaticMeshComponent* Water = MakeSet(Square, Assets->Material(Info.Biome == EGloamBiome::InkArchive ? EGloamMat::Ink : EGloamMat::Water)))
	{
		const int32 Across = FMath::Clamp(FMath::CeilToInt32(Size.X / SeaTile), 1, 24);
		const int32 Along = FMath::Clamp(FMath::CeilToInt32(Size.Y / SeaTile), 1, 24);
		const FVector2D Tile(Size.X / Across, Size.Y / Along);
		TArray<FTransform> Where;
		Where.Reserve(Across * Along);
		for (int32 Index = 0; Index < Across * Along; ++Index)
		{
			const FVector At(Box.Min.X + (Index % Across + 0.5) * Tile.X, Box.Min.Y + (Index / Across + 0.5) * Tile.Y, -GloamSkyRules::SeaDepth);
			Where.Add(FTransform(FQuat::Identity, At, FVector(Tile.X / 100.0, Tile.Y / 100.0, 1.0)));
		}
		Water->SetTranslucentSortPriority(-21);             // under all other water
		Water->AddInstances(Where, false, true);
	}
	MakeRocks(Box);
}

// Stacks of the region's own stone stand in the water, so that one sees how far down it is.
void AGloamSky::MakeRocks(const FBox2D& Box)
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	UGloamAssets* Assets = UGloamAssets::Get(this);
	const FName Name = Info.Biome == EGloamBiome::DrownedHalls ? FName(TEXT("SM_Pillar")) : FName(*FString::Printf(TEXT("SM_%s_Pillar"), GloamGroundSkins::SetOf(Info.Biome)));
	const FGloamMesh Stone = Assets->Find(Name);
	UInstancedStaticMeshComponent* Set = MakeSet(Stone.Mesh, Stone.Material);
	if (!Set) { return; }
	FRandomStream Roll(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x5EAu)));     // looks only
	TArray<FTransform> Where;
	for (int32 Try = 0; Try < 160 && Where.Num() < 26; ++Try)
	{
		const FVector At(FMath::Lerp(Box.Min.X, Box.Max.X, double(Roll.FRand())), FMath::Lerp(Box.Min.Y, Box.Max.Y, double(Roll.FRand())), 0.0);
		const FIntPoint Cell = Info.WorldToCell(At);
		bool bFree = true;
		bool bNear = false;
		for (int32 Index = 0; Index < 49; ++Index)
		{
			const FIntPoint Side(Index % 7 - 3, Index / 7 - 3);
			if (!Info.IsOpen(Cell + Side)) { continue; }
			bNear = true;
			bFree &= FMath::Max(FMath::Abs(Side.X), FMath::Abs(Side.Y)) > 1;
		}
		if (!bFree || !bNear) { continue; }
		const double Wide = Roll.FRandRange(2.2f, 4.6f);
		const double High = Roll.FRandRange(1.0f, 2.5f);        // of 320 cm: they end 200 cm and more below the floor
		const FTransform Place(FRotator(Roll.FRandRange(-5.f, 5.f), Roll.FRandRange(0.f, 360.f), Roll.FRandRange(-5.f, 5.f)),
			FVector(At.X, At.Y, -GloamSkyRules::SeaDepth - 60.0), FVector(Wide, Wide * Roll.FRandRange(0.7f, 1.2f), High));
		Where.Add(Stone.Fix * Place);
	}
	Set->SetCastShadow(true);
	if (Where.Num() > 0) { Set->AddInstances(Where, false, true); }
}

void AGloamSky::MakeGulls()
{
	const EGloamSkyLight Hour = GloamSky::HourOf();
	if (Hour == EGloamSkyLight::Moon || Hour == EGloamSkyLight::Roof) { return; }
	FRandomStream Roll(static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), 0x6011u)));
	for (FGull& Gull : Gulls)
	{
		Gull.Seat = MakeSeat(nullptr, FVector(0.0, 0.0, -5000.0), 0.f);
		UStaticMeshComponent* Body = MakeBody(Gull.Seat, TEXT("SM_Gull"));
		Tint(Body, FLinearColor(0.74f, 0.77f, 0.78f), 0.f);
		if (Body) { Body->SetCastShadow(true); }                // the shadow is most of what one sees of it
		Gull.Round = FVector(1.0e7, 0.0, 0.0);                  // the first tick brings it near
		Gull.Wide = Roll.FRandRange(380.f, 900.f);
		Gull.High = Roll.FRandRange(480.f, 720.f);
		Gull.Turn = Roll.FRandRange(0.f, 360.f);
		Gull.Speed = Roll.FRandRange(16.f, 30.f) * (Roll.FRand() < 0.5f ? -1.f : 1.f);
	}
}

void AGloamSky::PutMasts(const TArray<FIntPoint>& Cells)
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (const FIntPoint& Cell : Cells)
	{
		const FVector At = Info.CellToWorld(Cell);
		Put(TEXT("SM_Moor_Post"), At, 45.f, FVector(0.8, 0.8, GloamSkyRules::MastHigh / 160.0));
		USceneComponent* Vane = MakeSeat(nullptr, At + FVector(0.0, 0.0, GloamSkyRules::MastHigh), 0.f, FVector(1.15));
		MakeBody(Vane, TEXT("SM_Salt_WindVaneHead"));
		Vanes.Add(Vane);
		MakeBlock(At + FVector(0.0, 0.0, 110.0), FVector(46.0, 46.0, 220.0), 45.f, true);
		Masts.Add(At);
	}
}

// ---------------------------------------------------------------- What falls and drifts

void AGloamSky::MakeFlock(FFlock& Flock, int32 Count, float Shape, const FLinearColor& Colour, float Size, float Low, float Dense, float Solid)
{
	using namespace GloamSkyThingsLocal;
	Flock.bTried = true;
	Flock.Skin = Cube ? SkinOf(TEXT("M_AirMatter")) : nullptr;
	if (!Flock.Skin) { return; }
	Flock.Skin->SetVectorParameterValue(TEXT("Box"), FLinearColor(static_cast<float>(Flock.Room.X), static_cast<float>(Flock.Room.Y), Low, Size));
	Flock.Skin->SetVectorParameterValue(TEXT("Tint"), Colour);
	Flock.Skin->SetScalarParameterValue(TEXT("Shape"), Shape);
	Flock.Skin->SetScalarParameterValue(TEXT("Cover"), Dense);
	Flock.Skin->SetScalarParameterValue(TEXT("Body"), Solid);
	Flock.Skin->SetScalarParameterValue(TEXT("Clear"), 0.f);
	Flock.Sheet = NewObject<UInstancedStaticMeshComponent>(this);
	Quieten(*Flock.Sheet);
	Flock.Sheet->SetTranslucentSortPriority(-12);           // under every mark and warning
	Flock.Sheet->SetNumCustomDataFloats(4);
	Flock.Sheet->SetStaticMesh(Cube);
	Flock.Sheet->SetMaterial(0, Flock.Skin);
	Flock.Sheet->RegisterComponent();
	Parts.Add(Flock.Sheet);
	TArray<FTransform> Places;
	Places.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(CubeSize)), Count);
	Flock.Sheet->AddInstances(Places, false, false, false);
	FRandomStream Roll(0x3A17 + Count);
	TArray<float> Numbers;
	Numbers.Reserve(Count * 4);
	for (int32 Index = 0; Index < Count * 4; ++Index) { Numbers.Add(Roll.FRand()); }
	Flock.Sheet->SetCustomData(0, Count - 1, TConstArrayView<float>(Numbers), true);
	Flock.Sheet->SetVisibility(false);
	Flock.Shown = 0.f;
}

void AGloamSky::ShowFlock(FFlock& Flock, float Share, const FVector& Way, float Stretch, const FVector& Focus, const FVector& Eye)
{
	using namespace GloamSkyThingsLocal;
	if (!Flock.Sheet || !Flock.Skin) { return; }
	const bool bShow = Share > 0.01f;
	if (bShow != (Flock.Shown > 0.01f)) { Flock.Sheet->SetVisibility(bShow); }
	Flock.Shown = Share;
	if (!bShow) { return; }
	static const FName NowName(TEXT("Now"));
	static const FName FocusName(TEXT("Focus"));
	static const FName DriftName(TEXT("Drift"));
	static const FName EyeName(TEXT("Eye"));
	static const FName ShareName(TEXT("Share"));
	static const FName WindName(TEXT("Wind"));
	// Only what is left after whole boxes counts; large numbers would make the motion jump.
	const FVector Moved(FMath::Fmod(Drifted.X, Flock.Room.X), FMath::Fmod(Drifted.Y, Flock.Room.X), -FMath::Fmod(double(Clock) * Flock.Falls, Flock.Room.Y));
	Flock.Skin->SetScalarParameterValue(NowName, Clock);
	Flock.Skin->SetScalarParameterValue(ShareName, Share);
	Flock.Skin->SetVectorParameterValue(FocusName, AsVector(Focus));
	Flock.Skin->SetVectorParameterValue(EyeName, AsVector(Eye));
	Flock.Skin->SetVectorParameterValue(DriftName, AsVector(Moved));
	Flock.Skin->SetVectorParameterValue(WindName, AsVector(Way, Stretch));
}

void AGloamSky::TickAir(float DeltaTime, const FVector& Focus)
{
	using namespace GloamSkyThingsLocal;
	const int32 Level = FMath::Clamp(GloamQuality::Level(), 0, GloamQuality::Levels - 1);
	const float Storm = GloamSky::Amount(EGloamWeather::Storm);
	const float Wet = FMath::Max(GloamSky::Amount(EGloamWeather::Rain) * 0.75f, Storm);
	const float Snowy = GloamSky::Amount(EGloamWeather::Snow);
	const float Windy = GloamSky::Amount(EGloamWeather::Wind);
	// Dust of the Salt Stair hides as much as fog does, and who cannot see has to see why.
	const float Sight = GloamAir::Sight();
	Veiled = FMath::FInterpConstantTo(Veiled, Sight > 0.f ? 1.f : 0.f, DeltaTime, 0.35f);
	const float Misty = GloamSky::Amount(EGloamWeather::Fog);
	const float Foggy = FMath::Max(Misty, bHarbour ? 0.f : 0.8f * Veiled);
	const float Hot = GloamSky::Amount(EGloamWeather::HotSun);

	FVector Eye = Focus + FVector(-700.0, -700.0, 1250.0);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (Player && Player->PlayerCameraManager) { Eye = Player->PlayerCameraManager->GetCameraLocation(); }

	// Rain leans a little even without wind, and a storm drives it.
	FVector Push = GloamAir::Wind();
	if (Push.IsNearlyZero(1.0)) { Push = Mode->GetFloorInfo().Below.WindYaw != 0.f || bHarbour ? FRotator(0.0, Mode->GetFloorInfo().Below.WindYaw, 0.0).Vector() * (40.0 + 200.0 * Storm + (bHarbour ? 180.0 * Windy : 0.0)) : FVector(40.0, 20.0, 0.0); }
	Drifted += Push * double(DeltaTime * (1.f + 1.5f * Windy));

	if (Wet > 0.01f && !Rain.bTried) { Rain.Falls = 1500.f; MakeFlock(Rain, RainCount[Level], 3.f, FLinearColor(0.50f, 0.60f, 0.68f), 5.5f, 0.f, 0.55f, 0.15f); }
	if (Snowy > 0.01f && !Snow.bTried) { Snow.Falls = 120.f; Snow.Room = FVector2D(2300.0, 760.0); MakeFlock(Snow, SnowCount[Level], 1.f, SnowWhite, 4.2f, 0.f, 0.80f, 0.75f); }
	if (Windy > 0.01f && !Streaks.bTried) { Streaks.Falls = 0.f; Streaks.Room = FVector2D(2400.0, 420.0); MakeFlock(Streaks, StreakCount[Level], 3.f, FLinearColor(0.62f, 0.66f, 0.66f), 4.f, 12.f, 0.34f, 0.35f); }
	ShowFlock(Rain, Wet, (Push * 0.6 + FVector(0.0, 0.0, -1500.0)).GetSafeNormal(), 9.f, Focus, Eye);
	ShowFlock(Snow, Snowy, FVector::ZeroVector, 0.f, Focus, Eye);
	ShowFlock(Streaks, Windy, Push.GetSafeNormal(), 11.f, Focus, Eye);

	// Fog of our own, thick, with a clear room around the hero that is a little wider than the sight of the rule.
	if (Foggy > 0.01f && !bBankTried)
	{
		bBankTried = true;
		BankSkin = Cube ? SkinOf(TEXT("M_AirBank")) : nullptr;
		if (BankSkin)
		{
			BankSkin->SetScalarParameterValue(TEXT("Size"), 900.f);
			BankSkin->SetScalarParameterValue(TEXT("Low"), 400.f);
			BankSkin->SetScalarParameterValue(TEXT("Detail"), static_cast<float>(Level));
			BankSkin->SetScalarParameterValue(TEXT("Clear"), 600.f);
			BankSkin->SetScalarParameterValue(TEXT("Gap"), 0.06f);
			BankSkin->SetScalarParameterValue(TEXT("Storm"), 0.9f);
			BankSkin->SetVectorParameterValue(TEXT("Own"), FLinearColor(0.004f, 0.005f, 0.006f));
			Bank = NewObject<UStaticMeshComponent>(this);
			Quieten(*Bank);
			Bank->SetStaticMesh(Cube);
			Bank->SetMaterial(0, BankSkin);
			Bank->SetRelativeScale3D(FVector(38.0, 38.0, 10.0));
			Bank->RegisterComponent();
			Parts.Add(Bank);
		}
	}
	if (Bank && BankSkin)
	{
		const bool bShow = Foggy > 0.01f;
		if (Bank->IsVisible() != bShow) { Bank->SetVisibility(bShow); }
		if (bShow)
		{
			Bank->SetRelativeLocation(FVector(Focus.X, Focus.Y, 200.0));
			BankSkin->SetVectorParameterValue(TEXT("Focus"), AsVector(Focus));
			BankSkin->SetVectorParameterValue(TEXT("Shift"), AsVector(-Drifted * 0.5));
			BankSkin->SetScalarParameterValue(TEXT("Thick"), 0.16f * Foggy);
			BankSkin->SetScalarParameterValue(TEXT("Clear"), Sight > 0.f ? Sight : 600.f);
			BankSkin->SetVectorParameterValue(TEXT("Tint"), FMath::Lerp(FLinearColor(0.80f, 0.74f, 0.62f), FLinearColor(0.72f, 0.78f, 0.82f), Misty));
		}
	}

	// Small things that particles on the ground do better.
	UGloamFx* Fx = GetFx();
	NextSplash -= DeltaTime;
	if (Fx && NextSplash <= 0.f)
	{
		NextSplash = 0.09f;
		const FVector At = Focus + FVector(FMath::FRandRange(-900.f, 900.f), FMath::FRandRange(-900.f, 900.f), 0.0);
		const FVector Low(At.X, At.Y, 6.0);
		const bool bGround = bHarbour || Mode->IsWalkable(At);
		if (Wet > 0.2f && bGround) { Fx->Motes(EGloamMote::Splash, Low, FVector::UpVector, 2, 90.f, 0.8f, 0.6f, FLinearColor(0.6f, 0.72f, 0.8f)); }
		// Without the material of the air the weather still has to be seen.
		if (Wet > 0.2f && !Rain.Skin) { Fx->Motes(EGloamMote::Splash, At + FVector(0.0, 0.0, 420.0), -FVector::UpVector, 5, 900.f, 0.05f, 0.8f, FLinearColor(0.6f, 0.72f, 0.8f)); }
		if (Snowy > 0.2f && !Snow.Skin) { Fx->Motes(EGloamMote::Frost, At + FVector(0.0, 0.0, 300.0), -FVector::UpVector, 3, 110.f, 0.4f, 1.f, SnowWhite); }
		if (Windy > 0.2f && !Streaks.Skin && !Push.IsNearlyZero(1.0)) { Fx->Motes(EGloamMote::Dust, At + FVector(0.0, 0.0, 60.0), Push.GetSafeNormal(), 2, 520.f, 0.08f, 1.f, FLinearColor(0.6f, 0.6f, 0.56f)); }
		if (Foggy > 0.2f && !BankSkin) { Fx->Motes(EGloamMote::Steam, At + FVector(0.0, 0.0, 40.0), Push.GetSafeNormal(), 2, 40.f, 0.6f, 5.f, FLinearColor(0.6f, 0.66f, 0.7f)); }
	}
	NextGust -= DeltaTime;
	if (Fx && NextGust <= 0.f)
	{
		NextGust = FMath::FRandRange(1.6f, 2.6f);
		if (Hot > 0.3f) { Fx->Haze(Focus + FVector(FMath::FRandRange(-700.f, 700.f), FMath::FRandRange(-700.f, 700.f), 30.0), 260.f, 3.2f); }
	}
	NextCue -= DeltaTime;
	if (Fx && NextCue <= 0.f && (Windy > 0.4f || Storm > 0.4f))
	{
		NextCue = FMath::FRandRange(9.f, 17.f);
		Fx->Cue(Storm > 0.4f ? EGloamCue::ThunderFar : EGloamCue::WindGust, Focus + FVector(FMath::FRandRange(-900.f, 900.f), 900.0, 0.0), FMath::FRandRange(0.9f, 1.08f));
	}

	// Dust runs over the rim where the rail is gone: one sees the gap before one stands in it.
	NextPuff -= DeltaTime;
	if (Fx && !bHarbour && NextPuff <= 0.f)
	{
		NextPuff = 0.5f;
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		for (const TPair<FIntPoint, uint8>& Gap : GloamSky::GapsNow())
		{
			const FVector Heart = Info.CellToWorld(Gap.Key);
			if (FMath::FRand() > 0.5f || FVector::DistSquared2D(Heart, Focus) > FMath::Square(1300.0)) { continue; }
			for (int32 Side = 0; Side < 4; ++Side)
			{
				if ((Gap.Value & GloamSkyRules::SideBit[Side]) == 0) { continue; }
				const FVector Out(GloamSkyRules::Ways[Side].X, GloamSkyRules::Ways[Side].Y, 0.0);
				const FVector Along(Out.Y, Out.X, 0.0);
				Fx->Motes(EGloamMote::Dust, Heart + Out * 185.0 + Along * FMath::FRandRange(-120.f, 120.f) + FVector(0.0, 0.0, 6.0), (Out - FVector(0.0, 0.0, 0.35)).GetSafeNormal(), 2, 90.f, 0.3f, 0.9f, FLinearColor(0.55f, 0.52f, 0.46f));
			}
		}
	}
}

// ---------------------------------------------------------------- Lightning

void AGloamSky::StrikeSoon() { StrikeIn = FMath::Min(StrikeIn, 0.05f); }

void AGloamSky::TickStorm(float DeltaTime, const FVector& Focus, float Storm)
{
	using namespace GloamSkyRules;
	if (FlashLeft > 0.f && Flash)
	{
		FlashLeft = FMath::Max(0.f, FlashLeft - DeltaTime);
		const float Share = FlashLeft / GloamSkyThingsLocal::FlashSeconds;
		Flash->SetIntensity(5200.f * Share * Share);
		if (FlashLeft <= 0.f) { Flash->SetVisibility(false); }
	}
	// What has been announced comes, even when the storm is over by then.
	if (bWarned)
	{
		StrikeIn -= DeltaTime;
		if (StrikeIn <= 0.f) { Strike(); }
		return;
	}
	const AGloamWizard* Hero = GetHero();
	if (Storm < 0.6f || !Hero || !Mode->IsFloorReady()) { StrikeIn = FMath::Max(StrikeIn, StrikeEvery * 0.4f); return; }
	StrikeIn -= DeltaTime;
	if (StrikeIn > 0.f) { return; }

	Talls.Reset();
	for (const FVector& Mast : Masts) { Talls.Add({ Mast, MastHigh }); }
	Talls.Add({ Hero->GetActorLocation(), Hero->GetSimpleCollisionHalfHeight() * 2.f });
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && !Foe->IsBuried() && Talls.Num() < Talls.Max()) { Talls.Add({ Foe->GetActorLocation(), Foe->GetSimpleCollisionHalfHeight() * 2.f }); }
	}
	const int32 Which = Highest(Talls, Focus, StrikeFrom);
	if (Which == INDEX_NONE) { StrikeIn = 1.f; return; }
	StrikeAt = FVector(Talls[Which].At.X, Talls[Which].At.Y, 0.0);
	StrikeIn = StrikeWarn * GloamState::HazardWarn(this);
	bWarned = true;
	if (UGloamFx* Fx = GetFx())
	{
		Fx->WarnCircle(StrikeAt, StrikeReach, StrikeIn);
		Fx->Cue(EGloamCue::HazardWarn, StrikeAt, 1.15f);
		Fx->Sparks(StrikeAt + FVector(0.0, 0.0, double(Talls[Which].High)), FVector::UpVector, 10, EGloamElement::Volt);
	}
}

// Foes have far more health than the hero deals with, so the same blow counts for more on them. It strikes a little inside its mark.
void AGloamSky::Strike()
{
	using namespace GloamSkyRules;
	bWarned = false;
	StrikeIn = StrikeEvery;
	++Strikes;
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Beam(StrikeAt + FVector(-160.0, 220.0, 1700.0), StrikeAt + FVector(40.0, -30.0, 620.0), 26.f, 0.26f, EGloamElement::Volt);
		Fx->Beam(StrikeAt + FVector(40.0, -30.0, 620.0), StrikeAt, 34.f, 0.30f, EGloamElement::Volt);
		Fx->Burst(StrikeAt + FVector(0.0, 0.0, 20.0), StrikeReach, EGloamElement::Volt, 1.6f);
		Fx->Scar(StrikeAt, StrikeReach * 0.6f, EGloamElement::Volt);
		Fx->Cue(EGloamCue::ThunderStrike, StrikeAt);
	}
	if (Flash)
	{
		Flash->SetRelativeLocation(StrikeAt + FVector(0.0, 0.0, 420.0));
		Flash->SetVisibility(true);
		FlashLeft = GloamSkyThingsLocal::FlashSeconds;
	}
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	const float Inside = StrikeReach - GloamFair::CircleEdge;
	FGloamHit Hit;
	Hit.Element = EGloamElement::Volt;
	Hit.PushSpeed = 260.f;
	Hit.Origin = StrikeAt;
	Hit.bStatus = true;
	Hit.Amount = 9.f * StrikeHero * GloamRules::FoeDamageScale(Floor);
	// From above, so nothing on the floor covers anybody; the mast it struck least of all.
	AGloamCreature::HitCircle(GetWorld(), StrikeAt, Inside, Hit, EGloamTeam::Hero, nullptr, false);
	Hit.Amount = 22.f * StrikeFoe * GloamRules::FoeHealthScale(Floor);
	Hit.bStagger = true;
	AGloamCreature::HitCircle(GetWorld(), StrikeAt, Inside, Hit, EGloamTeam::Foe, nullptr, false);
}

// ---------------------------------------------------------------- Snow

// It lies in patches over the ground of the region, no higher than a finger, and sinks away when the weather turns.
void AGloamSky::MakeCover()
{
	using namespace GloamSkyThingsLocal;
	bCoverTried = true;
	UGloamAssets* Assets = UGloamAssets::Get(this);
	const AGloamFloorBuilder* Builder = GloamFindOne<AGloamFloorBuilder>(this);
	if (!Assets || !Builder || bHarbour) { return; }
	const FGloamMesh Mound = Assets->Find(TEXT("SM_SiltMound"));
	if (!Mound.Mesh) { return; }
	const FGloamMesh Drift = Assets->Find(TEXT("SM_FxPatchB"));             // ragged, and its rim sinks into the floor: no edge of paper
	const auto Skin = [this](UMaterialInterface* Under, const FLinearColor& Colour) -> UMaterialInterface*
	{
		UMaterialInstanceDynamic* Own = Under ? UMaterialInstanceDynamic::Create(Under, this) : nullptr;
		if (Own) { UGloamAssets::Paint(Own, Colour, 0.f); Skins.Add(Own); }
		return Own ? Own : Under;
	};

	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Mode);
	TArray<FIntPoint> Cells;
	for (int32 Index = 0; Index < Info.Cells.Num(); ++Index)
	{
		const FIntPoint Cell(Index % Info.Width, Index / Info.Width);
		if (Info.IsOpen(Cell) && Layout.Levels.LevelOf(Cell) == 0 && !Builder->IsWet(Cell)) { Cells.Add(Cell); }
	}
	if (Cells.Num() == 0) { return; }
	const int32 Many = DriftCount[FMath::Clamp(GloamQuality::Level(), 0, GloamQuality::Levels - 1)];
	const float Each = FMath::Min(5.f, static_cast<float>(Many) / Cells.Num());
	FRandomStream Roll(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x5A0Fu)));
	TArray<FTransform> Where;
	Where.Reserve(Many + Cells.Num());
	for (const FIntPoint& Cell : Cells)
	{
		const int32 Here = FMath::FloorToInt32(Each + Roll.FRand());
		for (int32 Count = 0; Count < Here; ++Count)
		{
			// Never over a rail or through a wall: the middle of a patch keeps its own half away from the rim of the cell.
			const double Wide = Roll.FRand() < 0.35f ? Roll.FRandRange(0.7f, 1.4f) : Roll.FRandRange(2.0f, 3.9f);
			const double Free = 200.0 - Wide * 34.0;
			const FVector At = Info.CellToWorld(Cell) + FVector(Roll.FRandRange(-1.f, 1.f) * Free, Roll.FRandRange(-1.f, 1.f) * Free, 0.0);
			Where.Add(Drift.Fix * FTransform(FRotator(0.0, Roll.FRandRange(0.f, 360.f), 0.0), At, FVector(Wide, Wide * Roll.FRandRange(0.6f, 1.f), 0.85)));
		}
	}
	Cover = Drift.Mesh ? MakeSet(Drift.Mesh, Skin(Assets->FloorMaterial(EGloamMat::Silt), SnowLying)) : nullptr;
	if (Cover)
	{
		Cover->AddInstances(Where, false, true);
		Cover->SetVisibility(false);
	}
	Prints = MakeSet(Mound.Mesh, Skin(Mound.Material ? Mound.Material : Mound.Mesh->GetMaterial(0), PrintBlue));
	if (Prints)
	{
		PrintFix = Mound.Fix;
		Where.Reset();
		Where.Init(FTransform(FQuat::Identity, FVector(0.0, 0.0, -400.0), FVector(0.001)), MostPrints);
		Prints->AddInstances(Where, false, true);
	}
}

void AGloamSky::Print(const FVector& At, float Yaw, float Size)
{
	if (!Prints || Prints->GetInstanceCount() != MostPrints) { return; }
	const FTransform Place(FRotator(0.0, Yaw, 0.0), FVector(At.X, At.Y, 0.0), FVector(0.17 * Size, 0.085 * Size, 0.082));
	Prints->UpdateInstanceTransform(NextPrint, PrintFix * Place, true, false, true);
	NextPrint = (NextPrint + 1) % MostPrints;
}

void AGloamSky::Step(FWalker& Walker, const AGloamCreature& Who, float Size)
{
	using namespace GloamSkyThingsLocal;
	const FVector Here = Who.GetActorLocation();
	if (Walker.Who.Get() != &Who)
	{
		Walker.Who = &Who;
		Walker.Last = Here;
		return;
	}
	const FVector Went(Here.X - Walker.Last.X, Here.Y - Walker.Last.Y, 0.0);
	const double Far = Went.Size2D();
	if (Far < StepLength * FMath::Sqrt(Size)) { return; }
	Walker.Last = Here;
	if (Far > 320.0) { return; }                                // thrown, or a door of another kind
	const FVector Way = Went / Far;
	const FVector Side(-Way.Y, Way.X, 0.0);
	Walker.bLeft = !Walker.bLeft;
	const FVector At = Here + Side * ((Walker.bLeft ? 11.0 : -11.0) * Size);
	if (Mode->GetFloorInfo().IsOpen(Mode->GetFloorInfo().WorldToCell(At))) { Print(At, static_cast<float>(Way.Rotation().Yaw), Size); }
}

void AGloamSky::TickPrints(const FVector& Focus)
{
	using namespace GloamSkyThingsLocal;
	const float Snowy = GloamSky::Amount(EGloamWeather::Snow);
	if (Snowy > 0.01f && !bCoverTried) { MakeCover(); }
	if (!Cover) { return; }
	// By the weather alone: going down a stair does not melt it.
	const FGloamBelowFacts& Below = Mode->GetFloorInfo().Below;
	const bool bLies = Below.Weather == EGloamWeather::Snow || Snowy > 0.01f;
	if (Cover->IsVisible() != bLies)
	{
		Cover->SetVisibility(bLies);
		if (Prints) { Prints->SetVisibility(bLies); }
	}
	if (!bLies) { return; }
	const double Sunk = GloamSky::OpenNow() >= 1.f ? -3.2 * (1.0 - double(Snowy)) : 0.0;
	if (FMath::Abs(Cover->GetRelativeLocation().Z - Sunk) > 0.05)
	{
		Cover->SetRelativeLocation(FVector(0.0, 0.0, Sunk));
		if (Prints) { Prints->SetRelativeLocation(FVector(0.0, 0.0, Sunk)); }
	}
	if (Snowy < 0.6f) { return; }
	if (const AGloamWizard* Hero = GetHero()) { Step(Walkers[0], *Hero, 1.f); }
	const TArray<TWeakObjectPtr<AGloamFoe>>& Foes = Mode->GetFoes();
	for (int32 Index = 0; Index < Foes.Num() && Index + 1 < MostWalkers; ++Index)
	{
		const AGloamFoe* Foe = Foes[Index].Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBuried() || Flies(Foe->GetKind())) { continue; }
		if (FVector::DistSquared2D(Foe->GetActorLocation(), Focus) > FMath::Square(double(SightOfPrints))) { continue; }
		Step(Walkers[Index + 1], *Foe, FMath::Clamp(Foe->GetSimpleCollisionRadius() / 34.f, 0.7f, 2.4f));
	}
}

void AGloamSky::LayTrails()
{
	using namespace GloamSkyThingsLocal;
	if (bHarbour || GloamSky::Now() != EGloamWeather::Snow) { return; }
	if (!bCoverTried) { MakeCover(); }
	FRandomStream Roll(static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), 0x7A11u)));
	int32 Trails = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsAwake() || Foe->IsBuried() || Flies(Foe->GetKind()) || Trails >= 16) { continue; }
		if (Roll.FRand() < 0.35f) { continue; }                 // not everybody came lately
		++Trails;
		const float Size = FMath::Clamp(Foe->GetSimpleCollisionRadius() / 34.f, 0.7f, 2.4f);
		const double Long = StepLength * FMath::Sqrt(Size);
		FVector At = Foe->GetActorLocation();
		double Yaw = Roll.FRandRange(0.f, 360.f);
		for (int32 Count = 0; Count < 20; ++Count)
		{
			Yaw += Roll.FRandRange(-14.f, 14.f);
			FVector Way = FRotator(0.0, Yaw, 0.0).Vector();
			for (int32 Try = 0; Try < 5 && !Mode->IsWalkable(At + Way * (Long * 2.0)); ++Try)
			{
				Yaw += 70.0;
				Way = FRotator(0.0, Yaw, 0.0).Vector();
			}
			if (!Mode->IsWalkable(At + Way * Long)) { break; }
			At += Way * Long;
			const FVector Side(-Way.Y, Way.X, 0.0);
			// The trail is laid backwards, the prints look to where it sleeps.
			Print(At + Side * ((Count % 2 ? 11.0 : -11.0) * Size), static_cast<float>(Yaw) + 180.f, Size);
		}
	}
}

// ---------------------------------------------------------------- Over the edge

void AGloamSky::SendOver(AGloamFoe& Who, const FVector& Out, float Speed)
{
	FBody& Body = Bodies[NextBody];
	NextBody = (NextBody + 1) % MostBodies;
	if (AGloamFoe* Old = Body.Who.Get()) { Old->SetLifeSpan(0.02f); }
	Body.Who = &Who;
	Body.Age = 0.f;
	Body.Speed = Out * FMath::Clamp(Speed * 1.1f, 260.f, 560.f) + FVector(0.0, 0.0, 190.0);
	if (UGloamFx* Fx = GetFx())
	{
		const FVector Foot(Who.GetActorLocation().X, Who.GetActorLocation().Y, 10.0);
		Fx->Motes(EGloamMote::Chip, Foot + Out * 60.0, (Out + FVector::UpVector).GetSafeNormal(), 12, 260.f, 0.6f, 1.f);
		Fx->Cue(EGloamCue::HoleFall, Foot, 1.2f);
	}
}

void AGloamSky::TickBodies(float DeltaTime)
{
	const float Beat = FMath::Min(DeltaTime, 0.05f);
	for (FBody& Body : Bodies)
	{
		AGloamFoe* Foe = Body.Who.Get();
		if (!Foe) { continue; }
		Body.Age += Beat;
		Body.Speed.Z -= 1150.0 * Beat;
		const FVector At = Foe->GetActorLocation() + Body.Speed * Beat;
		Foe->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
		if (At.Z > -GloamSkyRules::SeaDepth && Body.Age < 4.f) { continue; }
		if (UGloamFx* Fx = GetFx())
		{
			const FVector Water(At.X, At.Y, -GloamSkyRules::SeaDepth + 10.0);
			Fx->Motes(EGloamMote::Splash, Water, FVector::UpVector, 26, 460.f, 0.35f, 2.4f, FLinearColor(0.7f, 0.82f, 0.88f));
			Fx->Cue(EGloamCue::Plunge, FVector(At.X, At.Y, 0.0), 0.95f);
		}
		Foe->SetActorHiddenInGame(true);
		Foe->SetLifeSpan(0.05f);
		Body.Who.Reset();
	}
}

void AGloamSky::TickGulls(float DeltaTime, const FVector& Focus)
{
	// They sit somewhere dry while it storms, and nobody flies over a cellar.
	const float Rough = FMath::Max3(GloamSky::Amount(EGloamWeather::Storm), GloamSky::Amount(EGloamWeather::Fog), GloamSky::Amount(EGloamWeather::Snow));
	const bool bOut = Rough < 0.4f && GloamSky::OpenNow() > 0.5f;
	const FVector Wind = GloamAir::Wind();
	for (FGull& Gull : Gulls)
	{
		if (!Gull.Seat) { continue; }
		if (Gull.Seat->GetVisibleFlag() != bOut) { Gull.Seat->SetVisibility(bOut, true); }
		if (!bOut) { continue; }
		if (FVector::DistSquared2D(Gull.Round, Focus) > FMath::Square(3300.0))
		{
			// Another round, well outside the picture.
			const float Way = FMath::FRandRange(0.f, 360.f);
			Gull.Round = Focus + FRotator(0.0, Way, 0.0).Vector() * 2500.0;
		}
		// The round itself goes slowly past the hero, on the wind when there is one.
		Gull.Round += ((Focus - Gull.Round).GetSafeNormal2D() * 34.0 + Wind * 0.15) * DeltaTime;
		Gull.Turn += Gull.Speed * DeltaTime;
		const FVector Arm = FRotator(0.0, Gull.Turn, 0.0).Vector();
		const double Sway = FMath::Sin(Clock * 0.7f + Gull.Wide) * 28.0;
		const double Ahead = Gull.Speed > 0.f ? 90.0 : -90.0;
		const FVector At(Gull.Round.X + Arm.X * Gull.Wide, Gull.Round.Y + Arm.Y * Gull.Wide, Gull.High + Sway);
		Gull.Seat->SetRelativeLocationAndRotation(At, FRotator(0.0, Gull.Turn + Ahead, (Gull.Speed > 0.f ? 22.0 : -22.0) + FMath::Sin(Clock * 2.1f + Gull.High) * 9.0));
	}
}

// ---------------------------------------------------------------- Every frame

void AGloamSky::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode) { return; }
	Clock += DeltaTime;
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const FVector Focus = Hero ? FVector(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0) : Middle;
	TickAir(DeltaTime, Focus);
	if (bHarbour) { return; }
	TickStorm(DeltaTime, Focus, GloamSky::Amount(EGloamWeather::Storm));
	TickPrints(Focus);
	TickBodies(DeltaTime);
	TickGulls(DeltaTime, Focus);
	const FVector Wind = GloamAir::Wind();
	const double Calm = Mode->GetFloorInfo().Below.WindYaw + FMath::Sin(Clock * 0.31f) * 16.0;
	const FRotator Goal(0.0, Wind.IsNearlyZero(5.0) ? Calm : Wind.Rotation().Yaw + FMath::Sin(Clock * 5.3f) * 4.0, 0.0);
	for (USceneComponent* Vane : Vanes) { if (Vane) { Vane->SetRelativeRotation(FMath::RInterpTo(Vane->GetRelativeRotation(), Goal, DeltaTime, 1.6f)); } }
}

FString AGloamSky::Report() const
{
	const int32 Drifts = Cover ? Cover->GetInstanceCount() : 0;
	return FString::Printf(TEXT("masts %d, next strike in %.1f s%s, struck %d times, drifts of snow %d, rain %s, snow %s, wind %s, fog %s"), Masts.Num(), StrikeIn, bWarned ? TEXT(" (marked)") : TEXT(""), Strikes,
		Drifts, Rain.Skin ? TEXT("material") : TEXT("-"), Snow.Skin ? TEXT("material") : TEXT("-"), Streaks.Skin ? TEXT("material") : TEXT("-"), BankSkin ? TEXT("material") : TEXT("-"));
}
