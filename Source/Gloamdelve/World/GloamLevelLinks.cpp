#include "GloamLevelLinks.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamCreature.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamLayout.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamBrain.h"
#include "Foes/GloamFoeHand.h"
#include "Foes/GloamWild.h"
#include "World/GloamArrival.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamLevelLinks"

namespace GloamLevelLinksLocal
{
	constexpr float HoleReach = 330.f;          // from the middle of the shaft: half a cell, the rim and an arm
	constexpr float WallReach = 200.f;
	constexpr double WallFoot = 185.0;          // from the middle of a mouth to the wall it leans on
	constexpr float RestSeconds = 0.7f;
	constexpr float StairPuff = 190.f;
	constexpr float HolePuff = 270.f;
	constexpr float DustSeen = 2200.f;
	const FLinearColor Down(0.35f, 0.75f, 1.f);         // blue leads down, amber up: the same on the map
	const FLinearColor Up(1.f, 0.72f, 0.36f);
	const FLinearColor Rose(1.f, 0.55f, 0.5f);

	TWeakObjectPtr<AGloamLevelsKeeper> Now;     // one floor, one keeper

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
	FVector WayOf(const FIntPoint& Way) { return FVector(Way.X, Way.Y, 0.0); }

	// Part of the time after which the hero is somewhere else. The picture is dark in that moment.
	float LeaveSeconds(EGloamLink Kind)
	{
		switch (Kind)
		{
		case EGloamLink::Ladder: return 0.22f;
		case EGloamLink::Hole:   return 0.14f;
		case EGloamLink::Lift:   return 0.35f;
		default:                 return 0.17f;
		}
	}

	FText VerbOf(EGloamLink Kind, bool bTop)
	{
		switch (Kind)
		{
		case EGloamLink::Ladder: return bTop ? LOCTEXT("VerbLadderDown", "Climb down") : LOCTEXT("VerbLadderUp", "Climb up");
		case EGloamLink::Hole:   return LOCTEXT("VerbHole", "Jump down");
		case EGloamLink::Lift:   return bTop ? LOCTEXT("VerbLiftDown", "Ride down") : LOCTEXT("VerbLiftUp", "Ride up");
		default:                 return bTop ? LOCTEXT("VerbStairDown", "Take the stair down") : LOCTEXT("VerbStairUp", "Take the stair up");
		}
	}

	EGloamCue CueOf(EGloamLink Kind)
	{
		switch (Kind)
		{
		case EGloamLink::Ladder: return EGloamCue::LadderClimb;
		case EGloamLink::Hole:   return EGloamCue::HoleFall;
		case EGloamLink::Lift:   return EGloamCue::LiftRun;
		default:                 return EGloamCue::StairWay;
		}
	}
}

// ---------------------------------------------------------------- One link

AGloamLevelLink::AGloamLevelLink()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

void AGloamLevelLink::Fill(AGloamLevelsKeeper* InKeeper, AGloamGameMode* InMode, int32 InIndex, const FGloamLevelLink& InPlan)
{
	using namespace GloamLevelLinksLocal;
	Keeper = InKeeper;
	Mode = InMode;
	Index = InIndex;
	Plan = InPlan;
	// Lifts do not all move in the same moment.
	Clock = FMath::Fmod(Index * 5.f, GloamLevels::LiftEvery * 2.f);
	bLiftWasTop = GloamLevels::IsLiftAtTop(Clock);
	for (const bool bTop : { true, false })
	{
		Raise(bTop);
		if (!bTop && !Plan.GoesUp()) { continue; }
		const FVector At = Plan.Kind == EGloamLink::Hole ? Flat(Mode->GetFloorInfo().CellToWorld(Plan.Shaft())) : MouthAt(bTop) + WayOf(Plan.Way(bTop)) * 60.0;
		AGloamUsable* Thing = Mode->PlaceUsable(EGloamUsable::RoomThing, At);
		if (!Thing) { continue; }
		Thing->SetVerb(VerbOf(Plan.Kind, bTop));
		Thing->SetReach(Plan.Kind == EGloamLink::Hole ? HoleReach : WallReach);
		Thing->SetLight(bTop ? Down : Up, 9.f, 460.f);
		Thing->OnUsed.BindUObject(this, &AGloamLevelLink::Used, bTop);
		Handles[bTop ? 0 : 1] = Thing;
	}
	if (Plan.Kind == EGloamLink::Hole)
	{
		// One light without a shadow. It shows from afar where one would land.
		Shine = NewObject<USpotLightComponent>(this);
		Shine->SetMobility(EComponentMobility::Movable);
		Shine->SetupAttachment(Base);
		Shine->SetRelativeLocationAndRotation(MouthAt(false) + FVector(0.0, 0.0, 780.0), FRotator(-90.f, 0.f, 0.f));
		Shine->SetIntensityUnits(ELightUnits::Candelas);
		Shine->SetIntensity(150.f);
		Shine->SetLightColor(Down);
		Shine->SetAttenuationRadius(1100.f);
		Shine->SetInnerConeAngle(9.f);
		Shine->SetOuterConeAngle(16.f);
		Shine->SetCastShadows(false);
		Shine->SetVolumetricScatteringIntensity(2.f);
		Shine->SetMaxDrawDistance(4200.f);
		Shine->SetMaxDistanceFadeRange(800.f);
		Shine->RegisterComponent();
	}
	TickLift(0.f);
}

FVector AGloamLevelLink::MouthAt(bool bTop) const { return Mode ? GloamLevelLinksLocal::Flat(Mode->GetFloorInfo().CellToWorld(Plan.Mouth(bTop))) : FVector::ZeroVector; }

AActor* AGloamLevelLink::LureAt(bool bTop) const { return Handles[bTop ? 0 : 1].Get(); }

FVector AGloamLevelLink::StandAt(bool bTop) const
{
	return MouthAt(bTop) - GloamLevelLinksLocal::WayOf(Plan.Kind == EGloamLink::Hole ? FIntPoint(0, 0) : Plan.Way(bTop)) * 40.0;
}

FRotator AGloamLevelLink::FaceAt(bool bTop, const FRotator& Else) const
{
	const FIntPoint& Way = Plan.Way(bTop);
	return Way == FIntPoint(0, 0) ? FRotator(0.0, Else.Yaw, 0.0) : (-GloamLevelLinksLocal::WayOf(Way)).Rotation();
}

bool AGloamLevelLink::IsOpenAt(bool bTop) const
{
	if (Plan.Kind == EGloamLink::Hole) { return bTop; }
	return Plan.Kind != EGloamLink::Lift || GloamLevels::IsLiftAtTop(Clock) == bTop;
}

void AGloamLevelLink::CarriedTo(bool bTop)
{
	if (Plan.Kind != EGloamLink::Lift) { return; }
	Clock = bTop ? 0.f : GloamLevels::LiftEvery;        // it waits there for its whole time again
	bLiftWasTop = bTop;
	ToldSeconds = -1;
	TickLift(0.f);
}

void AGloamLevelLink::Stir(bool bTop)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const FVector At = StandAt(bTop);
	Fx->Motes(EGloamMote::Dust, At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 10, 210.f, 0.9f, 1.5f);
	Fx->Ring(At, 130.f, 0.3f, EGloamElement::Force);
	Fx->Cue(EGloamCue::SmokePuff, At, 0.8f);
}

void AGloamLevelLink::Put(bool bTop, FName Mesh, const FVector& Off, const FRotator& Turn, const FVector& Scale, bool bMoves)
{
	// Off: x towards the wall, y along it, z up; all from the middle of the mouth, or of the shaft of a hole.
	const FIntPoint& Way = Plan.Way(bTop);
	const FRotator Facing(0.0, Way == FIntPoint(0, 0) ? 0.0 : GloamLevelLinksLocal::WayOf(Way).Rotation().Yaw, 0.0);
	const FVector Heart = Plan.Kind == EGloamLink::Hole && bTop ? GloamLevelLinksLocal::Flat(Mode->GetFloorInfo().CellToWorld(Plan.Shaft())) : MouthAt(bTop);
	USceneComponent* Seat = NewObject<USceneComponent>(this);
	Seat->SetMobility(EComponentMobility::Movable);
	Seat->SetupAttachment(Base);
	Seat->SetRelativeTransform(FTransform((Facing.Quaternion() * Turn.Quaternion()), Heart + Facing.RotateVector(Off), Scale));
	Seat->RegisterComponent();
	Parts.Add(Seat);
	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
	Body->SetMobility(EComponentMobility::Movable);
	Body->SetupAttachment(Seat);
	Body->RegisterComponent();
	Parts.Add(Body);
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, Mesh); }
	if (bMoves)
	{
		// Two lists in one: the end at the top on the even places.
		while (Decks.Num() % 2 != (bTop ? 0 : 1)) { Decks.Add(nullptr); }
		Decks.Add(Seat);
	}
}

// Out of the ropes every biome has: two long ones and a rung every forty centimetres.
void AGloamLevelLink::RopeLadder(bool bTop, double High)
{
	static const FName Rope(TEXT("SM_DiverRope"));              // 100 long, lying along x
	const double Out = GloamLevelLinksLocal::WallFoot - 30.0;
	for (const double Side : { -30.0, 30.0 }) { Put(bTop, Rope, FVector(Out, Side, High * 0.5), FRotator(90.f, 0.f, 0.f), FVector(High / 100.0, 1.6, 1.6)); }
	for (double Z = 30.0; Z < High; Z += 40.0) { Put(bTop, Rope, FVector(Out, 0.0, Z), FRotator(0.f, 90.f, 0.f), FVector(0.62, 1.9, 1.9)); }
}

// The pieces of round five, or something that is there already until those have been made.
void AGloamLevelLink::Raise(bool bTop)
{
	using namespace GloamLevelLinksLocal;
	static const FName Own[4][2] =
	{
		{ TEXT("SM_Link_StairDown"),  TEXT("SM_Link_StairUp") },
		{ TEXT("SM_Link_LadderHead"), TEXT("SM_Link_LadderFoot") },
		{ TEXT("SM_Link_HoleRim"),    NAME_None },
		{ TEXT("SM_Link_LiftCage"),   TEXT("SM_Link_LiftCage") }
	};
	static_assert(UE_ARRAY_COUNT(Own) == static_cast<int32>(EGloamLink::Count), "Two names for each link");
	const FName Best = Own[GloamIndex(Plan.Kind)][bTop ? 0 : 1];
	const bool bHole = Plan.Kind == EGloamLink::Hole;
	const bool bLift = Plan.Kind == EGloamLink::Lift;
	if (!Best.IsNone() && GloamFolk4::HasArt(this, Best))
	{
		Put(bTop, Best, FVector(bHole ? 0.0 : WallFoot, 0.0, 0.0), FRotator::ZeroRotator, FVector::OneVector, bLift);
		return;
	}
	switch (Plan.Kind)
	{
	case EGloamLink::Ladder:
		if (bTop)
		{
			// The upper end hangs over a grate, with the head of the ladder looking out.
			Put(true, TEXT("SM_FloorGrate"), FVector(110.0, 0.0, 5.0), FRotator::ZeroRotator, FVector(0.36, 0.36, 0.5));
			RopeLadder(true, 95.0);
		}
		else { RopeLadder(false, 300.0); }
		break;
	case EGloamLink::Hole:
		// The builder has made a low rim and dark water around the shaft already. A torn grate says that this one is meant.
		if (bTop) { Put(true, TEXT("SM_FloorGrate"), FVector(0.0, 0.0, -36.0), FRotator(14.f, 8.f, 0.f), FVector(0.7, 0.42, 1.0)); }
		break;
	case EGloamLink::Lift:
		Put(bTop, TEXT("SM_LiftDeck"), FVector(70.0, 0.0, 9.0), FRotator::ZeroRotator, FVector(0.28, 0.28, 0.5), true);
		for (const double X : { -30.0, 170.0 })
		{
			for (const double Y : { -100.0, 100.0 }) { Put(bTop, TEXT("SM_DiverRope"), FVector(X, Y, 330.0), FRotator(90.f, 0.f, 0.f), FVector(6.6, 1.5, 1.5)); }
		}
		break;
	default:
		// Steps in the wall under an arch; at the upper end a rail beside them says that they lead down.
		Put(bTop, TEXT("SM_WallArch"), FVector(WallFoot - 12.0, 0.0, 0.0), FRotator::ZeroRotator, FVector(1.0, 0.8, 0.95));
		if (bTop)
		{
			Put(true, TEXT("SM_FloorGrate"), FVector(105.0, 0.0, 4.0), FRotator::ZeroRotator, FVector(0.4, 0.62, 0.4));
			for (const double Y : { -135.0, 135.0 }) { Put(true, TEXT("SM_Moor_Rail"), FVector(100.0, Y, 0.0), FRotator(0.f, 90.f, 0.f), FVector(0.7, 0.42, 0.8)); }
		}
		else { Put(false, TEXT("SM_DreamArena_Stair"), FVector(WallFoot - 70.0, 0.0, 0.0), FRotator::ZeroRotator, FVector(0.5, 1.5, 0.8)); }
		break;
	}
}

void AGloamLevelLink::Used(AGloamUsable* Thing, AGloamWizard* Wizard, bool bTop)
{
	if (!Keeper || !Wizard) { return; }
	if (!IsOpenAt(bTop))
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Denied); }
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("LiftGone", "The lift is on the other level"), GloamLevelLinksLocal::Rose); }
		return;
	}
	Keeper->Go(Index, bTop, Wizard);
}

void AGloamLevelLink::TickLift(float DeltaTime)
{
	if (Plan.Kind != EGloamLink::Lift) { return; }
	Clock = FMath::Fmod(Clock + DeltaTime, GloamLevels::LiftEvery * 2.f);
	float Left = 0.f;
	const bool bTop = GloamLevels::IsLiftAtTop(Clock, &Left);
	const int32 Seconds = FMath::CeilToInt32(Left);
	if (bTop != bLiftWasTop)
	{
		bLiftWasTop = bTop;
		ToldSeconds = -1;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::LiftRun, MouthAt(bTop), 1.1f); }
	}
	if (Seconds == ToldSeconds) { return; }
	ToldSeconds = Seconds;
	for (int32 One = 0; One < Decks.Num(); ++One) { if (Decks[One]) { Decks[One]->SetVisibility((One % 2 == 0) == bTop, true); } }
	for (const bool bEnd : { true, false })
	{
		AGloamUsable* Thing = Handles[bEnd ? 0 : 1].Get();
		if (!Thing) { continue; }
		Thing->SetVerb(bEnd == bTop ? GloamLevelLinksLocal::VerbOf(EGloamLink::Lift, bEnd) : FText::Format(LOCTEXT("VerbLiftWait", "Lift in {0}"), FText::AsNumber(Seconds)));
		Thing->SetLight(bEnd ? GloamLevelLinksLocal::Down : GloamLevelLinksLocal::Up, bEnd == bTop ? 9.f : 2.f, 460.f);
	}
}

void AGloamLevelLink::Tick(float DeltaTime)
{
	using namespace GloamLevelLinksLocal;
	Super::Tick(DeltaTime);
	if (!Mode || !Mode->IsFloorReady()) { return; }
	TickLift(DeltaTime);
	if (Plan.Kind != EGloamLink::Hole || (DustLeft -= DeltaTime) > 0.f) { return; }
	// A little of the upper floor trickles down all the time.
	DustLeft = 0.9f;
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Hero || !Fx || FVector::DistSquared2D(Hero->GetActorLocation(), MouthAt(false)) > FMath::Square(DustSeen)) { return; }
	Fx->Motes(EGloamMote::Dust, MouthAt(false) + FVector(0.0, 0.0, 560.0), FVector::DownVector, 5, 260.f, 0.12f, 0.8f);
}

// ---------------------------------------------------------------- The keeper

AGloamLevelsKeeper::AGloamLevelsKeeper()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AGloamLevelsKeeper::Arrive(AGloamGameMode* InMode)
{
	if (!InMode || !InMode->GetWorld() || InMode->Layout.Levels.IsFlat()) { return; }
	if (AGloamLevelsKeeper* Made = InMode->GetWorld()->SpawnActor<AGloamLevelsKeeper>()) { Made->Fill(InMode); }
}

AGloamLevelsKeeper* AGloamLevelsKeeper::Find(const UObject* WorldContext)
{
	AGloamLevelsKeeper* Here = GloamLevelLinksLocal::Now.Get();
	return Here && WorldContext && !Here->IsActorBeingDestroyed() && Here->GetWorld() == WorldContext->GetWorld() ? Here : nullptr;
}

void AGloamLevelsKeeper::Fill(AGloamGameMode* InMode)
{
	Mode = InMode;
	GloamLevelLinksLocal::Now = this;
	HeroOn = Mode->Layout.Levels.LevelOf(Mode->Layout.Start);
	const TArray<FGloamLevelLink>& Plans = Mode->Layout.Levels.Links;
	for (int32 Link = 0; Link < Plans.Num(); ++Link)
	{
		AGloamLevelLink* Made = GetWorld()->SpawnActor<AGloamLevelLink>();
		Links.Add(Made);                                        // also when null, so that the numbers stay right
		if (Made) { Made->Fill(this, Mode, Link, Plans[Link]); }
	}
	UE_LOG(LogGloam, Log, TEXT("Floor %d has %d levels and %d ways between them"), Mode->GetFloorInfo().Floor, NumLevels(), Plans.Num());
}

void AGloamLevelsKeeper::EndPlay(const EEndPlayReason::Type Reason)
{
	if (IsGoing())
	{
		Darken(false, 0.1f);
		if (AGloamWizard* Hero = Traveller.Get()) { Hero->SetActorHiddenInGame(false); }
	}
	if (GloamLevelLinksLocal::Now == this) { GloamLevelLinksLocal::Now.Reset(); }
	Super::EndPlay(Reason);
}

int32 AGloamLevelsKeeper::NumLevels() const { return Mode ? Mode->Layout.Levels.Num() : 1; }
int32 AGloamLevelsKeeper::LevelAt(const FVector& At) const { return Mode ? Mode->Layout.Levels.LevelOf(Mode->GetFloorInfo().WorldToCell(At)) : 0; }

FText AGloamLevelsKeeper::LevelName(int32 Level, int32 Count)
{
	if (Level <= 0) { return LOCTEXT("LevelTop", "The upper level"); }
	return Level >= Count - 1 ? LOCTEXT("LevelLow", "The lower level") : LOCTEXT("LevelMiddle", "The middle level");
}

void AGloamLevelsKeeper::Darken(bool bOn, float Seconds) const
{
	const APlayerController* Player = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	APlayerCameraManager* Eye = Player ? Player->PlayerCameraManager.Get() : nullptr;
	if (!Eye) { return; }
	Eye->StartCameraFade(bOn ? 0.f : 1.f, bOn ? 1.f : 0.f, Seconds, FLinearColor::Black, false, bOn);
	if (!bOn) { Eye->SetGameCameraCutThisFrame(); }             // no smear from the old place
}

bool AGloamLevelsKeeper::Go(int32 Link, bool bFromTop, AGloamWizard* Wizard)
{
	using namespace GloamLevelLinksLocal;
	if (IsGoing() || GoRest > 0.f || !Mode || !Mode->IsFloorReady() || !Wizard || !Wizard->IsUp() || Wizard->IsRushing()) { return false; }
	if (!Links.IsValidIndex(Link) || !Links[Link] || !Links[Link]->IsOpenAt(bFromTop)) { return false; }
	const FGloamLevelLink& Plan = Links[Link]->GetPlan();
	Going = EGoing::Leaving;
	GoLink = Link;
	bGoFromTop = bFromTop;
	GoLeft = LeaveSeconds(Plan.Kind);
	Traveller = Wizard;
	Wizard->SetInputEnabled(false);
	Darken(true, GoLeft);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(CueOf(Plan.Kind)); }        // not at a place: he is somewhere else before it is over
	Note(Link, bFromTop, Wizard->GetActorLocation());
	return true;
}

bool AGloamLevelsKeeper::GoBy(int32 Link)
{
	if (!Links.IsValidIndex(Link) || !Links[Link]) { return false; }
	const FGloamLevelLink& Plan = Links[Link]->GetPlan();
	if (Plan.Upper != HeroOn && Plan.Lower != HeroOn) { return false; }
	return Go(Link, Plan.Upper == HeroOn, AGloamWizard::Find(this));
}

// Whoever is close and awake in this moment comes after him, some seconds apart. Until then they run to the mouth.
void AGloamLevelsKeeper::Note(int32 Link, bool bFromTop, const FVector& From)
{
	const FGloamLevelLink& Plan = Links[Link]->GetPlan();
	TArray<GloamLevels::FFollower> Near;
	const TArray<TWeakObjectPtr<AGloamFoe>> All = Mode->GetFoes();      // a copy: drawing a foe wakes it, and that may add some
	for (int32 Id = 0; Id < All.Num(); ++Id)
	{
		const AGloamFoe* Foe = All[Id].Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBuried() || LevelAt(Foe->GetActorLocation()) != Plan.LevelAt(bFromTop)) { continue; }
		const FGloamFoeInfo& Row = GloamRules::Foe(Foe->GetKind());
		GloamLevels::FFollower One;
		One.Id = Id;
		One.Far = static_cast<float>(FVector::Dist2D(Foe->GetActorLocation(), From));
		One.Speed = Row.Speed;
		One.Radius = Row.CapsuleRadius;
		One.bWilling = !Foe->IsBoss() && !Foe->IsUnaware() && Row.Speed > 0.f;
		Near.Add(One);
	}
	for (const GloamLevels::FOrder& Order : GloamLevels::PlanFollow(Near, Plan.Kind, bFromTop))
	{
		AGloamFoe* Foe = All[Order.Id].Get();
		Coming.RemoveAll([Foe](const FComing& Old) { return Old.Foe == Foe; });
		FComing& One = Coming.AddDefaulted_GetRef();
		One.Foe = Foe;
		One.Link = Link;
		One.bFromTop = bFromTop;
		One.Left = Order.Delay + GoLeft;
		Foe->DrawTo(Links[Link]->LureAt(bFromTop), One.Left);
		++Planned;
	}
}

void AGloamLevelsKeeper::Leave()
{
	using namespace GloamLevelLinksLocal;
	const GloamArrival::FStep Timed("changing the level");
	AGloamWizard* Wizard = Traveller.Get();
	AGloamLevelLink* Way = Links[GoLink];
	if (!Wizard || !Wizard->IsUp() || !Way)
	{
		// He fell on the first step: nothing has happened.
		Going = EGoing::None;
		if (Wizard && Wizard->IsUp()) { Wizard->SetInputEnabled(true); }
		Coming.Reset();
		Darken(false, 0.2f);
		return;
	}
	const FGloamLevelLink& Plan = Way->GetPlan();
	const bool bToTop = !bGoFromTop;
	FVector Spot = Way->StandAt(bToTop);
	FVector Free;
	if (Mode->Flow.FindFreeNear(Spot, 45.f, Free) && LevelAt(Free) == Plan.LevelAt(bToTop)) { Spot = Free; }
	Spot.Z = Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
	Wizard->SetActorHiddenInGame(true);                         // for one frame or two: the eye has to follow first
	Wizard->TeleportTo(Spot, Way->FaceAt(bToTop, Wizard->GetActorRotation()), false, true);
	Way->CarriedTo(bToTop);
	GloamArrival::Dark(this);                                   // nobody sees this picture, so a long one may be now
	HeroOn = Plan.LevelAt(bToTop);
	Page = INDEX_NONE;
	Mode->FlowClock = 1.f;                                      // the way to the hero is worked out in the next frame
	SweepLeft = 0.5f;
	++Crossings;

	Going = EGoing::Arriving;
	GoLeft = FMath::Max(0.1f, GoLeft + GloamLevels::TravelSeconds(Plan.Kind) - LeaveSeconds(Plan.Kind));     // GoLeft is below zero by part of a frame
	Darken(false, GoLeft);

	// Whoever stands where he arrives makes room. Out of a hole that is a blow, everywhere else only a push.
	const bool bFell = Plan.Kind == EGloamLink::Hole;
	FGloamHit Puff;
	Puff.PushSpeed = bFell ? 760.f : 430.f;
	Puff.Origin = Flat(Spot);
	Puff.bStagger = true;
	AGloamCreature::HitCircle(GetWorld(), Spot, bFell ? HolePuff : StairPuff, Puff, EGloamTeam::Foe, nullptr, false);
	if (bFell)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Ring(Flat(Spot), HolePuff, 0.35f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Chip, Flat(Spot) + FVector(0.0, 0.0, 20.0), FVector::UpVector, 14, 380.f, 0.9f, 1.1f);
			Fx->Cue(EGloamCue::CombatHeavy, Spot, 0.9f);
		}
		Wizard->Shake(0.35f);
	}
	else { Way->Stir(bToTop); }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LevelName(HeroOn, NumLevels()), bToTop ? Up : Down); }
}

void AGloamLevelsKeeper::Come()
{
	Going = EGoing::None;
	GoRest = GloamLevelLinksLocal::RestSeconds;
	AGloamWizard* Wizard = Traveller.Get();
	Traveller.Reset();
	if (Wizard && Wizard->IsUp()) { Wizard->SetInputEnabled(true); }
}

void AGloamLevelsKeeper::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode || !Mode->IsFloorReady()) { return; }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero) { return; }
	if (!bTold)
	{
		bTold = true;
		if (UGloamUi* Ui = UGloamUi::Get(this))
		{
			Ui->Toast(NumLevels() > 2 ? LOCTEXT("ToldThree", "This floor has three levels, and the hatch is on another one") : LOCTEXT("ToldTwo", "This floor has two levels, and the hatch is on the other one"), GloamLevelLinksLocal::Up);
		}
	}

	GoRest = FMath::Max(0.f, GoRest - DeltaTime);
	if (IsGoing())
	{
		GoLeft -= DeltaTime;
		if (Going == EGoing::Arriving) { if (AGloamWizard* Wizard = Traveller.Get()) { Wizard->SetActorHiddenInGame(false); } }
		if (GoLeft <= 0.f)
		{
			if (Going == EGoing::Leaving) { Leave(); }
			else { Come(); }
		}
	}
	else { HeroOn = LevelAt(Hero->GetActorLocation()); }        // a companion's trick or a console command may move him as well

	TickComing(DeltaTime);
	SweepLeft -= DeltaTime;
	if (SweepLeft <= 0.f && Going != EGoing::Leaving)
	{
		SweepLeft = 0.5f;
		Sweep();
	}
	if (TriesLeft > 0) { TickTry(DeltaTime); }
}

// ---------------------------------------------------------------- Those who come after him

void AGloamLevelsKeeper::TickComing(float DeltaTime)
{
	for (int32 At = Coming.Num() - 1; At >= 0; --At)
	{
		FComing& One = Coming[At];
		AGloamFoe* Foe = One.Foe.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBuried() || !Links.IsValidIndex(One.Link) || !Links[One.Link]) { Coming.RemoveAtSwap(At); continue; }
		One.Left -= DeltaTime;
		if (One.Left > 0.f || Going == EGoing::Leaving) { continue; }
		const FGloamLevelLink& Plan = Links[One.Link]->GetPlan();
		// He has gone back, or on: whoever is still here stays, and the next sweep decides about it.
		if (Plan.LevelAt(!One.bFromTop) != HeroOn || LevelAt(Foe->GetActorLocation()) != Plan.LevelAt(One.bFromTop)) { Coming.RemoveAtSwap(At); continue; }
		if (One.Grace > 0.f && FGloamFoeHand::IsBusy(*Foe)) { One.Grace -= DeltaTime; continue; }
		if (Carry(*Foe, One.Link, One.bFromTop))
		{
			if (One.bHunts) { ++Hunted; }
			else { ++Followed; }
			Coming.RemoveAtSwap(At);
		}
		else { One.Left = 0.25f; }                              // the mouth is full; nobody is ever put into somebody else
	}
}

bool AGloamLevelsKeeper::Carry(AGloamFoe& Foe, int32 Link, bool bFromTop)
{
	AGloamLevelLink* Way = Links[Link];
	const bool bToTop = !bFromTop;
	const int32 Level = Way->GetPlan().LevelAt(bToTop);
	const float Wide = Foe.GetSimpleCollisionRadius();
	const FVector Heart = Way->StandAt(bToTop);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const TArray<TWeakObjectPtr<AGloamFoe>>& All = Mode->GetFoes();
	// The mouth itself first, then around it.
	FVector Spot = Heart;
	bool bFound = false;
	for (int32 Try = 0; Try < 17 && !bFound; ++Try)
	{
		const double Out = Try == 0 ? 0.0 : (Try < 9 ? 140.0 : 260.0);
		const double Angle = UE_DOUBLE_TWO_PI * Try / 8.0;
		FVector Free;
		if (!Mode->Flow.FindFreeNear(Heart + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Out, Wide + 6.f, Free)) { continue; }
		if (LevelAt(Free) != Level || !Mode->Flow.IsLineClear(Heart, Free)) { continue; }
		if (Hero && FVector::Dist2D(Hero->GetActorLocation(), Free) < Wide + 75.0) { continue; }
		bFound = true;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : All)
		{
			const AGloamFoe* Other = Entry.Get();
			if (Other && Other != &Foe && Other->IsUp() && FVector::Dist2D(Other->GetActorLocation(), Free) < Wide + Other->GetSimpleCollisionRadius() + 4.0) { bFound = false; break; }
		}
		if (bFound) { Spot = Free; }
	}
	if (!bFound) { return false; }

	FRotator Look = Way->FaceAt(bToTop, Foe.GetActorRotation());
	if (Hero) { const FVector To = (Hero->GetActorLocation() - Spot).GetSafeNormal2D(); if (!To.IsNearlyZero()) { Look = To.Rotation(); } }
	Spot.Z = Foe.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.0;
	if (AGloamBrain* Brain = FGloamFoeHand::Brain(Foe)) { Brain->StopMovement(); }
	Foe.GetCharacterMovement()->StopMovementImmediately();
	Foe.TeleportTo(Spot, Look, false, true);
	Foe.Rouse(true);
	// It needs a moment to look about, so nobody is struck out of a wall.
	FGloamFoeHand::Stagger(Foe, GloamLevels::ArriveStun);
	Way->Stir(bToTop);
	return true;
}

void AGloamLevelsKeeper::Sweep()
{
	const TArray<TWeakObjectPtr<AGloamFoe>> All = Mode->GetFoes();
	int32 Hunting = 0;
	for (const FComing& One : Coming) { Hunting += One.bHunts ? 1 : 0; }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : All)
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBoss() || UGloamWild::IsLiving(*Foe)) { continue; }      // UGloamWild lays its animals down itself
		const int32 Level = LevelAt(Foe->GetActorLocation());
		if (Level == HeroOn || Coming.ContainsByPredicate([Foe](const FComing& One) { return One.Foe == Foe; })) { continue; }
		// Those that an event sends at the hero find him wherever he is. Everybody else lies down where it stands.
		if (Foe->GetSpawn().bAwake && Hunt(*Foe, Level, Hunting)) { ++Hunting; continue; }
		Foe->Doze(false);
		++Dozed;
	}
}

bool AGloamLevelsKeeper::Hunt(AGloamFoe& Foe, int32 Level, int32 Place)
{
	const FGloamFoeInfo& Row = GloamRules::Foe(Foe.GetKind());
	if (Row.Speed <= 0.f) { return false; }
	int32 Best = INDEX_NONE;
	bool bBestTop = true;
	double BestFar = TNumericLimits<double>::Max();
	for (int32 Link = 0; Link < Links.Num(); ++Link)
	{
		if (!Links[Link]) { continue; }
		const FGloamLevelLink& Plan = Links[Link]->GetPlan();
		for (const bool bTop : { true, false })
		{
			if (Plan.LevelAt(bTop) != Level || Plan.LevelAt(!bTop) != HeroOn || !GloamLevels::MayUse(Plan.Kind, bTop, Row.CapsuleRadius)) { continue; }
			const double Far = FVector::Dist2D(Links[Link]->MouthAt(bTop), Foe.GetActorLocation());
			if (Far < BestFar) { BestFar = Far; Best = Link; bBestTop = bTop; }
		}
	}
	if (Best == INDEX_NONE) { return false; }                   // two levels away: it lies down until he is nearer
	FComing& One = Coming.AddDefaulted_GetRef();
	One.Foe = &Foe;
	One.Link = Best;
	One.bFromTop = bBestTop;
	One.bHunts = true;
	One.Left = FMath::Clamp(static_cast<float>(BestFar) / Row.Speed + 1.5f, 2.f, 10.f) + 0.5f * Place;
	Foe.DrawTo(Links[Best]->LureAt(bBestTop), One.Left);
	return true;
}

// ---------------------------------------------------------------- For others

bool AGloamLevelsKeeper::FallsDown(const UObject* WorldContext, const FVector& At, FVector& OutBelow)
{
	const AGloamLevelsKeeper* Here = Find(WorldContext);
	if (!Here || !Here->Mode) { return false; }
	const FIntPoint Cell = Here->Mode->GetFloorInfo().WorldToCell(At);
	for (const AGloamLevelLink* Link : Here->Links)
	{
		if (!Link || Link->GetPlan().Kind != EGloamLink::Hole || Link->GetPlan().Shaft() != Cell) { continue; }
		OutBelow = Link->MouthAt(false);
		return true;
	}
	return false;
}

FVector AGloamLevelsKeeper::Toward(const UObject* WorldContext, const FVector& Goal)
{
	const AGloamLevelsKeeper* Here = Find(WorldContext);
	const AGloamWizard* Hero = Here ? AGloamWizard::Find(WorldContext) : nullptr;
	if (!Hero || Here->LevelAt(Goal) == Here->HeroOn) { return Goal; }
	const FGloamFloorInfo& Info = Here->Mode->GetFloorInfo();
	int32 Link = INDEX_NONE;
	bool bTop = false;
	const FIntPoint Cell = GloamLevels::FirstGoal(Here->Mode->Layout, Info.WorldToCell(Hero->GetActorLocation()), Info.WorldToCell(Goal), Link, bTop);
	return Link == INDEX_NONE ? Goal : Info.CellToWorld(Cell);
}

bool AGloamLevelsKeeper::PlaceMark(const UObject* WorldContext, FVector& InOutAt)
{
	const AGloamLevelsKeeper* Here = Find(WorldContext);
	if (!Here || Here->LevelAt(InOutAt) == Here->ShownLevel()) { return true; }
	if (Here->ShownLevel() != Here->HeroOn) { return false; }
	InOutAt = Toward(WorldContext, InOutAt);
	return true;
}

bool AGloamLevelsKeeper::IsShown(const FIntPoint& Cell) const { return !Mode || Mode->Layout.Levels.LevelOf(Cell) == ShownLevel(); }

void AGloamLevelsKeeper::TurnPage(int32 By)
{
	const int32 Next = FMath::Clamp(ShownLevel() + By, 0, NumLevels() - 1);
	if (Next == ShownLevel()) { return; }
	Page = Next == HeroOn ? INDEX_NONE : Next;
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::PageRustle); }
}

FText AGloamLevelsKeeper::PageTitle() const
{
	const FText Name = LevelName(ShownLevel(), NumLevels());
	bool bSeen = false;
	for (int32 Index = 0; Mode && !bSeen && Index < Mode->GetFloorInfo().Seen.Num(); ++Index)
	{
		bSeen = Mode->GetFloorInfo().Seen[Index] && IsShown(FIntPoint(Index % Mode->GetFloorInfo().Width, Index / Mode->GetFloorInfo().Width));
	}
	if (!bSeen) { return FText::Format(LOCTEXT("PageUnseen", "{0}, not found yet"), Name); }
	return ShownLevel() == HeroOn ? FText::Format(LOCTEXT("PageHere", "{0}, where you are"), Name) : Name;
}

void AGloamLevelsKeeper::AddMarks(TArray<FGloamLinkMark>& Out, bool bAll) const
{
	if (!Mode) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const int32 Level = ShownLevel();
	for (const AGloamLevelLink* Link : Links)
	{
		if (!Link) { continue; }
		for (const bool bTop : { true, false })
		{
			const FIntPoint Cell = Link->GetPlan().Mouth(bTop);
			if (Link->GetPlan().LevelAt(bTop) != Level || !Info.InGrid(Cell) || !(bAll || Info.Seen[Info.ToIndex(Cell)])) { continue; }
			// One cannot climb a hole, so its lower end is no way and gets no sign.
			if (!bTop && !Link->GetPlan().GoesUp()) { continue; }
			Out.Add({ Cell, Link->GetPlan().Kind, !bTop, Link->IsOpenAt(bTop) });
		}
	}
}

void AGloamLevelsKeeper::Report() const
{
	if (!Mode) { return; }
	UE_LOG(LogGloam, Display, TEXT("%d levels, the hero is on %d. Crossed %d times, %d were to follow and %d did, %d hunted him down, %d fell asleep, %d on their way"),
		NumLevels(), HeroOn + 1, Crossings, Planned, Followed, Hunted, Dozed, Coming.Num());
	for (int32 Level = 0; Level < NumLevels(); ++Level)
	{
		const FGloamLevel& One = Mode->Layout.Levels.Levels[Level];
		int32 Up = 0;
		int32 Awake = 0;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			const AGloamFoe* Foe = Entry.Get();
			if (!Foe || !Foe->IsUp() || LevelAt(Foe->GetActorLocation()) != Level) { continue; }
			++Up;
			Awake += Foe->IsAwake() ? 1 : 0;
		}
		UE_LOG(LogGloam, Display, TEXT("  level %d: %d rooms, %d x %d cells, %s, %d foes, %d awake"), Level + 1, One.Rooms, One.High.X - One.Low.X + 1, One.High.Y - One.Low.Y + 1, GloamLevels::Air(One.Air).Name, Up, Awake);
	}
	for (int32 Link = 0; Link < Links.Num(); ++Link)
	{
		if (!Links[Link]) { continue; }
		const FGloamLevelLink& Plan = Links[Link]->GetPlan();
		UE_LOG(LogGloam, Display, TEXT("  way %d: %s from level %d at %d,%d to level %d at %d,%d%s"), Link, GloamLevels::LinkName(Plan.Kind), Plan.Upper + 1, Plan.Top.X, Plan.Top.Y, Plan.Lower + 1, Plan.Foot.X, Plan.Foot.Y,
			Links[Link]->IsOpenAt(true) == Links[Link]->IsOpenAt(false) ? TEXT("") : (Links[Link]->IsOpenAt(true) ? TEXT(", open above") : TEXT(", open below")));
	}
}

// ---------------------------------------------------------------- The trial of the followers

void AGloamLevelsKeeper::TryFollowers(int32 Tries)
{
	TriesLeft = FMath::Clamp(Tries, 1, 1000);
	TriesDone = TryBad = TryStuck = TryStage = 0;
	TryClock = 0.f;
}

// Four small foes and a large one beside a mouth, the hero goes, and three seconds later it is counted who has come and who moves.
void AGloamLevelsKeeper::TickTry(float DeltaTime)
{
	AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero || !Hero->IsUp() || (TryClock -= DeltaTime) > 0.f) { return; }
	Hero->Restore();
	if (TryStage == 0)
	{
		// The next way that begins on his level.
		int32 Pick = INDEX_NONE;
		bool bTop = true;
		for (int32 Step = 0; Step < Links.Num() * 2 && Pick == INDEX_NONE; ++Step)
		{
			const int32 One = (TriesDone + Step / 2) % Links.Num();
			bTop = Step % 2 == 0;
			if (Links[One] && Links[One]->GetPlan().LevelAt(bTop) == HeroOn && (bTop || Links[One]->GetPlan().GoesUp())) { Pick = One; }
		}
		if (Pick == INDEX_NONE) { TriesLeft = 0; return; }
		Links[Pick]->CarriedTo(bTop);
		GoLink = Pick;
		bGoFromTop = bTop;
		const FVector Spot = Links[Pick]->StandAt(bTop);
		Hero->TeleportTo(FVector(Spot.X, Spot.Y, Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0), Hero->GetActorRotation(), false, true);
		static const EGloamFoeKind Kinds[] = { EGloamFoeKind::BrassUsher, EGloamFoeKind::KelpHound, EGloamFoeKind::Siltling, EGloamFoeKind::CinderMoth, EGloamFoeKind::RustBoar };
		TryFoes.Reset();
		TryFrom.Reset();
		TryWant = 0;
		for (int32 One = 0; One < UE_ARRAY_COUNT(Kinds); ++One)
		{
			FGloamFoeSpawn Spawn;
			Spawn.Kind = Kinds[One];
			Spawn.Floor = 1;
			Spawn.bAwake = true;
			Spawn.bNoRewards = true;
			FVector Free = Spot;
			Mode->Flow.FindFreeNear(Spot + FRotator(0.0, 72.0 * One + 20.0 * TriesDone, 0.0).Vector() * (260.0 + 90.0 * One), 70.f, Free);
			Spawn.Location = Free;
			AGloamFoe* Foe = LevelAt(Free) == HeroOn ? Mode->SpawnFoe(Spawn) : nullptr;
			if (!Foe) { continue; }
			TryFoes.Add(Foe);
			TryWant += GloamLevels::MayUse(Links[Pick]->GetPlan().Kind, bTop, GloamRules::Foe(Kinds[One]).CapsuleRadius) ? 1 : 0;
		}
		TryStage = 1;
		TryClock = 0.8f;
		return;
	}
	if (TryStage == 1)
	{
		// They have had time to stand up. A lift may have left in between.
		GoRest = 0.f;
		Links[GoLink]->CarriedTo(bGoFromTop);
		if (Go(GoLink, bGoFromTop, Hero)) { TryStage = 2; TryClock = 3.4f; }
		else { TryClock = 0.2f; }
		return;
	}
	if (TryStage == 2)
	{
		for (const TWeakObjectPtr<AGloamFoe>& Entry : TryFoes) { TryFrom.Add(Entry.IsValid() ? Entry->GetActorLocation() : FVector::ZeroVector); }
		// He runs a little way off, so that they have to walk.
		FVector Free;
		if (Mode->Flow.FindFreeNear(Hero->GetActorLocation() + FRotator(0.0, 40.0 * TriesDone, 0.0).Vector() * 700.0, 45.f, Free) && LevelAt(Free) == HeroOn) { Hero->TeleportTo(FVector(Free.X, Free.Y, Hero->GetActorLocation().Z), Hero->GetActorRotation(), false, true); }
		TryStage = 3;
		TryClock = 1.6f;
		return;
	}
	int32 Came = 0;
	for (int32 One = 0; One < TryFoes.Num(); ++One)
	{
		AGloamFoe* Foe = TryFoes[One].Get();
		if (!Foe) { continue; }
		if (LevelAt(Foe->GetActorLocation()) == HeroOn)
		{
			++Came;
			const bool bClose = FVector::Dist2D(Foe->GetActorLocation(), Hero->GetActorLocation()) < 420.0;
			if (!Mode->IsWalkable(Foe->GetActorLocation()) || (!bClose && FVector::Dist2D(Foe->GetActorLocation(), TryFrom[One]) < 40.0)) { ++TryStuck; }
		}
		Foe->Destroy();
	}
	if (Came < TryWant) { ++TryBad; UE_LOG(LogGloam, Warning, TEXT("Try %d by the %s: %d of %d came"), TriesDone + 1, GloamLevels::LinkName(Links[GoLink]->GetPlan().Kind), Came, TryWant); }
	++TriesDone;
	TryStage = 0;
	TryClock = 0.2f;
	if (--TriesLeft == 0) { UE_LOG(LogGloam, Display, TEXT("GloamLevels: %d tries, %d with somebody missing, %d foes stuck"), TriesDone, TryBad, TryStuck); }
}

#if !UE_BUILD_SHIPPING
namespace GloamLevelLinksLocal
{
	void RunReport(const TArray<FString>& Words, UWorld* World)
	{
		const AGloamLevelsKeeper* Here = AGloamLevelsKeeper::Find(World);
		if (Here) { Here->Report(); }
		else { UE_LOG(LogGloam, Display, TEXT("This floor is flat. Gloam.Trial.Levels 2 or 3, then another floor")); }
	}

	void RunGo(const TArray<FString>& Words, UWorld* World)
	{
		AGloamLevelsKeeper* Here = AGloamLevelsKeeper::Find(World);
		if (!Here || Words.Num() == 0) { return; }
		if (!Here->GoBy(FCString::Atoi(*Words[0]))) { UE_LOG(LogGloam, Display, TEXT("That way cannot be used now")); }
	}

	void RunFollow(const TArray<FString>& Words, UWorld* World)
	{
		if (AGloamLevelsKeeper* Here = AGloamLevelsKeeper::Find(World)) { Here->TryFollowers(Words.Num() > 0 ? FCString::Atoi(*Words[0]) : 100); }
	}

	FAutoConsoleCommandWithWorldAndArgs LevelsReportCommand(TEXT("Gloam.Levels.Report"), TEXT("The levels of this floor, the ways between them, and who came after the hero"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunReport));
	FAutoConsoleCommandWithWorldAndArgs LevelsGoCommand(TEXT("Gloam.Levels.Go"), TEXT("The hero takes a way wherever he stands: Gloam.Levels.Go <number from the report>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunGo));
	FAutoConsoleCommandWithWorldAndArgs LevelsFollowCommand(TEXT("Gloam.Levels.Follow"), TEXT("Counts whether foes come after the hero through every way: Gloam.Levels.Follow [tries, 100]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunFollow));
}
#endif

#undef LOCTEXT_NAMESPACE
