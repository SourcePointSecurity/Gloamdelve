#include "GloamBreakables.h"

#include "GloamAssets.h"
#include "GloamDebris.h"
#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamUi.h"
#include "Foes/GloamWild.h"
#include "GloamFlowGrid.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Rules/GloamAtlas.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamHdStone.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

#define LOCTEXT_NAMESPACE "GloamBreakables"

namespace GloamBreakablesLocal
{
	constexpr int32 BitsPerSheet = 72;
	constexpr int32 FlareCount = 3;
	constexpr float CrateTall = 90.f;
	constexpr float BodyRadius = 42.f;          // how wide a thing is for blows
	constexpr float BitSeconds = 5.f;
	constexpr float FadeSeconds = 0.5f;
	constexpr float Gravity = 980.f;
	constexpr float GlowReach = 1000.f;         // a shut crate nearer than this is lit
	const FLinearColor Amber(1.f, 0.62f, 0.24f);
	const FLinearColor SpecimenGlow(0.25f, 1.f, 0.62f);

	// One chance per floor. Both parts are private to the seal, separate from
	// the loot turns. Count every original lid, even on a half-explored floor.
	int32 SealLid(const FGloamFloorInfo& Info, int32 LidCount)
	{
		if (LidCount <= 0 || Info.Floor < 3 || Info.bPractice || Info.bBossFloor || Info.IsMooring() ||
			Info.Style == EGloamFloorStyle::Arena || Info.Biome >= EGloamBiome::Count) { return INDEX_NONE; }
		const auto Roll = [&Info](int32 Part)
		{
			return static_cast<uint32>(GloamDice::Number(Info.Seed, GloamDice::EWho::Breakable, Info.Floor, Part));
		};
		if (Roll(0x544944) % 3u != 0u) { return INDEX_NONE; }
		return static_cast<int32>(Roll(0x534541) % static_cast<uint32>(LidCount));
	}

	bool HoldsSeal(int32 Lid, EGloamBreakable Kind, int32 Index, bool bBroken, bool bEmpty)
	{
		return Lid != INDEX_NONE && Kind == EGloamBreakable::Crate && Index == Lid && !bBroken && !bEmpty;
	}

	enum class EPulse : uint8 { Chill, Root, Weaken, Expose };
	struct FSeal
	{
		EPulse Pulse;
		EGloamElement Element;
		FLinearColor Colour;
	};

	FSeal SealOf(EGloamBiome Where)
	{
		using B = EGloamBiome;
		const auto Make = [Where](EPulse Pulse, EGloamElement Element, const FLinearColor& Base)
		{
			const GloamAtlas::FLand* Land = GloamAtlas::Find(Where);
			return FSeal{ Pulse, Element, Land ? FMath::Lerp(Base, Land->Glow, 0.28f) : Base };
		};
		switch (GloamAtlas::Stone(Where))
		{
		case B::KelpGardens: case B::Rootwell: case B::Maw:
			return Make(EPulse::Root, EGloamElement::Earth, FLinearColor(0.26f, 1.f, 0.42f));
		case B::BoilerDeeps: case B::InkArchive: case B::Town:
			return Make(EPulse::Weaken, EGloamElement::Shade, FLinearColor(0.92f, 0.30f, 1.f));
		case B::StarVault: case B::GlassReef:
			return Make(EPulse::Expose, EGloamElement::Radiance, FLinearColor(1.f, 0.87f, 0.31f));
		default:
			return Make(EPulse::Chill, EGloamElement::Frost, FLinearColor(0.15f, 0.77f, 1.f));
		}
	}

	constexpr float SealReach = 550.f;
	constexpr int32 SealTargets = 6;
	float Warded(float Existing, float Life) { return FMath::Max(Existing, Life * 0.15f); }
	bool WithinSeal(const FVector& Centre, const FVector& Foe)
	{
		return FMath::Abs(Centre.Z - Foe.Z) <= 180.0 && FVector::DistSquared2D(Centre, Foe) <= FMath::Square(SealReach);
	}


	const TCHAR* BitName(EGloamBit What)
	{
		switch (What)
		{
		case EGloamBit::Pot:   return TEXT("SM_BitPot");
		case EGloamBit::Glass: return TEXT("SM_BitGlass");
		case EGloamBit::Stone: return TEXT("SM_BitStone");
		case EGloamBit::Metal: return TEXT("SM_BitMetal");
		default:               return TEXT("SM_BitWood");
		}
	}

	const TCHAR* NativeName(EGloamBiome Biome)
	{
		switch (Biome)
		{
		case EGloamBiome::KelpGardens: return TEXT("SM_Kelp_Breakable");
		case EGloamBiome::BoilerDeeps: return TEXT("SM_Boiler_Breakable");
		case EGloamBiome::GlassReef:   return TEXT("SM_Reef_Breakable");
		case EGloamBiome::StarVault:   return TEXT("SM_Star_Breakable");
		case EGloamBiome::InkArchive:  return TEXT("SM_Ink_Breakable");
		case EGloamBiome::FrostedPumps: return TEXT("SM_Frost_Breakable");
		case EGloamBiome::Town:        return TEXT("SM_Town_Breakable");
		case EGloamBiome::Maw:         return TEXT("SM_Maw_Breakable");
		case EGloamBiome::Salt:        return TEXT("SM_Salt_Breakable");
		case EGloamBiome::Rootwell:    return TEXT("SM_Root_Breakable");
		default:                       return TEXT("SM_Halls_Urn");
		}
	}

	FTransform Gone(const FVector& At) { return FTransform(FQuat::Identity, At, FVector::ZeroVector); }
}

AGloamBreakables::AGloamBreakables()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	for (int32 Index = 0; Index <= GloamBreakablesLocal::FlareCount; ++Index)
	{
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Flare%d"), Index));
		Light->SetupAttachment(Base);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(0.f);
		Light->SetCastShadows(false);
		Light->SetVisibility(false);
		if (Index < GloamBreakablesLocal::FlareCount) { FlareLights.Add(Light); }
		else { CrateGlow = Light; }
	}
}

UInstancedStaticMeshComponent* AGloamBreakables::MakeSheet(FName Mesh, int32 Count, bool bShadow, FTransform& OutFix)
{
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (!Assets || Count <= 0) { return nullptr; }
	const FGloamMesh Found = Assets->Find(Mesh);
	if (!Found.Mesh) { return nullptr; }
	OutFix = Found.Fix;
	UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
	Set->SetMobility(EComponentMobility::Movable);
	Set->SetupAttachment(Base);
	Set->SetStaticMesh(Found.Mesh);
	if (Found.Material) { Set->SetMaterial(0, Found.Material); }
	Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Set->SetGenerateOverlapEvents(false);
	Set->SetCanEverAffectNavigation(false);
	Set->SetCastShadow(bShadow);
	Set->RegisterComponent();
	TArray<FTransform> Hidden;
	Hidden.Init(GloamBreakablesLocal::Gone(FVector::ZeroVector), Count);
	Set->AddInstances(Hidden, false, true, false);
	return Set;
}

void AGloamBreakables::Fill(AGloamGameMode* InMode, FGloamFlowGrid* InFlow, const TArray<FGloamBreakSpot>& Spots, EGloamBiome InBiome)
{
	using namespace GloamBreakablesLocal;
	Mode = InMode;
	Flow = InFlow;
	Biome = InBiome;
	constexpr int32 Kinds = static_cast<int32>(EGloamBreakable::Count);
	int32 Counts[Kinds] = {};
	for (const FGloamBreakSpot& Spot : Spots) { ++Counts[static_cast<int32>(Spot.Kind)]; }

	SheetFixes.SetNum(Kinds);
	Sheets.SetNum(Kinds);
	// What a region keeps in its corners comes in up to three detailed versions; the floor decides which one it is today.
	const FName Native(NativeName(Biome));
	const FName Shown = Spots.IsEmpty() ? Native : GloamHdStone::Named(Native, GloamHdStone::KindAt(Native, Spots[0].At));
	const FName Names[Kinds] = { TEXT("SM_SpecimenCrate"), TEXT("SM_Halls_Urn"), Shown };
	for (int32 Kind = 0; Kind < Kinds; ++Kind) { Sheets[Kind] = MakeSheet(Names[Kind], Counts[Kind], true, SheetFixes[Kind]); }
	LidSheet = MakeSheet(TEXT("SM_SpecimenLid"), Counts[static_cast<int32>(EGloamBreakable::Crate)], true, LidFix);

	constexpr int32 BitKinds = static_cast<int32>(EGloamBit::Count);
	BitFixes.SetNum(BitKinds);
	BitSheets.SetNum(BitKinds);
	for (int32 Kind = 0; Kind < BitKinds; ++Kind) { BitSheets[Kind] = MakeSheet(BitName(static_cast<EGloamBit>(Kind)), BitsPerSheet, false, BitFixes[Kind]); }
	Bits.SetNum(BitKinds * BitsPerSheet);
	NextBit.Init(0, BitKinds);
	LiveBits.Init(0, BitKinds);
	Flares.SetNum(FlareCount);

	Things.Reserve(Spots.Num());
	for (const FGloamBreakSpot& Spot : Spots)
	{
		FThing& Thing = Things.AddDefaulted_GetRef();
		const int32 Kind = static_cast<int32>(Spot.Kind);
		Thing.Kind = Spot.Kind;
		Thing.At = Spot.At;
		Thing.Yaw = Spot.Yaw;
		Thing.Scale = Spot.Scale;
		Thing.Index = --Counts[Kind];
		const FTransform Where(FRotator(0.f, Spot.Yaw, 0.f), Spot.At, FVector(Spot.Scale));
		if (Sheets[Kind]) { Sheets[Kind]->UpdateInstanceTransform(Thing.Index, SheetFixes[Kind] * Where, true, false, true); }
		if (Spot.Kind == EGloamBreakable::Crate)
		{
			if (Lids.Num() <= Thing.Index) { Lids.SetNum(Thing.Index + 1); }
			FLid& Lid = Lids[Thing.Index];
			Lid.At = Spot.At + FVector(0.0, 0.0, CrateTall * Spot.Scale);
			Lid.Turn = Where.GetRotation();
			Lid.Scale = Spot.Scale;
			if (LidSheet) { LidSheet->UpdateInstanceTransform(Thing.Index, LidFix * FTransform(Lid.Turn, Lid.At, FVector(Lid.Scale)), true, false, true); }
		}

		UBoxComponent* Block = NewObject<UBoxComponent>(this);
		Block->SetMobility(EComponentMobility::Movable);
		Block->SetupAttachment(Base);
		Block->SetRelativeLocationAndRotation(Spot.At + FVector(0.0, 0.0, 45.0 * Spot.Scale), FRotator(0.f, Spot.Yaw, 0.f));
		Block->SetBoxExtent(FVector(Spot.Kind == EGloamBreakable::Crate ? 42.0 : 32.0, Spot.Kind == EGloamBreakable::Crate ? 42.0 : 32.0, 45.0) * Spot.Scale, false);
		Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Block->SetGenerateOverlapEvents(false);
		Block->SetCanEverAffectNavigation(true);
		Block->RegisterComponent();
		Thing.Block = Block;
		if (Flow) { Flow->AddDisc(Spot.At, 40.f * Spot.Scale); }
	}
	GlintLeft = 0.6f;
}

EGloamBit AGloamBreakables::NativeBit() const
{
	switch (Biome)
	{
	case EGloamBiome::FrostedPumps:
	case EGloamBiome::GlassReef:   return EGloamBit::Glass;
	case EGloamBiome::Town:                                 // a parcel on a hand cart
	case EGloamBiome::Salt:                                 // a cask
	case EGloamBiome::InkArchive:  return EGloamBit::Wood;
	case EGloamBiome::BoilerDeeps:
	case EGloamBiome::StarVault:   return EGloamBit::Metal;
	default:                       return EGloamBit::Pot;
	}
}

// ---------------------------------------------------------------- Breaking

int32 AGloamBreakables::SmashCircle(const FVector& At, float Radius)
{
	TArray<int32> Hit;
	for (int32 Index = 0; Index < Things.Num(); ++Index)
	{
		if (!Things[Index].bBroken && FVector::DistSquared2D(Things[Index].At, At) < FMath::Square(Radius + GloamBreakablesLocal::BodyRadius)) { Hit.Add(Index); }
	}
	return BreakAll(Hit, At);
}

int32 AGloamBreakables::SmashLine(const FVector& From, const FVector& To, float HalfWidth)
{
	TArray<int32> Hit;
	const FVector A(From.X, From.Y, 0.0);
	const FVector B(To.X, To.Y, 0.0);
	for (int32 Index = 0; Index < Things.Num(); ++Index)
	{
		if (!Things[Index].bBroken && FMath::PointDistToSegmentSquared(Things[Index].At, A, B) < FMath::Square(HalfWidth + GloamBreakablesLocal::BodyRadius)) { Hit.Add(Index); }
	}
	return BreakAll(Hit, From);
}

int32 AGloamBreakables::BreakAll(const TArray<int32>& Hit, const FVector& From)
{
	int32 Loud = 3;                             // more sounds than this at once are only noise
	for (const int32 Index : Hit)
	{
		// A break can set off others, so look again.
		if (Things[Index].bBroken) { continue; }
		FVector Way = (Things[Index].At - From).GetSafeNormal2D();
		if (Way.IsNearlyZero()) { Way = FVector::ForwardVector; }
		Break(Index, Way, Loud-- > 0);
	}
	return Hit.Num();
}

void AGloamBreakables::Break(int32 Index, const FVector& Way, bool bLoud)
{
	using namespace GloamBreakablesLocal;
	const bool bSealed = TideCrate() == Index;
	FThing& Thing = Things[Index];
	Thing.bBroken = true;
	const EGloamBreakable Kind = Thing.Kind;
	const FVector At = Thing.At;
	const FVector Middle = At + FVector(0.0, 0.0, 45.0 * Thing.Scale);
	const bool bEmpty = Thing.bEmpty;
	if (UInstancedStaticMeshComponent* Sheet = Sheets[static_cast<int32>(Kind)]) { Sheet->UpdateInstanceTransform(Thing.Index, Gone(At), true, false, true); }
	if (UBoxComponent* Block = Thing.Block.Get()) { Block->DestroyComponent(); }
	if (Flow) { Flow->RemoveDisc(At); }
	if (GlowOn == Index) { GlowLook = 0.f; }

	EGloamCue Sound = EGloamCue::SmashWood;
	EGloamMote Flecks = EGloamMote::Splinter;
	const FName Whole = Kind == EGloamBreakable::Crate ? FName(TEXT("SM_SpecimenCrate")) : FName(Kind == EGloamBreakable::Urn ? TEXT("SM_Halls_Urn") : NativeName(Biome));
	const bool bPieces = GloamDebris::Shatter(this, Whole, FTransform(FRotator(0.f, Thing.Yaw, 0.f), At, FVector(Thing.Scale)), Way);
	if (Kind == EGloamBreakable::Crate)
	{
		if (!bPieces)
		{
			Throw(EGloamBit::Wood, Middle, Way, 9, 300.f);
			Throw(EGloamBit::Metal, Middle, Way, 2, 260.f);
		}
		if (!bEmpty) { FlyLid(Thing.Index, Way, 480.f); }
	}
	else
	{
		const EGloamBit What = Kind == EGloamBreakable::Urn ? EGloamBit::Pot : NativeBit();
		if (!bPieces) { Throw(What, Middle, Way, 9, 280.f); }
		Sound = What == EGloamBit::Glass ? EGloamCue::SmashGlass : EGloamCue::SmashPot;
		Flecks = What == EGloamBit::Glass ? EGloamMote::Glint : EGloamMote::Chip;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(Flecks, Middle, Way + FVector(0.0, 0.0, 0.8), bLoud ? 14 : 7, 300.f, 0.6f);
		if (bLoud)
		{
			Fx->Motes(EGloamMote::Dust, At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 8, 90.f, 0.9f, 1.5f);
			Fx->Cue(Sound, Middle, FMath::FRandRange(0.92f, 1.08f));
		}
	}
	// Spend the seal first. A broken crate cannot release it again, even
	// if this blow sets off a chain and comes back to the same spot.
	if (bSealed) { ReleaseSeal(At, false); }
	// Last: what comes out may be a foe, or set off something else.
	if (Mode) { Mode->ThingBroke(At, Kind, false, bEmpty); }
}

int32 AGloamBreakables::FindShut(const FVector& At, float Reach, double& OutFar) const
{
	int32 Best = INDEX_NONE;
	OutFar = Reach;
	for (int32 Index = 0; Index < Things.Num(); ++Index)
	{
		const FThing& Thing = Things[Index];
		if (Thing.Kind != EGloamBreakable::Crate || Thing.bBroken || Thing.bEmpty) { continue; }
		const double Far = FVector::Dist2D(Thing.At, At);
		if (Far < OutFar) { OutFar = Far; Best = Index; }
	}
	return Best;
}

void AGloamBreakables::Open(int32 Index)
{
	using namespace GloamBreakablesLocal;
	if (!Things.IsValidIndex(Index) || Things[Index].bBroken || Things[Index].bEmpty) { return; }
	const bool bSealed = TideCrate() == Index;
	FThing& Thing = Things[Index];
	Thing.bEmpty = true;
	const FVector At = Thing.At;
	const FVector Top = At + FVector(0.0, 0.0, CrateTall * Thing.Scale);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const FVector Away = Hero ? (At - Hero->GetActorLocation()).GetSafeNormal2D() : FVector::ForwardVector;
	FlyLid(Thing.Index, Away, 640.f);
	Flare(Top + FVector(0.0, 0.0, 50.0), Amber, 95.f, 0.9f);
	Throw(EGloamBit::Metal, Top, FVector::UpVector, 3, 240.f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Glint, Top, FVector::UpVector, 26, 330.f, 0.45f, 1.2f, Amber);
		Fx->Motes(EGloamMote::Dust, Top, FVector::UpVector, 10, 130.f, 0.8f, 1.4f);
		Fx->Motes(EGloamMote::Splinter, Top, FVector::UpVector, 6, 260.f, 0.7f);
		Fx->Cue(EGloamCue::ChestOpen, Top, 1.25f);
	}
	GlowLook = 0.f;
	if (bSealed) { ReleaseSeal(At, true); }
	if (Mode) { Mode->ThingBroke(At, EGloamBreakable::Crate, true, false); }
}

int32 AGloamBreakables::NumLeft() const
{
	int32 Count = 0;
	for (const FThing& Thing : Things) { Count += Thing.bBroken || Thing.bEmpty ? 0 : 1; }
	return Count;
}

int32 AGloamBreakables::NearestLeft(const FVector& At) const
{
	double Far = 0.0;
	return FindShut(At, 1000000.f, Far);
}

// ---------------------------------------------------------------- Tide-sealed crates

int32 AGloamBreakables::TideCrate() const
{
	using namespace GloamBreakablesLocal;
	if (!Mode || !Mode->IsFloorReady()) { return INDEX_NONE; }
	const int32 Lid = SealLid(Mode->GetFloorInfo(), Lids.Num());
	if (Lid == INDEX_NONE) { return INDEX_NONE; }
	if (const auto* Game = UGloamGameInstance::Get(this); Game && Game->IsLent()) { return INDEX_NONE; }
	return Things.IndexOfByPredicate([Lid](const FThing& One)
	{
		return HoldsSeal(Lid, One.Kind, One.Index, One.bBroken, One.bEmpty);
	});
}

FText AGloamBreakables::CrateVerb(int32 Index) const
{
	using namespace GloamBreakablesLocal;
	if (Index == INDEX_NONE || Index != TideCrate()) { return LOCTEXT("VerbCrate", "Open the crate"); }
	switch (SealOf(Biome).Pulse)
	{
	case EPulse::Root:   return LOCTEXT("WardOrRoot", "Open for ward  /  Smash to root");
	case EPulse::Weaken: return LOCTEXT("WardOrWeaken", "Open for ward  /  Smash to weaken");
	case EPulse::Expose: return LOCTEXT("WardOrExpose", "Open for ward  /  Smash to expose");
	default:             return LOCTEXT("WardOrChill", "Open for ward  /  Smash to chill");
	}
}

void AGloamBreakables::ReleaseSeal(const FVector& At, bool bOpened)
{
	using namespace GloamBreakablesLocal;
	AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Hero || !Hero->IsUp()) { return; }

	const FSeal Seal = SealOf(Biome);
	const FVector Centre = At + FVector(0.0, 0.0, 86.0);
	UGloamFx* Fx = UGloamFx::Get(this);
	UGloamUi* Ui = UGloamUi::Get(this);
	if (bOpened)
	{
		// Shield replaces an existing ward. Never reduce it or stack it across floors.
		const float Before = Hero->GetWard();
		const float After = Warded(Before, Hero->GetMaxHealth());
		if (After > Before) { Hero->Shield(After); }
		if (Fx)
		{
			Fx->Beam(Centre, Hero->GetActorLocation(), 6.f, 0.33f, EGloamElement::Radiance);
			Fx->Ring(Hero->GetActorLocation() - FVector(0.0, 0.0, 67.0), 155.f, 0.45f, EGloamElement::Radiance);
		}
		if (Ui) { Ui->Toast(After > Before ? LOCTEXT("SealWard", "Tide seal   Ward raised") :
			LOCTEXT("SealKeep", "Tide seal   Your ward is full"), Seal.Colour); }
#if !UE_BUILD_SHIPPING
		UE_LOG(LogGloam, Display, TEXT("TIDESEAL open floor %d seed %d ward %.2f -> %.2f life %.2f"),
			Mode->GetFloorInfo().Floor, Mode->GetFloorInfo().Seed, Before, Hero->GetWard(), Hero->GetMaxHealth());
#endif
		return;
	}

	// Apply status directly. No hit, credit, wake-up, or roll for a kill.
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(TideSeal), false, this);
	TArray<AGloamFoe*> Nearby;
	for (const auto& Weak : Mode->GetFoes())
	{
		AGloamFoe* Foe = Weak.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBoss() || Foe->GetTeam() != EGloamTeam::Foe || Foe->IsBuried() ||
			!Foe->IsAwake() || Foe->IsUnaware() || !Foe->MayBeLocked() || UGloamWild::IsLiving(*Foe)) { continue; }
		const FVector Point = Foe->GetActorLocation();
		if (!WithinSeal(Centre, Point) || GetWorld()->LineTraceTestByObjectType(Centre, Point, FCollisionObjectQueryParams(ECC_WorldStatic), Query)) { continue; }
		Nearby.AddUnique(Foe);
	}
	Nearby.StableSort([&At](const AGloamFoe& A, const AGloamFoe& B)
	{
		return FVector::DistSquared2D(At, A.GetActorLocation()) < FVector::DistSquared2D(At, B.GetActorLocation());
	});
	const int32 Hits = FMath::Min(SealTargets, Nearby.Num());
	if (Fx)
	{
		Fx->Ring(At + FVector(0.0, 0.0, 14.0), SealReach, 0.38f, Seal.Element);
		Fx->Motes(EGloamMote::Glint, Centre, FVector::UpVector, 20, 260.f, 0.65f, 1.25f, Seal.Colour);
	}
	for (int32 Index = 0; Index < Hits; ++Index)
	{
		AGloamFoe* Foe = Nearby[Index];
		switch (Seal.Pulse)
		{
		case EPulse::Root:   Foe->Root(2.25f); break;
		case EPulse::Weaken: Foe->Weaken(0.25f, 5.f); break;
		case EPulse::Expose: Foe->ExposeFor(4.f); break;
		case EPulse::Chill:  Foe->ChillFor(5.f); break;
		}
		if (Fx) { Fx->Motes(EGloamMote::Glint, Foe->GetActorLocation(), FVector::UpVector, 6, 125.f, 0.52f, 1.05f, Seal.Colour); }
	}
	if (Ui && Hits > 0)
	{
		const FText Word = Seal.Pulse == EPulse::Root ? LOCTEXT("SealRoot", "Rooted") :
			Seal.Pulse == EPulse::Weaken ? LOCTEXT("SealWeak", "Weakened") :
			Seal.Pulse == EPulse::Expose ? LOCTEXT("SealExpose", "Exposed") : LOCTEXT("SealChill", "Chilled");
		Ui->Toast(FText::Format(LOCTEXT("SealAffected", "Tide seal   {0}  ×{1}"), Word, Hits), Seal.Colour);
	}
#if !UE_BUILD_SHIPPING
	UE_LOG(LogGloam, Display, TEXT("TIDESEAL smash floor %d seed %d pulse %d targets %d eligible %d"),
		Mode->GetFloorInfo().Floor, Mode->GetFloorInfo().Seed, static_cast<int32>(Seal.Pulse), Hits, Nearby.Num());
#endif
}

// ---------------------------------------------------------------- Flying parts

void AGloamBreakables::FlyLid(int32 LidIndex, const FVector& Way, float Lift)
{
	if (!Lids.IsValidIndex(LidIndex) || Lids[LidIndex].Age >= 0.f) { return; }
	FLid& Lid = Lids[LidIndex];
	Lid.Age = 0.f;
	Lid.Speed = Way * FMath::FRandRange(170.f, 260.f) + FVector(FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(-60.f, 60.f), Lift);
	Lid.Axis = FVector::CrossProduct(FVector::UpVector, Way).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
	Lid.Spin = FMath::FRandRange(8.f, 12.f);
	bLidsMove = true;
}

void AGloamBreakables::Throw(EGloamBit What, const FVector& At, const FVector& Way, int32 Count, float Speed, float Scale)
{
	const int32 Kind = static_cast<int32>(What);
	if (!NextBit.IsValidIndex(Kind) || !BitSheets[Kind]) { return; }
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// The oldest gives way when all are in use.
		FBit& Bit = Bits[Kind * GloamBreakablesLocal::BitsPerSheet + NextBit[Kind]];
		NextBit[Kind] = (NextBit[Kind] + 1) % GloamBreakablesLocal::BitsPerSheet;
		const FVector Loose = FMath::VRand();
		Bit.At = At + Loose * 22.0;
		Bit.Speed = (Way * 0.65 + Loose * 0.6) * Speed * FMath::FRandRange(0.6f, 1.2f) + FVector(0.0, 0.0, FMath::FRandRange(160.f, 380.f));
		Bit.Turn = FQuat(Loose, FMath::FRandRange(0.f, UE_TWO_PI));
		Bit.Axis = FMath::VRand();
		Bit.Spin = FMath::FRandRange(6.f, 18.f);
		Bit.Scale = Scale * FMath::FRandRange(0.7f, 1.25f);
		Bit.Left = GloamBreakablesLocal::BitSeconds * FMath::FRandRange(0.7f, 1.f);
	}
	LiveBits[Kind] = 1;
}

bool AGloamBreakables::Fall(FVector& At, FVector& Speed, float& Spin, float Rest, float DeltaTime) const
{
	if (Speed.IsZero()) { return true; }
	Speed.Z -= GloamBreakablesLocal::Gravity * DeltaTime;
	FVector Next = At + Speed * DeltaTime;
	// Walls turn it back; holes in the floor let it through.
	if (Mode && Next.Z < 300.0)
	{
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		const FIntPoint To = Info.WorldToCell(Next);
		if (!Info.IsOpen(To))
		{
			if (Info.InGrid(To) && Info.Cells[Info.ToIndex(To)] == EGloamCell::Blocked)
			{
				At = Next;
				if (At.Z < -400.0) { Speed = FVector::ZeroVector; }
				return false;
			}
			Speed.X *= -0.4;
			Speed.Y *= -0.4;
			Next = FVector(At.X, At.Y, Next.Z);
		}
	}
	At = Next;
	if (At.Z <= Rest && Speed.Z < 0.0)
	{
		At.Z = Rest;
		Speed.Z *= -0.36;
		Speed.X *= 0.6;
		Speed.Y *= 0.6;
		Spin *= 0.5f;
		if (Speed.SizeSquared() < 45.0 * 45.0) { Speed = FVector::ZeroVector; Spin = 0.f; return true; }
	}
	return false;
}

void AGloamBreakables::TickLids(float DeltaTime)
{
	if (!bLidsMove || !LidSheet) { return; }
	bLidsMove = false;
	for (int32 Index = 0; Index < Lids.Num(); ++Index)
	{
		FLid& Lid = Lids[Index];
		if (Lid.Age < 0.f || Lid.Speed.IsZero()) { continue; }
		Lid.Age += DeltaTime;
		const bool bWasHigh = Lid.At.Z > 8.0;
		if (Fall(Lid.At, Lid.Speed, Lid.Spin, 4.f, DeltaTime))
		{
			// It ends flat on the floor.
			Lid.Turn = FQuat(FVector::UpVector, Lid.Turn.Rotator().Yaw * UE_PI / 180.0);
		}
		else
		{
			Lid.Turn = FQuat(Lid.Axis, Lid.Spin * DeltaTime) * Lid.Turn;
			bLidsMove = true;
		}
		if (bWasHigh && Lid.At.Z <= 8.0)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Dust, Lid.At, FVector::UpVector, 6, 70.f, 0.9f); }
		}
		LidSheet->UpdateInstanceTransform(Index, LidFix * FTransform(Lid.Turn, Lid.At, FVector(Lid.Scale)), true, false, false);
	}
}

void AGloamBreakables::TickBits(float DeltaTime)
{
	using namespace GloamBreakablesLocal;
	TArray<FTransform> Placed;
	for (int32 Kind = 0; Kind < LiveBits.Num(); ++Kind)
	{
		if (LiveBits[Kind] == 0 || !BitSheets[Kind]) { continue; }
		LiveBits[Kind] = 0;
		Placed.Reset(BitsPerSheet);
		for (int32 Index = 0; Index < BitsPerSheet; ++Index)
		{
			FBit& Bit = Bits[Kind * BitsPerSheet + Index];
			if (Bit.Left <= 0.f) { Placed.Add(Gone(Bit.At)); continue; }
			++LiveBits[Kind];
			Bit.Left -= DeltaTime;
			if (!Fall(Bit.At, Bit.Speed, Bit.Spin, 3.f, DeltaTime)) { Bit.Turn = FQuat(Bit.Axis, Bit.Spin * DeltaTime) * Bit.Turn; }
			const float Size = Bit.Scale * FMath::Clamp(Bit.Left / FadeSeconds, 0.f, 1.f);
			Placed.Add(BitFixes[Kind] * FTransform(Bit.Turn, Bit.At, FVector(Size)));
		}
		BitSheets[Kind]->BatchUpdateInstancesTransforms(0, Placed, true, false, false);
	}
}

// ---------------------------------------------------------------- Light

void AGloamBreakables::Flare(const FVector& At, const FLinearColor& Colour, float Candela, float Seconds)
{
	int32 Use = 0;
	for (int32 Index = 1; Index < Flares.Num(); ++Index) { if (Flares[Index].Left < Flares[Use].Left) { Use = Index; } }
	if (!Flares.IsValidIndex(Use) || !FlareLights[Use]) { return; }
	Flares[Use].Left = Flares[Use].Life = Seconds;
	Flares[Use].Peak = Candela;
	FlareLights[Use]->SetRelativeLocation(At);
	FlareLights[Use]->SetLightColor(Colour);
	FlareLights[Use]->SetAttenuationRadius(650.f);
	FlareLights[Use]->SetIntensity(Candela);
	FlareLights[Use]->SetVisibility(true);
}

void AGloamBreakables::TickGlow(float DeltaTime)
{
	using namespace GloamBreakablesLocal;
	for (int32 Index = 0; Index < Flares.Num(); ++Index)
	{
		FFlare& One = Flares[Index];
		if (One.Left <= 0.f || !FlareLights[Index]) { continue; }
		One.Left -= DeltaTime;
		const float Share = FMath::Clamp(One.Left / One.Life, 0.f, 1.f);
		FlareLights[Index]->SetIntensity(One.Peak * Share * Share);
		if (One.Left <= 0.f) { FlareLights[Index]->SetVisibility(false); }
	}

	// The nearest shut crate shines a little from inside, so it reads as something to open.
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	GlowLook -= DeltaTime;
	if (GlowLook <= 0.f)
	{
		GlowLook = 0.2f;
		double Far = 0.0;
		const int32 Found = Hero ? FindShut(Hero->GetActorLocation(), GlowReach, Far) : INDEX_NONE;
		if (Found != GlowOn)
		{
			GlowOn = Found;
			CrateGlow->SetVisibility(Found != INDEX_NONE);
			if (Found != INDEX_NONE)
			{
				// On the side of the camera, where the light falls on what the player sees of it.
				CrateGlow->SetRelativeLocation(Things[Found].At + FVector(-62.0, -62.0, 96.0));
				CrateGlow->SetLightColor(Found == TideCrate() ? SealOf(Biome).Colour : (Found % 7 == 3 ? SpecimenGlow : Amber));
				CrateGlow->SetAttenuationRadius(320.f);
				if (Mode) { Mode->ShowCrateHint(); }
			}
		}
	}
	if (GlowOn == INDEX_NONE) { return; }
	CrateGlow->SetIntensity(9.f + 4.f * FMath::Sin(Clock * 3.4f));
	GlintLeft -= DeltaTime;
	if (GlintLeft <= 0.f)
	{
		GlintLeft = FMath::FRandRange(0.7f, 1.3f);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const int32 Sealed = TideCrate();
			if (GlowOn != Sealed)
			{
				Fx->Motes(EGloamMote::Glint, Things[GlowOn].At + FVector(0.0, 0.0, 94.0 * Things[GlowOn].Scale), FVector::UpVector, 3, 60.f, 0.8f, 0.9f, Amber);
			}
			// The two pinpoints rise side by side even if the next crate is closer.
			if (Sealed != INDEX_NONE && Hero && FVector::DistSquared2D(Hero->GetActorLocation(), Things[Sealed].At) < FMath::Square(GlowReach))
			{
				const FVector Top = Things[Sealed].At + FVector(0.0, 0.0, CrateTall * Things[Sealed].Scale + 10.0);
				const FLinearColor Hue = SealOf(Biome).Colour;
				for (const double Sign : { -1.0, 1.0 })
				{
					Fx->Motes(EGloamMote::Glint, Top + FVector(23.0, -23.0, 0.0) * Sign, FVector::UpVector, 5, 68.f, 1.05f, 1.4f, Hue);
				}
			}
		}
	}
}

void AGloamBreakables::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const float Step = FMath::Min(DeltaTime, 0.05f);
	Clock += DeltaTime;
	TickLids(Step);
	TickBits(Step);
	TickGlow(DeltaTime);
}

#undef LOCTEXT_NAMESPACE

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTideSealTest, "Gloamdelve.Vigil.TideSeal",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTideSealTest::RunTest(const FString& Parameters)
{
	using namespace GloamBreakablesLocal;
	using K = EGloamBreakable;
	FGloamFloorInfo Floor;
	Floor.Floor = 8;
	Floor.Seed = 1234;
	constexpr int32 Crates = 13;
	const int32 Lid = SealLid(Floor, Crates);
	TestTrue(TEXT("The QA seed selects a valid original lid"), Lid >= 0 && Lid < Crates);
	TestEqual(TEXT("Same result after reconstruction"), SealLid(Floor, Crates), Lid);
	TestEqual(TEXT("No crates"), SealLid(Floor, 0), INDEX_NONE);
	TestEqual(TEXT("Exactly one crate"), SealLid(Floor, 1), 0);
	TestTrue(TEXT("Shut"), HoldsSeal(Lid, K::Crate, Lid, false, false));
	TestFalse(TEXT("Restored open"), HoldsSeal(Lid, K::Crate, Lid, false, true));
	TestFalse(TEXT("Restored broken"), HoldsSeal(Lid, K::Crate, Lid, true, false));
	TestFalse(TEXT("Open then smash"), HoldsSeal(Lid, K::Crate, Lid, true, true));
	TestFalse(TEXT("No duplicate on urn in same slot"), HoldsSeal(Lid, K::Urn, Lid, false, false));
	TestFalse(TEXT("No duplicate on region prop"), HoldsSeal(Lid, K::Native, Lid, false, false));
	TestFalse(TEXT("Unrelated crate"), HoldsSeal(Lid, K::Crate, (Lid + 1) % Crates, false, false));
	TestFalse(TEXT("No relocation after the chosen lid is spent"), HoldsSeal(SealLid(Floor, Crates), K::Crate, (Lid + 1) % Crates, false, false));
	Floor.bBossFloor = true;
	TestEqual(TEXT("Boss floors"), SealLid(Floor, Crates), INDEX_NONE);
	Floor.bBossFloor = false;
	Floor.bPractice = true;
	TestEqual(TEXT("Practice raft"), SealLid(Floor, Crates), INDEX_NONE);
	Floor.bPractice = false;
	Floor.Style = EGloamFloorStyle::Mooring;
	TestEqual(TEXT("Mooring"), SealLid(Floor, Crates), INDEX_NONE);
	Floor.Style = EGloamFloorStyle::Arena;
	TestEqual(TEXT("Arena"), SealLid(Floor, Crates), INDEX_NONE);
	Floor.Style = EGloamFloorStyle::Rings;
	Floor.Floor = 2;
	TestEqual(TEXT("Tutorial"), SealLid(Floor, Crates), INDEX_NONE);

	int32 Chance = 0;
	int32 Visited[Crates] = {};
	int32 Pulses[4] = {};
	for (int32 BiomeId = 0; BiomeId < GloamCount<EGloamBiome>(); ++BiomeId)
	{
		Floor.Biome = static_cast<EGloamBiome>(BiomeId);
		const FSeal Seal = SealOf(Floor.Biome);
		Pulses[static_cast<int32>(Seal.Pulse)]++;
		TestTrue(TEXT("Each region has a readable glint"), Seal.Colour.GetMax() > 0.5f && Seal.Element < EGloamElement::Count);
		// Sample ordinary floor hands instead of an editor override.
		for (int32 Index = 0; Index < 100; ++Index)
		{
			Floor.Floor = 6 + BiomeId * 5 + Index % 4;
			Floor.Seed = GloamDice::FloorNumber(100 * BiomeId + Index + 1, Index % GloamDice::Hands);
			const int32 Chosen = SealLid(Floor, Crates);
			if (Chosen == INDEX_NONE) { continue; }
			if (Chosen < 0 || Chosen >= Crates) { AddError(TEXT("Seal beyond the last lid")); return false; }
			++Visited[Chosen];
			++Chance;
		}
	}
	TestTrue(TEXT("Roughly a third of ordinary floors"), Chance > 2100 && Chance < 2700);
	for (const int32 N : Visited) { TestTrue(TEXT("Every original lid is eligible"), N > 100); }
	for (const int32 N : Pulses) { TestTrue(TEXT("All four effects occur"), N > 0); }
	TestEqual(TEXT("Shield scales with life"), Warded(0.f, 200.f), 30.f, 0.001f);
	TestEqual(TEXT("Keep the stronger ward"), Warded(47.f, 200.f), 47.f);
	TestTrue(TEXT("Local target"), WithinSeal(FVector::ZeroVector, FVector(549.0, 0.0, 0.0)));
	TestFalse(TEXT("Out of reach"), WithinSeal(FVector::ZeroVector, FVector(551.0, 0.0, 0.0)));
	TestFalse(TEXT("Another level"), WithinSeal(FVector::ZeroVector, FVector(0.0, 0.0, 190.0)));
	return true;
}
#endif
