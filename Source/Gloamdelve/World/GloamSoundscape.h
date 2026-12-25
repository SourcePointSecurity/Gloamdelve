// Round five: what a floor sounds like. UGloamSoundscape reads the facts of the floor ten times a second (region, state, weather, hour,
// journey, water, machine, hatch) and runs the loops of Rules/GloamHums.h accordingly; it also tells the music what mood the floor is
// in, and when to play the short tune of this floor. None of that has to be asked for: whoever changes Info.Below is heard.
//
// What others may call is namespace GloamSound, one line each, from anywhere and at any time; without a sound device, and while the
// samples are still being made, nothing happens. For single sounds UGloamFx::Cue as before; the cues of this round are these:
//
//     DoorOpen DoorShut DoorLocked         a door; a latch that does not give
//     HatchOpen StairWay LadderClimb HoleFall LiftRun        the ways down, and between levels
//     ThunderFar ThunderStrike WindGust    warning at least a second before, stroke, gust
//     WaterRise WaterDrain Plunge AirBell Surfacing          four seconds each way; in, a breath under a bell, out
//     SluiceTurn FurnaceLight FanStart MachineRest           GloamSound::Machine plays these, with the loop that follows
//     GreatBreath                          the Sleeper blows, for three seconds and more, at once
//     SleeperTurn                          four seconds, the first heave after 0.9 s
//     CrustCrack CrustSink                 each step on the salt; it goes
//     BoomSwing                            rope at once, the spar 0.7 s later, stop at 1.55 s
//     RootCreak RootClose BudOpen TapRoot  a door of roots before it moves, and when it shuts
//     PaneFall StreetLamp                  Bellglass
//     WatchBell                            one stroke; GloamSound::Strokes rings as many as the watch has
//     WalkerStep WalkerCall ShoalRush      large animals
//     LineCast FishBite LineHum FishLand   fishing
//     RudderTurn BargeHorn                 the barge
//     StoneShake StoneDrop                 1.5 s before a slab goes; it goes
//     MapTurn                              for CueUi
//
// Version 1.0:
//     ItemLands LandEtched..LandAbyssal TakeFine TakeGrand   finds; Rules/GloamFindSounds.h knows which, and when
//     HitFlesh HitShell HitGlass HitWood HitSoft HitPaper    what a blow lands on, the same header; Hit is brass and tin
//     TonicFound MoteTaken                 picked up by touch
//     HeroHurtHard HeartBeat               a sixth of the hero at once; little health, little air, a friend down
//     GroundFreeze GroundQuench OilPour    the floor turns to ice; water on something hot; before oil lies there
//     WeaponDown WorkHammer WorkDig        somebody gives up; people at their work
//     BlastSmall                           what goes off as a gift of a gem, a power or a path
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamHums.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamSoundscape.generated.h"

class AActor;
class AGloamGameMode;
class UAudioComponent;
class UGloamFx;
class UGloamSoundBank;

namespace GloamSound
{
	// ---- A loop that has a place, until it is ended, its owner goes, or the floor is left. Returns a number, 0: none.
	// Level 0..1; Reach: how far away it is still heard, cm. Give the actor that makes the noise as Owner.
	int32 Hum(const UObject* Owner, EGloamHum Which, const FVector& At, float Level = 1.f, float Reach = 2600.f);
	void Move(const UObject* WorldContext, int32 Number, const FVector& At);
	void Louder(const UObject* WorldContext, int32 Number, float Level);         // 0: silent, but it stays
	void End(const UObject* WorldContext, int32 Number);

	// ---- Things that happen.
	void Machine(const UObject* Owner, EGloamMachineKind Kind, const FVector& At, bool bOn);         // it is set going, or it stops: cue, loop, and the tune of the floor turns
	void Water(const UObject* WorldContext, bool bRises, const FVector& At);     // a sluice, a tide, a sunk level
	void Under(const UObject* WorldContext, bool bUnder);                        // the head of the hero goes under water, or comes up: everything becomes dull. The splash is the caller's. A sunk level is seen by itself
	void Strokes(const UObject* WorldContext, EGloamWatch Watch);                // one to four strokes of the bell. The change of the watch is seen by itself
	void Found(const UObject* WorldContext);                                     // a hidden room, a rare meeting: the tune of the floor, quick and high
	void Play(const UObject* WorldContext, EGloamPhrase Which);                  // any of the five
}

UCLASS()
class UGloamSoundscape : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamSoundscape* Get(const UObject* WorldContext);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return true; }      // only for how loud the air is
	virtual void Deinitialize() override;

	int32 AddSource(const UObject* Owner, EGloamHum Which, const FVector& At, float Level, float Reach);
	void MoveSource(int32 Number, const FVector& At);
	void SetSource(int32 Number, float Level);
	void EndSource(int32 Number);
	void SetMachine(const UObject* Owner, EGloamMachineKind Kind, const FVector& At, bool bOn);
	void SetUnder(bool bUnder);
	void Ring(EGloamWatch Watch);
	void Try(EGloamHum Which, float Level);                 // for the console: this one alone, whatever the floor is. Count: as it was
	void Parade(EGloamCue From = EGloamCue::DoorOpen);      // for the console: every cue from this one on, one after the other
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	// One loop with a place. The list keeps its places: a number is the place and how often it was given away.
	struct FSource
	{
		int32 Number = 0;                                   // 0: free
		EGloamHum Hum = EGloamHum::Count;
		FVector At = FVector::ZeroVector;
		float Level = 1.f;
		float Reach = 2600.f;
		float Now = 0.f;                                    // volume it has at the moment
		int32 Floor = 0;                                    // the number of the floor it belongs to
		TWeakObjectPtr<const UObject> Owner;
		TWeakObjectPtr<UAudioComponent> Voice;
	};
	static constexpr int32 MostSources = 32;
	static constexpr int32 MostVoices = 6;                  // of them heard at once, the loudest

	FSource* FindSource(int32 Number);
	void Free(FSource& Source, float Fade);
	void Look(AGloamGameMode* Mode, UGloamFx& Fx);          // ten times a second: what is there, and what has changed
	void LookAround(const AGloamGameMode& Mode);            // the hatch, the machine and the water next to the hero
	void RunAir(UGloamSoundBank& Bank, float Loud);
	void RunSources(UGloamSoundBank& Bank, float Loud);
	void Hush(float Fade);                                  // everything off
	float VolumeNow() const;

	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Air;    // one for each EGloamHum
	float AirNow[GloamHums::Num] = {};
	GloamHums::FAsk Asked;
	GloamHums::FMix Mix;
	FSource Sources[MostSources];
	int32 Given = 0;                                        // numbers handed out so far
	int32 FloorSeen = 0;                                    // its number; 0: none
	int32 AtFloor = 0;
	bool bArrived = false;
	int32 ToldUnder = 0;                                    // the floor on which somebody uses Under: do not look for ourselves
	bool bUnder = false;
	EGloamWeather LastWeather = EGloamWeather::None;
	EGloamWatch LastWatch = EGloamWatch::Still;
	int32 HatchSources[3] = {};
	int32 WaterSource = 0;
	EGloamHum WaterHum = EGloamHum::Count;
	FVector WaterAim = FVector::ZeroVector;                 // the source glides there: water has no corners
	int32 Looks = 0;
	int32 MachineSource = 0;
	GloamHums::FCalm Calm;
	int32 StrokesLeft = 0;
	float NextStroke = 0.f;
	float Clock = 0.f;
	EGloamHum Tried = EGloamHum::Count;
	float TriedLevel = 0.f;
	int32 ParadeAt = INDEX_NONE;
	float ParadeNext = 0.f;
};
