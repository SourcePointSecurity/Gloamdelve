#include "World/GloamBoxingRing.h"

#include "GloamBody.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Components/SceneComponent.h"
#include "Rules/GloamHome.h"
#include "GloamRules.h"
#include "World/GloamCrew.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamHomeBelow.h"
#include "World/GloamHomeFigure.h"
#include "World/GloamUsable.h"

#define LOCTEXT_NAMESPACE "GloamBoxingRing"

namespace GloamBoxingRingLocal
{
	constexpr float GongSeconds = 3.f;                  // to look round, and to walk in
	constexpr float MayStayOut = 3.f;
	constexpr int32 PostCount = 8;
	const FLinearColor Amber(1.f, 0.58f, 0.22f);
	const FLinearColor Teal(0.05f, 0.75f, 0.62f);
	const FLinearColor Coral(1.f, 0.25f, 0.20f);

	void Tell(const UObject* From, const FText& Line, const FLinearColor& Colour) { if (UGloamUi* Ui = UGloamUi::Get(From)) { Ui->Toast(Line, Colour); } }
}

AGloamBoxingRing::AGloamBoxingRing()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Base")));
}

void AGloamBoxingRing::Begin(AGloamGameMode& InMode, AGloamHomeFigure& InBo, bool bInHard, int32 Seed)
{
	using namespace GloamBoxingRingLocal;
	Mode = &InMode;
	Bo = &InBo;
	bHard = bInHard;
	Middle = GloamCrew::RingMiddle();
	Plan = GloamBoxing::Plan(Seed, bHard);
	GloamBoxing::FScore All;
	for (const GloamBoxing::FBlow& One : Plan) { All.Openings += One.What == GloamBoxing::EBlow::Open ? 1 : 0; }
	Need = GloamBoxing::Needed(All, bHard);
	InBo.SetMinded(false);
	InBo.SetSolid(false);                                   // the hero may stand just there
	InBo.PutAt(Middle, 45.f);
	FGloamHomeHand::Stand(InMode, Middle, GloamBoxing::BoWide);
	Guard = FGloamHomeHand::Place(InMode, EGloamUsable::Folk, Middle);
	if (Guard.IsValid())
	{
		Guard->SetReach(GloamBoxing::OpenReach);
		Guard->SetVerb(LOCTEXT("VerbNow", "Now! Tap him on the shoulder"));
		Guard->SetReady(false);
		Guard->OnUsed.BindUObject(this, &AGloamBoxingRing::OnPress);
	}
	for (int32 Index = 0; Index < PostCount; ++Index)
	{
		const FVector Rim = Middle + FRotator(0.f, 360.f * Index / PostCount, 0.f).Vector() * GloamBoxing::RingWide;
		AGloamErrandThing* Post = FGloamHomeHand::Lay(InMode, TEXT("SM_Ring_Post"), 99.f, Rim);
		if (Post) { Post->SetActorRotation(FRotator(0.f, 360.f * Index / PostCount + 180.f, 0.f)); Post->SetReady(false); Post->SetActorTickEnabled(false); Posts.Add(Post); }
		if (Index == 0) { continue; }                       // this side stays open: here the hero comes in from the fire
		const float Half = 360.f * (Index + 0.5f) / PostCount;
		const FVector Between = Middle + FRotator(0.f, Half, 0.f).Vector() * GloamBoxing::RingWide * FMath::Cos(UE_PI / PostCount);
		AGloamErrandThing* Rope = FGloamHomeHand::Lay(InMode, TEXT("SM_Ring_Ropes"), 474.5f, Between);
		if (Rope) { Rope->SetActorRotation(FRotator(0.f, Half, 0.f)); Rope->SetReady(false); Rope->SetActorTickEnabled(false); Posts.Add(Rope); }
	}
	Clock = GongSeconds;
	Step = EStep::Gong;
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Banner(LOCTEXT("Title", "Three rounds with Bo"), FText::Format(LOCTEXT("Under", "Get off the marks. When his guard is down, step in and press. {0} times wins"), Need)); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Bell, Middle, 1.5f); }
}

void AGloamBoxingRing::EndPlay(const EEndPlayReason::Type Reason)
{
	ClearMark();                                            // the floor may go in the middle of a bout
	Super::EndPlay(Reason);
}

void AGloamBoxingRing::ClearMark()
{
	if (UGloamFx* Fx = Warning != 0 ? UGloamFx::Get(this) : nullptr) { Fx->CancelWarning(Warning); }
	Warning = 0;
}

void AGloamBoxingRing::Show(const AGloamWizard& Hero)
{
	using namespace GloamBoxing;
	const FBlow& Blow = Plan[At];
	UGloamFx* Fx = UGloamFx::Get(this);
	AGloamHomeFigure* Who = Bo.Get();
	Mark = FVector(Hero.GetActorLocation().X, Hero.GetActorLocation().Y, 0.0);
	const FVector Way = (Mark - Middle).GetSafeNormal2D();
	if (Who && !Way.IsNearlyZero()) { Who->Face(static_cast<float>(Way.Rotation().Yaw)); }
	if (Who && FVector::Dist2D(Hero.GetActorLocation(), Middle) > GloamBoxing::BoWide + GloamBoxing::HeroWide + 10.f) { Who->SetSolid(true); }
	Clock = Blow.Seconds;
	Step = EStep::Shows;
	bUsed = false;
	switch (Blow.What)
	{
	case EBlow::Jab:
		if (Fx) { Warning = Fx->WarnCircle(Mark, Blow.Size, Blow.Seconds); }
		if (Who) { Who->Strike(0, Blow.Seconds + 0.35f, Blow.Seconds); }
		break;
	case EBlow::Straight:
		if (Fx) { Warning = Fx->WarnLine(Middle, Middle + Way * RingWide, Blow.Size * 2.f, Blow.Seconds); }
		if (Who) { Who->Strike(1, Blow.Seconds + 0.35f, Blow.Seconds); }
		break;
	case EBlow::Round:
		if (Fx) { Warning = Fx->WarnCircle(Middle, Blow.Size, Blow.Seconds); }
		if (Who) { Who->Strike(2, Blow.Seconds + 0.4f, Blow.Seconds); }
		break;
	default:
		++Score.Openings;
		if (Who) { Who->Tire(Blow.Seconds); }
		if (Guard.IsValid()) { Guard->SetReady(true); Guard->SetLight(GloamBoxingRingLocal::Teal, 40.f, 520.f); }
		if (Fx) { Fx->Cue(EGloamCue::WispChime, Middle); }
		return;
	}
	if (Fx) { Fx->Cue(EGloamCue::FoeWindup, Middle); }
}

void AGloamBoxingRing::Land(AGloamWizard& Hero)
{
	using namespace GloamBoxing;
	const FBlow& Blow = Plan[At];
	Warning = 0;                                            // it has run out by itself
	Clock = Blow.Rest;
	Step = EStep::Rests;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Blow.What == EBlow::Open)
	{
		if (Guard.IsValid()) { Guard->SetReady(false); Guard->SetLight(GloamBoxingRingLocal::Teal, 0.f); }
	}
	else
	{
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, Blow.What == EBlow::Jab ? Mark : Middle); }
		if (Lands(Blow, Middle, Mark, Hero.GetActorLocation()))
		{
			++Score.Struck;
			Hero.Perform(EGloamAct::HurtLight, 0.35f);
			Hero.Shake(0.25f);
			if (Fx)
			{
				Fx->Cue(EGloamCue::HitFlesh, Hero.GetActorLocation());
				Fx->Motes(EGloamMote::Dust, Hero.GetActorLocation(), FVector::UpVector, 14, 200.f, 0.8f);
			}
			if (IsOut(Score)) { End(false); return; }
			GloamBoxingRingLocal::Tell(this, FText::Format(LOCTEXT("Struck", "Struck {0} of {1} times. One more than that and you are out"), Score.Struck, MostStruck), GloamBoxingRingLocal::Coral);
		}
	}
	++At;
	if (At >= Plan.Num()) { End(false); return; }
	if (At % BlowsOfRound(bHard) == 0)
	{
		if (Fx) { Fx->Cue(EGloamCue::Bell, Middle, 1.5f); }
		GloamBoxingRingLocal::Tell(this, FText::Format(LOCTEXT("Round", "Round {0}"), At / BlowsOfRound(bHard) + 1), GloamBoxingRingLocal::Amber);
	}
}

void AGloamBoxingRing::OnPress(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (Step != EStep::Shows || bUsed || !Plan.IsValidIndex(At) || Plan[At].What != GloamBoxing::EBlow::Open) { return; }
	bUsed = true;
	++Score.Used;
	Thing->SetReady(false);
	Thing->SetLight(GloamBoxingRingLocal::Teal, 0.f);
	if (Wizard) { Wizard->FaceFor((Middle - Wizard->GetActorLocation()).GetSafeNormal2D(), 0.4f); Wizard->Perform(EGloamAct::Thrust, 0.4f); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::GuardHit, Middle);
		Fx->Motes(EGloamMote::Star, Middle + FVector(0.0, 0.0, 150.0), FVector::UpVector, 12, 170.f, 0.8f);
	}
	GloamBoxingRingLocal::Tell(this, FText::Format(LOCTEXT("Used", "{0} of the {1} you need"), Score.Used, Need), GloamBoxingRingLocal::Teal);
}

void AGloamBoxingRing::End(bool bLeft)
{
	using namespace GloamBoxingRingLocal;
	if (Step == EStep::Over) { return; }
	Step = EStep::Over;
	Clock = 2.2f;
	ClearMark();
	if (Guard.IsValid()) { Guard->SetReady(false); Guard->SetLight(Teal, 0.f); }
	const bool bWon = !bLeft && GloamBoxing::HasWon(Score, bHard) && At >= Plan.Num();
	UGloamHero* Hero = UGloamHomeBelow::HeroWithHouse(this);
	FText Under = bLeft ? LOCTEXT("Left", "You have left the ring. He waits, and then he nods") : GloamBoxing::IsOut(Score) ? LOCTEXT("Out", "Struck once too often. No harm done, except to your opinion of yourself")
		: FText::Format(LOCTEXT("Points", "{0} of the {1} you needed"), Score.Used, Need);
	if (bWon && Hero)
	{
		int32 Purse = 0;
		bool bLens = false;
		Hero->Change([&](FGloamHeroSave& Data) { Purse = GloamHome::WinBout(Data, bHard, bLens); return true; });
		Under = FText::Format(bLens ? LOCTEXT("WonLens", "{0} filings and a lens") : LOCTEXT("Won", "{0} filings"), GloamRules::ShortNumber(Purse));
	}
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Banner(bWon ? LOCTEXT("YouWin", "Yours, on points") : LOCTEXT("BoWins", "Bo wins"), Under); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(bWon ? EGloamCue::BountyDone : EGloamCue::UiBack); Fx->Cue(EGloamCue::Bell, Middle, 1.4f); }
	if (AGloamHomeFigure* Who = Bo.Get()) { Who->Cheer(); }
}

void AGloamBoxingRing::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero || !Mode) { return; }
	if (Step == EStep::Over)
	{
		if ((Clock -= DeltaTime) > 0.f) { return; }
		FGloamHomeHand::Leave(*Mode, Middle);
		for (const TWeakObjectPtr<AGloamErrandThing>& Post : Posts) { FGloamHomeHand::Forget(*Mode, Post.Get()); }
		FGloamHomeHand::Forget(*Mode, Guard.Get());
		if (AGloamHomeFigure* Who = Bo.Get()) { Who->SetMinded(true); Who->SetSolid(true); }
		OnOver.ExecuteIfBound();
		Destroy();
		return;
	}
	if (Step != EStep::Gong)
	{
		// Whoever walks off has made up his mind. Three seconds, because a dodge can carry one over the line.
		const bool bIn = FVector::Dist2D(Hero->GetActorLocation(), Middle) < GloamBoxing::RingWide;
		if (!bIn && Outside <= 0.f) { GloamBoxingRingLocal::Tell(this, LOCTEXT("Back", "Back into the ring, or it is over"), GloamBoxingRingLocal::Coral); }
		Outside = bIn ? 0.f : Outside + DeltaTime;
		if (Outside > GloamBoxingRingLocal::MayStayOut) { End(true); return; }
	}
	if ((Clock -= DeltaTime) > 0.f) { return; }
	if (Step == EStep::Shows) { Land(*Hero); }
	else { Show(*Hero); }
}

#undef LOCTEXT_NAMESPACE
