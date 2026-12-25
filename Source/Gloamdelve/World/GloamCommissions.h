// Commissions, 6-D3: a power that knows the hero (+10 or more) leaves three letters where he arrives, on the first floors of a
// descent. He reads one, and may take it; then the others are gone. Each asks for one deed against another power, with a twist.
// Paid in filings, standing and a thing that only this power has. One in six is a lie: whoever has learned to listen hears it.
//
// The deals are made in Rules/GloamDutyRules, the hand and the task stand in the save (FGloamDutySave). This part lays out the
// letters, counts by listening to Rules/GloamDeeds, and pays. Behind Gloam.Trial.Commissions, and the switch of the powers.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamDutyRules.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamCommissions.generated.h"

class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class UGloamHero;
struct FGloamDeed;

namespace GloamCommissions
{
	using GloamPowerRules::EPower;

	FText TaskLine(const FGloamDutySave& Duty);                 // "Fell 5 Tide Cantors, without fire: 2 of 5"
	FText Letter(const FGloamDutySave& Duty, int32 Listening);  // all of it, at most 60 words
	FName PieceId(int32 Piece);
	int32 PieceFrom(FName Id);                                  // INDEX_NONE for one nobody knows
	const FGloamItemBase* OwnBase(FName Id);                    // the twelve things. GloamRules::FindBase asks here last
	FName LooksLike(FName Base);                                // the picture of these is that of another thing
	FGloamItem MakePiece(FName Id, int32 Floor, uint32 Seed, EGloamHeroClass For);
	int32 Listening(const FGloamHeroSave& Hero);                // grade of that trade, 0 as long as there are no trades in the game
	uint32 Banned(const FGloamHeroSave& Hero);                  // twists he cannot keep: his basic attack is of that element
	bool FromSave(const FGloamDutySave& Saved, GloamDutyRules::FDuty& Out);      // false: something in it is of another version
	FGloamDutySave ToSave(const GloamDutyRules::FDuty& Duty);
}

UCLASS()
class UGloamCommissions : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamCommissions* Get(const UObject* WorldContext);
	static bool IsOn();
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	static void LeaveFloor(const UObject* WorldContext);

	// For the console.
	void OfferNow(GloamPowerRules::EPower Giver);
	void WalkToLetter();
	void FinishNow();
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FLetter
	{
		TWeakObjectPtr<AGloamUsable> Thing;
		int32 Index = 0;                                        // in the saved hand
		bool bRead = false;
	};

	void Arrive(AGloamGameMode& Mode, UGloamHero& Hero);
	void LayOut(AGloamGameMode& Mode, const UGloamHero& Hero);
	void Used(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void Count(UGloamHero& Hero, int32 By);
	void Break(UGloamHero& Hero);
	void Pay(UGloamHero& Hero);
	void TakeAway();

	TArray<FLetter> Letters;
	bool bArrived = false;
	bool bBusy = false;                                         // paying: what that tells is no new deed
	float Clock = 0.f;
	float ToPay = -1.f;                                         // seconds until the pay comes, once it is done
	FDelegateHandle Listening;
};
