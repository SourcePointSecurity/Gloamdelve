// The dry room of a floor and the fire in it (6-B5). Once in each descent it can be lit; the page (Ui/GloamCampPage) then offers two
// of five things, and when he lies down the night comes: sleepers change their rooms, and somebody may visit.
// It takes the place of AGloamRestRoom of round five. Rules/GloamCampRules has the words and the dice.
#pragma once

#include "World/GloamFloorExtras.h"
#include "Rules/GloamCampRules.h"
#include "GloamCamp.generated.h"

class UGloamBody;
class UGloamHero;

UCLASS(NotPlaceable, Transient)
class AGloamCamp : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamCamp* Find(const UObject* WorldContext);
	static void Arrive(AGloamGameMode& InMode, const FGloamExtras& Extras);
	virtual void Tick(float DeltaTime) override;
	void AddMarks(TArray<FVector>& Out) const;
	FVector GetPlace() const { return Place; }

	// ---- For the page.
	enum class EState : uint8 { Cold, Ashes, Burning, Visited, Slept };     // Ashes: the fire of this descent burned elsewhere
	EState State() const;
	int32 Left() const;                                    // things he may still do
	bool May(FName Act) const;
	bool DoMend();
	bool DoTalk(FText& OutSaid);
	bool DoWatch();
	bool OpenPlan();                                       // spends the act once; comes back as often as he likes
	bool TakePointsBack();                                 // all of them, for nothing
	bool Eat(FName Meal);                                  // one he knows, or a plain one
	bool Cook(FName A, FName B, FName& OutMeal, bool& bOutHalf);        // two things together
	bool Fill(FName Brew);
	TArray<FText> Ahead() const;                           // what Watch has seen
	void LieDown();
	const GloamCampRules::FVisitor* Guest() const;         // stands at the fire and waits for an answer
	bool MayAnswer(int32 Index, FText* OutPrice = nullptr) const;
	void Answer(int32 Index);

	// ---- For the console.
	void Light();
	void Visit(FName Who);

private:
	void Build();
	void SetFire(bool bOn);
	void Refresh();
	void OnFire(AGloamUsable* Thing, AGloamWizard* Wizard);
	void OnShelf(AGloamUsable* Thing, AGloamWizard* Wizard);
	bool Spend(FName Act);                                 // true too when it is spent already
	void SetDish(FName Meal);
	void Dawn();
	void ShowGuest(bool bOn);
	void Give(GloamCampRules::EGives What);
	void BadOnes();
	FVector Far(double Reach, int32 Turn) const;
	UGloamHero* Hero() const;

	FVector Place = FVector::ZeroVector;
	int32 RoomNumber = INDEX_NONE;
	UPROPERTY() TObjectPtr<UPointLightComponent> Fire;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Hearth;   // cold, burning or ash
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Dried;    // on the shelf until he takes it
	UPROPERTY() TObjectPtr<UGloamBody> Figure;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> FigureStand;
	TWeakObjectPtr<AGloamUsable> Handle;
	TWeakObjectPtr<AGloamUsable> Shelf;
	TArray<FVector> Marks;
	GloamCampRules::EGives Trouble = GloamCampRules::EGives::Nothing;
	float TroubleIn = -1.f;                                // seconds until the bad ones are there
	float DawnIn = -1.f;                                   // seconds of dark
	float Clock = 0.f;
	float MoteClock = 0.f;
	bool bBurns = false;
	bool bStarted = false;
};
