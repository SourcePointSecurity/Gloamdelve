// Vows, without a world. The same file runs in the engine and in the console bench of Ahead/V6/vows/Core.
#include "GloamHero.h"
#include "GloamRules.h"
#include "Misc/AutomationTest.h"
#include "Foes/GloamCompanion.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamTrust.h"
#include "Rules/GloamVows.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamVowsTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using EAct = EGloamVowAct;
	using EWhat = EGloamLifeWhat;
	using EWhen = EGloamLifeWhen;

	FGloamHeroSave NewHero(int32 Seed, int32 Level = 20)
	{
		FGloamHeroSave Data;
		Data.HeroSeed = Seed;
		Data.Level = Level;
		Data.DeepestFloor = Data.CurrentFloor = Level;
		Data.Filings = 10000;
		Data.Pack.SetNum(40);
		FRandomStream Rng(Seed);
		for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
		{
			const EGloamSlot Slot = static_cast<EGloamSlot>(Index);
			const FGloamItem Item = GloamRules::RollItem(Rng, Level, EGloamRarity::Gilded, Slot, Data.HeroClass);
			if (Item.IsValid()) { Data.Worn.Add(Slot, Item); }
		}
		return Data;
	}

	// Lays this vow on the table and swears it.
	bool SwearIt(FGloamHeroSave& Hero, FName Id)
	{
		Hero.Vows.Cards.AddUnique(Id);
		return GloamVows::Swear(Hero, Id);
	}

	void Meet(FGloamHeroSave& Hero, EGloamCompanion Who, float Liking)
	{
		FGloamCompanionState State;
		State.bKnown = true;
		State.Liking = Liking;
		Hero.Companions.Add(Who, State);
	}

	// Down to the boss: so many floors, and then his.
	TArray<GloamVows::FEnd> WalkAndWin(FGloamHeroSave& Hero, int32 Floors)
	{
		for (int32 Step = 0; Step < Floors; ++Step) { GloamVows::FloorDone(Hero, Hero.DeepestFloor, false); }
		return GloamVows::BossFell(Hero, Hero.DeepestFloor);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVowsTableTest, "Gloamdelve.Vows.Table", GloamVowsTestsLocal::Flags)
bool FGloamVowsTableTest::RunTest(const FString&)
{
	using namespace GloamVowsTestsLocal;
	const TArray<GloamVows::FVow>& All = GloamVows::Vows();
	TestEqual(TEXT("fourteen vows"), All.Num(), GloamVows::HowMany);
	TSet<FName> Ids;
	TSet<int32> Acts;
	for (const GloamVows::FVow& Row : All)
	{
		const FString Who = Row.Id.ToString();
		Ids.Add(Row.Id);
		Acts.Add(static_cast<int32>(Row.Act));
		TestTrue(*(Who + TEXT(" has a name, a gift and a promise")), !Row.Name.IsEmpty() && !Row.Gift.IsEmpty() && !Row.Price.IsEmpty());
		TestTrue(*(Who + TEXT(" warns, unless it cannot be broken")), Row.Act == EAct::Filings || !Row.Warns.IsEmpty());
		TestTrue(*(Who + TEXT(" has no namesake among origins, habits, marks and scars: they share their icons")), GloamLife::Find(Row.Id) == nullptr);
		TestTrue(*(Who + TEXT(" fits on its card")), Row.Price.ToString().Len() <= 100 && Row.Gift.ToString().Len() <= 90 && Row.Name.ToString().Len() <= 16);
		for (const FGloamLifeEffect& Each : Row.Effects)
		{
			const bool bSheet = Each.What == EWhat::Cast || Each.What == EWhat::Cooldown || Each.What == EWhat::DodgeRest || Each.What == EWhat::Luck;
			TestTrue(*(Who + TEXT(": what stands on the sheet counts always")), !bSheet || (Each.When == EWhen::Always && Each.And == EWhen::Always));
		}
	}
	TestEqual(TEXT("no name twice"), Ids.Num(), All.Num());
	TestEqual(TEXT("each forbids something else"), Acts.Num(), All.Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVowsStrengthTest, "Gloamdelve.Vows.Strength", GloamVowsTestsLocal::Flags)
bool FGloamVowsStrengthTest::RunTest(const FString&)
{
	using namespace GloamVowsTestsLocal;
	// Points as in GloamLifeTests: one is a percent more harm done, or as much less taken as one can feel. How much of a fight each thing
	// holds is the same guess as there. What is no effect is put by hand. Habits stay under 8; a vow may give more, because it costs something.
	const auto Holds = [](EWhen When) { return When == EWhen::Always ? 1.f : When == EWhen::SameSkill ? 0.45f : When == EWhen::OtherSkill ? 0.55f : When == EWhen::LongAway ? 0.55f : When == EWhen::Early ? 0.45f : When == EWhen::NoFriend ? 1.f : 0.f; };
	const auto Point = [](EWhat What)
	{
		switch (What)
		{
		case EWhat::Strike: return 100.f;
		case EWhat::Hurt: return -70.f;
		case EWhat::Speed: return 45.f;
		case EWhat::Heal: return 32.f;
		case EWhat::Gauge: return 25.f;
		case EWhat::Xp: return 50.f;
		case EWhat::Wake: return -7.f;
		case EWhat::Cooldown: return -50.f;
		default: return 0.f;
		}
	};
	const auto ByHand = [](const GloamVows::FVow& Row) { return Row.Act == EAct::Filings ? 7.f : Row.Act == EAct::Tonic ? 7.f : Row.Act == EAct::Chest ? 6.f : Row.Act == EAct::Map ? 3.f : 0.f; };
	float Two[2] = {};
	for (const GloamVows::FVow& Row : GloamVows::Vows())
	{
		float Sum = ByHand(Row);
		for (const FGloamLifeEffect& Each : Row.Effects)
		{
			TestTrue(*(Row.Id.ToString() + TEXT(": the measure knows what it gives")), Point(Each.What) != 0.f && Holds(Each.When) > 0.f);
			// The basic attack is four blows of ten; the three voices do the rest.
			const float Part = Each.When == EWhen::SameSkill || Each.When == EWhen::OtherSkill ? 0.75f : 1.f;
			Sum += Point(Each.What) * Each.Value * Holds(Each.When) * Part;
		}
		AddInfo(FString::Printf(TEXT("%-14s %5.1f"), *Row.Id.ToString(), Sum));
		TestTrue(*(Row.Id.ToString() + FString::Printf(TEXT(" gives something that is felt, and no more than a boon does: %.1f"), Sum)), Sum >= 5.f && Sum <= 16.f);
		if (Sum > Two[0]) { Two[1] = Two[0]; Two[0] = Sum; } else if (Sum > Two[1]) { Two[1] = Sum; }
	}
	TestTrue(*FString::Printf(TEXT("the two strongest together: %.1f, still under a third"), Two[0] + Two[1]), Two[0] + Two[1] < 33.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVowsCardsTest, "Gloamdelve.Vows.Cards", GloamVowsTestsLocal::Flags)
bool FGloamVowsCardsTest::RunTest(const FString&)
{
	using namespace GloamVowsTestsLocal;
	TMap<FName, int32> Seen;
	int32 Pairs = 0;
	int32 Same = 0;
	for (int32 Seed = 1; Seed <= 300; ++Seed)
	{
		FGloamHeroSave Hero = NewHero(Seed);
		Meet(Hero, EGloamCompanion::Wenna, 20.f);
		TArray<FName> Before;
		for (int32 Descent = 0; Descent < 6; ++Descent)
		{
			const TArray<FName> Cards = GloamVows::Cards(Hero);
			if (Cards.Num() != GloamVows::CardCount) { AddError(TEXT("not three cards")); return false; }
			FGloamHeroSave Loaded = Hero;
			Loaded.Vows.Cards.Reset();
			if (GloamVows::Cards(Loaded) != Cards) { AddError(TEXT("other cards after loading")); return false; }
			if (Hero.Vows.Lately.Num() > 0 && Cards.Contains(Hero.Vows.Lately.Last())) { AddError(TEXT("the same vow twice running")); return false; }
			for (const FName Each : Cards) { ++Seen.FindOrAdd(Each); }
			if (Before.Num() > 0) { ++Pairs; Same += Before[0] == Cards[0] && Before[1] == Cards[1] && Before[2] == Cards[2] ? 1 : 0; }
			Before = Cards;
			if (!GloamVows::Swear(Hero, Cards[Seed % 3])) { AddError(TEXT("could not swear what lies on the table")); return false; }
			WalkAndWin(Hero, 4);
		}
	}
	TestEqual(TEXT("each vow turns up"), Seen.Num(), GloamVows::HowMany);
	int32 Least = 1000000;
	int32 Greatest = 0;
	for (const TPair<FName, int32>& Pair : Seen) { Least = FMath::Min(Least, Pair.Value); Greatest = FMath::Max(Greatest, Pair.Value); }
	AddInfo(FString::Printf(TEXT("1800 tables: the rarest vow lay on %d, the commonest on %d; %d of %d were the same as the one before"), Least, Greatest, Same, Pairs));
	TestTrue(TEXT("and none is much rarer than another"), Least * 5 > Greatest * 4 - 40);
	TestTrue(TEXT("hardly ever the same three"), Same * 100 < Pairs);

	// What costs nothing is not asked.
	FGloamHeroSave Young = NewHero(5, 2);
	Young.Worn.Empty();
	for (int32 Descent = 0; Descent < 60; ++Descent)
	{
		for (const FName Each : GloamVows::Cards(Young))
		{
			const EAct Act = GloamVows::Vow(Each)->Act;
			TestTrue(TEXT("nobody alone is asked to go alone, nobody in rags to keep them on, no beginner is asked to limit their new skills"), Act != EAct::Friend && Act != EAct::Change && Act != EAct::Skill);
		}
		Young.Vows.Cards.Reset();
		++Young.Vows.Deal;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVowsEndsTest, "Gloamdelve.Vows.KeptAndBroken", GloamVowsTestsLocal::Flags)
bool FGloamVowsEndsTest::RunTest(const FString&)
{
	using namespace GloamVowsTestsLocal;
	const FName Lids(TEXT("ShutLids"));
	FGloamHeroSave Hero = NewHero(7);
	TestTrue(TEXT("what does not lie on the table cannot be sworn"), !GloamVows::Swear(Hero, Lids));
	TestTrue(TEXT("sworn"), SwearIt(Hero, Lids));
	Hero.Vows.Cards.AddUnique(TEXT("NoSleep"));
	TestTrue(TEXT("one at a time"), !GloamVows::Swear(Hero, TEXT("NoSleep")));
	TestTrue(TEXT("it forbids chests, and nothing else"), GloamVows::Against(Hero, EAct::Chest) && !GloamVows::Against(Hero, EAct::Tonic));

	// Who swears at the door of the boss has not walked enough.
	TArray<GloamVows::FEnd> Ends = GloamVows::BossFell(Hero, 20);
	TestTrue(TEXT("too short: it goes on"), Ends.Num() == 0 && GloamVows::Oath(Hero, Lids) && Hero.Vows.Knots == 0);
	Hero.Vows.Cards.AddUnique(TEXT("NoSleep"));
	TestTrue(TEXT("and is still the only one"), !GloamVows::Swear(Hero, TEXT("NoSleep")));
	GloamVows::FloorDone(Hero, 20, true);
	TestEqual(TEXT("the floor of the boss counts once"), GloamVows::Oath(Hero, Lids)->Walked, 1);
	Ends = WalkAndWin(Hero, 1);
	TestTrue(TEXT("the third floor ends it"), Ends.Num() == 1 && Ends[0].bKept && Ends[0].Vow == Lids && Hero.Vows.Sworn.Num() == 0);
	TestTrue(TEXT("a knot, and thanks that wait"), Hero.Vows.Knots == 1 && Hero.Vows.Gifts.Num() == 1 && GloamVows::KeptInAll(Hero) == 1);

	// Far above the deepest floor nothing counts.
	TestTrue(TEXT("sworn again"), SwearIt(Hero, TEXT("NoSleep")));
	Hero.DeepestFloor = 40;
	for (int32 Step = 0; Step < 5; ++Step) { GloamVows::FloorDone(Hero, 12, false); }
	TestTrue(TEXT("shallow water keeps no vow"), GloamVows::BossFell(Hero, 15).Num() == 0 && GloamVows::Oath(Hero, TEXT("NoSleep"))->Walked == 0);

	// Broken: nothing he owns is gone, but they heard it.
	FGloamHeroSave Liar = NewHero(9);
	Meet(Liar, EGloamCompanion::Wenna, 20.f);
	Liar.With = EGloamCompanion::Wenna;
	const TArray<FName> Meets = GloamHome::MeetsOf(Liar.HeroSeed);
	for (int32 Index = 0; Index < 3; ++Index) { GloamHome::Meet(Liar, Meets[Index]); GloamHome::TakeIn(Liar, Meets[Index]); }
	TestTrue(TEXT("sworn before others"), SwearIt(Liar, Lids));
	const TArray<FName> Heard = GloamVows::Oath(Liar, Lids)->Heard;
	TestEqual(TEXT("two of the house and the friend"), Heard.Num(), 3);
	TestTrue(TEXT("the friend stays with him"), Liar.With == EGloamCompanion::Wenna && Heard.Contains(TEXT("Wenna")));
	AddInfo(GloamVows::HeardLine(Liar, *GloamVows::Oath(Liar, Lids)).ToString());
	const int32 Filings = Liar.Filings;
	const int32 Knots = Liar.Vows.Knots;
	GloamVows::FEnd End;
	TestTrue(TEXT("broken"), GloamVows::Break(Liar, Lids, &End) && !End.bKept && End.Heard == Heard && Liar.Vows.Sworn.Num() == 0);
	TestTrue(TEXT("nothing is taken"), Liar.Filings == Filings && Liar.Vows.Knots == Knots && Liar.Vows.Broken == 1);
	TestTrue(TEXT("she trusts him less"), FMath::Abs(Liar.Companions.FindRef(EGloamCompanion::Wenna).Liking - 15.f) < 0.01f);
	int32 Votes = 0;
	for (const FName Each : Heard) { if (const FGloamHomePerson* Person = GloamHome::StateOf(Liar, Each)) { Votes += Person->Due; } }
	TestEqual(TEXT("and so does the house"), Votes, -2);
	GloamVows::Cards(Liar);
	Liar.Vows.Cards.AddUnique(TEXT("NoSleep"));
	TestTrue(TEXT("nobody takes another word before the next boss"), !GloamVows::Swear(Liar, TEXT("NoSleep")) && !GloamVows::WhyNot(Liar, TEXT("NoSleep")).IsEmpty());
	WalkAndWin(Liar, 4);
	TestTrue(TEXT("but then they do"), GloamVows::Swear(Liar, GloamVows::Cards(Liar)[0]));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVowsRulesTest, "Gloamdelve.Vows.WhatTheyForbid", GloamVowsTestsLocal::Flags)
bool FGloamVowsRulesTest::RunTest(const FString&)
{
	using namespace GloamVowsTestsLocal;
	// One voice
	FGloamHeroSave Hero = NewHero(11);
	TArray<EGloamSpell> Skills;
	for (int32 Index = 1; Index < GloamCount<EGloamSpell>() && Skills.Num() < 4; ++Index)
	{
		if (GloamRules::Spell(static_cast<EGloamSpell>(Index)).HeroClass == Hero.HeroClass) { Skills.Add(static_cast<EGloamSpell>(Index)); }
	}
	TestTrue(TEXT("one voice"), SwearIt(Hero, TEXT("OneVoice")));
	for (int32 Index = 0; Index < 3; ++Index) { TestTrue(TEXT("the first three may be used"), GloamVows::IsVoice(Hero, Skills[Index])); GloamVows::Speak(Hero, Skills[Index]); GloamVows::Speak(Hero, Skills[Index]); }
	TestTrue(TEXT("and stay free"), GloamVows::IsVoice(Hero, Skills[0]) && GloamVows::IsVoice(Hero, Skills[2]));
	TestTrue(TEXT("the fourth is not"), !GloamVows::IsVoice(Hero, Skills[3]));
	FGloamLifeMoment Blow;
	Blow.bBlow = Blow.bSkill = true;
	TestTrue(TEXT("a skill strikes a fifth harder"), FMath::IsNearlyEqual(GloamLife::Share(GloamLife::Of(Hero), EWhat::Strike, Blow), 1.20f, 0.001f));
	Blow.bSame = true;
	TestTrue(TEXT("the same one twice too"), FMath::IsNearlyEqual(GloamLife::Share(GloamLife::Of(Hero), EWhat::Strike, Blow), 1.20f, 0.001f));
	Blow.bSkill = false;
	TestTrue(TEXT("a basic blow does not"), FMath::IsNearlyEqual(GloamLife::Share(GloamLife::Of(Hero), EWhat::Strike, Blow), 1.f, 0.001f));

	// Measured step, and a floor that is loaded again
	Hero = NewHero(12);
	TestTrue(TEXT("measured step"), SwearIt(Hero, TEXT("MeasuredStep")));
	GloamVows::Enter(Hero, 100);
	for (int32 Step = 0; Step < 9; ++Step) { GloamVows::Note(Hero, EAct::Dodge); }
	TestEqual(TEXT("three left"), GloamVows::Left(Hero, EAct::Dodge), 3);
	GloamVows::Enter(Hero, 100);
	TestEqual(TEXT("the same floor again changes nothing"), GloamVows::Left(Hero, EAct::Dodge), 3);
	for (int32 Step = 0; Step < 3; ++Step) { GloamVows::Note(Hero, EAct::Dodge); }
	TestEqual(TEXT("none left"), GloamVows::Left(Hero, EAct::Dodge), 0);
	GloamVows::Enter(Hero, 101);
	TestEqual(TEXT("another floor, twelve again"), GloamVows::Left(Hero, EAct::Dodge), 12);
	TestTrue(TEXT("sleepers are not his matter"), GloamVows::Left(Hero, EAct::Sleeper) > 100);

	// Short candle
	Hero = NewHero(13);
	TestTrue(TEXT("no candle burns"), GloamVows::SecondsLeft(Hero) < 0.f);
	TestTrue(TEXT("short candle"), SwearIt(Hero, TEXT("ShortCandle")));
	Hero.Vows.Seconds = 300.f;
	TestTrue(TEXT("a minute left"), FMath::IsNearlyEqual(GloamVows::SecondsLeft(Hero), 60.f, 0.01f));
	Hero.Vows.Seconds = 900.f;
	TestTrue(TEXT("never below nothing"), GloamVows::SecondsLeft(Hero) == 0.f);
	TestTrue(TEXT("on the sheet the skills come back sooner"), GloamLife::Lines(Hero).ContainsByPredicate([](const FGloamAffix& One) { return One.Stat == EGloamStat::CooldownCut && One.Value > 0.11f; }));

	// None left
	Hero = NewHero(14);
	TestTrue(TEXT("free to leave"), GloamVows::MayLeave(Hero, 0, 40));
	TestTrue(TEXT("none left"), SwearIt(Hero, TEXT("NoneLeft")));
	TestTrue(TEXT("seven of ten"), !GloamVows::MayLeave(Hero, 0, 40) && !GloamVows::MayLeave(Hero, 27, 13) && GloamVows::MayLeave(Hero, 28, 12) && GloamVows::MayLeave(Hero, 0, 0));

	// The old coat
	Hero = NewHero(15);
	TestTrue(TEXT("the old coat"), SwearIt(Hero, TEXT("OldCoat")) && GloamVows::WearsTheSame(Hero));
	FGloamItem* Chest = Hero.Worn.Find(EGloamSlot::Chest);
	if (!Chest) { AddError(TEXT("nothing on")); return false; }
	const FGloamItem Old = *Chest;
	FRandomStream Rng(5);
	*Chest = GloamRules::RollItem(Rng, 20, EGloamRarity::Moonlit, EGloamSlot::Chest, Hero.HeroClass);
	TestTrue(TEXT("another coat"), !GloamVows::WearsTheSame(Hero));
	*Hero.Worn.Find(EGloamSlot::Chest) = Old;
	TestTrue(TEXT("put back in time"), GloamVows::WearsTheSame(Hero));
	if (FGloamItem* Weapon = Hero.Worn.Find(EGloamSlot::Weapon))
	{
		Swap(*Weapon, Hero.SecondWeapon);
		TestTrue(TEXT("an empty back is no second weapon"), GloamVows::WearsTheSame(Hero));
		Swap(*Hero.Worn.Find(EGloamSlot::Weapon), Hero.SecondWeapon);
	}
	Hero.Worn.Remove(EGloamSlot::Chest);
	TestTrue(TEXT("to go without is a change too"), !GloamVows::WearsTheSame(Hero));
	const TArray<GloamVows::FEnd> Ends = WalkAndWin(Hero, 4);
	TestTrue(TEXT("the boss sees it"), Ends.Num() == 1 && !Ends[0].bKept && Hero.Vows.Gifts.Num() == 0);

	// On his own feet
	Hero = NewHero(16);
	Meet(Hero, EGloamCompanion::Wenna, 50.f);
	Hero.With = EGloamCompanion::Wenna;
	TestTrue(TEXT("alone"), SwearIt(Hero, TEXT("OwnFeet")) && Hero.With == EGloamCompanion::None && GloamVows::Oath(Hero, TEXT("OwnFeet"))->Heard.Contains(TEXT("Wenna")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVowsOpenHandTest, "Gloamdelve.Vows.OpenHand", GloamVowsTestsLocal::Flags)
bool FGloamVowsOpenHandTest::RunTest(const FString&)
{
	using namespace GloamVowsTestsLocal;
	FGloamHeroSave Hero = NewHero(21);
	for (int32 Dice = 0; Dice < 50; ++Dice) { if (GloamVows::Rarer(Hero, EGloamRarity::Plain, Dice * 7919, 20) != EGloamRarity::Plain) { AddError(TEXT("rarer without a vow")); return false; } }
	TestTrue(TEXT("open hand"), SwearIt(Hero, TEXT("OpenHand")));
	int32 More = 0;
	constexpr int32 Finds = 20000;
	FRandomStream Rng(3);
	for (int32 Index = 0; Index < Finds; ++Index)
	{
		const int32 Dice = static_cast<int32>(Rng.GetUnsignedInt());
		const EGloamRarity Now = GloamVows::Rarer(Hero, EGloamRarity::Etched, Dice, 20);
		if (Now != GloamVows::Rarer(Hero, EGloamRarity::Etched, Dice, 20)) { AddError(TEXT("the same find is not the same")); return false; }
		More += Now == EGloamRarity::Gilded ? 1 : 0;
	}
	AddInfo(FString::Printf(TEXT("%.1f%% of the finds were a step rarer"), More * 100.f / Finds));
	TestTrue(TEXT("three of ten"), FMath::Abs(More * 1.f / Finds - 0.3f) < 0.012f);
	for (int32 Index = 0; Index < 300; ++Index)
	{
		const int32 Dice = static_cast<int32>(Rng.GetUnsignedInt());
		for (const EGloamRarity Top : { EGloamRarity::Moonlit, EGloamRarity::Storied, EGloamRarity::Matched, EGloamRarity::Abyssal }) { if (GloamVows::Rarer(Hero, Top, Dice, 50) != Top) { AddError(TEXT("too rare")); return false; } }
		if (GloamVows::Rarer(Hero, EGloamRarity::Gilded, Dice, GloamConst::MoonlitFromFloor - 1) != EGloamRarity::Gilded) { AddError(TEXT("Moonlit too early")); return false; }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVowsThanksTest, "Gloamdelve.Vows.Thanks", GloamVowsTestsLocal::Flags)
bool FGloamVowsThanksTest::RunTest(const FString&)
{
	using namespace GloamVowsTestsLocal;
	FGloamHeroSave Hero = NewHero(31);
	for (int32 Descent = 0; Descent < 4; ++Descent)
	{
		if (!GloamVows::Swear(Hero, GloamVows::Cards(Hero)[1])) { AddError(TEXT("not sworn")); return false; }
		WalkAndWin(Hero, 4);
	}
	TestTrue(TEXT("four knots, four times thanks"), Hero.Vows.Knots == 4 && Hero.Vows.Gifts.Num() == 4);
	const FGloamLens Lens = GloamVows::LensOf(Hero, Hero.Vows.Gifts[0]);
	TestTrue(TEXT("a lens of quality 3"), Lens.IsValid() && Lens.Quality == 3 && Lens == GloamVows::LensOf(Hero, Hero.Vows.Gifts[0]));
	const int32 Lenses = Hero.Lenses.Num();
	TestTrue(TEXT("taken"), GloamVows::TakeGift(Hero, false) && Hero.Lenses.Num() == Lenses + 1 && Hero.Vows.Gifts.Num() == 3);
	const FGloamItem Item = GloamVows::ItemOf(Hero, Hero.Vows.Gifts[0]);
	TestTrue(TEXT("a Matched thing, the same each time one looks"), Item.IsValid() && Item.Rarity == EGloamRarity::Matched && !Item.Set.IsNone() && Item.Id == GloamVows::ItemOf(Hero, Hero.Vows.Gifts[0]).Id);
	TestTrue(TEXT("taken too"), GloamVows::TakeGift(Hero, true) && Hero.Pack[0].Id == Item.Id && Hero.Vows.Gifts.Num() == 2);
	TestTrue(TEXT("the next one is another"), GloamVows::ItemOf(Hero, Hero.Vows.Gifts[0]).Id != Item.Id);
	for (FGloamItem& Cell : Hero.Pack) { if (!Cell.IsValid()) { Cell = Item; } }
	TestTrue(TEXT("a full satchel takes nothing, and nothing is lost"), !GloamVows::TakeGift(Hero, true) && Hero.Vows.Gifts.Num() == 2);
	while (Hero.Lenses.Num() < GloamErrands::TrayRoom(Hero)) { Hero.Lenses.Add(Lens); }
	TestTrue(TEXT("nor does a full tray"), !GloamVows::TakeGift(Hero, false) && Hero.Vows.Gifts.Num() == 2);
	FGloamHeroSave Early = NewHero(32, 5);
	SwearIt(Early, TEXT("NoSleep"));
	WalkAndWin(Early, 4);
	TestTrue(TEXT("above floor 10 there are no sets: the lens it is"), Early.Vows.Gifts.Num() == 1 && !GloamVows::WhyNoGift(Early, true).IsEmpty() && GloamVows::WhyNoGift(Early, false).IsEmpty());

	// Three knots for a habit
	FGloamHeroSave Used = NewHero(33, 40);
	while (GloamLife::HabitDue(Used) > 0) { const TArray<FName> Cards = GloamLife::HabitCards(Used); if (Cards.Num() == 0 || !GloamLife::ChooseHabit(Used, Cards[0])) { break; } }
	const int32 Filings = Used.Filings;
	Used.Vows.Knots = 2;
	TestTrue(TEXT("two are not enough"), !GloamVows::PayHabit(Used, 5) && Used.Vows.Knots == 2);
	Used.Vows.Knots = 4;
	TestTrue(TEXT("three pay"), GloamVows::PayHabit(Used, 5) && Used.Vows.Knots == 1 && Used.Filings == Filings && Used.Life.HabitCards.Cards.Num() >= 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVowsJoryTest, "Gloamdelve.Vows.TwoWithJory", GloamVowsTestsLocal::Flags)
bool FGloamVowsJoryTest::RunTest(const FString&)
{
	using namespace GloamVowsTestsLocal;
	GloamVows::Introduce();
	FGloamHeroSave Hero = NewHero(41);
	TestEqual(TEXT("one without him"), GloamVows::Most(Hero), 1);
	for (int32 Seed = 41; !GloamHome::MeetsOf(Seed).Contains(TEXT("Jory")); ++Seed) { Hero.HeroSeed = Seed + 1; }
	GloamHome::Meet(Hero, TEXT("Jory"));
	TestTrue(TEXT("he lives here"), GloamHome::TakeIn(Hero, TEXT("Jory")));
	if (FGloamHomePerson* Jory = GloamHome::StateOf(Hero, TEXT("Jory"))) { Jory->Step = 2; }
	TestEqual(TEXT("two while he likes him"), GloamVows::Most(Hero), 2);
	TestTrue(TEXT("both"), SwearIt(Hero, TEXT("NoneLeft")) && SwearIt(Hero, TEXT("NoSleep")));
	TestTrue(TEXT("not a third"), !SwearIt(Hero, TEXT("ShutLids")));
	const FGloamLifeNow Works = GloamLife::Of(Hero);
	TestTrue(TEXT("both work"), GloamLife::Share(Works, EWhat::Speed) > 1.11f && GloamLife::Share(Works, EWhat::Xp) > 1.14f);
	GloamHome::SendOn(Hero, TEXT("Jory"));
	TestTrue(TEXT("he goes: both still hold"), Hero.Vows.Sworn.Num() == 2 && WalkAndWin(Hero, 4).Num() == 2 && Hero.Vows.Knots == 2);

	FGloamHeroSave Clash = NewHero(42);
	Clash.Vows.Sworn.AddDefaulted();
	Clash.Vows.Sworn[0].Vow = TEXT("ShortCandle");
	Clash.Vows.Cards = { FName(TEXT("NoneLeft")) };
	TestTrue(TEXT("nobody fells them all in six minutes"), !GloamVows::WhyNot(Clash, TEXT("NoneLeft")).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVowsRepairTest, "Gloamdelve.Vows.Repair", GloamVowsTestsLocal::Flags)
bool FGloamVowsRepairTest::RunTest(const FString&)
{
	using namespace GloamVowsTestsLocal;
	FGloamHeroSave Hero = NewHero(51);
	TestTrue(TEXT("sworn"), SwearIt(Hero, TEXT("MeasuredStep")));
	GloamVows::Enter(Hero, 9);
	GloamVows::Note(Hero, EAct::Dodge);
	FGloamHeroSave Same = Hero;
	Same.Vows.Repair();
	TestTrue(TEXT("a sound save stays as it is"), Same.Vows.Sworn.Num() == 1 && Same.Vows.Cards == Hero.Vows.Cards && GloamVows::Done(Same, EAct::Dodge) == 1 && Same.Vows.FloorSeed == 9);
	FGloamVowsSave& Bad = Hero.Vows;
	Bad.Sworn.Add(FGloamVowOath(Bad.Sworn[0]));                // a copy: an array must not add a piece of itself
	Bad.Sworn.AddDefaulted();
	Bad.Sworn.Last().Vow = TEXT("NobodyKnows");
	Bad.Sworn[0].Walked = -5;
	Bad.Taken = 77;
	Bad.Knots = -3;
	Bad.Seconds = -1.f;
	Bad.Cards.Add(TEXT("NobodyKnows"));
	for (int32 Index = 0; Index < 20; ++Index) { Bad.Lately.Add(TEXT("NoSleep")); Bad.Gifts.AddDefaulted(); }
	Bad.Gifts.Last().Floor = -8;
	Bad.Repair();
	TestTrue(TEXT("one of each"), Bad.Sworn.Num() == 1 && Bad.Sworn[0].Walked == 0);
	TestTrue(TEXT("figures that can be"), Bad.Taken <= 2 && Bad.Knots == 0 && Bad.Seconds == 0.f && Bad.Gifts.Num() <= 6 && Bad.Gifts.Last().Floor == 1 && Bad.Lately.Num() <= 4 && !Bad.Cards.Contains(TEXT("NobodyKnows")));
	FGloamHeroSave Old;
	TestTrue(TEXT("an old hero has sworn nothing"), Old.Vows.Sworn.Num() == 0 && GloamLife::Of(Old).Effects.Num() == 0);
	return true;
}

#endif
