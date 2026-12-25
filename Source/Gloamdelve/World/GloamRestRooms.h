// A room with a fire (5-C5). Sitting down once gives a tonic back and one of three gifts that last until the next hatch, and
// meanwhile whoever sleeps on this floor has moved to another room. No screen of its own: the gifts stand round the fire, and
// one walks to the one that is wanted.
#pragma once

#include "GloamFloorExtras.h"
#include "GloamRestRooms.generated.h"

// The gifts, without the world, so that they can be tested. They are saved by name.
namespace GloamRestGifts
{
	struct FGift
	{
		FName Id;
		FText Name;                         // what it is, with its number
		EGloamStat Stat = EGloamStat::Count;    // Count: nothing of the sheet
		float Value = 0.f;                  // a share for the lines in per cent; Health and Armour: a share of what he has
		bool bOfWhole = false;              // Value is a share of what the sheet says now
	};
	const TArray<FGift>& All();             // twelve
	const FGift* Find(FName Id);
	inline constexpr int32 Offered = 3;
	TArray<FName> Draw(int32 Seed, bool bHidden);      // three different ones. bHidden: there is a hidden room left to tell of
	FGloamAffix Line(const FGift& Gift, const FGloamSheet& Sheet);
}

UCLASS(NotPlaceable, Transient)
class AGloamRestRoom : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamRestRoom* Find(const UObject* WorldContext);
	static void Arrive(AGloamGameMode& InMode, const FGloamExtras& Extras);
	virtual void Tick(float DeltaTime) override;
	void AddMarks(TArray<FVector>& Out) const;             // the hidden room, when that was the gift
	void Write(GloamFloorCodec::FWriter& Out) const;
	void Read(const GloamFloorCodec::FReader& In);
	FVector GetPlace() const { return Place; }

private:
	void Build();
	void OnSit(AGloamUsable* Thing, AGloamWizard* Wizard);
	void OnGift(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OfferGifts();
	void GiveAgain();                                      // the boon of this floor, after it was opened anew
	int32 MoveSleepers();                                  // returns how many
	FIntPoint HiddenRoom() const;                          // the first that is still shut; -1 when none is

	FVector Place = FVector::ZeroVector;
	TWeakObjectPtr<AGloamUsable> Seat;
	TArray<TWeakObjectPtr<AGloamUsable>> Offers;
	TArray<FName> Offer;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> OfferSeats;
	UPROPERTY() TObjectPtr<UPointLightComponent> Fire;
	bool bSat = false;
	bool bChosen = false;
	bool bStarted = false;
	int32 RoomNumber = INDEX_NONE;
	float Clock = 0.f;
	float MoteClock = 0.f;
	float MoveIn = -1.f;                                   // seconds until the sleepers have moved
};
