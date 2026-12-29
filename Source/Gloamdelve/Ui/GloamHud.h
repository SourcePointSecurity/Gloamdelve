// The play view: health, mana, spells, xp, map, boss and foe bars, damage numbers, banners.
// UGloamCover sits above the menus and shows short messages and the loading cover.
#pragma once

#include "GloamTypes.h"
#include "Blueprint/UserWidget.h"
#include "Ui/GloamFloorMapHud.h"
#include "Ui/GloamHandPlates.h"
#include "Ui/GloamTalkWait.h"
#include "Foes/GloamImpactBudget.h"
#include "GloamHud.generated.h"

class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
class FGloamGui;
class UGloamHero;

struct FGloamFloatNumber
{
	FVector At = FVector::ZeroVector;
	FString Words;
	FLinearColor Colour = FLinearColor::White;
	float Size = 20.f;
	FString Reaction;
	float Drift = 0.f;
	float Life = 0.8f;
	float Age = 0.f;                    // game time, so it stops while paused
	float Sum = 0.f;                    // what the words say; fast hits of one kind are added up
	float Held = 0.f;                   // how long it has been collecting
	EGloamElement Element = EGloamElement::Force;
	bool bCrit = false;
	bool bOnHero = false;
	uint8 Force = 0;                    // EGloamForce: how hard the hardest blow in it was
};

// What a new level brought. Shown for a few seconds in the middle of the view.
struct FGloamLevelNews
{
	int32 Level = 0;                    // 0 = nothing to show
	float Age = 0.f;
	TArray<EGloamSpell> Skills;         // opened by this level
};

struct FGloamBannerText
{
	FString Title;
	FString Under;
	float Age = 0.f;
	float Life = 3.f;
	TWeakObjectPtr<const AGloamFoe> Entrance;                 // the name of a boss: goes when its entrance is over
	bool bEntrance = false;
};

UCLASS()
class UGloamHud : public UUserWidget
{
	GENERATED_BODY()

public:
	void Step(float DeltaTime, bool bPaused);
	void AddNumber(const FVector& At, float Amount, bool bCrit, EGloamElement Element, bool bOnHero, const TCHAR* Reaction = nullptr);
	void AddBanner(const FText& Title, const FText& Under);
	void Forget();                      // a new floor or the title: drops numbers and banners
	bool bMapOpen = false;              // switched with a press
	void Peek(bool bOn);                // the map for as long as a button is held
	void Demo(const FString& What);     // for console commands: "Level", "Streak", "Hurt", "Map", "Omens", "Contract"

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	void DrawFoeBars(FGloamGui& G, const AGloamGameMode& Mode) const;
	void DrawNumbers(FGloamGui& G) const;
	void DrawLamp(FGloamGui& G, const AGloamWizard& Wizard, const UGloamHero& Hero) const;
	void DrawXp(FGloamGui& G, const UGloamHero& Hero) const;
	void DrawSpells(FGloamGui& G, const AGloamWizard& Wizard, const UGloamHero& Hero, bool bCanUse) const;
	void DrawSpell(FGloamGui& G, const FVector2f& Middle, EGloamInput Input, EGloamSpell Spell, const AGloamWizard& Wizard, const UGloamHero& Hero,
		const FLinearColor& Rim, float Open = 1.f) const;       // Open: how far the plate has turned over, 1 lies flat
	void DrawPlate(FGloamGui& G, const FSlateRect& R, float Cooling, float SecondsLeft, bool bShort, const FString& Label,
		const FLinearColor& ShortTint = FLinearColor::Black) const;
	void DrawFloor(FGloamGui& G, const AGloamGameMode& Mode, const AGloamWizard& Wizard, const UGloamHero& Hero) const;
	float DrawBounty(FGloamGui& G, const AGloamGameMode& Mode, float Edge, float Y) const;       // returns the next free height
	void DrawEdges(FGloamGui& G, const AGloamWizard& Wizard) const;
	float DrawOmenRow(FGloamGui& G, const FGloamFloorInfo& Info, float Edge, float Y) const;      // returns the next free height
	bool DrawOmenNews(FGloamGui& G, const FGloamFloorInfo& Info) const;                           // false when there is nothing to show
	void DrawLocked(FGloamGui& G, const AGloamWizard& Wizard, float Top) const;
	float DrawKit(FGloamGui& G, const AGloamWizard& Wizard, float X, float Y) const;              // what Flow and Tension do; returns the next free height
	void DrawBoss(FGloamGui& G, const AGloamFoe* Boss) const;
	void DrawStreak(FGloamGui& G) const;
	bool DrawLevel(FGloamGui& G, const UGloamHero& Hero) const;                                   // false when there is nothing to show
	void DrawPrompt(FGloamGui& G, const FString& Verb) const;
	void DrawBanner(FGloamGui& G) const;
	bool ToScreen(const FGloamGui& G, const FVector& At, FVector2f& OutPoint) const;
	void Restyle(FGloamFloatNumber& One) const;
	void StepHero(float DeltaTime, const UGloamHero& Hero);
	void StepMap(float DeltaTime);
	void StepOmens(float DeltaTime, const AGloamGameMode& Mode);
	void StepContracts(const FGloamHeroSave& Life);
	bool MapShown() const { return bMapOpen || bPeek; }
	void StepBounty(float DeltaTime, const AGloamGameMode& Mode);

	TArray<FGloamFloatNumber> Numbers;
	TArray<FGloamBannerText> Banners;
	float LagHealth = 1.f;              // follows the health down slowly, to show what was just lost
	float LagBoss = 1.f;
	float WardPeak = 0.f;               // the ward's size when it was raised

	FGuid HeroId;                       // whose level and kills are being watched
	int32 LastLevel = 0;
	int32 LastKills = 0;
	int32 Streak = 0;                   // foes felled without a pause
	float StreakLeft = 0.f;             // seconds until it ends
	float StreakPop = 0.f;
	FGloamLevelNews News;
	float LastHealth = 1.f;
	FGloamDamageEdge DamageEdge;

	TWeakObjectPtr<const AGloamFoe> BossNow;
	FString BossName;                   // kept, so the bar can empty and fade after the fall
	FString BossTraits;
	float BossAge = 0.f;
	float BossGone = 10.f;              // seconds since there was a boss

	EGloamBounty BountyKind = EGloamBounty::None;
	int32 BountyHave = 0;
	float BountyPop = 0.f;
	float BountyTime = 0.f;             // the whole time allowed, for the bar
	float BountyOver = 0.f;             // seconds since it was done or lost

	FIntPoint OmenFloor = FIntPoint::ZeroValue;   // floor and seed whose omens were announced
	float OmenAge = 1000.f;             // past its life: nothing to show
	TArray<EGloamOmen> OmenNews;

	TArray<FGloamContractState> Contracts;        // as they stood a frame ago
	int32 LensHints = 0;                // open places that a loose lens would fit
	FGloamHandTurn Hand;                // the two hands of a second calling
	FGloamCallingWord CallingWord;

	bool bPeek = false;
	FGloamHudMap Map;                   // the small map and the one over the view: Ui/GloamFloorMapHud
	float LensWait = 0.f;
};

UCLASS()
class UGloamCover : public UUserWidget
{
	GENERATED_BODY()

public:
	void Step(float DeltaTime);
	void AddToast(const FText& Line, const FLinearColor& Colour);
	void SetCover(bool bOn, const FText& Line);
	void HoldToast(const FText& Line, const FLinearColor& Colour); // at once when it is quiet, else when nobody attacks any more
	void SetCaption(const FText& Speaker, const FText& Line, bool bNow = false);      // an empty line ends the one that is shown
	bool bMenuOpen = false;             // moves the messages out of the way
	EGloamScreen Screen = EGloamScreen::None;                      // captions show in play and over the pages of the Mooring only

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	void DrawCaption(FGloamGui& G) const;

	struct FToast
	{
		FString Line;
		FLinearColor Colour;
		float Age = 0.f;
		float Life = 3.4f;                      // longer lines stay longer
	};

	TArray<FToast> Toasts;
	FString CoverLine;
	FString CaptionName;
	FString CaptionLine;
	float CaptionAge = 0.f;
	float CaptionLife = 0.f;
	bool bCaptionNow = false;           // it belongs to the fight, so a fight does not end it
	FGloamHeldTalk HeldTalk;            // what waits until nobody attacks
	FGloamHeldTalk HeldToasts;
	bool bCover = false;
	float CoverAlpha = 0.f;
};
