#include "Ui/GloamCallingPage.h"

#include "GloamController.h"
#include "InputCoreTypes.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamCalling.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamMenus.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamWords.h"
#include "Misc/AutomationTest.h"

namespace GloamCallingPageLocal
{
	using namespace GloamStyle;

	FString ButtonName(int32 Place, bool bPad)
	{
		return AGloamController::ButtonLabel(static_cast<EGloamInput>(GloamIndex(EGloamInput::Spell1) + Place), bPad).ToString();
	}

	// "40% more", "a quarter less" would need many words: plain numbers do.
	FString Change(float Factor, const TCHAR* More, const TCHAR* Less, const TCHAR* Same)
	{
		const int32 Points = FMath::RoundToInt((Factor - 1.f) * 100.f);
		return Points == 0 ? FString(Same) : FString::Printf(TEXT("%d%% %s"), FMath::Abs(Points), Points > 0 ? More : Less);
	}

	const FLinearColor& ToneOf(EGloamHeroClass Which) { return GloamRules::Class(Which).GaugeColour; }
}

void UGloamCallingPage::Opened()
{
	const UGloamHero* Who = Hero();
	BuildRoster(Who ? Who->HeroClass() : EGloamHeroClass::Wizard, Who);
}

void UGloamCallingPage::BuildRoster(EGloamHeroClass Own, const UGloamHero* Who)
{
	Classes.Reset();
	Hands.Reset();
	Shown = 0;
	Looked = 0;
	for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
	{
		const EGloamHeroClass Each = static_cast<EGloamHeroClass>(i);
		if (Each == Own) { continue; }
		FHand Hand;
		if (Who && Who->Data().Calling == Each)
		{
			Shown = Classes.Num();
			for (int32 k = 0; k < Three; ++k) { Hand.On[k] = Who->SecondOn(k); }
		}
		Classes.Add(Each);
		Hands.Add(Hand);
	}
}

EGloamSpell UGloamCallingPage::SkillAt(int32 Index) const
{
	const TConstArrayView<EGloamSpell> All = GloamCalling::Lends(Which());
	return All.IsValidIndex(Index) ? All[Index] : EGloamSpell::None;
}

int32 UGloamCallingPage::PlaceOf(EGloamSpell Spell) const
{
	for (int32 i = 0; i < Three; ++i) { if (Hands.IsValidIndex(Shown) && Spell != EGloamSpell::None && Hands[Shown].On[i] == Spell) { return i; } }
	return INDEX_NONE;
}

TArray<EGloamSpell> UGloamCallingPage::Picked() const
{
	TArray<EGloamSpell> List;
	for (int32 i = 0; i < Three; ++i) { if (Hands.IsValidIndex(Shown) && Hands[Shown].On[i] != EGloamSpell::None) { List.Add(Hands[Shown].On[i]); } }
	return List;
}

void UGloamCallingPage::Focused(int32 Id, bool bByPad)
{
	if (!bByPad) { return; }                                   // the mouse passes over things on its way
	if (Id >= ClassBase && Id < ClassBase + Classes.Num() && Shown != Id - ClassBase) { Shown = Id - ClassBase; Looked = 0; }
	if (Id >= SkillBase && Id < SkillBase + GloamCalling::Lends(Which()).Num()) { Looked = Id - SkillBase; }
}

void UGloamCallingPage::Accept(int32 Id, bool bByPad)
{
	if (Id >= ClassBase && Id < ClassBase + Classes.Num())
	{
		if (Shown != Id - ClassBase) { Shown = Id - ClassBase; Looked = 0; }
		Cue(EGloamCue::UiAccept);
		if (bByPad) { SetFocus(SkillBase + Looked); }
	}
	else if (SkillAt(Id - SkillBase) != EGloamSpell::None)
	{
		Looked = Id - SkillBase;
		Toggle(SkillAt(Looked));
	}
	else if (Id >= PlaceBase && Id < PlaceBase + Three && Hands.IsValidIndex(Shown))
	{
		EGloamSpell& On = Hands[Shown].On[Id - PlaceBase];
		if (On == EGloamSpell::None) { Deny(TEXT("Choose a skill for it from the list.")); return; }
		On = EGloamSpell::None;
		Cue(EGloamCue::UiAccept);
	}
	else if (Id == ConfirmId) { AskIt(); }
}

bool UGloamCallingPage::Steer(int32 Id, EGloamKey Direction)
{
	const int32 Skills = GloamCalling::Lends(Which()).Num();
	if (Id >= ClassBase && Id < ClassBase + Classes.Num())
	{
		if (Direction == EGloamKey::Up || Direction == EGloamKey::Down)
		{
			const int32 Delta = Direction == EGloamKey::Up ? -1 : 1;
			const int32 Next = (Id - ClassBase + Delta + Classes.Num()) % Classes.Num();
			if (Next / GloamMenus::PerPage != Shown / GloamMenus::PerPage) { ShowClass(Next, false); }
			else { SetFocus(ClassBase + Next); }
		}
		else if (Direction == EGloamKey::Right) { SetFocus(SkillBase + Looked); }
		return true;
	}
	if (Id >= SkillBase && Id < SkillBase + Skills)
	{
		if (Direction == EGloamKey::Up) { SetFocus(FMath::Max(static_cast<int32>(SkillBase), Id - 1)); }
		else if (Direction == EGloamKey::Down) { SetFocus(FMath::Min(SkillBase + Skills - 1, Id + 1)); }
		else if (Direction == EGloamKey::Left) { SetFocus(ClassBase + Shown); }
		else if (Direction == EGloamKey::Right) { SetFocus(ConfirmId); }
		return true;
	}
	if (Id >= PlaceBase && Id < PlaceBase + Three)
	{
		if (Direction == EGloamKey::Left) { SetFocus(Id == PlaceBase ? SkillBase + Looked : Id - 1); }
		else if (Direction == EGloamKey::Right) { SetFocus(FMath::Min(PlaceBase + Three - 1, Id + 1)); }
		else if (Direction == EGloamKey::Down) { SetFocus(ConfirmId); }
		return true;
	}
	if (Id == ConfirmId)
	{
		if (Direction == EGloamKey::Left) { SetFocus(SkillBase + Looked); }
		else if (Direction == EGloamKey::Up) { SetFocus(PlaceBase); }
		return true;
	}
	return false;
}

void UGloamCallingPage::ShowClass(int32 Next, bool bKeepSkill)
{
	if (!Classes.IsValidIndex(Next)) { return; }
	const int32 Focus = FocusNow();
	const bool bOnSkill = bKeepSkill && Focus >= SkillBase && Focus < SkillBase + GloamCalling::Lends(Which()).Num();
	Shown = Next;
	Looked = bOnSkill ? FMath::Clamp(Looked, 0, FMath::Max(0, GloamCalling::Lends(Which()).Num() - 1)) : 0;
	// Clear the old pointer rectangles before an immediate click or held D-pad repeat.
	if (Host) { Host->Turned(bOnSkill ? SkillBase + Looked : ClassBase + Shown); }
	Cue(EGloamCue::UiMove);
}

bool UGloamCallingPage::RawKey(const FKey& Key)
{
	if (Key != EKeys::PageUp && Key != EKeys::PageDown) { return false; }
	Press(Key == EKeys::PageUp ? EGloamKey::Prev : EGloamKey::Next);
	return true;
}

void UGloamCallingPage::Scroll(float Amount)
{
	const EGloamKey Key = GloamMenus::ScrollRoster(Amount, Host && Host->IsPad(), NextStickTurn);
	if (Key != EGloamKey::None) { Press(Key); }
}

void UGloamCallingPage::Press(EGloamKey Key)
{
	const int32 Id = FocusNow();
	if (Key == EGloamKey::Act) { AskIt(); }
	else if (Key == EGloamKey::Mark) { NextButton(Id >= PlaceBase && Id < PlaceBase + Three && Hands.IsValidIndex(Shown) ? Hands[Shown].On[Id - PlaceBase] : SkillAt(Looked)); }
	else if ((Key == EGloamKey::Prev || Key == EGloamKey::Next) && Classes.Num() > 0)
	{
		ShowClass(GloamMenus::TurnRoster(Shown, Classes.Num(), Key), true);
	}
	else if (Key == EGloamKey::Drop)
	{
		if (const UGloamHero* Who = Hero()) { ShowClass(Classes.IndexOfByKey(Who->Data().Calling), false); }
	}
}

void UGloamCallingPage::Back()
{
	const int32 Id = FocusNow();
	if (Host && Host->IsPad() && !(Id >= ClassBase && Id < ClassBase + Classes.Num())) { SetFocus(ClassBase + Shown); return; }
	FGloamPage::Back();
}

void UGloamCallingPage::Toggle(EGloamSpell Spell)
{
	if (!Hands.IsValidIndex(Shown)) { return; }
	FHand& Hand = Hands[Shown];
	const int32 There = PlaceOf(Spell);
	if (There != INDEX_NONE)
	{
		Hand.On[There] = EGloamSpell::None;
		Cue(EGloamCue::UiAccept);
		return;
	}
	int32 Free = INDEX_NONE;
	for (int32 i = 0; i < Three; ++i)
	{
		if (Hand.On[i] == EGloamSpell::None) { Free = Free == INDEX_NONE ? i : Free; continue; }
		if (GloamCalling::IsGreat(Spell) && GloamCalling::IsGreat(Hand.On[i]))
		{
			// The other great skill makes room: nobody can have wanted anything else.
			Hand.On[i] = Spell;
			Cue(EGloamCue::UiEquip);
			Say(TEXT("Only one great skill can be borrowed, so they changed places."), GloamStyle::Amber);
			return;
		}
	}
	if (Free == INDEX_NONE) { Deny(TEXT("Three are chosen. Take one out first.")); return; }
	Hand.On[Free] = Spell;
	Cue(EGloamCue::UiEquip);
	if (Picked().Num() == Three && Host && Host->IsPad()) { SetFocus(ConfirmId); }
}

void UGloamCallingPage::NextButton(EGloamSpell Spell)
{
	const int32 There = PlaceOf(Spell);
	if (There == INDEX_NONE) { Deny(TEXT("Choose the skill first, then its button.")); return; }
	const int32 Next = (There + 1) % Three;
	Swap(Hands[Shown].On[There], Hands[Shown].On[Next]);
	if (FocusNow() == PlaceBase + There && Host && Host->IsPad()) { SetFocus(PlaceBase + Next); }
	Cue(EGloamCue::UiMove);
}

void UGloamCallingPage::AskIt()
{
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	const TArray<EGloamSpell> List = Picked();
	const FText Why = GloamCalling::WhyNot(Who->Data(), Which(), List);
	if (!Why.IsEmpty()) { Deny(Why.ToString()); return; }
	const FString Name = GloamCalling::Pair(Who->HeroClass(), Which()).Name.ToString();
	const int32 Price = GloamCalling::PriceOf(Who->Data(), Which(), List);
	const int32 Points = GloamCalling::PointsBack(Who->Data(), Which(), List);
	FString Body = Who->Data().Calling == EGloamHeroClass::Count ? FString(TEXT("The first choice is free. A change later costs filings."))
		: Price > 0 ? FString::Printf(TEXT("It costs %s."), *GloamWords::Filings(Price)) : FString(TEXT("Only the buttons change, so it costs nothing."));
	if (Points > 0) { Body += TEXT(" ") + GloamClassText::Points(Points, GloamClassText::Skill(Who->HeroClass())) + (Points == 1 ? TEXT(" comes back to you.") : TEXT(" come back to you.")); }
	if (Price > 0) { Body += TEXT(" Lenses of skills that leave go to your tray."); }
	Ask(Name + TEXT("?"), Body, { { TEXT("So be it"), [this]() { DoIt(); } }, { TEXT("Not yet"), nullptr } });
}

void UGloamCallingPage::DoIt()
{
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	const EGloamHeroClass Other = Which();
	const TArray<EGloamSpell> List = Picked();
	if (!Who->Change([Other, &List](FGloamHeroSave& Data) { return GloamCalling::Choose(Data, Other, List); })) { Deny(); return; }
	Cue(EGloamCue::PickupStoried);
	Say(TEXT("Your calling is now ") + GloamCalling::Of(Who->Data()).Name.ToString(), GloamStyle::Amber);
}

void UGloamCallingPage::DrawClass(FGloamGui& G, const UGloamHero& Who, int32 Index, const FSlateRect& R) const
{
	using namespace GloamCallingPageLocal;
	const EGloamHeroClass Each = Classes[Index];
	const int32 Id = ClassBase + Index;
	const bool bHere = Index == Shown;
	const bool bLit = G.Is(Id);
	const FLinearColor Tone = ToneOf(Each);
	G.Hot(Id, R);
	G.Plate(R, bLit ? Lit : bHere ? FLinearColor(0.050f, 0.045f, 0.036f) : Raised, bHere ? Tone : BrassDim, 18.f, CutTL | CutBR, bHere ? 3.f : 2.f);
	// Whoever is looked at leans a little toward the fire.
	const float Sway = bHere ? 3.f * FMath::Sin(static_cast<float>(FMath::Fmod(G.Time, 1000.0)) * 1.7f) : 0.f;
	const float Half = FMath::Min(78.f, (R.Bottom - R.Top) * 0.42f);
	const FVector2f Face(R.Left + Half + 16.f + Sway, (R.Top + R.Bottom) * 0.5f);
	const bool bOwn = Who.Data().Calling == Each;
	if (bHere) { for (int32 i = 4; i > 0; --i) { G.Disc(Face, Half * 0.28f * i, WithAlpha(Tone, 0.03f * G.Pulse())); } }
	G.Picture(GloamHeroParts::EnumIcon(TEXT("T_Portrait_"), Each), GloamClassText::Word(Each), FSlateRect(Face.X - Half, Face.Y - Half, Face.X + Half, Face.Y + Half), Tone, bHere ? 1.f : 0.65f);
	const float X = R.Left + 2.f * Half + 34.f;
	const float Right = R.Right - 19.f;
	int32 Draft = 0;
	for (EGloamSpell Spell : Hands[Index].On) { if (Spell != EGloamSpell::None) { ++Draft; } }
	G.Fit(FSlateRect(X, Face.Y - 34.f, Right - 96.f, Face.Y + 1.f), GloamClassText::Word(Each), 22.f, bHere ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(X, Face.Y + 1.f, Right - 58.f, Face.Y + 32.f), GloamCalling::Pair(Who.HeroClass(), Each).Name.ToString(), 18.f, bHere ? Ink : InkDim);
	if (bOwn) { G.Fit(FSlateRect(Right - 92.f, Face.Y - 34.f, Right, Face.Y + 1.f), TEXT("Equipped"), 16.f, Teal, EGloamAlign::Right); }
	// A draft belongs to its class, so a player can compare builds across all three pages.
	if (Draft > 0 || bHere)
	{
		for (int32 i = 0; i < Three; ++i)
		{
			G.Disc(FVector2f(Right - 39.f + i * 16.f, Face.Y + 16.f), 4.5f, i < Draft ? Amber : BrassDim);
		}
	}
	if (bLit) { G.FocusFrame(R, 20.f); }
}

void UGloamCallingPage::DrawSkill(FGloamGui& G, const UGloamHero& Who, int32 Index, const FSlateRect& R) const
{
	using namespace GloamCallingPageLocal;
	const EGloamSpell Spell = SkillAt(Index);
	if (Spell == EGloamSpell::None) { return; }
	const FGloamSpellInfo& Row = GloamRules::Spell(Spell);
	const int32 Id = SkillBase + Index;
	const int32 Place = PlaceOf(Spell);
	const bool bLit = G.Is(Id);
	G.Hot(Id, R);
	G.Plate(R, bLit ? Lit : Raised, Place != INDEX_NONE ? Amber : Index == Looked ? Brass : BrassDim, 14.f, CutTL | CutBR, Place != INDEX_NONE ? 3.f : 2.f);
	const float Tall = R.Bottom - R.Top;
	G.Rect(FSlateRect(R.Left + 6.f, R.Top + 20.f, R.Left + 11.f, R.Bottom - 20.f), GloamElementColour(Row.Element));
	G.SpellPicture(Spell, Box(R.Left + 20.f, R.Top + 8.f, Tall - 16.f, Tall - 16.f), Place != INDEX_NONE || bLit ? 1.f : 0.7f);
	const float X = R.Left + 20.f + Tall;
	const float Middle = (R.Top + R.Bottom) * 0.5f;
	G.Fit(FSlateRect(X, Middle - 40.f, R.Right - 84.f, Middle), Row.Name.ToString(), 24.f, bLit || Place != INDEX_NONE ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
	FString Under = GloamHeroParts::ElementName(Row.Element);
	if (GloamCalling::IsGreat(Spell)) { Under += TEXT(", a great skill"); }
	if (GloamCalling::IsBorrowed(Who.Data(), Spell)) { Under += FString::Printf(TEXT(", rank %d"), Who.RankOf(Spell)); }
	G.Fit(FSlateRect(X, Middle + 2.f, R.Right - 84.f, Middle + 34.f), Under, 18.f, InkDim);
	if (Place != INDEX_NONE)
	{
		const FString Name = ButtonName(Place, G.bPad);
		G.Badge(R.Right - 20.f - G.BadgeWidth(Name, 17.f), Middle, Name, 17.f, true);
	}
	if (bLit) { G.FocusFrame(R, 16.f); }
}

void UGloamCallingPage::DrawPair(FGloamGui& G, const UGloamHero& Who) const
{
	using namespace GloamCallingPageLocal;
	const GloamCalling::FPair& Pair = GloamCalling::Pair(Who.HeroClass(), Which());
	const FSlateRect Side(1272.f, 122.f, 1872.f, 990.f);
	G.Plate(Side, GloamStyle::Plate, ToneOf(Which()), 20.f, CutTL | CutBR);
	const float X = 1304.f;
	const float Right = X + KnotWide;

	G.Picture(GloamCalling::Icon(Who.HeroClass(), Which()), Pair.Name.ToString(), Box(X, 138.f, 104.f, 104.f), ToneOf(Which()));
	G.Fit(FSlateRect(X + 122.f, 142.f, Right, 192.f), Pair.Name.ToString(), 31.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(X + 122.f, 194.f, Right, 228.f), FString::Printf(TEXT("%s and %s"), *GloamClassText::Word(Who.HeroClass()), *GloamClassText::Word(Which())), 20.f, Ink);
	G.ParaIn(FSlateRect(X, 250.f, Right, 250.f + KnotHigh), Pair.Knot.ToString(), 20.f, Ink);
	const FString Costs = TEXT("Borrowed skills: ") + Change(Pair.Gauge, TEXT("more"), TEXT("less"), TEXT("the same")) + TEXT(" ") + GloamClassText::Gauge(Who.HeroClass())
		+ TEXT(", ") + Change(Pair.Damage, TEXT("more"), TEXT("less"), TEXT("the same")) + TEXT(" damage.");
	G.ParaIn(FSlateRect(X, 342.f, Right, 386.f), Costs, 17.f, Brass);

	// The skill that is looked at, with the numbers it would have in these hands.
	G.Rule(X + 5.f, 388.f, KnotWide - 5.f);
	const EGloamSpell Spell = SkillAt(Looked);
	if (Spell != EGloamSpell::None)
	{
		const FGloamSpellInfo& Row = GloamRules::Spell(Spell);
		G.Fit(FSlateRect(X, 396.f, Right, 432.f), Row.Name.ToString(), 23.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		G.ParaIn(FSlateRect(X, 434.f, Right, 434.f + BlurbHigh), Row.Blurb.ToString(), 18.f, Ink);
		FGloamHeroSave Then = GloamHeroParts::LensesOnly(Who.Data());
		Then.Calling = Which();
		Then.SecondButtons = { Spell };
		const int32 Rank = FMath::Max(1, Who.RankOf(Spell));
		const TArray<GloamHeroParts::FSkillLine> Lines = GloamHeroParts::SkillLines(Who, Spell, Then, Rank, Then, Rank);
		for (int32 i = 0; i < FMath::Min(4, Lines.Num()); ++i)
		{
			const float Y = 530.f + i * 28.f;
			G.Fit(FSlateRect(X, Y, Right - 160.f, Y + 28.f), Lines[i].Name, 18.f, InkDim);
			G.Fit(FSlateRect(Right - 150.f, Y, Right, Y + 28.f), Lines[i].After, 19.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
		}
	}

	G.Rule(X + 5.f, 650.f, KnotWide - 5.f);
	const TArray<EGloamSpell> List = Picked();
	G.Fit(FSlateRect(X, 656.f, Right, 688.f), FString::Printf(TEXT("Your second hand    %d / %d"), List.Num(), Three), 20.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
	for (int32 i = 0; i < Three; ++i)
	{
		const EGloamSpell On = Hands.IsValidIndex(Shown) ? Hands[Shown].On[i] : EGloamSpell::None;
		const FSlateRect R = Box(X + 92.f + i * 132.f, 692.f, 88.f, 88.f);
		G.Hot(PlaceBase + i, R);
		const bool bLit = G.Is(PlaceBase + i);
		G.Plate(R, bLit ? Lit : Night, On != EGloamSpell::None ? ToneOf(Which()) : BrassDim, 12.f, CutTL | CutBR);
		if (On != EGloamSpell::None) { G.SpellPicture(On, Grow(R, -6.f)); }
		const FString Name = ButtonName(i, G.bPad);
		G.Badge((R.Left + R.Right - G.BadgeWidth(Name)) * 0.5f, R.Bottom + 6.f, Name, 15.f, bLit);
		if (bLit) { G.FocusFrame(R, 14.f); }
	}

	const FText Why = GloamCalling::WhyNot(Who.Data(), Which(), List);
	const int32 Price = List.Num() == Three ? GloamCalling::PriceOf(Who.Data(), Which(), List) : GloamCalling::Cost(Who.Data());
	const int32 Points = List.Num() == Three ? GloamCalling::PointsBack(Who.Data(), Which(), List) : 0;
	G.Fit(FSlateRect(X, 808.f, Right, 838.f), Price > 0 ? FString::Printf(TEXT("Costs %s filings"), *Short(Price)) + (Points > 0 ? FString::Printf(TEXT(", %d points come back"), Points) : FString())
		: FString(TEXT("Costs nothing")), 20.f, Price > Who.Data().Filings ? Coral : Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.ParaIn(FSlateRect(X, 838.f, Right, 868.f), Why.IsEmpty() ? FString(TEXT("All is ready.")) : Why.ToString(), 18.f, Why.IsEmpty() ? Teal : InkDim);
	G.Button(ConfirmId, FSlateRect(X, 882.f, Right, 966.f), Who.Data().Calling == EGloamHeroClass::Count ? TEXT("Take this calling") : TEXT("Change to this"), Why.IsEmpty());
}

void UGloamCallingPage::Draw(FGloamGui& G)
{
	using namespace GloamCallingPageLocal;
	GloamHeroParts::Dark(G);
	// The light of the fire, from below.
	for (int32 i = 6; i > 0; --i) { G.Disc(FVector2f(960.f, 1120.f), 150.f * i, WithAlpha(Amber, 0.010f * G.Pulse())); }
	const UGloamHero* Who = Hero();
	G.Fit(FSlateRect(48.f, 26.f, 900.f, 70.f), TEXT("BY THE FIRE"), 30.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(48.f, 68.f, 858.f, 98.f), Who && !GloamCalling::MayChoose(Who->Data()) ? FString::Printf(TEXT("Preview second callings. You can choose one at level %d."), GloamCalling::FirstLevel)
		: FString(TEXT("Borrow three skills from another class. Choose up to one great skill.")), 18.f, InkDim);
	G.Rule(54.f, 104.f, 780.f);
	if (!Who || Classes.Num() == 0) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
	GloamHeroParts::Purse(G, 1872.f, 62.f, Who->Data().Filings);

	GloamMenus::RosterPager(G, 894.f, 36.f, Shown, Classes.Num(), false);
	const int32 First = (Shown / GloamMenus::PerPage) * GloamMenus::PerPage;
	const int32 End = FMath::Min(First + GloamMenus::PerPage, Classes.Num());
	const float Pitch = 872.f / GloamMenus::PerPage;
	for (int32 i = First; i < End; ++i) { DrawClass(G, *Who, i, Box(48.f, 122.f + (i - First) * Pitch, 560.f, Pitch - 8.f)); }
	const int32 Skills = GloamCalling::Lends(Which()).Num();
	const float Rung = 872.f / FMath::Max(1, Skills);
	for (int32 i = 0; i < Skills; ++i) { DrawSkill(G, *Who, i, Box(636.f, 122.f + i * Rung, 608.f, Rung - 12.f)); }
	DrawPair(G, *Who);

	TArray<FGloamPrompt> List;
	const bool bOnClass = G.Focus >= ClassBase && G.Focus < ClassBase + Classes.Num();
	const bool bOnSkill = G.Focus >= SkillBase && G.Focus < SkillBase + Skills;
	const bool bOnPlace = G.Focus >= PlaceBase && G.Focus < PlaceBase + Three;
	List.Add({ EGloamKey::Accept, bOnClass ? TEXT("Its skills") : bOnSkill ? (PlaceOf(SkillAt(G.Focus - SkillBase)) == INDEX_NONE ? TEXT("Choose it") : TEXT("Take it out"))
		: bOnPlace ? TEXT("Take it out") : TEXT("Choose"), 0.f, false });
	if (PlaceOf(SkillAt(Looked)) != INDEX_NONE || bOnPlace) { List.Add({ EGloamKey::Mark, TEXT("Another button") }); }
	List.Add({ EGloamKey::Act, TEXT("Take this calling") });
	if (Who->Data().Calling != EGloamHeroClass::Count && Who->Data().Calling != Which())
	{
		List.Add({ EGloamKey::Drop, TEXT("Find equipped calling") });
	}
	List.Add({ EGloamKey::Back, bOnClass ? TEXT("Back") : TEXT("To the classes") });
	G.Prompts(List);
}

TSharedPtr<FGloamPage> MakeGloamCallingPage() { return MakeShared<UGloamCallingPage>(); }

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCallingSelectorTest, "Gloamdelve.Ui.CallingSelector",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamCallingSelectorTest::RunTest(const FString& Parameters)
{
	using FPage = UGloamCallingPage;
	constexpr int32 Count = GloamCount<EGloamHeroClass>();
	int32 Pairs = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		FPage Page;
		const EGloamHeroClass Own = static_cast<EGloamHeroClass>(i);
		Page.BuildRoster(Own, nullptr);
		TestEqual(TEXT("One entry per other calling"), Page.Classes.Num(), Count - 1);
		if (Page.Classes.Num() != Count - 1) { return false; }
		TestFalse(TEXT("Cannot borrow from yourself"), Page.Classes.Contains(Own));
		TSet<EGloamHeroClass> Seen;
		for (int32 k = 0; k < Page.Classes.Num(); ++k)
		{
			Page.Focused(FPage::ClassBase + k, true);
			const EGloamHeroClass Other = Page.Which();
			Seen.Add(Other);
			const EGloamSpell First = Page.SkillAt(0);
			TestTrue(TEXT("Skill exists"), First != EGloamSpell::None);
			if (First == EGloamSpell::None) { return false; }
			Page.Accept(FPage::SkillBase, true);
			TestTrue(TEXT("Accepting a skill keeps its class"), Page.Which() == Other);
			TestEqual(TEXT("First spell assigned"), Page.PlaceOf(First), 0);
			Page.NextButton(First);
			TestEqual(TEXT("Spell moved to next button"), Page.PlaceOf(First), 1);
			Page.Press(EGloamKey::Next);
			TestTrue(TEXT("Right bumper shows another page"), Page.Shown / GloamMenus::PerPage != k / GloamMenus::PerPage);
			TestTrue(TEXT("Valid class after paging"), Page.Which() != EGloamHeroClass::Count);
			Page.Accept(FPage::ClassBase + k, false);
			TestEqual(TEXT("Draft survived a page change"), Page.PlaceOf(First), 1);
			Page.Accept(FPage::PlaceBase + 1, true);
			TestTrue(TEXT("Removing a skill clears the draft"), Page.Picked().IsEmpty());
		}
		Page.Focused(FPage::ClassBase, true);
		Page.Steer(FPage::ClassBase, EGloamKey::Up);
		TestEqual(TEXT("Up wraps to the last entry"), Page.Shown, Count - 2);
		Page.Steer(Page.FirstFocus(), EGloamKey::Down);
		TestEqual(TEXT("Down wraps to the first entry"), Page.Shown, 0);
		Pairs += Seen.Num();
	}
	TestEqual(TEXT("Every ordered class pair can be configured"), Pairs, Count * (Count - 1));
	return true;
}
#endif
