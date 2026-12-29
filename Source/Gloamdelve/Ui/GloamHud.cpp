#include "Ui/GloamHud.h"
#include "Ui/GloamReactionCue.h"
#include "Rules/GloamWeaponMatch.h"
#include "Hero/GloamFamiliar.h"
#include "Ui/GloamBossTitle.h"
#include "Ui/GloamInteractionLayout.h"
#include "Ui/GloamTradeDial.h"

#include "GloamController.h"
#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamKit.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Foes/GloamBosses.h"
#include "Foes/GloamGateActors.h"
#include "HAL/PlatformTime.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamLens.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamVigilKit.h"
#include "Hero/GloamVowHand.h"
#include "Rendering/DrawElements.h"
#include "Rules/GloamFast.h"
#include "Rules/GloamFirsts.h"
#include "Rules/GloamHarbour.h"
#include "Ui/GloamCompanionMark.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamPartsLine.h"
#include "Ui/GloamPowerMarks.h"
#include "Ui/GloamTeach.h"
#include "Ui/GloamVowMark.h"
#include "Ui/GloamWidgets.h"
#include "World/GloamDailyDive.h"
#include "World/GloamLevelLinks.h"
#include "World/GloamUsable.h"
#include "World/GloamWatches.h"

namespace GloamHudLocal
{
	// The small lines at the lower left lie over any floor there is, so they bring their own ground: dark under the words, soft at the end.
	void Ground(FGloamGui& G, float Left, float Top, float Right, float Bottom)
	{
		const FLinearColor Dark(0.004f, 0.005f, 0.006f, 0.66f);
		G.Rect(FSlateRect(Left, Top, Right, Bottom), Dark);
		G.FadeAcross(FSlateRect(Right, Top, Right + 34.f, Bottom), Dark, FLinearColor(0.004f, 0.005f, 0.006f, 0.f));
	}

	// Retain the hand's colour on the outer rim. The inset stone identifies the spell element.
	void Bezel(FGloamGui& G, const FSlateRect& R, const FLinearColor& Rim, float Open = 1.f, float Light = 1.f)
	{
		using namespace GloamStyle;
		if (Open < .04f) { return; }
		G.Plate(R, FLinearColor(.010f, .013f, .017f, .90f), Rim, 12.f * Open, CutTL | CutBR, 2.f);
		if (G.HasPicture(TEXT("T_Hud_Bezel")))
		{
			G.Picture(TEXT("T_Hud_Bezel"), FString(), R, Rim, Light);
		}
	}

	constexpr float ToastLife = 3.4f;
	constexpr float BannerLife = 3.0f;
	constexpr int32 MostNumbers = 72;
	constexpr int32 MostToasts = 5;
	constexpr float LevelLife = 3.2f;
	constexpr float StreakTime = 3.5f;         // seconds between two kills of one streak
	constexpr int32 StreakFrom = 5;            // shorter ones are not worth a word
	constexpr float BountyLinger = 9.f;        // a finished side goal leaves the view after this
	constexpr float OmenLife = 5.5f;
	constexpr float HighWaterMark = 80.f;      // where the High Water keystone begins

	// "Level 12": the hero code announces a new level with a plain banner. The level display says it better, so that one is left out.
	bool IsLevelBanner(const FString& Title)
	{
		FString Rest = Title;
		if (!Rest.RemoveFromStart(TEXT("Level "))) { return false; }
		Rest.ReplaceInline(TEXT(","), TEXT(""));
		return !Rest.IsEmpty() && Rest.IsNumeric();
	}

	// The mode reads out each omen of a floor as a message. The band of omens says the same with a picture, so those are left out.
	bool IsOmenBlurb(const FString& Line)
	{
		for (int32 i = 1; i < GloamCount<EGloamOmen>(); ++i)
		{
			if (GloamRules::OmenBlurb(static_cast<EGloamOmen>(i)).ToString() == Line) { return true; }
		}
		return false;
	}

	bool SameContract(const FGloamContractState& A, const FGloamContractState& B)
	{
		return A.Kind == B.Kind && A.Skill == B.Skill && A.Omen == B.Omen && A.Tide == B.Tide && A.Need == B.Need && A.Filings == B.Filings && A.Lens == B.Lens;
	}

	// Draws the first Share of a closed outline, starting at its first point.
	void PartOutline(FGloamGui& G, const TArray<FVector2f>& Points, float Share, const FLinearColor& Colour, float Thickness)
	{
		float Total = 0.f;
		const int32 Num = Points.Num();
		for (int32 i = 0; i < Num; ++i) { Total += FVector2f::Distance(Points[i], Points[(i + 1) % Num]); }
		float Left = Total * FMath::Clamp(Share, 0.f, 1.f);
		if (Left <= 0.5f) { return; }
		TArray<FVector2f> Line;
		Line.Add(Points[0]);
		for (int32 i = 0; i < Num && Left > 0.f; ++i)
		{
			const FVector2f A = Points[i];
			const FVector2f B = Points[(i + 1) % Num];
			const float Long = FMath::Max(0.001f, FVector2f::Distance(A, B));
			Line.Add(Long <= Left ? B : A + (B - A) * (Left / Long));
			Left -= Long;
		}
		G.Path(MoveTemp(Line), Colour, Thickness);
	}
}

// ---------------------------------------------------------------- HUD state

void UGloamHud::Restyle(FGloamFloatNumber& One) const
{
	const float Amount = One.Sum;
	if (Amount < 0.f)
	{
		One.Words = TEXT("+") + GloamStyle::Short(-Amount);
		One.Colour = GloamStyle::Teal;
		One.Size = 22.f;
		return;
	}
	One.Words = (One.bOnHero ? TEXT("-") : TEXT("")) + GloamStyle::Short(Amount);
	// Pale versions of the element colours, so the figures stay readable on dark floors.
	One.Colour = One.bOnHero ? GloamStyle::Coral : FMath::Lerp(GloamElementColour(One.Element), FLinearColor(0.9f, 0.88f, 0.8f), One.bCrit ? 0.1f : 0.5f);
	One.Size = One.bOnHero ? 25.f : One.bCrit ? 33.f : 20.f;
	if (One.bCrit) { One.Words += TEXT("!"); One.Life = 1.1f; }
	GloamImpact::StyleNumber(static_cast<EGloamForce>(One.Force), One.bCrit, One.bOnHero, One.Size, One.Life);
}

void UGloamHud::AddNumber(const FVector& At, float Amount, bool bCrit, EGloamElement Element, bool bOnHero, const TCHAR* Reaction)
{
	// Burns, spins and swarms strike many times a second. Their hits on one spot grow one figure instead of a cloud of them.
	// Amounts under a half count too: together they may come to something.
	if (!bCrit && Amount != 0.f)
	{
		constexpr float Window = 0.30f;
		constexpr float Longest = 1.2f;                 // then a new figure starts, so the old one may rise and leave
		for (int32 i = Numbers.Num() - 1; i >= 0; --i)
		{
			FGloamFloatNumber& Old = Numbers[i];
			const bool bSameKind = !Old.bCrit && Old.bOnHero == bOnHero && Old.Element == Element && (Old.Sum < 0.f) == (Amount < 0.f);
			if (!bSameKind || Old.Age > Window || Old.Held > Longest || FVector::DistSquared2D(Old.At, At) > FMath::Square(90.0)) { continue; }
			Old.Sum += Amount;
			if (Reaction) { Old.Reaction=Reaction; }
			Old.Force = FMath::Max(Old.Force, static_cast<uint8>(GloamImpact::Now()));
			Old.At = FMath::Lerp(Old.At, At, 0.5);
			Old.Age = FMath::Min(Old.Age, 0.06f);
			Restyle(Old);
			return;
		}
	}
	if (FMath::Abs(Amount) < 0.5f) { return; }
	while (Numbers.Num() >= GloamHudLocal::MostNumbers) { Numbers.RemoveAt(0); }
	FGloamFloatNumber One;
	One.At = At;
	One.Drift = FMath::FRandRange(-34.f, 34.f);
	// One caption per group, even when a cast catches many enemies at once.
	if (Reaction && !Numbers.ContainsByPredicate([Reaction](const FGloamFloatNumber& N)
		{ return N.Age<.31f && N.Reaction==Reaction; }))
	{ One.Reaction=Reaction; }
	One.Sum = Amount;
	One.Element = Element;
	One.bCrit = bCrit && Amount > 0.f;
	One.bOnHero = bOnHero;
	One.Force = static_cast<uint8>(GloamImpact::Now());
	Restyle(One);
	Numbers.Add(MoveTemp(One));
}

void UGloamHud::AddBanner(const FText& Title, const FText& Under)
{
	if (GloamHudLocal::IsLevelBanner(Title.ToString())) { return; }
	if (Banners.Num() >= 3) { Banners.RemoveAt(1); }
	FGloamBannerText One;
	One.Title = Title.ToString();
	One.Under = Under.ToString();
	One.Life = GloamHudLocal::BannerLife;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamFoe* Boss = Mode ? Mode->GetBoss() : nullptr;
	if (Boss && Boss->IsEntering() && One.Title == Boss->GetFoeName().ToString())
	{
		// The boss stands still for this long only, so its name waits for nothing else.
		One.Life = AGloamBoss::EntranceSeconds;
		One.Entrance = Boss;
		One.bEntrance = true;
		Banners.Reset();
	}
	Banners.Add(MoveTemp(One));
}

void UGloamHud::Forget()
{
	Numbers.Reset();
	Banners.Reset();
	LagHealth = 1.f;
	LagBoss = 1.f;
	WardPeak = 0.f;
	Streak = 0;
	StreakLeft = 0.f;
	LastHealth = 1.f;
	DamageEdge = {};
	BossNow.Reset();
	BossName.Reset();
	BossTraits.Reset();
	BossGone = 10.f;
	BountyKind = EGloamBounty::None;
	Map.Forget();
	OmenFloor = FIntPoint::ZeroValue;
	OmenAge = 1000.f;
	bPeek = false;
}

void UGloamHud::Peek(bool bOn)
{
	if (bOn && !MapShown()) { Map.Hurry(); }
	bPeek = bOn;
}

void UGloamHud::Demo(const FString& What)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (What == TEXT("Level") && Hero)
	{
		News = FGloamLevelNews();
		News.Level = Hero->Data().Level;
		const FGloamClassInfo& Kind = GloamRules::Class(Hero->HeroClass());
		News.Skills = { Kind.Spells[2], Kind.Spells[3] };
	}
	else if (What == TEXT("Streak"))
	{
		Streak += 7;
		StreakLeft = GloamHudLocal::StreakTime;
		StreakPop = 1.f;
	}
	else if (What == TEXT("Turn")) { Hand.Set(!Hand.bUp, false); }                          // one frame only, unless the caster agrees
	else if (What == TEXT("Again")) { Hand.Demo = (Hand.Demo + 1) & 7u; }                   // hidden plates that wait for a second press
	else if (What == TEXT("Hurt")) { DamageEdge.bPreview = !DamageEdge.bPreview; }
	else if (What == TEXT("Map"))
	{
		bool& bWhole = GloamFloorMap::Trial().bWhole;
		bWhole = !bWhole;
		bMapOpen = bWhole;
		Map.Hurry();
	}
	else if (What == TEXT("Omens"))
	{
		OmenNews = { EGloamOmen::FloodedFloor, EGloamOmen::LongNight };
		OmenAge = 0.f;
	}
	else if (What == TEXT("Contract") && Contracts.Num() > 0)
	{
		// As if one more had been counted since the last frame.
		Contracts[0].Have = FMath::Max(0, Contracts[0].Have - FMath::Max(1, FMath::DivideAndRoundUp(Contracts[0].Need, 4)));
	}
}

void UGloamHud::Step(float DeltaTime, bool bPaused)
{
	if (bPaused) { return; }
	for (int32 i = Numbers.Num() - 1; i >= 0; --i)
	{
		Numbers[i].Age += DeltaTime;
		Numbers[i].Held += DeltaTime;
		if (Numbers[i].Age >= Numbers[i].Life) { Numbers.RemoveAt(i); }
	}
	if (Banners.Num() > 0)
	{
		// The next one waiting makes the current one leave sooner.
		FGloamBannerText& Shown = Banners[0];
		Shown.Age += DeltaTime * (Banners.Num() > 1 ? 1.7f : 1.f);
		const AGloamFoe* Entering = Shown.Entrance.Get();
		if (Shown.bEntrance && (!Entering || !Entering->IsEntering())) { Shown.Age = FMath::Max(Shown.Age, Shown.Life - 0.15f); }     // skipped or over: gone in a blink
		if (Shown.Age >= Shown.Life) { Banners.RemoveAt(0); }
	}
	auto Follow = [DeltaTime](float& Lag, float Now) { Lag = Now >= Lag ? Now : FMath::Max(Now, Lag - DeltaTime * 0.55f); };
	if (const AGloamWizard* Wizard = AGloamWizard::Find(this))
	{
		const float Health = Wizard->HealthFraction();
		Follow(LagHealth, Health);
		DamageEdge.Tick(DeltaTime, LastHealth - Health, FPlatformTime::Seconds());
		LastHealth = Health;
		const float Ward = Wizard->GetWard();
		WardPeak = Ward > 0.f ? FMath::Max(WardPeak, Ward) : 0.f;
	}
	if (const UGloamHero* Hero = UGloamGameInstance::HeroOf(this)) { StepHero(DeltaTime, *Hero); }

	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamFoe* Boss = Mode ? Mode->GetBoss() : nullptr;
	if (Boss)
	{
		if (BossNow.Get() != Boss)
		{
			BossNow = Boss;
			BossAge = 0.f;
			LagBoss = 1.f;
			BossName = Boss->GetFoeName().ToString();
			BossTraits.Reset();
			for (const EGloamTrait Trait : Boss->GetSpawn().Traits)
			{
				if (!BossTraits.IsEmpty()) { BossTraits += TEXT(", "); }
				BossTraits += GloamRules::TraitName(Trait).ToString();
			}
		}
		BossAge += DeltaTime;
		BossGone = 0.f;
		Follow(LagBoss, Boss->HealthFraction());
	}
	else
	{
		BossNow.Reset();
		BossGone += DeltaTime;
		Follow(LagBoss, 0.f);
	}
	const AGloamWizard* Walker = AGloamWizard::Find(this);
	const UGloamHero* Played = UGloamGameInstance::HeroOf(this);
	if (Mode && Walker && Played)
	{
		Hand.Step(DeltaTime, *Played, *Walker);
		const bool bBusy = !Walker->IsUp() || (Walker->GetCaster() && Walker->GetCaster()->InFight()) || GloamTalkWait::IsFight(this) || Banners.Num() > 0 || News.Level > 0;
		const bool bHome = Mode->IsAtMooring();
		UGloamUi* Screens = UGloamUi::Get(this);
		if (CallingWord.Step(DeltaTime, Played->Data(), bHome, bBusy) && Screens)
		{
			Screens->Caption(GloamRules::FolkName(EGloamFolk::Orla), FGloamCallingWord::Words(Played->Data(), bHome));
		}
	}
	if (Mode)
	{
		StepMap(DeltaTime);
		StepBounty(DeltaTime, *Mode);
		StepOmens(DeltaTime, *Mode);
	}
}

void UGloamHud::StepOmens(float DeltaTime, const AGloamGameMode& Mode)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const UGloamUi* Screens = UGloamUi::Get(this);
	if (!Mode.IsFloorReady() || !Screens || Screens->IsPlayBlocked()) { return; }       // told only once it can be seen
	const FIntPoint Here(Info.Floor, Info.Seed);
	if (OmenFloor != Here)
	{
		OmenFloor = Here;
		OmenNews = Info.Omens;
		OmenAge = OmenNews.Num() > 0 && !Info.IsMooring() ? 0.f : 1000.f;
	}
	OmenAge += DeltaTime * (BossNow.IsValid() ? 4.f : 1.f);                             // a boss needs the place
}

// Small messages while a contract moves: each step of a short one, each quarter of a long one.
void UGloamHud::StepContracts(const FGloamHeroSave& Life)
{
	bool bMoved = Contracts.Num() != Life.Contracts.Num();
	for (int32 i = 0; i < Life.Contracts.Num() && i < Contracts.Num(); ++i)
	{
		const FGloamContractState& Now = Life.Contracts[i];
		const FGloamContractState& Was = Contracts[i];
		const bool bSame = GloamHudLocal::SameContract(Now, Was);
		bMoved |= !bSame || Now.Have != Was.Have;
		if (!bSame || Now.Have <= Was.Have || Was.IsDone()) { continue; }
		UGloamUi* Screens = UGloamUi::Get(this);
		if (!Screens) { continue; }
		if (!GloamFirsts::IsHere(this, EGloamFirst::Contracts)) { continue; }       // nobody has told him of them
		if (Now.IsDone()) { continue; }                                             // the mode announces that itself
		if (Now.Kind == EGloamContract::ReachFloorInTide) { continue; }             // the floor's own banner says how deep it is
		auto Quarter = [&](int32 Have) { return Have * 4 / FMath::Max(1, Now.Need); };
		if (Now.Need > 6 && Quarter(Now.Have) == Quarter(Was.Have)) { continue; }
		Screens->Toast(GloamRules::ContractLine(Now), GloamStyle::Brass);
	}
	if (bMoved) { Contracts = Life.Contracts; }
}

// Watches the level and the kills of the hero, so nobody has to report them.
void UGloamHud::StepHero(float DeltaTime, const UGloamHero& Hero)
{
	const FGloamHeroSave& Life = Hero.Data();
	if (Life.Id != HeroId)
	{
		HeroId = Life.Id;
		LastLevel = Life.Level;
		LastKills = Life.Kills;
		News = FGloamLevelNews();
		Streak = 0;
		StreakLeft = 0.f;
		Contracts = Life.Contracts;
	}
	StepContracts(Life);
	if (Life.Level > LastLevel)
	{
		if (News.Level == 0) { News = FGloamLevelNews(); }
		News.Level = Life.Level;
		News.Age = FMath::Min(News.Age, 0.3f);
		for (const EGloamSpell Spell : GloamRules::Class(Hero.HeroClass()).Spells)
		{
			const int32 Opens = GloamRules::Spell(Spell).UnlockLevel;
			if (Spell != EGloamSpell::None && Opens > LastLevel && Opens <= Life.Level) { News.Skills.AddUnique(Spell); }
		}
	}
	LastLevel = Life.Level;
	if (News.Level > 0 && Banners.Num() == 0 && OmenAge >= GloamHudLocal::OmenLife)     // it waits for its turn behind the banners and omens
	{
		News.Age += DeltaTime;
		if (News.Age >= GloamHudLocal::LevelLife) { News = FGloamLevelNews(); }
	}

	StreakPop = FMath::Max(0.f, StreakPop - DeltaTime * 4.f);
	StreakLeft = FMath::Max(0.f, StreakLeft - DeltaTime);
	if (Life.Kills > LastKills)
	{
		Streak = (StreakLeft > 0.f ? Streak : 0) + Life.Kills - LastKills;
		StreakLeft = GloamHudLocal::StreakTime;
		StreakPop = 1.f;
	}
	LastKills = Life.Kills;
	if (StreakLeft <= 0.f) { Streak = 0; }
}

void UGloamHud::StepBounty(float DeltaTime, const AGloamGameMode& Mode)
{
	const FGloamBountyState& Goal = Mode.GetBounty();
	if (Goal.Kind != BountyKind || (Goal.SecondsLeft > BountyTime))
	{
		BountyKind = Goal.Kind;
		BountyHave = Goal.Have;
		BountyTime = FMath::Max(0.f, Goal.SecondsLeft);
		BountyOver = 0.f;
	}
	BountyPop = FMath::Max(0.f, BountyPop - DeltaTime * 2.5f);
	if (Goal.Have != BountyHave) { BountyHave = Goal.Have; BountyPop = 1.f; }
	BountyOver = Goal.bDone || Goal.bFailed ? BountyOver + DeltaTime : 0.f;
}

void UGloamHud::StepMap(float DeltaTime)
{
	Map.Step(this, DeltaTime);
	LensWait -= DeltaTime;
	if (LensWait > 0.f) { return; }
	LensWait = 0.5f;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	LensHints = Hero ? GloamHeroParts::FillablePlaces(*Hero) : 0;
}

bool UGloamHud::ToScreen(const FGloamGui& G, const FVector& At, FVector2f& OutPoint) const
{
	const APlayerController* Player = GetOwningPlayer();
	FVector2D Pixels;
	if (!GloamFast::ToPixels(Player, At, Pixels)) { return false; }
	OutPoint = G.FromPixels(Pixels);
	return OutPoint.X > -80.f && OutPoint.X < G.Wide + 80.f && OutPoint.Y > -80.f && OutPoint.Y < G.High + 80.f;
}

// ---------------------------------------------------------------- HUD parts

int32 UGloamHud::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 Top = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Mode || !Wizard || !Hero || !GloamFloorMap::IsSomewhere(Mode->GetFloorInfo())) { return Top; }

	FGloamGui G(AllottedGeometry, OutDrawElements, Top, EGloamFit::Hud);
	G.Ui = UGloamUi::Get(this);
	const AGloamController* Player = AGloamController::Find(this);
	G.bPad = !Player || Player->IsUsingPad();
	G.Time = FPlatformTime::Seconds();

	GloamFast::OpenView(GetOwningPlayer());         // once, for every bar and number below
	DrawFoeBars(G, *Mode);
	GloamCompanionMark::Draw(G, this);
	GloamPowerMarks::Draw(G, this);
	DrawNumbers(G);
	DrawEdges(G, *Wizard);
	if (MapShown()) { Map.DrawLarge(G, *Mode, *Wizard, bPeek); }
	DrawLamp(G, *Wizard, *Hero);
	DrawXp(G, *Hero);
	FText Verb;
	const bool bCanUse = Wizard->IsUp() && Mode->GetInteractPrompt(Wizard, Verb);
	const bool bShowingPrompt = bCanUse && !GloamTradeDial::HidesPrompt(this);
	GloamPartsLine::Draw(G, this, bShowingPrompt);
	DrawSpells(G, *Wizard, *Hero, bCanUse);
	DrawFloor(G, *Mode, *Wizard, *Hero);
	DrawBoss(G, Mode->GetBoss());
	const bool bOmens = DrawOmenNews(G, Mode->GetFloorInfo());
	const bool bBar = BossNow.IsValid() || (!BossName.IsEmpty() && BossGone < 1.6f);
	const bool bOpening = Banners.Num() && GloamBossTitle::AbovePlay(G.Wide, Banners[0].bEntrance, bBar, bOmens);
	DrawLocked(G, *Wizard, bBar ? 180.f : bOmens ? 220.f : bOpening ? GloamBossTitle::OpeningLock : 44.f);
	DrawStreak(G);
	if (bShowingPrompt) { DrawPrompt(G, Verb.ToString()); }
	GloamTradeDial::Draw(G, this, bCanUse);
	GloamTeach::Draw(G, this);
	if (Banners.Num() > 0) { DrawBanner(G); }
	else if (!bOmens) { DrawLevel(G, *Hero); }
	return G.Finish();
}

void UGloamHud::DrawFoeBars(FGloamGui& G, const AGloamGameMode& Mode) const
{
	for (const TWeakObjectPtr<AGloamFoe>& Weak : Mode.GetFoes())
	{
		const AGloamFoe* Foe = Weak.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBoss() || Foe->HealthFraction() >= 0.999f) { continue; }
		FVector2f At;
		if (!ToScreen(G, Foe->GetActorLocation() + FVector(0.0, 0.0, Foe->GetSimpleCollisionHalfHeight() + 45.0), At)) { continue; }
		const bool bElite = Foe->IsElite();
		const float Half = bElite ? 58.f : 32.f;
		const float Tall = bElite ? 9.f : 6.f;
		const FSlateRect R(At.X - Half, At.Y - Tall, At.X + Half, At.Y);
		G.Rect(GloamStyle::Grow(R, 2.f), FLinearColor(0.f, 0.f, 0.f, 0.75f));
		G.Rect(FSlateRect(R.Left, R.Top, R.Left + Half * 2.f * FMath::Clamp(Foe->HealthFraction(), 0.f, 1.f), R.Bottom),
			bElite ? GloamStyle::Brass : FLinearColor(0.50f, 0.17f, 0.12f));
		const float Under = GloamGuard::DrawBar(G, R, *Foe);     // trial: 0 while Gloam.Trial.Guard is off
		float Mark = R.Left + 3.f;
		auto Pip = [&](bool bOn, EGloamElement Element)
		{
			if (!bOn) { return; }
			G.Rect(GloamStyle::Box(Mark, R.Bottom + 4.f + Under, 9.f, 4.f), GloamElementColour(Element));
			Mark += 12.f;
		};
		Pip(Foe->IsScorched(), EGloamElement::Ember);
		Pip(Foe->IsChilled(), EGloamElement::Brine);
		Pip(Foe->IsJolted(), EGloamElement::Volt);
		if (bElite)
		{
			G.Shadowed(At.X, R.Top - 30.f, Foe->GetFoeName().ToString(), 16.f, GloamStyle::Ink, EGloamAlign::Centre, EGloamFace::Bold);
		}
	}
}

void UGloamHud::DrawNumbers(FGloamGui& G) const
{
	for (const FGloamFloatNumber& One : Numbers)
	{
		FVector2f At;
		if (!ToScreen(G, One.At, At)) { continue; }
		const float T = One.Age / One.Life;
		const float Rise = 74.f * (1.f - FMath::Square(1.f - T));
		const float A = T > 0.65f ? (1.f - T) / 0.35f : 1.f;
		// Few sizes only: every size of every letter is drawn into the font texture once.
		float Size = One.Size;
		if (One.bCrit) { Size = One.Age < 0.05f ? 48.f : One.Age < 0.10f ? 42.f : One.Age < 0.15f ? 37.f : One.Size; }
		else if (One.Held > One.Age + 0.01f && One.Age < 0.12f) { Size += 3.f; }       // it has just grown
		const FVector2f Spot(At.X + One.Drift * T, At.Y - 24.f - Rise);
		if (One.bCrit && One.Age < 0.22f)
		{
			// Short rays behind the figure of a crit.
			const float Burst = One.Age / 0.22f;
			const FVector2f Mid(Spot.X, Spot.Y + 28.f);
			for (int32 i = 0; i < 8; ++i)
			{
				const float Turned = 22.5f + 45.f * i;
				G.Line(GloamStyle::Around(Mid, 34.f + 26.f * Burst, Turned), GloamStyle::Around(Mid, 48.f + 44.f * Burst, Turned), GloamStyle::WithAlpha(One.Colour, 0.8f * (1.f - Burst)), 3.f);
			}
		}
		G.Shadowed(Spot.X, Spot.Y, One.Words, Size, GloamStyle::WithAlpha(One.Colour, A), EGloamAlign::Centre, EGloamFace::Bold);
		if (!One.Reaction.IsEmpty())
		{
			G.Shadowed(Spot.X, Spot.Y-20.f, One.Reaction, 15.f, GloamStyle::WithAlpha(One.Colour,A), EGloamAlign::Centre, EGloamFace::Bold);
		}
	}
}

// Nearby hits share one red edge. At low health the edge rises slowly and subsides.
void UGloamHud::DrawEdges(FGloamGui& G, const AGloamWizard& Wizard) const
{
	if (!Wizard.IsUp()) { return; }
	const float A = DamageEdge.Alpha(Wizard.HealthFraction(), G.Time);
	if (A < 0.005f) { return; }
	const FLinearColor Edge(0.75f, 0.06f, 0.05f, A);
	const FLinearColor Clear(0.75f, 0.06f, 0.05f, 0.f);
	const float Deep = FMath::Min(260.f, G.Wide * 0.16f);
	const float Tall = Deep * 0.7f;
	G.FadeAcross(FSlateRect(0.f, 0.f, Deep, G.High), Edge, Clear);
	G.FadeAcross(FSlateRect(G.Wide - Deep, 0.f, G.Wide, G.High), Clear, Edge);
	G.Fade(FSlateRect(0.f, 0.f, G.Wide, Tall), Edge, Clear);
	G.Fade(FSlateRect(0.f, G.High - Tall, G.Wide, G.High), Clear, Edge);
}

void UGloamHud::DrawStreak(FGloamGui& G) const
{
	using namespace GloamStyle;
	if (Streak < GloamHudLocal::StreakFrom || StreakLeft <= 0.f) { return; }
	const float A = FMath::Min(1.f, StreakLeft / 0.4f);
	const FString Count = FString::FromInt(Streak);
	const float Size = StreakPop > 0.6f ? 58.f : StreakPop > 0.25f ? 52.f : 48.f;
	const float Y = 176.f;
	const float Long = G.Measure(Count, 48.f, EGloamFace::Bold).X;
	G.Shadowed(48.f, Y - (Size - 48.f), Count, Size, WithAlpha(Streak >= 25 ? Coral : Amber, A), EGloamAlign::Left, EGloamFace::Bold);
	G.Shadowed(66.f + Long, Y + 34.f, TEXT("in a row"), 20.f, WithAlpha(Ink, A), EGloamAlign::Left, EGloamFace::Bold);
	const FSlateRect Bar = Box(50.f, Y + 86.f, 190.f, 6.f);
	G.Rect(Grow(Bar, 2.f), FLinearColor(0.f, 0.f, 0.f, 0.65f * A));
	G.Rect(FSlateRect(Bar.Left, Bar.Top, Bar.Left + 190.f * FMath::Clamp(StreakLeft / GloamHudLocal::StreakTime, 0.f, 1.f), Bar.Bottom), WithAlpha(Brass, A));
}

// What hangs over this floor, told once on arrival: a band at the top, clear of the fight.
bool UGloamHud::DrawOmenNews(FGloamGui& G, const FGloamFloorInfo& Info) const
{
	using namespace GloamStyle;
	if (OmenNews.Num() == 0 || OmenAge >= GloamHudLocal::OmenLife || BossNow.IsValid()) { return false; }
	const float In = FMath::Clamp(OmenAge / 0.4f, 0.f, 1.f);
	const int32 Count = FMath::Min(2, OmenNews.Num());
	const float X = G.Wide * 0.5f;
	const float Top = 62.f;
	const float Deep = 132.f;
	const float Each = 480.f;
	const float Half = (Each * Count * 0.5f + 70.f) * (0.7f + 0.3f * In);
	G.Alpha = FMath::Min(In, FMath::Clamp((GloamHudLocal::OmenLife - OmenAge) / 0.6f, 0.f, 1.f));
	const FLinearColor Dark(0.f, 0.f, 0.f, 0.72f);
	const FLinearColor Clear(0.f, 0.f, 0.f, 0.f);
	const FSlateRect Left(X - Half, Top, X - Half * 0.6f, Top + Deep);
	const FSlateRect Right(X + Half * 0.6f, Top, X + Half, Top + Deep);
	G.FadeAcross(Left, Clear, Dark);
	G.Rect(FSlateRect(Left.Right, Top, Right.Left, Top + Deep), Dark);
	G.FadeAcross(Right, Dark, Clear);
	for (const float Y : { Top, Top + Deep - 2.f })
	{
		G.FadeAcross(FSlateRect(X - Half, Y, X, Y + 2.f), WithAlpha(Brass, 0.f), Brass);
		G.FadeAcross(FSlateRect(X, Y, X + Half, Y + 2.f), Brass, WithAlpha(Brass, 0.f));
	}
	for (int32 i = 0; i < Count; ++i)
	{
		const float From = X - Each * Count * 0.5f + i * Each + 10.f;
		G.Picture(GloamHeroParts::EnumIcon(TEXT("T_Omen_"), OmenNews[i]), FString(), Box(From, Top + 18.f, 96.f, 96.f), Brass);
		G.Fit(FSlateRect(From + 112.f, Top + 14.f, From + Each - 24.f, Top + 52.f), GloamRules::OmenName(OmenNews[i]).ToString(), 25.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		G.Para(From + 112.f, Top + 54.f, Each - 136.f, GloamRules::OmenBlurb(OmenNews[i]).ToString(), 18.f, Ink, 3);
	}
	G.Alpha = 1.f;
	return true;
}

// The foe that lock-on holds: who it is, and how much is left of it.
void UGloamHud::DrawLocked(FGloamGui& G, const AGloamWizard& Wizard, float Top) const
{
	using namespace GloamStyle;
	const AGloamFoe* Foe = ::Cast<AGloamFoe>(Wizard.GetLocked());
	if (!Foe || !Foe->IsUp()) { return; }
	const float X = G.Wide * 0.5f;
	const float Half = FMath::Min(200.f, G.Wide * 0.5f - 430.f);
	if (Half < 60.f) { return; }
	const auto DrawMatch = [&](float At)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
		if (!Hero || Half < 126.f) { return; }
		if (Half >= 198.f && !MapShown() && Banners.IsEmpty())
		{
			GloamReactionCue::Draw(G, Wizard, *Foe, *Hero, Hand, X, At + 32.f);
		}
		const EGloamHurt Hurt = GloamWeaponMatch::Profile(Hero->Worn(EGloamSlot::Weapon).Base);
		const EGloamHide Hide = GloamArmoury::HideOf(Foe->GetKind());
		if (Hurt == EGloamHurt::Count || Hide == EGloamHide::None) { return; }
		const int32 Bonus = FMath::RoundToInt((GloamArmoury::HurtFactor(Hurt, Hide) - 1.f) * 100.f);
		const FString Effect = Bonus == 0 ? FString(TEXT("neutral")) : FString::Printf(TEXT("%+d%%"), Bonus);
		const FString Label = FString::Printf(TEXT("%s    /    %s    %s"), GloamWeaponMatch::Name(Hide), GloamWeaponMatch::Name(Hurt), *Effect);
		const float Width = FMath::Min(Half, 0.5f * G.Measure(Label, 17.f, EGloamFace::Bold).X + 18.f);
		G.Rect(Box(X - Width, At, 2.f * Width, 29.f), FLinearColor(0.004f, 0.01f, 0.012f, 0.83f));
		G.Fit(Box(X - Width + 7.f, At, 2.f * Width - 14.f, 29.f), Label, 17.f, Bonus > 0 ? Teal : Bonus < 0 ? Worse : Ink, EGloamAlign::Centre, EGloamFace::Bold);
	};
	if (Foe == BossNow.Get()) { DrawMatch(Top); return; } // the boss already has a full bar
	const bool bElite = Foe->IsElite();
	G.Rect(FSlateRect(X - Half - 16.f, Top - 4.f, X + Half + 16.f, Top + 52.f), FLinearColor(0.f, 0.f, 0.f, 0.42f));
	const float Name = FMath::Min(Half * 2.f - 44.f, G.Measure(Foe->GetFoeName().ToString(), 20.f, EGloamFace::Bold).X + 2.f);
	G.Fit(FSlateRect(X - Name * 0.5f, Top - 2.f, X + Name * 0.5f, Top + 28.f), Foe->GetFoeName().ToString(), 20.f, bElite ? Amber : Ink, EGloamAlign::Centre, EGloamFace::Bold);
	// Two small claws hold the name.
	for (const float Side : { -1.f, 1.f })
	{
		const FVector2f Tip(X + Side * (Name * 0.5f + 8.f), Top + 13.f);
		const FVector2f Claw[] = { Tip, Tip + FVector2f(Side * 10.f, -6.f), Tip + FVector2f(Side * 10.f, 6.f) };
		G.Poly(Claw, Brass);
	}
	const FSlateRect Bar(X - Half, Top + 32.f, X + Half, Top + 42.f);
	G.Rect(Grow(Bar, 2.f), FLinearColor(0.f, 0.f, 0.f, 0.8f));
	G.Rect(FSlateRect(Bar.Left, Bar.Top, Bar.Left + Half * 2.f * FMath::Clamp(Foe->HealthFraction(), 0.f, 1.f), Bar.Bottom), bElite ? FLinearColor(0.72f, 0.42f, 0.14f) : FLinearColor(0.72f, 0.20f, 0.13f));
	const float Extra = GloamGuard::DrawBar(G, Bar, *Foe);
	DrawMatch(Top + 52.f + Extra);
}

// What the gauge of a Wickblade or Clockwright is worth right now, and how many machines stand.
float UGloamHud::DrawKit(FGloamGui& G, const AGloamWizard& Wizard, float X, float Y) const
{
	using namespace GloamStyle;
	const UGloamSpellCaster* Caster = Wizard.GetCaster();
	const UGloamKit* Kit = Caster ? Caster->GetKit() : nullptr;
	const UGloamKit* Lent = Caster ? Caster->GetSecondKit() : nullptr;     // machines can be borrowed
	if (!Kit && !Lent) { return Y; }
	for (const UGloamKit* ActiveKit : { Kit, Lent })
	{
		const UGloamVigilKit* Vigil = ::Cast<UGloamVigilKit>(ActiveKit);
		if (!Vigil) { continue; }
		const FString Label = Vigil->Meter();
		if (Label.IsEmpty()) { continue; }
		const EGloamHeroClass Which = ActiveKit == Kit ? Wizard.HeroClass() : Caster->GetSecondClass();
		GloamHudLocal::Ground(G, X - 9.f, Y - 3.f, X + 147.f, Y + 29.f);
		G.Disc(FVector2f(X + 7.f, Y + 12.f), 5.f, GloamRules::Class(Which).GaugeColour);
		G.Shadowed(X + 21.f, Y, Label, 18.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		Y -= 32.f;
	}
	const float More = Kit ? Kit->BuildFactor() - 1.f : 0.f;
	if (FMath::Abs(More) >= 0.005f)
	{
		GloamHudLocal::Ground(G, X - 9.f, Y - 3.f, X + 118.f, Y + 29.f);
		G.Shadowed(X, Y, FString::Printf(TEXT("%s%d%% damage"), More > 0.f ? TEXT("+") : TEXT("-"), FMath::RoundToInt32(FMath::Abs(More) * 100.f)), 18.f, More > 0.f ? Amber : Worse, EGloamAlign::Left, EGloamFace::Bold);
		Y -= 32.f;
	}
	const int32 Machines = (Kit ? Kit->CountMachines() : 0) + (Lent ? Lent->CountMachines() : 0);
	if (Machines > 0)
	{
		GloamHudLocal::Ground(G, X - 9.f, Y - 3.f, X + 130.f, Y + 29.f);
		const FVector2f Hub(X + 13.f, Y + 14.f);
		const float Turned = static_cast<float>(FMath::Fmod(G.Time * 40.0, 360.0));
		for (int32 i = 0; i < 8; ++i) { G.Line(Around(Hub, 8.f, Turned + i * 45.f), Around(Hub, 13.f, Turned + i * 45.f), Brass, 4.f); }
		G.Arc(Hub, 8.f, 0.f, 360.f, Brass, 4.f);
		G.Shadowed(X + 34.f, Y, Machines == 1 ? FString(TEXT("1 machine")) : FString::Printf(TEXT("%d machines"), Machines), 18.f, Ink);
		Y -= 32.f;
	}
	return Y;
}

bool UGloamHud::DrawLevel(FGloamGui& G, const UGloamHero& Hero) const
{
	using namespace GloamStyle;
	if (News.Level <= 0) { return false; }
	const float In = FMath::Clamp(News.Age / 0.3f, 0.f, 1.f);
	const float A = FMath::Min(In, FMath::Clamp((GloamHudLocal::LevelLife - News.Age) / 0.6f, 0.f, 1.f));
	const float X = G.Wide * 0.5f;
	const float Top = G.High * 0.075f;
	const TCHAR* const Skill = GloamClassText::Skill(Hero.HeroClass());

	const int32 Rows = FMath::Min(2, News.Skills.Num());
	const float Deep = 126.f + Rows * 68.f;
	const float Half = 470.f * (0.6f + 0.4f * In);
	G.Alpha = A;
	const FLinearColor Dark(0.f, 0.f, 0.f, 0.70f);
	const FLinearColor Clear(0.f, 0.f, 0.f, 0.f);
	G.FadeAcross(FSlateRect(X - Half, Top, X, Top + Deep), Clear, Dark);
	G.FadeAcross(FSlateRect(X, Top, X + Half, Top + Deep), Dark, Clear);
	for (const float Y : { Top, Top + Deep - 2.f })
	{
		G.FadeAcross(FSlateRect(X - Half, Y, X, Y + 2.f), WithAlpha(Brass, 0.f), Brass);
		G.FadeAcross(FSlateRect(X, Y, X + Half, Y + 2.f), Brass, WithAlpha(Brass, 0.f));
	}

	// The number sits in a ring of teeth that turns once as it arrives.
	const FVector2f Hub(X, Top + 62.f);
	const float Turned = 90.f * FMath::Square(1.f - FMath::Clamp(News.Age / 0.9f, 0.f, 1.f));
	for (int32 i = 4; i > 0; --i) { G.Disc(Hub, 22.f * i, WithAlpha(Amber, 0.05f)); }
	G.Disc(Hub, 45.f, Night);
	G.Arc(Hub, 45.f, 0.f, 360.f, Brass, 4.f);
	for (int32 i = 0; i < 16; ++i) { G.Line(Around(Hub, 46.f, Turned + i * 22.5f), Around(Hub, 53.f, Turned + i * 22.5f), Brass, 5.f); }
	G.Fit(FSlateRect(Hub.X - 38.f, Hub.Y - 38.f, Hub.X + 38.f, Hub.Y + 38.f), FString::FromInt(News.Level), 36.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
	G.Text(X - 76.f, Top + 38.f, TEXT("NEW"), 30.f, Amber, EGloamAlign::Right, EGloamFace::Bold, 80);
	G.Text(X + 76.f, Top + 38.f, TEXT("LEVEL"), 30.f, Amber, EGloamAlign::Left, EGloamFace::Bold, 80);

	float Y = Top + 126.f;
	for (int32 i = 0; i < Rows; ++i)
	{
		const FGloamSpellInfo& Row = GloamRules::Spell(News.Skills[i]);
		const FString Words = FString::Printf(TEXT("New %s: %s"), Skill, *Row.Name.ToString());
		const float Long = G.Measure(Words, 23.f, EGloamFace::Bold).X;
		const float From = X - (Long + 76.f) * 0.5f;
		G.SpellPicture(News.Skills[i], Box(From, Y, 62.f, 62.f));
		G.Text(From + 76.f, Y + 12.f, Words, 23.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		Y += 68.f;
	}
	G.Alpha = 1.f;
	return true;
}

void UGloamHud::DrawLamp(FGloamGui& G, const AGloamWizard& Wizard, const UGloamHero& Hero) const
{
	using namespace GloamStyle;
	const float X = 112.f;                      // middle of the lamp
	const float Low = G.High - 78.f;            // bottom of the glass
	const float Top = Low - 158.f;
	const TArray<FVector2f> Glass = { FVector2f(X, Top), FVector2f(X + 26.f, Top), FVector2f(X + 42.f, Top + 40.f), FVector2f(X + 42.f, Low - 26.f),
		FVector2f(X + 31.f, Low), FVector2f(X - 31.f, Low), FVector2f(X - 42.f, Low - 26.f), FVector2f(X - 42.f, Top + 40.f), FVector2f(X - 26.f, Top) };

	const float Health = FMath::Clamp(Wizard.HealthFraction(), 0.f, 1.f);
	const bool bLow = Health < 0.3f;
	G.Poly(Glass, FLinearColor(0.008f, 0.010f, 0.012f, 0.88f));
	auto Fill = [&](float Share, const FLinearColor& Colour)
	{
		if (Share <= 0.f) { return; }
		G.PushClip(FSlateRect(X - 60.f, Low - (Low - Top) * Share, X + 60.f, Low + 2.f));
		G.Poly(Glass, Colour);
		G.PopClip();
	};
	if (G.HasPicture(TEXT("T_Hud_LampFrame")) && G.HasPicture(TEXT("T_Hud_LampOil")))
	{
		// Each native vector layer covers the same 128 x 232 design units.
		// Clipping only the oil leaves the metalwork and glass uninterrupted.
		const auto Bounds=Box(X-64.f,Top-56.f,128.f,232.f);
		if (LagHealth>Health) { Fill(LagHealth,WithAlpha(Worse,.82f)); }
		if (Health>0.f)
		{
			const float Surface=FMath::Lerp(Low,Top,Health);
			const float ClockSec=static_cast<float>(FMath::Fmod(G.Time,300.0));
			G.PushClip(FSlateRect(X-48.f,Surface,X+48.f,Low+2.f));
			G.Picture(TEXT("T_Hud_LampOil"),FString(),Bounds,Amber);
			if (bLow) { G.Poly(Glass,FLinearColor(.96f,.024f,.014f,.42f+.24f*G.Pulse())); }
			if (Health<.985f)
			{
				const float Half=FMath::Min(40.f,FMath::Min(25.f+.40f*(Surface-Top),30.f+.425f*(Low-Surface)));
				G.Line(FVector2f(X-Half,Surface+1.f),FVector2f(X+Half,Surface+1.f),WithAlpha(Ink,.68f),2.f);
			}
			for (int32 I=0;I<9;++I)
			{
				const float T=FMath::Frac(ClockSec*(.17f+(I%3)*.043f)+I*.387f);
				const float Y=Low-4.f-T*(Low-Top-6.f);
				if (Y<=Surface+2.f) { continue; }
				const float Drift=19.f*FMath::Sin(I*5.15f)+3.4f*FMath::Sin(T*9.f+I*2.58f);
				G.Disc(FVector2f(X+Drift,Y),1.f+.42f*(I%3),FLinearColor(1.f,.93f,.62f,.63f*FMath::Sin(UE_PI*T)));
			}
			G.PopClip();
		}
		G.Picture(TEXT("T_Hud_LampFrame"),FString(),Bounds,Brass);
	}
	else
	{
		// Plain paint remains available on platforms that cannot draw the atlas.
		if (LagHealth>Health) { Fill(LagHealth,WithAlpha(Worse,.75f)); }
		Fill(Health,bLow?Coral:Amber);
		G.Path(Glass,Brass,3.f,true);
		G.Rect(Box(X-32.f,Top-8.f,64.f,9.f),Brass);
		G.Rect(Box(X-32.f,Low,64.f,9.f),Brass);
	}

	const float Ward = Wizard.GetWard();
	if (Ward > 0.f && WardPeak > 0.f)
	{
		TArray<FVector2f> Outer;
		const FVector2f Mid(X, (Low + Top) * 0.5f);
		for (const FVector2f& P : Glass)
		{
			const FVector2f D = P - Mid;
			Outer.Add(FVector2f(P.X + (D.X > 1.f ? 9.f : D.X < -1.f ? -9.f : 0.f), P.Y + (D.Y > 0.f ? 9.f : -9.f)));
		}
		GloamHudLocal::PartOutline(G, Outer, Ward / WardPeak, GloamElementColour(EGloamElement::Force), 4.f);
	}

	// The gauge of the class, mana, Pressure or Focus: a curve down the right side of the lamp.
	const FGloamClassInfo& Kind = GloamRules::Class(Hero.HeroClass());
	const FLinearColor Gauge = Kind.GaugeColour;
	const float MaxMana = FMath::Max(1.f, Wizard.GetMaxMana());
	const float Mana = FMath::Clamp(Wizard.GetMana() / MaxMana, 0.f, 1.f);
	const FVector2f Bend(X - 24.f, (Low + Top) * 0.5f);
	G.Band(Bend,91.f,105.f,48.f,84.f,FLinearColor(0.008f,0.010f,0.016f,0.95f));
	G.Arc(Bend,91.f,48.f,84.f,BrassDim,1.f);
	const bool bHigh = Hero.Sheet().Has(EGloamKeystone::HighWater) && MaxMana > GloamHudLocal::HighWaterMark;
	const bool bAbove = bHigh && Wizard.GetMana() > GloamHudLocal::HighWaterMark;
	G.Band(Bend, 94.f, 102.f, 132.f - 84.f * Mana, 84.f * Mana, bAbove ? FMath::Lerp(Gauge, FLinearColor(1.f, 0.9f, 0.7f), 0.5f * G.Pulse()) : Gauge);
	if (bHigh)
	{
		const float Mark = 132.f - 84.f * GloamHudLocal::HighWaterMark / MaxMana;
		G.Line(Around(Bend, 89.f, Mark), Around(Bend, 109.f, Mark), bAbove ? Amber : Ink, 3.f);
	}
	G.Arc(Bend, 105.f, 48.f, 84.f, Brass, 1.5f);
	if (Mana>.01f)
	{
		G.Band(Bend,99.f,101.f,132.f-84.f*Mana,84.f*Mana,WithAlpha(Ink,.24f));
		G.Disc(Around(Bend,98.f,132.f-84.f*Mana),2.1f,Ink);
	}
	for (float Mark : {48.f,132.f})
	{
		const FVector2f Point=Around(Bend,98.f,Mark);
		G.Disc(Point,6.f,Night);
		G.Arc(Point,5.f,0.f,360.f,Brass,1.5f);
		G.Disc(Point,2.7f,Mana>0.f?Gauge:BrassDim);
	}

	const float Centre=(Low+Top)*.5f;
	const auto Label=Box(X-44.f,Centre-17.f,88.f,34.f);
	G.Plate(Label,FLinearColor(.009f,.012f,.016f,.91f),bLow?Coral:BrassDim,6.f,CutAll,1.f);
	G.Fit(Grow(Label,-2.f),Short(Wizard.GetHealth()),21.f,bLow?FLinearColor(1.f,.69f,.58f):Ink,EGloamAlign::Centre,EGloamFace::Bold);
	const float Side = X + 92.f;
	const FString Amount = FString::Printf(TEXT("%s %s"), *Short(Wizard.GetMana()), *GloamClassText::Gauge(Hero.HeroClass()));
	const FString Drink = AGloamController::ButtonLabel(EGloamInput::Tonic, G.bPad).ToString();
	const int32 Vials = FMath::Max(UGloamHarbour::MostTonics(this), Wizard.GetTonics());        // the harbour lets heroes carry more
	const float Row = Side + 14.f + Vials * 30.f + G.BadgeWidth(Drink, 13.f);
	const int32 Pots = GloamPartsLine::BrewsMost(this);
	const float WordTop = Low - 82.f;                          // the word and the vials under it keep clear of each other
	const float Shelf = Low - 34.f;
	GloamHudLocal::Ground(G, Side - 9.f, WordTop - 4.f, FMath::Max(Side + G.Measure(Amount, 18.f).X, Pots > 0 ? Row + 20.f + Pots * 26.f : Row) + 6.f, Low + 12.f);
	G.Shadowed(Side, WordTop, Amount, 18.f, FMath::Lerp(Gauge, FLinearColor(0.85f, 0.85f, 0.85f), 0.45f));
	const float Above = DrawKit(G, Wizard, Side, WordTop - 36.f);
	if (Ward > 0.f)
	{
		const FString Held = FString::Printf(TEXT("%s ward"), *Short(Ward));
		GloamHudLocal::Ground(G, Side - 9.f, Above - 3.f, Side + G.Measure(Held, 18.f).X, Above + 29.f);
		G.Shadowed(Side, Above, Held, 18.f, GloamElementColour(EGloamElement::Force));
	}

	// Tonics.
	for (int32 i = 0; i < Vials; ++i)
	{
		const float Vx = Side + 12.f + i * 30.f;
		const float Vy = Shelf;
		const TArray<FVector2f> Vial = { FVector2f(Vx - 4.f, Vy), FVector2f(Vx + 4.f, Vy), FVector2f(Vx + 4.f, Vy + 9.f), FVector2f(Vx + 10.f, Vy + 18.f),
			FVector2f(Vx + 10.f, Vy + 38.f), FVector2f(Vx - 10.f, Vy + 38.f), FVector2f(Vx - 10.f, Vy + 18.f), FVector2f(Vx - 4.f, Vy + 9.f) };
		const bool bFull = i < Wizard.GetTonics();
		const FName Bottle=bFull?FName(TEXT("T_Hud_TonicReady")):FName(TEXT("T_Hud_TonicEmpty"));
		if (G.HasPicture(Bottle))
		{
			G.Picture(Bottle,FString(),Box(Vx-13.5f,Vy-4.f,27.f,45.f),Brass);
			continue;
		}
		if (bFull) { G.Rect(FSlateRect(Vx - 9.f, Vy + 17.f, Vx + 9.f, Vy + 37.f), Amber); }
		G.Path(Vial, bFull ? Brass : BrassDim, 2.f, true);
	}
	GloamTradeDial::Flasks(G, this, Side + 12.f, Shelf, 30.f, Wizard.GetTonics());
	const float Pill = G.Badge(Side + 14.f + Vials * 30.f, Low - 14.f, Drink, 13.f);
	GloamPartsLine::Brews(G, this, Side + 34.f + Vials * 30.f + Pill, Low - 14.f);

	// States, and a reminder of unspent points.
	float Y = Top - 88.f;
	auto Tag = [&](bool bOn, const TCHAR* Word, EGloamElement Element)
	{
		if (!bOn) { return; }
		GloamHudLocal::Ground(G, 42.f, Y - 1.f, 62.f + G.Measure(Word, 18.f).X, Y + 30.f);
		G.Rect(Box(48.f, Y + 3.f, 5.f, 24.f), GloamElementColour(Element));
		G.Shadowed(62.f, Y, Word, 18.f, GloamElementColour(Element));
		Y -= 32.f;
	};
	Tag(Wizard.IsScorched(), TEXT("Scorched"), EGloamElement::Ember);
	Tag(Wizard.IsChilled(), TEXT("Chilled"), EGloamElement::Brine);
	Tag(Wizard.IsJolted(), TEXT("Jolted"), EGloamElement::Volt);
	if (BossNow.IsValid()) { return; }                         // nobody spends points while a boss stands there: the marks on the floor count
	auto Reminder = [&](const FString& Line, EGloamInput Input, bool bNextPage)
	{
		const FString Button = AGloamController::ButtonLabel(Input, G.bPad).ToString();
		const FString Next = bNextPage ? GloamNav::Label(EGloamKey::Next, G.bPad) : FString();
		const float Used = G.BadgeWidth(Button, 13.f) + (bNextPage ? 6.f + G.BadgeWidth(Next, 13.f) : 0.f);
		GloamHudLocal::Ground(G, 42.f, Y - 4.f, 58.f + Used + G.Measure(Line, 18.f).X, Y + 32.f);
		const float First = G.Badge(48.f, Y + 14.f, Button, 13.f, true);
		if (bNextPage) { G.Badge(54.f + First, Y + 14.f, Next, 13.f, true); }
		G.Shadowed(58.f + Used, Y, Line, 18.f, FMath::Lerp(Ink, Amber, G.Pulse()));
		Y -= 38.f;
	};
	auto Points = [&](int32 Count, const TCHAR* Word, EGloamInput Input, bool bNextPage = false)
	{
		if (Count > 0) { Reminder(GloamClassText::Points(Count, Word), Input, bNextPage); }
	};
	const bool bTurns = GloamPages4::IsPeekTaken(Hero.Data());      // L3 turns the hand then, and the masteries are the page after the attributes
	Points(Hero.MasteryPoints(), TEXT("mastery"), bTurns ? EGloamInput::Attributes : EGloamInput::Peek, bTurns);
	// The page of lenses comes after the skills.
	if (LensHints > 0) { Reminder(LensHints == 1 ? FString(TEXT("a lens to set")) : FString::Printf(TEXT("%d lenses to set"), LensHints), EGloamInput::Spells, true); }
	Points(Hero.Data().SpellPoints, GloamClassText::Skill(Hero.HeroClass()), EGloamInput::Spells);
	Points(Hero.Data().AttributePoints, TEXT("attribute"), EGloamInput::Attributes);
}

void UGloamHud::DrawXp(FGloamGui& G, const UGloamHero& Hero) const
{
	using namespace GloamStyle;
	const float X = G.Wide * 0.5f;
	const float Y = G.High - GloamInteractionLayout::XpAboveBase;
	const float Half = 270.f;
	const float Share = FMath::Clamp(Hero.XpFraction(), 0.f, 1.f);
	G.Rect(FSlateRect(X - Half, Y - 3.f, X + Half, Y + 3.f), FLinearColor(0.f, 0.f, 0.f, 0.7f));
	G.Rect(FSlateRect(X - Half, Y - 2.f, X - Half + Half * 2.f * Share, Y + 2.f), Amber);
	for (int32 i = 0; i <= 10; ++i)
	{
		const float Tick = X - Half + Half * 0.2f * i;
		const float Tall = i % 5 == 0 ? 9.f : 5.f;
		G.Rect(FSlateRect(Tick - 1.f, Y - Tall, Tick + 1.f, Y + Tall), Brass);
	}
	const FString Level = FString::FromInt(Hero.Data().Level);
	const float Wing = FMath::Max(30.f, G.Measure(Level, 20.f, EGloamFace::Bold).X * 0.5f + 18.f);
	constexpr float HalfLevel = GloamInteractionLayout::XpHalfHeight;
	const FSlateRect LevelPlate(X - Wing, Y - HalfLevel, X + Wing, Y + HalfLevel);
	G.Plate(LevelPlate, Night, Brass, 14.f);
	G.Fit(LevelPlate, Level, 20.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
}

void UGloamHud::DrawPlate(FGloamGui& G, const FSlateRect& R, float Cooling, float SecondsLeft, bool bShort, const FString& Label,
	const FLinearColor& ShortTint) const
{
	using namespace GloamStyle;
	if (bShort) { G.Rect(Grow(R, -3.f), FLinearColor(ShortTint.R * 0.16f, ShortTint.G * 0.16f, ShortTint.B * 0.20f, 0.70f)); }
	if (Cooling > 0.f)
	{
		G.SectorIn(Grow(R, -3.f), 360.f * FMath::Clamp(Cooling, 0.f, 1.f), FLinearColor(0.f, 0.f, 0.f, 0.72f));
		if (SecondsLeft > 0.95f)
		{
			const FVector2f Mid = MidOf(R);
			G.Disc(Mid - FVector2f(0.f, 2.f), 17.5f, FLinearColor(.002f,.004f,.006f,.86f));
			G.Fit(Grow(R, -15.f), FString::FromInt(FMath::CeilToInt32(SecondsLeft)), 21.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
		}
	}
	const float Long = G.BadgeWidth(Label, 13.f);
	G.Badge((R.Left + R.Right - Long) * 0.5f, R.Bottom, Label, 13.f);
}

void UGloamHud::DrawSpell(FGloamGui& G, const FVector2f& Middle, EGloamInput Input, EGloamSpell Spell, const AGloamWizard& Wizard, const UGloamHero& Hero,
	const FLinearColor& Rim, float Open) const
{
	using namespace GloamStyle;
	const FSlateRect R(Middle.X - 36.f * Open, Middle.Y - 36.f, Middle.X + 36.f * Open, Middle.Y + 36.f);
	const bool bHas = Spell != EGloamSpell::None;
	GloamHudLocal::Bezel(G, R, bHas ? Rim : BrassDim, Open, bHas ? 1.f : .38f);
	if (bHas) { G.SpellPicture(Spell, FSlateRect(R.Left + 5.f * Open, R.Top + 5.f, R.Right - 5.f * Open, R.Bottom - 5.f)); }
	if (Open < 1.f)
	{
		const FString Name = AGloamController::ButtonLabel(Input, G.bPad).ToString();       // the button stays where it is while the plate turns
		G.Badge(Middle.X - G.BadgeWidth(Name, 13.f) * 0.5f, R.Bottom, Name, 13.f);
		return;
	}
	DrawPlate(G, R, bHas ? Wizard.CooldownFraction(Spell) : 0.f, bHas ? Wizard.CooldownLeft(Spell) : 0.f,
		bHas && !Wizard.CanAfford(Spell), AGloamController::ButtonLabel(Input, G.bPad).ToString(), GloamRules::Class(Wizard.HeroClass()).GaugeColour);
	if (bHas)
	{
		const bool bReady = Wizard.CanAfford(Spell) && Wizard.CooldownLeft(Spell) <= 0.f;
		const auto* Caster = Wizard.GetCaster();
		const FLinearColor Stone = GloamElementColour(Caster ? Caster->ElementOf(Spell) : GloamRules::Spell(Spell).Element);
		const FVector2f P(R.Left + 8.5f, R.Top + 8.5f);
		G.Disc(P, 5.f, Night);
		G.Disc(P, 4.f, bReady ? Amber : BrassDim);
		G.Disc(P, 3.25f, bReady ? Stone : Stone * FLinearColor(.28f,.28f,.28f,1.f));
		if (bReady) { G.Disc(P - FVector2f(.9f,1.1f), 1.15f, WithAlpha(Ink,.9f)); }
	}
	GloamHandPlates::PathMark(G, Hero, Spell, R);
}

// The plates sit where the buttons sit on the pad: shoulders and triggers outside, the four face buttons between.
void UGloamHud::DrawSpells(FGloamGui& G, const AGloamWizard& Wizard, const UGloamHero& Hero, bool bCanUse) const
{
	using namespace GloamStyle;
	const float X = G.Wide - 48.f - 212.f;
	const float Y = G.High - 62.f - 122.f;
	const float Reach = 84.f;
	const float Outer = 176.f;
	const FLinearColor Rim = Hand.Rim(Hero, true);             // X, Y and RB belong to the hand that is up, the others never change
	const float Open = Hand.Open();
	DrawSpell(G, FVector2f(X - Reach, Y), EGloamInput::Spell1, Hand.Front(Hero, 0), Wizard, Hero, Rim, Open);
	DrawSpell(G, FVector2f(X, Y - Reach), EGloamInput::Spell2, Hand.Front(Hero, 1), Wizard, Hero, Rim, Open);
	DrawSpell(G, FVector2f(X + Outer, Y + 6.f), EGloamInput::Spell3, Hand.Front(Hero, 2), Wizard, Hero, Rim, Open);
	DrawSpell(G, FVector2f(X - Outer, Y + 6.f), EGloamInput::Spell4, Hero.SpellOn(3), Wizard, Hero, Brass);
	DrawSpell(G, FVector2f(X - Outer, Y - 90.f), EGloamInput::Spell5, Hero.SpellOn(4), Wizard, Hero, Brass);
	DrawSpell(G, FVector2f(X + Outer, Y - 90.f), EGloamInput::Basic, GloamRules::Class(Hero.HeroClass()).Spells[0], Wizard, Hero, Brass);
	Hand.DrawBehind(G, Hero, Wizard, FVector2f(X, Y - 176.f));

	const FSlateRect Slip(X + Reach - 36.f, Y - 36.f, X + Reach + 36.f, Y + 36.f);
	GloamHudLocal::Bezel(G, Slip, Brass);
	G.SlipPicture(Grow(Slip, -5.f));
	DrawPlate(G, Slip, Wizard.DodgeFraction(), 0.f, false, AGloamController::ButtonLabel(EGloamInput::Dodge, G.bPad).ToString());

	const FSlateRect Use(X - 36.f, Y + Reach - 36.f, X + 36.f, Y + Reach + 36.f);
	if (!bCanUse && Wizard.GetCaster() && Wizard.GetCaster()->InFight() && GloamFamiliar::Active(Hero.Data()) != GloamFamiliar::Rest)
	{
		if (const auto* Pet = Wizard.FindComponentByClass<UGloamFamiliar>())
		{
			GloamHudLocal::Bezel(G, Use, Pet->Cooldown() > 0.f ? BrassDim : Amber);
			G.Picture(GloamFamiliar::Icon(Hero.Data()), GloamFamiliar::CallName(Hero.Data()), Grow(Use,-5.f), Brass);
			DrawPlate(G, Use, Pet->Fraction(), Pet->Cooldown(), false, FString(TEXT("Hold ")) + AGloamController::ButtonLabel(EGloamInput::Interact, G.bPad).ToString());
			if (Pet->SignalProgress() > 0.f) { G.Arc(MidOf(Use),39.f,0.f,360.f*Pet->SignalProgress(),Teal,4.f); }
			return;
		}
	}
	GloamHudLocal::Bezel(G, Use, bCanUse ? Amber : BrassDim, 1.f, bCanUse ? 1.f : .38f);
	G.Fit(Grow(Use, -4.f), TEXT("Use"), 18.f, bCanUse ? Amber : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
	DrawPlate(G, Use, 0.f, 0.f, false, AGloamController::ButtonLabel(EGloamInput::Interact, G.bPad).ToString());
}

float UGloamHud::DrawBounty(FGloamGui& G, const AGloamGameMode& Mode, float Edge, float Y) const
{
	using namespace GloamStyle;
	const FGloamBountyState& Goal = Mode.GetBounty();
	if (Goal.Kind == EGloamBounty::None || BountyOver > GloamHudLocal::BountyLinger) { return Y; }
	const float Was = G.Alpha;
	G.Alpha = Was * FMath::Clamp(GloamHudLocal::BountyLinger - BountyOver, 0.f, 1.f);
	const FLinearColor Tone = Goal.bDone ? Teal : Goal.bFailed ? InkDim : FMath::Lerp(Brass, Amber, 0.35f + 0.65f * BountyPop);
	const FString Kind = StaticEnum<EGloamBounty>()->GetNameStringByValue(static_cast<int64>(Goal.Kind));
	Y += 8.f;
	G.Picture(FName(*(TEXT("T_Bounty_") + Kind)), FString(), Box(Edge - 46.f, Y, 46.f, 46.f), Brass, Goal.bFailed ? 0.45f : 1.f);
	const float Right = Edge - 56.f;
	const TArray<FString> Lines = G.Wrap(GloamRules::BountyLine(Goal).ToString(), 18.f, 280.f);
	float At = Y;
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		G.Shadowed(Right, At, Lines[i], 18.f, Tone, EGloamAlign::Right);
		At += G.LineHigh(18.f);
	}
	const bool bTimed = Goal.Kind == EGloamBounty::SwiftDescent;
	if (!Goal.bDone && !Goal.bFailed && (bTimed || Goal.Need > 1))
	{
		// Time runs out from the full bar; everything else fills it.
		const float Share = bTimed ? Goal.SecondsLeft / FMath::Max(1.f, BountyTime) : static_cast<float>(Goal.Have) / FMath::Max(1, Goal.Need);
		const FSlateRect Bar(Right - 220.f, At + 5.f, Right, At + 12.f);
		G.Rect(Grow(Bar, 2.f), FLinearColor(0.f, 0.f, 0.f, 0.7f));
		G.Rect(FSlateRect(Bar.Left, Bar.Top, Bar.Left + 220.f * FMath::Clamp(Share, 0.f, 1.f), Bar.Bottom), bTimed && Goal.SecondsLeft < 15.f ? Coral : Tone);
		At += 18.f;
	}
	G.Alpha = Was;
	return FMath::Max(Y + 50.f, At) + 4.f;
}

void UGloamHud::DrawFloor(FGloamGui& G, const AGloamGameMode& Mode, const AGloamWizard& Wizard, const UGloamHero& Hero) const
{
	using namespace GloamStyle;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const float Edge = G.Wide - 48.f;
	float Y = 36.f;
	const bool bAtHome = Info.IsMooring();
	// Keep the objective legible where a bright attack or snow crosses the text.
	G.TopShade(FSlateRect(Edge - 470.f, -2.f, G.Wide + 2.f, bAtHome ? 200.f : 352.f),
		FLinearColor(.003f,.007f,.011f,.78f));
	G.Shadowed(Edge, Y, Info.bPractice ? FString(TEXT("THE PRACTICE RAFT")) : bAtHome ? FString(TEXT("THE MOORING")) : FString::Printf(TEXT("FLOOR %d"), Info.Floor), 26.f, Brass, EGloamAlign::Right, EGloamFace::Bold, 80);
	Y += 42.f;
	if (!bAtHome)
	{
		const FString Place = GloamRules::BiomeName(Info.Biome).ToString();
		G.Shadowed(Edge, Y, Info.Tide > 0 ? FString::Printf(TEXT("%s, tide %d"), *Place, Info.Tide) : Place, 18.f, FMath::Lerp(InkDim, Ink, 0.4f), EGloamAlign::Right);
		Y += G.LineHigh(18.f) + 4.f;
		Y = DrawOmenRow(G, Info, Edge, Y);
	}
	Y = GloamWatches::DrawSign(G, Mode, Edge, Y, MapShown());              // 5-F2: the hour
	const FString Task = Mode.GetObjective().ToString();
	if (!Task.IsEmpty())
	{
		const TArray<FString> Lines = G.Wrap(Task, 18.f, 330.f);
		for (int32 i = 0; i < Lines.Num(); ++i)
		{
			G.Shadowed(Edge, Y, Lines[i], 18.f, Ink, EGloamAlign::Right);
			Y += G.LineHigh(18.f);
		}
	}
	const float Share = Mode.GetObjectiveProgress();
	if (Share >= 0.f)
	{
		Y += 6.f;
		const FSlateRect Bar(Edge - 280.f, Y, Edge, Y + 8.f);
		G.Rect(Grow(Bar, 2.f), FLinearColor(0.f, 0.f, 0.f, 0.7f));
		G.Rect(FSlateRect(Bar.Left, Bar.Top, Bar.Left + 280.f * FMath::Clamp(Share, 0.f, 1.f), Bar.Bottom), Amber);
		Y += 16.f;
	}
	if (const UGloamDailyDive* Dive = UGloamDailyDive::Get(this); Dive && Dive->IsOn())
	{
		G.Shadowed(Edge, Y + 4.f, Dive->HudLine(), 21.f, Dive->IsLate() ? Coral : Amber, EGloamAlign::Right, EGloamFace::Bold);
		Y += G.LineHigh(21.f) + 6.f;
	}
	Y = DrawBounty(G, Mode, Edge, Y);
	Y = GloamVowMark::Draw(G, this, Edge, Y, MapShown());

	const float Half = 132.f;
	if (bAtHome) { Y += 16.f; }                    // everybody is in sight there
	else if (!MapShown() && !GloamVowWorld::NoChart(this))
	{
		const FVector2f Middle(Edge - Half, Y + 12.f + Half);
		const FVector2f Frame[] = { Middle + FVector2f(0.f, -Half), Middle + FVector2f(Half, 0.f), Middle + FVector2f(0.f, Half), Middle + FVector2f(-Half, 0.f) };
		G.Poly(Frame, FLinearColor(0.006f, 0.008f, 0.010f, 0.66f));
		Map.DrawSmall(G, Mode, Wizard, Middle, Half);
		G.Path(TArray<FVector2f>(Frame, UE_ARRAY_COUNT(Frame)), Brass, 2.f, true);
		G.Badge(Edge - Half - G.BadgeWidth(AGloamController::ButtonLabel(EGloamInput::Map, G.bPad).ToString(), 13.f) * 0.5f, Middle.Y + Half,
			AGloamController::ButtonLabel(EGloamInput::Map, G.bPad).ToString(), 13.f);
		Y += 12.f + Half * 2.f + 24.f;
	}
	else { Y += 16.f; }

	if (MapShown())
	{
		for (int32 i = 0; i < FMath::Min(GloamConst::ContractCount, Contracts.Num()); ++i)
		{
			const FGloamContractState& One = Contracts[i];
			const TArray<FString> Lines = G.Wrap(GloamRules::ContractLine(One).ToString(), 18.f, 300.f);
			GloamHeroParts::ContractPicture(G, One, Box(Edge - 44.f, Y, 44.f, 44.f));
			float At = Y;
			for (int32 k = 0; k < Lines.Num(); ++k)
			{
				G.Shadowed(Edge - 56.f, At, Lines[k], 18.f, One.IsDone() ? Teal : Ink, EGloamAlign::Right);
				At += G.LineHigh(18.f);
			}
			Y = FMath::Max(Y + 48.f, At) + 8.f;
		}
		Y += 8.f;
	}

	int32 Shown = 0;
	for (const FGloamAffix& Boon : Hero.Boons())
	{
		if (Shown++ >= 6) { break; }
		G.Shadowed(Edge, Y, GloamRules::StatLineFor(Boon, Hero.HeroClass()).ToString(), 18.f, Boon.Value >= 0.f ? Teal : Worse, EGloamAlign::Right);
		Y += G.LineHigh(18.f);
	}
}

// The omens of this floor: small pictures while fighting, with their words once the map is open.
float UGloamHud::DrawOmenRow(FGloamGui& G, const FGloamFloorInfo& Info, float Edge, float Y) const
{
	using namespace GloamStyle;
	const int32 Count = FMath::Min(3, Info.Omens.Num());
	if (Count == 0) { return Y; }
	if (!MapShown())
	{
		float Right = Edge;
		for (int32 i = 0; i < Count; ++i)
		{
			G.Picture(GloamHeroParts::EnumIcon(TEXT("T_Omen_"), Info.Omens[i]), FString(), Box(Right - 32.f, Y + 2.f, 32.f, 32.f), Brass);
			Right -= 40.f;
			const FString Name = GloamRules::OmenName(Info.Omens[i]).ToString();
			G.Shadowed(Right, Y + 4.f, Name, 18.f, Brass, EGloamAlign::Right);
			Right -= G.Measure(Name, 18.f).X + 18.f;
		}
		return Y + 40.f;
	}
	for (int32 i = 0; i < Count; ++i)
	{
		G.Picture(GloamHeroParts::EnumIcon(TEXT("T_Omen_"), Info.Omens[i]), FString(), Box(Edge - 46.f, Y + 4.f, 46.f, 46.f), Brass);
		G.Shadowed(Edge - 56.f, Y, GloamRules::OmenName(Info.Omens[i]).ToString(), 18.f, Brass, EGloamAlign::Right, EGloamFace::Bold);
		float At = Y + G.LineHigh(18.f);
		const TArray<FString> Lines = G.Wrap(GloamRules::OmenBlurb(Info.Omens[i]).ToString(), 18.f, 300.f);
		for (int32 k = 0; k < Lines.Num(); ++k)
		{
			G.Shadowed(Edge - 56.f, At, Lines[k], 18.f, Ink, EGloamAlign::Right);
			At += G.LineHigh(18.f);
		}
		Y = FMath::Max(Y + 54.f, At) + 8.f;
	}
	return Y;
}

// The bar grows out of its middle when a boss wakes. After the fall it stands empty for a moment and fades.
void UGloamHud::DrawBoss(FGloamGui& G, const AGloamFoe* Boss) const
{
	using namespace GloamStyle;
	constexpr float Linger = 1.6f;
	if (BossName.IsEmpty() || (!Boss && BossGone > Linger)) { return; }
	const float A = Boss ? FMath::Clamp(BossAge / 0.3f, 0.f, 1.f) : FMath::Clamp((Linger - BossGone) / 0.7f, 0.f, 1.f);
	if (A <= 0.f) { return; }
	const float Open = Boss ? 1.f - FMath::Square(1.f - FMath::Clamp(BossAge / 0.8f, 0.f, 1.f)) : 1.f;
	const float X = G.Wide * 0.5f;
	const float Half = GloamBossTitle::HalfRoom(G.Wide) * Open;
	if (Half < 20.f) { return; }
	const float Now = Boss ? FMath::Clamp(Boss->HealthFraction(), 0.f, 1.f) : 0.f;
	G.Alpha = A;
	const AGloamBoss* Moody = ::Cast<AGloamBoss>(Boss);           // its mood in this fight, between the name and the bar
	const AGloamGateBoss* Keeper = ::Cast<AGloamGateBoss>(Boss);
	const FText Tell = Keeper ? Keeper->CombatRead() : FText::GetEmpty();
	FString Mood = !Tell.IsEmpty() ? Tell.ToString() : Moody ? Moody->MoodLine().ToString() : FString();
	if (Mood.IsEmpty() && Boss && Boss->IsEntering() && Banners.Num() && Banners[0].bEntrance && Banners[0].Entrance.Get() == Boss)
	{
		Mood = Banners[0].Under;    // including "The way back is shut" on a fight without a mood
	}
	const float Down = Mood.IsEmpty() ? 0.f : 20.f;               // room for that line
	const FSlateRect Bar(X - Half, 86.f + Down, X + Half, 106.f + Down);
	const float Intro = Moody ? GloamBossTitle::Emphasis(Moody->EntranceShare()) : 0.f;
	const float ShadeHalf = GloamBossTitle::HalfRoom(G.Wide) + 136.f;
	G.TopShade(FSlateRect(X - ShadeHalf, -2.f, X + ShadeHalf, 142.f + Down),
		FLinearColor(.003f, .008f, .013f, .72f), FGloamPainter::EShade::Title);
	const float TitleSize = 25.f + 6.f * Intro;
	const float TitleY = FMath::Min(26.f, (Mood.IsEmpty() ? 75.f : 61.f) - G.LineHigh(TitleSize));
	G.Shadowed(X, TitleY, BossName, TitleSize, Now > 0.f ? FMath::Lerp(Ink, Amber, Intro) : InkDim, EGloamAlign::Centre, EGloamFace::Bold, 60);
	if (!Mood.IsEmpty()) { G.Shadowed(X, 62.f, Mood, 16.f, Keeper && Keeper->IsOpenToCounter() ? Teal : Amber, EGloamAlign::Centre); }

	G.Plate(Grow(Bar, 6.f), FLinearColor(0.004f, 0.005f, 0.006f, 0.88f), Brass, 9.f, CutAll, 2.5f);
	const float Wide = Half * 2.f;
	G.Rect(FSlateRect(Bar.Left, Bar.Top, Bar.Left + Wide * FMath::Clamp(LagBoss, 0.f, 1.f), Bar.Bottom), WithAlpha(Ink, 0.45f));
	const bool bSecond = Moody && Moody->GetStage() > 0;
	G.Fade(FSlateRect(Bar.Left, Bar.Top, Bar.Left + Wide * Now, Bar.Bottom), bSecond ? FLinearColor(0.92f, 0.30f, 0.10f) : FLinearColor(0.72f, 0.20f, 0.13f),
		bSecond ? FLinearColor(0.50f, 0.10f, 0.05f) : FLinearColor(0.40f, 0.09f, 0.06f));
	G.Rect(FSlateRect(Bar.Left, Bar.Top + 2.f, Bar.Left + Wide * Now, Bar.Top + 5.f), FLinearColor(1.f, 0.75f, 0.6f, 0.20f));
	for (const float Tick : { 0.25f, 0.75f }) { G.Rect(FSlateRect(Bar.Left + Wide * Tick - 1.f, Bar.Bottom - 7.f, Bar.Left + Wide * Tick + 1.f, Bar.Bottom), WithAlpha(Night, 0.8f)); }
	auto Gem = [&](const FVector2f& P, float Size, const FLinearColor& Fill)
	{
		const FVector2f Shape[] = { P + FVector2f(0.f, -Size), P + FVector2f(Size, 0.f), P + FVector2f(0.f, Size), P + FVector2f(-Size, 0.f) };
		G.Poly(Shape, Fill);
		G.Path(TArray<FVector2f>(Shape, UE_ARRAY_COUNT(Shape)), Brass, 2.f, true);
	};
	const float Middle = (Bar.Top + Bar.Bottom) * 0.5f;
	if (Moody && Half > 84.f)
	{
		// Early rage moves both thresholds. A sealed boss still shows a lit gem until the actual turn.
		for (int32 Phase = 1; Phase <= 2; ++Phase)
		{
			Gem(FVector2f(Bar.Left + Wide * Moody->TurnsAt(Phase), Middle), 11.f, Moody->GetStage() >= Phase ? Night : Amber);
		}
	}
	Gem(FVector2f(Bar.Left - 14.f, Middle), 15.f, Night);
	Gem(FVector2f(Bar.Right + 14.f, Middle), 15.f, Night);

	const float Under = Down + (Boss ? GloamGuard::DrawBar(G, Bar, *Boss) : 0.f);
	float Pip = Bar.Left + 14.f;
	auto State = [&](bool bOn, const TCHAR* Word, EGloamElement Element)
	{
		if (!bOn) { return; }
		G.Rect(Box(Pip, 124.f + Under, 10.f, 10.f), GloamElementColour(Element));
		Pip += 16.f + G.Text(Pip + 16.f, 114.f + Under, Word, 16.f, GloamElementColour(Element)).X + 16.f;
	};
	if (Boss)
	{
		State(Boss->IsScorched(), TEXT("Scorched"), EGloamElement::Ember);
		State(Boss->IsChilled(), TEXT("Chilled"), EGloamElement::Brine);
		State(Boss->IsJolted(), TEXT("Jolted"), EGloamElement::Volt);
	}
	if (!BossTraits.IsEmpty() && Open > 0.95f)             // while the bar still grows there is no room for them
	{
		const float Room = Bar.Right - 14.f - Pip;
		G.Fit(FSlateRect(Pip, 114.f + Under, Bar.Right - 14.f, 142.f + Under), BossTraits, 18.f, Brass, Room > 200.f ? EGloamAlign::Right : EGloamAlign::Left);
	}
	G.Alpha = 1.f;
}

void UGloamHud::DrawPrompt(FGloamGui& G, const FString& Verb) const
{
	using namespace GloamStyle;
	const FString Name = AGloamController::ButtonLabel(EGloamInput::Interact, G.bPad).ToString();
	using namespace GloamInteractionLayout;
	const float BadgeLong = G.BadgeWidth(Name, BadgeSize);
	const float Words = FMath::Min(TextRoom(G.Wide, BadgeLong), G.Measure(Verb, VerbSize).X + 2.f);
	const float Total = BadgeLong + 14.f + Words;
	const float X = (G.Wide - Total) * 0.5f;
	const float Y = G.High - PromptAboveBase;
	G.Plate(FSlateRect(X - 18.f, Y - HalfHeight, X + Total + 20.f, Y + HalfHeight), FLinearColor(0.006f, 0.008f, 0.010f, 0.82f), BrassDim, 12.f, CutTL | CutBR);
	const float Used = G.Badge(X, Y, Name, BadgeSize, true);
	G.Fit(FSlateRect(X + Used + 14.f, Y - HalfHeight, X + Used + 16.f + Words, Y + HalfHeight), Verb, VerbSize, Ink);
}

void UGloamHud::DrawBanner(FGloamGui& G) const
{
	using namespace GloamStyle;
	if (Banners.Num() == 0) { return; }
	const FGloamBannerText& One = Banners[0];
	// Leave the centre of the arena clear during the entrance. Keep the
	// slot in the queue so later floor or level messages still wait.
	if (GloamBossTitle::AtBar(G.Wide, One.bEntrance, BossNow.IsValid() && One.Entrance.Get() == BossNow.Get(), !BossName.IsEmpty())) { return; }
	const float In = FMath::Clamp(One.Age / 0.35f, 0.f, 1.f);
	const float Leave = FMath::Clamp((One.Life - One.Age) / 0.6f, 0.f, 1.f);
	const float A = FMath::Min(In, Leave);
	const float X = G.Wide * 0.5f;
	const bool bBar = BossNow.IsValid() || (!BossName.IsEmpty() && BossGone < 1.6f);
	const bool bOmens = OmenNews.Num() > 0 && OmenAge < GloamHudLocal::OmenLife && !BossNow.IsValid();
	const bool bOpening = GloamBossTitle::AbovePlay(G.Wide, One.bEntrance, bBar, bOmens);
	const float Y = bOpening ? GloamBossTitle::OpeningTop : G.High * 0.22f;
	const float Room = bOpening ? GloamBossTitle::OpeningHalf(G.Wide) : 430.f;
	const float TextHalf = Room - 28.f;
	const float Half = Room * (0.6f + 0.4f * In);
	const FLinearColor Dark(0.f, 0.f, 0.f, 0.68f * A);
	const FLinearColor Clear(0.f, 0.f, 0.f, 0.f);
	const float Width = TextHalf * 2.f - 4.f;
	const TArray<FString> Under = One.Under.IsEmpty() ? TArray<FString>() : G.Wrap(One.Under, 20.f, Width);
	const bool bLong = G.Measure(One.Title, 40.f, EGloamFace::Bold).X > Width * 1.25f;
	const TArray<FString> Head = bLong ? G.Wrap(One.Title, 30.f, Width, EGloamFace::Bold) : TArray<FString>({ One.Title });
	const float Height = Under.Num() == 0 ? 92.f : 104.f + 28.f * Under.Num();
	const float Deep = bOpening ? FMath::Min(Height, GloamBossTitle::OpeningHeight) : Height;
	const float HeadStep = bLong ? 72.f / FMath::Max(1, Head.Num()) : 70.f;
	const float UnderStep = FMath::Min(28.f, (Deep - 92.f) / FMath::Max(1, Under.Num()));
	G.FadeAcross(FSlateRect(X - Half, Y, X, Y + Deep), Clear, Dark);
	G.FadeAcross(FSlateRect(X, Y, X + Half, Y + Deep), Dark, Clear);
	G.FadeAcross(FSlateRect(X - Half, Y, X, Y + 2.f), WithAlpha(Brass, 0.f), WithAlpha(Brass, A));
	G.FadeAcross(FSlateRect(X, Y, X + Half, Y + 2.f), WithAlpha(Brass, A), WithAlpha(Brass, 0.f));
	for (int32 Line = 0; Line < Head.Num(); ++Line)
	{
		const float LineY = bLong ? Y + 10.f + HeadStep * Line : Y + 12.f;
		G.Fit(FSlateRect(X - TextHalf, LineY, X + TextHalf, LineY + HeadStep), Head[Line], bLong ? 30.f : 40.f, WithAlpha(Amber, A), EGloamAlign::Centre, EGloamFace::Bold);
	}
	for (int32 Line = 0; Line < Under.Num(); ++Line)
	{
		const float LineY = Y + 82.f + UnderStep * Line;
		G.Fit(FSlateRect(X - TextHalf, LineY, X + TextHalf, LineY + UnderStep + 8.f), Under[Line], 20.f, WithAlpha(Ink, A), EGloamAlign::Centre);
	}
}

// ---------------------------------------------------------------- Messages and the loading cover

void UGloamCover::AddToast(const FText& Line, const FLinearColor& Colour)
{
	const FString Words = Line.ToString();
	if (Words.IsEmpty() || GloamHudLocal::IsOmenBlurb(Words)) { return; }
	if (FToast* Same = Toasts.FindByPredicate([&Words](const FToast& One) { return One.Line == Words; }))
	{
		Same->Age = FMath::Min(Same->Age, 0.2f);     // the same message again only stays longer
		return;
	}
	while (Toasts.Num() >= GloamHudLocal::MostToasts) { Toasts.RemoveAt(0); }
	FToast One;
	One.Line = Words;
	One.Colour = Colour;
	One.Life = GloamHudLocal::ToastLife + 0.04f * FMath::Clamp(Words.Len() - 40, 0, 90);
	Toasts.Add(MoveTemp(One));
}

void UGloamCover::SetCover(bool bOn, const FText& Line)
{
	bCover = bOn;
	if (bOn)
	{
		HeldTalk.Forget();
		HeldToasts.Forget();
		CoverAlpha = 1.f;
		// A line that begins with a new line is a note below the one that is there: World/GloamArrival.cpp.
		FString Words = Line.ToString();
		int32 Cut = INDEX_NONE;
		if (Words.FindChar(TEXT('\n'), Cut) && Cut == 0)
		{
			int32 Old = INDEX_NONE;
			Words = (CoverLine.FindChar(TEXT('\n'), Old) ? CoverLine.Left(Old) : CoverLine) + Words;
		}
		CoverLine = MoveTemp(Words);
	}
}

void UGloamCover::HoldToast(const FText& Line, const FLinearColor& Colour)
{
	if (GloamTalkWait::IsFight(this)) { HeldToasts.Hold(FString(), Line.ToString(), Colour); }
	else { AddToast(Line, Colour); }
}

void UGloamCover::SetCaption(const FText& Speaker, const FText& Line, bool bNow)
{
	if (!Line.IsEmpty() && !bNow && GloamTalkWait::IsFight(this))     // an empty line ends the one that is shown; what others still want to say keeps waiting
	{
		HeldTalk.Hold(Speaker.ToString(), Line.ToString());
		return;
	}
	bCaptionNow = bNow;
	CaptionName = Speaker.ToString();
	CaptionLine = Line.ToString();
	CaptionAge = 0.f;
	CaptionLife = CaptionLine.IsEmpty() ? 0.f : 2.5f + 0.055f * CaptionLine.Len();      // long enough to read it twice
}

void UGloamCover::Step(float DeltaTime)
{
	const bool bFight = GloamTalkWait::IsFight(this);
	if (!CaptionLine.IsEmpty() && !bCaptionNow && bFight && CaptionLife - CaptionAge > 0.4f)
	{
		// Somebody attacks in the middle of a line: it leaves the picture, and comes again when there was no time to read it.
		if (CaptionAge < CaptionLife * 0.6f) { HeldTalk.Hold(CaptionName, CaptionLine); }
		CaptionLife = CaptionAge + 0.4f;
	}
	if (!CaptionLine.IsEmpty() && (CaptionAge += DeltaTime) >= CaptionLife) { CaptionLine.Reset(); }
	if (!bMenuOpen && !bCover)
	{
		FGloamHeldTalk::FLine Next;
		if (HeldTalk.Step(DeltaTime, bFight, CaptionLine.IsEmpty(), Next)) { SetCaption(FText::FromString(Next.Name), FText::FromString(Next.Words)); }
		if (HeldToasts.Step(DeltaTime, bFight, Toasts.Num() < 2, Next)) { AddToast(FText::FromString(Next.Words), Next.Colour); }
	}
	if (!bCover) { CoverAlpha = FMath::Max(0.f, CoverAlpha - DeltaTime * 2.6f); }
	for (int32 i = Toasts.Num() - 1; i >= 0; --i)
	{
		Toasts[i].Age += DeltaTime;
		if (Toasts[i].Age >= Toasts[i].Life) { Toasts.RemoveAt(i); }
	}
}

// What somebody says. In play low in the middle, above the button prompt; on a page of the Mooring in its head line.
void UGloamCover::DrawCaption(FGloamGui& G) const
{
	using namespace GloamStyle;
	if (CaptionLine.IsEmpty()) { return; }
	const bool bPage = Screen == EGloamScreen::Bell || Screen == EGloamScreen::Stash || Screen == EGloamScreen::Bench || Screen == EGloamScreen::Trader
		|| Screen == EGloamScreen::LensGrinder || Screen == EGloamScreen::Contracts || Screen == EGloamScreen::Craft;
	const bool bBench = Screen == EGloamScreen::Bench || Screen == EGloamScreen::Craft;      // tabs stand at the top there
	if (bMenuOpen && !bPage) { return; }
	// The letters grow smaller before a word is lost: two rows of the largest size on a page, three in play.
	const float Largest = bPage ? 19.f : 23.f;
	const float Room = bBench ? 740.f : bPage ? 860.f : 900.f;
	const float Size = FMath::Max(14.f, G.SizeIn(FVector2f(Room, G.LineHigh(Largest) * (bPage ? 2.f : 3.f)), CaptionLine, Largest));
	const TArray<FString> Lines = G.Wrap(CaptionLine, Size, Room);
	const int32 Count = Lines.Num();
	if (Count == 0) { return; }
	G.Alpha = FMath::Min(FMath::Clamp(CaptionAge / 0.2f, 0.f, 1.f), FMath::Clamp((CaptionLife - CaptionAge) / 0.4f, 0.f, 1.f));
	const float LineStep = G.LineHigh(Size);
	const float Head = CaptionName.IsEmpty() ? 0.f : 28.f;
	const float Tall = Head + Count * LineStep;
	const float X = bBench ? G.Wide * 0.5f - 529.f : bPage ? G.Wide * 0.5f + 60.f : G.Wide * 0.5f;
	float Y = bBench ? G.High - 140.f - Tall * 0.5f : bPage ? FMath::Max(6.f, 52.f - Tall * 0.5f) : G.High - 216.f - Tall;
	if (!bPage)
	{
		float Long = 0.f;
		for (int32 i = 0; i < Count; ++i) { Long = FMath::Max(Long, G.Measure(Lines[i], Size).X); }
		const float Half = Long * 0.5f + 40.f;
		const FLinearColor Dark(0.f, 0.f, 0.f, 0.66f);
		const FLinearColor Clear(0.f, 0.f, 0.f, 0.f);
		G.FadeAcross(FSlateRect(X - Half - 80.f, Y - 8.f, X - Half + 30.f, Y + Tall + 8.f), Clear, Dark);
		G.Rect(FSlateRect(X - Half + 30.f, Y - 8.f, X + Half - 30.f, Y + Tall + 8.f), Dark);
		G.FadeAcross(FSlateRect(X + Half - 30.f, Y - 8.f, X + Half + 80.f, Y + Tall + 8.f), Dark, Clear);
	}
	if (Head > 0.f) { G.Text(X, Y, CaptionName, 18.f, Brass, EGloamAlign::Centre, EGloamFace::Bold); }
	Y += Head;
	for (int32 i = 0; i < Count; ++i)
	{
		G.Shadowed(X, Y, Lines[i], Size, Ink, EGloamAlign::Centre);
		Y += LineStep;
	}
	G.Alpha = 1.f;
}

int32 UGloamCover::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace GloamStyle;
	const int32 Top = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	if (CoverAlpha <= 0.f && Toasts.Num() == 0 && CaptionLine.IsEmpty()) { return Top; }

	FGloamGui G(AllottedGeometry, OutDrawElements, Top, EGloamFit::Hud);
	G.Time = FPlatformTime::Seconds();
	DrawCaption(G);
	if (CoverAlpha > 0.f)
	{
		G.Alpha = CoverAlpha;
		G.Cover(FLinearColor(0.f, 0.f, 0.f), FLinearColor(0.004f, 0.005f, 0.006f));
		const FVector2f Mid(G.Wide * 0.5f, G.High * 0.44f);
		const float Spin = static_cast<float>(FMath::Fmod(G.Time * 40.0, 360.0));
		FString CoverHead, CoverNote;
		if (!CoverLine.Split(TEXT("\n"), &CoverHead, &CoverNote)) { CoverHead = CoverLine; }
		G.Lantern(Mid, 150.f, Amber, G.Pulse());
		G.Arc(Mid, 130.f, 0.f, 360.f, BrassDim, 2.f);
		G.Arc(Mid, 130.f, Spin, 70.f, Brass, 4.f);
		G.Disc(Around(Mid, 130.f, Spin + 70.f), 7.f, Amber);
		G.Fit(Box(G.Wide * 0.5f - 600.f, G.High * 0.44f + 170.f, 1200.f, 44.f), CoverHead, 24.f, Ink, EGloamAlign::Centre);
		if (!CoverNote.IsEmpty()) { G.Fit(Box(G.Wide * 0.5f - 700.f, G.High * 0.44f + 222.f, 1400.f, 36.f), CoverNote, 20.f, InkDim, EGloamAlign::Centre); }
		G.Alpha = 1.f;
	}

	// In play they stack upward on the left, above the lamp. Over a menu only the newest one shows, at the right end of the button row,
	// so that it never lies on something that can be pressed.
	float Y = bMenuOpen ? G.High - 66.f : G.High - 540.f;
	for (int32 i = Toasts.Num() - 1, Last = bMenuOpen ? i : 0; i >= FMath::Max(Last, 0); --i)
	{
		const FToast& One = Toasts[i];
		const float In = FMath::Clamp(One.Age / 0.15f, 0.f, 1.f);
		const float Out = FMath::Clamp((One.Life - One.Age) / 0.5f, 0.f, 1.f);
		const float A = FMath::Min(In, Out);
		// A line too long for its plate goes on below: nothing somebody says may be cut off.
		constexpr float Widest = 520.f;
		const float Whole = G.Measure(One.Line, 18.f).X + 2.f;
		const TArray<FString> Lines = Whole > Widest ? G.Wrap(One.Line, 18.f, Widest) : TArray<FString>({ One.Line });
		const float Long = FMath::Min(Widest, Whole);
		const float Tall = 38.f + 24.f * (Lines.Num() - 1);
		Y -= Tall - 38.f;
		const float X = bMenuOpen ? G.Wide - 48.f - Long - 28.f : 48.f - 20.f * (1.f - In);
		const FSlateRect R = Box(X, Y, Long + 28.f, Tall);
		G.Rect(R, FLinearColor(0.006f, 0.008f, 0.010f, (bMenuOpen ? 0.96f : 0.72f) * A));
		G.Rect(Box(X, Y, 4.f, Tall), WithAlpha(One.Colour, A));
		for (int32 Line = 0; Line < Lines.Num(); ++Line)
		{
			const float LineY = Y + 24.f * Line;
			G.Fit(FSlateRect(X + 14.f, LineY, X + 16.f + Long, LineY + 38.f), Lines[Line], 18.f, WithAlpha(One.Colour, A));
		}
		Y -= 44.f;
	}
	return G.Finish();
}
