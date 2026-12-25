#include "World/GloamBarge.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamFloorParts.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamOmens.h"
#include "World/GloamPickup.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamBarge"

namespace GloamBargeLocal
{
	using namespace GloamBargeRules;

	const FLinearColor Amber(1.f, 0.72f, 0.36f);
	const FLinearColor Danger(1.f, 0.36f, 0.24f);
	const FLinearColor Gain(0.40f, 0.95f, 0.78f);
	constexpr double ShoreLoop = 3800.0;                // half the way a thing on the bank makes before it comes again
	constexpr float ShoreSpeed = 430.f;
	constexpr float ThingSpeed = 330.f;
	constexpr double ThingAside = HalfWide + 95.0;      // a blade over the rail still reaches it
	constexpr float BoardWarn = 1.1f;
	constexpr double MarkHigh = 3.0;                    // the planks lie a little above the floor
	constexpr double RudderAlong = -HalfLong + 130.0;
	constexpr int32 LampsInRow = 6;
	constexpr float TollFrom = 5.f;                     // seconds into the arm

	// Numbers of the dice: the ride, its arms and what is in them never share one.
	constexpr int32 WhichWave = 1000;
	constexpr int32 WhichThing = 3000;
	constexpr int32 WhichPrize = 9000;
}

// ---------------------------------------------------------------- Built

FVector AGloamBarge::OnDeck(double Along, double Aside, double High) const { return GloamBargeRules::DeckPoint(FVector(0.0, 0.0, High), Along, Aside, Plan.bAlongX); }

void AGloamBarge::Arrive(AGloamGameMode& InMode)
{
	using namespace GloamBargeLocal;
	Mode = &InMode;
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	Plan = GloamBargeRules::MakePlan(Info.Seed);
	Course = FClock();
	Course.bRight = Plan.bRudderRight;
	Dice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Journey, 102);
	const float BowYaw = Plan.bAlongX ? 0.f : 90.f;

	// Planks over the whole deck: one draw for all of them.
	if (UGloamAssets* Assets = UGloamAssets::Get(this))
	{
		const FGloamMesh Known = Assets->Find(TEXT("SM_Moor_Raft"));
		if (Known.Mesh)
		{
			UInstancedStaticMeshComponent* Planks = NewObject<UInstancedStaticMeshComponent>(this);
			Planks->SetMobility(EComponentMobility::Movable);
			Planks->SetupAttachment(Base);
			Planks->SetStaticMesh(Known.Mesh);
			if (Known.Material) { Planks->SetMaterial(0, Known.Material); }
			Planks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Planks->SetGenerateOverlapEvents(false);
			Planks->SetCanEverAffectNavigation(false);
			Planks->RegisterComponent();
			Parts.Add(Planks);
			for (int32 Along = 0; Along < Long; ++Along)
			{
				for (int32 Aside = 0; Aside < Wide; ++Aside)
				{
					const FVector At = Info.CellToWorld(GloamBargeRules::DeckCell(Along, Aside, Plan.bAlongX)) + FVector(0.0, 0.0, 1.0);
					Planks->AddInstance(Known.Fix * FTransform(FRotator(0.f, BowYaw + ((Along + Aside) % 2) * 180.f, 0.f), At), true);
				}
			}
		}
	}

	// Four lamps in the corners. The two at the bow show where the rudder points.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const bool bBow = Index >= 2;
		const double Along = (bBow ? 1.0 : -1.0) * (HalfLong - 75.0);
		const double Aside = (Index % 2 == 0 ? -1.0 : 1.0) * (HalfWide - 75.0);
		Put(TEXT("SM_LanternStand"), OnDeck(Along, Aside), BowYaw);
		UPointLightComponent* Lamp = MakeLight(nullptr, OnDeck(Along, Aside, 215.0), Amber, 42.f, 1500.f);
		if (bBow) { BowLamps[Index - 2] = Lamp; }
	}

	Put(TEXT("SM_Moor_Post"), OnDeck(RudderAlong, 0.0), BowYaw);
	Wheel = MakeSeat(nullptr, OnDeck(RudderAlong + 25.0, 0.0, 105.0), BowYaw);
	MakeBody(Wheel, TEXT("SM_ValveWheel"));
	MakeLight(nullptr, OnDeck(RudderAlong, 0.0, 190.0), Gain, 14.f, 420.f);
	Rudder = MakeHandle(OnDeck(RudderAlong, 0.0), FText::GetEmpty(), 260.f);
	if (Rudder) { Rudder->OnUsed.BindUObject(this, &AGloamBarge::PullRudder); }
	FGloamExtrasHand::Flow(InMode).AddDisc(OnDeck(RudderAlong, 0.0), 45.f);

	// The banks. They never end: whatever has gone by comes again from ahead.
	const FName Banks[5] = { TEXT("SM_Pillar"), TEXT("SM_WallLow"), TEXT("SM_SiltMound"), TEXT("SM_LanternStand"), TEXT("SM_Halls_Rubble") };
	constexpr int32 Pieces = 22;
	Shore.Reserve(Pieces);
	for (int32 Index = 0; Index < Pieces; ++Index)
	{
		FShore& One = Shore.AddDefaulted_GetRef();
		One.Aside = (Index % 2 == 0 ? -1.0 : 1.0) * (HalfWide + Dice.FRandRange(520.f, 1250.f));
		One.Along = -ShoreLoop + Index * (2.0 * ShoreLoop / Pieces);
		const int32 Look = Index % 5;
		One.Seat = MakeSeat(nullptr, OnDeck(One.Along, One.Aside, -110.0), Dice.FRandRange(0.f, 360.f), FVector(1.4 + 0.5 * Dice.FRand()));
		MakeBody(One.Seat, Banks[Look]);
		if (Look == 3) { MakeLight(One.Seat, FVector(0.0, 0.0, 215.0), Amber, 30.f, 1100.f); }
	}

	// What can be struck and what strikes: made now, so that nothing has to be made while it rides.
	const auto AddThing = [this](EThing Kind, FName Mesh, double High)
	{
		FThing& One = Things.AddDefaulted_GetRef();
		One.Kind = Kind;
		One.Seat = MakeSeat(nullptr, OnDeck(0.0, 0.0, -2000.0), 0.f);
		MakeBody(One.Seat, Mesh);
		One.Light = MakeLight(One.Seat, FVector(0.0, 0.0, High), Amber, 14.f, 520.f);
		One.Seat->SetVisibility(false, true);
	};
	Things.Reserve(16);
	for (int32 Index = 0; Index < 5; ++Index) { AddThing(EThing::Crate, TEXT("SM_SpecimenCrate"), 130.0); }
	for (int32 Index = 0; Index < 5; ++Index) { AddThing(EThing::Lamp, TEXT("SM_LanternStand"), 215.0); }
	for (int32 Index = 0; Index < 3; ++Index) { AddThing(EThing::Post, TEXT("SM_CornerPost"), 170.0); }
	const auto AddProp = [this](EBlow Kind, FName Mesh, const FVector& Scale)
	{
		FProp& One = Props.AddDefaulted_GetRef();
		One.Kind = Kind;
		One.Seat = MakeSeat(nullptr, OnDeck(0.0, 0.0, -2000.0), Plan.bAlongX ? 0.f : 90.f, Scale);
		MakeBody(One.Seat, Mesh);
		One.Seat->SetVisibility(false, true);
	};
	Props.Reserve(12);
	for (int32 Index = 0; Index < 2; ++Index) { AddProp(EBlow::Beam, TEXT("SM_Side_Beam"), FVector(1.0, 3.0, 1.0)); }
	for (int32 Index = 0; Index < 4; ++Index) { AddProp(EBlow::Wall, TEXT("SM_WallSlate"), FVector(1.0, 0.9, 0.7)); }
	for (int32 Index = 0; Index < 2; ++Index) { AddProp(EBlow::Wheel, TEXT("SM_Gears"), FVector(1.4)); }
	for (int32 Index = 0; Index < 4; ++Index) { AddProp(EBlow::Rock, TEXT("SM_Digger_Stone"), FVector(3.0)); }

	for (int32 Side = 0; Side < 2; ++Side)
	{
		Signs[Side] = MakeSeat(nullptr, OnDeck(0.0, 0.0, -2000.0), BowYaw, FVector(1.6));
		MakeBody(Signs[Side], TEXT("SM_Moor_Post"));
		SignLamps[Side] = MakeLight(Signs[Side], FVector(-20.0, 0.0, 160.0), Amber, 90.f, 1200.f);
		Signs[Side]->SetVisibility(false, true);
	}
	Dock = MakeSeat(nullptr, OnDeck(HalfLong + 330.0, 0.0, -2000.0), BowYaw + 90.f);
	MakeBody(Dock, TEXT("SM_Harbour_Dock1"));
	Dock->SetVisibility(false, true);

	FGloamExtrasHand::ShutHatch(InMode);
	ShowRudder();
}

void AGloamBarge::Resume()
{
	using namespace GloamBargeLocal;
	if (!Mode) { return; }
	if (bLanded) { Land(true); return; }
	ShowRudder();
	UE_LOG(LogGloam, Log, TEXT("The barge: %s"), *Report());
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Banner(LOCTEXT("Title", "The Barge"), LOCTEXT("Under", "Three forks. The rudder is at the stern")); }
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::BargeHorn, OnDeck(-HalfLong, 0.0, 100.0)); }
}

// ---------------------------------------------------------------- The rudder

void AGloamBarge::PullRudder(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (!bLanded && Course.Taken < GloamBargeRules::Forks) { SetRudder(!Course.bRight); }
}

void AGloamBarge::SetRudder(bool bRight)
{
	Course.bRight = bRight;
	ShowRudder();
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::RudderTurn, OnDeck(GloamBargeLocal::RudderAlong, 0.0, 100.0), bRight ? 1.05f : 0.95f); }
}

void AGloamBarge::ShowRudder()
{
	using namespace GloamBargeLocal;
	LineKey = INDEX_NONE;
	const bool bWorks = !bLanded && Course.Taken < Forks;
	if (Rudder)
	{
		Rudder->SetVerb(Course.bRight ? LOCTEXT("ToLeft", "Pull the rudder to the left") : LOCTEXT("ToRight", "Pull the rudder to the right"));
		Rudder->SetReady(bWorks);
	}
	if (Wheel) { Wheel->SetRelativeRotation(FRotator(0.f, (Plan.bAlongX ? 0.f : 90.f), Course.bRight ? 40.f : -40.f)); }
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (!BowLamps[Side]) { continue; }
		const bool bThisWay = bWorks && (Side == 1) == Course.bRight;
		BowLamps[Side]->SetLightColor(bThisWay ? Gain : Amber);
		BowLamps[Side]->SetIntensity(bThisWay ? 95.f : 30.f);
	}
}

// ---------------------------------------------------------------- Under way

int32 AGloamBarge::NumUp() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes()) { const AGloamFoe* Foe = Entry.Get(); Count += Foe && Foe->IsUp() ? 1 : 0; }
	return Count;
}

bool AGloamBarge::HasPost() const
{
	for (const FThing& One : Things) { if (One.Kind == GloamBargeRules::EThing::Post && One.bOut && !One.bStruck && FMath::Abs(One.Along) < GloamBargeRules::HalfLong + 500.0) { return true; } }
	return false;
}

void AGloamBarge::SetLight(float Share)
{
	LightShare = Share;
	const float Goal = FMath::Clamp(FMath::Max(GloamOmens::RoomLight(Mode->GetFloorInfo()), 0.3f) * Share, 0.1f, 1.f);
	if (FMath::IsNearlyEqual(Goal, LightNow)) { return; }
	LightNow = Goal;
	FGloamExtrasHand::SetLights(*Mode, Goal);
}

void AGloamBarge::BeginArm(AGloamWizard& Wizard)
{
	using namespace GloamBargeLocal;
	const EStretch Kind = Course.Now(Plan);
	bSignTold = false;
	Waves = NumThings = LampsLit = 0;
	NextBlow = 4.f;
	NextThing = 3.f;
	NextHeal = 4.f;
	ShowRudder();
	for (int32 Side = 0; Side < 2; ++Side) { Signs[Side]->SetVisibility(false, true); }
	if (Kind == EStretch::Count) { return; }
	FightsTaken += IsFight(Kind) ? 1 : 0;
	const FRow& Of = GloamBargeRules::RowOf(Kind);
	SetLight(Of.Light);
	Tell(FText::FromString(Of.Says), IsFight(Kind) ? Danger : Gain);
	Wizard.Shake(0.3f);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::DoorGrind, OnDeck(HalfLong, 0.0), 0.7f);
		const FVector Back = OnDeck(-1.0, 0.0);
		for (const double Side : { -1.0, 1.0 }) { Fx->Motes(EGloamMote::Splash, OnDeck(HalfLong, Side * HalfWide), Back, 40, 420.f, 0.5f, 1.4f); }
	}
	UE_LOG(LogGloam, Log, TEXT("The barge takes %s"), Of.Id);
}

void AGloamBarge::SendWave(double HeroAside, double HeroAlong, float Share, int32 Most, float Health, bool bElite, int32 Which)
{
	using namespace GloamBargeLocal;
	FBoard* Free = nullptr;
	for (FBoard& One : Boards) { if (One.Left <= 0.f) { Free = &One; break; } }
	if (!Free) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	Free->Left = BoardWarn;
	Free->Budget = GloamRules::FoeBudget(Info.Floor) * GloamOmens::FoeBudget(Info) * Share;
	Free->Health = Health;
	Free->Most = Most;
	Free->Which = Which;
	Free->bElite = bElite;
	// Over the rail he is further away from, and the one with a name at the end he is further away from.
	const double Side = HeroAside > 0.0 ? -1.0 : 1.0;
	const double End = HeroAlong > 0.0 ? -1.0 : 1.0;
	Free->At[0] = OnDeck(End * 1150.0, Side * (HalfWide - 160.0));
	Free->At[1] = OnDeck(End * 350.0, Side * (HalfWide - 160.0));
	Free->At[2] = OnDeck(End * -500.0, Side * (HalfWide - 160.0));
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::Plunge, Free->At[0], 1.2f);
		for (const FVector& At : Free->At)
		{
			Fx->Ring(At + FVector(0.0, 0.0, MarkHigh), 170.f, BoardWarn, EGloamElement::Brine);
			Fx->Motes(EGloamMote::Splash, At + (OnDeck(0.0, Side) * 200.0), FVector::UpVector, 26, 420.f, 0.4f, 1.3f);
		}
	}
}

void AGloamBarge::SendBlow(GloamBargeRules::EBlow Kind, double Along, double Aside)
{
	using namespace GloamBargeLocal;
	FBlow* Free = nullptr;
	for (FBlow& One : Blows) { if (One.Kind == EBlow::None) { Free = &One; break; } }
	if (!Free || Kind == EBlow::None) { return; }
	const FBlowRow& Of = GloamBargeRules::BlowOf(Kind);
	*Free = FBlow();
	Free->Kind = Kind;
	Free->Left = Of.Warn;
	Free->Along = Along;
	Free->Aside = Aside;
	Free->Front = HalfLong + 900.0;
	Free->FromSide = Dice.FRand() < 0.5f ? -1.0 : 1.0;
	for (int32 Index = 0; Index < Props.Num(); ++Index)
	{
		if (Props[Index].Kind == Kind && !Props[Index].bUsed) { Props[Index].bUsed = true; Free->Prop = Index; break; }
	}
	UGloamFx* Fx = GetFx();
	if (!Fx) { return; }
	if (Of.bCircle) { Fx->WarnCircle(OnDeck(Along, Aside, MarkHigh), Of.Half, Of.Warn); }
	else if (Of.bAcross) { Fx->WarnLine(OnDeck(Along, Free->FromSide * HalfWide, MarkHigh), OnDeck(Along, -Free->FromSide * HalfWide, MarkHigh), Of.Half * 2.f, Of.Warn); }
	else { Fx->WarnLine(OnDeck(HalfLong, Aside, MarkHigh), OnDeck(-HalfLong, Aside, MarkHigh), Of.Half * 2.f, Of.Warn); }
	Fx->Cue(Kind == EBlow::Rock ? EGloamCue::StoneShake : EGloamCue::HazardWarn, OnDeck(Along, Aside));
}

void AGloamBarge::SendThing(GloamBargeRules::EThing Kind)
{
	using namespace GloamBargeLocal;
	for (FThing& One : Things)
	{
		if (One.Kind != Kind || One.bOut) { continue; }
		One.bOut = true;
		One.bStruck = false;
		One.Number = Course.Taken * 100 + NumThings++;
		One.Along = HalfLong + 1100.0;
		One.Aside = (One.Number % 2 == 0 ? -1.0 : 1.0) * ThingAside;
		if (One.Light)
		{
			One.Light->SetLightColor(Kind == EThing::Post ? Danger : Amber);
			One.Light->SetIntensity(Kind == EThing::Lamp ? 5.f : 18.f);
		}
		One.Seat->SetVisibility(true, true);
		return;
	}
}

void AGloamBarge::Hit(AGloamCreature& Who, float Share, const GloamBargeRules::FBlowRow& Row, const FVector& From)
{
	FGloamHit Blow;
	Blow.Amount = Share * Who.GetMaxHealth();
	Blow.Element = EGloamElement::Force;
	Blow.bStatus = false;
	Blow.bStagger = true;
	Blow.PushSpeed = Row.Push;
	Blow.Origin = From;
	Who.TakeHit(Blow, nullptr);
}

template <typename TIn>
void AGloamBarge::HitAll(const GloamBargeRules::FBlowRow& Row, const FVector& From, AGloamWizard& Wizard, TIn IsIn)
{
	if (Wizard.IsUp() && IsIn(Wizard.GetActorLocation()))
	{
		Hit(Wizard, Row.Harm, Row, From);
		if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::HazardHit, Wizard.GetActorLocation()); }
	}
	// By number: whoever falls may bring somebody else to the list.
	const int32 Count = Mode->GetFoes().Num();
	for (int32 Index = 0; Index < Count && Index < Mode->GetFoes().Num(); ++Index)
	{
		AGloamFoe* Foe = Mode->GetFoes()[Index].Get();
		if (Foe && Foe->IsUp() && !Foe->IsBuried() && IsIn(Foe->GetActorLocation())) { Hit(*Foe, GloamBargeRules::FoeHarm, Row, From); }
	}
}

void AGloamBarge::StepBlows(float DeltaTime, AGloamWizard& Wizard)
{
	using namespace GloamBargeLocal;
	UGloamFx* Fx = GetFx();
	const auto AlongOf = [this](const FVector& At) { return Plan.bAlongX ? At.X : At.Y; };
	const auto AsideOf = [this](const FVector& At) { return Plan.bAlongX ? At.Y : -At.X; };
	const auto End = [this](FBlow& One)
	{
		if (Props.IsValidIndex(One.Prop)) { Props[One.Prop].bUsed = false; Props[One.Prop].Seat->SetVisibility(false, true); }
		One.Kind = EBlow::None;
	};
	for (FBlow& One : Blows)
	{
		if (One.Kind == EBlow::None) { continue; }
		const FBlowRow& Of = GloamBargeRules::BlowOf(One.Kind);
		USceneComponent* Seat = Props.IsValidIndex(One.Prop) ? Props[One.Prop].Seat : nullptr;
		// The marks are a little larger than the blow, as with the foes.
		const double Reach = Of.Half - (Of.bCircle ? 22.0 : 11.0);
		if (One.Left > 0.f)
		{
			One.Left -= DeltaTime;
			if (Of.bCircle && Seat && One.Left < 0.4f)
			{
				Seat->SetVisibility(true, true);
				Seat->SetRelativeLocation(OnDeck(One.Along, One.Aside, 40.0 + 3400.0 * FMath::Max(0.f, One.Left)));
			}
			if (One.Left > 0.f) { continue; }
			const FVector From = Of.bAcross ? OnDeck(One.Along, One.FromSide * HalfWide) : OnDeck(One.Along, One.Aside);
			if (Of.bCircle)
			{
				HitAll(Of, From, Wizard, [&](const FVector& At) { return FVector::DistSquared2D(At, From) < FMath::Square(Reach); });
				Wizard.Shake(0.25f);
				if (Fx) { Fx->Burst(From, Of.Half, EGloamElement::Force, 0.7f); Fx->Motes(EGloamMote::Chip, From, FVector::UpVector, 22, 420.f, 0.8f, 1.2f); Fx->Cue(EGloamCue::StoneDrop, From); }
				One.After = 0.3f;
			}
			else if (Of.bAcross)
			{
				HitAll(Of, From, Wizard, [&](const FVector& At) { return FMath::Abs(AlongOf(At) - One.Along) < Reach; });
				if (Fx)
				{
					if (One.Kind == EBlow::Harpoon) { Fx->Beam(OnDeck(One.Along, One.FromSide * ThingAside, 110.0), OnDeck(One.Along, -One.FromSide * (HalfWide + 300.0), 60.0), 34.f, 0.3f, EGloamElement::Force); }
					Fx->Cue(EGloamCue::ChargeRush, From, One.Kind == EBlow::Harpoon ? 1.5f : 0.8f);
				}
				One.After = 0.35f;
			}
			else if (Fx) { Fx->Cue(EGloamCue::ChargeRush, OnDeck(HalfLong, One.Aside)); }
			if (Seat) { Seat->SetVisibility(true, true); }
			if (Of.Speed <= 0.f) { continue; }
		}
		if (Of.Speed > 0.f)
		{
			const double Was = One.Front;
			One.Front -= Of.Speed * DeltaTime;
			if (Seat) { Seat->SetRelativeLocation(OnDeck(One.Front, One.Aside, One.Kind == EBlow::Beam ? 120.0 : 0.0)); }
			HitAll(Of, OnDeck(One.Front + 600.0, One.Aside), Wizard, [&](const FVector& At) { const double Along = AlongOf(At); return Along >= One.Front && Along < Was && FMath::Abs(AsideOf(At) - One.Aside) < Reach; });
			if (One.Front < -HalfLong - 900.0) { End(One); }
			continue;
		}
		One.After -= DeltaTime;
		if (Seat && Of.bAcross) { Seat->SetRelativeLocation(OnDeck(One.Along, One.FromSide * FMath::Lerp(-HalfWide - 500.0, HalfWide + 500.0, FMath::Clamp(One.After / 0.35, 0.0, 1.0)), 110.0)); }
		if (One.After <= 0.f) { End(One); }
	}
}

void AGloamBarge::StepTunnel(float DeltaTime)
{
	using namespace GloamBargeLocal;
	Swell += DeltaTime;
	const double Stride = ShoreSpeed * Pace * DeltaTime;
	for (FShore& One : Shore)
	{
		if (Stride <= 0.0) { break; }
		One.Along -= Stride;
		if (One.Along < -ShoreLoop) { One.Along += 2.0 * ShoreLoop; }
		One.Seat->SetRelativeLocation(OnDeck(One.Along, One.Aside, -110.0));
	}
	for (FThing& One : Things)
	{
		if (!One.bOut) { continue; }
		One.Along -= ThingSpeed * Pace * DeltaTime;
		if (One.Along < -HalfLong - 1000.0) { One.bOut = false; One.Seat->SetVisibility(false, true); continue; }
		One.Seat->SetRelativeLocation(OnDeck(One.Along, One.Aside, (One.Kind == EThing::Crate ? -30.0 : -60.0) + 8.0 * FMath::Sin(Swell * 2.0 + One.Number)));
	}
	for (FBoard& One : Boards)
	{
		if (One.Left <= 0.f) { continue; }
		One.Left -= DeltaTime;
		if (One.Left > 0.f) { continue; }
		TArray<FVector> At;
		At.Append(One.At, 3);
		FGloamExtrasHand::InTurn(*Mode, One.Which, [&]()
		{
			if (One.bElite) { FGloamExtrasHand::Elite(*Mode, At[0], true); }
			if (One.Budget > 0.f && One.Most > 0) { FGloamExtrasHand::Rise(*Mode, At, One.Budget, true, One.Most, One.Health); }
		});
	}
	NextSplash -= DeltaTime;
	if (NextSplash <= 0.f && Pace > 0.2f)
	{
		NextSplash = 0.4f;
		if (UGloamFx* Fx = GetFx())
		{
			const FVector Back = OnDeck(-1.0, 0.0);
			for (const double Side : { -1.0, 1.0 }) { Fx->Motes(EGloamMote::Splash, OnDeck(FMath::FRandRange(-HalfLong, HalfLong), Side * (HalfWide + 60.0)), Back, 6, 260.f, 0.4f); }
		}
	}
}

void AGloamBarge::Go(float DeltaTime)
{
	using namespace GloamBargeLocal;
	AGloamWizard* Wizard = GetHero();
	if (!Mode || !Wizard) { return; }
	const FVector Here = Wizard->GetActorLocation();
	const double HeroAlong = Plan.bAlongX ? Here.X : Here.Y;
	const double HeroAside = Plan.bAlongX ? Here.Y : -Here.X;
	if (bLanded)
	{
		Pace = FMath::FInterpConstantTo(Pace, 0.f, DeltaTime, 0.6f);
		StepBlows(DeltaTime, *Wizard);
		StepTunnel(DeltaTime);
		return;
	}

	const int32 Up = NumUp();
	const bool bComing = Boards[0].Left > 0.f || Boards[1].Left > 0.f || Boards[2].Left > 0.f;
	const bool bHeld = Course.Now(Plan) == EStretch::Toll && Course.ArmClock() >= TollFrom && Course.Hold < TollMost && (Up > 0 || bComing) && !Course.IsNear();
	const bool bFork = Course.Step(DeltaTime, bHeld);
	Pace = FMath::FInterpConstantTo(Pace, bHeld ? 0.f : Course.IsNear() ? 0.45f : 1.f, DeltaTime, 0.8f);
	if (bFork) { BeginArm(*Wizard); }

	// The signs come nearer together with the fork.
	const bool bSigned = Course.IsSigned();
	UGloamFx* Fx = GetFx();
	if (bSigned)
	{
		if (!bSignTold)
		{
			bSignTold = true;
			LineKey = INDEX_NONE;
			Tell(FText::Format(LOCTEXT("Sign", "Fork ahead. Left: {0}. Right: {1}"), SignOf(false), SignOf(true)));
			if (Fx) { Fx->Cue(EGloamCue::Bell, OnDeck(HalfLong, 0.0, 100.0), 1.3f); Fx->Cue(EGloamCue::BargeHorn, OnDeck(-HalfLong, 0.0, 100.0)); }
			for (int32 Side = 0; Side < 2; ++Side)
			{
				Signs[Side]->SetVisibility(true, true);
				SignLamps[Side]->SetLightColor(IsFight(ArmOf(Plan, Course.Taken, Side == 1)) ? Danger : Gain);
			}
		}
		for (int32 Side = 0; Side < 2; ++Side) { Signs[Side]->SetRelativeLocation(OnDeck(HalfLong + 260.0 + 150.0 * FMath::Max(0.f, Course.ToFork()), (Side == 1 ? 1.0 : -1.0) * 520.0, -40.0)); }
	}

	const float Clock = Course.ArmClock();
	if (Course.Taken == 0)
	{
		if (Waves == 0 && Clock > 7.f) { ++Waves; SendWave(HeroAside, HeroAlong, OpeningShare, 5, 1.f, false, WhichWave); }
	}
	else if (const EStretch Kind = Course.Now(Plan); Kind != EStretch::Count)
	{
		const FRow& Of = GloamBargeRules::RowOf(Kind);
		const bool bOpen = Clock < ArmSeconds - QuietEnd;
		if (Waves < Of.Waves && Clock >= WaveAt(Of, Waves) && Up <= MostUp && bOpen)
		{
			SendWave(HeroAside, HeroAlong, Of.Share / Of.Waves, Of.Most, Of.Health, Of.bElite && Waves == 0, WhichWave + Course.Taken * 10 + Waves);
			++Waves;
		}
		if (Of.Blow != EBlow::None && bOpen && Clock >= NextBlow)
		{
			NextBlow = Clock + Of.BlowEvery;
			const float Half = GloamBargeRules::BlowOf(Of.Blow).Half;
			switch (Of.Blow)
			{
			case EBlow::Beam:
				SendBlow(EBlow::Beam, 0.0, LaneOf(EBlow::Beam, static_cast<float>(HeroAside), Dice.FRand()));
				break;
			case EBlow::Wall:
			{
				// Now and then both rails at once: the middle is wide enough for everybody.
				const float Lies = LaneOf(EBlow::Wall, static_cast<float>(HeroAside), 0.f);
				SendBlow(EBlow::Wall, 0.0, Lies);
				if (Dice.FRand() < 0.35f) { SendBlow(EBlow::Wall, 0.0, -Lies); }
				break;
			}
			case EBlow::Harpoon:
				if (!HasPost()) { break; }
				SendBlow(EBlow::Harpoon, FMath::Clamp(HeroAlong + Dice.FRandRange(-120.f, 120.f), -HalfLong + Half, HalfLong - Half), 0.0);
				break;
			case EBlow::Wheel:
				SendBlow(EBlow::Wheel, FMath::Clamp(HeroAlong + Dice.FRandRange(-140.f, 140.f), -HalfLong + Half, HalfLong - Half), 0.0);
				break;
			case EBlow::Rock:
				// One on him, and one far enough from it that there is always a way between the two.
				SendBlow(EBlow::Rock, HeroAlong, HeroAside);
				SendBlow(EBlow::Rock, HeroAlong + (HeroAlong > 0.0 ? -1.0 : 1.0) * Dice.FRandRange(760.f, 1300.f), Dice.FRandRange(-HalfWide + 200.f, HalfWide - 200.f));
				break;
			default:
				break;
			}
		}
		if (Of.Thing != EThing::None && Clock >= NextThing && bOpen && (Of.Thing != EThing::Lamp || NumThings < LampsInRow))
		{
			NextThing = Clock + Of.ThingEvery;
			SendThing(Of.Thing);
		}
		if (Of.Heal > 0.f && Clock >= NextHeal)
		{
			NextHeal = Clock + 4.f;
			Wizard->Heal(Wizard->GetMaxHealth() * Of.Heal * 4.f / (ArmSeconds - 4.f));
			if (Fx) { Fx->Motes(EGloamMote::Glint, Here, FVector::UpVector, 10, 120.f, 0.6f); }
		}
	}

	if (Course.IsNear() && !bNearTold)
	{
		bNearTold = true;
		ShowRudder();
		SetLight(1.f);
		Tell(LOCTEXT("Near", "Land ahead"), Gain);
		if (Fx) { Fx->Cue(EGloamCue::BargeHorn, OnDeck(HalfLong, 0.0, 100.0), 1.1f); }
		Dock->SetVisibility(true, true);
	}
	if (Course.IsNear()) { Dock->SetRelativeLocation(OnDeck(HalfLong + 330.0 + 260.0 * FMath::Max(0.f, RideSeconds - Course.Ride), 0.0, -20.0)); }
	StepBlows(DeltaTime, *Wizard);
	StepTunnel(DeltaTime);
	if (Course.IsOver()) { Land(false); }
}

void AGloamBarge::Land(bool bQuiet)
{
	using namespace GloamBargeLocal;
	bLanded = true;
	LineKey = INDEX_NONE;
	SetLight(1.f);
	ShowRudder();
	for (int32 Side = 0; Side < 2; ++Side) { Signs[Side]->SetVisibility(false, true); }
	Dock->SetVisibility(true, true);
	Dock->SetRelativeLocation(OnDeck(HalfLong + 330.0, 0.0, -20.0));
	FGloamExtrasHand::OpenHatch(*Mode, bQuiet);
	if (bQuiet) { Pace = 0.f; return; }                  // a floor that was kept has its chests already
	// Two forks into a fight pay one chest more.
	FGloamExtrasHand::InTurn(*Mode, WhichPrize, [&]()
	{
		FGloamExtrasHand::PlaceChest(*Mode, OnDeck(700.0, -350.0), 3, EGloamRarity::Gilded);
		if (FightsTaken >= 2) { FGloamExtrasHand::PlaceChest(*Mode, OnDeck(300.0, 350.0), 2, EGloamRarity::Etched); }
	});
	if (AGloamWizard* Wizard = GetHero()) { Wizard->Shake(0.5f); }
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::DoorGrind, OnDeck(HalfLong, 0.0)); }
	Tell(LOCTEXT("Landed", "Landed. The hatch in the bow is open"), Gain);
}

// ---------------------------------------------------------------- What goes by

int32 AGloamBarge::Struck(const FVector& From, const FVector& To, float Reach)
{
	using namespace GloamBargeLocal;
	if (!Mode) { return 0; }
	int32 Count = 0;
	const int32 Floor = Mode->GetFloorInfo().Floor;
	UGloamFx* Fx = GetFx();
	for (FThing& One : Things)
	{
		if (!One.bOut || One.bStruck) { continue; }
		const FVector At = OnDeck(One.Along, One.Aside);
		if (FMath::PointDistToSegmentSquared(At, FVector(From.X, From.Y, 0.0), FVector(To.X, To.Y, 0.0)) > FMath::Square(Reach + 110.0)) { continue; }
		++Count;
		One.bStruck = true;
		// Whatever it holds comes on board, beside the rail it went by.
		const FVector Board = OnDeck(FMath::Clamp(One.Along, -HalfLong + 300.0, HalfLong - 300.0), One.Aside > 0.0 ? HalfWide - 220.0 : -HalfWide + 220.0);
		const int32 Which = WhichThing + One.Number;
		if (One.Kind == EThing::Lamp)
		{
			++LampsLit;
			if (One.Light) { One.Light->SetIntensity(60.f); }
			if (Fx) { Fx->Cue(EGloamCue::LampLit, At, 0.8f + 0.06f * LampsLit); Fx->Motes(EGloamMote::Ember, At + FVector(0.0, 0.0, 180.0), FVector::UpVector, 16, 200.f, 0.6f); }
			SetLight(FMath::Min(1.f, LightShare + 0.12f));
			const bool bAll = LampsLit >= LampsInRow && Course.Now(Plan) == EStretch::Lamps;
			FGloamExtrasHand::InTurn(*Mode, Which, [&]()
			{
				FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 2 + Floor / 6, Board);
				if (bAll) { FGloamExtrasHand::DropLoot(*Mode, Board, 2, 0.35f, EGloamRarity::Gilded); }
			});
			if (bAll) { Tell(LOCTEXT("AllLamps", "The whole row burns"), Gain); }
			continue;
		}
		One.bOut = false;
		One.Seat->SetVisibility(false, true);
		if (Fx)
		{
			Fx->Cue(EGloamCue::SmashWood, At);
			Fx->Motes(EGloamMote::Splinter, At, FVector::UpVector, 30, 380.f, 0.7f, 1.2f);
		}
		const bool bCrate = One.Kind == EThing::Crate;
		FGloamExtrasHand::InTurn(*Mode, Which, [&]()
		{
			if (bCrate && GloamDice::Stream(Mode->GetFloorInfo().Seed, GloamDice::EWho::Journey, Which, 1).FRand() < 0.45f) { FGloamExtrasHand::DropLoot(*Mode, Board, 1, 0.1f, EGloamRarity::Plain); }
			FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 3 + Floor / 4, Board);
		});
	}
	return Count;
}

// ---------------------------------------------------------------- For the screen

FText AGloamBarge::SignOf(bool bRight) const { return FText::FromString(GloamBargeRules::RowOf(GloamBargeRules::ArmOf(Plan, FMath::Clamp(Course.Taken, 0, GloamBargeRules::Forks - 1), bRight)).Sign); }

FText AGloamBarge::Line() const
{
	using namespace GloamBargeLocal;
	if (bLanded) { return FText::GetEmpty(); }          // on to the hatch, as on every floor
	const int32 Left = FMath::Max(0, FMath::CeilToInt32(Course.ToFork()));
	const bool bSigned = Course.IsSigned();
	const int32 Key = (Course.IsNear() ? 1 : 0) + (bSigned ? 2 + Left * 8 : 0) + (Course.bRight ? 4 : 0) + Course.Taken * 4096;
	if (Key == LineKey) { return LineText; }
	LineKey = Key;
	const EStretch Kind = Course.Now(Plan);
	if (Course.IsNear()) { LineText = LOCTEXT("LineNear", "The bank comes nearer"); }
	else if (bSigned)
	{
		LineText = FText::Format(LOCTEXT("LineFork", "Fork in {0} s. Left: {1}. Right: {2}. The rudder stands {3}"), Left, SignOf(false), SignOf(true),
			Course.bRight ? LOCTEXT("Right", "right") : LOCTEXT("Left", "left"));
	}
	else if (Kind == EStretch::Count) { LineText = LOCTEXT("LineOpen", "The barge sets off. The rudder is at the stern"); }
	else { LineText = FText::FromString(GloamBargeRules::RowOf(Kind).Says); }
	return LineText;
}

float AGloamBarge::Bar() const { return bLanded ? -1.f : Course.Ride / GloamBargeRules::RideSeconds; }
void AGloamBarge::AddMarks(TArray<FVector>& Out) const { if (!bLanded && Course.IsSigned()) { Out.Add(OnDeck(GloamBargeLocal::RudderAlong, 0.0)); } }

// ---------------------------------------------------------------- A floor that is kept

void AGloamBarge::Write(GloamFloorCodec::FWriter& Out) const
{
	int32 Pending = 0;
	for (const FBoard& One : Boards) { Pending += One.Left > 0.f ? 1 : 0; }
	int32 Dark = 0;                                     // dead lamps that are still going by: they come again, or the row could never be whole
	for (const FThing& One : Things) { Dark += One.Kind == GloamBargeRules::EThing::Lamp && One.bOut && !One.bStruck ? 1 : 0; }
	Out.Row();
	Out.Real("Ride", Course.Ride);
	Out.Real("Hold", Course.Hold);
	Out.Int("Turns", Course.Turns);
	Out.Flag("Right", Course.bRight);
	Out.Flag("Landed", bLanded);
	Out.Int("Waves", FMath::Max(0, Waves - Pending));    // one that was about to come over the rail comes again
	Out.Int("Things", FMath::Max(0, NumThings - Dark));
	Out.Int("Lamps", LampsLit);
	Out.Int("Fights", FightsTaken);
}

void AGloamBarge::Read(const GloamFloorCodec::FReader& In)
{
	using namespace GloamBargeLocal;
	const GloamFloorCodec::FRow Kept = In.Row("PartBarge", 0);
	Course.Ride = Kept.Real("Ride");
	Course.Hold = Kept.Real("Hold");
	Course.Turns = static_cast<uint8>(Kept.Int32("Turns") & 0xff);
	Course.bRight = Kept.Flag("Right");
	Course.Repair();
	bLanded = Kept.Flag("Landed");
	Waves = FMath::Clamp(Kept.Int32("Waves"), 0, 10);
	NumThings = FMath::Clamp(Kept.Int32("Things"), 0, 99);
	LampsLit = FMath::Clamp(Kept.Int32("Lamps"), 0, LampsInRow);
	FightsTaken = FMath::Clamp(Kept.Int32("Fights"), 0, Forks);
	// He gets a moment to look round before the tunnel strikes again.
	NextBlow = Course.ArmClock() + 4.f;
	NextThing = NextHeal = Course.ArmClock() + 2.f;
	bNearTold = false;
	bSignTold = false;
	if (const EStretch Kind = Course.Now(Plan); Kind != EStretch::Count) { SetLight(GloamBargeRules::RowOf(Kind).Light); }
}

// ---------------------------------------------------------------- The console

void AGloamBarge::JumpTo(float Ride)
{
	if (bLanded || !Mode) { return; }
	const int32 Before = Course.Taken;
	Course.Ride = Ride;
	Course.Repair();
	Waves = NumThings = LampsLit = 0;
	bSignTold = false;
	NextBlow = NextThing = NextHeal = Course.ArmClock() + 2.f;
	if (AGloamWizard* Wizard = Course.Taken != Before ? GetHero() : nullptr) { BeginArm(*Wizard); }
}

void AGloamBarge::Play(GloamBargeRules::EStretch Kind)
{
	using namespace GloamBargeRules;
	if (bLanded || Kind >= EStretch::Count) { return; }
	// The fork he comes to next, or the last one once more: both ways lead there now.
	const int32 Fork = FMath::Min(Course.Taken, Forks - 1);
	Plan.Arms[Fork * 2] = Plan.Arms[Fork * 2 + 1] = Kind;
	Course.Ride = ForkAt(Fork) - 0.05f;
	Course.Repair();
	bNearTold = false;
	ShowRudder();
}

FString AGloamBarge::Report() const
{
	using namespace GloamBargeRules;
	FString Out = FString::Printf(TEXT("ride %.0f of %.0f s, %d forks behind it, rudder %s, %s;"), Course.Ride, RideSeconds, Course.Taken, Course.bRight ? TEXT("right") : TEXT("left"), bLanded ? TEXT("landed") : TEXT("under way"));
	for (int32 Fork = 0; Fork < Forks; ++Fork) { Out += FString::Printf(TEXT(" %s or %s%s"), RowOf(ArmOf(Plan, Fork, false)).Id, RowOf(ArmOf(Plan, Fork, true)).Id, Fork + 1 < Forks ? TEXT(",") : TEXT("")); }
	return Out;
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamBargeLocal
{
	struct FPartBarge : FGloamFloorPart
	{
		static bool IsMine(const AGloamGameMode& Mode) { return Mode.GetFloorInfo().Below.Journey == EGloamJourney::Barge && !Mode.GetFloorInfo().IsMooring(); }

		virtual const char* Id() const override { return "PartBarge"; }
		virtual void Opens() override { GloamBelow::Open(GloamBelow::EPart::Barge); }

		virtual bool Make(AGloamGameMode& Mode) override
		{
			if (!IsMine(Mode)) { return false; }
			FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			FGloamExtrasHand::Layout(Mode) = GloamBargeRules::Deck(Info.Seed, Info.Floor, GloamBargeRules::MakePlan(Info.Seed).bAlongX);
			Info.Style = EGloamFloorStyle::Causeways;
			return true;
		}

		virtual void Keep(AGloamGameMode& Mode) override
		{
			TSet<FIntPoint>* Taken = IsMine(Mode) ? FGloamExtrasHand::Taken(Mode) : nullptr;
			if (!Taken) { return; }
			const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
			for (const FGloamRoom& Room : Layout.Rooms) { Taken->Append(Room.Cells); }
			// A few places by the rail for crates of the region.
			const bool bAlongX = Layout.Width > Layout.Height;
			for (const FIntPoint& Cell : GloamBargeRules::LooseCells(Layout.Seed, bAlongX)) { Taken->Remove(Cell); }
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (!IsMine(Mode) || !Mode.GetWorld()) { return; }
			if (AGloamBarge* Barge = Mode.GetWorld()->SpawnActor<AGloamBarge>()) { Barge->Arrive(Mode); }
		}

		virtual void Ready(AGloamGameMode& Mode) override { if (AGloamBarge* Barge = IsMine(Mode) ? AGloamBarge::Find(&Mode) : nullptr) { Barge->Resume(); } }
		virtual void Tick(AGloamGameMode& Mode, float DeltaTime) override { if (AGloamBarge* Barge = IsMine(Mode) ? AGloamBarge::Find(&Mode) : nullptr) { Barge->Go(DeltaTime); } }
		virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override { if (const AGloamBarge* Barge = IsMine(Mode) ? AGloamBarge::Find(&Mode) : nullptr) { Barge->AddMarks(Out); } }
		virtual FText Line(const AGloamGameMode& Mode) const override { const AGloamBarge* Barge = IsMine(Mode) ? AGloamBarge::Find(&Mode) : nullptr; return Barge ? Barge->Line() : FText::GetEmpty(); }
		virtual float Bar(const AGloamGameMode& Mode) const override { const AGloamBarge* Barge = IsMine(Mode) ? AGloamBarge::Find(&Mode) : nullptr; return Barge ? Barge->Bar() : -1.f; }
		virtual uint32 Mark(const AGloamGameMode& Mode) const override { const AGloamBarge* Barge = IsMine(Mode) ? AGloamBarge::Find(&Mode) : nullptr; return Barge && Barge->IsLanded() ? 1u : 0u; }
		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override { if (const AGloamBarge* Barge = IsMine(Mode) ? AGloamBarge::Find(&Mode) : nullptr) { Barge->Write(Out); } }
		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override { if (AGloamBarge* Barge = IsMine(Mode) ? AGloamBarge::Find(&Mode) : nullptr) { Barge->Read(In); } }
	};
	FPartBarge PartBarge;
}

#undef LOCTEXT_NAMESPACE
