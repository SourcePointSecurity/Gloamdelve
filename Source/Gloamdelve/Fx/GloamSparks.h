// Real particles (Niagara): sparks that bounce, embers, splashes, bubbles, lit smoke, lightning, splinters, leaves, swarms, ribbons and a
// ring that bends the picture. Tools/ue_niagara.py builds the fourteen general systems in /Game/Fx/Niagara; here they get their numbers.
// UGloamFx calls this beside or in place of its own effects, so nearly nobody else has to know it. Console: Gloam.Look.Sparks 0 for the old look.
// Every call is safe at any time. A bool answers "it is drawn, leave the old effect out"; false when a system is missing, the switch is off,
// it is too far away, or too many run already.
#pragma once

#include "GloamTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamSparks.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class USceneComponent;

UENUM()
enum class EGloamSpray : uint8
{
	Sparks, Embers, Splash, Bubbles, Smoke, Bolt, Shards, Leaves, Swarm, Ribbon, Sweep, Shock, Column, Fizz,
	Count UMETA(Hidden)
};

// The numbers of one spray. The names are those of the user parameters of the systems.
struct FGloamSpray
{
	FLinearColor Tint = FLinearColor::White;            // alpha: how thick it is
	float Glow = 4.f;
	float Count = 20.f;                                 // one-shots: how many. Held ones: how many a second
	float Mass = 0.f;                                   // the same on the graphics card; thrown only at levels 1 and 2
	FVector Way = FVector::UpVector;
	float Spread = 0.6f;                                // 0 along Way, 1 to all sides
	float Speed = 500.f;                                // cm/s
	float Size = 5.f;                                   // cm; splinters: scale of the mesh
	float Life = 0.8f;                                  // seconds
	float Pull = -980.f;                                // cm/s2, above 0 it rises
	float Drag = 0.8f;
	float Bounce = 0.4f;
	float Whirl = 0.f;                                  // cm/s2
	float Radius = 20.f;                                // cm, where it starts; for a ring, a blow or a swarm its size
	FVector Reach = FVector::ZeroVector;                // from here to there; for a column its height in Z
	float Heat = 0.f;                                   // smoke: glow inside, 0..1. Ring: how much it bends
	float Degrees = 120.f;                              // of a blow
};

UCLASS()
class UGloamSparks : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamSparks* Get(const UObject* WorldContext);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// Called by UGloamFx.
	bool Burst(const FVector& At, float Radius, EGloamElement Element, float Strength);
	bool Hit(const FVector& At, const FVector& Direction, int32 Count, EGloamElement Element);
	bool FallOf(const FVector& Middle, float Body, EGloamElement Killer, bool bElite);
	void Ring(const FVector& At, float Radius, float Seconds, EGloamElement Element);
	void Beam(const FVector& From, const FVector& To, float Width, float Seconds, EGloamElement Element);
	void Sweep(const FVector& At, const FVector& Facing, float Radius, float Degrees, float Seconds, EGloamElement Element);

	// What lasts. Handle: the one UGloamFx gave for its own part of the effect.
	void Loot(int32 Handle, const FVector& At, int32 Rarity, const FLinearColor& Colour);      // Rarity 0..6, plain to rarest
	void Pool(int32 Handle, const FVector& At, float Radius, EGloamElement Element);
	void Trail(int32 Handle, EGloamMote Kind, USceneComponent* Follow, float Scale, const FLinearColor& Tint);
	void Move(int32 Handle, const FVector& At);
	void End(int32 Handle);

	// Called by the hero and the foes.
	void Cast(EGloamHeroClass Who, EGloamElement Element, const FVector& Hand, const FVector& Facing, const FVector& Feet, bool bBasic);
	void LevelUp(const FVector& Feet);
	void BossWakes(USceneComponent* Body, float Size, const FLinearColor& Colour);              // a swarm around it until it falls
	void BossFall(const FVector& At, float Size, EGloamElement Killer);

	// For anything new: one spray, once. Rank 0 is the first to go when there are too many, 3 the last.
	bool Throw(EGloamSpray Kind, const FVector& At, const FGloamSpray& Spray, int32 Rank = 1);

	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FLiving
	{
		TWeakObjectPtr<UNiagaraComponent> Part;
		EGloamSpray Kind = EGloamSpray::Sparks;
		int32 Rank = 0;
		float Age = 0.f;
		float Most = 3.f;                               // seconds; after that it is taken away, done or not
	};

	struct FHeld
	{
		int32 Handle = 0;
		EGloamSpray Kind = EGloamSpray::Column;
		FGloamSpray Spray;
		FVector At = FVector::ZeroVector;
		TWeakObjectPtr<USceneComponent> Follow;
		TWeakObjectPtr<UNiagaraComponent> Part;         // only while it is near, and for a ribbon while it moves
		bool bFollows = false;
		bool bTimed = false;                            // ends by itself; the others until told
		float Left = 0.f;                               // seconds
	};

	struct FWaiting
	{
		float Wait = 0.f;
		EGloamSpray Kind = EGloamSpray::Sparks;
		FVector At = FVector::ZeroVector;
		FGloamSpray Spray;
		int32 Rank = 0;
	};

	bool IsOn() const;
	bool IsNear(const FVector& At, double Reach) const;
	float Comfort() const;                              // 0..1, the player's setting for all that shakes or bends
	UNiagaraComponent* Make(EGloamSpray Kind, const FVector& At, const FGloamSpray& Spray);
	void Later(float Wait, EGloamSpray Kind, const FVector& At, const FGloamSpray& Spray, int32 Rank);
	void Hold(FHeld&& Thing);
	void LetGo(FHeld& Thing);                           // what flies already may finish
	static void Release(UNiagaraComponent* Part);       // gone at once, back into the pool
	void TickHeld(float DeltaTime);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UNiagaraSystem>> Systems;         // by EGloamSpray, null when missing

	TArray<FLiving> Living;
	TArray<FHeld> Held;
	TArray<FWaiting> Waiting;
	FVector Focus = FVector::ZeroVector;                // where the hero is
	int32 MadeNow = 0;                                  // this frame
	int32 OwnHandle = 0;                                // counts down, so it never meets a handle of UGloamFx
	int32 Refused = 0;
	int32 Most = 0;
};
