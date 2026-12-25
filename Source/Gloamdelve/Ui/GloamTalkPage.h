// The short talk of round six (6-C3): one picture of whoever speaks, two to four short lines, then the answers, then one line back.
// Everybody who has something to say uses this one box: crossings, echoes, people below, lenders, companions, those who kneel.
//
//     FGloamTalk Talk;
//     Talk.Speaker = TEXT("Marrow");  Talk.Picture = TEXT("T_Talk_Marrow");  Talk.Lines = { ... };
//     Talk.Answers.Add({ TEXT("Yes"), TEXT("20 filings"), TEXT("She will remember it") });
//     Talk.Chosen = [this](int32 Answer) { return FString(TEXT("Good.")); };       // while the box is open: pay, write down. Empty: not possible
//     Talk.After = [this](int32 Answer) { ... };                                   // the box has gone. INDEX_NONE: he left without a word
//     GloamTalk::Open(this, MoveTemp(Talk));
//
// The game holds its breath while the box is open, and it opens only when no foe is awake near by. B leaves at any time.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

struct FGloamTalkAnswer
{
	FString Text;                           // twelve words at most
	FString Price;                          // what it costs now; may be empty
	FString Hint;                           // what kind of thing may follow
	FString Why;                            // not empty: it cannot be chosen, and this is why. One of them at most
};

struct FGloamTalk
{
	FString Title;                          // small, above the speaker; may be empty
	FString Speaker;
	FName Picture;                          // without one there is a plate with the speaker's name
	TArray<FString> Lines;
	TArray<FGloamTalkAnswer> Answers;       // none: A closes it
	FString Leave;                          // what B is called; empty: Leave
	TFunction<FString(int32)> Chosen;
	TFunction<void(int32)> After;
	bool bEvenInAFight = false;             // only for those who kneel: he is awake himself. The caller has looked round for others
};

namespace GloamTalk
{
	inline constexpr int32 MostLines = 4;
	inline constexpr int32 MostAnswers = 4;
	inline constexpr float SecondsAWord = 0.16f;       // a line appears when the one before it can have been read, fast
	inline constexpr float CalmReach = 1500.f;

	bool Open(const UObject* WorldContext, FGloamTalk&& Talk);      // false: not now, and nothing has happened
	bool IsCalm(const UObject* WorldContext, const AActor* Except = nullptr);         // no foe awake within reach, or none but this one
	bool IsOpen(const UObject* WorldContext);
}

class UGloamTalkPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Closing() override;
	virtual void Step(float DeltaTime) override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;

private:
	enum class EPart : uint8 { Lines, Answers, Reply };
	enum : int32 { NextId = 10, AnswerBase = 20 };

	void Go(EPart Next);
	float SecondsFor(const FString& Line) const;

	FGloamTalk Now;
	EPart Part = EPart::Lines;
	FString Reply;
	int32 Shown = 1;                        // lines
	int32 Given = INDEX_NONE;
	float Clock = 0.f;                      // since this line or this part began
	bool bHas = false;
};
