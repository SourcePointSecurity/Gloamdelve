#include "Ui/GloamForgePage.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamFindSounds.h"
#include "Rules/GloamParts.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamHeroScreens.h"
#include "Ui/GloamWords.h"

namespace GloamForgePageLocal
{
	using namespace GloamStyle;
	using GloamCraftPages::ETab;

	constexpr int32 ForgeId = 11;
	constexpr int32 SpeakId = 12;
	constexpr int32 EndBase = 20;                                  // deed x 2 + ending
	constexpr int32 RowBase = 30;
	constexpr int32 CoreBase = 40;
	constexpr int32 PackBase = 100;
	constexpr int32 WornBase = 200;

	constexpr int32 RowSlot = 0;
	constexpr int32 RowFrame = 1;
	constexpr int32 RowTemper = 2;
	constexpr int32 RowCount = 3;
	constexpr int32 CoreColumns = 8;

	constexpr float GridX = 48.f;
	constexpr float GridY = 136.f;
	constexpr float CardX = 850.f;
	constexpr float CardWide = 480.f;
	constexpr float SideX = 1376.f;
	constexpr float SideWide = 496.f;
	constexpr float HoldSeconds = 0.5f;
	const TCHAR* const LineWord[] = { TEXT("no more lines"), TEXT("one more line"), TEXT("two more lines"), TEXT("three more lines"), TEXT("four more lines") };

	// Kept while the game runs, so that whoever comes back finds the last plan and the last tab.
	ETab Next = ETab::Improve;
	GloamForge::FPlan Wish;

	bool IsPack(int32 Id, const FGloamHeroSave& Hero) { return Id >= PackBase && Id < PackBase + FMath::Min(Hero.Pack.Num(), 100); }
	bool IsWorn(int32 Id) { return Id > WornBase && Id < WornBase + GloamCount<EGloamSlot>(); }
	bool IsCore(int32 Id) { return Id >= CoreBase && Id < CoreBase + GloamForge::Cores().Num(); }
	bool IsEnd(int32 Id) { return Id >= EndBase && Id < EndBase + 2 * GloamForge::FeatsHeard; }

	EGloamSlot SlotOf(FName Frame)
	{
		const FGloamItemBase* Base = GloamRules::FindBase(Frame);
		return !Base ? EGloamSlot::Weapon : Base->Slot == EGloamSlot::RingRight ? EGloamSlot::RingLeft : Base->Slot;
	}

	TArray<EGloamSlot> SlotsFor(EGloamHeroClass Who)
	{
		TArray<EGloamSlot> Found;
		for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
		{
			const EGloamSlot Slot = static_cast<EGloamSlot>(Index);
			if (Slot != EGloamSlot::RingRight && GloamCraft::BasesFor(Who, Slot).Num() > 0) { Found.Add(Slot); }
		}
		return Found;
	}

	// The next of a list, round and round. An unknown value counts as the first.
	template <typename T>
	T After(const TArray<T>& List, const T& Now, int32 By)
	{
		const int32 At = FMath::Max(List.IndexOfByKey(Now), 0);
		return List.Num() > 0 ? List[(At + By + List.Num()) % List.Num()] : Now;
	}

	FLinearColor ToneOf(const FGloamCoreRow& Row) { return Row.Part != EGloamPart::None ? GloamParts::Colour(Row.Part) : Amber; }
}

void GloamForgePages::SetNext(GloamCraftPages::ETab Tab) { GloamForgePageLocal::Next = Tab; }

bool GloamForgePages::TakesIt()
{
	return GloamForgePageLocal::Next == GloamCraftPages::ETab::Forge || GloamForgePageLocal::Next == GloamCraftPages::ETab::Memory;
}

// ---------------------------------------------------------------- The page

bool UGloamForgePage::AtHome() const
{
	const AGloamGameMode* Delve = Mode();
	return Delve && Delve->IsAtMooring();
}

bool UGloamForgePage::MayForgeHere() const { return Hero() && GloamForge::OpenAt(Hero()->Data(), AtHome()); }

void UGloamForgePage::Opened()
{
	using namespace GloamForgePageLocal;
	Tab = Next == ETab::Forge && MayForgeHere() ? ETab::Forge : ETab::Memory;
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	Settle(*Who);
	// What is ready first, then what is worn and still listens.
	const FGloamHeroSave& Save = Who->Data();
	Place = 0;
	int32 Listens = INDEX_NONE;
	for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
	{
		const int32 Where = GloamCraft::WornPlace(static_cast<EGloamSlot>(Index));
		const FGloamItem* Item = GloamCraft::ItemAt(Save, Where);
		if (Item && GloamForge::RipeFeat(*Item)) { Place = Where; return; }
		if (Item && Listens == INDEX_NONE && GloamForge::Remembers(*Item)) { Listens = Where; }
	}
	for (int32 Index = 0; Index < Save.Pack.Num(); ++Index)
	{
		if (Save.Pack[Index].IsValid() && GloamForge::RipeFeat(Save.Pack[Index])) { Place = Index; return; }
	}
	Place = Listens != INDEX_NONE ? Listens : 0;
}

int32 UGloamForgePage::IdOf(int32 Where) const
{
	using namespace GloamForgePageLocal;
	return Where >= GloamCraft::WornFrom ? WornBase + Where - GloamCraft::WornFrom : PackBase + Where;
}

int32 UGloamForgePage::FirstFocus() const
{
	return Tab == GloamCraftPages::ETab::Forge ? GloamForgePageLocal::RowBase : IdOf(Place);
}

float UGloamForgePage::HoldFor(EGloamKey Key) const
{
	return Key == EGloamKey::Act && Tab == GloamCraftPages::ETab::Forge ? GloamForgePageLocal::HoldSeconds : 0.f;
}

void UGloamForgePage::Step(float DeltaTime)
{
	Fresh = FMath::Max(0.f, Fresh - DeltaTime);
}

void UGloamForgePage::Show(GloamCraftPages::ETab Which)
{
	using namespace GloamForgePageLocal;
	if (Which == Tab || Which == ETab::Count) { return; }
	Cue(EGloamCue::UiMove);
	if (Which != ETab::Forge && Which != ETab::Memory)
	{
		GloamCraftPages::Open(Ui(), Which);                        // this page is gone after that
		return;
	}
	Tab = Which;
	Next = Which;
	Fresh = 0.f;
	if (Host) { Host->Turned(FirstFocus()); }
}

void UGloamForgePage::Focused(int32 Id, bool bByPad)
{
	using namespace GloamForgePageLocal;
	const UGloamHero* Who = Hero();
	if (!bByPad || !Who || Tab != ETab::Memory) { return; }
	if (IsPack(Id, Who->Data())) { Place = Id - PackBase; }
	else if (IsWorn(Id)) { Place = GloamCraft::WornFrom + Id - WornBase; }
}

void UGloamForgePage::Press(EGloamKey Key)
{
	if (Key == EGloamKey::Prev || Key == EGloamKey::Next) { Show(GloamCraftPages::Beside(Tab, Key == EGloamKey::Next ? 1 : -1, AtHome(), MayForgeHere())); }
	else if (Key == EGloamKey::Act) { Tab == GloamCraftPages::ETab::Forge ? Forge() : Speak(); }
}

void UGloamForgePage::Accept(int32 Id, bool bByPad)
{
	using namespace GloamForgePageLocal;
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	if (GloamCraftPages::TabAt(Id) != ETab::Count) { Show(GloamCraftPages::TabAt(Id)); return; }
	if (Tab == ETab::Forge)
	{
		if (Id == ForgeId) { Forge(); }
		else if (Id >= RowBase && Id < RowBase + RowCount) { Turn(Id - RowBase, 1); }
		else if (IsCore(Id))
		{
			Wish.Core = GloamForge::Cores()[Id - CoreBase].Id;
			Made.Clear();
			Cue(EGloamCue::UiAccept);
			if (bByPad) { SetFocus(ForgeId); }
		}
		return;
	}
	if (IsPack(Id, Who->Data()) || IsWorn(Id))
	{
		Place = IsWorn(Id) ? GloamCraft::WornFrom + Id - WornBase : Id - PackBase;
		Cue(EGloamCue::UiAccept);
		const FGloamItem* Item = GloamCraft::ItemAt(Who->Data(), Place);
		if (bByPad && Item && GloamForge::Remembers(*Item)) { SetFocus(EndBase); }
	}
	else if (IsEnd(Id)) { End(Id - EndBase); }
	else if (Id == SpeakId) { Speak(); }
}

bool UGloamForgePage::Steer(int32 Id, EGloamKey Direction)
{
	using namespace GloamForgePageLocal;
	const UGloamHero* Who = Hero();
	if (!Who) { return false; }
	const int32 By = Direction == EGloamKey::Down || Direction == EGloamKey::Right ? 1 : -1;
	const bool bUpDown = Direction == EGloamKey::Up || Direction == EGloamKey::Down;
	if (Tab == ETab::Forge)
	{
		// The three rows, below them the cores, and the button to the right of the cores.
		if (Id >= RowBase && Id < RowBase + RowCount)
		{
			if (!bUpDown) { Turn(Id - RowBase, By); return true; }
			const int32 Seat = Id - RowBase + By;
			SetFocus(Seat < 0 ? ForgeId : Seat >= RowCount ? CoreBase : RowBase + Seat);
			return true;
		}
		if (IsCore(Id))
		{
			const int32 At = Id - CoreBase;
			const int32 Count = GloamForge::Cores().Num();
			if (Direction == EGloamKey::Up && At < CoreColumns) { SetFocus(RowBase + RowCount - 1); }
			else if (Direction == EGloamKey::Down && At + CoreColumns >= Count) { SetFocus(ForgeId); }
			else if (Direction == EGloamKey::Right && (At % CoreColumns == CoreColumns - 1 || At == Count - 1)) { SetFocus(ForgeId); }
			else if (Direction == EGloamKey::Left && At % CoreColumns == 0) { return true; }
			else { SetFocus(Id + (bUpDown ? By * CoreColumns : By)); }
			return true;
		}
		if (Id == ForgeId)
		{
			const int32 At = FMath::Max(GloamForge::Cores().IndexOfByPredicate([](const FGloamCoreRow& Row) { return Row.Id == Wish.Core; }), 0);
			if (Direction == EGloamKey::Down) { SetFocus(RowBase); }
			else if (Direction != EGloamKey::Right) { SetFocus(CoreBase + At); }
			return true;
		}
		return false;
	}
	if (IsEnd(Id))
	{
		const int32 Most = 2 * GloamForge::FeatsHeard;
		if (Direction == EGloamKey::Left) { SetFocus(IdOf(Place)); }
		else if (bUpDown) { SetFocus(EndBase + (Id - EndBase + By + Most) % Most); }
		return true;
	}
	const bool bEdge = IsPack(Id, Who->Data()) ? (Id - PackBase) % GloamConst::PackColumns == GloamConst::PackColumns - 1 : Id == WornBase + GloamCount<EGloamSlot>() - 1;
	const FGloamItem* Item = GloamCraft::ItemAt(Who->Data(), Place);
	if (bEdge && Direction == EGloamKey::Right && Item && GloamForge::Remembers(*Item))
	{
		SetFocus(EndBase);
		return true;
	}
	return false;
}

void UGloamForgePage::Draw(FGloamGui& G)
{
	using namespace GloamForgePageLocal;
	GloamHeroParts::Dark(G);
	const UGloamHero* Who = Hero();
	const bool bHome = AtHome();
	GloamHeroParts::KeeperHeading(G, EGloamFolk::Bram, TEXT("Tinker's Bench"), bHome);
	if (!Who) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
	GloamHeroParts::Purse(G, 1872.f, 62.f, Who->Data().Filings);
	GloamCraftPages::DrawTabs(G, Tab, bHome, MayForgeHere());
	if (Tab == ETab::Forge) { DrawForge(G, *Who); }
	else { DrawMemory(G, *Who); }
}

// ---------------------------------------------------------------- The forge

void UGloamForgePage::Settle(const UGloamHero& Who)
{
	using namespace GloamForgePageLocal;
	const FGloamItemBase* Base = GloamRules::FindBase(Wish.Frame);
	if (!Base || !Base->ForClass(Who.HeroClass()))
	{
		const TArray<FName> Open = GloamCraft::BasesFor(Who.HeroClass(), EGloamSlot::Weapon);
		Wish.Frame = Open.Num() > 0 ? Open[0] : NAME_None;
	}
	if (!GloamForge::Core(Wish.Core))
	{
		// The first one that the bag has enough of, else the first of all.
		const FGloamCoreRow* Has = GloamForge::Cores().FindByPredicate([&Who](const FGloamCoreRow& Row) { return GloamForge::HaveCore(Who.Data(), Row) > 0; });
		Wish.Core = Has ? Has->Id : GloamForge::Cores()[0].Id;
	}
}

void UGloamForgePage::Turn(int32 Row, int32 By)
{
	using namespace GloamForgePageLocal;
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	const EGloamHeroClass Class = Who->HeroClass();
	if (Row == RowSlot)
	{
		const TArray<FName> Open = GloamCraft::BasesFor(Class, After(SlotsFor(Class), SlotOf(Wish.Frame), By));
		Wish.Frame = Open.Num() > 0 ? Open[0] : Wish.Frame;
	}
	else if (Row == RowFrame) { Wish.Frame = After(GloamCraft::BasesFor(Class, SlotOf(Wish.Frame)), Wish.Frame, By); }
	else
	{
		constexpr int32 Count = GloamCount<EGloamTemper>();
		Wish.Temper = static_cast<EGloamTemper>((GloamIndex(Wish.Temper) + By + Count) % Count);
	}
	Settle(*Who);
	Made.Clear();
	Fresh = 0.f;
	Cue(EGloamCue::UiMove);
}

void UGloamForgePage::DrawForge(FGloamGui& G, const UGloamHero& Who)
{
	using namespace GloamForgePageLocal;
	const FGloamHeroSave& Save = Who.Data();
	const FGloamItemBase* Base = GloamRules::FindBase(Wish.Frame);
	const auto Row = [&](int32 Which, const TCHAR* Name, const FString& Value, const FString& Under)
	{
		const FSlateRect R = Box(GridX, GridY + Which * 92.f, 766.f, 84.f);
		const int32 Id = RowBase + Which;
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 12.f, CutTL | CutBR);
		G.Fit(FSlateRect(R.Left + 22.f, R.Top, R.Left + 170.f, R.Bottom), Name, 19.f, InkDim);
		G.Fit(FSlateRect(R.Left + 222.f, R.Top + (Under.IsEmpty() ? 0.f : 8.f), R.Right - 56.f, Under.IsEmpty() ? R.Bottom : R.Top + 44.f), Value, 22.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		if (!Under.IsEmpty()) { G.Fit(FSlateRect(R.Left + 222.f, R.Top + 44.f, R.Right - 56.f, R.Top + 74.f), Under, 17.f, InkDim); }
		for (const float Way : { -1.f, 1.f })
		{
			const FVector2f Mid(Way < 0.f ? R.Left + 196.f : R.Right - 30.f, R.Top + 42.f);
			const FVector2f Shape[] = { Mid + FVector2f(Way * 9.f, 0.f), Mid + FVector2f(Way * -6.f, 10.f), Mid + FVector2f(Way * -6.f, -10.f) };
			G.Poly(Shape, bLit ? Amber : BrassDim);
		}
		if (bLit) { G.FocusFrame(R, 14.f); }
	};
	Row(RowSlot, TEXT("Place"), GloamRules::SlotName(SlotOf(Wish.Frame)).ToString(), FString());
	Row(RowFrame, TEXT("Frame"), Base ? Base->Name.ToString() : FString(TEXT("nothing")), TEXT("decides what kind of thing it is"));
	Row(RowTemper, TEXT("Temper"), GloamForge::TemperName(Wish.Temper).ToString(), Wish.Temper == EGloamTemper::Over ? TEXT("strongest, and one in four is cursed") : Wish.Temper == EGloamTemper::Slow ? TEXT("more lines, from weak to strong") : TEXT("cheap and even"));
	DrawCores(G, Who);

	const FSlateRect Card(CardX, 128.f, CardX + CardWide, 992.f);
	if (Made.IsValid())
	{
		G.ItemCard(Card, Made, &Who, Who.CanWear(Made) ? GloamHeroScreens::SlotFor(Who, Made) : EGloamSlot::None);
		if (Fresh > 0.f) { G.Rect(Grow(Card, -6.f), WithAlpha(Teal, 0.10f * Fresh)); }
	}
	else { DrawPlan(G, Who, Card); }

	// The bill.
	const GloamForge::FCost Cost = GloamForge::Price(Save, Wish);
	const FGloamCoreRow* Core = GloamForge::Core(Wish.Core);
	const float X = SideX + 26.f;
	const float Room = SideWide - 52.f;
	G.Plate(FSlateRect(SideX, 128.f, SideX + SideWide, 700.f), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
	G.Fit(Box(X, 140.f, Room, 38.f), TEXT("It costs"), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	const auto Pay = [&](float Y, const FString& Name, int32 Have, int32 Need)
	{
		const FString Costs = GloamWords::Cost(Have, Need);
		const float Wide = G.Measure(Costs, 19.f, EGloamFace::Bold).X + 4.f;
		G.Fit(Box(X, Y, Room - Wide - 12.f, 40.f), Name, 19.f, Ink);
		G.Fit(FSlateRect(X + Room - Wide, Y, X + Room, Y + 40.f), Costs, 19.f, Have >= Need ? Teal : Coral, EGloamAlign::Right, EGloamFace::Bold);
	};
	Pay(190.f, TEXT("Filings"), Save.Filings, Cost.Filings);
	if (Core) { Pay(234.f, Core->Name.ToString(), GloamForge::HaveCore(Save, *Core), Cost.Cores); }
	G.Para(X, 296.f, Room, GloamForge::TemperText(Wish.Temper).ToString(), 18.f, Ink, 4);
	G.Para(X, 400.f, Room, TEXT("Nothing breaks here. What is forged can be improved and reworked like anything else. Storied things are never made, only found."), 17.f, InkDim, 4);
	FText Why;
	const bool bMay = GloamForge::MayForge(Save, Wish, &Why);
	if (!bMay) { G.Para(X, 510.f, Room, Why.ToString(), 19.f, Coral, 3, EGloamFace::Bold); }
	G.Button(ForgeId, Box(X, 600.f, Room, 78.f), TEXT("Hold to forge it"), bMay, FString(), HoldSeconds);

	TArray<FGloamPrompt> List;
	if (G.Focus == ForgeId) { List.Add({ EGloamKey::Accept, TEXT("Forge it (hold)"), 0.f, false }); }
	else if (IsCore(G.Focus)) { List.Add({ EGloamKey::Accept, TEXT("Take this core"), 0.f, false }); }
	else { List.Add({ EGloamKey::Accept, TEXT("Next (or left and right)"), 0.f, false }); }
	List.Add({ EGloamKey::Act, TEXT("Forge it (hold)"), HoldSeconds });
	List.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(List);
}

// All 24 cores with how many there are, and in words the one under the highlight.
void UGloamForgePage::DrawCores(FGloamGui& G, const UGloamHero& Who)
{
	using namespace GloamForgePageLocal;
	const TArray<FGloamCoreRow>& Rows = GloamForge::Cores();
	constexpr float Top = GridY + RowCount * 92.f + 42.f;
	G.Fit(Box(GridX, Top - 36.f, 700.f, 28.f), TEXT("Core: one line for sure, and an oddity. Of all you wear, one oddity works at a time"), 18.f, InkDim);
	const FGloamCoreRow* Told = GloamForge::Core(Wish.Core);
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FGloamCoreRow& Row = Rows[Index];
		const int32 Id = CoreBase + Index;
		const FSlateRect R = Box(GridX + (Index % CoreColumns) * 96.f, Top + (Index / CoreColumns) * 96.f, 88.f, 88.f);
		const int32 Have = GloamForge::HaveCore(Who.Data(), Row);
		const bool bChosen = Row.Id == Wish.Core;
		G.Hot(Id, R);
		G.Plate(R, bChosen ? Lit : Raised, bChosen ? Brass : BrassDim, 10.f, CutTL | CutBR);
		const FName Icon = GloamForge::CoreIcon(Row);
		if (G.HasPicture(Icon)) { G.Picture(Icon, FString(), Grow(R, -10.f), FLinearColor::White, Have > 0 ? 1.f : 0.35f); }
		else { G.Disc(FVector2f(R.Left + 44.f, R.Top + 40.f), 20.f, WithAlpha(ToneOf(Row), Have > 0 ? 1.f : 0.35f)); }
		G.Fit(FSlateRect(R.Left + 6.f, R.Bottom - 28.f, R.Right - 6.f, R.Bottom - 2.f), Short(Have), 17.f, Have > 0 ? Ink : InkDim, EGloamAlign::Right, EGloamFace::Bold);
		if (G.Is(Id)) { G.FocusFrame(R, 12.f); Told = &Row; }
		else if (G.Hovered == Id && !G.bPad) { Told = &Row; }
	}
	if (!Told) { return; }
	float Y = Top + FMath::DivideAndRoundUp(Rows.Num(), CoreColumns) * 96.f + 8.f;
	G.Fit(Box(GridX, Y, 766.f, 34.f), Told->Name.ToString(), 22.f, ToneOf(*Told), EGloamAlign::Left, EGloamFace::Bold);
	Y += 36.f;
	const FString Oddity = Told->OddName.ToString() + TEXT(": ") + GloamGear::Words(Told->Oddity).ToString();
	Y += G.Para(GridX, Y, 766.f, Oddity, 18.f, Ink, 3) + 4.f;
	G.Para(GridX, Y, 766.f, Told->Part != EGloamPart::None ? FString(TEXT("From the bag of parts")) : Told->Where.ToString(), 17.f, InkDim, 2);
}

// What is certain and what is open.
void UGloamForgePage::DrawPlan(FGloamGui& G, const UGloamHero& Who, const FSlateRect& Card)
{
	using namespace GloamForgePageLocal;
	const FGloamItemBase* Base = GloamRules::FindBase(Wish.Frame);
	const FGloamCoreRow* Core = GloamForge::Core(Wish.Core);
	const EGloamRarity Rarity = GloamForge::RarityOf(Wish.Temper);
	const FLinearColor Tone = GloamRarityColour(Rarity);
	FGloamItem Sample;
	Sample.Base = Wish.Frame;
	Sample.Rarity = Rarity;
	Sample.ItemLevel = GloamCraft::MadeLevel(Who.Data());
	Sample.bSeen = true;

	G.Plate(Card, GloamStyle::Plate, WithAlpha(Tone, 0.8f), 18.f, CutTL | CutBR);
	const float X = Card.Left + 24.f;
	const float Room = CardWide - 48.f;
	G.ItemCell(0, Box(X, 148.f, 96.f, 96.f), Sample, FString());
	G.Fit(FSlateRect(X + 112.f, 150.f, X + Room, 194.f), Base ? Base->Name.ToString() : FString(TEXT("Nothing")), 25.f, Tone, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(X + 112.f, 196.f, X + Room, 236.f), FString::Printf(TEXT("%s, level %d"), *GloamRules::RarityName(Rarity).ToString(), Sample.ItemLevel), 18.f, InkDim);
	float Y = 260.f;
	G.Rule(X, Y, Room);
	Y += 12.f;
	for (const FGloamAffix& One : GloamRules::BaseStats(Sample))
	{
		G.Fit(Box(X, Y, Room, 28.f), G.StatWords(One), 18.f, Ink);
		Y += 28.f;
	}
	if (!Core) { return; }
	Y += 12.f;
	G.Fit(Box(X, Y, Room, 28.f), TEXT("For sure"), 18.f, InkDim);
	Y += 30.f;
	const EGloamStat Sure = GloamForge::SureStat(Wish.Frame, *Core, Who.HeroClass());
	const int32 Rest = GloamForge::LinesOf(Wish.Temper) - (Sure != EGloamStat::Count ? 1 : 0);
	if (Sure != EGloamStat::Count)
	{
		FGloamAffix Low;
		Low.Stat = Sure;
		FGloamAffix High = Low;
		GloamForge::SureRange(Wish.Temper, Sure, Sample.ItemLevel, Low.Value, High.Value);
		Y += G.Para(X, Y, Room, G.StatWords(Low) + TEXT("\nup to ") + G.StatWords(High), 19.f, Tone, 2, EGloamFace::Bold) + 10.f;
	}
	Y += G.Para(X, Y, Room, Core->OddName.ToString(), 20.f, Amber, 1, EGloamFace::Bold);
	Y += G.Para(X, Y, Room, GloamGear::Words(Core->Oddity).ToString(), 18.f, Ink, 4) + 12.f;
	G.Fit(Box(X, Y, Room, 28.f), TEXT("Open"), 18.f, InkDim);
	Y += 30.f;
	Y += G.Para(X, Y, Room, FString(LineWord[FMath::Clamp(Rest, 0, 4)]) + TEXT(", left to chance"), 19.f, Ink, 2) + 6.f;
	if (Wish.Temper == EGloamTemper::Over) { Y += G.Para(X, Y, Room, FString::Printf(TEXT("One in %d is cursed: one line more, as strong as the next quality, and a price until you turn it."), GloamForge::OverCursedOneIn), 18.f, Coral, 4) + 6.f; }
	if (GloamRarityRank(Rarity) >= GloamRarityRank(EGloamRarity::Gilded)) { G.Para(X, Y, Room, TEXT("It will remember what you do with it."), 17.f, InkDim, 2); }
}

void UGloamForgePage::Forge()
{
	using namespace GloamForgePageLocal;
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	FText Why;
	if (!GloamForge::MayForge(Who->Data(), Wish, &Why)) { Deny(Why.ToString()); return; }
	FGloamItem Fruit;
	Who->Change([&Fruit](FGloamHeroSave& Save)
	{
		Fruit = GloamForge::Forge(Save, Wish);
		return Fruit.IsValid();
	});
	if (!Fruit.IsValid()) { Deny(); return; }
	Made = Fruit;
	Fresh = 1.f;
	Cue(GloamForge::IsCursed(Made) ? EGloamCue::DeepToll : GloamFindSounds::LandCue(Made.Rarity));
	Say(GloamHeroParts::NameOf(Made), GloamRarityColour(Made.Rarity));
}

// ---------------------------------------------------------------- Gear that remembers

void UGloamForgePage::DrawMemory(FGloamGui& G, const UGloamHero& Who)
{
	using namespace GloamForgePageLocal;
	const FGloamHeroSave& Save = Who.Data();
	const int32 Cells = FMath::Min(Save.Pack.Num(), 100);
	const int32 Rows = FMath::Max(FMath::DivideAndRoundUp(Cells, GloamConst::PackColumns), 1);
	const float Gap = FMath::Min(96.f, 576.f / Rows);
	const auto Mark = [&](int32 Id, const FSlateRect& R, const FGloamItem& Item)
	{
		G.ItemCell(Id, R, Item, FString());
		if (Item.IsValid() && !GloamForge::Remembers(Item)) { G.Rect(Grow(R, -2.f), FLinearColor(0.004f, 0.005f, 0.007f, 0.6f)); }
		if (Item.IsValid() && GloamForge::RipeFeat(Item)) { G.Disc(FVector2f(R.Right - 14.f, R.Top + 14.f), 7.f, WithAlpha(Amber, G.Pulse())); }
		if (Id == IdOf(Place) && !G.Is(Id)) { G.Rect(FSlateRect(R.Left + 8.f, R.Bottom + 2.f, R.Right - 8.f, R.Bottom + 6.f), Amber); }
	};
	for (int32 Index = 0; Index < Cells; ++Index)
	{
		Mark(PackBase + Index, Box(GridX + (Index % GloamConst::PackColumns) * 96.f, GridY + (Index / GloamConst::PackColumns) * Gap, FMath::Min(88.f, Gap - 8.f), Gap - 8.f), Save.Pack[Index]);
	}
	float Y = GridY + Rows * Gap + 10.f;
	G.Fit(Box(GridX, Y, 400.f, 28.f), TEXT("Worn"), 18.f, InkDim);
	Y += 32.f;
	for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
	{
		Mark(WornBase + Index, Box(GridX + (Index - 1) * 85.f, Y, 78.f, 78.f), Who.Worn(static_cast<EGloamSlot>(Index)));
	}
	Y += 94.f;

	// Where the pieces with a story wait, so that nobody has to guess.
	int32 Has = 0;
	FString Ways;
	TArray<EGloamStoryWay> Named;
	const TArray<FName> Own = GloamForge::OwnStories(Save);
	for (const FName Id : Own)
	{
		const FGloamStoryRow& Row = *GloamForge::Story(Id);
		if (Save.Forge.Stories.Contains(Id)) { ++Has; }
		else if (!Named.Contains(Row.Way) && Named.Num() < 3)
		{
			Named.Add(Row.Way);
			Ways += (Ways.IsEmpty() ? TEXT("") : TEXT("; ")) + GloamForge::WayText(Row.Way).ToString();
		}
	}
	G.Para(GridX, Y, 766.f, FString::Printf(TEXT("Pieces with a story: %d of %d.%s%s"), Has, Own.Num(), Ways.IsEmpty() ? TEXT("") : TEXT(" Look here next: "), *Ways), 17.f, InkDim, 3);

	const FSlateRect Card(CardX, 128.f, CardX + CardWide, 992.f);
	const FGloamItem* Item = GloamCraft::ItemAt(Save, Place);
	G.ItemCard(Card, Item ? *Item : GloamHeroParts::Nothing(), &Who, EGloamSlot::None);
	if (Fresh > 0.f) { G.Rect(Grow(Card, -6.f), WithAlpha(Teal, 0.10f * Fresh)); }
	DrawDeeds(G, Who, Item ? *Item : GloamHeroParts::Nothing());

	TArray<FGloamPrompt> List;
	if (IsEnd(G.Focus)) { List.Add({ EGloamKey::Accept, TEXT("Write this ending (hold)"), 0.f, false }); }
	else { List.Add({ EGloamKey::Accept, TEXT("Look at its deeds"), 0.f, false }); }
	if (Item && Place >= GloamCraft::WornFrom && GloamForge::VoicesIn(*Item) > 0) { List.Add({ EGloamKey::Act, TEXT("Let it speak") }); }
	List.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(List);
}

void UGloamForgePage::DrawDeeds(FGloamGui& G, const UGloamHero& Who, const FGloamItem& Item)
{
	using namespace GloamForgePageLocal;
	const float X = SideX + 26.f;
	const float Room = SideWide - 52.f;
	G.Plate(FSlateRect(SideX, 128.f, SideX + SideWide, 992.f), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
	// Whether it is heard at all, since only one of each works at a time.
	if (const int32 Voices = GloamForge::VoicesIn(Item); Voices > 0)
	{
		const bool bWorn = Place >= GloamCraft::WornFrom;
		const GloamForge::FVoice Voice = bWorn ? GloamForge::VoiceOf(Who.Data(), static_cast<EGloamSlot>(Place - GloamCraft::WornFrom)) : GloamForge::FVoice();
		const TCHAR* Now = !bWorn ? TEXT("You do not wear this one.") : Voice.Works == Voices ? TEXT("This piece is heard.") : Voice.Works > 0 ? TEXT("This piece is heard in part.") : TEXT("This piece waits.");
		const bool bAsk = bWorn && Voice.Works < Voices;          // then the button stands beside the words, and they need a line more
		G.ParaIn(bAsk ? Box(X, 912.f, Room - 150.f, 72.f) : Box(X, 926.f, Room, 54.f), FString(TEXT("Of all you wear, two stories, one turned curse, one oddity and one ending work. ")) + Now, 16.f, Voice.Works > 0 ? Teal : InkDim);
		if (bAsk)
		{
			const FSlateRect R = Box(X + Room - 140.f, 934.f, 140.f, 44.f);
			G.Hot(SpeakId, R);
			G.Plate(R, G.Is(SpeakId) ? Lit : Raised, G.Is(SpeakId) ? Brass : BrassDim, 8.f, CutTL | CutBR);
			G.Fit(R, TEXT("Let it speak"), 16.f, Ink, EGloamAlign::Centre);
			if (G.Is(SpeakId)) { G.FocusFrame(R, 10.f); }
		}
	}
	if (!Item.IsValid() || !GloamForge::Remembers(Item))
	{
		G.Para(X, 150.f, Room, Item.IsValid() ? TEXT("It is too plain to remember anything. Gilded things and better do.") : TEXT("Choose something you wear or carry."), 20.f, InkDim, 3);
		return;
	}
	int32 Taken = 0;
	while (GloamForge::NoteOf(Item, GloamForge::Notes::Ending, Taken)) { ++Taken; }
	const int32 Most = GloamForge::EndingsFor(Item);
	G.Fit(Box(X, 140.f, Room, 38.f), TEXT("It remembers"), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.ParaIn(Box(X, 178.f, Room, 50.f), Taken >= Most ? FString(TEXT("Its story is written.")) : FString::Printf(TEXT("Wear it and do one of these. Then choose how it ends%s."), Most > 1 ? TEXT(", twice") : TEXT("")), 17.f, InkDim);
	float Y = 230.f;
	const TArray<const FGloamFeatRow*> Heard = GloamForge::Hears(Item);
	for (int32 Index = 0; Index < Heard.Num(); ++Index)
	{
		const FGloamFeatRow& Row = *Heard[Index];
		const bool bRipe = GloamForge::IsRipe(Item, Row);
		int32 Chosen = INDEX_NONE;
		for (int32 Nth = 0; Nth < Taken; ++Nth)
		{
			const FGloamItemNote* Note = GloamForge::NoteOf(Item, GloamForge::Notes::Ending, Nth);
			if (Note->Row == Row.Id) { Chosen = Note->Count; }
		}
		const int32 Done = Chosen != INDEX_NONE ? Row.Need : GloamForge::Progress(Item, Row);
		G.Fit(Box(X, Y, Room - 120.f, 28.f), Row.Text.ToString(), 18.f, bRipe ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(Box(X + Room - 116.f, Y, 116.f, 28.f), FString::Printf(TEXT("%s of %s"), *Short(FMath::Min(Done, Row.Need)), *Short(Row.Need)), 17.f, Done >= Row.Need ? Teal : InkDim, EGloamAlign::Right);
		G.Rect(Box(X, Y + 30.f, Room, 4.f), WithAlpha(BrassDim, 0.5f));
		G.Rect(Box(X, Y + 30.f, Room * static_cast<float>(Done) / FMath::Max(Row.Need, 1), 4.f), bRipe ? Amber : Brass);
		Y += 38.f;
		for (int32 Which = 0; Which < 2; ++Which)
		{
			const int32 Id = EndBase + Index * 2 + Which;
			const FSlateRect R = Box(X, Y, Room, 88.f);
			G.Hot(Id, R, bRipe ? HoldSeconds : 0.f);
			const bool bIs = Chosen == Which;
			G.Plate(R, G.Is(Id) ? Lit : Raised, bIs ? Teal : bRipe ? Brass : BrassDim, 10.f, CutTL | CutBR);
			if (G.Is(Id) && bRipe && G.HoldDone > 0.f) { G.Rect(FSlateRect(R.Left + 3.f, R.Bottom - 7.f, R.Left + 3.f + (Room - 6.f) * G.HoldDone, R.Bottom - 3.f), Amber); }
			G.Fit(Box(R.Left + 14.f, R.Top + 6.f, Room - 28.f, 28.f), Row.Titles[Which].ToString(), 18.f, bIs ? Teal : bRipe ? Amber : InkDim, EGloamAlign::Left, EGloamFace::Bold);
			G.ParaIn(Box(R.Left + 14.f, R.Top + 33.f, Room - 28.f, 49.f), GloamGear::Words(Row.Endings[Which]).ToString(), 16.f, bIs || bRipe ? Ink : InkDim);
			if (G.Is(Id)) { G.FocusFrame(R, 12.f); }
			Y += 94.f;
		}
		Y += 4.f;
	}
}

void UGloamForgePage::End(int32 Which)
{
	using namespace GloamForgePageLocal;
	UGloamHero* Who = Hero();
	const FGloamItem* Item = Who ? GloamCraft::ItemAt(Who->Data(), Place) : nullptr;
	const TArray<const FGloamFeatRow*> Heard = Item ? GloamForge::Hears(*Item) : TArray<const FGloamFeatRow*>();
	if (!Heard.IsValidIndex(Which / 2)) { Deny(); return; }
	const FGloamFeatRow& Row = *Heard[Which / 2];
	if (!GloamForge::IsRipe(*Item, Row))
	{
		Deny(GloamForge::Progress(*Item, Row) >= Row.Need ? TEXT("Its story is written.") : TEXT("You have not done that yet."));
		return;
	}
	const int32 Where = Place;
	const FName Id = Row.Id;
	const bool bDone = Who->Change([Where, Id, Which](FGloamHeroSave& Save)
	{
		FGloamItem* Own = Where >= GloamCraft::WornFrom ? Save.Worn.Find(static_cast<EGloamSlot>(Where - GloamCraft::WornFrom)) : Save.Pack.IsValidIndex(Where) ? &Save.Pack[Where] : nullptr;
		if (!Own || !GloamForge::TakeEnding(*Own, Id, Which % 2)) { return false; }
		if (Where >= GloamCraft::WornFrom) { GloamForge::Speak(Save, static_cast<EGloamSlot>(Where - GloamCraft::WornFrom), Id); }      // who has just written it wants to hear it
		return true;
	});
	if (!bDone) { Deny(); return; }
	Fresh = 1.f;
	Cue(EGloamCue::PickupStoried);
	if (const FGloamItem* Now = GloamCraft::ItemAt(Who->Data(), Place)) { Say(GloamHeroParts::NameOf(*Now), GloamRarityColour(Now->Rarity)); }
}

// The next voice of the chosen piece takes the place of the one that was heard.
void UGloamForgePage::Speak()
{
	using namespace GloamForgePageLocal;
	UGloamHero* Who = Hero();
	const FGloamItem* Item = Who ? GloamCraft::ItemAt(Who->Data(), Place) : nullptr;
	if (!Item || GloamForge::VoicesIn(*Item) == 0) { Deny(TEXT("It has nothing to say yet.")); return; }
	if (Place < GloamCraft::WornFrom) { Deny(TEXT("Wear it first.")); return; }
	const EGloamSlot Slot = static_cast<EGloamSlot>(Place - GloamCraft::WornFrom);
	FName Spoken;
	Who->Change([Slot, &Spoken](FGloamHeroSave& Save)
	{
		Spoken = GloamForge::SpeakNext(Save, Slot);
		return !Spoken.IsNone();
	});
	if (Spoken.IsNone()) { Deny(TEXT("All it has to say is heard already.")); return; }
	Cue(EGloamCue::UiEquip);
	if (const FGloamCoreRow* Core = GloamForge::Core(Spoken)) { Say(Core->OddName.ToString(), Teal); }
	else if (const FGloamFeatRow* Deed = GloamForge::Feat(Spoken)) { Say(Deed->Text.ToString(), Teal); }
	else if (const FGloamStoryRow* Tale = GloamForge::Story(Spoken)) { Say(Tale->Name.ToString(), Teal); }
	else if (const FGloamCurseRow* Curse = GloamForge::Curse(Spoken)) { Say(Curse->TurnedName.ToString(), Teal); }
}

TSharedPtr<FGloamPage> MakeGloamForgePage() { return MakeShared<UGloamForgePage>(); }
