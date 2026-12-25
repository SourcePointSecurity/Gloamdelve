// Loot on the floor. Items wait for a press; filings, motes and tonics are picked up by touch.
// Private to package 5.
#pragma once

#include "GloamUsable.h"
#include "GloamPickup.generated.h"

UENUM()
enum class EGloamPickup : uint8 { Item, Filings, Mote, Tonic, Lens, Part, Count UMETA(Hidden) };

UCLASS(NotPlaceable, Transient)
class AGloamPickup : public AGloamUsable
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;

	// Call one of these right after spawning. Landing is the point on the floor where it comes to rest.
	void HoldItem(const FGloamItem& InItem, const FVector& Landing);
	void HoldLoose(EGloamPickup InWhat, int32 InAmount, const FVector& Landing);

	void HoldLens(const FGloamLens& InLens, const FVector& Landing);
	void HoldPart(EGloamPart InPart, int32 InAmount, const FVector& Landing);
	bool GoHome(float Share, struct FRandomStream& Dice);  // Tobit's bell: this much of it goes to the hero wherever he is, see GloamErrandsBelow.cpp
	const FGloamItem& GetItem() const { return Item; }      // invalid when it is anything else

	// Loose things fly to this place and lie there, as near as the walls let them. Items that wait for a press stay.
	void PullTo(const FVector& To);
	void Wash(const FVector& To);                           // water has carried it off: it flies to this place, whatever it is
	const FVector& GetRest() const { return RestsAt; }
	void WashUp(const FVector& To);                         // the floor under it is gone: it lies there now, items too. World/GloamFallingFloor.cpp

	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual bool CanUse() const override { return What == EGloamPickup::Item && Age > 0.25f; }
	virtual FText GetVerb() const override;
	virtual void Use(AGloamWizard* Wizard) override;

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	void Launch(const FVector& Landing);
	bool Collect(AGloamWizard* Wizard);                     // false when the hero has no use for it now

	FGloamItem Item;
	FGloamLens Lens;
	EGloamPart Holds = EGloamPart::None;
	int32 Beam = 0;                                         // a pillar of light over the best finds
	float FullLeft = 0.f;                                   // seconds until the hero is told again that the tray is full
	EGloamPickup What = EGloamPickup::Item;
	int32 Amount = 0;
	FVector LaunchedFrom = FVector::ZeroVector;
	FVector RestsAt = FVector::ZeroVector;
	FVector PulledTo = FVector::ZeroVector;
	bool bPulled = false;                                   // on its way there
	bool bWillSound = false;                                // an item in the air: it is heard when it comes down
	float Age = 0.f;
	float Hover = 0.f;
};
