#include "Foes/GloamMawFolk.h"

#include "GloamAssets.h"
#include "GloamBrain.h"
#include "GloamPackTrial.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

namespace GloamMawFolkLocal
{
	enum ELampreyMove { Leaping = 1 };
	enum EDiggerMove { Lobbing = 1, Diving, Coating };
	enum ECalfMove { Rushing = 1, Sighing };

	constexpr float LampreyRing = 300.f;
	constexpr float LampreyReach = 760.f;
	constexpr float LeapHigh = 110.f;
	constexpr float NacreReach = 900.f;
	constexpr float CoatSeconds = 0.8f;
	constexpr float StoneSeconds = 12.f;
	constexpr int32 MostStones = 8;
	constexpr float StoneSpeed = 900.f;
	constexpr float StoneWide = 22.f;
	constexpr float StoneBlow = 22.f;           // before the health of the floor
	constexpr float CalfWide = 60.f;            // the body as it stands in GloamRules::Foe
	constexpr float RushSeconds = 0.42f;
	constexpr float RoomWide = 1100.f;
	constexpr float LieSeconds = 1.6f;

	using namespace GloamFair;
	using namespace GloamMawFolk;
	static_assert(LeapLeast >= Needs(OutOfCircle(LeapRadius)), "Cling Lamprey, leap: 90 to walk, 0.68 of 0.71 s");
	static_assert(LeapCrouch + LeapFlight >= LeapLeast, "Cling Lamprey, leap: the usual warning is never shorter than the least one");
	static_assert(LobLeast >= Needs(OutOfCircle(LobRadius)), "Pearl Digger, stone: 140 to walk, 0.78 of 0.83 s");
	static_assert(LobSwing / Hurry + LobFlight >= LobLeast, "Pearl Digger, stone: also when it is Overwound");
	static_assert(RiseWarning >= Needs(OutOfCircle(RiseRadius)), "Pearl Digger, down and up: 160 to walk, 0.82 of 0.95 s");
	static_assert(HumpSpeed < WalkSpeed, "Pearl Digger, down and up: anybody can walk away from the hump");
	static_assert(RushLeast >= Needs(OutOfRush(CalfWide * EliteGrowth, RushGap)), "Dreamcalf, rush: 108 beside the line, 0.72 of 0.75 s");
	static_assert(SighLeast >= Needs(OutOfCircle(SighRadius)), "Dreamcalf, sigh: 210 to walk, 0.92 of 1.0 s");
	static_assert(RushWarning >= RushLeast && SighWarning >= SighLeast, "Dreamcalf: the usual warning is never shorter than the least one");

	FTransform Put(float X, float Y, float Z, float Scale = 1.f) { return FTransform(FQuat::Identity, FVector(X, Y, Z), FVector(Scale)); }

	TCHAR RollLook(FRandomStream& Dice) { return static_cast<TCHAR>(TEXT('A') + Dice.RandHelper(3)); }

	const FLinearColor Milk(0.78f, 0.86f, 0.9f);

	// Where the last pearl of a dream was left. One floor has one.
	struct FGift
	{
		TWeakObjectPtr<UWorld> World;
		int32 Seed = 0;
		int32 Floor = 0;
	};
	FGift LastGift;

	struct FShell
	{
		TWeakObjectPtr<AGloamFoe> Foe;
		TWeakObjectPtr<UStaticMeshComponent> Look;
		FTimerHandle Timer;
		float Left = 0.f;
	};
	TArray<FShell> Shells;

	FShell* ShellOf(const AGloamFoe& Foe)
	{
		return Shells.FindByPredicate([&Foe](const FShell& Each) { return Each.Foe.Get() == &Foe; });
	}
}

// ---------------------------------------------------------------- Rules

EGloamRarity GloamMawFolk::OneBetter(EGloamRarity Rarity)
{
	EGloamRarity Best = Rarity == EGloamRarity::Matched ? EGloamRarity::Storied : Rarity;     // a piece of a set needs a set
	int32 BestRank = MAX_int32;
	for (int32 i = 0; i < GloamCount<EGloamRarity>(); ++i)
	{
		const EGloamRarity Each = static_cast<EGloamRarity>(i);
		const int32 Rank = GloamRarityRank(Each);
		if (Each == EGloamRarity::Matched || Rank <= GloamRarityRank(Rarity) || Rank >= BestRank) { continue; }
		Best = Each;
		BestRank = Rank;
	}
	return Best;
}

FGloamItem GloamMawFolk::Pearl(int32 FloorSeed, int32 Floor)
{
	const int32 Level = FMath::Max(Floor, 1);
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(FloorSeed), 0x50ea12u + static_cast<uint32>(Level))));
	const EGloamRarity Rarity = OneBetter(GloamRules::RollRarity(Rng, Level, 0.f));
	const EGloamSlot Slot = Rng.FRand() < 0.5f ? EGloamSlot::Amulet : EGloamSlot::RingLeft;    // a pearl is worn at the neck or on a finger
	return GloamRules::RollItem(Rng, Level, Rarity, Slot);
}

float GloamMawFolk::ShellTakes(float& Shell, float Amount, bool bVolt)
{
	if (Shell <= 0.f || Amount <= 0.f) { return Amount; }
	if (bVolt)
	{
		Shell = 0.f;                                    // it bursts at once and has not held anything
		return Amount;
	}
	const float Held = FMath::Min(Shell, Amount);
	Shell -= Held;
	return Amount - Held;
}

// ---------------------------------------------------------------- Nacre

void GloamNacre::Forget(AGloamFoe& Foe)
{
	using namespace GloamMawFolkLocal;
	for (int32 i = Shells.Num() - 1; i >= 0; --i)
	{
		const AGloamFoe* Whose = Shells[i].Foe.Get();
		if (Whose && Whose != &Foe) { continue; }
		if (UStaticMeshComponent* Look = Shells[i].Look.Get()) { Look->DestroyComponent(); }
		if (Whose && Whose->GetWorld()) { Whose->GetWorld()->GetTimerManager().ClearTimer(Shells[i].Timer); }
		Shells.RemoveAtSwap(i);
	}
}

void GloamNacre::Give(AGloamFoe& Foe, float Amount, float Seconds)
{
	using namespace GloamMawFolkLocal;
	Forget(Foe);
	UWorld* World = Foe.GetWorld();
	if (!World || !Foe.IsUp() || Amount <= 0.f || Seconds <= 0.f) { return; }
	FShell& Mine = Shells.AddDefaulted_GetRef();
	Mine.Foe = &Foe;
	Mine.Left = Amount;
	if (UStaticMeshComponent* Look = GloamFolk4::Loose(Foe, TEXT("SM_Digger_NacreShell"), TEXT("SM_FxShell")))
	{
		// Drawn 100 wide and 120 high with its pivot on the floor; the old bubble has it in the middle.
		const float Half = Foe.GetSimpleCollisionHalfHeight();
		const bool bNew = GloamFolk4::HasArt(&Foe, TEXT("SM_Digger_NacreShell"));
		const FVector Base = Look->GetRelativeScale3D();
		Look->SetUsingAbsoluteLocation(false);
		Look->SetUsingAbsoluteRotation(false);
		Look->SetRelativeLocation(FVector(0.0, 0.0, bNew ? -Half : 0.0));
		Look->SetWorldScale3D(Base * FVector(Foe.GetSimpleCollisionRadius() * 2.7f / 100.f, Foe.GetSimpleCollisionRadius() * 2.7f / 100.f, Half * 2.15f / (bNew ? 120.f : 100.f)));
		Look->SetVisibility(true);
		Mine.Look = Look;
	}
	const TWeakObjectPtr<AGloamFoe> Whose(&Foe);
	World->GetTimerManager().SetTimer(Mine.Timer, FTimerDelegate::CreateLambda([Whose]()
	{
		if (AGloamFoe* There = Whose.Get()) { GloamNacre::Forget(*There); }
	}), Seconds, false);
}

bool GloamNacre::Has(const AGloamFoe& Foe) { return GloamMawFolkLocal::ShellOf(Foe) != nullptr; }

float GloamNacre::Weigh(AGloamFoe& Foe, const FGloamHit& Hit, float Amount)
{
	using namespace GloamMawFolkLocal;
	if (Shells.Num() == 0) { return Amount; }
	FShell* Mine = ShellOf(Foe);
	if (!Mine) { return Amount; }
	const float Rest = GloamMawFolk::ShellTakes(Mine->Left, Amount, Hit.Element == EGloamElement::Volt);
	const bool bBroken = Mine->Left <= 0.f;
	const FVector At = Foe.GetActorLocation();
	if (UGloamFx* Fx = UGloamFx::Get(&Foe))
	{
		if (bBroken)
		{
			Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 26, 380.f, 1.f, 1.2f, Milk);
			Fx->Cue(EGloamCue::SmashGlass, At, 1.2f);
		}
		else if (Hit.bStatus)
		{
			Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 5, 200.f, 0.8f, 0.8f, Milk);
			Fx->Cue(EGloamCue::GuardHit, At, 1.5f);
		}
	}
	if (bBroken) { Forget(Foe); }
	return Rest;
}

// ---------------------------------------------------------------- Cling Lamprey

AGloamClingLamprey::AGloamClingLamprey(const FObjectInitializer& Init) : Super(Init) { FarLimit = 260.f; }

void AGloamClingLamprey::BuildBody()
{
	using namespace GloamMawFolkLocal;
	using namespace GloamFolk4;
	const TCHAR V = RollLook(Dice);
	RoundWay = Dice.FRand() < 0.5f ? 1.f : -1.f;
	ClingTurn = Dice.FRandRange(0.f, 360.f);
	Puppet->SetGait(EGloamGait::Crawl, 120.f, Row.Speed);
	Puppet->Style.Loose = 0.05f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(16.f, 0.f, 24.f));
	Piece(*Puppet, TEXT("Body"), Look(TEXT("SM_Lamprey_Body"), V), false, TEXT("SM_EelBody"), Put(0.f, 0.f, 0.f, 0.9f));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(16.f, 0.f, 2.f));
	Piece(*Puppet, TEXT("Head"), Look(TEXT("SM_Lamprey_Head"), V), false, TEXT("SM_EelHead"), Put(8.f, 0.f, 0.f, 0.7f));
	Puppet->AddJoint(TEXT("Mouth"), TEXT("Head"), FVector(20.f, 0.f, 0.f));
	Piece(*Puppet, TEXT("Mouth"), Look(TEXT("SM_Lamprey_Mouth"), V), false, TEXT("SM_EelFrill"), Put(6.f, 0.f, 0.f, 0.42f));
	Puppet->AddJoint(TEXT("Eye"), TEXT("Head"), FVector(5.f, 0.f, 13.f));
	Piece(*Puppet, TEXT("Eye"), Look(TEXT("SM_Lamprey_Eye"), V), false, TEXT("SM_WarmMote"), Put(0.f, 0.f, 0.f, 0.35f));
	for (const float Right : { -1.f, 1.f })
	{
		const FName Fin = Right < 0.f ? TEXT("FinL") : TEXT("FinR");
		Puppet->AddJoint(Fin, TEXT("Body"), FVector(0.f, 11.f * Right, 0.f));
		Piece(*Puppet, Fin, Look(TEXT("SM_Lamprey_Fin"), V), Right < 0.f, TEXT("SM_EeletFin"), Put(0.f, 8.f, 0.f, 1.3f));
	}
	Puppet->AddJoint(TEXT("Spine1"), TEXT("Body"), FVector(-16.f, 0.f, 0.f));
	Piece(*Puppet, TEXT("Spine1"), Look(TEXT("SM_Lamprey_Mid"), V), false, TEXT("SM_EelSlim"), Put(-16.f, 0.f, 0.f, 0.85f));
	Puppet->AddSpring(TEXT("Spine1"), FVector(-28.f, 0.f, 0.f), 95.f, 9.f, 21.f);
	Puppet->AddJoint(TEXT("Spine2"), TEXT("Spine1"), FVector(-28.f, 0.f, 0.f));
	if (HasArt(this, Look(TEXT("SM_Lamprey_Mid"), V))) { Puppet->AddPiece(TEXT("Spine2"), Look(TEXT("SM_Lamprey_Mid"), V), Put(0.f, 0.f, 0.f, 0.82f)); }
	else { Puppet->AddPiece(TEXT("Spine2"), TEXT("SM_EelSlim"), Put(-13.f, 0.f, 0.f, 0.68f)); }
	Puppet->AddSpring(TEXT("Spine2"), FVector(-28.f, 0.f, 0.f), 95.f, 9.f, 21.f);
	Puppet->AddJoint(TEXT("Spine3"), TEXT("Spine2"), FVector(-23.f, 0.f, 0.f));
	Piece(*Puppet, TEXT("Spine3"), Look(TEXT("SM_Lamprey_Tail"), V), false, TEXT("SM_EelTail"), Put(-20.f, 0.f, 0.f, 0.7f));
	Puppet->AddSpring(TEXT("Spine3"), FVector(-44.f, 0.f, 0.f), 95.f, 9.f, 21.f);
	ShowMouth(0.6f);
}

void AGloamClingLamprey::ShowMouth(float Wide)
{
	if (USceneComponent* Mouth = Puppet->FindJoint(TEXT("Mouth"))) { Mouth->SetRelativeScale3D(FVector(1.f, Wide, Wide)); }
}

bool AGloamClingLamprey::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	using namespace GloamMawFolkLocal;
	if (!bClear || Distance > LampreyReach || !Target) { return false; }
	Out.bFaceTravel = false;
	Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, LampreyRing, RoundWay);
	Out.Pace = 0.75f;
	return true;
}

bool AGloamClingLamprey::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamMawFolkLocal;
	if (!bClear || Distance > LeapReach || Distance < 90.f) { return false; }
	const AGloamWizard* Hero = GetHeroUp();
	if (Hero && GloamHeroBonds::NumClinging(*Hero) >= GloamHeroBonds::MostClinging) { return false; }     // no room left on him
	Out.Id = Leaping;
	Out.Windup = Unhurried(LeapCrouch, LeapLeast - LeapFlight);
	Out.Strike = Unhurried(LeapFlight, LeapFlight);
	Out.Recover = 0.35f;
	Out.Cooldown = Dice.FRandRange(1.6f, 3.f);
	Out.TurnRate = 540.f;
	Out.bToken = true;
	return true;
}

void AGloamClingLamprey::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamMawFolkLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode) { AimPoint = Mode->ClampToFloor(Feet(), AimPoint); }
	// One mark for the crouch and the flight: where it goes out, the lamprey comes down.
	Mark.Circle(*this, AimPoint, LeapRadius, Move.Windup + Move.Strike);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	ShowMouth(1.3f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.7f); }
}

void AGloamClingLamprey::StrikeBegan(const FGloamFoeMove& Move)
{
	LeapFrom = GetActorLocation();
	Flown = 0.f;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Puppet->Play(EGloamPose::Strike, FMath::Max(Move.Strike, 0.3f));
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Splash, Feet() + FVector(0.0, 0.0, 8.0), FVector::UpVector, 8, 240.f, 0.7f, 1.f, FLinearColor(0.5f, 0.62f, 0.6f));
		Fx->Cue(EGloamCue::HookThrow, GetActorLocation(), 1.6f);
	}
}

void AGloamClingLamprey::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamMawFolkLocal;
	const float Share = FMath::Clamp(Elapsed / FMath::Max(Move.Strike, 0.1f), 0.f, 1.f);
	const FVector Whole = AimPoint - LeapFrom;
	Glide(this, FVector(Whole.X, Whole.Y, 0.0) * FMath::Max(Share - Flown, 0.f), true);
	Flown = Share;
	Puppet->SetLift(4.f * LeapHigh * Share * (1.f - Share));
}

void AGloamClingLamprey::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	using namespace GloamMawFolkLocal;
	Puppet->SetLift(0.f);
	if (ClingLeft <= 0.f && IsUp()) { GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }
	ShowMouth(0.6f);
	if (bCut)
	{
		Mark.Cancel(this);
		return;
	}
	Mark.Left = 0.f;                                    // it has gone out by itself
	AGloamWizard* Hero = GetHeroUp();
	const float Taken = StrikeCircle(AimPoint, LeapRadius, MakeHit(0.8f, EGloamElement::Brine));
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Splash, AimPoint + FVector(0.0, 0.0, 10.0), FVector::UpVector, 12, 260.f, 0.9f, 1.f, FLinearColor(0.45f, 0.6f, 0.58f));
		Fx->Cue(EGloamCue::FoeStrike, AimPoint, 1.6f);
	}
	// Whoever wards the blow off is not held. A miss, and it lies on its back.
	const double Far = Hero ? FVector::Dist2D(FeetOf(Hero), AimPoint) : UE_BIG_NUMBER;
	if (Hero && Taken > 0.f && Far < LeapRadius + 60.f && GloamHeroBonds::Cling(*Hero, *this)) { TakeHold(*Hero); }
	else if (Taken <= 0.f) { LieOnBack(BackSeconds); }
}

void AGloamClingLamprey::TakeHold(AGloamWizard& Hero)
{
	ClingLeft = GloamMawFolk::ClingSeconds;
	ClingBeat = 1.f;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetCharacterMovement()->DisableMovement();
	ClingTurn = static_cast<float>(FacingTo(Hero.GetActorLocation()).Rotation().Yaw) + 180.f;
	ShowMouth(1.3f);
	FGloamFoeHand::Say(*this, EGloamVoice::Attack);
}

void AGloamClingLamprey::LetLoose(bool bOnBack)
{
	if (ClingLeft <= 0.f) { return; }
	ClingLeft = 0.f;
	GloamHeroBonds::LetGo(*this);
	Puppet->SetLift(0.f);
	Puppet->SetTurn(FRotator::ZeroRotator);
	ShowMouth(0.6f);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector From = Feet();
	const FVector Out = GloamFoeTools::Way(ClingTurn);
	FVector There = Mode ? Mode->ClampToFloor(From - Out * 30.0, From + Out * 110.0) : From + Out * 110.0;
	There.Z = GetActorLocation().Z;
	SetActorLocation(There);
	if (!IsUp()) { return; }
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	if (bOnBack) { LieOnBack(GloamMawFolk::BackSeconds); }
}

void AGloamClingLamprey::LieOnBack(float Seconds)
{
	BackLeft = Seconds;
	if (AGloamBrain* Brain = GetBrain()) { Brain->Urge(Seconds + 0.6f); }
	Puppet->SetTurn(FRotator(0.f, 0.f, 180.f));
	Puppet->Play(EGloamPose::Stagger, Seconds);
}

void AGloamClingLamprey::AwakeTick(float DeltaTime)
{
	Mark.Step(DeltaTime, this);
	if (BackLeft > 0.f)
	{
		BackLeft -= DeltaTime;
		if (BackLeft <= 0.f) { Puppet->SetTurn(FRotator::ZeroRotator); }
	}
	if (ClingLeft <= 0.f) { return; }
	AGloamWizard* Hero = GetHeroUp();
	const AGloamBrain* Brain = GetBrain();
	ClingLeft = FMath::Max(ClingLeft - DeltaTime, 0.001f);
	if (!Hero || (Brain && Brain->GetMind() == EGloamMind::Stagger))
	{
		LetLoose(true);
		return;
	}
	if (ClingLeft <= 0.01f)
	{
		LetLoose(false);
		return;
	}
	// It hangs on his side and swings a little, so that one sees it from every direction.
	ClingTurn = FMath::Fmod(ClingTurn + 40.f * DeltaTime, 360.f);
	const FVector Side = GloamFoeTools::Way(ClingTurn);
	FVector There = Hero->GetActorLocation() + Side * (Hero->GetSimpleCollisionRadius() + 12.0);
	There.Z = Hero->GetActorLocation().Z - Hero->GetSimpleCollisionHalfHeight() + GetSimpleCollisionHalfHeight();
	SetActorLocationAndRotation(There, (-Side).Rotation());
	Puppet->SetLift(52.f);
	Puppet->SetTurn(FRotator(24.f, 0.f, 10.f * FMath::Sin(ClingLeft * 9.f)));
	ClingBeat -= DeltaTime;
	if (ClingBeat > 0.f) { return; }
	ClingBeat = 1.f;
	FGloamHit Bite = MakeHit(GloamMawFolk::ClingBite, EGloamElement::Brine);
	Bite.bStatus = false;                               // it nibbles: no chill, no flinch
	StrikeOne(Hero, Bite);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 2.f); }
}

float AGloamClingLamprey::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const float Amount = Super::FilterHit(Hit, Causer);
	return BackLeft > 0.f && Amount > 0.f ? Amount * 1.25f : Amount;
}

void AGloamClingLamprey::DozedOff()
{
	Mark.Cancel(this);
	LetLoose(false);
}

void AGloamClingLamprey::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	Mark.Cancel(this);
	LetLoose(false);
	Super::Fall(Causer);
}

void AGloamClingLamprey::EndPlay(const EEndPlayReason::Type Reason)
{
	Mark.Cancel(this);
	GloamHeroBonds::LetGo(*this);
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Pearl Digger

AGloamPearlDigger::AGloamPearlDigger(const FObjectInitializer& Init) : Super(Init)
{
	NearLimit = 230.f;
	FarLimit = 560.f;
}

void AGloamPearlDigger::BuildBody()
{
	using namespace GloamMawFolkLocal;
	using namespace GloamFolk4;
	const TCHAR V = RollLook(Dice);
	Puppet->SetGait(EGloamGait::Walk, 145.f, Row.Speed);
	Puppet->Style.FootWeight = 0.3f;
	Puppet->Style.Loose = 0.2f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 84.f));
	Piece(*Puppet, TEXT("Body"), Look(TEXT("SM_Digger_Body"), V), false, TEXT("SM_DiverBody"), Put(0.f, 0.f, -8.f, 0.95f));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(12.f, 0.f, 59.f));
	Piece(*Puppet, TEXT("Head"), Look(TEXT("SM_Digger_Head"), V), false, TEXT("SM_DiverHelm"), Put(0.f, 0.f, -2.f, 0.85f));
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Leg = bLeft ? TEXT("LegL") : TEXT("LegR");
		const FName Knee = bLeft ? TEXT("KneeL") : TEXT("KneeR");
		const FName Foot = bLeft ? TEXT("FootL") : TEXT("FootR");
		const FName Arm = bLeft ? TEXT("ArmL") : TEXT("ArmR");
		const FName Fore = bLeft ? TEXT("ForeL") : TEXT("ForeR");
		Puppet->AddJoint(Leg, TEXT("Body"), FVector(0.f, 13.f * Right, -2.f), FRotator(9.f, 0.f, 0.f));
		Piece(*Puppet, Leg, TEXT("SM_Digger_Thigh"), bLeft, TEXT("SM_UsherThigh"), Put(0.f, 0.f, 0.f, 0.85f));
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, -37.f), FRotator(-16.f, 0.f, 0.f));
		Piece(*Puppet, Knee, TEXT("SM_Digger_Shin"), bLeft, TEXT("SM_UsherShin"), Put(0.f, 0.f, 0.f, 0.95f));
		if (HasArt(this, TEXT("SM_Digger_Boot")))
		{
			Puppet->AddJoint(Foot, Knee, FVector(0.f, 0.f, -35.f), FRotator(7.f, 0.f, 0.f));
			Puppet->AddPart(Foot, TEXT("SM_Digger_Boot"), bLeft);
		}
		Puppet->AddJoint(Arm, TEXT("Body"), FVector(4.f, 26.f * Right, 48.f), FRotator(bLeft ? 12.f : 20.f, 0.f, 0.f));
		Piece(*Puppet, Arm, Look(TEXT("SM_Digger_Arm"), V), bLeft, TEXT("SM_UsherArm"), Put(0.f, 0.f, 0.f, 0.4f));
		Puppet->AddJoint(Fore, Arm, FVector(0.f, 0.f, -29.f), FRotator(bLeft ? 40.f : 55.f, 0.f, 0.f));
		// The right fist holds the tool, the left hand is open.
		Piece(*Puppet, Fore, Look(bLeft ? TEXT("SM_Digger_Free") : TEXT("SM_Digger_Fore"), V), bLeft, TEXT("SM_UsherArm"), Put(0.f, 0.f, 0.f, 0.42f));
	}
	Puppet->AddJoint(TEXT("Tool"), TEXT("ForeR"), FVector(2.f, 0.f, -31.f), FRotator(-75.f, 0.f, 0.f));
	Piece(*Puppet, TEXT("Tool"), Look(TEXT("SM_Digger_Tool"), V), false, TEXT("SM_BailiffClub"), FTransform(FRotator(-90.f, 0.f, 0.f), FVector(24.f, 0.f, 0.f), FVector(0.9f)));
	Puppet->AddJoint(TEXT("HangSack"), TEXT("Body"), FVector(-17.f, 0.f, 42.f));
	Piece(*Puppet, TEXT("HangSack"), Look(TEXT("SM_Digger_Sack"), V), false, TEXT("SM_KelpHaunch"), FTransform(FQuat::Identity, FVector(-12.f, 0.f, -20.f), FVector(0.5f, 1.1f, 1.1f)));
	Puppet->AddSpring(TEXT("HangSack"), FVector(-14.f, 0.f, -40.f), 70.f, 7.f, 2.f);
	Puppet->AddJoint(TEXT("HangApron"), TEXT("Body"), FVector(15.f, 0.f, -4.f));
	Puppet->AddPart(TEXT("HangApron"), Look(TEXT("SM_Digger_Apron"), V));
	Stone = Loose(*this, TEXT("SM_Digger_Stone"), TEXT("SM_WarmMote"));
	Hump = Loose(*this, TEXT("SM_Digger_Hump"), TEXT("SM_Kelp_Clutter"));
	DiveRest = Dice.FRandRange(2.5f, 5.f);
}

// Whoever fights beside it and wears no shell yet: the one that is hurt worst.
AGloamFoe* AGloamPearlDigger::FindPatient() const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return nullptr; }
	AGloamFoe* Best = nullptr;
	float BestShare = 2.f;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Other = Entry.Get();
		if (!Other || Other == this || !Other->IsUp() || !Other->IsAwake() || Other->IsBoss() || Other->IsBuried() || Other->IsUnaware() || Other->GetKind() == EGloamFoeKind::PearlDigger) { continue; }
		if (FVector::DistSquared2D(GetActorLocation(), Other->GetActorLocation()) > FMath::Square(static_cast<double>(GloamMawFolkLocal::NacreReach)) || GloamNacre::Has(*Other)) { continue; }
		const float Share = Other->HealthFraction();
		if (Share < BestShare)
		{
			BestShare = Share;
			Best = Other;
		}
	}
	return Best;
}

bool AGloamPearlDigger::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamMawFolkLocal;
	if (NacreRest <= 0.f)
	{
		NacreRest = 1.f;                                // it does not look round five times a second
		Patient = FindPatient();
		if (Patient.IsValid())
		{
			Out.Id = Coating;
			Out.Windup = CoatSeconds;
			Out.Strike = 0.15f;
			Out.Recover = 0.4f;
			Out.Cooldown = 0.8f;
			return true;
		}
	}
	if (!bClear) { return false; }
	if (DiveRest <= 0.f && Distance < 700.f)
	{
		Out.Id = Diving;
		Out.Windup = Unhurried(DiveSeconds, DiveSeconds);
		Out.Strike = Unhurried(HumpSeconds + RiseWarning + 0.6f, HumpSeconds + RiseWarning + 0.6f);     // it ends by itself
		Out.Recover = 1.1f;
		Out.Cooldown = Dice.FRandRange(0.8f, 1.6f);
		Out.bToken = true;
		return true;
	}
	if (Distance > 160.f && Distance < 850.f && !bStoneFlies)
	{
		Out.Id = Lobbing;
		Out.Windup = LobSwing;
		Out.Strike = 0.2f;
		Out.Recover = 0.7f;
		Out.Cooldown = Dice.FRandRange(1.4f, 2.4f);
		Out.TurnRate = 300.f;
		return true;
	}
	return false;
}

void AGloamPearlDigger::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamMawFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	switch (Move.Id)
	{
	case Lobbing:
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		StoneTo = Mode ? Mode->ClampToFloor(Feet(), AimPoint) : AimPoint;
		LobMark.Circle(*this, StoneTo, LobRadius, Move.Windup + LobFlight);
		if (Fx) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.75f); }
		break;
	}
	case Diving:
		DiveRest = Dice.FRandRange(6.f, 9.f);
		if (Fx)
		{
			Fx->Cue(EGloamCue::HazardWarn, GetActorLocation(), 0.8f);
			Fx->Motes(EGloamMote::Dust, Feet() + FVector(0.0, 0.0, 6.0), FVector::UpVector, 20, 260.f, 0.8f, 1.5f, FLinearColor(0.6f, 0.45f, 0.42f));
		}
		break;
	default:
		if (Fx && Patient.IsValid())
		{
			// One sees who is meant before it happens: a blow that staggers the digger stops it.
			Fx->Beam(GetActorLocation() + FVector(0.0, 0.0, 30.0), Patient->GetActorLocation(), 8.f, Move.Windup, EGloamElement::Brine);
			Fx->Cue(EGloamCue::WardCast, GetActorLocation(), 0.8f);
		}
		break;
	}
}

void AGloamPearlDigger::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamMawFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	Puppet->Play(EGloamPose::Strike, 0.4f);
	switch (Move.Id)
	{
	case Lobbing:
		bStoneFlies = true;
		LobTotal = FMath::Max(LobMark.Left, 0.1f);
		StoneFrom = GetActorLocation() + GetActorForwardVector() * 40.0 + FVector(0.0, 0.0, 50.0);
		if (Stone)
		{
			Stone->SetWorldLocation(StoneFrom);
			Stone->SetVisibility(true);
		}
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.8f); }
		break;
	case Diving:
		bUnder = true;
		Follow = 0.f;
		HumpBeat = 0.f;
		Bury(true);
		if (Hump)
		{
			Hump->SetWorldLocation(Feet());
			Hump->SetVisibility(true);
		}
		if (Fx) { Fx->Cue(EGloamCue::DoorGrind, GetActorLocation(), 0.7f); }
		break;
	default:
		if (AGloamFoe* Other = Patient.Get())
		{
			if (!Other->IsUp()) { break; }
			GloamNacre::Give(*Other, Other->GetMaxHealth() * NacreShare, NacreSeconds);
			NacreRest = 9.f;
			if (Fx)
			{
				Fx->Ring(FeetOf(Other), 110.f, 0.3f, EGloamElement::Brine);
				Fx->Motes(EGloamMote::Glint, Other->GetActorLocation(), FVector::UpVector, 16, 180.f, 0.9f, 1.1f, Milk);
				Fx->Cue(EGloamCue::GuardUp, Other->GetActorLocation(), 1.4f);
			}
		}
		break;
	}
}

void AGloamPearlDigger::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamMawFolkLocal;
	if (Move.Id != Diving || !bUnder) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Here = Feet();
	HumpBeat -= DeltaTime;
	if (HumpBeat <= 0.f)
	{
		HumpBeat = 0.12f;
		if (Fx) { Fx->Motes(EGloamMote::Dust, Here + FVector(0.0, 0.0, 14.0), FVector::UpVector, 4, 170.f, 0.8f, 1.2f, FLinearColor(0.6f, 0.42f, 0.4f)); }
	}
	if (Hump) { Hump->SetWorldLocationAndRotation(Here, FRotator(0.f, static_cast<float>(GetActorRotation().Yaw), 3.f * FMath::Sin(Elapsed * 26.f))); }
	if (RiseMark.IsOn())
	{
		if (!RiseMark.Step(DeltaTime, this)) { return; }
		GloamPackTrial::Report(*this, Move, TEXT("emerge"), 1);
		const FVector At = RiseMark.At;
		ComeUp();
		if (Fx)
		{
			Fx->Ring(At, RiseRadius, 0.25f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Chip, At + FVector(0.0, 0.0, 10.0), FVector::UpVector, 22, 420.f, 0.8f, 1.4f, FLinearColor(0.62f, 0.45f, 0.42f));
			Fx->Cue(EGloamCue::HazardHit, At, 0.8f);
		}
		StrikeCircle(At, RiseRadius, MakeHit(1.25f, EGloamElement::Force, 300.f));
		if (AGloamBrain* Brain = GetBrain()) { Brain->EndStrike(); }
		return;
	}
	Follow += DeltaTime;
	const AActor* Target = TargetActor();
	const double Far = Target ? FVector::Dist2D(Here, Target->GetActorLocation()) : 0.0;
	if (Far > 45.0 && Follow < HumpSeconds)
	{
		const FVector Way = FacingTo(Target->GetActorLocation());
		SetActorRotation(Way.Rotation());
		Glide(this, Way * FMath::Min(static_cast<double>(HumpSpeed * SpeedFactor() * FMath::Min(DeltaTime, 0.05f)), Far), true);
		return;
	}
	if (Follow < 0.35f) { return; }                     // even right beside him it takes a breath first
	RiseMark.Circle(*this, Feet(), RiseRadius, RiseWarning);
	GloamPackTrial::Report(*this, Move, TEXT("rise"), 1);
	if (Fx) { Fx->Cue(EGloamCue::HazardWarn, Here, 1.1f); }
}

void AGloamPearlDigger::ComeUp()
{
	if (!bUnder) { return; }
	bUnder = false;
	Bury(false);
	if (Hump) { Hump->SetVisibility(false); }
	Puppet->Play(EGloamPose::Strike, 0.45f);
}

void AGloamPearlDigger::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	using namespace GloamMawFolkLocal;
	RiseMark.Cancel(this);
	ComeUp();
	if (Move.Id == Lobbing && bCut && !bStoneFlies) { LobMark.Cancel(this); }      // it never left the shovel
}

void AGloamPearlDigger::AwakeTick(float DeltaTime)
{
	using namespace GloamMawFolkLocal;
	DiveRest = FMath::Max(DiveRest - DeltaTime, 0.f);
	NacreRest = FMath::Max(NacreRest - DeltaTime, 0.f);
	if (!LobMark.IsOn()) { return; }
	const bool bDown = LobMark.Step(DeltaTime, this);
	if (!bStoneFlies) { return; }
	if (!bDown)
	{
		const float Share = 1.f - LobMark.Left / LobTotal;
		if (Stone) { Stone->SetWorldLocationAndRotation(GloamFolk4::OnCurve(StoneFrom, StoneTo + FVector(0.0, 0.0, StoneWide), Share, 240.f), FRotator(Share * -500.f, 0.f, Share * 90.f)); }
		return;
	}
	bStoneFlies = false;
	if (Stone) { Stone->SetVisibility(false); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(StoneTo, LobRadius, 0.22f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Dust, StoneTo + FVector(0.0, 0.0, 8.0), FVector::UpVector, 14, 280.f, 0.9f, 1.4f);
		Fx->Cue(EGloamCue::HazardHit, StoneTo, 1.1f);
	}
	StrikeCircle(StoneTo, LobRadius, MakeHit(1.f, EGloamElement::Force, 240.f), false);
	AGloamStomachStone::Leave(*this, StoneTo);
}

void AGloamPearlDigger::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	LobMark.Cancel(this);
	bStoneFlies = false;
	if (Stone) { Stone->SetVisibility(false); }
	Super::Fall(Causer);
}

void AGloamPearlDigger::EndPlay(const EEndPlayReason::Type Reason)
{
	LobMark.Cancel(this);
	RiseMark.Cancel(this);
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Stomach stone

AGloamStomachStone::AGloamStomachStone()
{
	PrimaryActorTick.bCanEverTick = true;
	Look = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Look"));
	SetRootComponent(Look);
	Look->SetMobility(EComponentMobility::Movable);
	Look->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

int32 AGloamStomachStone::Count(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	int32 Many = 0;
	if (World) { for (TActorIterator<AGloamStomachStone> It(World); It; ++It) { ++Many; } }
	return Many;
}

AGloamStomachStone* AGloamStomachStone::Leave(AGloamFoe& By, const FVector& At)
{
	using namespace GloamMawFolkLocal;
	UWorld* World = By.GetWorld();
	const AGloamGameMode* Mode = AGloamGameMode::Get(&By);
	if (!World || (Mode && !Mode->IsWalkable(At))) { return nullptr; }
	AGloamStomachStone* Oldest = nullptr;
	int32 Many = 0;
	for (TActorIterator<AGloamStomachStone> It(World); It; ++It)
	{
		++Many;
		if (!Oldest || It->Age > Oldest->Age) { Oldest = *It; }
	}
	if (Many >= MostStones && Oldest) { Oldest->Break(); }

	FActorSpawnParameters How;
	How.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	How.ObjectFlags |= RF_Transient;
	const FVector Middle = At + FVector(0.0, 0.0, StoneWide);
	AGloamStomachStone* Made = World->SpawnActor<AGloamStomachStone>(AGloamStomachStone::StaticClass(), FTransform(Middle), How);
	if (!Made) { return nullptr; }
	Made->Floor = By.GetSpawn().Floor;
	const bool bNew = GloamFolk4::HasArt(&By, TEXT("SM_Digger_Stone"));
	if (UGloamAssets* Assets = UGloamAssets::Get(&By)) { Assets->Dress(Made->Look, bNew ? TEXT("SM_Digger_Stone") : TEXT("SM_WarmMote")); }
	// Dress seats the mesh; the root has to go back to where the stone lies.
	Made->SetActorLocation(Middle);
	if (!bNew) { Made->SetActorScale3D(Made->GetActorScale3D() * 1.8); }
	return Made;
}

int32 AGloamStomachStone::Blow(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach, AActor* Causer)
{
	using namespace GloamMawFolkLocal;
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGloamCreature* Who = ::Cast<AGloamCreature>(Causer);
	if (!World || !GloamSides::IsHeroSide(Who)) { return 0; }
	int32 Moved = 0;
	for (TActorIterator<AGloamStomachStone> It(World); It; ++It)
	{
		AGloamStomachStone* Each = *It;
		if (Each->RollLeft > 0.f || Each->IsActorBeingDestroyed()) { continue; }
		const FVector At = Each->GetActorLocation();
		if (FVector::DistSquared2D(FMath::ClosestPointOnSegment(FVector(At.X, At.Y, 0.0), FVector(From.X, From.Y, 0.0), FVector(To.X, To.Y, 0.0)), At) > FMath::Square(static_cast<double>(Reach + StoneWide))) { continue; }
		Each->Way = FVector(At.X - Who->GetActorLocation().X, At.Y - Who->GetActorLocation().Y, 0.0).GetSafeNormal(UE_SMALL_NUMBER, Who->GetActorForwardVector().GetSafeNormal2D());
		Each->RollLeft = StoneRolls;
		Each->Pusher = Causer;
		Each->Struck.Reset();
		++Moved;
		if (UGloamFx* Fx = UGloamFx::Get(Each)) { Fx->Cue(EGloamCue::BarrelRoll, At, 1.4f); }
	}
	return Moved;
}

void AGloamStomachStone::Tick(float DeltaTime)
{
	using namespace GloamMawFolkLocal;
	Super::Tick(DeltaTime);
	Age += DeltaTime;
	if (RollLeft <= 0.f)
	{
		if (Age > StoneSeconds) { Break(); }
		return;
	}
	const float Step = FMath::Min(StoneSpeed * FMath::Min(DeltaTime, 0.05f), RollLeft);
	RollLeft -= Step;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector Next = GetActorLocation() + Way * Step;
	if (Mode && !Mode->IsWalkable(Next + Way * StoneWide))
	{
		Break();
		return;
	}
	Turned += FMath::RadiansToDegrees(Step / StoneWide);
	const FVector Axis = FVector::CrossProduct(FVector::UpVector, Way);
	SetActorLocationAndRotation(Next, FQuat(Axis, FMath::DegreesToRadians(FMath::Fmod(Turned, 360.f))));
	if (Mode)
	{
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			AGloamFoe* Foe = Entry.Get();
			if (!Foe || !Foe->IsUp() || Foe->IsBuried() || Struck.Contains(Entry)) { continue; }
			if (FVector::DistSquared2D(Foe->GetActorLocation(), Next) > FMath::Square(static_cast<double>(StoneWide + 24.f + Foe->GetSimpleCollisionRadius()))) { continue; }
			Struck.Add(Entry);
			FGloamHit Hit;
			Hit.Amount = StoneBlow * GloamRules::FoeHealthScale(Floor);
			Hit.Element = EGloamElement::Force;
			Hit.PushSpeed = 420.f;
			Hit.Origin = Next - Way * 40.0;
			Hit.bStagger = true;
			Foe->TakeHit(Hit, Pusher.Get());
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::MaulHit, Next, 1.2f); }
			break;                                      // the list may have changed; the others get their turn in the next picture
		}
	}
	if (RollLeft <= 0.f) { Break(); }
}

void AGloamStomachStone::Break()
{
	if (IsActorBeingDestroyed()) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Chip, GetActorLocation(), FVector::UpVector, 12, 260.f, 1.f, 1.1f, FLinearColor(0.75f, 0.68f, 0.62f));
		Fx->Cue(EGloamCue::SmashPot, GetActorLocation(), 0.8f);
	}
	Destroy();
}

void AGloamStomachStone::EndPlay(const EEndPlayReason::Type Reason)
{
	Struck.Reset();
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Dreamcalf

AGloamDreamcalf::AGloamDreamcalf(const FObjectInitializer& Init) : Super(Init) { FarLimit = 300.f; }

void AGloamDreamcalf::BuildBody()
{
	using namespace GloamMawFolkLocal;
	using namespace GloamFolk4;
	const TCHAR V = RollLook(Dice);
	RoundWay = Dice.FRand() < 0.5f ? 1.f : -1.f;
	Puppet->SetGait(EGloamGait::Walk, 120.f, FMath::Max(Row.Speed, 60.f));
	Puppet->Style.Breath = 1.5f;
	Puppet->Style.FootWeight = 0.25f;
	Puppet->Style.Loose = 0.f;
	Puppet->Style.HeadYaw = 40.f;

	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 88.f));
	Piece(*Puppet, TEXT("Body"), Look(TEXT("SM_Dreamcalf_Body"), V), false, TEXT("SM_KelpChest"), Put(0.f, 0.f, 0.f, 1.35f));
	Puppet->AddJoint(TEXT("Spine1"), TEXT("Body"), FVector(-10.f, 0.f, 1.f));
	Piece(*Puppet, TEXT("Spine1"), Look(TEXT("SM_Dreamcalf_Haunch"), V), false, TEXT("SM_KelpHaunch"), Put(-26.f, 0.f, 0.f, 1.35f));
	Puppet->AddSpring(TEXT("Spine1"), FVector(-50.f, 0.f, 0.f), 200.f, 17.f, 2.f);
	Puppet->AddJoint(TEXT("Neck"), TEXT("Body"), FVector(34.f, 0.f, 8.f), FRotator(14.f, 0.f, 0.f));
	Piece(*Puppet, TEXT("Neck"), Look(TEXT("SM_Dreamcalf_Neck"), V), false, TEXT("SM_KelpNeck"), Put(12.f, 0.f, 0.f, 0.95f));
	Puppet->AddJoint(TEXT("Head"), TEXT("Neck"), FVector(18.f, 0.f, 2.f), FRotator(-36.f, 0.f, 0.f));
	Piece(*Puppet, TEXT("Head"), Look(TEXT("SM_Dreamcalf_Head"), V), false, TEXT("SM_KelpHead"), Put(12.f, 0.f, 0.f, 0.95f));
	Puppet->AddJoint(TEXT("Jaw"), TEXT("Head"), FVector(3.f, 0.f, -8.f));
	Piece(*Puppet, TEXT("Jaw"), TEXT("SM_Dreamcalf_Jaw"), false, TEXT("SM_KelpJaw"), Put(12.f, 0.f, -3.f));
	if (HasArt(this, TEXT("SM_Dreamcalf_Lids")))
	{
		Puppet->AddJoint(TEXT("Lids"), TEXT("Head"), FVector::ZeroVector);
		Puppet->AddPart(TEXT("Lids"), TEXT("SM_Dreamcalf_Lids"));
	}
	for (const float Right : { -1.f, 1.f })
	{
		const FName Ear = Right < 0.f ? TEXT("FinL") : TEXT("FinR");
		Puppet->AddJoint(Ear, TEXT("Head"), FVector(-3.f, 15.f * Right, 4.f));
		Piece(*Puppet, Ear, Look(TEXT("SM_Dreamcalf_Ear"), V), Right < 0.f, TEXT("SM_EeletFin"), Put(-4.f, 10.f, -4.f, 1.4f));
		Puppet->AddSpring(Ear, FVector(-10.f, 16.f * Right, -34.f), 60.f, 6.f, 5.f);
	}
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bFront = i < 2;
		const float Right = (i == 0 || i == 3) ? -1.f : 1.f;
		const bool bLeft = Right < 0.f;
		const FName Leg(*FString::Printf(TEXT("Leg%d"), i + 1));
		const FName Knee(*FString::Printf(TEXT("Knee%d"), i + 1));
		const FName Foot(*FString::Printf(TEXT("Foot%d"), i + 1));
		if (bFront) { Puppet->AddJoint(Leg, TEXT("Body"), FVector(26.f, 15.f * Right, -14.f), FRotator(-8.f, 0.f, 0.f)); }
		else { Puppet->AddJoint(Leg, TEXT("Spine1"), FVector(-26.f, 15.f * Right, -15.6f), FRotator(16.f, 0.f, 0.f)); }
		Piece(*Puppet, Leg, bFront ? TEXT("SM_Dreamcalf_Arm") : TEXT("SM_Dreamcalf_Thigh"), bLeft, bFront ? TEXT("SM_KelpArm") : TEXT("SM_KelpThigh"), Put(0.f, 0.f, 0.f, 1.08f));
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, bFront ? -34.f : -35.f), FRotator(bFront ? 14.f : -30.f, 0.f, 0.f));
		Piece(*Puppet, Knee, bFront ? TEXT("SM_Dreamcalf_Fore") : TEXT("SM_Dreamcalf_Shank"), bLeft, bFront ? TEXT("SM_KelpFore") : TEXT("SM_KelpShank"));
		if (HasArt(this, TEXT("SM_Dreamcalf_Pad")))
		{
			Puppet->AddJoint(Foot, Knee, FVector(0.f, 0.f, -30.f), FRotator(bFront ? -6.f : 14.f, 0.f, 0.f));
			Puppet->AddPart(Foot, TEXT("SM_Dreamcalf_Pad"), bLeft);
		}
	}
	Puppet->AddJoint(TEXT("Tail1"), TEXT("Spine1"), FVector(-46.f, 0.f, 4.f), FRotator(24.f, 0.f, 0.f));
	Piece(*Puppet, TEXT("Tail1"), TEXT("SM_Dreamcalf_Tail"), false, TEXT("SM_KelpTail"), Put(-14.f, 0.f, 0.f));
	Puppet->AddJoint(TEXT("Tail2"), TEXT("Tail1"), FVector(-28.f, 0.f, 0.f), FRotator(-34.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("Tail2"), TEXT("SM_Dreamcalf_Fluke"));

	Shade = Loose(*this, TEXT("SM_FxDisc"));
	if (Shade)
	{
		Shade->SetCastShadow(false);
		if (Shade->GetStaticMesh() && Shade->GetMaterial(0)) { UGloamAssets::Paint(Shade->CreateDynamicMaterialInstance(0), FLinearColor(0.f, 0.f, 0.02f, 0.68f), 0.f); }
	}
	Home = Feet();
}

void AGloamDreamcalf::WokeUp()
{
	if (!bDreaming)
	{
		Super::WokeUp();
		return;
	}
	Home = Feet();
	FGloamFoeHand::WakeQuietly(*this, 1.0e6f);          // it goes on walking in its sleep, and calls nobody
}

float AGloamDreamcalf::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	if (bLying) { return -1.f; }                        // the dream is over, and so is the fight
	float Amount = Super::FilterHit(Hit, Causer);
	if (!bDreaming || Amount < 0.f) { return Amount; }
	// The blow that wakes it never fells it: that would skip the whole creature.
	bWantsUp = true;
	Hit.PushSpeed = 0.f;
	return LeaveOneHealth(Amount);
}

void AGloamDreamcalf::Startle()
{
	if (!bDreaming || bLying || bFallen) { return; }
	Rouse(true);
	bWantsUp = true;
}

void AGloamDreamcalf::ShowAwake()
{
	Puppet->SwapPart(TEXT("Lids"), NAME_None);
	if (USceneComponent* Neck = Puppet->FindJoint(TEXT("Neck"))) { Neck->SetRelativeRotation(FRotator(36.f, 0.f, 0.f)); }
	Puppet->SetGait(EGloamGait::Walk, 120.f, 260.f);
}

void AGloamDreamcalf::BecomeEcho(AGloamDreamcalf& Of)
{
	bDreaming = false;
	bWantsUp = false;
	bEcho = true;
	Truth = &Of;
	SetMaxHealth(Of.GetMaxHealth(), true);              // the bar over its head gives nothing away
	ShowAwake();
	// The one thing that tells them apart: these two throw no shadow.
	ForEachComponent<UPrimitiveComponent>(true, [](UPrimitiveComponent* Part) { Part->SetCastShadow(false); });
}

void AGloamDreamcalf::DreamOn(float DeltaTime)
{
	using namespace GloamMawFolkLocal;
	Puppet->ClearLook();
	MistLeft -= DeltaTime;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (MistLeft <= 0.f)
	{
		MistLeft = 0.5f;
		if (Fx) { Fx->Motes(EGloamMote::Steam, GetActorLocation() + GetActorForwardVector() * 70.0 + FVector(0.0, 0.0, 10.0), FVector::UpVector, 2, 40.f, 0.6f, 1.4f, Milk); }
	}
	const AGloamWizard* Hero = GetHeroUp();
	if (bLying)
	{
		LieLeft -= DeltaTime;
		if (LieLeft < 0.7f && !bGaveGift) { LeavePearl(); }
		if (LieLeft <= 0.f) { Vanish(); }
		return;
	}
	// In a sealed room it must be beaten like everybody else: the lid of the room wakes it.
	if (bWantsUp || (Spawn.bAwake && Hero && FVector::DistSquared2D(Hero->GetActorLocation(), GetActorLocation()) < FMath::Square(700.0)))
	{
		const float Each = FMath::Max(GetMaxHealth() * EchoHealth, 1.f);
		bDreaming = false;
		bWantsUp = false;
		SetMaxHealth(Each, true);
		ShowAwake();
		FGloamFoeHand::NextIdle(*this, 5.f);
		Say(EGloamVoice::Alert);
		if (Fx)
		{
			Fx->Burst(GetActorLocation(), 260.f, EGloamElement::Brine, 0.6f);
			Fx->Motes(EGloamMote::Steam, GetActorLocation(), FVector::UpVector, 40, 220.f, 1.f, 2.4f, Milk);
			Fx->Cue(EGloamCue::GutterOut, GetActorLocation(), 0.7f);
		}
		const FVector Side = GetActorRightVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::RightVector);
		for (int32 i = 1; i < Echoes; ++i)
		{
			AGloamFoe* Called = Summon(EGloamFoeKind::Dreamcalf, Feet() + Side * (i == 1 ? 210.0 : -210.0), EchoHealth);
			if (AGloamDreamcalf* Copy = ::Cast<AGloamDreamcalf>(Called))
			{
				Copy->BecomeEcho(*this);
				Copies.Add(Copy);
			}
		}
		if (AGloamBrain* Brain = GetBrain()) { Brain->Urge(1.2f); }
		return;
	}
	// Left in peace until the room is quiet, it lies down and leaves its dream there.
	LookLeft -= DeltaTime;
	if (LookLeft > 0.f) { return; }
	LookLeft = 0.5f;
	const bool bNear = Hero && FVector::DistSquared2D(Hero->GetActorLocation(), GetActorLocation()) < FMath::Square(900.0);
	// The marked beast of a hunt stays: gone without a fall, it would leave a goal nobody can reach.
	ClearFor = bNear && !Spawn.bNoRewards && !IsElite() && IsRoomClear() ? ClearFor + 0.5f : 0.f;
	if (ClearFor < 1.5f) { return; }
	bLying = true;
	LieLeft = LieSeconds;
	Puppet->SetSag(52.f);
	if (USceneComponent* Neck = Puppet->FindJoint(TEXT("Neck"))) { Neck->SetRelativeRotation(FRotator(-8.f, 0.f, 0.f)); }
	Say(EGloamVoice::Idle);
	if (Fx) { Fx->Cue(EGloamCue::WispChime, GetActorLocation(), 0.7f); }
}

bool AGloamDreamcalf::IsRoomClear() const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return false; }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Other = Entry.Get();
		if (!Other || Other == this || !Other->IsUp()) { continue; }
		const AGloamDreamcalf* Calf = Other->GetKind() == EGloamFoeKind::Dreamcalf ? ::Cast<AGloamDreamcalf>(Other) : nullptr;
		if (Calf && Calf->IsDreaming()) { continue; }
		if (FVector::DistSquared2D(Other->GetActorLocation(), GetActorLocation()) < FMath::Square(static_cast<double>(GloamMawFolkLocal::RoomWide))) { return false; }
	}
	return true;
}

void AGloamDreamcalf::LeavePearl()
{
	using namespace GloamMawFolkLocal;
	bGaveGift = true;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector At = Feet() + GetActorForwardVector() * 60.0;
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 24, 160.f, 0.8f, 1.4f, Milk); }
	if (LastGift.World.Get() == GetWorld() && LastGift.Seed == Info.Seed && LastGift.Floor == Info.Floor)
	{
		Mode->DropLoot(At, 1, 0.f);                     // the second one of a floor leaves something ordinary
		return;
	}
	LastGift.World = GetWorld();
	LastGift.Seed = Info.Seed;
	LastGift.Floor = Info.Floor;
	Mode->DropItem(Pearl(Info.Seed, Info.Floor), At);
}

void AGloamDreamcalf::Vanish()
{
	if (IsActorBeingDestroyed()) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Steam, GetActorLocation(), FVector::UpVector, 30, 160.f, 1.f, 2.2f, GloamMawFolkLocal::Milk);
		Fx->Cue(EGloamCue::SmokePuff, GetActorLocation(), 0.8f);
	}
	Destroy();
}

void AGloamDreamcalf::AwakeTick(float DeltaTime)
{
	SighRest = FMath::Max(SighRest - DeltaTime, 0.f);
	if (bDreaming)
	{
		DreamOn(DeltaTime);
		return;
	}
	if (bEcho)
	{
		const AGloamDreamcalf* Self = Truth.Get();
		if ((!Self || !Self->IsUp()) && GetLifeSpan() <= 0.f) { SetLifeSpan(0.05f); }         // the dreamer is gone. Not here in the middle of its own tick
		return;
	}
	GetCharacterMovement()->MaxWalkSpeed = FMath::Max(GetCharacterMovement()->MaxWalkSpeed, 260.f * TravelPace());      // it is quick only when it is awake
	if (!Shade) { return; }
	Shade->SetVisibility(true);
	Shade->SetWorldTransform(FTransform(FRotator(0.f, static_cast<float>(GetActorRotation().Yaw), 0.f), Feet() + FVector(0.0, 0.0, 3.0), FVector(1.7f, 1.05f, 0.4f)));
}

bool AGloamDreamcalf::MayRush() const
{
	const AGloamDreamcalf* Self = bEcho ? Truth.Get() : this;
	if (!Self) { return false; }
	if (Self != this && FGloamFoeHand::IsBusy(*Self)) { return false; }
	for (const TWeakObjectPtr<AGloamDreamcalf>& Entry : Self->Copies)
	{
		const AGloamDreamcalf* Each = Entry.Get();
		if (Each && Each != this && Each->IsUp() && FGloamFoeHand::IsBusy(*Each)) { return false; }
	}
	return true;
}

bool AGloamDreamcalf::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!bDreaming)
	{
		if (!bClear || Distance > 760.f || !Target) { return false; }
		Out.bFaceTravel = false;
		Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, 340.f, RoundWay);
		Out.Pace = 0.8f;
		return true;
	}
	Out.bFaceTravel = true;
	Out.Pace = 0.5f;
	if (bLying || bWantsUp)
	{
		Out.Way = FVector::ZeroVector;
		return true;
	}
	StrollLeft -= 0.15f;                                // the brain asks this often
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector Here = Feet();
	const bool bBlocked = Mode && !Stroll.IsNearlyZero() && !Mode->IsWalkable(Here + Stroll * 110.0);
	if (StrollLeft <= 0.f || bBlocked)
	{
		StrollLeft = Dice.FRandRange(2.f, 5.f);
		const FVector Back = Home - Here;
		if (Dice.FRand() < 0.25f && !bBlocked) { Stroll = FVector::ZeroVector; }
		else if (Back.SizeSquared2D() > FMath::Square(320.0)) { Stroll = Back.GetSafeNormal2D(); }
		else { Stroll = GloamFoeTools::Way(Dice.FRandRange(0.f, 360.f)); }
		if (Mode && !Stroll.IsNearlyZero() && !Mode->IsWalkable(Here + Stroll * 110.0)) { Stroll = FVector::ZeroVector; }
	}
	Out.Way = Stroll;
	return true;
}

bool AGloamDreamcalf::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamMawFolkLocal;
	if (bDreaming || !bClear || !MayRush()) { return false; }
	if (!bEcho && SighRest <= 0.f && Distance < SighRadius + 40.f)
	{
		Out.Id = Sighing;
		Out.Windup = Unhurried(SighWarning, SighLeast);
		Out.Strike = 0.2f;
		Out.Recover = 0.9f;
		Out.Cooldown = 0.8f;
		Out.bToken = true;
		return true;
	}
	if (Distance > RushLength - 20.f) { return false; }
	Out.Id = Rushing;
	Out.Windup = Unhurried(RushWarning, RushLeast);
	Out.Strike = RushSeconds;
	Out.Recover = 0.8f;
	Out.Cooldown = Dice.FRandRange(1.f, 2.2f);
	Out.TurnRate = 720.f;
	Out.bToken = true;
	return true;
}

void AGloamDreamcalf::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamMawFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	bLanded = false;
	RunLeft = 0.f;
	if (Move.Id == Sighing)
	{
		SighRest = Dice.FRandRange(7.f, 10.f);
		AimPoint = Feet();
		WarnCircle(AimPoint, SighRadius, Move.Windup);
		Puppet->Play(EGloamPose::Cast, Move.Windup);
		if (Fx) { Fx->Cue(EGloamCue::GutterOut, GetActorLocation(), 0.6f); }
		return;
	}
	RunWay = FacingTo(AimPoint);
	const float Wide = GetSimpleCollisionRadius() + RushGap + GloamFair::LineEdge;
	const FVector End = StopAtWall(Feet(), RunWay, RushLength);
	RunLeft = FMath::Max(static_cast<float>(FVector::Dist2D(End, Feet())) - GetSimpleCollisionRadius(), 0.f);
	AimPoint = Feet() + RunWay * RushLength;
	WarnLine(Feet(), End, Wide * 2.f, Move.Windup);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	if (Fx) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.65f); }
}

void AGloamDreamcalf::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamMawFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	Puppet->Play(EGloamPose::Strike, 0.45f);
	if (Move.Id != Sighing)
	{
		if (Fx) { Fx->Cue(EGloamCue::ChargeRush, GetActorLocation(), 0.8f); }
		return;
	}
	if (Fx)
	{
		Fx->Ring(AimPoint, SighRadius, 0.5f, EGloamElement::Brine);
		Fx->Motes(EGloamMote::Steam, AimPoint + FVector(0.0, 0.0, 30.0), FVector::UpVector, 40, 260.f, 1.f, 2.2f, Milk);
		Fx->Cue(EGloamCue::SmokePuff, AimPoint, 0.6f);
	}
	const float Taken = StrikeCircle(AimPoint, SighRadius, MakeHit(0.35f, EGloamElement::Brine));
	AGloamWizard* Hero = GetHeroUp();
	if (Hero && Taken > 0.f) { GloamHeroBonds::Slow(*Hero, SighSlow, SighSlowSeconds); }
}

void AGloamDreamcalf::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamMawFolkLocal;
	if (Move.Id != Rushing) { return; }
	if (RunLeft > 0.f)
	{
		const float Step = FMath::Min(RushLength / FMath::Max(Move.Strike, 0.1f) * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), RunLeft);
		RunLeft = Glide(this, RunWay * Step, false) ? RunLeft - Step : 0.f;
	}
	AGloamCreature* Victim = Quarry();
	if (bLanded || !Victim || GapTo(Victim) > RushGap || !SeesPoint(Victim->GetActorLocation()) || (FacingTo(Victim->GetActorLocation()) | RunWay) < 0.0) { return; }
	bLanded = true;
	StrikeOne(Victim, MakeHit(1.f, EGloamElement::Force, 380.f));
}

void AGloamDreamcalf::MoveEnded(const FGloamFoeMove& Move, bool bCut) { RunLeft = 0.f; }

void AGloamDreamcalf::FallShown()
{
	if (!bEcho)
	{
		Super::FallShown();
		return;
	}
	// Nothing was there: mist, no blood and no bones.
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Steam, GetActorLocation(), FVector::UpVector, 34, 200.f, 1.f, 2.2f, GloamMawFolkLocal::Milk); }
}

void AGloamDreamcalf::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	Super::Fall(Causer);
	if (Shade) { Shade->SetVisibility(false); }
	for (const TWeakObjectPtr<AGloamDreamcalf>& Entry : Copies)
	{
		AGloamDreamcalf* Each = Entry.Get();
		if (Each && Each->IsUp()) { Each->Vanish(); }
	}
	Copies.Reset();
}
