#include "World/GloamBookWatch.h"
#include "Rules/GloamReach.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHazards.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamSetPieces.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "GloamKit.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamHarbour.h"
#include "Ui/GloamTalkWait.h"
#include "World/GloamDailyDive.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "GloamBookWatch"

namespace GloamBookWatchLocal
{
	constexpr float LookEvery = 0.1f;
	constexpr float SeeEvery = 0.5f;
	constexpr float StateEvery = 2.f;               // roads, friends, ranks, depth
	constexpr float FlushEvery = 1.f;
	constexpr float LineEvery = 1.6f;               // several pages at once are told one after the other
	constexpr int32 MostLines = 6;
	constexpr double MeetReach = 1300.0;            // about what the camera shows
	constexpr double SeeReach = 700.0;
	constexpr float FightQuiet = 1.5f;
	constexpr int32 RealFight = 6;                  // fewer felled than this is no fight a goal would ask about
	constexpr double FarEnough = 300.0;
	constexpr double SamePlace = 150.0;
	constexpr double StarMiddle = 170.0;            // where a star is brightest
	constexpr float LongFlow = 60.f;
	constexpr double LastLightLong = 4.0;           // seconds between two that the same Last Light may have felled
	constexpr double OneWind = 0.4;                 // a winding that runs on calls more than once
	constexpr int32 TouchesKept = 16;

	const FName DryFrom(TEXT("Book.DryFrom"));      // in the hero's goals: the stretch whose first floor was entered, until a tonic

	const FLinearColor PageColour(0.62f, 0.86f, 0.80f);
	const FLinearColor GoalColour(1.f, 0.74f, 0.34f);

	const FGloamHarbourSave* Book(const UObject* WorldContext)
	{
		const UGloamHarbour* Harbour = UGloamHarbour::Get(WorldContext);
		return Harbour ? &Harbour->Data() : nullptr;
	}

	bool IsMachineWork(EGloamSpell Skill)
	{
		return Skill == EGloamSpell::SpitterTurret || Skill == EGloamSpell::ClockworkMice || Skill == EGloamSpell::CoilPost
			|| Skill == EGloamSpell::WalkingEngine || Skill == EGloamSpell::GreatOrrery;
	}

	int32 StretchOf(int32 Floor) { return (FMath::Max(Floor, 1) - 1) / GloamConst::BossEvery + 1; }
}

// ---------------------------------------------------------------- What other parts ask

float GloamBook::DamageTo(const UObject* WorldContext, EGloamFoeKind Kind)
{
	const FGloamHarbourSave* Harbour = GloamBookWatchLocal::Book(WorldContext);
	return Harbour ? GloamFieldBook::DamageTo(*Harbour, Kind) : 1.f;
}

float GloamBook::WarnsLonger(const UObject* WorldContext, EGloamFoeKind Kind)
{
	const FGloamHarbourSave* Harbour = GloamBookWatchLocal::Book(WorldContext);
	return Harbour ? GloamFieldBook::WarnsLonger(*Harbour, Kind) : 0.f;
}

float GloamBook::PlaceStrength(const UObject* WorldContext, FName Id)
{
	const FGloamHarbourSave* Harbour = Id.IsNone() ? nullptr : GloamBookWatchLocal::Book(WorldContext);
	return Harbour ? GloamFieldBook::PlaceStrength(*Harbour, Id) : 1.f;
}

float GloamBook::PlaceStrength(const UObject* WorldContext, EGloamWork Kind) { return PlaceStrength(WorldContext, PlaceOf(Kind)); }
float GloamBook::PlaceStrength(const UObject* WorldContext, EGloamHazard Kind) { return PlaceStrength(WorldContext, PlaceOf(Kind)); }

FName GloamBook::PlaceOf(EGloamWork Kind)
{
	namespace Place = GloamFieldBook::Place;
	switch (Kind)
	{
	case EGloamWork::OilBarrel:  return Place::OilBarrel;
	case EGloamWork::RollBarrel: return Place::RollBarrel;
	case EGloamWork::BookTower:  return Place::BookTower;
	case EGloamWork::InkVat:     return Place::InkVat;
	case EGloamWork::IceBlock:   return Place::IceBlock;
	case EGloamWork::Chandelier: return Place::Chandelier;
	case EGloamWork::VoltCoil:   return Place::VoltCoil;
	case EGloamWork::Vent:       return Place::Vent;
	case EGloamWork::Lift:       return Place::Lift;
	case EGloamWork::TurnLight:  return Place::TurnLight;
	case EGloamWork::Fountain:   return Place::Fountain;
	case EGloamWork::Organ:      return Place::Organ;
	case EGloamWork::Globe:      return Place::Globe;
	default:                     return NAME_None;
	}
}

FName GloamBook::PlaceOf(EGloamHazard Kind)
{
	namespace Place = GloamFieldBook::Place;
	switch (Kind)
	{
	case EGloamHazard::Coil:    return Place::VoltCoil;
	case EGloamHazard::Vent:    return Place::Vent;
	case EGloamHazard::Snare:   return Place::Snare;
	case EGloamHazard::Shards:  return Place::Shards;
	case EGloamHazard::Rift:    return Place::Rift;
	case EGloamHazard::InkHand: return Place::InkHand;
	case EGloamHazard::Ice:     return Place::Icicles;
	default:                    return NAME_None;
	}
}

void GloamBook::SkillBegan(const UObject* WorldContext, EGloamSpell Spell) { if (UGloamBookWatch* Watch = UGloamBookWatch::Get(WorldContext)) { Watch->SkillBegan(Spell); } }

void GloamBook::Struck(const UObject* WorldContext, const AGloamCreature* Victim, EGloamSpell By, uint64 Blow, const FVector& Middle)
{
	UGloamBookWatch* Watch = Victim && By != EGloamSpell::None ? UGloamBookWatch::Get(WorldContext) : nullptr;
	if (Watch) { Watch->Struck(*Victim, By, Blow, Middle); }
}

void GloamBook::Carried(const UObject* WorldContext, int32 Foes)
{
	UGloamBookWatch* Watch = Foes >= 6 ? UGloamBookWatch::Get(WorldContext) : nullptr;
	if (Watch) { Watch->AddGoal(TEXT("SixIntoOneWall")); }
}

void GloamBook::ShieldTook(const UObject* WorldContext) { if (UGloamBookWatch* Watch = UGloamBookWatch::Get(WorldContext)) { Watch->ShieldTook(); } }
void GloamBook::BellRang(const UObject* WorldContext, int32 Times) { if (UGloamBookWatch* Watch = UGloamBookWatch::Get(WorldContext)) { Watch->ReachGoal(TEXT("TwelveTolls"), Times); } }
void GloamBook::HoundTook(const UObject* WorldContext) { if (UGloamBookWatch* Watch = UGloamBookWatch::Get(WorldContext)) { Watch->AddGoal(TEXT("LoyalHound")); } }

void GloamBook::Nailed(const UObject* WorldContext, const FVector& At, const FVector& Way, float HoldSeconds)
{
	if (UGloamBookWatch* Watch = UGloamBookWatch::Get(WorldContext)) { Watch->Nailed(At, Way, HoldSeconds); }
}

void GloamBook::Wound(const AActor& Machine) { if (UGloamBookWatch* Watch = UGloamBookWatch::Get(&Machine)) { Watch->Wound(Machine); } }

void GloamBook::HazardStruck(const UObject* WorldContext, EGloamHazard Kind, int32 Foes)
{
	const FName Id = Foes > 0 ? PlaceOf(Kind) : FName();
	UGloamBookWatch* Watch = !Id.IsNone() ? UGloamBookWatch::Get(WorldContext) : nullptr;
	if (Watch) { Watch->NotePage(Id, 1, Foes); }
}

void GloamBook::Flush(const UObject* WorldContext) { if (UGloamBookWatch* Watch = UGloamBookWatch::Get(WorldContext)) { Watch->Flush(); } }

// ---------------------------------------------------------------- The game mode's inside

AGloamUsable* FGloamBookHand::Place(AGloamGameMode& Mode, const FVector& At) { return Mode.PlaceUsable(EGloamUsable::Folk, At); }

bool FGloamBookHand::FindFree(const AGloamGameMode& Mode, const FVector& Wanted, float Margin, FVector& Out) { return Mode.Flow.FindFreeNear(Wanted, Margin, Out); }
void FGloamBookHand::Stand(AGloamGameMode& Mode, const FVector& At, float Radius) { Mode.Flow.AddDisc(At, Radius); }

void FGloamBookHand::Near(AGloamGameMode& Mode, const FVector& At, TArray<FName, TInlineAllocator<8>>& Out)
{
	const double Reach = FMath::Square(GloamBookWatchLocal::SeeReach);
	if (Mode.SetPieces)
	{
		for (const AGloamSetPieces::FWork& One : Mode.SetPieces->Works)
		{
			if (FVector::DistSquared2D(One.Plan.At, At) < Reach) { Out.AddUnique(GloamBook::PlaceOf(One.Plan.Kind)); }
		}
	}
	if (Mode.Hazards && Mode.Hazards->List.Num() > 0 && FVector::DistSquared2D(Mode.Hazards->NearestTo(At), At) < Reach) { Out.AddUnique(GloamBook::PlaceOf(Mode.Hazards->Kind)); }
	if (Mode.Layout.ShrineCell.X >= 0 && FVector::DistSquared2D(Mode.Info.CellToWorld(Mode.Layout.ShrineCell), At) < Reach) { Out.AddUnique(GloamFieldBook::Place::Shrine); }
	Out.Remove(FName());
}

// ---------------------------------------------------------------- The watcher

UGloamBookWatch* UGloamBookWatch::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamBookWatch>() : nullptr;
}

bool UGloamBookWatch::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

TStatId UGloamBookWatch::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamBookWatch, STATGROUP_Tickables); }

void UGloamBookWatch::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Touches.SetNum(GloamBookWatchLocal::TouchesKept);
	for (double& Each : SkillAt) { Each = -100.0; }
	Ear = GloamDeeds::OnDeed().AddUObject(this, &UGloamBookWatch::Heard);
}

void UGloamBookWatch::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(Ear);
	Flush();
	Super::Deinitialize();
}

UGloamHero* UGloamBookWatch::OwnHero() const
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	return Game && !Game->IsLent() ? Game->GetHero() : nullptr;
}

void UGloamBookWatch::Say(const FText& Line, const FLinearColor& Colour)
{
	if (Lines.Num() < GloamBookWatchLocal::MostLines) { Lines.Emplace(Line, Colour); }
}

void UGloamBookWatch::NotePage(FName Id, int32 Count, int32 Second)
{
	if (Id.IsNone() || !OwnHero()) { return; }
	FIntPoint& Due = PagesDue.FindOrAdd(Id, FIntPoint(0, 0));
	Due.X += FMath::Max(Count, 0);
	Due.Y += FMath::Max(Second, 0);
}

void UGloamBookWatch::AddGoal(FName Goal, int32 By)
{
	const UGloamHero* Hero = OwnHero();
	const GloamFieldBook::FGoal* Row = Hero ? GloamFieldBook::FindGoal(Goal) : nullptr;
	if (!Row || !GloamFieldBook::IsFor(*Row, Hero->Data().HeroClass) || GloamFieldBook::IsDone(Hero->Data(), Goal)) { return; }
	GoalsDue.FindOrAdd(Goal, 0) += By;
}

void UGloamBookWatch::ReachGoal(FName Goal, int32 Value)
{
	const UGloamHero* Hero = OwnHero();
	const GloamFieldBook::FGoal* Row = Hero ? GloamFieldBook::FindGoal(Goal) : nullptr;
	if (!Row || !GloamFieldBook::IsFor(*Row, Hero->Data().HeroClass) || Value <= GloamFieldBook::Have(Hero->Data(), Goal)) { return; }
	int32& Due = GoalsReached.FindOrAdd(Goal, 0);
	Due = FMath::Max(Due, Value);
}

void UGloamBookWatch::Flush()
{
	using namespace GloamBookWatchLocal;
	UGloamHero* Hero = OwnHero();
	UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	if (!Hero)
	{
		PagesDue.Reset();
		GoalsDue.Reset();
		GoalsReached.Reset();
		return;
	}
	if (Harbour && PagesDue.Num() > 0)
	{
		TArray<TPair<FName, int32>, TInlineAllocator<8>> Risen;
		Harbour->Change([this, &Risen](FGloamHarbourSave& Data)
		{
			for (const TPair<FName, FIntPoint>& Due : PagesDue)
			{
				if (const int32 Step = GloamFieldBook::Note(Data, Due.Key, Due.Value.X, Due.Value.Y)) { Risen.Emplace(Due.Key, Step); }
			}
			return true;
		});
		PagesDue.Reset();
		for (const TPair<FName, int32>& Each : Risen)
		{
			const GloamFieldBook::FEntry* Entry = GloamFieldBook::Find(Each.Key);
			if (!Entry) { continue; }
			if (Each.Value >= GloamFieldBook::Full)
			{
				Say(FText::Format(LOCTEXT("PageFull", "Field book, page full: {0}. {1}"), Entry->Name, GloamFieldBook::Gift(*Entry, GloamHarbour::PlacePages(Harbour->Data()))), GoalColour);
			}
			else if (Each.Value == 2) { Say(FText::Format(LOCTEXT("PageMore", "Field book: more about {0}"), Entry->Name), PageColour); }
			else { Say(FText::Format(LOCTEXT("PageNew", "Field book, new page: {0}"), Entry->Name), PageColour); }
		}
	}
	if (GoalsDue.Num() > 0 || GoalsReached.Num() > 0)
	{
		TArray<FName> Done;
		Hero->Change([this, &Done](FGloamHeroSave& Data)
		{
			for (const TPair<FName, int32>& Due : GoalsDue) { if (GloamFieldBook::AddTo(Data, Due.Key, Due.Value)) { Done.Add(Due.Key); } }
			for (const TPair<FName, int32>& Due : GoalsReached)
			{
				if (GloamFieldBook::AddTo(Data, Due.Key, Due.Value - GloamFieldBook::Have(Data, Due.Key))) { Done.Add(Due.Key); }
			}
			return true;
		});
		GoalsDue.Reset();
		GoalsReached.Reset();
		SayDone(Done);
	}
}

void UGloamBookWatch::SayDone(const TArray<FName>& Done)
{
	for (const FName& Each : Done)
	{
		const GloamFieldBook::FGoal* Goal = GloamFieldBook::FindGoal(Each);
		if (!Goal) { continue; }
		Say(FText::Format(LOCTEXT("GoalDone", "Goal reached: {0}. {1}: {2}"), Goal->Name, GloamFieldBook::RewardKind(Goal->Reward),
			GloamFieldBook::RewardName(Goal->Reward, Goal->Which)), GloamBookWatchLocal::GoalColour);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::BountyDone); }
	}
}

void UGloamBookWatch::NewHero(UGloamHero& Hero)
{
	Seen.Reset();
	Fight = FFight();
	HeldFor = FlowFor = 0.f;
	UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	if (!Harbour) { return; }
	// Worked out on a copy: a change of the harbour looks at the hero, who should not be half changed just then.
	FGloamHeroSave Copy = Hero.Data();
	int32 Before = 0;
	int32 After = 0;
	if (Harbour->Change([&Copy, &Before, &After](FGloamHarbourSave& Data)
	{
		Before = Data.Pages.Num();
		const bool bDone = GloamFieldBook::SpreadOld(Copy, Data);
		After = Data.Pages.Num();
		return bDone;
	}))
	{
		Hero.Change([&Copy](FGloamHeroSave& Data) { Data.Goals = Copy.Goals; return true; });
		if (After > Before) { Say(FText::Format(LOCTEXT("OldPages", "The harbor has kept a field book for you. {0} pages are begun"), After - Before), GloamBookWatchLocal::PageColour); }
	}
}

// ---------------------------------------------------------------- Deeds

void UGloamBookWatch::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	using namespace GloamBookWatchLocal;
	if (World != GetWorld()) { return; }
	if (UGloamDailyDive* Dive = UGloamDailyDive::Get(this)) { Dive->Heard(Deed); }
	UGloamHero* Hero = OwnHero();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Hero || !Mode) { return; }
	const EGloamBiome Here = Mode->GetFloorInfo().Biome;
	switch (Deed.What)
	{
	case EGloamDeed::FoeFell: FoeFell(Deed); break;
	case EGloamDeed::BossFell:
		if (!bTouchedLate) { AddGoal(TEXT("CleanFall")); }
		if (Hero->Data().Goals.FindRef(DryFrom) == StretchOf(Mode->GetFloorInfo().Floor)) { AddGoal(TEXT("DryLanding")); }
		Flush();
		break;
	case EGloamDeed::HarmTaken:
		if (const AGloamFoe* Boss = Mode->GetBoss()) { bTouchedLate |= Boss->GetHealth() <= Boss->GetMaxHealth() / 3.f; }
		break;
	case EGloamDeed::Reaction: AddGoal(TEXT("HundredReactions")); break;
	case EGloamDeed::SecretFound: NotePage(GloamFieldBook::IdOf(Here), 0, 1); break;
	case EGloamDeed::ShrineUsed: NotePage(GloamFieldBook::Place::Shrine, 1); break;
	case EGloamDeed::ThingSmashed: NotePage(GloamFieldBook::Place::Crate, 1); break;
	case EGloamDeed::PlaceUsed:
		// The deed carries the plain name of the piece; whatever has no page is dropped by Note.
		NotePage(FName(TEXT("Place_") + Deed.Id.ToString()), 1, Deed.Count);
		break;
	case EGloamDeed::AnimalPetted: NotePage(Deed.Id, 1); break;
	case EGloamDeed::FloorEntered:
	{
		bWoke = bTouchedLate = false;
		BrokenPacks.Reset();
		LastLights = 0;
		FloorNow = Deed.Count;
		FloorFoes = Mode->GetFoes().Num();
		Fight = FFight();
		HeldFor = 0.f;
		NotePage(GloamFieldBook::IdOf(Here), 0);
		const int32 Stretch = StretchOf(Deed.Count);
		if ((Deed.Count - 1) % GloamConst::BossEvery == 0 && Hero->Data().Goals.FindRef(DryFrom) != Stretch && !GloamFieldBook::IsDone(Hero->Data(), TEXT("DryLanding"))
			&& Hero->Data().HeroClass == EGloamHeroClass::Wizard)
		{
			Hero->Change([Stretch](FGloamHeroSave& Data) { Data.Goals.Add(DryFrom, Stretch); return true; });
		}
		if (UGloamHarbour* Harbour = UGloamHarbour::Get(this)) { Harbour->RefreshLasting(); }       // the Luck of a full region belongs to this one
		break;
	}
	case EGloamDeed::HarbourEntered:
		if (UGloamHarbour* Harbour = UGloamHarbour::Get(this)) { Harbour->RefreshLasting(); }
		break;
	case EGloamDeed::TonicDrunk:
		if (Hero->Data().Goals.Contains(DryFrom)) { Hero->Change([](FGloamHeroSave& Data) { return Data.Goals.Remove(DryFrom) > 0; }); }
		break;
	case EGloamDeed::FloorDone:
		NotePage(GloamFieldBook::IdOf(Here), 1);
		if (!bWoke && FloorNow == Deed.Count && FloorFoes >= 10) { AddGoal(TEXT("UnseenFloor")); }
		Flush();
		break;
	case EGloamDeed::SkillUsed:
		if (Deed.Skill == EGloamSpell::BarbShot && Deed.Count >= 8) { AddGoal(TEXT("EightInOneLine")); }
		break;
	case EGloamDeed::HeroFell:
		// Thirty blows without falling: the count begins again.
		GoalsDue.Remove(FName(TEXT("ThirtyBlows")));
		if (GloamFieldBook::Have(Hero->Data(), TEXT("ThirtyBlows")) > 0 && !GloamFieldBook::IsDone(Hero->Data(), TEXT("ThirtyBlows")))
		{
			Hero->Change([](FGloamHeroSave& Data) { return Data.Goals.Remove(FName(TEXT("ThirtyBlows"))) > 0; });
		}
		Fight = FFight();
		Flush();
		break;
	default: break;
	}
}

void UGloamBookWatch::FoeFell(const FGloamDeed& Deed)
{
	const bool bBoss = GloamRules::Foe(Deed.Foe).bBoss;
	NotePage(GloamFieldBook::IdOf(Deed.Foe), 1, !bBoss && (Deed.bLeader || Deed.bElite) ? 1 : 0);
	bWoke = true;
	++Fight.Felled;

	// Whose group was it, and was it whole until now?
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamFoe* Who = nullptr;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (Foe && !Foe->IsUp() && Foe->GetKind() == Deed.Foe && FVector::DistSquared2D(Foe->GetActorLocation(), Deed.At) < 4.0) { Who = Foe; break; }
	}
	const int32 Pack = Who ? Who->GetSpawn().Pack : 0;
	if (Pack <= 0) { return; }
	if (Deed.bLeader && !BrokenPacks.Contains(Pack)) { AddGoal(TEXT("LeadersFirst")); }
	BrokenPacks.Add(Pack);
}

// ---------------------------------------------------------------- Goals that need a closer look

void UGloamBookWatch::SkillBegan(EGloamSpell Spell)
{
	const UGloamHero* Hero = Spell > EGloamSpell::None && Spell < EGloamSpell::Count ? OwnHero() : nullptr;
	if (!Hero) { return; }
	const double Now = GetWorld()->GetTimeSeconds();
	SkillAt[static_cast<int32>(Spell)] = Now;
	if (Spell == EGloamSpell::RivetShot) { Fight.bOwnShot = true; }
	if (Spell == EGloamSpell::LastLight) { LastLights = 0; }
	if (Hero->Data().HeroClass != EGloamHeroClass::Wickblade) { return; }
	int32 Used = 0;
	for (const EGloamSpell Each : GloamRules::Class(EGloamHeroClass::Wickblade).Spells) { Used += Now - SkillAt[static_cast<int32>(Each)] <= 10.0 ? 1 : 0; }
	if (Used >= GloamConst::ClassSpellCount) { AddGoal(TEXT("AllEight")); }
}

void UGloamBookWatch::Struck(const AGloamCreature& Victim, EGloamSpell By, uint64 Blow, const FVector& Middle)
{
	using namespace GloamBookWatchLocal;
	const UGloamHero* Hero = OwnHero();
	if (!Hero || !GloamSides::IsFoe(&Victim)) { return; }
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bFell = !Victim.IsUp();
	const AGloamFoe* Foe = ::Cast<AGloamFoe>(&Victim);
	const bool bBoss = Foe && Foe->IsBoss();
	if (GloamReach::Is(By) && GloamReach::Technique(By).Hero == Hero->Data().HeroClass)
	{
		const int32 Seat = GloamReach::Seat(By);
		if (Seat == 0 && bFell) { AddGoal(GloamReach::Goal(Hero->Data().HeroClass,TEXT("First"))); }
		if (Seat >= 6 && bBoss) { AddGoal(GloamReach::Goal(Hero->Data().HeroClass,TEXT("Crown"))); }
	}
	switch (Hero->Data().HeroClass)
	{
	case EGloamHeroClass::Wizard:
	{
		if (Blow != BlowNow) { BlowNow = Blow; InBlow.Reset(); }
		InBlow.AddUnique(&Victim);
		if (InBlow.Num() == 6 && By != EGloamSpell::LampDart) { AddGoal(TEXT("SixInOneBurst")); }
		if (By == EGloamSpell::Lodestar && bBoss && FVector::Dist2D(Victim.GetActorLocation(), Middle) <= StarMiddle) { AddGoal(TEXT("BrightestStar")); }

		FTouch& Touch = Touches[NextTouch];
		NextTouch = (NextTouch + 1) % Touches.Num();
		Touch.Whom = &Victim;
		Touch.By = By;
		Touch.When = Now;
		TArray<EGloamSpell, TInlineAllocator<8>> Different;
		for (const FTouch& Each : Touches) { if (Each.Whom == &Victim && Now - Each.When <= 1.0) { Different.AddUnique(Each.By); } }
		if (Different.Num() >= 3) { AddGoal(TEXT("ThreeInOneSecond")); }
		break;
	}
	case EGloamHeroClass::Wickblade:
		if (By != EGloamSpell::LastLight || !bFell) { break; }
		LastLights = Now - LastLightAt <= LastLightLong ? LastLights + 1 : 1;
		LastLightAt = Now;
		if (LastLights >= 6) { AddGoal(TEXT("SixLastLights")); }
		break;
	case EGloamHeroClass::Clockwright:
		if (bBoss && bFell && IsMachineWork(By)) { AddGoal(TEXT("MachineKill")); }
		break;
	case EGloamHeroClass::Tidecaller:
		if (By == EGloamSpell::SaltNeedle && bFell) { AddGoal(TEXT("NeedleShoal")); }
		if (By == EGloamSpell::RimeLattice)
		{
			if (Blow != BlowNow) { BlowNow = Blow; InBlow.Reset(); }
			InBlow.AddUnique(&Victim);
			ReachGoal(TEXT("TidePrison"), InBlow.Num());
		}
		if (bBoss && By == EGloamSpell::DrowningSky) { AddGoal(TEXT("TideCrown")); }
		break;
	case EGloamHeroClass::Ashsmith:
		if (By == EGloamSpell::CinderFan && bFell) { AddGoal(TEXT("CoalSweep")); }
		if (By == EGloamSpell::AnvilDrop)
		{
			if (Blow != BlowNow) { BlowNow = Blow; InBlow.Reset(); }
			InBlow.AddUnique(&Victim);
			ReachGoal(TEXT("AnvilCrowd"), InBlow.Num());
		}
		if (bBoss && By == EGloamSpell::WhiteHeat) { AddGoal(TEXT("ForgeCrown")); }
		break;
	case EGloamHeroClass::Thornkeeper:
		if (By == EGloamSpell::BriarArrow && bFell) { AddGoal(TEXT("BriarRain")); }
		if (By == EGloamSpell::RootKnot)
		{
			if (Blow != BlowNow) { BlowNow = Blow; InBlow.Reset(); }
			InBlow.AddUnique(&Victim);
			ReachGoal(TEXT("RootLine"), InBlow.Num());
		}
		if (bBoss && By == EGloamSpell::CanopyFall) { AddGoal(TEXT("BriarCrown")); }
		break;
	case EGloamHeroClass::Stormrunner:
		if (By == EGloamSpell::ArcKnife && bFell) { AddGoal(TEXT("ArcHunt")); }
		if (By == EGloamSpell::FlashLine)
		{
			if (Blow != BlowNow) { BlowNow = Blow; InBlow.Reset(); }
			InBlow.AddUnique(&Victim);
			ReachGoal(TEXT("FlashThrough"), InBlow.Num());
		}
		if (bBoss && By == EGloamSpell::SkyBreak) { AddGoal(TEXT("SkyCrown")); }
		break;
	case EGloamHeroClass::Gravebinder:
		if (By == EGloamSpell::SoulThread && bFell) { AddGoal(TEXT("SoulHunter")); }
		if (By == EGloamSpell::BoneChime)
		{
			if (Blow != BlowNow) { BlowNow = Blow; InBlow.Reset(); }
			InBlow.AddUnique(&Victim);
			ReachGoal(TEXT("ChimeCall"), InBlow.Num());
		}
		if (bBoss && bFell && (By == EGloamSpell::LastRites || By == EGloamSpell::FuneralPyre)) { AddGoal(TEXT("SoulCrown")); }
		break;
	default: break;
	}
}

void UGloamBookWatch::ShieldTook() { AddGoal(TEXT("ThirtyBlows")); }

void UGloamBookWatch::Nailed(const FVector& At, const FVector& Way, float HoldSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	FNail* Free = &Nails[0];
	for (FNail& Each : Nails)
	{
		// The same wall: near by, and driven in from about the same side.
		if (Each.Until > Now && FVector::DistSquared2D(Each.At, At) < FMath::Square(900.0) && (Each.Way | Way) > 0.35) { AddGoal(TEXT("TwoOnOneWall")); }
		if (Each.Until < Free->Until) { Free = &Each; }
	}
	Free->At = At;
	Free->Way = Way;
	Free->Until = Now + FMath::Clamp(HoldSeconds, 0.f, 20.f);
}

void UGloamBookWatch::Wound(const AActor& Machine)
{
	const double Now = GetWorld()->GetTimeSeconds();
	FWinds* Mine = nullptr;
	FWinds* Oldest = &Winds[0];
	for (FWinds& Each : Winds)
	{
		if (Each.Machine == &Machine) { Mine = &Each; }
		if (!Each.Machine.IsValid()) { Oldest = &Each; }
		else if (Oldest->Machine.IsValid() && Each.Last < Oldest->Last) { Oldest = &Each; }
	}
	if (!Mine)
	{
		*Oldest = FWinds();
		Oldest->Machine = &Machine;
		Mine = Oldest;
	}
	const bool bNew = Now - Mine->Last >= GloamBookWatchLocal::OneWind;
	Mine->Last = Now;
	if (bNew) { ReachGoal(TEXT("FiveTurns"), ++Mine->Times); }
}

void UGloamBookWatch::EndFight()
{
	if (Fight.Felled >= GloamBookWatchLocal::RealFight)
	{
		if (Fight.Nearest >= GloamBookWatchLocal::FarEnough) { AddGoal(TEXT("FarFight")); }
		if (!Fight.bOwnShot) { AddGoal(TEXT("CleanHands")); }
	}
	Fight = FFight();
}

void UGloamBookWatch::Look(float Seconds)
{
	using namespace GloamBookWatchLocal;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const UGloamHero* Hero = OwnHero();
	if (!Mode || !Mode->IsFloorReady() || Mode->IsAtMooring() || !Wizard || !Wizard->IsUp() || !Hero) { return; }
	const FVector At = Wizard->GetActorLocation();
	const bool bSee = (SeeRest -= Seconds) <= 0.f;
	if (bSee) { SeeRest = SeeEvery; }

	int32 Awake = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake()) { continue; }
		const bool bMinds = !Foe->IsUnaware();                  // an animal at peace is met, but it is no fight and wakes nobody's count
		Awake += bMinds ? 1 : 0;
		if (Foe->IsBuried()) { continue; }
		const double Far = FVector::Dist2D(Foe->GetActorLocation(), At);
		if (bMinds) { Fight.Nearest = FMath::Min(Fight.Nearest, Far); }
		if (bSee && Far < MeetReach)
		{
			const FName Id = GloamFieldBook::IdOf(Foe->GetKind());
			if (!Seen.Contains(Id)) { Seen.Add(Id); NotePage(Id, 0); }
		}
	}
	bWoke |= Awake > 0;
	if (Awake > 0) { Fight.bOn = true; Fight.Quiet = 0.f; }
	else if (Fight.bOn && (Fight.Quiet += Seconds) >= FightQuiet) { EndFight(); }

	if (bSee)
	{
		TArray<FName, TInlineAllocator<8>> Places;
		FGloamBookHand::Near(*Mode, At, Places);
		for (const FName& Id : Places) { if (!Seen.Contains(Id)) { Seen.Add(Id); NotePage(Id, 0); } }
	}

	const UGloamSpellCaster* Caster = Wizard->GetCaster();
	const bool bFighting = Caster && Caster->InFight();
	switch (Hero->Data().HeroClass)
	{
	case EGloamHeroClass::Bellwarden:
		if (!bFighting || Awake == 0 || FVector::DistSquared2D(At, HeldAt) > FMath::Square(SamePlace))
		{
			if (HeldFor >= 5.f) { ReachGoal(TEXT("HeldPlace"), FMath::FloorToInt32(HeldFor)); }
			HeldAt = At;
			HeldFor = 0.f;
		}
		else if ((HeldFor += Seconds) >= 60.f) { ReachGoal(TEXT("HeldPlace"), 60); }
		break;
	case EGloamHeroClass::Wickblade:
		if (Wizard->GetMana() >= LongFlow - 0.01f)
		{
			if ((FlowFor += Seconds) >= 60.f) { ReachGoal(TEXT("LongFlow"), 60); }
		}
		else
		{
			if (FlowFor >= 5.f) { ReachGoal(TEXT("LongFlow"), FMath::FloorToInt32(FlowFor)); }
			FlowFor = 0.f;
		}
		break;
	case EGloamHeroClass::Clockwright:
		if (bSee && Caster && Caster->GetKit()) { ReachGoal(TEXT("NineMachines"), Caster->GetKit()->CountMachines()); }
		break;
	default: break;
	}
}

void UGloamBookWatch::Dye()
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	UGloamBody* Body = Wizard ? Wizard->GetBody() : nullptr;
	if (!Hero || !Body) { return; }
	const int32 Which = GloamFieldBook::Worn(Hero->Data(), GloamFieldBook::EReward::Dye);
	if (Which == 0 && (DyeShown == 0 || Dyed != Wizard)) { DyeShown = 0; return; }
	Dyed = Wizard;
	DyeShown = Which;
	// The sheet of the cloth has its own colour and is multiplied, so the dye is brighter than its name says.
	const FLinearColor Colour = Which > 0 ? FMath::Lerp(FLinearColor::White, GloamFieldBook::RewardColour(GloamFieldBook::EReward::Dye, Which) * 2.6f, 0.8f) : FLinearColor::White;
	for (int32 Index = 0; Index < Body->GetNumMaterials(); ++Index)
	{
		// The body has instances of its own skins; the constant one below them tells what it is made of: MI_Wizard_Cloth.
		UMaterialInstanceDynamic* Skin = Body->CreateDynamicMaterialInstance(Index);
		if (Skin && Skin->Parent && Skin->Parent->GetName().Contains(TEXT("Cloth"))) { Skin->SetVectorParameterValue(TEXT("Tint"), Colour); }
	}
}

void UGloamBookWatch::Tick(float DeltaTime)
{
	using namespace GloamBookWatchLocal;
	Super::Tick(DeltaTime);
	if (UGloamDailyDive* Dive = UGloamDailyDive::Get(this)) { Dive->Step(DeltaTime); }

	UGloamHero* Hero = OwnHero();
	if (Hero && Known.Get() != Hero)
	{
		Known = Hero;
		NewHero(*Hero);
	}
	if (Hero && (LookRest -= DeltaTime) <= 0.f)
	{
		Look(LookEvery - LookRest);
		LookRest = LookEvery;
	}
	if ((StateRest -= DeltaTime) <= 0.f)
	{
		StateRest = StateEvery;
		if (Hero)
		{
			TArray<FName> Done;
			Hero->Change([&Done](FGloamHeroSave& Data) { return GloamFieldBook::Look(Data, Done); });
			SayDone(Done);
		}
		Dye();
	}
	if ((FlushRest -= DeltaTime) <= 0.f)
	{
		FlushRest = FlushEvery;
		Flush();
	}
	LineRest -= DeltaTime;
	if (Lines.Num() > 0 && LineRest <= 0.f && !GloamTalkWait::IsFight(this))
	{
		UGloamUi* Ui = UGloamUi::Get(this);
		if (Ui && Ui->GetScreen() == EGloamScreen::None)
		{
			LineRest = LineEvery;
			Ui->Toast(Lines[0].Key, Lines[0].Value);
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::PageRustle); }
			Lines.RemoveAt(0);
		}
	}
}

#undef LOCTEXT_NAMESPACE
