// What the sign of the practice raft counts (round six, G5): blows, damage a second, crits, stagger, what each skill did, and
// the last runs of up to three builds side by side. Plain types only, so Ahead/Core/Practice tests it without the engine.
//
// A RUN begins with the first blow and is over when nothing has landed for three seconds. Its length is counted in beats: from the
// first blow to the last one and one more pause between them, so that ten blows of 10 half a second apart are 20 a second and
// not 22, and a run of one blow is never divided by nothing.
#pragma once

#include <cstdint>

namespace GloamPracticeCore
{
	inline constexpr float QuietEnds = 3.f;
	inline constexpr float LeastSeconds = 1.f;          // a run is never counted as shorter than this
	inline constexpr float SameBlow = 0.05f;            // what lands this close together was one blow on several bodies
	inline constexpr float FairSeconds = 5.f;           // shorter runs are shown, but never compared
	inline constexpr float BestSpan = 5.f;
	inline constexpr int BestParts = 20;                // the span in quarters of a second
	inline constexpr int MostSkills = 512;              // by the number of EGloamSpell; 0: fire, companions, things of the room
	inline constexpr int KeptRuns = 6;
	inline constexpr int Builds = 3;                    // A, B, C

	enum class EState : uint8_t { Plain, Wet, Oiled, Cold, Count };
	struct FTargets
	{
		int Floor = 1;
		int Crowd = 8;
		EState State = EState::Plain;
		bool bStrikes = true;
		bool Same(const FTargets& B) const
		{
			return Floor == B.Floor && Crowd == B.Crowd && State == B.State && bStrikes == B.bStrikes;
		}
	};

	struct FRun
	{
		int Number = 0;                                 // 1, 2, 3 ... of this visit; 0: there is none
		int Build = 0;
		FTargets Targets;
		double Began = 0.0;
		double Last = 0.0;
		int Beats = 0;
		double Sum = 0.0;
		double Wasted = 0.0;                            // past the last point of health of whoever fell
		int Hits = 0;
		int Crits = 0;
		int Falls = 0;                                  // of the crowd, and how often a large one would have fallen
		int Openings = 0;                               // full stagger bars
		int BlowsTaken = 0;
		double Taken = 0.0;
		int Deaths = 0;                                 // that did not happen
		double Best = 0.0;                              // most damage within five seconds
		float BySkill[MostSkills] = {};
		int HitsBySkill[MostSkills] = {};

		float Seconds() const;
		float PerSecond() const;
		float BestPerSecond() const;                    // of the best five seconds; the whole run when it was shorter
		float CritShare() const { return Hits > 0 ? static_cast<float>(Crits) / static_cast<float>(Hits) : 0.f; }
		float ShareOf(int Skill) const;
		bool IsFair() const { return Seconds() >= FairSeconds; }
		int Top(int* Out, int Room) const;              // the skills that did most, the best first; returns how many
	};

	class FMeter
	{
	public:
		void Clear();                                   // everything, also what was kept
		void SetBuild(int Which);                       // ends the run: it belongs to the build it began with
		int Build() const { return BuildNow; }
		void SetTargets(FTargets Next);                // keep history, compare only on this setup

		// Now: seconds of play, never the clock on the wall, so that a pause costs nothing.
		void Struck(double Now, int Skill, float Amount, float Wasted, bool bCrit, bool bOwnBlow);  // bOwnBlow false: a tick of fire, no hit
		void Fell(double Now);
		void Opened(double Now);
		void Took(double Now, float Amount, bool bDeadly);
		bool Step(double Now);                          // true when a run has just ended

		bool IsRunning() const { return bRunning; }
		const FRun& Run() const { return bRunning ? Current : Kept(0); }    // the one that runs, else the last
		int NumKept() const { return Count; }
		const FRun& Kept(int Back) const;               // 0: the newest
		const FRun* BestOf(int Which) const;            // the fair run with most damage a second; null: none yet
		bool Compare(int& OutBetter, int& OutOther, float& OutMore) const;  // the two best builds; false until two have a fair run

	private:
		void Begin(double Now);
		void End();

		FRun Current;
		FRun Runs[KeptRuns];                            // the newest at At - 1
		FRun Champions[Builds];                         // outlast the six
		int At = 0;
		int Count = 0;
		int Number = 0;
		int BuildNow = 0;
		FTargets Targets;
		bool bRunning = false;
		double Parts[BestParts] = {};                   // damage of the last quarters of a second
		int64_t PartNow = 0;
		double Rolling = 0.0;
	};

	// ---- What stands on the raft, in cm around its middle. +X and +Y lie away from the camera.
	enum class EDummy : uint8_t { Crowd, Large, Striker, Count };

	struct FSpot { float X = 0.f; float Y = 0.f; };
	inline constexpr int CrowdSizes[] = { 4, 8, 12 };
	inline constexpr int MostCrowd = 12;
	inline constexpr float StandsUp = 1.5f;             // seconds until one of the crowd is back
	inline constexpr float StrikeWarn = 0.95f;          // every blow of the striker is announced this long
	inline constexpr float SlamRadius = 170.f;
	inline constexpr float ThrustLong = 620.f;
	inline constexpr float ThrustHalf = 70.f;
	inline constexpr float RingRadius = 230.f;
	inline constexpr float StrikeFar = 1000.f;          // it leaves whoever stands further away alone
	inline constexpr int GrownLevel = 150;              // all native skill ranks available
	inline constexpr int NextLesson(int Level)
	{
		constexpr int Stops[] = { 40, 80, 120, GrownLevel };
		for (int Stop : Stops) { if (Level < Stop) { return Stop; } }
		return Level;
	}
	inline constexpr int LeastFloor = 1;
	inline constexpr int MostFloor = 360;              // one whole circuit, including the final keeper

	inline constexpr FSpot OilSpots[] = { { -180.f, 1273.f }, { -560.f, 1150.f }, { 880.f, 1120.f }, { 1120.f, 880.f } };     // two in the crowd, two at the large one

	FSpot MiddleOf(EDummy Which);
	FSpot CrowdSpot(int Index, int Size);               // rings, never closer than two bodies
	const char* StateName(EState State);
	float WalkOut(float Radius);                        // seconds a hero of 500 cm/s needs out of the middle of such a mark
}
