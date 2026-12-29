// Shared menu parts: the drawing helpers (button, item cell, item card, tab bar, prompts), the page base class,
// and the one focusable widget that hosts every screen.
//
// How it works: a page draws itself every frame and marks "hot" boxes with an id. The host widget keeps the keyboard
// and pad focus of the whole game while a page is open, and moves its own highlight between the hot boxes. Nothing is
// created or destroyed while a page is open, so the highlight cannot be lost and there is only ever one of it.
#pragma once

#include "GloamTypes.h"
#include "Blueprint/UserWidget.h"
#include "Templates/Function.h"
#include "Ui/GloamStyle.h"
#include "GloamWidgets.generated.h"

class AGloamGameMode;
class FGloamPage;
class UGloamGameInstance;
class UGloamHero;
class UGloamHost;
class UGloamUi;

// What a key means inside a menu.
enum class EGloamKey : uint8
{
	None, Up, Down, Left, Right, Accept, Back,
	Act,                        // X
	Mark,                       // Y
	Prev, Next,                 // LB, RB
	Drop,                       // LT
	Start, Satchel, Spells, Lenses, Attributes, Masteries,
	Context                     // right mouse button
};

struct FGloamHot
{
	int32 Id = 0;
	FSlateRect Box;
	FSlateRect Seen;            // the part inside the clip, for the mouse
	float Hold = 0.f;           // seconds to hold, 0 = a plain press
	bool bPointerOnly = false;  // the pad highlight skips it
};

struct FGloamPrompt
{
	EGloamKey Key = EGloamKey::None;
	FString Label;
	float Hold = 0.f;
	bool bClick = true;         // the mouse may click it
};

namespace GloamHotId
{
	inline constexpr int32 PromptBase = 9000;       // + EGloamKey
	inline constexpr int32 TabBase = 9100;          // + index
	inline constexpr int32 ChoiceBase = 9500;       // + index, in a question box
}

// Words and pictures of a hero class.
namespace GloamClassText
{
	FString Word(EGloamHeroClass Which);                       // "Bellwarden", without the article
	FName IconName(EGloamHeroClass Which);
	FString Gauge(EGloamHeroClass Which);                      // "Pressure"
	const TCHAR* Skill(EGloamHeroClass Which);                 // "spell" for the Wizard, "skill" for the others
	FString Points(int32 Count, const TCHAR* Kind);            // "1 mastery point", "3 mastery points"
	FString OnlyFor(uint64 ClassMask);                         // "Only for the Harrier"; empty when everyone may wear it
}

namespace GloamNav
{
	// The best box in a direction, or 0. Wraps round when nothing lies that way and a box lines up on the far side.
	int32 Pick(const TArray<FGloamHot>& Hots, const FSlateRect& From, int32 FromId, EGloamKey Direction);
	EGloamKey KeyFor(const FKey& Key, bool bTyping);
	FString Label(EGloamKey Key, bool bPad);
}

// A scrolling area. The page keeps one, the drawing code moves it.
struct FGloamScroll
{
	float Now = 0.f;
	float Most = 0.f;
	void By(float Amount) { Now = FMath::Clamp(Now + Amount, 0.f, Most); }
	void Show(float Top, float Bottom, float ViewHigh);        // both measured from the top of the content
};

class FGloamGui : public FGloamPainter
{
public:
	using FGloamPainter::FGloamPainter;

	UGloamUi* Ui = nullptr;
	int32 Focus = 0;
	int32 Hovered = 0;
	float HoldDone = 0.f;                                      // 0..1 while something is held on the focused box
	bool bPad = true;
	double Time = 0.0;
	EGloamHeroClass Reader = EGloamHeroClass::Count;           // who is looking: marks gear this class cannot wear. Count: nobody
	TArray<FGloamHot> Hots;

	void Hot(int32 Id, const FSlateRect& R, float Hold = 0.f, bool bPointerOnly = false);
	bool Is(int32 Id) const { return Focus == Id; }
	void BeginModal() { Hots.Reset(); }                        // everything marked so far stops reacting
	void BeginScroll(const FSlateRect& View);
	void EndScroll(const FSlateRect& View, FGloamScroll& Scroll, float ContentHigh);

	float Pulse() const { return 0.72f + 0.28f * FMath::Sin(static_cast<float>(FMath::Fmod(Time, 1000.0)) * 4.f); }
	void FocusFrame(const FSlateRect& R, float Cut = 10.f);
	void Heading(float X, float Y, const FString& Str, float Size = 34.f);
	void Rule(float X, float Y, float Long);

	// A button. Under is a smaller second line. A disabled button keeps focus but is drawn dim.
	void Button(int32 Id, const FSlateRect& R, const FString& Label, bool bEnabled = true, const FString& Under = FString(),
		float Hold = 0.f, EGloamAlign Align = EGloamAlign::Centre);
	void Prompts(const TArray<FGloamPrompt>& List, float X = 48.f, float MiddleY = 1032.f);

	void Picture(FName IconName, const FString& Label, const FSlateRect& R, const FLinearColor& Tint, float A = 1.f);
	bool HasPicture(FName IconName) const;                     // for places where a labelled box would only be in the way
	void SpellPicture(EGloamSpell Spell, const FSlateRect& R, float A = 1.f);
	void SlipPicture(const FSlateRect& R, float A = 1.f);
	void ClassPicture(EGloamHeroClass Which, const FSlateRect& R, float A = 1.f);
	FString StatWords(const FGloamAffix& Affix) const;         // a stat line in the words of the reader's class
	void Lock(const FVector2f& Middle, float Size, const FLinearColor& Colour);
	void ItemCell(int32 Id, const FSlateRect& R, const FGloamItem& Item, const FString& EmptyLabel, float Hold = 0.f);
	// Name, lines, power, and what would change if it replaced the item in Versus. None skips the comparison.
	void ItemCard(const FSlateRect& R, const FGloamItem& Item, const UGloamHero* Hero, EGloamSlot Versus);
	void ItemLines(const FSlateRect& R, const FGloamItem& Item, bool bWithName = true);  // short form in two columns
	// The set an item belongs to: its pieces, what two do and what four do. Returns the height used. Hero may be null.
	float SetLines(float X, float Y, float Room, const FGloamItem& Item, const UGloamHero* Hero);
	void Caption(const FSlateRect& R, const FString& Words, float Size, const FLinearColor& Colour, EGloamAlign Align);
	void Lantern(const FVector2f& Middle, float Tall, const FLinearColor& Light, float Glow);  // our emblem

private:
	bool bClipped = false;
	FSlateRect ClipBox;
};

struct FGloamChoice
{
	FString Label;
	TFunction<void()> Do;
};

struct FGloamQuestion
{
	FString Title;
	FString Body;
	TArray<FGloamChoice> Choices;
	int32 FocusBefore = 0;
};

class FGloamPage
{
public:
	virtual ~FGloamPage() = default;

	virtual void Opened() {}
	virtual void Draw(FGloamGui& G) = 0;
	virtual void Step(float DeltaTime) {}
	virtual void Closing() {}

	virtual int32 FirstFocus() const { return 0; }
	virtual bool KeepsPlace() const { return true; }           // false: FirstFocus always decides, also on a second visit
	virtual void Focused(int32 Id, bool bByPad) {}
	virtual void Accept(int32 Id, bool bByPad) {}
	virtual bool Steer(int32 Id, EGloamKey Direction) { return false; }  // true when the page used it
	virtual void Drag(int32 Id, const FVector2f& At) {}        // the left mouse button is down on this box
	virtual void Press(EGloamKey Key) {}                       // Act, Mark, Prev, Next, Drop, Context
	virtual float HoldFor(EGloamKey Key) const { return 0.f; }
	virtual void Back();                                       // default: to the title, pause or bell screen it came from, else close
	virtual void StartKey() { Back(); }
	virtual bool RawRelease(const FKey& Key) { return false; }
	virtual bool RawAnalog(const FKey& Key, float Value) { return false; }
	virtual bool RawKey(const FKey& Key) { return false; }     // sees every new key press first
	virtual bool Typing() const { return false; }
	virtual void Typed(TCHAR Letter) {}
	virtual void Scroll(float Amount) {}
	virtual float Guard() const { return 0.12f; }              // seconds after opening in which presses are ignored

	UGloamHost* Host = nullptr;
	EGloamScreen Screen = EGloamScreen::None;
	EGloamScreen From = EGloamScreen::None;
	TUniquePtr<FGloamQuestion> Question;

protected:
	UGloamUi* Ui() const;
	UGloamGameInstance* Game() const;
	UGloamHero* Hero() const;
	AGloamGameMode* Mode() const;
	int32 FocusNow() const;
	void SetFocus(int32 Id);
	void Cue(EGloamCue Which) const;
	void Deny(const FString& Why = FString()) const;
	void Say(const FString& Line, const FLinearColor& Colour) const;
	void Ask(const FString& Title, const FString& Body, TArray<FGloamChoice> Choices);
};

TSharedPtr<FGloamPage> MakeGloamMenuPage(EGloamScreen Screen);     // GloamMenus.cpp
TSharedPtr<FGloamPage> MakeGloamHeroPage(EGloamScreen Screen);     // GloamHeroScreens.cpp
TSharedPtr<FGloamPage> MakeGloamLensPage(EGloamScreen Screen);     // GloamLensScreens.cpp
TSharedPtr<FGloamPage> MakeGloamMooringPage(EGloamScreen Screen);  // GloamMooringScreens.cpp
TSharedPtr<FGloamPage> MakeGloamPage(EGloamScreen Screen);         // whichever of them has it; null for None

// The widget that shows the current page and receives all input while it is open.
UCLASS()
class UGloamHost : public UUserWidget
{
	GENERATED_BODY()

public:
	UGloamHost(const FObjectInitializer& Init);

	void Show(EGloamScreen Screen, EGloamScreen Before);
	void Step(float DeltaTime);
	void DeviceChanged(bool bNowPad);
	bool IsPad() const { return bPad; }
	int32 GetFocusId() const { return FocusId; }
	void SetFocusId(int32 Id, bool bByPad, bool bQuiet = false);
	void Turned(int32 Id);                                     // the page changed what it shows: a new highlight, and the old boxes are forgotten
	void Ask(TUniquePtr<FGloamQuestion> Question);
	void Cue(EGloamCue Which) const;

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnKeyChar(const FGeometry& InGeometry, const FCharacterEvent& InCharEvent) override;
	virtual FReply NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;
	virtual void NativeOnFocusLost(const FFocusEvent& InFocusEvent) override;

private:
	friend struct FGloamPlayerEyes;                            // the player that plays by itself reads the boxes of a page: Dev/GloamPlayerPages.h
	void ResetInput();
	void Move(EGloamKey Direction);
	void DoAccept(int32 Id, bool bByPad);
	void DoKey(EGloamKey Key);
	void BeginHold(EGloamKey Key, int32 Id, float Seconds);
	void EndHold();
	bool Guarded() const;
	const FGloamHot* FindHot(int32 Id) const;
	const FGloamHot* HotAt(const FVector2f& At) const;
	FVector2f DesignPoint(const FGeometry& InGeometry, const FPointerEvent& Event) const;
	void DrawQuestion(FGloamGui& G, const FGloamQuestion& Q) const;

	TSharedPtr<FGloamPage> Page;
	FGuid RememberedHero;                                     // discard the last tab selection when changing slots
	TMap<EGloamScreen, int32> Remembered;                      // the last highlight on each screen
	int32 FocusId = 0;
	int32 HoverId = 0;
	bool bPad = true;
	double OpenedAt = 0.0;
	bool bRises = false;                                       // opened out of play: it comes up in a moment. From page to page nothing fades

	// Written while painting, read by input.
	mutable TArray<FGloamHot> Hots;
	mutable FSlateRect FocusBox;
	mutable float ViewScale = 1.f;
	mutable FVector2f ViewOffset = FVector2f::ZeroVector;

	TSet<FKey> Armed;                                          // keys whose press began while this page was open
	int32 PressedId = 0;
	bool bPressedByMouse = false;
	FVector2f LastMouse = FVector2f(-1000.f, -1000.f);         // screen pixels; a still mouse must not move the highlight

	EGloamKey HoldKey = EGloamKey::None;
	int32 HoldId = 0;
	float HoldNeed = 0.f;
	double HoldFrom = 0.0;

	EGloamKey KeyDir = EGloamKey::None;
	FKey KeyDirKey;
	EGloamKey StickDir = EGloamKey::None;
	double NextRepeat = 0.0;
	FVector2f LeftStick = FVector2f::ZeroVector;
	float RightY = 0.f;
};
