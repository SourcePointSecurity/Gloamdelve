#include "World/GloamForecast.h"

#include "GloamRules.h"
#include "Math/RandomStream.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDice.h"
#include "World/GloamLayout.h"
#include "World/GloamLayoutShapes4.h"
#include "World/GloamLayoutShapes5.h"
#include "World/GloamOmens.h"
#include "World/GloamRecipes.h"

namespace GloamForecastLocal
{
	using GloamDice::EWho;

	static_assert(static_cast<int32>(EGloamRoomSet::Count) <= 64, "AsideOf and GloamLayouts::Make need a wider set of bits now");

	// Names of enum values, made once.
	template <typename T>
	FName RowOf(T Which)
	{
		static const TArray<FName> Names = []()
		{
			TArray<FName> Out;
			for (int32 Index = 0; Index < GloamCount<T>(); ++Index) { Out.Add(FName(*StaticEnum<T>()->GetNameStringByValue(Index))); }
			return Out;
		}();
		return Names.IsValidIndex(GloamIndex(Which)) ? Names[GloamIndex(Which)] : FName();
	}

	struct FEntry { FName Key; GloamForecast::FTable Table; };
	TArray<FEntry>& Tables()
	{
		static TArray<FEntry> All;
		return All;
	}

	// The road has a word: a trader or a bench on two floors, the cart on one.
	EGloamEvent OnRoad(const GloamForecast::FAsk& Ask, EGloamEvent Rolled, bool& bOutFixed)
	{
		const GloamChart::FRules& Rules = GloamChart::Of(Ask.Road);
		const int32 Step = GloamChart::StepOf(Ask.Floor);
		if (Rules.bCart && Step == 3) { bOutFixed = true; return EGloamEvent::Smuggler; }
		if (!Rules.bTrader || (Step != 2 && Step != 4)) { return Rolled; }
		bOutFixed = true;
		// One of each in a stretch: the dice only say which comes first.
		FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(GloamChart::StretchOf(Ask.Floor)), 0x54726164u)));
		return (Rng.FRand() < 0.5f) == (Step == 2) ? EGloamEvent::TraderBarge : EGloamEvent::TinkersBench;
	}

	EGloamEvent RollEvent(int32 Seed, const GloamForecast::FAsk& Ask, const FGloamLayout* Layout, bool& bOutFixed)
	{
		bOutFixed = false;
		if (Ask.Floor % GloamConst::BossEvery == 0 || (Layout && Layout->EventCell.X < 0)) { return EGloamEvent::None; }
		const auto Fits = [&Ask, Layout](EGloamEvent One)
		{
			if (One >= EGloamEvent::DrownedChoir && Ask.Floor < GloamForecast::NewEventsFrom) { return false; }
			if (One == EGloamEvent::SunkenVault && Layout && !Layout->Vault.IsValid()) { return false; }
			return One != EGloamEvent::Cartographer || !Layout || Layout->LampCells.Num() >= 3;
		};
		EGloamEvent Result = EGloamEvent::None;
		if (Ask.Floor > 1 && GloamChart::StepOf(Ask.Floor) == 1) { Result = EGloamEvent::TinkersBench; bOutFixed = true; }
		else if (Ask.Wanted != EGloamEvent::None) { Result = Ask.Wanted; bOutFixed = true; }
		else if (GloamDice::Stream(Seed, EWho::Happens).FRand() < GloamForecast::EventChance)
		{
			// Every event draws a lot and the lowest that fits comes. One that does not fit only gives way to the next, and an event
			// that joins the table in a later round changes the floor only where it wins.
			int32 Lowest = MAX_int32;
			for (int32 Index = 1; Index < GloamCount<EGloamEvent>(); ++Index)
			{
				const int32 Lot = GloamDice::Number(Seed, EWho::EventOrder, Index) & MAX_int32;
				if (Lot < Lowest && Fits(static_cast<EGloamEvent>(Index))) { Lowest = Lot; Result = static_cast<EGloamEvent>(Index); }
			}
		}
		Result = OnRoad(Ask, Result, bOutFixed);
		return Result == EGloamEvent::SunkenVault && !Fits(Result) ? EGloamEvent::SealedCabinet : Result;     // only when an errand asked for it
	}

	EGloamBounty RollBounty(int32 Seed, const GloamForecast::FAsk& Ask, uint32 May, bool& bOutFixed)
	{
		bOutFixed = false;
		if (Ask.Floor % GloamConst::BossEvery == 0) { return EGloamBounty::None; }
		const auto Fits = [May](EGloamBounty One) { return (May >> static_cast<uint32>(One) & 1u) != 0; };
		if (Ask.Floor == 1 && Fits(EGloamBounty::SmashThings)) { bOutFixed = true; return EGloamBounty::SmashThings; }        // the first floor teaches it
		if (GloamChart::Of(Ask.Road).bBeast && Fits(EGloamBounty::BeastHunt)) { bOutFixed = true; return EGloamBounty::BeastHunt; }
		EGloamBounty Result = EGloamBounty::SwiftDescent;           // always possible
		int32 Lowest = GloamDice::Number(Seed, EWho::Bounty, GloamIndex(Result), 1) & MAX_int32;
		for (int32 Index = 1; Index < GloamCount<EGloamBounty>(); ++Index)
		{
			const EGloamBounty One = static_cast<EGloamBounty>(Index);
			const int32 Lot = GloamDice::Number(Seed, EWho::Bounty, Index, 1) & MAX_int32;
			if (Lot < Lowest && Fits(One) && (One != EGloamBounty::FellElites || GloamRules::EliteTraitCount(Ask.Floor) > 0)) { Lowest = Lot; Result = One; }
		}
		return Result;
	}

	void AddCommon(int32 Seed, const GloamForecast::FAsk& Ask, GloamSeen::FFacts& Out)
	{
		using namespace GloamForecast;
		if (const EGloamFoeKind Kind = LeaderOf(Seed, Ask.Floor, Ask.Biome); Kind != EGloamFoeKind::Count) { Out.Emplace(Leader, RowOf(Kind)); }
		for (const FEntry& One : Tables())
		{
			const GloamSeen::FFact Fact = One.Table(Seed, Ask);
			if (!Fact.Row.IsNone()) { Out.Add(Fact); }
		}
	}
}

GloamForecast::FAsk GloamForecast::Of(const FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road, EGloamEvent Wanted)
{
	FAsk Ask;
	Ask.Floor = FMath::Max(1, Floor);
	Ask.Road = Road;
	Ask.Biome = GloamChart::BiomeOf(Hero, Ask.Floor, Road);
	Ask.Tide = Hero.Tide;
	Ask.RoadOmens = GloamChart::OmensOn(Hero, Road, Ask.Floor);
	Ask.Wanted = Wanted;
	return Ask;
}

EGloamFloorStyle GloamForecast::StyleOf(int32 Seed, int32 Floor)
{
	FRandomStream Rng = GloamDice::Stream(Seed, GloamDice::EWho::Style);
	return GloamLayouts::PickStyle(Rng, Floor);
}

EGloamEvent GloamForecast::EventOf(int32 Seed, const FAsk& Ask, const FGloamLayout* Layout)
{
	bool bFixed = false;
	return GloamForecastLocal::RollEvent(Seed, Ask, Layout, bFixed);
}

EGloamBounty GloamForecast::BountyOf(int32 Seed, const FAsk& Ask, uint32 May)
{
	bool bFixed = false;
	return GloamForecastLocal::RollBounty(Seed, Ask, May, bFixed);
}

void GloamForecast::AddRoadOmens(int32 Seed, int32 Wanted, TArray<EGloamOmen>& InOutOmens)
{
	if (Wanted <= 0) { return; }
	FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Seed), 0x4F6D656Eu)));
	TArray<EGloamOmen, TInlineAllocator<16>> Choices;
	for (int32 Index = 1; Index < GloamCount<EGloamOmen>(); ++Index)
	{
		const EGloamOmen One = static_cast<EGloamOmen>(Index);
		if (!InOutOmens.Contains(One)) { Choices.Add(One); }
	}
	for (; Wanted > 0 && Choices.Num() > 0; --Wanted)
	{
		const int32 Pick = Rng.RandHelper(Choices.Num());
		InOutOmens.Add(Choices[Pick]);
		Choices.RemoveAt(Pick);
	}
}

TArray<EGloamOmen> GloamForecast::OmensOf(int32 Seed, const FAsk& Ask)
{
	TArray<EGloamOmen> Omens = GloamRules::OmensFor(Ask.Floor, Ask.Tide, Seed);
	AddRoadOmens(Seed, Ask.RoadOmens, Omens);
	return Omens;
}

EGloamFoeKind GloamForecast::LeaderOf(int32 Seed, int32 Floor, EGloamBiome Biome)
{
	EGloamFoeKind Best = EGloamFoeKind::Count;
	if (Floor % GloamConst::BossEvery == 0) { return Best; }
	float Most = 0.f;
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
	{
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(Index);
		const FGloamFoeInfo& Row = GloamRules::Foe(Kind);
		if (Row.bBoss || Row.SpawnWeight <= 0.f || Row.MinFloor > Floor || (Row.BiomeMask >> static_cast<uint32>(Biome) & 1u) == 0) { continue; }
		if (Row.SpawnWeight * 3.f <= Most) { continue; }     // the greatest taste there is could not lift it
		const float Share = Row.SpawnWeight * GloamOmens::FoeTaste(Seed, Kind);
		if (Share > Most) { Most = Share; Best = Kind; }
	}
	return Best;
}

uint64 GloamForecast::AsideOf(int32 Seed, EGloamBiome Biome)
{
	TArray<int32, TInlineAllocator<64>> Pool;
	for (int32 Index = GloamIndex(EGloamRoomSet::Whale); Index < GloamCount<EGloamRoomSet>(); ++Index)
	{
		if (GloamLayouts::LivesIn(static_cast<EGloamRoomSet>(Index), Biome)) { Pool.Add(Index); }
	}
	// The pieces are shuffled like cards. Each hand of the deck holds the next two fifths of them, round and round: nothing
	// of a hand is in the next one, and only half of it in the one after that.
	uint32 Deck = 0;
	int32 Hand = 0;
	GloamDice::DeckOf(Seed, Deck, Hand);
	FRandomStream Rng = GloamDice::Stream(static_cast<int32>(Deck), GloamDice::EWho::Aside);
	for (int32 Index = Pool.Num() - 1; Index > 0; --Index) { Pool.Swap(Index, Rng.RandHelper(Index + 1)); }
	const int32 Held = FMath::DivideAndRoundUp(Pool.Num() * 2, 5);
	uint64 Bits = 1ull << GloamIndex(EGloamRoomSet::None);        // tells Make that they do not come at all
	for (const int32 Index : Pool) { Bits |= 1ull << Index; }
	for (int32 Card = 0; Card < Held; ++Card) { Bits &= ~(1ull << Pool[(Hand * Held + Card) % Pool.Num()]); }
	return Bits;
}

void GloamForecast::AddTable(FName Key, FTable Table)
{
	RemoveTable(Key);
	GloamForecastLocal::Tables().Add({ Key, MoveTemp(Table) });
}

void GloamForecast::RemoveTable(FName Key)
{
	GloamForecastLocal::Tables().RemoveAll([Key](const GloamForecastLocal::FEntry& One) { return One.Key == Key; });
}

void GloamForecast::Read(int32 Seed, const FAsk& Ask, GloamSeen::FFacts& Out)
{
	using namespace GloamForecastLocal;
	// The arena comes on every fifth floor. Written down it would push the last real shape out of sight.
	const EGloamFloorStyle Style = StyleOf(Seed, Ask.Floor);
	if (Style != EGloamFloorStyle::Arena) { AddShapes(Seed, Style, Ask.Floor, Ask.Biome, Out); }
	bool bFixed = false;
	const EGloamEvent Comes = RollEvent(Seed, Ask, nullptr, bFixed);
	if (Comes != EGloamEvent::None) { Out.Emplace(Event, RowOf(Comes), bFixed); }
	if (Ask.Tide > 0 || Ask.RoadOmens > 0) { for (const EGloamOmen One : OmensOf(Seed, Ask)) { Out.Emplace(Omen, RowOf(One)); } }
	const EGloamBounty Goal = RollBounty(Seed, Ask, ~0u, bFixed);
	if (Goal != EGloamBounty::None) { Out.Emplace(Bounty, RowOf(Goal), bFixed); }
	AddCommon(Seed, Ask, Out);
	// The hand that the rooms are dealt from. Which of the cards find a room is not known before the floor is.
	int32 Own = 0;
	const TArray<FName> Hand = GloamRecipes::Hand(Seed, Ask.Biome, Ask.Floor, GloamRecipes::FWish(), &Own);
	for (int32 Card = 0; Card < Own; ++Card) { Out.Emplace(Room, Hand[Card]); }
}

void GloamForecast::ReadMade(const FGloamFloorInfo& Info, const FGloamLayout& Layout, const FAsk& Ask, EGloamBounty Goal, GloamSeen::FFacts& Out)
{
	using namespace GloamForecastLocal;
	if (Layout.Style != EGloamFloorStyle::Arena && Layout.Style != EGloamFloorStyle::Mooring) { AddShapes(Info.Seed, StyleOf(Info.Seed, Info.Floor), Info.Floor, Info.Biome, Out); }
	if (Info.Event != EGloamEvent::None) { Out.Emplace(Event, RowOf(Info.Event)); }
	for (const EGloamOmen One : Info.Omens) { Out.Emplace(Omen, RowOf(One)); }
	if (Goal != EGloamBounty::None) { Out.Emplace(Bounty, RowOf(Goal)); }
	AddCommon(Info.Seed, Ask, Out);
	const uint64 Sets = GloamLayouts::SetsOf(Layout);
	for (int32 Index = GloamIndex(EGloamRoomSet::Whale); Index < GloamCount<EGloamRoomSet>(); ++Index)
	{
		if ((Sets >> Index & 1u) != 0) { Out.Emplace(Room, RoomRow(static_cast<EGloamRoomSet>(Index))); }
	}
}

void GloamForecast::AddShapes(int32 Seed, EGloamFloorStyle Style, int32 Floor, EGloamBiome Biome, GloamSeen::FFacts& Out)
{
	// The same words as the styles and the shapes of round four, so what a book holds already stays true.
	static const TArray<FName> Names = []()
	{
		TArray<FName> All;
		for (int32 Index = 0; Index < static_cast<int32>(EGloamShape5::Count); ++Index) { All.Add(FName(GloamShapes5::ShapeName(static_cast<EGloamShape5>(Index)))); }
		return All;
	}();
	const FGloamFaces Faces = GloamShapes5::FacesFor(Seed, Style, Floor, Biome);
	if (Faces.First == EGloamShape5::None) { Out.Emplace(Shape, ShapeRow(Seed, Style, Biome)); return; }
	Out.Emplace(Shape, Names[static_cast<int32>(Faces.First)]);
	if (Faces.Second != EGloamShape5::None) { Out.Emplace(Shape, Names[static_cast<int32>(Faces.Second)]); }
}

FName GloamForecast::ShapeRow(int32 Seed, EGloamFloorStyle Style, EGloamBiome Biome)
{
	static const FName Drawn[GloamCount<EGloamShape4>()] = { FName(), FName(GloamShapes4::ShapeName(EGloamShape4::LongCut)), FName(GloamShapes4::ShapeName(EGloamShape4::Quarter)) };
	const EGloamShape4 Kind = GloamShapes4::ShapeFor(Seed, Style, Biome);
	return Kind == EGloamShape4::None ? GloamForecastLocal::RowOf(Style) : Drawn[GloamIndex(Kind)];
}

FName GloamForecast::EventRow(EGloamEvent Which) { return GloamForecastLocal::RowOf(Which); }
FName GloamForecast::OmenRow(EGloamOmen Which) { return GloamForecastLocal::RowOf(Which); }
FName GloamForecast::BountyRow(EGloamBounty Which) { return GloamForecastLocal::RowOf(Which); }
FName GloamForecast::FoeRow(EGloamFoeKind Which) { return GloamForecastLocal::RowOf(Which); }
FName GloamForecast::BiomeRow(EGloamBiome Which) { return GloamForecastLocal::RowOf(Which); }

FName GloamForecast::RoomRow(EGloamRoomSet Which)
{
	static const TArray<FName> Names = []()
	{
		TArray<FName> Out;
		for (int32 Index = 0; Index < GloamCount<EGloamRoomSet>(); ++Index) { Out.Add(FName(GloamLayouts::SetName(static_cast<EGloamRoomSet>(Index)))); }
		return Out;
	}();
	return Names.IsValidIndex(GloamIndex(Which)) ? Names[GloamIndex(Which)] : FName();
}
