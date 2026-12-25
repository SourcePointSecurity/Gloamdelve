// The people a hero has brought home, as they stand about on the deck of the Mooring: six who live there, those who wait for a bed,
// and up to three heroes who stay ashore. Whoever is new speaks up by himself, once in a visit; a press opens his page.
// It also tells what is new at home. Rules: Rules/GloamHome, GloamAshore. Round six, G1, G2, G3 and G6.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamCrew.generated.h"

class AGloamBoxingRing;
class AGloamGameMode;
class AGloamHomeFigure;
class AGloamMooring;
class AGloamOwnRoom;
class AGloamUsable;
class AGloamWizard;

namespace GloamCrew
{
	enum class EKind : uint8 { House, Guest, Ashore };
	struct FPlace { FVector At = FVector::ZeroVector; float Yaw = 0.f; };
	int32 PlacesFor(EKind Kind);
	FPlace PlaceOf(EKind Kind, int32 Index);
	FVector RingMiddle();
}

UCLASS(NotPlaceable, Transient)
class AGloamCrew : public AActor
{
	GENERATED_BODY()

public:
	AGloamCrew();
	virtual void Tick(float DeltaTime) override;

	static void Open(AGloamGameMode* Mode, AGloamMooring* Mooring);          // one line in AGloamGameMode::OpenMooring
	static AGloamCrew* Find(const UObject* WorldContext);
	void Refresh();                                         // the page was closed: who stands where now
	bool Box(bool bHard);                                   // Bo; false when he is not there or has boxed already
	AGloamHomeFigure* FigureOf(FName Id) const;
	void SayAll();                                          // each in turn, for the console

private:
	struct FStand
	{
		GloamCrew::EKind Kind = GloamCrew::EKind::House;
		FName Id;
		FGuid Hero;                                         // of one who stays ashore
		int32 Place = 0;
		bool bSpoken = false;
		TWeakObjectPtr<AGloamHomeFigure> Figure;
		TWeakObjectPtr<AGloamUsable> Talk;
	};

	void Fill();
	void Add(GloamCrew::EKind Kind, FName Id, const FGuid& Hero);
	void Drop(FStand& One);
	void Speak(FStand& One);
	void OnTalk(AGloamUsable* Thing, AGloamWizard* Wizard, FName Id, FGuid Hero);
	void TellNews();
	void BoutOver();

	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TObjectPtr<AGloamOwnRoom> Room;
	UPROPERTY() TObjectPtr<AGloamBoxingRing> Ring;
	TArray<FStand> Stands;
	TArray<FName> Loud;                                     // services that did something at the return
	float NewsIn = 2.5f;                                    // after the title of the place has gone
	float SpeakIn = 1.f;
	int32 Parade = INDEX_NONE;
	bool bNewsTold = false;
};
