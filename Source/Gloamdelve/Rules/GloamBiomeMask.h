// One bit per sea, plus a separate slot for fishing offshore. Shared with
// the plant and animal simulations that compile outside the engine.
#pragma once

#include <cstdint>

struct FGloamBiomeMask
{
	using Word = std::uint64_t;
	Word Low;
	Word High;

	// Old tables specify the first eleven habitats as integer literals.
	// Never convert the other way. Truncation loses the easternmost ports.
	constexpr FGloamBiomeMask(Word First = 0, Word Second = 0) : Low(First), High(Second) {}
	static constexpr FGloamBiomeMask Full() { return {~Word(0), ~Word(0)}; }

	template<typename T> static constexpr FGloamBiomeMask Bit(T Index)
	{
		const auto I = static_cast<unsigned>(Index);
		if (I >= 128) { return {}; }
		const Word One = Word(1) << (I % 64);
		return I < 64 ? FGloamBiomeMask(One) : FGloamBiomeMask(0, One);
	}

	static constexpr FGloamBiomeMask FirstN(unsigned N)
	{
		if (N >= 128) { return Full(); }
		if (N >= 64) { return {~Word(0), (Word(1) << (N - 64)) - 1}; }
		return {(Word(1) << N) - 1};
	}

	constexpr bool operator==(const FGloamBiomeMask& B) const { return Low == B.Low && High == B.High; }
	constexpr bool operator!=(const FGloamBiomeMask& B) const { return !(*this == B); }
	constexpr FGloamBiomeMask operator~() const { return {~Low, ~High}; }
	constexpr FGloamBiomeMask operator|(const FGloamBiomeMask& B) const { return {Low | B.Low, High | B.High}; }
	constexpr FGloamBiomeMask operator&(const FGloamBiomeMask& B) const { return {Low & B.Low, High & B.High}; }
	constexpr FGloamBiomeMask operator^(const FGloamBiomeMask& B) const { return {Low ^ B.Low, High ^ B.High}; }
	constexpr FGloamBiomeMask& operator|=(const FGloamBiomeMask& B) { Low |= B.Low; High |= B.High; return *this; }
};

static_assert(FGloamBiomeMask::Bit(63).Low == (1ull << 63) && FGloamBiomeMask::Bit(64).High == 1);
static_assert(FGloamBiomeMask::FirstN(64).High == 0 && FGloamBiomeMask::FirstN(72).High == 255);
static_assert(FGloamBiomeMask::Bit(-1) == 0 && FGloamBiomeMask::Bit(128) == 0);
