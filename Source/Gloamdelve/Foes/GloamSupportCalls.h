// Support attacks are recognized by both the owner and the committed move.
// The opening enemies, ocean actors and gatekeepers use different ID spaces.
#pragma once

#include "Foes/GloamBossMoods.h"
#include "Foes/GloamOuterFoes.h"

namespace GloamSupportCalls
{
	inline bool Rally(EGloamFoeKind Kind, int32 Move)
	{
		using K = EGloamFoeKind;
		namespace O = GloamOuterFoes;
		if (Kind == K::GiltDecoy) { return Move == O::Rally; }
		if (Kind == K::RimeAcolyte) { return Move == O::ColdPsalm; }
		if (Kind == K::ChoirMask) { return Move == O::CallToArms; }
		if (!O::IsSeaFoe(Kind)) { return false; }
		const int32 First = O::BaleenFlight + 2 * (GloamIndex(Kind) - GloamIndex(K::BonePilot));
		if (Move != First && Move != First + 1) { return false; }
		const O::FPattern* Form = O::Pattern(Move);
		return Form && O::RallyCooldown(*Form) > 0.f;
	}

	// Preserve Corvin's existing manual targets. For new supporters, even
	// manual use must interrupt an announced rally, never an unrelated attack.
	inline bool CanUnlink(EGloamFoeKind Kind, int32 Move, bool bWindup, bool bForce, bool bLinked)
	{
		using K = EGloamFoeKind;
		if (Kind == K::WickPriest || Kind == K::ChimeTender || Kind == K::TideCantor)
		{
			return bForce || bLinked || bWindup;
		}
		return bWindup && Rally(Kind, Move);
	}

	// The Choir orphan origin already affects these three entire routines.
	// Newer creatures mix hymns and ordinary attacks. Limit its bonus to
	// their actual songs, independent of whether they also restore allies.
	inline bool Sings(EGloamFoeKind Kind, int32 Move, bool bBoss)
	{
		using K = EGloamFoeKind;
		namespace O = GloamOuterFoes;
		namespace B = GloamBossMove;
		// These two voices can appear on more than one boss's attack deck.
		if (bBoss && (Move == B::Voices || Move == B::Lullaby)) { return true; }
		switch (Kind)
		{
		case K::TideCantor: case K::ChimeTender: case K::ChoirmasterEbb: return true;
		case K::RimeAcolyte: return Move == O::ColdPsalm;
		case K::ChoirMask: return Move == O::CallToArms || Move == O::ChorusFall;
		case K::HushMoth: return Move == O::SoftChime;
		case K::TrumpetSnail: return Move == O::ShellHymn;
		case K::OrbitWisp: return Move == O::StarHymn;
		case K::AnchorSeraph: return Move == O::AnchorHymn;
		case K::OssuarySaint: return Move == B::BoneChoir;
		case K::BronzeAbbot: return Move == B::HighChorus;
		case K::DustCantor: return Move == B::ChoirWings;
		case K::StarCradle: return Move == B::CradleSong;
		case K::WellSinger: return Move == B::Undertone || Move == B::Counterpoint;
		case K::SpiralSinger: return Move == B::EchoChamber || Move == B::WhisperWall;
		default: return false;
		}
	}

	inline float AfterCut(EGloamFoeKind Kind, int32 Move, float Remaining)
	{
		// A cut song must leave time for the player to act, even if the
		// normal cooldown was due to begin only on the missed impact.
		return Rally(Kind, Move) ? FMath::Max(4.f, Remaining) : Remaining;
	}
}
