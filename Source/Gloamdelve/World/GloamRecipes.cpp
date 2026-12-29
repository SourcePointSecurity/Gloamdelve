#include "GloamRecipes.h"
#include "Rules/GloamAtlas.h"

#include "GloamFlowGrid.h"
#include "GloamSetPieces.h"
#if __has_include("Rules/GloamDice.h")
#include "Rules/GloamDice.h"
#define GLOAM_HAS_DICE 1
#else
#define GLOAM_HAS_DICE 0
#endif

namespace GloamRecipesLocal
{
	using namespace GloamTag;

	constexpr FGloamBiomeMask AtHalls = 1, AtKelp = 2, AtBoiler = 4, AtReef = 8, AtStar = 16, AtInk = 32, AtFrost = 64, AtTown = 128, AtMaw = 256, Everywhere = FGloamBiomeMask::Full();
	constexpr EGloamRoomPart Mid = EGloamRoomPart::Middle, Edg = EGloamRoomPart::Edge, Gro = EGloamRoomPart::Ground, Sta = EGloamRoomPart::State, Who = EGloamRoomPart::Meet;

	// Id, place, share, tags, loud, least cells, takes the middle, regions, from floor, least side, machine, way, chasm.
	const FGloamRecipeRow AllRows[] =
	{
		// ---- The middle. First the thirty-six of rounds one to three. Regions and cells of those from Whale on are asked of GloamLayouts.
		{ TEXT("Statues"),        Mid, 3, 0,                          false,  9 },
		{ TEXT("Shelves"),        Mid, 2, Paper | Whole | Wood,       false, 20, true },
		{ TEXT("Row"),            Mid, 3, Metal | Walls,              false,  9 },
		{ TEXT("Maze"),           Mid, 3, Whole,                      false, 20, true },
		{ TEXT("Ring"),           Mid, 3, 0,                          false, 21, true },
		{ TEXT("Machine"),        Mid, 3, Metal,                      false, 14, true },
		{ TEXT("Bridge"),         Mid, 6, Drop | Whole,               false, 21, true, Everywhere, 1, 0, false, false, true },
		{ TEXT("Shrine"),         Mid, 1, People,                     false,  9, true },
		{ TEXT("Nest"),           Mid, 3, Beasts | Loose,             false,  9 },
		{ TEXT("Pool"),           Mid, 3, Water,                      false, 14, true },
		{ TEXT("Colonnade"),      Mid, 3, Whole,                      false, 20 },
		{ TEXT("Store"),          Mid, 3, Wood | Small,               false,  4 },
		{ TEXT("Whale"),          Mid, 4, Beasts,                     false, 26, true },
		{ TEXT("TiltRaft"),       Mid, 3, Water | Path | Whole,       true,  21, true },
		{ TEXT("Lift"),           Mid, 3, Metal | Drop,               true,  21, true },
		{ TEXT("TurnLight"),      Mid, 3, Light | Metal,              true,  21, true },
		{ TEXT("Theatre"),        Mid, 4, Cloth | Hangs | Whole | People, true, 30, true },
		{ TEXT("FrozenFountain"), Mid, 4, Cold,                       false, 16, true },
		{ TEXT("Fountain"),       Mid, 3, Water,                      false, 16, true },
		{ TEXT("OrganLoft"),      Mid, 3, Walls | People | Metal,     false, 14 },
		{ TEXT("GearHall"),       Mid, 3, Metal | Steam | Walls,      true,  14 },
		{ TEXT("BookTowers"),     Mid, 3, Paper,                      true,  14, true },
		{ TEXT("PressRoom"),      Mid, 3, Paper | Metal | Steam,      true,  16, true },
		{ TEXT("PumpHall"),       Mid, 3, Metal | Steam,              true,  16, true },
		{ TEXT("InkVats"),        Mid, 3, Paper,                      true,  14, true },
		{ TEXT("GlobeRoom"),      Mid, 3, People | Fine,              false, 14, true },
		{ TEXT("DiveStore"),      Mid, 3, Walls | Metal | People,     false,  9 },
		{ TEXT("AnchorYard"),     Mid, 3, Metal,                      false, 14, true },
		{ TEXT("ChandelierHall"), Mid, 3, Hangs | Glass,              true,  20, true },
		{ TEXT("BarrelRun"),      Mid, 3, Wood | Path,                true,  14, true },
		{ TEXT("OilStore"),       Mid, 3, Oil | Fire,                 true,  12, true },
		{ TEXT("VoltBath"),       Mid, 3, Water | Volt,               true,  14, true },
		{ TEXT("ValveRoom"),      Mid, 3, Steam | Metal,              true,  12, true },
		{ TEXT("IceHouse"),       Mid, 4, Cold,                       false, 12, true },
		{ TEXT("LanternWalk"),    Mid, 3, Light | People,             false,  9 },
		{ TEXT("MirrorHall"),     Mid, 3, Glass | Walls | Fine,       false, 14 },
		// ---- The eight of round four, each at home in one region.
		{ TEXT("Carousel"),       Mid, 5, Path | People,              true,  16, true },
		{ TEXT("ClockTower"),     Mid, 5, People | Metal,             false, 16, true },
		{ TEXT("PostTubes"),      Mid, 5, Walls | Metal,              false, 14 },
		{ TEXT("TinOrchestra"),   Mid, 5, People | Metal | Noise,     true,  16, true },
		{ TEXT("SleepingHeart"),  Mid, 5, Beasts,                     true,  16, true },
		{ TEXT("NerveHarp"),      Mid, 5, Walls,                      false, 14 },
		{ TEXT("SwallowedFerry"), Mid, 5, Wood,                       false, 20, true },
		{ TEXT("DreamPool"),      Mid, 5, Water | Fine,               false, 16, true },
		// ---- The twenty-four of this round. Numbers and behaviour: GloamPieceRules.
		{ TEXT("SluiceGate"),     Mid, 8, Metal | Water,              true,  14, true,  Everywhere, 6, 3, true },
		{ TEXT("Furnace"),        Mid, 8, Fire | Metal,               true,  14, true,  Everywhere, 6, 3, true },
		{ TEXT("GreatFan"),       Mid, 8, Metal | Path,               true,  14, true,  Everywhere, 6, 3, true },
		{ TEXT("WindingStair"),   Mid, 6, Metal,                      false, 12, true,  Everywhere, 3, 3, false, true },
		{ TEXT("LadderWell"),     Mid, 6, Metal | Drop,               false, 12, true,  Everywhere, 3, 3, false, true },
		{ TEXT("Hole"),           Mid, 6, Drop | Ruin,                false, 12, true,  Everywhere, 3, 3, false, true },
		{ TEXT("GreatScale"),     Mid, 3, Metal | Path,               true,  16, true,  AtHalls | AtBoiler | AtStar | AtInk | AtTown | AtMaw, 3, 4 },
		{ TEXT("Slipway"),        Mid, 3, Wood | Path | Whole,        true,  18, true,  AtHalls | AtKelp | AtReef | AtFrost | AtTown | AtMaw, 2, 5 },
		{ TEXT("BellFoundry"),    Mid, 3, Fire | Metal | Path,        true,  16, true,  AtHalls | AtBoiler | AtStar | AtTown, 4, 4 },
		{ TEXT("RockingCrane"),   Mid, 3, Metal | Path,               true,  18, true,  AtHalls | AtKelp | AtBoiler | AtReef | AtFrost | AtTown, 3, 4 },
		{ TEXT("NetYard"),        Mid, 3, Hangs | Cloth,              true,  14, true,  AtHalls | AtKelp | AtReef | AtFrost | AtTown | AtMaw, 2, 3 },
		{ TEXT("RopeBridge"),     Mid, 6, Drop | Whole | Wood,        true,  21, true,  Everywhere, 3, 0, false, false, true },
		{ TEXT("GrainSilo"),      Mid, 3, Loose | Wood,               true,  12, true,  AtHalls | AtBoiler | AtInk | AtFrost | AtTown, 1, 3 },
		{ TEXT("Skylight"),       Mid, 3, Light | Glass | Hangs,      true,  12, true,  AtHalls | AtKelp | AtReef | AtStar | AtInk | AtFrost | AtTown, 3, 3 },
		{ TEXT("StackedCages"),   Mid, 3, Beasts | Metal | Noise,     true,  14, true,  Everywhere, 4, 3 },
		{ TEXT("DryDock"),        Mid, 3, Water | Whole,              true,  18, true,  AtHalls | AtKelp | AtReef | AtFrost | AtTown | AtMaw, 3, 4 },
		{ TEXT("EelRace"),        Mid, 3, Water | Volt | Path,        true,  18, true,  AtHalls | AtKelp | AtReef | AtStar | AtMaw, 4, 4 },
		{ TEXT("LoomHall"),       Mid, 3, Cloth | Hangs | Wood | People, true, 16, true, AtHalls | AtInk | AtStar | AtTown, 3, 4 },
		{ TEXT("FlowerClock"),    Mid, 3, Plant | Fine,               false, 12, true,  AtHalls | AtKelp | AtReef | AtStar | AtTown | AtMaw, 1, 3 },
		{ TEXT("KiteLoft"),       Mid, 3, Cloth | Path | Fine,        false, 14, true,  AtHalls | AtReef | AtStar | AtInk | AtFrost | AtTown, 2, 3 },
		{ TEXT("LongTable"),      Mid, 3, Wood | Path | People,       false, 12, true,  AtHalls | AtInk | AtStar | AtFrost | AtTown, 1, 3 },
		{ TEXT("WaxWorks"),       Mid, 3, Paper | Fine | People,      false, 14, true,  AtHalls | AtInk | AtStar | AtTown | AtMaw, 5, 3 },
		{ TEXT("EchoDome"),       Mid, 3, Fine,                       false, 14, true,  AtHalls | AtKelp | AtReef | AtStar | AtMaw, 4, 3 },
		{ TEXT("CandleChapel"),   Mid, 3, Fire | Light | People,      true,  16, true,  AtHalls | AtInk | AtReef | AtTown | AtMaw, 3, 4 },
		{ TEXT("Bare"),           Mid, 0, GloamTag::Bare,             false,  4 },
		// ---- Of the Salt Stair and the Rootwell. Regions and cells are asked of GloamLayouts. They stand last: every row of the middle
		// takes a number, and so nobody else gets another one.
		{ TEXT("StrandedShip"),   Mid, 5, Wood | Path | Whole,        false, 24, true },
		{ TEXT("SaltMill"),       Mid, 5, Metal | Wood,               false, 14, true },
		{ TEXT("SaltPans"),       Mid, 5, Water | People,             false, 16, true },
		{ TEXT("DigSite"),        Mid, 5, Loose | People,             false, 14, true },
		{ TEXT("RootStair"),      Mid, 5, Wood | Plant,               false, 16, true },
		{ TEXT("WellMouth"),      Mid, 5, Water | Plant,              false, 16, true },
		{ TEXT("SapPress"),       Mid, 5, Metal | Plant,              false, 14, true },

		// ---- The edge: eight ways to furnish walls.
		{ TEXT("Workshop"),       Edg, 13, People | Metal },
		{ TEXT("Gallery"),        Edg, 14, People | Fine },
		{ TEXT("Forsaken"),       Edg, 13, Ruin },
		{ TEXT("Stores"),         Edg, 13, Wood },
		{ TEXT("Benches"),        Edg, 13, People | Wood },
		{ TEXT("Candles"),        Edg, 11, Fire | Light },
		{ TEXT("Pipes"),          Edg, 12, Metal | Steam },
		{ TEXT("Planters"),       Edg, 11, Plant },

		// ---- The ground.
		{ TEXT("Dry"),            Gro, 32, 0 },
		{ TEXT("Wet"),            Gro, 14, Water },
		{ TEXT("Oily"),           Gro, 10, Oil,                       true },
		{ TEXT("Sand"),           Gro, 12, Loose },
		{ TEXT("Icy"),            Gro,  9, Cold | Slip,               true },
		{ TEXT("Grass"),          Gro, 12, Plant },
		{ TEXT("Broken"),         Gro, 11, Ruin | Glass },

		// ---- The state.
		{ TEXT("Fresh"),          Sta, 32, 0 },
		{ TEXT("Wrecked"),        Sta, 16, Ruin },
		{ TEXT("Burnt"),          Sta, 14, Ash | Ruin | Loose },
		{ TEXT("Flooded"),        Sta, 13, Water,                     true },
		{ TEXT("Overgrown"),      Sta, 13, Plant | Ruin },
		{ TEXT("Barred"),         Sta, 12, Shut,                      true },

		// ---- Who is there. Numbers and behaviour: GloamMeetRules, which reads its shares from here.
		{ TEXT("Asleep"),         Who, 25, Lies },
		{ TEXT("AtWork"),         Who, 15, People },
		{ TEXT("Patrol"),         Who, 15, Walks },
		{ TEXT("Feeding"),        Who, 10, Beasts },
		{ TEXT("Quarrel"),        Who, 10, Noise,                     true },
		{ TEXT("InWait"),         Who, 10, Lies | Mark },
		{ TEXT("Guarding"),       Who, 10, 0 },
		{ TEXT("Fleeing"),        Who,  5, Walks | Noise,             true },
	};

	const FGloamRecipeRule AllRules[] =
	{
		// ---- Middle and state.
		{ Mid, Fire,           Sta, Water,  TEXT("no fire in a flooded room") },
		{ Mid, Paper,          Sta, Water,  TEXT("books, ink and wax would be pulp") },
		{ Mid, Paper,          Sta, Ash,    TEXT("they would have burned first") },
		{ Mid, Cloth,          Sta, Ash,    TEXT("nets and curtains would have burned first") },
		{ Mid, Plant,          Sta, Ash,    TEXT("nothing would grow there yet") },
		{ Mid, Oil,            Sta, Ash,    TEXT("the oil would be gone") },
		{ Mid, Cold,           Sta, Ash,    TEXT("ice does not outlast a fire") },
		{ Mid, Water,          Sta, Ash,    TEXT("nothing burns in a pool") },
		{ Mid, Water,          Sta, Water,  TEXT("there is water already, and one could not tell the two apart") },
		{ Mid, Oil,            Sta, Water,  TEXT("the barrels would float away") },
		{ Mid, Drop,           Sta, Water,  TEXT("the water would run off through the gap") },
		{ Mid, Hangs,          Sta, Water,  TEXT("its mark could not be seen on the water") },
		{ Mid, Path,           Sta, Shut,   TEXT("barricades would stand in its way") },
		{ Mid, Whole,          Sta, Shut,   TEXT("there is no floor left for barricades") },
		{ Mid, Walls,          Sta, Shut,   TEXT("the walls are taken") },
		{ Mid, Fine,           Sta, Ruin,   TEXT("it would not have survived that") },
		{ Mid, Light,          Sta, Ash,    TEXT("the light would be broken") },
		{ Mid, Loose,          Sta, Water,  TEXT("the heap would be mud") },
		{ Mid, Fire,           Sta, Plant,  TEXT("whoever tends a fire keeps the green away") },
		{ Mid, Steam,          Sta, Water,  TEXT("steam and water together hide the floor") },
		{ Mid, Bare,           Sta, Shut,   TEXT("the empty room stays empty") },
		{ Mid, Bare,           Sta, Ruin,   TEXT("the empty room stays empty") },
		{ Mid, Small,          Sta, Shut | Water, TEXT("a closet has no room for that") },
		// ---- Middle and ground.
		{ Mid, Fire,           Gro, Water,  TEXT("no fire on wet ground") },
		{ Mid, Fire,           Gro, Oil,    TEXT("the room would burn before anybody came") },
		{ Mid, Fire,           Gro, Cold,   TEXT("the ice would have melted") },
		{ Mid, Fire,           Gro, Plant,  TEXT("dry grass beside a fire would be ash") },
		{ Mid, Water,          Gro, Oil,    TEXT("it would swim on the pool, not lie on the floor") },
		{ Mid, Water,          Gro, Loose,  TEXT("sand in the water cannot be seen") },
		{ Mid, Water,          Gro, Water,  TEXT("it is wet as it is") },
		{ Mid, Water,          Gro, Plant,  TEXT("grass does not stand in a pool") },
		{ Mid, Water,          Gro, Ruin,   TEXT("shards under water cannot be seen") },
		{ Mid, Water,          Gro, Cold,   TEXT("the pool would be frozen as well") },
		{ Mid, Volt,           Gro, Oil,    TEXT("a spark would light it") },
		{ Mid, Steam,          Gro, Cold,   TEXT("steam melts ice") },
		{ Mid, Steam,          Gro, Oil,    TEXT("steam would wash it away") },
		{ Mid, Cold,           Gro, Plant,  TEXT("no grass beside ice") },
		{ Mid, Cold,           Gro, Oil,    TEXT("two kinds of slippery cannot be told apart") },
		{ Mid, Oil,            Gro, Cold,   TEXT("two kinds of slippery cannot be told apart") },
		{ Mid, Hangs,          Gro, Oil | Ruin, TEXT("its mark must be seen on a plain floor") },
		{ Mid, Path,           Gro, Cold,   TEXT("nobody could leave its way in time on ice") },
		{ Mid, Drop,           Gro, Cold | Oil, TEXT("no slipping beside a gap") },
		{ Mid, Light,          Gro, Oil,    TEXT("the lamp would light it") },
		{ Mid, Paper,          Gro, Water,  TEXT("paper is kept dry") },
		{ Mid, Plant,          Gro, Oil | Cold, TEXT("nothing grows there") },
		{ Mid, Bare,           Gro, Oil | Cold, TEXT("the empty room stays quiet") },
		{ Mid, Small,          Gro, Oil | Cold, TEXT("a closet has no room for that") },
		// ---- Middle and edge.
		{ Mid, Paper,          Edg, Fire,   TEXT("nobody puts candles beside paper") },
		{ Mid, Oil,            Edg, Fire,   TEXT("nobody puts candles beside oil") },
		{ Mid, Cold,           Edg, Fire | Steam, TEXT("it would melt") },
		{ Mid, Cold,           Edg, Plant,  TEXT("the plants would freeze") },
		{ Mid, Cloth,          Edg, Fire,   TEXT("nobody puts candles under nets and curtains") },
		{ Mid, Fire,           Edg, Plant,  TEXT("the plants would wither") },
		{ Mid, Light,          Edg, Light,  TEXT("one light at a time, or neither is seen") },
		{ Mid, Fine,           Edg, Ruin,   TEXT("somebody still looks after it") },
		{ Mid, Steam,          Edg, Fine,   TEXT("steam spoils what is on show") },
		// ---- Middle and who is there.
		{ Mid, Whole,          Who, Walks,  TEXT("a group cannot walk through it") },
		{ Mid, Drop,           Who, Walks,  TEXT("nobody runs along a gap") },
		{ Mid, Noise,          Who, Lies,   TEXT("nobody sleeps or hides beside that noise") },
		{ Mid, Water,          Who, Lies,   TEXT("nobody lies down in water") },
		{ Mid, Fire,           Who, Mark,   TEXT("the sign would be lost in the glare") },
		{ Mid, Small,          Who, Walks | Noise, TEXT("a closet has no room for that") },
		{ Mid, Bare,           Who, Noise,  TEXT("the empty room stays quiet") },
		{ Mid, Light,          Who, Mark,   TEXT("nobody hides beside a lamp") },
		{ Mid, Beasts,         Who, People, TEXT("nobody works where animals live") },
		// ---- State and ground.
		{ Sta, Water,          Gro, Water,  TEXT("it is wet as it is") },
		{ Sta, Water,          Gro, Oil | Cold | Loose | Plant | Ruin, TEXT("under water none of it can be seen") },
		{ Sta, Ash,            Gro, Oil,    TEXT("the oil would have burned") },
		{ Sta, Ash,            Gro, Water | Cold | Plant, TEXT("nothing of that is left after a fire") },
		{ Sta, Plant,          Gro, Cold | Oil, TEXT("nothing grows there") },
		{ Sta, Shut,           Gro, Cold,   TEXT("nobody could leave the narrow way in time on ice") },
		// ---- State and edge.
		{ Sta, Water,          Edg, Fire,   TEXT("the candles would be out") },
		{ Sta, Water,          Edg, People, TEXT("nobody would have stayed") },
		{ Sta, Ash,            Edg, Fire | Fine | Wood | Plant, TEXT("it would have burned") },
		{ Sta, Ruin,           Edg, Fine,   TEXT("nothing is left on show in a ruin") },
		{ Sta, Plant,          Edg, Plant,  TEXT("one kind of green is enough") },
		// ---- State and who is there.
		{ Sta, Water,          Who, Lies | Beasts, TEXT("nobody sleeps, hides or eats in water") },
		{ Sta, Shut,           Who, Walks,  TEXT("nobody walks through a barred room") },
		{ Sta, Ash | Water,    Who, People, TEXT("there is nothing left to work at") },
		// ---- Ground and edge.
		{ Gro, Oil,            Edg, Fire,   TEXT("the candles would light it") },
		{ Gro, Cold,           Edg, Fire | Steam, TEXT("it would melt") },
		{ Gro, Cold,           Edg, Plant,  TEXT("the plants would freeze") },
		{ Gro, Plant,          Edg, Plant,  TEXT("one kind of green is enough") },
		// ---- Ground and who is there.
		{ Gro, Cold | Oil,     Who, Walks,  TEXT("nobody chooses that way") },
		{ Gro, Oil | Water | Ruin, Who, Lies, TEXT("nobody lies down in that") },
		// ---- Edge and who is there.
		{ Edg, Light,          Who, Mark,   TEXT("nobody hides beside candles") },
	};

	FGloamBiomeMask BitOf(EGloamBiome Biome) { return Biome == EGloamBiome::Count ? Everywhere : GloamAtlas::Mask(Biome); }

	// The middle cell and the eight around it.
	bool HasRoomAround(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (int32 DY = -1; DY <= 1; ++DY) { for (int32 DX = -1; DX <= 1; ++DX) { if (!Layout.IsOpen(C + FIntPoint(DX, DY))) { return false; } } }
		return true;
	}

	// Unbroken cells through the middle, along the shorter of the two ways.
	int32 SideOf(const FGloamRoom& Room)
	{
		auto Run = [&Room](const FIntPoint& Step)
		{
			int32 Count = 1;
			for (FIntPoint C = Room.Centre + Step; Room.Cells.Contains(C); C += Step) { ++Count; }
			for (FIntPoint C = Room.Centre - Step; Room.Cells.Contains(C); C -= Step) { ++Count; }
			return Count;
		};
		return FMath::Min(Run(FIntPoint(1, 0)), Run(FIntPoint(0, 1)));
	}

	int32 LongSideOf(const FGloamRoom& Room)
	{
		FIntPoint Low = Room.Centre;
		FIntPoint High = Room.Centre;
		while (Room.Cells.Contains(FIntPoint(Low.X - 1, Room.Centre.Y))) { --Low.X; }
		while (Room.Cells.Contains(FIntPoint(High.X + 1, Room.Centre.Y))) { ++High.X; }
		while (Room.Cells.Contains(FIntPoint(Room.Centre.X, Low.Y - 1))) { --Low.Y; }
		while (Room.Cells.Contains(FIntPoint(Room.Centre.X, High.Y + 1))) { ++High.Y; }
		return FMath::Max(High.X - Low.X, High.Y - Low.Y) + 1;
	}

	const TMap<FName, EGloamRoomSet>& SetsByName()
	{
		static const TMap<FName, EGloamRoomSet> Map = []()
		{
			TMap<FName, EGloamRoomSet> Made;
			for (int32 Index = 1; Index < static_cast<int32>(EGloamRoomSet::Count); ++Index)
			{
				Made.Add(FName(GloamLayouts::SetName(static_cast<EGloamRoomSet>(Index))), static_cast<EGloamRoomSet>(Index));
			}
			return Made;
		}();
		return Map;
	}

	bool FitsWith(const FGloamRecipeRow& Row, const FGloamRoomRecipe& Recipe, int32 Loud)
	{
		if (Row.bLoud && Loud >= GloamRecipes::MostLoud) { return false; }
		for (int32 Place = 0; Place < static_cast<int32>(EGloamRoomPart::Count); ++Place)
		{
			const FGloamRecipeRow* Other = GloamRecipes::Find(static_cast<EGloamRoomPart>(Place), Recipe.Parts[Place]);
			if (Other && GloamRecipes::Quarrel(Row, *Other)) { return false; }
		}
		return true;
	}

	// Fills one place of all rooms. Single throws would give the entries with many rules far less than their share, so each entry gets
	// its number of rooms first, those with the fewest possible rooms before the others. What is left over is thrown for.
	void FillPlace(EGloamRoomPart Place, const FGloamLayout& Layout, TArray<FGloamRoomRecipe>& Recipes, FName Wanted, FRandomStream& Dice)
	{
		TArray<int32> Open;
		for (int32 Room = 0; Room < Recipes.Num(); ++Room)
		{
			if ((Layout.Style == EGloamFloorStyle::Arena && Room == 0) || (Place == EGloamRoomPart::Meet && Room == Layout.StartRoom)) { continue; }
			const FGloamRecipeRow* Row = Wanted.IsNone() ? nullptr : GloamRecipes::Find(Place, Wanted);
			if (Row && FitsWith(*Row, Recipes[Room], GloamRecipes::CountLoud(Recipes[Room]))) { Recipes[Room].Put(Place, Wanted); continue; }
			Open.Add(Room);
		}
		for (int32 Index = Open.Num() - 1; Index > 0; --Index) { Open.Swap(Index, Dice.RandRange(0, Index)); }

		struct FWant { const FGloamRecipeRow* Row; int32 Count; int32 May; };
		TArray<FWant> Wants;
		int32 Sum = 0;
		for (const FGloamRecipeRow& Row : AllRows) { Sum += Row.Place == Place ? Row.Share : 0; }
		const int32 Rooms = Open.Num();
		for (const FGloamRecipeRow& Row : AllRows)
		{
			if (Row.Place != Place || Row.Share <= 0) { continue; }
			FWant One{ &Row, FMath::FloorToInt32(static_cast<float>(Rooms * Row.Share) / Sum + Dice.FRand()), 0 };
			for (const int32 Room : Open) { One.May += FitsWith(Row, Recipes[Room], GloamRecipes::CountLoud(Recipes[Room])) ? 1 : 0; }
			Wants.Add(One);
		}
		Wants.StableSort([](const FWant& A, const FWant& B) { return A.May - A.Count < B.May - B.Count; });
		for (const FWant& One : Wants)
		{
			int32 Left = One.Count;
			for (int32 Index = Open.Num() - 1; Index >= 0 && Left > 0; --Index)
			{
				FGloamRoomRecipe& Recipe = Recipes[Open[Index]];
				if (!FitsWith(*One.Row, Recipe, GloamRecipes::CountLoud(Recipe))) { continue; }
				Recipe.Put(Place, FName(One.Row->Id));
				Open.RemoveAt(Index);
				--Left;
			}
		}
		// None of these stays empty: Dry, Fresh, Stores and Guarding are kept free of rules that could leave nothing. The test looks at that.
		for (const int32 Room : Open)
		{
			const int32 Loud = GloamRecipes::CountLoud(Recipes[Room]);
			int32 Total = 0;
			for (const FWant& One : Wants) { Total += FitsWith(*One.Row, Recipes[Room], Loud) ? One.Row->Share : 0; }
			int32 Left = Dice.RandRange(1, FMath::Max(1, Total));
			for (const FWant& One : Wants)
			{
				if (!FitsWith(*One.Row, Recipes[Room], Loud)) { continue; }
				Left -= One.Row->Share;
				if (Left <= 0) { Recipes[Room].Put(Place, FName(One.Row->Id)); break; }
			}
		}
	}
}

const TArray<FGloamRecipeRow>& GloamRecipes::Rows()
{
	static const TArray<FGloamRecipeRow> List(GloamRecipesLocal::AllRows, UE_ARRAY_COUNT(GloamRecipesLocal::AllRows));
	return List;
}

const TArray<FGloamRecipeRule>& GloamRecipes::Rules()
{
	static const TArray<FGloamRecipeRule> List(GloamRecipesLocal::AllRules, UE_ARRAY_COUNT(GloamRecipesLocal::AllRules));
	return List;
}

const FGloamRecipeRow* GloamRecipes::Find(EGloamRoomPart Place, FName Id)
{
	static const TMap<FName, int32> Map = []()
	{
		TMap<FName, int32> Made;
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(GloamRecipesLocal::AllRows); ++Index) { Made.Add(FName(GloamRecipesLocal::AllRows[Index].Id), Index); }
		return Made;
	}();
	const int32* Index = Id.IsNone() ? nullptr : Map.Find(Id);
	return Index && GloamRecipesLocal::AllRows[*Index].Place == Place ? &GloamRecipesLocal::AllRows[*Index] : nullptr;
}

const TCHAR* GloamRecipes::PlaceName(EGloamRoomPart Place)
{
	static const TCHAR* Names[] = { TEXT("Middle"), TEXT("Edge"), TEXT("Ground"), TEXT("State"), TEXT("Meet") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamRoomPart::Count), "One name for each place");
	return Place < EGloamRoomPart::Count ? Names[static_cast<int32>(Place)] : TEXT("?");
}

EGloamRoomSet GloamRecipes::SetOf(FName Middle)
{
	const EGloamRoomSet* Set = Middle.IsNone() ? nullptr : GloamRecipesLocal::SetsByName().Find(Middle);
	return Set ? *Set : EGloamRoomSet::None;
}

bool GloamRecipes::IsPiece(FName Middle)
{
	return Find(EGloamRoomPart::Middle, Middle) && Middle != FName(TEXT("Bare")) && SetOf(Middle) == EGloamRoomSet::None;
}

const TCHAR* GloamRecipes::Quarrel(const FGloamRecipeRow& A, const FGloamRecipeRow& B)
{
	for (const FGloamRecipeRule& Rule : GloamRecipesLocal::AllRules)
	{
		if (Rule.A == A.Place && Rule.B == B.Place && (A.Tags & Rule.HasA) != 0 && (B.Tags & Rule.HasB) != 0) { return Rule.Why; }
		if (Rule.A == B.Place && Rule.B == A.Place && (B.Tags & Rule.HasA) != 0 && (A.Tags & Rule.HasB) != 0) { return Rule.Why; }
	}
	return nullptr;
}

int32 GloamRecipes::CountLoud(const FGloamRoomRecipe& Recipe)
{
	int32 Count = 0;
	for (int32 Place = 0; Place < static_cast<int32>(EGloamRoomPart::Count); ++Place)
	{
		const FGloamRecipeRow* Row = Find(static_cast<EGloamRoomPart>(Place), Recipe.Parts[Place]);
		Count += Row && Row->bLoud ? 1 : 0;
	}
	return Count;
}

FString GloamRecipes::Check(const FGloamRoomRecipe& Recipe)
{
	const FGloamRecipeRow* Parts[static_cast<int32>(EGloamRoomPart::Count)] = {};
	for (int32 Place = 0; Place < static_cast<int32>(EGloamRoomPart::Count); ++Place)
	{
		Parts[Place] = Find(static_cast<EGloamRoomPart>(Place), Recipe.Parts[Place]);
		if (!Parts[Place] && !Recipe.Parts[Place].IsNone()) { return FString::Printf(TEXT("%s is no %s"), *Recipe.Parts[Place].ToString(), PlaceName(static_cast<EGloamRoomPart>(Place))); }
		for (int32 Other = 0; Parts[Place] && Other < Place; ++Other)
		{
			const TCHAR* Why = Parts[Other] ? Quarrel(*Parts[Other], *Parts[Place]) : nullptr;
			if (Why) { return FString::Printf(TEXT("%s with %s: %s"), Parts[Other]->Id, Parts[Place]->Id, Why); }
		}
	}
	return CountLoud(Recipe) > MostLoud ? FString(TEXT("too many loud parts")) : FString();
}

bool GloamRecipes::LivesIn(const FGloamRecipeRow& Row, EGloamBiome Biome)
{
	if (Row.Place != EGloamRoomPart::Middle) { return true; }
	const EGloamRoomSet Set = SetOf(FName(Row.Id));
	if (Set >= EGloamRoomSet::Whale) { return GloamLayouts::LivesIn(Set, Biome); }
	return (Row.Regions & GloamRecipesLocal::BitOf(Biome)) != 0;
}

bool GloamRecipes::MayHold(const FGloamLayout& Layout, int32 RoomIndex, const FGloamRecipeRow& Row, EGloamBiome Biome, const FWish& Wish)
{
	using namespace GloamRecipesLocal;
	if (Row.Place != EGloamRoomPart::Middle || !Layout.Rooms.IsValidIndex(RoomIndex) || !LivesIn(Row, Biome)) { return false; }
	const FGloamRoom& Room = Layout.Rooms[RoomIndex];
	if ((Layout.Style == EGloamFloorStyle::Arena && RoomIndex == 0) || Room.bHub || Room.Centre == Layout.EventCell || Room.Centre == Layout.ShrineCell) { return false; }
	if (Layout.Floor < Row.From || (Row.bMachine && !Wish.bMachines) || (Row.bWay && !Wish.bWays) || Row.bChasm != (Room.Set == EGloamRoomSet::Bridge)) { return false; }
	if (HasShaft(Layout, RoomIndex)) { return false; }
	// Whoever comes up a stair must not step out into something that rolls, tilts or bites.
	if (!Row.bChasm && (Row.Tags & (Path | Whole | Drop | Volt)) != 0 && Room.Cells.ContainsByPredicate([&Layout](const FIntPoint& C) { return IsMouth(Layout, C, 0); })) { return false; }
	const EGloamRoomSet Set = SetOf(FName(Row.Id));
	if (Set >= EGloamRoomSet::Whale) { return GloamLayouts::MayHold(Layout, RoomIndex, Set); }

	const bool bElbow = HasRoomAround(Layout, Room.Centre);
	if ((Row.Tags & Small) != 0) { return !bElbow || Room.Cells.Num() < 9; }
	if (Row.bChasm)
	{
		// Bridge is what the layout made of the room. The rope needs a crossing that may go for a while.
		return Set == EGloamRoomSet::Bridge || (RoomIndex != Layout.StartRoom && RoomIndex != Layout.ExitRoom && RopeCell(Layout, RoomIndex).X >= 0);
	}
	if (!bElbow || Room.Cells.Num() < Row.Least || Room.Cells.Num() < 9) { return false; }
	if (Row.bMiddle && (RoomIndex == Layout.StartRoom || RoomIndex == Layout.ExitRoom || Layout.LampCells.Contains(Room.Centre) || IsKept(Layout, Room.Centre, 1))) { return false; }
	const bool bCave = Layout.Style == EGloamFloorStyle::SiltCaves;
	if (bCave && (Set == EGloamRoomSet::Colonnade || Set == EGloamRoomSet::Shelves || Set == EGloamRoomSet::Maze)) { return false; }
	if (Layout.Style == EGloamFloorStyle::Causeways && (Row.Tags & Walls) != 0) { return false; }
	if (Set == EGloamRoomSet::Nest && (RoomIndex == Layout.StartRoom || RoomIndex == Layout.ExitRoom)) { return false; }
	if (Set == EGloamRoomSet::Shrine) { return false; }                     // the layout puts it where the shrine is
	if (Row.Side > 0 && (SideOf(Room) < 3 || LongSideOf(Room) < Row.Side)) { return false; }
	// Chests lie at the walls. A piece that needs its way does not share the middle with one.
	if ((Row.Tags & Path) != 0 && Layout.ChestCells.Contains(Room.Centre)) { return false; }
	return true;
}

FIntPoint GloamRecipes::RopeCell(const FGloamLayout& Layout, int32 RoomIndex)
{
	if (!Layout.Rooms.IsValidIndex(RoomIndex)) { return FIntPoint(-1, -1); }
	int32 Open = 0;
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index) { Open += Layout.IsOpen(FIntPoint(Index % Layout.Width, Index / Layout.Width)) ? 1 : 0; }
	for (const FIntPoint& Cell : Layout.Rooms[RoomIndex].Cells)
	{
		auto Is = [&](int32 DX, int32 DY, EGloamCell Kind) { return Layout.At(Cell + FIntPoint(DX, DY)) == Kind; };
		const bool bAlongX = Is(0, 1, EGloamCell::Blocked) && Is(0, -1, EGloamCell::Blocked) && Is(1, 0, EGloamCell::Room) && Is(-1, 0, EGloamCell::Room);
		const bool bAlongY = Is(1, 0, EGloamCell::Blocked) && Is(-1, 0, EGloamCell::Blocked) && Is(0, 1, EGloamCell::Room) && Is(0, -1, EGloamCell::Room);
		if ((!bAlongX && !bAlongY) || Cell == Layout.Start || Cell == Layout.Exit || Layout.ChestCells.Contains(Cell)) { continue; }
		TArray<bool> Seen;
		Seen.Init(false, Layout.Cells.Num());
		TArray<FIntPoint> Queue = { Layout.Start };
		Seen[Layout.Start.Y * Layout.Width + Layout.Start.X] = true;
		for (int32 Done = 0; Done < Queue.Num(); ++Done)
		{
			const FIntPoint From = Queue[Done];
			for (const FIntPoint& Step : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) })
			{
				const FIntPoint To = From + Step;
				if (To == Cell || !Layout.IsOpen(To) || Seen[To.Y * Layout.Width + To.X]) { continue; }
				Seen[To.Y * Layout.Width + To.X] = true;
				Queue.Add(To);
			}
		}
		if (Queue.Num() == Open - 1) { return Cell; }
	}
	return FIntPoint(-1, -1);
}

TArray<FName> GloamRecipes::Hand(int32 Seed, EGloamBiome Biome, int32 Floor, const FWish& Wish, int32* OutOwn)
{
	// Its own dice, so that asking for a hand moves nothing else.
	FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x4A2Du)));
	struct FCard { FName Id; double Key; double Share; double Lot; bool bMiddle; bool bOwn; };
	TArray<FCard> Cards;
	Cards.Reserve(UE_ARRAY_COUNT(GloamRecipesLocal::AllRows));
	// The book of r5-dice asks for the hands of a few hundred floor numbers at once, so the names are made only the first time.
	static const TArray<FName> Names = []()
	{
		TArray<FName> Made;
		for (const FGloamRecipeRow& Row : GloamRecipesLocal::AllRows) { Made.Add(FName(Row.Id)); }
		return Made;
	}();
	static const FName Shrine(TEXT("Shrine"));
	uint32 Deck = static_cast<uint32>(Seed);
	int32 Turn = 0;
#if GLOAM_HAS_DICE
	GloamDice::DeckOf(Seed, Deck, Turn);
#endif
	FRandomStream Shuffle(static_cast<int32>(HashCombine(Deck, 0x9A27u)));
	const double Where = Shuffle.FRand();
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		const FGloamRecipeRow& Row = GloamRecipesLocal::AllRows[Index];
		if (Row.Place != EGloamRoomPart::Middle || Row.Share <= 0) { continue; }
		const double Lot = Shuffle.FRand();
		const double Roll = Dice.FRandRange(0.0001f, 1.f);                 // rolled for every row, so that a floor number means the same in every region
		if (!LivesIn(Row, Biome) || Floor < Row.From || (Row.bMachine && !Wish.bMachines) || (Row.bWay && !Wish.bWays) || Row.bChasm) { continue; }
		if ((Row.Tags & GloamTag::Small) != 0 || Names[Index] == Shrine) { continue; }
		// Drawing without putting back, each by its share: the smallest -ln(roll) / share comes first. What needs long walls finds a room only
		// half as often as the rest and would fall below half of its share, so it comes up earlier.
		const double Pull = (Row.Tags & GloamTag::Walls) != 0 && Row.Least >= 14 ? (Row.Share > 4 ? 3.6 : 2.2) : 1.0;     // those of one region even more: only that region can make up for it
		Cards.Add({ Names[Index], -static_cast<double>(FMath::Loge(static_cast<float>(Roll))) / (Row.Share * Pull), Row.Share * Pull, Lot, Row.bMiddle, false });
	}
	// Which cards belong to this hand. Those of a deck lie on a circle in a random order, each as long as its share. A hand cuts the circle
	// at places equally far from each other, the next hand two fifths of a step further on: every card comes as often as its share
	// says, but hardly ever on two floors running. What stands in the middle and what keeps to the walls are two circles.
	Cards.StableSort([](const FCard& A, const FCard& B) { return A.Lot < B.Lot; });
	for (const bool bMiddle : { true, false })
	{
		double Round = 0;
		int32 Count = 0;
		for (const FCard& Card : Cards) { if (Card.bMiddle == bMiddle) { Round += Card.Share; ++Count; } }
		if (Count == 0) { continue; }
		const double Step = Round / FMath::Max(1, FMath::RoundToInt32(Count * OwnShare));
		const double First = FMath::Fmod(Where + Turn * OwnShare, 1.0) * Step;
		double From = 0;
		for (FCard& Card : Cards)
		{
			if (Card.bMiddle != bMiddle) { continue; }
			const double To = From + Card.Share;
			Card.bOwn = FMath::CeilToInt32((From - First) / Step) * Step + First < To;
			From = To;
		}
	}
	if (OutOwn)
	{
		*OutOwn = 0;
		for (const FCard& Card : Cards) { *OutOwn += Card.bOwn ? 1 : 0; }
	}
	Cards.StableSort([](const FCard& A, const FCard& B) { return A.bOwn != B.bOwn ? A.bOwn : A.Key < B.Key; });
	TArray<FName> Out;
	Out.Reserve(Cards.Num());
	for (const FCard& Card : Cards) { Out.Add(Card.Id); }
	return Out;
}

float GloamRecipes::Overlap(const TArray<FName>& Cards, const TArray<FName>& Before)
{
	// Two groups are laid out side by side: what stands in the middle, of which a floor shows about eight, and what keeps to the walls,
	// of which it shows two or three. A middle that needs a large room is often passed over, so it takes up less of a place.
	float Sum = 0.f;
	float Met = 0.f;
	float Rank[2] = {};
	for (const FName& Id : Cards)
	{
		const FGloamRecipeRow* Row = Find(EGloamRoomPart::Middle, Id);
		if (!Row) { continue; }
		const int32 Group = Row->bMiddle ? 0 : 1;
		const float Fits = Row->Least <= 14 ? 1.f : FMath::Clamp(1.f - (Row->Least - 14) * 0.055f, 0.2f, 1.f);
		const float Place = Rank[Group];
		Rank[Group] += Fits;
		const float Shown = Group == 0 ? FMath::Clamp((11.f - Place) / 4.f, 0.f, 1.f) : FMath::Clamp((4.f - Place) / 2.f, 0.f, 1.f);
		Sum += Shown * Fits;
		Met += Before.Contains(Id) ? Shown * Fits : 0.f;
	}
	return Sum > 0.f ? Met / Sum : 0.f;
}

int32 GloamRecipes::Choose(const TArray<int32>& Seeds, EGloamBiome Biome, int32 Floor, const TArray<TArray<FName>>& Before,
	TFunctionRef<FGloamLayout(int32)> MakeLayout, const FWish& Wish)
{
	if (Seeds.Num() == 0) { return 0; }
	constexpr float Ages[3] = { 4.f, 1.f, 0.5f };                          // the floor before counts most
	struct FTry { int32 Seed; float Score; };
	TArray<FTry> Tries;
	for (const int32 Seed : Seeds)
	{
		const TArray<FName> Cards = Hand(Seed, Biome, Floor, Wish);
		FTry One{ Seed, 0.f };
		for (int32 Age = 0; Age < Before.Num() && Age < 3; ++Age) { One.Score += Ages[Age] * Overlap(Cards, Before[Age]); }
		Tries.Add(One);
	}
	Tries.StableSort([](const FTry& A, const FTry& B) { return A.Score < B.Score; });
	int32 Best = Tries[0].Seed;
	float Least = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Tries.Num() && Index < LaidOut; ++Index)
	{
		FGloamLayout Layout = MakeLayout(Tries[Index].Seed);
		const TArray<FName> Shown = MiddlesOf(Deal(Layout, Biome, Wish));
		float Score = 0.f;
		for (int32 Age = 0; Age < Before.Num() && Age < 3; ++Age)
		{
			for (const FName& Id : Shown) { Score += Before[Age].Contains(Id) ? Ages[Age] / FMath::Max(1, Shown.Num()) : 0.f; }
		}
		if (Score < Least) { Least = Score; Best = Tries[Index].Seed; }
	}
	return Best;
}

TArray<FGloamRoomRecipe> GloamRecipes::Deal(FGloamLayout& Layout, EGloamBiome Biome, const FWish& Wish)
{
	using namespace GloamRecipesLocal;
	TArray<FGloamRoomRecipe> Out;
	Out.SetNum(Layout.Rooms.Num());
	if (Layout.Style == EGloamFloorStyle::Mooring) { return Out; }
	const FName BareId(TEXT("Bare"));
	FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Layout.Seed), 0x7EC1u)));

	// Rooms that already are what they are.
	TArray<int32> Free;
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		const FGloamRoom& Here = Layout.Rooms[Room];
		if (Layout.Style == EGloamFloorStyle::Arena && Room == 0) { continue; }
		if (Room == Wish.KeepRoom || Here.Centre == Layout.ShrineCell) { Out[Room].Put(EGloamRoomPart::Middle, Here.Set == EGloamRoomSet::None ? FName() : FName(GloamLayouts::SetName(Here.Set))); continue; }
		if (Here.bHub || Here.Centre == Layout.EventCell) { continue; }
		// The layout has already given a room with a shaft what goes with one.
		if (HasShaft(Layout, Room)) { if (Here.Set != EGloamRoomSet::None) { Out[Room].Put(EGloamRoomPart::Middle, FName(GloamLayouts::SetName(Here.Set))); } continue; }
		if (Here.Set == EGloamRoomSet::Bridge)
		{
			const FGloamRecipeRow* Rope = Find(EGloamRoomPart::Middle, TEXT("RopeBridge"));
			const bool bRope = Dice.FRand() < 0.45f && MayHold(Layout, Room, *Rope, Biome, Wish);
			Out[Room].Put(EGloamRoomPart::Middle, bRope ? FName(TEXT("RopeBridge")) : FName(TEXT("Bridge")));
			continue;
		}
		Free.Add(Room);
	}
	for (int32 Index = Free.Num() - 1; Index > 0; --Index) { Free.Swap(Index, Dice.RandRange(0, Index)); }

	auto Give = [&](int32 Room, FName Id)
	{
		Out[Room].Put(EGloamRoomPart::Middle, Id);
		Free.Remove(Room);
	};
	if (!Wish.Middle.IsNone())
	{
		const FGloamRecipeRow* Row = Find(EGloamRoomPart::Middle, Wish.Middle);
		FWish All = Wish;
		All.bMachines = All.bWays = true;
		for (int32 Room = 0; Row && Room < Layout.Rooms.Num(); ++Room)
		{
			if (Room != Wish.KeepRoom && MayHold(Layout, Room, *Row, Biome, All)) { Give(Room, Wish.Middle); break; }
		}
	}
	if (!Wish.Machine.IsNone() && Free.Contains(Wish.MachineRoom))
	{
		const FGloamRecipeRow* Row = Find(EGloamRoomPart::Middle, Wish.Machine);
		FWish All = Wish;
		All.bMachines = true;
		if (Row && Wish.MachineRoom != Wish.KeepRoom && MayHold(Layout, Wish.MachineRoom, *Row, Biome, All)) { Give(Wish.MachineRoom, Wish.Machine); }
	}

	// Rooms in which nothing may stand in the middle, because the hero arrives or leaves there, lamps may be lit, or they are small.
	int32 Own = 0;
	const TArray<FName> Cards = Hand(Layout.Seed, Biome, Layout.Floor, Wish, &Own);
	TArray<int32> Plain;
	for (const int32 Room : Free)
	{
		const bool bAny = Cards.ContainsByPredicate([&](const FName& Id)
		{
			const FGloamRecipeRow& Row = *Find(EGloamRoomPart::Middle, Id);
			return Row.bMiddle && MayHold(Layout, Room, Row, Biome, Wish);
		});
		if (!bAny) { Plain.Add(Room); }
	}

	// One in five is left nearly empty, counted over all rooms. The plain ones come first: they lose the least, and only a handful of
	// middles fit them, which would come back on every floor.
	const float Exact = static_cast<float>(Layout.Rooms.Num()) / BareEvery;
	int32 BareLeft = FMath::Min(FMath::FloorToInt32(Exact + Dice.FRand()), Free.Num() / 2);
	const int32 FromPlain = FMath::DivideAndRoundUp(BareLeft * 3, 4);
	for (int32 Count = 0; Count < FromPlain && Plain.Num() > 0; ++Count) { const int32 Room = Plain.Pop(); Give(Room, BareId); --BareLeft; }
	for (int32 Index = Free.Num() - 1; Index >= 0 && BareLeft > 0; --Index)
	{
		// Large ones are too good for that.
		if (Layout.Rooms[Free[Index]].Cells.Num() >= 36 && Index >= BareLeft) { continue; }
		const int32 Room = Free[Index];
		Plain.Remove(Room);
		Give(Room, BareId);
		--BareLeft;
	}

	// Card by card, each into the smallest room that can take it, so that the large rooms are there for what needs them. Things that keep
	// to the walls go to the plain rooms first, and only what is left over to the others. The third turn is for floors where next to nothing
	// of their hand has found a room.
	for (int32 Turn = 0; Turn < 3 && Free.Num() > 0; ++Turn)
	{
		int32 Shown = MiddlesOf(Out).Num();
		if (Turn == 2 && Shown >= FewestMiddles) { break; }
		int32 WallsLeft = MostWalls;
		for (const FGloamRoomRecipe& One : Out) { const FGloamRecipeRow* Row = Find(EGloamRoomPart::Middle, One.Of(EGloamRoomPart::Middle)); WallsLeft -= Row && !Row->bMiddle && Row->Share > 0 ? 1 : 0; }
		for (int32 Card = 0; Card < (Turn < 2 ? Own : Cards.Num()) && (Turn < 2 || Shown < FewestMiddles); ++Card)
		{
			const FName Id = Cards[Card];
			const FGloamRecipeRow& Row = *Find(EGloamRoomPart::Middle, Id);
			if (!Row.bMiddle && WallsLeft <= 0) { continue; }
			if (Turn > 0 && Out.ContainsByPredicate([&Id](const FGloamRoomRecipe& One) { return One.Of(EGloamRoomPart::Middle) == Id; })) { continue; }
			int32 Best = INDEX_NONE;
			for (const int32 Room : Free)
			{
				if ((Turn == 0 && !Row.bMiddle && !Plain.Contains(Room)) || !MayHold(Layout, Room, Row, Biome, Wish)) { continue; }
				if (Best == INDEX_NONE || Layout.Rooms[Room].Cells.Num() < Layout.Rooms[Best].Cells.Num()) { Best = Room; }
			}
			if (Best != INDEX_NONE) { Plain.Remove(Best); Give(Best, Id); WallsLeft -= Row.bMiddle ? 0 : 1; ++Shown; }
			if (Free.Num() == 0) { break; }
		}
	}
	// What is left has no middle at all: walls, ground and state make it a room.
	const FGloamRecipeRow& Closet = *Find(EGloamRoomPart::Middle, TEXT("Store"));
	for (const int32 Room : Free) { if (MayHold(Layout, Room, Closet, Biome, Wish)) { Out[Room].Put(EGloamRoomPart::Middle, FName(Closet.Id)); } }

	// Who is there first, since its shares were promised; the walls last, since they can be anything.
	FillPlace(EGloamRoomPart::Meet, Layout, Out, Wish.Meet, Dice);
	FillPlace(EGloamRoomPart::State, Layout, Out, Wish.State, Dice);
	FillPlace(EGloamRoomPart::Ground, Layout, Out, Wish.Ground, Dice);
	FillPlace(EGloamRoomPart::Edge, Layout, Out, Wish.Edge, Dice);

	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		FGloamRoomRecipe& Recipe = Out[Room];
		FGloamRoom& Here = Layout.Rooms[Room];
		if (Layout.Style == EGloamFloorStyle::Arena && Room == 0) { continue; }
		const FGloamRecipeRow* Row = Find(EGloamRoomPart::Middle, Recipe.Of(EGloamRoomPart::Middle));
		if (Room != Wish.KeepRoom && Here.Set != EGloamRoomSet::Bridge && Here.Centre != Layout.ShrineCell) { Here.Set = SetOf(Recipe.Of(EGloamRoomPart::Middle)); }
		if ((Row && Row->bMiddle) || IsPiece(Recipe.Of(EGloamRoomPart::Middle)))
		{
			Layout.HazardCells.RemoveAll([&Here](const FIntPoint& C) { return Here.Cells.Contains(C); });
		}
	}
	return Out;
}

TArray<FName> GloamRecipes::MiddlesOf(const TArray<FGloamRoomRecipe>& Recipes)
{
	TArray<FName> Out;
	for (const FGloamRoomRecipe& One : Recipes)
	{
		const FName Id = One.Of(EGloamRoomPart::Middle);
		const FGloamRecipeRow* Row = Find(EGloamRoomPart::Middle, Id);
		// Closets, shrines and empty rooms are on every floor. Nobody remembers them.
		if (Row && !One.IsBare() && (Row->Tags & GloamTag::Small) == 0 && Id != FName(TEXT("Shrine"))) { Out.AddUnique(Id); }
	}
	return Out;
}

// ---------------------------------------------------------------- Dressing

namespace GloamRecipesLocal
{
	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	const float FacingYaw[4] = { 180.f, -90.f, 0.f, 90.f };

	struct FSpot { FIntPoint Cell; int32 Side; };

	enum class EStand : uint8 { None, Big, Tall, Low, Clutter, Lamp, Pillar, Table, Bench, Pipes, Gears, Suit, Heap, Growth, Breakable };

	// The generic ones exist in every region under SM_<Region>_<Name>. In the halls they have names of their own.
	GloamRecipes::FPart PartOf(EStand Kind)
	{
		switch (Kind)
		{
		case EStand::Big:       return { TEXT("Big"), FVector(260.0, 200.0, 240.0), true, true };
		case EStand::Tall:      return { TEXT("Tall"), FVector(120.0, 120.0, 300.0), true, true };
		case EStand::Low:       return { TEXT("Low"), FVector(160.0, 160.0, 70.0), true, true };
		case EStand::Clutter:   return { TEXT("Clutter"), FVector(120.0, 120.0, 30.0), false, true };
		case EStand::Lamp:      return { TEXT("SM_VigilLamp"), FVector(90.0, 90.0, 200.0), true, false };
		case EStand::Pillar:    return { TEXT("Pillar"), FVector(90.0, 90.0, 320.0), true, true };
		case EStand::Table:     return { TEXT("SM_Halls_Table"), FVector(200.0, 110.0, 90.0), true, false };
		case EStand::Bench:     return { TEXT("SM_SeatRow"), FVector(90.0, 360.0, 90.0), true, false };
		case EStand::Pipes:     return { TEXT("SM_OrganPipes"), FVector(90.0, 360.0, 340.0), true, false };
		case EStand::Gears:     return { TEXT("SM_Gears"), FVector(60.0, 340.0, 320.0), true, false };
		case EStand::Suit:      return { TEXT("SM_DivingSuit"), FVector(90.0, 90.0, 200.0), true, false };
		case EStand::Heap:      return { TEXT("SM_SiltMound"), FVector(180.0, 180.0, 40.0), false, false };
		case EStand::Growth:    return { TEXT("SM_GrowthCluster"), FVector(120.0, 120.0, 90.0), false, false };
		case EStand::Breakable: return { TEXT("Breakable"), FVector(80.0, 80.0, 90.0), true, true };
		default:                return { TEXT(""), FVector::ZeroVector, false, false };
		}
	}

	struct FDress
	{
		GloamSetPieces::FScene& S;
		const FGloamRoom& Room;
		GloamRecipes::FPartName PartName;
		FGloamSetPlan& Out;

		bool IsDoorway(const FIntPoint& Cell) const
		{
			for (const FIntPoint& Way : Ways) { if (S.Plan.At(Cell + Way) == EGloamCell::Passage) { return true; } }
			return false;
		}

		// Cells at the tall walls first, then those at the low ones, wall by wall, so that neighbours in the list are neighbours in the room.
		TArray<FSpot> Line(bool bFar) const
		{
			TArray<FSpot> List;
			for (int32 Side = bFar ? 0 : 2; Side < (bFar ? 2 : 4); ++Side)
			{
				TArray<FIntPoint> Cells;
				for (const FIntPoint& Cell : Room.Cells) { if (S.Plan.At(Cell + Ways[Side]) == EGloamCell::Void && S.Plan.IsOpen(Cell) && !IsDoorway(Cell)) { Cells.Add(Cell); } }
				Cells.Sort([Side](const FIntPoint& A, const FIntPoint& B)
				{
					const int32 RowA = Side % 2 == 0 ? A.X : A.Y;
					const int32 RowB = Side % 2 == 0 ? B.X : B.Y;
					return RowA != RowB ? RowA < RowB : (Side % 2 == 0 ? A.Y < B.Y : A.X < B.X);
				});
				for (const FIntPoint& Cell : Cells) { List.Add({ Cell, Side }); }
			}
			return List;
		}

		bool Stand(EStand Kind, const FVector& At, float Yaw, float Scale)
		{
			const GloamRecipes::FPart Part = PartOf(Kind);
			if (Part.Size.IsZero() || !S.Plan.IsOpen(S.Facts.WorldToCell(At))) { return false; }
			if (Part.bSolid && !GloamSetPieces::Claim(S, Part.Size * Scale, At, Yaw)) { return false; }
			FGloamSetThing& Made = Out.Things.AddDefaulted_GetRef();
			Made.Mesh = Part.bNative ? PartName(Part.Name) : FName(Part.Name);
			Made.At = At;
			Made.Yaw = Yaw;
			Made.Scale = FVector(Scale);
			Made.Size = Part.Size * Scale;
			Made.bSolid = Part.bSolid;
			return true;
		}

		bool Lean(EStand Kind, const FSpot& Spot, float Scale)
		{
			const FIntPoint Way = Ways[Spot.Side];
			const FVector At = S.Facts.CellToWorld(Spot.Cell) + FVector(Way.X, Way.Y, 0.0) * (GloamConst::CellSize * 0.5 - 12.0 - PartOf(Kind).Size.X * Scale * 0.5);
			if (S.Taken.Contains(Spot.Cell) || !Stand(Kind, At, FacingYaw[Spot.Side] + S.Dice.FRandRange(-4.f, 4.f), Scale)) { return false; }
			S.Taken.Add(Spot.Cell);
			return true;
		}
	};
}

bool GloamRecipes::DressEdge(GloamSetPieces::FScene& Scene, int32 RoomIndex, const FGloamRoomRecipe& Recipe, FPartName PartName, FGloamSetPlan& Out)
{
	using namespace GloamRecipesLocal;
	const FName Id = Recipe.Of(EGloamRoomPart::Edge);
	if (Id.IsNone() || !Scene.Plan.Rooms.IsValidIndex(RoomIndex)) { return false; }
	// Along the tall walls in this rhythm; the low ones, which are nearest to the camera, get the last column and little of it.
	struct FTheme { const TCHAR* Id; EStand Far[4]; EStand Near; bool bGlow; };
	static const FTheme Themes[] =
	{
		{ TEXT("Workshop"), { EStand::Low, EStand::Gears, EStand::Table, EStand::None }, EStand::Low, false },
		{ TEXT("Gallery"),  { EStand::Tall, EStand::None, EStand::Tall, EStand::Pillar }, EStand::None, false },
		{ TEXT("Forsaken"), { EStand::Clutter, EStand::Tall, EStand::Heap, EStand::None }, EStand::Clutter, false },
		{ TEXT("Stores"),   { EStand::Big, EStand::Breakable, EStand::Big, EStand::Breakable }, EStand::Low, false },
		{ TEXT("Benches"),  { EStand::Bench, EStand::None, EStand::Table, EStand::None }, EStand::Low, false },
		{ TEXT("Candles"),  { EStand::Lamp, EStand::None, EStand::None, EStand::Low }, EStand::None, true },
		{ TEXT("Pipes"),    { EStand::Pipes, EStand::Suit, EStand::None, EStand::Pipes }, EStand::Clutter, false },
		{ TEXT("Planters"), { EStand::Low, EStand::Growth, EStand::Tall, EStand::Growth }, EStand::Growth, false },
	};
	const FTheme* Theme = nullptr;
	for (const FTheme& One : Themes) { if (Id == FName(One.Id)) { Theme = &One; } }
	if (!Theme) { return false; }

	const FGloamRoom& Room = Scene.Plan.Rooms[RoomIndex];
	FDress D{ Scene, Room, PartName, Out };
	// Bare rooms keep one or two things, so that the emptiness looks meant.
	const int32 Most = Recipe.IsBare() ? 2 : FMath::Clamp(Room.Cells.Num() / (Room.Set == EGloamRoomSet::None && !IsPiece(Recipe.Of(EGloamRoomPart::Middle)) ? 4 : 7), 2, 12);
	int32 Left = Most;
	int32 Glows = Recipe.IsBare() ? 1 : 2;
	int32 Step = Scene.Dice.RandRange(0, 3);
	for (const FSpot& Spot : D.Line(true))
	{
		if (Left <= 0) { break; }
		const EStand Kind = Theme->Far[Step++ % 4];
		const float Scale = Scene.Dice.FRandRange(0.88f, 1.02f);
		if (Kind == EStand::None || Scene.KeepOpen.Contains(Spot.Cell) || !D.Lean(Kind, Spot, Scale)) { continue; }
		--Left;
		if (Theme->bGlow && Kind == EStand::Lamp && Glows > 0) { --Glows; Out.Glows.Add({ Out.Things.Last().At + FVector(0.0, 0.0, 190.0), 9.f, 480.f }); }
	}
	Left = FMath::Min(Left, Recipe.IsBare() ? 0 : 3);
	for (const FSpot& Spot : D.Line(false))
	{
		if (Left <= 0 || Theme->Near == EStand::None) { break; }
		if (Step++ % 3 == 0 && !Scene.KeepOpen.Contains(Spot.Cell) && D.Lean(Theme->Near, Spot, 0.9f)) { --Left; }
	}
	return true;
}

void GloamRecipes::DressState(GloamSetPieces::FScene& Scene, int32 RoomIndex, const FGloamRoomRecipe& Recipe, FPartName PartName, FGloamSetPlan& Out)
{
	using namespace GloamRecipesLocal;
	const FName Id = Recipe.Of(EGloamRoomPart::State);
	if (Id.IsNone() || Id == FName(TEXT("Fresh")) || !Scene.Plan.Rooms.IsValidIndex(RoomIndex)) { return; }
	const FGloamRoom& Room = Scene.Plan.Rooms[RoomIndex];
	FDress D{ Scene, Room, PartName, Out };
	TArray<FIntPoint> Cells;
	for (const FIntPoint& Cell : Room.Cells) { if (Scene.Plan.IsOpen(Cell) && !D.IsDoorway(Cell) && !Scene.Taken.Contains(Cell) && Cell != Room.Centre) { Cells.Add(Cell); } }
	for (int32 Index = Cells.Num() - 1; Index > 0; --Index) { Cells.Swap(Index, Scene.Dice.RandRange(0, Index)); }
	const int32 Size = Room.Cells.Num();
	auto Scatter = [&](EStand Kind, int32 Count, float Least, float Largest)
	{
		for (; Count > 0 && Cells.Num() > 0; --Count)
		{
			const FVector Off(Scene.Dice.FRandRange(-110.f, 110.f), Scene.Dice.FRandRange(-110.f, 110.f), 0.0);
			D.Stand(Kind, Scene.Facts.CellToWorld(Cells.Pop()) + Off, Scene.Dice.FRandRange(0.f, 360.f), Scene.Dice.FRandRange(Least, Largest));
		}
	};
	if (Id == FName(TEXT("Wrecked")))
	{
		Scatter(EStand::Clutter, FMath::Clamp(Size / 7, 2, 7), 0.8f, 1.5f);
		Scatter(EStand::Heap, FMath::Clamp(Size / 16, 1, 3), 0.6f, 0.9f);
	}
	else if (Id == FName(TEXT("Burnt"))) { Scatter(EStand::Heap, FMath::Clamp(Size / 8, 2, 6), 0.45f, 0.9f); }
	else if (Id == FName(TEXT("Overgrown"))) { Scatter(EStand::Growth, FMath::Clamp(Size / 6, 3, 9), 0.8f, 1.5f); }
	else if (Id == FName(TEXT("Barred")))
	{
		// Short barricades some way in from the doors, with a way round each: Claim sees to that, or leaves one out.
		int32 Left = FMath::Clamp(Size / 14, 1, 3);
		for (int32 Index = 0; Index < Cells.Num() && Left > 0; ++Index)
		{
			int32 Door = INDEX_NONE;
			for (int32 Side = 0; Side < 4 && Door == INDEX_NONE; ++Side) { if (D.IsDoorway(Cells[Index] + Ways[Side]) && Room.Cells.Contains(Cells[Index] + Ways[Side])) { Door = Side; } }
			if (Door == INDEX_NONE || !D.Stand(EStand::Table, Scene.Facts.CellToWorld(Cells[Index]), Door % 2 == 0 ? 90.f : 0.f, 1.25f)) { continue; }
			Scene.Taken.Add(Cells[Index]);
			--Left;
		}
	}
}

bool GloamRecipes::IsWet(const FGloamRoomRecipe& Recipe)
{
	return Recipe.Of(EGloamRoomPart::State) == FName(TEXT("Flooded")) || Recipe.Of(EGloamRoomPart::Ground) == FName(TEXT("Wet"));
}

void GloamRecipes::LayGround(const FGloamLayout& Layout, const FGloamFloorInfo& Facts, const TArray<FGloamRoomRecipe>& Recipes, TArray<FPatch>& Out)
{
	using namespace GloamRecipesLocal;
	FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Layout.Seed), 0x60D5u)));
	for (int32 RoomIndex = 0; RoomIndex < Layout.Rooms.Num() && RoomIndex < Recipes.Num(); ++RoomIndex)
	{
		const FName Id = Recipes[RoomIndex].Of(EGloamRoomPart::Ground);
		if (Id.IsNone() || Id == FName(TEXT("Dry")) || Id == FName(TEXT("Wet"))) { continue; }     // the builder's own water does that
		const FGloamRoom& Room = Layout.Rooms[RoomIndex];
		const bool bThick = Id == FName(TEXT("Grass")) || Id == FName(TEXT("Sand"));
		// Ice and oil are islands with dry floor between them. Grass and sand lie wide.
		int32 Left = FMath::Clamp(Room.Cells.Num() / (bThick ? 6 : 10), 1, bThick ? 7 : 4);
		TArray<FIntPoint> Cells;
		for (const FIntPoint& Cell : Room.Cells)
		{
			bool bInner = Layout.IsOpen(Cell) && Cell != Layout.Start && Cell != Layout.Exit && !IsMouth(Layout, Cell, 1);
			for (const FIntPoint& Way : Ways) { bInner = bInner && Layout.At(Cell + Way) != EGloamCell::Passage; }
			if (bInner) { Cells.Add(Cell); }
		}
		for (int32 Index = Cells.Num() - 1; Index > 0; --Index) { Cells.Swap(Index, Dice.RandRange(0, Index)); }
		const int32 First = Out.Num();
		for (const FIntPoint& Cell : Cells)
		{
			if (Left <= 0) { break; }
			const FVector At = Facts.CellToWorld(Cell) + FVector(Dice.FRandRange(-60.f, 60.f), Dice.FRandRange(-60.f, 60.f), 0.0);
			const float Radius = bThick ? Dice.FRandRange(230.f, 330.f) : Dice.FRandRange(160.f, 230.f);
			bool bClear = true;
			for (int32 Other = First; Other < Out.Num(); ++Other) { bClear = bClear && FVector::Dist2D(Out[Other].At, At) > (Out[Other].Radius + Radius) * (bThick ? 0.7 : 1.15); }
			if (!bClear) { continue; }
			Out.Add({ Id, At, Radius });
			--Left;
		}
	}
}
