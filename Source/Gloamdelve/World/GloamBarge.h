// The barge under way (round five, 5-D8): the tunnel that goes by, who climbs on board, what comes down on the deck, the rudder and
// the bank at the end. The plan and the clock of a ride stand in GloamBargeRules.
#pragma once

#include "World/GloamBargeRules.h"
#include "World/GloamFloorExtras.h"
#include "GloamBarge.generated.h"

UCLASS(NotPlaceable, Transient)
class AGloamBarge : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamBarge* Find(const UObject* WorldContext) { return GloamFindOne<AGloamBarge>(WorldContext); }
	void Arrive(AGloamGameMode& InMode);
	void Resume();                                          // the hero stands on deck: a new ride, or the rest of one that was kept
	void Go(float DeltaTime);
	int32 Struck(const FVector& From, const FVector& To, float Reach);      // crates, lamps and posts that go by
	bool IsLanded() const { return bLanded; }
	FText Line() const;
	float Bar() const;
	void AddMarks(TArray<FVector>& Out) const;
	void Write(GloamFloorCodec::FWriter& Out) const;
	void Read(const GloamFloorCodec::FReader& In);

	// For the console.
	void JumpTo(float Ride);
	void SetRudder(bool bRight);
	void Play(GloamBargeRules::EStretch Kind);
	FString Report() const;

private:
	struct FShore { USceneComponent* Seat = nullptr; double Along = 0.0; double Aside = 0.0; };         // Parts keeps the seats
	struct FThing
	{
		GloamBargeRules::EThing Kind = GloamBargeRules::EThing::None;
		USceneComponent* Seat = nullptr;
		UPointLightComponent* Light = nullptr;
		bool bOut = false;                                  // it goes by
		bool bStruck = false;                               // a lamp that burns, a post that lies
		int32 Number = 0;
		double Along = 0.0;
		double Aside = 0.0;
	};
	struct FProp { GloamBargeRules::EBlow Kind = GloamBargeRules::EBlow::None; USceneComponent* Seat = nullptr; bool bUsed = false; };
	struct FBlow
	{
		GloamBargeRules::EBlow Kind = GloamBargeRules::EBlow::None;         // None: free
		float Left = 0.f;                                   // of its warning
		float After = 0.f;
		double Along = 0.0;
		double Aside = 0.0;
		double Front = 0.0;                                 // where a band along the deck has got to
		double FromSide = 1.0;
		int32 Prop = INDEX_NONE;
	};
	struct FBoard                                           // a wave that is about to come over the rail
	{
		float Left = 0.f;                                   // 0: free
		FVector At[3];
		float Budget = 0.f;
		float Health = 1.f;
		int32 Most = 0;
		int32 Which = 0;
		bool bElite = false;
	};

	void PullRudder(AGloamUsable* Thing, AGloamWizard* Wizard);
	void ShowRudder();
	void BeginArm(AGloamWizard& Wizard);
	void Land(bool bQuiet);
	void SendWave(double HeroAside, double HeroAlong, float Share, int32 Most, float Health, bool bElite, int32 Which);
	void SendBlow(GloamBargeRules::EBlow Kind, double Along, double Aside);
	void SendThing(GloamBargeRules::EThing Kind);
	void StepBlows(float DeltaTime, AGloamWizard& Wizard);
	void StepTunnel(float DeltaTime);
	void Hit(AGloamCreature& Who, float Share, const GloamBargeRules::FBlowRow& Row, const FVector& From);
	template <typename TIn> void HitAll(const GloamBargeRules::FBlowRow& Row, const FVector& From, AGloamWizard& Wizard, TIn IsIn);
	void SetLight(float Share);
	int32 NumUp() const;
	bool HasPost() const;
	FVector OnDeck(double Along, double Aside, double High = 0.0) const;
	FText SignOf(bool bRight) const;

	GloamBargeRules::FPlan Plan;
	GloamBargeRules::FClock Course;
	FRandomStream Dice;                                     // where a blow falls: nothing that is worth keeping
	TArray<FShore> Shore;
	TArray<FThing> Things;
	TArray<FProp> Props;
	FBlow Blows[6];
	FBoard Boards[3];
	UPROPERTY() TObjectPtr<AGloamUsable> Rudder;
	UPROPERTY() TObjectPtr<USceneComponent> Wheel;
	UPROPERTY() TObjectPtr<USceneComponent> Dock;
	UPROPERTY() TObjectPtr<UPointLightComponent> BowLamps[2];
	UPROPERTY() TObjectPtr<USceneComponent> Signs[2];
	UPROPERTY() TObjectPtr<UPointLightComponent> SignLamps[2];

	bool bLanded = false;
	bool bSignTold = false;
	bool bNearTold = false;
	int32 Waves = 0;                                        // of this arm, sent already
	int32 NumThings = 0;                                    // of this arm
	int32 LampsLit = 0;
	int32 FightsTaken = 0;
	float NextBlow = 4.f;                                   // on the clock of the arm
	float NextThing = 3.f;
	float NextHeal = 4.f;
	float LightShare = 1.f;
	float LightNow = -1.f;
	float Pace = 1.f;                                       // of the water, 0 while it stands
	float NextSplash = 0.f;
	float Swell = 0.f;
	mutable int32 LineKey = INDEX_NONE;                     // the words are made once a second, not once a picture
	mutable FText LineText;
};
