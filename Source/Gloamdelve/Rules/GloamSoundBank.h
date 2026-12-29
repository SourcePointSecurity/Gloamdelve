// All sound of the game, made from sine waves and noise while the title screen is up. No samples; every note is thrown by our own dice.
// Private to package 7: everyone else plays sound through UGloamFx.
#pragma once

#include "GloamTypes.h"
#include "GloamVoices.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tasks/Task.h"
#include "GloamSoundBank.generated.h"

class USoundAttenuation;
class USoundConcurrency;
class USoundWavePCMBuffer;

// Short loops for tests and quick listening. The music of the game is made of the layers in GloamVoices.h.
enum class EGloamLoop : uint8 { Title, UpperFloors, LowerFloors, Boss, Count };

// Pure sample making: no engine objects, safe on any thread, the same input always gives the same samples.
namespace GloamSynth
{
	inline constexpr int32 CueRate = 48000;                // of the short ones; see RateOf
	inline constexpr int32 LoopRate = MusicRate;
	inline constexpr int32 MostVariants = 6;

	int32 Variants(EGloamCue Which);                       // four and more for what is heard often, so it does not drill
	int32 RateOf(EGloamCue Which);                         // samples per second; long sounds have little treble and need fewer
	TArray<int16> BakeCue(EGloamCue Which, int32 Variant);
	TArray<int16> BakeLoop(EGloamLoop Which);              // one ear of a pulse layer, 24 s
	float Loudness(EGloamCue Which);                       // relative play volume, 0..1
}

struct FGloamBakery;
namespace GloamSoundBankLocal { struct FBaked; }

UCLASS()
class UGloamSoundBank : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UGloamSoundBank* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void Collect();                                        // turns finished samples into playable waves, a few per call; cheap when idle

	// Null while the sound is still being made, or when the same one played a moment ago. Never the same variant twice running.
	USoundWavePCMBuffer* PickCue(EGloamCue Which);
	USoundWavePCMBuffer* PickVoice(EGloamFoeKind Who, EGloamVoice What);
	USoundWavePCMBuffer* PickStep(EGloamSurface Surface, bool bHeavy);
	USoundWavePCMBuffer* PickFar(int32 Place);             // a biome, or GloamSynth::HomePlace
	USoundWavePCMBuffer* PickFar(EGloamFar Which);         // this one, for what the state or the weather of a floor adds
	USoundWavePCMBuffer* PickMurmur(EGloamFolk Who);

	// Music is made for one place at a time, see GloamSynth::MusicPlaces.
	void WantMusic(int32 Place, int32 Floor = 0, int32 Seed = 0);
	bool MusicReady(int32 Place, uint64 Key) const;
	USoundWavePCMBuffer* PickMusic(int32 Place, EGloamLayer Layer) const;

	// Round five: loops are made when somebody asks for the first time, and forgotten when nobody has asked for a few minutes.
	USoundWavePCMBuffer* PickHum(EGloamHum Which);         // null: not yet
	void WantPhrases(int32 Place, int32 Seed);             // the five short tunes of a floor; those of the floor before go
	USoundWavePCMBuffer* PickPhrase(EGloamPhrase Which) const;

	USoundConcurrency* LimitFor(EGloamCue Which);
	USoundConcurrency* VoiceLimit(EGloamFoeKind Who);
	USoundConcurrency* StepLimit();
	USoundConcurrency* MurmurLimit();                      // one person at a time
	USoundAttenuation* GetFalloff() const { return Falloff; }
	USoundAttenuation* GetWideFalloff() const { return WideFalloff; }      // for giants and distant noises
	USoundAttenuation* GetWhereabouts() const { return Whereabouts; }      // direction only; whoever plays it sees to how loud
	FString Report() const;                                // how many sounds are ready and how much memory they take

private:
	USoundWavePCMBuffer* PickFrom(int32 Family, int32 First, int32 Count, double Guard);
	USoundConcurrency* MakeLimit(int32 Most);
	void Launch(int32 Workers);
	void TakeLater(GloamSoundBankLocal::FBaked& Baked);

	UPROPERTY() TArray<TObjectPtr<USoundWavePCMBuffer>> Waves;        // cues, voices, steps, distant noises, murmurs: see the offsets in the cpp
	UPROPERTY() TArray<TObjectPtr<USoundWavePCMBuffer>> MusicWaves;   // all layers of a place next to each other
	UPROPERTY() TArray<TObjectPtr<USoundWavePCMBuffer>> HumWaves;
	UPROPERTY() TArray<TObjectPtr<USoundWavePCMBuffer>> PhraseWaves;
	UPROPERTY() TArray<TObjectPtr<USoundConcurrency>> Limits;         // cues, then voices, then steps, then murmurs
	UPROPERTY() TObjectPtr<USoundAttenuation> Falloff;
	UPROPERTY() TObjectPtr<USoundAttenuation> WideFalloff;
	UPROPERTY() TObjectPtr<USoundAttenuation> Whereabouts;
	TArray<double> LastPlayed;                                        // per family of variants
	TArray<int32> LastVariant;
	TArray<double> HumAsked;                                          // when last; below zero: neither made nor being made
	int32 PhrasePlace = INDEX_NONE;
	int32 PhraseSeed = 0;
	TArray<uint64> MusicKeys;                                        // floor and seed per location
	TArray<int32> Places;                                             // music that is kept or being made, newest last
	TSharedPtr<FGloamBakery, ESPMode::ThreadSafe> Bakery;
	TArray<UE::Tasks::FTask> BakeTasks;
	int64 Bytes = 0;
	int32 Collected = 0;
	double Began = 0.0;
	double Finished = 0.0;
	double LastVoice = -1.0;
};
