// Tests of the forge: tables, forging, what gear remembers, curses, pieces with a story, and the hands that play weapons and rules.
#include "GloamRules.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamFamilies.h"
#include "Rules/GloamForge.h"
#include "Rules/GloamParts.h"

#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamForgeTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using FTimes = int32[GloamCount<EGloamFeat>()];

	FGloamHeroSave HeroOf(EGloamHeroClass Who, int32 Seed = 4711)
	{
		FGloamHeroSave Hero;
		Hero.HeroClass = Who;
		Hero.HeroSeed = Seed;
		Hero.Level = 20;
		Hero.DeepestFloor = 21;
		Hero.CurrentFloor = 21;
		Hero.FloorVisits = 40;
		Hero.Filings = 100000;
		Hero.Pack.SetNum(40);
		for (const FGloamCoreRow& Row : GloamForge::Cores()) { GloamForge::AddCore(Hero, Row.Id, 90); }
		return Hero;
	}

	FGloamItem Thing(const TCHAR* Base, EGloamRarity Rarity, uint32 Number = 7)
	{
		FGloamItem Item = GloamRulesInner::PlainItem(FName(Base), 30);
		Item.Id = FGuid(Number * 2654435761u, Number, Number ^ 0x55u, 3u);
		Item.Rarity = Rarity;
		GloamRulesInner::NameItem(Item);
		return Item;
	}

	FString Whole(const FGloamItem& Item)
	{
		FString Text = FString::Printf(TEXT("%u %s %d %d %s"), Item.Id.A, *Item.Base.ToString(), GloamIndex(Item.Rarity), Item.ItemLevel, *Item.Name);
		for (const FGloamAffix& Line : Item.Affixes) { Text += FString::Printf(TEXT(" %d=%f"), GloamIndex(Line.Stat), Line.Value); }
		for (const FGloamItemNote& Note : Item.Notes) { Text += FString::Printf(TEXT(" %s/%s/%d"), *Note.Kind.ToString(), *Note.Row.ToString(), Note.Count); }
		return Text;
	}

	template <typename TRow>
	bool AllDifferent(const TArray<TRow>& Rows)
	{
		TArray<FName> Seen;
		for (const TRow& Each : Rows) { Seen.AddUnique(Each.Id); }
		return Seen.Num() == Rows.Num();
	}
}

// ---------------------------------------------------------------- Tables

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamForgeTablesTest, "Gloamdelve.Forge.Tables", GloamForgeTestsLocal::Flags)
bool FGloamForgeTablesTest::RunTest(const FString& Parameters)
{
	using namespace GloamForgeTestsLocal;
	TestEqual(TEXT("cores"), GloamForge::Cores().Num(), 24);
	TestEqual(TEXT("deeds"), GloamForge::Feats().Num(), 30);
	TestEqual(TEXT("curses"), GloamForge::Curses().Num(), 16);
	TestEqual(TEXT("stories"), GloamForge::Stories().Num(), 20);
	TestTrue(TEXT("every name stands once"), AllDifferent(GloamForge::Cores()) && AllDifferent(GloamForge::Feats()) && AllDifferent(GloamForge::Curses()) && AllDifferent(GloamForge::Stories()));

	TArray<FString> Titles;
	const auto Check = [this](const TArray<FGloamGearRule>& Rules, const FString& At)
	{
		TestTrue(At + TEXT(" does something"), Rules.Num() > 0);
		for (const FGloamGearRule& Each : Rules) { TestTrue(At + TEXT(" is sound: ") + GloamGear::Words(Each).ToString(), GloamGear::IsSound(Each)); }
		TArray<FString> Words;
		GloamGear::Words(Rules).ToString().ParseIntoArray(Words, TEXT(" "));
		TestTrue(At + TEXT(" is short enough to read"), Words.Num() <= 36);
	};
	for (const FGloamCoreRow& Row : GloamForge::Cores())
	{
		Check(Row.Oddity, Row.Id.ToString());
		TestTrue(Row.Id.ToString() + TEXT(" has names"), !Row.Name.IsEmpty() && !Row.OddName.IsEmpty() && (Row.Part != EGloamPart::None) == Row.Where.IsEmpty());
		// Whatever is made of it, by whomever: the first line is certain.
		for (const FGloamItemBase& Base : GloamRules::ItemBases())
		{
			for (int32 Who = 0; Who < GloamCount<EGloamHeroClass>(); ++Who)
			{
				const EGloamHeroClass Class = static_cast<EGloamHeroClass>(Who);
				if (Base.ForClass(Class)) { TestTrue(Row.Id.ToString() + TEXT(" on ") + Base.Id.ToString(), GloamForge::SureStat(Base.Id, Row, Class) != EGloamStat::Count); }
			}
		}
	}
	for (const FGloamFeatRow& Row : GloamForge::Feats())
	{
		for (int32 Which = 0; Which < 2; ++Which)
		{
			Check(Row.Endings[Which], Row.Id.ToString());
			Titles.AddUnique(Row.Titles[Which].ToString());
		}
		TestTrue(Row.Id.ToString() + TEXT(" can be done"), Row.Need > 0 && !Row.Text.IsEmpty() && Row.What < EGloamFeat::Count);
	}
	TestEqual(TEXT("sixty different endings"), Titles.Num(), 60);
	for (const FGloamCurseRow& Row : GloamForge::Curses())
	{
		Check(Row.Price, Row.Id.ToString());
		Check(Row.Turned, Row.Id.ToString());
		TestTrue(Row.Id.ToString() + TEXT(" has a way out"), Row.Need > 0 && !Row.TurnText.IsEmpty() && !Row.TurnedName.IsEmpty());
	}
	int32 Ways[GloamCount<EGloamStoryWay>()] = {};
	for (const FGloamStoryRow& Row : GloamForge::Stories())
	{
		Check(Row.Rule, Row.Id.ToString());
		const FGloamItemBase* Base = GloamRules::FindBase(Row.Base);
		TestTrue(Row.Id.ToString() + TEXT(" is worn by everybody"), Base != nullptr);
		for (int32 Who = 0; Base && Who < GloamCount<EGloamHeroClass>(); ++Who) { TestTrue(Row.Id.ToString() + TEXT(" fits each class"), Base->ForClass(static_cast<EGloamHeroClass>(Who))); }
		++Ways[GloamIndex(Row.Way)];
	}
	for (const int32 There : Ways) { TestEqual(TEXT("two pieces on every way"), There, 2); }
	return true;
}

// ---------------------------------------------------------------- Forging

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamForgeMakeTest, "Gloamdelve.Forge.Make", GloamForgeTestsLocal::Flags)
bool FGloamForgeMakeTest::RunTest(const FString& Parameters)
{
	using namespace GloamForgeTestsLocal;
	int32 Made = 0;
	int32 Cursed = 0;
	int32 Over = 0;
	TArray<FString> Seen;
	for (int32 Who = 0; Who < GloamCount<EGloamHeroClass>(); ++Who)
	{
		const EGloamHeroClass Class = static_cast<EGloamHeroClass>(Who);
		for (const EGloamSlot Slot : { EGloamSlot::Weapon, EGloamSlot::Chest, EGloamSlot::Amulet })
		{
			for (const FName Base : GloamCraft::BasesFor(Class, Slot))
			{
				for (int32 CoreAt = 0; CoreAt < GloamForge::Cores().Num(); CoreAt += 5)
				{
					for (int32 Temper = 0; Temper < GloamCount<EGloamTemper>(); ++Temper)
					{
						GloamForge::FPlan Plan;
						Plan.Frame = Base;
						Plan.Core = GloamForge::Cores()[(CoreAt + Made) % GloamForge::Cores().Num()].Id;
						Plan.Temper = static_cast<EGloamTemper>(Temper);
						const FGloamCoreRow& Core = *GloamForge::Core(Plan.Core);
						FGloamHeroSave Hero = HeroOf(Class, 100 + Made);
						FGloamHeroSave Again = Hero;
						const GloamForge::FCost Cost = GloamForge::Price(Hero, Plan);
						const int32 Had = GloamForge::HaveCore(Hero, Core);
						const FGloamItem Item = GloamForge::Forge(Hero, Plan);
						if (!TestTrue(TEXT("it is made"), Item.IsValid())) { return false; }
						TestEqual(TEXT("loading again makes the same"), Whole(Item), Whole(GloamForge::Forge(Again, Plan)));
						TestTrue(TEXT("the next one is another"), Whole(Item) != Whole(GloamForge::Forge(Again, Plan)));
						TestEqual(TEXT("filings paid"), Hero.Filings, 100000 - Cost.Filings);
						TestEqual(TEXT("cores paid"), GloamForge::HaveCore(Hero, Core), Had - Cost.Cores);
						TestEqual(TEXT("it lies in the pack"), Whole(Hero.Pack[0]), Whole(Item));
						const bool bCursed = GloamForge::IsCursed(Item);
						const int32 Lines = GloamForge::LinesOf(Plan.Temper) + (bCursed ? 1 : 0);
						TestTrue(TEXT("lines"), Item.Affixes.Num() == Lines || GloamRulesInner::OpenLines(Item, Class).Num() == 0);
						const EGloamStat Sure = GloamForge::SureStat(Plan.Frame, Core, Class);
						const FGloamAffix* First = Item.Affixes.FindByPredicate([Sure](const FGloamAffix& Line) { return Line.Stat == Sure; });
						float Low = 0.f;
						float High = 0.f;
						GloamForge::SureRange(Plan.Temper, Sure, Item.ItemLevel, Low, High);
						TestTrue(TEXT("what the page calls certain is certain"), First && First->Value >= Low - 0.0001f && First->Value <= High + 0.0001f);
						TestTrue(TEXT("its oddity"), GloamForge::CoreOf(Item) == &Core);
						TestTrue(TEXT("never Storied"), Item.Rarity == EGloamRarity::Etched || Item.Rarity == EGloamRarity::Gilded);
						TestEqual(TEXT("level"), Item.ItemLevel, GloamCraft::MadeLevel(Hero));
						TestTrue(TEXT("only the hottest is cursed"), !bCursed || Plan.Temper == EGloamTemper::Over);
						Cursed += bCursed ? 1 : 0;
						Over += Plan.Temper == EGloamTemper::Over ? 1 : 0;
						FGloamItem Loaded = Item;
						TestTrue(TEXT("the repair of a file knows it"), GloamRulesInner::RepairItem(Loaded));
						TestEqual(TEXT("the repair of a file leaves it alone"), Whole(Loaded), Whole(Item));
						Seen.AddUnique(Item.Name);
						++Made;
					}
				}
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d pieces, %d names, %d of %d overheated ones cursed"), Made, Seen.Num(), Cursed, Over));
	TestTrue(TEXT("one in four is cursed"), FMath::Abs(static_cast<float>(Cursed) / static_cast<float>(FMath::Max(Over, 1)) - 0.25f) < 0.08f);

	// What it may not do.
	FGloamHeroSave Poor = HeroOf(EGloamHeroClass::Wizard);
	GloamForge::FPlan Plan;
	Plan.Frame = TEXT("ReadingHood");
	Plan.Core = TEXT("HallBrass");
	FText Why;
	Poor.Filings = 1;
	TestTrue(TEXT("no filings, no forging"), !GloamForge::MayForge(Poor, Plan, &Why) && !Why.IsEmpty() && !GloamForge::Forge(Poor, Plan).IsValid() && Poor.Filings == 1);
	Poor.Filings = 100000;
	Plan.Core = TEXT("NoSuchCore");
	TestFalse(TEXT("no core, no forging"), GloamForge::MayForge(Poor, Plan));
	Plan.Core = TEXT("KeelIron");
	Poor.Forge.Cores.Reset();
	TestFalse(TEXT("an empty drawer"), GloamForge::MayForge(Poor, Plan));
	Plan.Frame = TEXT("ClapperMaul");
	Plan.Core = TEXT("HallBrass");
	TestFalse(TEXT("not for this class"), GloamForge::MayForge(Poor, Plan));
	Plan.Frame = TEXT("ReadingHood");
	for (FGloamItem& Cell : Poor.Pack) { Cell = Thing(TEXT("ReadingHood"), EGloamRarity::Plain); }
	TestFalse(TEXT("no room"), GloamForge::MayForge(Poor, Plan));

	// Slow costs three times the filings of Quick.
	FGloamHeroSave Rich = HeroOf(EGloamHeroClass::Wizard);
	const int32 Quick = GloamForge::Price(Rich, Plan).Filings;
	Plan.Temper = EGloamTemper::Slow;
	TestTrue(TEXT("three times the filings"), FMath::Abs(GloamForge::Price(Rich, Plan).Filings - 3 * Quick) <= 3);
	return true;
}

// ---------------------------------------------------------------- Gear that remembers

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamForgeFeatsTest, "Gloamdelve.Forge.Remembers", GloamForgeTestsLocal::Flags)
bool FGloamForgeFeatsTest::RunTest(const FString& Parameters)
{
	using namespace GloamForgeTestsLocal;
	TestFalse(TEXT("Etched things forget"), GloamForge::Remembers(Thing(TEXT("ReadingHood"), EGloamRarity::Etched)));
	TestEqual(TEXT("one ending"), GloamForge::EndingsFor(Thing(TEXT("ReadingHood"), EGloamRarity::Moonlit)), 1);
	TestEqual(TEXT("two endings"), GloamForge::EndingsFor(Thing(TEXT("ReadingHood"), EGloamRarity::Storied)), 2);

	TArray<FName> Heard;
	for (uint32 Number = 1; Number <= 60; ++Number)
	{
		for (const FGloamFeatRow* Row : GloamForge::Hears(Thing(TEXT("ReadingHood"), EGloamRarity::Gilded, Number))) { Heard.AddUnique(Row->Id); }
	}
	TestTrue(TEXT("different pieces listen for different deeds"), Heard.Num() >= 28);

	FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Wizard);
	Hero.Worn.Add(EGloamSlot::Helmet, Thing(TEXT("ReadingHood"), EGloamRarity::Storied, 9));
	const FString Called = Hero.Worn[EGloamSlot::Helmet].Name;
	const TArray<const FGloamFeatRow*> Hears = GloamForge::Hears(Hero.Worn[EGloamSlot::Helmet]);
	TestEqual(TEXT("three deeds"), Hears.Num(), GloamForge::FeatsHeard);
	TestTrue(TEXT("always the same three"), Hears == GloamForge::Hears(Hero.Worn[EGloamSlot::Helmet]));

	FTimes Times = {};
	TestFalse(TEXT("nothing done, nothing told"), GloamForge::Count(Hero, Times));
	TestEqual(TEXT("and nothing written"), Hero.Worn[EGloamSlot::Helmet].Notes.Num(), 0);
	for (const FGloamFeatRow* Row : Hears) { Times[GloamIndex(Row->What)] = FMath::Max(Times[GloamIndex(Row->What)], Row->Need); }
	TArray<FText> News;
	TestTrue(TEXT("told once"), GloamForge::Count(Hero, Times, &News) && News.Num() == 3);
	News.Reset();
	TestFalse(TEXT("not twice"), GloamForge::Count(Hero, Times, &News));

	FGloamItem& Hood = Hero.Worn[EGloamSlot::Helmet];
	TestTrue(TEXT("ripe"), GloamForge::RipeFeat(Hood) != nullptr);
	TestFalse(TEXT("there is no third ending"), GloamForge::TakeEnding(Hood, Hears[0]->Id, 2));
	TestTrue(TEXT("the first ending"), GloamForge::TakeEnding(Hood, Hears[0]->Id, 1));
	TestFalse(TEXT("not the same deed again"), GloamForge::TakeEnding(Hood, Hears[0]->Id, 0));
	TestEqual(TEXT("the name says it"), Hood.Name, Called + TEXT(", ") + Hears[0]->Titles[1].ToString());
	TestTrue(TEXT("the second ending"), GloamForge::TakeEnding(Hood, Hears[1]->Id, 0));
	TestTrue(TEXT("and that is all"), !GloamForge::TakeEnding(Hood, Hears[2]->Id, 0) && !GloamForge::RipeFeat(Hood) && Hood.Notes.Num() == 2);
	TestFalse(TEXT("it listens no more"), GloamForge::Listens(Hero));
	int32 Works = 0;
	GloamForge::Rules(Hood, [&Works](FName, const TArray<FGloamGearRule>&) { ++Works; });
	TestEqual(TEXT("both work"), Works, 2);

	// One oddity and one ending speak, from the weapon on, until their hero says otherwise.
	{
		FGloamHeroSave Full = HeroOf(EGloamHeroClass::Wizard);
		const EGloamSlot Places[] = { EGloamSlot::Weapon, EGloamSlot::Helmet, EGloamSlot::Chest, EGloamSlot::Gloves };
		for (const EGloamSlot Place : Places)
		{
			FGloamItem Piece = Thing(TEXT("ReadingHood"), Place == EGloamSlot::Chest ? EGloamRarity::Storied : EGloamRarity::Gilded, 30 + GloamIndex(Place));
			FGloamItemNote Note;
			Note.Kind = GloamForge::Notes::Core;
			Note.Row = GloamForge::Cores()[GloamIndex(Place)].Id;
			Piece.Notes.Add(Note);
			Note.Kind = GloamForge::Notes::Ending;
			Note.Row = GloamForge::Feats()[GloamIndex(Place)].Id;
			Piece.Notes.Add(Note);
			if (Place == EGloamSlot::Chest)
			{
				Note.Row = GloamForge::Feats()[20].Id;
				Piece.Notes.Add(Note);
			}
			Full.Worn.Add(Place, Piece);
		}
		const auto Working = [&Full] { TArray<FName> Out; GloamForge::WornRules(Full, [&Out](FName Row, const TArray<FGloamGearRule>&) { Out.Add(Row); }); return Out; };
		const auto CoreAt = [](EGloamSlot Place) { return GloamForge::Cores()[GloamIndex(Place)].Id; };
		const auto DeedAt = [](EGloamSlot Place) { return GloamForge::Feats()[GloamIndex(Place)].Id; };
		TestTrue(TEXT("the weapon's oddity and ending, no more"), Working().Num() == 2 && Working().Contains(CoreAt(EGloamSlot::Weapon)) && Working().Contains(DeedAt(EGloamSlot::Weapon)));
		TestTrue(TEXT("each piece knows whether it is heard"), GloamForge::VoiceOf(Full, EGloamSlot::Weapon).Works == 2 && GloamForge::VoiceOf(Full, EGloamSlot::Chest).Has == 3 && GloamForge::VoiceOf(Full, EGloamSlot::Chest).Works == 0);
		TestTrue(TEXT("first its oddity"), GloamForge::SpeakNext(Full, EGloamSlot::Chest) == CoreAt(EGloamSlot::Chest));
		TestTrue(TEXT("the weapon keeps its ending"), Working().Num() == 2 && Working().Contains(CoreAt(EGloamSlot::Chest)) && Working().Contains(DeedAt(EGloamSlot::Weapon)));
		TestTrue(TEXT("then its ending"), GloamForge::SpeakNext(Full, EGloamSlot::Chest) == DeedAt(EGloamSlot::Chest));
		TestTrue(TEXT("then the other one of the two"), GloamForge::SpeakNext(Full, EGloamSlot::Chest) == GloamForge::Feats()[20].Id && Working().Contains(GloamForge::Feats()[20].Id));
		TestTrue(TEXT("and back again"), GloamForge::SpeakNext(Full, EGloamSlot::Chest) == DeedAt(EGloamSlot::Chest) && Working().Num() == 2);
		GloamForge::RepairItem(Full.Worn[EGloamSlot::Chest]);
		TestTrue(TEXT("the choice is there after loading"), Working().Contains(CoreAt(EGloamSlot::Chest)) && Working().Contains(DeedAt(EGloamSlot::Chest)));
		TestFalse(TEXT("nobody speaks what he has not"), GloamForge::Speak(Full, EGloamSlot::Gloves, DeedAt(EGloamSlot::Helmet)));
		Full.Worn.Remove(EGloamSlot::Chest);
		TestTrue(TEXT("taken off, the first ones speak again"), Working().Num() == 2 && Working().Contains(CoreAt(EGloamSlot::Weapon)));
		TestTrue(TEXT("a piece whose all is heard has nothing to change"), GloamForge::SpeakNext(Full, EGloamSlot::Weapon).IsNone());
	}
	for (const FGloamCoreRow& Row : GloamForge::Cores()) { TestTrue(TEXT("no core is called like a deed"), GloamForge::Feat(Row.Id) == nullptr); }

	// Of four stories two are heard, of four turned curses one, and every price that is not turned yet still works.
	{
		FGloamHeroSave Full = HeroOf(EGloamHeroClass::Wizard);
		const EGloamSlot Places[] = { EGloamSlot::Helmet, EGloamSlot::Chest, EGloamSlot::Gloves, EGloamSlot::Boots };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Places); ++Index)
		{
			FGloamItem Piece = Thing(*GloamForge::Stories()[Index].Base.ToString(), EGloamRarity::Gilded, 60 + Index);
			FGloamItemNote Note;
			Note.Kind = GloamForge::Notes::Story;
			Note.Row = GloamForge::Stories()[Index].Id;
			Piece.Notes.Add(Note);
			Note.Kind = Index < 3 ? GloamForge::Notes::Turned : GloamForge::Notes::Curse;
			Note.Row = GloamForge::Curses()[Index].Id;
			Piece.Notes.Add(Note);
			Full.Worn.Add(Places[Index], Piece);
		}
		const auto Voices = [&Full](bool bStories)
		{
			int32 Out = 0;
			GloamForge::WornRules(Full, [&Out, bStories](FName Row, const TArray<FGloamGearRule>&) { Out += (GloamForge::Story(Row) != nullptr) == bStories ? 1 : 0; });
			return Out;
		};
		const auto Speaks = [&Full](int32 Story)
		{
			bool bOut = false;
			GloamForge::WornRules(Full, [&bOut, Story](FName Row, const TArray<FGloamGearRule>&) { bOut |= Row == GloamForge::Stories()[Story].Id; });
			return bOut;
		};
		TestTrue(TEXT("two stories, one turned curse and one price"), Voices(true) == GloamForge::StoriesHeard && Voices(false) == GloamForge::TurnedHeard + 1);
		TestTrue(TEXT("the first two of them"), Speaks(0) && Speaks(1) && !Speaks(2));
		TestTrue(TEXT("the gloves speak up"), GloamForge::SpeakNext(Full, EGloamSlot::Gloves) == GloamForge::Stories()[2].Id && Speaks(2) && Speaks(0) && Voices(true) == 2);
		TestTrue(TEXT("the boots too, and the gloves stay"), GloamForge::SpeakNext(Full, EGloamSlot::Boots) == GloamForge::Stories()[3].Id && Speaks(3) && Speaks(2) && Voices(true) == 2);
		TestTrue(TEXT("their curse may take the word as well"), GloamForge::SpeakNext(Full, EGloamSlot::Gloves) == GloamForge::Curses()[2].Id && Voices(false) == GloamForge::TurnedHeard + 1);
		GloamForge::RepairItem(Full.Worn[EGloamSlot::Gloves]);
		TestTrue(TEXT("both choices last"), Speaks(2) && GloamForge::VoiceOf(Full, EGloamSlot::Gloves).Works == 2);
	}
	const auto Known = [](FName Row) { return (GloamForge::Core(Row) ? 1 : 0) + (GloamForge::Feat(Row) ? 1 : 0) + (GloamForge::Story(Row) ? 1 : 0) + (GloamForge::Curse(Row) ? 1 : 0); };
	for (const FGloamStoryRow& Row : GloamForge::Stories()) { TestEqual(TEXT("a story has a name of its own"), Known(Row.Id), 1); }
	for (const FGloamCurseRow& Row : GloamForge::Curses()) { TestEqual(TEXT("a curse has a name of its own"), Known(Row.Id), 1); }

	FGloamItem Broken = Hood;
	Broken.Notes.Append(Hood.Notes);
	Broken.Notes[0].Count = 7;
	Broken.Notes.AddDefaulted_GetRef().Kind = TEXT("FromLater");
	GloamForge::RepairItem(Broken);
	TestTrue(TEXT("repair keeps what it does not know"), Broken.Notes.Last().Kind == FName(TEXT("FromLater")));
	TestTrue(TEXT("repair takes out what is double or wrong"), Broken.Notes.Num() <= 3);
	return true;
}

// ---------------------------------------------------------------- Curses

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamForgeCursesTest, "Gloamdelve.Forge.Curses", GloamForgeTestsLocal::Flags)
bool FGloamForgeCursesTest::RunTest(const FString& Parameters)
{
	using namespace GloamForgeTestsLocal;
	FRandomStream Rng(12);
	int32 Cursed = 0;
	constexpr int32 Finds = 6000;
	for (int32 Time = 0; Time < Finds; ++Time)
	{
		const EGloamHeroClass Class = static_cast<EGloamHeroClass>(Time % GloamCount<EGloamHeroClass>());
		const FGloamItem Item = GloamRules::RollItem(Rng, 30, Time % 2 ? EGloamRarity::Etched : EGloamRarity::Gilded, EGloamSlot::None, Class);
		if (!GloamForge::IsCursed(Item)) { continue; }
		++Cursed;
		FGloamItem Clean = Item;
		Clean.Notes.Reset();
		const TArray<FGloamAffix> Strong = GloamRules::BaseStats(Item);
		const TArray<FGloamAffix> Plain = GloamRules::BaseStats(Clean);
		for (int32 Line = 0; Line < Strong.Num(); ++Line)
		{
			const bool bGrows = Strong[Line].Stat == EGloamStat::WeaponDamage || Strong[Line].Stat == EGloamStat::Armour || Strong[Line].Stat == EGloamStat::Health;
			TestTrue(TEXT("strong as one rarity more"), !bGrows || Strong[Line].Value > Plain[Line].Value);
		}
		FGloamItem Loaded = Item;
		TestTrue(TEXT("a file knows it"), GloamRulesInner::RepairItem(Loaded) && Whole(Loaded) == Whole(Item));
	}
	AddInfo(FString::Printf(TEXT("%d of %d finds cursed"), Cursed, Finds));
	TestTrue(TEXT("about three in a hundred"), Cursed > Finds * 0.02f && Cursed < Finds * 0.04f);
	int32 Early = 0;
	for (int32 Time = 0; Time < 1000; ++Time) { Early += GloamForge::IsCursed(GloamRules::RollItem(Rng, GloamForge::CursedLevel - 1, EGloamRarity::Etched, EGloamSlot::None, EGloamHeroClass::Wizard)) ? 1 : 0; }
	TestEqual(TEXT("none in the first floors"), Early, 0);

	// Every one of them can be turned.
	for (const FGloamCurseRow& Row : GloamForge::Curses())
	{
		FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Bellwarden);
		FGloamItem Item = Thing(TEXT("KettleHelm"), EGloamRarity::Etched);
		FGloamItemNote& Note = Item.Notes.AddDefaulted_GetRef();
		Note.Kind = GloamForge::Notes::Curse;
		Note.Row = Row.Id;
		GloamRulesInner::NameItem(Item);
		TestTrue(Row.Id.ToString() + TEXT(" is called so"), Item.Name.StartsWith(Row.Name.ToString()));
		Hero.Worn.Add(EGloamSlot::Helmet, Item);
		TestTrue(TEXT("it listens"), GloamForge::Listens(Hero));
		FTimes Times = {};
		Times[GloamIndex(Row.Turn)] = Row.Need - 1;
		TestTrue(TEXT("one is missing"), (Row.Need == 1 || !GloamForge::Count(Hero, Times)) && GloamForge::IsCursed(Hero.Worn[EGloamSlot::Helmet]));
		Times[GloamIndex(Row.Turn)] = 1;
		TestTrue(TEXT("turned"), GloamForge::Count(Hero, Times) && !GloamForge::IsCursed(Hero.Worn[EGloamSlot::Helmet]));
		const FGloamItem& After = Hero.Worn[EGloamSlot::Helmet];
		TestTrue(TEXT("and it stays strong"), GloamForge::StrengthOf(After) == EGloamRarity::Gilded && After.Name.StartsWith(Row.TurnedName.ToString()));
		TestTrue(TEXT("the card tells it"), GloamForge::Card(After).Num() > 0 && GloamForge::Card(Item).Num() > 1);
	}
	// What was owned before stays what it was.
	const FGloamItem Old = Thing(TEXT("KettleHelm"), EGloamRarity::Etched);
	TestTrue(TEXT("old things have nothing"), !GloamForge::IsCursed(Old) && GloamForge::StrengthOf(Old) == Old.Rarity && GloamForge::Card(Old).Num() == 0);
	return true;
}

// ---------------------------------------------------------------- Pieces with a story

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamForgeStoriesTest, "Gloamdelve.Forge.Stories", GloamForgeTestsLocal::Flags)
bool FGloamForgeStoriesTest::RunTest(const FString& Parameters)
{
	using namespace GloamForgeTestsLocal;
	TArray<FName> Any;
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		const FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Harrier, Seed * 7919);
		const TArray<FName> Own = GloamForge::OwnStories(Hero);
		TestEqual(TEXT("twelve"), Own.Num(), GloamForge::StoriesOwn);
		TestTrue(TEXT("the same twelve"), Own == GloamForge::OwnStories(Hero));
		TArray<FName> Once;
		for (const FName Id : Own) { Once.AddUnique(Id); Any.AddUnique(Id); }
		TestEqual(TEXT("none twice"), Once.Num(), Own.Num());
	}
	TestEqual(TEXT("each is some hero's"), Any.Num(), 20);

	FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Harrier);
	int32 Came = 0;
	int32 Last = -100;
	for (int32 Floor = 1; Floor <= 400; ++Floor)
	{
		Hero.FloorVisits = Floor;
		for (int32 Way = 0; Way < GloamCount<EGloamStoryWay>(); ++Way)
		{
			FGloamHeroSave Again = Hero;
			const FGloamItem Item = GloamForge::Offer(Hero, static_cast<EGloamStoryWay>((Way + Floor) % GloamCount<EGloamStoryWay>()), 21, Floor * 31);
			if (!Item.IsValid()) { continue; }
			TestEqual(TEXT("loading again gives the same"), Whole(Item), Whole(GloamForge::Offer(Again, static_cast<EGloamStoryWay>((Way + Floor) % GloamCount<EGloamStoryWay>()), 21, Floor * 31)));
			TestTrue(TEXT("two descents apart"), Floor - Last >= GloamForge::StoryPause);
			Last = Floor;
			++Came;
			const FGloamStoryRow* Row = GloamForge::StoryOf(Item);
			TestTrue(TEXT("it has its story, its name and its two endings"), Row && Item.Name == Row->Name.ToString() && GloamForge::EndingsFor(Item) == 2);
			TestTrue(TEXT("and no other power"), Item.Power == EGloamPower::None && Item.Affixes.Num() >= 3);
			FGloamItem Loaded = Item;
			TestTrue(TEXT("a file knows it"), GloamRulesInner::RepairItem(Loaded) && Whole(Loaded) == Whole(Item));
		}
	}
	TestEqual(TEXT("in the end all twelve came, and no more"), Came, GloamForge::StoriesOwn);

	FGloamHeroSave Cut = HeroOf(EGloamHeroClass::Harrier);
	Cut.Pack[3] = GloamForge::StoryPiece(GloamForge::Stories()[2], 20, 5);
	Cut.Forge.StoryFloor = 100000;
	GloamForge::RepairHero(Cut);
	TestTrue(TEXT("repair sees what the pack holds"), Cut.Forge.Stories.Contains(GloamForge::Stories()[2].Id) && Cut.Forge.StoryFloor <= Cut.FloorVisits);
	return true;
}

// ---------------------------------------------------------------- The hands

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamForgeHandsTest, "Gloamdelve.Forge.Hands", GloamForgeTestsLocal::Flags)
bool FGloamForgeHandsTest::RunTest(const FString& Parameters)
{
	using namespace GloamForgeTestsLocal;
	const bool bWasOn = GloamFamilies::IsOn();
	ON_SCOPE_EXIT { GloamFamilies::SetOn(bWasOn); };
	GloamFamilies::SetOn(false);
	TestFalse(TEXT("off, every weapon is as before"), GloamFamilies::HasRow(Thing(TEXT("BrassRod"), EGloamRarity::Plain), EGloamHeroClass::Wizard));
	GloamFamilies::SetOn(true);
	const struct { EGloamHeroClass Who; const TCHAR* First; const TCHAR* Second; const TCHAR* Third; } Rows[] =
	{
		{ EGloamHeroClass::Wizard, TEXT("Lampstaff"), TEXT("BrassRod"), TEXT("TuningFork") },
		{ EGloamHeroClass::Bellwarden, TEXT("ClapperMaul"), TEXT("AnchorHook"), TEXT("BellHammer") },
		{ EGloamHeroClass::Harrier, TEXT("ReelBow"), TEXT("HarpoonGun"), TEXT("TwinCrossbow") },
		{ EGloamHeroClass::Wickblade, TEXT("WickKnives"), TEXT("HookKnives"), TEXT("GlassStilettos") },
		{ EGloamHeroClass::Clockwright, TEXT("WindingKey"), TEXT("RivetGun"), TEXT("SpringHammer") },
	};
	for (const auto& Row : Rows)
	{
		TestFalse(FString(Row.First) + TEXT(" stays as it was"), GloamFamilies::HasRow(Thing(Row.First, EGloamRarity::Plain), Row.Who));
		for (const TCHAR* Base : { Row.Second, Row.Third })
		{
			TestTrue(FString(Base) + TEXT(" has a row of its own"), GloamFamilies::HasRow(Thing(Base, EGloamRarity::Plain), Row.Who));
			TestFalse(FString(Base) + TEXT(" says what it does"), GloamFamilies::Blurb(Base).IsEmpty());
			FGloamRowHand Hand;
			Hand.Take(Thing(Base, EGloamRarity::Plain), Row.Who);
			float Clock = 1.f;
			int32 Longest = 0;
			for (int32 Blow = 0; Blow < 24; ++Blow)
			{
				Hand.Begin(Clock);
				TestTrue(FString(Base) + TEXT(" strikes in time"), Hand.Seconds() > 0.05f && Hand.Seconds() < 2.5f && GloamFamilies::LeadOf(Hand.Move()) < Hand.Move().Seconds + 0.01f);
				TestTrue(FString(Base) + TEXT(" does harm"), Hand.Share() > 0.f && Hand.Move().Reach > 0.f);
				Longest = FMath::Max(Longest, Hand.Place());
				Hand.WentOff(Clock);
				Clock += Hand.Seconds();
			}
			// A row waits a while, then it begins again.
			Hand.Begin(Clock + 10.f);
			TestEqual(FString(Base) + TEXT(" begins again after a pause"), Hand.Place(), 0);
		}
	}

	// Broken off by a dodge: the same blow again.
	FGloamRowHand Broken;
	Broken.Take(Thing(TEXT("HookKnives"), EGloamRarity::Plain), EGloamHeroClass::Wickblade);
	Broken.Begin(1.f);
	Broken.WentOff(1.f);
	Broken.Begin(1.3f);
	const int32 Was = Broken.Place();
	Broken.Begin(1.6f);
	TestEqual(TEXT("a blow that was broken off comes again"), Broken.Place(), Was);

	// The thirty later weapons: each has a word that does something, and says so.
	using EWhat = FGloamRowDeed::EWhat;
	const auto RowOfBase = [](const TCHAR* Base)
	{
		EGloamHeroClass Who = EGloamHeroClass::Wizard;
		const uint64 Mask = GloamArmoury::Family(GloamArmoury::Kind(Base)->Family)->ClassMask;
		for (int32 Index = GloamCount<EGloamHeroClass>() - 1; Index >= 0; --Index) { if (Mask & (1ull << Index)) { Who = static_cast<EGloamHeroClass>(Index); } }
		FGloamRowHand Hand;
		Hand.Take(Thing(Base, EGloamRarity::Plain), Who);
		return Hand;
	};
	// Strikes the same foe with every blow and gathers what comes of it.
	const auto Fight = [](FGloamRowHand& Hand, int32 Blows, FGloamRowSeen Foe, bool bNewFoes = false)
	{
		TArray<FGloamRowDeed> All;
		float Time = 1.f;
		for (int32 Blow = 0; Blow < Blows; ++Blow)
		{
			Hand.Begin(Time);
			Hand.WentOff(Time);
			if (bNewFoes) { ++Foe.Key; }
			Hand.Landed(Foe, Time, All);
			Time += Hand.Seconds();
		}
		return All;
	};
	FGloamRowSeen Foe;
	Foe.Key = 7;
	Foe.Gap = 60.f;
	const struct { const TCHAR* Base; EWhat What; } Sets[] =
	{
		{ TEXT("DriftCrook"), EWhat::RingAt }, { TEXT("SoundingPole"), EWhat::Lift }, { TEXT("SwingLamp"), EWhat::Flame }, { TEXT("TideGong"), EWhat::Bump },
		{ TEXT("EelFork"), EWhat::Pin }, { TEXT("PileDriver"), EWhat::Slow }, { TEXT("GrapnelChain"), EWhat::Bump }, { TEXT("LongGaff"), EWhat::Bump },
		{ TEXT("WeightedNet"), EWhat::Net }, { TEXT("BoilerFists"), EWhat::RingHere }, { TEXT("BellowsGun"), EWhat::Feed }, { TEXT("SailShears"), EWhat::Spread },
	};
	for (const auto& Each : Sets)
	{
		FGloamRowHand Hand = RowOfBase(Each.Base);
		const TArray<FGloamRowDeed> Came = Fight(Hand, 24, Foe);
		TestTrue(FString(Each.Base) + TEXT(" sets its habit going"), Came.ContainsByPredicate([&Each](const FGloamRowDeed& One) { return One.What == Each.What; }));
	}
	int32 Later = 0;
	for (const FGloamKindRow& Kind : GloamArmoury::Kinds())
	{
		if (Kind.From != 11) { continue; }
		++Later;
		TestFalse(Kind.Base.ToString() + TEXT(" says what it does"), GloamFamilies::Blurb(Kind.Base).IsEmpty());
		FGloamRowHand Hand = RowOfBase(*Kind.Base.ToString());
		TestTrue(Kind.Base.ToString() + TEXT(" has a row"), Hand.IsOn());
		Fight(Hand, 40, Foe);
		TestTrue(Kind.Base.ToString() + TEXT(" stays within its lids"), Hand.Harm(Foe, 1.f) <= 1.f + GloamFamilies::MostMore && Hand.Seconds() > 0.08f && Hand.Share() < 8.f);
	}
	TestEqual(TEXT("thirty of them"), Later, 30);
	{
		FGloamRowHand Sabre = RowOfBase(TEXT("WhaleboneSabre"));
		Fight(Sabre, 3, Foe);
		Sabre.Begin(1.f + 3.f * 0.32f);
		Sabre.WentOff(1.f + 3.f * 0.32f);
		TestEqual(TEXT("three hits, then a sure one"), Sabre.Touch(Foe, 2.f).Crit, 1.f);
		FGloamRowHand Stone = RowOfBase(TEXT("MooringStone"));
		Stone.Begin(1.f);
		const float First = Stone.Seconds() / Stone.Move().Seconds;
		Stone.WentOff(1.f);
		Stone.Begin(2.f);
		TestTrue(TEXT("the second blow of the stone comes sooner"), Stone.Seconds() / Stone.Move().Seconds < First - 0.1f);
		FGloamRowHand Driver = RowOfBase(TEXT("PileDriver"));
		Fight(Driver, 1, Foe);
		Driver.Begin(1.8f);
		Driver.WentOff(1.8f);
		TestTrue(TEXT("twice on the same foe staggers it"), Driver.Touch(Foe, 1.8f).bStagger);
		FGloamRowSeen Another = Foe;
		Another.Key = 8;
		TestFalse(TEXT("another foe is not staggered"), Driver.Touch(Another, 1.8f).bStagger);
		FGloamRowHand Gloves = RowOfBase(TEXT("PistonGloves"));
		Fight(Gloves, 6, Foe, true);
		TestTrue(TEXT("new foes make the gloves quick"), Gloves.Seconds() < 0.95f * Gloves.Move().Seconds);
		FGloamRowHand Lance = RowOfBase(TEXT("HeronLance"));
		Lance.Begin(1.f);
		Lance.WentOff(1.f);
		const float Standing = Lance.Share();
		Lance.Walked(4.f);
		Lance.Begin(1.f + 10.f);
		Lance.WentOff(1.f + 10.f);
		TestEqual(TEXT("a run of four meters"), Lance.Share() / FMath::Max(Standing, 0.01f), 1.24f, 0.01f);
		FGloamRowHand Pike = RowOfBase(TEXT("BoatPike"));
		Pike.Begin(1.f);
		FGloamRowSeen Tip = Foe;
		Tip.Gap = 250.f;
		TestTrue(TEXT("the tip of the pike hits harder than the shaft"), Pike.Harm(Tip, 1.f) > 1.2f && Pike.Harm(Foe, 1.f) < 1.f);
		FGloamRowHand Rudder = RowOfBase(TEXT("RudderBlade"));
		Rudder.Begin(1.f);
		Rudder.Meets(4);
		TestEqual(TEXT("four foes at once"), Rudder.Harm(Foe, 1.f), 1.32f, 0.001f);
		FGloamRowHand Flag = RowOfBase(TEXT("SignalPole"));
		Fight(Flag, 3, Foe);
		Flag.Begin(1.f + 1.7f);
		TestTrue(TEXT("behind the flag a wide cut"), Flag.Wider() > 1.3f);
		FGloamRowHand Claws = RowOfBase(TEXT("ShellClaws"));
		const bool bUpAtFirst = Claws.FrontGuard(1.f) > 0.f;
		Claws.Begin(1.f);
		Claws.WentOff(1.f);
		TestTrue(TEXT("the claws guard whoever does not strike"), bUpAtFirst && Claws.FrontGuard(1.2f) == 0.f && Claws.FrontGuard(3.f) > 0.f);
	}

	// The crossbow is loaded by a dodge.
	FGloamRowHand Bow;
	Bow.Take(Thing(TEXT("TwinCrossbow"), EGloamRarity::Plain), EGloamHeroClass::Harrier);
	float Clock = 1.f;
	int32 Bolts = 0;
	do { Bow.Begin(Clock); Bow.WentOff(Clock); ++Bolts; if (Bow.IsLast()) { break; } Clock += Bow.Seconds(); } while (Bolts < 40);
	TestEqual(TEXT("ten bolts"), Bolts, 10);
	TestTrue(TEXT("then it loads"), Bow.IsLoading(Clock + 0.3f));
	TestTrue(TEXT("a dodge loads it"), Bow.Dodged(Clock + 0.3f) && !Bow.IsLoading(Clock + 0.3f));

	// Rules of gear.
	const TArray<FGloamGearRule> Two = { FGloamGearRule(EGloamWhen::Always, EGloamDo::Harm, 0.10f).Where(EGloamIf::Large), FGloamGearRule(EGloamWhen::Basic, EGloamDo::Round, 0.5f).Every(3).Wide(200.f) };
	const TArray<FGloamGearRule> Huge = { FGloamGearRule(EGloamWhen::Always, EGloamDo::Harm, 3.f), FGloamGearRule(EGloamWhen::Always, EGloamDo::Guard, 3.f) };
	FGloamGearHand Gear;
	Gear.Clear();
	Gear.Add(TEXT("Two"), Two);
	Gear.Settle();
	FGloamGearNow Now;
	Now.Clock = 5.f;
	FGloamGearFoe Small;
	FGloamGearFoe Large;
	Large.bLarge = true;
	TestEqual(TEXT("not for small ones"), Gear.Harm(Now, Small, EGloamWhen::Basic), 1.f, 0.0001f);
	TestEqual(TEXT("for large ones"), Gear.Harm(Now, Large, EGloamWhen::Basic), 1.1f, 0.0001f);
	TArray<FGloamGearDeed> Deeds;
	Gear.Tell(EGloamWhen::Basic, Now, &Small, Deeds);
	Gear.Clear();                                                        // taken off and on between two blows
	Gear.Add(TEXT("Two"), Two);
	Gear.Settle();
	Gear.Tell(EGloamWhen::Basic, Now, &Small, Deeds);
	TestEqual(TEXT("not yet"), Deeds.Num(), 0);
	Gear.Tell(EGloamWhen::Basic, Now, &Small, Deeds);
	TestEqual(TEXT("the third"), Deeds.Num(), 1);
	Gear.Clear();
	Gear.Add(TEXT("Huge"), Huge);
	Gear.Settle();
	TestEqual(TEXT("there is a lid on it"), Gear.Harm(Now, Small, EGloamWhen::Skill), 1.f + GloamGear::HarmMost, 0.0001f);
	TestEqual(TEXT("there is a lid on this too"), Gear.Taken(Now), 1.f - GloamGear::GuardMost, 0.0001f);
	return true;
}

#endif
