#include "Ui/GloamTravelBookPage.h"

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "HAL/IConsoleManager.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamTravels.h"
#include "Ui/GloamMenus.h"
#include "Ui/GloamPages4.h"
#include "World/GloamGreatSights.h"
#include "World/GloamPasts.h"

namespace GloamTravelBookLocal
{
	constexpr float RowHigh = 84.f;
	constexpr float RowStep = 94.f;
	constexpr float ListTop = 176.f;
	constexpr float ListHigh = 800.f;
	constexpr int32 MostFacts = 8;

	int32 LastLeaf = 0;                             // the page opens where it was shut

	// Handed in while the parts of the floor open, once for the whole program.
	TArray<GloamTravelBook::FLeaf>& Leaves()
	{
		static TArray<GloamTravelBook::FLeaf> All;
		return All;
	}

	// "GlassCarp" as somebody would say it, for a kind whose words are not there.
	FString Said(FName Id)
	{
		FString Out = FName::NameToDisplayString(Id.ToString(), false);
		Out.TrimStartAndEndInline();
		return Out;
	}

	// The fish as the save alone tells them. Stands in the book as long as nobody hands in a better leaf.
	void PlainFish(const FGloamHeroSave& Hero, TArray<GloamTravelBook::FRow>& Out)
	{
		TArray<FName> Kinds;
		Hero.Below.FishCaught.GetKeys(Kinds);
		Kinds.Sort(FNameLexicalLess());
		for (const FName& Kind : Kinds)
		{
			const int32 Count = Hero.Below.FishCaught.FindRef(Kind);
			if (Count <= 0) { continue; }
			GloamTravelBook::FRow& Row = Out.AddDefaulted_GetRef();
			Row.Title = Said(Kind);
			Row.Right = FString::Printf(TEXT("%d caught"), Count);
			Row.Colour = GloamStyle::Teal;
			Row.Facts.Emplace(TEXT("Caught"), FString::FromInt(Count));
			if (const float* Best = Hero.Below.FishBest.Find(Kind)) { Row.Facts.Emplace(TEXT("The heaviest"), FString::Printf(TEXT("%.1f kg"), *Best)); }
			if (const int32* Held = Hero.Below.FishHeld.Find(Kind); Held && *Held > 0) { Row.Facts.Emplace(TEXT("In the bucket"), FString::FromInt(*Held)); }
		}
	}

	void Star(FGloamGui& G, const FVector2f& Middle, float Size, const FLinearColor& Colour)
	{
		// Five points as five kites: the painter only knows convex shapes.
		for (int32 Point = 0; Point < 5; ++Point)
		{
			const float At = 72.f * Point;
			const FVector2f Kite[] = { Middle, GloamStyle::Around(Middle, Size * 0.42f, At - 36.f), GloamStyle::Around(Middle, Size, At), GloamStyle::Around(Middle, Size * 0.42f, At + 36.f) };
			G.Poly(Kite, Colour);
		}
	}
}

void GloamTravelBook::HandIn(const FLeaf& Leaf)
{
	TArray<FLeaf>& All = GloamTravelBookLocal::Leaves();
	if (FLeaf* Old = All.FindByPredicate([&Leaf](const FLeaf& One) { return One.Id == Leaf.Id; })) { *Old = Leaf; return; }
	All.Add(Leaf);
}

// ---------------------------------------------------------------- What stands in it

int32 UGloamTravelBookPage::NumLeaves() const { return 1 + GloamTravelBookLocal::Leaves().Num(); }

void UGloamTravelBookPage::Opened()
{
	if (!GloamTravelBookLocal::Leaves().ContainsByPredicate([](const GloamTravelBook::FLeaf& One) { return One.Id == FName(TEXT("Fish")); }))
	{
		GloamTravelBook::FLeaf Fish;
		Fish.Id = TEXT("Fish");
		Fish.Name = FText::FromString(TEXT("Fish"));
		Fish.Empty = TEXT("Nothing has bitten yet. Look for a still pool below, or for the end of the dock.");
		Fish.Fill = &GloamTravelBookLocal::PlainFish;
		GloamTravelBook::HandIn(Fish);
	}
	Leaf = FMath::Clamp(GloamTravelBookLocal::LastLeaf, 0, NumLeaves() - 1);
	Marked = 0;
	Fill();
}

void UGloamTravelBookPage::Fill()
{
	Rows.Reset();
	Places.Reset();
	List = FGloamScroll();
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	if (Leaf > 0)
	{
		const GloamTravelBook::FLeaf& Mine = GloamTravelBookLocal::Leaves()[Leaf - 1];
		if (Mine.Fill) { Mine.Fill(Who->Data(), Rows); }
	}
	else
	{
		const TArray<FGloamTravelEntry>& Travels = Who->Data().Below.Travels;
		for (int32 Index = Travels.Num() - 1; Index >= 0; --Index)
		{
			const FGloamTravelEntry& One = Travels[Index];
			GloamTravelBook::FRow& Row = Rows.AddDefaulted_GetRef();
			Places.Add(Index);
			Row.Title = GloamTravels::Title(One).ToString();
			Row.Under = FString::Printf(TEXT("Floor %d, %s"), One.Recipe.Floor, *GloamTravels::Place(One).ToString());
			Row.Right = GloamTravels::Stay(One.Seconds);
			Row.Facts.Emplace(TEXT("Floor"), FString::FromInt(One.Recipe.Floor));
			Row.Facts.Emplace(TEXT("Region"), GloamTravels::Place(One).ToString());
			const FText Sight = AGloamGreatSight::NameOf(One.Landmark);
			Row.Facts.Emplace(TEXT("Landmark"), Sight.IsEmpty() ? FString(TEXT("none")) : Sight.ToString());
			Row.Facts.Emplace(TEXT("Sky"), GloamTravels::Sky(One).ToString());
			Row.Facts.Emplace(TEXT("You stayed"), GloamTravels::Stay(One.Seconds));
			Row.Facts.Emplace(TEXT("Best find"), One.BestFind.IsEmpty() ? FString(TEXT("nothing worth a line")) : One.BestFind);
			Row.Words = One.Recipe.Style == GloamIndex(EGloamFloorStyle::Arena)
				? TEXT("Somebody waited here. A hall like this one never becomes an Old Floor.")
				: TEXT("Behind some side doors lies an old floor, grown over. It is one of your favorites, when you have any.");
		}
	}
	Marked = FMath::Clamp(Marked, 0, FMath::Max(0, Rows.Num() - 1));
}

int32 UGloamTravelBookPage::FirstFocus() const { return RowBase + Marked; }

void UGloamTravelBookPage::Focused(int32 Id, bool bByPad)
{
	using namespace GloamTravelBookLocal;
	const int32 Row = Id - RowBase;
	if (!Rows.IsValidIndex(Row)) { return; }
	Marked = Row;
	if (bByPad) { List.Show(Row * RowStep, Row * RowStep + RowHigh, ListHigh); }
}

void UGloamTravelBookPage::Turn(int32 By)
{
	const int32 All = NumLeaves();
	Leaf = ((Leaf + By) % All + All) % All;
	GloamTravelBookLocal::LastLeaf = Leaf;
	Marked = 0;
	Fill();
	Cue(EGloamCue::PageRustle);
	if (Host) { Host->Turned(RowBase); }
}

void UGloamTravelBookPage::Favourite()
{
	UGloamHero* Who = Hero();
	if (Leaf != 0 || !Who || !Places.IsValidIndex(Marked)) { return; }
	if (Game() && Game()->IsLent()) { Deny(TEXT("This hero is lent. Nothing is written into its book.")); return; }
	GloamTravels::EMark Done = GloamTravels::EMark::Nothing;
	const int32 Place = Places[Marked];
	Who->Change([Place, &Done](FGloamHeroSave& Data)
	{
		Done = GloamTravels::Mark(Data.Below, Place);
		return Done == GloamTravels::EMark::Set || Done == GloamTravels::EMark::Taken;
	});
	switch (Done)
	{
	case GloamTravels::EMark::Set:   Cue(EGloamCue::UiEquip); Say(TEXT("One of your favorites. It stays in the book."), GloamStyle::Amber); break;
	case GloamTravels::EMark::Taken: Cue(EGloamCue::UiMove); break;
	case GloamTravels::EMark::Full:  Deny(FString::Printf(TEXT("You have %d favorites. Take the mark off another one first."), FGloamBelowSave::MostFavourites)); break;
	default: Deny(); break;
	}
}

void UGloamTravelBookPage::Accept(int32 Id, bool bByPad)
{
	if (Id >= GloamHotId::TabBase && Id < GloamHotId::TabBase + NumLeaves())
	{
		if (Id - GloamHotId::TabBase != Leaf) { Turn(Id - GloamHotId::TabBase - Leaf); }
		return;
	}
	if (!Rows.IsValidIndex(Id - RowBase)) { return; }
	Marked = Id - RowBase;
	if (Leaf > 0)
	{
		// The leaf may shut the book, and this page with it: nothing of the page is touched after that.
		const TFunction<bool(UGloamUi*, int32)> Do = GloamTravelBookLocal::Leaves()[Leaf - 1].Do;
		const int32 Row = Marked;
		if (Do && Do(Ui(), Row)) { Fill(); Marked = FMath::Clamp(Row, 0, FMath::Max(0, Rows.Num() - 1)); }
		return;
	}
	Favourite();
}

void UGloamTravelBookPage::Press(EGloamKey Key)
{
	if (Key == EGloamKey::Prev) { Turn(-1); }
	else if (Key == EGloamKey::Next) { Turn(1); }
}

// ---------------------------------------------------------------- How it looks

void UGloamTravelBookPage::DrawTabs(FGloamGui& G)
{
	using namespace GloamStyle;
	const TArray<GloamTravelBook::FLeaf>& Others = GloamTravelBookLocal::Leaves();
	float X = 96.f;
	X += G.Badge(X, 136.f, GloamNav::Label(EGloamKey::Prev, G.bPad)) + 12.f;
	for (int32 Index = 0; Index < NumLeaves(); ++Index)
	{
		const int32 Id = GloamHotId::TabBase + Index;
		const FSlateRect R = Box(X, 110.f, 190.f, 50.f);
		const bool bHere = Index == Leaf;
		const bool bOver = G.Hovered == Id && !G.bPad;
		G.Hot(Id, R, 0.f, true);
		G.Plate(R, bHere ? Lit : bOver ? Raised : GloamStyle::Plate, bHere ? Brass : BrassDim, 12.f, CutTL | CutTR);
		G.Fit(Grow(R, -8.f), Index == 0 ? FString(TEXT("Floors")) : Others[Index - 1].Name.ToString(), 20.f, bHere ? Amber : bOver ? Ink : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
		X += 198.f;
	}
	G.Badge(X + 4.f, 136.f, GloamNav::Label(EGloamKey::Next, G.bPad));
}

void UGloamTravelBookPage::DrawRow(FGloamGui& G, int32 Index, const FSlateRect& R)
{
	using namespace GloamStyle;
	const GloamTravelBook::FRow& Row = Rows[Index];
	const bool bLit = G.Is(RowBase + Index);
	G.Plate(R, bLit ? Lit : Raised, Index == Marked ? Amber : BrassDim, 14.f);
	const FSlateRect Sign = Box(R.Left + 14.f, R.Top + 14.f, 56.f, 56.f);
	const FVector2f Mid = MidOf(Sign);
	const UGloamHero* Who = Hero();
	const bool bFloors = Leaf == 0 && Who && Places.IsValidIndex(Index) && Who->Data().Below.Travels.IsValidIndex(Places[Index]);
	if (bFloors)
	{
		// The number of the floor in a ring, whose colour is that of the best find.
		const FGloamTravelEntry& One = Who->Data().Below.Travels[Places[Index]];
		G.Arc(Mid, 26.f, 0.f, 360.f, One.BestFind.IsEmpty() ? BrassDim : GloamRarityColour(GloamTravels::Rarity(One)), 3.f);
		G.Fit(Grow(Sign, -8.f), FString::FromInt(One.Recipe.Floor), 20.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
		if (One.bFavourite) { GloamTravelBookLocal::Star(G, FVector2f(R.Right - 34.f, R.Top + 26.f), 15.f, Amber); }
	}
	else if (!Row.bKnown) { G.Fit(Sign, TEXT("?"), 30.f, InkDim, EGloamAlign::Centre, EGloamFace::Bold); }
	else if (!Row.Icon.IsNone() && G.HasPicture(Row.Icon)) { G.Picture(Row.Icon, FString(), Sign, Row.Colour); }
	else
	{
		const FVector2f Stone[] = { Mid + FVector2f(0.f, -20.f), Mid + FVector2f(20.f, 0.f), Mid + FVector2f(0.f, 20.f), Mid + FVector2f(-20.f, 0.f) };
		G.Poly(Stone, Row.Colour);
	}
	const float X = R.Left + 88.f;
	const bool bTwo = !Row.Under.IsEmpty();
	G.Fit(FSlateRect(X, R.Top + 8.f, R.Right - 200.f, bTwo ? R.Top + 46.f : R.Bottom - 8.f), Row.Title, 23.f, Row.bKnown ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
	if (bTwo) { G.Fit(FSlateRect(X, R.Top + 44.f, R.Right - 200.f, R.Top + 76.f), Row.Under, 18.f, InkDim); }
	G.Fit(FSlateRect(R.Right - 192.f, R.Top + 44.f, R.Right - 20.f, R.Top + 76.f), Row.Right, 18.f, InkDim, EGloamAlign::Right);
	if (bLit) { G.FocusFrame(R, 14.f); }
}

void UGloamTravelBookPage::DrawSide(FGloamGui& G, const FSlateRect& R)
{
	using namespace GloamStyle;
	G.Plate(R, WithAlpha(GloamStyle::Plate, 0.94f), BrassDim, 20.f);
	const float X = R.Left + 40.f;
	const float Room = R.Right - R.Left - 80.f;
	if (!Rows.IsValidIndex(Marked))
	{
		const FString Words = Leaf == 0 ? FString(TEXT("The book is empty. Every floor you stand on from now on gets a page."))
			: GloamTravelBookLocal::Leaves()[Leaf - 1].Empty;
		G.ParaIn(FSlateRect(X, R.Top + 40.f, X + Room, R.Top + 240.f), Words, 22.f, InkDim);
		return;
	}
	const GloamTravelBook::FRow& Row = Rows[Marked];
	G.Fit(Box(X, R.Top + 30.f, Room, 46.f), Row.Title, 30.f, Row.bKnown ? Amber : InkDim, EGloamAlign::Left, EGloamFace::Bold);
	if (!Row.Under.IsEmpty()) { G.Fit(Box(X, R.Top + 78.f, Room, 34.f), Row.Under, 20.f, Ink); }
	float Y = R.Top + 138.f;
	const UGloamHero* Who = Hero();
	const FGloamTravelEntry* Floor = Leaf == 0 && Who && Places.IsValidIndex(Marked) && Who->Data().Below.Travels.IsValidIndex(Places[Marked]) ? &Who->Data().Below.Travels[Places[Marked]] : nullptr;
	for (int32 Index = 0; Index < FMath::Min(Row.Facts.Num(), GloamTravelBookLocal::MostFacts); ++Index)
	{
		const TPair<FString, FString>& Fact = Row.Facts[Index];
		const bool bFind = Floor && !Floor->BestFind.IsEmpty() && Index == Row.Facts.Num() - 1;
		G.Fit(Box(X, Y, 220.f, 38.f), Fact.Key, 20.f, InkDim);
		G.Fit(Box(X + 220.f, Y, Room - 220.f, 38.f), Fact.Value, 20.f, bFind ? FMath::Lerp(GloamRarityColour(GloamTravels::Rarity(*Floor)), Ink, 0.25f) : Ink, EGloamAlign::Right);
		Y += 44.f;
	}
	if (!Row.Words.IsEmpty()) { G.ParaIn(FSlateRect(X, Y + 14.f, X + Room, FMath::Min(Y + 150.f, R.Bottom - 110.f)), Row.Words, 19.f, FMath::Lerp(InkDim, Ink, 0.5f)); }
	if (Floor)
	{
		const int32 Have = GloamTravels::NumFavourites(Who->Data().Below);
		GloamTravelBookLocal::Star(G, FVector2f(X + 14.f, R.Bottom - 58.f), 15.f, Floor->bFavourite ? Amber : BrassDim);
		G.Fit(Box(X + 42.f, R.Bottom - 78.f, Room - 42.f, 40.f), FString::Printf(TEXT("%s  (%d of %d)"), Floor->bFavourite ? TEXT("One of your favorites") : TEXT("Not marked"), Have, FGloamBelowSave::MostFavourites), 20.f, Floor->bFavourite ? Amber : InkDim);
	}
}

void UGloamTravelBookPage::Draw(FGloamGui& G)
{
	using namespace GloamStyle;
	using namespace GloamTravelBookLocal;
	GloamMenus::Backdrop(G, FVector2f(1500.f, 330.f), 0.45f);
	G.Heading(96.f, 36.f, TEXT("The travel book"), 40.f);
	DrawTabs(G);
	const FSlateRect View(88.f, ListTop, 946.f, ListTop + ListHigh);
	G.BeginScroll(View);
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FSlateRect R = Box(96.f, ListTop + 4.f + Index * RowStep - List.Now, 840.f, RowHigh);
		G.Hot(RowBase + Index, R);
		if (R.Bottom >= View.Top && R.Top <= View.Bottom) { DrawRow(G, Index, R); }
	}
	G.EndScroll(View, List, Rows.Num() * RowStep);
	DrawSide(G, FSlateRect(1000.f, ListTop, 1824.f, ListTop + ListHigh));

	TArray<FGloamPrompt> Row;
	const UGloamHero* Who = Hero();
	if (Leaf == 0 && Who && Places.IsValidIndex(Marked) && Who->Data().Below.Travels.IsValidIndex(Places[Marked]))
	{
		Row.Add({ EGloamKey::Accept, Who->Data().Below.Travels[Places[Marked]].bFavourite ? TEXT("Take the mark off") : TEXT("Mark as a favorite"), 0.f, false });
	}
	if (Leaf > 0 && Rows.IsValidIndex(Marked) && GloamTravelBookLocal::Leaves()[Leaf - 1].Offer)
	{
		const FString Offer = GloamTravelBookLocal::Leaves()[Leaf - 1].Offer(Ui(), Marked);
		if (!Offer.IsEmpty()) { Row.Add({ EGloamKey::Accept, Offer, 0.f, false }); }
	}
	Row.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(Row, 96.f);
}

TSharedPtr<FGloamPage> MakeGloamTravelBookPage() { return MakeShared<UGloamTravelBookPage>(); }

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamTravelBookLocal
{
	FAutoConsoleCommandWithWorldAndArgs OpenCommand(TEXT("Gloam.Watches.Book"), TEXT("Opens the travel book. A number: which leaf, 0 are the floors"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			LastLeaf = Args.Num() > 0 ? FMath::Max(0, FCString::Atoi(*Args[0])) : 0;
			if (UGloamUi* Screens = UGloamUi::Get(World)) { Screens->OpenScreen(EGloamScreen::TravelBook); }
		}));

	// Only for a hero that is never saved: the book of somebody who has been around.
	FAutoConsoleCommandWithWorldAndArgs FillCommand(TEXT("Gloam.Watches.FillBook"), TEXT("Writes that many made-up floors into the travel book of a hero of a tour (12)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGloamGameInstance* Slots = UGloamGameInstance::Get(World);
			UGloamHero* Who = UGloamGameInstance::HeroOf(World);
			if (!Slots || !Who || !Slots->IsTemporary()) { UE_LOG(LogGloam, Display, TEXT("Only for the hero of a tour (Gloam.PlayAs)")); return; }
			const int32 Count = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 70) : 12;
			Who->Change([Count](FGloamHeroSave& Data)
			{
				static const TCHAR* Sights[] = { TEXT("HangingShip"), TEXT("GiantBell"), TEXT("DeadLighthouse"), TEXT("GreatSkull") };
				static const TCHAR* Finds[] = { TEXT("Tidewound Boots"), TEXT("Lamp of the Second Floor"), TEXT("Patient Ring"), TEXT("Coat with Nine Pockets") };
				for (int32 Index = 0; Index < Count; ++Index)
				{
					FRandomStream Rng(900 + Index);
					FGloamTravelEntry One;
					One.Visit = -1 - Index;                         // no real floor has such a number
					One.Recipe.Floor = 1 + Index;
					One.Recipe.Seed = 40000 + Index * 7919;
					One.Recipe.Style = GloamIndex(EGloamFloorStyle::Rings);
					One.Recipe.Biome = Rng.RandHelper(GloamCount<EGloamBiome>());
					One.Past = GloamPasts::Pick(One.Recipe.Floor, One.Recipe.Seed);
					One.Condition = GloamConditions::Pick(static_cast<EGloamBiome>(One.Recipe.Biome), One.Recipe.Floor, One.Recipe.Seed);
					One.Landmark = Index % 3 == 0 ? FName(Sights[Index / 3 % UE_ARRAY_COUNT(Sights)]) : FName();
					One.Light = static_cast<EGloamSkyLight>(Rng.RandHelper(GloamCount<EGloamSkyLight>()));
					One.Weather = One.Light == EGloamSkyLight::Roof ? EGloamWeather::None : static_cast<EGloamWeather>(Rng.RandHelper(GloamCount<EGloamWeather>()));
					One.Seconds = Rng.FRandRange(40.f, 900.f);
					One.BestFind = Index % 5 == 4 ? FString() : FString(Finds[Index % UE_ARRAY_COUNT(Finds)]);
					One.BestRarity = Rng.RandHelper(GloamCount<EGloamRarity>());
					Data.Below.Travels.Add(One);
				}
				GloamBelow::TrimTravels(Data.Below);
				return true;
			});
		}));
}
#endif
