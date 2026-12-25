#include "Hero/GloamVowHand.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamFinds.h"
#include "Ui/GloamLifePages.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamUsable.h"

#include "Engine/Engine.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamVowHand"

namespace GloamVowHandLocal
{
	using EAct = EGloamVowAct;

	constexpr float AskFor = 4.f;                       // seconds in which the same press again means it
	constexpr float NotSoFast = 0.35f;                  // two presses closer than this are one: nobody has read anything yet
	constexpr float StillHeld = 0.12f;                  // asked again sooner than this: the button was never let go
	constexpr int32 InAFight = 3;                       // presses, for what is pressed in a hurry
	constexpr int32 Else = 2;
	constexpr float LookEvery = 0.5f;
	constexpr double ExitReach = 900.0;
	constexpr float CandleTold[] = { 120.f, 30.f };
	const FLinearColor Amber(1.f, 0.74f, 0.34f);
	const FLinearColor Coral(1.f, 0.25f, 0.20f);
	const FLinearColor Teal(0.05f, 0.75f, 0.62f);

	EAct ActOf(EGloamUsable Kind)
	{
		switch (Kind)
		{
		case EGloamUsable::SeaChest:     return EAct::Chest;
		case EGloamUsable::Shrine:
		case EGloamUsable::MurkyFont:
		case EGloamUsable::TraderBarge:  return EAct::Deal;            // the smuggler sells nothing: he gives work
		case EGloamUsable::Hatch:        return EAct::Leave;
		case EGloamUsable::HomeBell:     return EAct::Home;
		default:                         return EAct::None;
		}
	}

	// Of these nobody tells when they happen: the last press is enough. All others wait for the deed itself, because a press may still
	// come to nothing: no tonic left, no way to dodge.
	bool HappensAtOnce(EAct Act) { return Act == EAct::Deal || Act == EAct::Camp || Act == EAct::Map; }

	// Who stands and would have to fall. Not the small life of the delve, and nobody who was called into a fight.
	bool HasToFall(const AGloamFoe& Foe) { return Foe.IsUp() && !Foe.KeepsToItself() && !Foe.GetSpawn().bNoRewards && Foe.GetSpawn().War == 0; }
}

// ---------------------------------------------------------------- What other files call

bool GloamVowWorld::Stops(const UObject* From, EGloamVowAct Act)
{
	UGloamVowHand* Hand = UGloamVowHand::Get(From);
	return Hand && Hand->Stops(Act);
}

bool GloamVowWorld::Stops(const UObject* From, const AGloamUsable& Thing) { return Stops(From, GloamVowHandLocal::ActOf(Thing.GetKind())); }

bool GloamVowWorld::Stops(const UObject* From, EGloamSpell Skill)
{
	UGloamVowHand* Hand = UGloamVowHand::Get(From);
	return Hand && Hand->Stops(Skill);
}

void GloamVowWorld::WentOff(const UObject* From, EGloamSpell Skill) { if (UGloamVowHand* Hand = UGloamVowHand::Get(From)) { Hand->WentOff(Skill); } }
void GloamVowWorld::StruckSleeper(const UObject* From, uint64 Blow) { if (UGloamVowHand* Hand = UGloamVowHand::Get(From)) { Hand->StruckSleeper(Blow); } }

bool GloamVowWorld::LeavesFilings(const UObject* From)
{
	const UGloamVowHand* Hand = UGloamVowHand::Get(From);
	return Hand && Hand->Leaves();
}

// The number of the find is its dice, so the same floor gives the same things again. A thing with a name of its own stays what it is.
FGloamItem GloamVowWorld::Better(const UObject* From, const FGloamItem& Find, const GloamFinds::FLoad& Load)
{
	const UGloamVowHand* Hand = UGloamVowHand::Get(From);
	const UGloamHero* Hero = Hand && Hand->Leaves() ? Hand->Sworn() : nullptr;
	const FGloamItemBase* Base = Hero ? GloamRules::FindBase(Find.Base) : nullptr;
	if (!Base || GloamArmoury::NameOf(Find)) { return Find; }
	const int32 Dice = static_cast<int32>(GetTypeHash(Find.Id));
	const EGloamRarity Now = GloamVows::Rarer(Hero->Data(), Find.Rarity, Dice, Load.Floor);
	if (Now == Find.Rarity) { return Find; }
	const FGloamItem Out = GloamFinds::Roll(Dice, Find.ItemLevel, Now, Hero->HeroClass(), &Load.Eyes, {}, nullptr, Base->Slot);
	return Out.IsValid() ? Out : Find;
}

bool GloamVowWorld::NoChart(const UObject* From)
{
	const UGloamVowHand* Hand = UGloamVowHand::Get(From);
	return Hand && Hand->HasNoChart() && Hand->Sworn();
}

FString GloamVowWorld::HomeWords(const UObject* From)
{
	const UGloamVowHand* Hand = UGloamVowHand::Get(From);
	const UGloamHero* Hero = Hand ? Hand->Sworn() : nullptr;
	const GloamVows::FVow* Row = Hero ? GloamVows::Against(Hero->Data(), EGloamVowAct::Home) : nullptr;
	return Row ? FText::Format(LOCTEXT("HomeWords", " {0}: going now breaks your word."), Row->Warns).ToString() : FString();
}

// ---------------------------------------------------------------- Coming and going

UGloamVowHand* UGloamVowHand::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamVowHand>() : nullptr;
}

bool UGloamVowHand::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

void UGloamVowHand::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GloamVows::Introduce();
	// In front of what others have put there: the plate has room for seven lines, and a promise that holds must be one of them.
	GloamLifePages::AlsoShow(+[](const FGloamHeroSave& Hero, TArray<GloamLifePages::FLine>& Out)
	{
		int32 At = 0;
		for (const FGloamVowOath& Each : Hero.Vows.Sworn)
		{
			const GloamVows::FVow* Row = GloamVows::Vow(Each.Vow);
			if (!Row) { continue; }
			GloamLifePages::FLine One;
			One.Name = LOCTEXT("LineVow", "Has sworn");
			// Shorter than on the page of the vows: the plate is narrow.
			const int32 Yet = GloamVows::FloorsLeft(Each);
			One.Value = !GloamVows::Counts(Hero, Hero.CurrentFloor) ? Row->Name : Yet > 0 ? FText::Format(LOCTEXT("LineVowFloors", "{0}, {1} {1}|plural(one=floor,other=floors) yet"), Row->Name, Yet)
				: FText::Format(LOCTEXT("LineVowBoss", "{0}, to the next boss"), Row->Name);
			Out.Insert(One, At++);
		}
		const int32 Knots = Hero.Vows.Knots;
		if (Knots <= 0) { return; }
		GloamLifePages::FLine One;
		One.Name = LOCTEXT("LineCord", "Your cord");
		One.Value = Knots >= GloamVows::KnotsForHabit ? FText::Format(LOCTEXT("LineCordFull", "{0} knots, enough for a habit"), Knots) : FText::Format(LOCTEXT("LineCordSome", "{0} {0}|plural(one=knot,other=knots)"), Knots);
		Out.Insert(One, At);
	});
	Ear = GloamDeeds::OnDeed().AddUObject(this, &UGloamVowHand::Heard);
}

void UGloamVowHand::Deinitialize()
{
	if (UGloamHero* Hero = OwnHero()) { WriteTime(*Hero); }
	GloamDeeds::OnDeed().Remove(Ear);
	if (UGloamHero* Hero = Bound.Get()) { Hero->OnChanged.Remove(Change); }
	Super::Deinitialize();
}

TStatId UGloamVowHand::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamVowHand, STATGROUP_Tickables);
}

UGloamHero* UGloamVowHand::OwnHero() const
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	return Game && !Game->IsLent() ? Bound.Get() : nullptr;
}

const UGloamHero* UGloamVowHand::Sworn() const
{
	const UGloamHero* Hero = OwnHero();
	const AGloamGameMode* Mode = Hero && Hero->Data().Vows.Sworn.Num() > 0 ? AGloamGameMode::Get(this) : nullptr;
	return Mode && Mode->IsFloorReady() && !Mode->IsAtMooring() ? Hero : nullptr;
}

void UGloamVowHand::Say(const FText& Line, const FLinearColor& Colour) const
{
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(Line, Colour); }
}

void UGloamVowHand::Bind(UGloamHero* Hero)
{
	if (UGloamHero* Before = Bound.Get()) { Before->OnChanged.Remove(Change); }
	Bound = Hero;
	Unwritten = 0.f;
	Asked = Meant = EGloamVowAct::None;
	Presses = 0;
	AskedLeft = 0.f;
	bBelow = bFell = bReminded = bFriend = false;
	bSameCoat = true;
	bLeaves = bNoChart = false;
	if (!Hero) { return; }
	Change = Hero->OnChanged.AddUObject(this, &UGloamVowHand::HeroChanged);
	HeroChanged();
}

// Gear and company change on pages, long before it counts: he is told at once, and may still set it right.
void UGloamVowHand::HeroChanged()
{
	const UGloamHero* Hero = OwnHero();
	if (!Hero) { bLeaves = bNoChart = false; return; }
	const FGloamHeroSave& Data = Hero->Data();
	bLeaves = GloamVows::Against(Data, EGloamVowAct::Filings) != nullptr;
	bNoChart = GloamVows::Against(Data, EGloamVowAct::Map) != nullptr;
	const bool bSameNow = GloamVows::WearsTheSame(Data);
	if (bSameNow != bSameCoat)
	{
		bSameCoat = bSameNow;
		const GloamVows::FVow* Row = GloamVows::Against(Data, EGloamVowAct::Change);
		if (Row && !bSameNow) { Say(Row->Warns, GloamVowHandLocal::Coral); }
		else if (Row) { Say(LOCTEXT("SameAgain", "That is the coat you swore in"), GloamVowHandLocal::Teal); }
	}
	const GloamVows::FVow* Alone = GloamVows::Against(Data, EGloamVowAct::Friend);
	const bool bFriendNow = Alone && Data.With != EGloamCompanion::None;
	if (bFriendNow && !bFriend) { Say(FText::Format(LOCTEXT("FriendWarns", "{0}. Who goes down with you breaks your word"), Alone->Warns), GloamVowHandLocal::Coral); }
	bFriend = bFriendNow;
}

// ---------------------------------------------------------------- He is about to

bool UGloamVowHand::Stops(EGloamVowAct Act)
{
	using namespace GloamVowHandLocal;
	const UGloamHero* Hero = Sworn();
	const GloamVows::FVow* Row = Hero ? GloamVows::Against(Hero->Data(), Act) : nullptr;
	const AGloamGameMode* Mode = Row ? AGloamGameMode::Get(this) : nullptr;
	if (!Mode || GloamVows::Left(Hero->Data(), Act) > 0) { return false; }
	if (Act == EAct::Leave)
	{
		if (Mode->GetFloorInfo().bBossFloor || FGloamExtrasHand::IsInside(this)) { return false; }       // out of a side delve he comes back to the same floor
		Look(*Mode);
		if (StillToFall() == 0) { return false; }
	}
	if (Meant == Act) { return false; }                     // said and meant already

	if (Asked != Act || AskedLeft <= 0.f) { Asked = Act; Presses = 0; }
	else
	{
		// A button that is held asks again in every frame: only who has let go of it presses again.
		// And whoever hammers at it in a fight is heard at last, only not at every blow.
		const bool bHeld = AskedAgo < StillHeld;
		AskedAgo = 0.f;
		if (bHeld || AskedAge < NotSoFast) { return true; }
	}
	++Presses;
	AskedLeft = AskFor;
	AskedAge = AskedAgo = 0.f;
	const int32 More = (Act == EAct::Dodge || Act == EAct::Skill ? InAFight : Else) - Presses;
	if (More > 0)
	{
		Say(FText::Format(LOCTEXT("Told", "{0}. {1}|plural(one=Once,other=Twice) more, and your word is broken"), Row->Warns, More), Coral);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Denied); }
		return true;
	}
	AskedLeft = 0.f;
	Presses = 0;
	if (HappensAtOnce(Act)) { Break(Act); }
	else { Meant = Act; MeantLeft = AskFor; }
	return false;
}

bool UGloamVowHand::Stops(EGloamSpell Skill)
{
	const UGloamHero* Hero = Sworn();
	return Hero && !GloamVows::IsVoice(Hero->Data(), Skill) && Stops(EGloamVowAct::Skill);
}

// ---------------------------------------------------------------- He has

void UGloamVowHand::Break(EGloamVowAct Act)
{
	using namespace GloamVowHandLocal;
	UGloamHero* Hero = OwnHero();
	const GloamVows::FVow* Row = Hero ? GloamVows::Against(Hero->Data(), Act) : nullptr;
	if (!Row) { return; }
	const FName Id = Row->Id;
	GloamVows::FEnd End;
	if (!Hero->Change([Id, &End](FGloamHeroSave& Data) { return GloamVows::Break(Data, Id, &End); })) { return; }
	Meant = EAct::None;
	Say(FText::Format(LOCTEXT("Broken", "Your word is broken: {0}"), Row->Name), Coral);
	const FText Names = GloamVows::NamesOf(End.Heard);
	if (!Names.IsEmpty()) { Say(FText::Format(LOCTEXT("ThinkLess", "{0} will think less of you"), Names), Coral); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::WardBreak); }
}

void UGloamVowHand::WentOff(EGloamSpell Skill)
{
	const UGloamHero* Hero = Sworn();
	if (!Hero || !GloamVows::Against(Hero->Data(), EGloamVowAct::Skill)) { return; }
	if (!GloamVows::IsVoice(Hero->Data(), Skill)) { Break(EGloamVowAct::Skill); return; }
	OwnHero()->Change([Skill](FGloamHeroSave& Data) { GloamVows::Speak(Data, Skill); return false; });
}

void UGloamVowHand::StruckSleeper(uint64 Blow)
{
	const UGloamHero* Hero = Sworn();
	if (!Hero || !GloamVows::Against(Hero->Data(), EGloamVowAct::Sleeper) || (Blow != 0 && Blow == BlowSeen)) { return; }
	BlowSeen = Blow;                                        // one blow among ten sleepers is one slip
	const int32 Before = GloamVows::Left(Hero->Data(), EGloamVowAct::Sleeper);
	if (Before <= 0) { Break(EGloamVowAct::Sleeper); return; }
	OwnHero()->Change([](FGloamHeroSave& Data) { GloamVows::Note(Data, EGloamVowAct::Sleeper); return false; });
	Say(Before > 1 ? FText::Format(LOCTEXT("Slept", "That one slept. It may happen {0}|plural(one=once,other=twice) more on this floor"), Before - 1)
		: LOCTEXT("SleptLast", "That one slept. The next one breaks your word"), GloamVowHandLocal::Amber);
}

void UGloamVowHand::WriteTime(UGloamHero& Hero)
{
	if (Unwritten <= 0.f) { return; }
	const float More = Unwritten;
	Unwritten = 0.f;
	Hero.Change([More](FGloamHeroSave& Data) { Data.Vows.Seconds += More; return false; });
}

void UGloamVowHand::FloorEntered(UGloamHero& Hero, const AGloamGameMode& Mode)
{
	const int32 Seed = Mode.GetFloorInfo().Seed;
	Hero.Change([Seed](FGloamHeroSave& Data) { GloamVows::Enter(Data, Seed); return false; });
	Unwritten = 0.f;
	Asked = Meant = EGloamVowAct::None;
	AskedLeft = 0.f;
	Stand = 0;
	bAtExit = false;
	bBelow = true;
	bFell = false;
	const float Left = GloamVows::SecondsLeft(Hero.Data());
	Told = 0;
	for (const float Line : GloamVowHandLocal::CandleTold) { Told += Left >= 0.f && Left <= Line ? 1 : 0; }
	if (Hero.Data().With != EGloamCompanion::None) { Break(EGloamVowAct::Friend); }
	if (bReminded) { return; }
	bReminded = true;
	for (const FGloamVowOath& Each : Hero.Data().Vows.Sworn)
	{
		if (const GloamVows::FVow* Row = GloamVows::Vow(Each.Vow)) { Say(FText::Format(LOCTEXT("Remember", "{0}. {1}"), Row->Name, Row->Price), GloamVowHandLocal::Amber); }
	}
}

void UGloamVowHand::FloorDone(UGloamHero& Hero, const AGloamGameMode& Mode)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	if (!GloamVows::WearsTheSame(Hero.Data())) { Break(EGloamVowAct::Change); }
	if (!Info.bBossFloor && GloamVows::Against(Hero.Data(), EGloamVowAct::Leave))
	{
		Look(Mode);                                         // he may have thought better of it and gone back to work
		if (StillToFall() > 0) { Break(EGloamVowAct::Leave); }
	}
	const int32 Floor = Info.Floor;
	const bool bBoss = Info.bBossFloor;
	Hero.Change([Floor, bBoss](FGloamHeroSave& Data) { GloamVows::FloorDone(Data, Floor, bBoss); return false; });
}

void UGloamVowHand::BossFell(UGloamHero& Hero, AGloamGameMode& Mode, const FGloamDeed& Deed)
{
	if (GloamVows::Against(Hero.Data(), EGloamVowAct::Chest)) { Mode.DropLoot(Deed.At, GloamVows::BossItems, 0.f, EGloamRarity::Etched); }
	const int32 Floor = Mode.GetFloorInfo().Floor;
	TArray<GloamVows::FEnd> Ends;
	Hero.Change([Floor, &Ends](FGloamHeroSave& Data) { Ends = GloamVows::BossFell(Data, Floor); return Ends.Num() > 0; });
	for (const GloamVows::FEnd& One : Ends)
	{
		const GloamVows::FVow* Row = GloamVows::Vow(One.Vow);
		if (!Row) { continue; }
		if (!One.bKept) { Say(FText::Format(LOCTEXT("BrokenAtEnd", "Your word is broken: {0}"), Row->Name), GloamVowHandLocal::Coral); continue; }
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Banner(LOCTEXT("Kept", "Your word is kept"), FText::Format(LOCTEXT("KeptUnder", "{0}. A knot in your cord, and thanks at the bell"), Row->Name)); }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::MasteryGained); }
	}
	for (const FGloamVowOath& Each : Hero.Data().Vows.Sworn)
	{
		if (const GloamVows::FVow* Row = GloamVows::Vow(Each.Vow)) { Say(FText::Format(LOCTEXT("GoesOn", "{0} holds on: {1}"), Row->Name, GloamVows::Progress(Hero.Data(), Each)), GloamVowHandLocal::Amber); }
	}
}

void UGloamVowHand::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	if (World != GetWorld()) { return; }
	UGloamHero* Hero = OwnHero();
	AGloamGameMode* Mode = Hero ? AGloamGameMode::Get(this) : nullptr;
	if (!Mode) { return; }
	const FGloamHeroSave& Data = Hero->Data();
	switch (Deed.What)
	{
	case EGloamDeed::FloorEntered: FloorEntered(*Hero, *Mode); break;
	case EGloamDeed::HarbourEntered:
		if (bBelow && !bFell) { Break(EGloamVowAct::Home); }
		bBelow = bFell = bReminded = false;
		break;
	case EGloamDeed::HeroFell: bFell = true; break;
	case EGloamDeed::FloorDone: FloorDone(*Hero, *Mode); break;
	case EGloamDeed::BossFell: BossFell(*Hero, *Mode, Deed); break;
	case EGloamDeed::TonicDrunk: if (Meant == EGloamVowAct::Tonic) { Break(Meant); } break;
	case EGloamDeed::ChestOpened: if (Meant == EGloamVowAct::Chest) { Break(Meant); } break;
	case EGloamDeed::Dodge:
		if (!GloamVows::Against(Data, EGloamVowAct::Dodge) || Mode->IsAtMooring()) { break; }
		if (GloamVows::Left(Data, EGloamVowAct::Dodge) <= 0) { Break(EGloamVowAct::Dodge); break; }
		Hero->Change([](FGloamHeroSave& Save) { GloamVows::Note(Save, EGloamVowAct::Dodge); return false; });
		break;
	case EGloamDeed::FoeFell:
		// Who falls in a side delve was none of this floor.
		if (!FGloamExtrasHand::IsInside(this)) { Hero->Change([](FGloamHeroSave& Save) { GloamVows::FoeFell(Save); return false; }); }
		if (AGloamWizard* Wizard = Deed.bElite && GloamVows::Against(Data, EGloamVowAct::Tonic) ? AGloamWizard::Find(this) : nullptr; Wizard && Wizard->IsUp())
		{
			Wizard->Heal(Wizard->GetMaxHealth() * GloamVows::MendShare);
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Glint, Wizard->GetActorLocation(), FVector::UpVector, 16, 180.f, 0.6f, 1.f, FLinearColor(1.f, 0.42f, 0.32f)); }
		}
		break;
	default: break;
	}
}

// ---------------------------------------------------------------- Each frame

int32 UGloamVowHand::StillToFall() const
{
	const UGloamHero* Hero = OwnHero();
	if (!Hero) { return 0; }
	static const FName FellHere(TEXT("Fell"));
	const int32 Fell = Hero->Data().Vows.Here.FindRef(FellHere);
	int32 Out = 0;
	while (Out < Stand && !GloamVows::MayLeave(Hero->Data(), Fell + Out, Stand - Out)) { ++Out; }
	return Out;
}

void UGloamVowHand::Look(const AGloamGameMode& Mode)
{
	Stand = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Each : Mode.GetFoes())
	{
		const AGloamFoe* Foe = Each.Get();
		Stand += Foe && GloamVowHandLocal::HasToFall(*Foe) ? 1 : 0;
	}
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	bAtExit = Wizard && !Info.bBossFloor && !FGloamExtrasHand::IsInside(this) && FVector::DistSquared2D(Wizard->GetActorLocation(), Info.CellToWorld(Info.Exit)) < FMath::Square(GloamVowHandLocal::ExitReach);
}

void UGloamVowHand::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (Hero != Bound.Get()) { Bind(Hero); }
	AskedAge += DeltaTime;
	AskedAgo += DeltaTime;
	AskedLeft = FMath::Max(AskedLeft - DeltaTime, 0.f);
	MeantLeft = FMath::Max(MeantLeft - DeltaTime, 0.f);
	if (MeantLeft <= 0.f && Meant != EGloamVowAct::Leave && Meant != EGloamVowAct::Home) { Meant = EGloamVowAct::None; }
	if (!Sworn()) { return; }
	Hero = OwnHero();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FGloamHeroSave& Data = Hero->Data();
	LookRest -= DeltaTime;
	if (LookRest <= 0.f)
	{
		LookRest = GloamVowHandLocal::LookEvery;
		if (GloamVows::Against(Data, EGloamVowAct::Leave)) { Look(*Mode); }
	}

	// The candle burns on the floor itself: not in front of a boss, not in a side delve, and not while he lies there.
	const GloamVows::FVow* Candle = GloamVows::Against(Data, EGloamVowAct::Time);
	const AGloamWizard* Wizard = Candle ? AGloamWizard::Find(this) : nullptr;
	if (!Wizard || !Wizard->IsUp() || Mode->GetFloorInfo().bBossFloor || Mode->GetFloorInfo().bPractice || FGloamExtrasHand::IsInside(this)) { return; }
	Unwritten += DeltaTime;
	if (Unwritten < 0.25f) { return; }
	WriteTime(*Hero);
	const float Left = GloamVows::SecondsLeft(Data);
	if (Left <= 0.f) { Break(EGloamVowAct::Time); return; }
	if (Told < static_cast<int32>(UE_ARRAY_COUNT(GloamVowHandLocal::CandleTold)) && Left <= GloamVowHandLocal::CandleTold[Told])
	{
		++Told;
		Say(FText::Format(LOCTEXT("Candle", "{0}: {1} seconds"), Candle->Warns, FMath::CeilToInt32(Left)), GloamVowHandLocal::Amber);
	}
}

FString UGloamVowHand::Describe() const
{
	const UGloamHero* Hero = OwnHero();
	if (!Hero) { return TEXT("no hero of one's own: vows sleep"); }
	const FGloamVowsSave& Save = Hero->Data().Vows;
	return FString::Printf(TEXT("deal %d, taken %d, knots %d, kept %d, broken %d, thanks %d. This floor: %.0f s, %d stand, %d have to fall, asked %d, meant %d%s%s"),
		Save.Deal, Save.Taken, Save.Knots, GloamVows::KeptInAll(Hero->Data()), Save.Broken, Save.Gifts.Num(), Save.Seconds, Stand, StillToFall(), static_cast<int32>(Asked), static_cast<int32>(Meant),
		bSameCoat ? TEXT("") : TEXT(", another coat"), bFell ? TEXT(", has fallen") : TEXT(""));
}

#undef LOCTEXT_NAMESPACE
