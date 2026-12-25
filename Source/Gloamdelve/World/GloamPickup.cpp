#include "GloamPickup.h"

#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "GloamHarbourRafts.h"
#include "Hero/GloamVowHand.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamFast.h"
#include "Rules/GloamFindSounds.h"
#include "Rules/GloamForge.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "GloamPickup"

namespace GloamPickupLocal
{
	constexpr float FlightSeconds = 0.45f;
	constexpr float TouchReach = 95.f;
	constexpr float PullReach = 300.f;
	constexpr float PullSpeed = 950.f;
	constexpr float HaulSpeed = 1500.f;         // when something else pulls it
	constexpr float MoteHeal = 0.08f;
}

void AGloamPickup::HoldItem(const FGloamItem& InItem, const FVector& Landing)
{
	Item = InItem;
	What = EGloamPickup::Item;
	Configure(EGloamUsable::Loot);
	Reach = 190.f;
	DressBody(TEXT("SM_LootSatchel"));

	const FLinearColor Colour = GloamRarityColour(Item.Rarity);
	const int32 Rank = GloamRarityRank(Item.Rarity);
	SetLight(Colour, 4.f + 5.f * Rank, 260.f + 70.f * Rank);
	if (Rank >= GloamRarityRank(EGloamRarity::Etched))
	{
		// An upright shaft of light, taller for better finds, so loot can be read from across a room.
		const float Tall = 90.f + 90.f * Rank;
		DressExtra(TEXT("SM_FxBeam"), FVector(0.f, 0.f, 26.f + Tall * 0.5f), FVector::ZeroVector, FRotator(90.f, 0.f, 0.f),
			FVector(Tall / 100.f, 0.035f, 0.035f));
		UGloamAssets* Assets = UGloamAssets::Get(this);
		UMaterialInterface* Shine = Assets ? Assets->Material(EGloamMat::Glow) : nullptr;
		if (Shine && Extra->GetStaticMesh())
		{
			if (UMaterialInstanceDynamic* Mid = Extra->CreateDynamicMaterialInstance(0, Shine)) { UGloamAssets::Paint(Mid, Colour, 1.5f); }
			Extra->SetCastShadow(false);
		}
	}
	if (Rank >= GloamRarityRank(EGloamRarity::Moonlit))
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Beam = Fx->LootBeam(FVector(Landing.X, Landing.Y, 0.0), Item.Rarity); }
	}
	Launch(Landing);
	bWillSound = FVector::DistSquared2D(LaunchedFrom, RestsAt) > 1.0;      // not on a floor that is put up again: there it lies already
	if (bWillSound) { GloamFindSounds::Thrown(this, Item.Rarity); }
}

void AGloamPickup::HoldLens(const FGloamLens& InLens, const FVector& Landing)
{
	Lens = InLens;
	What = EGloamPickup::Lens;
	Configure(EGloamUsable::Loot);
	DressBody(TEXT("SM_LootLens"));
	Hover = 26.f;
	SetLight(GloamRules::Lens(Lens.Kind).Colour, 12.f, 420.f);
	Launch(Landing);
}

void AGloamPickup::HoldPart(EGloamPart InPart, int32 InAmount, const FVector& Landing)
{
	Holds = InPart;
	Amount = FMath::Max(1, InAmount);
	What = EGloamPickup::Part;
	Configure(EGloamUsable::Loot);
	const FName Own = GloamHarbourRafts::Pick(GloamParts::Mesh(Holds).ToString());
	DressBody(Own.IsNone() ? GloamParts::StandIn(Holds) : Own);
	Hover = 34.f;
	// What a boss leaves is seen from across the arena.
	const bool bBoss = GloamParts::GroupOf(Holds) == GloamParts::EGroup::Boss;
	SetLight(GloamParts::Colour(Holds), bBoss ? 26.f : 9.f, bBoss ? 620.f : 330.f);
	Launch(Landing);
}

void AGloamPickup::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Beam != 0)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->EndPool(Beam); }
		Beam = 0;
	}
	Super::EndPlay(Reason);
}

void AGloamPickup::HoldLoose(EGloamPickup InWhat, int32 InAmount, const FVector& Landing)
{
	What = InWhat;
	Amount = InAmount;
	Configure(EGloamUsable::Loot);
	switch (What)
	{
	case EGloamPickup::Filings: DressBody(TEXT("SM_LootFilings")); break;
	case EGloamPickup::Tonic:   DressBody(TEXT("SM_LootTonic")); SetLight(FLinearColor(1.f, 0.58f, 0.22f), 8.f, 300.f); break;
	default:                    DressBody(TEXT("SM_WarmMote")); Hover = 55.f; SetLight(FLinearColor(1.f, 0.40f, 0.18f), 8.f, 300.f); break;
	}
	Launch(Landing);
}

void AGloamPickup::Launch(const FVector& Landing)
{
	LaunchedFrom = GetActorLocation();
	RestsAt = FVector(Landing.X, Landing.Y, 0.0);
}

void AGloamPickup::PullTo(const FVector& To)
{
	if (What == EGloamPickup::Item || IsActorBeingDestroyed()) { return; }
	const AGloamGameMode* Delve = AGloamGameMode::Get(this);
	const FVector Goal = Delve ? Delve->ClampToFloor(RestsAt, FVector(To.X, To.Y, 0.0)) : To;
	PulledTo = FVector(Goal.X, Goal.Y, 0.0);
	bPulled = true;
}

void AGloamPickup::Wash(const FVector& To)
{
	if (IsActorBeingDestroyed()) { return; }
	Launch(To);
	Age = 0.f;
	bPulled = false;
	SetActorTickEnabled(true);                              // an item that lies still sleeps
	if (Beam != 0) { if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->MovePool(Beam, RestsAt); } }
}

FText AGloamPickup::GetVerb() const
{
	return FText::Format(LOCTEXT("TakeItem", "Take {0}"), FText::FromString(Item.Name));
}

void AGloamPickup::Use(AGloamWizard* Wizard)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!CanUse() || !Hero || !Item.IsValid() || IsActorBeingDestroyed()) { return; }
	UGloamUi* Ui = UGloamUi::Get(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Hero->AddItem(Item))
	{
		if (Ui) { Ui->Toast(LOCTEXT("PackFull", "Your satchel is full"), FLinearColor(1.f, 0.25f, 0.20f)); }
		if (Fx) { Fx->CueUi(EGloamCue::Denied); }
		return;
	}
	if (Ui) { Ui->Toast(FText::FromString(Item.Name), GloamRarityColour(Item.Rarity)); }
	GloamFindSounds::Taken(this, GetActorLocation(), Item.Rarity);
	Destroy();
}

bool AGloamPickup::Collect(AGloamWizard* Wizard)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	switch (What)
	{
	case EGloamPickup::Filings:
		if (!Hero) { return false; }
		if (const AGloamGameMode* Delve = AGloamGameMode::Get(this)) { Amount = FMath::RoundToInt32(Amount * Delve->FilingsScale()); }
		Amount = FMath::RoundToInt32(Amount * GloamForge::FilingsShare(Hero->Data()));
		Hero->AddFilings(Amount);
		if (Fx) { Fx->Cue(EGloamCue::Filings, GetActorLocation()); }
		return true;
	case EGloamPickup::Tonic:
		if (Wizard->GetTonics() >= UGloamHarbour::MostTonics(this)) { return false; }
		Wizard->AddTonic(Amount);
		if (Fx) { Fx->Cue(EGloamCue::TonicFound, GetActorLocation()); }
		return true;
	case EGloamPickup::Mote:
		if (Wizard->HealthFraction() >= 0.999f) { return false; }
		Wizard->Heal(Wizard->GetMaxHealth() * GloamPickupLocal::MoteHeal);
		if (Fx) { Fx->Cue(EGloamCue::MoteTaken, GetActorLocation()); }
		return true;
	case EGloamPickup::Lens:
	{
		if (!Hero || !Lens.IsValid()) { return false; }
		UGloamUi* Ui = UGloamUi::Get(this);
		const FGloamLensInfo& Row = GloamRules::Lens(Lens.Kind);
		if (!Hero->AddLens(Lens))
		{
			if (FullLeft <= 0.f && Ui) { Ui->Toast(LOCTEXT("TrayFull", "The lens tray is full. Join some, or salvage some"), FLinearColor(1.f, 0.25f, 0.20f)); }
			FullLeft = 8.f;
			return false;
		}
		if (Ui) { Ui->Toast(FText::Format(LOCTEXT("GotLens", "{0} lens, quality {1}"), Row.Name, Lens.Quality), Row.Colour); }
		if (Fx)
		{
			Fx->Cue(EGloamCue::LensSet, GetActorLocation());
			Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 16, 240.f, 0.7f, 1.f, Row.Colour);
		}
		return true;
	}
	case EGloamPickup::Part:
	{
		if (!Hero || Holds == EGloamPart::None) { return true; }
		const EGloamPart Found = Holds;
		const int32 Count = Amount;
		Hero->Change([Found, Count](FGloamHeroSave& Data) { GloamParts::Add(Data, Found, Count); return true; });
		if (Fx)
		{
			Fx->Cue(GloamParts::GroupOf(Found) == GloamParts::EGroup::Boss ? EGloamCue::PickupStoried : EGloamCue::Pickup, GetActorLocation(), 0.85f);
			Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 10, 220.f, 0.7f, 0.8f, GloamParts::Colour(Found));
		}
		FGloamDeed Deed;
		Deed.What = EGloamDeed::PartFound;
		Deed.Part = Found;
		Deed.Count = Count;
		Deed.At = GetActorLocation();
		GloamDeeds::Tell(this, Deed);
		return true;
	}
	default:
		return false;
	}
}

void AGloamPickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Age += DeltaTime;
	FullLeft = FMath::Max(0.f, FullLeft - DeltaTime);
	const float Flight = FMath::Clamp(Age / GloamPickupLocal::FlightSeconds, 0.f, 1.f);
	if (Flight < 1.f)
	{
		FVector At = FMath::Lerp(LaunchedFrom, RestsAt, Flight);
		At.Z = FMath::Lerp(LaunchedFrom.Z, RestsAt.Z + Hover, double(Flight)) + FMath::Sin(Flight * UE_PI) * 110.f;
		SetActorLocationAndRotation(At, FRotator(0.f, 540.f * Flight, 0.f));
		return;
	}

	if (What == EGloamPickup::Item)
	{
		SetActorLocation(RestsAt);
		if (bWillSound) { bWillSound = false; GloamFindSounds::Landed(this, RestsAt, Item.Rarity); }
		// It waits for a press and never moves again. The prompt is the game mode's work.
		if (GloamFast::Sleep())
		{
			SetActorTickEnabled(false);
			GloamFast::Note(GloamFast::ECount::FellAsleep);
		}
		return;
	}

	if (bPulled)
	{
		const FVector Left = PulledTo - RestsAt;
		const double Stride = GloamPickupLocal::HaulSpeed * DeltaTime;
		bPulled = Left.Size2D() > Stride;
		RestsAt = bPulled ? RestsAt + Left.GetSafeNormal2D() * Stride : PulledTo;
	}
	FVector At = RestsAt;
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (Wizard && Wizard->IsUp())
	{
		const bool bWanted = (What == EGloamPickup::Filings && !GloamVowWorld::LeavesFilings(this)) || What == EGloamPickup::Part || (What == EGloamPickup::Lens && FullLeft <= 0.f)
			|| (What == EGloamPickup::Tonic && Wizard->GetTonics() < UGloamHarbour::MostTonics(this))
			|| (What == EGloamPickup::Mote && Wizard->HealthFraction() < 0.999f);
		const FVector Gap = Wizard->GetActorLocation() - RestsAt;
		const double Far = Gap.Size2D();
		if (bWanted && Far < GloamPickupLocal::TouchReach)
		{
			if (Collect(Wizard)) { Destroy(); return; }
		}
		else if (bWanted && Far < GloamPickupLocal::PullReach)
		{
			RestsAt += Gap.GetSafeNormal2D() * FMath::Min<double>(GloamPickupLocal::PullSpeed * DeltaTime, Far);
			At = RestsAt;
		}
	}
	At.Z = Hover + FMath::Sin(Age * 2.6f) * (Hover > 0.f ? 8.f : 0.f);
	SetActorLocationAndRotation(At, FRotator(0.f, Age * 70.f, 0.f));
}

#undef LOCTEXT_NAMESPACE
