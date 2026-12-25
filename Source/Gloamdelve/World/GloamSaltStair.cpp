#include "GloamSaltStair.h"

#include "GloamLayout.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamDice.h"

#include <cstring>

#define LOCTEXT_NAMESPACE "GloamSaltStair"

namespace GloamSaltStairLocal
{
	using namespace GloamSaltStair;

	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	const FHull Hulls[] =
	{
		{ EHull::Ribs,    TEXT("ribs"),    0, 0.f,  0, 0 },
		{ EHull::Ferry,   TEXT("ferry"),   9, 50.f, 7, 5 },
		{ EHull::Netter,  TEXT("netter"),  2, 12.f, 7, 6 },
		{ EHull::Tender,  TEXT("tender"),  1, 0.f,  6, 3 },
		{ EHull::Gunboat, TEXT("gunboat"), 3, 10.f, 7, 7 },
	};

	// The things stand against the tall side: a way of two metres and more stays free along the keel.
	const FHullPart PartRows[] =
	{
		{ EHull::Ribs,    TEXT("SM_ShipRibs"),       0.f,    0.f,    0.f,   0.f,   1.f,   328.f, 0.f,   0.f,   0.f },

		{ EHull::Ferry,   TEXT("SM_Salt_Big"),       -480.f, 118.f,  0.f,   0.f,   0.6f,  144.f, 150.f, 110.f, 140.f },
		{ EHull::Ferry,   TEXT("SM_ChoirBell"),      0.f,    132.f,  0.f,   0.f,   0.5f,  0.f,   56.f,  56.f,  130.f },
		{ EHull::Ferry,   TEXT("SM_Salt_Pillar"),    200.f,  196.f,  0.f,   0.f,   0.8f,  256.f, 60.f,  60.f,  250.f },
		{ EHull::Ferry,   TEXT("SM_Salt_Blocks"),    430.f,  130.f,  0.f,   20.f,  0.7f,  0.f,   94.f,  76.f,  62.f },

		{ EHull::Netter,  TEXT("SM_Salt_Dinghy"),    -470.f, 118.f,  0.f,   6.f,   0.85f, 0.f,   170.f, 100.f, 64.f },
		{ EHull::Netter,  TEXT("SM_Moor_Nets"),      150.f,  128.f,  0.f,   0.f,   0.6f,  0.f,   0.f,   0.f,   0.f },
		{ EHull::Netter,  TEXT("SM_Lever"),          0.f,    138.f,  0.f,   -90.f, 1.f,   0.f,   50.f,  50.f,  120.f },
		{ EHull::Netter,  TEXT("SM_Salt_Pillar"),    -200.f, 196.f,  0.f,   0.f,   1.f,   320.f, 60.f,  60.f,  300.f },
		{ EHull::Netter,  TEXT("SM_Salt_Cask"),      440.f,  132.f,  0.f,   12.f,  0.8f,  0.f,   142.f, 76.f,  62.f },

		{ EHull::Tender,  TEXT("SM_Moor_ChartTable"), 0.f,   124.f,  0.f,   90.f,  0.55f, 0.f,   132.f, 88.f,  70.f },
		{ EHull::Tender,  TEXT("SM_Salt_Tools"),     -400.f, 134.f,  0.f,   0.f,   0.7f,  0.f,   60.f,  60.f,  120.f },
		{ EHull::Tender,  TEXT("SM_Salt_Figurehead"), 560.f, 150.f,  0.f,   0.f,   1.f,   0.f,   170.f, 76.f,  100.f },
		{ EHull::Tender,  TEXT("SM_Salt_Tent"),      400.f,  132.f,  0.f,   0.f,   0.6f,  0.f,   0.f,   0.f,   0.f },

		{ EHull::Gunboat, TEXT("SM_Salt_Big"),       -480.f, 118.f,  0.f,   0.f,   0.6f,  144.f, 150.f, 110.f, 140.f },
		{ EHull::Gunboat, TEXT("SM_Salt_Blocks"),    0.f,    128.f,  0.f,   0.f,   0.7f,  0.f,   110.f, 80.f,  110.f },
		{ EHull::Gunboat, TEXT("SM_Salt_Cask"),      20.f,   128.f,  60.f,  0.f,   0.7f,  0.f,   0.f,   0.f,   0.f },
		{ EHull::Gunboat, TEXT("SM_Salt_Anchor"),    470.f,  124.f,  0.f,   0.f,   0.7f,  0.f,   136.f, 100.f, 110.f },
		{ EHull::Gunboat, TEXT("SM_Salt_Pillar"),    200.f,  196.f,  0.f,   0.f,   0.9f,  288.f, 60.f,  60.f,  270.f },
	};

	const FFindRow Finds[] =
	{
		{ EFind::SeaChest,  "SeaChest",  4, 3 },
		{ EFind::Purse,     "Purse",     5, 2 },
		{ EFind::SaltBlock, "SaltBlock", 5, 3 },
		{ EFind::Medicine,  "Medicine",  4, 2 },
		{ EFind::Officer,   "Officer",   3, 4 },
		{ EFind::Holdfast,  "Holdfast",  4, 3 },
		{ EFind::Logbook,   "Logbook",   3, 2 },
		{ EFind::Calm,      "Calm",      3, 2 },
		{ EFind::Powder,    "Powder",    4, 2 },
		{ EFind::Bones,     "Bones",     3, 3 },
	};

	int32 Apart(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }

	template <typename T>
	void Mix(TArray<T>& List, FRandomStream& Rng) { for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Rng.RandRange(0, Index)); } }

	// The open cells, and how many pieces they fall into.
	struct FSaltField
	{
		const FGloamLayout& Layout;
		TArray<uint8> Open;
		TArray<uint8> Seen;
		TArray<int32> Queue;
		int32 Pieces = 0;

		explicit FSaltField(const FAsk& Ask) : Layout(Ask.Layout)
		{
			Open.Init(0, Layout.Cells.Num());
			for (int32 Index = 0; Index < Open.Num(); ++Index) { Open[Index] = Layout.IsOpen(FIntPoint(Index % Layout.Width, Index / Layout.Width)) ? 1 : 0; }
			for (const FIntPoint& C : Ask.Solid) { if (Layout.InGrid(C)) { Open[At(C)] = 0; } }
			Pieces = Count();
		}
		int32 At(const FIntPoint& C) const { return C.Y * Layout.Width + C.X; }
		bool Is(const FIntPoint& C) const { return Layout.InGrid(C) && Open[At(C)] != 0; }
		int32 Count()
		{
			Seen.Init(0, Open.Num());
			Queue.Reset();
			int32 Out = 0;
			for (int32 First = 0; First < Open.Num(); ++First)
			{
				if (Open[First] == 0 || Seen[First] != 0) { continue; }
				++Out;
				Seen[First] = 1;
				Queue.Add(First);
				while (Queue.Num() > 0)
				{
					const int32 Here = Queue.Pop();
					const FIntPoint C(Here % Layout.Width, Here / Layout.Width);
					for (const FIntPoint& Way : Ways)
					{
						const FIntPoint There = C + Way;
						if (!Is(There) || Seen[At(There)] != 0) { continue; }
						Seen[At(There)] = 1;
						Queue.Add(At(There));
					}
				}
			}
			return Out;
		}
		// Shuts these cells for good when the rest stays as whole as it was.
		bool Shut(const TArray<FIntPoint>& Cells)
		{
			for (const FIntPoint& C : Cells) { if (!Is(C)) { return false; } }
			for (const FIntPoint& C : Cells) { Open[At(C)] = 0; }
			if (Count() == Pieces) { return true; }
			for (const FIntPoint& C : Cells) { Open[At(C)] = 1; }
			return false;
		}
	};

	struct FMaker
	{
		const FAsk& Ask;
		const FGloamLayout& Layout;
		FPlan& Plan;
		FSaltField Field;
		TArray<int32> RoomOf;                           // by cell

		FMaker(const FAsk& InAsk, FPlan& InPlan) : Ask(InAsk), Layout(InAsk.Layout), Plan(InPlan), Field(InAsk)
		{
			RoomOf.Init(INDEX_NONE, Layout.Cells.Num());
			for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
			{
				for (const FIntPoint& C : Layout.Rooms[Room].Cells) { if (Layout.InGrid(C)) { RoomOf[Field.At(C)] = Room; } }
			}
		}
		FRandomStream Dice(int32 Which) const { return GloamDice::Stream(Ask.Seed, GloamDice::EWho::Crust, Which); }

		bool TouchesPassage(const FIntPoint& C) const
		{
			for (const FIntPoint& Way : Ways) { if (Layout.At(C + Way) == EGloamCell::Passage) { return true; } }
			return false;
		}
		// Nobody else wants it, and it is a cell of a room we may use.
		bool IsFree(const FIntPoint& C) const
		{
			if (Layout.At(C) != EGloamCell::Room || !Field.Is(C) || Ask.Taken.Contains(C) || Ask.KeepOpen.Contains(C)) { return false; }
			const int32 Room = RoomOf[Field.At(C)];
			return (Room == INDEX_NONE || Room != Ask.NoRoom) && !Layout.Levels.IsMouth(C, 1);
		}
		bool Middles(const FIntPoint& C) const         // too near to what stands in the middle of its room
		{
			const int32 Room = RoomOf[Field.At(C)];
			return Room != INDEX_NONE && Apart(C, Layout.Rooms[Room].Centre) < (GloamLayouts::TakesMiddle(Layout.Rooms[Room].Set) ? 3 : 2);
		}
		int32 WallBeside(const FIntPoint& C) const     // the way to it; those away from the camera first
		{
			for (int32 Way = 0; Way < 4; ++Way) { if (!Layout.IsOpen(C + Ways[Way])) { return Way; } }
			return INDEX_NONE;
		}

		// ---- Ships
		bool Fits(const FShip& Ship) const
		{
			for (int32 Index = -2; Index <= 2; ++Index)
			{
				const FIntPoint C = Ship.Cell(Index);
				const bool bEnd = FMath::Abs(Index) == 2;
				if (Layout.Levels.IsMouth(C, 1) || Ask.KeepOpen.Contains(C) || Ask.Taken.Contains(C) || !Field.Is(C) || Apart(C, Layout.Start) < 2) { return false; }
				if (!bEnd && (!IsFree(C) || TouchesPassage(C))) { return false; }
				for (const FShip& Other : Plan.Ships) { for (int32 Near = -2; Near <= 2; ++Near) { if (Other.Cell(Near) == C) { return false; } } }
			}
			return true;
		}
		void AddShips()
		{
			FRandomStream Rng = Dice(1);
			const float Roll = Rng.FRand();
			const int32 Wanted = Roll < 0.35f ? 1 : Roll < 0.75f ? 2 : 3;
			TArray<EHull> Deck;
			for (int32 Hull = 0; Hull < static_cast<int32>(EHull::Count); ++Hull) { Deck.Add(static_cast<EHull>(Hull)); }
			Mix(Deck, Rng);

			struct FChoice { FShip Ship; float Worth = 0.f; };
			TArray<FChoice> Choices;
			const FIntPoint Alongs[2] = { FIntPoint(1, 0), FIntPoint(0, 1) };
			for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
			{
				const FGloamRoom& Here = Layout.Rooms[Room];
				const bool bOwn = Here.Set == EGloamRoomSet::StrandedShip;
				if (Room == Ask.NoRoom || (!bOwn && GloamLayouts::TakesMiddle(Here.Set))) { continue; }
				for (const FIntPoint& C : Here.Cells)
				{
					for (const FIntPoint& Along : Alongs)
					{
						FChoice One;
						One.Ship.Middle = C;
						One.Ship.Along = Along;
						if (!Fits(One.Ship)) { continue; }
						// Best where one can walk round it as well.
						const FIntPoint Across(Along.Y, Along.X);
						One.Worth = Rng.FRand() * 3.f + (bOwn ? 100.f - Apart(C, Here.Centre) : 0.f);
						for (int32 Index = -1; Index <= 1; ++Index) { for (const int32 Side : { -1, 1 }) { One.Worth += Layout.IsOpen(One.Ship.Cell(Index) + Across * Side) ? 1.f : 0.f; } }
						Choices.Add(One);
					}
				}
			}
			Choices.StableSort([](const FChoice& A, const FChoice& B) { return A.Worth > B.Worth; });
			for (int32 Near : { 8, 5 })
			{
				for (const FChoice& One : Choices)
				{
					if (Plan.Ships.Num() >= Wanted) { return; }
					bool bNear = false;
					for (const FShip& Other : Plan.Ships) { bNear = bNear || Apart(Other.Middle, One.Ship.Middle) < Near; }
					if (bNear || !Fits(One.Ship)) { continue; }
					if (!Field.Shut({ One.Ship.Cell(-1), One.Ship.Middle, One.Ship.Cell(1) })) { continue; }
					FShip& Made = Plan.Ships.Add_GetRef(One.Ship);
					Made.Hull = Deck[Plan.Ships.Num() - 1];
					Made.bTurned = Rng.FRand() < 0.5f;
				}
			}
		}

		// ---- What lies buried on firm ground
		bool NearShip(const FIntPoint& C) const
		{
			for (const FShip& Ship : Plan.Ships) { for (int32 Index = -2; Index <= 2; ++Index) { if (Ship.Cell(Index) == C) { return true; } } }
			return false;
		}
		bool RimOf(const FIntPoint& C, FIntPoint& Out) const
		{
			for (const FIntPoint& Way : Ways)
			{
				if (Field.Is(C + Way) && !Ask.Solid.Contains(C + Way)) { Out = C + Way; return true; }
			}
			return false;
		}
		void AddMounds()
		{
			FRandomStream Rng = Dice(2);
			const int32 Wanted = 2 + (Rng.FRand() < 0.5f ? 1 : 0);
			TArray<FIntPoint> Cells;
			for (const FGloamRoom& Room : Layout.Rooms)
			{
				for (const FIntPoint& C : Room.Cells)
				{
					if (IsFree(C) && !TouchesPassage(C) && !NearShip(C) && !Middles(C) && Apart(C, Layout.Start) >= FromStart && Apart(C, Layout.Exit) >= 2) { Cells.Add(C); }
				}
			}
			Mix(Cells, Rng);
			int32 Made = 0;
			for (const int32 Near : { 7, 3 })
			{
				for (const FIntPoint& C : Cells)
				{
					if (Made >= Wanted) { return; }
					bool bNear = false;
					for (const FBuried& Other : Plan.Buried) { bNear = bNear || Apart(Other.Cell, C) < Near; }
					if (bNear || !Field.Shut({ C })) { continue; }
					FBuried& One = Plan.Buried.AddDefaulted_GetRef();
					One.Cell = C;
					One.Rim = C;                        // the mound has gone by then
					++Made;
				}
			}
		}

		// ---- Crust
		bool MayCrack(const FIntPoint& C) const
		{
			if (!IsFree(C) || TouchesPassage(C) || NearShip(C) || Middles(C) || Apart(C, Layout.Start) < FromStart || Apart(C, Layout.Exit) < 2) { return false; }
			for (const FIntPoint& Hatch : Layout.Ways.Hatches) { if (Apart(C, Hatch) < 2) { return false; } }
			return !Layout.Ways.IsWet(Field.At(C));
		}
		// Every piece of crust, this one included, keeps firm ground beside it.
		bool Leaves(const TArray<FIntPoint>& Patch) const
		{
			auto HasGround = [this, &Patch](const FIntPoint& C)
			{
				for (const FIntPoint& Way : Ways) { if (Field.Is(C + Way) && !Patch.Contains(C + Way)) { return true; } }
				return false;
			};
			for (const FIntPoint& C : Patch)
			{
				if (!HasGround(C)) { return false; }
				for (const FIntPoint& Way : Ways) { if (Plan.Crust.Contains(C + Way) && !HasGround(C + Way)) { return false; } }
				for (const FBuried& Mound : Plan.Buried) { if (Apart(Mound.Cell, C) < 2) { return false; } }
			}
			return true;
		}
		void AddCrust()
		{
			FRandomStream Rng = Dice(3);
			TArray<FIntPoint> Cells;
			int32 Rooms = 0;
			for (const FGloamRoom& Room : Layout.Rooms)
			{
				Rooms += Room.Cells.Num();
				for (const FIntPoint& C : Room.Cells) { if (MayCrack(C)) { Cells.Add(C); } }
			}
			Mix(Cells, Rng);
			const int32 Wanted = FMath::Clamp(FMath::RoundToInt32(Rooms * CrustShare), LeastCrust, MostCrust);
			TArray<int32> Firsts;                       // where each patch begins in Plan.Crust
			TArray<FIntPoint> Patch;
			for (const FIntPoint& First : Cells)
			{
				if (Plan.Crust.Num() >= Wanted) { break; }
				bool bNear = false;
				for (const FIntPoint& Other : Plan.Crust) { bNear = bNear || Apart(Other, First) < 3; }
				if (bNear) { continue; }
				const int32 Size = Rng.RandRange(1, MostPatch);
				Patch.Reset();
				Patch.Add(First);
				for (int32 Try = 0; Try < 14 && Patch.Num() < Size; ++Try)
				{
					const FIntPoint Next = Patch[Rng.RandRange(0, Patch.Num() - 1)] + Ways[Rng.RandRange(0, 3)];
					if (Layout.InGrid(Next) && !Patch.Contains(Next) && !Plan.Crust.Contains(Next) && MayCrack(Next)) { Patch.Add(Next); }
				}
				while (Patch.Num() > 0 && (!Leaves(Patch) || !Field.Shut(Patch))) { Patch.Pop(); }
				if (Patch.Num() == 0) { continue; }
				Firsts.Add(Plan.Crust.Num());
				Plan.Crust.Append(Patch);
			}

			// Something under a few of them, never twice in one patch.
			Mix(Firsts, Rng);
			const int32 Under = FMath::Min(Firsts.Num(), 2 + (Rng.FRand() < 0.5f ? 1 : 0));
			for (int32 Index = 0; Index < Under; ++Index)
			{
				FBuried& One = Plan.Buried.AddDefaulted_GetRef();
				One.Crust = Firsts[Index];
				One.Cell = Plan.Crust[One.Crust];
				RimOf(One.Cell, One.Rim);
			}
		}

		void AddHolds()
		{
			for (int32 Index = 0; Index < Plan.Ships.Num(); ++Index)
			{
				if (Plan.Ships[Index].Hull != EHull::Ribs) { continue; }
				FBuried& One = Plan.Buried.AddDefaulted_GetRef();
				One.Ship = Index;
				One.Cell = One.Rim = Plan.Ships[Index].Middle;
			}
		}
		void DealFinds()
		{
			FRandomStream Rng = Dice(4);
			TArray<EFind> Deck;
			for (FBuried& One : Plan.Buried)
			{
				if (Deck.Num() == 0) { for (const FFindRow& Row : Finds) { Deck.Add(Row.What); } }
				int32 Whole = 0;
				for (const EFind What : Deck) { Whole += Of(What).Weight; }
				int32 Lot = Rng.RandRange(0, Whole - 1);
				int32 Pick = 0;
				for (; Pick < Deck.Num() - 1; ++Pick)
				{
					Lot -= Of(Deck[Pick]).Weight;
					if (Lot < 0) { break; }
				}
				One.What = Deck[Pick];
				Deck.RemoveAt(Pick);
			}
			// A log that tells of nothing would be a poor joke, and whoever sleeps in a hold sleeps in the only way out.
			for (FBuried& One : Plan.Buried)
			{
				if ((One.What == EFind::Logbook && Plan.Buried.Num() < 2) || (One.What == EFind::Powder && One.Ship != INDEX_NONE)) { One.What = EFind::Purse; }
			}
		}

		void AddVanes()
		{
			FRandomStream Rng = Dice(5);
			TArray<FIntPoint> Cells;
			for (const FGloamRoom& Room : Layout.Rooms)
			{
				for (const FIntPoint& C : Room.Cells)
				{
					if (IsFree(C) && !TouchesPassage(C) && !NearShip(C) && !Plan.Crust.Contains(C) && WallBeside(C) != INDEX_NONE && WallBeside(C) < 2) { Cells.Add(C); }
				}
			}
			Mix(Cells, Rng);
			const int32 Wanted = FMath::Clamp(Layout.Rooms.Num() / 4, 2, 5);
			for (const FIntPoint& C : Cells)
			{
				if (Plan.Vanes.Num() >= Wanted) { break; }
				bool bNear = false;
				for (const FIntPoint& Other : Plan.Vanes) { bNear = bNear || Apart(Other, C) < 7; }
				for (const FBuried& Other : Plan.Buried) { bNear = bNear || Apart(Other.Cell, C) < 2; }
				if (bNear) { continue; }
				Plan.Vanes.Add(C);
				Plan.VaneWalls.Add(Ways[WallBeside(C)]);
			}
		}
	};

	TSet<FIntPoint>& Tiles()
	{
		static TSet<FIntPoint> Set;
		return Set;
	}
}

// ---------------------------------------------------------------- Rules

int32 GloamSaltStair::StepsOf(float BodyRadius, bool bHero)
{
	if (bHero) { return 1; }
	return BodyRadius <= LightBody ? 0 : GloamConditions::IsLarge(BodyRadius) ? 2 : 1;
}

int32 GloamSaltStair::HoldsNow(bool bFrost) { return bFrost ? FMath::RoundToInt32(Holds * GloamConditions::CrustHolds) : Holds; }

FVector GloamSaltStair::WayOf(int32 Side)
{
	const double Angle = UE_DOUBLE_PI * 0.25 * (((Side % Sides) + Sides) % Sides);
	return FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
}

int32 GloamSaltStair::SideOf(int32 Seed) { return GloamDice::Deal(Seed, GloamDice::EWho::Crust, Sides); }

GloamSaltStair::FWind GloamSaltStair::WindIn(FName Condition)
{
	const GloamConditions::FRow* State = GloamConditions::Find(Condition);
	switch (State ? State->Rule : GloamConditions::ERule::Count)
	{
	case GloamConditions::ERule::DustWind:   return { 190.f, 390.f };
	case GloamConditions::ERule::Mirror:     return { 50.f, 260.f };          // or the film would not be a mirror
	case GloamConditions::ERule::NightFrost: return { 110.f, 300.f };
	default:                                 return { 130.f, 330.f };
	}
}

const GloamSaltStair::FHull& GloamSaltStair::Of(EHull Hull) { return GloamSaltStairLocal::Hulls[FMath::Clamp(static_cast<int32>(Hull), 0, static_cast<int32>(EHull::Count) - 1)]; }
TConstArrayView<GloamSaltStair::FHullPart> GloamSaltStair::HullParts() { return TConstArrayView<FHullPart>(GloamSaltStairLocal::PartRows, UE_ARRAY_COUNT(GloamSaltStairLocal::PartRows)); }

FText GloamSaltStair::HullName(EHull Hull)
{
	switch (Hull)
	{
	case EHull::Ribs:    return LOCTEXT("Ribs", "A ship down to its ribs");
	case EHull::Ferry:   return LOCTEXT("Ferry", "A ferry that waits for the tide");
	case EHull::Netter:  return LOCTEXT("Netter", "A netter with its nets still up");
	case EHull::Tender:  return LOCTEXT("Tender", "A chart tender");
	case EHull::Gunboat: return LOCTEXT("Gunboat", "A gunboat, loaded");
	default:             return FText::GetEmpty();
	}
}

FText GloamSaltStair::HullVerb(EHull Hull)
{
	switch (Hull)
	{
	case EHull::Ferry:   return LOCTEXT("FerryVerb", "Ring for calm weather");
	case EHull::Netter:  return LOCTEXT("NetterVerb", "Let the nets go");
	case EHull::Tender:  return LOCTEXT("TenderVerb", "Read the chart");
	case EHull::Gunboat: return LOCTEXT("GunboatVerb", "Fire over the bow");
	default:             return FText::GetEmpty();
	}
}

FText GloamSaltStair::HullLine(EHull Hull)
{
	switch (Hull)
	{
	case EHull::Ferry:   return LOCTEXT("FerryLine", "The wind holds its breath");
	case EHull::Netter:  return LOCTEXT("NetterLine", "Nets, before bow and stern");
	case EHull::Tender:  return LOCTEXT("TenderLine", "Somebody has marked where things went down");
	case EHull::Gunboat: return LOCTEXT("GunboatLine", "Stand clear of the bow");
	default:             return FText::GetEmpty();
	}
}

FVector GloamSaltStair::FShip::ToWorld(const FVector& Heart, const FVector& Local) const
{
	// The tall side is always the one away from the camera: +Y of a ship along X, +X of one along Y.
	const double Keel = bTurned ? -Local.X : Local.X;
	return Heart + (Along.X != 0 ? FVector(Keel, Local.Y, Local.Z) : FVector(Local.Y, -Keel, Local.Z));
}

float GloamSaltStair::FShip::YawOf(float Local) const { return static_cast<float>(FRotator::NormalizeAxis((bTurned ? 180.f - Local : Local) + (Along.X != 0 ? 0.f : -90.f))); }

const GloamSaltStair::FFindRow& GloamSaltStair::Of(EFind What) { return GloamSaltStairLocal::Finds[FMath::Clamp(static_cast<int32>(What), 0, static_cast<int32>(EFind::Count) - 1)]; }

GloamSaltStair::EFind GloamSaltStair::FindOf(const char* Id)
{
	for (const FFindRow& Row : GloamSaltStairLocal::Finds) { if (Id && std::strcmp(Id, Row.Id) == 0) { return Row.What; } }
	return EFind::Count;
}

FText GloamSaltStair::FindName(EFind What)
{
	switch (What)
	{
	case EFind::SeaChest:  return LOCTEXT("SeaChest", "A sea chest, dry inside");
	case EFind::Purse:     return LOCTEXT("Purse", "Somebody's wages, still counted");
	case EFind::SaltBlock: return LOCTEXT("SaltBlock", "Stair salt, a whole block of it");
	case EFind::Medicine:  return LOCTEXT("Medicine", "The surgeon's box");
	case EFind::Officer:   return LOCTEXT("Officer", "An officer's case, locked with care");
	case EFind::Holdfast:  return LOCTEXT("Holdfast", "Something holds the other end");
	case EFind::Logbook:   return LOCTEXT("Logbook", "A logbook, kept to the last evening");
	case EFind::Calm:      return LOCTEXT("Calm", "A bottle with a calm in it");
	case EFind::Powder:    return LOCTEXT("Powder", "Powder, and it fizzes. Away!");
	case EFind::Bones:     return LOCTEXT("Bones", "Bones, and what they held on to");
	default:               return FText::GetEmpty();
	}
}

FText GloamSaltStair::LogLine(int32 Seed)
{
	switch (static_cast<uint32>(Seed) % 7u)
	{
	case 0:  return LOCTEXT("Log0", "Eighth bell. The water is at the keel. The cook says it will be back by supper.");
	case 1:  return LOCTEXT("Log1", "We walked down three steps today. There is a fourth. Nobody likes the fourth.");
	case 2:  return LOCTEXT("Log2", "Buried the pay in four places, so that no single fool can lose it.");
	case 3:  return LOCTEXT("Log3", "The mate has gone to look for the sea. He took the good boots.");
	case 4:  return LOCTEXT("Log4", "Wind again from the same side. I have begun to wish it good morning.");
	case 5:  return LOCTEXT("Log5", "The crust bore Wilm, and the sledge, and Wilm again. It did not bear the ox.");
	default: return LOCTEXT("Log6", "If the tide comes back, ring twice. If it does not, ring anyway.");
	}
}

bool GloamSaltStair::AllFair()
{
	return SinkWarn >= GloamFair::Needs(GloamFair::OutOfLine(CellHalf)) && BoomWarn >= GloamFair::Needs(GloamFair::OutOfCircle(BoomReach))
		&& NetWarn >= GloamFair::Needs(GloamFair::OutOfCircle(NetReach)) && ShotWarn >= GloamFair::Needs(GloamFair::OutOfLine(ShotHalf))
		&& PowderWarn >= GloamFair::Needs(GloamFair::OutOfCircle(PowderReach));
}

// ---------------------------------------------------------------- The plan

GloamSaltStair::FPlan GloamSaltStair::Make(const FAsk& Ask)
{
	FPlan Out;
	Out.Seed = Ask.Seed;
	Out.Side = SideOf(Ask.Seed);
	if (Ask.Layout.Cells.Num() == 0) { return Out; }
	GloamSaltStairLocal::FMaker Maker(Ask, Out);
	Maker.AddShips();
	Maker.AddMounds();
	Maker.AddCrust();
	Maker.AddHolds();
	Maker.DealFinds();
	Maker.AddVanes();
	return Out;
}

FString GloamSaltStair::Check(const FAsk& Ask, const FPlan& Plan)
{
	using namespace GloamSaltStairLocal;
	const FGloamLayout& Layout = Ask.Layout;
	FSaltField Field(Ask);
	const int32 Pieces = Field.Pieces;
	TSet<FIntPoint> Used;
	auto Claim = [&](const FIntPoint& C) -> bool
	{
		if (Layout.At(C) != EGloamCell::Room || Ask.Taken.Contains(C) || Ask.KeepOpen.Contains(C) || Used.Contains(C)) { return false; }
		Used.Add(C);
		return true;
	};
	if (Plan.Ships.Num() > 3) { return TEXT("more than three ships"); }
	uint32 HullBits = 0;
	for (const FShip& Ship : Plan.Ships)
	{
		const uint32 Bit = 1u << static_cast<uint32>(Ship.Hull);
		if (Ship.Hull >= EHull::Count || (HullBits & Bit) != 0) { return TEXT("the same hull twice"); }
		HullBits |= Bit;
		for (int32 Index = -1; Index <= 1; ++Index) { if (!Claim(Ship.Cell(Index))) { return TEXT("a ship lies on something"); } }
		if (!Layout.IsOpen(Ship.Cell(-2)) || !Layout.IsOpen(Ship.Cell(2))) { return TEXT("a ship is shut at one end"); }
	}
	for (const FIntPoint& C : Plan.Crust)
	{
		if (!Claim(C)) { return TEXT("crust on something"); }
		if (Apart(C, Layout.Start) < FromStart || Apart(C, Layout.Exit) < 2) { return TEXT("crust beside the start or the hatch"); }
	}
	for (const FBuried& One : Plan.Buried)
	{
		if (One.Crust == INDEX_NONE && One.Ship == INDEX_NONE && !Claim(One.Cell)) { return TEXT("a mound on something"); }
		if (One.Crust != INDEX_NONE && (!Plan.Crust.IsValidIndex(One.Crust) || Plan.Crust[One.Crust] != One.Cell)) { return TEXT("a find under the wrong crust"); }
		if (!Layout.IsOpen(One.Rim) || Plan.Crust.Contains(One.Rim)) { return TEXT("a find without firm ground beside it"); }
		if (One.What >= EFind::Count) { return TEXT("a find of no kind"); }
	}
	for (const FIntPoint& C : Used) { Field.Open[Field.At(C)] = 0; }
	if (Field.Count() != Pieces) { return TEXT("the floor falls apart when all the crust has gone"); }
	for (const FIntPoint& C : Plan.Crust)
	{
		bool bGround = false;
		for (const FIntPoint& Way : Ways) { bGround = bGround || Field.Is(C + Way); }
		if (!bGround) { return TEXT("a hole nobody can reach into"); }
	}
	for (const FShip& Ship : Plan.Ships) { if (!Field.Is(Ship.Cell(-2)) || !Field.Is(Ship.Cell(2))) { return TEXT("something lies before the end of a ship"); } }
	return FString();
}

bool GloamSaltStair::OwnsTile(const FIntPoint& Cell) { return GloamSaltStairLocal::Tiles().Contains(Cell); }

void GloamSaltStair::SetTiles(const TArray<FIntPoint>& Cells)
{
	TSet<FIntPoint>& Set = GloamSaltStairLocal::Tiles();
	Set.Empty();
	for (const FIntPoint& C : Cells) { Set.Add(C); }
}

#undef LOCTEXT_NAMESPACE
