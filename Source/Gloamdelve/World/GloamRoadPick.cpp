#include "World/GloamRoadPick.h"

#include "GloamRules.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDice.h"

namespace GloamRoadPickLocal
{
	using GloamDice::EWho;

	constexpr int32 MostPlans = 8;                      // more than there are roads on any chart
	constexpr float Newness = 0.5f;                     // what a thing never met is worth. More would drag rare rows out of the tables: with 1.5 some come more than twice their share

	// The regions of a road, one ask for each floor. The same for all numbers of the road.
	TArray<GloamForecast::FAsk, TInlineAllocator<GloamChart::Floors>> AsksOf(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad Road)
	{
		TArray<GloamForecast::FAsk, TInlineAllocator<GloamChart::Floors>> Out;
		const int32 First = GloamChart::LastFloorOf(Stretch) - GloamChart::Floors + 1;
		for (int32 Step = 0; Step < GloamChart::Floors; ++Step) { Out.Add(GloamForecast::Of(Hero, First + Step, Road)); }
		return Out;
	}

	int32 IndexOf(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad Road)
	{
		return Hero.RoadPlans.IndexOfByPredicate([Stretch, Road](const FGloamRoadPlan& One) { return One.Stretch == Stretch && One.Road == GloamIndex(Road); });
	}

	FGloamRoadPlan PlanFor(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad Road, int32 FromStep, int32 Most)
	{
		FGloamRoadPlan Out;
		Out.Stretch = Stretch;
		Out.Road = GloamIndex(Road);
		Out.Number = GloamRoadPick::NumberFor(Hero, Stretch, Road, FromStep, Most);
		for (int32 Step = 1; Step <= GloamChart::Floors; ++Step) { Out.Floors.Add(GloamRoadPick::FloorOf(Out.Number, Stretch, Road, Step)); }
		return Out;
	}
}

int32 GloamRoadPick::FloorOf(int32 RoadNumber, int32 Stretch, EGloamRoad Road, int32 Step)
{
	const int32 Deck = GloamDice::Number(GloamDice::Number(RoadNumber, GloamDice::EWho::Roads, Stretch), GloamDice::EWho::Roads, GloamIndex(Road), 1);
	return GloamDice::FloorNumber(static_cast<uint32>(Deck), Step);
}

void GloamRoadPick::ReadRoad(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad Road, int32 RoadNumber, TArray<GloamSeen::FFacts>& Out)
{
	Out.Reset();
	int32 Step = 0;
	for (const GloamForecast::FAsk& Ask : GloamRoadPickLocal::AsksOf(Hero, Stretch, Road)) { GloamForecast::Read(FloorOf(RoadNumber, Stretch, Road, ++Step), Ask, Out.AddDefaulted_GetRef()); }
}

bool GloamRoadPick::FWorth::operator<(const FWorth& Other) const
{
	if (Worst != Other.Worst) { return Worst < Other.Worst; }
	if (Sum != Other.Sum) { return Sum < Other.Sum; }
	return Rest < Other.Rest;
}

void GloamRoadPick::Weigh(const FGloamSeen& Book, const TArray<GloamSeen::FFacts>& Floors, int32 Here, FWorth& InOut)
{
	// The floors of the road stand behind those of the book, and each is held against all before it. The book itself is not copied
	// (this is done some hundred times): how long ago a thing was is counted from both.
	for (const GloamSeen::FFact& Fact : Floors[Here])
	{
		if (Fact.bFixed || Fact.Row.IsNone()) { continue; }
		int32 Between = 0;                              // floors of this road that wrote into the list since
		int32 Back = 0;
		for (int32 Before = Here - 1; Before >= 0 && Back == 0; --Before)
		{
			bool bWrote = false;
			for (const GloamSeen::FFact& Other : Floors[Before])
			{
				if (Other.List != Fact.List) { continue; }
				bWrote = true;
				if (Other.Row == Fact.Row) { Back = Between + 1; break; }
			}
			Between += bWrote ? 1 : 0;
		}
		if (Back == 0)
		{
			const int32 InBook = GloamSeen::Ago(Book, Fact.List, Fact.Row);
			Back = InBook > 0 ? InBook + Between : 0;
		}
		if (Back == 0 || Back > GloamSeen::LongAgo) { InOut.Rest -= GloamRoadPickLocal::Newness; continue; }
		if (Back <= LastFloors) { InOut.Rest += 0.5f; }
		const GloamSeen::FRule* Rule = GloamSeen::RuleOf(Fact.List);
		if (!Rule) { continue; }
		if (Back <= Rule->Not)
		{
			const float Bad = static_cast<float>(Rule->Not - Back + 1) / static_cast<float>(Rule->Not);
			InOut.Worst = FMath::Max(InOut.Worst, Bad);
			InOut.Sum += Bad;
		}
		if (Back <= Rule->Near) { InOut.Rest += Rule->Weight * static_cast<float>(Rule->Near - Back + 1); }
	}
}

int32 GloamRoadPick::NumberFor(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad Road, int32 FromStep, int32 Most, int32* OutLooked)
{
	using namespace GloamRoadPickLocal;
	// The visits are in it, so that a stretch that is walked again is another one.
	const int32 From = GloamDice::Number(GloamDice::Number(Hero.HeroSeed, EWho::Roads, Stretch, 2), EWho::Roads, Hero.FloorVisits, 3);
	const auto Asks = AsksOf(Hero, Stretch, Road);
	const int32 First = FMath::Clamp(FromStep, 1, Asks.Num()) - 1;
	TArray<GloamSeen::FFacts> Floors;
	Floors.SetNum(Asks.Num() - First);
	int32 Best = 0;
	FWorth BestWorth;
	const int32 Least = Hero.Seen.Lists.Num() > 0 ? LeastTries : FirstTries;
	int32 Looked = 0;
	for (; Looked < FMath::Max(1, Most) && (Looked < Least || BestWorth.Worst > 0.f); ++Looked)
	{
		const int32 Number = 1 + static_cast<int32>(static_cast<uint32>(GloamDice::Number(From, EWho::Roads, GloamIndex(Road), 16 + Looked)) % static_cast<uint32>(Numbers));
		FWorth Worth;
		bool bLost = false;
		// Most numbers have lost after a floor or two, so the others are not even read.
		for (int32 Here = 0; Here < Floors.Num() && !bLost; ++Here)
		{
			Floors[Here].Reset();
			GloamForecast::Read(FloorOf(Number, Stretch, Road, First + Here + 1), Asks[First + Here], Floors[Here]);
			Weigh(Hero.Seen, Floors, Here, Worth);
			bLost = Looked > 0 && (Worth.Worst > BestWorth.Worst || (Worth.Worst == BestWorth.Worst && Worth.Sum > BestWorth.Sum));
		}
		if (Looked == 0 || (!bLost && Worth < BestWorth)) { Best = Number; BestWorth = Worth; }
	}
	if (OutLooked) { *OutLooked = Looked; }
	return Best;
}

bool GloamRoadPick::Prepare(FGloamHeroSave& Hero, bool bCrossing, int32 Most)
{
	using namespace GloamRoadPickLocal;
	const FGloamChart& Chart = Hero.Chart;
	if (Chart.Stretch < 1 || Chart.Offers.Num() == 0) { return false; }
	const bool bOnIt = Chart.Road != EGloamRoad::None;
	bool bPlanned = false;
	TArray<FGloamRoadPlan> Plans;
	for (const EGloamRoad Road : Chart.Offers)
	{
		const FGloamRoadPlan* Had = PlanOf(Hero, Chart.Stretch, Road);
		if (Had && !(bCrossing && bOnIt && Road != Chart.Road)) { Plans.Add(*Had); continue; }
		if (bOnIt && !bCrossing) { continue; }              // a hero of an older version, in the middle of a stretch
		Plans.Add(PlanFor(Hero, Chart.Stretch, Road, bOnIt ? GloamChart::StepOf(Hero.CurrentFloor) + 1 : 1, Most));
		bPlanned = true;
	}
	Hero.RoadPlans = MoveTemp(Plans);
	return bPlanned;
}

const FGloamRoadPlan* GloamRoadPick::PlanOf(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad Road)
{
	const int32 At = GloamRoadPickLocal::IndexOf(Hero, Stretch, Road);
	return At == INDEX_NONE ? nullptr : &Hero.RoadPlans[At];
}

int32 GloamRoadPick::TakeFloor(FGloamHeroSave& Hero, const GloamForecast::FAsk& Ask)
{
	using namespace GloamRoadPickLocal;
	const int32 Stretch = GloamChart::StretchOf(Ask.Floor);
	const int32 Step = GloamChart::StepOf(Ask.Floor) - 1;
	int32 At = IndexOf(Hero, Stretch, Ask.Road);
	if (At == INDEX_NONE && Step == 0 && Ask.Road != EGloamRoad::None && Hero.RoadPlans.Num() < MostPlans)
	{
		// Went down without ever having looked at the chart.
		At = Hero.RoadPlans.Add(PlanFor(Hero, Stretch, Ask.Road, 1, MostTries));
	}
	if (At != INDEX_NONE && Hero.RoadPlans[At].Floors.IsValidIndex(Step) && Hero.RoadPlans[At].Floors[Step] != 0)
	{
		const int32 Planned = Hero.RoadPlans[At].Floors[Step];
		Hero.RoadPlans[At].Floors[Step] = 0;                // whoever comes back finds another floor, as always
		return Planned;
	}
	return LoneFloor(Hero, Ask);
}

int32 GloamRoadPick::PlannedFloor(const FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road)
{
	const FGloamRoadPlan* Plan = Floor > 0 ? PlanOf(Hero, GloamChart::StretchOf(Floor), Road) : nullptr;
	const int32 Step = GloamChart::StepOf(FMath::Max(1, Floor)) - 1;
	return Plan && Plan->Floors.IsValidIndex(Step) ? Plan->Floors[Step] : 0;
}

bool GloamRoadPick::Strike(FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road)
{
	if (PlannedFloor(Hero, Floor, Road) == 0) { return false; }
	Hero.RoadPlans[GloamRoadPickLocal::IndexOf(Hero, GloamChart::StretchOf(Floor), Road)].Floors[GloamChart::StepOf(Floor) - 1] = 0;
	return true;
}

int32 GloamRoadPick::LoneFloor(const FGloamHeroSave& Hero, const GloamForecast::FAsk& Ask)
{
	using GloamDice::EWho;
	const int32 From = GloamDice::Number(GloamDice::Number(Hero.HeroSeed, EWho::Floors, Ask.Floor, 2), EWho::Floors, Hero.FloorVisits, 3);
	return GloamSeen::Pick(Hero.Seen, From, [&Ask](int32 Seed, GloamSeen::FFacts& Out) { GloamForecast::Read(Seed, Ask, Out); }, nullptr, LoneTries);
}

void GloamRoadPick::Repair(FGloamHeroSave& Hero)
{
	Hero.RoadPlans.RemoveAll([](const FGloamRoadPlan& One)
	{
		return One.Stretch < 1 || One.Road <= 0 || One.Road >= GloamIndex(EGloamRoad::Count) || One.Number < 1 || One.Number > Numbers || One.Floors.Num() != GloamChart::Floors;
	});
	if (Hero.RoadPlans.Num() > GloamRoadPickLocal::MostPlans) { Hero.RoadPlans.SetNum(GloamRoadPickLocal::MostPlans); }
}
