// Every kind of particle is one row of numbers and one instanced mesh. The shader is written by Tools/ue_fx.py, and the
// numbers per instance are, in this order: birth, life, seed, speed (3), size, tint (3).
#include "GloamMotes.h"

#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Gloamdelve.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace GloamMotesLocal
{
	constexpr int32 NumbersPerMote = 10;
	constexpr double BurstSize = 14.0;           // the cube is 100 cm wide, so a particle may fly 700 cm before it could be culled wrongly
	constexpr double SkySize = 420.0;
	constexpr float ClockEnd = 7200.f;           // later the clock would lose its fine steps

	struct FRow
	{
		bool bSmoke;                             // lit by the room
		int32 Shape;                             // see MOTE_SKIN in ue_fx.py
		int32 Room;
		float SizeLow, SizeHigh;                 // half width, cm
		float LifeLow, LifeHigh;
		float Gravity, Drag, Sway, Rest;         // Rest: height it comes to lie at, below 0 never
		float Grow, Stretch, Tumble;
		float FadeOut, FadeIn;
		float Glow, Body;                        // Body 0 only adds light, 1 covers what is behind
		float R, G, B;
	};

	// The rows below are read by the preview script too: one row per line, numbers only.
	// <motes>
	const FRow Rows[] =
	{
		/* Dust     */ { true,  2, 512, 14.f, 34.f, 0.70f, 1.50f, -14.f, 2.6f, 10.f, -1.f, 2.4f, 0.f, 0.f, 0.75f, 0.06f, 0.03f, 0.50f, 0.42f, 0.38f, 0.32f },
		/* Spark    */ { false, 1, 1536, 2.0f, 4.4f, 0.25f, 0.80f, 900.f, 1.0f, 0.f, 2.f, 0.4f, 1.9f, 0.f, 0.45f, 0.01f, 6.0f, 0.00f, 1.00f, 0.55f, 0.20f },
		/* Ember    */ { false, 0, 1024, 2.0f, 5.0f, 0.80f, 2.20f, -70.f, 1.4f, 26.f, -1.f, 0.3f, 0.f, 0.f, 0.60f, 0.04f, 6.0f, 0.00f, 1.00f, 0.34f, 0.07f },
		/* Smoke    */ { true,  2, 512, 20.f, 52.f, 1.00f, 2.40f, -65.f, 1.8f, 18.f, -1.f, 2.6f, 0.f, 0.f, 0.85f, 0.06f, 0.08f, 0.72f, 0.20f, 0.19f, 0.20f },
		/* Steam    */ { true,  2, 384, 18.f, 40.f, 0.60f, 1.30f, -120.f, 2.0f, 12.f, -1.f, 2.4f, 0.f, 0.f, 0.90f, 0.08f, 0.08f, 0.20f, 0.70f, 0.76f, 0.80f },
		/* Splash   */ { false, 3, 768, 2.2f, 5.5f, 0.35f, 0.85f, 980.f, 0.6f, 0.f, 2.f, 0.6f, 0.45f, 0.f, 0.30f, 0.01f, 1.1f, 0.35f, 0.30f, 0.62f, 0.75f },
		/* Bubble   */ { false, 4, 384, 3.0f, 8.0f, 0.90f, 2.20f, -130.f, 1.6f, 16.f, -1.f, 1.3f, 0.f, 0.f, 0.12f, 0.10f, 1.0f, 0.06f, 0.45f, 0.85f, 0.95f },
		/* Spore    */ { false, 0, 768, 3.0f, 7.0f, 1.40f, 3.40f, -10.f, 1.6f, 34.f, -1.f, 0.7f, 0.f, 0.f, 0.60f, 0.12f, 1.8f, 0.00f, 0.20f, 0.95f, 0.62f },
		/* Glint    */ { false, 5, 768, 7.0f, 16.f, 0.35f, 0.95f, 0.f, 2.4f, 8.f, -1.f, 0.5f, 0.f, 0.f, 0.60f, 0.08f, 3.2f, 0.00f, 0.85f, 0.95f, 1.00f },
		/* Chip     */ { false, 6, 768, 2.4f, 7.0f, 0.90f, 1.90f, 1100.f, 0.8f, 0.f, 2.5f, 1.0f, 0.f, 16.f, 0.20f, 0.01f, 0.8f, 1.00f, 0.34f, 0.34f, 0.35f },
		/* Splinter */ { false, 7, 640, 7.0f, 17.f, 0.90f, 1.80f, 1050.f, 1.0f, 0.f, 2.5f, 1.0f, 0.f, 15.f, 0.20f, 0.01f, 0.7f, 1.00f, 0.42f, 0.27f, 0.15f },
		/* Blood    */ { false, 3, 640, 2.0f, 5.0f, 0.35f, 0.80f, 980.f, 0.7f, 0.f, 1.5f, 1.2f, 0.60f, 0.f, 0.30f, 0.01f, 0.55f, 0.92f, 0.34f, 0.045f, 0.06f },
		/* Feather  */ { false, 8, 256, 8.0f, 15.f, 1.60f, 3.20f, 90.f, 2.6f, 30.f, 2.f, 1.0f, 0.f, 6.f, 0.20f, 0.03f, 0.7f, 1.00f, 0.70f, 0.68f, 0.62f },
		/* Star     */ { false, 10, 512, 6.0f, 13.f, 0.80f, 1.90f, 20.f, 1.6f, 14.f, -1.f, 0.4f, 0.f, 0.f, 0.60f, 0.06f, 4.0f, 0.00f, 0.80f, 0.88f, 1.00f },
		/* Leaf     */ { false, 9, 384, 7.0f, 15.f, 1.50f, 3.00f, 80.f, 2.2f, 34.f, 2.f, 1.0f, 0.f, 6.f, 0.20f, 0.03f, 0.7f, 1.00f, 0.12f, 0.42f, 0.24f },
		/* Page     */ { false, 13, 256, 11.f, 20.f, 1.90f, 3.80f, 75.f, 2.4f, 46.f, 2.f, 1.0f, 0.f, 5.f, 0.18f, 0.03f, 0.75f, 1.00f, 0.62f, 0.55f, 0.42f },
		/* Frost    */ { false, 14, 768, 4.5f, 11.f, 0.80f, 2.00f, 130.f, 2.2f, 18.f, 2.f, 0.7f, 0.f, 0.f, 0.45f, 0.04f, 1.7f, 0.20f, 0.62f, 0.86f, 1.00f },
		/* Ash      */ { false, 15, 512, 3.0f, 8.5f, 1.30f, 3.00f, -38.f, 1.8f, 38.f, -1.f, 0.8f, 0.f, 5.f, 0.40f, 0.04f, 0.6f, 0.95f, 0.11f, 0.10f, 0.10f },
		/* Coal     */ { false, 16, 384, 3.2f, 8.0f, 1.10f, 2.40f, 1050.f, 0.7f, 0.f, 3.f, 0.9f, 0.f, 13.f, 0.20f, 0.01f, 0.9f, 1.00f, 0.07f, 0.06f, 0.06f },
	};
	// </motes>
	static_assert(UE_ARRAY_COUNT(Rows) == static_cast<int32>(EGloamMote::Count), "one row per kind of particle");

	struct FSkyRow
	{
		int32 Place;                             // a biome, or the number of biomes for the Mooring
		bool bSmoke;
		int32 Shape;
		int32 HowMany;
		float Mode;                              // 1 drifts, 2 drops, 3 rings under the drops, 4 lies flat
		float SizeLow, SizeHigh;
		float Width, Height, Lowest, Beat;
		float DriftX, DriftY, DriftZ, Sway;
		float Stretch, Tumble;
		float Glow, Body;
		float R, G, B;
	};

	// <weather>
	constexpr FSkyRow SkyRows[] =
	{
		// Drowned Halls: dust that lights up in the lamps, and slow drips with their rings.
		{ 0, false, 0, 760, 1.f, 1.8f, 5.0f, 3600.f, 620.f, 6.f, 0.10f, 9.f, 5.f, -4.f, 34.f, 0.f, 0.f, 1.70f, 0.f, 0.95f, 0.76f, 0.50f },
		{ 0, true, 2, 26, 1.f, 150.f, 300.f, 3800.f, 130.f, 0.f, 0.05f, 12.f, -8.f, 0.f, 60.f, 0.f, 0.f, 0.07f, 0.28f, 0.42f, 0.50f, 0.56f },
		{ 0, false, 3, 110, 2.f, 1.8f, 3.0f, 3200.f, 560.f, 2.f, 0.33f, 0.f, 0.f, 0.f, 0.f, 1.10f, 0.f, 1.30f, 0.20f, 0.50f, 0.75f, 0.85f },
		{ 0, false, 11, 110, 3.f, 20.f, 42.f, 3200.f, 560.f, 2.f, 0.33f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.90f, 0.f, 0.50f, 0.75f, 0.85f },
		// Kelp Gardens: glowing spores, leaves on the way down, bubbles.
		{ 1, false, 0, 680, 1.f, 2.6f, 7.0f, 3600.f, 560.f, 6.f, 0.16f, 14.f, -7.f, 9.f, 60.f, 0.f, 0.f, 1.60f, 0.f, 0.22f, 0.95f, 0.60f },
		{ 1, false, 9, 130, 1.f, 10.f, 19.f, 3600.f, 640.f, 4.f, 0.10f, 16.f, 9.f, -30.f, 70.f, 0.f, 0.9f, 0.60f, 1.f, 0.20f, 0.55f, 0.30f },
		{ 1, false, 4, 190, 1.f, 3.0f, 8.5f, 3600.f, 420.f, 4.f, 0.10f, 4.f, 4.f, 62.f, 16.f, 0.f, 0.f, 0.80f, 0.05f, 0.42f, 0.90f, 0.88f },
		{ 1, true, 2, 22, 1.f, 160.f, 300.f, 3800.f, 110.f, 0.f, 0.05f, -9.f, 7.f, 0.f, 60.f, 0.f, 0.f, 0.07f, 0.28f, 0.22f, 0.50f, 0.42f },
		// Boiler Deeps: embers going up, steam and soot.
		{ 2, false, 0, 720, 1.f, 2.2f, 6.0f, 3600.f, 640.f, 4.f, 0.50f, 12.f, 6.f, 78.f, 46.f, 0.f, 0.f, 4.50f, 0.f, 1.00f, 0.32f, 0.06f },
		{ 2, true, 2, 30, 1.f, 150.f, 300.f, 3800.f, 170.f, 0.f, 0.06f, 10.f, 14.f, 14.f, 50.f, 0.f, 0.f, 0.08f, 0.32f, 0.62f, 0.52f, 0.46f },
		{ 2, false, 6, 200, 1.f, 2.2f, 4.6f, 3600.f, 600.f, 4.f, 0.10f, 14.f, -10.f, -26.f, 40.f, 0.f, 1.8f, 0.50f, 1.f, 0.10f, 0.09f, 0.09f },
		// Glass Reef: glints, plankton and light that moves over the floor.
		{ 3, false, 5, 380, 1.f, 8.0f, 18.f, 3600.f, 560.f, 10.f, 0.22f, 5.f, 6.f, 4.f, 30.f, 0.f, 0.f, 1.90f, 0.f, 0.80f, 0.70f, 1.00f },
		{ 3, false, 0, 640, 1.f, 2.2f, 6.0f, 3600.f, 560.f, 6.f, 0.18f, -10.f, 8.f, 6.f, 60.f, 0.f, 0.f, 1.50f, 0.f, 0.36f, 0.80f, 1.00f },
		{ 3, false, 12, 40, 4.f, 260.f, 460.f, 4200.f, 0.f, 3.f, 0.06f, 14.f, 9.f, 0.f, 0.f, 0.f, 0.f, 0.26f, 0.f, 0.35f, 0.68f, 1.00f },
		// Star Vault: slow falling stars, chips of stone that never land, far points of light.
		{ 4, false, 1, 170, 1.f, 5.0f, 9.0f, 3600.f, 900.f, -60.f, 0.08f, -46.f, 28.f, -150.f, 0.f, 2.6f, 0.f, 4.50f, 0.f, 0.60f, 0.78f, 1.00f },
		{ 4, false, 10, 560, 1.f, 5.0f, 12.0f, 3600.f, 760.f, -120.f, 0.20f, 5.f, -4.f, -6.f, 24.f, 0.f, 0.f, 2.60f, 0.f, 0.66f, 0.78f, 1.00f },
		{ 4, false, 6, 170, 1.f, 5.0f, 13.f, 3600.f, 420.f, -40.f, 0.10f, 6.f, 7.f, 3.f, 26.f, 0.f, 0.5f, 0.80f, 1.f, 0.26f, 0.28f, 0.40f },
		// Ink Archive: loose pages on the way down, warm dust between the stacks, ink that hangs in the air, a low dark mist.
		{ 5, false, 13, 95, 1.f, 11.f, 19.f, 3600.f, 700.f, 4.f, 0.08f, 12.f, -9.f, -34.f, 90.f, 0.f, 0.8f, 0.62f, 1.f, 0.60f, 0.52f, 0.38f },
		{ 5, false, 0, 640, 1.f, 1.8f, 5.0f, 3600.f, 600.f, 6.f, 0.10f, 8.f, 6.f, -3.f, 40.f, 0.f, 0.f, 1.70f, 0.f, 1.00f, 0.72f, 0.38f },
		{ 5, false, 3, 150, 1.f, 2.4f, 6.0f, 3600.f, 380.f, 8.f, 0.08f, 5.f, 8.f, 11.f, 44.f, 0.f, 0.f, 0.50f, 0.95f, 0.07f, 0.06f, 0.16f },
		{ 5, true, 2, 24, 1.f, 150.f, 300.f, 3800.f, 100.f, 0.f, 0.05f, -8.f, 10.f, 0.f, 60.f, 0.f, 0.f, 0.05f, 0.32f, 0.30f, 0.28f, 0.40f },
		// Frosted Pumps: snow through the cracked roof, breath that hangs, glints where the light of the sky falls in.
		{ 6, false, 0, 620, 1.f, 2.0f, 4.6f, 3600.f, 700.f, 2.f, 0.10f, 26.f, 14.f, -62.f, 34.f, 0.f, 0.f, 1.50f, 0.10f, 0.78f, 0.88f, 1.00f },
		{ 6, false, 14, 230, 1.f, 5.0f, 10.f, 3600.f, 700.f, 2.f, 0.10f, 22.f, 16.f, -44.f, 52.f, 0.f, 0.f, 1.30f, 0.15f, 0.70f, 0.88f, 1.00f },
		{ 6, true, 2, 34, 1.f, 150.f, 320.f, 3800.f, 110.f, 0.f, 0.06f, 26.f, 12.f, 0.f, 50.f, 0.f, 0.f, 0.10f, 0.34f, 0.62f, 0.74f, 0.84f },
		{ 6, false, 5, 170, 1.f, 7.0f, 15.f, 3600.f, 420.f, 8.f, 0.20f, 6.f, 4.f, 3.f, 24.f, 0.f, 0.f, 1.70f, 0.f, 0.45f, 1.00f, 0.80f },
		// Bellglass Town: slow dust in the sun, a few slips of paper, now and then a glint from a window. Nothing drips here.
		{ 7, false, 0, 720, 1.f, 1.6f, 4.4f, 3600.f, 640.f, 6.f, 0.08f, 7.f, 4.f, 2.f, 44.f, 0.f, 0.f, 1.60f, 0.f, 1.00f, 0.74f, 0.42f },
		{ 7, false, 13, 40, 1.f, 8.0f, 14.f, 3600.f, 620.f, 4.f, 0.08f, 20.f, 9.f, -22.f, 90.f, 0.f, 0.8f, 0.66f, 1.f, 0.66f, 0.56f, 0.44f },
		{ 7, false, 5, 90, 1.f, 6.0f, 13.f, 3600.f, 520.f, 40.f, 0.12f, 3.f, 3.f, 1.f, 18.f, 0.f, 0.f, 1.40f, 0.f, 1.00f, 0.84f, 0.60f },
		// The Sleeper: a warm low mist, soft lights that hang in the air, small bubbles out of the walls.
		{ 8, true, 2, 36, 1.f, 170.f, 340.f, 3800.f, 130.f, 0.f, 0.05f, 10.f, 6.f, 0.f, 60.f, 0.f, 0.f, 0.08f, 0.30f, 0.66f, 0.48f, 0.42f },
		{ 8, false, 0, 520, 1.f, 2.4f, 6.4f, 3600.f, 560.f, 6.f, 0.12f, 6.f, 5.f, 7.f, 60.f, 0.f, 0.f, 1.70f, 0.f, 1.00f, 0.62f, 0.36f },
		{ 8, false, 4, 130, 1.f, 2.6f, 7.5f, 3600.f, 420.f, 4.f, 0.10f, 4.f, 4.f, 40.f, 16.f, 0.f, 0.f, 0.80f, 0.05f, 0.95f, 0.76f, 0.66f },
		// The Salt Stair: dry dust that the wind drives one way, glints on the crust, haze over the ground. Nothing drips.
		{ 9, false, 0, 760, 1.f, 1.6f, 4.2f, 3600.f, 420.f, 4.f, 0.16f, 96.f, 34.f, 1.f, 30.f, 0.6f, 0.f, 1.10f, 0.05f, 0.96f, 0.95f, 0.88f },
		{ 9, false, 5, 210, 1.f, 6.0f, 14.f, 3600.f, 90.f, 4.f, 0.24f, 2.f, 1.f, 0.f, 6.f, 0.f, 0.f, 1.60f, 0.f, 0.92f, 0.97f, 1.00f },
		{ 9, true, 2, 26, 1.f, 170.f, 330.f, 3800.f, 90.f, 0.f, 0.06f, 70.f, 24.f, 0.f, 40.f, 0.f, 0.f, 0.08f, 0.24f, 0.82f, 0.80f, 0.74f },
		// The Rootwell: pale seeds that sink from level to level, drops off the roots with their rings, a damp mist.
		{ 10, false, 0, 520, 1.f, 2.2f, 5.8f, 3600.f, 620.f, 6.f, 0.12f, 5.f, -4.f, -12.f, 56.f, 0.f, 0.f, 1.60f, 0.f, 0.80f, 0.95f, 0.72f },
		{ 10, false, 3, 120, 2.f, 1.8f, 3.2f, 3200.f, 560.f, 2.f, 0.30f, 0.f, 0.f, 0.f, 0.f, 1.10f, 0.f, 1.10f, 0.20f, 0.42f, 0.62f, 0.56f },
		{ 10, false, 11, 120, 3.f, 20.f, 40.f, 3200.f, 560.f, 2.f, 0.30f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.80f, 0.f, 0.42f, 0.62f, 0.56f },
		{ 10, true, 2, 30, 1.f, 160.f, 320.f, 3800.f, 120.f, 0.f, 0.05f, -8.f, 9.f, 0.f, 60.f, 0.f, 0.f, 0.07f, 0.30f, 0.34f, 0.40f, 0.32f },
		// The Mooring: mist over the water, a few slow drops with their rings, sparks from the fire, small lights that wander.
		{ 11, true, 2, 30, 1.f, 170.f, 340.f, 4000.f, 120.f, -10.f, 0.05f, 18.f, 7.f, 0.f, 60.f, 0.f, 0.f, 0.08f, 0.30f, 0.44f, 0.55f, 0.64f },
		{ 11, false, 3, 90, 2.f, 1.8f, 3.0f, 3200.f, 560.f, 2.f, 0.30f, 0.f, 0.f, 0.f, 0.f, 1.10f, 0.f, 1.10f, 0.20f, 0.50f, 0.72f, 0.85f },
		{ 11, false, 11, 90, 3.f, 18.f, 38.f, 3200.f, 560.f, 2.f, 0.30f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.75f, 0.f, 0.50f, 0.72f, 0.85f },
		{ 11, false, 0, 90, 1.f, 3.2f, 6.5f, 3600.f, 260.f, 30.f, 0.24f, 7.f, 9.f, 3.f, 110.f, 0.f, 0.f, 2.60f, 0.f, 1.00f, 0.76f, 0.30f },
		{ 11, false, 0, 300, 1.f, 1.6f, 3.8f, 3600.f, 560.f, 6.f, 0.10f, 12.f, 5.f, 2.f, 40.f, 0.f, 0.f, 1.20f, 0.f, 0.60f, 0.72f, 0.85f },
	};
	// </weather>

	// Every place must have weather, or a new region would stand in empty air.
	constexpr bool HasWeather(int32 Place)
	{
		for (const FSkyRow& Row : SkyRows) { if (Row.Place == Place) { return true; } }
		return false;
	}
	constexpr bool AllHaveWeather()
	{
		for (int32 Place = 0; Place <= static_cast<int32>(EGloamBiome::Count); ++Place) { if (!HasWeather(Place)) { return false; } }
		return true;
	}
	static_assert(AllHaveWeather(), "each biome and the Mooring need rows of weather");

	const FName NowName(TEXT("Now"));
	const FName FocusName(TEXT("Focus"));

	template <typename T>
	T* LoadFx(const TCHAR* Name)
	{
		const FString Package = FString::Printf(TEXT("/Game/Fx/%s"), Name);
		return FPackageName::DoesPackageExist(Package)
			? LoadObject<T>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, Name), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	}
}

FBoxSphereBounds UGloamMoteSet::CalcBounds(const FTransform& BoundTransform) const
{
	return FBoxSphereBounds(BoundTransform.GetLocation(), FVector(24000.0, 24000.0, 3000.0), 34200.0);
}

UGloamMotes::UGloamMotes()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BlockFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SheetFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Block = BlockFinder.Object;
	Sheet = SheetFinder.Object;
}

bool UGloamMotes::Prepare(AActor* InHolder)
{
	using namespace GloamMotesLocal;

	if (Holder)
	{
		return true;
	}
	if (!bLooked)
	{
		bLooked = true;
		MoteBase = LoadFx<UMaterialInterface>(TEXT("M_FxMote"));
		SmokeBase = LoadFx<UMaterialInterface>(TEXT("M_FxSmoke"));
		if (!MoteBase || !Block)
		{
			UE_LOG(LogGloam, Log, TEXT("The particle materials are missing (run Tools/ue_fx.py). Simple sparks are drawn instead."));
		}
	}
	if (!InHolder || !MoteBase || !Block)
	{
		return false;
	}
	Holder = InHolder;
	Sets.SetNum(GloamCount<EGloamMote>());
	Skins.SetNum(GloamCount<EGloamMote>());
	Rings.SetNum(GloamCount<EGloamMote>());
	for (int32 Index = 0; Index < Sets.Num(); ++Index)
	{
		MakeKind(Index);                                     // all at once, so nothing has to be prepared in the middle of a fight
	}
	return true;
}

void UGloamMotes::Forget()
{
	Holder = nullptr;
	Sets.Reset();
	Skins.Reset();
	Rings.Reset();
	Sky.Reset();
	SkySkins.Reset();
	WeatherNow = INDEX_NONE;
}

UGloamMoteSet* UGloamMotes::MakeSet(UMaterialInstanceDynamic* Skin, int32 Room, double Size)
{
	UGloamMoteSet* Set = NewObject<UGloamMoteSet>(Holder);
	Set->SetMobility(EComponentMobility::Movable);
	Set->SetupAttachment(Holder->GetRootComponent());
	Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Set->SetGenerateOverlapEvents(false);
	Set->SetCanEverAffectNavigation(false);
	Set->SetCastShadow(false);
	Set->bReceivesDecals = false;
	Set->bAffectDynamicIndirectLighting = false;
	Set->bAffectDistanceFieldLighting = false;
	Set->bVisibleInRayTracing = false;
	Set->SetNumCustomDataFloats(GloamMotesLocal::NumbersPerMote);
	Set->SetStaticMesh(Block);
	Set->SetMaterial(0, Skin);
	Set->RegisterComponent();
	TArray<FTransform> Places;
	Places.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(Size)), Room);
	Set->AddInstances(Places, false, false, false);          // custom numbers start at zero: such a life is long over
	return Set;
}

void UGloamMotes::Write(UGloamMoteSet& Set, int32 First, TConstArrayView<FTransform> Places, TConstArrayView<float> Numbers)
{
	Set.BatchUpdateInstancesTransforms(First, Places, false, false, true);
	Set.SetCustomData(First, First + Places.Num() - 1, Numbers, false);
}

void UGloamMotes::MakeKind(int32 Index)
{
	const GloamMotesLocal::FRow& Row = GloamMotesLocal::Rows[Index];
	UMaterialInterface* Base = Row.bSmoke && SmokeBase ? SmokeBase.Get() : MoteBase.Get();
	UMaterialInstanceDynamic* Skin = UMaterialInstanceDynamic::Create(Base, this);
	Skin->SetScalarParameterValue(TEXT("Shape"), static_cast<float>(Row.Shape));
	Skin->SetScalarParameterValue(TEXT("Glow"), Row.Glow);
	Skin->SetScalarParameterValue(TEXT("Body"), Row.Body);
	Skin->SetScalarParameterValue(TEXT("Cover"), Row.Body);
	Skin->SetVectorParameterValue(TEXT("Motion"), FLinearColor(Row.Gravity, Row.Drag, Row.Sway, Row.Rest));
	Skin->SetVectorParameterValue(TEXT("Look"), FLinearColor(0.f, Row.Grow, Row.Stretch, Row.Tumble));
	Skin->SetVectorParameterValue(TEXT("More"), FLinearColor(0.f, 0.f, Row.FadeOut, Row.FadeIn));
	if (Index == GloamIndex(EGloamMote::Smoke))
	{
		Skin->SetVectorParameterValue(TEXT("Heat"), FLinearColor(1.1f, 0.30f, 0.05f, 0.f));     // young smoke still has fire in it
	}
	Skins[Index] = Skin;
	Sets[Index] = MakeSet(Skin, Row.Room, GloamMotesLocal::BurstSize);
	Rings[Index].Room = Row.Room;
	Rings[Index].Next = 0;
	Rings[Index].LastEnd = -1.f;
}

void UGloamMotes::Throw(EGloamMote Kind, const FVector& At, const FVector& Direction, int32 Count, float Speed, float Spread, float Scale,
	const FLinearColor& Tint, float Around)
{
	using namespace GloamMotesLocal;

	const int32 Index = GloamIndex(Kind);
	if (!Holder || !Rings.IsValidIndex(Index) || Count <= 0)
	{
		return;
	}
	const FRow& Row = Rows[Index];
	if (!IsValid(Sets[Index]))
	{
		MakeKind(Index);
	}
	UGloamMoteSet* Set = Sets[Index];
	FRing& Ring = Rings[Index];
	if (!Set->IsVisible())
	{
		Set->SetVisibility(true);
	}

	const int32 Many = FMath::Min(Count, Ring.Room / 2);          // one call may never wipe out all the others
	const FVector Way = Direction.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	const double Loose = FMath::Clamp(Spread, 0.f, 1.f);
	const FLinearColor Own = Tint.Equals(FLinearColor::White) ? FLinearColor(Row.R, Row.G, Row.B) : Tint;
	int32 Left = Many;
	while (Left > 0)
	{
		const int32 Batch = FMath::Min(Left, Ring.Room - Ring.Next);
		PlaceBuffer.Reset(Batch);
		NumberBuffer.Reset(Batch * NumbersPerMote);
		for (int32 One = 0; One < Batch; ++One)
		{
			const FVector Wild = FMath::VRand();
			FVector Go = (Way * (1.0 - Loose) + Wild * Loose * 1.1).GetSafeNormal(UE_SMALL_NUMBER, Way) * (Speed * FMath::FRandRange(0.35, 1.0));
			if (Loose > 0.95) { Go = Wild * (Speed * FMath::Sqrt(FMath::FRand())); }
			const float Life = FMath::FRandRange(Row.LifeLow, Row.LifeHigh);
			const float Shade = FMath::FRandRange(0.75f, 1.15f);
			PlaceBuffer.Emplace(FQuat::Identity, At + FMath::VRand() * (Around * FMath::FRand()), FVector(BurstSize));
			NumberBuffer.Append({ Clock, Life, FMath::FRand(), static_cast<float>(Go.X), static_cast<float>(Go.Y), static_cast<float>(Go.Z),
				FMath::FRandRange(Row.SizeLow, Row.SizeHigh) * FMath::Max(Scale, 0.05f), Own.R * Shade, Own.G * Shade, Own.B * Shade });
			Ring.LastEnd = FMath::Max(Ring.LastEnd, Clock + Life);
		}
		Write(*Set, Ring.Next, PlaceBuffer, NumberBuffer);
		Ring.Next = (Ring.Next + Batch) % Ring.Room;
		Left -= Batch;
	}
}

void UGloamMotes::ClearWeather()
{
	for (const TObjectPtr<UGloamMoteSet>& Layer : Sky)
	{
		if (IsValid(Layer)) { Layer->DestroyComponent(); }
	}
	Sky.Reset();
	SkySkins.Reset();
	WeatherNow = INDEX_NONE;
}

void UGloamMotes::SetWeather(int32 Place, bool bBoss)
{
	using namespace GloamMotesLocal;

	const int32 Wanted = Place * 2 + (bBoss ? 1 : 0);
	if (!Holder || Wanted == WeatherNow)
	{
		return;
	}
	ClearWeather();
	WeatherNow = Wanted;
	int32 LayerNumber = 0;
	for (const FSkyRow& Row : SkyRows)
	{
		if (Row.Place != Place)
		{
			continue;
		}
		UMaterialInterface* Base = Row.bSmoke && SmokeBase ? SmokeBase.Get() : MoteBase.Get();
		UMaterialInstanceDynamic* Skin = UMaterialInstanceDynamic::Create(Base, this);
		const float Hurry = bBoss ? 1.7f : 1.f;               // around a boss the air is restless
		Skin->SetScalarParameterValue(TEXT("Shape"), static_cast<float>(Row.Shape));
		Skin->SetScalarParameterValue(TEXT("Glow"), Row.Glow * (bBoss ? 1.3f : 1.f));
		Skin->SetScalarParameterValue(TEXT("Body"), Row.Body);
		Skin->SetScalarParameterValue(TEXT("Cover"), Row.Body);
		Skin->SetScalarParameterValue(TEXT("Flat"), Row.Mode > 2.5f ? 1.f : 0.f);
		Skin->SetVectorParameterValue(TEXT("Motion"), FLinearColor(0.f, 1.f, Row.Sway, -1.f));
		Skin->SetVectorParameterValue(TEXT("Look"), FLinearColor(0.f, 1.f, Row.Stretch, Row.Tumble));
		Skin->SetVectorParameterValue(TEXT("More"), FLinearColor(Row.Mode, 0.f, 0.5f, 0.05f));
		Skin->SetVectorParameterValue(TEXT("Box"), FLinearColor(Row.Width, Row.Height, Row.Lowest, Row.Beat));
		Skin->SetVectorParameterValue(TEXT("Drift"), FLinearColor(Row.DriftX * Hurry, Row.DriftY * Hurry, Row.DriftZ * Hurry, 0.f));

		UGloamMoteSet* Layer = MakeSet(Skin, Row.HowMany, SkySize);
		// Drops and their rings must agree on place and beat, so their layers are dealt from the same cards.
		FRandomStream Cards(Row.Mode > 1.5f && Row.Mode < 3.5f ? 5000 + Row.Place : 9000 + LayerNumber);
		NumberBuffer.Reset(Row.HowMany * NumbersPerMote);
		for (int32 One = 0; One < Row.HowMany; ++One)
		{
			const float PlaceX = Cards.FRand();
			const float PlaceY = Cards.FRand();
			const float Seed = Cards.FRand();
			const float High = Cards.FRand();
			const float Pace = Cards.FRandRange(0.6f, 1.4f);
			const float Size = FMath::Lerp(Row.SizeLow, Row.SizeHigh, FMath::Square(Cards.FRand()));
			const float Shade = Cards.FRandRange(0.5f, 1.2f);
			NumberBuffer.Append({ PlaceX, PlaceY, Seed, High, Pace, 0.f, Size, Row.R * Shade, Row.G * Shade, Row.B * Shade });
		}
		Layer->SetCustomData(0, Row.HowMany - 1, NumberBuffer, false);
		Sky.Add(Layer);
		SkySkins.Add(Skin);
		++LayerNumber;
	}
}

void UGloamMotes::Tick(float DeltaTime, const FVector& Focus)
{
	using namespace GloamMotesLocal;

	if (!Holder)
	{
		return;
	}
	Clock += DeltaTime;
	if (Clock > ClockEnd)
	{
		Clock = 1.f;                                         // once in two hours the particles in the air vanish
		for (int32 Index = 0; Index < Sets.Num(); ++Index)
		{
			if (IsValid(Sets[Index])) { Sets[Index]->DestroyComponent(); }
			Sets[Index] = nullptr;                           // their old numbers would come alive again; made anew when needed
		}
	}
	for (int32 Index = 0; Index < Sets.Num(); ++Index)
	{
		if (!IsValid(Sets[Index]) || !Sets[Index]->IsVisible())
		{
			continue;
		}
		if (Clock > Rings[Index].LastEnd + 5.f)
		{
			Sets[Index]->SetVisibility(false);               // nothing left to draw for a while
		}
		else if (Skins[Index])
		{
			Skins[Index]->SetScalarParameterValue(NowName, Clock);
		}
	}
	for (const TObjectPtr<UMaterialInstanceDynamic>& Skin : SkySkins)
	{
		if (Skin)
		{
			Skin->SetScalarParameterValue(NowName, Clock);
			Skin->SetVectorParameterValue(FocusName, FLinearColor(static_cast<float>(Focus.X), static_cast<float>(Focus.Y), static_cast<float>(Focus.Z), 0.f));
		}
	}
}

int32 UGloamMotes::CountAlive() const
{
	int32 Total = 0;
	for (int32 Index = 0; Index < Rings.Num(); ++Index)
	{
		if (Sets.IsValidIndex(Index) && IsValid(Sets[Index]) && Clock < Rings[Index].LastEnd) { Total += Rings[Index].Room; }
	}
	for (const TObjectPtr<UGloamMoteSet>& Layer : Sky)
	{
		if (IsValid(Layer)) { Total += Layer->GetNumInstances(); }
	}
	return Total;
}
