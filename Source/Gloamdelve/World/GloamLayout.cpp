#include "GloamLayout.h"
#include "Rules/GloamAtlas.h"

#include "GloamLayoutShapes4.h"
#include "GloamLayoutShapes5.h"
#include "GloamRules.h"
#include "GloamArenas.h"
#include "Foes/GloamGatekeepers.h"

namespace GloamLayoutLocal
{
	const FIntPoint Sides[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	constexpr int32 Side = GloamLayouts::MaxSide;

	// A 72 x 72 sheet to carve on. The outermost cells always stay closed.
	struct FCarver
	{
		TArray<EGloamCell> Cells;
		TArray<FGloamRoom> Rooms;
		TArray<FGloamNook> Secrets;
		FGloamNook Vault;
		bool bTurned = false;               // swaps X and Y, so one recipe gives two orientations

		FCarver() { Cells.Init(EGloamCell::Void, Side * Side); }

		FIntPoint Turn(const FIntPoint& C) const { return bTurned ? FIntPoint(C.Y, C.X) : C; }
		static bool Inside(const FIntPoint& C) { return C.X >= 1 && C.Y >= 1 && C.X < Side - 1 && C.Y < Side - 1; }
		EGloamCell Get(const FIntPoint& Local) const
		{
			const FIntPoint C = Turn(Local);
			return Inside(C) ? Cells[C.Y * Side + C.X] : EGloamCell::Void;
		}
		void Put(const FIntPoint& Local, EGloamCell Value)
		{
			const FIntPoint C = Turn(Local);
			if (Inside(C)) { Cells[C.Y * Side + C.X] = Value; }
		}

		// True when none of the cells, nor any cell touching them, is carved yet.
		bool IsClear(const TArray<FIntPoint>& Wanted) const
		{
			for (const FIntPoint& C : Wanted)
			{
				if (!Inside(Turn(C))) { return false; }
				for (int32 DY = -1; DY <= 1; ++DY)
				{
					for (int32 DX = -1; DX <= 1; ++DX)
					{
						if (Get(C + FIntPoint(DX, DY)) != EGloamCell::Void) { return false; }
					}
				}
			}
			return true;
		}

		int32 AddRoom(const TArray<FIntPoint>& Wanted, const FIntPoint& Centre, bool bHub = false)
		{
			FGloamRoom& Room = Rooms.AddDefaulted_GetRef();
			Room.Centre = Turn(Centre);
			Room.bHub = bHub;
			for (const FIntPoint& C : Wanted)
			{
				if (!Inside(Turn(C))) { continue; }
				Put(C, EGloamCell::Room);
				Room.Cells.Add(Turn(C));
			}
			return Rooms.Num() - 1;
		}

		void AddPassage(const FIntPoint& C)
		{
			if (Get(C) == EGloamCell::Void) { Put(C, EGloamCell::Passage); }
		}

		// Straight run of cells that always touch by a side.
		void AddLine(const FIntPoint& From, const FIntPoint& To)
		{
			FIntPoint C = From;
			const int32 LongX = FMath::Abs(To.X - From.X);
			const int32 LongY = FMath::Abs(To.Y - From.Y);
			const int32 StepX = To.X > From.X ? 1 : -1;
			const int32 StepY = To.Y > From.Y ? 1 : -1;
			int32 DoneX = 0;
			int32 DoneY = 0;
			AddPassage(C);
			while (DoneX < LongX || DoneY < LongY)
			{
				// Compare (DoneX + 0.5) / LongX with (DoneY + 0.5) / LongY without dividing.
				if (DoneY >= LongY || (DoneX < LongX && (2 * DoneX + 1) * LongY <= (2 * DoneY + 1) * LongX)) { C.X += StepX; ++DoneX; }
				else { C.Y += StepY; ++DoneY; }
				AddPassage(C);
			}
		}

		// Part of a circle, from one angle to a larger one.
		void AddArc(const FIntPoint& Middle, double Radius, double FromAngle, double ToAngle)
		{
			const int32 Steps = FMath::Max(2, FMath::CeilToInt32((ToAngle - FromAngle) * Radius / 2.0));
			FIntPoint Last = OnCircle(Middle, Radius, FromAngle);
			for (int32 Step = 1; Step <= Steps; ++Step)
			{
				const FIntPoint Next = OnCircle(Middle, Radius, FMath::Lerp(FromAngle, ToAngle, double(Step) / Steps));
				AddLine(Last, Next);
				Last = Next;
			}
		}

		static FIntPoint OnCircle(const FIntPoint& Middle, double Radius, double Angle)
		{
			return FIntPoint(Middle.X + FMath::RoundToInt32(Radius * FMath::Cos(Angle)),
				Middle.Y + FMath::RoundToInt32(Radius * FMath::Sin(Angle)));
		}
	};

	TArray<FIntPoint> Disc(const FIntPoint& Middle, double Radius)
	{
		TArray<FIntPoint> Out;
		const int32 Reach = FMath::CeilToInt32(Radius);
		for (int32 DY = -Reach; DY <= Reach; ++DY)
		{
			for (int32 DX = -Reach; DX <= Reach; ++DX)
			{
				if (DX * DX + DY * DY <= Radius * Radius) { Out.Add(Middle + FIntPoint(DX, DY)); }
			}
		}
		return Out;
	}

	TArray<FIntPoint> Box(const FIntPoint& Low, const FIntPoint& High)
	{
		TArray<FIntPoint> Out;
		for (int32 Y = Low.Y; Y <= High.Y; ++Y)
		{
			for (int32 X = Low.X; X <= High.X; ++X) { Out.Add(FIntPoint(X, Y)); }
		}
		return Out;
	}

	int32 RoomTarget(FRandomStream& Rng, int32 Floor)
	{
		return FMath::Clamp(GloamRules::RoomCount(Floor) + Rng.RandRange(-1, 1), GloamLayouts::MinRooms, 31);
	}

	template <typename T>
	void Shuffle(TArray<T>& List, FRandomStream& Rng)
	{
		for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Rng.RandRange(0, Index)); }
	}

	// A room outline around a middle cell, from a closet of 2 x 2 to a hall of 10 x 10. Everything but a closet has all
	// eight cells around the middle.
	TArray<FIntPoint> RoomShape(FRandomStream& Rng, const FIntPoint& Middle, int32 Reach)
	{
		const float Roll = Rng.FRand();
		const int32 Kind = Rng.RandRange(0, 5);
		const int32 Less = Rng.RandRange(0, 1);
		if (Roll < 0.10f) { return Box(Middle, Middle + FIntPoint(1, 1)); }
		int32 Half = Roll < 0.32f ? 1 : (Roll < 0.66f ? 2 : (Roll < 0.88f ? 3 : 5));
		Half = FMath::Min(Half, Reach);
		if (Half >= 5)
		{
			TArray<FIntPoint> Hall = Box(Middle - FIntPoint(5, 5), Middle + FIntPoint(4, 4));
			// Bitten corners, so that the largest rooms are not plain squares.
			const int32 Bite = Kind % 3;
			Hall.RemoveAll([&Middle, Bite](const FIntPoint& C)
			{
				const FIntPoint Off = C - Middle;
				const int32 FromX = FMath::Min(Off.X + 5, 4 - Off.X);
				const int32 FromY = FMath::Min(Off.Y + 5, 4 - Off.Y);
				return FromX + FromY < Bite;
			});
			return Hall;
		}
		TArray<FIntPoint> Out;
		for (const FIntPoint& C : Box(Middle - FIntPoint(Half, Half), Middle + FIntPoint(Half, Half)))
		{
			const FIntPoint Off = C - Middle;
			const int32 X = FMath::Abs(Off.X);
			const int32 Y = FMath::Abs(Off.Y);
			bool bIn = X <= 1 && Y <= 1;
			switch (Kind)
			{
			case 0:  bIn |= Y <= FMath::Max(1, Half - Less); break;
			case 1:  bIn |= X * X + Y * Y <= (Half + 0.4) * (Half + 0.4); break;
			case 2:  bIn |= X + Y <= Half + Half / 2; break;
			case 3:  bIn |= X <= Half / 2 || Y <= Half / 2; break;
			case 4:  bIn |= Off.X < 2 || (Less == 0 ? Off.Y : -Off.Y) < 2; break;
			default: bIn |= X + Y < 2 * Half; break;
			}
			if (bIn) { Out.Add(C); }
		}
		return Out;
	}

	// The wanted outline, or smaller ones until something fits. Returns the room's index, or none.
	int32 FitRoom(FCarver& Out, FRandomStream& Rng, const FIntPoint& Middle, int32 Reach)
	{
		TArray<FIntPoint> Wanted = RoomShape(Rng, Middle, Reach);
		if (!Out.IsClear(Wanted)) { Wanted = Disc(Middle, 2.3); }
		if (!Out.IsClear(Wanted)) { Wanted = Disc(Middle, 1.5); }
		return Out.IsClear(Wanted) ? Out.AddRoom(Wanted, Middle) : INDEX_NONE;
	}

	// Rooms on circles around a central well, joined by arcs and spokes.
	void CarveRings(FCarver& Out, FRandomStream& Rng, int32 Target)
	{
		const FIntPoint Middle(Side / 2 - 1, Side / 2 - 1);
		Out.AddRoom(Disc(Middle, 3.3), Middle + FIntPoint(2, 0), true);
		for (const FIntPoint& C : Disc(Middle, 1.1)) { Out.Put(C, EGloamCell::Blocked); }

		TArray<double> Radii;
		const float Spread = Rng.FRand();
		if (Target <= 10 && Spread < 0.4f) { Radii = { 11.0 }; }
		else if (Target <= 14) { Radii = { 7.5, 15.0 }; }
		else if (Target <= 26 || Spread < 0.7f) { Radii = { 7.5, 15.0, 23.5 }; }
		else { Radii = { 7.5, 14.5, 22.0, 29.5 }; }

		// Longer circles hold more rooms.
		TArray<int32> Counts;
		double Around = 0.0;
		for (const double Radius : Radii) { Around += Radius; }
		int32 Left = Target - 1;
		for (int32 Circle = 0; Circle < Radii.Num(); ++Circle)
		{
			const int32 Share = Circle == Radii.Num() - 1 ? Left : FMath::Clamp(FMath::RoundToInt32((Target - 1) * Radii[Circle] / Around), 3, 5 + 5 * Circle);
			Counts.Add(FMath::Max(Share, 3));
			Left -= Share;
		}

		struct FPlaced { FIntPoint Centre; double Angle; };
		TArray<TArray<FPlaced>> Circles;
		for (int32 Circle = 0; Circle < Radii.Num(); ++Circle)
		{
			TArray<FPlaced>& Placed = Circles.AddDefaulted_GetRef();
			const int32 Count = Counts[Circle];
			const double Gap = UE_DOUBLE_TWO_PI / Count;
			const double Turn = Rng.FRand() * UE_DOUBLE_TWO_PI;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const double Angle = Turn + Gap * (Index + 0.24 * (Rng.FRand() - 0.5));
				const FIntPoint Centre = FCarver::OnCircle(Middle, Radii[Circle], Angle);
				if (FitRoom(Out, Rng, Centre, Circle == 0 ? 2 : 5) != INDEX_NONE) { Placed.Add({ Centre, Angle }); }
			}
		}

		for (int32 Circle = 0; Circle < Circles.Num(); ++Circle)
		{
			const TArray<FPlaced>& Placed = Circles[Circle];
			if (Placed.Num() < 2) { continue; }
			// One arc may be missing, so that the circle has two ends.
			const int32 Broken = Rng.FRand() < 0.5f ? Rng.RandRange(0, Placed.Num() - 1) : INDEX_NONE;
			for (int32 Index = 0; Index < Placed.Num(); ++Index)
			{
				if (Index == Broken) { continue; }
				const FPlaced& Here = Placed[Index];
				const FPlaced& Next = Placed[(Index + 1) % Placed.Num()];
				double ToAngle = Next.Angle;
				while (ToAngle <= Here.Angle) { ToAngle += UE_DOUBLE_TWO_PI; }
				Out.AddArc(Middle, Radii[Circle], Here.Angle, ToAngle);
			}

			// Spokes to the next circle in, or to the walk around the well.
			const int32 Spokes = FMath::Min(Placed.Num(), Rng.RandRange(2, 3) + Circle / 2);
			const int32 Offset = Rng.RandRange(0, Placed.Num() - 1);
			for (int32 Spoke = 0; Spoke < Spokes; ++Spoke)
			{
				const FPlaced& Outer = Placed[(Offset + Spoke * Placed.Num() / Spokes) % Placed.Num()];
				FIntPoint Inner = Middle + FIntPoint(FMath::RoundToInt32(3.0 * FMath::Cos(Outer.Angle)),
					FMath::RoundToInt32(3.0 * FMath::Sin(Outer.Angle)));
				if (Circle > 0)
				{
					int32 Best = MAX_int32;
					for (const FPlaced& Candidate : Circles[Circle - 1])
					{
						const FIntPoint Between = Candidate.Centre - Outer.Centre;
						const int32 Far = Between.X * Between.X + Between.Y * Between.Y;
						if (Far < Best) { Best = Far; Inner = Candidate.Centre; }
					}
				}
				Out.AddLine(Outer.Centre, Inner);
			}
		}
	}

	// Long parallel halls with side chambers and cross-passages.
	void CarveGalleries(FCarver& Out, FRandomStream& Rng, int32 Target)
	{
		Out.bTurned = Rng.FRand() < 0.5f;
		constexpr int32 Pitch = 13;
		const int32 Halls = FMath::Clamp(2 + (Target - 9) / 6 + (Rng.FRand() < 0.35f ? 1 : 0), 2, 5);
		const int32 FirstRow = (Side - (Halls - 1) * Pitch) / 2;
		const int32 Longest = FMath::Min(30 + Target, Side - 10);
		TArray<FIntPoint> Spans;            // first and last X of each hall
		TArray<int32> Halves;               // most halls are three wide, some five
		for (int32 Hall = 0; Hall < Halls; ++Hall)
		{
			const int32 Long = Rng.RandRange(Longest - 9, Longest);
			const int32 From = FMath::Clamp((Side - Long) / 2 + Rng.RandRange(-4, 4), 3, Side - 4 - Long);
			const int32 Row = FirstRow + Hall * Pitch;
			const int32 Half = Rng.FRand() < 0.3f ? 2 : 1;
			Spans.Add(FIntPoint(From, From + Long));
			Halves.Add(Half);
			Out.AddRoom(Box(FIntPoint(From, Row - Half), FIntPoint(From + Long, Row + Half)), FIntPoint(From + Long / 2, Row));
		}
		for (int32 Hall = 0; Hall + 1 < Halls; ++Hall)
		{
			const int32 Low = FMath::Max(Spans[Hall].X, Spans[Hall + 1].X) + 1;
			const int32 High = FMath::Min(Spans[Hall].Y, Spans[Hall + 1].Y) - 1;
			const int32 Row = FirstRow + Hall * Pitch;
			const int32 Third = (High - Low) / 3;
			const int32 Crossings[2] = { Rng.RandRange(Low, Low + Third), Rng.RandRange(High - Third, High) };
			for (const int32 X : Crossings) { Out.AddLine(FIntPoint(X, Row + Halves[Hall] + 1), FIntPoint(X, Row + Pitch - Halves[Hall + 1] - 1)); }
		}

		// Every place a side chamber could stand, in random order.
		struct FSlot { int32 Hall; int32 Way; int32 X; };
		TArray<FSlot> Slots;
		for (int32 Hall = 0; Hall < Halls; ++Hall)
		{
			for (const int32 Way : { -1, 1 })
			{
				for (int32 X = Spans[Hall].X + Rng.RandRange(0, 2); X + 4 <= Spans[Hall].Y; X += 6) { Slots.Add({ Hall, Way, X }); }
			}
		}
		Shuffle(Slots, Rng);
		for (const FSlot& Slot : Slots)
		{
			if (Out.Rooms.Num() >= Target) { break; }
			const float Size = Rng.FRand();
			int32 Wide = Size < 0.12f ? 2 : (Size < 0.75f ? Rng.RandRange(3, 5) : Rng.RandRange(6, 9));
			int32 Deep = Size < 0.12f ? 2 : (Size < 0.75f ? Rng.RandRange(3, 4) : Rng.RandRange(5, 7));
			const int32 Row = FirstRow + Slot.Hall * Pitch;
			const int32 Edge = Halves[Slot.Hall];
			const int32 Near = Row + Slot.Way * (Edge + 2);      // the first row behind the doorway
			for (int32 Go = 0; Go < 2; ++Go)
			{
				const int32 Far = Near + Slot.Way * (Deep - 1);
				const TArray<FIntPoint> Wanted = Box(FIntPoint(Slot.X, FMath::Min(Near, Far)), FIntPoint(Slot.X + Wide - 1, FMath::Max(Near, Far)));
				const FIntPoint Centre(Slot.X + Wide / 2, Wide > 2 ? Near + Slot.Way * (Deep / 2) : Near);
				if (Centre.X <= Spans[Slot.Hall].Y && Out.IsClear(Wanted))
				{
					Out.AddRoom(Wanted, Centre);
					Out.AddPassage(FIntPoint(Centre.X, Row + Slot.Way * (Edge + 1)));
					break;
				}
				Wide = 3;
				Deep = 3;
			}
		}
	}

	struct FLink { int32 A; int32 B; };

	// Picks a joined-up set of slots, the links that hold it together, and some links more for ways round.
	void GrowWeb(FRandomStream& Rng, const TArray<TArray<int32>>& Near, int32 Wanted, float Extra, TArray<int32>& Chosen, TArray<FLink>& Links)
	{
		TArray<bool> In;
		In.Init(false, Near.Num());
		Chosen.Add(Rng.RandRange(0, Near.Num() - 1));
		In[Chosen[0]] = true;
		while (Chosen.Num() < Wanted)
		{
			TArray<FLink> Rim;
			for (const int32 A : Chosen)
			{
				for (const int32 B : Near[A])
				{
					if (!In[B]) { Rim.Add({ A, B }); }
				}
			}
			if (Rim.Num() == 0) { break; }
			const FLink Pick = Rim[Rng.RandRange(0, Rim.Num() - 1)];
			In[Pick.B] = true;
			Chosen.Add(Pick.B);
			Links.Add(Pick);
		}
		const int32 Tree = Links.Num();
		for (const int32 A : Chosen)
		{
			for (const int32 B : Near[A])
			{
				if (B < A || !In[B]) { continue; }
				bool bJoined = false;
				for (int32 Index = 0; Index < Tree && !bJoined; ++Index)
				{
					bJoined = (Links[Index].A == A && Links[Index].B == B) || (Links[Index].A == B && Links[Index].B == A);
				}
				if (!bJoined && Rng.FRand() < Extra) { Links.Add({ A, B }); }
			}
		}
	}

	// Platforms over the deep, joined by bridges two cells wide.
	void CarveCauseways(FCarver& Out, FRandomStream& Rng, int32 Target)
	{
		constexpr int32 Pitch = 10;
		const int32 Columns = FMath::Clamp(FMath::CeilToInt32(FMath::Sqrt(Target * 1.2f)), 3, 6);
		const int32 Rows = FMath::Clamp(FMath::DivideAndRoundUp(FMath::CeilToInt32(Target * 1.1f), Columns), 3, 6);
		const FIntPoint Low((Side - (Columns - 1) * Pitch) / 2, (Side - (Rows - 1) * Pitch) / 2);
		TArray<TArray<int32>> Near;
		TArray<FIntPoint> Spots;
		for (int32 Index = 0; Index < Columns * Rows; ++Index)
		{
			const FIntPoint At(Index % Columns, Index / Columns);
			Spots.Add(Low + At * Pitch + FIntPoint(Rng.RandRange(-1, 1), Rng.RandRange(-1, 1)));
			TArray<int32>& List = Near.AddDefaulted_GetRef();
			if (At.X > 0) { List.Add(Index - 1); }
			if (At.X + 1 < Columns) { List.Add(Index + 1); }
			if (At.Y > 0) { List.Add(Index - Columns); }
			if (At.Y + 1 < Rows) { List.Add(Index + Columns); }
		}
		TArray<int32> Chosen;
		TArray<FLink> Links;
		GrowWeb(Rng, Near, Target, 0.42f, Chosen, Links);
		for (const int32 Slot : Chosen) { FitRoom(Out, Rng, Spots[Slot], 4); }
		for (const FLink& Link : Links)
		{
			const bool bAcross = FMath::Abs(Link.A - Link.B) == 1;
			const FIntPoint Beside = bAcross ? FIntPoint(0, 1) : FIntPoint(1, 0);
			Out.AddLine(Spots[Link.A], Spots[Link.B]);
			if (Rng.FRand() < 0.8f) { Out.AddLine(Spots[Link.A] + Beside, Spots[Link.B] + Beside); }
		}
	}

	// Six-sided cells in shifted rows, with thin walls and several ways through.
	void CarveHive(FCarver& Out, FRandomStream& Rng, int32 Target)
	{
		constexpr int32 Pitch = 8;
		const int32 Columns = FMath::Clamp(FMath::CeilToInt32(FMath::Sqrt(Target * 1.2f)), 3, 7);
		const int32 Rows = FMath::Clamp(FMath::DivideAndRoundUp(FMath::CeilToInt32(Target * 1.1f), Columns), 3, 8);
		const FIntPoint Low((Side - (Columns - 1) * Pitch - 4) / 2, (Side - (Rows - 1) * Pitch) / 2);
		TArray<TArray<int32>> Near;
		TArray<FIntPoint> Spots;
		for (int32 Index = 0; Index < Columns * Rows; ++Index)
		{
			const FIntPoint At(Index % Columns, Index / Columns);
			const int32 Odd = At.Y % 2;
			Spots.Add(Low + At * Pitch + FIntPoint(Odd * 4, 0));
			TArray<int32>& List = Near.AddDefaulted_GetRef();
			if (At.X > 0) { List.Add(Index - 1); }
			if (At.X + 1 < Columns) { List.Add(Index + 1); }
			// The two neighbours in the row above and the two below.
			for (const int32 Row : { At.Y - 1, At.Y + 1 })
			{
				if (Row < 0 || Row >= Rows) { continue; }
				for (const int32 Column : { At.X - 1 + Odd, At.X + Odd })
				{
					if (Column >= 0 && Column < Columns) { List.Add(Row * Columns + Column); }
				}
			}
		}
		TArray<int32> Chosen;
		TArray<FLink> Links;
		GrowWeb(Rng, Near, Target, 0.45f, Chosen, Links);
		for (const int32 Slot : Chosen)
		{
			const FIntPoint Middle = Spots[Slot];
			const float Size = Rng.FRand();
			TArray<FIntPoint> Wanted;
			if (Size < 0.08f) { Wanted = Box(Middle, Middle + FIntPoint(1, 1)); }
			else if (Size < 0.30f) { Wanted = Disc(Middle, 2.3); }
			else
			{
				for (const FIntPoint& C : Box(Middle - FIntPoint(3, 3), Middle + FIntPoint(3, 3)))
				{
					if (FMath::Abs(C.Y - Middle.Y) < 3 || FMath::Abs(C.X - Middle.X) < 3) { Wanted.Add(C); }
				}
			}
			Out.AddRoom(Wanted, Middle);
		}
		for (const FLink& Link : Links)
		{
			const bool bAcross = Link.A / Columns == Link.B / Columns;
			const FIntPoint Beside = bAcross ? FIntPoint(0, 1) : FIntPoint(1, 0);
			Out.AddLine(Spots[Link.A], Spots[Link.B]);
			const float Wide = Rng.FRand();
			if (Wide < 0.45f) { Out.AddLine(Spots[Link.A] + Beside, Spots[Link.B] + Beside); }
			if (Wide < 0.18f) { Out.AddLine(Spots[Link.A] - Beside, Spots[Link.B] - Beside); }
		}
	}

	// Natural caves: a noisy sheet, smoothed, with only the largest open region kept.
	void CarveCaves(FCarver& Out, FRandomStream& Rng, int32 Target)
	{
		const int32 Size = FMath::Clamp(29 + (Target - GloamLayouts::MinRooms) * 3 / 2, 29, 62);
		const int32 Low = (Side - Size) / 2;
		auto Index = [Size](int32 X, int32 Y) { return Y * Size + X; };
		TArray<bool> Open;
		Open.Init(false, Size * Size);
		for (int32 Y = 1; Y < Size - 1; ++Y)
		{
			for (int32 X = 1; X < Size - 1; ++X) { Open[Index(X, Y)] = Rng.FRand() < 0.585f; }
		}
		for (int32 Pass = 0; Pass < 4; ++Pass)
		{
			const TArray<bool> Before = Open;
			for (int32 Y = 1; Y < Size - 1; ++Y)
			{
				for (int32 X = 1; X < Size - 1; ++X)
				{
					int32 Around = 0;
					for (int32 DY = -1; DY <= 1; ++DY)
					{
						for (int32 DX = -1; DX <= 1; ++DX)
						{
							if ((DX != 0 || DY != 0) && Before[Index(X + DX, Y + DY)]) { ++Around; }
						}
					}
					Open[Index(X, Y)] = Around >= (Before[Index(X, Y)] ? 4 : 5);
				}
			}
		}

		// Largest region.
		TArray<int32> Region;
		Region.Init(INDEX_NONE, Size * Size);
		TArray<FIntPoint> Best;
		for (int32 Seed = 0; Seed < Open.Num(); ++Seed)
		{
			if (!Open[Seed] || Region[Seed] != INDEX_NONE) { continue; }
			TArray<FIntPoint> Found;
			Found.Add(FIntPoint(Seed % Size, Seed / Size));
			Region[Seed] = Seed;
			for (int32 Next = 0; Next < Found.Num(); ++Next)
			{
				const FIntPoint Here = Found[Next];
				for (const FIntPoint& Step : Sides)
				{
					const FIntPoint There = Here + Step;       // the rim is never open, so this stays in range
					const int32 To = Index(There.X, There.Y);
					if (Open[To] && Region[To] == INDEX_NONE) { Region[To] = Seed; Found.Add(There); }
				}
			}
			if (Found.Num() > Best.Num()) { Best = MoveTemp(Found); }
		}
		for (const FIntPoint& C : Best) { Out.Put(C + FIntPoint(Low, Low), EGloamCell::Room); }

		// Pick well spread clearings and call them rooms.
		TArray<FIntPoint> Clearings;
		for (const FIntPoint& C : Best)
		{
			bool bWide = true;
			for (int32 DY = -1; DY <= 1 && bWide; ++DY)
			{
				for (int32 DX = -1; DX <= 1; ++DX)
				{
					if (Out.Get(C + FIntPoint(Low + DX, Low + DY)) != EGloamCell::Room) { bWide = false; break; }
				}
			}
			if (bWide) { Clearings.Add(C + FIntPoint(Low, Low)); }
		}
		if (Clearings.Num() == 0) { return; }
		TArray<FIntPoint> Centres;
		Centres.Add(Clearings[Rng.RandRange(0, Clearings.Num() - 1)]);
		TArray<int32> Nearest;              // squared distance from each clearing to the nearest middle so far
		Nearest.Init(MAX_int32, Clearings.Num());
		while (Centres.Num() < Target)
		{
			int32 Widest = 0;
			FIntPoint Pick = Centres[0];
			for (int32 Clearing = 0; Clearing < Clearings.Num(); ++Clearing)
			{
				const FIntPoint Between = Clearings[Clearing] - Centres.Last();
				Nearest[Clearing] = FMath::Min(Nearest[Clearing], Between.X * Between.X + Between.Y * Between.Y);
				if (Nearest[Clearing] > Widest) { Widest = Nearest[Clearing]; Pick = Clearings[Clearing]; }
			}
			if (Widest < 14) { break; }
			Centres.Add(Pick);
		}
		for (const FIntPoint& C : Centres) { Out.AddRoom({ C }, C); }

		// Share the cells out by walking outward from all centres at once.
		TArray<int32> Holder;
		Holder.Init(INDEX_NONE, Side * Side);
		TArray<FIntPoint> Queue;
		for (int32 Room = 0; Room < Centres.Num(); ++Room)
		{
			Holder[Centres[Room].Y * Side + Centres[Room].X] = Room;
			Queue.Add(Centres[Room]);
		}
		for (int32 Next = 0; Next < Queue.Num(); ++Next)
		{
			const FIntPoint Here = Queue[Next];
			const int32 Room = Holder[Here.Y * Side + Here.X];
			for (const FIntPoint& Step : Sides)
			{
				const FIntPoint There = Here + Step;
				if (Out.Get(There) != EGloamCell::Room || Holder[There.Y * Side + There.X] != INDEX_NONE) { continue; }
				Holder[There.Y * Side + There.X] = Room;
				Out.Rooms[Room].Cells.Add(There);
				Queue.Add(There);
			}
		}
	}

	// Every boss fights in a room of its own shape. All of them hold a circle of Reach cells but for its rim, and the middle of
	// both sides along X, where the gate and the hatch are.
	// Hall 1 and 2: the ones of round five, see World/GloamArenas.
	TArray<FIntPoint> ArenaShape(EGloamFoeKind Boss, const FIntPoint& Middle, int32 Reach, bool bEight, int32 Hall)
	{
		TArray<FIntPoint> Out;
		for (const FIntPoint& C : Box(Middle - FIntPoint(Reach + 2, Reach + 2), Middle + FIntPoint(Reach + 2, Reach + 2)))
		{
			if (Hall > 0 || GloamGatekeepers::IsKeeper(Boss)) { if (GloamArenas::Holds(Boss, Hall, C - Middle, Reach)) { Out.Add(C); } continue; }
			const int32 X = FMath::Abs(C.X - Middle.X);
			const int32 Y = FMath::Abs(C.Y - Middle.Y);
			const bool bRound = X * X + Y * Y <= (Reach + 0.5) * (Reach + 0.5);
			const bool bSides = X <= Reach && Y <= Reach && X + Y <= Reach + Reach / 2 + 1;
			bool bIn = false;
			switch (Boss)
			{
			case EGloamFoeKind::Underbloom:
				// A round bed with four small bays, like a leaf.
				bIn = bRound || FMath::Square(X - Reach + 1) + FMath::Square(Y - Reach + 1) <= 5;
				break;
			case EGloamFoeKind::MotherNacre:
				// The inside of a shell: longer than it is deep.
				bIn = X <= Reach && FMath::Square(X / (Reach + 0.4)) + FMath::Square(Y / (Reach + 2.4)) <= 1.0;
				break;
			case EGloamFoeKind::ChoirmasterEbb:
				// A hall for listeners, with the corners cut.
				bIn = X <= Reach && Y <= Reach + 1 && X + Y <= 2 * Reach - 1;
				break;
			case EGloamFoeKind::OrphanEngine:
				// An engine hall: square, with a recess of two cells bitten out of each corner.
				bIn = X <= Reach && Y <= Reach && !(X >= Reach - 1 && Y >= Reach - 1);
				break;
			case EGloamFoeKind::MayorOfTin:
				// A market square with a bay on each side, where the rails come in from the lanes.
				bIn = (X <= Reach && Y <= Reach - 1) || (Y <= Reach + 1 && X <= 1) || bRound;
				break;
			case EGloamFoeKind::TheDream:
				// Nearly round, but no corner is like the one across from it.
				bIn = bRound || (X <= Reach && Y <= Reach && X + Y <= Reach + Reach / 2 + ((C.X - Middle.X > 0) == (C.Y - Middle.Y > 0) ? 2 : 0));
				break;
			case EGloamFoeKind::Lampwright:
				bIn = bSides;
				break;
			default:
				bIn = bEight && Boss == EGloamFoeKind::Count ? bSides : bRound;      // eight sides belong to the Lampwright
				break;
			}
			if (bIn) { Out.Add(C); }
		}
		return Out;
	}

	// A room of 11 cells across, or 13 further down, with a short approach. The approach comes in on the side far from the
	// camera, so neither the gate nor the tall walls hide the fight. Two side rooms hold supplies.
	void CarveArena(FCarver& Out, FRandomStream& Rng, int32 Floor, EGloamFoeKind Boss, FGloamLayout& Marks, int32 HallNo)
	{
		Out.bTurned = Rng.FRand() < 0.5f;
		const int32 Reach = Floor >= 15 && Rng.FRand() < 0.6f ? 6 : 5;
		const bool bEight = Rng.FRand() < 0.4f;
		const FIntPoint Middle(26, 35);
		Out.AddRoom(ArenaShape(Boss, Middle, Reach, bEight, HallNo), Middle);
		Out.AddPassage(Middle + FIntPoint(Reach + 1, 0));
		Out.AddPassage(Middle + FIntPoint(Reach + 2, 0));
		const FIntPoint Hall = Middle + FIntPoint(Reach + 5, 0);
		Out.AddRoom(Box(Hall - FIntPoint(2, 2), Hall + FIntPoint(2, 2)), Hall + FIntPoint(1, 1));
		Out.Put(Hall, EGloamCell::Blocked);
		Out.AddPassage(Hall + FIntPoint(3, 0));
		const FIntPoint First = Hall + FIntPoint(5, 0);
		Out.AddRoom(Box(First - FIntPoint(1, 1), First + FIntPoint(1, 1)), First);
		for (const int32 Way : { -1, 1 })
		{
			const FIntPoint Aside = Hall + FIntPoint(1, Way * 5);
			Out.AddRoom(Box(Aside - FIntPoint(1, 1), Aside + FIntPoint(1 + Rng.RandRange(0, 1), 1)), Aside);
			Out.AddPassage(Hall + FIntPoint(1, Way * 3));
		}
		Marks.Start = Out.Turn(First);
		Marks.StartRoom = 2;
		Marks.Exit = Out.Turn(Middle - FIntPoint(Reach - 1, 0));
		Marks.ExitRoom = 0;
		Marks.BossCell = Out.Turn(Middle);
		Marks.GateInside = Out.Turn(Middle + FIntPoint(Reach, 0));
		Marks.GateOutside = Out.Turn(Middle + FIntPoint(Reach + 1, 0));
	}

	// One of the five oldest shapes on a sheet of its own, for floors that hold two shapes.
	void CarveOld(EGloamFloorStyle Style, FRandomStream& Rng, int32 Target, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms)
	{
		FCarver Own;
		switch (Style)
		{
		case EGloamFloorStyle::Galleries: CarveGalleries(Own, Rng, Target); break;
		case EGloamFloorStyle::SiltCaves: CarveCaves(Own, Rng, Target); break;
		case EGloamFloorStyle::Causeways: CarveCauseways(Own, Rng, Target); break;
		case EGloamFloorStyle::Hive:      CarveHive(Own, Rng, Target); break;
		default:                          CarveRings(Own, Rng, Target); break;
		}
		Cells = MoveTemp(Own.Cells);
		Rooms = MoveTemp(Own.Rooms);
	}

	// Finds a wall with solid rock behind it and plans a shut room there. Only walls on the far side from the camera are used:
	// they are the tall ones, so the hint on them can be seen and what is behind them cannot.
	bool CarveNook(FCarver& Out, FRandomStream& Rng, int32 Least, int32 Most, FGloamNook& Nook)
	{
		Out.bTurned = false;                // rooms are kept as they lie, so from here on nothing is turned
		struct FSpot { FIntPoint Door; FIntPoint Way; };
		TArray<FSpot> Spots;
		const int32 FirstRoom = Out.Rooms.Num() > 0 && Out.Rooms[0].Cells.Num() > 60 && Out.Rooms.Num() <= 5 ? 1 : 0;   // never off the arena itself
		for (int32 Room = FirstRoom; Room < Out.Rooms.Num(); ++Room)
		{
			if (Out.Rooms[Room].bHub) { continue; }
			for (const FIntPoint& Cell : Out.Rooms[Room].Cells)
			{
				if (Out.Get(Cell) != EGloamCell::Room) { continue; }
				for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1) })
				{
					const FIntPoint Throat = Cell + Way;
					const FIntPoint Across(Way.Y, Way.X);
					if (Out.Get(Throat) == EGloamCell::Void && Out.Get(Throat + Across) == EGloamCell::Void && Out.Get(Throat - Across) == EGloamCell::Void)
					{
						Spots.Add({ Cell, Way });
					}
				}
			}
		}
		for (int32 Try = 0; Try < 90 && Spots.Num() > 0; ++Try)
		{
			const FSpot Spot = Spots[Rng.RandRange(0, Spots.Num() - 1)];
			const FIntPoint Across(Spot.Way.Y, Spot.Way.X);
			const int32 Wide = Rng.RandRange(Least, Most);
			const int32 Deep = Rng.RandRange(Least, Most);
			const int32 Shift = Rng.RandRange(0, Wide - 1);
			const FIntPoint Throat = Spot.Door + Spot.Way;
			TArray<FIntPoint> Wanted;
			for (int32 Along = 0; Along < Deep; ++Along)
			{
				for (int32 Aside = 0; Aside < Wide; ++Aside) { Wanted.Add(Throat + Spot.Way * (1 + Along) + Across * (Aside - Shift)); }
			}
			if (!Out.IsClear(Wanted) || !FCarver::Inside(Throat + Spot.Way * (Deep + 1))) { continue; }
			Nook.Door = Spot.Door;
			Nook.Throat = Throat;
			Nook.Centre = Throat + Spot.Way * (1 + Deep / 2) + Across * (Wide / 2 - Shift);
			Nook.Cells = MoveTemp(Wanted);
			// Kept as solid ground until all nooks have a place; CarveNooks turns it back.
			for (const FIntPoint& C : Nook.Cells) { Out.Put(C, EGloamCell::Blocked); }
			Out.Put(Throat, EGloamCell::Blocked);
			return true;
		}
		return false;
	}

	void CarveNooks(FCarver& Out, FRandomStream& Rng, int32 Floor, bool bArena)
	{
		if (!bArena) { CarveNook(Out, Rng, 4, 6, Out.Vault); }
		const int32 Count = bArena ? 1 : 1 + (Rng.FRand() < 0.5f ? 1 : 0) + (Floor >= 8 && Rng.FRand() < 0.5f ? 1 : 0);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			FGloamNook Nook;
			if (CarveNook(Out, Rng, 2, 3, Nook)) { Out.Secrets.Add(MoveTemp(Nook)); }
		}
		auto Close = [&Out](const FGloamNook& Nook)
		{
			if (!Nook.IsValid()) { return; }
			for (const FIntPoint& C : Nook.Cells) { Out.Put(C, EGloamCell::Void); }
			Out.Put(Nook.Throat, EGloamCell::Void);
		};
		for (const FGloamNook& Nook : Out.Secrets) { Close(Nook); }
		Close(Out.Vault);
	}

	// Cuts the sheet down to the carved part plus one closed cell on every side, and moves all marks with it.
	void Crop(const FCarver& From, FGloamLayout& Out)
	{
		FIntPoint Low(Side, Side);
		FIntPoint High(-1, -1);
		for (int32 Y = 0; Y < Side; ++Y)
		{
			for (int32 X = 0; X < Side; ++X)
			{
				if (From.Cells[Y * Side + X] == EGloamCell::Void) { continue; }
				Low = FIntPoint(FMath::Min(Low.X, X), FMath::Min(Low.Y, Y));
				High = FIntPoint(FMath::Max(High.X, X), FMath::Max(High.Y, Y));
			}
		}
		if (High.X < 0) { return; }
		Out.Secrets = From.Secrets;
		Out.Vault = From.Vault;
		TArray<FGloamNook*> Nooks;
		for (FGloamNook& Nook : Out.Secrets) { Nooks.Add(&Nook); }
		if (Out.Vault.IsValid()) { Nooks.Add(&Out.Vault); }
		for (const FGloamNook* Nook : Nooks)
		{
			for (const FIntPoint& C : Nook->Cells)
			{
				Low = FIntPoint(FMath::Min(Low.X, C.X), FMath::Min(Low.Y, C.Y));
				High = FIntPoint(FMath::Max(High.X, C.X), FMath::Max(High.Y, C.Y));
			}
		}
		const FIntPoint Shift(1 - Low.X, 1 - Low.Y);
		Out.Width = High.X - Low.X + 3;
		Out.Height = High.Y - Low.Y + 3;
		Out.Cells.Init(EGloamCell::Void, Out.Width * Out.Height);
		for (int32 Y = Low.Y; Y <= High.Y; ++Y)
		{
			for (int32 X = Low.X; X <= High.X; ++X)
			{
				Out.Cells[(Y + Shift.Y) * Out.Width + X + Shift.X] = From.Cells[Y * Side + X];
			}
		}
		Out.Rooms = From.Rooms;
		for (FGloamRoom& Room : Out.Rooms)
		{
			Room.Centre += Shift;
			for (FIntPoint& C : Room.Cells) { C += Shift; }
			// Wells are cut out of rooms after they are made.
			Room.Cells.RemoveAll([&Out](const FIntPoint& C) { return !Out.IsOpen(C); });
		}
		for (FIntPoint* Mark : { &Out.Start, &Out.Exit, &Out.BossCell, &Out.GateInside, &Out.GateOutside })
		{
			if (Mark->X >= 0) { *Mark += Shift; }
		}
		for (FGloamNook* Nook : Nooks)
		{
			Nook->Door += Shift;
			Nook->Throat += Shift;
			Nook->Centre += Shift;
			for (FIntPoint& C : Nook->Cells) { C += Shift; }
		}
	}

	bool HasElbowRoom(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (int32 DY = -1; DY <= 1; ++DY)
		{
			for (int32 DX = -1; DX <= 1; ++DX)
			{
				if (!Layout.IsOpen(C + FIntPoint(DX, DY))) { return false; }
			}
		}
		return true;
	}

	// Chooses the start, the exit and the rooms for events. False when no fair pair exists.
	bool PickRooms(FGloamLayout& Out, FRandomStream& Rng)
	{
		TArray<int32> Usable;
		for (int32 Room = 0; Room < Out.Rooms.Num(); ++Room)
		{
			if (!Out.Rooms[Room].bHub && HasElbowRoom(Out, Out.Rooms[Room].Centre)) { Usable.Add(Room); }
		}
		if (Usable.Num() < 5) { return false; }
		Out.StartRoom = Usable[Rng.RandRange(0, Usable.Num() - 1)];
		Out.Start = Out.Rooms[Out.StartRoom].Centre;

		const TArray<int32> Steps = GloamLayouts::Distances(Out, Out.Start);
		int32 Longest = 0;
		for (const int32 Step : Steps) { Longest = FMath::Max(Longest, Step); }
		TArray<int32> Far;
		for (const int32 Room : Usable)
		{
			const FIntPoint C = Out.Rooms[Room].Centre;
			if (Room != Out.StartRoom && Steps[C.Y * Out.Width + C.X] * 10 >= Longest * 6) { Far.Add(Room); }
		}
		if (Far.Num() == 0) { return false; }
		Out.ExitRoom = Far[Rng.RandRange(0, Far.Num() - 1)];
		Out.Exit = Out.Rooms[Out.ExitRoom].Centre;

		TArray<int32> Spare;
		for (const int32 Room : Usable)
		{
			if (Room != Out.StartRoom && Room != Out.ExitRoom && Out.Rooms[Room].Cells.Num() >= 9) { Spare.Add(Room); }
		}
		if (Spare.Num() < 3) { return false; }
		Out.EventCell = Out.Rooms[Spare[Rng.RandRange(0, Spare.Num() - 1)]].Centre;

		// The other two vigil lamps stand in the nearest spare rooms, so that 75 seconds are enough: the second lamp is the
		// one nearest to the event room, the third is nearest to either of the first two.
		TArray<int32> Nearest;
		Nearest.Init(MAX_int32, Out.Width * Out.Height);
		Out.LampCells.Add(Out.EventCell);
		while (Out.LampCells.Num() < 3)
		{
			const TArray<int32> FromLast = GloamLayouts::Distances(Out, Out.LampCells.Last());
			FIntPoint Pick(-1, -1);
			int32 Best = MAX_int32;
			for (int32 Index = 0; Index < Nearest.Num(); ++Index)
			{
				if (FromLast[Index] != INDEX_NONE) { Nearest[Index] = FMath::Min(Nearest[Index], FromLast[Index]); }
			}
			for (const int32 Room : Spare)
			{
				const FIntPoint C = Out.Rooms[Room].Centre;
				const int32 Away = Nearest[C.Y * Out.Width + C.X];
				if (!Out.LampCells.Contains(C) && Away < Best) { Best = Away; Pick = C; }
			}
			if (Pick.X < 0) { return false; }
			Out.LampCells.Add(Pick);
		}

		// Shrines take a room of their own, on two floors in three.
		Shuffle(Spare, Rng);
		if (Rng.FRand() < 0.68f)
		{
			for (const int32 Room : Spare)
			{
				if (!Out.LampCells.Contains(Out.Rooms[Room].Centre)) { Out.ShrineCell = Out.Rooms[Room].Centre; break; }
			}
		}
		return true;
	}

	int32 Apart(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }

	// Where each set of version three may turn up.
	enum : uint32 { InHalls = 1, InKelp = 2, InBoiler = 4, InReef = 8, InStar = 16, InInk = 32, InFrost = 64, InTown = 128, InMaw = 256, InSalt = 512, InRoot = 1024, InAll = 2047 };
	struct FSetRule
	{
		EGloamRoomSet Set;
		const TCHAR* Name;
		int32 Least;                        // cells
		bool bMiddle;                       // something stands in the middle
		bool bWall;                         // needs a tall wall to lean on, so not on causeways
		int32 Share;
		FGloamBiomeMask Biomes;
	};
	const FSetRule SetRules[] =
	{
		{ EGloamRoomSet::Whale,          TEXT("Whale"),          26, true,  false, 2, InHalls | InKelp | InReef | InMaw | InSalt },
		{ EGloamRoomSet::TiltRaft,       TEXT("TiltRaft"),       21, true,  false, 1, InHalls | InKelp | InReef | InFrost | InMaw },
		{ EGloamRoomSet::Lift,           TEXT("Lift"),           21, true,  false, 1, InAll },
		{ EGloamRoomSet::TurnLight,      TEXT("TurnLight"),      21, true,  false, 1, InHalls | InReef | InStar | InFrost | InSalt },
		{ EGloamRoomSet::Theatre,        TEXT("Theatre"),        30, true,  true,  2, InHalls | InReef | InStar | InInk | InTown },
		{ EGloamRoomSet::FrozenFountain, TEXT("FrozenFountain"), 16, true,  false, 2, InFrost },
		{ EGloamRoomSet::Fountain,       TEXT("Fountain"),       16, true,  false, 1, InHalls | InKelp | InReef | InStar | InInk | InTown | InRoot },
		{ EGloamRoomSet::OrganLoft,      TEXT("OrganLoft"),      14, false, true,  1, InHalls | InReef | InStar | InTown },
		{ EGloamRoomSet::GearHall,       TEXT("GearHall"),       14, false, true,  2, InHalls | InBoiler | InStar | InFrost | InTown },
		{ EGloamRoomSet::BookTowers,     TEXT("BookTowers"),     14, true,  false, 2, InHalls | InInk },
		{ EGloamRoomSet::PressRoom,      TEXT("PressRoom"),      16, true,  false, 2, InInk },
		{ EGloamRoomSet::PumpHall,       TEXT("PumpHall"),       16, true,  false, 2, InBoiler | InFrost },
		{ EGloamRoomSet::InkVats,        TEXT("InkVats"),        14, true,  false, 2, InInk },
		{ EGloamRoomSet::GlobeRoom,      TEXT("GlobeRoom"),      14, true,  false, 1, InHalls | InStar | InInk | InTown },
		{ EGloamRoomSet::DiveStore,      TEXT("DiveStore"),       9, false, true,  1, InHalls | InKelp | InReef | InFrost | InMaw | InSalt | InRoot },
		{ EGloamRoomSet::AnchorYard,     TEXT("AnchorYard"),     14, true,  false, 1, InHalls | InKelp | InReef | InMaw | InSalt },
		{ EGloamRoomSet::ChandelierHall, TEXT("ChandelierHall"), 20, true,  false, 1, InHalls | InBoiler | InReef | InStar | InInk | InTown },
		{ EGloamRoomSet::BarrelRun,      TEXT("BarrelRun"),      14, true,  false, 1, InHalls | InKelp | InBoiler | InInk | InFrost | InTown | InMaw | InSalt | InRoot },
		{ EGloamRoomSet::OilStore,       TEXT("OilStore"),       12, true,  false, 1, InHalls | InBoiler | InInk | InFrost | InRoot },
		{ EGloamRoomSet::VoltBath,       TEXT("VoltBath"),       14, true,  false, 1, InHalls | InKelp | InReef | InStar | InFrost | InMaw | InRoot },
		{ EGloamRoomSet::ValveRoom,      TEXT("ValveRoom"),      12, true,  false, 2, InHalls | InBoiler | InFrost | InRoot },
		{ EGloamRoomSet::IceHouse,       TEXT("IceHouse"),       12, true,  false, 3, InFrost },
		{ EGloamRoomSet::LanternWalk,    TEXT("LanternWalk"),     9, false, false, 1, InHalls | InStar | InInk | InTown | InSalt | InRoot },
		{ EGloamRoomSet::MirrorHall,     TEXT("MirrorHall"),     14, false, true,  2, InReef | InStar | InInk | InTown },
		// Round four. The regions have few old rooms, so these turn up more often than one row in eight.
		{ EGloamRoomSet::Carousel,       TEXT("Carousel"),       16, true,  false, 3, InTown },
		{ EGloamRoomSet::ClockTower,     TEXT("ClockTower"),     16, true,  false, 3, InTown },
		{ EGloamRoomSet::PostTubes,      TEXT("PostTubes"),      14, false, true,  3, InTown },
		{ EGloamRoomSet::TinOrchestra,   TEXT("TinOrchestra"),   16, true,  false, 3, InTown },
		{ EGloamRoomSet::SleepingHeart,  TEXT("SleepingHeart"),  16, true,  false, 3, InMaw },
		{ EGloamRoomSet::NerveHarp,      TEXT("NerveHarp"),      14, false, true,  3, InMaw },
		{ EGloamRoomSet::SwallowedFerry, TEXT("SwallowedFerry"), 20, true,  false, 4, InMaw },
		{ EGloamRoomSet::DreamPool,      TEXT("DreamPool"),      16, true,  false, 3, InMaw },
		// Round five: GloamSaltRooms and GloamRootRooms.
		{ EGloamRoomSet::StrandedShip,   TEXT("StrandedShip"),   24, true,  false, 4, InSalt },
		{ EGloamRoomSet::SaltMill,       TEXT("SaltMill"),       14, true,  false, 3, InSalt },
		{ EGloamRoomSet::SaltPans,       TEXT("SaltPans"),       16, true,  false, 3, InSalt },
		{ EGloamRoomSet::DigSite,        TEXT("DigSite"),        14, true,  false, 3, InSalt },
		{ EGloamRoomSet::RootStair,      TEXT("RootStair"),      16, true,  false, 3, InRoot },
		{ EGloamRoomSet::WellMouth,      TEXT("WellMouth"),      16, true,  false, 3, InRoot },
		{ EGloamRoomSet::SapPress,       TEXT("SapPress"),       14, true,  false, 3, InRoot }
	};
	const FSetRule* RuleOf(EGloamRoomSet Set)
	{
		for (const FSetRule& Row : SetRules) { if (Row.Set == Set) { return &Row; } }
		return nullptr;
	}

	// Splits a room with a chasm and leaves one or two crossings. Undone when it would break a promise.
	bool CutChasm(FGloamLayout& Out, int32 RoomIndex, FRandomStream& Rng)
	{
		const FIntPoint Middle = Out.Rooms[RoomIndex].Centre;
		const bool bFirstAlongX = Rng.FRand() < 0.5f;
		const bool bSecondCrossing = Rng.FRand() < 0.6f;
		const bool bWide = Rng.FRand() < 0.5f;
		for (int32 Go = 0; Go < 2; ++Go)
		{
			const bool bAlongX = (Go == 0) == bFirstAlongX;
			TArray<FIntPoint> Line;
			for (const FIntPoint& C : Out.Rooms[RoomIndex].Cells)
			{
				if ((bAlongX ? C.Y == Middle.Y : C.X == Middle.X) && C != Middle) { Line.Add(C); }
			}
			if (Line.Num() < 4) { continue; }
			if (bWide) { Line.RemoveAll([&Middle](const FIntPoint& C) { return C == Middle + FIntPoint(1, 0) || C == Middle + FIntPoint(0, 1); }); }
			if (bSecondCrossing && Line.Num() > 4)
			{
				// The far end, so that the two are well apart.
				int32 Far = 0;
				for (int32 Index = 1; Index < Line.Num(); ++Index) { if (Apart(Line[Index], Middle) > Apart(Line[Far], Middle)) { Far = Index; } }
				Line.RemoveAt(Far);
			}
			const TArray<EGloamCell> Before = Out.Cells;
			for (const FIntPoint& C : Line) { Out.Cells[C.Y * Out.Width + C.X] = EGloamCell::Blocked; }
			if (GloamLayouts::Check(Out).IsEmpty())
			{
				Out.Rooms[RoomIndex].Cells.RemoveAll([&Line](const FIntPoint& C) { return Line.Contains(C); });
				return true;
			}
			Out.Cells = Before;
		}
		return false;
	}

	bool TouchesPassage(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (const FIntPoint& Way : Sides) { if (Layout.At(C + Way) == EGloamCell::Passage) { return true; } }
		return false;
	}

	void PickChests(FGloamLayout& Out, FRandomStream& Rng)
	{
		int32 Wanted = 1 + (Rng.FRand() < 0.45f ? 1 : 0) + (Out.Floor >= 12 && Rng.FRand() < 0.6f ? 1 : 0) + (Out.Floor >= 25 ? 1 : 0);
		if (Out.Style == EGloamFloorStyle::Arena) { Wanted = 1; }
		TArray<int32> Order;
		for (int32 Room = 0; Room < Out.Rooms.Num(); ++Room)
		{
			if (Room == Out.StartRoom || Room == Out.ExitRoom || Out.Rooms[Room].bHub) { continue; }
			// A still level is searched more often than a crowded one. No dice on a flat floor.
			for (int32 Times = GloamLevels::TimesOf(GloamLevels::Air(Out.Levels.AirAt(Out.Rooms[Room].Centre)).ChestShare, Rng); Times > 0; --Times) { Order.Add(Room); }
		}
		Shuffle(Order, Rng);
		// Against a tall wall if there is one, away from doorways and from the middle, where events stand.
		for (int32 Care = 0; Care < 3 && Out.ChestCells.Num() < Wanted; ++Care)
		{
			for (const int32 Room : Order)
			{
				if (Out.ChestCells.Num() >= Wanted) { break; }
				TArray<FIntPoint> Good;
				bool bHasOne = false;
				for (const FIntPoint& C : Out.Rooms[Room].Cells)
				{
					bHasOne |= Out.ChestCells.Contains(C);
					if (!Out.IsOpen(C) || Out.LampCells.Contains(C) || C == Out.ShrineCell || Out.Levels.IsMouth(C, 1)) { continue; }
					const bool bWall = Out.At(C + FIntPoint(1, 0)) == EGloamCell::Void || Out.At(C + FIntPoint(0, 1)) == EGloamCell::Void;
					if (Care == 0 && (!bWall || TouchesPassage(Out, C))) { continue; }
					if (Care == 1 && TouchesPassage(Out, C)) { continue; }
					Good.Add(C);
				}
				if (!bHasOne && Good.Num() > 0) { Out.ChestCells.Add(Good[Rng.RandRange(0, Good.Num() - 1)]); }
			}
		}
	}

	// Gives rooms their set pieces: a good half of all rooms, never less than a third.
	void PickSets(FGloamLayout& Out, FRandomStream& Rng, EGloamBiome Biome, uint64 SeenSets)
	{
		const bool bCave = Out.Style == EGloamFloorStyle::SiltCaves;
		const bool bPads = Out.Style == EGloamFloorStyle::Causeways;
		TArray<int32> Order;
		for (int32 Room = 0; Room < Out.Rooms.Num(); ++Room) { Order.Add(Room); }
		Shuffle(Order, Rng);
		const int32 Wanted = FMath::DivideAndRoundUp(Out.Rooms.Num() * 6, 10);
		int32 Have = 0;
		int32 Chasms = 0;
		EGloamRoomSet Last = EGloamRoomSet::None;
		int32 Used[GloamCount<EGloamRoomSet>()] = {};
		for (const int32 Room : Order)
		{
			if (Have >= Wanted) { break; }
			FGloamRoom& Here = Out.Rooms[Room];
			if (Here.bHub || Here.Centre == Out.EventCell) { continue; }
			const int32 Size = Here.Cells.Num();
			const bool bOpenMiddle = HasElbowRoom(Out, Here.Centre);
			TArray<EGloamRoomSet> Choices;
			if (Here.Centre == Out.ShrineCell) { Choices.Add(EGloamRoomSet::Shrine); }
			else if (Out.Levels.HasShaftIn(Room))
			{
				// The hole is what this room is about, so only its walls are furnished. Every floor of several levels has such rooms.
				Choices.Add(EGloamRoomSet::Statues);
				if (!bPads) { Choices.Add(EGloamRoomSet::Row); }
				if (Size >= 20 && !bCave) { Choices.Add(EGloamRoomSet::Colonnade); }
			}
			else if (!bOpenMiddle || Size < 9) { Choices.Add(EGloamRoomSet::Store); }
			else
			{
				// Along the walls only, so these are allowed where something important stands in the middle.
				Choices.Add(EGloamRoomSet::Statues);
				if (!bPads) { Choices.Add(EGloamRoomSet::Row); }
				if (Size >= 20 && !bCave) { Choices.Add(EGloamRoomSet::Colonnade); }
				if (Room != Out.StartRoom && Room != Out.ExitRoom)
				{
					Choices.Add(EGloamRoomSet::Nest);
					if (!Out.LampCells.Contains(Here.Centre))
					{
						if (Size >= 14) { Choices.Add(EGloamRoomSet::Pool); Choices.Add(EGloamRoomSet::Machine); }
						if (Size >= 21) { Choices.Add(EGloamRoomSet::Ring); }
						if (Size >= 20 && !bCave) { Choices.Add(EGloamRoomSet::Shelves); Choices.Add(EGloamRoomSet::Maze); }
						if (Size >= 21 && !bCave && Chasms < 1 + Out.Rooms.Num() / 8) { Choices.Add(EGloamRoomSet::Bridge); Choices.Add(EGloamRoomSet::Bridge); }
					}
				}
			}
			// The new ones twice on a floor at most, so that each stays an occasion.
			for (const FSetRule& Row : SetRules)
			{
				if (Used[GloamIndex(Row.Set)] >= (Row.Set >= EGloamRoomSet::Carousel ? 1 : 2) || !GloamLayouts::LivesIn(Row.Set, Biome) || !GloamLayouts::MayHold(Out, Room, Row.Set)) { continue; }
				if ((SeenSets >> GloamIndex(Row.Set) & 1u) != 0 && ((SeenSets & 1u) != 0 || Rng.FRand() < 0.75f)) { continue; }
				// Where three of five stay away the others come so much the more gladly, so a floor has as many special rooms as before.
				for (int32 Times = 0; Times < ((SeenSets & 1u) != 0 ? Row.Share * 3 : Row.Share); ++Times) { Choices.Add(Row.Set); }
			}
			EGloamRoomSet Pick = Choices[Rng.RandRange(0, Choices.Num() - 1)];
			if (Pick == Last && Choices.Num() > 1) { Pick = Choices[Rng.RandRange(0, Choices.Num() - 1)]; }
			if (Pick == EGloamRoomSet::Bridge)
			{
				if (CutChasm(Out, Room, Rng)) { ++Chasms; }
				else { Pick = bPads || Rng.FRand() < 0.4f ? EGloamRoomSet::Statues : (bCave || Rng.FRand() < 0.5f ? EGloamRoomSet::Row : EGloamRoomSet::Colonnade); }
			}
			Here.Set = Pick;
			Last = Pick;
			++Used[GloamIndex(Pick)];
			++Have;
		}
	}

	void PickHazards(FGloamLayout& Out, FRandomStream& Rng)
	{
		if (Out.Style == EGloamFloorStyle::Arena) { return; }
		const int32 Wanted = FMath::Min(2 + Out.Floor / 2, Out.Rooms.Num() * 3 / 4);
		TArray<FIntPoint> Spots;
		for (const FGloamRoom& Room : Out.Rooms)
		{
			// The middles of these are built up.
			if (GloamLayouts::TakesMiddle(Room.Set)) { continue; }
			for (const FIntPoint& C : Room.Cells)
			{
				bool bAllRoom = true;
				for (int32 Index = 0; Index < 9 && bAllRoom; ++Index) { bAllRoom = Out.At(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)) == EGloamCell::Room; }
				if (bAllRoom) { Spots.Add(C); }
			}
		}
		Shuffle(Spots, Rng);
		auto IsNear = [](const FIntPoint& C, const TArray<FIntPoint>& List, int32 Reach)
		{
			for (const FIntPoint& Other : List) { if (Apart(C, Other) < Reach) { return true; } }
			return false;
		};
		TArray<FIntPoint> Keep = { Out.Exit, Out.EventCell, Out.ShrineCell };
		Keep.Append(Out.LampCells);
		Keep.Append(Out.ChestCells);
		for (const FGloamNook& Nook : Out.Secrets) { Keep.Add(Nook.Door); }
		if (Out.Vault.IsValid()) { Keep.Add(Out.Vault.Door); }
		for (const FIntPoint& C : Spots)
		{
			if (Out.HazardCells.Num() >= Wanted) { break; }
			const FIntPoint Off = C - Out.Start;
			if (Off.X * Off.X + Off.Y * Off.Y < GloamLayouts::HazardSafe * GloamLayouts::HazardSafe) { continue; }
			if (IsNear(C, Keep, 2) || IsNear(C, Out.HazardCells, 3) || Out.Levels.IsMouth(C, 2)) { continue; }
			Out.HazardCells.Add(C);
		}
	}

	// Nine square rooms, every neighbour joined.
	void CarvePlain(FCarver& Out)
	{
		for (int32 Y = 0; Y < 3; ++Y)
		{
			for (int32 X = 0; X < 3; ++X)
			{
				const FIntPoint Centre(12 + X * 8, 12 + Y * 8);
				Out.AddRoom(Box(Centre - FIntPoint(2, 2), Centre + FIntPoint(2, 2)), Centre);
			}
		}
		for (int32 A = 0; A < 3; ++A)
		{
			for (int32 B = 0; B < 2; ++B)
			{
				Out.AddLine(FIntPoint(12 + B * 8, 12 + A * 8), FIntPoint(20 + B * 8, 12 + A * 8));
				Out.AddLine(FIntPoint(12 + A * 8, 12 + B * 8), FIntPoint(12 + A * 8, 20 + B * 8));
			}
		}
	}

	// What stands where. Order matters: hazards keep away from everything placed before them.
	void Finish(FGloamLayout& Out, FRandomStream& Rng, EGloamBiome Biome, uint64 SeenSets = 0)
	{
		PickSets(Out, Rng, Biome, SeenSets);
		PickChests(Out, Rng);
		PickHazards(Out, Rng);
	}
}

EGloamFloorStyle GloamLayouts::PickStyle(FRandomStream& Rng, int32 Floor)
{
	const float Roll = Rng.FRand();
	if (Floor > 0 && Floor % GloamConst::BossEvery == 0) { return EGloamFloorStyle::Arena; }
	// The first floor is one of the three that are easy to read.
	if (Floor <= 1) { return Roll < 0.4f ? EGloamFloorStyle::Rings : (Roll < 0.7f ? EGloamFloorStyle::Galleries : EGloamFloorStyle::Causeways); }
	struct FShare { EGloamFloorStyle Style; float Shares[5]; };   // one column for each band of five floors
	static const FShare Table[] =
	{
		{ EGloamFloorStyle::Rings,     { 0.28f, 0.14f, 0.16f, 0.14f, 0.28f } },
		{ EGloamFloorStyle::Galleries, { 0.26f, 0.12f, 0.32f, 0.12f, 0.14f } },
		{ EGloamFloorStyle::SiltCaves, { 0.12f, 0.28f, 0.12f, 0.28f, 0.08f } },
		{ EGloamFloorStyle::Causeways, { 0.18f, 0.28f, 0.14f, 0.18f, 0.34f } },
		{ EGloamFloorStyle::Hive,      { 0.16f, 0.18f, 0.26f, 0.28f, 0.16f } },
	};
	const int32 Band = ((Floor - 1) / GloamConst::BossEvery) % 5;
	float Left = Roll;
	for (const FShare& Row : Table)
	{
		Left -= Row.Shares[Band];
		if (Left <= 0.f) { return Row.Style; }
	}
	return EGloamFloorStyle::Hive;
}

const TCHAR* GloamLayouts::SetName(EGloamRoomSet Set)
{
	static const TCHAR* Old[] = { TEXT("None"), TEXT("Statues"), TEXT("Shelves"), TEXT("Row"), TEXT("Maze"), TEXT("Ring"), TEXT("Machine"), TEXT("Bridge"),
		TEXT("Shrine"), TEXT("Nest"), TEXT("Pool"), TEXT("Colonnade"), TEXT("Store") };
	static_assert(UE_ARRAY_COUNT(Old) == static_cast<int32>(EGloamRoomSet::Whale), "One name for each older set");
	if (const GloamLayoutLocal::FSetRule* Row = GloamLayoutLocal::RuleOf(Set)) { return Row->Name; }
	return Set < EGloamRoomSet::Whale ? Old[GloamIndex(Set)] : TEXT("Unknown");
}

bool GloamLayouts::TakesMiddle(EGloamRoomSet Set)
{
	if (const GloamLayoutLocal::FSetRule* Row = GloamLayoutLocal::RuleOf(Set)) { return Row->bMiddle; }
	return Set == EGloamRoomSet::Shelves || Set == EGloamRoomSet::Maze || Set == EGloamRoomSet::Ring || Set == EGloamRoomSet::Machine;
}

bool GloamLayouts::LivesIn(EGloamRoomSet Set, EGloamBiome Biome)
{
	const GloamLayoutLocal::FSetRule* Row = GloamLayoutLocal::RuleOf(Set);
	return Row && (Biome == EGloamBiome::Count || (Row->Biomes & GloamAtlas::Mask(Biome)) != 0);
}

bool GloamLayouts::MayHold(const FGloamLayout& Layout, int32 Room, EGloamRoomSet Set)
{
	const GloamLayoutLocal::FSetRule* Row = GloamLayoutLocal::RuleOf(Set);
	if (!Row || !Layout.Rooms.IsValidIndex(Room)) { return false; }
	const FGloamRoom& Here = Layout.Rooms[Room];
	if (Layout.Style == EGloamFloorStyle::Arena && Room == 0) { return false; }
	if (Here.bHub || Here.Cells.Num() < Row->Least || Here.Centre == Layout.EventCell || Here.Centre == Layout.ShrineCell || Layout.Levels.HasShaftIn(Room)) { return false; }
	if (Row->bWall && Layout.Style == EGloamFloorStyle::Causeways) { return false; }
	if (!GloamLayoutLocal::HasElbowRoom(Layout, Here.Centre)) { return false; }
	return !Row->bMiddle || (Room != Layout.StartRoom && Room != Layout.ExitRoom && !Layout.LampCells.Contains(Here.Centre));
}

int32 GloamLayouts::ForceSet(FGloamLayout& Layout, EGloamRoomSet Set)
{
	int32 Pick = INDEX_NONE;
	int32 Least = MAX_int32;
	const TArray<int32> Steps = GloamLevels::Distances(Layout, Layout.Start);
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		const FGloamRoom& Here = Layout.Rooms[Room];
		if (!MayHold(Layout, Room, Set) || Here.Set == EGloamRoomSet::Bridge) { continue; }
		const int32 Away = Steps[Here.Centre.Y * Layout.Width + Here.Centre.X];
		if (Away != INDEX_NONE && Away < Least) { Least = Away; Pick = Room; }
	}
	if (Pick == INDEX_NONE) { return INDEX_NONE; }
	FGloamRoom& Here = Layout.Rooms[Pick];
	Here.Set = Set;
	Layout.HazardCells.RemoveAll([&Here](const FIntPoint& C) { return Here.Cells.Contains(C); });
	return Pick;
}

FGloamLayout GloamLayouts::MakeMooring()
{
	FGloamLayout Out;
	Out.Style = EGloamFloorStyle::Mooring;
	Out.Width = Out.Height = 13;
	Out.Cells.Init(EGloamCell::Void, Out.Width * Out.Height);
	FGloamRoom& Deck = Out.Rooms.AddDefaulted_GetRef();
	// An eight-sided raft around the fire. The boat lies at the corner nearest to the camera, the bell hangs at the far one.
	const FIntPoint Fire(6, 6);
	for (int32 Y = 1; Y < Out.Height - 1; ++Y)
	{
		for (int32 X = 1; X < Out.Width - 1; ++X)
		{
			const int32 Aside = FMath::Abs(X - Fire.X);
			const int32 Along = FMath::Abs(Y - Fire.Y);
			const bool bDeck = Aside <= 4 && Along <= 4 && Aside + Along <= 6;
			const bool bJetty = X <= 3 && Y <= 3;
			const bool bPier = X >= 8 && Y >= 8 && X <= 10 && Y <= 10;
			if (!bDeck && !bJetty && !bPier) { continue; }
			Out.Cells[Y * Out.Width + X] = EGloamCell::Room;
			Deck.Cells.Add(FIntPoint(X, Y));
		}
	}
	Deck.Centre = Fire;
	Out.Start = FIntPoint(5, 6);            // beside the fire, so that it is the first thing seen
	Out.StartRoom = Out.ExitRoom = 0;
	Out.Exit = FIntPoint(8, 8);             // before the bell
	return Out;
}

FGloamLayout GloamLayouts::Make(int32 Seed, EGloamFloorStyle Style, int32 Floor, EGloamBiome Biome, EGloamFoeKind Boss, uint64 SeenSets, int32 Hall)
{
	if (Style == EGloamFloorStyle::Mooring) { return MakeMooring(); }
	const bool bArena = Style == EGloamFloorStyle::Arena;
	for (int32 Try = 0; Try < MaxTries; ++Try)
	{
		FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), static_cast<uint32>(Try * 7919 + GloamIndex(Style)))));
		FGloamLayout Out;
		Out.Seed = Seed;
		Out.Floor = Floor;
		Out.Style = Style;
		Out.Tries = Try + 1;
		GloamLayoutLocal::FCarver Carver;
		const int32 Target = GloamLayoutLocal::RoomTarget(Rng, Floor);
		// Round five: two or three levels beside each other, each with a shape of its own. The last tries make a flat floor.
		const int32 LevelCount = Try < MaxTries - 4 ? GloamLevels::CountFor(Seed, Floor, Style, Biome) : 1;
		const FGloamFaces Faces = LevelCount > 1 ? GloamShapes5::FacesFor(Seed, Style, Floor, Biome) : FGloamFaces();
		// Each shape on the plate of the hatch stands on a level of its own. Where they cannot, because one has walls and the other stands
		// over the deep, or because no try finds a place for them, the floor is flat. Where there must be levels, those go before the plate.
		const bool bMustHave = GloamLevels::MustHave(Biome);
		const bool bBoth = Faces.Second == EGloamShape5::None || GloamShapes5::HasPads(Faces.First) == GloamShapes5::HasPads(Faces.Second);
		if (LevelCount > 1 && (bBoth || bMustHave))
		{
			TArray<EGloamShape5, TInlineAllocator<2>> Promised;
			if (Faces.First != EGloamShape5::None && (!bMustHave || Try < MaxTries - 5))
			{
				Promised.Add(Faces.First);
				if (bBoth && Faces.Second != EGloamShape5::None) { Promised.Add(Faces.Second); }
			}
			if (Faces.First != EGloamShape5::None) { Out.Style = GloamShapes5::StyleOf(Faces.First); }      // as on a flat floor
			auto CarveLevel = [Biome, &Faces](FRandomStream& Dice, EGloamFloorStyle& LevelStyle, EGloamShape5& LevelShape, int32 Rooms, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Found)
			{
				// The shapes of round five, small enough for a level.
				if (GloamShapes5::DrawLevel(Faces, LevelShape, Dice, Rooms, LevelStyle, Cells, Found)) { return; }
				// Another shape would bring walls to a level of Causeways, whose sisters stand in open water.
				if (LevelShape == EGloamShape5::None && LevelStyle != EGloamFloorStyle::Causeways && GloamShapes4::Draw(static_cast<int32>(Dice.GetUnsignedInt()), Dice, Rooms, LevelStyle, Cells, Found, Biome)) { return; }
				GloamLayoutLocal::FCarver One;
				switch (LevelStyle)
				{
				case EGloamFloorStyle::Galleries: GloamLayoutLocal::CarveGalleries(One, Dice, Rooms); break;
				case EGloamFloorStyle::SiltCaves: GloamLayoutLocal::CarveCaves(One, Dice, Rooms); break;
				case EGloamFloorStyle::Causeways: GloamLayoutLocal::CarveCauseways(One, Dice, Rooms); break;
				case EGloamFloorStyle::Hive:      GloamLayoutLocal::CarveHive(One, Dice, Rooms); break;
				default:                          GloamLayoutLocal::CarveRings(One, Dice, Rooms); break;
				}
				LevelShape = GloamShapes5::ShapeOf(LevelStyle);
				Cells = MoveTemp(One.Cells);
				Found = MoveTemp(One.Rooms);
			};
			if (!GloamLevels::Draw(LevelCount, Rng, Target, Out.Style, Promised, CarveLevel, Carver.Cells, Carver.Rooms, Out.Levels)) { continue; }
			GloamLayoutLocal::CarveNooks(Carver, Rng, Floor, false);
			if (Carver.Secrets.Num() == 0) { continue; }
			GloamLevels::Settle(Carver.Cells, Out.Levels);
			GloamLayoutLocal::Crop(Carver, Out);
			if (Out.Width == 0) { continue; }
			GloamLevels::Follow(Out.Levels, Out.Rooms[0].Centre - Carver.Rooms[0].Centre);
			if (!GloamLevels::PickLinks(Out, Rng) || !GloamLevels::PickRooms(Out, Rng) || !Check(Out).IsEmpty()) { continue; }
			GloamLayoutLocal::Finish(Out, Rng, Biome, SeenSets);
			if (Out.ChestCells.Num() > 0 && Check(Out).IsEmpty()) { return Out; }
			continue;
		}
		// Round five asks first: thirteen shapes, alone or two together. With Gloam.Trial.Shapes5 at 0 it rolls no dice and changes nothing.
		const bool bFive = GloamShapes5::Draw(Seed, Rng, Target, Floor, Out.Style, Carver.Cells, Carver.Rooms, Out.Notes,
			[](EGloamFloorStyle Old, FRandomStream& Dice, int32 Wanted, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms) { GloamLayoutLocal::CarveOld(Old, Dice, Wanted, Cells, Rooms); }, Biome);
		if (bFive && Out.Notes.bRefused) { continue; }
		// Round four: two more shapes may take the place of the old ones. Off unless Gloam.Trial.Shapes says so.
		const bool bDrawn = bFive || GloamShapes4::Draw(Seed, Rng, Target, Out.Style, Carver.Cells, Carver.Rooms, Biome);
		if (bFive) { Out.Shape = Out.Notes.First == EGloamShape5::LongCut ? EGloamShape4::LongCut : (Out.Notes.First == EGloamShape5::Quarter ? EGloamShape4::Quarter : EGloamShape4::None); }
		else if (bDrawn) { Out.Shape = GloamShapes4::ShapeFor(Seed, Style, Biome); }
		else
		switch (Style)
		{
		case EGloamFloorStyle::Galleries: GloamLayoutLocal::CarveGalleries(Carver, Rng, Target); break;
		case EGloamFloorStyle::SiltCaves: GloamLayoutLocal::CarveCaves(Carver, Rng, Target); break;
		case EGloamFloorStyle::Arena:     GloamLayoutLocal::CarveArena(Carver, Rng, Floor, Boss, Out, Hall); break;
		case EGloamFloorStyle::Causeways: GloamLayoutLocal::CarveCauseways(Carver, Rng, Target); break;
		case EGloamFloorStyle::Hive:      GloamLayoutLocal::CarveHive(Carver, Rng, Target); break;
		default:                          GloamLayoutLocal::CarveRings(Carver, Rng, Target); break;
		}
		// The first tries insist on the full size and on a secret; the last ones take what is sound.
		const bool bStrict = Try < MaxTries - 4;
		if (bStrict && !bArena && Carver.Rooms.Num() * 10 < Target * 8) { continue; }
		GloamLayoutLocal::CarveNooks(Carver, Rng, Floor, bArena);
		if (bStrict && Carver.Secrets.Num() == 0) { continue; }
		GloamLayoutLocal::Crop(Carver, Out);
		if (Out.Width == 0) { continue; }
		if (Out.Rooms.Num() > 0) { Out.Notes.Shift(Out.Rooms[0].Centre - Carver.Rooms[0].Centre); }
		if (!bArena && !GloamLayoutLocal::PickRooms(Out, Rng)) { continue; }
		if (!Check(Out).IsEmpty()) { continue; }
		GloamLayoutLocal::Finish(Out, Rng, Biome, SeenSets);
		if (Check(Out).IsEmpty() && Out.ChestCells.Num() > 0)
		{
			GloamShapes5::Recheck(Out);
			return Out;
		}
	}
	FGloamLayout Out = MakePlain(Seed, Floor, Biome);
	Out.Tries = MaxTries;
	return Out;
}

uint64 GloamLayouts::SetsOf(const FGloamLayout& Layout)
{
	static_assert(GloamCount<EGloamRoomSet>() <= 64, "One bit for each");
	uint64 Sets = 0;
	for (const FGloamRoom& Room : Layout.Rooms) { if (Room.Set != EGloamRoomSet::None) { Sets |= uint64(1) << GloamIndex(Room.Set); } }
	return Sets;
}

FGloamLayout GloamLayouts::MakePlain(int32 Seed, int32 Floor, EGloamBiome Biome)
{
	FGloamLayout Out;
	Out.Seed = Seed;
	Out.Floor = Floor;
	Out.Style = EGloamFloorStyle::Galleries;
	Out.bPlain = true;
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x9Du)));
	GloamLayoutLocal::FCarver Carver;
	GloamLayoutLocal::CarvePlain(Carver);
	GloamLayoutLocal::CarveNooks(Carver, Rng, Floor, false);
	GloamLayoutLocal::Crop(Carver, Out);
	Out.StartRoom = 0;
	Out.ExitRoom = 8;
	Out.Start = Out.Rooms[0].Centre;
	Out.Exit = Out.Rooms[8].Centre;
	Out.EventCell = Out.Rooms[4].Centre;
	Out.LampCells = { Out.Rooms[4].Centre, Out.Rooms[1].Centre, Out.Rooms[3].Centre };
	// A boss floor must still work when the arena fails.
	Out.BossCell = Out.Exit;
	GloamLayoutLocal::Finish(Out, Rng, Biome);
	return Out;
}

void GloamLayouts::OpenNook(FGloamLayout& Layout, const FGloamNook& Nook)
{
	if (!Nook.IsValid() || !Layout.InGrid(Nook.Throat)) { return; }
	Layout.Cells[Nook.Throat.Y * Layout.Width + Nook.Throat.X] = EGloamCell::Passage;
	for (const FIntPoint& C : Nook.Cells)
	{
		if (Layout.InGrid(C)) { Layout.Cells[C.Y * Layout.Width + C.X] = EGloamCell::Room; }
	}
}

FGloamLayout GloamLayouts::OpenAll(const FGloamLayout& Layout, bool bVault)
{
	FGloamLayout Out = Layout;
	for (const FGloamNook& Nook : Layout.Secrets) { OpenNook(Out, Nook); }
	if (bVault) { OpenNook(Out, Layout.Vault); }
	return Out;
}

TArray<int32> GloamLayouts::Distances(const FGloamLayout& Layout, const FIntPoint& From)
{
	TArray<int32> Steps;
	Steps.Init(INDEX_NONE, Layout.Width * Layout.Height);
	if (!Layout.IsOpen(From)) { return Steps; }
	TArray<FIntPoint> Queue;
	Queue.Add(From);
	Steps[From.Y * Layout.Width + From.X] = 0;
	for (int32 Next = 0; Next < Queue.Num(); ++Next)
	{
		const FIntPoint Here = Queue[Next];
		const int32 Done = Steps[Here.Y * Layout.Width + Here.X];
		for (const FIntPoint& Step : GloamLayoutLocal::Sides)
		{
			const FIntPoint There = Here + Step;
			if (!Layout.IsOpen(There)) { continue; }
			int32& Value = Steps[There.Y * Layout.Width + There.X];
			if (Value == INDEX_NONE) { Value = Done + 1; Queue.Add(There); }
		}
	}
	return Steps;
}

int32 GloamLayouts::CountLoops(const FGloamLayout& Layout)
{
	// For one connected area of squares: holes = 1 - (cells - shared sides + full 2 x 2 blocks).
	int32 CellCount = 0;
	int32 Shared = 0;
	int32 Blocks = 0;
	for (int32 Y = 0; Y < Layout.Height; ++Y)
	{
		for (int32 X = 0; X < Layout.Width; ++X)
		{
			if (!Layout.IsOpen(FIntPoint(X, Y))) { continue; }
			const bool bEast = Layout.IsOpen(FIntPoint(X + 1, Y));
			const bool bSouth = Layout.IsOpen(FIntPoint(X, Y + 1));
			++CellCount;
			Shared += (bEast ? 1 : 0) + (bSouth ? 1 : 0);
			if (bEast && bSouth && Layout.IsOpen(FIntPoint(X + 1, Y + 1))) { ++Blocks; }
		}
	}
	if (!Layout.Levels.IsFlat())
	{
		int32 Loops = 0;                    // several areas, and the rims of holes are no loops
		for (int32 Level = 0; Level < Layout.Levels.Num(); ++Level) { Loops += GloamLevels::CountLoops(Layout, Level); }
		return Loops;
	}
	return 1 - (CellCount - Shared + Blocks);
}

FString GloamLayouts::Check(const FGloamLayout& Layout)
{
	if (Layout.Width < 3 || Layout.Height < 3 || Layout.Width > MaxSide || Layout.Height > MaxSide) { return TEXT("size out of range"); }
	if (Layout.Cells.Num() != Layout.Width * Layout.Height) { return TEXT("cell count does not match the size"); }
	if (!Layout.IsOpen(Layout.Start)) { return TEXT("start is closed"); }
	if (!Layout.IsOpen(Layout.Exit)) { return TEXT("exit is closed"); }
	const FString BrokenLevels = GloamLevels::Check(Layout);
	if (!BrokenLevels.IsEmpty()) { return BrokenLevels; }
	const TArray<int32> Steps = GloamLevels::Distances(Layout, Layout.Start);
	int32 Longest = 0;
	for (int32 Y = 0; Y < Layout.Height; ++Y)
	{
		for (int32 X = 0; X < Layout.Width; ++X)
		{
			if (!Layout.IsOpen(FIntPoint(X, Y))) { continue; }
			if (X == 0 || Y == 0 || X == Layout.Width - 1 || Y == Layout.Height - 1) { return TEXT("open cell on the rim"); }
			const int32 Step = Steps[Y * Layout.Width + X];
			if (Step == INDEX_NONE) { return TEXT("an open cell cannot be reached"); }
			Longest = FMath::Max(Longest, Step);
		}
	}
	// The Mooring is one raft. Nobody gets lost on it, so it owes no loop, no events and no long way.
	if (Layout.Style == EGloamFloorStyle::Mooring)
	{
		return Layout.HazardCells.Num() + Layout.Secrets.Num() + Layout.ChestCells.Num() > 0 ? FString(TEXT("something dangerous or hidden is at the Mooring")) : FString();
	}
	if (Steps[Layout.Exit.Y * Layout.Width + Layout.Exit.X] * 10 < Longest * 6) { return TEXT("exit is too near the start"); }
	// The walk around the well is a loop by itself, so Rings must have another one.
	if (CountLoops(Layout) < (Layout.Style == EGloamFloorStyle::Rings && !Layout.bPlain && Layout.Levels.IsFlat() ? 2 : 1)) { return TEXT("no loop"); }
	if (Layout.Style != EGloamFloorStyle::Arena)
	{
		const int32 Rooms = Layout.Rooms.Num() - Layout.Ways.Bare.Num();      // what low water has laid open comes on top
		if (Rooms < MinRooms || Rooms > MaxRooms) { return TEXT("room count out of range"); }
		if (!Layout.IsOpen(Layout.EventCell) || Layout.EventCell == Layout.Start || Layout.EventCell == Layout.Exit) { return TEXT("bad event cell"); }
		if (Layout.LampCells.Num() != 3) { return TEXT("lamp cells are missing"); }
	}
	else
	{
		if (!Layout.IsOpen(Layout.BossCell)) { return TEXT("boss cell is closed"); }
		const FIntPoint Between = Layout.GateOutside - Layout.GateInside;
		if (!Layout.IsOpen(Layout.GateInside) || !Layout.IsOpen(Layout.GateOutside)
			|| FMath::Abs(Between.X) + FMath::Abs(Between.Y) != 1) { return TEXT("bad gate"); }
	}

	// Shut rooms: closed now, off one open cell, touching nothing else.
	auto CheckNook = [&Layout](const FGloamNook& Nook) -> FString
	{
		if (!Layout.IsOpen(Nook.Door)) { return TEXT("a shut room has no door"); }
		if (GloamLayoutLocal::Apart(Nook.Door, Nook.Throat) != 1) { return TEXT("a shut room is not beside its door"); }
		TArray<FIntPoint> All = Nook.Cells;
		All.Add(Nook.Throat);
		bool bJoined = false;
		for (const FIntPoint& C : All)
		{
			if (C.X < 1 || C.Y < 1 || C.X >= Layout.Width - 1 || C.Y >= Layout.Height - 1) { return TEXT("a shut room is on the rim"); }
			if (Layout.At(C) != EGloamCell::Void) { return TEXT("a shut room is already open"); }
			for (const FIntPoint& Way : GloamLayoutLocal::Sides)
			{
				const FIntPoint Next = C + Way;
				if (C == Nook.Throat && Nook.Cells.Contains(Next)) { bJoined = true; }
				if (Layout.IsOpen(Next) && !(C == Nook.Throat && Next == Nook.Door)) { return TEXT("a shut room has a second way in"); }
			}
		}
		return bJoined ? FString() : FString(TEXT("a shut room is not joined to its throat"));
	};
	for (const FGloamNook& Nook : Layout.Secrets)
	{
		const FString Broken = CheckNook(Nook);
		if (!Broken.IsEmpty()) { return Broken; }
	}
	if (Layout.Vault.IsValid())
	{
		const FString Broken = CheckNook(Layout.Vault);
		if (!Broken.IsEmpty()) { return Broken; }
	}
	for (const FIntPoint& C : Layout.ChestCells) { if (!Layout.IsOpen(C)) { return TEXT("a chest stands in rock"); } }

	// Hazards never stand between two parts of the floor.
	if (Layout.HazardCells.Num() > 0)
	{
		FGloamLayout Without = Layout;
		for (const FIntPoint& C : Layout.HazardCells)
		{
			if (!Layout.IsOpen(C)) { return TEXT("a hazard in rock"); }
			const FIntPoint Off = C - Layout.Start;
			if (Off.X * Off.X + Off.Y * Off.Y < HazardSafe * HazardSafe) { return TEXT("a hazard near the start"); }
			Without.Cells[C.Y * Layout.Width + C.X] = EGloamCell::Blocked;
		}
		if (!Without.IsOpen(Layout.Exit)) { return TEXT("a hazard on the exit"); }
		const TArray<int32> Around = GloamLevels::Distances(Without, Without.Start);
		for (int32 Index = 0; Index < Around.Num(); ++Index)
		{
			if (Around[Index] == INDEX_NONE && Without.IsOpen(FIntPoint(Index % Layout.Width, Index / Layout.Width))) { return TEXT("a hazard blocks the way"); }
		}
	}
	return FString();
}
