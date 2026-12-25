// Who is met, who has a bed, and what they think. The services are in GloamHomeServices.cpp. See GloamHome.h.
#include "GloamHome.h"

#include "Math/RandomStream.h"
#include "Rules/GloamFirsts.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamParts.h"

#define LOCTEXT_NAMESPACE "GloamHome"

namespace GloamHomeLocal
{
	using namespace GloamHome;

	constexpr int32 FloorsBelow = GloamConst::BossEvery - 1;        // of a descent, without the one of the boss
	constexpr int32 MostVotes = 4;
	constexpr int32 TopDescent = 1000000;
	constexpr int32 FriendGift = 50;                                // filings that somebody encloses who left as a friend, in hundredths of a floor

	FMoreBeds More = nullptr;

	int32 StretchOf(int32 Floor) { return (FMath::Max(1, Floor) - 1) / GloamConst::BossEvery + 1; }
	int32 StepIn(int32 Floor) { return (FMath::Max(1, Floor) - 1) % GloamConst::BossEvery + 1; }

	// How many of the twelve may have turned up by this stretch: one for each, and from the third on every third stretch one more.
	int32 AllowedBy(int32 Stretch) { return FMath::Min(Meets, Stretch + FMath::Max(0, Stretch - 1) / 3); }

	void Shuffle(TArray<FName>& Names, FRandomStream& Rng)
	{
		for (int32 Index = Names.Num() - 1; Index > 0; --Index) { Names.Swap(Index, Rng.RandRange(0, Index)); }
	}

	bool HasListener(const FGloamHeroSave& Hero)
	{
		return Hero.Home.People.ContainsByPredicate([](const FGloamHomePerson& One) { return One.Where != Gone; });
	}

	void Move(FGloamHeroSave& Hero, FGloamHomePerson& State, int32 Where)
	{
		State.Where = Where;
		State.Moved = Hero.Home.Descent;
		State.bWarned = false;
		State.Due = 0;
	}

	void Learn(FGloamHomePerson& State, FName Word) { if (FindWord(Word)) { State.Learned.AddUnique(Word); } }
	void LearnLike(FGloamHomePerson& State, const FPerson& Row)     // one more thing that pleases them
	{
		for (const FName& Word : Row.Likes) { if (!State.Learned.Contains(Word)) { Learn(State, Word); return; } }
	}

	const FName TooLittle(TEXT("TooLittle"));                       // the reason of somebody who had expected more. Not a word of the table
}

// ---------------------------------------------------------------- Rows

const GloamHome::FPerson* GloamHome::Find(FName Id)
{
	return Id.IsNone() ? nullptr : People().FindByPredicate([Id](const FPerson& Row) { return Row.Id == Id; });
}

const GloamHome::FPerson* GloamHome::Giver(FName Service, int32* OutWhich)
{
	for (const FPerson& Row : People())
	{
		for (int32 Which = 0; Which < 2; ++Which)
		{
			if (Row.Service[Which] != Service) { continue; }
			if (OutWhich) { *OutWhich = Which; }
			return &Row;
		}
	}
	return nullptr;
}

const GloamHome::FWord* GloamHome::FindWord(FName Id)
{
	return Id.IsNone() ? nullptr : Words().FindByPredicate([Id](const FWord& Row) { return Row.Id == Id; });
}

// ---------------------------------------------------------------- Dice

uint32 GloamHome::Mark(FName Word)
{
	// Names compare without looking at capitals, so the number must not look at them either.
	uint32 Sum = 2166136261u;
	const FString Letters = Word.ToString();
	for (int32 Index = 0; Index < Letters.Len(); ++Index)
	{
		const uint32 Letter = static_cast<uint32>(Letters[Index]);
		Sum = (Sum ^ (Letter >= 'A' && Letter <= 'Z' ? Letter + 32u : Letter)) * 16777619u;
	}
	return Sum;
}

int32 GloamHome::Dice(const FGloamHeroSave& Hero, FName What, int32 Which, int32 Part)
{
	// Neighbouring seeds of an FRandomStream begin with nearly the same number, so everything is stirred well.
	uint32 Sum = HashCombine(HashCombine(static_cast<uint32>(Hero.HeroSeed), Mark(What)), HashCombine(static_cast<uint32>(Which), static_cast<uint32>(Part)));
	Sum = (Sum ^ (Sum >> 16)) * 0x85EBCA6Bu;
	Sum = (Sum ^ (Sum >> 13)) * 0xC2B2AE35u;
	return static_cast<int32>(Sum ^ (Sum >> 16));
}

int32 GloamHome::FloorPay(const FGloamHeroSave& Hero)
{
	return 50 + 12 * FMath::Clamp(Hero.CurrentFloor, 1, 900);
}

// ---------------------------------------------------------------- Meeting them

TArray<FName> GloamHome::MeetsOf(int32 HeroSeed)
{
	TArray<FName> Names;
	for (const FPerson& Row : People()) { Names.Add(Row.Id); }
	FGloamHeroSave Born;                                // the dice ask only for the seed
	Born.HeroSeed = HeroSeed;
	FRandomStream Rng(Dice(Born, TEXT("Meets")));
	GloamHomeLocal::Shuffle(Names, Rng);
	if (Names.Num() > Meets) { Names.SetNum(Meets); }
	return Names;
}

FName GloamHome::PersonOn(const FGloamHeroSave& Hero, int32 Floor)
{
	using namespace GloamHomeLocal;
	const int32 Step = StepIn(Floor);
	if (Floor < 2 || Step > FloorsBelow) { return NAME_None; }
	const int32 Stretch = StretchOf(Floor);
	const int32 Allowed = AllowedBy(Stretch);
	const TArray<FName> Mine = MeetsOf(Hero.HeroSeed);
	// Two may be due in one stretch: each has a floor of its own there. Whoever was missed stands on every floor after that.
	for (int32 Index = 0; Index < FMath::Min(Allowed, Mine.Num()); ++Index)
	{
		if (StateOf(Hero, Mine[Index])) { continue; }
		const bool bLate = Index < AllowedBy(Stretch - 1);
		const int32 First = Stretch == 1 ? GloamFirsts::Floor(EGloamFirst::Person) : 1;
		const int32 From = bLate ? First : First + (static_cast<uint32>(Dice(Hero, TEXT("MeetsAt"), Stretch, Index)) % static_cast<uint32>(FloorsBelow - First + 1));
		if (Step >= From) { return Mine[Index]; }
	}
	return NAME_None;
}

bool GloamHome::MayMeet(const FGloamHeroSave& Hero, FName Id)
{
	return Find(Id) && !StateOf(Hero, Id) && MeetsOf(Hero.HeroSeed).Contains(Id);
}

int32 GloamHome::PriceOf(const FGloamHeroSave& Hero, FName Id)
{
	const FPerson* Row = Find(Id);
	return Row && Row->Trouble == ETrouble::Owed ? FloorPay(Hero) / 2 : 0;
}

bool GloamHome::Meet(FGloamHeroSave& Hero, FName Id)
{
	if (!MayMeet(Hero, Id)) { return false; }
	FGloamHomePerson& New = Hero.Home.People.AddDefaulted_GetRef();
	New.Id = Id;
	New.Where = Waits;
	New.Met = New.Moved = Hero.Home.Descent;
	if (GloamLife::Has(Hero, EGloamLifeGift::Memories)) { New.Step = -1; }              // Nobody in particular: everyone starts one step cooler
	return true;
}

const FGloamHomePerson* GloamHome::StateOf(const FGloamHeroSave& Hero, FName Id)
{
	return Id.IsNone() ? nullptr : Hero.Home.People.FindByPredicate([Id](const FGloamHomePerson& One) { return One.Id == Id; });
}

FGloamHomePerson* GloamHome::StateOf(FGloamHeroSave& Hero, FName Id)
{
	return Id.IsNone() ? nullptr : Hero.Home.People.FindByPredicate([Id](const FGloamHomePerson& One) { return One.Id == Id; });
}

// ---------------------------------------------------------------- Beds

TArray<FName> GloamHome::Those(const FGloamHeroSave& Hero, EWhere Where)
{
	TArray<FName> Out;
	for (const FGloamHomePerson& One : Hero.Home.People) { if (One.Where == Where && Find(One.Id)) { Out.Add(One.Id); } }
	return Out;
}

bool GloamHome::Lives(const FGloamHeroSave& Hero, FName Id)
{
	const FGloamHomePerson* State = StateOf(Hero, Id);
	return State && State->Where == LivesHere && Find(Id);
}

void GloamHome::AlsoBeds(FMoreBeds Who) { GloamHomeLocal::More = Who; }

int32 GloamHome::BedsOf(const FGloamHeroSave& Hero)
{
	return Beds + (GloamHomeLocal::More ? FMath::Clamp(GloamHomeLocal::More(Hero), 0, 2) : 0);
}

bool GloamHome::HasFreeBed(const FGloamHeroSave& Hero) { return Those(Hero, LivesHere).Num() < BedsOf(Hero); }

bool GloamHome::TakeIn(FGloamHeroSave& Hero, FName Id, FName Instead)
{
	FGloamHomePerson* Guest = StateOf(Hero, Id);
	if (!Guest || Guest->Where != Waits || !Find(Id)) { return false; }
	if (!HasFreeBed(Hero))
	{
		if (Instead == Id || !Lives(Hero, Instead) || !SendOn(Hero, Instead)) { return false; }
	}
	GloamHomeLocal::Move(Hero, *Guest, LivesHere);      // SendOn moves nobody inside the array, so Guest still points at the guest
	return true;
}

bool GloamHome::SendOn(FGloamHeroSave& Hero, FName Id)
{
	FGloamHomePerson* State = StateOf(Hero, Id);
	if (!State || State->Where == Gone || !Find(Id)) { return false; }
	GloamHomeLocal::Move(Hero, *State, Gone);
	return true;
}

bool GloamHome::MayComeBack(const FGloamHeroSave& Hero, FName Id)
{
	const FGloamHomePerson* State = StateOf(Hero, Id);
	return State && State->Where == Gone && Find(Id) && State->Step > Lowest && Hero.Home.Descent >= State->Moved + 2;
}

bool GloamHome::AskBack(FGloamHeroSave& Hero, FName Id)
{
	if (!MayComeBack(Hero, Id)) { return false; }
	GloamHomeLocal::Move(Hero, *StateOf(Hero, Id), Waits);
	return true;
}

// ---------------------------------------------------------------- What they think

void GloamHome::Count(FGloamHeroSave& Hero, FName Source, float By)
{
	if (!GloamHomeLocal::HasListener(Hero) || !FMath::IsFinite(By)) { return; }
	float& Sum = Hero.Home.Tally.FindOrAdd(Source);
	Sum = FMath::Clamp(Sum + By, 0.f, 1.0e6f);
}

float GloamHome::Counted(const FGloamHeroSave& Hero, FName Source)
{
	if (Source == FName(TEXT("Minutes"))) { return Hero.Home.Since < 0.f ? -1.f : FMath::Max(0.f, Hero.SecondsPlayed - Hero.Home.Since) / 60.f; }
	const float* Found = Hero.Home.Tally.Find(Source);
	return Found ? *Found : 0.f;
}

bool GloamHome::IsTrue(const FGloamHeroSave& Hero, const FWord& Word)
{
	const float Have = Counted(Hero, Word.Source);
	if (Have < 0.f) { return false; }                   // nobody looked at the clock
	return Word.bAtMost ? Have <= Word.Limit : Have >= Word.Limit;
}

int32 GloamHome::TurnOf(int32 Step, int32 Sum, bool bBad)
{
	if (Step <= 0)
	{
		// The wary look for faults: one good thing does not make up for one bad one.
		return Sum > 0 ? 1 : Sum < 0 || (Step < 0 && Sum == 0 && bBad) ? -1 : 0;
	}
	// One more than where they stand leads on; at the top there is nothing further, and it only says that they are pleased.
	const int32 Rises = FMath::Min(Step + 1, Highest);
	const int32 Stays = FMath::Max(1, Step - 1);
	return Sum >= Rises ? 1 : Sum < Stays ? -1 : 0;
}

int32 GloamHome::Weigh(const FGloamHeroSave& Hero, const FPerson& Person, FName& OutWhy)
{
	OutWhy = NAME_None;
	int32 Sum = 0;
	FName Good;
	FName Bad;
	for (const FName& Word : Person.Likes) { if (const FWord* Row = FindWord(Word); Row && IsTrue(Hero, *Row)) { ++Sum; if (Good.IsNone()) { Good = Word; } } }
	for (const FName& Word : Person.Hates) { if (const FWord* Row = FindWord(Word); Row && IsTrue(Hero, *Row)) { --Sum; if (Bad.IsNone()) { Bad = Word; } } }
	const FGloamHomePerson* State = StateOf(Hero, Person.Id);
	const int32 Due = State ? State->Due : 0;
	const int32 Turn = TurnOf(State ? State->Step : 0, Sum + Due, !Bad.IsNone() || Due < 0);
	// None as a reason with a change: it was something at home that did it.
	if (Turn > 0) { OutWhy = Good; }
	else if (Turn < 0) { OutWhy = !Bad.IsNone() ? Bad : Due < 0 ? FName(NAME_None) : GloamHomeLocal::TooLittle; }
	return Turn;
}

void GloamHome::Vote(FGloamHeroSave& Hero, FName Id, int32 By)
{
	FGloamHomePerson* State = StateOf(Hero, Id);
	if (State && State->Where != Gone) { State->Due = FMath::Clamp(State->Due + By, -GloamHomeLocal::MostVotes, GloamHomeLocal::MostVotes); }
}

TArray<GloamHome::FChange> GloamHome::EndDescent(FGloamHeroSave& Hero)
{
	using namespace GloamHomeLocal;
	FGloamHome& Home = Hero.Home;
	TArray<FChange> Out;
	const bool bCounted = Home.Tally.Num() > 0;         // somebody who moved in after the last blow has seen nothing yet
	for (FGloamHomePerson& State : Home.People)
	{
		const FPerson* Row = Find(State.Id);
		if (!Row || State.Where != LivesHere) { continue; }
		FName Why;
		const int32 By = bCounted || State.Due != 0 ? Weigh(Hero, *Row, Why) : 0;
		State.Due = 0;
		FChange Change;
		Change.Id = State.Id;
		Change.By = FMath::Clamp(State.Step + By, Lowest, Highest) - State.Step;
		State.Step += Change.By;
		State.Turned = By;
		State.Why = Why;
		Learn(State, Why);
		// With each step up a friend tells one thing more about what matters to them, and whoever is fond of the hero lays something aside.
		if (Change.By > 0 && State.Step >= FriendFrom) { LearnLike(State, *Row); }
		if (State.Step >= Highest && bCounted)
		{
			Change.Part = PartAside(Hero, State.Id);
			if (Change.Part != EGloamPart::None) { GloamParts::Add(Hero, Change.Part, PutBy); }
		}
		if (State.Step > Lowest) { State.bWarned = false; }
		else if (!State.bWarned)
		{
			// The warning comes with something to go by: one more thing that would please them.
			State.bWarned = Change.bWarned = true;
			LearnLike(State, *Row);
		}
		else
		{
			// Still no better after the descent that was to decide it. Neither better nor worse is not enough.
			Move(Hero, State, Gone);
			Change.bLeft = true;
		}
		if (Change.By != 0 || Change.bWarned || Change.bLeft || Change.Part != EGloamPart::None) { Out.Add(Change); }
	}

	// Letters: whoever is gone writes now and then, at most one letter for each boss, and nobody the same one before all were written.
	TArray<FName> Writers = Those(Hero, Gone);
	FRandomStream Rng(Dice(Hero, TEXT("Letters"), Home.Descent));
	if (Writers.Num() > 0 && Rng.FRand() < FMath::Min(0.35f + 0.1f * Writers.Num(), 0.8f))
	{
		const FName From = Writers[Rng.RandHelper(Writers.Num())];
		const FPerson* Row = Find(From);
		const FGloamHomePerson* State = StateOf(Hero, From);
		const int32 Lines = Row->Lines[static_cast<int32>(ELine::Letter)].Num();
		int32 Before = 0;
		for (const FGloamHomeLetter& One : Home.Letters) { Before += One.From == From ? 1 : 0; }
		if (State->Moved <= Home.Descent && Lines > 0)
		{
			FGloamHomeLetter& New = Home.Letters.AddDefaulted_GetRef();
			New.From = From;
			New.Line = (Before + Mark(From)) % static_cast<uint32>(Lines);
			New.At = Home.Descent + 1;
			New.Filings = State->Step >= SecondFrom || (State->Step >= 0 && Before == 0) ? FloorPay(Hero) * FriendGift / 100 : 0;
			// Old ones go, read ones first.
			while (Home.Letters.Num() > MostLetters)
			{
				const int32 Read = Home.Letters.IndexOfByPredicate([](const FGloamHomeLetter& One) { return One.bRead && One.Filings == 0; });
				Home.Letters.RemoveAt(FMath::Max(0, Read));
			}
		}
	}

	// Widow Sark takes what is there, up to what is owed. She does not like to wait for the rest.
	if (Home.Owing > 0)
	{
		const int32 Paid = FMath::Clamp(Hero.Filings, 0, Home.Owing);
		Hero.Filings -= Paid;
		Home.Owing -= Paid;
		if (Home.Owing > 0) { Vote(Hero, TEXT("Sark"), -1); }
	}

	Home.Dish = NAME_None;
	Home.Tally.Empty();
	Home.Since = Hero.SecondsPlayed;
	Home.Descent = FMath::Min(Home.Descent + 1, TopDescent);
	return Out;
}

FText GloamHome::StepName(int32 Step)
{
	switch (FMath::Clamp(Step, Lowest, Highest))
	{
	case -3: return LOCTEXT("StepM3", "cold");
	case -2: return LOCTEXT("StepM2", "cool");
	case -1: return LOCTEXT("StepM1", "wary");
	case 1:  return LOCTEXT("Step1", "friendly");
	case 2:  return LOCTEXT("Step2", "warm");
	case 3:  return LOCTEXT("Step3", "fond");
	default: return LOCTEXT("Step0", "polite");
	}
}

FText GloamHome::StepMeans(int32 Step)
{
	switch (FMath::Clamp(Step, Lowest, Highest))
	{
	case -3: return LOCTEXT("MeansM3", "Does nothing for you now. One more good thing than bad ones before the next boss, or they go.");
	case -2: return LOCTEXT("MeansM2", "Does nothing for you now. One more good thing than bad ones changes that.");
	case -1: return LOCTEXT("MeansM1", "Is wary: one good thing does not make up for one bad one.");
	case 1:  return LOCTEXT("Means1", "Two more good things than bad ones lead on from here. Not even one, and they cool.");
	case 2:  return LOCTEXT("Means2", "Three more good things than bad ones lead on from here. Not even one, and they cool.");
	case 3:  return LOCTEXT("Means3", "Puts three materials by for you after each boss. Two more good things than bad ones keep it so.");
	default: return LOCTEXT("Means0", "One more good thing than bad ones, and they think better of you.");
	}
}

FText GloamHome::WhyLine(const FGloamHomePerson& State)
{
	if (State.Turned == 0) { return FText::GetEmpty(); }
	if (const FWord* Word = FindWord(State.Why)) { return State.Turned > 0 ? Word->Pleased : Word->Hurt; }
	if (State.Why == GloamHomeLocal::TooLittle) { return LOCTEXT("TooLittle", "I had come to expect a little more of you."); }
	return State.Turned > 0 ? LOCTEXT("HomeGood", "I have not forgotten what you did here at home.") : LOCTEXT("HomeBad", "It was not down there. It was here, at home.");
}

// ---------------------------------------------------------------- What they say

FText GloamHome::Line(FName Id, ELine Kind, int32 Which)
{
	const FPerson* Row = Kind < ELine::Count ? Find(Id) : nullptr;
	const TArray<FText>* Lines = Row ? &Row->Lines[static_cast<int32>(Kind)] : nullptr;
	return Lines && Lines->IsValidIndex(Which) ? (*Lines)[Which] : FText::GetEmpty();
}

FText GloamHome::NextLine(FGloamHeroSave& Hero, FName Id)
{
	const FPerson* Row = Find(Id);
	FGloamHomePerson* State = StateOf(Hero, Id);
	if (!Row || !State) { return FText::GetEmpty(); }
	if (State->Where == Waits) { return Line(Id, ELine::Ask); }
	if (State->bWarned) { return Line(Id, ELine::Warn); }
	// A line is known by its kind and its number, so a new one at the end of a kind moves none of the others.
	const auto Gather = [Row, State](TArray<int32>& Out)
	{
		const auto Take = [Row, State, &Out](ELine Kind)
		{
			for (int32 Index = 0; Index < Row->Lines[static_cast<int32>(Kind)].Num(); ++Index)
			{
				const int32 Number = static_cast<int32>(Kind) * 100 + Index;
				if (!State->Told.Contains(Number)) { Out.Add(Number); }
			}
		};
		if (State->Step >= SecondFrom) { Take(ELine::Warm); }
		if (State->Step <= -SecondFrom) { Take(ELine::Cold); }
		if (Out.Num() == 0) { Take(ELine::Day); }
	};
	TArray<int32> Open;
	Gather(Open);
	if (Open.Num() == 0)
	{
		const int32 Last = State->Told.Num() > 0 ? State->Told.Last() : INDEX_NONE;
		State->Told.Empty();
		if (Last != INDEX_NONE) { State->Told.Add(Last); }          // not the same one twice running
		Gather(Open);
	}
	if (Open.Num() == 0) { return FText::GetEmpty(); }
	FRandomStream Rng(Dice(Hero, Id, Hero.MooringVisits, State->Told.Num()));
	const int32 Number = Open[Rng.RandHelper(Open.Num())];
	State->Told.Add(Number);
	return Line(Id, static_cast<ELine>(Number / 100), Number % 100);
}

int32 GloamHome::Unread(const FGloamHeroSave& Hero)
{
	int32 Count = 0;
	for (const FGloamHomeLetter& One : Hero.Home.Letters) { Count += One.bRead || !Find(One.From) ? 0 : 1; }
	return Count;
}

bool GloamHome::ReadLetter(FGloamHeroSave& Hero, int32 Index)
{
	if (!Hero.Home.Letters.IsValidIndex(Index)) { return false; }
	FGloamHomeLetter& Letter = Hero.Home.Letters[Index];
	if (Letter.bRead && Letter.Filings == 0) { return false; }
	Letter.bRead = true;
	Hero.Filings = static_cast<int32>(FMath::Min(static_cast<int64>(Hero.Filings) + Letter.Filings, static_cast<int64>(2000000000)));
	Letter.Filings = 0;
	return true;
}

// ---------------------------------------------------------------- Old and broken saves

void GloamHome::Repair(FGloamHeroSave& Hero)
{
	using namespace GloamHomeLocal;
	FGloamHome& Home = Hero.Home;
	Home.Descent = FMath::Clamp(Home.Descent, 0, TopDescent);
	TSet<FName> Known;
	int32 Living = 0;
	for (int32 Index = 0; Index < Home.People.Num(); ++Index)
	{
		FGloamHomePerson& One = Home.People[Index];
		if (One.Id.IsNone() || Known.Contains(One.Id) || Home.People.Num() - Index > 200) { Home.People.RemoveAt(Index--); continue; }
		Known.Add(One.Id);
		One.Where = One.Where < Waits || One.Where > Gone ? static_cast<int32>(Waits) : One.Where;
		// Nobody loses a bed that a later build has given: only more people than any house has beds are asked to wait.
		if (One.Where == LivesHere && Find(One.Id) && ++Living > Beds + 2) { One.Where = Waits; }
		One.Step = FMath::Clamp(One.Step, Lowest, Highest);
		One.Due = FMath::Clamp(One.Due, -MostVotes, MostVotes);
		One.Turned = FMath::Clamp(One.Turned, -1, 1);
		One.Met = FMath::Clamp(One.Met, 0, Home.Descent);
		One.Moved = FMath::Clamp(One.Moved, 0, Home.Descent);
		if (One.Where != LivesHere || One.Step > Lowest) { One.bWarned = false; }
		if (One.Told.Num() > 40) { One.Told.Empty(); }
		if (One.Learned.Num() > 20) { One.Learned.SetNum(20); }
	}
	for (auto It = Home.Tally.CreateIterator(); It; ++It)
	{
		if (It->Key.IsNone() || !FMath::IsFinite(It->Value)) { It.RemoveCurrent(); }
		else { It->Value = FMath::Clamp(It->Value, 0.f, 1.0e6f); }
	}
	if (!FMath::IsFinite(Home.Since) || Home.Since > Hero.SecondsPlayed) { Home.Since = Hero.SecondsPlayed; }
	Home.Letters.RemoveAll([](const FGloamHomeLetter& One) { return One.From.IsNone(); });
	while (Home.Letters.Num() > MostLetters) { Home.Letters.RemoveAt(0); }
	for (FGloamHomeLetter& One : Home.Letters)
	{
		One.Line = FMath::Clamp(One.Line, 0, 99);
		One.Filings = FMath::Clamp(One.Filings, 0, 100000);
	}
	Home.Visit = FMath::Clamp(Home.Visit, 0, FMath::Max(0, Hero.MooringVisits));
	Home.GiftTaken = FMath::Clamp(Home.GiftTaken, 0, FMath::Max(0, Hero.MooringVisits));
	Home.Owing = FMath::Clamp(Home.Owing, 0, 10000000);
	Home.MoreTonics = FMath::Clamp(Home.MoreTonics, 0, 5);
	Home.LinesAt = FMath::Clamp(Home.LinesAt, -1, 20);
	if (Home.LinesFor.IsValid() && LinesItem(Hero) == INDEX_NONE) { Home.LinesFor.Invalidate(); Home.LinesAt = INDEX_NONE; }
	Home.Past.RemoveAll([](const FName& One) { return One.IsNone(); });
	while (Home.Past.Num() > 40) { Home.Past.RemoveAt(0); }
	const auto Once = [](TArray<FName>& Names, int32 Most)
	{
		TArray<FName> Kept;
		for (const FName& One : Names) { if (!One.IsNone() && Kept.Num() < Most) { Kept.AddUnique(One); } }
		Names = MoveTemp(Kept);
	};
	Once(Home.Promised, 4);
	Once(Home.Things, 40);
	Once(Home.Standing, 3);
	Home.Standing.RemoveAll([&Home](const FName& One) { return !Home.Things.Contains(One); });
	Once(Home.Trophies, 40);
	Once(Home.Spent, 40);
	for (auto It = Home.Picks.CreateIterator(); It; ++It) { if (It->Key.IsNone() || It->Value.IsNone()) { It.RemoveCurrent(); } }
	Home.PicksFor = FMath::Clamp(Home.PicksFor, 0, Home.Descent);
	Home.Banked = FMath::Clamp(Home.Banked, 0, 1000000000);
	Home.Doubled = FMath::Clamp(Home.Doubled, 0, 20);
}

#undef LOCTEXT_NAMESPACE
