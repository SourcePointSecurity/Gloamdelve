// One of the five asks for something, and hears how it went. The tab Errand beside their own page: what they ask, what is to
// be done, both ways it can end, what has changed since, and the goods that came with an end. The rules are in
// Rules/GloamErrands.h, what happens below in World/GloamErrandsBelow.h. Here it is only shown.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamErrands.h"
#include "Ui/GloamWidgets.h"

class UGloamErrandPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual void Press(EGloamKey Key) override;
	virtual void Back() override;

	// ---- For the pages the five had before. The host asks these for every page; all but theirs, and all places but the Mooring, say no.
	static void DrawTabs(const FGloamPage& Held, FGloamGui& G);                    // the tab Errand at the top of their page
	static bool TookKey(const FGloamPage& Held, EGloamKey Key);                    // LB and RB lead there
	static bool TookTab(const FGloamPage& Held, int32 HotId);                      // the mouse does too
	static FString CarriedLine(const FGloamHeroSave& Hero);                        // all carried errands in a line or two, empty when there are none

private:
	enum : int32 { TakeId = 10, PutBackId = 11, EndBase = 20, WareBase = 40, PickBase = 200, TabErrand = GloamHotId::TabBase + 20, TabOwn = GloamHotId::TabBase + 21 };
	enum class EPart : uint8 { Talk, Lens, Item, Set, Order, Sell };               // Talk is the page itself; the others choose one of many
	enum class EWare : uint8 { ProofCoat, Parts, Piece, Order, Sell, Coat };
	static constexpr float HoldSeconds = 0.4f;

	struct FWare
	{
		EWare What = EWare::Sell;
		int32 Index = 0;                                                           // a slot of clothing, or a place among the parts
		FString Label;
		FString Under;
		int32 Price = 0;                                                           // 0: it is not bought
		bool bMay = true;
		FGloamItem Item;
	};

	static EGloamFolk KeeperOf(EGloamScreen Which);                                // Count: nobody
	static EGloamScreen ScreenOf(EGloamFolk Which);
	static const TCHAR* WordOf(EGloamFolk Which);                                  // what their own page is called on its tab
	static void Strip(FGloamGui& G, EGloamFolk Which, bool bErrandShown);

	EGloamFolk Talker() const;
	bool AtHome() const;
	void Refresh();                                                                // the wares and lists, after every change
	void Go(EPart Next);
	void Choose(int32 Way);
	void Settle(int32 Way, const GloamErrands::FEnd& With, const FString& Asked);  // asks once more: it is for good
	void Finish(int32 Way, const GloamErrands::FEnd& With);
	void TakeWare(const FWare& Ware);
	void AfterDeal(const FString& Line, const FLinearColor& Colour);

	void DrawTalk(FGloamGui& G, const UGloamHero& Who) const;
	void DrawWay(FGloamGui& G, const GloamErrands::FErrand& Row, int32 Way, const FSlateRect& R, bool bOpen) const;
	void DrawSince(FGloamGui& G, const UGloamHero& Who) const;
	void DrawPick(FGloamGui& G, const UGloamHero& Who) const;
	void DrawThing(FGloamGui& G, const UGloamHero& Who, const FGloamItem& Item) const;
	const FWare* WareAt(int32 Id) const { return Wares.IsValidIndex(Id - WareBase) ? &Wares[Id - WareBase] : nullptr; }

	EPart Part = EPart::Talk;
	int32 Wanting = 0;                         // the way that asked for a lens, an item or a set
	FName Ended;                               // the errand that has just ended: its last word is still to be read
	int32 EndedWay = 0;
	TArray<FWare> Wares;
	TArray<int32> Picks;                       // places in the pack, kinds of lenses or places among all sets
};
