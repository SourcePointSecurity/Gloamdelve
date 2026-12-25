// What there is to notice (6-F5): which subjects a room, a hero, a floor and an answer have. Pure.
#include "Rules/GloamNotice.h"

namespace GloamNoticeNowLocal
{
	struct FRow { const TCHAR* Middle; const TCHAR* Subject; };
	// The middles of GloamRecipes. What is not here is a room like any other and nobody says a word about it.
	const FRow Rooms[] = {
		{ TEXT("Statues"), TEXT("Room.Statues") }, { TEXT("Shelves"), TEXT("Room.Books") }, { TEXT("BookTowers"), TEXT("Room.Books") },
		{ TEXT("Maze"), TEXT("Room.Maze") }, { TEXT("Machine"), TEXT("Room.Machine") }, { TEXT("GearHall"), TEXT("Room.Machine") },
		{ TEXT("Furnace"), TEXT("Room.Machine") }, { TEXT("PumpHall"), TEXT("Room.Machine") }, { TEXT("ValveRoom"), TEXT("Room.Machine") },
		{ TEXT("Bridge"), TEXT("Room.Bridge") }, { TEXT("RopeBridge"), TEXT("Room.Bridge") }, { TEXT("Shrine"), TEXT("Room.Chapel") },
		{ TEXT("CandleChapel"), TEXT("Room.Chapel") }, { TEXT("Nest"), TEXT("Room.Nest") }, { TEXT("Pool"), TEXT("Room.Pool") },
		{ TEXT("DreamPool"), TEXT("Room.Pool") }, { TEXT("SluiceGate"), TEXT("Room.Pool") }, { TEXT("EelRace"), TEXT("Room.Pool") },
		{ TEXT("Store"), TEXT("Room.Store") }, { TEXT("BarrelRun"), TEXT("Room.Store") }, { TEXT("OilStore"), TEXT("Room.Store") },
		{ TEXT("DiveStore"), TEXT("Room.Store") }, { TEXT("GrainSilo"), TEXT("Room.Store") }, { TEXT("Whale"), TEXT("Room.Whale") },
		{ TEXT("TiltRaft"), TEXT("Room.Raft") }, { TEXT("Lift"), TEXT("Room.Lift") }, { TEXT("StackedCages"), TEXT("Room.Lift") }, { TEXT("RockingCrane"), TEXT("Room.Lift") },
		{ TEXT("Theatre"), TEXT("Room.Theatre") }, { TEXT("Fountain"), TEXT("Room.Fountain") }, { TEXT("OrganLoft"), TEXT("Room.Organ") },
		{ TEXT("TinOrchestra"), TEXT("Room.Organ") }, { TEXT("PressRoom"), TEXT("Room.Press") }, { TEXT("InkVats"), TEXT("Room.Press") },
		{ TEXT("GlobeRoom"), TEXT("Room.Globe") }, { TEXT("AnchorYard"), TEXT("Room.Anchors") }, { TEXT("Slipway"), TEXT("Room.Ferry") },
		{ TEXT("DryDock"), TEXT("Room.Ferry") }, { TEXT("ChandelierHall"), TEXT("Room.Chandelier") }, { TEXT("VoltBath"), TEXT("Room.Volt") },
		{ TEXT("IceHouse"), TEXT("Room.Ice") }, { TEXT("FrozenFountain"), TEXT("Room.Ice") }, { TEXT("LanternWalk"), TEXT("Room.Lanterns") },
		{ TEXT("TurnLight"), TEXT("Room.Lanterns") }, { TEXT("MirrorHall"), TEXT("Room.Mirror") }, { TEXT("Carousel"), TEXT("Room.Carousel") },
		{ TEXT("ClockTower"), TEXT("Room.Clock") }, { TEXT("FlowerClock"), TEXT("Room.Clock") }, { TEXT("PostTubes"), TEXT("Room.Post") },
		{ TEXT("SleepingHeart"), TEXT("Room.Heart") }, { TEXT("SwallowedFerry"), TEXT("Room.Ferry") }, { TEXT("StrandedShip"), TEXT("Room.Ferry") },
		{ TEXT("GreatFan"), TEXT("Room.Fan") }, { TEXT("WindingStair"), TEXT("Room.Stair") }, { TEXT("LadderWell"), TEXT("Room.Stair") },
		{ TEXT("Hole"), TEXT("Room.Hole") }, { TEXT("WellMouth"), TEXT("Room.Hole") }, { TEXT("GreatScale"), TEXT("Room.Scale") },
		{ TEXT("BellFoundry"), TEXT("Room.Bells") }, { TEXT("NetYard"), TEXT("Room.Nets") }, { TEXT("Skylight"), TEXT("Room.Sky") },
		{ TEXT("LoomHall"), TEXT("Room.Loom") }, { TEXT("LongTable"), TEXT("Room.Table") }, { TEXT("WaxWorks"), TEXT("Room.Wax") },
		{ TEXT("SaltMill"), TEXT("Room.Salt") }, { TEXT("SaltPans"), TEXT("Room.Salt") }, { TEXT("DigSite"), TEXT("Room.Dig") },
		{ TEXT("RootStair"), TEXT("Room.Root") }, { TEXT("Row"), TEXT("Room.Pillars") }, { TEXT("Ring"), TEXT("Room.Pillars") },
		{ TEXT("Colonnade"), TEXT("Room.Pillars") }, { TEXT("Bare"), TEXT("Room.Bare") },
	};
}

FName GloamNotice::OfRoom(FName Middle)
{
	static const TMap<FName, FName> Known = []()
	{
		TMap<FName, FName> Out;
		for (const GloamNoticeNowLocal::FRow& Each : GloamNoticeNowLocal::Rooms) { Out.Add(FName(Each.Middle), FName(Each.Subject)); }
		return Out;
	}();
	const FName* Found = Middle.IsNone() ? nullptr : Known.Find(Middle);
	return Found ? *Found : FName();
}

FName GloamNotice::OfHabit(FName Habit) { return Habit.IsNone() ? FName() : FName(*(FString(TEXT("Habit.")) + Habit.ToString())); }
FName GloamNotice::OfScar(FName Scar) { return Scar.IsNone() ? FName() : FName(*(FString(TEXT("Scar.")) + Scar.ToString())); }

TArray<FName> GloamNotice::OfFloor(const FGloamFloorInfo& Info)
{
	static const FName Dark(TEXT("Floor.Dark")), Rain(TEXT("Floor.Rain")), Storm(TEXT("Floor.Storm")), Fog(TEXT("Floor.Fog")), Sun(TEXT("Floor.Sun")), Snow(TEXT("Floor.Snow")),
		Flooded(TEXT("Floor.Flooded")), Barge(TEXT("Floor.Barge")), Falling(TEXT("Floor.Falling")), Boss(TEXT("Floor.Boss")), Omen(TEXT("Floor.Omen")), Tide(TEXT("Floor.Tide"));
	TArray<FName> Out;
	if (Info.IsMooring()) { return Out; }
	if (Info.Below.Journey == EGloamJourney::Barge) { Out.Add(Barge); }
	if (Info.Below.Journey == EGloamJourney::Falling) { Out.Add(Falling); }
	if (Info.bBossFloor) { Out.Add(Boss); }
	switch (Info.Below.Weather)
	{
	case EGloamWeather::Rain:   Out.Add(Rain); break;
	case EGloamWeather::Storm:
	case EGloamWeather::Wind:   Out.Add(Storm); break;
	case EGloamWeather::Fog:    Out.Add(Fog); break;
	case EGloamWeather::HotSun: Out.Add(Sun); break;
	case EGloamWeather::Snow:   Out.Add(Snow); break;
	default: break;
	}
	if (Info.Below.Watch == EGloamWatch::Rising) { Out.Add(Tide); }
	if (Info.Below.Watch == EGloamWatch::Dark || Info.HasOmen(EGloamOmen::LongNight) || Info.HasOmen(EGloamOmen::HungryDark)) { Out.Add(Dark); }
	if (Info.HasOmen(EGloamOmen::FloodedFloor) || Info.Below.SunkLevel != INDEX_NONE) { Out.Add(Flooded); }
	for (const EGloamOmen Each : Info.Omens)
	{
		// The three of above have words of their own.
		if (Each != EGloamOmen::None && Each != EGloamOmen::LongNight && Each != EGloamOmen::HungryDark && Each != EGloamOmen::FloodedFloor) { Out.AddUnique(Omen); }
	}
	return Out;
}

FName GloamNotice::OfAnswer(const FSaid& Said)
{
	// The strongest thing in it: what was done, then what it cost, then what it brought.
	if (Said.bFight) { return TEXT("Answer.Fight"); }
	if (Said.Health > 0) { return TEXT("Answer.Blood"); }
	if (Said.Tonics > 0) { return TEXT("Answer.Gave"); }
	if (Said.Filings > 0) { return TEXT("Answer.Paid"); }
	if (Said.bTrade) { return TEXT("Answer.Trade"); }
	if (Said.bGains) { return TEXT("Answer.Took"); }
	if (Said.bKind) { return TEXT("Answer.Kind"); }
	if (Said.bLater) { return TEXT("Answer.Later"); }
	return TEXT("Answer");
}

void GloamNotice::FNow::Hold(const TArray<FName>& What)
{
	for (const FName Each : Held) { if (!What.Contains(Each)) { Fresh.Remove(Each); } }
	Held.Reset();
	for (const FName Each : What)
	{
		if (Each.IsNone() || Held.Contains(Each)) { continue; }
		Held.Add(Each);
		Fresh.Add(Each, -1.f);
	}
}
