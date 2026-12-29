#include "GloamBosses.h"

#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamBrain.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamGuard.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace GloamBossesLocal
{
	enum EMeridianMove : int32 { Sweep = 1, Stamp, Weights };
	enum EBloomMove : int32 { VineRows = 1, SporePools, Brood, Inhale };

	constexpr float ArmReach = 1100.f;
	constexpr float ArmHalfWidth = 32.f;
	constexpr float StampRadius = 220.f;
	constexpr float WeightSpeed = 420.f;
	constexpr float WeightSeconds = 1.5f;
	constexpr float EyeEvery = 25.f;
	constexpr float EyeSeconds = 4.f;
	constexpr float SummonEvery = 20.f;

	constexpr float RowHalfWidth = 70.f;
	constexpr float RowGap = 330.f;
	constexpr float PoolRadius = 200.f;
	constexpr float InhaleRadius = 450.f;
	constexpr float InhaleSeconds = 3.f;
	constexpr float InhaleSpeed = 180.f;
	constexpr float ClosedSeconds = 6.f;
	constexpr float StunSeconds = 5.f;
	constexpr float VineHealth = 80.f;

	constexpr float StampFuse = 1.f;
	constexpr float SweepReach = 900.f;         // no sweep begins with the hero further out than this
	constexpr float SweepWarning = 1.2f;        // Overwound does not shorten it
	constexpr float SweepSeconds = 4.f;         // once round
	constexpr float SweepLeast = 3.6f;          // Overwound turns no faster than this
	constexpr float ReturnSeconds = 5.2f;       // the last third: there, the pause, and back; it turns at 360 degrees in this time
	constexpr float ReturnLeast = 4.4f;
	constexpr float SweepPause = 0.9f;          // before it goes back, under every trait
	constexpr float RowWarning = 1.1f;
	constexpr float PoolWarning = 0.95f;
	constexpr float InhaleWarning = 0.6f;

	using namespace GloamFair;
	static_assert(AGloamBoss::EntranceSeconds <= 2.5f, "The design allows two and a half seconds");
	static_assert(StampFuse >= Needs(OutOfCircle(StampRadius)), "Stamp: half a second to see it, then 230 to walk: 0.96");
	static_assert(PoolWarning >= Needs(OutOfCircle(PoolRadius)), "Spore pool: 210 to walk: 0.92, under every trait");
	static_assert(RowWarning / Hurry >= Needs(RowHalfWidth + 8.f), "Vine row: 78 to walk: 0.66; where two cross, 110 on the slant: 0.72");
	static_assert((RowGap - 2.f * RowHalfWidth) > 2.f * HeroRadius + 60.f, "Between two rows there is room to stand");
	static_assert(Leaves(OutOfCircle(InhaleRadius), (InhaleWarning + InhaleSeconds) / Hurry, InhaleSpeed), "Inhale: 460 of 789 against the pull");
	// Whoever is close enough walks ahead of a beam that goes round in Whole seconds: within 500 * Whole / (2 pi). The hero
	// starts in the middle of a gap, 60 degrees from the next of three beams, which is a sixth of Whole on top of the warning.
	constexpr float WalksAlong(float Whole) { return WalkSpeed * Whole / 6.2832f; }
	static_assert(SweepWarning + SweepLeast / 6.f >= Needs(SweepReach - WalksAlong(SweepLeast)), "Sweep, Overwound: 614 to walk, 1.73 of 1.80 s");
	static_assert(SweepWarning + ReturnLeast / 6.f >= Needs(SweepReach - WalksAlong(ReturnLeast)), "Last third, Overwound: 550 to walk, 1.60 of 1.93 s");
	// Going back, the beam that ran ahead comes towards the hero. The worst place is right behind it. It stands for 0.9 s: half
	// a second to see that, then 0.4 s of walking, 200 cm of lead. It comes back for 1.75 s, so it catches nobody within
	// (500 + 200 / 1.75) / 1.43 = 430, and those who walked along with it until then are within 350 (Overwound; else 491 and 414).
	static_assert(WalksAlong(ReturnLeast) * (1.f + (SweepPause - FairReaction) / ((ReturnLeast - SweepPause) * 0.5f)) >= WalksAlong(ReturnLeast) + 60.f, "The way back: 80 to spare");

	const FLinearColor Coral(1.f, 0.25f, 0.2f);

	FVector Way(float Degrees)
	{
		return FVector(FMath::Cos(FMath::DegreesToRadians(Degrees)), FMath::Sin(FMath::DegreesToRadians(Degrees)), 0.f);
	}

	FVector OnFloor(const AActor* Any, const FVector& From, const FVector& To)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(Any);
		FVector Spot = Mode ? Mode->ClampToFloor(From, To) : To;
		Spot.Z = 0.f;
		return Spot;
	}
}

// ---------------------------------------------------------------- Shared

AGloamBoss::AGloamBoss(const FObjectInitializer& Init) : Super(Init) {}

void AGloamBoss::WokeUp()
{
	Super::WokeUp();
	if (bEntered) { return; }
	bEntered = true;
	EntranceLeft = EntranceSeconds;
	DrawFight();
}

void AGloamBoss::Roar()
{
	if (Puppet && !Figure) { Puppet->Play(EGloamPose::Cast, 1.1f); }
	Act(EGloamAct::Shout, 1.3f, 0.4f);
	Say(EGloamVoice::Alert);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::BossRoar, GetActorLocation());
		Fx->Ring(Feet(), GetSimpleCollisionRadius() + 420.f, 0.7f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Dust, Feet() + FVector(0.0, 0.0, 10.0), FVector::UpVector, 40, 340.f, 1.f, 2.f);
	}
	if (AGloamWizard* Hero = GetHeroUp()) { Hero->Shake(0.55f); }
}

void AGloamBoss::TickEntrance(float DeltaTime)
{
	EntranceLeft -= DeltaTime;
	if (!bRoared && EntranceLeft < EntranceSeconds - 0.55f)
	{
		bRoared = true;
		Roar();
	}
	// It asks the keys itself: the button must work even while the hero is busy with something else.
	const APlayerController* Keys = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (Keys && EntranceLeft < EntranceSeconds - 0.15f && (Keys->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)
		|| Keys->WasInputKeyJustPressed(EKeys::E) || Keys->WasInputKeyJustPressed(EKeys::SpaceBar)))
	{
		SkipEntrance();
	}
}

void AGloamBoss::SkipEntrance()
{
	EntranceLeft = 0.f;
	if (!bRoared && IsAwake() && IsUp())
	{
		bRoared = true;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::BossRoar, GetActorLocation()); }
	}
}

void AGloamBoss::HurtShown(const FGloamHit& Hit, float Amount)
{
	Super::HurtShown(Hit, Amount);
	// The first shot may be what woke it. After that, whoever fights does not want to watch.
	if (EntranceLeft > 0.f && EntranceLeft < EntranceSeconds - 0.6f) { SkipEntrance(); }
}

void AGloamBoss::ReplayEntrance()
{
	if (!IsUp()) { return; }
	if (!IsAwake())
	{
		Rouse(true);                            // its first, if it has not had one yet
		if (EntranceLeft > 0.f) { return; }
	}
	if (AGloamBrain* Brain = GetBrain()) { Brain->CutMove(); }
	ClearFuses();
	bEntered = true;
	bRoared = false;
	EntranceLeft = EntranceSeconds;
}

bool AGloamBoss::MayTurn() const
{
	const AGloamBrain* Brain = GetBrain();
	return EntranceLeft <= 0.f && Brain && Brain->GetMind() != EGloamMind::Stagger;
}

void AGloamBoss::ForceStage(int32 Wanted)
{
	SkipEntrance();
	Health = FMath::Min(Health, MaxHealth * (TurnsAt(Wanted) - 0.01f));
}

void AGloamBoss::FillHeight(float Tall)
{
	const USkeletalMesh* Shape = Figure ? Figure->GetSkeletalMeshAsset() : nullptr;
	const float Now = Shape ? static_cast<float>(Shape->GetBounds().BoxExtent.Z) * 2.f * static_cast<float>(Figure->GetRelativeScale3D().Z) : 0.f;
	if (Now > 20.f && FMath::Abs(Now / Tall - 1.f) > 0.08f) { Figure->SetRelativeScale3D(Figure->GetRelativeScale3D() * (Tall / Now)); }
}

UStaticMeshComponent* AGloamBoss::MakeLoose(FName MeshName)
{
	UStaticMeshComponent* Thing = NewObject<UStaticMeshComponent>(this);
	Thing->SetupAttachment(GetRootComponent());
	Thing->SetUsingAbsoluteLocation(true);
	Thing->SetUsingAbsoluteRotation(true);
	Thing->SetUsingAbsoluteScale(true);
	Thing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Thing->SetGenerateOverlapEvents(false);
	Thing->SetCanEverAffectNavigation(false);
	Thing->RegisterComponent();
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Thing, MeshName); }
	return Thing;
}

void AGloamBoss::AwakeTick(float DeltaTime)
{
	Super::AwakeTick(DeltaTime);
	if (EntranceLeft > 0.f)
	{
		TickEntrance(DeltaTime);
		return;
	}

	const int32 Wanted = HealthFraction() <= TurnsAt(2) ? 2 : (HealthFraction() <= TurnsAt(1) ? 1 : 0);
	if (Stage < Wanted && MayTurn())
	{
		// One at a time: a great blow that passes both marks gets the second change right after the first.
		++Stage;
		RoundAt = 0;                            // and a new order of attacks
		if (AGloamBrain* Brain = GetBrain()) { Brain->Stun(Fight.Mood == EGloamBossMood::EarlyRage ? 2.2f : 1.1f); }
		ClearFuses();
		Roar();
		OnStage.Broadcast(this, Stage);
		StageBegan(Stage);
	}

	TickMood(DeltaTime);
	if (!IsUp()) { return; }
	NoteFuses();

	TArray<FGloamFuse> Landed;
	for (int32 i = Fuses.Num() - 1; i >= 0; --i)
	{
		FGloamFuse& Fuse = Fuses[i];
		if (!Fuse.bAnnounced)
		{
			Fuse.Delay -= DeltaTime;
			if (Fuse.Delay > 0.f) { continue; }
			Fuse.bAnnounced = true;
			if (Fuse.Lays != EGloamBossFloor::None)
			{
				PourBegins(Fuse);               // harmless, so it gets no mark that says otherwise
				continue;
			}
			if (Fuse.bAtHero)
			{
				if (const AGloamWizard* Hero = GetHeroUp()) { Fuse.At = FeetOf(Hero); }
			}
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fuse.Warning = Fuse.bLane ? Fx->WarnLine(Fuse.At, Fuse.To, Fuse.Radius * 2.f, Fuse.Fuse) : Fx->WarnCircle(Fuse.At, Fuse.Radius, Fuse.Fuse);
				Fuse.bWarned = true;
				GloamGuard::OwnMark(*this, Fuse.Warning);
				if (!Fuse.bQuiet) { Fx->Cue(EGloamCue::FoeWindup, Fuse.At, 0.85f); }
			}
			continue;
		}
		Fuse.Fuse -= DeltaTime;
		if (Fuse.bWarned)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->SyncWarning(Fuse.Warning, Fuse.Fuse); }
		}
		if (Fuse.Fuse <= 0.f)
		{
			Landed.Add(Fuse);
			Fuses.RemoveAt(i);
		}
	}
	for (const FGloamFuse& Fuse : Landed)
	{
		if (!IsUp()) { return; }
		if (!LandNew(Fuse)) { FuseLanded(Fuse); }
		AfterLanding(Fuse);
	}
}

void AGloamBoss::ClearFuses()
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (const FGloamFuse& Fuse : Fuses)
		{
			if (Fuse.bWarned) { Fx->CancelWarning(Fuse.Warning); }
		}
	}
	Fuses.Reset();
}

void AGloamBoss::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	ClearFuses();
	EndLights();
	HideBalls();
	Super::Fall(Causer);
}

int32 AGloamBoss::CountMinions()
{
	Minions.RemoveAll([](const TWeakObjectPtr<AGloamFoe>& Entry) { return !Entry.IsValid() || !Entry->IsUp(); });
	return Minions.Num();
}

void AGloamBoss::AddMinion(AGloamFoe* Minion)
{
	if (Minion) { Minions.Add(Minion); }
}

// ---------------------------------------------------------------- Old Meridian

AGloamOldMeridian::AGloamOldMeridian(const FObjectInitializer& Init) : Super(Init) { FarLimit = 340.f; }

void AGloamOldMeridian::BuildBody()
{
	Puppet->SetGait(EGloamGait::Walk, 260.f, Row.Speed);
	Puppet->Style.StepHeight = 46.f;
	Puppet->Style.FootWeight = 1.f;
	Puppet->Style.Loose = 0.7f;
	Puppet->Style.LeanShare = 0.6f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 262.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_MeridianCore"));
	const FName Legs[] = { TEXT("Leg1"), TEXT("Leg2"), TEXT("Leg3") };
	const FName Knees[] = { TEXT("Knee1"), TEXT("Knee2"), TEXT("Knee3") };
	for (int32 i = 0; i < 3; ++i)
	{
		// The knees stand out wide, like the legs of a surveyor's stand.
		const float Yaw = 60.f + i * 120.f;
		Puppet->AddJoint(Legs[i], TEXT("Body"), GloamBossesLocal::Way(Yaw) * 62.f + FVector(0.f, 0.f, -58.f), FRotator(54.f, Yaw, 0.f));
		Puppet->AddPart(Legs[i], TEXT("SM_MeridianThigh"));
		Puppet->AddJoint(Knees[i], Legs[i], FVector(0.f, 0.f, -122.f), FRotator(-61.f, 0.f, 0.f));
		Puppet->AddPart(Knees[i], TEXT("SM_MeridianShin"));
	}
	Puppet->AddJoint(TEXT("Eye"), TEXT("Body"), FVector(66.f, 0.f, -6.f));
	Puppet->AddPart(TEXT("Eye"), TEXT("SM_MeridianEye"));
	// The outer joints tilt (this class does that), the Spin joints inside them turn.
	Puppet->AddJoint(TEXT("TiltOuter"), TEXT("Body"), FVector::ZeroVector);
	Puppet->AddJoint(TEXT("Spin1"), TEXT("TiltOuter"), FVector::ZeroVector);
	Puppet->AddPart(TEXT("Spin1"), TEXT("SM_MeridianRingOuter"));
	Puppet->AddJoint(TEXT("TiltInner"), TEXT("Body"), FVector::ZeroVector);
	Puppet->AddJoint(TEXT("Spin2"), TEXT("TiltInner"), FVector::ZeroVector);
	Puppet->AddPart(TEXT("Spin2"), TEXT("SM_MeridianRingInner"));

	const FName Arms[] = { TEXT("BeamA"), TEXT("BeamB"), TEXT("BeamC") };
	for (const FName& Arm : Arms)
	{
		Puppet->AddJoint(Arm, NAME_None, FVector::ZeroVector);
		UStaticMeshComponent* Part = Puppet->AddPart(Arm, TEXT("SM_FxBeam"));
		ArmParts.Add(Part);
		if (!Part) { continue; }
		Part->SetCastShadow(false);
		Part->SetVisibility(false);
		if (Part->GetStaticMesh() && Part->GetMaterial(0))
		{
			UGloamAssets::Paint(Part->CreateDynamicMaterialInstance(0), GloamBossesLocal::Coral, 5.f);
		}
	}
	TickRings(0.f);
}

float AGloamOldMeridian::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const float Amount = Super::FilterHit(Hit, Causer);
	return EyeLeft > 0.f ? Amount * 1.5f : Amount;
}

bool AGloamOldMeridian::PickOwn(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamBossesLocal;
	if (Distance > 1500.f) { return false; }
	TArray<int32> Options;
	Options.Add(Stamp);
	if (bClear && Distance < SweepReach) { Options.Add(Sweep); }
	if (bClear) { Options.Add(Weights); }

	OfferNew(Options, Distance, bClear);
	Out.Id = ChooseMove(Options);
	if (PickNew(Out)) { return true; }
	switch (Out.Id)
	{
	case Sweep:
		Out.Windup = Unhurried(SweepWarning, SweepWarning);
		Out.Strike = GetStage() >= 2 ? Unhurried(ReturnSeconds, ReturnLeast) : Unhurried(SweepSeconds, SweepLeast);
		Out.Recover = 0.9f;
		Out.Cooldown = 1.2f;
		return true;
	case Stamp:
		Out.Windup = 0.4f;
		Out.Strike = GetStage() >= 2 ? 2.6f : 2.f;
		Out.Recover = 0.6f;
		Out.Cooldown = 1.2f;
		Out.TurnRate = 90.f;
		return true;
	case Weights:
		Out.Windup = 0.9f;
		Out.Strike = 0.4f;
		Out.Recover = 1.2f;
		Out.Cooldown = 1.3f;
		Out.TurnRate = 120.f;
		return true;
	default:
		return false;
	}
}

void AGloamOldMeridian::WindupBegan(const FGloamFoeMove& Move)
{
	if (WindupNew(Move)) { return; }
	using namespace GloamBossesLocal;
	const FVector Here = Feet();
	const float ToHero = static_cast<float>(FacingTo(AimPoint).Rotation().Yaw);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.75f); }

	switch (Move.Id)
	{
	case Sweep:
		// The hero starts in the middle of a gap and walks with it.
		ArmCount = GetStage() >= 1 ? 3 : 2;
		bArmsTurned = false;
		ArmWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
		ArmAngle = ToHero + 180.f / ArmCount;
		ArmRest = 0.f;
		for (int32 i = 0; i < ArmCount; ++i)
		{
			const FVector Along = Way(ArmAngle + i * 360.f / ArmCount);
			WarnLine(Here + Along * 90.f, StopAtWall(Here, Along, ArmReach), ArmHalfWidth * 2.f, Move.Windup);
		}
		break;
	case Stamp:
		for (int32 i = 0; i < (GetStage() >= 2 ? 4 : 3); ++i)
		{
			FGloamFuse Fuse;
			Fuse.Delay = i * 0.6f;
			Fuse.Fuse = StampFuse;
			Fuse.Radius = StampRadius;
			Fuse.At = AimPoint;
			Fuse.bAtHero = true;
			Fuses.Add(Fuse);
		}
		break;
	case Weights:
		for (int32 i = 0; i < 6; ++i)
		{
			const FVector Along = Way(ToHero + (i - 2.5f) * 28.f);
			WarnLine(Here + Along * 100.f, StopAtWall(Here, Along, 100.f + WeightSpeed * WeightSeconds), 50.f, Move.Windup);
		}
		break;
	default:
		break;
	}
}

void AGloamOldMeridian::StrikeBegan(const FGloamFoeMove& Move)
{
	if (StrikeNew(Move)) { return; }
	using namespace GloamBossesLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Move.Id == Sweep)
	{
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.7f); }
		ShowArms(true);
		SweepTo(ArmAngle, true);
	}
	else if (Move.Id == Weights)
	{
		Puppet->Play(EGloamPose::Strike, 0.6f);
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.85f); }
		const float ToHero = static_cast<float>(FacingTo(AimPoint).Rotation().Yaw);
		for (int32 i = 0; i < 6; ++i)
		{
			FGloamShotPlan Plan;
			Plan.Direction = Way(ToHero + (i - 2.5f) * 28.f);
			Plan.From = Feet() + Plan.Direction * 100.f;
			Plan.Speed = WeightSpeed;
			Plan.Radius = 24.f;
			Plan.Seconds = 6.f;
			Plan.ReturnAfter = WeightSeconds;
			Plan.MeshName = TEXT("SM_FxOrreryBall");
			Plan.Hit = MakeHit(0.7f, EGloamElement::Force, 160.f);
			AGloamFoeShot::Throw(this, Plan);
		}
	}
}

void AGloamOldMeridian::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	if (StrikeTickNew(Move, Elapsed, DeltaTime)) { return; }
	if (Move.Id != GloamBossesLocal::Sweep) { return; }
	ArmRest -= DeltaTime;
	// Small steps, so a slow frame cannot carry a beam past the hero.
	float Turn = 360.f / FMath::Max(Move.Strike, 0.1f) * DeltaTime;
	if (GetStage() >= 2)
	{
		// The last third: it goes half way round, stands still for a moment, and comes back.
		using namespace GloamBossesLocal;
		const float Whole = FMath::Max(Move.Strike, 1.f);
		const float Half = (Whole - SweepPause) * 0.5f;
		Turn = 360.f / Whole * DeltaTime;
		if (Elapsed > Half && Elapsed < Half + SweepPause) { Turn = 0.f; }
		if (Elapsed > Half && !bArmsTurned)
		{
			bArmsTurned = true;
			ArmWay = -ArmWay;
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Cue(EGloamCue::HazardWarn, GetActorLocation(), 0.8f);
				Fx->Ring(Feet(), 300.f, SweepPause, EGloamElement::Ember);
			}
		}
	}
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(Turn / 2.5f), 1, 16);
	for (int32 i = 1; i <= Steps; ++i)
	{
		ArmAngle += ArmWay * Turn / Steps;
		SweepTo(ArmAngle, i == Steps);
	}
}

void AGloamOldMeridian::SweepTo(float Angle, bool bDraw)
{
	using namespace GloamBossesLocal;
	const FVector Here = Feet();
	const AGloamWizard* Hero = GetHeroUp();
	for (int32 i = 0; i < ArmCount; ++i)
	{
		const FVector Along = Way(Angle + i * 360.f / ArmCount);
		if (Hero && ArmRest <= 0.f)
		{
			const FVector To = FeetOf(Hero) - Here;
			const float Out = static_cast<float>(To | Along);
			const float Aside = static_cast<float>(FMath::Abs(To.X * Along.Y - To.Y * Along.X));
			if (Out > 0.f && Out < ArmReach && Aside < ArmHalfWidth + 14.f && SeesPoint(FeetOf(Hero)))
			{
				ArmRest = 0.8f;
				StrikeHero(MakeHit(1.f, EGloamElement::Ember));
			}
		}
		if (!bDraw || !ArmParts.IsValidIndex(i) || !ArmParts[i]) { continue; }
		USceneComponent* Joint = ArmParts[i]->GetAttachParent();
		if (!Joint) { continue; }
		const FVector End = StopAtWall(Here, Along, ArmReach);
		const float Length = FMath::Max(static_cast<float>(FVector::Dist2D(Here, End)), 50.f);
		Joint->SetWorldTransform(FTransform(Along.ToOrientationQuat(), Here + Along * (Length * 0.5f) + FVector(0.f, 0.f, 62.f),
			FVector(Length / 100.f, ArmHalfWidth / 50.f, 0.35f)));
	}
}

void AGloamOldMeridian::ShowArms(bool bShow)
{
	for (int32 i = 0; i < ArmParts.Num(); ++i)
	{
		if (ArmParts[i]) { ArmParts[i]->SetVisibility(bShow && i < ArmCount); }
	}
}

void AGloamOldMeridian::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	EndNew(Move, bCut);
	ShowArms(false);
	if (bCut) { ClearFuses(); }
}

void AGloamOldMeridian::FuseLanded(const FGloamFuse& Fuse)
{
	Puppet->Play(EGloamPose::Strike, 0.45f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Fuse.At, Fuse.Radius, 0.3f, EGloamElement::Force);
		Fx->Sparks(Fuse.At, FVector::UpVector, 10, EGloamElement::Ember);
		Fx->Motes(EGloamMote::Dust, Fuse.At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 24, 320.f, 0.95f, 1.8f);
		Fx->Scar(Fuse.At, Fuse.Radius * 0.6f, EGloamElement::Force);
		Fx->Cue(EGloamCue::FoeStrike, Fuse.At, 0.8f);
	}
	StrikeCircle(Fuse.At, Fuse.Radius, MakeHit(Fuse.Share, EGloamElement::Force, 350.f), false);
}

void AGloamOldMeridian::AwakeTick(float DeltaTime)
{
	Super::AwakeTick(DeltaTime);
	if (!IsUp()) { return; }
	TickEye(DeltaTime);
	TickRings(DeltaTime);
	if (GetStage() >= 1 && !IsEntering()) { TickSummons(DeltaTime); }
}

void AGloamOldMeridian::TickEye(float DeltaTime)
{
	if (EyeLeft > 0.f)
	{
		EyeLeft -= DeltaTime;
		if (EyeLeft <= 0.f) { EyeClock = GloamBossesLocal::EyeEvery; }
	}
	else
	{
		EyeClock -= DeltaTime;
		if (EyeClock <= 0.f)
		{
			EyeLeft = GloamBossesLocal::EyeSeconds;
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Cue(EGloamCue::Bell, GetActorLocation(), 0.8f);
				Fx->Burst(GetActorLocation() + FVector(0.f, 0.f, 60.f), 200.f, EGloamElement::Ember, 0.8f);
			}
		}
	}
	const float Goal = EyeLeft > 0.f ? 1.75f + 0.12f * FMath::Sin(EyeLeft * 9.f) : 0.7f;
	EyeSize = FMath::FInterpTo(EyeSize, Goal, DeltaTime, 7.f);
	if (USceneComponent* Eye = Puppet->FindJoint(TEXT("Eye"))) { Eye->SetRelativeScale3D(FVector(EyeSize)); }
}

void AGloamOldMeridian::TickRings(float DeltaTime)
{
	Tilt = FMath::FInterpTo(Tilt, GetStage() * 0.5f, DeltaTime, 1.2f);
	if (USceneComponent* Outer = Puppet->FindJoint(TEXT("TiltOuter")))
	{
		Outer->SetRelativeRotation(FRotator(6.f + 24.f * Tilt, 0.f, 26.f * Tilt));
	}
	if (USceneComponent* Inner = Puppet->FindJoint(TEXT("TiltInner")))
	{
		Inner->SetRelativeRotation(FRotator(-10.f - 40.f * Tilt, 0.f, 14.f + 30.f * Tilt));
	}
}

void AGloamOldMeridian::TickSummons(float DeltaTime)
{
	SummonLeft -= DeltaTime;
	if (SummonLeft > 0.f) { return; }
	SummonLeft = GloamBossesLocal::SummonEvery;
	if (CountMinions() > 8) { return; }
	const float Turn = Dice.FRandRange(0.f, 90.f);
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector At = Feet() + GloamBossesLocal::Way(Turn + i * 90.f) * 330.f;
		AddMinion(Summon(EGloamFoeKind::Siltling, At));
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(Feet(), 330.f, 0.5f, EGloamElement::Force); }
}

// ---------------------------------------------------------------- The Underbloom

AGloamUnderbloom::AGloamUnderbloom(const FObjectInitializer& Init) : Super(Init) { FarLimit = 5000.f; }

void AGloamUnderbloom::BuildBody()
{
	Puppet->SetGait(EGloamGait::Rooted, 100.f, 100.f);
	Puppet->Style.Breath = 2.f;
	Puppet->Style.Loose = 0.1f;
	Puppet->AddJoint(TEXT("Root"), NAME_None, FVector::ZeroVector);
	Puppet->AddPart(TEXT("Root"), TEXT("SM_BloomRoot"));
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 70.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_BloomStalk"));
	Puppet->AddJoint(TEXT("Heart"), TEXT("Body"), FVector(58.f, 0.f, 150.f));
	Puppet->AddPart(TEXT("Heart"), TEXT("SM_BloomHeart"));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(0.f, 0.f, 235.f));
	// The crown gets its own joint, so this class can fold it while the puppet sways the head.
	Puppet->AddJoint(TEXT("Crown"), TEXT("Head"), FVector::ZeroVector);
	Puppet->AddPart(TEXT("Crown"), TEXT("SM_BloomCrown"));
}

float AGloamUnderbloom::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const float Amount = Super::FilterHit(Hit, Causer);
	return bClosed ? Amount * 0.2f : Amount;
}

bool AGloamUnderbloom::PickOwn(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamBossesLocal;
	if (Distance > 3200.f) { return false; }
	TArray<int32> Options;
	Options.Add(VineRows);
	Options.Add(SporePools);
	if (CountMinions() < 3) { Options.Add(Brood); }
	if (GetStage() >= 1 && bClear && Distance < 1600.f) { Options.Add(Inhale); }

	OfferNew(Options, Distance, bClear);
	Out.Id = ChooseMove(Options);
	if (PickNew(Out)) { return true; }
	switch (Out.Id)
	{
	case VineRows:
		Out.Windup = RowWarning;
		Out.Strike = 0.5f;
		Out.Recover = 0.8f;
		Out.Cooldown = 1.1f;
		return true;
	case SporePools:
		Out.Windup = Unhurried(PoolWarning, Needs(OutOfCircle(PoolRadius)));
		Out.Strike = 0.3f;
		Out.Recover = 0.6f;
		Out.Cooldown = 1.3f;
		return true;
	case Brood:
		Out.Windup = 0.8f;
		Out.Strike = 0.3f;
		Out.Recover = 0.6f;
		Out.Cooldown = 1.6f;
		return true;
	case Inhale:
		Out.Windup = InhaleWarning;
		Out.Strike = InhaleSeconds;
		Out.Recover = 1.2f;
		Out.Cooldown = 1.4f;
		return true;
	default:
		return false;
	}
}

void AGloamUnderbloom::PlanRows()
{
	Rows.Reset();
	const FVector Along = GloamBossesLocal::Way(Dice.FRandRange(0.f, 180.f));
	AddRows(Along);
	// In the last third a second set crosses the first. Between them the floor stays free in squares.
	if (GetStage() >= 2) { AddRows(FVector(-Along.Y, Along.X, 0.0)); }
}

void AGloamUnderbloom::AddRows(const FVector& Along)
{
	using namespace GloamBossesLocal;
	const FVector Side(-Along.Y, Along.X, 0.f);
	for (int32 i = -1; i <= 1; ++i)
	{
		const FVector Middle = OnFloor(this, AimPoint, AimPoint + Side * (i * RowGap));
		if (i != 0 && FVector::DistSquared2D(Middle, AimPoint) < FMath::Square(RowGap * 0.6f)) { continue; }   // no room beside the wall
		FRow Line;
		Line.From = OnFloor(this, Middle, Middle - Along * 4400.f);
		Line.To = OnFloor(this, Middle, Middle + Along * 4400.f);
		Rows.Add(Line);
	}
}

void AGloamUnderbloom::WindupBegan(const FGloamFoeMove& Move)
{
	if (WindupNew(Move)) { return; }
	using namespace GloamBossesLocal;
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.7f); }

	switch (Move.Id)
	{
	case VineRows:
		PlanRows();
		for (const FRow& Line : Rows) { WarnLine(Line.From, Line.To, RowHalfWidth * 2.f, Move.Windup); }
		break;
	case SporePools:
	{
		const float Turn = Dice.FRandRange(0.f, 360.f);
		for (int32 i = 0; i < 4; ++i)
		{
			FGloamFuse Fuse;
			Fuse.Fuse = Move.Windup;
			Fuse.Radius = PoolRadius;
			Fuse.Share = 0.35f;
			Fuse.PatchSeconds = 6.f;
			// One under the hero, three around it with a way out between them.
			Fuse.At = i == 0 ? AimPoint : OnFloor(this, AimPoint, AimPoint + Way(Turn + i * 120.f) * Dice.FRandRange(420.f, 620.f));
			Fuses.Add(Fuse);
		}
		break;
	}
	case Inhale:
		WarnCircle(Feet(), InhaleRadius, Move.Windup + Move.Strike);
		break;
	default:
		break;
	}
}

void AGloamUnderbloom::StrikeBegan(const FGloamFoeMove& Move)
{
	if (StrikeNew(Move)) { return; }
	using namespace GloamBossesLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	switch (Move.Id)
	{
	case VineRows:
		Puppet->Play(EGloamPose::Strike, Move.Strike);
		for (const FRow& Line : Rows)
		{
			if (Fx)
			{
				const FVector Up(0.f, 0.f, 40.f);
				Fx->Beam(Line.From + Up, Line.To + Up, RowHalfWidth * 1.6f, 0.35f, EGloamElement::Brine);
				const FVector Step = (Line.To - Line.From) / 6.f;
				for (int32 i = 1; i < 6; ++i) { Fx->Sparks(Line.From + Step * i, FVector::UpVector, 3, EGloamElement::Brine); }
			}
		}
		if (const AGloamWizard* Hero = GetHeroUp())
		{
			// The rows come up through the floor, so nothing shelters from them, and only one can strike.
			for (const FRow& Line : Rows)
			{
				const FVector Nearest = FMath::ClosestPointOnSegment(FeetOf(Hero), Line.From, Line.To);
				if (FVector::Dist2D(Nearest, FeetOf(Hero)) > RowHalfWidth + 8.f) { continue; }
				FGloamHit Hit = MakeHit(1.f, EGloamElement::Force, 200.f);
				Hit.Origin = Nearest;
				StrikeHero(Hit);
				break;
			}
		}
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, AimPoint, 0.75f); }
		break;
	case Brood:
	{
		Puppet->Play(EGloamPose::Strike, 0.5f);
		const float Turn = Dice.FRandRange(0.f, 120.f);
		for (int32 i = 0; i < 3; ++i)
		{
			AddMinion(Summon(EGloamFoeKind::Swellcap, Feet() + Way(Turn + i * 120.f) * 430.f));
		}
		if (Fx) { Fx->Ring(Feet(), 430.f, 0.5f, EGloamElement::Brine); }
		break;
	}
	default:
		break;
	}
}

void AGloamUnderbloom::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	if (StrikeTickNew(Move, Elapsed, DeltaTime)) { return; }
	if (Move.Id != GloamBossesLocal::Inhale) { return; }
	AGloamWizard* Hero = GetHeroUp();
	if (!Hero) { return; }
	const FVector In = Feet() - FeetOf(Hero);
	if (In.Size2D() > GetSimpleCollisionRadius() + Hero->GetSimpleCollisionRadius() + 20.f)
	{
		Glide(Hero, In.GetSafeNormal2D() * GloamBossesLocal::InhaleSpeed * FMath::Min(DeltaTime, 0.1f), true);
	}
	if (FMath::Fmod(Elapsed, 0.3f) < DeltaTime)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Sparks(FeetOf(Hero) + FVector(0.f, 0.f, 30.f), In.GetSafeNormal2D(), 4, EGloamElement::Brine);
		}
	}
}

void AGloamUnderbloom::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	EndNew(Move, bCut);
	if (bCut)
	{
		ClearFuses();
		return;
	}
	if (Move.Id != GloamBossesLocal::Inhale) { return; }
	Puppet->Play(EGloamPose::Strike, 0.6f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(Feet() + FVector(0.f, 0.f, 80.f), GloamBossesLocal::InhaleRadius, EGloamElement::Brine, 1.5f);
		Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.6f);
	}
	StrikeCircle(Feet(), GloamBossesLocal::InhaleRadius, MakeHit(1.8f, EGloamElement::Brine, 700.f), false);
}

void AGloamUnderbloom::FuseLanded(const FGloamFuse& Fuse)
{
	AGloamFoePatch::Lay(this, Fuse.At, Fuse.Radius, Fuse.PatchSeconds, MakeHit(Fuse.Share, EGloamElement::Brine));
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Sparks(Fuse.At, FVector::UpVector, 6, EGloamElement::Brine); }
}

void AGloamUnderbloom::AwakeTick(float DeltaTime)
{
	Super::AwakeTick(DeltaTime);
	if (!IsUp()) { return; }

	if (bClosed)
	{
		ClosedLeft -= DeltaTime;
		if (bVinesGrew && VinesUp() == 0) { OpenUp(true); }
		else if (ClosedLeft <= 0.f) { OpenUp(false); }
	}

	const float Before = Fold;
	Fold = FMath::FInterpConstantTo(Fold, bClosed ? 1.f : 0.f, DeltaTime, 2.f);
	if (Fold != Before)
	{
		if (USceneComponent* Crown = Puppet->FindJoint(TEXT("Crown")))
		{
			Crown->SetRelativeScale3D(FVector(1.f - 0.5f * Fold, 1.f - 0.5f * Fold, 1.f + 0.5f * Fold));
		}
		if (USceneComponent* Heart = Puppet->FindJoint(TEXT("Heart")))
		{
			Heart->SetRelativeScale3D(FVector(1.f - 0.7f * Fold));
		}
	}
}

void AGloamUnderbloom::CloseUp()
{
	bClosed = true;
	ClosedLeft = GloamBossesLocal::ClosedSeconds;
	if (AGloamBrain* Brain = GetBrain()) { Brain->CutMove(); }
	ClearFuses();

	Vines.Reset();
	SummonClass = AGloamBloomVine::StaticClass();
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector At = Feet() + GloamBossesLocal::Way(45.f + i * 90.f) * 520.f;
		if (AGloamFoe* Vine = Summon(EGloamFoeKind::Siltling, At)) { Vines.Add(Vine); }
	}
	SummonClass = nullptr;
	bVinesGrew = Vines.Num() > 0;

	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.6f);
		Fx->Ring(Feet(), 520.f, 0.6f, EGloamElement::Brine);
	}
}

void AGloamUnderbloom::OpenUp(bool bBeaten)
{
	bClosed = false;
	bVinesGrew = false;
	WitherVines();
	if (!bBeaten) { return; }
	Stagger(GloamBossesLocal::StunSeconds, true);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::Bell, GetActorLocation(), 0.7f);
		Fx->Burst(GetActorLocation(), 300.f, EGloamElement::Brine, 1.f);
	}
}

int32 AGloamUnderbloom::VinesUp() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Vine : Vines)
	{
		if (Vine.IsValid() && Vine->IsUp()) { ++Count; }
	}
	return Count;
}

void AGloamUnderbloom::WitherVines()
{
	const TArray<TWeakObjectPtr<AGloamFoe>> Standing = Vines;
	Vines.Reset();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Standing)
	{
		AGloamBloomVine* Vine = Cast<AGloamBloomVine>(Entry.Get());
		if (Vine && Vine->IsUp()) { Vine->Wither(); }
	}
}

void AGloamUnderbloom::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	bClosed = false;
	WitherVines();
	Super::Fall(Causer);
}

// ---------------------------------------------------------------- Vine

AGloamBloomVine::AGloamBloomVine(const FObjectInitializer& Init) : Super(Init) {}

void AGloamBloomVine::Setup(const FGloamFoeSpawn& InSpawn)
{
	Super::Setup(InSpawn);
	// There is no foe kind for a vine, so the row it was spawned with is replaced here.
	Row.Speed = 0.f;
	Row.CapsuleRadius = 34.f;
	Row.CapsuleHalfHeight = 130.f;
	GetCapsuleComponent()->SetCapsuleSize(Row.CapsuleRadius, Row.CapsuleHalfHeight);
	SetMaxHealth(GloamBossesLocal::VineHealth * GloamRules::FoeHealthScale(InSpawn.Floor) * InSpawn.HealthScale, true);
	FoeName = NSLOCTEXT("Gloam", "BloomVine", "Bloom Vine");
}

void AGloamBloomVine::BuildBody()
{
	Puppet->SetGait(EGloamGait::Rooted, 100.f, 100.f);
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector::ZeroVector);
	Puppet->AddPart(TEXT("Body"), TEXT("SM_BloomVine"));
	if (USceneComponent* Trunk = Puppet->FindJoint(TEXT("Body"))) { Trunk->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.05f)); }
}

void AGloamBloomVine::AwakeTick(float DeltaTime)
{
	if (Growth >= 1.f) { return; }
	Growth = FMath::Min(Growth + DeltaTime * 2.5f, 1.f);
	if (USceneComponent* Trunk = Puppet->FindJoint(TEXT("Body")))
	{
		Trunk->SetRelativeScale3D(FVector(0.6f + 0.4f * Growth, 0.6f + 0.4f * Growth, FMath::Max(Growth, 0.05f)));
	}
}
