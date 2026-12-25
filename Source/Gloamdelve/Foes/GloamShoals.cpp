#include "Foes/GloamShoals.h"

#include "GloamAssets.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamFallTools.h"
#include "World/GloamFloorParts.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamHeights.h"
#include "World/GloamPickup.h"

#define LOCTEXT_NAMESPACE "GloamShoals"

namespace GloamShoalsLocal
{
	using namespace GloamShoalRules;

	constexpr float MoveEvery = 1.f / 45.f;
	constexpr float LooksEvery = 0.2f;
	constexpr float Seen = 3200.f;                      // cm: further away nobody sees them, and they need not be moved
	constexpr float TooNear = 550.f;                    // the hunter does not appear on top of somebody
	constexpr int32 DiceOfHunter = 110;
	constexpr int32 DiceOfHole = 111;

	const TCHAR* MeshOf(EGloamBiome Biome)
	{
		switch (Biome)
		{
		case EGloamBiome::KelpGardens: return TEXT("SM_CritterFish");           // they leap through what stands there
		case EGloamBiome::GlassReef:
		case EGloamBiome::Maw:
		case EGloamBiome::Salt:        return TEXT("SM_CritterCrab");
		case EGloamBiome::StarVault:   return TEXT("SM_CritterMoth");
		default:                       return TEXT("SM_CritterRat");
		}
	}
}

AGloamShoal::AGloamShoal() { PrimaryActorTick.bCanEverTick = false; }

bool AGloamShoal::Arrive(AGloamGameMode& InMode)
{
	using namespace GloamShoalsLocal;
	Mode = &InMode;
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	Run = GloamShoalRules::Make(Info);
	if (!Run.IsValid()) { return false; }
	High = Info.Biome == EGloamBiome::StarVault ? 95.f : 0.f;

	// How each of them runs is looks only, but the same floor may as well show the same shoal.
	FRandomStream Dice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Looks, 5500);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FOne& One = List[Index];
		One.Late = Tail * (Index == 0 ? 0.f : Index == Count - 1 ? 1.f : FMath::Pow(Dice.FRand(), 1.3f));     // most of them near the head
		One.Aside = Dice.FRandRange(-120.f, 120.f);
		One.Phase = Dice.FRandRange(0.f, 20.f);
		One.Size = Dice.FRandRange(1.15f, 1.9f);
	}

	UGloamAssets* Assets = UGloamAssets::Get(this);
	const FGloamMesh Found = Assets ? Assets->Find(MeshOf(Info.Biome)) : FGloamMesh();
	if (Found.Mesh)
	{
		Fix = Found.Fix;
		Sheet = NewObject<UInstancedStaticMeshComponent>(this);
		Sheet->SetMobility(EComponentMobility::Movable);
		Sheet->SetupAttachment(Base);
		Sheet->SetStaticMesh(Found.Mesh);
		if (Found.Material) { Sheet->SetMaterial(0, Found.Material); }
		Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sheet->SetGenerateOverlapEvents(false);
		Sheet->SetCanEverAffectNavigation(false);
		Sheet->SetCastShadow(false);
		Sheet->RegisterComponent();
		TArray<FTransform> Hidden;
		Hidden.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Count);
		Sheet->AddInstances(Hidden, false, true, false);
	}
	Hole = MakeSeat(nullptr, GloamHeights::OnFloor(Run.Way.Last(), 0.5), 15.f, FVector(0.36, 0.36, 0.07));
	MakeBody(Hole, TEXT("SM_WellMouth"));
	Hole->SetVisibility(false, true);
	return true;
}

void AGloamShoal::ShowHole(bool bShow)
{
	if (bHole == bShow) { return; }
	bHole = bShow;
	if (Hole) { Hole->SetVisibility(bShow, true); }
}

void AGloamShoal::Step(float DeltaTime)
{
	using namespace GloamShoalsLocal;
	Clock += DeltaTime;
	if (!Mode || !Run.IsValid() || Clock < Run.Begin || (bAway && Clock > Run.ShutAt() + 1.f)) { return; }
	AGloamWizard* Hero = GetHero();
	UGloamFx* Fx = GetFx();
	if (!bTold)
	{
		bTold = true;
		Tell(LOCTEXT("Heard", "Something small is coming, and very much of it"));
	}

	// One hears them from where they are, but never from so far away that one hears nothing.
	SoundIn -= DeltaTime;
	if (SoundIn <= 0.f && Fx && Hero && Clock < Run.LastIn())
	{
		SoundIn = 1.25f;
		const FVector Off = WhereHead() - Hero->GetActorLocation();
		const float Swell = FMath::Clamp((Clock - Run.Begin) / Sound, 0.f, 1.f);
		const double Far = FMath::Min(Off.Size2D(), FMath::Lerp(1500.0, 500.0, static_cast<double>(Swell)));
		Fx->Cue(EGloamCue::ShoalRush, Hero->GetActorLocation() + Off.GetSafeNormal2D() * Far, 0.9f + 0.15f * Swell);
	}

	if (Clock >= Run.FirstAt() && !bAway)
	{
		MoveIn -= DeltaTime;
		if (MoveIn <= 0.f) { MoveIn = MoveEvery; Move(); }
	}
	LookIn -= DeltaTime;
	if (LookIn > 0.f || Clock < Run.FirstAt()) { return; }
	LookIn = LooksEvery;

	if (Clock >= Run.InHole() - 1.f && Clock < Run.ShutAt())
	{
		ShowHole(true);
		if (!bFound && Hero && FVector::Dist2D(Hero->GetActorLocation(), Run.Way.Last()) < HoleReach) { FindHole(); }
	}
	else if (Clock >= Run.ShutAt() && !bFound && bHole)
	{
		ShowHole(false);
		if (Fx) { Fx->Motes(EGloamMote::Dust, Run.Way.Last(), FVector::UpVector, 10, 120.f, 1.f, 1.f); }
	}

	if (bHunter) { return; }
	// It follows them by the smell. Whoever stands beside their way when it comes past is worth more to it.
	const float Behind = (Clock - Run.FirstAt() - Tail) * Run.Speed - HunterBehind;
	if (Behind <= 0.f) { return; }
	FVector Heading;
	const FVector There = GloamShoalRules::At(Run, Behind, Heading);
	const bool bMeets = Hero && FVector::Dist2D(There, Hero->GetActorLocation()) < HunterSees;
	if (bMeets) { SendHunter(Behind, true); }
	else if (Behind >= Run.Length) { SendHunter(Run.Length * 0.5f, false); }      // it has lost them, and lies down on their way
}

void AGloamShoal::Move()
{
	using namespace GloamShoalsLocal;
	if (!Sheet) { bAway = Clock > Run.LastIn(); return; }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const FVector Here = Hero ? Hero->GetActorLocation() : FVector::ZeroVector;
	const bool bCrab = Mode->GetFloorInfo().Biome == EGloamBiome::GlassReef || Mode->GetFloorInfo().Biome == EGloamBiome::Maw || Mode->GetFloorInfo().Biome == EGloamBiome::Salt;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FOne& One = List[Index];
		const float Along = (Clock - Run.FirstAt() - One.Late) * Run.Speed;
		FTransform Now(FQuat::Identity, FVector(0.0, 0.0, -3000.0), FVector::ZeroVector);
		if (Along > 0.f && Along < Run.Length)
		{
			FVector Heading;
			FVector Spot = GloamShoalRules::At(Run, Along, Heading);
			if (FVector::DistSquared2D(Spot, Here) < FMath::Square(Seen))
			{
				// They fan out on the way and come together at both ends of it. Nobody runs through the hero.
				const float Ends = FMath::Clamp(FMath::Min(Along, Run.Length - Along) / 500.f, 0.05f, 1.f);
				const FVector Aside(-Heading.Y, Heading.X, 0.0);
				Spot += Aside * (Ends * (One.Aside + 26.f * FMath::Sin(Clock * 3.1f + One.Phase)));
				const FVector Off(Spot.X - Here.X, Spot.Y - Here.Y, 0.0);
				const double Far = Off.Size();
				if (Far < 80.0) { Spot += (Far > 1.0 ? Off / Far : Aside) * (80.0 - Far); }
				const float Hop = FMath::Abs(FMath::Sin(Clock * 11.f + One.Phase));
				Spot = GloamHeights::OnFloor(Spot, High + 9.f * Hop);
				const float Yaw = Heading.Rotation().Yaw + 9.f * FMath::Sin(Clock * 3.1f + One.Phase) + (bCrab ? 90.f : 0.f);
				Now = FTransform(FRotator(8.f * (Hop - 0.5f), Yaw, 0.f), Spot, FVector(One.Size));
			}
		}
		Sheet->UpdateInstanceTransform(Index, Fix * Now, true, Index == Count - 1, false);
	}
	if (Clock > Run.LastIn() + 0.5f) { bAway = true; Sheet->SetVisibility(false); }
}

void AGloamShoal::FindHole()
{
	bFound = true;
	const FVector At = Run.Way.Last();
	const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Shoal, GloamShoalsLocal::DiceOfHole);
	FGloamExtrasHand::DropLoot(*Mode, At, 2, 0.5f, EGloamRarity::Etched);
	for (int32 Pile = 0; Pile < 3; ++Pile) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 3 + Mode->GetFloorInfo().Floor / 2, At); }
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::SmashPot, At, 1.2f);
		Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 25.0), FVector::UpVector, 20, 280.f, 0.8f, 0.9f, FLinearColor(0.6f, 1.f, 0.8f));
	}
	Tell(LOCTEXT("Hole", "You have found their hole, and what they carried into it"), FLinearColor(0.55f, 1.f, 0.75f));
}

void AGloamShoal::SendHunter(float Along, bool bAwake)
{
	using namespace GloamShoalsLocal;
	bHunter = true;
	const AGloamWizard* Hero = GetHero();
	FVector Heading;
	FVector Spot = GloamShoalRules::At(Run, Along, Heading);
	// Back along the way it came until it is not on top of him; and when that is too short, further on.
	for (float Back = 0.f; Hero && Back <= Run.Length && FVector::Dist2D(Spot, Hero->GetActorLocation()) < TooNear; Back += 200.f)
	{
		const float Place = Along - Back;
		Spot = GloamShoalRules::At(Run, Place >= 0.f ? Place : Along - Place, Heading);
	}
	FVector Free;
	if (FGloamExtrasHand::Flow(*Mode).FindFreeNear(Spot, 60.f, Free)) { Spot = Free; }
	const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Shoal, DiceOfHunter);
	AGloamFoe* Hunter = FGloamExtrasHand::Elite(*Mode, Spot, bAwake, false, true);
	if (!Hunter) { return; }
	if (!bAwake) { return; }
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Ring(Spot, 240.f, 0.6f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Dust, Spot, FVector::UpVector, 16, 260.f, 1.f, 1.4f);
		Fx->Cue(EGloamCue::BossRoar, Spot, 1.35f);
	}
	Tell(LOCTEXT("Hunter", "This is what they were running from"), FLinearColor(1.f, 0.5f, 0.3f));
}

// ---------------------------------------------------------------- What is kept

uint32 AGloamShoal::Mark() const { return 1u + (bFound ? 1u : 0u) + (bHunter ? 2u : 0u) + (Clock > Run.ShutAt() ? 4u : 0u); }

void AGloamShoal::Write(GloamFloorCodec::FWriter& Out) const
{
	Out.Row();
	Out.Real("Clock", Clock);
	Out.Flag("Found", bFound);
	Out.Flag("Hunter", bHunter);
}

void AGloamShoal::Read(const GloamFloorCodec::FReader& In)
{
	const GloamFloorCodec::FRow Row = In.Row("PartShoal", 0);
	Clock = FMath::Clamp(Row.Real("Clock"), 0.f, 86400.f);
	bFound = Row.Flag("Found");
	bHunter = Row.Flag("Hunter");
	bTold = Clock > Run.Begin;
	bAway = Clock > Run.LastIn();
	ShowHole(bFound);
}

// ---------------------------------------------------------------- For the console

void AGloamShoal::Call() { Clock = FMath::Max(Clock, Run.Begin); }

FVector AGloamShoal::WhereHead() const
{
	FVector Heading;
	return GloamShoalRules::At(Run, (Clock - Run.FirstAt()) * Run.Speed, Heading);
}

FString AGloamShoal::Report() const
{
	return FString::Printf(TEXT("%.1f s; heard at %.0f, run at %.0f, all in at %.0f; %d cells at %.0f cm/s; hole %s, hunter %s"), Clock, Run.Begin, Run.FirstAt(), Run.LastIn(), Run.Way.Num(), Run.Speed,
		bFound ? TEXT("found") : TEXT("not found"), bHunter ? TEXT("came") : TEXT("has not come"));
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamShoalsLocal
{
	struct FShoalPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartShoal"; }
		virtual void Opens() override { GloamBelow::Open(GloamBelow::EPart::Shoal); }

		virtual bool Make(AGloamGameMode& Mode) override
		{
			FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			if (GloamFallTools::Forced().bShoal && !FGloamExtrasHand::IsReopening(Mode) && !GloamFallTools::Forced().bWalker && !Info.bBossFloor && !Info.Below.HasOwnPlan()) { Info.Below.bShoal = true; Info.Below.bWalker = false; }
			return false;
		}
		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (!Mode.GetFloorInfo().Below.bShoal || Mode.GetFloorInfo().bBossFloor) { return; }
			AGloamShoal* Shoal = Mode.GetWorld()->SpawnActor<AGloamShoal>();
			if (Shoal && !Shoal->Arrive(Mode)) { Shoal->Destroy(); Shoal = nullptr; }
			Now = Shoal;
		}
		virtual void Tick(AGloamGameMode& Mode, float DeltaTime) override { if (AGloamShoal* Shoal = Now.Get()) { Shoal->Step(DeltaTime); } }
		virtual void Leave(AGloamGameMode& Mode) override { Now.Reset(); }
		virtual uint32 Mark(const AGloamGameMode& Mode) const override { const AGloamShoal* Shoal = Now.Get(); return Shoal ? Shoal->Mark() : 0u; }
		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override { if (const AGloamShoal* Shoal = Now.Get()) { Shoal->Write(Out); } }
		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override { if (AGloamShoal* Shoal = Now.Get()) { Shoal->Read(In); } }

	private:
		TWeakObjectPtr<AGloamShoal> Now;
	};
}
static GloamShoalsLocal::FShoalPart GloamShoalPart;

#undef LOCTEXT_NAMESPACE
