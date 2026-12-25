#include "World/GloamSkyRules.h"

#include "Rules/GloamConditions.h"
#include "Rules/GloamDice.h"
#include "World/GloamLayout.h"

#define LOCTEXT_NAMESPACE "GloamSkyRules"

const FIntPoint GloamSkyRules::Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

namespace GloamSkyRulesLocal
{
	using GloamDice::EWho;

	// Own dice of this part: from 100 on, the ones below belong to GloamBelow.
	constexpr int32 DiceEdge = 100;
	constexpr int32 DiceGap = 101;
	constexpr int32 DiceMast = 102;

	bool IsNear(const FIntPoint& A, const FIntPoint& B, int32 Reach) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)) <= Reach; }

	bool TouchesNook(const FGloamNook& Nook, const FIntPoint& C)
	{
		if (!Nook.IsValid()) { return false; }
		if (IsNear(Nook.Throat, C, 1) || IsNear(Nook.Door, C, 1)) { return true; }
		for (const FIntPoint& Cell : Nook.Cells) { if (IsNear(Cell, C, 1)) { return true; } }
		return false;
	}

	// Walls that something leans on, hides behind or shuts stay walls.
	bool HasToStay(const FGloamLayout& Layout, const FIntPoint& C)
	{
		if (Layout.GateInside.X >= 0 && (IsNear(Layout.GateInside, C, 1) || IsNear(Layout.GateOutside, C, 1))) { return true; }
		if (Layout.Levels.IsMouth(C, 1) || Layout.Levels.LevelOf(C) != 0) { return true; }
		for (const FGloamNook& Nook : Layout.Secrets) { if (TouchesNook(Nook, C)) { return true; } }
		return TouchesNook(Layout.Vault, C);
	}

	// Rock that can be reached from the rim of the grid without crossing the floor. A block of rock in the middle of a floor is none of it.
	TArray<bool> Outside(const FGloamLayout& Layout)
	{
		TArray<bool> Out;
		Out.Init(false, Layout.Cells.Num());
		TArray<FIntPoint> Queue;
		auto Add = [&](const FIntPoint& C)
		{
			if (!Layout.InGrid(C) || Layout.At(C) != EGloamCell::Void) { return; }
			bool& bSeen = Out[C.Y * Layout.Width + C.X];
			if (bSeen) { return; }
			bSeen = true;
			Queue.Add(C);
		};
		for (int32 X = 0; X < Layout.Width; ++X) { Add(FIntPoint(X, 0)); Add(FIntPoint(X, Layout.Height - 1)); }
		for (int32 Y = 0; Y < Layout.Height; ++Y) { Add(FIntPoint(0, Y)); Add(FIntPoint(Layout.Width - 1, Y)); }
		for (int32 Done = 0; Done < Queue.Num(); ++Done)
		{
			const FIntPoint Here = Queue[Done];
			for (const FIntPoint& Way : GloamSkyRules::Ways) { Add(Here + Way); }
		}
		return Out;
	}

	const FText& Nothing()
	{
		static const FText Empty;
		return Empty;
	}
}

// ---------------------------------------------------------------- Tables

const GloamSkyRules::FLight& GloamSkyRules::Light(EGloamSkyLight Which)
{
	static const FLight Rows[] =
	{
		// Morning: low and pale gold, long blue shadows.
		{ FLinearColor(1.00f, 0.82f, 0.58f), 7.5f, -25.f, 98.f, FLinearColor(0.46f, 0.64f, 0.95f), 3.0f, FLinearColor(0.085f, 0.100f, 0.120f), 0.f },
		// Noon: white from above, hardly a shadow.
		{ FLinearColor(1.00f, 0.96f, 0.88f), 10.f, -71.f, 60.f, FLinearColor(0.55f, 0.74f, 1.00f), 3.6f, FLinearColor(0.080f, 0.125f, 0.165f), -0.10f },
		// Dusk: copper from the other side.
		{ FLinearColor(1.00f, 0.50f, 0.24f), 7.0f, -21.f, -6.f, FLinearColor(0.50f, 0.44f, 0.82f), 2.7f, FLinearColor(0.095f, 0.055f, 0.070f), 0.f },
		// Moon: thin and blue. The lamps are what one sees by, but a foe in a corner stays a shape.
		{ FLinearColor(0.62f, 0.76f, 1.00f), 3.1f, -52.f, 66.f, FLinearColor(0.30f, 0.46f, 0.92f), 2.0f, FLinearColor(0.010f, 0.020f, 0.045f), 0.08f }
	};
	const int32 Index = static_cast<int32>(Which) - 1;
	return Rows[Index >= 0 && Index < static_cast<int32>(UE_ARRAY_COUNT(Rows)) ? Index : 1];
}

const GloamSkyRules::FWeather& GloamSkyRules::Weather(EGloamWeather Which)
{
	static const FWeather Rows[] =
	{
		//  light grey  mist    wet    fire  more  puddle sight wind
		{ 1.00f, 0.00f, 0.000f, false, 1.0f, 0.f, 1.0f, 0.f, 0.f },         // None
		{ 0.62f, 0.55f, 0.012f, true, 0.5f, 0.f, 1.0f, 0.f, 0.f },          // Rain
		{ 0.55f, 0.75f, 0.030f, false, 1.0f, 0.f, 1.0f, 600.f, 0.f },       // Fog
		{ 0.42f, 0.70f, 0.014f, true, 0.5f, 0.f, 1.0f, 0.f, 0.f },          // Storm: rain that strikes
		{ 0.95f, 0.10f, 0.004f, false, 1.0f, 0.f, 1.0f, 0.f, 200.f },       // Wind
		{ 1.25f, 0.00f, 0.002f, false, 1.0f, 1.f, 0.6f, 0.f, 0.f },         // HotSun
		{ 0.85f, 0.45f, 0.010f, false, 1.0f, 0.f, 1.0f, 0.f, 0.f }          // Snow
	};
	const int32 Index = static_cast<int32>(Which);
	return Rows[Index >= 0 && Index < static_cast<int32>(UE_ARRAY_COUNT(Rows)) ? Index : 0];
}

float GloamSkyRules::Stay(EGloamWeather Which, EGloamElement Element, float Seconds)
{
	if (Seconds <= 0.f) { return Seconds; }
	const FWeather& Row = Weather(Which);
	if (Element == EGloamElement::Ember) { return Seconds * Row.FireShare + Row.FireMore; }
	return Element == EGloamElement::Brine ? Seconds * Row.PuddleShare : Seconds;
}

FText GloamSkyRules::RuleOf(EGloamWeather Which)
{
	switch (Which)
	{
	case EGloamWeather::Rain:   return LOCTEXT("Rain", "Rain: everyone is wet. Fire on the ground burns half as long.");
	case EGloamWeather::Fog:    return LOCTEXT("Fog", "Fog: nobody sees further than six meters, neither you nor they.");
	case EGloamWeather::Storm:  return LOCTEXT("Storm", "Storm: lightning strikes the highest thing. Everyone is wet.");
	case EGloamWeather::Wind:   return LOCTEXT("Wind", "Wind: it carries gas, fire and slow shots with it.");
	case EGloamWeather::HotSun: return LOCTEXT("HotSun", "Hot sun: puddles dry fast, fire burns a second longer.");
	case EGloamWeather::Snow:   return LOCTEXT("Snow", "Snow: footprints tell who went where.");
	default:                    return GloamSkyRulesLocal::Nothing();
	}
}

// ---------------------------------------------------------------- Wind and lightning

FVector GloamSkyRules::Carry(const FVector& Wind, float Speed)
{
	const float Share = FMath::Clamp((FastShot - Speed) / (FastShot - SlowShot), 0.f, 1.f);
	return FVector(Wind.X, Wind.Y, 0.0) * (0.5 * Share);
}

FVector GloamSkyRules::Drift(const FVector& Wind, EGloamElement Element)
{
	return Element == EGloamElement::Ember || Element == EGloamElement::Force ? FVector(Wind.X, Wind.Y, 0.0) * 0.35 : FVector::ZeroVector;
}

float GloamSkyRules::Gust(float Clock) { return 0.95f + 0.16f * FMath::Sin(Clock * 0.71f) + 0.09f * FMath::Sin(Clock * 1.93f + 1.f); }

int32 GloamSkyRules::Highest(TConstArrayView<FTall> All, const FVector& Around, float Reach)
{
	int32 Best = INDEX_NONE;
	double BestFar = 0.0;
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		const double Far = FVector::DistSquared2D(All[Index].At, Around);
		if (Far > FMath::Square(double(Reach))) { continue; }
		const float More = Best == INDEX_NONE ? 1.f : All[Index].High - All[Best].High;
		if (Best == INDEX_NONE || More > 1.f || (More > -1.f && Far < BestFar)) { Best = Index; BestFar = Far; }
	}
	return Best;
}

float GloamSkyRules::FoeTaste(EGloamSkyLight Hour, EGloamWeather Sky, EGloamFoeKind Kind)
{
	if (Hour == EGloamSkyLight::Roof) { return 1.f; }
	float Share = 1.f;
	if (GloamConditions::IsLightShy(Kind)) { Share = Hour == EGloamSkyLight::Noon ? 0.5f : Hour == EGloamSkyLight::Morning ? 0.8f : Hour == EGloamSkyLight::Dusk ? 1.2f : 1.6f; }
	else if (Kind == EGloamFoeKind::GlassHeron || Kind == EGloamFoeKind::RustBoar || Kind == EGloamFoeKind::LanternCrab) { Share = Hour == EGloamSkyLight::Moon ? 0.6f : 1.3f; }
	const bool bWings = Kind == EGloamFoeKind::CinderMoth || Kind == EGloamFoeKind::StarOwl || Kind == EGloamFoeKind::InkRay;
	const bool bWater = Kind == EGloamFoeKind::GutterEel || Kind == EGloamFoeKind::MirrorEelet || Kind == EGloamFoeKind::BellJelly || Kind == EGloamFoeKind::LanternCrab;
	switch (Sky)
	{
	case EGloamWeather::Rain:   Share *= bWater ? 1.5f : Kind == EGloamFoeKind::CinderMoth ? 0.4f : 1.f; break;
	case EGloamWeather::Storm:  Share *= bWater ? 1.4f : bWings ? 0.3f : 1.f; break;
	case EGloamWeather::Wind:   Share *= bWings ? 0.5f : 1.f; break;
	case EGloamWeather::HotSun: Share *= bWater ? 0.5f : Kind == EGloamFoeKind::CinderMoth ? 1.5f : 1.f; break;
	case EGloamWeather::Snow:   Share *= bWater ? 0.6f : Kind == EGloamFoeKind::KelpHound ? 1.3f : 1.f; break;
	default: break;
	}
	return Share;
}

// ---------------------------------------------------------------- The edge

TArray<FIntPoint> GloamSkyRules::Edges(const FGloamLayout& Layout, int32 Seed)
{
	using namespace GloamSkyRulesLocal;
	TArray<FIntPoint> Out;
	// A causeway is an edge all round already, and the harbour is no floor.
	if (Layout.Cells.Num() == 0 || Layout.Style == EGloamFloorStyle::Causeways || Layout.Style == EGloamFloorStyle::Mooring) { return Out; }
	const TArray<bool> bOutside = Outside(Layout);
	auto IsOut = [&](const FIntPoint& C) { return !Layout.InGrid(C) || bOutside[C.Y * Layout.Width + C.X]; };
	FRandomStream Dice = GloamDice::Stream(Seed, EWho::Sky, DiceEdge);

	TSet<FIntPoint> Seen;
	TArray<FIntPoint> Shut;                             // stretches the dice left as wall, for a floor that would have no edge at all
	auto Take = [&](const FIntPoint& C, TArray<FIntPoint>& List)
	{
		bool bIn = false;
		Seen.Add(C, &bIn);
		if (!bIn) { List.Add(C); }
	};
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FIntPoint Way = Ways[Side];
		const bool bAlongY = Way.X != 0;
		const int32 Rows = bAlongY ? Layout.Width : Layout.Height;
		const int32 Length = bAlongY ? Layout.Height : Layout.Width;
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			int32 Left = 0;                             // cells until the dice are asked again
			bool bOpen = false;
			for (int32 Walk = 0; Walk < Length; ++Walk)
			{
				const FIntPoint Cell = bAlongY ? FIntPoint(Row, Walk) : FIntPoint(Walk, Row);
				const FIntPoint Next = Cell + Way;
				// Two cells deep at least: a slit between two rooms would let everybody shoot from one into the other.
				const bool bFits = Layout.IsOpen(Cell) && Layout.InGrid(Next) && Layout.At(Next) == EGloamCell::Void && IsOut(Next)
					&& !Layout.IsOpen(Next + Way) && IsOut(Next + Way) && !HasToStay(Layout, Next);
				if (!bFits) { Left = 0; continue; }
				if (Left <= 0)
				{
					Left = Dice.RandRange(3, 7);
					bOpen = Dice.FRand() < EdgeShare;
				}
				--Left;
				if (bOpen) { Take(Next, Out); }
				else { Shut.AddUnique(Next); }
			}
		}
	}
	if (Out.Num() < 6) { for (const FIntPoint& C : Shut) { Take(C, Out); } }

	// The outer corner between two edges, or the post there would be as high as a wall.
	const int32 Straight = Out.Num();
	const TSet<FIntPoint> Sides(Out);
	for (int32 Index = 0; Index < Straight; ++Index)
	{
		for (const FIntPoint& Way : Ways)
		{
			const FIntPoint Corner = Out[Index] + Way;
			if (Seen.Contains(Corner) || !Layout.InGrid(Corner) || Layout.At(Corner) != EGloamCell::Void || !IsOut(Corner) || HasToStay(Layout, Corner)) { continue; }
			// It lies between this edge and another one, and both belong to the same open cell.
			for (const FIntPoint& Across : { FIntPoint(Way.Y, Way.X), FIntPoint(-Way.Y, -Way.X) })
			{
				if (!Sides.Contains(Corner + Across) || !Layout.IsOpen(Out[Index] + Across)) { continue; }
				Take(Corner, Out);
				break;
			}
		}
	}
	return Out;
}

TMap<FIntPoint, uint8> GloamSkyRules::Gaps(const FGloamLayout& Layout, const TSet<FIntPoint>& EdgeCells, int32 Seed)
{
	using namespace GloamSkyRulesLocal;
	struct FPlace { FIntPoint Cell; int32 Side; };
	TArray<FPlace> Places;
	const bool bPads = Layout.Style == EGloamFloorStyle::Causeways;
	auto IsRail = [&](const FIntPoint& Cell, int32 Side)
	{
		if (!Layout.IsOpen(Cell)) { return false; }
		const FIntPoint Next = Cell + Ways[Side];
		return bPads ? !Layout.IsOpen(Next) && !HasToStay(Layout, Next) : EdgeCells.Contains(Next);
	};
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
	{
		const FIntPoint Cell(Index % Layout.Width, Index / Layout.Width);
		if (IsNear(Cell, Layout.Start, 2)) { continue; }
		for (int32 Side = 0; Side < 4; ++Side) { if (IsRail(Cell, Side)) { Places.Add({ Cell, Side }); } }
	}
	TMap<FIntPoint, uint8> Out;
	if (Places.Num() == 0) { return Out; }
	FRandomStream Dice = GloamDice::Stream(Seed, EWho::Sky, DiceGap);
	for (int32 Index = Places.Num() - 1; Index > 0; --Index) { Places.Swap(Index, Dice.RandRange(0, Index)); }
	const int32 Wanted = FMath::Clamp(Places.Num() / 9, 2, 12);
	TArray<FIntPoint> Made;
	for (const FPlace& Place : Places)
	{
		if (Made.Num() >= Wanted) { break; }
		bool bClose = false;
		for (const FIntPoint& Other : Made) { bClose |= IsNear(Other, Place.Cell, 4); }
		if (bClose) { continue; }
		Made.Add(Place.Cell);
		Out.FindOrAdd(Place.Cell) |= SideBit[Place.Side];
		// Two cells wide where there is room for it.
		const FIntPoint Along(FMath::Abs(Ways[Place.Side].Y), FMath::Abs(Ways[Place.Side].X));
		if (Dice.FRand() < 0.5f && IsRail(Place.Cell + Along, Place.Side)) { Out.FindOrAdd(Place.Cell + Along) |= SideBit[Place.Side]; }
	}
	return Out;
}

TArray<FIntPoint> GloamSkyRules::Masts(const FGloamLayout& Layout, int32 Seed)
{
	using namespace GloamSkyRulesLocal;
	TArray<FIntPoint> Out;
	FRandomStream Dice = GloamDice::Stream(Seed, EWho::Sky, DiceMast);
	auto IsKept = [&](const FIntPoint& C)
	{
		for (const FIntPoint& One : { Layout.Start, Layout.Exit, Layout.EventCell, Layout.ShrineCell, Layout.BossCell, Layout.GateInside, Layout.GateOutside }) { if (C == One) { return true; } }
		if (Layout.LampCells.Contains(C) || Layout.ChestCells.Contains(C) || Layout.Ways.Kept.Contains(C) || Layout.Ways.Hatches.Contains(C)) { return true; }
		for (const FIntPoint& Hazard : Layout.HazardCells) { if (IsNear(Hazard, C, 1)) { return true; } }
		for (const FGloamNook& Nook : Layout.Secrets) { if (Nook.Door == C) { return true; } }
		return Layout.Vault.Door == C || Layout.Levels.IsMouth(C, 1) || Layout.Levels.LevelOf(C) != 0;
	};
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		const FGloamRoom& One = Layout.Rooms[Room];
		const float Roll = Dice.FRand();                // asked for every room, so that one room does not move the dice of the next
		const int32 From = Dice.RandRange(0, 1023);
		if (One.Cells.Num() < 9 || One.bHub || Roll > 0.55f) { continue; }
		for (int32 Step = 0; Step < One.Cells.Num(); ++Step)
		{
			const FIntPoint C = One.Cells[(From + Step) % One.Cells.Num()];
			if (C == One.Centre || !Layout.IsOpen(C) || IsKept(C)) { continue; }
			// In a corner of the room, away from its doors, so that nothing has to walk round it.
			int32 Closed = 0;
			bool bDoor = false;
			for (const FIntPoint& Way : Ways)
			{
				Closed += Layout.IsOpen(C + Way) ? 0 : 1;
				bDoor |= Layout.At(C + Way) == EGloamCell::Passage;
			}
			if (Closed != 2 || bDoor || Layout.IsOpen(C + Ways[0]) == Layout.IsOpen(C + Ways[2])) { continue; }
			Out.Add(C);
			break;
		}
	}
	return Out;
}

bool GloamSkyRules::GoesOver(float CapsuleRadius, float Speed, bool bSpecial)
{
	return !bSpecial && !GloamConditions::IsLarge(CapsuleRadius) && Speed >= PushOver;
}

#undef LOCTEXT_NAMESPACE
