// Saved builds: three hooks, or four. A puts one on, X writes down what the hero is now, LT clears a hook.
#include "Ui/GloamLifePages.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamBuilds.h"
#include "Rules/GloamPaths.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamStyle.h"
#include "Ui/GloamWidgets.h"
#include "World/GloamCamp.h"
#include "World/GloamTradesHand.h"

namespace GloamBuildsPageLocal
{
	using namespace GloamStyle;

	constexpr int32 HookBase = 1;

	const FGloamItem* ThingOf(const FGloamHeroSave& Data, const FGuid& Id)
	{
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Data.Worn) { if (Pair.Value.IsValid() && Pair.Value.Id == Id) { return &Pair.Value; } }
		return Data.Pack.FindByPredicate([&Id](const FGloamItem& One) { return One.IsValid() && One.Id == Id; });
	}

	class FBuildsPage : public FGloamPage
	{
	public:
		virtual void Opened() override { Read(); }
		virtual int32 FirstFocus() const override { return HookBase; }
		virtual bool KeepsPlace() const override { return false; }

		virtual void Accept(int32 Id, bool bByPad) override
		{
			const int32 Place = Id - HookBase;
			UGloamHero* Who = Hero();
			if (!Who || !Hooks.IsValidIndex(Place)) { return; }
			if (!Hooks[Place].bKept) { Keep(Place); return; }
			if (Hooks[Place].bOn) { Deny(TEXT("You are this already.")); return; }
			if (!AtHome()) { Deny(TEXT("There is no time for that here. At the Mooring there is, and at a fire where you plan.")); return; }
			GloamBuilds::FReport Report;
			if (!Who->Change([Place, &Report](FGloamHeroSave& Data) { Report = GloamBuilds::PutOn(Data, Place); return Report.bDone; }))
			{
				Deny(Report.Refused.ToString());
				return;
			}
			Cue(EGloamCue::SetComplete);
			Saved();
			Say(Report.Missing.Num() > 0 || Report.LensesMissing > 0 ? FString::Printf(TEXT("%s, but not all of it is still there"), *Hooks[Place].Name) : Hooks[Place].Name, Amber);
		}

		virtual void Press(EGloamKey Key) override
		{
			const int32 Place = FocusNow() - HookBase;
			if (!Hooks.IsValidIndex(Place)) { return; }
			if (Key == EGloamKey::Act)
			{
				if (!Hooks[Place].bKept || Hooks[Place].bOn) { Keep(Place); return; }
				Ask(TEXT("Write over it?"), FString::Printf(TEXT("%s is taken from this hook, and what you are now is hung on it. No thing is lost."), *Hooks[Place].Name),
					{ { TEXT("Write over it"), [this, Place]() { Keep(Place); } }, { TEXT("Leave it"), nullptr } });
			}
			else if (Key == EGloamKey::Drop && Hooks[Place].bKept)
			{
				Ask(TEXT("Clear this hook?"), TEXT("Only the note goes. The things and the points stay where they are."),
					{ { TEXT("Clear it"), [this, Place]()
					{
						UGloamHero* Who = Hero();
						if (Who && Who->Change([Place](FGloamHeroSave& Data) { return GloamBuilds::Drop(Data, Place); })) { Cue(EGloamCue::UiMove); Saved(); }
					} }, { TEXT("Leave it"), nullptr } });
			}
		}

		virtual void Draw(FGloamGui& G) override
		{
			GloamHeroParts::Dark(G);
			G.Heading(48.f, 34.f, TEXT("Saved builds"), 34.f);
			G.Rule(54.f, 100.f, 760.f);
			const UGloamHero* Who = Hero();
			if (!Who) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			G.ParaIn(FSlateRect(48.f, 116.f, 1872.f, 160.f), TEXT("Gear, points, skills, paths, lenses, masteries and marks, all changed at once, for nothing. Never your origin, your habits or your scars."), 20.f, InkDim);
			for (int32 Place = 0; Place < Hooks.Num(); ++Place) { DrawHook(G, Place, Box(48.f, 178.f + Place * 206.f, 700.f, 190.f)); }
			if (Hooks.Num() < 4) { G.Fit(Box(48.f, 178.f + Hooks.Num() * 206.f, 700.f, 60.f), TEXT("A fourth hook hangs behind 70 points of Clarity"), 19.f, InkDim, EGloamAlign::Centre); }
			const int32 At = G.Focus - HookBase;
			if (Hooks.IsValidIndex(At)) { DrawTold(G, Who->Data(), At, FSlateRect(776.f, 178.f, 1872.f, 988.f)); }
			TArray<FGloamPrompt> Row;
			if (Hooks.IsValidIndex(At))
			{
				if (!Hooks[At].bKept) { Row.Add({ EGloamKey::Accept, TEXT("Keep what you are now"), 0.f, false }); }
				else
				{
					if (!Hooks[At].bOn && AtHome()) { Row.Add({ EGloamKey::Accept, TEXT("Put it on"), 0.f, false }); }
					Row.Add({ EGloamKey::Act, TEXT("Keep what you are now") });
					Row.Add({ EGloamKey::Drop, TEXT("Clear it") });
				}
			}
			Row.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(Row);
		}

	private:
		struct FHook
		{
			FString Name;
			bool bKept = false;
			bool bOn = false;
			GloamBuilds::FReport Report;
		};

		// At the Mooring, or at a fire that burns and where he plans (6-B5).
		bool AtHome() const
		{
			const AGloamGameMode* Delve = Mode();
			if (!Delve || Delve->IsAtMooring()) { return Delve != nullptr; }
			const AGloamCamp* Fire = AGloamCamp::Find(Host);
			const UGloamHero* Who = Hero();
			return Fire && Who && Fire->State() == AGloamCamp::EState::Burning && FGloamTradesHand::Of(*Who).CampActs.Contains(GloamCampRules::Plan);
		}

		// Looking a build over works it out on a copy of the hero: once when the page opens and after every change, never while drawing.
		void Read()
		{
			Hooks.Reset();
			const UGloamHero* Who = Hero();
			const UGloamGameInstance* Owner = Game();
			if (!Who || !Owner || Owner->IsLent()) { return; }
			for (int32 Place = 0; Place < GloamBuilds::Places(Who->Data()); ++Place)
			{
				FHook& One = Hooks.AddDefaulted_GetRef();
				const FGloamSavedBuild* Build = GloamBuilds::At(Who->Data(), Place);
				if (!Build) { continue; }
				One.bKept = true;
				One.Name = Build->Name;
				One.bOn = GloamBuilds::IsOn(Who->Data(), Place);
				One.Report = GloamBuilds::Look(Who->Data(), Place);
			}
		}

		void Saved()
		{
			if (UGloamGameInstance* Owner = Game()) { Owner->SaveHero(false); }
			Read();
		}

		void Keep(int32 Place)
		{
			UGloamHero* Who = Hero();
			const UGloamGameInstance* Owner = Game();
			if (!Who || !Owner || Owner->IsLent() || !Who->Change([Place](FGloamHeroSave& Data) { return GloamBuilds::Keep(Data, Place); })) { Deny(); return; }
			Cue(EGloamCue::UiEquip);
			Saved();
		}

		void DrawHook(FGloamGui& G, int32 Place, const FSlateRect& R)
		{
			const FHook& One = Hooks[Place];
			const int32 Id = HookBase + Place;
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			G.Plate(R, bLit ? Lit : Raised, One.bOn ? Amber : bLit ? Brass : BrassDim, 22.f, CutTL | CutBR);
			G.Fit(Box(R.Left + 24.f, R.Top, 80.f, R.Bottom - R.Top), FString::FromInt(Place + 1), 54.f, One.bKept ? Brass : BrassDim, EGloamAlign::Centre, EGloamFace::Bold);
			const float X = R.Left + 128.f;
			const float Right = R.Right - 28.f;
			if (!One.bKept) { G.Fit(FSlateRect(X, R.Top, Right, R.Bottom), TEXT("An empty hook"), 26.f, InkDim); }
			else
			{
				G.Fit(FSlateRect(X, R.Top + 26.f, Right, R.Top + 78.f), One.Name, 32.f, One.bOn ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
				const int32 Gone = One.Report.Missing.Num() + One.Report.LensesMissing;
				const FString Line = One.bOn ? FString(TEXT("This is what you are now")) : !One.Report.bDone ? One.Report.Refused.ToString()
					: Gone > 0 ? FString::Printf(TEXT("%d %s gone from it"), Gone, Gone == 1 ? TEXT("thing is") : TEXT("things are")) : FString(TEXT("Everything is there"));
				G.ParaIn(FSlateRect(X, R.Top + 88.f, Right, R.Bottom - 18.f), Line, 20.f, One.bOn ? Brass : Gone > 0 || !One.Report.bDone ? Worse : InkDim);
			}
			if (bLit) { G.FocusFrame(R, 24.f); }
		}

		void DrawTold(FGloamGui& G, const FGloamHeroSave& Data, int32 Place, const FSlateRect& R)
		{
			G.Plate(R, GloamStyle::Plate, BrassDim, 26.f, CutTL | CutBR);
			const float X = R.Left + 36.f;
			const float Right = R.Right - 36.f;
			const FGloamSavedBuild* Build = GloamBuilds::At(Data, Place);
			if (!Build)
			{
				G.ParaIn(FSlateRect(X, R.Top + 40.f, Right, R.Top + 220.f), TEXT("Keep yourself here as you are now: what you wear, how your points are spent, your skills and their paths. Then try something else, and come back whenever you like."), 22.f, Ink);
				return;
			}
			// Gear on the left, everything that is spent on the right.
			const float Half = (X + Right) * 0.5f;
			G.Fit(FSlateRect(X, R.Top + 20.f, Half, R.Top + 56.f), TEXT("Worn"), 22.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			float Y = R.Top + 66.f;
			for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
			{
				const EGloamSlot Slot = static_cast<EGloamSlot>(Index);
				const FGuid* Id = Build->Gear.Find(Slot);
				const FGloamItem* Thing = Id ? ThingOf(Data, *Id) : nullptr;
				const FSlateRect Line(X, Y, Half - 20.f, Y + 52.f);
				G.Rect(FSlateRect(Line.Left, Line.Bottom - 1.f, Line.Right, Line.Bottom), BrassDim);
				G.Fit(FSlateRect(Line.Left, Line.Top, Line.Left + 118.f, Line.Bottom), GloamRules::SlotName(Slot).ToString(), 17.f, InkDim);
				const FSlateRect What(Line.Left + 126.f, Line.Top, Line.Right, Line.Bottom);
				if (Thing) { G.Fit(What, GloamHeroParts::NameOf(*Thing), 20.f, GloamRarityColour(Thing->Rarity)); }
				else { G.Fit(What, Id ? TEXT("no longer yours") : TEXT("nothing"), 19.f, Id ? Coral : InkDim); }
				Y += 56.f;
			}
			const float Left = Half + 20.f;
			G.Fit(FSlateRect(Left, R.Top + 20.f, Right, R.Top + 56.f), TEXT("Spent"), 22.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			constexpr int32 Attributes = GloamCount<EGloamAttribute>();
			constexpr int32 PerColumn = (Attributes + 1) / 2;
			const float Width = (Right - Left - 24.f) * 0.5f;
			for (int32 Index = 0; Index < Attributes; ++Index)
			{
				const EGloamAttribute Which = static_cast<EGloamAttribute>(Index);
				const int32 Then = Build->Attributes.FindRef(Which);
				const int32 Now = Data.Attributes.FindRef(Which);
				const float L = Left + (Index / PerColumn) * (Width + 24.f);
				const float Top = R.Top + 63.f + (Index % PerColumn) * 35.f;
				G.Fit(Box(L, Top, Width * 0.48f, 32.f), GloamRules::AttributeName(Which).ToString(), 18.f, Ink);
				G.Fit(Box(L + Width * 0.5f, Top, Width * 0.5f, 32.f), Then == Now ? FString::FromInt(Then) :
					FString::Printf(TEXT("%d, now %d"), Then, Now), 18.f, Then == Now ? InkDim : Amber, EGloamAlign::Right);
				G.Rect(Box(L, Top + 33.f, Width, 1.f), BrassDim);
			}
			Y = R.Top + 63.f + PerColumn * 35.f;
			// A dual calling may have all eight native skills and three borrowed ones.
			TArray<TPair<EGloamSpell, int32>> Ranks;
			for (const TPair<EGloamSpell, int32>& Pair : Build->SpellRanks) { if (Pair.Value > 0) { Ranks.Add(Pair); } }
			Ranks.StableSort([](const TPair<EGloamSpell, int32>& A, const TPair<EGloamSpell, int32>& B) { return A.Value > B.Value; });
			G.Fit(FSlateRect(Left, Y + 2.f, Right, Y + 37.f), TEXT("Skills and paths"), 19.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			Y += 40.f;
			const float Step = FMath::Min(42.f, (R.Bottom - 91.f - Y) / FMath::Max(1, Ranks.Num()));
			for (const TPair<EGloamSpell, int32>& Rank : Ranks)
			{
				const FSlateRect Art = Box(Left, Y + 1.f, Step - 3.f, Step - 3.f);
				G.SpellPicture(Rank.Key, Art);
				const int32 Path = Build->Paths.FindRef(Rank.Key);
				G.Fit(FSlateRect(Left + 46.f, Y, Right - 130.f, Y + Step), GloamRules::Spell(Rank.Key).Name.ToString(), 19.f, Ink);
				G.Fit(FSlateRect(Right - 130.f, Y, Right, Y + Step), Path > 0 ? FString::Printf(TEXT("%d, path %d"), Rank.Value, Path) : FString::FromInt(Rank.Value), 19.f, InkDim, EGloamAlign::Right);
				Y += Step;
			}
			const GloamBuilds::FReport& Report = Hooks[Place].Report;
			FString Notes;
			if (Report.LensesMissing > 0) { Notes += FString::Printf(TEXT("%d %s no longer there. "), Report.LensesMissing, Report.LensesMissing == 1 ? TEXT("lens is") : TEXT("lenses are")); }
			if (Report.PointsOver > 0) { Notes += FString::Printf(TEXT("You have grown since: %d %s left to spend. "), Report.PointsOver, Report.PointsOver == 1 ? TEXT("point is") : TEXT("points are")); }
			if (Report.bBorrowed) { Notes += TEXT("It was made with another second calling, so its borrowed skills stay out."); }
			if (!Notes.IsEmpty()) { G.ParaIn(FSlateRect(X, R.Bottom - 84.f, Right, R.Bottom - 20.f), Notes, 19.f, Amber); }
		}

		TArray<FHook> Hooks;
	};
}

TSharedPtr<FGloamPage> MakeGloamBuildsPage() { return MakeShared<GloamBuildsPageLocal::FBuildsPage>(); }
