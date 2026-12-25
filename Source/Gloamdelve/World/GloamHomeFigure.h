// One of the people a hero can bring home, or a hero who stays ashore: a body, a name over the head, and what the hands do.
// It decides nothing. On the deck World/GloamCrew holds them, below World/GloamHomeBelow does. Round six, G1 and G6.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamHomeFigure.generated.h"

class UCapsuleComponent;
class UGloamBody;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS(NotPlaceable, Transient)
class AGloamHomeFigure : public AActor
{
	GENERATED_BODY()

public:
	AGloamHomeFigure();
	virtual void Tick(float DeltaTime) override;

	static AGloamHomeFigure* Stand(UWorld* World, const FVector& Floor, float Yaw);     // on this point of the floor; never null in a running world
	void BePerson(FName Id);                                   // a row of Tables/home_people.txt
	void BeHero(const FString& Name, EGloamHeroClass Class, int32 Level);
	FName GetId() const { return Who; }
	const FText& GetFullName() const { return FullName; }

	void Say(const FText& Line, FName Cry = NAME_None);        // the caption low in the middle, moving hands, wordless speech
	void Cheer();
	void Strike(int32 Which, float Seconds, float Lands);       // a boxer's: 0 short, 1 straight, 2 all round. Lands: seconds until it does
	void Tire(float Seconds);                                  // hands down
	void PutAt(const FVector& Floor, float Yaw);               // stands there from now on
	void Face(float Yaw) { HomeYaw = Yaw; }
	void SetMinded(bool bOn) { bMinded = bOn; }                // off: looks where it is told and leaves its hands alone
	void SetSolid(bool bOn);                                   // off: everybody walks through, as below
	void Note(const FText& Words);                             // a second line under the name: "asks for a bed"
	void Fade(float Seconds);                                  // gone after this long
	void Hold(FName MeshName);                                 // in the right hand

	// Walks behind the hero, on the line the hero has walked, so there is always a way. False: stands where it is.
	void Follow(bool bOn);
	bool IsFollowing() const { return bFollows; }

private:
	bool Wear(FName Mesh, FName Else, float Height = 1.f);     // true: the first of the two; Height is for that one
	void Tone(const FLinearColor& Coat, const FLinearColor& Trim, const FLinearColor& Skin);
	void TickFollow(float DeltaTime, const FVector& Hero);
	void TickHands(float DeltaTime);

	UPROPERTY() TObjectPtr<UCapsuleComponent> Trunk;
	UPROPERTY() TObjectPtr<UGloamBody> Figure;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> StandIn;      // when no body is there at all
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;         // of the shared bodies: SM_CrewHead_<Id>
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Gear;         // what they carry on the back: SM_CrewGear_<Id>
	UPROPERTY() TObjectPtr<UTextRenderComponent> Label;
	FName Who;
	FText FullName;
	FText Second;
	TArray<FVector> Way;                                       // where the hero has been, oldest first
	float HomeYaw = 0.f;
	float ActClock = 2.f;
	float TalkLeft = 0.f;
	float FadeLeft = -1.f;
	float FadeWhole = 1.f;
	float Habit = 0.f;                                         // 0..1, whose hands do what
	bool bFollows = false;
	bool bLooking = false;
	bool bFar = false;
	bool bMinded = true;
};
