// Pooled visual effects and generated sound. Safe to call at any time; does nothing without a render device.
// OWNER: package 7. Public section is frozen; the owner may add private members.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamHums.h"
#include "Subsystems/WorldSubsystem.h"
#include "Templates/Function.h"
#include "GloamFx.generated.h"

class AActor;
class UAudioComponent;
class UGloamMotes;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UReverbEffect;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class UGloamFx : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamFx* Get(const UObject* WorldContext);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return true; }                    // for the volume sliders only
	virtual void Deinitialize() override;

	// One-shot shapes. Locations are world space; the floor is Z = 0.
	void Burst(const FVector& At, float Radius, EGloamElement Element, float Strength = 1.f);
	void Ring(const FVector& At, float Radius, float Seconds, EGloamElement Element);      // grows from 0 to Radius
	void Beam(const FVector& From, const FVector& To, float Width, float Seconds, EGloamElement Element);
	void Sparks(const FVector& At, const FVector& Direction, int32 Count, EGloamElement Element);

	// Warnings for enemy attacks. They fill up over Seconds, then vanish. The handle cancels one early.
	int32 WarnCircle(const FVector& At, float Radius, float Seconds);
	int32 WarnLine(const FVector& From, const FVector& To, float Width, float Seconds);
	void CancelWarning(int32 Handle);
	// For marks whose countdown belongs to an actor. Unguided effects
	// (including dropped barrels) retain the world clock.
	void SyncWarning(int32 Handle, float Remaining);
	void SyncWindup(int32 Handle, float Elapsed);
	// Round six: the warnings that are on the floor now, for whoever has to leave them as the hero does. Half: radius, or half the width.
	void EachWarning(TFunctionRef<void(const FVector& From, const FVector& To, float Half, bool bLine, float Age, float Left)> See) const;

	// Lasting floor marks (pools, burning ground).
	int32 Pool(const FVector& At, float Radius, float Seconds, EGloamElement Element);
	void MovePool(int32 Handle, const FVector& At);
	void EndPool(int32 Handle);

	// Particles. Thousands are fine: the vertex shader moves them. Speed is along Direction, cm/s; Spread 0..1.
	void Motes(EGloamMote Kind, const FVector& At, const FVector& Direction, int32 Count, float Speed = 200.f, float Spread = 0.5f,
		float Scale = 1.f, const FLinearColor& Tint = FLinearColor::White);
	int32 Trail(EGloamMote Kind, USceneComponent* Follow, float PerSecond, float Scale = 1.f, const FLinearColor& Tint = FLinearColor::White);
	void EndTrail(int32 Handle);                                                            // also ends by itself when Follow goes
	void SetWeather(EGloamBiome Biome, bool bBoss);                                         // drifting particles around the camera
	void Scar(const FVector& At, float Radius, EGloamElement Element);                      // fading mark on the floor
	void Arc(const FVector& At, const FVector& Facing, float Radius, float Degrees, float Seconds, EGloamElement Element);  // melee sweep
	void FallOf(const FVector& At, float Size, EGloamElement Killer, bool bElite);           // ash, ice chips, sparks or dust. Size: radius of the body, cm
	int32 LootBeam(const FVector& At, EGloamRarity Rarity);                                 // end it with EndPool
	int32 LockMark(USceneComponent* On, float Radius);                                      // end it with EndPool
	void Haze(const FVector& At, float Radius, float Seconds);                              // hot air bends the picture
	int32 Chain(USceneComponent* From, USceneComponent* To, EGloamElement Element, float Sheds = 1.f);     // a line that follows both ends; EndPool ends it. Sheds: share of the usual sparks
	void Murmur(EGloamFolk Who, const FVector& At);                                         // wordless speech
	void SetHome(bool bOn);                                                                 // weather, water and music of the Mooring

	// Sound with many variants, never the same one twice running.
	void Footstep(const FVector& At, EGloamSurface Surface, float Weight);                  // Weight 0..1
	void Voice(EGloamFoeKind Who, EGloamVoice What, const FVector& At);
	void SetSoundscape(EGloamBiome Biome, bool bBoss, float Danger);                        // random distant sounds and music layers; Danger 0..1
	void SetMood(const FGloamMood& Wanted);                                                 // what the floor does to the music: World/GloamSoundscape tells it
	void Phrase(EGloamPhrase Which);                                                        // a short tune of this floor over the music. A minute at most until it is ready, else it is left out
	float GetDangerNow() const { return DangerNow; }                                        // as the music has it: up in a second, down in ten
	EGloamSurface Underfoot(EGloamSurface Surface) const;                                   // what lies on it: snow

	// Sound.
	void Cue(EGloamCue Which, const FVector& At, float Pitch = 1.f);
	void CueUi(EGloamCue Which);
	void SetAmbience(int32 Floor, bool bBoss);                                             // floor 0 = title screen

	// For the console and the tours.
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;    // play worlds only

private:
	// The last four are drawn by our own shaders from /Game/Fx. The first four are the simple shapes used while those are missing.
	enum class EShape : uint8 { Shell, Ring, Disc, Beam, Mark, Ribbon, Blast, Haze, Count };
	enum class EKind : uint8 { Burst, Ring, Beam, WarnCircle, WarnLine, Pool, Scar, Arc, Loot, Lock, Chain, Haze };

	// One running effect. It borrows up to two parts from the pool.
	struct FEffect
	{
		EKind Kind = EKind::Burst;
		int32 Handle = 0;
		float Age = 0.f;
		float Life = 1.f;
		uint64 WarningFrame = 0;            // only used by the two warning shapes
		FVector From = FVector::ZeroVector;
		FVector To = FVector::ZeroVector;   // for a melee sweep: the direction it faces
		float Radius = 0.f;                 // half the width for lines
		float Strength = 1.f;
		float Lift = 0.f;                   // small height step, so overlapping floor marks do not flicker
		float Degrees = 0.f;
		float Seed = 0.f;
		float Owed = 0.f;                   // parts of a particle not yet thrown
		FLinearColor Colour = FLinearColor::White;
		EGloamElement Element = EGloamElement::Force;
		TWeakObjectPtr<USceneComponent> OnFrom;     // for what follows somebody: a lock mark or a chain
		TWeakObjectPtr<USceneComponent> OnTo;
		int32 Main = INDEX_NONE;            // indices into Parts
		int32 Rim = INDEX_NONE;
	};

	struct FTrail
	{
		int32 Handle = 0;
		EGloamMote Kind = EGloamMote::Dust;
		TWeakObjectPtr<USceneComponent> Follow;
		float PerSecond = 0.f;
		float Scale = 1.f;
		float Owed = 0.f;                   // parts of a particle not yet thrown
		FLinearColor Tint = FLinearColor::White;
		FVector Last = FVector::ZeroVector;
	};

	struct FSpark
	{
		FVector At = FVector::ZeroVector;
		FVector Speed = FVector::ZeroVector;
		float Left = 0.f;                   // seconds
		float Life = 1.f;
		float Size = 1.f;
	};

	struct FFlash
	{
		float Left = 0.f;
		float Life = 1.f;
		float Peak = 0.f;
	};

	bool Prepare();                                                                         // makes the pool actor; false when nothing can be drawn
	void Forget();
	int32 TakePart(EShape Shape, int32 Rank);                                               // may end a less important effect
	void FreePart(int32& Part);
	void PlacePart(int32 Part, const FTransform& Where, const FLinearColor& Colour, float Alpha, float Glow);
	void Draw(FEffect& Effect);
	void EndEffect(int32 Index);
	int32 FindEffect(int32 Handle) const;
	int32 Begin(FEffect&& Effect, EShape Main, bool bRim, EShape RimShape);                 // returns the handle, 0 when nothing was made
	void FlashLight(const FVector& At, const FLinearColor& Colour, float Radius, float Peak, float Seconds);
	void TickSparks(float DeltaTime);
	void TickLights(float DeltaTime);
	void TickTrails(float DeltaTime);
	void TickSoundscape();
	void TickPhrase(double Now);
	void Shade(UAudioComponent& Layer) const;                                               // pitch and dullness of the mood
	void KeepUp(FEffect& Effect) const;                                                     // moves with its ends, or starts to fade when one is gone
	void Shed(FEffect& Effect, float DeltaTime);                                            // embers and smoke of what burns for a while
	void Blast(const FVector& At, float Radius, EGloamElement Element, float Strength, float Seconds);      // the shape of a burst alone
	void BendAir(const FVector& At, float Radius, float Seconds, float Strength);
	static int32 RankOf(EKind Kind);
	static bool IsHeld(EKind Kind);                                                         // stays until EndPool
	static float HeldShare(const FEffect& Effect);                                          // fading in and out of such a thing, 0..1
	FVector EyePoint() const;
	int32 SoundPlaceNow() const;
	void PlaceMark(int32 Part, const FTransform& Where, const FEffect& Effect, float Shape, float Share, float Alpha, float Glow, float Long);
	void PlaceRibbon(int32 Part, const FEffect& Effect, float Look, float Share, float Width, float Alpha, float Glow);
	UMaterialInstanceDynamic* PlaceFacing(int32 Part, const FVector& Middle, float HalfSize);              // a square turned to the camera; null when it cannot be drawn
	void SimpleSparks(const FVector& At, const FVector& Direction, int32 Count, EGloamElement Element);
	FVector FocusPoint() const;                                                             // the spot on the floor the player looks at
	void SetRoom(int32 Place);                                                              // echo of the place
	bool IsNear(const FVector& At, double Reach) const;
	float EffectsVolume() const;
	float AmbienceVolume() const;

	UPROPERTY() TObjectPtr<AActor> PoolActor;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;                             // these two run in step
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> PartSkins;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lights;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> SparkSets;                // one per element, since a set has one colour
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Layers;                                 // music, one per EGloamLayer
	UPROPERTY() TObjectPtr<UGloamMotes> Swarm;
	UPROPERTY() TObjectPtr<UMaterialInterface> MarkBase;
	UPROPERTY() TObjectPtr<UMaterialInterface> RibbonBase;
	UPROPERTY() TObjectPtr<UMaterialInterface> BlastBase;
	UPROPERTY() TObjectPtr<UMaterialInterface> HazeBase;
	UPROPERTY() TObjectPtr<UReverbEffect> Room;

	TArray<EShape> PartShapes;
	TArray<FTransform> PartFixes;
	TArray<bool> PartUsed;
	TArray<FEffect> Effects;
	TArray<FFlash> Flashes;
	TArray<FSpark> SparkList;                                                              // SparksPerSet for each element in turn
	TArray<int32> NextSpark;
	TArray<int32> LiveSparks;
	int32 LastHandle = 0;
	int32 LiftStep = 0;
	TArray<FTrail> Trails;
	TArray<float> LayerLevels;
	FVector Focus = FVector::ZeroVector;
	float Clock = 0.f;                                                                     // seconds of play, for the shaders
	bool bLookedForSkins = false;
	bool bRich = false;                                                                    // our own effect materials are there
	int32 WeatherBiome = INDEX_NONE;
	bool bTitle = false;                                                                   // the title screen has music of its own
	bool bHome = false;                                                                    // at the Mooring: its weather and sound, whatever the biome
	float NextShimmer = 0.f;                                                               // hot air that rises somewhere in the Boiler Deeps
	bool bWeatherBoss = false;
	int32 SoundPlace = INDEX_NONE;                                                         // a biome, or the number of biomes for the title
	int32 PlayingPlace = INDEX_NONE;
	int32 RequestedPlace = INDEX_NONE;
	uint64 RequestedMusicKey = 0;
	uint64 PlayingMusicKey = 0;
	int32 PlayingFloor = 0;
	int32 PlayingBeats = 0;
	float PlayingTempo = 0.f;
	bool bSoundBoss = false;
	float DangerWanted = 0.f;
	float DangerNow = 0.f;
	double DangerSetAt = -10.0;                                                            // when somebody last told us
	double LastSoundTick = 0.0;
	double NextFar = 0.0;
	FGloamMood Mood;
	float MoodPitch = 1.f;                                                                 // on the way to the pitch and the dullness of Mood
	float MoodDull = 1.f;                                                                  // 0..1 of the way from muffled to clear, even steps for the ear
	EGloamPhrase PhraseDue = EGloamPhrase::Count;
	double PhraseUntil = 0.0;                                                              // given up then
	double PhraseEnds = 0.0;                                                               // the notes of the music hold back so long
	double LastPhrase = -100.0;
};
