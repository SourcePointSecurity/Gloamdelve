// See GloamCabin.h.
#include "GloamCabin.h"

#include "GloamHome.h"
#include "GloamRules.h"
#include "Math/RandomStream.h"
#include "Rules/GloamParts.h"

#define LOCTEXT_NAMESPACE "GloamCabin"

namespace GloamCabinLocal
{
	constexpr int32 TopBank = 1000000000;
	// Trophies that have to hang before each thing after the first three comes: a new one with every trophy at first, then slower.
	constexpr int32 Steps[] = { 1, 2, 3, 4, 6, 8, 10 };

	struct FRoom { const TCHAR* Set; FText Name; };
	const TArray<FRoom>& RoomRows()
	{
		static const TArray<FRoom> Rows =
		{
			{ TEXT("Theatre"),       LOCTEXT("RoomTheatre", "a theater with a chandelier") },
			{ TEXT("Fountain"),      LOCTEXT("RoomFountain", "a fountain, good for one drink") },
			{ TEXT("GearHall"),      LOCTEXT("RoomGearHall", "a hall of gears and steam") },
			{ TEXT("OrganLoft"),     LOCTEXT("RoomOrganLoft", "an organ loft") },
			{ TEXT("OilStore"),      LOCTEXT("RoomOilStore", "a store of oil barrels") },
			{ TEXT("GlobeRoom"),     LOCTEXT("RoomGlobeRoom", "a globe that knows the way down") },
			{ TEXT("Lift"),          LOCTEXT("RoomLift", "a lift that comes back with company and a chest") },
			{ TEXT("TurnLight"),     LOCTEXT("RoomTurnLight", "a turning light that dazzles") },
			{ TEXT("ChandelierHall"), LOCTEXT("RoomChandelierHall", "a hall of chandeliers") },
			{ TEXT("VoltBath"),      LOCTEXT("RoomVoltBath", "a bath with volt in it") },
			{ TEXT("BarrelRun"),     LOCTEXT("RoomBarrelRun", "barrels that roll away from a blow") },
			{ TEXT("BookTowers"),    LOCTEXT("RoomBookTowers", "towers of books that fall") },
		};
		return Rows;
	}
}

const GloamCabin::FThing* GloamCabin::Find(FName Id)
{
	return Id.IsNone() ? nullptr : Things().FindByPredicate([Id](const FThing& Row) { return Row.Id == Id; });
}

bool GloamCabin::HasCabin(const FGloamHeroSave& Hero) { return Hero.BossesFelled > 0; }

TArray<FName> GloamCabin::OrderOf(int32 HeroSeed)
{
	TArray<FName> Names;
	for (const FThing& Row : Things()) { Names.Add(Row.Id); }
	FGloamHeroSave Born;
	Born.HeroSeed = HeroSeed;
	FRandomStream Rng(GloamHome::Dice(Born, TEXT("Cabin")));
	for (int32 Index = Names.Num() - 1; Index > 0; --Index) { Names.Swap(Index, Rng.RandRange(0, Index)); }
	return Names;
}

int32 GloamCabin::NextAt(const FGloamHeroSave& Hero)
{
	const int32 Have = Hero.Home.Things.Num() - FirstThings;
	if (Have < 0) { return 0; }
	return Hero.Home.Things.Num() < Things().Num() && Have < static_cast<int32>(UE_ARRAY_COUNT(GloamCabinLocal::Steps)) ? GloamCabinLocal::Steps[Have] : 0;
}

bool GloamCabin::Grow(FGloamHeroSave& Hero)
{
	if (!HasCabin(Hero)) { return false; }
	int32 Due = FirstThings;
	for (const int32 Step : GloamCabinLocal::Steps) { Due += Hero.Home.Trophies.Num() >= Step ? 1 : 0; }
	bool bCame = false;
	for (const FName& Id : OrderOf(Hero.HeroSeed))
	{
		if (Hero.Home.Things.Num() >= Due) { break; }
		if (Hero.Home.Things.Contains(Id)) { continue; }
		Hero.Home.Things.Add(Id);
		if (Hero.Home.Standing.Num() < Places) { Hero.Home.Standing.Add(Id); }       // as long as there is room, nobody has to carry anything
		bCame = true;
	}
	return bCame;
}

bool GloamCabin::Stand(FGloamHeroSave& Hero, FName Thing, int32 Place)
{
	TArray<FName>& Standing = Hero.Home.Standing;
	if (Place < 0 || Place >= Places || !Find(Thing) || !Hero.Home.Things.Contains(Thing) || Standing.Contains(Thing)) { return false; }
	if (Standing.IsValidIndex(Place))
	{
		// What has begun to come true stays until the descent is over, or one thing would give two choices.
		if (Hero.Home.Spent.Contains(Standing[Place])) { return false; }
		Pick(Hero, Standing[Place], NAME_None);
		Standing[Place] = Thing;
	}
	else { Standing.Add(Thing); }
	return true;
}

bool GloamCabin::PutAway(FGloamHeroSave& Hero, FName Thing)
{
	if (!Stands(Hero, Thing) || Hero.Home.Spent.Contains(Thing)) { return false; }
	Pick(Hero, Thing, NAME_None);
	return Hero.Home.Standing.Remove(Thing) > 0;
}

bool GloamCabin::Stands(const FGloamHeroSave& Hero, FName Thing) { return Find(Thing) && Hero.Home.Standing.Contains(Thing); }

// ---------------------------------------------------------------- Trophies

FName GloamCabin::TrophyOf(EGloamFoeKind Boss)
{
	switch (Boss)
	{
	case EGloamFoeKind::OldMeridian:    return TEXT("OldMeridian");
	case EGloamFoeKind::Underbloom:     return TEXT("Underbloom");
	case EGloamFoeKind::Lampwright:     return TEXT("Lampwright");
	case EGloamFoeKind::MotherNacre:    return TEXT("MotherNacre");
	case EGloamFoeKind::ChoirmasterEbb: return TEXT("ChoirmasterEbb");
	case EGloamFoeKind::OrphanEngine:   return TEXT("OrphanEngine");
	case EGloamFoeKind::MayorOfTin:     return TEXT("MayorOfTin");
	case EGloamFoeKind::TheDream:       return TEXT("TheDream");
	default:                            return NAME_None;
	}
}

FText GloamCabin::TrophyName(FName Trophy)
{
	if (Trophy == FName(TEXT("OldMeridian")))    { return LOCTEXT("TrophyMeridian", "The hour hand of Old Meridian"); }
	if (Trophy == FName(TEXT("Underbloom")))     { return LOCTEXT("TrophyBloom", "A pressed petal, as long as an arm"); }
	if (Trophy == FName(TEXT("Lampwright")))     { return LOCTEXT("TrophyLampwright", "The Lampwright's snuffer"); }
	if (Trophy == FName(TEXT("MotherNacre")))    { return LOCTEXT("TrophyNacre", "One half of a shell"); }
	if (Trophy == FName(TEXT("ChoirmasterEbb"))) { return LOCTEXT("TrophyEbb", "The last page of the hymn"); }
	if (Trophy == FName(TEXT("OrphanEngine")))   { return LOCTEXT("TrophyOrphan", "A furnace door that still ticks"); }
	if (Trophy == FName(TEXT("MayorOfTin")))     { return LOCTEXT("TrophyMayor", "A tin hat with a dent in it"); }
	if (Trophy == FName(TEXT("TheDream")))       { return LOCTEXT("TrophyDream", "A window that shows another room"); }
	return Trophy.IsNone() ? FText::GetEmpty() : LOCTEXT("TrophyOther", "Something large, under a cloth");       // of a boss that a later build knows
}

bool GloamCabin::MayTake(const FGloamHeroSave& Hero, FName Trophy) { return !Trophy.IsNone() && !Hero.Home.Trophies.Contains(Trophy); }

bool GloamCabin::Hang(FGloamHeroSave& Hero, FName Trophy)
{
	if (!MayTake(Hero, Trophy)) { return false; }
	Hero.Home.Trophies.Add(Trophy);
	Grow(Hero);
	return true;
}

// ---------------------------------------------------------------- Choices

bool GloamCabin::MayPick(const FGloamHeroSave& Hero, FName Thing) { return Stands(Hero, Thing) && !Hero.Home.Spent.Contains(Thing); }

bool GloamCabin::Pick(FGloamHeroSave& Hero, FName Thing, FName Answer)
{
	if (!MayPick(Hero, Thing)) { return false; }
	// What was heard cannot be unheard: one floor, or trying all three would tell of all three.
	if (Thing == FName(TEXT("Radio")) && !Picked(Hero, Thing).IsNone()) { return false; }
	const bool bBox = Thing == FName(TEXT("Strongbox"));
	if (Answer.IsNone())
	{
		if (bBox && Hero.Home.Banked > 0)
		{
			Hero.Filings = static_cast<int32>(FMath::Min(static_cast<int64>(Hero.Filings) + Hero.Home.Banked, static_cast<int64>(2000000000)));
			Hero.Home.Banked = 0;
		}
		return Hero.Home.Picks.Remove(Thing) > 0;
	}
	if (!Find(Thing)->Answers.ContainsByPredicate([Answer](const FAnswer& One) { return One.Id == Answer; })) { return false; }
	if (bBox)
	{
		Pick(Hero, Thing, NAME_None);                   // first everything back, so that half is always half of all
		const int32 Put = FMath::Min(Hero.Filings / (Answer == FName(TEXT("Half")) ? 2 : 10), GloamCabinLocal::TopBank);
		if (Put <= 0) { return false; }
		Hero.Filings -= Put;
		Hero.Home.Banked = Put;
	}
	Hero.Home.Picks.Add(Thing, Answer);
	Hero.Home.PicksFor = Hero.Home.Descent;
	if (Thing == FName(TEXT("TackleBox"))) { Hero.Home.Doubled = DoubledFinds; }
	return true;
}

FName GloamCabin::Picked(const FGloamHeroSave& Hero, FName Thing)
{
	const FName* Found = Hero.Home.PicksFor == Hero.Home.Descent && MayPick(Hero, Thing) ? Hero.Home.Picks.Find(Thing) : nullptr;
	return Found ? *Found : FName(NAME_None);
}

int32 GloamCabin::Unpicked(const FGloamHeroSave& Hero)
{
	int32 Count = 0;
	for (const FName& Thing : Hero.Home.Standing) { Count += MayPick(Hero, Thing) && Picked(Hero, Thing).IsNone() ? 1 : 0; }
	return Count;
}

bool GloamCabin::Spend(FGloamHeroSave& Hero, FName Thing)
{
	if (Picked(Hero, Thing).IsNone()) { return false; }
	Hero.Home.Spent.Add(Thing);
	return true;
}

int32 GloamCabin::FloorOf(FName Answer)
{
	const TCHAR* Names[] = { TEXT("One"), TEXT("Two"), TEXT("Three"), TEXT("Four") };
	for (int32 Index = 0; Index < 4; ++Index) { if (Answer == FName(Names[Index])) { return Index + 1; } }
	return 0;
}

const TArray<FName>& GloamCabin::Rooms()
{
	static const TArray<FName> Names = []
	{
		TArray<FName> Out;
		for (const GloamCabinLocal::FRoom& Row : GloamCabinLocal::RoomRows()) { Out.Add(FName(Row.Set)); }
		return Out;
	}();
	return Names;
}

FText GloamCabin::RoomName(FName Room)
{
	for (const GloamCabinLocal::FRoom& Row : GloamCabinLocal::RoomRows()) { if (Room == FName(Row.Set)) { return Row.Name; } }
	return FText::GetEmpty();
}

FName GloamCabin::RoomFor(const FGloamHeroSave& Hero, FName Answer)
{
	const int32 Which = Answer == FName(TEXT("A")) ? 0 : Answer == FName(TEXT("B")) ? 1 : Answer == FName(TEXT("C")) ? 2 : INDEX_NONE;
	if (Which == INDEX_NONE) { return NAME_None; }
	TArray<FName> Hat = Rooms();
	FRandomStream Rng(GloamHome::Dice(Hero, TEXT("MapTable"), Hero.Home.Descent));
	for (int32 Index = Hat.Num() - 1; Index > 0; --Index) { Hat.Swap(Index, Rng.RandRange(0, Index)); }
	return Hat[Which];
}

FText GloamCabin::AnswerText(const FGloamHeroSave& Hero, const FThing& Thing, const FAnswer& Answer)
{
	if (Thing.Id == FName(TEXT("MapTable"))) { return RoomName(RoomFor(Hero, Answer.Id)); }
	if (Thing.Id == FName(TEXT("Strongbox")))
	{
		const int32 All = static_cast<int32>(FMath::Min(static_cast<int64>(Hero.Filings) + Hero.Home.Banked, static_cast<int64>(1000000000)));
		const int32 Put = All / (Answer.Id == FName(TEXT("Half")) ? 2 : 10);
		return FText::Format(LOCTEXT("Bank", "{0}: {1} now, {2} after the boss"), Answer.Words, Put, Put + Put / 6);
	}
	return Answer.Words;
}

EGloamPart GloamCabin::Doubles(const FGloamHeroSave& Hero, EGloamPart Found)
{
	const FName Answer = Picked(Hero, TEXT("TackleBox"));
	if (Answer.IsNone() || Hero.Home.Doubled <= 0) { return EGloamPart::None; }
	const GloamParts::EGroup Wanted = Answer == FName(TEXT("Foe")) ? GloamParts::EGroup::Foe : GloamParts::EGroup::Region;
	return GloamParts::GroupOf(Found) == Wanted ? Found : EGloamPart::None;
}

void GloamCabin::NoteDouble(FGloamHeroSave& Hero)
{
	if (--Hero.Home.Doubled > 0) { return; }
	Hero.Home.Doubled = 0;
	Spend(Hero, TEXT("TackleBox"));
}

FGloamAffix GloamCabin::BiteLine(const FGloamHeroSave& Hero)
{
	FGloamAffix Out;
	const FName Answer = Picked(Hero, TEXT("Whetstone"));
	if (Answer.IsNone()) { return Out; }
	Out.Stat = Answer == FName(TEXT("Ember")) ? EGloamStat::EmberPower : Answer == FName(TEXT("Brine")) ? EGloamStat::BrinePower
		: Answer == FName(TEXT("Volt")) ? EGloamStat::VoltPower : EGloamStat::ForcePower;
	Out.Value = Bite;
	return Out;
}

void GloamCabin::EndDescent(FGloamHeroSave& Hero)
{
	FGloamHome& Home = Hero.Home;
	if (Home.Banked > 0)
	{
		Hero.Filings = static_cast<int32>(FMath::Min(static_cast<int64>(Hero.Filings) + Home.Banked + Home.Banked / 6, static_cast<int64>(2000000000)));
		Home.Banked = 0;
	}
	Home.Picks.Empty();
	Home.Spent.Empty();
	Home.Doubled = 0;
	Home.PicksFor = Home.Descent;
	Grow(Hero);
}

#undef LOCTEXT_NAMESPACE
