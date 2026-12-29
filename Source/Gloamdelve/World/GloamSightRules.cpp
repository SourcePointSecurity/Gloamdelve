#include "GloamSightRules.h"
#include "Rules/GloamAtlas.h"

#include "GloamFlowGrid.h"
#include "GloamLayout.h"
#include "GloamRecipes.h"
#include "GloamSetPieces.h"

namespace GloamSightRulesLocal
{
	constexpr uint32 Halls = 1u << 0, Kelp = 1u << 1, Boiler = 1u << 2, Reef = 1u << 3, Vault = 1u << 4, Ink = 1u << 5, Frost = 1u << 6, Town = 1u << 7, Maw = 1u << 8, Salt = 1u << 9, Root = 1u << 10;
	static_assert(static_cast<int32>(EGloamBiome::DrownedHalls) == 0 && static_cast<int32>(EGloamBiome::Maw) == 8 && static_cast<int32>(EGloamBiome::Rootwell) == 10, "The bits above follow EGloamBiome");

	const FLinearColor Warm(1.f, 0.7f, 0.35f), Cold(0.5f, 0.8f, 1.f), Green(0.5f, 1.f, 0.7f), Red(1.f, 0.4f, 0.3f), Pale(0.9f, 0.92f, 1.f);

	const FGloamSightRow AllRows[] =
	{
		{ TEXT("HangingShip"),     TEXT("SM_Moor_Boat"),      TEXT("SM_Sight_HangingShip"),     3.0f, FVector::ZeroVector,          900.f, 480.f, Halls | Kelp | Frost | Town | Salt,  Warm },
		{ TEXT("GiantBell"),       TEXT("SM_Moor_Bell"),      TEXT("SM_Sight_GiantBell"),       3.0f, FVector(720.0, 720.0, 900.0), 1080.f, 0.f,  Halls | Boiler | Ink | Town | Root,  Warm },
		{ TEXT("DeadLighthouse"),  TEXT("SM_ClockTower"),     TEXT("SM_Sight_Lighthouse"),      3.0f, FVector(660.0, 660.0, 1200.0), 1380.f, 0.f, Halls | Kelp | Reef | Frost | Town | Salt, Pale },
		{ TEXT("GreatSkull"),      TEXT("SM_WhaleSkull"),     TEXT("SM_Sight_GreatSkull"),      3.0f, FVector(1100.0, 640.0, 600.0), 660.f, 0.f,  Kelp | Reef | Frost | Maw | Salt,    Pale },
		{ TEXT("LostAnchor"),      TEXT("SM_AnchorFallen"),   TEXT("SM_Sight_LostAnchor"),      3.2f, FVector(860.0, 560.0, 340.0), 380.f, 0.f,   Halls | Kelp | Boiler | Frost | Salt, Cold },
		{ TEXT("Colossus"),        TEXT("SM_Halls_Statue"),   TEXT("SM_Sight_Colossus"),        3.6f, FVector(420.0, 420.0, 1000.0), 1080.f, 0.f, Halls | Vault | Ink | Town | Root,   Warm },
		{ TEXT("WorldGlobe"),      TEXT("SM_GlobeStand"),     TEXT("SM_Sight_WorldGlobe"),      3.4f, FVector(640.0, 640.0, 700.0), 816.f, 0.f,   Vault | Ink | Town,                  Green },
		{ TEXT("HeartPump"),       TEXT("SM_PumpEngine"),     TEXT("SM_Sight_HeartPump"),       3.0f, FVector(900.0, 740.0, 800.0), 900.f, 0.f,   Boiler | Frost | Town | Root,        Red },
		{ TEXT("MotherPress"),     TEXT("SM_PressEngine"),    TEXT("SM_Sight_MotherPress"),     3.0f, FVector(860.0, 620.0, 700.0), 780.f, 0.f,   Boiler | Ink | Town,                 Warm },
		{ TEXT("DrownedOrgan"),    TEXT("SM_OrganPipes"),     TEXT("SM_Sight_DrownedOrgan"),    3.0f, FVector(270.0, 1040.0, 900.0), 1020.f, 0.f, Halls | Vault | Ink | Maw,           Cold },
		{ TEXT("BlindMirror"),     TEXT("SM_TallMirror"),     TEXT("SM_Sight_BlindMirror"),     3.6f, FVector(200.0, 640.0, 900.0), 1008.f, 0.f,  Reef | Vault | Ink,                  Pale },
		{ TEXT("DrownedCrane"),    TEXT("SM_Moor_Gantry"),    TEXT("SM_Sight_DrownedCrane"),    2.2f, FVector(900.0, 280.0, 1200.0), 1364.f, 0.f, Kelp | Boiler | Frost | Salt,        Red },
		{ TEXT("IronDiver"),       TEXT("SM_DivingSuit"),     TEXT("SM_Sight_IronDiver"),       5.0f, FVector(440.0, 440.0, 900.0), 1000.f, 0.f,  Halls | Kelp | Reef | Frost | Maw | Salt | Root, Green },
		{ TEXT("FrozenCascade"),   TEXT("SM_FrozenFountain"), TEXT("SM_Sight_FrozenCascade"),   2.6f, FVector(840.0, 840.0, 600.0), 728.f, 0.f,   Reef | Vault | Frost,                Cold },
		{ TEXT("StoppedCarousel"), TEXT("SM_Carousel"),       TEXT("SM_Sight_StoppedCarousel"), 2.2f, FVector(840.0, 840.0, 760.0), 880.f, 0.f,   Reef | Ink | Town,                   Warm },
		{ TEXT("WatchingLamp"),    TEXT("SM_VigilLamp"),      TEXT("SM_Sight_WatchingLamp"),    5.0f, FVector(400.0, 400.0, 900.0), 1000.f, 0.f,  Boiler | Vault | Maw | Root,         Red },
	};
	static_assert(UE_ARRAY_COUNT(AllRows) == 16, "Sixteen at first");

	const FGloamSightRow* Draw(int32 Seed, EGloamBiome Biome)
	{
		FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x51647u)));     // its own, so nothing else on the floor changes
		int32 Fits = 0;
		for (const FGloamSightRow& Row : AllRows) { Fits += GloamSightRules::LivesIn(Row, Biome) ? 1 : 0; }
		int32 Left = Fits > 0 ? Dice.RandRange(0, Fits - 1) : 0;
		for (const FGloamSightRow& Row : AllRows) { if (GloamSightRules::LivesIn(Row, Biome) && Left-- == 0) { return &Row; } }
		return nullptr;
	}
}

const TArray<FGloamSightRow>& GloamSightRules::Rows()
{
	static const TArray<FGloamSightRow> List(GloamSightRulesLocal::AllRows, UE_ARRAY_COUNT(GloamSightRulesLocal::AllRows));
	return List;
}

const FGloamSightRow* GloamSightRules::Find(FName Id)
{
	for (const FGloamSightRow& Row : GloamSightRulesLocal::AllRows) { if (Id == FName(Row.Id)) { return &Row; } }
	return nullptr;
}

bool GloamSightRules::LivesIn(const FGloamSightRow& Row, EGloamBiome Biome) { return (Row.Regions & GloamAtlas::Mask(Biome)) != 0; }

FName GloamSightRules::Preview(int32 Seed, EGloamBiome Biome, int32 Floor)
{
	const FGloamSightRow* Row = Floor >= FromFloor ? GloamSightRulesLocal::Draw(Seed, Biome) : nullptr;
	return Row ? FName(Row->Id) : FName();
}

bool GloamSightRules::Pick(FGloamLayout& Layout, EGloamBiome Biome, TArray<FGloamRoomRecipe>& Recipes, FGloamSightWork& Out, int32 KeepRoom, FName Forced)
{
	Out = FGloamSightWork();
	const FGloamSightRow* Row = Forced.IsNone() ? GloamSightRulesLocal::Draw(Layout.Seed, Biome) : Find(Forced);
	if (!Row || (Layout.Floor < FromFloor && Forced.IsNone()) || Recipes.Num() != Layout.Rooms.Num()) { return false; }
	const bool bBossWaits = Layout.Floor % GloamConst::BossEvery == 0;      // his hall stays free: he would stand behind it, or in it
	int32 Best = INDEX_NONE;
	float Most = -TNumericLimits<float>::Max();
	FIntPoint Middle(0, 0);
	for (int32 Index = 0; Index < Layout.Rooms.Num(); ++Index)
	{
		const FGloamRoom& Room = Layout.Rooms[Index];
		if (Index == Layout.StartRoom || Index == KeepRoom || (bBossWaits && Index == Layout.ExitRoom) || Room.Cells.Num() < RoomCells * RoomCells || GloamRecipes::HasShaft(Layout, Index)) { continue; }
		TSet<FIntPoint> Mine;
		for (const FIntPoint& Cell : Room.Cells) { if (Layout.IsOpen(Cell)) { Mine.Add(Cell); } }
		// The square nearest to the middle of the room.
		float Near = TNumericLimits<float>::Max();
		FIntPoint Spot(-1, -1);
		for (const FIntPoint& Cell : Room.Cells)
		{
			const FIntPoint Off = Cell - Room.Centre;
			const float Far = static_cast<float>(Off.X * Off.X + Off.Y * Off.Y);
			if (Far >= Near) { continue; }
			// Nothing that the layout has put somewhere may end up inside it.
			const auto IsBeside = [&Cell](const FIntPoint& Other) { return FMath::Abs(Cell.X - Other.X) <= 1 && FMath::Abs(Cell.Y - Other.Y) <= 1; };
			if (IsBeside(Layout.ShrineCell) || IsBeside(Layout.EventCell) || Layout.ChestCells.ContainsByPredicate(IsBeside) || Layout.LampCells.ContainsByPredicate(IsBeside)) { continue; }
			if (FMath::Max(FMath::Abs(Cell.X - Layout.Exit.X), FMath::Abs(Cell.Y - Layout.Exit.Y)) <= 2 || GloamRecipes::IsMouth(Layout, Cell, 2) || GloamRecipes::IsKept(Layout, Cell, 2)) { continue; }
			bool bWhole = true;
			for (int32 DY = -RoomCells / 2; bWhole && DY <= RoomCells / 2; ++DY) { for (int32 DX = -RoomCells / 2; bWhole && DX <= RoomCells / 2; ++DX) { bWhole = Mine.Contains(Cell + FIntPoint(DX, DY)); } }
			if (bWhole) { Near = Far; Spot = Cell; }
		}
		if (Spot.X < 0) { continue; }
		// Rather a room without a middle of its own, and rather one far from the way in: something to walk towards.
		const FIntPoint Off = Spot - Layout.Start;
		// The room of the way down only when there is no other: something stands there already.
		const float Score = (Index == Layout.ExitRoom ? -200.f : 0.f) + (GloamRecipes::MiddlesOf({ Recipes[Index] }).Num() == 0 ? 100.f : 0.f) + FMath::Min(40.f, FMath::Sqrt(static_cast<float>(Off.X * Off.X + Off.Y * Off.Y))) + Room.Cells.Num() * 0.2f;
		if (Score > Most) { Most = Score; Best = Index; Middle = Spot; }
	}
	if (Best == INDEX_NONE) { return false; }
	Out.Id = FName(Row->Id);
	Out.Room = Best;
	Out.At = FVector((Middle.X + 0.5 - Layout.Width * 0.5) * GloamConst::CellSize, (Middle.Y + 0.5 - Layout.Height * 0.5) * GloamConst::CellSize, 0.0);
	Out.Yaw = Row->Foot.X >= Row->Foot.Y ? 135.f : 225.f;             // its broad side to the camera
	// The rest of the recipe was dealt around a middle that is gone now. What an empty room may not have gives way to the plain entry of
	// its place, or barricades and rubble would stand round the sight.
	FGloamRoomRecipe& Mine = Recipes[Best];
	Mine.Put(EGloamRoomPart::Middle, FName(TEXT("Bare")));
	const struct { EGloamRoomPart Place; const TCHAR* Id; } Plain[] = { { EGloamRoomPart::State, TEXT("Fresh") }, { EGloamRoomPart::Ground, TEXT("Dry") }, { EGloamRoomPart::Meet, TEXT("Guarding") } };
	const FGloamRecipeRow* Bare = GloamRecipes::Find(EGloamRoomPart::Middle, TEXT("Bare"));
	for (const auto& One : Plain)
	{
		const FGloamRecipeRow* Had = GloamRecipes::Find(One.Place, Mine.Of(One.Place));
		if (Bare && Had && GloamRecipes::Quarrel(*Bare, *Had)) { Mine.Put(One.Place, FName(One.Id)); }
	}
	Layout.Rooms[Best].Set = EGloamRoomSet::None;
	Layout.HazardCells.RemoveAll([&Middle](const FIntPoint& Cell) { return FMath::Abs(Cell.X - Middle.X) <= 2 && FMath::Abs(Cell.Y - Middle.Y) <= 2; });
	return true;
}

bool GloamSightRules::Dress(GloamSetPieces::FScene& Scene, FGloamSightWork& Work)
{
	const FGloamSightRow* Row = Find(Work.Id);
	if (!Row) { return false; }
	const FIntPoint Cell = Scene.Facts.WorldToCell(Work.At);
	if (Row->Foot.IsZero()) { Scene.Taken.Add(Cell); return true; }
	for (const float Turn : { 0.f, 45.f, -45.f, 90.f })
	{
		if (!GloamSetPieces::Claim(Scene, Row->Foot, Work.At, Work.Yaw + Turn)) { continue; }
		Work.Yaw += Turn;
		// Its cells are taken: nothing small is put inside it, and there is a way round on all sides.
		for (int32 DY = -2; DY <= 2; ++DY)
		{
			for (int32 DX = -2; DX <= 2; ++DX)
			{
				const FIntPoint Near = Cell + FIntPoint(DX, DY);
				if (FMath::Abs(DX) < 2 && FMath::Abs(DY) < 2) { Scene.Taken.Add(Near); }
				else { Scene.KeepOpen.Add(Near); }
			}
		}
		return true;
	}
	Work = FGloamSightWork();
	return false;
}
