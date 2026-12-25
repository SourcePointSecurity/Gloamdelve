#include "Ui/GloamFloorMapSigns.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "World/GloamDoors.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamFloorState.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamGreatSights.h"
#include "World/GloamHatchesBelow.h"
#include "World/GloamLayout.h"
#include "World/GloamRestRooms.h"
#include "World/GloamSideDelves.h"
#include "World/GloamUsable.h"

#include "Engine/World.h"
#include "EngineUtils.h"

namespace GloamFloorMapSignsLocal
{
	constexpr double SameThing = 170.0;             // cm: two marks so near mean one thing

	// Which sign a usable thing gets. By name, so that a new kind of chest or shrine is marked without a change here.
	EGloamMapSign SignOf(EGloamUsable Kind)
	{
		static const TArray<EGloamMapSign> Table = []
		{
			TArray<EGloamMapSign> Made;
			const UEnum* Names = StaticEnum<EGloamUsable>();
			for (int32 Index = 0; Index < GloamCount<EGloamUsable>(); ++Index)
			{
				const FString Name = Names->GetNameStringByValue(Index);
				EGloamMapSign Sign = EGloamMapSign::Count;
				if (Name.Contains(TEXT("Shrine"))) { Sign = EGloamMapSign::Shrine; }
				else if (Name.Contains(TEXT("Chest")) || Name == TEXT("Stash")) { Sign = EGloamMapSign::Chest; }
				else if (Name == TEXT("HomeBell") || Name == TEXT("MooringBell")) { Sign = EGloamMapSign::Bell; }
				else if (Name == TEXT("Folk") || Name == TEXT("TraderBarge") || Name == TEXT("SmugglerCart")) { Sign = EGloamMapSign::Folk; }
				Made.Add(Sign);
			}
			return Made;
		}();
		return Table.IsValidIndex(GloamIndex(Kind)) ? Table[GloamIndex(Kind)] : EGloamMapSign::Count;
	}
}

void FGloamMapSigns::Forget()
{
	Spots.Reset();
	Bars.Reset();
	Named.Reset();
	Points.Reset();
	Ways.Reset();
}

int32 FGloamMapSigns::CountOf(EGloamMapSign Sign) const
{
	int32 Sum = 0;
	for (const FGloamMapSpot& One : Spots) { Sum += One.Sign == Sign ? 1 : 0; }
	return Sum;
}

void FGloamMapSigns::Span(const FGloamMapSheet& Sheet, FVector2f& OutLow, FVector2f& OutHigh) const
{
	OutLow = Sheet.Low;
	OutHigh = Sheet.High;
	if (Sheet.IsEmpty()) { return; }
	for (const FGloamMapSpot& One : Spots)
	{
		if (!One.bHunted) { continue; }
		const FVector2f P = GloamFloorMap::Turn(One.At.X, One.At.Y);
		OutLow = FVector2f(FMath::Min(OutLow.X, P.X - 1.f), FMath::Min(OutLow.Y, P.Y - 1.f));
		OutHigh = FVector2f(FMath::Max(OutHigh.X, P.X + 1.f), FMath::Max(OutHigh.Y, P.Y + 1.f));
	}
}

FGloamMapSpot& FGloamMapSigns::Put(EGloamMapSign Sign, const FVector2f& At)
{
	FGloamMapSpot& One = Spots.AddDefaulted_GetRef();
	One.Sign = Sign;
	One.At = At;
	return One;
}

int32 FGloamMapSigns::NamedNear(const FVector& At, double Reach) const
{
	for (const FNamed& One : Named) { if (FVector::DistSquared2D(One.At, At) < FMath::Square(Reach)) { return One.Spot; } }
	return INDEX_NONE;
}

void FGloamMapSigns::Hunt(AGloamGameMode& Mode, const FGloamFloorInfo& Info, EGloamMapSign Sign, const FVector& At)
{
	FVector Shown = At;
	if (!AGloamLevelsKeeper::PlaceMark(&Mode, Shown)) { return; }           // on another level than the page, and the page is not the hero's
	Named.Add({ At, Spots.Num() });
	FGloamMapSpot& One = Put(Sign, GloamFloorMap::CellsOf(Info, Shown));
	One.bHunted = true;
	One.bAway = FVector::DistSquared2D(Shown, At) > 1.0;
}

void FGloamMapSigns::Gather(AGloamGameMode& Mode, const FGloamMapSheet& Sheet)
{
	using namespace GloamFloorMapSignsLocal;
	using GloamFloorMap::CellsOf;
	using GloamFloorMap::MidOf;
	Forget();
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	if (!GloamFloorMap::IsSomewhere(Info) || Sheet.Width != Info.Width || Sheet.Height != Info.Height) { return; }
	const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
	const FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(Mode);
	const bool bInside = FGloamExtrasHand::IsInside(&Mode);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	// Something that stands in a cell, shown once the cell has been seen.
	auto Found = [&](EGloamMapSign Sign, const FIntPoint& Cell) -> FGloamMapSpot*
	{
		if (!Sheet.IsSeen(Cell)) { return nullptr; }
		Named.Add({ Info.CellToWorld(Cell), Spots.Num() });
		return &Put(Sign, MidOf(Cell));
	};

	// ---- Ways in, out and on.
	if (bInside) { Found(EGloamMapSign::SideDoor, Info.Start); }             // the way back; the prize is one of the places
	else
	{
		// Not one of the named things: a place that asks for him there is meant for itself.
		if (!Info.IsMooring() && Sheet.IsSeen(Info.Start)) { Put(EGloamMapSign::Start, MidOf(Info.Start)); }
		const AGloamHatchesBelow* Below = AGloamHatchesBelow::Find(&Mode);
		const bool bPlates = Below && Below->Num() == Info.MoreExits.Num() + 1;             // else one could not be placed, and nobody can say which is which
		for (int32 Index = 0; Index <= Info.MoreExits.Num(); ++Index)
		{
			const bool bRead = bPlates && Below->IsRead(Index);
			FGloamMapSpot* One = Found(bRead ? EGloamMapSign::HatchRead : EGloamMapSign::Hatch, Index == 0 ? Info.Exit : Info.MoreExits[Index - 1]);
			if (One && bPlates) { One->Which = Index; }
		}
	}
	if (const AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(&Mode))
	{
		Levels->AddMarks(Ways, GloamFloorMap::Trial().bWhole);
		for (const FGloamLinkMark& Way : Ways) { Put(Way.bUp ? EGloamMapSign::WayUp : EGloamMapSign::WayDown, MidOf(Way.Cell)).bPale = !Way.bOpen; }
	}

	// ---- What stands on the floor.
	if (Info.Event != EGloamEvent::None) { Found(EGloamMapSign::Event, Info.EventCell); }
	if (Info.Below.Machine != EGloamMachineKind::None) { Found(EGloamMapSign::Machine, Info.Below.MachineCell); }
	for (const FIntPoint& Pool : Info.Below.Pools) { Found(EGloamMapSign::Pool, Pool); }
	if (const AGloamSideDoor* Door = AGloamSideDoor::Find(&Mode))
	{
		const UGloamSideDelves* Sides = UGloamSideDelves::Get(&Mode);
		if (FGloamMapSpot* One = Found(EGloamMapSign::SideDoor, Info.WorldToCell(Door->GetPlace()))) { One->bPale = Sides && Sides->IsSpent(); }
	}
	if (const AGloamRestRoom* Rest = AGloamRestRoom::Find(&Mode)) { Found(EGloamMapSign::Rest, Info.WorldToCell(Rest->GetPlace())); }
	for (TActorIterator<AGloamUsable> It(Mode.GetWorld()); It; ++It)
	{
		// Used ones are not ready any more. A shut side room has no open cells yet, so nothing in it is given away.
		const EGloamMapSign Sign = SignOf(It->GetKind());
		if (Sign == EGloamMapSign::Count || !It->CanUse()) { continue; }
		const FVector At = It->GetActorLocation();
		if (!Sheet.IsSeen(Info.WorldToCell(At)) || (Sign == EGloamMapSign::Folk && NamedNear(At, SameThing) != INDEX_NONE)) { continue; }
		Put(Sign, CellsOf(Info, At)).Thing = *It;
	}

	// ---- What is shut. Locks and bolts come from the plan of the doors, every other gate from the grid itself.
	if (const AGloamDoors* Doors = AGloamDoors::Find(&Mode))
	{
		for (const FGloamDoorPlan& Door : Doors->GetPlan().Doors)
		{
			const int32 Edges = FMath::Min(Door.At.Inside.Num(), Door.At.Outside.Num());
			if (Edges == 0) { continue; }
			FVector Middle = FVector::ZeroVector;
			bool bSeen = false;
			for (int32 Edge = 0; Edge < Edges; ++Edge)
			{
				Middle += (Info.CellToWorld(Door.At.Inside[Edge]) + Info.CellToWorld(Door.At.Outside[Edge])) * (0.5 / Edges);
				bSeen |= Sheet.IsSeen(Door.At.Inside[Edge]) || Sheet.IsSeen(Door.At.Outside[Edge]);
			}
			if (!bSeen) { continue; }
			if (Door.Use == EGloamDoorUse::Plain)
			{
				if (!Doors->ShutBetween(Info.CellToWorld(Door.At.Inside[Edges / 2]), Info.CellToWorld(Door.At.Outside[Edges / 2]))) { continue; }
				for (int32 Edge = 0; Edge < Edges; ++Edge) { Bars.Add({ Door.At.Inside[Edge], Door.At.Outside[Edge], EGloamMapBar::Door }); }
			}
			else if (Flow.IsGateShut(Door.At.Inside[0], Door.At.Outside[0]))
			{
				Named.Add({ Middle, Spots.Num() });
				Put(Door.Use == EGloamDoorUse::Lock ? EGloamMapSign::Lock : EGloamMapSign::Bolt, CellsOf(Info, Middle));
			}
		}
		Doors->AddMarks(Points);                    // the key, or the lock itself once he has the key
		for (const FVector& At : Points)
		{
			const int32 Known = NamedNear(At, 260.0);
			if (Spots.IsValidIndex(Known) && Spots[Known].Sign == EGloamMapSign::Lock) { Spots[Known].bHunted = true; Named.Add({ At, Known }); }
			else { Hunt(Mode, Info, EGloamMapSign::Key, At); }
		}
		Points.Reset();
	}
	if (Flow.IsLoaded())
	{
		for (int32 Y = Sheet.CellLow.Y - 1; Y <= Sheet.CellHigh.Y; ++Y)
		{
			for (int32 X = Sheet.CellLow.X - 1; X <= Sheet.CellHigh.X; ++X)
			{
				const FIntPoint A(X, Y);
				for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1) })
				{
					const FIntPoint B = A + Way;
					if (!(Sheet.IsSeen(A) || Sheet.IsSeen(B)) || !Info.IsOpen(A) || !Info.IsOpen(B) || !Flow.IsGateShut(A, B)) { continue; }
					Bars.Add({ A, B, EGloamMapBar::Gate });
					// One sign for each gate, however wide it is.
					const FIntPoint Beside(Way.Y, Way.X);
					if (Flow.IsGateShut(A - Beside, B - Beside) && (Sheet.IsSeen(A - Beside) || Sheet.IsSeen(B - Beside))) { continue; }
					int32 Long = 1;
					while (Long < 8 && Flow.IsGateShut(A + Beside * Long, B + Beside * Long)) { ++Long; }
					const FVector Middle = (Info.CellToWorld(A) + Info.CellToWorld(B)) * 0.5 + FVector(Beside.X, Beside.Y, 0.0) * ((Long - 1) * 0.5 * GloamConst::CellSize);
					if (NamedNear(Middle, 420.0) == INDEX_NONE) { Put(EGloamMapSign::Shut, CellsOf(Info, Middle)); }
				}
			}
		}
	}
	for (const FGloamBar& Bar : Layout.Ways.Silt)
	{
		if (Bar.Cells.Num() == 0 || !Flow.IsEdgeShut(Bar.Cells[0], Bar.Cells[0] + Bar.Way)) { continue; }          // dug through
		bool bSeen = false;
		FVector2f Middle = FVector2f::ZeroVector;
		for (const FIntPoint& Cell : Bar.Cells)
		{
			bSeen |= Sheet.IsSeen(Cell) || Sheet.IsSeen(Cell + Bar.Way);
			Middle += (MidOf(Cell) + MidOf(Cell + Bar.Way)) * (0.5f / Bar.Cells.Num());
		}
		if (!bSeen) { continue; }
		for (const FIntPoint& Cell : Bar.Cells) { Bars.Add({ Cell, Cell + Bar.Way, EGloamMapBar::Silt }); }
		Put(EGloamMapSign::Silt, Middle);
	}

	// ---- What asks for him, wherever it is.
	if (const AGloamGreatSight* Sight = AGloamGreatSight::Find(&Mode)) { Hunt(Mode, Info, EGloamMapSign::Landmark, Sight->GetWork().At); }
	FVector Beast;
	if (Mode.GetBeastPlace(Beast)) { Hunt(Mode, Info, EGloamMapSign::Beast, Beast); }
	Mode.GetMarks(Points);
	for (const FVector& At : Points)
	{
		// One of the things above: that one is meant.
		const int32 Known = NamedNear(At, SameThing);
		if (Spots.IsValidIndex(Known)) { Spots[Known].bHunted = true; }
		else { Hunt(Mode, Info, EGloamMapSign::Place, At); }
	}
	if (Hero && GloamFloorMap::IsMarked(Hero->Data(), Info, bInside)) { Hunt(Mode, Info, EGloamMapSign::Own, Info.CellToWorld(Hero->Data().Below.MarkCell)); }

	if (GloamFloorMap::Trial().bSample)
	{
		// The console: one of each on the cells he has seen, a few apart.
		int32 Next = 0;
		for (int32 Index = 0; Index < Sheet.Width * Sheet.Height && Next < GloamCount<EGloamMapSign>(); ++Index)
		{
			const FIntPoint Cell(Index % Sheet.Width, Index / Sheet.Width);
			if (Sheet.IsSeen(Cell) && Cell.X % 3 == 1 && Cell.Y % 3 == 1) { Put(static_cast<EGloamMapSign>(Next++), MidOf(Cell)); }
		}
	}
	Named.Reset();                                  // the numbers in it end with the order
	Points.Reset();
	Spots.StableSort([](const FGloamMapSpot& A, const FGloamMapSpot& B) { return GloamFloorMap::Row(A.Sign).Rank < GloamFloorMap::Row(B.Sign).Rank; });
}

// ---------------------------------------------------------------- Helpers

FGloamMapAsk GloamFloorMap::AskOf(AGloamGameMode& Mode)
{
	FGloamMapAsk Ask;
	const AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(&Mode);
	Ask.Level = Levels ? Levels->ShownLevel() : 0;
	Ask.bWhole = Trial().bWhole;
	Ask.bSample = Trial().bSample;
	const AGloamFloorState* State = AGloamFloorState::Find(&Mode);
	Ask.Spreads = State ? State->HasSpread() : 0;
	return Ask;
}

bool GloamFloorMap::Renew(AGloamGameMode& Mode, FGloamMapSheet& Sheet)
{
	const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
	return Sheet.Renew(Mode.GetFloorInfo(), Layout.Levels, Layout.Ways, AskOf(Mode));
}

int32 GloamFloorMap::PickSign(const TArray<FGloamMapSpot>& Spots, const FVector2f& At, float Reach)
{
	int32 Best = INDEX_NONE;
	float Nearest = Reach;
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		// Sorted by rank: at the same distance the later one wins.
		const float Far = FVector2f::Distance(Turn(Spots[Index].At.X, Spots[Index].At.Y), At);
		if (Far <= Nearest + 0.01f) { Nearest = FMath::Min(Nearest, Far); Best = Index; }
	}
	return Best;
}

int32 GloamFloorMap::NextSign(const TArray<FGloamMapSpot>& Spots, int32 Now, const FVector2f& From)
{
	// Ordered by distance, then by place in the list, so that every sign has its turn once.
	auto FarOf = [&](int32 Index) { return FVector2f::DistSquared(Spots[Index].At, From); };
	auto After = [&](int32 A, int32 B) { return FarOf(A) != FarOf(B) ? FarOf(A) > FarOf(B) : A > B; };
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		if (Spots.IsValidIndex(Now) && !After(Index, Now)) { continue; }
		if (Best == INDEX_NONE || After(Best, Index)) { Best = Index; }
	}
	return Best;
}
