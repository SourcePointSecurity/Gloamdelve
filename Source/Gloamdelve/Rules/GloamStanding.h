// How the three powers think of a hero: the one place where this is read and changed (6-D1). Other parts of round six ask here:
//     Hero.Change([](FGloamHeroSave& Data) { return GloamStanding::Change(Data, EPower::Choir, 8) != 0; });
// or, with a line for the player, GloamStanding::Tell(this, EPower::Choir, 8).
// Standing gives no strength. It decides who strikes, who asks double, who comes along and who sends a hunter.
#pragma once

#include "GloamTypes.h"
#include "Foes/GloamPowerRules.h"
#include "Foes/GloamSides.h"

namespace GloamStanding
{
	using EPower = GloamPowerRules::EPower;
	using EMood = GloamPowerRules::EMood;

	// ---- On the save alone
	int32 Get(const FGloamHeroSave& Hero, EPower Whom);
	EMood Mood(const FGloamHeroSave& Hero, EPower Whom);
	int32 Change(FGloamHeroSave& Hero, EPower Whom, int32 By);         // at most 15 on one floor and -100..100 in all; returns what it really was
	int32 PriceShare(const FGloamHeroSave& Hero, EPower Whom);         // of their traders: 1 or 2
	GloamPowerRules::FStart Start(const FGloamHeroSave& Hero);         // which war there is in this hero's world, and who is ahead
	EPower Best(const FGloamHeroSave& Hero);                           // Count when he knows none of them
	EPower Worst(const FGloamHeroSave& Hero);                          // Count when nobody dislikes him
	void Settle(FGloamHeroSave& Hero);                                 // an origin of 6-A1 that a power dislikes, counted once
	void Repair(FGloamPowersSave& Powers);

	// One pursuer on a road (ROADMAP_2): true when nobody else has this descent. The same one may ask again.
	bool TakeRoad(FGloamHeroSave& Hero, FName Who, int32 Descent);

	// ---- How the hero fights, for whoever is sent after him
	GloamPowerRules::EWay WayOf(EGloamSpell Skill);
	void CountWay(FGloamHeroSave& Hero, EGloamSpell Skill, int32 Struck);
	GloamPowerRules::EWay MostUsed(const FGloamHeroSave& Hero);

	// ---- Names
	FName Id(EPower Whom);                                             // "BrassOffice"
	EPower FromId(FName Word);                                         // Count for a name nobody knows
	EGloamSide SideOf(EPower Whom);
	EPower Of(EGloamSide Side);                                        // Count for a side that is no power
	EPower OfKind(EGloamFoeKind Kind);
	FText Name(EPower Whom);                                           // "the Brass Office"
	FText Title(EPower Whom);                                          // "The Brass Office", at the beginning of a line
	FText MoodName(EMood Mood);
	FLinearColor Colour(EPower Whom);
	EGloamFoeKind KindOf(GloamPowerRules::EBody Body);
	bool BodyOf(EGloamFoeKind Kind, GloamPowerRules::EBody& Out);

	// ---- With a hero in the world
	int32 Tell(const UObject* WorldContext, EPower Whom, int32 By);    // changes it and says so when it became something else
}
