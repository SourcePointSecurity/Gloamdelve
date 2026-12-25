// Elements that react (section 3.2 of PLAN_V4.md): which blow answers which state, and how a shock finds its way.
// Everything here is arithmetic and needs no world; World\GloamGround does what the rows say.
// A TRIAL: it does nothing until the console variable Gloam.Trial.Reactions is 1, and it saves nothing.
#pragma once

#include "GloamTypes.h"
#include "Containers/ArrayView.h"
#include "Templates/Function.h"

enum class EGloamReaction : uint8
{
	Shock,          // volt on wet: leaps through everything wet
	Steam,          // ember on chilled: a cloud that hides the hero. No handler yet
	Explosion,      // volt on scorched. No handler yet
};

namespace GloamReactions
{
	// What a foe is when the blow lands, before that blow puts its own state on it. Bits, since it can be several at once.
	enum EState : uint8 { Dry = 0, Wet = 1 << 0, Chilled = 1 << 1, Scorched = 1 << 2 };

	// One rule. A new reaction is a row here and a case in UGloamWetGround::Run; until that case is there the row does nothing.
	struct FRow
	{
		EGloamReaction Reaction = EGloamReaction::Shock;
		EGloamElement Strikes = EGloamElement::Volt;
		uint8 Needs = Dry;
		bool bBlowOnly = false;             // ticks (hits without a status) do not set it off. For ember: burning is a tick as well
		float Share = 0.f;                  // of the blow that set it off
		float Least = 0.f;                  // the hero's reactions stay between these, in multiples of weapon damage
		float Most = 0.f;
		float Rest = 1.f;                   // seconds until the same side can set it off again

		// How it spreads. All zero for one that stays where it is.
		float Reach = 0.f;                  // nothing further than this from the start
		float BodyGap = 0.f;                // from one wet foe to the next, middle to middle
		float GroundGap = 0.f;              // from the edge of wet ground to a foe or to other wet ground
		float StepSeconds = 0.f;
		float BodyKeep = 1.f;               // strength left after a step into a foe
		float GroundKeep = 1.f;             // and after one through water, which carries it better
		float Weakest = 0.f;                // it never falls below this
		int32 MostJumps = 0;                // steps in all, through foes and ground together
		int32 MostIdle = 0;                 // of those, steps into ground that lead to nobody. They only show where the water is live
	};

	bool IsOn();                            // Gloam.Trial.Reactions
	TConstArrayView<FRow> Table();
	const FRow& RowOf(EGloamReaction Reaction);
	bool Answers(const FRow& Row, EGloamElement Strikes, uint8 States, bool bBlow);

	inline constexpr float WetSeconds = 6.f;        // after a blow of brine
	inline constexpr float WadeSeconds = 2.5f;      // after leaving water
	inline constexpr float StunSeconds = 4.f;       // a shock staggers the same foe at most this often

	// A foe's volt in the hero's water. The mark appears under the hero after the volt has run there.
	inline constexpr float LiveRadius = 200.f;
	inline constexpr float LiveWarning = 1.2f;      // out of it even while chilled, half a second after it appears. See the test
	inline constexpr float LiveShare = 0.6f;        // of the attack that made it
	inline constexpr float LiveRest = 3.f;

	// Something a shock can pass through. A cell of water is a square, a puddle a circle, a foe a point.
	struct FNode
	{
		FVector2D At = FVector2D::ZeroVector;
		float Half = 0.f;                   // half the side of the square
		float Round = 0.f;                  // radius of the circle
		bool bBody = false;
	};
	struct FStep
	{
		int32 Node = 0;
		int32 From = INDEX_NONE;            // the step before it, by its place in the list; none for the first
		int32 Step = 0;                     // how many steps from the start
		float Strength = 1.f;
	};

	double Gap(const FNode& A, const FNode& B);                         // between the two edges, 0 when they touch
	bool Links(const FNode& A, const FNode& B, const FRow& Row);        // near enough to pass from one to the other
	FVector2D Nearest(const FNode& Ground, const FVector2D& To);        // the point of it closest to another

	// The way of a shock: the start first, then in the order in which things are reached, each once. MayPass(From, To) may refuse
	// a leap, for a wall. Only the start comes back when no foe can be reached.
	TArray<FStep> Spread(TConstArrayView<FNode> Nodes, int32 Start, const FRow& Row, TFunctionRef<bool(int32, int32)> MayPass);
}
