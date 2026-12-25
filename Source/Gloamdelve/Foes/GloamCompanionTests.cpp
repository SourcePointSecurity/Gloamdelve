// The rules of the companions. They need no world and no content:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Companions; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Foes/GloamCompanion.h"
#include "Foes/GloamCompanionKeeper.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "UObject/Package.h"

#include <limits>

namespace GloamCompanionTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FGloamHeroSave NewSave(int32 Level = 20, EGloamHeroClass Class = EGloamHeroClass::Wizard)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid::NewGuid();
		Data.HeroName = TEXT("Test");
		Data.HeroClass = Class;
		Data.Level = Level;
		Data.HeroSeed = 5;
		return Data;
	}

	UGloamHero* Load(const FGloamHeroSave& Data)
	{
		UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
		Hero->LoadFrom(Data);
		return Hero;
	}

	TArray<EGloamCompanion> All()
	{
		TArray<EGloamCompanion> Out;
		for (int32 Index = 1; Index < GloamCount<EGloamCompanion>(); ++Index) { Out.Add(static_cast<EGloamCompanion>(Index)); }
		return Out;
	}

	FGloamItem Roll(EGloamSlot Slot, int32 Level, EGloamRarity Rarity = EGloamRarity::Gilded)
	{
		FRandomStream Rng(77);
		FGloamItem Item = GloamRules::RollItem(Rng, Level, Rarity, Slot, EGloamHeroClass::Wizard);
		Item.Id = FGuid::NewGuid();      // the same seed gives the same id, and the pack finds things by it
		return Item;
	}

	// A small floor: a room of 12 by 12 cells.
	FGloamFloorInfo Room(int32 Floor, int32 Seed)
	{
		FGloamFloorInfo Info;
		Info.Floor = Floor;
		Info.Seed = Seed;
		Info.Width = Info.Height = 12;
		Info.Cells.Init(EGloamCell::Room, 144);
		Info.Start = FIntPoint(1, 1);
		Info.Exit = FIntPoint(10, 10);
		return Info;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanionTableTest, "Gloamdelve.Companions.Table", GloamCompanionTestsLocal::Flags)
bool FGloamCompanionTableTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanionTestsLocal;
	for (const EGloamCompanion Who : All())
	{
		const FGloamCompanionRow& Row = GloamCompanions::Row(Who);
		const FString Name = Row.Short.ToString();
		TestTrue(TEXT("Row stands in its place"), Row.Who == Who);
		TestFalse(TEXT("Has a name"), Name.IsEmpty() || Row.Name.IsEmpty() || Row.Story.IsEmpty() || Row.MeetWhere.IsEmpty());
		TestTrue(*(Name + TEXT(": found by name")), GloamCompanions::FromName(StaticEnum<EGloamCompanion>()->GetNameStringByValue(static_cast<int64>(Who))) == Who);
		for (const FGloamCompanionSkill& Skill : Row.Skills) { TestFalse(*(Name + TEXT(": skill has words")), Skill.Name.IsEmpty() || Skill.Blurb.IsEmpty()); }
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float By = Row.Likes[Index].By;
			TestTrue(*(Name + TEXT(": two likes, then two dislikes")), Index < 2 ? By > 0.f : By < 0.f);
			TestTrue(*(Name + TEXT(": one to four at a time")), FMath::Abs(By) >= 1.f && FMath::Abs(By) <= 4.f);
			TestTrue(*(Name + TEXT(": judged")), GloamCompanions::Judge(Who, Row.Likes[Index].What) == &Row.Likes[Index]);
		}
		for (int32 When = 0; When < static_cast<int32>(EGloamCompanionTalk::Count); ++When)
		{
			TestTrue(*FString::Printf(TEXT("%s has a line for occasion %d"), *Name, When), GloamCompanions::LineCount(Who, static_cast<EGloamCompanionTalk>(When)) > 0);
		}
		// Not so strong that the hero could stand by: a blow each beat, never more than the hero's own.
		TestTrue(*(Name + TEXT(": harm a second")), Row.Blow / Row.Every >= 0.2f && Row.Blow / Row.Every <= 0.5f);
		TestFalse(*(Name + TEXT(": a home")), GloamCompanionPlaces::HomeMesh(Who).IsNone());
	}
	TestTrue(TEXT("Nobody is an empty row"), GloamCompanions::Row(EGloamCompanion::None).Who == EGloamCompanion::None);
	TestTrue(TEXT("Neither is a bad value"), GloamCompanions::Row(static_cast<EGloamCompanion>(200)).Who == EGloamCompanion::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanionLikingTest, "Gloamdelve.Companions.Liking", GloamCompanionTestsLocal::Flags)
bool FGloamCompanionLikingTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanionTestsLocal;
	using namespace GloamCompanions;
	FGloamHeroSave Save = NewSave();
	const EGloamCompanion Who = EGloamCompanion::Wenna;
	TestEqual(TEXT("A stranger does not care"), Like(Save, Who, 4.f), 0.f);
	TestFalse(TEXT("A stranger does not come"), Come(Save, Who));
	TestTrue(TEXT("Met"), Meet(Save, Who));
	TestFalse(TEXT("Only once"), Meet(Save, Who));
	TestTrue(TEXT("Comes"), Come(Save, Who));
	TestFalse(TEXT("Is there already"), Come(Save, Who));
	TestEqual(TEXT("One skill from the start"), SkillsOpen(Save, Who), 1);
	Like(Save, Who, 30.f);
	TestEqual(TEXT("Two at 30"), SkillsOpen(Save, Who), 2);
	Like(Save, Who, -25.f);
	TestEqual(TEXT("Trust falls"), Liking(Save, Who), 5.f);
	TestEqual(TEXT("What is open stays open"), SkillsOpen(Save, Who), 2);
	Like(Save, Who, 64.f);
	TestEqual(TEXT("Not yet"), SkillsOpen(Save, Who), 2);
	Like(Save, Who, 1.f);
	TestEqual(TEXT("Three at 70"), SkillsOpen(Save, Who), 3);
	TestFalse(TEXT("No gift yet"), HasGift(Save, Who));
	Like(Save, Who, 500.f);
	TestEqual(TEXT("Never above 100"), Liking(Save, Who), 100.f);
	TestTrue(TEXT("Gift"), HasGift(Save, Who));
	Like(Save, Who, -50.f);
	TestTrue(TEXT("The gift is for good"), HasGift(Save, Who));
	TestEqual(TEXT("Nonsense changes nothing"), Like(Save, Who, std::numeric_limits<float>::quiet_NaN()), 0.f);
	TestTrue(TEXT("Stays"), Stay(Save));
	TestTrue(TEXT("Gift works at home"), HasGift(Save, Who));

	// The limit of one floor, both ways.
	Meet(Save, EGloamCompanion::Biscuit);
	float Spent = 0.f;
	for (int32 Count = 0; Count < 20; ++Count) { LikeOnFloor(Save, EGloamCompanion::Biscuit, 2.f, 1.5f, Spent); }
	TestEqual(TEXT("Twelve a floor"), Liking(Save, EGloamCompanion::Biscuit), MostAFloor);
	Spent = 0.f;
	for (int32 Count = 0; Count < 20; ++Count) { LikeOnFloor(Save, EGloamCompanion::Biscuit, -2.f, 1.5f, Spent); }
	TestEqual(TEXT("Nor lost faster"), Liking(Save, EGloamCompanion::Biscuit), 0.f);
	Spent = 0.f;
	TestEqual(TEXT("Animals like faster"), LikeOnFloor(Save, EGloamCompanion::Biscuit, 2.f, 1.5f, Spent), 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanionGearTest, "Gloamdelve.Companions.Gear", GloamCompanionTestsLocal::Flags)
bool FGloamCompanionGearTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanionTestsLocal;
	using namespace GloamCompanions;
	UGloamHero* Hero = Load(NewSave());
	Hero->Change([](FGloamHeroSave& Save) { Meet(Save, EGloamCompanion::Isolt); return Meet(Save, EGloamCompanion::OldNan); });
	const FGloamItem Weapon = Roll(EGloamSlot::Weapon, 20);
	const FGloamItem Collar = Roll(EGloamSlot::Amulet, 20);
	TestTrue(TEXT("Rolled"), Weapon.IsValid() && Collar.IsValid());
	Hero->AddItem(Weapon);
	Hero->AddItem(Collar);
	const auto CellOf = [Hero](const FGloamItem& Item) { return Hero->Data().Pack.IndexOfByPredicate([&Item](const FGloamItem& Each) { return Each.IsValid() && Each.Id == Item.Id; }); };
	const int32 Free = Hero->FreeCells();
	const auto Hand = [Hero](EGloamCompanion Who, int32 Place, int32 Cell) { return Hero->Change([=](FGloamHeroSave& Save) { return Give(Save, Who, Place, Cell); }); };
	TestFalse(TEXT("An amulet is no weapon"), Hand(EGloamCompanion::Isolt, 0, CellOf(Collar)));
	TestFalse(TEXT("A crab holds no staff"), Hand(EGloamCompanion::OldNan, 0, CellOf(Weapon)));
	TestFalse(TEXT("A stranger gets nothing"), Hand(EGloamCompanion::Corvin, 0, CellOf(Weapon)));
	TestFalse(TEXT("No such cell"), Hand(EGloamCompanion::Isolt, 0, 9999));
	TestTrue(TEXT("Given"), Hand(EGloamCompanion::Isolt, 0, CellOf(Weapon)));
	TestTrue(TEXT("Collar"), Hand(EGloamCompanion::OldNan, 0, CellOf(Collar)));
	TestEqual(TEXT("Both left the pack"), Hero->FreeCells(), Free + 2);

	const FGloamCompanionStrength Armed = Strength(Hero->Data(), EGloamCompanion::Isolt);
	TestTrue(TEXT("A weapon helps, not more than three fifths"), Armed.Damage > 1.1f && Armed.Damage <= 1.6f);
	const FGloamCompanionStrength Nan = Strength(Hero->Data(), EGloamCompanion::OldNan);
	TestTrue(TEXT("A collar does for both"), Nan.Damage > 1.f && Nan.Health > 1.f);
	const FGloamItem Deep = Roll(EGloamSlot::Weapon, 4000, EGloamRarity::Storied);
	TestTrue(TEXT("Never beyond the limit"), StrengthWith(Hero->Data(), EGloamCompanion::Isolt, 0, Deep).Damage <= 1.6f);

	TestTrue(TEXT("Taken back"), Hero->Change([](FGloamHeroSave& Save) { return TakeBack(Save, EGloamCompanion::Isolt, 0); }));
	TestTrue(TEXT("It is the same one"), CellOf(Weapon) != INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanionRepairTest, "Gloamdelve.Companions.Repair", GloamCompanionTestsLocal::Flags)
bool FGloamCompanionRepairTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanionTestsLocal;
	using namespace GloamCompanions;

	// A hero from before there were companions.
	const UGloamHero* Old = Load(NewSave());
	TestTrue(TEXT("Nobody is along"), Old->Data().With == EGloamCompanion::None);
	TestEqual(TEXT("Foes are as they were"), RangeShare(Old->Data()), 1.f);

	FGloamHeroSave Bad = NewSave();
	Bad.With = static_cast<EGloamCompanion>(99);
	FGloamCompanionState& Wenna = Bad.Companions.Add(EGloamCompanion::Wenna);
	Wenna.Liking = std::numeric_limits<float>::infinity();
	Wenna.bKnown = true;
	const FGloamItem Weapon = Roll(EGloamSlot::Weapon, 20);
	const FGloamItem Ring = Roll(EGloamSlot::RingLeft, 20);
	Wenna.Gear = { Ring, Weapon, Weapon };                  // the wrong way round, and one too many
	FGloamCompanionState& Biscuit = Bad.Companions.Add(EGloamCompanion::Biscuit);
	Biscuit.Liking = 5000.f;
	Bad.Companions.Add(EGloamCompanion::Count).Gear = { Roll(EGloamSlot::Amulet, 20) };

	const UGloamHero* Hero = Load(Bad);
	const FGloamHeroSave& Now = Hero->Data();
	TestTrue(TEXT("Nobody is along who does not exist"), Now.With == EGloamCompanion::None);
	TestFalse(TEXT("The impossible one is gone"), Now.Companions.Contains(EGloamCompanion::Count));
	TestEqual(TEXT("Liking is a number again"), Liking(Now, EGloamCompanion::Wenna), 0.f);
	TestTrue(TEXT("Whoever likes the hero that much is known and has given the keepsake"), Known(Now, EGloamCompanion::Biscuit) && HasGift(Now, EGloamCompanion::Biscuit));
	TestEqual(TEXT("Two places"), Now.Companions.FindChecked(EGloamCompanion::Wenna).Gear.Num(), 2);
	int32 Items = 0;
	TSet<FGuid> Ids;
	for (const FGloamItem& Item : Now.Pack) { if (Item.IsValid()) { ++Items; Ids.Add(Item.Id); } }
	TestTrue(TEXT("What did not fit is in the pack"), Items >= 4);
	TestEqual(TEXT("No two of them are the same"), Ids.Num(), Items);

	// Once more: nothing changes any further.
	const UGloamHero* Again = Load(Now);
	int32 Later = 0;
	for (const FGloamItem& Item : Again->Data().Pack) { Later += Item.IsValid() ? 1 : 0; }
	TestEqual(TEXT("Repair is done after one time"), Later, Items);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanionMeetingTest, "Gloamdelve.Companions.Meeting", GloamCompanionTestsLocal::Flags)
bool FGloamCompanionMeetingTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanionTestsLocal;
	using namespace GloamCompanionPlaces;
	FGloamHeroSave Save = NewSave();
	TestTrue(TEXT("Nobody on floor 6"), WhoWaits(Save, Room(6, 1), true) == EGloamCompanion::None);
	TestTrue(TEXT("Wenna on floor 7"), WhoWaits(Save, Room(7, 1), false) == EGloamCompanion::Wenna);
	TestTrue(TEXT("Also far below"), WhoWaits(Save, Room(52, 1), false) == EGloamCompanion::Wenna);
	FGloamFloorInfo Arena = Room(10, 1);
	Arena.bBossFloor = true;
	TestTrue(TEXT("Not in an arena"), WhoWaits(Save, Arena, false) == EGloamCompanion::None);
	GloamCompanions::Meet(Save, EGloamCompanion::Wenna);
	TestTrue(TEXT("Isolt wants water"), WhoWaits(Save, Room(12, 1), false) == EGloamCompanion::None);
	TestTrue(TEXT("Isolt with water"), WhoWaits(Save, Room(12, 1), true) == EGloamCompanion::Isolt);
	TestTrue(TEXT("Isolt brings her own"), WhoWaits(Save, Room(16, 1), false) == EGloamCompanion::Isolt);
	GloamCompanions::Meet(Save, EGloamCompanion::Isolt);
	TestTrue(TEXT("Then nobody just stands about"), WhoWaits(Save, Room(30, 1), true) == EGloamCompanion::None);

	const auto Anywhere = [](const FIntPoint&) { return true; };
	TSet<FIntPoint> Seen;
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		const FGloamFloorInfo Info = Room(9, Seed);
		FIntPoint First, Second;
		TestTrue(TEXT("There is room"), PickWaitingCell(Info, Anywhere, First) && PickWaitingCell(Info, Anywhere, Second));
		TestTrue(TEXT("The same floor, the same place"), First == Second);
		TestTrue(TEXT("Not at the start or the exit"), First != Info.Start && First != Info.Exit);
		TestTrue(TEXT("Not round the first corner"), FMath::Abs(First.X - 1) + FMath::Abs(First.Y - 1) >= 7);
		Seen.Add(First);
	}
	TestTrue(TEXT("Other floors, other places"), Seen.Num() > 12);
	FIntPoint Never;
	TestFalse(TEXT("Nowhere is an answer too"), PickWaitingCell(Room(9, 1), [](const FIntPoint&) { return false; }, Never));

	// At the Mooring nobody stands on another's feet.
	const TArray<EGloamCompanion> Five = All();
	for (int32 A = 0; A < Five.Num(); ++A)
	{
		for (int32 B = A + 1; B < Five.Num(); ++B)
		{
			TestTrue(TEXT("Places apart"), FVector::Dist2D(PlaceAt(Five[A]).GetLocation(), PlaceAt(Five[B]).GetLocation()) > 150.0);
			TestTrue(TEXT("Homes apart"), FVector::Dist2D(HomeAt(Five[A]).GetLocation(), HomeAt(Five[B]).GetLocation()) > HomeRadius(Five[A]) + HomeRadius(Five[B]));
		}
	}
	return true;
}

#endif
