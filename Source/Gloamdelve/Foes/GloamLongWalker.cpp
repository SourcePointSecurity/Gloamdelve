#include "Foes/GloamLongWalker.h"

#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Foes/GloamFoeTools.h"
#include "Foes/GloamWild.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamFallTools.h"
#include "World/GloamFloorParts.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamPickup.h"

#define LOCTEXT_NAMESPACE "GloamLongWalker"

namespace GloamLongWalkerLocal
{
	using namespace GloamWalkerRules;

	constexpr float LegLength = 640.f;                  // of the mesh, see the list
	constexpr float LiftsFor = 2.5f;                    // seconds a foot is in the air
	constexpr float Falls = 0.3f;                       // the last of it straight down
	constexpr float Lift = 620.f;
	constexpr float Leaves = 6.f;                       // seconds until the last leg is out of sight
	constexpr float Hears = 5200.f;
	constexpr int32 DiceOfCellar = 110;

	void Hide(USceneComponent* Part, bool bHidden) { if (Part) { Part->SetVisibility(!bHidden, true); } }
}

AGloamLongWalker::AGloamLongWalker() { PrimaryActorTick.bCanEverTick = false; }

bool AGloamLongWalker::IsWalker(const AActor* Who) { return Who && Who->IsA<AGloamLongWalker>(); }

void AGloamLongWalker::Arrive(AGloamGameMode& InMode)
{
	using namespace GloamLongWalkerLocal;
	Mode = &InMode;
	TArray<FIntPoint> Rooms;
	for (const FGloamRoom& Room : FGloamExtrasHand::Layout(InMode).Rooms) { if (Room.Cells.Num() > 3) { Rooms.Add(Room.Centre); } }
	const FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(InMode);
	Ways = GloamWalkerRules::Make(InMode.GetFloorInfo(), Rooms, [&Flow](const FVector& At) { return Flow.IsFree(At, 150.f); });
	Cellars.SetNum(Ways.Num());
	for (FLeg& Leg : Legs)
	{
		Leg.Seat = MakeSeat(nullptr, FVector(0.0, 0.0, -4000.0), 0.f);
		MakeBody(Leg.Seat, TEXT("SM_HazardTapRoot"));
		Hide(Leg.Seat, true);
	}
	Shadow = MakeSeat(nullptr, FVector(0.0, 0.0, -4000.0), 0.f);
	UStaticMeshComponent* Dark = MakeBody(Shadow, TEXT("SM_SiltMound"));
	if (Dark) { Dark->SetCastShadow(false); }
	Tint(Dark, FLinearColor(0.004f, 0.005f, 0.008f), 0.f);
	Hide(Shadow, true);
}

void AGloamLongWalker::ShowCellar(int32 Number)
{
	using namespace GloamLongWalkerLocal;
	if (!Ways.IsValidIndex(Number) || !Ways[Number].Feet.IsValidIndex(Ways[Number].Cellar)) { return; }
	FCellar& Cellar = Cellars[Number];
	const FVector At = Ways[Number].Feet[Ways[Number].Cellar];
	if (!Cellar.Shut)
	{
		// Shut it is a flat sunk place with a little light in its cracks: whoever has seen one opened knows the next.
		Cellar.Shut = MakeSeat(nullptr, At, 40.f, FVector(1.5, 1.5, 0.16));
		MakeBody(Cellar.Shut, TEXT("SM_SiltMound"));
		Cellar.Open = MakeSeat(nullptr, At, 20.f, FVector(0.62, 0.62, 0.1));
		MakeBody(Cellar.Open, TEXT("SM_WellMouth"));
		Cellar.Light = MakeLight(nullptr, At + FVector(0.0, 0.0, 70.0), FLinearColor(1.f, 0.7f, 0.3f), 5.f, 260.f);
	}
	Hide(Cellar.Shut, Cellar.bOpen);
	Hide(Cellar.Open, !Cellar.bOpen);
	if (Cellar.Light && Cellar.bOpen) { Cellar.Light->SetIntensity(28.f); Cellar.Light->SetAttenuationRadius(620.f); }
}

void AGloamLongWalker::Begin()
{
	Skip();
	for (int32 Number = 0; Number < Ways.Num(); ++Number) { ShowCellar(Number); }
}

void AGloamLongWalker::Skip()
{
	using namespace GloamLongWalkerLocal;
	Way = 0;
	while (Ways.IsValidIndex(Way) && Clock >= Ways[Way].End() + Leaves) { ++Way; }
	NextTread = 0;
	Warned = INDEX_NONE;
	bCalled = false;
	if (!Ways.IsValidIndex(Way)) { return; }
	// A step whose shadow would already be there does not count any more: nobody is trodden on without having seen it.
	while (NextTread < Ways[Way].Feet.Num() && Ways[Way].Begin + NextTread * StepEvery - Warning < Clock) { ++NextTread; }
	bCalled = NextTread > 0;
}

void AGloamLongWalker::Stand(int32 Leg, const FVector& Foot, const FVector& Body)
{
	const FVector Up = Body - Foot;
	Legs[Leg].At = Foot;
	Legs[Leg].Seat->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Up).ToQuat(), Foot, FVector(0.62, 0.62, Up.Size() / GloamLongWalkerLocal::LegLength)));
}

void AGloamLongWalker::Step(float DeltaTime)
{
	using namespace GloamLongWalkerLocal;
	Clock += DeltaTime;
	if (!Mode || !Ways.IsValidIndex(Way)) { return; }
	const FCrossing& Now = Ways[Way];
	AGloamWizard* Hero = GetHero();
	UGloamFx* Fx = GetFx();
	if (!bCalled && Clock >= Now.Begin - Calls)
	{
		bCalled = true;
		if (Fx && Hero) { Fx->Cue(EGloamCue::WalkerCall, Hero->GetActorLocation() - Now.Heading * 1200.0); }
		Tell(Way == 0 ? LOCTEXT("Comes", "Something as tall as masts is crossing the floor. It does not see you") : LOCTEXT("Again", "The Long Walker comes back, another way"));
	}
	if (Clock < Now.Begin - LiftsFor) { return; }
	if (Clock >= Now.End() + Leaves)
	{
		for (FLeg& Leg : Legs) { Hide(Leg.Seat, true); }
		Hide(Shadow, true);
		bShown = false;
		++Way;
		NextTread = 0;
		Warned = INDEX_NONE;
		bCalled = false;
		return;
	}

	const float Stage = (Clock - Now.Begin) / StepEvery;                 // 0: the first foot comes down
	// Its body, as far as it has gone; the hips are up there. Only the legs are ever seen.
	auto BodyAt = [&Now](float Number) -> FVector
	{
		const int32 Most = Now.Feet.Num() - 1;
		const int32 Low = FMath::Clamp(FMath::FloorToInt32(Number), 0, Most);
		const int32 Next = FMath::Min(Low + 1, Most);
		const FVector Middle = FMath::Lerp(Now.Feet[Low], Now.Feet[Next], static_cast<double>(FMath::Clamp(Number - Low, 0.f, 1.f)));
		return Middle + Now.Heading * (GloamWalkerRules::Stride * (Number < 0.f ? Number : FMath::Max(0.f, Number - Most))) + FVector(0.0, 0.0, GloamWalkerRules::High);
	};
	const FVector Body = BodyAt(Stage);
	if (!bShown)
	{
		bShown = true;
		for (int32 Leg = 0; Leg < GloamWalkerRules::Legs; ++Leg) { Hide(Legs[Leg].Seat, false); }
	}
	for (int32 Leg = 0; Leg < GloamWalkerRules::Legs; ++Leg)
	{
		// The last step of this leg that has begun, and the one before.
		const int32 Reached = FMath::FloorToInt32(Stage + LiftsFor / StepEvery);
		int32 To = Reached - ((Reached - Leg) % GloamWalkerRules::Legs + GloamWalkerRules::Legs) % GloamWalkerRules::Legs;
		auto FootOf = [&Now](int32 Number) -> FVector
		{
			// Before the first and after the last it stands beyond the rim of the floor.
			if (Now.Feet.IsValidIndex(Number)) { return Now.Feet[Number]; }
			const int32 Near = Number < 0 ? 0 : Now.Feet.Num() - 1;
			return Now.Feet[Near] + Now.Heading * (GloamWalkerRules::Stride * (Number - Near));
		};
		const FVector Goal = FootOf(To);
		const float Left = (To - Stage) * StepEvery;                     // seconds until it stands; below zero: it does
		FVector Foot = Goal;
		if (Left > 0.f)
		{
			const float Share = FMath::Clamp((LiftsFor - Left) / (LiftsFor - Falls), 0.f, 1.f);
			Foot = FMath::Lerp(FootOf(To - GloamWalkerRules::Legs), Goal, static_cast<double>(FMath::SmoothStep(0.f, 1.f, Share)));
			Foot.Z = Left > Falls ? Lift * FMath::Sin(FMath::Min(1.f, Share * 2.f) * UE_HALF_PI) : Lift * Left / Falls;
		}
		Stand(Leg, Foot, Body);
	}

	if (NextTread >= Now.Feet.Num()) { Hide(Shadow, true); return; }
	const FVector There = Now.Feet[NextTread];
	const float Until = Now.Begin + NextTread * StepEvery - Clock;
	if (Until <= Warning && Warned != NextTread)
	{
		Warned = NextTread;
		Hide(Shadow, false);
		if (Fx) { Fx->WarnCircle(There, Radius, FMath::Max(0.05f, Until)); }
	}
	if (Until <= Warning && Shadow)
	{
		// The mound is 180 wide and 40 high; flattened it is a dark round that grows to the size of the mark.
		const double Wide = Radius * 2.0 / 180.0 * FMath::Lerp(0.35, 0.98, static_cast<double>(1.f - FMath::Clamp(Until / Warning, 0.f, 1.f)));
		Shadow->SetWorldTransform(FTransform(FQuat::Identity, There + FVector(0.0, 0.0, 0.5), FVector(Wide, Wide, 0.05)));
	}
	if (Until <= 0.f)
	{
		Hide(Shadow, true);
		Tread(Now, NextTread);
		++NextTread;
	}
}

void AGloamLongWalker::Tread(const GloamWalkerRules::FCrossing& Now, int32 Number)
{
	using namespace GloamLongWalkerLocal;
	const FVector At = Now.Feet[Number];
	AGloamWizard* Hero = GetHero();
	const double Far = Hero ? FVector::Dist2D(Hero->GetActorLocation(), At) : 1.0e9;
	if (UGloamFx* Fx = GetFx(); Fx && Far < Hears)
	{
		Fx->Cue(EGloamCue::WalkerStep, At);
		if (Far < 2600.0)
		{
			Fx->Ring(At, Radius * 1.25f, 0.45f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Dust, At + FVector(0.0, 0.0, 12.0), FVector::UpVector, 26, 420.f, 1.2f, 1.7f);
			Fx->Motes(EGloamMote::Chip, At + FVector(0.0, 0.0, 12.0), FVector::UpVector, 14, 560.f, 0.9f, 1.f);
			Fx->Scar(At, Radius * 0.7f, EGloamElement::Force);
		}
		if (Hero) { Hero->Shake(static_cast<float>(FMath::Clamp(1.0 - Far / 3200.0, 0.0, 1.0)) * 0.9f); }
	}

	const double Under = GloamFair::OutOfCircle(Radius);                 // the same as every circle of a foe
	if (Hero && Far < Under && !FGloamExtrasHand::Dodges(*Hero))
	{
		GloamFallTools::Drain(*Hero, HeroShare, EGloamElement::Force);
		if (IsActorBeingDestroyed()) { return; }
	}
	for (int32 Index = 0; Index < AGloamCreature::HeroSide(GetWorld()).Num(); ++Index)
	{
		AGloamCreature* Friend = AGloamCreature::HeroSide(GetWorld())[Index].Get();
		if (Friend && Friend != AGloamWizard::Find(this) && Friend->IsUp() && FVector::Dist2D(Friend->GetActorLocation(), At) < Under) { GloamFallTools::Strike(*Friend, HeroShare, EGloamElement::Force, At, 300.f, this); }
	}
	// By number: whoever falls may leave somebody behind who joins the list.
	for (int32 Index = 0; Index < Mode->GetFoes().Num(); ++Index)
	{
		AGloamFoe* Foe = Mode->GetFoes()[Index].Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBoss() || Foe->IsBuried() || FVector::Dist2D(Foe->GetActorLocation(), At) > Under) { continue; }
		GloamFallTools::Strike(*Foe, Foe->IsElite() ? EliteShare : 40.f, EGloamElement::Force, At, 380.f, this);
	}
	Mode->SmashCircle(At, Radius, this);
	UGloamWild::Scare(this, At, 1700.f);
	if (Number == Now.Cellar) { OpenCellar(Way); }
}

void AGloamLongWalker::OpenCellar(int32 Number)
{
	if (!Cellars.IsValidIndex(Number) || Cellars[Number].bOpen) { return; }
	Cellars[Number].bOpen = true;
	ShowCellar(Number);
	const FVector At = Ways[Number].Feet[Ways[Number].Cellar];
	const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Walker, GloamLongWalkerLocal::DiceOfCellar + Number);
	FGloamExtrasHand::DropLoot(*Mode, At, 3, 0.5f, EGloamRarity::Etched);
	for (int32 Pile = 0; Pile < 4; ++Pile) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 3 + Mode->GetFloorInfo().Floor / 2, At); }
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::SmashPot, At, 0.7f);
		Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 24, 360.f, 0.8f, 1.f, FLinearColor(1.f, 0.72f, 0.3f));
	}
	Tell(LOCTEXT("Cellar", "Its foot has broken a cellar open"), FLinearColor(1.f, 0.78f, 0.4f));
}

// ---------------------------------------------------------------- What is kept

uint32 AGloamLongWalker::Mark() const
{
	uint32 Open = 0;
	for (const FCellar& Cellar : Cellars) { Open += Cellar.bOpen ? 1 : 0; }
	return 1u + Open + static_cast<uint32>(Way) * 8u;
}

void AGloamLongWalker::Write(GloamFloorCodec::FWriter& Out) const
{
	int64 Open = 0;
	for (int32 Number = 0; Number < Cellars.Num(); ++Number) { Open |= Cellars[Number].bOpen ? int64(1) << Number : 0; }
	Out.Row();
	Out.Real("Clock", Clock);
	Out.Int("Open", Open);
	// Which step it was is asked of what stood there then, and by now other things may have been broken.
	for (int32 Number = 0; Number < Ways.Num(); ++Number)
	{
		Out.Int(Number == 0 ? "StepA" : "StepB", Ways[Number].Cellar + 1);
		Out.Int(Number == 0 ? "CellA" : "CellB", Ways[Number].Cellar != INDEX_NONE ? Mode->GetFloorInfo().ToIndex(Ways[Number].CellarAt) : 0);
	}
}

void AGloamLongWalker::Read(const GloamFloorCodec::FReader& In)
{
	const GloamFloorCodec::FRow Row = In.Row("PartWalker", 0);
	Clock = FMath::Clamp(Row.Real("Clock"), 0.f, 86400.f);
	const int64 Open = Row.Int("Open");
	for (int32 Number = 0; Number < Ways.Num(); ++Number)
	{
		Cellars[Number].bOpen = (Open & (int64(1) << Number)) != 0;
		const int32 Tread1 = Row.Int32(Number == 0 ? "StepA" : "StepB") - 1;
		const int32 Place = Row.Int32(Number == 0 ? "CellA" : "CellB");
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		const FIntPoint Cell = Info.Cells.IsValidIndex(Place) ? FIntPoint(Place % Info.Width, Place / Info.Width) : FIntPoint(-1, -1);
		const bool bGood = Ways[Number].Feet.IsValidIndex(Tread1) && Info.IsOpen(Cell);
		Ways[Number].Cellar = bGood ? Tread1 : INDEX_NONE;
		Ways[Number].CellarAt = bGood ? Cell : FIntPoint(-1, -1);
		if (bGood) { Ways[Number].Feet[Tread1] = Info.CellToWorld(Cell); }
	}
}

void AGloamLongWalker::AddMarks(TArray<FVector>& Out) const
{
	if (!Ways.IsValidIndex(Way) || Clock <= Ways[Way].Begin - GloamWalkerRules::Calls || !Ways[Way].Feet.IsValidIndex(NextTread)) { return; }
	const FVector At = Ways[Way].Feet[NextTread];
	if (Mode->GetFloorInfo().IsOpen(Mode->GetFloorInfo().WorldToCell(At))) { Out.Add(At); }
}

// ---------------------------------------------------------------- For the console

void AGloamLongWalker::Call()
{
	if (!Ways.IsValidIndex(Way) || Clock > Ways[Way].Begin - GloamWalkerRules::Calls) { return; }
	Clock = Ways[Way].Begin - GloamWalkerRules::Calls;
}

bool AGloamLongWalker::SkipTo(bool bCellar, FVector& Out)
{
	for (int32 Crossing = Way; Crossing < Ways.Num(); ++Crossing)
	{
		const GloamWalkerRules::FCrossing& One = Ways[Crossing];
		for (int32 Number = Crossing == Way ? NextTread : 0; Number < One.Feet.Num(); ++Number)
		{
			const float Then = One.Begin + Number * GloamWalkerRules::StepEvery - 2.f;
			const bool bWanted = bCellar ? Number == One.Cellar : Mode->GetFloorInfo().IsOpen(Mode->GetFloorInfo().WorldToCell(One.Feet[Number]));
			if (!bWanted || Then < Clock) { continue; }
			Clock = Then;
			Out = One.Feet[Number];
			Skip();
			return true;
		}
	}
	return false;
}

FString AGloamLongWalker::Report() const
{
	FString Words = FString::Printf(TEXT("%.1f s, way %d, step %d"), Clock, Way, NextTread);
	for (int32 Number = 0; Number < Ways.Num(); ++Number)
	{
		Words += FString::Printf(TEXT("; way %d: from %.0f to %.0f s, %d steps, cellar at step %d%s"), Number, Ways[Number].Begin, Ways[Number].End(), Ways[Number].Feet.Num(), Ways[Number].Cellar,
			Cellars[Number].bOpen ? TEXT(", open") : TEXT(""));
	}
	return Words;
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamLongWalkerLocal
{
	struct FWalkerPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartWalker"; }
		virtual int32 Order() const override { return 50; }                             // the console may take the roof off: before the sky asks
		virtual void Opens() override { GloamBelow::Open(GloamBelow::EPart::Walker); }

		virtual bool Make(AGloamGameMode& Mode) override
		{
			FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			if (GloamFallTools::Forced().bWalker && !Info.bBossFloor && !FGloamExtrasHand::IsReopening(Mode) && !Info.Below.HasOwnPlan() && FGloamExtrasHand::Layout(Mode).Levels.Num() <= 1)
			{
				Info.Below.bWalker = true;
				Info.Below.bShoal = false;
				if (!Info.Below.IsOpenSky() && GloamBelow::MayBeOpen(Info.Biome)) { Info.Below.Light = EGloamSkyLight::Noon; }
			}
			return false;
		}
		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (!Mode.GetFloorInfo().Below.bWalker || Mode.GetFloorInfo().bBossFloor) { return; }
			AGloamLongWalker* Walker = Mode.GetWorld()->SpawnActor<AGloamLongWalker>();
			if (Walker) { Walker->Arrive(Mode); }
			Now = Walker;
		}
		virtual void Ready(AGloamGameMode& Mode) override { if (AGloamLongWalker* Walker = Now.Get()) { Walker->Begin(); } }
		virtual void Tick(AGloamGameMode& Mode, float DeltaTime) override { if (AGloamLongWalker* Walker = Now.Get()) { Walker->Step(DeltaTime); } }
		virtual void Leave(AGloamGameMode& Mode) override { Now.Reset(); }
		virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override { if (const AGloamLongWalker* Walker = Now.Get()) { Walker->AddMarks(Out); } }
		virtual uint32 Mark(const AGloamGameMode& Mode) const override { const AGloamLongWalker* Walker = Now.Get(); return Walker ? Walker->Mark() : 0u; }
		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override { if (const AGloamLongWalker* Walker = Now.Get()) { Walker->Write(Out); } }
		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override { if (AGloamLongWalker* Walker = Now.Get()) { Walker->Read(In); } }

	private:
		TWeakObjectPtr<AGloamLongWalker> Now;
	};
}
static GloamLongWalkerLocal::FWalkerPart GloamLongWalkerPart;

#undef LOCTEXT_NAMESPACE
