#include "Ui/GloamWidgets.h"
#include "Rules/GloamWeaponMatch.h"
#include "Rules/GloamStarSigns.h"
#include "Rules/GloamFinds.h"
#include "Ui/GloamWords.h"

#include "GloamAssets.h"
#include "GloamController.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamArsenal.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamFamilies.h"
#include "Rules/GloamForge.h"
#include "Styling/SlateBrush.h"
#include "Ui/GloamErrandPage.h"
#include "Ui/GloamPages4.h"
#include "World/GloamCommissions.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace GloamWidgetsLocal
{
	constexpr float FirstRepeat = 0.36f;
	constexpr float NextRepeats = 0.10f;

	// The preview may own zoom and rotation while navigation still owns the left stick.
	// Clear only the axis taken by a page, independent of the order of Slate events.
	void StoreAxis(FVector2f& Move, float& Scroll, const FKey& Key, float Value, bool bTaken)
	{
		const float Routed = bTaken ? 0.f : Value;
		if (Key == EKeys::Gamepad_LeftX) { Move.X = Routed; }
		else if (Key == EKeys::Gamepad_LeftY) { Move.Y = Routed; }
		else if (Key == EKeys::Gamepad_RightY) { Scroll = Routed; }
	}

	bool IsDirection(EGloamKey Key)
	{
		return Key == EGloamKey::Up || Key == EGloamKey::Down || Key == EGloamKey::Left || Key == EGloamKey::Right;
	}

	// These close or change the page, so they act on release. Acting on press would leave a held key for the game.
	bool ActsOnRelease(EGloamKey Key)
	{
		return Key == EGloamKey::Back || Key == EGloamKey::Start || Key == EGloamKey::Satchel || Key == EGloamKey::Spells
			|| Key == EGloamKey::Lenses || Key == EGloamKey::Attributes || Key == EGloamKey::Masteries;
	}

	struct FChange
	{
		FString Name;
		FString Value;
		bool bGood = false;
	};

	void Add(TArray<FChange>& List, const TCHAR* Name, float Before, float After, bool bFraction, bool bLessIsGood = false)
	{
		const float Delta = After - Before;
		const float Step = bFraction ? 0.0005f : 0.05f;
		if (FMath::Abs(Delta) < Step) { return; }
		FChange One;
		One.Name = Name;
		const TCHAR* Sign = Delta > 0.f ? TEXT("+") : TEXT("-");
		const float Size = FMath::Abs(Delta);
		if (bFraction) { One.Value = FString::Printf(TEXT("%s%.1f%%"), Sign, Size * 100.f); }
		else if (Size < 10.f) { One.Value = FString::Printf(TEXT("%s%.1f"), Sign, Size); }
		else { One.Value = FString(Sign) + GloamStyle::Short(Size); }
		One.bGood = (Delta > 0.f) != bLessIsGood;
		List.Add(MoveTemp(One));
	}

	TArray<FChange> Compare(const FGloamSheet& A, const FGloamSheet& B, EGloamHeroClass Who)
	{
		static const TCHAR* const Elements[] = { TEXT("Force damage"), TEXT("Ember damage"), TEXT("Brine damage"), TEXT("Volt damage"),
			TEXT("Frost damage"), TEXT("Venom damage"), TEXT("Shade damage"), TEXT("Radiance damage"), TEXT("Earth damage"), TEXT("Wind damage") };
		static_assert(UE_ARRAY_COUNT(Elements) == static_cast<int32>(EGloamElement::Count), "One name per element");
		const FString Gauge = GloamClassText::Gauge(Who);
		TArray<FChange> List;                                  // damage per second and toughness stand above this list
		Add(List, TEXT("Weapon damage"), A.WeaponDamage, B.WeaponDamage, false);
		// When every element moves by the same amount, one line says it.
		bool bSame = true;
		for (int32 e = 1; e < GloamCount<EGloamElement>(); ++e)
		{
			bSame &= FMath::IsNearlyEqual(B.ElementScale[e] - A.ElementScale[e], B.ElementScale[0] - A.ElementScale[0], 0.0005f);
		}
		if (bSame) { Add(List, TEXT("All damage"), A.ElementScale[0], B.ElementScale[0], true); }
		else
		{
			for (int32 e = 0; e < GloamCount<EGloamElement>(); ++e) { Add(List, Elements[e], A.ElementScale[e], B.ElementScale[e], true); }
		}
		Add(List, TEXT("Health"), A.MaxHealth, B.MaxHealth, false);
		Add(List, TEXT("Armor"), A.Armour, B.Armour, false);
		Add(List, TEXT("Harm taken off"), A.DamageCut, B.DamageCut, true);
		Add(List, *Gauge, A.MaxMana, B.MaxMana, false);
		if (!GloamRules::Class(Who).bGaugeStartsEmpty) { Add(List, *(Gauge + TEXT(" per second")), A.ManaPerSecond, B.ManaPerSecond, false); }
		Add(List, TEXT("Crit chance"), A.CritChance, B.CritChance, true);
		Add(List, TEXT("Crit damage"), A.CritDamage, B.CritDamage, true);
		Add(List, TEXT("Attack speed"), A.CastRate, B.CastRate, true);
		Add(List, TEXT("Cooldown time"), A.CooldownScale, B.CooldownScale, true, true);
		Add(List, TEXT("Move speed"), A.MoveScale, B.MoveScale, true);
		Add(List, TEXT("Slipstep wait"), A.DodgeCooldown, B.DodgeCooldown, false, true);
		Add(List, TEXT("Luck"), A.Luck, B.Luck, true);
		const int32 OnKill = GloamIndex(EGloamStat::HealthOnKill);
		Add(List, TEXT("Health per kill"), A.Totals[OnKill], B.Totals[OnKill], false);
		Add(List, TEXT("Ranks of every skill"), static_cast<float>(A.BonusRanks), static_cast<float>(B.BonusRanks), false);
		if (Who == EGloamHeroClass::Harrier || Who == EGloamHeroClass::Clockwright)
		{
			Add(List, Who == EGloamHeroClass::Harrier ? TEXT("Hound and gulls") : TEXT("Machines"), A.CompanionScale, B.CompanionScale, true);
		}
		return List;
	}

	FString BaseName(const FGloamItem& Item)
	{
		const FGloamItemBase* Row = GloamRules::FindBase(Item.Base);
		return Row ? Row->Name.ToString() : Item.Base.ToString();
	}

	FString ItemName(const FGloamItem& Item)
	{
		return Item.Name.IsEmpty() ? BaseName(Item) : Item.Name;
	}

	// The name a piece has in its set, else that of its base.
	FString SetPieceName(FName Set, FName Base)
	{
		const FText& Own = GloamRulesInner::PieceName(Set, Base);
		if (!Own.IsEmpty()) { return Own.ToString(); }
		const FGloamItemBase* Row = GloamRules::FindBase(Base);
		return Row ? Row->Name.ToString() : Base.ToString();
	}
}

// ---------------------------------------------------------------- Words of a class

FString GloamClassText::Word(EGloamHeroClass Which)
{
	FString Name = GloamRules::Class(Which).Name.ToString();
	Name.RemoveFromStart(TEXT("The "));
	return Name.IsEmpty() ? FString(TEXT("Hero")) : Name;
}

FName GloamClassText::IconName(EGloamHeroClass Which)
{
	return FName(*(TEXT("T_Class_") + StaticEnum<EGloamHeroClass>()->GetNameStringByValue(static_cast<int64>(Which))));
}

FString GloamClassText::Gauge(EGloamHeroClass Which)
{
	const FString Name = GloamRules::Class(Which).GaugeName.ToString();
	return Name.IsEmpty() ? FString(TEXT("Mana")) : Name;
}

const TCHAR* GloamClassText::Skill(EGloamHeroClass Which)
{
	return Which == EGloamHeroClass::Wizard ? TEXT("spell") : TEXT("skill");
}

FString GloamClassText::Points(int32 Count, const TCHAR* Kind)
{
	return FString::Printf(TEXT("%d %s %s"), Count, Kind, Count == 1 ? TEXT("point") : TEXT("points"));
}

FString GloamClassText::OnlyFor(uint64 ClassMask)
{
	TArray<FString> Fits, Excluded;
	for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
	{
		((ClassMask & (1ull << i)) ? Fits : Excluded).Add(Word(static_cast<EGloamHeroClass>(i)));
	}
	if (Fits.IsEmpty() || Excluded.IsEmpty()) { return FString(); }
	if (Fits.Num() == 1) { return TEXT("Only for the ") + Fits[0]; }
	if (Fits.Num() == 2) { return Fits[0] + TEXT(" or ") + Fits[1] + TEXT(" only"); }
	if (Fits.Num() > Excluded.Num() && Excluded.Num() <= 3) { return TEXT("All except ") + FString::Join(Excluded, TEXT(", ")); }
	if (Fits.Num() > 4) { return FString::Printf(TEXT("Fits %d classes"), Fits.Num()); }
	return TEXT("For ") + FString::Join(Fits, TEXT(", "));
}

// ---------------------------------------------------------------- Keys and movement between boxes

EGloamKey GloamNav::KeyFor(const FKey& Key, bool bTyping)
{
	if (Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Up) { return EGloamKey::Up; }
	if (Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Down) { return EGloamKey::Down; }
	if (Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Left) { return EGloamKey::Left; }
	if (Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Right) { return EGloamKey::Right; }
	if (Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Enter) { return EGloamKey::Accept; }
	if (Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Escape) { return EGloamKey::Back; }
	if (Key == EKeys::Gamepad_FaceButton_Left) { return EGloamKey::Act; }
	if (Key == EKeys::Gamepad_FaceButton_Top) { return EGloamKey::Mark; }
	if (Key == EKeys::Gamepad_LeftShoulder) { return EGloamKey::Prev; }
	if (Key == EKeys::Gamepad_RightShoulder) { return EGloamKey::Next; }
	if (Key == EKeys::Gamepad_LeftTrigger) { return EGloamKey::Drop; }
	if (Key == EKeys::Gamepad_Special_Right) { return EGloamKey::Start; }
	if (Key == EKeys::Gamepad_Special_Left) { return EGloamKey::Satchel; }
	if (bTyping) { return EGloamKey::None; }        // letters belong to the text field
	if (Key == EKeys::W) { return EGloamKey::Up; }
	if (Key == EKeys::S) { return EGloamKey::Down; }
	if (Key == EKeys::A) { return EGloamKey::Left; }
	if (Key == EKeys::D) { return EGloamKey::Right; }
	if (Key == EKeys::SpaceBar) { return EGloamKey::Accept; }
	if (Key == EKeys::X) { return EGloamKey::Act; }
	if (Key == EKeys::F) { return EGloamKey::Mark; }
	if (Key == EKeys::Q) { return EGloamKey::Prev; }
	if (Key == EKeys::E) { return EGloamKey::Next; }
	if (Key == EKeys::G) { return EGloamKey::Drop; }
	if (Key == EKeys::I) { return EGloamKey::Satchel; }
	if (Key == EKeys::K) { return EGloamKey::Spells; }
	if (Key == EKeys::L) { return EGloamKey::Lenses; }
	if (Key == EKeys::C) { return EGloamKey::Attributes; }
	if (Key == EKeys::M) { return EGloamKey::Masteries; }
	return EGloamKey::None;
}

FString GloamNav::Label(EGloamKey Key, bool bPad)
{
	switch (Key)
	{
	case EGloamKey::Left:       return bPad ? TEXT("Left / Right") : TEXT("A / D");
	case EGloamKey::Accept:     return bPad ? TEXT("A") : TEXT("Enter");
	case EGloamKey::Back:       return bPad ? TEXT("B") : TEXT("Esc");
	case EGloamKey::Act:        return TEXT("X");
	case EGloamKey::Mark:       return bPad ? TEXT("Y") : TEXT("F");
	case EGloamKey::Prev:       return bPad ? TEXT("LB") : TEXT("Q");
	case EGloamKey::Next:       return bPad ? TEXT("RB") : TEXT("E");
	case EGloamKey::Drop:       return bPad ? TEXT("LT") : TEXT("G");
	case EGloamKey::Start:      return bPad ? TEXT("Start") : TEXT("Esc");
	case EGloamKey::Satchel:    return bPad ? TEXT("Back") : TEXT("I");
	case EGloamKey::Spells:     return TEXT("K");
	case EGloamKey::Lenses:     return TEXT("L");
	case EGloamKey::Attributes: return TEXT("C");
	case EGloamKey::Masteries:  return TEXT("M");
	case EGloamKey::Context:    return TEXT("Right click");
	default:                    return FString();
	}
}

int32 GloamNav::Pick(const TArray<FGloamHot>& Hots, const FSlateRect& From, int32 FromId, EGloamKey Direction)
{
	const bool bAcross = Direction == EGloamKey::Left || Direction == EGloamKey::Right;
	const float Sign = Direction == EGloamKey::Right || Direction == EGloamKey::Down ? 1.f : -1.f;
	const float FromMain = bAcross ? (From.Left + From.Right) * 0.5f : (From.Top + From.Bottom) * 0.5f;
	const float FromSide = bAcross ? (From.Top + From.Bottom) * 0.5f : (From.Left + From.Right) * 0.5f;
	const float FromHalf = bAcross ? (From.Right - From.Left) * 0.5f : (From.Bottom - From.Top) * 0.5f;
	const float FromLow = bAcross ? From.Top : From.Left;
	const float FromHigh = bAcross ? From.Bottom : From.Right;

	int32 Best = 0;
	float BestScore = TNumericLimits<float>::Max();
	int32 Far = 0;
	float FarScore = 1.f;                       // only boxes clearly behind the current one count for wrapping
	for (const FGloamHot& One : Hots)
	{
		if (One.bPointerOnly || One.Id == FromId) { continue; }
		const float Main = bAcross ? (One.Box.Left + One.Box.Right) * 0.5f : (One.Box.Top + One.Box.Bottom) * 0.5f;
		const float Side = bAcross ? (One.Box.Top + One.Box.Bottom) * 0.5f : (One.Box.Left + One.Box.Right) * 0.5f;
		const float Half = bAcross ? (One.Box.Right - One.Box.Left) * 0.5f : (One.Box.Bottom - One.Box.Top) * 0.5f;
		const float Low = bAcross ? One.Box.Top : One.Box.Left;
		const float Tip = bAcross ? One.Box.Bottom : One.Box.Right;
		const float Ahead = (Main - FromMain) * Sign;
		const float Gap = Ahead - Half - FromHalf;
		const float Aside = FMath::Max(0.f, FMath::Max(Low - FromHigh, FromLow - Tip));
		if (Gap > -10.f && Ahead > 1.f)
		{
			const float Score = FMath::Max(0.f, Gap) + Aside * 3.f + FMath::Abs(Side - FromSide) * 0.1f;
			if (Score < BestScore) { BestScore = Score; Best = One.Id; }
		}
		else if (Aside <= 0.f && -Ahead - FMath::Abs(Side - FromSide) * 0.1f > FarScore)
		{
			FarScore = -Ahead - FMath::Abs(Side - FromSide) * 0.1f;
			Far = One.Id;
		}
	}
	return Best != 0 ? Best : Far;
}

void FGloamScroll::Show(float Top, float Bottom, float ViewHigh)
{
	if (Top < Now) { Now = Top; }
	else if (Bottom > Now + ViewHigh) { Now = Bottom - ViewHigh; }
	Now = FMath::Max(0.f, Now);
}

// ---------------------------------------------------------------- Drawing parts

void FGloamGui::Hot(int32 Id, const FSlateRect& R, float Hold, bool bPointerOnly)
{
	FGloamHot One;
	One.Id = Id;
	One.Box = R;
	One.Seen = bClipped ? R.IntersectionWith(ClipBox) : R;
	One.Hold = Hold;
	One.bPointerOnly = bPointerOnly;
	Hots.Add(One);
}

void FGloamGui::BeginScroll(const FSlateRect& View)
{
	PushClip(View);
	bClipped = true;
	ClipBox = View;
}

void FGloamGui::EndScroll(const FSlateRect& View, FGloamScroll& Scroll, float ContentHigh)
{
	using namespace GloamStyle;
	bClipped = false;
	PopClip();
	const float Room = View.Bottom - View.Top;
	Scroll.Most = FMath::Max(0.f, ContentHigh - Room);
	Scroll.Now = FMath::Clamp(Scroll.Now, 0.f, Scroll.Most);
	if (Scroll.Most > 1.f)
	{
		const float Share = Room / ContentHigh;
		const float Long = FMath::Max(36.f, Room * Share);
		const float At = View.Top + (Room - Long) * (Scroll.Now / Scroll.Most);
		Rect(FSlateRect(View.Right + 8.f, View.Top, View.Right + 11.f, View.Bottom), BrassDim);
		Rect(FSlateRect(View.Right + 6.f, At, View.Right + 13.f, At + Long), Brass);
	}
}

void FGloamGui::FocusFrame(const FSlateRect& R, float Cut)
{
	using namespace GloamStyle;
	Plate(Grow(R, 5.f), WithAlpha(Amber, 0.f), WithAlpha(Amber, Pulse()), Cut, CutAll, 3.5f);
}

void FGloamGui::Heading(float X, float Y, const FString& Str, float Size)
{
	using namespace GloamStyle;
	Text(X, Y, Str.ToUpper(), Size, Brass, EGloamAlign::Left, EGloamFace::Bold, 120);
}

void FGloamGui::Rule(float X, float Y, float Long)
{
	using namespace GloamStyle;
	FadeAcross(Box(X, Y, Long, 2.f), Brass, WithAlpha(Brass, 0.05f));
	Plate(Box(X - 5.f, Y - 4.f, 10.f, 10.f), Brass, WithAlpha(Brass, 0.f), 5.f);
}

void FGloamGui::Button(int32 Id, const FSlateRect& R, const FString& Label, bool bEnabled, const FString& Under, float Hold, EGloamAlign Align)
{
	using namespace GloamStyle;
	Hot(Id, R, Hold);
	const bool bLit = Is(Id);
	Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 12.f, CutTL | CutBR);
	if (bLit && HoldDone > 0.f)
	{
		Rect(FSlateRect(R.Left + 3.f, R.Bottom - 9.f, R.Left + 3.f + (R.Right - R.Left - 6.f) * HoldDone, R.Bottom - 3.f), Amber);
	}
	const FLinearColor Tone = !bEnabled ? InkDim : bLit ? Amber : Ink;
	const FSlateRect Inside(R.Left + 22.f, R.Top, R.Right - 22.f, R.Bottom);
	if (Under.IsEmpty())
	{
		Fit(Inside, Label, 22.f, Tone, Align, EGloamFace::Bold);
	}
	else
	{
		const float Middle = (R.Top + R.Bottom) * 0.5f;
		Fit(FSlateRect(Inside.Left, Middle - 34.f, Inside.Right, Middle + 2.f), Label, 22.f, Tone, Align, EGloamFace::Bold);
		Fit(FSlateRect(Inside.Left, Middle + 2.f, Inside.Right, Middle + 30.f), Under, 18.f, InkDim, Align);
	}
	if (bLit) { FocusFrame(R, 14.f); }
}

void FGloamGui::Prompts(const TArray<FGloamPrompt>& List, float X, float MiddleY)
{
	using namespace GloamStyle;
	// A row that would run off the page is written smaller as a whole.
	float Whole = 0.f;
	for (const FGloamPrompt& One : List) { Whole += BadgeWidth(GloamNav::Label(One.Key, bPad)) + 46.f + Measure(One.Label, 18.f).X; }
	const float Less = FMath::Clamp((1872.f - X) / FMath::Max(1.f, Whole - 36.f), 0.7f, 1.f);
	const float Size = FMath::FloorToFloat(18.f * Less);
	const float Gap = 36.f * Less;
	float At = X;
	for (const FGloamPrompt& One : List)
	{
		const FString Name = GloamNav::Label(One.Key, bPad);
		const float Long = BadgeWidth(Name) + 10.f + Measure(One.Label, Size).X;
		const int32 Id = GloamHotId::PromptBase + static_cast<int32>(One.Key);
		const bool bClickable = One.bClick && !bPad;
		if (bClickable) { Hot(Id, FSlateRect(At - 8.f, MiddleY - 24.f, At + Long + 8.f, MiddleY + 24.f), One.Hold, true); }
		const bool bOver = bClickable && Hovered == Id;
		const float Used = Badge(At, MiddleY, Name, 15.f, bOver);
		Fit(FSlateRect(At + Used + 10.f, MiddleY - 20.f, At + Long + 4.f, MiddleY + 20.f), One.Label, Size, bOver ? Amber : Ink);
		At += Long + Gap;
	}
}

void FGloamGui::Picture(FName IconName, const FString& Label, const FSlateRect& R, const FLinearColor& Tint, float A)
{
	using namespace GloamStyle;
	const FSlateBrush* Brush = Ui ? Ui->IconBrush(IconName) : nullptr;
	if (Brush)
	{
		Icon(Brush, R, FLinearColor(1.f, 1.f, 1.f, A));
		return;
	}
	const GloamWords::FQuiet Hush;             // fallback icon lettering is decorative
	const float Edge = (R.Right - R.Left) * 0.08f;
	const FSlateRect Inner = Grow(R, -Edge);
	Plate(Inner, FLinearColor(Tint.R * 0.18f, Tint.G * 0.18f, Tint.B * 0.18f, A), WithAlpha(Tint, 0.7f * A), Edge * 1.5f, CutAll, 1.5f);
	const float Room = Inner.Right - Inner.Left - 6.f;
	const TArray<FString> Lines = Wrap(Label, 13.f, Room, EGloamFace::Bold);
	const float LineTall = LineHigh(13.f);
	const int32 Shown = FMath::Min(FMath::Max(1, FMath::FloorToInt32((Inner.Bottom - Inner.Top) / LineTall)), Lines.Num());
	if (Lines.Num() > Shown || Lines.ContainsByPredicate([this, Room](const FString& LineText)
		{ return Measure(LineText, 13.f, EGloamFace::Bold).X > Room; }))
	{
		// An unavailable icon still has a recognisable mark. Long names use
		// their initials, with the full title on the adjacent card.
		int32 Gap = INDEX_NONE;
		FString Mark = Label.FindChar(TEXT(' '), Gap) && Gap + 1 < Label.Len()
			? Label.Left(1) + Label.Mid(Gap + 1, 1) : Label.Left(2);
		Mark.ToUpperInline();
		if (Measure(Mark, 12.f, EGloamFace::Bold).X > Room) { Mark = Mark.Left(1); }
		if (Room >= 12.f && Measure(Mark, GloamWords::LastResort, EGloamFace::Bold).X <= Room)
		{
			Fit(Inner, Mark, FMath::Clamp(Room * .36f, 12.f, 23.f), WithAlpha(Ink, A), EGloamAlign::Centre, EGloamFace::Bold);
		}
		else { Disc(MidOf(Inner), 2.f, WithAlpha(Ink, A)); }
		return;
	}
	float Y = (R.Top + R.Bottom - Shown * LineTall) * 0.5f;
	for (int32 i = 0; i < Shown; ++i)
	{
		Fit(FSlateRect(Inner.Left + 3.f, Y, Inner.Right - 3.f, Y + LineTall), Lines[i], 13.f, WithAlpha(Ink, A), EGloamAlign::Centre, EGloamFace::Bold);
		Y += LineTall;
	}
}

bool FGloamGui::HasPicture(FName IconName) const
{
	return Ui && Ui->IconBrush(IconName) != nullptr;
}

void FGloamGui::SpellPicture(EGloamSpell Spell, const FSlateRect& R, float A)
{
	if (Spell == EGloamSpell::None) { return; }
	const FString Name = StaticEnum<EGloamSpell>()->GetNameStringByValue(static_cast<int64>(Spell));
	const FGloamSpellInfo& Row = GloamRules::Spell(Spell);
	Picture(FName(*(TEXT("T_Spell_") + Name)), Row.Name.ToString(), R, GloamElementColour(Row.Element), A);
}

void FGloamGui::SlipPicture(const FSlateRect& R, float A)
{
	using namespace GloamStyle;
	Picture(TEXT("T_Spell_Slipstep"), TEXT("Slipstep"), R, Amber, A);
}

void FGloamGui::ClassPicture(EGloamHeroClass Which, const FSlateRect& R, float A)
{
	Picture(GloamClassText::IconName(Which), GloamClassText::Word(Which), R, GloamStyle::Brass, A);
}

FString FGloamGui::StatWords(const FGloamAffix& Affix) const
{
	return (Reader < EGloamHeroClass::Count ? GloamRules::StatLineFor(Affix, Reader) : GloamRules::StatLine(Affix)).ToString();
}

void FGloamGui::Lock(const FVector2f& Middle, float Size, const FLinearColor& Colour)
{
	Arc(FVector2f(Middle.X, Middle.Y - Size * 0.10f), Size * 0.30f, -90.f, 180.f, Colour, FMath::Max(1.5f, Size * 0.12f));
	Rect(FSlateRect(Middle.X - Size * 0.42f, Middle.Y - Size * 0.10f, Middle.X + Size * 0.42f, Middle.Y + Size * 0.50f), Colour);
}

void FGloamGui::ItemCell(int32 Id, const FSlateRect& R, const FGloamItem& Item, const FString& EmptyLabel, float Hold)
{
	using namespace GloamStyle;
	if (Id != 0) { Hot(Id, R, Hold); }          // 0 is a picture only, part of something larger
	const bool bLit = Id != 0 && Is(Id);
	const float Side = R.Right - R.Left;
	if (!Item.IsValid())
	{
		Plate(R, bLit ? Lit : FLinearColor(0.010f, 0.013f, 0.017f), BrassDim, 0.f, 0, 1.5f);
		if (!EmptyLabel.IsEmpty()) { Fit(Grow(R, -6.f), EmptyLabel, 14.f, InkDim, EGloamAlign::Centre); }
	}
	else
	{
		const FLinearColor Tone = GloamRarityColour(Item.Rarity);
		const FLinearColor Fill(0.018f + Tone.R * 0.045f, 0.022f + Tone.G * 0.045f, 0.026f + Tone.B * 0.045f);
		// The frame shape tells the rarity as well as the colour does.
		const bool bNotch = Item.Rarity == EGloamRarity::Etched;
		const bool bPiece = Item.Rarity == EGloamRarity::Matched;
		Plate(R, bLit ? Lit : Fill, Tone, bNotch || bPiece ? Side * 0.18f : 0.f, bNotch ? CutTR : bPiece ? static_cast<uint8>(CutTL | CutBR) : 0, 2.f);
		// A piece with a story has a picture of its own.
		const FGloamStoryRow* Story = GloamForge::StoryOf(Item);
		const FName Tale = Story ? FName(*(TEXT("T_Icon_Story_") + Story->Id.ToString())) : FName();
		const FName Own = Story && HasPicture(Tale) ? Tale : FName(*(TEXT("T_Item_") + Item.Base.ToString()));
		// A new base shows the picture of an older one until it has its own.
		Picture(HasPicture(Own) ? Own : FName(*(TEXT("T_Item_") + GloamArsenal::IconBase(GloamErrands::LooksLike(GloamCommissions::LooksLike(Item.Base))).ToString())), GloamWidgetsLocal::BaseName(Item), Grow(R, -Side * 0.10f), Tone);
		if (Item.Rarity >= EGloamRarity::Gilded)
		{
			Plate(Grow(R, -5.f), WithAlpha(Tone, 0.f), WithAlpha(Tone, 0.75f), bPiece ? Side * 0.16f : 0.f, bPiece ? static_cast<uint8>(CutTL | CutBR) : 0, 1.5f);
		}
		if (GloamFinds::Tempered(Item))
		{
			const FVector2f Tip(R.Right-Side*.18f,R.Top+Side*.21f);
			const FVector2f Crest[]={Tip,Tip+FVector2f(-Side*.09f,-Side*.12f),Tip+FVector2f(Side*.09f,-Side*.12f)};
			Poly(Crest,Amber);
		}
		if (bPiece)
		{
			// Two linked rings: it belongs to others.
			const float Ring = Side * 0.075f;
			const FVector2f At(R.Left + Side * 0.24f, R.Top + Side * 0.13f);
			Rect(FSlateRect(At.X - Ring * 1.9f, At.Y - Ring * 1.4f, At.X + Ring * 1.9f, At.Y + Ring * 1.4f), FLinearColor(0.f, 0.f, 0.f, 0.72f));
			Arc(At - FVector2f(Ring * 0.65f, 0.f), Ring, 0.f, 360.f, Tone, 2.f);
			Arc(At + FVector2f(Ring * 0.65f, 0.f), Ring, 0.f, 360.f, Tone, 2.f);
		}
		if (Item.Rarity == EGloamRarity::Storied)
		{
			const FVector2f Corner[] = { FVector2f(R.Left, R.Top), FVector2f(R.Left + Side * 0.26f, R.Top), FVector2f(R.Left, R.Top + Side * 0.26f) };
			Poly(Corner, Tone);
		}
		if (Item.Rarity == EGloamRarity::Moonlit || Item.Rarity == EGloamRarity::Abyssal)
		{
			// Moonlit: a small diamond at the top. Abyssal: teeth in all four corners.
			const float Bite = Side * 0.2f;
			if (Item.Rarity == EGloamRarity::Moonlit)
			{
				const FVector2f At(R.Left + Side * 0.5f, R.Top + Side * 0.07f);
				const float Half = Side * 0.09f;
				const FVector2f Gem[] = { At - FVector2f(0.f, Half), At + FVector2f(Half, 0.f), At + FVector2f(0.f, Half), At - FVector2f(Half, 0.f) };
				Poly(Gem, Tone);
			}
			else
			{
				const FVector2f TopL[] = { FVector2f(R.Left, R.Top), FVector2f(R.Left + Bite, R.Top), FVector2f(R.Left, R.Top + Bite) };
				const FVector2f TopR[] = { FVector2f(R.Right - Bite, R.Top), FVector2f(R.Right, R.Top), FVector2f(R.Right, R.Top + Bite) };
				const FVector2f LowR[] = { FVector2f(R.Right, R.Bottom - Bite), FVector2f(R.Right, R.Bottom), FVector2f(R.Right - Bite, R.Bottom) };
				const FVector2f LowL[] = { FVector2f(R.Left, R.Bottom - Bite), FVector2f(R.Left + Bite, R.Bottom), FVector2f(R.Left, R.Bottom) };
				Poly(TopL, Tone);
				Poly(TopR, Tone);
				Poly(LowR, Tone);
				Poly(LowL, Tone);
			}
		}
		const FGloamItemBase* Row = GloamRules::FindBase(Item.Base);
		if (Row && Reader < EGloamHeroClass::Count && !Row->ForClass(Reader))
		{
			// Gear of another class: darker, with a picture of who may wear it.
			Rect(Grow(R, -2.f), FLinearColor(0.004f, 0.005f, 0.007f, 0.52f));
			const float Badged = FMath::Max(30.f, Side * 0.38f);
			const FSlateRect Mark = Box(R.Left + 3.f, R.Top + 3.f, Badged, Badged);
			Plate(Mark, FLinearColor(0.004f, 0.005f, 0.007f, 0.92f), Worse, Badged * 0.2f, CutBR, 1.5f);
			for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
			{
				if (!Row->ForClass(static_cast<EGloamHeroClass>(i))) { continue; }
				ClassPicture(static_cast<EGloamHeroClass>(i), Grow(Mark, -2.f));
				break;
			}
		}
		const FString Level = Item.Step > 0 ? FString::Printf(TEXT("%d +%d"), Item.ItemLevel, Item.Step) : FString::FromInt(Item.ItemLevel);
		if (GloamStarSigns::Mark(Item) != INDEX_NONE)
		{
			// Keep the rarity notch, lock, level, and unseen marker in their own corners.
			const FVector2f Centre(R.Right - Side * .13f, R.Top + Side * .49f);
			const float Rho = Side * .109f;
			Disc(Centre, Rho * 1.26f, WithAlpha(Night, .91f));
			for (int32 N = 0; N < 4; ++N)
			{
				const FVector2f Rays[] = { Around(Centre, Rho, N * 90.f), Around(Centre, Rho*.36f, N * 90.f + 45.f),
					Centre, Around(Centre, Rho*.36f, N * 90.f - 45.f) };
				Poly(Rays,FLinearColor(.44f,.82f,1.f));
			}
		}
		const FVector2f Dim = Measure(Level, 13.f, EGloamFace::Bold);
		Rect(FSlateRect(R.Right - Dim.X - 9.f, R.Bottom - Dim.Y - 3.f, R.Right - 3.f, R.Bottom - 3.f), FLinearColor(0.f, 0.f, 0.f, 0.72f));
		Text(R.Right - 6.f, R.Bottom - Dim.Y - 3.f, Level, 13.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
		if (Item.bLocked)
		{
			const float X = R.Left + 7.f;
			const float Y = R.Bottom - 20.f;
			Rect(FSlateRect(X - 3.f, Y - 11.f, X + 17.f, Y + 16.f), FLinearColor(0.f, 0.f, 0.f, 0.72f));
			Arc(FVector2f(X + 7.f, Y + 2.f), 5.f, -90.f, 180.f, Amber, 2.f);
			Rect(Box(X, Y + 2.f, 14.f, 11.f), Amber);
		}
		if (!Item.bSeen)
		{
			const FVector2f Mid(R.Right - 13.f, R.Top + 13.f);
			const FVector2f Gem[] = { Mid + FVector2f(0.f, -8.f), Mid + FVector2f(8.f, 0.f), Mid + FVector2f(0.f, 8.f), Mid + FVector2f(-8.f, 0.f) };
			Poly(Gem, WithAlpha(Amber, Pulse()));
		}
	}
	if (bLit)
	{
		if (HoldDone > 0.f) { SectorIn(R, 360.f * HoldDone, WithAlpha(Amber, 0.45f)); }
		FocusFrame(R, 6.f);
	}
}

namespace GloamCardLocal
{
	using namespace GloamStyle;

	// One row of an item card. The card is put together first and measured, and only then drawn: a long one is written smaller as a whole
	// instead of losing its last lines.
	struct FRow
	{
		enum class EWhat : uint8 { Words, Bullet, Rule, Gap, Set, Change };
		EWhat What = EWhat::Words;
		FString Left;
		FString Right;
		float Size = 18.f;                   // for a gap: how high it is
		FLinearColor Shade = Ink;
		EGloamFace Face = EGloamFace::Body;
	};

	struct FCard
	{
		TArray<FRow> Rows;
		void Words(const FString& Text, float Size, const FLinearColor& Shade, EGloamFace Face = EGloamFace::Body) { if (!Text.IsEmpty()) { Rows.Add({ FRow::EWhat::Words, Text, FString(), Size, Shade, Face }); } }
		void Bullet(const FString& Text, const FLinearColor& Shade) { Rows.Add({ FRow::EWhat::Bullet, Text, FString(), 18.f, Shade, EGloamFace::Body }); }
		void Gap(float High) { Rows.Add({ FRow::EWhat::Gap, FString(), FString(), High }); }
		void Rule() { Gap(8.f); Rows.Add({ FRow::EWhat::Rule }); Gap(8.f); }
	};

	float SizeOf(const FRow& Row, float Scale) { return FMath::Max(13.f, FMath::RoundToFloat(Row.Size * Scale)); }
	constexpr float BulletRoom = 18.f;

	float SetPieceStep(const FGloamGui& G, float Room, const FGloamSetInfo& Row)
	{
		const float Available = (Room - 12.f) * 0.5f - 18.f;
		for (const FName Base : Row.Pieces)
		{
			if (G.Measure(GloamWidgetsLocal::SetPieceName(Row.Id, Base), 14.f).X > Available) { return 42.f; }
		}
		return 26.f;
	}

	float SetHigh(const FGloamGui& G, float Room, const FGloamItem& Item)
	{
		const FGloamSetInfo* Row = GloamRules::FindSet(Item.Set);
		if (!Row) { return 0.f; }
		const auto High = [&G, Room](const FString& Text, int32 Most) { return FMath::Min(Most, G.Wrap(Text, 18.f, Room).Num()) * G.LineHigh(18.f); };
		float Sum = 36.f + FMath::DivideAndRoundUp(Row->Pieces.Num(), 2) * SetPieceStep(G, Room, *Row);
		FString Two;
		for (const FGloamAffix& One : Row->Two) { Two += (Two.IsEmpty() ? FString() : FString(TEXT(", "))) + G.StatWords(One); }
		if (!Two.IsEmpty()) { Sum += High(TEXT("Two: ") + Two, 2); }
		const FGloamSetRow* Named = GloamArmoury::FindSetRow(Row->Id);
		if (Named && !Named->TwoText.IsEmpty()) { Sum += High(TEXT("Two: ") + Named->TwoText.ToString(), 2); }
		Sum += High(TEXT("Four: ") + Row->Blurb.ToString(), 4) + 4.f;
		if (Named && !Named->SixText.IsEmpty()) { Sum += High(TEXT("Six: ") + Named->SixText.ToString(), 4) + 4.f; }
		return Sum;
	}

	float HighOf(const FGloamGui& G, const FRow& Row, float Scale, float Room, float SetRoom)
	{
		const float Size = SizeOf(Row, Scale);
		switch (Row.What)
		{
		case FRow::EWhat::Words:  return G.Wrap(Row.Left, Size, Room, Row.Face).Num() * G.LineHigh(Size);
		case FRow::EWhat::Bullet: return G.Wrap(Row.Left, Size, Room - BulletRoom, Row.Face).Num() * G.LineHigh(Size);
		case FRow::EWhat::Change: return G.LineHigh(Size);
		case FRow::EWhat::Gap:    return Row.Size * Scale;
		case FRow::EWhat::Set:    return SetRoom;
		default:                  return 2.f;
		}
	}
}

// From top to bottom in the order one asks: how rare is it, what is it, is it better than mine, what does it do, and last every number
// that would change.
void FGloamGui::ItemCard(const FSlateRect& R, const FGloamItem& Item, const UGloamHero* Hero, EGloamSlot Versus)
{
	using namespace GloamStyle;
	using namespace GloamWidgetsLocal;
	using GloamCardLocal::FRow;
	const FLinearColor Tone = Item.IsValid() ? GloamRarityColour(Item.Rarity) : BrassDim;
	Plate(R, GloamStyle::Plate, Item.IsValid() ? WithAlpha(Tone, 0.8f) : BrassDim, 18.f, CutTL | CutBR);
	const float X = R.Left + 24.f;
	const float Room = R.Right - R.Left - 48.f;
	const float Floor = R.Bottom - 18.f;
	if (!Item.IsValid())
	{
		Para(X, R.Top + 20.f, Room, TEXT("This place is empty. Whatever you pick up on the way goes into your satchel."), 18.f, InkDim);
		return;
	}

	// How rare it is: a band in its color with the word on it, so that the word does not hang on seeing the color.
	const FSlateRect Top(R.Left + 3.f, R.Top + 3.f, R.Right - 3.f, R.Top + 41.f);
	const FVector2f Shape[] = { FVector2f(Top.Left + 17.f, Top.Top), FVector2f(Top.Right, Top.Top), FVector2f(Top.Right, Top.Bottom), FVector2f(Top.Left, Top.Bottom), FVector2f(Top.Left, Top.Top + 17.f) };
	Poly(Shape, FLinearColor(Tone.R * 0.22f, Tone.G * 0.22f, Tone.B * 0.22f, 1.f));
	Rect(FSlateRect(Top.Left, Top.Bottom - 2.f, Top.Right, Top.Bottom), Tone);
	Fit(FSlateRect(X, Top.Top, X + Room * 0.55f, Top.Bottom - 2.f), GloamRules::RarityName(Item.Rarity).ToString().ToUpper(), 19.f, Tone, EGloamAlign::Left, EGloamFace::Bold);
	Fit(FSlateRect(X + Room * 0.57f, Top.Top, X + Room, Top.Bottom - 2.f), Item.bLocked ? FString::Printf(TEXT("level %d, locked"), Item.ItemLevel) : FString::Printf(TEXT("level %d"), Item.ItemLevel), 18.f, Item.bLocked ? Amber : Ink, EGloamAlign::Right);

	float Y = R.Top + 52.f;
	const FGloamItemBase* Row = GloamRules::FindBase(Item.Base);
	Y += Para(X, Y, Room, ItemName(Item), 25.f, Tone, 2, EGloamFace::Bold);
	if (GloamFinds::Tempered(Item))
	{
		const TCHAR* Effect=Row && Row->Slot==EGloamSlot::Weapon ? TEXT("base damage") : TEXT("base defence");
		Y+=Para(X,Y,Room,FString::Printf(TEXT("Tempered   +%d%% %s"),GloamFinds::TemperPercent,Effect),17.f,Amber,2,EGloamFace::Bold);
	}
	if (const FString Kind = Row ? Row->Name.ToString() : Item.Base.ToString(); Kind != ItemName(Item)) { Y += Para(X, Y, Room, Kind, 18.f, InkDim, 2); }
	const bool bFits = !Row || Reader >= EGloamHeroClass::Count || Row->ForClass(Reader);
	if (const FString Only = Row ? GloamClassText::OnlyFor(Row->ClassMask) : FString(); !Only.IsEmpty())
	{
		const FString Restriction = !bFits ? TEXT("Cannot equip. ") + Only :
			Only.StartsWith(TEXT("Fits ")) && Reader < EGloamHeroClass::Count ? Only + TEXT(", including ") + GloamClassText::Word(Reader) : Only;
		Y += Para(X, Y, Room, Restriction, 18.f, bFits ? InkDim : Coral, 3);
	}
	Y += 8.f;

	// Better or worse than what is worn, in one line and two numbers: how hard this hero hits, and how much they can take.
	const bool bCompares = Hero && bFits && Versus != EGloamSlot::None;
	const FGloamSheet Worn = bCompares ? Hero->Preview(Item, Versus) : FGloamSheet();
	if (bCompares)
	{
		const FGloamSheet& Is = Hero->Sheet();
		const auto Share = [](float Before, float After)
		{
			const float Change = After / FMath::Max(0.01f, Before) - 1.f;
			return FMath::Abs(Change) < 0.0005f ? 0.f : Change;
		};
		const float Hits = Share(Is.DamagePerSecond, Worn.DamagePerSecond);
		const float Takes = Share(Is.Toughness, Worn.Toughness);
		const bool bUp = Hits > 0.f || Takes > 0.f;
		const bool bDown = Hits < 0.f || Takes < 0.f;
		const FGloamItem& Old = Hero->Worn(Versus);
		const TCHAR* const Says = bUp && bDown ? (Hits > 0.f ? TEXT("Hits harder, but you can take less") : TEXT("You can take more, but it hits less hard"))
			: bUp ? (Old.IsValid() ? TEXT("Better than what you wear") : TEXT("Better: you wear nothing there")) : bDown ? TEXT("Worse than what you wear") : TEXT("As strong as what you wear");
		const FLinearColor Shade = bUp && bDown ? Amber : bUp ? Teal : bDown ? Worse : InkDim;
		const FSlateRect Seat(R.Left + 12.f, Y, R.Right - 12.f, Y + 104.f);
		Rect(Seat, FLinearColor(Shade.R * 0.14f, Shade.G * 0.14f, Shade.B * 0.14f, 1.f));
		Rect(FSlateRect(Seat.Left, Seat.Top, Seat.Left + 4.f, Seat.Bottom), Shade);
		Fit(FSlateRect(X, Y + 4.f, X + Room, Y + 36.f), Says, 20.f, Shade, EGloamAlign::Left, EGloamFace::Bold);
		const auto Sum = [&](float At, const TCHAR* Name, float After, float Change)
		{
			const FLinearColor Mark = Change == 0.f ? InkDim : Change > 0.f ? Teal : Worse;
			if (Change != 0.f)
			{
				const FVector2f Mid(X + 9.f, At + 16.f);
				const float Up = Change > 0.f ? 1.f : -1.f;
				const FVector2f Arrow[] = { Mid + FVector2f(0.f, -8.f * Up), Mid + FVector2f(8.f, 6.f * Up), Mid + FVector2f(-8.f, 6.f * Up) };
				Poly(Arrow, Mark);
			}
			Fit(FSlateRect(X + 26.f, At, X + Room * 0.50f, At + 32.f), Name, 19.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
			Fit(FSlateRect(X + Room * 0.51f, At, X + Room, At + 32.f), Change == 0.f ? Short(After) : Short(After) + TEXT(", ") + SignedPercent(Change, 1),
				19.f, Mark, EGloamAlign::Right, EGloamFace::Bold);
		};
		Sum(Y + 36.f, TEXT("Damage"), Worn.DamagePerSecond, Hits);
		Sum(Y + 68.f, TEXT("Toughness"), Worn.Toughness, Takes);
		Y = Seat.Bottom + 10.f;
	}
	else { Rule(X, Y, Room); Y += 12.f; }

	// What it does.
	GloamCardLocal::FCard Card;
	if (const FGloamKindRow* Weapon = GloamArmoury::Kind(Item.Base))
	{
		Card.Words(FString(TEXT("Basic    ")) + GloamWeaponMatch::Guide(Weapon->Hurt), 17.f, Teal);
	}
	int32 Points = 0;
	const int32 Sign = GloamStarSigns::Mark(Item, &Points);
	if (Sign != INDEX_NONE)
	{
		bool bWearing = false;
		if (Hero)
		{
			for (const auto& Piece : Hero->Data().Worn) { if (Piece.Value.Id == Item.Id) { bWearing = true; break; } }
		}
		const bool bPair = Hero && (bWearing || bCompares) && GloamStarSigns::PairedAfter(Hero->Data(), Item, Versus);
		const FString Title = FString::Printf(TEXT("%s star    %s"), GloamStarSigns::Sign(Sign).Name, *StatWords(GloamStarSigns::Base(Sign, Points)));
		Card.Words(Title, 18.f, FLinearColor(.44f,.82f,1.f), EGloamFace::Bold);
		const TCHAR* How = bPair ? bCompares ? TEXT("Pair on equip") : TEXT("Pair active") : TEXT("Two alike");
		Card.Words(FString(How) + TEXT("    ") + StatWords(GloamStarSigns::Pair(Sign)), 17.f, bPair ? Teal : Ink);
		Card.Gap(4.f);
	}
	if (bCompares)
	{
		const FGloamItem& Old = Hero->Worn(Versus);
		const int32 OldSign = GloamStarSigns::Mark(Old);
		if (OldSign != INDEX_NONE && OldSign != Sign)
		{
			int32 Same = 0;
			for (const auto& Piece : Hero->Data().Worn) { Same += GloamStarSigns::Mark(Piece.Value) == OldSign ? 1 : 0; }
			if (Same == 2)
			{
				Card.Words(FString::Printf(TEXT("Loses %s pair    %s"), GloamStarSigns::Sign(OldSign).Name,
					*StatWords(GloamStarSigns::Pair(OldSign))), 17.f, Coral);
				Card.Gap(4.f);
			}
		}
	}
	for (const FGloamAffix& One : GloamRules::BaseStats(Item)) { Card.Words(StatWords(One), 19.f, Ink, EGloamFace::Bold); }
	Card.Words(GloamArsenal::TraitText(Item.Base).ToString(), 17.f, Brass);
	if (GloamFamilies::IsOn()) { Card.Words(GloamFamilies::Blurb(Item.Base).ToString(), 17.f, Brass); }
	Card.Gap(4.f);
	for (const FGloamAffix& One : GloamCraft::Lines(Item)) { Card.Bullet(StatWords(One), Tone); }
	for (const EGloamPower Power : { Item.Power, Item.LentPower })      // its own, and what an improvement lends it
	{
		if (GloamCraft::PowerShare(Item, Power) <= 0.f) { continue; }
		Card.Gap(8.f);
		Card.Words(GloamCraft::PowerTitle(Item, Power).ToString(), 20.f, Tone, EGloamFace::Bold);
		Card.Words(GloamRules::PowerBlurb(Power).ToString(), 18.f, Ink);
	}
	for (const GloamForge::FLine& Line : GloamForge::Card(Item))
	{
		using ELook = GloamForge::FLine::ELook;
		const FLinearColor Shade = Line.Look == ELook::Title || Line.Look == ELook::Done ? Amber : Line.Look == ELook::Price ? Coral : Line.Look == ELook::Way ? InkDim : Ink;
		Card.Words(Line.Text.ToString(), Line.Look == ELook::Title ? 18.f : 17.f, Shade, Line.Look == ELook::Title ? EGloamFace::Bold : EGloamFace::Body);
		Card.Gap(3.f);
	}
	if (Hero && GloamForge::VoicesIn(Item) > 0)                         // worn, but others of its sort have the word
	{
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero->Data().Worn)
		{
			if (Pair.Value.Id != Item.Id) { continue; }
			const GloamForge::FVoice Voice = GloamForge::VoiceOf(Hero->Data(), Pair.Key);
			if (Voice.Works < Voice.Has) { Card.Words(TEXT("Part of this waits while others speak. The forge bench chooses."), 17.f, Coral); }
			break;
		}
	}
	const float SetRoom = Item.Set.IsNone() ? 0.f : GloamCardLocal::SetHigh(*this, Room, Item);
	if (SetRoom > 0.f)
	{
		Card.Gap(8.f);
		Card.Rows.Add({ FRow::EWhat::Set });
		if (GloamCraft::SetCount(Item) > 1) { Card.Words(TEXT("Counts as two pieces"), 18.f, Tone); }
	}
	const int32 Needed = Card.Rows.Num();
	int32 Moves = 0;
	if (bCompares)
	{
		const FGloamItem& Old = Hero->Worn(Versus);
		const TArray<FChange> Changes = Compare(Hero->Sheet(), Worn, Hero->HeroClass());
		Moves = Changes.Num();
		if (Moves > 0)
		{
			Card.Rule();
			Card.Words(Old.IsValid() ? TEXT("Instead of ") + ItemName(Old) : FString(TEXT("In the empty place")), 17.f, InkDim);
			for (const FChange& One : Changes) { Card.Rows.Add({ FRow::EWhat::Change, One.Name, One.Value, 18.f, One.bGood ? Teal : Worse }); }
		}
	}

	// As large as it fits. The numbers at the end are the only thing that may be left out, and then the card says how many.
	TArray<float, TInlineAllocator<48>> Heights;           // of each row, measured once for each size
	const auto Tall = [&](float Size)
	{
		float Sum = 0.f;
		Heights.Reset();
		for (const FRow& One : Card.Rows) { Sum += Heights.Add_GetRef(GloamCardLocal::HighOf(*this, One, Size, Room, SetRoom)); }
		return Sum;
	};
	float Grade = 1.f;
	float Whole = Tall(Grade);
	while (Grade > 0.73f && Whole > Floor - Y) { Grade -= 0.06f; Whole = Tall(Grade); }
	int32 Num = Card.Rows.Num();
	int32 Left = 0;
	if (Moves > 0 && Whole > Floor - Y)
	{
		const float More = LineHigh(15.f);
		while (Num > Needed && Whole + More > Floor - Y) { Whole -= Heights[--Num]; }
		Left = Moves - FMath::Max(0, Num - (Card.Rows.Num() - Moves));
		if (Left == Moves) { Num = Needed; }
	}
	for (int32 i = 0; i < Num; ++i)
	{
		const FRow& One = Card.Rows[i];
		const float Size = GloamCardLocal::SizeOf(One, Grade);
		const float Deep = Heights[i];
		if (Y + Deep > Floor + 14.f && One.What != FRow::EWhat::Gap) { GloamWords::Cut(ItemName(Item) + TEXT(": ") + One.Left, FString()); break; }
		switch (One.What)
		{
		case FRow::EWhat::Words: Para(X, Y, Room, One.Left, Size, One.Shade, 0, One.Face); break;
		case FRow::EWhat::Bullet:
			Disc(FVector2f(X + 5.f, Y + LineHigh(Size) * 0.5f), 3.5f, Tone);
			Para(X + GloamCardLocal::BulletRoom, Y, Room - GloamCardLocal::BulletRoom, One.Left, Size, One.Shade, 0, One.Face);
			break;
		case FRow::EWhat::Rule: Rule(X, Y, Room); break;
		case FRow::EWhat::Set: SetLines(X, Y, Room, Item, Hero); break;
		case FRow::EWhat::Change:
			Fit(FSlateRect(X, Y, X + Room * 0.64f, Y + Deep), One.Left, Size, Ink);
			Fit(FSlateRect(X + Room * 0.66f, Y, X + Room, Y + Deep), One.Right, Size, One.Shade, EGloamAlign::Right, EGloamFace::Bold);
			break;
		default: break;
		}
		Y += Deep;
	}
	if (Left > 0) { Fit(FSlateRect(X, Y, X + Room, Y + LineHigh(15.f)), Left == 1 ? FString(TEXT("and one more number changes")) : FString::Printf(TEXT("and %d more numbers change"), Left), 15.f, InkDim); }
}

// On a narrow card the most even word break keeps both lines comfortably legible.
void FGloamGui::Caption(const FSlateRect& R, const FString& Words, float Size, const FLinearColor& Colour, EGloamAlign Align)
{
	const float Width = R.Right - R.Left;
	if (R.Bottom - R.Top > 35.f && Measure(Words, Size).X > Width)
	{
		int32 Split = INDEX_NONE;
		float Longest = TNumericLimits<float>::Max();
		for (int32 i = 1; i + 1 < Words.Len(); ++i)
		{
			if (Words[i] != TEXT(' ')) { continue; }
			const float Span = FMath::Max(Measure(Words.Left(i), Size).X, Measure(Words.Mid(i + 1), Size).X);
			if (Span < Longest) { Longest = Span; Split = i; }
		}
		if (Split != INDEX_NONE)
		{
			const float Middle = (R.Top + R.Bottom) * .5f;
			Fit(FSlateRect(R.Left, R.Top, R.Right, Middle), Words.Left(Split), Size, Colour, Align);
			Fit(FSlateRect(R.Left, Middle, R.Right, R.Bottom), Words.Mid(Split + 1), Size, Colour, Align);
			return;
		}
	}
	Fit(R, Words, Size, Colour, Align);
}

float FGloamGui::SetLines(float X, float Y, float Room, const FGloamItem& Item, const UGloamHero* Hero)
{
	using namespace GloamStyle;
	const FGloamSetInfo* Row = GloamRules::FindSet(Item.Set);
	if (!Row) { return 0.f; }
	const float Start = Y;
	const FLinearColor Tone = GloamRarityColour(EGloamRarity::Matched);
	const int32 Have = Hero ? GloamRules::PiecesWorn(Hero->Data(), Item.Set) : 0;
	const FString Count = Hero ? FString::Printf(TEXT("%d of %d worn"), Have, Row->Pieces.Num()) : FString();
	Fit(FSlateRect(X, Y, X + Room - 112.f, Y + 30.f), Row->Name.ToString(), 20.f, Tone, EGloamAlign::Left, EGloamFace::Bold);
	Fit(FSlateRect(X + Room - 108.f, Y, X + Room, Y + 30.f), Count, 18.f, Have > 0 ? Tone : InkDim, EGloamAlign::Right);
	Y += 32.f;
	// The pieces in two columns. What is worn is lit, and so is the one on this card.
	const float Half = (Room - 12.f) * 0.5f;
	const float Step = GloamCardLocal::SetPieceStep(*this, Room, *Row);
	for (int32 i = 0; i < Row->Pieces.Num(); ++i)
	{
		bool bWorn = false;
		if (Hero)
		{
			for (const TPair<EGloamSlot, FGloamItem>& One : Hero->Data().Worn) { bWorn |= One.Value.Base == Row->Pieces[i] && One.Value.Set == Item.Set; }
		}
		const float Px = X + (i % 2) * (Half + 12.f);
		const float Py = Y + (i / 2) * Step;
		const bool bThis = Row->Pieces[i] == Item.Base;
		if (bWorn) { Disc(FVector2f(Px + 6.f, Py + 0.5f * Step), 5.f, Tone); }
		else { Arc(FVector2f(Px + 6.f, Py + 0.5f * Step), 4.5f, 0.f, 360.f, bThis ? Tone : InkDim, 1.5f); }
		Caption(FSlateRect(Px + 18.f, Py, Px + Half, Py + Step), GloamWidgetsLocal::SetPieceName(Row->Id, Row->Pieces[i]), Step > 30.f ? 15.f : 17.f, bWorn || bThis ? Ink : InkDim, EGloamAlign::Left);
	}
	Y += FMath::DivideAndRoundUp(Row->Pieces.Num(), 2) * Step + 4.f;
	FString Two;
	for (const FGloamAffix& One : Row->Two) { Two += (Two.IsEmpty() ? FString() : FString(TEXT(", "))) + StatWords(One); }
	if (!Two.IsEmpty()) { Y += Para(X, Y, Room, TEXT("Two: ") + Two, 18.f, Have >= 2 ? Tone : InkDim, 2); }
	const FGloamSetRow* Named = GloamArmoury::FindSetRow(Row->Id);
	if (Named && !Named->TwoText.IsEmpty()) { Y += Para(X, Y, Room, TEXT("Two: ") + Named->TwoText.ToString(), 18.f, Have >= 2 ? Tone : InkDim, 2); }
	Y += Para(X, Y, Room, (Named ? TEXT("Four: ") : TEXT("All: ")) + Row->Blurb.ToString(), 18.f, Have >= (Named ? 4 : Row->Pieces.Num()) ? Tone : InkDim, 4) + 4.f;
	if (Named && !Named->SixText.IsEmpty()) { Y += Para(X, Y, Room, TEXT("Six: ") + Named->SixText.ToString(), 18.f, Have >= 6 ? Tone : InkDim, 4) + 4.f; }
	return Y - Start;
}

void FGloamGui::ItemLines(const FSlateRect& R, const FGloamItem& Item, bool bWithName)
{
	using namespace GloamStyle;
	if (!Item.IsValid()) { return; }
	const FLinearColor Tone = GloamRarityColour(Item.Rarity);
	if (bWithName) { Fit(FSlateRect(R.Left, R.Top, R.Right, R.Top + 34.f), GloamWidgetsLocal::ItemName(Item), 21.f, Tone, EGloamAlign::Left, EGloamFace::Bold); }
	TArray<FString> Lines;
	for (const FGloamAffix& One : GloamRules::BaseStats(Item)) { Lines.Add(StatWords(One)); }
	for (const FGloamAffix& One : GloamCraft::Lines(Item)) { Lines.Add(StatWords(One)); }
	for (const EGloamPower Power : { Item.Power, Item.LentPower })
	{
		if (GloamCraft::PowerShare(Item, Power) > 0.f) { Lines.Add(GloamCraft::PowerTitle(Item, Power).ToString()); }
	}
	const float Half = (R.Right - R.Left - 24.f) * 0.5f;
	float Size = 18.f;                                         // one size for all of them, so that the longest is whole
	for (const FString& One : Lines) { while (Size > 14.f && Measure(One, Size).X > Half) { Size -= 1.f; } }
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		const float X = R.Left + (i % 2) * (Half + 24.f);
		const float Y = R.Top + (bWithName ? 42.f : 0.f) + (i / 2) * 28.f;
		if (Y + 28.f > R.Bottom) { break; }
		Fit(Box(X, Y, Half, 28.f), Lines[i], Size, Ink);
	}
}

// Our emblem: a hooded lamp with a ring of gear teeth above it.
void FGloamGui::Lantern(const FVector2f& Middle, float Tall, const FLinearColor& Light, float Glow)
{
	using namespace GloamStyle;
	const float U = Tall / 10.f;
	const float X = Middle.X;
	const float Y = Middle.Y;
	for (int32 i = 6; i > 0; --i) { Disc(FVector2f(X, Y + U), U * 1.4f * i, WithAlpha(Light, 0.030f * Glow)); }
	const FVector2f Glass[] = { FVector2f(X - U * 1.6f, Y - U * 1.4f), FVector2f(X + U * 1.6f, Y - U * 1.4f), FVector2f(X + U * 2.3f, Y + U * 1.2f),
		FVector2f(X + U * 1.7f, Y + U * 3.4f), FVector2f(X - U * 1.7f, Y + U * 3.4f), FVector2f(X - U * 2.3f, Y + U * 1.2f) };
	Poly(Glass, WithAlpha(Light, 0.16f + 0.20f * Glow));
	const FVector2f Flame[] = { FVector2f(X, Y - U * 0.5f), FVector2f(X + U * 0.7f, Y + U * 1.3f), FVector2f(X, Y + U * 2.5f), FVector2f(X - U * 0.7f, Y + U * 1.3f) };
	Poly(Flame, WithAlpha(Light, 0.55f + 0.45f * Glow));
	const FVector2f Cap[] = { FVector2f(X - U * 0.8f, Y - U * 2.8f), FVector2f(X + U * 0.8f, Y - U * 2.8f), FVector2f(X + U * 2.1f, Y - U * 1.4f), FVector2f(X - U * 2.1f, Y - U * 1.4f) };
	Poly(Cap, Brass);
	Rect(FSlateRect(X - U * 2.f, Y + U * 3.4f, X + U * 2.f, Y + U * 4.2f), Brass);
	TArray<FVector2f> Outline(Glass, UE_ARRAY_COUNT(Glass));
	Path(MoveTemp(Outline), Brass, U * 0.22f, true);
	Line(FVector2f(X, Y - U * 1.4f), FVector2f(X, Y + U * 3.4f), WithAlpha(Brass, 0.5f), U * 0.12f);
	Arc(FVector2f(X, Y - U * 3.7f), U * 0.95f, 0.f, 360.f, Brass, U * 0.24f);
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector2f Hub(X, Y - U * 3.7f);
		Line(Around(Hub, U * 0.95f, i * 45.f), Around(Hub, U * 1.35f, i * 45.f), Brass, U * 0.30f);
	}
}

// ---------------------------------------------------------------- Page base

UGloamUi* FGloamPage::Ui() const { return UGloamUi::Get(Host); }
UGloamGameInstance* FGloamPage::Game() const { return UGloamGameInstance::Get(Host); }
UGloamHero* FGloamPage::Hero() const { return UGloamGameInstance::HeroOf(Host); }
AGloamGameMode* FGloamPage::Mode() const { return AGloamGameMode::Get(Host); }
int32 FGloamPage::FocusNow() const { return Host ? Host->GetFocusId() : 0; }
void FGloamPage::SetFocus(int32 Id) { if (Host) { Host->SetFocusId(Id, true); } }
void FGloamPage::Cue(EGloamCue Which) const { if (Host) { Host->Cue(Which); } }

void FGloamPage::Deny(const FString& Why) const
{
	Cue(EGloamCue::Denied);
	if (!Why.IsEmpty()) { Say(Why, GloamStyle::Ink); }
}

void FGloamPage::Say(const FString& Line, const FLinearColor& Colour) const
{
	if (UGloamUi* Screens = Ui()) { Screens->Toast(FText::FromString(Line), Colour); }
}

void FGloamPage::Ask(const FString& Title, const FString& Body, TArray<FGloamChoice> Choices)
{
	if (!Host || Choices.Num() == 0) { return; }
	TUniquePtr<FGloamQuestion> Q = MakeUnique<FGloamQuestion>();
	Q->Title = Title;
	Q->Body = Body;
	Q->Choices = MoveTemp(Choices);
	Host->Ask(MoveTemp(Q));
}

void FGloamPage::Back()
{
	UGloamUi* Screens = Ui();
	if (!Screens) { return; }
	Screens->OpenScreen(GloamPages4::ReturnsTo(From, Screen) ? From : EGloamScreen::None);
}

TSharedPtr<FGloamPage> MakeGloamPage(EGloamScreen Screen)
{
	TSharedPtr<FGloamPage> Fresh = MakeGloamMenuPage(Screen);
	if (!Fresh) { Fresh = MakeGloamHeroPage(Screen); }
	if (!Fresh) { Fresh = MakeGloamLensPage(Screen); }
	if (!Fresh) { Fresh = MakeGloamMooringPage(Screen); }
	if (!Fresh) { Fresh = MakeGloamPage4(Screen); }
	return Fresh;
}

// ---------------------------------------------------------------- Host widget

UGloamHost::UGloamHost(const FObjectInitializer& Init)
	: Super(Init)
{
	SetIsFocusable(true);
}

void UGloamHost::Show(EGloamScreen Screen, EGloamScreen Before)
{
	using GloamPages4::IsTab;
	const TSharedPtr<FGloamPage> Old = Page;
	EGloamScreen From = Before;
	if (Old)
	{
		Remembered.Add(Old->Screen, FocusId);
		if (Old->Screen == Screen || (IsTab(Old->Screen) && IsTab(Screen))) { From = Old->From; }
		Old->Closing();
	}
	Page.Reset();
	ResetInput();
	Hots.Reset();
	FocusId = 0;
	if (Screen == EGloamScreen::None) { return; }

	// Tab positions belong to the hero who left them. In particular, a new
	// hero should never inherit a refund, drop or salvage selection.
	const UGloamHero* Current = UGloamGameInstance::HeroOf(this);
	const FGuid OwnerId = Current ? Current->Data().Id : FGuid();
	if (RememberedHero != OwnerId)
	{
		RememberedHero = OwnerId;
		Remembered.Reset();
	}

	const TSharedPtr<FGloamPage> Fresh = MakeGloamPage(Screen);
	if (!Fresh) { return; }
	Fresh->Host = this;
	Fresh->Screen = Screen;
	Fresh->From = From;
	Page = Fresh;
	OpenedAt = FPlatformTime::Seconds();
	bRises = Before == EGloamScreen::None && !Old;
	Fresh->Opened();
	if (Page != Fresh) { return; }              // Opened may move on to another screen

	FocusId = Fresh->FirstFocus();
	const bool bKeepPlace = IsTab(Screen) || Screen == EGloamScreen::Bench || Screen == EGloamScreen::Stash
		|| (Before != EGloamScreen::None && (Screen == EGloamScreen::Title || Screen == EGloamScreen::Pause));
	if (const int32* Place = Remembered.Find(Screen); Place && bKeepPlace && Fresh->KeepsPlace() && *Place > 0 && *Place < GloamHotId::PromptBase) { FocusId = *Place; }
	Fresh->Focused(FocusId, true);
}

void UGloamHost::ResetInput()
{
	Armed.Reset();
	PressedId = 0;
	bPressedByMouse = false;
	HoverId = 0;
	EndHold();
	KeyDir = EGloamKey::None;
	StickDir = EGloamKey::None;
	LeftStick = FVector2f::ZeroVector;
	RightY = 0.f;
}

bool UGloamHost::Guarded() const
{
	return !Page || FPlatformTime::Seconds() - OpenedAt < Page->Guard();
}

void UGloamHost::Cue(EGloamCue Which) const
{
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(Which); }
}

void UGloamHost::DeviceChanged(bool bNowPad)
{
	bPad = bNowPad;
	HoverId = 0;
}

const FGloamHot* UGloamHost::FindHot(int32 Id) const
{
	return Hots.FindByPredicate([Id](const FGloamHot& One) { return One.Id == Id; });
}

const FGloamHot* UGloamHost::HotAt(const FVector2f& At) const
{
	for (int32 i = Hots.Num() - 1; i >= 0; --i)
	{
		const FSlateRect& R = Hots[i].Seen;
		if (At.X >= R.Left && At.X < R.Right && At.Y >= R.Top && At.Y < R.Bottom) { return &Hots[i]; }
	}
	return nullptr;
}

void UGloamHost::SetFocusId(int32 Id, bool bByPad, bool bQuiet)
{
	if (Id == FocusId || Id == 0) { return; }
	FocusId = Id;
	if (HoldKey != EGloamKey::None && HoldId != Id) { EndHold(); }
	if (!bQuiet) { Cue(EGloamCue::UiMove); }
	const TSharedPtr<FGloamPage> Held = Page;
	if (Held && !Held->Question) { Held->Focused(Id, bByPad); }
}

// The page shows something else now. Boxes of the last frame no longer count, so the highlight cannot jump to one of them.
void UGloamHost::Turned(int32 Id)
{
	EndHold();
	PressedId = 0;
	HoverId = 0;
	Hots.Reset();
	FocusBox = FSlateRect();
	FocusId = Id;
	if (const TSharedPtr<FGloamPage> Held = Page) { Held->Focused(Id, true); }
}

void UGloamHost::Ask(TUniquePtr<FGloamQuestion> Question)
{
	if (!Page) { return; }
	EndHold();
	PressedId = 0;
	Question->FocusBefore = Page->Question ? Page->Question->FocusBefore : FocusId;
	Page->Question = MoveTemp(Question);
	Hots.Reset();
	FocusId = GloamHotId::ChoiceBase;
}

void UGloamHost::Move(EGloamKey Direction)
{
	const TSharedPtr<FGloamPage> Held = Page;
	if (!Held) { return; }
	if (!Held->Question && Held->Steer(FocusId, Direction)) { return; }
	const int32 Next = GloamNav::Pick(Hots, FocusBox, FocusId, Direction);
	if (Next != 0) { SetFocusId(Next, true); }
}

void UGloamHost::DoAccept(int32 Id, bool bByPad)
{
	const TSharedPtr<FGloamPage> Held = Page;     // the call may replace the page
	if (!Held) { return; }
	if (Id >= GloamHotId::ChoiceBase)
	{
		const int32 Index = Id - GloamHotId::ChoiceBase;
		if (!Held->Question || !Held->Question->Choices.IsValidIndex(Index)) { return; }
		TUniquePtr<FGloamQuestion> Q = MoveTemp(Held->Question);
		Hots.Reset();
		FocusId = Q->FocusBefore;
		Cue(EGloamCue::UiAccept);
		if (Q->Choices[Index].Do) { Q->Choices[Index].Do(); }
		return;
	}
	if (Id >= GloamHotId::PromptBase && Id < GloamHotId::TabBase)
	{
		DoKey(static_cast<EGloamKey>(Id - GloamHotId::PromptBase));
		return;
	}
	if (Id != 0 && !UGloamErrandPage::TookTab(*Held, Id)) { Held->Accept(Id, bByPad); }
}

void UGloamHost::DoKey(EGloamKey Key)
{
	const TSharedPtr<FGloamPage> Held = Page;
	if (!Held) { return; }
	if (Held->Question)
	{
		if (Key == EGloamKey::Back || Key == EGloamKey::Start)
		{
			FocusId = Held->Question->FocusBefore;
			Held->Question.Reset();
			Hots.Reset();
			Cue(EGloamCue::UiBack);
		}
		return;
	}
	switch (Key)
	{
	case EGloamKey::Back:
		Cue(EGloamCue::UiBack);
		Held->Back();
		break;
	case EGloamKey::Start:
		Cue(EGloamCue::UiBack);
		Held->StartKey();
		break;
	default:
		if (!UGloamErrandPage::TookKey(*Held, Key)) { Held->Press(Key); }
		break;
	}
}

void UGloamHost::BeginHold(EGloamKey Key, int32 Id, float Seconds)
{
	HoldKey = Key;
	HoldId = Id;
	HoldNeed = FMath::Max(0.05f, Seconds);
	HoldFrom = FPlatformTime::Seconds();
}

void UGloamHost::EndHold()
{
	HoldKey = EGloamKey::None;
	HoldId = 0;
}

void UGloamHost::Step(float DeltaTime)
{
	const TSharedPtr<FGloamPage> Held = Page;
	if (!Held) { return; }
	const double Now = FPlatformTime::Seconds();

	// The highlight must sit on something that is really there. The boxes come from the last frame drawn.
	if (Hots.Num() > 0)
	{
		const FGloamHot* Here = FindHot(FocusId);
		if (!Here || Here->bPointerOnly)
		{
			int32 Next = 0;
			float Nearest = TNumericLimits<float>::Max();
			const bool bHadBox = FocusBox.Right > FocusBox.Left;
			for (const FGloamHot& One : Hots)
			{
				if (One.bPointerOnly) { continue; }
				const float Far = bHadBox ? FVector2f::DistSquared(GloamStyle::MidOf(One.Box), GloamStyle::MidOf(FocusBox)) : (Next == 0 ? 0.f : 1.f);
				if (Far < Nearest) { Nearest = Far; Next = One.Id; }
			}
			const int32 First = Held->Question ? 0 : Held->FirstFocus();
			if (!bHadBox && First != 0 && FindHot(First)) { Next = First; }
			SetFocusId(Next, true, true);
		}
	}

	// Direction keys and the left stick share one repeat clock.
	const float Enter = 0.55f;
	const float Leave = 0.35f;
	EGloamKey Stick = StickDir;
	const float AbsX = FMath::Abs(LeftStick.X);
	const float AbsY = FMath::Abs(LeftStick.Y);
	if (FMath::Max(AbsX, AbsY) < Leave) { Stick = EGloamKey::None; }
	else if (FMath::Max(AbsX, AbsY) > Enter)
	{
		// A clear lead is needed to change axis, so a stick near a diagonal does not flicker.
		const bool bWasAcross = StickDir == EGloamKey::Left || StickDir == EGloamKey::Right;
		const bool bAcross = bWasAcross ? AbsX > AbsY * 0.7f : AbsX > AbsY * 1.3f;
		Stick = bAcross ? (LeftStick.X > 0.f ? EGloamKey::Right : EGloamKey::Left) : (LeftStick.Y > 0.f ? EGloamKey::Up : EGloamKey::Down);
	}
	if (Stick != StickDir)
	{
		StickDir = Stick;
		if (StickDir != EGloamKey::None && KeyDir == EGloamKey::None)
		{
			NextRepeat = Now + GloamWidgetsLocal::FirstRepeat;
			Move(StickDir);
		}
	}
	const EGloamKey Direction = KeyDir != EGloamKey::None ? KeyDir : StickDir;
	if (Direction != EGloamKey::None && Now >= NextRepeat)
	{
		NextRepeat = Now + GloamWidgetsLocal::NextRepeats;
		Move(Direction);
	}

	if (FMath::Abs(RightY) > 0.25f && !Held->Question) { Held->Scroll(-RightY * 1100.f * DeltaTime); }

	if (HoldKey != EGloamKey::None && Now - HoldFrom >= HoldNeed)
	{
		const EGloamKey Key = HoldKey;
		const int32 Id = HoldId;
		EndHold();
		PressedId = 0;                          // the coming release must not count as a press
		if (Key == EGloamKey::Accept) { DoAccept(Id, !bPressedByMouse); }
		else { DoKey(Key); }
	}

	if (Page == Held) { Held->Step(DeltaTime); }
}

// ---------------------------------------------------------------- Input. Everything is swallowed, so nothing reaches the game.

FReply UGloamHost::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const TSharedPtr<FGloamPage> Held = Page;
	// Only the roster binds F1 and F2. Leave the other engine shortcuts alone.
	const bool bRoster = Held && Held->Screen == EGloamScreen::NewHero;
	const bool bSystem = Key == EKeys::Tilde || (!bRoster && (Key == EKeys::F1 || Key == EKeys::F2)) || Key == EKeys::F3 || Key == EKeys::F4 || Key == EKeys::F5
		|| Key == EKeys::F6 || Key == EKeys::F7 || Key == EKeys::F8 || Key == EKeys::F9 || Key == EKeys::F10 || Key == EKeys::F11
		|| Key == EKeys::F12 || InKeyEvent.IsAltDown();
	if (!Held || bSystem) { return FReply::Unhandled(); }

	const bool bTyping = Held->Typing() && !Held->Question;
	if (bTyping && Key == EKeys::BackSpace) { Held->Typed(TEXT('\b')); return FReply::Handled(); }
	if (InKeyEvent.IsRepeat()) { return FReply::Handled(); }
	Armed.Add(Key);
	if (!Held->Question && !Guarded() && Held->RawKey(Key)) { return FReply::Handled(); }

	const EGloamKey Meaning = GloamNav::KeyFor(Key, bTyping);
	if (GloamWidgetsLocal::IsDirection(Meaning))
	{
		KeyDir = Meaning;
		KeyDirKey = Key;
		NextRepeat = FPlatformTime::Seconds() + GloamWidgetsLocal::FirstRepeat;
		Move(Meaning);
	}
	else if (Meaning == EGloamKey::Accept)
	{
		if (!Guarded())
		{
			PressedId = FocusId;
			bPressedByMouse = false;
			const FGloamHot* Here = FindHot(FocusId);
			if (Here && Here->Hold > 0.f) { BeginHold(EGloamKey::Accept, FocusId, Here->Hold); }
		}
	}
	else if (Meaning != EGloamKey::None && !GloamWidgetsLocal::ActsOnRelease(Meaning) && !Guarded())
	{
		const float Need = Held->Question ? 0.f : Held->HoldFor(Meaning);
		if (Need > 0.f) { BeginHold(Meaning, FocusId, Need); }
		else { DoKey(Meaning); }
	}
	return FReply::Handled();
}

FReply UGloamHost::NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const TSharedPtr<FGloamPage> Held = Page;
	if (!Held) { return FReply::Unhandled(); }
	if (Key == KeyDirKey) { KeyDir = EGloamKey::None; }
	if (Armed.Remove(Key) == 0) { return FReply::Handled(); }     // it went down before this page opened

	if (!Held->Question && Held->RawRelease(Key)) { return FReply::Handled(); }
	const EGloamKey Meaning = GloamNav::KeyFor(Key, Held->Typing() && !Held->Question);
	if (Meaning == EGloamKey::Accept)
	{
		const FGloamHot* Here = FindHot(PressedId);
		const bool bPlain = Here && Here->Hold <= 0.f;
		const int32 Id = PressedId;
		PressedId = 0;
		if (HoldKey == EGloamKey::Accept) { EndHold(); }
		if (Id != 0 && Id == FocusId && bPlain) { DoAccept(Id, true); }
	}
	else if (GloamWidgetsLocal::ActsOnRelease(Meaning))
	{
		if (!Guarded()) { DoKey(Meaning); }
	}
	else if (Meaning != EGloamKey::None && HoldKey == Meaning)
	{
		EndHold();
	}
	return FReply::Handled();
}

FReply UGloamHost::NativeOnKeyChar(const FGeometry& InGeometry, const FCharacterEvent& InCharEvent)
{
	const TSharedPtr<FGloamPage> Held = Page;
	if (!Held) { return FReply::Unhandled(); }
	const TCHAR Letter = InCharEvent.GetCharacter();
	if (Held->Typing() && !Held->Question && Letter >= 32 && Letter != 127) { Held->Typed(Letter); }
	return FReply::Handled();
}

FReply UGloamHost::NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogEvent)
{
	const FKey Key = InAnalogEvent.GetKey();
	const float Value = InAnalogEvent.GetAnalogValue();
	const bool bTaken = Page && !Page->Question && Page->RawAnalog(Key, Value);
	GloamWidgetsLocal::StoreAxis(LeftStick, RightY, Key, Value, bTaken);
	return FReply::Handled();
}

FVector2f UGloamHost::DesignPoint(const FGeometry& InGeometry, const FPointerEvent& Event) const
{
	const FVector2f Local = FVector2f(InGeometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	return (Local - ViewOffset) / FMath::Max(0.01f, ViewScale);
}

FReply UGloamHost::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const TSharedPtr<FGloamPage> Held = Page;
	if (!Held) { return FReply::Unhandled(); }
	FReply Reply = FReply::Handled();
	Reply.SetUserFocus(TakeWidget());
	if (Guarded()) { return Reply; }

	const FKey Button = InMouseEvent.GetEffectingButton();
	const FVector2f At = DesignPoint(InGeometry, InMouseEvent);
	const FGloamHot* Under = HotAt(At);
	if (Button == EKeys::LeftMouseButton)
	{
		if (Under)
		{
			const FGloamHot Copy = *Under;          // copied, because a page may clear the list
			if (!Copy.bPointerOnly) { SetFocusId(Copy.Id, false); }
			PressedId = Copy.Id;
			bPressedByMouse = true;
			if (Copy.Hold > 0.f) { BeginHold(EGloamKey::Accept, Copy.Id, Copy.Hold); }
			else if (!Copy.bPointerOnly && !Held->Question) { Held->Drag(Copy.Id, At); }
		}
		Reply.CaptureMouse(TakeWidget());
	}
	else if (Button == EKeys::RightMouseButton)
	{
		if (!Held->Question && Held->RawKey(Button)) { return Reply; }
		if (Under && !Under->bPointerOnly) { SetFocusId(Under->Id, false); }
		if (Under && !Held->Question) { DoKey(EGloamKey::Context); }
	}
	return Reply;
}

FReply UGloamHost::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// The second press of a quick pair arrives here instead of as a button down.
	return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UGloamHost::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!Page) { return FReply::Unhandled(); }
	FReply Reply = FReply::Handled();
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		Reply.ReleaseMouseCapture();
		const FGloamHot* Under = HotAt(DesignPoint(InGeometry, InMouseEvent));
		const int32 Id = PressedId;
		const bool bPlain = Under && Under->Id == Id && Under->Hold <= 0.f;
		PressedId = 0;
		if (HoldKey == EGloamKey::Accept) { EndHold(); }
		if (Id != 0 && bPressedByMouse && bPlain) { DoAccept(Id, false); }
		bPressedByMouse = false;
	}
	return Reply;
}

FReply UGloamHost::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const TSharedPtr<FGloamPage> Held = Page;
	if (!Held) { return FReply::Unhandled(); }
	const FVector2f Screen = FVector2f(InMouseEvent.GetScreenSpacePosition());
	if (FVector2f::DistSquared(Screen, LastMouse) < 1.f) { return FReply::Handled(); }
	const bool bFirst = LastMouse.X < -900.f;
	LastMouse = Screen;
	if (bFirst || bPad) { return FReply::Handled(); }

	const FVector2f At = DesignPoint(InGeometry, InMouseEvent);
	if (PressedId != 0 && bPressedByMouse)
	{
		const FGloamHot* Grabbed = FindHot(PressedId);
		if (Grabbed && !Grabbed->bPointerOnly && Grabbed->Hold <= 0.f && !Held->Question) { Held->Drag(PressedId, At); }
		if (HoldKey == EGloamKey::Accept)
		{
			const FGloamHot* Under = HotAt(At);
			if (!Under || Under->Id != HoldId) { EndHold(); PressedId = 0; }
		}
		return FReply::Handled();
	}
	const FGloamHot* Under = HotAt(At);
	HoverId = Under ? Under->Id : 0;
	if (Under && !Under->bPointerOnly) { SetFocusId(Under->Id, false); }
	return FReply::Handled();
}

FReply UGloamHost::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const TSharedPtr<FGloamPage> Held = Page;
	if (Held && !Held->Question) { Held->Scroll(-InMouseEvent.GetWheelDelta() * 90.f); }
	return FReply::Handled();
}

void UGloamHost::NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	Super::NativeOnMouseCaptureLost(CaptureLostEvent);
	if (bPressedByMouse)
	{
		PressedId = 0;
		bPressedByMouse = false;
		if (HoldKey == EGloamKey::Accept) { EndHold(); }
	}
}

void UGloamHost::NativeOnFocusLost(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnFocusLost(InFocusEvent);
	ResetInput();                               // releases will go elsewhere, so forget what is held
}

// ---------------------------------------------------------------- Painting

void UGloamHost::DrawQuestion(FGloamGui& G, const FGloamQuestion& Q) const
{
	using namespace GloamStyle;
	G.BeginModal();
	G.Cover(FLinearColor(0.f, 0.f, 0.f, 0.62f), FLinearColor(0.f, 0.f, 0.f, 0.72f));
	const float Width = 720.f;
	const float Inner = Width - 80.f;
	const float BodyHigh = Q.Body.IsEmpty() ? 0.f : G.Wrap(Q.Body, 18.f, Inner).Num() * G.LineHigh(18.f) + 16.f;
	const float RowHigh = 62.f;
	const float Total = 84.f + BodyHigh + Q.Choices.Num() * (RowHigh + 12.f) + 28.f;
	const FSlateRect R = Box((1920.f - Width) * 0.5f, (1080.f - Total) * 0.5f, Width, Total);
	G.Plate(R, GloamStyle::Plate, Brass, 22.f);
	float Y = R.Top + 26.f;
	G.Fit(Box(R.Left + 40.f, Y, Inner, 44.f), Q.Title, 26.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	Y += 54.f;
	if (BodyHigh > 0.f)
	{
		G.Para(R.Left + 40.f, Y, Inner, Q.Body, 18.f, Ink);
		Y += BodyHigh;
	}
	for (int32 i = 0; i < Q.Choices.Num(); ++i)
	{
		G.Button(GloamHotId::ChoiceBase + i, Box(R.Left + 40.f, Y, Inner, RowHigh), Q.Choices[i].Label);
		Y += RowHigh + 12.f;
	}
}

int32 UGloamHost::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 Top = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	if (!Page) { return Top; }
	const TSharedPtr<FGloamPage> Held = Page;

	FGloamGui G(AllottedGeometry, OutDrawElements, Top, EGloamFit::Menu);
	G.Ui = UGloamUi::Get(this);
	G.Focus = FocusId;
	G.Hovered = HoverId;
	G.bPad = bPad;
	G.Time = FPlatformTime::Seconds();
	if (const UGloamHero* Who = UGloamGameInstance::HeroOf(this)) { G.Reader = Who->HeroClass(); }
	if (HoldKey != EGloamKey::None)
	{
		G.HoldDone = FMath::Clamp(static_cast<float>((G.Time - HoldFrom) / HoldNeed), 0.01f, 1.f);
	}
	ViewScale = G.GetScale();
	ViewOffset = G.GetOffset();
	if (bRises) { G.Curtain = GloamPages4::Rise(G.Time - OpenedAt); }
	Held->Draw(G);
	UGloamErrandPage::DrawTabs(*Held, G);
	if (Held->Question) { DrawQuestion(G, *Held->Question); }

	Hots = MoveTemp(G.Hots);
	if (const FGloamHot* Here = FindHot(FocusId)) { FocusBox = Here->Box; }
	return G.Finish();
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPreviewSticksTest, "Gloamdelve.Ui.PreviewSticks",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamPreviewSticksTest::RunTest(const FString& Parameters)
{
	using GloamWidgetsLocal::StoreAxis;
	FVector2f Move = FVector2f::ZeroVector;
	float Scroll = 0.f;
	StoreAxis(Move, Scroll, EKeys::Gamepad_RightY, 1.f, false);
	TestEqual(TEXT("ordinary page can scroll"), Scroll, 1.f);
	StoreAxis(Move, Scroll, EKeys::Gamepad_LeftX, 1.f, false);
	StoreAxis(Move, Scroll, EKeys::Gamepad_LeftY, -0.25f, false);
	StoreAxis(Move, Scroll, EKeys::Gamepad_RightX, -1.f, true);
	StoreAxis(Move, Scroll, EKeys::Gamepad_RightY, 0.75f, true);
	TestTrue(TEXT("rotate and zoom keep skill navigation"), Move.X == 1.f && Move.Y == -0.25f);
	TestEqual(TEXT("zoom cancels old scroll without moving the skill twice"), Scroll, 0.f);
	StoreAxis(Move, Scroll, EKeys::Gamepad_RightY, 0.f, true);
	TestEqual(TEXT("releasing zoom keeps left stick held"), Move.X, 1.f);
	StoreAxis(Move, Scroll, EKeys::Gamepad_LeftX, 1.f, true);
	StoreAxis(Move, Scroll, EKeys::Gamepad_LeftY, -1.f, true);
	TestTrue(TEXT("pad check can consume both movement axes"), Move == FVector2f::ZeroVector);
	return true;
}
#endif
