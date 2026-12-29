#include "Ui/GloamCraftPage.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Gloamdelve.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamFindSounds.h"
#include "Rules/GloamParts.h"
#include "Ui/GloamForgePage.h"
#include "Ui/GloamAtlasGrid.h"
#include "GloamAssets.h"
#include "Rules/GloamFieldBook.h"
#include "Engine/Texture2D.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamHeroScreens.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamWords.h"

namespace GloamCraftPageLocal
{
	using namespace GloamStyle;
	using GloamCraftPages::ETab;

	constexpr int32 ImproveId = 10;
	constexpr int32 MakeId = 11;
	constexpr int32 ChoiceBase = 20;
	constexpr int32 RowBase = 30;
	constexpr int32 PackBase = 100;
	constexpr int32 WornBase = 200;
	constexpr int32 MaterialBase = 300;

	// The rows of a pattern, from above.
	constexpr int32 RowKind = 0;
	constexpr int32 RowSet = 1;
	constexpr int32 RowSlot = 2;
	constexpr int32 RowThing = 3;
	constexpr int32 RowRegion = 4;
	constexpr int32 RowFoe = 5;
	constexpr int32 RowCount = 6;

	constexpr float GridX = 48.f;
	constexpr float GridY = 136.f;
	constexpr float SideX = 1376.f;
	constexpr float SideWide = 496.f;
	constexpr float CardX = 850.f;
	constexpr float CardWide = 480.f;
	constexpr float HoldSeconds = 0.5f;

	// Kept while the game runs, so that whoever comes back finds the last pattern and the last tab.
	ETab OpenOn = ETab::Improve;
	GloamCraft::FPattern Wish;

	// Parts were appended between boss trophies over several versions. The shelf always uses Atlas order.
	EGloamPart MaterialAt(int32 Index)
	{
		return GloamParts::OfRegion(static_cast<EGloamBiome>(Index));
	}

	int32 MaterialIndex(EGloamPart Part)
	{
		const EGloamBiome Here = GloamParts::BiomeOf(Part);
		return Here < EGloamBiome::Count ? GloamIndex(Here) : 0;
	}

	// Cold editor texture builds can finish after a page has opened. Use the matching hand-drawn
	// chart sign until that texture is ready, instead of an empty slot or an engine checkerboard.
	void MaterialPicture(FGloamGui& G, EGloamPart Part, const FSlateRect& R, float Alpha = 1.f)
	{
		const FName Name = GloamParts::Icon(Part);
		UGloamAssets* Assets = UGloamAssets::Get(G.Ui);
		const UTexture* Texture = Assets ? Assets->Icon(Name) : nullptr;
		bool bReady = Texture && Texture->GetResource();
#if WITH_EDITOR
		bReady = bReady && !Texture->IsDefaultTexture();
#endif
		if (bReady)
		{
			G.Picture(Name, FString(), R, GloamParts::Colour(Part), Alpha);
			return;
		}
		const auto* Page = GloamFieldBook::Find(GloamFieldBook::IdOf(GloamParts::BiomeOf(Part)));
		if (!Page) { return; }
		const FLinearColor Tint = WithAlpha(Brass, Alpha);
		const float Scale = (R.Right - R.Left) * .034f;
		const FVector2f Mid((R.Left + R.Right) * .5f, (R.Top + R.Bottom) * .5f);
		for (const auto& Stroke : GloamFieldBook::ReadSign(Page->Sign))
		{
			if (Stroke.Points.Num() == 1)
			{
				const FVector2f At = Mid + Stroke.Points[0] * Scale;
				if (Stroke.bDot) { G.Disc(At, FMath::Max(1.5f, Stroke.Radius * Scale), Tint); }
				else { G.Arc(At, Stroke.Radius * Scale, 0.f, 360.f, Tint, 2.5f); }
			}
			for (int32 I = 1; I < Stroke.Points.Num(); ++I)
			{
				G.Line(Mid + Stroke.Points[I-1] * Scale, Mid + Stroke.Points[I] * Scale, Tint, 2.5f);
			}
		}
	}

	int32 MaterialNeed(const FGloamHeroSave& Save, const GloamCraft::FPattern& Pattern)
	{
		return GloamCraft::Price(Save, Pattern).Parts.FindRef(Pattern.Region);
	}

	int32 NextStock(const FGloamHeroSave& Save, int32 Here, int32 By, int32 Need)
	{
		constexpr int32 Count = GloamAtlasGrid::Regions;
		for (int32 Steps = 1; Steps <= Count; ++Steps)
		{
			const int32 Index = (Here + By * Steps + Count) % Count;
			if (GloamParts::Have(Save, MaterialAt(Index)) >= Need) { return Index; }
		}
		return INDEX_NONE;
	}

	void TraceMaterial(const TCHAR* What, int32 Index, const FGloamHeroSave& Save)
	{
#if !UE_BUILD_SHIPPING
		FString Tour;
		if (FParse::Value(FCommandLine::Get(), TEXT("-GloamTour="), Tour))
		{
			UE_LOG(LogGloam, Display, TEXT("Atlas materials %s region %d pattern %d stock %d need %d filings %d"),
				What, Index + 1, MaterialIndex(Wish.Region) + 1, GloamParts::Have(Save, MaterialAt(Index)),
				MaterialNeed(Save, Wish), Save.Filings);
		}
#endif
	}

	bool IsPack(int32 Id, const FGloamHeroSave& Hero) { return Id >= PackBase && Id < PackBase + FMath::Min(Hero.Pack.Num(), 100); }
	bool IsWorn(int32 Id) { return Id > WornBase && Id < WornBase + GloamCount<EGloamSlot>(); }

	uint32 StampOf(const FGloamHeroSave& Hero)
	{
		uint32 Parts = 0;
		for (const TPair<EGloamPart, int32>& Pair : Hero.Parts)
		{
			Parts += static_cast<uint32>(Pair.Value) * (static_cast<uint32>(Pair.Key) * 7919u + 1u);
		}
		return HashCombine(HashCombine(GetTypeHash(Hero.Filings), Parts), HashCombine(GetTypeHash(Hero.Level), GetTypeHash(Hero.DeepestFloor)));
	}

	// The next of a list, round and round. An unknown value counts as the first.
	template <typename T>
	T After(const TArray<T>& List, const T& Now, int32 By)
	{
		const int32 At = FMath::Max(List.IndexOfByKey(Now), 0);
		return List.Num() > 0 ? List[(At + By + List.Num()) % List.Num()] : Now;
	}

	TArray<EGloamPart> PartsOf(GloamParts::EGroup Group)
	{
		TArray<EGloamPart> Found;
		for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
		{
			if (GloamParts::GroupOf(static_cast<EGloamPart>(Index)) == Group) { Found.Add(static_cast<EGloamPart>(Index)); }
		}
		return Found;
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

	TArray<FName> PiecesFor(EGloamHeroClass Who, FName Set)
	{
		TArray<FName> Found;
		if (const FGloamSetInfo* Row = GloamRules::FindSet(Set))
		{
			for (const FName Piece : Row->Pieces)
			{
				const FGloamItemBase* Base = GloamRules::FindBase(Piece);
				if (Base && Base->ForClass(Who)) { Found.Add(Piece); }
			}
		}
		return Found;
	}

	TArray<FName> SetsFor(const FGloamHeroSave& Hero)
	{
		TArray<FName> Found;
		for (const FGloamSetInfo& Row : GloamRules::Sets())
		{
			if ((Row.ClassMask & GloamRulesInner::ClassBit(Hero.HeroClass)) != 0 && GloamCraft::KnowsSet(Hero, Row.Id) && PiecesFor(Hero.HeroClass, Row.Id).Num() > 0)
			{
				Found.Add(Row.Id);
			}
		}
		return Found;
	}

	EGloamSlot WishSlot()
	{
		const FGloamItemBase* Base = GloamRules::FindBase(Wish.Base);
		return !Base ? EGloamSlot::Weapon : Base->Slot == EGloamSlot::RingRight ? EGloamSlot::RingLeft : Base->Slot;
	}

	FString StatName(EGloamStat Stat, EGloamHeroClass Reader)
	{
		const FString Name = GloamRulesInner::Affix(Stat).Label.ToString();
		return Stat == EGloamStat::Mana && Reader < EGloamHeroClass::Count ? GloamClassText::Gauge(Reader) : Name;
	}
}

// ---------------------------------------------------------------- The tabs, also for the old bench page

namespace GloamCraftPages
{
	ETab Beside(ETab Here, int32 By, bool bAtMooring, bool bForge)
	{
		constexpr int32 Count = static_cast<int32>(ETab::Count);
		int32 At = static_cast<int32>(Here);
		do
		{
			At = (At + (By < 0 ? Count - 1 : 1)) % Count;
		}
		while ((!bAtMooring && static_cast<ETab>(At) == ETab::Make) || (!bForge && static_cast<ETab>(At) == ETab::Forge));
		return static_cast<ETab>(At);
	}

	ETab TabAt(int32 HotId)
	{
		const int32 Index = HotId - GloamHotId::TabBase;
		return Index >= 0 && Index < static_cast<int32>(ETab::Count) ? static_cast<ETab>(Index) : ETab::Count;
	}

	void Open(UGloamUi* Screens, ETab Tab)
	{
		if (!Screens || Tab == ETab::Count) { return; }
		if (Tab == ETab::Make || Tab == ETab::Improve) { GloamCraftPageLocal::OpenOn = Tab; }
		GloamForgePages::SetNext(Tab);
		Screens->OpenScreen(Tab == ETab::Bench ? EGloamScreen::Bench : EGloamScreen::Craft);
	}

	void DrawTabs(FGloamGui& G, ETab Here, bool bAtMooring, bool bForge)
	{
		using namespace GloamStyle;
		const TCHAR* const Names[] = { TEXT("Rework"), TEXT("Make"), TEXT("Improve"), TEXT("Forge"), TEXT("Memory") };
		float X = 860.f;
		X += G.Badge(X, 62.f, GloamNav::Label(EGloamKey::Prev, G.bPad)) + 12.f;
		for (int32 i = 0; i < static_cast<int32>(ETab::Count); ++i)
		{
			if ((static_cast<ETab>(i) == ETab::Make && !bAtMooring) || (static_cast<ETab>(i) == ETab::Forge && !bForge)) { continue; }      // Bram has his patterns at home
			const int32 Id = GloamHotId::TabBase + i;
			const FSlateRect R = Box(X, 34.f, 126.f, 56.f);
			const bool bHere = static_cast<ETab>(i) == Here;
			const bool bOver = G.Hovered == Id && !G.bPad;
			G.Hot(Id, R, 0.f, true);
			G.Plate(R, bHere ? Lit : bOver ? Raised : GloamStyle::Plate, bHere ? Brass : BrassDim, 14.f, CutTL | CutTR);
			if (bHere) { G.Rect(FSlateRect(R.Left + 2.f, R.Bottom - 4.f, R.Right - 2.f, R.Bottom), Amber); }
			G.Fit(Grow(R, -8.f), Names[i], 20.f, bHere ? Amber : bOver ? Ink : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
			X += 132.f;
		}
		G.Badge(X + 4.f, 62.f, GloamNav::Label(EGloamKey::Next, G.bPad));
	}
}

// ---------------------------------------------------------------- The page

bool UGloamCraftPage::AtHome() const
{
	const AGloamGameMode* Delve = Mode();
	return Delve && Delve->IsAtMooring();
}

void UGloamCraftPage::Opened()
{
	using namespace GloamCraftPageLocal;
	Material = INDEX_NONE;
	WarmedMaterials = 0;
	Tab = OpenOn == ETab::Make && !AtHome() ? ETab::Improve : OpenOn;
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	Settle(*Who);
	// First what is worn and can grow, then the satchel: one improves what one uses.
	const FGloamHeroSave& Save = Who->Data();
	Place = 0;
	for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
	{
		const int32 Where = GloamCraft::WornPlace(static_cast<EGloamSlot>(Index));
		const FGloamItem* Item = GloamCraft::ItemAt(Save, Where);
		if (Item && GloamCraft::MayImprove(*Item) && Item->Step < GloamCraft::TopStep) { Place = Where; return; }
	}
	for (int32 Index = 0; Index < Save.Pack.Num(); ++Index)
	{
		if (Save.Pack[Index].IsValid() && GloamCraft::MayImprove(Save.Pack[Index])) { Place = Index; return; }
	}
}

int32 UGloamCraftPage::IdOf(int32 Where) const
{
	using namespace GloamCraftPageLocal;
	return Where >= GloamCraft::WornFrom ? WornBase + Where - GloamCraft::WornFrom : PackBase + Where;
}

int32 UGloamCraftPage::FirstFocus() const
{
	if (Material != INDEX_NONE) { return GloamCraftPageLocal::MaterialBase + Material; }
	return Tab == GloamCraftPages::ETab::Make ? GloamCraftPageLocal::RowBase : IdOf(Place);
}

void UGloamCraftPage::Step(float DeltaTime)
{
	Fresh = FMath::Max(0.f, Fresh - DeltaTime);
}

void UGloamCraftPage::Choose(int32 Where)
{
	if (Where != Place)
	{
		Place = Where;
		Choice = INDEX_NONE;
		Fresh = 0.f;
	}
}

void UGloamCraftPage::Focused(int32 Id, bool bByPad)
{
	using namespace GloamCraftPageLocal;
	const UGloamHero* Who = Hero();
	if (Material != INDEX_NONE)
	{
		if (Id >= MaterialBase && Id < MaterialBase + GloamAtlasGrid::Regions)
		{
			Material = Id - MaterialBase;
			if (Who) { TraceMaterial(TEXT("focus"), Material, Who->Data()); }
		}
		return;
	}
	if (!bByPad || !Who || Tab != ETab::Improve) { return; }
	if (IsPack(Id, Who->Data())) { Choose(Id - PackBase); }
	else if (IsWorn(Id)) { Choose(GloamCraft::WornFrom + Id - WornBase); }
}

void UGloamCraftPage::Show(GloamCraftPages::ETab Next)
{
	using namespace GloamCraftPageLocal;
	if (Next == Tab || Next == ETab::Count) { return; }
	Cue(EGloamCue::UiMove);
	if (Next == ETab::Bench || Next == ETab::Forge || Next == ETab::Memory)
	{
		GloamCraftPages::Open(Ui(), Next);                      // this page is gone after that
		return;
	}
	Tab = Next;
	OpenOn = Next;
	Fresh = 0.f;
	if (Host) { Host->Turned(FirstFocus()); }
}

void UGloamCraftPage::Accept(int32 Id, bool bByPad)
{
	using namespace GloamCraftPageLocal;
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	if (Material != INDEX_NONE)
	{
		if (Id >= MaterialBase && Id < MaterialBase + GloamAtlasGrid::Regions)
		{
			Material = Id - MaterialBase;
			CloseMaterials(true);
		}
		return;
	}
	if (GloamCraftPages::TabAt(Id) != ETab::Count) { Show(GloamCraftPages::TabAt(Id)); return; }
	if (Tab == ETab::Make)
	{
		if (Id == MakeId) { Make(); }
		else if (Id >= RowBase && Id < RowBase + RowCount) { Turn(Id - RowBase, 1); }
		return;
	}
	if (IsPack(Id, Who->Data()) || IsWorn(Id))
	{
		Choose(IsWorn(Id) ? GloamCraft::WornFrom + Id - WornBase : Id - PackBase);
		Refresh(*Who);
		Cue(EGloamCue::UiAccept);
		if (bByPad && View.bCan) { SetFocus(Offers() > 0 && Choice == INDEX_NONE ? ChoiceBase : ImproveId); }
	}
	else if (Id >= ChoiceBase && Id < ChoiceBase + Offers())
	{
		Choice = Id - ChoiceBase;
		Cue(EGloamCue::UiAccept);
		if (bByPad) { SetFocus(ImproveId); }
	}
	else if (Id == ImproveId) { Improve(); }
}

void UGloamCraftPage::Press(EGloamKey Key)
{
	using namespace GloamCraftPageLocal;
	if (Material != INDEX_NONE)
	{
		if (Key == EGloamKey::Mark) { SetFocus(MaterialBase + GloamAtlasGrid::TurnPage(Material)); }
		else if ((Key == EGloamKey::Prev || Key == EGloamKey::Next) && Hero())
		{
			const FGloamHeroSave& Save = Hero()->Data();
			const int32 Next = NextStock(Save, Material, Key == EGloamKey::Prev ? -1 : 1, MaterialNeed(Save, Wish));
			if (Next == INDEX_NONE) { Deny(TEXT("No stack has enough for that quality.")); }
			else if (Next == Material) { Say(TEXT("Only this stack has enough."), Teal); }
			else { SetFocus(MaterialBase + Next); }
		}
		return;
	}
	if (Key == EGloamKey::Mark && Tab == ETab::Make)
	{
		BeforeMaterials = FocusNow();
		Material = MaterialIndex(Wish.Region);
		if (Host) { Host->Turned(MaterialBase + Material); }
		Cue(EGloamCue::PageRustle);
	}
	else if (Key == EGloamKey::Prev || Key == EGloamKey::Next) { Show(GloamCraftPages::Beside(Tab, Key == EGloamKey::Next ? 1 : -1, AtHome(), Hero() && GloamForge::OpenAt(Hero()->Data(), AtHome()))); }
	else if (Key == EGloamKey::Act && Tab == ETab::Make) { Make(); }
	else if (Key == EGloamKey::Act) { Improve(); }
}

bool UGloamCraftPage::Steer(int32 Id, EGloamKey Direction)
{
	using namespace GloamCraftPageLocal;
	const UGloamHero* Who = Hero();
	if (!Who) { return false; }
	const bool bUpDown = Direction == EGloamKey::Up || Direction == EGloamKey::Down;
	const int32 By = Direction == EGloamKey::Down || Direction == EGloamKey::Right ? 1 : -1;
	if (Material != INDEX_NONE)
	{
		SetFocus(MaterialBase + GloamAtlasGrid::Step(Material, bUpDown ? 0 : By, bUpDown ? By : 0));
		return true;
	}
	if (Tab == ETab::Make)
	{
		// One column: the rows and the button below them. Left and right change the row.
		const int32 Seat = Id == MakeId ? RowCount : FMath::Clamp(Id - RowBase, 0, RowCount - 1);
		if (bUpDown)
		{
			int32 Next = Seat;
			do { Next = (Next + By + RowCount + 1) % (RowCount + 1); }
			while (Next == RowSet && Wish.Rarity != EGloamRarity::Matched);
			SetFocus(Next == RowCount ? MakeId : RowBase + Next);
		}
		else if (Id != MakeId) { Turn(Seat, By); }
		return true;
	}
	const int32 Count = View.bCan ? Offers() : 0;
	if (Id == ImproveId || (Id >= ChoiceBase && Id < ChoiceBase + GloamCraft::ChoiceCount))
	{
		if (Direction == EGloamKey::Left) { SetFocus(IdOf(Place)); }
		else if (bUpDown)
		{
			const int32 Seat = Id == ImproveId ? Count : Id - ChoiceBase;
			const int32 Next = (Seat + By + Count + 1) % (Count + 1);
			SetFocus(Next == Count ? ImproveId : ChoiceBase + Next);
		}
		return true;
	}
	const bool bEdge = IsPack(Id, Who->Data()) ? (Id - PackBase) % GloamConst::PackColumns == GloamConst::PackColumns - 1 : Id == WornBase + GloamCount<EGloamSlot>() - 1;
	if (bEdge && Direction == EGloamKey::Right)
	{
		SetFocus(Count > 0 && Choice == INDEX_NONE ? ChoiceBase : ImproveId);
		return true;
	}
	return false;
}

void UGloamCraftPage::Draw(FGloamGui& G)
{
	using namespace GloamCraftPageLocal;
	GloamHeroParts::Dark(G);
	const UGloamHero* Who = Hero();
	if (Who && Material != INDEX_NONE) { DrawMaterials(G, *Who); return; }
	const bool bHome = AtHome();
	GloamHeroParts::KeeperHeading(G, EGloamFolk::Bram, TEXT("Tinker's Bench"), bHome);
	if (!Who) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
	GloamHeroParts::Purse(G, 1872.f, 62.f, Who->Data().Filings);
	GloamCraftPages::DrawTabs(G, Tab, bHome, GloamForge::OpenAt(Who->Data(), bHome));
	if (Tab == ETab::Make) { DrawMake(G, *Who); }
	else { DrawImprove(G, *Who); }
}

// Filings and parts, each with what the hero has. As many rows as the bill needs share the room.
void UGloamCraftPage::DrawBill(FGloamGui& G, const UGloamHero& Who, const GloamCraft::FBill& Bill, float Top, float Bottom)
{
	using namespace GloamCraftPageLocal;
	const float X = SideX + 26.f;
	const float Room = SideWide - 52.f;
	const float Tall = FMath::Min(44.f, (Bottom - Top) / (Bill.Parts.Num() + 1));
	const float Size = FMath::Min(19.f, Tall * 0.56f);
	float Y = Top;
	const auto Line = [&](FName Icon, const FLinearColor& Tint, const FString& Name, int32 Have, int32 Need, const FString& Where = FString())
	{
		const float Side = Tall - 4.f;
		if (!Icon.IsNone() && G.HasPicture(Icon)) { G.Picture(Icon, FString(), Box(X, Y + 2.f, Side, Side), FLinearColor::White); }
		else { G.Disc(FVector2f(X + Side * 0.5f, Y + Tall * 0.5f), Side * 0.26f, Tint); }
		// The price alone when it can be paid; else also what there is, and where the rest is found.
		const bool bShort = Have < Need;
		const bool bTwo = bShort && Tall >= 40.f;
		const float First = bTwo ? Y + Tall * 0.56f : Y + Tall;
		const FString Costs = bTwo ? Short(Need) : GloamWords::Cost(Have, Need);
		const float Wide = G.Measure(Costs, Size, EGloamFace::Bold).X + 4.f;
		G.Fit(FSlateRect(X + 50.f, Y, X + Room - Wide - 12.f, First), Name, Size, Ink);
		G.Fit(FSlateRect(X + Room - Wide, Y, X + Room, First), Costs, Size, bShort ? Coral : Teal, EGloamAlign::Right, EGloamFace::Bold);
		if (bTwo)
		{
			const FString Has = TEXT("you have ") + Short(Have);
			const float HasWide = G.Measure(Has, 15.f).X + 4.f;
			G.Fit(FSlateRect(X + Room - HasWide, Y + Tall * 0.52f, X + Room, Y + Tall), Has, 15.f, Coral, EGloamAlign::Right);
			G.Fit(FSlateRect(X + 50.f, Y + Tall * 0.52f, X + Room - HasWide - 12.f, Y + Tall), Where, 15.f, InkDim);
		}
		Y += Tall;
	};
	Line(NAME_None, Brass, TEXT("Filings"), Who.Data().Filings, Bill.Filings);
	for (const TPair<EGloamPart, int32>& Pair : Bill.Parts)
	{
		const int32 Have = GloamParts::Have(Who.Data(), Pair.Key);
		const bool bAnyToken = GloamParts::GroupOf(Pair.Key) == GloamParts::EGroup::Boss && Have < Pair.Value;
		Line(bAnyToken ? FName() : GloamParts::Icon(Pair.Key), GloamParts::Colour(Pair.Key), bAnyToken ? FString(TEXT("Token of any boss")) : GloamParts::Name(Pair.Key).ToString(), Have, Pair.Value,
			bAnyToken ? FString(TEXT("Every boss leaves one of its own")) : GloamParts::Where(Pair.Key).ToString());
	}
}

// ---------------------------------------------------------------- Improving

void UGloamCraftPage::Refresh(const UGloamHero& Who)
{
	const FGloamHeroSave& Save = Who.Data();
	const FGloamItem* Item = GloamCraft::ItemAt(Save, Place);
	uint32 Stamp = HashCombine(GloamCraftPageLocal::StampOf(Save), HashCombine(GetTypeHash(Place), GetTypeHash(Choice)));
	Stamp = Item ? HashCombine(Stamp, HashCombine(GetTypeHash(Item->Id), GetTypeHash(Item->Step))) : Stamp;
	Stamp |= 1u;                                                // 0 is a view that was never made
	if (Stamp == View.Stamp) { return; }
	View = FView();
	View.Stamp = Stamp;
	if (!Item) { return; }
	View.Now = *Item;
	View.After = *Item;
	View.bCan = GloamCraft::MayImprove(*Item) && Item->Step < GloamCraft::TopStep;
	if (!View.bCan) { return; }
	if (Item->Step + 1 == GloamCraft::LineStep) { View.Lines = GloamCraft::LineChoices(Save, *Item); }
	else if (Item->Step + 1 == GloamCraft::TopStep) { View.Powers = GloamCraft::PowerChoices(Save, *Item); }
	View.After = GloamCraft::Improved(Save, *Item, Choice);
	View.Bill = GloamCraft::BillFor(Save, *Item);
	View.bPays = GloamCraft::CanPay(Save, View.Bill);
	if (Who.CanWear(*Item))
	{
		// Against the same thing as it is now, both of them worn. So the arrows show the step and nothing else.
		const EGloamSlot Slot = Place >= GloamCraft::WornFrom ? static_cast<EGloamSlot>(Place - GloamCraft::WornFrom) : GloamHeroScreens::SlotFor(Who, *Item);
		const FGloamSheet Before = Who.Preview(View.Now, Slot);
		const FGloamSheet Then = Who.Preview(View.After, Slot);
		View.bCompares = true;
		View.Damage = GloamHeroParts::ShareOf(Before.DamagePerSecond, Then.DamagePerSecond);
		View.Toughness = GloamHeroParts::ShareOf(Before.Toughness, Then.Toughness);
	}
}

void UGloamCraftPage::DrawImprove(FGloamGui& G, const UGloamHero& Who)
{
	using namespace GloamCraftPageLocal;
	Refresh(Who);
	const FGloamHeroSave& Save = Who.Data();

	// The satchel and below it what is worn.
	const int32 Cells = FMath::Min(Save.Pack.Num(), 100);
	const int32 Rows = FMath::Max(FMath::DivideAndRoundUp(Cells, GloamConst::PackColumns), 1);
	const float Gap = FMath::Min(96.f, 576.f / Rows);
	const auto Mark = [&](int32 Id, const FSlateRect& R, const FGloamItem& Item)
	{
		G.ItemCell(Id, R, Item, FString());
		if (Item.IsValid() && !GloamCraft::MayImprove(Item)) { G.Rect(Grow(R, -2.f), FLinearColor(0.004f, 0.005f, 0.007f, 0.6f)); }
		if (Id == IdOf(Place) && !G.Is(Id)) { G.Rect(FSlateRect(R.Left + 8.f, R.Bottom + 2.f, R.Right - 8.f, R.Bottom + 6.f), Amber); }
	};
	for (int32 i = 0; i < Cells; ++i)
	{
		Mark(PackBase + i, Box(GridX + (i % GloamConst::PackColumns) * 96.f, GridY + (i / GloamConst::PackColumns) * Gap, FMath::Min(88.f, Gap - 8.f), Gap - 8.f), Save.Pack[i]);
	}
	float Y = GridY + Rows * Gap + 10.f;
	G.Fit(Box(GridX, Y, 400.f, 28.f), TEXT("Worn"), 18.f, InkDim);
	Y += 32.f;
	for (int32 i = 1; i < GloamCount<EGloamSlot>(); ++i)
	{
		Mark(WornBase + i, Box(GridX + (i - 1) * 85.f, Y, 78.f, 78.f), Who.Worn(static_cast<EGloamSlot>(i)));
	}

	DrawChange(G, Who);

	// What the next step gives and costs.
	G.Plate(FSlateRect(SideX, 128.f, SideX + SideWide, 992.f), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
	const float X = SideX + 26.f;
	const float Room = SideWide - 52.f;
	const FGloamItem& Item = View.Now;
	// With nothing chosen the card says what to do next, and what the parts are for.
	bool bAnything = false;
	for (const FGloamItem& One : Save.Pack) { bAnything |= One.IsValid() && GloamCraft::MayImprove(One); }
	for (const TPair<EGloamSlot, FGloamItem>& One : Save.Worn) { bAnything |= One.Value.IsValid() && GloamCraft::MayImprove(One.Value); }
	if (!Item.IsValid() || !GloamCraft::MayImprove(Item))
	{
		G.ParaIn(Box(X, 144.f, Room, 300.f), !bAnything
			? TEXT("Nothing you own can be improved yet. That takes something Gilded or better: chests and foes with a name leave it behind, and with parts from the bag you can make it here under Make.")
			: Item.IsValid() ? TEXT("This one cannot be improved: only things that are Gilded or better can. The lighter ones on the left will do.")
			: TEXT("Choose something on the left, from the satchel or from what you wear. Each step makes it stronger. It costs filings and the parts that foes leave."), 20.f, Ink);
	}
	else
	{
		const int32 Next = FMath::Min(Item.Step + 1, static_cast<int32>(GloamCraft::TopStep));
		G.Fit(Box(X, 140.f, Room - 150.f, 38.f), View.bCan ? FString::Printf(TEXT("Step %d of %d"), Next, GloamCraft::TopStep) : FString(TEXT("Improved to the end")), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		for (int32 i = 0; i < GloamCraft::TopStep; ++i)
		{
			const FVector2f Mid(SideX + SideWide - 142.f + i * 28.f, 160.f);
			if (i < Item.Step) { G.Disc(Mid, 9.f, i == Item.Step - 1 && Fresh > 0.f ? FMath::Lerp(Amber, Teal, Fresh) : Amber); }
			else { G.Arc(Mid, 8.f, 0.f, 360.f, i == Item.Step && View.bCan ? Amber : BrassDim, 2.f); }
		}
		G.ParaIn(Box(X, 188.f, Room, 84.f), GloamCraft::StepBlurb(Item, View.bCan ? Next : Item.Step).ToString(), 18.f, Ink);
	}
	if (View.bCan)
	{
		const int32 Count = Offers();
		float Top = 284.f;
		if (Count > 0)
		{
			G.Fit(Box(X, Top, Room, 28.f), View.Lines.Num() > 0 ? TEXT("Choose the new line") : TEXT("Choose the power it borrows"), 18.f, Choice == INDEX_NONE ? Amber : InkDim);
			Top += 32.f;
			int32 Told = Choice;
			for (int32 i = 0; i < Count; ++i)
			{
				const FSlateRect R = Box(X, Top, Room, 52.f);
				const FString Words = View.Lines.IsValidIndex(i) ? G.StatWords(GloamCraft::Shown(View.After, View.Lines[i])) : GloamRules::PowerName(View.Powers[i - View.Lines.Num()]).ToString();
				G.Button(ChoiceBase + i, R, Words, true, FString(), 0.f, EGloamAlign::Left);
				if (i == Choice) { G.Disc(FVector2f(R.Right - 24.f, R.Top + 26.f), 7.f, Teal); }
				if (G.Is(ChoiceBase + i)) { Told = i; }
				Top += 58.f;
			}
			if (View.Powers.IsValidIndex(Told))
			{
				G.ParaIn(Box(X, Top + 2.f, Room, 92.f), GloamRules::PowerBlurb(View.Powers[Told]).ToString(), 17.f, Ink);
			}
			Top += 100.f;
		}
		G.Fit(Box(X, Top, Room, 28.f), TEXT("It costs"), 18.f, InkDim);
		DrawBill(G, Who, View.Bill, Top + 30.f, View.Bill.bStandIns ? 856.f : 884.f);
		if (View.Bill.bStandIns) { G.Fit(Box(X, 858.f, Room, 28.f), TEXT("Other parts stand in for missing ones."), 17.f, InkDim); }
		const bool bChosen = Count == 0 || Choice != INDEX_NONE;
		G.Button(ImproveId, Box(X, 896.f, Room, 78.f), TEXT("Hold to improve"), View.bPays && bChosen, !bChosen ? FString(TEXT("choose one of the above first")) : !View.bPays ? FString(TEXT("something is missing")) : FString(), HoldSeconds);
	}
	else
	{
		// The highlight must always find a box here, also with nothing to do.
		G.Button(ImproveId, Box(X, 896.f, Room, 78.f), TEXT("Improve"), false, Item.IsValid() && Item.Step >= GloamCraft::TopStep ? FString(TEXT("it cannot get any better")) : !bAnything ? FString(TEXT("find something Gilded first")) : FString(TEXT("choose something on the left")));
	}

	TArray<FGloamPrompt> List;
	if (G.Focus >= PackBase && View.bCan) { List.Add({ EGloamKey::Accept, TEXT("Work on it"), 0.f, false }); }
	else if (G.Focus == ImproveId && View.bCan) { List.Add({ EGloamKey::Accept, TEXT("Improve (hold)"), 0.f, false }); }
	else if (G.Focus >= ChoiceBase && G.Focus < ChoiceBase + Offers()) { List.Add({ EGloamKey::Accept, TEXT("Choose"), 0.f, false }); }
	if (View.bCan) { List.Add({ EGloamKey::Act, TEXT("Improve (hold)"), HoldSeconds }); }
	List.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(List);
}

// The thing as it is and as it would be, line by line.
void UGloamCraftPage::DrawChange(FGloamGui& G, const UGloamHero& Who)
{
	using namespace GloamCraftPageLocal;
	const FGloamItem& Item = View.After;
	const FLinearColor Tone = Item.IsValid() ? GloamRarityColour(Item.Rarity) : BrassDim;
	const FSlateRect R(CardX, 128.f, CardX + CardWide, 992.f);
	G.Plate(R, GloamStyle::Plate, Item.IsValid() ? WithAlpha(Tone, 0.8f) : BrassDim, 18.f, CutTL | CutBR);
	if (Fresh > 0.f) { G.Rect(Grow(R, -6.f), WithAlpha(Teal, 0.10f * Fresh)); }
	const float X = R.Left + 24.f;
	const float Room = CardWide - 48.f;
	if (!Item.IsValid())
	{
		G.Para(X, R.Top + 20.f, Room, TEXT("What you choose is shown here as it is now and as it will be."), 18.f, InkDim);
		return;
	}
	float Y = R.Top + 20.f;
	Y += G.Para(X, Y, Room, GloamHeroParts::NameOf(Item), 25.f, Tone, 2, EGloamFace::Bold);
	const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
	Y += G.Para(X, Y, Room, FString::Printf(TEXT("%s %s, level %d"), *GloamRules::RarityName(Item.Rarity).ToString(), Base ? *Base->Name.ToString() : TEXT("Item"), Item.ItemLevel), 18.f, InkDim, 2) + 8.f;
	G.Rule(X, Y, Room);
	Y += 12.f;

	const auto Rows = [&](const TArray<FGloamAffix>& Before, const TArray<FGloamAffix>& Then, const FLinearColor& Shade)
	{
		for (int32 i = 0; i < Then.Num() && Y + 30.f < R.Bottom - 20.f; ++i)
		{
			const bool bNew = !Before.IsValidIndex(i);
			const bool bMore = !bNew && Then[i].Value > Before[i].Value;
			const FString Name = G.StatWords(Then[i]);
			FString Old = TEXT("new");
			float NameRoom = Room;                                      // what the number at the right leaves it
			float OldWide = 0.f;
			if (bNew || bMore)
			{
				// Only the number of the old line: the name stands beside it.
				if (bMore)
				{
					const bool bPercent = GloamRulesInner::Affix(Then[i].Stat).bPercent;
					Old = bPercent ? FString::Printf(TEXT("was %.1f%%"), Before[i].Value * 100.f) : FString::Printf(TEXT("was %s"), *Short(Before[i].Value));
				}
				OldWide = FMath::Min(Room * 0.34f, G.Measure(Old, 17.f).X + 4.f);
				NameRoom = Room - 24.f - OldWide - 10.f;
			}
			const float High = G.Measure(Name, 14.f).X > NameRoom ? 50.f : 30.f;      // a long name gets two rows before it becomes hard to read
			G.Fit(FSlateRect(X, Y, X + NameRoom, Y + High), Name, 18.f, bNew ? Teal : Shade);
			if (bNew || bMore)
			{
				G.Fit(FSlateRect(X + Room - 24.f - OldWide, Y, X + Room - 24.f, Y + High), Old, 17.f, bNew ? Teal : InkDim, EGloamAlign::Right);
				GloamHeroParts::ChangeArrow(G, FVector2f(X + Room - 9.f, Y + High * 0.5f), 7.f, 1.f);
			}
			Y += High;
		}
	};
	Rows(GloamRules::BaseStats(View.Now), GloamRules::BaseStats(Item), Ink);
	Y += 6.f;
	Rows(GloamCraft::Lines(View.Now), GloamCraft::Lines(Item), Tone);
	for (const EGloamPower Power : { Item.Power, Item.LentPower })
	{
		if (GloamCraft::PowerShare(Item, Power) <= 0.f || Y + 130.f > R.Bottom) { continue; }
		Y += 8.f;
		G.Fit(Box(X, Y, Room, 30.f), GloamCraft::PowerTitle(Item, Power).ToString(), 20.f, Tone, EGloamAlign::Left, EGloamFace::Bold);
		Y += 30.f;
		Y += G.Para(X, Y, Room, GloamRules::PowerBlurb(Power).ToString(), 17.f, Ink, 5);
	}
	if (!Item.Set.IsNone() && Y + 260.f < R.Bottom)
	{
		Y += 8.f;
		Y += G.SetLines(X, Y, Room, Item, &Who);
		if (GloamCraft::SetCount(Item) > 1)
		{
			G.Fit(Box(X, Y, Room, 28.f), TEXT("Counts as two pieces"), 18.f, Tone);
			Y += 28.f;
		}
	}
	if (View.bCan && View.bCompares && Y + 96.f < R.Bottom)
	{
		Y += 10.f;
		G.Rule(X, Y, Room);
		Y += 10.f;
		G.Fit(Box(X, Y, Room, 26.f), TEXT("When you wear it"), 17.f, InkDim);
		Y += 28.f;
		const auto Verdict = [&](float At, const TCHAR* Name, float Change)
		{
			GloamHeroParts::ChangeArrow(G, FVector2f(At + 9.f, Y + 14.f), 8.f, Change);
			const FString Words = FMath::Abs(Change) < 0.0005f ? FString(Name) : FString(Name) + TEXT(" ") + GloamStyle::SignedPercent(Change, 1);
			G.Fit(FSlateRect(At + 24.f, Y, At + Room * 0.5f - 6.f, Y + 28.f), Words, 18.f, FMath::Abs(Change) < 0.0005f ? InkDim : Change > 0.f ? Teal : Worse);
		};
		Verdict(X, TEXT("Damage"), View.Damage);
		Verdict(X + Room * 0.5f, TEXT("Toughness"), View.Toughness);
	}
}

void UGloamCraftPage::Improve()
{
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	Refresh(*Who);
	if (!View.Now.IsValid()) { Deny(TEXT("Choose something first.")); return; }
	if (!GloamCraft::MayImprove(View.Now)) { Deny(TEXT("Only things that are Gilded or better can be improved.")); return; }
	if (!View.bCan) { Deny(TEXT("It cannot get any better.")); return; }
	if (Offers() > 0 && Choice == INDEX_NONE)
	{
		Deny(TEXT("Choose one of the three first."));
		SetFocus(GloamCraftPageLocal::ChoiceBase);
		return;
	}
	if (!View.bPays) { Deny(TEXT("Something is missing for that.")); return; }
	const int32 Where = Place;
	const int32 Pick = Choice;
	if (!Who->Change([Where, Pick](FGloamHeroSave& Save) { return GloamCraft::Improve(Save, Where, Pick); })) { Deny(); return; }
	Choice = INDEX_NONE;
	Fresh = 1.f;
	Refresh(*Who);
	const int32 Reached = View.Now.Step;
	Cue(Reached == GloamCraft::LineStep || Reached >= GloamCraft::TopStep ? EGloamCue::PickupStoried : EGloamCue::UiEquip);
	Say(GloamHeroParts::NameOf(View.Now), GloamRarityColour(View.Now.Rarity));
	GloamDeeds::Tell(Mode(), EGloamDeed::ItemImproved, Reached);
	if (FocusNow() >= GloamCraftPageLocal::ChoiceBase && FocusNow() < GloamCraftPageLocal::ChoiceBase + GloamCraft::ChoiceCount) { SetFocus(GloamCraftPageLocal::ImproveId); }
}

// ---------------------------------------------------------------- Making

void UGloamCraftPage::Settle(const UGloamHero& Who)
{
	using namespace GloamCraftPageLocal;
	const FGloamHeroSave& Save = Who.Data();
	if (Wish.Rarity == EGloamRarity::Matched)
	{
		const TArray<FName> Known = SetsFor(Save);
		if (Known.Num() == 0) { Wish.Rarity = EGloamRarity::Gilded; }
		else
		{
			Wish.Set = Known.Contains(Wish.Set) ? Wish.Set : Known[0];
			const TArray<FName> Pieces = PiecesFor(Save.HeroClass, Wish.Set);
			Wish.Base = Pieces.Contains(Wish.Base) ? Wish.Base : Pieces[0];
			return;
		}
	}
	if (Wish.Rarity != EGloamRarity::Gilded) { Wish.Rarity = EGloamRarity::Etched; }
	Wish.Set = NAME_None;
	const FGloamItemBase* Base = GloamRules::FindBase(Wish.Base);
	if (!Base || !Base->ForClass(Save.HeroClass))
	{
		const TArray<FName> Open = GloamCraft::BasesFor(Save.HeroClass, EGloamSlot::Weapon);
		Wish.Base = Open.Num() > 0 ? Open[0] : NAME_None;
	}
}

void UGloamCraftPage::Turn(int32 Row, int32 By)
{
	using namespace GloamCraftPageLocal;
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	const FGloamHeroSave& Save = Who->Data();
	const bool bSet = Wish.Rarity == EGloamRarity::Matched;
	switch (Row)
	{
	case RowKind:
	{
		TArray<EGloamRarity> Kinds = { EGloamRarity::Etched, EGloamRarity::Gilded };
		if (SetsFor(Save).Num() > 0) { Kinds.Add(EGloamRarity::Matched); }
		Wish.Rarity = After(Kinds, Wish.Rarity, By);
		break;
	}
	case RowSet:
		if (!bSet) { Deny(TEXT("Only a Matched thing belongs to a set.")); return; }
		Wish.Set = After(SetsFor(Save), Wish.Set, By);
		break;
	case RowSlot:
		if (bSet) { Wish.Base = After(PiecesFor(Save.HeroClass, Wish.Set), Wish.Base, By); }
		else
		{
			const TArray<FName> Open = GloamCraft::BasesFor(Save.HeroClass, After(SlotsFor(Save.HeroClass), WishSlot(), By));
			Wish.Base = Open.Num() > 0 ? Open[0] : Wish.Base;
		}
		break;
	case RowThing:
		Wish.Base = After(bSet ? PiecesFor(Save.HeroClass, Wish.Set) : GloamCraft::BasesFor(Save.HeroClass, WishSlot()), Wish.Base, By);
		break;
	case RowRegion: Wish.Region = After(PartsOf(GloamParts::EGroup::Region), Wish.Region, By); break;
	case RowFoe:    Wish.Foe = After(PartsOf(GloamParts::EGroup::Foe), Wish.Foe, By); break;
	default: return;
	}
	Settle(*Who);
	Made.Clear();
	Fresh = 0.f;
	Cue(EGloamCue::UiMove);
}

void UGloamCraftPage::RefreshPlan(const FGloamGui& G, const UGloamHero& Who)
{
	using namespace GloamCraftPageLocal;
	const FGloamHeroSave& Save = Who.Data();
	uint32 Stamp = HashCombine(StampOf(Save), HashCombine(GetTypeHash(Wish.Base), GetTypeHash(Wish.Set)));      // names are only told apart within this run
	Stamp = HashCombine(Stamp, (static_cast<uint32>(Wish.Rarity) << 16) | (static_cast<uint32>(Wish.Region) << 8) | static_cast<uint32>(Wish.Foe));
	int32 Empty = 0;
	for (const FGloamItem& Item : Save.Pack) { Empty += Item.IsValid() ? 0 : 1; }
	Stamp = HashCombine(Stamp, GetTypeHash(Empty)) | 1u;
	if (Stamp == Plan.Stamp) { return; }
	Plan = FPlan();
	Plan.Stamp = Stamp;
	FGloamItem& One = Plan.Sample;
	One.Base = Wish.Base;
	One.Rarity = Wish.Rarity;
	One.Set = Wish.Set;
	One.ItemLevel = GloamCraft::MadeLevel(Save);
	One.bSeen = true;
	Plan.Bill = GloamCraft::Price(Save, Wish);
	const EGloamStat Sure = GloamCraft::SureStat(Wish.Base, Wish.Region, Save.HeroClass);
	if (Sure != EGloamStat::Count)
	{
		FGloamAffix Low;
		Low.Stat = Sure;
		Low.Value = GloamRulesInner::AffixAt(Sure, One.ItemLevel, 0.f);
		FGloamAffix High = Low;
		High.Value = GloamRulesInner::AffixAt(Sure, One.ItemLevel, 1.f);
		Plan.Sure = G.StatWords(Low) + TEXT("\nup to ") + G.StatWords(High);
		One.Affixes.Add(High);                                  // so that it is not among the likely ones
	}
	const TArray<EGloamStat> Open = GloamRulesInner::OpenLines(One, Save.HeroClass);
	One.Affixes.Reset();
	for (const EGloamStat Stat : GloamCraft::LeansTo(Wish.Foe))
	{
		if (Open.Contains(Stat)) { Plan.Likely += (Plan.Likely.IsEmpty() ? FString() : FString(TEXT(", "))) + StatName(Stat, Save.HeroClass); }
	}
	FText Why;
	if (!GloamCraft::MayMake(Save, Wish, &Why)) { Plan.Why = Why.ToString(); }
}

void UGloamCraftPage::DrawMake(FGloamGui& G, const UGloamHero& Who)
{
	using namespace GloamCraftPageLocal;
	// Start one icon at a time while the player reads the recipe. Only warm the selected page.
	if (WarmedMaterials < GloamAtlasGrid::PerPage)
	{
		const int32 Page = GloamAtlasGrid::Page(MaterialIndex(Wish.Region));
		G.HasPicture(GloamParts::Icon(MaterialAt(Page * GloamAtlasGrid::PerPage + WarmedMaterials++)));
	}
	RefreshPlan(G, Who);
	const FGloamHeroSave& Save = Who.Data();
	const FGloamItemBase* Base = GloamRules::FindBase(Wish.Base);
	const FGloamSetInfo* Set = GloamRules::FindSet(Wish.Set);

	// The pattern, one row for each thing one decides.
	const auto Row = [&](int32 Which, const TCHAR* Name, const FString& Value, const FString& Under, FName Icon, const FLinearColor& Tone, bool bOpen)
	{
		const FSlateRect R = Box(GridX, GridY + Which * 100.f, 766.f, 90.f);
		const int32 Id = RowBase + Which;
		if (bOpen) { G.Hot(Id, R); }
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 12.f, CutTL | CutBR);
		G.Fit(FSlateRect(R.Left + 22.f, R.Top, R.Left + 170.f, R.Bottom), Name, 19.f, InkDim);
		const float ValueX = R.Left + 306.f;
		if (!Icon.IsNone() && G.HasPicture(Icon)) { G.Picture(Icon, FString(), Box(R.Left + 222.f, R.Top + 9.f, 72.f, 72.f), FLinearColor::White); }
		if (Under.IsEmpty()) { G.Fit(FSlateRect(ValueX, R.Top, R.Right - 56.f, R.Bottom), Value, 22.f, bOpen ? Tone : InkDim, EGloamAlign::Left, EGloamFace::Bold); }
		else
		{
			// A long second line takes two rows: nothing is cut off.
			const float Room = R.Right - 56.f - ValueX;
			const bool bTwo = G.Measure(Under, 17.f).X > Room;
			G.Fit(FSlateRect(ValueX, R.Top + (bTwo ? 4.f : 10.f), R.Right - 56.f, R.Top + (bTwo ? 40.f : 46.f)), Value, 22.f, bOpen ? Tone : InkDim, EGloamAlign::Left, EGloamFace::Bold);
			const TArray<FString> Rows = bTwo ? G.Wrap(Under, 16.f, Room) : TArray<FString>({ Under });
			for (int32 At = 0; At < FMath::Min(Rows.Num(), 2); ++At)
			{
				const float Up = bTwo ? R.Top + 40.f + 22.f * At : R.Top + 46.f;
				G.Fit(FSlateRect(ValueX, Up, R.Right - 56.f, Up + (bTwo ? 22.f : 30.f)), Rows[At], bTwo ? 16.f : 17.f, InkDim);
			}
		}
		if (bOpen)
		{
			for (const float Way : { -1.f, 1.f })
			{
				const FVector2f Mid(Way < 0.f ? R.Left + 196.f : R.Right - 30.f, R.Top + 45.f);
				const FVector2f Shape[] = { Mid + FVector2f(Way * 9.f, 0.f), Mid + FVector2f(Way * -6.f, 10.f), Mid + FVector2f(Way * -6.f, -10.f) };
				G.Poly(Shape, bLit ? Amber : BrassDim);
			}
		}
		if (bLit) { G.FocusFrame(R, 14.f); }
	};
	const auto Bag = [&](EGloamPart Part, const TCHAR* Does)
	{
		const int32 Have = GloamParts::Have(Save, Part);
		return Have > 0 ? FString::Printf(TEXT("%d in the bag, %s"), Have, Does) : FString::Printf(TEXT("None yet. %s"), *GloamParts::Where(Part).ToString());
	};
	const bool bSet = Wish.Rarity == EGloamRarity::Matched;
	Row(RowKind, TEXT("Quality"), GloamRules::RarityName(Wish.Rarity).ToString(), bSet ? TEXT("four lines and its set") : Wish.Rarity == EGloamRarity::Gilded ? TEXT("three or four lines") : TEXT("one or two lines"), NAME_None, GloamRarityColour(Wish.Rarity), true);
	Row(RowSet, TEXT("Set"), Set ? Set->Name.ToString() : FString(TEXT("none")), Set ? FString() : FString(TEXT("only for Matched things, once you have found a piece")), NAME_None, GloamRarityColour(EGloamRarity::Matched), bSet);
	Row(RowSlot, TEXT("Place"), GloamRules::SlotName(WishSlot()).ToString(), FString(), NAME_None, Ink, true);
	Row(RowThing, TEXT("Thing"), Base ? Base->Name.ToString() : FString(TEXT("nothing")), FString(), NAME_None, Ink, true);
	Row(RowRegion, TEXT("From below"), GloamParts::Name(Wish.Region).ToString(), Bag(Wish.Region, TEXT("decides one line")), GloamParts::Icon(Wish.Region), GloamParts::Colour(Wish.Region), true);
	Row(RowFoe, TEXT("From a foe"), GloamParts::Name(Wish.Foe).ToString(), Bag(Wish.Foe, TEXT("makes some lines likelier")), GloamParts::Icon(Wish.Foe), GloamParts::Colour(Wish.Foe), true);

	// What it will be, or what it has become.
	const FSlateRect Card(CardX, 128.f, CardX + CardWide, 992.f);
	if (Made.IsValid())
	{
		G.ItemCard(Card, Made, &Who, Who.CanWear(Made) ? GloamHeroScreens::SlotFor(Who, Made) : EGloamSlot::None);
		if (Fresh > 0.f) { G.Rect(Grow(Card, -6.f), WithAlpha(Teal, 0.10f * Fresh)); }
	}
	else
	{
		const FLinearColor Tone = GloamRarityColour(Wish.Rarity);
		G.Plate(Card, GloamStyle::Plate, WithAlpha(Tone, 0.8f), 18.f, CutTL | CutBR);
		const float X = Card.Left + 24.f;
		const float Room = CardWide - 48.f;
		G.ItemCell(0, Box(X, 148.f, 96.f, 96.f), Plan.Sample, FString());
		G.Fit(FSlateRect(X + 112.f, 150.f, X + Room, 194.f), Base ? Base->Name.ToString() : FString(TEXT("Nothing")), 25.f, Tone, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(X + 112.f, 196.f, X + Room, 236.f), FString::Printf(TEXT("%s, level %d"), *GloamRules::RarityName(Wish.Rarity).ToString(), Plan.Sample.ItemLevel), 18.f, InkDim);
		float Y = 260.f;
		G.Rule(X, Y, Room);
		Y += 12.f;
		for (const FGloamAffix& One : GloamRules::BaseStats(Plan.Sample))
		{
			G.Fit(Box(X, Y, Room, 28.f), G.StatWords(One), 18.f, Ink);
			Y += 28.f;
		}
		Y += 12.f;
		if (!Plan.Sure.IsEmpty())
		{
			G.Fit(Box(X, Y, Room, 28.f), TEXT("It will have"), 18.f, InkDim);
			Y += 30.f;
			Y += G.Para(X, Y, Room, Plan.Sure, 19.f, Tone, 2, EGloamFace::Bold) + 12.f;
		}
		if (!Plan.Likely.IsEmpty())
		{
			G.Fit(Box(X, Y, Room, 28.f), TEXT("Three times as likely as other lines"), 18.f, InkDim);
			Y += 30.f;
			Y += G.Para(X, Y, Room, Plan.Likely, 19.f, Tone, 3) + 14.f;
		}
		if (bSet) { G.SetLines(X, Y, Room, Plan.Sample, &Who); }
		else { G.Para(X, Y, Room, TEXT("The rest is left to chance. Things with a power of their own cannot be made, only found."), 17.f, InkDim, 4); }
	}

	// The bill.
	G.Plate(FSlateRect(SideX, 128.f, SideX + SideWide, 700.f), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
	G.Fit(Box(SideX + 26.f, 140.f, SideWide - 52.f, 38.f), TEXT("It costs"), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	DrawBill(G, Who, Plan.Bill, 190.f, 330.f);
	G.Para(SideX + 26.f, 348.f, SideWide - 52.f, FString::Printf(TEXT("It gets level %d: two above yours, but never deeper than you have been. What is made can be improved like anything else."), GloamCraft::MadeLevel(Save)), 18.f, Ink, 5);
	if (!Plan.Why.IsEmpty()) { G.Para(SideX + 26.f, 490.f, SideWide - 52.f, Plan.Why, 19.f, Coral, 3, EGloamFace::Bold); }
	G.Button(MakeId, Box(SideX + 26.f, 600.f, SideWide - 52.f, 78.f), TEXT("Hold to make it"), Plan.Why.IsEmpty(), FString(), HoldSeconds);

	TArray<FGloamPrompt> List;
	if (G.Focus == MakeId) { List.Add({ EGloamKey::Accept, TEXT("Make it (hold)"), 0.f, false }); }
	else { List.Add({ EGloamKey::Accept, TEXT("Next (or left and right)"), 0.f, false }); }
	List.Add({ EGloamKey::Mark, TEXT("Region materials") });
	List.Add({ EGloamKey::Act, TEXT("Make it (hold)"), HoldSeconds });
	List.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(List);
}

void UGloamCraftPage::Back()
{
	if (Material != INDEX_NONE) { CloseMaterials(false); }
	else { FGloamPage::Back(); }
}

void UGloamCraftPage::CloseMaterials(bool bUse)
{
	using namespace GloamCraftPageLocal;
	if (bUse && Wish.Region != MaterialAt(Material))
	{
		Wish.Region = MaterialAt(Material);
		Made.Clear();
		Fresh = 0.f;
	}
	if (Hero()) { TraceMaterial(bUse ? TEXT("choose") : TEXT("cancel"), Material, Hero()->Data()); }
	Material = INDEX_NONE;
	const bool bRestore = BeforeMaterials == MakeId || (BeforeMaterials >= RowBase && BeforeMaterials < RowBase + RowCount);
	if (Host) { Host->Turned(bUse || !bRestore ? RowBase + RowRegion : BeforeMaterials); }
	Cue(bUse ? EGloamCue::UiAccept : EGloamCue::PageRustle);
}

void UGloamCraftPage::DrawMaterials(FGloamGui& G, const UGloamHero& Who)
{
	using namespace GloamCraftPageLocal;
	const FGloamHeroSave& Save = Who.Data();
	const int32 PageNo = GloamAtlasGrid::Page(Material);
	const int32 First = PageNo * GloamAtlasGrid::PerPage;
	const int32 Need = MaterialNeed(Save, Wish);
	int32 Enough = 0;
	for (int32 I = 0; I < GloamAtlasGrid::Regions; ++I)
	{
		if (GloamParts::Have(Save, MaterialAt(I)) >= Need) { ++Enough; }
	}
	G.Heading(48.f, 40.f, FString::Printf(TEXT("Region materials     %d / %d"), PageNo + 1, GloamAtlasGrid::Pages));
	const float Browse = 660.f + G.Badge(660.f, 63.f, G.bPad ? TEXT("D-pad") : TEXT("Arrows")) + 12.f;
	G.Fit(FSlateRect(Browse, 38.f, 870.f, 88.f), TEXT("Browse"), 18.f, Ink);
	G.Disc(FVector2f(904.f, 63.f), 6.f, Teal);
	G.Fit(FSlateRect(922.f, 38.f, 1402.f, 88.f), FString::Printf(TEXT("Enough for %s   (%d needed)"),
		*GloamRules::RarityName(Wish.Rarity).ToString(), Need), 19.f, Ink);
	G.Fit(FSlateRect(1412.f, 38.f, 1872.f, 88.f), FString::Printf(TEXT("%d / %d stacks ready"), Enough,
		GloamAtlasGrid::Regions), 23.f, Amber, EGloamAlign::Right, EGloamFace::Bold);

	// Same order and turns as Orla's Atlas. A thin amber bar marks the ingredient in the current pattern.
	// The Mooring speaker and two lines of subtitles occupy the lower left, even over a menu.
	const FSlateRect Sheet(48.f, 112.f, 1236.f, 866.f);
	G.Plate(Sheet, GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
	const float Width = (Sheet.Right - Sheet.Left - 36.f) / GloamAtlasGrid::Across;
	const float Height = (Sheet.Bottom - Sheet.Top - 36.f) / GloamAtlasGrid::RowsPerPage;
	for (int32 I = First; I < First + GloamAtlasGrid::PerPage; ++I)
	{
		const EGloamPart Part = MaterialAt(I);
		const int32 Have = GloamParts::Have(Save, Part);
		const float X = Sheet.Left + 18.f + (I % GloamAtlasGrid::Across) * Width;
		const float Y = Sheet.Top + 18.f + ((I - First) / GloamAtlasGrid::Across) * Height;
		const FSlateRect R = Grow(Box(X, Y, Width, Height), -6.f);
		const bool bHere = I == Material;
		G.Hot(MaterialBase + I, R);
		G.Plate(R, bHere ? Lit : Raised, bHere ? Amber : BrassDim, 10.f, CutAll);
		if (Part == Wish.Region) { G.Rect(Box(X + Width * 0.25f, R.Bottom - 5.f, Width * 0.5f, 3.f), Amber); }
		MaterialPicture(G, Part, Box(X + 32.f, R.Top + 1.f, 71.f, 71.f), Have || bHere ? 1.f : 0.55f);
		G.Fit(Box(R.Right - 66.f, R.Top + 16.f, 58.f, 34.f), FString::FromInt(Have), 21.f,
			Have >= Need ? Teal : Have ? Ink : InkDim, EGloamAlign::Right, EGloamFace::Bold);
		if (Have >= Need) { G.Disc(FVector2f(R.Right - 21.f, R.Top + 66.f), 5.f, Teal); }
		G.Fit(FSlateRect(R.Left + 6.f, R.Top + 71.f, R.Right - 6.f, R.Bottom - 6.f),
			GloamParts::Name(Part).ToString(), 17.f, bHere ? Amber : Ink, EGloamAlign::Centre, EGloamFace::Bold);
		if (bHere) { G.FocusFrame(R); }
	}

	const EGloamPart Part = MaterialAt(Material);
	const int32 Have = GloamParts::Have(Save, Part);
	const EGloamBiome Region = static_cast<EGloamBiome>(Material);
	const FGloamItemBase* Base = GloamRules::FindBase(Wish.Base);
	const int32 Level = GloamCraft::MadeLevel(Save);
	const EGloamStat Sure = GloamCraft::SureStat(Wish.Base, Part, Save.HeroClass);
	constexpr float X = 1292.f;
	constexpr float Room = 548.f;
	G.Plate(FSlateRect(1260.f, Sheet.Top, 1872.f, Sheet.Bottom), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
	MaterialPicture(G, Part, Box(X, 141.f, 148.f, 148.f));
	G.Fit(Box(X + 165.f, 148.f, Room - 165.f, 48.f), GloamParts::Name(Part).ToString(), 27.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(X + 165.f, 199.f, Room - 165.f, 42.f), GloamRules::BiomeName(Region).ToString(), 22.f, Ink);
	G.Fit(Box(X + 165.f, 248.f, Room - 165.f, 35.f), FString::Printf(TEXT("Region %02d     %s"), Material + 1,
		GloamAtlas::Cleared(Save.Below.Seals(), Region) ? TEXT("Seal collected") : TEXT("Seal missing")), 18.f, InkDim);
	G.Rule(X, 308.f, Room);
	G.Fit(Box(X, 328.f, Room, 42.f), FString::Printf(TEXT("%d in your bag      %d required"), Have, Need),
		23.f, Have >= Need ? Teal : Ink, EGloamAlign::Left, EGloamFace::Bold);
	const FString State = Have < Need ? FString::Printf(TEXT("Gather %d more to use this material."), Need - Have)
		: FString::Printf(TEXT("After one craft, %d will remain."), Have - Need);
	G.Fit(Box(X, 372.f, Room, 38.f), State, 19.f, Have < Need ? Coral : Ink);
	G.Rule(X, 431.f, Room);
	G.Fit(Box(X, 450.f, Room, 42.f), Base ? Base->Name.ToString() : FString(TEXT("Pattern")), 24.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(X, 492.f, Room, 38.f), FString::Printf(TEXT("%s   /   Level %d   /   Guaranteed stat"),
		*GloamRules::RarityName(Wish.Rarity).ToString(), Level), 19.f, Brass);
	if (Sure != EGloamStat::Count)
	{
		FGloamAffix Low;
		Low.Stat = Sure;
		Low.Value = GloamRulesInner::AffixAt(Sure, Level, 0.f);
		FGloamAffix High = Low;
		High.Value = GloamRulesInner::AffixAt(Sure, Level, 1.f);
		G.Fit(Box(X, 548.f, Room, 42.f), G.StatWords(Low), 24.f, Teal, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(Box(X, 594.f, Room, 42.f), FString(TEXT("up to ")) + G.StatWords(High), 22.f, Ink);
	}
	else { G.Fit(Box(X, 548.f, Room, 42.f), TEXT("No fixed stat for this item."), 22.f, Ink); }
	G.Rule(X, 661.f, Room);
	G.Fit(Box(X, 680.f, Room, 38.f), TEXT("Where to find it"), 22.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
	G.Para(X, 730.f, Room, GloamParts::Where(Part).ToString(), 19.f, Ink, 3);
	// Leave the rightmost 596 pixels to a long weather or reward notification.
	G.Plate(FSlateRect(840.f, 884.f, 1296.f, 992.f), GloamStyle::Plate, BrassDim, 14.f, CutTL | CutBR);
	MaterialPicture(G, Wish.Region, Box(854.f, 896.f, 84.f, 84.f));
	G.Fit(Box(951.f, 894.f, 327.f, 40.f), FString(TEXT("Pattern    ")) + GloamParts::Name(Wish.Region).ToString(),
		19.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(951.f, 937.f, 327.f, 40.f), TEXT("Preview uses no materials."), 17.f, Ink);
	G.Prompts({ { EGloamKey::Accept, TEXT("Use in pattern"), 0.f, false }, { EGloamKey::Prev, TEXT("Previous ready") },
		{ EGloamKey::Next, TEXT("Next ready") }, { EGloamKey::Mark, TEXT("Turn page") }, { EGloamKey::Back, TEXT("Cancel") } });
}

void UGloamCraftPage::Make()
{
	using namespace GloamCraftPageLocal;
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	FText Why;
	if (!GloamCraft::MayMake(Who->Data(), Wish, &Why)) { Deny(Why.ToString()); return; }
	FGloamItem Fruit;
	Who->Change([&Fruit](FGloamHeroSave& Save)
	{
		Fruit = GloamCraft::Make(Save, Wish);
		return Fruit.IsValid();
	});
	if (!Fruit.IsValid()) { Deny(); return; }
	Made = Fruit;
	Fresh = 1.f;
	Cue(GloamFindSounds::LandCue(Made.Rarity));
	Say(GloamHeroParts::NameOf(Made), GloamRarityColour(Made.Rarity));
}

TSharedPtr<FGloamPage> MakeGloamCraftPage() { return MakeShared<UGloamCraftPage>(); }

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMaterialShelfTest, "Gloamdelve.Atlas.MaterialShelf",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamMaterialShelfTest::RunTest(const FString& Parameters)
{
	using namespace GloamCraftPageLocal;
	FGloamHeroSave Save;
	GloamCraft::FPattern Recipe;
	constexpr int32 Last = GloamAtlasGrid::Regions - 1;
	for (int32 I = 0; I <= Last; ++I)
	{
		const EGloamPart Part = MaterialAt(I);
		if (GloamParts::GroupOf(Part) != GloamParts::EGroup::Region || MaterialIndex(Part) != I)
		{
			AddError(FString::Printf(TEXT("Material missing from cell %d"), I + 1));
			return false;
		}
	}
	TestTrue(TEXT("Empty bag has no ready choice"), NextStock(Save, Last, 1, 4) == INDEX_NONE && NextStock(Save, 0, -1, 4) == INDEX_NONE);
	for (const EGloamRarity Quality : { EGloamRarity::Etched, EGloamRarity::Gilded, EGloamRarity::Matched })
	{
		Recipe.Rarity = Quality;
		Recipe.Region = MaterialAt(64);
		const int32 Need = MaterialNeed(Save, Recipe);
		TestEqual(TEXT("The picker uses the actual price"), Need, Quality == EGloamRarity::Etched ? 4 : Quality == EGloamRarity::Gilded ? 8 : 14);
		Save.Parts.Reset();
		GloamParts::Add(Save, MaterialAt(63), Need - 1);
		GloamParts::Add(Save, MaterialAt(64), Need);
		TestTrue(TEXT("Only one ready stack, across the word boundary"), NextStock(Save, 0, 1, Need) == 64 && NextStock(Save, 64, -1, Need) == 64);
		GloamParts::Add(Save, MaterialAt(0), Need);
		GloamParts::Add(Save, MaterialAt(Last), Need + 3);
		TestTrue(TEXT("Both shoulders wrap"), NextStock(Save, Last, 1, Need) == 0 && NextStock(Save, 0, -1, Need) == Last);
		TestTrue(TEXT("Ready selection skips short stacks both ways"), NextStock(Save, 0, 1, Need) == 64 && NextStock(Save, Last, -1, Need) == 64);
		TestTrue(TEXT("Preview and jumps spend nothing"), GloamParts::Have(Save, MaterialAt(64)) == Need && GloamParts::Have(Save, MaterialAt(Last)) == Need + 3);
	}
	return true;
}
#endif

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamCraftPageLocal
{
	UGloamHero* HeroFor(UWorld* World, const TCHAR* Command)
	{
		UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		if (!Who) { UE_LOG(LogGloam, Warning, TEXT("%s: start a delve first"), Command); }
		return Who;
	}

	// 0 to 8: worn, by place from the weapon on; "p3" the third cell of the satchel, "p1" the first.
	int32 PlaceFrom(const TArray<FString>& Args, int32 At)
	{
		if (!Args.IsValidIndex(At)) { return GloamCraft::WornPlace(EGloamSlot::Weapon); }
		return Args[At].StartsWith(TEXT("p")) ? FMath::Max(FCString::Atoi(*Args[At].Mid(1)) - 1, 0) : GloamCraft::WornPlace(EGloamSlot::Weapon) + FMath::Clamp(FCString::Atoi(*Args[At]), 0, 8);
	}

	FAutoConsoleCommandWithWorldAndArgs ShowCommand(TEXT("Gloam.Craft.Show"), TEXT("Gloam.Craft.Show [bench|make|improve]: opens that tab of the bench."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGloamUi* Screens = UGloamUi::Get(World);
			if (!Screens || !HeroFor(World, TEXT("Gloam.Craft.Show"))) { return; }
			const FString Which = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("improve"));
			const ETab Tab = Which == TEXT("bench") ? ETab::Bench : Which == TEXT("make") ? ETab::Make : ETab::Improve;
			Screens->CloseScreen();                             // a page that is open already would not look at the tab again
			GloamCraftPages::Open(Screens, Tab);
		}));

	FAutoConsoleCommandWithWorldAndArgs PartsCommand(TEXT("Gloam.Craft.Parts"), TEXT("Gloam.Craft.Parts [count] [filings]: so many of every part and so many filings, for trying the bench."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGloamHero* Who = HeroFor(World, TEXT("Gloam.Craft.Parts"));
			if (!Who) { return; }
			const int32 Count = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 0, GloamParts::Most) : 200;
			const int32 Filings = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 0, 100000000) : 100000;
			Who->Change([Count, Filings](FGloamHeroSave& Save)
			{
				for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
				{
					GloamParts::Add(Save, static_cast<EGloamPart>(Index), Count - GloamParts::Have(Save, static_cast<EGloamPart>(Index)));
				}
				Save.Filings = Filings;
				return true;
			});
		}));

	FAutoConsoleCommandWithWorldAndArgs MakeCommand(TEXT("Gloam.Craft.Make"), TEXT("Gloam.Craft.Make [etched|gilded|<set id>] [place 1-8] [region part] [foe part]: makes one, as at the bench, and pays for it."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGloamHero* Who = HeroFor(World, TEXT("Gloam.Craft.Make"));
			if (!Who) { return; }
			const EGloamHeroClass Class = Who->HeroClass();
			GloamCraft::FPattern Pattern;
			const FString Kind = Args.Num() > 0 ? Args[0] : FString(TEXT("gilded"));
			const FName Set(*Kind);
			const EGloamSlot Slot = static_cast<EGloamSlot>(FMath::Clamp(Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 1, 1, 8));
			TArray<FName> Open = GloamCraft::BasesFor(Class, Slot);
			Pattern.Rarity = Kind.Equals(TEXT("etched"), ESearchCase::IgnoreCase) ? EGloamRarity::Etched : EGloamRarity::Gilded;
			if (GloamRules::FindSet(Set))
			{
				Pattern.Rarity = EGloamRarity::Matched;
				Pattern.Set = Set;
				Open = PiecesFor(Class, Set);
				Who->Change([Set](FGloamHeroSave& Save)         // as if a piece had been found
				{
					FGloamItem Seen;
					Seen.Base = GloamRules::FindSet(Set)->Pieces[0];
					Seen.Rarity = EGloamRarity::Matched;
					Seen.Set = Set;
					GloamCraft::NoteSet(Save, Seen);
					return true;
				});
			}
			Pattern.Base = Open.Num() > 0 ? Open[0] : NAME_None;
			const auto PartNamed = [&Args](int32 At, EGloamPart Else)
			{
				const int64 Value = Args.IsValidIndex(At) ? StaticEnum<EGloamPart>()->GetValueByNameString(Args[At]) : INDEX_NONE;
				return Value > 0 && Value < GloamCount<EGloamPart>() ? static_cast<EGloamPart>(Value) : Else;
			};
			Pattern.Region = PartNamed(2, EGloamPart::HallBrass);
			Pattern.Foe = PartNamed(3, EGloamPart::BoarTusk);
			FText Why;
			if (!GloamCraft::MayMake(Who->Data(), Pattern, &Why)) { UE_LOG(LogGloam, Warning, TEXT("Gloam.Craft.Make: %s"), *Why.ToString()); return; }
			Who->Change([&Pattern](FGloamHeroSave& Save)
			{
				const FGloamItem Fruit = GloamCraft::Make(Save, Pattern);
				UE_LOG(LogGloam, Display, TEXT("Gloam.Craft.Make: %s, level %d, %d lines"), *Fruit.Name, Fruit.ItemLevel, Fruit.Affixes.Num());
				return Fruit.IsValid();
			});
		}));

	FAutoConsoleCommandWithWorldAndArgs ImproveCommand(TEXT("Gloam.Craft.Improve"), TEXT("Gloam.Craft.Improve [place 0-8, or p1 for the first cell of the satchel] [steps] [choice 1-3]: improves it, as at the bench, and pays for it."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGloamHero* Who = HeroFor(World, TEXT("Gloam.Craft.Improve"));
			if (!Who) { return; }
			const int32 Where = PlaceFrom(Args, 0);
			const int32 Steps = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, GloamCraft::TopStep) : 1;
			const int32 Pick = Args.Num() > 2 ? FMath::Clamp(FCString::Atoi(*Args[2]) - 1, 0, GloamCraft::ChoiceCount - 1) : 0;
			for (int32 Index = 0; Index < Steps; ++Index)
			{
				if (!Who->Change([Where, Pick](FGloamHeroSave& Save) { return GloamCraft::Improve(Save, Where, Pick); }))
				{
					UE_LOG(LogGloam, Warning, TEXT("Gloam.Craft.Improve: not possible, or something is missing for it"));
					break;
				}
			}
			if (const FGloamItem* Item = GloamCraft::ItemAt(Who->Data(), Where)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Craft.Improve: %s, step %d, worth %.1f"), *Item->Name, Item->Step, GloamCraft::Worth(*Item)); }
		}));

	FAutoConsoleCommandWithWorldAndArgs FindSetCommand(TEXT("Gloam.Craft.Sets"), TEXT("Gloam.Craft.Sets: the hero knows every set of the class, and the log names them."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGloamHero* Who = HeroFor(World, TEXT("Gloam.Craft.Sets"));
			if (!Who) { return; }
			Who->Change([](FGloamHeroSave& Save)
			{
				for (const FGloamSetInfo& Row : GloamRules::Sets())
				{
					if ((Row.ClassMask & GloamRulesInner::ClassBit(Save.HeroClass)) == 0 || Row.Pieces.Num() == 0) { continue; }
					FGloamItem Seen;
					Seen.Base = Row.Pieces[0];
					Seen.Rarity = EGloamRarity::Matched;
					Seen.Set = Row.Id;
					GloamCraft::NoteSet(Save, Seen);
					UE_LOG(LogGloam, Display, TEXT("Gloam.Craft.Sets: %s"), *Row.Id.ToString());
				}
				return true;
			});
		}));
}
#endif
