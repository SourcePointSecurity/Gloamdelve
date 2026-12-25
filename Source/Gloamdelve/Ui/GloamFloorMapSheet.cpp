#include "Ui/GloamFloorMapSheet.h"

#include "GloamRules.h"
#include "Misc/Crc.h"
#include "Ui/GloamStyle.h"
#include "World/GloamFloorPlan.h"
#include "World/GloamLevels.h"

// ---------------------------------------------------------------- The sheet

void FGloamMapSheet::Forget()
{
	Look.Reset();
	Walls.Reset();
	Water.Reset();
	Width = Height = SeenCells = 0;
	CellLow = FIntPoint(0, 0);
	CellHigh = FIntPoint(-1, -1);
	Low = High = FVector2f::ZeroVector;
	bAnyWater = bAnyDeep = false;
	bMade = false;
	Stamp = 0;
}

bool FGloamMapSheet::Renew(const FGloamFloorInfo& Info, const FGloamLevelPlan& Levels, const FGloamFloorPlan& Ways, const FGloamMapAsk& Ask)
{
	const int32 Count = Info.Width * Info.Height;
	if (Info.Width <= 0 || Info.Height <= 0 || Info.Cells.Num() != Count)
	{
		const bool bWas = bMade;
		Forget();
		return bWas;
	}

	// One number over everything the picture is made of. A few thousand bytes.
	const int32 Facts[] = { Info.Floor, Info.Seed, Info.Width, Info.Height, Ask.Level, Ask.bWhole ? 1 : 0, Ask.bSample ? 1 : 0, Ask.Spreads, Levels.Levels.Num() };
	uint32 Now = FCrc::MemCrc32(Facts, sizeof(Facts));
	Now = FCrc::MemCrc32(Info.Cells.GetData(), Count * static_cast<int32>(sizeof(EGloamCell)), Now);
	if (Info.Seen.Num() > 0) { Now = FCrc::MemCrc32(Info.Seen.GetData(), Info.Seen.Num() * static_cast<int32>(sizeof(bool)), Now); }
	if (Info.Below.Water.Num() > 0) { Now = FCrc::MemCrc32(Info.Below.Water.GetData(), Info.Below.Water.Num() * static_cast<int32>(sizeof(EGloamWater)), Now); }
	if (Ways.Soak.Num() > 0) { Now = FCrc::MemCrc32(Ways.Soak.GetData(), Ways.Soak.Num() * static_cast<int32>(sizeof(EGloamSoak)), Now); }
	if (bMade && Now == Stamp) { return false; }
	Stamp = Now;
	bMade = true;

	Width = Info.Width;
	Height = Info.Height;
	Level = Ask.Level;
	SeenCells = 0;
	bAnyWater = bAnyDeep = false;
	Look.SetNumUninitialized(Count, EAllowShrinking::No);
	Walls.SetNumUninitialized(Count, EAllowShrinking::No);
	Water.SetNumUninitialized(Count, EAllowShrinking::No);
	CellLow = FIntPoint(Width, Height);
	CellHigh = FIntPoint(-1, -1);
	FVector2f Least(TNumericLimits<float>::Max(), TNumericLimits<float>::Max());
	FVector2f Most(TNumericLimits<float>::Lowest(), TNumericLimits<float>::Lowest());
	const bool bFlat = Levels.IsFlat();
	for (int32 Y = 0; Y < Height; ++Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			const int32 Index = Y * Width + X;
			const FIntPoint Cell(X, Y);
			Look[Index] = Unseen;
			Walls[Index] = 0;
			Water[Index] = EGloamWater::Dry;
			if (!Info.IsOpen(Cell) || !(Ask.bWhole || (Info.Seen.IsValidIndex(Index) && Info.Seen[Index])) || (!bFlat && Levels.LevelOf(Cell) != Level)) { continue; }
			Look[Index] = Info.Cells[Index] == EGloamCell::Room ? Room : Passage;
			uint8 Bits = 0;
			if (!Info.IsOpen(FIntPoint(X - 1, Y))) { Bits |= WallLowX; }
			if (!Info.IsOpen(FIntPoint(X + 1, Y))) { Bits |= WallHighX; }
			if (!Info.IsOpen(FIntPoint(X, Y - 1))) { Bits |= WallLowY; }
			if (!Info.IsOpen(FIntPoint(X, Y + 1))) { Bits |= WallHighY; }
			Walls[Index] = Bits;
			Water[Index] = Ask.bSample ? static_cast<EGloamWater>((X + Y) / 4 % GloamIndex(EGloamWater::Count)) : GloamFloorMap::WaterOf(Info, Ways, Index);
			++SeenCells;
			CellLow = FIntPoint(FMath::Min(CellLow.X, X), FMath::Min(CellLow.Y, Y));
			CellHigh = FIntPoint(FMath::Max(CellHigh.X, X), FMath::Max(CellHigh.Y, Y));
			const FVector2f P = GloamFloorMap::Turn(X + 0.5f, Y + 0.5f);
			Least = FVector2f(FMath::Min(Least.X, P.X), FMath::Min(Least.Y, P.Y));
			Most = FVector2f(FMath::Max(Most.X, P.X), FMath::Max(Most.Y, P.Y));
		}
	}
	// What has leaked since the hero came.
	for (int32 Index = 0; Index < FMath::Min(Ask.Spreads, Ways.Spread.Num()); ++Index)
	{
		const FIntPoint& Cell = Ways.Spread[Index];
		if (!IsSeen(Cell)) { continue; }
		EGloamWater& Depth = Water[Cell.Y * Width + Cell.X];
		if (Depth < EGloamWater::Knee) { Depth = EGloamWater::Knee; }
	}
	for (const EGloamWater Depth : Water) { bAnyWater |= Depth != EGloamWater::Dry; bAnyDeep |= Depth == EGloamWater::Deep; }
	Low = SeenCells > 0 ? Least - FVector2f(1.f, 1.f) : FVector2f::ZeroVector;
	High = SeenCells > 0 ? Most + FVector2f(1.f, 1.f) : FVector2f::ZeroVector;
	return true;
}

// ---------------------------------------------------------------- Helpers

FVector2f GloamFloorMap::Turn(float X, float Y)
{
	constexpr float K = 0.70710678f;
	return FVector2f((Y - X) * K, -(X + Y) * K);
}

FVector2f GloamFloorMap::TurnBack(const FVector2f& P)
{
	constexpr float K = 0.70710678f;
	return FVector2f((-P.X - P.Y) * K, (P.X - P.Y) * K);
}

FVector2f GloamFloorMap::CellsOf(const FGloamFloorInfo& Info, const FVector& At)
{
	return FVector2f(static_cast<float>(At.X) / GloamConst::CellSize + Info.Width * 0.5f, static_cast<float>(At.Y) / GloamConst::CellSize + Info.Height * 0.5f);
}

EGloamWater GloamFloorMap::WaterOf(const FGloamFloorInfo& Info, const FGloamFloorPlan& Ways, int32 Index)
{
	const EGloamWater Depth = Info.Below.WaterAt(Index);
	return Depth < EGloamWater::Knee && Ways.IsWet(Index) ? EGloamWater::Knee : Depth;      // one wades there, see GloamConditions
}

const TCHAR* GloamFloorMap::WaterWords(EGloamWater Depth)
{
	switch (Depth)
	{
	case EGloamWater::Ankle: return TEXT("Water to the ankles");
	case EGloamWater::Knee:  return TEXT("Water to the knees: walking is slower");
	case EGloamWater::Deep:  return TEXT("Deep water: no way through on foot");
	default:                 return TEXT("Dry ground");
	}
}

const FGloamMapSignRow& GloamFloorMap::Row(EGloamMapSign Sign)
{
	using S = EGloamMapSign;
	static const FGloamMapSignRow Rows[] =
	{
		{ S::Start,     TEXT("Where you came in"),    TEXT("ways in"),           FLinearColor(0.42f, 0.44f, 0.44f),  0 },
		{ S::Hatch,     TEXT("Hatch"),                TEXT("hatches"),           GloamStyle::Brass,                 14 },
		{ S::HatchRead, TEXT("Hatch, plate read"),    TEXT("hatches, read"),     GloamStyle::Brass,                 15 },
		{ S::WayDown,   TEXT("Way down"),             TEXT("ways down"),         FLinearColor(0.35f, 0.75f, 1.00f), 12 },
		{ S::WayUp,     TEXT("Way up"),               TEXT("ways up"),           GloamStyle::Amber,                 13 },
		{ S::Shut,      TEXT("Shut gate"),            TEXT("shut gates"),        FLinearColor(0.62f, 0.64f, 0.66f),  4 },
		{ S::Lock,      TEXT("Locked door"),          TEXT("locked doors"),      FLinearColor(0.95f, 0.66f, 0.22f),  9 },
		{ S::Bolt,      TEXT("Bolted door"),          TEXT("bolted doors"),      FLinearColor(0.62f, 0.64f, 0.66f),  8 },
		{ S::Silt,      TEXT("Silt to dig through"),  TEXT("walls of silt"),     FLinearColor(0.50f, 0.40f, 0.27f),  3 },
		{ S::Key,       TEXT("Opens the lock"),       TEXT("open the lock"),     FLinearColor(1.00f, 0.78f, 0.30f), 18 },
		{ S::Chest,     TEXT("Chest"),                TEXT("chests"),            FLinearColor(0.78f, 0.52f, 0.16f), 10 },
		{ S::Shrine,    TEXT("Shrine"),               TEXT("shrines"),           FLinearColor(0.85f, 0.92f, 0.88f), 11 },
		{ S::Event,     TEXT("Something here"),       TEXT("strange things"),    GloamStyle::Amber,                  7 },
		{ S::Landmark,  TEXT("Landmark"),             TEXT("landmarks"),         FLinearColor(0.90f, 0.88f, 0.80f),  6 },
		{ S::SideDoor,  TEXT("Side delve"),           TEXT("side delves"),       FLinearColor(0.45f, 0.95f, 0.75f), 16 },
		{ S::Rest,      TEXT("Fire to rest at"),      TEXT("fires"),             FLinearColor(1.00f, 0.42f, 0.12f),  5 },
		{ S::Machine,   TEXT("Great machine"),        TEXT("great machines"),    FLinearColor(0.70f, 0.74f, 0.80f), 17 },
		{ S::Pool,      TEXT("Still pool"),           TEXT("still pools"),       FLinearColor(0.30f, 0.62f, 0.95f),  2 },
		{ S::Bell,      TEXT("Bell"),                 TEXT("bells"),             FLinearColor(0.85f, 0.62f, 0.25f), 19 },
		{ S::Folk,      TEXT("Somebody to talk to"),  TEXT("people to talk to"), FLinearColor(0.76f, 0.73f, 0.66f),  1 },
		{ S::Beast,     TEXT("The marked beast"),     TEXT("marked beasts"),     GloamStyle::Coral,                 20 },
		{ S::Place,     TEXT("Look here"),            TEXT("places to look at"), GloamStyle::Amber,                 21 },
		{ S::Own,       TEXT("Your mark"),            TEXT("marks of yours"),    FLinearColor(0.95f, 0.93f, 0.88f), 22 },
	};
	static_assert(UE_ARRAY_COUNT(Rows) == static_cast<int32>(EGloamMapSign::Count), "One row for each sign");
	return Rows[Sign < EGloamMapSign::Count ? GloamIndex(Sign) : 0];
}

FString GloamFloorMap::Words(EGloamMapSign Sign, int32 Count, EGloamEvent Event)
{
	const FGloamMapSignRow& One = Row(Sign);
	if (Count > 1) { return FString::Printf(TEXT("%d %s"), Count, One.Many); }
	return Sign == EGloamMapSign::Event && Event != EGloamEvent::None ? GloamRules::EventName(Event).ToString() : FString(One.One);
}

// ---------------------------------------------------------------- The hero's own mark

bool GloamFloorMap::MayMark(const FGloamFloorInfo& Info, bool bInside) { return Info.Floor > 0 && !Info.IsMooring() && !bInside; }

bool GloamFloorMap::IsMarked(const FGloamHeroSave& Hero, const FGloamFloorInfo& Info, bool bInside)
{
	return MayMark(Info, bInside) && Hero.FloorVisits > 0 && Hero.Below.MarkVisit == Hero.FloorVisits && Info.InGrid(Hero.Below.MarkCell);
}

bool GloamFloorMap::SetMark(FGloamHeroSave& Hero, const FIntPoint& Cell)
{
	const bool bAway = Hero.Below.MarkVisit == Hero.FloorVisits && Hero.Below.MarkCell == Cell;
	Hero.Below.MarkVisit = bAway ? 0 : Hero.FloorVisits;
	Hero.Below.MarkCell = bAway ? FIntPoint(-1, -1) : Cell;
	return true;
}

// ---------------------------------------------------------------- The cursor

float GloamFloorMap::StrideFor(int32 Run) { return 1.f + FMath::Clamp(Run / 4, 0, 3); }

FVector2f GloamFloorMap::Along(const FVector2f& From, const FIntPoint& Way, float Stride, const FVector2f& Low, const FVector2f& High)
{
	const FVector2f To = From + FVector2f(static_cast<float>(Way.X), static_cast<float>(Way.Y)) * Stride;
	return FVector2f(FMath::Clamp(To.X, Low.X, FMath::Max(Low.X, High.X)), FMath::Clamp(To.Y, Low.Y, FMath::Max(Low.Y, High.Y)));
}

float GloamFloorMap::CellSizeFor(const FVector2f& Span, const FVector2f& Space, float Least, float Most)
{
	return FMath::Clamp(FMath::Min(Space.X / FMath::Max(1.f, Span.X), Space.Y / FMath::Max(1.f, Span.Y)), Least, Most);
}

FString GloamFloorMap::Clock(float Seconds)
{
	return Seconds < 60.f ? FString(TEXT("under a minute")) : FString::Printf(TEXT("%d min"), FMath::RoundToInt32(Seconds / 60.f));
}

GloamFloorMap::FTrial& GloamFloorMap::Trial()
{
	static FTrial Now;
	return Now;
}
