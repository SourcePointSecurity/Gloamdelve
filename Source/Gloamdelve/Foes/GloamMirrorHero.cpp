#include "GloamMirrorHero.h"

#include "GloamBody.h"
#include "GloamBrain.h"
#include "GloamStrikeTravel.h"
#include "GloamWarningClock.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Rules/GloamHdProps.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

#define LOCTEXT_NAMESPACE "Gloam"

namespace GloamMirrorHeroLocal
{
	enum class EShape : uint8 { Shots, Line, AroundSelf, UnderHero, Rush, Swing, Rain };

	struct FMirrorMove
	{
		EShape Shape = EShape::Shots;
		EGloamElement Element = EGloamElement::Force;
		EGloamAct Act = EGloamAct::CastOne;
		float Windup = 0.6f;
		float Near = 0.f;                       // used from this distance
		float Far = 800.f;                      // up to this one
		float Size = 100.f;                     // radius of a circle, half width of a line, speed of a shot
		float Length = 0.f;                     // of a line or a rush
		float Share = 1.f;                      // of its damage, for each blow
		int32 Count = 1;
		float Cooldown = 4.f;
		const TCHAR* Mesh = nullptr;            // what flies; null: a dart
	};

	constexpr float MirrorHealth = 420.f;             // of a mirror on floor 1
	constexpr float MirrorDamage = 15.f;
	constexpr float MirrorSpeed = 430.f;
	constexpr float BodyRadius = 34.f;
	constexpr float BodyHalf = 90.f;
	constexpr float SwingAhead = 85.f;
	constexpr float DropGap = 0.16f;
	constexpr float StepSeconds = 0.26f;
	constexpr float StepSpeed = 900.f;

	// The first ten classes have their own original forms. The first move is the plain attack.
	constexpr FMirrorMove Moves[][4] =
	{
		// Wizard: darts, a lance of light, a ring of frost, a burning pool.
		{
			{ EShape::Shots, EGloamElement::Force, EGloamAct::CastOne, 0.5f, 0.f, 900.f, 640.f, 0.f, 0.6f, 3, 1.4f, nullptr },
			{ EShape::Line, EGloamElement::Volt, EGloamAct::CastBoth, 0.8f, 150.f, 850.f, 42.f, 850.f, 1.4f, 1, 5.f, nullptr },
			{ EShape::AroundSelf, EGloamElement::Brine, EGloamAct::Slam, 0.75f, 0.f, 260.f, 240.f, 0.f, 1.1f, 1, 5.f, nullptr },
			{ EShape::UnderHero, EGloamElement::Ember, EGloamAct::CastUp, 0.8f, 200.f, 900.f, 170.f, 0.f, 1.f, 1, 6.f, nullptr },
		},
		// Bellwarden: maul, shoulder, bell, anchor.
		{
			{ EShape::Swing, EGloamElement::Force, EGloamAct::SwingA, 0.55f, 0.f, 190.f, 150.f, 0.f, 1.f, 1, 1.f, nullptr },
			{ EShape::Rush, EGloamElement::Force, EGloamAct::Dash, 0.75f, 260.f, 700.f, 0.f, 700.f, 1.2f, 1, 5.f, nullptr },
			{ EShape::AroundSelf, EGloamElement::Force, EGloamAct::Slam, 0.9f, 0.f, 280.f, 260.f, 0.f, 1.5f, 1, 6.f, nullptr },
			{ EShape::Shots, EGloamElement::Force, EGloamAct::Throw, 0.7f, 300.f, 800.f, 700.f, 0.f, 1.f, 1, 4.f, TEXT("SM_FxHook") },
		},
		// Harrier: an arrow, a volley, a rain of barbs, a snare.
		{
			{ EShape::Shots, EGloamElement::Force, EGloamAct::Shoot, 0.6f, 0.f, 1000.f, 900.f, 0.f, 0.9f, 1, 1.2f, TEXT("SM_HeldArrow") },
			{ EShape::Shots, EGloamElement::Force, EGloamAct::Volley, 0.8f, 200.f, 800.f, 700.f, 0.f, 0.6f, 5, 4.5f, TEXT("SM_HeldArrow") },
			{ EShape::Rain, EGloamElement::Force, EGloamAct::CastUp, 0.85f, 250.f, 1000.f, 130.f, 0.f, 0.8f, 4, 7.f, nullptr },
			{ EShape::UnderHero, EGloamElement::Brine, EGloamAct::Place, 0.7f, 0.f, 500.f, 130.f, 0.f, 0.7f, 1, 6.f, nullptr },
		},
		// Wickblade: cut, knives, a step through the hero, the lamp on its chain.
		{
			{ EShape::Swing, EGloamElement::Force, EGloamAct::CutA, 0.5f, 0.f, 175.f, 125.f, 0.f, 0.8f, 1, 0.7f, nullptr },
			{ EShape::Shots, EGloamElement::Force, EGloamAct::KnifeFan, 0.5f, 220.f, 750.f, 700.f, 0.f, 0.55f, 3, 3.f, TEXT("SM_FxKnife") },
			{ EShape::Rush, EGloamElement::Ember, EGloamAct::Blink, 0.55f, 180.f, 620.f, 0.f, 620.f, 1.f, 1, 4.f, nullptr },
			{ EShape::AroundSelf, EGloamElement::Ember, EGloamAct::Spin, 0.7f, 0.f, 240.f, 220.f, 0.f, 1.2f, 1, 5.f, nullptr },
		},
		// Clockwright: rivets, a hammer, a coil's arc, a clockwork mouse.
		{
			{ EShape::Shots, EGloamElement::Force, EGloamAct::Shoot, 0.5f, 0.f, 850.f, 760.f, 0.f, 0.5f, 3, 1.4f, nullptr },
			{ EShape::Swing, EGloamElement::Force, EGloamAct::KeySwing, 0.6f, 0.f, 185.f, 145.f, 0.f, 1.2f, 1, 2.f, nullptr },
			{ EShape::Line, EGloamElement::Volt, EGloamAct::Crank, 0.8f, 150.f, 750.f, 46.f, 750.f, 1.3f, 1, 5.f, nullptr },
			{ EShape::UnderHero, EGloamElement::Ember, EGloamAct::Build, 0.85f, 200.f, 850.f, 180.f, 0.f, 1.2f, 1, 6.f, nullptr },
		},
		// Tidecaller: salt needles, breaking wave, a toll, a fall of ice.
		{
			{ EShape::Shots, EGloamElement::Brine, EGloamAct::CastOne, 0.6f, 0.f, 980.f, 790.f, 0.f, 0.72f, 2, 1.3f, TEXT("SM_FxShard") },
			{ EShape::Line, EGloamElement::Brine, EGloamAct::CastBoth, 0.85f, 120.f, 930.f, 98.f, 940.f, 1.2f, 1, 4.f, nullptr },
			{ EShape::AroundSelf, EGloamElement::Force, EGloamAct::Slam, 0.9f, 0.f, 260.f, 240.f, 0.f, 1.1f, 1, 5.f, nullptr },
			{ EShape::Rain, EGloamElement::Brine, EGloamAct::CastUp, 0.9f, 200.f, 920.f, 165.f, 0.f, 0.7f, 5, 7.5f, nullptr },
		},
		// Ashsmith: forge blow, hot iron, quench, anvil.
		{
			{ EShape::Swing, EGloamElement::Ember, EGloamAct::SwingB, 0.65f, 0.f, 210.f, 165.f, 0.f, 1.05f, 1, 1.1f, nullptr },
			{ EShape::Shots, EGloamElement::Ember, EGloamAct::Throw, 0.8f, 180.f, 750.f, 600.f, 0.f, 0.55f, 5, 4.f, TEXT("SM_FxShard") },
			{ EShape::AroundSelf, EGloamElement::Brine, EGloamAct::Shout, 0.92f, 0.f, 290.f, 260.f, 0.f, 1.1f, 1, 5.5f, nullptr },
			{ EShape::UnderHero, EGloamElement::Force, EGloamAct::Slam, 1.f, 180.f, 840.f, 220.f, 0.f, 1.6f, 1, 6.f, nullptr },
		},
		// Thornkeeper: briars, roots, spore flight, a poisoned glade.
		{
			{ EShape::Shots, EGloamElement::Force, EGloamAct::Shoot, 0.52f, 0.f, 1050.f, 825.f, 0.f, 0.55f, 3, 1.45f, TEXT("SM_HeldArrow") },
			{ EShape::UnderHero, EGloamElement::Brine, EGloamAct::Place, 0.8f, 100.f, 840.f, 170.f, 0.f, 0.95f, 1, 4.5f, nullptr },
			{ EShape::Line, EGloamElement::Volt, EGloamAct::Volley, 0.6f, 150.f, 900.f, 48.f, 980.f, 1.1f, 1, 3.8f, nullptr },
			{ EShape::Rain, EGloamElement::Ember, EGloamAct::CastUp, 1.f, 155.f, 820.f, 215.f, 0.f, 0.65f, 4, 6.f, nullptr },
		},
		// Stormrunner: arc blades, flash, thunderclap, forked lightning.
		{
			{ EShape::Swing, EGloamElement::Volt, EGloamAct::CrossCut, 0.5f, 0.f, 180.f, 130.f, 0.f, 0.72f, 1, 0.75f, nullptr },
			{ EShape::Rush, EGloamElement::Volt, EGloamAct::Blink, 0.68f, 190.f, 700.f, 0.f, 700.f, 1.05f, 1, 3.5f, nullptr },
			{ EShape::AroundSelf, EGloamElement::Force, EGloamAct::Spin, 0.8f, 0.f, 260.f, 230.f, 0.f, 1.2f, 1, 5.f, nullptr },
			{ EShape::Shots, EGloamElement::Volt, EGloamAct::KnifeFan, 0.65f, 260.f, 850.f, 820.f, 0.f, 0.6f, 4, 4.8f, TEXT("SM_FxKnife") },
		},
		// Gravebinder: soul thread, pyre, riders, chilling chime.
		{
			{ EShape::Line, EGloamElement::Volt, EGloamAct::CastOne, 0.65f, 0.f, 900.f, 42.f, 940.f, 0.95f, 1, 1.5f, nullptr },
			{ EShape::UnderHero, EGloamElement::Ember, EGloamAct::CastUp, 1.1f, 200.f, 850.f, 240.f, 0.f, 1.4f, 1, 6.f, nullptr },
			{ EShape::Shots, EGloamElement::Force, EGloamAct::CastBoth, 0.72f, 150.f, 900.f, 560.f, 0.f, 0.68f, 4, 4.f, nullptr },
			{ EShape::AroundSelf, EGloamElement::Brine, EGloamAct::Guard, 0.85f, 0.f, 270.f, 240.f, 0.f, 1.05f, 1, 4.5f, nullptr },
		},
	};
	// The newer mirrors borrow three familiar gestures from the same weapon family.
	// Each has its own elemental response and its own fourth attack, including the tell.
	struct FReflection
	{
		EGloamHeroClass Worn;
		EGloamHeroClass Model;
		EGloamElement Colours[3];
		FMirrorMove Signature;
	};

	constexpr FReflection Reflections[] =
	{
		{ EGloamHeroClass::Sunweaver, EGloamHeroClass::Wizard, { EGloamElement::Radiance, EGloamElement::Ember, EGloamElement::Radiance },
			{ EShape::Rain, EGloamElement::Radiance, EGloamAct::CastUp, 0.92f, 180.f, 910.f, 131.f, 0.f, 0.74f, 4, 6.3f, nullptr } },
		{ EGloamHeroClass::Anchorite, EGloamHeroClass::Bellwarden, { EGloamElement::Earth, EGloamElement::Earth, EGloamElement::Force },
			{ EShape::Line, EGloamElement::Earth, EGloamAct::Slam, 0.98f, 120.f, 660.f, 98.f, 795.f, 1.24f, 1, 5.2f, nullptr } },
		{ EGloamHeroClass::Falconer, EGloamHeroClass::Harrier, { EGloamElement::Wind, EGloamElement::Wind, EGloamElement::Force },
			{ EShape::Rush, EGloamElement::Wind, EGloamAct::Dash, 0.80f, 210.f, 680.f, 0.f, 650.f, 1.15f, 1, 6.6f, nullptr } },
		{ EGloamHeroClass::Rimeblade, EGloamHeroClass::Wickblade, { EGloamElement::Frost, EGloamElement::Frost, EGloamElement::Brine },
			{ EShape::Line, EGloamElement::Frost, EGloamAct::CrossCut, 0.72f, 140.f, 755.f, 65.f, 810.f, 1.12f, 1, 4.9f, nullptr } },
		{ EGloamHeroClass::Glasswright, EGloamHeroClass::Clockwright, { EGloamElement::Radiance, EGloamElement::Force, EGloamElement::Brine },
			{ EShape::Shots, EGloamElement::Radiance, EGloamAct::Build, 0.74f, 200.f, 835.f, 640.f, 0.f, 0.56f, 5, 5.7f, nullptr } },
		{ EGloamHeroClass::Mistseer, EGloamHeroClass::Wizard, { EGloamElement::Brine, EGloamElement::Wind, EGloamElement::Frost },
			{ EShape::Shots, EGloamElement::Brine, EGloamAct::CastUp, 0.85f, 160.f, 870.f, 515.f, 0.f, 0.56f, 6, 5.2f, nullptr } },
		{ EGloamHeroClass::Wreckdiver, EGloamHeroClass::Bellwarden, { EGloamElement::Force, EGloamElement::Brine, EGloamElement::Earth },
			{ EShape::UnderHero, EGloamElement::Brine, EGloamAct::Throw, 0.94f, 180.f, 890.f, 206.f, 0.f, 1.33f, 1, 6.2f, nullptr } },
		{ EGloamHeroClass::Dunestalker, EGloamHeroClass::Harrier, { EGloamElement::Earth, EGloamElement::Wind, EGloamElement::Earth },
			{ EShape::Line, EGloamElement::Wind, EGloamAct::Volley, 0.76f, 195.f, 980.f, 70.f, 1010.f, 1.23f, 1, 5.6f, nullptr } },
		{ EGloamHeroClass::Mothdancer, EGloamHeroClass::Wickblade, { EGloamElement::Shade, EGloamElement::Shade, EGloamElement::Wind },
			{ EShape::Rain, EGloamElement::Shade, EGloamAct::Spin, 0.88f, 100.f, 680.f, 143.f, 0.f, 0.69f, 4, 6.3f, nullptr } },
		{ EGloamHeroClass::Sparkmason, EGloamHeroClass::Clockwright, { EGloamElement::Volt, EGloamElement::Force, EGloamElement::Volt },
			{ EShape::AroundSelf, EGloamElement::Volt, EGloamAct::Build, 0.85f, 0.f, 325.f, 275.f, 0.f, 1.11f, 1, 4.9f, nullptr } },
		{ EGloamHeroClass::Starcaller, EGloamHeroClass::Wizard, { EGloamElement::Shade, EGloamElement::Force, EGloamElement::Radiance },
			{ EShape::UnderHero, EGloamElement::Shade, EGloamAct::CastUp, 1.09f, 150.f, 960.f, 258.f, 0.f, 1.55f, 1, 6.5f, nullptr } },
		{ EGloamHeroClass::Saltknight, EGloamHeroClass::Bellwarden, { EGloamElement::Brine, EGloamElement::Earth, EGloamElement::Radiance },
			{ EShape::Rain, EGloamElement::Brine, EGloamAct::Throw, 0.90f, 185.f, 755.f, 144.f, 0.f, 0.75f, 4, 6.7f, nullptr } },
		{ EGloamHeroClass::Marshwarden, EGloamHeroClass::Harrier, { EGloamElement::Venom, EGloamElement::Earth, EGloamElement::Brine },
			{ EShape::UnderHero, EGloamElement::Venom, EGloamAct::Place, 0.87f, 0.f, 650.f, 185.f, 0.f, 1.08f, 1, 5.3f, nullptr } },
		{ EGloamHeroClass::Emberfox, EGloamHeroClass::Wickblade, { EGloamElement::Ember, EGloamElement::Ember, EGloamElement::Wind },
			{ EShape::UnderHero, EGloamElement::Ember, EGloamAct::Spin, 0.80f, 110.f, 600.f, 165.f, 0.f, 0.96f, 1, 5.1f, nullptr } },
		{ EGloamHeroClass::Brewkeeper, EGloamHeroClass::Clockwright, { EGloamElement::Venom, EGloamElement::Force, EGloamElement::Earth },
			{ EShape::Rain, EGloamElement::Venom, EGloamAct::Build, 0.98f, 120.f, 820.f, 158.f, 0.f, 0.69f, 4, 6.5f, nullptr } },
		{ EGloamHeroClass::Hymnist, EGloamHeroClass::Wizard, { EGloamElement::Force, EGloamElement::Wind, EGloamElement::Radiance },
			{ EShape::Line, EGloamElement::Radiance, EGloamAct::CastBoth, 0.86f, 100.f, 895.f, 106.f, 930.f, 1.34f, 1, 5.2f, nullptr } },
		{ EGloamHeroClass::Ironclad, EGloamHeroClass::Bellwarden, { EGloamElement::Force, EGloamElement::Ember, EGloamElement::Earth },
			{ EShape::Shots, EGloamElement::Ember, EGloamAct::Throw, 0.86f, 220.f, 820.f, 680.f, 0.f, 0.60f, 4, 5.5f, nullptr } },
		{ EGloamHeroClass::Moonhunter, EGloamHeroClass::Harrier, { EGloamElement::Shade, EGloamElement::Radiance, EGloamElement::Frost },
			{ EShape::Shots, EGloamElement::Shade, EGloamAct::Volley, 0.72f, 240.f, 1020.f, 915.f, 0.f, 0.73f, 2, 4.2f, nullptr } },
		{ EGloamHeroClass::Revenant, EGloamHeroClass::Wickblade, { EGloamElement::Shade, EGloamElement::Venom, EGloamElement::Frost },
			{ EShape::AroundSelf, EGloamElement::Shade, EGloamAct::Spin, 0.93f, 0.f, 325.f, 286.f, 0.f, 1.30f, 1, 5.2f, nullptr } },
		{ EGloamHeroClass::Runesmith, EGloamHeroClass::Clockwright, { EGloamElement::Earth, EGloamElement::Force, EGloamElement::Radiance },
			{ EShape::UnderHero, EGloamElement::Earth, EGloamAct::Build, 1.02f, 190.f, 820.f, 218.f, 0.f, 1.38f, 1, 6.3f, nullptr } },
		{ EGloamHeroClass::Cloudbinder, EGloamHeroClass::Wizard, { EGloamElement::Wind, EGloamElement::Wind, EGloamElement::Volt }, // CloudCage
			{ EShape::Line, EGloamElement::Volt, EGloamAct::CastBoth, 0.91f, 144.f, 914.f, 92.f, 970.f, 1.37f, 1, 6.2f, nullptr } },
		{ EGloamHeroClass::Tuskguard, EGloamHeroClass::Bellwarden, { EGloamElement::Force, EGloamElement::Force, EGloamElement::Frost }, // Tuskfall
			{ EShape::Rain, EGloamElement::Frost, EGloamAct::Slam, 0.97f, 153.f, 776.f, 171.f, 0.f, 0.76f, 4, 6.4f, nullptr } },
		{ EGloamHeroClass::Kitewarden, EGloamHeroClass::Harrier, { EGloamElement::Wind, EGloamElement::Wind, EGloamElement::Volt }, // ThunderKites
			{ EShape::Shots, EGloamElement::Volt, EGloamAct::Volley, 0.87f, 220.f, 1024.f, 820.f, 0.f, 0.63f, 5, 5.1f, nullptr } },
		{ EGloamHeroClass::Thornveil, EGloamHeroClass::Wickblade, { EGloamElement::Venom, EGloamElement::Venom, EGloamElement::Earth }, // GardenOfTeeth
			{ EShape::AroundSelf, EGloamElement::Earth, EGloamAct::Spin, 1.12f, 0.f, 304.f, 268.f, 0.f, 1.18f, 1, 5.6f, nullptr } },
		{ EGloamHeroClass::Sandwright, EGloamHeroClass::Clockwright, { EGloamElement::Earth, EGloamElement::Earth, EGloamElement::Radiance }, // HighSun
			{ EShape::Line, EGloamElement::Radiance, EGloamAct::Build, 0.89f, 104.f, 946.f, 118.f, 985.f, 1.46f, 1, 6.6f, nullptr } },
		{ EGloamHeroClass::Dreamteller, EGloamHeroClass::Wizard, { EGloamElement::Shade, EGloamElement::Shade, EGloamElement::Frost }, // MidnightBells
			{ EShape::Rain, EGloamElement::Frost, EGloamAct::CastUp, 0.91f, 172.f, 860.f, 159.f, 0.f, 0.77f, 5, 6.9f, nullptr } },
		{ EGloamHeroClass::Pearlguard, EGloamHeroClass::Bellwarden, { EGloamElement::Brine, EGloamElement::Brine, EGloamElement::Radiance }, // OceanSong
			{ EShape::Shots, EGloamElement::Radiance, EGloamAct::Throw, 0.84f, 200.f, 805.f, 691.f, 0.f, 0.72f, 3, 5.3f, nullptr } },
		{ EGloamHeroClass::Flintlock, EGloamHeroClass::Harrier, { EGloamElement::Ember, EGloamElement::Ember, EGloamElement::Force }, // Shrapnel
			{ EShape::Rain, EGloamElement::Force, EGloamAct::Volley, 0.90f, 140.f, 962.f, 145.f, 0.f, 0.67f, 5, 5.4f, nullptr } },
		{ EGloamHeroClass::Oathbreaker, EGloamHeroClass::Wickblade, { EGloamElement::Shade, EGloamElement::Shade, EGloamElement::Ember }, // WakeOfAsh
			{ EShape::Rush, EGloamElement::Ember, EGloamAct::Dash, 0.82f, 204.f, 720.f, 0.f, 724.f, 1.35f, 1, 5.8f, nullptr } },
		{ EGloamHeroClass::Swarmkeeper, EGloamHeroClass::Clockwright, { EGloamElement::Venom, EGloamElement::Venom, EGloamElement::Wind }, // SwarmFlight
			{ EShape::Shots, EGloamElement::Wind, EGloamAct::Build, 0.78f, 217.f, 847.f, 736.f, 0.f, 0.62f, 5, 5.6f, nullptr } },
		{ EGloamHeroClass::Cometseer, EGloamHeroClass::Wizard, { EGloamElement::Frost, EGloamElement::Frost, EGloamElement::Radiance }, // TransitOfFire
			{ EShape::Line, EGloamElement::Radiance, EGloamAct::CastBoth, 0.83f, 152.f, 1025.f, 95.f, 1060.f, 1.42f, 1, 6.3f, nullptr } },
		{ EGloamHeroClass::Basaltborn, EGloamHeroClass::Bellwarden, { EGloamElement::Earth, EGloamElement::Earth, EGloamElement::Ember }, // Volcano
			{ EShape::UnderHero, EGloamElement::Ember, EGloamAct::Slam, 1.13f, 132.f, 837.f, 258.f, 0.f, 1.54f, 1, 6.9f, nullptr } },
		{ EGloamHeroClass::Fenrider, EGloamHeroClass::Harrier, { EGloamElement::Venom, EGloamElement::Venom, EGloamElement::Brine }, // PeatSpring
			{ EShape::UnderHero, EGloamElement::Brine, EGloamAct::Place, 0.98f, 50.f, 795.f, 205.f, 0.f, 1.21f, 1, 5.4f, nullptr } },
		{ EGloamHeroClass::Mirage, EGloamHeroClass::Wickblade, { EGloamElement::Radiance, EGloamElement::Radiance, EGloamElement::Wind }, // PalaceOfWind
			{ EShape::Line, EGloamElement::Wind, EGloamAct::Spin, 0.89f, 85.f, 817.f, 121.f, 885.f, 1.39f, 1, 5.9f, nullptr } },
		{ EGloamHeroClass::Wirewalker, EGloamHeroClass::Clockwright, { EGloamElement::Volt, EGloamElement::Volt, EGloamElement::Force }, // MagneticRain
			{ EShape::Rain, EGloamElement::Force, EGloamAct::Build, 0.90f, 193.f, 908.f, 157.f, 0.f, 0.70f, 4, 6.4f, nullptr } },
		{ EGloamHeroClass::Orchidist, EGloamHeroClass::Wizard, { EGloamElement::Venom, EGloamElement::Venom, EGloamElement::Radiance }, // HealingGrove
			{ EShape::UnderHero, EGloamElement::Radiance, EGloamAct::CastUp, 1.05f, 116.f, 836.f, 233.f, 0.f, 1.31f, 1, 5.6f, nullptr } },
		{ EGloamHeroClass::Galeheart, EGloamHeroClass::Bellwarden, { EGloamElement::Wind, EGloamElement::Wind, EGloamElement::Force }, // LandingStorm
			{ EShape::AroundSelf, EGloamElement::Force, EGloamAct::Slam, 1.10f, 0.f, 320.f, 264.f, 0.f, 1.26f, 1, 5.1f, nullptr } },
		{ EGloamHeroClass::Stagcaller, EGloamHeroClass::Harrier, { EGloamElement::Earth, EGloamElement::Earth, EGloamElement::Venom }, // DeepForest
			{ EShape::Rain, EGloamElement::Venom, EGloamAct::Volley, 0.91f, 156.f, 928.f, 161.f, 0.f, 0.73f, 4, 6.3f, nullptr } },
		{ EGloamHeroClass::Cuttleblade, EGloamHeroClass::Wickblade, { EGloamElement::Brine, EGloamElement::Brine, EGloamElement::Shade }, // BlackWater
			{ EShape::AroundSelf, EGloamElement::Shade, EGloamAct::Spin, 1.03f, 0.f, 279.f, 223.f, 0.f, 1.14f, 1, 4.6f, nullptr } },
		{ EGloamHeroClass::Starforger, EGloamHeroClass::Clockwright, { EGloamElement::Radiance, EGloamElement::Radiance, EGloamElement::Earth }, // FallenAnvil
			{ EShape::UnderHero, EGloamElement::Earth, EGloamAct::Build, 1.09f, 137.f, 801.f, 249.f, 0.f, 1.52f, 1, 6.6f, nullptr } },
		{ EGloamHeroClass::Tollkeeper, EGloamHeroClass::Wizard, { EGloamElement::Shade, EGloamElement::Shade, EGloamElement::Force }, // IronLedger
			{ EShape::Line, EGloamElement::Force, EGloamAct::CastBoth, 0.87f, 120.f, 947.f, 98.f, 1014.f, 1.38f, 1, 6.1f, nullptr } },
		{ EGloamHeroClass::Glacierborn, EGloamHeroClass::Bellwarden, { EGloamElement::Frost, EGloamElement::Frost, EGloamElement::Earth }, // WhiteBurial
			{ EShape::Rain, EGloamElement::Earth, EGloamAct::Slam, 0.96f, 115.f, 807.f, 180.f, 0.f, 0.81f, 3, 6.2f, nullptr } },
		{ EGloamHeroClass::Spindrifter, EGloamHeroClass::Harrier, { EGloamElement::Brine, EGloamElement::Brine, EGloamElement::Wind }, // EyeOfTheGale
			{ EShape::Shots, EGloamElement::Wind, EGloamAct::Volley, 0.73f, 173.f, 939.f, 845.f, 0.f, 0.69f, 4, 5.6f, nullptr } },
		{ EGloamHeroClass::Scorchwing, EGloamHeroClass::Wickblade, { EGloamElement::Ember, EGloamElement::Ember, EGloamElement::Wind }, // DanceOfWings
			{ EShape::Shots, EGloamElement::Wind, EGloamAct::Spin, 0.78f, 97.f, 698.f, 675.f, 0.f, 0.64f, 5, 5.2f, nullptr } },
		{ EGloamHeroClass::Gravetinker, EGloamHeroClass::Clockwright, { EGloamElement::Shade, EGloamElement::Shade, EGloamElement::Earth }, // OssuaryFall
			{ EShape::Rain, EGloamElement::Earth, EGloamAct::Build, 0.93f, 126.f, 854.f, 169.f, 0.f, 0.79f, 4, 6.5f, nullptr } },
		{ EGloamHeroClass::Aurorist, EGloamHeroClass::Wizard, { EGloamElement::Frost, EGloamElement::Frost, EGloamElement::Volt }, // ChargedSnow
			{ EShape::UnderHero, EGloamElement::Volt, EGloamAct::CastUp, 1.07f, 117.f, 924.f, 242.f, 0.f, 1.47f, 1, 6.5f, nullptr } },
		{ EGloamHeroClass::Goldhand, EGloamHeroClass::Bellwarden, { EGloamElement::Radiance, EGloamElement::Radiance, EGloamElement::Force }, // CoinShower
			{ EShape::Rain, EGloamElement::Force, EGloamAct::Throw, 0.86f, 158.f, 792.f, 143.f, 0.f, 0.66f, 5, 5.9f, nullptr } },
		{ EGloamHeroClass::Nightjar, EGloamHeroClass::Harrier, { EGloamElement::Shade, EGloamElement::Shade, EGloamElement::Wind }, // BlackFlock
			{ EShape::Shots, EGloamElement::Wind, EGloamAct::Volley, 0.75f, 190.f, 989.f, 866.f, 0.f, 0.64f, 5, 5.4f, nullptr } },
		{ EGloamHeroClass::Stormscar, EGloamHeroClass::Wickblade, { EGloamElement::Volt, EGloamElement::Volt, EGloamElement::Brine }, // RisingSea
			{ EShape::Line, EGloamElement::Brine, EGloamAct::Spin, 0.83f, 95.f, 828.f, 106.f, 907.f, 1.28f, 1, 5.2f, nullptr } },
		{ EGloamHeroClass::Coralwright, EGloamHeroClass::Clockwright, { EGloamElement::Brine, EGloamElement::Brine, EGloamElement::Venom }, // LivingReef
			{ EShape::AroundSelf, EGloamElement::Venom, EGloamAct::Build, 1.16f, 0.f, 338.f, 288.f, 0.f, 1.25f, 1, 5.4f, nullptr } },
	};
	constexpr int32 Originals = static_cast<int32>(UE_ARRAY_COUNT(Moves));
	static_assert(Originals + UE_ARRAY_COUNT(Reflections) == GloamCount<EGloamHeroClass>(), "Give the new class its mirror");

	FMirrorMove MoveOf(EGloamHeroClass Class, int32 Id)
	{
		const int32 Row = FMath::Clamp(static_cast<int32>(Class), 0, GloamCount<EGloamHeroClass>() - 1);
		const int32 Slot = FMath::Clamp(Id, 0, 3);
		if (Row < Originals) { return Moves[Row][Slot]; }
		const FReflection& Mirror = Reflections[Row - Originals];
		if (Slot == 3) { return Mirror.Signature; }
		FMirrorMove Out = Moves[static_cast<int32>(Mirror.Model)][Slot];
		Out.Element = Mirror.Colours[Slot];
		return Out;
	}

	bool IsFair(const FMirrorMove& Move)
	{
		switch (Move.Shape)
		{
		case EShape::Shots:
			return Move.Windup >= 0.5f;         // three at most come close, and there is half a second to move off the line
		case EShape::Line:
			return GloamFair::Leaves(GloamFair::OutOfLine(Move.Size), Move.Windup);
		case EShape::Rush:
			return GloamFair::Leaves(GloamFair::OutOfRush(BodyRadius, 6.f), Move.Windup);
		default:
			return GloamFair::Leaves(GloamFair::OutOfCircle(Move.Size), Move.Windup) || (Move.Shape == EShape::AroundSelf
				&& GloamFair::Leaves(GloamFair::OutOfCircle(Move.Size) - BodyRadius - GloamFair::HeroRadius, Move.Windup));
		}
	}

	// Checked by a test: as a static_assert it stops the compiler with an internal error.
	bool AllFair()
	{
		for (int32 Row = 0; Row < GloamCount<EGloamHeroClass>(); ++Row)
		{
			const auto Class = static_cast<EGloamHeroClass>(Row);
			if (Row >= Originals)
			{
				const FReflection& Mirror = Reflections[Row - Originals];
				if (Mirror.Worn != Class || static_cast<int32>(Mirror.Model) >= Originals) { return false; }
			}
			for (int32 Slot = 0; Slot < 4; ++Slot)
			{
				const FMirrorMove Move = MoveOf(Class, Slot);
				if (Move.Element >= EGloamElement::Count || !IsFair(Move)) { return false; }
			}
		}
		return true;
	}

	bool IsClose(EGloamHeroClass Class)
	{
		return MoveOf(Class, 0).Shape == EShape::Swing;
	}

	const FLinearColor Silver(0.62f, 0.8f, 1.f);
}

EGloamHeroClass AGloamMirrorHero::NextClass = EGloamHeroClass::Count;

AGloamMirrorHero::AGloamMirrorHero(const FObjectInitializer& Init) : Super(Init) { FarLimit = 120.f; }

AGloamMirrorHero* AGloamMirrorHero::Conjure(const UObject* WorldContext, const FVector& At, float HealthShare, bool bHunting, EGloamHeroClass Class)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	if (!Mode || !AGloamWizard::Find(WorldContext)) { return nullptr; }
	FGloamFoeSpawn Order;
	Order.Kind = EGloamFoeKind::DrownedDiver;       // only for the tables; Setup puts its own numbers in their place
	Order.Floor = FMath::Max(Mode->GetFloorInfo().Floor, 1);
	Order.Location = At;
	Order.HealthScale = HealthShare;
	Order.bAwake = bHunting;
	Order.bNoRewards = true;
	NextClass = Class;
	SummonClass = AGloamMirrorHero::StaticClass();
	AGloamFoe* Made = Mode->SpawnFoe(Order);
	SummonClass = nullptr;
	NextClass = EGloamHeroClass::Count;
	return ::Cast<AGloamMirrorHero>(Made);
}

void AGloamMirrorHero::Setup(const FGloamFoeSpawn& InSpawn)
{
	using namespace GloamMirrorHeroLocal;
	Super::Setup(InSpawn);
	MarkRaised();                                   // glass leaves no grave
	Row.Speed = MirrorSpeed;
	Row.CapsuleRadius = BodyRadius;
	Row.CapsuleHalfHeight = BodyHalf;
	GetCapsuleComponent()->SetCapsuleSize(BodyRadius, BodyHalf);
	SetMaxHealth(MirrorHealth * GloamRules::FoeHealthScale(InSpawn.Floor) * InSpawn.HealthScale, true);
	BaseHit = MirrorDamage * GloamRules::FoeDamageScale(InSpawn.Floor) * InSpawn.DamageScale;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	Worn = NextClass != EGloamHeroClass::Count ? NextClass : (Hero ? Hero->HeroClass() : EGloamHeroClass::Wizard);
	const FText Whose = Hero && !Hero->Data().HeroName.IsEmpty() ? FText::FromString(Hero->Data().HeroName) : LOCTEXT("MirrorNobody", "nobody");
	FoeName = FText::Format(LOCTEXT("MirrorHero", "Mirror of {0}"), Whose);
	RoundWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
	if (IsClose(Worn)) { return; }
	NearLimit = 300.f;
	FarLimit = 720.f;
}

FName AGloamMirrorHero::WeaponShape(EGloamSlot Slot) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const FGloamItemBase* Base = nullptr;
	if (Hero && Hero->HeroClass() == Worn)
	{
		const FGloamItem& Item = Hero->Worn(Slot);
		if (Item.IsValid()) { Base = GloamRules::FindBase(Item.Base); }
		if (Base) { return GloamHdProps::Held(*Base, Item); }
	}
	if (!Base && Slot == EGloamSlot::Weapon) { Base = GloamRules::FindBase(GloamRules::Class(Worn).StartWeapon); }
	return Base ? Base->HeldMesh : FName();
}

void AGloamMirrorHero::BuildBody()
{
	EGloamStance Stance = EGloamStance::Staff;
	FName Shape;
	AGloamWizard::FigureOf(Worn, Shape, Stance);
	const FName Weapon = WeaponShape(EGloamSlot::Weapon);
	if ((!Shape.IsNone() && TryDress(Shape, Stance)) || TryDress(TEXT("SK_Wizard"), Stance))
	{
		Figure->Hold(true, Weapon);
		Figure->Hold(false, WeaponShape(EGloamSlot::Offhand));
	}
	else
	{
		GloamFoeTools::BuildPerson(*Puppet, Row.Speed);
		Puppet->AddJoint(TEXT("Weapon"), TEXT("ArmR"), FVector(8.f, 0.f, -76.f), FRotator(-60.f, 0.f, 0.f));
		if (!Weapon.IsNone()) { Puppet->AddPart(TEXT("Weapon"), Weapon); }
	}
	ShowGlow(GloamMirrorHeroLocal::Silver, 0.7f);   // so that nobody mistakes it for himself
}

bool AGloamMirrorHero::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamMirrorHeroLocal;
	if (!bClear || StepLeft > 0.f) { return false; }
	int32 Ready[MoveCount];
	int32 Count = 0;
	for (int32 i = 0; i < MoveCount; ++i)
	{
		const FMirrorMove Each = MoveOf(Worn, i);
		if (Rest[i] <= 0.f && Distance >= Each.Near && Distance <= Each.Far) { Ready[Count++] = i; }
	}
	if (Count == 0) { return false; }
	int32 Pick = Ready[Dice.RandHelper(Count)];
	if (Count > 1 && Pick == LastMove) { Pick = Ready[Dice.RandHelper(Count)]; }
	const FMirrorMove Move = MoveOf(Worn, Pick);
	Out.Id = Pick;
	Out.Windup = Move.Windup;
	Out.Strike = 0.25f;
	if (Move.Shape == EShape::Rush) { Out.Strike = Move.Act == EGloamAct::Blink ? 0.3f : 0.6f; }
	else if (Move.Shape == EShape::Rain) { Out.Strike = DropGap * DropCount + 0.05f; }
	Out.Recover = 0.45f;
	Out.Cooldown = Dice.FRandRange(0.35f, 0.9f);
	Out.TurnRate = Move.Shape == EShape::Shots && Move.Count > 1 ? 360.f : 0.f;
	Out.bTrack = Out.TurnRate > 0.f;
	return true;
}

bool AGloamMirrorHero::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!bClear) { return false; }
	const bool bClose = GloamMirrorHeroLocal::IsClose(Worn);
	const float Ring = bClose ? 210.f : 520.f;
	if (Distance > Ring + 180.f) { return false; }
	Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, Ring, RoundWay);
	Out.Pace = 0.6f;
	Out.bFaceTravel = false;
	return true;
}

void AGloamMirrorHero::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamMirrorHeroLocal;
	const FMirrorMove Plan = MoveOf(Worn, Move.Id);
	LastMove = Move.Id;
	if (Move.Id >= 0 && Move.Id < MoveCount) { Rest[Move.Id] = Plan.Cooldown; }
	const FVector Way = FacingTo(AimPoint);
	switch (Plan.Shape)
	{
	case EShape::Shots:
		if (Plan.Count == 1) { WarnLine(Feet() + Way * 40.f, StopAtWall(Feet(), Way, Plan.Far), 34.f, Move.Windup); }
		break;
	case EShape::Line:
		AimPoint = StopAtWall(Feet(), Way, Plan.Length);
		WarnLine(Feet() + Way * 30.f, AimPoint, Plan.Size * 2.f, Move.Windup);
		break;
	case EShape::AroundSelf:
		AimPoint = Feet();
		WarnCircle(AimPoint, Plan.Size, Move.Windup);
		break;
	case EShape::UnderHero:
		WarnCircle(AimPoint, Plan.Size, Move.Windup);
		break;
	case EShape::Rush:
	{
		RushWay = Way;
		const FVector End = StopAtWall(Feet(), RushWay, Plan.Length);
		RushLength = FMath::Max(static_cast<float>(FVector::Dist2D(Feet(), End)) - GetSimpleCollisionRadius(), 40.f);
		WarnLine(Feet(), Feet() + RushWay * (RushLength + GetSimpleCollisionRadius()), GetSimpleCollisionRadius() * 2.f, Move.Windup);
		break;
	}
	case EShape::Swing:
		AimPoint = Feet() + Way * SwingAhead;
		WarnCircle(AimPoint, Plan.Size, Move.Windup);
		break;
	case EShape::Rain:
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		const float Turn = Dice.FRandRange(0.f, 360.f);
		for (int32 i = 0; i < DropCount; ++i)
		{
			const FVector Wanted = i == 0 ? AimPoint : AimPoint + GloamFoeTools::Way(Turn + i * 120.f) * 300.f;
			Drops[i] = Mode ? Mode->ClampToFloor(AimPoint, Wanted) : Wanted;
			// Even the first drop hits in StrikeTick, one actor update
			// after StrikeBegan. Keep that mark through the handoff.
			WarnCircle(Drops[i], Plan.Size, Move.Windup + FMath::Max(.00001f, i * DropGap));
		}
		DropsDone = 0;
		break;
	}
	}
	Perform(Plan.Act, Move, 0.4f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.2f);
		Fx->Motes(EGloamMote::Glint, GetActorLocation() + FVector(0.0, 0.0, 40.0), FVector::UpVector, 7, 170.f, 0.8f, 1.1f, Silver);
	}
}

void AGloamMirrorHero::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamMirrorHeroLocal;
	const FMirrorMove Plan = MoveOf(Worn, Move.Id);
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Way = FacingTo(AimPoint);
	Puppet->Play(EGloamPose::Strike, 0.4f);
	if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 1.1f); }
	switch (Plan.Shape)
	{
	case EShape::Shots:
		for (int32 i = 0; i < Plan.Count; ++i)
		{
			FGloamShotPlan Shot;
			Shot.Direction = Way.RotateAngleAxis((i - (Plan.Count - 1) * 0.5f) * 11.f, FVector::UpVector);
			Shot.From = Feet() + Shot.Direction * 55.f;
			Shot.Speed = Plan.Size;
			Shot.Radius = 15.f;
			Shot.Seconds = 1.6f;
			if (Plan.Mesh)
			{
				Shot.MeshName = Plan.Mesh;
				Shot.bPlainLook = false;
			}
			Shot.Hit = MakeHit(Plan.Share, Plan.Element, 60.f);
			AGloamFoeShot::Throw(this, Shot);
		}
		break;
	case EShape::Line:
		if (Fx) { Fx->Beam(Feet() + Way * 30.f + FVector(0.0, 0.0, 85.0), AimPoint + FVector(0.0, 0.0, 85.0), Plan.Size * 1.2f, 0.3f, Plan.Element); }
		StrikeLine(Feet(), AimPoint, Plan.Size, MakeHit(Plan.Share, Plan.Element, 120.f));
		break;
	case EShape::Rush:
		bLanded = false;
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		break;
	case EShape::Rain:
		if (AGloamBrain* Brain = GetBrain()) { Brain->TimeOwnWarnings(RainWarnings); }
		break;                                  // falls in StrikeTick
	default:
		if (Fx)
		{
			Fx->Burst(AimPoint + FVector(0.0, 0.0, 30.0), Plan.Size, Plan.Element, 0.9f);
			Fx->Cue(EGloamCue::BlastSmall, AimPoint, 0.85f);
			Fx->Ring(AimPoint, Plan.Size, 0.25f, Plan.Element);
		}
		StrikeCircle(AimPoint, Plan.Size, MakeHit(Plan.Share, Plan.Element, 260.f));
		if (Plan.Shape == EShape::UnderHero && Plan.Element == EGloamElement::Ember)
		{
			AGloamFoePatch::Lay(this, AimPoint, Plan.Size * 0.6f, 2.5f, MakeHit(0.2f, Plan.Element));
		}
		break;
	}
}

void AGloamMirrorHero::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamMirrorHeroLocal;
	const FMirrorMove Plan = MoveOf(Worn, Move.Id);
	if (Plan.Shape == EShape::Rain)
	{
		// Compare the offsets directly. Windup + .31999996 can round
		// to Windup + .32 even though the hit has not happened yet.
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			for (int32 I = DropsDone; I < RainWarnings.Num(); ++I)
			{
				Fx->SyncWarning(RainWarnings[I], GloamWarningClock::VolleyLeft(I, DropGap, Elapsed));
			}
		}
		while (DropsDone < DropCount && Elapsed >= DropsDone * DropGap)
		{
			const FVector At = Drops[DropsDone++];
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Ring(At, Plan.Size, 0.2f, Plan.Element);
				Fx->Cue(EGloamCue::HitGlass, At);
				Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 10, 320.f, 0.6f, 1.f, Silver);
			}
			StrikeCircle(At, Plan.Size, MakeHit(Plan.Share, Plan.Element, 90.f));
			if (!IsUp()) { return; }
		}
		return;
	}
	if (Plan.Shape != EShape::Rush) { return; }
	const float Speed = RushLength / FMath::Max(Move.Strike, 0.1f) * SpeedFactor();
	float Budget = GloamStrikeTravel::FrameTime(Elapsed, DeltaTime, Move.Strike);
	AGloamCreature* Victim = Quarry();
	while (Budget > 0.f)
	{
		Glide(this, RushWay * Speed * GloamStrikeTravel::TakeStep(Budget, Speed), true);
		if (bLanded || !Victim || GapTo(Victim) > 6.f || !SeesPoint(Victim->GetActorLocation())) { continue; }
		bLanded = true;
		StrikeOne(Victim, MakeHit(Plan.Share, Plan.Element, Worn == EGloamHeroClass::Bellwarden ? 520.f : 80.f));
		const AGloamBrain* Mind = GetBrain();
		if (!IsUp() || (Mind && Mind->GetMind() != EGloamMind::Strike)) { return; }
	}
}

void AGloamMirrorHero::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	if (IsUp()) { GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }
	DropsDone = DropCount;
	RainWarnings.Reset();
	if (Dice.FRand() < 0.4f) { RoundWay = -RoundWay; }
}

// Now and then it does what its owner would do: it steps aside, and the blow goes past.
float AGloamMirrorHero::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	using namespace GloamMirrorHeroLocal;
	if (StepLeft > 0.f && Hit.bStatus) { return -1.f; }
	const AGloamBrain* Brain = GetBrain();
	const bool bFree = Brain && (Brain->GetMind() == EGloamMind::Chase || Brain->GetMind() == EGloamMind::Hold);
	if (!bFree || StepRest > 0.f || !Hit.bStatus || !Causer || Dice.FRand() > 0.5f) { return Super::FilterHit(Hit, Causer); }
	StepRest = Dice.FRandRange(4.f, 6.5f);
	StepLeft = StepSeconds;
	const FVector From = FacingTo(Causer->GetActorLocation());
	StepWay = FVector(-From.Y, From.X, 0.0) * RoundWay;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && !Mode->IsWalkable(GetActorLocation() + StepWay * 200.0)) { StepWay = -StepWay; }
	Act(EGloamAct::Roll, StepSeconds + 0.15f, 0.4f);
	Puppet->Play(EGloamPose::Dodge, StepSeconds + 0.1f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Glint, GetActorLocation(), StepWay, 9, 320.f, 0.4f, 1.1f, Silver); Fx->Cue(EGloamCue::Slipstep, GetActorLocation(), 0.85f); }
	return -1.f;
}

void AGloamMirrorHero::AwakeTick(float DeltaTime)
{
	for (float& Each : Rest) { Each = FMath::Max(Each - DeltaTime, 0.f); }
	StepRest = FMath::Max(StepRest - DeltaTime, 0.f);
	if (StepLeft <= 0.f) { return; }
	StepLeft -= DeltaTime;
	Glide(this, StepWay * GloamMirrorHeroLocal::StepSpeed * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), true);
}

void AGloamMirrorHero::FallShown()
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const FVector At = GetActorLocation();
	Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 40, 420.f, 1.f, 1.6f, GloamMirrorHeroLocal::Silver);
	Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 24, 360.f, 1.f, 1.2f, GloamMirrorHeroLocal::Silver);
	Fx->Cue(EGloamCue::SmashGlass, At, 0.8f);
}

#undef LOCTEXT_NAMESPACE

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMirrorFairTest, "Gloamdelve.Foes.MirrorIsFair",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamMirrorFairTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Every move of a mirror can be walked out of at base speed"), GloamMirrorHeroLocal::AllFair());
	return true;
}

#endif
