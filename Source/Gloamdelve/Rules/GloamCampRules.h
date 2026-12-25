// Camps (6-B5). Every ordinary floor has one dry room; once in each descent the hero may light a fire there and do two of five
// things. Without a watch somebody may come in the night. Rules and tables only; World/GloamCamp is the fire, Ui/GloamCampPage
// the page.
#pragma once

#include "CoreMinimal.h"
#include "GloamTradesSave.h"

namespace GloamCampRules
{
	// ---- What he can do. Saved. Never rename.
	inline const FName Eat(TEXT("Eat"));
	inline const FName Mend(TEXT("Mend"));
	inline const FName Plan(TEXT("Plan"));
	inline const FName Talk(TEXT("Talk"));
	inline const FName Watch(TEXT("Watch"));
	struct FAct { FName Id; FText Name; FText Line; };
	const TArray<FAct>& Acts();                         // five
	const FAct* FindAct(FName Id);
	inline constexpr int32 PlainActs = 2;               // Vigor 70 and an ember bed may give more: MostActs below

	bool MayLight(const FGloamTradesSave& Save, int32 Stretch);
	bool IsHere(const FGloamTradesSave& Save, int32 Stretch, int32 FloorSeed);     // his fire of this descent burns on this floor
	// More: acts on top of the two, from marks (6-A3) or a Return. False when it is spent, unknown, or he has done enough.
	bool MayDo(const FGloamTradesSave& Save, FName Act, int32 More);
	bool Do(FGloamTradesSave& Save, FName Act, int32 More);
	int32 LeftToDo(const FGloamTradesSave& Save, int32 More);

	// ---- Who comes.
	inline constexpr float VisitShare = 0.3f;
	enum class ESort : uint8 { Good, Choice, Bad };
	enum class EGives : uint8
	{
		Nothing, Leave,                                 // Leave: nothing happens, he goes
		Tonic, Gift, Map, Recipe, Luck, Mended, Secret, Lens, Herbs, Parts,
		Friend,                                         // he will come back another night
		Footpads, Warden, Pack                          // foes, after BadSeconds
	};
	struct FPrice { int32 Filings = 0; int32 Tonics = 0; int32 Herbs = 0; int32 Parts = 0; };     // Filings: for each floor of depth
	struct FAnswer { FText Words; FPrice Price; EGives Gives = EGives::Nothing; EGives Also = EGives::Nothing; };
	struct FVisitor
	{
		FName Id;                                       // saved. Never rename
		ESort Sort = ESort::Good;
		FText Name;
		FText Says;                                     // at most sixty words
		TArray<FAnswer> Answers;                        // at most twelve words each; one for a good guest, none for a bad one
		int32 FromFloor = 1;
	};
	const TArray<FVisitor>& Visitors();                 // twelve: five good, four with a choice, three bad
	const FVisitor* FindVisitor(FName Id);
	inline constexpr float BadSeconds = 4.f;            // from the first sound until a bad one is there

	// Who comes to this fire. From the hero and the descent alone: whoever loads again meets the same one. None: nobody.
	FName Visitor(const FGloamTradesSave& Save, int32 HeroSeed, int32 Stretch, int32 Floor);
	// Once, when he lies down: writes it into the save. With a watch nobody comes, and a friend waits for another night.
	FName Settle(FGloamTradesSave& Save, int32 HeroSeed, int32 Stretch, int32 Floor);
	int32 PriceOf(const FPrice& Price, int32 Floor, float Share);    // in filings. Share: GloamTrades::PriceShare
	void Light(FGloamTradesSave& Save, int32 Stretch, int32 FloorSeed);
}
