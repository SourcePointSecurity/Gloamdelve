#include "Ui/GloamBuildPanel.h"

#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamPaths.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPathCards.h"

FGloamBuild FGloamBuild::Make(const UGloamHero& Hero)
{
	using namespace GloamStyle;
	const FGloamHeroSave& Data = Hero.Data();
	const FGloamSheet& Sheet = Hero.Sheet();
	FGloamBuild Out;
	Out.Name = Data.HeroName;
	Out.Trade = FString::Printf(TEXT("%s, level %d"), *GloamClassText::Word(Hero.HeroClass()), Data.Level);
	Out.First = Hero.HeroClass();
	const GloamCalling::FPair& Two = GloamCalling::Of(Data);
	if (!Two.Name.IsEmpty())
	{
		Out.Second = Two.Second;
		Out.Pair = Two.Name.ToString();
		Out.Knot = Two.Knot.ToString();
	}
	else
	{
		Out.Pair = GloamCalling::MayChoose(Data) ? FString(TEXT("No second calling yet")) : FString::Printf(TEXT("A second calling at level %d"), GloamCalling::FirstLevel);
		if (GloamCalling::MayChoose(Data)) { Out.Knot = TEXT("Sit down by the fire of the Mooring to choose one."); }
	}

	for (int32 Row = 1; Row <= GloamHeroParts::SkillRows(&Hero); ++Row)
	{
		const EGloamSpell Spell = GloamHeroParts::SkillInRow(&Hero, Row);
		if (Spell == EGloamSpell::None || !GloamPaths::IsOpen(Data, Spell)) { continue; }
		Out.Paths.Add({ Spell, GloamPaths::At(Data, Spell), Row > GloamConst::ClassSpellCount });
	}
	for (const FGloamSetInfo& Each : GloamRules::Sets())
	{
		const int32 Worn = GloamRules::PiecesWorn(Data, Each.Id);
		if (Worn > 0) { Out.Sets.Add({ Each.Name.ToString(), Worn, Each.Pieces.Num() }); }
	}
	Out.Sets.StableSort([](const FSet& A, const FSet& B) { return A.Worn > B.Worn; });

	Out.Numbers = {
		{ TEXT("Damage a second"), Short(Sheet.DamagePerSecond) },
		{ TEXT("Toughness"), Short(Sheet.Toughness) },
		{ TEXT("Weapon"), Short(Sheet.WeaponDamage) },
		{ TEXT("Health"), Short(Sheet.MaxHealth) },
		{ TEXT("Critical hits"), Percent(Sheet.CritChance, 1) },
		{ TEXT("Armor"), Short(Sheet.Armour) },
		{ TEXT("Critical damage"), TEXT("+") + Percent(Sheet.CritDamage) },
		{ GloamClassText::Gauge(Hero.HeroClass()), Short(Sheet.MaxMana) },
		{ TEXT("Attack speed"), Percent(Sheet.CastRate) },
		{ TEXT("Moving speed"), Percent(Sheet.MoveScale) },
		{ TEXT("Cooldowns"), Percent(Sheet.CooldownScale) },
		{ TEXT("Ranks from gear"), FString::Printf(TEXT("+%d"), Sheet.BonusRanks) },
	};
	return Out;
}

FString FGloamBuild::Lines() const
{
	FString Out = Name + TEXT(": ") + Trade + LINE_TERMINATOR + Pair + (Knot.IsEmpty() ? FString() : TEXT(" - ") + Knot) + LINE_TERMINATOR;
	for (const FPath& One : Paths)
	{
		Out += TEXT("  ") + GloamRules::Spell(One.Spell).Name.ToString() + TEXT(": ")
			+ (One.Path > 0 ? GloamPaths::Row(One.Spell, One.Path).Name.ToString() : FString(TEXT("two paths are open"))) + (One.bLent ? TEXT(" (borrowed)") : TEXT("")) + LINE_TERMINATOR;
	}
	for (const FSet& One : Sets) { Out += FString::Printf(TEXT("  %s: %d of %d"), *One.Name, One.Worn, One.Whole) + LINE_TERMINATOR; }
	for (const FNumber& One : Numbers) { Out += TEXT("  ") + One.Word + TEXT(" ") + One.Value + LINE_TERMINATOR; }
	return Out;
}

void FGloamBuild::Draw(FGloamGui& G, const FSlateRect& R) const
{
	using namespace GloamStyle;
	G.Plate(R, WithAlpha(GloamStyle::Plate, 0.97f), BrassDim, 24.f);
	const float X = R.Left + 32.f;
	const float Edge = R.Right - 32.f;
	const float Room = Edge - X;
	float Y = R.Top + 22.f;

	// Who it is.
	G.Picture(GloamHeroParts::EnumIcon(TEXT("T_Portrait_"), First), GloamClassText::Word(First), Box(X, Y, 84.f, 84.f), Brass);
	G.Fit(FSlateRect(X + 100.f, Y + 4.f, Edge, Y + 46.f), Name, 27.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(X + 100.f, Y + 46.f, Edge, Y + 78.f), Trade, 20.f, Ink);
	Y += 98.f;
	const bool bTwo = Second != EGloamHeroClass::Count;
	if (bTwo) { G.Picture(GloamCalling::Icon(First, Second), Pair, Box(X, Y, 84.f, 84.f), GloamRules::Class(Second).GaugeColour); }
	const float Words = bTwo ? X + 100.f : X;
	G.Fit(FSlateRect(Words, Y - 2.f, Edge, Y + 30.f), bTwo ? Pair + TEXT(", with the ") + GloamClassText::Word(Second) : Pair, 21.f, bTwo ? Amber : InkDim, EGloamAlign::Left, EGloamFace::Bold);
	if (!Knot.IsEmpty()) { G.ParaIn(FSlateRect(Words, Y + 31.f, Edge, Y + 119.f), Knot, 18.f, Ink); }
	Y += bTwo ? 128.f : !Knot.IsEmpty() ? 74.f : 42.f;

	auto Head = [&](const TCHAR* Title)
	{
		G.Rule(X + 5.f, Y, Room - 5.f);
		G.Fit(FSlateRect(X, Y + 6.f, Edge, Y + 38.f), Title, 20.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
		Y += 42.f;
	};
	// Two columns, each entry with its picture: eleven skills need six lines.
	Head(TEXT("Paths"));
	const float Half = Room * 0.5f;
	for (int32 i = 0; i < Paths.Num(); ++i)
	{
		const FPath& One = Paths[i];
		const float Px = X + (i % 2) * Half;
		const float Py = Y + (i / 2) * 36.f;
		const FSlateRect Spot = Box(Px, Py, 32.f, 32.f);
		if (One.Path > 0) { GloamPathCards::Picture(G, GloamPaths::Row(One.Spell, One.Path), Spot); }
		else { G.SpellPicture(One.Spell, Spot, 0.7f); GloamPathCards::Fork(G, FVector2f(Px + 26.f, Py + 8.f), 6.f, Amber); }
		if (One.bLent && bTwo) { G.Rect(Box(Px, Py + 33.f, 32.f, 2.f), GloamRules::Class(Second).GaugeColour); }
		G.Fit(FSlateRect(Px + 40.f, Py, Px + Half - 8.f, Py + 32.f), One.Path > 0 ? GloamPaths::Row(One.Spell, One.Path).Name.ToString()
			: GloamRules::Spell(One.Spell).Name.ToString() + TEXT(": no path yet"), 18.f, One.Path > 0 ? Ink : Amber);
	}
	if (Paths.Num() == 0)
	{
		G.Fit(FSlateRect(X, Y, Edge, Y + 32.f), FString::Printf(TEXT("A skill takes a path at learned rank %d."), GloamPaths::FirstRank), 18.f, InkDim);
	}
	Y += FMath::Max(1, FMath::DivideAndRoundUp(Paths.Num(), 2)) * 36.f + 10.f;

	Head(TEXT("Sets"));
	const int32 Shown = FMath::Min(4, Sets.Num());
	for (int32 i = 0; i < Shown; ++i)
	{
		const FSet& One = Sets[i];
		const float Px = X + (i % 2) * Half;
		const float Py = Y + (i / 2) * 32.f;
		G.Fit(FSlateRect(Px, Py, Px + Half - 74.f, Py + 30.f), One.Name, 18.f, One.Worn >= 2 ? Teal : InkDim);
		G.Fit(FSlateRect(Px + Half - 70.f, Py, Px + Half - 16.f, Py + 30.f), FString::Printf(TEXT("%d of %d"), One.Worn, One.Whole), 18.f, One.Worn >= 2 ? Teal : InkDim, EGloamAlign::Right);
	}
	if (Shown == 0) { G.Fit(FSlateRect(X, Y, Edge, Y + 30.f), TEXT("No piece of a set is worn."), 18.f, InkDim); }
	Y += FMath::Max(1, FMath::DivideAndRoundUp(Shown, 2)) * 32.f + 8.f;

	Head(TEXT("Numbers"));
	const float Tall = FMath::Clamp((R.Bottom - 16.f - Y) / FMath::Max(1, FMath::DivideAndRoundUp(Numbers.Num(), 2)), 22.f, 32.f);
	for (int32 i = 0; i < Numbers.Num(); ++i)
	{
		const float Px = X + (i % 2) * Half;
		const float Py = Y + (i / 2) * Tall;
		G.Fit(FSlateRect(Px, Py, Px + Half - 110.f, Py + Tall), Numbers[i].Word, 18.f, FMath::Lerp(InkDim, Ink, 0.5f));
		G.Fit(FSlateRect(Px + Half - 108.f, Py, Px + Half - 16.f, Py + Tall), Numbers[i].Value, 19.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
	}
}
