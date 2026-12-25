// How the camera holds a hero and a boss in one picture. Rules only, without a world; UGloamView::Guide uses them.
//   The camera leans part of the way to the boss, and stands back only as far as both need. Where even that is not enough the hero
//   comes first in a fight, and the boss first while it makes its entrance and hurts nobody.
//   The point it looks at always lies between the two, so it never leans out over the void.
#pragma once

#include "CoreMinimal.h"

namespace GloamBossFrame
{
	// All shares of the arm, as in GloamViewRules::Open. All places in the picture: -1 is the lower or left edge, 1 the upper or right one.
	inline constexpr float OpenMost = 0.46f;
	inline constexpr float Share = 0.42f;               // of the way to the boss, when both fit in anyway
	inline constexpr float ShareShow = 0.70f;           // the same during its entrance
	inline constexpr float HeroTall = 0.58f;            // the hero's feet keep this far from the middle: below him there is the life and the skills
	inline constexpr float HeroWide = 0.62f;
	inline constexpr float BossTop = 0.80f;             // its head. Its name and its health stand above
	inline constexpr float BossLow = 0.80f;             // its feet
	inline constexpr float BossWide = 0.74f;
	inline constexpr float Reach = 2600.f;              // cm: up to here it counts in full
	inline constexpr float ReachFade = 700.f;           // and over this way it lets go
	inline constexpr float Leash = 130.f;               // cm the boss may shuffle about without moving the camera
	inline constexpr float Spring = 1.0f;               // seconds; the wizard's own spring comes on top
	inline constexpr float SpringMouse = 1.5f;          // the cursor stands on what the camera moves
	inline constexpr float OwnLead = 0.4f;              // what is left of the lead towards walk and aim

	struct FPictureHold
	{
		FVector Lead = FVector::ZeroVector;             // from the hero, on the floor
		float Open = 0.f;                               // share added to the arm
		bool bBoth = false;                             // both are where they should be
	};

	// Where something stands in the picture: At is measured from the point the camera looks at, High above the floor. Arm: 1 is the usual one.
	FVector2D InPicture(const FVector& At, float High, float Arm);

	// Gap: from the hero to the boss, on the floor. Tall: its height in cm. Least: share of the arm it has at any rate.
	FPictureHold Of(const FVector& Gap, float Tall, float Least, bool bEntrance);

	float Weight(double Far);                           // 1 near, 0 far off
	FVector Hold(const FVector& Lead, float Arm);       // like GloamViewRules::Keep, but it leaves room for the corners of a hall
	FVector Follow(const FVector& Held, const FVector& Now);        // what the camera takes for the boss's place
}
