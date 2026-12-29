#include "GloamGreatBosses.h"

#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamBrain.h"
#include "GloamStrikeTravel.h"
#include "GloamWarningClock.h"
#include "GloamNacreLane.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Hero/GloamGuard.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace GloamGreatBossesLocal
{
	enum ELampMove : int32 { Swing = 1, Triangle, Hammer };
	enum ENacreMove : int32 { Charge = 1, Pearls, Claws, Undertow };

	// The Lampwright
	constexpr float GiantTall = 365.f;
	constexpr float SwingNear = 230.f;          // inside this he cannot reach: the chain passes overhead
	constexpr float SwingFar = 620.f;
	constexpr float SwingMiddle = 425.f;
	constexpr float HammerRadius = 215.f;
	constexpr float HammerReach = 700.f;
	constexpr float ChainLength = 150.f;        // while it hangs
	constexpr int32 LinkCount = 14;
	constexpr float PostSpread = 430.f;
	constexpr float PostWarm = 1.3f;
	constexpr float PostBurns = 4.5f;
	constexpr float BeamHalfWidth = 26.f;
	constexpr float DarkEvery = 22.f;
	constexpr float DarkSeconds = 6.f;
	constexpr float LampCandela = 60.f;
	const FLinearColor LampColour(1.f, 0.66f, 0.3f);

	// Mother Nacre
	constexpr float ChargeSpeed = 1050.f;
	constexpr float ChargeLeg = 1500.f;
	constexpr float ClawRadius = 200.f;
	constexpr float PearlRadius = 170.f;
	constexpr float PullRadius = 470.f;
	constexpr float PullSeconds = 2.7f;
	constexpr float PullSpeed = 185.f;
	constexpr float HideSeconds = 14.f;
	constexpr float HideHurt = 0.2f;
	constexpr float BeatenSeconds = 5.f;
	constexpr float FastCharge = 1.2f;          // in the last third

	constexpr float SwingWarning = 1.2f;
	constexpr float HammerWarning = 1.f;
	constexpr float SecondHammer = 0.95f;
	constexpr float ChargeWarning = 1.25f;
	constexpr float ClawWarning = 0.95f;
	constexpr float PearlFuse = 0.88f;
	constexpr float PullWarning = 0.7f;

	using namespace GloamFair;
	// The ring of the swing is safe inside 252 and outside 598: from its middle 173 either way, and the lamp needs
	// another half second to come round to where the hero stood.
	static_assert(SwingWarning / Hurry >= Needs(SwingFar - SwingMiddle - CircleEdge), "Swing, Overwound: 173 to walk, 0.85 of 0.89 s");
	static_assert(HammerWarning >= Needs(OutOfCircle(HammerRadius)), "Hammer: half a second to see it, then 225 to walk: 0.95, under every trait");
	static_assert(Leaves(OutOfCircle(HammerRadius), SecondHammer), "Second hammer: 225 of 375");
	static_assert(Leaves(BeamHalfWidth + 12.f, PostWarm), "Beams between the posts: 38 of 550");
	// Her body is 340 wide on the way; the first leg starts at the end of the wind-up.
	static_assert(ChargeWarning / Hurry >= Needs(OutOfRush(170.f, GloamNacreLane::ContactGap)), "Charge: 210 to walk: 0.92 of 0.93");
	static_assert(ClawWarning >= Needs(OutOfCircle(ClawRadius)), "Claws: 210 to walk: 0.92, under every trait; 165 forwards or back where the two marks meet");
	static_assert(PearlFuse >= Needs(OutOfCircle(PearlRadius)), "Pearls: 180 to walk: 0.86");
	static_assert(Leaves(OutOfCircle(PullRadius), (PullWarning + PullSeconds) / Hurry, PullSpeed), "Undertow: 480 of 730 against the pull");

	FVector Way(float Degrees)
	{
		return FVector(FMath::Cos(FMath::DegreesToRadians(Degrees)), FMath::Sin(FMath::DegreesToRadians(Degrees)), 0.f);
	}
}

// ---------------------------------------------------------------- The Lampwright

AGloamLampwright::AGloamLampwright(const FObjectInitializer& Init) : Super(Init) { FarLimit = 430.f; }

void AGloamLampwright::BuildBody()
{
	using namespace GloamGreatBossesLocal;
	if (TryDress(TEXT("SK_Lampwright"), EGloamStance::Lurch))
	{
		FillHeight(GiantTall);                  // whatever size the mesh was made in
	}
	else
	{
		const FVector Big(2.2f);
		Puppet->SetGait(EGloamGait::Walk, 290.f, Row.Speed);
		Puppet->Style.StepHeight = 34.f;
		Puppet->Style.FootWeight = 1.f;
		Puppet->Style.Breath = 2.6f;
		Puppet->Style.Loose = 0.4f;
		Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 150.f));
		Puppet->AddPart(TEXT("Body"), TEXT("SM_LampwrightBody"));
		Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(26.f, 0.f, 142.f));
		Puppet->AddPart(TEXT("Head"), TEXT("SM_LampwrightHead"));
		for (const float Right : { -1.f, 1.f })
		{
			const bool bLeft = Right < 0.f;
			const FName Leg = bLeft ? TEXT("LegL") : TEXT("LegR");
			const FName Knee = bLeft ? TEXT("KneeL") : TEXT("KneeR");
			const FName Hand = bLeft ? TEXT("ArmL") : TEXT("ArmR");
			Puppet->AddJoint(Leg, TEXT("Body"), FVector(0.f, 40.f * Right, 36.f), FRotator(11.f, 0.f, 0.f));
			Puppet->AddPiece(Leg, TEXT("SM_UsherThigh"), FTransform(FQuat::Identity, FVector::ZeroVector, Big), bLeft);
			Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, -94.f), FRotator(-20.f, 0.f, 0.f));
			Puppet->AddPiece(Knee, TEXT("SM_UsherShin"), FTransform(FQuat::Identity, FVector::ZeroVector, Big), bLeft);
			Puppet->AddJoint(Hand, TEXT("Body"), FVector(6.f, 84.f * Right, 132.f), FRotator(16.f, 0.f, 0.f));
			Puppet->AddPiece(Hand, TEXT("SM_UsherArm"), FTransform(FQuat::Identity, FVector::ZeroVector, FVector(2.1f)), bLeft);
		}
	}

	Lamp = MakeLoose(TEXT("SM_LampwrightLamp"));
	for (int32 i = 0; i < LinkCount; ++i)
	{
		UStaticMeshComponent* Link = MakeLoose(TEXT("SM_LampwrightLink"));
		Link->SetCastShadow(false);
		Links.Add(Link);
	}
	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* Post = MakeLoose(TEXT("SM_LampwrightPost"));
		Post->SetVisibility(false);
		Posts.Add(Post);
	}
	auto MakeLight = [this](USceneComponent* Holder, float Candela, float Reach)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetupAttachment(Holder);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(Candela);
		Light->SetLightColor(LampColour, false);
		Light->SetAttenuationRadius(Reach);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		return Light;
	};
	LampLight = MakeLight(Lamp, LampCandela, 1100.f);
	LampLight->SetRelativeLocation(FVector(0.0, 0.0, -60.0));
	for (UStaticMeshComponent* Post : Posts)
	{
		UPointLightComponent* Light = MakeLight(Post, 14.f, 500.f);
		Light->SetRelativeLocation(FVector(0.0, 0.0, 150.0));
		Light->SetVisibility(false);
		PostLights.Add(Light);
	}
	LampAt = HandAt() - FVector(0.0, 0.0, ChainLength);
	DrawChain();
}

FVector AGloamLampwright::HandAt() const
{
	if (Figure)
	{
		if (const USceneComponent* Palm = Figure->HandPoint(true)) { return Palm->GetComponentLocation(); }
	}
	const USceneComponent* Arm = Puppet ? Puppet->FindJoint(TEXT("ArmR")) : nullptr;
	if (Arm) { return Arm->GetComponentTransform().TransformPosition(FVector(0.0, 0.0, -160.0)); }
	return GetActorLocation() + GetActorForwardVector() * 60.0 + FVector(0.0, 0.0, 60.0);
}

// The lamp is a weight on a line: it hangs, swings when he walks, and flies when he throws it.
void AGloamLampwright::TickLamp(float DeltaTime)
{
	using namespace GloamGreatBossesLocal;
	const FVector Hand = HandAt();
	const float Step = FMath::Min(DeltaTime, 0.05f);
	if (bLampLed)
	{
		const FVector Before = LampAt;
		LampAt = FMath::VInterpTo(LampAt, LampGoal, Step, 22.f);
		LampSpeed = Step > 0.f ? (LampAt - Before) / Step : FVector::ZeroVector;
	}
	else
	{
		LampSpeed.Z -= 980.0 * Step;
		LampSpeed *= FMath::Max(1.f - 1.1f * Step, 0.f);
		FVector Next = LampAt + LampSpeed * Step;
		const FVector Line = Next - Hand;
		const double Long = Line.Size();
		if (Long > ChainLength)
		{
			// Hauled in quickly when far, held firmly when near.
			const double Wanted = FMath::Max<double>(ChainLength, Long - 900.0 * Step);
			Next = Hand + Line / Long * Wanted;
		}
		Next.Z = FMath::Max(Next.Z, 124.0);         // the lamp is 120 high and hangs by its top
		LampSpeed = Step > 0.f ? ((Next - LampAt) / Step).GetClampedToMaxSize(1500.0) : FVector::ZeroVector;
		LampAt = Next;
	}
	DrawChain();
	if (LampLight)
	{
		const float Flicker = 1.f + 0.06f * FMath::Sin(GetWorld()->GetTimeSeconds() * 11.f) + 0.04f * FMath::Sin(GetWorld()->GetTimeSeconds() * 27.f);
		LampLight->SetIntensity(LampCandela * Flicker * (DarkLeft > 0.f ? 1.5f : 1.f));
	}
}

void AGloamLampwright::DrawChain()
{
	using namespace GloamGreatBossesLocal;
	const FVector Hand = HandAt();
	const FVector Line = LampAt - Hand;
	const double Long = Line.Size();
	const FVector Down = Line.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
	// Links and lamp hang by their top: local -Z runs down the chain.
	const FQuat Along = FQuat::FindBetweenNormals(FVector::DownVector, Down);
	if (Lamp) { Lamp->SetWorldLocationAndRotation(LampAt, FQuat::Slerp(FQuat::Identity, Along, bLampLed ? 0.85 : 0.6)); }
	const double Sag = Long > 260.0 ? FMath::Min(Long * 0.05, 26.0) : 0.0;
	const double Stretch = FMath::Clamp(Long / LinkCount / 28.0, 0.35, 2.2);
	for (int32 i = 0; i < Links.Num(); ++i)
	{
		if (!Links[i]) { continue; }
		const double T = static_cast<double>(i) / Links.Num();
		const FVector At = Hand + Line * T - FVector(0.0, 0.0, FMath::Sin(T * UE_DOUBLE_PI) * Sag);
		const FQuat Turn = Along * FQuat(FVector::UpVector, (i % 2) * UE_DOUBLE_HALF_PI);
		Links[i]->SetWorldTransform(FTransform(Turn, At, FVector(1.0, 1.0, Stretch)));
	}
}

bool AGloamLampwright::PickOwn(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamGreatBossesLocal;
	if (Distance > 1500.f) { return false; }
	TArray<int32> Options;
	if (Distance < SwingFar + 60.f) { Options.Add(Swing); }
	if (bClear && Distance < HammerReach) { Options.Add(Hammer); }
	if (PostRise <= 0.f && PostLeft <= 0.f) { Options.Add(Triangle); }

	OfferNew(Options, Distance, bClear);
	Out.Id = ChooseMove(Options);
	if (PickNew(Out)) { return true; }
	switch (Out.Id)
	{
	case Swing:
		SwingTurns = GetStage() >= 2 ? 2 : 1;
		Out.Windup = SwingWarning;
		Out.Strike = 1.25f * SwingTurns;
		Out.Recover = 0.9f;
		Out.Cooldown = 1.1f;
		return true;
	case Triangle:
		Out.Windup = 0.8f;
		Out.Strike = 0.3f;
		Out.Recover = 0.5f;
		Out.Cooldown = 0.8f;
		return true;
	case Hammer:
		Out.Windup = Unhurried(HammerWarning, Needs(OutOfCircle(HammerRadius)));
		Out.Strike = GetStage() >= 2 ? 1.2f : 0.3f;
		Out.Recover = 1.f;
		Out.Cooldown = 1.f;
		Out.TurnRate = 120.f;
		return true;
	default:
		return false;
	}
}

void AGloamLampwright::WindupBegan(const FGloamFoeMove& Move)
{
	if (WindupNew(Move))
	{
		// The lamp goes up behind him before it flies.
		LampGoal = Feet() - FacingTo(AimPoint) * 170.f + FVector(0.0, 0.0, Move.Id == GloamBossMove::SparkWheel ? 260.0 : 430.0);
		bLampLed = true;
		return;
	}
	using namespace GloamGreatBossesLocal;
	const FVector Here = Feet();
	const float ToHero = static_cast<float>(FacingTo(AimPoint).Rotation().Yaw);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.65f); }
	switch (Move.Id)
	{
	case Swing:
		Perform(EGloamAct::Spin, Move, Move.Strike);
		SwingWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
		SwingAngle = ToHero - SwingWay * 150.f;         // the hero has a moment before it comes round
		SwingRest = 0.f;
		// A ring of marks with a hole in the middle: stand close to him or far away.
		for (int32 i = 0; i < 9; ++i) { WarnCircle(Here + Way(ToHero + i * 40.f) * SwingMiddle, SwingFar - SwingMiddle, Move.Windup); }
		LampGoal = Here + Way(SwingAngle) * 300.f + FVector(0.0, 0.0, 200.0);
		bLampLed = true;
		break;
	case Triangle:
		Perform(EGloamAct::Slam, Move, 0.6f);
		break;
	case Hammer:
		Perform(EGloamAct::HeavySwing, Move, 0.7f);
		AimPoint = Here + FacingTo(AimPoint) * FMath::Clamp(static_cast<float>(FVector::Dist2D(Here, AimPoint)), 190.f, HammerReach);
		WarnCircle(AimPoint, HammerRadius, Move.Windup);
		LampGoal = Here - FacingTo(AimPoint) * 170.f + FVector(0.0, 0.0, 470.0);      // up and behind him
		bLampLed = true;
		break;
	default:
		break;
	}
}

void AGloamLampwright::StrikeBegan(const FGloamFoeMove& Move)
{
	if (StrikeNew(Move)) { return; }
	using namespace GloamGreatBossesLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Puppet) { Puppet->Play(EGloamPose::Strike, FMath::Min(Move.Strike, 0.8f) + 0.2f); }
	switch (Move.Id)
	{
	case Swing:
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.6f); }
		// Marked for as long as the lamp goes round. In the last third it comes twice, and nobody should walk back in too early.
		for (int32 i = 0; i < 9; ++i) { WarnCircle(Feet() + Way(SwingAngle + i * 40.f) * SwingMiddle, SwingFar - SwingMiddle, Move.Strike); }
		break;
	case Triangle:
		PlantPosts();
		break;
	case Hammer:
		HammerDown(AimPoint, 1.15f);
		if (GetStage() >= 2)
		{
			// The last third: it goes straight up again and comes down where the hero is then.
			FGloamFuse Again;
			Again.Delay = 0.15f;
			Again.Fuse = SecondHammer;
			Again.Radius = HammerRadius;
			Again.Share = 1.f;
			Again.At = AimPoint;
			Again.bAtHero = true;
			Fuses.Add(Again);
		}
		break;
	default:
		break;
	}
}

void AGloamLampwright::HammerDown(const FVector& At, float Share)
{
	using namespace GloamGreatBossesLocal;
	LampAt = At + FVector(0.0, 0.0, 128.0);
	LampGoal = LampAt;
	LampSpeed = FVector::ZeroVector;
	StrikeCircle(At, HammerRadius, MakeHit(Share, EGloamElement::Ember, 420.f), false);
	AGloamFoePatch::Lay(this, At, 130.f, 3.f, MakeHit(0.25f, EGloamElement::Ember));
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	Fx->Burst(At + FVector(0.0, 0.0, 40.0), HammerRadius, EGloamElement::Ember, 1.2f);
	Fx->Motes(EGloamMote::Ember, At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 40, 420.f, 0.9f, 1.4f);
	Fx->Motes(EGloamMote::Chip, At + FVector(0.0, 0.0, 10.0), FVector::UpVector, 14, 380.f, 0.8f, 1.3f);
	Fx->Scar(At, HammerRadius * 0.7f, EGloamElement::Ember);
	Fx->Cue(EGloamCue::FoeStrike, At, 0.65f);
}

void AGloamLampwright::FuseLanded(const FGloamFuse& Fuse) { HammerDown(Fuse.At, Fuse.Share); }

void AGloamLampwright::StageBegan(int32 NewStage)
{
	DarkClock = FMath::Min(DarkClock, 1.5f);        // the lights go out soon after he roars
}

void AGloamLampwright::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	if (StrikeTickNew(Move, Elapsed, DeltaTime))
	{
		LeadLamp(Move, Elapsed);
		return;
	}
	using namespace GloamGreatBossesLocal;
	const FGloamFuse* Second = Fuses.FindByPredicate([](const FGloamFuse& Fuse) { return !Fuse.bEcho; });
	if (Move.Id == Hammer && Elapsed > 0.15f && Second)
	{
		// Up over the new mark, and down in the last tenth of a second.
		const FGloamFuse& Again = *Second;
		LampGoal = Again.At + FVector(0.0, 0.0, Again.bAnnounced && Again.Fuse < 0.12f ? 128.0 : 460.0);
	}
	if (Move.Id != Swing) { return; }
	SwingRest -= DeltaTime;
	const float Turn = 360.f * SwingTurns / FMath::Max(Move.Strike, 0.1f) * DeltaTime;
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(Turn / 4.f), 1, 16);
	for (int32 i = 0; i < Steps; ++i)
	{
		SwingAngle += SwingWay * Turn / Steps;
		SwingTo(SwingAngle);
	}
	if (!Figure) { SetActorRotation(FRotator(0.f, SwingAngle - SwingWay * 60.f, 0.f)); }      // the puppet turns with its lamp
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Ember, LampAt - FVector(0.0, 0.0, 70.0), Way(SwingAngle - SwingWay * 90.f), 3, 180.f, 0.5f, 1.2f);
	}
}

// Where his lamp is during the attacks of GloamBossMoods.
void AGloamLampwright::LeadLamp(const FGloamFoeMove& Move, float Elapsed)
{
	const FVector Here = Feet();
	if (Move.Id == GloamBossMove::SparkWheel)
	{
		LampGoal = Here + GloamGreatBossesLocal::Way(NewAngle) * (GetSimpleCollisionRadius() + 60.0) + FVector(0.0, 0.0, 190.0);
		return;
	}
	// To the mark that lands next, in a low hop from each to the next.
	const FGloamFuse* Next = nullptr;
	for (const FGloamFuse& Fuse : Fuses)
	{
		if (Fuse.bEcho || Fuse.Tag != Move.Id) { continue; }
		if (!Next || Fuse.Delay + Fuse.Fuse < Next->Delay + Next->Fuse) { Next = &Fuse; }
	}
	if (!Next) { return; }
	const float Left = FMath::Max(Next->Delay, 0.f) + Next->Fuse;
	if (Move.Id == GloamBossMove::Lash)
	{
		if (Left < 0.2f) { LampGoal = FMath::Lerp(Next->At, Next->To, 0.8) + FVector(0.0, 0.0, 128.0); }
		else { LampGoal = Here + GloamGreatBossesLocal::Way(Elapsed * 400.f) * 190.0 + FVector(0.0, 0.0, 420.0); }
		return;
	}
	if (Left < 0.35f) { LampGoal = Next->At + FVector(0.0, 0.0, 128.0 + 160.0 * FMath::Clamp((Left - 0.08f) / 0.27f, 0.f, 1.f)); }
}

void AGloamLampwright::SwingTo(float Angle)
{
	using namespace GloamGreatBossesLocal;
	const FVector Here = Feet();
	const FVector Along = Way(Angle);
	LampAt = Here + Along * SwingMiddle + FVector(0.0, 0.0, 150.0);
	LampGoal = LampAt;
	if (SwingRest > 0.f) { return; }
	for (const TWeakObjectPtr<AGloamCreature>& Entry : HeroSide(GetWorld()))
	{
		AGloamCreature* Victim = Entry.Get();
		if (!Victim || !Victim->IsUp()) { continue; }
		const FVector To = FeetOf(Victim) - Here;
		const float Out = static_cast<float>(To | Along);
		const float Aside = static_cast<float>(FMath::Abs(To.X * Along.Y - To.Y * Along.X));
		const float Far = static_cast<float>(To.Size2D());
		if (Out <= 0.f || Aside > 75.f || Far < SwingNear + 22.f || Far > SwingFar - 22.f || !SeesPoint(FeetOf(Victim))) { continue; }
		SwingRest = 0.5f;
		FGloamHit Hit = MakeHit(1.f, EGloamElement::Ember, 460.f);
		StrikeOne(Victim, Hit);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Spark, Victim->GetActorLocation(), Along, 14, 420.f, 0.6f); }
		return;
	}
}

void AGloamLampwright::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	EndNew(Move, bCut);
	bLampLed = false;
}

void AGloamLampwright::PlantPosts()
{
	using namespace GloamGreatBossesLocal;
	TakePosts();
	const AGloamWizard* Hero = GetHeroUp();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Middle = Hero ? FeetOf(Hero) : AimPoint;
	const float Turn = Dice.FRandRange(0.f, 120.f);
	for (int32 i = 0; i < 3; ++i)
	{
		const FVector Wanted = Middle + Way(Turn + i * 120.f) * PostSpread;
		PostAt[i] = Mode ? Mode->ClampToFloor(Middle, Wanted) : Wanted;
		PostAt[i].Z = 0.0;
		if (Posts.IsValidIndex(i) && Posts[i])
		{
			Posts[i]->SetWorldLocationAndRotation(PostAt[i], FRotator(0.f, Turn + i * 120.f, 0.f));
			Posts[i]->SetWorldScale3D(FVector(1.0, 1.0, 0.05));
			Posts[i]->SetVisibility(true);
		}
		if (PostLights.IsValidIndex(i) && PostLights[i]) { PostLights[i]->SetVisibility(true); }
		if (Fx) { Fx->Motes(EGloamMote::Chip, PostAt[i] + FVector(0.0, 0.0, 6.0), FVector::UpVector, 12, 300.f, 0.7f); }
	}
	PostRise = PostWarm;
	PostRest = 0.f;
	if (!Fx) { return; }
	// Not among the foe's own warnings: these outlast the blow that planted them.
	for (int32 i = 0; i < 3; ++i) { PostWarnings.Add(GloamGuard::OwnMark(*this, Fx->WarnLine(PostAt[i], PostAt[(i + 1) % 3], BeamHalfWidth * 2.f, PostWarm))); }
	Fx->Cue(EGloamCue::Bell, Middle, 0.8f);
}

void AGloamLampwright::TickPosts(float DeltaTime)
{
	using namespace GloamGreatBossesLocal;
	if (PostRise <= 0.f && PostLeft <= 0.f) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	if (PostRise > 0.f)
	{
		PostRise -= DeltaTime;
		if (Fx)
		{
			for (const int32 Handle : PostWarnings) { Fx->SyncWarning(Handle, PostRise); }
		}
		const float Up = FMath::Clamp((PostWarm - PostRise) / 0.35f, 0.05f, 1.f);
		for (UStaticMeshComponent* Post : Posts)
		{
			if (Post) { Post->SetWorldScale3D(FVector(1.0, 1.0, Up)); }
		}
		if (PostRise > 0.f) { return; }
		PostWarnings.Reset();
		PostLeft = PostBurns;
		PostBeat = 0.f;
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, PostAt[0], 1.4f); }
	}
	PostLeft -= DeltaTime;
	PostRest -= DeltaTime;
	PostBeat -= DeltaTime;
	if (PostBeat <= 0.f && Fx)
	{
		PostBeat = 0.2f;
		const FVector Up(0.0, 0.0, 128.0);
		for (int32 i = 0; i < 3; ++i) { Fx->Beam(PostAt[i] + Up, PostAt[(i + 1) % 3] + Up * 0.6, 20.f, 0.28f, EGloamElement::Ember); }
	}
	AGloamWizard* Hero = GetHeroUp();
	if (Hero && PostRest <= 0.f)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector Nearest = FMath::ClosestPointOnSegment(FeetOf(Hero), PostAt[i], PostAt[(i + 1) % 3]);
			if (FVector::Dist2D(Nearest, FeetOf(Hero)) > BeamHalfWidth + 12.f) { continue; }
			PostRest = 0.7f;
			FGloamHit Hit = MakeHit(0.75f, EGloamElement::Ember, 140.f);
			Hit.Origin = Nearest;
			StrikeOne(Hero, Hit);
			break;
		}
	}
	if (PostLeft <= 0.f) { TakePosts(); }
}

void AGloamLampwright::TakePosts()
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		for (const int32 Handle : PostWarnings) { Fx->CancelWarning(Handle); }
	}
	PostWarnings.Reset();
	const bool bStood = PostRise > 0.f || PostLeft > 0.f;
	PostRise = PostLeft = 0.f;
	for (int32 i = 0; i < Posts.Num(); ++i)
	{
		if (Posts[i]) { Posts[i]->SetVisibility(false); }
		if (PostLights.IsValidIndex(i) && PostLights[i]) { PostLights[i]->SetVisibility(false); }
		if (Fx && bStood && i < 3) { Fx->Motes(EGloamMote::Ember, PostAt[i] + FVector(0.0, 0.0, 90.0), FVector::UpVector, 14, 200.f, 1.f); }
	}
}

void AGloamLampwright::AwakeTick(float DeltaTime)
{
	Super::AwakeTick(DeltaTime);
	if (!IsUp()) { return; }
	TickLamp(DeltaTime);
	TickPosts(DeltaTime);
	TickDark(DeltaTime);
}

void AGloamLampwright::TickDark(float DeltaTime)
{
	if (DarkLeft > 0.f)
	{
		DarkLeft -= DeltaTime;
		if (DarkLeft <= 0.f) { LightUp(); }
		return;
	}
	if (GetStage() < 1 || IsEntering()) { return; }
	DarkClock -= DeltaTime;
	if (DarkClock > 0.f) { return; }
	DarkClock = GloamGreatBossesLocal::DarkEvery - GloamGreatBossesLocal::DarkSeconds;
	PutOut();
}

void AGloamLampwright::PutOut()
{
	LightUp();
	DarkLeft = GloamGreatBossesLocal::DarkSeconds;
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (*It == this) { continue; }
		TInlineComponentArray<ULightComponent*> Found(*It);
		for (ULightComponent* Light : Found)
		{
			if (!Light->IsVisible() || Light->Intensity <= 0.f) { continue; }
			FDarkened Entry;
			Entry.Light = Light;
			UPointLightComponent* Round = Cast<UPointLightComponent>(Light);
			if (*It == Hero && Round)
			{
				// The hero keeps a small glow around the feet: dark, not blind.
				Entry.Radius = Round->AttenuationRadius;
				Round->SetAttenuationRadius(Entry.Radius * 0.36f);
			}
			else { Light->SetVisibility(false); }
			Darkened.Add(Entry);
		}
	}
	Say(EGloamVoice::Idle);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::Bell, GetActorLocation(), 0.5f);
		Fx->Motes(EGloamMote::Smoke, GetActorLocation(), FVector::UpVector, 30, 240.f, 1.f, 2.2f, FLinearColor(0.1f, 0.1f, 0.12f));
	}
}

void AGloamLampwright::LightUp()
{
	DarkLeft = 0.f;
	for (const FDarkened& Entry : Darkened)
	{
		ULightComponent* Light = Entry.Light.Get();
		if (!Light) { continue; }
		UPointLightComponent* Round = Cast<UPointLightComponent>(Light);
		if (Entry.Radius > 0.f && Round) { Round->SetAttenuationRadius(Entry.Radius); }
		else { Light->SetVisibility(true); }
	}
	Darkened.Reset();
}

void AGloamLampwright::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	LightUp();
	TakePosts();
	const FVector Ground(LampAt.X, LampAt.Y, 0.0);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		// His own lamp breaks last.
		Fx->Motes(EGloamMote::Ember, Ground + FVector(0.0, 0.0, 30.0), FVector::UpVector, 60, 380.f, 1.f, 1.5f);
		Fx->Motes(EGloamMote::Glint, Ground + FVector(0.0, 0.0, 60.0), FVector::UpVector, 24, 460.f, 1.f, 1.4f, GloamGreatBossesLocal::LampColour);
	}
	if (Lamp) { Lamp->SetVisibility(false); }
	if (LampLight) { LampLight->SetVisibility(false); }
	for (UStaticMeshComponent* Link : Links)
	{
		if (Link) { Link->SetVisibility(false); }
	}
	Super::Fall(Causer);
}

void AGloamLampwright::EndPlay(const EEndPlayReason::Type Reason)
{
	LightUp();
	TakePosts();
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Mother Nacre

AGloamMotherNacre::AGloamMotherNacre(const FObjectInitializer& Init) : Super(Init) { FarLimit = 380.f; }

void AGloamMotherNacre::BuildBody()
{
	Puppet->SetGait(EGloamGait::Crawl, 210.f, Row.Speed);
	Puppet->Style.StepHeight = 32.f;
	Puppet->Style.FootWeight = 0.7f;
	Puppet->Style.Breath = 2.4f;
	Puppet->Style.LeanShare = 0.35f;
	Puppet->Style.Bend = 0.8f;
	Puppet->Style.Twist = 0.25f;
	Puppet->Style.ArmRaise = 0.42f;
	Puppet->Style.JawOpen = 30.f;
	Puppet->Style.Loose = 0.15f;

	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 138.f));
	Puppet->AddJoint(TEXT("Shell"), TEXT("Body"), FVector(-36.f, 0.f, 34.f));
	Puppet->AddPart(TEXT("Shell"), TEXT("SM_NacreShell"));
	// Everything soft hangs on one joint, so it can be drawn into the shell together.
	Puppet->AddJoint(TEXT("Soft"), TEXT("Body"), FVector(78.f, 0.f, -40.f));
	Puppet->AddPiece(TEXT("Soft"), TEXT("SM_NacreHood"), FTransform(FVector(24.f, 0.f, 6.f)));
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Eye = bLeft ? TEXT("EyeL") : TEXT("EyeR");
		Puppet->AddJoint(Eye, TEXT("Soft"), FVector(44.f, 62.f * Right, 18.f), FRotator(0.f, 20.f * Right, 0.f));
		Puppet->AddPart(Eye, TEXT("SM_NacreEye"), bLeft);

		const FName Arm = bLeft ? TEXT("ArmL") : TEXT("ArmR");
		const FName Claw = bLeft ? TEXT("ClawL") : TEXT("ClawR");
		const FName Pincer = bLeft ? TEXT("PincerL") : TEXT("PincerR");
		Puppet->AddJoint(Arm, TEXT("Body"), FVector(66.f, 96.f * Right, -44.f), FRotator(8.f, 40.f * Right, 0.f));
		Puppet->AddPiece(Arm, TEXT("SM_NacreArm"), FTransform(FVector(44.f, 0.f, 0.f)), bLeft);
		Puppet->AddJoint(Claw, Arm, FVector(94.f, 0.f, 0.f), FRotator(-12.f, -58.f * Right, 0.f));
		Puppet->AddPiece(Claw, TEXT("SM_NacreClaw"), FTransform(FVector(66.f, 0.f, 0.f)), bLeft);
		Puppet->AddJoint(Pincer, Claw, FVector(58.f, 0.f, 22.f));
		Puppet->AddPiece(Pincer, TEXT("SM_NacrePincer"), FTransform(FVector(42.f, 0.f, 6.f)), bLeft);
	}
	for (int32 i = 0; i < 6; ++i)
	{
		const float Aside = (i % 3 - 1) * 34.f;
		const bool bUpper = i < 3;
		const FName Base(*FString::Printf(TEXT("FeelerRoot%d"), i + 1));
		const FName Tip(*FString::Printf(TEXT("FeelerTip%d"), i + 1));
		Puppet->AddJoint(Base, TEXT("Soft"), FVector(76.f, Aside, bUpper ? -12.f : -32.f), FRotator(bUpper ? -4.f : -26.f, Aside * 0.55f, 0.f));
		Puppet->AddPiece(Base, TEXT("SM_NacreFeeler"), FTransform(FVector(36.f, 0.f, 0.f)), Aside < 0.f);
		Puppet->AddSpring(Base, FVector(74.f, 0.f, 0.f), 46.f, 5.f, 13.f);
		Puppet->AddJoint(Tip, Base, FVector(72.f, 0.f, 0.f), FRotator(bUpper ? 16.f : 24.f, 0.f, 0.f));
		Puppet->AddPiece(Tip, TEXT("SM_NacreFeelerTip"), FTransform(FVector(34.f, 0.f, 0.f)), Aside < 0.f);
		Puppet->AddSpring(Tip, FVector(70.f, 0.f, 0.f), 34.f, 4.f, 20.f);
	}
	for (int32 i = 0; i < 6; ++i)
	{
		const int32 Pair = i / 2;
		const float Right = ((i % 2 == 0) == (Pair % 2 == 0)) ? -1.f : 1.f;
		const float Fore = 1.f - Pair;
		const FName Leg(*FString::Printf(TEXT("Leg%d"), i + 1));
		const FName Knee(*FString::Printf(TEXT("Knee%d"), i + 1));
		Puppet->AddJoint(Leg, TEXT("Body"), FVector(58.f * Fore - 34.f, 78.f * Right, -58.f), FRotator(0.f, -28.f * Fore * Right, -118.f * Right));
		Puppet->AddPart(Leg, TEXT("SM_NacreThigh"), Right < 0.f);
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, -92.f), FRotator(0.f, 0.f, 108.f * Right));
		Puppet->AddPart(Knee, TEXT("SM_NacreShin"), Right < 0.f);
	}
}

float AGloamMotherNacre::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const float Amount = Super::FilterHit(Hit, Causer);
	return bHiding ? Amount * GloamGreatBossesLocal::HideHurt : Amount;
}

bool AGloamMotherNacre::PickOwn(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamGreatBossesLocal;
	if (Distance > 2200.f) { return false; }
	TArray<int32> Options;
	if (bClear && Distance > 330.f) { Options.Add(Charge); }
	if (bClear) { Options.Add(Pearls); }
	if (bClear && Distance < 430.f) { Options.Add(Claws); }
	if (GetStage() >= 1 && bClear && Distance < 900.f) { Options.Add(Undertow); }

	OfferNew(Options, Distance, bClear);
	Out.Id = ChooseMove(Options);
	if (PickNew(Out)) { return true; }
	switch (Out.Id)
	{
	case Charge:
		Out.Windup = ChargeWarning;
		Out.Strike = Unhurried(GloamNacreLane::StrikeLimit, GloamNacreLane::StrikeLimit); // travel sets the duration, not haste
		Out.Recover = 1.3f;                     // dizzy: the time to strike back
		Out.Cooldown = 1.1f;
		return true;
	case Pearls:
		Out.Windup = 0.85f;
		Out.Strike = 0.35f;
		Out.Recover = 0.7f;
		Out.Cooldown = 1.3f;
		Out.TurnRate = 120.f;
		return true;
	case Claws:
		Out.Windup = Unhurried(ClawWarning, Needs(OutOfCircle(ClawRadius)));
		Out.Strike = 0.35f;
		Out.Recover = 0.9f;
		Out.Cooldown = 0.9f;
		return true;
	case Undertow:
		Out.Windup = PullWarning;
		Out.Strike = PullSeconds;
		Out.Recover = 1.2f;
		Out.Cooldown = 1.3f;
		return true;
	default:
		return false;
	}
}

// Straight at the hero, then off two walls like a ball.
void AGloamMotherNacre::PlanCharge()
{
	using namespace GloamGreatBossesLocal;
	Track.Reset();
	TrackAt = 1;
	const UWorld* World = GetWorld();
	// Sweep the shell itself. A narrow probe with a fixed extra
	// setback overshoots oblique walls, especially at a second corner.
	// Lift the sphere just above the floor so it can glide along it.
	const float Radius = GetSimpleCollisionRadius();
	const FVector Up(0., 0., Radius + 5.f);
	const FCollisionShape Shell = FCollisionShape::MakeSphere(Radius);
	FVector From = Feet();
	FVector Along = FacingTo(AimPoint);
	Track.Add(From);
	for (int32 i = 0; i < 3; ++i)
	{
		FHitResult Wall;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamNacreTrack), false);
		const bool bWall = World->SweepSingleByObjectType(Wall, From + Up, From + Up + Along * ChargeLeg, FQuat::Identity,
			FCollisionObjectQueryParams(ECC_WorldStatic), Shell, Params);
		const float Free = !bWall ? ChargeLeg : (Wall.bStartPenetrating ? 0.f : Wall.Distance - 14.f);
		if (Free < 60.f)
		{
			// At a wall already, turn away once. At a tight corner
			// stop rather than adding another hit on a zero-length lane.
			if (i != 0) { break; }
			Along = -Along;
			continue;
		}
		const FVector To = From + Along * Free;
		Track.Add(FVector(To.X, To.Y, 0.0));
		if (!bWall) { break; }
		const FVector Off = Wall.ImpactNormal.GetSafeNormal2D();
		if (Off.IsNearlyZero()) { break; }
		Along = (Along - Off * (2.0 * (Along | Off))).GetSafeNormal2D();
		// A flat bounce would send her straight back over the same ground: open the angle a little.
		if ((Along | Off) > 0.97) { Along = Along.RotateAngleAxis(Dice.RandHelper(2) == 0 ? 24.f : -24.f, FVector::UpVector); }
		From = Track.Last();
	}
}

void AGloamMotherNacre::SyncChargeWarnings()
{
	using namespace GloamGreatBossesLocal;
	if (ChargeWarnings.Num() < 2) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const float Speed = ChargeSpeed * (GetStage() >= 2 ? FastCharge : 1.f);
	const FVector Here = Feet();
	// First lane expired at launch. Each subsequent lane expires
	// precisely at its bounce, including collisions short of a corner.
	for (int32 I = 1; I < ChargeWarnings.Num(); ++I)
	{
		int32& Handle = ChargeWarnings[I];
		if (!Handle) { continue; }
		const float Time = GloamWarningClock::TimeToLeg(Track, TrackAt, I + 1, Here, Speed);
		Fx->SyncWarning(Handle, Time);
		if (Time <= 0.f) { Handle = 0; }
	}
}

void AGloamMotherNacre::WindupBegan(const FGloamFoeMove& Move)
{
	if (WindupNew(Move)) { return; }
	using namespace GloamGreatBossesLocal;
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.6f); }
	switch (Move.Id)
	{
	case Charge:
	{
		PlanCharge();
		const float Speed = ChargeSpeed * (GetStage() >= 2 ? FastCharge : 1.f);
		for (int32 I = 1; I < Track.Num(); ++I)
		{
			const float Travel = GloamWarningClock::TimeToLeg(Track, 1, I, Track[0], Speed);
			const float Half = GloamNacreLane::HalfWidth(GetSimpleCollisionRadius());
			const FVector Cap = GloamNacreLane::Cap(Track[I - 1], Track[I], Half);
			WarnLine(Track[I - 1] - Cap, Track[I] + Cap, Half * 2.f, Move.Windup + Travel);
		}
		break;
	}
	case Claws:
	{
		const FVector Ahead = FacingTo(AimPoint);
		const FVector Side(-Ahead.Y, Ahead.X, 0.0);
		AimPoint = Feet() + Ahead * 290.0;
		WarnCircle(AimPoint + Side * 130.0, ClawRadius, Move.Windup);
		WarnCircle(AimPoint - Side * 130.0, ClawRadius, Move.Windup);
		break;
	}
	case Undertow:
		WarnCircle(Feet(), PullRadius, Move.Windup + Move.Strike);
		break;
	default:
		break;
	}
}

void AGloamMotherNacre::StrikeBegan(const FGloamFoeMove& Move)
{
	if (StrikeNew(Move)) { return; }
	using namespace GloamGreatBossesLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	switch (Move.Id)
	{
	case Charge:
		bCharging = true;
		ChargeRest = 0.f;
		TrackAt = 1;
		if (AGloamBrain* Brain = GetBrain()) { Brain->TimeOwnWarnings(ChargeWarnings); }
		SyncChargeWarnings();
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.5f); }
		break;
	case Pearls:
	{
		Puppet->Play(EGloamPose::Strike, 0.5f);
		const int32 Count = GetStage() >= 2 ? 7 : 5;
		const float ToHero = static_cast<float>(FacingTo(AimPoint).Rotation().Yaw);
		for (int32 i = 0; i < Count; ++i)
		{
			FGloamShotPlan Plan;
			Plan.Direction = Way(ToHero + (i - (Count - 1) * 0.5f) * 21.f);
			Plan.From = Feet() + Plan.Direction * 200.f;
			Plan.Speed = Dice.FRandRange(400.f, 620.f);
			Plan.Slows = 0.35f;
			Plan.Radius = 28.f;
			Plan.Seconds = Dice.FRandRange(1.3f, 1.9f);
			Plan.Height = 30.f;
			Plan.MeshName = TEXT("SM_NacrePearl");
			Plan.bRolls = true;
			Plan.bPlainLook = true;
			Plan.Hit = MakeHit(0.5f, EGloamElement::Force, 200.f);
			TWeakObjectPtr<AGloamMotherNacre> Me(this);
			Plan.Landed = [Me](const FVector& At, bool bWall)
			{
				if (Me.IsValid()) { Me->PearlLanded(At); }
			};
			AGloamFoeShot::Throw(this, Plan);
		}
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.9f); }
		break;
	}
	case Claws:
	{
		Puppet->Play(EGloamPose::Strike, 0.6f);
		const FVector Ahead = FacingTo(AimPoint);
		const FVector Side(-Ahead.Y, Ahead.X, 0.0);
		const AGloamWizard* Hero = GetHeroUp();
		const FVector HeroAt = Hero ? FeetOf(Hero) : AimPoint;
		// The marks overlap in the middle; whoever stands there is struck by the nearer claw only.
		const double Lean = (HeroAt - AimPoint) | Side;
		StrikeCircle(AimPoint + Side * (Lean >= 0.0 ? 130.0 : -130.0), ClawRadius, MakeHit(1.f, EGloamElement::Force, 420.f), false);
		for (const float Hand : { -1.f, 1.f })
		{
			const FVector At = AimPoint + Side * (130.0 * Hand);
			if (!Fx) { continue; }
			Fx->Ring(At, ClawRadius, 0.25f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Chip, At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 14, 380.f, 0.8f, 1.3f);
			Fx->Motes(EGloamMote::Dust, At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 14, 240.f, 1.f, 1.6f);
			Fx->Scar(At, ClawRadius * 0.5f, EGloamElement::Force);
		}
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, AimPoint, 0.7f); }
		break;
	}
	default:
		break;
	}
}

void AGloamMotherNacre::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	if (StrikeTickNew(Move, Elapsed, DeltaTime)) { return; }
	using namespace GloamGreatBossesLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	AGloamWizard* Hero = GetHeroUp();
	if (Move.Id == Undertow)
	{
		if (!Hero) { return; }
		const FVector In = Feet() - FeetOf(Hero);
		if (In.Size2D() > GetSimpleCollisionRadius() + Hero->GetSimpleCollisionRadius() + 20.f)
		{
			Glide(Hero, In.GetSafeNormal2D() * PullSpeed * FMath::Min(DeltaTime, 0.1f), true);
		}
		if (Fx && FMath::Fmod(Elapsed, 0.12f) < DeltaTime)
		{
			const FVector Rim = Feet() + Way(FMath::FRandRange(0.f, 360.f)) * PullRadius;
			Fx->Motes(EGloamMote::Splash, Rim + FVector(0.0, 0.0, 12.0), (Feet() - Rim).GetSafeNormal(), 7, 480.f, 0.2f, 1.2f);
			Fx->Motes(EGloamMote::Bubble, FeetOf(Hero) + FVector(0.0, 0.0, 30.0), In.GetSafeNormal2D(), 3, 300.f, 0.3f);
		}
		return;
	}
	if (Move.Id != Charge) { return; }

	AGloamBrain* Brain = GetBrain();
	if (!Track.IsValidIndex(TrackAt))
	{
		if (Brain) { Brain->EndStrike(); }
		return;
	}
	// The brain advances by the full actor delta, including hitches.
	// Keep each sweep short enough to test for contact, and continue
	// from the next leg when there is time left after a turn. Guard and
	// damage cooldowns run only once per frame, even on a tight rebound.
	ChargeRest -= DeltaTime;
	const float Speed = ChargeSpeed * (GetStage() >= 2 ? FastCharge : 1.f);
	float Budget = FMath::Min(DeltaTime, GloamNacreLane::StrikeLimit);
	FVector Along = FVector::ZeroVector;
	while (Budget > 0.f && Track.IsValidIndex(TrackAt))
	{
		const FVector To = Track[TrackAt] - Feet();
		const double Left = To.Size2D();
		const float Stride = Speed * GloamStrikeTravel::TakeStep(Budget, Speed);
		Along = To.GetSafeNormal2D();
		const bool bFree = Glide(this, Along * FMath::Min(static_cast<double>(Stride), Left), false);
		Rolled += FMath::Min(Stride, static_cast<float>(Left)) / 1.45f / UE_PI * 180.f / 100.f;
		SetActorRotation(FRotator(0.f, static_cast<float>(FacingTo(Track[TrackAt]).Rotation().Yaw), 0.f));
		if (Hero && ChargeRest <= 0.f && GapTo(Hero) < GloamNacreLane::ContactGap)
		{
			ChargeRest = 0.9f;
			StrikeOne(Hero, MakeHit(1.2f, EGloamElement::Force, 720.f));
			if (!bCharging) { return; } // a counter or fall ended the move during contact
		}
		if (Left > Stride + static_cast<double>(GloamNacreLane::TurnTolerance) && bFree) { continue; }
		++TrackAt;
		if (Fx)
		{
			const FVector At = Feet() + To.GetSafeNormal2D() * GetSimpleCollisionRadius();
			Fx->Motes(EGloamMote::Chip, At + FVector(0.0, 0.0, 90.0), -To.GetSafeNormal2D() + FVector::UpVector, 26, 420.f, 0.8f, 1.5f);
			Fx->Ring(Feet(), 260.f, 0.3f, EGloamElement::Force);
			Fx->Cue(EGloamCue::FoeStrike, At, 0.55f);
		}
	}
	SyncChargeWarnings();
	if (Fx && FMath::Fmod(Elapsed, 0.08f) < DeltaTime)
	{
		Fx->Motes(EGloamMote::Dust, Feet() + FVector(0.0, 0.0, 10.0), FVector::UpVector - Along, 7, 220.f, 0.8f, 1.7f);
		Fx->Motes(EGloamMote::Chip, Feet() + FVector(0.0, 0.0, 10.0), FVector::UpVector - Along, 3, 320.f, 0.7f);
	}
	if (!Track.IsValidIndex(TrackAt) && Brain) { Brain->EndStrike(); }
}

void AGloamMotherNacre::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	EndNew(Move, bCut);
	using namespace GloamGreatBossesLocal;
	if (Move.Id == Charge)
	{
		bCharging = false;
		ChargeWarnings.Reset();
		if (IsUp()) { GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }
		if (!bCut) { Puppet->Play(EGloamPose::Stagger, 1.2f); }
	}
	if (bCut || Move.Id != Undertow) { return; }
	Puppet->Play(EGloamPose::Strike, 0.6f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(Feet() + FVector(0.0, 0.0, 80.0), PullRadius, EGloamElement::Brine, 1.6f);
		Fx->Motes(EGloamMote::Splash, Feet() + FVector(0.0, 0.0, 30.0), FVector::UpVector, 60, 620.f, 0.9f, 1.8f);
		Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.6f);
	}
	StrikeCircle(Feet(), PullRadius, MakeHit(1.6f, EGloamElement::Brine, 700.f), false);
}

void AGloamMotherNacre::PearlLanded(const FVector& At)
{
	if (!IsUp()) { return; }
	FGloamFuse Fuse;
	Fuse.Fuse = GloamGreatBossesLocal::PearlFuse;
	Fuse.At = FVector(At.X, At.Y, 0.0);
	Fuse.Radius = GloamGreatBossesLocal::PearlRadius;
	Fuse.Share = 0.75f;
	Fuses.Add(Fuse);
}

void AGloamMotherNacre::FuseLanded(const FGloamFuse& Fuse)
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(Fuse.At + FVector(0.0, 0.0, 30.0), Fuse.Radius, EGloamElement::Brine, 0.9f);
		Fx->Motes(EGloamMote::Glint, Fuse.At + FVector(0.0, 0.0, 24.0), FVector::UpVector, 16, 380.f, 0.9f, 1.3f);
		Fx->Motes(EGloamMote::Chip, Fuse.At + FVector(0.0, 0.0, 24.0), FVector::UpVector, 10, 420.f, 0.9f, 1.f, FLinearColor(0.95f, 0.9f, 0.92f));
		Fx->Cue(EGloamCue::FoeStrike, Fuse.At, 1.15f);
	}
	StrikeCircle(Fuse.At, Fuse.Radius, MakeHit(Fuse.Share, EGloamElement::Brine, 280.f), false);
}

void AGloamMotherNacre::Hide()
{
	bHiding = true;
	HideLeft = GloamGreatBossesLocal::HideSeconds;
	if (AGloamBrain* Brain = GetBrain()) { Brain->CutMove(); }
	ClearFuses();
	Guards.Reset();
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector At = Feet() + GloamGreatBossesLocal::Way(45.f + i * 90.f) * 430.f;
		if (AGloamFoe* Guard = Summon(EGloamFoeKind::LanternCrab, At, 0.55f)) { Guards.Add(Guard); }
	}
	bGuardsCame = Guards.Num() > 0;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.5f);
		Fx->Ring(Feet(), 430.f, 0.6f, EGloamElement::Brine);
	}
}

void AGloamMotherNacre::ComeOut(bool bBeaten)
{
	bHiding = false;
	bGuardsCame = false;
	Guards.Reset();
	if (!bBeaten) { return; }
	Stagger(GloamGreatBossesLocal::BeatenSeconds, true);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Bell, GetActorLocation(), 0.65f); }
}

void AGloamMotherNacre::ShapeBody(float DeltaTime)
{
	const float Before = Tuck;
	Tuck = FMath::FInterpConstantTo(Tuck, bHiding || bCharging ? 1.f : 0.f, DeltaTime, 3.f);
	// The shell comes back upright by the shortest way when the roll is over.
	if (!bCharging && Rolled != 0.f)
	{
		Rolled = FMath::FInterpTo(FRotator::NormalizeAxis(Rolled), 0.f, DeltaTime, 5.f);
		if (FMath::Abs(Rolled) < 0.2f) { Rolled = 0.f; }
	}
	Puppet->SetLift(-52.f * Tuck);
	if (USceneComponent* Shell = Puppet->FindJoint(TEXT("Shell"))) { Shell->SetRelativeRotation(FRotator(-FRotator::NormalizeAxis(Rolled), 0.f, 0.f)); }
	if (Tuck == Before) { return; }
	const float Out = 1.f - Tuck;
	if (USceneComponent* Soft = Puppet->FindJoint(TEXT("Soft")))
	{
		Soft->SetRelativeLocation(FVector(78.f - 92.f * Tuck, 0.f, -40.f + 22.f * Tuck));
		Soft->SetRelativeScale3D(FVector(0.35f + 0.65f * Out));
	}
	for (const TCHAR* Name : { TEXT("ArmL"), TEXT("ArmR"), TEXT("Leg1"), TEXT("Leg2"), TEXT("Leg3"), TEXT("Leg4"), TEXT("Leg5"), TEXT("Leg6") })
	{
		if (USceneComponent* Limb = Puppet->FindJoint(Name)) { Limb->SetRelativeScale3D(FVector(0.3f + 0.7f * Out)); }
	}
}

void AGloamMotherNacre::AwakeTick(float DeltaTime)
{
	Super::AwakeTick(DeltaTime);
	if (!IsUp()) { return; }
	ShapeBody(DeltaTime);
	if (!bHiding) { return; }
	HideLeft -= DeltaTime;
	Guards.RemoveAll([](const TWeakObjectPtr<AGloamFoe>& Entry) { return !Entry.IsValid() || !Entry->IsUp(); });
	if (bGuardsCame && Guards.Num() == 0) { ComeOut(true); }
	else if (HideLeft <= 0.f) { ComeOut(false); }
}

void AGloamMotherNacre::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	bHiding = false;
	bCharging = false;
	Super::Fall(Causer);
}
