#include "World/GloamCrew.h"

#include "Gloamdelve.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Rules/GloamAshore.h"
#include "Rules/GloamCabin.h"
#include "Rules/GloamHappenings.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamHome.h"
#include "Ui/GloamHomePage.h"
#include "World/GloamBoxingRing.h"
#include "World/GloamHomeBelow.h"
#include "World/GloamHomeFigure.h"
#include "World/GloamOwnRoom.h"
#include "World/GloamUsable.h"

#define LOCTEXT_NAMESPACE "GloamCrew"

namespace GloamCrewLocal
{
	// X, Y and which way they look. Checked by Ahead/Paper/home/deck.py: on the deck, reachable, one press for one person, and the ring stays free.
	const FVector HouseSpots[] = { FVector(-870.0, 1130.0, 300.0), FVector(-300.0, 1130.0, 270.0), FVector(560.0, 1090.0, 240.0), FVector(1010.0, 560.0, 200.0), FVector(980.0, -330.0, 170.0), FVector(700.0, -900.0, 120.0) };
	const FVector GuestSpots[] = { FVector(200.0, -1180.0, 90.0), FVector(-110.0, -1330.0, 90.0), FVector(330.0, -760.0, 110.0) };
	const FVector AshoreSpots[] = { FVector(-1560.0, -1990.0, 60.0), FVector(-1990.0, -1330.0, 30.0), FVector(-1520.0, -1420.0, 45.0) };
	const FVector RingAt[] = { FVector(-900.0, -450.0, 0.0) };

	constexpr double Hear = 330.0;
	constexpr float BetweenLines = 6.f;
	const FLinearColor Amber(1.f, 0.58f, 0.22f);
	const FLinearColor Teal(0.05f, 0.75f, 0.62f);
}

int32 GloamCrew::PlacesFor(EKind Kind)
{
	using namespace GloamCrewLocal;
	return Kind == EKind::House ? UE_ARRAY_COUNT(HouseSpots) : Kind == EKind::Guest ? UE_ARRAY_COUNT(GuestSpots) : UE_ARRAY_COUNT(AshoreSpots);
}

GloamCrew::FPlace GloamCrew::PlaceOf(EKind Kind, int32 Index)
{
	using namespace GloamCrewLocal;
	const FVector* All = Kind == EKind::House ? HouseSpots : Kind == EKind::Guest ? GuestSpots : AshoreSpots;
	const FVector One = All[FMath::Clamp(Index, 0, PlacesFor(Kind) - 1)];
	FPlace Out;
	Out.At = FVector(One.X, One.Y, 0.0);
	Out.Yaw = static_cast<float>(One.Z);
	return Out;
}

FVector GloamCrew::RingMiddle() { return GloamCrewLocal::RingAt[0]; }

AGloamCrew::AGloamCrew()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Base")));
}

AGloamCrew* AGloamCrew::Find(const UObject* WorldContext)
{
	const AGloamGameMode* Delve = AGloamGameMode::Get(WorldContext);
	if (!Delve || !Delve->IsAtMooring()) { return nullptr; }
	TActorIterator<AGloamCrew> It(Delve->GetWorld());
	return It ? *It : nullptr;
}

void AGloamCrew::Open(AGloamGameMode* InMode, AGloamMooring* Mooring)
{
	UGloamHero* Hero = UGloamHomeBelow::HeroWithHouse(InMode);
	if (!Hero || !InMode->GetWorld()) { return; }
	AGloamCrew* Crew = InMode->GetWorld()->SpawnActor<AGloamCrew>();
	if (!Crew) { return; }
	Crew->Mode = InMode;
	// Once in a visit. The rule itself remembers which visit it was, so loading again does not fill the net twice.
	Hero->Change([Crew](FGloamHeroSave& Data)
	{
		const int32 Before = Data.Home.Visit;
		Crew->Loud = GloamHome::CameHome(Data);
		return Data.Home.Visit != Before;
	});
	Crew->Room = AGloamOwnRoom::Open(InMode);
	Crew->Fill();
}

void AGloamCrew::Drop(FStand& One)
{
	FGloamHomeHand::Leave(*Mode, GloamCrew::PlaceOf(One.Kind, One.Place).At);
	if (AGloamUsable* Thing = One.Talk.Get()) { FGloamHomeHand::Forget(*Mode, Thing); }
	if (AGloamHomeFigure* Figure = One.Figure.Get()) { Figure->SetSolid(false); Figure->Fade(0.8f); }
}

void AGloamCrew::Add(GloamCrew::EKind Kind, FName Id, const FGuid& Hero)
{
	using namespace GloamCrew;
	// The first place of his kind where nobody stands, so that nobody moves because somebody else went.
	int32 Free = INDEX_NONE;
	for (int32 Index = 0; Index < PlacesFor(Kind) && Free == INDEX_NONE; ++Index)
	{
		if (!Stands.ContainsByPredicate([Kind, Index](const FStand& Each) { return Each.Kind == Kind && Each.Place == Index; })) { Free = Index; }
	}
	if (Free == INDEX_NONE) { return; }
	const FPlace Place = PlaceOf(Kind, Free);
	AGloamHomeFigure* Figure = AGloamHomeFigure::Stand(GetWorld(), Place.At, Place.Yaw);
	AGloamUsable* Talk = FGloamHomeHand::Place(*Mode, EGloamUsable::Folk, Place.At);
	if (!Figure || !Talk) { return; }
	FGloamHomeHand::Stand(*Mode, Place.At, 34.f);
	FStand& One = Stands.AddDefaulted_GetRef();
	One.Kind = Kind;
	One.Id = Id;
	One.Hero = Hero;
	One.Place = Free;
	One.Figure = Figure;
	One.Talk = Talk;
	Talk->SetReach(210.f);
	Talk->OnUsed.BindUObject(this, &AGloamCrew::OnTalk, Id, Hero);
	if (Kind == EKind::Ashore)
	{
		if (const FGloamAshore* Row = GloamAshore::Find(UGloamHarbour::Get(this)->Data().Ashore, Hero)) { Figure->BeHero(Row->HeroName, GloamAshore::ClassOf(*Row), Row->Level); }
	}
	else { Figure->BePerson(Id); }
	Talk->SetVerb(FText::Format(LOCTEXT("VerbTalk", "Talk to {0}"), Figure->GetFullName()));
	if (Kind == EKind::Guest) { Figure->Note(LOCTEXT("AsksBed", "asks for a bed")); }
}

void AGloamCrew::Fill()
{
	using namespace GloamCrew;
	const UGloamHero* Hero = UGloamHomeBelow::HeroWithHouse(this);
	if (!Hero || !Mode) { return; }
	const FGloamHeroSave& Data = Hero->Data();
	const TArray<FName> House = GloamHome::Those(Data, GloamHome::LivesHere);
	const TArray<FName> Guests = GloamHome::Those(Data, GloamHome::Waits);
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	TArray<FGuid> Ashore;
	if (Harbour) { for (const FGloamAshore& One : Harbour->Data().Ashore) { if (One.Id != Data.Id) { Ashore.Add(One.Id); } } }

	for (int32 Index = Stands.Num() - 1; Index >= 0; --Index)
	{
		FStand& One = Stands[Index];
		const bool bRight = One.Kind == EKind::House ? House.Contains(One.Id) : One.Kind == EKind::Guest ? Guests.Contains(One.Id) : Ashore.Contains(One.Hero);
		if (bRight && One.Figure.IsValid()) { continue; }
		Drop(One);
		Stands.RemoveAt(Index);
	}
	const auto Stand = [this](EKind Kind, FName Id, const FGuid& Whom)
	{
		if (!Stands.ContainsByPredicate([Kind, Id, &Whom](const FStand& Each) { return Each.Kind == Kind && Each.Id == Id && Each.Hero == Whom; })) { Add(Kind, Id, Whom); }
	};
	for (const FName& Id : House) { Stand(EKind::House, Id, FGuid()); }
	for (const FName& Id : Guests) { Stand(EKind::Guest, Id, FGuid()); }
	for (const FGuid& Id : Ashore) { Stand(EKind::Ashore, NAME_None, Id); }
	for (const FStand& One : Stands)
	{
		const FGloamHomePerson* State = One.Kind == EKind::House ? GloamHome::StateOf(Data, One.Id) : nullptr;
		if (State && One.Figure.IsValid()) { One.Figure->Note(State->bWarned ? LOCTEXT("Packs", "has packed") : FText::GetEmpty()); }
	}
}

void AGloamCrew::Refresh()
{
	Fill();
	if (!Room) { Room = AGloamOwnRoom::Open(Mode); }
	else { Room->Refresh(); }
}

AGloamHomeFigure* AGloamCrew::FigureOf(FName Id) const
{
	const FStand* One = Stands.FindByPredicate([Id](const FStand& Each) { return Each.Id == Id && Each.Kind != GloamCrew::EKind::Ashore; });
	return One ? One->Figure.Get() : nullptr;
}

void AGloamCrew::Speak(FStand& One)
{
	UGloamHero* Hero = UGloamHomeBelow::HeroWithHouse(this);
	AGloamHomeFigure* Figure = One.Figure.Get();
	if (!Hero || !Figure) { return; }
	One.bSpoken = true;
	SpeakIn = GloamCrewLocal::BetweenLines;
	if (One.Kind == GloamCrew::EKind::Ashore)
	{
		const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
		const FGloamAshore* Row = Harbour ? GloamAshore::Find(Harbour->Data().Ashore, One.Hero) : nullptr;
		if (Row) { Figure->Say(GloamAshore::Line(*Row, GloamHome::Dice(Hero->Data(), TEXT("AshoreLine"), Hero->Data().MooringVisits, One.Place)), Row->Class); }
		return;
	}
	if (One.Kind == GloamCrew::EKind::Guest) { Figure->Say(GloamHome::Line(One.Id, GloamHome::ELine::Ask)); return; }
	FText Line;
	const FName Id = One.Id;
	Hero->Change([&Line, Id](FGloamHeroSave& Data) { Line = GloamHome::NextLine(Data, Id); return !Line.IsEmpty(); });
	Figure->Say(Line);
}

void AGloamCrew::OnTalk(AGloamUsable* Thing, AGloamWizard* Wizard, FName Id, FGuid Hero)
{
	if (Ring) { return; }                                   // in the middle of a bout
	if (FStand* One = Stands.FindByPredicate([Thing](const FStand& Each) { return Each.Talk.Get() == Thing; }); One && !One->bSpoken) { Speak(*One); }
	if (Hero.IsValid()) { GloamHomePage::Open(this, GloamHomePage::ETab::Ashore, NAME_None); }
	else { GloamHomePage::Open(this, GloamHomePage::ETab::People, Id); }
}

void AGloamCrew::TellNews()
{
	using namespace GloamCrewLocal;
	const UGloamHero* Hero = UGloamHomeBelow::HeroWithHouse(this);
	UGloamUi* Ui = UGloamUi::Get(this);
	if (!Hero || !Ui) { return; }
	const FGloamHeroSave& Data = Hero->Data();
	// At most three lines, the most urgent first: a hero who comes home wants to look round and not to read.
	TArray<TPair<FText, FLinearColor>> Lines;
	for (const FName& Id : GloamHome::Those(Data, GloamHome::LivesHere))
	{
		const FGloamHomePerson* State = GloamHome::StateOf(Data, Id);
		if (State && State->bWarned) { Lines.Emplace(FText::Format(LOCTEXT("NewsWarn", "{0} has packed. The next descent decides"), GloamHome::Find(Id)->Name), FLinearColor(1.f, 0.25f, 0.2f)); }
	}
	if (GloamHappenings::Now(Data)) { Lines.Emplace(LOCTEXT("NewsHappened", "Something has happened at home. Ask anybody of the house, or open your room"), Amber); }
	const int32 Guests = GloamHome::Those(Data, GloamHome::Waits).Num();
	if (Guests > 0) { Lines.Emplace(FText::Format(LOCTEXT("NewsGuest", "{0} {0}|plural(one=guest asks,other=guests ask) for a bed"), Guests), Amber); }
	if (const int32 Letters = GloamHome::Unread(Data); Letters > 0) { Lines.Emplace(FText::Format(LOCTEXT("NewsLetter", "{0} {0}|plural(one=letter lies,other=letters lie) on your bed"), Letters), Teal); }
	if (Loud.Contains(FName(TEXT("Net")))) { Lines.Emplace(LOCTEXT("NewsNet", "Tam's net was not empty"), Teal); }
	if (Room && GloamCabin::Unpicked(Data) > 0) { Lines.Emplace(LOCTEXT("NewsRoom", "Your room asks what you want for the next descent"), Amber); }
	for (int32 Index = 0; Index < FMath::Min(3, Lines.Num()); ++Index) { Ui->Toast(Lines[Index].Key, Lines[Index].Value); }
}

bool AGloamCrew::Box(bool bHard)
{
	UGloamHero* Hero = UGloamHomeBelow::HeroWithHouse(this);
	FStand* Bo = Stands.FindByPredicate([](const FStand& Each) { return Each.Id == FName(TEXT("Bo")) && Each.Kind == GloamCrew::EKind::House; });
	if (!Hero || !Bo || !Bo->Figure.IsValid() || Ring || !Hero->Change([bHard](FGloamHeroSave& Data) { return GloamHome::BeginBout(Data, bHard); })) { return false; }
	// His place is empty meanwhile; everybody else keeps still, so that the one press belongs to the bout.
	FGloamHomeHand::Leave(*Mode, GloamCrew::PlaceOf(Bo->Kind, Bo->Place).At);
	for (const FStand& One : Stands) { if (One.Talk.IsValid()) { One.Talk->SetReady(false); } }
	Ring = GetWorld()->SpawnActor<AGloamBoxingRing>();
	if (!Ring) { BoutOver(); return false; }
	Ring->OnOver.BindUObject(this, &AGloamCrew::BoutOver);
	Ring->Begin(*Mode, *Bo->Figure, bHard, GloamHome::Dice(Hero->Data(), TEXT("BoutPlan"), Hero->Data().Home.Descent));
	return true;
}

void AGloamCrew::BoutOver()
{
	Ring = nullptr;
	for (const FStand& One : Stands)
	{
		if (One.Talk.IsValid()) { One.Talk->SetReady(true); }
		if (One.Id != FName(TEXT("Bo")) || !One.Figure.IsValid()) { continue; }
		const GloamCrew::FPlace Place = GloamCrew::PlaceOf(One.Kind, One.Place);
		FGloamHomeHand::Stand(*Mode, Place.At, 34.f);
		One.Figure->PutAt(Place.At, Place.Yaw);
	}
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
}

void AGloamCrew::SayAll() { Parade = 0; SpeakIn = 0.f; }

void AGloamCrew::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const UGloamUi* Ui = UGloamUi::Get(this);
	if (!Mode || !Hero || !Mode->IsFloorReady() || (Ui && Ui->GetScreen() != EGloamScreen::None)) { return; }
	if (!bNewsTold && (NewsIn -= DeltaTime) <= 0.f) { bNewsTold = true; TellNews(); }
	if (Ring || (SpeakIn -= DeltaTime) > 0.f) { return; }
	SpeakIn = 0.25f;
	if (Parade != INDEX_NONE)
	{
		if (!Stands.IsValidIndex(Parade)) { Parade = INDEX_NONE; return; }
		Speak(Stands[Parade++]);
		return;
	}
	for (FStand& One : Stands)
	{
		if (One.bSpoken || !One.Figure.IsValid() || FVector::DistSquared2D(One.Figure->GetActorLocation(), Hero->GetActorLocation()) > FMath::Square(GloamCrewLocal::Hear)) { continue; }
		Speak(One);
		break;
	}
}

#undef LOCTEXT_NAMESPACE
