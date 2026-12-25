// One place where the game says what has just happened, so that errands, the field book, goals, contracts and companions
// can listen without the world knowing them. Telling costs next to nothing when nobody listens.
#pragma once

#include "GloamTypes.h"

enum class EGloamDeed : uint8
{
	FoeFell,            // Foe, At, bLeader, bElite; Skill: what the hero did last
	BossFell,           // Foe, Amount: share of health left; Count: blows taken since it woke
	Reaction,           // Id: name of the reaction; Count: foes it reached
	SecretFound, ChestOpened, ShrineUsed, ThingSmashed, BeastFelled,
	PlaceUsed,          // a room piece: Id is its mesh or name; Count: foes it struck
	FinishingMove, LateDodge, Dodge,
	HarmTaken,          // Amount: share of full health
	TonicDrunk,
	FloorEntered, FloorDone,            // Count: floor
	StretchDone,        // Road, Count: stretch
	HarbourEntered,     // Count: loose things and items left lying below
	SkillUsed,          // Skill, Count: foes struck; Id: path id or None
	ErrandEnded,        // Id
	ItemImproved,       // Count: the step reached
	PartFound,          // Part, Count
	FriendDown, FriendUp,               // the companion
	AnimalPetted,       // Id: which harbour animal
	HeroFell,
	Count
};

struct FGloamDeed
{
	EGloamDeed What = EGloamDeed::Count;
	int32 Count = 1;
	float Amount = 0.f;
	FVector At = FVector::ZeroVector;
	EGloamFoeKind Foe = EGloamFoeKind::Count;
	EGloamSpell Skill = EGloamSpell::None;
	EGloamPart Part = EGloamPart::None;
	EGloamRoad Road = EGloamRoad::None;
	FName Id;
	bool bLeader = false;
	bool bElite = false;
};

namespace GloamDeeds
{
	// Game thread only. The world tells editor worlds and tests apart: listeners compare it with their own.
	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnDeed, const UWorld* /*World*/, const FGloamDeed&);
	FOnDeed& OnDeed();
	void Tell(const UObject* WorldContext, const FGloamDeed& Deed);
	void Tell(const UObject* WorldContext, EGloamDeed What, int32 Count = 1);
}
