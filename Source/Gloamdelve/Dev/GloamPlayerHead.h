// How the player that plays by itself fights: it sees what stands on the screen, waits as long as a person needs to notice it, and
// says which buttons it holds. A person does not see every mark, does not aim exactly and holds on to a decision for a moment.
// Pure rules in centimeters and seconds of play; Dev/GloamPlayer fills in what it sees and moves the pad. Not in a shipped game.
#pragma once

#include "Dev/GloamPlayerRules.h"

#if !UE_BUILD_SHIPPING

namespace GloamPlayerHead
{
	struct FHabits
	{
		float Reacts;                                   // seconds from a mark on the floor to the first step
		float Sees;                                     // share of the marks that are noticed at all
		float DrinksAt;                                 // share of health
		float Holds;                                    // seconds one decision lasts
		float Strays;                                   // degrees the aim misses by at most
	};
	const FHabits& Of(GloamPlayerRules::ESkill Skill);

	enum class EUse : uint8 { None, Single, Crowd, Guard, Leap, Lasting };
	struct FFoe
	{
		uint32 Id = 0;
		FVector2D At = FVector2D::ZeroVector;
		float Radius = 40.f;
		float Health = 1.f;                             // share
		float Weight = 1.f;                             // 1 a small one, 4 an elite, 9 a boss
		bool bAwake = true;
		bool bClear = true;                             // no wall between
	};
	// A blow that has been announced: a circle around From, or a line as wide as Half on each side. Left: seconds until it lands.
	struct FMark { FVector2D From = FVector2D::ZeroVector; FVector2D To = FVector2D::ZeroVector; float Half = 100.f; bool bLine = false; float Left = 1.f; };
	struct FSkill { EUse Use = EUse::None; bool bReady = false; float Reach = 600.f; bool bHeld = false; };    // bHeld: it lasts while the button is down

	inline constexpr int32 Skills = GloamConst::SpellButtons;
	// A ranged hero can keep backing behind a corner immediately after
	// rounding it. After several misses, give this one foe a closer pass.
	inline constexpr float ChangeLineAfter = 3.5f;
	inline uint32 ChangeLineFor(uint32 Target, float Keeps, float NoHarm)
	{
		return Keeps > 200.f && NoHarm >= ChangeLineAfter ? Target : 0u;
	}

	struct FView
	{
		FVector2D Me = FVector2D::ZeroVector;
		float Health = 1.f;
		int32 Tonics = 0;
		bool bDodgeReady = false;
		float Pace = 520.f;                             // cm a second
		float Keeps = 600.f;                            // the distance of the class
		float BasicReach = 800.f;
		TArray<FFoe> Foes;
		TArray<FMark> Marks;
		FSkill Skill[Skills];
		TFunction<bool(const FVector2D&)> Free;         // may one stand there; empty: everywhere
		// The way round the walls to the one it fights, from the last frame. Zero: straight on.
		FVector2D Round = FVector2D::ZeroVector;
		uint32 ChangeLine = 0;                         // only for the foe that has been out of reach
	};
	struct FHands
	{
		FVector2D Move = FVector2D::ZeroVector;         // up to 1 long, on the floor
		FVector2D Aim = FVector2D::ZeroVector;
		uint32 Held = 0;                                // bit 0 the plain attack, 1 to 5 the skills, like FGloamIntent
		bool bDodge = false;
		bool bTonic = false;
		uint32 Target = 0;
		bool bFlees = false;
	};

	float Depth(const FMark& Mark, const FVector2D& At);    // how deep a body stands in it; below zero: outside

	class FHead
	{
	public:
		void Begin(GloamPlayerRules::ESkill InSkill, int32 Seed);
		void Calm();                                    // the fight is over
		FHands Think(const FView& View, float DeltaTime);
		int32 Marked = 0;                               // counted over the whole run: marks near enough, and those it saw
		int32 Noticed = 0;
	private:
		struct FKnown { FMark Mark; float NoticedIn = 0.f; bool bSeen = false; bool bHere = false; };
		bool Knows(const FMark& Mark) const;
		void Look(const FView& View, float DeltaTime);
		bool Flee(const FView& View, FHands& Out) const;
		int32 PickFoe(const FView& View) const;
		int32 PickSkill(const FView& View, const FFoe& Foe);

		GloamPlayerRules::ESkill Skill = GloamPlayerRules::ESkill::Fair;
		FRandomStream Dice;
		TArray<FKnown> Known;
		float Since[Skills] = {};
		float Decides = 0.f;
		float Side = 1.f;                               // which way it walks round
		float Drinks = -1.f;
		float Stray = 0.f;
		uint32 Target = 0;
		int32 Holding = INDEX_NONE;
		float HoldLeft = 0.f;
		float RestLeft = 0.f;                           // between two skills the button is let go
	};
}

#endif
