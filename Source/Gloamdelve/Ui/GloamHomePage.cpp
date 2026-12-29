#include "Ui/GloamHomePage.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamAshore.h"
#include "Rules/GloamAshorePass.h"
#include "Rules/GloamCabin.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamHappenings.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamParts.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamWords.h"
#include "World/GloamCrew.h"
#include "World/GloamHomeBelow.h"
#include "World/GloamRoadPick.h"

namespace GloamHomePageLocal
{
	using namespace GloamStyle;

	constexpr float LeftX = 48.f;
	constexpr float LeftWide = 560.f;
	constexpr float RightX = 640.f;
	constexpr float RightWide = 1232.f;
	constexpr float Top = 122.f;
	constexpr float Bottom = 990.f;
	constexpr float RowStep = 78.f;
	constexpr float ActStep = 78.f;
	constexpr float ActsHigh = 5.f * ActStep;                       // five of them in sight
	constexpr float HoldLong = 0.6f;

	enum ERow : int32 { House, Guest, Away, Today, Past, Place, Wall, Trophy, Letter, OneAshore, Settle };

	GloamHomePage::ETab LookTab = GloamHomePage::ETab::People;
	FName LookWho;

	const TCHAR* TabName(GloamHomePage::ETab Tab)
	{
		static const TCHAR* const Names[] = { TEXT("The house"), TEXT("What happened"), TEXT("Your room"), TEXT("Letters"), TEXT("Ashore") };
		static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(GloamHomePage::ETab::Count), "one name for each tab");
		return Names[static_cast<int32>(Tab)];
	}
	FString Str(const FText& Words) { return Words.ToString(); }
	FString OfStep(const FGloamHomePerson* State) { return State ? Str(GloamHome::StepName(State->Step)) : FString(); }
	FString PartWords(const FGloamHeroSave& Data, EGloamPart Part) { return FString::Printf(TEXT("%s (you have %d)"), *Str(GloamParts::Name(Part)), GloamParts::Have(Data, Part)); }
	bool MayTrade(EGloamPart Part) { const GloamParts::EGroup Group = GloamParts::GroupOf(Part); return Group == GloamParts::EGroup::Region || Group == GloamParts::EGroup::Foe; }
	// The beginning of a story for the list, cut between two words.
	FString Begins(const FString& Story)
	{
		FString Out = Story.Left(38);
		int32 Gap = INDEX_NONE;
		if (Story.Len() > 38 && Out.FindLastChar(TEXT(' '), Gap)) { Out = Out.Left(Gap); }
		return Out + TEXT(" ...");
	}
	FString Large(const FString& Words) { return Words.Left(1).ToUpper() + Words.Mid(1); }
	int32 StepFloor(const FGloamHeroSave& Data, int32 Step) { return (FMath::Max(1, Data.CurrentFloor) - 1) / GloamConst::BossEvery * GloamConst::BossEvery + Step; }
}

void GloamHomePage::Look(ETab Tab, FName Who)
{
	GloamHomePageLocal::LookTab = Tab;
	GloamHomePageLocal::LookWho = Who;
}

void GloamHomePage::Open(const UObject* WorldContext, ETab Tab, FName Who)
{
	Look(Tab, Who);
	if (UGloamUi* Ui = UGloamUi::Get(WorldContext)) { Ui->OpenScreen(EGloamScreen::Home); }
}

// ---------------------------------------------------------------- What it shows

void UGloamHomePage::Opened()
{
	Tab = GloamHomePageLocal::LookTab < ETab::Count ? GloamHomePageLocal::LookTab : ETab::People;
	At = 0;
	bChoosing = false;
	bChanged = false;
	Rebuild();
	if (!GloamHomePageLocal::LookWho.IsNone())
	{
		const int32 Found = Rows.IndexOfByPredicate([](const FRow& Row) { return Row.Id == GloamHomePageLocal::LookWho; });
		if (Found != INDEX_NONE) { At = Found; BuildSheet(); }
	}
}

void UGloamHomePage::Closing()
{
	if (bChanged) { if (UGloamGameInstance* Life = Game()) { Life->SaveHero(false); } }
	bChanged = false;
	if (AGloamCrew* Crew = AGloamCrew::Find(Host)) { Crew->Refresh(); }
}

int32 UGloamHomePage::FirstFocus() const { return Rows.Num() > 0 ? RowBase + At : Shown().Num() > 0 ? ActBase : 0; }

void UGloamHomePage::Tell(const FString& Words, const FLinearColor& Colour, float Size, bool bBold)
{
	if (Words.IsEmpty()) { return; }
	FLine& One = Lines.AddDefaulted_GetRef();
	One.Words = Words;
	One.Colour = Colour;
	One.Size = Size;
	One.bBold = bBold;
}

void UGloamHomePage::Add(const FString& Label, const FString& Under, TFunction<void()> Deed, bool bOn, const FString& Why, float Hold)
{
	FAct& One = Acts.AddDefaulted_GetRef();
	One.Label = Label;
	One.Under = Under;
	One.Why = Why;
	One.bOn = bOn;
	One.Hold = Hold;
	One.Do = MoveTemp(Deed);
}

void UGloamHomePage::Rebuild()
{
	Rows.Reset();
	const UGloamHero* Who = UGloamHomeBelow::HeroWithHouse(Host);
	if (Who) { BuildRows(*Who); }
	At = FMath::Clamp(At, 0, FMath::Max(0, Rows.Num() - 1));
	BuildSheet();
}

void UGloamHomePage::BuildRows(const UGloamHero& Who)
{
	using namespace GloamHomePageLocal;
	const FGloamHeroSave& Data = Who.Data();
	const auto Row = [this](int32 Kind, FName Id, const FString& Label, const FString& Under, const FLinearColor& Mark = FLinearColor::Transparent, int32 Index = INDEX_NONE)
	{
		FRow& One = Rows.AddDefaulted_GetRef();
		One.Kind = Kind;
		One.Id = Id;
		One.Label = Label;
		One.Under = Under;
		One.Mark = Mark;
		One.Index = Index;
	};
	const TArray<FName> Guests = GloamHome::Those(Data, GloamHome::Waits);
	const GloamHappenings::FRow* Event = GloamHappenings::Now(Data);
	const UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	Waiting[static_cast<int32>(ETab::People)] = Guests.Num();
	Waiting[static_cast<int32>(ETab::Happened)] = Event ? 1 : 0;
	Waiting[static_cast<int32>(ETab::Cabin)] = GloamCabin::HasCabin(Data) ? GloamCabin::Unpicked(Data) : 0;
	Waiting[static_cast<int32>(ETab::Letters)] = GloamHome::Unread(Data);
	Waiting[static_cast<int32>(ETab::Ashore)] = 0;
	switch (Tab)
	{
	case ETab::People:
		for (const FName& Id : Guests) { Row(Guest, Id, Str(GloamHome::Find(Id)->Name), TEXT("asks for a bed"), Amber); }
		for (const FName& Id : GloamHome::Those(Data, GloamHome::LivesHere))
		{
			const FGloamHomePerson* State = GloamHome::StateOf(Data, Id);
			Row(House, Id, Str(GloamHome::Find(Id)->Name), State->bWarned ? FString(TEXT("has packed")) : OfStep(State), State->bWarned ? Coral : FLinearColor::Transparent);
		}
		for (const FName& Id : GloamHome::Those(Data, GloamHome::Gone)) { Row(Away, Id, Str(GloamHome::Find(Id)->Name), TEXT("lives elsewhere now")); }
		break;
	case ETab::Happened:
		if (Event) { Row(Today, Event->Id, TEXT("Since you were away"), Event->Answers.Num() > 1 ? TEXT("they ask what you think") : TEXT("somebody wants to tell you"), Amber); }
		for (int32 Index = Data.Home.Past.Num() - 1; Index >= 0; --Index)
		{
			const GloamHappenings::FRow* Old = GloamHappenings::Find(Data.Home.Past[Index]);
			if (Old && Old != Event) { Row(Past, Old->Id, Begins(Str(Old->Story)), TEXT("some time ago")); }
		}
		break;
	case ETab::Cabin:
		if (!GloamCabin::HasCabin(Data)) { break; }
		for (int32 Index = 0; Index < GloamCabin::Places; ++Index)
		{
			const GloamCabin::FThing* Thing = Data.Home.Standing.IsValidIndex(Index) ? GloamCabin::Find(Data.Home.Standing[Index]) : nullptr;
			const bool bOpen = Thing && GloamCabin::MayPick(Data, Thing->Id) && GloamCabin::Picked(Data, Thing->Id).IsNone();
			Row(Place, Thing ? Thing->Id : FName(NAME_None), Thing ? Str(Thing->Name) : FString(TEXT("An empty place")), bOpen ? TEXT("asks what you want") : Thing ? TEXT("is ready") : TEXT("choose one of your things below"), bOpen ? Amber : FLinearColor::Transparent, Index);
		}
		for (const FName& Id : Data.Home.Things)
		{
			const GloamCabin::FThing* Thing = GloamCabin::Find(Id);
			if (Thing && !GloamCabin::Stands(Data, Id)) { Row(Wall, Id, Str(Thing->Name), TEXT("stands against the wall")); }
		}
		for (int32 Offset = 0; Offset < FMath::Max(1, Data.Home.Trophies.Num()); Offset += GloamCabin::RackSize)
		{
			const FString PageTitle = Offset == 0 ? FString(TEXT("On the wall")) : FString::Printf(TEXT("Trophy album, page %d"), Offset / GloamCabin::RackSize + 1);
			Row(Trophy, NAME_None, PageTitle, FString::Printf(TEXT("%d of %d trophies"), Data.Home.Trophies.Num(), GloamCabin::TrophyCount), FLinearColor::Transparent, Offset);
		}
		break;
	case ETab::Letters:
		for (int32 Index = Data.Home.Letters.Num() - 1; Index >= 0; --Index)
		{
			const FGloamHomeLetter& One = Data.Home.Letters[Index];
			const GloamHome::FPerson* Writer = GloamHome::Find(One.From);
			if (Writer) { Row(Letter, One.From, Str(Writer->Name), One.bRead ? TEXT("read") : TEXT("not opened yet"), One.bRead ? FLinearColor::Transparent : Teal, Index); }
		}
		break;
	default:
		if (!Harbour) { break; }
		for (const FGloamAshore& One : Harbour->Data().Ashore)
		{
			if (One.Id == Data.Id) { continue; }
			const bool bMay = GloamAshore::MayHelp(One, Data);
			Row(OneAshore, One.Class, One.HeroName, FString::Printf(TEXT("%s, level %d"), *GloamClassText::Word(GloamAshore::ClassOf(One)), One.Level), bMay ? Teal : FLinearColor::Transparent);
			Rows.Last().Hero = One.Id;
		}
		Row(Settle, NAME_None, FString::Printf(TEXT("%s stays ashore"), *Data.HeroName), TEXT("an end for a hero, and a help for the others"));
		break;
	}
}

void UGloamHomePage::BuildSheet()
{
	using namespace GloamHomePageLocal;
	Title.Reset();
	Beside.Reset();
	bHasStep = false;
	Lines.Reset();
	Acts.Reset();
	const UGloamHero* Who = UGloamHomeBelow::HeroWithHouse(Host);
	const FRow* Row = Chosen();
	if (!Who) { Title = TEXT("Not today"); Tell(TEXT("A hero who was lent for the daily floor has no house. Your own is as you left it."), Ink, 22.f); return; }
	const FGloamHeroSave& Data = Who->Data();
	if (!Row)
	{
		switch (Tab)
		{
		case ETab::People:
			Title = TEXT("Nobody yet");
			Tell(TEXT("Below there are people who cannot get home by themselves: locked in, lost, held for a debt, stuck. Whoever you help comes here and asks for a bed. There are six."), Ink, 22.f);
			Tell(TEXT("Each of them does one thing for you, and a second one as soon as they like you well enough."), InkDim, 20.f);
			break;
		case ETab::Happened: Title = TEXT("All quiet"); Tell(TEXT("After every boss something will have happened here while you were away."), Ink, 22.f); break;
		case ETab::Cabin:    Title = TEXT("No room yet"); Tell(TEXT("Your own room comes with the first boss you fell. Three things can work in it, and there is a wall for trophies."), Ink, 22.f); break;
		case ETab::Letters:  Title = TEXT("No letters"); Tell(TEXT("Whoever moves on writes now and then. Some enclose something."), Ink, 22.f); break;
		default: break;
		}
		return;
	}
	switch (Row->Kind)
	{
	case House: case Guest: case Away: SheetOfPerson(Data, Row->Id); ActsOfPerson(Data, Row->Id); break;
	case Today: case Past:             SheetOfHappening(Data, *Row); break;
	case Place: case Wall: case Trophy: SheetOfCabin(Data, *Row); break;
	case Letter:                       SheetOfLetter(Data, *Row); break;
	default:                           SheetOfAshore(Data, *Row); break;
	}
}

// ---------------------------------------------------------------- Doing things

bool UGloamHomePage::Do(TFunctionRef<bool(FGloamHeroSave&)> Edit, EGloamCue Sound, const FString& Told)
{
	UGloamHero* Who = UGloamHomeBelow::HeroWithHouse(Host);
	if (!Who || !Who->Change(Edit)) { Deny(TEXT("That does not work now.")); return false; }
	bChanged = true;
	Cue(Sound);
	if (!Told.IsEmpty()) { Say(Told, GloamStyle::Teal); }
	return true;
}

void UGloamHomePage::AfterDeed()
{
	const int32 Had = FocusNow();
	const FRow Before = Chosen() ? *Chosen() : FRow();
	Rebuild();
	// Who was chosen stays chosen, wherever he stands in the list now. A place of the cabin is a place, whatever stands on it.
	if (Before.Kind != GloamHomePageLocal::Place)
	{
		const int32 Found = Rows.IndexOfByPredicate([&Before](const FRow& Row) { return Row.Id == Before.Id && Row.Hero == Before.Hero && (Before.Id.IsNone() ? Row.Kind == Before.Kind : true) && (Before.Kind != GloamHomePageLocal::Letter || Row.Index == Before.Index); });
		if (Found != INDEX_NONE && Found != At) { At = Found; BuildSheet(); }
	}
	int32 Next = RowBase + At;
	if (Had >= ActBase && Shown().Num() > 0) { Next = FMath::Clamp(Had, ActBase, ActBase + Shown().Num() - 1); }
	bShowFocus = true;
	if (Host) { Host->Turned(Next); }
}

void UGloamHomePage::Choose(const FString& InTitle, TArray<FAct> List)
{
	if (List.Num() == 0) { Deny(TEXT("You carry nothing that fits.")); return; }
	Choices = MoveTemp(List);
	ChoiceTitle = InTitle;
	bChoosing = true;
	ActScroll = FGloamScroll();
	bShowFocus = true;
	Cue(EGloamCue::UiAccept);
	if (Host) { Host->Turned(ActBase); }
}

void UGloamHomePage::ChooseItem(const FString& InTitle, TFunction<FAct(int32 Cell)> Offer)
{
	const UGloamHero* Who = Hero();
	TArray<FAct> List;
	for (int32 Cell = 0; Who && Cell < Who->Data().Pack.Num(); ++Cell)
	{
		if (!Who->Data().Pack[Cell].IsValid()) { continue; }
		FAct One = Offer(Cell);
		if (One.Do) { List.Add(MoveTemp(One)); }
	}
	Choose(InTitle, MoveTemp(List));
}

void UGloamHomePage::ChooseLineOf(int32 Cell)
{
	const UGloamHero* Who = Hero();
	if (!Who || !Who->Data().Pack.IsValidIndex(Cell)) { return; }
	const FGloamItem& Item = Who->Data().Pack[Cell];
	TArray<FAct> List;
	for (int32 Index = 0; Index < Item.Affixes.Num(); ++Index)
	{
		const int32 Price = GloamHome::LinesPrice(Who->Data(), Cell, Index);
		FAct& One = List.AddDefaulted_GetRef();
		One.Label = GloamRules::StatLineFor(Item.Affixes[Index], Who->HeroClass()).ToString();
		One.Under = FString::Printf(TEXT("%s: she lays two others beside it"), *GloamWords::Filings(Price));
		One.bOn = Price > 0 && Who->Data().Filings >= Price;
		One.Why = TEXT("You have not enough filings.");
		One.Hold = GloamHomePageLocal::HoldLong;
		One.Do = [this, Cell, Index]()
		{
			if (Do([Cell, Index](FGloamHeroSave& Data) { return GloamHome::LayLines(Data, Cell, Index); }, EGloamCue::Filings)) { ChooseLaidLine(); }
		};
	}
	Choose(FString::Printf(TEXT("%s: which line?"), *GloamHeroParts::NameOf(Item)), MoveTemp(List));
}

void UGloamHomePage::ChooseLaidLine()
{
	const UGloamHero* Who = Hero();
	if (!Who || GloamHome::LinesItem(Who->Data()) == INDEX_NONE) { return; }
	TArray<FAct> List;
	for (int32 Which = 0; Which < 3; ++Which)
	{
		FAct& One = List.AddDefaulted_GetRef();
		One.Label = GloamRules::StatLineFor(GloamHome::LineOffer(Who->Data(), Which), Who->HeroClass()).ToString();
		One.Under = Which == 0 ? TEXT("keep the old one") : TEXT("take this one");
		One.Do = [this, Which]() { Do([Which](FGloamHeroSave& Data) { return GloamHome::ChooseLine(Data, Which); }, EGloamCue::LensSet); };
	}
	Choose(TEXT("Three lines lie on the table"), MoveTemp(List));
}

void UGloamHomePage::ChooseTradeFor(EGloamPart Given)
{
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	const int32 Price = GloamHome::TradePrice(Who->Data());
	TArray<FAct> List;
	for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
	{
		const EGloamPart To = static_cast<EGloamPart>(Index);
		if (To == Given || !GloamHomePageLocal::MayTrade(To)) { continue; }
		FAct& One = List.AddDefaulted_GetRef();
		One.Label = GloamHomePageLocal::PartWords(Who->Data(), To);
		One.Under = FString::Printf(TEXT("one, for %d of %s"), Price, *GloamParts::Name(Given).ToString());
		One.Do = [this, Given, To]() { if (Do([Given, To](FGloamHeroSave& Data) { return GloamHome::Trade(Data, Given, To); }, EGloamCue::Filings)) { const UGloamHero* Still = Hero(); if (Still && GloamParts::Have(Still->Data(), Given) >= GloamHome::TradePrice(Still->Data())) { ChooseTradeFor(Given); } } };
	}
	Choose(TEXT("What do you want for it?"), MoveTemp(List));
}

// ---------------------------------------------------------------- The house

void UGloamHomePage::SheetOfPerson(const FGloamHeroSave& Data, FName Id)
{
	using namespace GloamHomePageLocal;
	const GloamHome::FPerson* Row = GloamHome::Find(Id);
	const FGloamHomePerson* State = GloamHome::StateOf(Data, Id);
	if (!Row || !State) { return; }
	Title = Str(Row->Name);
	if (!Title.Contains(Str(Row->Trade))) { Title += TEXT(", ") + Str(Row->Trade); }        // not "Doctor Pallas Moor, doctor"
	if (State->Where == GloamHome::Waits) { Tell(Str(GloamHome::Line(Id, GloamHome::ELine::Ask)), Ink, 23.f); }
	else if (State->Where == GloamHome::Gone) { Tell(TEXT("Has moved on. Now and then there is a letter."), Ink, 22.f); }
	else
	{
		bHasStep = true;
		Liking = State->Step;
		Beside = OfStep(State);
		const FString Because = Str(GloamHome::WhyLine(*State));
		const FString Still = TEXT("Thinks no better and no worse of you than before.");
		Tell(State->bWarned ? Str(GloamHome::Line(Id, GloamHome::ELine::Warn)) : Because.IsEmpty() ? Still : Because, State->bWarned ? Coral : Ink, 22.f);
		if (State->bWarned && !Because.IsEmpty()) { Tell(Because, InkDim, 19.f); }
		// What it takes from here on is said, or a good descent without a step looks like a fault.
		Tell(Str(GloamHome::StepMeans(State->Step)), InkDim, 18.f);
	}
	// What the hero has seen them care about. The rest is to be found out.
	FString Likes, Hates;
	for (const FName& Word : State->Learned)
	{
		const GloamHome::FWord* Known = GloamHome::FindWord(Word);
		if (!Known) { continue; }
		const bool bLiked = Word == Row->Likes[0] || Word == Row->Likes[1] || Word == Row->Likes[2];
		FString& List = bLiked ? Likes : Hates;
		List += (List.IsEmpty() ? TEXT("") : TEXT(", ")) + Str(Known->Says);
	}
	if (!Likes.IsEmpty()) { Tell(TEXT("Likes: ") + Likes, Teal, 19.f); }
	if (!Hates.IsEmpty()) { Tell(TEXT("Cannot stand: ") + Hates, Coral, 19.f); }
	if (State->Where == GloamHome::LivesHere && State->Learned.Num() < 5) { Tell(FString::Printf(TEXT("You know %d of the 5 things that matter to them."), State->Learned.Num()), InkDim, 17.f); }
	for (int32 Which = 0; Which < 2; ++Which)
	{
		const FName Service = Row->Service[Which];
		const bool bHere = GloamHome::IsProvided(Service);
		const bool bOpen = GloamHome::IsOpen(Data, Service);
		if (!bHere) { continue; }                                   // belongs to a part of the game that is not there: nothing is promised
		const bool bUsed = bOpen && !GloamHome::IsReady(Data, Service);
		const bool bWarmer = Which == 1 && GloamHome::IsProvided(Row->Service[0]);          // else the second one comes in place of the first
		const FString State2 = bOpen ? (bUsed ? TEXT(" (done for now)") : TEXT("")) : bWarmer ? TEXT(" (from \"warm\" on)") : State->Where == GloamHome::LivesHere ? TEXT(" (not while they think so little of you)") : TEXT(" (with a bed)");
		Tell(FString::Printf(TEXT("%s: %s%s"), *Str(Row->Title[Which]), *Str(Row->Does[Which]), *State2), bOpen ? Amber : InkDim, 20.f, bOpen);
	}
	Tell(Str(Row->Custom), InkDim, 18.f);
	// Lune says it herself.
	const int32 Next = FMath::Max(1, Data.CurrentFloor);
	for (int32 Later = 0; Later < 2; ++Later)
	{
		if (Id != FName(TEXT("Lune")) || !GloamHome::IsOpen(Data, Later == 0 ? TEXT("TrueWord") : TEXT("TwoWords"))) { continue; }
		const TArray<FText> Said = UGloamHomeBelow::Truths(Data, Next + Later, 1);
		Tell(FString::Printf(TEXT("Floor %d: %s"), Next + Later, Said.Num() > 0 ? *Str(Said[0]) : TEXT("she only breathes. It is not settled yet where you go.")), Teal, 21.f, true);
	}
}

void UGloamHomePage::ActsOfPerson(const FGloamHeroSave& Data, FName Id)
{
	using namespace GloamHomePageLocal;
	const GloamHome::FPerson* Row = GloamHome::Find(Id);
	const FGloamHomePerson* State = GloamHome::StateOf(Data, Id);
	if (!Row || !State) { return; }
	const FString Name = Str(Row->Name);
	const auto Has = [Row](const TCHAR* Service) { return Row->Service[0] == FName(Service) || Row->Service[1] == FName(Service); };
	// It is paid for, so it can be chosen whatever she thinks of the hero by now, and even when she has gone.
	const bool bLaid = Has(TEXT("TwoLines")) && GloamHome::LinesItem(Data) != INDEX_NONE;
	if (bLaid) { Add(TEXT("Look at the two lines"), TEXT("Paid for already. Choose one, or keep the old"), [this]() { ChooseLaidLine(); }); }
	if (State->Where == GloamHome::Waits)
	{
		if (GloamHome::HasFreeBed(Data))
		{
			Add(TEXT("Give a bed"), FString::Printf(TEXT("%d of %d are taken"), GloamHome::Those(Data, GloamHome::LivesHere).Num(), GloamHome::BedsOf(Data)),
				[this, Id, Name]() { Do([Id](FGloamHeroSave& Now) { return GloamHome::TakeIn(Now, Id); }, EGloamCue::BountyDone, Name + TEXT(" lives here now")); });
		}
		else
		{
			Add(TEXT("Give a bed. Somebody else has to go"), TEXT("All beds are taken. Whoever goes, writes"), [this, Id, Name]()
			{
				const UGloamHero* Now = Hero();
				TArray<FAct> List;
				for (const FName& Other : Now ? GloamHome::Those(Now->Data(), GloamHome::LivesHere) : TArray<FName>())
				{
					FAct& One = List.AddDefaulted_GetRef();
					One.Label = Str(GloamHome::Find(Other)->Name) + TEXT(" goes");
					One.Under = OfStep(GloamHome::StateOf(Now->Data(), Other)) + TEXT(". ") + Str(GloamHome::Find(Other)->Title[0]) + TEXT(" goes too");
					One.Hold = HoldLong;
					One.Do = [this, Id, Other, Name]() { Do([Id, Other](FGloamHeroSave& Save) { return GloamHome::TakeIn(Save, Id, Other); }, EGloamCue::BountyDone, Name + TEXT(" lives here now")); };
				}
				Choose(TEXT("Who goes?"), MoveTemp(List));
			});
		}
		Add(TEXT("No bed"), TEXT("They find a place elsewhere, and write"), [this, Id, Name]() { Do([Id](FGloamHeroSave& Now) { return GloamHome::SendOn(Now, Id); }, EGloamCue::UiBack, Name + TEXT(" thanks you anyway")); }, true, FString(), HoldLong);
		return;
	}
	if (State->Where == GloamHome::Gone)
	{
		const bool bMay = GloamHome::MayComeBack(Data, Id);
		Add(TEXT("Ask them back"), TEXT("They wait here for a bed again"), [this, Id, Name]() { Do([Id](FGloamHeroSave& Now) { return GloamHome::AskBack(Now, Id); }, EGloamCue::UiAccept, Name + TEXT(" is on the way")); }, bMay, TEXT("Two descents later at the earliest, and never who left cold."));
		return;
	}

	// The services that are pressed. All others work by themselves, and their line in the sheet says so.
	const auto Ready = [&Data](const TCHAR* Service) { return GloamHome::IsReady(Data, Service); };
	const auto Open = [&Data](const TCHAR* Service) { return GloamHome::IsOpen(Data, Service); };
	const FString Once = TEXT("Again after the next boss.");

	if (Has(TEXT("SwapRoad")) && Open(TEXT("SwapRoad")))
	{
		Add(TEXT("Swap a road"), TEXT("Once a descent"), [this]()
		{
			const UGloamHero* Now = Hero();
			TArray<FAct> List;
			for (const EGloamRoad Road : Now ? Now->Data().Chart.Offers : TArray<EGloamRoad>())
			{
				const EGloamRoad New = GloamHome::RoadInstead(Now->Data(), Road);
				if (New == EGloamRoad::None) { continue; }
				FAct& One = List.AddDefaulted_GetRef();
				One.Label = FString::Printf(TEXT("%s instead of %s"), *Str(GloamChart::Name(New)), *Str(GloamChart::Name(Road)));
				One.Under = Str(GloamChart::Blurb(New));
				One.Do = [this, Road]() { Do([Road](FGloamHeroSave& Save) { if (!GloamHome::SwapRoad(Save, Road)) { return false; } GloamRoadPick::Prepare(Save); return true; }, EGloamCue::PageRustle, TEXT("It is on the chart")); };
			}
			Choose(TEXT("Which road goes?"), MoveTemp(List));
		}, GloamHome::CanSwapRoad(Data), Ready(TEXT("SwapRoad")) ? TEXT("No roads lie on the chart now. After a boss they do.") : *Once);
	}
	if (Has(TEXT("FreeStrike")) && Open(TEXT("FreeStrike")))
	{
		Add(TEXT("Strike out a contract"), TEXT("Another one comes, free, once a descent"), [this]()
		{
			const UGloamHero* Now = Hero();
			TArray<FAct> List;
			for (int32 Index = 0; Now && Index < Now->Data().Contracts.Num(); ++Index)
			{
				const FGloamContractState& Paper = Now->Data().Contracts[Index];
				if (Paper.Kind == EGloamContract::None || Paper.IsDone()) { continue; }
				FAct& One = List.AddDefaulted_GetRef();
				One.Label = GloamRules::ContractLine(Paper).ToString();
				One.Under = TEXT("strike this one out");
				One.Hold = HoldLong;
				One.Do = [this, Index]() { Do([Index](FGloamHeroSave& Save) { return GloamHome::StrikeContract(Save, Index); }, EGloamCue::PageRustle, TEXT("There is another in its place")); };
			}
			Choose(TEXT("Which contract goes?"), MoveTemp(List));
		}, Ready(TEXT("FreeStrike")), Once);
	}
	if (Has(TEXT("SecondStock")) && Open(TEXT("SecondStock")))
	{
		AGloamGameMode* Floor = Mode();
		Add(TEXT("Look behind the curtain"), TEXT("Marrow brings out other goods, once a visit"), [this]()
		{
			AGloamGameMode* Now = Mode();
			if (Now && Now->IsAtMooring() && Do([](FGloamHeroSave& Save) { return GloamHome::Use(Save, TEXT("SecondStock")); }, EGloamCue::TraderBell, TEXT("Other things lie on Marrow's stall"))) { FGloamHomeHand::OtherGoods(*Now); }
		}, Ready(TEXT("SecondStock")) && Floor && Floor->IsAtMooring(), TEXT("Once in each visit."));
	}
	if (Has(TEXT("Refund")) && Open(TEXT("Refund")))
	{
		const EGloamPart Part = GloamHome::FormPart(Data);
		Add(TEXT("Fill in the form"), Part == EGloamPart::None ? FString(TEXT("Once a descent")) : FString::Printf(TEXT("Five of %s"), *Str(GloamParts::Name(Part))),
			[this]() { Do([](FGloamHeroSave& Save) { return GloamHome::FillForm(Save) > 0; }, EGloamCue::PageRustle, TEXT("Stamped. Nobody has read it")); }, Part != EGloamPart::None, Once);
	}
	if (Has(TEXT("TwoLines")) && Open(TEXT("TwoLines")) && !bLaid)
	{
		Add(TEXT("A second look at a line"), TEXT("The price of Bram's re-roll, but you choose from three"), [this]()
		{
			ChooseItem(TEXT("Which thing?"), [this](int32 Cell)
			{
				FAct One;
				const UGloamHero* Now = Hero();
				const int32 Price = Now ? GloamHome::LinesPrice(Now->Data(), Cell, 0) : 0;
				if (Price <= 0) { return One; }
				One.Label = GloamHeroParts::NameOf(Now->Data().Pack[Cell]);
				One.Under = FString::Printf(TEXT("%s"), *GloamWords::Filings(Price));
				One.Do = [this, Cell]() { ChooseLineOf(Cell); };
				return One;
			});
		});
	}
	if (Has(TEXT("TrueValue")) && Open(TEXT("TrueValue")))
	{
		Add(TEXT("Sell one thing at its true price"), TEXT("Three times what Bram gives for it, once a descent"), [this]()
		{
			ChooseItem(TEXT("Which thing goes?"), [this](int32 Cell)
			{
				FAct One;
				const UGloamHero* Now = Hero();
				const int32 Price = Now ? GloamHome::DearPrice(Now->Data(), Cell) : 0;
				if (Price <= 0) { return One; }
				One.Label = GloamHeroParts::NameOf(Now->Data().Pack[Cell]);
				One.Under = FString::Printf(TEXT("+%s. It is gone then"), *GloamWords::Filings(Price));
				One.Hold = HoldLong;
				One.Do = [this, Cell, Price]() { Do([Cell](FGloamHeroSave& Save) { return GloamHome::SellDear(Save, Cell); }, EGloamCue::Filings, FString::Printf(TEXT("+%s"), *GloamWords::Filings(Price))); };
				return One;
			});
		}, Ready(TEXT("TrueValue")), Once);
	}
	if (Has(TEXT("Dish")) && Open(TEXT("Dish")))
	{
		for (const GloamHome::FDish& Dish : GloamHome::Dishes())
		{
			const FName Meal = Dish.Id;
			const bool bEaten = Data.Home.Dish == Meal;
			Add(Str(Dish.Name), Str(Dish.Does) + (bEaten ? TEXT(". That is what you had") : TEXT("")), [this, Meal, Say2 = Str(Dish.Name)]() { Do([Meal](FGloamHeroSave& Save) { return GloamHome::Cook(Save, Meal); }, EGloamCue::Tonic, Say2 + TEXT(", for this descent")); }, Ready(TEXT("Dish")), TEXT("One dish for each descent."));
		}
	}
	if (Has(TEXT("Scar")) && Open(TEXT("Scar")))
	{
		const auto Treat = [this](const FString& Heading, bool bHeal)
		{
			const UGloamHero* Now = Hero();
			TArray<FAct> List;
			for (const FGloamLifeScar& Each : Now ? Now->Data().Life.Scars : TArray<FGloamLifeScar>())
			{
				const FName Id2 = Each.Scar;
				const GloamLife::FScar* Scar = GloamLife::Scar(Id2);
				if (!Scar || (!bHeal && GloamLife::IsDeep(Now->Data(), Id2))) { continue; }
				FAct& One = List.AddDefaulted_GetRef();
				One.Label = Str(Scar->Name);
				One.Under = Str(Scar->Gift) + TEXT(". ") + Str(Scar->Price);
				One.Hold = HoldLong;
				One.Do = [this, Id2, bHeal, Which = Str(Scar->Name)]()
				{
					Do([Id2, bHeal](FGloamHeroSave& Save) { return (bHeal ? GloamLife::HealScar(Save, Id2) : GloamLife::DeepenScar(Save, Id2)) && GloamHome::Use(Save, TEXT("Scar")); },
						EGloamCue::Tonic, Which + (bHeal ? TEXT(" is gone") : TEXT(" means more now")));
				};
			}
			Choose(Heading, MoveTemp(List));
		};
		const bool bMay = GloamHome::MoreScars(Data) > 0 && Data.Life.Scars.Num() > 0;
		const bool bShallow = Data.Life.Scars.ContainsByPredicate([&Data](const FGloamLifeScar& One) { return !GloamLife::IsDeep(Data, One.Scar); });
		const FString Why = Data.Life.Scars.Num() == 0 ? FString(TEXT("You have no scar. She seems almost sorry.")) : Once;
		Add(TEXT("Have a scar taken away"), TEXT("What it gave goes too. One treatment a descent"), [Treat]() { Treat(TEXT("Which scar goes?"), true); }, bMay, Why);
		Add(TEXT("Have a scar opened again"), TEXT("What it gives and what it takes grow by half, for good"), [Treat]() { Treat(TEXT("Which scar shall mean more?"), false); }, bMay && bShallow, bMay ? FString(TEXT("All of them have been opened again already.")) : Why);
	}
	if (Has(TEXT("Trade")) && Open(TEXT("Trade")))
	{
		const int32 Price = GloamHome::TradePrice(Data);
		Add(FString::Printf(TEXT("Trade %d for one"), Price), TEXT("Parts of regions and foes. As often as you like"), [this, Price]()
		{
			const UGloamHero* Now = Hero();
			TArray<FAct> List;
			for (int32 Index = 1; Now && Index < GloamCount<EGloamPart>(); ++Index)
			{
				const EGloamPart Given = static_cast<EGloamPart>(Index);
				if (!MayTrade(Given) || GloamParts::Have(Now->Data(), Given) < Price) { continue; }
				FAct& One = List.AddDefaulted_GetRef();
				One.Label = PartWords(Now->Data(), Given);
				One.Under = FString::Printf(TEXT("give %d of these"), Price);
				One.Do = [this, Given]() { ChooseTradeFor(Given); };
			}
			Choose(TEXT("What do you give?"), MoveTemp(List));
		});
	}
	if (Has(TEXT("Bout")) && Open(TEXT("Bout")))
	{
		const auto Fight = [this](bool bHard)
		{
			AGloamCrew* Crew = AGloamCrew::Find(Host);
			UGloamUi* Screens = Ui();
			if (!Crew || !Screens) { Deny(TEXT("Only on the deck.")); return; }
			Cue(EGloamCue::UiAccept);
			Screens->CloseScreen();                                 // this page may be gone now: nothing of it is touched any more
			Crew->Box(bHard);
		};
		Add(TEXT("Three rounds"), TEXT("Nobody gets hurt. The prize is filings"), [Fight]() { Fight(false); }, Ready(TEXT("Bout")), Once);
		if (Open(TEXT("HardBout"))) { Add(TEXT("The long count"), TEXT("Harder, in place of the other. Filings and a lens"), [Fight]() { Fight(true); }, Ready(TEXT("Bout")), Once); }
	}
	if (Has(TEXT("Loan")) && Open(TEXT("Loan")))
	{
		const int32 Loan = GloamHome::LoanOf(Data);
		Add(TEXT("Borrow filings"), Loan > 0 ? FString::Printf(TEXT("+%s now, %s back after the next boss"), *Short(Loan), *Short(FMath::CeilToInt32(Loan * 1.2f))) : Data.Home.Owing > 0 ? FString::Printf(TEXT("You owe her %s"), *GloamWords::Filings(Data.Home.Owing)) : FString(TEXT("Once a descent")),
			[this, Loan]() { Do([](FGloamHeroSave& Save) { return GloamHome::Borrow(Save); }, EGloamCue::Filings, FString::Printf(TEXT("+%s"), *GloamWords::Filings(Loan))); }, Loan > 0, Data.Home.Owing > 0 ? FString(TEXT("First what you owe.")) : Once, HoldLong);
	}
	if (Has(TEXT("FreeRaise")) && Open(TEXT("FreeRaise")))
	{
		Add(TEXT("Raise one thing"), TEXT("To the deepest floor you have seen, free, once a descent"), [this]()
		{
			ChooseItem(TEXT("Which thing? Take off what you wear to have it raised"), [this](int32 Cell)
			{
				FAct One;
				const UGloamHero* Now = Hero();
				if (!Now || GloamRules::RaiseCost(Now->Data().Pack[Cell], FMath::Clamp(Now->Data().DeepestFloor, 1, 900)) <= 0) { return One; }
				One.Label = GloamHeroParts::NameOf(Now->Data().Pack[Cell]);
				One.Under = FString::Printf(TEXT("from level %d to %d"), Now->Data().Pack[Cell].ItemLevel, FMath::Clamp(Now->Data().DeepestFloor, 1, 900));
				One.Do = [this, Cell]() { Do([Cell](FGloamHeroSave& Save) { return GloamHome::RaiseFree(Save, Cell); }, EGloamCue::UiEquip, TEXT("Like new, she says. Better")); };
				return One;
			});
		}, Ready(TEXT("FreeRaise")), Once);
	}
	if (Has(TEXT("Gift")) && Open(TEXT("Gift")))
	{
		const TArray<GloamHome::FGift> Gifts = GloamHome::GiftsNow(Data);
		for (int32 Index = 0; Index < Gifts.Num(); ++Index)
		{
			Add(Str(Gifts[Index].Name), Gifts.Num() > 1 ? TEXT("Take this one. The other goes back into the pocket") : TEXT("Lies on your bed"),
				[this, Index]() { Do([Index](FGloamHeroSave& Save) { return GloamHome::TakeGift(Save, Index); }, EGloamCue::Pickup, TEXT("Thank you, small hands")); });
		}
	}
	Add(TEXT("Ask them to leave"), FString::Printf(TEXT("%s goes with them"), *Str(Row->Title[0])), [this, Id, Name]()
	{
		Ask(FString::Printf(TEXT("%s should go?"), *Name), TEXT("The bed is free then. Whoever does not go cold may be asked back after two descents."),
			{ { TEXT("Stay"), []() {} }, { TEXT("Go"), [this, Id, Name]() { if (Do([Id](FGloamHeroSave& Save) { return GloamHome::SendOn(Save, Id); }, EGloamCue::UiBack, Name + TEXT(" has gone"))) { AfterDeed(); } } } });
	});
}

// ---------------------------------------------------------------- What happened

void UGloamHomePage::SheetOfHappening(const FGloamHeroSave& Data, const FRow& Row)
{
	using namespace GloamHomePageLocal;
	const GloamHappenings::FRow* Event = GloamHappenings::Find(Row.Id);
	if (!Event) { return; }
	Title = Row.Kind == Today ? TEXT("Since you were away") : TEXT("Some time ago");
	Tell(Str(Event->Story), Ink, 26.f);
	if (Row.Kind != Today) { return; }
	for (int32 Index = 0; Index < Event->Answers.Num(); ++Index)
	{
		const GloamHappenings::FAnswer& Answer = Event->Answers[Index];
		Add(Str(Answer.Words), Str(GloamHappenings::WhatItDoes(Data, Answer)), [this, Index]() { Do([Index](FGloamHeroSave& Save) { return GloamHappenings::Answer(Save, Index); }, EGloamCue::BountyDone); },
			GloamHappenings::CanAnswer(Data, Index), TEXT("You have not got what it costs."));
	}
	if (Event->Answers.Num() > 1) { Add(TEXT("Let it be"), TEXT("Nothing is paid, and nothing comes of it"), [this]() { Do([](FGloamHeroSave& Save) { return GloamHappenings::Answer(Save, GloamHappenings::LetItBe); }, EGloamCue::UiBack); }); }
}

// ---------------------------------------------------------------- Your room

void UGloamHomePage::SheetOfCabin(const FGloamHeroSave& Data, const FRow& Row)
{
	using namespace GloamHomePageLocal;
	if (Row.Kind == Trophy)
	{
		Title = Row.Label;
		if (Data.Home.Trophies.Num() == 0) { Tell(TEXT("Nothing hangs there yet. When a boss has fallen, a piece of it lies there. Take it, and the least of your other finds stays behind."), Ink, 22.f); }
		for (int32 Offset = Row.Index; Offset < FMath::Min(Row.Index + GloamCabin::RackSize, Data.Home.Trophies.Num()); ++Offset)
		{
			Tell(Str(GloamCabin::TrophyName(Data.Home.Trophies[Data.Home.Trophies.Num() - 1 - Offset])), Amber, 21.f);
		}
		const int32 Next = GloamCabin::NextAt(Data);
		Tell(Next > 0 ? FString::Printf(TEXT("With %d trophies the next thing for your room comes."), Next) : FString(TEXT("You have everything that can stand in this room.")), InkDim, 19.f);
		return;
	}
	const GloamCabin::FThing* Thing = GloamCabin::Find(Row.Id);
	if (!Thing)
	{
		Title = TEXT("An empty place");
		Tell(TEXT("Three things can work here at a time. Each gives you one choice for the next descent. Choose one of those against the wall."), Ink, 22.f);
		return;
	}
	Title = Str(Thing->Name);
	Tell(Str(Thing->Asks) + (Str(Thing->Asks).EndsWith(TEXT(".")) ? TEXT("") : TEXT(".")), Ink, 24.f);
	if (Row.Kind == Place)
	{
		const FName Picked = GloamCabin::Picked(Data, Row.Id);
		const FName Id = Row.Id;
		const bool bMay = GloamCabin::MayPick(Data, Id);
		const bool bRadio = Id == FName(TEXT("Radio"));
		if (!bMay) { Tell(TEXT("It has done its part in this descent. After the next boss it asks again."), InkDim, 20.f); }
		if (bRadio && !Picked.IsNone())
		{
			const int32 Floor = StepFloor(Data, GloamCabin::FloorOf(Picked));
			const TArray<FText> Heard = UGloamHomeBelow::Truths(Data, Floor, 4);
			Tell(FString::Printf(TEXT("Floor %d:"), Floor), Amber, 21.f, true);
			if (Heard.Num() == 0) { Tell(TEXT("Only the sea. It is not settled yet where you go. Listen again when a road is chosen."), Ink, 21.f); }
			for (const FText& One : Heard) { Tell(Str(One), Teal, 21.f); }
		}
		for (const GloamCabin::FAnswer& Answer : Thing->Answers)
		{
			const FName What = Answer.Id;
			if (bRadio && !Picked.IsNone()) { break; }              // it speaks once
			Add(Large(Str(GloamCabin::AnswerText(Data, *Thing, Answer))), What == Picked ? TEXT("This is chosen") : TEXT(""), [this, Id, What]() { Do([Id, What](FGloamHeroSave& Save) { return GloamCabin::Pick(Save, Id, What); }, EGloamCue::LensSet); }, bMay && What != Picked, bMay ? TEXT("That is chosen already.") : TEXT("After the next boss."));
		}
		Add(TEXT("Put it against the wall"), TEXT("Its place is free then"), [this, Id]() { Do([Id](FGloamHeroSave& Save) { return GloamCabin::PutAway(Save, Id); }, EGloamCue::UiBack); }, bMay, TEXT("It stays until the next boss has fallen."));
		return;
	}
	for (int32 Index = 0; Index < GloamCabin::Places; ++Index)
	{
		const FName Id = Row.Id;
		const GloamCabin::FThing* There = Data.Home.Standing.IsValidIndex(Index) ? GloamCabin::Find(Data.Home.Standing[Index]) : nullptr;
		if (!There && Index > Data.Home.Standing.Num()) { break; }
		const bool bMay = !There || GloamCabin::MayPick(Data, There->Id);
		Add(There ? FString::Printf(TEXT("In place of: %s"), *Str(There->Name)) : FString(TEXT("Put it in the empty place")), There ? TEXT("That one goes against the wall") : TEXT(""),
			[this, Id, Index]() { Do([Id, Index](FGloamHeroSave& Save) { return GloamCabin::Stand(Save, Id, Index); }, EGloamCue::UiEquip); }, bMay, TEXT("That one stays until the next boss has fallen."));
	}
}

// ---------------------------------------------------------------- Letters

void UGloamHomePage::SheetOfLetter(const FGloamHeroSave& Data, const FRow& Row)
{
	using namespace GloamHomePageLocal;
	if (!Data.Home.Letters.IsValidIndex(Row.Index)) { return; }
	const FGloamHomeLetter& One = Data.Home.Letters[Row.Index];
	const GloamHome::FPerson* Writer = GloamHome::Find(One.From);
	if (!Writer) { return; }
	Title = FString::Printf(TEXT("From %s"), *Str(Writer->Name));
	if (One.bRead)
	{
		Tell(Str(GloamHome::Line(One.From, GloamHome::ELine::Letter, One.Line)), Ink, 26.f);
		return;
	}
	const int32 Index = Row.Index;
	const int32 Money = One.Filings;
	Tell(Money > 0 ? TEXT("It is heavier than paper.") : TEXT("The seal is a thumbprint."), InkDim, 22.f);
	Add(TEXT("Open it"), TEXT(""), [this, Index, Money]() { Do([Index](FGloamHeroSave& Save) { return GloamHome::ReadLetter(Save, Index); }, EGloamCue::PageRustle, Money > 0 ? FString::Printf(TEXT("+%s lay in it"), *GloamWords::Filings(Money)) : FString()); });
}

// ---------------------------------------------------------------- Ashore

void UGloamHomePage::SheetOfAshore(const FGloamHeroSave& Data, const FRow& Row)
{
	using namespace GloamHomePageLocal;
	UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	if (!Harbour) { return; }
	if (Row.Kind == Settle)
	{
		Title = FString::Printf(TEXT("%s stays ashore"), *Data.HeroName);
		FText Why;
		const bool bMay = GloamAshore::MaySettle(Harbour->Data().Ashore, Data, &Why);
		Tell(FString::Printf(TEXT("From level %d on a hero may stay up here for good, or for a while. All your other heroes meet them on the deck, and get one thing from them in every descent."), GloamAshore::LevelNeeded), Ink, 22.f);
		FGloamAshore Would;
		Would.Class = FName(*StaticEnum<EGloamHeroClass>()->GetNameStringByValue(static_cast<int64>(Data.HeroClass)));
		Tell(TEXT("This is what the others would get: ") + Str(GloamAshore::Offers(Would)), Amber, 21.f, true);
		Tell(TEXT("Nothing is lost. The hero keeps everything, and comes back as soon as you play them again."), InkDim, 20.f);
		if (!bMay) { Tell(Str(Why), Coral, 20.f); }
		Add(TEXT("Stay ashore"), TEXT("Leads to the title page"), [this]()
		{
			Ask(TEXT("Hang up the coat?"), TEXT("The hero lives on the deck of all your others until you play them again."), { { TEXT("Not yet"), []() {} }, { TEXT("Yes"), [this]()
			{
				UGloamHero* Now = Hero();
				UGloamHarbour* Port = UGloamHarbour::Get(Host);
				AGloamGameMode* Floor = Mode();
				if (!Now || !Port || !Floor || !Port->IsUsable()) { Deny(TEXT("The harbor's file cannot be written.")); return; }
				if (!Port->Change([Now](FGloamHarbourSave& All) { return GloamAshore::Settle(All.Ashore, Now->Data(), Now->Data().Life.Origin, GloamAshore::HabitToPass(Now->Data())); })) { Deny(); return; }
				Port->Flush(true);
				Cue(EGloamCue::ContractDone);
				Floor->ReturnToTitle();                             // writes the hero, and closes this page
			} } });
		}, bMay && Harbour->IsUsable(), bMay ? FString(TEXT("The harbor's file cannot be written.")) : Str(Why), HoldLong);
		return;
	}
	const FGloamAshore* One = GloamAshore::Find(Harbour->Data().Ashore, Row.Hero);
	if (!One) { return; }
	const FGuid Id = Row.Hero;
	Title = One->HeroName;
	Beside = FString::Printf(TEXT("level %d, floor %d"), One->Level, One->Deepest);
	Tell(Str(GloamAshore::Line(*One, GloamHome::Dice(Data, TEXT("AshoreLine"), Data.MooringVisits))), Ink, 23.f);
	Tell(Str(GloamAshore::Offers(*One)), Amber, 22.f, true);
	FText Why;
	const bool bMay = GloamAshore::MayHelp(*One, Data, &Why) && Harbour->IsUsable();
	Add(TEXT("Ask for it"), TEXT("Once in each of your descents"), [this, Id]()
	{
		UGloamHero* Now = Hero();
		UGloamHarbour* Port = UGloamHarbour::Get(Host);
		const FGloamAshore* Found = Port ? GloamAshore::Find(Port->Data().Ashore, Id) : nullptr;
		if (!Now || !Found) { Deny(); return; }
		// Worked out on a copy: the two files listen to each other, so neither is changed from inside the other.
		FGloamAshore Copy = *Found;
		FText Line;
		if (!Do([&Copy, &Line](FGloamHeroSave& Save) { return GloamAshore::Help(Copy, Save, Line); }, EGloamCue::BountyDone)) { return; }
		Port->Change([&Copy](FGloamHarbourSave& All)
		{
			for (FGloamAshore& Each : All.Ashore) { if (Each.Id == Copy.Id) { Each = Copy; return true; } }
			return false;
		});
		Say(Str(Line), Teal);
	}, bMay, Str(Why));
	Add(TEXT("They may go below again"), TEXT("The place on the deck is free then. The hero loses nothing"), [this, Id]()
	{
		UGloamHarbour* Port = UGloamHarbour::Get(Host);
		if (!Port || !Port->Change([Id](FGloamHarbourSave& All) { return GloamAshore::ComeBack(All.Ashore, Id); })) { Deny(); return; }
		Cue(EGloamCue::UiBack);
	}, Harbour->IsUsable(), TEXT("The harbor's file cannot be written."), HoldLong);
}

// ---------------------------------------------------------------- Presses

void UGloamHomePage::Go(ETab Next)
{
	Tab = Next;
	At = 0;
	bChoosing = false;
	RowScroll = FGloamScroll();
	ActScroll = FGloamScroll();
	bShowFocus = true;
	Rebuild();
	Cue(EGloamCue::PageRustle);
	if (Host) { Host->Turned(FirstFocus()); }
}

void UGloamHomePage::Press(EGloamKey Key)
{
	const int32 Count = static_cast<int32>(ETab::Count);
	if (Key == EGloamKey::Prev || Key == EGloamKey::Next) { Go(static_cast<ETab>((static_cast<int32>(Tab) + (Key == EGloamKey::Next ? 1 : Count - 1)) % Count)); }
}

void UGloamHomePage::Focused(int32 Id, bool bByPad)
{
	bShowFocus = bByPad;                                            // the mouse sees what it points at
	if (!Rows.IsValidIndex(Id - RowBase) || Id - RowBase == At) { return; }
	At = Id - RowBase;
	bChoosing = false;
	ActScroll = FGloamScroll();
	BuildSheet();
}

bool UGloamHomePage::Steer(int32 Id, EGloamKey Direction)
{
	// Up and down stay in their column, whatever stands beside it, and go round at its ends.
	const bool bUpDown = Direction == EGloamKey::Up || Direction == EGloamKey::Down;
	const int32 Way = Direction == EGloamKey::Up ? -1 : 1;
	if (bUpDown && Shown().IsValidIndex(Id - ActBase)) { SetFocus(ActBase + (Id - ActBase + Way + Shown().Num()) % Shown().Num()); return true; }
	if (bUpDown && Rows.IsValidIndex(Id - RowBase)) { SetFocus(RowBase + (Id - RowBase + Way + Rows.Num()) % Rows.Num()); return true; }
	if (Id >= ActBase && Id < GloamHotId::PromptBase)
	{
		if (Direction == EGloamKey::Left) { bChoosing = false; bShowFocus = true; SetFocus(Rows.Num() > 0 ? RowBase + At : Id); return true; }
		if (Direction == EGloamKey::Right) { return true; }
		return false;
	}
	if (Rows.IsValidIndex(Id - RowBase) && Direction == EGloamKey::Right) { if (Shown().Num() > 0) { SetFocus(ActBase); } return true; }
	return false;
}

void UGloamHomePage::Accept(int32 Id, bool bByPad)
{
	const int32 TabAt = Id - GloamHotId::TabBase;
	if (TabAt >= 0 && TabAt < static_cast<int32>(ETab::Count)) { Go(static_cast<ETab>(TabAt)); return; }
	if (Rows.IsValidIndex(Id - RowBase))
	{
		Focused(Id, bByPad);
		if (Shown().Num() > 0) { Cue(EGloamCue::UiAccept); SetFocus(ActBase); }
		return;
	}
	if (!Shown().IsValidIndex(Id - ActBase)) { return; }
	const FAct Act = Shown()[Id - ActBase];                         // a copy: the deed makes the list anew
	if (!Act.bOn || !Act.Do) { Deny(Act.Why); return; }
	const bool bWasChoosing = bChoosing;
	bChoosing = false;
	UGloamUi* Screens = Ui();
	const EGloamScreen Here = Screen;
	const TWeakObjectPtr<UGloamHost> Frame = Host;
	Act.Do();
	// Whatever has left this page may have taken it along: then nothing of it may be touched.
	if (!Frame.IsValid() || !Screens || Screens->GetScreen() != Here || bChoosing || Question.IsValid()) { return; }
	if (bWasChoosing) { ActScroll = FGloamScroll(); }
	AfterDeed();
}

void UGloamHomePage::Back()
{
	if (bChoosing) { bChoosing = false; ActScroll = FGloamScroll(); bShowFocus = true; Cue(EGloamCue::UiBack); if (Host) { Host->Turned(Acts.Num() > 0 ? ActBase : RowBase + At); } return; }
	if (FocusNow() >= ActBase && FocusNow() < GloamHotId::PromptBase && Rows.Num() > 0) { Cue(EGloamCue::UiBack); SetFocus(RowBase + At); return; }
	FGloamPage::Back();
}

void UGloamHomePage::Scroll(float Amount)
{
	bShowFocus = false;                                             // the stick leads now, until the highlight moves again
	if (FocusNow() >= ActBase) { ActScroll.By(Amount); }
	else { RowScroll.By(Amount); }
}

// ---------------------------------------------------------------- Drawing

void UGloamHomePage::Draw(FGloamGui& G)
{
	using namespace GloamHomePageLocal;
	GloamHeroParts::Dark(G);
	const UGloamHero* Who = Hero();
	if (Who) { GloamHeroParts::Purse(G, 1872.f, 62.f, Who->Data().Filings); }

	float X = LeftX + G.Badge(LeftX, 62.f, GloamNav::Label(EGloamKey::Prev, G.bPad)) + 12.f;
	for (int32 Index = 0; Index < static_cast<int32>(ETab::Count); ++Index)
	{
		const int32 Id = GloamHotId::TabBase + Index;
		const FSlateRect R = Box(X, 34.f, 244.f, 56.f);
		const bool bHere = static_cast<int32>(Tab) == Index;
		G.Hot(Id, R, 0.f, true);
		G.Plate(R, bHere ? Lit : GloamStyle::Plate, bHere ? Brass : BrassDim, 14.f, CutTL | CutTR);
		if (bHere) { G.Rect(FSlateRect(R.Left + 2.f, R.Bottom - 4.f, R.Right - 2.f, R.Bottom), Amber); }
		const FString Name = Waiting[Index] > 0 ? FString::Printf(TEXT("%s (%d)"), TabName(static_cast<ETab>(Index)), Waiting[Index]) : FString(TabName(static_cast<ETab>(Index)));
		G.Fit(Grow(R, -9.f), Name, 20.f, bHere || Waiting[Index] > 0 ? Amber : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
		X += 252.f;
	}
	G.Badge(X + 4.f, 62.f, GloamNav::Label(EGloamKey::Next, G.bPad));

	// The list.
	const FSlateRect View(LeftX - 8.f, Top - 6.f, LeftX + LeftWide + 8.f, Bottom);
	if (bShowFocus && Rows.IsValidIndex(G.Focus - RowBase)) { const float RowTop = 6.f + (G.Focus - RowBase) * RowStep; RowScroll.Show(RowTop - 6.f, RowTop + RowStep, View.Bottom - View.Top); }
	G.BeginScroll(View);
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FRow& Row = Rows[Index];
		const FSlateRect R = Box(LeftX, Top + Index * RowStep - RowScroll.Now, LeftWide, RowStep - 8.f);
		if (R.Bottom < View.Top - 2.f * RowStep || R.Top > View.Bottom + 2.f * RowStep) { continue; }          // a few beyond the edge stay, for the pad
		const int32 Id = RowBase + Index;
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit || Index == At ? Lit : Raised, Index == At ? Brass : BrassDim, 12.f, CutTL | CutBR);
		G.Fit(FSlateRect(R.Left + 22.f, R.Top + 6.f, R.Right - 46.f, R.Top + 38.f), Row.Label, 22.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(R.Left + 22.f, R.Top + 38.f, R.Right - 46.f, R.Bottom - 5.f), Row.Under, 17.f, InkDim);
		if (Row.Mark.A > 0.f) { G.Disc(FVector2f(R.Right - 24.f, MidOf(R).Y), 7.f, WithAlpha(Row.Mark, G.Pulse())); }
		if (bLit) { G.FocusFrame(R, 14.f); }
	}
	G.EndScroll(View, RowScroll, 12.f + Rows.Num() * RowStep);

	// The sheet. Its lines keep their sizes to each other and grow smaller together until everything stands on it.
	const TArray<FAct>& List = Shown();
	const float ActsTop = List.Num() > 0 ? Bottom - FMath::Min(ActsHigh, List.Num() * ActStep) : Bottom;
	const FSlateRect Sheet(RightX, Top, RightX + RightWide, ActsTop - (List.Num() > 0 ? 44.f : 0.f));
	G.Plate(Sheet, GloamStyle::Plate, Brass, 24.f, CutAll);
	const float In = Sheet.Left + 34.f;
	const float Room = RightWide - 68.f;
	G.Fit(Box(In, Sheet.Top + 18.f, Room - 330.f, 44.f), Title, 30.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(Sheet.Right - 354.f, Sheet.Top + 18.f, 320.f, 30.f), Beside, 21.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
	if (bHasStep)
	{
		for (int32 Mark = GloamHome::Lowest; Mark <= GloamHome::Highest; ++Mark)
		{
			const FVector2f Dot(Sheet.Right - 40.f - (GloamHome::Highest - Mark) * 26.f, Sheet.Top + 60.f);
			G.Disc(Dot, Mark == 0 ? 5.f : 8.f, Mark == Liking ? (Liking < 0 ? Coral : Liking > 0 ? Teal : Ink) : BrassDim);
			if (Mark == GloamHome::SecondFrom) { G.Arc(Dot, 11.f, 0.f, 360.f, Brass, 1.5f); }      // from here on the second service
		}
	}
	const float TextTop = Sheet.Top + 82.f;
	const float TextRoom = Sheet.Bottom - 16.f - TextTop;
	float Share = 1.f;
	for (int32 Try = 0; Try < 9; ++Try)
	{
		float High = 0.f;
		for (const FLine& One : Lines) { High += G.Wrap(One.Words, One.Size * Share, Room, One.bBold ? EGloamFace::Bold : EGloamFace::Body).Num() * G.LineHigh(One.Size * Share) + 10.f * Share; }
		if (High <= TextRoom) { break; }
		Share -= 0.05f;
	}
	float Y = TextTop;
	for (const FLine& One : Lines) { Y += G.Para(In, Y, Room, One.Words, One.Size * Share, One.Colour, 0, One.bBold ? EGloamFace::Bold : EGloamFace::Body) + 10.f * Share; }

	// What can be done.
	if (List.Num() > 0)
	{
		G.Fit(Box(RightX, ActsTop - 38.f, RightWide, 30.f), bChoosing ? ChoiceTitle : FString(), 20.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		const FSlateRect Deeds(RightX - 8.f, ActsTop - 4.f, RightX + RightWide + 8.f, Bottom + 2.f);
		if (bShowFocus && List.IsValidIndex(G.Focus - ActBase)) { const float ActTop = 4.f + (G.Focus - ActBase) * ActStep; ActScroll.Show(ActTop - 4.f, ActTop + ActStep, Deeds.Bottom - Deeds.Top); }
		G.BeginScroll(Deeds);
		for (int32 Index = 0; Index < List.Num(); ++Index)
		{
			const FSlateRect R = Box(RightX, ActsTop + Index * ActStep - ActScroll.Now, RightWide, ActStep - 8.f);
			if (R.Bottom < Deeds.Top - 2.f * ActStep || R.Top > Deeds.Bottom + 2.f * ActStep) { continue; }
			G.Button(ActBase + Index, R, List[Index].Label, List[Index].bOn, List[Index].Under, List[Index].Hold, EGloamAlign::Left);
		}
		G.EndScroll(Deeds, ActScroll, 6.f + List.Num() * ActStep);
	}

	TArray<FGloamPrompt> Keys;
	if (List.IsValidIndex(G.Focus - ActBase)) { Keys.Add({ EGloamKey::Accept, List[G.Focus - ActBase].Hold > 0.f ? TEXT("Do it (hold)") : TEXT("Do it"), 0.f, false }); }
	else if (List.Num() > 0) { Keys.Add({ EGloamKey::Accept, TEXT("Choose"), 0.f, false }); }
	Keys.Add({ EGloamKey::Prev, TEXT("Page") });
	Keys.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(Keys);
}

TSharedPtr<FGloamPage> MakeGloamHomePage() { return MakeShared<UGloamHomePage>(); }
