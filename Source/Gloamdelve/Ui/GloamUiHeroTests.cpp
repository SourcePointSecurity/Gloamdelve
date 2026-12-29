// The rules of the hero's pages and plates that need neither a map nor a screen.
#include "GloamTypes.h"
#include "Rules/GloamReach.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamHero.h"
#include "GloamRules.h"
#include "Misc/AutomationTest.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamPaths.h"
#include "Ui/GloamBuildPanel.h"
#include "Ui/GloamHandPlates.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamPathCards.h"
#include "UObject/Package.h"

namespace GloamUiHeroTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FGloamHeroSave Save(int32 Level, EGloamHeroClass Who = EGloamHeroClass::Wizard)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid::NewGuid();
		Data.HeroName = TEXT("Test");
		Data.HeroClass = Who;
		Data.Level = Level;
		Data.HeroSeed = 7;
		return Data;
	}

	UGloamHero* Hero(const FGloamHeroSave& Data)
	{
		UGloamHero* One = NewObject<UGloamHero>(GetTransientPackage());
		One->LoadFrom(Data);
		return One;
	}

	// The first three skills of a class that may be borrowed together.
	TArray<EGloamSpell> Three(EGloamHeroClass Which)
	{
		TArray<EGloamSpell> List;
		for (const EGloamSpell Each : GloamCalling::Lends(Which))
		{
			if (List.Num() < GloamCalling::Places && Each != EGloamSpell::None && !GloamCalling::IsGreat(Each)) { List.Add(Each); }
		}
		return List;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUiHeroPagesTest, "Gloamdelve.UiHero.Pages", GloamUiHeroTestsLocal::Flags)

bool FGloamUiHeroPagesTest::RunTest(const FString& Parameters)
{
	using namespace GloamUiHeroTestsLocal;
	TestTrue(TEXT("A page is there within 0.12 s"), GloamPages4::RiseTime < 0.12f && GloamPages4::Rise(0.12) > 0.999f);
	TestTrue(TEXT("Its first picture can be seen"), GloamPages4::Rise(0.0) > 0.2f);
	for (float At = 0.f; At < 0.1f; At += 0.01f) { TestTrue(TEXT("It only comes up"), GloamPages4::Rise(At + 0.01) >= GloamPages4::Rise(At)); }

	for (const EGloamScreen Each : { EGloamScreen::Calling, EGloamScreen::Chart, EGloamScreen::Harbour, EGloamScreen::Errand, EGloamScreen::Craft, EGloamScreen::Companion,
		EGloamScreen::FieldBook, EGloamScreen::Daily })
	{
		TestTrue(StaticEnum<EGloamScreen>()->GetNameStringByValue(static_cast<int64>(Each)) + TEXT(" has a page"), MakeGloamPage(Each).IsValid());
	}
	TestTrue(TEXT("The field book goes back to the pause menu"), GloamPages4::ReturnsTo(EGloamScreen::Pause, EGloamScreen::FieldBook));
	TestTrue(TEXT("The skills go back to the bench"), GloamPages4::ReturnsTo(EGloamScreen::Bench, EGloamScreen::Spells));
	TestFalse(TEXT("The bell does not go back to itself"), GloamPages4::ReturnsTo(EGloamScreen::Bell, EGloamScreen::Bell));
	TestFalse(TEXT("Out of play a page closes"), GloamPages4::ReturnsTo(EGloamScreen::None, EGloamScreen::Spells));

	// Which page the button of the attributes opens.
	FGloamHeroSave Data = Save(30);
	Data.AttributePoints = 0;
	TestTrue(TEXT("Without a second calling it is as before"), GloamPages4::DoorFor(EGloamScreen::Attributes, &Data, 3) == EGloamScreen::Attributes);
	Data.Calling = EGloamHeroClass::Harrier;
	Data.SecondButtons = Three(EGloamHeroClass::Harrier);
	TestTrue(TEXT("Points in the masteries"), GloamPages4::DoorFor(EGloamScreen::Attributes, &Data, 3) == EGloamScreen::Masteries);
	TestTrue(TEXT("Nothing to spend"), GloamPages4::DoorFor(EGloamScreen::Attributes, &Data, 0) == EGloamScreen::Attributes);
	Data.AttributePoints = 1;
	TestTrue(TEXT("The attributes come first"), GloamPages4::DoorFor(EGloamScreen::Attributes, &Data, 3) == EGloamScreen::Attributes);
	TestTrue(TEXT("Other doors stay"), GloamPages4::DoorFor(EGloamScreen::Satchel, &Data, 3) == EGloamScreen::Satchel);
	TestTrue(TEXT("No hero"), GloamPages4::DoorFor(EGloamScreen::Attributes, nullptr, 3) == EGloamScreen::Attributes);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUiHeroHandTest, "Gloamdelve.UiHero.Hand", GloamUiHeroTestsLocal::Flags)

bool FGloamUiHeroHandTest::RunTest(const FString& Parameters)
{
	using namespace GloamUiHeroTestsLocal;
	FGloamHeroSave Data = Save(32);
	Data.Calling = EGloamHeroClass::Bellwarden;
	Data.SecondButtons = Three(EGloamHeroClass::Bellwarden);
	for (const EGloamSpell Each : Data.SecondButtons) { Data.SpellRanks.Add(Each, 1); }
	const UGloamHero* Who = Hero(Data);

	FGloamHandTurn Turn;
	for (int32 i = 0; i < FGloamHandTurn::Places; ++i)
	{
		TestTrue(TEXT("In front is the own hand"), Turn.Front(*Who, i) == Who->SpellOn(i));
		TestTrue(TEXT("Behind it the borrowed one"), Turn.Behind(*Who, i) == Data.SecondButtons[i]);
	}
	const FLinearColor Own = Turn.Rim(*Who, true);
	Turn.Set(true, false);
	TestFalse(TEXT("For the first half the old plates are shown"), Turn.IsSecondShown());
	TestEqual(TEXT("They begin flat"), Turn.Open(), 1.f);
	Turn.Age = FGloamHandTurn::TurnTime * 0.5f;
	TestTrue(TEXT("On edge they change"), Turn.IsSecondShown() && Turn.Open() < 0.1f);
	Turn.Age = FGloamHandTurn::TurnTime;
	TestTrue(TEXT("After 0.12 s they lie flat again"), Turn.IsSecondShown() && Turn.Open() >= 1.f);
	TestTrue(TEXT("The borrowed skills are in front"), Turn.Front(*Who, 0) == Data.SecondButtons[0] && Turn.Behind(*Who, 0) == Who->SpellOn(0));
	TestFalse(TEXT("The rim says whose hand it is"), Turn.Rim(*Who, true).Equals(Own));
	Turn.Set(false, true);
	TestTrue(TEXT("At once, without turning"), !Turn.IsSecondShown() && Turn.Open() >= 1.f);

	// A hero without a second calling sees what he always saw.
	const UGloamHero* Plain = Hero(Save(12));
	TestTrue(TEXT("No second hand, no color"), Turn.Rim(*Plain, true).Equals(GloamStyle::Brass) && Turn.Behind(*Plain, 0) == EGloamSpell::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUiHeroHintTest, "Gloamdelve.UiHero.Hint", GloamUiHeroTestsLocal::Flags)

bool FGloamUiHeroHintTest::RunTest(const FString& Parameters)
{
	using namespace GloamUiHeroTestsLocal;
	auto Count = [](FGloamCallingWord& Word, const FGloamHeroSave& Data, bool bHome, bool bBusy, float Seconds)
	{
		int32 Times = 0;
		for (float At = 0.f; At < Seconds; At += 0.1f) { Times += Word.Step(0.1f, Data, bHome, bBusy) ? 1 : 0; }
		return Times;
	};
	FGloamCallingWord Word;
	FGloamHeroSave Data = Save(29);
	TestEqual(TEXT("Too early"), Count(Word, Data, false, false, 30.f), 0);
	Data.Level = 30;
	TestEqual(TEXT("Not in a fight"), Count(Word, Data, false, true, 30.f), 0);
	TestEqual(TEXT("Once in play"), Count(Word, Data, false, false, 60.f), 1);
	TestEqual(TEXT("Once at home"), Count(Word, Data, true, false, 60.f), 1);
	TestEqual(TEXT("Not again on the next floor"), Count(Word, Data, false, false, 60.f), 0);
	TestEqual(TEXT("But on the next visit"), Count(Word, Data, true, false, 60.f), 1);
	Count(Word, Data, false, false, 1.f);
	Data.Calling = EGloamHeroClass::Harrier;
	TestEqual(TEXT("Never once it is chosen"), Count(Word, Data, true, false, 60.f), 0);
	TestEqual(TEXT("Another hero hears it too"), Count(Word, Save(40), false, false, 60.f), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUiHeroRowsTest, "Gloamdelve.UiHero.Rows", GloamUiHeroTestsLocal::Flags)

bool FGloamUiHeroRowsTest::RunTest(const FString& Parameters)
{
	using namespace GloamUiHeroTestsLocal;
	using namespace GloamHeroParts;
	for (int32 a = 0; a < GloamCount<EGloamHeroClass>(); ++a)
	{
		for (int32 b = 0; b < GloamCount<EGloamHeroClass>(); ++b)
		{
			if (a == b) { continue; }
			FGloamHeroSave Data = Save(40, static_cast<EGloamHeroClass>(a));
			Data.Calling = static_cast<EGloamHeroClass>(b);
			Data.SecondButtons = Three(Data.Calling);
			for (const EGloamSpell Each : Data.SecondButtons) { Data.SpellRanks.Add(Each, 8); }
			const UGloamHero* Who = Hero(Data);
			TestEqual(TEXT("Eight own rows and three borrowed ones"), SkillRows(Who), GloamConst::ClassSpellCount + GloamCalling::Places);
			TSet<EGloamSpell> Seen;
			for (int32 Row = 1; Row <= SkillRows(Who); ++Row)
			{
				const EGloamSpell Spell = SkillInRow(Who, Row);
				TestTrue(TEXT("Each row has a skill of its own"), Spell != EGloamSpell::None && !Seen.Contains(Spell));
				Seen.Add(Spell);
				TestTrue(TEXT("Every skill has numbers"), SkillLines(*Who, Spell, Who->Data(), 8, LensesOnly(Who->Data()), 8).Num() > 0);
				for (const FSkillLine& Line : SkillLines(*Who, Spell, Who->Data(), 8, LensesOnly(Who->Data()), 8)) { TestEqual(Line.Name + TEXT(": the light copy says the same"), Line.Change, 0); }
			}
			TestTrue(TEXT("There is no row behind the last"), SkillInRow(Who, SkillRows(Who) + 1) == EGloamSpell::None && SkillInRow(Who, 0) == EGloamSpell::None);
			TestTrue(TEXT("All rows stay above the bottom line"), SkillRowBox(SkillRows(Who), SkillRows(Who), 48.f, 720.f).Bottom <= 996.f);
		}
	}
	TestEqual(TEXT("Without a second calling eight"), SkillRows(Hero(Save(40))), static_cast<int32>(GloamConst::ClassSpellCount));
	TestEqual(TEXT("Without a hero eight"), SkillRows(nullptr), static_cast<int32>(GloamConst::ClassSpellCount));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUiHeroCardsTest, "Gloamdelve.UiHero.Cards", GloamUiHeroTestsLocal::Flags)

bool FGloamUiHeroCardsTest::RunTest(const FString& Parameters)
{
	using namespace GloamUiHeroTestsLocal;
	for (const FGloamPathInfo& Row : GloamPaths::All())
	{
		TestFalse(Row.Id.ToString() + TEXT(" asks for an icon"), GloamPathCards::Icon(Row).IsNone());
		for (const int32 Rank : { 6, 10, 20 })
		{
			const TArray<GloamPathCards::FWorth> Lines = GloamPathCards::Worth(Row.Spell, Row.Path, Rank);
			if (Row.Path>0 && GloamReach::Is(Row.Spell))
			{
				TestTrue(Row.Id.ToString()+TEXT(" lists a concrete behavior"),Lines.ContainsByPredicate([](const auto& L) { return !L.Detail.IsEmpty() && L.Words().Len()<=16; }));
			}
			TestTrue(Row.Id.ToString() + TEXT(" is compared with the old skill"), Lines.Num() > 0 || Row.Spell == EGloamSpell::LensWard);
			for (const GloamPathCards::FWorth& One : Lines)
			{
				TestTrue(Row.Id.ToString() + TEXT(": a share that means something"), FMath::IsFinite(One.Share) && One.Share >= -0.99f && One.Share < 9.f && !One.Name.IsEmpty());
			}
		}
	}
	TestEqual(TEXT("The old skill has no worth"), GloamPathCards::Worth(EGloamSpell::TidalRing, 0, 10).Num(), 0);
	TestEqual(TEXT("Words"), GloamPathCards::ShareWords(0.254f), FString(TEXT("+25%")));
	TestEqual(TEXT("Less"), GloamPathCards::ShareWords(-0.1f), FString(TEXT("-10%")));
	TestEqual(TEXT("Same"), GloamPathCards::ShareWords(0.001f), FString(TEXT("the same")));

	// Where a path may be changed. The first choice is free anywhere.
	FGloamHeroSave Data = Save(20);
	Data.SpellRanks.Add(EGloamSpell::TidalRing, 5);
	TestFalse(TEXT("Rank 5 is too low"), GloamPaths::WhyNot(Data, EGloamSpell::TidalRing, 1, true).IsEmpty());
	Data.SpellRanks.Add(EGloamSpell::TidalRing, 6);
	TestTrue(TEXT("The first choice in the delve"), GloamPaths::WhyNot(Data, EGloamSpell::TidalRing, 1, false).IsEmpty());
	Data.Paths.Add(EGloamSpell::TidalRing, 1);
	TestFalse(TEXT("No change in the delve"), GloamPaths::WhyNot(Data, EGloamSpell::TidalRing, 2, false).IsEmpty());
	const bool bAtBench = GloamPathCards::MayChange(nullptr, nullptr, EGloamScreen::Bench);
	TestTrue(TEXT("But at a bench"), bAtBench && GloamPaths::WhyNot(Data, EGloamSpell::TidalRing, 2, bAtBench).IsEmpty());
	TestFalse(TEXT("Nowhere is not a bench"), GloamPathCards::MayChange(nullptr, nullptr, EGloamScreen::None));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUiHeroBuildTest, "Gloamdelve.UiHero.Build", GloamUiHeroTestsLocal::Flags)

bool FGloamUiHeroBuildTest::RunTest(const FString& Parameters)
{
	using namespace GloamUiHeroTestsLocal;
	const FGloamBuild Young = FGloamBuild::Make(*Hero(Save(1)));
	TestTrue(TEXT("A new hero has a name, a trade and numbers"), Young.Name == TEXT("Test") && !Young.Trade.IsEmpty() && Young.Numbers.Num() > 6);
	TestTrue(TEXT("And no second calling, but the word when"), Young.Second == EGloamHeroClass::Count && !Young.Pair.IsEmpty() && Young.Paths.Num() == 0);

	FGloamHeroSave Data = Save(35, EGloamHeroClass::Harrier);
	Data.Calling = EGloamHeroClass::Wizard;
	Data.SecondButtons = Three(EGloamHeroClass::Wizard);
	for (const EGloamSpell Each : Data.SecondButtons) { Data.SpellRanks.Add(Each, 7); Data.Paths.Add(Each, 2); }
	const FGloamBuild Two = FGloamBuild::Make(*Hero(Data));
	TestTrue(TEXT("The pair and its knot"), Two.Second == EGloamHeroClass::Wizard && !Two.Pair.IsEmpty() && !Two.Knot.IsEmpty());
	int32 Lent = 0;
	for (const FGloamBuild::FPath& One : Two.Paths) { Lent += One.bLent && One.Path == 2 ? 1 : 0; }
	TestEqual(TEXT("The paths of the three borrowed skills"), Lent, static_cast<int32>(GloamCalling::Places));
	TestTrue(TEXT("In words it names the pair"), Two.Lines().Contains(Two.Pair));
	return true;
}

#endif
