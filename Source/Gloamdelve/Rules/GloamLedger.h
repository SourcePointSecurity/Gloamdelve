#pragma once

// One ledger of strength (19-J3): the only place where lasting damage and health of a hero are added up and held down.
// Every source has a line with a limit of its own, and the lines are cut so that they fill the ceiling exactly: whoever has everything
// still gains from the last source. A clamp over larger lines would make the crown, the last thing a hero earns, worth nothing.
//
// Knows nothing of Unreal, so that Core/Ledger can test it by itself. The numbers come from Paper/strength/strength.py and its test
// compares them. Gear, sentences on items, gifts for one road and skill do not belong here.

#include <bit>

namespace GloamLedger
{
	// The order is only that of the page. Nothing of this is saved.
	enum class ESource : unsigned char
	{
		Shared,         // harbour, errands, keepsakes, lamps: what all heroes of one player have (rounds four and nine)
		Build,          // marks, habits, camp and dish, forged gear, gear that remembers, a companion's ending (round six)
		Board,          // board, mantle, grains (ten)
		Mastery,        // weapon mastery, quirks, pearls (eleven)
		Knacks,         // (fourteen)
		Artefacts,      // (seventeen)
		Crown,          // (nineteen)
		Count
	};

	inline constexpr int Sources = static_cast<int>(ESource::Count);
	inline constexpr float MostDamage = 1.00f;
	inline constexpr float MostHealth = 0.35f;

	struct FLine
	{
		float Damage = 0.f;             // shares: 0.05 is five percent
		float Health = 0.f;
	};

	// The most that one source may give, in the order of ESource.
	inline constexpr FLine Limits[Sources] =
	{
		{ 0.12f, 0.12f },
		{ 0.21f, 0.00f },
		{ 0.16f, 0.00f },
		{ 0.21f, 0.09f },
		{ 0.05f, 0.00f },
		{ 0.15f, 0.00f },
		{ 0.10f, 0.10f },
	};

	// Below 0, not a number and endless are nothing: a damaged save never makes a hero strong, and no source is a punishment.
	// Read from the bits: Unreal compiles with fast sums, and there "Value != Value" and its like are thrown out by the compiler.
	constexpr float Held(float Value, float Most)
	{
		const unsigned Bits = std::bit_cast<unsigned>(Value);
		const bool bNumber = (Bits & 0x7f800000u) != 0x7f800000u;
		return !bNumber || (Bits >> 31) != 0 ? 0.f : (Value < Most ? Value : Most);
	}

	struct FLedger
	{
		// Several things of one source may be entered one after the other: they are added, never multiplied.
		constexpr void Enter(ESource Source, float Damage, float Health)
		{
			const int Index = static_cast<int>(Source);
			if (Index < 0 || Index >= Sources) { return; }
			Raw[Index].Damage += Held(Damage, 100.f);
			Raw[Index].Health += Held(Health, 100.f);
		}

		// What a source gives after its limit; the page shows this and, when it differs, Asked beside it.
		constexpr FLine Given(ESource Source) const
		{
			const int Index = static_cast<int>(Source);
			if (Index < 0 || Index >= Sources) { return FLine(); }
			return { Held(Raw[Index].Damage, Limits[Index].Damage), Held(Raw[Index].Health, Limits[Index].Health) };
		}

		constexpr FLine Asked(ESource Source) const
		{
			const int Index = static_cast<int>(Source);
			return Index < 0 || Index >= Sources ? FLine() : Raw[Index];
		}

		constexpr FLine Sum() const
		{
			FLine All;
			for (int Index = 0; Index < Sources; ++Index)
			{
				const FLine One = Given(static_cast<ESource>(Index));
				All.Damage += One.Damage;
				All.Health += One.Health;
			}
			return { Held(All.Damage, MostDamage), Held(All.Health, MostHealth) };
		}

	private:
		FLine Raw[Sources];
	};

	// Whoever raises a line has to lower another one: the build stops here otherwise.
	constexpr bool Fits()
	{
		float Damage = 0.f;
		float Health = 0.f;
		for (const FLine& Line : Limits)
		{
			Damage += Line.Damage;
			Health += Line.Health;
		}
		return Damage <= MostDamage + 0.0005f && Health <= MostHealth + 0.0005f;
	}
	static_assert(Fits(), "The lines of the ledger are larger than its ceiling");
}
