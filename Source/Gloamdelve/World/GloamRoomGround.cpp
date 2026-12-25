#include "GloamRoomGround.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace GloamRoomGroundLocal
{
	constexpr float OilWarns = 1.1f;            // from the first flame until it hurts: enough to walk out of the middle of the widest
	constexpr float OilBurns = 6.f;
	constexpr float OilFoeShare = 0.7f;         // each half second, of a weapon blow
	constexpr float OilHeroShare = 0.3f;
	constexpr float IceGrip = 0.12f;            // of the friction that stops, 0.4 of the one that turns: he slides on, but starts and dodges as always
	constexpr float SandDrag = 0.14f;
	constexpr double Near = 2600.0;

	TWeakObjectPtr<AGloamRoomGround> Last;

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
}

AGloamRoomGround::AGloamRoomGround()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

AGloamRoomGround* AGloamRoomGround::Find(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	for (TActorIterator<AGloamRoomGround> It(World); It; ++It) { if (!It->IsActorBeingDestroyed()) { return *It; } }
	return nullptr;
}

void AGloamRoomGround::Arrive(AGloamGameMode* InMode, const TArray<GloamRecipes::FPatch>& Plan)
{
	if (!InMode || !InMode->GetWorld() || Plan.Num() == 0) { return; }
	if (AGloamRoomGround* Made = InMode->GetWorld()->SpawnActor<AGloamRoomGround>()) { Made->Fill(InMode, Plan); }
}

void AGloamRoomGround::Fill(AGloamGameMode* InMode, const TArray<GloamRecipes::FPatch>& Plan)
{
	Mode = InMode;
	GloamRoomGroundLocal::Last = this;
	UGloamAssets* Assets = UGloamAssets::Get(this);
	// Three ragged outlines that sink into the floor at their rim, so that nothing looks cut out with a compass.
	constexpr int32 Outlines = 3;
	FGloamMesh Outline[Outlines];
	if (Assets) { Outline[0] = Assets->Find(TEXT("SM_FxPatchA")); Outline[1] = Assets->Find(TEXT("SM_FxPatchB")); Outline[2] = Assets->Find(TEXT("SM_FxPatchC")); }
	static const TCHAR* Names[] = { TEXT("Dry"), TEXT("Oily"), TEXT("Icy"), TEXT("Sand"), TEXT("Grass"), TEXT("Broken") };
	static const EGloamMat Looks[] = { EGloamMat::Slate, EGloamMat::Ink, EGloamMat::Ice, EGloamMat::Silt, EGloamMat::Moss, EGloamMat::Glass };
	int32 SheetOf[UE_ARRAY_COUNT(Names) * Outlines];
	for (int32& Sheet : SheetOf) { Sheet = INDEX_NONE; }
	for (const GloamRecipes::FPatch& One : Plan)
	{
		int32 Kind = 0;
		for (int32 Index = 1; Index < UE_ARRAY_COUNT(Names); ++Index) { if (One.Ground == FName(Names[Index])) { Kind = Index; } }
		if (Kind == 0) { continue; }
		// Outline and turn come from the place, so a floor looks the same when it is come back to.
		const uint32 Lot = HashCombineFast(GetTypeHash(FMath::RoundToInt32(One.At.X)), GetTypeHash(FMath::RoundToInt32(One.At.Y)));
		const FGloamMesh& Shape = Outline[Lot % Outlines];
		int32& SheetHere = SheetOf[Kind * Outlines + Lot % Outlines];
		if (SheetHere == INDEX_NONE && Shape.Mesh)
		{
			UInstancedStaticMeshComponent* Sheet = NewObject<UInstancedStaticMeshComponent>(this);
			Sheet->SetupAttachment(Base);
			Sheet->SetStaticMesh(Shape.Mesh);
			Sheet->SetMaterial(0, Assets->FloorMaterial(Looks[Kind]));
			Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Sheet->SetGenerateOverlapEvents(false);
			Sheet->SetCanEverAffectNavigation(false);
			Sheet->SetCastShadow(false);
			Sheet->RegisterComponent();
			SheetHere = Sheets.Add(Sheet);
		}
		FPatch Patch{ One.At, One.Radius, static_cast<EKind>(Kind), 0.f, 0.f, SheetHere, INDEX_NONE };
		if (Sheets.IsValidIndex(Patch.Sheet))
		{
			// A hair's breadth higher each, so that two that touch do not flicker.
			const FVector At = One.At + FVector(0.0, 0.0, -1.2 + 0.12 * (Patches.Num() % 12));
			Patch.Instance = Sheets[Patch.Sheet]->AddInstance(Shape.Fix * FTransform(FRotator(0.0, (Lot / Outlines) % 360, 0.0), At, FVector(One.Radius / 47.0, One.Radius / 47.0, 1.0)));
		}
		Patches.Add(Patch);
	}
}

void AGloamRoomGround::EndPlay(const EEndPlayReason::Type Reason)
{
	Slip(nullptr, false);
	Super::EndPlay(Reason);
}

AGloamRoomGround::EKind AGloamRoomGround::KindAt(const FVector& At) const
{
	for (const FPatch& Patch : Patches) { if (Patch.Burns <= 0.f && FVector::DistSquared2D(Patch.At, At) < FMath::Square(Patch.Radius)) { return Patch.Kind; } }
	return EKind::None;
}

// Only how he stops and turns. He starts, runs and dodges as fast as anywhere, so every blow can still be left.
void AGloamRoomGround::Slip(AGloamWizard* Hero, bool bOn)
{
	using namespace GloamRoomGroundLocal;
	if (bOn == Slides.IsValid()) { return; }
	if (!bOn)
	{
		if (UCharacterMovementComponent* Walk = Slides->GetCharacterMovement()) { Walk->BrakingFriction = Kept[0]; Walk->BrakingDecelerationWalking = Kept[1]; Walk->GroundFriction = Kept[2]; }
		Slides.Reset();
		return;
	}
	UCharacterMovementComponent* Walk = Hero ? Hero->GetCharacterMovement() : nullptr;
	if (!Walk) { return; }
	Kept[0] = Walk->BrakingFriction;
	Kept[1] = Walk->BrakingDecelerationWalking;
	Kept[2] = Walk->GroundFriction;
	Walk->BrakingFriction *= IceGrip;
	Walk->BrakingDecelerationWalking *= IceGrip;
	Walk->GroundFriction *= 0.4f;
	Slides = Hero;
}

float AGloamRoomGround::StepShare(const UObject* WorldContext)
{
	// Asked by every sleeping foe at each of its looks: remembered, not searched for.
	const AGloamRoomGround* Here = GloamRoomGroundLocal::Last.Get();
	return Here && WorldContext && Here->GetWorld() == WorldContext->GetWorld() ? Here->Step : 1.f;
}

void AGloamRoomGround::Tick(float DeltaTime)
{
	using namespace GloamRoomGroundLocal;
	Super::Tick(DeltaTime);
	AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Mode->IsFloorReady() || !Hero) { Slip(nullptr, false); return; }
	const FVector At = Flat(Hero->GetActorLocation());

	Look -= DeltaTime;
	if (Look <= 0.f)
	{
		Look = 0.1f;
		const EKind Was = Under;
		Under = KindAt(At);
		Step = Under == EKind::Grass ? 0.75f : Under == EKind::Sand ? 0.85f : Under == EKind::Broken ? 1.25f : 1.f;
		Slip(Hero, Under == EKind::Icy);
		if (Under == EKind::Broken && Was != Under) { if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::IceCrack, At, 1.5f); Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 6, 120.f, 0.8f, 0.7f); } }
	}
	// Sand takes a part of the way walked back; so does it for whoever comes after him.
	const auto Drag = [this, DeltaTime](AGloamCreature& Who)
	{
		const FVector Move = -Flat(Who.GetVelocity()) * SandDrag * DeltaTime;
		if (!Move.IsNearlyZero(0.01) && Mode->IsWalkable(Flat(Who.GetActorLocation()) + Move)) { Who.SetActorLocation(Who.GetActorLocation() + Move, true); }
	};
	if (Under == EKind::Sand) { Drag(*Hero); }

	Beat -= DeltaTime;
	const bool bLook = Beat <= 0.f;
	if (bLook) { Beat = 0.2f; }
	for (FPatch& Patch : Patches)
	{
		if (Patch.Kind == EKind::Oily && (Patch.Burns > 0.f || Patch.Warned > 0.f)) { Burn(Patch, DeltaTime); continue; }
		if (Patch.Radius <= 0.f || FVector::DistSquared2D(Patch.At, At) > FMath::Square(Near)) { continue; }
		if (Patch.Kind == EKind::Sand)
		{
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes()) { AGloamFoe* Foe = Entry.Get(); if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsBoss() && FVector::DistSquared2D(Foe->GetActorLocation(), Patch.At) < FMath::Square(Patch.Radius)) { Drag(*Foe); } }
		}
		else if (Patch.Kind == EKind::Oily && bLook)
		{
			// Whoever burns and walks into it sets it alight, foe or hero.
			bool bLit = Hero->IsUp() && Hero->IsScorched() && FVector::DistSquared2D(At, Patch.At) < FMath::Square(Patch.Radius);
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes()) { const AGloamFoe* Foe = Entry.Get(); bLit = bLit || (Foe && Foe->IsUp() && Foe->IsScorched() && FVector::DistSquared2D(Foe->GetActorLocation(), Patch.At) < FMath::Square(Patch.Radius)); }
			if (!bLit) { continue; }
			Patch.Warned = OilWarns;
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->WarnCircle(Patch.At, Patch.Radius, OilWarns); Fx->Cue(EGloamCue::HazardWarn, Patch.At, 1.2f); Fx->Motes(EGloamMote::Ember, Patch.At, FVector::UpVector, 16, 200.f, 0.9f, 1.2f); }
		}
	}
}

void AGloamRoomGround::Burn(FPatch& Patch, float DeltaTime)
{
	using namespace GloamRoomGroundLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Patch.Warned > 0.f)
	{
		Patch.Warned -= DeltaTime;
		if (Patch.Warned > 0.f) { return; }
		Patch.Burns = OilBurns;
		if (Fx) { Fx->Pool(Patch.At, Patch.Radius, OilBurns, EGloamElement::Ember); Fx->Burst(Patch.At, Patch.Radius, EGloamElement::Ember, 0.7f); Fx->Cue(EGloamCue::BlastSmall, Patch.At, 0.75f); }
	}
	const float Before = Patch.Burns;
	Patch.Burns -= DeltaTime;
	if (FMath::FloorToInt32(Before * 2.f) != FMath::FloorToInt32(Patch.Burns * 2.f))
	{
		const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
		FGloamHit Hit;
		Hit.Element = EGloamElement::Ember;
		Hit.Origin = Patch.At;
		Hit.Amount = 9.f * OilHeroShare * GloamRules::FoeDamageScale(Floor);
		AGloamCreature::HitCircle(GetWorld(), Patch.At, Patch.Radius, Hit, EGloamTeam::Hero, nullptr);
		Hit.Amount = 22.f * OilFoeShare * GloamRules::FoeHealthScale(Floor);
		AGloamCreature::HitCircle(GetWorld(), Patch.At, Patch.Radius, Hit, EGloamTeam::Foe, nullptr);
	}
	if (Patch.Burns > 0.f) { return; }
	// Burnt out: the black stays, the slickness does not.
	Patch.Burns = 0.f;
	Patch.Radius = 0.f;
	if (Sheets.IsValidIndex(Patch.Sheet) && Patch.Instance != INDEX_NONE) { Sheets[Patch.Sheet]->UpdateInstanceTransform(Patch.Instance, FTransform(FQuat::Identity, Patch.At - FVector(0.0, 0.0, 60.0), FVector(0.01, 0.01, 0.01)), false, true, true); }
	if (Fx) { Fx->Scar(Patch.At, 180.f, EGloamElement::Ember); }
}

FString AGloamRoomGround::Report() const
{
	int32 Count[6] = {};
	for (const FPatch& Patch : Patches) { ++Count[static_cast<int32>(Patch.Kind)]; }
	return FString::Printf(TEXT(" oil %d, ice %d, sand %d, grass %d, broken %d; under the hero: %d"), Count[1], Count[2], Count[3], Count[4], Count[5], static_cast<int32>(Under));
}
