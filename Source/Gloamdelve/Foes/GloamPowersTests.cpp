// Gloamdelve.Powers.*: standing, saves and tables of the three powers inside the engine. None of them needs a world.
// The fights themselves are measured without the engine, in Core/Powers; what is checked here is that both have the same numbers.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Foes/GloamPowerRules.h"
#include "Foes/GloamSides.h"
#include "Rules/GloamStanding.h"
#include "World/GloamCommissions.h"

namespace GloamPowersTestLocal
{
	using namespace GloamPowerRules;
	FString Of(EBody Body) { return StaticEnum<EGloamFoeKind>()->GetNameStringByValue(static_cast<int64>(GloamStanding::KindOf(Body))); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPowersTableTest, "Gloamdelve.Powers.Table",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPowersTableTest::RunTest(const FString& Parameters)
{
	using namespace GloamPowersTestLocal;
	for (int32 i = 0; i < NumBodies; ++i)
	{
		const EBody Which = static_cast<EBody>(i);
		const FBody Row = Body(Which);
		const FGloamFoeInfo& Real = GloamRules::Foe(GloamStanding::KindOf(Which));
		const FString Who = Of(Which);
		TestEqual(*(Who + TEXT(": health")), static_cast<float>(Row.Health), Real.Health);
		TestEqual(*(Who + TEXT(": damage")), static_cast<float>(Row.Hit), Real.Damage);
		TestEqual(*(Who + TEXT(": speed")), static_cast<float>(Row.Speed), Real.Speed);
		TestEqual(*(Who + TEXT(": first floor")), static_cast<int32>(Row.FromFloor), Real.MinFloor);
		TestTrue(*(Who + TEXT(": its power")), GloamStanding::OfKind(GloamStanding::KindOf(Which)) == Row.Power);
		EBody Back = EBody::Count;
		TestTrue(*(Who + TEXT(": found again")), GloamStanding::BodyOf(GloamStanding::KindOf(Which), Back) && Back == Which);
	}
	for (int32 i = 0; i < GloamCount<EGloamFoeKind>(); ++i)
	{
		EBody Body = EBody::Count;
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(i);
		TestEqual(TEXT("whoever has a power has a row, and the other way round"), GloamStanding::OfKind(Kind) < EPower::Count, GloamStanding::BodyOf(Kind, Body));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPowersStandingTest, "Gloamdelve.Powers.Standing",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPowersStandingTest::RunTest(const FString& Parameters)
{
	using namespace GloamPowersTestLocal;
	FGloamHeroSave Hero;
	for (int32 i = 0; i < NumPowers; ++i)
	{
		const EPower Power = static_cast<EPower>(i);
		TestEqual(TEXT("a new hero is a stranger"), GloamStanding::Get(Hero, Power), 0);
		TestTrue(TEXT("a name leads back"), GloamStanding::FromId(GloamStanding::Id(Power)) == Power);
		TestTrue(TEXT("a side leads back"), GloamStanding::Of(GloamStanding::SideOf(Power)) == Power);
	}
	TestTrue(TEXT("a name nobody knows"), GloamStanding::FromId(TEXT("Gardeners")) == EPower::Count);
	Hero.FloorVisits = 7;
	TestEqual(TEXT("ten"), GloamStanding::Change(Hero, EPower::Choir, 10), 10);
	TestEqual(TEXT("no more than fifteen on one floor"), GloamStanding::Change(Hero, EPower::Choir, 10), 5);
	TestEqual(TEXT("then nothing"), GloamStanding::Change(Hero, EPower::Choir, 10), 0);
	TestEqual(TEXT("another power has a floor of its own"), GloamStanding::Change(Hero, EPower::Office, -7), -7);
	Hero.FloorVisits = 8;
	TestEqual(TEXT("the next floor"), GloamStanding::Change(Hero, EPower::Choir, 10), 10);
	TestEqual(TEXT("in all"), GloamStanding::Get(Hero, EPower::Choir), 25);
	TestTrue(TEXT("known"), GloamStanding::Mood(Hero, EPower::Choir) == EMood::Known);
	TestTrue(TEXT("the best"), GloamStanding::Best(Hero) == EPower::Choir);
	TestTrue(TEXT("nobody dislikes him"), GloamStanding::Worst(Hero) == EPower::Count);
	Hero.Powers.Standing.Add(GloamStanding::Id(EPower::Hands), -30);
	TestTrue(TEXT("one dislikes him"), GloamStanding::Worst(Hero) == EPower::Hands);
	TestEqual(TEXT("and asks double"), GloamStanding::PriceShare(Hero, EPower::Hands), 2);
	TestEqual(TEXT("others do not"), GloamStanding::PriceShare(Hero, EPower::Choir), 1);

	// A save that somebody has written into, or that is from later.
	Hero.Powers.Standing.Add(TEXT("Gardeners"), 40);
	Hero.Powers.Standing.Add(GloamStanding::Id(EPower::Office), -5000);
	Hero.Powers.Hunt.Power = TEXT("Gardeners");
	Hero.Powers.Hunt.Floor = 10;
	Hero.Powers.Ways.Add(TEXT("Close"), -4);
	Hero.Powers.Pieces = { TEXT("A"), FName(), TEXT("A") };
	GloamStanding::Repair(Hero.Powers);
	TestEqual(TEXT("a name of later is kept"), Hero.Powers.Standing.FindRef(TEXT("Gardeners")), 40);
	TestEqual(TEXT("held within a hundred"), GloamStanding::Get(Hero, EPower::Office), -100);
	TestTrue(TEXT("no hunt on a boss floor"), Hero.Powers.Hunt.Power.IsNone());
	TestEqual(TEXT("no piece twice"), Hero.Powers.Pieces.Num(), 1);

	FGloamHeroSave Second;
	TestTrue(TEXT("the first one has the road"), GloamStanding::TakeRoad(Second, TEXT("Hunter"), 3));
	TestTrue(TEXT("and keeps it"), GloamStanding::TakeRoad(Second, TEXT("Hunter"), 3));
	TestFalse(TEXT("nobody else"), GloamStanding::TakeRoad(Second, TEXT("Follower"), 3));
	TestTrue(TEXT("until the next descent"), GloamStanding::TakeRoad(Second, TEXT("Follower"), 4));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPowersWaysTest, "Gloamdelve.Powers.Ways",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPowersWaysTest::RunTest(const FString& Parameters)
{
	using namespace GloamPowersTestLocal;
	int32 Counts[static_cast<int32>(EWay::Count)] = {};
	for (int32 i = 1; i < GloamCount<EGloamSpell>(); ++i) { ++Counts[static_cast<int32>(GloamStanding::WayOf(static_cast<EGloamSpell>(i)))]; }
	for (int32 i = 0; i < static_cast<int32>(EWay::Count); ++i)
	{
		AddInfo(FString::Printf(TEXT("way %d: %d skills"), i, Counts[i]));
		TestTrue(TEXT("some skill is of each way"), Counts[i] > 0);
	}
	FGloamHeroSave Hero;
	for (int32 i = 0; i < 500; ++i) { GloamStanding::CountWay(Hero, EGloamSpell::BellSlam, 5); }
	TestTrue(TEXT("holds most"), GloamStanding::MostUsed(Hero) == EWay::Holding);
	int32 Sum = 0;
	for (const TPair<FName, int32>& Each : Hero.Powers.Ways) { Sum += Each.Value; }
	TestTrue(TEXT("the number does not grow without end"), Sum <= 400 && Sum > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPowersDutiesTest, "Gloamdelve.Powers.Commissions",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPowersDutiesTest::RunTest(const FString& Parameters)
{
	using namespace GloamDutyRules;
	for (int32 i = 0; i < NumPieces; ++i)
	{
		const FName Id = GloamCommissions::PieceId(i);
		const FGloamItemBase* Base = GloamRules::FindBase(Id);
		TestNotNull(Id.ToString(), Base);
		TestEqual(Id.ToString() + TEXT(" is found again"), GloamCommissions::PieceFrom(Id), i);
		TestFalse(Id.ToString() + TEXT(" is found nowhere else"), GloamRules::ItemBases().ContainsByPredicate([Id](const FGloamItemBase& One) { return One.Id == Id; }));
		const FGloamItemBase* Like = GloamRules::FindBase(GloamCommissions::LooksLike(Id));
		TestTrue(Id.ToString() + TEXT(" looks like a thing of its place"), Base && Like && Like != Base && Like->Slot == Base->Slot);
		const FGloamItem Made = GloamCommissions::MakePiece(Id, 20, 77u, EGloamHeroClass::Wizard);
		const FGloamItem Again = GloamCommissions::MakePiece(Id, 20, 77u, EGloamHeroClass::Wizard);
		TestTrue(Id.ToString() + TEXT(" can be made"), Made.IsValid() && Made.Affixes.Num() > 0);
		TestEqual(Id.ToString() + TEXT(" the same each time"), Made.Affixes.Num(), Again.Affixes.Num());
	}

	// What is dealt goes through the save unchanged, and says something in every language key.
	FGloamHeroSave Hero;
	int32 Longest = 0;
	for (uint32 Seed = 1; Seed <= 300; ++Seed)
	{
		FDuty Hand[NumOffers];
		Deal(Seed * 2654435761u, 6 + static_cast<int32>(Seed % 3u) + 5 * static_cast<int32>(Seed % 9u), static_cast<GloamPowerRules::EPower>(Seed % 3u), GloamCommissions::Banned(Hero), 0u, Hand);
		for (const FDuty& One : Hand)
		{
			const FGloamDutySave Saved = GloamCommissions::ToSave(One);
			FDuty Back;
			TestTrue(TEXT("read again"), GloamCommissions::FromSave(Saved, Back));
			TestTrue(TEXT("nothing is lost"), Back.Giver == One.Giver && Back.Against == One.Against && Back.Deed == One.Deed && Back.Twist == One.Twist && Back.Need == One.Need && Back.Until == One.Until && Back.Piece == One.Piece && Back.bLie == One.bLie);
			TestFalse(TEXT("a line for the task"), GloamCommissions::TaskLine(Saved).IsEmpty());
			TArray<FString> Words;
			const FText Letter = GloamCommissions::Letter(Saved, 0);
			Letter.ToString().ParseIntoArrayWS(Words);
			Longest = FMath::Max(Longest, Words.Num());
			TestEqual(TEXT("a lie is heard by whoever listens"), !GloamCommissions::Letter(Saved, HearsLies).EqualTo(Letter), One.bLie);
		}
	}
	AddInfo(FString::Printf(TEXT("longest letter: %d words"), Longest));
	TestTrue(TEXT("a letter has at most sixty words"), Longest <= 60);
	return true;
}

#endif
