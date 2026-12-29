#include "Ui/GloamErrandPage.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamParts.h"
#include "Ui/GloamCraftPage.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamHeroScreens.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamWords.h"
#include "World/GloamErrandsBelow.h"

namespace GloamErrandPageLocal
{
	using namespace GloamStyle;

	constexpr float LeftX = 48.f;
	constexpr float LeftWide = 1180.f;
	constexpr float RightX = 1252.f;
	constexpr float RightWide = 620.f;
	constexpr float Top = 128.f;
	constexpr int32 PickColumns = 10;           // cells of the satchel
	constexpr float PickStep = 112.f;
	constexpr EGloamSlot ProofSlots[] = { EGloamSlot::Helmet, EGloamSlot::Chest, EGloamSlot::Gloves, EGloamSlot::Boots };

	FString Filings(int32 Price) { return GloamWords::Filings(Price); }
}

// ---------------------------------------------------------------- The tabs

EGloamFolk UGloamErrandPage::KeeperOf(EGloamScreen Which)
{
	switch (Which)
	{
	case EGloamScreen::Contracts:   return EGloamFolk::Orla;
	case EGloamScreen::Bench:       return EGloamFolk::Bram;
	case EGloamScreen::LensGrinder: return EGloamFolk::Pell;
	case EGloamScreen::Trader:      return EGloamFolk::Marrow;
	case EGloamScreen::Stash:       return EGloamFolk::Tobit;
	default:                        return EGloamFolk::Count;
	}
}

EGloamScreen UGloamErrandPage::ScreenOf(EGloamFolk Which)
{
	switch (Which)
	{
	case EGloamFolk::Orla:   return EGloamScreen::Contracts;
	case EGloamFolk::Bram:   return EGloamScreen::Bench;
	case EGloamFolk::Pell:   return EGloamScreen::LensGrinder;
	case EGloamFolk::Marrow: return EGloamScreen::Trader;
	case EGloamFolk::Tobit:  return EGloamScreen::Stash;
	default:                 return EGloamScreen::None;
	}
}

const TCHAR* UGloamErrandPage::WordOf(EGloamFolk Which)
{
	switch (Which)
	{
	case EGloamFolk::Orla:   return TEXT("Contracts");
	case EGloamFolk::Bram:   return TEXT("Rework");
	case EGloamFolk::Pell:   return TEXT("Lenses");
	case EGloamFolk::Marrow: return TEXT("Trade");
	default:                 return TEXT("Chest");
	}
}

void UGloamErrandPage::Strip(FGloamGui& G, EGloamFolk Which, bool bErrandShown)
{
	using namespace GloamErrandPageLocal;
	// Bram's own page has a strip already, so there it is one more tab at its left end.
	const bool bJoins = Which == EGloamFolk::Bram && !bErrandShown;
	const UGloamHero* Who = UGloamGameInstance::HeroOf(G.Ui);
	const bool bNews = Who && GloamErrands::HasNews(Who->Data(), Which);
	float X = bJoins ? 668.f : 600.f;
	if (!bJoins) { X += G.Badge(X, 62.f, GloamNav::Label(EGloamKey::Prev, G.bPad)) + 12.f; }
	for (int32 Index = 0; Index < (bJoins ? 1 : 2); ++Index)
	{
		const int32 Id = Index == 0 ? static_cast<int32>(TabErrand) : static_cast<int32>(TabOwn);
		const FSlateRect R = Box(X, 34.f, 176.f, 56.f);
		const bool bHere = (Index == 0) == bErrandShown;
		const bool bOver = G.Hovered == Id && !G.bPad;
		G.Hot(Id, R, 0.f, true);
		G.Plate(R, bHere ? Lit : bOver ? Raised : GloamStyle::Plate, bHere ? Brass : BrassDim, 14.f, CutTL | CutTR);
		if (bHere) { G.Rect(FSlateRect(R.Left + 2.f, R.Bottom - 4.f, R.Right - 2.f, R.Bottom), Amber); }
		G.Fit(Grow(R, -8.f), Index == 0 ? TEXT("Errand") : WordOf(Which), 20.f, bHere ? Amber : bOver ? Ink : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
		if (Index == 0 && bNews) { G.Disc(FVector2f(R.Right - 16.f, R.Top + 16.f), 6.f, WithAlpha(Teal, G.Pulse())); }
		X += 184.f;
	}
	if (!bJoins) { G.Badge(X + 4.f, 62.f, GloamNav::Label(EGloamKey::Next, G.bPad)); }
}

void UGloamErrandPage::DrawTabs(const FGloamPage& Held, FGloamGui& G)
{
	const EGloamFolk Which = KeeperOf(Held.Screen);
	if (Which == EGloamFolk::Count) { return; }
	const AGloamGameMode* Delve = AGloamGameMode::Get(G.Ui);
	if (Delve && Delve->IsAtMooring()) { Strip(G, Which, false); }
}

bool UGloamErrandPage::TookTab(const FGloamPage& Held, int32 HotId)
{
	const EGloamFolk Which = HotId == TabErrand ? KeeperOf(Held.Screen) : EGloamFolk::Count;
	UGloamUi* Screens = Which != EGloamFolk::Count ? UGloamUi::Get(Held.Host) : nullptr;
	UGloamErrands* Errands = Screens ? UGloamErrands::Get(Held.Host) : nullptr;
	const AGloamGameMode* Delve = AGloamGameMode::Get(Held.Host);
	if (!Errands || !Delve || !Delve->IsAtMooring()) { return false; }
	Errands->Visit(Which);
	Screens->OpenScreen(EGloamScreen::Errand);
	return true;
}

bool UGloamErrandPage::TookKey(const FGloamPage& Held, EGloamKey Key)
{
	// At Bram's the right shoulder goes on to the next of his own tabs.
	const bool bMine = Key == EGloamKey::Prev || (Key == EGloamKey::Next && Held.Screen != EGloamScreen::Bench);
	return bMine && TookTab(Held, TabErrand);
}

FString UGloamErrandPage::CarriedLine(const FGloamHeroSave& Hero)
{
	FString Out;
	for (const FName Id : GloamErrands::CarriedOnes(Hero))
	{
		const GloamErrands::FErrand* Row = GloamErrands::Find(Id);
		if (!Row) { continue; }
		Out += FString::Printf(TEXT("%s%s: %s"), Out.IsEmpty() ? TEXT("Errands. ") : TEXT(";  "), *GloamRules::FolkName(Row->Who).ToString(), *GloamErrands::TaskLine(Hero, Id).ToString());
	}
	return Out;
}

// ---------------------------------------------------------------- What is there

EGloamFolk UGloamErrandPage::Talker() const
{
	const UGloamErrands* Errands = UGloamErrands::Get(Host);
	return Errands && Errands->Visiting() < EGloamFolk::Count ? Errands->Visiting() : EGloamFolk::Orla;
}

bool UGloamErrandPage::AtHome() const
{
	const AGloamGameMode* Delve = Mode();
	return Delve && Delve->IsAtMooring();
}

void UGloamErrandPage::Opened()
{
	Part = EPart::Talk;
	Ended = FName();
	// What was to be brought may lie in the bag by now, or not any more.
	if (UGloamHero* Who = Hero(); Who && AtHome()) { Who->Change([](FGloamHeroSave& Data) { return GloamErrands::Look(Data); }); }
	Refresh();
	Cue(EGloamCue::PageRustle);
}

void UGloamErrandPage::Refresh()
{
	using namespace GloamErrandPageLocal;
	Wares.Reset();
	Picks.Reset();
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	const FGloamHeroSave& Data = Who->Data();
	const EGloamFolk Which = Talker();

	const auto Offer = [this, &Data](EWare What, int32 Index, const FString& Label, const FString& Under, int32 Price) -> FWare&
	{
		FWare& One = Wares.AddDefaulted_GetRef();
		One.What = What;
		One.Index = Index;
		One.Label = Label;
		One.Under = Under;
		One.Price = Price;
		One.bMay = Price <= Data.Filings;
		return One;
	};
	if (Which == EGloamFolk::Bram && GloamErrands::SellsProofCoat(Data))
	{
		for (const EGloamSlot Slot : ProofSlots)
		{
			const FGloamItem Item = GloamErrands::ProofCoat(Data, Slot);
			const int32 Price = GloamErrands::ProofCoatPrice(Data, Slot);
			FWare& One = Offer(EWare::ProofCoat, GloamIndex(Slot), Item.Name, Filings(Price), Price);
			One.Item = Item;
			One.bMay &= Who->FreeCells() > 0;
		}
	}
	if (Which == EGloamFolk::Marrow)
	{
		const TArray<GloamErrands::FPartOffer> Sacks = GloamErrands::PartOffers(Data);
		for (int32 Index = 0; Index < Sacks.Num(); ++Index)
		{
			FWare& One = Offer(EWare::Parts, Index, FString::Printf(TEXT("%d %s"), Sacks[Index].Count, *GloamParts::Name(Sacks[Index].Part).ToString()),
				Sacks[Index].bSold ? FString(TEXT("Sold")) : Filings(Sacks[Index].Price), Sacks[Index].Price);
			One.bMay &= !Sacks[Index].bSold;
		}
		const FGloamSetInfo* Set = GloamRules::FindSet(GloamErrands::SetOrdered(Data));
		if (GloamErrands::Chose(Data, TEXT("Marrow4")) == 2)
		{
			if (GloamErrands::PieceWaits(Data))
			{
				const FGloamItem Item = GloamErrands::PieceOffer(Data);
				const int32 Price = GloamErrands::OfferPriceOfPiece(Data, Item);
				FWare& One = Offer(EWare::Piece, 0, Item.Name, Filings(Price), Price);
				One.Item = Item;
				One.bMay &= Item.IsValid() && Who->FreeCells() > 0;
			}
			Offer(EWare::Order, 0, TEXT("Ask for another set"), Set ? FString::Printf(TEXT("Marrow looks for %s"), *Set->Name.ToString()) : FString(TEXT("No set is named")), 0);
		}
		if (GloamErrands::BuysItems(Data)) { Offer(EWare::Sell, 0, TEXT("Sell from your satchel"), TEXT("Marrow pays twice what salvage gives"), 0); }
		const UGloamErrands* Errands = UGloamErrands::Get(Host);
		if (GloamErrands::WearsCoat(Data) || (Errands && Errands->OwnsCoat()))
		{
			const bool bOn = GloamErrands::CoatOn(Data);
			Offer(EWare::Coat, 0, bOn ? TEXT("Take the named coat off") : TEXT("Put the named coat on"), TEXT("A look only. Every one of your heroes may wear it"), 0);
		}
	}

	switch (Part)
	{
	case EPart::Lens:  for (int32 Index = 1; Index < GloamCount<EGloamLens>(); ++Index) { Picks.Add(Index); } break;
	case EPart::Item:  Picks = GloamErrands::StepFiveItems(Data); break;
	case EPart::Set:
	case EPart::Order:
		for (int32 Index = 0; Index < GloamRules::Sets().Num(); ++Index)
		{
			if (GloamRules::Sets()[Index].ClassMask & (1ull << static_cast<uint32>(Data.HeroClass))) { Picks.Add(Index); }
		}
		break;
	case EPart::Sell:
		for (int32 Index = 0; Index < Data.Pack.Num(); ++Index)
		{
			if (Data.Pack[Index].IsValid() && !Data.Pack[Index].bLocked && !GloamErrands::IsSigned(Data, Data.Pack[Index])) { Picks.Add(Index); }
		}
		break;
	default: break;
	}
}

int32 UGloamErrandPage::FirstFocus() const
{
	if (Part != EPart::Talk) { return PickBase; }
	const UGloamHero* Who = Hero();
	const GloamErrands::FErrand* Row = Who && Ended.IsNone() ? GloamErrands::Find(GloamErrands::NowOf(Who->Data(), Talker())) : nullptr;
	if (!Row) { return WareBase; }
	const int32 Stage = GloamErrands::StageOf(Who->Data(), Row->Id);
	return Stage == GloamErrands::Done ? static_cast<int32>(EndBase) : Stage == GloamErrands::Carried ? static_cast<int32>(PutBackId) : static_cast<int32>(TakeId);
}

void UGloamErrandPage::Go(EPart Next)
{
	Part = Next;
	Refresh();
	if (Host) { Host->Turned(FirstFocus()); }
}

// ---------------------------------------------------------------- What is done

void UGloamErrandPage::Accept(int32 Id, bool bByPad)
{
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	const FGloamHeroSave& Data = Who->Data();
	if (Id == TabOwn) { Press(EGloamKey::Next); return; }
	if (!AtHome()) { Deny(TEXT("They are at the Mooring. Down here you can only read it.")); return; }
	const FName Now = Ended.IsNone() ? GloamErrands::NowOf(Data, Talker()) : FName();

	if (Part != EPart::Talk)
	{
		const int32 Index = Id - PickBase;
		if (!Picks.IsValidIndex(Index)) { return; }
		GloamErrands::FEnd With;
		switch (Part)
		{
		case EPart::Lens:
			With.Lens = static_cast<EGloamLens>(Picks[Index]);
			Settle(Wanting, With, GloamRules::Lens(With.Lens).Name.ToString() + TEXT(" lens"));
			break;
		case EPart::Item:
			With.PackIndex = Picks[Index];
			Settle(Wanting, With, GloamHeroParts::NameOf(Data.Pack[Picks[Index]]));
			break;
		case EPart::Set:
			With.Set = GloamRules::Sets()[Picks[Index]].Id;
			Settle(Wanting, With, GloamRules::Sets()[Picks[Index]].Name.ToString());
			break;
		case EPart::Order:
		{
			const FGloamSetInfo& Set = GloamRules::Sets()[Picks[Index]];
			const FName Named = Set.Id;
			if (!Who->Change([Named](FGloamHeroSave& Save) { return GloamErrands::OrderSet(Save, Named); })) { Deny(TEXT("Marrow looks for that one already.")); return; }
			AfterDeal(FString::Printf(TEXT("Marrow will look for %s"), *Set.Name.ToString()), GloamRarityColour(EGloamRarity::Matched));
			Go(EPart::Talk);
			break;
		}
		case EPart::Sell:
		{
			const int32 Cell = Picks[Index];
			const FString Name = GloamHeroParts::NameOf(Data.Pack[Cell]);
			const int32 Worth = GloamErrands::SellWorth(Data, Data.Pack[Cell]);
			if (!Who->Change([Cell](FGloamHeroSave& Save) { return GloamErrands::Sell(Save, Cell); })) { Deny(); return; }
			Cue(EGloamCue::Filings);
			AfterDeal(FString::Printf(TEXT("%s for %s"), *Name, *GloamWords::Filings(Worth)), GloamStyle::Amber);
			if (Picks.Num() == 0) { Go(EPart::Talk); }
			else if (Host) { Host->Turned(PickBase + FMath::Min(Index, Picks.Num() - 1)); }
			break;
		}
		default: break;
		}
		return;
	}

	if (Id == TakeId)
	{
		if (GloamErrands::CountCarried(Data) >= GloamErrands::MostCarried) { Deny(TEXT("You carry three already. End one, or put one back.")); return; }
		if (!Who->Change([Now](FGloamHeroSave& Save) { const bool bTaken = GloamErrands::Take(Save, Now); GloamErrands::Look(Save); return bTaken; })) { Deny(); return; }
		Cue(EGloamCue::ContractDone);
		AfterDeal(GloamErrands::TaskLine(Data, Now).ToString(), GloamStyle::Amber);
		Go(EPart::Talk);
	}
	else if (Id == PutBackId)
	{
		if (!Who->Change([Now](FGloamHeroSave& Save) { return GloamErrands::PutBack(Save, Now); })) { Deny(); return; }
		Cue(EGloamCue::UiBack);
		AfterDeal(TEXT("Put back. What you have done for it still counts"), GloamStyle::Ink);
		Go(EPart::Talk);
	}
	else if (Id == EndBase || Id == EndBase + 1) { Choose(Id - EndBase + 1); }
	else if (const FWare* Ware = WareAt(Id))
	{
		const FWare Wanted = *Ware;                    // the list is made again while it is bought
		TakeWare(Wanted);
	}
}

void UGloamErrandPage::Choose(int32 Way)
{
	const UGloamHero* Who = Hero();
	const GloamErrands::FErrand* Row = Who ? GloamErrands::Find(GloamErrands::NowOf(Who->Data(), Talker())) : nullptr;
	if (!Row || GloamErrands::StageOf(Who->Data(), Row->Id) != GloamErrands::Done) { Deny(TEXT("Not done yet.")); return; }
	Wanting = Way;
	switch (GloamErrands::Wants(Row->Id, Way))
	{
	case GloamErrands::EWants::LensThree:
	case GloamErrands::EWants::LensFive: Cue(EGloamCue::UiAccept); Go(EPart::Lens); break;
	case GloamErrands::EWants::ItemFive: Cue(EGloamCue::UiAccept); Go(EPart::Item); break;
	case GloamErrands::EWants::SetName:  Cue(EGloamCue::UiAccept); Go(EPart::Set); break;
	default: Settle(Way, GloamErrands::FEnd(), FString()); break;
	}
}

void UGloamErrandPage::Settle(int32 Way, const GloamErrands::FEnd& With, const FString& Asked)
{
	const UGloamHero* Who = Hero();
	const GloamErrands::FErrand* Row = Who ? GloamErrands::Find(GloamErrands::NowOf(Who->Data(), Talker())) : nullptr;
	if (!Row) { return; }
	const FString Body = FString::Printf(TEXT("%s\n%sIt stays so for good."), *Row->Gives[Way - 1].ToString(), Asked.IsEmpty() ? TEXT("") : *(Asked + TEXT(". ")));
	Ask(Row->Pick[Way - 1].ToString() + TEXT("?"), Body, { { TEXT("So be it"), [this, Way, With]() { Finish(Way, With); } }, { TEXT("Not yet"), nullptr } });
}

void UGloamErrandPage::Finish(int32 Way, const GloamErrands::FEnd& With)
{
	UGloamHero* Who = Hero();
	UGloamErrands* Errands = UGloamErrands::Get(Host);
	const FName Id = Who ? GloamErrands::NowOf(Who->Data(), Talker()) : FName();
	const GloamErrands::FErrand* Row = GloamErrands::Find(Id);
	if (!Row || !Errands) { return; }
	FText Why;
	if (!Who->Change([Id, Way, &With, &Why](FGloamHeroSave& Save) { return GloamErrands::End(Save, Id, Way, With, &Why); })) { Deny(Why.ToString()); return; }
	Errands->Ended(Id, Way);
	Ended = Id;
	EndedWay = Way;
	Cue(EGloamCue::PickupStoried);
	Say(Row->Gives[Way - 1].ToString(), GloamStyle::Teal);
	Go(EPart::Talk);
}

void UGloamErrandPage::TakeWare(const FWare& Ware)
{
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	if (Ware.What == EWare::Order) { Cue(EGloamCue::UiAccept); Go(EPart::Order); return; }
	if (Ware.What == EWare::Sell)
	{
		Go(EPart::Sell);
		if (Picks.Num() == 0) { Go(EPart::Talk); Deny(TEXT("There is nothing to sell. What is locked stays with you.")); return; }
		Cue(EGloamCue::UiAccept);
		return;
	}
	if (Ware.What == EWare::Coat)
	{
		const bool bOn = !GloamErrands::CoatOn(Who->Data());
		Who->Change([bOn](FGloamHeroSave& Save) { return GloamErrands::SetCoat(Save, bOn); });
		Cue(EGloamCue::UiEquip);
		AfterDeal(bOn ? TEXT("It fits. It should not, but it does") : TEXT("The coat hangs at Marrow's again"), GloamStyle::Ink);
		return;
	}
	if (Who->Data().Filings < Ware.Price) { Deny(FString::Printf(TEXT("It costs %s."), *GloamWords::Filings(Ware.Price))); return; }
	if (Ware.What != EWare::Parts && Who->FreeCells() <= 0) { Deny(TEXT("The satchel is full.")); return; }
	const bool bBought = Who->Change([&Ware](FGloamHeroSave& Save)
	{
		return Ware.What == EWare::ProofCoat ? GloamErrands::BuyProofCoat(Save, static_cast<EGloamSlot>(Ware.Index))
			: Ware.What == EWare::Parts ? GloamErrands::BuyParts(Save, Ware.Index) : GloamErrands::BuyPiece(Save);
	});
	if (!bBought) { Deny(TEXT("That one is gone.")); return; }
	Cue(EGloamCue::Filings);
	AfterDeal(Ware.Label + (Ware.What == EWare::Parts ? TEXT(" for your bag") : TEXT(" is in your satchel")), GloamStyle::Amber);
}

void UGloamErrandPage::AfterDeal(const FString& Line, const FLinearColor& Colour)
{
	Say(Line, Colour);
	if (UGloamGameInstance* Slots = Game()) { Slots->SaveHero(false); }
	Refresh();
}

void UGloamErrandPage::Press(EGloamKey Key)
{
	if (Key != EGloamKey::Prev && Key != EGloamKey::Next) { return; }
	const EGloamFolk Which = Talker();
	UGloamUi* Screens = AtHome() ? Ui() : nullptr;
	if (!Screens) { return; }
	Cue(EGloamCue::UiMove);
	// Round and round through Bram's tabs; the others have only one.
	if (Which == EGloamFolk::Bram && Key == EGloamKey::Prev) { GloamCraftPages::Open(Screens, GloamCraftPages::ETab::Improve); return; }
	Screens->OpenScreen(ScreenOf(Which));
}

void UGloamErrandPage::Back()
{
	if (Part != EPart::Talk) { Go(EPart::Talk); return; }
	FGloamPage::Back();
}

// ---------------------------------------------------------------- Drawing

void UGloamErrandPage::Draw(FGloamGui& G)
{
	using namespace GloamErrandPageLocal;
	GloamHeroParts::Dark(G);
	const UGloamHero* Who = Hero();
	const EGloamFolk Which = Talker();
	GloamHeroParts::KeeperHeading(G, Which, TEXT("Errands"), AtHome());
	if (!Who) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
	GloamHeroParts::Purse(G, 1872.f, 62.f, Who->Data().Filings);
	if (AtHome()) { Strip(G, Which, true); }

	TArray<FGloamPrompt> List;
	const FWare* Ware = Part == EPart::Talk ? WareAt(G.Focus) : nullptr;
	if (Part != EPart::Talk)
	{
		DrawPick(G, *Who);
		if (Picks.Num() > 0) { List.Add({ EGloamKey::Accept, Part == EPart::Sell ? TEXT("Sell it (hold)") : TEXT("This one"), 0.f, false }); }
	}
	else
	{
		if (Ware && Ware->Item.IsValid()) { DrawThing(G, *Who, Ware->Item); }
		else { DrawTalk(G, *Who); }
		DrawSince(G, *Who);
		if (G.Focus == TakeId) { List.Add({ EGloamKey::Accept, TEXT("Take it"), 0.f, false }); }
		else if (G.Focus == PutBackId) { List.Add({ EGloamKey::Accept, TEXT("Put it back (hold)"), 0.f, false }); }
		else if (G.Focus == EndBase || G.Focus == EndBase + 1) { List.Add({ EGloamKey::Accept, TEXT("Choose this"), 0.f, false }); }
		else if (Ware) { List.Add({ EGloamKey::Accept, Ware->Price > 0 ? TEXT("Buy (hold)") : TEXT("Yes"), 0.f, false }); }
	}
	List.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(List);
}

void UGloamErrandPage::DrawWay(FGloamGui& G, const GloamErrands::FErrand& Row, int32 Way, const FSlateRect& R, bool bOpen) const
{
	using namespace GloamErrandPageLocal;
	const int32 Id = EndBase + Way - 1;
	const bool bLit = bOpen && G.Is(Id);
	if (bOpen) { G.Hot(Id, R); }
	G.Plate(R, bLit ? Lit : bOpen ? Raised : GloamStyle::Plate, bLit ? Brass : BrassDim, 18.f, CutTL | CutBR);
	const float X = R.Left + 28.f;
	const float Room = R.Right - R.Left - 56.f;
	G.Fit(Box(X, R.Top + 16.f, Room, 40.f), Row.Pick[Way - 1].ToString(), 25.f, bOpen ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
	G.ParaIn(FSlateRect(X, R.Top + 66.f, X + Room, R.Bottom - 16.f), Row.Gives[Way - 1].ToString(), 21.f, bOpen ? Ink : InkDim);
	if (bLit) { G.FocusFrame(R, 20.f); }
}

void UGloamErrandPage::DrawTalk(FGloamGui& G, const UGloamHero& Who) const
{
	using namespace GloamErrandPageLocal;
	const FGloamHeroSave& Data = Who.Data();
	const EGloamFolk Which = Talker();
	const FSlateRect Sheet = Box(LeftX, Top, LeftWide, 420.f);
	const FName Portrait(*(TEXT("T_Talk_") + StaticEnum<EGloamFolk>()->GetNameStringByValue(static_cast<int64>(Which))));
	const float Beside = G.HasPicture(Portrait) ? 296.f : 0.f;                 // the words stand beside the face
	const float X = Sheet.Left + 36.f + Beside;
	const float Room = LeftWide - 72.f - Beside;
	G.Plate(Sheet, GloamStyle::Plate, Brass, 24.f, CutAll);
	if (Beside > 0.f)
	{
		const FSlateRect Face = Box(Sheet.Left + 24.f, Sheet.Top + 20.f, 285.f, 380.f);
		G.Plate(Face, Night, BrassDim, 14.f, CutTL | CutBR);
		G.Picture(Portrait, FString(), Grow(Face, -6.f), Ink);
	}
	// Five marks: how far one has come with this person.
	for (int32 Number = 1; Number <= GloamErrands::PerPerson; ++Number)
	{
		const FVector2f At(Sheet.Right - 42.f - (GloamErrands::PerPerson - Number) * 34.f, Sheet.Top + 42.f);
		const int32 Stage = GloamErrands::StageOf(Data, GloamErrands::IdOf(Which, Number));
		G.Disc(At, 11.f, Stage == GloamErrands::Ended ? Amber : BrassDim);
		if (Stage == GloamErrands::Carried || Stage == GloamErrands::Done) { G.Disc(At, 6.f, WithAlpha(Teal, G.Pulse())); }
	}

	// The last word of the one that has just ended.
	if (const GloamErrands::FErrand* Past = GloamErrands::Find(Ended); Past && EndedWay > 0)
	{
		G.Fit(Box(X, Sheet.Top + 20.f, Room - 200.f, 46.f), Past->Name.ToString(), 31.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		G.ParaIn(FSlateRect(X, Sheet.Top + 88.f, X + Room, Sheet.Top + 290.f), Past->Thanks[EndedWay - 1].ToString(), 25.f, Ink);
		G.ParaIn(FSlateRect(X, Sheet.Top + 306.f, X + Room, Sheet.Bottom - 20.f), Past->Gives[EndedWay - 1].ToString(), 22.f, Teal, EGloamFace::Bold);
		return;
	}

	const GloamErrands::FErrand* Row = GloamErrands::Find(GloamErrands::NowOf(Data, Which));
	if (!Row)
	{
		G.Fit(Box(X, Sheet.Top + 20.f, Room - 200.f, 46.f), TEXT("Nothing just now"), 31.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.ParaIn(FSlateRect(X, Sheet.Top + 88.f, X + Room, Sheet.Top + 260.f), GloamErrands::NextWhen(Data, Which).ToString(), 23.f, Ink);
		const FString Others = CarriedLine(Data);
		if (!Others.IsEmpty()) { G.ParaIn(FSlateRect(X, Sheet.Top + 280.f, X + Room, Sheet.Bottom - 20.f), Others, 20.f, Amber); }
		return;
	}

	const int32 Stage = GloamErrands::StageOf(Data, Row->Id);
	const bool bDone = Stage == GloamErrands::Done;
	const int32 Have = GloamErrands::HaveOf(Data, Row->Id);
	G.Fit(Box(X, Sheet.Top + 20.f, Room - 200.f, 46.f), Row->Name.ToString(), 31.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.ParaIn(FSlateRect(X, Sheet.Top + 82.f, X + Room, Sheet.Top + 262.f), (bDone ? Row->Back : Row->Story).ToString(), 23.f, Ink);
	G.Rule(X + 5.f, Sheet.Top + 278.f, Room);
	G.Fit(Box(X, Sheet.Top + 288.f, Room, 30.f), bDone ? TEXT("Done") : TEXT("What to do"), 18.f, bDone ? Teal : InkDim);
	G.ParaIn(FSlateRect(X, Sheet.Top + 318.f, X + Room, Sheet.Top + 376.f), GloamErrands::TaskLine(Data, Row->Id).ToString(), 22.f, bDone ? Teal : Ink, EGloamFace::Bold);
	const float Share = FMath::Clamp(static_cast<float>(Have) / FMath::Max(1, Row->Need), 0.f, 1.f);
	const FSlateRect Gauge = Box(X, Sheet.Top + 388.f, Room, 12.f);
	G.Rect(Gauge, Night);
	G.Rect(FSlateRect(Gauge.Left, Gauge.Top, Gauge.Left + Room * Share, Gauge.Bottom), bDone ? Teal : Amber);

	G.Fit(Box(LeftX, Sheet.Bottom + 14.f, LeftWide, 34.f), bDone ? TEXT("How does it end? You can choose once.") : TEXT("It can end in two ways. You choose when it is done."), 20.f, bDone ? Amber : InkDim);
	const float WayTop = Sheet.Bottom + 54.f;
	const float WayWide = (LeftWide - 20.f) * 0.5f;
	for (int32 Way = 1; Way <= 2; ++Way) { DrawWay(G, *Row, Way, Box(LeftX + (Way - 1) * (WayWide + 20.f), WayTop, WayWide, 190.f), bDone && AtHome()); }

	const float ButtonTop = WayTop + 210.f;
	if (Stage == GloamErrands::Open)
	{
		const bool bRoom = GloamErrands::CountCarried(Data) < GloamErrands::MostCarried;
		G.Button(TakeId, Box(LeftX, ButtonTop, 420.f, 76.f), TEXT("Take it"), bRoom, bRoom ? FString::Printf(TEXT("You carry %d of %d"), GloamErrands::CountCarried(Data), GloamErrands::MostCarried) : FString(TEXT("You carry three already")));
	}
	else if (Stage == GloamErrands::Carried) { G.Button(PutBackId, Box(LeftX, ButtonTop, 420.f, 76.f), TEXT("Put it back"), true, TEXT("What you have done still counts"), HoldSeconds); }
	const FString Others = CarriedLine(Data);
	if (!Others.IsEmpty() && !bDone) { G.ParaIn(FSlateRect(LeftX + 444.f, ButtonTop, LeftX + LeftWide, ButtonTop + 100.f), Others, 18.f, InkDim); }
}

void UGloamErrandPage::DrawSince(FGloamGui& G, const UGloamHero& Who) const
{
	using namespace GloamErrandPageLocal;
	const FGloamHeroSave& Data = Who.Data();
	const FSlateRect Panel(RightX, Top, RightX + RightWide, 992.f);
	G.Plate(Panel, GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
	const float X = Panel.Left + 26.f;
	const float Room = RightWide - 52.f;
	G.Fit(Box(X, Panel.Top + 16.f, Room, 32.f), TEXT("What you have changed here"), 20.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
	// The goods stand at the foot of the panel; what has changed has the rest.
	const float WareHigh = 66.f;
	const float WaresTop = Panel.Bottom - 16.f - Wares.Num() * WareHigh;
	float Y = Panel.Top + 58.f;
	int32 Changed = 0;
	for (int32 Number = 1; Number <= GloamErrands::PerPerson; ++Number)
	{
		const GloamErrands::FErrand* Row = GloamErrands::Find(GloamErrands::IdOf(Talker(), Number));
		const int32 Way = Row ? GloamErrands::Chose(Data, Row->Id) : 0;
		if (Way == 0) { continue; }
		++Changed;
		const float High = FMath::Min(70.f, (WaresTop - Panel.Top - 66.f) / GloamErrands::PerPerson);
		G.Disc(FVector2f(X + 6.f, Y + 14.f), 5.f, Amber);
		G.ParaIn(FSlateRect(X + 24.f, Y, X + Room, Y + High - 8.f), Row->Gives[Way - 1].ToString(), 18.f, Ink);
		Y += High;
	}
	if (Changed == 0) { G.Para(X, Y, Room, TEXT("Nothing yet. Whatever you choose stays, and you will see it here."), 18.f, InkDim, 3); }

	for (int32 Index = 0; Index < Wares.Num(); ++Index)
	{
		const FWare& Ware = Wares[Index];
		const int32 Id = WareBase + Index;
		const FSlateRect R = Box(X, WaresTop + Index * WareHigh, Room, WareHigh - 6.f);
		G.Hot(Id, R, Ware.Price > 0 ? HoldSeconds : 0.f);
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 12.f, CutTL | CutBR);
		const float Side = Ware.Item.IsValid() ? 66.f : 16.f;
		if (Ware.Item.IsValid())
		{
			FGloamItem Shown = Ware.Item;
			Shown.bSeen = true;
			G.ItemCell(0, Box(R.Left + 6.f, R.Top + 4.f, 52.f, 52.f), Shown, FString());
		}
		G.Fit(FSlateRect(R.Left + Side, R.Top + 4.f, R.Right - 12.f, R.Top + 33.f), Ware.Label, 19.f, !Ware.bMay ? InkDim : Ware.Item.IsValid() ? GloamRarityColour(Ware.Item.Rarity) : Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(R.Left + Side, R.Top + 31.f, R.Right - 12.f, R.Bottom - 3.f), Ware.Under, 16.f, Ware.Price > 0 && Ware.bMay ? Amber : InkDim);
		if (bLit)
		{
			if (G.HoldDone > 0.f) { G.Rect(FSlateRect(R.Left + 4.f, R.Bottom - 7.f, R.Left + 4.f + (Room - 8.f) * G.HoldDone, R.Bottom - 2.f), Amber); }
			G.FocusFrame(R, 14.f);
		}
	}
}

void UGloamErrandPage::DrawThing(FGloamGui& G, const UGloamHero& Who, const FGloamItem& Item) const
{
	using namespace GloamErrandPageLocal;
	FGloamItem Shown = Item;
	Shown.bSeen = true;
	const EGloamSlot Versus = Shown.IsValid() && Who.CanWear(Shown) ? GloamHeroScreens::SlotFor(Who, Shown) : EGloamSlot::None;
	G.Fit(Box(LeftX, Top, 560.f, 34.f), TEXT("Made for you"), 20.f, InkDim);
	G.ItemCard(FSlateRect(LeftX, Top + 40.f, LeftX + 570.f, 992.f), Shown, &Who, Versus);
	if (Versus == EGloamSlot::None || !Who.Worn(Versus).IsValid()) { return; }
	G.Fit(Box(LeftX + 610.f, Top, 560.f, 34.f), TEXT("You wear"), 20.f, InkDim);
	G.ItemCard(FSlateRect(LeftX + 610.f, Top + 40.f, LeftX + 1180.f, 992.f), Who.Worn(Versus), &Who, EGloamSlot::None);
}

void UGloamErrandPage::DrawPick(FGloamGui& G, const UGloamHero& Who) const
{
	using namespace GloamErrandPageLocal;
	const FGloamHeroSave& Data = Who.Data();
	const TCHAR* const Title = Part == EPart::Lens ? TEXT("Which kind of lens?") : Part == EPart::Item ? TEXT("Which of your things of step 5?")
		: Part == EPart::Sell ? TEXT("What do you sell?") : TEXT("Which set?");
	G.Fit(Box(LeftX, Top, LeftWide, 44.f), Title, 27.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	const float Y = Top + 62.f;

	if (Part == EPart::Item || Part == EPart::Sell)
	{
		for (int32 Index = 0; Index < Picks.Num(); ++Index)
		{
			G.ItemCell(PickBase + Index, Box(LeftX + (Index % PickColumns) * PickStep, Y + (Index / PickColumns) * PickStep, PickStep - 10.f, PickStep - 10.f), GloamHeroParts::PackItem(Who, Picks[Index]), FString(),
				Part == EPart::Sell ? HoldSeconds : 0.f);
		}
		const int32 At = G.Focus - PickBase;
		if (!Picks.IsValidIndex(At)) { return; }
		const FGloamItem& Item = GloamHeroParts::PackItem(Who, Picks[At]);
		const EGloamSlot Versus = Item.IsValid() && Who.CanWear(Item) ? GloamHeroScreens::SlotFor(Who, Item) : EGloamSlot::None;
		G.ItemCard(FSlateRect(RightX, Top, RightX + RightWide, 900.f), Item, &Who, Part == EPart::Sell ? Versus : EGloamSlot::None);
		if (Part != EPart::Sell) { return; }
		G.Fit(Box(RightX, 916.f, RightWide, 56.f), FString::Printf(TEXT("Marrow pays %s"), *GloamWords::Filings(GloamErrands::SellWorth(Data, Item))), 24.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
		if (G.HoldDone > 0.f) { G.Rect(FSlateRect(RightX, 976.f, RightX + RightWide * G.HoldDone, 984.f), Amber); }
		return;
	}

	const int32 Columns = Part == EPart::Lens ? 6 : 2;
	const float StepX = Part == EPart::Lens ? 304.f : 912.f;
	const float StepY = Part == EPart::Lens ? 176.f : FMath::Min(150.f, 780.f / FMath::Max(1, FMath::DivideAndRoundUp(Picks.Num(), Columns)));
	for (int32 Index = 0; Index < Picks.Num(); ++Index)
	{
		const int32 Id = PickBase + Index;
		const FSlateRect R = Box(LeftX + (Index % Columns) * StepX, Y + (Index / Columns) * StepY, StepX - 12.f, StepY - 12.f);
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 16.f, CutTL | CutBR);
		if (Part == EPart::Lens)
		{
			FGloamLens Lens;
			Lens.Kind = static_cast<EGloamLens>(Picks[Index]);
			const FName Now = GloamErrands::NowOf(Data, Talker());
			Lens.Quality = GloamErrands::Wants(Now, Wanting) == GloamErrands::EWants::LensFive ? 5 : 3;
			GloamHeroParts::LensPicture(G, Lens, Box(R.Left + 12.f, R.Top + 31.f, 102.f, 102.f));
			G.Fit(FSlateRect(R.Left + 122.f, R.Top + 40.f, R.Right - 14.f, R.Bottom - 40.f), GloamRules::Lens(Lens.Kind).Name.ToString(), 23.f, GloamRules::Lens(Lens.Kind).Colour, EGloamAlign::Left, EGloamFace::Bold);
		}
		else
		{
			const FGloamSetInfo& Set = GloamRules::Sets()[Picks[Index]];
			const FString Worn = FString::Printf(TEXT("You wear %d"), GloamRules::PiecesWorn(Data, Set.Id));
			G.Fit(FSlateRect(R.Left + 24.f, R.Top + 6.f, R.Right - 190.f, R.Top + 42.f), Set.Name.ToString(), 23.f, GloamRarityColour(EGloamRarity::Matched), EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(R.Right - 180.f, R.Top + 6.f, R.Right - 20.f, R.Top + 42.f), Worn, 17.f, InkDim, EGloamAlign::Right);
			G.ParaIn(FSlateRect(R.Left + 24.f, R.Top + 42.f, R.Right - 20.f, R.Bottom - 6.f), Set.Blurb.ToString(), 18.f, Ink);
		}
		if (bLit) { G.FocusFrame(R, 18.f); }
	}
}

TSharedPtr<FGloamPage> MakeGloamErrandPage() { return MakeShared<UGloamErrandPage>(); }
