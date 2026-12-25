// The rules that single pieces carry, played: oddities, endings, curses and pieces with a story. And what was done is counted here for
// the gear that remembers. The rows of the weapons stand in GloamForgeHand.cpp.
#include "Hero/GloamForgeHand.h"

#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamDeeds.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Engine/World.h"
#include "World/GloamForgeFinds.h"

namespace GloamForgeHandGearLocal
{
	constexpr float NearReach = 400.f;
	constexpr float WriteEvery = 10.f;          // seconds; writing works the sheet out anew, so not after every foe
	constexpr float FloorAfter = 0.6f;          // after the hero stands on a new floor and its tonics are filled up
	constexpr float PushFade = 0.18f;
	const FLinearColor Amber(1.f, 0.74f, 0.34f);
}

void UGloamForgeHand::Setup(UGloamSpellCaster* InCaster)
{
	Caster = InCaster;
	if (!DeedHandle.IsValid())
	{
		DeedHandle = GloamDeeds::OnDeed().AddUObject(this, &UGloamForgeHand::Hears);
	}
	Reset();
}

void UGloamForgeHand::BeginDestroy()
{
	GloamDeeds::OnDeed().Remove(DeedHandle);
	DeedHandle.Reset();
	Super::BeginDestroy();
}

void UGloamForgeHand::Reset()
{
	Row.Reset();
	Gear.Reset();
	DropLine();
	DropHabits();
	bOwn = false;
	DodgedAt = SkillAt = -100.f;
	FloorAt = Clock;
	StillFor = WalkFor = LookLeft = LeapRest = 0.f;
	NearFoes = 0;
	bFought = false;
	Stronger = EGloamSpell::None;
	StrongerBy = 1.f;
	Blow = FBlow();
	SeenIn = MAX_uint64;
}

void UGloamForgeHand::Step(float DeltaTime)
{
	const AGloamWizard* Me = Hero();
	if (!Me)
	{
		return;
	}
	Clock += DeltaTime;
	LeapRest -= DeltaTime;
	StepHabits(DeltaTime);
	const bool bMoves = Me->GetVelocity().SizeSquared2D() > FMath::Square(40.0);
	StillFor = bMoves ? 0.f : StillFor + DeltaTime;
	WalkFor = bMoves ? WalkFor + DeltaTime : 0.f;
	LeastHealth = FMath::Min(LeastHealth, Me->HealthFraction());

	LookLeft -= DeltaTime;
	if (LookLeft <= 0.f)
	{
		LookLeft = 0.25f;
		TArray<AGloamCreature*> Around;
		const FVector Feet = GloamKitLib::FeetOf(Me);
		Caster->Gather(Feet, GloamForgeHandGearLocal::NearReach, Around);
		NearFoes = Around.Num();
		const AGloamGameMode* Mode = AGloamGameMode::Get(Caster);
		bDark = Mode && GloamForge::IsDark(Mode->GetFloorInfo());
		if (UGloamHero* Who = WantsFamilies() != GloamFamilies::IsOn() ? UGloamGameInstance::HeroOf(Caster) : nullptr)
		{
			GloamFamilies::SetOn(WantsFamilies());
			Who->Change([](FGloamHeroSave&) { return true; });     // the sheet asks the same switch; HeroChanged follows
			return;
		}
	}
	if (OnLine.IsStale() || (OnLine.IsValid() && (LineUntil < Clock || !OnLine->IsUp())))
	{
		DropLine();
	}
	if (FloorIn > 0.f && (FloorIn -= DeltaTime) <= 0.f)
	{
		UGloamHero* Who = UGloamGameInstance::HeroOf(Caster);
		if (Who && (bListens || !Gear.IsEmpty()) && Who->Data().Forge.FloorTold != Who->Data().FloorVisits)
		{
			Who->Change([](FGloamHeroSave& Data) { Data.Forge.FloorTold = Data.FloorVisits; return true; });
			Tell(EGloamWhen::Floor);
		}
	}

	const bool bFight = Caster->InFight();
	if (bFight != bFought)
	{
		bFought = bFight;
		SeenIn = MAX_uint64;
		Tell(bFight ? EGloamWhen::FightBegins : EGloamWhen::FightEnds);
	}
	if (!Gear.IsEmpty())
	{
		TArray<FGloamGearDeed> Deeds;
		Gear.Step(Now(), Deeds);
		for (const FGloamGearDeed& Each : Deeds) { Work(Each, nullptr, Me->GetActorLocation()); }
	}
	WriteLeft -= DeltaTime;
	if (bAnyNote && WriteLeft <= 0.f)
	{
		WriteNotes();
	}
}

// ---------------------------------------------------------------- How things stand

const FGloamGearNow& UGloamForgeHand::Now() const
{
	if (SeenIn != GFrameCounter)
	{
		SeenIn = GFrameCounter;
		const AGloamWizard* Me = Hero();
		Seen.Clock = Clock;
		Seen.Health = Me ? Me->HealthFraction() : 1.f;
		Seen.Gauge = Me ? Me->GetMana() / FMath::Max(Me->GetMaxMana(), 1.f) : 0.f;
		Seen.StillFor = StillFor;
		Seen.WalkFor = WalkFor;
		Seen.Near = NearFoes;
		Seen.SinceDodge = Clock - DodgedAt;
		Seen.SinceSkill = Clock - SkillAt;
		Seen.OnFloor = Clock - FloorAt;
		Seen.bDark = bDark;
		Seen.bDry = bDry;
		Seen.bFight = bFought;
	}
	return Seen;
}

FGloamGearFoe UGloamForgeHand::GearSeen(const AGloamCreature& Foe) const
{
	const FGloamRowSeen Plain = SeenBy(Foe);
	FGloamGearFoe Out;
	Out.Gap = Plain.Gap;
	Out.Health = Plain.Health;
	Out.bLarge = Plain.bLarge;
	Out.bBehind = Plain.bBehind;
	Out.bAiling = Foe.IsScorched() || Foe.IsChilled() || Foe.IsJolted();
	return Out;
}

float UGloamForgeHand::HurtShare(const UGloamSpellCaster* From, const FGloamHit* Hit)
{
	const UGloamForgeHand* Mine = Of(From);
	if (!Mine) { return 1.f; }
	float Front = 0.f;
	if (const AGloamWizard* Me = Hit && Hit->bStatus ? Mine->Hero() : nullptr)
	{
		const FVector Toward = (Hit->Origin - Me->GetActorLocation()).GetSafeNormal2D();
		Front = (Me->GetActorForwardVector() | Toward) > 0.35 ? Mine->Row.FrontGuard(Mine->Clock) : 0.f;
	}
	return (1.f - Front) * (Mine->Gear.IsEmpty() ? 1.f : Mine->Gear.Taken(Mine->Now()));
}

float UGloamForgeHand::MoveShare(const UGloamSpellCaster* From)
{
	const UGloamForgeHand* Mine = Of(From);
	return Mine && !Mine->Gear.IsEmpty() ? Mine->Gear.Pace(Mine->Now()) : 1.f;
}

float UGloamForgeHand::TonicShare(const UGloamSpellCaster* From)
{
	const UGloamForgeHand* Mine = Of(From);
	return Mine && !Mine->Gear.IsEmpty() ? FMath::Clamp(1.f + Mine->Gear.Sum(EGloamDo::Tonics, Mine->Now()), 0.5f, 2.5f) : 1.f;
}

float UGloamForgeHand::Heard(const AGloamWizard* Who)
{
	const UGloamForgeHand* Mine = Of(Who ? Who->FindComponentByClass<UGloamSpellCaster>() : nullptr);
	return Mine && !Mine->Gear.IsEmpty() ? Mine->Gear.Heard(Mine->Now()) : 1.f;
}

// ---------------------------------------------------------------- Moments of a fight

float UGloamForgeHand::StrikeShare(const AGloamCreature& Victim, EGloamSpell Which, const FGloamHit& Hit)
{
	Blow.Key = Victim.GetUniqueID();
	Blow.Foe = GearSeen(Victim);
	Blow.Element = Hit.Element;
	Blow.bCrit = Hit.bCrit;
	float Share = 1.f;
	if (RowFor(Which) && Hit.bStatus)
	{
		Share *= Row.Harm(SeenBy(Victim), Clock);
	}
	if (Which != EGloamSpell::None && Which == Stronger && Clock - SkillAt < 6.f)
	{
		Share *= StrongerBy;
	}
	if (!Gear.IsEmpty())
	{
		Share *= Gear.Harm(Now(), Blow.Foe, Which == EGloamSpell::None ? EGloamWhen::Always : IsBasic(Which) ? EGloamWhen::Basic : EGloamWhen::Skill);
	}
	return Share;
}

void UGloamForgeHand::Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit)
{
	if (Which == EGloamSpell::None || !Hit.bStatus || !IsValid(Victim) || !Hero())
	{
		return;
	}
	NetShare(Victim, Hit);
	if (RowFor(Which))
	{
		TArray<FGloamRowDeed> Deeds;
		Row.Landed(SeenBy(*Victim), Clock, Deeds);
		RowDeeds(Victim, Deeds);
		if (Row.KeepsLine() && Victim->IsUp())
		{
			HoldLine(Victim);
		}
	}
	if (Gear.IsEmpty())
	{
		return;
	}
	const FGloamGearFoe Foe = Blow.Key == Victim->GetUniqueID() ? Blow.Foe : GearSeen(*Victim);
	TArray<FGloamGearDeed> Deeds;
	Gear.Tell(IsBasic(Which) ? EGloamWhen::Basic : EGloamWhen::Skill, Now(), &Foe, Deeds);
	if (Hit.bCrit) { Gear.Tell(EGloamWhen::Crit, Now(), &Foe, Deeds); }
	for (const FGloamGearDeed& Each : Deeds)
	{
		if (Each.Rule->Do != EGloamDo::Again)
		{
			Work(Each, Victim, Victim->GetActorLocation());
			continue;
		}
		// The same blow once more, a little later, as a blow of no skill.
		const TWeakObjectPtr<AGloamCreature> Weak(Victim);
		FGloamHit Twice = Hit;
		Twice.Amount = Caster->HitOf(Which, Each.Rule->A).Amount;     // from the plain blow, so that a crit rolls anew
		Twice.bCrit = false;
		Twice.PushSpeed = 0.f;
		Soon(0.09f, [this, Weak, Twice]()
		{
			AGloamCreature* Same = Weak.Get();
			if (!Same || !Same->IsUp()) { return; }
			if (UGloamFx* Fx = UGloamFx::Get(Caster)) { Fx->Motes(EGloamMote::Glint, Same->GetActorLocation(), FVector::UpVector, 6, 260.f, 0.8f); }
			Caster->Strike(Same, Twice);
		});
	}
}

void UGloamForgeHand::FoeFell(AGloamCreature* Who, EGloamSpell Which)
{
	if (!Who)
	{
		return;
	}
	NoteFall(*Who, Which);
	if (OnLine.Get() == Who) { DropLine(); }
	// Only what a skill felled: a blast of this gear must not wake the next one.
	if (Which == EGloamSpell::None || Gear.IsEmpty())
	{
		return;
	}
	Tell(EGloamWhen::Fall, Who);
	if (!GloamKitLib::IsCommon(Who)) { Tell(EGloamWhen::EliteFall, Who); }
}

void UGloamForgeHand::HurtBy(bool bLoud)
{
	if (bLoud) { Tell(EGloamWhen::Hurt); }
}

void UGloamForgeHand::Dodged(const FVector& From)
{
	DodgedAt = Clock;
	SeenIn = MAX_uint64;
	if (Row.Dodged(Clock))
	{
		Caster->ClearCooldown(Basic);
		if (UGloamFx* Fx = UGloamFx::Get(Caster)) { Fx->Cue(EGloamCue::RivetShot, GloamKitLib::FeetOf(Hero()), 1.6f); }
	}
	JerkLine();
	Tell(EGloamWhen::Dodge);
}

// ---------------------------------------------------------------- What a rule does

void UGloamForgeHand::Soon(float Seconds, TFunction<void()> Do)
{
	if (!Caster)
	{
		return;
	}
	const FGloamCredit Nobody(Caster, EGloamSpell::None);
	const TWeakObjectPtr<UGloamForgeHand> Weak(this);
	Caster->Later(Seconds, [Weak, Todo = MoveTemp(Do)]()
	{
		if (Weak.IsValid() && Weak->Hero() && Weak->Hero()->IsUp()) { Todo(); }
	});
}

void UGloamForgeHand::Tell(EGloamWhen What, AGloamCreature* Foe)
{
	const AGloamWizard* Me = Hero();
	if (Gear.IsEmpty() || !Me)
	{
		return;
	}
	TArray<FGloamGearDeed> Deeds;
	const FGloamGearFoe Met = Foe ? (Blow.Key == Foe->GetUniqueID() ? Blow.Foe : GearSeen(*Foe)) : FGloamGearFoe();
	Gear.Tell(What, Now(), Foe ? &Met : nullptr, Deeds);
	const FVector At = Foe ? Foe->GetActorLocation() : Me->GetActorLocation();
	for (const FGloamGearDeed& Each : Deeds) { Work(Each, Foe, At); }
}

void UGloamForgeHand::Work(const FGloamGearDeed& Deed, TWeakObjectPtr<AGloamCreature> Foe, const FVector& At)
{
	const FGloamGearRule& Rule = *Deed.Rule;
	AGloamWizard* Me = Hero();
	UGloamFx* Fx = UGloamFx::Get(Caster);
	if (!Me)
	{
		return;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const float A = Rule.A;
	switch (Rule.Do)
	{
	case EGloamDo::Round:
	case EGloamDo::RoundAt:
	{
		FGloamHit Hit = Listed(A);
		Hit.Element = Rule.Element;
		Hit.PushSpeed = 90.f;
		Ring(Rule.Do == EGloamDo::Round ? Feet : At, Rule.Reach, Hit);
		break;
	}
	case EGloamDo::Bolt:
	{
		FGloamHit Hit = Listed(A);
		Hit.Element = Rule.Element;
		const FVector From = At;
		Soon(0.06f, [this, From, Foe, Hit]()
		{
			TArray<AGloamCreature*> Found;
			Caster->Gather(From, 650.f, Found);
			AGloamCreature* Next = nullptr;
			double Best = MAX_dbl;
			for (AGloamCreature* Each : Found)
			{
				const double Far = FVector::DistSquared2D(From, Each->GetActorLocation());
				if (Each != Foe.Get() && Far < Best && Caster->CanSee(From, Each)) { Best = Far; Next = Each; }
			}
			if (!Next) { return; }
			FGloamHit Own = Hit;
			Own.Origin = From;
			if (UGloamFx* Show = UGloamFx::Get(Caster)) { Show->Beam(UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(Next->GetActorLocation()), 9.f, 0.16f, Own.Element); }
			Caster->Strike(Next, Own);
		});
		break;
	}
	case EGloamDo::Mend:
		Me->Heal(Me->GetMaxHealth() * A);
		break;
	case EGloamDo::Self:
		Me->Health = FMath::Max(Me->Health - Me->GetMaxHealth() * A, FMath::Min(Me->Health, 1.f));
		if (Fx) { Fx->Motes(EGloamMote::Ember, Me->GetActorLocation(), FVector::UpVector, 4, 90.f, 0.6f, 0.7f, FLinearColor(0.8f, 0.1f, 0.15f)); }
		break;
	case EGloamDo::Ward:
		Caster->LendWard(A);
		break;
	case EGloamDo::Gauge:
		Caster->GainMana(Me->GetMaxMana() * A);
		break;
	case EGloamDo::Sooner:
		for (int32 Index = 1; Index < GloamCount<EGloamSpell>(); ++Index)
		{
			if (Caster->Left[Index] > 0.f && !IsBasic(static_cast<EGloamSpell>(Index))) { Caster->Left[Index] = FMath::Max(Caster->Left[Index] - A, 0.f); }
		}
		break;
	case EGloamDo::Push:
	case EGloamDo::Stagger:
		if (Foe.IsValid())
		{
			FGloamHit Hit = Listed(0.05f);
			Hit.Origin = Feet;
			Hit.bStagger = Rule.Do == EGloamDo::Stagger;
			Hit.PushSpeed = Rule.Do == EGloamDo::Push && GloamKitLib::IsCommon(Foe.Get()) ? A / GloamForgeHandGearLocal::PushFade : 0.f;
			Soon(0.02f, [this, Foe, Hit]() { if (Foe.IsValid() && Foe->IsUp()) { Caster->Strike(Foe.Get(), Hit); } });
		}
		break;
	case EGloamDo::Hold:
		if (Foe.IsValid()) { Foe->Root(A); }
		break;
	case EGloamDo::Weaken:
		if (Foe.IsValid()) { Foe->Weaken(A, Rule.Seconds); }
		break;
	case EGloamDo::Tonic:
		Me->AddTonic(FMath::RoundToInt32(A));
		if (UGloamUi* Ui = A < 0.f ? UGloamUi::Get(Caster) : nullptr) { Ui->Toast(NSLOCTEXT("GloamForgeHand", "Drunk", "It drinks one of your tonics"), GloamForgeHandGearLocal::Amber); }
		break;
	default:
		break;                                                 // shares that last are kept by the rules themselves
	}
}

// ---------------------------------------------------------------- What was done

void UGloamForgeHand::Note(EGloamFeat What, int32 Count)
{
	if (bListens && Count > 0)
	{
		Times[GloamIndex(What)] += Count;
		if (!bAnyNote) { WriteLeft = GloamForgeHandGearLocal::WriteEvery; }
		bAnyNote = true;
	}
}

void UGloamForgeHand::NoteFall(const AGloamCreature& Who, EGloamSpell Which)
{
	if (!bListens)
	{
		return;
	}
	Note(EGloamFeat::Falls);
	const FGloamGearNow& How = Now();
	if (How.bDark) { Note(EGloamFeat::FallsDark); }
	if (How.Health < 0.4f) { Note(EGloamFeat::FallsHurting); }
	if (How.Health > 0.9f) { Note(EGloamFeat::FallsHale); }
	if (NearFoes >= 4) { Note(EGloamFeat::FallsCrowd); }
	if (How.SinceDodge < 2.f) { Note(EGloamFeat::FallsDodged); }
	if (Which != EGloamSpell::None) { Note(IsBasic(Which) ? EGloamFeat::FallsBasic : EGloamFeat::FallsSkill); }
	const AGloamFoe* Foe = Cast<AGloamFoe>(&Who);
	if (Foe && Foe->IsElite()) { Note(EGloamFeat::Elites); }
	if (Blow.Key != Who.GetUniqueID())
	{
		return;                                                // a companion or a machine did it: nobody saw how
	}
	const EGloamElement Element = Blow.Element;
	if (Element == EGloamElement::Ember) { Note(EGloamFeat::FallsFire); }
	if (Element == EGloamElement::Brine) { Note(EGloamFeat::FallsWater); }
	if (Element == EGloamElement::Brine || Element == EGloamElement::Volt) { Note(EGloamFeat::FallsStorm); }
	if (Blow.Foe.bAiling) { Note(EGloamFeat::FallsAiling); }
	if (Blow.Foe.bBehind) { Note(EGloamFeat::FallsBehind); }
	if (Blow.bCrit) { Note(EGloamFeat::FallsCrit); }
	if (Blow.Foe.Gap > 700.f) { Note(EGloamFeat::FallsFar); }
	if (Blow.Foe.Gap < 300.f) { Note(EGloamFeat::FallsNear); }
}

void UGloamForgeHand::Hears(const UWorld* World, const FGloamDeed& Deed)
{
	if (!Caster || World != Caster->GetWorld())
	{
		return;
	}
	switch (Deed.What)
	{
	case EGloamDeed::FoeFell:       if (Deed.bLeader) { Note(EGloamFeat::Leaders); } break;
	case EGloamDeed::BossFell:
		Note(EGloamFeat::Bosses);
		if (bDry) { Note(EGloamFeat::BossDry); }
		if (Deed.Count <= 3) { Note(EGloamFeat::BossClean); }
		if (Deed.Amount < 0.3f) { Note(EGloamFeat::BossHurting); }
		WriteLeft = 0.f;
		break;
	case EGloamDeed::Reaction:      Note(EGloamFeat::Reactions, Deed.Count); break;
	case EGloamDeed::PlaceUsed:     Note(EGloamFeat::Places, Deed.Count); break;
	case EGloamDeed::SecretFound:   Note(EGloamFeat::Secrets); break;
	case EGloamDeed::ChestOpened:   Note(EGloamFeat::Chests); break;
	case EGloamDeed::ShrineUsed:    Note(EGloamFeat::Shrines); break;
	case EGloamDeed::ThingSmashed:  Note(EGloamFeat::Smashed); break;
	case EGloamDeed::BeastFelled:   Note(EGloamFeat::Beasts); break;
	case EGloamDeed::FinishingMove: Note(EGloamFeat::Finishers); break;
	case EGloamDeed::ErrandEnded:
		Note(EGloamFeat::Errands);
		GloamForgeFinds::ErrandEnded(Caster, Deed.Id);
		break;
	case EGloamDeed::SkillUsed:     if (!IsBasic(Deed.Skill)) { Note(EGloamFeat::Skills); } break;
	case EGloamDeed::LateDodge:
		Note(EGloamFeat::LateDodges);
		Tell(EGloamWhen::LateDodge);
		break;
	case EGloamDeed::TonicDrunk:
		Note(EGloamFeat::Tonics);
		Tell(EGloamWhen::Tonic);
		bDry = false;
		SeenIn = MAX_uint64;
		break;
	case EGloamDeed::FloorEntered:
	{
		// Who comes back to a floor that was kept does not begin it again: no second gift, and nobody knows what was drunk before.
		const UGloamHero* Who = UGloamGameInstance::HeroOf(Caster);
		const bool bBack = Who && Who->Data().Forge.FloorTold == Who->Data().FloorVisits;
		bDry = !bBack;
		LeastHealth = bBack ? 0.f : 1.f;
		FloorAt = bBack ? Clock - 1000.f : Clock;
		FloorIn = GloamForgeHandGearLocal::FloorAfter;
		SeenIn = MAX_uint64;
		break;
	}
	case EGloamDeed::FloorDone:
		if (bDry) { Note(EGloamFeat::FloorsDry); }
		if (LeastHealth >= 0.5f) { Note(EGloamFeat::FloorsCalm); }
		WriteNotes();
		break;
	case EGloamDeed::HarbourEntered:
	case EGloamDeed::HeroFell:
		WriteNotes();
		break;
	default:
		break;
	}
}

void UGloamForgeHand::WriteNotes()
{
	UGloamHero* Who = bAnyNote ? UGloamGameInstance::HeroOf(Caster) : nullptr;
	if (!Who)
	{
		return;
	}
	int32 Done[GloamCount<EGloamFeat>()];
	for (int32 Index = 0; Index < GloamCount<EGloamFeat>(); ++Index)
	{
		Done[Index] = Times[Index];
		Times[Index] = 0;
	}
	bAnyNote = false;                                          // first: Change comes back here through HeroChanged
	WriteLeft = GloamForgeHandGearLocal::WriteEvery;
	TArray<FText> News;
	Who->Change([&Done, &News](FGloamHeroSave& Data)
	{
		GloamForge::Count(Data, Done, &News);
		return true;
	});
	UGloamUi* Ui = UGloamUi::Get(Caster);
	for (const FText& Line : News)
	{
		if (Ui) { Ui->Toast(Line, GloamForgeHandGearLocal::Amber); }
	}
	if (News.Num() > 0)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Caster)) { Fx->CueUi(EGloamCue::WispChime); }
	}
}
