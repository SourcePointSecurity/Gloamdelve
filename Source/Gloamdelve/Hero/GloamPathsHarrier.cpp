#include "Hero/GloamPathsHarrier.h"

#include "Hero/GloamHarrierKit.h"
#include "Hero/GloamHound.h"
#include "Hero/GloamSpellCaster.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeShot.h"
#include "World/GloamBookWatch.h"
#include "World/GloamGround.h"

#include "Components/SceneComponent.h"
#include "EngineUtils.h"

namespace GloamHarrierPathsLocal
{
	constexpr float SplitShare = 0.4f;         // Split Barb, as with the old barb
	constexpr float SmallHealth = 80.f;        // a foe of less than this, before floors and tides, counts as small
	constexpr float PackReach = 1000.f;        // Old Huntress
	const FLinearColor SteelTint(0.62f, 0.68f, 0.70f);
	const FLinearColor SmokeGrey(0.34f, 0.33f, 0.36f);

	FVector TurnedBy(const FVector& Way, float Degrees)
	{
		return FRotator(0.f, Degrees, 0.f).RotateVector(Way);
	}

	bool IsSmall(const AGloamCreature* Who)
	{
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(Who);
		return Foe && !Foe->IsBoss() && !Foe->IsElite() && GloamRules::Foe(Foe->GetKind()).Health < SmallHealth;
	}

	bool IsFit(const AGloamCreature* Who)
	{
		return IsValid(Who) && Who->IsUp();
	}

	AGloamCreature* Nearest(const UGloamSpellCaster* Hand, const FVector& At, float Reach, TFunctionRef<bool(const AGloamCreature*)> IsOut)
	{
		TArray<AGloamCreature*> Found;
		Hand->Gather(At, Reach, Found);
		AGloamCreature* Best = nullptr;
		double Closest = TNumericLimits<double>::Max();
		for (AGloamCreature* Each : Found)
		{
			const double Gap = FVector::DistSquared2D(Each->GetActorLocation(), At);
			if (Gap < Closest && !IsOut(Each) && Hand->CanSee(At, Each))
			{
				Closest = Gap;
				Best = Each;
			}
		}
		return Best;
	}

	// Only what an element does, no harm.
	void Touch(const UGloamSpellCaster* Hand, AGloamCreature* Who, EGloamElement Element, const FVector& From, float Push = 0.f)
	{
		if (Hand && IsFit(Who))
		{
			FGloamHit Hit;
			Hit.Element = Element;
			Hit.Origin = From;
			Hit.PushSpeed = Push;
			Who->TakeHit(Hit, Hand->GetOwner());
		}
	}
}

// ---------------------------------------------------------------- What all of them share

UClass* UGloamHarrierPath::ClassFor(FName Id)
{
	if (Id == FName(TEXT("LongDraw")))       { return UGloamLongDraw::StaticClass(); }
	if (Id == FName(TEXT("RunningShots")))   { return UGloamRunningShots::StaticClass(); }
	if (Id == FName(TEXT("AllRound")))       { return UGloamAllRound::StaticClass(); }
	if (Id == FName(TEXT("ThreadedVolley"))) { return UGloamThreadedVolley::StaticClass(); }
	if (Id == FName(TEXT("Tripwire")))       { return UGloamTripwirePath::StaticClass(); }
	if (Id == FName(TEXT("ThrownNet")))      { return UGloamThrownNetPath::StaticClass(); }
	if (Id == FName(TEXT("Fetch")))          { return UGloamFetch::StaticClass(); }
	if (Id == FName(TEXT("StayClose")))      { return UGloamStayClose::StaticClass(); }
	if (Id == FName(TEXT("CarriedSmoke")))   { return UGloamCarriedSmoke::StaticClass(); }
	if (Id == FName(TEXT("BitterSmoke")))    { return UGloamBitterSmokePath::StaticClass(); }
	if (Id == FName(TEXT("LightningRod")))   { return UGloamLightningRod::StaticClass(); }
	if (Id == FName(TEXT("WallNail")))       { return UGloamWallNail::StaticClass(); }
	if (Id == FName(TEXT("OnTheMark")))      { return UGloamOnTheMark::StaticClass(); }
	if (Id == FName(TEXT("ShoreWatch")))     { return UGloamShoreWatch::StaticClass(); }
	if (Id == FName(TEXT("WalkingRain")))    { return UGloamWalkingRainPath::StaticClass(); }
	if (Id == FName(TEXT("NailField")))      { return UGloamNailFieldPath::StaticClass(); }
	return nullptr;
}

UGloamHarrierKit* UGloamHarrierPath::Kit() const
{
	return Caster ? Caster->FindKit<UGloamHarrierKit>() : nullptr;
}

FGloamHarrierWay UGloamHarrierPath::Plan() const
{
	const UGloamHero* Who = UGloamGameInstance::HeroOf(Caster);
	const int32 Learned = Who ? Who->Data().SpellRanks.FindRef(Row.Spell) : 0;
	return GloamHarrierWays::Of(Row.Id, Learned, RankNow());
}

const FGloamLensEffect& UGloamHarrierPath::Lens() const
{
	return GloamKitLib::LensOf(Caster, Row.Spell);
}

float UGloamHarrierPath::Long() const
{
	return FMath::Clamp(Lens().LengthScale, 0.25f, 4.f);
}

FGloamHit UGloamHarrierPath::HitNow(float Share) const
{
	return Caster->HitOf(Row.Spell, Share);
}

FGloamHit UGloamHarrierPath::ShotHit(float Breath, bool& bOutBoosted)
{
	UGloamHarrierKit* Own = Kit();
	bOutBoosted = false;
	if (!Own)
	{
		return HitNow(1.f);
	}
	Own->StillFor = FMath::Max(Own->StillFor - Breath, 0.f);
	Own->ReadyShot(RankNow());
	bOutBoosted = Own->ShotBoost > 1.f;
	const FGloamHit Hit = HitNow(1.f);
	Own->ShotBoost = 1.f;
	return Hit;
}

AGloamHound* UGloamHarrierPath::Pup() const
{
	if (const UGloamHarrierKit* Own = Kit())
	{
		for (const TWeakObjectPtr<AGloamHound>& Entry : Own->GetHounds())
		{
			AGloamHound* Each = Entry.Get();
			if (Each && Each->IsUp())
			{
				return Each;
			}
		}
	}
	return nullptr;
}

void UGloamHarrierPath::SendOthers(const AGloamHound* Not, AGloamCreature* Victim, float Seconds) const
{
	const UGloamHarrierKit* Own = Kit();
	if (!Own || !GloamHarrierPathsLocal::IsFit(Victim))
	{
		return;
	}
	for (const TWeakObjectPtr<AGloamHound>& Entry : Own->GetHounds())
	{
		AGloamHound* Each = Entry.Get();
		if (Each && Each != Not && Each->IsUp())
		{
			Each->Send(Victim, GloamKitLib::FeetOf(Victim), Seconds, true);
		}
	}
}

void UGloamHarrierPath::PackPounces(float HalfDegrees) const
{
	const UGloamHarrierKit* Own = Kit();
	AGloamCreature* Victim = Own && Caster->HasSet(EGloamSetPower::OldHuntress)
		? GloamKitLib::Quarry(Caster, GloamHarrierPathsLocal::PackReach, HalfDegrees) : nullptr;
	if (!Victim)
	{
		return;
	}
	for (const TWeakObjectPtr<AGloamHound>& Entry : Own->GetHounds())
	{
		if (AGloamHound* Each = Entry.Get())
		{
			Each->Pounce(Victim);
		}
	}
}

void UGloamHarrierPath::Veil(bool bOn) const
{
	if (UGloamHarrierKit* Own = Kit())
	{
		Own->bVeiled = bOn;
	}
}

void UGloamHarrierPath::LoadSmokeShot(float Bonus) const
{
	if (UGloamHarrierKit* Own = Kit())
	{
		Own->bSmokeShot = Bonus > 1.f;
		Own->SmokeBonus = Bonus;
	}
}

float UGloamHarrierPath::SinceShot() const
{
	const UGloamHarrierKit* Own = Kit();
	return Own ? Own->SinceShot : 10.f;
}

void UGloamHarrierPath::Step(float DeltaTime)
{
	if (UGloamHarrierKit* Own = Kit())
	{
		Own->Ways.RemoveAllSwap([](const TWeakObjectPtr<UGloamHarrierPath>& Each) { return !Each.IsValid(); });
		Own->Ways.AddUnique(this);
	}
}

void UGloamHarrierPath::Clear()
{
	if (UGloamHarrierKit* Own = Kit())
	{
		Own->Ways.Remove(this);                                // the next Step signs up again, if there is one
	}
}

// ---------------------------------------------------------------- Long Draw

float UGloamLongDraw::DrawSeconds() const
{
	// A Swift lens shortens the draw by half of what it takes from the cooldown.
	const float Plain = GloamRules::SpellNumbers(Row.Spell, FMath::Max(RankNow(), 1)).Cooldown * Row.Numbers.Cooldown;
	const float Swift = Plain > 0.f ? FMath::Clamp(NumbersNow().Cooldown / Plain, 0.2f, 1.f) : 1.f;
	return Plan().Every * (0.5f + 0.5f * Swift) / FMath::Max(GloamKitLib::SheetOf(Caster).CastRate, 0.1f);
}

void UGloamLongDraw::BeginDraw(float Rest)
{
	bDrawing = true;
	bShown = false;
	Drawn = -Rest;
	Pulse = 0.f;
	if (AGloamWizard* Me = Hero())
	{
		const float Whole = (Rest + DrawSeconds() + Plan().Hold) / 0.92f;
		Me->Perform(EGloamAct::Shoot, Whole, 0.92f);           // the string stays back until the shot
	}
}

bool UGloamLongDraw::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	if (!Hero())
	{
		return false;
	}
	BeginDraw(0.f);
	GloamKitLib::Say(Caster, EGloamCue::DoorGrind, Feet(), 2.6f);     // the wood of the bow
	return true;
}

bool UGloamLongDraw::Press()
{
	return bDrawing || (Caster->CastingNow() == Row.Spell && Caster->IsWindingUp());
}

void UGloamLongDraw::Hold(float DeltaTime)
{
	AGloamWizard* Me = Hero();
	if (!Me || !bDrawing)
	{
		return;
	}
	const float Whole = DrawSeconds();
	const float Before = Drawn;
	Drawn += DeltaTime;
	Me->FaceFor(Me->GetAim(), 0.15f);

	UGloamFx* Fx = UGloamFx::Get(Caster);
	Pulse -= DeltaTime;
	if (Fx && Pulse <= 0.f && Drawn > 0.f)
	{
		Pulse = 0.14f;
		const float Part = FMath::Clamp(Drawn / Whole, 0.f, 1.f);
		const EGloamElement Element = Caster->ElementOf(Row.Spell);
		Fx->Motes(EGloamMote::Glint, Me->HandAt(true), FVector::UpVector, 1 + FMath::RoundToInt32(3.f * Part), 50.f + 60.f * Part, 1.f, 0.5f + 0.5f * Part,
			GloamElementColour(Element != EGloamElement::Force ? Element : EGloamElement::Ember));
	}
	if (Before < Whole && Drawn >= Whole && !bShown)
	{
		// Seen, heard and felt: it will not get any stronger.
		bShown = true;
		Me->GlowHand(Caster->ElementOf(Row.Spell), 1.f);
		GloamKitLib::Say(Caster, EGloamCue::MarkSet, Feet(), 1.5f);
		GloamKitLib::Buzz(Caster, 0.3f, 0.07f);
		if (Fx)
		{
			Fx->Ring(Feet(), 85.f, 0.2f, Caster->ElementOf(Row.Spell));
			Fx->Motes(EGloamMote::Star, Me->HandAt(true), Me->GetAim(), 8, 180.f, 0.6f, 0.9f);
		}
	}
	if (Drawn >= Whole + Plan().Hold)
	{
		Loose(1.f, false);
		if (bDrawing)
		{
			BeginDraw(0.2f);                                   // the button is still down: the next one
		}
	}
}

void UGloamLongDraw::Released()
{
	if (!bDrawing)
	{
		return;
	}
	bDrawing = false;
	// The button is up: it goes. Still down: a dodge or another skill came in between, and the draw is lost.
	const float Share = Drawn / FMath::Max(DrawSeconds(), 0.05f);
	const bool bGoes = !Caster->IsHeldDown(Row.Spell) && Drawn >= 0.f;
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return;
	}
	if (bGoes)
	{
		Loose(FMath::Min(Share, 1.f), false);
	}
	else if (UGloamBody* Figure = Me->GetBody())
	{
		if (Figure->Acting() == EGloamAct::Shoot)
		{
			Figure->StopAct(0.12f);
		}
	}
}

void UGloamLongDraw::Loose(float Share, bool bAgain)
{
	using namespace GloamHarrierPathsLocal;
	AGloamWizard* Me = Hero();
	if (!Me || !Me->IsUp())
	{
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	const FGloamHarrierWay W = Plan();
	const bool bFull = Share >= 0.99f;
	bool bBoosted = false;
	// The draw itself does not count as the held breath of Cold Patience: it needs its time with the string already back.
	const FGloamHit One = bAgain ? HitNow(1.f) : ShotHit(FMath::Clamp(Share, 0.f, 1.f) * DrawSeconds(), bBoosted);
	FullShots += bFull && !bAgain ? 1 : 0;
	const bool bCrit = bFull && !bAgain && RankNow() >= 10 && FullShots % 3 == 0;
	const float Focus = FMath::Max(-NumbersNow().Mana, 0.f) * FMath::Lerp(1.f, 3.f, FMath::Clamp(Share, 0.f, 1.f));
	const float Range = W.Reach * Long() * FMath::Lerp(0.6f, 1.f, FMath::Clamp(Share, 0.f, 1.f));
	const FVector From = Feet();
	const FVector Aim = Me->GetAim();                          // it is there at once: nothing to lead
	const FVector Bow = Me->HandAt(true);
	const int32 Lines = 1 + FMath::Clamp(Lens().Extra, 0, 6);
	UGloamFx* Fx = UGloamFx::Get(Caster);

	Me->Perform(EGloamAct::Shoot, 0.3f, 0.04f);
	GloamKitLib::Say(Caster, EGloamCue::BowShot, Bow, bFull ? 0.7f : FMath::FRandRange(1.f, 1.1f));
	if (bFull)
	{
		Me->Shake(0.14f);
		Me->KickCamera(-Aim, 0.25f);
	}
	GloamKitLib::Buzz(Caster, bFull ? 0.4f : 0.1f, bFull ? 0.09f : 0.03f);

	bool bSplit = Caster->HasPower(EGloamPower::SplitBarb);
	for (int32 Index = 0; Index < Lines; ++Index)
	{
		const FVector Way = TurnedBy(Aim, (Index % 2 == 0 ? 1.f : -1.f) * ((Index + 1) / 2) * 5.f);
		const FVector Far = From + Way * Range;
		FVector End = GloamKitLib::StopAtWall(Caster, From, Far);
		for (int32 Try = 0; bFull && Try < 4 && GloamKitLib::SmashAlong(Caster, From, End + Way * 40.f, W.Radius) > 0; ++Try)
		{
			End = GloamKitLib::StopAtWall(Caster, From, Far);  // crates and urns do not stop a full draw
		}
		TArray<AGloamCreature*> Hurt = GloamKitLib::FoesOnLine(Caster, From, End, W.Radius);
		if (!bFull && Hurt.Num() > 2)
		{
			Hurt.SetNum(2);
			End = From + Way * FVector::Dist2D(From, Hurt[1]->GetActorLocation());
		}
		else if (!bFull)
		{
			GloamKitLib::SmashAlong(Caster, From, End + Way * 30.f, W.Radius);
		}
		if (Fx)
		{
			const EGloamElement Shown = One.Element != EGloamElement::Force || !(bFull || bBoosted) ? One.Element : EGloamElement::Ember;
			Fx->Beam(Bow, UGloamSpellCaster::Raised(End), bFull ? (bBoosted ? 30.f : 20.f) : 8.f, bFull ? 0.2f : 0.1f, Shown);
			Fx->Motes(EGloamMote::Splinter, UGloamSpellCaster::Raised(End), -Way, bFull ? 9 : 4, 300.f, 0.6f, 0.8f);
			if (bFull)
			{
				Fx->Motes(EGloamMote::Dust, From + Way * 60.f, Way, 8, 420.f, 0.4f, 1.2f);
			}
		}
		bool bAny = false;
		for (int32 Place = 0; Place < Hurt.Num(); ++Place)
		{
			AGloamCreature* Each = Hurt[Place];
			if (!IsFit(Each))
			{
				continue;
			}
			FGloamHit Hit = One;
			Hit.Origin = From;
			Hit.Amount *= GloamHarrierWays::DrawShare(W, Share) * GloamHarrierWays::BehindShare(W, Place);
			Hit.bStagger = bFull && IsSmall(Each);
			Hit.PushSpeed = bFull ? 180.f : 40.f;
			const TWeakObjectPtr<AGloamCreature> Weak(Each);
			const FVector Spot = GloamKitLib::FeetOf(Each);
			Caster->Strike(Each, Hit, bCrit);
			if (!Me->IsUp())
			{
				return;
			}
			bAny = true;
			if (Fx)
			{
				Fx->Sparks(UGloamSpellCaster::Raised(Spot), -Way, bFull ? 7 : 4, Hit.Element);
			}
			if (bSplit)
			{
				bSplit = false;                                // once for each shot, on the first foe
				FGloamBarbPlan Child;
				Child.From = Spot;
				Child.Range = 520.f;
				Child.Size = 0.7f;
				Child.Hit = Hit;
				Child.Hit.Amount *= SplitShare * Caster->PowerShare(EGloamPower::SplitBarb);
				Child.Hit.bStagger = false;
				for (int32 Side = -1; Side <= 1; ++Side)
				{
					Child.Direction = TurnedBy(Way, Side * 32.f);
					AGloamBarb::Shoot(Caster, Child, Weak.Get());
				}
			}
		}
		if (bAny && Index == 0)
		{
			Caster->GainMana(Focus);
		}
	}

	const float Chance = Lens().EchoChance;
	if (!bAgain && Chance > 0.f && FMath::FRand() < Chance)
	{
		const TWeakObjectPtr<UGloamLongDraw> Weak(this);
		Caster->Later(GloamFeel::EchoAfter, [Weak, Share]()
		{
			if (UGloamLongDraw* Self = Weak.Get())
			{
				Self->Loose(Share, true);
			}
		});
	}
}

void UGloamLongDraw::Step(float DeltaTime)
{
	Super::Step(DeltaTime);
	if (bDrawing && Caster->HeldSkill() != Row.Spell)
	{
		bDrawing = false;                                      // nobody told it that the draw is over
	}
}

void UGloamLongDraw::Clear()
{
	Super::Clear();
	bDrawing = false;
	bShown = false;
	FullShots = 0;
}

// ---------------------------------------------------------------- Running Shots

bool UGloamRunningShots::IsFull() const
{
	const FGloamHarrierWay W = Plan();
	return W.Growth * HitsNow >= W.Most - 0.001f;
}

bool UGloamRunningShots::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	const FGloamHarrierWay W = Plan();
	const bool bFast = IsFull();
	bool bBoosted = false;
	FGloamBarbPlan Barb;
	Barb.Hit = ShotHit(0.f, bBoosted);
	Barb.Hit.Amount *= W.Main;
	Barb.Hit.PushSpeed = 40.f;
	const FVector Way = GloamKitLib::ShotAim(Caster, Barb.Speed);
	Barb.From = GloamKitLib::Muzzle(Caster, Way);
	Barb.Range = W.Reach * Long();
	Barb.Pierce = 1;
	Barb.FocusPerHit = FMath::Max(-Numbers.Mana, 0.f);
	Barb.SplitShare = Caster->HasPower(EGloamPower::SplitBarb) ? GloamHarrierPathsLocal::SplitShare * Caster->PowerShare(EGloamPower::SplitBarb) : 0.f;
	Barb.bSureCrit = Rank >= 10 && bFast && FullHits >= 4;
	Barb.bTrail = bFast;
	Barb.Size = bBoosted ? 1.5f : 1.f;
	if (Barb.bSureCrit)
	{
		FullHits = 0;
	}
	const TWeakObjectPtr<UGloamRunningShots> Weak(this);
	Barb.OnHit = [Weak](AGloamCreature* Victim, const FVector& At)
	{
		if (UGloamRunningShots* Self = Weak.Get())
		{
			Self->Found();
		}
	};
	const int32 Barbs = 1 + FMath::Clamp(Lens().Extra, 0, 6);
	for (int32 Index = 0; Index < Barbs; ++Index)
	{
		Barb.Direction = GloamHarrierPathsLocal::TurnedBy(Way, (Index - 0.5f * (Barbs - 1)) * 7.f);
		AGloamBarb::Shoot(Caster, Barb);
	}
	if (!Caster->IsEcho())
	{
		SinceGo = 0.f;
		LeadThen = LeadNow();
		bWaits = true;
	}
	const FVector Bow = Me->HandAt(true);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(EGloamMote::Splinter, Bow, Way, 2, 260.f, 0.3f, 0.5f);
	}
	// It sounds higher the faster it gets, so one hears how long the row is.
	GloamKitLib::Say(Caster, EGloamCue::BowShot, Bow, (0.96f + 0.4f * (GloamHarrierWays::RowShare(W, HitsNow) - 1.f)) * FMath::FRandRange(0.97f, 1.04f));
	GloamKitLib::Buzz(Caster, 0.08f, 0.03f);
	return true;
}

void UGloamRunningShots::Found()
{
	SinceHit = 0.f;
	if (StillFor > 0.25f)
	{
		return;                                                // it keeps the row alive, but only shots on the run make it longer
	}
	const bool bBefore = IsFull();
	HitsNow = FMath::Min(HitsNow + 1, 40);
	FullHits += bBefore ? 1 : 0;
	if (!bBefore && IsFull())
	{
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Ring(Feet(), 120.f, 0.3f, EGloamElement::Ember);
			Fx->Motes(EGloamMote::Star, UGloamSpellCaster::Raised(Feet()), FVector::UpVector, 10, 240.f, 0.8f, 0.9f);
		}
		GloamKitLib::Say(Caster, EGloamCue::MarkSet, Feet(), 1.4f);
		GloamKitLib::Buzz(Caster, 0.25f, 0.06f);
	}
}

void UGloamRunningShots::EndRow()
{
	if (IsFull())
	{
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Motes(EGloamMote::Dust, Feet(), FVector::UpVector, 8, 130.f, 1.f);
		}
	}
	HitsNow = 0;
	FullHits = 0;
}

void UGloamRunningShots::Step(float DeltaTime)
{
	Super::Step(DeltaTime);
	const AGloamWizard* Me = Hero();
	if (!Me)
	{
		return;
	}
	const FGloamHarrierWay W = Plan();
	StillFor = Me->GetVelocity().Size2D() < 60.0 && !Me->IsRushing() ? StillFor + DeltaTime : 0.f;
	SinceHit += DeltaTime;
	if (HitsNow > 0 && (StillFor >= W.Rest || SinceHit >= W.Hold))
	{
		EndRow();
	}
	// The caster's own interval runs on; the row only cuts its end off.
	SinceGo += DeltaTime;
	if (bWaits && HitsNow > 0 && SinceGo >= OldCooldown() / GloamHarrierWays::RowShare(W, HitsNow) - LeadThen)
	{
		bWaits = false;
		Caster->ClearCooldown(Row.Spell);
	}
}

void UGloamRunningShots::Clear()
{
	Super::Clear();
	HitsNow = 0;
	FullHits = 0;
	bWaits = false;
}

// ---------------------------------------------------------------- All Round

bool UGloamAllRound::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	const FGloamHarrierWay W = Plan();
	if (Caster->IsEcho())
	{
		Volley();                                              // once more, but without the leap
		return true;
	}
	const FVector Stick = Me->GetLastMovementInputVector().GetSafeNormal2D();
	const FVector Way = Stick.IsNearlyZero() ? -Me->GetAim() : Stick;    // nobody steers: back, away from what he looks at
	const FVector From = Feet();
	if (!Me->Rush(Way, W.Radius * Long(), W.Seconds, true))
	{
		Volley();
		return true;
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(EGloamMote::Dust, From, -Way, 14, 300.f, 0.7f, 1.3f);
	}
	GloamKitLib::Say(Caster, EGloamCue::Slipstep, From, 1.25f);
	const TWeakObjectPtr<UGloamAllRound> Weak(this);
	Caster->Later(W.Seconds, [Weak]()
	{
		if (UGloamAllRound* Self = Weak.Get())
		{
			Self->Volley();
		}
	});
	return true;
}

void UGloamAllRound::Volley()
{
	AGloamWizard* Me = Hero();
	if (!Me || !Me->IsUp())
	{
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	const FGloamHarrierWay W = Plan();
	bool bBoosted = false;
	FGloamBarbPlan Bolt;
	Bolt.Hit = ShotHit(0.f, bBoosted);
	Bolt.Hit.Amount *= W.Main;
	Bolt.Hit.PushSpeed = 200.f;
	Bolt.Speed = 1900.f;
	const FVector Way = GloamKitLib::ShotAim(Caster, Bolt.Speed);
	Bolt.From = Feet();
	Bolt.Range = W.Reach * Long();
	Bolt.bReturns = RankNow() >= 10;
	Bolt.Size = bBoosted ? 1.4f : 0.9f;
	// Five close together to where he looks, the others evenly round.
	constexpr int32 Front = 5;
	for (int32 Index = 0; Index < Front; ++Index)
	{
		Bolt.Direction = GloamHarrierPathsLocal::TurnedBy(Way, (Index - 2) * 5.f);
		AGloamBarb::Shoot(Caster, Bolt);
	}
	const int32 Round = FMath::Max(W.Count - Front, 0) + 2 * FMath::Clamp(Lens().Extra, 0, 6);
	for (int32 Index = 1; Index <= Round; ++Index)
	{
		Bolt.Direction = GloamHarrierPathsLocal::TurnedBy(Way, Index * 360.f / (Round + 1));
		AGloamBarb::Shoot(Caster, Bolt);
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Arc(Feet() + FVector(0.0, 0.0, 85.0), Way, 170.f, 360.f, 0.18f, Bolt.Hit.Element);
		Fx->Motes(EGloamMote::Splinter, UGloamSpellCaster::Raised(Feet()), FVector::UpVector, 16, 420.f, 1.f, 0.7f);
	}
	Me->Perform(EGloamAct::Volley, 0.4f, 0.05f);
	GloamKitLib::Say(Caster, EGloamCue::BowVolley, Feet(), FMath::FRandRange(0.9f, 0.98f));
	Me->Shake(0.12f);
	GloamKitLib::Buzz(Caster, 0.3f, 0.08f);
	PackPounces(35.f);
}

// ---------------------------------------------------------------- Threaded Volley

bool UGloamThreadedVolley::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	const FGloamHarrierWay W = Plan();
	if (Caster->IsEcho())
	{
		if (BoltsLeft <= 0)
		{
			bStrong = false;
			Each = HitNow(W.Main);
			Clock = 0.f;
		}
		BoltsLeft += 3;                                        // the stream goes on for three more
		return true;
	}
	Each = ShotHit(0.f, bStrong);
	Each.Amount *= W.Main;
	Each.PushSpeed = 25.f;                                     // they must not throw their own foe out of the line
	Bitten.Reset();
	BoltsLeft = W.Count + FMath::Clamp(Lens().Extra, 0, 6);
	Clock = W.Every;
	--BoltsLeft;
	Bolt(false);
	PackPounces(35.f);
	return true;
}

void UGloamThreadedVolley::Bolt(bool bLast)
{
	AGloamWizard* Me = Hero();
	const FGloamHarrierWay W = Plan();
	FGloamBarbPlan Barb;
	Barb.Speed = 2100.f;
	const FVector Way = GloamKitLib::ShotAim(Caster, Barb.Speed);
	Barb.From = GloamKitLib::Muzzle(Caster, Way);
	Barb.Direction = Way;
	Barb.Range = W.Reach * Long();
	Barb.Hit = Each;
	Barb.bTrail = true;
	const bool bPins = bLast && RankNow() >= 10;
	Barb.Size = bPins ? 1.5f : (bStrong ? 1.3f : 0.9f);
	const TWeakObjectPtr<UGloamThreadedVolley> Weak(this);
	Barb.Scale = [Weak, W, bPins](AGloamCreature* Victim)
	{
		UGloamThreadedVolley* Self = Weak.Get();
		int32 Before = 0;
		if (Self)
		{
			int32& Count = Self->Bitten.FindOrAdd(Victim);
			Before = Count++;
		}
		return GloamHarrierWays::RowShare(W, Before) * (bPins ? 2.f : 1.f);
	};
	if (bPins)
	{
		const float Seconds = W.Hold;
		Barb.OnHit = [Seconds](AGloamCreature* Victim, const FVector& At)
		{
			if (GloamHarrierPathsLocal::IsFit(Victim))
			{
				Victim->Root(Seconds);
			}
		};
	}
	AGloamBarb::Shoot(Caster, Barb);

	Me->FaceFor(Way, 0.2f);
	const FVector Bow = Me->HandAt(true);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(EGloamMote::Splinter, Bow, Way, 2, 320.f, 0.25f, 0.6f);
	}
	GloamKitLib::Say(Caster, EGloamCue::BowShot, Bow, bPins ? 0.75f : FMath::FRandRange(1.05f, 1.16f));
	GloamKitLib::Buzz(Caster, bPins ? 0.35f : 0.12f, 0.04f);
}

void UGloamThreadedVolley::Step(float DeltaTime)
{
	Super::Step(DeltaTime);
	const AGloamWizard* Me = Hero();
	if (BoltsLeft <= 0 || !Me)
	{
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	Clock -= DeltaTime;
	for (int32 Most = 3; BoltsLeft > 0 && Clock <= 0.f && Most > 0; --Most)
	{
		Clock += Plan().Every / FMath::Max(GloamKitLib::SheetOf(Caster).CastRate, 0.1f);
		--BoltsLeft;
		Bolt(BoltsLeft == 0);
	}
}

void UGloamThreadedVolley::Clear()
{
	Super::Clear();
	BoltsLeft = 0;
	Bitten.Reset();
}

// ---------------------------------------------------------------- Tripwire: the wire

void AGloamTripwire::Join(UGloamSpellCaster* InCaster, AGloamSnare* InFrom, AGloamSnare* InTo, const FGloamHit& InHit, float InWidth, float InRest, bool bInPulls)
{
	SourceCaster = InCaster;
	FromEnd = InFrom;
	ToEnd = InTo;
	Hit = InHit;
	Width = InWidth;
	Rest = InRest;
	bPulls = bInPulls;
	for (const AGloamSnare* Post : { InFrom, InTo })
	{
		if (USceneComponent* Joint = AddBody(TEXT("SM_FxShard"), GloamHarrierPathsLocal::SteelTint, 1.2f, FVector(2.6, 0.9, 0.9)))
		{
			Joint->SetWorldLocationAndRotation(GloamKitLib::FeetOf(Post) + FVector(0.0, 0.0, 30.0), FRotator(90.f, 0.f, 0.f));
		}
	}
	Tighten(true);
}

void AGloamTripwire::Tighten(bool bOn)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx || (bOn && Line != 0))
	{
		return;
	}
	if (Line != 0)
	{
		Fx->EndPool(Line);
		Line = 0;
	}
	if (bOn && BodyJoints.Num() >= 2)
	{
		Line = Fx->Chain(BodyJoints[0], BodyJoints[1], Hit.Element);
		GloamKitLib::Say(this, EGloamCue::SnareSet, GetActorLocation(), 1.5f);
	}
}

void AGloamTripwire::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	const AGloamSnare* First = FromEnd.Get();
	const AGloamSnare* Last = ToEnd.Get();
	if (!From || !First || !Last || !First->IsOpen() || !Last->IsOpen())
	{
		Destroy();                                             // a snare has shut: nothing holds the wire any more
		return;
	}
	const FGloamCredit Credit(From, this);
	if (RestLeft > 0.f)
	{
		RestLeft -= DeltaTime;
		if (RestLeft <= 0.f)
		{
			Tighten(true);
		}
		return;
	}
	const FVector A = GloamKitLib::FeetOf(First);
	const FVector B = GloamKitLib::FeetOf(Last);
	const TArray<AGloamCreature*> Found = GloamKitLib::FoesOnLine(From, A, B, Width);
	if (Found.Num() == 0)
	{
		return;
	}
	RestLeft = Rest;
	Tighten(false);
	const FVector Middle = (A + B) * 0.5;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Beam(A + FVector(0.0, 0.0, 30.0), B + FVector(0.0, 0.0, 30.0), 16.f, 0.2f, Hit.Element);
		if (bPulls)
		{
			Fx->Ring(Middle, 160.f, 0.25f, Hit.Element);
		}
	}
	GloamKitLib::Say(this, EGloamCue::SnareSnap, Middle, 1.3f);
	GloamKitLib::Buzz(this, 0.25f, 0.07f);
	for (AGloamCreature* Each : Found)
	{
		if (!GloamHarrierPathsLocal::IsFit(Each))
		{
			continue;
		}
		FGloamHit Own = Hit;
		Own.Origin = Middle;
		const float Off = static_cast<float>(FVector::Dist2D(Each->GetActorLocation(), Middle));
		Own.PushSpeed = bPulls && !GloamKitLib::IsBoss(Each) ? -FMath::Min(Off / 0.18f, 2600.f) : 0.f;    // as far as the middle
		const FVector At = Each->GetActorLocation();
		From->Strike(Each, Own);
		if (IsActorBeingDestroyed())
		{
			return;
		}
		if (GloamHarrierPathsLocal::IsFit(Each))
		{
			Each->Weaken(0.25f, 4.f);
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Sparks(FVector(At.X, At.Y, 30.0), FVector::UpVector, 6, Hit.Element);
		}
	}
}

void AGloamTripwire::EndPlay(const EEndPlayReason::Type Reason)
{
	Tighten(false);
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Tripwire: the skill

bool UGloamTripwirePath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	const FVector Spot = GloamKitLib::Flat(Caster->PickGround(Numbers.Range, 0.3f));
	const FVector Ahead = (Spot - Feet()).GetSafeNormal2D(UE_SMALL_NUMBER, Me->GetAim());
	const FVector Side(-Ahead.Y, Ahead.X, 0.0);
	if (Caster->IsEcho())
	{
		Lay(GloamKitLib::Footing(Caster, Spot, Spot + Side * 340.f), Numbers, Rank);
		return true;
	}
	const int32 Count = 1 + FMath::Clamp(Lens().Extra, 0, 3);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Off = (Index % 2 == 0 ? 1.f : -1.f) * ((Index + 1) / 2) * 340.f;
		Lay(Index == 0 ? Spot : GloamKitLib::Footing(Caster, Spot, Spot + Side * Off), Numbers, Rank);
	}
	return true;
}

void UGloamTripwirePath::Lay(const FVector& Spot, const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const FGloamHarrierWay W = Plan();
	const int32 Extra = FMath::Clamp(Lens().Extra, 0, 3);
	Laid.RemoveAll([](const TWeakObjectPtr<AGloamSnare>& Each) { return !Each.IsValid() || !Each->IsOpen(); });
	Wires.RemoveAll([](const TWeakObjectPtr<AGloamTripwire>& Each) { return !Each.IsValid(); });
	UGloamFx* Fx = UGloamFx::Get(Caster);
	while (Laid.Num() >= W.Count + Extra)
	{
		if (AGloamSnare* Oldest = Laid[0].Get())
		{
			if (Fx)
			{
				Fx->Motes(EGloamMote::Chip, Oldest->GetActorLocation(), FVector::UpVector, 6, 160.f, 0.7f, 0.7f);
			}
			for (const TWeakObjectPtr<AGloamTripwire>& Each : Wires)
			{
				if (Each.IsValid() && Each->Joins(Oldest))
				{
					Each->Destroy();
				}
			}
			Oldest->Destroy();
		}
		Laid.RemoveAt(0);
		Wires.RemoveAll([](const TWeakObjectPtr<AGloamTripwire>& Each) { return !Each.IsValid(); });
	}

	FGloamSnarePlan Trap;
	Trap.Radius = Numbers.Radius > 0.f ? Numbers.Radius : 180.f;
	Trap.Seconds = W.Seconds * Long();
	Trap.WeakenShare = 0.25f;
	Trap.Hit = HitNow(W.Main);
	AGloamSnare* Fresh = GloamKitLib::Spawn<AGloamSnare>(Caster->GetWorld(), GloamKitLib::Flat(Spot));
	if (!Fresh)
	{
		return;
	}
	Fresh->Set(Caster, Trap);
	Caster->Remember(Fresh);

	// Wires to the nearest ones first, for as long as there are any left.
	TArray<AGloamSnare*> Others;
	for (const TWeakObjectPtr<AGloamSnare>& Each : Laid)
	{
		if (Each.IsValid())
		{
			Others.Add(Each.Get());
		}
	}
	Others.Sort([&Spot](const AGloamSnare& A, const AGloamSnare& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Spot) < FVector::DistSquared2D(B.GetActorLocation(), Spot);
	});
	for (AGloamSnare* Other : Others)
	{
		if (Wires.Num() >= W.Count - 1 + Extra || FVector::Dist2D(Other->GetActorLocation(), Spot) > W.Reach * Long()
			|| !GloamKitLib::OpenBetween(Caster, GloamKitLib::FeetOf(Other), Spot))
		{
			continue;
		}
		if (AGloamTripwire* Wire = GloamKitLib::Spawn<AGloamTripwire>(Caster->GetWorld(), (GloamKitLib::FeetOf(Other) + GloamKitLib::Flat(Spot)) * 0.5))
		{
			FGloamHit Trip = HitNow(W.Side);
			Trip.bStagger = true;
			Caster->Remember(Wire);
			Wire->Join(Caster, Other, Fresh, Trip, W.Radius, W.Rest, Rank >= 10);
			Wires.Add(Wire);
		}
	}
	Laid.Add(Fresh);

	if (Fx)
	{
		Fx->Beam(Hero()->HandAt(false), Spot + FVector(0.0, 0.0, 12.0), 5.f, 0.14f, Trap.Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Trap.Hit.Element), Spot + FVector(0.0, 0.0, 10.0), FVector::UpVector, 8, 200.f, 0.8f);
	}
	GloamKitLib::Say(Caster, EGloamCue::SnareSet, Spot, FMath::FRandRange(0.95f, 1.05f));
}

void UGloamTripwirePath::Clear()
{
	Super::Clear();
	for (const TWeakObjectPtr<AGloamTripwire>& Each : Wires)
	{
		if (Each.IsValid())
		{
			Each->Destroy();
		}
	}
	for (const TWeakObjectPtr<AGloamSnare>& Each : Laid)
	{
		if (Each.IsValid())
		{
			Each->Destroy();
		}
	}
	Wires.Reset();
	Laid.Reset();
}

// ---------------------------------------------------------------- Thrown Net

void AGloamThrownNet::Throw(UGloamSpellCaster* InCaster, const FVector& From, const FGloamNetPlan& InPlan, const TArray<TWeakObjectPtr<AGloamCreature>>& Skip)
{
	AGloamThrownNet* Thing = InCaster ? GloamKitLib::Spawn<AGloamThrownNet>(InCaster->GetWorld(), GloamKitLib::Flat(From)) : nullptr;
	if (!Thing)
	{
		return;
	}
	Thing->SourceCaster = InCaster;
	Thing->Net = InPlan;
	Thing->Past = Skip;
	for (int32 Index = 0; Index < 12; ++Index)
	{
		Thing->AddBody(TEXT("SM_FxShard"), GloamElementColour(InPlan.Hit.Element), 2.5f, FVector(1.2, 0.5, 0.5));
	}
	Thing->Spread(26.f, 95.f);
	InCaster->Remember(Thing);
}

// Two rings of cords. They lie along the rim, so together they look like the meshes of a net.
void AGloamThrownNet::Spread(float Size, float Height)
{
	const int32 Half = BodyJoints.Num() / 2;
	for (int32 Index = 0; Index < BodyJoints.Num(); ++Index)
	{
		if (!BodyJoints[Index])
		{
			continue;
		}
		const bool bOuter = Index < Half;
		const float Yaw = (Index % FMath::Max(Half, 1)) * 360.f / FMath::Max(Half, 1) + (bOuter ? 0.f : 30.f) + (bOpen ? 0.f : Age * 420.f);
		const float Ring = Size * (bOuter ? 0.95f : 0.5f);
		const FVector Out = FRotator(0.f, Yaw, 0.f).Vector();
		const double Length = FMath::Max(Ring * 1.05f / 20.f, 0.4f);
		BodyJoints[Index]->SetRelativeLocationAndRotation(Out * Ring + FVector(0.0, 0.0, Height), FRotator(0.f, Yaw + 90.f, 0.f));
		BodyJoints[Index]->SetRelativeScale3D(FVector(Length, 0.6, 0.4));
	}
}

void AGloamThrownNet::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	if (!From || !Wielder())
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	Age += DeltaTime;
	if (!bOpen)
	{
		const FVector Here = GloamKitLib::Flat(GetActorLocation());
		const FVector Gap = Net.To - Here;
		const float Stride = Net.Speed * DeltaTime;
		FVector Next = Here + Gap.GetClampedToMaxSize(Stride);
		const FVector Wall = GloamKitLib::StopAtWall(From, Here, Next);
		bool bEnd = Gap.Size() <= Stride || Age > 2.f;
		if (FVector::Dist2D(Wall, Next) > 2.0)
		{
			bEnd = true;
			Next = Here;                                       // in front of the wall, so that the net sees the room
		}
		TArray<AGloamCreature*> Met = GloamKitLib::FoesOnLine(From, Here, Next, 45.f);
		Met.RemoveAll([this](const AGloamCreature* Who)
		{
			return Past.ContainsByPredicate([Who](const TWeakObjectPtr<AGloamCreature>& One) { return One.Get() == Who; });
		});
		if (Met.Num() > 0)
		{
			Next = GloamKitLib::FeetOf(Met[0]);
			bEnd = true;
		}
		SetActorLocation(Next);
		Spread(FMath::Lerp(26.f, 60.f, FMath::Clamp(Age * 3.f, 0.f, 1.f)), 95.f);
		if (bEnd)
		{
			Open();
		}
		return;
	}

	const float Fade = FMath::Clamp((Net.HoldSeconds - Age) / 0.3f, 0.f, 1.f);
	Spread(Net.Radius * FMath::Clamp(Age / 0.12f, 0.2f, 1.f), FMath::Lerp(95.f, 14.f, FMath::Clamp(Age / 0.16f, 0.f, 1.f)) - 12.f * (1.f - Fade));
	for (int32 Index = 0; Net.bThrowsOn && Index < Caught.Num(); ++Index)
	{
		const AGloamCreature* Each = Caught[Index].Get();
		if (Each && Each->IsUp())
		{
			Places[Index] = GloamKitLib::FeetOf(Each);
			continue;
		}
		// It has fallen in the net. The net goes on to the nearest one that is not in it already.
		const TArray<TWeakObjectPtr<AGloamCreature>>& Those = Caught;
		const FVector Spot = Places[Index];
		AGloamCreature* Next = GloamHarrierPathsLocal::Nearest(From, Spot, 900.f, [&Those](const AGloamCreature* Who)
		{
			return Those.ContainsByPredicate([Who](const TWeakObjectPtr<AGloamCreature>& One) { return One.Get() == Who; });
		});
		Net.bThrowsOn = false;
		if (Next)
		{
			FGloamNetPlan Again = Net;
			Again.To = GloamKitLib::FeetOf(Next);
			AGloamThrownNet::Throw(From, Spot, Again, Caught);
			GloamKitLib::Say(this, EGloamCue::HookThrow, Spot, 1.3f);
		}
	}
	if (Age > Net.HoldSeconds)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Leaf, GetActorLocation() + FVector(0.0, 0.0, 12.0), FVector::UpVector, 8, 120.f, 1.f, 0.8f, FLinearColor(0.2f, 0.4f, 0.38f));
		}
		Destroy();
	}
}

void AGloamThrownNet::Open()
{
	UGloamSpellCaster* From = Source();
	bOpen = true;
	Age = 0.f;
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(At, Net.Radius, 0.16f, Net.Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Net.Hit.Element), At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 18, 340.f, 0.9f);
	}
	GloamKitLib::Say(this, EGloamCue::SnareSnap, At, 0.85f);
	GloamKitLib::Buzz(this, 0.3f, 0.09f);
	const TArray<AGloamCreature*> Struck = GloamKitLib::StrikeRound(From, At, Net.Radius, Net.Hit);
	if (IsActorBeingDestroyed())
	{
		return;
	}
	for (AGloamCreature* Each : Struck)
	{
		if (!IsValid(Each))
		{
			continue;
		}
		Caught.Add(Each);
		Places.Add(GloamKitLib::FeetOf(Each));
		if (Each->IsUp())
		{
			if (!GloamKitLib::IsBoss(Each))
			{
				Each->Root(Net.HoldSeconds);                   // a boss is only slowed, by the chill of the brine
			}
			Each->Weaken(0.25f, 4.f);
		}
	}
}

bool UGloamThrownNetPath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	const FGloamHarrierWay W = Plan();
	const FVector From = Feet();
	FGloamNetPlan Net;
	Net.Speed = W.Speed;
	Net.Radius = W.Radius * GloamKitLib::AreaOf(Caster, Row.Spell);
	Net.HoldSeconds = W.Hold * Long();
	Net.bThrowsOn = Rank >= 10;
	Net.Hit = HitNow(W.Main);
	Net.To = GloamKitLib::Flat(Caster->PickGround(W.Reach * Long(), 0.35f));
	const FVector Way = Net.To - From;
	const int32 Count = 1 + FMath::Clamp(Lens().Extra, 0, 4);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Turn = (Index % 2 == 0 ? 1.f : -1.f) * ((Index + 1) / 2) * 26.f;
		Net.To = From + GloamHarrierPathsLocal::TurnedBy(Way, Turn);
		AGloamThrownNet::Throw(Caster, From, Net);
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(EGloamMote::Splash, Me->HandAt(false), Way.GetSafeNormal2D(), 8, 380.f, 0.4f, 0.7f);
	}
	GloamKitLib::Say(Caster, EGloamCue::HookThrow, From, 0.9f);
	GloamKitLib::Buzz(Caster, 0.15f, 0.05f);
	return true;
}

// ---------------------------------------------------------------- Fetch

bool UGloamFetch::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	if (Caster->IsEcho())
	{
		bSecond = Errand != EErrand::None;
		return bSecond || Go(GloamKitLib::Quarry(Caster, Plan().Reach * Long(), 60.f));
	}
	return Go(GloamKitLib::Quarry(Caster, Plan().Reach * Long(), 40.f));     // nobody there: the focus is kept
}

bool UGloamFetch::Go(AGloamCreature* Whom)
{
	AGloamHound* Mine = Errand != EErrand::None && Dog.IsValid() && Dog->IsUp() ? Dog.Get() : Pup();
	if (!Mine || !GloamHarrierPathsLocal::IsFit(Whom))
	{
		return false;
	}
	Dog = Mine;
	Prey = Whom;
	Errand = EErrand::Runs;
	Time = 0.f;
	StuckFor = 0.f;
	GloamKitLib::Say(Caster, EGloamCue::HoundBark, Feet(), 1.35f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(GloamKitLib::FeetOf(Whom), GloamKitLib::RadiusOf(Whom) + 60.f, 0.3f, Caster->ElementOf(Row.Spell));
	}
	SendOthers(Mine, Whom, Plan().Seconds * Long());
	return true;
}

void UGloamFetch::Step(float DeltaTime)
{
	Super::Step(DeltaTime);
	if (Errand == EErrand::None)
	{
		return;
	}
	AGloamHound* Mine = Dog.Get();
	AGloamCreature* Whom = Prey.Get();
	if (!Mine || !Mine->IsUp())
	{
		Errand = EErrand::None;
		bSecond = false;
		return;
	}
	if (!GloamHarrierPathsLocal::IsFit(Whom))
	{
		Done();
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	const FGloamHarrierWay W = Plan();
	Time += DeltaTime;
	Mine->Lead(0.2f);
	const FVector There = GloamKitLib::FeetOf(Whom);
	const FVector Gap = There - GloamKitLib::FeetOf(Mine);
	const FVector Home = Feet();

	if (Errand == EErrand::Runs)
	{
		if (Gap.Size() - GloamKitLib::RadiusOf(Whom) > 75.0)
		{
			Mine->LeadRun(Gap, W.Speed, Gap, DeltaTime);
			if (Time > 3.f)
			{
				Done();                                        // no way to it
			}
			return;
		}
		// Counted before the bite, because the bite may end it all.
		bDrags = GloamHarrierPathsLocal::IsSmall(Whom) && GloamKitLib::CanBeMoved(Whom);
		const float WayHome = FMath::Max(static_cast<float>(FVector::Dist2D(There, Home)) - W.Radius, 0.f);
		HoldFor = bDrags ? WayHome / FMath::Max(W.Growth, 1.f) + 0.25f : W.Hold;
		Errand = EErrand::Holds;
		Time = 0.f;
		Mine->LeadBite(Whom, W.Main, true);
		if (Errand == EErrand::Holds && GloamHarrierPathsLocal::IsFit(Prey.Get()))
		{
			Prey->Root(HoldFor);
		}
		return;
	}

	if (bDrags)
	{
		const FVector Pull = Home - There;
		const double Far = Pull.Size() - W.Radius;
		if (Far <= 2.0)
		{
			Done();
			return;
		}
		const FVector Way = Pull.GetSafeNormal2D();
		StuckFor = GloamKitLib::Carry(Whom, Way * FMath::Min(static_cast<double>(W.Growth * DeltaTime), Far)) ? 0.f : StuckFor + DeltaTime;
		// The hound goes backwards in front of it, teeth in its coat.
		const FVector Place = GloamKitLib::FeetOf(Whom) + Way * (GloamKitLib::RadiusOf(Whom) + 48.f);
		GloamKitLib::Carry(Mine, (Place - GloamKitLib::FeetOf(Mine)).GetClampedToMaxSize(W.Speed * DeltaTime));
		Mine->LeadRun(FVector::ZeroVector, 0.f, -Way, DeltaTime);
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Motes(EGloamMote::Dust, There + FVector(0.0, 0.0, 8.0), -Way, 1, 90.f, 0.8f, 1.1f);
		}
		if (StuckFor > 0.3f)
		{
			Done();
			return;
		}
	}
	else
	{
		Mine->LeadRun(FVector::ZeroVector, 0.f, Gap, DeltaTime);
	}
	if (Time > HoldFor + (bDrags ? 0.6f : 0.f))
	{
		Done();
	}
}

void UGloamFetch::Done()
{
	Errand = EErrand::None;
	AGloamHound* Mine = Dog.Get();
	AGloamCreature* Old = Prey.Get();
	if (!Mine || !Mine->IsUp())
	{
		bSecond = false;
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	const float Seconds = Plan().Seconds * Long();
	if (RankNow() >= 10)
	{
		const FVector At = GloamKitLib::FeetOf(Mine);
		Mine->Howl();
		GloamKitLib::Say(Caster, EGloamCue::HoundBark, At, 0.5f);
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Ring(At, 500.f, 0.4f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 14, 300.f, 1.f, 1.3f);
		}
		TArray<AGloamCreature*> Around;
		Caster->Gather(At, 500.f, Around);
		for (AGloamCreature* Each : Around)
		{
			Each->Weaken(0.25f, Seconds);
		}
	}
	Mine->Rouse(GloamHarrierPathsLocal::IsFit(Old) ? Old : nullptr, Seconds, true);
	if (bSecond)
	{
		bSecond = false;
		AGloamCreature* Next = GloamHarrierPathsLocal::Nearest(Caster, Feet() + Hero()->GetAim() * 300.f, Plan().Reach * Long(),
			[Old](const AGloamCreature* Who) { return Who == Old; });
		Go(Next);
	}
}

void UGloamFetch::Clear()
{
	Super::Clear();
	Errand = EErrand::None;
	bSecond = false;
	Dog.Reset();
	Prey.Reset();
}

// ---------------------------------------------------------------- Stay Close

bool UGloamStayClose::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const FGloamHarrierWay W = Plan();
	if (Caster->IsEcho() && TimeLeft > 0.f)
	{
		++Blows;                                               // one more blow stopped, and one more bite
		++Bites;
		return true;
	}
	AGloamHound* Mine = Pup();
	if (!Mine)
	{
		return false;                                          // it is lying down: keep the focus
	}
	Dog = Mine;
	TimeLeft = W.Seconds * Long();
	Blows = W.Count;
	Bites = FMath::Min(W.Count, 3);
	ToBite.Reset();
	BiteTime = 0.f;
	Mine->KeepUp(true);
	Mine->Howl();
	GloamKitLib::Say(Caster, EGloamCue::HoundBark, Feet(), 0.85f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Feet(), 130.f, 0.35f, Caster->ElementOf(Row.Spell));
	}
	SendOthers(Mine, GloamKitLib::Quarry(Caster, Numbers.Range, 60.f), 4.f);
	return true;
}

float UGloamStayClose::TakeBlow(FGloamHit& Hit, AActor* Causer)
{
	AGloamHound* Mine = Dog.Get();
	AGloamCreature* Who = ::Cast<AGloamCreature>(Causer);
	// Not for what burns or lies on the floor: only for blows of somebody.
	if (TimeLeft <= 0.f || Blows <= 0 || Hit.Amount <= 0.f || !Hit.bStatus || !Mine || !Mine->IsUp() || !GloamSides::IsFoe(Who))
	{
		return Hit.Amount;
	}
	--Blows;
	Hit.bStatus = false;
	Hit.PushSpeed = 0.f;
	const FVector Home = Feet();
	const FVector Way = (GloamKitLib::FeetOf(Who) - Home).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Arc(Home + FVector(0.0, 0.0, 70.0), Way, 110.f, 120.f, 0.18f, EGloamElement::Force);
		Fx->Sparks(UGloamSpellCaster::Raised(Home + Way * 70.f), Way, 9, EGloamElement::Force);
	}
	GloamKitLib::Say(Caster, EGloamCue::GuardHit, Home, 1.2f);
	GloamKitLib::Buzz(Caster, 0.3f, 0.08f);
	if (Bites > 0 && Who->IsUp())
	{
		--Bites;
		ToBite.Add(Who);                                       // a step later: this is asked in the middle of the foe's blow
	}
	return 0.f;
}

void UGloamStayClose::Step(float DeltaTime)
{
	Super::Step(DeltaTime);
	if (TimeLeft <= 0.f)
	{
		return;
	}
	const AGloamWizard* Me = Hero();
	AGloamHound* Mine = Dog.Get();
	if (!Me || !Mine || !Mine->IsUp())
	{
		TimeLeft = 0.f;
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	TimeLeft -= DeltaTime;
	Mine->Lead(0.2f);
	const FVector Home = Feet();
	const FVector Here = GloamKitLib::FeetOf(Mine);
	Pulse -= DeltaTime;
	if (Pulse <= 0.f)
	{
		Pulse = 0.8f;
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Ring(Home, 105.f, 0.5f, Caster->ElementOf(Row.Spell));       // as long as it is there, the hero sees it
		}
	}

	if (ToBite.Num() > 0)
	{
		AGloamCreature* Whom = ToBite[0].Get();
		BiteTime += DeltaTime;
		if (!GloamHarrierPathsLocal::IsFit(Whom) || FVector::Dist2D(Here, Whom->GetActorLocation()) > 900.0)
		{
			ToBite.RemoveAt(0);
			BiteTime = 0.f;
			return;
		}
		const FVector Gap = GloamKitLib::FeetOf(Whom) - Here;
		const bool bThere = Gap.Size() - GloamKitLib::RadiusOf(Whom) < 80.0;
		if (!bThere && BiteTime < 0.7f)
		{
			Mine->LeadRun(Gap, 1500.f, Gap, DeltaTime);
			return;
		}
		ToBite.RemoveAt(0);
		BiteTime = 0.f;
		if (bThere)
		{
			Mine->LeadBite(Whom, Plan().Main, true);
		}
		return;                                                // that may have ended the fight
	}

	if (Blows <= 0 || TimeLeft <= 0.f)
	{
		Leave(Blows <= 0 && RankNow() >= 10);
		return;
	}
	// Between the hero and whoever is nearest to him.
	const AGloamCreature* Threat = GloamHarrierPathsLocal::Nearest(Caster, Home, 900.f, [](const AGloamCreature*) { return false; });
	const FVector Way = Threat ? (GloamKitLib::FeetOf(Threat) - Home).GetSafeNormal2D(UE_SMALL_NUMBER, Me->GetAim()) : Me->GetAim();
	const FVector Gap = Home + Way * 85.f - Here;
	Mine->LeadRun(Gap.Size() > 22.0 ? Gap : FVector::ZeroVector, FMath::Clamp(static_cast<float>(Gap.Size()) * 7.f, 200.f, 1000.f), Way, DeltaTime);
}

void UGloamStayClose::Leave(bool bHowls)
{
	TimeLeft = 0.f;
	ToBite.Reset();
	AGloamHound* Mine = Dog.Get();
	if (!Mine)
	{
		return;
	}
	Mine->KeepUp(false);
	if (!bHowls)
	{
		return;
	}
	Mine->Rouse(nullptr, Plan().Rest, true);
	Mine->Howl();
	const FVector At = GloamKitLib::FeetOf(Mine);
	GloamKitLib::Say(Caster, EGloamCue::HoundBark, At, 0.5f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(At, 260.f, 0.4f, EGloamElement::Ember);
		Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 14, 300.f, 1.f, 1.3f);
	}
}

void UGloamStayClose::Clear()
{
	Super::Clear();
	TimeLeft = 0.f;
	ToBite.Reset();
	if (AGloamHound* Mine = Dog.Get())
	{
		Mine->KeepUp(false);
	}
	Dog.Reset();
}

// ---------------------------------------------------------------- Carried Smoke

bool UGloamCarriedSmoke::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	if (!Hero())
	{
		return false;
	}
	End();
	const FGloamHarrierWay W = Plan();
	const FVector At = Feet();
	TimeLeft = W.Seconds * Long();
	Radius = W.Radius * GloamKitLib::AreaOf(Caster, Row.Spell);
	Beat = 0.f;
	BurnBeat = 0.4f;
	Billow = 0.f;
	bHidden = true;
	Veil(true);
	LoadSmokeShot(1.f + W.Growth);
	if (AGloamLastSeen* Spot = GloamKitLib::Spawn<AGloamLastSeen>(Caster->GetWorld(), At))
	{
		Caster->Remember(Spot);
		Seen = Spot;
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Mark = Fx->Pool(At, Radius, TimeLeft, Caster->ElementOf(Row.Spell));
		Fx->Ring(At, Radius, 0.3f, Caster->ElementOf(Row.Spell));
		Fx->Motes(EGloamMote::Smoke, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 34, Radius * 1.4f, 1.f, 2.f, GloamHarrierPathsLocal::SmokeGrey);
	}
	GloamKitLib::Say(Caster, EGloamCue::SmokePuff, At, 1.1f);
	GloamKitLib::Buzz(Caster, 0.2f, 0.12f);
	return true;
}

float UGloamCarriedSmoke::TakeBlow(FGloamHit& Hit, AActor* Causer)
{
	if (TimeLeft > 0.f && Causer && FVector::Dist2D(Causer->GetActorLocation(), Feet()) > Radius)
	{
		Hit.Amount *= 1.f - Plan().Most;
	}
	return Hit.Amount;
}

void UGloamCarriedSmoke::Step(float DeltaTime)
{
	Super::Step(DeltaTime);
	if (TimeLeft <= 0.f)
	{
		return;
	}
	TimeLeft -= DeltaTime;
	const AGloamWizard* Me = Hero();
	if (TimeLeft <= 0.f || !Me)
	{
		End();
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	const FGloamHarrierWay W = Plan();
	const FVector At = Feet();
	UGloamFx* Fx = UGloamFx::Get(Caster);
	if (Fx && Mark != 0)
	{
		Fx->MovePool(Mark, At);
	}

	const bool bNow = SinceShot() >= W.Rest;
	if (bNow != bHidden)
	{
		bHidden = bNow;
		Veil(bHidden);
		if (bHidden)
		{
			LoadSmokeShot(1.f + W.Growth);                     // gone again: the next shot comes out of the smoke once more
			if (AGloamLastSeen* Spot = Seen.Get())
			{
				Spot->SetActorLocation(At);
			}
			GloamKitLib::Say(Caster, EGloamCue::SmokePuff, At, 1.5f);
		}
		else if (Fx)
		{
			Fx->Ring(At, Radius, 0.2f, EGloamElement::Ember);
		}
	}

	Billow -= DeltaTime;
	if (Fx && Billow <= 0.f)
	{
		Billow = bHidden ? 0.07f : 0.2f;                       // thin while everybody sees the hero
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const FVector Out = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * (Radius * FMath::FRandRange(0.6f, 1.f));
			Fx->Motes(EGloamMote::Smoke, At + Out + FVector(0.0, 0.0, 25.0), FVector::UpVector, 2, 60.f, 0.8f, 1.8f, GloamHarrierPathsLocal::SmokeGrey);
		}
	}

	Beat -= DeltaTime;
	if (bHidden && Beat <= 0.f)
	{
		Beat = 0.25f;
		TArray<AGloamCreature*> Around;
		Caster->Gather(At, 1500.f, Around);
		for (AGloamCreature* Each : Around)
		{
			AGloamFoe* Foe = ::Cast<AGloamFoe>(Each);
			if (Foe && Foe->IsAwake() && Seen.IsValid())
			{
				Foe->DrawTo(Seen.Get(), 0.45f);                // to where it saw him last. Bosses see through it
			}
		}
	}

	BurnBeat -= DeltaTime;
	if (W.Burn > 0.f && BurnBeat <= 0.f)
	{
		BurnBeat += 0.5f;
		FGloamHit Hit;
		Hit.Element = Caster->ElementOf(Row.Spell);
		Hit.Amount = Caster->PowerDamage(W.Burn, Hit.Element);
		Caster->StrikeCircle(At, Radius, Hit);                 // last: it may end the fight, and Clear runs then
	}
}

void UGloamCarriedSmoke::End()
{
	if (TimeLeft > 0.f || bHidden || Mark != 0)
	{
		Veil(false);
	}
	TimeLeft = 0.f;
	bHidden = false;
	if (UGloamFx* Fx = Mark != 0 ? UGloamFx::Get(Caster) : nullptr)
	{
		Fx->EndPool(Mark);
	}
	Mark = 0;
	if (AGloamLastSeen* Spot = Seen.Get())
	{
		Spot->Destroy();
	}
	Seen.Reset();
}

void UGloamCarriedSmoke::Clear()
{
	End();
	Super::Clear();
}

// ---------------------------------------------------------------- Bitter Smoke

void AGloamBitterSmoke::Break(UGloamSpellCaster* InCaster, const FGloamBitterPlan& InPlan)
{
	SourceCaster = InCaster;
	Smoke = InPlan;
	TimeLeft = Smoke.Seconds;
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Mark = Fx->Pool(At, Smoke.Radius, TimeLeft, Smoke.Look);
		Fx->Ring(At, Smoke.Radius, 0.3f, Smoke.Look);
		Fx->Motes(EGloamMote::Smoke, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 60, Smoke.Radius * 1.2f, 1.f, 2.4f, FLinearColor(0.40f, 0.33f, 0.16f));
	}
	GloamKitLib::Say(this, EGloamCue::SmashGlass, At, 1.f);
	GloamKitLib::Say(this, EGloamCue::SmokePuff, At, 0.8f);
}

void AGloamBitterSmoke::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	TimeLeft -= DeltaTime;
	if (!From || TimeLeft <= 0.f)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	UGloamFx* Fx = UGloamFx::Get(this);
	Billow -= DeltaTime;
	if (Fx && Billow <= 0.f)
	{
		Billow = 0.09f;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FVector Out = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * (Smoke.Radius * FMath::Sqrt(FMath::FRand()));
			Fx->Motes(EGloamMote::Smoke, At + Out + FVector(0.0, 0.0, 25.0), FVector::UpVector, 2, 70.f, 0.8f, 2.f, FLinearColor(0.40f, 0.33f, 0.16f));
		}
	}

	for (TPair<TWeakObjectPtr<AGloamCreature>, float>& Each : NextBlow)
	{
		Each.Value -= DeltaTime;
	}
	Beat -= DeltaTime;
	if (Beat <= 0.f)
	{
		Beat = 0.1f;
		TArray<AGloamCreature*> Inside;
		From->Gather(At, Smoke.Radius, Inside);
		for (AGloamCreature* Each : Inside)
		{
			if (!GloamHarrierPathsLocal::IsFit(Each))
			{
				continue;
			}
			Each->Weaken(0.25f, 3.f);                          // it stays for three seconds after they are out
			if (GloamKitLib::IsBoss(Each))
			{
				continue;                                      // it knows its own people
			}
			float* Clock = NextBlow.Find(Each);
			if (!Clock)
			{
				NextBlow.Add(Each, FMath::FRandRange(0.25f, 0.8f));     // not all at once
				continue;
			}
			AGloamCreature* Other = GloamHarrierPathsLocal::Nearest(From, GloamKitLib::FeetOf(Each), 420.f, [Each](const AGloamCreature* Who) { return Who == Each; });
			if (!Other)
			{
				continue;
			}
			if (AGloamFoe* Foe = ::Cast<AGloamFoe>(Each))
			{
				Foe->DrawTo(Other, 0.3f);
			}
			if (*Clock > 0.f)
			{
				continue;
			}
			*Clock = Smoke.Every;
			const FVector Spot = GloamKitLib::FeetOf(Each);
			const FVector Way = (GloamKitLib::FeetOf(Other) - Spot).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
			if (Fx)
			{
				Fx->Arc(Spot + FVector(0.0, 0.0, 75.0), Way, 120.f, 90.f, 0.16f, EGloamElement::Force);
				Fx->Beam(UGloamSpellCaster::Raised(Spot), UGloamSpellCaster::Raised(Other->GetActorLocation()), 6.f, 0.1f, Smoke.Element);
			}
			FGloamHit Hit;
			Hit.Element = Smoke.Element;
			Hit.Amount = From->PowerDamage(Smoke.Weapon * (GloamHarrierPathsLocal::IsSmall(Each) ? 1.f : 0.5f), Smoke.Element);
			Hit.Origin = At;                                   // a Gather lens draws them into the smoke
			GloamKitLib::Say(this, EGloamCue::FoeStrike, Spot, FMath::FRandRange(0.95f, 1.1f));
			From->Strike(Other, Hit);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
	}

	BurnBeat -= DeltaTime;
	if (Smoke.Burn > 0.f && BurnBeat <= 0.f)
	{
		BurnBeat += 0.5f;
		FGloamHit Hit;
		Hit.Element = Smoke.Look;
		Hit.Amount = From->PowerDamage(Smoke.Burn, Smoke.Look);
		From->StrikeCircle(At, Smoke.Radius, Hit);
	}
}

void AGloamBitterSmoke::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamFx* Fx = Mark != 0 ? UGloamFx::Get(this) : nullptr)
	{
		Fx->EndPool(Mark);
	}
	Mark = 0;
	Super::EndPlay(Reason);
}

bool UGloamBitterSmokePath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	const FGloamHarrierWay W = Plan();
	const FVector Spot = GloamKitLib::Flat(Caster->PickGround(W.Reach * Long(), 0.2f));
	FGloamBitterPlan Smoke;
	Smoke.Radius = W.Radius * GloamKitLib::AreaOf(Caster, Row.Spell);
	Smoke.Seconds = W.Seconds * Long();
	Smoke.Every = W.Every;
	Smoke.Weapon = W.Weapon;
	Smoke.Burn = W.Burn;
	Smoke.Look = Caster->ElementOf(Row.Spell);
	Smoke.Element = Lens().Element != EGloamElement::Count ? Lens().Element : EGloamElement::Force;
	AGloamBitterSmoke* Cloud = GloamKitLib::Spawn<AGloamBitterSmoke>(Caster->GetWorld(), Spot);
	if (!Cloud)
	{
		return false;
	}
	Caster->Remember(Cloud);
	Cloud->Break(Caster, Smoke);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Beam(Me->HandAt(false), Spot + FVector(0.0, 0.0, 30.0), 7.f, 0.16f, Smoke.Look);    // the lamp on its way
	}
	GloamKitLib::Buzz(Caster, 0.2f, 0.1f);
	return true;
}

// ---------------------------------------------------------------- Lightning Rod

bool UGloamLightningRod::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	const FGloamHarrierWay W = Plan();
	bool bBoosted = false;
	FGloamHit Hit = ShotHit(0.f, bBoosted);
	Hit.Amount *= W.Main;
	Hit.bStagger = true;
	const FVector From = Feet();
	Hit.Origin = From;
	const FVector Way = Me->GetAim();
	const float HalfWidth = Numbers.Radius > 0.f ? Numbers.Radius : 50.f;
	GloamKitLib::SmashAlong(Caster, From, GloamKitLib::StopAtWall(Caster, From, From + Way * W.Reach * Long()), HalfWidth);
	const FVector End = GloamKitLib::StopAtWall(Caster, From, From + Way * W.Reach * Long());
	const TArray<AGloamCreature*> Found = GloamKitLib::FoesOnLine(Caster, From, End, HalfWidth);
	UGloamFx* Fx = UGloamFx::Get(Caster);
	if (Fx)
	{
		Fx->Beam(Me->HandAt(true), UGloamSpellCaster::Raised(End), bBoosted ? 34.f : 22.f, 0.18f, Hit.Element);
		Fx->Motes(EGloamMote::Chip, UGloamSpellCaster::Raised(End), -Way, 8, 300.f, 0.6f);
	}
	GloamKitLib::Say(Caster, EGloamCue::BowShot, From, 0.66f);
	Me->Shake(0.22f);
	Me->KickCamera(-Way, 0.4f);
	GloamKitLib::Buzz(Caster, 0.5f, 0.11f);

	TWeakObjectPtr<AGloamCreature> Last;
	for (AGloamCreature* Each : Found)
	{
		if (!GloamHarrierPathsLocal::IsFit(Each))
		{
			continue;
		}
		GloamKitLib::Say(Caster, EGloamCue::HarpoonHit, Each->GetActorLocation(), FMath::FRandRange(0.94f, 1.06f));
		Caster->Strike(Each, Hit);
		if (!Me->IsUp())
		{
			return true;
		}
		if (GloamHarrierPathsLocal::IsFit(Each))
		{
			Last = Each;
		}
	}
	AGloamCreature* Bearer = Last.Get();
	if (!Bearer)
	{
		AGloamHarpoon::Show(Caster, From, End, nullptr, 0.4f, Hit.Element);
		return true;
	}
	FRod& Rod = Rods.AddDefaulted_GetRef();
	Rod.Foe = Bearer;
	Rod.TimeLeft = W.Seconds * Long();
	Rod.RestLeft = 0.1f;                                       // not for what struck in the same moment
	AGloamHarpoon::Show(Caster, From, GloamKitLib::FeetOf(Bearer), Bearer, Rod.TimeLeft, Hit.Element);
	if (Fx)
	{
		Fx->Ring(GloamKitLib::FeetOf(Bearer), W.Radius, 0.35f, Hit.Element);     // as far as the sparks will reach
	}
	return true;
}

void UGloamLightningRod::Step(float DeltaTime)
{
	Super::Step(DeltaTime);
	UGloamFx* Fx = UGloamFx::Get(Caster);
	for (int32 Index = Rods.Num() - 1; Index >= 0; --Index)
	{
		FRod& Rod = Rods[Index];
		Rod.TimeLeft -= DeltaTime;
		Rod.RestLeft -= DeltaTime;
		Rod.Pulse -= DeltaTime;
		const AGloamCreature* Bearer = Rod.Foe.Get();
		if (Rod.TimeLeft <= 0.f || !GloamHarrierPathsLocal::IsFit(Bearer))
		{
			Rods.RemoveAt(Index);
			continue;
		}
		if (Fx && Rod.Pulse <= 0.f)
		{
			Rod.Pulse = 0.35f;
			Fx->Motes(EGloamMote::Spark, Bearer->GetActorLocation() + FVector(0.0, 0.0, 60.0), FVector::UpVector, 4, 200.f, 0.8f, 0.8f, GloamElementColour(Caster->ElementOf(Row.Spell)));
		}
	}
}

void UGloamLightningRod::BlowStruck(AGloamCreature* Victim, EGloamSpell Which)
{
	if (bSparking || Rods.Num() == 0)
	{
		return;
	}
	const TWeakObjectPtr<AGloamCreature> Key(Victim);
	FRod* Rod = Rods.FindByPredicate([&Key](const FRod& Each) { return Each.Foe == Key && Each.RestLeft <= 0.f; });
	if (!Rod)
	{
		return;
	}
	const FGloamHarrierWay W = Plan();
	Rod->RestLeft = W.Every;
	const FVector At = GloamKitLib::FeetOf(Victim);
	TArray<AGloamCreature*> Near;
	Caster->Gather(At, W.Radius, Near);
	Near.RemoveAll([this, Victim, &At](const AGloamCreature* Each) { return Each == Victim || !Caster->CanSee(At, Each); });
	Near.Sort([&At](const AGloamCreature& A, const AGloamCreature& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), At) < FVector::DistSquared2D(B.GetActorLocation(), At);
	});
	const int32 Count = FMath::Min(Near.Num(), W.Count + FMath::Clamp(Lens().Extra, 0, 6));
	if (Count == 0)
	{
		return;
	}
	const TGuardValue<bool> Guard(bSparking, true);
	const FGloamCredit Credit(Caster, Row.Spell);
	FGloamHit Hit = HitNow(W.Side);
	Hit.Origin = At;
	Hit.bStatus = false;                                       // too small to jolt: that would never end
	UGloamFx* Fx = UGloamFx::Get(Caster);
	GloamKitLib::Say(Caster, EGloamCue::HazardHit, At, 1.6f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		AGloamCreature* Each = Near[Index];
		if (!GloamHarrierPathsLocal::IsFit(Each))
		{
			continue;
		}
		if (Fx)
		{
			Fx->Beam(At + FVector(0.0, 0.0, 120.0), UGloamSpellCaster::Raised(Each->GetActorLocation()), 8.f, 0.16f, Hit.Element);
			Fx->Sparks(UGloamSpellCaster::Raised(Each->GetActorLocation()), FVector::UpVector, 3, Hit.Element);
		}
		Caster->Strike(Each, Hit);
	}
}

void UGloamLightningRod::Clear()
{
	Super::Clear();
	Rods.Reset();
}

// ---------------------------------------------------------------- Wall Nail: the harpoon with its load

void AGloamNailFlight::Carry(UGloamSpellCaster* InCaster, UGloamWallNail* InPath, const TArray<AGloamCreature*>& Whom, const FGloamNailPlan& InPlan)
{
	SourceCaster = InCaster;
	Path = InPath;
	Nails = InPlan;
	for (AGloamCreature* Each : Whom)
	{
		FCarried& One = Load.AddDefaulted_GetRef();
		One.Foe = Each;
		// Large ones go less than half as far.
		One.Left = GloamHarrierPathsLocal::IsSmall(Each) ? Nails.Length : Nails.Length * 250.f / 550.f;
	}
	if (USceneComponent* Shaft = AddBody(TEXT("SM_FxShard"), GloamElementColour(Nails.Hit.Element), 5.f, FVector(8.0, 1.6, 1.6)))
	{
		Shaft->SetWorldRotation(Nails.Direction.Rotation());
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Trail(UGloamSpellCaster::MoteOf(Nails.Hit.Element), Shaft, 60.f, 0.9f, GloamElementColour(Nails.Hit.Element));
		}
	}
}

void AGloamNailFlight::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	if (!From || !Wielder())
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	UGloamFx* Fx = UGloamFx::Get(this);
	FVector Middle = FVector::ZeroVector;
	int32 Moving = 0;
	for (int32 Index = Load.Num() - 1; Index >= 0; --Index)
	{
		AGloamCreature* Who = Load[Index].Foe.Get();
		if (!GloamHarrierPathsLocal::IsFit(Who))
		{
			Load.RemoveAt(Index);
			continue;
		}
		const float Stride = FMath::Min(Nails.Speed * FMath::Min(DeltaTime, 0.05f), Load[Index].Left);
		// In steps of a hand's breadth, so that it ends close to the wall and not a frame before it.
		bool bWall = false;
		for (float Done = 0.f; Done < Stride - 0.01f && !bWall; Done += 14.f)
		{
			bWall = !GloamKitLib::Carry(Who, Nails.Direction * FMath::Min(14.f, Stride - Done));
		}
		Load[Index].Left -= Stride;
		if (Fx)
		{
			Fx->Motes(EGloamMote::Dust, GloamKitLib::FeetOf(Who) + FVector(0.0, 0.0, 10.0), -Nails.Direction, 2, 160.f, 0.7f, 1.2f);
		}
		if (bWall || Load[Index].Left <= 0.5f)
		{
			Load.RemoveAt(Index);
			if (bWall)
			{
				Nail(Who);
				if (IsActorBeingDestroyed())
				{
					return;
				}
			}
			else
			{
				Who->Root(0.6f);                               // no wall: it only falls over its own feet
			}
			continue;
		}
		Middle += GloamKitLib::FeetOf(Who);
		++Moving;

		// Whoever stands in the way is knocked aside, once.
		TArray<AGloamCreature*> Met;
		From->Gather(GloamKitLib::FeetOf(Who) + Nails.Direction * 30.f, GloamKitLib::RadiusOf(Who) + 12.f, Met);
		for (AGloamCreature* Each : Met)
		{
			const TWeakObjectPtr<AGloamCreature> Key(Each);
			if (!GloamHarrierPathsLocal::IsFit(Each) || Each == Who || Pushed.Contains(Key)
				|| Load.ContainsByPredicate([&Key](const FCarried& One) { return One.Foe == Key; }))
			{
				continue;
			}
			Pushed.Add(Key);
			FGloamHit Bump = Nails.Hit;
			Bump.Amount *= Nails.Third;
			Bump.Origin = GloamKitLib::FeetOf(Who) - Nails.Direction * 40.f;
			Bump.PushSpeed = 420.f;
			Bump.bStagger = true;
			From->Strike(Each, Bump);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
	}
	if (Moving == 0)
	{
		Destroy();
		return;
	}
	SetActorLocation(UGloamSpellCaster::Raised(Middle / Moving - Nails.Direction * 40.f));
}

void AGloamNailFlight::Nail(AGloamCreature* Who)
{
	UGloamSpellCaster* From = Source();
	const FVector At = GloamKitLib::FeetOf(Who);
	const TWeakObjectPtr<AGloamCreature> Whom(Who);
	Who->Root(Nails.HoldSeconds);
	GloamBook::Nailed(this, At, Nails.Direction, Nails.HoldSeconds);
	if (UGloamWallNail* Way = Path.Get())
	{
		Way->Hangs(Who, Nails.HoldSeconds);
	}
	AGloamHarpoon::Show(From, At - Nails.Direction * 220.f, At, Who, Nails.HoldSeconds, Nails.Hit.Element);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(UGloamSpellCaster::Raised(At + Nails.Direction * 30.f), 120.f, Nails.Hit.Element, 0.8f);
		Fx->Motes(EGloamMote::Chip, UGloamSpellCaster::Raised(At + Nails.Direction * 30.f), -Nails.Direction, 16, 420.f, 0.7f, 1.1f);
		if (Nails.bJolts)
		{
			Fx->Ring(At, 260.f, 0.25f, Nails.Hit.Element);
		}
	}
	GloamKitLib::Say(this, EGloamCue::HarpoonHit, At, 0.7f);
	GloamKitLib::Buzz(this, 0.5f, 0.12f);
	if (AGloamWizard* Me = Wielder())
	{
		Me->Shake(0.25f);
	}
	if (Nails.bJolts)
	{
		TArray<AGloamCreature*> Near;
		From->Gather(At, 260.f, Near);
		for (AGloamCreature* Each : Near)
		{
			if (Each != Who && GloamHarrierPathsLocal::IsFit(Each) && From->CanSee(At, Each))
			{
				GloamHarrierPathsLocal::Touch(From, Each, Nails.Hit.Element, At);
			}
		}
	}
	FGloamHit Hit = Nails.Hit;
	Hit.Amount *= Nails.Side;
	Hit.Origin = At - Nails.Direction * 60.f;
	Hit.bStagger = true;
	From->Strike(Whom.Get(), Hit);
}

// ---------------------------------------------------------------- Wall Nail: the skill

bool UGloamWallNail::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	const FGloamHarrierWay W = Plan();
	bool bBoosted = false;
	FGloamHit One = ShotHit(0.f, bBoosted);
	One.bStagger = true;
	const FVector From = Feet();
	One.Origin = From;
	const FVector Way = Me->GetAim();
	const float HalfWidth = Numbers.Radius > 0.f ? Numbers.Radius : 50.f;
	const float Range = W.Reach * Long();
	GloamKitLib::SmashAlong(Caster, From, GloamKitLib::StopAtWall(Caster, From, From + Way * Range), HalfWidth);
	FVector End = GloamKitLib::StopAtWall(Caster, From, From + Way * Range);
	TArray<AGloamCreature*> Found = GloamKitLib::FoesOnLine(Caster, From, End, HalfWidth);
	const int32 Most = W.Count + FMath::Clamp(Lens().Extra, 0, 6);
	if (Found.Num() > Most)
	{
		Found.SetNum(Most);
	}
	if (Found.Num() > 0)
	{
		End = From + Way * FVector::Dist2D(From, Found.Last()->GetActorLocation());
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Beam(Me->HandAt(true), UGloamSpellCaster::Raised(End), bBoosted ? 34.f : 24.f, 0.16f, One.Element);
		Fx->Motes(EGloamMote::Chip, UGloamSpellCaster::Raised(End), -Way, 8, 300.f, 0.6f);
	}
	GloamKitLib::Say(Caster, EGloamCue::BowShot, From, 0.6f);
	Me->Shake(0.26f);
	Me->KickCamera(-Way, 0.5f);
	GloamKitLib::Buzz(Caster, 0.55f, 0.12f);

	TArray<AGloamCreature*> Taken;
	for (AGloamCreature* Each : Found)
	{
		if (!GloamHarrierPathsLocal::IsFit(Each))
		{
			continue;
		}
		const bool bMoves = GloamKitLib::CanBeMoved(Each);
		FGloamHit Hit = One;
		Hit.Amount *= W.Main + (bMoves ? 0.f : W.Side);        // what cannot be carried takes the blow of the wall at once
		GloamKitLib::Say(Caster, EGloamCue::HarpoonHit, Each->GetActorLocation(), FMath::FRandRange(0.94f, 1.06f));
		Caster->Strike(Each, Hit);
		if (!Me->IsUp())
		{
			return true;
		}
		if (bMoves && GloamHarrierPathsLocal::IsFit(Each))
		{
			Taken.Add(Each);
		}
	}
	if (Taken.Num() == 0)
	{
		AGloamHarpoon::Show(Caster, From, End, nullptr, 0.4f, One.Element);
		return true;
	}
	if (AGloamNailFlight* Flight = GloamKitLib::Spawn<AGloamNailFlight>(Caster->GetWorld(), UGloamSpellCaster::Raised(GloamKitLib::FeetOf(Taken[0]))))
	{
		FGloamNailPlan Nails;
		Nails.Direction = Way;
		Nails.Speed = W.Speed;
		Nails.Length = W.Radius * Long();
		Nails.HoldSeconds = W.Hold;
		Nails.Side = W.Side;
		Nails.Third = W.Third;
		Nails.bJolts = Rank >= 10;
		Nails.Hit = One;
		Caster->Remember(Flight);
		Flight->Carry(Caster, this, Taken, Nails);
	}
	return true;
}

void UGloamWallNail::Hangs(AGloamCreature* Who, float Seconds)
{
	Hung.Add(TWeakObjectPtr<AGloamCreature>(Who), Seconds);
}

void UGloamWallNail::BlowLanded(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt)
{
	if (Dealt <= 0.f || !GloamHarrierPathsLocal::IsFit(Victim) || !Hung.Contains(TWeakObjectPtr<AGloamCreature>(Victim)))
	{
		return;
	}
	FGloamHit More;
	More.Amount = Dealt * Plan().Growth;
	More.Element = Hit.Element;
	More.bStatus = false;
	More.Origin = Hit.Origin;
	Victim->TakeHit(More, Hero());                             // not through the caster, so it does not come back here
}

void UGloamWallNail::Step(float DeltaTime)
{
	Super::Step(DeltaTime);
	for (auto It = Hung.CreateIterator(); It; ++It)
	{
		It.Value() -= DeltaTime;
		if (It.Value() <= 0.f || !It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
}

void UGloamWallNail::Clear()
{
	Super::Clear();
	Hung.Reset();
}

// ---------------------------------------------------------------- The gulls of both paths

void AGloamPathGulls::Release(UGloamSpellCaster* InCaster, UGloamOnTheMark* InPath, const FGloamGullsPlan& InPlan)
{
	SourceCaster = InCaster;
	Path = InPath;
	Flock = InPlan;
	TimeLeft = Flock.Seconds;
	const FVector Home = GloamKitLib::Flat(GetActorLocation());
	const FName Shape = GloamKitLib::MeshOr(this, TEXT("SM_Gull"), TEXT("SM_HeronWing"));
	const bool bCharged = Flock.Hit.Element != EGloamElement::Force;
	for (int32 Index = 0; Index < Flock.Birds; ++Index)
	{
		AddBody(Shape, GloamElementColour(Flock.Hit.Element), bCharged ? 1.6f : -1.f, FVector(0.9));
		FBird& Bird = Birds.AddDefaulted_GetRef();
		const FVector Out = FRotator(0.f, Index * 360.f / FMath::Max(Flock.Birds, 1), 0.f).Vector();
		Bird.At = Home + Out * 40.f + FVector(0.0, 0.0, 120.0);
		Bird.Speed = Out * 480.f + FVector(0.0, 0.0, 420.0);
		Bird.Clock = 0.3f + Index * Flock.Every / FMath::Max(Flock.Birds, 1);      // one after another
		Bird.Phase = Index * UE_TWO_PI / FMath::Max(Flock.Birds, 1);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Feather, Home + FVector(0.0, 0.0, 120.0), FVector::UpVector, 24, 340.f, 1.f);
	}
}

void AGloamPathGulls::ChoosePrey(const FVector& Home)
{
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	AGloamCreature* Now = Marked.Get();
	const bool bHeld = GloamHarrierPathsLocal::IsFit(Now) && FVector::Dist2D(Now->GetActorLocation(), Home) < Flock.Reach * 1.2f;
	// The foe held by the lock or by the aim counts before the one they are at.
	AGloamCreature* Named = ::Cast<AGloamCreature>(Me->GetLocked() ? Me->GetLocked() : Me->GetAimTarget());
	if (GloamHarrierPathsLocal::IsFit(Named) && GloamSides::IsFoe(Named) && FVector::Dist2D(Named->GetActorLocation(), Home) < Flock.Reach)
	{
		Now = Named;
	}
	else if (!bHeld)
	{
		Now = GloamKitLib::Quarry(From, Flock.Reach, 180.f);
	}
	if (Now == Marked.Get())
	{
		return;
	}
	Marked = Now;
	Astray.Reset();
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx && Now)
	{
		Fx->Ring(GloamKitLib::FeetOf(Now), GloamKitLib::RadiusOf(Now) + 70.f, 0.3f, Flock.Hit.Element);
		GloamKitLib::Say(this, EGloamCue::GullCry, Now->GetActorLocation(), 1.2f);
	}
}

void AGloamPathGulls::WatchShots(const FVector& Home)
{
	for (TActorIterator<AGloamFoeShot> It(GetWorld()); It; ++It)
	{
		AGloamFoeShot* Shot = *It;
		if (!Shot->IsHostile() || Shot->ComesBack())
		{
			continue;
		}
		if (!Flock.bGuards)
		{
			// Shots of the mobbed foe go astray, each one once.
			if (Flock.Stray > 0.f && Marked.IsValid() && Shot->GetThrower() == Marked.Get() && !Astray.Contains(Shot))
			{
				Astray.Add(Shot);
				Shot->Stray(FMath::FRandRange(0.35f, 1.f) * Flock.Stray * (FMath::RandBool() ? 1.f : -1.f));
			}
			continue;
		}
		if (FVector::Dist2D(Shot->GetActorLocation(), Home) > 420.0
			|| Birds.ContainsByPredicate([Shot](const FBird& Each) { return Each.Shot.Get() == Shot; }))
		{
			continue;
		}
		FBird* Best = nullptr;
		double Closest = TNumericLimits<double>::Max();
		for (FBird& Each : Birds)
		{
			const double Gap = FVector::DistSquared(Each.At, Shot->GetActorLocation());
			if (Each.Tired <= 0.f && !Each.Shot.IsValid() && Gap < Closest)
			{
				Closest = Gap;
				Best = &Each;
			}
		}
		if (Best)
		{
			Best->Shot = Shot;
			Best->Prey.Reset();
		}
	}
}

void AGloamPathGulls::Fly(int32 Index, const FVector& Goal, float Pace, float Grip, float DeltaTime)
{
	FBird& Bird = Birds[Index];
	const FVector Gap = Goal - Bird.At;
	const FVector Want = Gap.GetSafeNormal() * FMath::Min(Pace, static_cast<float>(Gap.Size()) * 7.f + 120.f);
	Bird.Speed = FMath::Lerp(Bird.Speed, Want, 1.0 - FMath::Exp(-static_cast<double>(DeltaTime * Grip)));
	Bird.At += Bird.Speed * DeltaTime;
	Bird.At.Z = FMath::Max(Bird.At.Z, 30.0);
	if (!BodyJoints.IsValidIndex(Index) || !BodyJoints[Index])
	{
		return;
	}
	const float Flap = FMath::Sin(Age * (Pace > 900.f ? 30.f : 18.f) + Bird.Phase);
	FRotator Facing = Bird.Speed.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector).Rotation();
	Facing.Pitch = FMath::Clamp(Facing.Pitch, -60.0, 60.0);
	Facing.Roll = Flap * 6.f + 18.f;
	const float Size = 0.9f * FMath::Clamp(Age * 4.f, 0.05f, 1.f) * FMath::Clamp((TimeLeft + 0.9f) * 2.f, 0.02f, 1.f) * (Bird.Tired > 0.f ? 0.82f : 1.f);
	BodyJoints[Index]->SetWorldLocationAndRotation(Bird.At, Facing);
	BodyJoints[Index]->SetWorldScale3D(FVector(Size, Size * (0.86f + 0.16f * Flap), Size * (1.f + 0.3f * FMath::Abs(Flap))));
}

void AGloamPathGulls::Peck(FBird& Bird, AGloamCreature* Victim)
{
	UGloamSpellCaster* From = Source();
	const FVector At = Victim->GetActorLocation();
	Bird.Clock = Flock.Every;
	Bird.Prey.Reset();
	Bird.Chase = 0.f;
	Bird.Speed = FVector(Bird.Speed.X * 0.5, Bird.Speed.Y * 0.5, 520.0);
	FGloamHit Hit = Flock.Hit;
	Hit.Origin = GloamKitLib::Flat(Bird.At);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		Fx->Sparks(At, FVector::UpVector, 3, Hit.Element);
		Fx->Motes(EGloamMote::Feather, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 1, 160.f, 0.9f, 0.8f);
	}
	if (Flock.Weaken > 0.f)
	{
		Victim->Weaken(Flock.Weaken, 1.f);
	}
	AGloamCreature* Next = Flock.bStorm
		? GloamHarrierPathsLocal::Nearest(From, GloamKitLib::Flat(At), 420.f, [Victim](const AGloamCreature* Who) { return Who == Victim; }) : nullptr;
	const TWeakObjectPtr<AGloamCreature> Second(Next);
	From->Strike(Victim, Hit);                                 // Bird is not touched after this: the flock may be gone
	if (IsActorBeingDestroyed() || !Second.IsValid())
	{
		return;
	}
	if (Fx)
	{
		Fx->Beam(UGloamSpellCaster::Raised(At), UGloamSpellCaster::Raised(Second->GetActorLocation()), 9.f, 0.16f, Hit.Element);
	}
	Hit.Origin = GloamKitLib::Flat(At);
	Hit.Amount *= From->PowerShare(EGloamPower::StormGulls);
	From->Strike(Second.Get(), Hit);
}

void AGloamPathGulls::Snatch(FBird& Bird, AGloamFoeShot* Shot)
{
	UGloamSpellCaster* From = Source();
	const FVector At = Shot->GetActorLocation();
	const TWeakObjectPtr<AGloamCreature> Thrower(Shot->GetThrower());
	Shot->Snatch();
	Bird.Shot.Reset();
	Bird.Tired = Flock.Rest;
	Bird.Speed = FVector(0.0, 0.0, 640.0);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		Fx->Motes(EGloamMote::Feather, At, FVector::UpVector, 4, 200.f, 1.f, 0.8f);
		Fx->Sparks(At, FVector::UpVector, 6, EGloamElement::Force);
	}
	GloamKitLib::Say(this, EGloamCue::GullCry, At, 1.3f);
	GloamKitLib::Buzz(this, 0.15f, 0.04f);
	if (Flock.Drop.Amount <= 0.f || !GloamHarrierPathsLocal::IsFit(Thrower.Get()))
	{
		return;
	}
	// It is carried off and let go above whoever threw it.
	if (Fx)
	{
		Fx->Beam(At, Thrower->GetActorLocation() + FVector(0.0, 0.0, 260.0), 5.f, 0.3f, EGloamElement::Force);
	}
	const FGloamHit Drop = Flock.Drop;
	const TWeakObjectPtr<UGloamSpellCaster> Hand(From);
	From->Later(0.45f, [Hand, Thrower, Drop]()
	{
		UGloamSpellCaster* Who = Hand.Get();
		AGloamCreature* Victim = Thrower.Get();
		if (!Who || !GloamHarrierPathsLocal::IsFit(Victim))
		{
			return;
		}
		const FVector Spot = Victim->GetActorLocation();
		if (UGloamFx* Shows = UGloamFx::Get(Who))
		{
			Shows->Beam(Spot + FVector(0.0, 0.0, 260.0), Spot, 9.f, 0.12f, Drop.Element);
			Shows->Ring(GloamKitLib::Flat(Spot), 90.f, 0.2f, Drop.Element);
		}
		FGloamHit Hit = Drop;
		Hit.Origin = GloamKitLib::Flat(Spot);
		Who->Strike(Victim, Hit);
	});
}

void AGloamPathGulls::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	Age += DeltaTime;
	TimeLeft -= DeltaTime;
	if (!From || !Me || TimeLeft <= -0.9f)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	const float Step = FMath::Min(DeltaTime, 0.05f);
	const FVector Home = GloamKitLib::FeetOf(Me);
	const bool bLeaving = TimeLeft <= 0.f;

	CryLeft -= DeltaTime;
	if (CryLeft <= 0.f && !bLeaving)
	{
		CryLeft = FMath::FRandRange(1.2f, 2.6f);
		GloamKitLib::Say(this, EGloamCue::GullCry, Home, FMath::FRandRange(0.9f, 1.15f));
	}
	if (!bLeaving)
	{
		if (!Flock.bGuards && Marked.IsStale())
		{
			Marked.Reset();
		}
		if (!Flock.bGuards && Marked.IsValid() && !Marked->IsUp())
		{
			Marked.Reset();
			if (UGloamOnTheMark* Way = Path.Get())
			{
				TimeLeft += Way->MarkFell() ? 1.f : 0.f;       // rank 10
			}
			Look = 0.f;
		}
		Look -= DeltaTime;
		if (!Flock.bGuards && Look <= 0.f)
		{
			Look = 0.15f;
			ChoosePrey(Home);
		}
		WatchShots(Home);
	}

	AGloamCreature* Mobbed = Marked.Get();
	for (int32 Index = 0; Index < Birds.Num(); ++Index)
	{
		FBird& Bird = Birds[Index];
		Bird.Clock -= Step;
		Bird.Tired -= Step;
		if (bLeaving)
		{
			Fly(Index, Bird.At + FVector(Bird.Speed.X, Bird.Speed.Y, 0.0).GetSafeNormal() * 300.f + FVector(0.0, 0.0, 420.0), 900.f, 4.f, Step);
			continue;
		}
		if (AGloamFoeShot* Shot = Bird.Shot.Get())
		{
			if (!Shot->IsHostile())
			{
				Bird.Shot.Reset();
			}
			else
			{
				const FVector There = Shot->GetActorLocation();
				Fly(Index, There, 2400.f, 26.f, Step);
				if (FVector::Dist(Bird.At, There) < 75.0 || FVector::Dist2D(There, Home) < 110.0)    // it is quick enough: they are its own shots to take
				{
					Snatch(Bird, Shot);
				}
				continue;
			}
		}

		AGloamCreature* Prey = Flock.bGuards ? Bird.Prey.Get() : Mobbed;
		if (Flock.bGuards)
		{
			const bool bGood = GloamHarrierPathsLocal::IsFit(Prey) && FVector::Dist2D(Prey->GetActorLocation(), Home) < Flock.Reach + 80.f && Bird.Chase < 1.f;
			if (!bGood)
			{
				Prey = nullptr;
				Bird.Prey.Reset();
				Bird.Chase = 0.f;
				if (Bird.Clock <= 0.f)
				{
					// Each bird looks from its own side, so they spread over all that are close.
					const FVector Side = (GloamKitLib::Flat(Bird.At) - Home).GetClampedToMaxSize(120.f);
					Prey = GloamHarrierPathsLocal::Nearest(From, Home + Side, Flock.Reach, [&Home, this](const AGloamCreature* Who)
					{
						return FVector::Dist2D(Who->GetActorLocation(), Home) > Flock.Reach + GloamKitLib::RadiusOf(Who);
					});
					Bird.Prey = Prey;
					Bird.Clock = Prey ? Bird.Clock : 0.15f;
				}
			}
		}
		if (!GloamHarrierPathsLocal::IsFit(Prey))
		{
			// Round the hero, all the same way, in two heights.
			const float Turn = Age * 1.7f + Bird.Phase;
			const float Wide = Flock.bGuards ? 165.f : 210.f;
			Fly(Index, Home + FVector(FMath::Cos(Turn) * Wide, FMath::Sin(Turn) * Wide, (Index % 2 == 0 ? 130.0 : 190.0)), 620.f, 6.f, Step);
			continue;
		}

		const FVector There = Prey->GetActorLocation();
		if (Flock.bGuards || Bird.Clock <= 0.f)
		{
			Bird.Chase += Step;
			Fly(Index, There + FVector(0.0, 0.0, 25.0), 1300.f, 12.f, Step);
			if (FVector::Dist2D(Bird.At, There) < GloamKitLib::RadiusOf(Prey) + 40.f)
			{
				// The beat stays even, however long the flight took.
				const float Late = FMath::Clamp(-Bird.Clock, 0.f, 0.5f);
				Peck(Bird, Prey);
				if (IsActorBeingDestroyed())
				{
					return;
				}
				Birds[Index].Clock -= Late;
			}
		}
		else
		{
			// A cloud of wings round its head.
			const float Turn = Age * 5.f * (Index % 2 == 0 ? 1.f : -1.f) + Bird.Phase;
			const float Wide = GloamKitLib::RadiusOf(Prey) + 55.f;
			Fly(Index, There + FVector(FMath::Cos(Turn) * Wide, FMath::Sin(Turn) * Wide, 60.0 + 25.0 * FMath::Sin(Age * 3.f + Bird.Phase)), 900.f, 9.f, Step);
		}
	}
}

// ---------------------------------------------------------------- Gull Flock: the skills

namespace GloamHarrierPathsLocal
{
	// What both kinds of flock have in common. An echo is two birds for five seconds.
	FGloamGullsPlan FlockOf(const UGloamSpellCaster* Hand, const FGloamHarrierWay& W, const FGloamHit& One, float Long)
	{
		FGloamGullsPlan Out;
		const bool bAgain = Hand->IsEcho();
		Out.Birds = bAgain ? 2 : W.Count + FMath::Clamp(GloamKitLib::LensOf(Hand, EGloamSpell::GullFlock).Extra, 0, 6);
		Out.Seconds = bAgain ? 5.f : W.Seconds * Long;
		Out.Reach = W.Reach * Long;
		Out.Every = W.Every;
		Out.bStorm = Hand->HasPower(EGloamPower::StormGulls);
		Out.Hit = One;
		Out.Hit.Amount *= W.Main * GloamKitLib::SheetOf(Hand).CompanionScale;
		if (Out.bStorm && GloamKitLib::LensOf(Hand, EGloamSpell::GullFlock).Element == EGloamElement::Count)
		{
			Out.Hit.Element = EGloamElement::Volt;
		}
		return Out;
	}

	bool FreeGulls(UGloamSpellCaster* Hand, UGloamOnTheMark* Way, const FGloamGullsPlan& Flock, const FVector& At)
	{
		AGloamPathGulls* Those = GloamKitLib::Spawn<AGloamPathGulls>(Hand->GetWorld(), At);
		if (!Those)
		{
			return false;
		}
		Hand->Remember(Those);
		Those->Release(Hand, Way, Flock);
		GloamKitLib::Say(Hand, EGloamCue::GullCry, At);
		GloamKitLib::Buzz(Hand, 0.2f, 0.12f);
		return true;
	}
}

bool UGloamOnTheMark::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const FGloamHarrierWay W = Plan();
	FGloamGullsPlan Flock = GloamHarrierPathsLocal::FlockOf(Caster, W, HitNow(1.f), Long());
	Flock.Weaken = W.Growth;
	Flock.Stray = W.Most;
	return GloamHarrierPathsLocal::FreeGulls(Caster, this, Flock, Feet());
}

bool UGloamOnTheMark::MarkFell()
{
	if (RankNow() < 10)
	{
		return false;
	}
	FastLeft = 3.f;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Feet(), 120.f, 0.3f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Feather, UGloamSpellCaster::Raised(Feet()), FVector::UpVector, 10, 220.f, 1.f);
	}
	return true;
}

void UGloamOnTheMark::Step(float DeltaTime)
{
	Super::Step(DeltaTime);
	FastLeft = FMath::Max(FastLeft - DeltaTime, 0.f);
}

void UGloamOnTheMark::Clear()
{
	Super::Clear();
	FastLeft = 0.f;
}

bool UGloamShoreWatch::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const FGloamHarrierWay W = Plan();
	FGloamGullsPlan Flock = GloamHarrierPathsLocal::FlockOf(Caster, W, HitNow(1.f), Long());
	Flock.bGuards = true;
	Flock.Rest = W.Rest;
	Flock.Drop = HitNow(W.Side);
	return GloamHarrierPathsLocal::FreeGulls(Caster, nullptr, Flock, Feet());
}

// ---------------------------------------------------------------- Clouds of barbs

void AGloamBarbCloud::MakeBarbs(int32 Count, float Radius, EGloamElement Look, float Scale)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		AddBody(TEXT("SM_FxShard"), GloamElementColour(Look), 5.f, FVector(4.2, 0.8, 0.8) * Scale);
		const FVector Out = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * (Radius * FMath::Sqrt(FMath::FRand()));
		Falling.Add(FVector(Out.X, Out.Y, FMath::FRandRange(200.f, 1100.f)));
	}
}

int32 AGloamBarbCloud::DropBarbs(float Radius, float DeltaTime, float Again)
{
	const FVector Slant(0.32, 0.32, 1.0);
	const FRotator Point = (-Slant).Rotation();
	int32 Landed = 0;
	for (int32 Index = 0; Index < Falling.Num() && Index < BodyJoints.Num(); ++Index)
	{
		FVector& Each = Falling[Index];
		const bool bBefore = Each.Z > 0.0;
		Each.Z -= 2600.f * DeltaTime;
		if (Each.Z <= 0.0 && bBefore)
		{
			++Landed;
			if (Again > 0.f)
			{
				const FVector Out = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * (Radius * FMath::Sqrt(FMath::FRand()));
				Each = FVector(Out.X, Out.Y, FMath::FRandRange(0.65f, 1.f) * Again);
			}
		}
		if (BodyJoints[Index])
		{
			// Those that stay stick out of the floor.
			const double Height = FMath::Max(Each.Z, 14.0);
			BodyJoints[Index]->SetRelativeLocationAndRotation(FVector(Each.X, Each.Y, 0.0) + Slant * Height, Point);
			BodyJoints[Index]->SetVisibility(Each.Z < 950.0, true);
		}
	}
	return Landed;
}

void AGloamBarbCloud::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamFx* Fx = Mark != 0 ? UGloamFx::Get(this) : nullptr)
	{
		Fx->EndPool(Mark);
	}
	Mark = 0;
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Walking Rain

void AGloamWalkingRain::Pour(UGloamSpellCaster* InCaster, UGloamWalkingRainPath* InPath, const FGloamHit& InHit, float InRadius, float InSeconds, float InEvery)
{
	SourceCaster = InCaster;
	Path = InPath;
	Hit = InHit;
	Radius = InRadius;
	TimeLeft = InSeconds;
	Every = InEvery;
	MakeBarbs(22, Radius, Hit.Element, 1.f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Mark = Fx->Pool(GloamKitLib::Flat(GetActorLocation()), Radius, TimeLeft + 2.f, Hit.Element);      // an echo may add a second
	}
	UGloamWetGround::PuddleLaid(this, Radius, Hit.Element, true);
}

void AGloamWalkingRain::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	const UGloamWalkingRainPath* Way = Path.Get();
	TimeLeft -= DeltaTime;
	if (!From || !Way || TimeLeft <= 0.f)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	const FVector At = Way->Walk(GloamKitLib::Flat(GetActorLocation()), DeltaTime);
	SetActorLocation(At);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx && Mark != 0)
	{
		Fx->MovePool(Mark, At);
	}
	if (DropBarbs(Radius, DeltaTime, 1000.f) > 0 && Fx)
	{
		const FVector Spot = At + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * (Radius * FMath::FRand()) + FVector(0.0, 0.0, 8.0);
		Fx->Motes(UGloamSpellCaster::MoteOf(Hit.Element), Spot, FVector::UpVector, 4, 240.f, 0.7f, 0.9f);
	}
	CueLeft -= DeltaTime;
	if (CueLeft <= 0.f)
	{
		CueLeft = 0.55f;
		GloamKitLib::Say(this, EGloamCue::BarbRain, At, FMath::FRandRange(1.05f, 1.18f));
	}
	Beat -= DeltaTime;
	if (Beat > 0.f)
	{
		return;
	}
	Beat += Every;
	const TArray<AGloamCreature*> Struck = GloamKitLib::StrikeRound(From, At, Radius, Hit);
	if (IsActorBeingDestroyed())
	{
		return;
	}
	for (AGloamCreature* Each : Struck)
	{
		GloamHarrierPathsLocal::Touch(From, Each, EGloamElement::Brine, At);      // the chill slows them, as in the old rain
	}
	if (AGloamWizard* Me = Wielder())
	{
		Me->Shake(0.06f);
	}
}

FVector UGloamWalkingRainPath::Walk(const FVector& At, float DeltaTime) const
{
	const AGloamWizard* Me = Hero();
	if (!Me)
	{
		return At;
	}
	const FGloamHarrierWay W = Plan();
	FVector Stride = FVector::ZeroVector;
	const bool bSteered = IsSteered();
	const AActor* Held = Me->GetLocked();
	if (bSteered && Held)
	{
		Stride = (GloamKitLib::FeetOf(Held) - At).GetClampedToMaxSize(W.Speed * DeltaTime);
	}
	else if (bSteered && GloamKitLib::OnPad(Caster))
	{
		Stride = Me->GetAim() * (W.Speed * DeltaTime);           // the right stick pushes it
	}
	else if (bSteered)
	{
		Stride = (GloamKitLib::Flat(Caster->PickGround(W.Reach * Long())) - At).GetClampedToMaxSize(W.Speed * DeltaTime);
	}
	else if (const AGloamCreature* Near = GloamHarrierPathsLocal::Nearest(Caster, At, 700.f, [](const AGloamCreature*) { return false; }))
	{
		// Nobody pushes: at rank 10 it follows by itself, before that it only drifts.
		Stride = (GloamKitLib::FeetOf(Near) - At).GetClampedToMaxSize((RankNow() >= 10 ? 330.f : 130.f) * DeltaTime);
	}
	const FVector Home = Feet();
	const FVector Next = Home + (At + Stride - Home).GetClampedToMaxSize(W.Reach * Long());
	return GloamKitLib::Footing(Caster, At, Next);
}

bool UGloamWalkingRainPath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	if (Caster->IsEcho() && Cloud.IsValid())
	{
		Cloud->Longer(1.f);
		return true;
	}
	const FGloamHarrierWay W = Plan();
	const FVector Spot = GloamKitLib::Flat(Caster->PickGround(W.Reach * Long(), 0.3f));
	AGloamWalkingRain* Fresh = GloamKitLib::Spawn<AGloamWalkingRain>(Caster->GetWorld(), Spot);
	if (!Fresh)
	{
		return false;
	}
	Caster->Remember(Fresh);
	Fresh->Pour(Caster, this, HitNow(W.Main), W.Radius * GloamKitLib::AreaOf(Caster, Row.Spell), W.Seconds * Long(), W.Every);
	Cloud = Fresh;
	const FVector Bow = Me->HandAt(true);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(UGloamSpellCaster::MoteOf(Caster->ElementOf(Row.Spell)), Bow, FVector::UpVector, 26, 1400.f, 0.18f, 1.2f);
	}
	GloamKitLib::Say(Caster, EGloamCue::BowVolley, Bow, 0.9f);
	Me->Shake(0.15f);
	GloamKitLib::Buzz(Caster, 0.35f, 0.12f);
	return true;
}

void UGloamWalkingRainPath::Clear()
{
	Super::Clear();
	if (AGloamWalkingRain* Old = Cloud.Get())
	{
		Old->Destroy();
	}
	Cloud.Reset();
}

// ---------------------------------------------------------------- Nail Field

void AGloamNailField::Call(UGloamSpellCaster* InCaster, const FGloamNailFieldPlan& InPlan)
{
	SourceCaster = InCaster;
	Field = InPlan;
}

void AGloamNailField::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	if (!From)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	UGloamFx* Fx = UGloamFx::Get(this);
	Age += DeltaTime;
	if (!bDown)
	{
		Pulse -= DeltaTime;
		if (Fx && Pulse <= 0.f)
		{
			// Quicker and quicker: one sees when it comes.
			Pulse = FMath::Lerp(0.3f, 0.1f, FMath::Clamp(Age / Field.Delay, 0.f, 1.f));
			Fx->Ring(At, Field.Radius, Pulse + 0.1f, Field.Fall.Element);
		}
		if (Falling.Num() == 0 && Age > Field.Delay - 0.38f)
		{
			MakeBarbs(34, Field.Radius * 0.96f, Field.Fall.Element, 1.f);
			GloamKitLib::Say(this, EGloamCue::BarbRain, At, 0.75f);
		}
		DropBarbs(Field.Radius, DeltaTime, 0.f);
		if (!bDrawn && Field.Gather > 0.f && Age > Field.Delay - 0.45f)
		{
			bDrawn = true;                                     // Gather draws them in before it falls
			TArray<AGloamCreature*> Near;
			From->Gather(At, Field.Radius * 1.4f, Near);
			for (AGloamCreature* Each : Near)
			{
				GloamHarrierPathsLocal::Touch(From, Each, EGloamElement::Force, At, -Field.Gather / 0.18f);
			}
		}
		if (Age >= Field.Delay)
		{
			Land();
		}
		return;
	}

	DropBarbs(Field.Radius, DeltaTime, 0.f);
	Beat -= DeltaTime;
	if (Beat <= 0.f)
	{
		Beat += 0.5f;
		Prick();
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
	if (Age < Field.Seconds)
	{
		return;
	}
	if (Field.Rise.Amount > 0.f)
	{
		if (Fx)
		{
			Fx->Ring(At, Field.Radius, 0.2f, Field.Rise.Element);
			Fx->Motes(EGloamMote::Splinter, At + FVector(0.0, 0.0, 10.0), FVector::UpVector, 40, 700.f, 0.35f, 1.1f);
		}
		GloamKitLib::Say(this, EGloamCue::BowVolley, At, 1.25f);
		GloamKitLib::StrikeRound(From, At, Field.Radius, Field.Rise);
	}
	if (!IsActorBeingDestroyed())
	{
		Destroy();
	}
}

void AGloamNailField::Land()
{
	UGloamSpellCaster* From = Source();
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	bDown = true;
	Age = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(UGloamSpellCaster::Raised(At), Field.Radius, Field.Fall.Element, 1.1f);
		Fx->Ring(At, Field.Radius, 0.18f, Field.Fall.Element);
		Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 26, 420.f, 1.f, 1.8f);
		Fx->Scar(At, Field.Radius * 0.9f, Field.Fall.Element);
		Mark = Fx->Pool(At, Field.Radius, Field.Seconds, EGloamElement::Force);
	}
	GloamKitLib::Say(this, EGloamCue::LodestarLand, At, 1.2f);
	GloamKitLib::Buzz(this, 0.7f, 0.18f);
	if (AGloamWizard* Me = Wielder())
	{
		Me->Shake(0.45f);
	}
	GloamKitLib::StrikeRound(From, At, Field.Radius, Field.Fall);
}

// Whoever has walked since the last beat has walked on nails.
void AGloamNailField::Prick()
{
	UGloamSpellCaster* From = Source();
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	TArray<AGloamCreature*> Inside;
	From->Gather(At, Field.Radius, Inside);
	TMap<TWeakObjectPtr<AGloamCreature>, FVector> Now;
	TArray<TWeakObjectPtr<AGloamCreature>> Walking;
	for (AGloamCreature* Each : Inside)
	{
		const TWeakObjectPtr<AGloamCreature> Key(Each);
		const FVector Spot = GloamKitLib::FeetOf(Each);
		const FVector* Before = Walkers.Find(Key);
		if (!Before || FVector::Dist2D(*Before, Spot) > 25.0)
		{
			Walking.Add(Key);                                  // one that is new here has just stepped in
		}
		Now.Add(Key, Spot);
	}
	Walkers = MoveTemp(Now);
	UGloamFx* Fx = UGloamFx::Get(this);
	for (const TWeakObjectPtr<AGloamCreature>& Key : Walking)
	{
		AGloamCreature* Each = Key.Get();
		if (!GloamHarrierPathsLocal::IsFit(Each))
		{
			continue;
		}
		if (Fx)
		{
			Fx->Sparks(GloamKitLib::FeetOf(Each) + FVector(0.0, 0.0, 10.0), FVector::UpVector, 3, EGloamElement::Force);
		}
		GloamHarrierPathsLocal::Touch(From, Each, EGloamElement::Brine, At);      // only the slowness of the chill
		if (!GloamHarrierPathsLocal::IsFit(Each))
		{
			continue;
		}
		FGloamHit Hit = Field.Prick;
		Hit.Origin = At;
		From->Strike(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
}

bool UGloamNailFieldPath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	const FGloamHarrierWay W = Plan();
	const bool bAgain = Caster->IsEcho();
	FGloamNailFieldPlan Field;
	Field.Delay = W.Every;
	Field.Radius = W.Radius * GloamKitLib::AreaOf(Caster, Row.Spell);
	Field.Seconds = bAgain ? 0.4f : W.Seconds * Long();        // an echo is one more fall, a third as strong, and leaves no nails
	Field.Fall = HitNow(W.Main * (bAgain ? 1.f / 3.f : 1.f));
	Field.Fall.bStagger = !bAgain;
	Field.Prick = HitNow(bAgain ? 0.f : W.Side);
	Field.Prick.bStatus = false;
	Field.Rise = HitNow(bAgain ? 0.f : W.Third);
	Field.Gather = Lens().Gather;
	const FVector Spot = GloamKitLib::Flat(Caster->PickGround(W.Reach * Long(), Field.Delay));
	AGloamNailField* Fresh = GloamKitLib::Spawn<AGloamNailField>(Caster->GetWorld(), Spot);
	if (!Fresh)
	{
		return false;
	}
	Caster->Remember(Fresh);
	Fresh->Call(Caster, Field);
	const FVector Bow = Me->HandAt(true);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(UGloamSpellCaster::MoteOf(Field.Fall.Element), Bow, FVector::UpVector, 34, 1500.f, 0.14f, 1.3f);
	}
	GloamKitLib::Say(Caster, EGloamCue::BowVolley, Bow, 0.7f);
	Me->Shake(0.18f);
	Me->KickCamera(-Me->GetAim(), 0.3f);
	GloamKitLib::Buzz(Caster, 0.4f, 0.15f);
	return true;
}
