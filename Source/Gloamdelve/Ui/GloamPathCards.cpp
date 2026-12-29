#include "Ui/GloamPathCards.h"
#include "Rules/GloamReach.h"

#include "EngineUtils.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "World/GloamUsable.h"
#include "GloamWizard.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamPathRowsHarrier.h"
#include "Rules/GloamPathRowsWizard.h"
#include "Rules/GloamPaths.h"
#include "Rules/GloamPathsWick.h"
#include "Rules/GloamPathsWright.h"
#include "Rules/GloamWardenPathRules.h"
#include "Ui/GloamHeroParts.h"

namespace GloamPathCardsLocal
{
	using namespace GloamStyle;

	const TCHAR* const CaseNames[] = { TEXT("One large foe"), TEXT("Eight all round you"), TEXT("Six in a passage") };

	EGloamHeroClass OwnerOf(EGloamSpell Spell)
	{
		for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
		{
			const EGloamHeroClass Which = static_cast<EGloamHeroClass>(i);
			for (const EGloamSpell Each : GloamRules::Class(Which).Spells) { if (Each == Spell) { return Which; } }
		}
		return EGloamHeroClass::Count;
	}

	float Clean(float Share) { return FMath::IsFinite(Share) ? FMath::Clamp(Share, -0.99f, 9.99f) : 0.f; }
}

FString GloamPathCards::FWorth::Words() const
{
	return Detail.IsEmpty()?GloamPathCards::ShareWords(Share):Detail;
}

TArray<GloamPathCards::FWorth> GloamPathCards::Worth(EGloamSpell Spell, int32 Path, int32 Rank)
{
	using namespace GloamPathCardsLocal;
	TArray<FWorth> List;
	if (Path < 1 || !GloamPaths::IsThere(Spell, Path) || Spell == EGloamSpell::LensWard) { return List; }
	Rank = FMath::Clamp(Rank, GloamPaths::FirstRank, GloamConst::MaxRank);
	if (Spell == EGloamSpell::GlassLance)
	{
		// The first skill that had paths is reckoned blow by blow.
		const FGloamSpellNumbers Old = GloamRules::SpellNumbers(Spell, Rank);
		const FGloamPathTally Was = GloamPaths::Against(Old, GloamPaths::Row(Spell, 0), 10.f);
		const FGloamPathTally Now = GloamPaths::Against(Old, GloamPaths::Row(Spell, Path), 10.f);
		List.Add({ CaseNames[0], Clean(Now.Damage / FMath::Max(Was.Damage, 0.01f) - 1.f) });
		return List;
	}
	const EGloamHeroClass Owner = OwnerOf(Spell);
	if (Owner >= EGloamHeroClass::Tidecaller && Owner < EGloamHeroClass::Count)
	{
		// Give exact changes to the hit, duration or footprint. Conditional damage is
		// labelled with the condition, since two waves can hit quite different foes.
		using S = EGloamSpell;
		const FGloamPathNumbers& Change = GloamPaths::Row(Spell, Path).Numbers;
		const FGloamSpellNumbers Base = GloamRules::SpellNumbers(Spell, Rank);
		const bool bA = Path == 1;
		const float D = Change.Damage;
		const auto Show = [&List](const TCHAR* Name, float Ratio)
		{
			List.Add({ FString(Name), Clean(Ratio - 1.f) });
		};
		if (Change.Range != 1.f) { Show(TEXT("Reach"), Change.Range); }
		if (Change.Radius != 1.f) { Show(Spell == S::RootKnot ? TEXT("Width") : TEXT("Radius"), Change.Radius); }
		if (GloamReach::Is(Spell))
		{
			// A second hit is conditional, so avoid claiming that the whole
			// skill does double damage to a single target.
			if (D!=1.f) { Show(TEXT("Damage per hit"),D); }
			switch (GloamReach::Technique(Spell).Form)
			{
#define GLOAM_PATH(Form,First,ValueA,Second,ValueB) case GloamReach::EForm::Form: List.Add({FString(bA?TEXT(First):TEXT(Second)),0.f,FString(bA?TEXT(ValueA):TEXT(ValueB))}); break;
#include "Ui/GloamPathChanges.inl"
#undef GLOAM_PATH
			}
			return List;
		}
		switch (Spell)
		{
		case S::SaltNeedle:  Show(bA ? TEXT("Both passes") : TEXT("All three shards"), D * (bA ? 2.f : 3.f)); break;
		case S::BriarArrow:  Show(bA ? TEXT("All three arrows") : TEXT("Both passes"), D * (bA ? 3.f : 2.f)); break;
		case S::CinderFan:   if (bA) { Show(TEXT("Both passes"), D * 2.f); } break;
		case S::PaleRiders:  Show(bA ? TEXT("Both passes") : TEXT("All riders"), D * (bA ? 2.f : (Base.Count + 2.f) / Base.Count)); break;
		case S::SporeFlight: if (bA) { Show(TEXT("All spores"), D * (Base.Count + 3.f) / Base.Count); } break;
		case S::ForgeBlow:   Show(bA ? TEXT("Both strokes") : TEXT("Swing angle"), bA ? D * 2.f : 360.f / 128.f); break;
		case S::ArcKnife:    Show(TEXT("Swing angle"), (bA ? 62.f : 360.f) / 114.f); break;
		case S::SeedBurst:   if (!bA) { Show(TEXT("Both bursts"), D * 1.6f); } break;
		case S::Undertow:    if (!bA) { Show(TEXT("All lashes"), D * 5.f / 3.f); } break;
		case S::BoneChime:   if (!bA) { Show(TEXT("Both chimes"), D * 1.65f); } break;
		case S::Moonwell:    if (!bA) { Show(TEXT("Damage each second"), D * 2.f); } break;
		case S::FurnaceMarch:Show(bA ? TEXT("Every flash lands") : TEXT("March speed"), bA ? D * 1.5f : 1.55f / 1.25f); break;
		case S::FoamMantle:
		case S::Shroud:
			if (bA) { Show(TEXT("Ward strength"), Spell == S::Shroud ? 0.38f / 0.25f : 0.32f / 0.2f); }
			else { Show(TEXT("Both bursts"), D * 2.f); }
			break;
		case S::StaticVeil:  if (bA) { Show(TEXT("Incoming harm"), 0.5f / 0.7f); } break;
		case S::RimeLattice: Show(bA ? TEXT("Both prisons") : TEXT("Time rooted"), bA ? D * 2.f : 2.f); break;
		case S::SoundingBell:
		case S::WakeFlame:
		case S::IronApron:
		case S::Quench:
		case S::RootKnot:
		case S::LastRites:   if (bA) { Show(TEXT("Both hits land"), D * 2.f); } break;
		case S::BoreWave:
		case S::AnvilDrop:
		case S::WildOrchard:
		case S::Thunderclap:
		case S::BallLightning:
		case S::SoulThread:
		case S::MourningPool:if (!bA) { Show(TEXT("Both hits land"), D * 2.f); } break;
		case S::CanopyFall:  if (bA) { Show(TEXT("All three blasts"), D * 3.f); } break;
		case S::WhiteHeat:   Show(bA ? TEXT("Both blasts") : TEXT("All four blasts"), D * (bA ? 2.f : 4.f)); break;
		case S::SkyBreak:    if (bA) { Show(TEXT("Number of bolts"), (Base.Count + 4.f) / Base.Count); } break;
		case S::FuneralPyre: if (!bA) { Show(TEXT("All eruptions"), D * (1.5f + 0.65f) / 1.5f); } break;
		default: break;
		}
		if (List.IsEmpty() || D != 1.f) { Show(TEXT("Damage per hit"), D); }
		return List;
	}
	if (Owner == EGloamHeroClass::Clockwright)
	{
		for (const bool bGood : { true, false })
		{
			FString Name = GloamPathsWright::CaseOf(Spell, Path, bGood);
			if (Name.IsEmpty()) { continue; }
			Name[0] = FChar::ToUpper(Name[0]);
			List.Add({ MoveTemp(Name), Clean(GloamPathsWright::Bout(Spell, Path, Rank, bGood).Share()) });
		}
		return List;
	}
	for (int32 i = 0; i < UE_ARRAY_COUNT(CaseNames); ++i)
	{
		float Ratio = 1.f;
		switch (Owner)
		{
		case EGloamHeroClass::Wizard:     Ratio = GloamWizardWays::Worth(Spell, Path, Rank, static_cast<EGloamWizardCase>(i)); break;
		case EGloamHeroClass::Wickblade:  Ratio = GloamWickWays::Worth(Spell, Path, Rank, static_cast<EGloamWickCase>(i)); break;
		case EGloamHeroClass::Bellwarden: Ratio = GloamWardenWays::Worth(Spell, Path, Rank, static_cast<GloamWardenWays::ECase>(i)); break;
		case EGloamHeroClass::Harrier:
		{
			const EGloamHarrierCase Case = static_cast<EGloamHarrierCase>(i);
			Ratio = Spell != EGloamSpell::SmokeLamp ? GloamHarrierWays::Worth(Spell, Path, Rank, Case)
				: GloamHarrierWays::SmokeWorth(Path, Rank, Case) / FMath::Max(GloamHarrierWays::SmokeWorth(0, Rank, Case), 0.01f);
			break;
		}
		default: return List;
		}
		List.Add({ CaseNames[i], Clean(Ratio - 1.f) });
	}
	return List;
}

FString GloamPathCards::ShareWords(float Share)
{
	const int32 Points = FMath::RoundToInt(Share * 100.f);
	return Points == 0 ? FString(TEXT("the same")) : FString::Printf(TEXT("%+d%%"), Points);
}

FName GloamPathCards::Icon(const FGloamPathInfo& Path)
{
	return Path.Id.IsNone() ? FName() : FName(*(TEXT("T_Icon_Path_") + Path.Id.ToString()));
}

void GloamPathCards::Picture(FGloamGui& G, const FGloamPathInfo& Path, const FSlateRect& R, float A)
{
	using namespace GloamPathCardsLocal;
	const FName Name = Icon(Path);
	if (!Name.IsNone() && G.HasPicture(Name)) { G.Picture(Name, FString(), R, Brass, A); return; }
	G.SpellPicture(Path.Spell, R, A * 0.8f);
	if (Path.Path <= 0) { return; }
	const float Side = R.Right - R.Left;
	const FVector2f At(R.Right - Side * 0.16f, R.Bottom - Side * 0.16f);
	G.Disc(At, Side * 0.17f, WithAlpha(Night, A));
	for (int32 i = 0; i < Path.Path; ++i)
	{
		G.Disc(At + FVector2f((i - (Path.Path - 1) * 0.5f) * Side * 0.13f, 0.f), Side * 0.05f, WithAlpha(Amber, A));
	}
}

void GloamPathCards::Fork(FGloamPainter& G, const FVector2f& Middle, float Size, const FLinearColor& Tone)
{
	using namespace GloamPathCardsLocal;
	const FVector2f Split = Middle + FVector2f(0.f, Size * 0.15f);
	const float Thick = FMath::Max(2.f, Size * 0.2f);
	G.Disc(Middle, Size * 1.35f, WithAlpha(Night, 0.86f));
	G.Line(Middle + FVector2f(0.f, Size), Split, Tone, Thick);
	G.Line(Split, Middle + FVector2f(-Size * 0.75f, -Size * 0.8f), Tone, Thick);
	G.Line(Split, Middle + FVector2f(Size * 0.75f, -Size * 0.8f), Tone, Thick);
}

bool GloamPathCards::AtBench(const AGloamWizard* Wizard)
{
	const UWorld* World = Wizard ? Wizard->GetWorld() : nullptr;
	if (!World) { return false; }
	for (TActorIterator<AGloamUsable> It(World); It; ++It)
	{
		if (It->GetKind() == EGloamUsable::TinkersBench
			&& FVector::Dist2D(It->GetActorLocation(), Wizard->GetActorLocation()) <= It->GetReach() + 60.0) { return true; }
	}
	return false;
}

bool GloamPathCards::MayChange(const AGloamGameMode* Mode, const AGloamWizard* Wizard, EGloamScreen From)
{
	const UGloamHero* Hero = Wizard ? UGloamGameInstance::HeroOf(Wizard) : nullptr;
	return From == EGloamScreen::Bench || (Mode && Mode->IsAtMooring()) || (Hero && GloamErrands::PathsAnywhere(Hero->Data())) || AtBench(Wizard);
}

namespace GloamPathCardsLocal
{
	void DrawCard(FGloamGui& G, const UGloamHero& Who, const FGloamPathInfo& Row, const FSlateRect& R, int32 Id, bool bMayChange)
	{
		using namespace GloamPathCards;
		const int32 Chosen = GloamPaths::Chosen(Who.Data(), Row.Spell);
		const bool bOn = Chosen == Row.Path;
		const bool bLit = G.Is(Id);
		G.Hot(Id, R);
		G.Plate(R, bLit ? Lit : Raised, bOn ? Amber : bLit ? Brass : BrassDim, 18.f, CutTL | CutBR, bOn ? 3.f : 2.f);
		const float X = R.Left + 24.f;
		const float Right = R.Right - 24.f;
		const float Mid = (R.Left + R.Right) * 0.5f;

		if (bLit) { for (int32 i = 3; i > 0; --i) { G.Disc(FVector2f(Mid, R.Top + 72.f), 28.f * i, WithAlpha(Amber, 0.03f)); } }
		Picture(G, Row, Box(Mid - 54.f, R.Top + 18.f, 108.f, 108.f), bLit || bOn ? 1.f : 0.75f);
		G.Fit(FSlateRect(X, R.Top + 134.f, Right, R.Top + 174.f), Row.Name.ToString(), 27.f, bOn || bLit ? Amber : Ink, EGloamAlign::Centre, EGloamFace::Bold);
		const TCHAR* Way = Row.Way == EGloamPathWay::Held ? TEXT("Hold the button") : Row.Way == EGloamPathWay::Standing ? TEXT("Press twice") : TEXT("");
		float Y = R.Top + 180.f;
		if (*Way) { G.Fit(FSlateRect(X, Y, Right, Y + 28.f), Way, 18.f, Brass, EGloamAlign::Centre); Y += 30.f; }
		G.ParaIn(FSlateRect(X, Y, Right, Y + BlurbHigh), Row.Blurb.ToString(), BlurbSize, Ink);

		// Numbers beside the skill as it is without a path, with the lenses and the gear that the hero has now.
		Y = R.Top + 366.f;
		G.Fit(FSlateRect(X, Y, Right, Y + 28.f), TEXT("Beside the skill without a path"), 18.f, Brass);
		Y += 30.f;
		G.Rule(X + 5.f, Y, Right - X - 10.f);
		Y += 8.f;
		const float Bottom = R.Bottom - 58.f;
		const int32 Rank = FMath::Max(1, Who.RankOf(Row.Spell));
		for (const FWorth& One : Worth(Row.Spell, Row.Path, Who.Data().SpellRanks.FindRef(Row.Spell)))     // the learned rank: gear does nothing for a path
		{
			// The words of a machine's case can be long: they may take two lines, never a cut.
			const float Room = Right - X - 116.f;
			const float High = FMath::Min(56.f, FMath::Max(29.f, G.Wrap(One.Name, 18.f, Room).Num() * G.LineHigh(18.f)));
			if (Y + High > Bottom) { break; }
			G.ParaIn(FSlateRect(X, Y, X + Room, Y + High), One.Name, 18.f, Ink);
			G.Fit(FSlateRect(Right - 112.f, Y, Right, Y + 29.f), One.Words(), 19.f, !One.Detail.IsEmpty() ? Brass : One.Share > 0.005f ? Teal : One.Share < -0.005f ? Worse : InkDim, EGloamAlign::Right, EGloamFace::Bold);
			Y += High;
		}
		FGloamHeroSave Bare = GloamHeroParts::LensesOnly(Who.Data());
		Bare.Paths.Remove(Row.Spell);
		FGloamHeroSave Taken = Bare;
		Taken.Paths.Add(Row.Spell, Row.Path);
		for (const GloamHeroParts::FSkillLine& One : GloamHeroParts::SkillLines(Who, Row.Spell, Bare, Rank, Taken, Rank))
		{
			if (One.Change == 0) { continue; }
			if (Y + 29.f > Bottom) { break; }
			G.Fit(FSlateRect(X, Y, X + 214.f, Y + 29.f), One.Name, 18.f, Ink);
			G.Fit(FSlateRect(X + 218.f, Y, Right - 116.f, Y + 29.f), One.Before, 18.f, InkDim, EGloamAlign::Right);
			G.Fit(FSlateRect(Right - 112.f, Y, Right, Y + 29.f), One.After, 19.f, One.Change > 0 ? Teal : Worse, EGloamAlign::Right, EGloamFace::Bold);
			Y += 29.f;
		}
		if (Row.Spell == EGloamSpell::LensWard && Y + 29.f <= Bottom) { G.Fit(FSlateRect(X, Y, Right, Y + 29.f), TEXT("It guards, so there is no harm to compare."), 18.f, InkDim); }

		const FString State = bOn ? FString(TEXT("The path you are on")) : Chosen > 0 && !bMayChange ? FString(TEXT("Change it at the Mooring or at a bench"))
			: bLit ? FString(TEXT("Take this path")) : FString(TEXT("Open to you"));
		G.Rect(FSlateRect(R.Left + 24.f, R.Bottom - 52.f, R.Right - 24.f, R.Bottom - 50.f), BrassDim);
		G.Fit(FSlateRect(X, R.Bottom - 46.f, Right, R.Bottom - 10.f), State, 19.f, bOn ? Amber : bLit ? Teal : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
		if (bLit) { G.FocusFrame(R, 20.f); }
	}
}

void GloamPathCards::Draw(FGloamGui& G, const UGloamHero& Who, EGloamSpell Spell, const FSlateRect& R, int32 FirstId, bool bMayChange)
{
	using namespace GloamPathCardsLocal;
	for (int32 Path = 1; Path <= 2; ++Path)
	{
		if (!GloamPaths::IsThere(Spell, Path)) { continue; }
		const float X = Path == 1 ? R.Left : R.Right - CardWide;
		DrawCard(G, Who, GloamPaths::Row(Spell, Path), FSlateRect(X, R.Top, X + CardWide, R.Bottom), FirstId + Path, bMayChange);
	}
}
