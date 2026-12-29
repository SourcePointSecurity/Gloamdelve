// The hands of the player that plays by itself: a pad that is moved through Slate, exactly where a real one comes in, and how it
// finds its way through the pages. It walks the highlight box by box with the d-pad and presses what a person would press; it never
// calls a page. NullRHI tests can feed that same pad into the player controller without Slate.
// A page that cannot be left, or a box that no way leads to, is written down. Not in a shipped game.
#pragma once

#include "Dev/GloamPlayerRules.h"
#include "InputCoreTypes.h"

#if !UE_BUILD_SHIPPING

class AGloamGameMode;
class UGloamHero;
class UGloamHost;
class UGloamUi;

// What stands on the page now. The only thing here that looks behind the picture: the boxes a person sees.
struct FGloamPlayerEyes
{
	static UGloamHost* HostOf(const UWorld* World);
	static bool Send(UGloamHost& Host, const FKey& Key, bool bDown);
	static void Lay(UGloamHost& Host);
	static void Advance(UGloamHost& Host, float Real);
	static const TArray<FGloamHot>& Boxes(const UGloamHost& Host);
	static const FSlateRect& Highlight(const UGloamHost& Host);
	static const FGloamQuestion* Question(const UGloamHost& Host);
	static float HoldFor(const UGloamHost& Host, EGloamKey Key);
};

class FGloamPlayerPad
{
public:
	void Observe(UWorld* InWorld) { InputWorld = InWorld; }
	void Hold(const FKey& Key, bool bDown);
	bool IsDown(const FKey& Key) const { return Down.Contains(Key); }
	void Tap(const FKey& Key, float Seconds = 0.08f);           // lets go by itself, never before the second frame
	bool IsTapping() const { return Taps.Num() > 0; }
	void Stick(bool bLeft, const FVector& OnFloor);             // the way it shall go on the floor, seen by the camera
	void RawStick(bool bLeft, const FVector2D& Tilt);           // X right, Y up
	void Trigger(bool bLeft, bool bDown);
	void Step(float DeltaTime);                                 // every frame: sticks have to be told again and again
	void Calm();
private:
	struct FTap { FKey Key; float Left = 0.f; int32 Frames = 0; };
	TWeakObjectPtr<UWorld> InputWorld;
	TSet<FKey> Down;
	TMap<FKey, float> Axes;
	TArray<FTap> Taps;
};

// What the player means to do on the pages it opens by itself.
struct FGloamPlayerWish
{
	bool bHome = false;                                         // up to the harbour, by the pause page
	bool bScar = false;                                         // keep one at the next death
};

class FGloamPlayerPages
{
public:
	void Begin(int32 Seed) { Dice.Initialize(Seed); Forget(); }
	void Forget();                                              // no page is open
	// While a page is open, once a frame. Real: seconds on the wall, for pages do not follow the time of the world.
	void Step(UWorld& World, UGloamUi& Ui, FGloamPlayerPad& Pad, FGloamPlayerWish& Wish, float Real);
	TFunction<void(const FString&)> Trouble;                    // a page that does not close, a box out of reach
	int32 Opened = 0;                                           // pages this run

	// What waits for a page. None: nothing. The key opens it out of play.
	struct FNeed { EGloamScreen Screen = EGloamScreen::None; FKey Key; };
	FNeed NeedOf(const UGloamHero& Hero) const;
	void NewLevel() { Refused.Reset(); }                        // what could not be spent before may work now
	static int32 BetterInPack(const UGloamHero& Hero);          // the first cell with something better than what is worn, or INDEX_NONE
	static bool IsBetter(const UGloamHero& Hero, const FGloamItem& Item);

private:
	struct FPress { FKey Key; float Seconds = 0.08f; int32 Id = 0; bool bClose = false; bool bWait = false; };
	FPress Decide(UWorld& World, UGloamUi& Ui, const UGloamHost& Host, FGloamPlayerWish& Wish);
	FPress Answer(EGloamScreen Screen, const FGloamQuestion& Question) const;
	FPress Spells(const UGloamHero& Hero, const UGloamHost& Host);
	FPress Satchel(const UGloamHero& Hero, const UGloamHost& Host);
	FPress OnBox(const UGloamHost& Host, int32 Id) const;       // go there and press A as long as the box asks for
	FPress OneOf(const UGloamHost& Host, int32 From, int32 To); // one of these that was not tried yet, at random. Id 0: none is left
	void Close(UGloamUi& Ui, FGloamPlayerPad& Pad);
	void Tell(const FString& Line) const { if (Trouble) { Trouble(Line); } }

	FRandomStream Dice;
	EGloamScreen Now = EGloamScreen::None;
	EGloamScreen Next = EGloamScreen::None;                     // after the attributes: a page without a key of its own
	float Open = 0.f;                                           // seconds since it opened
	float Wait = 0.f;
	int32 Beats = 0;
	int32 Closes = 0;
	int32 LastFocus = 0;
	int32 Still = 0;                                            // presses of the d-pad that moved nothing
	int32 Looks = 0;
	bool bAsked = false;
	bool bOwnPage = false;
	TSet<int32> Tried;
	int32 PointsThen = -1;
	mutable TSet<EGloamScreen> Refused;                         // points that could not be spent there: not asked for again until the next level
};

#endif
