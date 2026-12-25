// The first half hour: nine short hints, each at the moment it is needed, one at a time, gone once the thing has been done. A thing that
// has been done without being told is never told. What has been learned belongs to the player and not to a hero, so it is kept with the
// settings of this computer: a second hero hears nothing twice.
// Pure, but for the last block. Ui/GloamTeach watches the game and draws.
#pragma once

#include "CoreMinimal.h"

// Kept by number: add at the end.
enum class EGloamLesson : uint8 { Move, Hit, Dodge, Skill, Loot, Wear, Level, Hatch, Harbor, Count };

namespace GloamLessons
{
	// How things stand in this picture.
	struct FNow
	{
		bool bPlay = false;             // the hero is up, no page lies over the game
		bool bHome = false;             // at the Mooring
		bool bFight = false;            // somebody awake is near
		bool bClose = false;            // and within reach of a blow
		bool bHurt = false;             // the hero was hit a moment ago
		bool bSkillReady = false;       // a skill lies on a button and can be paid
		bool bLootNear = false;         // something lies there that waits for a press
		bool bBetterInPack = false;     // something in the satchel would suit the hero better than what he wears
		bool bPoints = false;           // there is something to spend
		bool bHatchNear = false;        // and open
		float SinceArrived = 0.f;       // seconds
	};

	struct FState
	{
		uint32 Done = 0;                // one bit each
		EGloamLesson Shown = EGloamLesson::Count;
		float Age = 0.f;                // seconds it has been on the screen this time
		float Rest = 0.f;               // seconds until the next one may come
		float Lost = 0.f;               // seconds since its moment has passed
		float Read[static_cast<int32>(EGloamLesson::Count)] = {};       // seconds each has been on the screen in all
		EGloamLesson Praised = EGloamLesson::Count;                     // done while it was on the screen: it goes with a nod
		float PraiseLeft = 0.f;

		bool Has(EGloamLesson Which) const { return (Done & (1u << static_cast<uint32>(Which))) != 0; }
		bool HasAll() const { return Done == (1u << static_cast<uint32>(EGloamLesson::Count)) - 1; }
	};

	inline constexpr float Between = 1.6f;          // seconds of quiet between two
	inline constexpr float PraiseSeconds = 0.7f;
	inline constexpr float LetGo = 1.2f;            // the moment has passed for this long: it goes, and may come again

	float MostSeconds(EGloamLesson Which);          // whoever has seen it this long has read it
	bool IsMoment(EGloamLesson Which, const FNow& Now, const FState& State);
	EGloamLesson Pick(const FNow& Now, const FState& State);
	void Did(FState& State, EGloamLesson Which);    // the player has done it, told or not
	bool Step(FState& State, const FNow& Now, float DeltaTime);         // true when Done has changed

	// ---- Kept on this computer.
	bool IsOn();
	void SetOn(bool bOn);                           // on again begins anew: whoever asks for them wants to see them
	int32 Round();                                  // rises when they begin anew: whoever remembers what was learned forgets it then
	uint32 Kept();
	void Keep(uint32 Done);
	// Nobody has stood at the harbor on this computer yet: the first way leads straight down.
	bool IsNewPlayer();
}
