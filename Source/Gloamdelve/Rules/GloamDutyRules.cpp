#include "Rules/GloamDutyRules.h"

#include <cstring>

namespace GloamDutyRules
{
	using namespace GloamPowerRules;

	namespace
	{
		constexpr const char* DeedWords[] = { "Thin", "Stand", "Marked", "Open", "Search", "Smash", "Silence", "Carry" };
		constexpr const char* TwistWords[] = { "Whole", "NoFire", "NoBrine", "NoVolt", "NoTonic", "TellNobody", "Soon", "Near", "Far", "Alone", "Upright", "Steady" };
		static_assert(sizeof(DeedWords) / sizeof(DeedWords[0]) == NumDeeds, "A word for each deed");
		static_assert(sizeof(TwistWords) / sizeof(TwistWords[0]) == NumTwists, "A word for each twist");

		constexpr float ShareAsked = 0.55f;             // of what he meets, if he goes everywhere: half the rooms will do
		constexpr int UsualFloors = 4;
		constexpr int SoonFloors = 2;

		int Clamp(int Value, int Least, int Most) { return Value < Least ? Least : Value > Most ? Most : Value; }
	}

	const char* WordOf(EDeed Deed) { return Deed < EDeed::Count ? DeedWords[static_cast<int>(Deed)] : ""; }
	const char* WordOf(ETwist Twist) { return Twist < ETwist::Count ? TwistWords[static_cast<int>(Twist)] : ""; }

	EDeed DeedOf(const char* Word)
	{
		for (int i = 0; i < NumDeeds; ++i) { if (Word && std::strcmp(Word, DeedWords[i]) == 0) { return static_cast<EDeed>(i); } }
		return EDeed::Count;
	}

	ETwist TwistOf(const char* Word)
	{
		for (int i = 0; i < NumTwists; ++i) { if (Word && std::strcmp(Word, TwistWords[i]) == 0) { return static_cast<ETwist>(i); } }
		return ETwist::Count;
	}

	bool IsPromise(ETwist Twist)
	{
		switch (Twist)
		{
		case ETwist::Soon:
		case ETwist::Near:
		case ETwist::Far:
		case ETwist::Alone:
		case ETwist::Steady:
		case ETwist::Count:  return false;
		default:             return true;
		}
	}

	bool IsFelling(EDeed Deed) { return Deed == EDeed::Thin || Deed == EDeed::Stand || Deed == EDeed::Marked; }

	bool Fits(EDeed Deed, ETwist Twist)
	{
		if (Deed >= EDeed::Count || Twist >= ETwist::Count) { return false; }
		// A boss cannot come sooner, and neither can a floor.
		if (Twist == ETwist::Soon) { return Deed != EDeed::Silence && Deed != EDeed::Carry; }
		if (Twist == ETwist::Near || Twist == ETwist::Far) { return IsFelling(Deed); }
		// Who is steady or alone at the moment a floor begins says nothing about how he came there.
		if (Twist == ETwist::Steady) { return Deed != EDeed::Carry; }
		return true;
	}

	float MetOnAFloor(EBody Who)
	{
		// Share of all foes by the weights of GloamTables, with 34 foes on a floor. The test of the engine side compares nothing here:
		// these only decide how much is asked, and it is asked with room to spare.
		switch (Who)
		{
		case EBody::Usher:     return 2.6f;
		case EBody::Tender:    return 1.2f;
		case EBody::Bailiff:   return 1.2f;
		case EBody::Warden:    return 0.5f;
		case EBody::Diver:     return 1.7f;
		case EBody::Cantor:    return 0.7f;
		case EBody::Priest:    return 0.5f;
		case EBody::Runner:    return 0.9f;
		case EBody::HookMan:   return 1.2f;
		case EBody::LampThief: return 1.2f;
		default:               return 0.f;
		}
	}

	float MetOnAFloor(EDeed Deed, EPower Against)
	{
		switch (Deed)
		{
		case EDeed::Stand:
		{
			float Sum = 0.f;
			for (int i = 0; i < NumBodies; ++i) { if (Body(static_cast<EBody>(i)).Power == Against) { Sum += MetOnAFloor(static_cast<EBody>(i)); } }
			return Sum;
		}
		case EDeed::Marked: return 0.9f;
		case EDeed::Open:   return 1.6f;
		case EDeed::Search: return 0.8f;
		case EDeed::Smash:  return 18.f;
		default:            return 1.f;
		}
	}

	EPower GiverOf(uint32_t HeroSeed, int Descent, const int (&Points)[NumPowers])
	{
		FDice Dice(HeroSeed + static_cast<uint32_t>(Descent) * 7919u, 0x41736B73u);
		int Sum = 0;
		int Weights[NumPowers] = {};
		for (int i = 0; i < NumPowers; ++i)
		{
			Weights[i] = Points[i] >= NeedsStanding ? Points[i] + 10 : 0;       // whoever trusts him more asks more often
			Sum += Weights[i];
		}
		const int Roll = Dice.Below(Sum);
		int Seen = 0;
		for (int i = 0; i < NumPowers && Sum > 0; ++i)
		{
			Seen += Weights[i];
			if (Roll < Seen) { return static_cast<EPower>(i); }
		}
		return EPower::Count;
	}

	void Deal(uint32_t HeroSeed, int Floor, EPower Giver, uint32_t Banned, uint32_t Has, FDuty (&Out)[NumOffers])
	{
		FDice Dice(HeroSeed + static_cast<uint32_t>(DescentOf(Floor)) * 104729u, 0x44757479u);
		uint32_t Deeds = 0;
		uint32_t Twists = Banned;
		uint32_t Pieces = Has;
		for (FDuty& One : Out)
		{
			One = FDuty();
			One.Giver = Giver;
			// One of the two others: 1 or 2 steps further round.
			One.Against = static_cast<EPower>((Index(Giver) + 1 + Dice.Below(NumPowers - 1)) % NumPowers);
			do { One.Deed = static_cast<EDeed>(Dice.Below(NumDeeds)); } while ((Deeds >> static_cast<int>(One.Deed)) & 1u);
			Deeds |= 1u << static_cast<int>(One.Deed);

			// Never the same twist twice in one hand, so three offers are three ways to play. When all that fit are banned, the last way out is Upright.
			int May[NumTwists];
			int Num = 0;
			for (int i = 0; i < NumTwists; ++i) { if (((Twists >> i) & 1u) == 0 && Fits(One.Deed, static_cast<ETwist>(i))) { May[Num++] = i; } }
			One.Twist = Num > 0 ? static_cast<ETwist>(May[Dice.Below(Num)]) : ETwist::Upright;
			Twists |= 1u << static_cast<int>(One.Twist);

			const int Left = FloorsOfDescent - StepOf(Floor);                    // floors that come after this one before the next descent
			int Floors = One.Twist == ETwist::Soon ? SoonFloors : UsualFloors;
			if (One.Deed == EDeed::Silence) { Floors = Left + 1; }               // the boss of this descent
			if (One.Deed == EDeed::Carry) { Floors = 3 + Dice.Below(2); }
			One.Until = Floor + Floors - 1;

			if (One.Deed == EDeed::Thin)
			{
				// Whoever is met at all here, the frequent ones more often.
				float Sum = 0.f;
				for (int i = 0; i < NumBodies; ++i) { const EBody Who = static_cast<EBody>(i); if (Body(Who).Power == One.Against && Body(Who).FromFloor <= Floor && MetOnAFloor(Who) >= 1.f) { Sum += MetOnAFloor(Who); } }
				if (Sum > 0.f)
				{
					float Roll = Dice.Unit() * Sum;
					for (int i = 0; i < NumBodies; ++i)
					{
						const EBody Who = static_cast<EBody>(i);
						if (Body(Who).Power != One.Against || Body(Who).FromFloor > Floor || MetOnAFloor(Who) < 1.f) { continue; }
						One.Target = Who;
						Roll -= MetOnAFloor(Who);
						if (Roll <= 0.f) { break; }
					}
				}
				else { One.Deed = EDeed::Stand; }
			}
			const float Met = One.Deed == EDeed::Thin ? MetOnAFloor(One.Target) : MetOnAFloor(One.Deed, One.Against);
			// Whoever has to be near, far, steady or alone gets fewer to do.
			const float Manner = One.Twist == ETwist::Near || One.Twist == ETwist::Far || One.Twist == ETwist::Steady ? 0.7f : 1.f;
			const int Asked = static_cast<int>(Met * static_cast<float>(Floors) * ShareAsked * Manner + 0.5f);
			One.Need = One.Deed == EDeed::Silence ? 1 : One.Deed == EDeed::Carry ? 1 : Clamp(Asked, 1, One.Deed == EDeed::Smash ? 50 : 12);
			// About what one floor brings in, a little more for whoever hurries.
			One.Filings = (15 + 3 * Clamp(Floor, 1, 900)) * (One.Twist == ETwist::Soon ? 5 : 4) / 4;
			One.bLie = Dice.Below(LieOneIn) == 0;

			int Free[PiecesEach];
			int NumFree = 0;
			for (int i = 0; i < PiecesEach; ++i) { if (((Pieces >> PieceOf(Giver, i)) & 1u) == 0) { Free[NumFree++] = PieceOf(Giver, i); } }
			One.Piece = NumFree > 0 ? Free[Dice.Below(NumFree)] : PieceOf(Giver, Dice.Below(PiecesEach));
			Pieces |= 1u << One.Piece;
		}
	}
}
