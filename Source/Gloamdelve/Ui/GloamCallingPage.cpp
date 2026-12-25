#include "Ui/GloamCallingPage.h"

#include "GloamController.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamCalling.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamWords.h"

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
	Classes.Reset();
	Hands.Reset();
	Shown = 0;
	Looked = 0;
	const EGloamHeroClass Own = Who ? Who->HeroClass() : EGloamHeroClass::Wizard;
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
		if (Direction == EGloamKey::Up) { SetFocus(FMath::Max(static_cast<int32>(ClassBase), Id - 1)); }
		else if (Direction == EGloamKey::Down) { SetFocus(FMath::Min(ClassBase + Classes.Num() - 1, Id + 1)); }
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

void UGloamCallingPage::Press(EGloamKey Key)
{
	const int32 Id = FocusNow();
	if (Key == EGloamKey::Act) { AskIt(); }
	else if (Key == EGloamKey::Mark) { NextButton(Id >= PlaceBase && Id < PlaceBase + Three && Hands.IsValidIndex(Shown) ? Hands[Shown].On[Id - PlaceBase] : SkillAt(Looked)); }
	else if ((Key == EGloamKey::Prev || Key == EGloamKey::Next) && Classes.Num() > 0)
	{
		// The shoulders go from class to class, from wherever one is.
		Shown = (Shown + (Key == EGloamKey::Next ? 1 : Classes.Num() - 1)) % Classes.Num();
		Looked = 0;
		Cue(EGloamCue::UiMove);
		if (Id >= ClassBase && Id < ClassBase + Classes.Num()) { SetFocus(ClassBase + Shown); }
		else if (Id >= SkillBase && Id < PlaceBase) { SetFocus(SkillBase); }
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
	const FVector2f Face(R.Left + 92.f + Sway, (R.Top + R.Bottom) * 0.5f);
	if (bHere) { for (int32 i = 4; i > 0; --i) { G.Disc(Face, 26.f * i, WithAlpha(Tone, 0.03f * G.Pulse())); } }
	G.Picture(GloamHeroParts::EnumIcon(TEXT("T_Portrait_"), Each), GloamClassText::Word(Each), FSlateRect(Face.X - 78.f, Face.Y - 78.f, Face.X + 78.f, Face.Y + 78.f), Tone, bHere ? 1.f : 0.6f);
	const float X = R.Left + 186.f;
	const float Right = R.Right - 20.f;
	G.Fit(FSlateRect(X, Face.Y - 62.f, Right, Face.Y - 20.f), GloamClassText::Word(Each), 27.f, bHere ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(X, Face.Y - 18.f, Right, Face.Y + 16.f), GloamCalling::Pair(Who.HeroClass(), Each).Name.ToString(), 21.f, bHere ? Ink : InkDim);
	if (Who.Data().Calling == Each) { G.Fit(FSlateRect(X, Face.Y + 22.f, Right, Face.Y + 52.f), TEXT("Yours now"), 18.f, Teal); }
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
	G.Fit(FSlateRect(X, 656.f, Right, 688.f), TEXT("Your second hand"), 20.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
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

	const TArray<EGloamSpell> List = Picked();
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
	G.Fit(FSlateRect(48.f, 68.f, 1240.f, 98.f), Who && !GloamCalling::MayChoose(Who->Data()) ? FString::Printf(TEXT("From level %d on you can learn three skills of another class here. Look around."), GloamCalling::FirstLevel)
		: FString(TEXT("Learn three skills of another class. Your own class stays what it is.")), 18.f, InkDim);
	G.Rule(54.f, 104.f, 1100.f);
	if (!Who || Classes.Num() == 0) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
	GloamHeroParts::Purse(G, 1872.f, 62.f, Who->Data().Filings);

	const float Pitch = 872.f / Classes.Num();
	for (int32 i = 0; i < Classes.Num(); ++i) { DrawClass(G, *Who, i, Box(48.f, 122.f + i * Pitch, 560.f, Pitch - 12.f)); }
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
	List.Add({ EGloamKey::Next, TEXT("Next class") });
	List.Add({ EGloamKey::Back, bOnClass ? TEXT("Back") : TEXT("To the classes") });
	G.Prompts(List);
}

TSharedPtr<FGloamPage> MakeGloamCallingPage() { return MakeShared<UGloamCallingPage>(); }
