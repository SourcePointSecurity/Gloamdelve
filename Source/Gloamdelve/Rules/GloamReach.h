// The Reach. Only append new rows. Replicated and saved indices keep their original values.
#pragma once
#include "GloamTypes.h"

namespace GloamReach
{
	constexpr int32 Width = GloamConst::ClassSpellCount;
	constexpr int32 Start = static_cast<int32>(EGloamHeroClass::Sunweaver);
	constexpr int32 First = static_cast<int32>(EGloamSpell::Sunbeam);
	constexpr int32 FirstPower = static_cast<int32>(EGloamPower::RelicSunbeam);
	constexpr int32 FirstKey = static_cast<int32>(EGloamKeystone::SunweaverSunfire);
	constexpr int32 Total = 50;
	static_assert(Width == 8 && Start + Total == static_cast<int32>(EGloamHeroClass::Count));
	static_assert(static_cast<int32>(EGloamSpell::LivingReef) == First + Total * Width - 1);
	static_assert(static_cast<int32>(EGloamPower::RelicLivingReef) == FirstPower + Total * Width - 1);
	static_assert(static_cast<int32>(EGloamKeystone::CoralwrightLagoon) == FirstKey + Total * 3 - 1);

	constexpr int32 Index(EGloamHeroClass Hero) { return static_cast<int32>(Hero) - Start; }
	constexpr int32 Index(EGloamSpell Which) { return static_cast<int32>(Which) - First; }
	constexpr int32 Index(EGloamKeystone Key) { return static_cast<int32>(Key) - FirstKey; }
	constexpr bool Is(EGloamHeroClass Hero) { return Index(Hero) >= 0 && Index(Hero) < Total; }
	constexpr bool Is(EGloamSpell Spell) { return Index(Spell) >= 0 && Index(Spell) < Width * Total; }
	constexpr bool Is(EGloamKeystone Key) { return Index(Key) >= 0 && Index(Key) < 3 * Total; }
	constexpr int32 Seat(EGloamSpell Spell) { return Index(Spell) % Width; }
	constexpr EGloamHeroClass Parent(EGloamHeroClass Hero) { return Is(Hero) ? static_cast<EGloamHeroClass>(Index(Hero) % 5) : Hero; }
	constexpr EGloamKeystone KeyFor(EGloamHeroClass Hero, int32 Branch)
	{ return static_cast<EGloamKeystone>(FirstKey + 3 * Index(Hero) + Branch); }
	constexpr EGloamSetPower Oath(EGloamHeroClass Hero)
	{ return static_cast<EGloamSetPower>(static_cast<int32>(EGloamSetPower::SunweaverOath) + Index(Hero)); }
	constexpr EGloamPower Relic(EGloamSpell Spell)
	{ return Is(Spell) ? static_cast<EGloamPower>(FirstPower + Index(Spell)) : EGloamPower::None; }

	enum class EForm : uint8
	{
		Arrow, Blink, Bolts, Chain, Cone, Cross, Cyclone, Dash, Fan, Field,
		Hook, Hunt, Jump, Line, Lunge, Maelstrom, Mantle, Needle, Orbit, Parry,
		Piercer, Quake, Rain, Ray, Retreat, Ring, Shell, Slam, Snare, Spark,
		Star, Sweep, SweepRay, Trap, Turret, Twin, Veil, Volley, Vortex, Wake,
		Avalanche, Barrage, Blossom, Cairn, Cascade, Execution, Flood, Fork, Garden, Harvest,
		Haven, Hurricane, Jaw, Lattice, Meridian, Meteor, Mine, Nest, Orrery, Ricochet, Scissor, Stake, Tether
	};
	struct FCrew
	{
		EGloamHeroClass Hero;
		const TCHAR *Title, *Name, *Gauge, *Tagline, *Trait, *Body;
		EGloamElement Primary, Secondary;
		EGloamStat Power, Other;
		FLinearColor Tint;
		float Health, Growth, Pace;
		const TCHAR* Branches[3];
		const TCHAR* Motifs[4];
		const TCHAR* Gear[30];
	};
	struct FTechnique
	{
		EGloamSpell Spell;
		EGloamHeroClass Hero;
		EForm Form;
		EGloamElement Element;
		FGloamSpellNumbers Base;
		const TCHAR *Name, *Blurb, *Five, *Ten;
		const TCHAR *Path[2], *Title[2], *Details[2];
		const TCHAR* PowerName;
	};
	TConstArrayView<FCrew> Crews();
	TConstArrayView<FTechnique> Techniques();
	const FTechnique& Technique(EGloamSpell Spell);
	const FCrew& Crew(EGloamHeroClass Hero);
	inline FName Goal(EGloamHeroClass Hero, const TCHAR* Suffix)
	{
		return FName(*(FString(TEXT("Reach")) + Crew(Hero).Name + Suffix));
	}
	void Promote(EGloamSpell Spell, int32 Rank, FGloamSpellNumbers& N);
}
