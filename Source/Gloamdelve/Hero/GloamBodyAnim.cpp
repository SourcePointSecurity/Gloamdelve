#include "Hero/GloamBodyAnim.h"

#include "Gloamdelve.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimationPoseData.h"
#include "BonePose.h"
#include "World/GloamSunkRules.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// ---------------------------------------------------------------- Which clip for which act

enum EGloamActFlag : uint8
{
	GBF_None = 0,
	GBF_Whole = 1,          // hips and legs too, whatever the feet are doing
	GBF_Loop = 2,           // runs round at its own speed
	GBF_Hold = 4,           // stays on its last frame
	GBF_Face = 8,           // the figure turns to where it is carried
	GBF_Spin = 16,          // the figure turns round and round
	GBF_Back = 32,          // played from the end to the start
	GBF_Soft = 64,          // laid on at part strength
	GBF_Under = 128         // sitting: other acts of the upper body play over it and do not end it
};

struct FGloamActRow
{
	EGloamHands Hands;     // Count: for all
	EGloamAct Act;
	const TCHAR* Clip;     // A_ ours in /Game/Bodies/Clips, MM_ and MF_ the engine's motion capture
	float Wind;            // share of the clip at which the wind-up is complete
	float Blow;            // and at which the blow lands
	uint8 Flags;
};

namespace GloamBodyAnimLocal
{
	using EHold = EGloamHands;
	using EDo = EGloamAct;

	// Every row that fits the hands is a variant; without one the rows for all are used. Wind and Blow were read off the clips.
	const FGloamActRow Rows[] =
	{
		// Lamp staff, wand, fork. The Tide Cantor and the Chime Tender use these too.
		{ EHold::Staff, EDo::CastOne,    TEXT("A_Staff_CastOneA"), 0.26f, 0.45f, GBF_None },
		{ EHold::Staff, EDo::CastOne,    TEXT("A_Staff_CastOneB"), 0.27f, 0.45f, GBF_None },
		{ EHold::Staff, EDo::Shoot,      TEXT("A_Staff_CastOneA"), 0.26f, 0.45f, GBF_None },
		{ EHold::Staff, EDo::Volley,     TEXT("A_Staff_CastOneB"), 0.27f, 0.45f, GBF_None },
		{ EHold::Staff, EDo::CastBoth,   TEXT("A_Staff_CastBoth"), 0.34f, 0.47f, GBF_None },
		{ EHold::Staff, EDo::Thrust,     TEXT("A_Staff_CastBoth"), 0.34f, 0.47f, GBF_None },
		{ EHold::Staff, EDo::CastUp,     TEXT("A_Staff_CastUp"),   0.30f, 0.47f, GBF_None },
		{ EHold::Staff, EDo::Place,      TEXT("A_Staff_Place"),    0.30f, 0.47f, GBF_None },
		{ EHold::Staff, EDo::Throw,      TEXT("A_Staff_Fling"),    0.28f, 0.45f, GBF_None },
		{ EHold::Staff, EDo::Guard,      TEXT("A_Staff_Guard"),    0.20f, 0.30f, GBF_None },
		{ EHold::Staff, EDo::Shout,      TEXT("A_Staff_Sing"),     0.22f, 0.45f, GBF_None },
		{ EHold::Staff, EDo::Slam,       TEXT("A_Staff_Slam"),     0.36f, 0.47f, GBF_Whole },
		{ EHold::Staff, EDo::HeavySwing, TEXT("A_Staff_Slam"),     0.36f, 0.47f, GBF_None },
		{ EHold::Staff, EDo::SwingA,     TEXT("A_Staff_SwingA"),   0.32f, 0.45f, GBF_None },
		{ EHold::Staff, EDo::SwingB,     TEXT("A_Staff_SwingA"),   0.32f, 0.45f, GBF_None },
		{ EHold::Staff, EDo::SwingC,     TEXT("A_Staff_CastBoth"), 0.34f, 0.47f, GBF_None },
		{ EHold::Staff, EDo::Spin,       TEXT("A_Staff_SwingA"),   0.32f, 0.45f, GBF_Whole | GBF_Spin },
		{ EHold::Staff, EDo::Dash,       TEXT("MM_Dash"),          0.03f, 0.18f, GBF_Whole | GBF_Face },
		// Two-handed mauls, hooks and hammers
		{ EHold::Maul, EDo::SwingA,      TEXT("A_Maul_SwingA"),    0.33f, 0.45f, GBF_None },
		{ EHold::Maul, EDo::SwingB,      TEXT("A_Maul_SwingB"),    0.30f, 0.45f, GBF_None },
		{ EHold::Maul, EDo::SwingC,      TEXT("A_Maul_SwingC"),    0.36f, 0.47f, GBF_None },
		{ EHold::Maul, EDo::HeavySwing,  TEXT("A_Maul_SwingC"),    0.36f, 0.47f, GBF_None },
		{ EHold::Maul, EDo::Thrust,      TEXT("A_Maul_SwingC"),    0.36f, 0.47f, GBF_None },
		{ EHold::Maul, EDo::Slam,        TEXT("A_Maul_Slam"),      0.40f, 0.50f, GBF_Whole },
		{ EHold::Maul, EDo::Throw,       TEXT("A_Maul_Throw"),     0.33f, 0.45f, GBF_None },
		{ EHold::Maul, EDo::Shoot,       TEXT("A_Maul_Throw"),     0.33f, 0.45f, GBF_None },
		{ EHold::Maul, EDo::Volley,      TEXT("A_Maul_SwingA"),    0.33f, 0.45f, GBF_None },
		{ EHold::Maul, EDo::CastOne,     TEXT("A_Maul_Throw"),     0.33f, 0.45f, GBF_None },
		{ EHold::Maul, EDo::CastBoth,    TEXT("A_Maul_SwingC"),    0.36f, 0.47f, GBF_None },
		{ EHold::Maul, EDo::CastUp,      TEXT("A_Maul_Shout"),     0.30f, 0.45f, GBF_None },
		{ EHold::Maul, EDo::Shout,       TEXT("A_Maul_Shout"),     0.30f, 0.45f, GBF_None },
		{ EHold::Maul, EDo::Place,       TEXT("A_Maul_SwingC"),    0.36f, 0.47f, GBF_None },
		{ EHold::Maul, EDo::Guard,       TEXT("A_Maul_Guard"),     0.00f, 0.10f, GBF_Loop },
		{ EHold::Maul, EDo::Spin,        TEXT("A_Maul_Spin"),      0.00f, 0.10f, GBF_Whole | GBF_Loop | GBF_Spin },
		{ EHold::Maul, EDo::Dash,        TEXT("A_Maul_Charge"),    0.00f, 0.10f, GBF_Loop | GBF_Face },
		// Bow in the left hand
		{ EHold::Bow, EDo::Shoot,        TEXT("A_Bow_Shoot"),      0.38f, 0.44f, GBF_None },
		{ EHold::Bow, EDo::CastOne,      TEXT("A_Bow_Shoot"),      0.38f, 0.44f, GBF_None },
		{ EHold::Bow, EDo::Thrust,       TEXT("A_Bow_Shoot"),      0.38f, 0.44f, GBF_None },
		{ EHold::Bow, EDo::Volley,       TEXT("A_Bow_Volley"),     0.36f, 0.42f, GBF_None },
		{ EHold::Bow, EDo::CastBoth,     TEXT("A_Bow_Volley"),     0.36f, 0.42f, GBF_None },
		{ EHold::Bow, EDo::CastUp,       TEXT("A_Bow_Up"),         0.42f, 0.47f, GBF_None },
		{ EHold::Bow, EDo::Place,        TEXT("A_Bow_Place"),      0.28f, 0.47f, GBF_None },
		{ EHold::Bow, EDo::Slam,         TEXT("A_Bow_Place"),      0.28f, 0.47f, GBF_Whole },
		{ EHold::Bow, EDo::Throw,        TEXT("A_Bow_Throw"),      0.32f, 0.45f, GBF_None },
		{ EHold::Bow, EDo::Shout,        TEXT("A_Bow_Call"),       0.20f, 0.30f, GBF_None },
		// Harpoon gun and crossbow in the right hand, the left steadies them
		{ EHold::Gun, EDo::Shoot,        TEXT("A_Gun_Shoot"),      0.42f, 0.46f, GBF_None },
		{ EHold::Gun, EDo::CastOne,      TEXT("A_Gun_Shoot"),      0.42f, 0.46f, GBF_None },
		{ EHold::Gun, EDo::Thrust,       TEXT("A_Gun_Shoot"),      0.42f, 0.46f, GBF_None },
		{ EHold::Gun, EDo::Volley,       TEXT("A_Gun_Shoot"),      0.42f, 0.46f, GBF_None },
		{ EHold::Gun, EDo::CastBoth,     TEXT("A_Gun_Shoot"),      0.42f, 0.46f, GBF_None },
		{ EHold::Gun, EDo::CastUp,       TEXT("A_Gun_Up"),         0.36f, 0.46f, GBF_None },
		{ EHold::Gun, EDo::Place,        TEXT("A_Staff_Place"),    0.30f, 0.47f, GBF_None },
		{ EHold::Gun, EDo::Slam,         TEXT("A_Staff_Place"),    0.30f, 0.47f, GBF_Whole },
		{ EHold::Gun, EDo::Throw,        TEXT("A_Staff_Fling"),    0.28f, 0.45f, GBF_None },
		{ EHold::Gun, EDo::Shout,        TEXT("A_Drink"),          0.30f, 0.46f, GBF_None },
		// Harpoon of the Drowned Diver
		{ EHold::Spear, EDo::Thrust,     TEXT("A_Spear_Thrust"),   0.36f, 0.47f, GBF_None },
		{ EHold::Spear, EDo::CastOne,    TEXT("A_Spear_Thrust"),   0.36f, 0.47f, GBF_None },
		{ EHold::Spear, EDo::Shoot,      TEXT("A_Spear_Throw"),    0.36f, 0.47f, GBF_None },
		{ EHold::Spear, EDo::Throw,      TEXT("A_Spear_Throw"),    0.36f, 0.47f, GBF_None },
		{ EHold::Spear, EDo::SwingA,     TEXT("A_Maul_SwingA"),    0.33f, 0.45f, GBF_None },
		{ EHold::Spear, EDo::SwingB,     TEXT("A_Maul_SwingB"),    0.30f, 0.45f, GBF_None },
		{ EHold::Spear, EDo::SwingC,     TEXT("A_Maul_SwingC"),    0.36f, 0.47f, GBF_None },
		{ EHold::Spear, EDo::HeavySwing, TEXT("A_Maul_SwingC"),    0.36f, 0.47f, GBF_None },
		{ EHold::Spear, EDo::Slam,       TEXT("A_Maul_Slam"),      0.40f, 0.50f, GBF_Whole },
		// The Lampwright, whose lamp hangs on a chain from the right hand
		{ EHold::Lamp, EDo::SwingA,      TEXT("A_Lamp_SwingA"),    0.34f, 0.46f, GBF_None },
		{ EHold::Lamp, EDo::SwingB,      TEXT("A_Lamp_SwingB"),    0.32f, 0.46f, GBF_None },
		{ EHold::Lamp, EDo::SwingC,      TEXT("A_Lamp_Slam"),      0.38f, 0.48f, GBF_None },
		{ EHold::Lamp, EDo::HeavySwing,  TEXT("A_Lamp_SwingA"),    0.34f, 0.46f, GBF_None },
		{ EHold::Lamp, EDo::HeavySwing,  TEXT("A_Lamp_SwingB"),    0.32f, 0.46f, GBF_None },
		{ EHold::Lamp, EDo::Slam,        TEXT("A_Lamp_Slam"),      0.38f, 0.48f, GBF_Whole },
		{ EHold::Lamp, EDo::Spin,        TEXT("A_Lamp_SwingA"),    0.34f, 0.46f, GBF_Whole | GBF_Spin },
		{ EHold::Lamp, EDo::CastUp,      TEXT("A_Maul_Shout"),     0.30f, 0.45f, GBF_None },
		{ EHold::Lamp, EDo::Shout,       TEXT("A_Maul_Shout"),     0.30f, 0.45f, GBF_None },
		{ EHold::Lamp, EDo::Throw,       TEXT("A_Staff_Fling"),    0.28f, 0.45f, GBF_None },
		// Two knives, one in each hand. Every cut begins where the one before it ends.
		{ EHold::Knives, EDo::CutA,       TEXT("A_Knife_CutA"),     0.24f, 0.42f, GBF_None },
		{ EHold::Knives, EDo::CutB,       TEXT("A_Knife_CutB"),     0.22f, 0.42f, GBF_None },
		{ EHold::Knives, EDo::CutC,       TEXT("A_Knife_CutC"),     0.24f, 0.42f, GBF_None },
		{ EHold::Knives, EDo::SwingA,     TEXT("A_Knife_CutA"),     0.24f, 0.42f, GBF_None },
		{ EHold::Knives, EDo::SwingB,     TEXT("A_Knife_CutB"),     0.22f, 0.42f, GBF_None },
		{ EHold::Knives, EDo::SwingC,     TEXT("A_Knife_CutC"),     0.24f, 0.42f, GBF_None },
		{ EHold::Knives, EDo::HeavySwing, TEXT("A_Knife_Cross"),    0.32f, 0.45f, GBF_None },
		{ EHold::Knives, EDo::Slam,       TEXT("A_Knife_Cross"),    0.32f, 0.45f, GBF_Whole },
		{ EHold::Knives, EDo::Thrust,     TEXT("A_Knife_Blink"),    0.26f, 0.44f, GBF_None },
		{ EHold::Knives, EDo::Throw,      TEXT("A_Knife_Toss"),     0.30f, 0.45f, GBF_None },
		{ EHold::Knives, EDo::Volley,     TEXT("A_Knife_Fan"),      0.30f, 0.42f, GBF_None },
		{ EHold::Knives, EDo::Shoot,      TEXT("A_Knife_Mark"),     0.28f, 0.42f, GBF_None },
		{ EHold::Knives, EDo::CastOne,    TEXT("A_Knife_Mark"),     0.28f, 0.42f, GBF_None },
		{ EHold::Knives, EDo::CastBoth,   TEXT("A_Knife_Hush"),     0.28f, 0.45f, GBF_None },
		{ EHold::Knives, EDo::CastUp,     TEXT("A_Knife_Hush"),     0.28f, 0.45f, GBF_None },
		{ EHold::Knives, EDo::Place,      TEXT("A_Knife_Hush"),     0.28f, 0.45f, GBF_None },
		{ EHold::Knives, EDo::Shout,      TEXT("A_Knife_Hush"),     0.28f, 0.45f, GBF_None },
		{ EHold::Knives, EDo::Guard,      TEXT("A_Knife_Hush"),     0.28f, 0.45f, GBF_None },
		{ EHold::Knives, EDo::Spin,       TEXT("A_Knife_Fan"),      0.30f, 0.42f, GBF_Whole | GBF_Spin },
		{ EHold::Knives, EDo::Cheer,      TEXT("A_Knife_Cheer"),    0.14f, 0.28f, GBF_None },
		{ EHold::Knives, EDo::Fidget,     TEXT("A_Knife_Fidget"),   0.00f, 0.30f, GBF_None },
		// Winding key or spring hammer in the right hand, the left free
		{ EHold::Tool, EDo::Shoot,       TEXT("A_Key_Shoot"),      0.24f, 0.42f, GBF_None },
		{ EHold::Tool, EDo::CastOne,     TEXT("A_Key_Shoot"),      0.24f, 0.42f, GBF_None },
		{ EHold::Tool, EDo::Thrust,      TEXT("A_Key_Shoot"),      0.24f, 0.42f, GBF_None },
		{ EHold::Tool, EDo::Volley,      TEXT("A_Key_Shoot"),      0.24f, 0.42f, GBF_None },
		{ EHold::Tool, EDo::SwingA,      TEXT("A_Key_Swing"),      0.30f, 0.44f, GBF_None },
		{ EHold::Tool, EDo::SwingB,      TEXT("A_Key_Swing"),      0.30f, 0.44f, GBF_None },
		{ EHold::Tool, EDo::SwingC,      TEXT("A_Key_Swing"),      0.30f, 0.44f, GBF_None },
		{ EHold::Tool, EDo::HeavySwing,  TEXT("A_Key_Swing"),      0.30f, 0.44f, GBF_None },
		{ EHold::Tool, EDo::Slam,        TEXT("A_Key_Build"),      0.22f, 0.38f, GBF_Whole },
		{ EHold::Tool, EDo::CastUp,      TEXT("A_Key_Up"),         0.28f, 0.45f, GBF_None },
		{ EHold::Tool, EDo::CastBoth,    TEXT("A_Key_Up"),         0.28f, 0.45f, GBF_None },
		{ EHold::Tool, EDo::Shout,       TEXT("A_Key_Up"),         0.28f, 0.45f, GBF_None },
		{ EHold::Tool, EDo::Place,       TEXT("A_Key_Release"),    0.28f, 0.45f, GBF_None },
		{ EHold::Tool, EDo::Throw,       TEXT("A_Key_Release"),    0.28f, 0.45f, GBF_None },
		{ EHold::Tool, EDo::Spin,        TEXT("A_Key_Swing"),      0.30f, 0.44f, GBF_Whole | GBF_Spin },
		{ EHold::Tool, EDo::Fidget,      TEXT("A_Key_Fidget"),     0.00f, 0.30f, GBF_None },
		// The Bailiff behind his door
		{ EHold::Shield, EDo::ShieldBash, TEXT("A_Shield_Bash"),    0.32f, 0.45f, GBF_None },
		{ EHold::Shield, EDo::SwingA,     TEXT("A_Shield_Club"),    0.34f, 0.46f, GBF_None },
		{ EHold::Shield, EDo::SwingB,     TEXT("A_Shield_Club"),    0.34f, 0.46f, GBF_None },
		{ EHold::Shield, EDo::SwingC,     TEXT("A_Shield_Club"),    0.34f, 0.46f, GBF_None },
		{ EHold::Shield, EDo::HeavySwing, TEXT("A_Shield_Club"),    0.34f, 0.46f, GBF_None },
		{ EHold::Shield, EDo::Thrust,     TEXT("A_Shield_Bash"),    0.32f, 0.45f, GBF_None },
		{ EHold::Shield, EDo::Slam,       TEXT("A_Shield_Club"),    0.34f, 0.46f, GBF_Whole },
		{ EHold::Shield, EDo::Guard,      TEXT("A_Shield_Guard"),   0.00f, 0.10f, GBF_Loop },
		// A barrel in both arms
		{ EHold::Barrel, EDo::Throw,      TEXT("A_Barrel_Toss"),    0.34f, 0.46f, GBF_None },
		{ EHold::Barrel, EDo::Slam,       TEXT("A_Barrel_Toss"),    0.34f, 0.46f, GBF_Whole },
		{ EHold::Barrel, EDo::Shoot,      TEXT("A_Barrel_Toss"),    0.34f, 0.46f, GBF_None },
		{ EHold::Barrel, EDo::SwingA,     TEXT("A_Barrel_Toss"),    0.34f, 0.46f, GBF_None },
		// Idling and cheering with a weapon in the hands
		{ EHold::Staff, EDo::Cheer,      TEXT("A_Staff_Cheer"),    0.12f, 0.26f, GBF_None },
		{ EHold::Staff, EDo::Fidget,     TEXT("A_Staff_Fidget"),   0.00f, 0.30f, GBF_None },
		{ EHold::Maul, EDo::Cheer,       TEXT("A_Maul_Cheer"),     0.14f, 0.28f, GBF_None },
		{ EHold::Maul, EDo::Fidget,      TEXT("A_Maul_Fidget"),    0.00f, 0.30f, GBF_None },
		{ EHold::Bow, EDo::Cheer,        TEXT("A_Bow_Cheer"),      0.12f, 0.26f, GBF_None },
		{ EHold::Bow, EDo::Fidget,       TEXT("A_Bow_Fidget"),     0.00f, 0.30f, GBF_None },
		{ EHold::Free, EDo::Build,       TEXT("A_Free_Hammer"),    0.00f, 0.18f, GBF_None },
		{ EHold::Free, EDo::Crank,       TEXT("A_Free_Polish"),    0.00f, 0.10f, GBF_Loop },
		// Bare hands, and whatever has no row of its own
		{ EHold::Count, EDo::SwingA,     TEXT("MM_Attack_01"),     0.22f, 0.38f, GBF_None },
		{ EHold::Count, EDo::SwingB,     TEXT("MM_Attack_02"),     0.20f, 0.36f, GBF_None },
		{ EHold::Count, EDo::SwingC,     TEXT("MM_Attack_03"),     0.40f, 0.54f, GBF_None },
		{ EHold::Count, EDo::HeavySwing, TEXT("MM_ChargedAttack"), 0.48f, 0.59f, GBF_None },
		{ EHold::Count, EDo::Slam,       TEXT("MM_ChargedAttack"), 0.48f, 0.59f, GBF_Whole },
		{ EHold::Count, EDo::Thrust,     TEXT("MM_Attack_01"),     0.22f, 0.38f, GBF_None },
		{ EHold::Count, EDo::Throw,      TEXT("A_Bow_Throw"),      0.32f, 0.45f, GBF_None },
		{ EHold::Count, EDo::CastOne,    TEXT("A_Staff_CastOneB"), 0.27f, 0.45f, GBF_None },
		{ EHold::Count, EDo::CastBoth,   TEXT("A_Staff_CastUp"),   0.30f, 0.47f, GBF_None },
		{ EHold::Count, EDo::CastUp,     TEXT("A_Staff_CastUp"),   0.30f, 0.47f, GBF_None },
		{ EHold::Count, EDo::Shoot,      TEXT("A_Staff_CastOneB"), 0.27f, 0.45f, GBF_None },
		{ EHold::Count, EDo::Volley,     TEXT("A_Staff_CastOneB"), 0.27f, 0.45f, GBF_None },
		{ EHold::Count, EDo::Place,      TEXT("A_Use"),            0.30f, 0.45f, GBF_None },
		{ EHold::Count, EDo::Shout,      TEXT("A_Maul_Shout"),     0.30f, 0.45f, GBF_None },
		{ EHold::Count, EDo::Guard,      TEXT("A_Staff_Guard"),    0.20f, 0.30f, GBF_None },
		{ EHold::Count, EDo::Spin,       TEXT("MM_Attack_03"),     0.40f, 0.54f, GBF_Whole | GBF_Spin },
		{ EHold::Count, EDo::Dash,       TEXT("MM_Dash"),          0.03f, 0.18f, GBF_Whole | GBF_Face },
		{ EHold::Count, EDo::Roll,       TEXT("A_Roll"),           0.16f, 0.40f, GBF_Whole | GBF_Face },
		{ EHold::Count, EDo::HurtLight,  TEXT("MM_HitReact_Front_Lgt_02"), 0.05f, 0.20f, GBF_Soft },
		{ EHold::Count, EDo::HurtLight,  TEXT("MM_HitReact_Front_Med_01"), 0.05f, 0.20f, GBF_Soft },
		{ EHold::Count, EDo::HurtLight,  TEXT("MM_HitReact_Front_Med_02"), 0.05f, 0.20f, GBF_Soft },
		{ EHold::Count, EDo::HurtHeavy,  TEXT("MM_HitReact_Front_Hvy_01"), 0.05f, 0.25f, GBF_None },
		{ EHold::Count, EDo::HurtHeavy,  TEXT("MM_HitReact_Back_Med_01"),  0.05f, 0.25f, GBF_None },
		{ EHold::Count, EDo::Stagger,    TEXT("A_Stagger"),        0.10f, 0.26f, GBF_Whole },
		{ EHold::Count, EDo::Fall,       TEXT("A_FallBack"),       0.14f, 0.52f, GBF_Whole | GBF_Hold },
		{ EHold::Count, EDo::Fall,       TEXT("A_FallFront"),      0.14f, 0.58f, GBF_Whole | GBF_Hold },
		{ EHold::Count, EDo::Rise,       TEXT("A_FallFront"),      0.30f, 0.60f, GBF_Whole | GBF_Back },
		{ EHold::Count, EDo::Drink,      TEXT("A_Drink"),          0.30f, 0.46f, GBF_None },
		{ EHold::Count, EDo::Use,        TEXT("A_Use"),            0.30f, 0.45f, GBF_None },
		{ EHold::Count, EDo::CutA,       TEXT("A_Knife_CutA"),     0.24f, 0.42f, GBF_None },
		{ EHold::Count, EDo::CutB,       TEXT("A_Knife_CutB"),     0.22f, 0.42f, GBF_None },
		{ EHold::Count, EDo::CutC,       TEXT("A_Knife_CutC"),     0.24f, 0.42f, GBF_None },
		{ EHold::Count, EDo::CrossCut,   TEXT("A_Knife_Cross"),    0.32f, 0.45f, GBF_None },
		{ EHold::Count, EDo::KnifeFan,   TEXT("A_Knife_Fan"),      0.30f, 0.42f, GBF_None },
		{ EHold::Count, EDo::Blink,      TEXT("A_Knife_Blink"),    0.26f, 0.44f, GBF_Whole },
		{ EHold::Count, EDo::Flurry,     TEXT("A_Knife_Flurry"),   0.00f, 0.10f, GBF_Loop },
		{ EHold::Count, EDo::Hook,       TEXT("A_Knife_Hook"),     0.22f, 0.36f, GBF_None },
		{ EHold::Count, EDo::Build,      TEXT("A_Key_Build"),      0.22f, 0.38f, GBF_None },
		{ EHold::Count, EDo::Crank,      TEXT("A_Key_Crank"),      0.00f, 0.10f, GBF_Loop },
		{ EHold::Count, EDo::KeySwing,   TEXT("A_Key_Swing"),      0.30f, 0.44f, GBF_None },
		{ EHold::Count, EDo::Kneel,      TEXT("A_Kneel"),          0.12f, 0.24f, GBF_Whole },
		{ EHold::Count, EDo::Cheer,      TEXT("A_Cheer"),          0.10f, 0.22f, GBF_None },
		{ EHold::Count, EDo::Fidget,     TEXT("A_Fidget_A"),       0.00f, 0.30f, GBF_None },
		{ EHold::Count, EDo::Fidget,     TEXT("A_Fidget_B"),       0.00f, 0.30f, GBF_None },
		{ EHold::Count, EDo::Talk,       TEXT("A_Talk_A"),         0.00f, 0.10f, GBF_Loop },
		{ EHold::Count, EDo::Talk,       TEXT("A_Talk_B"),         0.00f, 0.10f, GBF_Loop },
		{ EHold::Count, EDo::Talk,       TEXT("A_Talk_C"),         0.00f, 0.10f, GBF_Loop },
		{ EHold::Count, EDo::Sit,        TEXT("A_Sit"),            0.00f, 0.10f, GBF_Whole | GBF_Loop | GBF_Under },
		{ EHold::Count, EDo::Conduct,    TEXT("A_Conduct"),        0.00f, 0.10f, GBF_Loop },
		{ EHold::Count, EDo::Conduct,    TEXT("A_Conduct_Crash"),  0.36f, 0.48f, GBF_None },
		{ EHold::Count, EDo::ShieldBash, TEXT("A_Shield_Bash"),    0.32f, 0.45f, GBF_None },
		{ EHold::Count, EDo::CarryRun,   TEXT("A_Barrel_Run"),     0.00f, 0.10f, GBF_Loop }
	};

	struct FHandsRow
	{
		const TCHAR* Stance;
		float Spine;           // how much of the walk's swing stays in back and arms; two hands on one haft allow none
		float Left;
		float Right;
	};
	const FHandsRow HandsRows[] =
	{
		{ TEXT("A_Staff_Stance"), 0.35f, 0.75f, 0.12f },
		{ TEXT("A_Maul_Stance"),  0.30f, 0.f,   0.f },
		{ TEXT("A_Bow_Stance"),   0.35f, 0.15f, 0.55f },
		{ TEXT("A_Gun_Stance"),   0.30f, 0.f,   0.f },
		{ TEXT("A_Spear_Stance"), 0.25f, 0.f,   0.f },
		{ TEXT("A_Lamp_Stance"),  0.40f, 0.60f, 0.05f },
		{ TEXT("A_Knife_Stance"), 0.35f, 0.25f, 0.25f },
		{ TEXT("A_Key_Stance"),   0.45f, 0.80f, 0.20f },
		{ TEXT("A_Shield_Stance"), 0.30f, 0.f,  0.30f },
		{ TEXT("A_Barrel_Stance"), 0.25f, 0.f,  0.f },
		{ TEXT("MM_Idle"),        1.f,   1.f,   1.f }
	};
	static_assert(UE_ARRAY_COUNT(HandsRows) == static_cast<int32>(EGloamHands::Count), "one row for each way to use the hands");

	// Personal stances and attacks are rigged for a particular weapon grip. A hero
	// changing to a spear or harpoon should inherit the matching weapon animations.
	struct FVigilMotion
	{
		FName Body;
		EHold Hands;
		const TCHAR* Stance;
		FGloamActRow Attacks[3];
	};

	TConstArrayView<FVigilMotion> HeroMotions()
	{
		static const FVigilMotion Motions[] =
		{
#include "Hero/GloamVigilMotion.inl"
#include "Hero/GloamAuroraMotion.inl"
		};
		return MakeArrayView(Motions);
	}

	// A borrowed skill, combo step or alternate grip can ask for an act
	// outside a hero's three signature moves. Keep the act and combat
	// flags, but use a gesture that clears the currently equipped weapon.
	// The underlying rows still serve NPCs and partially loaded actors.
	TConstArrayView<FGloamActRow> HeroBindings(FName Body)
	{
		static const FGloamActRow Bindings[] =
		{
#include "Hero/GloamHeroRegrip.inl"
		};
		for (const FVigilMotion& Motion : HeroMotions())
		{
			if (Motion.Body == Body) { return MakeArrayView(Bindings); }
		}
		return {};
	}

	// Preserve current blend weight when shortening a fade already in progress.
	void FadeLayer(FGloamBodyLayer& Layer, float Duration)
	{
		if (!Layer.bLeaving)
		{
			Layer.bLeaving = true;
			Layer.LeaveWhole = Duration;
			Layer.Leaving = Duration;
		}
		else if (Layer.Leaving > Duration)
		{
			Layer.LeaveWhole *= Duration / Layer.Leaving;
			Layer.Leaving = Duration;
		}
	}

	void FadeIdle(FGloamBodyDrive& State, float Duration)
	{
		for (FGloamBodyLayer& Layer : State.Layers)
		{
			if (Layer.bIdle) { FadeLayer(Layer, Duration); }
		}
	}

	const FVigilMotion* MotionFor(EHold Hands, FName Body)
	{
		for (const FVigilMotion& Motion : HeroMotions())
		{
			if (Motion.Body == Body && Motion.Hands == Hands) { return &Motion; }
		}
		return nullptr;
	}

	// Clockwise from ahead. Strides: how many the clip holds. Left: the stride share at which the left foot lands.
	struct FWay { const TCHAR* Ending; float WalkStrides; float WalkLeft; float WalkReach; float JogStrides; float JogLeft; float JogReach; };
	const FWay Ways[8] =
	{
		{ TEXT("Fwd"),       2.f, 0.565f, 230.f, 3.f, 0.955f, 348.f },
		{ TEXT("Fwd_Right"), 2.f, 0.565f, 230.f, 3.f, 0.955f, 348.f },
		{ TEXT("Right"),     2.f, 0.128f, 227.f, 3.f, 0.453f, 350.f },
		{ TEXT("Bwd_Right"), 3.f, 0.323f, 217.f, 3.f, 0.391f, 301.f },
		{ TEXT("Bwd"),       3.f, 0.323f, 217.f, 3.f, 0.391f, 301.f },
		{ TEXT("Bwd_Left"),  3.f, 0.323f, 217.f, 3.f, 0.391f, 301.f },
		{ TEXT("Left"),      2.f, 0.383f, 227.f, 3.f, 0.894f, 313.f },
		{ TEXT("Fwd_Left"),  2.f, 0.565f, 230.f, 3.f, 0.955f, 348.f }
	};

	constexpr float WalkBelow = 270.f;         // cm/s, all walk
	constexpr float JogAbove = 430.f;          // all jog
	constexpr float FrozenPace = 0.2f;         // a pace below this is a hit pause
	constexpr float SpinSeconds = 0.34f;       // one turn with a maul
	constexpr float TailSeconds = 0.2f;        // an act of the upper body melts into the stance after its time is up
	constexpr float TailRate = 1.3f;           // how fast its follow-through may run
	constexpr float LoopFrom = 2.2f;           // where an act has a short and a running form, the running one is for longer than this
	constexpr float StandBelow = 25.f;         // cm/s

	float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	// How cloth hangs. Prefix of the bone names made in Tools/blender/make_people.py.
	enum class EGuard : uint8 { None, Legs, Body };
	struct FClothRow
	{
		const TCHAR* Prefix;
		float Stiff;           // pull back to the pose, 1/s2
		float Damp;            // 1/s
		float Weight;          // cm/s2 of extra gravity
		float Drag;            // share of the body's own speed that the cloth takes along at once
		float Most;            // degrees it may leave its place
		EGuard Guard;
		float Thick;           // keeps this far from what guards it, cm
	};
	const FClothRow Cloth[] =
	{
		{ TEXT("robe_"),   160.f, 18.f,  420.f, 0.86f, 30.f, EGuard::Legs, 4.f },
		{ TEXT("cape_"),    55.f,  6.5f, 420.f, 0.72f, 80.f, EGuard::Body, 3.f },
		{ TEXT("sleeve_"),  90.f,  8.f,  620.f, 0.80f, 65.f, EGuard::None, 0.f },
		{ TEXT("hood_"),   190.f, 13.f,  120.f, 0.86f, 28.f, EGuard::None, 0.f },
		{ TEXT("hair_"),    70.f,  6.f,  520.f, 0.74f, 80.f, EGuard::Body, 4.f },
		{ TEXT("beard_"),  170.f, 12.f,  200.f, 0.86f, 35.f, EGuard::None, 0.f },
		{ TEXT("sash_"),    70.f, 10.f,  700.f, 0.84f, 50.f, EGuard::Legs, 7.f },
		{ TEXT("lantern_"), 60.f,  5.f,  900.f, 0.84f, 50.f, EGuard::Legs, 7.f },
		{ TEXT("chain_"),   40.f,  3.5f, 620.f, 0.72f, 70.f, EGuard::Legs, 5.f }
	};
}

// ---------------------------------------------------------------- Pose

struct FGloamBodyProxy : public FAnimInstanceProxy
{
	explicit FGloamBodyProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	struct FStepSeen { bool bRight; FVector At; };
	TArray<FStepSeen, TInlineAllocator<4>> Seen;

protected:
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	enum EPart : uint8 { Lower, Spine, Head, ArmL, ArmR };
	struct FStrand
	{
		int32 Bone = INDEX_NONE;
		const GloamBodyAnimLocal::FClothRow* Row = nullptr;
		FVector End = FVector::ZeroVector;      // free end in the bone's own space
		FVector Now = FVector::ZeroVector;      // and where it swings, in the world
		FVector Speed = FVector::ZeroVector;
		FVector Joint = FVector::ZeroVector;    // last frame
		FVector Rest = FVector::ZeroVector;
		FVector Away = FVector::ZeroVector;     // from its place, last frame
		int32 Beside[2] = { INDEX_NONE, INDEX_NONE };   // the same bone of the panels next to it
	};
	using FBones = TArray<FTransform>;

	void Learn(const FBoneContainer& Bones);
	void Sample(const UAnimSequence* Clip, float Time, bool bLoop, FBones& Out);
	void SampleWalk(FBones& Out);
	FQuat TurnOf(const FBones& Pose, int32 Bone) const;         // in the figure's space
	void Turn(FBones& Pose, int32 Bone, const FQuat& By) const; // about its joint, in the figure's space
	void TurnFigure(FBones& Pose, float Yaw) const;             // about the line through the feet
	void Swing(float Seconds);
	void Compose();                                             // World from Base
	void PlantFeet(float Seconds);
	void TuckHeels(double Amount);
	void Reach(int32 Side, const FVector& Goal, double Twist);  // bends one leg so that its ankle is at Goal, in the figure's space

	// One foot on the floor. It stays where it is until the body has gone too far from it, then takes a step.
	struct FPlant
	{
		FVector Spot = FVector::ZeroVector;     // all in the world
		FVector From = FVector::ZeroVector;
		FVector Shown = FVector::ZeroVector;    // last frame
		FVector Off = FVector::ZeroVector;      // from where the clips have it, last frame
		double Face = 0.0;                      // yaw of the hips for which it stands right
		double FromFace = 0.0;
		double ShownFace = 0.0;
		double Twist = 0.0;                     // of the foot against the hips, last frame, degrees
		double Lift = 0.0;
		float Age = 0.f;
		float Takes = 0.16f;
		bool bSteps = false;
		bool bHeld = false;
	};
	FPlant Plants[2];

	FGloamBodyDrive Drive;
	float Waiting = 0.f;                   // seconds not yet given to the cloth
	bool bFresh = true;

	uint16 KnownSerial = 0;
	int32 KnownBones = 0;
	TArray<int32> Parent;
	TArray<uint8> Part;
	TArray<FStrand> Strands;
	int32 Pelvis = INDEX_NONE;
	int32 Back[5];
	int32 Neck[3];
	int32 Thigh[2], Calf[2], Foot[2], Ball[2];
	double BallRest = 0.0;
	FVector Heel[2];                       // in the space of the foot
	bool bDown[2] = { true, true };
	bool bLongRobe = false;                // down to the shoes

	FBones Base, Walked, Laid, World;      // kept, so that no frame allocates
};

void FGloamBodyProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	if (UGloamBodyAnim* Mind = Cast<UGloamBodyAnim>(InAnimInstance))
	{
		Drive = Mind->GetDrive();
		Waiting += DeltaSeconds;
		bFresh |= Mind->TakeForget();
	}
}

void FGloamBodyProxy::Learn(const FBoneContainer& Bones)
{
	using namespace GloamBodyAnimLocal;
	const int32 Count = Bones.GetCompactPoseNumBones();
	if (KnownSerial == Bones.GetSerialNumber() && KnownBones == Count) { return; }
	KnownSerial = Bones.GetSerialNumber();
	KnownBones = Count;
	bFresh = true;
	bLongRobe = false;
	Strands.Reset();
	Parent.SetNum(Count);
	Part.Init(Lower, Count);

	const FReferenceSkeleton& Known = Bones.GetReferenceSkeleton();
	TMap<FName, int32> Index;
	TArray<FName> Names;
	FBones Rest;
	Names.SetNum(Count);
	Rest.SetNum(Count);
	for (int32 i = 0; i < Count; ++i)
	{
		const FCompactPoseBoneIndex Compact(i);
		Parent[i] = i == 0 ? INDEX_NONE : Bones.GetParentBoneIndex(Compact).GetInt();
		Names[i] = Known.GetBoneName(Bones.MakeMeshPoseIndex(Compact).GetInt());
		Index.Add(Names[i], i);
		Rest[i] = Bones.GetRefPoseTransform(Compact);
		if (Parent[i] != INDEX_NONE) { Rest[i] = Rest[i] * Rest[Parent[i]]; }
	}
	auto At = [&Index](const TCHAR* Name)
	{
		const int32* Here = Index.Find(FName(Name));
		return Here ? *Here : INDEX_NONE;
	};
	Pelvis = At(TEXT("pelvis"));
	const TCHAR* BackNames[] = { TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03"), TEXT("spine_04"), TEXT("spine_05") };
	for (int32 i = 0; i < 5; ++i) { Back[i] = At(BackNames[i]); }
	Neck[0] = At(TEXT("neck_01"));
	Neck[1] = At(TEXT("neck_02"));
	Neck[2] = At(TEXT("head"));
	Thigh[0] = At(TEXT("thigh_l")); Thigh[1] = At(TEXT("thigh_r"));
	Calf[0] = At(TEXT("calf_l"));   Calf[1] = At(TEXT("calf_r"));
	Foot[0] = At(TEXT("foot_l"));   Foot[1] = At(TEXT("foot_r"));
	Ball[0] = At(TEXT("ball_l"));   Ball[1] = At(TEXT("ball_r"));
	BallRest = Ball[0] != INDEX_NONE ? Rest[Ball[0]].GetTranslation().Z : 0.0;
	for (int32 i = 0; i < 2; ++i)
	{
		Heel[i] = FVector::ZeroVector;
		if (Foot[i] == INDEX_NONE || Ball[i] == INDEX_NONE) { continue; }
		const FVector Ankle = Rest[Foot[i]].GetTranslation();
		const FVector Ahead = (Rest[Ball[i]].GetTranslation() - Ankle).GetSafeNormal2D();
		Heel[i] = Rest[Foot[i]].InverseTransformPosition(FVector(Ankle.X, Ankle.Y, 3.0) - Ahead * 5.0);
	}

	const int32 ShoulderL = At(TEXT("clavicle_l")), ShoulderR = At(TEXT("clavicle_r"));
	for (int32 i = 1; i < Count; ++i)
	{
		if (i == Back[0]) { Part[i] = Spine; }
		else if (i == Neck[0]) { Part[i] = Head; }
		else if (i == ShoulderL) { Part[i] = ArmL; }
		else if (i == ShoulderR) { Part[i] = ArmR; }
		else { Part[i] = Part[Parent[i]]; }
	}

	// Cloth. The free end of a bone is where the next of its chain begins, else as far again along the same line.
	for (int32 i = 1; i < Count; ++i)
	{
		const FString Name = Names[i].ToString();
		const FClothRow* Row = nullptr;
		for (const FClothRow& Entry : Cloth) { if (Name.StartsWith(Entry.Prefix)) { Row = &Entry; break; } }
		if (!Row) { continue; }
		int32 Next = INDEX_NONE;
		for (int32 j = i + 1; j < Count; ++j) { if (Parent[j] == i) { Next = j; break; } }
		FStrand Strand;
		Strand.Bone = i;
		Strand.Row = Row;
		const FVector Here = Rest[i].GetTranslation();
		FVector EndAt = Here - FVector(0.0, 0.0, 20.0);
		if (Next != INDEX_NONE) { EndAt = Rest[Next].GetTranslation(); }
		else if (Names[Parent[i]].ToString().StartsWith(Row->Prefix)) { EndAt = Here * 2.0 - Rest[Parent[i]].GetTranslation(); }
		Strand.End = Rest[i].InverseTransformPosition(EndAt);
		if (Strand.End.SizeSquared() > 1.0) { Strands.Add(Strand); }
		bLongRobe |= EndAt.Z < 25.0 && Name.StartsWith(TEXT("robe_"));
	}

	// The eight panels of a robe, robe_0_1 to robe_7_3, take their neighbours along.
	for (FStrand& Strand : Strands)
	{
		TArray<FString> Bits;
		Names[Strand.Bone].ToString().ParseIntoArray(Bits, TEXT("_"));
		if (Bits.Num() != 3 || Bits[0] != TEXT("robe")) { continue; }
		for (int32 i = 0; i < 2; ++i)
		{
			const FName Other(*FString::Printf(TEXT("robe_%d_%s"), (FCString::Atoi(*Bits[1]) + (i == 0 ? 1 : 7)) % 8, *Bits[2]));
			Strand.Beside[i] = Strands.IndexOfByPredicate([&Names, Other](const FStrand& Entry) { return Names[Entry.Bone] == Other; });
		}
	}
}

void FGloamBodyProxy::Sample(const UAnimSequence* Clip, float Time, bool bLoop, FBones& Out)
{
	FPoseContext Room(this);
	Room.ResetToRefPose();
	if (Clip)
	{
		FAnimationPoseData Data(Room);
		const FAnimExtractContext Moment(static_cast<double>(Time), false, {}, bLoop);
		Clip->GetAnimationPose(Data, Moment);
	}
	const int32 Count = Room.Pose.GetNumBones();
	Out.SetNumUninitialized(Count, EAllowShrinking::No);
	for (const FCompactPoseBoneIndex i : Room.Pose.ForEachBoneIndex())
	{
		Out[i.GetInt()] = Room.Pose[i];
		Out[i.GetInt()].NormalizeRotation();
	}
	// The capsule moves the figure, never the clip.
	Out[0] = Room.Pose.GetBoneContainer().GetRefPoseTransform(FCompactPoseBoneIndex(0));
}

void FGloamBodyProxy::SampleWalk(FBones& Out)
{
	using namespace GloamBodyAnimLocal;
	float Sum = 0.f;
	auto Put = [this, &Out, &Sum](const UAnimSequence* Clip, float Strides, float Left, float Share)
	{
		if (!Clip || Share < 0.02f) { return; }
		const float Where = FMath::Frac((Drive.Phase + Left) / Strides) * Clip->GetPlayLength();
		Sum += Share;
		if (Sum == Share) { Sample(Clip, Where, true, Out); return; }
		Sample(Clip, Where, true, Laid);
		for (int32 i = 1; i < Out.Num(); ++i) { Out[i].BlendWith(Laid[i], Share / Sum); }
	};
	const int32 Dirs[2] = { Drive.DirA, Drive.DirB };
	for (int32 i = 0; i < 2; ++i)
	{
		const FWay& Way = Ways[Dirs[i]];
		const float Share = i == 0 ? 1.f - Drive.DirMix : Drive.DirMix;
		Put(Drive.Walk[Dirs[i]], Way.WalkStrides, Way.WalkLeft, Share * (1.f - Drive.JogMix));
		Put(Drive.Jog[Dirs[i]], Way.JogStrides, Way.JogLeft, Share * Drive.JogMix);
	}
	if (Sum <= 0.f) { Out = Base; }
}

FQuat FGloamBodyProxy::TurnOf(const FBones& Pose, int32 Bone) const
{
	FQuat Whole = FQuat::Identity;
	for (int32 i = Bone; i != INDEX_NONE; i = Parent[i]) { Whole = Pose[i].GetRotation() * Whole; }
	return Whole;
}

void FGloamBodyProxy::Turn(FBones& Pose, int32 Bone, const FQuat& By) const
{
	if (Bone == INDEX_NONE || Parent[Bone] == INDEX_NONE) { return; }
	const FQuat Above = TurnOf(Pose, Parent[Bone]);
	Pose[Bone].SetRotation((Above.Inverse() * By * Above * Pose[Bone].GetRotation()).GetNormalized());
}

void FGloamBodyProxy::TurnFigure(FBones& Pose, float Yaw) const
{
	const FTransform Above = Pose[Parent[Pelvis]];             // the root, which never moves
	Pose[Pelvis] = (Pose[Pelvis] * Above * FTransform(FQuat(FVector::UpVector, Yaw))).GetRelativeTransform(Above);
	Pose[Pelvis].NormalizeRotation();
}

bool FGloamBodyProxy::Evaluate(FPoseContext& Output)
{
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	Learn(Bones);
	if (!Drive.Stance || KnownBones < 2 || Pelvis == INDEX_NONE || Parent[Pelvis] != 0 || Back[0] == INDEX_NONE)
	{
		Output.ResetToRefPose();
		return true;
	}

	// Legs that walk under a back that keeps the stance. The lowest spine joint is blended in the figure's space, so the
	// swaying hips do not swing the weapon about.
	Sample(Drive.Stance, Drive.StanceTime, true, Base);
	if (Drive.Moving > 0.01f)
	{
		SampleWalk(Walked);
		const float Keep[] = { Drive.Moving, Drive.SwaySpine, 0.15f, Drive.SwayLeft, Drive.SwayRight };
		const FQuat Still = TurnOf(Base, Back[0]);
		const FQuat Going = TurnOf(Walked, Back[0]);
		for (int32 i = 1; i < KnownBones; ++i)
		{
			Base[i].BlendWith(Walked[i], Part[i] == Lower ? Drive.Moving : Keep[Part[i]] * Drive.Moving);
		}
		const FQuat Want = FQuat::Slerp(Still, Going, Drive.SwaySpine * Drive.Moving);
		Base[Back[0]].SetRotation((TurnOf(Base, Parent[Back[0]]).Inverse() * Want).GetNormalized());
	}
	Turn(Base, Back[0], FQuat::MakeFromRotationVector(Drive.Lean));
	if (FMath::Abs(Drive.LegTurn) > 0.005f)
	{
		TurnFigure(Base, Drive.LegTurn);
		Turn(Base, Back[0], FQuat(FVector::UpVector, -Drive.LegTurn * 0.6f));
		Turn(Base, Back[2], FQuat(FVector::UpVector, -Drive.LegTurn * 0.4f));
	}

	// Acts, oldest first.
	float Free = 1.f;                      // how much the aim may still turn the chest
	float FreeLook = 1.f;                  // and a look the head
	float Seated = 0.f;
	float Yaw = 0.f;
	for (const FGloamBodyLayer& Layer : Drive.Layers) { if ((Layer.Row->Flags & GBF_Under) != 0) { Seated = FMath::Max(Seated, Layer.Weight); } }
	for (const FGloamBodyLayer& Layer : Drive.Layers)
	{
		if (!Layer.Clip || Layer.Weight < 0.01f) { continue; }
		const bool bWhole = (Layer.Row->Flags & GBF_Whole) != 0;
		Sample(Layer.Clip, Layer.ClipTime, (Layer.Row->Flags & GBF_Loop) != 0, Laid);
		const FQuat Was = TurnOf(Base, Back[0]);
		const FQuat Will = TurnOf(Laid, Back[0]);
		const float Legs = bWhole ? Layer.Weight : Layer.Weight * (1.f - Drive.Moving) * (1.f - Seated);
		for (int32 i = 1; i < KnownBones; ++i) { Base[i].BlendWith(Laid[i], Part[i] == Lower ? Legs : Layer.Weight); }
		if (!bWhole)
		{
			const FQuat Want = FQuat::Slerp(Was, Will, Layer.Weight);
			Base[Back[0]].SetRotation((TurnOf(Base, Parent[Back[0]]).Inverse() * Want).GetNormalized());
		}
		else
		{
			Free *= 1.f - Layer.Weight;
			if ((Layer.Row->Flags & GBF_Under) == 0) { FreeLook *= 1.f - Layer.Weight; }
		}
		Yaw = FMath::Lerp(Yaw, Layer.Turn, (Layer.Row->Flags & GBF_Spin) != 0 ? 1.f : Layer.Weight);
	}

	// Chest and head towards the aim, and what is left of the last blow.
	const float Side = Drive.AimYaw * Free, Down = Drive.AimPitch * Free;
	const float Glance = Drive.LookYaw * FreeLook, Nod = Drive.LookPitch * FreeLook;
	const float HeadShare[3] = { 0.16f, 0.20f, 0.34f };
	for (int32 i = 1; i < 5; ++i)
	{
		if (Back[i] == INDEX_NONE) { continue; }
		const FVector Bent(-Drive.Jolt.X * 0.25 - Down * 0.1, -Drive.Jolt.Y * 0.25, Side * 0.16 + Glance * 0.075);
		Turn(Base, Back[i], FQuat::MakeFromRotationVector(Bent));
	}
	for (int32 i = 0; i < 3; ++i)
	{
		if (Neck[i] != INDEX_NONE) { Turn(Base, Neck[i], FQuat::MakeFromRotationVector(FVector(-Down * 0.2 - Nod * 0.33 + Drive.Jolt.X * 0.12, 0.0, Side * 0.12 + Glance * HeadShare[i]))); }
	}
	if (FMath::Abs(Yaw) > 0.001f) { TurnFigure(Base, Yaw); }

	// Figure space, footsteps, cloth.
	const float Seconds = Drive.bStill ? 0.f : FMath::Min(Waiting, 0.1f);
	Waiting = 0.f;
	Compose();
	if (bLongRobe && Drive.Moving * Free > 0.05f) { TuckHeels(Drive.Moving * Free); }    // a tumble keeps its own legs
	PlantFeet(Seconds);
	for (int32 Right = 0; Right < 2; ++Right)
	{
		if (Ball[Right] == INDEX_NONE) { continue; }
		const FVector At = World[Ball[Right]].GetTranslation();
		const double Up = At.Z - BallRest;
		if (!bDown[Right] && Up < 2.5)
		{
			bDown[Right] = true;
			if (Seen.Num() < 4) { Seen.Add({ Right == 1, GetComponentTransform().TransformPosition(FVector(At.X, At.Y, 0.0)) }); }
		}
		else if (bDown[Right] && Up > 6.0) { bDown[Right] = false; }
	}
	Swing(Seconds);

	for (const FCompactPoseBoneIndex i : Output.Pose.ForEachBoneIndex()) { Output.Pose[i] = Base[i.GetInt()]; }
	Output.Pose.NormalizeRotations();
	return true;
}

void FGloamBodyProxy::Compose()
{
	World.SetNumUninitialized(KnownBones, EAllowShrinking::No);
	for (int32 i = 0; i < KnownBones; ++i) { World[i] = i == 0 ? Base[0] : Base[i] * World[Parent[i]]; }
}

// In a robe that reaches the shoes nobody kicks his heels up behind him: they would come through the cloth.
void FGloamBodyProxy::TuckHeels(double Amount)
{
	bool bBent = false;
	for (int32 i = 0; i < 2; ++i)
	{
		if (Thigh[i] == INDEX_NONE || Calf[i] == INDEX_NONE || Foot[i] == INDEX_NONE) { continue; }
		FVector Ankle = World[Foot[i]].GetTranslation();
		const double Behind = FMath::SmoothStep(-4.0, 14.0, World[Pelvis].GetTranslation().Y - Ankle.Y);
		const double Over = (Ankle.Z - 17.0) * Behind * Amount;
		if (Over < 0.2) { continue; }
		Ankle.Z -= Over * 0.75;
		Reach(i, Ankle, 0.0);
		bBent = true;
	}
	if (bBent) { Compose(); }
}

// Who stands still has feet that stand still: after a stop the last step is finished, after a turn the feet follow one by
// one. Walking and fighting belong to the clips; what is left of an offset then melts away within a few frames.
void FGloamBodyProxy::PlantFeet(float Seconds)
{
	using namespace GloamBodyAnimLocal;
	const FTransform& Place = GetComponentTransform();
	const double Size = FMath::Max(Place.GetScale3D().Z, 0.01);
	const double Facing = Place.Rotator().Yaw + FMath::RadiansToDegrees(Drive.LegTurn);
	for (int32 i = 0; i < 2; ++i) { if (Thigh[i] == INDEX_NONE || Calf[i] == INDEX_NONE || Foot[i] == INDEX_NONE) { return; } }

	bool bBent = false;
	for (int32 i = 0; i < 2; ++i)
	{
		FPlant& Mine = Plants[i];
		const FPlant& Other = Plants[1 - i];
		const FVector Want = Place.TransformPosition(World[Foot[i]].GetTranslation());
		if (bFresh || (Mine.Shown - Want).SizeSquared() > FMath::Square(110.0 * Size))
		{
			Mine = FPlant();
			Mine.Shown = Want;
			Mine.ShownFace = Facing;
			continue;
		}

		FVector At = Want;
		double Face = Facing;
		if (Drive.bStand)
		{
			auto Begin = [&Mine, Size](double Far)
			{
				Mine.bSteps = true;
				Mine.Age = 0.f;
				Mine.Takes = static_cast<float>(FMath::GetMappedRangeValueClamped(FVector2D(8.0, 45.0), FVector2D(0.13, 0.19), Far / Size));
				Mine.From = Mine.Shown;
				Mine.FromFace = Mine.ShownFace;
			};
			if (!Mine.bHeld)
			{
				Mine.bHeld = true;
				Mine.bSteps = false;
				Mine.Spot = Mine.Shown;
				Mine.Face = Mine.ShownFace;
				Mine.Lift = Mine.Shown.Z - Want.Z;
				if (Mine.Lift > 2.5 * Size) { Begin(FVector::Dist2D(Mine.Shown, Want)); }      // it was in the air: sets it down
			}
			if (!Mine.bSteps)
			{
				const double Far = FVector::Dist2D(Mine.Spot, Want);
				const double Off = FMath::Abs(FMath::FindDeltaAngleDegrees(Mine.Face, Facing));
				const bool bMust = Far > 34.0 * Size || Off > 65.0;
				if (bMust || ((Far > 8.0 * Size || Off > 24.0) && !Other.bSteps)) { Begin(Far); }
			}
			if (Mine.bSteps)
			{
				Mine.Age += Seconds;
				const float Part01 = FMath::Min(Mine.Age / Mine.Takes, 1.f);
				const double Eased = Ease(Part01);
				const double Rise = FMath::Min(2.5 + FVector::Dist2D(Mine.From, Want) / Size * 0.14, 7.0) * Size;
				At = FMath::Lerp(Mine.From, Want, Eased);
				At.Z += FMath::Sin(UE_PI * Part01) * Rise;
				Face = Mine.FromFace + FMath::FindDeltaAngleDegrees(Mine.FromFace, Facing) * Eased;
				if (Part01 >= 1.f)
				{
					Mine.bSteps = false;
					Mine.Spot = Want;
					Mine.Face = Facing;
					Mine.Lift = 0.0;
				}
			}
			else
			{
				Mine.Lift *= FMath::Exp(-22.0 * Seconds);
				At = FVector(Mine.Spot.X, Mine.Spot.Y, Want.Z + Mine.Lift);
				Face = Mine.Face;
			}
		}
		else
		{
			const double Keep = FMath::Exp(-26.0 * Seconds);
			Mine.bHeld = false;
			Mine.bSteps = false;
			At = Want + Mine.Off * Keep;
			Face = Facing + Mine.Twist * Keep;
		}
		Mine.Off = At - Want;
		if (Mine.Off.SizeSquared() < FMath::Square(0.15 * Size)) { Mine.Off = FVector::ZeroVector; At = Want; }
		Mine.Shown = At;
		Mine.ShownFace = Face;
		Mine.Twist = FMath::FindDeltaAngleDegrees(Facing, Face);
		if (!Mine.Off.IsZero() || FMath::Abs(Mine.Twist) > 0.5)
		{
			Reach(i, Place.InverseTransformPosition(At), FMath::DegreesToRadians(FMath::Clamp(Mine.Twist, -80.0, 80.0)));
			bBent = true;
		}
	}
	if (bBent) { Compose(); }
}

void FGloamBodyProxy::Reach(int32 Side, const FVector& Goal, double Twist)
{
	const FVector Hip = World[Thigh[Side]].GetTranslation();
	const FVector Knee = World[Calf[Side]].GetTranslation();
	const FVector Ankle = World[Foot[Side]].GetTranslation();
	const double ThighLong = (Knee - Hip).Size(), ShinLong = (Ankle - Knee).Size();
	const FVector Was = (Ankle - Hip).GetSafeNormal();
	const FVector Now = (Goal - Hip).GetSafeNormal();
	if (ThighLong < 1.0 || ShinLong < 1.0 || Was.IsZero() || Now.IsZero()) { return; }
	const double Far = FMath::Clamp((Goal - Hip).Size(), FMath::Abs(ThighLong - ShinLong) + 0.5, ThighLong + ShinLong - 0.3);

	// The knee keeps pointing the way the clip has it.
	FVector Pole = FQuat::FindBetweenNormals(Was, Now).RotateVector(Knee - Hip);
	Pole = (Pole - Now * (Pole | Now)).GetSafeNormal(1.0e-3, FVector::ZeroVector);
	if (Pole.IsZero()) { Pole = (FVector::YAxisVector - Now * Now.Y).GetSafeNormal(); }
	const double Along = (ThighLong * ThighLong + Far * Far - ShinLong * ShinLong) / (2.0 * Far);
	const double Aside = FMath::Sqrt(FMath::Max(ThighLong * ThighLong - Along * Along, 0.0));
	const FVector NewKnee = Hip + Now * Along + Pole * Aside;
	const FVector NewAnkle = Hip + Now * Far;

	FTransform First = World[Thigh[Side]], Second = World[Calf[Side]], Third = World[Foot[Side]];
	First.SetRotation((FQuat::FindBetweenVectors(Knee - Hip, NewKnee - Hip) * First.GetRotation()).GetNormalized());
	Second.SetRotation((FQuat::FindBetweenVectors(Ankle - Knee, NewAnkle - NewKnee) * Second.GetRotation()).GetNormalized());
	Second.SetTranslation(NewKnee);
	Third.SetRotation((FQuat(FVector::UpVector, Twist) * Third.GetRotation()).GetNormalized());
	Third.SetTranslation(NewAnkle);
	Base[Thigh[Side]] = First.GetRelativeTransform(World[Parent[Thigh[Side]]]);
	Base[Calf[Side]] = Second.GetRelativeTransform(First);
	Base[Foot[Side]] = Third.GetRelativeTransform(Second);
}

// Every cloth bone is a stick whose free end is a weight on a spring. Robes are kept outside the legs by pushing them out
// along the way they face, never sideways, so no leg can end up on the wrong side.
void FGloamBodyProxy::Swing(float Seconds)
{
	using namespace GloamBodyAnimLocal;
	const FTransform& Place = GetComponentTransform();
	const double Size = FMath::Max(Place.GetScale3D().Z, 0.01);
	const double Floor = Place.GetLocation().Z + 1.5 * Size;
	const bool bTurned = Pelvis != INDEX_NONE && World[Pelvis].GetTranslation().Z < 40.0;    // lying, nothing hangs by the legs; sitting and kneeling it does

	struct FRod { FVector A; FVector B; double Radius; };
	TArray<FRod, TInlineAllocator<8>> Legs, Trunk;
	auto Rod = [this, &Place, Size](int32 A, int32 B, double Radius)
	{
		return FRod{ Place.TransformPosition(World[A].GetTranslation()), Place.TransformPosition(World[B].GetTranslation()), Radius * Size };
	};
	for (int32 i = 0; i < 2; ++i)
	{
		if (Thigh[i] == INDEX_NONE || Calf[i] == INDEX_NONE || Foot[i] == INDEX_NONE) { continue; }
		Legs.Add(Rod(Thigh[i], Calf[i], 11.5));
		Legs.Add(Rod(Calf[i], Foot[i], 7.5));
		if (Ball[i] != INDEX_NONE)
		{
			FRod Sole = Rod(Foot[i], Ball[i], 11.0);
			Sole.B += (Sole.B - Sole.A) * 0.35;                   // to the tip of the toes
			Legs.Add(Sole);
			FRod Back1 = Sole;                                    // a heel kicked up behind would come through the hem
			Back1.B = Place.TransformPosition(World[Foot[i]].TransformPosition(Heel[i]));
			Back1.Radius = 7.5 * Size;
			Legs.Add(Back1);
		}
	}
	if (Back[1] != INDEX_NONE && Back[4] != INDEX_NONE) { Trunk.Add(Rod(Back[1], Back[4], 13.0)); }
	if (Neck[0] != INDEX_NONE && Neck[2] != INDEX_NONE) { Trunk.Add(Rod(Neck[0], Neck[2], 8.0)); }

	const FVector Middle = Place.TransformPosition(World[Pelvis].GetTranslation());
	const int32 Rounds = Seconds > 0.f ? FMath::Clamp(FMath::CeilToInt(Seconds * 90.f), 1, 5) : 0;
	const double Slice = Rounds > 0 ? Seconds / Rounds : 0.0;
	for (FStrand& Strand : Strands)
	{
		const FClothRow& Row = *Strand.Row;
		const int32 Above = Parent[Strand.Bone];
		FTransform Mine = Base[Strand.Bone] * World[Above];
		const FVector Joint = Place.TransformPosition(Mine.GetTranslation());
		const FVector Rest = Place.TransformPosition(Mine.TransformPosition(Strand.End));
		const double Length = FMath::Max((Rest - Joint).Size(), 0.1);
		if (bFresh || (Joint - Strand.Joint).SizeSquared() > FMath::Square(220.0 * Size))
		{
			Strand.Now = Rest;
			Strand.Speed = FVector::ZeroVector;
			Strand.Joint = Joint;
			Strand.Rest = Rest;
			Strand.Away = FVector::ZeroVector;
		}
		FVector Tug = FVector::ZeroVector;
		for (const int32 Next : Strand.Beside) { if (Next != INDEX_NONE) { Tug += Strands[Next].Away * 0.3; } }
		FVector Out = Joint - Middle;
		Out.Z = 0.0;
		Out = Out.GetSafeNormal();
		const FVector Carried = Seconds > 0.f ? (Rest - Strand.Rest) / Seconds : FVector::ZeroVector;
		for (int32 Round = 1; Round <= Rounds; ++Round)
		{
			const double Part01 = static_cast<double>(Round) / Rounds;
			const FVector Hinge = FMath::Lerp(Strand.Joint, Joint, Part01);
			const FVector Goal = FMath::Lerp(Strand.Rest, Rest, Part01) + Tug;
			const FVector From = Strand.Now;
			Strand.Speed += ((Goal - From) * Row.Stiff + (Carried * Row.Drag - Strand.Speed) * Row.Damp
				- FVector(0.0, 0.0, Row.Weight * Size * (Drive.bAfloat ? -0.3 : 1.0))) * Slice;
			FVector Now = From + Strand.Speed * Slice;
			FVector Push = FVector::ZeroVector;
			if (Row.Guard == EGuard::Legs && !bTurned)
			{
				for (const FRod& Leg : Legs)
				{
					const FVector Near = FMath::ClosestPointOnSegment(Now, Leg.A, Leg.B);
					const FVector Off = Now - Near;
					const double Ahead = Off | Out;
					const double Aside = (Off - Out * Ahead).SizeSquared();
					// Wider than the leg is: the panels hang an eighth of a turn apart and must not let it out between them.
					const double Room = FMath::Square(Leg.Radius + Row.Thick * Size) - Aside * 0.35;
					if (Room > 0.0 && Ahead < FMath::Sqrt(Room))
					{
						const FVector Shove = Out * (FMath::Sqrt(Room) - Ahead);
						Now += Shove;
						Push += Shove;
					}
					// And the middle of the panel, or a knee or heel comes through between two joints.
					const FVector Half = FMath::Lerp(Hinge, Now, 0.6);
					const FVector HalfOff = Half - FMath::ClosestPointOnSegment(Half, Leg.A, Leg.B);
					const double HalfAhead = HalfOff | Out;
					const double HalfRoom = FMath::Square(Leg.Radius) - (HalfOff - Out * HalfAhead).SizeSquared() * 0.35;
					if (HalfRoom > 0.0 && HalfAhead < FMath::Sqrt(HalfRoom))
					{
						const FVector Shove = Out * FMath::Min(FMath::Sqrt(HalfRoom) - HalfAhead, 8.0 * Size);
						Now += Shove;
						Push += Shove;
					}
				}
			}
			else if (Row.Guard == EGuard::Body)
			{
				for (const FRod& Side : Trunk)
				{
					const FVector Off = Now - FMath::ClosestPointOnSegment(Now, Side.A, Side.B);
					const double Gap = Off.Size(), Room = Side.Radius + Row.Thick * Size;
					if (Gap < Room && Gap > 0.01) { Now += Off * ((Room - Gap) / Gap); }
				}
			}
			Now.Z = FMath::Max(Now.Z, Floor);

			// Same length, and not further from its place than the cloth allows.
			const FVector Straight = (Goal - Hinge).GetSafeNormal();
			FVector Along = (Now - Hinge).GetSafeNormal(UE_SMALL_NUMBER, Straight);
			const double Angle = FMath::Acos(FMath::Clamp(Along | Straight, -1.0, 1.0));
			const double Most = FMath::DegreesToRadians(Row.Most);
			if (Angle > Most) { Along = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(Straight, Along), Most / Angle).RotateVector(Straight); }
			Strand.Now = Hinge + Along * Length;
			// A leg moves the cloth but does not throw it, or a robe flaps like a flag at a run.
			Strand.Speed = ((Strand.Now - Push - From) / Slice).GetClampedToMaxSize(2500.0 * Size);
		}
		Strand.Joint = Joint;
		Strand.Rest = Rest;
		Strand.Away = Strand.Now - Rest;

		const FVector Was = Place.InverseTransformVectorNoScale(Rest - Joint).GetSafeNormal();
		const FVector Is = Place.InverseTransformVectorNoScale(Strand.Now - Joint).GetSafeNormal();
		if (!Was.IsNearlyZero() && !Is.IsNearlyZero())
		{
			Mine.SetRotation((FQuat::FindBetweenNormals(Was, Is) * Mine.GetRotation()).GetNormalized());
			Base[Strand.Bone] = Mine.GetRelativeTransform(World[Above]);
		}
		World[Strand.Bone] = Mine;
	}
	bFresh = false;
}

// ---------------------------------------------------------------- Decisions

FAnimInstanceProxy* UGloamBodyAnim::CreateAnimInstanceProxy() { return new FGloamBodyProxy(this); }
void UGloamBodyAnim::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) { delete InProxy; }

void UGloamBodyAnim::NativePostEvaluateAnimation()
{
	Super::NativePostEvaluateAnimation();
	FGloamBodyProxy& Mine = GetProxyOnGameThread<FGloamBodyProxy>();
	for (const FGloamBodyProxy::FStepSeen& Entry : Mine.Seen) { StepsDown.Add({ Entry.bRight, Entry.At }); }
	Mine.Seen.Reset();
}

// The package a clip lies in; empty when there is none of that name.
static FString GloamClipPackage(const FString& Text)
{
	static const TCHAR* const Folders[] =
	{
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed"), TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk"),
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog"), TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack"),
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump"), TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact"),
		TEXT("/Game/Bodies/Clips")
	};
	const bool bOurs = Text.StartsWith(TEXT("A_"));
	for (const TCHAR* Folder : Folders)
	{
		if (bOurs != (FCString::Strstr(Folder, TEXT("/Bodies/")) != nullptr)) { continue; }
		const FString Package = FString(Folder) / Text;
		if (FPackageName::DoesPackageExist(Package)) { return Package; }
	}
	return FString();
}

const UAnimSequence* UGloamBodyAnim::Find(const TCHAR* Name)
{
	const FString Text(Name);
	if (const TObjectPtr<UAnimSequence>* Known = Clips.Find(FName(Text))) { return Known->Get(); }
	const FString Package = GloamClipPackage(Text);
	UAnimSequence* Found = Package.IsEmpty() ? nullptr : LoadObject<UAnimSequence>(nullptr, *(Package + TEXT(".") + Text), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Found) { UE_LOG(LogGloam, Log, TEXT("Clip %s is missing"), Name); }
	Clips.Add(FName(Text), Found);
	return Found;
}

void UGloamBodyAnim::Needs(EGloamHands Which, FName BodyName, TArray<FString>& Packages)
{
	using namespace GloamBodyAnimLocal;
	const auto Want = [&Packages](const FString& Clip)
	{
		const FString Package = GloamClipPackage(Clip);
		if (!Package.IsEmpty()) { Packages.AddUnique(Package); }
	};
	const EGloamHands Now = Which < EGloamHands::Count ? Which : EGloamHands::Free;
	Want(TEXT("MM_Idle"));
	Want(HandsRows[static_cast<int32>(Now)].Stance);
	if (const FVigilMotion* Motion = MotionFor(Now, BodyName))
	{
		Want(Motion->Stance);
		for (const FGloamActRow& Entry : Motion->Attacks) { Want(Entry.Clip); }
	}
	for (const FWay& Way : Ways)
	{
		Want(FString(TEXT("MF_Unarmed_Walk_")) + Way.Ending);
		Want(FString(TEXT("MF_Unarmed_Jog_")) + Way.Ending);
	}
	for (const FGloamActRow& Entry : HeroBindings(BodyName)) { if (Entry.Hands == Now) { Want(Entry.Clip); } }
	for (const FGloamActRow& Entry : Rows) { if (Entry.Hands == Now || Entry.Hands == EGloamHands::Count) { Want(Entry.Clip); } }
}

bool UGloamBodyAnim::SetHands(EGloamHands Now, FName BodyName)
{
	using namespace GloamBodyAnimLocal;
	if (Now >= EGloamHands::Count) { Now = EGloamHands::Free; }
	if (Hands == Now && StyleMesh == BodyName && Drive.Stance) { return true; }
	const UAnimSequence* Idle = Find(TEXT("MM_Idle"));
	const FHandsRow& Row = HandsRows[static_cast<int32>(Now)];
	const FVigilMotion* Motion = MotionFor(Now, BodyName);
	const UAnimSequence* Wanted = Motion ? Find(Motion->Stance) : nullptr;
	if (!Wanted) { Wanted = Find(Row.Stance); }
	Drive.Stance = Wanted ? Wanted : Idle;
	for (int32 i = 0; i < 8; ++i)
	{
		Drive.Walk[i] = Find(*(FString(TEXT("MF_Unarmed_Walk_")) + Ways[i].Ending));
		Drive.Jog[i] = Find(*(FString(TEXT("MF_Unarmed_Jog_")) + Ways[i].Ending));
	}
	if (!Drive.Stance || !Drive.Walk[0] || !Drive.Jog[0]) { return false; }
	for (int32 i = 1; i < 8; ++i)
	{
		if (!Drive.Walk[i]) { Drive.Walk[i] = Drive.Walk[0]; }
		if (!Drive.Jog[i]) { Drive.Jog[i] = Drive.Jog[0]; }
	}
	// A hand raised in a key or staff fidget must return to the handle
	// when a two-handed weapon replaces it. Keep real attacks intact.
	if (Hands != Now || StyleMesh != BodyName)
	{
		FadeIdle(Drive, .12f);
		RestTime = 0.f;
	}
	Hands = Now;
	StyleMesh = BodyName;
	Drive.SwaySpine = Row.Spine;
	Drive.SwayLeft = Row.Left;
	Drive.SwayRight = Row.Right;

	// Preload each act before combat.
	if (Motion)
	{
		for (const FGloamActRow& Entry : Motion->Attacks) { Find(Entry.Clip); }
	}
	for (const FGloamActRow& Entry : HeroBindings(BodyName)) { if (Entry.Hands == Now) { Find(Entry.Clip); } }
	for (const FGloamActRow& Entry : Rows) { if (Entry.Hands == Now || Entry.Hands == EGloamHands::Count) { Find(Entry.Clip); } }
	return true;
}

bool UGloamBodyAnim::IsBusy() const
{
	return Drive.Layers.ContainsByPredicate([](const FGloamBodyLayer& Layer) { return !Layer.bLeaving && !Layer.bIdle; });
}

bool UGloamBodyAnim::IsWhole() const
{
	return Drive.Layers.ContainsByPredicate([](const FGloamBodyLayer& Layer) { return !Layer.bLeaving && (Layer.Row->Flags & GBF_Whole) != 0; });
}

EGloamAct UGloamBodyAnim::Doing() const
{
	for (int32 i = Drive.Layers.Num() - 1; i >= 0; --i)
	{
		if (!Drive.Layers[i].bLeaving && !Drive.Layers[i].bIdle) { return Drive.Layers[i].Act; }
	}
	return EGloamAct::None;
}

float UGloamBodyAnim::DrawFraction() const
{
	if (Hands != EGloamHands::Bow) { return -1.f; }
	for (const FGloamBodyLayer& Layer : Drive.Layers)
	{
		const bool bDraws = Layer.Act == EGloamAct::Shoot || Layer.Act == EGloamAct::Volley || Layer.Act == EGloamAct::CastUp
			|| Layer.Act == EGloamAct::CastOne || Layer.Act == EGloamAct::CastBoth || Layer.Act == EGloamAct::Thrust;
		if (!bDraws || Layer.bLeaving || Layer.Age >= Layer.Seconds * Layer.Strike || !Layer.Clip || Layer.Row->Hands != EGloamHands::Bow)
		{
			continue;
		}
		// Match the authored moment of full draw regardless of attack speed.
		const float Peak = FMath::Max(.001f, Layer.Clip->GetPlayLength() * Layer.Row->Wind);
		return Layer.Weight * FMath::SmoothStep(.50f, .90f, Layer.ClipTime / Peak);
	}
	return -1.f;
}

void UGloamBodyAnim::Leave(float Seconds)
{
	const float Long = FMath::Max(Seconds, 0.01f);
	for (FGloamBodyLayer& Layer : Drive.Layers) { GloamBodyAnimLocal::FadeLayer(Layer, Long); }
}

bool UGloamBodyAnim::Start(EGloamAct What, float Seconds, float Strike)
{
	using namespace GloamBodyAnimLocal;
	TArray<const FGloamActRow*, TInlineAllocator<4>> Fits;
	if (const FVigilMotion* Motion = MotionFor(Hands, StyleMesh))
	{
		for (const FGloamActRow& Entry : Motion->Attacks)
		{
			if (Entry.Act == What && Find(Entry.Clip)) { Fits.Add(&Entry); }
		}
	}
	if (Fits.IsEmpty())
	{
		for (const FGloamActRow& Entry : HeroBindings(StyleMesh))
		{
			if (Entry.Hands == Hands && Entry.Act == What && Find(Entry.Clip)) { Fits.Add(&Entry); }
		}
	}
	for (int32 Pass = 0; Pass < 2 && Fits.IsEmpty(); ++Pass)
	{
		const EGloamHands Wanted = Pass == 0 ? Hands : EGloamHands::Count;
		for (const FGloamActRow& Row : Rows) { if (Row.Hands == Wanted && Row.Act == What && Find(Row.Clip)) { Fits.Add(&Row); } }
	}
	if (Fits.IsEmpty()) { return false; }
	// Where there is a running and a short form, the time asked for says which.
	const uint8 Runs = Seconds > LoopFrom ? GBF_Loop : GBF_None;
	if (Fits.ContainsByPredicate([Runs](const FGloamActRow* Row) { return (Row->Flags & GBF_Loop) == Runs; }))
	{
		Fits.RemoveAll([Runs](const FGloamActRow* Row) { return (Row->Flags & GBF_Loop) != Runs; });
	}
	const FGloamActRow* Row = Fits[Fits.Num() == 1 ? 0 : (++LastPick + FMath::Rand() % (Fits.Num() - 1)) % Fits.Num()];
	FGloamBodyLayer Fresh;
	Fresh.Row = Row;
	Fresh.Clip = Find(Row->Clip);
	Fresh.Act = What;
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("GloamTraceFitting")) && !HeroBindings(StyleMesh).IsEmpty())
	{
		UE_LOG(LogGloam, Display, TEXT("STUDIO ACT hero %s hands %d act %s clip %s"),
			*StyleMesh.ToString(), static_cast<int32>(Hands),
			*StaticEnum<EGloamAct>()->GetNameStringByValue(static_cast<int64>(What)), Row->Clip);
	}
#endif
	if (What == EGloamAct::Fall) { LastFall = Row; }
	else if (What == EGloamAct::Rise && LastFall) { Fresh.Clip = Find(LastFall->Clip); }       // gets up from the side it lies on
	Fresh.Seconds = FMath::Max(Seconds, 0.05f);
	Fresh.Strike = FMath::Clamp(Strike, 0.02f, 0.95f);
	const float Lead = Fresh.Seconds * Fresh.Strike;
	Fresh.FadeIn = What == EGloamAct::Rise ? 0.02f : FMath::Clamp(Lead * 0.6f, 0.03f, 0.12f);
	const bool bWhole = (Row->Flags & GBF_Whole) != 0;
	const bool bUnder = (Row->Flags & GBF_Under) != 0;
	if (bUnder) { Fresh.FadeIn = 0.35f; }
	// Acts of the upper body fade after their time, see StepLayers; those that use the legs must be done when it is up.
	Fresh.FadeOut = (Row->Flags & GBF_Hold) != 0 || !bWhole ? 0.f : FMath::Clamp((Fresh.Seconds - Lead) * 0.5f, 0.04f, bUnder ? 0.35f : 0.2f);

	// A spin that follows a spin goes on turning, it does not start over.
	const bool bSpins = (Row->Flags & (GBF_Spin | GBF_Loop)) == (GBF_Spin | GBF_Loop);
	const bool bGoesOn = Drive.Layers.ContainsByPredicate([Row](const FGloamBodyLayer& Layer) { return Layer.Row == Row; });
	if (bSpins && bGoesOn)
	{
		Drive.Layers.RemoveAll([Row](const FGloamBodyLayer& Layer) { return Layer.Row == Row; });
		Fresh.FadeIn = 0.001f;
	}
	// What it covers goes slower than it comes, so that one cut flows into the next instead of dipping into the stance between.
	const bool bCovers = (Row->Flags & GBF_Soft) == 0;
	TArray<FGloamBodyLayer, TInlineAllocator<2>> Kept;
	if (!bWhole)
	{
		for (int32 i = Drive.Layers.Num() - 1; i >= 0; --i)
		{
			if ((Drive.Layers[i].Row->Flags & GBF_Under) != 0 && !Drive.Layers[i].bLeaving)
			{
				Kept.Insert(Drive.Layers[i], 0);
				Drive.Layers.RemoveAt(i);
			}
		}
	}
	Leave(FMath::Max(Fresh.FadeIn * (bCovers ? 1.8f : 1.f), 0.06f));
	while (Drive.Layers.Num() + Kept.Num() >= 4 && !Drive.Layers.IsEmpty()) { Drive.Layers.RemoveAt(0); }
	Drive.Layers.Insert(Kept.GetData(), Kept.Num(), 0);
	Drive.Layers.Add(Fresh);
	RestTime = 0.f;
	return true;
}

void UGloamBodyAnim::Forget()
{
	bForget = true;
	bFootYawSet = false;
}

void UGloamBodyAnim::StepLayers(float DeltaTime, const FVector& Local)
{
	using namespace GloamBodyAnimLocal;
	for (int32 i = Drive.Layers.Num() - 1; i >= 0; --i)
	{
		FGloamBodyLayer& Layer = Drive.Layers[i];
		const uint8 Flags = Layer.Row->Flags;
		Layer.Age += DeltaTime;
		if (Layer.bLeaving) { Layer.Leaving -= DeltaTime; }
		const bool bWhole = (Flags & GBF_Whole) != 0;
		const bool bOver = (Flags & GBF_Hold) == 0 && Layer.Age >= Layer.Seconds;
		if (bOver && !bWhole && !Layer.bLeaving)
		{
			Layer.bLeaving = true;
			Layer.LeaveWhole = TailSeconds;
			Layer.Leaving = TailSeconds;
		}
		if ((bOver && bWhole) || (Layer.bLeaving && Layer.Leaving <= 0.f))
		{
			Drive.Layers.RemoveAt(i);
			continue;
		}

		// Clip and blow meet at Strike: a slow gathering, a short hard blow, then what is left of the time to recover.
		const float Length = Layer.Clip->GetPlayLength();
		const float Lead = Layer.Seconds * Layer.Strike;
		const float Fast = FMath::Min(Lead * 0.55f, 0.15f);
		const float Wind = Layer.Row->Wind, Blow = Layer.Row->Blow;
		const float First = Lead < 0.16f ? Wind * (1.f - Lead / 0.16f) * 0.7f : 0.f;
		float Share;
		if (Layer.Age < Lead - Fast) { Share = FMath::Lerp(First, Wind, FMath::Sin(Layer.Age / (Lead - Fast) * UE_HALF_PI)); }
		else if (Layer.Age < Lead) { Share = FMath::Lerp(Wind, Blow, (Layer.Age - Lead + Fast) / Fast); }
		else
		{
			Share = FMath::Lerp(Blow, 1.f, FMath::Min((Layer.Age - Lead) / FMath::Max(Layer.Seconds - Lead, 0.01f), 1.f));
			// A quick act does not whip back; whatever comes next, or the tail, takes over from its follow-through.
			if (!bWhole) { Share = FMath::Min(Share, Blow + (Layer.Age - Lead) * TailRate / FMath::Max(Length, 0.1f)); }
		}
		if ((Flags & GBF_Back) != 0) { Share = 1.f - Ease(Layer.Age / Layer.Seconds); }
		Layer.ClipTime = (Flags & GBF_Loop) != 0 ? FMath::Fmod(Layer.Age, Length) : FMath::Clamp(Share, 0.f, 1.f) * Length;

		Layer.Weight = Ease(Layer.Age / FMath::Max(Layer.FadeIn, 0.001f));
		if (Layer.FadeOut > 0.f) { Layer.Weight *= Ease((Layer.Seconds - Layer.Age) / Layer.FadeOut); }
		if ((Flags & GBF_Soft) != 0) { Layer.Weight *= 0.75f; }
		if (Layer.bLeaving) { Layer.Weight *= Ease(Layer.Leaving / Layer.LeaveWhole); }

		if ((Flags & GBF_Face) != 0)
		{
			// The dash starts moving a frame or two after it is asked for.
			if (!Layer.bWaySet && Local.SizeSquared2D() > FMath::Square(150.0))
			{
				Layer.bWaySet = true;
				Layer.Way = static_cast<float>(FMath::Atan2(-Local.X, Local.Y));
			}
			Layer.Turn = Layer.Way;
		}
		else if ((Flags & GBF_Spin) != 0)
		{
			if ((Flags & GBF_Loop) != 0)
			{
				const float Turns = FMath::Max(1.f, FMath::RoundToFloat(Layer.Seconds / SpinSeconds));
				Layer.Turn = -UE_TWO_PI * Turns * FMath::Min(Layer.Age / Layer.Seconds, 1.f);
			}
			else
			{
				const float Begin = Lead - Fast;
				Layer.Turn = -UE_TWO_PI * Ease((Layer.Age - Begin) / FMath::Max(Layer.Seconds * 0.9f - Begin, 0.05f));
			}
			Layer.Turn = FMath::Fmod(Layer.Turn, UE_TWO_PI);
		}
	}
}

// After a while of nothing it shifts its feet, looks about, tries the string or turns a knife over.
void UGloamBodyAnim::StepIdle(float DeltaTime, float Going)
{
	if (Going > 15.f || Drive.bStill || Drive.Layers.ContainsByPredicate([](const FGloamBodyLayer& Layer) { return !Layer.bIdle; }))
	{
		RestTime = 0.f;
		if (Going > 15.f) { GloamBodyAnimLocal::FadeIdle(Drive, .15f); }
		return;
	}
	RestTime += DeltaTime;
	if (RestTime < RestUntil || !Drive.Layers.IsEmpty()) { return; }
	const bool bKnowsHow = Hands == EGloamHands::Staff || Hands == EGloamHands::Maul || Hands == EGloamHands::Bow || Hands == EGloamHands::Knives
		|| Hands == EGloamHands::Tool || Hands == EGloamHands::Free;       // nobody scratches his ear with a barrel in his arms
	if (bKnowsHow && Start(EGloamAct::Fidget, 3.f, 0.3f)) { Drive.Layers.Last().bIdle = true; }
	RestTime = 0.f;
	RestUntil = FMath::FRandRange(9.f, 16.f);
}

void UGloamBodyAnim::StepLook(float DeltaTime, const FTransform& Place, double Size)
{
	float WantYaw = 0.f, WantDown = 0.f;
	if (bLooking)
	{
		const FVector Way = Place.InverseTransformVectorNoScale(LookWhere - Place.TransformPosition(FVector(0.0, 0.0, 160.0))) / Size;
		const float Yaw = static_cast<float>(FMath::Atan2(-Way.X, Way.Y));
		const float Limit = bLookBack ? 1.75f : 2.05f;                     // two limits, so that nobody shakes his head at the edge
		bLookBack = FMath::Abs(Yaw) > Limit || Way.SizeSquared2D() < 100.0;
		if (!bLookBack)
		{
			WantYaw = FMath::Clamp(Yaw, -1.35f, 1.35f);
			WantDown = FMath::Clamp(static_cast<float>(FMath::Atan2(-Way.Z, Way.Size2D())), -0.5f, 0.6f);
		}
	}
	Drive.LookYaw = FMath::FInterpTo(Drive.LookYaw, WantYaw, DeltaTime, 5.f);
	Drive.LookPitch = FMath::FInterpTo(Drive.LookPitch, WantDown, DeltaTime, 5.f);
}

void UGloamBodyAnim::Step(float DeltaTime, const FVector& Velocity, const FVector& Aim, float Pace)
{
	using namespace GloamBodyAnimLocal;
	const USkeletalMeshComponent* Body = GetSkelMeshComponent();
	if (!Body || DeltaTime <= 0.f) { return; }
	const FTransform& Place = Body->GetComponentTransform();
	const double Size = FMath::Max(Place.GetScale3D().Z, 0.01);
	Drive.bStill = Pace < FrozenPace || FrozenLeft > 0.f;
	Drive.bAfloat = GloamSunk::IsUnder(Place.GetLocation());
	float Live = Pace < FrozenPace ? DeltaTime * Pace : DeltaTime;
	if (FrozenLeft > 0.f)
	{
		FrozenLeft -= DeltaTime;
		FrozenOwed = FMath::Min(FrozenOwed + DeltaTime, 0.2f);
		Live = 0.f;
	}
	else if (FrozenOwed > 0.f)
	{
		const float Back1 = FMath::Min(FrozenOwed, DeltaTime * 0.6f);      // else the clip would lag behind the blow it shows
		FrozenOwed -= Back1;
		Live += Back1;
	}

	// The figure faces +Y in its own space and has its right hand at -X.
	FVector Local = Place.InverseTransformVectorNoScale(Velocity) / Size;
	Local.Z = 0.0;
	StepLayers(Live, Local);
	const bool bStood = Drive.Moving < 0.15f;
	Speed = FMath::VInterpTo(Speed, Local, Live, 24.f);
	SlowSpeed = FMath::VInterpTo(SlowSpeed, Speed, Live, 7.f);
	const float Going = static_cast<float>(Speed.Size2D());
	StepIdle(Live, Going);
	Drive.bStand = Going <= StandBelow && !IsBusy() && FMath::Abs(Velocity.Z) < 80.0;

	// Turning on the spot: chest first, hips after it; the feet follow by steps of their own, see PlantFeet.
	const double Facing = Place.Rotator().Yaw;
	if (!bFootYawSet) { FootYaw = Facing; bFootYawSet = true; }
	double Lag = FMath::FindDeltaAngleDegrees(Facing, FootYaw);
	Lag = FMath::FInterpTo(Lag, 0.0, static_cast<double>(Live), Going > 40.f || IsWhole() ? 14.0 : 9.0);
	Lag = FMath::Clamp(Lag, -50.0, 50.0);
	FootYaw = Facing + Lag;
	Drive.LegTurn = static_cast<float>(FMath::DegreesToRadians(Lag));

	// Below a brisk walk the steps get shorter by mixing the walk with the stance.
	const float Step01 = Going > StandBelow ? FMath::Clamp(Going / 230.f, 0.55f, 1.f) : 0.f;
	Drive.Moving = FMath::FInterpTo(Drive.Moving, Step01, Live, 17.f);
	// The first stride swings the foot that lies on the side it goes to. A whole phase is where the left foot comes down.
	if (bStood && Step01 > 0.f) { Drive.Phase = Speed.X > 0.35 * Going ? 0.5f : 0.f; }
	Drive.JogMix = Ease((Going - WalkBelow) / (JogAbove - WalkBelow));
	if (Going > StandBelow)
	{
		const float Eighth = FMath::Fmod(static_cast<float>(FMath::Atan2(-Speed.X, Speed.Y)) / UE_TWO_PI * 8.f + 8.f, 8.f);
		Drive.DirA = FMath::Clamp(FMath::FloorToInt(Eighth), 0, 7);
		Drive.DirB = (Drive.DirA + 1) % 8;
		Drive.DirMix = Ease(Eighth - static_cast<float>(Drive.DirA));
	}
	const FWay& WayA = Ways[Drive.DirA];
	const FWay& WayB = Ways[Drive.DirB];
	const float Walk = FMath::Lerp(WayA.WalkReach, WayB.WalkReach, Drive.DirMix) * FMath::Max(Step01, 0.4f);
	const float Jog = FMath::Lerp(WayA.JogReach, WayB.JogReach, Drive.DirMix);
	const float Reach = FMath::Max(FMath::Lerp(Walk, Jog, Drive.JogMix), 40.f);
	const float Rate = Going > StandBelow ? FMath::Min(Going / Reach, 3.2f) : 0.f;
	Drive.Phase = FMath::Fmod(Drive.Phase + Rate * Live, 6.f);       // six fits clips of two and of three strides

	// A lean into the way it goes: ahead is about -X, to the right about -Y.
	// Setting off it leans in further, stopping it leans back, and in a turn it leans to the inside.
	const FVector Pull = Speed * (0.10 / 550.0) + (Speed - SlowSpeed) * (0.17 / 550.0);
	Drive.Lean = FVector(-Pull.Y, Pull.X, 0.0).GetClampedToMaxSize(0.24);

	Drive.StanceTime = FMath::Fmod(Drive.StanceTime + Live * FMath::Clamp(Pace, 0.f, 1.4f), Drive.Stance ? FMath::Max(Drive.Stance->GetPlayLength(), 0.1f) : 1.f);

	const FVector Look = Place.InverseTransformVectorNoScale(Aim);
	const bool bLooks = Aim.SizeSquared() > 0.01;
	const float WantYaw = bLooks ? FMath::Clamp(static_cast<float>(FMath::Atan2(-Look.X, Look.Y)), -1.2f, 1.2f) : 0.f;
	const float WantDown = bLooks ? FMath::Clamp(static_cast<float>(-Look.Z / FMath::Max(Look.Size(), 0.01)), -0.5f, 0.5f) : 0.f;
	Drive.AimYaw = FMath::FInterpTo(Drive.AimYaw, WantYaw, Live, 12.f);
	Drive.AimPitch = FMath::FInterpTo(Drive.AimPitch, WantDown, Live, 8.f);
	StepLook(Live, Place, Size);

	// The jolt is a spring of its own.
	const float Slice = FMath::Min(Live, 0.033f);
	JoltSpeed += (Drive.Jolt * -260.0 - JoltSpeed * 17.0) * Slice;
	Drive.Jolt += JoltSpeed * Slice;
	Drive.Jolt = Drive.Jolt.ClampAxes(-0.6, 0.6);
}

// ---------------------------------------------------------------- Tests

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBodyActsTest, "Gloamdelve.Bodies.Acts",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

// Whatever is held, every act finds a clip, and every clip that a row names has been imported.
bool FGloamBodyActsTest::RunTest(const FString& Parameters)
{
	using namespace GloamBodyAnimLocal;
	{
		FGloamBodyDrive State;
		State.Layers.SetNum(3);
		State.Layers[0].bIdle = true;
		State.Layers[1].bIdle = true;
		State.Layers[1].bLeaving = true;
		State.Layers[1].LeaveWhole = .30f;
		State.Layers[1].Leaving = .15f;
		State.Layers[2].Act = EGloamAct::SwingA;
		FadeIdle(State, .12f);
		TestTrue(TEXT("Grip change fades the old idle"), State.Layers[0].bLeaving && State.Layers[0].Leaving == .12f);
		TestTrue(TEXT("Grip change preserves the outgoing weight"), FMath::IsNearlyEqual(State.Layers[1].Leaving / State.Layers[1].LeaveWhole, .5f));
		TestFalse(TEXT("Grip change leaves the swing intact"), State.Layers[2].bLeaving);
	}
	const UEnum* Names = StaticEnum<EGloamAct>();
	for (int32 What = static_cast<int32>(EGloamAct::None) + 1; What < static_cast<int32>(EGloamAct::Count); ++What)
	{
		for (int32 With = 0; With < static_cast<int32>(EGloamHands::Count); ++With)
		{
			bool bFits = false;
			for (const FGloamActRow& Row : Rows)
			{
				bFits |= static_cast<int32>(Row.Act) == What && (Row.Hands == EGloamHands::Count || static_cast<int32>(Row.Hands) == With);
			}
			TestTrue(FString::Printf(TEXT("%s has a clip for hands %d"), *Names->GetNameStringByValue(What), With), bFits);
		}
	}
	TSet<FString> Ours;
	TSet<FName> Bodies;
	for (const FVigilMotion& Motion : HeroMotions())
	{
		Bodies.Add(Motion.Body);
		Ours.Add(Motion.Stance);
		TestTrue(TEXT("Motion matches hero and grip"), MotionFor(Motion.Hands, Motion.Body) == &Motion);
		TestNull(TEXT("No two-handed attack with empty hands"), MotionFor(EGloamHands::Free, Motion.Body));
		TArray<FString> Preload;
		UGloamBodyAnim::Needs(Motion.Hands, Motion.Body, Preload);
		TestTrue(TEXT("Hero stance preloads"), Preload.Contains(GloamClipPackage(Motion.Stance)));
		TSet<EGloamAct> Acts;
		for (const FGloamActRow& Entry : Motion.Attacks)
		{
			Ours.Add(Entry.Clip);
			Acts.Add(Entry.Act);
			TestTrue(TEXT("Attack suits the grip"), Entry.Hands == Motion.Hands);
			TestTrue(TEXT("Hero attack preloads"), Preload.Contains(GloamClipPackage(Entry.Clip)));
			TestTrue(TEXT("Wind leads impact"), Entry.Wind > 0.f && Entry.Wind < Entry.Blow && Entry.Blow < 1.f);
		}
		TestEqual(TEXT("Three personal combat actions"), Acts.Num(), 3);
	}
	TestEqual(TEXT("One personal profile for every hero"), Bodies.Num(), GloamCount<EGloamHeroClass>());
	TestEqual(TEXT("Distinct stances and attacks"), Ours.Num(), 4 * GloamCount<EGloamHeroClass>());
	TestTrue(TEXT("The alternate hero fits are never applied to a townsperson"), HeroBindings(FName(TEXT("SK_Wenna"))).IsEmpty());
	TestTrue(TEXT("An unassigned body uses the original rows"), HeroBindings(NAME_None).IsEmpty());
	TSet<FString> NewClips;
	TSet<EGloamHands> FittedHands;
	const FName Borrower(TEXT("SK_Clockwright"));
	bool bMaulBuild = false;
	bool bGunShoot = false;
	for (const FGloamActRow& Entry : HeroBindings(Borrower))
	{
		FittedHands.Add(Entry.Hands);
		TestTrue(TEXT("Fitted gesture has a wind-up and impact"), Entry.Wind >= 0.f && Entry.Wind < Entry.Blow && Entry.Blow < 1.f);
		const FGloamActRow* Original = nullptr;
		for (const FGloamActRow& Candidate : Rows)
		{
			if (Candidate.Act != Entry.Act) { continue; }
			if (Candidate.Hands == Entry.Hands) { Original = &Candidate; break; }
			if (Candidate.Hands == EGloamHands::Count) { Original = &Candidate; }
		}
		TestTrue(TEXT("Weapon changes preserve loop, spin, movement and body flags"), Original && Original->Flags == Entry.Flags);
		if (FString(Entry.Clip).StartsWith(TEXT("A_Grip_"))) { NewClips.Add(Entry.Clip); }
		Ours.Add(Entry.Clip);
		bMaulBuild |= Entry.Hands == EHold::Maul && Entry.Act == EDo::Build && FCString::Strcmp(Entry.Clip, TEXT("A_Grip_Maul_Slam")) == 0;
		bGunShoot |= Entry.Hands == EHold::Gun && Entry.Act == EDo::Shoot && FCString::Strcmp(Entry.Clip, TEXT("A_Grip_Gun_Shoot")) == 0;
	}
	TestTrue(TEXT("A builder wielding a maul uses the hammer grip"), bMaulBuild);
	TestTrue(TEXT("A firearm keeps the stock clear and the barrel aimed"), bGunShoot);
	TestEqual(TEXT("Seven fitted grip families"), FittedHands.Num(), 7);
	TestEqual(TEXT("All fitted combat clips are reachable"), NewClips.Num(), 27);

	// Interchange may recreate the temporary FBX skeleton from the first
	// key on animation-only imports. Prove the resulting animation uses
	// the actual shared skeleton and still reproduces the authored poses.
	struct FGripProof
	{
		const TCHAR* Clip;
		int32 LastFrame;
		float Lengths[5][4];
	};
	static constexpr FGripProof Checks[] =
	{
#include "Hero/GloamGripProof.inl"
	};
	const USkeleton* SharedSkeleton = LoadObject<USkeleton>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin"));
	if (!TestNotNull(TEXT("The common character skeleton is available"), SharedSkeleton)) { return false; }
	const FReferenceSkeleton& Reference = SharedSkeleton->GetReferenceSkeleton();
	const FName Landmarks[] = { TEXT("hand_l"), TEXT("hand_r"), TEXT("head"), TEXT("foot_l"), TEXT("foot_r") };
	int32 Indices[UE_ARRAY_COUNT(Landmarks)];
	for (int32 J = 0; J < 5; ++J)
	{
		Indices[J] = Reference.FindBoneIndex(Landmarks[J]);
		if (!TestTrue(TEXT("The shared skeleton contains the measured bones"), Indices[J] != INDEX_NONE)) { return false; }
	}
	double WorstGap = 0.;
	TSet<FString> Verified;
	for (const FGripProof& Check : Checks)
	{
		const FString Path = FString::Printf(TEXT("/Game/Bodies/Clips/%s.%s"), Check.Clip, Check.Clip);
		const UAnimSequence* Sequence = LoadObject<UAnimSequence>(nullptr, *Path);
		if (!TestNotNull(Check.Clip, Sequence)) { continue; }
		if (!TestTrue(FString::Printf(TEXT("%s uses the existing skeleton"), Check.Clip), Sequence->GetSkeleton() == SharedSkeleton)) { continue; }
		Verified.Add(Check.Clip);
		TestTrue(FString::Printf(TEXT("%s keeps the 60 Hz duration"), Check.Clip),
			FMath::Abs(Sequence->GetPlayLength() - Check.LastFrame / 60.f) < .001f);
		for (int32 Sample = 0; Sample < 5; ++Sample)
		{
			const int32 Frame = Check.LastFrame * Sample / 4;
			const FAnimExtractContext Moment(Frame / 60., false, {}, false);
			FVector Points[UE_ARRAY_COUNT(Landmarks)];
			for (int32 J = 0; J < 5; ++J)
			{
				FTransform Pose = FTransform::Identity;
				for (int32 Bone = Indices[J]; Bone != INDEX_NONE; Bone = Reference.GetParentIndex(Bone))
				{
					FTransform Local = Reference.GetRefBonePose()[Bone];
					Sequence->GetBoneTransform(Local, FSkeletonPoseBoneIndex(Bone), Moment, false);
					Pose = Pose * Local;
				}
				Points[J] = Pose.GetTranslation();
			}
			const double Measured[] = { FVector::Dist(Points[0], Points[1]), FVector::Dist(Points[0], Points[2]),
				FVector::Dist(Points[1], Points[2]), FVector::Dist(Points[3], Points[4]) };
			for (int32 J = 0; J < 4; ++J)
			{
				// The dimensions are invariant under the FBX axis conversion.
				const double Gap = FMath::Abs(Measured[J] - Check.Lengths[Sample][J]);
				WorstGap = FMath::Max(WorstGap, Gap);
				TestTrue(FString::Printf(TEXT("%s frame %d span %d matches Blender within 1 cm (gap %.3f)"),
					Check.Clip, Frame, J, Gap), FMath::IsFinite(Gap) && Gap < 1.);
			}
		}
	}
	TestEqual(TEXT("A pose reference for each fitted clip"), Verified.Num(), NewClips.Num());
	for (const FString& Name : NewClips) { TestTrue(Name + TEXT(" was sampled"), Verified.Contains(Name)); }
	AddInfo(FString::Printf(TEXT("Compared %d fitted animations to Blender, worst span difference %.4f cm"), Verified.Num(), WorstGap));
	for (const EGloamHands Grip : FittedHands)
	{
		TArray<FString> Preload;
		UGloamBodyAnim::Needs(Grip, Borrower, Preload);
		for (const FGloamActRow& Entry : HeroBindings(Borrower))
		{
			if (Entry.Hands != Grip) { continue; }
			TestTrue(TEXT("Changing weapon preloads its fitted actions"), Preload.Contains(GloamClipPackage(Entry.Clip)));
		}
	}
	for (const FGloamActRow& Row : Rows)
	{
		TestTrue(FString::Printf(TEXT("%s winds up before it strikes"), Row.Clip), Row.Wind >= 0.f && Row.Wind < Row.Blow && Row.Blow < 1.f);
		if (FString(Row.Clip).StartsWith(TEXT("A_"))) { Ours.Add(Row.Clip); }
	}
	for (const FHandsRow& Row : HandsRows) { if (FString(Row.Stance).StartsWith(TEXT("A_"))) { Ours.Add(Row.Stance); } }
	for (const FString& Clip : Ours) { TestTrue(FString::Printf(TEXT("Clip %s is there"), *Clip), FPackageName::DoesPackageExist(TEXT("/Game/Bodies/Clips/") + Clip)); }
	return true;
}
#endif
