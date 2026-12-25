// The page of a life (H1), the cards that ask something of it (origin, habit, memory, scar), and the saved builds.
// Private to Ui. The rules are in Rules/GloamLife.h and Rules/GloamBuilds.h.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamLife.h"
#include "Templates/SharedPointer.h"

class FGloamGui;
class FGloamPage;
class FSlateRect;

TSharedPtr<FGloamPage> MakeGloamLifePage();
TSharedPtr<FGloamPage> MakeGloamLifeCardsPage();
TSharedPtr<FGloamPage> MakeGloamBuildsPage();

namespace GloamLifePages
{
	enum class EAsk : uint8 { None, Scar, Origin, Habit, Memory };

	// What would be asked next. Scars may be taken anywhere, everything else at the Mooring only.
	EAsk Next(const FGloamHeroSave& Hero, bool bAtMooring);
	void Picture(FGloamGui& G, const FGloamLifeRow& Row, const FSlateRect& R, float A = 1.f);

	// Other rounds put one line each on the Life page: the vow, a debt, how the three powers think of the hero.
	struct FLine
	{
		FText Name;
		FText Value;
	};
	using FAddLines = void (*)(const FGloamHeroSave&, TArray<FLine>&);
	void AlsoShow(FAddLines Who);
	TArray<FLine> OtherLines(const FGloamHeroSave& Hero);
	FString TradesLine(FName Origin);                       // "listening, finding ways"; empty for one without trades of its own
}
