#include "Ui/GloamDailyPage.h"

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"
#include "Ui/GloamFieldBookPage.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamWords.h"
#include "World/GloamDailyDive.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamDailyPageLocal
{
	constexpr float TallScore = 2000.f;                 // as high as a bar of the strip goes

	FString Minutes(float Seconds)
	{
		const int32 Whole = FMath::Max(0, FMath::FloorToInt32(Seconds));
		return FString::Printf(TEXT("%d:%02d"), Whole / 60, Whole % 60);
	}
}

void UGloamDailyPage::Opened()
{
	Card = GloamDaily::PlanOf(GloamDaily::Today());
	Sign = GloamFieldBook::ReadSign(GloamDaily::TwistSign(Card.Twist));
	const UGloamDailyDive* Dive = UGloamDailyDive::Get(Host);
	bFresh = Dive && Dive->Result().bFresh;
	PartAt = 0;
	Refresh();
}

void UGloamDailyPage::Closing()
{
	if (UGloamDailyDive* Dive = bFresh ? UGloamDailyDive::Get(Host) : nullptr) { Dive->ResultSeen(); }
}

void UGloamDailyPage::Refresh()
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	const UGloamHero* Who = Hero();
	Choices.Reset();
	Days.Reset();
	BoxDay = InRow = 0;
	BestToday = -1;
	if (!Harbour || !Who) { return; }
	const FGloamHarbourSave& Kept = Harbour->Data();
	const FGloamDay* Mine = GloamDaily::Best(Kept, Card.Date, Who->Data().HeroClass);
	BestToday = Mine ? Mine->Best : -1;
	InRow = GloamDaily::DaysInRow(Kept, Card.Date);
	BoxDay = GloamDaily::BoxOf(Kept, Card.Date);
	Choices = GloamDaily::BoxChoices(Who->Data());
	PartAt = Choices.Num() > 0 ? FMath::Clamp(PartAt, 0, Choices.Num() - 1) : 0;
	Days.Reserve(GloamDaily::LongestList);
	for (int32 Day = Card.Date - GloamDaily::LongestList + 1; Day <= Card.Date; ++Day)
	{
		const FGloamDay* One = GloamDaily::BestOfDay(Kept, Day);
		Days.Add(One ? One->Best : -1);
	}
}

FString UGloamDailyPage::WhyNot() const
{
	const UGloamHero* Who = Hero();
	const AGloamGameMode* Delve = Mode();
	const UGloamGameInstance* Owner = Game();
	if (!Who || !Delve || !Owner) { return TEXT("Nobody is here to dive."); }
	if (Owner->IsLent()) { return TEXT("You are on it already."); }
	if (!GloamDaily::MayDive(Who->Data())) { return FString::Printf(TEXT("From level %d on. Orla is firm about it."), GloamDaily::FromLevel); }
	if (!Delve->IsAtMooring()) { return TEXT("It starts at the harbor's bell."); }
	return FString();
}

// ---------------------------------------------------------------- Presses

void UGloamDailyPage::Accept(int32 Id, bool bByPad)
{
	if (Id == BoxId) { OpenBox(); return; }
	if (Id != DiveId) { return; }
	const FString Why = WhyNot();
	if (!Why.IsEmpty()) { Deny(Why); return; }
	UGloamDailyDive* Dive = UGloamDailyDive::Get(Host);
	FString Refused;
	Cue(EGloamCue::BellTravel);
	if (!Dive || !Dive->Begin(Card.Date, Refused)) { Deny(Refused); return; }
	if (UGloamUi* Screens = Ui()) { Screens->CloseScreen(); }
}

bool UGloamDailyPage::Steer(int32 Id, EGloamKey Direction)
{
	if (Id != BoxId || (Direction != EGloamKey::Left && Direction != EGloamKey::Right) || Choices.Num() < 2) { return false; }
	TurnPart(Direction == EGloamKey::Right ? 1 : -1);
	return true;
}

void UGloamDailyPage::Press(EGloamKey Key)
{
	if (BoxDay == 0) { return; }
	if (Key == EGloamKey::Prev) { TurnPart(-1); }
	else if (Key == EGloamKey::Next) { TurnPart(1); }
	else if (Key == EGloamKey::Act) { OpenBox(); }
}

void UGloamDailyPage::TurnPart(int32 By)
{
	if (Choices.Num() < 2) { Deny(); return; }
	PartAt = ((PartAt + By) % Choices.Num() + Choices.Num()) % Choices.Num();
	Cue(EGloamCue::UiMove);
}

void UGloamDailyPage::OpenBox()
{
	UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	UGloamHero* Who = Hero();
	UGloamGameInstance* Owner = Game();
	if (!Harbour || !Who || !Owner || BoxDay == 0 || Owner->IsLent()) { return; }
	if (!Choices.IsValidIndex(PartAt)) { return; }
	if (Who->Data().Lenses.Num() >= GloamErrands::TrayRoom(Who->Data())) { Deny(TEXT("The lens tray is full. Pell grinds what you do not need.")); return; }
	const EGloamPart Part = Choices[PartAt];
	const int32 Day = BoxDay;
	FGloamHeroSave After = Who->Data();
	// The harbour is told first: if the light goes out just now, a box is lost and none is found twice.
	if (!Harbour->Change([&After, Day, Part](FGloamHarbourSave& Data) { return GloamDaily::OpenBox(After, Data, Day, Part); })) { Deny(TEXT("The lid does not move.")); return; }
	Who->Change([&After](FGloamHeroSave& Data)
	{
		Data.Parts = After.Parts;
		Data.Lenses = After.Lenses;
		return true;
	});
	Owner->SaveHero(false);
	Cue(EGloamCue::PickupStoried);
	const FString LensName = After.Lenses.Num() > 0 ? GloamRules::Lens(After.Lenses.Last().Kind).Name.ToString() : FString();
	Say(FString::Printf(TEXT("%d x %s, and a lens: %s"), GloamDaily::BoxParts, *GloamParts::Name(Part).ToString(), *LensName), GloamParts::Colour(Part));
	Refresh();
	if (BoxDay == 0) { SetFocus(DiveId); }
}

// ---------------------------------------------------------------- Drawing

void UGloamDailyPage::DrawCard(FGloamGui& G, const FSlateRect& R)
{
	using namespace GloamStyle;
	G.Plate(R, GloamStyle::Plate, Brass, 26.f, CutTL | CutBR);
	const float X = R.Left + 40.f;
	const float Room = R.Right - R.Left - 80.f;
	G.Fit(Box(X, R.Top + 28.f, Room, 36.f), GloamDaily::DateLine(Card.Date).ToString(), 22.f, InkDim);
	const FSlateRect Art = Box(X, R.Top + 84.f, 212.f, 212.f);
	G.Plate(Art, Night, Brass, 18.f, CutTL | CutBR);
	GloamBookArt::Sign(G, Sign, MidOf(Art), 74.f, Amber, 4.f);
	const float Side = X + 244.f;
	G.Fit(FSlateRect(Side, R.Top + 80.f, X + Room, R.Top + 134.f), GloamDaily::TwistName(Card.Twist).ToString(), 34.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.ParaIn(FSlateRect(Side, R.Top + 142.f, X + Room, R.Top + 296.f), GloamDaily::TwistBlurb(Card.Twist).ToString(), 21.f, Ink);

	float Y = R.Top + 326.f;
	const auto Line = [&](const TCHAR* Name, const FString& Value)
	{
		G.Fit(Box(X, Y, 200.f, 36.f), Name, 20.f, InkDim);
		G.Fit(Box(X + 204.f, Y, Room - 204.f, 36.f), Value, 21.f, Ink);
		Y += 38.f;
	};
	Line(TEXT("Where"), GloamRules::BiomeName(Card.Region).ToString() + (Card.bBoss ? TEXT(", one floor and a boss") : TEXT(", two floors")));
	Line(TEXT("Omen"), GloamRules::OmenName(Card.Omen).ToString());
	Line(TEXT("A good time"), Card.Limit > 0.f ? FString::Printf(TEXT("%s, and at %s it is over"), *GloamDailyPageLocal::Minutes(Card.Par), *GloamDailyPageLocal::Minutes(Card.Limit)) : GloamDailyPageLocal::Minutes(Card.Par));
	Line(TEXT("Your best today"), BestToday >= 0 ? GloamWords::Many(BestToday, TEXT("point"), TEXT("points")) : FString(TEXT("not dived yet")));
	Y += 6.f;
	G.ParaIn(FSlateRect(X, Y, X + Room, Y + 84.f), FString::Printf(TEXT("You dive as a lent copy of yourself: level %d, your own skills at rank %d, gear from floor %d. It keeps nothing and loses nothing. One fall ends the dive."),
		GloamDaily::LentLevel, GloamDaily::LentRank, GloamDaily::GearFloor), 18.f, InkDim);

	const FString Why = WhyNot();
	G.Button(DiveId, FSlateRect(X, R.Bottom - 122.f, X + Room, R.Bottom - 34.f), BestToday >= 0 ? TEXT("Dive again") : TEXT("Dive"), Why.IsEmpty(), Why.IsEmpty() && BestToday >= 0 ? FString(TEXT("for a better result, not for a second box")) : Why);
}

void UGloamDailyPage::DrawResult(FGloamGui& G, const FSlateRect& R)
{
	using namespace GloamStyle;
	G.Plate(R, GloamStyle::Plate, bFresh ? Brass : BrassDim, 22.f, CutTL | CutBR);
	const float X = R.Left + 36.f;
	const float Room = R.Right - R.Left - 72.f;
	const UGloamDailyDive* Dive = UGloamDailyDive::Get(Host);
	struct FRow { FString Name; FString Value; bool bGood; };
	TArray<FRow, TInlineAllocator<6>> Rows;
	if (bFresh && Dive)
	{
		const UGloamDailyDive::FResult& Last = Dive->Result();
		const TCHAR* Ending = Last.Run.bFell ? TEXT("Fell") : Last.bTimeUp ? TEXT("Time up") : Last.Run.bReached ? TEXT("Cleared") : TEXT("Home early");
		const FString Head = FString::Printf(TEXT("%s  /  %s"), Ending, *GloamDaily::TwistName(Last.Plan.Twist).ToString());
		G.Fit(Box(X, R.Top + 22.f, Last.bBest ? Room - 165.f : Room, 40.f), Head, 24.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(Box(X, R.Top + 22.f, Room, 40.f), Last.bBest ? TEXT("a new best") : TEXT(""), 20.f, Teal, EGloamAlign::Right, EGloamFace::Bold);
		Rows.Add({ TEXT("Reached the end"), GloamStyle::Short(Last.Points.Reached), Last.Points.Reached > 0 });
		Rows.Add({ FString::Printf(TEXT("Time %s"), *GloamDailyPageLocal::Minutes(Last.Run.Seconds)), GloamStyle::Short(Last.Points.Time), Last.Points.Time > 0 });
		Rows.Add({ FString::Printf(TEXT("Kinds of reaction: %d"), Last.Run.Reactions.Num()), GloamStyle::Short(Last.Points.Reactions), Last.Points.Reactions > 0 });
		Rows.Add({ TEXT("Still standing"), GloamStyle::Short(Last.Points.Standing), Last.Points.Standing > 0 });
		Rows.Add({ FString::Printf(TEXT("Blows taken: %d"), Last.Run.Blows), GloamStyle::Short(Last.Points.Blows), false });
	}
	else
	{
		G.Fit(Box(X, R.Top + 22.f, Room, 40.f), TEXT("What counts"), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		Rows.Add({ TEXT("Reaching the end"), TEXT("1,000"), true });
		Rows.Add({ FString::Printf(TEXT("Time: all of it at %s"), *GloamDailyPageLocal::Minutes(Card.Par * 0.5f)), TEXT("up to 600"), true });
		Rows.Add({ TEXT("First 25 distinct reactions"), TEXT("40 each"), true });
		Rows.Add({ TEXT("Not falling"), TEXT("100"), true });
		Rows.Add({ TEXT("Every blow you take"), TEXT("-5"), false });
	}
	float Y = R.Top + 74.f;
	for (const FRow& One : Rows)
	{
		G.Fit(Box(X, Y, Room - 170.f, 36.f), One.Name, 20.f, Ink);
		G.Fit(FSlateRect(X + Room - 170.f, Y, X + Room, Y + 36.f), One.Value, 21.f, One.bGood ? Amber : InkDim, EGloamAlign::Right, EGloamFace::Bold);
		Y += 37.f;
	}
	if (bFresh && Dive)
	{
		G.Rect(FSlateRect(X, Y + 4.f, X + Room, Y + 6.f), BrassDim);
		G.Fit(Box(X, Y + 12.f, Room - 200.f, 50.f), TEXT("Points"), 24.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(X + Room - 260.f, Y + 12.f, X + Room, Y + 62.f), GloamStyle::Short(Dive->Result().Points.Sum), 38.f, Amber, EGloamAlign::Right, EGloamFace::Bold);
	}
	else { G.ParaIn(FSlateRect(X, Y + 8.f, X + Room, Y + 66.f), TEXT("The dive is the same all day, for every hero in this harbor. Tomorrow it is another one."), 18.f, InkDim); }
}

void UGloamDailyPage::DrawBox(FGloamGui& G, const FSlateRect& R)
{
	using namespace GloamStyle;
	const float X = R.Left + 36.f;
	const float Room = R.Right - R.Left - 72.f;
	if (BoxDay == 0 || !Choices.IsValidIndex(PartAt))
	{
		G.Plate(R, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
		G.Fit(Box(X, R.Top + 16.f, Room, 36.f), TEXT("The small box"), 22.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
		G.ParaIn(FSlateRect(X, R.Top + 54.f, X + Room, R.Bottom - 14.f), BestToday >= 0 || (Days.Num() > 0 && Days.Last() >= 0) ? TEXT("Today's box is opened. There is one for the first dive of each day, however it went.")
			: TEXT("The first dive of a day brings one, however it went: five parts of your choice and a lens."), 19.f, InkDim);
		return;
	}
	const bool bLit = G.Is(BoxId);
	G.Hot(BoxId, R);
	G.Plate(R, bLit ? Lit : Raised, bLit ? Amber : Brass, 22.f, CutTL | CutBR);
	G.Fit(Box(X, R.Top + 14.f, Room, 34.f), BoxDay == Card.Date ? FString(TEXT("A small box waits")) : TEXT("A small box waits, from ") + GloamDaily::DateLine(BoxDay).ToString(), 22.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	const EGloamPart Part = Choices[PartAt];
	const FSlateRect Art = Box(X, R.Top + 54.f, 70.f, 70.f);
	if (G.HasPicture(GloamParts::Icon(Part))) { G.Picture(GloamParts::Icon(Part), FString(), Art, GloamParts::Colour(Part)); }
	else { G.Disc(MidOf(Art), 24.f, GloamParts::Colour(Part)); }
	G.Fit(FSlateRect(X + 88.f, R.Top + 54.f, X + Room, R.Top + 90.f), FString::Printf(TEXT("%d x %s"), GloamDaily::BoxParts, *GloamParts::Name(Part).ToString()), 21.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(X + 88.f, R.Top + 90.f, X + Room, R.Top + 122.f), Choices.Num() > 1 ? FString::Printf(TEXT("and a lens. Left and right change the part (%d of %d)"), PartAt + 1, Choices.Num()) : FString(TEXT("and a lens")), 18.f, InkDim);
	if (bLit) { G.FocusFrame(R, 24.f); }
}

void UGloamDailyPage::DrawDays(FGloamGui& G, const FSlateRect& R)
{
	using namespace GloamStyle;
	G.Plate(R, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
	const float X = R.Left + 36.f;
	const float Room = R.Right - R.Left - 72.f;
	G.Fit(Box(X, R.Top + 14.f, Room, 34.f), TEXT("The last sixty days"), 21.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(X, R.Top + 14.f, Room, 34.f), InRow > 1 ? FString::Printf(TEXT("%d days in a row"), InRow) : FString(), 20.f, Amber, EGloamAlign::Right);
	if (Days.Num() == 0) { return; }
	const float Low = R.Bottom - 26.f;
	const float High = Low - (R.Top + 62.f);
	const float Wide = Room / Days.Num();
	for (int32 Index = 0; Index < Days.Num(); ++Index)
	{
		const float Left = X + Index * Wide;
		const FSlateRect Slot(Left + 1.5f, Low - 5.f, Left + Wide - 1.5f, Low);
		if (Days[Index] < 0) { G.Rect(Slot, BrassDim); continue; }
		const float Tall = FMath::Max(9.f, High * FMath::Clamp(Days[Index] / GloamDailyPageLocal::TallScore, 0.f, 1.f));
		G.Rect(FSlateRect(Slot.Left, Low - Tall, Slot.Right, Low), Index == Days.Num() - 1 ? Amber : Brass);
	}
}

void UGloamDailyPage::Draw(FGloamGui& G)
{
	using namespace GloamStyle;
	GloamHeroParts::Dark(G);
	G.Heading(48.f, 34.f, TEXT("Today's Dive"), 34.f);
	G.Rule(54.f, 100.f, 760.f);
	if (!Hero()) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
	DrawCard(G, FSlateRect(48.f, 124.f, 940.f, 984.f));
	DrawResult(G, FSlateRect(972.f, 124.f, 1872.f, 484.f));
	DrawBox(G, FSlateRect(972.f, 506.f, 1872.f, 648.f));
	DrawDays(G, FSlateRect(972.f, 670.f, 1872.f, 984.f));
	TArray<FGloamPrompt> Row;
	Row.Add({ EGloamKey::Accept, G.Focus == BoxId ? TEXT("Open the box") : TEXT("Dive"), 0.f, false });
	if (BoxDay != 0)
	{
		if (G.Focus != BoxId) { Row.Add({ EGloamKey::Act, TEXT("Open the box") }); }
		Row.Add({ EGloamKey::Prev, TEXT("Other part") });
		Row.Add({ EGloamKey::Next, TEXT("Other part") });
	}
	Row.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(Row);
}

// ---------------------------------------------------------------- Console

namespace GloamDailyPageLocal
{
	void RunPage(const TArray<FString>& Args, UWorld* World)
	{
		UGloamUi* Screens = UGloamUi::Get(World);
		if (!Screens || !UGloamGameInstance::HeroOf(World)) { UE_LOG(LogGloam, Display, TEXT("There is no hero")); return; }
		if (Screens->GetScreen() != EGloamScreen::None) { Screens->OpenScreen(EGloamScreen::None); }
		Screens->OpenScreen(EGloamScreen::Daily);
	}

	// Two months of made-up results, to look at the strip. A temporary hero only: they are never written.
	void RunPretend(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHarbour* Harbour = UGloamHarbour::Get(World);
		const UGloamGameInstance* Owner = UGloamGameInstance::Get(World);
		if (!Harbour || !Owner || !Owner->GetHero() || !Owner->IsTemporary()) { UE_LOG(LogGloam, Display, TEXT("Only with a temporary hero")); return; }
		Harbour->Change([](FGloamHarbourSave& Data)
		{
			const int32 Today = GloamDaily::Today();
			FRandomStream Rng(77);
			for (int32 Day = Today - 50; Day <= Today; ++Day)
			{
				if (Day < Today - 8 && Rng.FRand() < 0.35f) { continue; }
				GloamDaily::Note(Data, Day, static_cast<EGloamHeroClass>(Rng.RandRange(0, GloamCount<EGloamHeroClass>() - 1)), Rng.RandRange(120, 1880), static_cast<float>(Rng.FRandRange(200.0, 800.0)));
			}
			return true;
		});
	}

	FAutoConsoleCommandWithWorldAndArgs PageCommand(TEXT("Gloam.Daily.Page"), TEXT("Opens the page of the daily dive"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPage));
	FAutoConsoleCommandWithWorldAndArgs PretendCommand(TEXT("Gloam.Daily.Pretend"), TEXT("Fills two months of results for a look. Temporary heroes only"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPretend));
}

TSharedPtr<FGloamPage> MakeGloamDailyPage() { return MakeShared<UGloamDailyPage>(); }
