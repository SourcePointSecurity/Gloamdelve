#include "Foes/GloamPowerRules.h"

#include <cmath>

namespace GloamPowerRules
{
	namespace
	{
		uint32_t Stir(uint32_t A, uint32_t B)
		{
			uint64_t X = (static_cast<uint64_t>(A) << 32 | B) + 0x9E3779B97F4A7C15ull;
			X = (X ^ (X >> 30)) * 0xBF58476D1CE4E5B9ull;
			X = (X ^ (X >> 27)) * 0x94D049BB133111EBull;
			return static_cast<uint32_t>(X ^ (X >> 31));
		}

		int Clamp(int Value, int Least, int Most) { return Value < Least ? Least : Value > Most ? Most : Value; }

		// In the order of EBody. The figures are those of Rules/GloamTables.cpp.
		constexpr FBody Bodies[] = {
			//  kind             power           health  hit   speed  radius cost  from
			{ "BrassUsher",    EPower::Office,  70.f, 14.f, 230.f, 40.f, 1.5f, 1 },
			{ "ChimeTender",   EPower::Office,  48.f,  5.f, 240.f, 36.f, 1.5f, 4 },
			{ "ShieldBailiff", EPower::Office, 120.f, 14.f, 220.f, 42.f, 2.2f, 7 },
			{ "TinWarden",     EPower::Office,  88.f, 14.f, 250.f, 40.f, 1.8f, 36 },
			{ "DrownedDiver",  EPower::Choir,   80.f, 16.f, 260.f, 40.f, 1.6f, 5 },
			{ "TideCantor",    EPower::Choir,   58.f,  9.f, 230.f, 36.f, 2.0f, 9 },
			{ "WickPriest",    EPower::Choir,   62.f, 12.f, 240.f, 36.f, 2.0f, 12 },
			{ "BombRunner",    EPower::Hands,   30.f, 24.f, 420.f, 34.f, 1.0f, 10 },
			{ "HookMan",       EPower::Hands,   78.f, 15.f, 270.f, 38.f, 1.6f, 6 },
			{ "LampThief",     EPower::Hands,   38.f, 10.f, 430.f, 32.f, 1.0f, 6 },
		};
		static_assert(sizeof(Bodies) / sizeof(Bodies[0]) == static_cast<size_t>(NumBodies), "a row for each body");

		constexpr FMuster::FPart None = { EBody::Count, 0 };
		// No Tin Warden: he does not fight before he has seen the hero, and then he whistles for everybody.
		// Five to seven heads each.
		constexpr FMuster Musters[] = {
#include "Foes/GloamMusters.inl"
		};

		// How many times the health of the second the first one brings. Found by the fights in Core/Powers: change a muster or a
		// body, then run `Run.ps1 -What tune`, which prints this list anew.
		struct FPair { int One, Two; float Times; };
		constexpr FPair Pairs[] = {
#include "Foes/GloamMusterPairs.inl"
		};

		float Health(int Floor)
		{
			const double N = Clamp(Floor, 1, 900) - 1.0;       // GloamRules stops there too
			return static_cast<float>(std::pow(1.085, N) * (1.0 + 0.06 * N));
		}

		float Harm(int Floor)
		{
			const double N = Clamp(Floor, 1, 900) - 1.0;
			return static_cast<float>(std::pow(1.055, N) * (1.0 + 0.04 * N));
		}
	}

	const char* WordOf(EPower Power)
	{
		switch (Power)
		{
		case EPower::Office: return "BrassOffice";
		case EPower::Choir:  return "LowChoir";
		case EPower::Hands:  return "FreeHands";
		default:             return "";
		}
	}

	FDice::FDice(uint32_t Seed, uint32_t Salt) : State(static_cast<uint64_t>(Stir(Seed, Salt)) << 32 | Stir(Salt ^ 0xA5A5A5A5u, Seed)) {}

	uint32_t FDice::Next()
	{
		State += 0x9E3779B97F4A7C15ull;
		uint64_t X = State;
		X = (X ^ (X >> 30)) * 0xBF58476D1CE4E5B9ull;
		X = (X ^ (X >> 27)) * 0x94D049BB133111EBull;
		return static_cast<uint32_t>((X ^ (X >> 31)) >> 16);
	}

	int FDice::Below(int Count) { return Count > 0 ? static_cast<int>(static_cast<uint64_t>(Next()) * static_cast<uint64_t>(Count) >> 32) : 0; }
	float FDice::Unit() { return static_cast<float>(Next() >> 8) / 16777216.f; }

	// ---------------------------------------------------------------- Standing

	EMood MoodOf(int Standing)
	{
		if (Standing <= -60) { return EMood::Hunted; }
		if (Standing <= -25) { return EMood::Disliked; }
		if (Standing >= 60) { return EMood::Trusted; }
		return Standing >= 25 ? EMood::Known : EMood::Stranger;
	}

	int FStanding::Change(EPower Whom, int By)
	{
		if (Whom >= EPower::Count) { return 0; }
		const int i = Index(Whom);
		const int Before = Points[i];
		const int Left = Clamp(Today[i] + By, -MostOnAFloor, MostOnAFloor) - Today[i];
		// Somebody who was over a limit already (an old save, a console) is not thrown back by it.
		const int Real = By > 0 ? (Left > 0 ? Left : 0) : (Left < 0 ? Left : 0);
		Points[i] = Clamp(Before + Real, -MostStanding, MostStanding);
		Today[i] += Points[i] - Before;
		return Points[i] - Before;
	}

	FStart StartOf(uint32_t HeroSeed)
	{
		static constexpr FStart Six[] = {
			{ EPower::Office, EPower::Choir }, { EPower::Choir, EPower::Office }, { EPower::Choir, EPower::Hands },
			{ EPower::Hands, EPower::Choir }, { EPower::Hands, EPower::Office }, { EPower::Office, EPower::Hands } };
		FDice Dice(HeroSeed, 0x57617273u);
		return Six[Dice.Below(6)];
	}

	// ---------------------------------------------------------------- Who fights

	const FBody& Body(EBody Which) { return Bodies[Which < EBody::Count ? static_cast<int>(Which) : 0]; }
	int NumMusters() { return static_cast<int>(sizeof(Musters) / sizeof(Musters[0])); }
	const FMuster& Muster(int Index) { return Musters[Clamp(Index, 0, NumMusters() - 1)]; }

	float GritOf(int Index, int Against)
	{
		for (const FPair& Pair : Pairs)
		{
			if (Pair.One == Index && Pair.Two == Against) { return std::sqrt(Pair.Times); }
			if (Pair.Two == Index && Pair.One == Against) { return 1.f / std::sqrt(Pair.Times); }
		}
		return 1.f;
	}

	int HeadsOf(const FMuster& Row)
	{
		int Sum = 0;
		for (const FMuster::FPart& Part : Row.Parts) { Sum += Part.Count; }
		return Sum;
	}

	bool Fits(const FMuster& Row, int Floor) { return Floor >= Row.FromFloor && (Row.UntilFloor == 0 || Floor <= Row.UntilFloor); }

	FWar WarOf(uint32_t FloorSeed, const FStart& Start, int Floor)
	{
		FWar War;
		if (Floor < WarFrom) { return War; }
		FDice Dice(FloorSeed, 0x57617221u);
		if (Dice.Unit() < MainWarShare)
		{
			War.Side[0] = Start.A;
			War.Side[1] = Start.B;
			War.Grit[0] = AheadGrit;
		}
		else
		{
			War.Side[0] = Dice.Below(2) == 0 ? Start.A : Start.B;
			War.Side[1] = Start.Third();
		}
		if (Dice.Below(2) == 0)                         // who stands in which room says nothing about who is stronger
		{
			const EPower One = War.Side[0];
			const float Grit = War.Grit[0];
			War.Side[0] = War.Side[1];
			War.Grit[0] = War.Grit[1];
			War.Side[1] = One;
			War.Grit[1] = Grit;
		}
		for (int s = 0; s < 2; ++s)
		{
			int Many = 0;
			for (int i = 0; i < NumMusters(); ++i) { Many += Musters[i].Power == War.Side[s] && Fits(Musters[i], Floor) ? 1 : 0; }
			int Take = Dice.Below(Many);
			for (int i = 0; i < NumMusters() && War.Which[s] < 0; ++i)
			{
				if (Musters[i].Power == War.Side[s] && Fits(Musters[i], Floor) && Take-- == 0) { War.Which[s] = i; }
			}
		}
		for (int s = 0; s < 2; ++s) { War.Grit[s] *= GritOf(War.Which[s], War.Which[1 - s]); }
		return War;
	}

	float HarmShare(int Floor, float Seconds)
	{
		const float Even = Health(Floor) / Harm(Floor);
		const float Late = Seconds > WearyAfter ? Seconds - WearyAfter : 0.f;
		const float Weary = 1.f + Late * 0.2f + Late * Late * 0.03f;
		return Bite * Even * Weary;
	}

	int PickAim(float X, float Y, const FSpot* Enemies, int Count, int Now)
	{
		int Best = -1;
		float BestFar = 0.f;
		for (int i = 0; i < Count; ++i)
		{
			if (!Enemies[i].bUp) { continue; }
			const float DX = Enemies[i].X - X;
			const float DY = Enemies[i].Y - Y;
			const int Others = Enemies[i].On - (i == Now ? 1 : 0);
			// The one it is at already is a little nearer than it is, or it would run to and fro between two.
			const float Far = std::sqrt(DX * DX + DY * DY) + CrowdCosts * static_cast<float>(Others > 0 ? Others : 0) - (i == Now ? 140.f : 0.f);
			if (Best < 0 || Far < BestFar)
			{
				Best = i;
				BestFar = Far;
			}
		}
		return Best;
	}

	EVerdict Judge(float HarmFirst, float HarmSecond)
	{
		const bool bFirst = HarmFirst >= CountsAsHelp;
		const bool bSecond = HarmSecond >= CountsAsHelp;
		if (bFirst && bSecond) { return EVerdict::StruckBoth; }
		if (!bFirst && !bSecond) { return EVerdict::Watched; }
		// More than an accident on the side he helped: nobody thanks him, nobody blames him more than the other.
		if ((bFirst ? HarmSecond : HarmFirst) > Forgiven) { return EVerdict::StruckBoth; }
		return bFirst ? EVerdict::HelpedSecond : EVerdict::HelpedFirst;
	}

	// ---------------------------------------------------------------- Hunters and helpers

	int StepOf(int Floor) { return Floor < 1 ? 1 : (Floor - 1) % FloorsOfDescent + 1; }
	int DescentOf(int Floor) { return Floor < 1 ? 1 : (Floor - 1) / FloorsOfDescent + 1; }

	int HunterStep(uint32_t HeroSeed, int Descent)
	{
		FDice Dice(HeroSeed, 0x48756E74u + static_cast<uint32_t>(Descent) * 977u);
		return 2 + Dice.Below(3);
	}

	int HuntFloor(uint32_t HeroSeed, int ToldOn)
	{
		const int Next = StepOf(ToldOn) + 1;
		return ToldOn >= 1 && Next < FloorsOfDescent && Next >= HunterStep(HeroSeed, DescentOf(ToldOn)) ? ToldOn + 1 : 0;
	}

	namespace
	{
		// One of a list, but only of those who are met this far down; the first of the list may always come.
		EBody OneOf(const EBody* List, int Count, int Floor, FDice& Dice)
		{
			EBody May[NumBodies];
			int Many = 0;
			for (int i = 0; i < Count; ++i) { if (i == 0 || Body(List[i]).FromFloor <= Floor) { May[Many++] = List[i]; } }
			return May[Dice.Below(Many)];
		}
	}

	FHunters HuntersOf(EPower Power, int Floor, uint32_t Seed)
	{
		static constexpr EBody OfficeFirst[] = { EBody::Usher, EBody::Bailiff, EBody::Warden };
		static constexpr EBody OfficeWith[] = { EBody::Usher, EBody::Tender };
		static constexpr EBody ChoirFirst[] = { EBody::Diver, EBody::Cantor, EBody::Priest };
		static constexpr EBody ChoirWith[] = { EBody::Diver };
		static constexpr EBody HandsFirst[] = { EBody::HookMan, EBody::LampThief };
		static constexpr EBody HandsWith[] = { EBody::LampThief, EBody::HookMan, EBody::Runner };
		FDice Dice(Seed, 0x48753031u);
		switch (Power)
		{
		case EPower::Office: return { OneOf(OfficeFirst, 3, Floor, Dice), OneOf(OfficeWith, 2, Floor, Dice) };
		case EPower::Choir:  return { OneOf(ChoirFirst, 3, Floor, Dice), OneOf(ChoirWith, 1, Floor, Dice) };
		default:             return { OneOf(HandsFirst, 2, Floor, Dice), OneOf(HandsWith, 3, Floor, Dice) };
		}
	}

	FPatrol PatrolOf(EPower Power, int Floor, uint32_t Seed)
	{
		static constexpr EBody Office[] = { EBody::Usher, EBody::Bailiff };
		static constexpr EBody Hands[] = { EBody::HookMan, EBody::LampThief };
		FDice Dice(Seed, 0x48656C70u);
		switch (Power)
		{
		// No Bomb Runner and no singer: the one would blow up beside the hero, the other would raise whom he has just felled.
		case EPower::Office: return { { OneOf(Office, 2, Floor, Dice), EBody::Usher, OneOf(Office, 2, Floor, Dice) } };
		case EPower::Choir:  return { { EBody::Diver, EBody::Diver, EBody::Diver } };
		default:             return { { EBody::HookMan, OneOf(Hands, 2, Floor, Dice), EBody::LampThief } };
		}
	}

	FAnswers AnswersTo(EWay Way, uint32_t Seed)
	{
		// Four for each way: they make it harder to go on as always, and each leaves another way open.
		static constexpr EAnswer Rows[][4] = {
			{ EAnswer::Mirrored, EAnswer::Shrouded, EAnswer::Overwound, EAnswer::Magnetic },         // Thrown: it comes back, or he does not see whom to throw at
			{ EAnswer::Volatile, EAnswer::Tidebound, EAnswer::Snaring, EAnswer::Resounding },        // Close: it is no good place to stand
			{ EAnswer::Shrouded, EAnswer::Overwound, EAnswer::Twinned, EAnswer::Homebound },         // Around: they do not stay together
			{ EAnswer::Siphoning, EAnswer::Overwound, EAnswer::Homebound, EAnswer::Shrouded },       // Lasting: gone before it has worked
			{ EAnswer::Plated, EAnswer::Resounding, EAnswer::Magnetic, EAnswer::Volatile },          // Holding: it will not be held
		};
		static_assert(sizeof(Rows) / sizeof(Rows[0]) == static_cast<size_t>(EWay::Count), "a row for each way");
		FDice Dice(Seed, 0x416E7377u);
		const EAnswer* Row = Rows[Way < EWay::Count ? static_cast<int>(Way) : 0];
		const int First = Dice.Below(4);
		const int Second = (First + 1 + Dice.Below(3)) % 4;
		return { Row[First], Row[Second] };
	}

	// ---------------------------------------------------------------- Roads

	EHolder HolderOf(uint32_t HeroSeed, int Descent, int Road, const FStart& Start)
	{
		if (Descent < DescentOf(WarFrom)) { return EHolder::Nobody; }
		FDice Dice(HeroSeed, 0x526F6164u + static_cast<uint32_t>(Descent) * 131u + static_cast<uint32_t>(Road) * 7919u);
		if (Dice.Unit() >= HeldShare) { return EHolder::Nobody; }
		// Of ten held roads the side that is ahead has five, the other three, the third power two.
		const int Roll = Dice.Below(10);
		return static_cast<EHolder>(Index(Roll < 5 ? Start.A : Roll < 8 ? Start.B : Start.Third()));
	}
}
