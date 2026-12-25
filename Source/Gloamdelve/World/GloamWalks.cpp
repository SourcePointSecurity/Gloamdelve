#include "World/GloamWalks.h"

#include "GloamRules.h"
#include "HAL/PlatformTime.h"
#include "Math/RandomStream.h"
#include "Misc/Crc.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDice.h"
#include "World/GloamForecast.h"
#include "World/GloamLayout.h"
#include "World/GloamOmens.h"
#include "World/GloamRecipes.h"
#include "World/GloamRoadPick.h"
#include "World/GloamSightRules.h"

namespace GloamWalksLocal
{
	GloamWalks::FTruth Truth;

	const FName Region(TEXT("Region"));       // the hero's order of regions decides, not the number of a floor
	const FName Boss(TEXT("Boss"));
	const FName Road(TEXT("Road"));

	uint32 Print(const FGloamLayout& Layout)
	{
		return HashCombine(FCrc::MemCrc32(Layout.Cells.GetData(), Layout.Cells.Num() * static_cast<int32>(sizeof(EGloamCell))), GetTypeHash(Layout.Width));
	}

	// What AGloamGameMode did in round four, kept here to be measured against. Do not repair anything in it.
	struct FRoundFour
	{
		EGloamFloorStyle LastStyle = EGloamFloorStyle::Arena;
		TArray<EGloamEvent> LastEvents;
		uint64 LastSets[2] = {};

		EGloamEvent RollEvent(FRandomStream& Rng, const GloamForecast::FAsk& Ask, const FGloamLayout* Layout)
		{
			const bool bHappens = Rng.FRand() < 0.65f;
			TArray<EGloamEvent> Choices;
			for (int32 Index = 1; Index < GloamCount<EGloamEvent>(); ++Index)
			{
				const EGloamEvent One = static_cast<EGloamEvent>(Index);
				if (LastEvents.Contains(One) || (One == EGloamEvent::SunkenVault && Layout && !Layout->Vault.IsValid())) { continue; }
				if (One >= EGloamEvent::DrownedChoir && Ask.Floor < 6) { continue; }
				if (One == EGloamEvent::Cartographer && Layout && Layout->LampCells.Num() < 3) { continue; }
				Choices.Add(One);
			}
			EGloamEvent Result = Choices[Rng.RandRange(0, Choices.Num() - 1)];
			if (Ask.Floor % GloamConst::BossEvery == 0) { Result = EGloamEvent::None; }
			else if (Ask.Floor > 1 && (Ask.Floor - 1) % GloamConst::BossEvery == 0) { Result = EGloamEvent::TinkersBench; }
			else if (!bHappens) { Result = EGloamEvent::None; }
			if (Result != EGloamEvent::None)
			{
				LastEvents.Remove(Result);
				LastEvents.Add(Result);
				if (LastEvents.Num() > 4) { LastEvents.RemoveAt(0); }
			}
			// GloamRoads::EventFor came after the four were written down.
			const GloamChart::FRules& Rules = GloamChart::Of(Ask.Road);
			const int32 Step = GloamChart::StepOf(Ask.Floor);
			if (Step == GloamConst::BossEvery) { return Result; }
			if (Rules.bCart && Step == 3) { return EGloamEvent::Smuggler; }
			if (Rules.bTrader && (Step == 2 || Step == 4))
			{
				if (Result == EGloamEvent::TraderBarge || Result == EGloamEvent::TinkersBench) { return Result; }
				FRandomStream Which(static_cast<int32>(HashCombine(GetTypeHash(GloamChart::StretchOf(Ask.Floor)), 0x54726164u)));
				return (Which.FRand() < 0.5f) == (Step == 2) ? EGloamEvent::TraderBarge : EGloamEvent::TinkersBench;
			}
			return Result;
		}

		EGloamBounty RollBounty(int32 Seed, const GloamForecast::FAsk& Ask) const
		{
			if (Ask.Floor % GloamConst::BossEvery == 0) { return EGloamBounty::None; }
			FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0xB0u)));
			Rng.FRand();                                    // the kind of the beast
			TArray<EGloamBounty> Choices = { EGloamBounty::FellFoes };
			if (GloamRules::EliteTraitCount(Ask.Floor) > 0) { Choices.Add(EGloamBounty::FellElites); }
			Choices.Append({ EGloamBounty::SmashThings, EGloamBounty::OpenChests, EGloamBounty::BeastHunt, EGloamBounty::SwiftDescent });
			const EGloamBounty Kind = Choices[Rng.RandRange(0, Choices.Num() - 1)];
			return Ask.Floor == 1 ? EGloamBounty::SmashThings : GloamChart::Of(Ask.Road).bBeast ? EGloamBounty::BeastHunt : Kind;
		}

		int32 Step(const FGloamHeroSave& Hero, const GloamForecast::FAsk& Ask, EGloamFoeKind BossKind, bool bBuild, FGloamFloorInfo& Info, FGloamLayout& Layout, EGloamBounty& Bounty, FName& Shape)
		{
			const int32 Seed = static_cast<int32>(HashCombine(HashCombine(static_cast<uint32>(Hero.HeroSeed), static_cast<uint32>(Ask.Floor)), static_cast<uint32>(Hero.FloorVisits)));
			FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0xE7u)));
			EGloamFloorStyle Style = GloamLayouts::PickStyle(Rng, Ask.Floor);
			for (int32 Again = 0; Again < 3 && Style == LastStyle && Style != EGloamFloorStyle::Arena; ++Again) { Style = GloamLayouts::PickStyle(Rng, Ask.Floor); }
			LastStyle = Style;
			Shape = GloamForecast::ShapeRow(Seed, Style, Ask.Biome);
			if (bBuild)
			{
				Layout = GloamLayouts::Make(Seed, Style, Ask.Floor, Ask.Biome, BossKind, LastSets[0] | LastSets[1]);
				LastSets[0] = LastSets[1];
				LastSets[1] = GloamLayouts::SetsOf(Layout);
			}
			Info.Omens = GloamForecast::OmensOf(Seed, Ask);
			Info.Event = RollEvent(Rng, Ask, bBuild ? &Layout : nullptr);
			Bounty = RollBounty(Seed, Ask);
			return Seed;
		}
	};

	void Put(GloamVariety::FFloor& Out, FName List, FName Row, bool bFixed = false) { if (!Row.IsNone()) { Out.Facts.Emplace(List, Row, bFixed); } }
}

const GloamWalks::FTruth& GloamWalks::LastTruth() { return GloamWalksLocal::Truth; }

TArray<FName> GloamWalks::Lists()
{
	return { GloamForecast::Shape, GloamWalksLocal::Region, GloamForecast::Event, GloamForecast::Omen, GloamForecast::Bounty, GloamForecast::Leader, GloamForecast::Room, GloamWalksLocal::Boss };
}

TArray<FName> GloamWalks::Face()
{
	return { GloamForecast::Shape, GloamWalksLocal::Region, GloamForecast::Event, GloamForecast::Omen, GloamForecast::Bounty, GloamForecast::Leader, GloamForecast::Room };
}

TArray<GloamVariety::FWalk> GloamWalks::Walk(EHow How, const FSetup& Setup)
{
	using namespace GloamWalksLocal;
	Truth = FTruth();
	TArray<GloamVariety::FWalk> Out;
	for (int32 Index = 0; Index < Setup.Heroes; ++Index)
	{
		FGloamHeroSave Hero;
		Hero.HeroSeed = static_cast<int32>(HashCombine(GetTypeHash(Setup.FirstHero + Index), 0x5EEDu));
		Hero.Tide = Setup.Tide;
		FRoundFour Old;
		GloamVariety::FWalk& Mine = Out.AddDefaulted_GetRef();
		for (int32 Floor = 1; Floor <= Setup.Floors; ++Floor)
		{
			Hero.CurrentFloor = Floor;
			Hero.DeepestFloor = Floor;
			const int32 Stretch = GloamChart::StretchOf(Floor);
			if (GloamChart::StepOf(Floor) == 1)
			{
				// Everybody takes the same roads, whatever chooses the numbers, or the walks could not be held side by side.
				GloamChart::Roll(Hero, Stretch, 3);
				if (How == EHow::Roads)
				{
					const double Began = FPlatformTime::Seconds();
					GloamRoadPick::Prepare(Hero, false, Setup.Tries > 0 ? Setup.Tries : GloamRoadPick::MostTries);
					const double Took = FPlatformTime::Seconds() - Began;
					Truth.PickSeconds += Took;
					Truth.WorstPick = FMath::Max(Truth.WorstPick, Took);
					++Truth.Picks;
				}
				FRandomStream Choice = GloamDice::Stream(Hero.HeroSeed, GloamDice::EWho::Roads, Stretch, 99);
				GloamChart::Take(Hero, Hero.Chart.Offers[Choice.RandHelper(Hero.Chart.Offers.Num())]);
			}
			++Hero.FloorVisits;
			const EGloamRoad Taken = GloamChart::RoadAt(Hero, Floor);
			const GloamForecast::FAsk Ask = GloamForecast::Of(Hero, Floor, Taken);
			const EGloamFoeKind BossKind = GloamOmens::BossOf(Hero, Floor);

			FGloamFloorInfo Info;
			FGloamLayout Layout;
			EGloamBounty Bounty = EGloamBounty::None;
			FName Shape;
			TArray<FName> Middles;                          // what stands in the rooms, as AGloamGameMode::NoteFloor writes it down
			GloamSeen::FFacts Said;
			Info.Floor = Floor;
			Info.Biome = Ask.Biome;
			if (How == EHow::RoundFour) { Info.Seed = Old.Step(Hero, Ask, BossKind, Setup.bBuild, Info, Layout, Bounty, Shape); }
			else
			{
				const double Began = FPlatformTime::Seconds();
				if (How == EHow::Plain) { Info.Seed = GloamSeen::Candidate(GloamDice::Number(Hero.HeroSeed, GloamDice::EWho::Floors, Floor, 5), 0); }
				else if (How == EHow::Book && Setup.Tries > 0)
				{
					Info.Seed = GloamSeen::Pick(Hero.Seen, GloamDice::Number(Hero.HeroSeed, GloamDice::EWho::Floors, Floor, 6),
						[&Ask](int32 Seed, GloamSeen::FFacts& Facts) { GloamForecast::Read(Seed, Ask, Facts); }, nullptr, Setup.Tries);
				}
				else if (How == EHow::Book) { Info.Seed = GloamRoadPick::LoneFloor(Hero, Ask); }      // as if there were no roads
				else { Info.Seed = GloamRoadPick::TakeFloor(Hero, Ask); }
				if (How != EHow::Roads)
				{
					const double Took = FPlatformTime::Seconds() - Began;
					Truth.PickSeconds += Took;
					Truth.WorstPick = FMath::Max(Truth.WorstPick, Took);
					++Truth.Picks;
				}
				const EGloamFloorStyle Style = GloamForecast::StyleOf(Info.Seed, Floor);
				GloamSeen::FFacts Shapes;
				GloamForecast::AddShapes(Info.Seed, Style, Floor, Ask.Biome, Shapes);
				Shape = Shapes[0].Row;
				if (Setup.bBuild) { Layout = GloamLayouts::Make(Info.Seed, Style, Floor, Ask.Biome, BossKind, GloamForecast::AsideOf(Info.Seed, Ask.Biome)); }
				Info.Omens = GloamForecast::OmensOf(Info.Seed, Ask);
				Info.Event = GloamForecast::EventOf(Info.Seed, Ask, Setup.bBuild ? &Layout : nullptr);
				Bounty = GloamForecast::BountyOf(Info.Seed, Ask);
				GloamForecast::Read(Info.Seed, Ask, Said);
				GloamSeen::FFacts Made;
				if (Setup.bBuild)
				{
					GloamForecast::ReadMade(Info, Layout, Ask, Bounty, Made);
					++Truth.Floors;
					Truth.WrongEvents += Info.Event != GloamForecast::EventOf(Info.Seed, Ask) ? 1 : 0;
					// The rooms are dealt from the hand since the recipes are there. A chasm and what goes round a shaft come with the plan of
					// the floor: no hand can name them.
					TArray<bool> bOfPlan;
					for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room) { bOfPlan.Add(Layout.Rooms[Room].Set == EGloamRoomSet::Bridge || GloamRecipes::HasShaft(Layout, Room)); }
					TArray<FGloamRoomRecipe> Recipes = GloamRecipes::Deal(Layout, Ask.Biome);
					int32 Strange = 0;
					for (int32 Room = 0; Room < Recipes.Num(); ++Room)
					{
						if (bOfPlan[Room]) { continue; }
						for (const FName& Middle : GloamRecipes::MiddlesOf({ Recipes[Room] })) { Strange += Said.ContainsByPredicate([&Middle](const GloamSeen::FFact& One) { return One.List == GloamForecast::Room && One.Row == Middle; }) ? 0 : 1; }
					}
					Truth.WrongRooms += Strange > 0 && GloamRecipes::MiddlesOf(Recipes).Num() > GloamRecipes::FewestMiddles ? 1 : 0;
					Truth.Borrowed += Strange > 0 && Floor % GloamConst::BossEvery != 0 ? 1 : 0;
					FGloamSightWork Sight;
					GloamSightRules::Pick(Layout, Ask.Biome, Recipes, Sight);
					Middles = GloamRecipes::MiddlesOf(Recipes);
					Made.RemoveAll([](const GloamSeen::FFact& One) { return One.List == GloamForecast::Room; });
					for (const FName& Middle : Middles) { Made.Emplace(GloamForecast::Room, Middle); }
				}
				GloamSeen::Note(Hero.Seen, Setup.bBuild ? Made : Said);
			}

			// What the floor and the road say, not the dice, is the same for every number.
			GloamSeen::FFacts Any;
			GloamForecast::Read(1, Ask, Any);
			const auto IsFixed = [&Any](FName List) { return Any.ContainsByPredicate([List](const GloamSeen::FFact& One) { return One.List == List && One.bFixed; }); };

			GloamVariety::FFloor& Here = Mine.Floors.AddDefaulted_GetRef();
			Here.Floor = Floor;
			const bool bBoss = Floor % GloamConst::BossEvery == 0;
			if (!bBoss) { Put(Here, GloamForecast::Shape, Shape); }
			Put(Here, Region, GloamForecast::BiomeRow(Ask.Biome), true);
			if (Info.Event != EGloamEvent::None) { Put(Here, GloamForecast::Event, GloamForecast::EventRow(Info.Event), IsFixed(GloamForecast::Event)); }
			for (const EGloamOmen One : Info.Omens) { Put(Here, GloamForecast::Omen, GloamForecast::OmenRow(One)); }
			if (Bounty != EGloamBounty::None) { Put(Here, GloamForecast::Bounty, GloamForecast::BountyRow(Bounty), IsFixed(GloamForecast::Bounty)); }
			if (const EGloamFoeKind Lead = GloamForecast::LeaderOf(Info.Seed, Floor, Ask.Biome); Lead != EGloamFoeKind::Count) { Put(Here, GloamForecast::Leader, GloamForecast::FoeRow(Lead)); }
			if (bBoss) { Put(Here, Boss, GloamForecast::FoeRow(BossKind), true); }
			if (Taken != EGloamRoad::None) { Put(Here, Road, FName(*StaticEnum<EGloamRoad>()->GetNameStringByValue(GloamIndex(Taken)))); }
			// Tables that later rounds put into the forecast.
			for (const GloamSeen::FFact& Fact : Said)
			{
				if (!Lists().Contains(Fact.List)) { Here.Facts.Add(Fact); }
			}
			if (Setup.bBuild)
			{
				Here.Plan = bBoss ? 0u : Print(Layout) | 1u;
				for (const FName& Middle : Middles) { Put(Here, GloamForecast::Room, Middle); }
				const uint64 Sets = How == EHow::RoundFour ? GloamLayouts::SetsOf(Layout) : 0;
				for (int32 Set = GloamIndex(EGloamRoomSet::Whale); Set < GloamCount<EGloamRoomSet>(); ++Set)
				{
					if ((Sets >> Set & 1u) != 0) { Put(Here, GloamForecast::Room, GloamForecast::RoomRow(static_cast<EGloamRoomSet>(Set))); }
				}
			}
			if (bBoss && Floor < Setup.Floors) { Hero.BossesFelled++; }
		}
	}
	return Out;
}

FString GloamWalks::Report(int32 Heroes, int32 Floors, bool bBuild)
{
	FSetup Setup;
	Setup.Heroes = FMath::Clamp(Heroes, 2, 2000);
	Setup.Floors = FMath::Clamp(Floors, 2, 100);
	Setup.bBuild = bBuild;
	const TArray<GloamVariety::FWalk> Bare = Walk(EHow::Plain, Setup);
	FString Out;
	const struct { EHow How; const TCHAR* Name; } All[] = { { EHow::RoundFour, TEXT("Round four") }, { EHow::Book, TEXT("The book, 5-A2") }, { EHow::Roads, TEXT("Roads, 8-A6") } };
	for (const auto& One : All)
	{
		const TArray<GloamVariety::FWalk> Walks = Walk(One.How, Setup);
		const FTruth Was = LastTruth();
		const GloamVariety::FPairs Pairs = GloamVariety::SharedByPairs(Walks, Lists());
		Out += FString::Printf(TEXT("---- %s: %d heroes, %d floors\n"), One.Name, Setup.Heroes, Setup.Floors);
		Out += FString::Printf(TEXT("same face twice %d, same first five floors %d, same plan %d. Two walks share %.1f%% (%.1f%% to %.1f%%)\n"),
			GloamVariety::SameFace(Walks, Face()), GloamVariety::SameStart(Walks, Face(), 5), GloamVariety::SamePlans(Walks), Pairs.Average * 100.f, Pairs.Least * 100.f, Pairs.Most * 100.f);
		if (Was.Picks > 0) { Out += FString::Printf(TEXT("choosing took %.2f ms each, %.2f ms at worst. Forecasts that were wrong: %d events, %d rooms of %d floors\n"),
			Was.PickSeconds * 1000.0 / Was.Picks, Was.WorstPick * 1000.0, Was.WrongEvents, Was.WrongRooms, Was.Floors); }
		Out += GloamVariety::Table(Walks, Bare);
	}
	return Out;
}
