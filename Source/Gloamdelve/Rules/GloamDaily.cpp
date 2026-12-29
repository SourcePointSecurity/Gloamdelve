#include "Rules/GloamDaily.h"

#include "GloamRules.h"
#include "Rules/GloamCrossroads.h"
#include "Math/RandomStream.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"

#define LOCTEXT_NAMESPACE "GloamDaily"

namespace GloamDailyLocal
{
	using namespace GloamDaily;

	constexpr int32 Regions = GloamCount<EGloamBiome>();      // a chance to scout the deep lands at level ten
	constexpr float FloorPar = 270.f;                       // seconds; measured walks of a floor lie between four and six minutes
	constexpr float BossPar = 180.f;
	constexpr int32 MostSeconds = 36000;
	constexpr int32 LentVisits = 1000;                      // part of the seed of a floor, so it must not be the hero's own number
	constexpr int32 AttributePoints = 3 * (LentLevel - 1);

	int32 Mix(int32 A, uint32 B) { return static_cast<int32>(HashCombine(GetTypeHash(A), B)); }

	void Shuffle(TArray<int32, TInlineAllocator<16>>& Cards, int32 Count, int32 Block, uint32 Salt)
	{
		Cards.Reset();
		for (int32 Index = 0; Index < Count; ++Index) { Cards.Add(Index); }
		FRandomStream Rng(Mix(Block, Salt));
		for (int32 Index = Count - 1; Index > 0; --Index) { Cards.Swap(Index, Rng.RandRange(0, Index)); }
	}

	// One card a day from a shuffled deck: everything comes round before anything comes again, and never twice running.
	int32 Card(int32 Date, int32 Count, uint32 Salt)
	{
		TArray<int32, TInlineAllocator<16>> Now;
		TArray<int32, TInlineAllocator<16>> Before;
		const int32 Block = Date / Count;
		Shuffle(Now, Count, Block, Salt);
		if (Block > 0)
		{
			Shuffle(Before, Count, Block - 1, Salt);
			if (Now[0] == Before.Last()) { Now.Swap(0, 1); }        // never touches a last card, as every deck has more than two
		}
		return Now[Date % Count];
	}

	// Ranks go where the hero has put them first, then one after another to whatever is open.
	TMap<FName, int32> LentMasteries(const FGloamHeroSave& Own)
	{
		TMap<FName, int32> Kept;
		int32 Left = LentLevel - 1;
		for (const bool bOwnOnly : { true, false })
		{
			if (!bOwnOnly) { Left -= GloamCrossroads::Keep(Own.Masteries, Own.HeroClass, Kept, Left); }     // before the rest is filled up
			for (bool bMoved = true; bMoved && Left > 0;)
			{
				bMoved = false;
				for (const FGloamMasteryNode& Node : GloamRules::Masteries(Own.HeroClass))
				{
					const int32 Most = Node.MaxRank > 0 ? Node.MaxRank : LentLevel;
					const int32 Wanted = bOwnOnly ? FMath::Min(Own.Masteries.FindRef(Node.Id), Most) : Most;
					const int32 Have = Kept.FindRef(Node.Id);
					if (Left <= 0 || Have >= Wanted || !GloamRulesInner::MasteryOpen(Kept, Node)) { continue; }
					// A stone changes how a hero plays, so nobody is given one that was not chosen.
					if (!bOwnOnly && Node.Keystone != EGloamKeystone::None) { continue; }
					Kept.Add(Node.Id, Have + 1);
					--Left;
					bMoved = true;
				}
			}
		}
		return Kept;
	}

	TMap<EGloamAttribute, int32> LentAttributes(const FGloamHeroSave& Own)
	{
		constexpr int32 Kinds = GloamCount<EGloamAttribute>();
		int32 Spent[Kinds] = {};
		int64 Sum = 0;
		for (int32 Index = 0; Index < Kinds; ++Index)
		{
			Spent[Index] = FMath::Clamp(Own.Attributes.FindRef(static_cast<EGloamAttribute>(Index)) - GloamAttributeBase(static_cast<EGloamAttribute>(Index)), 0, 1000000);
			Sum += Spent[Index];
		}
		TMap<EGloamAttribute, int32> Made;
		int32 Left = AttributePoints;
		for (int32 Index = 0; Index < Kinds; ++Index)
		{
			const int32 Share = Sum > 0 ? static_cast<int32>(static_cast<int64>(Spent[Index]) * AttributePoints / Sum) : AttributePoints / Kinds;
			Made.Add(static_cast<EGloamAttribute>(Index), GloamAttributeBase(static_cast<EGloamAttribute>(Index)) + Share);
			Left -= Share;
		}
		for (int32 Index = 0; Left > 0; Index = (Index + 1) % Kinds, --Left) { ++Made[static_cast<EGloamAttribute>(Index)]; }
		return Made;
	}
}

// ---------------------------------------------------------------- The day

int32 GloamDaily::Today() { return static_cast<int32>(FDateTime::Now().GetTicks() / ETimespan::TicksPerDay); }

GloamDaily::FPlan GloamDaily::PlanOf(int32 Date)
{
	using namespace GloamDailyLocal;
	FPlan Plan;
	Plan.Date = FMath::Max(Date, 1);
	Plan.Seed = Mix(Plan.Date, 0x44617931u) | 1;            // never 0: that would ask for the plain order of things
	Plan.Twist = static_cast<EGloamTwist>(Card(Plan.Date, static_cast<int32>(EGloamTwist::Count), 0x5477u));
	Plan.Region = static_cast<EGloamBiome>(Card(Plan.Date, Regions, 0x5265u));
	Plan.Omen = static_cast<EGloamOmen>(1 + Card(Plan.Date, GloamCount<EGloamOmen>() - 1, 0x4F6Du));
	// The long night is a twist of its own, and the deck says it twice otherwise.
	if (Plan.Twist == EGloamTwist::Dark && Plan.Omen == EGloamOmen::LongNight) { Plan.Omen = EGloamOmen::GlassBones; }
	Plan.bBoss = Card(Plan.Date, 7, 0x426Fu) < 3;
	Plan.LastFloor = Plan.bBoss ? GearFloor : GearFloor - 1;
	Plan.FirstFloor = Plan.LastFloor - 1;
	Plan.Par = FloorPar + (Plan.bBoss ? BossPar : FloorPar);
	if (Plan.Twist == EGloamTwist::HalfTime)
	{
		Plan.Par *= 0.5f;
		Plan.Limit = Plan.Par * 1.5f;                       // when the points for time have run out as well
	}
	return Plan;
}

FText GloamDaily::DateLine(int32 Date)
{
	const int64 Days = FMath::Clamp<int64>(Date, 1, FDateTime::MaxValue().GetTicks() / ETimespan::TicksPerDay - 1);
	const FDateTime Day(Days * ETimespan::TicksPerDay);
	static const FText Names[] = { LOCTEXT("Mon", "Monday"), LOCTEXT("Tue", "Tuesday"), LOCTEXT("Wed", "Wednesday"), LOCTEXT("Thu", "Thursday"),
		LOCTEXT("Fri", "Friday"), LOCTEXT("Sat", "Saturday"), LOCTEXT("Sun", "Sunday") };
	static const FText Months[] = { LOCTEXT("Jan", "January"), LOCTEXT("Feb", "February"), LOCTEXT("Mar", "March"), LOCTEXT("Apr", "April"), LOCTEXT("May", "May"),
		LOCTEXT("Jun", "June"), LOCTEXT("Jul", "July"), LOCTEXT("Aug", "August"), LOCTEXT("Sep", "September"), LOCTEXT("Oct", "October"), LOCTEXT("Nov", "November"),
		LOCTEXT("Dec", "December") };
	const int32 Name = FMath::Clamp(static_cast<int32>(Day.GetDayOfWeek()), 0, 6);
	return FText::Format(LOCTEXT("DateLine", "{0}, {1} {2}"), Names[Name], Months[FMath::Clamp(Day.GetMonth() - 1, 0, 11)], Day.GetDay());
}

FText GloamDaily::TwistName(EGloamTwist Twist)
{
	switch (Twist)
	{
	case EGloamTwist::Leaders:         return LOCTEXT("Leaders", "Nothing but Leaders");
	case EGloamTwist::OneTonic:        return LOCTEXT("OneTonic", "One Tonic");
	case EGloamTwist::DoubleReactions: return LOCTEXT("DoubleReactions", "Bad Chemistry");
	case EGloamTwist::NoHazards:       return LOCTEXT("NoHazards", "Swept Floors");
	case EGloamTwist::AllSmashes:      return LOCTEXT("AllSmashes", "Everything Breaks");
	case EGloamTwist::Dark:            return LOCTEXT("Dark", "Somebody Took the Lamps");
	case EGloamTwist::TwoBeasts:       return LOCTEXT("TwoBeasts", "Two Marked Beasts");
	case EGloamTwist::Barrels:         return LOCTEXT("Barrels", "Delivery Day");
	case EGloamTwist::HalfTime:        return LOCTEXT("HalfTime", "Half the Time");
	case EGloamTwist::BothCallings:    return LOCTEXT("BothCallings", "Two Trades");
	default: return FText::GetEmpty();
	}
}

FText GloamDaily::TwistBlurb(EGloamTwist Twist)
{
	switch (Twist)
	{
	case EGloamTwist::Leaders:         return LOCTEXT("LeadersBlurb", "Every foe is an elite. There are fewer of them, since none of them would follow another.");
	case EGloamTwist::OneTonic:        return LOCTEXT("OneTonicBlurb", "You carry one tonic, and there is no second one anywhere. Tobit checked. Twice.");
	case EGloamTwist::DoubleReactions: return LOCTEXT("DoubleReactionsBlurb", "Reactions do twice the harm, to whomever they reach. Mind your own feet.");
	case EGloamTwist::NoHazards:       return LOCTEXT("NoHazardsBlurb", "The floor is swept: no snares, no ice, no traps of its own. The foes are still there. They were the ones sweeping.");
	case EGloamTwist::AllSmashes:      return LOCTEXT("AllSmashesBlurb", "Twice as much to break, and everything that breaks throws splinters at the foes beside it.");
	case EGloamTwist::Dark:            return LOCTEXT("DarkBlurb", "The long night, all the way down. Your own light is the only one that likes you.");
	case EGloamTwist::TwoBeasts:       return LOCTEXT("TwoBeastsBlurb", "Two marked beasts on each floor, and they glow. Each leaves a tonic to whoever wins the argument.");
	case EGloamTwist::Barrels:         return LOCTEXT("BarrelsBlurb", "The oil came in, and nobody signed for it, so it stands where it was put down: everywhere.");
	case EGloamTwist::HalfTime:        return LOCTEXT("HalfTimeBlurb", "Half the usual time, and when it is over the dive is over. The clock stands beside your health.");
	case EGloamTwist::BothCallings:    return LOCTEXT("BothCallingsBlurb", "Everybody has a second calling today, with its three skills at rank 10. It is only lent, so be rough with it.");
	default: return FText::GetEmpty();
	}
}

const TCHAR* GloamDaily::TwistSign(EGloamTwist Twist)
{
	switch (Twist)
	{
	case EGloamTwist::Leaders:         return TEXT("-8,6 -8,-4 -4,1 0,-7 4,1 8,-4 8,6 -8,6");
	case EGloamTwist::OneTonic:        return TEXT("-2,-9 2,-9 2,-5 6,1 6,8 -6,8 -6,1 -2,-5 -2,-9|-5,3 5,3");
	case EGloamTwist::DoubleReactions: return TEXT("-6,-9 -9,0 -5,0 -8,9|4,-9 1,0 5,0 2,9|8,-6 6,0 9,0 7,6");
	case EGloamTwist::NoHazards:       return TEXT("5,-9 -2,3|-5,1 1,5 -3,9 -9,5 -5,1|4,8 6,8|8,8 10,8");
	case EGloamTwist::AllSmashes:      return TEXT("-7,-6 7,-6 7,7 -7,7 -7,-6|-7,-2 -1,0 -3,3 3,2 1,7|2,-6 3,-2 7,0");
	case EGloamTwist::Dark:            return TEXT("2,-9 -5,-6 -7,1 -3,7 4,8 7,5 0,3 -2,-3 2,-9");
	case EGloamTwist::TwoBeasts:       return TEXT("-9,-4 -7,-8 -5,-5 -2,-5 0,-8 0,-3 -4,1 -9,-4|0,4 2,0 4,3 7,3 9,0 9,5 5,9 0,4");
	case EGloamTwist::Barrels:         return TEXT("-9,1 -3,1 -3,9 -9,9 -9,1|3,1 9,1 9,9 3,9 3,1|-3,-9 3,-9 3,-1 -3,-1 -3,-9");
	case EGloamTwist::HalfTime:        return TEXT("-6,-9 6,-9 0,0 6,9 -6,9 0,0 -6,-9|-3,7 3,7");
	case EGloamTwist::BothCallings:    return TEXT("-9,-6 7,8|9,-6 -7,8|-9,-6 -9,-2 -6,-4|9,-6 9,-2 6,-4");
	default: return TEXT("");
	}
}

FText GloamDaily::Preview(const FPlan& Plan)
{
	const FText Where = Plan.bBoss ? LOCTEXT("OneAndBoss", "One floor, then a boss") : LOCTEXT("TwoFloors", "Two floors");
	return FText::Format(LOCTEXT("Preview", "{0}. {1}. Omen: {2}"), GloamRules::BiomeName(Plan.Region), Where, GloamRules::OmenName(Plan.Omen));
}

// ---------------------------------------------------------------- The lent hero

bool GloamDaily::MayDive(const FGloamHeroSave& Own) { return Own.Level >= FromLevel; }

EGloamHeroClass GloamDaily::CallingOf(const FPlan& Plan, EGloamHeroClass Own)
{
	constexpr int32 Classes = GloamCount<EGloamHeroClass>();
	const int32 Mine = FMath::Clamp(static_cast<int32>(Own), 0, Classes - 1);
	const uint32 Day = static_cast<uint32>(GloamDailyLocal::Mix(Plan.Seed, 0x43616C6Cu));
	return static_cast<EGloamHeroClass>((Mine + 1 + static_cast<int32>(Day % static_cast<uint32>(Classes - 1))) % Classes);
}

FGloamHeroSave GloamDaily::Lend(const FGloamHeroSave& Own, const FPlan& Plan)
{
	using namespace GloamDailyLocal;
	FGloamHeroSave Lent;
	Lent.Id = FGuid::NewGuid();                             // whatever keeps things by hero must not find the own one
	Lent.HeroName = Own.HeroName;
	Lent.HeroClass = Own.HeroClass < EGloamHeroClass::Count ? Own.HeroClass : EGloamHeroClass::Wizard;
	Lent.Level = LentLevel;
	Lent.Attributes = LentAttributes(Own);
	Lent.Masteries = LentMasteries(Own);
	Lent.Paths = Own.Paths;
	Lent.Buttons = Own.Buttons;
	Lent.PointsGivenTo = LentLevel;
	Lent.HeroSeed = Plan.Seed;
	Lent.Below.LandsFrom = 1;                               // the same regions for everybody, however old the own hero is
	Lent.Below.AtlasFrom = GloamChart::RegionsFrom;
	Lent.FloorVisits = LentVisits;
	Lent.CurrentFloor = Plan.FirstFloor;
	Lent.DeepestFloor = Plan.LastFloor;
	Lent.LastPlayed = FDateTime::UtcNow();
	if (Own.Level >= GloamCalling::FirstLevel)
	{
		Lent.Calling = Own.Calling;
		Lent.SecondButtons = Own.SecondButtons;
	}
	// The road is chosen, so that no page asks for one on the way.
	Lent.Chart.Stretch = (Plan.FirstFloor - 1) / GloamConst::BossEvery + 1;
	Lent.Chart.Road = EGloamRoad::Still;
	// The dye and the name frame come along: they are looks.
	Lent.Goals = Own.Goals;
	Lent.Goals.Add(TEXT("Book.OldKills"), 1);

	// The same gear for everybody of this class, all day.
	FRandomStream Rng(Mix(Plan.Seed, static_cast<uint32>(Lent.HeroClass) + 0x47656172u));
	for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
	{
		const EGloamSlot Slot = static_cast<EGloamSlot>(Index);
		const bool bBest = Slot == EGloamSlot::Weapon || Slot == EGloamSlot::Chest;
		FGloamItem Item = GloamRules::RollItem(Rng, GearFloor, bBest ? EGloamRarity::Storied : EGloamRarity::Gilded, Slot, Lent.HeroClass);
		Item.bSeen = true;
		if (Item.IsValid()) { Lent.Worn.Add(Slot, MoveTemp(Item)); }
	}
	return Lent;
}

void GloamDaily::Furnish(FGloamHeroSave& Lent, const FGloamHeroSave& Own, const FPlan& Plan)
{
	const bool bTwoTrades = Plan.Twist == EGloamTwist::BothCallings;
	if (bTwoTrades && Lent.Calling == EGloamHeroClass::Count)
	{
		TArray<EGloamSpell> Three;
		int32 Great = 0;
		const EGloamHeroClass Second = CallingOf(Plan, Lent.HeroClass);
		TArray<EGloamSpell> Open(GloamCalling::Lends(Second));
		FRandomStream Rng(GloamDailyLocal::Mix(Plan.Seed, 0x54687265u));
		for (int32 Index = Open.Num() - 1; Index > 0; --Index) { Open.Swap(Index, Rng.RandRange(0, Index)); }
		for (const EGloamSpell Each : Open)
		{
			if (Three.Num() >= GloamCalling::Places || (GloamCalling::IsGreat(Each) && Great++ > 0)) { continue; }
			Three.Add(Each);
		}
		GloamCalling::Choose(Lent, Second, Three);
	}

	const FGloamClassInfo& Row = GloamRules::Class(Lent.HeroClass);
	Lent.SpellRanks.Reset();
	for (const EGloamSpell Skill : Row.Spells)
	{
		const bool bKnown = Skill == Row.Spells[0] || Own.SpellRanks.FindRef(Skill) > 0;
		if (bKnown && Skill != EGloamSpell::None) { Lent.SpellRanks.Add(Skill, LentRank); }
	}
	if (Lent.Calling != EGloamHeroClass::Count)
	{
		for (const EGloamSpell Skill : Lent.SecondButtons)
		{
			if (Skill != EGloamSpell::None) { Lent.SpellRanks.Add(Skill, bTwoTrades ? TwistRank : LentRank); }
		}
	}
	Lent.SpellPoints = 0;
	Lent.AttributePoints = 0;
	Lent.MasteryPoints = 0;
	Lent.SetLenses.Reset();
	for (const TPair<EGloamSpell, FGloamLensRack>& Each : Own.SetLenses)
	{
		if (Lent.SpellRanks.Contains(Each.Key)) { Lent.SetLenses.Add(Each.Key, Each.Value); }
	}
	// Buttons that were empty because nothing was learned take what there is; a lent hero has no time to set them by hand.
	Lent.Buttons.SetNum(GloamConst::SpellButtons);
	for (EGloamSpell& Button : Lent.Buttons)
	{
		if (Button != EGloamSpell::None && Lent.SpellRanks.Contains(Button)) { continue; }
		Button = EGloamSpell::None;
	}
	for (const EGloamSpell Skill : Row.Spells)
	{
		const int32 Free = Lent.Buttons.Find(EGloamSpell::None);
		if (Free == INDEX_NONE) { break; }
		if (Skill != Row.Spells[0] && Lent.SpellRanks.Contains(Skill) && !Lent.Buttons.Contains(Skill)) { Lent.Buttons[Free] = Skill; }
	}
}

// ---------------------------------------------------------------- Points

GloamDaily::FPoints GloamDaily::PointsFor(const FRun& Run, const FPlan& Plan)
{
	FPoints Points;
	// Time and standing count at the end only, or the quickest way to points would be a leap into the first fight.
	const bool bThere = Run.bReached && !Run.bFell;
	if (bThere)
	{
		const float Par = FMath::Max(Plan.Par, 1.f);
		const float Seconds = FMath::IsFinite(Run.Seconds) ? FMath::Clamp(Run.Seconds, 0.f, static_cast<float>(GloamDailyLocal::MostSeconds)) : static_cast<float>(GloamDailyLocal::MostSeconds);
		Points.Reached = 1000;
		Points.Time = FMath::RoundToInt32(600.f * FMath::Clamp(1.5f - Seconds / Par, 0.f, 1.f));        // all of it at half of par, none at half more
		Points.Standing = 100;
	}
	Points.Reactions = 40 * FMath::Min(Run.Reactions.Num(), 25);
	Points.Blows = -5 * FMath::Clamp(Run.Blows, 0, 100000);
	Points.Sum = FMath::Max(0, Points.Reached + Points.Time + Points.Standing + Points.Reactions + Points.Blows);
	return Points;
}

// ---------------------------------------------------------------- Results

const FGloamDay* GloamDaily::Best(const FGloamHarbourSave& Harbour, int32 Date, EGloamHeroClass Class)
{
	return Harbour.Days.FindByPredicate([Date, Class](const FGloamDay& Each) { return Each.Date == Date && Each.Class == Class; });
}

const FGloamDay* GloamDaily::BestOfDay(const FGloamHarbourSave& Harbour, int32 Date)
{
	const FGloamDay* Found = nullptr;
	for (const FGloamDay& Each : Harbour.Days)
	{
		if (Each.Date == Date && (!Found || Each.Best > Found->Best)) { Found = &Each; }
	}
	return Found;
}

bool GloamDaily::HasDived(const FGloamHarbourSave& Harbour, int32 Date) { return BestOfDay(Harbour, Date) != nullptr; }

int32 GloamDaily::DaysInRow(const FGloamHarbourSave& Harbour, int32 Date)
{
	int32 Day = HasDived(Harbour, Date) ? Date : Date - 1;
	int32 Row = 0;
	while (Row < MostDays && HasDived(Harbour, Day)) { ++Row; --Day; }
	return Row;
}

bool GloamDaily::Note(FGloamHarbourSave& Harbour, int32 Date, EGloamHeroClass Class, int32 Points, float Seconds)
{
	if (Date <= 0 || Class >= EGloamHeroClass::Count) { return false; }
	const int32 Score = FMath::Clamp(Points, 0, 100000);
	const float Took = FMath::IsFinite(Seconds) ? FMath::Clamp(Seconds, 0.f, static_cast<float>(GloamDailyLocal::MostSeconds)) : 0.f;
	if (FGloamDay* Old = Harbour.Days.FindByPredicate([Date, Class](const FGloamDay& Each) { return Each.Date == Date && Each.Class == Class; }))
	{
		if (Score <= Old->Best) { return false; }
		Old->Best = Score;
		Old->Seconds = Took;
		return true;
	}
	if (Harbour.Days.Num() >= MostDays)
	{
		// The oldest goes. A clock that was set back must not push newer days out, or their boxes could be had again.
		int32 Oldest = 0;
		for (int32 Index = 1; Index < Harbour.Days.Num(); ++Index) { if (Harbour.Days[Index].Date < Harbour.Days[Oldest].Date) { Oldest = Index; } }
		if (Harbour.Days[Oldest].Date >= Date) { return false; }
		Harbour.Days.RemoveAt(Oldest);
	}
	FGloamDay& Made = Harbour.Days.AddDefaulted_GetRef();
	Made.Date = Date;
	Made.Class = Class;
	Made.Best = Score;
	Made.Seconds = Took;
	return true;
}

int32 GloamDaily::BoxOf(const FGloamHarbourSave& Harbour, int32 Date)
{
	for (int32 Day = Date - BoxWaits + 1; Day <= Date; ++Day)
	{
		bool bDived = false;
		bool bOpened = false;
		for (const FGloamDay& Each : Harbour.Days)
		{
			if (Each.Date != Day) { continue; }
			bDived = true;
			bOpened |= Each.bBox;
		}
		if (bDived && !bOpened) { return Day; }
	}
	return 0;
}

TArray<EGloamPart> GloamDaily::BoxChoices(const FGloamHeroSave& Own)
{
	TArray<EGloamPart> Made;
	for (int32 Floor = 1; Floor <= FMath::Clamp(Own.DeepestFloor, 1, 200); Floor += GloamConst::BossEvery)
	{
		const EGloamPart Part = GloamParts::OfRegion(GloamChart::BiomeAt(Own, Floor));
		if (Part != EGloamPart::None) { Made.AddUnique(Part); }
	}
	return Made;
}

FGloamLens GloamDaily::BoxLens(const FGloamHeroSave& Own, int32 Date)
{
	FRandomStream Rng(GloamDailyLocal::Mix(Date, static_cast<uint32>(Own.HeroSeed) ^ 0x426F78u));
	return GloamRules::RollLens(Rng, FMath::Clamp(Own.DeepestFloor, 1, 900), 0.f);
}

bool GloamDaily::OpenBox(FGloamHeroSave& Own, FGloamHarbourSave& Harbour, int32 Date, EGloamPart Part)
{
	if (Date <= 0 || Own.Lenses.Num() >= GloamErrands::TrayRoom(Own) || !BoxChoices(Own).Contains(Part)) { return false; }
	FGloamDay* Day = nullptr;
	for (FGloamDay& Each : Harbour.Days)
	{
		if (Each.Date != Date) { continue; }
		if (Each.bBox) { return false; }
		Day = &Each;
	}
	if (!Day) { return false; }
	Day->bBox = true;
	GloamParts::Add(Own, Part, BoxParts);
	Own.Lenses.Add(BoxLens(Own, Date));
	return true;
}

#undef LOCTEXT_NAMESPACE
