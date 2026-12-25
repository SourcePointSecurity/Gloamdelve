// The barge (round five, 5-D8): its deck, its fourteen stretches, its three forks and its clock. The floor travels: the deck stands
// still and the tunnel goes by, so everything that walks, flies or strikes works as on any other floor. Pure: no world, no actors.
//
// A ride: the opening, then three arms with a fork before each, then the landing. At every fork one side is a fight and the other a
// danger or a gain. The sign stands eight seconds before the fork, and the rudder may be pulled until the bow is in.
#pragma once

#include "World/GloamLayout.h"

namespace GloamBargeRules
{
	inline constexpr int32 Forks = 3;
	inline constexpr float Opening = 26.f;              // seconds until the first fork
	inline constexpr float ArmSeconds = 52.f;
	inline constexpr float SignLead = 8.f;
	inline constexpr float Landing = 12.f;              // the bank comes nearer, nothing happens any more
	inline constexpr float QuietEnd = 5.f;              // no new blow this close to the end of an arm
	inline constexpr float OpeningShare = 0.12f;        // of a floor's foes
	inline constexpr float TollMost = 30.f;             // a chain across the canal holds the barge no longer than this
	inline constexpr int32 MostUp = 14;                 // nobody climbs on board while so many stand on it
	constexpr float ForkAt(int32 Fork) { return Opening + ArmSeconds * Fork; }
	inline constexpr float RideSeconds = Opening + ArmSeconds * Forks + Landing;

	// The deck: nine cells by four. Along runs to the bow, Aside to the right.
	inline constexpr int32 Long = 9;
	inline constexpr int32 Wide = 4;
	inline constexpr int32 Water = 3;                   // closed cells around it
	inline constexpr float HalfLong = Long * GloamConst::CellSize * 0.5f;
	inline constexpr float HalfWide = Wide * GloamConst::CellSize * 0.5f;

	enum class EStretch : uint8
	{
		Boarders, Captain, Harpoons, Toll, Swarm, Wreck, Dark,              // fights
		Beams, Cargo, Quiet, Rockfall, Wheels, Narrows, Lamps,              // dangers and gains
		Count
	};
	inline constexpr int32 Fights = 7;

	enum class EBlow : uint8 { None, Beam, Wall, Wheel, Harpoon, Rock, Count };
	enum class EThing : uint8 { None, Crate, Lamp, Post, Count };           // what goes by and can be struck

	struct FRow
	{
		EStretch Kind;
		const TCHAR* Id;                                // for the console
		const TCHAR* Sign;                              // on the post before the fork
		const TCHAR* Says;                              // once the barge is in
		float Share;                                    // of a floor's foes, over all waves
		int32 Waves;
		int32 Most;                                     // in one wave
		float Health;                                   // of each
		bool bElite;                                    // one with a name comes first
		EBlow Blow;
		float BlowEvery;
		EThing Thing;
		float ThingEvery;
		float Light;                                    // of the lamps on board
		float Heal;                                     // of his health, over the whole arm
	};
	const FRow& RowOf(EStretch Kind);
	inline bool IsFight(EStretch Kind) { return static_cast<int32>(Kind) < Fights; }
	EStretch FindStretch(const FString& Id);                   // Count when there is none
	float WaveAt(const FRow& Of, int32 Wave);          // seconds into the arm

	// Every blow of the tunnel is a band along the deck, a band across it, or a circle. All are shown on the deck for Warn seconds.
	struct FBlowRow
	{
		float Half;                                     // of the band, or the radius
		float Warn;
		float Harm;                                     // of the hero's health
		float Push;
		bool bAcross;
		bool bCircle;
		float Speed;                                    // how fast it comes along the deck once the warning is over; 0: all of it at once
	};
	const FBlowRow& BlowOf(EBlow Kind);
	float WayOut(EBlow Kind);                           // the longest way out of one, with a rail on the other side
	float LaneOf(EBlow Kind, float HeroAside, float Dice);          // where a band along the deck lies; Dice 0 to 1
	inline constexpr float FoeHarm = 0.35f;             // of a foe's health: the tunnel is on nobody's side

	struct FPlan
	{
		EStretch Arms[Forks * 2] = {};                  // left and right of each fork
		bool bRudderRight = false;                      // how it stands when he comes
		bool bAlongX = true;                            // which way the bow points: +X or +Y, both away from the camera
	};
	FPlan MakePlan(int32 Seed);
	inline EStretch ArmOf(const FPlan& Plan, int32 Fork, bool bRight) { return Plan.Arms[Fork * 2 + (bRight ? 1 : 0)]; }
	FString CheckPlan(const FPlan& Plan);                   // empty when it keeps every promise

	FGloamLayout Deck(int32 Seed, int32 Floor, bool bAlongX);
	FIntPoint DeckCell(int32 Along, int32 Aside, bool bAlongX);        // Along 0 is the stern, Aside 0 the left rail
	FVector DeckPoint(const FVector& Middle, double Along, double Aside, bool bAlongX);
	TArray<FIntPoint> LooseCells(int32 Seed, bool bAlongX);  // cells by the rail where crates and lamps of the region may stand

	// Where it is in its ride. Hold counts apart, so the clock never runs while a chain bars the way.
	struct FClock
	{
		float Ride = 0.f;
		float Hold = 0.f;                               // of the toll, in this arm
		int32 Taken = 0;                                // forks behind it
		bool bRight = false;                            // the rudder
		uint8 Turns = 0;                                // one bit for each fork: went right

		int32 Arm() const { return Taken - 1; }         // INDEX_NONE in the opening
		float ArmClock() const { return Taken > 0 ? Ride - ForkAt(Taken - 1) : Ride; }
		float ToFork() const { return Taken < Forks ? ForkAt(Taken) - Ride : RideSeconds - Landing - Ride; }
		bool IsSigned() const { return Taken < Forks && ToFork() <= SignLead; }
		bool IsNear() const { return Taken >= Forks && Ride >= RideSeconds - Landing; }
		bool IsOver() const { return Ride >= RideSeconds; }
		EStretch Now(const FPlan& Plan) const;          // Count in the opening and at the landing
		bool Step(float DeltaTime, bool bHeld);         // true when a fork has just been taken
		void Repair();                                  // whatever a save says
	};
}
