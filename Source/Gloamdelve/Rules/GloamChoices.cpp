#include "Rules/GloamChoices.h"

#include "GloamRules.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamStories.h"

// The floor menu of round five decides whether a floor still has room for a crossing.
#if __has_include("Rules/GloamWays.h")
#include "Rules/GloamWays.h"
#define GLOAM_HAS_WAYS 1
#else
#define GLOAM_HAS_WAYS 0
#endif

#if __has_include("Rules/GloamFloorMenu.h")
#include "Rules/GloamFloorMenu.h"
#endif
#if __has_include("Rules/GloamLife.h")
#include "Rules/GloamLife.h"
#endif

#define LOCTEXT_NAMESPACE "GloamChoices"

namespace GloamChoicesLocal
{
	using namespace GloamStoryCore;

	const FName MenuRow(TEXT("Crossing"));

	std::vector<FWaiting> ToCore(const TArray<FGloamEchoWaiting>& List)
	{
		std::vector<FWaiting> Out;
		for (const FGloamEchoWaiting& One : List) { Out.push_back({ GloamStories::Std(One.Echo), GloamStories::Std(One.From), One.Planted, One.Due }); }
		return Out;
	}

	TArray<FGloamEchoWaiting> FromCore(const std::vector<FWaiting>& List)
	{
		TArray<FGloamEchoWaiting> Out;
		for (const FWaiting& One : List)
		{
			FGloamEchoWaiting& Each = Out.AddDefaulted_GetRef();
			Each.Echo = GloamStories::Name(One.Echo);
			Each.From = GloamStories::Name(One.From);
			Each.Planted = One.Planted;
			Each.Due = One.Due;
		}
		return Out;
	}

	bool IsOpen(const FGloamDebt& Debt) { return Debt.Owing > 0; }

	EDebt StateOf(const FGloamHeroSave& Hero, const FGloamDebt& Debt) { return DebtNow(Debt.Owing, Debt.Due, Debt.WorkUntil, Hero.Choices.Step); }

	template <typename TSave>
	void AskMenu(TSave& Hero)
	{
#if GLOAM_HAS_WAYS
		if constexpr (requires { Hero.Ways.Waiting; }) { GloamWays::Ask(Hero.Ways, MenuRow); }
#endif
	}
}

void GloamChoices::Introduce()
{
	static bool bDone = false;
	if (bDone) { return; }
	bDone = true;
#if __has_include("Rules/GloamFloorMenu.h")
	GloamFloorMenu::Open(GloamChoicesLocal::MenuRow);
#endif
#if __has_include("Rules/GloamLife.h")
	GloamLife::Arrived(EGloamLifeNeed::Echoes);
	GloamLife::Arrived(EGloamLifeNeed::Debt);
	GloamLife::AlsoAsk(+[](const FGloamHeroSave& Hero, TArray<GloamLife::FMatter>& Out)
	{
		for (const FText& Line : Matters(Hero)) { GloamLife::FMatter& One = Out.AddDefaulted_GetRef(); One.Line = Line; }
	});
#endif
}

// ---------------------------------------------------------------- The floor

uint32 GloamChoices::SeedOf(const FGloamHeroSave& Hero, uint32 Salt)
{
	return GloamStoryCore::Mix(static_cast<uint32>(Hero.HeroSeed), static_cast<uint32>(Hero.Choices.Step), Salt);
}

bool GloamChoices::WantsCrossing(const FGloamHeroSave& Hero, int32 Floor)
{
	return Floor >= GloamStoryCore::CrossingFrom && !GloamStoryCore::IsBossDepth(Floor) && GloamStoryCore::IsCrossingStep(static_cast<uint32>(Hero.HeroSeed), Hero.Choices.Walk);
}

bool GloamChoices::Enter(FGloamHeroSave& Hero, int32 Floor)
{
	using namespace GloamChoicesLocal;
	FGloamChoicesSave& Mine = Hero.Choices;
	if (Floor < 1 || (Mine.Step > 0 && Mine.LastFloor == Floor)) { return false; }
	const FGloamChoiceHere Before = Mine.Here;
	Mine.LastFloor = Floor;
	++Mine.Step;
	const bool bBoss = IsBossDepth(Floor);
	if (!bBoss) { ++Mine.Walk; }
	Mine.Here = FGloamChoiceHere();
	Mine.Here.Step = Mine.Step;

	// Help that was not needed on the last floor comes along to this one, until it is too old.
	if (!Before.Echo.IsNone() && !Before.bEchoOver)
	{
		const FStory* Row = GloamStories::Book().Find(EKind::Echo, GloamStories::Std(Before.Echo));
		if (Row && Row->Form == EForm::Help && Before.Step + 2 >= Mine.Step && Mine.Waiting.Num() < MostWaiting)
		{
			FGloamEchoWaiting& Again = Mine.Waiting.AddDefaulted_GetRef();
			Again.Echo = Before.Echo;
			Again.From = Before.EchoFrom;
			Again.Planted = Before.Step;
			Again.Due = Mine.Step + 1;
		}
	}

	// The trouble of an origin is planted once, on the first floor it can be. A debtor's is his debt.
	if (!Mine.bOriginEcho)
	{
		if (GloamStories::IsDebtor(Hero))
		{
			Mine.bOriginEcho = true;
			FGloamDebt& Debt = Mine.Debts.AddDefaulted_GetRef();
			Debt.Borrowed = Debt.Owing = OriginDebt;
			Debt.Due = Mine.Step + DebtSteps;
		}
		else if (const FName Echo = GloamStories::OriginEcho(Hero); !Echo.IsNone()) { Mine.bOriginEcho = Plant(Hero, Echo, TEXT("Origin"), Floor); }
	}

	const std::vector<FWaiting> Waiting = ToCore(Mine.Waiting);
	if (const int Which = Arriving(Waiting, Mine.Step, Floor); Which >= 0)
	{
		Mine.Here.Echo = Mine.Waiting[Which].Echo;
		Mine.Here.EchoFrom = Mine.Waiting[Which].From;
		Mine.Waiting.RemoveAt(Which);
	}
	// A debtor's weapon. As soon as his pack has room for it, so that it is never lost; its number belongs to the hero.
	if (!Mine.bOriginGift && GloamStories::IsDebtor(Hero))
	{
		const int32 Cell = Hero.Pack.IndexOfByPredicate([](const FGloamItem& One) { return !One.IsValid(); });
		FRandomStream Rng(static_cast<int32>(Mix(static_cast<uint32>(Hero.HeroSeed), 0x6D1u)));
		const FGloamItem Weapon = Cell != INDEX_NONE ? GloamRules::RollItem(Rng, FMath::Max(1, Hero.Level), EGloamRarity::Gilded, EGloamSlot::Weapon, Hero.HeroClass) : FGloamItem();
		if (Weapon.IsValid())
		{
			Hero.Pack[Cell] = Weapon;
			Mine.bOriginGift = true;
		}
	}
	if (Mine.bOwed || WantsCrossing(Hero, Floor))
	{
		Mine.bOwed = false;                                  // on the floor of a boss the menu keeps it waiting by itself
		AskMenu(Hero);
	}
	return true;
}

FName GloamChoices::CrossingHere(FGloamHeroSave& Hero, const TArray<FName>& Pile, EGloamBiome Land, int32 Floor, bool bPlace)
{
	using namespace GloamChoicesLocal;
	FGloamChoiceHere& Here = Hero.Choices.Here;
	if (!Here.Answer.IsNone()) { return NAME_None; }
	if (Here.Crossing.IsNone() && bPlace && !IsBossDepth(Floor))
	{
		std::vector<std::string> Met;
		for (const FName& One : Pile) { Met.push_back(GloamStories::Std(One)); }
		const FStory* Story = PickCrossing(GloamStories::Book(), Met, SeedOf(Hero, 0xC1), GloamStories::LandOf(Land), Floor, GloamStories::Waves);
		if (Story) { Here.Crossing = GloamStories::Name(Story->Id); }
	}
	// One that a later version has taken out: the floor has none, and nothing else happens.
	return GloamStories::Book().Find(EKind::Crossing, GloamStories::Std(Here.Crossing)) ? Here.Crossing : NAME_None;
}

void GloamChoices::MovePile(FGloamHarbourSave& Harbour, FName Crossing)
{
	Harbour.Crossings.Remove(Crossing);
	Harbour.Crossings.Add(Crossing);
	RepairPile(Harbour.Crossings);
}

// ---------------------------------------------------------------- Answers

bool GloamChoices::Answer(FGloamHeroSave& Hero, const GloamStoryCore::FStory& Story, const GloamStoryCore::FOffer& Offer, int32 Floor)
{
	using namespace GloamChoicesLocal;
	if (Offer.State != EOpen::Open || Offer.Answer < 0 || Offer.Answer >= static_cast<int>(Story.Answers.size()) || Hero.Filings < Offer.Filings) { return false; }
	const FAnswer& Given = Story.Answers[Offer.Answer];
	Hero.Filings -= Offer.Filings;
	const FName Id = GloamStories::Name(Story.Id);
	if (Story.Kind == EKind::Crossing)
	{
		FGloamChoicesSave& Mine = Hero.Choices;
		Mine.Here.Crossing = Id;
		Mine.Here.Answer = GloamStories::Name(Given.Id);
		FGloamChoiceMade& Made = Mine.Made.AddDefaulted_GetRef();
		Made.Crossing = Id;
		Made.Answer = Mine.Here.Answer;
		Made.Floor = Floor;
		if (Mine.Made.Num() > MostMade) { Mine.Made.RemoveAt(0, Mine.Made.Num() - MostMade); }
	}
	for (const std::string& Echo : Chosen(Given, SeedOf(Hero, Hash(Story.Id)))) { Plant(Hero, GloamStories::Name(Echo), Id, Floor); }
	return true;
}

bool GloamChoices::Plant(FGloamHeroSave& Hero, FName Echo, FName From, int32 Floor)
{
	using namespace GloamChoicesLocal;
	FGloamChoicesSave& Mine = Hero.Choices;
	std::vector<FWaiting> Waiting = ToCore(Mine.Waiting);
	const std::string Word = GloamStories::Std(Echo);
	if (!GloamStoryCore::Plant(GloamStories::Book(), Waiting, Word, GloamStories::Std(From), Mine.Step, Floor, SeedOf(Hero, Hash(Word)))) { return false; }
	Mine.Waiting = FromCore(Waiting);
	return true;
}

void GloamChoices::EchoIsOver(FGloamHeroSave& Hero) { Hero.Choices.Here.bEchoOver = true; }

void GloamChoices::Postpone(FGloamHeroSave& Hero, bool bCrossing)
{
	FGloamChoicesSave& Mine = Hero.Choices;
	if (bCrossing && Mine.Here.Answer.IsNone()) { Mine.bOwed = true; }
	if (Mine.Here.Echo.IsNone() || Mine.Here.bEchoOver) { return; }
	if (Mine.Waiting.Num() >= GloamStoryCore::MostWaiting) { return; }             // it stays here, unheard: five are on their way already
	FGloamEchoWaiting& Again = Mine.Waiting.AddDefaulted_GetRef();
	Again.Echo = Mine.Here.Echo;
	Again.From = Mine.Here.EchoFrom;
	Again.Planted = Mine.Step;
	Again.Due = Mine.Step + 1;
	Mine.Here.Echo = NAME_None;
	Mine.Here.EchoFrom = NAME_None;
}

// ---------------------------------------------------------------- Debts

int32 GloamChoices::Owing(const FGloamHeroSave& Hero)
{
	int32 All = 0;
	for (const FGloamDebt& One : Hero.Choices.Debts) { All += One.Owing; }
	return All;
}

bool GloamChoices::MayBorrow(const FGloamHeroSave& Hero)
{
	int32 Open = 0;
	for (const FGloamDebt& One : Hero.Choices.Debts)
	{
		if (!GloamChoicesLocal::IsOpen(One)) { continue; }
		if (GloamChoicesLocal::StateOf(Hero, One) != GloamStoryCore::EDebt::Open) { return false; }      // nobody lends to somebody who is late
		++Open;
	}
	return Open < GloamStories::DebtsAllowed(Hero);
}

bool GloamChoices::Borrow(FGloamHeroSave& Hero, int32 Amount, bool bAsFilings)
{
	if (Amount <= 0 || Amount > GloamStoryCore::MostLoan || !MayBorrow(Hero)) { return false; }
	FGloamDebt& Debt = Hero.Choices.Debts.AddDefaulted_GetRef();
	Debt.Borrowed = Amount;
	Debt.Owing = GloamStoryCore::Owed(Amount);
	Debt.Due = Hero.Choices.Step + GloamStoryCore::DebtSteps;
	if (bAsFilings) { Hero.Filings += Amount; }
	return true;
}

int32 GloamChoices::NextToPay(const FGloamHeroSave& Hero)
{
	int32 Best = INDEX_NONE;
	const TArray<FGloamDebt>& Debts = Hero.Choices.Debts;
	for (int32 Index = 0; Index < Debts.Num(); ++Index)
	{
		if (GloamChoicesLocal::IsOpen(Debts[Index]) && (Best == INDEX_NONE || Debts[Index].Due < Debts[Best].Due)) { Best = Index; }
	}
	return Best;
}

bool GloamChoices::Repay(FGloamHeroSave& Hero, int32 Index)
{
	TArray<FGloamDebt>& Debts = Hero.Choices.Debts;
	if (!Debts.IsValidIndex(Index) || Debts[Index].Owing <= 0 || Hero.Filings < Debts[Index].Owing) { return false; }
	Hero.Filings -= Debts[Index].Owing;
	Debts.RemoveAt(Index);
	++Hero.Choices.Repaid;
	return true;
}

int32 GloamChoices::LateOne(const FGloamHeroSave& Hero)
{
	if (GloamStoryCore::IsBossDepth(Hero.Choices.LastFloor) || Hero.Choices.Here.bCollector) { return INDEX_NONE; }
	const TArray<FGloamDebt>& Debts = Hero.Choices.Debts;
	for (int32 Index = 0; Index < Debts.Num(); ++Index) { if (GloamChoicesLocal::StateOf(Hero, Debts[Index]) == GloamStoryCore::EDebt::Late) { return Index; } }
	return INDEX_NONE;
}

void GloamChoices::Called(FGloamHeroSave& Hero, int32 Index)
{
	if (Hero.Choices.Debts.IsValidIndex(Index)) { ++Hero.Choices.Debts[Index].Calls; }
}

bool GloamChoices::TakeWork(FGloamHeroSave& Hero, int32 Index)
{
	TArray<FGloamDebt>& Debts = Hero.Choices.Debts;
	if (!Debts.IsValidIndex(Index) || Debts[Index].Owing <= 0 || Debts[Index].Need > 0) { return false; }      // one task for each debt
	const GloamStoryCore::EWork Work = GloamStoryCore::WorkFor(SeedOf(Hero, 0xDEB7));
	Debts[Index].Work = static_cast<int32>(Work);
	Debts[Index].Need = GloamStoryCore::WorkCount(Work, Debts[Index].Owing);
	Debts[Index].Done = 0;
	Debts[Index].WorkUntil = Hero.Choices.Step + WorkSteps;
	return true;
}

bool GloamChoices::Worked(FGloamHeroSave& Hero, GloamStoryCore::EWork Work, int32 By)
{
	TArray<FGloamDebt>& Debts = Hero.Choices.Debts;
	for (int32 Index = 0; Index < Debts.Num(); ++Index)
	{
		FGloamDebt& One = Debts[Index];
		if (One.Need <= 0 || One.Work != static_cast<int32>(Work) || GloamChoicesLocal::StateOf(Hero, One) != GloamStoryCore::EDebt::Working) { continue; }
		One.Done = FMath::Min(One.Need, One.Done + By);
		if (One.Done < One.Need) { return false; }
		Debts.RemoveAt(Index);
		++Hero.Choices.Repaid;
		return true;
	}
	return false;
}

void GloamChoices::Forgive(FGloamHeroSave& Hero, int32 Index)
{
	if (Hero.Choices.Debts.IsValidIndex(Index)) { Hero.Choices.Debts.RemoveAt(Index); }
}

int32 GloamChoices::StepsLeft(const FGloamHeroSave& Hero, const FGloamDebt& Debt) { return FMath::Max(0, Debt.Due - Hero.Choices.Step); }

FText GloamChoices::DebtLine(const FGloamHeroSave& Hero, const FGloamDebt& Debt)
{
	const FText Sum = GloamRules::ShortNumber(Debt.Owing);
	switch (GloamChoicesLocal::StateOf(Hero, Debt))
	{
	case GloamStoryCore::EDebt::Working:
		return FText::Format(LOCTEXT("Working", "Working off {0} filings: {1} of {2} {3}"), Sum, Debt.Done, Debt.Need,
			FText::FromString(GloamStories::Text(GloamStoryCore::WordOf(static_cast<GloamStoryCore::EWork>(Debt.Work)))));
	case GloamStoryCore::EDebt::Late:
		return FText::Format(LOCTEXT("Late", "{0} filings are late. Somebody is on her way"), Sum);
	default:
	{
		const int32 Left = StepsLeft(Hero, Debt);
		return Left == 0 ? FText::Format(LOCTEXT("LastFloor", "{0} filings owed. This is the last floor for it"), Sum)
			: FText::Format(LOCTEXT("Owed", "{0} filings owed, within {1} {1}|plural(one=floor,other=floors)"), Sum, Left);
	}
	}
}

// ---------------------------------------------------------------- Rumours

bool GloamChoices::Listen(FGloamHeroSave& Hero)
{
	using namespace GloamChoicesLocal;
	FGloamChoicesSave& Mine = Hero.Choices;
	const int32 Stretch = Hero.Chart.Stretch;
	if (Stretch < 1 || Hero.Chart.Offers.Num() == 0 || Hero.Chart.Road != EGloamRoad::None) { return false; }
	if (Mine.HeardFor == Stretch)
	{
		// Orla has laid out other roads in the meantime: what was said of the one that is gone was meant for the new one.
		bool bMoved = false;
		for (FGloamRumour& One : Mine.Rumours)
		{
			if (Hero.Chart.Offers.Contains(static_cast<EGloamRoad>(One.Road))) { continue; }
			const EGloamRoad* Other = Hero.Chart.Offers.FindByPredicate([&Mine](EGloamRoad Road)
				{ return !Mine.Rumours.ContainsByPredicate([Road](const FGloamRumour& Each) { return Each.Road == static_cast<int32>(Road); }); });
			One.Road = static_cast<int32>(Other ? *Other : Hero.Chart.Offers[0]);
			bMoved = true;
		}
		return bMoved;
	}
	std::vector<std::string> Lately;
	for (const FName& One : Mine.HeardLately) { Lately.push_back(GloamStories::Std(One)); }
	const uint32 Seed = Mix(static_cast<uint32>(Hero.HeroSeed), static_cast<uint32>(Stretch), 0xC6u);
	const std::vector<FHeard> Told = Hear(GloamStories::Book(), Seed, Hero.Chart.Offers.Num(), Lately);
	Mine.HeardFor = Stretch;
	Mine.Rumours.Reset();
	for (const FHeard& One : Told)
	{
		if (!Hero.Chart.Offers.IsValidIndex(One.Road)) { continue; }
		FGloamRumour& Each = Mine.Rumours.AddDefaulted_GetRef();
		Each.Id = GloamStories::Name(One.Id);
		Each.Road = static_cast<int32>(Hero.Chart.Offers[One.Road]);
		Each.Floor = (Stretch - 1) * GloamChart::Floors + 1 + One.Floor;
		Each.bTrue = One.bTrue;
		Mine.HeardLately.Add(Each.Id);
	}
	if (Mine.HeardLately.Num() > MostLately) { Mine.HeardLately.RemoveAt(0, Mine.HeardLately.Num() - MostLately); }
	return Mine.Rumours.Num() > 0;
}

bool GloamChoices::KnowsFalse(const FGloamHeroSave& Hero) { return GloamStories::TradeOf(Hero, TEXT("Listening")) >= ListeningTells; }

FText GloamChoices::RumourLine(const FGloamRumour& Rumour)
{
	const GloamStoryCore::FStory* Story = GloamStories::Book().Find(GloamStoryCore::EKind::Rumour, GloamStories::Std(Rumour.Id));
	if (!Story || Story->Says.empty()) { return FText::GetEmpty(); }
	const std::string Where = GloamStories::Std(GloamChart::Name(static_cast<EGloamRoad>(Rumour.Road)).ToString());
	return FText::FromString(GloamStories::Text(GloamStoryCore::Filled(Story->Says[0], Where)));
}

const FGloamRumour* GloamChoices::RumourOf(const FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road)
{
	return Road == EGloamRoad::None ? nullptr : Hero.Choices.Rumours.FindByPredicate([Floor, Road](const FGloamRumour& One) { return One.Floor == Floor && One.Road == static_cast<int32>(Road); });
}

// ---------------------------------------------------------------- What is still open

TArray<FText> GloamChoices::Matters(const FGloamHeroSave& Hero)
{
	TArray<FText> Out;
	for (const FGloamDebt& One : Hero.Choices.Debts) { if (One.Owing > 0) { Out.Add(DebtLine(Hero, One)); } }
	// An echo is not told before it comes, only that something has not ended yet, and what it was.
	for (const FGloamEchoWaiting& One : Hero.Choices.Waiting)
	{
		const GloamStoryCore::FStory* From = GloamStories::Book().Find(GloamStoryCore::EKind::Crossing, GloamStories::Std(One.From));
		if (From) { Out.Add(FText::Format(LOCTEXT("NotOver", "{0}: you have not heard the last of it"), FText::FromString(GloamStories::Text(From->Name)))); }
	}
	return Out;
}

// ---------------------------------------------------------------- Repair

void GloamChoices::Repair(FGloamHeroSave& Hero)
{
	using namespace GloamChoicesLocal;
	FGloamChoicesSave& Mine = Hero.Choices;
	Mine.Step = FMath::Max(0, Mine.Step);
	Mine.Walk = FMath::Clamp(Mine.Walk, 0, Mine.Step);
	Mine.LastFloor = FMath::Max(0, Mine.LastFloor);
	Mine.Repaid = FMath::Max(0, Mine.Repaid);
	Mine.Spared = FMath::Max(0, Mine.Spared);
	if (Mine.Here.Step != Mine.Step) { Mine.Here = FGloamChoiceHere(); Mine.Here.Step = Mine.Step; }

	// Echoes that no book knows any more never come, so their places are given back.
	const FBook& Book = GloamStories::Book();
	Mine.Waiting.RemoveAll([&Book](const FGloamEchoWaiting& One) { return !Book.Find(EKind::Echo, GloamStories::Std(One.Echo)); });
	if (Mine.Waiting.Num() > MostWaiting) { Mine.Waiting.SetNum(MostWaiting); }
	for (FGloamEchoWaiting& One : Mine.Waiting)
	{
		One.Planted = FMath::Clamp(One.Planted, 0, Mine.Step);
		One.Due = FMath::Clamp(One.Due, One.Planted, Mine.Step + OldestEcho);
	}

	Mine.Debts.RemoveAll([](const FGloamDebt& One) { return One.Owing <= 0; });
	for (FGloamDebt& One : Mine.Debts)
	{
		One.Owing = FMath::Min(One.Owing, Owed(MostLoan));
		One.Borrowed = FMath::Clamp(One.Borrowed, 0, MostLoan);
		One.Due = FMath::Min(One.Due, Mine.Step + DebtSteps);
		One.WorkUntil = FMath::Clamp(One.WorkUntil, 0, Mine.Step + WorkSteps);
		if (One.Work < 0 || One.Work >= static_cast<int32>(EWork::Count)) { One.Work = 0; One.Need = 0; One.WorkUntil = 0; }
		One.Need = FMath::Max(0, One.Need);
		One.Done = FMath::Clamp(One.Done, 0, One.Need);
	}

	if (Mine.Rumours.Num() > RumoursHeard) { Mine.Rumours.SetNum(RumoursHeard); }
	Mine.Rumours.RemoveAll([](const FGloamRumour& One) { return One.Road <= 0 || One.Road >= static_cast<int32>(EGloamRoad::Count) || One.Floor < 1; });
	if (Mine.HeardLately.Num() > MostLately) { Mine.HeardLately.RemoveAt(0, Mine.HeardLately.Num() - MostLately); }
	if (Mine.Made.Num() > MostMade) { Mine.Made.RemoveAt(0, Mine.Made.Num() - MostMade); }
}

// Unknown names stay: they may belong to a later wave. Only doubles and what is far too long go.
void GloamChoices::RepairPile(TArray<FName>& Pile)
{
	constexpr int32 Most = 400;
	TSet<FName> Seen;
	for (int32 Index = Pile.Num() - 1; Index >= 0; --Index)          // the newest place of each counts
	{
		bool bBefore = false;
		Seen.Add(Pile[Index], &bBefore);
		if (bBefore || Pile[Index].IsNone()) { Pile.RemoveAt(Index); }
	}
	if (Pile.Num() > Most) { Pile.RemoveAt(0, Pile.Num() - Most); }
}

#undef LOCTEXT_NAMESPACE
