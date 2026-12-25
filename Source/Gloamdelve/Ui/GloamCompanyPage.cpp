#include "Ui/GloamCompanyPage.h"

#include "Foes/GloamCompanion.h"
#include "Foes/GloamCompanionKeeper.h"
#include "Foes/GloamCompanyKeeper.h"
#include "Foes/GloamYoungBody.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "Rules/GloamManner.h"
#include "Rules/GloamTrust.h"
#include "Rules/GloamYoung.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"

namespace GloamCompanyPageLocal
{
	constexpr int32 Faces = GloamCount<EGloamCompanion>() - 1;
	constexpr float Left0 = 48.f;
	constexpr float LeftWide = 320.f;
	constexpr float Right0 = 400.f;
	constexpr float RightEnd = 1872.f;
	constexpr float Top = 176.f;
	constexpr float Bottom = 984.f;
	constexpr float HoldToEnd = 1.2f;                               // seconds: it cannot be taken back
	constexpr float HoldToLetGo = 1.5f;

	EGloamCompanion InRow(int32 Index) { return static_cast<EGloamCompanion>(1 + FMath::Clamp(Index, 0, Faces - 1)); }
	FString Short(EGloamCompanion Who) { return GloamCompanions::Row(Who).Short.ToString(); }

	FString Share(const GloamJobs::FOdds& Odds) { return FString::Printf(TEXT("as promised %d in 100, more %d, trouble %d"), Odds.Good, Odds.More, Odds.Trouble); }

	FString TagWords(uint32 Tags)
	{
		TArray<FString> All;
		for (uint32 Bit = 1; Bit <= GloamJobs::Talk; Bit <<= 1) { if ((Tags & Bit) != 0) { All.Add(GloamJobs::TagName(Bit).ToString()); } }
		return FString::Join(All, TEXT(", "));
	}
}

// ---------------------------------------------------------------- Coming and going

UGloamCompanyKeeper* UGloamCompanyPage::Keeper() const { return UGloamCompanyKeeper::Get(Host); }

void UGloamCompanyPage::Opened()
{
	using namespace GloamCompanyPageLocal;
	GloamYoungBody::Refresh(Host);
	const UGloamHero* Me = Hero();
	EGloamCompanion Wanted = UGloamCompanionKeeper::LookingAt();
	if (Me && !GloamCompanions::Known(Me->Data(), Wanted))
	{
		Wanted = Me->Data().With;
		for (int32 Index = 0; Index < Faces && !GloamCompanions::Known(Me->Data(), Wanted); ++Index) { Wanted = InRow(Index); }
	}
	Shown = GloamCompanions::IsReal(Wanted) ? Wanted : EGloamCompanion::Wenna;
	Leaf = Wanted == EGloamCompanion::Young ? ELeaf::Young : ELeaf::Trust;
	PairWith = 0;
	Offer = INDEX_NONE;
	YoungShown = 0;
	if (Me)
	{
		const FGloamCompany& Company = Me->Data().Company;
		YoungShown = GloamYoung::Find(Me->Data(), Company.YoungAlong) ? Company.YoungAlong : Company.Young.Num() > 0 ? Company.Young[0].Id : 0;
	}
	ReadJobs();
}

void UGloamCompanyPage::Closing() { UGloamCompanionKeeper::LookingAt() = Leaf == ELeaf::Young ? EGloamCompanion::None : Shown; }

void UGloamCompanyPage::ReadJobs()
{
	Who.Reset();
	if (const UGloamHero* Me = Hero()) { Who = GloamJobs::All(Me->Data()); }
}

int32 UGloamCompanyPage::FirstFocus() const
{
	switch (Leaf)
	{
	case ELeaf::Young:
	{
		const UGloamHero* Me = Hero();
		const int32 Id = YoungShown;
		const int32 At = Me ? Me->Data().Company.Young.IndexOfByPredicate([Id](const FGloamYoungOne& Each) { return Each.Id == Id; }) : INDEX_NONE;
		return YoungBase + FMath::Max(At, 0);
	}
	case ELeaf::Jobs:
	{
		const UGloamHero* Me = Hero();
		if (Me && Me->Data().Company.Jobs.ContainsByPredicate([](const FGloamJobRun& Each) { return GloamJobs::IsBack(Each); }))
		{
			return JobBase + Me->Data().Company.Jobs.IndexOfByPredicate([](const FGloamJobRun& Each) { return GloamJobs::IsBack(Each); });
		}
		return OfferBase;
	}
	default: return FaceBase + GloamIndex(Shown) - 1;
	}
}

void UGloamCompanyPage::Turn(ELeaf To)
{
	if (To == Leaf) { return; }
	Leaf = To;
	PairWith = 0;
	Offer = INDEX_NONE;
	ReadJobs();
	Cue(EGloamCue::PageRustle);
	if (Host) { Host->Turned(FirstFocus()); }
}

// ---------------------------------------------------------------- Presses

void UGloamCompanyPage::Focused(int32 Id, bool bByPad)
{
	using namespace GloamCompanyPageLocal;
	if (Leaf == ELeaf::Trust && Id >= FaceBase && Id < FaceBase + Faces) { Shown = InRow(Id - FaceBase); }
	const UGloamHero* Me = Hero();
	if (Leaf == ELeaf::Young && PairWith == 0 && Me && Me->Data().Company.Young.IsValidIndex(Id - YoungBase)) { YoungShown = Me->Data().Company.Young[Id - YoungBase].Id; }
}

void UGloamCompanyPage::Accept(int32 Id, bool bByPad)
{
	using namespace GloamCompanyPageLocal;
	const UGloamHero* Me = Hero();
	UGloamCompanyKeeper* Mine = Keeper();
	if (Id >= GloamHotId::TabBase && Id < GloamHotId::TabBase + static_cast<int32>(ELeaf::Count)) { Turn(static_cast<ELeaf>(Id - GloamHotId::TabBase)); return; }
	if (!Me || !Mine) { Deny(); return; }
	const FGloamHeroSave& Save = Me->Data();
	FText Why;
	if (Leaf == ELeaf::Trust)
	{
		if (Id >= FaceBase && Id < FaceBase + Faces) { Shown = InRow(Id - FaceBase); return; }
		if (Id >= MannerBase && Id < MannerBase + GloamCount<EGloamManner>())
		{
			const EGloamManner Wanted = static_cast<EGloamManner>(Id - MannerBase);
			if (!Mine->Order(Shown, Wanted)) { Deny(TEXT("They are not here to be asked")); return; }
			Cue(EGloamCue::UiEquip);
			Say(Short(Shown) + TEXT(": ") + GloamManner::Answer(Wanted, GloamIndex(Shown) - 1).ToString(), GloamStyle::Amber);
			return;
		}
		if (Id == ListenId)
		{
			if (Mine->Tell(Shown)) { Cue(EGloamCue::PageRustle); }
			else { Deny(FString::Printf(TEXT("%s will speak of it from %.0f trust on"), *Short(Shown), GloamTrust::SecretAt)); }
			return;
		}
		if (Id >= EndBase && Id < EndBase + 2)
		{
			const int32 Which = Id - EndBase;
			if (!GloamTrust::MayEnd(Save, Shown)) { Deny(GloamTrust::EndingOf(Save, Shown) ? FString(TEXT("That is decided")) : FString::Printf(TEXT("%s decides at %.0f trust"), *Short(Shown), GloamTrust::Most)); return; }
			if (Which != GloamTrust::OwnWish(Save, Shown) && !GloamTrust::MayTurn(Save, Shown)) { Deny(Short(Shown) + TEXT(" has seen too much of the other to be talked into this")); return; }
			if (!Mine->End(Shown, Which)) { Deny(); }
			else { Cue(EGloamCue::LevelUp); }
			return;
		}
		return;
	}
	if (Leaf == ELeaf::Young)
	{
		const TArray<FGloamYoungOne>& All = Save.Company.Young;
		if (All.IsValidIndex(Id - YoungBase))
		{
			const int32 Other = All[Id - YoungBase].Id;
			if (PairWith == 0) { YoungShown = Other; return; }
			const int32 New = Mine->Pair(PairWith, Other, Why);
			if (New == 0) { Deny(Why.ToString()); return; }
			PairWith = 0;
			YoungShown = New;
			Cue(EGloamCue::ContractDone);
			Say(FString::Printf(TEXT("There is an egg in the kennel. It opens after %d floors"), GloamYoung::BroodFloors), GloamStyle::Amber);
			if (Host) { Host->Turned(FirstFocus()); }
			return;
		}
		const FGloamYoungOne* One = GloamYoung::Find(Save, YoungShown);
		if (!One) { Deny(); return; }
		switch (Id)
		{
		case AlongId:
			if (!Mine->BringYoung(YoungShown, Why)) { Deny(Why.ToString()); return; }
			Cue(EGloamCue::UiEquip);
			Say(FString::Printf(TEXT("%s comes along"), *GloamYoung::Find(Me->Data(), YoungShown)->Name), GloamStyle::Amber);
			break;
		case NameId:
		{
			// The next name of the list that nobody in this kennel has.
			const TArray<FString>& Names = GloamYoung::NameList();
			int32 At = Names.IndexOfByKey(One->Name);
			for (int32 Step = 0; Step < Names.Num(); ++Step)
			{
				At = (At + 1) % Names.Num();
				const FString& Name = Names[At];
				if (!All.ContainsByPredicate([&Name](const FGloamYoungOne& Each) { return Each.Name == Name; })) { break; }
			}
			if (Mine->NameYoung(YoungShown, Names[FMath::Max(At, 0)])) { Cue(EGloamCue::UiMove); }
			else { Deny(); }
			break;
		}
		case PairId:
			PairWith = YoungShown;
			Cue(EGloamCue::UiAccept);
			if (Host) { Host->Turned(YoungBase); }
			break;
		case LetGoId:
			if (!Mine->LetGo(YoungShown)) { Deny(TEXT("Not while it is along or at work, and only at the Mooring")); return; }
			Cue(EGloamCue::UiBack);
			YoungShown = Me->Data().Company.Young.Num() > 0 ? Me->Data().Company.Young[0].Id : 0;
			if (Host) { Host->Turned(FirstFocus()); }
			break;
		default: break;
		}
		return;
	}
	if (Save.Company.Offers.IsValidIndex(Id - OfferBase))
	{
		if (!Mine->AtHome()) { Deny(TEXT("Jobs are given out at the Mooring")); return; }
		Offer = Id - OfferBase;
		Cue(EGloamCue::UiAccept);
		if (Host) { Host->Turned(WhoBase); }
		return;
	}
	if (Who.IsValidIndex(Id - WhoBase) && Save.Company.Offers.IsValidIndex(Offer))
	{
		const GloamJobs::FWho Goes = Who[Id - WhoBase];
		const FString Name = GloamJobs::NameOf(Save, Goes).ToString();
		if (!Mine->Send(Offer, Goes, Why)) { Deny(Why.ToString()); return; }
		Offer = INDEX_NONE;
		ReadJobs();
		Cue(EGloamCue::ContractDone);
		Say(Name + TEXT(" is on the way"), GloamStyle::Amber);
		if (Host) { Host->Turned(FirstFocus()); }
		return;
	}
	if (Save.Company.Jobs.IsValidIndex(Id - JobBase))
	{
		if (!Mine->Collect(Id - JobBase, Why)) { Deny(Why.ToString()); return; }
		ReadJobs();
		Cue(EGloamCue::BountyDone);
		Say(Why.ToString(), GloamStyle::Amber);
		if (Host) { Host->Turned(FirstFocus()); }
	}
}

void UGloamCompanyPage::Press(EGloamKey Key)
{
	if (Key != EGloamKey::Prev && Key != EGloamKey::Next) { return; }
	constexpr int32 Count = static_cast<int32>(ELeaf::Count);
	Turn(static_cast<ELeaf>((static_cast<int32>(Leaf) + (Key == EGloamKey::Next ? 1 : Count - 1)) % Count));
}

void UGloamCompanyPage::Back()
{
	if (PairWith > 0)
	{
		PairWith = 0;
		if (Host) { Host->Turned(PairId); }
		return;
	}
	if (Offer >= 0)
	{
		const int32 Was = OfferBase + Offer;
		Offer = INDEX_NONE;
		if (Host) { Host->Turned(Was); }
		return;
	}
	FGloamPage::Back();
}

// ---------------------------------------------------------------- Drawing: trust

void UGloamCompanyPage::DrawTabs(FGloamGui& G) const
{
	using namespace GloamStyle;
	static const TCHAR* const Names[] = { TEXT("Between you"), TEXT("Young ones"), TEXT("Jobs") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(ELeaf::Count), "A name for each leaf");
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
	{
		const FSlateRect R = Box(400.f + Index * 250.f, 96.f, 236.f, 52.f);
		const bool bThis = static_cast<int32>(Leaf) == Index;
		G.Hot(GloamHotId::TabBase + Index, R, 0.f, true);
		G.Plate(R, bThis ? Lit : GloamStyle::Plate, bThis ? Brass : BrassDim, 10.f, CutTL | CutBR);
		G.Fit(R, Names[Index], 22.f, bThis ? Amber : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
	}
}

void UGloamCompanyPage::DrawMinds(FGloamGui& G, const FGloamHeroSave& Save, float X, float Y, float Wide) const
{
	using namespace GloamStyle;
	const FGloamCompanionRow& Row = GloamCompanions::Row(Shown);
	const float Half = (Wide - 24.f) * 0.5f;
	FName Likes[2];
	FName Dislike;
	GloamTrust::Temper(Save, Shown, Likes, Dislike);
	const auto Line = [&G, X, Y, Half](bool bBad, int32 At, const FString& Words, bool bSaid)
	{
		const float Left = X + (bBad ? Half + 24.f : 0.f);
		G.Fit(FSlateRect(Left, Y + At * 27.f, Left + Half, Y + At * 27.f + 26.f), Words, 18.f, bSaid ? Ink : InkDim);
	};
	G.Fit(FSlateRect(X, Y - 30.f, X + Half, Y - 2.f), TEXT("Likes"), 18.f, Teal, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(X + Half + 24.f, Y - 30.f, X + Wide, Y - 2.f), TEXT("Dislikes"), 18.f, Worse, EGloamAlign::Left, EGloamFace::Bold);
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const bool bSaid = GloamCompanions::KnowsLike(Save, Shown, Index);
		Line(Index >= 2, Index % 2, bSaid ? Row.Likes[Index].Words.ToString() : FString(TEXT("something you have not noticed yet")), bSaid);
	}
	// These are of this hero alone, and always said: nobody should have to guess why somebody leaves.
	for (int32 Index = 0; Index < 2; ++Index) { if (const GloamTrust::FDeed* Deed = GloamTrust::Deed(Likes[Index])) { Line(false, 2 + Index, Deed->Good.ToString(), true); } }
	if (const GloamTrust::FDeed* Deed = GloamTrust::Deed(Dislike)) { Line(true, 2, Deed->Bad.ToString(), true); }
}

void UGloamCompanyPage::DrawSecret(FGloamGui& G, const FGloamHeroSave& Save, const FSlateRect& R) const
{
	using namespace GloamStyle;
	const FGloamBond& Bond = GloamTrust::Bond(Save, Shown);
	const GloamTrust::FSecret* Secret = GloamTrust::SecretOf(Save, Shown);
	G.Plate(R, GloamStyle::Plate, BrassDim, 12.f, CutTL | CutBR);
	const FSlateRect In(R.Left + 22.f, R.Top + 12.f, R.Right - 22.f, R.Bottom - 12.f);
	if (!Secret || !Bond.bSecret)
	{
		G.Fit(FSlateRect(In.Left, In.Top, In.Right, In.Top + 34.f), TEXT("Something they have not told anybody"), 22.f, InkDim, EGloamAlign::Left, EGloamFace::Bold);
		G.Button(ListenId, FSlateRect(In.Left, In.Top + 48.f, In.Left + 420.f, In.Top + 104.f), TEXT("Listen"), GloamTrust::MayTell(Save, Shown), FString::Printf(TEXT("from %.0f trust on"), GloamTrust::SecretAt));
		return;
	}
	G.Fit(FSlateRect(In.Left, In.Top, In.Right, In.Top + 34.f), Secret->Title.ToString(), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	FString Told;
	for (const FText& Each : Secret->Lines) { Told += (Told.IsEmpty() ? TEXT("") : TEXT(" ")) + Each.ToString(); }
	G.ParaIn(FSlateRect(In.Left, In.Top + 38.f, In.Right, In.Bottom - 40.f), Told, 19.f, Ink, EGloamFace::Light, 14.f);
	G.Fit(FSlateRect(In.Left, In.Bottom - 30.f, In.Right, In.Bottom), Bond.bWishDone ? Secret->WishWords.ToString() + TEXT(": done")
		: FString::Printf(TEXT("%s: %d of %d"), *Secret->WishWords.ToString(), Bond.Wish, Secret->Need), 18.f, Bond.bWishDone ? Teal : Brass);
}

void UGloamCompanyPage::DrawEndings(FGloamGui& G, const FGloamHeroSave& Save, const FSlateRect& R) const
{
	using namespace GloamStyle;
	const GloamTrust::FEnding* Two = GloamTrust::Endings(Shown);
	if (!Two) { return; }
	const GloamTrust::FEnding* Chosen = GloamTrust::EndingOf(Save, Shown);
	const bool bMay = GloamTrust::MayEnd(Save, Shown);
	const int32 Own = GloamTrust::OwnWish(Save, Shown);
	const float Wide = (R.Right - R.Left - 20.f) * 0.5f;
	for (int32 Which = 0; Which < 2; ++Which)
	{
		const FSlateRect Card = Box(R.Left + Which * (Wide + 20.f), R.Top, Wide, R.Bottom - R.Top);
		const bool bThis = Chosen == Two + Which;
		const bool bOpen = bMay && (Which == Own || GloamTrust::MayTurn(Save, Shown));
		const int32 Id = EndBase + Which;
		G.Hot(Id, Card, bOpen ? GloamCompanyPageLocal::HoldToEnd : 0.f);
		const bool bLit = G.Is(Id);
		G.Plate(Card, bLit ? Lit : bThis ? Raised : GloamStyle::Plate, bThis || bOpen ? Brass : BrassDim, 12.f, CutTL | CutBR);
		if (bLit && bOpen && G.HoldDone > 0.f) { G.Rect(FSlateRect(Card.Left + 12.f, Card.Bottom - 8.f, Card.Left + 12.f + (Wide - 24.f) * G.HoldDone, Card.Bottom - 4.f), Amber); }
		const FLinearColor Colour = bThis || bOpen ? Ink : InkDim;
		G.Fit(FSlateRect(Card.Left + 20.f, Card.Top + 10.f, Card.Right - 16.f, Card.Top + 42.f), Two[Which].Title.ToString(), 21.f, bThis ? Amber : Colour, EGloamAlign::Left, EGloamFace::Bold);
		G.ParaIn(FSlateRect(Card.Left + 20.f, Card.Top + 46.f, Card.Right - 16.f, Card.Bottom - 42.f), Two[Which].Does.ToString(), 18.f, Colour, EGloamFace::Body, 14.f);
		const FString Under = bThis ? FString(TEXT("Who they have become")) : Chosen ? FString(TEXT("Not taken")) : !bMay ? FString::Printf(TEXT("Decided at %.0f trust, by what they have seen you do"), GloamTrust::Most)
			: Which == Own ? FString(TEXT("What they want. Hold to agree")) : bOpen ? FString(TEXT("They could be talked into it. Hold")) : FString(TEXT("They have seen too much of the other"));
		G.Fit(FSlateRect(Card.Left + 20.f, Card.Bottom - 38.f, Card.Right - 16.f, Card.Bottom - 12.f), Under, 16.f, bThis ? Teal : bOpen ? Amber : InkDim);
		if (bLit) { G.FocusFrame(Card, 12.f); }
	}
}

void UGloamCompanyPage::DrawTrust(FGloamGui& G, const FGloamHeroSave& Save) const
{
	using namespace GloamStyle;
	using namespace GloamCompanyPageLocal;
	const float High = (Bottom - Top) / Faces;
	for (int32 Index = 0; Index < Faces; ++Index)
	{
		const EGloamCompanion Each = InRow(Index);
		const bool bKnown = GloamCompanions::Known(Save, Each);
		const FSlateRect R = Box(Left0, Top + Index * High, LeftWide, High - 10.f);
		const int32 Id = FaceBase + Index;
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit ? Lit : Each == Shown ? Raised : GloamStyle::Plate, Each == Shown ? Brass : BrassDim, 12.f, CutTL | CutBR);
		const FName Icon = GloamHeroParts::EnumIcon(TEXT("T_Icon_Friend_"), Each);
		const FSlateRect Face = Box(R.Left + 14.f, R.Top + 16.f, 90.f, 90.f);
		if (bKnown && G.HasPicture(Icon)) { G.Picture(Icon, FString(), Face, FLinearColor::White); }
		else
		{
			G.Disc(MidOf(Face), 40.f, bKnown ? BrassDim : Night);
			G.Fit(Face, bKnown ? Short(Each).Left(1) : FString(TEXT("?")), 40.f, bKnown ? Amber : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
		}
		G.Fit(FSlateRect(R.Left + 118.f, R.Top + 22.f, R.Right - 12.f, R.Top + 56.f), bKnown ? Short(Each) : FString(TEXT("Not met yet")), 24.f, bLit ? Amber : bKnown ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
		if (bKnown)
		{
			const FGloamBond& Bond = GloamTrust::Bond(Save, Each);
			const TCHAR* State = Bond.bAway ? TEXT("has left") : Save.With == Each ? TEXT("comes along") : !GloamTrust::IsHere(Save, Each) ? TEXT("at work") : Bond.bWarned ? TEXT("thinks of leaving") : TEXT("at the Mooring");
			G.Fit(FSlateRect(R.Left + 118.f, R.Top + 56.f, R.Right - 12.f, R.Top + 82.f), State, 17.f, Bond.bAway || Bond.bWarned ? Worse : Save.With == Each ? Teal : InkDim);
		}
		if (bLit) { G.FocusFrame(R, 12.f); }
	}
	const float Wide = RightEnd - Right0;
	if (!GloamCompanions::Known(Save, Shown))
	{
		G.Heading(Right0, 190.f, Shown == EGloamCompanion::Young ? TEXT("No raised animal has gone with you yet") : TEXT("Somebody you have not met"));
		G.Para(Right0, 262.f, Wide, GloamCompanions::Row(Shown).MeetWhere.ToString(), 23.f, Ink);
		return;
	}
	const float Trust = GloamTrust::Now(Save, Shown);
	G.Heading(Right0, 184.f, GloamCompanions::Row(Shown).Name.ToString());
	G.Fit(FSlateRect(Right0, 232.f, RightEnd - 460.f, 260.f), GloamCompanions::Row(Shown).Trade.ToString(), 19.f, Brass);
	// From -20 to 100, with a mark where something begins or ends.
	const FSlateRect Bar(RightEnd - 440.f, 214.f, RightEnd, 228.f);
	const auto At = [&Bar](float Value) { return Bar.Left + (Bar.Right - Bar.Left) * (Value - GloamTrust::Least) / (GloamTrust::Most - GloamTrust::Least); };
	G.Rect(Bar, Night);
	G.Rect(FSlateRect(At(FMath::Min(Trust, 0.f)), Bar.Top, At(FMath::Max(Trust, 0.f)), Bar.Bottom), Trust < 0.f ? Worse : Amber);
	for (const float Mark : { GloamTrust::WarnAt, 0.f, GloamCompanions::SkillAt[1], GloamTrust::SecretAt, GloamCompanions::SkillAt[2] })
	{
		G.Line(FVector2f(At(Mark), Bar.Top - 5.f), FVector2f(At(Mark), Bar.Bottom + 5.f), Trust >= Mark ? Teal : InkDim, 2.f);
	}
	G.Fit(FSlateRect(Bar.Left, 180.f, Bar.Right, 210.f), FString::Printf(TEXT("Trust %d"), FMath::FloorToInt32(Trust)), 22.f, Ink, EGloamAlign::Right, EGloamFace::Bold);

	const FGloamBond& Bond = GloamTrust::Bond(Save, Shown);
	if (Bond.bAway) { G.ParaIn(FSlateRect(Right0, 262.f, RightEnd, 312.f), GloamTrust::AwayWords(Save, Shown).ToString(), 19.f, Worse); }
	else if (Bond.bWarned) { G.Fit(FSlateRect(Right0, 266.f, RightEnd, 294.f), FString::Printf(TEXT("Thinks of leaving. At %.0f they go."), GloamTrust::Least), 19.f, Worse); }
	DrawMinds(G, Save, Right0, 344.f, Wide);

	const EGloamManner Manner = GloamManner::FromId(Bond.Manner);
	const float Each = (Wide - 40.f) / 3.f;
	for (int32 Index = 0; Index < GloamCount<EGloamManner>(); ++Index)
	{
		const EGloamManner One = static_cast<EGloamManner>(Index);
		const FSlateRect R = Box(Right0 + Index * (Each + 20.f), 472.f, Each, 92.f);
		const int32 Id = MannerBase + Index;
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit ? Lit : One == Manner ? Raised : GloamStyle::Plate, One == Manner ? Brass : BrassDim, 10.f, CutTL | CutBR);
		G.Fit(FSlateRect(R.Left + 18.f, R.Top + 6.f, R.Right - 14.f, R.Top + 38.f), GloamManner::Name(One).ToString(), 21.f, One == Manner ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.ParaIn(FSlateRect(R.Left + 18.f, R.Top + 38.f, R.Right - 14.f, R.Bottom - 8.f), GloamManner::Does(One).ToString(), 16.f, One == Manner ? Ink : InkDim, EGloamFace::Body, 13.f);
		if (bLit) { G.FocusFrame(R, 10.f); }
	}
	if (!GloamTrust::IsOneOfFive(Shown))
	{
		G.Para(Right0, 600.f, Wide, TEXT("What it learns, it learns by growing. The other leaf tells how far it is."), 20.f, InkDim);
		return;
	}
	DrawSecret(G, Save, FSlateRect(Right0, 584.f, RightEnd, 776.f));
	DrawEndings(G, Save, FSlateRect(Right0, 792.f, RightEnd, Bottom));
}

// ---------------------------------------------------------------- Drawing: the kennel

void UGloamCompanyPage::DrawKennel(FGloamGui& G, const FGloamHeroSave& Save) const
{
	using namespace GloamStyle;
	using namespace GloamCompanyPageLocal;
	const TArray<FGloamYoungOne>& All = Save.Company.Young;
	const UGloamCompanyKeeper* Mine = Keeper();
	const int32 Stage = Mine ? Mine->KennelStage() : 0;
	const int32 Places = GloamYoung::Places(Stage);
	G.Fit(FSlateRect(Left0, 140.f, Left0 + LeftWide, 170.f), Places > 0 ? FString::Printf(TEXT("%d of %d places"), All.Num(), Places) : FString(TEXT("No kennel yet")), 18.f, InkDim);
	if (All.Num() == 0)
	{
		G.Heading(Right0, 190.f, TEXT("The kennel is empty"));
		G.Para(Right0, 262.f, RightEnd - Right0, Places == 0 ? TEXT("Build the kennel at the harbor first. Then a floor may have a nest: an egg, or a young one that has lost its way.")
			: TEXT("Look for a light in a quiet corner. About one descent in two has a nest: an egg, or a young one that has lost its way."), 23.f, Ink);
		return;
	}
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		const FGloamYoungOne& One = All[Index];
		const FSlateRect R = Box(Left0, Top + Index * 100.f, LeftWide, 90.f);
		const int32 Id = YoungBase + Index;
		const bool bMay = PairWith == 0 || GloamYoung::MayPair(Save, PairWith, One.Id, Stage);
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit ? Lit : One.Id == YoungShown ? Raised : GloamStyle::Plate, One.Id == YoungShown ? Brass : BrassDim, 12.f, CutTL | CutBR);
		const GloamYoung::FColour* Coat = GloamYoung::Colour(One.Colour);
		G.Disc(FVector2f(R.Left + 40.f, R.Top + 45.f), One.EggFloors > 0 ? 14.f : 24.f * GloamYoung::SizeOf(One), WithAlpha(Coat ? Coat->Tint : Brass, bMay ? 1.f : 0.3f));
		G.Fit(FSlateRect(R.Left + 78.f, R.Top + 12.f, R.Right - 12.f, R.Top + 44.f), One.EggFloors > 0 ? FString(TEXT("An egg")) : One.Name, 22.f, !bMay ? InkDim : bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(R.Left + 78.f, R.Top + 46.f, R.Right - 12.f, R.Top + 72.f), One.EggFloors > 0 ? FString::Printf(TEXT("%d floors until it opens"), One.EggFloors) : GloamYoung::Describe(One).ToString(), 15.f, InkDim);
		if (bLit) { G.FocusFrame(R, 12.f); }
	}
	const FGloamYoungOne* One = GloamYoung::Find(Save, YoungShown);
	const GloamYoung::FKind* Kin = One ? GloamYoung::Kind(One->Kind) : nullptr;
	if (!Kin) { return; }
	const float Wide = RightEnd - Right0;
	if (PairWith > 0)
	{
		G.Heading(Right0, 190.f, FString::Printf(TEXT("Who goes with %s?"), *One->Name));
		G.Para(Right0, 262.f, Wide, FString::Printf(TEXT("Two grown ones of one kind have a young one with a trait from each. One time in ten one of the two is new; one in five when a parent trusts you fully. The egg takes a place, opens after %d floors, and both rest for %d."),
			GloamYoung::BroodFloors, GloamYoung::BroodRest), 22.f, Ink);
		return;
	}
	const int32 Now = GloamYoung::StageOf(*One);
	G.Heading(Right0, 184.f, Now == 0 ? FString(TEXT("An egg")) : One->Name);
	G.Fit(FSlateRect(Right0, 232.f, RightEnd, 260.f), GloamYoung::Describe(*One).ToString(), 20.f, Brass);
	G.ParaIn(FSlateRect(Right0, 266.f, RightEnd, 330.f), Kin->Story.ToString(), 19.f, Ink, EGloamFace::Light);
	const int32 Next = GloamYoung::FloorsToNext(*One);
	G.Fit(FSlateRect(Right0, 336.f, RightEnd, 364.f), Now == 0 ? FString::Printf(TEXT("Opens after %d floors, wherever you walk them"), One->EggFloors)
		: Next > 0 ? FString::Printf(TEXT("%d floors beside you. It grows after %d more. Trust %.0f"), One->Floors, Next, GloamYoung::TrustOf(Save, *One))
		: FString::Printf(TEXT("Grown. %d floors beside you. Trust %.0f"), One->Floors, GloamYoung::TrustOf(Save, *One)), 18.f, Teal);
	int32 Row = 0;
	for (const FName Id : { One->TraitA, One->TraitB })
	{
		const GloamYoung::FTrait* Trait = GloamYoung::Trait(Id);
		if (!Trait) { continue; }
		const FSlateRect R = Box(Right0 + Row * (Wide * 0.5f + 10.f), 380.f, Wide * 0.5f - 10.f, 84.f);
		G.Plate(R, Raised, BrassDim, 10.f, CutTL | CutBR);
		G.Fit(FSlateRect(R.Left + 18.f, R.Top + 6.f, R.Right - 14.f, R.Top + 38.f), Trait->Name.ToString(), 21.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		G.ParaIn(FSlateRect(R.Left + 18.f, R.Top + 40.f, R.Right - 14.f, R.Bottom - 6.f), Trait->Does.ToString(), 17.f, Ink);
		++Row;
	}
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const GloamYoung::FSkill& Skill = Kin->Skills[Index];
		const bool bOpen = Index < Now;
		const FSlateRect R = Box(Right0, 482.f + Index * 98.f, Wide, 90.f);
		G.Plate(R, bOpen ? Raised : GloamStyle::Plate, bOpen ? Brass : BrassDim, 10.f, CutTL | CutBR);
		G.Fit(FSlateRect(R.Left + 22.f, R.Top + 8.f, R.Right - 260.f, R.Top + 42.f), Skill.Name.ToString(), 22.f, bOpen ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(R.Right - 250.f, R.Top + 10.f, R.Right - 18.f, R.Top + 40.f), !bOpen ? GloamYoung::StageName(Index + 1).ToString() : Skill.Every > 0.f ? FString::Printf(TEXT("every %.0f s"), Skill.Every) : FString(TEXT("always")), 17.f,
			bOpen ? InkDim : Amber, EGloamAlign::Right);
		G.ParaIn(FSlateRect(R.Left + 22.f, R.Top + 42.f, R.Right - 18.f, R.Bottom - 8.f), Skill.Blurb.ToString(), 18.f, bOpen ? Ink : InkDim);
	}
	if (Now == 0) { return; }
	const bool bHome = Mine && Mine->AtHome();
	const float Each = (Wide - 60.f) * 0.25f;
	const auto Place = [Each](int32 Index) { return Box(Right0 + Index * (Each + 20.f), 800.f, Each, 84.f); };
	G.Button(AlongId, Place(0), TEXT("Take along"), bHome && GloamYoung::MayCome(Save, One->Id), bHome ? FString() : FString(TEXT("at the Mooring")));
	G.Button(NameId, Place(1), TEXT("Another name"), true, TEXT("the next of the list"));
	G.Button(PairId, Place(2), TEXT("Young ones"), bHome && Now >= 3 && One->Rest <= 0, One->Rest > 0 ? FString::Printf(TEXT("rests for %d floors"), One->Rest) : FString(TEXT("with another grown one")));
	G.Button(LetGoId, Place(3), TEXT("Let go"), bHome, TEXT("hold: for good"), HoldToLetGo);
}

// ---------------------------------------------------------------- Drawing: jobs

void UGloamCompanyPage::DrawJobs(FGloamGui& G, const FGloamHeroSave& Save) const
{
	using namespace GloamStyle;
	using namespace GloamCompanyPageLocal;
	const FGloamCompany& Company = Save.Company;
	const float Half = (RightEnd - Left0 - 40.f) * 0.5f;
	const float Beside = Left0 + Half + 40.f;
	const UGloamCompanyKeeper* Board = Keeper();
	const int32 Less = Board ? Board->Shorter() : 0;
	G.Fit(FSlateRect(Left0, 148.f, Left0 + Half, 174.f), FString::Printf(TEXT("Work to be had. %d of %d are away"), GloamJobs::AwayNow(Save), GloamJobs::MostAway), 18.f, InkDim);
	if (Company.Offers.Num() == 0) { G.Para(Left0, 190.f, Half, TEXT("Nothing hangs on the board. New work comes with the floors you walk."), 20.f, InkDim); }
	for (int32 Index = 0; Index < Company.Offers.Num(); ++Index)
	{
		const GloamJobs::FRow* Row = GloamJobs::Row(Company.Offers[Index].Row);
		const FSlateRect R = Box(Left0, Top + 8.f + Index * 160.f, Half, 150.f);
		const int32 Id = OfferBase + Index;
		if (Offer < 0) { G.Hot(Id, R); }                       // while somebody is chosen nothing else is
		const bool bLit = G.Is(Id) || Offer == Index;
		G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 12.f, CutTL | CutBR);
		if (!Row) { continue; }
		G.Fit(FSlateRect(R.Left + 20.f, R.Top + 8.f, R.Right - 160.f, R.Top + 42.f), Row->Name.ToString(), 23.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(R.Right - 150.f, R.Top + 10.f, R.Right - 18.f, R.Top + 40.f), FString::Printf(TEXT("%d floors"), FMath::Max(Company.Offers[Index].Floors - Less, 1)), 18.f, Brass, EGloamAlign::Right);
		G.ParaIn(FSlateRect(R.Left + 20.f, R.Top + 44.f, R.Right - 18.f, R.Bottom - 40.f), Row->Asks.ToString(), 18.f, Ink);
		G.Fit(FSlateRect(R.Left + 20.f, R.Bottom - 36.f, R.Left + Half * 0.55f, R.Bottom - 8.f), GloamJobs::Promise(*Row, FMath::Max(Save.DeepestFloor, 1)).ToString(), 17.f, Teal);
		G.Fit(FSlateRect(R.Left + Half * 0.56f, R.Bottom - 36.f, R.Right - 18.f, R.Bottom - 8.f), TEXT("best: ") + TagWords(Row->Tags), 17.f, InkDim, EGloamAlign::Right);
		if (G.Is(Id)) { G.FocusFrame(R, 12.f); }
	}
	if (Company.Offers.IsValidIndex(Offer))
	{
		const GloamJobs::FRow* Row = GloamJobs::Row(Company.Offers[Offer].Row);
		G.Heading(Beside, 130.f, TEXT("Who goes?"));
		if (!Row) { return; }
		const float High = FMath::Min((Bottom - Top - 8.f) / FMath::Max(Who.Num(), 1), 78.f);
		for (int32 Index = 0; Index < Who.Num(); ++Index)
		{
			const FSlateRect R = Box(Beside, Top + 8.f + Index * High, Half, High - 6.f);
			const int32 Id = WhoBase + Index;
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			FText Why;
			const bool bMay = GloamJobs::MayGo(Save, Who[Index], &Why);
			G.Plate(R, bLit ? Lit : bMay ? Raised : GloamStyle::Plate, bLit ? Brass : BrassDim, 10.f, CutTL | CutBR);
			G.Fit(FSlateRect(R.Left + 18.f, R.Top, R.Left + 210.f, R.Bottom), GloamJobs::NameOf(Save, Who[Index]).ToString(), 21.f, !bMay ? InkDim : bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(R.Left + 216.f, R.Top, R.Left + 420.f, R.Bottom), TagWords(GloamJobs::TagsOf(Save, Who[Index])), 16.f, InkDim);
			G.Fit(FSlateRect(R.Left + 426.f, R.Top, R.Right - 16.f, R.Bottom), bMay ? Share(GloamJobs::Odds(GloamJobs::Suits(Save, *Row, Who[Index]))) : Why.ToString(), 16.f, bMay ? Teal : InkDim, EGloamAlign::Right);
			if (bLit) { G.FocusFrame(R, 10.f); }
		}
		return;
	}
	G.Fit(FSlateRect(Beside, 148.f, RightEnd, 174.f), TEXT("At work, and back from it"), 18.f, InkDim);
	if (Company.Jobs.Num() == 0) { G.Para(Beside, 190.f, Half, TEXT("Nobody is out. Whoever does not come along with you can work meanwhile: nobody is lost for good, and what comes back depends on who went."), 20.f, InkDim); }
	const float High = FMath::Min((Bottom - Top - 8.f) / FMath::Max(Company.Jobs.Num(), 1), 200.f);
	for (int32 Index = 0; Index < Company.Jobs.Num(); ++Index)
	{
		const FGloamJobRun& Run = Company.Jobs[Index];
		const GloamJobs::FRow* Row = GloamJobs::Row(Run.Row);
		const bool bBack = GloamJobs::IsBack(Run);
		const FSlateRect R = Box(Beside, Top + 8.f + Index * High, Half, High - 10.f);
		const int32 Id = JobBase + Index;
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit ? Lit : bBack ? Raised : GloamStyle::Plate, bBack ? Brass : BrassDim, 12.f, CutTL | CutBR);
		GloamJobs::FWho Went;
		Went.Who = GloamTrust::WhoIs(Run.Who);
		Went.Young = Run.Young;
		G.Fit(FSlateRect(R.Left + 20.f, R.Top + 6.f, R.Right - 190.f, R.Top + 38.f), GloamJobs::NameOf(Save, Went).ToString() + TEXT(": ") + (Row ? Row->Name.ToString() : FString(TEXT("some work"))), 20.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(R.Right - 180.f, R.Top + 6.f, R.Right - 18.f, R.Top + 38.f), bBack ? FString(TEXT("back")) : FString::Printf(TEXT("%d floors more"), Run.Floors), 17.f, bBack ? Teal : InkDim, EGloamAlign::Right);
		if (bBack && R.Bottom - R.Top > 70.f)
		{
			G.ParaIn(FSlateRect(R.Left + 20.f, R.Top + 40.f, R.Right - 18.f, R.Bottom - (GloamJobs::HasTrouble(Run) ? 34.f : 8.f)), GloamJobs::Tale(Run).ToString(), 17.f, Ink, EGloamFace::Light, 13.f);
			if (GloamJobs::HasTrouble(Run)) { G.Fit(FSlateRect(R.Left + 20.f, R.Bottom - 32.f, R.Right - 18.f, R.Bottom - 8.f), TEXT("The other half lies guarded on your next floors. Take this now and it is lost."), 15.f, Worse); }
		}
		if (bLit) { G.FocusFrame(R, 12.f); }
	}
}

void UGloamCompanyPage::Draw(FGloamGui& G)
{
	GloamHeroParts::Dark(G);
	const UGloamHero* Me = Hero();
	G.Heading(48.f, 38.f, TEXT("Company"));
	if (!Me)
	{
		G.Prompts({ { EGloamKey::Back, TEXT("Back") } });
		return;
	}
	DrawTabs(G);
	switch (Leaf)
	{
	case ELeaf::Young: DrawKennel(G, Me->Data()); break;
	case ELeaf::Jobs:  DrawJobs(G, Me->Data()); break;
	default:           DrawTrust(G, Me->Data()); break;
	}
	TArray<FGloamPrompt> Row;
	const int32 At = G.Focus;
	if (At >= MannerBase && At < MannerBase + GloamCount<EGloamManner>()) { Row.Add({ EGloamKey::Accept, TEXT("Keep yourself so"), 0.f, false }); }
	else if (PairWith > 0 || Offer >= 0) { Row.Add({ EGloamKey::Accept, TEXT("This one"), 0.f, false }); }
	else if (At >= OfferBase && At < OfferBase + GloamJobs::Offered) { Row.Add({ EGloamKey::Accept, TEXT("Send somebody"), 0.f, false }); }
	else if (Me->Data().Company.Jobs.IsValidIndex(At - JobBase) && GloamJobs::IsBack(Me->Data().Company.Jobs[At - JobBase])) { Row.Add({ EGloamKey::Accept, TEXT("Take what they brought"), 0.f, false }); }
	Row.Add({ EGloamKey::Prev, TEXT("Before") });
	Row.Add({ EGloamKey::Next, TEXT("Next") });
	Row.Add({ EGloamKey::Back, PairWith > 0 || Offer >= 0 ? TEXT("Up") : TEXT("Back") });
	G.Prompts(Row);
}

TSharedPtr<FGloamPage> MakeGloamCompanyPage() { return MakeShared<UGloamCompanyPage>(); }
