// The lens tab of the hero screens, and Pell's wheel at the Mooring where lenses are ground and joined.
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamWords.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Gloamdelve.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamDiscoveries.h"

namespace GloamLensScreensLocal
{
	using namespace GloamStyle;
	using namespace GloamHeroParts;

	constexpr int32 TrayBase = 300;
	constexpr int32 TrayColumns = 10;
	constexpr float TrayCell = 68.f;
	constexpr float TrayStep = 74.f;

	bool IsTrayId(int32 Id) { return Id >= TrayBase && Id < TrayBase + GloamErrands::BigTray; }      // the larger tray; places that are not there are never drawn

	// Ninety lenses after an errand of Pell's: more columns in the room of the ten.
	int32 RoomOf(const UGloamHero* Who) { return Who ? GloamErrands::TrayRoom(Who->Data()) : GloamConst::LensTray; }
	int32 ColumnsFor(int32 Room) { return Room > GloamConst::LensTray ? 15 : TrayColumns; }

	FString LensName(const FGloamLens& Lens)
	{
		return FString::Printf(TEXT("%s, quality %d"), *GloamRules::Lens(Lens.Kind).Name.ToString(), Lens.Quality);
	}

	FString BreakWords(const FGloamLens& Lens)
	{
		return FString::Printf(TEXT("Break it for %s filings (hold)"), *Short(GloamRules::LensWorth(Lens.Quality)));
	}

	// The loose lenses, shown in order of kind and quality, so that pairs lie side by side.
	struct FTray
	{
		TArray<int32> Order;                      // shown place to index in the hero's tray

		void Refresh(const UGloamHero& Who)
		{
			const TArray<FGloamLens>& All = Who.Data().Lenses;
			Order.Reset();
			for (int32 i = 0; i < All.Num(); ++i) { if (All[i].IsValid()) { Order.Add(i); } }
			Order.StableSort([&All](int32 A, int32 B)
			{
				return All[A].Kind != All[B].Kind ? All[A].Kind < All[B].Kind : All[A].Quality > All[B].Quality;
			});
		}

		int32 IndexAt(int32 Id) const { return IsTrayId(Id) && Order.IsValidIndex(Id - TrayBase) ? Order[Id - TrayBase] : INDEX_NONE; }

		FGloamLens At(const UGloamHero& Who, int32 Id) const
		{
			const int32 Index = IndexAt(Id);
			return Who.Data().Lenses.IsValidIndex(Index) ? Who.Data().Lenses[Index] : FGloamLens();
		}

		static int32 CountAlike(const UGloamHero& Who, const FGloamLens& Lens)
		{
			int32 Count = 0;
			for (const FGloamLens& One : Who.Data().Lenses) { Count += One == Lens ? 1 : 0; }
			return Count;
		}

		static bool CanJoin(const UGloamHero& Who, const FGloamLens& Lens)
		{
			return Lens.IsValid() && Lens.Quality < GloamConst::LensQualities && CountAlike(Who, Lens) > 1;
		}

		void Draw(FGloamGui& G, const UGloamHero& Who, float X, float Y, TFunctionRef<bool(const FGloamLens&)> Usable) const
		{
			const int32 Room = GloamErrands::TrayRoom(Who.Data());
			const int32 Columns = ColumnsFor(Room);
			const float Pitch = TrayStep * TrayColumns / Columns;
			for (int32 i = 0; i < Room; ++i)
			{
				const int32 Id = TrayBase + i;
				const FSlateRect R = Box(X + (i % Columns) * Pitch, Y + (i / Columns) * TrayStep, Pitch - (TrayStep - TrayCell), TrayCell);
				G.Hot(Id, R);
				const FGloamLens Lens = At(Who, Id);
				const bool bLit = G.Is(Id);
				if (!Lens.IsValid()) { G.Plate(R, bLit ? Lit : FLinearColor(0.010f, 0.013f, 0.017f), BrassDim, 0.f, 0, 1.5f); }
				else
				{
					const bool bUsable = Usable(Lens);
					G.Plate(R, bLit ? Lit : Raised, bUsable ? WithAlpha(GloamRules::Lens(Lens.Kind).Colour, 0.8f) : BrassDim, 10.f, CutTL | CutBR, 1.5f);
					LensPicture(G, Lens, Grow(R, -5.f), bUsable ? 1.f : 0.22f);
					if (bUsable && CanJoin(Who, Lens)) { G.Disc(FVector2f(R.Right - 10.f, R.Top + 10.f), 4.f, WithAlpha(Teal, G.Pulse())); }     // has a twin
				}
				if (bLit)
				{
					if (G.HoldDone > 0.f) { G.SectorIn(R, 360.f * G.HoldDone, WithAlpha(Amber, 0.45f)); }
					G.FocusFrame(R, 10.f);
				}
			}
		}

		// Steps inside the tray. False at an edge that leads out of it.
		static bool Step(int32 Id, EGloamKey Direction, int32 Room, int32& OutId)
		{
			const int32 Columns = ColumnsFor(Room);
			int32 Column = (Id - TrayBase) % Columns;
			int32 Row = (Id - TrayBase) / Columns;
			switch (Direction)
			{
			case EGloamKey::Left:  if (Column == 0) { return false; } --Column; break;
			case EGloamKey::Right: if (Column == Columns - 1) { return false; } ++Column; break;
			case EGloamKey::Up:    if (Row == 0) { return false; } --Row; break;
			case EGloamKey::Down:  if (Row == (Room - 1) / Columns) { return false; } ++Row; break;
			default: return false;
			}
			OutId = TrayBase + Row * Columns + Column;
			return true;
		}
	};

	void DrawTrayHead(FGloamGui& G, const UGloamHero& Who, float X, float Y, float Right)
	{
		const int32 Loose = Who.Data().Lenses.Num();
		G.Fit(FSlateRect(X, Y, X + 360.f, Y + 40.f), TEXT("Loose lenses"), 24.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(FSlateRect(Right - 260.f, Y, Right, Y + 40.f), FString::Printf(TEXT("%d of %d"), Loose, GloamErrands::TrayRoom(Who.Data())), 20.f, Loose >= GloamErrands::TrayRoom(Who.Data()) ? Amber : InkDim, EGloamAlign::Right);
	}

	// A lens in words: its name, what it does, and whether it has a twin.
	float DrawLensWords(FGloamGui& G, const UGloamHero& Who, const FGloamLens& Lens, const FSlateRect& R)
	{
		LensPicture(G, Lens, Box(R.Left, R.Top, 116.f, 116.f));
		const float X = R.Left + 136.f;
		G.Fit(FSlateRect(X, R.Top, R.Right, R.Top + 40.f), LensName(Lens), 24.f, GloamRules::Lens(Lens.Kind).Colour, EGloamAlign::Left, EGloamFace::Bold);
		return R.Top + 44.f + G.Para(X, R.Top + 44.f, R.Right - X, GloamRules::LensBlurb(Lens).ToString(), 20.f, Ink, 4);
	}

	void JoinWords(FGloamGui& G, const UGloamHero& Who, const FGloamLens& Lens, float X, float Y, float Room)
	{
		const int32 Alike = FTray::CountAlike(Who, Lens);
		const FString Words = Lens.Quality >= GloamConst::LensQualities ? FString(TEXT("As fine as it can be ground."))
			: Alike > 1 ? FString::Printf(TEXT("Two alike join into quality %d. You have %d loose."), Lens.Quality + 1, Alike)
			: FString::Printf(TEXT("With another like it, it would join into quality %d."), Lens.Quality + 1);
		G.Para(X, Y, Room, Words, 18.f, FTray::CanJoin(Who, Lens) ? Teal : InkDim, 2);
	}

	// What the tab and the wheel both do with a loose lens.
	class FLooseLenses
	{
	public:
		static bool Join(UGloamHero* Who, FTray& Tray, int32 Id, FString& OutWhy)
		{
			const int32 Index = Tray.IndexAt(Id);
			if (!Who || Index == INDEX_NONE) { OutWhy = TEXT("There is no lens there."); return false; }
			const FGloamLens Lens = Who->Data().Lenses[Index];
			if (Lens.Quality >= GloamConst::LensQualities) { OutWhy = TEXT("It is as fine as it can be ground."); return false; }
			if (FTray::CountAlike(*Who, Lens) < 2) { OutWhy = TEXT("It takes two of the same kind and quality."); return false; }
			return Who->JoinLenses(Index);
		}
	};

	// ------------------------------------------------------------ The tab

	class FLensesPage : public FTabPage
	{
	public:
		virtual void Opened() override { Place = (FMath::Clamp(SkillRow(), 1, SkillRows(Hero())) - 1) * 2; }
		virtual void Closing() override { SkillRow() = Place / 2 + 1; }
		virtual bool KeepsPlace() const override { return false; }
		virtual int32 FirstFocus() const override { return PlaceBase + Place; }
		virtual float HoldFor(EGloamKey Key) const override { return Key == EGloamKey::Drop && IsTrayId(FocusNow()) ? 0.4f : 0.f; }

		// The mouse passes over other places on its way to the tray, so there only a click chooses.
		virtual void Focused(int32 Id, bool bByPad) override { if (bByPad && IsPlaceId(Id)) { Place = Id - PlaceBase; } }

		virtual void Draw(FGloamGui& G) override
		{
			const UGloamHero* Who = Hero();
			if (!Who) { Dark(G); G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			DrawFrame(G, *Who);
			Tray.Refresh(*Who);
			const int32 Rows = SkillRows(Who);
			Place = FMath::Min(Place, Rows * 2 - 1);
			for (int32 i = 0; i < Rows; ++i) { DrawSkill(G, *Who, i, SkillRowBox(Rows, i + 1, 48.f, 520.f)); }

			const EGloamSpell Spell = InRow(Place / 2);
			const int32 Spot = Place % 2;
			DrawTrayHead(G, *Who, TrayX, 116.f, TrayX + TrayColumns * TrayStep - 6.f);
			Tray.Draw(G, *Who, TrayX, TrayY, [&](const FGloamLens& One) { return MaySet(*Who, Spell, Spot, One.Kind); });

			const FGloamLens Loose = Tray.At(*Who, G.Focus);
			const FGloamLens Inside = Who->LensOn(Spell, Spot);
			DrawWords(G, *Who, Spell, Spot, IsTrayId(G.Focus) ? Loose : Inside, IsTrayId(G.Focus));
			DrawNumbers(G, *Who, Spell, Spot, Loose, Inside);
			DrawPrompts(G, *Who, Loose);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			const UGloamHero* Who = Hero();
			if (!Who) { return; }
			if (IsPlaceId(Id))
			{
				Place = Id - PlaceBase;
				if (!bByPad) { Cue(EGloamCue::UiAccept); return; }
				if (!CheckPlace(*Who)) { return; }
				// On to the tray, to the first lens that would fit.
				Tray.Refresh(*Who);
				for (int32 i = 0; i < Tray.Order.Num(); ++i)
				{
					if (MaySet(*Who, InRow(Place / 2), Place % 2, Tray.At(*Who, TrayBase + i).Kind)) { SetFocus(TrayBase + i); return; }
				}
				Deny(Tray.Order.Num() == 0 ? TEXT("There are no loose lenses. Elites, bosses and chests have them.") : TEXT("None of the loose lenses would do anything here."));
			}
			else if (IsTrayId(Id)) { Set(Id); }
			else { FTabPage::Accept(Id, bByPad); }
		}

		virtual void Press(EGloamKey Key) override
		{
			const int32 Id = FocusNow();
			if (Key == EGloamKey::Act || Key == EGloamKey::Context)
			{
				if (IsPlaceId(Id)) { Place = Id - PlaceBase; Take(); }
				else if (IsTrayId(Id)) { Join(Id); }
			}
			else if (Key == EGloamKey::Drop) { if (IsTrayId(Id)) { Break(Id); } }
			else if (Key == EGloamKey::Mark) { Go(EGloamScreen::Spells); }
			else { FTabPage::Press(Key); }
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			if (IsPlaceId(Id))
			{
				int32 Row = (Id - PlaceBase) / 2;
				int32 Spot = (Id - PlaceBase) % 2;
				switch (Direction)
				{
				case EGloamKey::Up:    Row = FMath::Max(0, Row - 1); break;
				case EGloamKey::Down:  Row = FMath::Min(SkillRows(Hero()) - 1, Row + 1); break;
				case EGloamKey::Left:  Spot = 0; break;
				case EGloamKey::Right:
					if (Spot == 1) { SetFocus(TrayBase); return true; }
					Spot = 1;
					break;
				default: return false;
				}
				SetFocus(PlaceBase + Row * 2 + Spot);
				return true;
			}
			if (!IsTrayId(Id)) { return false; }
			int32 Next = Id;
			if (FTray::Step(Id, Direction, RoomOf(Hero()), Next)) { SetFocus(Next); }
			else if (Direction == EGloamKey::Left) { SetFocus(PlaceBase + Place); }            // back to the skill that is shown
			return true;
		}

		// From the tray, B goes back to the skill first.
		virtual void Back() override
		{
			if (IsTrayId(FocusNow()) && Host && Host->IsPad()) { SetFocus(PlaceBase + Place); return; }
			FTabPage::Back();
		}

	private:
		static constexpr int32 PlaceBase = 100;                           // two for each skill
		static constexpr float TrayX = 612.f;
		static constexpr float TrayY = 160.f;

		static bool IsPlaceId(int32 Id) { return Id >= PlaceBase && Id < PlaceBase + (GloamConst::ClassSpellCount + 3) * 2; }      // three may be borrowed

		EGloamSpell InRow(int32 Row) const
		{
			const UGloamHero* Who = Hero();
			return SkillInRow(Who, FMath::Clamp(Row + 1, 1, SkillRows(Who)));
		}

		bool CheckPlace(const UGloamHero& Who) const
		{
			const EGloamSpell Spell = InRow(Place / 2);
			const int32 Open = GloamRules::LensPlaces(Who.RankOf(Spell));
			if (Open == 0) { Deny(FString::Printf(TEXT("Learn %s first."), *GloamRules::Spell(Spell).Name.ToString())); return false; }
			if (Place % 2 >= Open) { Deny(FString::Printf(TEXT("The second place opens at rank %d."), GloamConst::SecondLensRank)); return false; }
			return true;
		}

		void Set(int32 Id)
		{
			UGloamHero* Who = Hero();
			if (!Who) { return; }
			Tray.Refresh(*Who);
			const FGloamLens Lens = Tray.At(*Who, Id);
			const EGloamSpell Spell = InRow(Place / 2);
			if (!Lens.IsValid()) { Deny(); return; }
			if (!CheckPlace(*Who)) { return; }
			const FString Name = GloamRules::Spell(Spell).Name.ToString();
			if (!GloamRules::LensFits(Lens.Kind, Spell)) { Deny(FString::Printf(TEXT("%s would do nothing for %s."), *GloamRules::Lens(Lens.Kind).Name.ToString(), *Name)); return; }
			if (!MaySet(*Who, Spell, Place % 2, Lens.Kind)) { Deny(Name + TEXT(" already has one of that kind.")); return; }
			if (!Who->SetLens(Spell, Place % 2, Tray.IndexAt(Id))) { Deny(); return; }
#if !UE_BUILD_SHIPPING
			if (FParse::Param(FCommandLine::Get(), TEXT("GloamTraceElements")))
			{
				UE_LOG(LogGloam, Display, TEXT("PALETTE set %s on %s slot %d"), *GloamRules::Lens(Lens.Kind).Name.ToString(), *Name, Place%2);
			}
#endif
			Cue(EGloamCue::LensSet);
			Flash = 1.f;
			SetFocus(PlaceBase + Place);
		}

		void Take()
		{
			UGloamHero* Who = Hero();
			const EGloamSpell Spell = InRow(Place / 2);
			if (!Who || !Who->LensOn(Spell, Place % 2).IsValid()) { Deny(TEXT("There is no lens in that place.")); return; }
			if (Who->TakeLens(Spell, Place % 2)) { Cue(EGloamCue::UiEquip); }
			else { Deny(TEXT("The tray is full. Join a pair or break one.")); }
		}

		void Join(int32 Id)
		{
			UGloamHero* Who = Hero();
			if (Who) { Tray.Refresh(*Who); }
			FString Why;
			if (FLooseLenses::Join(Who, Tray, Id, Why)) { Cue(EGloamCue::LensJoin); }
			else { Deny(Why); }
		}

		void Break(int32 Id)
		{
			UGloamHero* Who = Hero();
			if (!Who) { return; }
			Tray.Refresh(*Who);
			const int32 Index = Tray.IndexAt(Id);
			const int32 Before = Who->Data().Filings;
			if (Index == INDEX_NONE || !Who->SalvageLens(Index)) { Deny(); return; }
			Cue(EGloamCue::Filings);
			Say(FString::Printf(TEXT("Broken for %s"), *GloamWords::Filings(Who->Data().Filings - Before)), Amber);
		}

		virtual void Step(float DeltaTime) override { Flash = FMath::Max(0.f, Flash - DeltaTime * 2.f); }

		void DrawSkill(FGloamGui& G, const UGloamHero& Who, int32 Row, const FSlateRect& R)
		{
			const EGloamSpell Spell = InRow(Row);
			if (Spell == EGloamSpell::None) { return; }
			const int32 Rank = Who.RankOf(Spell);
			const int32 Open = GloamRules::LensPlaces(Rank);
			const bool bHere = Place / 2 == Row;
			G.Plate(R, bHere ? FLinearColor(0.055f, 0.050f, 0.040f) : Raised, bHere ? Brass : BrassDim, 14.f, CutTL | CutBR);
			const float Tall = R.Bottom - R.Top;
			const float Middle = (R.Top + R.Bottom) * 0.5f;
			const bool bLent = Row >= GloamConst::ClassSpellCount;
			if (bLent) { G.Rect(FSlateRect(R.Left + 3.f, R.Top + 14.f, R.Left + 7.f, R.Bottom - 14.f), GloamRules::Class(Who.Data().Calling).GaugeColour); }
			G.SpellPicture(Spell, Box(R.Left + 10.f, R.Top + 9.f, Tall - 18.f, Tall - 18.f), Rank > 0 ? 1.f : 0.35f);
			G.Fit(FSlateRect(R.Left + 104.f, Middle - 35.f, R.Right - 196.f, Middle + 3.f), GloamRules::Spell(Spell).Name.ToString(), 22.f, bHere ? Amber : Rank > 0 ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(R.Left + 104.f, Middle + 3.f, R.Right - 196.f, Middle + 33.f), Rank <= 0 ? FString(TEXT("Not learned")) : bLent ? FString::Printf(TEXT("Rank %d, borrowed"), Rank) : FString::Printf(TEXT("Rank %d"), Rank), 18.f, InkDim);
			for (int32 Spot = 0; Spot < 2; ++Spot)
			{
				const int32 Id = PlaceBase + Row * 2 + Spot;
				const FVector2f At(R.Right - 142.f + Spot * 92.f, (R.Top + R.Bottom) * 0.5f);
				const float Wide = FMath::Min(38.f, Tall * 0.5f - 4.f);
				const FSlateRect Seat(At.X - Wide - 3.f, At.Y - Wide - 3.f, At.X + Wide + 3.f, At.Y + Wide + 3.f);
				G.Hot(Id, Seat);
				const bool bChosen = Id == PlaceBase + Place;
				const FGloamLens Lens = Who.LensOn(Spell, Spot);
				G.Disc(At, Wide, G.Is(Id) ? Lit : Night);
				G.Arc(At, Wide, 0.f, 360.f, bChosen ? Amber : Spot < Open ? Brass : BrassDim, bChosen ? 4.f : 2.5f);
				if (Lens.IsValid()) { LensPicture(G, Lens, FSlateRect(At.X - Wide + 7.f, At.Y - Wide + 7.f, At.X + Wide - 7.f, At.Y + Wide - 7.f)); }
				else if (Spot >= Open) { G.Lock(At, 26.f, InkDim); }
				else
				{
					G.Rect(FSlateRect(At.X - 10.f, At.Y - 1.5f, At.X + 10.f, At.Y + 1.5f), Brass);
					G.Rect(FSlateRect(At.X - 1.5f, At.Y - 10.f, At.X + 1.5f, At.Y + 10.f), Brass);
				}
				if (bChosen && Flash > 0.f) { G.Arc(At, 40.f + 22.f * (1.f - Flash), 0.f, 360.f, WithAlpha(Amber, Flash), 5.f); }
				if (G.Is(Id)) { G.FocusFrame(Seat, 18.f); }
			}
		}

		void DrawWords(FGloamGui& G, const UGloamHero& Who, EGloamSpell Spell, int32 Spot, const FGloamLens& Lens, bool bLoose)
		{
			const FSlateRect R(TrayX, 618.f, TrayX + TrayColumns * TrayStep - 6.f, 990.f);
			G.Plate(R, GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
			const FSlateRect In = Grow(R, -24.f);
			const float Room = In.Right - In.Left;
			const FString Name = GloamRules::Spell(Spell).Name.ToString();
			const int32 Rank = Who.RankOf(Spell);
			if (Lens.IsValid())
			{
				const float Used = DrawLensWords(G, Who, Lens, In);
				float Y = FMath::Max(Used, In.Top + 124.f) + 14.f;
				if (bLoose)
				{
					if (!GloamRules::LensFits(Lens.Kind, Spell)) { Y += G.Para(In.Left, Y, Room, FString::Printf(TEXT("It would do nothing for %s."), *Name), 20.f, Coral, 2) + 8.f; }
					else if (!MaySet(Who, Spell, Spot, Lens.Kind)) { Y += G.Para(In.Left, Y, Room, FString::Printf(TEXT("%s already has one of this kind. A skill never takes two."), *Name), 20.f, Coral, 2) + 8.f; }
				}
				else { Y += G.Para(In.Left, Y, Room, TEXT("Lenses go in and out for nothing, as often as you like."), 18.f, InkDim, 2) + 8.f; }
				JoinWords(G, Who, Lens, In.Left, Y, Room);
				return;
			}
			const int32 Open = GloamRules::LensPlaces(Rank);
			G.Fit(FSlateRect(In.Left, In.Top, In.Right, In.Top + 40.f), bLoose ? FString(TEXT("An empty place in the tray")) : Name, 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			const FString Words = bLoose ? FString(TEXT("Lenses fall from elites, bosses and chests, and Pell grinds new ones at the Mooring."))
				: Open == 0 ? FString(TEXT("Learn this skill first. Then it takes one lens."))
				: Spot >= Open ? FString::Printf(TEXT("The second place opens at rank %d. This skill has rank %d."), GloamConst::SecondLensRank, Rank)
				: FString(TEXT("An open place. A lens changes how this skill works. It goes in and out for nothing."));
			G.Para(In.Left, In.Top + 50.f, Room, Words, 20.f, Ink, 4);
		}

		// The skill as it is, and as it would be.
		void DrawNumbers(FGloamGui& G, const UGloamHero& Who, EGloamSpell Spell, int32 Spot, const FGloamLens& Loose, const FGloamLens& Inside)
		{
			const FSlateRect Side(1384.f, 116.f, 1872.f, 990.f);
			G.Plate(Side, GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
			const float X = Side.Left + 24.f;
			const float Right = Side.Right - 24.f;
			const int32 Rank = FMath::Max(1, Who.RankOf(Spell));
			G.SpellPicture(Spell, Box(X, 134.f, 84.f, 84.f));
			G.Fit(FSlateRect(X + 100.f, 138.f, Right, 178.f), GloamRules::Spell(Spell).Name.ToString(), 25.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(X + 100.f, 180.f, Right, 212.f), Spot == 0 ? TEXT("First place") : TEXT("Second place"), 18.f, InkDim);

			const bool bTry = IsTrayId(G.Focus) && Loose.IsValid() && MaySet(Who, Spell, Spot, Loose.Kind) && Spot < GloamRules::LensPlaces(Who.RankOf(Spell));
			const bool bWithout = !bTry && Inside.IsValid();
			FGloamHeroSave Other = LensesOnly(Who.Data());
			if (bTry || bWithout)
			{
				FGloamLensRack& Rack = Other.SetLenses.FindOrAdd(Spell);
				(Spot == 0 ? Rack.First : Rack.Second) = bTry ? Loose : FGloamLens();
			}
			// Left is always what comes first: today before the change, or the bare skill before its lens.
			const FGloamHeroSave& Left = bWithout ? Other : Who.Data();
			const FGloamHeroSave& Then = bWithout ? Who.Data() : Other;
			const TArray<FSkillLine> Lines = SkillLines(Who, Spell, Left, Rank, Then, Rank);
			const bool bTwo = bTry || bWithout;
			const float ColA = X + 316.f;
			float Y = 236.f;
			if (bTwo)
			{
				G.Fit(FSlateRect(X + 200.f, Y, ColA, Y + 28.f), bTry ? TEXT("Now") : TEXT("Without"), 18.f, InkDim, EGloamAlign::Right);
				G.Fit(FSlateRect(ColA + 10.f, Y, Right, Y + 28.f), bTry ? TEXT("With it") : TEXT("Now"), 18.f, InkDim, EGloamAlign::Right);
			}
			else { G.Fit(FSlateRect(ColA + 10.f, Y, Right, Y + 28.f), TEXT("Now"), 18.f, InkDim, EGloamAlign::Right); }
			Y += 32.f;
			G.Rule(X + 5.f, Y, Right - X);
			Y += 12.f;
			for (const FSkillLine& One : Lines)
			{
				if (Y + 40.f > Side.Bottom - 12.f) { break; }
				G.Fit(FSlateRect(X, Y, bTwo ? ColA - 98.f : ColA, Y + 40.f), One.Name, 19.f, One.Change != 0 ? Ink : FMath::Lerp(InkDim, Ink, 0.5f));
				if (bTwo) { G.Fit(FSlateRect(ColA - 94.f, Y, ColA, Y + 40.f), One.Before, 19.f, Ink, EGloamAlign::Right); }
				G.Fit(FSlateRect(ColA + 10.f, Y, Right, Y + 40.f), One.After, 20.f, One.Change == 0 ? InkDim : One.Change > 0 ? Teal : Worse, EGloamAlign::Right, EGloamFace::Bold);
				Y += 42.f;
			}
		}

		void DrawPrompts(FGloamGui& G, const UGloamHero& Who, const FGloamLens& Loose)
		{
			TArray<FGloamPrompt> List;
			if (IsPlaceId(G.Focus))
			{
				List.Add({ EGloamKey::Accept, TEXT("Choose a lens"), 0.f, false });
				if (Who.LensOn(InRow(Place / 2), Place % 2).IsValid()) { List.Add({ EGloamKey::Act, TEXT("Take it out"), 0.f, false }); }
			}
			else if (Loose.IsValid())
			{
				List.Add({ EGloamKey::Accept, TEXT("Set it"), 0.f, false });
				if (FTray::CanJoin(Who, Loose)) { List.Add({ EGloamKey::Act, TEXT("Join the pair"), 0.f, false }); }
				List.Add({ EGloamKey::Drop, BreakWords(Loose), 0.f, false });
			}
			List.Add({ EGloamKey::Mark, Who.HeroClass() == EGloamHeroClass::Wizard ? TEXT("The spell") : TEXT("The skill") });
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List);
		}

		FTray Tray;
		int32 Place = 0;                          // skill * 2 + place: where a chosen lens goes
		float Flash = 0.f;
	};

	// ------------------------------------------------------------ Pell's wheel

	class FGrinderPage : public FGloamPage
	{
	public:
		virtual int32 FirstFocus() const override { return KindBase; }
		virtual float HoldFor(EGloamKey Key) const override { return Key == EGloamKey::Drop && IsTrayId(FocusNow()) ? 0.4f : 0.f; }

		virtual void Draw(FGloamGui& G) override
		{
			Dark(G);
			const UGloamHero* Who = Hero();
			const AGloamGameMode* Delve = Mode();
			KeeperHeading(G, EGloamFolk::Pell, TEXT("The Lens Wheel"), Delve && Delve->IsAtMooring());
			if (!Who) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			const int32 Owned = Who->Data().Filings;
			Purse(G, 1872.f, 62.f, Owned);
			const auto* Goal = GloamDiscoveries::Pinned(Who->Data());
			Tray.Refresh(*Who);

			for (int32 i = 0; i < KindCount; ++i)
			{
				const FGloamLensInfo& Row = GloamRules::Lens(KindAt(i));
				const int32 Price = GloamErrands::GrindPrice(Who->Data(), KindAt(i), 1);
				const int32 Id = KindBase + i;
				const FSlateRect R = Box(48.f + (i % KindColumns) * 354.f, 128.f + (i / KindColumns) * 124.f, 342.f, 114.f);
				G.Hot(Id, R, HoldSeconds);
				const bool bLit = G.Is(Id);
				G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 16.f, CutTL | CutBR);
				FGloamLens Lens;
				Lens.Kind = KindAt(i);
				LensPicture(G, Lens, Box(R.Left + 13.f, R.Top + 12.f, 90.f, 90.f));
				G.Fit(FSlateRect(R.Left + 120.f, R.Top + 7.f, R.Right - 14.f, R.Top + 43.f), Row.Name.ToString(), 23.f, bLit ? Amber : Row.Element != EGloamElement::Count ? Row.Colour : Ink, EGloamAlign::Left, EGloamFace::Bold);
				G.Fit(FSlateRect(R.Left + 120.f, R.Top + 43.f, R.Right - 14.f, R.Top + 72.f), FString::Printf(TEXT("%s filings"), *Short(Price)), 19.f, Owned >= Price ? Brass : Worse);
				const int32 Loose = CountKind(*Who, KindAt(i));
				if (Goal && (Row.Element == Goal->A || Row.Element == Goal->B))
				{
					G.Fit(FSlateRect(R.Left + 217.f, R.Top + 72.f, R.Right - 14.f, R.Top + 100.f),
						TEXT("Pinned"), 18.f, Amber, EGloamAlign::Right, EGloamFace::Bold);
				}
				if (Loose > 0) { G.Fit(FSlateRect(R.Left + 120.f, R.Top + 72.f, R.Right - 14.f, R.Top + 100.f), FString::Printf(TEXT("%d loose"), Loose), 18.f, InkDim); }
				if (bLit)
				{
					if (G.HoldDone > 0.f) { G.Rect(FSlateRect(R.Left + 4.f, R.Bottom - 11.f, R.Left + 4.f + (R.Right - R.Left - 8.f) * G.HoldDone, R.Bottom - 4.f), Amber); }
					G.FocusFrame(R, 18.f);
				}
			}

			const float Right = TrayX + TrayColumns * TrayStep - 6.f;
			DrawTrayHead(G, *Who, TrayX, 116.f, Right);
			Tray.Draw(G, *Who, TrayX, TrayY, [](const FGloamLens&) { return true; });
			const int32 Pairs = CountPairs(*Who);
			G.Button(JoinAllId, Box(TrayX, 618.f, Right - TrayX, 72.f), Pairs > 0 ? TEXT("Hold to join every pair") : TEXT("No pairs to join"), Pairs > 0, FString(), Pairs > 0 ? 0.5f : 0.f);

			const FSlateRect Card(TrayX, 708.f, Right, 990.f);
			G.Plate(Card, GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
			const FSlateRect In = Grow(Card, -24.f);
			FGloamLens Shown = Tray.At(*Who, G.Focus);
			if (IsKindId(G.Focus)) { Shown.Kind = KindAt(G.Focus - KindBase); Shown.Quality = 1; }
			if (Shown.IsValid())
			{
				const float Used = DrawLensWords(G, *Who, Shown, In);
				const float Y = FMath::Max(Used, In.Top + 124.f) + 10.f;
				if (IsKindId(G.Focus)) { G.Para(In.Left, Y, In.Right - In.Left, TEXT("Fits: ") + FitsList(*Who, Shown.Kind), 18.f, InkDim, 3); }
				else { JoinWords(G, *Who, Shown, In.Left, Y, In.Right - In.Left); }
			}
			else { G.Para(In.Left, In.Top, In.Right - In.Left, TEXT("Two lenses of one kind and quality join into one of the next. Set them on the Lenses page."), 20.f, Ink, 4); }

			TArray<FGloamPrompt> List;
			if (IsKindId(G.Focus)) { List.Add({ EGloamKey::Accept, TEXT("Grind it (hold)"), 0.f, false }); }
			else if (IsTrayId(G.Focus) && Shown.IsValid())
			{
				if (FTray::CanJoin(*Who, Shown)) { List.Add({ EGloamKey::Accept, TEXT("Join the pair"), 0.f, false }); }
				List.Add({ EGloamKey::Drop, BreakWords(Shown), 0.f, false });
			}
			List.Add({ EGloamKey::Mark, TEXT("Set lenses") });
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			UGloamHero* Who = Hero();
			if (!Who) { return; }
			Tray.Refresh(*Who);
			if (IsKindId(Id))
			{
				const int32 Price = GloamErrands::GrindPrice(Who->Data(), KindAt(Id - KindBase), 1);
				if (Who->Data().Lenses.Num() >= GloamErrands::TrayRoom(Who->Data())) { Deny(TEXT("The tray is full. Join a pair or break one.")); return; }
				if (Who->Data().Filings < Price) { Deny(FString::Printf(TEXT("It costs %s."), *GloamWords::Filings(Price))); return; }
				if (!Who->GrindLens(KindAt(Id - KindBase))) { Deny(); return; }
#if !UE_BUILD_SHIPPING
				if (FParse::Param(FCommandLine::Get(), TEXT("GloamTraceElements")))
				{
					UE_LOG(LogGloam, Display, TEXT("PALETTE bought %s for %d now %d"), *GloamRules::Lens(KindAt(Id-KindBase)).Name.ToString(), Price, Who->Data().Filings);
				}
#endif
				Cue(EGloamCue::LensSet);
				Say(FString::Printf(TEXT("%s is in your tray"), *GloamRules::Lens(KindAt(Id - KindBase)).Name.ToString()), GloamRules::Lens(KindAt(Id - KindBase)).Colour);
			}
			else if (IsTrayId(Id))
			{
				FString Why;
				if (FLooseLenses::Join(Who, Tray, Id, Why)) { Cue(EGloamCue::LensJoin); }
				else { Deny(Why); }
			}
			else if (Id == JoinAllId) { JoinAll(*Who); }
		}

		virtual void Press(EGloamKey Key) override
		{
			if (Key == EGloamKey::Mark) { if (UGloamUi* Screens = Ui()) { Screens->OpenScreen(EGloamScreen::Lenses); } }
			else if (Key == EGloamKey::Drop)
			{
				UGloamHero* Who = Hero();
				if (!Who) { return; }
				Tray.Refresh(*Who);
				const int32 Index = Tray.IndexAt(FocusNow());
				const int32 Before = Who->Data().Filings;
				if (Index == INDEX_NONE || !Who->SalvageLens(Index)) { Deny(); return; }
				Cue(EGloamCue::Filings);
				Say(FString::Printf(TEXT("Broken for %s"), *GloamWords::Filings(Who->Data().Filings - Before)), Amber);
			}
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			if (!IsTrayId(Id)) { return false; }
			int32 Next = Id;
			if (FTray::Step(Id, Direction, RoomOf(Hero()), Next)) { SetFocus(Next); return true; }
			return Direction == EGloamKey::Right || Direction == EGloamKey::Up;      // left leads to the kinds, down to the button
		}

	private:
		enum : int32 { JoinAllId = 10, KindBase = 100 };
		static constexpr int32 KindCount = static_cast<int32>(EGloamLens::Count) - 1;       // without None
		static constexpr int32 KindColumns = 3;
		static_assert(KindCount <= KindColumns * 7, "The lens wheel needs space for another row.");
		static constexpr float HoldSeconds = 0.35f;
		static constexpr float TrayX = 1138.f;
		static constexpr float TrayY = 160.f;

		static bool IsKindId(int32 Id) { return Id >= KindBase && Id < KindBase + KindCount; }
		static EGloamLens KindAt(int32 Index) { return static_cast<EGloamLens>(FMath::Clamp(Index, 0, KindCount - 1) + 1); }

		static int32 CountKind(const UGloamHero& Who, EGloamLens Kind)
		{
			int32 Count = 0;
			for (const FGloamLens& One : Who.Data().Lenses) { Count += One.Kind == Kind ? 1 : 0; }
			return Count;
		}

		static int32 CountPairs(const UGloamHero& Who)
		{
			int32 Alike[static_cast<int32>(EGloamLens::Count)][GloamConst::LensQualities + 1] = {};
			for (const FGloamLens& One : Who.Data().Lenses)
			{
				if (One.IsValid() && One.Kind < EGloamLens::Count) { ++Alike[GloamIndex(One.Kind)][FMath::Clamp(One.Quality, 0, GloamConst::LensQualities)]; }
			}
			int32 Pairs = 0;
			for (int32 Kind = 1; Kind < GloamCount<EGloamLens>(); ++Kind)
			{
				for (int32 Quality = 1; Quality < GloamConst::LensQualities; ++Quality) { Pairs += Alike[Kind][Quality] / 2; }
			}
			return Pairs;
		}

		static FString FitsList(const UGloamHero& Who, EGloamLens Kind)
		{
			FString List;
			for (const EGloamSpell Spell : GloamRules::Class(Who.HeroClass()).Spells)
			{
				if (Spell == EGloamSpell::None || !GloamRules::LensFits(Kind, Spell)) { continue; }
				List += (List.IsEmpty() ? FString() : FString(TEXT(", "))) + GloamRules::Spell(Spell).Name.ToString();
			}
			return List.IsEmpty() ? FString(TEXT("none of your skills.")) : List + TEXT(".");
		}

		void JoinAll(UGloamHero& Who)
		{
			// Low qualities first, so what comes of one pair may join in the next.
			int32 Joined = 0;
			for (int32 Turn = 0; Turn < GloamErrands::BigTray; ++Turn)
			{
				int32 Best = INDEX_NONE;
				const TArray<FGloamLens>& All = Who.Data().Lenses;
				for (int32 i = 0; i < All.Num(); ++i)
				{
					if (FTray::CanJoin(Who, All[i]) && (Best == INDEX_NONE || All[i].Quality < All[Best].Quality)) { Best = i; }
				}
				if (Best == INDEX_NONE || !Who.JoinLenses(Best)) { break; }
				++Joined;
			}
			if (Joined == 0) { Deny(TEXT("There are no two alike.")); return; }
			Cue(EGloamCue::LensJoin);
			Say(Joined == 1 ? FString(TEXT("One pair joined")) : FString::Printf(TEXT("%d pairs joined"), Joined), Amber);
		}

		FTray Tray;
	};
}

TSharedPtr<FGloamPage> MakeGloamLensPage(EGloamScreen Screen)
{
	switch (Screen)
	{
	case EGloamScreen::Lenses:      return MakeShared<GloamLensScreensLocal::FLensesPage>();
	case EGloamScreen::LensGrinder: return MakeShared<GloamLensScreensLocal::FGrinderPage>();
	default:                        return nullptr;
	}
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamLensScreensLocal
{
	void LensesCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		UGloamUi* Screens = UGloamUi::Get(World);
		if (!Who || !Screens) { UE_LOG(LogGloam, Warning, TEXT("Gloam.UiLenses: start a delve first")); return; }
		for (int32 i = 1; i < GloamCount<EGloamLens>(); ++i)
		{
			FGloamLens One;
			One.Kind = static_cast<EGloamLens>(i);
			One.Quality = 1 + i % 3;
			if (!Who->AddLens(One) || (i % 4 == 0 && !Who->AddLens(One))) { break; }          // every fourth comes as a pair
		}
		Screens->OpenScreen(EGloamScreen::Lenses);
	}

	FAutoConsoleCommandWithWorldAndArgs LensesEntry(TEXT("Gloam.UiLenses"), TEXT("Puts one lens of every kind and some pairs into the tray and opens the lens page."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&LensesCommand));
}
#endif
