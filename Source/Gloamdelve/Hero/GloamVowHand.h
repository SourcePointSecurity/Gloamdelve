// Vows at play (6-A6): sees whether a promise is kept below, and gives what cannot be said as an effect. The rules are in Rules/GloamVows.h.
//
// Nobody breaks his word by accident. What is done with a button is stopped the first time and said out loud; whoever means it does it again.
// Only then, and only when it really happens, the vow is broken.
//
// Namespace GloamVowWorld is what other files call, one line each. Everything there answers "nothing forbids it" without a vow, at the
// harbour, and for a lent hero: the day's dive and the practice raft keep nobody's word.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamVows.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamVowHand.generated.h"

class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class UGloamHero;
struct FGloamDeed;
namespace GloamFinds { struct FLoad; }

namespace GloamVowWorld
{
	bool Stops(const UObject* From, EGloamVowAct Act);                  // true: not yet, he has been told what he is about to do
	bool Stops(const UObject* From, const AGloamUsable& Thing);         // the same for what he presses: chest, shrine, trader, hatch, bell
	bool Stops(const UObject* From, EGloamSpell Skill);
	void WentOff(const UObject* From, EGloamSpell Skill);
	void StruckSleeper(const UObject* From, uint64 Blow);               // the first blow at somebody who has not seen him
	bool LeavesFilings(const UObject* From);                            // Open hand
	FGloamItem Better(const UObject* From, const FGloamItem& Find, const GloamFinds::FLoad& Load);      // and what it gives: the find itself, or one a step rarer
	bool NoChart(const UObject* From);                                  // no small map either
	FString HomeWords(const UObject* From);                             // for the question before he goes home; empty: he may
}

UCLASS()
class UGloamVowHand : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamVowHand* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	bool Stops(EGloamVowAct Act);
	bool Stops(EGloamSpell Skill);
	void WentOff(EGloamSpell Skill);
	void StruckSleeper(uint64 Blow);
	bool Leaves() const { return bLeaves; }
	bool HasNoChart() const { return bNoChart; }
	const UGloamHero* Sworn() const;                            // the own hero, while he is below and something holds; else null
	int32 Standing() const { return Stand; }                    // foes that count for None left, looked up twice a second
	int32 StillToFall() const;                                  // 0: he may leave
	bool IsAtExit() const { return bAtExit; }
	bool IsAsking() const { return AskedLeft > 0.f; }           // he has just been told: the mark on the screen lights up
	FString Describe() const;                                   // for the console

private:
	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void HeroChanged();
	void Bind(UGloamHero* Hero);
	void Look(const AGloamGameMode& Mode);
	void FloorEntered(UGloamHero& Hero, const AGloamGameMode& Mode);
	void FloorDone(UGloamHero& Hero, const AGloamGameMode& Mode);
	void BossFell(UGloamHero& Hero, AGloamGameMode& Mode, const FGloamDeed& Deed);
	void Break(EGloamVowAct Act);
	void WriteTime(UGloamHero& Hero);
	void Say(const FText& Line, const FLinearColor& Colour) const;
	UGloamHero* OwnHero() const;                                // null for a lent hero

	TWeakObjectPtr<UGloamHero> Bound;
	FDelegateHandle Ear;
	FDelegateHandle Change;

	EGloamVowAct Asked = EGloamVowAct::None;                    // what he was told about last
	EGloamVowAct Meant = EGloamVowAct::None;                    // and did again: when it happens, his word is broken
	int32 Presses = 0;
	float AskedLeft = 0.f;
	float AskedAge = 0.f;                                       // since a press that counted
	float AskedAgo = 0.f;                                       // since anybody asked at all: a held button asks in every frame
	float MeantLeft = 0.f;                                      // what he meant in a fight he does not mean for ever

	float LookRest = 0.f;
	float Unwritten = 0.f;                                      // seconds of the candle
	uint64 BlowSeen = 0;
	int32 Stand = 0;
	int32 Told = 0;                                             // of the candle: how many times he was warned on this floor
	bool bLeaves = false;
	bool bNoChart = false;
	bool bAtExit = false;
	bool bBelow = false;                                        // he has been on a floor since he came into the game or home
	bool bFell = false;                                         // and fell on it: he is carried home, that is no way back
	bool bSameCoat = true;
	bool bFriend = false;
	bool bReminded = false;
};
