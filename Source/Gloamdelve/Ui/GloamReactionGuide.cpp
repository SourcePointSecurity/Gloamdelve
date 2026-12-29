#include "Ui/GloamReactionGuide.h"
#include "Gloamdelve.h"

#include "GloamController.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "Hero/GloamSpellCaster.h"
#include "GloamRules.h"
#include "Rules/GloamSkillHits.h"
#include "Rules/GloamElements.h"
#include "Rules/GloamDiscoveries.h"
#include "World/GloamDailyDive.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamElementMark.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamWidgets.h"

EGloamSpell FGloamReactionGuide::Bound(const UGloamHero& Hero, bool bOther, int32 Button)
{
	if (Button == 0) { return GloamRules::Class(Hero.HeroClass()).Spells[0]; }
	if (bOther && Button <= 3)
	{
		const EGloamSpell Lent = Hero.SecondOn(Button - 1);
		if (Lent != EGloamSpell::None) { return Lent; }
	}
	return Hero.SpellOn(Button - 1);
}

void FGloamReactionGuide::Read(const UGloamHero& Hero, bool bSecond, const UObject* Context)
{
	const auto* Dive = Context ? UGloamDailyDive::Get(Context) : nullptr;
	bDaily = Dive && Dive->IsOn();
	BonusScale = bDaily ? UGloamDailyDive::ReactionScale(Context) : 1.f;
	Recorded = 0;
	for (const auto& Row : GloamElements::All())
	{
		const int32 Uses = bDaily ? (Dive->Tally().Reactions.Contains(GloamDiscoveries::Event(Row)) ? 1 : 0)
			: GloamDiscoveries::Times(Hero.Data(),Row);
		Times[GloamIndex(Row.A)][GloamIndex(Row.B)] = Times[GloamIndex(Row.B)][GloamIndex(Row.A)] = Uses;
		Recorded += Uses > 0 ? 1 : 0;
	}
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(),TEXT("GloamTraceElements")))
	{
		UE_LOG(LogGloam,Display,TEXT("PAIRBOOK found %d daily %d scale %.2f lenses %d"), Recorded, bDaily, BonusScale, Hero.Data().Lenses.Num());
	}
#endif
	// Only show buttons for skills that deal damage themselves. The element may
	// have been changed by either lens. Take one example per element, RT first.
	static_assert(GloamIndex(EGloamInput::Basic) + GloamConst::SpellButtons == GloamIndex(EGloamInput::Spell5));
	for (FAttack& Attack : Bar) { Attack = FAttack(); }
	Available = 0;
	bBorrowed = bSecond && GloamPages4::IsPeekTaken(Hero.Data());
	const AGloamWizard* Wizard = Context ? AGloamWizard::Find(Context) : nullptr;
	const auto* Caster = Wizard ? Wizard->GetCaster() : nullptr;
	First = E::Force;
	Next = E::Ember;
	for (int32 I = 0; I <= GloamConst::SpellButtons; ++I)
	{
		const EGloamSpell Skill = Bound(Hero, bBorrowed, I);
		if (Skill == EGloamSpell::None || Hero.RankOf(Skill) <= 0) { continue; }
		FGloamLensEffect Lens;
		const FGloamSpellNumbers Stats = GloamRules::Tuned(Hero.Data(), Skill, Hero.RankOf(Skill), &Lens);
		if (Stats.Damage <= 0.f || !GloamRules::DealsHarm(Skill)) { continue; }
		const E Kind = Caster ? Caster->ElementOf(Skill) : GloamRules::HitElement(Skill,Hero.RankOf(Skill),Lens.Element);
		if (Kind >= E::Count || Has(Kind)) { continue; }
		Bar[GloamIndex(Kind)] = { Skill, static_cast<EGloamInput>(GloamIndex(EGloamInput::Basic) + I) };
		if (Available == 0) { SetFirst(Kind); }
		if (Available == 1) { Next = Kind; }
		++Available;
	}
	PinnedA = PinnedB = E::Count;
	if (!bDaily)
	{
		if (const auto* Goal = GloamDiscoveries::Pinned(Hero.Data(),&First))
		{
			Next = Goal->A == First ? Goal->B : Goal->A;
			PinnedA = First;
			PinnedB = Next;
		}
	}
}

bool FGloamReactionGuide::Pin(UGloamHero* Hero)
{
	if (bDaily || !Hero || !GloamDiscoveries::TogglePin(*Hero,First,Next)) { return false; }
	const auto* Goal = GloamDiscoveries::Pinned(Hero->Data());
	PinnedA = Goal ? First : E::Count;
	PinnedB = Goal ? Next : E::Count;
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(),TEXT("GloamTraceElements")))
	{
		UE_LOG(LogGloam,Display,TEXT("PAIRBOOK pinned %s"), Goal ? Goal->Name : TEXT("none"));
	}
#endif
	return true;
}

void FGloamReactionGuide::SetFirst(E Kind)
{
	if (Kind == Next) { Next = First; }
	First = Kind;
}

void FGloamReactionGuide::BarPair()
{
	// The rule table contains each unordered pair exactly once.
	const auto Rows = GloamElements::All();
	const auto* Current = GloamElements::Find(First, Next);
	const int32 Start = Rows.IndexOfByPredicate([Current](const auto& Row) { return &Row == Current; });
	for (int32 Step = 1; Step <= Rows.Num(); ++Step)
	{
		const auto& Row = Rows[(Start + Step) % Rows.Num()];
		if (Has(Row.A) && Has(Row.B)) { First = Row.A; Next = Row.B; return; }
	}
}

bool FGloamReactionGuide::Untried()
{
	// Visit every missing pair once, in table order. The equipped shortcut
	// remains independent so the player can compare a known loadout.
	const auto Rows = GloamElements::All();
	const auto* Current = GloamElements::Find(First, Next);
	const int32 Start = Rows.IndexOfByPredicate([Current](const auto& Row) { return &Row == Current; });
	for (int32 Step = 1; Step <= Rows.Num(); ++Step)
	{
		const auto& Row = Rows[(Start + Step) % Rows.Num()];
		if (Times[GloamIndex(Row.A)][GloamIndex(Row.B)] > 0) { continue; }
		First = Row.A;
		Next = Row.B;
#if !UE_BUILD_SHIPPING
		if (FParse::Param(FCommandLine::Get(),TEXT("GloamTraceElements"))) { UE_LOG(LogGloam,Display,TEXT("PAIRBOOK untried %s"), Row.Name); }
#endif
		return true;
	}
	return false;
}

bool FGloamReactionGuide::Move(EGloamKey Key)
{
	switch (Key)
	{
	case EGloamKey::Prev: case EGloamKey::Left:
		SetFirst(static_cast<E>((GloamIndex(First) + Count - 1) % Count)); return true;
	case EGloamKey::Next: case EGloamKey::Right:
		SetFirst(static_cast<E>((GloamIndex(First) + 1) % Count)); return true;
	case EGloamKey::Up: case EGloamKey::Down:
		do { Next = static_cast<E>((GloamIndex(Next) + (Key == EGloamKey::Up ? Count - 1 : 1)) % Count); }
		while (Next == First);
		return true;
	case EGloamKey::Mark: return Untried();
	case EGloamKey::Act:
		if (Available < 2) { return false; }
		BarPair();
		return true;
	case EGloamKey::Accept: Swap(First, Next); return true;
	default: return false;
	}
}

bool FGloamReactionGuide::Pick(int32 Id)
{
	if (Id == SwapId) { return Move(EGloamKey::Accept); }
	if (Id >= FirstId && Id < FirstId + Count) { SetFirst(static_cast<E>(Id - FirstId)); return true; }
	if (Id >= NextId && Id < NextId + Count && Id - NextId != GloamIndex(First))
	{
		Next = static_cast<E>(Id - NextId);
		return true;
	}
	return false;
}

void FGloamReactionGuide::Draw(FGloamGui& G) const
{
	using namespace GloamStyle;
	using GloamHeroParts::ElementName;
	const auto* Pair = GloamElements::Find(First, Next);
	if (!Pair) { return; }
	const auto Color = [](E Kind) { return FMath::Lerp(GloamElementColour(Kind), Ink, .19f); };
	G.Cover(WithAlpha(Night, .93f), WithAlpha(Night, .97f));
	G.Fit(Box(96.f, 54.f, 538.f, 68.f), TEXT("ELEMENTAL REACTIONS"), 35.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	const int32 Total = GloamElements::All().Num();
	const auto* GoalPair = GloamElements::Find(PinnedA,PinnedB);
	const bool bPinned = GoalPair == Pair;
	const int32 Remaining = GloamDiscoveries::Interval - Recorded % GloamDiscoveries::Interval;
	const FString Goal = bDaily ? TEXT("Daily    40 per kind, up to 1,000")
		: Recorded == Total ? TEXT("All lenses earned")
		: FString::Printf(TEXT("%d more for a lens"), Remaining);
	G.Fit(Box(98.f, 125.f, 544.f, 37.f), FString::Printf(TEXT("%d / %d discovered    /    %s"), Recorded, Total, *Goal), 19.f, Ink);
	G.Fit(Box(666.f, 64.f, 1158.f, 51.f), FString::Printf(TEXT("Hit the same foe with two different elements within %.2f seconds."), GloamElements::Window), 24.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
	const FString SecondLine = GoalPair
		? FString::Printf(TEXT("Pinned    %s     /     %s + %s     /     Lock on to favor this reaction when ready."), GoalPair->Name, ElementName(PinnedA), ElementName(PinnedB))
		: FString::Printf(TEXT("Either order works. Wait %.2f seconds before starting another pair on that foe."), GloamElements::Recovery);
	G.Fit(Box(666.f, 119.f, 1158.f, 44.f), SecondLine, 19.f, GoalPair ? Amber : Ink);
	G.Rule(96.f, 178.f, 1728.f);

	const auto Panel = [&](float X, float Width, const TCHAR* Title, const FString& Hint)
	{
		G.Plate(Box(X,204.f,Width,770.f), GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
		G.Fit(Box(X+22.f,221.f,Width-44.f,40.f), Title, 22.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(Box(X+22.f,259.f,Width-44.f,34.f), Hint, 17.f, Ink);
	};
	Panel(96.f, 374.f, TEXT("First hit"), G.bPad ? TEXT("Left / Right or LB / RB") : TEXT("A / D or Q / E"));
	Panel(490.f, 695.f, TEXT("Second hit"), G.bPad ? TEXT("Up / Down to choose the reaction") : TEXT("W / S to choose the reaction"));
	Panel(1205.f, 619.f, Pair->Name, FString::Printf(TEXT("%s   +   %s"), ElementName(First), ElementName(Next)));
	const auto Row = [&](E Kind, int32 Id, float X, float Y, float W, float H, bool bChosen)
	{
		const FSlateRect Rect = Box(X,Y,W,H);
		G.Hot(Id, Rect, 0.f, true);
		const FLinearColor Tint = Color(Kind);
		G.Rect(Rect, bChosen ? Lit : G.Hovered == Id ? Raised : WithAlpha(Raised,.47f));
		if (bChosen) { G.Plate(Rect, WithAlpha(Tint,.035f), Brass, 9.f, CutTL | CutBR); }
		G.Rect(Box(X,Y,4.f,H), Tint);
		GloamHeroParts::ElementMark(G, Kind, FVector2f(X+36.f,Y+H*.5f), Tint);
		G.Fit(Box(X+67.f,Y,140.f,H), ElementName(Kind), 19.f, Tint, EGloamAlign::Left, EGloamFace::Bold);
	};

	int32 Follow = 0;
	for (int32 J = 0; J < Count; ++J)
	{
		const E Kind = static_cast<E>(J);
		const float LeftY = 307.f + J * 65.f;
		Row(Kind, FirstId+J, 113.f, LeftY, 340.f, 59.f, Kind == First);
		if (Has(Kind))
		{
			const FString Key = AGloamController::ButtonLabel(Bar[J].Input, G.bPad).ToString();
			G.Badge(436.f-G.BadgeWidth(Key,15.f), LeftY+29.f, Key, 15.f, true);
		}
		if (Kind == First) { continue; }
		const float Y = 307.f + Follow++ * 72.f;
		Row(Kind, NextId+J, 507.f, Y, 661.f, 66.f, Kind == Next);
		if (Times[GloamIndex(First)][J] > 0)
		{
			const FLinearColor Done(.35f,.94f,.72f);
			G.Path({FVector2f(658.f,Y+32.f),FVector2f(665.f,Y+39.f),FVector2f(680.f,Y+24.f)},Done,3.f);
		}
		G.Fit(Box(695.f,Y,460.f,66.f), GloamDiscoveries::Hint(First,Kind,BonusScale), 18.f, Kind == Next ? Amber : Ink);
	}

	const FLinearColor Tint = Color(Next);
	G.FadeAcross(Box(1226.f,307.f,577.f,135.f), WithAlpha(Tint,.12f), WithAlpha(Tint,.015f));
	G.Fit(Box(1244.f,315.f,537.f,43.f), FString::Printf(TEXT("+%d%% damage on the second hit"), FMath::RoundToInt(GloamDiscoveries::Extra(*Pair,BonusScale)*100.f)), 23.f, Tint, EGloamAlign::Left, EGloamFace::Bold);
	FString Why = GloamElements::EffectText(Pair->Effect);
	if (Pair->Duration > 0.f) { Why += FString::Printf(TEXT("   %.2f s"), Pair->Duration); }
	G.ParaIn(Box(1244.f,366.f,532.f,68.f), Why, 18.f, Ink);
	G.Fit(Box(1227.f,458.f,325.f,40.f), bBorrowed ? TEXT("Second calling") : TEXT("Current bar"), 21.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	const int32 UsedTimes = Times[GloamIndex(First)][GloamIndex(Next)];
	const FString Record = UsedTimes <= 0 ? FString(TEXT("Untried")) :
		bDaily ? FString(TEXT("Scored")) : FString::Printf(TEXT("Triggered %d time%s"),UsedTimes,UsedTimes==1?TEXT(""):TEXT("s"));
	G.Fit(Box(1556.f,458.f,245.f,40.f), Record, 18.f, UsedTimes ? FLinearColor(.35f,.94f,.72f) : Ink, EGloamAlign::Right,EGloamFace::Bold);
	const auto Strike = [&](E Kind, float Top)
	{
		const FAttack& Attack = Bar[GloamIndex(Kind)];
		G.Rect(Box(1227.f,Top,574.f,115.f), WithAlpha(Raised,.7f));
		G.Fit(Box(1346.f,Top+6.f,432.f,34.f), ElementName(Kind), 18.f, Color(Kind), EGloamAlign::Left, EGloamFace::Bold);
		if (Has(Kind))
		{
			G.SpellPicture(Attack.Skill, Box(1239.f,Top+10.f,95.f,95.f));
			const FString Key = AGloamController::ButtonLabel(Attack.Input,G.bPad).ToString();
			const float Used = G.Badge(1346.f,Top+73.f,Key,17.f,true);
			G.Fit(Box(1358.f+Used,Top+45.f,428.f-Used,56.f), GloamRules::Spell(Attack.Skill).Name.ToString(), 20.f, Ink);
		}
		else
		{
			if (bDaily)
			{
				GloamHeroParts::ElementMark(G, Kind, FVector2f(1286.f, Top+57.f), Color(Kind));
				G.ParaIn(Box(1346.f,Top+44.f,434.f,64.f), GloamElements::Trait(Kind), 18.f, Ink);
			}
			else
			{
				FGloamLens Needed;
				Needed.Kind = GloamRules::LensForElement(Kind);
				Needed.Quality = 1;
				GloamHeroParts::LensPicture(G, Needed, Box(1239.f, Top+10.f, 95.f, 95.f));
				const FString Advice = FString::Printf(TEXT("Fit the %s lens on a damaging skill."), *GloamRules::Lens(Needed.Kind).Name.ToString());
				G.ParaIn(Box(1346.f,Top+44.f,434.f,64.f), Advice, 18.f, Ink);
			}
		}
	};
	Strike(First, 508.f);
	Strike(Next, 633.f);
	G.ParaIn(Box(1228.f,764.f,570.f,93.f),
		Has(First) && Has(Next)
			? TEXT("Land both hits on one foe. The buttons show damaging skills. Damage over time does not count.")
			: bDaily ? TEXT("This bar is missing a damage type. Use the equipped pairs for 40 points each, once per pair.")
			: TEXT("Use two different damage skills. Pell can grind either lens at the Mooring. Fit them on the Lenses page."),
		18.f, Ink);
	if (!bDaily)
	{
		const FSlateRect PinBox = Box(1522.f,877.f,278.f,65.f);
		G.Hot(PinId, PinBox);
		G.Plate(PinBox, bPinned || G.Hovered == PinId ? Lit : Raised, bPinned ? Amber : Brass, 10.f, CutTL | CutBR);
		const TCHAR* Verb = bPinned ? TEXT("Unpin") : GoalPair ? TEXT("Move pin here") : TEXT("Pin for combat");
		G.Fit(PinBox, FString::Printf(TEXT("%s    %s"),*GloamNav::Label(EGloamKey::Drop,G.bPad),Verb),
			19.f, bPinned ? Amber : Ink, EGloamAlign::Centre, EGloamFace::Bold);
	}
	const FSlateRect Reverse = Box(1228.f,877.f,bDaily ? 572.f : 278.f,65.f);
	G.Hot(SwapId, Reverse);
	G.Plate(Reverse, G.Hovered == SwapId ? Lit : Raised, Brass, 10.f, CutTL | CutBR);
	G.Fit(Reverse, FString::Printf(TEXT("%s    Reverse order"), *GloamNav::Label(EGloamKey::Accept,G.bPad)), 19.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
	TArray<FGloamPrompt> Actions = { { EGloamKey::Prev, TEXT("Previous element") }, { EGloamKey::Next, TEXT("Next element") } };
	if (Available >= 2) { Actions.Add({ EGloamKey::Act, Available > 2 ? TEXT("Next equipped pair") : TEXT("Equipped pair") }); }
	if (Recorded < Total) { Actions.Add({ EGloamKey::Mark, TEXT("Next untried") }); }
	Actions.Add({ EGloamKey::Back, TEXT("Back to pause") });
	G.Prompts(Actions, 96.f);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Rules/GloamCalling.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamReactionGuideTest, "Gloamdelve.Ui.ReactionGuide",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamReactionGuideTest::RunTest(const FString& Parameters)
{
	using E = EGloamElement;
	using Key = EGloamKey;
	using Book = FGloamReactionGuide;
	Book Guide;
	TSet<const GloamElements::FCombo*> Seen;
	TSet<int32> Orders;
	for (int32 I = 0; I < Book::Count; ++I)
	{
		const E Initial = Guide.First;
		const E Follow = Guide.Next;
		for (int32 J = 0; J < Book::Count - 1; ++J)
		{
			const auto* Pair = GloamElements::Find(Guide.First, Guide.Next);
			if (!Pair) { AddError(TEXT("Navigation chose a missing pair")); return false; }
			Seen.Add(Pair);
			Orders.Add(GloamIndex(Guide.First)*Book::Count + GloamIndex(Guide.Next));
			TestTrue(TEXT("Effect has a description"), FCString::Strlen(GloamElements::EffectText(Pair->Effect)) > 0);
			const E Chosen = Guide.Next;
			Guide.Pick(Book::SwapId);
			TestTrue(TEXT("Reversal preserves the rule"), Guide.First == Chosen && GloamElements::Find(Guide.First, Guide.Next) == Pair);
			Guide.Move(Key::Accept);
			Guide.Move(Key::Down);
		}
		TestTrue(TEXT("All nine second hits wrap"), Initial == Guide.First && Follow == Guide.Next);
		Guide.Move(Key::Up);
		Guide.Move(Key::Down);
		TestTrue(TEXT("Opposite directions cancel"), Follow == Guide.Next);
		Guide.Move(Key::Next);
	}
	TestEqual(TEXT("Each canonical reaction"), Seen.Num(), GloamElements::All().Num());
	TestEqual(TEXT("Both orders"), Orders.Num(), 90);
	TestFalse(TEXT("Never react with the same element"), Guide.Pick(Book::NextId + GloamIndex(Guide.First)));
	TestTrue(TEXT("Mouse can choose first and second"), Guide.Pick(Book::FirstId+GloamIndex(E::Brine))
		&& Guide.Pick(Book::NextId+GloamIndex(E::Volt)) && Guide.First == E::Brine && Guide.Next == E::Volt);
	TestFalse(TEXT("No shortcut on an empty bar"), Guide.Move(Key::Act));
	Seen.Reset();
	for (int32 I = 0; I < 45; ++I)
	{
		TestTrue(TEXT("Y jumps to an unseen pair"), Guide.Move(Key::Mark));
		const auto* Pair = GloamElements::Find(Guide.First,Guide.Next);
		if (!Pair || Seen.Contains(Pair)) { AddError(TEXT("Missing pair repeated early")); return false; }
		Seen.Add(Pair);
		const int32 A = GloamIndex(Pair->A), B = GloamIndex(Pair->B);
		Guide.Times[A][B] = Guide.Times[B][A] = 1;
		Guide.Move(Key::Accept);
	}
	TestFalse(TEXT("No unseen combination remains"),Guide.Move(Key::Mark));

	UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
	FGloamHeroSave Save;
	Save.Id = FGuid::NewGuid();
	Save.HeroName = TEXT("Test");
	Save.HeroSeed = 473;
	Save.Level = 35;
	for (int32 I = 0; I < GloamCount<EGloamHeroClass>(); ++I)
	{
		Save.HeroClass = static_cast<EGloamHeroClass>(I);
		Hero->LoadFrom(Save);
		const auto Inputs = Hero->Data().Buttons;
		Guide.Read(*Hero, true);
		TestFalse(TEXT("No borrowed skills before a calling"), Guide.bBorrowed);
		TestTrue(TEXT("Initial combination is legal"), GloamElements::Find(Guide.First, Guide.Next) != nullptr);
		if (Guide.Available >= 2)
		{
			TSet<const GloamElements::FCombo*> Ready;
			const int32 Total = Guide.Available * (Guide.Available - 1) / 2;
			for (int32 Turn = 0; Turn < Total; ++Turn)
			{
				TestTrue(TEXT("Shortcut always selects two bound elements"),
					Guide.Move(Key::Act) && Guide.Has(Guide.First) && Guide.Has(Guide.Next));
				Ready.Add(GloamElements::Find(Guide.First, Guide.Next));
			}
			TestEqual(TEXT("All current pairs cycle exactly once"), Ready.Num(), Total);
		}
		TestTrue(TEXT("The hotbar is unchanged"), Inputs == Hero->Data().Buttons);
	}
	Save.HeroClass = EGloamHeroClass::Wizard;
	Hero->LoadFrom(Save);
	FGloamLens Lens;
	Lens.Kind = EGloamLens::Ember;
	TestTrue(TEXT("Fire lens on the basic attack"), Hero->AddLens(Lens) && Hero->SetLens(EGloamSpell::LampDart, 0, 0));
	Guide.Read(*Hero, false);
	TestTrue(TEXT("Show the lensed basic on RT"), Guide.First == E::Ember && Guide.Bar[GloamIndex(E::Ember)].Input == EGloamInput::Basic);
	const TArray<EGloamSpell> Three = { EGloamSpell::AnchorToss, EGloamSpell::BellSlam, EGloamSpell::DeepToll };
	TestTrue(TEXT("Take a second calling"), Hero->Change([&Three](FGloamHeroSave& S)
		{ return GloamCalling::Choose(S, EGloamHeroClass::Bellwarden, Three); }));
	Guide.Read(*Hero, true);
	TestTrue(TEXT("Reading the raised second hand"), Guide.bBorrowed);
	for (int32 I = 1; I <= GloamConst::SpellButtons; ++I)
	{
		const auto Expected = I <= 3 ? Three[I-1] : Hero->SpellOn(I-1);
		TestTrue(TEXT("Only X, Y and RB switch hands"), Book::Bound(*Hero, Guide.bBorrowed, I) == Expected);
	}
	return true;
}
#endif
