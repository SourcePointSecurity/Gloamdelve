// Talk waits until nobody attacks. A line that somebody says, or a small lesson, that comes in the middle of a fight is kept and shown
// when it has been quiet for a moment. What is too old by then is forgotten. UGloamCover holds one of these for captions and one
// for lessons; UGloamUi::Caption and UGloamUi::ToastLater lead here.
#pragma once

#include "CoreMinimal.h"

class UObject;

struct FGloamHeldTalk
{
	static constexpr float Settle = 1.4f;               // seconds without anybody near who attacks
	static constexpr float Patience = 90.f;             // seconds: later than this it means nothing any more
	static constexpr int32 Most = 3;

	struct FLine
	{
		FString Name;
		FString Words;
		FLinearColor Colour = FLinearColor::White;
		float Age = 0.f;
	};

	void Hold(const FString& Name, const FString& Words, const FLinearColor& Colour = FLinearColor::White);
	void Forget() { Lines.Reset(); }
	// bFight: somebody attacks. bFree: there is room for a line. True: Out is to be shown now.
	bool Step(float DeltaTime, bool bFight, bool bFree, FLine& Out);
	bool IsWaiting() const { return Lines.Num() > 0; }

private:
	TArray<FLine> Lines;
	float Calm = 0.f;
};

namespace GloamTalkWait
{
	inline constexpr float Near = 1700.f;               // cm: whoever is awake within this is after the hero

	bool IsFight(const UObject* WorldContext);          // a boss is up, or a foe that has noticed the hero is near
}
