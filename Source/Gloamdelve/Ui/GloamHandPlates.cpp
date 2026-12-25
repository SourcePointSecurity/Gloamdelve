#include "Ui/GloamHandPlates.h"

#include "GloamController.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamSecondHand.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamPaths.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamPathCards.h"

#define LOCTEXT_NAMESPACE "GloamHandPlates"

namespace GloamHandPlatesLocal
{
	using namespace GloamStyle;

	constexpr float RowPitch = 84.f;             // room for a plate at full size, so that none moves aside when one grows
	constexpr float GrowTime = 0.10f;

	bool HasSecond(const UGloamHero& Hero) { return GloamPages4::IsPeekTaken(Hero.Data()); }
}

// ---------------------------------------------------------------- The turn

void FGloamHandTurn::Set(bool bSecondUp, bool bAtOnce)
{
	if (bSecondUp == bUp && !bAtOnce) { return; }
	bUp = bSecondUp;
	Age = bAtOnce ? 10.f : 0.f;
}

void FGloamHandTurn::Step(float DeltaTime, const UGloamHero& Hero, const AGloamWizard& Wizard)
{
	const UGloamSecondHand* Hand = UGloamSecondHand::Get(&Wizard);
	const bool bSecond = Hand && GloamHandPlatesLocal::HasSecond(Hero) && Hand->IsUp();
	const bool bOther = Hero.Data().Id != HeroId;
	HeroId = Hero.Data().Id;
	Age = FMath::Min(Age + DeltaTime, 10.f);
	Set(bSecond, bOther);
	for (int32 i = 0; i < Places; ++i)
	{
		const bool bWaits = (Demo & (1u << i)) != 0 || (Hand && GloamHandPlatesLocal::HasSecond(Hero) && Hand->WaitsForAgain(i));
		// It is large at once: there is something to press. It takes its time only to become small again.
		Grown[i] = bWaits ? 1.f : FMath::Max(0.f, Grown[i] - DeltaTime / GloamHandPlatesLocal::GrowTime);
	}
}

float FGloamHandTurn::Open() const
{
	return FMath::Clamp(FMath::Abs(1.f - 2.f * FMath::Min(Age, TurnTime) / TurnTime), 0.04f, 1.f);
}

EGloamSpell FGloamHandTurn::Front(const UGloamHero& Hero, int32 Place) const
{
	return IsSecondShown() ? Hero.SecondOn(Place) : Hero.SpellOn(Place);
}

EGloamSpell FGloamHandTurn::Behind(const UGloamHero& Hero, int32 Place) const
{
	return IsSecondShown() ? Hero.SpellOn(Place) : Hero.SecondOn(Place);
}

FLinearColor FGloamHandTurn::Rim(const UGloamHero& Hero, bool bOfFront) const
{
	if (!GloamHandPlatesLocal::HasSecond(Hero)) { return GloamStyle::Brass; }      // one hand only: as it always was
	return GloamRules::Class(IsSecondShown() == bOfFront ? Hero.Data().Calling : Hero.HeroClass()).GaugeColour;
}

void FGloamHandTurn::DrawBehind(FGloamGui& G, const UGloamHero& Hero, const AGloamWizard& Wizard, const FVector2f& Middle) const
{
	using namespace GloamHandPlatesLocal;
	if (!HasSecond(Hero)) { return; }
	const FLinearColor Tone = Rim(Hero, false);
	const FLinearColor Gauge = GloamRules::Class(Hero.HeroClass()).GaugeColour;
	for (int32 i = 0; i < Places; ++i)
	{
		const EGloamSpell Spell = Behind(Hero, i);
		const bool bHas = Spell != EGloamSpell::None;
		const float Side = FMath::Lerp(Small, Large, Grown[i]);
		const float Wide = Side * 0.5f * Open();
		// They stand on one line, and a large one grows upward, away from the plates below it.
		const FVector2f At = Middle + FVector2f((i - 1) * RowPitch, (Small - Side) * 0.5f);
		const FSlateRect R(At.X - Wide, At.Y - Side * 0.5f, At.X + Wide, At.Y + Side * 0.5f);
		const bool bLarge = Grown[i] >= 1.f;
		G.Plate(R, FLinearColor(0.010f, 0.013f, 0.017f, 0.80f), bLarge ? WithAlpha(Amber, G.Pulse()) : bHas ? WithAlpha(Tone, 0.85f) : BrassDim, Side * 0.16f, CutTL | CutBR, bLarge ? 3.f : 1.5f);
		if (!bHas) { continue; }
		G.SpellPicture(Spell, Grow(R, -Side * 0.07f), bLarge ? 1.f : 0.8f);
		if (bLarge)
		{
			// Its button does the second press now, whichever hand is up.
			GloamHandPlates::PathMark(G, Hero, Spell, R);
			const FString Name = AGloamController::ButtonLabel(static_cast<EGloamInput>(GloamIndex(EGloamInput::Spell1) + i), G.bPad).ToString();
			G.Badge(At.X - G.BadgeWidth(Name, 13.f) * 0.5f, R.Bottom, Name, 13.f, true);
			G.Shadowed(At.X, R.Top - 28.f, TEXT("again"), 18.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
			continue;
		}
		const float Cooling = Wizard.CooldownFraction(Spell);
		if (Cooling > 0.f) { G.SectorIn(Grow(R, -2.f), 360.f * FMath::Clamp(Cooling, 0.f, 1.f), FLinearColor(0.f, 0.f, 0.f, 0.74f)); }
		else if (!Wizard.CanAfford(Spell)) { G.Rect(Grow(R, -2.f), FLinearColor(Gauge.R * 0.16f, Gauge.G * 0.16f, Gauge.B * 0.20f, 0.70f)); }
	}
	// Which button turns the hand, once at the left end of the row.
	const FString Turn = G.bPad ? AGloamController::ButtonLabel(EGloamInput::Peek, true).ToString() : AGloamController::ButtonLabel(EGloamInput::SecondHand, false).ToString();
	if (!Turn.IsEmpty()) { G.Badge(Middle.X - RowPitch - Large * 0.5f - 14.f - G.BadgeWidth(Turn, 13.f), Middle.Y, Turn, 13.f); }
}

void GloamHandPlates::PathMark(FGloamGui& G, const UGloamHero& Hero, EGloamSpell Spell, const FSlateRect& Plate)
{
	using namespace GloamHandPlatesLocal;
	if (Spell == EGloamSpell::None || !GloamPaths::IsOpen(Hero.Data(), Spell)) { return; }
	const float Side = Plate.Bottom - Plate.Top;
	const FVector2f At(Plate.Right - Side * 0.14f, Plate.Top + Side * 0.14f);
	const int32 Path = Hero.PathOf(Spell);
	if (Path <= 0)
	{
		if (GloamPaths::IsWaiting(Hero.Data(), Spell)) { GloamPathCards::Fork(G, At, Side * 0.12f, WithAlpha(Amber, G.Pulse())); }
		return;
	}
	const float Half = Side * 0.21f;
	G.Disc(At, Half + 2.f, FLinearColor(0.f, 0.f, 0.f, 0.86f));
	GloamPathCards::Picture(G, GloamPaths::Row(Spell, Path), FSlateRect(At.X - Half, At.Y - Half, At.X + Half, At.Y + Half));
	G.Arc(At, Half + 2.f, 0.f, 360.f, Brass, 1.5f);
}

// ---------------------------------------------------------------- What Orla says

bool FGloamCallingWord::Step(float DeltaTime, const FGloamHeroSave& Hero, bool bAtHome, bool bBusy)
{
	if (Hero.Id != HeroId)
	{
		*this = FGloamCallingWord();
		HeroId = Hero.Id;
	}
	if (bAtHome != bWasHome)
	{
		bWasHome = bAtHome;
		bSaidHome = false;                       // every visit is a new one
		Wait = 0.f;
	}
	if (!GloamCalling::MayChoose(Hero) || Hero.Calling != EGloamHeroClass::Count || (bAtHome ? bSaidHome : bSaidOut)) { return false; }
	Wait = bBusy ? 0.f : Wait + DeltaTime;
	if (Wait < Quiet) { return false; }
	(bAtHome ? bSaidHome : bSaidOut) = true;
	return true;
}

FText FGloamCallingWord::Words(const FGloamHeroSave& Hero, bool bAtHome)
{
	return bAtHome
		? LOCTEXT("CallingHome", "Sit by the fire a while. You have learned one trade well, and the fire can teach you three things of another.")
		: LOCTEXT("CallingOut", "You are ready for a second calling. Ring for home when you like, and sit down by the fire.");
}

#undef LOCTEXT_NAMESPACE
