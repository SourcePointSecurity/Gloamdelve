#include "Foes/GloamHunters.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamDuty.h"
#include "Foes/GloamTownFolk.h"
#include "Rules/GloamStanding.h"
#include "World/GloamPowers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#if __has_include("World/GloamFloorExtras.h")
#include "World/GloamFloorExtras.h"
#endif

#define LOCTEXT_NAMESPACE "GloamHunters"

namespace GloamHuntersLocal
{
	using namespace GloamPowerRules;

	constexpr float Beat = 0.2f;
	constexpr float TellsAfter = 6.f;           // the name of the floor has gone by then
	constexpr float ComesAfter = 12.f;
	constexpr float HornSeconds = 3.f;
	constexpr float WayInLeast = 1250.f;        // from the hero: he has two seconds to see them come
	constexpr float WayInMost = 2700.f;
	constexpr float MatesHealth = 1.15f;
	constexpr float HelpHealth = 1.6f;
	constexpr float HelpDamage = 1.8f;          // foes are made to last against each other; a friend must be felt
	constexpr float HelpSees = 1500.f;
	constexpr float HelpNear = 380.f;
	constexpr float DangerNear = 1300.f;

	// In the order of GloamPowerRules::EAnswer.
	constexpr EGloamTrait Traits[] = {
		EGloamTrait::Mirrored, EGloamTrait::Shrouded, EGloamTrait::Overwound, EGloamTrait::Resounding, EGloamTrait::Volatile, EGloamTrait::Snaring,
		EGloamTrait::Twinned, EGloamTrait::Plated, EGloamTrait::Magnetic, EGloamTrait::Tidebound, EGloamTrait::Siphoning, EGloamTrait::Homebound };
	static_assert(UE_ARRAY_COUNT(Traits) == static_cast<int32>(EAnswer::Count), "A trait for each answer");

	constexpr int32 NamesEach = 6;
	FText HunterName(EPower Power, int32 Which)
	{
		static const FText Office[] = {
			LOCTEXT("O0", "Collector Harrow Dunt"), LOCTEXT("O1", "Clerk-at-Arms Ottiline"), LOCTEXT("O2", "The Second Signature"),
			LOCTEXT("O3", "Registrar Pell"), LOCTEXT("O4", "Auditor Brask"), LOCTEXT("O5", "The Closing Bell") };
		static const FText Choir[] = {
			LOCTEXT("C0", "Low Voice Amabel"), LOCTEXT("C1", "Brother Undertow"), LOCTEXT("C2", "The Held Note"),
			LOCTEXT("C3", "Sister of the Ninth Step"), LOCTEXT("C4", "Old Descant"), LOCTEXT("C5", "The Drowned Alto") };
		static const FText Hands[] = {
			LOCTEXT("H0", "Quick Marrable"), LOCTEXT("H1", "Nettle Oakes"), LOCTEXT("H2", "Three-Knot Sal"),
			LOCTEXT("H3", "The Man Without Change"), LOCTEXT("H4", "Dunnage"), LOCTEXT("H5", "Widow Tarpaulin") };
		static_assert(UE_ARRAY_COUNT(Office) == NamesEach && UE_ARRAY_COUNT(Choir) == NamesEach && UE_ARRAY_COUNT(Hands) == NamesEach, "Six names for each power");
		const int32 i = FMath::Abs(Which) % NamesEach;
		return Power == EPower::Office ? Office[i] : Power == EPower::Choir ? Choir[i] : Hands[i];
	}

	FText Warning(EPower Power, const FText& Name)
	{
		switch (Power)
		{
		case EPower::Office: return FText::Format(LOCTEXT("WarnOffice", "Your account is past due. {0} will be on the next floor to settle it, and will not be alone."), Name);
		case EPower::Choir:  return FText::Format(LOCTEXT("WarnChoir", "We have sung your name downward. {0} heard it, one floor below, and two more with it."), Name);
		default:             return FText::Format(LOCTEXT("WarnHands", "Nothing personal. {0} has been paid, and waits one floor down with two friends."), Name);
		}
	}

	FText Greeting(EPower Power)
	{
		switch (Power)
		{
		case EPower::Office: return LOCTEXT("HelpOffice", "You are in good standing. Step behind us, please.");
		case EPower::Choir:  return LOCTEXT("HelpChoir", "We heard you falter. Breathe. We hold the line.");
		default:             return LOCTEXT("HelpHands", "Thought that was you. Mind your purse, we have got this.");
		}
	}

	FName WordOf(EGloamFoeKind Kind) { return FName(StaticEnum<EGloamFoeKind>()->GetNameStringByValue(static_cast<int64>(Kind))); }

	// A name that a later version wrote, or an older one no longer knows, gives false.
	template <typename TEnum>
	bool FromWord(FName Word, TEnum& Out)
	{
		const int64 Value = Word.IsNone() ? INDEX_NONE : StaticEnum<TEnum>()->GetValueByNameString(Word.ToString());
		if (Value < 0 || Value >= static_cast<int64>(TEnum::Count)) { return false; }
		Out = static_cast<TEnum>(Value);
		return true;
	}

	// Dearer than the other questions, so it is asked last.
	bool InSight(const AGloamWizard& Wizard, const FVector& At)
	{
		const FVector Eyes(Wizard.GetActorLocation().X, Wizard.GetActorLocation().Y, 75.0);
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamHunterDoor), false);
		FHitResult Block;
		return !Wizard.GetWorld()->LineTraceSingleByObjectType(Block, Eyes, FVector(At.X, At.Y, 75.0), FCollisionObjectQueryParams(ECC_WorldStatic), Params);
	}

	// A Tin Warden walks his round until he has seen somebody. Whoever is sent after the hero has.
	void Sharpen(AGloamFoe& Foe)
	{
		if (AGloamTinWarden* Tin = Cast<AGloamTinWarden>(&Foe)) { Tin->Alarm(); }
	}

	uint32 SeedOf(const FGloamHeroSave& Hero, int32 Floor) { return HashCombine(static_cast<uint32>(Hero.HeroSeed), static_cast<uint32>(Floor) * 0x9E3779B9u); }
}

UGloamHunters* UGloamHunters::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamHunters>() : nullptr;
}

TStatId UGloamHunters::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamHunters, STATGROUP_Tickables); }

bool UGloamHunters::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

// The bodies go with the floor: the game mode takes away every actor of the game.
void UGloamHunters::LeaveFloor(const UObject* WorldContext)
{
	UGloamHunters* Me = Get(WorldContext);
	if (!Me) { return; }
	Me->Leader.Reset();
	Me->Helpers.Reset();
	Me->From = Me->HelpFrom = EPower::Count;
	Me->bPlanned = Me->bTell = Me->bHere = false;
	Me->Clock = Me->HelpLeft = Me->Owed = 0.f;
	Me->Horn = -1.f;
}

void UGloamHunters::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || !Mode->IsFloorReady() || Mode->IsAtMooring() || !UGloamPowers::IsOn()) { return; }
	Clock += DeltaTime;
	Owed += DeltaTime;
	if (Owed < GloamHuntersLocal::Beat) { return; }
	const float Step = FMath::Min(Owed, 0.5f);
	Owed = 0.f;
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Hero || !Wizard) { return; }
#if __has_include("World/GloamFloorExtras.h")
	if (FGloamExtrasHand::IsInside(this)) { return; }           // a side delve is somebody else's story
#endif
	if (!bPlanned)
	{
		bPlanned = true;
		Plan(*Hero, Mode->GetFloorInfo().Floor);
	}
	if (bTell || bHere) { TickHunt(*Mode, *Hero, *Wizard, Step); }
	TickHelp(*Mode, *Hero, *Wizard, Step);
}

// ---------------------------------------------------------------- Hunters

void UGloamHunters::Plan(UGloamHero& Hero, int32 Floor)
{
	using namespace GloamHuntersLocal;
	const int32 Descent = DescentOf(Floor);
	Hero.Change([this, Floor, Descent](FGloamHeroSave& Data)
	{
		FGloamHuntSave& Hunt = Data.Powers.Hunt;
		if (!Hunt.Power.IsNone() && Hunt.Floor < Floor)
		{
			Hunt = FGloamHuntSave();                            // he got past them
		}
		if (!Hunt.Power.IsNone())
		{
			bHere = Hunt.Floor == Floor && !Hunt.bCame;
			bTell = Hunt.Floor == Floor + 1;                    // said again when this floor is loaded again
			From = GloamStanding::FromId(Hunt.Power);
			return false;
		}
		const EPower Power = GloamStanding::Worst(Data);
		const int32 On = HuntFloor(static_cast<uint32>(Data.HeroSeed), Floor);
		if (Power >= EPower::Count || On <= 0 || GloamStanding::Mood(Data, Power) != EMood::Hunted || UGloamPowers::HasPapers(Data, Power) || Data.Powers.HuntedIn == Descent) { return false; }
		if (!GloamStanding::TakeRoad(Data, TEXT("Hunter"), Descent)) { return false; }
		const uint32 Seed = SeedOf(Data, On);
		const FHunters Who = HuntersOf(Power, On, Seed);
		const FAnswers Against = AnswersTo(GloamStanding::MostUsed(Data), Seed);
		Hunt.Power = GloamStanding::Id(Power);
		Hunt.Floor = On;
		Hunt.Leader = WordOf(GloamStanding::KindOf(Who.Leader));
		Hunt.With = WordOf(GloamStanding::KindOf(Who.With));
		for (const EAnswer Answer : { Against.First, Against.Second })
		{
			Hunt.Traits.Add(FName(StaticEnum<EGloamTrait>()->GetNameStringByValue(static_cast<int64>(Traits[static_cast<int32>(Answer)]))));
		}
		FDice Dice(Seed, 0x4E616D65u);
		Hunt.Name = Dice.Below(NamesEach);
		Hunt.bCame = false;
		Data.Powers.HuntedIn = Descent;
		From = Power;
		bTell = true;
		return true;
	});
}

void UGloamHunters::TickHunt(AGloamGameMode& Mode, UGloamHero& Hero, const AGloamWizard& Wizard, float DeltaTime)
{
	using namespace GloamHuntersLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FGloamHuntSave& Hunt = Hero.Data().Powers.Hunt;
	if (From >= EPower::Count)
	{
		bTell = bHere = false;                                  // of a power that nobody knows here
		return;
	}
	if (bTell && Clock > TellsAfter && Mode.CountAwakeNear(Wizard.GetActorLocation(), 1500.f) == 0)
	{
		bTell = false;
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Caption(GloamStanding::Title(From), Warning(From, HunterName(From, Hunt.Name))); }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::OmenToll, Wizard.GetActorLocation(), 0.8f); }
	}
	if (!bHere || !Wizard.IsUp()) { return; }
	if (Horn < 0.f)
	{
		const FVector Began = Info.CellToWorld(Info.Start);
		if (Clock < ComesAfter || FVector::DistSquared2D(Wizard.GetActorLocation(), Began) < FMath::Square(static_cast<double>(HunterNever))) { return; }
		if (Mode.CountAwakeNear(Wizard.GetActorLocation(), 900.f) > 4) { return; }      // he has enough to do
		Horn = HornSeconds;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::BossRoar, Wizard.GetActorLocation(), 1.6f); }
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(FText::Format(LOCTEXT("Near", "{0} has found you"), HunterName(From, Hunt.Name)), GloamStanding::Colour(From)); }
		return;
	}
	Horn -= DeltaTime;
	if (Horn > 0.f) { return; }
	if (Come(Mode, Hero, Wizard)) { bHere = false; }
	else { Horn = 1.f; }                                        // no way in just now: once more in a second, without a second horn
}

// Somewhere on the floor that he does not see, and not near his arrival.
bool UGloamHunters::FindWayIn(const AGloamGameMode& Mode, const AGloamWizard& Wizard, FVector& Out) const
{
	using namespace GloamHuntersLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FVector Here = Wizard.GetActorLocation();
	const FVector Began = Info.CellToWorld(Info.Start);
	const FIntPoint Mine = Info.WorldToCell(Here);
	const int32 Reach = FMath::CeilToInt32(WayInMost / GloamConst::CellSize);
	double Best = -1.0;
	for (int32 Y = -Reach; Y <= Reach; ++Y)
	{
		for (int32 X = -Reach; X <= Reach; ++X)
		{
			const FIntPoint Cell = Mine + FIntPoint(X, Y);
			if (!Info.IsOpen(Cell)) { continue; }
			const FVector At = Info.CellToWorld(Cell);
			const double Far = FVector::Dist2D(At, Here);
			if (Far < WayInLeast || Far > WayInMost || FVector::DistSquared2D(At, Began) < FMath::Square(static_cast<double>(HunterNever)) || !Mode.IsWalkable(At)) { continue; }
			if (Mode.FlowToHero(At).IsNearlyZero()) { continue; }              // no way from there to him
			// As near as may be, with a little chance: no two come through the same door.
			const double Score = WayInMost - Far + FMath::FRandRange(0.0, 500.0);
			if (Score > Best && !InSight(Wizard, At))
			{
				Best = Score;
				Out = At;
			}
		}
	}
	return Best >= 0.0;
}

bool UGloamHunters::Come(AGloamGameMode& Mode, UGloamHero& Hero, const AGloamWizard& Wizard)
{
	using namespace GloamHuntersLocal;
	const FGloamHuntSave Hunt = Hero.Data().Powers.Hunt;        // a copy: it is changed below
	FVector Door;
	if (!FindWayIn(Mode, Wizard, Door)) { return false; }
	EGloamFoeKind First;
	EGloamFoeKind With;
	if (!FromWord(Hunt.Leader, First) || GloamStanding::OfKind(First) != From) { First = GloamStanding::KindOf(HuntersOf(From, Hunt.Floor, SeedOf(Hero.Data(), Hunt.Floor)).Leader); }
	if (!FromWord(Hunt.With, With) || GloamStanding::OfKind(With) != From) { With = GloamStanding::KindOf(HuntersOf(From, Hunt.Floor, SeedOf(Hero.Data(), Hunt.Floor)).With); }

	FGloamFoeSpawn Spawn;
	Spawn.Kind = First;
	Spawn.Floor = Mode.GetFloorInfo().Floor;
	Spawn.Location = Door;
	Spawn.bAwake = true;
	for (const FName Word : Hunt.Traits)
	{
		EGloamTrait Trait;
		if (FromWord(Word, Trait)) { Spawn.Traits.AddUnique(Trait); }
	}
	if (Spawn.Traits.Num() == 0) { Spawn.Traits.Add(EGloamTrait::Overwound); }
	AGloamFoe* Boss = Mode.SpawnFoe(Spawn);
	if (!Boss) { return false; }
	Boss->FoeName = HunterName(From, Hunt.Name);
	Boss->Duty = EGloamDuty::Hunter;
	Sharpen(*Boss);
	Boss->OnFallen.AddUObject(this, &UGloamHunters::HandleHunterFallen);
	Leader = Boss;
	Spawn.Kind = With;
	Spawn.Traits.Reset();
	Spawn.HealthScale = MatesHealth;
	for (const double Side : { -130.0, 130.0 })
	{
		Spawn.Location = Mode.ClampToFloor(Door, Door + FVector(Side, Side * 0.5, 0.0));
		if (AGloamFoe* Mate = Mode.SpawnFoe(Spawn)) 
		{
			Mate->Duty = EGloamDuty::Hunter;
			Sharpen(*Mate);
		}
	}
	Hero.Change([](FGloamHeroSave& Data)
	{
		Data.Powers.Hunt.bCame = true;
		return true;
	});
	return true;
}

void UGloamHunters::HandleHunterFallen(AGloamCreature* Who, AActor* Causer)
{
	Leader.Reset();
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(FText::Format(LOCTEXT("HunterDown", "{0} will not follow you again"), Cast<AGloamFoe>(Who)->GetFoeName()), From < EPower::Count ? GloamStanding::Colour(From) : FLinearColor::White); }
}

// ---------------------------------------------------------------- Helpers

void UGloamHunters::Enlist(AGloamGameMode& Mode, AGloamFoe& Foe)
{
	// From here on it is one of ours: nobody's prize, nobody's target on our side, and not counted among the foes.
	Foe.OnFallen.RemoveAll(&Mode);
	Mode.Foes.Remove(&Foe);
	Foe.DropToken();
	Foe.Team = EGloamTeam::Hero;
	Foe.Duty = EGloamDuty::Helper;
	Foe.LureLeft = 0.f;
	Foe.Rouse(true);
	Foe.ShowGlow(GloamStanding::Colour(HelpFrom), 0.25f);
	FHelper& One = Helpers.AddDefaulted_GetRef();
	One.Who = &Foe;
	One.Look = 0.05f * Helpers.Num();
}

void UGloamHunters::Adopt(const AGloamFoe& By, AGloamFoe& New)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && By.Duty == EGloamDuty::Helper && HelpLeft > 0.f) { Enlist(*Mode, New); }
}

bool UGloamHunters::SendHelp(AGloamGameMode& Mode, const AGloamWizard& Wizard, EPower Power)
{
	using namespace GloamHuntersLocal;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || Helpers.Num() > 0) { return false; }
	const int32 Floor = Mode.GetFloorInfo().Floor;
	const FPatrol Row = PatrolOf(Power, Floor, SeedOf(Hero->Data(), Floor));
	HelpFrom = Power;
	const FVector Here(Wizard.GetActorLocation().X, Wizard.GetActorLocation().Y, 0.0);
	const FVector Ahead = Wizard.GetAim().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	int32 Came = 0;
	for (int32 i = 0; i < static_cast<int32>(UE_ARRAY_COUNT(Row.Who)); ++i)
	{
		FGloamFoeSpawn Spawn;
		Spawn.Kind = GloamStanding::KindOf(Row.Who[i]);
		Spawn.Floor = Floor;
		Spawn.HealthScale = HelpHealth;
		Spawn.DamageScale = HelpDamage;
		Spawn.bNoRewards = true;
		Spawn.Location = Mode.ClampToFloor(Here, Here + Ahead.RotateAngleAxis(-70.0 + 70.0 * i, FVector::UpVector) * 260.0);
		AGloamFoe* Foe = Mode.SpawnFoe(Spawn);
		if (!Foe) { continue; }
		++Came;
		Enlist(Mode, *Foe);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Steam, Foe->GetActorLocation(), FVector::UpVector, 14, 240.f, 0.8f, 1.6f, GloamStanding::Colour(Power)); }
	}
	if (Came == 0) { return false; }
	HelpLeft = HelpStays;
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::ContractDone, Here, 0.9f); }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Caption(GloamStanding::Title(Power), Greeting(Power), true); }
	return true;
}

void UGloamHunters::DismissAll()
{
	UGloamFx* Fx = UGloamFx::Get(this);
	for (const FHelper& One : Helpers)
	{
		AGloamFoe* Foe = One.Who.Get();
		if (!Foe || !Foe->IsUp()) { continue; }
		if (Fx) { Fx->Motes(EGloamMote::Steam, Foe->GetActorLocation(), FVector::UpVector, 18, 200.f, 1.f, 1.8f, FLinearColor(0.8f, 0.86f, 0.9f)); }
		Foe->Destroy();
	}
	Helpers.Reset();
	HelpLeft = 0.f;
}

void UGloamHunters::TickHelp(AGloamGameMode& Mode, UGloamHero& Hero, const AGloamWizard& Wizard, float DeltaTime)
{
	using namespace GloamHuntersLocal;
	const FVector Here = Wizard.GetActorLocation();
	if (Helpers.Num() == 0)
	{
		const int32 Descent = DescentOf(Mode.GetFloorInfo().Floor);
		if (!Wizard.IsUp() || Wizard.HealthFraction() >= HelpUnder || Hero.Data().Powers.HelpedIn == Descent) { return; }
		const EPower Power = GloamStanding::Best(Hero.Data());
		if (Power >= EPower::Count || GloamStanding::Mood(Hero.Data(), Power) != EMood::Trusted || Mode.CountAwakeNear(Here, DangerNear) == 0) { return; }
		if (SendHelp(Mode, Wizard, Power))
		{
			Hero.Change([Descent](FGloamHeroSave& Data)
			{
				Data.Powers.HelpedIn = Descent;
				return true;
			});
		}
		return;
	}

	HelpLeft -= DeltaTime;
	Helpers.RemoveAll([](const FHelper& One) { return !One.Who.IsValid() || !One.Who->IsUp(); });
	if (HelpLeft <= 0.f)
	{
		DismissAll();
		return;
	}
	for (FHelper& One : Helpers)
	{
		AGloamFoe* Foe = One.Who.Get();
		One.Look -= DeltaTime;
		const AGloamFoe* Now = Foe->Opponent.Get();
		if (One.Look > 0.f && Now && Now->IsUp()) { continue; }
		One.Look = AimEvery;
		TArray<FSpot, TInlineAllocator<48>> Spots;
		TArray<AGloamFoe*, TInlineAllocator<48>> Whom;
		int32 Old = INDEX_NONE;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes())
		{
			AGloamFoe* Other = Entry.Get();
			// Whoever has not noticed the hero, or is at peace with him, is left alone.
			if (!Other || !Other->IsUp() || !Other->IsAwake() || Other->IsBuried() || Other->IsUnaware() || Other->IsEntering()) { continue; }
			const FVector At = Other->GetActorLocation();
			if (FVector::DistSquared2D(At, Here) > FMath::Square(HelpSees)) { continue; }
			int32 On = 0;
			for (const FHelper& Friend : Helpers) { On += &Friend != &One && Friend.Who.IsValid() && Friend.Who->Opponent.Get() == Other ? 1 : 0; }
			if (Now == Other) { Old = Spots.Num(); }
			Spots.Add({ static_cast<float>(At.X), static_cast<float>(At.Y), true, On });
			Whom.Add(Other);
		}
		const FVector Me = Foe->GetActorLocation();
		const int32 Best = PickAim(static_cast<float>(Me.X), static_cast<float>(Me.Y), Spots.GetData(), Spots.Num(), Old);
		Foe->Opponent = Best >= 0 ? Whom[Best] : nullptr;
	}
}

// ---------------------------------------------------------------- For tests and the console

bool UGloamHunters::ForceHunt(EPower Power)
{
	using namespace GloamHuntersLocal;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Mode || !Hero || !Wizard || Power >= EPower::Count || !Mode->IsFloorReady() || Mode->IsAtMooring()) { return false; }
	const int32 Floor = Mode->GetFloorInfo().Floor;
	const FGloamHuntSave Kept = Hero->Data().Powers.Hunt;
	FGloamHuntSave Trial;
	Trial.Power = GloamStanding::Id(Power);
	Trial.Floor = Floor;
	const FHunters Who = HuntersOf(Power, FMath::Max(Floor, WarFrom), FMath::Rand());
	Trial.Leader = WordOf(GloamStanding::KindOf(Who.Leader));
	Trial.With = WordOf(GloamStanding::KindOf(Who.With));
	const FAnswers Against = AnswersTo(GloamStanding::MostUsed(Hero->Data()), FMath::Rand());
	for (const EAnswer Answer : { Against.First, Against.Second }) { Trial.Traits.Add(FName(StaticEnum<EGloamTrait>()->GetNameStringByValue(static_cast<int64>(Traits[static_cast<int32>(Answer)])))); }
	Trial.Name = FMath::RandHelper(NamesEach);
	Hero->Change([&Trial](FGloamHeroSave& Data) { Data.Powers.Hunt = Trial; return true; });
	From = Power;
	const bool bCame = Come(*Mode, *Hero, *Wizard);
	Hero->Change([&Kept](FGloamHeroSave& Data) { Data.Powers.Hunt = Kept; return true; });       // a trial costs the hero nothing
	return bCame;
}

bool UGloamHunters::ForceHelp(EPower Power)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	return Mode && Wizard && Power < EPower::Count && Mode->IsFloorReady() && !Mode->IsAtMooring() && SendHelp(*Mode, *Wizard, Power);
}

FString UGloamHunters::Report() const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return FString(); }
	const FGloamPowersSave& Powers = Hero->Data().Powers;
	return FString::Printf(TEXT("hunt: %s on floor %d by %s with %s%s, horn %.1f; hunted in descent %d; helped in descent %d; %d helpers for %.0f s"),
		*Powers.Hunt.Power.ToString(), Powers.Hunt.Floor, *Powers.Hunt.Leader.ToString(), *Powers.Hunt.With.ToString(), Powers.Hunt.bCame ? TEXT(" (came)") : TEXT(""),
		Horn, Powers.HuntedIn, Powers.HelpedIn, Helpers.Num(), HelpLeft);
}

#undef LOCTEXT_NAMESPACE
