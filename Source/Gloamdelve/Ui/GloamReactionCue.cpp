#include "Ui/GloamReactionCue.h"
#include "Foes/GloamFoeHand.h"
#include "GloamController.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamSkillHits.h"
#include "Rules/GloamDiscoveries.h"
#include "World/GloamDailyDive.h"
#include "GloamWizard.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamSecondHand.h"
#include "Ui/GloamElementMark.h"
#include "Ui/GloamHandPlates.h"
#include "Ui/GloamHeroParts.h"
#if !UE_BUILD_SHIPPING
#include "Gloamdelve.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif

namespace GloamReactionCue
{
	using E = EGloamElement;

	struct FAnswer
	{
		const GloamElements::FCombo* Pair = nullptr;
		const GloamElements::FCombo* Goal = nullptr;
		E Next = E::Count;
		EGloamInput Input = EGloamInput::Count;

		void Consider(const GloamElements::FPrimer& Window, E Kind, EGloamInput Key, const FGloamSpellNumbers& Stats,
			float Gap, bool bReady)
		{
			if (!bReady || Stats.Damage <= 0.f || FMath::Max(Stats.Range, Stats.Radius) < Gap) { return; }
			const auto* Pick = Window.Preview(Kind);
			// A ready pinned pair wins. Fall back to the highest bonus and
			// keep the earlier button on ties, including duplicate goal skills.
			if (!Pick || (Pair && (Pair == Goal || (Pick != Goal && Pick->Extra <= Pair->Extra)))) { return; }
			Pair = Pick;
			Input = Key;
			Next = Kind;
		}
	};

	static FAnswer Suggest(const AGloamWizard& Wizard, const AGloamFoe& Foe, const UGloamHero& Hero, const FGloamHandTurn& Hand)
	{
		FAnswer Result;
		const auto* Caster = Wizard.GetCaster();
		const auto& Window = FGloamFoeHand::ReactionWindow(Foe);
		if (!Caster || !Wizard.IsUp() || Hand.Open() < 1.f || Window.Left <= 0. || Window.Wait > 0. || Window.Last == E::Count) { return Result; }
		const auto* Dive = UGloamDailyDive::Get(&Wizard);
		if (!Dive || !Dive->IsOn()) { Result.Goal = GloamDiscoveries::Pinned(Hero.Data()); }
		const float Gap = FMath::Max(0.f, static_cast<float>(FVector::Dist2D(Wizard.GetActorLocation(), Foe.GetActorLocation()) - Foe.GetSimpleCollisionRadius()));
		const UGloamSecondHand* Second = Caster->Hand();
		static_assert(GloamIndex(EGloamInput::Basic) + GloamConst::SpellButtons == GloamIndex(EGloamInput::Spell5));
		for (int32 Slot = 0; Slot <= GloamConst::SpellButtons; ++Slot)
		{
			const bool bFlips = Slot > 0 && Slot <= FGloamHandTurn::Places;
			if (bFlips && Second && Second->WaitsForAgain(Slot-1)) { continue; } // the next press already belongs to another skill
			const EGloamSpell Skill = Slot == 0 ? GloamRules::Class(Hero.HeroClass()).Spells[0]
				: bFlips ? Hand.Front(Hero,Slot-1) : Hero.SpellOn(Slot-1);
			if (Skill == EGloamSpell::None || !GloamRules::DealsHarm(Skill) || Caster->CooldownLeft(Skill) > 0.f) { continue; }
			const int32 Rank = Hero.RankOf(Skill);
			if (Rank <= 0) { continue; }
			const E Kind = Caster->ElementOf(Skill);
			if (Window.Last == Kind) { continue; }
			const EGloamInput Binding = static_cast<EGloamInput>(GloamIndex(EGloamInput::Basic) + Slot);
			Result.Consider(Window, Kind, Binding, GloamRules::Tuned(Hero.Data(),Skill,Rank), Gap, Caster->CanAfford(Skill));
		}
		return Result;
	}

	void Draw(FGloamGui& G, const AGloamWizard& Wizard, const AGloamFoe& Foe, const UGloamHero& Hero,
		const FGloamHandTurn& Hand, float Middle, float Top)
	{
		using namespace GloamStyle;
		const FAnswer Answer = Suggest(Wizard, Foe, Hero, Hand);
		if (!Answer.Pair) { return; }
		const auto& Window = FGloamFoeHand::ReactionWindow(Foe);
		const auto Color = [](E Kind) { return FMath::Lerp(GloamElementColour(Kind), Ink, .25f); };
		const FLinearColor Lead = Color(Window.Last), Follow = Color(Answer.Next);
		const float Left = Middle - 198.f;
		const float Center = Top + 23.f;
		const float Fraction = FMath::Clamp(static_cast<float>(Window.Left) / GloamElements::Window,0.f,1.f);
		const bool bPinned = Answer.Goal == Answer.Pair;
		G.Plate(Box(Left,Top,396.f,50.f),FLinearColor(.004f,.012f,.019f,.89f),bPinned?Amber:BrassDim,11.f,CutTL|CutBR,bPinned?2.5f:1.3f);
		if (bPinned)
		{
			const FVector2f Diamond[] = {{Left+382.f,Top-6.f},{Left+390.f,Top+2.f},{Left+382.f,Top+10.f},{Left+374.f,Top+2.f}};
			G.Poly(Diamond,Amber);
		}
		GloamHeroParts::ElementMark(G,Window.Last,FVector2f(Left+26.f,Center),Lead);
		G.Fit(Box(Left+49.f,Top+3.f,84.f,39.f),GloamHeroParts::ElementName(Window.Last),18.f,Lead,EGloamAlign::Left,EGloamFace::Bold);
		G.Path({FVector2f(Left+136.f,Center-6.f),FVector2f(Left+142.f,Center),FVector2f(Left+136.f,Center+6.f)},Brass,2.f);
		const FString Key = AGloamController::ButtonLabel(Answer.Input,G.bPad).ToString();
		const float End = Left + 154.f + G.Badge(Left+154.f,Center,Key,16.f,true);
		const int32 Percent = FMath::RoundToInt(GloamDiscoveries::Extra(*Answer.Pair,UGloamDailyDive::ReactionScale(&Wizard)) * 100.f);
		G.Fit(FSlateRect(End+6.f,Top+3.f,Left+384.f,Top+42.f),FString::Printf(TEXT("%s  +%d%%"), Answer.Pair->Name, Percent),
			18.f,Follow,EGloamAlign::Centre,EGloamFace::Bold);
		G.Rect(Box(Left+11.f,Top+45.f,374.f,4.f),Raised);
		G.Rect(Box(Left+11.f,Top+45.f,374.f*Fraction,4.f),Lead);
#if !UE_BUILD_SHIPPING
		static const bool bTrace=FParse::Param(FCommandLine::Get(),TEXT("GloamTraceCue"));
		if (bTrace)
		{
			UE_LOG(LogGloam,Display,TEXT("FOLLOW %s with %s for %s +%d%% left %.3f"),GloamHeroParts::ElementName(Window.Last),*Key,Answer.Pair->Name,Percent,Window.Left);
		}
#endif
	}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFollowTest, "Gloamdelve.Ui.ReactionCue.FollowUps",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamFollowTest::RunTest(const FString& Parameters)
{
	using namespace GloamReactionCue;
	using K = EGloamInput;
	FGloamSpellNumbers N;
	N.Damage=35.f;
	N.Range=430.f;
	N.Radius=250.f;
	int32 Count=0;
	for (const auto& Pair : GloamElements::All())
	{
		for (const E First : {Pair.A,Pair.B})
		{
			const E Next = First == Pair.A ? Pair.B : Pair.A;
			GloamElements::FPrimer Primer;
			FAnswer Answer;
			Answer.Consider(Primer,Next,K::Basic,N,0.f,true);
			TestFalse(TEXT("Can't start from an empty window"), !!Answer.Pair);
			Primer.Commit(First,false);
			Answer.Consider(Primer,First,K::Basic,N,0.f,true);
			Answer.Consider(Primer,Next,K::Spell2,N,431.f,true);
			Answer.Consider(Primer,Next,K::Spell3,N,430.f,false);
			FGloamSpellNumbers Buff=N;
			Buff.Damage=0.f;
			Answer.Consider(Primer,Next,K::Spell4,Buff,10.f,true);
			TestFalse(TEXT("Skip repeats, out of range, unavailable and harmless skills"), !!Answer.Pair);
			Primer.Step(1.f);
			const auto Left=Primer.Left;
			Answer.Consider(Primer,Next,K::Spell5,N,430.f,true);
			TestTrue(TEXT("Correct pair and button, no consuming the timer"), Answer.Pair==&Pair && Answer.Next==Next &&
				Answer.Input==K::Spell5 && Primer.Left==Left && Primer.Last==First);
			Answer={};
			Primer.Commit(Next,true);
			Answer.Consider(Primer,First,K::Spell5,N,10.f,true);
			TestFalse(TEXT("No extra suggestion after a reaction"),!!Answer.Pair);
			Primer.Step(GloamElements::Recovery);
			Primer.Commit(First,false);
			Primer.Step(GloamElements::Window);
			Answer.Consider(Primer,Next,K::Spell5,N,10.f,true);
			TestFalse(TEXT("Nothing after expiry"),!!Answer.Pair);
			++Count;
		}
	}
	TestEqual(TEXT("All pairs in both orders"),Count,90);
	GloamElements::FPrimer Primer;
	Primer.Commit(E::Ember,false);
	FAnswer Best;
	Best.Consider(Primer,E::Force,K::Spell1,N,250.f,true);
	Best.Consider(Primer,E::Volt,K::Spell3,N,250.f,true);
	Best.Consider(Primer,E::Volt,K::Spell4,N,250.f,true);
	TestTrue(TEXT("Largest percentage, with a stable button on a tie"),Best.Next==E::Volt && Best.Input==K::Spell3);
	Best.Goal=GloamElements::Find(E::Force,E::Ember);
	Best.Consider(Primer,E::Force,K::Spell1,N,250.f,false);
	Best.Consider(Primer,E::Force,K::Spell1,N,600.f,true);
	TestTrue(TEXT("Unavailable pin cannot displace a valid hint"),Best.Next==E::Volt);
	Best.Consider(Primer,E::Force,K::Spell1,N,250.f,true);
	Best.Consider(Primer,E::Volt,K::Spell3,N,250.f,true);
	Best.Consider(Primer,E::Force,K::Spell4,N,250.f,true);
	TestTrue(TEXT("A pin wins even at lower damage, with a stable key"),Best.Next==E::Force && Best.Input==K::Spell1 && Best.Pair==Best.Goal);
	return true;
}
#endif
