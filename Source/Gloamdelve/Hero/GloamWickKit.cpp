#include "Hero/GloamWickKit.h"

#include "Hero/GloamCrossHand.h"

#include "Hero/GloamSecondHand.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWickPaths.h"
#include "Rules/GloamCalling.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"

#include "GameFramework/CharacterMovementComponent.h"

namespace GloamWickLocal
{
	// ---- Flow
	constexpr float FlowForChange = 8.f;       // a skill that differs from the one before it
	constexpr float FlowForLent = 14.f;        // the same for a borrowed spell of a Candle Thief
	constexpr float FlowPerHit = 2.f;
	constexpr float FlowMost = 10.f;           // from hits, in a quarter of a second: a lamp in a crowd must not fill it alone
	constexpr float FlowMark = 60.f;           // Wick Cut at rank 10

	// ---- Wick Cut
	constexpr int32 ComboCuts = 4;
	constexpr float ComboMemory = 1.1f;
	constexpr float CutDegrees = 110.f;
	constexpr float CrossShare = 1.6f / 0.7f;  // the fourth deals 1.6 where the others deal 0.7
	constexpr float LongReach = 60.f;

	// ---- The others
	constexpr float KnifeSpeed = 1900.f;
	constexpr float KnifeDegrees = 60.f;
	constexpr int32 FourthKnives = 4;          // on top of five
	constexpr float LeapLength = 420.f;
	constexpr float BleedShare = 0.2f / 2.2f;  // of a knife, each half second
	constexpr int32 BleedBeats = 6;
	constexpr int32 BleedStacks = 3;
	constexpr float SharpChance = 0.5f;
	constexpr float ChillReach = 250.f;
	constexpr float HookSpeed = 3800.f;
	constexpr float HookSweep = 1.5f / 1.8f;
	constexpr float FlurryBurstShare = 2.f / 0.55f;
	constexpr float FlurryReach = 260.f;
	constexpr float LightShare = 0.3f;         // of the harm done meanwhile
	constexpr float LightSpread = 400.f;
	constexpr float SpreadShare = 0.2f;        // of the burst, to those it only singes
	constexpr float BleedingLightScale = 1.15f;
	constexpr float BleedingLightSeconds = 4.f;
	constexpr float NeverScale = 1.6f;
	constexpr float DoubleSeconds = 1.5f;

	const FLinearColor SmokeTint(0.16f, 0.13f, 0.17f);
	const FLinearColor NightTint(0.26f, 0.13f, 0.46f);

	struct FTiming
	{
		float Lead;                            // from the press to the moment it happens
		float Whole;                           // until the same skill may begin again
		float Act;                             // length of the move; longer than Whole, so it can ring out
		EGloamAct Move;
	};

	FTiming Timing(EGloamSpell Spell)
	{
		switch (Spell)
		{
		case EGloamSpell::FlickerStep:   return { 0.05f, 0.24f, 0.36f, EGloamAct::Blink };
		case EGloamSpell::LampToss:      return { 0.10f, 0.30f, 0.48f, EGloamAct::Throw };
		case EGloamSpell::HeelTurn:      return { 0.06f, 0.30f, 0.50f, EGloamAct::KnifeFan };
		case EGloamSpell::GutterOut:     return { 0.05f, 0.20f, 0.42f, EGloamAct::CastOne };
		case EGloamSpell::HookAndPull:   return { 0.15f, 0.42f, 0.62f, EGloamAct::Hook };
		case EGloamSpell::ThousandWicks: return { 0.12f, 0.32f, 1.36f, EGloamAct::Flurry };
		case EGloamSpell::LastLight:     return { 0.17f, 0.42f, 0.64f, EGloamAct::Thrust };
		default:                         return { 0.10f, 0.32f, 0.44f, EGloamAct::CastOne };
		}
	}

	// The four cuts: three quick ones that alternate, and one that takes its time.
	FTiming CutTiming(int32 Turn)
	{
		switch (Turn)
		{
		case 0:  return { 0.070f, 0.24f, 0.36f, EGloamAct::CutA };
		case 1:  return { 0.060f, 0.24f, 0.36f, EGloamAct::CutB };
		case 2:  return { 0.070f, 0.25f, 0.38f, EGloamAct::CutC };
		default: return { 0.120f, 0.36f, 0.56f, EGloamAct::CrossCut };
		}
	}
}

// ---------------------------------------------------------------- Small tools

void UGloamWickKit::Setup(UGloamSpellCaster* InCaster)
{
	Super::Setup(InCaster);
	Reset();
}

void UGloamWickKit::Soon(float Seconds, TFunction<void()> Do)
{
	if (Caster)
	{
		TWeakObjectPtr<UGloamWickKit> Weak(this);
		Caster->Later(Seconds, [Weak, Todo = MoveTemp(Do)]()
		{
			if (Weak.IsValid())
			{
				Todo();
			}
		});
	}
}

float UGloamWickKit::Pace() const
{
	return FMath::Max(GloamKitLib::SheetOf(this).CastRate, 0.1f);
}

void UGloamWickKit::Pose(EGloamAct Act, float Lead, float Whole)
{
	const float Seconds = Whole / Pace();
	const float Share = Lead / FMath::Max(Whole, 0.05f);
	if (CutsLeft > 0)
	{
		Waiting.Act = Act;                                      // Thousand Wicks has the body; this comes after it
		Waiting.Whole = Seconds;
		Waiting.Strike = Share;
		Waiting.bWaits = true;
		return;
	}
	if (AGloamWizard* Me = Hero())
	{
		Me->Perform(Act, Seconds, Share);
	}
}

EGloamElement UGloamWickKit::Shown(const FGloamHit& Hit) const
{
	return Hit.Element == EGloamElement::Force ? EGloamElement::Ember : Hit.Element;
}

FVector UGloamWickKit::BladeAim(float Reach) const
{
	const AGloamWizard* Me = Hero();
	const AGloamCreature* Near = Fresh.Get();
	if (Me && FreshLeft > 0.f && Near && Near->IsUp()
		&& FVector::Dist2D(Near->GetActorLocation(), Me->GetActorLocation()) < Reach + GloamKitLib::RadiusOf(Near) + 70.f)
	{
		const FVector Way = (GloamKitLib::FeetOf(Near) - GloamKitLib::FeetOf(Me)).GetSafeNormal2D();
		if (!Way.IsNearlyZero())
		{
			return Way;                                         // the stick still points to where the hero came from
		}
	}
	return GloamKitLib::MeleeAim(Caster, Reach);
}

void UGloamWickKit::JumpTo(const FVector& Spot, const FVector& Look)
{
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return;
	}
	if (UCharacterMovementComponent* Walk = Me->GetCharacterMovement())
	{
		Walk->StopMovementImmediately();
	}
	Me->SetActorLocation(FVector(Spot.X, Spot.Y, Me->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	GloamKitLib::LookTo(Me, Look);
}

void UGloamWickKit::Smoke(const FVector& At) const
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector Chest = UGloamSpellCaster::Raised(At);
		Fx->Motes(EGloamMote::Smoke, Chest, FVector::UpVector, 12, 110.f, 1.f, 1.3f, GloamWickLocal::SmokeTint);
		Fx->Motes(EGloamMote::Ember, Chest, FVector::UpVector, 8, 170.f, 0.9f, 0.8f);
	}
}

float UGloamWickKit::WalkWhileCasting(EGloamSpell Spell) const
{
	switch (Spell)
	{
	case EGloamSpell::WickCut:       return 0.85f;
	case EGloamSpell::GutterOut:     return 1.f;
	case EGloamSpell::HookAndPull:   return 0.5f;
	case EGloamSpell::FlickerStep:
	case EGloamSpell::HeelTurn:
	case EGloamSpell::ThousandWicks: return 0.f;
	default:                         return Super::WalkWhileCasting(Spell);
	}
}

float UGloamWickKit::BuildFactor() const
{
	const AGloamWizard* Me = Hero();
	return Me ? FlowFactor(Me->GetMana()) : 1.f;
}

bool UGloamWickKit::IsFree(EGloamSpell Spell) const
{
	return bFreeNext && Spell != EGloamSpell::None && Spell != EGloamSpell::WickCut;
}

FString UGloamWickKit::Describe() const
{
	const AGloamWizard* Me = Hero();
	return FString::Printf(TEXT("flow %.0f, %d different skills in a row%s, unseen %.1f s, %d sure hits, %d bleeding, %d marked, %d cuts to come"),
		Me ? Me->GetMana() : 0.f, Row.Length(), bFreeNext ? TEXT(", the next is free") : TEXT(""), FMath::Max(NightLeft, 0.f), NightHits,
		Bleeds.Num(), Marks.Num(), CutsLeft);
}

// ---------------------------------------------------------------- What the skill paths ask for

UGloamWickPath* UGloamWickKit::PathOf(EGloamSpell Spell) const
{
	for (UGloamWickPath* Each : Paths)
	{
		if (Each && Each->GetRow().Spell == Spell)
		{
			return Each;
		}
	}
	return nullptr;
}

bool UGloamWickKit::PathHolds() const
{
	return Paths.ContainsByPredicate([](const UGloamWickPath* Each) { return Each && Each->HoldsHero(); });
}

float UGloamWickKit::MoveFactor() const
{
	float Factor = 1.f;
	for (const UGloamWickPath* Each : Paths)
	{
		Factor *= Each ? Each->Pace() : 1.f;
	}
	return Factor;
}

void UGloamWickKit::LentOpens(EGloamSpell Spell)
{
	bLentFree = Caster && !IsSecond() && !Caster->IsEcho() && IsFree(Spell);
	CastScale = bLentFree ? GloamWickLocal::NeverScale : 1.f;
}

void UGloamWickKit::LentCloses(EGloamSpell Spell, bool bDone)
{
	const AGloamWizard* Me = Hero();
	const bool bFree = bLentFree;
	bLentFree = false;
	CastScale = 1.f;
	if (!bDone || !Caster || Caster->IsEcho() || !Me || !Me->IsUp())
	{
		return;
	}
	const UGloamHero* Life = UGloamGameInstance::HeroOf(this);
	const bool bThief = Life && GloamCalling::HasKnot(Life->Data(), EGloamHeroClass::Wickblade, EGloamHeroClass::Wizard);
	NoteSkill(Spell, bThief ? GloamWickLocal::FlowForLent : GloamWickLocal::FlowForChange);
	if (bFree)
	{
		bFreeNext = false;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Spark, UGloamSpellCaster::Raised(Me->GetActorLocation()), FVector::UpVector, 18, 420.f, 1.f);
		}
	}
}

bool UGloamWickKit::IsBleeding(const AGloamCreature* Who) const
{
	return Bleeds.ContainsByPredicate([Who](const FBleed& Each) { return Each.Who.Get() == Who && Each.Beats > 0; });
}

void UGloamWickKit::NoteBlow(const FVector& From, const FVector& Way, float Reach, float Degrees, EGloamSpell Spell) const
{
	UGloamSecondHand::CutAir(Caster, From, Way, Reach, Degrees, Spell);
	for (UGloamWickPath* Each : Paths)
	{
		if (Each)
		{
			Each->Swung(From, Way, Reach, Degrees, Spell);
		}
	}
}

void UGloamWickKit::Struck(AGloamCreature* Victim, EGloamSpell Which)
{
	const FGloamHit Hit = LastHit;
	const float Dealt = LastDealt;
	for (UGloamWickPath* Each : Paths)
	{
		if (Each)
		{
			Each->Struck(Victim, Which, Hit, Dealt);
		}
	}
}

// ---------------------------------------------------------------- Every blow

bool UGloamWickKit::Sharpen(AGloamCreature* Victim, FGloamHit& Hit)
{
	using namespace GloamWickLocal;
	if (Hit.Amount <= 0.f || !Hit.bStatus)
	{
		return false;
	}
	bool bSure = false;
	if (NightHits > 0)
	{
		--NightHits;
		Hit.Amount *= 1.f + NightGain;
		bSure = true;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const FVector At = UGloamSpellCaster::Raised(Victim->GetActorLocation());
			Fx->Burst(At, 110.f, EGloamElement::Volt, 1.1f);
			Fx->Motes(EGloamMote::Smoke, At, FVector::UpVector, 10, 260.f, 0.9f, 1.2f, NightTint);
		}
		GloamKitLib::Say(this, EGloamCue::CombatHeavy, Victim->GetActorLocation(), 1.25f);
	}
	if (SharpLeft > 0.f && !bSure)
	{
		// Half a chance on top of the hero's own.
		const float Own = FMath::Clamp(GloamKitLib::SheetOf(this).CritChance, 0.f, 0.95f);
		bSure = FMath::FRand() < FMath::Min(SharpChance / (1.f - Own), 1.f);
	}
	if (const float* Until = Bled.Find(TWeakObjectPtr<AGloamCreature>(Victim)))
	{
		if (*Until > Clock)
		{
			Hit.Amount *= BleedingLightScale;
		}
	}
	return bSure;
}

void UGloamWickKit::Landed(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt)
{
	using namespace GloamWickLocal;
	LastHit = Hit;
	LastDealt = Dealt;
	if (!Caster || Dealt <= 0.f || !Hit.bStatus)
	{
		return;
	}
	if (FlowGiven < FlowMost && !IsSecond())                    // the gauge of another class is not fed by blows
	{
		FlowGiven += FlowPerHit;
		Caster->GainMana(FlowPerHit);
	}
	if (Hit.bCrit && IsValid(Victim) && Victim->IsUp() && GloamKitLib::HasStone(this, EGloamKeystone::BleedingLight))
	{
		float& Until = Bled.FindOrAdd(TWeakObjectPtr<AGloamCreature>(Victim));
		if (Until < Clock)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Victim->GetActorLocation()), FVector::UpVector, 14, 230.f, 0.8f, 1.1f,
					FLinearColor(1.f, 0.35f, 0.22f));
			}
		}
		Until = Clock + BleedingLightSeconds;
	}
}

float UGloamWickKit::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	if (SafeLeft > 0.f || CutsLeft > 0)
	{
		Hit.bStatus = false;
		Hit.bStagger = false;
		Hit.PushSpeed = 0.f;
		return 0.f;
	}
	float Share = 1.f;
	for (const UGloamWickPath* Each : Paths)
	{
		Share *= Each ? Each->HarmShare() : 1.f;
	}
	return Hit.Amount * Share;
}

void UGloamWickKit::FoeFell(AGloamCreature* Who)
{
	for (UGloamWickPath* Each : Paths)
	{
		if (Each)
		{
			Each->FoeFell(Who);
		}
	}
	if (NightLeft > 0.f && NightRank >= 10)
	{
		NightLeft = FMath::Min(NightLeft + 1.f, 10.f);
		if (AGloamDouble* Wisp = Snuff.Get())
		{
			Wisp->Stay(NightLeft);
		}
	}
}

void UGloamWickKit::NoteSkill(EGloamSpell Spell, float Flow)
{
	using namespace GloamWickLocal;
	const AGloamWizard* Me = Hero();
	if (!Me || !Caster || IsSecond() || !Row.Note(Spell))
	{
		return;
	}
	Caster->GainMana(Flow);
	UGloamCrossHand::OtherSkill(Caster, Spell);
	if (!GloamKitLib::HasStone(this, EGloamKeystone::NeverTheSame) || !Row.IsFull())
	{
		return;
	}
	Row.Spend();
	bFreeNext = true;
	FreePulse = 0.f;
	const FVector Feet = GloamKitLib::FeetOf(Me);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Feet, 120.f, 0.3f, EGloamElement::Ember);
		Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Feet), FVector::UpVector, 16, 220.f, 1.f, 1.1f, FLinearColor(1.f, 0.55f, 0.3f));
	}
	GloamKitLib::Say(this, EGloamCue::LampLit, Feet, 1.45f);
	GloamKitLib::Buzz(this, 0.2f, 0.08f);
}

// ---------------------------------------------------------------- From press to blow

void UGloamWickKit::Begin(EGloamSpell Spell, float& OutLead, float& OutWhole)
{
	using namespace GloamWickLocal;
	AGloamWizard* Me = Hero();
	if (!Me || !Caster)
	{
		return;
	}
	// Pressed in the middle of Thousand Wicks: it waits for the last cut, however long the button is held.
	const float Busy = CutsLeft > 0 ? (CutsLeft * CutEvery + 0.06f) * Pace() : 0.f;
	FTiming Times = Timing(Spell);
	const FVector Feet = GloamKitLib::FeetOf(Me);
	UGloamFx* Fx = UGloamFx::Get(this);

	switch (Spell)
	{
	case EGloamSpell::WickCut:
		CutNow = ComboLeft > 0.f ? Combo % ComboCuts : 0;
		CutNow = FMath::Max(CutNow, ComboCuts - UGloamPowers4::Combo(Caster, ComboCuts));      // a shorter row leaves out the first ones
		Combo = CutNow;
		Times = CutTiming(CutNow);
		UGloamPowers4::Pace(Caster, Spell, Times.Lead, Times.Whole, Times.Act);
		LungeLeft = (Busy + Times.Lead) / Pace();
		LungeReach = 170.f;
		break;
	case EGloamSpell::FlickerStep:
		SafeLeft = FMath::Max(SafeLeft, Times.Lead / Pace() + 0.16f);
		StandLeft = Times.Lead / Pace();
		break;
	case EGloamSpell::HookAndPull:
		if (Fx)
		{
			Fx->Motes(EGloamMote::Glint, Me->HandAt(true), FVector::UpVector, 6, 120.f, 1.f, 0.7f, GloamElementColour(EGloamElement::Brine));
		}
		break;
	case EGloamSpell::ThousandWicks:
		StandLeft = Times.Lead / Pace();
		Me->GlowHand(EGloamElement::Ember, 1.f);
		if (Fx)
		{
			Fx->Motes(EGloamMote::Ember, Feet + FVector(0.0, 0.0, 30.0), FVector::UpVector, 24, 330.f, 0.6f, 1.1f);
		}
		break;
	case EGloamSpell::LastLight:
		Me->GlowHand(EGloamElement::Ember, 0.9f);
		if (Fx)
		{
			Fx->Motes(EGloamMote::Ember, Me->HandAt(true), FVector::UpVector, 10, 90.f, 1.f, 0.8f);
		}
		break;
	default:
		break;
	}
	Pose(Times.Move, Times.Lead, Times.Act);
	OutLead = Times.Lead + Busy;
	OutWhole = Times.Whole + Busy;
}

bool UGloamWickKit::Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me || !Caster)
	{
		return false;
	}
	const bool bEcho = Caster->IsEcho();
	const bool bFree = !bEcho && IsFree(Spell);
	CastScale = bFree ? GloamWickLocal::NeverScale : 1.f;       // read whenever a hit is made, all of which happens in here
	bool bDone = true;
	if (UGloamWickPath* Path = PathOf(Spell))
	{
		Path->Gift = CastScale;
		bDone = Path->Go(Numbers, Rank);
	}
	else switch (Spell)
	{
	case EGloamSpell::WickCut:       Swing(Numbers, Rank); break;
	case EGloamSpell::FlickerStep:   bDone = Flicker(Numbers, Rank); break;
	case EGloamSpell::LampToss:      Lamps(Numbers, Rank); break;
	case EGloamSpell::HeelTurn:      HeelTurn(Numbers, Rank); break;
	case EGloamSpell::GutterOut:     Gutter(Numbers, Rank); break;
	case EGloamSpell::HookAndPull:   Hook(Numbers, Rank); break;
	case EGloamSpell::ThousandWicks: bDone = Flurry(Numbers, Rank); break;
	case EGloamSpell::LastLight:     bDone = MarkFoes(Numbers, Rank); break;
	default:                         bDone = false; break;
	}
	CastScale = 1.f;
	if (!bDone || bEcho || !Me->IsUp())
	{
		return bDone;
	}
	NoteSkill(Spell, GloamWickLocal::FlowForChange);
	if (bFree)
	{
		bFreeNext = false;                                      // the caster asked IsFree before this cast, and takes no Flow for it
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Spark, UGloamSpellCaster::Raised(Me->GetActorLocation()), FVector::UpVector, 18, 420.f, 1.f);
		}
	}
	return true;
}

void UGloamWickKit::Interrupted(EGloamSpell Spell)
{
	StandLeft = 0.f;
	LungeLeft = 0.f;
	Waiting.bWaits = false;
}

void UGloamWickKit::Dodged(const FVector& From)
{
	for (UGloamWickPath* Each : Paths)
	{
		if (Each)
		{
			Each->Dodged();
		}
	}
	EndFlurry();
	SlideLeft = 0.f;
	StandLeft = 0.f;
	LungeLeft = 0.f;
	const AGloamWizard* Me = Hero();
	if (Me && Caster && GloamKitLib::HasStone(this, EGloamKeystone::Afterimage))
	{
		FGloamDoublePlan Plan;
		Plan.Seconds = GloamWickLocal::DoubleSeconds;
		Plan.bLures = true;
		AGloamDouble::Leave(Caster, From, Me->GetAim(), Plan);
	}
}

// ---------------------------------------------------------------- Each frame

void UGloamWickKit::Step(float DeltaTime, uint32 Held)
{
	AGloamWizard* Me = Hero();
	if (!Me || !Caster || !Me->IsUp())
	{
		return;
	}
	Clock += DeltaTime;
	ComboLeft -= DeltaTime;
	StandLeft = FMath::Max(StandLeft - DeltaTime, 0.f);
	SafeLeft = FMath::Max(SafeLeft - DeltaTime, 0.f);
	SharpLeft = FMath::Max(SharpLeft - DeltaTime, 0.f);
	FreshLeft = FMath::Max(FreshLeft - DeltaTime, 0.f);
	FlowBeat -= DeltaTime;
	if (FlowBeat <= 0.f)
	{
		FlowBeat = 0.25f;
		FlowGiven = 0.f;
	}
	if (SpareClock > 0.f)
	{
		SpareClock -= DeltaTime;
		if (SpareClock <= 0.f)
		{
			SpareSteps = 1;
		}
	}
	TidyLeft -= DeltaTime;
	if (TidyLeft <= 0.f)
	{
		TidyLeft = 1.f;
		for (auto It = Bled.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || It.Value() < Clock)
			{
				It.RemoveCurrent();
			}
		}
	}

	// A step into the cut, when the foe is just out of reach. The stick still leads.
	if (LungeLeft > 0.f && CutsLeft <= 0)
	{
		LungeLeft -= DeltaTime;
		const FVector Way = BladeAim(LungeReach + 130.f);
		const FVector Feet = GloamKitLib::FeetOf(Me);
		const AGloamCreature* Close = GloamKitLib::BestFoe(Caster, Feet, Way, LungeReach + 170.f, 25.f);
		if (Close && FVector::Dist2D(Feet, Close->GetActorLocation()) - GloamKitLib::RadiusOf(Close) > LungeReach * 0.6f)
		{
			Me->AddMovementInput(Way, 1.f);
		}
	}
	if (bFreeNext)
	{
		FreePulse -= DeltaTime;
		if (FreePulse <= 0.f)
		{
			FreePulse = 0.25f;
			Me->GlowHand(EGloamElement::Ember, 0.6f);
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Motes(EGloamMote::Glint, Me->HandAt(true), FVector::UpVector, 3, 70.f, 1.f, 0.8f, FLinearColor(1.f, 0.55f, 0.3f));
			}
		}
	}
	// Any of these may end the fight, and with it everything that the later ones work on.
	StepSlide(DeltaTime);
	StepFlurry(DeltaTime);
	StepNight(DeltaTime);
	StepBleeds(DeltaTime);
	StepMarks(DeltaTime);
}

void UGloamWickKit::Reset()
{
	EndNight();
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (const FMark& Each : Marks)
		{
			Fx->EndTrail(Each.Trail);
		}
	}
	Marks.Reset();
	Bleeds.Reset();
	Bled.Reset();
	Row.Forget();
	Combo = 0;
	CutNow = 0;
	ComboLeft = 0.f;
	LungeLeft = 0.f;
	StandLeft = 0.f;
	SafeLeft = 0.f;
	SlideLeft = 0.f;
	SharpLeft = 0.f;
	FreshLeft = 0.f;
	Fresh.Reset();
	SpareSteps = 1;
	SpareClock = 0.f;
	CutsLeft = 0;
	Waiting.bWaits = false;
	bFreeNext = false;
	CastScale = 1.f;
	NightHits = 0;
	NightHitLeft = 0.f;
	FlowGiven = 0.f;
}

// ---------------------------------------------------------------- Wick Cut

void UGloamWickKit::Swing(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickLocal;
	const AGloamWizard* Me = Hero();
	const FGloamLensEffect& Lens = GloamKitLib::LensOf(Caster, EGloamSpell::WickCut);
	float Reach = Numbers.Range > 0.f ? Numbers.Range : 170.f;
	if (Rank >= 10 && Me->GetMana() >= FlowMark)
	{
		Reach += LongReach * Lens.LengthScale;
	}
	const int32 Turn = CutNow;
	if (!Caster->IsEcho())
	{
		Combo = (Turn + 1) % ComboCuts;
		ComboLeft = ComboMemory;
	}
	CutOnce(Turn, Reach, Rank);
}

void UGloamWickKit::CutOnce(int32 Turn, float Reach, int32 Rank)
{
	using namespace GloamWickLocal;
	AGloamWizard* Me = Hero();
	if (!Me || !Caster || !Me->IsUp())
	{
		return;
	}
	const bool bCross = Turn == ComboCuts - 1;
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FVector Way = BladeAim(Reach);
	FGloamHit Hit = Caster->HitOf(EGloamSpell::WickCut, bCross ? CrossShare * UGloamPowers4::LastBlow(Caster) : 1.f);
	Hit.PushSpeed = UGloamPowers4::Push(Caster, bCross ? 260.f : 70.f);
	const EGloamElement Light = Hit.Element;
	const bool bLensed = GloamKitLib::LensOf(Caster, EGloamSpell::WickCut).Element != EGloamElement::Count;
	if (!bLensed && !(bCross && Rank >= 5))
	{
		Hit.Element = EGloamElement::Force;                     // the edge glows, but only the fourth cut sets things alight
	}

	const float Degrees = UGloamPowers4::Arc(Caster, GloamKitLib::ArcOf(Caster, EGloamSpell::WickCut, CutDegrees));
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		// Each cut lies differently in the air: low, high, flat, and then two at once.
		const float Height = 68.f + 13.f * (Turn % 3);
		const float Lean = Turn % 2 == 0 ? 10.f : -10.f;
		const FVector Air = Feet + FVector(0.0, 0.0, Height);
		if (bCross)
		{
			Fx->Arc(Air, FRotator(0.f, 24.f, 0.f).RotateVector(Way), Reach + 24.f, Degrees, 0.17f, Light);
			Fx->Arc(Air + FVector(0.0, 0.0, 16.0), FRotator(0.f, -24.f, 0.f).RotateVector(Way), Reach + 24.f, Degrees, 0.2f, Light);
			Fx->Motes(UGloamSpellCaster::MoteOf(Light), Air + Way * Reach * 0.6f, Way, 14, 430.f, 0.5f);
			Fx->Haze(Air + Way * Reach * 0.5f, 110.f, 0.3f);
		}
		else
		{
			Fx->Arc(Air, FRotator(0.f, Lean, 0.f).RotateVector(Way), Reach + 14.f, Degrees, 0.11f, Light);
			Fx->Motes(UGloamSpellCaster::MoteOf(Light), Air + Way * Reach * 0.7f, FVector(-Way.Y, Way.X, 0.2) * (Lean > 0.f ? 1.0 : -1.0), 3, 260.f, 0.4f, 0.6f);
		}
	}
	GloamKitLib::Say(this, bCross ? EGloamCue::KnifeCross : EGloamCue::KnifeCut, Feet, (0.94f + 0.06f * Turn) * FMath::FRandRange(0.96f, 1.05f));

	NoteBlow(Feet, Way, Reach, Degrees, EGloamSpell::WickCut);
	const TArray<AGloamCreature*> Victims = GloamKitLib::StrikeArc(Caster, Feet, Way, Reach, Degrees, Hit);
	if (Victims.Num() == 0 || !Me->IsUp())
	{
		return;
	}
	if (bCross)
	{
		AGloamCreature* First = IsValid(Victims[0]) ? Victims[0] : nullptr;
		Me->HitStop(0.03f, First);
		Me->KickCamera(Way, 0.35f);
		GloamKitLib::Buzz(this, 0.45f, 0.09f);
	}
	else
	{
		GloamKitLib::Buzz(this, 0.18f, 0.04f);
	}
}

// ---------------------------------------------------------------- Flicker Step

bool UGloamWickKit::Flicker(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickLocal;
	AGloamWizard* Me = Hero();
	const float Range = Numbers.Range > 0.f ? Numbers.Range : 700.f;
	const FVector From = GloamKitLib::FeetOf(Me);
	AGloamCreature* Prey = GloamKitLib::Quarry(Caster, Range, 55.f);
	FVector Look = Me->GetAim();
	FVector Spot = From;
	if (Prey)
	{
		const FVector Way = (GloamKitLib::FeetOf(Prey) - From).GetSafeNormal2D(UE_SMALL_NUMBER, Look);
		if (!GloamKitLib::PlaceBeside(Caster, Prey, Way, Spot))
		{
			// Walled in on every side but this one.
			Spot = GloamKitLib::Footing(this, From, GloamKitLib::FeetOf(Prey) - Way * (GloamKitLib::RadiusOf(Prey) + 48.f));
		}
		Look = (GloamKitLib::FeetOf(Prey) - Spot).GetSafeNormal2D(UE_SMALL_NUMBER, Way);
	}
	else
	{
		Spot = GloamKitLib::Footing(this, From, From + Look * FMath::Min(Range * 0.55f, 400.f));   // nobody there: still a way out
	}

	const FGloamHit Hit = Caster->HitOf(EGloamSpell::FlickerStep);
	UGloamFx* Fx = UGloamFx::Get(this);
	Smoke(From);
	if (Fx)
	{
		Fx->Beam(UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(Spot), 16.f, 0.16f, Shown(Hit));
	}
	JumpTo(Spot, Look);
	SafeLeft = FMath::Max(SafeLeft, 0.12f);
	SlideLeft = 0.f;
	Smoke(Spot);
	GloamKitLib::Say(this, EGloamCue::Flicker, Spot, FMath::FRandRange(0.95f, 1.06f));
	GloamKitLib::Buzz(this, 0.25f, 0.06f);

	// Warm Shadow: the first use of two does not start the cooldown.
	if (SpareSteps > 0 && !Caster->IsEcho() && Caster->HasPower(EGloamPower::WarmShadow))
	{
		SpareSteps = 0;
		SpareClock = Numbers.Cooldown * GloamKitLib::SheetOf(this).CooldownScale / Caster->PowerShare(EGloamPower::WarmShadow);
		Caster->ClearCooldown(EGloamSpell::FlickerStep);
	}
	if (!Prey)
	{
		return true;
	}
	Fresh = Prey;
	FreshLeft = 1.2f;
	NoteBlow(Spot, Look, 130.f, 70.f, EGloamSpell::FlickerStep);

	FGloamHit Stab = Hit;
	Stab.Origin = Spot;
	Stab.bStagger = true;
	if (Fx)
	{
		Fx->Arc(Spot + FVector(0.0, 0.0, 88.0), Look, 130.f, 70.f, 0.14f, Shown(Hit));
	}
	GloamKitLib::Strike(Caster, Prey, Stab);
	if (!Me->IsUp())
	{
		return true;                                            // something that burst when it fell took the hero with it
	}
	const bool bFelled = !IsValid(Prey) || !Prey->IsUp();
	Me->HitStop(0.03f, bFelled ? nullptr : Prey);
	Me->KickCamera(Look, 0.3f);
	if (bFelled && Rank >= 5)
	{
		Caster->ClearCooldown(EGloamSpell::FlickerStep);
		SpareSteps = 1;
		SpareClock = 0.f;
	}
	if (Rank >= 10)
	{
		FGloamDoublePlan Plan;
		Plan.Seconds = 0.8f;
		Plan.Prey = bFelled ? nullptr : Prey;
		Plan.StrikeAfter = 0.36f;
		Plan.Hit = Hit;
		AGloamDouble::Leave(Caster, Spot, Look, Plan);
	}
	return true;
}

// ---------------------------------------------------------------- Lamp Toss

void UGloamWickKit::Lamps(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const AGloamWizard* Me = Hero();
	const int32 Count = Numbers.Count > 0 ? Numbers.Count : (Rank >= 10 ? 2 : 1);
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FVector Spot = GloamKitLib::Flat(Caster->PickGround(Numbers.Range > 0.f ? Numbers.Range : 900.f, 0.25f));
	const FVector Way = (Spot - Feet).GetSafeNormal2D(UE_SMALL_NUMBER, Me->GetAim());
	const FVector Side(-Way.Y, Way.X, 0.0);

	FGloamLampPlan Plan;
	Plan.Radius = Numbers.Radius > 0.f ? Numbers.Radius : 160.f;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 2.f;
	Plan.bReturns = Rank >= 5;
	Plan.bFollows = Caster->HasPower(EGloamPower::TwinWicks);
	Plan.Hit = Caster->HitOf(EGloamSpell::LampToss);
	Plan.Hit.Amount *= Caster->PowerSkill(EGloamPower::TwinWicks);
	Plan.Hit.PushSpeed = 30.f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// Side by side, so that two lamps cover more floor and not the same foes twice.
		const float Off = (Index - (Count - 1) * 0.5f) * Plan.Radius * 1.15f;
		Plan.Goal = GloamKitLib::Footing(this, Spot, Spot + Side * Off);
		Plan.Turn = 360.f * Index / Count;
		AGloamWickLamp::Toss(Caster, Plan);
	}
	GloamKitLib::Say(this, EGloamCue::KnifeThrow, Feet, 0.8f);
	GloamKitLib::Buzz(this, 0.2f, 0.06f);
}

// ---------------------------------------------------------------- Heel Turn

void UGloamWickKit::HeelTurn(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickLocal;
	AGloamWizard* Me = Hero();
	const FGloamLensEffect& Lens = GloamKitLib::LensOf(Caster, EGloamSpell::HeelTurn);
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FVector Way = GloamKitLib::ShotAim(Caster, KnifeSpeed);
	const int32 Knives = (Numbers.Count > 0 ? Numbers.Count : 5) + Caster->PowerCount(EGloamPower::FourthKnife, FourthKnives);
	const float Fan = GloamKitLib::ArcOf(Caster, EGloamSpell::HeelTurn, KnifeDegrees);

	FGloamBarbPlan Plan;
	Plan.From = Feet;
	Plan.Speed = KnifeSpeed;
	Plan.Range = Numbers.Range > 0.f ? Numbers.Range : 900.f;
	Plan.Mesh = TEXT("SM_FxKnife");
	Plan.MeshScale = FVector(1.3);
	Plan.Glow = -1.f;
	Plan.Roll = 1300.f;
	Plan.bTrail = true;
	Plan.Hit = Caster->HitOf(EGloamSpell::HeelTurn);
	Plan.Hit.PushSpeed = 120.f;
	if (Rank >= 5)
	{
		const float PerBeat = Caster->HitOf(EGloamSpell::HeelTurn, BleedShare).Amount;
		const int32 Beats = FMath::Max(FMath::RoundToInt32(BleedBeats * Lens.LengthScale), 1);
		const TWeakObjectPtr<UGloamWickKit> Weak(this);
		Plan.OnHit = [Weak, PerBeat, Beats](AGloamCreature* Victim, const FVector& At)
		{
			if (UGloamWickKit* Self = Weak.Get())
			{
				Self->Bleed(Victim, PerBeat, Beats);
			}
		};
	}
	if (Rank >= 10)
	{
		SharpLeft = 1.f;                                        // the knives themselves arrive well inside it
	}
	for (int32 Index = 0; Index < Knives; ++Index)
	{
		const float Part = Knives > 1 ? static_cast<float>(Index) / static_cast<float>(Knives - 1) - 0.5f : 0.f;
		Plan.Direction = FRotator(0.f, Part * Fan, 0.f).RotateVector(Way);
		AGloamBarb::Shoot(Caster, Plan);
	}

	NoteBlow(Feet, Way, Plan.Range, Fan, EGloamSpell::HeelTurn);
	SlideWay = -Way;
	SlideLength = LeapLength * Lens.LengthScale;
	SlideLeft = SlideSeconds;
	if (UCharacterMovementComponent* Walk = Me->GetCharacterMovement())
	{
		Walk->StopMovementImmediately();
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Arc(Feet + FVector(0.0, 0.0, 90.0), Way, 150.f, Fan + 25.f, 0.14f, Shown(Plan.Hit));
		Fx->Motes(EGloamMote::Dust, Feet, Way, 12, 300.f, 0.7f, 1.4f);
	}
	GloamKitLib::Say(this, EGloamCue::KnifeThrow, Feet, FMath::FRandRange(0.95f, 1.06f));
	Me->KickCamera(Way, 0.25f);
	GloamKitLib::Buzz(this, 0.3f, 0.08f);
}

void UGloamWickKit::StepSlide(float DeltaTime)
{
	if (SlideLeft <= 0.f)
	{
		return;
	}
	AGloamWizard* Me = Hero();
	const float Before = 1.f - SlideLeft / SlideSeconds;
	SlideLeft = FMath::Max(SlideLeft - DeltaTime, 0.f);
	const float Now = 1.f - SlideLeft / SlideSeconds;
	// Fast off the heel, soft at the end.
	const auto Way = [](float Share) { return 1.f - FMath::Square(1.f - Share); };
	const float Stride = SlideLength * (Way(Now) - Way(Before));
	if (!GloamKitLib::Carry(Me, SlideWay * Stride))
	{
		SlideLeft = 0.f;                                        // a wall, or the edge of the floor
	}
	if (SlideLeft <= 0.f)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Dust, GloamKitLib::FeetOf(Me), SlideWay, 8, 190.f, 0.8f, 1.3f);
		}
	}
}

void UGloamWickKit::Bleed(AGloamCreature* Victim, float PerBeat, int32 Beats)
{
	if (!IsValid(Victim) || !Victim->IsUp() || PerBeat <= 0.f)
	{
		return;
	}
	for (FBleed& Each : Bleeds)
	{
		if (Each.Who.Get() == Victim)
		{
			Each.Beats = Beats;
			Each.PerBeat = FMath::Max(Each.PerBeat, PerBeat);
			Each.Stacks = FMath::Min(Each.Stacks + 1, GloamWickLocal::BleedStacks);
			return;
		}
	}
	FBleed& Cut = Bleeds.AddDefaulted_GetRef();
	Cut.Who = Victim;
	Cut.PerBeat = PerBeat;
	Cut.Beats = Beats;
}

void UGloamWickKit::StepBleeds(float DeltaTime)
{
	if (Bleeds.Num() == 0)
	{
		return;
	}
	const FGloamCredit Credit(Caster, EGloamSpell::HeelTurn);
	for (int32 Index = Bleeds.Num() - 1; Index >= 0; --Index)
	{
		if (!Bleeds.IsValidIndex(Index))
		{
			continue;                                           // a blow below ended the fight
		}
		FBleed& Each = Bleeds[Index];
		AGloamCreature* Victim = Each.Who.Get();
		if (!Victim || !Victim->IsUp() || Each.Beats <= 0)
		{
			Bleeds.RemoveAtSwap(Index);
			continue;
		}
		Each.Beat -= DeltaTime;
		if (Each.Beat > 0.f)
		{
			continue;
		}
		Each.Beat += 0.5f;
		--Each.Beats;
		FGloamHit Drop;
		Drop.Amount = Each.PerBeat * Each.Stacks;
		Drop.bStatus = false;
		Drop.Origin = Victim->GetActorLocation();
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Blood, Victim->GetActorLocation(), FVector::UpVector, 2 + Each.Stacks, 130.f, 0.9f, 0.7f);
		}
		Caster->Strike(Victim, Drop);                           // Each is not to be used after this
	}
}

// ---------------------------------------------------------------- Gutter Out

void UGloamWickKit::Gutter(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickLocal;
	AGloamWizard* Me = Hero();
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FGloamLensEffect& Lens = GloamKitLib::LensOf(Caster, EGloamSpell::GutterOut);
	EndNight();
	NightLeft = Numbers.Seconds > 0.f ? Numbers.Seconds : 3.f;
	NightRank = Rank;
	NightGain = Numbers.Damage > 0.f ? Numbers.Damage : 1.f;
	NightHits = 1;
	NightHitLeft = NightLeft + 3.f;
	NightBeat = 0.f;

	// Foes go for the wisp of smoke where the hero stood.
	FGloamDoublePlan Plan;
	Plan.Seconds = NightLeft;
	Plan.bLures = true;
	Plan.bShown = false;
	Snuff = AGloamDouble::Leave(Caster, Feet, Me->GetAim(), Plan);

	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		Fx->Burst(UGloamSpellCaster::Raised(Feet), 130.f, EGloamElement::Volt, 0.6f);
		Fx->Motes(EGloamMote::Smoke, Feet + FVector(0.0, 0.0, 50.0), FVector::UpVector, 34, 240.f, 1.f, 1.9f, SmokeTint);
		NightTrail = Fx->Trail(EGloamMote::Smoke, Me->GetRootComponent(), 22.f, 0.9f, NightTint);
	}
	if (UGloamBody* Body = Me->GetBody())
	{
		Body->SetGlow(NightTint, 0.6f);
	}
	else if (UGloamPuppet* Doll = Me->GetPuppet())
	{
		Doll->SetGlow(NightTint, 0.6f);
	}
	GloamKitLib::Say(this, EGloamCue::GutterOut, Feet, FMath::FRandRange(0.96f, 1.04f));
	GloamKitLib::Buzz(this, 0.25f, 0.18f);

	if (Rank >= 5)
	{
		const float Reach = Numbers.Radius > 0.f ? Numbers.Radius : ChillReach * Lens.AreaScale;
		if (Fx)
		{
			Fx->Ring(Feet, Reach, 0.25f, EGloamElement::Brine);
			Fx->Motes(EGloamMote::Frost, Feet + FVector(0.0, 0.0, 20.0), FVector::UpVector, 18, 260.f, 1.f, 1.1f);
		}
		TArray<AGloamCreature*> Near;
		Caster->Gather(Feet, Reach, Near);
		FGloamHit Cold;                                         // no harm, only the chill
		Cold.Element = EGloamElement::Brine;
		Cold.Origin = Feet;
		for (AGloamCreature* Each : Near)
		{
			if (IsValid(Each) && Caster->CanSee(Feet, Each))
			{
				Each->TakeHit(Cold, Me);
			}
		}
	}
	if (Caster->HasSet(EGloamSetPower::SnuffedLamp))
	{
		Caster->ClearCooldown(EGloamSpell::FlickerStep);
		SpareSteps = 1;
		SpareClock = 0.f;
		if (Fx)
		{
			Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Feet), FVector::UpVector, 14, 260.f, 1.f, 1.f);
		}
	}
}

void UGloamWickKit::StepNight(float DeltaTime)
{
	if (NightHits > 0)
	{
		NightHitLeft -= DeltaTime;
		if (NightHitLeft <= 0.f)
		{
			NightHits = 0;
		}
	}
	if (NightLeft <= 0.f)
	{
		return;
	}
	NightLeft -= DeltaTime;
	if (NightLeft <= 0.f)
	{
		EndNight();
		return;
	}
	NightBeat -= DeltaTime;
	if (NightBeat <= 0.f)
	{
		// The player has to know where the hero is, even when the foes do not.
		NightBeat = 0.5f;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Ring(GloamKitLib::FeetOf(Hero()), 70.f, 0.45f, EGloamElement::Volt);
		}
	}
}

void UGloamWickKit::EndNight()
{
	NightLeft = 0.f;
	if (AGloamDouble* Wisp = Snuff.Get())
	{
		Wisp->Stay(0.f);
	}
	Snuff.Reset();
	if (NightTrail == 0)
	{
		return;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->EndTrail(NightTrail);
	}
	NightTrail = 0;
	const AGloamWizard* Me = Hero();
	if (UGloamBody* Body = Me ? Me->GetBody() : nullptr)
	{
		Body->SetGlow(FLinearColor::White, 0.f);
	}
	else if (UGloamPuppet* Doll = Me ? Me->GetPuppet() : nullptr)
	{
		Doll->SetGlow(FLinearColor::White, 0.f);
	}
}

// ---------------------------------------------------------------- Hook and Pull

void UGloamWickKit::Hook(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const AGloamWizard* Me = Hero();
	const FVector Way = GloamKitLib::ShotAim(Caster, GloamWickLocal::HookSpeed);
	const int32 Hooks = FMath::Max(Numbers.Count, 1);
	FGloamHookPlan Plan;
	Plan.Length = Numbers.Range > 0.f ? Numbers.Range : 1000.f;
	Plan.HalfWidth = Numbers.Radius > 0.f ? Numbers.Radius : 60.f;
	Plan.Rank = Rank;
	Plan.Hit = Caster->HitOf(EGloamSpell::HookAndPull);
	Plan.Hit.bStagger = Rank >= 5;
	NoteBlow(GloamKitLib::FeetOf(Me), Way, Plan.Length, 10.f, EGloamSpell::HookAndPull);
	for (int32 Index = 0; Index < Hooks; ++Index)
	{
		// The first one straight ahead, the others to both sides of it in turn.
		const int32 Pair = (Index + 1) / 2;
		const float Turn = Pair * 16.f * (Index % 2 == 0 ? 1.f : -1.f);
		Plan.Direction = FRotator(0.f, Turn, 0.f).RotateVector(Way);
		Plan.bMain = Index == 0;
		AGloamWickHook::Throw(Caster, Plan);
	}
	GloamKitLib::Say(this, EGloamCue::HookThrow, GloamKitLib::FeetOf(Me), FMath::FRandRange(0.95f, 1.05f));
	GloamKitLib::Buzz(this, 0.3f, 0.08f);
}

void UGloamWickKit::Caught(AGloamCreature* Victim, const FVector& Way, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me || !IsValid(Victim))
	{
		return;
	}
	Fresh = Victim;
	FreshLeft = 1.2f;
	const float Gap = static_cast<float>(FVector::Dist2D(Victim->GetActorLocation(), Me->GetActorLocation())) - GloamKitLib::RadiusOf(Victim) - 50.f;
	if (Gap > 40.f)
	{
		Me->Rush(Way, Gap, FMath::Clamp(Gap / 2800.f, 0.08f, 0.38f), true);     // never through a wall; see AGloamWizard
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Dust, GloamKitLib::FeetOf(Me), -Way, 12, 320.f, 0.6f, 1.4f);
		}
		GloamKitLib::Say(this, EGloamCue::ChargeRush, Me->GetActorLocation(), 1.4f);
	}
	Me->KickCamera(Way, 0.4f);
}

void UGloamWickKit::HookHome(const FVector& Way, int32 Rank)
{
	using namespace GloamWickLocal;
	AGloamWizard* Me = Hero();
	if (Rank < 10 || !Me || !Caster || !Me->IsUp())
	{
		return;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FVector Look = BladeAim(200.f).GetSafeNormal2D(UE_SMALL_NUMBER, Way);
	const float Reach = 210.f * GloamKitLib::AreaOf(Caster, EGloamSpell::HookAndPull);
	const float Degrees = GloamKitLib::ArcOf(Caster, EGloamSpell::HookAndPull, 160.f);
	FGloamHit Hit = Caster->HitOf(EGloamSpell::HookAndPull, HookSweep);
	Hit.PushSpeed = 200.f;
	Me->Perform(EGloamAct::CrossCut, 0.42f / Pace(), 0.12f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Arc(Feet + FVector(0.0, 0.0, 80.0), Look, Reach + 20.f, Degrees, 0.18f, Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Hit.Element), UGloamSpellCaster::Raised(Feet) + Look * 120.0, Look, 14, 420.f, 0.6f);
	}
	GloamKitLib::Say(this, EGloamCue::KnifeCross, Feet, 0.85f);
	if (GloamKitLib::StrikeArc(Caster, Feet, Look, Reach, Degrees, Hit).Num() > 0 && Me->IsUp())
	{
		Me->HitStop(0.03f, nullptr);
		Me->KickCamera(Look, 0.35f);
		GloamKitLib::Buzz(this, 0.5f, 0.1f);
	}
}

// ---------------------------------------------------------------- Thousand Wicks

bool UGloamWickKit::Flurry(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickLocal;
	AGloamWizard* Me = Hero();
	const FGloamLensEffect& Lens = GloamKitLib::LensOf(Caster, EGloamSpell::ThousandWicks);
	const float Range = Numbers.Range > 0.f ? Numbers.Range : 500.f;
	AGloamCreature* First = GloamKitLib::Quarry(Caster, Range, 180.f);
	if (!First)
	{
		return false;                                           // nobody to dance with: keep the Flow
	}
	const int32 Cuts = Numbers.Count > 0 ? Numbers.Count : (Rank >= 5 ? 14 : 10);
	const float Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 1.2f;
	CutsLeft = Cuts + (Caster->IsEcho() ? CutsLeft : 0);
	CutsMade = 0;
	CutEvery = FMath::Clamp(Seconds / Cuts, 0.05f, 0.3f);
	CutBeat = 0.f;
	Missed = 0;
	FlurryRank = Rank;
	FlurryRange = Range;
	FlurryBurst = Numbers.Radius > 0.f ? Numbers.Radius : FlurryReach * Lens.AreaScale;
	FlurryHit = Caster->HitOf(EGloamSpell::ThousandWicks);
	FlurryLast = Caster->HitOf(EGloamSpell::ThousandWicks, FlurryBurstShare);
	FlurryLast.PushSpeed = 420.f;
	CutLast.Reset();
	Fresh = First;
	FreshLeft = Seconds + 1.f;
	SlideLeft = 0.f;
	GloamKitLib::Say(this, EGloamCue::ThousandCuts, GloamKitLib::FeetOf(Me));
	return true;
}

void UGloamWickKit::StepFlurry(float DeltaTime)
{
	if (CutsLeft <= 0)
	{
		return;
	}
	AGloamWizard* Me = Hero();
	CutBeat -= DeltaTime;
	if (CutBeat > 0.f)
	{
		return;
	}
	CutBeat = FMath::Max(CutBeat + CutEvery, 0.f);

	// The nearest one that was not cut just now; with only one foe left, that one from all sides.
	const FVector From = GloamKitLib::FeetOf(Me);
	AGloamCreature* Prey = nullptr;
	if (CutsMade == 0 && Fresh.IsValid() && Fresh->IsUp())
	{
		Prey = Fresh.Get();
	}
	else
	{
		TArray<AGloamCreature*> Near;
		Caster->Gather(From, FlurryRange, Near);
		double Best = TNumericLimits<double>::Max();
		for (AGloamCreature* Each : Near)
		{
			const double Gap = FVector::Dist2D(Each->GetActorLocation(), From) + (CutLast.Get() == Each ? 4000.0 : 0.0);
			if (Gap < Best && Caster->CanSee(From, Each))
			{
				Best = Gap;
				Prey = Each;
			}
		}
	}
	if (!Prey)
	{
		if (++Missed >= 3)
		{
			EndFlurry();
		}
		return;
	}
	Missed = 0;
	--CutsLeft;
	++CutsMade;
	const bool bLast = CutsLeft <= 0;

	const FVector Way = (GloamKitLib::FeetOf(Prey) - From).GetSafeNormal2D(UE_SMALL_NUMBER, Me->GetAim());
	const float Round = (CutsMade % 2 == 0 ? 1.f : -1.f) * FMath::FRandRange(35.f, 120.f);
	FVector Spot = From;
	if (GloamKitLib::PlaceBeside(Caster, Prey, FRotator(0.f, Round, 0.f).RotateVector(Way), Spot))
	{
		JumpTo(Spot, GloamKitLib::FeetOf(Prey) - Spot);
	}
	else
	{
		Spot = From;
	}
	CutLast = Prey;
	const FVector Look = (GloamKitLib::FeetOf(Prey) - Spot).GetSafeNormal2D(UE_SMALL_NUMBER, Way);
	const FVector Mark = GloamKitLib::FeetOf(Prey);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		if (FVector::DistSquared2D(From, Spot) > 400.0)
		{
			Fx->Beam(UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(Spot), 9.f, 0.2f, Shown(FlurryHit));
		}
		Fx->Arc(Spot + FVector(0.0, 0.0, 60.0 + 14.0 * (CutsMade % 4)), FRotator(0.f, Round * 0.3f, 0.f).RotateVector(Look), 140.f, 150.f, 0.1f, Shown(FlurryHit));
		Fx->Motes(UGloamSpellCaster::MoteOf(Shown(FlurryHit)), Spot + FVector(0.0, 0.0, 40.0), FVector::UpVector, 5, 160.f, 1.f, 0.8f);
	}
	GloamKitLib::Say(this, EGloamCue::KnifeCut, Spot, 0.95f + 0.04f * FMath::Min(CutsMade, 14));

	NoteBlow(Spot, Look, 140.f, 150.f, EGloamSpell::ThousandWicks);
	const FGloamCredit Credit(Caster, EGloamSpell::ThousandWicks);
	FGloamHit Hit = FlurryHit;
	Hit.Origin = Spot;
	GloamKitLib::Strike(Caster, Prey, Hit);
	if (!Me->IsUp())
	{
		CutsLeft = 0;
		return;
	}
	GloamKitLib::Buzz(this, 0.25f, 0.05f);
	if (!bLast)
	{
		Me->KickCamera(Look, 0.12f);
		return;
	}
	EndFlurry();
	if (FlurryRank >= 10)
	{
		if (Fx)
		{
			Fx->Burst(UGloamSpellCaster::Raised(Mark), FlurryBurst, Shown(FlurryLast), 1.5f);
			Fx->Ring(Mark, FlurryBurst, 0.18f, Shown(FlurryLast));
			Fx->Scar(Mark, FlurryBurst * 0.6f, Shown(FlurryLast));
			Fx->Motes(UGloamSpellCaster::MoteOf(Shown(FlurryLast)), UGloamSpellCaster::Raised(Mark), FVector::UpVector, 40, 620.f, 1.f, 1.2f);
		}
		GloamKitLib::Say(this, EGloamCue::MarkBurst, Mark, 1.2f);
		GloamKitLib::StrikeRound(Caster, Mark, FlurryBurst, FlurryLast);
		Me->Shake(0.35f);
	}
	else
	{
		GloamKitLib::Say(this, EGloamCue::KnifeCross, Mark, 0.9f);
	}
	Me->HitStop(0.03f, IsValid(Prey) && Prey->IsUp() ? Prey : nullptr);
	Me->KickCamera(Look, 0.5f);
	GloamKitLib::Buzz(this, 0.7f, 0.14f);
}

void UGloamWickKit::EndFlurry()
{
	if (CutsLeft > 0 || CutsMade > 0)
	{
		SafeLeft = FMath::Max(SafeLeft, 0.12f);                 // enough to see where one stands
		Fresh = CutLast;
		FreshLeft = 1.f;
	}
	CutsLeft = 0;
	CutsMade = 0;
	const bool bPose = Waiting.bWaits;
	Waiting.bWaits = false;
	AGloamWizard* Me = Hero();
	if (bPose && Me && Me->IsUp())
	{
		Me->Perform(Waiting.Act, Waiting.Whole, Waiting.Strike);
	}
}

// ---------------------------------------------------------------- Last Light

bool UGloamWickKit::MarkFoes(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickLocal;
	AGloamWizard* Me = Hero();
	const float Range = Numbers.Range > 0.f ? Numbers.Range : 900.f;
	AGloamCreature* First = GloamKitLib::Quarry(Caster, Range, 70.f);
	if (!First)
	{
		return false;
	}
	const auto IsMarked = [this](const AGloamCreature* Who)
	{
		return Marks.ContainsByPredicate([Who](const FMark& Each) { return Each.Who.Get() == Who; });
	};
	const int32 Wanted = Numbers.Count > 0 ? Numbers.Count : (Rank >= 5 ? 3 : 1);
	TArray<AGloamCreature*> Chosen;
	Chosen.Add(First);
	if (Wanted > 1)
	{
		const FVector Heart = GloamKitLib::FeetOf(First);
		TArray<AGloamCreature*> Near;
		Caster->Gather(Heart, 650.f, Near);
		Near.Sort([&Heart](const AGloamCreature& A, const AGloamCreature& B)
		{
			return FVector::DistSquared2D(A.GetActorLocation(), Heart) < FVector::DistSquared2D(B.GetActorLocation(), Heart);
		});
		for (AGloamCreature* Each : Near)
		{
			if (Chosen.Num() < Wanted && Each != First && !IsMarked(Each) && Caster->CanSee(Heart, Each))
			{
				Chosen.Add(Each);
			}
		}
	}

	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Hand = Me->HandAt(true);
	bool bHeals = Caster->HasPower(EGloamPower::LongFuse);
	for (AGloamCreature* Each : Chosen)
	{
		FMark Light;
		Light.Who = Each;
		Light.At = GloamKitLib::FeetOf(Each);
		Light.Hit = Caster->HitOf(EGloamSpell::LastLight);
		Light.Hit.PushSpeed = 300.f;
		Light.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 4.f;
		Light.Left = Light.Seconds;
		Light.Health = Each->GetHealth();
		Light.Spread = Rank >= 10 ? (Numbers.Radius > 0.f ? Numbers.Radius : LightSpread * GloamKitLib::AreaOf(Caster, EGloamSpell::LastLight)) : 0.f;
		Light.bHeals = bHeals;
		bHeals = false;                                         // once for each cast, not for each foe
		if (Fx)
		{
			const FVector Chest = UGloamSpellCaster::Raised(Light.At);
			Fx->Beam(Hand, Chest, 7.f, 0.2f, Light.Hit.Element);
			Fx->Burst(Chest, 70.f, Light.Hit.Element, 0.7f);
			Light.Trail = Fx->Trail(UGloamSpellCaster::MoteOf(Light.Hit.Element), Each->GetRootComponent(), 16.f, 0.9f, GloamElementColour(Light.Hit.Element));
		}
		GloamKitLib::Say(this, EGloamCue::MarkSet, Light.At, FMath::FRandRange(0.96f, 1.05f));
		Marks.Add(Light);
	}
	GloamKitLib::Buzz(this, 0.3f, 0.1f);
	return true;
}

void UGloamWickKit::StepMarks(float DeltaTime)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 Index = Marks.Num() - 1; Index >= 0; --Index)
	{
		if (!Marks.IsValidIndex(Index))
		{
			continue;                                           // a burst below ended the fight
		}
		FMark& Each = Marks[Index];
		Each.Left -= DeltaTime;
		AGloamCreature* Who = Each.Who.Get();
		if (Who && Who->IsUp())
		{
			Each.At = GloamKitLib::FeetOf(Who);
			Each.Taken += FMath::Max(Each.Health - Who->GetHealth(), 0.f);
			Each.Health = Who->GetHealth();
		}
		else
		{
			// Its host fell too early. The light looks for another one close by, and keeps what it has gathered.
			AGloamCreature* Next = nullptr;
			TArray<AGloamCreature*> Near;
			Caster->Gather(Each.At, 450.f, Near);
			double Best = TNumericLimits<double>::Max();
			for (AGloamCreature* Other : Near)
			{
				const double Gap = FVector::DistSquared2D(Other->GetActorLocation(), Each.At);
				const bool bTaken = Marks.ContainsByPredicate([Other](const FMark& Known) { return Known.Who.Get() == Other; });
				if (Gap < Best && !bTaken && Caster->CanSee(Each.At, Other))
				{
					Best = Gap;
					Next = Other;
				}
			}
			if (Fx)
			{
				Fx->EndTrail(Each.Trail);
			}
			Each.Trail = 0;
			if (!Next)
			{
				Each.Left = 0.f;                                // it goes off where it is
				Each.Who.Reset();
			}
			else
			{
				if (Fx)
				{
					Fx->Beam(UGloamSpellCaster::Raised(Each.At), UGloamSpellCaster::Raised(Next->GetActorLocation()), 7.f, 0.2f, Each.Hit.Element);
					Each.Trail = Fx->Trail(UGloamSpellCaster::MoteOf(Each.Hit.Element), Next->GetRootComponent(), 16.f, 0.9f, GloamElementColour(Each.Hit.Element));
				}
				Each.Who = Next;
				Each.At = GloamKitLib::FeetOf(Next);
				Each.Health = Next->GetHealth();
			}
		}

		Each.Pulse -= DeltaTime;
		if (Each.Pulse <= 0.f && Each.Left > 0.f)
		{
			// Beats faster and faster.
			const float Rest = FMath::Clamp(Each.Left / FMath::Max(Each.Seconds, 0.1f), 0.f, 1.f);
			Each.Pulse = FMath::Lerp(0.16f, 0.6f, Rest);
			if (Fx)
			{
				Fx->Ring(Each.At, 60.f + 50.f * (1.f - Rest), Each.Pulse, Each.Hit.Element);
			}
		}
		if (Each.Left <= 0.f)
		{
			const FMark Done = Each;
			Marks.RemoveAt(Index);
			if (Fx)
			{
				Fx->EndTrail(Done.Trail);
			}
			Burst(Done);
		}
	}
}

void UGloamWickKit::Burst(const FMark& Which)
{
	using namespace GloamWickLocal;
	AGloamWizard* Me = Hero();
	if (!Me || !Caster || !Me->IsUp())
	{
		return;
	}
	const FGloamCredit Credit(Caster, EGloamSpell::LastLight);
	const FVector Chest = UGloamSpellCaster::Raised(Which.At);
	const float Size = Which.Spread > 0.f ? Which.Spread : 170.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(Chest, FMath::Min(Size, 260.f), Which.Hit.Element, 2.f);
		Fx->Ring(Which.At, Size, 0.22f, Which.Hit.Element);
		Fx->Scar(Which.At, 130.f, Which.Hit.Element);
		Fx->Haze(Chest, 220.f, 0.6f);
		Fx->Motes(UGloamSpellCaster::MoteOf(Which.Hit.Element), Chest, FVector::UpVector, 46, 700.f, 1.f, 1.3f);
		Fx->Beam(Chest, Chest + FVector(0.0, 0.0, 520.0), 26.f, 0.3f, Which.Hit.Element);
	}
	GloamKitLib::Say(this, EGloamCue::MarkBurst, Which.At, FMath::FRandRange(0.95f, 1.04f));
	Me->Shake(0.4f);
	GloamKitLib::Buzz(this, 0.75f, 0.2f);

	FGloamHit Hit = Which.Hit;
	Hit.Amount += Which.Taken * LightShare;
	Hit.Origin = GloamKitLib::FeetOf(Me);
	AGloamCreature* Who = Which.Who.Get();
	if (Who && Who->IsUp())
	{
		GloamKitLib::Strike(Caster, Who, Hit);
		Me->HitStop(0.05f, IsValid(Who) && Who->IsUp() ? Who : nullptr);
	}
	if (Which.bHeals && Me->IsUp())
	{
		Me->Heal(Me->GetMaxHealth() * 0.1f * Caster->PowerShare(EGloamPower::LongFuse));
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Me->GetActorLocation()), FVector::UpVector, 14, 150.f, 0.8f, 1.f, FLinearColor(1.f, 0.7f, 0.4f));
		}
	}
	if (Which.Spread <= 0.f || !Me->IsUp())
	{
		return;
	}
	TArray<AGloamCreature*> Near;
	Caster->Gather(Which.At, Which.Spread, Near);
	FGloamHit Singe = Which.Hit;
	Singe.Amount *= SpreadShare;
	Singe.PushSpeed = 0.f;
	Singe.Origin = Which.At;
	for (AGloamCreature* Each : Near)
	{
		if (IsValid(Each) && Each != Who && Each->IsUp() && Caster->CanSee(Which.At, Each))
		{
			GloamKitLib::Strike(Caster, Each, Singe);
		}
	}
}

// ---------------------------------------------------------------- The lamp

AGloamWickLamp* AGloamWickLamp::Toss(UGloamSpellCaster* InCaster, const FGloamLampPlan& InPlan)
{
	const AGloamWizard* Me = InCaster ? InCaster->GetWizard() : nullptr;
	if (!Me)
	{
		return nullptr;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	AGloamWickLamp* Lamp = GloamKitLib::Spawn<AGloamWickLamp>(InCaster->GetWorld(), Feet + FVector(0.0, 0.0, 90.0));
	if (!Lamp)
	{
		return nullptr;
	}
	Lamp->SourceCaster = InCaster;
	Lamp->Plan = InPlan;
	Lamp->Start = Feet;
	Lamp->Spot = Feet;
	Lamp->Flight = InPlan.bFollows ? 0.12f : FMath::Clamp(static_cast<float>(FVector::Dist2D(Feet, InPlan.Goal)) / 2100.f, 0.10f, 0.46f);
	USceneComponent* Body = Lamp->AddBody(TEXT("SM_FxLamp"), GloamElementColour(InPlan.Hit.Element), -1.f, FVector(1.15));
	if (UGloamFx* Fx = UGloamFx::Get(Lamp))
	{
		Fx->Trail(UGloamSpellCaster::MoteOf(InPlan.Hit.Element), Body, 42.f, 0.9f, GloamElementColour(InPlan.Hit.Element));
	}
	InCaster->Remember(Lamp);
	return Lamp;
}

void AGloamWickLamp::Whirl(const FVector& At)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		const FVector Way = FRotator(0.f, Age * 610.f, 0.f).Vector();
		Fx->Arc(At + FVector(0.0, 0.0, 62.0), Way, Plan.Radius, 290.f, 0.3f, Plan.Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), At + Way * Plan.Radius * 0.7f + FVector(0.0, 0.0, 50.0), FVector(-Way.Y, Way.X, 0.3), 7, 330.f, 0.5f);
	}
	GloamKitLib::StrikeRound(Source(), At, Plan.Radius, Plan.Hit);
}

void AGloamWickLamp::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	Age += DeltaTime;
	if (!From || !Me || Age > 30.f)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	Time += DeltaTime;
	const FVector Home = GloamKitLib::FeetOf(Me);
	float Height = 70.f + 8.f * FMath::Sin(Age * 7.f);

	switch (Stage)
	{
	case EStage::Out:
	{
		const float Share = FMath::Clamp(Time / Flight, 0.f, 1.f);
		const FVector Goal = Plan.bFollows ? Home + FRotator(0.f, Plan.Turn, 0.f).Vector() * 130.0 : Plan.Goal;
		Spot = FMath::Lerp(Start, Goal, static_cast<double>(Share));
		Height += FMath::Sin(Share * UE_PI) * 60.f;
		if (Share >= 1.f)
		{
			Stage = EStage::Spin;
			Time = 0.f;
			Beat = 0.f;
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Ring(Spot, Plan.Radius, 0.25f, Plan.Hit.Element);
				Fx->Haze(Spot + FVector(0.0, 0.0, 60.0), Plan.Radius, Plan.Seconds);
			}
		}
		break;
	}
	case EStage::Spin:
		if (Plan.bFollows)
		{
			Spot = Home + FRotator(0.f, Plan.Turn + Time * 260.f, 0.f).Vector() * 130.0;
		}
		Beat -= DeltaTime;
		if (Beat <= 0.f)
		{
			Beat += 0.4f;
			GloamKitLib::Say(this, EGloamCue::LampSpin, Spot, FMath::FRandRange(0.95f, 1.08f));
			Whirl(Spot);
			if (IsActorBeingDestroyed())
			{
				return;                                         // the hit ended the fight and cleared the field
			}
		}
		if (Time >= Plan.Seconds)
		{
			if (!Plan.bReturns)
			{
				if (UGloamFx* Fx = UGloamFx::Get(this))
				{
					Fx->Burst(Spot + FVector(0.0, 0.0, 60.0), 90.f, Plan.Hit.Element, 0.7f);
					Fx->Motes(EGloamMote::Smoke, Spot + FVector(0.0, 0.0, 60.0), FVector::UpVector, 8, 120.f, 0.9f, 1.f, GloamWickLocal::SmokeTint);
				}
				Destroy();
				return;
			}
			Stage = EStage::Home;
			Time = 0.f;
		}
		break;
	case EStage::Home:
	{
		const FVector Old = Spot;
		const FVector Gap = Home - Spot;
		const float Stride = 1700.f * DeltaTime;
		const bool bThere = Gap.Size() <= Stride + 40.f;
		Spot = bThere ? Home : Spot + Gap.GetSafeNormal() * Stride;
		for (AGloamCreature* Each : GloamKitLib::FoesOnLine(From, Old, Spot, 55.f))
		{
			if (!IsValid(Each) || !Each->IsUp() || Singed.Contains(Each))
			{
				continue;
			}
			Singed.Add(Each);
			FGloamHit Hit = Plan.Hit;
			Hit.Origin = Old;
			GloamKitLib::Strike(From, Each, Hit);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
		if (bThere)
		{
			Destroy();
			return;
		}
		break;
	}
	}

	SetActorLocation(Spot + FVector(0.0, 0.0, Height));
	if (BodyJoints.Num() > 0 && BodyJoints[0])
	{
		BodyJoints[0]->SetRelativeRotation(FRotator(16.f * FMath::Sin(Age * 9.f), FMath::Fmod(Age * 900.f, 360.f), 0.f));
	}
}

// ---------------------------------------------------------------- The hook

AGloamWickHook* AGloamWickHook::Throw(UGloamSpellCaster* InCaster, const FGloamHookPlan& InPlan)
{
	const AGloamWizard* Me = InCaster ? InCaster->GetWizard() : nullptr;
	if (!Me)
	{
		return nullptr;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	AGloamWickHook* Iron = GloamKitLib::Spawn<AGloamWickHook>(InCaster->GetWorld(), Feet);
	if (!Iron)
	{
		return nullptr;
	}
	Iron->SourceCaster = InCaster;
	Iron->Plan = InPlan;
	Iron->Plan.Direction = InPlan.Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Iron->Head = Feet;
	Iron->Goal = GloamKitLib::StopAtWall(InCaster, Feet, Feet + Iron->Plan.Direction * InPlan.Length);
	USceneComponent* Body = Iron->AddBody(TEXT("SM_FxHook"), FLinearColor::White, -1.f, FVector(1.1));
	for (int32 Index = 0; Index < 18; ++Index)
	{
		Iron->AddBody(TEXT("SM_FxChainLink"), FLinearColor::White, -1.f, FVector(1.3, 1.f, 1.f));
	}
	if (UGloamFx* Fx = UGloamFx::Get(Iron))
	{
		Fx->Trail(UGloamSpellCaster::MoteOf(InPlan.Hit.Element), Body, 30.f, 0.7f, GloamElementColour(InPlan.Hit.Element));
	}
	InCaster->Remember(Iron);
	return Iron;
}

void AGloamWickHook::Take(AGloamCreature* Victim)
{
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	if (!From || !Me || !IsValid(Victim))
	{
		return;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FVector Way = (GloamKitLib::FeetOf(Victim) - Feet).GetSafeNormal2D(UE_SMALL_NUMBER, Plan.Direction);
	const bool bSmall = GloamKitLib::IsCommon(Victim) && GloamKitLib::CanBeMoved(Victim) && GloamKitLib::RadiusOf(Victim) <= 60.f;
	FGloamHit Hit = Plan.Hit;
	if (bSmall)
	{
		Hit.Origin = Feet + Way * 70.f;                         // it stops in front of the hero, not on top
		Hit.PushSpeed = -7000.f;                                // TakeHit cuts this to what is needed to arrive
	}
	else
	{
		Hit.Origin = Feet;
	}
	const FVector At = UGloamSpellCaster::Raised(Victim->GetActorLocation());
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Sparks(At, -Way, 9, Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Hit.Element), At, -Way, 12, 380.f, 0.6f);
	}
	GloamKitLib::Say(this, EGloamCue::AnchorHit, At, 1.35f);
	GloamKitLib::Buzz(this, 0.45f, 0.09f);
	GloamKitLib::Strike(From, Victim, Hit);
	if (IsActorBeingDestroyed())
	{
		return;
	}
	Time = 0.f;
	Held = Victim;
	if (!IsValid(Victim) || !Victim->IsUp())
	{
		Held.Reset();
		Stage = EStage::Home;
	}
	else if (bSmall)
	{
		Stage = EStage::Reel;
	}
	else if (Plan.bMain)
	{
		Stage = EStage::Taut;
		if (UGloamWickKit* Kit = From->FindKit<UGloamWickKit>())
		{
			Kit->Caught(Victim, Way, Plan.Rank);
		}
	}
	else
	{
		Held.Reset();
		Stage = EStage::Home;
	}
}

void AGloamWickHook::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	Age += DeltaTime;
	Time += DeltaTime;
	if (!From || !Me || Age > 3.f)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	const FVector Home = GloamKitLib::FeetOf(Me);
	const AGloamCreature* Fish = Held.Get();
	bool bHome = false;

	switch (Stage)
	{
	case EStage::Out:
	{
		const FVector Old = Head;
		const FVector Gap = Goal - Head;
		const float Stride = GloamWickLocal::HookSpeed * DeltaTime;
		const bool bThere = Gap.Size() <= Stride;
		Head = bThere ? Goal : Head + Gap.GetSafeNormal() * Stride;
		GloamKitLib::SmashAlong(From, Old, Head, Plan.HalfWidth);
		const TArray<AGloamCreature*> Found = GloamKitLib::FoesOnLine(From, Old, Head, Plan.HalfWidth);
		if (Found.Num() > 0)
		{
			Head = GloamKitLib::FeetOf(Found[0]);
			Take(Found[0]);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
		else if (bThere)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Motes(EGloamMote::Chip, UGloamSpellCaster::Raised(Head), -Plan.Direction, 6, 240.f, 0.7f, 0.8f);
			}
			Stage = EStage::Home;
			Time = 0.f;
		}
		break;
	}
	case EStage::Reel:
	case EStage::Taut:
	{
		if (Fish)
		{
			Head = GloamKitLib::FeetOf(Fish);
		}
		const float Room = Fish ? GloamKitLib::RadiusOf(Fish) + 110.f : 110.f;
		const bool bMet = FVector::Dist2D(Head, Home) < Room;
		const bool bStill = Stage == EStage::Taut ? !Me->IsRushing() && Time > 0.05f : Time > 0.4f;
		if (!Fish || !Fish->IsUp() || bMet || bStill)
		{
			bHome = Fish != nullptr;
			Stage = EStage::Home;
			Time = 0.f;
		}
		break;
	}
	case EStage::Home:
	{
		const FVector Gap = Home - Head;
		const float Stride = GloamWickLocal::HookSpeed * 0.8f * DeltaTime;
		if (Gap.Size() <= Stride + 40.f)
		{
			Destroy();
			return;
		}
		Head += Gap.GetSafeNormal() * Stride;
		break;
	}
	}

	const FVector Hand = Me->HandAt(true);
	const FVector Point = Head + FVector(0.0, 0.0, 78.0);
	if (BodyJoints.Num() > 0 && BodyJoints[0])
	{
		const FVector Nose = (Point - Hand).GetSafeNormal(UE_SMALL_NUMBER, Plan.Direction);
		BodyJoints[0]->SetWorldLocationAndRotation(Point, Nose.ToOrientationQuat());
	}
	LayChain(1, Hand, Point, Stage == EStage::Taut ? 2.f : 20.f);
	if (bHome)
	{
		if (UGloamWickKit* Kit = From->FindKit<UGloamWickKit>())
		{
			Kit->HookHome((Head - Home).GetSafeNormal2D(UE_SMALL_NUMBER, Plan.Direction), Plan.Rank);     // last: it may end the fight
		}
	}
}

// ---------------------------------------------------------------- The double

AGloamDouble* AGloamDouble::Leave(UGloamSpellCaster* InCaster, const FVector& At, const FVector& Facing, const FGloamDoublePlan& InPlan)
{
	if (!InCaster)
	{
		return nullptr;
	}
	const FVector Look = Facing.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	AGloamDouble* Twin = GloamKitLib::Spawn<AGloamDouble>(InCaster->GetWorld(), GloamKitLib::Flat(At), FRotator(0.0, Look.Rotation().Yaw, 0.0));
	if (!Twin)
	{
		return nullptr;
	}
	Twin->SourceCaster = InCaster;
	Twin->Plan = InPlan;
	if (InPlan.bShown)
	{
		UGloamBody* Copy = NewObject<UGloamBody>(Twin);
		Copy->SetupAttachment(Twin->GetRootComponent());
		Copy->SetCastShadow(false);
		Copy->RegisterComponent();
		Twin->AddInstanceComponent(Copy);
		if (Copy->Dress(GloamRules::Class(EGloamHeroClass::Wickblade).BodyMesh, EGloamStance::Knives))
		{
			Copy->Hold(true, TEXT("SM_HeldWickKnives"));
			Copy->SetGlow(GloamElementColour(EGloamElement::Ember), 1.4f);
			Twin->Figure = Copy;
		}
		else
		{
			// No body: a lit lamp stands in for it, which foes go for as well.
			Copy->DestroyComponent();
			USceneComponent* Lamp = Twin->AddBody(TEXT("SM_FxLamp"), GloamElementColour(EGloamElement::Ember), -1.f, FVector(1.5));
			Lamp->SetRelativeLocation(FVector(0.0, 0.0, 95.0));
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(Twin))
	{
		Fx->Motes(EGloamMote::Ember, UGloamSpellCaster::Raised(At), FVector::UpVector, InPlan.bShown ? 14 : 4, 150.f, 1.f, 0.9f);
		Fx->Trail(InPlan.bShown ? EGloamMote::Ember : EGloamMote::Smoke, Twin->GetRootComponent(), 16.f, 1.f, InPlan.bShown ? FLinearColor::White : GloamWickLocal::SmokeTint);
	}
	InCaster->Remember(Twin);
	return Twin;
}

void AGloamDouble::Call()
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode)
	{
		return;
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && Foe->IsAwake() && FVector::Dist2D(Foe->GetActorLocation(), GetActorLocation()) < 1100.0)
		{
			Foe->DrawTo(this, 0.45f);                           // short, so that they let go soon after it is gone; bosses ignore it
		}
	}
}

void AGloamDouble::Repeat()
{
	UGloamSpellCaster* From = Source();
	if (!From)
	{
		return;
	}
	const FVector Here = GloamKitLib::FeetOf(this);
	AGloamCreature* Prey = Plan.Prey.Get();
	if (!Prey || !Prey->IsUp() || FVector::Dist2D(Prey->GetActorLocation(), Here) > 450.0)
	{
		Prey = GloamKitLib::BestFoe(From, Here, GetActorForwardVector(), 260.f, 180.f);
	}
	if (!Prey)
	{
		return;
	}
	const FVector Way = (GloamKitLib::FeetOf(Prey) - Here).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	FVector Spot = Here;
	if (FVector::Dist2D(Prey->GetActorLocation(), Here) > GloamKitLib::RadiusOf(Prey) + 120.f && GloamKitLib::PlaceBeside(From, Prey, -Way, Spot))
	{
		SetActorLocation(Spot);
	}
	SetActorRotation(FRotator(0.0, Way.Rotation().Yaw, 0.0));
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Arc(Spot + FVector(0.0, 0.0, 84.0), Way, 150.f, 90.f, 0.14f, EGloamElement::Ember);
	}
	GloamKitLib::Say(this, EGloamCue::KnifeCut, Spot, 0.82f);
	FGloamHit Hit = Plan.Hit;
	Hit.Origin = Spot;
	GloamKitLib::Strike(From, Prey, Hit);
}

void AGloamDouble::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Age += DeltaTime;
	if (!Source())
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source(), this);
	if (Plan.bLures && Age < Plan.Seconds)
	{
		CallBeat -= DeltaTime;
		if (CallBeat <= 0.f)
		{
			CallBeat = 0.3f;
			Call();
		}
	}
	if (Plan.Hit.Amount > 0.f && !bStruck)
	{
		if (!bPosed && Figure)
		{
			bPosed = true;
			Figure->Act(EGloamAct::CutB, Plan.StrikeAfter * 1.6f, 0.62f);
		}
		if (Age >= Plan.StrikeAfter)
		{
			bStruck = true;
			Repeat();
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
	}
	if (Age < Plan.Seconds)
	{
		return;
	}
	if (!bFading)
	{
		bFading = true;
		if (Figure)
		{
			Figure->Dissolve(0.3f);
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Smoke, UGloamSpellCaster::Raised(GetActorLocation()), FVector::UpVector, 10, 110.f, 1.f, 1.2f, GloamWickLocal::SmokeTint);
		}
	}
	if (Age >= Plan.Seconds + 0.32f)
	{
		Destroy();
	}
}
