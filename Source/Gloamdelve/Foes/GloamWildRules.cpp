#include "Foes/GloamWildRules.h"

#include <cmath>

namespace GloamWildRules
{
	namespace
	{
		// Written out instead of asked of cos and sin, so that every compiler and the Python model get the same numbers.
		constexpr double Ways[16][2] = {
			{ 1.0, 0.0 }, { 0.92388, 0.382683 }, { 0.707107, 0.707107 }, { 0.382683, 0.92388 },
			{ 0.0, 1.0 }, { -0.382683, 0.92388 }, { -0.707107, 0.707107 }, { -0.92388, 0.382683 },
			{ -1.0, 0.0 }, { -0.92388, -0.382683 }, { -0.707107, -0.707107 }, { -0.382683, -0.92388 },
			{ 0.0, -1.0 }, { 0.382683, -0.92388 }, { 0.707107, -0.707107 }, { 0.92388, -0.382683 } };

		constexpr double NearSpot = 120.0;          // as good as there
		constexpr double KinReach = 1200.0;         // so far away kin still counts as with it
		constexpr double Scent = 2400.0;            // of blood
		constexpr double KnownGround = 6500.0;
		constexpr double RestAfterKill = 240.0;     // the whole pack: one meal is enough for all of them
		constexpr double SeenAgain = 4.0;           // seconds a hunter keeps after what it no longer sees
		constexpr double LongestHunt = 24.0;
		constexpr double RestAfterHunt = 14.0;
		constexpr double WarnSeconds = 2.0;
		constexpr double HarryRing = 520.0;
		constexpr double Weary = 600.0;             // seconds from rested to dead tired
		constexpr double SleepSeconds = 80.0;
		constexpr double Uneasy = 420.0;            // seconds away from home until it wants to go back
		constexpr double MealPerSecond = 1.0 / 12.0;
		constexpr double GrazePerSecond = 1.0 / 25.0;
		constexpr double HitChance = 0.65;          // of a dot's blow; bodies aim for themselves
		constexpr double YoungEvery = 150.0;
		constexpr double MetAgain = 60.0;

		constexpr uint64_t Kelp = 1ull << 1, Halls = 1ull << 0, Boiler = 1ull << 2, Reef = 1ull << 3, Star = 1ull << 4, Ink = 1ull << 5, Frost = 1ull << 6, Town = 1ull << 7, Maw = 1ull << 8, Salt = 1ull << 9, Root = 1ull << 10;
		constexpr uint32_t Everywhere = Halls | Kelp | Boiler | Reef | Star | Ink | Frost | Town | Maw | Salt | Root;

		constexpr uint32_t Hound = Bit(ESort::KelpHound), Crab = Bit(ESort::LanternCrab), Eel = Bit(ESort::GutterEel), Moth = Bit(ESort::CinderMoth), Ray = Bit(ESort::InkRay),
			Jelly = Bit(ESort::BellJelly), Boar = Bit(ESort::RustBoar), Eelet = Bit(ESort::MirrorEelet), Owl = Bit(ESort::StarOwl), Heron = Bit(ESort::GlassHeron), Siltling = Bit(ESort::Siltling);

		constexpr FRow Rows[NumSorts] = {
			// name            health blow speed every reach sight flight courage
			{ ESort::KelpHound, "Kelp Hound", 40, 11, 430, 2.4, 170, 1600, 650, 1.25,
				Siltling | Eelet | Heron, Boar, 0, Boar, Bit(EDraw::Blood), Bit(EDraw::Flame), Bit(EWatch::Dark) | Bit(EWatch::Ebb), 0, 360, 0.5, true, false, true, EMood::Attack, 850, 2, 1.0, Halls | Kelp | Frost | Town | Salt },
			{ ESort::LanternCrab, "Lantern Crab", 95, 15, 200, 2.8, 190, 1000, 450, 0.7,
				Siltling | Eelet, 0, 0, Jelly, Bit(EDraw::Dark), 0, Bit(EWatch::Rising) | Bit(EWatch::Dark), 0, 420, 0.45, true, false, false, EMood::Attack, 550, 3, 1.6, Halls | Reef | Frost | Maw | Salt },
			{ ESort::GutterEel, "Gutter Eel", 46, 14, 340, 3.0, 190, 1100, 400, 0.9,
				0, 0, Siltling | Eelet, 0, Bit(EDraw::Blood) | Bit(EDraw::Water), 0, Bit(EWatch::Rising) | Bit(EWatch::Dark), 0, 400, 0.45, true, false, false, EMood::Attack, 550, 6, 1.2, Kelp | Boiler | Maw | Root },
			{ ESort::CinderMoth, "Cinder Moth", 14, 7, 420, 2.6, 150, 1300, 500, 9.0,
				0, 0, 0, Owl | Jelly, Bit(EDraw::Flame), Bit(EDraw::Water), Bit(EWatch::Dark), 0, 300, 0.0, false, false, true, EMood::Attack, 480, 7, 0.4, Boiler | Star | Ink | Town | Root },
			{ ESort::InkRay, "Ink Ray", 52, 12, 300, 3.0, 180, 1300, 500, 1.2,
				Eelet, 0, 0, 0, Bit(EDraw::Ink), Bit(EDraw::Flame), Bit(EWatch::Rising), 0, 400, 0.5, false, false, false, EMood::Attack, 550, 11, 1.3, Reef | Star | Ink | Maw },
			{ ESort::BellJelly, "Bell Jelly", 44, 11, 180, 2.6, 150, 700, 300, 0.8,
				Siltling | Eelet | Moth, 0, 0, 0, Bit(EDraw::Water), 0, Bit(EWatch::Rising), 0, 500, 0.0, false, true, false, EMood::Attack, 420, 4, 1.1, Halls | Kelp | Reef | Maw | Root },
			{ ESort::RustBoar, "Rust Boar", 130, 20, 380, 3.4, 190, 1200, 350, 0.35,
				0, 0, 0, 0, Bit(EDraw::Grain), 0, Bit(EWatch::Still) | Bit(EWatch::Ebb), 850, 300, 0.0, false, false, true, EMood::Threaten, 650, 8, 2.0, Boiler | Halls | Frost | Town | Salt | Root },
			{ ESort::MirrorEelet, "Mirror Eelet", 18, 8, 460, 2.6, 130, 1000, 520, 9.0,
				0, 0, 0, Hound | Crab | Eel | Ray | Jelly | Boar | Owl | Heron, Bit(EDraw::Shine), 0, Bit(EWatch::Rising) | Bit(EWatch::Still), 0, 300, 0.0, false, false, true, EMood::Shy, 420, 13, 0.5, Reef | Star | Ink | Salt },
			{ ESort::StarOwl, "Star Owl", 58, 14, 420, 2.8, 200, 1700, 400, 1.0,
				Moth | Eelet, 0, 0, 0, Bit(EDraw::Quiet), 0, Bit(EWatch::Dark), 0, 400, 0.5, false, false, false, EMood::Attack, 650, 17, 1.5, Star | Kelp | Ink | Town | Root },
			{ ESort::GlassHeron, "Glass Heron", 44, 18, 270, 3.2, 230, 1500, 800, 1.1,
				Eelet, 0, 0, Hound, Bit(EDraw::Water), 0, Bit(EWatch::Still) | Bit(EWatch::Rising), 0, 380, 0.5, false, false, false, EMood::Attack, 700, 6, 1.5, Everywhere },
			{ ESort::Siltling, "Siltling", 22, 6, 380, 2.2, 140, 1000, 600, 3.0,
				0, 0, 0, Hound | Crab | Jelly | Eel, Bit(EDraw::Dark) | Bit(EDraw::Grain), 0, Bit(EWatch::Still) | Bit(EWatch::Dark), 0, 300, 0.0, false, false, true, EMood::Attack, 900, 1, 0.5, Everywhere },
		};

		// Kinds that have something to do with each other. Every region has one from the first floor on which
		// it can be met; the test proves it.
		constexpr FWeb Webs[] = {
			{ ESort::KelpHound, 3, 4, ESort::Siltling, 4, 6 },
			{ ESort::LanternCrab, 2, 3, ESort::Siltling, 4, 6 },
			{ ESort::BellJelly, 3, 4, ESort::Siltling, 4, 5 },
			{ ESort::KelpHound, 4, 5, ESort::RustBoar, 2, 2 },
			{ ESort::KelpHound, 3, 4, ESort::GlassHeron, 2, 2 },
			{ ESort::LanternCrab, 2, 3, ESort::MirrorEelet, 5, 7 },
			{ ESort::BellJelly, 3, 4, ESort::LanternCrab, 2, 2 },
			{ ESort::StarOwl, 2, 2, ESort::CinderMoth, 5, 8 },
			{ ESort::StarOwl, 2, 2, ESort::MirrorEelet, 5, 7 },
			{ ESort::InkRay, 2, 3, ESort::MirrorEelet, 5, 7 },
			{ ESort::GlassHeron, 2, 3, ESort::MirrorEelet, 5, 7 },
			{ ESort::GutterEel, 2, 3, ESort::Siltling, 4, 6 },
			{ ESort::RustBoar, 2, 2, ESort::Siltling, 4, 6 },
		};

		double Gap(double Ax, double Ay, double Bx, double By) { return std::sqrt((Ax - Bx) * (Ax - Bx) + (Ay - By) * (Ay - By)); }
		double Kept(double Value) { return Value < 0.0 ? 0.0 : Value > 1.0 ? 1.0 : Value; }
	}

	const FRow& Row(ESort Sort) { return Rows[static_cast<int>(Sort)]; }

	bool MayHunt(ESort Hunter, ESort Prey, int Kin)
	{
		const FRow& R = Row(Hunter);
		return (R.Hunts & Bit(Prey)) != 0 || (Kin >= 4 && (R.PackHunts & Bit(Prey)) != 0);
	}

	bool AreFoes(ESort A, ESort B)
	{
		const FRow& One = Row(A);
		const FRow& Two = Row(B);
		return A != B && (((One.Hunts | One.PackHunts | One.WetHunts) & Bit(B)) != 0 || ((Two.Hunts | Two.PackHunts | Two.WetHunts) & Bit(A)) != 0);
	}

	// ---------------------------------------------------------------- Dice and ground

	void FDice::Seed(uint32_t Value)
	{
		// Neighbouring seeds must not give neighbouring rows.
		Value = (Value ^ 61u) ^ (Value >> 16);
		Value *= 9u;
		Value ^= Value >> 4;
		Value *= 0x27d4eb2du;
		Value ^= Value >> 15;
		State = Value != 0u ? Value : 0x9e3779b9u;
	}

	uint32_t FDice::Next()
	{
		State ^= State << 13;
		State ^= State >> 17;
		State ^= State << 5;
		return State;
	}

	double FDice::Unit() { return static_cast<double>(Next() >> 8) / 16777216.0; }
	int FDice::Below(int Count) { return Count <= 1 ? 0 : static_cast<int>(Unit() * Count); }

	int FGround::CellAt(double X, double Y) const
	{
		const int Cx = static_cast<int>(std::floor(X / Cell)), Cy = static_cast<int>(std::floor(Y / Cell));
		return In(Cx, Cy) ? Cy * Wide + Cx : -1;
	}
	bool FGround::OpenAt(double X, double Y) const { const int At = CellAt(X, Y); return At >= 0 && Open[At] != 0; }
	bool FGround::WetAt(double X, double Y) const { const int At = CellAt(X, Y); return At >= 0 && Wet[At] != 0; }

	// In the water or on its edge.
	bool FGround::NearWet(double X, double Y) const { return WetAt(X, Y) || WetAt(X - Cell, Y) || WetAt(X + Cell, Y) || WetAt(X, Y - Cell) || WetAt(X, Y + Cell); }

	bool FGround::Sees(double Ax, double Ay, double Bx, double By) const
	{
		const double Long = Gap(Ax, Ay, Bx, By);
		const int Steps = static_cast<int>(Long / 130.0) + 1;
		for (int i = 1; i <= Steps; ++i)
		{
			const double T = static_cast<double>(i) / Steps;
			if (!OpenAt(Ax + (Bx - Ax) * T, Ay + (By - Ay) * T)) { return false; }
		}
		return true;
	}

	// ---------------------------------------------------------------- The field

	void FField::Clear()
	{
		*this = FField();
		YoungIn = YoungEvery;
	}

	int FField::Add(ESort Sort, double X, double Y, uint32_t Seed)
	{
		if (Num >= MostAnimals || static_cast<int>(Sort) >= NumSorts) { return -1; }
		FAnimal& Me = A[Num];
		Me = FAnimal();
		Me.Sort = Sort;
		Me.bUp = true;
		// A nest inside a wall would never be found again: the middle of the nearest open cell instead.
		if (!Ground.OpenAt(X, Y))
		{
			double Nearest = 1e18, BestX = X, BestY = Y;
			for (int i = 0; i < Ground.Wide * Ground.High; ++i)
			{
				const double Cx = (i % Ground.Wide + 0.5) * Cell, Cy = (i / Ground.Wide + 0.5) * Cell;
				const double Away = Gap(X, Y, Cx, Cy);
				if (Ground.Open[i] && Away < Nearest) { Nearest = Away; BestX = Cx; BestY = Cy; }
			}
			X = BestX;
			Y = BestY;
		}
		Me.X = Me.HomeX = Me.LastX = X;
		Me.Y = Me.HomeY = Me.LastY = Y;
		Me.Dice.Seed(Seed);
		Me.Food = 0.15 + 0.6 * Me.Dice.Unit();
		Me.Rest = 0.6 * Me.Dice.Unit();
		Me.CallLeft = 8.0 + 40.0 * Me.Dice.Unit();
		return Num++;
	}

	void FField::AddSpot(EDraw What, double X, double Y)
	{
		if (NumSpots >= MostSpots) { return; }
		Spots[NumSpots++] = { X, Y, What, 1.0 };
	}

	void FField::Tell(ENews What, int One, int Other)
	{
		if (NumNews < MostNews) { News[NumNews++] = { What, One, Other }; }
	}

	void FField::NoteMeeting(int One, int Other)
	{
		int S = static_cast<int>(A[One].Sort), T = static_cast<int>(A[Other].Sort);
		if (S == T) { return; }
		if (S > T) { const int Keep = S; S = T; T = Keep; }
		const bool bNew = LastMet[S][T] == 0.0 || Clock - LastMet[S][T] >= MetAgain;
		if (bNew)
		{
			++Meetings;
			LastMet[S][T] = Clock;
			Tell(ENews::Met, One, Other);
		}
	}

	double FField::PowerOf(int Index) const
	{
		const FAnimal& Me = A[Index];
		const FRow& R = Row(Me.Sort);
		return Me.bUp ? Me.Health * R.Health * R.Blow / R.Every : 0.0;
	}

	double FField::PowerAround(int Index, double Reach) const
	{
		double Sum = 0.0;
		for (int i = 0; i < Num; ++i)
		{
			if (A[i].bUp && A[i].Sort == A[Index].Sort && Gap(A[i].X, A[i].Y, A[Index].X, A[Index].Y) <= Reach) { Sum += PowerOf(i); }
		}
		return Sum;
	}

	int FField::KinAround(int Index, double Reach) const
	{
		int Count = 0;
		for (int i = 0; i < Num; ++i)
		{
			if (A[i].bUp && A[i].Sort == A[Index].Sort && Gap(A[i].X, A[i].Y, A[Index].X, A[Index].Y) <= Reach) { ++Count; }
		}
		return Count;
	}

	void FField::Look(int Index, FView& Out) const
	{
		const FAnimal& Me = A[Index];
		const FRow& R = Row(Me.Sort);
		const double Eyes = Haze > 0.0 && Haze < R.Sight ? Haze : R.Sight;
		const double Reach = Me.Doing == EDoing::Sleep ? R.Sight * 0.35 : Eyes;
		Out.Kin = KinAround(Index, KinReach);
		Out.KinPower = PowerAround(Index, KinReach);
		double BestPrey = 1e9;
		for (int i = 0; i < Num; ++i)
		{
			const FAnimal& It = A[i];
			if (i == Index || !It.bUp || It.Sort == Me.Sort) { continue; }
			const double Far = Gap(Me.X, Me.Y, It.X, It.Y);
			if (Far > Reach) { continue; }
			// A heron stands up to one hound, not to a pack.
			const bool bFears = (R.Fears & Bit(It.Sort)) != 0 && It.Doing != EDoing::Sleep && (Me.Sort != ESort::GlassHeron || KinAround(i, KinReach) >= 2);
			// An eel takes whatever bleeds in the water, and small things that only wade there.
			const bool bEelPrey = Me.Sort == ESort::GutterEel && (It.Health < 0.7 || (R.WetHunts & Bit(It.Sort)) != 0) && Ground.NearWet(It.X, It.Y);
			const bool bPrey = bEelPrey || MayHunt(Me.Sort, It.Sort, Out.Kin);
			const bool bInPlace = R.Place > 0.0 && It.Doing != EDoing::Flee && Gap(It.X, It.Y, Me.HomeX, Me.HomeY) < R.Place;
			if (!bFears && !bPrey && !bInPlace) { continue; }
			if (!Ground.Sees(Me.X, Me.Y, It.X, It.Y)) { continue; }
			if (bFears && Far < Out.ThreatGap) { Out.Threat = i; Out.ThreatGap = Far; }
			if (bPrey && Far * (0.4 + It.Health) < BestPrey) { BestPrey = Far * (0.4 + It.Health); Out.Prey = i; Out.PreyGap = Far; }
			if (bInPlace && Far < Out.IntruderGap) { Out.Intruder = i; Out.IntruderGap = Far; }
		}
	}

	void FField::Begin(int Index, EDoing What, int Target)
	{
		FAnimal& Me = A[Index];
		if (Me.Doing == What && Me.Target == Target) { return; }
		const bool bHadHunt = Me.Doing == EDoing::Hunt || Me.Doing == EDoing::Harry || Me.Doing == EDoing::Defend;
		if (bHadHunt && What != EDoing::Hunt && What != EDoing::Harry && What != EDoing::Defend) { Me.HuntRest = bRestless ? 2.0 : Me.HuntRest > RestAfterHunt ? Me.HuntRest : RestAfterHunt; }
		Me.Doing = What;
		Me.DoingFor = 0.0;
		Me.Target = Target;
		Me.LostFor = 0.0;
		Me.bGoal = false;
		Me.Pause = 0.0;
		if (Target >= 0 && What != EDoing::Eat && What != EDoing::Graze) { NoteMeeting(Index, Target); }      // those two have a place there, not an animal
		if (What == EDoing::Warn) { Tell(ENews::Warned, Index, Target); }
	}

	void FField::GoTo(int Index, double X, double Y, double Pace)
	{
		FAnimal& Me = A[Index];
		Me.bGoal = true;
		Me.GoalX = X;
		Me.GoalY = Y;
		Me.Pace = Pace;
	}

	// Away from it, but not into a corner: the way with the most room counts as well.
	void FField::FleeFrom(int Index, double X, double Y)
	{
		FAnimal& Me = A[Index];
		const double Far = Gap(Me.X, Me.Y, X, Y);
		const double Ax = Far > 1.0 ? (Me.X - X) / Far : 1.0, Ay = Far > 1.0 ? (Me.Y - Y) / Far : 0.0;
		int Best = -1;
		double BestScore = -1e9, BestRoom = 0.0;
		for (int i = 0; i < 16; ++i)
		{
			double Room = 0.0;
			while (Room < 900.0 && Ground.OpenAt(Me.X + Ways[i][0] * (Room + 100.0), Me.Y + Ways[i][1] * (Room + 100.0))) { Room += 100.0; }
			const double Score = (Ways[i][0] * Ax + Ways[i][1] * Ay) + Room / 700.0;
			if (Room >= 100.0 && Score > BestScore) { BestScore = Score; Best = i; BestRoom = Room; }
		}
		if (Best < 0) { Me.bGoal = false; Me.Pace = 0.0; return; }
		const double Long = BestRoom < 600.0 ? BestRoom : 600.0;
		GoTo(Index, Me.X + Ways[Best][0] * Long, Me.Y + Ways[Best][1] * Long, Me.DoingFor < 7.0 ? 1.0 : 0.82);
	}

	void FField::RoamOn(int Index, int Reach)
	{
		FAnimal& Me = A[Index];
		if (Me.bGoal && Gap(Me.X, Me.Y, Me.GoalX, Me.GoalY) > NearSpot && Me.DoingFor < 30.0) { return; }
		if (Me.bGoal) { Me.bGoal = false; Me.Pace = 0.0; Me.DoingFor = 0.0; Me.Pause = 0.4 + 1.4 * Me.Dice.Unit(); }
		if (Me.Pause > 0.0 && Me.StillFor < 2.5) { return; }
		// Whoever lives in a pack stays with it: the first of them picks the way, the others keep beside him.
		if (Row(Me.Sort).bHerd)
		{
			for (int i = 0; i < Index; ++i)
			{
				if (!A[i].bUp || A[i].Sort != Me.Sort || A[i].Doing == EDoing::Hero || A[i].Doing == EDoing::Sleep || Gap(Me.X, Me.Y, A[i].X, A[i].Y) > 3000.0) { continue; }
				const double Tx = (A[i].bGoal ? A[i].GoalX : A[i].X) + Ways[(Index * 5) & 15][0] * 190.0, Ty = (A[i].bGoal ? A[i].GoalY : A[i].Y) + Ways[(Index * 5) & 15][1] * 190.0;
				if (Ground.OpenAt(Tx, Ty) && Gap(Me.X, Me.Y, Tx, Ty) > NearSpot) { GoTo(Index, Tx, Ty, Gap(Me.X, Me.Y, Tx, Ty) > 900.0 ? 0.75 : 0.5); return; }
				break;
			}
		}
		// A hungry hunter knows its ground: mostly it follows the scent of its prey instead of going anywhere.
		if (Me.Food > 0.45 && (Row(Me.Sort).Hunts | Row(Me.Sort).PackHunts | Row(Me.Sort).WetHunts) != 0 && Me.HuntRest <= 0.0 && Me.Dice.Unit() < 0.7)
		{
			int Prey = -1, Seen = 0;
			for (int i = 0; i < Num; ++i)
			{
				if (!A[i].bUp || ((Row(Me.Sort).Hunts | Row(Me.Sort).PackHunts | Row(Me.Sort).WetHunts) & Bit(A[i].Sort)) == 0 || Gap(Me.X, Me.Y, A[i].X, A[i].Y) > KnownGround) { continue; }
				++Seen;
				if (Me.Dice.Below(Seen) == 0) { Prey = i; }
			}
			if (Prey >= 0 && Gap(Me.X, Me.Y, A[Prey].X, A[Prey].Y) > 300.0) { GoTo(Index, A[Prey].X, A[Prey].Y, 0.55); return; }
		}
		for (int Try = 0; Try < 16; ++Try)
		{
			const double X = Me.HomeX + (Me.Dice.Unit() * 2.0 - 1.0) * Reach * Cell, Y = Me.HomeY + (Me.Dice.Unit() * 2.0 - 1.0) * Reach * Cell;
			const int At = Ground.CellAt(X, Y);
			if (At < 0 || !Ground.Open[At]) { continue; }
			if (Gap(Me.X, Me.Y, X, Y) < 200.0 || (Try < 12 && IsShunned(Me.Sort, X, Y))) { continue; }
			if (Me.Sort == ESort::GutterEel && Try < 8 && !Ground.Wet[At]) { continue; }        // dry ground only when there is nothing else
			GoTo(Index, X, Y, Me.Food > 0.45 ? 0.55 : 0.38);
			return;
		}
	}

	// Fire, light or water that it cannot bear.
	bool FField::IsShunned(ESort Sort, double X, double Y) const
	{
		const uint32_t Bad = Row(Sort).Shuns;
		for (int i = 0; Bad != 0 && i < NumSpots; ++i) { if ((Bad & Bit(Spots[i].What)) != 0 && Gap(X, Y, Spots[i].X, Spots[i].Y) < 600.0) { return true; } }
		return Bad != 0 && Sort == ESort::CinderMoth && Ground.WetAt(X, Y);
	}

	int FField::FindSpot(FAnimal& Me, uint32_t Wanted, double Reach) const
	{
		int Best = -1;
		double BestScore = 1e18;
		for (int i = 0; i < NumSpots; ++i)
		{
			if ((Wanted & Bit(Spots[i].What)) == 0 || Spots[i].Left < 0.2 || (Me.NoWay >> i & 1u) != 0) { continue; }
			const double Far = Gap(Me.X, Me.Y, Spots[i].X, Spots[i].Y);
			if (Far >= Reach) { continue; }
			// Near ones are more likely, but not the same one every day.
			const double Score = Far * (0.4 + Me.Dice.Unit());
			if (Score < BestScore) { BestScore = Score; Best = i; }
		}
		return Best;
	}

	int FField::FindRemains(const FAnimal& Me, double Reach) const
	{
		int Best = -1;
		double BestGap = Reach;
		for (int i = 0; i < MostRemains; ++i)
		{
			if (Remains[i].Food <= 0.0) { continue; }
			const double Far = Gap(Me.X, Me.Y, Remains[i].X, Remains[i].Y);
			if (Far < BestGap) { BestGap = Far; Best = i; }
		}
		return Best;
	}

	// ---------------------------------------------------------------- What it does next

	// True: the hero is what counts now.
	bool FField::ThinkOfHero(int Index)
	{
		FAnimal& Me = A[Index];
		if (Me.Doing == EDoing::Hero) { return true; }
		if (!Hero.bThere || !Me.bReal) { return false; }
		const FRow& R = Row(Me.Sort);
		const double Far = Gap(Me.X, Me.Y, Hero.X, Hero.Y);
		// Asleep it notices less; in the middle of a hunt it has eyes for nothing else unless he comes close.
		const double Minds = Me.Doing == EDoing::Sleep ? R.HeroNear * 0.5 : (Me.Doing == EDoing::Hunt || Me.Doing == EDoing::Harry) ? R.HeroNear * 0.6 : R.HeroNear;
		if (Far > Minds || !Ground.Sees(Me.X, Me.Y, Hero.X, Hero.Y)) { return false; }
		if (R.Mood == EMood::Shy)
		{
			if (Me.Doing != EDoing::Flee || Me.Target != -2) { Begin(Index, EDoing::Flee, -2); }        // -2: the hero
			FleeFrom(Index, Hero.X, Hero.Y);
			Me.LostFor = 0.0;
			return true;
		}
		if (R.Mood == EMood::Threaten && Far > R.HeroNear * 0.55)
		{
			// It shows first that this is its place. Whoever leaves has nothing to fear.
			if (Me.Doing != EDoing::Warn || Me.Target != -2) { Begin(Index, EDoing::Warn, -2); }
			Me.bGoal = false;
			Me.Pace = 0.0;
			if (Me.DoingFor < WarnSeconds * 2.0) { return true; }
		}
		TurnOnHero(Index, true);
		return true;
	}

	void FField::TurnOnHero(int Index, bool bTellKin)
	{
		if (Index < 0 || Index >= Num || !A[Index].bUp || A[Index].Doing == EDoing::Hero) { return; }
		Begin(Index, EDoing::Hero, -2);
		A[Index].Pace = 0.0;
		Tell(ENews::OnHero, Index, -1);
		if (!bTellKin) { return; }
		for (int i = 0; i < Num; ++i)
		{
			if (i != Index && A[i].bUp && A[i].bReal && A[i].Sort == A[Index].Sort && Row(A[i].Sort).Mood != EMood::Shy && A[i].Doing != EDoing::Hero
				&& Gap(A[i].X, A[i].Y, A[Index].X, A[Index].Y) < 700.0) { TurnOnHero(i, false); }
		}
	}

	void FField::HeroLost(int Index)
	{
		if (Index < 0 || Index >= Num || A[Index].Doing != EDoing::Hero) { return; }
		Begin(Index, EDoing::Home, -1);
	}

	// Hunger makes bold: down to three fifths of the strength it would like to have.
	bool FField::Dares(int Index, const FView& View) const
	{
		const FAnimal& Me = A[Index];
		const FRow& R = Row(Me.Sort);
		if (View.Prey < 0 || Me.HuntRest > 0.0 || R.bDrifts) { return false; }
		return (R.PackHunts & Bit(A[View.Prey].Sort)) != 0 || View.KinPower >= R.Courage * (1.15 - 0.55 * Me.Food) * PowerAround(View.Prey, 600.0);
	}

	void FField::ThinkOfFood(int Index, const FView& View)
	{
		FAnimal& Me = A[Index];
		const FRow& R = Row(Me.Sort);
		if (Dares(Index, View))
		{
			const bool bRing = (R.PackHunts & Bit(A[View.Prey].Sort)) != 0;
			Begin(Index, bRing ? EDoing::Harry : View.PreyGap > 750.0 ? EDoing::Stalk : EDoing::Hunt, View.Prey);
			GoTo(Index, A[View.Prey].X, A[View.Prey].Y, View.PreyGap > 750.0 ? 0.6 : 1.0);
			return;
		}
		const int Meal = R.bMeat ? FindRemains(Me, Scent) : -1;
		if (Meal >= 0)
		{
			Begin(Index, EDoing::Eat, Meal);
			if (!Me.bGoal) { GoTo(Index, Remains[Meal].X, Remains[Meal].Y, 0.7); }
			return;
		}
		if (Me.Food > R.SpotFeeds + 0.15)
		{
			const int At = FindSpot(Me, R.Draws, 5200.0);
			if (At >= 0)
			{
				Begin(Index, EDoing::Graze, At);
				if (!Me.bGoal) { GoTo(Index, Spots[At].X, Spots[At].Y, 0.5); }
				return;
			}
		}
		if (Me.Doing != EDoing::Roam) { Begin(Index, EDoing::Roam, -1); }
		RoamOn(Index, 7);
	}

	void FField::Think(int Index)
	{
		FAnimal& Me = A[Index];
		const FRow& R = Row(Me.Sort);
		if (ThinkOfHero(Index)) { return; }
		FView View;
		Look(Index, View);

		// Whoever struck it comes first.
		if (Me.HurtAgo < 4.0 && Me.HurtBy >= 0 && A[Me.HurtBy].bUp)
		{
			const bool bStands = Me.Health > 0.3 && View.KinPower >= R.Courage * 0.6 * PowerAround(Me.HurtBy, 500.0);
			if (bStands && Me.Doing != EDoing::Harry && Me.Doing != EDoing::Hunt) { Begin(Index, EDoing::Defend, Me.HurtBy); }
			else if (!bStands && Me.Doing != EDoing::Flee) { Begin(Index, EDoing::Flee, Me.HurtBy); }
		}
		const bool bFighting = Me.Doing == EDoing::Defend || Me.Doing == EDoing::Harry || Me.Doing == EDoing::Hunt;
		// What it fears is too near. A pack that has made up its mind does not run from what it hunts.
		if (View.Threat >= 0 && View.ThreatGap < R.Flight && Me.Doing != EDoing::Flee && !(bFighting && Me.Target == View.Threat))
		{
			const bool bPack = MayHunt(Me.Sort, A[View.Threat].Sort, View.Kin) && Me.Food > 0.35 && Me.Health > 0.4;
			Begin(Index, bPack ? EDoing::Harry : EDoing::Flee, View.Threat);
		}

		switch (Me.Doing)
		{
		case EDoing::Flee:
		{
			const bool bFromHero = Me.Target == -2;
			const bool bGone = !bFromHero && (Me.Target < 0 || !A[Me.Target].bUp);
			const double Tx = bFromHero ? Hero.X : bGone ? Me.X : A[Me.Target].X, Ty = bFromHero ? Hero.Y : bGone ? Me.Y : A[Me.Target].Y;
			const double Far = Gap(Me.X, Me.Y, Tx, Ty);
			const bool bSeen = !bGone && (!bFromHero || Hero.bThere) && Far < R.Sight && (Haze <= 0.0 || Far < Haze) && Ground.Sees(Me.X, Me.Y, Tx, Ty);
			Me.LostFor = bSeen ? 0.0 : Me.LostFor + (Me.bNear ? Beat : Beat * 4.0);
			Me.Safety = Kept(Me.Safety + 0.1);
			if (bGone || Me.LostFor > 3.0 || (Far > R.Flight * 2.2 && Me.DoingFor > 2.0)) { Begin(Index, EDoing::Home, -1); return; }
			FleeFrom(Index, Tx, Ty);
			return;
		}
		case EDoing::Stalk:
		case EDoing::Hunt:
		case EDoing::Harry:
		case EDoing::Defend:
		{
			const bool bGone = Me.Target < 0 || !A[Me.Target].bUp;
			if (!bGone)
			{
				const FAnimal& It = A[Me.Target];
				const double Far = Gap(Me.X, Me.Y, It.X, It.Y);
				Me.LostFor = Far < R.Sight && (Haze <= 0.0 || Far < Haze) && Ground.Sees(Me.X, Me.Y, It.X, It.Y) ? 0.0 : Me.LostFor + (Me.bNear ? Beat : Beat * 4.0);
				const bool bStrayed = Me.Doing == EDoing::Defend && R.Place > 0.0 && Gap(Me.X, Me.Y, Me.HomeX, Me.HomeY) > R.Place * 1.7;
				const bool bLeft = Me.Doing == EDoing::Defend && Me.HurtAgo > 5.0 && (Far > 900.0 || (It.Doing == EDoing::Flee && Far > 260.0));      // whoever runs has understood
				const double Longest = Me.Doing == EDoing::Harry ? LongestHunt * 2.5 : LongestHunt;
				if (Me.LostFor <= SeenAgain && !bStrayed && !bLeft && Me.DoingFor < Longest && Me.Health > 0.25)
				{
					if (Me.Doing == EDoing::Harry)
					{
						if (View.Kin < 3) { Begin(Index, EDoing::Flee, Me.Target); FleeFrom(Index, It.X, It.Y); return; }
						// Round it on a wide ring, each at its own place. In when the blow is ready and it looks at somebody else, or after a while anyway.
						const bool bIn = Me.BlowLeft <= 0.0 && (It.Target != Index || It.Doing == EDoing::Eat || It.Doing == EDoing::Graze || Me.BlowLeft < -2.5);
						if (bIn) { GoTo(Index, It.X, It.Y, 1.1); return; }
						const int Turn = (Index * 5 + static_cast<int>(Clock / 1.5)) & 15;
						double Ring = HarryRing;
						while (Ring > 200.0 && !Ground.OpenAt(It.X + Ways[Turn][0] * Ring, It.Y + Ways[Turn][1] * Ring)) { Ring -= 100.0; }
						GoTo(Index, It.X + Ways[Turn][0] * Ring, It.Y + Ways[Turn][1] * Ring, 0.9);
						return;
					}
					if (Me.Doing == EDoing::Stalk && (Far < 750.0 || It.Doing == EDoing::Flee || Me.DoingFor > 9.0)) { Begin(Index, EDoing::Hunt, Me.Target); }
					GoTo(Index, It.X, It.Y, Me.Doing == EDoing::Stalk ? 0.6 : Me.DoingFor < 12.0 ? 1.0 : 0.8);
					return;
				}
			}
			Me.HurtAgo = 1000.0;                    // enough of him, or the same quarrel would begin again at once
			if (Me.Health <= 0.25 && !bGone) { Begin(Index, EDoing::Flee, Me.Target); FleeFrom(Index, A[Me.Target].X, A[Me.Target].Y); return; }
			Begin(Index, EDoing::Home, -1);
			break;
		}
		case EDoing::Warn:
			if (Me.Target >= 0 && A[Me.Target].bUp && View.Intruder >= 0)
			{
				// It stamps towards the stranger, step by step; then it has said enough.
				if (Me.DoingFor < WarnSeconds) { GoTo(Index, A[View.Intruder].X, A[View.Intruder].Y, 0.25); return; }
				Begin(Index, EDoing::Defend, View.Intruder);
				GoTo(Index, A[View.Intruder].X, A[View.Intruder].Y, 1.0);
				return;
			}
			Begin(Index, EDoing::Home, -1);
			break;
		default:
			break;
		}

		if (View.Intruder >= 0 && Me.HuntRest <= 0.0) { Begin(Index, EDoing::Warn, View.Intruder); GoTo(Index, A[View.Intruder].X, A[View.Intruder].Y, 0.25); return; }

		// Three needs; the highest decides. What it is at already counts a little more, or it would turn round at every corner.
		const bool bLively = (R.Awake & Bit(Watch)) != 0;
		const bool bAtHome = Gap(Me.X, Me.Y, Me.HomeX, Me.HomeY) < 260.0;
		const double Food = Me.Food + (Me.Doing == EDoing::Eat || Me.Doing == EDoing::Graze ? 0.2 : 0.0);
		const double Rest = Me.Rest * (bLively ? 0.6 : 1.1) + (Me.Doing == EDoing::Sleep ? 0.35 : 0.0);
		const bool bShut = bStorm && (Me.Sort == ESort::StarOwl || Me.Sort == ESort::CinderMoth);
		const double Safety = bShut ? 1.0 : Me.Safety + (Me.Doing == EDoing::Home ? 0.2 : 0.0);
		const double Most = Food > Rest ? (Food > Safety ? Food : Safety) : (Rest > Safety ? Rest : Safety);
		if (Most < 0.4)
		{
			if (Me.Doing != EDoing::Roam) { Begin(Index, EDoing::Roam, -1); }
			RoamOn(Index, 4);
			return;
		}
		if (Safety >= Most || Rest >= Most)
		{
			if (!bAtHome)
			{
				if (Me.Doing != EDoing::Home) { Begin(Index, EDoing::Home, -1); }
				GoTo(Index, Me.HomeX, Me.HomeY, Safety > 0.6 ? 0.8 : 0.5);
				return;
			}
			if (Rest >= Safety || Me.Rest > 0.25 || bShut) { Begin(Index, EDoing::Sleep, -1); Me.bGoal = false; Me.Pace = 0.0; }
			else
			{
				if (Me.Doing != EDoing::Roam) { Begin(Index, EDoing::Roam, -1); }
				RoamOn(Index, 1);
			}
			return;
		}

		if (Me.Doing == EDoing::Eat && Me.Target >= 0 && Remains[Me.Target].Food > 0.0 && Me.Food > 0.06)
		{
			const FRemains& Meal = Remains[Me.Target];
			if (Gap(Me.X, Me.Y, Meal.X, Meal.Y) > 170.0) { GoTo(Index, Meal.X, Meal.Y, 0.7); return; }
			// It tugs and shifts its feet; nothing alive stands like a stone.
			if (!Me.bGoal || Gap(Me.X, Me.Y, Me.GoalX, Me.GoalY) < 30.0)
			{
				for (int Try = 0; Try < 6; ++Try)
				{
					const int Turn = Me.Dice.Below(16);
					const double X = Meal.X + Ways[Turn][0] * 70.0, Y = Meal.Y + Ways[Turn][1] * 70.0;
					if (Ground.OpenAt(X, Y) && Gap(Me.X, Me.Y, X, Y) > 40.0) { GoTo(Index, X, Y, 0.12); break; }
				}
			}
			return;
		}
		if (Me.Doing == EDoing::Graze && Me.Target >= 0 && Spots[Me.Target].Left > 0.05 && Me.Food > R.SpotFeeds + 0.02 && !Dares(Index, View))
		{
			const FSpot& At = Spots[Me.Target];
			if (Gap(Me.X, Me.Y, At.X, At.Y) > 330.0) { GoTo(Index, At.X, At.Y, 0.5); return; }
			if (Me.bGoal && Gap(Me.X, Me.Y, Me.GoalX, Me.GoalY) < 40.0) { Me.bGoal = false; Me.Pace = 0.0; Me.Pause = 0.5 + 1.0 * Me.Dice.Unit(); }
			for (int Try = 0; Try < 6 && !Me.bGoal && (Me.Pause <= 0.0 || Me.StillFor >= 2.5); ++Try)
			{
				const int Turn = Me.Dice.Below(16);
				if (Gap(Me.X, Me.Y, At.X + Ways[Turn][0] * 150.0, At.Y + Ways[Turn][1] * 150.0) < 90.0) { continue; }
				if (Ground.OpenAt(At.X + Ways[Turn][0] * 200.0, At.Y + Ways[Turn][1] * 200.0)) { GoTo(Index, At.X + Ways[Turn][0] * 150.0, At.Y + Ways[Turn][1] * 150.0, 0.3); }
			}
			return;
		}
		ThinkOfFood(Index, View);
	}

	// ---------------------------------------------------------------- Ways

	bool FField::FindTrail(int Index, int Goal)
	{
		FAnimal& Me = A[Index];
		const int From = Ground.CellAt(Me.X, Me.Y);
		if (From < 0 || Goal < 0 || !Ground.Open[Goal]) { return false; }
		const int Cells = Ground.Wide * Ground.High;
		for (int i = 0; i < Cells; ++i) { Steps[i] = -1; }
		int Read = 0, Write = 0;
		Queue[Write++] = Goal;
		Steps[Goal] = 0;
		while (Read < Write && Steps[From] < 0)
		{
			const int At = Queue[Read++];
			const int X = At % Ground.Wide, Y = At / Ground.Wide;
			const int Next[4] = { X > 0 ? At - 1 : -1, X + 1 < Ground.Wide ? At + 1 : -1, Y > 0 ? At - Ground.Wide : -1, Y + 1 < Ground.High ? At + Ground.Wide : -1 };
			for (const int To : Next)
			{
				if (To >= 0 && Ground.Open[To] && Steps[To] < 0) { Steps[To] = static_cast<int16_t>(Steps[At] + 1); Queue[Write++] = To; }
			}
		}
		if (Steps[From] < 0) { return false; }
		Me.TrailNum = Me.TrailAt = 0;
		int At = From;
		while (At != Goal && Me.TrailNum < TrailLong)
		{
			const int X = At % Ground.Wide, Y = At / Ground.Wide;
			const int Next[4] = { X > 0 ? At - 1 : -1, X + 1 < Ground.Wide ? At + 1 : -1, Y > 0 ? At - Ground.Wide : -1, Y + 1 < Ground.High ? At + Ground.Wide : -1 };
			int Best = -1;
			for (const int To : Next) { if (To >= 0 && Steps[To] >= 0 && Steps[To] == Steps[At] - 1) { Best = To; break; } }
			if (Best < 0) { break; }
			At = Best;
			Me.Trail[Me.TrailNum++] = At;
		}
		Me.TrailGoal = Goal;
		Me.TrailAge = 0.0;
		return true;
	}

	// Straight there when it sees the place, else from cell to cell, each time to the furthest one in sight.
	void FField::Steer(int Index)
	{
		FAnimal& Me = A[Index];
		// Pushed into a wall, or put there: back to the nest, straight through it if need be.
		if (!Me.bReal && !Ground.OpenAt(Me.X, Me.Y)) { Me.X = Me.HomeX; Me.Y = Me.HomeY; }
		if (!Me.bGoal || Me.Pace <= 0.0) { Me.WayX = Me.WayY = 0.0; return; }
		double X = Me.GoalX, Y = Me.GoalY;
		if (!Ground.Sees(Me.X, Me.Y, X, Y))
		{
			const int Goal = Ground.CellAt(X, Y);
			const bool bOld = Me.TrailGoal < 0 || Me.TrailAt >= Me.TrailNum || (Me.TrailGoal != Goal && Me.TrailAge > 1.5) || Me.TrailAge > 6.0;
			if (bOld && Paths < MostPaths)
			{
				++Paths;
				if (!FindTrail(Index, Goal))
				{
					// Behind a shut wall. It does not ask again for that place; anything else it simply lets be.
					if (Me.Doing == EDoing::Graze && Me.Target >= 0) { Me.NoWay |= uint64_t(1) << Me.Target; }
					if (Me.Doing != EDoing::Flee) { Begin(Index, EDoing::Roam, -1); }
					Me.bGoal = false;
					Me.TrailGoal = -1;
					Me.WayX = Me.WayY = 0.0;
					return;
				}
			}
			if (Me.TrailAt < Me.TrailNum)
			{
				for (int i = Me.TrailNum - 1 < Me.TrailAt + 5 ? Me.TrailNum - 1 : Me.TrailAt + 5; i >= Me.TrailAt; --i)
				{
					X = (Me.Trail[i] % Ground.Wide + 0.5) * Cell;
					Y = (Me.Trail[i] / Ground.Wide + 0.5) * Cell;
					if (i == Me.TrailAt || Ground.Sees(Me.X, Me.Y, X, Y)) { Me.TrailAt = i; break; }
				}
				if (Gap(Me.X, Me.Y, X, Y) < 90.0) { ++Me.TrailAt; }
			}
		}
		const double Long = Gap(Me.X, Me.Y, X, Y);
		if (Long < 1.0) { Me.WayX = Me.WayY = 0.0; return; }
		Me.WayX = (X - Me.X) / Long;
		Me.WayY = (Y - Me.Y) / Long;
		// A body that found something in its way walks past it for a moment.
		if (Me.Aside != 0.0)
		{
			const double Old = Me.WayX;
			const double Side = Me.Aside > 0.0 ? 1.0 : -1.0;
			Me.WayX = Old * 0.3 - Me.WayY * 0.95 * Side;
			Me.WayY = Me.WayY * 0.3 + Old * 0.95 * Side;
		}
	}

	void FField::Walk(int Index)
	{
		FAnimal& Me = A[Index];
		if (Me.Pace <= 0.0 || (Me.WayX == 0.0 && Me.WayY == 0.0)) { return; }
		double Far = Row(Me.Sort).Speed * Me.Pace * Beat;
		if (Me.bGoal && Me.Aside == 0.0)
		{
			const double Left = Gap(Me.X, Me.Y, Me.GoalX, Me.GoalY);
			if (Left < Far) { Far = Left; }
		}
		// No nearer than it needs to be to strike.
		if ((Me.Doing == EDoing::Hunt || Me.Doing == EDoing::Defend || Me.Doing == EDoing::Harry) && Me.Target >= 0)
		{
			const double Room = Gap(Me.X, Me.Y, A[Me.Target].X, A[Me.Target].Y) - Row(Me.Sort).Reach * 0.6;
			if (Me.GoalX == A[Me.Target].X && Me.GoalY == A[Me.Target].Y && Room < Far) { Far = Room > 0.0 ? Room : 0.0; }
		}
		const double X = Me.X + Me.WayX * Far, Y = Me.Y + Me.WayY * Far;
		if (Ground.OpenAt(X, Y)) { Me.X = X; Me.Y = Y; }
		else if (Ground.OpenAt(X, Me.Y)) { Me.X = X; }
		else if (Ground.OpenAt(Me.X, Y)) { Me.Y = Y; }
	}

	// ---------------------------------------------------------------- Blows

	void FField::Strike(int Index)
	{
		FAnimal& Me = A[Index];
		const FRow& R = Row(Me.Sort);
		int Victim = -1;
		if (Me.Doing == EDoing::Hunt || Me.Doing == EDoing::Harry || Me.Doing == EDoing::Defend) { Victim = Me.Target; }
		else if (R.bDrifts && Me.BlowLeft <= 0.0)
		{
			for (int i = 0; i < Num && Victim < 0; ++i)
			{
				if (A[i].bUp && (R.Hunts & Bit(A[i].Sort)) != 0 && Gap(Me.X, Me.Y, A[i].X, A[i].Y) < R.Reach) { Victim = i; }
			}
		}
		if (Victim < 0 || !A[Victim].bUp || Me.BlowLeft > 0.0 || Gap(Me.X, Me.Y, A[Victim].X, A[Victim].Y) > R.Reach) { return; }
		Me.BlowLeft = R.Every * (0.85 + 0.3 * Me.Dice.Unit());
		Me.StillFor = 0.0;
		NoteMeeting(Index, Victim);
		if (Me.Dice.Unit() < HitChance)
		{
			Harm(Victim, Softer * R.Blow / Row(A[Victim].Sort).Health, Index);
			if (R.bDrifts && !A[Victim].bUp) { Me.Food = Kept(Me.Food - 0.6); }
		}
	}

	void FField::Harm(int Victim, double Share, int By)
	{
		if (Victim < 0 || Victim >= Num || !A[Victim].bUp || Share <= 0.0) { return; }
		A[Victim].Health -= Share;
		HitBy(Victim, By);
		if (A[Victim].Health <= 0.0001) { Fallen(Victim, By); }
	}

	void FField::HitBy(int Victim, int By)
	{
		if (Victim < 0 || Victim >= Num || !A[Victim].bUp) { return; }
		FAnimal& It = A[Victim];
		It.HurtBy = By;
		It.HurtAgo = 0.0;
		It.Safety = Kept(It.Safety + 0.15);
		if (By >= 0) { Tell(ENews::Struck, By, Victim); }
	}

	void FField::Fallen(int Victim, int By)
	{
		if (Victim < 0 || Victim >= Num || !A[Victim].bUp) { return; }
		FAnimal& It = A[Victim];
		It.Health = 0.0;
		It.bUp = false;
		It.BackIn = 20.0;
		++Falls;
		Tell(ENews::Fell, Victim, By);
		for (int i = 0; By >= 0 && i < Num; ++i)
		{
			if (A[i].bUp && A[i].Sort == A[By].Sort && Gap(A[i].X, A[i].Y, A[By].X, A[By].Y) < 1400.0) 
			{
				A[i].HuntRest = bRestless ? 3.0 : RestAfterKill;
				A[i].Food = Kept(A[i].Food - 0.45);
			}
		}
		int Place = 0;
		for (int i = 1; i < MostRemains; ++i) { if (Remains[i].Food < Remains[Place].Food) { Place = i; } }
		Remains[Place] = { It.X, It.Y, 1.0 + Row(It.Sort).Health / 50.0 };
	}

	void FField::Scare(double X, double Y, double Radius)
	{
		for (int i = 0; i < Num; ++i)
		{
			if (!A[i].bUp || A[i].Doing == EDoing::Hero || Gap(A[i].X, A[i].Y, X, Y) > Radius) { continue; }
			Begin(i, EDoing::Flee, -1);
			A[i].Safety = 1.0;
			FleeFrom(i, X, Y);
		}
	}

	// ---------------------------------------------------------------- One beat

	// Whoever fell is there again, at its nest and hungry.
	void FField::Raise(int Index)
	{
		FAnimal New;
		const FAnimal& Old = A[Index];
		New.Sort = Old.Sort;
		New.bUp = true;
		New.bNear = Old.bNear && bReplace;
		New.X = New.HomeX = New.LastX = Old.HomeX;
		New.Y = New.HomeY = New.LastY = Old.HomeY;
		New.Dice = Old.Dice;
		New.WorstStill = Old.WorstStill;
		New.Food = 0.6;
		A[Index] = New;
	}

	// A kind that has lost some gets a young one now and then, as long as one of it is left and the hero is not looking.
	// Without this the hunters of a floor that is kept would have nothing left after a quarter of an hour.
	void FField::GrowUp()
	{
		YoungIn -= Beat;
		if (YoungIn > 0.0 || bReplace) { return; }
		YoungIn = YoungEvery;
		for (int k = 0; k < Num; ++k)
		{
			const int i = (k + Births * 7) % Num;
			if (A[i].bUp || A[i].BackIn > 0.0 || KinLeft(A[i].Sort) == 0) { continue; }
			if (Hero.bThere && Gap(Hero.X, Hero.Y, A[i].HomeX, A[i].HomeY) < 3000.0) { continue; }
			Raise(i);
			++Births;
			Tell(ENews::Born, i, -1);
			return;
		}
	}

	int FField::KinLeft(ESort Sort) const
	{
		int Count = 0;
		for (int i = 0; i < Num; ++i) { if (A[i].bUp && A[i].Sort == Sort) { ++Count; } }
		return Count;
	}

	void FField::Step()
	{
		NumNews = 0;
		Thoughts = Paths = 0;
		Clock += Beat;
		GrowUp();
		for (int i = 0; i < NumSpots; ++i) { Spots[i].Left = Kept(Spots[i].Left + Beat / 150.0); }
		for (int i = 0; i < MostRemains; ++i) { if (Remains[i].Food > 0.0) { Remains[i].Food -= Beat / 240.0; } }

		for (int i = 0; i < Num; ++i)
		{
			FAnimal& Me = A[i];
			if (!Me.bUp)
			{
				Me.BackIn -= Beat;
				if (!bReplace || Me.BackIn > 0.0) { continue; }
				Raise(i);
			}
			const FRow& R = Row(Me.Sort);
			const bool bLively = (R.Awake & Bit(Watch)) != 0;
			Me.DoingFor += Beat;
			Me.HurtAgo += Beat;
			Me.TrailAge += Beat;
			Me.BlowLeft -= Beat;
			if (Me.HuntRest > 0.0) { Me.HuntRest -= Beat; }
			if (Me.Pause > 0.0) { Me.Pause -= Beat; }
			Me.Food = Kept(Me.Food + Beat / R.Hunger * (bLively ? 1.3 : 0.8));
			if (bRestless && Me.Food < 0.7) { Me.Food = 0.7; }
			if (Me.Doing == EDoing::Sleep) { Me.Rest = Kept(Me.Rest - Beat / SleepSeconds); Me.Health = Kept(Me.Health + Beat / 160.0); }
			else { Me.Rest = bRestless ? 0.0 : Kept(Me.Rest + Beat / Weary); Me.Health = Kept(Me.Health + Beat / 600.0); }
			const bool bAtHome = Gap(Me.X, Me.Y, Me.HomeX, Me.HomeY) < 500.0;
			Me.Safety = Kept(bAtHome ? Me.Safety - Beat / 8.0 : Me.Safety + Beat / Uneasy);
			if (Me.Doing == EDoing::Eat && Me.Target >= 0 && Gap(Me.X, Me.Y, Remains[Me.Target].X, Remains[Me.Target].Y) <= 180.0 && Remains[Me.Target].Food > 0.0)
			{
				Me.Food = Kept(Me.Food - Beat * MealPerSecond);
				Remains[Me.Target].Food -= Beat * MealPerSecond;
			}
			if (Me.Doing == EDoing::Graze && Me.Target >= 0 && Gap(Me.X, Me.Y, Spots[Me.Target].X, Spots[Me.Target].Y) <= 340.0 && Me.Food > R.SpotFeeds)
			{
				Me.Food = Kept(Me.Food - Beat * GrazePerSecond);
				Spots[Me.Target].Left = Kept(Spots[Me.Target].Left - Beat * GrazePerSecond * 0.25);
			}
			Me.CallLeft -= Beat;
			if (Me.CallLeft <= 0.0)
			{
				Me.CallLeft = 22.0 + 30.0 * Me.Dice.Unit();
				if (Me.Doing != EDoing::Sleep && Me.Doing != EDoing::Stalk && Me.Doing != EDoing::Hero) { Tell(ENews::Call, i, -1); }
			}
		}

		// Those near the hero think at every beat, the others at every fourth; never more than so many at once.
		for (int k = 0; k < Num; ++k)
		{
			const int i = (k + Ticks) % Num;
			if (!A[i].bUp || (!A[i].bNear && ((i + Ticks) & 3) != 0)) { continue; }
			if (Thoughts >= MostThinking) { break; }
			++Thoughts;
			Think(i);
		}
		if (Thoughts > MostThoughts) { MostThoughts = Thoughts; }

		for (int i = 0; i < Num; ++i)
		{
			FAnimal& Me = A[i];
			if (!Me.bUp || Me.Doing == EDoing::Hero) { Me.LastX = Me.X; Me.LastY = Me.Y; continue; }
			Steer(i);
			if (!Me.bReal) { Walk(i); Strike(i); }
			const double Moved = Gap(Me.X, Me.Y, Me.LastX, Me.LastY);
			Me.LastX = Me.X;
			Me.LastY = Me.Y;
			if (Me.Aside > 0.0) { Me.Aside = Me.Aside > Beat ? Me.Aside - Beat : 0.0; }
			else if (Me.Aside < 0.0) { Me.Aside = Me.Aside < -Beat ? Me.Aside + Beat : 0.0; }
			const bool bWants = Me.bGoal && Me.Pace > 0.0 && Gap(Me.X, Me.Y, Me.GoalX, Me.GoalY) > 60.0;
			Me.StuckFor = bWants && Moved < 12.0 * Me.Pace ? Me.StuckFor + Beat : 0.0;
			if (Me.StuckFor > 1.2)
			{
				Me.StuckFor = 0.0;
				Me.Aside = Me.Dice.Unit() < 0.5 ? 0.9 : -0.9;
				Me.TrailGoal = -1;
			}
			const bool bFights = (Me.Doing == EDoing::Hunt || Me.Doing == EDoing::Harry || Me.Doing == EDoing::Defend) && Me.Target >= 0 && Gap(Me.X, Me.Y, A[Me.Target].X, A[Me.Target].Y) < Row(Me.Sort).Reach;
			Me.StillFor = Moved < 4.0 && Me.Doing != EDoing::Sleep && !bFights ? Me.StillFor + Beat : 0.0;
			if (Me.StillFor > Me.WorstStill) { Me.WorstStill = Me.StillFor; }
		}
		++Ticks;
	}

	// ---------------------------------------------------------------- Kept with the floor

	FPacked FField::Pack(int Index) const
	{
		const FAnimal& Me = A[Index];
		FPacked Out;
		const int At = Ground.CellAt(Me.X, Me.Y);
		Out.CellX = static_cast<uint8_t>(At >= 0 ? At % Ground.Wide : 0);
		Out.CellY = static_cast<uint8_t>(At >= 0 ? At / Ground.Wide : 0);
		Out.Health = static_cast<uint8_t>(Kept(Me.Health) * 255.0 + 0.5);
		Out.Food = static_cast<uint8_t>(Me.Food * 255.0 + 0.5);
		Out.Rest = static_cast<uint8_t>(Me.Rest * 255.0 + 0.5);
		Out.Safety = static_cast<uint8_t>(Me.Safety * 255.0 + 0.5);
		Out.Doing = static_cast<uint8_t>(Me.Doing == EDoing::Sleep ? EDoing::Sleep : EDoing::Roam);     // what it was at with others is not kept
		Out.Flags = Me.bUp ? 1 : 0;
		return Out;
	}

	void FField::Unpack(int Index, const FPacked& From)
	{
		if (Index < 0 || Index >= Num) { return; }
		FAnimal& Me = A[Index];
		Me.bUp = (From.Flags & 1) != 0;
		if (Ground.IsOpen(From.CellX, From.CellY))
		{
			Me.X = Me.LastX = (From.CellX + 0.5) * Cell;
			Me.Y = Me.LastY = (From.CellY + 0.5) * Cell;
		}
		Me.Health = From.Health / 255.0;
		Me.Food = From.Food / 255.0;
		Me.Rest = From.Rest / 255.0;
		Me.Safety = From.Safety / 255.0;
		Me.Doing = From.Doing == static_cast<uint8_t>(EDoing::Sleep) ? EDoing::Sleep : EDoing::Roam;
		Me.Target = -1;
		Me.bGoal = false;
		Me.Pace = 0.0;
		if (Me.bUp && Me.Health <= 0.0) { Me.Health = 1.0 / 255.0; }
	}

	EPrize PrizeOf(const FHarm& Harm)
	{
		const float All = Harm.Hero + Harm.Foes;
		// The rounding of a float must not cost anybody his prize.
		return Harm.Foes <= 0.f || Harm.Hero >= All * static_cast<float>(HeroShare) - All * 0.0001f ? EPrize::Whole : EPrize::Half;
	}

	// ---------------------------------------------------------------- Who shares a floor

	int NumWebs() { return static_cast<int>(sizeof(Webs) / sizeof(Webs[0])); }
	const FWeb& Web(int Index) { return Webs[Index]; }

	bool WebFits(int Index, int Floor, FGloamBiomeMask Home)
	{
		const FRow& One = Row(Webs[Index].A);
		const FRow& Two = Row(Webs[Index].B);
		return Floor >= One.MinFloor && Floor >= Two.MinFloor && (One.Homes & Home) != 0 && (Two.Homes & Home) != 0;
	}

	EDraw LureOf(int Index)
	{
		const uint32_t Wanted = Row(Webs[Index].B).Draws;
		for (int i = 1; i < static_cast<int>(EDraw::Count); ++i) { if ((Wanted & (1u << i)) != 0 && (Row(Webs[Index].A).Shuns & (1u << i)) == 0) { return static_cast<EDraw>(i); } }
		return EDraw::Water;
	}

	EDraw TableOf(int Index)
	{
		const uint32_t Wanted = Row(Webs[Index].A).Draws;
		for (int i = 1; i < static_cast<int>(EDraw::Count); ++i) { if ((Wanted & (1u << i)) != 0) { return static_cast<EDraw>(i); } }
		return EDraw::Count;
	}

	int PickWeb(int Floor, FGloamBiomeMask Home, uint32_t Without, FDice& Dice)
	{
		int Fit[32];
		int Count = 0;
		for (int i = 0; i < NumWebs() && Count < 32; ++i) { if ((Without & (1u << i)) == 0 && WebFits(i, Floor, Home)) { Fit[Count++] = i; } }
		return Count > 0 ? Fit[Dice.Below(Count)] : -1;
	}

	// ---------------------------------------------------------------- Signs

	const char* SignText(ESort Sort, int Which)
	{
		static const char* const Texts[NumSorts][SignsEach] = {
			{ "Paw prints with a trail of kelp", "Bones, gnawed clean", "A tuft of green mane" },
			{ "A crab's empty shell", "Scratches in pairs along the wall", "A snuffed lantern lure" },
			{ "A furrow in the wet sand", "Fish bones without heads", "A shed skin, still crackling" },
			{ "Soot on the lamp glass", "Wing dust, warm to the touch", "Singed threads around a wick" },
			{ "Wide ink stains, dry at the rim", "Dark drops in a long curve", "A ray's tooth, black" },
			{ "A faint ring of salt", "Thin threads that still sting", "A little bell of dried skin" },
			{ "Deep hoof marks and rust", "Roots, torn up", "Rust scraped off on a post" },
			{ "Silver scales like small coins", "A mirror, licked clean", "Ripples with nobody in them" },
			{ "A pellet of moth wings", "A feather with stars in it", "Claw marks high on a beam" },
			{ "Thin three-toed prints", "A splinter of glass feather", "A row of fish heads" },
			{ "Small wet footprints", "A nest of stolen buttons", "Silt, swept into a heap" },
		};
		return Texts[static_cast<int>(Sort)][Which < 0 || Which >= SignsEach ? 0 : Which];
	}

	void RoomsFrom(const FGround& Ground, const int* RoomOf, int FromCell, int* Out)
	{
		const int Cells = Ground.Wide * Ground.High;
		// Breadth first by rooms: everything that costs nothing first, then what lies behind the next door.
		static thread_local int Now[MostWide * MostWide * 4], Later[MostWide * MostWide * 4];
		for (int i = 0; i < Cells; ++i) { Out[i] = -1; }
		if (FromCell < 0 || FromCell >= Cells || !Ground.Open[FromCell]) { return; }
		int NumNow = 0, NumLater = 0, Rooms = 0;
		Now[NumNow++] = FromCell;
		while (NumNow > 0)
		{
			for (int Read = 0; Read < NumNow; ++Read)
			{
				const int At = Now[Read];
				if (Out[At] >= 0) { continue; }
				Out[At] = Rooms;
				const int X = At % Ground.Wide, Y = At / Ground.Wide;
				const int Next[4] = { X > 0 ? At - 1 : -1, X + 1 < Ground.Wide ? At + 1 : -1, Y > 0 ? At - Ground.Wide : -1, Y + 1 < Ground.High ? At + Ground.Wide : -1 };
				for (const int To : Next)
				{
					if (To < 0 || !Ground.Open[To] || Out[To] >= 0) { continue; }
					const bool bEnters = RoomOf[To] >= 0 && RoomOf[To] != RoomOf[At];
					if (bEnters) { Later[NumLater++] = To; }
					else { Now[NumNow++] = To; }
				}
			}
			NumNow = 0;
			for (int i = 0; i < NumLater; ++i) { if (Out[Later[i]] < 0) { Now[NumNow++] = Later[i]; } }
			NumLater = 0;
			++Rooms;
		}
	}

	int LaySigns(const FGround& Ground, const int* RoomOf, const FNest* Nests, int NumNests, uint32_t Seed, FSign* Out)
	{
		FDice Dice;
		Dice.Seed(Seed);
		// The rarest first: it is always announced, whatever else there is room for.
		int Heads[NumSorts] = {};
		int Order[NumSorts];
		int Count = 0;
		for (int i = 0; i < NumNests; ++i) { Heads[static_cast<int>(Nests[i].Sort)] += Nests[i].Heads; }
		for (int i = 0; i < NumSorts; ++i) { if (Heads[i] > 0 && i != static_cast<int>(ESort::Siltling)) { Order[Count++] = i; } }
		for (int i = 1; i < Count; ++i)
		{
			for (int k = i; k > 0; --k)
			{
				const int One = Order[k - 1], Two = Order[k];
				const bool bRarer = Heads[Two] < Heads[One] || (Heads[Two] == Heads[One] && Rows[Two].MinFloor > Rows[One].MinFloor);
				if (!bRarer) { break; }
				Order[k - 1] = Two;
				Order[k] = One;
			}
		}
		static thread_local int Away[MostWide * MostWide];
		int Laid = 0;
		const int Cells = Ground.Wide * Ground.High;
		for (int s = 0; s < Count; ++s)
		{
			int Nest = -1;
			for (int i = 0; i < NumNests && Nest < 0; ++i) { if (static_cast<int>(Nests[i].Sort) == Order[s]) { Nest = i; } }
			RoomsFrom(Ground, RoomOf, Nests[Nest].CellY * Ground.Wide + Nests[Nest].CellX, Away);
			for (int Which = 0; Which < SignsEach && Laid < MostSigns; ++Which)
			{
				// One in each ring: three rooms off, two, one. When a floor is too small for that, the next nearer ring.
				int Found = -1, Rooms = SignsEach - Which;
				for (; Rooms >= 1 && Found < 0; --Rooms)
				{
					int Seen = 0;
					for (int c = 0; c < Cells; ++c)
					{
						if (Away[c] != Rooms || RoomOf[c] < 0) { continue; }
						bool bTaken = false;
						for (int k = 0; k < Laid; ++k) { bTaken |= Out[k].CellY * Ground.Wide + Out[k].CellX == c; }
						if (bTaken) { continue; }
						++Seen;
						if (Dice.Below(Seen) == 0) { Found = c; }
					}
					if (Found >= 0) { break; }
				}
				if (Found < 0) { continue; }
				Out[Laid++] = { static_cast<ESort>(Order[s]), Which, Found % Ground.Wide, Found / Ground.Wide, Rooms, Nest };
			}
		}
		return Laid;
	}
}
