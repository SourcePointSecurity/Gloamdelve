// The places of the six trades on a floor (6-B1): what stands there, what it says before it is touched, and what it does.
// Which ones and where: Rules/GloamTrades. Holding the button and the locks: Hero/GloamTradeHands.
#pragma once

#include "World/GloamFloorExtras.h"
#include "Rules/GloamTrades.h"
#include "GloamTradePlaces.generated.h"

UCLASS(NotPlaceable, Transient)
class AGloamTradePlaces : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamTradePlaces* Find(const UObject* WorldContext);
	static void Plan(AGloamGameMode& InMode);              // before the furniture: deals, chooses the cells and keeps them free
	static TArray<FIntPoint> Planned(const AGloamGameMode& InMode);      // the cells it has just taken: the trail keeps off them
	static void Arrive(AGloamGameMode& InMode);            // when the floor is dressed: puts them there
	static void AddMarks(const UObject* WorldContext, TArray<FVector>& Out);
	virtual void Tick(float DeltaTime) override;

	// What stands before the hero, for the small plate over the prompt. False: nothing of ours is in reach.
	struct FSays { FText Name; FText Gives; FText Needs; FLinearColor Colour = FLinearColor::White; FName Trade; };
	bool Describe(const AGloamWizard& Wizard, FSays& Out) const;
	int32 Num() const { return Places.Num(); }
	FVector PlaceOf(int32 Index) const { return Places.IsValidIndex(Index) ? Places[Index].At : FVector::ZeroVector; }
	FName KindOf(int32 Index) const { return Places.IsValidIndex(Index) ? Places[Index].Kind->Id : FName(); }
	void Work(int32 Index, bool bGood);                    // as if his hands had done it. Also for the console

private:
	struct FPlace
	{
		const GloamTrades::FKind* Kind = nullptr;
		GloamTrades::FSpot Spot;
		FVector At = FVector::ZeroVector;
		FVector Front = FVector::ZeroVector;               // where he stands before it
		FVector Other = FVector::ZeroVector;               // far end of a rope
		TWeakObjectPtr<AGloamUsable> Handle;
		TWeakObjectPtr<AGloamUsable> OtherHandle;
		TWeakObjectPtr<UStaticMeshComponent> Body;
		bool bSpent = false;
	};
	struct FChoice
	{
		TWeakObjectPtr<AGloamUsable> Handle;
		FText Name;
		FText Says;
		FLinearColor Colour = FLinearColor::White;
	};

	void Build();
	void Stand(int32 Index);
	void Refresh();                                        // the words on every handle, after a new grade
	void OnUse(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OnRope(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index, bool bBack);
	void OnChoice(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index, int32 Which);
	void Spend(int32 Index, bool bLearn);
	bool Do(int32 Index, AGloamWizard& Wizard);            // false: it could not be done, nothing is spent
	void Lasts(int32 Index);                               // what goes on for the whole floor; also after coming back to it
	void Fail(int32 Index);
	void OfferLoom(int32 Index);
	void OfferParcel(int32 Index);
	void EndChoice();
	TArray<FGloamItem> LoomItems() const;
	int32 TollOf() const;
	bool IsWorked(int32 Index) const;
	FVector HiddenThing(const FVector& Near) const;        // a shut hidden room, else the nearest chest; zero: neither
	void Mark(const FVector& At) { if (!At.IsZero()) { Marks.AddUnique(At); } }

	TArray<FPlace> Places;
	TArray<FChoice> Choices;
	int32 ChoiceOf = INDEX_NONE;
	TArray<FVector> Marks;
	bool bMarkChests = false;
	bool bStarted = false;
	float LookClock = 0.f;
	int32 KnownPoints = -1;
};
