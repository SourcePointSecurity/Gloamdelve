#include "GloamMayor.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBossBody.h"
#include "GloamBrain.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "World/GloamOmens.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamMayorLocal
{
	constexpr int32 TramCount = 3;              // that can run at once: one for each third of his health
	constexpr float TramSpeed = 1500.f;         // as in the score of the tram (GloamBossScores.cpp)
	constexpr int32 HorseCount = 16;
	constexpr float LeapSeconds = 0.55f;

	constexpr float LureWithin = 400.f;         // of him, when he calls
	constexpr float BodyRadius = 95.f;          // GloamTables: its radius
	constexpr float TramHalf = 80.f;
	// The line runs through the hero, at most 22.5 degrees beside the line from him to the hero: 0.383 of the way.
	static_assert(LureWithin * 0.383f < TramHalf + BodyRadius, "Tram: whoever stands within 400 always has it run through him, 153 of 175");

	constexpr float OpenByTram = 3.8f;
	constexpr float OpenByBlows = 3.2f;
	constexpr float OpenPause = 13.f;
	constexpr float OpenHurt = 1.6f;            // blows count this much more
	constexpr float WindHurtScale = 1.3f;
	constexpr float AjarHurt = 1.12f;
	constexpr float WindSeconds = 2.4f;
	constexpr float SpringShare = 0.03f;        // of his health, taken while he is wound: the doors spring
	constexpr int32 MachinesPerWinding = 3;

	// The body, joint by joint: Docs/ART_V4B.md. The old pieces stand in for it: brass ushers, the Lampwright's coat, a small tower.
	const GloamBossBody::FPiece Pieces[] =
	{
		{ TEXT("Body"), TEXT("SM_Mayor_Torso"), false, TEXT("SM_LampwrightBody"), FVector(0.0, 0.0, -14.0), FRotator::ZeroRotator, FVector(0.95, 0.9, 1.0) },
		{ TEXT("Works"), TEXT("SM_Mayor_Works"), false, TEXT("SM_Gears"), FVector(0.0, 0.0, -34.0), FRotator::ZeroRotator, FVector(0.24, 0.22, 0.22) },
		{ TEXT("SpinWheel"), TEXT("SM_Mayor_Wheel"), false, TEXT("SM_MeridianRingInner"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.2, 0.2, 0.4) },
		{ TEXT("DoorL"), TEXT("SM_Mayor_DoorL"), false, TEXT("SM_EngineDoor"), FVector(4.0, 24.0, 0.0), FRotator::ZeroRotator, FVector(0.4, 0.34, 0.72) },
		{ TEXT("DoorR"), TEXT("SM_Mayor_DoorR"), false, TEXT("SM_EngineDoor"), FVector(4.0, -24.0, 0.0), FRotator::ZeroRotator, FVector(0.4, 0.34, 0.72) },
		{ TEXT("Chain"), TEXT("SM_Mayor_Chain"), false, TEXT("SM_MeridianRingInner"), FVector(4.0, 0.0, 4.0), FRotator(-16.f, 0.f, 0.f), FVector(0.44, 0.5, 0.6) },
		{ TEXT("HangBell"), TEXT("SM_Mayor_ChainBell"), false, TEXT("SM_ChimeBell"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.6) },
		{ TEXT("TailL"), TEXT("SM_Mayor_Tail"), true, TEXT("SM_ChimeArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.2, 2.6, 1.3) },
		{ TEXT("TailR"), TEXT("SM_Mayor_Tail"), false, TEXT("SM_ChimeArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.2, 2.6, 1.3) },
		{ TEXT("Head"), TEXT("SM_Mayor_Head"), false, TEXT("SM_UsherHead"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.6, 1.6, 1.05) },
		{ TEXT("Jaw"), TEXT("SM_Mayor_Jaw"), false, TEXT("SM_FxHook"), FVector(14.0, 0.0, -4.0), FRotator::ZeroRotator, FVector(0.7) },
		{ TEXT("Hat"), TEXT("SM_Mayor_Hat"), false, TEXT("SM_ClockTower"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.27) },
		{ TEXT("HatLid"), TEXT("SM_Mayor_HatLid"), false, TEXT("SM_SpecimenLid"), FVector(38.0, 0.0, 38.0), FRotator::ZeroRotator, FVector(0.7) },
		{ TEXT("HandHour"), TEXT("SM_Mayor_HandHour"), false, TEXT("SM_FxHook"), FVector(0.0, 0.0, 9.0), FRotator(90.f, 0.f, 0.f), FVector(0.4, 0.2, 0.2) },
		{ TEXT("HandMinute"), TEXT("SM_Mayor_HandMinute"), false, TEXT("SM_FxHook"), FVector(0.0, 0.0, 14.0), FRotator(90.f, 0.f, 0.f), FVector(0.6, 0.14, 0.2) },
		{ TEXT("ArmL"), TEXT("SM_Mayor_UpperArm"), true, TEXT("SM_UsherArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.6, 1.6, 0.78) },
		{ TEXT("ArmR"), TEXT("SM_Mayor_UpperArm"), false, TEXT("SM_UsherArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.6, 1.6, 0.78) },
		{ TEXT("ElbowL"), TEXT("SM_Mayor_ForeArm"), true, TEXT("SM_UsherArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.35, 1.35, 0.74) },
		{ TEXT("ElbowR"), TEXT("SM_Mayor_ForeArm"), false, TEXT("SM_UsherArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.35, 1.35, 0.74) },
		{ TEXT("WristL"), TEXT("SM_Mayor_Glove"), false, TEXT("SM_FxOrreryBall"), FVector(0.0, 0.0, -14.0), FRotator::ZeroRotator, FVector(0.75) },
		{ TEXT("Baton"), TEXT("SM_Mayor_Baton"), false, TEXT("SM_ChoirBaton"), FVector(24.0, 0.0, 0.0), FRotator(-90.f, 0.f, 0.f), FVector(1.2) },
		{ TEXT("WristR"), TEXT("SM_Mayor_KeySocket"), false, TEXT("SM_ChimeBell"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.55) },
		{ TEXT("Key"), TEXT("SM_Mayor_Key"), false, TEXT("SM_UsherMaul"), FVector(0.0, 0.0, -34.0), FRotator::ZeroRotator, FVector(0.6) },
		{ TEXT("LegL"), TEXT("SM_Mayor_Thigh"), true, TEXT("SM_UsherThigh"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.9, 1.9, 1.05) },
		{ TEXT("LegR"), TEXT("SM_Mayor_Thigh"), false, TEXT("SM_UsherThigh"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.9, 1.9, 1.05) },
		{ TEXT("KneeL"), TEXT("SM_Mayor_Shin"), true, TEXT("SM_UsherShin"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.8, 1.9, 1.26) },
		{ TEXT("KneeR"), TEXT("SM_Mayor_Shin"), false, TEXT("SM_UsherShin"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.8, 1.9, 1.26) },
	};

	const FLinearColor Tin(0.72f, 0.74f, 0.76f);

	bool IsMachine(int32 Move)
	{
		return Move == GloamBossMove::TramLine || Move == GloamBossMove::ClockHands || Move == GloamBossMove::Carousel
			|| Move == GloamBossMove::Overture || Move == GloamBossMove::WireFall;
	}

	void Shown(UStaticMeshComponent* Part, bool bOn)
	{
		if (Part && Part->GetVisibleFlag() != bOn) { Part->SetVisibility(bOn); }
	}
}

AGloamMayor::AGloamMayor(const FObjectInitializer& Init) : Super(Init) { FarLimit = 330.f; }

void AGloamMayor::BuildBody()
{
	using namespace GloamMayorLocal;
	Puppet->SetGait(EGloamGait::Walk, 150.f, Row.Speed);
	Puppet->Style.StepHeight = 24.f;
	Puppet->Style.FootWeight = 1.f;
	Puppet->Style.LeanShare = 0.4f;
	Puppet->Style.Breath = 0.4f;
	Puppet->Style.Bend = 0.7f;
	Puppet->Style.Twist = 0.8f;
	Puppet->Style.HeadYaw = 45.f;
	Puppet->Style.Loose = 0.8f;
	const auto Joint = [this](const TCHAR* Name, const TCHAR* Parent, double X, double Y, double Z, const FRotator& Rest = FRotator::ZeroRotator)
	{
		Puppet->AddJoint(FName(Name), Parent ? FName(Parent) : FName(NAME_None), FVector(X, Y, Z), Rest);
	};
	// The joints his pieces were drawn round: Docs/ART_V4B.md, "The Mayor of Tin".
	Joint(TEXT("Body"), nullptr, 0.0, 0.0, 112.0);
	Joint(TEXT("Works"), TEXT("Body"), 22.0, 0.0, 44.0);
	Joint(TEXT("SpinWheel"), TEXT("Works"), 32.0, 0.0, 14.0, FRotator(-90.f, 0.f, 0.f));
	Joint(TEXT("DoorL"), TEXT("Body"), 72.0, -47.0, 40.0);
	Joint(TEXT("DoorR"), TEXT("Body"), 72.0, 47.0, 40.0);
	Joint(TEXT("Chain"), TEXT("Body"), 0.0, 0.0, 132.0);
	Joint(TEXT("HangBell"), TEXT("Chain"), 79.0, 0.0, -42.0);
	Joint(TEXT("TailL"), TEXT("Body"), -56.0, -30.0, 4.0, FRotator(0.f, 14.f, 0.f));
	Joint(TEXT("TailR"), TEXT("Body"), -56.0, 30.0, 4.0, FRotator(0.f, -14.f, 0.f));
	Joint(TEXT("Head"), TEXT("Body"), 4.0, 0.0, 158.0, FRotator(6.f, 0.f, 0.f));
	Joint(TEXT("Jaw"), TEXT("Head"), 3.0, 0.0, 14.0);
	Joint(TEXT("Hat"), TEXT("Head"), -4.0, 0.0, 47.0, FRotator(7.f, 0.f, 0.f));
	Joint(TEXT("HatLid"), TEXT("Hat"), -41.0, 0.0, 80.0);
	Joint(TEXT("HandHour"), TEXT("HatLid"), 41.0, 0.0, 14.5);
	Joint(TEXT("HandMinute"), TEXT("HatLid"), 41.0, 0.0, 16.2);
	Joint(TEXT("ArmL"), TEXT("Body"), 0.0, -86.0, 114.0, FRotator(18.f, 0.f, 10.f));
	Joint(TEXT("ArmR"), TEXT("Body"), 0.0, 86.0, 114.0, FRotator(8.f, 0.f, -14.f));
	Joint(TEXT("ElbowL"), TEXT("ArmL"), 0.0, 0.0, -60.0, FRotator(58.f, 0.f, 0.f));
	Joint(TEXT("ElbowR"), TEXT("ArmR"), 0.0, 0.0, -60.0, FRotator(46.f, 0.f, 0.f));
	Joint(TEXT("WristL"), TEXT("ElbowL"), 0.0, 0.0, -60.0);
	Joint(TEXT("Baton"), TEXT("WristL"), 0.0, 0.0, -20.0);
	Joint(TEXT("WristR"), TEXT("ElbowR"), 0.0, 0.0, -60.0);
	Joint(TEXT("Key"), TEXT("WristR"), 0.0, 0.0, -20.0, FRotator(0.f, 20.f, 0.f));
	Joint(TEXT("LegL"), TEXT("Body"), 0.0, -34.0, -8.0, FRotator(0.f, -8.f, 0.f));
	Joint(TEXT("LegR"), TEXT("Body"), 0.0, 34.0, -8.0, FRotator(0.f, 8.f, 0.f));
	Joint(TEXT("KneeL"), TEXT("LegL"), 0.0, 0.0, -46.0);
	Joint(TEXT("KneeR"), TEXT("LegR"), 0.0, 0.0, -46.0);
	GloamBossBody::Wear(*Puppet, Pieces);
	// The coat tails are plates that hang, not the tail of an animal.
	for (const TCHAR* Tail : { TEXT("TailL"), TEXT("TailR") }) { Puppet->AddSpring(FName(Tail), FVector(-10.0, 0.0, -56.0), 90.f, 7.f, 3.f); }

	// His machines are made now, so that nothing has to be loaded in the middle of the fight.
	Trams.SetNum(TramCount);
	for (int32 i = 0; i < TramCount; ++i) { TramParts.Add(MakeLoose(TEXT("SM_HazardTram"))); }
	UGloamAssets* Assets = UGloamAssets::Get(this);
	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* Hand = MakeLoose(TEXT("SM_FxBeam"));
		if (UMaterialInterface* Skin = Assets ? Assets->Material(i == 0 ? EGloamMat::Brass : EGloamMat::Steel) : nullptr) { Hand->SetMaterial(0, Skin); }
		ClockParts.Add(Hand);
	}
	float Size = 1.f;
	const FName Horse = GloamBossBody::Loose(TEXT("SM_Mayor_Wheel"), TEXT("SM_Gears"), 0.32f, Size);
	if (Size >= 1.f) { Size = 2.4f; }           // the wheel out of his chest is small
	Leaps.SetNum(HorseCount);
	for (int32 i = 0; i < HorseCount; ++i) { HorseParts.Add(MakeLoose(Horse)); }
	HorseSize = HorseParts[0]->GetRelativeScale3D() * Size;
	PutAway();
}

void AGloamMayor::PutAway()
{
	using namespace GloamMayorLocal;
	for (FTram& Tram : Trams) { Tram.bRuns = false; }
	for (FLeap& Leap : Leaps) { Leap.Time = -1.f; }
	ClockLeft = 0.f;
	for (const TObjectPtr<UStaticMeshComponent>& Part : TramParts) { Shown(Part.Get(), false); }
	for (const TObjectPtr<UStaticMeshComponent>& Part : ClockParts) { Shown(Part.Get(), false); }
	for (const TObjectPtr<UStaticMeshComponent>& Part : HorseParts) { Shown(Part.Get(), false); }
}

float AGloamMayor::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	using namespace GloamMayorLocal;
	const float Amount = Super::FilterHit(Hit, Causer);
	if (Amount <= 0.f) { return Amount; }
	if (OpenLeft > 0.f) { return Amount * OpenHurt; }
	if (WindLeft > 0.f)
	{
		WindHurt += Amount;                     // whether his doors spring is looked at in the tick, outside of the blow
		return Amount * WindHurtScale;
	}
	return GetStage() >= 2 ? Amount * AjarHurt : Amount;
}

// ---------------------------------------------------------------- Attacks

bool AGloamMayor::PickOwn(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (Distance > 2000.f) { return false; }
	TArray<int32> Options;
	OfferNew(Options, Distance, bClear);
	if (Options.Num() == 0) { return false; }
	Out.Id = ChooseMove(Options);
	if (!PickNew(Out)) { return false; }
	if (GetStage() >= 2) { Out.Cooldown *= 0.75f; }         // overwound: less rest, the warnings stay as long as they were
	return true;
}

void AGloamMayor::WindupBegan(const FGloamFoeMove& Move)
{
	WindupNew(Move);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const FVector At = GetActorLocation();
	switch (Move.Id)
	{
	case GloamBossMove::TramLine:
		LidLeft = 1.4f;                         // the crier calls it out
		Fx->Cue(EGloamCue::TraderBell, At, 0.8f);
		break;
	case GloamBossMove::ClockHands: Fx->Cue(EGloamCue::Overwind, At, 0.8f); break;
	case GloamBossMove::Carousel:   Fx->Cue(EGloamCue::MachineBuild, At, 0.9f); break;
	case GloamBossMove::Overture:   Fx->Cue(EGloamCue::Bell, At, 1.2f); break;
	case GloamBossMove::ByLaw:
		LidLeft = 1.4f;
		Fx->Cue(EGloamCue::PageRustle, At, 0.8f);
		break;
	case GloamBossMove::WireFall:   Fx->Cue(EGloamCue::CoilHum, At, 1.1f); break;
	default: break;
	}
}

// The tram comes along the line from him to the hero. Close to him that line runs through his own coat.
void AGloamMayor::NoteLure()
{
	const AGloamWizard* Hero = GetHeroUp();
	bLured = Hero && FVector::Dist2D(FeetOf(Hero), Feet()) < GloamMayorLocal::LureWithin;
	bRunOver = false;
}

void AGloamMayor::StrikeBegan(const FGloamFoeMove& Move)
{
	if (Move.Id == GloamBossMove::TramLine) { NoteLure(); }
	bTailNext = false;
	StrikeNew(Move);
	if (Move.Id != GloamBossMove::March) { return; }
	// Where his feet come down, and when.
	Steps.Reset();
	MarchFrom = Feet();
	for (const FGloamFuse& Fuse : Fuses)
	{
		if (Fuse.Tag != GloamBossMove::March || Fuse.bAnnounced) { continue; }
		FStep& Step = Steps.AddDefaulted_GetRef();
		Step.At = Fuse.At;
		Step.When = Fuse.Delay + Fuse.Fuse;
	}
	Steps.Sort([](const FStep& A, const FStep& B) { return A.When < B.When; });
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void AGloamMayor::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	StrikeTickNew(Move, Elapsed, DeltaTime);
	if (Move.Id != GloamBossMove::March) { return; }
	FVector From = MarchFrom;
	float Since = 0.f;
	for (const FStep& Step : Steps)
	{
		if (Elapsed >= Step.When)
		{
			From = Step.At;
			Since = Step.When;
			continue;
		}
		// He waits until the mark has been seen, then he is there in time.
		const float Begins = FMath::Max(Since, Step.When - 0.45f);
		const float Share = FMath::Clamp((Elapsed - Begins) / FMath::Max(Step.When - Begins, 0.05f), 0.f, 1.f);
		const FVector Wanted = FMath::Lerp(From, Step.At, static_cast<double>(FMath::SmoothStep(0.f, 1.f, Share)));
		Glide(this, (Wanted - Feet()).GetClampedToMaxSize2D(1500.0 * DeltaTime), true);
		Puppet->SetLift(FMath::Sin(Share * UE_PI) * 38.f);
		return;
	}
	Puppet->SetLift(0.f);
}

void AGloamMayor::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	EndNew(Move, bCut);
	Steps.Reset();
	if (IsUp())
	{
		Puppet->SetLift(0.f);
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}
	if (bCut) { return; }
	if (GloamMayorLocal::IsMachine(Move.Id)) { ++Machines; }
}

// One of his marks is about to strike: the machine it belongs to is there at the same moment.
void AGloamMayor::MarkLanded(const FGloamFuse& Fuse)
{
	using namespace GloamMayorLocal;
	if (Fuse.Lays != EGloamBossFloor::None) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	switch (Fuse.Tag)
	{
	case GloamBossMove::TramLine:
	{
		RunTram(Fuse);
		const FVector Here = Feet();
		const FVector Near = FMath::ClosestPointOnSegment(Here, FVector(Fuse.At.X, Fuse.At.Y, 0.0), FVector(Fuse.To.X, Fuse.To.Y, 0.0));
		if (FVector::DistSquared2D(Here, Near) > FMath::Square(Fuse.Radius + GetSimpleCollisionRadius())) { break; }
		if (bLured && OpenRest <= 0.f) { bRunOver = true; }
		else { HopLeft = 0.5f; }                // he has seen it coming: a mayor does not get run over for nothing
		break;
	}
	case GloamBossMove::ClockHands: TurnClock(Fuse); break;
	case GloamBossMove::Carousel:   LeapHorse(Fuse); break;
	case GloamBossMove::Overture:
		if (!Fuse.bQuiet) { Puppet->Play(EGloamPose::Cast, 0.4f); }          // he beats the time
		if (Fx && !Fuse.bQuiet) { Fx->Cue(Fuse.bLane ? EGloamCue::BellSlam : EGloamCue::MaulHit, Fuse.At, Fuse.bLane ? 1.3f : 0.6f); }
		break;
	case GloamBossMove::March:
		if (Fx) { Fx->Cue(EGloamCue::EngineStomp, Fuse.At, 0.9f); }
		break;
	case GloamBossMove::ByLaw:
		if (Fx && !Fuse.bQuiet) { Fx->Cue(EGloamCue::Lever, GetActorLocation(), 0.6f); }
		break;
	default:
		break;
	}
}

// ---------------------------------------------------------------- The town's machines

void AGloamMayor::RunTram(const FGloamFuse& Fuse)
{
	using namespace GloamMayorLocal;
	// The one that has just come to the beginning of this piece goes on; else one that stands in its shed.
	int32 Which = INDEX_NONE;
	for (int32 i = 0; i < Trams.Num(); ++i)
	{
		if (Trams[i].bRuns && FVector::DistSquared2D(Trams[i].To, Fuse.At) < FMath::Square(90.0)) { Which = i; break; }
		if (!Trams[i].bRuns && Which == INDEX_NONE) { Which = i; }
	}
	if (!Trams.IsValidIndex(Which)) { return; }
	FTram& Tram = Trams[Which];
	const bool bNew = !Tram.bRuns;
	Tram.From = Fuse.At;
	Tram.To = Fuse.To;
	Tram.Time = 0.f;
	Tram.Seconds = FMath::Max(static_cast<float>(FVector::Dist2D(Fuse.At, Fuse.To)) / TramSpeed, 0.05f);
	Tram.bRuns = true;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	if (bNew) { Fx->Cue(EGloamCue::ChargeRush, Fuse.At, 0.6f); }
	Fx->Motes(EGloamMote::Spark, Fuse.At + FVector(0.0, 0.0, 12.0), FVector::UpVector, 8, 340.f, 0.7f, 1.1f);
}

void AGloamMayor::TurnClock(const FGloamFuse& Fuse)
{
	// Two or three hands land at one stroke: the broad one is the hour, the others are the minute and its tail.
	int32 Which = 0;
	if (Fuse.Radius < 55.f)
	{
		Which = bTailNext && GetStage() >= 1 ? 2 : 1;
		bTailNext = !bTailNext;
	}
	UStaticMeshComponent* Hand = ClockParts.IsValidIndex(Which) ? ClockParts[Which].Get() : nullptr;
	if (!Hand) { return; }
	const FVector Along = Fuse.To - Fuse.At;
	Hand->SetWorldLocationAndRotation(FVector((Fuse.At.X + Fuse.To.X) * 0.5, (Fuse.At.Y + Fuse.To.Y) * 0.5, 9.0 + Which * 4.0), FRotator(0.f, static_cast<float>(Along.Rotation().Yaw), 0.f));
	Hand->SetWorldScale3D(FVector(FMath::Max(Along.Size2D(), 40.0) / 100.0, Fuse.Radius * 0.009, 0.06));
	GloamMayorLocal::Shown(Hand, true);
	ClockLeft = 1.f;
	if (UGloamFx* Fx = UGloamFx::Get(this); Fx && Which == 0) { Fx->Cue(EGloamCue::Lever, GetActorLocation(), 1.2f); }
}

void AGloamMayor::LeapHorse(const FGloamFuse& Fuse)
{
	if (Leaps.Num() == 0) { return; }
	FLeap& Leap = Leaps[NextHorse % Leaps.Num()];
	Leap.At = Fuse.At;
	Leap.Time = 0.f;
	Leap.Way = FVector::DistSquared2D(Fuse.At, Feet()) > FMath::Square(560.0) ? -1.f : 1.f;     // the outer ring turns against the inner one
	++NextHorse;
	if (NextHorse % 13 == 1)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::OrreryPass, GetActorLocation(), 1.1f); }
	}
}

void AGloamMayor::TickMachines(float DeltaTime)
{
	using namespace GloamMayorLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 i = 0; i < Trams.Num(); ++i)
	{
		FTram& Tram = Trams[i];
		UStaticMeshComponent* Part = TramParts.IsValidIndex(i) ? TramParts[i].Get() : nullptr;
		if (!Tram.bRuns || !Part) { continue; }
		Tram.Time += DeltaTime;
		if (Tram.Time > Tram.Seconds + 0.12f)
		{
			Tram.bRuns = false;                 // the line ends here
			Shown(Part, false);
			if (Fx) { Fx->Motes(EGloamMote::Smoke, Tram.To + FVector(0.0, 0.0, 90.0), FVector::UpVector, 14, 170.f, 0.8f, 2.6f, FLinearColor(0.3f, 0.3f, 0.32f)); }
			continue;
		}
		const FVector At = FMath::Lerp(Tram.From, Tram.To, static_cast<double>(FMath::Min(Tram.Time / Tram.Seconds, 1.f)));
		Part->SetWorldLocationAndRotation(FVector(At.X, At.Y, 3.0), FRotator(0.f, static_cast<float>((Tram.To - Tram.From).Rotation().Yaw), 0.f));
		Shown(Part, true);
	}

	if (ClockLeft > 0.f)
	{
		ClockLeft -= DeltaTime;
		if (ClockLeft <= 0.f)
		{
			for (const TObjectPtr<UStaticMeshComponent>& Hand : ClockParts) { Shown(Hand.Get(), false); }
		}
	}

	for (int32 i = 0; i < Leaps.Num(); ++i)
	{
		FLeap& Leap = Leaps[i];
		UStaticMeshComponent* Part = HorseParts.IsValidIndex(i) ? HorseParts[i].Get() : nullptr;
		if (Leap.Time < 0.f || !Part) { continue; }
		Leap.Time += DeltaTime;
		const float T = Leap.Time / LeapSeconds;
		if (T >= 1.f)
		{
			Leap.Time = -1.f;
			Shown(Part, false);
			continue;
		}
		const float High = FMath::Sin(T * UE_PI);
		Part->SetWorldLocationAndRotation(Leap.At + FVector(0.0, 0.0, High * 110.f), FRotator(0.f, i * 45.f + Leap.Way * T * 270.f, 0.f));
		Part->SetWorldScale3D(HorseSize * FMath::Max(FMath::Min(High * 2.f, 1.f), 0.05f));
		Shown(Part, true);
	}
}

void AGloamMayor::CallTram()
{
	const AGloamWizard* Hero = GetHeroUp();
	if (!Hero || !IsUp() || IsEntering()) { return; }
	NoteLure();
	FGloamScoreIn In;
	In.Boss = Feet();
	In.Hero = FeetOf(Hero);
	In.Body = GetSimpleCollisionRadius();
	In.Stage = 0;                               // one at a time: this is only what the timetable says
	TArray<FGloamFuse> Marks;
	GloamBossMoods::Write(GloamBossMove::TramLine, In, Dice, Marks);
	TramBusy = GloamBossMoods::Length(Marks) + 0.1f;
	TramRest = GetStage() >= 2 ? 8.f : 10.f;
	for (FGloamFuse& Mark : Marks)
	{
		if (FitMark(Mark, In.Hero)) { Fuses.Add(Mark); }
	}
	LidLeft = 1.2f;
	Puppet->Play(EGloamPose::Cast, 0.8f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::TraderBell, GetActorLocation(), 0.8f); }
}

// ---------------------------------------------------------------- His coat

void AGloamMayor::WindUp()
{
	if (!IsUp() || OpenLeft > 0.f || IsEntering()) { return; }
	Machines = 0;
	WindLeft = GloamMayorLocal::WindSeconds;
	WindHurt = 0.f;
	WindBeat = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::Overwind, GetActorLocation(), 0.6f);
		Fx->Motes(EGloamMote::Steam, GetActorLocation(), GetActorForwardVector(), 14, 240.f, 0.6f, 2.f);
	}
}

void AGloamMayor::ThrowOpen(float Seconds)
{
	if (!IsUp()) { return; }
	WindLeft = 0.f;
	TramBusy = 0.f;
	bRunOver = false;
	Machines = 0;
	OpenLeft = Seconds;
	OpenRest = Seconds + GloamMayorLocal::OpenPause;
	ClearFuses();
	Stagger(Seconds, true);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector At = GetActorLocation();
		Fx->Cue(EGloamCue::ChandelierFall, At, 1.2f);
		Fx->Cue(EGloamCue::Bell, At, 0.6f);
		Fx->Ring(Feet(), 340.f, 0.5f, EGloamElement::Volt);
		Fx->Motes(EGloamMote::Spark, At, GetActorForwardVector() + FVector::UpVector, 40, 480.f, 0.7f, 1.4f);
		Fx->Motes(EGloamMote::Chip, At, GetActorForwardVector(), 18, 420.f, 0.8f, 1.4f, GloamMayorLocal::Tin);
	}
	if (AGloamWizard* Hero = GetHeroUp()) { Hero->Shake(0.4f); }
}

void AGloamMayor::TickSelf(float DeltaTime)
{
	using namespace GloamMayorLocal;
	OpenRest = FMath::Max(OpenRest - DeltaTime, 0.f);
	TramRest = FMath::Max(TramRest - DeltaTime, 0.f);
	TramBusy = FMath::Max(TramBusy - DeltaTime, 0.f);
	if (bRunOver)
	{
		bRunOver = false;
		if (OpenRest <= 0.f) { ThrowOpen(OpenByTram); }
		return;
	}
	if (OpenLeft > 0.f)
	{
		OpenLeft -= DeltaTime;
		if (OpenLeft > 0.f) { return; }
		OpenLeft = 0.f;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::MachineFold, GetActorLocation(), 0.8f); }
		return;
	}
	if (WindLeft > 0.f)
	{
		WindLeft -= DeltaTime;
		WindBeat -= DeltaTime;
		if (WindBeat <= 0.f)
		{
			WindBeat = 0.4f;
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Lever, GetActorLocation(), 1.4f); }
		}
		if (WindHurt < GetMaxHealth() * SpringShare) { return; }
		ThrowOpen(OpenByBlows);
		return;
	}

	const AGloamBrain* Brain = GetBrain();
	const bool bIdle = Brain && (Brain->GetMind() == EGloamMind::Chase || Brain->GetMind() == EGloamMind::Hold);
	if (!bIdle || Fuses.Num() > 0 || TramBusy > 0.f) { return; }
	if (Machines >= MachinesPerWinding) { WindUp(); }
	else if (GetStage() >= 1 && TramRest <= 0.f) { CallTram(); }
}

void AGloamMayor::ShapeBody(float DeltaTime)
{
	const float Wanted = OpenLeft > 0.f ? 1.f : (WindLeft > 0.f ? 0.62f : (GetStage() >= 2 ? 0.17f : 0.f));
	DoorShare = FMath::FInterpTo(DoorShare, Wanted, DeltaTime, OpenLeft > 0.f ? 14.f : 6.f);
	const float Rattle = GetStage() >= 2 && OpenLeft <= 0.f ? 2.5f * FMath::Sin(HandTurn * 0.13f) : 0.f;
	if (USceneComponent* Door = Puppet->FindJoint(TEXT("DoorL"))) { Door->SetRelativeRotation(FRotator(0.f, 118.f * DoorShare + Rattle, 0.f)); }
	if (USceneComponent* Door = Puppet->FindJoint(TEXT("DoorR"))) { Door->SetRelativeRotation(FRotator(0.f, -118.f * DoorShare + Rattle, 0.f)); }
	if (USceneComponent* Works = Puppet->FindJoint(TEXT("Works"))) { Works->SetRelativeLocationAndRotation(FVector(22.f + 36.f * DoorShare, 0.f, 44.f + 5.f * DoorShare), FRotator(24.f * DoorShare, 0.f, 0.f)); }

	// The great bell hangs before his works and is thrown aside with the doors.
	if (USceneComponent* Bell = Puppet->FindJoint(TEXT("HangBell")); Bell && DoorShare > 0.01f) { Bell->SetRelativeRotation(FRotator(0.f, 0.f, 74.f * DoorShare)); }
	// The hands on his hat: slow, quicker with every third, mad while the works lie bare.
	HandTurn = FMath::Fmod(HandTurn + DeltaTime * (OpenLeft > 0.f ? -900.f : 24.f + 60.f * GetStage()), 4320.f);
	if (USceneComponent* Hand = Puppet->FindJoint(TEXT("HandMinute"))) { Hand->SetRelativeRotation(FRotator(0.f, HandTurn, 0.f)); }
	if (USceneComponent* Hand = Puppet->FindJoint(TEXT("HandHour"))) { Hand->SetRelativeRotation(FRotator(0.f, HandTurn / 12.f, 0.f)); }

	LidLeft = FMath::Max(LidLeft - DeltaTime, 0.f);
	LidShare = FMath::FInterpTo(LidShare, LidLeft > 0.f || OpenLeft > 0.f ? 1.f : 0.f, DeltaTime, 12.f);
	if (USceneComponent* Lid = Puppet->FindJoint(TEXT("HatLid"))) { Lid->SetRelativeRotation(FRotator(62.f * LidShare, 0.f, 0.f)); }

	KeyTurn = FMath::Fmod(KeyTurn + DeltaTime * (WindLeft > 0.f ? 420.f : 0.f), 360.f);
	if (USceneComponent* Key = Puppet->FindJoint(TEXT("Key"))) { Key->SetRelativeRotation(FRotator(0.f, 20.f + KeyTurn, 0.f)); }

	if (HopLeft > 0.f)
	{
		HopLeft = FMath::Max(HopLeft - DeltaTime, 0.f);
		Puppet->SetLift(FMath::Sin(HopLeft / 0.5f * UE_PI) * 230.f);
	}

	Puff -= DeltaTime;
	if (Puff > 0.f) { return; }
	Puff = OpenLeft > 0.f ? 0.12f : 0.5f - 0.12f * GetStage();
	UGloamFx* Fx = UGloamFx::Get(this);
	const USceneComponent* Heart = Puppet->FindJoint(TEXT("Works"));
	const USceneComponent* Hat = Puppet->FindJoint(TEXT("Hat"));
	if (!Fx || !Heart || !Hat) { return; }
	Fx->Motes(EGloamMote::Steam, Hat->GetComponentLocation() + FVector(0.0, 0.0, 110.0), FVector::UpVector, 2, 120.f, 0.3f, 1.4f);
	if (DoorShare > 0.12f) { Fx->Motes(EGloamMote::Spark, Heart->GetComponentLocation(), GetActorForwardVector(), OpenLeft > 0.f ? 6 : 2, 260.f, 0.7f, 1.f); }
}

void AGloamMayor::StageBegan(int32 NewStage)
{
	PutAway();
	Machines = 0;
	TramBusy = 0.f;
	TramRest = 4.f;
	LidLeft = 1.6f;
	if (NewStage >= 2) { GloamBossBody::WearHurt(*Puppet, GloamMayorLocal::Pieces); }
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const FVector At = GetActorLocation();
	Fx->Cue(NewStage >= 2 ? EGloamCue::Overwind : EGloamCue::BellTravel, At, NewStage >= 2 ? 1.3f : 0.9f);
	Fx->Motes(EGloamMote::Steam, At, FVector::UpVector, 30, 360.f, 0.8f, 2.4f);
	Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 16, 420.f, 0.9f, 1.3f, GloamMayorLocal::Tin);
}

void AGloamMayor::AwakeTick(float DeltaTime)
{
	Super::AwakeTick(DeltaTime);
	if (!IsUp()) { return; }
	if (IsEntering())
	{
		// He lets himself be announced: the roof of his hat goes up, and the crier rings.
		if (!bCried && EntranceShare() > 0.12f)
		{
			bCried = true;
			LidLeft = 1.7f;
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::TraderBell, GetActorLocation(), 1.2f); }
		}
	}
	else
	{
		bCried = false;                         // for the next time it is played
		TickSelf(DeltaTime);
		if (!IsUp()) { return; }
	}
	TickMachines(DeltaTime);
	ShapeBody(DeltaTime);
}

void AGloamMayor::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	PutAway();
	Puppet->SetLift(0.f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		// The spring runs down all at once.
		const FVector At = GetActorLocation();
		Fx->Cue(EGloamCue::MachineFold, At, 0.5f);
		Fx->Cue(EGloamCue::Bell, At, 0.5f);
		Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 50, 620.f, 1.f, 1.8f, GloamMayorLocal::Tin);
		Fx->Motes(EGloamMote::Spark, At, FVector::UpVector, 60, 560.f, 1.f, 1.5f);
		Fx->Motes(EGloamMote::Steam, At, FVector::UpVector, 40, 300.f, 0.9f, 3.f);
	}
	Super::Fall(Causer);
}

// ---------------------------------------------------------------- Trying it out

#if !UE_BUILD_SHIPPING
namespace GloamMayorLocal
{
	AGloamMayor* Awake(UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamMayor* Mayor = Mode ? ::Cast<AGloamMayor>(Mode->GetBoss()) : nullptr;
		if (!Mayor) { UE_LOG(LogGloam, Display, TEXT("The Mayor of Tin is not awake here. Gloam.Boss MayorOfTin, then Gloam.Goto exit")); }
		return Mayor;
	}

	void OpenCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamMayor* Mayor = Awake(World)) { Mayor->ThrowOpen(Args.Num() > 0 ? FMath::Clamp(FCString::Atof(*Args[0]), 1.f, 30.f) : OpenByTram); }
	}

	void TramCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamMayor* Mayor = Awake(World)) { Mayor->CallTram(); }
	}

	void WindCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamMayor* Mayor = Awake(World)) { Mayor->WindUp(); }
	}

	void OrderCommand(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const int32 Seed = Hero ? Hero->Data().HeroSeed : 0;
		for (int32 Floor = GloamConst::BossEvery; Floor <= 70; Floor += GloamConst::BossEvery)
		{
			UE_LOG(LogGloam, Display, TEXT("Floor %d, %s: %s"), Floor, *GloamRules::BiomeName(GloamRules::BiomeFor(Floor, Seed)).ToString(),
				*GloamRules::Foe(Hero ? GloamOmens::BossOf(Hero->Data(), Floor) : GloamOmens::BossOf(Floor, Seed)).Name.ToString());
		}
	}

	FAutoConsoleCommandWithWorldAndArgs OrderConsole(TEXT("Gloam.Bosses.Order"),
		TEXT("Lists in the log which boss waits for this hero on which floor, down to 70"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&OrderCommand));
	FAutoConsoleCommandWithWorldAndArgs OpenConsole(TEXT("Gloam.Bosses.Open"),
		TEXT("The Mayor's doors spring open, his weak moment: Gloam.Bosses.Open [seconds]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&OpenCommand));
	FAutoConsoleCommandWithWorldAndArgs TramConsole(TEXT("Gloam.Bosses.Tram"),
		TEXT("The Mayor's tram comes now. Within 4 m of him it runs through him"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TramCommand));
	FAutoConsoleCommandWithWorldAndArgs WindConsole(TEXT("Gloam.Bosses.Wind"),
		TEXT("The Mayor is wound up now: blows at this time spring his doors"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&WindCommand));
}
#endif
