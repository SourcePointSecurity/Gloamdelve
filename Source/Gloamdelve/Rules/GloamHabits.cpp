// Thirty-six habits. Each has a gift and a price, and both of them ask the hero to do something, not only to be stronger.
// What the last ten levels were like makes the habits that fit four times as likely. The figures are weighed in GloamLifeTests.cpp.
#include "Rules/GloamHome.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamLifeInner.h"

#define LOCTEXT_NAMESPACE "GloamHabits"

namespace GloamHabitsLocal
{
	using EWhat = EGloamLifeWhat;
	using EWhen = EGloamLifeWhen;
	using FHabit = GloamLife::FHabit;
	using FCue = GloamLife::FCue;

	constexpr float FitWeight = 4.f;

	FHabit Make(const TCHAR* Id, const FText& Name, const FText& Gift, const FText& Price, const TArray<FGloamLifeEffect>& Effects, const FCue& Cue, EGloamLifeGift Special = EGloamLifeGift::None)
	{
		FHabit Out;
		Out.Id = FName(Id);
		Out.Name = Name;
		Out.Gift = Gift;
		Out.Price = Price;
		Out.Effects = Effects;
		Out.Cue = Cue;
		Out.Special = Special;
		return Out;
	}

	FCue More(const TCHAR* Count, const TCHAR* Per, float Than, const FText& Why) { FCue Out; Out.Count = Count; Out.Per = Per; Out.Than = Than; Out.Why = Why; return Out; }
	FCue Less(const TCHAR* Count, const TCHAR* Per, float Than, const FText& Why) { FCue Out = More(Count, Per, Than, Why); Out.bLess = true; return Out; }

	// What the hand counts for this: see UGloamLifeHand. Seconds of fights, blows, foes, floors.
	const TCHAR* const Foes = TEXT("Foes");
	const TCHAR* const Floors = TEXT("Floors");
	const TCHAR* const Fight = TEXT("FightSeconds");
	const TCHAR* const Used = TEXT("SkillsUsed");

	const TArray<FHabit>& Table()
	{
		static const TArray<FHabit> Rows =
		{
			// ---- Where the harm comes from
			Make(TEXT("BadNeighbour"), LOCTEXT("BadNeighbour", "Bad neighbor"), LOCTEXT("BadNeighbourGift", "Traps and hazards hurt foes 60% more"), LOCTEXT("BadNeighbourPrice", "They hurt you 55% more"),
				{ { EWhat::HazardFoe, 0.60f }, { EWhat::HazardHero, 0.55f } }, More(TEXT("HazardFell"), Foes, 0.05f, LOCTEXT("BadNeighbourWhy", "Many of your foes fell to traps"))),
			Make(TEXT("Chemist"), LOCTEXT("Chemist", "Mixer of waters"), LOCTEXT("ChemistGift", "Reactions reach a quarter further"), LOCTEXT("ChemistPrice", "Foes without an ailment take 5% less from you"),
				{ { EWhat::React, 0.25f }, { EWhat::Strike, -0.05f, EWhen::Sound } }, More(TEXT("Reactions"), Floors, 4.f, LOCTEXT("ChemistWhy", "You like it when elements meet"))),
			Make(TEXT("Vulture"), LOCTEXT("Vulture", "Circling bird"), LOCTEXT("VultureGift", "Foes with an ailment take 7% more"), LOCTEXT("VulturePrice", "Foes without a scratch take 15% less"),
				{ { EWhat::Strike, 0.07f, EWhen::Ailing }, { EWhat::Strike, -0.15f, EWhen::Fresh } }, More(TEXT("AilingFell"), Foes, 0.55f, LOCTEXT("VultureWhy", "Most of your foes were ailing when they fell"))),
			Make(TEXT("FirstWord"), LOCTEXT("FirstWord", "The first word"), LOCTEXT("FirstWordGift", "Foes without a scratch take 21% more"), LOCTEXT("FirstWordPrice", "Foes with an ailment take 5% less"),
				{ { EWhat::Strike, 0.21f, EWhen::Fresh }, { EWhat::Strike, -0.05f, EWhen::Ailing } }, More(TEXT("OneBlowFell"), Foes, 0.25f, LOCTEXT("FirstWordWhy", "Many fell before they had seen you"))),

			// ---- Tonics and health
			Make(TEXT("LastSip"), LOCTEXT("LastSip", "Last sip"), LOCTEXT("LastSipGift", "Under 30% health you strike 18% harder"), LOCTEXT("LastSipPrice", "A tonic takes 5 seconds longer to work"),
				{ { EWhat::Strike, 0.18f, EWhen::LowHealth }, { EWhat::TonicSeconds, 5.f } }, Less(TEXT("Tonics"), Floors, 0.7f, LOCTEXT("LastSipWhy", "You bring your tonics home again"))),
			Make(TEXT("Thirsty"), LOCTEXT("Thirsty", "Always thirsty"), LOCTEXT("ThirstyGift", "You carry one tonic more"), LOCTEXT("ThirstyPrice", "Each of them heals a fifth less"),
				{ { EWhat::Tonics, 1.f }, { EWhat::Tonic, -0.20f } }, More(TEXT("Tonics"), Floors, 2.f, LOCTEXT("ThirstyWhy", "You drink a great deal"))),
			Make(TEXT("CloseCalls"), LOCTEXT("CloseCalls", "Close calls"), LOCTEXT("CloseCallsGift", "Under 30% health blows hurt you 20% less"), LOCTEXT("CloseCallsPrice", "Everything heals you 8% less"),
				{ { EWhat::Hurt, -0.20f, EWhen::LowHealth }, { EWhat::Heal, -0.08f } }, More(TEXT("LowSeconds"), Fight, 0.15f, LOCTEXT("CloseCallsWhy", "You live at the edge"))),
			Make(TEXT("CleanShirt"), LOCTEXT("CleanShirt", "Clean shirt"), LOCTEXT("CleanShirtGift", "Over 90% health you strike 8% harder"), LOCTEXT("CleanShirtPrice", "For 3 seconds after a blow the next one hurts 11% more"),
				{ { EWhat::Strike, 0.08f, EWhen::FullHealth }, { EWhat::Hurt, 0.11f, EWhen::AfterHurt } }, Less(TEXT("HarmPercent"), Floors, 90.f, LOCTEXT("CleanShirtWhy", "Hardly anything touches you"))),
			Make(TEXT("ThickHide"), LOCTEXT("ThickHide", "Thick hide"), LOCTEXT("ThickHideGift", "For 3 seconds after a blow the next one hurts 9% less"), LOCTEXT("ThickHidePrice", "You walk 3% slower"),
				{ { EWhat::Hurt, -0.09f, EWhen::AfterHurt }, { EWhat::Speed, -0.03f } }, More(TEXT("HarmPercent"), Floors, 260.f, LOCTEXT("ThickHideWhy", "You take a lot, and stay"))),

			// ---- Feet
			Make(TEXT("SoftFeet"), LOCTEXT("SoftFeet", "Soft feet"), LOCTEXT("SoftFeetGift", "Foes notice you from 40% less far"), LOCTEXT("SoftFeetPrice", "Your dodge comes back 15% slower"),
				{ { EWhat::Wake, -0.40f }, { EWhat::DodgeRest, 0.15f } }, More(TEXT("SleeperFell"), Foes, 0.12f, LOCTEXT("SoftFeetWhy", "Many fell in their sleep"))),
			Make(TEXT("Dancer"), LOCTEXT("Dancer", "Never in one place"), LOCTEXT("DancerGift", "Your dodge comes back 15% sooner"), LOCTEXT("DancerPrice", "Standing still you strike 6% weaker"),
				{ { EWhat::DodgeRest, -0.15f }, { EWhat::Strike, -0.06f, EWhen::Still } }, More(TEXT("Dodges"), Fight, 0.18f, LOCTEXT("DancerWhy", "You dodge all the time"))),
			Make(TEXT("Rooted"), LOCTEXT("Rooted", "Good ground"), LOCTEXT("RootedGift", "Standing still you strike 8% harder"), LOCTEXT("RootedPrice", "Your dodge comes back 15% slower"),
				{ { EWhat::Strike, 0.08f, EWhen::Still }, { EWhat::DodgeRest, 0.15f } }, More(TEXT("StillSeconds"), Fight, 0.40f, LOCTEXT("RootedWhy", "You fight where you stand"))),
			Make(TEXT("LastMoment"), LOCTEXT("LastMoment", "At the last moment"), LOCTEXT("LastMomentGift", "The last moment for a dodge is 0.04 seconds longer"), LOCTEXT("LastMomentPrice", "Your dodge comes back 10% slower"),
				{ { EWhat::LateWindow, 0.04f }, { EWhat::DodgeRest, 0.10f } }, More(TEXT("LateDodges"), Floors, 3.f, LOCTEXT("LastMomentWhy", "You wait until you see their eyes"))),
			Make(TEXT("QuickVisitor"), LOCTEXT("QuickVisitor", "Not staying long"), LOCTEXT("QuickVisitorGift", "While nobody is after you, you walk 7% faster"), LOCTEXT("QuickVisitorPrice", "You find 20% fewer filings"),
				{ { EWhat::Speed, 0.07f, EWhen::Calm }, { EWhat::Filings, -0.20f } }, Less(Foes, Floors, 22.f, LOCTEXT("QuickVisitorWhy", "You leave most floors half awake"))),

			// ---- Distance and eyes
			Make(TEXT("LongStare"), LOCTEXT("LongStare", "Long stare"), LOCTEXT("LongStareGift", "The foe you hold your eye on takes 8% more"), LOCTEXT("LongStarePrice", "All the others hurt you 11% more"),
				{ { EWhat::Strike, 0.08f, EWhen::Locked }, { EWhat::Hurt, 0.11f, EWhen::NotLocked } }, More(TEXT("LockSeconds"), Fight, 0.45f, LOCTEXT("LongStareWhy", "You seldom look away"))),
			Make(TEXT("ElbowRoom"), LOCTEXT("ElbowRoom", "Elbow room"), LOCTEXT("ElbowRoomGift", "Foes within arm's reach take 8% more"), LOCTEXT("ElbowRoomPrice", "Foes far away take 15% less"),
				{ { EWhat::Strike, 0.08f, EWhen::Near }, { EWhat::Strike, -0.15f, EWhen::Far } }, More(TEXT("NearFell"), Foes, 0.60f, LOCTEXT("ElbowRoomWhy", "You like them close"))),
			Make(TEXT("LongArm"), LOCTEXT("LongArm", "Long arm"), LOCTEXT("LongArmGift", "Foes far away take 14% more"), LOCTEXT("LongArmPrice", "Foes within arm's reach hurt you 9% more"),
				{ { EWhat::Strike, 0.14f, EWhen::Far }, { EWhat::Hurt, 0.09f, EWhen::Near } }, More(TEXT("FarFell"), Foes, 0.30f, LOCTEXT("LongArmWhy", "Few of them reached you"))),
			Make(TEXT("Herder"), LOCTEXT("Herder", "Herder"), LOCTEXT("HerderGift", "Among four foes or more you strike 9% harder"), LOCTEXT("HerderPrice", "Against a single one 11% weaker"),
				{ { EWhat::Strike, 0.09f, EWhen::Crowd }, { EWhat::Strike, -0.11f, EWhen::Alone } }, More(TEXT("CrowdFell"), Foes, 0.45f, LOCTEXT("HerderWhy", "You bring them together first"))),
			Make(TEXT("OneToOne"), LOCTEXT("OneToOne", "One at a time"), LOCTEXT("OneToOneGift", "Against a single foe you strike 11% harder"), LOCTEXT("OneToOnePrice", "Among four or more blows hurt you 9% more"),
				{ { EWhat::Strike, 0.11f, EWhen::Alone }, { EWhat::Hurt, 0.09f, EWhen::Crowd } }, More(TEXT("AloneFell"), Foes, 0.35f, LOCTEXT("OneToOneWhy", "You wait until one is alone"))),
			Make(TEXT("BigGame"), LOCTEXT("BigGame", "Big game"), LOCTEXT("BigGameGift", "Elites take 10% more from you"), LOCTEXT("BigGamePrice", "Common foes hurt you 7% more"),
				{ { EWhat::Strike, 0.10f, EWhen::Elite }, { EWhat::Hurt, 0.07f, EWhen::Common } }, More(TEXT("Elites"), Foes, 0.07f, LOCTEXT("BigGameWhy", "You go for the large ones"))),

			// ---- Skills
			Make(TEXT("Showman"), LOCTEXT("Showman", "Showman"), LOCTEXT("ShowmanGift", "Five skills on one elite, and it drops one thing more"), LOCTEXT("ShowmanPrice", "In the first 8 seconds elites strike you 12% harder"),
				{ { EWhat::Hurt, 0.12f, EWhen::Early, EWhen::Elite } }, More(TEXT("SkillKinds"), Floors, 5.f, LOCTEXT("ShowmanWhy", "You show them everything you have")), EGloamLifeGift::FiveSkills),
			Make(TEXT("OneSong"), LOCTEXT("OneSong", "One song"), LOCTEXT("OneSongGift", "A skill used twice running strikes 8% harder"), LOCTEXT("OneSongPrice", "All skills come back 5% later"),
				{ { EWhat::Strike, 0.08f, EWhen::SameSkill }, { EWhat::Cooldown, 0.05f } }, More(TEXT("SameUsed"), Used, 0.50f, LOCTEXT("OneSongWhy", "You know what works"))),
			Make(TEXT("Juggler"), LOCTEXT("Juggler", "Juggler"), LOCTEXT("JugglerGift", "A skill after another one strikes 8% harder"), LOCTEXT("JugglerPrice", "The same twice running strikes 12% weaker"),
				{ { EWhat::Strike, 0.08f, EWhen::OtherSkill }, { EWhat::Strike, -0.12f, EWhen::SameSkill } }, Less(TEXT("SameUsed"), Used, 0.25f, LOCTEXT("JugglerWhy", "You never do a thing twice"))),
			Make(TEXT("Whetstone"), LOCTEXT("Whetstone", "Whetstone"), LOCTEXT("WhetstoneGift", "Your basic attack strikes 11% harder"), LOCTEXT("WhetstonePrice", "All skills come back 7% later"),
				{ { EWhat::Strike, 0.11f, EWhen::Basic }, { EWhat::Cooldown, 0.07f } }, More(TEXT("BasicBlows"), TEXT("Blows"), 0.60f, LOCTEXT("WhetstoneWhy", "Your plainest blow did most of the work"))),
			Make(TEXT("FullKettle"), LOCTEXT("FullKettle", "Full kettle"), LOCTEXT("FullKettleGift", "With a full gauge you strike 13% harder"), LOCTEXT("FullKettlePrice", "Nearly empty, 12% weaker"),
				{ { EWhat::Strike, 0.13f, EWhen::FullGauge }, { EWhat::Strike, -0.12f, EWhen::LowGauge } }, More(TEXT("FullSeconds"), Fight, 0.30f, LOCTEXT("FullKettleWhy", "You like to have something left"))),
			Make(TEXT("EmptyPocket"), LOCTEXT("EmptyPocket", "Empty pocket"), LOCTEXT("EmptyPocketGift", "With a gauge nearly empty you strike 10% harder"), LOCTEXT("EmptyPocketPrice", "Your gauge fills 8% slower"),
				{ { EWhat::Strike, 0.10f, EWhen::LowGauge }, { EWhat::Gauge, -0.08f } }, More(TEXT("EmptySeconds"), Fight, 0.30f, LOCTEXT("EmptyPocketWhy", "You spend all of it"))),
			Make(TEXT("NeatEnd"), LOCTEXT("NeatEnd", "A neat end"), LOCTEXT("NeatEndGift", "A finishing move gives 12 of your gauge"), LOCTEXT("NeatEndPrice", "Bosses take 4% less from you"),
				{ { EWhat::Strike, -0.04f, EWhen::Boss } }, More(TEXT("Finishers"), Floors, 2.f, LOCTEXT("NeatEndWhy", "You like to finish things properly")), EGloamLifeGift::FinisherFills),

			// ---- How long it takes
			Make(TEXT("ShortFuse"), LOCTEXT("ShortFuse", "Short fuse"), LOCTEXT("ShortFuseGift", "In the first 8 seconds of a fight you strike 8% harder"), LOCTEXT("ShortFusePrice", "After 20 seconds 11% weaker"),
				{ { EWhat::Strike, 0.08f, EWhen::Early }, { EWhat::Strike, -0.11f, EWhen::Late } }, Less(Fight, TEXT("Fights"), 11.f, LOCTEXT("ShortFuseWhy", "Your fights are short"))),
			Make(TEXT("SlowBurn"), LOCTEXT("SlowBurn", "Slow burn"), LOCTEXT("SlowBurnGift", "After 20 seconds of a fight you strike 15% harder"), LOCTEXT("SlowBurnPrice", "In the first 8 seconds 7% weaker"),
				{ { EWhat::Strike, 0.15f, EWhen::Late }, { EWhat::Strike, -0.07f, EWhen::Early } }, More(Fight, TEXT("Fights"), 20.f, LOCTEXT("SlowBurnWhy", "Your fights take their time"))),

			// ---- Things
			Make(TEXT("Packrat"), LOCTEXT("Packrat", "Packrat"), LOCTEXT("PackratGift", "One thing more lies in every chest"), LOCTEXT("PackratPrice", "With more than 30 things in your pack you walk 6% slower"),
				{ { EWhat::ChestItems, 1.f }, { EWhat::Speed, -0.06f, EWhen::HeavyPack } }, More(TEXT("Chests"), Floors, 2.f, LOCTEXT("PackratWhy", "You open everything"))),
			Make(TEXT("Breaker"), LOCTEXT("Breaker", "Breaker of things"), LOCTEXT("BreakerGift", "Broken things hide something half again as often"), LOCTEXT("BreakerPrice", "Foes notice you from 20% further away"),
				{ { EWhat::Smash, 0.50f }, { EWhat::Wake, 0.20f } }, More(TEXT("Smashed"), Floors, 14.f, LOCTEXT("BreakerWhy", "Nothing stays whole behind you"))),
			Make(TEXT("WallTapper"), LOCTEXT("WallTapper", "Tapper of walls"), LOCTEXT("WallTapperGift", "One hidden room of each floor stands on your map"), LOCTEXT("WallTapperPrice", "Foes notice you from 12% further away"),
				{ { EWhat::Wake, 0.12f } }, More(TEXT("Secrets"), Floors, 0.5f, LOCTEXT("WallTapperWhy", "You have found many hidden rooms")), EGloamLifeGift::OneSecret),
			Make(TEXT("TidyFloor"), LOCTEXT("TidyFloor", "A tidy floor"), LOCTEXT("TidyFloorGift", "You find a quarter more filings"), LOCTEXT("TidyFloorPrice", "Your luck with rare things is 8% smaller"),
				{ { EWhat::Filings, 0.25f }, { EWhat::Luck, -0.08f } }, More(Foes, Floors, 38.f, LOCTEXT("TidyFloorWhy", "You leave nobody behind"))),
			Make(TEXT("Regular"), LOCTEXT("Regular", "A regular"), LOCTEXT("RegularGift", "The Mooring asks 12% less of you"), LOCTEXT("RegularPrice", "From the third floor without coming home foes strike you 6% harder"),
				{ { EWhat::Price, -0.12f }, { EWhat::Hurt, 0.06f, EWhen::LongAway } }, More(TEXT("HomeVisits"), Floors, 0.40f, LOCTEXT("RegularWhy", "You come home often"))),
			Make(TEXT("FarWalker"), LOCTEXT("FarWalker", "Far walker"), LOCTEXT("FarWalkerGift", "From the third floor without coming home you learn 8% more"), LOCTEXT("FarWalkerPrice", "The Mooring asks 15% more of you"),
				{ { EWhat::Xp, 0.08f, EWhen::LongAway }, { EWhat::Price, 0.15f } }, Less(TEXT("HomeVisits"), Floors, 0.15f, LOCTEXT("FarWalkerWhy", "The harbor seldom sees you"))),
			Make(TEXT("GoodCompany"), LOCTEXT("GoodCompany", "Good company"), LOCTEXT("GoodCompanyGift", "With a friend beside you you strike 7% harder"), LOCTEXT("GoodCompanyPrice", "Alone, blows hurt you 12% more"),
				{ { EWhat::Strike, 0.07f, EWhen::WithFriend }, { EWhat::Hurt, 0.12f, EWhen::NoFriend } }, More(TEXT("FriendFloors"), Floors, 0.50f, LOCTEXT("GoodCompanyWhy", "You seldom go down alone"))),
		};
		return Rows;
	}

	// Nobody is dealt what could do nothing for him now.
	bool MayDeal(const FGloamHeroSave& Hero, const FHabit& Row)
	{
		static const FName Company(TEXT("GoodCompany"));
		return GloamLife::IsThere(Row.Needs) && (Row.Id != Company || Hero.With != EGloamCompanion::None);
	}

	TArray<FName> Fresh(const FGloamHeroSave& Hero, int32 Level, int32 Times)
	{
		TArray<GloamLifeInner::FOne> From;
		for (const FHabit& Each : Table())
		{
			if (!MayDeal(Hero, Each) || Hero.Life.Habits.ContainsByPredicate([&Each](const FGloamLifeHabit& One) { return One.Habit == Each.Id; })) { continue; }
			GloamLifeInner::FOne One;
			One.Id = Each.Id;
			One.Weight = GloamLife::Fits(Hero, Each) ? FitWeight : 1.f;
			From.Add(One);
		}
		FRandomStream Rng(static_cast<int32>(GloamLifeInner::Seed(Hero, TEXT("Habit"), Level * 1000 + Times)));
		return GloamLifeInner::Deal(Rng, From, 3 + GloamHome::MoreCards(Hero));       // Bettany hears both sides
	}

	FName PaidName(int32 Level) { return FName(*(FString(TEXT("Habit")) + FString::FromInt(Level))); }
}

const TArray<GloamLife::FHabit>& GloamLife::Habits() { return GloamHabitsLocal::Table(); }

const GloamLife::FHabit* GloamLife::Habit(FName Id)
{
	return Id.IsNone() ? nullptr : Habits().FindByPredicate([Id](const FHabit& One) { return One.Id == Id; });
}

bool GloamLifeInner::IsHabitLevel(int32 Level)
{
	for (const int32 Each : GloamLife::HabitLevels) { if (Each == Level) { return true; } }
	return false;
}

bool GloamLife::Fits(const FGloamHeroSave& Hero, const FHabit& Row)
{
	if (!Row.Cue.Count || !Row.Cue.Per) { return false; }
	const int32 Per = Lately(Hero, FName(Row.Cue.Per));
	if (Per < 3) { return false; }                      // nothing is known yet: an old hero, or a very new one
	const float Share = static_cast<float>(Lately(Hero, FName(Row.Cue.Count))) / static_cast<float>(Per);
	return Row.Cue.bLess ? Share < Row.Cue.Than : Share > Row.Cue.Than;
}

FName GloamLife::HabitAt(const FGloamHeroSave& Hero, int32 Level)
{
	const FGloamLifeHabit* Found = Hero.Life.Habits.FindByPredicate([Level](const FGloamLifeHabit& One) { return One.Level == Level; });
	return Found ? Found->Habit : FName();
}

int32 GloamLife::HabitDue(const FGloamHeroSave& Hero)
{
	for (const int32 Level : HabitLevels)
	{
		if (Level <= Hero.Level && !Hero.Life.Habits.ContainsByPredicate([Level](const FGloamLifeHabit& One) { return One.Level == Level; })) { return Level; }
	}
	return 0;
}

TArray<FName> GloamLife::HabitCards(FGloamHeroSave& Hero)
{
	FGloamLifeCards& Table = Hero.Life.HabitCards;
	if (Table.Cards.Num() > 0) { return Table.Cards; }
	const int32 Due = HabitDue(Hero);
	if (Due == 0) { return {}; }
	Table.At = Due;
	Table.Cards = GloamHabitsLocal::Fresh(Hero, Due, Hero.Life.Used.FindRef(GloamHabitsLocal::PaidName(Due)));
	return Table.Cards;
}

bool GloamLife::ChooseHabit(FGloamHeroSave& Hero, FName Id)
{
	const TArray<FName> Cards = HabitCards(Hero);
	if (Cards.Num() == 0 || (!Id.IsNone() && !Cards.Contains(Id))) { return false; }
	const int32 Level = Hero.Life.HabitCards.At;
	FGloamLifeHabit* Found = Hero.Life.Habits.FindByPredicate([Level](const FGloamLifeHabit& One) { return One.Level == Level; });
	if (!Id.IsNone() || !Found)                         // no thank you leaves an old habit where it is
	{
		if (!Found)
		{
			Found = &Hero.Life.Habits.AddDefaulted_GetRef();
			Found->Level = Level;
		}
		Found->Habit = Id;
	}
	Hero.Life.Habits.StableSort([](const FGloamLifeHabit& A, const FGloamLifeHabit& B) { return A.Level < B.Level; });
	Hero.Life.HabitCards = FGloamLifeCards();
	return true;
}

int32 GloamLife::ChangePrice(const FGloamHeroSave& Hero) { return 20 * FMath::Clamp(Hero.Level, 1, 100000); }

bool GloamLife::ChangeHabit(FGloamHeroSave& Hero, int32 Level, bool bFree)
{
	const int32 Price = bFree ? 0 : ChangePrice(Hero);
	const bool bThere = Hero.Life.Habits.ContainsByPredicate([Level](const FGloamLifeHabit& One) { return One.Level == Level; });
	if (!bThere || Hero.Filings < Price || HabitDue(Hero) > 0 || Hero.Life.HabitCards.Cards.Num() > 0) { return false; }
	const FName Paid = GloamHabitsLocal::PaidName(Level);
	const int32 Times = Hero.Life.Used.FindRef(Paid) + 1;
	const TArray<FName> Cards = GloamHabitsLocal::Fresh(Hero, Level, Times);
	if (Cards.Num() == 0) { return false; }
	Hero.Filings -= Price;
	Hero.Life.Used.Add(Paid, Times);
	Hero.Life.HabitCards.At = Level;
	Hero.Life.HabitCards.Cards = Cards;
	return true;
}

#undef LOCTEXT_NAMESPACE
