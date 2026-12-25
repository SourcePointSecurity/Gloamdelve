// The page of the house: who lives there and what they do, what has happened, the hero's own room, letters, and heroes ashore.
// Five tabs. On the left a list, on the right what is chosen and what can be done with it. Everything that can be done is made as a
// row of data in one place for each tab, so the drawing knows nothing of the house. Round six, G1 to G4 and G6.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

struct FGloamHarbourSave;

namespace GloamHomePage
{
	enum class ETab : uint8 { People, Happened, Cabin, Letters, Ashore, Count };
	void Open(const UObject* WorldContext, ETab Tab, FName Who = NAME_None);        // opens the screen there
	void Look(ETab Tab, FName Who);                                                 // the next time it opens
}

class UGloamHomePage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Closing() override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }      // whoever opens it says where
	virtual void Focused(int32 Id, bool bByPad) override;
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Press(EGloamKey Key) override;
	virtual void Back() override;                                   // from a choice to the deeds, from those to the list, then out
	virtual void StartKey() override { FGloamPage::Back(); }
	virtual void Scroll(float Amount) override;

private:
	using ETab = GloamHomePage::ETab;
	enum : int32 { RowBase = 100, ActBase = 1000 };

	struct FRow
	{
		FString Label;
		FString Under;
		FLinearColor Mark = FLinearColor::Transparent;              // a dot: something waits here
		FName Id;
		FGuid Hero;
		int32 Index = INDEX_NONE;
		int32 Kind = 0;                                             // what the tab makes of it
	};
	struct FAct
	{
		FString Label;
		FString Under;
		FString Why;                                                // why not, when it cannot be done
		bool bOn = true;
		float Hold = 0.f;
		TFunction<void()> Do;
	};
	struct FLine
	{
		FString Words;
		FLinearColor Colour;
		float Size = 20.f;
		bool bBold = false;
	};

	void Rebuild();                                                 // list, sheet and deeds of what is chosen
	void BuildRows(const UGloamHero& Who);
	void BuildSheet();
	void AfterDeed();
	void Go(ETab Next);

	void SheetOfPerson(const FGloamHeroSave& Data, FName Id);
	void ActsOfPerson(const FGloamHeroSave& Data, FName Id);
	void SheetOfHappening(const FGloamHeroSave& Data, const FRow& Row);
	void SheetOfCabin(const FGloamHeroSave& Data, const FRow& Row);
	void SheetOfLetter(const FGloamHeroSave& Data, const FRow& Row);
	void SheetOfAshore(const FGloamHeroSave& Data, const FRow& Row);

	// Second step of a deed: which item, which part, which line. The list takes the place of the deeds until it is done or left.
	void Choose(const FString& Title, TArray<FAct> List);
	void ChooseItem(const FString& Title, TFunction<FAct(int32 Cell)> Offer);        // an act without Do: this cell is not offered
	void ChooseLineOf(int32 Cell);
	void ChooseLaidLine();
	void ChooseTradeFor(EGloamPart Given);

	void Add(const FString& Label, const FString& Under, TFunction<void()> Do, bool bOn = true, const FString& Why = FString(), float Hold = 0.f);
	void Tell(const FString& Words, const FLinearColor& Colour, float Size = 20.f, bool bBold = false);
	bool Do(TFunctionRef<bool(FGloamHeroSave&)> Edit, EGloamCue Sound, const FString& Told = FString());     // through Change, with sound; false says no
	const TArray<FAct>& Shown() const { return bChoosing ? Choices : Acts; }
	const FRow* Chosen() const { return Rows.IsValidIndex(At) ? &Rows[At] : nullptr; }

	ETab Tab = ETab::People;
	int32 At = 0;
	TArray<FRow> Rows;
	FString Title;
	FString Beside;                                                 // right of the title
	int32 Liking = 0;                                               // -3 to 3, for the marks
	bool bHasStep = false;
	TArray<FLine> Lines;
	TArray<FAct> Acts;
	TArray<FAct> Choices;
	FString ChoiceTitle;
	bool bChoosing = false;
	bool bChanged = false;                                          // write the hero when the page closes
	int32 Waiting[static_cast<int32>(GloamHomePage::ETab::Count)] = {};
	FGloamScroll RowScroll;
	FGloamScroll ActScroll;
	bool bShowFocus = true;                                         // the list follows the highlight, once after each move
};
