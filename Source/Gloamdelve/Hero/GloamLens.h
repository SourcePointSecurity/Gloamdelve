// Camera work and the force of a blow, all in one place.
//   The camera leans a little towards the aim and towards danger, opens for crowds and bosses, closes in when a great foe falls,
//   and shows doors, treasure and new regions for a short moment. It gives way to the player at once.
//   A blow has four strengths. Each one is a set of layers that belong together: a stop of the picture, a shake along the blow,
//   a light, a ripple, a mark on the floor, the flash of the body, the size of the figure and the shape of the rumble.
//   Marks on the floor (scorch, frost, water, ink, cuts, burnt lightning) are real decals, with a limit, and they fade.
// Everything can be switched back to the look before it: Gloam.Look.Camera, Gloam.Look.Impact, Gloam.Look.FloorMarks,
// Gloam.Look.Ripple (0 or 1). The option "Camera shake" (0..1) scales all that moves or bends the picture.
// Materials come from Tools\ue_decals.py. Without them the old marks are drawn and the picture is not bent.
#pragma once

#include "CoreMinimal.h"
#include "GloamTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamLens.generated.h"

class AActor;
class AGloamCreature;
class AGloamFoe;
class AGloamWizard;
class UCameraComponent;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;

// How hard a blow is. The order counts.
enum class EGloamForce : uint8 { Light, Firm, Heavy, Great, Count };

// What the camera is asked to look at for a moment.
enum class EGloamShot : uint8 { None, Door, Chest, Region, Hatch };

// What is left on the floor. The names of the materials follow the same order.
enum class EGloamStain : uint8 { Scorch, Frost, Water, Ink, Cut, Fork, Count };

// ---------------------------------------------------------------- Rules, without a world

namespace GloamViewRules
{
	// ---- Camera, cm and seconds
	inline constexpr float DangerReach = 1400.f;
	inline constexpr float DangerMost = 110.f;          // how far it leans towards foes
	inline constexpr float DangerSpring = 0.9f;
	inline constexpr float OpenSpring = 1.1f;
	inline constexpr float OpenCrowd = 0.17f;           // share of the arm with twenty foes awake
	inline constexpr float OpenBoss = 0.24f;            // more than any crowd
	inline constexpr float DangerBoss = 260.f;          // how far it leans towards a boss, which likes to stand far off
	inline constexpr float OpenEntrance = 0.20f;
	inline constexpr float MostUp = 215.f;              // the hero never comes nearer to the lower edge of the picture than this allows
	inline constexpr float MostDown = 320.f;
	inline constexpr float MostSide = 330.f;
	inline constexpr float ShowUp = 320.f;              // the same while a boss makes its entrance and the camera stands further off
	inline constexpr float ShowDown = 510.f;
	inline constexpr float ShowSide = 560.f;
	inline constexpr float ShotRest = 5.f;              // between two shots
	inline constexpr float ShotReach = 1150.f;
	inline constexpr float QuietReach = 1500.f;         // a foe awake within this: no shots
	inline constexpr float PitchMost = 5.f;             // degrees; the heading never changes, because the stick hangs on it

	struct FShot
	{
		float Seconds = 0.f;
		float Share = 0.f;                          // of the way to the thing
		float Most = 0.f;                           // cm
		float Arm = 0.f;                            // share added to the arm; below zero is closer
		float Pitch = 0.f;                          // degrees added: above zero looks further into the distance
	};
	FShot ShotOf(EGloamShot What);
	float ShotCurve(EGloamShot What, float Age, float Seconds);        // 0..1: how much of the shot is taken

	float Open(int32 FoesNear, bool bBoss);                             // share added to the arm
	FVector Keep(const FVector& Lead, float Arm, bool bEntrance);      // the lead, cut so that the hero stays well inside the picture
	float FinishCurve(float Age, float Seconds);                        // 0..1: in fast, out softly

	// ---- Blows
	struct FForce
	{
		float Stop = 0.f;                           // seconds; at most 0.1
		float Kick = 0.f;                           // 0..1, along the blow and back
		float Shake = 0.f;                          // 0..1, trembling along the blow
		float Light = 0.f;                          // candela; room lamps have 70
		float LightSeconds = 0.f;
		float Ripple = 0.f;                         // share of the height of the picture
		float Mark = 0.f;                           // cm: radius of what stays on the floor
		float Body = 1.f;                           // share of the full flash of the body
		float Figure = 20.f;                        // size of the number
		float FigureLife = 0.8f;                    // seconds
		float Thump = 0.f;                          // the heavy motor of the pad, 0..1
		float ThumpSeconds = 0.f;
		float Buzz = 0.f;                           // the light motor
		float BuzzSeconds = 0.f;
		float Echo = 0.f;                           // a second, softer thump
	};
	const FForce& ForceOf(EGloamForce How);
	EGloamForce StrengthOf(float Share, bool bCrit, bool bHeavy, bool bFellsGreat);

	// The kind of mark an element leaves. Dice 0..1.
	EGloamStain StainOf(EGloamElement Element, EGloamBiome Biome, float Dice);
}

// Lights and ripples may not flicker: each one makes the next ones weaker, and two never come right after each other.
struct FGloamCalm
{
	static constexpr float Apart = 0.20f;               // seconds

	float Ask(bool bMust = false);                      // 0..1: how strong the next one may be. Must: a great fall is never swallowed
	void Age(float DeltaTime);

private:
	float Load = 0.f;
	float Rest = 0.f;
};

// ---------------------------------------------------------------- In the world

UCLASS()
class UGloamView : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamView* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaTime) override;               // lights, marks and the picture; stands still in a pause
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	// ---- Camera. The wizard asks these from its own UpdateCamera and UpdateFeel.
	// Changes the wish of the wizard. bBusy: the player aims, casts, dodges or fights. False: the switch is off, nothing was changed.
	bool Guide(const AGloamWizard& Hero, float DeltaTime, bool bPad, bool bBusy, const AActor* Entering, float EntranceShare, FVector& Lead, float& Spring);
	float ArmScale() const { return ArmNow; }                  // times GloamFeel::ArmLength
	float Pitch() const;                                       // degrees
	void Tremble(const FRotator& Boom, float Clock, float Swing, FVector& Offset) const;       // turns a shake into the way of the last blow

	// ---- What is worth a look. Each is shown once, when nobody fights.
	void Watch(AActor* Thing, const FVector& At, EGloamShot What);
	void Show(const FVector& At, EGloamShot What, float Wait = 0.f);        // right away, or not at all
	void Arrived(EGloamBiome Biome, bool bHome);               // a new floor: takes the marks away

	// ---- Blows
	float Comfort() const;                                     // the option "Camera shake", 0..1
	void Strike(AGloamWizard& Hero, AGloamCreature* Victim, const FVector& At, const FVector& Way, EGloamElement Element, EGloamForce How);
	void ShakeAlong(const FVector& Way);                       // the next shakes tremble this way
	void Finish(const FVector& At, bool bBoss);                // the camera comes closer for an instant
	void Rumble(EGloamForce How, float Scale = 1.f);
	void EdgeBlow(float Strength, const FLinearColor& Tint);   // blur and colour at the edges of the picture, 0..1
	void Ripple(const FVector& At, float Strength);            // Strength: share of the height of the picture
	void Flash(const FVector& At, const FLinearColor& Colour, float Candela, float Seconds);

	// ---- Marks on the floor
	bool Stain(const FVector& At, float Radius, EGloamStain What, EGloamElement Element, float Yaw, float Long = 1.f, float Shape = 0.f);
	bool ScarFor(const FVector& At, float Radius, EGloamElement Element);   // what Fx->Scar draws; false: draw the old one
	void WipeFloor();

	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FWatched
	{
		TWeakObjectPtr<AActor> Thing;                          // gone: forget it, when there was one
		FVector At = FVector::ZeroVector;
		EGloamShot What = EGloamShot::None;
		float Age = 0.f;                                       // a thing that was just dropped cannot be used at once
		bool bHadThing = false;
	};
	struct FMark
	{
		float Age = 0.f;
		float Life = 1.f;
		float Seed = 0.f;
		float Shape = 0.f;
		float Radius = 0.f;
		float Shown = -1.f;                                    // the age the material was last told
		FVector At = FVector::ZeroVector;
		EGloamStain What = EGloamStain::Count;
		bool bUsed = false;
	};
	struct FGlow
	{
		float Left = 0.f;
		float Life = 1.f;
		float Peak = 0.f;
	};

	bool Prepare();                                            // the actor that carries lights and marks; false when nothing can be drawn
	void Look(const AGloamWizard& Hero, bool bBusy);           // counts foes and looks for something worth a shot
	void FrameBoss(const AGloamWizard& Hero, const AGloamFoe* Boss);
	static float TallOf(const AGloamFoe& Boss);
	void Begin(const FVector& At, EGloamShot What, float Wait);
	void TickMarks(float DeltaTime);
	void TickGlows(float DeltaTime);
	void TickPicture(float DeltaTime);
	void TickRumble(float DeltaTime);
	void TellMark(int32 Index);
	void TakePictureOff();
	static int32 MostMarks();
	static float MarkSeconds();

	UPROPERTY() TObjectPtr<AActor> Rig;
	UPROPERTY() TArray<TObjectPtr<UDecalComponent>> Decals;    // these two run in step with Marks
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> DecalSkins;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Glows;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> StainBases;          // one for each EGloamStain; null when missing
	UPROPERTY() TObjectPtr<UMaterialInterface> PictureBase;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Picture;
	TWeakObjectPtr<UCameraComponent> PictureOn;
	bool bLookedForSkins = false;

	// Camera.
	TArray<FWatched> Watched;
	FVector Danger = FVector::ZeroVector;                      // cm: where foes pull it
	FVector DangerWish = FVector::ZeroVector;
	FVector DangerRate = FVector::ZeroVector;
	float OpenNow = 0.f;
	float OpenRate = 0.f;
	float OpenWish = 0.f;
	bool bBossNear = false;
	float Framed = 0.f;                                        // 0..1: how much the picture belongs to hero and boss together
	FVector FramedAt = FVector::ZeroVector;                    // where the camera takes him to be
	TWeakObjectPtr<const AGloamFoe> FramedBoss;
	float ArmNow = 1.f;
	float LookClock = 0.f;
	bool bQuiet = true;                                        // no foe awake near
	EGloamShot ShotNow = EGloamShot::None;
	FVector ShotAt = FVector::ZeroVector;
	float ShotAge = 0.f;
	float ShotTaken = 0.f;                                     // 0..1, smoothed, so that a shot that is broken off does not jump
	float ShotLeave = 0.f;                                     // above 0: broken off
	float ShotRestLeft = 0.f;
	float ShotPatience = 0.f;                                  // seconds it waits for the player to have a free moment
	float FinishAge = 10.f;
	float FinishSeconds = 1.f;
	float FinishDepth = 0.f;
	FVector FinishAt = FVector::ZeroVector;
	EGloamBiome LastBiome = EGloamBiome::Count;
	bool bLastHome = false;
	bool bAnyFloor = false;

	// Shake.
	FVector ShakeWay = FVector::ZeroVector;
	float ShakeWayLeft = 0.f;

	// Picture.
	FVector RippleAt = FVector::ZeroVector;
	float RippleAge = 10.f;
	float RippleSize = 0.f;
	float EdgeNow = 0.f;
	FLinearColor EdgeTint = FLinearColor::White;
	FGloamCalm RippleCalm;
	FGloamCalm FlashCalm;

	// Rumble.
	float RumbleRest = 0.f;
	EGloamForce RumbleHow = EGloamForce::Light;
	float EchoWait = 0.f;
	float EchoStrength = 0.f;
	float KickRest = 0.f;
	float KickHeld = 0.f;                                      // the kick that is under way
	float MarkRest = 0.f;

	TArray<FMark> Marks;
	TArray<FGlow> GlowStates;
};

// ---------------------------------------------------------------- What the rest of the game calls, one line in each place

namespace GloamImpact
{
	bool IsOn();                                               // Gloam.Look.Impact

	// In TakeHit, before the number is shown: remembers how hard this one is, for the number and the flash of the body.
	void Weigh(const AGloamCreature& Victim, const FGloamHit& Hit, float Dealt);
	EGloamForce Now();                                         // of the hit that lands right now
	float BodyFlash();                                         // 0..1: share of the full flash; 1 while the switch is off
	void StyleNumber(EGloamForce How, bool bCrit, bool bOnHero, float& Size, float& Life);

	// In the caster, when a blow has landed. True: all layers are done here, the old ones are not wanted.
	bool Landed(AGloamWizard& Hero, AGloamCreature& Victim, const FGloamHit& Hit, float Share, bool bHeavy, bool bGreat, bool bOwnHands);
	// The hero was struck. True: the rumble is done here.
	bool HeroStruck(AGloamWizard& Hero, const FGloamHit& Hit, float Share);
}

// Doors, treasure and floors tell the camera about themselves with these. Safe to call at any time.
namespace GloamShots
{
	void Treasure(AActor* Thing, EGloamRarity Rarity);         // keeps it in mind when it is of the two rarest kinds
	void DoorOpened(const UObject* WorldContext, const FVector& At);
	void HatchOpened(const UObject* WorldContext, const FVector& At);
	void Arrived(const UObject* WorldContext, const FGloamFloorInfo& Info, const FVector* Gate);
}
