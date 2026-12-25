// Pieces shared by the pages about a hero: the satchel, skills and lens pages, and everything at the Mooring.
// Private to Ui.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

class UGloamHero;

namespace GloamHeroParts
{
	const FGloamItem& Nothing();
	const FGloamItem& PackItem(const UGloamHero& Who, int32 Index);        // an empty item for a bad index
	FString NameOf(const FGloamItem& Item);
	void Dark(FGloamGui& G);                                               // the background of every page here
	void Purse(FGloamGui& G, float Right, float MiddleY, int32 Filings);
	// The name of whoever keeps this place and their trade. Away from the Mooring, the name of the thing itself.
	void KeeperHeading(FGloamGui& G, EGloamFolk Who, const TCHAR* Elsewhere, bool bAtHome);

	template <typename TEnum>
	FName EnumIcon(const TCHAR* Prefix, TEnum Value)
	{
		return FName(*(Prefix + StaticEnum<TEnum>()->GetNameStringByValue(static_cast<int64>(Value))));
	}

	// ---- Lenses.
	void LensPicture(FGloamGui& G, const FGloamLens& Lens, const FSlateRect& R, float A = 1.f);       // with a pip for each quality
	bool MaySet(const UGloamHero& Who, EGloamSpell Spell, int32 Place, EGloamLens Kind);              // fits, and the other place has none of its kind
	int32 FillablePlaces(const UGloamHero& Who);                           // open and empty, with a loose lens that would fit
	FGloamHeroSave LensesOnly(const FGloamHeroSave& Hero);                 // just what GloamRules::Tuned reads, for trying a lens on
	int32& SkillRow();                                                     // from 1: the skills and lens pages share their choice
	// The rows of both pages: the skills of the class, and below them the three that a second calling has borrowed. The borrowed
	// ones stand in the order of their own class, so that a change of buttons does not move them.
	int32 SkillRows(const UGloamHero* Who);
	EGloamSpell SkillInRow(const UGloamHero* Who, int32 Row);              // from 1; None for a row that is not there
	FSlateRect SkillRowBox(int32 Rows, int32 Row, float X, float Wide);    // eleven rows are less high than eight

	// ---- What a skill does, in lines.
	struct FSkillLine
	{
		FString Name;
		FString Before;
		FString After;
		int32 Change = 0;                                                  // 1 better, -1 worse, 0 the same
	};
	// Lenses, second calling and path of A and B are in the numbers.
	TArray<FSkillLine> SkillLines(const UGloamHero& Who, EGloamSpell Spell, const FGloamHeroSave& A, int32 RankA, const FGloamHeroSave& B, int32 RankB);
	const TCHAR* ElementName(EGloamElement Element);

	// ---- Contracts.
	void ContractPicture(FGloamGui& G, const FGloamContractState& Contract, const FSlateRect& R, float A = 1.f);

	// Better or worse, as a share: how one number of a sheet moves.
	inline float ShareOf(float Before, float After) { return After / FMath::Max(0.01f, Before) - 1.f; }
	void ChangeArrow(FGloamGui& G, const FVector2f& Middle, float Size, float Change);

	// ---- The frame of the five hero tabs.
	class FTabPage : public FGloamPage
	{
	public:
		virtual void Press(EGloamKey Key) override;
		virtual void Accept(int32 Id, bool bByPad) override;
		virtual void StartKey() override;

	protected:
		static constexpr int32 TabCount = 5;
		static EGloamScreen Tab(int32 Index);

		void Go(EGloamScreen Next);
		void Turn(int32 By);
		void Jump(EGloamScreen Next);                                      // the key that opened a tab closes it again, and leads here from another
		void DrawFrame(FGloamGui& G, const UGloamHero& Who);
	};
}
