#include "Ui/GloamHarbourPage.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamParts.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"
#include "World/GloamHarbourRafts.h"

namespace GloamHarbourPageLocal
{
	constexpr float CardWide = 640.f;
	constexpr float CardHigh = 206.f;
	constexpr float CardStep = 219.f;

	FString PlaceText(EGloamPlace Place) { return StaticEnum<EGloamPlace>()->GetNameStringByValue(static_cast<int64>(Place)); }
	bool IsToken(EGloamPart Part) { return GloamParts::GroupOf(Part) == GloamParts::EGroup::Boss; }

	int32 Turned(int32 At, int32 By, int32 Count) { return Count > 0 ? ((At + By) % Count + Count) % Count : 0; }
}

// ---------------------------------------------------------------- What it shows

void UGloamHarbourPage::Opened()
{
	Shown = GloamHarbourRafts::LookingAt() < EGloamPlace::Count ? GloamHarbourRafts::LookingAt() : EGloamPlace::Garden;
	HangAt = 0;
	Refresh();
}

int32 UGloamHarbourPage::FirstFocus() const
{
	return CardBase + GloamIndex(Shown);
}

void UGloamHarbourPage::Refresh()
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	const UGloamHero* Who = Hero();
	Order.Reset();
	Tokens.Reset();
	Storied.Reset();
	Whole = GloamHarbour::FCost();
	Left = GloamHarbour::FCost();
	Would = GloamHarbour::FCost();
	if (!Harbour || !Who) { return; }
	const FGloamHarbourSave& Built = Harbour->Data();
	for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index) { Shares[Index] = GloamHarbour::Progress(Built, static_cast<EGloamPlace>(Index)); }
	Whole = GloamHarbour::CostOf(Shown, Harbour->Stage(Shown) + 1);
	Left = GloamHarbour::Missing(Built, Shown);
	Would = GloamHarbour::WouldGive(Who->Data(), Built, Shown, true);
	for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
	{
		const EGloamPart Part = static_cast<EGloamPart>(Index);
		if (Whole.Parts.Contains(Part)) { Order.Add(Part); }
		if (GloamHarbourPageLocal::IsToken(Part)) { Tokens.Add(Part); }
	}
	const TArray<FGloamItem>& Pack = Who->Data().Pack;
	for (int32 Index = 0; Index < Pack.Num(); ++Index)
	{
		const FGloamItem& Item = Pack[Index];
		if (Item.IsValid() && !Item.bLocked && Item.Rarity == EGloamRarity::Storied && Item.Power != EGloamPower::None) { Storied.Add(Index); }
	}
	HangAt = Storied.Num() > 0 ? FMath::Clamp(HangAt, 0, Storied.Num() - 1) : 0;
}

int32 UGloamHarbourPage::FirstChoice() const
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	const UGloamHero* Who = Hero();
	if (!Harbour || !Who) { return 0; }
	const int32 Stage = Harbour->Stage(Shown);
	switch (Shown)
	{
	case EGloamPlace::Garden: return Stage >= 1 ? PotBase : 0;
	case EGloamPlace::Dock:   return Stage >= 2 ? DiveId : 0;
	case EGloamPlace::Kennel: return Who->Data().Companions.Num() > 0 ? FriendsId : 0;
	default:                  return Stage >= 2 ? CaseBase + Shelf * ShelfSize : static_cast<int32>(BookId);
	}
}

// ---------------------------------------------------------------- Presses

void UGloamHarbourPage::ShowCase(int32 Index)
{
	if (!Tokens.IsValidIndex(Index) || !Host) { return; }
	const int32 Next = Index / ShelfSize;
	if (Next == Shelf) { SetFocus(CaseBase + Index); return; }
	Shelf = Next;
	Host->Turned(CaseBase + Index);
	Cue(EGloamCue::UiMove);
}

void UGloamHarbourPage::Focused(int32 Id, bool bByPad)
{
	if (Id < CardBase || Id >= CardBase + GloamCount<EGloamPlace>()) { return; }
	const EGloamPlace Next = static_cast<EGloamPlace>(Id - CardBase);
	if (Next == Shown) { return; }
	Shown = Next;
	GloamHarbourRafts::LookingAt() = Next;
	Refresh();
}

void UGloamHarbourPage::Back()
{
	if (FocusNow() >= PotBase && FocusNow() < GloamHotId::PromptBase) { SetFocus(CardBase + GloamIndex(Shown)); return; }
	FGloamPage::Back();
}

void UGloamHarbourPage::Press(EGloamKey Key)
{
	if (Key == EGloamKey::Act) { Give(true); }
	else if (Key == EGloamKey::Mark) { Give(false); }
	else if (Key == EGloamKey::Prev || Key == EGloamKey::Next)
	{
		const int32 Case = FocusNow() - CaseBase;
		if (Shown == EGloamPlace::Museum && Tokens.IsValidIndex(Case))
		{
			const int32 Pages = FMath::DivideAndRoundUp(Tokens.Num(), static_cast<int32>(ShelfSize));
			const int32 Next = (Shelf + (Key == EGloamKey::Next ? 1 : Pages - 1)) % Pages;
			ShowCase(FMath::Min(Tokens.Num() - 1, Next * ShelfSize + Case % ShelfSize));
			return;
		}
		const int32 Count = GloamCount<EGloamPlace>();
		SetFocus(CardBase + GloamHarbourPageLocal::Turned(GloamIndex(Shown), Key == EGloamKey::Next ? 1 : -1, Count));
	}
}

bool UGloamHarbourPage::Steer(int32 Id, EGloamKey Direction)
{
	const int32 Case = Id - CaseBase;
	if (Tokens.IsValidIndex(Case))
	{
		// Every case has a distinct focus id, including the ones on the second shelf.
		if (Direction == EGloamKey::Up && Case >= CasesAcross) { ShowCase(Case - CasesAcross); return true; }
		if (Direction == EGloamKey::Down && Tokens.IsValidIndex(Case + CasesAcross)) { ShowCase(Case + CasesAcross); return true; }
		if (Direction == EGloamKey::Left) { SetFocus(Case % CasesAcross ? Id - 1 : CardBase + GloamIndex(Shown)); return true; }
		if (Direction == EGloamKey::Right)
		{
			if ((Case + 1) % CasesAcross && Tokens.IsValidIndex(Case + 1)) { SetFocus(Id + 1); }
			return true;
		}
	}
	const bool bLeft = Direction == EGloamKey::Left;
	const bool bRight = Direction == EGloamKey::Right;
	if (!bLeft && !bRight) { return false; }
	const int32 By = bRight ? 1 : -1;
	if (Id >= CardBase && Id < CardBase + GloamCount<EGloamPlace>())
	{
		if (bRight && FirstChoice() != 0) { SetFocus(FirstChoice()); }
		return true;                                    // never across to a choice that belongs to another place
	}
	if (Id >= PotBase && Id < PotBase + GloamHarbour::Pots) { TurnPot(Id - PotBase, By); return true; }
	if (Id == DiveId) { TurnDive(By); return true; }
	if (Id == HangId && Storied.Num() > 1) { TurnHang(By); return true; }
	if (bLeft && Id != TakeId && Id != CrownId) { SetFocus(CardBase + GloamIndex(Shown)); return true; }
	return false;
}

void UGloamHarbourPage::Accept(int32 Id, bool bByPad)
{
	UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	UGloamHero* Who = Hero();
	if (!Harbour || !Who) { return; }
	if (Id >= CardBase && Id < CardBase + GloamCount<EGloamPlace>())
	{
		Focused(Id, bByPad);
		if (const int32 Choice = FirstChoice()) { Cue(EGloamCue::UiAccept); SetFocus(Choice); }
		else { Deny(TEXT("Nothing to decide here yet. Bring what is missing.")); }
		return;
	}
	if (Id >= PotBase && Id < PotBase + GloamHarbour::Pots) { TurnPot(Id - PotBase, 1); return; }
	if (Id == DiveId) { TurnDive(1); return; }
	if (Id == ShelfId && Shown == EGloamPlace::Museum)
	{
		const int32 Pages = FMath::DivideAndRoundUp(Tokens.Num(), static_cast<int32>(ShelfSize));
		ShowCase(((Shelf + 1) % Pages) * ShelfSize);
		return;
	}
	if (Tokens.IsValidIndex(Id - CaseBase))
	{
		const EGloamPart Token = Tokens[Id - CaseBase];
		if (Harbour->Data().Tokens.Contains(Token)) { Deny(TEXT("It already lies there.")); return; }
		if (!Harbour->ShowToken(Who, Token)) { Deny(TEXT("You do not carry this one. Its boss does.")); return; }
		Cue(EGloamCue::LensSet);
		if (GloamHarbour::HasGateCrown(Harbour->Data()))
		{
			Say(TEXT("All 96 collected. Every hero can wear the Crown of the Last Light."), GloamParts::Colour(Token));
			Cue(EGloamCue::PickupStoried);
		}
		else
		{
			Say(FString::Printf(TEXT("%s on display. %d of %d tokens, health capped at +10%%"),
				*GloamParts::Name(Token).ToString(), Harbour->Data().Tokens.Num(), Tokens.Num()), GloamParts::Colour(Token));
		}
		Refresh();
		return;
	}
	if (Id == CrownId)
	{
		if (Harbour->Change(GloamHarbour::ToggleGateCrown)) { Cue(EGloamCue::LensSet); }
		return;
	}
	if (Id == HangId)
	{
		if (!Storied.IsValidIndex(HangAt)) { Deny(TEXT("Bring a Storied thing with a power, unlocked, in your satchel.")); return; }
		const FString Name = Who->Data().Pack[Storied[HangAt]].Name;
		if (!Harbour->Hang(Who, Storied[HangAt])) { Deny(TEXT("There is no room in the satchel for what hangs there now.")); return; }
		Cue(EGloamCue::PickupStoried);
		Say(FString::Printf(TEXT("%s hangs under the dome"), *Name), GloamRarityColour(EGloamRarity::Storied));
		Refresh();
		return;
	}
	if (Id == TakeId)
	{
		if (!Harbour->Data().Hangs.IsValid()) { Deny(TEXT("Nothing hangs there.")); return; }
		if (!Harbour->TakeDown(Who)) { Deny(TEXT("Your satchel is full.")); return; }
		Cue(EGloamCue::Pickup);
		Refresh();
		return;
	}
	if (UGloamUi* Screens = Ui())
	{
		if (Id == BookId) { Cue(EGloamCue::PageRustle); Screens->OpenScreen(EGloamScreen::FieldBook); }
		else if (Id == FriendsId) { Cue(EGloamCue::UiAccept); Screens->OpenScreen(EGloamScreen::Companion); }
	}
}

void UGloamHarbourPage::Give(bool bFilings)
{
	UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	UGloamHero* Who = Hero();
	if (!Harbour || !Who) { return; }
	const int32 Before = Harbour->Stage(Shown);
	if (Before >= GloamHarbour::TopStage) { Deny(TEXT("Everything stands here already.")); return; }
	if (!Harbour->IsUsable()) { Deny(TEXT("The harbor's file cannot be written. Nothing was taken.")); return; }
	const GloamHarbour::FCost Now = GloamHarbour::WouldGive(Who->Data(), Harbour->Data(), Shown, bFilings);
	if (Now.IsNothing()) { Deny(bFilings ? TEXT("You carry nothing that is still missing here.") : TEXT("You carry no parts that are still missing here.")); return; }
	if (!Harbour->Give(Who, Shown, bFilings)) { Deny(TEXT("That could not be written down. Nothing was taken.")); return; }
	const int32 After = Harbour->Stage(Shown);
	if (After > Before)
	{
		Cue(EGloamCue::BountyDone);
		Say(FString::Printf(TEXT("%s: %s. Go and look"), *GloamHarbour::Name(Shown).ToString(), *GloamHarbour::StageName(Shown, After).ToString()), GloamStyle::Amber);
	}
	else { Cue(EGloamCue::Filings); }
	Refresh();
}

void UGloamHarbourPage::TurnPot(int32 Pot, int32 By)
{
	UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	if (!Harbour || Pot >= GloamHarbour::BrewsAStretch(Harbour->Data()) || !Harbour->Data().Brews.IsValidIndex(Pot)) { Deny(); return; }
	EGloamBrew Next = Harbour->Data().Brews[Pot];
	for (int32 Try = 0; Try < GloamCount<EGloamBrew>(); ++Try)
	{
		Next = static_cast<EGloamBrew>(GloamHarbourPageLocal::Turned(static_cast<int32>(Next), By, GloamCount<EGloamBrew>()));
		if (GloamHarbour::MayBrew(Harbour->Data(), Next)) { break; }
	}
	Harbour->Change([Pot, Next](FGloamHarbourSave& Data)
	{
		if (!Data.Brews.IsValidIndex(Pot) || Data.Brews[Pot] == Next) { return false; }
		Data.Brews[Pot] = Next;
		return true;
	});
	Cue(EGloamCue::UiAccept);
}

void UGloamHarbourPage::TurnDive(int32 By)
{
	UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	const UGloamHero* Who = Hero();
	if (!Harbour || !Who) { return; }
	TArray<EGloamPart> Choices = GloamHarbour::DiveChoices(Who->Data());
	Choices.Insert(EGloamPart::None, 0);                // whatever Tobit likes
	const int32 At = FMath::Max(0, Choices.IndexOfByKey(Harbour->Data().DiveFor));
	const EGloamPart Next = Choices[GloamHarbourPageLocal::Turned(At, By, Choices.Num())];
	Harbour->Change([Next](FGloamHarbourSave& Data)
	{
		if (Data.DiveFor == Next) { return false; }
		Data.DiveFor = Next;
		return true;
	});
	Cue(EGloamCue::UiAccept);
}

void UGloamHarbourPage::TurnHang(int32 By)
{
	HangAt = GloamHarbourPageLocal::Turned(HangAt, By, Storied.Num());
	Cue(EGloamCue::UiAccept);
}

// ---------------------------------------------------------------- Drawing

void UGloamHarbourPage::DrawPart(FGloamGui& G, EGloamPart Part, const FSlateRect& R, float A)
{
	using namespace GloamStyle;
	const FName Sign = GloamParts::Icon(Part);
	const FLinearColor Colour = GloamParts::Colour(Part);
	if (G.HasPicture(Sign)) { G.Picture(Sign, FString(), R, Colour, A); return; }
	const FVector2f Mid = MidOf(R);
	const float Half = (R.Right - R.Left) * 0.38f;
	const FVector2f Stone[] = { FVector2f(Mid.X, Mid.Y - Half), FVector2f(Mid.X + Half, Mid.Y), FVector2f(Mid.X, Mid.Y + Half), FVector2f(Mid.X - Half, Mid.Y) };
	G.Poly(Stone, WithAlpha(Colour, A));
	const FVector2f Facet[] = { FVector2f(Mid.X, Mid.Y - Half), FVector2f(Mid.X + Half * 0.4f, Mid.Y), FVector2f(Mid.X, Mid.Y + Half), FVector2f(Mid.X - Half * 0.4f, Mid.Y) };
	G.Poly(Facet, FLinearColor(1.f, 1.f, 1.f, 0.16f * A));
}

// A place as a picture. What is not built yet is the next stage in the dark. Without the art it is drawn in a few lines.
void UGloamHarbourPage::DrawView(FGloamGui& G, EGloamPlace Place, int32 Stage, const FSlateRect& R, float A)
{
	using namespace GloamStyle;
	const FName Sign(*FString::Printf(TEXT("T_Icon_Place_%s%d"), *GloamHarbourPageLocal::PlaceText(Place), FMath::Max(1, Stage)));
	const float Seen = Stage > 0 ? A : A * 0.22f;
	if (G.HasPicture(Sign)) { G.Picture(Sign, FString(), R, FLinearColor::White, Seen); return; }

	const float W = R.Right - R.Left;
	const float H = R.Bottom - R.Top;
	const auto At = [&R, W, H](float X, float Y) { return FVector2f(R.Left + W * X, R.Top + H * Y); };
	const FLinearColor Wood = WithAlpha(FLinearColor(0.24f, 0.15f, 0.08f), Seen);
	const FLinearColor Edge = WithAlpha(Brass, Seen);
	const FLinearColor Light = WithAlpha(Amber, Seen);
	for (int32 Wave = 0; Wave < 3; ++Wave)
	{
		const float Y = 0.84f + 0.06f * Wave;
		const float Shift = 0.03f * FMath::Sin(static_cast<float>(FMath::Fmod(G.Time, 1000.0)) * 1.2f + Wave);
		G.Line(At(0.06f + 0.08f * Wave + Shift, Y), At(0.94f - 0.06f * Wave + Shift, Y), FLinearColor(0.10f, 0.42f, 0.50f, 0.55f * A), 2.f);
	}
	const FVector2f Raft[] = { At(0.12f, 0.72f), At(0.88f, 0.72f), At(0.82f, 0.82f), At(0.18f, 0.82f) };
	G.Poly(Raft, Wood);
	G.Line(At(0.12f, 0.72f), At(0.88f, 0.72f), Edge, 2.f);
	const int32 Parts = FMath::Max(1, Stage);
	switch (Place)
	{
	case EGloamPlace::Garden:
		for (int32 Pot = 0; Pot < 3; ++Pot)
		{
			const float X = 0.24f + 0.13f * Pot;
			const FVector2f Clay[] = { At(X - 0.045f, 0.60f), At(X + 0.045f, 0.60f), At(X + 0.03f, 0.72f), At(X - 0.03f, 0.72f) };
			G.Poly(Clay, WithAlpha(FLinearColor(0.42f, 0.17f, 0.08f), Seen));
			G.Disc(At(X, 0.55f), W * 0.045f, WithAlpha(FLinearColor(0.08f, 0.34f, 0.16f), Seen));
		}
		if (Parts >= 2) { G.Path({ At(0.15f, 0.70f), At(0.15f, 0.42f), At(0.37f, 0.28f), At(0.59f, 0.42f), At(0.59f, 0.70f) }, WithAlpha(FLinearColor(0.5f, 0.85f, 0.9f), Seen), 3.f); }
		if (Parts >= 3)
		{
			G.Line(At(0.74f, 0.72f), At(0.74f, 0.42f), Wood, 7.f);
			G.Disc(At(0.74f, 0.34f), W * 0.12f, WithAlpha(FLinearColor(0.10f, 0.40f, 0.22f), Seen));
			G.Disc(At(0.80f, 0.44f), W * 0.03f, Light);
		}
		break;
	case EGloamPlace::Kennel:
	{
		const FVector2f House[] = { At(0.18f, 0.72f), At(0.18f, 0.52f), At(0.30f, 0.40f), At(0.42f, 0.52f), At(0.42f, 0.72f) };
		G.Poly(House, Wood);
		G.Disc(At(0.30f, 0.62f), W * 0.05f, WithAlpha(Night, Seen));
		if (Parts >= 2) { for (int32 Post = 0; Post < 5; ++Post) { G.Line(At(0.48f + 0.08f * Post, 0.56f), At(0.48f + 0.08f * Post, 0.72f), Edge, 3.f); } G.Line(At(0.48f, 0.62f), At(0.80f, 0.62f), Edge, 3.f); }
		if (Parts >= 3)
		{
			G.Line(At(0.66f, 0.72f), At(0.66f, 0.24f), Wood, 6.f);
			G.Path({ At(0.56f, 0.18f), At(0.62f, 0.12f), At(0.66f, 0.18f), At(0.70f, 0.12f), At(0.76f, 0.18f) }, WithAlpha(Ink, Seen), 3.f);
		}
		break;
	}
	case EGloamPlace::Dock:
	{
		const FVector2f Boat[] = { At(0.18f, 0.58f), At(0.48f, 0.58f), At(0.42f, 0.70f), At(0.24f, 0.70f) };
		G.Poly(Boat, WithAlpha(FLinearColor(0.16f, 0.22f, 0.26f), Seen));
		if (Parts >= 2) { G.Path({ At(0.56f, 0.72f), At(0.56f, 0.32f), At(0.36f, 0.36f), At(0.36f, 0.50f) }, Edge, 4.f); }
		if (Parts >= 3)
		{
			G.Line(At(0.76f, 0.72f), At(0.76f, 0.20f), Wood, 6.f);
			G.Disc(At(0.76f, 0.17f), W * 0.045f, Light);
			G.Sector(At(0.76f, 0.17f), W * 0.34f, 240.f, 34.f, WithAlpha(Amber, 0.14f * Seen));
		}
		break;
	}
	default:
		G.Rect(FSlateRect(At(0.24f, 0.44f).X, At(0.f, 0.44f).Y, At(0.76f, 0.f).X, At(0.f, 0.72f).Y), Wood);
		G.Rect(FSlateRect(At(0.45f, 0.f).X, At(0.f, 0.54f).Y, At(0.55f, 0.f).X, At(0.f, 0.72f).Y), Light);
		if (Parts >= 2) { for (int32 Case = 0; Case < 2; ++Case) { G.Rect(FSlateRect(At(0.29f + 0.31f * Case, 0.f).X, At(0.f, 0.50f).Y, At(0.40f + 0.31f * Case, 0.f).X, At(0.f, 0.60f).Y), WithAlpha(FLinearColor(0.4f, 0.8f, 0.85f), Seen)); } }
		if (Parts >= 3) { G.Sector(At(0.5f, 0.44f), W * 0.20f, 270.f, 180.f, WithAlpha(FLinearColor(0.25f, 0.60f, 0.62f), Seen)); }
		else { const FVector2f Roof[] = { At(0.20f, 0.44f), At(0.5f, 0.28f), At(0.80f, 0.44f) }; G.Poly(Roof, Edge); }
		break;
	}
}

void UGloamHarbourPage::DrawCard(FGloamGui& G, int32 Index) const
{
	using namespace GloamStyle;
	using namespace GloamHarbourPageLocal;
	const UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	if (!Harbour) { return; }
	const EGloamPlace Place = static_cast<EGloamPlace>(Index);
	const int32 Stage = Harbour->Stage(Place);
	const FSlateRect R = Box(48.f, 120.f + Index * CardStep, CardWide, CardHigh);
	const int32 Id = CardBase + Index;
	G.Hot(Id, R);
	const bool bLit = G.Is(Id);
	const bool bThis = Place == Shown;
	G.Plate(R, bLit ? Lit : bThis ? Raised : GloamStyle::Plate, bThis ? Brass : BrassDim, 16.f, CutTL | CutBR);
	DrawView(G, Place, Stage, Box(R.Left + 14.f, R.Top + 14.f, 178.f, 178.f), 1.f);
	const float X = R.Left + 212.f;
	G.Fit(FSlateRect(X, R.Top + 14.f, R.Right - 20.f, R.Top + 56.f), GloamHarbour::Name(Place).ToString(), 27.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(X, R.Top + 56.f, R.Right - 20.f, R.Top + 90.f), GloamHarbour::StageName(Place, Stage).ToString(), 19.f, Stage > 0 ? Ink : InkDim);
	for (int32 Rung = 0; Rung < GloamHarbour::TopStage; ++Rung)
	{
		const FVector2f Mid(X + 12.f + Rung * 34.f, R.Top + 112.f);
		if (Rung < Stage) { G.Disc(Mid, 9.f, Amber); }
		G.Arc(Mid, 11.f, 0.f, 360.f, Rung < Stage ? Brass : BrassDim, 2.f);
	}
	const FSlateRect Bar(X, R.Top + 146.f, R.Right - 24.f, R.Top + 158.f);
	G.Rect(Bar, Night);
	const float Share = Stage >= GloamHarbour::TopStage ? 1.f : Shares[Index];
	G.Rect(FSlateRect(Bar.Left, Bar.Top, Bar.Left + (Bar.Right - Bar.Left) * Share, Bar.Bottom), Stage >= GloamHarbour::TopStage ? Teal : Amber);
	G.Fit(FSlateRect(X, R.Top + 162.f, R.Right - 24.f, R.Top + 192.f), Stage >= GloamHarbour::TopStage ? FString(TEXT("everything stands"))
		: FString::Printf(TEXT("%s on the way to %s"), *Percent(FMath::FloorToFloat(Share * 100.f) / 100.f), *GloamHarbour::StageName(Place, Stage + 1).ToString().ToLower()), 16.f, InkDim);
	if (bLit) { G.FocusFrame(R, 16.f); }
}

void UGloamHarbourPage::DrawMissing(FGloamGui& G, float X, float Y, float Room) const
{
	using namespace GloamStyle;
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	const float Wide = (Room - 24.f) * 0.5f;
	int32 Cell = 0;
	const auto Row = [&](const FString& Label, int32 Had, int32 Need, int32 Carried, int32 Gives, EGloamPart Part)
	{
		const float Left0 = X + (Cell % 2) * (Wide + 24.f);
		const float Top = Y + (Cell / 2) * 48.f;
		++Cell;
		const bool bDone = Had >= Need;
		if (Part != EGloamPart::None) { DrawPart(G, Part, Box(Left0, Top + 4.f, 38.f, 38.f), bDone ? 0.5f : 1.f); }
		else { G.Disc(FVector2f(Left0 + 19.f, Top + 23.f), 11.f, WithAlpha(Brass, bDone ? 0.5f : 1.f)); }
		G.Fit(FSlateRect(Left0 + 48.f, Top, Left0 + Wide - 156.f, Top + 46.f), Label, 19.f, bDone ? InkDim : Ink);
		const float Edge = Left0 + Wide;
		if (bDone) { G.Fit(FSlateRect(Edge - 146.f, Top, Edge, Top + 46.f), TEXT("given"), 18.f, Teal, EGloamAlign::Right, EGloamFace::Bold); return; }
		G.Fit(FSlateRect(Edge - 146.f, Top - 2.f, Edge, Top + 27.f), Short(Need - Had) + (Had > 0 ? TEXT(" more") : TEXT(" needed")), 18.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
		G.Fit(FSlateRect(Edge - 146.f, Top + 23.f, Edge, Top + 46.f), TEXT("you have ") + Short(Carried), 14.f, Gives > 0 ? Amber : InkDim, EGloamAlign::Right);
	};
	for (const EGloamPart Part : Order)
	{
		const int32 Need = Whole.Parts.FindRef(Part);
		Row(GloamParts::Name(Part).ToString(), Need - Left.Parts.FindRef(Part), Need, GloamParts::Have(Who->Data(), Part), Would.Parts.FindRef(Part), Part);
	}
	Row(TEXT("Filings"), Whole.Filings - Left.Filings, Whole.Filings, Who->Data().Filings, Would.Filings, EGloamPart::None);
	if (Whole.Tokens > 0)
	{
		// The token drawn is the first that a press would give, else any.
		EGloamPart Sign = Tokens.Num() > 0 ? Tokens[0] : EGloamPart::None;
		for (const EGloamPart Token : Tokens) { if (Would.Parts.Contains(Token)) { Sign = Token; break; } }
		Row(Whole.Tokens == 1 ? TEXT("Token of a boss") : TEXT("Tokens of different bosses"), Whole.Tokens - Left.Tokens, Whole.Tokens, GloamParts::Kinds(Who->Data(), GloamParts::EGroup::Boss), Would.Tokens, Sign);
	}
}

void UGloamHarbourPage::DrawRow(FGloamGui& G, int32 Id, const FSlateRect& R, const FString& Label, const FString& Value, const FString& Under, const FLinearColor& Dot) const
{
	using namespace GloamStyle;
	G.Hot(Id, R);
	const bool bLit = G.Is(Id);
	G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 12.f, CutTL | CutBR);
	G.Disc(FVector2f(R.Left + 32.f, (R.Top + R.Bottom) * 0.5f), 12.f, Dot);
	G.Fit(FSlateRect(R.Left + 60.f, R.Top + 4.f, R.Left + 270.f, R.Bottom - 4.f), Label, 19.f, InkDim);
	const float Middle = Under.IsEmpty() ? R.Bottom - 4.f : R.Top + 40.f;
	G.Fit(FSlateRect(R.Left + 280.f, R.Top + 6.f, R.Right - 60.f, Middle), Value, 21.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
	if (!Under.IsEmpty()) { G.Fit(FSlateRect(R.Left + 280.f, R.Top + 40.f, R.Right - 60.f, R.Bottom - 6.f), Under, 16.f, InkDim); }
	if (bLit)
	{
		const FVector2f Mid(R.Right - 30.f, (R.Top + R.Bottom) * 0.5f);
		const FVector2f Point[] = { FVector2f(Mid.X - 6.f, Mid.Y - 9.f), FVector2f(Mid.X + 7.f, Mid.Y), FVector2f(Mid.X - 6.f, Mid.Y + 9.f) };
		G.Poly(Point, Amber);
		G.FocusFrame(R, 14.f);
	}
}

void UGloamHarbourPage::DrawChoices(FGloamGui& G, const UGloamHero& Who, float X, float Y, float Room) const
{
	using namespace GloamStyle;
	const UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	if (!Harbour) { return; }
	const FGloamHarbourSave& Built = Harbour->Data();
	const int32 Stage = Harbour->Stage(Shown);
	switch (Shown)
	{
	case EGloamPlace::Garden:
	{
		const int32 All = GloamHarbour::BrewsAStretch(Built);
		for (int32 Pot = 0; Pot < All; ++Pot)
		{
			const EGloamBrew Brew = Built.Brews.IsValidIndex(Pot) ? Built.Brews[Pot] : EGloamBrew::Red;
			DrawRow(G, PotBase + Pot, Box(X, Y + Pot * 86.f, Room, 76.f), All == 1 ? TEXT("In the pot") : Pot == 0 ? TEXT("Drunk first") : TEXT("Drunk second"),
				GloamHarbour::BrewName(Brew).ToString(), GloamHarbour::BrewBlurb(Brew).ToString(), GloamHarbour::BrewColour(Brew));
		}
		if (All > 0) { G.Fit(Box(X, Y + All * 86.f, Room, 30.f), FString::Printf(TEXT("%d left on this stretch. The tonic button drinks them before the tonics."), GloamHarbour::BrewsLeft(Who.Data(), Built)), 17.f, InkDim); }
		break;
	}
	case EGloamPlace::Dock:
		if (Stage >= 2)
		{
			const FGloamHarbourGuest* Guest = Built.Guests.Find(Who.Data().Id);
			const int32 More = FMath::Max(0, GloamHarbour::KillsForDive - (Who.Data().Kills - (Guest ? Guest->KillsAtDive : 0)));
			const bool bFree = Built.DiveFor == EGloamPart::None;
			DrawRow(G, DiveId, Box(X, Y, Room, 76.f), TEXT("Tobit dives for"), bFree ? FString(TEXT("Whatever he likes")) : GloamParts::Name(Built.DiveFor).ToString(),
				More > 0 ? FString::Printf(TEXT("Back with something when %d more foes have fallen"), More) : FString(TEXT("Back with something when you come home next")),
				bFree ? Brass : GloamParts::Colour(Built.DiveFor));
		}
		break;
	case EGloamPlace::Kennel:
		if (Who.Data().Companions.Num() > 0) { G.Button(FriendsId, Box(X, Y, Room, 76.f), TEXT("Friends"), true, TEXT("who comes along, and what they like")); }
		break;
	default:
	{
		float Top = Y;
		if (Stage >= 2)
		{
			const float Wide = Room / static_cast<float>(CasesAcross);
			// Stage two shows the upgrade costs above the collection. The completed
			// building has room for full captions as well as the hanging item.
			const float Pitch = Stage >= 3 ? 68.f : 46.f;
			const float Icon = Stage >= 3 ? 39.f : 37.f;
			const auto State = [&](EGloamPart Token)
			{
				return Built.Tokens.Contains(Token) ? TEXT("shown") : GloamParts::Have(Who.Data(), Token) > 0 ? TEXT("show it") : TEXT("missing");
			};
			const FString Heading = FString::Printf(TEXT("Museum collection    %d of %d tokens on display"), Built.Tokens.Num(), Tokens.Num());
			const int32 First = Shelf * ShelfSize;
			const int32 End = FMath::Min(First + ShelfSize, Tokens.Num());
			const int32 Pages = FMath::DivideAndRoundUp(Tokens.Num(), static_cast<int32>(ShelfSize));
			const FSlateRect Pager = Box(X + Room - 196.f, Top, 190.f, 27.f);
			G.Hot(ShelfId, Pager, 0.f, true);
			G.Plate(Pager, G.Hovered == ShelfId ? Lit : Raised, BrassDim, 5.f);
			G.Fit(Pager, FString::Printf(TEXT("Shelf %d of %d   >"), Shelf + 1, Pages), 17.f, Ink, EGloamAlign::Centre);
			G.Fit(Box(X, Top, Room - 210.f, 28.f), Heading, 19.f, Amber);
			Top += 31.f;
			for (int32 Index = First; Index < End; ++Index)
			{
				const EGloamPart Token = Tokens[Index];
				const FSlateRect R = Box(X + (Index % CasesAcross) * Wide, Top + ((Index - First) / CasesAcross) * Pitch, Wide - 7.f, Pitch - 5.f);
				G.Hot(CaseBase + Index, R);
				const bool bLit = G.Is(CaseBase + Index);
				const bool bLies = Built.Tokens.Contains(Token);
				const bool bHave = GloamParts::Have(Who.Data(), Token) > 0;
				G.Plate(R, bLit ? Lit : bLies ? Raised : Night, bLies ? Brass : bHave ? Amber : BrassDim, 10.f, CutTL | CutBR);
				DrawPart(G, Token, Box(MidOf(R).X - Icon * 0.5f, R.Top + 2.f, Icon, Icon), bLies ? 1.f : bHave ? 0.8f : 0.20f);
				if (Stage >= 3)
				{
					G.Fit(FSlateRect(R.Left + 3.f, R.Bottom - 22.f, R.Right - 3.f, R.Bottom - 2.f), State(Token), 15.f, bLies ? Teal : bHave ? Amber : InkDim, EGloamAlign::Centre);
				}
				else if (bLies || bHave) { G.Disc(FVector2f(R.Right - 10.f, R.Top + 11.f), 3.5f, bLies ? Teal : Amber); }
				if (bLit) { G.FocusFrame(R, 9.f); }
			}
			Top += Pitch * FMath::DivideAndRoundUp(End - First, static_cast<int32>(CasesAcross));
		}
		if (Stage >= 3)
		{
			const bool bHangs = Built.Hangs.IsValid();
			const FGloamItem& Pick = Storied.IsValidIndex(HangAt) ? GloamHeroParts::PackItem(Who, Storied[HangAt]) : GloamHeroParts::Nothing();
			const float Half = (Room - 14.f) * 0.5f;
			G.Button(HangId, Box(X, Top, Half, 76.f), Pick.IsValid() ? FString::Printf(TEXT("Hang %s"), *Pick.Name) : FString(TEXT("Hang a Storied thing")), Pick.IsValid(),
				Pick.IsValid() ? GloamRules::PowerName(Pick.Power).ToString() + (Storied.Num() > 1 ? TEXT(", left and right for others") : TEXT("")) : FString(TEXT("none in the satchel")));
			G.Button(TakeId, Box(X + Half + 14.f, Top, Half, 76.f), bHangs ? FString::Printf(TEXT("Take down %s"), *Built.Hangs.Name) : FString(TEXT("Nothing hangs there")), bHangs,
				!bHangs ? FString() : Who.Data().Level >= GloamHarbour::HangLevel ? GloamRules::PowerName(Built.Hangs.Power).ToString() + TEXT(", at half strength")
				: FString::Printf(TEXT("works from level %d on"), GloamHarbour::HangLevel));
			Top += 86.f;
		}
		const bool bCrown = GloamHarbour::HasGateCrown(Built);
		const float BookRoom = bCrown ? (Room - 14.f) * 0.5f : Room;
		G.Button(BookId, Box(X, Top, BookRoom, 70.f), TEXT("The field book"), true, TEXT("pages about foes, regions, places and animals"));
		if (bCrown)
		{
			G.Button(CrownId, Box(X + BookRoom + 14.f, Top, BookRoom, 70.f),
				Built.bHideGateCrown ? TEXT("Wear the Crown of the Last Light") : TEXT("Hide the Crown of the Last Light"),
				true, TEXT("changes the appearance of every hero"));
		}
		break;
	}
	}
}

void UGloamHarbourPage::DrawPlace(FGloamGui& G) const
{
	using namespace GloamStyle;
	const UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	const UGloamHero* Who = Hero();
	if (!Harbour || !Who) { return; }
	const FSlateRect R(724.f, 120.f, 1872.f, 990.f);
	G.Plate(R, GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
	const float X = R.Left + 34.f;
	const float Room = R.Right - R.Left - 68.f;
	const int32 Stage = Harbour->Stage(Shown);

	// Browsing a shelf replaces the three construction notes with a close
	// look at the selected object. Moving back to the building restores them.
	// Keep the bill, focus rectangles and shelf grid in the same positions.
	const int32 Selected = G.Focus - CaseBase;
	if (Shown == EGloamPlace::Museum && Stage >= 2 && Tokens.IsValidIndex(Selected))
	{
		const EGloamPart Token = Tokens[Selected];
		const bool bOnShow = Harbour->Data().Tokens.Contains(Token);
		const int32 Held = GloamParts::Have(Who->Data(), Token);
		const float Y = R.Top + 24.f;
		const FSlateRect Case = Box(X, Y, 226.f, 226.f);
		G.Plate(Case, Night, bOnShow ? Teal : Held > 0 ? Brass : BrassDim, 17.f, CutTL | CutBR);
		DrawPart(G, Token, Box(X + 8.f, Y + 8.f, 210.f, 210.f), bOnShow || Held > 0 ? 1.f : 0.55f);
		const float TextX = X + 260.f;
		const float Line = Room - 260.f;
		G.Fit(Box(TextX, Y + 3.f, Line, 29.f), FString::Printf(TEXT("CASE %02d OF %02d"), Selected + 1, Tokens.Num()), 18.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(Box(TextX, Y + 39.f, Line, 52.f), GloamParts::Name(Token).ToString(), 35.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(Box(TextX, Y + 95.f, Line, 36.f), GloamParts::Where(Token).ToString(), 22.f, Ink);
		const FString State = bOnShow ? FString(TEXT("On display")) : Held > 0 ? FString::Printf(TEXT("Ready to display   /   %d in the satchel"), Held) : FString(TEXT("Still to find"));
		G.Fit(Box(TextX, Y + 141.f, Line, 32.f), State, 20.f, bOnShow ? Teal : Held > 0 ? Amber : InkDim, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(Box(TextX, Y + 184.f, Line, 34.f), GloamHarbour::Gives(Shown, 2).ToString(), 17.f, InkDim);
	}
	else
	{
		// The three stages: what stands is bright, the next one is amber, the last ones wait.
		for (int32 Rung = 1; Rung <= GloamHarbour::TopStage; ++Rung)
		{
			const float Y = R.Top + 20.f + (Rung - 1) * 82.f;
			const bool bStands = Rung <= Stage;
			const bool bNext = Rung == Stage + 1;
			if (bNext) { G.Plate(FSlateRect(X - 14.f, Y - 4.f, X + Room + 14.f, Y + 76.f), Raised, BrassDim, 10.f, CutTL | CutBR); }
			G.Arc(FVector2f(X + 18.f, Y + 36.f), 15.f, 0.f, 360.f, bStands ? Brass : BrassDim, 2.f);
			if (bStands) { G.Disc(FVector2f(X + 18.f, Y + 36.f), 12.f, Amber); }
			G.Fit(FSlateRect(X + 50.f, Y, X + Room, Y + 34.f), GloamHarbour::StageName(Shown, Rung).ToString(), 22.f, bNext ? Amber : bStands ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
			G.ParaIn(FSlateRect(X + 50.f, Y + 34.f, X + Room, Y + 74.f), GloamHarbour::Gives(Shown, Rung).ToString(), 18.f, bStands || bNext ? FMath::Lerp(InkDim, Ink, 0.7f) : InkDim);
		}
	}

	const float Middle = R.Top + 280.f;
	G.Rule(X, Middle, Room);
	if (Stage >= GloamHarbour::TopStage) { G.Fit(Box(X, Middle + 16.f, Room, 44.f), TEXT("Everything stands here. Nothing more is needed."), 21.f, Teal); }
	else
	{
		G.Fit(Box(X, Middle + 12.f, Room, 36.f), FString::Printf(TEXT("For %s"), *GloamHarbour::StageName(Shown, Stage + 1).ToString().ToLower()), 21.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
		DrawMissing(G, X, Middle + 54.f, Room);
	}
	const float Low = Middle + (Stage >= GloamHarbour::TopStage ? 84.f : 54.f + 48.f * 4.f + 20.f);
	G.Rule(X, Low, Room);
	DrawChoices(G, *Who, X, Low + 20.f, Room);
}

void UGloamHarbourPage::Draw(FGloamGui& G)
{
	using namespace GloamStyle;
	GloamHeroParts::Dark(G);
	const UGloamHero* Who = Hero();
	G.Heading(48.f, 38.f, TEXT("The Harbor"));
	if (!Who || !UGloamHarbour::Get(Host)) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
	GloamHeroParts::Purse(G, 1872.f, 62.f, Who->Data().Filings);
	for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index) { DrawCard(G, Index); }
	DrawPlace(G);

	const bool bCard = G.Focus < PotBase;
	const bool bTurns = (G.Focus >= PotBase && G.Focus < PotBase + GloamHarbour::Pots) || G.Focus == DiveId;
	TArray<FGloamPrompt> Row;
	if (bTurns) { Row.Add({ EGloamKey::Accept, TEXT("Another one"), 0.f, false }); }
	else if (!bCard || FirstChoice() != 0) { Row.Add({ EGloamKey::Accept, bCard ? TEXT("Choose") : TEXT("Do it"), 0.f, false }); }
	if (!Would.IsNothing())
	{
		Row.Add({ EGloamKey::Act, TEXT("Hold: give what is missing"), HoldFor(EGloamKey::Act) });
		if (Would.Filings > 0 && Would.Parts.Num() > 0) { Row.Add({ EGloamKey::Mark, TEXT("Hold: only the parts"), HoldFor(EGloamKey::Mark) }); }
	}
	const bool bShelf = Shown == EGloamPlace::Museum && Tokens.IsValidIndex(G.Focus - CaseBase);
	Row.Add({ EGloamKey::Prev, bShelf ? TEXT("Previous shelf") : TEXT("Place above") });
	Row.Add({ EGloamKey::Next, bShelf ? TEXT("Next shelf") : TEXT("Place below") });
	Row.Add({ EGloamKey::Back, bCard ? TEXT("Back") : TEXT("To the places") });
	G.Prompts(Row);
}

TSharedPtr<FGloamPage> MakeGloamHarbourPage() { return MakeShared<UGloamHarbourPage>(); }
