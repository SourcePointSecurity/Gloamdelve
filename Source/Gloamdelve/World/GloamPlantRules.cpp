#include "World/GloamPlantRules.h"

#include <cmath>

namespace GloamPlantRules
{
	namespace PlantTable
	{
		// Bits of EGloamBiome.
		constexpr unsigned Halls = 1u << 0, Kelp = 1u << 1, Boiler = 1u << 2, Reef = 1u << 3, Star = 1u << 4, Ink = 1u << 5, Frost = 1u << 6, Town = 1u << 7, Maw = 1u << 8, Salt = 1u << 9, Root = 1u << 10;

		constexpr FRow Rows[NumPlants] = {
			//                                                                                                                                 reach radius wait lasts  rest  blow
			{ EPlant::Puffcap, "Puffcap", "Puffcap: its cloud puts to sleep whoever stands in it", 110, 170, 0.9, 1.2, 25, true, ESoil::Any, 1, Halls | Kelp | Boiler | Town | Maw | Root },
			{ EPlant::GrabKelp, "Grab-kelp", "Grab-kelp: it holds whoever walks past, foes longer than you", 100, 100, 0.72, 0.3, 9, false, ESoil::Any, 1, Halls | Kelp | Reef | Maw | Root },
			{ EPlant::LanternFruit, "Lantern fruit", "Lantern fruit: heals a little, once", 95, 95, 0.0, 0.0, -1, false, ESoil::Dry, 1, Halls | Boiler | Reef | Star | Ink | Frost | Town | Salt | Root },
			{ EPlant::BellReed, "Bell reed", "Bell reed: it rings when somebody comes, whoever it is", 230, 900, 0.0, 0.4, 6, true, ESoil::Any, 1, Halls | Kelp | Reef | Frost | Town | Maw | Salt | Root },
			{ EPlant::OilGourd, "Oil gourd", "Oil gourd: strike it, and the oil burns at the first spark", 0, 190, 0.0, 24, -1, true, ESoil::Dry, 3, Boiler | Ink | Star | Town | Salt },
			{ EPlant::GlassThistle, "Glass thistle", "Glass thistle: strike it, and it bursts into shards", 0, 150, 0.86, 0.2, -1, true, ESoil::Dry, 2, Reef | Star | Ink | Frost | Salt },
			{ EPlant::AirBladder, "Air bladder", "Air bladder: ten seconds of breath", 95, 95, 0.0, 0.0, 40, false, ESoil::Wet, 1, Kelp | Reef | Maw | Halls },
			{ EPlant::SleeperMoss, "Sleeper moss", "Sleeper moss: stand still in it, and nobody wakes", 0, 150, 0.0, 0.0, 0, false, ESoil::Dry, 2, Kelp | Star | Ink | Frost | Maw | Boiler | Root },
		};

		double Far(double Ax, double Ay, double Bx, double By) { return std::sqrt((Ax - Bx) * (Ax - Bx) + (Ay - By) * (Ay - By)); }
	}

	const FRow& Row(EPlant Plant) { return PlantTable::Rows[static_cast<int>(Plant) < NumPlants ? static_cast<int>(Plant) : 0]; }

	int KindsFor(int Floor, FGloamBiomeMask Home, const FWeather& Weather, EPlant* Out)
	{
		int Count = 0;
		for (const FRow& Each : PlantTable::Rows)
		{
			if ((Each.Homes & Home) == 0 || Floor < Each.MinFloor) { continue; }
			if (Each.Plant == EPlant::AirBladder && !Weather.bDive) { continue; }
			if (Each.Plant == EPlant::OilGourd && Weather.bFlooded) { continue; }
			if (Each.Plant == EPlant::Puffcap && Weather.bFrost) { continue; }
			Out[Count++] = Each.Plant;
		}
		return Count;
	}

	int Lay(const GloamWildRules::FGround& Ground, const int* RoomOf, int Floor, FGloamBiomeMask Home, const FWeather& Weather, unsigned Seed,
		const FPlace* Keep, int NumKeep, FPlace* Out)
	{
		using namespace GloamWildRules;
		FDice Dice;
		Dice.Seed(Seed);
		EPlant May[NumPlants];
		int NumMay = KindsFor(Floor, Home, Weather, May);
		if (NumMay == 0) { return 0; }

		// Two kinds, from the fifth floor on often three. A changed floor brings its own plant first.
		EPlant Kinds[3];
		int NumKinds = 0;
		const int Wanted = Floor >= 5 && Dice.Below(2) == 0 ? 3 : 2;
		auto Take = [&](int Index)
		{
			Kinds[NumKinds++] = May[Index];
			May[Index] = May[--NumMay];
		};
		auto TakeKind = [&](EPlant Kind) { for (int i = 0; i < NumMay && NumKinds < Wanted; ++i) { if (May[i] == Kind) { Take(i); return; } } };
		if (Weather.bDive) { TakeKind(EPlant::AirBladder); }
		if (Weather.bFlooded) { TakeKind(EPlant::GrabKelp); TakeKind(EPlant::BellReed); }
		if (Weather.bFrost) { TakeKind(EPlant::GlassThistle); }
		while (NumKinds < Wanted && NumMay > 0) { Take(Dice.Below(NumMay)); }

		int Total = FewestPlants + Dice.Below(5) + Floor / 6;
		if (Total > MostPlants) { Total = MostPlants; }
		int Count = 0;
		for (int Group = 0; Group < 60 && Count < Total; ++Group)
		{
			const EPlant Kind = Kinds[Group % NumKinds];
			const FRow& R = Row(Kind);
			// The first tries ask for the right soil, the last ones for any.
			int Spot = -1;
			for (int Try = 0; Try < 80 && Spot < 0; ++Try)
			{
				const int At = Dice.Below(Ground.Wide * Ground.High);
				if (!Ground.Open[At] || RoomOf[At] < 0) { continue; }
				if (Try < 60 && ((R.Soil == ESoil::Wet && !Ground.Wet[At]) || (R.Soil == ESoil::Dry && Ground.Wet[At]))) { continue; }
				Spot = At;
			}
			if (Spot < 0) { continue; }
			const double Mx = (Spot % Ground.Wide + 0.5) * GloamWildRules::Cell, My = (Spot / Ground.Wide + 0.5) * GloamWildRules::Cell;
			// One fruit is a find, four are a shop. Moss is a place, not a field.
			const int Heads = Kind == EPlant::LanternFruit || Kind == EPlant::SleeperMoss || Kind == EPlant::BellReed ? 1 : 2 + Dice.Below(3);
			for (int Head = 0; Head < Heads && Count < Total; ++Head)
			{
				const double X = Mx + (Dice.Unit() - 0.5) * (Heads > 1 ? 720.0 : 300.0), Y = My + (Dice.Unit() - 0.5) * (Heads > 1 ? 720.0 : 300.0);
				const int Here = Ground.CellAt(X, Y);
				bool bGood = Here >= 0 && Ground.Open[Here] != 0 && RoomOf[Here] == RoomOf[Spot];
				for (int i = 0; bGood && i < NumKeep; ++i) { bGood = PlantTable::Far(X, Y, Keep[i].X, Keep[i].Y) >= 700.0; }
				for (int i = 0; bGood && i < Count; ++i) { bGood = PlantTable::Far(X, Y, Out[i].X, Out[i].Y) >= (Out[i].Plant == Kind ? 190.0 : 420.0); }
				if (bGood) { Out[Count++] = { Kind, X, Y }; }
			}
		}
		return Count;
	}

	bool Touch(FPlant& Plant, EBy By)
	{
		const FRow& R = Row(Plant.Kind);
		if (Plant.Stage != EStage::Ready || Plant.Kind == EPlant::SleeperMoss) { return false; }
		if (By == EBy::Step ? R.Reach <= 0.0 : !R.bBlow) { return false; }
		Plant.Stage = EStage::Marked;
		Plant.Left = R.Wait;
		return true;
	}

	ENow Step(FPlant& Plant, double Seconds)
	{
		const FRow& R = Row(Plant.Kind);
		if (Plant.Stage == EStage::Ready || (Plant.Stage == EStage::Spent && R.Rest < 0.0)) { return ENow::Nothing; }
		Plant.Left -= Seconds;
		if (Plant.Left > 0.0) { return ENow::Nothing; }
		switch (Plant.Stage)
		{
		case EStage::Marked:
			Plant.Stage = EStage::Open;
			Plant.Left = R.Lasts;
			return ENow::Deed;
		case EStage::Open:
			Plant.Stage = EStage::Spent;
			Plant.Left = R.Rest > 0.0 ? R.Rest : 0.0;
			return ENow::Over;
		default:
			Plant.Stage = EStage::Ready;
			Plant.Left = 0.0;
			return ENow::Back;
		}
	}

	uint64_t Pack(const FPlant* Plants, int Num)
	{
		uint64_t Out = 0;
		for (int i = 0; i < Num && i < 32; ++i)
		{
			// Only what never comes back is worth keeping; the rest has had time to grow.
			if (Row(Plants[i].Kind).Rest < 0.0 && Plants[i].Stage != EStage::Ready) { Out |= uint64_t(1) << (i * 2); }
		}
		return Out;
	}

	void Unpack(FPlant* Plants, int Num, uint64_t Kept)
	{
		for (int i = 0; i < Num && i < 32; ++i)
		{
			Plants[i].Stage = (Kept >> (i * 2) & 1u) != 0 ? EStage::Spent : EStage::Ready;
			Plants[i].Left = 0.0;
		}
	}
}
