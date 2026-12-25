// Automation tests of the chart: which roads lie on it, what is saved of them, and that no road is worth much more than another.
// They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Chart; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamFieldBook.h"
#include "World/GloamLayout.h"
#include "World/GloamOmens.h"
#include "World/GloamRoads.h"

namespace GloamChartTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	using ERoad = EGloamRoad;

	FGloamHeroSave NewSave(int32 Seed)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid::NewGuid();
		Data.HeroName = TEXT("Test");
		Data.HeroClass = EGloamHeroClass::Wizard;
		Data.Level = 20;
		Data.HeroSeed = Seed;
		return Data;
	}

	void StandOn(FGloamHeroSave& Data, int32 Floor)
	{
		Data.CurrentFloor = Floor;
		Data.DeepestFloor = FMath::Max(Data.DeepestFloor, Floor);
		GloamChart::Settle(Data, Floor);
	}

	// Lays a road under the hero, whatever the dice offer, and walks the floors of its stretch as far as Steps.
	void WalkOn(FGloamHeroSave& Data, int32 Stretch, ERoad Road, int32 Steps = GloamChart::Floors)
	{
		GloamChart::Roll(Data, Stretch, 4);
		Data.Chart.Offers.AddUnique(Road);
		GloamChart::Take(Data, Road);
		for (int32 Step = 1; Step <= Steps; ++Step) { StandOn(Data, (Stretch - 1) * GloamChart::Floors + Step); }
	}

	GloamChart::FReward Fell(FGloamHeroSave& Data)
	{
		return GloamChart::BossFelled(Data, Data.CurrentFloor, GloamOmens::BossOf(Data.CurrentFloor, Data.HeroSeed), 3);
	}

	bool SameItem(const FGloamItem& A, const FGloamItem& B)
	{
		bool bSame = A.Base == B.Base && A.Rarity == B.Rarity && A.ItemLevel == B.ItemLevel && A.Name == B.Name && A.Affixes.Num() == B.Affixes.Num();
		for (int32 Index = 0; Index < A.Affixes.Num() && bSame; ++Index) { bSame = A.Affixes[Index].Stat == B.Affixes[Index].Stat && FMath::IsNearlyEqual(A.Affixes[Index].Value, B.Affixes[Index].Value); }
		return bSame;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChartOffersTest, "Gloamdelve.Chart.Offers", GloamChartTestsLocal::Flags)
bool FGloamChartOffersTest::RunTest(const FString& Parameters)
{
	using namespace GloamChartTestsLocal;
	int32 NotThree = 0;
	int32 Twice = 0;
	int32 NoStill = 0;
	int32 SameThree = 0;
	int32 NoDrowned = 0;
	int32 Early = 0;
	int32 Changed = 0;
	for (int32 Seed = 1; Seed <= 1000; ++Seed)
	{
		FGloamHeroSave Data = NewSave(Seed * 7919);
		TSet<ERoad> Before;
		for (int32 Stretch = 1; Stretch <= 13; ++Stretch)
		{
			GloamChart::Roll(Data, Stretch, 3);
			const TArray<ERoad> Offers = Data.Chart.Offers;
			TSet<ERoad> Now(Offers);
			Twice += Now.Num() != Offers.Num() || Now.Contains(ERoad::None) ? 1 : 0;
			const bool bDrowned = Now.Remove(ERoad::Drowned) > 0;
			NotThree += Now.Num() != 3 ? 1 : 0;
			NoStill += Stretch <= GloamChart::StillUntil && !Now.Contains(ERoad::Still) ? 1 : 0;
			SameThree += Stretch > 1 && Now.Includes(Before) ? 1 : 0;
			NoDrowned += Stretch >= GloamChart::DrownedFrom && !bDrowned ? 1 : 0;
			Early += Stretch < GloamChart::DrownedFrom && bDrowned ? 1 : 0;
			// Loading again: the same hero without the sheet on the table gets the same sheet.
			FGloamHeroSave Again = NewSave(Data.HeroSeed);
			GloamChart::Roll(Again, Stretch, 3);
			Changed += Again.Chart.Offers != Offers ? 1 : 0;
			GloamChart::Roll(Data, Stretch, 3);
			Changed += Data.Chart.Offers != Offers ? 1 : 0;
			Before = Now;
		}
	}
	TestEqual(TEXT("three different roads besides the drowned one"), NotThree, 0);
	TestEqual(TEXT("no road lies there twice"), Twice, 0);
	TestEqual(TEXT("Still Water is always among them down to floor 15"), NoStill, 0);
	TestEqual(TEXT("never the same three twice running"), SameThree, 0);
	TestEqual(TEXT("the drowned road from floor 51 on"), NoDrowned, 0);
	TestEqual(TEXT("and not before"), Early, 0);
	TestEqual(TEXT("loading again rolls nothing again"), Changed, 0);

	FGloamHeroSave Lit = NewSave(77);
	GloamChart::Roll(Lit, 2, 4);
	TestEqual(TEXT("with the light on the dock's mast all four lie there"), Lit.Chart.Offers.Num(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChartWayTest, "Gloamdelve.Chart.Way", GloamChartTestsLocal::Flags)
bool FGloamChartWayTest::RunTest(const FString& Parameters)
{
	using namespace GloamChartTestsLocal;
	TestEqual(TEXT("floor 1"), GloamChart::StretchOf(1), 1);
	TestEqual(TEXT("floor 5"), GloamChart::StretchOf(5), 1);
	TestEqual(TEXT("floor 6"), GloamChart::StretchOf(6), 2);
	TestEqual(TEXT("floor 0 counts as 1"), GloamChart::StretchOf(0), 1);
	TestEqual(TEXT("floor 10 is a fifth floor"), GloamChart::StepOf(10), 5);

	// A choice, a crossing on the third floor, no second crossing, and nothing at the end.
	FGloamHeroSave Data = NewSave(11);
	Data.CurrentFloor = 5;
	Data.DeepestFloor = 5;
	GloamChart::Roll(Data, 2, 4);
	TestTrue(TEXT("a choice is due on the landing"), GloamChart::NeedsChoice(Data));
	TestTrue(TEXT("no road before the choice"), GloamChart::RoadAt(Data, 6) == ERoad::None);
	TestFalse(TEXT("a road that does not lie there cannot be taken"), GloamChart::Take(Data, ERoad::Drowned));
	TestTrue(TEXT("one that does can"), GloamChart::Take(Data, ERoad::Gilded));
	TestFalse(TEXT("only once"), GloamChart::Take(Data, ERoad::Trader));
	TestFalse(TEXT("nothing is due now"), GloamChart::NeedsChoice(Data));
	StandOn(Data, 6);
	TestFalse(TEXT("no crossing on the first floor"), GloamChart::MayCross(Data, 6));
	StandOn(Data, 7);
	StandOn(Data, 8);
	TestTrue(TEXT("the crossing of the third floor"), GloamChart::MayCross(Data, 8));
	TestFalse(TEXT("not to the road the hero is on"), GloamChart::Cross(Data, ERoad::Gilded));
	TestTrue(TEXT("over to another"), GloamChart::Cross(Data, ERoad::Hunting));
	TestTrue(TEXT("the last floors lie on it"), GloamChart::RoadAt(Data, 9) == ERoad::Hunting);
	TestFalse(TEXT("once is all"), GloamChart::MayCross(Data, 8));
	StandOn(Data, 9);
	StandOn(Data, 10);
	const GloamChart::FReward Crossed = Fell(Data);
	TestFalse(TEXT("the crossing costs what waits at the end"), Crossed.bGiven);
	TestTrue(TEXT("but the road is known"), Crossed.Road == ERoad::Hunting && GloamChart::EndedRoad(Data, 10) == ERoad::Hunting);
	TestEqual(TEXT("the next roads lie there"), Data.Chart.Stretch, 3);

	// Down the hatch without a word.
	StandOn(Data, 11);
	TestTrue(TEXT("Still Water for whoever does not choose"), Data.Chart.Road == ERoad::Still && GloamChart::RoadAt(Data, 13) == ERoad::Still);
	TestTrue(TEXT("the old stretch is not forgotten"), GloamChart::RoadAt(Data, 9) == ERoad::Hunting);

	// Longer than a chart remembers.
	FGloamHeroSave Far = NewSave(12);
	for (int32 Stretch = 1; Stretch <= 60; ++Stretch)
	{
		GloamChart::Roll(Far, Stretch, 3);
		GloamChart::Take(Far, Far.Chart.Offers[0]);
	}
	const ERoad Fifty = GloamChart::RoadAt(Far, 50 * GloamChart::Floors);
	TestEqual(TEXT("forty are kept"), Far.Chart.Walked.Num(), GloamChart::MostWalked);
	TestTrue(TEXT("the fiftieth is one of them"), Fifty != ERoad::None);
	TestTrue(TEXT("the third is not"), GloamChart::RoadAt(Far, 3 * GloamChart::Floors) == ERoad::None);
	GloamChart::Repair(Far);
	TestTrue(TEXT("repair moves nothing"), GloamChart::RoadAt(Far, 50 * GloamChart::Floors) == Fifty);

	// A hero of an older version: no sheet at all, somewhere in the middle of a stretch.
	FGloamHeroSave Old = NewSave(13);
	Old.CurrentFloor = 38;
	Old.DeepestFloor = 44;
	GloamChart::Repair(Old);
	TestTrue(TEXT("an old hero has no road"), GloamChart::RoadAt(Old, 38) == ERoad::None && Old.Chart.Stretch == 0);
	TestTrue(TEXT("and the regions of before"), GloamChart::BiomeAt(Old, 38) == GloamRules::BiomeFor(38, 13));
	TestEqual(TEXT("and pays the usual price"), GloamChart::Priced(Old, 100), 100);
	TestEqual(TEXT("the bell asks for the stretch the hero is in"), GloamChart::StretchToChoose(Old), 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChartRegionsTest, "Gloamdelve.Chart.Regions", GloamChartTestsLocal::Flags)
bool FGloamChartRegionsTest::RunTest(const FString& Parameters)
{
	using namespace GloamChartTestsLocal;
	int32 Upper = 0;
	int32 Missing = 0;
	int32 Alike = 0;
	int32 TwiceRunning = 0;
	int32 Torn = 0;
	for (int32 Seed = 1; Seed <= 500; ++Seed)
	{
		FGloamHeroSave Data = NewSave(Seed * 104729);
		for (int32 Stretch = 1; Stretch <= 14; ++Stretch)
		{
			GloamChart::Roll(Data, Stretch, 3);
			const int32 Last = GloamChart::LastFloorOf(Stretch);
			TSet<EGloamBiome> Met;
			for (const ERoad Road : Data.Chart.Offers)
			{
				const EGloamBiome Here = GloamChart::BiomeOf(Data, Last, Road);
				Met.Add(Here);
				if (Stretch < GloamChart::RegionsFrom) { Upper += Here != GloamRules::BiomeFor(Last, Data.HeroSeed) ? 1 : 0; }
				Torn += GloamChart::BiomeOf(Data, Last - 4, Road) != Here ? 1 : 0;
			}
			if (Stretch >= GloamChart::RegionsFrom) { Alike += Met.Num() != Data.Chart.Offers.Num() ? 1 : 0; }
			if (Stretch == GloamChart::RegionsFrom) { Missing += !Met.Contains(EGloamBiome::Town) || !Met.Contains(EGloamBiome::Maw) ? 1 : 0; }
			GloamChart::Take(Data, Data.Chart.Offers[(Seed + Stretch) % Data.Chart.Offers.Num()]);
			if (Stretch > 1) { TwiceRunning += GloamChart::BiomeAt(Data, Last) == GloamChart::BiomeAt(Data, Last - GloamChart::Floors) ? 1 : 0; }
		}
	}
	TestEqual(TEXT("down to floor 35 the hero's own order"), Upper, 0);
	TestEqual(TEXT("the town and the sleeper lie on the first roads after floor 35"), Missing, 0);
	TestEqual(TEXT("from there on each road has a region of its own"), Alike, 0);
	TestEqual(TEXT("one region for a whole stretch"), Torn, 0);
	TestEqual(TEXT("never the same region twice running"), TwiceRunning, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChartBossesTest, "Gloamdelve.Chart.BossesKnowTheRoad", GloamChartTestsLocal::Flags)
bool FGloamChartBossesTest::RunTest(const FString& Parameters)
{
	using namespace GloamChartTestsLocal;
	int32 Astray = 0;
	int32 Missed = 0;
	int32 Changed = 0;
	int32 OtherOrder = 0;
	for (int32 Seed = 1; Seed <= 100; ++Seed)
	{
		FGloamHeroSave Data = NewSave(Seed * 104729);
		for (int32 Floor = 1; Floor <= 90; ++Floor) { OtherOrder += GloamOmens::BossOf(Data, Floor) != GloamOmens::BossOf(Floor, Data.HeroSeed) ? 1 : 0; }
		TSet<EGloamBiome> Seen;
		for (int32 Stretch = 1; Stretch <= 14; ++Stretch)
		{
			GloamChart::Roll(Data, Stretch, 3);
			const int32 Last = GloamChart::LastFloorOf(Stretch);
			const ERoad Road = Data.Chart.Offers[(Seed + Stretch) % Data.Chart.Offers.Num()];
			const EGloamFoeKind Promised = GloamOmens::BossOf(Data, Last, Road);
			GloamChart::Take(Data, Road);
			const EGloamFoeKind Waits = GloamOmens::BossOf(Data, Last);
			const EGloamBiome Here = GloamChart::BiomeAt(Data, Last);
			Changed += Promised != Waits || GloamChart::BossRegions(Data, Stretch).Last() != Here ? 1 : 0;
			Astray += (Waits == EGloamFoeKind::MayorOfTin && Here != EGloamBiome::Town) || (Waits == EGloamFoeKind::TheDream && Here != EGloamBiome::Maw) ? 1 : 0;
			if (!Seen.Contains(Here)) { Missed += (Here == EGloamBiome::Town && Waits != EGloamFoeKind::MayorOfTin) || (Here == EGloamBiome::Maw && Waits != EGloamFoeKind::TheDream) ? 1 : 0; }
			Seen.Add(Here);
		}
	}
	TestEqual(TEXT("without a road the order of before"), OtherOrder, 0);
	TestEqual(TEXT("whom the chart names waits there"), Changed, 0);
	TestEqual(TEXT("neither of the two leaves its own region"), Astray, 0);
	TestEqual(TEXT("each waits at the first end of its region"), Missed, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChartRewardsTest, "Gloamdelve.Chart.Rewards", GloamChartTestsLocal::Flags)
bool FGloamChartRewardsTest::RunTest(const FString& Parameters)
{
	using namespace GloamChartTestsLocal;
	// Gilded: a prize and a token, once.
	FGloamHeroSave Data = NewSave(21);
	WalkOn(Data, 4, ERoad::Gilded);
	GloamChart::FReward Got = Fell(Data);
	TestTrue(TEXT("Gilded gives"), Got.bGiven && Got.bPrize && GloamChart::PrizeWaits(Data));
	const int32 Again = Fell(Data).bGiven ? 1 : 0;
	TestEqual(TEXT("a second time there is nothing"), Again, 0);
	const FGloamHeroSave Copy = Data;
	int32 Low = 0;
	int32 Moved = 0;
	for (int32 Index = 0; Index < GloamChart::PrizeChoices; ++Index)
	{
		const FGloamItem One = GloamChart::Prize(Data, Index);
		Low += !One.IsValid() || GloamRarityRank(One.Rarity) < GloamRarityRank(EGloamRarity::Gilded) ? 1 : 0;
		Moved += SameItem(One, GloamChart::Prize(Copy, Index)) ? 0 : 1;
	}
	TestEqual(TEXT("three things, Gilded or better"), Low, 0);
	TestEqual(TEXT("the same three after loading"), Moved, 0);
	TestFalse(TEXT("there is no fourth"), GloamChart::Prize(Data, GloamChart::PrizeChoices).IsValid());
	TestTrue(TEXT("one is taken"), GloamChart::PrizeTaken(Data));
	TestFalse(TEXT("and the others are gone"), GloamChart::PrizeWaits(Data) || GloamChart::PrizeTaken(Data));

	// Still Water: only on the first floor of the next stretch, and only once.
	FGloamHeroSave Quiet = NewSave(22);
	WalkOn(Quiet, 1, ERoad::Still);
	Got = Fell(Quiet);
	bool bGauge = false;
	TestTrue(TEXT("Still Water gives rest"), Got.bTonic && Got.bGauge);
	TestTrue(TEXT("on floor 6"), GloamChart::GiftDue(Quiet, 6, bGauge) && bGauge);
	TestFalse(TEXT("not on floor 7"), GloamChart::GiftDue(Quiet, 7, bGauge));
	GloamChart::GiftGiven(Quiet);
	TestFalse(TEXT("and once"), GloamChart::GiftDue(Quiet, 6, bGauge));

	// The Hunting Ground: a lens and the hardest foe.
	FGloamHeroSave Hunter = NewSave(23);
	WalkOn(Hunter, 3, ERoad::Hunting);
	TestTrue(TEXT("a foe is noted"), GloamChart::NoteFoe(Hunter, EGloamFoeKind::RustBoar));
	TestFalse(TEXT("an easier one is not"), GloamChart::NoteFoe(Hunter, EGloamFoeKind::Siltling));
	const int32 Lenses = Hunter.Lenses.Num();
	Got = Fell(Hunter);
	TestTrue(TEXT("a page about it"), Got.Page == EGloamFoeKind::RustBoar);
	TestTrue(TEXT("a lens of quality two or better"), Got.LensQuality >= 2 && Hunter.Lenses.Num() == Lenses + 1 && Hunter.Lenses.Last().Quality >= 2);
	TestTrue(TEXT("the next stretch begins with an empty page"), GloamChart::HardestFoe(Hunter) == EGloamFoeKind::Count);

	// Straight to the landing by the bell: the road was not walked.
	FGloamHeroSave Lazy = NewSave(24);
	WalkOn(Lazy, 5, ERoad::Gilded, 1);
	StandOn(Lazy, 25);
	TestFalse(TEXT("nothing for a road that was not walked"), Fell(Lazy).bGiven);

	// Prizes that nobody fetches wait, up to three; then the oldest becomes filings.
	FGloamHeroSave Rich = NewSave(25);
	for (int32 Stretch = 1; Stretch <= 4; ++Stretch) { WalkOn(Rich, Stretch, ERoad::Gilded); Fell(Rich); }
	TestTrue(TEXT("nothing is lost without a trace"), Rich.Filings > 0);
	TestEqual(TEXT("the second is now the first"), GloamChart::PrizeStretch(Rich), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChartKeepsTest, "Gloamdelve.Chart.Keeps", GloamChartTestsLocal::Flags)
bool FGloamChartKeepsTest::RunTest(const FString& Parameters)
{
	using namespace GloamChartTestsLocal;
	FGloamHeroSave Data = NewSave(31);
	Data.CurrentFloor = 6;
	GloamChart::Roll(Data, 2, 4);
	GloamChart::Take(Data, ERoad::Trader);
	StandOn(Data, 6);
	TestEqual(TEXT("a fifth less on the Trader's Road"), GloamChart::Priced(Data, 100), 80);
	TestEqual(TEXT("what costs something is never free"), GloamChart::Priced(Data, 1), 1);
	TestEqual(TEXT("what costs nothing stays so"), GloamChart::Priced(Data, 0), 0);
	WalkOn(Data, 2, ERoad::Trader);
	TestEqual(TEXT("two offers are kept"), Fell(Data).Keeps, 2);

	// Any whole number of 32 bits can be the dice, and the field book keeps every goal below a million.
	int32 Lost = 0;
	for (const int32 Dice : { 0, 1, -1, MAX_int32, MIN_int32, 123456789, -987654321, 0x00010000, 0x0000FFFF })
	{
		GloamChart::FKept Offer;
		Offer.Dice = Dice;
		Offer.Floor = 137;
		Offer.Tide = 9;
		Offer.bFirst = true;
		FGloamHeroSave One = Data;
		if (!GloamChart::Keep(One, Offer)) { ++Lost; continue; }
		GloamFieldBook::Repair(One);
		GloamChart::Repair(One);
		const TArray<GloamChart::FKept> Kept = GloamChart::Kept(One);
		const bool bSame = Kept.Num() == 1 && Kept[0].Dice == Dice && Kept[0].Floor == 137 && Kept[0].Tide == 9 && Kept[0].bFirst;
		Lost += bSame && SameItem(GloamChart::OfferItem(Kept[0], One.HeroClass), GloamChart::OfferItem(Offer, One.HeroClass)) && GloamChart::KeepsLeft(One) == 1 ? 0 : 1;
		Lost += !GloamChart::Keep(One, Offer) && GloamChart::Unkeep(One, Dice) && GloamChart::KeepsLeft(One) == 2 ? 0 : 1;
	}
	TestEqual(TEXT("a kept offer comes back as it was"), Lost, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChartRepairTest, "Gloamdelve.Chart.Repair", GloamChartTestsLocal::Flags)
bool FGloamChartRepairTest::RunTest(const FString& Parameters)
{
	using namespace GloamChartTestsLocal;
	FGloamHeroSave Data = NewSave(41);
	Data.CurrentFloor = 9;
	Data.Chart.Stretch = MAX_int32;
	Data.Chart.Road = static_cast<ERoad>(200);
	Data.Chart.bCrossed = true;
	Data.Chart.Offers = { ERoad::Gilded, ERoad::Gilded, static_cast<ERoad>(99), ERoad::None };
	for (int32 Index = 0; Index < 300; ++Index) { Data.Chart.Walked.Add(static_cast<ERoad>(Index % 256)); }
	for (const TCHAR* Name : { TEXT("Chart.Steps"), TEXT("Chart.Hardest"), TEXT("Chart.From"), TEXT("Chart.Gift"), TEXT("Chart.Keeps"), TEXT("Chart.Redrawn"), TEXT("Chart.Ended"),
		TEXT("Chart.Owed0"), TEXT("Chart.Owed2"), TEXT("Chart.KeptAt0"), TEXT("Chart.KeptLow1") }) { Data.Goals.Add(FName(Name), Data.Goals.Num() % 2 == 0 ? MAX_int32 : MIN_int32); }
	GloamChart::Repair(Data);
	TestTrue(TEXT("no road that does not exist"), Data.Chart.Road == ERoad::None && !Data.Chart.bCrossed);
	TestTrue(TEXT("a sheet with one road is taken off the table"), Data.Chart.Offers.Num() == 0 && Data.Chart.Stretch == 0);
	TestTrue(TEXT("a way that is not too long"), Data.Chart.Walked.Num() <= GloamChart::MostWalked);
	TestFalse(TEXT("no prize out of nothing"), GloamChart::PrizeWaits(Data));
	bool bGauge = false;
	TestFalse(TEXT("no gift out of nothing"), GloamChart::GiftDue(Data, 6, bGauge));
	TestEqual(TEXT("no offers out of nothing"), GloamChart::Kept(Data).Num(), 0);

	// It has to be possible to go on from there, on every floor.
	for (const int32 Floor : { MIN_int32, 0, 1, 7, 40, 9999 })
	{
		Data.CurrentFloor = Floor;
		GloamChart::StretchToChoose(Data);
		GloamChart::BiomeAt(Data, Floor);
		GloamChart::MayCross(Data, Floor);
		GloamChart::PriceShare(Data);
	}
	Data.CurrentFloor = 9;
	GloamChart::Roll(Data, 2, 3);
	TestTrue(TEXT("and a road is found"), GloamChart::Take(Data, Data.Chart.Offers[0]));

	const FGloamHeroSave Before = Data;
	GloamChart::Repair(Data);
	TestTrue(TEXT("what is sound stays"), Data.Chart.Road == Before.Chart.Road && Data.Chart.Offers == Before.Chart.Offers && Data.Chart.Stretch == Before.Chart.Stretch);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChartBalanceTest, "Gloamdelve.Chart.Balance", GloamChartTestsLocal::Flags)
bool FGloamChartBalanceTest::RunTest(const FString& Parameters)
{
	using namespace GloamChartTestsLocal;
	// By numbers only: what a road gives for each minute it takes. A fifth between the best and the poorest, and a little for the dice.
	constexpr float Most = 1.22f;
	constexpr int32 Walks = 400;
	for (const int32 Stretch : { 1, 3, 5, 8, 10, 12, 16, 24 })
	{
		const GloamChart::FHaul Plain = GloamChart::Average(ERoad::None, Stretch, Walks);
		float Best = 0.f;
		float Poorest = 100.f;
		for (int32 Index = 1; Index < GloamCount<ERoad>(); ++Index)
		{
			const ERoad Road = static_cast<ERoad>(Index);
			if (Road == ERoad::Drowned && Stretch < GloamChart::DrownedFrom) { continue; }
			const float Now = GloamChart::WorthPerMinute(GloamChart::Average(Road, Stretch, Walks), Plain);
			Best = FMath::Max(Best, Now);
			Poorest = FMath::Min(Poorest, Now);
		}
		TestTrue(FString::Printf(TEXT("stretch %d: best %.3f, poorest %.3f"), Stretch, Best, Poorest), Poorest > 0.f && Best <= Poorest * Most);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChartWordsTest, "Gloamdelve.Chart.Words", GloamChartTestsLocal::Flags)
bool FGloamChartWordsTest::RunTest(const FString& Parameters)
{
	using namespace GloamChartTestsLocal;
	const FGloamHeroSave Data = NewSave(51);
	for (int32 Index = 1; Index < GloamCount<ERoad>(); ++Index)
	{
		const ERoad Road = static_cast<ERoad>(Index);
		const TArray<FText> Lines = GloamChart::Lines(Data, Road);
		TestEqual(FString::Printf(TEXT("road %d says in three lines what changes"), Index), Lines.Num(), 3);
		for (const FText& Line : Lines) { TestFalse(TEXT("none of them is empty"), Line.IsEmpty()); }
		TestFalse(TEXT("it has a name, a word and an end"), GloamChart::Name(Road).IsEmpty() || GloamChart::Blurb(Road).IsEmpty() || GloamChart::AtTheEnd(Road).IsEmpty());
	}
	return true;
}

// What a road does to a floor that has been laid out: the floor has to stay whole.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChartFloorsTest, "Gloamdelve.Chart.Floors", GloamChartTestsLocal::Flags)
bool FGloamChartFloorsTest::RunTest(const FString& Parameters)
{
	using namespace GloamChartTestsLocal;
	int32 Broken = 0;
	int32 Chests = 0;
	int32 Hidden = 0;
	int32 NoRock = 0;
	int32 Fewer = 0;
	int32 Made = 0;
	for (int32 Floor = 1; Floor <= 60; ++Floor)
	{
		if (Floor % GloamConst::BossEvery == 0) { continue; }
		FRandomStream Rng(Floor * 7919);
		const FGloamLayout Plan = GloamLayouts::Make(Floor * 104729, GloamLayouts::PickStyle(Rng, Floor), Floor, GloamRules::BiomeFor(Floor, 3));
		FGloamFloorInfo Info;
		Info.Floor = Floor;
		Info.Seed = Floor * 104729;
		++Made;

		Info.Road = ERoad::Gilded;
		FGloamLayout One = Plan;
		GloamRoads::Shape(One, Info);
		Chests += One.ChestCells.Num() == Plan.ChestCells.Num() + 1 ? 1 : 0;
		Broken += GloamLayouts::Check(One).IsEmpty() ? 0 : 1;

		Info.Road = ERoad::Still;
		One = Plan;
		GloamRoads::Shape(One, Info);
		Hidden += One.Secrets.Num() == Plan.Secrets.Num() + 1 ? 1 : 0;
		NoRock += Plan.Vault.IsValid() ? 0 : 1;
		const FString Fault = GloamLayouts::Check(One);
		if (!Fault.IsEmpty()) { ++Broken; AddInfo(FString::Printf(TEXT("floor %d on Still Water: %s"), Floor, *Fault)); }

		Info.Road = ERoad::Hunting;
		One = Plan;
		GloamRoads::Shape(One, Info);
		Fewer += One.ChestCells.Num() == FMath::Max(0, Plan.ChestCells.Num() - 1) ? 1 : 0;
	}
	TestEqual(TEXT("every floor stays whole"), Broken, 0);
	TestTrue(FString::Printf(TEXT("one more chest on the Gilded Road: %d of %d floors"), Chests, Made), Chests * 100 >= Made * 95);
	TestTrue(FString::Printf(TEXT("one more hidden room on Still Water: %d of %d floors, %d without rock for it"), Hidden, Made, NoRock), Hidden * 100 >= Made * 80);
	TestEqual(TEXT("one chest less on the Hunting Ground"), Fewer, Made);

	FGloamFloorInfo Bare;
	Bare.Floor = 8;
	TestEqual(TEXT("no road, no change in health"), GloamRoads::FoeHealth(Bare), 1.f);
	TestEqual(TEXT("nor in damage"), GloamRoads::FoeDamage(Bare), 1.f);
	TestEqual(TEXT("nor in counts"), GloamRoads::FoeCount(Bare), 1.f);
	TestEqual(TEXT("nor in experience"), GloamRoads::Xp(Bare), 1.f);
	TestEqual(TEXT("nor in elites"), GloamRoads::EliteChance(Bare, 0.25f), 0.25f);
	TestEqual(TEXT("nor in who hears a cry"), GloamRoads::WakeReach(Bare, 500.f), 500.f);
	return true;
}

#endif
