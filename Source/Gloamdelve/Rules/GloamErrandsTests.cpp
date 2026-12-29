// Automation tests of the errands of the five: all 25, both ways, on a hero in memory. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Errands; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamPaths.h"
#include "UObject/Package.h"

namespace GloamErrandsTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 Deep = 30;

	FGloamHeroSave NewSave(int32 Deepest = Deep)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid::NewGuid();
		Data.HeroName = TEXT("Test");
		Data.HeroClass = EGloamHeroClass::Wizard;
		Data.Level = 20;
		Data.HeroSeed = 5;
		Data.DeepestFloor = Deepest;
		Data.MooringVisits = 1;
		Data.Filings = 1000;
		Data.Pack.SetNum(GloamConst::PackSize);
		return Data;
	}

	// The errands before this one have ended, so that it is the one that is asked now.
	FGloamHeroSave ReadyFor(const GloamErrands::FErrand& Row)
	{
		FGloamHeroSave Data = NewSave();
		for (int32 Number = 1; Number < Row.Number; ++Number)
		{
			FGloamErrandState& State = Data.Errands.FindOrAdd(GloamErrands::IdOf(Row.Who, Number));
			State.Stage = GloamErrands::Ended;
			State.Choice = 1;
		}
		return Data;
	}

	EGloamSpell AnySkill() { return GloamPaths::Skills().Num() > 0 ? GloamPaths::Skills()[0] : EGloamSpell::None; }

	// Does what the errand asks for, the way the game counts it.
	void DoTheTask(FGloamHeroSave& Data, const GloamErrands::FErrand& Row)
	{
		if (Row.bBring)
		{
			GloamErrands::GiveWhatIsAsked(Data, Row.Id);
			GloamErrands::Look(Data);
		}
		else if (Row.Id == FName(TEXT("Pell3")))
		{
			for (int32 Path = 1; Path <= 2; ++Path) { for (int32 Kill = 0; Kill < Row.Need; ++Kill) { GloamErrands::CountPathKill(Data, AnySkill(), Path); } }
		}
		else if (Row.Id == FName(TEXT("Marrow5"))) { GloamErrands::AtHome(Data); }
		else { for (int32 Turn = 0; Turn < Row.Need; ++Turn) { GloamErrands::Count(Data, Row.Id); } }
	}

	GloamErrands::FEnd WithFor(const FGloamHeroSave& Data, FName Id, int32 Way)
	{
		GloamErrands::FEnd With;
		switch (GloamErrands::Wants(Id, Way))
		{
		case GloamErrands::EWants::LensThree:
		case GloamErrands::EWants::LensFive: With.Lens = static_cast<EGloamLens>(1); break;
		case GloamErrands::EWants::ItemFive: With.PackIndex = GloamErrands::StepFiveItems(Data).Num() > 0 ? GloamErrands::StepFiveItems(Data)[0] : INDEX_NONE; break;
		case GloamErrands::EWants::SetName:
			for (const FGloamSetInfo& Set : GloamRules::Sets())
			{
				if (Set.ClassMask & (1ull << static_cast<uint32>(Data.HeroClass))) { With.Set = Set.Id; break; }
			}
			break;
		default: break;
		}
		return With;
	}

	FGloamItem Thing(int32 From, EGloamRarity Rarity = EGloamRarity::Gilded)
	{
		FRandomStream Rng(From);
		return GloamRules::RollItem(Rng, 12, Rarity, EGloamSlot::None, EGloamHeroClass::Wizard);
	}

	int32 LensesOf(const FGloamHeroSave& Data, int32 Quality)
	{
		int32 Count = 0;
		for (const FGloamLens& Lens : Data.Lenses) { Count += Lens.IsValid() && Lens.Quality == Quality ? 1 : 0; }
		return Count;
	}

	int32 ItemsOf(const FGloamHeroSave& Data, TFunctionRef<bool(const FGloamItem&)> Which)
	{
		int32 Count = 0;
		for (const FGloamItem& Item : Data.Pack) { Count += Item.IsValid() && Which(Item) ? 1 : 0; }
		return Count;
	}

	// Whether an end does what it says. Asks the functions that the shop, the bench, the chart, the foes and the sheet ask.
	bool Works(const FGloamHeroSave& Data, const FString& Id, int32 Way)
	{
		using namespace GloamErrands;
		const bool bFirst = Way == 1;
		if (Id == TEXT("Orla1")) { return bFirst ? ShowsSecrets(Data, 26) && !ShowsSecrets(Data, 27) : ShowsHatch(Data, 28) && !ShowsHatch(Data, 29); }
		if (Id == TEXT("Orla2")) { return bFirst ? CrossingKeeps(Data) == 0.5f : CrossesAt(Data, 2); }
		if (Id == TEXT("Orla3")) { return bFirst ? RoadLuck(Data, EGloamRoad::Gilded) > 0.f && RoadLuck(Data, EGloamRoad::Hunting) == 0.f : OmenRests(Data, EGloamRoad::Gilded, 26); }
		if (Id == TEXT("Orla4")) { return bFirst ? LightsFirstRoom(Data) : FreshXp(Data, true) > 1.f && FreshXp(Data, false) == 1.f; }
		if (Id == TEXT("Orla5")) { return bFirst ? SeesNextRoads(Data) : MayRedraw(Data); }
		if (Id == TEXT("Bram1")) { return bFirst ? RaiseCost(Data, Thing(3), Deep) < GloamRules::RaiseCost(Thing(3), Deep) : RerollCost(Data, Thing(3)) < GloamRules::RerollCost(Thing(3)); }
		if (Id == TEXT("Bram2")) { return bFirst ? OneMoreLine(Data) == 0.25f : SalvageWorth(Data, Thing(4)) > GloamRules::SalvageValue(Thing(4)); }
		if (Id == TEXT("Bram3")) { return bFirst ? DoorShieldWaits(Data) && DoorShield(Data).IsValid() : SellsProofCoat(Data) && ProofCoat(Data, EGloamSlot::Chest).IsValid() && ProofCoatPrice(Data, EGloamSlot::Chest) > 0; }
		if (Id == TEXT("Bram4")) { return bFirst ? OfferPrice(Data, 100, true) == 95 && OfferPrice(Data, 100, false) == 100 : PartsLess(Data) == 1; }
		if (Id == TEXT("Bram5"))
		{
			return bFirst ? ItemsOf(Data, [&Data](const FGloamItem& Item) { return IsSigned(Data, Item) && Item.bLocked; }) == 1
				: ItemsOf(Data, [](const FGloamItem& Item) { return Item.Step == 4 && Item.Rarity == EGloamRarity::Gilded; }) == 1;
		}
		if (Id == TEXT("Pell1")) { return bFirst ? JoinSkips(Data) > 0.f : GrindPrice(Data, EGloamLens::Ember, 1) < GloamRules::GrindPrice(1); }
		if (Id == TEXT("Pell2")) { return bFirst ? LensesOf(Data, 3) == 1 : HeronWait(Data) == 0.5f; }
		if (Id == TEXT("Pell3")) { return bFirst ? PathsAnywhere(Data) : MoreRank(Data, AnySkill()) == 1; }
		if (Id == TEXT("Pell4")) { return bFirst ? GrindsTwo(Data) && SecondLens(Data, EGloamLens::Ember) != EGloamLens::Ember : FireHealth(Data) > 0.f; }
		if (Id == TEXT("Pell5")) { return bFirst ? LensesOf(Data, 5) == 1 && LensesOf(Data, 4) == 0 : TrayRoom(Data) == BigTray; }
		if (Id == TEXT("Marrow1")) { return bFirst ? MoreOffers(Data) == 2 : OfferPrice(Data, 100, true) == 0; }
		if (Id == TEXT("Marrow2"))
		{
			if (bFirst) { return SellWorth(Data, Thing(6)) == 2 * GloamRules::SalvageValue(Thing(6)) && BuysItems(Data); }
			int32 Better = 0;
			for (int32 From = 0; From < 200; ++From)
			{
				FGloamItem Item = Thing(From, EGloamRarity::Etched);
				if (Betters(Data, Item)) { Better += Item.Rarity == EGloamRarity::Gilded ? 1 : 1000; }
			}
			return Better >= 10 && Better <= 60;       // 15 of 100
		}
		if (Id == TEXT("Marrow3")) { return bFirst ? CoatOn(Data) && WearsCoat(Data) : Data.Filings == 1600 && OfferIsFree(Data, true); }
		if (Id == TEXT("Marrow4")) { return bFirst ? PartOffers(Data).Num() == 3 : PieceWaits(Data) && PieceOffer(Data).IsValid() && PieceOffer(Data).Rarity == EGloamRarity::Matched; }
		if (Id == TEXT("Marrow5")) { return bFirst ? ItemsOf(Data, [](const FGloamItem& Item) { return Item.Rarity == EGloamRarity::Gilded; }) == 3 : PackRoom(Data) == BigPack && Data.Pack.Num() == BigPack; }
		if (Id == TEXT("Tobit1")) { return bFirst ? DiveAhead(Data) == 2 : StashRoom(Data) == BigStash; }
		if (Id == TEXT("Tobit2")) { return bFirst ? BossStagger(Data) > 1.f : BellBrings(Data) == 0.3f; }
		if (Id == TEXT("Tobit3")) { return bFirst ? FriendUpSeconds(Data, 40.f) == 20.f : MoreBreath(Data) == 15.f; }
		if (Id == TEXT("Tobit4")) { return bFirst ? BareRing(Data) > 0.f : TonicScale(Data) > 1.f; }
		if (Id == TEXT("Tobit5")) { return bFirst ? TobitWaits(Data, 30) && !TobitWaits(Data, 29) : MoreTonics(Data) == 1; }
		return false;
	}

	UGloamHero* Live(const FGloamHeroSave& Data)
	{
		UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
		Hero->LoadFrom(Data);
		return Hero;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamErrandsTableTest, "Gloamdelve.Errands.Table", GloamErrandsTestsLocal::Flags)
bool FGloamErrandsTableTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("five errands for each of five"), GloamErrands::All().Num(), 25);
	TSet<FName> Ids;
	for (const GloamErrands::FErrand& Row : GloamErrands::All())
	{
		const FString Name = Row.Id.ToString();
		Ids.Add(Row.Id);
		TestTrue(Name + TEXT(" has its place"), GloamErrands::IdOf(Row.Who, Row.Number) == Row.Id);
		TestTrue(Name + TEXT(" asks for something"), Row.Need > 0);
		const FText* const All[] = { &Row.Name, &Row.Story, &Row.Task, &Row.Back, &Row.Pick[0], &Row.Pick[1], &Row.Gives[0], &Row.Gives[1],
			&Row.Thanks[0], &Row.Thanks[1], &Row.After[0], &Row.After[1] };
		for (const FText* One : All) { TestFalse(Name + TEXT(" has all its words"), One->IsEmpty()); }
		// About ninety letters stand in a line of the page: never more than five lines.
		TestTrue(Name + TEXT(" is short"), Row.Story.ToString().Len() <= 420 && Row.Back.ToString().Len() <= 420);
		TestFalse(Name + TEXT(": the two ends differ"), Row.Gives[0].EqualTo(Row.Gives[1]));
	}
	TestEqual(TEXT("no id twice"), Ids.Num(), 25);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamErrandsBothWaysTest, "Gloamdelve.Errands.AllBothWays", GloamErrandsTestsLocal::Flags)
bool FGloamErrandsBothWaysTest::RunTest(const FString& Parameters)
{
	using namespace GloamErrandsTestsLocal;
	for (const GloamErrands::FErrand& Row : GloamErrands::All())
	{
		for (int32 Way = 1; Way <= 2; ++Way)
		{
			const FString Name = FString::Printf(TEXT("%s, way %d"), *Row.Id.ToString(), Way);
			FGloamHeroSave Data = ReadyFor(Row);
			TestTrue(Name + TEXT(": it is asked now"), GloamErrands::NowOf(Data, Row.Who) == Row.Id);
			TestTrue(Name + TEXT(": it is taken"), GloamErrands::Take(Data, Row.Id));
			TestFalse(Name + TEXT(": it cannot end before it is done"), GloamErrands::End(Data, Row.Id, Way, WithFor(Data, Row.Id, Way)));
			DoTheTask(Data, Row);
			TestEqual(Name + TEXT(": it is done"), GloamErrands::StageOf(Data, Row.Id), static_cast<int32>(GloamErrands::Done));
			TestFalse(Name + TEXT(": nothing is changed yet"), Works(Data, Row.Id.ToString(), Way));
			TestTrue(Name + TEXT(": it ends"), GloamErrands::End(Data, Row.Id, Way, WithFor(Data, Row.Id, Way)));
			TestEqual(Name + TEXT(": the choice is kept"), GloamErrands::Chose(Data, Row.Id), Way);
			TestTrue(Name + TEXT(": it works"), Works(Data, Row.Id.ToString(), Way));
			TestFalse(Name + TEXT(": the other way does not"), Works(Data, Row.Id.ToString(), 3 - Way));
			TestFalse(Name + TEXT(": it ends only once"), GloamErrands::End(Data, Row.Id, 3 - Way, WithFor(Data, Row.Id, 3 - Way)));

			const UGloamHero* Hero = Live(Data);
			TestEqual(Name + TEXT(": loading keeps the choice"), GloamErrands::Chose(Hero->Data(), Row.Id), Way);
			TestTrue(Name + TEXT(": and it still works"), Works(Hero->Data(), Row.Id.ToString(), Way));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamErrandsOrderTest, "Gloamdelve.Errands.Order", GloamErrandsTestsLocal::Flags)
bool FGloamErrandsOrderTest::RunTest(const FString& Parameters)
{
	using namespace GloamErrandsTestsLocal;
	FGloamHeroSave Data = NewSave(GloamErrands::FirstFloor - 1);
	TestTrue(TEXT("nobody asks a newcomer"), GloamErrands::NowOf(Data, EGloamFolk::Orla).IsNone());
	TestFalse(TEXT("and it is said when"), GloamErrands::NextWhen(Data, EGloamFolk::Orla).IsEmpty());
	Data.DeepestFloor = GloamErrands::FirstFloor;
	TestTrue(TEXT("the first one"), GloamErrands::NowOf(Data, EGloamFolk::Orla) == FName(TEXT("Orla1")));
	TestFalse(TEXT("not the second one"), GloamErrands::Take(Data, TEXT("Orla2")));

	// Three at most, put back without a loss.
	TestTrue(TEXT("one"), GloamErrands::Take(Data, TEXT("Orla1")));
	TestTrue(TEXT("two"), GloamErrands::Take(Data, TEXT("Pell1")));
	TestTrue(TEXT("three"), GloamErrands::Take(Data, TEXT("Marrow1")));
	TestFalse(TEXT("not four"), GloamErrands::Take(Data, TEXT("Tobit1")));
	TestTrue(TEXT("twelve reactions"), GloamErrands::Count(Data, TEXT("Pell1"), 12));
	TestTrue(TEXT("back it goes"), GloamErrands::PutBack(Data, TEXT("Pell1")));
	TestFalse(TEXT("nothing is counted meanwhile"), GloamErrands::Count(Data, TEXT("Pell1"), 5));
	TestTrue(TEXT("now there is room"), GloamErrands::Take(Data, TEXT("Tobit1")));
	TestTrue(TEXT("back again"), GloamErrands::PutBack(Data, TEXT("Tobit1")));
	TestTrue(TEXT("taken again"), GloamErrands::Take(Data, TEXT("Pell1")));
	TestEqual(TEXT("the twelve are still there"), GloamErrands::HaveOf(Data, TEXT("Pell1")), 12);

	// The next one: three floors deeper, or a boss.
	GloamErrands::Count(Data, TEXT("Orla1"), 100);
	TestTrue(TEXT("the first ends"), GloamErrands::End(Data, TEXT("Orla1"), 1));
	TestTrue(TEXT("a pause"), GloamErrands::NowOf(Data, EGloamFolk::Orla).IsNone());
	FGloamHeroSave Deeper = Data;
	Deeper.DeepestFloor += GloamErrands::FloorsBetween;
	TestTrue(TEXT("three floors further"), GloamErrands::NowOf(Deeper, EGloamFolk::Orla) == FName(TEXT("Orla2")));
	TestTrue(TEXT("a boss"), GloamErrands::BossWon(Data));
	TestTrue(TEXT("does it too"), GloamErrands::NowOf(Data, EGloamFolk::Orla) == FName(TEXT("Orla2")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamErrandsRepairTest, "Gloamdelve.Errands.Repair", GloamErrandsTestsLocal::Flags)
bool FGloamErrandsRepairTest::RunTest(const FString& Parameters)
{
	using namespace GloamErrandsTestsLocal;
	FGloamHeroSave Old = NewSave();
	GloamErrands::Repair(Old);
	TestEqual(TEXT("a hero of an older version has none"), Old.Errands.Num(), 0);

	FGloamHeroSave Data = NewSave();
	const auto Put = [&Data](const TCHAR* Id, int32 Stage, int32 Choice, int32 Have, int32 Since)
	{
		FGloamErrandState& State = Data.Errands.FindOrAdd(FName(Id));
		State.Stage = Stage;
		State.Choice = Choice;
		State.Have = Have;
		State.SinceFloor = Since;
	};
	Put(TEXT("Orla1"), 99, 7, -5, MAX_int32);
	Put(TEXT("Bram1"), 3, 0, MIN_int32, -9);            // ended, but nothing was chosen
	Put(TEXT("Bram2"), 3, 1, 0, 0);                     // further than the one before it
	Put(TEXT("Pell1"), -4, 2, MAX_int32, 3);
	Put(TEXT("Marrow1"), 1, 0, 0, 3);
	Put(TEXT("Tobit1"), 1, 0, 0, 3);
	Put(TEXT("Nobody9"), 3, 1, 1, 1);
	Put(TEXT("Pell3.Skill.Nonsense"), 3, 0, 1, 0);
	Put(TEXT("Marrow4.Set.Nonsense"), 3, 0, 0, 0);
	GloamErrands::Repair(Data);
	TestFalse(TEXT("nobody's errand is gone"), Data.Errands.Contains(TEXT("Nobody9")));
	TestFalse(TEXT("nor is the skill that is none"), Data.Errands.Contains(TEXT("Pell3.Skill.Nonsense")));
	TestFalse(TEXT("nor the set"), Data.Errands.Contains(TEXT("Marrow4.Set.Nonsense")));
	TestTrue(TEXT("at most three are carried"), GloamErrands::CountCarried(Data) <= GloamErrands::MostCarried);
	TestEqual(TEXT("it is chosen again"), GloamErrands::StageOf(Data, TEXT("Bram1")), static_cast<int32>(GloamErrands::Done));
	TestEqual(TEXT("and the one after it waits"), GloamErrands::StageOf(Data, TEXT("Bram2")), static_cast<int32>(GloamErrands::Open));
	for (const TPair<FName, FGloamErrandState>& Each : Data.Errands)
	{
		TestTrue(TEXT("a stage that is one"), Each.Value.Stage >= 0 && Each.Value.Stage <= 3);
		TestTrue(TEXT("a choice that is one"), Each.Value.Choice >= 0 && Each.Value.Choice <= 2);
		TestTrue(TEXT("a floor the hero has seen"), Each.Value.SinceFloor >= 0 && Each.Value.SinceFloor <= Data.DeepestFloor);
	}

	FGloamHeroSave Again = Data;
	GloamErrands::Repair(Again);
	TestEqual(TEXT("a second time changes nothing"), Again.Errands.Num(), Data.Errands.Num());
	for (const TPair<FName, FGloamErrandState>& Each : Data.Errands)
	{
		const FGloamErrandState* Same = Again.Errands.Find(Each.Key);
		TestTrue(TEXT("nor in one of them"), Same && Same->Stage == Each.Value.Stage && Same->Choice == Each.Value.Choice && Same->Have == Each.Value.Have && Same->SinceFloor == Each.Value.SinceFloor);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamErrandsGoodsTest, "Gloamdelve.Errands.Goods", GloamErrandsTestsLocal::Flags)
bool FGloamErrandsGoodsTest::RunTest(const FString& Parameters)
{
	using namespace GloamErrandsTestsLocal;
	const auto EndedWith = [](const TCHAR* Id, int32 Way)
	{
		FGloamHeroSave Data = NewSave();
		Data.Filings = 100000000;
		FGloamErrandState& State = Data.Errands.FindOrAdd(FName(Id));
		State.Stage = GloamErrands::Ended;
		State.Choice = Way;
		return Data;
	};

	// Things that nobody finds by chance are known all the same, and are never lost on loading.
	for (const TCHAR* Base : { TEXT("BailiffsDoor"), TEXT("ShutterHelm"), TEXT("ShutterCoat"), TEXT("ShutterGloves"), TEXT("ShutterBoots") })
	{
		const FName Id(Base);
		TestNotNull(FString(Base) + TEXT(" is known"), GloamRules::FindBase(Id));
		TestNotNull(FString(Base) + TEXT(" looks like something"), GloamRules::FindBase(GloamErrands::LooksLike(Id)));
		TestFalse(FString(Base) + TEXT(" looks like another thing"), GloamErrands::LooksLike(Id) == Id);
	}

	FGloamHeroSave Coat = EndedWith(TEXT("Bram3"), 2);
	const FGloamItem Offered = GloamErrands::ProofCoat(Coat, EGloamSlot::Chest);
	TestTrue(TEXT("the same coat each time one looks"), Offered.Id == GloamErrands::ProofCoat(Coat, EGloamSlot::Chest).Id);
	TestTrue(TEXT("the coat is bought"), GloamErrands::BuyProofCoat(Coat, EGloamSlot::Chest));
	TestEqual(TEXT("without it a shot hurts as before"), GloamErrands::ShotScale(Coat), 1.f);
	Coat.Worn.Add(EGloamSlot::Chest, Coat.Pack[0]);
	Coat.Pack[0].Clear();
	TestEqual(TEXT("with it a tenth less"), GloamErrands::ShotScale(Live(Coat)->Data()), 0.9f);

	FGloamHeroSave Parts = EndedWith(TEXT("Marrow4"), 1);
	TestTrue(TEXT("the second sack"), GloamErrands::BuyParts(Parts, 1));
	TestFalse(TEXT("only once"), GloamErrands::BuyParts(Parts, 1));
	TestTrue(TEXT("the first is still there"), GloamErrands::BuyParts(Parts, 0));
	++Parts.BossesFelled;
	TestTrue(TEXT("new ones after a boss"), GloamErrands::BuyParts(Parts, 1));

	FGloamHeroSave Set = EndedWith(TEXT("Marrow4"), 2);
	TestTrue(TEXT("a set is named"), GloamErrands::OrderSet(Set, WithFor(Set, TEXT("Marrow4"), 2).Set));
	TestTrue(TEXT("a piece"), GloamErrands::BuyPiece(Set));
	TestFalse(TEXT("one a stretch"), GloamErrands::BuyPiece(Set));
	const FName FirstPiece = Set.Pack[0].Base;
	++Set.BossesFelled;
	TestTrue(TEXT("another after a boss"), GloamErrands::PieceWaits(Set) && !(GloamErrands::PieceOffer(Set).Base == FirstPiece));

	FGloamHeroSave Free = EndedWith(TEXT("Marrow1"), 2);
	TestTrue(TEXT("one is free"), GloamErrands::NoteBought(Free, true));
	TestEqual(TEXT("the next is not"), GloamErrands::OfferPrice(Free, 80, true), 80);
	++Free.BossesFelled;
	TestEqual(TEXT("after a boss it is again"), GloamErrands::OfferPrice(Free, 80, true), 0);

	FGloamHeroSave Seller = EndedWith(TEXT("Marrow2"), 1);
	Seller.Filings = 0;
	Seller.Pack[0] = Thing(8);
	Seller.Pack[1] = Thing(9);
	Seller.Pack[1].bLocked = true;
	TestTrue(TEXT("sold"), GloamErrands::Sell(Seller, 0));
	TestEqual(TEXT("for twice the salvage"), Seller.Filings, 2 * GloamRules::SalvageValue(Thing(8)));
	TestFalse(TEXT("what is locked stays"), GloamErrands::Sell(Seller, 1));

	// The larger satchel is still the larger one after loading, with what lies in its last place.
	const auto EndBefore = [](FGloamHeroSave& Data, EGloamFolk Who)
	{
		for (int32 Number = 1; Number < GloamErrands::PerPerson; ++Number)
		{
			FGloamErrandState& State = Data.Errands.FindOrAdd(GloamErrands::IdOf(Who, Number));
			State.Stage = GloamErrands::Ended;
			State.Choice = 1;
		}
	};
	FGloamHeroSave Big = EndedWith(TEXT("Marrow5"), 2);
	EndBefore(Big, EGloamFolk::Marrow);
	Big.Pack.SetNum(GloamErrands::BigPack);
	Big.Pack.Last() = Thing(10);
	const UGloamHero* Loaded = Live(Big);
	TestEqual(TEXT("48 places"), Loaded->Data().Pack.Num(), GloamErrands::BigPack);
	TestTrue(TEXT("nothing is lost"), Loaded->Data().Pack.Last().IsValid());

	// So is the larger tray.
	FGloamHeroSave Tray = EndedWith(TEXT("Pell5"), 2);
	EndBefore(Tray, EGloamFolk::Pell);
	FGloamLens Lens;
	Lens.Kind = EGloamLens::Ember;
	Lens.Quality = 1;
	Tray.Lenses.Init(Lens, GloamErrands::BigTray);
	TestEqual(TEXT("90 lenses"), Live(Tray)->Data().Lenses.Num(), GloamErrands::BigTray);
	return true;
}

#endif
