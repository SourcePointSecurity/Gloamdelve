#include "Ui/GloamCompanionPage.h"

#include "Foes/GloamCompanion.h"
#include "Foes/GloamCompanionKeeper.h"
#include "Foes/GloamCompanionStage.h"
#include "Foes/GloamYoungBody.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamTrust.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"

namespace GloamCompanionPageLocal
{
	constexpr int32 Five = GloamCount<EGloamCompanion>() - 1;
	constexpr float Left0 = 48.f;
	constexpr float Right0 = 700.f;
	constexpr float RightEnd = 1872.f;
	constexpr float RowHigh = 92.f;

	EGloamCompanion InRow(int32 Index) { return static_cast<EGloamCompanion>(1 + FMath::Clamp(Index, 0, Five - 1)); }
	int32 RowOf(EGloamCompanion Who) { return FMath::Clamp(GloamIndex(Who) - 1, 0, Five - 1); }
	FName Face(EGloamCompanion Who) { return GloamHeroParts::EnumIcon(TEXT("T_Icon_Friend_"), Who); }

	const TCHAR* PlaceName(EGloamCompanion Who, int32 Place) { return GloamCompanions::Row(Who).bAnimal ? TEXT("Collar") : Place == 0 ? TEXT("Weapon") : TEXT("Ring"); }

	// Without the art: the first letter on a disc.
	void DrawFace(FGloamGui& G, EGloamCompanion Who, const FSlateRect& R, bool bKnown, float A)
	{
		using namespace GloamStyle;
		if (G.HasPicture(Face(Who))) { G.Picture(Face(Who), FString(), R, bKnown ? FLinearColor::White : FLinearColor(0.02f, 0.03f, 0.04f), A); return; }
		const FVector2f Mid = MidOf(R);
		const float Half = (R.Right - R.Left) * 0.42f;
		G.Disc(Mid, Half, WithAlpha(bKnown ? BrassDim : Night, A));
		G.Arc(Mid, Half, 0.f, 360.f, WithAlpha(bKnown ? Brass : BrassDim, A), 2.f);
		G.Fit(R, bKnown ? GloamCompanions::Row(Who).Short.ToString().Left(1) : FString(TEXT("?")), Half * 1.1f, WithAlpha(bKnown ? Amber : InkDim, A), EGloamAlign::Centre, EGloamFace::Bold);
	}
}

// ---------------------------------------------------------------- Coming and going

UGloamCompanionPage::~UGloamCompanionPage()
{
	if (AGloamCompanionStage* Old = Stage.Get()) { Old->Destroy(); }
}

void UGloamCompanionPage::Opened()
{
	GloamYoungBody::Refresh(Host);                                  // the name and the skills of whichever raised animal is meant
	EGloamCompanion Wanted = UGloamCompanionKeeper::LookingAt();
	const UGloamHero* Me = Hero();
	if (!GloamCompanions::IsReal(Wanted) && Me)
	{
		// The one who is along, else the first that is known.
		Wanted = Me->Data().With;
		for (int32 Index = 0; Index < GloamCompanionPageLocal::Five && !GloamCompanions::IsReal(Wanted); ++Index)
		{
			if (GloamCompanions::Known(Me->Data(), GloamCompanionPageLocal::InRow(Index))) { Wanted = GloamCompanionPageLocal::InRow(Index); }
		}
	}
	Shown = GloamCompanions::IsReal(Wanted) ? Wanted : EGloamCompanion::Wenna;
	Picking = -1;
	if (AGloamCompanionStage* Old = Stage.Get()) { Old->Destroy(); }
	if (Host) { Stage = AGloamCompanionStage::Open(Host->GetWorld()); }
	Refresh();
}

void UGloamCompanionPage::Closing()
{
	// The next visit begins with whoever is spoken to. The page of the company clears it by itself.
	if (!Ui() || Ui()->GetScreen() != EGloamScreen::Company) { UGloamCompanionKeeper::LookingAt() = EGloamCompanion::None; }
	Alive.SetResourceObject(nullptr);
	if (AGloamCompanionStage* Old = Stage.Get()) { Old->Destroy(); }
	Stage.Reset();
}

void UGloamCompanionPage::Step(float DeltaTime)
{
	if (AGloamCompanionStage* Now = Stage.Get()) { Now->Step(DeltaTime, Yaw); }
}

int32 UGloamCompanionPage::FirstFocus() const { return FaceBase + GloamCompanionPageLocal::RowOf(Shown); }

bool UGloamCompanionPage::IsKnown() const
{
	const UGloamHero* Me = Hero();
	return Me && GloamCompanions::Known(Me->Data(), Shown);
}

void UGloamCompanionPage::Refresh()
{
	const UGloamHero* Me = Hero();
	Fitting.Reset();
	if (Me && Picking >= 0)
	{
		const TArray<FGloamItem>& Pack = Me->Data().Pack;
		TArray<TPair<float, int32>> Found;
		for (int32 Index = 0; Index < Pack.Num(); ++Index)
		{
			if (!GloamCompanions::MayGive(Me->Data(), Shown, Picking, Pack[Index])) { continue; }
			const FGloamCompanionStrength With = GloamCompanions::StrengthWith(Me->Data(), Shown, Picking, Pack[Index]);
			Found.Emplace(With.Damage * With.Pace + 0.6f * With.Health, Index);
		}
		Found.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key != B.Key ? A.Key > B.Key : A.Value < B.Value; });
		for (const TPair<float, int32>& Each : Found) { Fitting.Add(Each.Value); }
	}
	if (AGloamCompanionStage* Now = Stage.Get())
	{
		Now->Show(Shown, IsKnown());
		Now->Redress();
	}
}

void UGloamCompanionPage::Choose(EGloamCompanion Who)
{
	if (Who == Shown) { return; }
	Shown = Who;
	Picking = -1;
	Yaw = -18.f;
	Refresh();
}

// ---------------------------------------------------------------- Presses

void UGloamCompanionPage::Focused(int32 Id, bool bByPad)
{
	if (Id >= FaceBase && Id < FaceBase + GloamCompanionPageLocal::Five) { Choose(GloamCompanionPageLocal::InRow(Id - FaceBase)); }
}

bool UGloamCompanionPage::Steer(int32 Id, EGloamKey Direction)
{
	using namespace GloamCompanionPageLocal;
	if (Id >= FaceBase && Id < FaceBase + Five)
	{
		if (Direction == EGloamKey::Left || Direction == EGloamKey::Right)
		{
			const int32 By = Direction == EGloamKey::Right ? 1 : -1;
			SetFocus(FaceBase + (Id - FaceBase + By + Five) % Five);
			return true;
		}
		if (Direction == EGloamKey::Down) { if (IsKnown()) { SetFocus(GearBase); } return true; }
		return Direction == EGloamKey::Up;                  // nothing lies above
	}
	if (Id >= GearBase && Id < GearBase + 2)
	{
		const int32 Next = Id - GearBase + (Direction == EGloamKey::Right ? 1 : Direction == EGloamKey::Left ? -1 : 0);
		if (Direction == EGloamKey::Up) { SetFocus(FirstFocus()); return true; }
		if (Next >= 0 && Next < GloamCompanions::Places(Shown) && Next != Id - GearBase) { SetFocus(GearBase + Next); }
		return true;
	}
	if (Id >= ListBase && Id < ListBase + Fitting.Num())
	{
		const int32 Row = Id - ListBase + (Direction == EGloamKey::Down ? 1 : Direction == EGloamKey::Up ? -1 : 0);
		if (Row >= 0 && Row < Fitting.Num() && Row != Id - ListBase) { SetFocus(ListBase + Row); }
		return true;
	}
	return false;
}

void UGloamCompanionPage::Accept(int32 Id, bool bByPad)
{
	using namespace GloamCompanionPageLocal;
	const UGloamHero* Me = Hero();
	if (!Me) { return; }
	if (Id >= ListBase && Id < ListBase + Fitting.Num()) { Hand(Id - ListBase); return; }
	if (Id >= GearBase && Id < GearBase + 2) { Pick(Id - GearBase); return; }
	if (Id < FaceBase || Id >= FaceBase + Five) { return; }
	Choose(InRow(Id - FaceBase));
	UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(Host);
	const FString Name = GloamCompanions::Row(Shown).Short.ToString();
	if (!Keeper || !IsKnown()) { Deny(TEXT("You have not met yet")); return; }
	if (Me->Data().With == Shown) { Deny(FString::Printf(TEXT("%s comes along already"), *Name)); return; }
	if (!GloamTrust::IsHere(Me->Data(), Shown)) { Deny(Name + (GloamTrust::Bond(Me->Data(), Shown).bAway ? TEXT(" has left") : TEXT(" is at work"))); return; }
	if (!Keeper->MayChoose()) { Deny(TEXT("They wait at the Mooring. Ask there")); return; }
	if (Keeper->Come(Shown))
	{
		Cue(EGloamCue::UiEquip);
		Say(FString::Printf(TEXT("%s comes along"), *Name), GloamStyle::Amber);
		Refresh();
	}
	else { Deny(); }
}

void UGloamCompanionPage::Pick(int32 Place)
{
	const UGloamHero* Me = Hero();
	if (!Me || Place >= GloamCompanions::Places(Shown) || (Place >= 0 && !IsKnown())) { Deny(); return; }
	Picking = Place;
	Sliding = FGloamScroll();
	Refresh();
	if (Place < 0) { return; }
	if (Fitting.Num() == 0)
	{
		Picking = -1;
		Deny(FString::Printf(TEXT("Nothing in the satchel fits there. %s, and only what you could wear yourself"),
			GloamCompanions::Row(Shown).bAnimal ? TEXT("A collar is an amulet") : Place == 0 ? TEXT("It takes a weapon") : TEXT("It takes a ring")));
		return;
	}
	Cue(EGloamCue::UiAccept);
	if (Host) { Host->Turned(ListBase); }                   // the list has not been drawn yet: SetFocus would be put back at once
}

void UGloamCompanionPage::Hand(int32 Row)
{
	UGloamHero* Me = Hero();
	if (!Me || !Fitting.IsValidIndex(Row) || Picking < 0) { return; }
	const EGloamCompanion Who = Shown;
	const int32 Place = Picking;
	const int32 Cell = Fitting[Row];
	if (!Me->Change([Who, Place, Cell](FGloamHeroSave& Save) { return GloamCompanions::Give(Save, Who, Place, Cell); })) { Deny(); return; }
	Cue(EGloamCue::UiEquip);
	Picking = -1;
	Refresh();
	if (Host) { Host->Turned(GearBase + Place); }
	if (AGloamCompanion* Friend = AGloamCompanion::With(Host)) { Friend->Regear(); }
}

void UGloamCompanionPage::TakeOff(int32 Place)
{
	UGloamHero* Me = Hero();
	if (!Me || !GloamCompanions::GearAt(Me->Data(), Shown, Place).IsValid()) { Deny(); return; }
	const EGloamCompanion Who = Shown;
	if (!Me->Change([Who, Place](FGloamHeroSave& Save) { return GloamCompanions::TakeBack(Save, Who, Place); })) { Deny(TEXT("The satchel is full")); return; }
	Cue(EGloamCue::UiEquip);
	Refresh();
	if (AGloamCompanion* Friend = AGloamCompanion::With(Host)) { Friend->Regear(); }
}

void UGloamCompanionPage::Press(EGloamKey Key)
{
	using namespace GloamCompanionPageLocal;
	const int32 Id = FocusNow();
	if (Key == EGloamKey::Prev || Key == EGloamKey::Next)
	{
		SetFocus(FaceBase + (RowOf(Shown) + (Key == EGloamKey::Next ? 1 : -1) + Five) % Five);
		return;
	}
	if (Key == EGloamKey::Act && Picking < 0)
	{
		if (Id >= GearBase && Id < GearBase + 2) { TakeOff(Id - GearBase); }
		else if (Ui())
		{
			UGloamCompanionKeeper::LookingAt() = Shown;     // the other page begins with the same one
			Cue(EGloamCue::UiAccept);
			Ui()->OpenScreen(EGloamScreen::Company);
		}
		return;
	}
	if (Key != EGloamKey::Mark || Picking >= 0) { return; }
	const UGloamHero* Me = Hero();
	UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(Host);
	if (!Me || !Keeper || Me->Data().With != Shown) { Deny(); return; }
	if (!Keeper->MayChoose()) { Deny(TEXT("Nobody is left behind down here. At the Mooring")); return; }
	if (Keeper->Stay())
	{
		Cue(EGloamCue::UiBack);
		Say(FString::Printf(TEXT("%s stays here"), *GloamCompanions::Row(Shown).Short.ToString()), GloamStyle::Ink);
	}
}

void UGloamCompanionPage::Back()
{
	const int32 Id = FocusNow();
	if (Picking >= 0)
	{
		const int32 Place = Picking;
		Picking = -1;
		Refresh();
		if (Host) { Host->Turned(GearBase + Place); }
		return;
	}
	if (Id >= GearBase && Id < GearBase + 2) { SetFocus(FirstFocus()); return; }
	FGloamPage::Back();
}

void UGloamCompanionPage::Scroll(float Amount)
{
	Yaw = FRotator3f::NormalizeAxis(Yaw + Amount * 0.22f);
}

// ---------------------------------------------------------------- Drawing

void UGloamCompanionPage::DrawFaces(FGloamGui& G) const
{
	using namespace GloamStyle;
	using namespace GloamCompanionPageLocal;
	const UGloamHero* Me = Hero();
	if (!Me) { return; }
	const float Step0 = (RightEnd - Left0) / Five;
	for (int32 Index = 0; Index < Five; ++Index)
	{
		const EGloamCompanion Who = InRow(Index);
		const bool bKnown = GloamCompanions::Known(Me->Data(), Who);
		const FSlateRect R = Box(Left0 + Index * Step0, 108.f, Step0 - 14.f, 104.f);
		const int32 Id = FaceBase + Index;
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		const bool bThis = Who == Shown;
		G.Plate(R, bLit ? Lit : bThis ? Raised : GloamStyle::Plate, bThis ? Brass : BrassDim, 14.f, CutTL | CutBR);
		DrawFace(G, Who, Box(R.Left + 10.f, R.Top + 10.f, 84.f, 84.f), bKnown, 1.f);
		const float X = R.Left + 106.f;
		G.Fit(FSlateRect(X, R.Top + 12.f, R.Right - 14.f, R.Top + 50.f), bKnown ? GloamCompanions::Row(Who).Short.ToString() : FString(TEXT("Not met yet")), 24.f,
			bLit ? Amber : bKnown ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
		if (bKnown)
		{
			const bool bWith = Me->Data().With == Who;
			G.Fit(FSlateRect(X, R.Top + 50.f, R.Right - 14.f, R.Top + 74.f), bWith ? FString(TEXT("comes along")) : GloamTrust::Bond(Me->Data(), Who).bAway ? FString(TEXT("has left")) : !GloamTrust::IsHere(Me->Data(), Who) ? FString(TEXT("at work"))
				: FString(GloamCompanions::Row(Who).bAnimal ? TEXT("in the kennel") : TEXT("by the fire")), 16.f, bWith ? Teal : InkDim);
			const FSlateRect Bar(X, R.Top + 80.f, R.Right - 24.f, R.Top + 86.f);
			G.Rect(Bar, Night);
			G.Rect(FSlateRect(Bar.Left, Bar.Top, Bar.Left + (Bar.Right - Bar.Left) * FMath::Abs(GloamCompanions::Liking(Me->Data(), Who)) / GloamCompanions::GiftAt, Bar.Bottom), GloamCompanions::Liking(Me->Data(), Who) < 0.f ? Worse : Amber);
		}
		if (bLit) { G.FocusFrame(R, 14.f); }
	}
}

void UGloamCompanionPage::DrawFigure(FGloamGui& G)
{
	using namespace GloamStyle;
	using namespace GloamCompanionPageLocal;
	const FSlateRect R = Box(Left0, 236.f, 612.f, 748.f);
	G.Plate(R, Night, BrassDim, 18.f, CutTL | CutBR);
	const AGloamCompanionStage* Now = Stage.Get();
	UTextureRenderTarget2D* Seen = Now ? Now->Picture() : nullptr;
	const FSlateRect In = GloamStyle::Grow(R, -6.f);
	if (Seen)
	{
		if (Alive.GetResourceObject() != Seen)
		{
			Alive.SetResourceObject(Seen);
			Alive.SetImageSize(FVector2D(AGloamCompanionStage::PictureWide, AGloamCompanionStage::PictureHigh));
			Alive.DrawAs = ESlateBrushDrawType::Image;
		}
		G.Icon(&Alive, In);
	}
	else { DrawFace(G, Shown, FSlateRect(In.Left + 120.f, In.Top + 180.f, In.Right - 120.f, In.Top + 180.f + (In.Right - In.Left - 240.f)), IsKnown(), 0.8f); }
	if (IsKnown())
	{
		const FGloamCompanionRow& Row = GloamCompanions::Row(Shown);
		G.Fade(FSlateRect(In.Left, In.Bottom - 190.f, In.Right, In.Bottom), WithAlpha(Night, 0.f), WithAlpha(Night, 0.94f));
		G.ParaIn(FSlateRect(In.Left + 22.f, In.Bottom - 128.f, In.Right - 22.f, In.Bottom - 12.f), Row.Story.ToString(), 18.f, Ink, EGloamFace::Light, 14.f);
	}
}

void UGloamCompanionPage::DrawUnknown(FGloamGui& G) const
{
	using namespace GloamStyle;
	using namespace GloamCompanionPageLocal;
	const FGloamCompanionRow& Row = GloamCompanions::Row(Shown);
	G.Heading(Right0, 244.f, TEXT("Somebody you have not met"));
	G.Para(Right0, 320.f, RightEnd - Right0, Row.MeetWhere.ToString(), 24.f, Ink);
	G.Para(Right0, 430.f, RightEnd - Right0, TEXT("One of them at a time goes with you. They fight beside you, get up again when they fall, and never stand in your way. "
		"While you have company, foes have 12% more health."), 19.f, InkDim);
}

void UGloamCompanionPage::DrawKnown(FGloamGui& G, const UGloamHero& Who) const
{
	using namespace GloamStyle;
	using namespace GloamCompanionPageLocal;
	const FGloamCompanionRow& Row = GloamCompanions::Row(Shown);
	const FGloamHeroSave& Save = Who.Data();
	const float Liking = GloamCompanions::Liking(Save, Shown);
	const int32 Open = GloamCompanions::SkillsOpen(Save, Shown);

	// How much, as a ring with a notch where something new begins.
	const FVector2f Mid(RightEnd - 86.f, 316.f);
	G.Disc(Mid, 74.f, GloamStyle::Plate);
	G.Band(Mid, 58.f, 72.f, 0.f, 360.f, BrassDim);
	if (Liking != 0.f) { G.Band(Mid, 58.f, 72.f, 0.f, 360.f * FMath::Abs(Liking) / GloamCompanions::GiftAt, Liking < 0.f ? Worse : Amber); }
	for (const float Mark : { GloamCompanions::SkillAt[1], GloamCompanions::SkillAt[2] })
	{
		const float Degrees = 360.f * Mark / GloamCompanions::GiftAt;
		G.Line(Around(Mid, 54.f, Degrees), Around(Mid, 77.f, Degrees), Liking >= Mark ? Teal : Ink, 3.f);
	}
	G.Fit(FSlateRect(Mid.X - 46.f, Mid.Y - 32.f, Mid.X + 46.f, Mid.Y + 14.f), FString::FromInt(FMath::FloorToInt32(Liking)), 34.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
	G.Fit(FSlateRect(Mid.X - 46.f, Mid.Y + 10.f, Mid.X + 46.f, Mid.Y + 34.f), Liking < 0.f ? TEXT("doubts you") : TEXT("trusts you"), 14.f, InkDim, EGloamAlign::Centre);

	const float TextEnd = Mid.X - 100.f;
	G.Heading(Right0, 240.f, Row.Name.ToString());
	G.Fit(FSlateRect(Right0, 290.f, TextEnd, 318.f), Row.Trade.ToString(), 20.f, Brass);
	const FGloamCompanionStrength Power = GloamCompanions::Strength(Save, Shown);
	G.Fit(FSlateRect(Right0, 324.f, TextEnd, 352.f), FString::Printf(TEXT("%s health, strikes for %s of your weapon every %.1f s"),
		*Short(Who.Sheet().MaxHealth * Row.Health * Power.Health), *Percent(Row.Blow * Power.Damage), Row.Every / FMath::Max(Power.Pace, 0.5f)), 18.f, Ink);

	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FGloamCompanionSkill& Skill = Row.Skills[Index];
		const bool bOpen = Index < Open;
		const FSlateRect R = Box(Right0, 404.f + Index * (RowHigh + 8.f), RightEnd - Right0, RowHigh);
		G.Plate(R, bOpen ? Raised : GloamStyle::Plate, bOpen ? Brass : BrassDim, 12.f, CutTL | CutBR);
		G.Disc(FVector2f(R.Left + 38.f, R.Top + RowHigh * 0.5f), 20.f, bOpen ? Amber : BrassDim);
		G.Fit(Box(R.Left + 18.f, R.Top + RowHigh * 0.5f - 18.f, 40.f, 36.f), FString::FromInt(Index + 1), 22.f, Night, EGloamAlign::Centre, EGloamFace::Bold);
		G.Fit(FSlateRect(R.Left + 76.f, R.Top + 8.f, R.Right - 230.f, R.Top + 42.f), Skill.Name.ToString(), 23.f, bOpen ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(R.Right - 220.f, R.Top + 10.f, R.Right - 18.f, R.Top + 40.f), !bOpen ? FString::Printf(TEXT("at %.0f"), GloamCompanions::SkillAt[Index])
			: Skill.Every > 0.f ? FString::Printf(TEXT("every %.0f s"), Skill.Every) : FString(TEXT("always")), 17.f, bOpen ? InkDim : Amber, EGloamAlign::Right);
		G.ParaIn(FSlateRect(R.Left + 76.f, R.Top + 42.f, R.Right - 18.f, R.Bottom - 8.f), Skill.Blurb.ToString(), 18.f, bOpen ? Ink : InkDim, EGloamFace::Body, 14.f);
	}

	const float LikesTop = 714.f;
	const float Half = (RightEnd - Right0 - 24.f) * 0.5f;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const bool bBad = Index >= 2;
		const float X = Right0 + (bBad ? Half + 24.f : 0.f);
		const float Y = LikesTop + (Index % 2) * 28.f;
		const bool bSaid = GloamCompanions::KnowsLike(Save, Shown, Index);
		G.Fit(FSlateRect(X, Y, X + 100.f, Y + 26.f), Index % 2 != 0 ? FString() : FString(bBad ? TEXT("Dislikes") : TEXT("Likes")), 17.f, bBad ? Worse : Teal, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(X + 104.f, Y, X + Half, Y + 26.f), bSaid ? Row.Likes[Index].Words.ToString() : FString(TEXT("something you have not noticed yet")), 18.f, bSaid ? Ink : InkDim);
	}
	const bool bGift = GloamCompanions::HasGift(Save, Shown);
	G.Fit(FSlateRect(Right0, LikesTop + 62.f, RightEnd, LikesTop + 90.f), bGift
		? FString::Printf(TEXT("%s: %s Also while you go alone."), *Row.GiftName.ToString(), *Row.Gift.ToString())
		: FString::Printf(TEXT("At 100: a keepsake. %s"), *Row.Gift.ToString()), 18.f, bGift ? Teal : InkDim);
}

void UGloamCompanionPage::DrawGear(FGloamGui& G, const UGloamHero& Who) const
{
	using namespace GloamStyle;
	using namespace GloamCompanionPageLocal;
	const int32 Count = GloamCompanions::Places(Shown);
	const float Wide = (RightEnd - Right0 - 24.f) * 0.5f;
	const float Top = 820.f;
	for (int32 Place = 0; Place < Count; ++Place)
	{
		const FSlateRect R = Box(Right0 + Place * (Wide + 24.f), Top, Wide, 164.f);
		const int32 Id = GearBase + Place;
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 12.f, CutTL | CutBR);
		const FGloamItem& Item = GloamCompanions::GearAt(Who.Data(), Shown, Place);
		if (Item.IsValid())
		{
			G.Fit(FSlateRect(R.Left + 18.f, R.Top + 8.f, R.Right - 110.f, R.Top + 40.f), GloamHeroParts::NameOf(Item), 20.f, GloamRarityColour(Item.Rarity), EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(R.Right - 104.f, R.Top + 8.f, R.Right - 16.f, R.Top + 40.f), PlaceName(Shown, Place), 15.f, InkDim, EGloamAlign::Right);
			G.ItemLines(FSlateRect(R.Left + 18.f, R.Top + 44.f, R.Right - 16.f, R.Bottom - 10.f), Item, false);
		}
		else
		{
			G.Fit(FSlateRect(R.Left + 18.f, R.Top + 8.f, R.Right - 16.f, R.Top + 44.f), PlaceName(Shown, Place), 22.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
			G.ParaIn(FSlateRect(R.Left + 18.f, R.Top + 50.f, R.Right - 16.f, R.Bottom - 12.f), GloamCompanions::Row(Shown).bAnimal
				? TEXT("Empty. An amulet makes a good collar. Its level counts, its lines count half.") : TEXT("Empty. Whatever you could wear yourself. Its level counts, its lines count half."), 17.f, InkDim);
		}
		if (bLit) { G.FocusFrame(R, 12.f); }
	}
}

void UGloamCompanionPage::DrawList(FGloamGui& G, const UGloamHero& Who)
{
	using namespace GloamStyle;
	using namespace GloamCompanionPageLocal;
	const FGloamCompanionRow& Row = GloamCompanions::Row(Shown);
	const FGloamCompanionStrength Now = GloamCompanions::Strength(Who.Data(), Shown);
	G.Heading(Right0, 240.f, FString::Printf(TEXT("%s for %s"), PlaceName(Shown, Picking), *Row.Short.ToString()));
	const FSlateRect View(Right0, 300.f, RightEnd, 984.f);
	const int32 At = G.Focus - ListBase;
	if (Fitting.IsValidIndex(At)) { Sliding.Show(At * (RowHigh + 8.f), At * (RowHigh + 8.f) + RowHigh, View.Bottom - View.Top); }
	G.BeginScroll(View);
	for (int32 Index = 0; Index < Fitting.Num(); ++Index)
	{
		const FSlateRect R = Box(View.Left, View.Top + Index * (RowHigh + 8.f) - Sliding.Now, View.Right - View.Left - 14.f, RowHigh);
		if (R.Bottom < View.Top || R.Top > View.Bottom) { G.Hot(ListBase + Index, R); continue; }
		const FGloamItem& Item = GloamHeroParts::PackItem(Who, Fitting[Index]);
		const int32 Id = ListBase + Index;
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 12.f, CutTL | CutBR);
		G.Fit(FSlateRect(R.Left + 18.f, R.Top + 4.f, R.Left + 430.f, R.Top + 40.f), GloamHeroParts::NameOf(Item), 20.f, GloamRarityColour(Item.Rarity), EGloamAlign::Left, EGloamFace::Bold);
		const FGloamCompanionStrength Then = GloamCompanions::StrengthWith(Who.Data(), Shown, Picking, Item);
		const auto Change = [&G, &R](float Right, const TCHAR* Name, float Before, float After)
		{
			const float Share = After / FMath::Max(Before, 0.01f) - 1.f;
			const FLinearColor Colour = Share > 0.004f ? Teal : Share < -0.004f ? Worse : InkDim;
			G.Fit(FSlateRect(Right - 150.f, R.Top + 52.f, Right, R.Bottom - 8.f), FString(Name) + TEXT(" ") + GloamStyle::SignedPercent(Share), 17.f, Colour, EGloamAlign::Right, EGloamFace::Bold);
		};
		G.Fit(FSlateRect(R.Left + 18.f, R.Top + 46.f, R.Left + 200.f, R.Bottom - 8.f), FString::Printf(TEXT("level %d"), Item.ItemLevel), 16.f, InkDim);
		Change(R.Left + 350.f, TEXT("harm"), Now.Damage * Now.Pace, Then.Damage * Then.Pace);
		Change(R.Left + 510.f, TEXT("health"), Now.Health, Then.Health);
		G.ItemLines(FSlateRect(R.Left + 540.f, R.Top + 6.f, R.Right - 14.f, R.Bottom - 6.f), Item, false);
		if (bLit) { G.FocusFrame(R, 12.f); }
	}
	G.EndScroll(View, Sliding, Fitting.Num() * (RowHigh + 8.f));
}

void UGloamCompanionPage::Draw(FGloamGui& G)
{
	GloamHeroParts::Dark(G);
	const UGloamHero* Me = Hero();
	G.Heading(48.f, 38.f, TEXT("Company"));
	if (!Me)
	{
		G.Prompts({ { EGloamKey::Back, TEXT("Back") } });
		return;
	}
	DrawFaces(G);
	DrawFigure(G);
	const bool bKnown = IsKnown();
	if (!bKnown) { DrawUnknown(G); }
	else if (Picking >= 0) { DrawList(G, *Me); }
	else
	{
		DrawKnown(G, *Me);
		DrawGear(G, *Me);
	}

	const UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(Host);
	const bool bHome = Keeper && Keeper->MayChoose();
	const bool bWith = Me->Data().With == Shown;
	const bool bGear = G.Focus >= GearBase && G.Focus < GearBase + 2;
	TArray<FGloamPrompt> Row;
	if (Picking >= 0) { Row.Add({ EGloamKey::Accept, TEXT("Give this one"), 0.f, false }); }
	else if (bKnown && bGear)
	{
		Row.Add({ EGloamKey::Accept, TEXT("Choose from the satchel"), 0.f, false });
		if (GloamCompanions::GearAt(Me->Data(), Shown, G.Focus - GearBase).IsValid()) { Row.Add({ EGloamKey::Act, TEXT("Take back") }); }
	}
	else if (bKnown && bHome && !bWith) { Row.Add({ EGloamKey::Accept, TEXT("Come along"), 0.f, false }); }
	if (Picking < 0 && bHome && bWith) { Row.Add({ EGloamKey::Mark, TEXT("Stay here") }); }
	if (Picking < 0 && !bGear) { Row.Add({ EGloamKey::Act, TEXT("Trust, young ones, jobs") }); }
	Row.Add({ EGloamKey::Prev, TEXT("Before") });
	Row.Add({ EGloamKey::Next, TEXT("Next") });
	Row.Add({ EGloamKey::Back, Picking >= 0 || bGear ? TEXT("Up") : TEXT("Back") });
	G.Prompts(Row);
}

TSharedPtr<FGloamPage> MakeGloamCompanionPage() { return MakeShared<UGloamCompanionPage>(); }
