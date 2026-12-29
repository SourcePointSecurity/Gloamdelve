#include "GloamWaterSkin.h"
#include "Rules/GloamAtlas.h"

#include "Gloamdelve.h"
#include "GloamCreature.h"
#include "GloamFloorBuilder.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamGroundSkin.h"
#include "GloamWaters.h"
#include "GloamWizard.h"
#include "Rules/GloamQuality.h"
#include "Rules/GloamReactions.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"

namespace GloamWaterSkinLocal
{
	TAutoConsoleVariable<int32> WaterSwitch(TEXT("Gloam.Look.Water"), 1,
		TEXT("1: water with depth, refraction, foam, flow, ripples and wet footprints. 0: the old water. Changes the floor you stand on at once"));

	constexpr float PondZ = 5.f;                // as in the floor builder: water that is waded through
	constexpr float DeepBelow = -20.f;
	constexpr int32 SortUnder = -20;            // under every mark on the floor: scars begin at -12, warnings lie at 0
	constexpr int32 MostDrops = 16;             // one step; the shader has as many places
	constexpr int32 MostQueued = 96;
	constexpr int32 FilmPlaces = 8;             // the shader has as many
	constexpr int32 MostFilms = 24;
	constexpr int32 MostSteps = 5;              // within one frame
	constexpr float WaveSpeed = 220.f;          // cm/s. The hero runs at 520, so he leaves a wedge behind him
	constexpr float DrySeconds = 8.f;
	constexpr float FoamSeconds = 1.1f;
	constexpr float SleepAfter = 28.f;
	constexpr float FilmFade = 0.33f;
	constexpr float LookEvery = 0.5f;
	constexpr int32 MapDots = GloamGroundSkins::Dots;
	const TCHAR* const Folder = TEXT("/Game/Materials/");

	// The height field at each level. Its waves must stay slower than 0.7 of a dot in a step.
	struct FSheetPlan
	{
		int32 Dots;
		float Span;                             // cm
		float Seconds;                          // of one step
	};
	constexpr FSheetPlan Plans[3] = {
		{ 1088, 5760.f, 1.f / 60.f },
		{ 1152, 3456.f, 1.f / 120.f },
		{ 1536, 4096.f, 1.f / 120.f }
	};

	// Five-point 2D stencil. A CFL ratio above 1/sqrt(2) makes even a still pool explode.
	constexpr bool StableField(FSheetPlan Plan)
	{
		return Plan.Dots >= 1080 && Plan.Dots % 16 == 0 && Plan.Dots <= 1536
			&& Plan.Seconds > 0.f && WaveSpeed * Plan.Seconds * Plan.Dots < 0.7f * Plan.Span;
	}
	static_assert(StableField(Plans[0]) && StableField(Plans[1]) && StableField(Plans[2]), "Check the ripple sheet resolution, step size and span");

	// How the water of a region looks. Absorb: how fast each colour is lost in a metre.
	struct FTone
	{
		FLinearColor Murk;                      // what the depth shows; A: light of its own
		FLinearColor Absorb;                    // A: cm that shallow water seems deep
		FLinearColor Foam;                      // A: how much of it
		FLinearColor Move;                      // height of the small waves, cm/s of the flow, lines of light on the bed, ice at the shore
	};
	const FTone& ToneOf(EGloamBiome Biome, bool bHome)
	{
		static const FTone Tones[] =
		{
			// Drowned Halls: cold teal.
			{ FLinearColor(0.020f, 0.085f, 0.095f, 0.020f), FLinearColor(3.2f, 1.10f, 0.95f, 40.f), FLinearColor(0.60f, 0.72f, 0.70f, 0.85f), FLinearColor(0.20f, 20.f, 0.75f, 0.f) },
			// Kelp Gardens: green and full of life.
			{ FLinearColor(0.022f, 0.095f, 0.042f, 0.020f), FLinearColor(2.7f, 0.85f, 1.90f, 46.f), FLinearColor(0.60f, 0.76f, 0.55f, 0.80f), FLinearColor(0.17f, 15.f, 0.95f, 0.f) },
			// Boiler Deeps: rusty and warm.
			{ FLinearColor(0.090f, 0.042f, 0.016f, 0.010f), FLinearColor(1.1f, 2.10f, 3.60f, 34.f), FLinearColor(0.70f, 0.60f, 0.48f, 0.90f), FLinearColor(0.24f, 22.f, 0.40f, 0.f) },
			// Glass Reef: clear blue with a lot of light on the bed.
			{ FLinearColor(0.030f, 0.060f, 0.150f, 0.030f), FLinearColor(2.3f, 1.30f, 0.45f, 44.f), FLinearColor(0.70f, 0.72f, 0.88f, 0.75f), FLinearColor(0.18f, 16.f, 1.25f, 0.f) },
			// Star Vault: dark and very still.
			{ FLinearColor(0.012f, 0.026f, 0.090f, 0.030f), FLinearColor(2.6f, 1.80f, 0.70f, 38.f), FLinearColor(0.62f, 0.68f, 0.86f, 0.60f), FLinearColor(0.08f, 8.f, 0.45f, 0.f) },
			// Ink Archive: ink, which hides the floor and shines blue where it moves.
			{ FLinearColor(0.006f, 0.007f, 0.020f, 0.012f), FLinearColor(11.f, 10.f, 6.50f, 40.f), FLinearColor(0.10f, 0.12f, 0.42f, 0.90f), FLinearColor(0.10f, 9.f, 0.f, 0.f) },
			// Frosted Pumps: pale, with ice along the shore.
			{ FLinearColor(0.045f, 0.110f, 0.140f, 0.020f), FLinearColor(2.1f, 0.85f, 0.60f, 36.f), FLinearColor(0.74f, 0.82f, 0.86f, 0.80f), FLinearColor(0.10f, 9.f, 0.55f, 0.85f) },
			// Bellglass Town: a clear canal, sea green, with sunlight on its bed.
			{ FLinearColor(0.018f, 0.082f, 0.078f, 0.024f), FLinearColor(2.4f, 0.80f, 0.90f, 46.f), FLinearColor(0.76f, 0.76f, 0.70f, 0.75f), FLinearColor(0.15f, 14.f, 1.10f, 0.f) },
			// The Sleeper: warm milky brine that hardly moves.
			{ FLinearColor(0.095f, 0.060f, 0.046f, 0.018f), FLinearColor(1.2f, 1.90f, 2.20f, 38.f), FLinearColor(0.80f, 0.70f, 0.64f, 0.70f), FLinearColor(0.09f, 7.f, 0.40f, 0.f) },
			// The Salt Stair: a hand of brine over white ground, turquoise and still.
			{ FLinearColor(0.060f, 0.270f, 0.250f, 0.026f), FLinearColor(1.8f, 0.42f, 0.46f, 30.f), FLinearColor(0.90f, 0.92f, 0.90f, 0.85f), FLinearColor(0.07f, 6.f, 1.20f, 0.f) },
			// The Rootwell: brown and deep, with hardly a wave.
			{ FLinearColor(0.016f, 0.036f, 0.042f, 0.012f), FLinearColor(2.2f, 1.80f, 2.60f, 48.f), FLinearColor(0.50f, 0.52f, 0.42f, 0.60f), FLinearColor(0.08f, 7.f, 0.30f, 0.f) },
		};
		static_assert(UE_ARRAY_COUNT(Tones) == GloamAtlas::OldRegions, "One base water type for each geological kit");
		// The sea round the Mooring: nearly black, with long waves.
		static const FTone Sea = { FLinearColor(0.004f, 0.017f, 0.028f, 0.006f), FLinearColor(2.4f, 1.10f, 0.80f, 40.f), FLinearColor(0.52f, 0.62f, 0.68f, 0.75f), FLinearColor(0.30f, 26.f, 0.f, 0.f) };
		if (bHome) { return Sea; }
		if (!GloamAtlas::IsDeep(Biome)) { return Tones[FMath::Clamp(GloamIndex(Biome), 0, GloamAtlas::OldRegions - 1)]; }
		static const TArray<FTone> DeepWater = []()
		{
			TArray<FTone> Out;
			Out.Reserve(GloamAtlas::NewRegions);
			for (int32 Id = GloamAtlas::OldRegions; Id < GloamCount<EGloamBiome>(); ++Id)
			{
				const GloamAtlas::FLand& Land = *GloamAtlas::Find(static_cast<EGloamBiome>(Id));
				const FTone& Other = Tones[GloamIndex(Land.Guest)];
				FTone& Water = Out.Add_GetRef(Tones[GloamIndex(Land.Stone)]);
				Water.Murk = FMath::Lerp(Water.Murk, Land.Mist * 2.5f, 0.45f);
				Water.Murk.A = Land.Biome == EGloamBiome::LastLight ? 0.074f : 0.024f;
				Water.Absorb = FMath::Lerp(Water.Absorb, Other.Absorb, 0.25f);
				Water.Foam = FMath::Lerp(Other.Foam, Land.Glow, 0.25f);
				Water.Move = FMath::Lerp(Water.Move, Other.Move, 0.33f);
				Water.Move.A = Land.Weather == EGloamWeather::Snow ? 0.88f : 0.f;
				if (Land.Weather == EGloamWeather::Storm) { Water.Move.R = 0.32f; Water.Move.G = 30.f; }
				if (Land.Biome == EGloamBiome::TarWharf)
				{
					Water.Murk = FLinearColor(0.011f, 0.006f, 0.014f, 0.008f);
					Water.Absorb = FLinearColor(8.f, 11.f, 8.f, 36.f);
					Water.Move = FLinearColor(0.06f, 5.f, 0.06f, 0.f);
				}
			}
			return Out;
		}();
		return DeepWater[GloamIndex(Biome) - GloamAtlas::OldRegions];
	}

	UMaterialInterface* LoadPart(const TCHAR* Name)
	{
		const FString Package = FString(Folder) + Name;
		return FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	}

	const FName& DropName(int32 Index)
	{
		static const TArray<FName> Names = []()
		{
			TArray<FName> Made;
			for (int32 One = 0; One < MostDrops; ++One) { Made.Add(FName(*FString::Printf(TEXT("Drop%d"), One))); }
			return Made;
		}();
		return Names[Index];
	}

	const FName& FilmName(int32 Index)
	{
		static const TArray<FName> Names = []()
		{
			TArray<FName> Made;
			for (int32 One = 0; One < FilmPlaces; ++One) { Made.Add(FName(*FString::Printf(TEXT("Film%d"), One))); }
			return Made;
		}();
		return Names[Index];
	}

	// These do not touch the water they pass over.
	bool Hovers(EGloamFoeKind Kind) { return Kind == EGloamFoeKind::CinderMoth || Kind == EGloamFoeKind::StarOwl || Kind == EGloamFoeKind::InkRay; }

	FVector AroundIt(const FVector& At, float Near, float Far)
	{
		return At + FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * FMath::FRandRange(Near, Far);
	}
}

// ---------------------------------------------------------------- The subsystem

UGloamWaterSkin* UGloamWaterSkin::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGloamWaterSkin>() : nullptr;
}

bool UGloamWaterSkin::IsOn() { return GloamWaterSkinLocal::WaterSwitch.GetValueOnGameThread() != 0; }

TStatId UGloamWaterSkin::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamWaterSkin, STATGROUP_Tickables); }

bool UGloamWaterSkin::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UGloamWaterSkin::Deinitialize()
{
	Forget();
	Stage = nullptr;
	Super::Deinitialize();
}

bool UGloamWaterSkin::IsAwake() const { return bOnFloor && Sheets.Num() == 2 && Stage != nullptr; }

bool UGloamWaterSkin::IsShallowAt(const FIntPoint& Cell) const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return false; }
	const FGloamFloorInfo& Facts = Mode->GetFloorInfo();
	return Facts.InGrid(Cell) && WetCells.IsValidIndex(Facts.ToIndex(Cell)) && WetCells[Facts.ToIndex(Cell)];
}

bool UGloamWaterSkin::IsWaterAt(const FVector& At) const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || !bOnFloor) { return false; }
	const FIntPoint Cell = Mode->GetFloorInfo().WorldToCell(At);
	return IsShallowAt(Cell) || (Lent.Num() > 0 && GloamWaters::IsWetAt(this, At)) || (bAllDeep && !Mode->GetFloorInfo().IsOpen(Cell));
}

FVector UGloamWaterSkin::FocusSpot() const
{
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	return Hero ? Hero->GetActorLocation() : FVector(Corner.X + Span * 0.5, Corner.Y + Span * 0.5, 0.0);
}

// ---------------------------------------------------------------- What it is told

void UGloamWaterSkin::Queue(const FVector2D& At, float Radius, float Strength, float Wait)
{
	if (Drops.Num() >= GloamWaterSkinLocal::MostQueued) { Drops.RemoveAt(0); }
	FDrop& One = Drops.AddDefaulted_GetRef();
	One.At = At;
	One.Radius = Radius;
	One.Strength = Strength;
	One.Wait = Wait;
	Quiet = 0.f;
}

void UGloamWaterSkin::Drop(const UObject* WorldContext, const FVector& At, float Radius, float Strength, float Wait)
{
	UGloamWaterSkin* Water = Get(WorldContext);
	if (!Water || !Water->IsAwake() || !Water->IsWaterAt(At)) { return; }
	if (FVector::DistSquared2D(At, Water->FocusSpot()) > FMath::Square(Water->Span * 0.7)) { return; }
	Water->Queue(FVector2D(At.X, At.Y), FMath::Clamp(Radius, 4.f, 260.f), FMath::Clamp(Strength, -10.f, 10.f), FMath::Max(Wait, 0.f));
}

void UGloamWaterSkin::Wet(const UObject* WorldContext, const FVector& At, float Radius, float Share)
{
	UGloamWaterSkin* Water = Get(WorldContext);
	if (!Water || !Water->IsAwake() || Share <= 0.02f) { return; }
	if (FVector::DistSquared2D(At, Water->FocusSpot()) > FMath::Square(Water->Span * 0.7)) { return; }
	Water->Queue(FVector2D(At.X, At.Y), -FMath::Clamp(Radius, 4.f, 320.f), FMath::Min(Share, 1.f), 0.f);
}

void UGloamWaterSkin::Struck(const UObject* WorldContext, const FVector& At, float Radius, EGloamElement Element, float Force)
{
	UGloamWaterSkin* Water = Get(WorldContext);
	if (!Water || !Water->IsAwake() || At.Z > 330.0 || Radius < 5.f) { return; }
	if (FVector::DistSquared2D(At, Water->FocusSpot()) > FMath::Square(Water->Span * 0.7)) { return; }

	const float Large = FMath::Clamp(Radius / 140.f, 0.35f, 2.f);
	const bool bHit = Water->IsWaterAt(At);
	if (bHit)
	{
		Drop(WorldContext, At, FMath::Clamp(Radius * 0.42f, 20.f, 150.f), FMath::Min(4.6f * Force * Large, 9.f));
		// What was thrown up comes down again.
		const int32 Falls = FMath::Clamp(FMath::RoundToInt32(3.f * Force * Large), 1, 6);
		for (int32 One = 0; One < Falls; ++One)
		{
			Drop(WorldContext, GloamWaterSkinLocal::AroundIt(At, Radius * 0.3f, Radius * 1.1f), FMath::FRandRange(9.f, 18.f), FMath::FRandRange(1.f, 2.4f), FMath::FRandRange(0.22f, 0.6f));
		}
	}
	else
	{
		// Beside the water: the push still arrives.
		for (int32 Side = 0; Side < 4; ++Side)
		{
			Drop(WorldContext, At + FRotator(0.0, 90.0 * Side, 0.0).Vector() * (Radius * 0.75), FMath::Clamp(Radius * 0.25f, 16.f, 80.f), FMath::Min(1.8f * Force * Large, 4.f), 0.05f);
		}
		if (Element == EGloamElement::Brine) { Wet(WorldContext, At, Radius * 0.62f, 0.85f); }
	}

	if (Element == EGloamElement::Volt && bHit)
	{
		LayFilm(WorldContext, EGloamWaterFilm::Live, At, FMath::Clamp(Radius * 1.15f, 90.f, 420.f), 0.75f + 0.25f * Force);
	}
	else if (Element == EGloamElement::Ember)
	{
		for (FFilm& Film : Water->Films)
		{
			if (Film.Kind == EGloamWaterFilm::Ice && FVector2D::DistSquared(Film.At, FVector2D(At.X, At.Y)) < FMath::Square(Film.Radius * 0.6f + Radius)) { Film.Life = FMath::Min(Film.Life, Film.Age + 0.6f); }
		}
		UGloamFx* Fx = bHit && Force * Large > 0.5f ? UGloamFx::Get(WorldContext) : nullptr;
		if (Fx) { Fx->Motes(EGloamMote::Steam, FVector(At.X, At.Y, 14.0), FVector::UpVector, FMath::RoundToInt32(3.f * Large), 90.f, 0.8f, 0.9f); }
	}
}

// A sweep over the water draws a curved furrow.
void UGloamWaterSkin::Swept(const UObject* WorldContext, const FVector& At, const FVector& Facing, float Radius, float Degrees)
{
	const UGloamWaterSkin* Water = Get(WorldContext);
	if (!Water || !Water->IsAwake() || At.Z > 200.0) { return; }
	const double Middle = Facing.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector).Rotation().Yaw;
	const float Half = FMath::Clamp(Degrees, 10.f, 355.f) * 0.5f;
	const int32 Count = FMath::Clamp(FMath::RoundToInt32(Radius * FMath::DegreesToRadians(Half * 2.f) / 70.f), 2, 7);
	for (int32 One = 0; One < Count; ++One)
	{
		const float Part = (One + 0.5f) / Count;
		Drop(WorldContext, At + FRotator(0.0, Middle + FMath::Lerp(-Half, Half, Part), 0.0).Vector() * (Radius * 0.72), 24.f, 1.5f, 0.09f * Part);
	}
}

void UGloamWaterSkin::Stepped(const UObject* WorldContext, const FVector& At, EGloamSurface Surface, float Weight)
{
	UGloamWaterSkin* Water = Get(WorldContext);
	if (!Water || !Water->IsAwake()) { return; }
	const float Heavy = FMath::Clamp(Weight, 0.f, 1.f);
	if (Surface == EGloamSurface::Water)
	{
		Drop(WorldContext, At, 15.f + 14.f * Heavy, 1.1f + 2.6f * Heavy);
		return;
	}
	// Whoever has just been in the water leaves prints.
	FWader* Best = nullptr;
	double BestFar = FMath::Square(130.0);
	for (FWader& Each : Water->Waders)
	{
		const double Far = FVector::DistSquared2D(Each.Last, At);
		if (Each.Wetness > 0.12f && Far < BestFar) { Best = &Each; BestFar = Far; }
	}
	const AGloamCreature* Who = Best ? Best->Who.Get() : nullptr;
	if (!Who) { return; }
	const FVector Way = Who->GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const float Large = FMath::Clamp(Who->GetSimpleCollisionRadius() / 40.f, 0.7f, 2.6f);
	const float Share = FMath::Min(1.f, 0.35f + 0.75f * Best->Wetness);
	Wet(WorldContext, At + Way * (9.0 * Large), 9.f * Large, Share);          // the ball of the foot, then the heel
	Wet(WorldContext, At - Way * (8.0 * Large), 7.f * Large, Share * 0.9f);
}

void UGloamWaterSkin::Rained(const UObject* WorldContext, EGloamMote Kind, const FVector& At, int32 Count, float Speed)
{
	if (Count < 4 || (Kind != EGloamMote::Chip && Kind != EGloamMote::Splinter && Kind != EGloamMote::Coal)) { return; }
	const UGloamWaterSkin* Water = Get(WorldContext);
	if (!Water || !Water->IsAwake()) { return; }
	const float Far = FMath::Clamp(Speed * 0.42f, 40.f, 240.f);
	for (int32 One = FMath::Min(Count / 3, 4); One > 0; --One)
	{
		Drop(WorldContext, GloamWaterSkinLocal::AroundIt(At, Far * 0.3f, Far), FMath::FRandRange(9.f, 16.f), FMath::FRandRange(1.2f, 2.8f), FMath::FRandRange(0.28f, 0.62f));
	}
}

int32 UGloamWaterSkin::LayFilm(const UObject* WorldContext, EGloamWaterFilm Film, const FVector& At, float Radius, float Seconds)
{
	UGloamWaterSkin* Water = Get(WorldContext);
	if (!Water || !Water->IsAwake() || Film >= EGloamWaterFilm::Count || Radius < 5.f || Seconds <= 0.f || !Water->IsWaterAt(At)) { return 0; }
	const FVector2D Flat(At.X, At.Y);
	for (FFilm& Each : Water->Films)
	{
		// The same thing in the same place again: it goes on, and does not begin anew.
		if (Each.Kind == Film && FVector2D::DistSquared(Each.At, Flat) < FMath::Square(Radius * 0.4f) && Each.Radius > Radius * 0.6f)
		{
			Each.Life = FMath::Max(Each.Life, Each.Age + Seconds);
			Each.Radius = FMath::Max(Each.Radius, Radius);
			return Each.Handle;
		}
	}
	if (Water->Films.Num() >= GloamWaterSkinLocal::MostFilms) { Water->Films.RemoveAt(0); }
	FFilm& Made = Water->Films.AddDefaulted_GetRef();
	Water->LastFilm = Water->LastFilm < MAX_int32 ? Water->LastFilm + 1 : 1;
	Made.Handle = Water->LastFilm;
	Made.Kind = Film;
	Made.At = Flat;
	Made.Radius = FMath::Min(Radius, 1600.f);
	Made.Life = Seconds;
	return Made.Handle;
}

void UGloamWaterSkin::EndFilm(const UObject* WorldContext, int32 Handle)
{
	UGloamWaterSkin* Water = Get(WorldContext);
	if (!Water || Handle <= 0) { return; }
	for (FFilm& Each : Water->Films)
	{
		if (Each.Handle == Handle) { Each.Life = FMath::Min(Each.Life, Each.Age + GloamWaterSkinLocal::FilmFade); }
	}
}

UMaterialInstanceDynamic* UGloamWaterSkin::Lend(const UObject* WorldContext, UTexture2D* ShoreMap, float SeemsDeep, float Dark, float FoamShare)
{
	UGloamWaterSkin* Water = Get(WorldContext);
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	if (!Water || !Mode || !ShoreMap || !IsOn() || !FApp::CanEverRender() || !Water->FindParts()) { return nullptr; }
	UMaterialInstanceDynamic* Made = Water->MakeWater(false);
	if (!Made) { return nullptr; }
	const FGloamFloorInfo& Facts = Mode->GetFloorInfo();
	GloamWaterSkinLocal::FTone Tone = GloamWaterSkinLocal::ToneOf(Facts.Biome, Facts.IsMooring());
	if (SeemsDeep > 0.f) { Tone.Absorb.A = SeemsDeep; }
	Tone.Murk = FLinearColor(Tone.Murk.R * Dark, Tone.Murk.G * Dark, Tone.Murk.B * Dark, Tone.Murk.A);
	Tone.Foam.A *= FoamShare;
	Made->SetVectorParameterValue(TEXT("Murk"), Tone.Murk);
	Made->SetVectorParameterValue(TEXT("Absorb"), Tone.Absorb);
	Made->SetVectorParameterValue(TEXT("FoamTint"), Tone.Foam);
	Made->SetTextureParameterValue(TEXT("Shore"), ShoreMap);
	Made->SetScalarParameterValue(TEXT("Awake"), 0.f);
	Water->SendFrame(*Made);
	Water->Lent.RemoveAll([](const TWeakObjectPtr<UMaterialInstanceDynamic>& One) { return !One.IsValid(); });
	Water->Lent.Add(Made);
	return Made;
}

void UGloamWaterSkin::Relook(const UObject* WorldContext)
{
	if (UGloamWaterSkin* Water = Get(WorldContext)) { Water->bRelook = true; }
}

// ---------------------------------------------------------------- Parts

bool UGloamWaterSkin::FindParts()
{
	using namespace GloamWaterSkinLocal;
	if (!bLooked)
	{
		bLooked = true;
		WaterBase = LoadPart(TEXT("M_GloamLiveWater"));
		StepBase = LoadPart(TEXT("M_GloamWaterStep"));
		DampBase = LoadPart(TEXT("M_GloamDamp"));
		Square = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		if (!WaterBase || !StepBase || !DampBase) { UE_LOG(LogGloam, Warning, TEXT("Gloam.Look.Water: materials are missing, so the old water stays. Run Tools/ue_water.py")); }
	}
	return WaterBase && StepBase && DampBase && Square;
}

bool UGloamWaterSkin::BuildStage()
{
	if (IsValid(Stage)) { return true; }
	UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown) { return false; }
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Stage = World->SpawnActor<AActor>(Params);
	if (!Stage) { return false; }
	USceneComponent* Root = NewObject<USceneComponent>(Stage);
	Root->SetMobility(EComponentMobility::Movable);
	Stage->SetRootComponent(Root);
	Root->RegisterComponent();

	DampSkin = UMaterialInstanceDynamic::Create(DampBase, this);
	Damp = NewObject<UDecalComponent>(Stage);
	Damp->SetupAttachment(Root);
	Damp->DecalSize = FVector(40.0, 1280.0, 1280.0);
	Damp->FadeScreenSize = 0.f;
	Damp->SortOrder = -10;                      // under scars and stains
	Damp->SetRelativeLocationAndRotation(FVector(0.0, 0.0, -20.0), FRotator(-90.0, 0.0, 0.0));      // looks straight down; ends 20 cm over the floor
	Damp->SetDecalMaterial(DampSkin);
	Damp->SetVisibility(false);
	Damp->RegisterComponent();

	Mirror = NewObject<UPostProcessComponent>(Stage);
	Mirror->SetupAttachment(Root);
	Mirror->bUnbound = true;
	Mirror->bEnabled = false;
	Mirror->Priority = 1.f;
	Mirror->Settings.bOverride_LumenFrontLayerTranslucencyReflections = true;                       // nothing else is touched
	Mirror->Settings.LumenFrontLayerTranslucencyReflections = true;
	Mirror->RegisterComponent();
	return true;
}

void UGloamWaterSkin::BuildSheets(int32 Wanted)
{
	using namespace GloamWaterSkinLocal;
	Level = FMath::Clamp(Wanted, 0, 2);
	const FSheetPlan& Plan = Plans[Level];
	Span = Plan.Span;
	Sheets.Reset();
	for (int32 One = 0; One < 2; ++One)
	{
		UTextureRenderTarget2D* Made = NewObject<UTextureRenderTarget2D>(this);
		Made->RenderTargetFormat = RTF_RGBA16f;
		Made->ClearColor = FLinearColor::Black;
		Made->bAutoGenerateMips = false;
		Made->bForceLinearGamma = true;
		Made->AddressX = TA_Clamp;
		Made->AddressY = TA_Clamp;
		Made->Filter = TF_Bilinear;
		Made->InitAutoFormat(Plan.Dots, Plan.Dots);
		Made->UpdateResourceImmediate(true);
		Sheets.Add(Made);
	}
	// One instance for each step of a frame, because an instance may not change again before it has been drawn.
	while (StepSkins.Num() < MostSteps) { StepSkins.Add(UMaterialInstanceDynamic::Create(StepBase, this)); }
	Front = 0;
	Owed = 0.f;
	bAsleep = true;
	if (Damp)
	{
		Damp->DecalSize = FVector(40.0, Span * 0.5, Span * 0.5);
		Damp->MarkRenderStateDirty();
	}
}

// ---------------------------------------------------------------- One floor

// Water that is long and narrow runs from one end to the other. Everything else turns slowly by itself.
void UGloamWaterSkin::FindFlow(TArray<FVector2f>& Out) const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FGloamFloorInfo& Facts = Mode->GetFloorInfo();
	const int32 Count = Facts.Width * Facts.Height;
	Out.Init(FVector2f::ZeroVector, Count);
	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	TArray<int32> Steps;
	Steps.Init(INDEX_NONE, Count);
	// Counts the cells from one on, and gives all that hang together, the furthest last.
	auto Walk = [this, &Facts, &Ways, &Steps](int32 From, TArray<int32>& Cells)
	{
		for (const int32 Cell : Cells) { Steps[Cell] = INDEX_NONE; }
		Cells.Reset();
		Cells.Add(From);
		Steps[From] = 0;
		for (int32 Next = 0; Next < Cells.Num(); ++Next)
		{
			const int32 Here = Cells[Next];
			for (const FIntPoint& Way : Ways)
			{
				const FIntPoint To = FIntPoint(Here % Facts.Width, Here / Facts.Width) + Way;
				if (!Facts.InGrid(To)) { continue; }
				const int32 Index = Facts.ToIndex(To);
				if (WetCells[Index] && Steps[Index] == INDEX_NONE)
				{
					Steps[Index] = Steps[Here] + 1;
					Cells.Add(Index);
				}
			}
		}
	};

	TArray<bool> Done;
	Done.Init(false, Count);
	const FVector2D Drift((Facts.Seed % 977) * 0.37, (Facts.Seed % 613) * 0.53);
	for (int32 Start = 0; Start < Count; ++Start)
	{
		if (!WetCells[Start] || Done[Start]) { continue; }
		TArray<int32> Body;
		Walk(Start, Body);
		Walk(Body.Last(), Body);                // from one end now
		const int32 Long = Steps[Body.Last()] + 1;
		const bool bChannel = Long >= 5 && Body.Num() <= 2.7f * Long;
		for (const int32 Cell : Body)
		{
			Done[Cell] = true;
			const FIntPoint At(Cell % Facts.Width, Cell / Facts.Width);
			if (bChannel)
			{
				FVector2f Down = FVector2f::ZeroVector;
				for (const FIntPoint& Way : Ways)
				{
					if (!IsShallowAt(At + Way)) { continue; }
					const float Lower = static_cast<float>(Steps[Facts.ToIndex(At + Way)] - Steps[Cell]);
					Down += FVector2f(static_cast<float>(Way.X), static_cast<float>(Way.Y)) * Lower;
				}
				Out[Cell] = Down.GetSafeNormal() * 0.95f;
			}
			else
			{
				// Along the lines of equal height of a soft noise: it turns and gathers nowhere.
				auto Height = [&Drift](double X, double Y) { return FMath::PerlinNoise2D(FVector2D(X * 0.27, Y * 0.27) + Drift); };
				const FVector2f Turn(Height(At.X, At.Y + 0.5) - Height(At.X, At.Y - 0.5), Height(At.X - 0.5, At.Y) - Height(At.X + 0.5, At.Y));
				Out[Cell] = (Turn * 1.6f).GetClampedToMaxSize(0.45f);
			}
		}
	}
}

// The picture of the floor the shaders read. The painter of the ground skin makes the shore, so that both agree where it wanders.
void UGloamWaterSkin::PaintMap()
{
	using namespace GloamWaterSkinLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FGloamFloorInfo& Facts = Mode->GetFloorInfo();
	const int32 Count = Facts.Width * Facts.Height;
	if (Count <= 0 || Facts.Cells.Num() != Count) { return; }
	const double Began = FPlatformTime::Seconds();

	GloamGroundSkins::FSheet Sheet;
	Sheet.Width = Facts.Width;
	Sheet.Height = Facts.Height;
	Sheet.bLaidSoil = false;
	Sheet.Open.Init(0, Count);
	Sheet.Wall.Init(0, Count);
	Sheet.Path.Init(0, Count);
	Sheet.Soil.Init(0, Count);
	Sheet.Water.Init(0, Count);
	const AGloamWaters* Others = Lent.Num() > 0 ? AGloamWaters::Find(this) : nullptr;       // no shore between two waters
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const bool bOpen = Facts.IsOpen(FIntPoint(Index % Facts.Width, Index / Facts.Width));
		Sheet.Open[Index] = bOpen || bAllDeep ? 1 : 0;
		Sheet.Wall[Index] = !bAllDeep && Facts.Cells[Index] == EGloamCell::Void ? 1 : 0;
		Sheet.Water[Index] = WetCells[Index] || (Others && GloamWaters::IsWet(Others->LieOf(Index))) || (bAllDeep && !bOpen) ? 1 : 0;
	}
	TArray<FColor> Painted;
	GloamGroundSkins::Paint(Sheet, GloamGroundSkins::Roll(Facts.Seed), Painted);
	TArray<FVector2f> Flow;
	FindFlow(Flow);

	const int32 Across = Facts.Width * MapDots;
	const int32 Down = Facts.Height * MapDots;
	if (Painted.Num() != Across * Down) { return; }
	auto FlowAt = [&Flow, &Facts](int32 X, int32 Y) { return Flow[FMath::Clamp(Y, 0, Facts.Height - 1) * Facts.Width + FMath::Clamp(X, 0, Facts.Width - 1)]; };
	auto Pack = [](float Way) { return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(128.f + 127.f * Way), 1, 255)); };       // 128 is still water
	for (int32 Y = 0; Y < Down; ++Y)
	{
		const float CellY = (Y + 0.5f) / MapDots - 0.5f;
		const int32 LowY = FMath::FloorToInt32(CellY);
		for (int32 X = 0; X < Across; ++X)
		{
			const float CellX = (X + 0.5f) / MapDots - 0.5f;
			const int32 LowX = FMath::FloorToInt32(CellX);
			const FVector2f Top = FMath::Lerp(FlowAt(LowX, LowY), FlowAt(LowX + 1, LowY), CellX - LowX);
			const FVector2f Bottom = FMath::Lerp(FlowAt(LowX, LowY + 1), FlowAt(LowX + 1, LowY + 1), CellX - LowX);
			const FVector2f Way = FMath::Lerp(Top, Bottom, CellY - LowY);
			FColor& Dot = Painted[Y * Across + X];
			Dot = FColor(Dot.B, Dot.A, Pack(Way.X), Pack(Way.Y));                 // the painter keeps water in B and the walls in A
		}
	}

	UTexture2D* Made = UTexture2D::CreateTransient(Across, Down, PF_B8G8R8A8);
	if (!Made || !Made->GetPlatformData() || Made->GetPlatformData()->Mips.Num() == 0) { return; }
	Made->SRGB = false;
	Made->Filter = TF_Bilinear;
	Made->AddressX = TA_Clamp;
	Made->AddressY = TA_Clamp;
	Made->NeverStream = true;
	FByteBulkData& Raw = Made->GetPlatformData()->Mips[0].BulkData;
	FMemory::Memcpy(Raw.Lock(LOCK_READ_WRITE), Painted.GetData(), static_cast<SIZE_T>(Painted.Num()) * sizeof(FColor));
	Raw.Unlock();
	Made->UpdateResource();
	Map = Made;
	MapMs = static_cast<float>((FPlatformTime::Seconds() - Began) * 1000.0);
}

UMaterialInstanceDynamic* UGloamWaterSkin::MakeWater(bool bDeep)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(WaterBase, this);
	if (!Made || !Mode) { return Made; }
	const FGloamFloorInfo& Facts = Mode->GetFloorInfo();
	const GloamWaterSkinLocal::FTone& Tone = GloamWaterSkinLocal::ToneOf(Facts.Biome, Facts.IsMooring());
	Made->SetVectorParameterValue(TEXT("Murk"), Tone.Murk);
	Made->SetVectorParameterValue(TEXT("Absorb"), Tone.Absorb);
	Made->SetVectorParameterValue(TEXT("FoamTint"), Tone.Foam);
	Made->SetVectorParameterValue(TEXT("Move"), Tone.Move);
	// Deep water has no shore of its own, but rafts and pads that stand in it. A slow current goes through all of it.
	Made->SetVectorParameterValue(TEXT("Deep"), FLinearColor(bDeep ? 1.f : 0.f, bDeep ? 0.42f : 0.f, bDeep ? -0.28f : 0.f, bAllDeep ? 1.f : 0.f));
	if (Map) { Made->SetTextureParameterValue(TEXT("Shore"), Map); }
	return Made;
}

void UGloamWaterSkin::Dress(AGloamFloorBuilder& Builder)
{
	using namespace GloamWaterSkinLocal;
	static const FName PlaneName(TEXT("Plane"));
	static const FName SeaName(TEXT("SM_Moor_Water"));
	static const FName WaterName(TEXT("MI_Water"));
	static const FName InkName(TEXT("MI_Ink"));
	static const FName NightName(TEXT("MI_Water_Night"));

	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FGloamFloorInfo& Facts = Mode->GetFloorInfo();
	TInlineComponentArray<UInstancedStaticMeshComponent*> All;
	Builder.GetComponents(All);
	TArray<UInstancedStaticMeshComponent*> NewDeep;
	for (UInstancedStaticMeshComponent* Each : All)
	{
		const UStaticMesh* Mesh = Each ? Each->GetStaticMesh() : nullptr;
		UMaterialInterface* Skin = Mesh ? Each->GetMaterial(0) : nullptr;
		if (!Skin || Each->GetInstanceCount() == 0 || (Mesh->GetFName() != PlaneName && Mesh->GetFName() != SeaName)) { continue; }
		const FName Now = Skin->GetFName();
		if (Now != WaterName && Now != InkName && Now != NightName) { continue; }       // fire under the boilers, or already ours
		FTransform First;
		Each->GetInstanceTransform(0, First, true);
		if (First.GetLocation().Z < DeepBelow) { NewDeep.Add(Each); }
		else if (Each->IsVisible())
		{
			Each->SetVisibility(false);
			Hidden.Add(Each);
		}
	}

	if (!Map)
	{
		bAllDeep = Facts.IsMooring() || (Facts.Style == EGloamFloorStyle::Causeways && NewDeep.Num() > 0);
		PaintMap();
		if (!Map) { return; }

		// Our own sheet reaches one tile past the wet ones, because the shore wanders to both sides of the border.
		TArray<FTransform> Where;
		for (int32 Index = 0; Index < Facts.Width * Facts.Height; ++Index)
		{
			const FIntPoint Cell(Index % Facts.Width, Index / Facts.Width);
			if (!Facts.IsOpen(Cell)) { continue; }
			bool bNear = false;
			for (int32 Side = 0; Side < 9 && !bNear; ++Side) { bNear = IsShallowAt(Cell + FIntPoint(Side % 3 - 1, Side / 3 - 1)); }
			if (!bNear) { continue; }
			FVector At = Facts.CellToWorld(Cell);
			At.Z = PondZ;
			Where.Add(FTransform(FQuat::Identity, At, FVector(GloamConst::CellSize / 100.f, GloamConst::CellSize / 100.f, 1.f)));
		}
		if (Where.Num() > 0)
		{
			PondSkin = MakeWater(false);
			Pond = NewObject<UInstancedStaticMeshComponent>(Stage);
			Pond->SetMobility(EComponentMobility::Movable);
			Pond->SetStaticMesh(Square);
			Pond->SetMaterial(0, PondSkin);
			Pond->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			Pond->SetGenerateOverlapEvents(false);
			Pond->SetCanEverAffectNavigation(false);
			Pond->SetCastShadow(false);
			Pond->SetTranslucentSortPriority(SortUnder);
			Pond->SetupAttachment(Stage->GetRootComponent());
			Pond->AddInstances(Where, false, true);
			Pond->RegisterComponent();
		}
		if (DampSkin) { DampSkin->SetTextureParameterValue(TEXT("Shore"), Map); }
	}

	if (NewDeep.Num() > 0 && !DeepSkin) { DeepSkin = MakeWater(true); }
	for (UInstancedStaticMeshComponent* Each : NewDeep)
	{
		if (!DeepSkin) { break; }
		FDeep& One = Deeps.AddDefaulted_GetRef();
		One.Sheet = Each;
		One.Old = Each->GetMaterial(0);
		Each->SetMaterial(0, DeepSkin);
		Each->SetTranslucentSortPriority(SortUnder - 1);
	}
}

void UGloamWaterSkin::Undress()
{
	for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& Each : Hidden)
	{
		if (UInstancedStaticMeshComponent* Set = Each.Get()) { Set->SetVisibility(true); }
	}
	for (const FDeep& Each : Deeps)
	{
		UInstancedStaticMeshComponent* Set = Each.Sheet.Get();
		if (Set && Each.Old.IsValid())
		{
			Set->SetMaterial(0, Each.Old.Get());
			Set->SetTranslucentSortPriority(0);
		}
	}
	Forget();
}

void UGloamWaterSkin::Forget()
{
	if (IsValid(Pond)) { Pond->DestroyComponent(); }
	if (IsValid(Damp)) { Damp->SetVisibility(false); }
	if (IsValid(Mirror)) { Mirror->bEnabled = false; }
	Pond = nullptr;
	PondSkin = nullptr;
	DeepSkin = nullptr;
	Map = nullptr;
	Drops.Reset();
	Films.Reset();
	Waders.Reset();
	Deeps.Reset();
	Hidden.Reset();
	WetCells.Reset();
	NextLook = 0.f;
	Quiet = 1000.f;
	bAsleep = true;
	bAllDeep = false;
	bOnFloor = false;
}

// ---------------------------------------------------------------- Who wades

void UGloamWaterSkin::TickWaders(float DeltaTime)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UWorld* World = GetWorld();
	if (!Mode || !World || DeltaTime <= 0.f) { return; }
	const FVector Middle = FocusSpot();
	const double Reach = FMath::Square(Span * 0.55);
	Waders.RemoveAll([&Middle, Reach](const FWader& Each)
	{
		const AGloamCreature* Who = Each.Who.Get();
		return !Who || !Who->IsUp() || FVector::DistSquared2D(Who->GetActorLocation(), Middle) > Reach * 1.3;
	});

	UGloamFx* Fx = UGloamFx::Get(this);
	const bool bFoesDripAlready = GloamReactions::IsOn();              // the wet ground does it then
	auto See = [this, &Middle, Reach, DeltaTime, Fx, bFoesDripAlready](AGloamCreature* Who, bool bFoe)
	{
		const FVector Here = Who->GetActorLocation();
		if (FVector::DistSquared2D(Here, Middle) > Reach) { return; }
		const bool bIn = IsWaterAt(Here);
		FWader* Known = Waders.FindByPredicate([Who](const FWader& Each) { return Each.Who == Who; });
		if (!Known)
		{
			if (!bIn) { return; }                                      // nobody is looked after before they get wet
			Known = &Waders.AddDefaulted_GetRef();
			Known->Who = Who;
			Known->Last = Here;
			Known->NextRing = FMath::FRandRange(0.3f, 1.5f);
		}
		FWader& State = *Known;
		const double Went = FVector::Dist2D(State.Last, Here);
		const float Pace = Went < 700.0 ? static_cast<float>(Went / DeltaTime) : 0.f;        // further: it was put somewhere else
		const float Body = FMath::Clamp(Who->GetSimpleCollisionRadius(), 20.f, 190.f);
		const float Large = FMath::Clamp(Body / 42.f, 0.55f, 3.2f);
		if (bIn)
		{
			const bool bCameIn = State.Wetness < 0.75f && Pace > 160.f;
			State.Wetness = FMath::Min(1.f, State.Wetness + DeltaTime * 4.f);
			if (bCameIn && State.NextDrip <= 0.f)
			{
				State.NextDrip = 0.6f;
				Queue(FVector2D(Here.X, Here.Y), Body * 0.9f, 2.8f * FMath::Min(Large, 2.f), 0.f);
			}
			State.NextDrip -= DeltaTime;
			if (Pace > 35.f)
			{
				// Pressed down under the body and pushed up before it: the field makes the bow wave and the wedge out of it.
				const FVector Way = (Here - State.Last).GetSafeNormal2D();
				const float Round = FMath::Max(Body * 0.62f, 16.f);
				const float Slow = 1.f + 0.45f * FMath::Max(Round / 26.f - 1.f, 0.f);         // a wide body presses longer on each spot
				const float Push = FMath::Min(Pace / 520.f, 2.4f) * FMath::Min(DeltaTime * 60.f, 3.f) * (1.0f + 0.6f * FMath::Min(Large, 1.6f)) / Slow;
				Queue(FVector2D(Here.X, Here.Y), Round, Push, 0.f);
				Queue(FVector2D(Here.X + Way.X * Body, Here.Y + Way.Y * Body), Round * 0.8f, -0.55f * Push, 0.f);
				if (Pace > 800.f && Fx && FMath::FRand() < DeltaTime * 26.f)
				{
					Fx->Motes(EGloamMote::Splash, FVector(Here.X, Here.Y, 8.0), FVector::UpVector * 0.8 - Way, 3, 240.f, 0.5f, 0.9f);      // a dodge ploughs through
				}
			}
			else if ((State.NextRing -= DeltaTime) <= 0.f)
			{
				State.NextRing = FMath::FRandRange(1.1f, 2.1f);
				Queue(FVector2D(Here.X, Here.Y), Body * 0.7f, 0.5f * FMath::Min(Large, 2.f), 0.f);
			}
		}
		else if (State.Wetness > 0.f)
		{
			State.Wetness = FMath::Max(0.f, State.Wetness - DeltaTime / GloamWaterSkinLocal::DrySeconds);
			State.NextDrip -= DeltaTime;
			if (State.Wetness > 0.08f && State.NextDrip <= 0.f)
			{
				State.NextDrip = FMath::Lerp(0.85f, 0.16f, State.Wetness) * FMath::FRandRange(0.7f, 1.3f);
				const FVector Under = GloamWaterSkinLocal::AroundIt(Here, 0.f, Body * 0.8f);
				Queue(FVector2D(Under.X, Under.Y), -FMath::FRandRange(4.f, 8.f) * FMath::Min(Large, 2.f), 0.45f + 0.4f * State.Wetness, 0.12f);
				if (Fx && (!bFoe || !bFoesDripAlready))
				{
					Fx->Motes(EGloamMote::Splash, FVector(Under.X, Under.Y, FMath::FRandRange(35.0, 95.0)), FVector::DownVector, 1, 40.f, 0.5f, 0.5f);
				}
			}
		}
		State.Last = Here;
	};

	const TArray<TWeakObjectPtr<AGloamCreature>> Friends = AGloamCreature::HeroSide(World);        // a copy: the list renews itself
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Friends)
	{
		AGloamCreature* Friend = Entry.Get();
		if (Friend && Friend->IsUp()) { See(Friend, false); }
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && !Foe->IsBuried() && !GloamWaterSkinLocal::Hovers(Foe->GetKind())) { See(Foe, true); }
	}
}

void UGloamWaterSkin::TickFilms(float DeltaTime)
{
	for (FFilm& Each : Films) { Each.Age += DeltaTime; }
	Films.RemoveAll([](const FFilm& Each) { return Each.Age >= Each.Life; });
}

// Water is never quite still: drops fall from the ceiling, and the sea laps at the rafts.
void UGloamWaterSkin::TickIdle(float DeltaTime)
{
	NextIdle -= DeltaTime;
	if (NextIdle > 0.f) { return; }
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const bool bHome = Mode && Mode->IsAtMooring();
	NextIdle = bHome ? FMath::FRandRange(0.10f, 0.28f) : FMath::FRandRange(0.35f, 1.1f);
	for (int32 Try = 0; Try < 5; ++Try)
	{
		const FVector Spot = GloamWaterSkinLocal::AroundIt(FocusSpot(), 80.f, Span * 0.42f);
		if (!IsWaterAt(Spot)) { continue; }
		if (!bHome)
		{
			Queue(FVector2D(Spot.X, Spot.Y), FMath::FRandRange(6.f, 11.f), FMath::FRandRange(1.2f, 2.2f), 0.f);
			return;
		}
		for (int32 Side = 0; Side < 4; ++Side)
		{
			if (!Mode->GetFloorInfo().IsOpen(Mode->GetFloorInfo().WorldToCell(Spot + FRotator(0.0, 90.0 * Side, 0.0).Vector() * 110.0))) { continue; }
			Queue(FVector2D(Spot.X, Spot.Y), FMath::FRandRange(24.f, 46.f), FMath::FRandRange(0.6f, 1.5f), 0.f);
			return;
		}
	}
}

// ---------------------------------------------------------------- The height field

void UGloamWaterSkin::TickSheets(float DeltaTime)
{
	using namespace GloamWaterSkinLocal;
	StepsLast = 0;
	Quiet += DeltaTime;
	for (FDrop& Each : Drops) { Each.Wait -= DeltaTime; }
	if (Quiet > SleepAfter)
	{
		bAsleep = true;
		Drops.Reset();
		return;
	}

	const FSheetPlan& Plan = Plans[Level];
	const FVector Middle = FocusSpot();
	const double DotCm = Plan.Span / Plan.Dots;
	const FVector2D Wanted(FMath::FloorToDouble((Middle.X - Plan.Span * 0.5) / DotCm) * DotCm, FMath::FloorToDouble((Middle.Y - Plan.Span * 0.5) / DotCm) * DotCm);
	if (bAsleep)
	{
		bAsleep = false;
		Corner = Wanted;
		Owed = Plan.Seconds;
		for (UTextureRenderTarget2D* Sheet : Sheets) { UKismetRenderingLibrary::ClearRenderTarget2D(this, Sheet, FLinearColor::Black); }
	}
	Owed = FMath::Min(Owed + DeltaTime, Plan.Seconds * MostSteps);
	const int32 Steps = FMath::Min(FMath::FloorToInt32(Owed / Plan.Seconds + 0.001f), MostSteps);
	if (Steps <= 0) { return; }
	Owed = FMath::Max(0.f, Owed - Steps * Plan.Seconds);
	StepsLast = Steps;

	// Whole dots only, so that nothing smears while the field follows the hero.
	const FVector2D Shift = (Wanted - Corner) / Plan.Span;
	Corner = Wanted;

	const FGloamFloorInfo& Facts = AGloamGameMode::Get(this)->GetFloorInfo();
	const FVector2D Size(Facts.Width * GloamConst::CellSize, Facts.Height * GloamConst::CellSize);
	const FLinearColor Frame(static_cast<float>(-Size.X * 0.5), static_cast<float>(-Size.Y * 0.5), static_cast<float>(1.0 / FMath::Max(Size.X, 1.0)), static_cast<float>(1.0 / FMath::Max(Size.Y, 1.0)));
	const float Courant = FMath::Square(WaveSpeed * Plan.Seconds / static_cast<float>(DotCm));
	const FLinearColor Laws(Courant, FMath::Exp(-1.25f * Plan.Seconds), FMath::Exp(-Plan.Seconds / FoamSeconds), FMath::Exp(-Plan.Seconds / DrySeconds));

	for (int32 Step = 0; Step < Steps; ++Step)
	{
		UMaterialInstanceDynamic* Skin = StepSkins[Step];
		UTextureRenderTarget2D* Read = Sheets[Front];
		UTextureRenderTarget2D* Write = Sheets[1 - Front];
		if (!Skin || !Read || !Write) { return; }
		int32 Count = 0;
		if (Step == 0)
		{
			for (int32 Index = 0; Index < Drops.Num() && Count < MostDrops;)
			{
				const FDrop& One = Drops[Index];
				if (One.Wait > 0.f) { ++Index; continue; }
				const FVector2D Off = One.At - Corner;
				const float Least = static_cast<float>(DotCm) * (One.Radius < 0.f ? 0.9f : 1.7f);      // a drop smaller than the dots would be lost between them
				const float Round = FMath::Max(FMath::Abs(One.Radius), Least);
				if (Off.X > -Round && Off.Y > -Round && Off.X < Plan.Span + Round && Off.Y < Plan.Span + Round)
				{
					Skin->SetVectorParameterValue(DropName(Count++), FLinearColor(static_cast<float>(Off.X), static_cast<float>(Off.Y), One.Radius < 0.f ? -Round : Round, One.Strength));
				}
				Drops.RemoveAt(Index);
			}
		}
		Skin->SetScalarParameterValue(TEXT("Count"), static_cast<float>(Count));
		Skin->SetVectorParameterValue(TEXT("Shift"), Step == 0 ? FLinearColor(static_cast<float>(Shift.X), static_cast<float>(Shift.Y), 0.f, 0.f) : FLinearColor(0.f, 0.f, 0.f, 0.f));
		Skin->SetVectorParameterValue(TEXT("Window"), FLinearColor(static_cast<float>(Corner.X), static_cast<float>(Corner.Y), Plan.Span, static_cast<float>(Plan.Dots)));
		Skin->SetVectorParameterValue(TEXT("Frame"), Frame);
		Skin->SetVectorParameterValue(TEXT("Laws"), Laws);
		Skin->SetScalarParameterValue(TEXT("StepSeconds"), Plan.Seconds);
		if (Map) { Skin->SetTextureParameterValue(TEXT("Shore"), Map); }
		Skin->SetTextureParameterValue(TEXT("State"), Read);
		UKismetRenderingLibrary::DrawMaterialToRenderTarget(this, Write, Skin);
		Front = 1 - Front;
	}
}

// ---------------------------------------------------------------- Every frame

void UGloamWaterSkin::SendFrame(UMaterialInstanceDynamic& Skin) const
{
	const FGloamFloorInfo& Facts = AGloamGameMode::Get(this)->GetFloorInfo();
	const float Wide = Facts.Width * GloamConst::CellSize;
	const float High = Facts.Height * GloamConst::CellSize;
	Skin.SetVectorParameterValue(TEXT("Frame"), FLinearColor(-Wide * 0.5f, -High * 0.5f, 1.f / FMath::Max(Wide, 1.f), 1.f / FMath::Max(High, 1.f)));
}

void UGloamWaterSkin::Send(UMaterialInstanceDynamic& Skin) const
{
	using namespace GloamWaterSkinLocal;
	SendFrame(Skin);
	Skin.SetVectorParameterValue(TEXT("Window"), FLinearColor(static_cast<float>(Corner.X), static_cast<float>(Corner.Y), Span, static_cast<float>(Plans[Level].Dots)));
	Skin.SetScalarParameterValue(TEXT("Awake"), bAsleep ? 0.f : 1.f);
	Skin.SetScalarParameterValue(TEXT("Now"), Clock);
	Skin.SetTextureParameterValue(TEXT("State"), Sheets[Front]);
}

void UGloamWaterSkin::Tick(float DeltaTime)
{
	using namespace GloamWaterSkinLocal;
	Super::Tick(DeltaTime);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || !Mode->IsFloorReady())
	{
		if (bOnFloor) { Forget(); }
		return;
	}
	if (!IsOn())
	{
		if (bOnFloor) { Undress(); }
		return;
	}
	if (!FApp::CanEverRender() || !FindParts() || !BuildStage()) { return; }

	const int32 Wanted = FMath::Clamp(GloamQuality::Level(), 0, 2);
	if (Wanted != Level || Sheets.Num() != 2) { BuildSheets(Wanted); }

	NextLook -= DeltaTime;
	if (!bOnFloor || NextLook <= 0.f)
	{
		// Again now and then: the builder lays its tiles anew when a trial is switched.
		NextLook = LookEvery;
		AGloamFloorBuilder* Builder = nullptr;
		for (TActorIterator<AGloamFloorBuilder> It(GetWorld()); It; ++It) { Builder = *It; break; }
		if (!Builder) { return; }
		if (!bOnFloor)
		{
			const FGloamFloorInfo& Facts = Mode->GetFloorInfo();
			WetCells.Init(false, Facts.Width * Facts.Height);
			for (int32 Index = 0; Index < WetCells.Num(); ++Index)
			{
				const FIntPoint Cell(Index % Facts.Width, Index / Facts.Width);
				WetCells[Index] = Facts.IsOpen(Cell) && Builder->IsWet(Cell);
			}
			bOnFloor = true;
		}
		Dress(*Builder);
		if (!Map)
		{
			Undress();
			return;
		}
	}

	Clock = FMath::Fmod(Clock + DeltaTime, 3600.f);
	Lent.RemoveAll([](const TWeakObjectPtr<UMaterialInstanceDynamic>& One) { return !One.IsValid(); });
	if (bRelook)
	{
		bRelook = false;
		PaintMap();
		UMaterialInstanceDynamic* const Shores[] = { PondSkin, DeepSkin, DampSkin };
		for (UMaterialInstanceDynamic* Skin : Shores) { if (Skin && Map) { Skin->SetTextureParameterValue(TEXT("Shore"), Map); } }
	}
	const bool bWater = Pond != nullptr || Deeps.Num() > 0 || Lent.Num() > 0;
	TickWaders(DeltaTime);
	TickFilms(DeltaTime);
	if (bWater) { TickIdle(DeltaTime); }
	TickSheets(DeltaTime);

	// The films nearest to the hero get the places.
	const FVector Middle = FocusSpot();
	if (Films.Num() > FilmPlaces)
	{
		const FVector2D Flat(Middle.X, Middle.Y);
		Films.Sort([&Flat](const FFilm& A, const FFilm& B) { return FVector2D::DistSquared(A.At, Flat) < FVector2D::DistSquared(B.At, Flat); });
	}
	TArray<UMaterialInstanceDynamic*, TInlineAllocator<8>> Skins = { PondSkin, DeepSkin };
	for (const TWeakObjectPtr<UMaterialInstanceDynamic>& One : Lent) { Skins.Add(One.Get()); }
	for (UMaterialInstanceDynamic* Skin : Skins)
	{
		if (!Skin) { continue; }
		Send(*Skin);
		for (int32 Place = 0; Place < FilmPlaces; ++Place)
		{
			FLinearColor Sent(0.f, 0.f, 0.f, 0.f);
			if (Films.IsValidIndex(Place))
			{
				const FFilm& Film = Films[Place];
				// Ice and oil spread, volt is there at once. All go softly.
				const float Spread = Film.Kind == EGloamWaterFilm::Live ? 0.10f : 0.7f;
				const float Grown = FMath::InterpEaseOut(0.25f, 1.f, FMath::Clamp(Film.Age / Spread, 0.f, 1.f), 2.f);
				const float Shown = FMath::Clamp(FMath::Min(Film.Age / 0.12f, (Film.Life - Film.Age) / FilmFade), 0.f, 1.f);
				Sent = FLinearColor(static_cast<float>(Film.At.X), static_cast<float>(Film.At.Y), Film.Radius * Grown, static_cast<float>(Film.Kind) + 0.99f * Shown);
			}
			Skin->SetVectorParameterValue(FilmName(Place), Sent);
		}
	}

	if (Damp && DampSkin)
	{
		const bool bShown = Pond != nullptr || Lent.Num() > 0 || !bAsleep;
		if (Damp->IsVisible() != bShown) { Damp->SetVisibility(bShown); }
		if (bShown)
		{
			if (bAsleep) { Corner = FVector2D(Middle.X - Span * 0.5, Middle.Y - Span * 0.5); }       // no field to keep in step with
			Damp->SetWorldLocation(FVector(Corner.X + Span * 0.5, Corner.Y + Span * 0.5, -20.0));
			Send(*DampSkin);
			DampSkin->SetScalarParameterValue(TEXT("Band"), Pond || Lent.Num() > 0 ? 1.f : 0.f);
		}
	}
	if (Mirror) { Mirror->bEnabled = bWater && Level >= 2; }     // as in DefaultScalability.ini: from ultra on. High is over its time without it
}

FString UGloamWaterSkin::Report() const
{
	if (!IsOn()) { return TEXT("off: the old water"); }
	if (!WaterBase) { return TEXT("on, but the materials are missing: run Tools/ue_water.py"); }
	if (!bOnFloor) { return TEXT("on, no floor"); }
	int32 Cells = 0;
	for (const bool bWet : WetCells) { Cells += bWet ? 1 : 0; }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	return FString::Printf(TEXT("on, level %d, field of %d dots over %.0f m, %s, %d steps last frame, %d wet tiles, %d deep sheets, %d in or from the water, %d films, map painted in %.1f ms, hero %s"),
		Level, Level >= 0 ? GloamWaterSkinLocal::Plans[Level].Dots : 0, Span / 100.f, bAsleep ? TEXT("asleep") : TEXT("awake"), StepsLast, Cells, Deeps.Num(), Waders.Num(), Films.Num(), MapMs,
		Hero && IsWaterAt(Hero->GetActorLocation()) ? TEXT("in water") : TEXT("on dry ground"));
}

// ---------------------------------------------------------------- Commands

#if !UE_BUILD_SHIPPING
namespace GloamWaterSkinLocal
{
	void ReportCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (const UGloamWaterSkin* Water = UGloamWaterSkin::Get(World)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Look.WaterReport: %s"), *Water->Report()); }
	}

	FVector BeforeHero(const AGloamWizard& Hero, float Far) { return Hero.GetActorLocation() + Hero.GetAim().GetSafeNormal2D() * Far; }

	void FilmCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Hero) { return; }
		const FString Which = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("ice"));
		const EGloamWaterFilm Film = Which == TEXT("oil") ? EGloamWaterFilm::Oil : Which == TEXT("live") ? EGloamWaterFilm::Live : EGloamWaterFilm::Ice;
		const float Radius = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 260.f;
		const float Seconds = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 6.f;
		const int32 Handle = UGloamWaterSkin::LayFilm(World, Film, BeforeHero(*Hero, 150.f), Radius, Seconds);
		UE_LOG(LogGloam, Display, TEXT("Gloam.Look.WaterFilm: %s"), Handle ? *Which : TEXT("no water 150 cm before the hero"));
	}

	void DropCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		if (Hero) { UGloamWaterSkin::Drop(World, BeforeHero(*Hero, 220.f), Args.Num() > 1 ? FCString::Atof(*Args[1]) : 40.f, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 6.f); }
	}

	FAutoConsoleCommandWithWorldAndArgs WaterReportConsole(TEXT("Gloam.Look.WaterReport"), TEXT("Logs what the living water is doing"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ReportCommand));
	FAutoConsoleCommandWithWorldAndArgs WaterFilmConsole(TEXT("Gloam.Look.WaterFilm"), TEXT("Lays a film on the water before the hero: Gloam.Look.WaterFilm ice|oil|live [radius] [seconds]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FilmCommand));
	FAutoConsoleCommandWithWorldAndArgs WaterDropConsole(TEXT("Gloam.Look.WaterDrop"), TEXT("Something falls into the water before the hero: Gloam.Look.WaterDrop [strength] [radius]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DropCommand));
}
#endif
