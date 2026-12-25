// Round five, 5-B5: three conditions for every region. A floor is as always one time in four, else it lies in one of the three
// states of its region: "Boiler Deeps, gone cold". A condition changes light and colour, one rule, and who lives there. It makes
// use of the pieces the region has.
//
// Here stand the table and the plain rules. What a condition does to the plan of a floor is World/GloamFloorPlan, what moves and
// burns while one plays is World/GloamFloorState.
#pragma once

#include "GloamTypes.h"

// What lies on a cell of the floor because of a condition.
enum class EGloamSoak : uint8 { None, Water, Ink, Oil, Weed, Count };

namespace GloamConditions
{
	inline constexpr int32 EachRegion = 3;
	inline constexpr int32 FromFloor = 2;               // the first floor of a life is as always
	inline constexpr float PlainShare = 0.25f;

	// The one rule that is its own.
	enum class ERule : uint8
	{
		LowWater, HighWater, Silted,
		InFlower, DyingBack, Overgrown,
		GoneCold, Overpressure, Leaking,
		Singing, Broken, Milky,
		Stopped, Turning, FallenStar,
		InkFlood, Burnt, GoodOrder,
		Thaw, DeepFreeze, PumpsRunning,
		LampsLit, LampsOut, CrackedBell,
		Dreaming, Restless, Feverish,
		DustWind, Mirror, NightFrost,           // the Salt Stair
		InBud, Drought, RootWar,                // the Rootwell
		Count
	};

	struct FTaste { EGloamFoeKind Kind; float Share; };

	struct FRow
	{
		FName Id;                                       // saved
		ERule Rule = ERule::Count;
		EGloamBiome Biome = EGloamBiome::Count;
		FText Name;                                     // "Gone Cold"
		FText After;                                    // "gone cold": stands behind the name of the region
		FText Line;                                     // one sentence for the plate: what is different
		FText Under;                                    // one short line on arrival

		// Light and air: factors on what the region has.
		FLinearColor Mist = FLinearColor::White;        // colour of the fog
		FLinearColor Light = FLinearColor::White;       // of the two suns
		FLinearColor Lamp = FLinearColor::White;        // of the lamps
		float Fog = 1.f;                                // density
		float Lamps = 1.f;                              // strength of all lamps
		float Colour = 1.f;                             // saturation

		// Rules in one number.
		float HeroPace = 1.f;                           // on soaked cells, or everywhere when nothing is soaked
		float FoePace = 1.f;
		bool bLargeWade = false;                        // large foes do not mind
		float Wake = 1.f;                               // how far foes notice somebody
		float Hazards = 1.f;                            // how fast the clock of the region's hazards runs. The warning is never shorter
		int32 MoreSecrets = 0;                          // hidden rooms on top
		int32 BareRooms = 0;                            // rooms that would be hidden and lie open
		EGloamSoak Soak = EGloamSoak::None;
		float SoakShare = 0.f;                          // of the open cells
		bool bSoakRooms = true;                         // whole rooms; else single patches
		TArray<FTaste> Foes;                            // how much more often a kind turns up; the others stay at 1
	};

	const TArray<FRow>& Rows();
	const FRow* Find(FName Id);                         // null for None and for a name nobody knows
	const FRow& Of(ERule Rule);
	TArray<const FRow*, TInlineAllocator<3>> In(EGloamBiome Biome);

	// The state a floor with this number is in. Pure; None: as always.
	FName Pick(EGloamBiome Biome, int32 Floor, int32 Seed);

	FText Place(EGloamBiome Biome, FName Condition);    // "Boiler Deeps, gone cold"
	float FoeTaste(FName Condition, EGloamFoeKind Kind);

	// The slower somebody walks, the longer a blow must announce itself. A factor on every wind-up while the hero is held back.
	// Pull: a current that carries him, cm/s.
	float WarnShare(float HeroPace, float Pull = 0.f);

	// ---- The numbers of what hurts, moves or helps. All warnings leave half a second to look up and then a walk out of the mark.
	inline constexpr float FireReach = 130.f;           // a patch of oil or dry weed
	inline constexpr float FireWarn = 0.8f;             // from the spark to the flame
	inline constexpr float FireLasts = 2.6f;
	inline constexpr float FireNext = 460.f;            // the next patch that catches
	inline constexpr float FireEvery = 0.5f;
	inline constexpr float FireShare = 0.35f;           // of a hazard's blow, each time
	inline constexpr float FireRest = 22.f;             // dry weed grows no more, oil comes back
	inline constexpr float SongReach = 160.f;           // volt out of a crystal
	inline constexpr float SongWarn = 0.9f;
	inline constexpr float SongNext = 900.f;
	inline constexpr int32 SongMost = 5;                // crystals one blow wakes
	inline constexpr float SongRest = 5.f;
	inline constexpr float SongShare = 0.9f;
	inline constexpr float BookReach = 140.f;           // a shelf lets go
	inline constexpr float BookWarn = 1.0f;
	inline constexpr float BookFirst = 5.f;
	inline constexpr float BookLast = 8.f;
	inline constexpr float BookShare = 0.7f;
	inline constexpr float PeaceSeconds = 10.f;         // a valve quiets every vent
	inline constexpr float CurrentPull = 120.f;         // cm/s
	inline constexpr float LampSeconds = 60.f;
	inline constexpr float LampReach = 900.f;
	inline constexpr float LampWake = 0.8f;             // in a lit street foes notice one 20% later
	inline constexpr float LampShy = 0.65f;             // pace of those that cannot bear light, while they stand in it
	inline constexpr float SpreadEvery = 20.f;          // the leaks reach the next cells
	inline constexpr int32 SpreadCells = 3;
	inline constexpr float DreamBreath = 35.f;
	inline constexpr float RestlessCalls = 2.f;         // how much further a noise carries
	inline constexpr float FeverFire = 1.15f;
	inline constexpr float SteamReach = 150.f;
	inline constexpr float SteamWarn = 1.0f;
	inline constexpr float SteamFirst = 6.f;
	inline constexpr float SteamLast = 10.f;
	inline constexpr float SteamShare = 0.8f;
	inline constexpr float StarWarn = 0.9f;             // the ring of fire around the fallen star
	inline constexpr float StarBurns = 1.8f;
	inline constexpr float StarRests = 2.6f;
	inline constexpr float StarReach = 125.f;
	inline constexpr float SlideStart = 1.7f;           // seconds to full speed and to a stop, as factors
	inline constexpr float SlideStop = 3.2f;
	inline constexpr float PatrolPace = 0.42f;          // of a foe's own speed
	inline constexpr int32 SiltBlows = 3;
	inline constexpr float MilkyFeels = 520.f;          // a crystal glows when somebody is this near
	// Round five, the two lands. Whoever builds them reads these; nothing else may hold a second copy.
	inline constexpr float DustSight = 600.f;           // Dust Wind: nobody sees further, neither the hero nor a foe
	inline constexpr float CrustHolds = 2.f;            // Night Frost: how much longer the crust holds
	inline constexpr float BudHeals = 0.03f;            // In Bud: of all health, for each bud
	inline constexpr float DoorsEvery = 90.f;           // the root doors change, in Root War twice as often
	inline constexpr float DoorsAtWar = 45.f;
	inline constexpr float DoorsCreak = 5.f;            // heard before every change

	bool AllFair();                                     // the numbers above against 500 cm/s and half a second
	bool IsLightShy(EGloamFoeKind Kind);
	bool IsLarge(float CapsuleRadius);
}
