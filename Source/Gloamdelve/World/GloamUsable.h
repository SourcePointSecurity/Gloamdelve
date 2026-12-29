// Things the hero uses with one press: the hatch, the sea chest and the event objects. Pickups derive from it.
// Private to package 5. The game mode decides what a use does, through OnUsed.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamUsable.generated.h"

class AGloamUsable;
class AGloamWizard;
class UBoxComponent;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

UENUM()
enum class EGloamUsable : uint8
{
	Hatch, SeaChest, UnwoundClock, SealedCabinet, VigilLamp, TinkersBench, MurkyFont, Loot,
	Shrine, TraderBarge, BeastNest, WispLantern, VaultLever,
	// Things that work in rooms, see GloamSetPieces.
	Lever, Valve, Fountain, Organ, Globe,
	// Events from the sixth floor on, and the bell that takes a hero home after a boss.
	ChoirBell, SmugglerCart, TallMirror, ChartMark, HomeBell,
	// The Mooring. Folk has no body of its own: a person stands there.
	Folk, MooringBell, Stash,
	// A place to reach for in a room of GloamRegionRooms: the thing itself stands there already.
	RoomThing,
	// Optional tools on the second and fourth floors of a crossing.
	Sextant, TreasureChart, SoundingLead, DressingCase, Condenser, TonicStill,
	WardBell, FrostWheel, NetDrum, SignalMirror, SmokeBellows, OrePress,
	PrismTray, SpecimenCase, SalvageWinch, TradeCasket, ReefGong, SignalFlare,
	Count UMETA(Hidden)
};

DECLARE_DELEGATE_TwoParams(FGloamUsed, AGloamUsable*, AGloamWizard*);

UCLASS(NotPlaceable, Transient)
class AGloamUsable : public AActor
{
	GENERATED_BODY()

public:
	AGloamUsable();
	virtual void Tick(float DeltaTime) override;

	void Configure(EGloamUsable InKind);                    // mesh, collision, reach and prompt; call right after spawning
	EGloamUsable GetKind() const { return Kind; }

	FGloamUsed OnUsed;
	virtual void Use(AGloamWizard* Wizard);

	void SetReady(bool bInReady) { bReady = bInReady; }     // false: no prompt and no use
	virtual bool CanUse() const { return bReady; }
	virtual FText GetVerb() const { return Verb; }
	float GetReach() const { return Reach; }
	float GetBlockRadius() const { return BlockRadius; }    // 0 when it does not block walking

	void SetLight(const FLinearColor& Colour, float Candela, float Radius = 700.f);  // 0 candela turns it off
	void OpenLid();                                         // sea chest; a lever tips over, a valve turns
	void ShutLid();                                         // back again, for things that can be used more than once
	void SetReach(float InReach) { Reach = InReach; }
	void DressChest(const FString& Grade);                  // sea chest: the body and lid of a rarity, see Rules/GloamHdProps.h
	void SetHand(float Fraction);                           // clock hand, 0..1 of a full turn
	void SetVerb(const FText& InVerb) { Verb = InVerb; }
	void Shudder(float Seconds) { ShudderLeft = Seconds; SetActorTickEnabled(true); }  // it was struck
	void Unblock();                                         // it broke: nothing stands here any more

protected:
	void DressBody(FName MeshName);
	void DressExtra(FName MeshName, const FVector& HingeAt, const FVector& SeatOffset, const FRotator& SeatTurn = FRotator::ZeroRotator,
		const FVector& SeatScale = FVector::OneVector);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<USceneComponent> BodySeat;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY() TObjectPtr<USceneComponent> Hinge;
	UPROPERTY() TObjectPtr<USceneComponent> HingeSeat;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Extra;
	UPROPERTY() TObjectPtr<UBoxComponent> Block;
	UPROPERTY() TObjectPtr<UPointLightComponent> Glow;

	EGloamUsable Kind = EGloamUsable::Loot;
	FText Verb;
	float Reach = 230.f;
	float BlockRadius = 0.f;
	bool bReady = true;

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	bool IsStill() const;                                   // no lid on its way and no shudder

	bool bLidOpen = false;
	float LidAngle = 0.f;
	float ShudderLeft = 0.f;
};
