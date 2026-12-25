// Root loops, tap roots, the fire of a drought and the buds. The numbers stand in GloamRootwellRules.h and GloamConditions.h.
#include "GloamRootwell.h"

#include "GloamAssets.h"
#include "GloamBookWatch.h"
#include "GloamCreature.h"
#include "GloamFloorState.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamHazards.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamFieldBook.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace GloamRootwellHazardsLocal
{
	constexpr double Awake = 2600.0;                    // cm: further from the hero than this nothing begins
	constexpr float TapFalls = 0.16f;                   // seconds the root is in the air, at the end of the warning
	constexpr float LoopStands = 0.35f;                 // how fast the loop opens again
	constexpr float LooksEvery = 0.1f;
	constexpr double GlintNear = 1300.0;
	constexpr double SeeNear = 700.0;                   // as the field book does it for the other places
	constexpr double DoorCatches = 60.0;                // a blow this near to the line of a door lights it
	constexpr double HazardCatches = 70.0;
	const FLinearColor Sap(0.62f, 0.95f, 0.42f);
	const FLinearColor Soil(0.55f, 0.42f, 0.30f);
	const FLinearColor Flame(1.f, 0.52f, 0.18f);

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
}

// ---------------------------------------------------------------- Setting up

bool AGloamRootwell::Take(AGloamGameMode* InMode, const TArray<FVector>& Spots, EGloamBiome Biome)
{
	if (Biome != EGloamBiome::Rootwell || !InMode) { return false; }
	if (Spots.Num() == 0) { return true; }
	if (AGloamRootwell* Made = FindOrMake(*InMode)) { for (const FVector& At : Spots) { Made->AddHazard(At); } }
	return true;
}

UInstancedStaticMeshComponent* AGloamRootwell::SheetOf(ESheet Which)
{
	const int32 Index = static_cast<int32>(Which);
	if (Sheets.Num() == 0)
	{
		Sheets.SetNum(static_cast<int32>(ESheet::Count));
		Fixes.Init(FTransform::Identity, static_cast<int32>(ESheet::Count));
	}
	if (Sheets[Index]) { return Sheets[Index]; }
	static const TCHAR* const Names[] = { TEXT("SM_HazardSnare"), TEXT("SM_HazardSnareShut"), TEXT("SM_HazardTap"), TEXT("SM_HazardTapRoot"), TEXT("SM_Root_BudShut"), TEXT("SM_Root_BudOpen") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(ESheet::Count), "Each sheet has its mesh");
	UGloamAssets* Assets = UGloamAssets::Get(this);
	const FGloamMesh Found = Assets ? Assets->Find(Names[Index]) : FGloamMesh();
	if (!Found.Mesh) { return nullptr; }
	Fixes[Index] = Found.Fix;
	UInstancedStaticMeshComponent* Made = NewObject<UInstancedStaticMeshComponent>(this);
	Made->SetMobility(EComponentMobility::Movable);
	Made->SetupAttachment(Base);
	Made->SetStaticMesh(Found.Mesh);
	if (Found.Material) { Made->SetMaterial(0, Found.Material); }
	Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Made->SetGenerateOverlapEvents(false);
	Made->SetCanEverAffectNavigation(false);
	Made->RegisterComponent();
	Sheets[Index] = Made;
	return Made;
}

int32 AGloamRootwell::AddRow(ESheet Which, const FVector& At, float Yaw, bool bShown)
{
	UInstancedStaticMeshComponent* Sheet = SheetOf(Which);
	if (!Sheet) { return INDEX_NONE; }
	const int32 Row = Sheet->GetInstanceCount();
	Sheet->AddInstances({ Fixes[static_cast<int32>(Which)] * FTransform(FRotator(0.f, Yaw, 0.f), At, bShown ? FVector::OneVector : FVector::ZeroVector) }, false, true, false);
	return Row;
}

void AGloamRootwell::ShowRow(ESheet Which, int32 Row, const FVector& At, float Yaw, const FVector& Scale)
{
	const int32 Index = static_cast<int32>(Which);
	UInstancedStaticMeshComponent* Sheet = Sheets.IsValidIndex(Index) ? Sheets[Index].Get() : nullptr;
	if (!Sheet || Row < 0 || Row >= Sheet->GetInstanceCount()) { return; }
	Sheet->UpdateInstanceTransform(Row, Fixes[Index] * FTransform(FRotator(0.f, Yaw, 0.f), At, Scale), true, false, true);
}

void AGloamRootwell::AddHazard(const FVector& At)
{
	using namespace GloamRootwell;
	FHazard& One = Hazards.AddDefaulted_GetRef();
	One.Kind = HazardAt(Mode->GetFloorInfo().Seed, Hazards.Num() - 1);
	One.At = GloamRootwellHazardsLocal::Flat(At);
	One.Yaw = Dice.FRandRange(0.f, 360.f);
	if (One.Kind == EHazard::Loop)
	{
		One.Row = AddRow(ESheet::Loops, One.At, One.Yaw, true);
		AddRow(ESheet::LoopsShut, One.At, One.Yaw, false);
		return;
	}
	One.Rest = Dice.FRandRange(2.f, TapLast);               // out of step with each other
	One.Row = AddRow(ESheet::TapRings, One.At, One.Yaw, true);
	AddRow(ESheet::TapRoots, One.At, One.Yaw, false);
}

// ---------------------------------------------------------------- Shared

void AGloamRootwell::Everyone(const FVector& At, float Reach, FBodies& Out) const
{
	for (const TWeakObjectPtr<AGloamCreature>& Friend : AGloamCreature::HeroSide(GetWorld()))
	{
		AGloamCreature* Body = Friend.Get();
		if (Body && Body->IsUp() && FVector::DistSquared2D(Body->GetActorLocation(), At) < FMath::Square(Reach + Body->GetSimpleCollisionRadius())) { Out.Add(Body); }
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && !Foe->IsBuried() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(Reach + Foe->GetSimpleCollisionRadius())) { Out.Add(Foe); }
	}
}

bool AGloamRootwell::IsFelt(const FVector& At, float Reach) const
{
	FBodies Near;
	Everyone(At, Reach, Near);
	for (const AGloamCreature* Body : Near)
	{
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(Body);
		if (!Foe || (Foe->IsAwake() && !Foe->IsBoss())) { return true; }        // whoever sleeps beside it does not set it off
	}
	return false;
}

int32 AGloamRootwell::Blow(const FVector& At, float Radius, float HeroShare, float FoeShare, EGloamElement Element, float Push, bool bStatus, TArray<AGloamCreature*>* OutStruck)
{
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	const float Reach = FMath::Max(Radius - GloamFair::CircleEdge, 20.f);           // a little inside its mark
	FGloamHit Hit;
	Hit.Element = Element;
	Hit.PushSpeed = Push;
	Hit.Origin = At;
	Hit.bStatus = bStatus;
	Hit.Amount = 9.f * HeroShare * GloamRules::FoeDamageScale(Floor);
	TArray<AGloamCreature*> Struck = AGloamCreature::HitCircle(GetWorld(), At, Reach, Hit, EGloamTeam::Hero, nullptr);
	Hit.Amount = 22.f * FoeShare * GloamRules::FoeHealthScale(Floor);
	Hit.bStagger = bStatus;
	const TArray<AGloamCreature*> Foes = AGloamCreature::HitCircle(GetWorld(), At, Reach, Hit, EGloamTeam::Foe, nullptr);
	if (OutStruck)
	{
		Struck.Append(Foes);
		*OutStruck = MoveTemp(Struck);
	}
	return Foes.Num();
}

void AGloamRootwell::Glare(const FVector& At, const FLinearColor& Colour, float Candela)
{
	Flash->SetRelativeLocation(At + FVector(0.0, 0.0, 130.0));
	Flash->SetLightColor(Colour);
	FlashFull = Candela;
	FlashLeft = 0.35f;
	Flash->SetVisibility(true);
}

// Whoever is held cannot leave a mark. So a loop does not draw together where a tap root is on its way, and no tap root sets out
// for a place where a loop is about to hold somebody or holds him.
bool AGloamRootwell::IsOtherNear(const FHazard& One) const
{
	for (const FHazard& Other : Hazards)
	{
		if (Other.Kind == One.Kind || Other.bGone) { continue; }
		const bool bBusy = Other.State == EState::Warning || (Other.Kind == GloamRootwell::EHazard::Loop && Other.State == EState::Acting);
		if (bBusy && FVector::DistSquared2D(Other.At, One.At) < FMath::Square(GloamRootwell::Apart)) { return true; }
	}
	for (const FFire& Fire : Fires) { if (FVector::DistSquared2D(Fire.At, One.At) < FMath::Square(GloamRootwell::Apart)) { return true; } }
	return false;
}

void AGloamRootwell::TickHazards(float DeltaTime, const FVector& Hero)
{
	const float Waits = DeltaTime * GloamState::HazardClock(this);
	for (FHazard& One : Hazards)
	{
		if (One.bGone) { continue; }
		// One that has begun runs to its end, so that no mark stays behind.
		if (One.State == EState::Waiting && FVector::DistSquared2D(One.At, Hero) > FMath::Square(GloamRootwellHazardsLocal::Awake)) { continue; }
		bool& bSeen = One.Kind == GloamRootwell::EHazard::Loop ? bSeenLoop : bSeenTap;
		if (!bSeen && FVector::DistSquared2D(One.At, Hero) < FMath::Square(GloamRootwellHazardsLocal::SeeNear))
		{
			bSeen = true;
			if (UGloamBookWatch* Watch = UGloamBookWatch::Get(this)) { Watch->NotePage(One.Kind == GloamRootwell::EHazard::Loop ? GloamFieldBook::Place::Snare : GloamFieldBook::Place::TapRoot, 0); }
		}
		One.Clock += One.State == EState::Waiting ? Waits : DeltaTime;
		if (One.Kind == GloamRootwell::EHazard::Loop) { TickLoop(One, DeltaTime); }
		else { TickTap(One, DeltaTime); }
	}
}

// ---------------------------------------------------------------- The root loop

void AGloamRootwell::ShowLoop(const FHazard& One, bool bShut, float Lift)
{
	ShowRow(ESheet::Loops, One.Row, One.At, One.Yaw, bShut || One.bGone ? FVector::ZeroVector : FVector(1.0, 1.0, 1.0 + Lift));
	ShowRow(ESheet::LoopsShut, One.Row, One.At, One.Yaw, bShut && !One.bGone ? FVector(1.0, 1.0, 1.0 + Lift) : FVector::ZeroVector);
}

void AGloamRootwell::TickLoop(FHazard& One, float DeltaTime)
{
	using namespace GloamRootwell;
	using namespace GloamRootwellHazardsLocal;
	UGloamFx* Fx = GetFx();
	switch (One.State)
	{
	case EState::Waiting:
	{
		One.Beat -= DeltaTime;
		if (One.Beat > 0.f || One.bBurning) { return; }
		One.Beat = LooksEvery;
		if (!IsFelt(One.At, LoopFeels) || IsOtherNear(One)) { return; }
		One.State = EState::Warning;
		One.Clock = One.Beat = 0.f;
		if (Fx)
		{
			One.Warned = Fx->WarnCircle(One.At, LoopReach, LoopWarn * GloamState::HazardWarn(this));
			Fx->Cue(EGloamCue::RootCreak, One.At, 1.5f);
		}
		return;
	}
	case EState::Warning:
	{
		// It rises and trembles before it draws together.
		const float Seconds = LoopWarn * GloamState::HazardWarn(this);
		const float Share = FMath::Clamp(One.Clock / Seconds, 0.f, 1.f);
		ShowLoop(One, false, 0.7f * Share + 0.12f * FMath::Sin(One.Clock * 40.f));
		if (One.Clock < Seconds) { return; }
		One.State = EState::Acting;
		One.Clock = 0.f;
		One.Warned = 0;
		ShowLoop(One, true, 0.f);
		TArray<AGloamCreature*> Struck;
		const int32 Foes = Blow(One.At, LoopReach, LoopShare, LoopShare * GloamBook::PlaceStrength(this, EGloamHazard::Snare), EGloamElement::Force, 0.f, false, &Struck);
		for (AGloamCreature* Body : Struck) { if (IsValid(Body) && Body->IsUp()) { Body->Root(LoopHolds); } }
		GloamBook::HazardStruck(this, EGloamHazard::Snare, Foes);
		if (Fx)
		{
			Fx->Cue(EGloamCue::SnareSnap, One.At, Struck.Num() > 0 ? 0.85f : 1.1f);
			Fx->Motes(EGloamMote::Leaf, One.At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 12, 220.f, 0.8f, 1.f);
			Fx->Motes(EGloamMote::Dust, One.At + FVector(0.0, 0.0, 12.0), FVector::UpVector, 10, 160.f, 0.9f, 1.f, Soil);
		}
		if (Struck.Num() > 0) { Glare(One.At, Sap, 22.f); }
		return;
	}
	case EState::Acting:
		if (One.Clock < LoopHolds) { return; }
		One.State = EState::Resting;
		One.Clock = 0.f;
		return;
	default:
		// It lies shut and tired for a while: this is when one can walk over it.
		if (One.Clock < LoopRests - LoopStands) { return; }
		ShowLoop(One, false, -0.6f * FMath::Clamp((LoopRests - One.Clock) / LoopStands, 0.f, 1.f));
		if (One.Clock < LoopRests) { return; }
		One.State = EState::Waiting;
		One.Clock = One.Beat = 0.f;
		return;
	}
}

// ---------------------------------------------------------------- The tap root

void AGloamRootwell::ShowTap(const FHazard& One, float Height)
{
	ShowRow(ESheet::TapRings, One.Row, One.At, One.Yaw, One.bGone ? FVector::ZeroVector : FVector::OneVector);
	ShowRow(ESheet::TapRoots, One.Row, One.At + FVector(0.0, 0.0, FMath::Max(Height, 0.f)), One.Yaw, Height < 0.f || One.bGone ? FVector::ZeroVector : FVector::OneVector);
}

void AGloamRootwell::TickTap(FHazard& One, float DeltaTime)
{
	using namespace GloamRootwell;
	using namespace GloamRootwellHazardsLocal;
	UGloamFx* Fx = GetFx();
	switch (One.State)
	{
	case EState::Waiting:
		if (One.Clock < One.Rest || One.bBurning) { return; }
		if (IsOtherNear(One)) { One.Rest = One.Clock + 0.5f; return; }
		One.State = EState::Warning;
		One.Clock = One.Beat = 0.f;
		if (Fx)
		{
			One.Warned = Fx->WarnCircle(One.At, TapReach, TapWarn * GloamState::HazardWarn(this));
			Fx->Cue(EGloamCue::HazardWarn, One.At, 0.75f);
			Fx->Cue(EGloamCue::RootCreak, One.At, 0.8f);
		}
		return;
	case EState::Warning:
	{
		const float Seconds = TapWarn * GloamState::HazardWarn(this);
		One.Beat -= DeltaTime;
		if (Fx && One.Beat <= 0.f)
		{
			// Crumbs of earth fall where it will come down.
			One.Beat = 0.12f;
			const FVector Crumb = One.At + FVector(Dice.FRandRange(-70.f, 70.f), Dice.FRandRange(-70.f, 70.f), 430.0);
			Fx->Motes(EGloamMote::Dust, Crumb, -FVector::UpVector, 3, 460.f, 0.08f, 1.1f, Soil);
		}
		if (One.Clock < Seconds)
		{
			const float Falls = (One.Clock - Seconds + TapFalls) / TapFalls;
			if (Falls > 0.f) { ShowTap(One, TapHigh * (1.f - Falls)); }
			return;
		}
		One.State = EState::Acting;
		One.Clock = 0.f;
		One.Warned = 0;
		ShowTap(One, 0.f);
		const int32 Foes = Blow(One.At, TapReach, TapShare, TapShare * GloamBook::PlaceStrength(this, GloamFieldBook::Place::TapRoot), EGloamElement::Force, TapPush, true);
		if (Foes > 0) { if (UGloamBookWatch* Watch = UGloamBookWatch::Get(this)) { Watch->NotePage(GloamFieldBook::Place::TapRoot, 1, Foes); } }
		if (Fx)
		{
			Fx->Cue(EGloamCue::TapRoot, One.At);
			Fx->Motes(EGloamMote::Dust, One.At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 34, 420.f, 0.9f, 1.8f, Soil);
			Fx->Motes(EGloamMote::Splinter, One.At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 12, 380.f, 0.8f, 1.f);
			Fx->Ring(One.At, TapReach * 1.3f, 0.4f, EGloamElement::Force);
			Fx->Scar(One.At, TapReach, EGloamElement::Force);
		}
		if (AGloamWizard* Wizard = GetHero(); Wizard && FVector::DistSquared2D(Wizard->GetActorLocation(), One.At) < FMath::Square(700.0)) { Wizard->Shake(0.3f); }
		return;
	}
	case EState::Acting:
		if (One.Clock < TapStands) { return; }
		One.State = EState::Resting;
		One.Clock = 0.f;
		return;
	default:
		// It draws itself up again, slowly first.
		if (One.Clock < TapLeaves) { ShowTap(One, TapHigh * FMath::Square(One.Clock / TapLeaves)); return; }
		ShowTap(One, -1.f);
		One.State = EState::Waiting;
		One.Clock = 0.f;
		One.Rest = Dice.FRandRange(TapFirst, TapLast);
		return;
	}
}

// ---------------------------------------------------------------- Fire: roots burn in a drought

void AGloamRootwell::Heard(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach)
{
	AGloamRootwell* Me = Find(WorldContext);
	if (!Me || !Me->Mode || !Me->Mode->IsFloorReady()) { return; }
	const GloamConditions::FRow* Row = GloamConditions::Find(Me->Mode->GetFloorInfo().Way.Condition);
	if (Row && Row->Rule == GloamConditions::ERule::Drought) { Me->Kindle(GloamRootwellHazardsLocal::Flat(From), GloamRootwellHazardsLocal::Flat(To), Reach); }
}

void AGloamRootwell::Kindle(const FVector& From, const FVector& To, float Reach)
{
	using namespace GloamRootwellHazardsLocal;
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		const FDoor& Door = Doors[Index];
		if (Door.bBurnt || Door.bBurning) { continue; }
		const FVector Across = FVector(-Door.Way.Y, Door.Way.X, 0.0) * Door.Half;
		FVector A, B;
		FMath::SegmentDistToSegmentSafe(From, To, Flat(Door.At) - Across, Flat(Door.At) + Across, A, B);
		if (FVector::DistSquared2D(A, B) < FMath::Square(FMath::Max(Reach, 0.f) + DoorCatches)) { KindleDoor(Index); }
	}
	for (int32 Index = 0; Index < Hazards.Num(); ++Index)
	{
		const FHazard& One = Hazards[Index];
		if (One.bGone || One.bBurning) { continue; }
		if (FMath::PointDistToSegmentSquared(One.At, From, To) < FMath::Square(FMath::Max(Reach, 0.f) + HazardCatches)) { KindleHazard(Index); }
	}
}

void AGloamRootwell::KindleDoor(int32 Index)
{
	FDoor& Door = Doors[Index];
	Door.bBurning = true;
	UGloamFx* Fx = GetFx();
	for (const FFrame& Frame : Door.Frames)
	{
		FFire& Fire = Fires.AddDefaulted_GetRef();
		Fire.At = GloamRootwellHazardsLocal::Flat(Frame.Rest);
		Fire.Door = Index;
		if (Fx) { Fx->WarnCircle(Fire.At, GloamConditions::FireReach, GloamConditions::FireWarn * GloamState::HazardWarn(this)); }
	}
	if (Fx) { Fx->Cue(EGloamCue::HazardWarn, Door.At, 1.1f); }
}

void AGloamRootwell::KindleHazard(int32 Index)
{
	FHazard& One = Hazards[Index];
	if (One.Kind == GloamRootwell::EHazard::Loop)
	{
		// Nobody is held where it is about to burn: one that holds somebody does not catch, one that rises lies down again.
		if (One.State == EState::Acting) { return; }
		if (One.State == EState::Warning)
		{
			if (UGloamFx* Fx = GetFx(); Fx && One.Warned != 0) { Fx->CancelWarning(One.Warned); }
			One.Warned = 0;
			One.State = EState::Waiting;
			ShowLoop(One, false, 0.f);
		}
	}
	One.bBurning = true;                                    // it begins nothing new; a tap root on its way comes down first
	FFire& Fire = Fires.AddDefaulted_GetRef();
	Fire.At = One.At;
	Fire.Hazard = Index;
	if (UGloamFx* Fx = GetFx())
	{
		Fx->WarnCircle(Fire.At, GloamConditions::FireReach, GloamConditions::FireWarn * GloamState::HazardWarn(this));
		Fx->Cue(EGloamCue::HazardWarn, Fire.At, 1.1f);
	}
}

void AGloamRootwell::TickFires(float DeltaTime)
{
	using namespace GloamRootwellHazardsLocal;
	if (Fires.Num() == 0) { return; }
	UGloamFx* Fx = GetFx();
	const float Warns = GloamConditions::FireWarn * GloamState::HazardWarn(this);
	// By number and from a copy of the place: what catches on the way is added behind.
	for (int32 Index = Fires.Num() - 1; Index >= 0; --Index)
	{
		Fires[Index].Clock += DeltaTime;
		Fires[Index].Beat -= DeltaTime;
		const FVector At = Fires[Index].At;
		if (!Fires[Index].bFlames)
		{
			if (Fires[Index].Beat <= 0.f)
			{
				Fires[Index].Beat = 0.12f;
				if (Fx) { Fx->Motes(EGloamMote::Smoke, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 3, 130.f, 0.5f, 1.2f); }
			}
			if (Fires[Index].Clock < Warns) { continue; }
			Fires[Index].bFlames = true;
			Fires[Index].Clock = Fires[Index].Beat = 0.f;
			if (Fx)
			{
				Fx->Pool(At, GloamConditions::FireReach, GloamConditions::FireLasts, EGloamElement::Ember);
				Fx->Cue(EGloamCue::FurnaceLight, At, 1.1f);
			}
			Glare(At, Flame, 60.f);
			// What grows close by catches next, with a warning of its own.
			Kindle(At, At, GloamConditions::FireNext - DoorCatches);
			continue;
		}
		if (Fires[Index].Beat <= 0.f && Fires[Index].Clock < GloamConditions::FireLasts)
		{
			Fires[Index].Beat = GloamConditions::FireEvery;
			Blow(At, GloamConditions::FireReach, GloamConditions::FireShare, GloamConditions::FireShare, EGloamElement::Ember, 0.f, false);
			if (Fx) { Fx->Motes(EGloamMote::Ember, At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 16, 260.f, 0.6f, 1.2f); }
		}
		if (Fires[Index].Clock < GloamConditions::FireLasts) { continue; }
		const FFire Done = Fires[Index];
		Fires.RemoveAtSwap(Index, EAllowShrinking::No);
		BurnDown(Done, false);
	}
}

void AGloamRootwell::BurnDown(const FFire& Fire, bool bQuiet)
{
	UGloamFx* Fx = bQuiet ? nullptr : GetFx();
	if (Doors.IsValidIndex(Fire.Door) && !Doors[Fire.Door].bBurnt)
	{
		FDoor& Door = Doors[Fire.Door];
		Door.bBurnt = true;
		Door.bBurning = false;
		OpenDoor(Fire.Door, true);
		for (const FFrame& Frame : Door.Frames) { for (USceneComponent* Halve : Frame.Halves) { if (Halve) { Halve->SetVisibility(false, true); } } }
		if (Door.Lamp) { Door.Lamp->SetVisibility(false); }
		if (!bQuiet) { FGloamExtrasHand::Flowed(*Mode); }
		if (Fx) { Fx->Motes(EGloamMote::Ash, Door.At + FVector(0.0, 0.0, 120.0), FVector::UpVector, 30, 160.f, 0.9f, 1.4f); }
	}
	if (Hazards.IsValidIndex(Fire.Hazard) && !Hazards[Fire.Hazard].bGone)
	{
		FHazard& One = Hazards[Fire.Hazard];
		One.bGone = true;
		One.bBurning = false;
		if (Fx && One.Warned != 0) { Fx->CancelWarning(One.Warned); }
		if (One.Kind == GloamRootwell::EHazard::Loop) { ShowLoop(One, false, 0.f); }
		else { ShowTap(One, -1.f); }
		if (Fx) { Fx->Scar(One.At, 90.f, EGloamElement::Ember); }
	}
}

bool AGloamRootwell::BurnNear(const FVector& At)
{
	const int32 Before = Fires.Num();
	Kindle(GloamRootwellHazardsLocal::Flat(At), GloamRootwellHazardsLocal::Flat(At), 260.f);
	return Fires.Num() > Before;
}

// ---------------------------------------------------------------- Buds

void AGloamRootwell::PlaceBuds()
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (const FVector& At : GloamRootwell::Buds(FGloamExtrasHand::Layout(*Mode), Info, FGloamExtrasHand::Flow(*Mode), Info.Seed))
	{
		FBud& Bud = Buds.AddDefaulted_GetRef();
		Bud.At = At;
		Bud.Yaw = Dice.FRandRange(0.f, 360.f);
		Bud.Row = AddRow(ESheet::BudsShut, At, Bud.Yaw, true);
		AddRow(ESheet::BudsOpen, At, Bud.Yaw, false);
	}
}

void AGloamRootwell::OpenBud(FBud& Bud, bool bQuiet)
{
	Bud.bSpent = true;
	ShowRow(ESheet::BudsShut, Bud.Row, Bud.At, Bud.Yaw, FVector::ZeroVector);
	ShowRow(ESheet::BudsOpen, Bud.Row, Bud.At, Bud.Yaw, FVector::OneVector);
	UGloamFx* Fx = bQuiet ? nullptr : GetFx();
	if (!Fx) { return; }
	Fx->Cue(EGloamCue::BudOpen, Bud.At);
	Fx->Motes(EGloamMote::Spore, Bud.At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 26, 190.f, 0.9f, 1.2f, GloamRootwellHazardsLocal::Sap);
	Glare(Bud.At, GloamRootwellHazardsLocal::Sap, 26.f);
}

// Each gives once, to whoever is hurt and comes first. Foes know that too.
void AGloamRootwell::TickBuds(float DeltaTime, const FVector& Hero)
{
	using namespace GloamRootwellHazardsLocal;
	if (Buds.Num() == 0) { return; }
	GlintClock -= DeltaTime;
	if (GlintClock <= 0.f)
	{
		GlintClock = 0.9f;
		if (UGloamFx* Fx = GetFx())
		{
			for (const FBud& Bud : Buds)
			{
				if (!Bud.bSpent && FVector::DistSquared2D(Bud.At, Hero) < FMath::Square(GlintNear)) { Fx->Motes(EGloamMote::Glint, Bud.At + FVector(0.0, 0.0, 70.0), FVector::UpVector, 2, 60.f, 0.8f, 0.9f, Sap); }
			}
		}
	}
	BudClock -= DeltaTime;
	if (BudClock > 0.f) { return; }
	BudClock = LooksEvery;
	for (FBud& Bud : Buds)
	{
		if (Bud.bSpent || FVector::DistSquared2D(Bud.At, Hero) > FMath::Square(Awake)) { continue; }
		FBodies Near;
		Everyone(Bud.At, GloamRootwell::BudReach - 32.f, Near);
		for (AGloamCreature* Body : Near)
		{
			const AGloamFoe* Foe = ::Cast<AGloamFoe>(Body);
			if (Body->HealthFraction() > 0.995f || (Foe && (!Foe->IsAwake() || Foe->IsBoss()))) { continue; }
			Body->Heal(Body->GetMaxHealth() * GloamConditions::BudHeals);
			OpenBud(Bud, false);
			break;
		}
	}
}

// ---------------------------------------------------------------- For the console

bool AGloamRootwell::PlaceOfHazard(GloamRootwell::EHazard Kind, const FVector& Near, FVector& Out) const
{
	double Best = TNumericLimits<double>::Max();
	for (const FHazard& One : Hazards)
	{
		const double Far = FVector::DistSquared2D(One.At, Near);
		if (One.Kind != Kind || One.bGone || Far >= Best) { continue; }
		Best = Far;
		Out = One.At;
	}
	return Best < TNumericLimits<double>::Max();
}

bool AGloamRootwell::PlaceOfBud(const FVector& Near, FVector& Out) const
{
	double Best = TNumericLimits<double>::Max();
	for (const FBud& Bud : Buds)
	{
		const double Far = FVector::DistSquared2D(Bud.At, Near);
		if (Bud.bSpent || Far >= Best) { continue; }
		Best = Far;
		Out = Bud.At;
	}
	return Best < TNumericLimits<double>::Max();
}

// A loop has to be stepped into; a tap root comes by itself, so its wait is over.
void AGloamRootwell::SetOff(const FVector& At)
{
	for (FHazard& One : Hazards)
	{
		if (One.State != EState::Waiting || One.bGone || FVector::DistSquared2D(One.At, At) > FMath::Square(500.0)) { continue; }
		One.Beat = 0.f;
		One.Rest = 0.f;
	}
}
