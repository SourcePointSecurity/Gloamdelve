#include "Ui/GloamChartPage.h"
#include "Rules/GloamAtlas.h"
#include "Rules/GloamConditions.h"
#include "Ui/GloamAtlasGrid.h"

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Math/RandomStream.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamErrands.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamHeroScreens.h"
#include "Ui/GloamPages4.h"
#include "World/GloamOmens.h"
#include "World/GloamRoadPick.h"
#include "World/GloamRoads.h"
#include "Foes/GloamGatekeepers.h"
#include "World/GloamWaystations.h"

namespace GloamChartPageLocal
{
	using namespace GloamStyle;
	using namespace GloamHeroParts;

	const FLinearColor Paper(0.330f, 0.255f, 0.160f);
	const FLinearColor PaperLow(0.235f, 0.175f, 0.105f);
	const FLinearColor Soot(0.022f, 0.014f, 0.009f);        // the ink
	const FLinearColor SootDim(0.085f, 0.058f, 0.035f);

	const FSlateRect Sheet(48.f, 104.f, 1130.f, 992.f);
	const FSlateRect Card(1158.f, 104.f, 1872.f, 992.f);
	constexpr float HereY = 372.f;
	constexpr float BossY = 912.f;
	constexpr float SeatTop = 484.f;
	constexpr float SeatBottom = 794.f;
	constexpr float WayRow = 92.f;

	float SheetMiddle() { return (Sheet.Left + Sheet.Right) * 0.5f; }

	// The same seals and offer dots appear on both a square and its key.
	void AtlasSeal(FGloamGui& G, const FVector2f& At)
	{
		G.Disc(At, 11.f, FLinearColor(0.32f, 0.026f, 0.012f));
		G.Line(At + FVector2f(-5.f, 0.f), At + FVector2f(-1.f, 4.f), Amber, 2.5f);
		G.Line(At + FVector2f(-1.f, 4.f), At + FVector2f(6.f, -4.f), Amber, 2.5f);
	}

	void BrowseHint(FGloamGui& G, float X, float Right, const TCHAR* What)
	{
		X += G.Badge(X, 63.f, G.bPad ? TEXT("D-pad") : TEXT("Arrows")) + 12.f;
		G.Fit(FSlateRect(X, 38.f, Right, 88.f), What, 18.f, Ink);
	}

	// Only the disposable pad tour needs these. Log the actual focus, including
	// page crossings, instead of guessing the selection from the keys sent.
	void TraceAtlas(const TCHAR* What, int32 Index, int32 Road)
	{
#if !UE_BUILD_SHIPPING
		FString Tour;
		if (FParse::Value(FCommandLine::Get(), TEXT("-GloamTour="), Tour))
		{
			UE_LOG(LogGloam, Display, TEXT("Atlas pad %s region %d page %d offer %d"), What, Index + 1, GloamAtlasGrid::Page(Index) + 1, Road + 1);
		}
#endif
	}

	FVector2f Bend(const FVector2f& A, const FVector2f& B, const FVector2f& C, const FVector2f& D, float T)
	{
		const float U = 1.f - T;
		return A * (U * U * U) + B * (3.f * U * U * T) + C * (3.f * U * T * T) + D * (T * T * T);
	}

	FString FloorsOf(int32 Stretch)
	{
		const int32 Last = GloamChart::LastFloorOf(Stretch);
		return FString::Printf(TEXT("Floors %d to %d"), Last - GloamChart::Floors + 1, Last);
	}

	FString RegionWord(EGloamBiome Biome) { return Biome < EGloamBiome::Count ? GloamRules::BiomeName(Biome).ToString() : FString(TEXT("Nobody knows")); }

	FString BossWord(EGloamFoeKind Kind) { return Kind < EGloamFoeKind::Count ? GloamRules::Foe(Kind).Name.ToString() : FString(TEXT("Somebody")); }

	TArray<GloamFieldBook::FStroke> SignOf(EGloamFoeKind Kind)
	{
		const GloamFieldBook::FEntry* Page = GloamFieldBook::Find(GloamFieldBook::IdOf(Kind));
		return Page ? GloamFieldBook::ReadSign(Page->Sign) : TArray<GloamFieldBook::FStroke>();
	}

	void FieldNotes(FGloamGui& G, const FGloamHeroSave& Life, EGloamBiome Region, EGloamFoeKind Offered)
	{
		using Foe = EGloamFoeKind;
		Foe Host = GloamGatekeepers::HomeOf(Region);
		if (Region == EGloamBiome::Town) { Host = Foe::MayorOfTin; }
		else if (Region == EGloamBiome::Maw) { Host = Foe::TheDream; }
		const Foe Rival = GloamGatekeepers::RivalOf(Region);
		const Foe First = Offered < Foe::Count ? Offered : Host;
		const Foe Second = Rival < Foe::Count && Rival != First ? Rival : Host != First ? Host : Foe::Count;
		const float Left = Card.Left + 36.f;
		const float Right = Card.Right - 36.f;
		G.Fit(FSlateRect(Left, 404.f, Right, 443.f), TEXT("Keepers and trophies"), 22.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		auto Keeper = [&](Foe Kind, const TCHAR* Label, float Top)
		{
			if (Kind >= Foe::Count)
			{
				if (First < Foe::Count)
				{
					G.ParaIn(FSlateRect(Left, Top + 10.f, Right, Top + 78.f), TEXT("Other keepers can claim this gate on a later visit. Check the offered road before you choose."), 19.f, InkDim);
				}
				else
				{
					G.ParaIn(FSlateRect(Left, Top + 10.f, Right, Top + 78.f), TEXT("There is no fixed keeper here. When a road to this region opens, check the chart for the keeper and trophy."), 19.f, InkDim);
				}
				return;
			}
			const EGloamPart Token = GloamParts::OfBoss(Kind);
			const FSlateRect Art(Left, Top, Left + 72.f, Top + 72.f);
			if (G.HasPicture(GloamParts::Icon(Token))) { G.Picture(GloamParts::Icon(Token), FString(), Art, GloamParts::Colour(Token)); }
			const TCHAR* Trait = GloamHeroParts::ElementName(GloamGatekeepers::SignatureElement(Kind));
			const FString Line = FString::Printf(TEXT("%s     /     %s     /     %d held"), Trait, *GloamParts::Name(Token).ToString(), GloamParts::Have(Life, Token));
			G.Fit(FSlateRect(Left + 90.f, Top, Right - 138.f, Top + 34.f), BossWord(Kind), 22.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(Right - 135.f, Top, Right, Top + 34.f), Label, 18.f, Teal, EGloamAlign::Right, EGloamFace::Bold);
			G.Fit(FSlateRect(Left + 90.f, Top + 37.f, Right, Top + 71.f), Line, 19.f, Ink);
		};
		Keeper(First, Offered < Foe::Count ? TEXT("On this road") : TEXT("Resident"), 452.f);
		if (First < Foe::Count || Second < Foe::Count)
		{
			Keeper(Second, Second == Rival ? TEXT("Rival") : TEXT("Resident"), 540.f);
		}
		G.Rule(Left, 630.f, Right - Left);
		G.Fit(FSlateRect(Left, 641.f, Right, 678.f), TEXT("Tools on this stretch"), 22.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		for (const int32 Step : { 2, 4 })
		{
			const GloamWaystations::FTool* Tool = GloamWaystations::Usual(Region, Step);
			if (!Tool) { continue; }
			const float Top = Step == 2 ? 687.f : 767.f;
			const FString Name = FName::NameToDisplayString(UTF8_TO_TCHAR(Tool->Id), false);
			G.Plate(FSlateRect(Left, Top + 7.f, Left + 118.f, Top + 59.f), Soot, BrassDim, 8.f, CutTL | CutBR);
			G.Fit(FSlateRect(Left + 5.f, Top + 10.f, Left + 113.f, Top + 56.f), Step == 2 ? TEXT("2nd floor") : TEXT("4th floor"), 18.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
			G.Fit(FSlateRect(Left + 137.f, Top, Right, Top + 30.f), Name, 21.f, GloamWaystations::IsRisk(Tool->Kind) ? Amber : Teal, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(Left + 137.f, Top + 33.f, Right, Top + 66.f), Tool->Verb.ToString(), 19.f, Ink);
		}
		G.Rule(Left, 852.f, Right - Left);
		G.ParaIn(FSlateRect(Left, 873.f, Right, 960.f), TEXT("A wall recess may hold a tool from another ship. Orange embers warn that using it will draw enemies."), 19.f, InkDim);
	}

	// The same colour as ink: darker, and never paler than the paper it stands on.
	FLinearColor Inked(const FLinearColor& Colour) { return FLinearColor(Colour.R * 0.36f, Colour.G * 0.26f, Colour.B * 0.32f); }

	void Mark(FGloamGui& G, const FVector2f& At, float Size, const FLinearColor& Colour)
	{
		G.Line(At + FVector2f(-Size, -Size * 0.8f), At + FVector2f(Size, Size), Colour, 4.f);
		G.Line(At + FVector2f(-Size * 0.9f, Size), At + FVector2f(Size * 0.95f, -Size), Colour, 4.f);
	}
}

// ---------------------------------------------------------------- Reading the hero

void UGloamChartPage::Opened()
{
	bAtlas = false;
	bWay = false;
	bPrizeLater = false;
	Build();
	BuildSheet();
	Cue(EGloamCue::PageRustle);
}

void UGloamChartPage::Build()
{
	using namespace GloamChartPageLocal;
	Roads.Reset();
	Above.Reset();
	Walked.Reset();
	Prizes.Reset();
	NextRoads.Reset();
	CrossingWords.Reset();
	BossSign.Reset();
	Selected = 0;
	Taken = EGloamRoad::None;
	const UGloamHero* Who = Hero();
	if (!Who) { Face = EFace::Look; return; }
	const FGloamHeroSave& Life = Who->Data();
	const AGloamGameMode* Delve = Mode();
	const int32 HowMany = GloamRoads::RoadsOffered(Game());

	const int32 ToChoose = GloamChart::IsOpen(Life) ? GloamChart::StretchToChoose(Life) : 0;
	const bool bCrossing = GloamRoads::WhyOpen() == GloamRoads::EWhy::Hatch && Delve && !Delve->IsAtMooring() && GloamChart::MayCross(Life, Life.CurrentFloor);
	Face = GloamChart::PrizeWaits(Life) && !bPrizeLater ? EFace::Prize : ToChoose > 0 ? EFace::Choose : bCrossing ? EFace::Cross : EFace::Look;
	Stretch = ToChoose > 0 ? ToChoose : Life.Chart.Stretch > 0 ? Life.Chart.Stretch : GloamChart::StretchOf(Life.CurrentFloor);
	Taken = Life.Chart.Stretch == Stretch ? Life.Chart.Road : EGloamRoad::None;
	bCrossed = Taken != EGloamRoad::None && Life.Chart.bCrossed;
	HereStep = Taken != EGloamRoad::None && GloamChart::StretchOf(Life.CurrentFloor) == Stretch ? GloamChart::StepOf(Life.CurrentFloor) : 0;
	bMayRedraw = Face == EFace::Choose && GloamChart::MayRedraw(Life);

	if (Face == EFace::Prize)
	{
		PrizeFrom = FString::Printf(TEXT("The end of a road, floor %d"), GloamChart::LastFloorOf(GloamChart::PrizeStretch(Life)));
		for (int32 Index = 0; Index < GloamChart::PrizeChoices; ++Index)
		{
			FGloamItem& Made = Prizes.Add_GetRef(GloamChart::Prize(Life, Index));
			Made.bSeen = true;
			PrizeSlots[Index] = Made.IsValid() && Who->CanWear(Made) ? GloamHeroScreens::SlotFor(*Who, Made) : EGloamSlot::None;
		}
	}

	// The roads. One that a hero settled for without its lying there (Still Water is always possible) is drawn too.
	TArray<EGloamRoad> Lying;
	if (Life.Chart.Stretch == Stretch) { Lying = Life.Chart.Offers; }
	if (Taken != EGloamRoad::None) { Lying.AddUnique(Taken); }
	const int32 Last = GloamChart::LastFloorOf(Stretch);
	for (const EGloamRoad Road : Lying)
	{
		FRoadView& View = Roads.AddDefaulted_GetRef();
		View.Road = Road;
		View.Name = GloamChart::Name(Road).ToString();
		View.Blurb = GloamChart::Blurb(Road).ToString();
		const TArray<FText> Words = GloamChart::Lines(Life, Road);
		for (int32 Index = 0; Index < FMath::Min(Words.Num(), static_cast<int32>(UE_ARRAY_COUNT(View.Lines))); ++Index) { View.Lines[Index] = Words[Index].ToString(); }
		View.AtTheEnd = GloamChart::AtTheEnd(Road).ToString();
		View.Biome = GloamChart::BiomeOf(Life, Last, Road);
		View.Region = RegionWord(View.Biome);
		View.LocalPart = GloamParts::Name(GloamParts::OfRegion(View.Biome)).ToString();
		View.bSealed = GloamAtlas::Cleared(Life.Below.Seals(), View.Biome);
		const EGloamFoeKind Waits = GloamOmens::BossOf(Life, Last, Road);
		View.Keeper = Waits;
		View.Boss = BossWord(Waits);
		View.BossSign = SignOf(Waits);
		View.Icon = GloamChart::Icon(Road);
		View.Letter = GloamChart::Letter(Road);
		View.Colour = GloamChart::Colour(Road);
		View.OnPaper = Inked(View.Colour);
		if (Road == Taken) { Selected = Roads.Num() - 1; }
	}
	BuildLines();

	for (int32 At = FMath::Max(1, Stretch - WayShown); At < Stretch; ++At) { Above.Add(WayOf(Life, At)); }
	HereName = Stretch > 1 ? FString::Printf(TEXT("The landing of floor %d"), Last - GloamChart::Floors) : FString(TEXT("The Mooring"));
	const EGloamFoeKind Boss = GloamOmens::BossOf(Life, Last);              // for a sheet without a road; else each road has its own
	BossName = BossWord(Boss);
	BossFloor = FString::Printf(TEXT("Floor %d"), Last);
	BossSign = SignOf(Boss);

	if (GloamErrands::SeesNextRoads(Life))
	{
		for (const EGloamRoad Road : GloamChart::OffersFor(Life, Stretch + 1, HowMany)) { NextRoads += (NextRoads.IsEmpty() ? TEXT("") : TEXT(", ")) + GloamChart::Name(Road).ToString(); }
	}
	const float Keeping = GloamErrands::CrossingKeeps(Life);
	const TCHAR* const Cost = Keeping > 0.f ? TEXT("Half of what waits at the end is kept") : TEXT("What waits at the end is lost by it");
	if (Face == EFace::Cross) { CrossingWords = FString::Printf(TEXT("Here the roads cross once. Whoever changes over walks the rest of the stretch on the other road. %s."), Cost); }
	else if (bCrossed) { CrossingWords = Keeping > 0.f ? TEXT("You have changed over on this stretch. Half of what waits is still yours.") : TEXT("You have changed over on this stretch. Nothing waits at its end."); }
	else if (Face == EFace::Choose) { CrossingWords = FString::Printf(TEXT("At the hatch of the third floor you may change over once. %s."), Cost); }
}

void UGloamChartPage::BuildLines()
{
	using namespace GloamChartPageLocal;
	const UGloamHero* Who = Hero();
	FRandomStream Rng(Who ? Who->Data().Chart.Seed : 1);
	const float Wide = Sheet.Right - Sheet.Left - 48.f;
	const int32 Count = FMath::Max(1, Roads.Num());
	const float Pitch = Wide / static_cast<float>(FMath::Max(3, Count));
	const float First = SheetMiddle() - Pitch * 0.5f * static_cast<float>(Count - 1);
	for (int32 Index = 0; Index < Roads.Num(); ++Index)
	{
		FRoadView& View = Roads[Index];
		const float X = First + Pitch * static_cast<float>(Index);
		View.Seat = FSlateRect(X - Pitch * 0.5f + 8.f, SeatTop, X + Pitch * 0.5f - 8.f, SeatBottom);
		// Down to the seat, through it, and on to the boss. Two bends, so that the lines leave and arrive side by side.
		const FVector2f From2(SheetMiddle(), HereY);
		const FVector2f Middle(X, (SeatTop + SeatBottom) * 0.5f);
		const FVector2f To(SheetMiddle(), BossY - 44.f);
		constexpr int32 Half = LinePoints / 2;
		for (int32 At = 0; At < LinePoints; ++At)
		{
			const bool bUpper = At <= Half;
			const float T = static_cast<float>(bUpper ? At : At - Half) / static_cast<float>(Half);
			FVector2f Point = bUpper ? Bend(From2, FVector2f(FMath::Lerp(From2.X, X, 0.35f), HereY + 62.f), FVector2f(X, HereY + 74.f), Middle, T)
				: Bend(Middle, FVector2f(X, BossY - 104.f), FVector2f(FMath::Lerp(X, To.X, 0.6f), BossY - 96.f), To, T);
			if (At > 0 && At < LinePoints - 1)
			{
				Point.X += static_cast<float>(Rng.FRandRange(-3.0, 3.0));                 // a hand drew it, on a ship
				Point.Y += static_cast<float>(Rng.FRandRange(-2.0, 2.0));
			}
			View.Line[At] = Point;
		}
	}
}

void UGloamChartPage::BuildSheet()
{
	using namespace GloamChartPageLocal;
	Tears.Reset();
	Stains.Reset();
	const UGloamHero* Who = Hero();
	FRandomStream Rng(Who ? Who->Data().HeroSeed : 1);
	// Bites out of the right and the lower edge, in the colour of what lies behind.
	for (float Y = Sheet.Top; Y < Sheet.Bottom;)
	{
		const float Long = static_cast<float>(Rng.FRandRange(18.0, 60.0));
		const float Deep = static_cast<float>(Rng.FRandRange(3.0, 13.0));
		const float End = FMath::Min(Y + Long, Sheet.Bottom + 1.f);
		Tears.Append({ FVector2f(Sheet.Right + 2.f, Y), FVector2f(Sheet.Right + 2.f, End), FVector2f(Sheet.Right - Deep, (Y + End) * 0.5f) });
		Y = End;
	}
	for (float X = Sheet.Left; X < Sheet.Right;)
	{
		const float Long = static_cast<float>(Rng.FRandRange(22.0, 80.0));
		const float Deep = static_cast<float>(Rng.FRandRange(3.0, 15.0));
		const float End = FMath::Min(X + Long, Sheet.Right + 1.f);
		Tears.Append({ FVector2f(X, Sheet.Bottom + 2.f), FVector2f((X + End) * 0.5f, Sheet.Bottom - Deep), FVector2f(End, Sheet.Bottom + 2.f) });
		X = End;
	}
	for (int32 Index = 0; Index < 16; ++Index)
	{
		FStain& One = Stains.AddDefaulted_GetRef();
		One.Radius = static_cast<float>(Rng.FRandRange(14.0, 74.0));
		One.At = FVector2f(static_cast<float>(Rng.FRandRange(Sheet.Left + 80.0, Sheet.Right - 80.0)), static_cast<float>(Rng.FRandRange(Sheet.Top + 80.0, Sheet.Bottom - 80.0)));
		One.Depth = static_cast<float>(Rng.FRandRange(0.03, 0.10));
	}
}

UGloamChartPage::FWayView UGloamChartPage::WayOf(const FGloamHeroSave& Life, int32 Which) const
{
	using namespace GloamChartPageLocal;
	const int32 Last = GloamChart::LastFloorOf(Which);
	FWayView Out;
	Out.Stretch = Which;
	Out.Road = GloamChart::RoadAt(Life, Last);
	Out.Name = Out.Road == EGloamRoad::None ? FString(TEXT("Before the chart")) : GloamChart::Name(Out.Road).ToString();
	Out.Floors = FloorsOf(Which);
	Out.Region = RegionWord(GloamChart::BiomeOf(Life, Last, Out.Road));
	Out.Boss = BossWord(GloamOmens::BossOf(Life, Last));
	Out.Icon = GloamChart::Icon(Out.Road);
	Out.Letter = GloamChart::Letter(Out.Road);
	Out.Colour = GloamChart::Colour(Out.Road);
	return Out;
}

void UGloamChartPage::OpenWay()
{
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	const FGloamHeroSave& Life = Who->Data();
	if (Walked.Num() == 0)
	{
		// Up to the stretch before the one on the table, and that one too once its road is taken. More than forty are not remembered.
		const int32 End = Taken != EGloamRoad::None ? Stretch : Stretch - 1;
		for (int32 At = FMath::Max(1, End - GloamChart::MostWalked + 1); At <= End; ++At)
		{
			FWayView& View = Walked.Add_GetRef(WayOf(Life, At));
			if (View.Road == EGloamRoad::None) { continue; }
			const TArray<EGloamRoad> Lay = At == Life.Chart.Stretch ? Life.Chart.Offers : GloamChart::OffersFor(Life, At, 3);
			for (const EGloamRoad One : Lay)
			{
				if (One != View.Road) { View.Aside += (View.Aside.IsEmpty() ? TEXT("") : TEXT(", ")) + GloamChart::Name(One).ToString(); }
			}
		}
	}
	bWay = true;
	WayChosen = FMath::Max(0, Walked.Num() - 1);
	WayList.Now = 100000.f;                                 // the end of the way; the list pulls it back to what there is
	Cue(EGloamCue::PageRustle);
	Turn();
}

void UGloamChartPage::Turn() { if (Host) { Host->Turned(FirstFocus()); } }

void UGloamChartPage::OpenAtlas()
{
	using namespace GloamChartPageLocal;
	if (!Hero()) { return; }
	const FGloamHeroSave& Life = Hero()->Data();
	const int32 Last = FMath::Clamp(Life.DeepestFloor / GloamChart::Floors, 0, GloamChart::TopStretch);
	const TArray<EGloamBiome> History = Last > 0 ? GloamChart::BossRegions(Life, Last) : TArray<EGloamBiome>();
	Atlas.Reset(GloamAtlasGrid::Regions);
	for (int32 Index = 0; Index < GloamAtlasGrid::Regions; ++Index)
	{
		FRegionView& View = Atlas.AddDefaulted_GetRef();
		View.Biome = static_cast<EGloamBiome>(Index);
		View.Name = RegionWord(View.Biome);
		const GloamFieldBook::FEntry* Entry = GloamFieldBook::Find(GloamFieldBook::IdOf(View.Biome));
		if (Entry) { View.Sign = GloamFieldBook::ReadSign(Entry->Sign); }
		const int32 At = History.FindLast(View.Biome);
		if (At >= 0) { View.LastSeen = GloamChart::LastFloorOf(At + 1); }
		for (int32 Road = 0; Road < Roads.Num(); ++Road)
		{
			if (Roads[Road].Biome != View.Biome || (Face == EFace::Look && Roads[Road].Road != Taken)) { continue; }
			View.Road = Road;
			if (Road == Selected) { break; }
		}
	}
	const EGloamBiome Here = Roads.IsValidIndex(Selected) ? Roads[Selected].Biome : GloamChart::BiomeAt(Life, Life.CurrentFloor);
	AtlasIndex = Atlas.IsValidIndex(GloamIndex(Here)) ? GloamIndex(Here) : 0;
	bAtlas = true;
	bFieldNotes = false;
	TraceAtlas(TEXT("open"), AtlasIndex, Atlas[AtlasIndex].Road);
	Cue(EGloamCue::PageRustle);
	Turn();
}

void UGloamChartPage::CloseAtlas()
{
	GloamChartPageLocal::TraceAtlas(TEXT("return"), AtlasIndex, Selected);
	bAtlas = false;
	Cue(EGloamCue::PageRustle);
	Turn();
}

void UGloamChartPage::DrawAtlas(FGloamGui& G, const FGloamHeroSave& Life) const
{
	using namespace GloamChartPageLocal;
	if (!Atlas.IsValidIndex(AtlasIndex)) { return; }
	const FGloamBiomeMask Seals = Life.Below.Seals();
	const int32 Done = GloamAtlas::ClearedCount(Seals);
	const int32 All = Atlas.Num();
	const int32 PageNo = GloamAtlasGrid::Page(AtlasIndex);
	const int32 First = PageNo * GloamAtlasGrid::PerPage;
	G.Heading(48.f, 40.f, FString::Printf(TEXT("Orla's Atlas     %d / %d"), PageNo + 1, GloamAtlasGrid::Pages));
	const FString Progress = Done == All ? FString(TEXT("All regions sealed")) :
		FString::Printf(TEXT("%d / %d seals     Supplies at %d"), Done, All, (Done / GloamAtlas::SealsPerChest + 1) * GloamAtlas::SealsPerChest);
	BrowseHint(G, 552.f, 838.f, TEXT("Browse regions"));
	G.Disc(FVector2f(874.f, 63.f), 6.f, Teal);
	G.Fit(FSlateRect(892.f, 38.f, 1078.f, 88.f), TEXT("Road on offer"), 18.f, Ink);
	AtlasSeal(G, FVector2f(1110.f, 63.f));
	G.Fit(FSlateRect(1134.f, 38.f, 1320.f, 88.f), TEXT("Seal collected"), 18.f, Ink);
	G.Fit(FSlateRect(1352.f, 38.f, Card.Right, 88.f), Progress, 23.f, Amber, EGloamAlign::Right, EGloamFace::Bold);
	DrawSheet(G);

	const float Width = (Sheet.Right - Sheet.Left - 56.f) / GloamAtlasGrid::Across;
	const float Height = (Sheet.Bottom - Sheet.Top - 56.f) / GloamAtlasGrid::RowsPerPage;
	for (int32 Index = First; Index < First + GloamAtlasGrid::PerPage; ++Index)
	{
		const FRegionView& Region = Atlas[Index];
		const float X = Sheet.Left + 28.f + (Index % GloamAtlasGrid::Across) * Width;
		const float Y = Sheet.Top + 28.f + ((Index - First) / GloamAtlasGrid::Across) * Height;
		const FSlateRect R(X + 4.f, Y + 4.f, X + Width - 4.f, Y + Height - 4.f);
		const bool bHere = AtlasIndex == Index;
		const bool bOnChart = Roads.IsValidIndex(Region.Road);
		const bool bDone = GloamAtlas::Cleared(Seals, Region.Biome);
		G.Hot(AtlasBase + Index, R);
		G.Plate(R, bHere ? Soot : WithAlpha(Paper, 0.58f), bHere ? Amber : WithAlpha(SootDim, 0.62f), 10.f, CutTL | CutBR, 1.5f);
		const FLinearColor Tone = bHere ? Amber : Soot;
		if (bOnChart) { G.Disc(FVector2f(R.Left + 18.f, R.Top + 18.f), 5.f, bHere ? Teal : FLinearColor(0.01f, 0.115f, 0.095f)); }
		if (bDone) { AtlasSeal(G, FVector2f(R.Right - 20.f, R.Top + 20.f)); }
		DrawSign(G, Region.Sign, FVector2f(X + Width * 0.5f, Y + 48.f), 28.f, Tone, 2.5f);
		G.Fit(FSlateRect(R.Left + 6.f, R.Top + 78.f, R.Right - 6.f, R.Bottom - 8.f), Region.Name, 18.f, Tone, EGloamAlign::Centre, EGloamFace::Bold);
		if (bHere) { G.FocusFrame(R); }
	}

	const FRegionView& View = Atlas[AtlasIndex];
	const EGloamPart Part = GloamParts::OfRegion(View.Biome);
	const bool bSealed = GloamAtlas::Cleared(Seals, View.Biome);
	const bool bOnRoad = Roads.IsValidIndex(View.Road);
	const float Left = Card.Left + 36.f;
	const float Right = Card.Right - 36.f;
	G.Plate(Card, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
	G.Fit(FSlateRect(Left, 128.f, Right, 176.f), View.Name, 34.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(Left, 180.f, Right, 210.f), bSealed ? TEXT("Seal collected") : TEXT("Defeat a boss here to earn the seal"),
		20.f, bSealed ? Teal : Amber);
	const FString Route = bOnRoad ? Roads[View.Road].Name + TEXT("   /   ") + Roads[View.Road].Boss + TEXT("   /   ") + BossFloor
		: View.LastSeen > 0 ? FString::Printf(TEXT("Last reached on floor %d"), View.LastSeen) : FString(TEXT("No landing recorded"));
	G.Fit(FSlateRect(Left, 215.f, Right, 250.f), Route, 20.f, bOnRoad ? Teal : InkDim);
	G.Rule(Left, 266.f, Right - Left);
	const FSlateRect Icon(Left, 285.f, Left + 82.f, 367.f);
	if (G.HasPicture(GloamParts::Icon(Part))) { G.Picture(GloamParts::Icon(Part), FString(), Icon, GloamParts::Colour(Part)); }
	else { DrawSign(G, View.Sign, FVector2f(Left + 41.f, 326.f), 31.f, GloamParts::Colour(Part), 3.f); }
	G.Fit(FSlateRect(Left + 104.f, 284.f, Right, 323.f), GloamParts::Name(Part).ToString(), 25.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(Left + 104.f, 326.f, Right, 361.f), FString::Printf(TEXT("Crafting material    %d held"), GloamParts::Have(Life, Part)), 19.f, InkDim);
	G.Rule(Left, 391.f, Right - Left);
	if (bFieldNotes)
	{
		FieldNotes(G, Life, View.Biome, bOnRoad ? Roads[View.Road].Keeper : EGloamFoeKind::Count);
	}
	else
	{
		G.Fit(FSlateRect(Left, 404.f, Right, 443.f), TEXT("Possible conditions"), 22.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		float Y = 462.f;
		for (const GloamConditions::FRow* State : GloamConditions::In(View.Biome))
		{
			G.Fit(FSlateRect(Left, Y, Right, Y + 32.f), State->Name.ToString(), 20.f, Teal, EGloamAlign::Left, EGloamFace::Bold);
			G.ParaIn(FSlateRect(Left, Y + 36.f, Right, Y + 115.f), State->Line.ToString(), 19.f, Ink);
			Y += 125.f;
		}
		G.Rule(Left, 852.f, Right - Left);
		G.ParaIn(FSlateRect(Left, 873.f, Right, 960.f), GloamAtlas::IsDeep(View.Biome)
			? TEXT("Third-floor vigils reward 9 seconds in the light with gear and materials. Stay in gold for 5 seconds for a bonus part.")
			: TEXT("Every six seals bring supplies from all sealed regions. The last delivery brings three of each material."), 19.f, InkDim);
	}

	TArray<FGloamPrompt> Keys;
	if (bOnRoad) { Keys.Add({ EGloamKey::Accept, TEXT("Show road") }); }
	if (GloamAtlasGrid::NextMissing(AtlasIndex, Seals) != AtlasIndex) { Keys.Add({ EGloamKey::Next, TEXT("Next missing seal") }); }
	Keys.Add({ EGloamKey::Act, bFieldNotes ? TEXT("Conditions") : TEXT("Field notes") });
	Keys.Add({ EGloamKey::Mark, TEXT("Turn page") });
	Keys.Add({ EGloamKey::Prev, TEXT("The chart") });
	Keys.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(Keys);
}

// ---------------------------------------------------------------- Keys

int32 UGloamChartPage::FirstFocus() const
{
	if (bAtlas) { return AtlasBase + AtlasIndex; }
	switch (FaceNow())
	{
	case EFace::Prize: return PrizeBase;
	case EFace::Way:   return Walked.Num() > 0 ? WayBase + WayChosen : static_cast<int32>(EmptyId);
	default:           return Roads.Num() > 0 ? RoadBase + FMath::Clamp(Selected, 0, Roads.Num() - 1) : static_cast<int32>(EmptyId);
	}
}

void UGloamChartPage::Focused(int32 Id, bool bByPad)
{
	if (bAtlas)
	{
		if (Atlas.IsValidIndex(Id - AtlasBase))
		{
			AtlasIndex = Id - AtlasBase;
			GloamChartPageLocal::TraceAtlas(TEXT("focus"), AtlasIndex, Atlas[AtlasIndex].Road);
		}
		return;
	}
	if (bWay)
	{
		if (Id < WayBase || !Walked.IsValidIndex(Id - WayBase)) { return; }
		WayChosen = Id - WayBase;
		if (bByPad) { WayList.Show(WayChosen * GloamChartPageLocal::WayRow, (WayChosen + 1) * GloamChartPageLocal::WayRow, GloamChartPageLocal::Sheet.Bottom - GloamChartPageLocal::Sheet.Top - 60.f); }
		return;
	}
	if (Roads.IsValidIndex(Id - RoadBase)) { Selected = Id - RoadBase; }
}

void UGloamChartPage::Accept(int32 Id, bool bByPad)
{
	if (bAtlas)
	{
		// Focusing a road never commits the choice. That still takes a deliberate hold on the chart.
		if (Atlas.IsValidIndex(Id - AtlasBase) && Roads.IsValidIndex(Atlas[Id - AtlasBase].Road))
		{
			Selected = Atlas[Id - AtlasBase].Road;
			GloamChartPageLocal::TraceAtlas(TEXT("choose"), Id - AtlasBase, Selected);
			CloseAtlas();
		}
		return;
	}
	switch (FaceNow())
	{
	case EFace::Prize: if (Prizes.IsValidIndex(Id - PrizeBase)) { TakePrize(Id - PrizeBase); } break;
	case EFace::Way:   break;
	case EFace::Look:  GoOn(); break;
	default:           if (Roads.IsValidIndex(Id - RoadBase)) { TakeRoad(Id - RoadBase); } break;
	}
}

bool UGloamChartPage::Steer(int32 Id, EGloamKey Direction)
{
	if (bAtlas)
	{
		const int32 X = Direction == EGloamKey::Right ? 1 : Direction == EGloamKey::Left ? -1 : 0;
		const int32 Y = Direction == EGloamKey::Down ? 1 : Direction == EGloamKey::Up ? -1 : 0;
		SetFocus(AtlasBase + GloamAtlasGrid::Step(AtlasIndex, X, Y));
		return true;
	}
	if (bWay)
	{
		if (Direction == EGloamKey::Up && WayChosen > 0) { SetFocus(WayBase + WayChosen - 1); }
		else if (Direction == EGloamKey::Down && WayChosen + 1 < Walked.Num()) { SetFocus(WayBase + WayChosen + 1); }
		return true;
	}
	const bool bPrizes = Face == EFace::Prize;
	const int32 Count = bPrizes ? Prizes.Num() : Roads.Num();
	const int32 Base = bPrizes ? static_cast<int32>(PrizeBase) : static_cast<int32>(RoadBase);
	const int32 Way = Direction == EGloamKey::Left ? -1 : Direction == EGloamKey::Right ? 1 : 0;
	if (Way != 0 && Count > 1 && Id >= Base && Id < Base + Count) { SetFocus(Base + (Id - Base + Way + Count) % Count); }
	return true;
}

void UGloamChartPage::Press(EGloamKey Key)
{
	if (bAtlas)
	{
		if (Key == EGloamKey::Prev) { CloseAtlas(); }
		else if (Key == EGloamKey::Act)
		{
			bFieldNotes = !bFieldNotes;
			GloamChartPageLocal::TraceAtlas(bFieldNotes ? TEXT("notes") : TEXT("conditions"), AtlasIndex, Atlas[AtlasIndex].Road);
			Cue(EGloamCue::PageRustle);
		}
		else if (Key == EGloamKey::Mark) { SetFocus(AtlasBase + GloamAtlasGrid::TurnPage(AtlasIndex)); Cue(EGloamCue::PageRustle); }
		else if (Key == EGloamKey::Next && Hero()) { SetFocus(AtlasBase + GloamAtlasGrid::NextMissing(AtlasIndex, Hero()->Data().Below.Seals())); }
		return;
	}
	if (Key == EGloamKey::Prev && !bWay && Face != EFace::Prize) { OpenAtlas(); return; }
	if (Key == EGloamKey::Mark)
	{
		if (bWay) { bWay = false; Cue(EGloamCue::PageRustle); Turn(); }
		else if (Face != EFace::Prize) { OpenWay(); }
		return;
	}
	if (bWay) { return; }
	if (Key == EGloamKey::Act) { WithoutChoosing(); }
	else if (Key == EGloamKey::Next && Face == EFace::Choose) { AskAgain(); }
}

void UGloamChartPage::Back()
{
	if (bAtlas) { CloseAtlas(); return; }
	if (bWay) { bWay = false; Turn(); return; }
	FGloamPage::Back();
}

void UGloamChartPage::Scroll(float Amount) { if (bWay) { WayList.By(Amount); } }

// ---------------------------------------------------------------- Deeds

void UGloamChartPage::TakeRoad(int32 Index)
{
	UGloamHero* Who = Hero();
	if (!Who || !Roads.IsValidIndex(Index)) { return; }
	const EGloamRoad Road = Roads[Index].Road;
	if (Face == EFace::Cross)
	{
		if (Road != Taken && !Who->Change([Road](FGloamHeroSave& Data) { return GloamChart::Cross(Data, Road); })) { Deny(TEXT("There is no way over to that one.")); return; }
		Cue(EGloamCue::UiEquip);
		GoOn();
		return;
	}
	if (!Who->Change([Road](FGloamHeroSave& Data) { return GloamChart::Take(Data, Road); })) { Deny(TEXT("That road does not lie open.")); return; }
	Cue(EGloamCue::UiEquip);
	if (UGloamGameInstance* Instance = Game()) { Instance->SaveHero(false); }
	if (GloamRoads::WhyOpen() != GloamRoads::EWhy::Look) { GoOn(); return; }
	Say(GloamChart::Name(Road).ToString() + TEXT(" it is"), GloamChart::Colour(Road));
	Build();
	Turn();
}

void UGloamChartPage::TakePrize(int32 Index)
{
	UGloamHero* Who = Hero();
	if (!Who || !Prizes[Index].IsValid()) { Deny(); return; }
	if (Who->FreeCells() <= 0) { Deny(TEXT("The satchel is full. It will wait here for you.")); return; }
	FGloamItem Mine = Prizes[Index];
	Mine.bSeen = false;                                     // new in the satchel
	if (!Who->AddItem(Mine)) { Deny(TEXT("The satchel is full. It will wait here for you.")); return; }
	Who->Change([](FGloamHeroSave& Data) { return GloamChart::PrizeTaken(Data); });
	if (UGloamGameInstance* Instance = Game()) { Instance->SaveHero(false); }
	Cue(EGloamCue::PickupStoried);
	Say(GloamHeroParts::NameOf(Mine) + TEXT(" is in your satchel"), GloamRarityColour(Mine.Rarity));
	Build();
	Turn();
}

void UGloamChartPage::GoOn()
{
	UGloamUi* Screens = Ui();
	AGloamGameMode* Delve = Mode();
	if (!Screens || !Delve) { return; }
	switch (GloamRoads::WhyOpen())
	{
	case GloamRoads::EWhy::Hatch:
		Screens->CloseScreen();
		Delve->Descend();
		break;
	case GloamRoads::EWhy::Bell:
		Screens->OpenScreen(EGloamScreen::Bell);
		break;
	default:
		Screens->CloseScreen();
		break;
	}
}

void UGloamChartPage::WithoutChoosing()
{
	if (Face == EFace::Prize)
	{
		bPrizeLater = true;
		Cue(EGloamCue::UiBack);
		Build();
		Turn();
		return;
	}
	// Nothing is settled here: the road becomes Still Water when the next floor is made.
	if (Face != EFace::Choose || GloamRoads::WhyOpen() == GloamRoads::EWhy::Look) { return; }
	Cue(EGloamCue::UiAccept);
	GoOn();
}

void UGloamChartPage::AskAgain()
{
	UGloamHero* Who = Hero();
	if (!bMayRedraw || !Who) { return; }
	const int32 HowMany = GloamRoads::RoadsOffered(Game());
	if (!Who->Change([HowMany](FGloamHeroSave& Data) { return GloamChart::Redraw(Data, HowMany) && (GloamRoadPick::Prepare(Data), true); })) { Deny(TEXT("Orla has put the pen away for this stretch.")); return; }
	if (UGloamGameInstance* Instance = Game()) { Instance->SaveHero(false); }
	Cue(EGloamCue::PageRustle);
	Say(TEXT("Orla draws the sheet once more"), GloamStyle::Amber);
	Build();
	Turn();
}

// ---------------------------------------------------------------- Drawing

void UGloamChartPage::Draw(FGloamGui& G)
{
	using namespace GloamChartPageLocal;
	Dark(G);
	const AGloamGameMode* Delve = Mode();
	const UGloamHero* Who = Hero();
	if (!Who)
	{
		G.Heading(48.f, 40.f, TEXT("The Chart"));
		G.Prompts({ { EGloamKey::Back, TEXT("Back") } });
		return;
	}
	if (bAtlas) { DrawAtlas(G, Who->Data()); return; }
	if (Delve && Delve->IsAtMooring()) { KeeperHeading(G, EGloamFolk::Orla, TEXT("The Chart"), true); }
	else { G.Heading(48.f, 40.f, FaceNow() == EFace::Cross ? TEXT("Where the Roads Cross") : TEXT("The Chart")); }

	switch (FaceNow())
	{
	case EFace::Prize: DrawPrizes(G); break;
	case EFace::Way:
		if (Walked.Num() > 1) { BrowseHint(G, 816.f, 1336.f, TEXT("Up or down to review past roads")); }
		DrawWay(G);
		break;
	default:
		if (Roads.Num() > 1) { BrowseHint(G, 816.f, 1336.f, TEXT("Left or right to compare roads")); }
		DrawSheet(G);
		DrawAbove(G);
		// The chosen one last, so that it lies on top where all of them meet.
		for (int32 Index = 0; Index < Roads.Num(); ++Index) { if (Index != Selected) { DrawRoad(G, Index); } }
		if (Roads.IsValidIndex(Selected)) { DrawRoad(G, Selected); }
		DrawBoss(G);
		DrawCard(G);
		if (Roads.Num() == 0) { G.Hot(EmptyId, Card); }
		break;
	}
	DrawPrompts(G);
}

void UGloamChartPage::DrawSheet(FGloamGui& G) const
{
	using namespace GloamChartPageLocal;
	G.Rect(FSlateRect(Sheet.Left + 10.f, Sheet.Top + 12.f, Sheet.Right + 10.f, Sheet.Bottom + 12.f), FLinearColor(0.f, 0.f, 0.f, 0.45f));
	G.Fade(Sheet, Paper, PaperLow);
	for (const FStain& One : Stains) { G.Disc(One.At, One.Radius, FLinearColor(0.07f, 0.04f, 0.015f, One.Depth)); }
	// Where it was folded.
	for (int32 Fold = 1; Fold < 3; ++Fold)
	{
		const float Y = FMath::Lerp(Sheet.Top, Sheet.Bottom, static_cast<float>(Fold) / 3.f);
		G.Rect(FSlateRect(Sheet.Left, Y, Sheet.Right, Y + 2.f), WithAlpha(Soot, 0.16f));
		G.Rect(FSlateRect(Sheet.Left, Y + 2.f, Sheet.Right, Y + 4.f), FLinearColor(0.55f, 0.45f, 0.30f, 0.20f));
	}
	for (int32 Index = 0; Index + 2 < Tears.Num(); Index += 3) { G.Poly(TConstArrayView<FVector2f>(&Tears[Index], 3), Night); }
	const FSlateRect Border = Grow(Sheet, -20.f);
	G.Path({ FVector2f(Border.Left, Border.Top), FVector2f(Border.Right, Border.Top), FVector2f(Border.Right, Border.Bottom), FVector2f(Border.Left, Border.Bottom) }, WithAlpha(Soot, 0.35f), 1.5f, true);
	if (bAtlas) { return; }
	// A rose, so that nobody holds it upside down. There is only one direction on it.
	const FVector2f Rose(Sheet.Left + 78.f, Sheet.Bottom - 88.f);
	G.Arc(Rose, 30.f, 0.f, 360.f, WithAlpha(Soot, 0.55f), 2.f);
	G.Line(Rose + FVector2f(0.f, -40.f), Rose + FVector2f(0.f, 44.f), WithAlpha(Soot, 0.7f), 2.5f);
	G.Line(Rose + FVector2f(-9.f, 30.f), Rose + FVector2f(0.f, 44.f), WithAlpha(Soot, 0.7f), 2.5f);
	G.Line(Rose + FVector2f(9.f, 30.f), Rose + FVector2f(0.f, 44.f), WithAlpha(Soot, 0.7f), 2.5f);
	G.Text(Rose.X, Rose.Y - 66.f, TEXT("down"), 16.f, SootDim, EGloamAlign::Centre, EGloamFace::Bold);
}

void UGloamChartPage::DrawAbove(FGloamGui& G) const
{
	using namespace GloamChartPageLocal;
	const float X = SheetMiddle();
	const float Top = Sheet.Top + 24.f;
	const float RowHigh = (HereY - Top) / static_cast<float>(WayShown + 1);
	const float First = HereY - RowHigh * static_cast<float>(Above.Num());
	auto Spot = [&](int32 Index) { return FVector2f(X + (Index == Above.Num() ? 0.f : (Index % 2 == 0 ? -26.f : 26.f)), First + RowHigh * static_cast<float>(Index)); };
	if (Above.Num() > 0 && Above[0].Stretch > 1) { G.Line(FVector2f(X, Top - 4.f), Spot(0), WithAlpha(Soot, 0.45f), 4.f); }
	for (int32 Index = 0; Index < Above.Num(); ++Index)
	{
		const FWayView& One = Above[Index];
		const FVector2f A = Spot(Index);
		const FVector2f B = Spot(Index + 1);
		const float Side = Index % 2 == 0 ? -1.f : 1.f;
		// What was left aside: torn ends that lead nowhere any more.
		if (One.Road != EGloamRoad::None)
		{
			for (int32 Torn = 0; Torn < 2; ++Torn)
			{
				const FVector2f Off = A + FVector2f(Side * (24.f + Torn * 12.f), 8.f + Torn * 9.f);
				G.Line(A, Off, WithAlpha(Soot, 0.30f), 2.f);
				G.Line(Off + FVector2f(Side * 6.f, 2.f), Off + FVector2f(Side * 13.f, 4.f), WithAlpha(Soot, 0.22f), 2.f);
			}
		}
		G.Line(A, B, One.Road == EGloamRoad::None ? SootDim : Inked(One.Colour), 5.f);
		G.Disc(A, 6.f, Soot);
		// The words stand on the side the line leans away from.
		const float Y = (A.Y + B.Y) * 0.5f;
		const FString Words = One.Name + TEXT(", ") + One.Boss;
		if (Side < 0.f) { G.Fit(FSlateRect(X + 60.f, Y - 14.f, Sheet.Right - 40.f, Y + 14.f), Words, 18.f, Soot); }
		else { G.Fit(FSlateRect(Sheet.Left + 40.f, Y - 14.f, X - 60.f, Y + 14.f), Words, 18.f, Soot, EGloamAlign::Right); }
		Mark(G, B + FVector2f(0.f, -7.f), 5.f, FLinearColor(0.24f, 0.030f, 0.020f));
	}

	const FVector2f Here(X, HereY);
	const bool bStands = HereStep == 0;
	if (bStands) { G.Disc(Here, 21.f + 4.f * G.Pulse(), WithAlpha(Amber, 0.45f)); }
	G.Disc(Here, 14.f, Soot);
	G.Disc(Here, 8.f, bStands ? Amber : Paper);
	G.Text(X + 38.f, HereY - 13.f, HereName, 20.f, Soot, EGloamAlign::Left, EGloamFace::Bold);
}

void UGloamChartPage::DrawRoad(FGloamGui& G, int32 Index) const
{
	using namespace GloamChartPageLocal;
	const FRoadView& View = Roads[Index];
	const bool bLit = Index == Selected;
	const bool bAside = Taken != EGloamRoad::None && View.Road != Taken;        // not chosen: a torn line with a name
	const bool bTorn = bAside && Face != EFace::Cross;
	const FLinearColor Tone = View.OnPaper;

	if (bTorn)
	{
		for (int32 At = 0; At + 1 < LinePoints; ++At)
		{
			if (At % 4 == 3 || (At > 9 && At < 14)) { continue; }
			G.Line(View.Line[At], View.Line[At + 1], WithAlpha(Tone, bLit ? 0.7f : 0.38f), 3.f);
		}
	}
	else
	{
		TArray<FVector2f> Whole(View.Line, LinePoints);
		if (bLit) { G.Path(Whole, WithAlpha(Amber, 0.35f * G.Pulse()), 17.f); }
		G.Path(MoveTemp(Whole), bLit ? Tone : WithAlpha(Tone, 0.75f), bLit ? 8.f : 5.f);
		// While A is held, the ink runs down the road.
		const bool bHeld = bLit && G.Is(RoadBase + Index) && G.HoldDone > 0.f;
		if (bHeld)
		{
			const int32 Until = FMath::Clamp(FMath::CeilToInt32(G.HoldDone * (LinePoints - 1)), 1, LinePoints - 1);
			G.Path(TArray<FVector2f>(View.Line, Until + 1), Amber, 9.f);
		}
	}

	// The floors on the way. The last of the five is the boss, where all roads meet.
	for (int32 Nth = 1; Nth < GloamChart::Floors; ++Nth)
	{
		const int32 At = FMath::RoundToInt32(static_cast<float>(Nth) / static_cast<float>(GloamChart::Floors) * (LinePoints - 1));
		const FVector2f Spot = View.Line[At];
		const bool bHere = View.Road == Taken && Nth == HereStep;
		if (bHere) { G.Disc(Spot, 17.f + 4.f * G.Pulse(), WithAlpha(Amber, 0.5f)); }
		G.Disc(Spot, bHere ? 10.f : 6.f, bTorn ? WithAlpha(Soot, 0.4f) : Soot);
		if (bHere) { G.Disc(Spot, 5.f, Amber); }
	}

	// The seat with the name. Paper of its own, so that the line does not run through the words.
	const FSlateRect R = View.Seat;
	const float X = (R.Left + R.Right) * 0.5f;
	const FSlateRect Slip(R.Left + 4.f, R.Top + 34.f, R.Right - 4.f, R.Bottom - 34.f);
	G.Plate(Slip, bLit ? FLinearColor(0.46f, 0.37f, 0.24f) : FLinearColor(0.30f, 0.23f, 0.145f), bLit ? Tone : WithAlpha(Soot, 0.5f), 14.f, CutTL | CutBR, bLit ? 4.f : 2.f);
	const float Faint = bTorn ? 0.55f : 1.f;
	const FVector2f Seal(X, Slip.Top + 60.f);
	G.Disc(Seal, 48.f, WithAlpha(Soot, Faint));
	G.Arc(Seal, 48.f, 0.f, 360.f, WithAlpha(Tone, Faint), 4.f);
	if (G.HasPicture(View.Icon)) { G.Picture(View.Icon, View.Letter, FSlateRect(Seal.X - 38.f, Seal.Y - 38.f, Seal.X + 38.f, Seal.Y + 38.f), View.Colour, Faint); }
	else { G.Text(Seal.X, Seal.Y - 27.f, View.Letter, 42.f, WithAlpha(View.Colour, Faint), EGloamAlign::Centre, EGloamFace::Bold); }
	const FString Title = Face == EFace::Cross && View.Road == Taken ? TEXT("Stay: ") + View.Name : View.Name;
	G.ParaIn(FSlateRect(Slip.Left + 14.f, Slip.Top + 118.f, Slip.Right - 14.f, Slip.Top + 178.f), Title, 22.f, WithAlpha(Soot, Faint), EGloamFace::Bold);
	G.Fit(FSlateRect(Slip.Left + 14.f, Slip.Top + 182.f, Slip.Right - 14.f, Slip.Top + 210.f), View.Region, 18.f, WithAlpha(Soot, 0.85f * Faint));
	G.Fit(FSlateRect(Slip.Left + 14.f, Slip.Top + 208.f, Slip.Right - 14.f, Slip.Top + 234.f), View.Road == Taken ? TEXT("your road") : bAside && Face != EFace::Cross ? TEXT("left aside") : TEXT(""), 16.f, WithAlpha(Tone, 0.95f), EGloamAlign::Left, EGloamFace::Bold);

	const bool bHolds = Face == EFace::Choose || Face == EFace::Cross;
	G.Hot(RoadBase + Index, R, bHolds ? HoldSeconds : 0.f);
	if (G.Is(RoadBase + Index)) { G.FocusFrame(Slip, 14.f); }
}

void UGloamChartPage::DrawSign(FGloamGui& G, const TArray<GloamFieldBook::FStroke>& Strokes, const FVector2f& Middle, float Size, const FLinearColor& Colour, float Thickness) const
{
	const float By = Size / 10.f;                           // the drawings go from -10 to 10
	for (const GloamFieldBook::FStroke& One : Strokes)
	{
		if (One.Points.Num() == 1)
		{
			const FVector2f At = Middle + One.Points[0] * By;
			if (One.bDot) { G.Disc(At, FMath::Max(1.5f, One.Radius * By), Colour); }
			else { G.Arc(At, One.Radius * By, 0.f, 360.f, Colour, Thickness); }
		}
		for (int32 Index = 0; Index + 1 < One.Points.Num(); ++Index) { G.Line(Middle + One.Points[Index] * By, Middle + One.Points[Index + 1] * By, Colour, Thickness); }
	}
}

void UGloamChartPage::DrawBoss(FGloamGui& G) const
{
	using namespace GloamChartPageLocal;
	const FVector2f At(SheetMiddle(), BossY);
	const FLinearColor Red(0.28f, 0.030f, 0.022f);
	if (const UGloamHero* Owner = Hero())
	{
		const FGloamBiomeMask Seals = Owner->Data().Below.Seals();
		const int32 Total = GloamCount<EGloamBiome>();
		const EGloamBiome Destination = Roads.IsValidIndex(Selected) ? Roads[Selected].Biome : EGloamBiome::Count;
		const float Left = Sheet.Left + 139.f;
		G.Fit(FSlateRect(Left, BossY - 42.f, At.X - 78.f, BossY - 15.f),
			FString::Printf(TEXT("Atlas seals    %d / %d"), GloamAtlas::ClearedCount(Seals), Total), 20.f, Soot, EGloamAlign::Left, EGloamFace::Bold);
		for (int32 Index = 0; Index < Total; ++Index)
		{
			const EGloamBiome Land = static_cast<EGloamBiome>(Index);
			const int32 Column = Index % GloamAtlasGrid::PerPage;
			const float Row = (GloamAtlasGrid::Page(Index) - (GloamAtlasGrid::Pages - 1) * 0.5f) * 13.f;
			const FVector2f Stamp(Left + 5.f + 8.5f * Column + 5.f * (Column / GloamAtlas::SealsPerChest), BossY + Row);
			if (GloamAtlas::Cleared(Seals, Land)) { G.Disc(Stamp, 3.7f, Red); }
			else { G.Arc(Stamp, 2.7f, 0.f, 360.f, SootDim, 1.3f); }
			if (Land == Destination)
			{
				G.Arc(Stamp, 5.5f, 0.f, 360.f, Soot, 2.f);
			}
		}
		const FString Caption = Seals == GloamAtlas::All ? FString(TEXT("All regions sealed")) :
			FString::Printf(TEXT("Supplies every %d new seals"), GloamAtlas::SealsPerChest);
		G.Fit(FSlateRect(Left, BossY + 14.f, At.X - 78.f, BossY + 38.f), Caption, 17.f, Soot);
	}
	if (HereStep == GloamChart::Floors) { G.Disc(At, 56.f + 4.f * G.Pulse(), WithAlpha(Amber, 0.4f)); }
	G.Disc(At, 48.f, FLinearColor(0.46f, 0.37f, 0.24f));
	G.Arc(At, 48.f, 0.f, 360.f, Red, 4.f);
	const TArray<GloamFieldBook::FStroke>& Signs = Roads.IsValidIndex(Selected) ? Roads[Selected].BossSign : BossSign;
	if (Signs.Num() > 0) { DrawSign(G, Signs, At, 33.f, Red, 3.f); }
	else { Mark(G, At, 20.f, Red); }
	G.Fit(FSlateRect(At.X + 68.f, At.Y - 32.f, Sheet.Right - 40.f, At.Y + 4.f), Roads.IsValidIndex(Selected) ? Roads[Selected].Boss : BossName, 25.f, Soot, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(At.X + 68.f, At.Y + 4.f, Sheet.Right - 40.f, At.Y + 32.f), BossFloor, 18.f, Soot);
}

void UGloamChartPage::DrawCard(FGloamGui& G) const
{
	using namespace GloamChartPageLocal;
	G.Plate(Card, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
	const float X = Card.Left + 34.f;
	const float Room = Card.Right - Card.Left - 68.f;
	if (!Roads.IsValidIndex(Selected))
	{
		G.Para(X, Card.Top + 40.f, Room, TEXT("No road is drawn here yet. Go down to the boss of these floors: once it has fallen, three roads lie here, and you choose the one for the next five floors."), 22.f, Ink);
		return;
	}
	const FRoadView& View = Roads[Selected];
	G.Fit(FSlateRect(X, Card.Top + 24.f, Card.Right - 34.f, Card.Top + 74.f), View.Name, 36.f, View.Colour, EGloamAlign::Left, EGloamFace::Bold);
	float Y = Card.Top + 80.f;
	Y += G.Para(X, Y, Room, View.Blurb, 18.f, InkDim, 3) + 16.f;
	G.Rule(X, Y, Room);
	Y += 18.f;
	for (const FString& One : View.Lines)
	{
		if (One.IsEmpty()) { continue; }
		G.Disc(FVector2f(X + 7.f, Y + 15.f), 5.f, View.Colour);
		Y += G.Para(X + 28.f, Y, Room - 28.f, One, 21.f, Ink, 3) + 10.f;
	}

	auto Say2 = [&](const TCHAR* Title, const FString& Words, const FLinearColor& Tone)
	{
		Y += 12.f;
		G.Fit(FSlateRect(X, Y, Card.Right - 34.f, Y + 26.f), Title, 17.f, InkDim, EGloamAlign::Left, EGloamFace::Bold);
		Y += 28.f;
		Y += G.Para(X, Y, Room, Words, 21.f, Tone, 3);
	};
	Say2(TEXT("Waits at the end"), View.AtTheEnd, Amber);
	Say2(View.bSealed ? TEXT("Region sealed") : TEXT("Defeat the boss for a new seal"),
		View.LocalPart.IsEmpty() ? View.Region : View.Region + TEXT("   /   ") + View.LocalPart, Ink);
	Say2(TEXT("Leads to"), FString::Printf(TEXT("%s, %s"), *View.Boss, *BossFloor), Ink);
	if (!NextRoads.IsEmpty()) { Say2(TEXT("After that, says Orla"), NextRoads, Teal); }
	if (!CrossingWords.IsEmpty() && Y < Card.Bottom - 60.f) { G.ParaIn(FSlateRect(X, FMath::Max(Y + 14.f, Card.Bottom - 104.f), Card.Right - 34.f, Card.Bottom - 20.f), CrossingWords, 18.f, Face == EFace::Cross ? Amber : InkDim); }
}

void UGloamChartPage::DrawPrizes(FGloamGui& G) const
{
	using namespace GloamChartPageLocal;
	const UGloamHero* Who = Hero();
	G.Fit(FSlateRect(700.f, 40.f, 1872.f, 84.f), PrizeFrom + TEXT(": one of these is yours"), 24.f, Amber, EGloamAlign::Right, EGloamFace::Bold);
	constexpr float Wide = 592.f;
	for (int32 Index = 0; Index < Prizes.Num(); ++Index)
	{
		const FSlateRect R = Box(48.f + Index * (Wide + 24.f), 112.f, Wide, 872.f);
		G.ItemCard(R, Prizes[Index], Who, PrizeSlots[Index]);
		G.Hot(PrizeBase + Index, R, HoldSeconds);
		if (!G.Is(PrizeBase + Index)) { G.Rect(R, WithAlpha(Night, 0.35f)); continue; }
		G.FocusFrame(R);
		if (G.HoldDone > 0.f) { G.Rect(FSlateRect(R.Left, R.Bottom - 8.f, FMath::Lerp(R.Left, R.Right, G.HoldDone), R.Bottom), Amber); }
	}
}

void UGloamChartPage::DrawWay(FGloamGui& G)
{
	using namespace GloamChartPageLocal;
	DrawSheet(G);
	G.Plate(Card, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
	const float X = Card.Left + 34.f;
	const float Room = Card.Right - Card.Left - 68.f;
	if (Walked.Num() == 0)
	{
		G.Hot(EmptyId, Card);
		G.Para(X, Card.Top + 40.f, Room, TEXT("No road lies behind you yet. The line begins at the Mooring."), 22.f, Ink);
		return;
	}
	WayChosen = FMath::Clamp(WayChosen, 0, Walked.Num() - 1);

	const FSlateRect View(Sheet.Left + 28.f, Sheet.Top + 30.f, Sheet.Right - 34.f, Sheet.Bottom - 30.f);
	const float High = WayRow * static_cast<float>(Walked.Num());
	WayList.Now = FMath::Clamp(WayList.Now, 0.f, FMath::Max(0.f, High - (View.Bottom - View.Top)));
	G.BeginScroll(View);
	for (int32 Index = 0; Index < Walked.Num(); ++Index)
	{
		const FWayView& One = Walked[Index];
		const float Top = View.Top + WayRow * static_cast<float>(Index) - WayList.Now;
		const FSlateRect Row(View.Left, Top + 3.f, View.Right, Top + WayRow - 3.f);
		G.Hot(WayBase + Index, Row);
		if (Row.Bottom < View.Top || Row.Top > View.Bottom) { continue; }
		const bool bLit = G.Is(WayBase + Index);
		if (bLit) { G.Rect(Row, FLinearColor(0.46f, 0.37f, 0.24f, 0.8f)); }
		const FLinearColor Tone = One.Road == EGloamRoad::None ? SootDim : Inked(One.Colour);
		// The line leans one way and then the other, as far as the next landing.
		const float Line0 = View.Left + 150.f + (Index % 2 == 0 ? -34.f : 34.f);
		const float Line1 = View.Left + 150.f + (Index % 2 == 0 ? 34.f : -34.f);
		G.Line(FVector2f(Line0, Top), FVector2f(Line1, Top + WayRow), Tone, 7.f);
		G.Disc(FVector2f(Line0, Top), 9.f, Soot);
		for (int32 Nth = 1; Nth < GloamChart::Floors; ++Nth)
		{
			const float T = static_cast<float>(Nth) / static_cast<float>(GloamChart::Floors);
			G.Disc(FVector2f(FMath::Lerp(Line0, Line1, T), Top + WayRow * T), 4.f, Soot);
		}
		Mark(G, FVector2f(Line1, Top + WayRow - 13.f), 7.f, FLinearColor(0.28f, 0.030f, 0.022f));
		const FVector2f Seal(View.Left + 268.f, Top + WayRow * 0.5f);
		G.Disc(Seal, 32.f, Soot);
		if (G.HasPicture(One.Icon)) { G.Picture(One.Icon, One.Letter, FSlateRect(Seal.X - 26.f, Seal.Y - 26.f, Seal.X + 26.f, Seal.Y + 26.f), One.Colour); }
		else { G.Text(Seal.X, Seal.Y - 19.f, One.Letter, 28.f, One.Colour, EGloamAlign::Centre, EGloamFace::Bold); }
		G.Fit(FSlateRect(View.Left + 320.f, Top + 12.f, View.Right - 220.f, Top + 48.f), One.Name, 24.f, Soot, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(View.Left + 320.f, Top + 48.f, View.Right - 20.f, Top + 78.f), One.Region + TEXT(", ") + One.Boss, 18.f, Soot);
		G.Fit(FSlateRect(View.Right - 210.f, Top + 12.f, View.Right - 20.f, Top + 48.f), One.Floors, 18.f, Soot, EGloamAlign::Right);
		if (bLit) { G.FocusFrame(Row); }
	}
	G.EndScroll(View, WayList, High);

	const FWayView& Pick = Walked[WayChosen];
	G.Fit(FSlateRect(X, Card.Top + 24.f, Card.Right - 34.f, Card.Top + 74.f), Pick.Name, 34.f, Pick.Colour, EGloamAlign::Left, EGloamFace::Bold);
	float Y = Card.Top + 92.f;
	auto Pair = [&](const TCHAR* Title, const FString& Words)
	{
		if (Words.IsEmpty()) { return; }
		G.Fit(FSlateRect(X, Y, Card.Right - 34.f, Y + 26.f), Title, 17.f, InkDim, EGloamAlign::Left, EGloamFace::Bold);
		Y += 28.f;
		Y += G.Para(X, Y, Room, Words, 22.f, Ink, 3) + 18.f;
	};
	Pair(TEXT("Stretch"), FString::Printf(TEXT("%d, %s"), Pick.Stretch, *Pick.Floors.ToLower()));
	Pair(TEXT("Led through"), Pick.Region);
	Pair(TEXT("Led to"), Pick.Boss);
	Pair(TEXT("Left aside"), Pick.Aside);
}

void UGloamChartPage::DrawPrompts(FGloamGui& G) const
{
	TArray<FGloamPrompt> List;
	const GloamRoads::EWhy Why = GloamRoads::WhyOpen();
	const bool bHatch = Why == GloamRoads::EWhy::Hatch;
	const bool bBell = Why == GloamRoads::EWhy::Bell;
	switch (FaceNow())
	{
	case EFace::Prize:
		List.Add({ EGloamKey::Accept, TEXT("Take it (hold)"), 0.f, false });
		List.Add({ EGloamKey::Act, TEXT("Later") });
		break;
	case EFace::Way:
		List.Add({ EGloamKey::Mark, TEXT("The roads ahead") });
		List.Add({ EGloamKey::Back, TEXT("Back") });
		G.Prompts(List);
		return;
	case EFace::Choose:
		List.Add({ EGloamKey::Accept, TEXT("Take this road (hold)"), 0.f, false });
		if (bHatch) { List.Add({ EGloamKey::Act, TEXT("Go down without choosing: Still Water") }); }
		else if (bBell) { List.Add({ EGloamKey::Act, TEXT("To the bell without choosing: Still Water") }); }
		if (bMayRedraw) { List.Add({ EGloamKey::Next, TEXT("Ask Orla for other roads") }); }
		List.Add({ EGloamKey::Mark, TEXT("The walked way") });
		break;
	case EFace::Cross:
		List.Add({ EGloamKey::Accept, Roads.IsValidIndex(Selected) && Roads[Selected].Road == Taken ? TEXT("Stay and go down (hold)") : TEXT("Change over and go down (hold)"), 0.f, false });
		List.Add({ EGloamKey::Mark, TEXT("The walked way") });
		break;
	default:
		List.Add({ EGloamKey::Accept, bHatch ? TEXT("Go down") : bBell ? TEXT("To the bell") : TEXT("Fold it up"), 0.f, false });
		List.Add({ EGloamKey::Mark, TEXT("The walked way") });
		break;
	}
	if (FaceNow() != EFace::Prize) { List.Add({ EGloamKey::Prev, TEXT("Atlas") }); }
	List.Add({ EGloamKey::Back, bHatch ? TEXT("Not yet") : TEXT("Back") });
	G.Prompts(List);
}

TSharedPtr<FGloamPage> MakeGloamChartPage() { return MakeShared<UGloamChartPage>(); }
