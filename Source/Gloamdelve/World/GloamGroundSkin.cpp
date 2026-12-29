#include "GloamGroundSkin.h"
#include "Rules/GloamAtlas.h"

#include "Gloamdelve.h"
#include "GloamFloorBuilder.h"
#include "GloamGameMode.h"
#include "GloamLayout.h"
#include "GloamRoomLight.h"
#include "GloamSaltStair.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"

namespace GloamGroundSkinLocal
{
	TAutoConsoleVariable<bool> GroundSwitch(TEXT("Gloam.Trial.Ground"), true,
		TEXT("1: one ground in which stone, mud, growth and water flow into each other. 0: the old tiles. Changes the floor you stand on at once"));

	constexpr float CellCm = GloamConst::CellSize;
	constexpr float Wide = 400.f;               // stands for "none near"
	constexpr int32 Rings = 3;
	constexpr float PuddleHeight = 5.f;         // the old shallow water

	// Signed distance to the border of a mask as a share: one half on the border, 1 when Reach or more inside it.
	// Only open cells count, so water that runs up to a wall does not thin out there.
	float BorderShare(const GloamGroundSkins::FSheet& Sheet, const TArray<uint8>& Mask, const FVector2f& P)
	{
		const int32 AtX = FMath::FloorToInt32(P.X / CellCm);
		const int32 AtY = FMath::FloorToInt32(P.Y / CellCm);
		float In = Wide;
		float Out = Wide;
		for (int32 Y = FMath::Max(0, AtY - 1); Y <= FMath::Min(Sheet.Height - 1, AtY + 1); ++Y)
		{
			for (int32 X = FMath::Max(0, AtX - 1); X <= FMath::Min(Sheet.Width - 1, AtX + 1); ++X)
			{
				const int32 Index = Y * Sheet.Width + X;
				if (!Sheet.Open[Index]) { continue; }
				const float OffX = FMath::Max3(X * CellCm - P.X, 0.f, P.X - (X + 1) * CellCm);
				const float OffY = FMath::Max3(Y * CellCm - P.Y, 0.f, P.Y - (Y + 1) * CellCm);
				float& Best = Mask[Index] ? In : Out;
				Best = FMath::Min(Best, FMath::Sqrt(OffX * OffX + OffY * OffY));
			}
		}
		if (In >= Wide && Out >= Wide) { return 0.f; }
		return FMath::Clamp((Out - In) / (2.f * GloamGroundSkins::Reach) + 0.5f, 0.f, 1.f);
	}

	float WallDistance(const GloamGroundSkins::FSheet& Sheet, const FVector2f& P)
	{
		const int32 AtX = FMath::FloorToInt32(P.X / CellCm);
		const int32 AtY = FMath::FloorToInt32(P.Y / CellCm);
		float Best = Wide;
		for (int32 Y = FMath::Max(0, AtY - 1); Y <= FMath::Min(Sheet.Height - 1, AtY + 1); ++Y)
		{
			for (int32 X = FMath::Max(0, AtX - 1); X <= FMath::Min(Sheet.Width - 1, AtX + 1); ++X)
			{
				if (!Sheet.Wall[Y * Sheet.Width + X]) { continue; }
				const float OffX = FMath::Max3(X * CellCm - P.X, 0.f, P.X - (X + 1) * CellCm);
				const float OffY = FMath::Max3(Y * CellCm - P.Y, 0.f, P.Y - (Y + 1) * CellCm);
				Best = FMath::Min(Best, FMath::Sqrt(OffX * OffX + OffY * OffY));
			}
		}
		return Best;
	}

	float Cloud(const FVector2f& P, float Size, const FVector2f& Drift)
	{
		return FMath::PerlinNoise2D(FVector2D(P.X / Size + Drift.X, P.Y / Size + Drift.Y));
	}

	uint8 ToByte(float Share) { return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Share, 0.f, 1.f) * 255.f)); }

	// "MI_Slate_F" and "MI_Steel_F_Rime" give "Slate" and "Steel".
	FString SlotOf(const UMaterialInterface* Skin)
	{
		TArray<FString> Parts;
		if (Skin) { Skin->GetName().ParseIntoArray(Parts, TEXT("_")); }
		return Parts.Num() > 2 && Parts[0] == TEXT("MI") && Parts[2] == TEXT("F") ? Parts[1] : FString();
	}
}

bool GloamGroundSkins::IsOn() { return GloamGroundSkinLocal::GroundSwitch.GetValueOnGameThread(); }

const TCHAR* GloamGroundSkins::SetOf(EGloamBiome Biome)
{
	static const TCHAR* Names[] = { TEXT("Halls"), TEXT("Kelp"), TEXT("Boiler"), TEXT("Reef"), TEXT("Star"), TEXT("Ink"), TEXT("Frost"), TEXT("Town"), TEXT("Maw"), TEXT("Salt"), TEXT("Root") };
	static_assert(UE_ARRAY_COUNT(Names) == GloamAtlas::OldRegions, "Each stone kit needs a ground material in Tools/ue_ground.py");
	return Names[FMath::Clamp(GloamIndex(GloamAtlas::Stone(Biome)), 0, GloamAtlas::OldRegions - 1)];
}

bool GloamGroundSkins::LaysSoil(EGloamBiome Biome)
{
	Biome = GloamAtlas::Stone(Biome);
	// The second tile of the others is a grating, a dial, a heap of pages, a mosaic or pearls. Those stay, and soil drifts over them.
	return Biome == EGloamBiome::DrownedHalls || Biome == EGloamBiome::KelpGardens || Biome == EGloamBiome::GlassReef || Biome == EGloamBiome::FrostedPumps;
}

bool GloamGroundSkins::IsTile(FName Mesh)
{
	const FString Name = Mesh.ToString();
	return Name.StartsWith(TEXT("SM_Floor")) || Name.Contains(TEXT("_Floor"));
}

FName GloamGroundSkins::TileFor(EGloamBiome Biome, FName Tile, const FIntPoint& Cell)
{
	Biome = GloamAtlas::Stone(Biome);
	if (Biome == EGloamBiome::DrownedHalls)
	{
		if (Tile != FName(TEXT("SM_FloorSilt"))) { return Tile; }
		return (Cell.X * 7 + Cell.Y * 13) % 5 < 2 ? FName(TEXT("SM_Halls_FloorWorn")) : FName(TEXT("SM_FloorSlate"));
	}
	if (!LaysSoil(Biome)) { return Tile; }
	const FString Alt = FString::Printf(TEXT("SM_%s_FloorAlt"), SetOf(Biome));
	return Tile == FName(*Alt) ? FName(*FString::Printf(TEXT("SM_%s_Floor"), SetOf(Biome))) : Tile;
}

GloamGroundSkins::FTemper GloamGroundSkins::Roll(int32 Seed)
{
	FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x6D5u)));
	FTemper Made;
	Made.Soil = Dice.FRandRange(-0.07f, 0.12f);
	Made.Growth = Dice.FRandRange(-0.10f, 0.13f);
	Made.Lean = Dice.FRandRange(0.08f, 0.24f);
	Made.Clump = Dice.FRandRange(0.75f, 1.4f);
	auto Shade = [&Dice]()
	{
		const float Light = Dice.FRandRange(0.84f, 1.14f);
		const float Warm = Dice.FRandRange(-0.09f, 0.09f);
		return FLinearColor(Light * (1.f + Warm), Light, Light * (1.f - Warm), 1.f);
	};
	Made.SoilShift = Shade();
	Made.GrowShift = Shade();
	for (FVector2f& One : Made.Drift)
	{
		One.X = Dice.FRandRange(0.f, 200.f);
		One.Y = Dice.FRandRange(0.f, 200.f);
	}
	Made.Shift.X = Dice.FRandRange(-2700.f, 2700.f);
	Made.Shift.Y = Dice.FRandRange(-2700.f, 2700.f);
	return Made;
}

namespace GloamGroundSkinLocal
{
	// Keep the material's mean channel value and water opacity.
	FLinearColor Wash(const FLinearColor& Base, const FLinearColor& Hue, float Share)
	{
		const float Value = Base.R + Base.G + Base.B;
		const float HueValue = Hue.R + Hue.G + Hue.B;
		if (HueValue <= .0001f || Value <= .0001f) { return Base; }
		const float Scale = Value / HueValue;
		return FMath::Lerp(Base, FLinearColor(Hue.R * Scale, Hue.G * Scale, Hue.B * Scale, Base.A), Share);
	}

	// Give the stone kits a local patina without moving the boundary between
	// land and water. Shift the colour channels around their mean so a neon
	// lamp never washes the floor out behind a warning circle.
	GloamGroundSkins::FTemper AtPort(EGloamBiome Biome, int32 Seed)
	{
		auto Made = GloamGroundSkins::Roll(Seed);
		const auto* Port = GloamAtlas::Find(Biome);
		if (!Port) { return Made; }
		const auto Patina = [](FLinearColor Base, const FLinearColor& Tint, float Amount)
		{
			const float Grey = (Tint.R + Tint.G + Tint.B) / 3.f;
			const auto Adjust = [Grey, Amount](float Value, float Color)
			{
				return FMath::Clamp(Value * (1.f + (Color - Grey) * Amount), .66f, 1.40f);
			};
			return FLinearColor(Adjust(Base.R, Tint.R), Adjust(Base.G, Tint.G), Adjust(Base.B, Tint.B), 1.f);
		};
		Made.SoilShift = Patina(Made.SoilShift, Port->Lamp, .30f);
		Made.GrowShift = Patina(Made.GrowShift, Port->Glow, .52f);

		// Keep the seed's natural variation. A stable weather signature shapes
		// the deposits at each port, even when the daily weather changes.
		switch (Port->Weather)
		{
		case EGloamWeather::Rain:   Made.Growth += .046f; Made.Clump *= 1.12f; break;
		case EGloamWeather::Fog:    Made.Growth += .024f; Made.Lean += .043f; break;
		case EGloamWeather::Storm:  Made.Soil += .03f; Made.Clump *= .82f; break;
		case EGloamWeather::Wind:   Made.Lean += .047f; Made.Growth -= .035f; break;
		case EGloamWeather::HotSun: Made.Soil += .035f; Made.Growth -= .058f; break;
		case EGloamWeather::Snow:   Made.Clump *= 1.16f; Made.Soil += .048f; break;
		default: break;
		}
		return Made;
	}
}

void GloamGroundSkins::Paint(const FSheet& Sheet, const FTemper& Temper, TArray<FColor>& Out)
{
	using namespace GloamGroundSkinLocal;
	const int32 Across = Sheet.Width * Dots;
	const int32 Down = Sheet.Height * Dots;
	Out.Init(FColor(0, 0, 0, 0), Across * Down);
	if (Sheet.Open.Num() != Sheet.Width * Sheet.Height) { return; }

	for (int32 CellY = 0; CellY < Sheet.Height; ++CellY)
	{
		for (int32 CellX = 0; CellX < Sheet.Width; ++CellX)
		{
			// Closed cells need colours too where they touch an open one, because the picture is read smoothly.
			bool bNear = false;
			for (int32 Y = FMath::Max(0, CellY - 1); Y <= FMath::Min(Sheet.Height - 1, CellY + 1) && !bNear; ++Y)
			{
				for (int32 X = FMath::Max(0, CellX - 1); X <= FMath::Min(Sheet.Width - 1, CellX + 1); ++X) { bNear |= Sheet.Open[Y * Sheet.Width + X] != 0; }
			}
			if (!bNear) { continue; }
			const bool bPath = Sheet.Path[CellY * Sheet.Width + CellX] != 0;

			for (int32 Dot = 0; Dot < Dots * Dots; ++Dot)
			{
				const int32 X = CellX * Dots + Dot % Dots;
				const int32 Y = CellY * Dots + Dot / Dots;
				const FVector2f P((X + 0.5f) * CellCm / Dots, (Y + 0.5f) * CellCm / Dots);

				FVector2f Wander(Cloud(P, 330.f, Temper.Drift[0]) + 0.5f * Cloud(P, 140.f, Temper.Drift[2]), Cloud(P, 330.f, Temper.Drift[1]) + 0.5f * Cloud(P, 140.f, Temper.Drift[3]));
				Wander *= 2.2f;
				const float Long = Wander.Size();
				if (Long > 1.f) { Wander /= Long; }

				const float Shore = BorderShare(Sheet, Sheet.Water, P + Wander * ShoreWander);
				const float Room = FMath::Clamp(WallDistance(Sheet, P) / 300.f, 0.f, 1.f);
				const float Lean = 1.f - Room;

				float Soil = Sheet.bLaidSoil ? 0.05f + 0.9f * BorderShare(Sheet, Sheet.Soil, P - Wander * SoilWander) : 0.30f;
				Soil += Temper.Soil + 0.18f * Cloud(P, 820.f * Temper.Clump, Temper.Drift[2]) + 0.08f * Cloud(P, 250.f, Temper.Drift[4]);
				Soil += Temper.Lean * Lean * (0.45f + Cloud(P, 430.f, Temper.Drift[3]));
				if (bPath) { Soil -= 0.07f * Room; }                    // the middle of a way is trodden clean

				const float AtShore = 1.f - FMath::Clamp(FMath::Abs(Shore - 0.42f) * 3.f, 0.f, 1.f);
				float Growth = 0.30f + Temper.Growth + 0.34f * Cloud(P, 640.f * Temper.Clump, Temper.Drift[5]) + 0.12f * Cloud(P, 210.f, Temper.Drift[6]);
				Growth += Temper.Lean * Lean + 0.14f * AtShore - 0.30f * FMath::Clamp((Shore - 0.6f) * 4.f, 0.f, 1.f);
				if (bPath) { Growth -= 0.10f * Room; }

				Out[Y * Across + X] = FColor(ToByte(Soil), ToByte(Growth), ToByte(Shore), ToByte(Room));
			}
		}
	}
}

// ---------------------------------------------------------------- One floor

bool UGloamGroundSkin::Begin(const FGloamLayout& Plan, EGloamBiome InBiome, int32 Seed, const TMap<FIntPoint, FName>& Tiles, const TArray<bool>& Wet)
{
	using namespace GloamGroundSkins;
	Clear();
	Biome = InBiome;
	const EGloamBiome Kit = GloamAtlas::Stone(Biome);
	const FString Probe = FString::Printf(TEXT("/Game/Materials/MI_%s_G_%s"), Kit == EGloamBiome::DrownedHalls ? TEXT("Slate") : Kit == EGloamBiome::KelpGardens ? TEXT("Basalt")
		: Kit == EGloamBiome::BoilerDeeps ? TEXT("Rust") : Kit == EGloamBiome::GlassReef ? TEXT("Coral") : Kit == EGloamBiome::StarVault ? TEXT("Starstone")
		: Kit == EGloamBiome::InkArchive ? TEXT("Wood") : Kit == EGloamBiome::Town ? TEXT("Slate") : Kit == EGloamBiome::Maw ? TEXT("Coral")
		: Kit == EGloamBiome::Salt ? TEXT("Shell") : Kit == EGloamBiome::Rootwell ? TEXT("Silt") : TEXT("Steel"), SetOf(Biome));
	if (!FPackageName::DoesPackageExist(Probe))
	{
		UE_LOG(LogGloam, Warning, TEXT("Gloam.Trial.Ground: %s is missing, so the old tiles stay. Run Tools/ue_import.py with GLOAM_STEPS=ground"), *Probe);
		return false;
	}

	const double Began = FPlatformTime::Seconds();
	const int32 Count = Plan.Width * Plan.Height;
	if (Count <= 0 || Plan.Cells.Num() != Count) { return false; }
	FSheet Sheet;
	Sheet.Width = Plan.Width;
	Sheet.Height = Plan.Height;
	Sheet.bLaidSoil = LaysSoil(Biome);
	Sheet.Open.Init(0, Count);
	Sheet.Wall.Init(0, Count);
	Sheet.Path.Init(0, Count);
	Sheet.Soil.Init(0, Count);
	Sheet.Water.Init(0, Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FIntPoint At(Index % Plan.Width, Index / Plan.Width);
		Sheet.Open[Index] = Plan.IsOpen(At) ? 1 : 0;
		Sheet.Wall[Index] = Plan.Cells[Index] == EGloamCell::Void ? 1 : 0;
		Sheet.Path[Index] = Plan.Cells[Index] == EGloamCell::Passage ? 1 : 0;
		Sheet.Water[Index] = Wet.IsValidIndex(Index) && Wet[Index] ? 1 : 0;
		const FName* Tile = Tiles.Find(At);
		Sheet.Soil[Index] = Tile && TileFor(Biome, *Tile, At) != *Tile ? 1 : 0;
	}
	Temper = GloamGroundSkinLocal::AtPort(InBiome, Seed);
	TArray<FColor> Picture;
	Paint(Sheet, Temper, Picture);

	UTexture2D* Made = UTexture2D::CreateTransient(Plan.Width * Dots, Plan.Height * Dots, PF_B8G8R8A8);
	if (!Made || !Made->GetPlatformData() || Made->GetPlatformData()->Mips.Num() == 0) { return false; }
	Made->SRGB = false;
	Made->Filter = TF_Bilinear;
	Made->AddressX = TA_Clamp;
	Made->AddressY = TA_Clamp;
	Made->NeverStream = true;
	FByteBulkData& Raw = Made->GetPlatformData()->Mips[0].BulkData;
	FMemory::Memcpy(Raw.Lock(LOCK_READ_WRITE), Picture.GetData(), static_cast<SIZE_T>(Picture.Num()) * sizeof(FColor));
	Raw.Unlock();
	Made->UpdateResource();
	Map = Made;
	Span = FVector2f(Plan.Width * GloamConst::CellSize, Plan.Height * GloamConst::CellSize);
	PaintMs = static_cast<float>((FPlatformTime::Seconds() - Began) * 1000.0);
	UE_LOG(LogGloam, Log, TEXT("Ground skin: %s"), *Report());
	return true;
}

UMaterialInstanceDynamic* UGloamGroundSkin::SkinFor(const FString& Slot)
{
	if (const TObjectPtr<UMaterialInstanceDynamic>* Known = Skins.Find(Slot)) { return Known->Get(); }
	const FString Name = FString::Printf(TEXT("MI_%s_G_%s"), *Slot, GloamGroundSkins::SetOf(Biome));
	const FString Package = TEXT("/Game/Materials/") + Name;
	UMaterialInterface* Found = FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	UMaterialInstanceDynamic* Made = Found ? UMaterialInstanceDynamic::Create(Found, this) : nullptr;
	if (Made)
	{
		if (const auto* Region = GloamAtlas::Find(Biome))
		{
			FLinearColor Base;
			if (Found->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Tint")), Base))
			{
				Made->SetVectorParameterValue(TEXT("Tint"), GloamGroundSkinLocal::Wash(Base, Region->Lamp, .095f));
			}
			if (Found->GetVectorParameterValue(FMaterialParameterInfo(TEXT("WaterTint")), Base))
			{
				Made->SetVectorParameterValue(TEXT("WaterTint"), GloamGroundSkinLocal::Wash(Base, Region->Glow, .22f));
			}
		}
		Made->SetTextureParameterValue(TEXT("GroundMap"), Map);
		Made->SetVectorParameterValue(TEXT("MapFrame"), FLinearColor(1.f / Span.X, 1.f / Span.Y, 0.5f, 0.5f));
		Made->SetVectorParameterValue(TEXT("Shift"), FLinearColor(Temper.Shift.X, Temper.Shift.Y, 0.f, 0.f));
		Made->SetVectorParameterValue(TEXT("SoilShift"), Temper.SoilShift);
		Made->SetVectorParameterValue(TEXT("GrowShift"), Temper.GrowShift);
		Made->SetScalarParameterValue(TEXT("EdgeDark"), EdgeDark);
	}
	else { UE_LOG(LogGloam, Log, TEXT("Ground skin: no %s, so this part of the tiles keeps its own look (floors of houses and other lands do)"), *Name); }
	Skins.Add(Slot, Made);
	return Made;
}

void UGloamGroundSkin::Dress(UPrimitiveComponent& Part)
{
	if (!IsUsed()) { return; }
	for (int32 Index = 0; Index < Part.GetNumMaterials(); ++Index)
	{
		const FString Slot = GloamGroundSkinLocal::SlotOf(Part.GetMaterial(Index));
		if (Slot.IsEmpty()) { continue; }                       // a stand-in, or glowing glass
		if (UMaterialInstanceDynamic* Skin = SkinFor(Slot)) { Part.SetMaterial(Index, Skin); }
	}
}

void UGloamGroundSkin::SetEdgeDark(float Share)
{
	EdgeDark = Share;
	for (const TPair<FString, TObjectPtr<UMaterialInstanceDynamic>>& Skin : Skins)
	{
		if (Skin.Value) { Skin.Value->SetScalarParameterValue(TEXT("EdgeDark"), Share); }
	}
}

// Each step into water leaves one ring; the material lets it run out and fade by the clock.
void UGloamGroundSkin::Follow(const FVector& Feet, bool bInWater)
{
	using namespace GloamGroundSkinLocal;
	if (!IsUsed() || !bInWater || FVector::DistSquared2D(Feet, LastRing) < FMath::Square(78.0)) { return; }
	const UWorld* World = GetWorld();
	if (!World) { return; }
	LastRing = Feet;
	static const FName Names[Rings] = { TEXT("RingA"), TEXT("RingB"), TEXT("RingC") };
	const FLinearColor Ring(static_cast<float>(Feet.X), static_cast<float>(Feet.Y), static_cast<float>(World->GetTimeSeconds()), 1.f);
	for (const TPair<FString, TObjectPtr<UMaterialInstanceDynamic>>& Skin : Skins)
	{
		if (Skin.Value) { Skin.Value->SetVectorParameterValue(Names[NextRing], Ring); }
	}
	NextRing = (NextRing + 1) % Rings;
}

void UGloamGroundSkin::Clear()
{
	Map = nullptr;
	Skins.Empty();
	LastRing = FVector::ZeroVector;
	NextRing = 0;
}

FString UGloamGroundSkin::Report() const
{
	if (!IsUsed()) { return TEXT("not used"); }
	return FString::Printf(TEXT("%s, picture %d x %d painted in %.1f ms, soil %+.2f, growth %+.2f, at the walls %.2f, patches x %.2f"), GloamGroundSkins::SetOf(Biome),
		Map->GetSizeX(), Map->GetSizeY(), PaintMs, Temper.Soil, Temper.Growth, Temper.Lean, Temper.Clump);
}

// ---------------------------------------------------------------- The builder's part of it

void AGloamFloorBuilder::LayTiles()
{
	bSkinnedFor = GloamGroundSkins::IsOn();
	bool bSkin = false;
	if (bSkinnedFor && !bHome)
	{
		if (!Skin) { Skin = NewObject<UGloamGroundSkin>(this); }
		TMap<FIntPoint, FName> Tiles;
		for (const FLaidTile& One : Laid) { Tiles.Add(One.Cell, One.Tile); }
		bSkin = Skin->Begin(Plan, Biome, Facts.Seed, Tiles, Wet);
		Skin->SetEdgeDark(GloamRoomLights::IsOn() ? GloamRoomLights::EdgeDark : 0.12f);
	}
	TArray<FIntPoint> Puddles;
	for (const FLaidTile& One : Laid)
	{
		if (GloamSaltStair::OwnsTile(One.Cell)) { continue; }        // thin crust: AGloamSaltStair lays it, because it breaks
		const int32 Nook = NookOf(One.Cell);
		PlaceNook = Nook != INDEX_NONE && !Nooks[Nook].bOpen ? Nook : INDEX_NONE;
		Place(bSkin ? GloamGroundSkins::TileFor(Biome, One.Tile, One.Cell) : One.Tile, Facts.CellToWorld(One.Cell), One.Yaw);
		if (IsWet(One.Cell)) { Puddles.Add(One.Cell); }
	}
	PlaceNook = INDEX_NONE;
	if (bSkin) { return; }                                      // the ground has its own water
	const int32 Before = Pieces.Num();
	AddWater(Puddles, GloamGroundSkinLocal::PuddleHeight, 1.f);
	if (Pieces.Num() > Before) { GroundSets.Add(Pieces.Last()); }
}

void AGloamFloorBuilder::Flood(const TArray<FIntPoint>& Cells)
{
	TArray<FIntPoint> Fresh;
	for (const FIntPoint& Cell : Cells)
	{
		if (!Plan.IsOpen(Cell) || IsWet(Cell)) { continue; }
		Wet[Facts.ToIndex(Cell)] = true;
		Ground[Facts.ToIndex(Cell)] = EGloamSurface::Water;
		Fresh.Add(Cell);
	}
	AddWater(Fresh, GloamGroundSkinLocal::PuddleHeight, 1.f);
}

// The trials can be switched while a floor stands, so that old and new are seen from the same place.
void AGloamFloorBuilder::WatchTrials()
{
	if (Stage != EStage::Done || Laid.Num() == 0 || bHome) { return; }
	if (bSkinnedFor != GloamGroundSkins::IsOn())
	{
		for (const TObjectPtr<USceneComponent>& Set : GroundSets)
		{
			if (!Set) { continue; }
			Pieces.Remove(Set);
			for (FNookState& Nook : Nooks) { Nook.Hidden.Remove(Set.Get()); }
			Set->DestroyComponent();
		}
		GroundSets.Empty();
		if (Skin) { Skin->Clear(); }
		LayTiles();
		for (FBatch& Batch : Batches) { FlushOne(Batch); }
		Batches.Empty();
	}
	if (RoomLights && RoomLights->IsStale())
	{
		RoomLights->Apply(*this, *Base);
		if (Skin) { Skin->SetEdgeDark(GloamRoomLights::IsOn() ? GloamRoomLights::EdgeDark : 0.12f); }
		SendLamps();
	}
}

// ---------------------------------------------------------------- Commands

#if !UE_BUILD_SHIPPING
namespace GloamGroundSkinLocal
{
	// Places to look at, the same ones whether the trials are on or off.
	void SpotCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Hero = AGloamWizard::Find(World);
		TActorIterator<AGloamFloorBuilder> Builder(World);
		if (!Mode || !Hero || !Builder || !Mode->IsFloorReady()) { return; }
		const FString What = Args.Num() > 0 ? Args[0].ToLower() : FString();
		const int32 Which = Args.Num() > 1 ? FMath::Max(0, FCString::Atoi(*Args[1])) : 0;
		const FGloamFloorInfo& Facts = Mode->GetFloorInfo();
		TArray<FVector> Found;
		if (What == TEXT("bright"))
		{
			if (const UGloamRoomLight* Lights = Builder->GetRoomLights())
			{
				for (const GloamRoomLights::FRoom& Room : Lights->Rooms())
				{
					// From the camera's side, so that the bright thing is ahead.
					if (Room.bFocus) { Found.Add(Room.Focus.At - FVector(300.0, 300.0, 0.0)); }
				}
			}
		}
		else if (What == TEXT("shore") || What == TEXT("soil"))
		{
			const bool bShore = What == TEXT("shore");
			auto Kind = [&](const FIntPoint& C) { return bShore ? (Builder->IsWet(C) ? 1 : 0) : GloamIndex(Mode->SurfaceAt(Facts.CellToWorld(C))); };
			for (int32 Index = 0; Index < Facts.Cells.Num(); ++Index)
			{
				const FIntPoint C(Index % Facts.Width, Index / Facts.Width);
				if (Facts.Cells[Index] != EGloamCell::Room || (Builder->IsWet(C) && !bShore)) { continue; }
				int32 Other = 0;
				for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) })
				{
					if (Facts.IsOpen(C + Way) && Kind(C + Way) != Kind(C) && (bShore || !Builder->IsWet(C + Way))) { ++Other; }
				}
				if (Other > 0 && !Builder->IsWet(C)) { Found.Add(Facts.CellToWorld(C)); }
			}
		}
		else { UE_LOG(LogGloam, Display, TEXT("Gloam.Trial.Spot shore|soil|bright [which, from 0]")); return; }

		Found.RemoveAll([Mode](const FVector& At) { return !Mode->IsWalkable(At); });
		const FVector Start = Facts.CellToWorld(Facts.Start);
		Found.Sort([&Start](const FVector& A, const FVector& B) { return FVector::DistSquared2D(A, Start) < FVector::DistSquared2D(B, Start); });
		if (Found.Num() == 0) { UE_LOG(LogGloam, Display, TEXT("Gloam.Trial.Spot: this floor has no %s"), *What); return; }
		// Neighbours look alike, so every fifth of a border.
		FVector Goal = Found[(What == TEXT("bright") ? Which : Which * 5) % Found.Num()];
		Goal.Z = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		Hero->TeleportTo(Goal, Hero->GetActorRotation(), false, true);
		UE_LOG(LogGloam, Display, TEXT("Gloam.Trial.Spot: %s %d of %d at %s"), *What, Which, Found.Num(), *Goal.ToCompactString());
	}

	void SkinReportCommand(const TArray<FString>& Args, UWorld* World)
	{
		TActorIterator<AGloamFloorBuilder> Builder(World);
		if (!Builder) { return; }
		UE_LOG(LogGloam, Display, TEXT("Ground: %s"), Builder->GetSkin() ? *Builder->GetSkin()->Report() : TEXT("not used"));
		UE_LOG(LogGloam, Display, TEXT("Light: %s"), Builder->GetRoomLights() ? *Builder->GetRoomLights()->Report() : TEXT("not used"));
	}

	FAutoConsoleCommandWithWorldAndArgs SpotConsole(TEXT("Gloam.Trial.Spot"), TEXT("Moves the hero to a border of water or soil, or before a bright thing: Gloam.Trial.Spot shore|soil|bright [which]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpotCommand));
	FAutoConsoleCommandWithWorldAndArgs SkinReportConsole(TEXT("Gloam.Trial.Looks"), TEXT("Logs what this floor's ground and light were rolled as"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SkinReportCommand));
}
#endif

// ---------------------------------------------------------------- Tests
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Ground; Quit" -nullrhi

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

namespace GloamGroundSkinLocal
{
	GloamGroundSkins::FSheet SheetOf(const FGloamLayout& Plan, FRandomStream& Dice)
	{
		GloamGroundSkins::FSheet Sheet;
		Sheet.Width = Plan.Width;
		Sheet.Height = Plan.Height;
		for (int32 Index = 0; Index < Plan.Cells.Num(); ++Index)
		{
			const FIntPoint At(Index % Plan.Width, Index / Plan.Width);
			Sheet.Open.Add(Plan.IsOpen(At) ? 1 : 0);
			Sheet.Wall.Add(Plan.Cells[Index] == EGloamCell::Void ? 1 : 0);
			Sheet.Path.Add(Plan.Cells[Index] == EGloamCell::Passage ? 1 : 0);
			Sheet.Soil.Add(Dice.FRand() < 0.2f ? 1 : 0);
			Sheet.Water.Add(0);
		}
		for (const FGloamRoom& Room : Plan.Rooms)
		{
			if (Dice.FRand() < 0.4f) { for (const FIntPoint& C : Room.Cells) { Sheet.Water[C.Y * Plan.Width + C.X] = 1; } }
		}
		return Sheet;
	}
}

// What is seen as water must be what counts as water, but for a hand's breadth more than the wander.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamGroundShoreTest, "Gloamdelve.Ground.WaterIsWhereItCounts",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamGroundShoreTest::RunTest(const FString& Parameters)
{
	using namespace GloamGroundSkins;
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		FRandomStream Dice(Seed);
		const FGloamLayout Plan = GloamLayouts::Make(Seed, Seed % 2 ? EGloamFloorStyle::Rings : EGloamFloorStyle::Galleries, 1 + Seed);
		const FSheet Sheet = GloamGroundSkinLocal::SheetOf(Plan, Dice);
		const FTemper Temper = Roll(Seed);
		TArray<FColor> Picture;
		Paint(Sheet, Temper, Picture);
		TArray<FColor> Again;
		Paint(Sheet, Roll(Seed), Again);
		TestTrue(TEXT("The same seed paints the same ground"), Picture == Again);
		int32 Wrong = 0;
		for (int32 Index = 0; Index < Picture.Num(); ++Index)
		{
			const int32 X = Index % (Sheet.Width * Dots);
			const int32 Y = Index / (Sheet.Width * Dots);
			const int32 Cell = (Y / Dots) * Sheet.Width + X / Dots;
			if (!Sheet.Open[Cell]) { continue; }
			const FVector2f P((X + 0.5f) * 100.f, (Y + 0.5f) * 100.f);
			const float True = GloamGroundSkinLocal::BorderShare(Sheet, Sheet.Water, P);
			const float Seen = Picture[Index].B / 255.f;
			// In a corner behind a wall both distances change at once, hence twice the wander.
			const float Slack = 2.f * ShoreWander / (2.f * Reach) + 0.02f;
			if (FMath::Abs(True - Seen) > Slack || (True > 0.5f + Slack && Seen < 0.5f) || (True < 0.5f - Slack && Seen > 0.5f)) { ++Wrong; }
		}
		TestEqual(FString::Printf(TEXT("Seed %d: dots with water in the wrong place"), Seed), Wrong, 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamGroundAtlasTest, "Gloamdelve.Ground.Atlas",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamGroundAtlasTest::RunTest(const FString& Parameters)
{
	using namespace GloamGroundSkins;
	using GloamGroundSkinLocal::AtPort;
	constexpr int32 Seed = 4639;
	FRandomStream Dice(Seed);
	const FGloamLayout Plan = GloamLayouts::Make(Seed, EGloamFloorStyle::Galleries, 182);
	const FSheet Sheet = GloamGroundSkinLocal::SheetOf(Plan, Dice);
	TArray<FColor> Reference;
	Paint(Sheet, Roll(Seed), Reference);
	TArray<FColor> Actual;
	TArray<FTemper> Distinct;
	for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index)
	{
		const auto Biome = static_cast<EGloamBiome>(Index);
		const FTemper Temper = AtPort(Biome, Seed);
		Paint(Sheet, Temper, Actual);
		if (Index < GloamAtlas::OldRegions)
		{
			TestTrue(TEXT("Earlier regions retain their ground"), Reference == Actual);
			continue;
		}
		TestFalse(TEXT("Each new port has its own soil and vegetation tints"), Distinct.ContainsByPredicate([&](const FTemper& Other)
		{
			return Temper.GrowShift.Equals(Other.GrowShift, .0001f) && Temper.SoilShift.Equals(Other.SoilShift, .0001f);
		}));
		const FLinearColor Water(.02f, .08f, .11f, .71f);
		const auto* Region = GloamAtlas::Find(Biome);
		if (!Region) { AddError(TEXT("Missing port")); return false; }
		const auto Tinted = GloamGroundSkinLocal::Wash(Water, Region->Glow, .22f);
		TestTrue(TEXT("Wet stone retains opacity and mean brightness"), FMath::IsNearlyEqual(Water.A, Tinted.A) &&
			FMath::IsNearlyEqual(Water.R + Water.G + Water.B, Tinted.R + Tinted.G + Tinted.B, .00001f));
		Distinct.Add(Temper);
		for (int32 I = 0; I < Actual.Num(); ++I)
		{
			if (Reference[I].B != Actual[I].B || Reference[I].A != Actual[I].A)
			{
				AddError(TEXT("Decorative paint moved a shoreline or a wall"));
				return false;
			}
		}
		const FTemper Again = AtPort(Biome, Seed);
		TestTrue(TEXT("The same floor retains its patina"), Temper.GrowShift == Again.GrowShift && Temper.SoilShift == Again.SoilShift);
	}
	TestEqual(TEXT("Every region in the extended chart has a palette"), Distinct.Num(), GloamAtlas::NewRegions);
	TestTrue(TEXT("Whale Road uses the Halls' original tile vocabulary"),
		TileFor(EGloamBiome::WhaleRoad, TEXT("SM_FloorSilt"), FIntPoint(1, 2)) ==
		TileFor(EGloamBiome::DrownedHalls, TEXT("SM_FloorSilt"), FIntPoint(1, 2)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamGroundTileTest, "Gloamdelve.Ground.Tiles",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamGroundTileTest::RunTest(const FString& Parameters)
{
	using namespace GloamGroundSkins;
	TestTrue(TEXT("Slate is a tile"), IsTile(TEXT("SM_FloorSlate")) && IsTile(TEXT("SM_Star_FloorAlt")));
	TestFalse(TEXT("A wall is none"), IsTile(TEXT("SM_WallSlate")) || IsTile(TEXT("SM_Moor_Raft")));
	TestTrue(TEXT("Mud gives way to stone"), TileFor(EGloamBiome::KelpGardens, TEXT("SM_Kelp_FloorAlt"), FIntPoint(3, 4)) == FName(TEXT("SM_Kelp_Floor")));
	TestTrue(TEXT("A dial stays"), TileFor(EGloamBiome::StarVault, TEXT("SM_Star_FloorAlt"), FIntPoint(3, 4)) == FName(TEXT("SM_Star_FloorAlt")));
	TestTrue(TEXT("Silt gives way in the halls"), TileFor(EGloamBiome::DrownedHalls, TEXT("SM_FloorSilt"), FIntPoint(1, 2)) != FName(TEXT("SM_FloorSilt")));
	int32 Alike = 0;
	for (int32 Seed = 1; Seed < 200; ++Seed) { Alike += Roll(Seed).Shift.Equals(Roll(Seed + 1).Shift, 1.f) ? 1 : 0; }
	TestEqual(TEXT("Neighboring floors that have the same ground"), Alike, 0);
	return true;
}
#endif
