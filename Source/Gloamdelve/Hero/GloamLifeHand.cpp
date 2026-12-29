#include "Hero/GloamLifeHand.h"

#include "Gloamdelve.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "World/GloamHazards.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamCompanion.h"
#include "Foes/GloamBrain.h"
#include "Foes/GloamSupportCalls.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamVowHand.h"
#include "Rules/GloamBirthright.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamDiscoveries.h"
#include "Rules/GloamReactions.h"
#include "Ui/GloamLifeOthers.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamLayout.h"

#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamLifeHand"

namespace GloamLifeHandLocal
{
	constexpr float LookEvery = 0.25f;
	constexpr double NearReach = 900.0;                 // awake foes within this are "near"
	constexpr double SmallHealth = 90.0;                // under it, at floor 1, a foe is a small one: the same line as the stagger bar's
	constexpr float WalkSeconds = 1.f;
	constexpr float BurstReach = 320.f;
	constexpr float BurstMultiple = 1.1f;
	constexpr double RoomReach = 2600.0;                // about two rooms
	constexpr double DoorReach = 260.0;                 // the clerk's key
	constexpr double TrapReach = 280.0;
	constexpr float TrapSeconds = 1.2f;
	constexpr float ListenSeconds = 1.f;
	constexpr double CallReach = 1200.0;
	constexpr double ShotFrom = 450.0;                  // a blow from further away than this was thrown
	constexpr float HomeSeconds = 2.5f;
	constexpr int32 MostMet = 64;
	const FLinearColor Amber(1.f, 0.74f, 0.34f);
	const FLinearColor Pale(0.80f, 0.86f, 0.92f);

	template <typename TEnum>
	FName Named(const TCHAR* Front, TEnum Value) { return FName(*(Front + StaticEnum<TEnum>()->GetNameStringByValue(static_cast<int64>(Value)))); }

	bool IsAiling(const AGloamCreature& Who) { return Who.IsScorched() || Who.IsChilled() || Who.IsJolted(); }

	// Nobody has dealt it: a trap, a hazard, the floor. Burning on after its foe has fallen comes without a causer too, but is no blow.
	bool IsHazard(const FGloamHit& Hit, const AActor* Causer) { return !Causer && Hit.bStatus; }

	const FGloamLifeNow* Works(const UObject* From)
	{
		const UGloamLifeHand* Hand = UGloamLifeHand::Get(From);
		return Hand ? &Hand->Now() : nullptr;
	}

	// A share that asks how things stand now. Most heroes have no such line: then nothing is looked up.
	float ShareNow(const UObject* From, EGloamLifeWhat What)
	{
		const UGloamLifeHand* Hand = UGloamLifeHand::Get(From);
		if (!Hand || !Hand->Now().Effects.ContainsByPredicate([What](const FGloamLifeEffect& One) { return One.What == What; })) { return 1.f; }
		return GloamLife::Share(Hand->Now(), What, Hand->Moment());
	}
}

// ---------------------------------------------------------------- What other files call

float GloamLifeWorld::Strike(const UObject* From, const AGloamCreature& Victim, EGloamSpell Which, FGloamHit& Hit)
{
	UGloamLifeHand* Hand = UGloamLifeHand::Get(From);
	return Hand ? Hand->Strike(Victim, Which, Hit) : 1.f;
}

void GloamLifeWorld::Struck(const UObject* From, AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit)
{
	UGloamLifeHand* Hand = IsValid(Victim) ? UGloamLifeHand::Get(From) : nullptr;
	if (Hand) { Hand->Struck(*Victim, Which, Hit); }
}

void GloamLifeWorld::SkillWentOff(const UObject* From, EGloamSpell Which) { if (UGloamLifeHand* Hand = UGloamLifeHand::Get(From)) { Hand->SkillWentOff(Which); } }

bool GloamLifeWorld::IsFree(const UObject* From, EGloamSpell Which)
{
	UGloamLifeHand* Hand = UGloamLifeHand::Get(From);
	return Hand && Hand->IsFree(Which);
}

float GloamLifeWorld::HurtShare(const AGloamWizard& Hero, FGloamHit& Hit, const AActor* Causer)
{
	UGloamLifeHand* Hand = UGloamLifeHand::Get(&Hero);
	return Hand ? Hand->HurtShare(Hit, Causer) : 1.f;
}

float GloamLifeWorld::LastWord(AGloamWizard& Hero, const FGloamHit& Hit, const AActor* Causer, float Amount)
{
	UGloamLifeHand* Hand = UGloamLifeHand::Get(&Hero);
	return Hand ? Hand->LastWord(Hero, Hit, Causer, Amount) : Amount;
}

float GloamLifeWorld::HealShare(const AGloamCreature& Who) { return Who.IsA<AGloamWizard>() ? GloamLifeHandLocal::ShareNow(&Who, EGloamLifeWhat::Heal) : 1.f; }
float GloamLifeWorld::TonicShare(const AGloamWizard& Hero) { return GloamLifeHandLocal::ShareNow(&Hero, EGloamLifeWhat::Tonic); }
float GloamLifeWorld::GaugeShare(const AGloamWizard& Hero) { return GloamLifeHandLocal::ShareNow(&Hero, EGloamLifeWhat::Gauge); }
float GloamLifeWorld::SpeedShare(const AGloamWizard& Hero) { return GloamLifeHandLocal::ShareNow(&Hero, EGloamLifeWhat::Speed); }

float GloamLifeWorld::TonicMore(const AGloamWizard& Hero)
{
	const FGloamLifeNow* Works = GloamLifeHandLocal::Works(&Hero);
	return Works ? FMath::Clamp(GloamLife::Sum(*Works, EGloamLifeWhat::TonicSeconds), 0.f, 6.f) : 0.f;
}

bool GloamLifeWorld::KeepsHeld(const AGloamWizard& Hero)
{
	const UGloamLifeHand* Hand = UGloamLifeHand::Get(&Hero);
	return Hand && Hand->KeepsHeld();
}

bool GloamLifeWorld::SecondDodge(const AGloamWizard& Hero)
{
	UGloamLifeHand* Hand = UGloamLifeHand::Get(&Hero);
	return Hand && Hand->SecondDodge();
}

bool GloamLifeWorld::WalksThrough(const AGloamWizard& Hero)
{
	const UGloamLifeHand* Hand = UGloamLifeHand::Get(&Hero);
	return Hand && Hand->WalksThrough();
}

float GloamLifeWorld::LateWindow(const UObject* From)
{
	const FGloamLifeNow* Works = GloamLifeHandLocal::Works(From);
	return Works ? FMath::Clamp(GloamLife::Sum(*Works, EGloamLifeWhat::LateWindow), 0.f, 0.1f) : 0.f;
}

float GloamLifeWorld::HazardShare(const AGloamFoe& Foe, const FGloamHit& Hit, const AActor* Causer)
{
	if (!GloamLifeHandLocal::IsHazard(Hit, Causer)) { return 1.f; }
	UGloamLifeHand* Hand = UGloamLifeHand::Get(&Foe);
	if (!Hand) { return 1.f; }
	Hand->NoteHazard(Foe);
	return GloamLife::Share(Hand->Now(), EGloamLifeWhat::HazardFoe, Hand->MomentWith(Foe));
}

float GloamLifeWorld::SongWait(const AGloamFoe& Foe)
{
	const AGloamBrain* Brain = ::Cast<AGloamBrain>(Foe.GetController());
	if (!GloamSupportCalls::Sings(Foe.GetKind(), Brain ? Brain->CurrentMoveId() : INDEX_NONE, Foe.IsBoss())) { return 0.f; }
	const FGloamLifeNow* Works = GloamLifeHandLocal::Works(&Foe);
	return Works && Works->Has(EGloamLifeGift::SingersWait) ? 1.f : 0.f;
}

void GloamLifeWorld::StoodOpen(AGloamFoe& Foe) { if (UGloamLifeHand* Hand = UGloamLifeHand::Get(&Foe)) { Hand->StoodOpen(Foe); } }

void GloamLifeWorld::Widen(const UObject* From, GloamReactions::FRow& Row)
{
	const float Share = GloamLifeHandLocal::ShareNow(From, EGloamLifeWhat::React);
	Row.Reach *= Share;
	Row.BodyGap *= Share;
	Row.GroundGap *= Share;
}

void GloamLifeWorld::Fell(UGloamHero& Hero, const UObject* From, float XpBefore) { if (UGloamLifeHand* Hand = UGloamLifeHand::Get(From)) { Hand->Fell(Hero, XpBefore); } }
void GloamLifeWorld::FoeFell(AGloamGameMode& Mode, AGloamFoe& Foe, const AActor* Causer) { if (UGloamLifeHand* Hand = UGloamLifeHand::Get(&Mode)) { Hand->FoeFell(Mode, Foe, Causer); } }

EGloamEvent GloamLifeWorld::WantsEvent(const UObject* From, int32 Floor)
{
	const UGloamLifeHand* Hand = UGloamLifeHand::Get(From);
	return Hand ? Hand->WantsEvent(Floor) : EGloamEvent::None;
}

void GloamLifeWorld::AddMarks(const AGloamGameMode& Mode, TArray<FVector>& OutAt) { if (const UGloamLifeHand* Hand = UGloamLifeHand::Get(&Mode)) { Hand->AddMarks(Mode, OutAt); } }

float GloamLifeWorld::WakeShare(const UObject* From)
{
	const UGloamLifeHand* Hand = UGloamLifeHand::Get(From);
	return Hand ? Hand->WakeShare() : 1.f;
}

float GloamLifeWorld::XpShare(const UObject* From) { return GloamLifeHandLocal::ShareNow(From, EGloamLifeWhat::Xp); }
float GloamLifeWorld::FilingsShare(const UObject* From) { return GloamLifeHandLocal::ShareNow(From, EGloamLifeWhat::Filings); }
float GloamLifeWorld::SmashShare(const UObject* From) { return GloamLifeHandLocal::ShareNow(From, EGloamLifeWhat::Smash); }
float GloamLifeWorld::ShrineShare(const UObject* From) { return GloamLifeHandLocal::ShareNow(From, EGloamLifeWhat::Shrine); }

int32 GloamLifeWorld::ChestItems(const UObject* From)
{
	const FGloamLifeNow* Works = GloamLifeHandLocal::Works(From);
	return Works ? FMath::Max(FMath::RoundToInt32(GloamLife::Sum(*Works, EGloamLifeWhat::ChestItems)), 0) : 0;
}

// ---------------------------------------------------------------- Coming and going

UGloamLifeHand* UGloamLifeHand::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamLifeHand>() : nullptr;
}

bool UGloamLifeHand::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

void UGloamLifeHand::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GloamBirthright::Introduce();
	GloamLifeOthers::Introduce();
	Ear = GloamDeeds::OnDeed().AddUObject(this, &UGloamLifeHand::Heard);
}

void UGloamLifeHand::Deinitialize()
{
	Flush();
	GloamDeeds::OnDeed().Remove(Ear);
	if (UGloamHero* Hero = Bound.Get()) { Hero->OnChanged.Remove(Change); }
	Super::Deinitialize();
}

TStatId UGloamLifeHand::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamLifeHand, STATGROUP_Tickables);
}

UGloamHero* UGloamLifeHand::OwnHero() const
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	return Game && !Game->IsLent() ? Bound.Get() : nullptr;
}

void UGloamLifeHand::Say(const FText& Line, const FLinearColor& Colour) const
{
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(Line, Colour); }
}

void UGloamLifeHand::Bind(UGloamHero* Hero)
{
	if (UGloamHero* Before = Bound.Get())
	{
		Before->OnChanged.Remove(Change);
	}
	// What was counted belongs to the hero that has gone. Everything that leaves a hero flushes first, so there is nothing to give up here.
	Tally.Reset();
	Seconds.Reset();
	Bound = Hero;
	Works = FGloamLifeNow();
	Fight = FGloamLifeFight();
	FloorsAway = 0;
	bCardsShown = false;
	if (!Hero) { return; }
	Change = Hero->OnChanged.AddUObject(this, &UGloamLifeHand::HeroChanged);
	LevelNow = Hero->Data().Level;
	HeroChanged();
}

void UGloamLifeHand::HeroChanged()
{
	const UGloamHero* Hero = Bound.Get();
	if (!Hero) { return; }
	Works = GloamLife::Of(Hero->Data());
	PackThings = 0;
	for (const FGloamItem& Each : Hero->Data().Pack) { PackThings += Each.IsValid() ? 1 : 0; }
}

// ---------------------------------------------------------------- Counting

void UGloamLifeHand::Count(FName What, int32 By)
{
	if (By > 0 && !What.IsNone() && OwnHero()) { Tally.FindOrAdd(What) += By; }
}

void UGloamLifeHand::Flush()
{
	UGloamHero* Hero = OwnHero();
	if (!Hero || Tally.Num() == 0) { return; }
	// False: neither the sheet nor a screen has to follow. The next save writes it.
	Hero->Change([this](FGloamHeroSave& Data)
	{
		for (const TPair<FName, int32>& Pair : Tally) { GloamLife::Count(Data, Pair.Key, Pair.Value); }
		return false;
	});
	Tally.Reset();
}

void UGloamLifeHand::CountTime(float Each)
{
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Wizard || !Wizard->IsUp() || !Fight.IsOn() || !OwnHero()) { return; }
	const auto Add = [this, Each](const TCHAR* Name)
	{
		const FName What(Name);
		float& Part = Seconds.FindOrAdd(What);
		Part += Each;
		if (Part < 1.f) { return; }
		const int32 Whole = FMath::FloorToInt32(Part);
		Part -= static_cast<float>(Whole);
		Count(What, Whole);
	};
	const FGloamLifeMoment M = Moment();
	Add(TEXT("FightSeconds"));
	if (M.Health < 0.35f) { Add(TEXT("LowSeconds")); }
	if (M.StoodStill > 0.4f) { Add(TEXT("StillSeconds")); }
	if (M.bLocks) { Add(TEXT("LockSeconds")); }
	if (M.Gauge > 0.85f) { Add(TEXT("FullSeconds")); }
	if (M.Gauge < 0.25f) { Add(TEXT("EmptySeconds")); }
}

void UGloamLifeHand::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	using namespace GloamLifeHandLocal;
	if (World != GetWorld()) { return; }
	switch (Deed.What)
	{
	case EGloamDeed::BossFell:
		Count(FName(*(FString(TEXT("Boss.")) + GloamLife::FoeName(Deed.Foe).ToString().RightChop(4))));
		break;
	case EGloamDeed::Reaction:
		Count(TEXT("Reactions"));
		if (const auto* Pair = GloamDiscoveries::FromEvent(Deed.Id))
		{
			// Daily dives use a borrowed hero. They score each pair separately.
			if (UGloamHero* Player = OwnHero())
			{
				const auto Discovery = GloamDiscoveries::Record(*Player,*Pair);
				if (Discovery.Number > 0)
				{
					const FText Line = GloamDiscoveries::Notice(*Pair,Discovery);
					if (UGloamUi* Ui = UGloamUi::Get(this))
					{
						if (Discovery.Gift.IsValid()) { Ui->Toast(Line,FLinearColor(1.f,.72f,.31f)); }
						else { Ui->Toast(Line,FLinearColor(.36f,.93f,.81f)); }
					}
#if !UE_BUILD_SHIPPING
					UE_LOG(LogGloam,Display,TEXT("DISCOVERY %d %s quality %d filings %d"),Discovery.Number,Pair->Name,Discovery.Gift.IsValid()?Discovery.Gift.Quality:0,Discovery.Filings);
#endif
				}
			}
		}
		else if (!Deed.Id.IsNone()) { Count(FName(*(FString(TEXT("React.")) + Deed.Id.ToString()))); }
		break;
	case EGloamDeed::SecretFound:  Count(TEXT("Secrets")); break;
	case EGloamDeed::ChestOpened:  Count(TEXT("Chests")); break;
	case EGloamDeed::ThingSmashed: Count(TEXT("Smashed")); break;
	case EGloamDeed::TonicDrunk:
		// A refill in the same frame can hide a drink from the inventory check.
		// Brews and tonics send this only after a successful drink.
		if (AGloamGameMode* Arena = AGloamGameMode::Get(this); Arena && Arena->bBossSeen && !Arena->bHatchOpen)
		{
			Arena->bTonicTaken = true;
		}
		Count(TEXT("Tonics"));
		break;
	case EGloamDeed::Dodge:        Count(TEXT("Dodges")); break;
	case EGloamDeed::HarmTaken:    Count(TEXT("HarmPercent"), FMath::RoundToInt32(Deed.Amount * 100.f)); break;
	case EGloamDeed::LateDodge:
		Count(TEXT("LateDodges"));
		if (HasGift(EGloamLifeGift::WalkThrough)) { WalkLeft = WalkSeconds; }
		break;
	case EGloamDeed::FinishingMove:
		Count(TEXT("Finishers"));
		if (HasGift(EGloamLifeGift::FinisherFills)) { if (AGloamWizard* Wizard = AGloamWizard::Find(this)) { Wizard->GainMana(12.f); } }
		break;
	case EGloamDeed::FloorDone:
		Count(TEXT("Floors"));
		if (bFriend) { Count(TEXT("FriendFloors")); }
		Flush();
		break;
	case EGloamDeed::HarbourEntered:
		Count(TEXT("HomeVisits"));
		FloorsAway = 0;
		Flush();
		break;
	default: break;
	}
}

UGloamLifeHand::FMet& UGloamLifeHand::Met(const AGloamCreature& Foe)
{
	if (FMet* Found = List.FindByPredicate([&Foe](const FMet& One) { return One.Whom.Get() == &Foe; })) { return *Found; }
	if (List.Num() < GloamLifeHandLocal::MostMet)
	{
		NextMet = List.AddDefaulted();
	}
	else { NextMet = (NextMet + 1) % GloamLifeHandLocal::MostMet; }
	List[NextMet] = FMet();
	List[NextMet].Whom = &Foe;
	return List[NextMet];
}

const UGloamLifeHand::FMet* UGloamLifeHand::Known(const AGloamCreature& Foe) const
{
	return List.FindByPredicate([&Foe](const FMet& One) { return One.Whom.Get() == &Foe; });
}

void UGloamLifeHand::NoteHazard(const AGloamFoe& Foe) { Met(Foe).HazardAt = Clock; }

// ---------------------------------------------------------------- The moment

FGloamLifeMoment UGloamLifeHand::Moment() const
{
	FGloamLifeMoment Out;
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Wizard) { return Out; }
	Out.Health = Wizard->HealthFraction();
	Out.Gauge = Wizard->GetMana() / FMath::Max(Wizard->GetMaxMana(), 1.f);
	Out.StoodStill = StoodStill;
	Out.SinceHurt = Fight.SinceHurt;
	Out.Fight = Fight.Length();
	Out.AwakeNear = AwakeNear;
	Out.PackThings = PackThings;
	Out.FloorsAway = FloorsAway;
	Out.bFriend = bFriend;
	Out.bDark = bDark;
	Out.bLocks = Wizard->GetLocked() != nullptr;
	return Out;
}

FGloamLifeMoment UGloamLifeHand::MomentWith(const AGloamCreature& Foe) const
{
	FGloamLifeMoment Out = Moment();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const AGloamFoe* One = Cast<AGloamFoe>(&Foe);
	if (!Wizard) { return Out; }
	Out.bFoe = true;
	Out.Distance = static_cast<float>(FVector::Dist2D(Wizard->GetActorLocation(), Foe.GetActorLocation()));
	Out.bLocked = Wizard->GetLocked() == &Foe;
	Out.bElite = One && One->IsElite();
	Out.bBoss = One && One->IsBoss();
	Out.bNamed = One && Caller.Get() == One;
	Out.bFresh = Foe.HealthFraction() > 0.999f;
	Out.bAiling = GloamLifeHandLocal::IsAiling(Foe);
	return Out;
}

// ---------------------------------------------------------------- Blows of the hero

float UGloamLifeHand::Strike(const AGloamCreature& Victim, EGloamSpell Which, FGloamHit& Hit)
{
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const UGloamSpellCaster* Caster = Wizard ? Wizard->GetCaster() : nullptr;
	if (!Caster || bBursting) { return 1.f; }
	if (FMet& One = Met(Victim); One.Blows == 0 && !One.bSlept)
	{
		const AGloamFoe* Foe = Cast<AGloamFoe>(&Victim);
		One.bSlept = Foe && !Foe->IsAwake();
		if (One.bSlept && Hit.bStatus) { GloamVowWorld::StruckSleeper(this, Caster->BlowNow()); }       // a real blow, not what burns on
	}
	const bool bBasic = Caster->IsBasic(Which);
	if (bBasic && Hit.Element == Caster->ElementOf(Which) && Fight.HasElement() && HasGift(EGloamLifeGift::BasicElement)) { Hit.Element = Fight.LastElement(); }

	// Ticks of a pool or of a fire have the number of nobody's blow; they never open a fight and never are the third element.
	if (Hit.bStatus)
	{
		const uint64 Blow = Caster->BlowNow();
		if (Blow != BlowSeen || Blow == 0)
		{
			BlowSeen = Blow;
			BlowShare = Fight.ElementShare(Works, Hit.Element);
			bBlowOpens = Fight.IsOpening();
		}
	}
	float Out = Hit.bStatus ? BlowShare : 1.f;
	if (Works.Effects.Num() == 0) { return Out; }

	FGloamLifeMoment M = MomentWith(Victim);
	M.bBlow = true;
	M.Element = Hit.Element;
	M.bOpening = Hit.bStatus && bBlowOpens;
	M.bBasic = bBasic;
	M.bSkill = Which != EGloamSpell::None && !bBasic;
	M.bSame = Fight.IsSame(Which);
	Out *= GloamLife::Share(Works, EGloamLifeWhat::Strike, M);
	return Out;
}

void UGloamLifeHand::Struck(AGloamCreature& Victim, EGloamSpell Which, const FGloamHit& Hit)
{
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	const UGloamSpellCaster* Caster = Wizard ? Wizard->GetCaster() : nullptr;
	if (!Caster || bBursting || !Hit.bStatus) { return; }
	AGloamFoe* Foe = Cast<AGloamFoe>(&Victim);
	FMet& One = Met(Victim);
	const uint64 Blow = Caster->BlowNow();
	if (One.Blows == 0 || One.Blow != Blow || Blow == 0)
	{
		++One.Blows;
		One.Blow = Blow;
		Count(TEXT("Blows"));
		if (Caster->IsBasic(Which)) { Count(TEXT("BasicBlows")); }
	}
	// Small foes have no bar: whatever breaks off their blow has staggered them. Large ones tell it themselves, see StoodOpen.
	const bool bStagger = Hit.bStagger && Foe && !UGloamGuard::IsLarge(*Foe);
	const FGloamLifeFight::FYield Yield = Fight.Landed(Works, Hit.Element, Which, bStagger, Foe && Foe->IsElite(), Victim.GetUniqueID());
	if (Yield.Heal > 0.f)
	{
		Wizard->Heal(Yield.Heal);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Glint, Wizard->GetActorLocation(), FVector::UpVector, 12, 170.f, 0.6f, 0.9f, FLinearColor(1.f, 0.42f, 0.32f)); }
	}
	if (Yield.bFifthSkill && Foe) { Shown.AddUnique(Foe); Say(FText::Format(LOCTEXT("Fifth", "{0} has seen all of it now"), Foe->GetFoeName()), GloamLifeHandLocal::Amber); }
	if (Yield.bBurst) { Burst(Victim); }
}

void UGloamLifeHand::StoodOpen(AGloamFoe& Foe)
{
	if (Fight.TakeBurst(Works)) { Burst(Foe); }
}

// Falling tower. A moment later and as a blow of no skill, so that it cannot run into the blow that set it off.
void UGloamLifeHand::Burst(const AGloamCreature& At)
{
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	UGloamSpellCaster* Caster = Wizard ? Wizard->GetCaster() : nullptr;
	if (!Caster) { return; }
	const FVector Spot(At.GetActorLocation().X, At.GetActorLocation().Y, 0.0);
	TWeakObjectPtr<UGloamLifeHand> Self = this;
	TWeakObjectPtr<UGloamSpellCaster> By = Caster;
	Caster->Later(0.12f, [Self, By, Spot]()
	{
		UGloamLifeHand* Hand = Self.Get();
		UGloamSpellCaster* From = By.Get();
		if (!Hand || !From) { return; }
		const FGloamCredit Nobody(From, EGloamSpell::None);
		const TGuardValue<bool> Inside(Hand->bBursting, true);
		if (UGloamFx* Fx = UGloamFx::Get(From))
		{
			Fx->Burst(Spot + FVector(0.0, 0.0, 45.0), GloamLifeHandLocal::BurstReach, EGloamElement::Force, 0.9f);
			Fx->Ring(Spot, GloamLifeHandLocal::BurstReach, 0.25f, EGloamElement::Force);
			Fx->Cue(EGloamCue::BlastSmall, Spot, 0.9f);
		}
		FGloamHit Hit;
		Hit.Amount = From->PowerDamage(GloamLifeHandLocal::BurstMultiple, EGloamElement::Force);
		Hit.Origin = Spot;
		Hit.PushSpeed = 160.f;
		From->StrikeCircle(Spot, GloamLifeHandLocal::BurstReach, Hit);
	});
}

void UGloamLifeHand::SkillWentOff(EGloamSpell Which)
{
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const UGloamSpellCaster* Caster = Wizard ? Wizard->GetCaster() : nullptr;
	if (!Caster || Which == EGloamSpell::None) { return; }
	const bool bBasic = Caster->IsBasic(Which);
	if (!bBasic)
	{
		Count(TEXT("SkillsUsed"));
		if (Fight.IsSame(Which)) { Count(TEXT("SameUsed")); }
		Count(GloamLifeHandLocal::Named(TEXT("Skill."), Which));
		if (!SkillsHere.Contains(Which)) { SkillsHere.Add(Which); Count(TEXT("SkillKinds")); }
	}
	Fight.SkillWentOff(Which, Caster->ElementOf(Which), bBasic);
}

bool UGloamLifeHand::IsFree(EGloamSpell Which)
{
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const UGloamSpellCaster* Caster = Wizard ? Wizard->GetCaster() : nullptr;
	if (!Caster || Caster->IsBasic(Which) || !Fight.FreeSkill(Works, Wizard->GetMana() / FMath::Max(Wizard->GetMaxMana(), 1.f))) { return false; }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(FVector(Wizard->GetActorLocation().X, Wizard->GetActorLocation().Y, 0.0), 150.f, 0.25f, Caster->ElementOf(Which)); }
	return true;
}

// ---------------------------------------------------------------- Harm to the hero

float UGloamLifeHand::HurtShare(FGloamHit& Hit, const AActor* Causer)
{
	using namespace GloamLifeHandLocal;
	const AGloamFoe* Foe = Cast<AGloamFoe>(Causer);
	if (Foe && HasGift(EGloamLifeGift::SmallCannotPush) && !Foe->IsElite() && !Foe->IsBoss() && GloamRules::Foe(Foe->GetKind()).Health < SmallHealth) { Hit.PushSpeed = 0.f; }
	if (Works.Effects.Num() == 0) { return 1.f; }
	FGloamLifeMoment M = Foe ? MomentWith(*Foe) : Moment();
	M.bBlow = true;
	M.Element = Hit.Element;
	Hit.PushSpeed *= GloamLife::Share(Works, EGloamLifeWhat::Push, M);
	return GloamLife::Share(Works, IsHazard(Hit, Causer) ? EGloamLifeWhat::HazardHero : EGloamLifeWhat::Hurt, M);
}

float UGloamLifeHand::LastWord(AGloamWizard& Hero, const FGloamHit& Hit, const AActor* Causer, float Amount)
{
	using namespace GloamLifeHandLocal;
	if (Amount <= 0.f) { return Amount; }
	const AGloamFoe* Foe = Cast<AGloamFoe>(Causer);
	HurtElement = Hit.Element;
	HurtName = Foe ? Foe->GetFoeName().ToString() : FString();
	HurtBy = 0;
	if (IsHazard(Hit, Causer)) { HurtBy |= GloamLife::ByHazard; }
	if (Foe && Foe->IsElite()) { HurtBy |= GloamLife::ByElite; }
	if (Foe && Foe->IsBoss()) { HurtBy |= GloamLife::ByBoss; }
	if (Foe && Hit.bStatus && FVector::DistSquared2D(Foe->GetActorLocation(), Hero.GetActorLocation()) > FMath::Square(ShotFrom)) { HurtBy |= GloamLife::ByShot; }

	float Left = Amount;
	if (Amount >= Hero.GetHealth() && HasGift(EGloamLifeGift::LastBreath))
	{
		UGloamHero* Own = OwnHero();
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		const int32 Descent = GloamLife::DescentOf(Mode ? Mode->GetFloorInfo().Floor : 1);
		bool bSaved = false;
		// Used is no line of the sheet, so nothing has to be worked out again in the middle of a blow.
		if (Own) { Own->Change([&bSaved, Descent](FGloamHeroSave& Data) { bSaved = GloamLife::Use(Data, EGloamLifeGift::LastBreath, Descent); return false; }); }
		if (bSaved)
		{
			Left = Hero.LeaveOneHealth(Amount);
			Hero.SafeLeft = FMath::Max(Hero.SafeLeft, 0.8f);         // one point of health is worth nothing against the second shot of a volley
			Say(LOCTEXT("LastBreath", "Not yet. You know this water"), Amber);
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Ring(FVector(Hero.GetActorLocation().X, Hero.GetActorLocation().Y, 0.0), 300.f, 0.5f, EGloamElement::Brine);
				Fx->Cue(EGloamCue::WardBreak, Hero.GetActorLocation(), 1.2f);
			}
		}
	}
	if (Hit.bStatus) { Fight.Hurt(Left, Hero.GetMaxHealth()); }
	return Left;
}

bool UGloamLifeHand::KeepsHeld() const
{
	const AGloamWizard* Wizard = HasGift(EGloamLifeGift::HeldDodge) ? AGloamWizard::Find(this) : nullptr;
	const UGloamSpellCaster* Caster = Wizard ? Wizard->GetCaster() : nullptr;
	return Caster && Caster->HeldSkill() != EGloamSpell::None;
}

bool UGloamLifeHand::SecondDodge() { return Fight.SecondDodge(Works); }

void UGloamLifeHand::Fell(UGloamHero& Hero, float XpBefore)
{
	Flush();
	Fight = FGloamLifeFight();
	WalkLeft = 0.f;
	if (OwnHero() != &Hero) { return; }
	uint32 Causes = HurtBy;
	switch (HurtElement)
	{
	case EGloamElement::Ember: Causes |= GloamLife::ByEmber; break;
	case EGloamElement::Brine: Causes |= GloamLife::ByBrine; break;
	case EGloamElement::Volt:  Causes |= GloamLife::ByVolt; break;
	default:                   Causes |= GloamLife::ByForce; break;
	}
	if (AwakeNear >= 4) { Causes |= GloamLife::ByCrowd; }
	const FString From = HurtName;
	Hero.Change([Causes, &From, XpBefore](FGloamHeroSave& Data)
	{
		GloamLife::Fell(Data, Causes, From, FMath::Max(XpBefore - Data.Xp, 0.f));
		return true;
	});
}

// ---------------------------------------------------------------- Foes that fall

void UGloamLifeHand::FoeFell(AGloamGameMode& Mode, AGloamFoe& Foe, const AActor* Causer)
{
	using namespace GloamLifeHandLocal;
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	const FMet* One = Known(Foe);
	const bool bElite = Foe.IsElite();
	// This runs inside the blow that felled it, so that blow is not in One yet.
	if (!Foe.GetSpawn().bNoRewards && Wizard)
	{
		Count(TEXT("Foes"));
		Count(GloamLife::FoeName(Foe.GetKind()));
		if (bElite)
		{
			Count(TEXT("Elites"));
			for (const EGloamTrait Trait : Foe.GetSpawn().Traits) { Count(Named(TEXT("Trait."), Trait)); }
		}
		if (!Causer || (One && Clock - One->HazardAt < 0.5)) { Count(TEXT("HazardFell")); }
		if (IsAiling(Foe)) { Count(TEXT("AilingFell")); }
		if (One && One->Blows == 0 && Causer == Wizard) { Count(TEXT("OneBlowFell")); }
		if (One && One->bSlept) { Count(TEXT("SleeperFell")); }
		const double Far = FVector::Dist2D(Wizard->GetActorLocation(), Foe.GetActorLocation());
		if (Far <= 350.0) { Count(TEXT("NearFell")); }
		if (Far > 900.0) { Count(TEXT("FarFell")); }
		if (AwakeNear >= 4) { Count(TEXT("CrowdFell")); }
		if (AwakeNear <= 1) { Count(TEXT("AloneFell")); }
	}
	if (bElite && Wizard && Wizard->IsUp() && HasGift(EGloamLifeGift::EliteFills)) { Wizard->GainMana(15.f); }
	if (Shown.Remove(&Foe) > 0) { Mode.DropLoot(Foe.GetActorLocation(), 1, 0.5f); }
}

// ---------------------------------------------------------------- Floors

EGloamEvent UGloamLifeHand::WantsEvent(int32 Floor) const
{
	const UGloamHero* Hero = OwnHero();
	if (!Hero) { return EGloamEvent::None; }
	if (GloamLife::IsVaultFloor(Hero->Data(), Floor) && GloamLife::MayUse(Hero->Data(), EGloamLifeGift::OneDoor, GloamLife::DescentOf(Floor))) { return EGloamEvent::SunkenVault; }
	return GloamLife::IsExtraTrader(Hero->Data(), Floor) ? EGloamEvent::TraderBarge : EGloamEvent::None;
}

void UGloamLifeHand::AddMarks(const AGloamGameMode& Mode, TArray<FVector>& OutAt) const
{
	const bool bOne = HasGift(EGloamLifeGift::OneSecret);
	const bool bNear = HasGift(EGloamLifeGift::SecretsNear);
	const AGloamWizard* Wizard = bOne || bNear ? AGloamWizard::Find(this) : nullptr;
	if (!Wizard || !Mode.bReady || !Mode.Builder) { return; }
	for (int32 Index = 0; Index < Mode.Builder->NumNooks(); ++Index)
	{
		if (Mode.Builder->IsVault(Index) || Mode.Builder->IsNookOpen(Index)) { continue; }
		const FVector At = Mode.Builder->NookWall(Index);
		const bool bShow = (bOne && Index == 0) || (bNear && FVector::DistSquared2D(At, Wizard->GetActorLocation()) < FMath::Square(GloamLifeHandLocal::RoomReach));
		if (bShow) { OutAt.AddUnique(At); }
	}
}

void UGloamLifeHand::NewFloor(const AGloamGameMode& Mode)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	FloorNow = Info.Floor;
	SeedNow = Info.Seed;
	List.Reset();
	NextMet = 0;
	SkillsHere.Reset();
	Shown.Reset();
	Robbed.Reset();
	Caller.Reset();
	bCalled = false;
	RoomHeard = INDEX_NONE;
	SpotDone = 0;
	Fight = FGloamLifeFight();
	WalkLeft = 0.f;
	HomeFor = 0.f;
	bDark = Info.Event == EGloamEvent::Lampfail || Info.HasOmen(EGloamOmen::LongNight) || Info.HasOmen(EGloamOmen::HungryDark);
	if (Info.Floor <= 0) { return; }
	if (Info.IsMooring()) { FloorsAway = 0; return; }
	++FloorsAway;
	Count(GloamLifeHandLocal::Named(TEXT("Floor."), Info.Biome));
	Count(GloamLifeHandLocal::Named(TEXT("Shape."), Info.Style));

	// Hall duelist: the first elite of this floor is the one that knows his name.
	const UGloamHero* Hero = OwnHero();
	if (!Hero || !GloamLife::IsCallFloor(Hero->Data(), Info.Floor) || !GloamLife::MayUse(Hero->Data(), EGloamLifeGift::CalledOut, GloamLife::DescentOf(Info.Floor))) { return; }
	for (const TWeakObjectPtr<AGloamFoe>& Each : Mode.GetFoes())
	{
		if (const AGloamFoe* Foe = Each.Get(); Foe && Foe->IsUp() && Foe->IsElite()) { Caller = Foe; return; }
	}
}

void UGloamLifeHand::CallOut(AGloamGameMode& Mode, const AGloamWizard& Wizard)
{
	const AGloamFoe* Foe = Caller.Get();
	if (bCalled || !Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsUnaware()) { return; }
	if (FVector::DistSquared2D(Foe->GetActorLocation(), Wizard.GetActorLocation()) > FMath::Square(GloamLifeHandLocal::CallReach)) { return; }
	bCalled = true;
	UGloamHero* Hero = OwnHero();
	if (!Hero) { return; }
	const int32 Descent = GloamLife::DescentOf(Mode.GetFloorInfo().Floor);
	Hero->Change([Descent](FGloamHeroSave& Data) { GloamLife::Use(Data, EGloamLifeGift::CalledOut, Descent); return false; });
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Banner(Foe->GetFoeName(), FText::Format(LOCTEXT("CallsOut", "calls you out: \"{0}. I have waited for this\""), FText::FromString(Hero->Data().HeroName))); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::BossRoar, Foe->GetActorLocation(), 1.3f); }
}

// Runaway clerk: whoever stands before a vault with his key needs no lever.
void UGloamLifeHand::OpenDoor(AGloamGameMode& Mode, const AGloamWizard& Wizard)
{
	if (!HasGift(EGloamLifeGift::OneDoor) || !Mode.Builder) { return; }
	const int32 Last = Mode.Builder->NumNooks() - 1;
	if (Last < 0 || !Mode.Builder->IsVault(Last) || Mode.Builder->IsNookOpen(Last)) { return; }
	if (FVector::DistSquared2D(Mode.Builder->NookWall(Last), Wizard.GetActorLocation()) > FMath::Square(GloamLifeHandLocal::DoorReach)) { return; }
	UGloamHero* Hero = OwnHero();
	const int32 Descent = GloamLife::DescentOf(Mode.GetFloorInfo().Floor);
	bool bOpens = false;
	if (Hero) { Hero->Change([&bOpens, Descent](FGloamHeroSave& Data) { bOpens = GloamLife::Use(Data, EGloamLifeGift::OneDoor, Descent); return false; }); }
	if (!bOpens) { return; }
	Mode.OpenVault();
	Say(LOCTEXT("ClerkKey", "The old key still turns. Nobody has told the lock"), GloamLifeHandLocal::Amber);
}

// Quiet ear: at the end of a passage, how many wait in the room behind.
void UGloamLifeHand::Listen(const AGloamGameMode& Mode, const AGloamWizard& Wizard)
{
	if (!HasGift(EGloamLifeGift::HearRoom) || StoodStill < GloamLifeHandLocal::ListenSeconds) { return; }
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FIntPoint Cell = Info.WorldToCell(Wizard.GetActorLocation());
	int32 Mine = INDEX_NONE;
	int32 Next = INDEX_NONE;
	for (int32 Index = 0; Index < Mode.Layout.Rooms.Num(); ++Index)
	{
		const TArray<FIntPoint>& Cells = Mode.Layout.Rooms[Index].Cells;
		if (Cells.Contains(Cell)) { Mine = Index; }
		else if (Next == INDEX_NONE && Cells.ContainsByPredicate([&Cell](const FIntPoint& One) { return FMath::Abs(One.X - Cell.X) + FMath::Abs(One.Y - Cell.Y) <= 2; })) { Next = Index; }
	}
	// From the middle of a room nothing is heard but the room itself. Once for each door is enough.
	if (Next == INDEX_NONE || Next == Mine || Next == RoomHeard) { return; }
	RoomHeard = Next;
	int32 Many = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Each : Mode.GetFoes())
	{
		const AGloamFoe* Foe = Each.Get();
		if (Foe && Foe->IsUp() && Mode.Layout.Rooms[Next].Cells.Contains(Info.WorldToCell(Foe->GetActorLocation()))) { ++Many; }
	}
	Say(Many == 0 ? LOCTEXT("HearNone", "You listen. Nothing in there but water")
		: FText::Format(LOCTEXT("HearSome", "You listen. {0} {0}|plural(one=waits,other=wait) in there"), Many), GloamLifeHandLocal::Pale);
}

// Small tools: a trap that he stands beside for a moment goes out of order.
void UGloamLifeHand::Tinker(AGloamGameMode& Mode, const AGloamWizard& Wizard)
{
	if (!HasGift(EGloamLifeGift::StopTraps) || !Mode.Hazards || StoodStill < GloamLifeHandLocal::TrapSeconds) { return; }
	const FIntPoint Cell = Mode.GetFloorInfo().WorldToCell(Wizard.GetActorLocation());
	const int32 Spot = Mode.GetFloorInfo().ToIndex(Cell) + 1;
	if (Spot == SpotDone) { return; }
	SpotDone = Spot;
	if (!Mode.Hazards->StopNear(Wizard.GetActorLocation(), static_cast<float>(GloamLifeHandLocal::TrapReach))) { return; }
	Say(LOCTEXT("TrapStopped", "A turn of the small screw, and it is only a thing"), GloamLifeHandLocal::Pale);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::MachineFold, Wizard.GetActorLocation()); }
}

// Light fingers: a dodge through an elite, once for each of them.
void UGloamLifeHand::Steal(AGloamGameMode& Mode, const AGloamWizard& Wizard)
{
	if (!Wizard.bDodging || !HasGift(EGloamLifeGift::Thief) || !OwnHero()) { return; }
	const double Mine = Wizard.GetSimpleCollisionRadius();
	for (const TWeakObjectPtr<AGloamFoe>& Each : Mode.GetFoes())
	{
		const AGloamFoe* Foe = Each.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsElite() || Foe->IsBuried() || Foe->GetSpawn().bNoRewards || Robbed.Contains(Foe)) { continue; }
		if (FVector::DistSquared2D(Foe->GetActorLocation(), Wizard.GetActorLocation()) > FMath::Square(Mine + Foe->GetSimpleCollisionRadius() * 0.8)) { continue; }
		Robbed.Add(Foe);
		Mode.DropLoot(Wizard.GetActorLocation(), 1, 0.f);
		Say(FText::Format(LOCTEXT("Stolen", "{0} will miss that"), Foe->GetFoeName()), GloamLifeHandLocal::Amber);
	}
}

// ---------------------------------------------------------------- Each frame

void UGloamLifeHand::Look(float Each)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	AwakeNear = 0;
	Wake = 1.f;
	if (!Mode || !Wizard) { return; }
	const FVector Here = Wizard->GetActorLocation();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp()) { continue; }
		const bool bAwake = Foe->IsAwake() && !Foe->IsUnaware();
		if (bAwake && FVector::DistSquared2D(Foe->GetActorLocation(), Here) < FMath::Square(GloamLifeHandLocal::NearReach)) { ++AwakeNear; }
	}
	const AGloamCompanion* Friend = AGloamCompanion::With(this);
	bFriend = Friend && Friend->IsUp();
	Wake = GloamLifeHandLocal::ShareNow(this, EGloamLifeWhat::Wake);
	CountTime(Each);
	if (!Mode->bReady || Mode->bHeroDown || !Wizard->IsUp()) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (Info.IsMooring()) { AtHome(*Mode); return; }
	CallOut(*Mode, *Wizard);
	OpenDoor(*Mode, *Wizard);
	if (AwakeNear == 0) { Listen(*Mode, *Wizard); }
	Tinker(*Mode, *Wizard);
}

// A hero who has just begun is asked where he comes from, as soon as he stands on the raft and nobody speaks to him. All the others find
// the question on their page, and nothing opens by itself.
void UGloamLifeHand::AtHome(AGloamGameMode& Mode)
{
	const UGloamHero* Hero = OwnHero();
	UGloamUi* Ui = UGloamUi::Get(this);
	const bool bIdle = Hero && Ui && !Ui->IsPlayBlocked();
	HomeFor = bIdle ? HomeFor + GloamLifeHandLocal::LookEvery : 0.f;
	if (!bIdle || bCardsShown || HomeFor < GloamLifeHandLocal::HomeSeconds) { return; }
	bCardsShown = true;
	// Who came here from below for the first time has enough to look at: the cards wait for the second visit.
	const bool bNewHere = Hero->Data().MooringVisits <= 1 && Hero->Data().DeepestFloor > 1;
	if (bNewHere) { return; }
	if (GloamLife::MayChooseOrigin(Hero->Data()) && (Hero->Data().DeepestFloor <= 1 || Hero->Data().MooringVisits == 2)) { Ui->OpenScreen(EGloamScreen::LifeCards); return; }
	const TArray<GloamLife::FMatter> Open = GloamLife::Matters(Hero->Data(), 1);
	if (GloamLife::MayChooseOrigin(Hero->Data()) || GloamLife::HabitDue(Hero->Data()) > 0 || GloamLife::MemoryDue(Hero->Data()) > 0)
	{
		Say(FText::Format(LOCTEXT("AtHome", "{0}. It stands on the page of your life"), Open.Num() > 0 ? Open[0].Line : FText()), GloamLifeHandLocal::Amber);
	}
}

void UGloamLifeHand::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Clock += DeltaTime;
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (Hero != Bound.Get()) { Bind(Hero); }
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Hero || !Mode || !Wizard) { return; }

	if (Mode->bReady && (Mode->GetFloorInfo().Floor != FloorNow || Mode->GetFloorInfo().Seed != SeedNow)) { NewFloor(*Mode); }
	if (Hero->Data().Level != LevelNow)
	{
		LevelNow = Hero->Data().Level;
		Flush();
		if (UGloamHero* Own = OwnHero()) { Own->Change([](FGloamHeroSave& Data) { GloamLife::NoteLevel(Data); return false; }); }
	}
	StoodStill = Wizard->GetVelocity().SizeSquared2D() < 25.0 && !Wizard->IsRushing() ? StoodStill + DeltaTime : 0.f;
	if (StoodStill <= 0.f) { SpotDone = 0; }

	LookRest -= DeltaTime;
	if (LookRest <= 0.f)
	{
		Look(GloamLifeHandLocal::LookEvery);
		LookRest = FMath::Max(LookRest + GloamLifeHandLocal::LookEvery, 0.f);
	}
	Fight.Step(DeltaTime, AwakeNear > 0);
	if (Fight.IsOn() != bWasOn)
	{
		bWasOn = Fight.IsOn();
		if (bWasOn) { Count(TEXT("Fights")); }
	}
	if (!Mode->bReady) { return; }
	Steal(*Mode, *Wizard);
	// Like smoke. The hero's own tick makes him solid again when this is over and nobody stands in the same place.
	if (WalkLeft > 0.f)
	{
		WalkLeft -= DeltaTime;
		if (!Wizard->bDodging && Wizard->IsUp())
		{
			if (!Wizard->bGhost) { Wizard->SetGhost(true); }
			Wizard->GhostLeft = FMath::Max(Wizard->GhostLeft, WalkLeft + 0.3f);
		}
	}
}

FString UGloamLifeHand::Describe() const
{
	const FGloamLifeMoment M = Moment();
	return FString::Printf(TEXT("%d effects, gifts %llx. Fight %s %.1f s, %d awake near, still for %.1f s, hurt %.1f s ago, wake x%.2f, floor %d since home, %d names not yet written"),
		Works.Effects.Num(), static_cast<unsigned long long>(Works.Gifts), Fight.IsOn() ? TEXT("on") : TEXT("off"), M.Fight, AwakeNear, StoodStill, Fight.SinceHurt, Wake, FloorsAway, Tally.Num());
}

#undef LOCTEXT_NAMESPACE
