#include "Ui/GloamHeroSearch.h"
#include "Ui/GloamHeroFinder.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamElementMark.h"
#include "Ui/GloamMenus.h"
#include "Ui/GloamHeroPreview.h"
#include "GloamRules.h"
#include "GloamController.h"
#include "Gloamdelve.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Rules/GloamArsenal.h"

bool FGloamHeroSearch::Open(int32 SelectedClass)
{
	Original = SelectedClass;
	const auto Which = static_cast<EGloamHeroClass>(SelectedClass);
	const EGloamSpell Basic = GloamRules::Class(Which).Spells[0];
	// On first visit show the current hero and peers who can use its element.
	// Reopening after following a recommendation keeps the selected filter.
	const int32 Start = List.Contains(Which) ? Group : GloamIndex(GloamRules::Spell(Basic).Element);
	bOpen = SetGroup(Start, SelectedClass);
	return bOpen;
}

bool FGloamHeroSearch::SetGroup(int32 Value, int32 Keep)
{
	const int32 Total = GloamHeroFinder::CategoryCount();
	if (Total <= 0) { return false; }
	const int32 Next = (Value % Total + Total) % Total;
	auto Found = GloamHeroFinder::Matches(Next);
	if (Found.IsEmpty()) { return false; }
	Group = Next;
	List = MoveTemp(Found);
	Index = Keep >= 0 ? FMath::Max(0, List.IndexOfByKey(static_cast<EGloamHeroClass>(Keep))) : 0;
	return true;
}

void FGloamHeroSearch::Move(int32 Step)
{
	if (!List.IsEmpty()) { Index = ((Index + Step) % List.Num() + List.Num()) % List.Num(); }
}

void FGloamHeroSearch::Page(int32 By)
{
	if (List.Num() <= PerPage) { Move(By); return; }
	const int32 Pages = FMath::DivideAndRoundUp(List.Num(), PerPage);
	const int32 Next = (Index / PerPage + By + Pages) % Pages;
	Index = FMath::Min(Next * PerPage + Index % PerPage, List.Num() - 1);
}

void FGloamHeroSearch::Random()
{
	if (List.Num() > 1) { Move(FMath::RandRange(1, List.Num() - 1)); }
}

void FGloamHeroSearch::Trace(const TCHAR* What) const
{
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("GloamTracePreview")))
	{
		UE_LOG(LogGloam, Display, TEXT("FINDHERO %s filter %d/%d result %d/%d hero %d original %d"), What,
			Group + 1, GloamHeroFinder::CategoryCount(), Index + 1, List.Num(), Selected(), Original);
	}
#endif
}

void FGloamHeroSearch::Draw(FGloamGui& G, const TCHAR* Style, const TCHAR* Gauge) const
{
	using namespace GloamStyle;
	if (!List.IsValidIndex(Index)) { return; }
	const EGloamHeroClass Which = List[Index];
	const FGloamClassInfo& Kind = GloamRules::Class(Which);
	const FLinearColor Tint = FMath::Lerp(Kind.GaugeColour, Ink, .42f);
	GloamMenus::Backdrop(G, FVector2f(1480.f, 490.f), .25f);
	G.Heading(78.f, 32.f, TEXT("Find a hero"), 36.f);
	G.Fit(Box(487.f, 35.f, 1345.f, 56.f), GloamHeroFinder::Detail(Group), 22.f, Ink, EGloamAlign::Right);
	G.Rule(84.f, 110.f, 1752.f);

	auto Action = [&](int32 Id, const FSlateRect& Rect, const FString& Word, bool bAccent)
	{
		const bool bOver = G.Hovered == Id;
		G.Hot(Id, Rect, 0.f, true);
		G.Plate(Rect, bOver ? Lit : Raised, bOver || bAccent ? Brass : BrassDim, 10.f, CutTL | CutBR);
		G.Fit(FSlateRect(Rect.Left + 10.f, Rect.Top, Rect.Right - 10.f, Rect.Bottom), Word, 20.f, bOver || bAccent ? Amber : Ink,
			EGloamAlign::Centre, EGloamFace::Bold);
	};
	constexpr int32 VisibleFilters = 11;
	const int32 Count = GloamHeroFinder::CategoryCount();
	const int32 Start = FMath::Clamp(Group - VisibleFilters / 2, 0, FMath::Max(0, Count - VisibleFilters));
	G.Plate(Box(78.f, 138.f, 342.f, 830.f), WithAlpha(GloamStyle::Plate,.94f), BrassDim, 16.f, CutTL | CutBR);
	G.Fit(Box(101.f, 164.f, 293.f, 36.f), TEXT("Filter"), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(101.f, 203.f, 293.f, 31.f), TEXT("Left / right to change"), 18.f, InkDim);
	for (int32 I = Start; I < FMath::Min(Count, Start + VisibleFilters); ++I)
	{
		const int32 Id = FilterBase + I;
		const float Y = 252.f + (I-Start)*55.f;
		const FSlateRect Rect = Box(94.f, Y, 310.f, 50.f);
		const bool bHere = I == Group, bOver = Id == G.Hovered;
		G.Hot(Id, Rect, 0.f, true);
		if (bHere || bOver) { G.Plate(Rect, bHere ? Lit : Raised, bHere ? Brass : BrassDim, 10.f, CutTL | CutBR); }
		if (bHere) { G.Rect(Box(95.f, Y + 9.f, 4.f, 32.f), Amber); }
		const bool bElement = I < GloamCount<EGloamElement>();
		if (bElement)
		{
			const auto Element = static_cast<EGloamElement>(I);
			GloamHeroParts::ElementMark(G, Element, FVector2f(129.f, Y+25.f), FMath::Lerp(GloamElementColour(Element), Ink, .22f));
		}
		const float Pad = bElement ? 51.f : 0.f;
		G.Fit(Box(113.f+Pad, Y, 273.f-Pad, 50.f), GloamHeroFinder::Label(I), 21.f, bHere ? Amber : Ink, EGloamAlign::Left,
			bHere ? EGloamFace::Bold : EGloamFace::Body);
	}
	Action(FilterPrev, Box(96.f, 890.f, 70.f, 55.f), TEXT("<"), false);
	Action(FilterNext, Box(332.f, 890.f, 70.f, 55.f), TEXT(">"), false);
	G.Fit(Box(172.f, 890.f, 154.f, 55.f), FString::Printf(TEXT("%d of %d"), Group+1, Count), 20.f, Ink, EGloamAlign::Centre);

	const int32 First = Index / PerPage * PerPage;
	const int32 Last = FMath::Min(First + PerPage, List.Num());
	G.Fit(Box(450.f, 144.f, 351.f, 52.f), GloamHeroFinder::Label(Group), 26.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(801.f, 145.f, 216.f, 50.f), FString::Printf(TEXT("%d - %d of %d"), First+1, Last, List.Num()), 19.f, InkDim, EGloamAlign::Right);
	for (int32 I = First; I < Last; ++I)
	{
		const int32 Id = RowBase + I;
		const bool bHere = I == Index, bOver = G.Hovered == Id;
		const float Y = 213.f + 109.f*(I-First);
		const FSlateRect Rect = Box(443.f, Y, 582.f, 99.f);
		G.Hot(Id, Rect);
		G.Plate(Rect, bHere || bOver ? Lit : Raised, bHere ? Brass : BrassDim, 14.f, CutTL | CutBR);
		G.Picture(GloamMenus::PortraitName(List[I]), GloamClassText::Word(List[I]), Box(455.f,Y+5.f,89.f,89.f), Brass, bHere ? 1.f : .78f);
		G.Fit(Box(560.f, Y + 10.f, 444.f, 39.f), GloamClassText::Word(List[I]), 24.f, bHere ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(Box(560.f, Y + 50.f, 444.f, 35.f), GloamHeroFinder::Reason(Group, List[I]), 18.f, bHere ? Ink : InkDim);
		if (bHere) { G.FocusFrame(Rect, 14.f); }
	}

	G.Plate(Box(1047.f, 138.f, 795.f, 830.f), WithAlpha(GloamStyle::Plate,.96f), BrassDim, 16.f, CutTL | CutBR);
	for (int32 I = 4; I > 0; --I) { G.Disc(FVector2f(1198.f,293.f), 31.f*I, WithAlpha(Kind.GaugeColour,.046f)); }
	G.Picture(GloamMenus::PortraitName(Which), GloamClassText::Word(Which), Box(1070.f,160.f,257.f,260.f), Brass);
	G.Fit(Box(1340.f, 167.f, 465.f, 54.f), GloamClassText::Word(Which), 32.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(1341.f, 227.f, 462.f, 37.f), Style, 21.f, Ink);
	G.Fit(Box(1341.f, 274.f, 462.f, 36.f), Kind.GaugeName.ToString(), 21.f, Tint, EGloamAlign::Left, EGloamFace::Bold);
	G.ParaIn(Box(1341.f, 318.f, 464.f, 85.f), Gauge, 19.f, InkDim);
	G.Rule(1080.f, 424.f, 729.f);
	const auto* Weapon = GloamRules::FindBase(Kind.StartWeapon);
	const FString WeaponName = Weapon ? Weapon->Name.ToString() : Kind.StartWeapon.ToString();
	const FName Own(*(TEXT("T_Item_") + Kind.StartWeapon.ToString()));
	const FName Icon = G.HasPicture(Own) ? Own : FName(*(TEXT("T_Item_") + GloamArsenal::IconBase(Kind.StartWeapon).ToString()));
	G.Picture(Icon, WeaponName, Box(1073.f, 437.f, 94.f, 94.f), Brass);
	G.Fit(Box(1180.f, 447.f, 563.f, 30.f), TEXT("Starting weapon"), 18.f, InkDim);
	G.Fit(Box(1180.f, 481.f, 590.f, 40.f), WeaponName, 23.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Rule(1080.f, 545.f, 729.f);
	for (int32 I = 0; I < GloamConst::ClassSpellCount; ++I)
	{
		const EGloamSpell Skill = Kind.Spells[I];
		const auto& Info = GloamRules::Spell(Skill);
		const float X = 1077.f + 374.f*(I%2), Y = 559.f + (I/2)*78.f;
		const FSlateRect Rect = Box(X, Y, 361.f, 74.f);
		const int32 Id = GloamHeroPreview::SkillBase+I;
		G.Hot(Id, Rect, 0.f, true);
		const FLinearColor Shade = FMath::Lerp(GloamElementColour(Info.Element), Ink, .22f);
		const bool bMatches = Group == GloamIndex(Info.Element);
		if (G.Hovered == Id || bMatches)
		{
			G.Plate(Rect, bMatches ? WithAlpha(Shade,.115f) : Raised, G.Hovered == Id ? Brass : WithAlpha(Shade,.54f), 10.f);
			if (bMatches) { G.Rect(Box(X, Y+10.f, 4.f, 54.f), Shade); }
		}
		G.Fit(Box(X + 198.f, Y+2.f, 149.f, 28.f), GloamHeroParts::ElementName(Info.Element), 16.f, Shade, EGloamAlign::Right, EGloamFace::Bold);
		const bool bStart = I <= GloamConst::SpellButtons;
		G.SpellPicture(Skill, Box(X+2.f,Y+4.f,66.f,66.f), bStart ? 1.f : .66f);
		if (bStart)
		{
			const EGloamInput Binding = I == 0 ? EGloamInput::Basic : static_cast<EGloamInput>(GloamIndex(EGloamInput::Spell1) + I - 1);
			G.Badge(X+78.f,Y+17.f,AGloamController::ButtonLabel(Binding, G.bPad).ToString(),15.f,true);
		}
		else { G.Fit(Box(X+78.f,Y,268.f,30.f),FString::Printf(TEXT("Level %d"),Info.UnlockLevel),17.f, Brass); }
		G.Fit(Box(X+78.f,Y+30.f,269.f,37.f),Info.Name.ToString(),20.f,bStart ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
	}
	Action(Preview, Box(1077.f, 890.f, 355.f, 55.f), TEXT("Hero preview"), false);
	Action(Choose, Box(1451.f, 890.f, 355.f, 55.f), TEXT("Show on roster"), true);
	TArray<FGloamPrompt> Keys = { { EGloamKey::Accept, TEXT("Show on roster") }, { EGloamKey::Mark, TEXT("Preview") } };
	if (List.Num() > 1) { Keys.Add({EGloamKey::Act, TEXT("Surprise me")}); }
	if (List.Num() > PerPage)
	{
		Keys.Add({EGloamKey::Prev, TEXT("Previous page")});
		Keys.Add({EGloamKey::Next, TEXT("Next page")});
	}
	Keys.Add({EGloamKey::Back, TEXT("Cancel")});
	G.Prompts(Keys, 78.f);
}
