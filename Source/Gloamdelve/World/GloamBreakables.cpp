#include "GloamBreakables.h"

#include "GloamAssets.h"
#include "GloamDebris.h"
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
#include "Rules/GloamHdStone.h"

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
				CrateGlow->SetLightColor(Found % 7 == 3 ? SpecimenGlow : Amber);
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
			Fx->Motes(EGloamMote::Glint, Things[GlowOn].At + FVector(0.0, 0.0, 94.0 * Things[GlowOn].Scale), FVector::UpVector, 3, 60.f, 0.8f, 0.9f, Amber);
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
