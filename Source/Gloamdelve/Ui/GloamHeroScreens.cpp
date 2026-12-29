#include "Ui/GloamHeroScreens.h"
#include "Ui/GloamAttributePreview.h"
#include "Ui/GloamFittingRoom.h"
#include "Ui/GloamGearFinder.h"
#include "Rules/GloamCrests.h"

#include "GloamController.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "Hero/GloamFamiliar.h"
#include "GloamRules.h"
#include "Rules/GloamCrossroads.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Gloamdelve.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamFinds.h"
#include "Rules/GloamFindSounds.h"
#include "Rules/GloamPaths.h"
#include "Rules/GloamForge.h"
#include "Ui/GloamCraftPage.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamLenderTalk.h"
#include "Ui/GloamPathCards.h"
#include "Ui/GloamUiHero.h"
#include "Ui/GloamWidgets.h"
#include "Ui/GloamWords.h"
#include "Ui/GloamWordsCheck.h"
#include "World/GloamRoads.h"

EGloamSlot GloamHeroScreens::SlotFor(const UGloamHero& Hero, const FGloamItem& Item)
{
	const FGloamItemBase* Row = GloamRules::FindBase(Item.Base);
	if (!Row) { return EGloamSlot::None; }
	if (Row->Slot != EGloamSlot::RingLeft) { return Row->Slot; }
	return Hero.Worn(EGloamSlot::RingLeft).IsValid() && !Hero.Worn(EGloamSlot::RingRight).IsValid() ? EGloamSlot::RingRight : EGloamSlot::RingLeft;
}

namespace GloamHeroScreensLocal
{
	using namespace GloamStyle;
	using namespace GloamHeroParts;

	constexpr float Cell = 88.f;
	constexpr float CellStep = 96.f;
	constexpr int32 PackBase = 100;
	constexpr int32 WornBase = 200;

	bool IsPackId(int32 Id) { return Id >= PackBase && Id < PackBase + GloamErrands::BigPack; }      // the larger satchel; what is not there is empty
	float UnderPack(const UGloamHero& Who, float Y) { return Y + FMath::Max(Who.Data().Pack.Num(), GloamConst::PackSize) / GloamConst::PackColumns * CellStep + 16.f; }
	bool IsWornId(int32 Id) { return Id > WornBase && Id < WornBase + GloamCount<EGloamSlot>(); }

	FSlateRect PackCell(int32 Index, float X, float Y)
	{
		return Box(X + (Index % GloamConst::PackColumns) * CellStep, Y + (Index / GloamConst::PackColumns) * CellStep, Cell, Cell);
	}

	FName KeystoneIcon(EGloamKeystone Stone) { return EnumIcon(TEXT("T_Keystone_"), Stone); }

	FName StatIcon(EGloamStat Stat)
	{
		switch (Stat)
		{
		case EGloamStat::WeaponDamage:  return TEXT("T_Stat_Weapon");
		case EGloamStat::Armour:        return TEXT("T_Stat_Armour");
		case EGloamStat::Health:
		case EGloamStat::Vigor:
		case EGloamStat::HealthOnKill:  return TEXT("T_Stat_Health");
		case EGloamStat::Mana:
		case EGloamStat::Clarity:
		case EGloamStat::ManaRegen:     return TEXT("T_Stat_Mana");
		case EGloamStat::Insight:
		case EGloamStat::SpellPower:    return TEXT("T_Stat_Power");
		case EGloamStat::ForcePower:    return TEXT("T_Stat_Force");
		case EGloamStat::EmberPower:    return TEXT("T_Stat_Ember");
		case EGloamStat::BrinePower:    return TEXT("T_Stat_Brine");
		case EGloamStat::VoltPower:     return TEXT("T_Stat_Volt");
		case EGloamStat::CritChance:
		case EGloamStat::CritDamage:    return TEXT("T_Stat_Crit");
		case EGloamStat::CastSpeed:     return TEXT("T_Stat_Haste");
		case EGloamStat::CooldownCut:   return TEXT("T_Stat_Cooldown");
		case EGloamStat::MoveSpeed:     return TEXT("T_Stat_Move");
		case EGloamStat::Reflex:
		case EGloamStat::DodgeRecharge: return TEXT("T_Stat_Dodge");
		case EGloamStat::Luck:          return TEXT("T_Stat_Luck");
		case EGloamStat::StillGuard:    return TEXT("T_Stat_Armour");
		case EGloamStat::AfterDodge:    return TEXT("T_Stat_Dodge");
		case EGloamStat::VersusOpen:
		case EGloamStat::PerFoeNear:
		case EGloamStat::LowGauge:
		case EGloamStat::FullGauge:
		case EGloamStat::VersusLone:
		case EGloamStat::VersusFar:
		case EGloamStat::VersusClose:
		case EGloamStat::VersusAiling:
		case EGloamStat::LowHealth:
		case EGloamStat::Weave:         return TEXT("T_Stat_Power");
		default:                        return TEXT("T_Stat_Ranks");
		}
	}

	// ------------------------------------------------------------ Satchel

	class FSatchelPage : public FTabPage
	{
	public:
		virtual int32 FirstFocus() const override { return PackBase; }

		virtual void Step(float Dt) override { Fitting.Step(Dt); }
		virtual void Closing() override { Fitting.Close(); }
		virtual void Back() override
		{
			if (Fitting.Active()) { ToggleFitting(); }
			else if (Finder.Active()) { LeaveFinder(false); }
			else { FTabPage::Back(); }
		}
		virtual void StartKey() override
		{
			if (Fitting.Active()) { ToggleFitting(); }
			else if (Finder.Active()) { LeaveFinder(false); }
			else { FTabPage::StartKey(); }
		}
		virtual bool RawAnalog(const FKey& Key,float Axis) override
		{
			return Fitting.Active() && Fitting.Analog(Key,Axis);
		}
		virtual bool RawKey(const FKey& Key) override
		{
			if (Key==EKeys::Gamepad_RightThumbstick || Key==EKeys::V) { ToggleFitting(); return true; }
			if (!Fitting.Active() && (Key == EKeys::Gamepad_LeftThumbstick || Key == EKeys::H))
			{
				if (Finder.Active()) { LeaveFinder(false); }
				else { OpenFinder(); }
				return true;
			}
			if (!Fitting.Active() && !Finder.Active() && (Key == EKeys::Gamepad_RightTrigger || Key == EKeys::PageDown))
			{
				ToggleRing();
				return true;
			}
			if (!Fitting.Active()) { return false; }
			if (Key==EKeys::Gamepad_FaceButton_Bottom || Key==EKeys::Enter)
			{
				if (const auto* Who=Hero()) { Fitting.Compare(*Who); }
				return true;
			}
			return Fitting.KeyDown(Key);
		}
		virtual bool Steer(int32 Id,EGloamKey Direction) override
		{
			if (!Fitting.Active() && Finder.Active())
			{
				if (Direction == EGloamKey::Up || Direction == EGloamKey::Down)
				{
					Finder.Group(Finder.Filter() + (Direction == EGloamKey::Up ? -1 : 1));
				}
				else { Finder.Next(Direction == EGloamKey::Left ? -1 : 1); }
				HighlightResult();
				return true;
			}
			if (!Fitting.Active()) { return false; }
			if (Direction==EGloamKey::Left || Direction==EGloamKey::Right)
			{
				Fitting.Shift(Direction==EGloamKey::Left?-1:1);
			}
			return true;
		}

		virtual void Focused(int32 Id, bool bByPad) override
		{
			if (Finder.Active() || Fitting.Active()) { return; }
			if (UGloamHero* Who = Hero(); Who && IsPackId(Id)) { Who->MarkSeen(Id - PackBase); }
			if (CompareAt != Id) { CompareAt = INDEX_NONE; }
		}

		virtual void Draw(FGloamGui& G) override
		{
			const UGloamHero* Who = Hero();
			if (!Who) { Dark(G); G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			if (Fitting.Active()) { Fitting.Draw(G,*Who); return; }
			if (Finder.Active()) { DrawFinder(G, *Who); return; }
			if (Question) { G.Focus = Question->FocusBefore; }
			DrawFrame(G, *Who);
			DrawDial(G, *Who);
			for (int32 i = 0; i < Who->Data().Pack.Num(); ++i) { G.ItemCell(PackBase + i, PackCell(i, GridX, GridY), PackItem(*Who, i), FString()); }

			const float Under = UnderPack(*Who, GridY);
			G.Button(SortId, Box(GridX, Under, 180.f, 58.f), TEXT("Sort"));
			G.Button(ClearId, Box(GridX + 196.f, Under, 330.f, 58.f), TEXT("Salvage all Plain"), true, FString(), 0.5f);
			G.Fit(FSlateRect(GridX + 540.f, Under, GridX + 760.f, Under + 58.f), Who->FreeCells() > 0
				? FString::Printf(TEXT("%d of %d free"), Who->FreeCells(), Who->Data().Pack.Num()) : FString(TEXT("Full")), 20.f,
				Who->FreeCells() > 0 ? InkDim : Amber, EGloamAlign::Right);

			const FSlateRect Card(1392.f, 128.f, 1872.f, 984.f);
			const FSlateRect Below(GridX, Under + 78.f, GridX + 760.f, 984.f);
			const int32 Id = G.Focus;
			if (IsPackId(Id))
			{
				const FGloamItem& Item = PackItem(*Who, Id - PackBase);
				const EGloamSlot Versus = Item.IsValid() && Who->CanWear(Item) ? Comparison(*Who, Id) : EGloamSlot::None;
				G.ItemCard(Card, Item, Who, Versus);
				if (Versus != EGloamSlot::None) { DrawWorn(G, Below, *Who, Versus); }
			}
			else if (IsWornId(Id)) { G.ItemCard(Card, Who->Worn(static_cast<EGloamSlot>(Id - WornBase)), Who, EGloamSlot::None); }
			else
			{
				G.Plate(Card, GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
				G.Para(1416.f, 150.f, 430.f, Id == ClearId
					? TEXT("Breaks down every Plain item that is not locked and keeps the filings. Hold the button to do it.")
					: TEXT("Puts the finest items first and closes the gaps."), 20.f, Ink);
			}
			DrawPrompts(G, *Who);
			Link(G, FindId, Box(1584.f, 1007.f, 288.f, 52.f), G.bPad ? TEXT("L3    Find gear") : TEXT("H    Find gear"));
			if (CanCompareRings(*Who, Id))
			{
				Link(G, RingId, Box(1224.f, 1007.f, 340.f, 52.f), G.bPad ? TEXT("RT    Switch ring") : TEXT("PgDn    Switch ring"));
			}
			if (Question) { G.Focus = FocusNow(); }
		}

		virtual float HoldFor(EGloamKey Key) const override { return !Fitting.Active() && !Finder.Active() && Key == EGloamKey::Act ? 0.4f : 0.f; }

		virtual void Accept(int32 Id, bool bByPad) override
		{
			UGloamHero* Who = Hero();
			if (!Who) { return; }
			if (Fitting.Active())
			{
				if (Id==FGloamFittingRoom::CloseId) { ToggleFitting(); }
				else if (Id==FGloamFittingRoom::CompareId) { Fitting.Compare(*Who); }
				else if (Id==FGloamFittingRoom::CastId) { Fitting.Play(); }
				return;
			}
			if (Finder.Active())
			{
				if (Id >= FilterBase && Id < FilterBase + FGloamGearFinder::Count)
				{
					Finder.Group(Id - FilterBase);
					HighlightResult();
				}
				else if (Id == SearchBackId) { LeaveFinder(false); }
				else if (Id == SearchFitId) { ToggleFitting(); }
				else if (IsPackId(Id) && Finder.Pick(Id - PackBase)) { LeaveFinder(true); }
				else if (Id == TakeId) { LeaveFinder(true); }
				else { Deny(); }
				return;
			}
			if (Id == FindId) { OpenFinder(); return; }
			if (Id == RingId) { ToggleRing(); return; }
			if (Id==FGloamFittingRoom::OpenId) { ToggleFitting(); return; }
			if (IsPackId(Id)) { Wear(Id - PackBase); }
			else if (IsWornId(Id)) { TakeOff(static_cast<EGloamSlot>(Id - WornBase)); }
			else if (Id == SortId) { Who->SortPack(); Cue(EGloamCue::UiAccept); }
			else if (Id == ClearId)
			{
				const int32 Before = Who->Data().Filings;
				const int32 Count = Who->SalvageBelow(EGloamRarity::Etched);
				if (Count <= 0) { Deny(TEXT("There is nothing Plain to salvage.")); return; }
				Cue(EGloamCue::Filings);
				Say(FString::Printf(TEXT("%d salvaged for %s"), Count, *GloamWords::Filings(Who->Data().Filings - Before)), Amber);
			}
			else { FTabPage::Accept(Id, bByPad); }
		}

		virtual void Press(EGloamKey Key) override
		{
			const int32 Id = FocusNow();
			if (Fitting.Active())
			{
				if (Key==EGloamKey::Prev || Key==EGloamKey::Next) { Fitting.Shift(Key==EGloamKey::Prev?-1:1); }
				else if (Key==EGloamKey::Act) { Fitting.Play(); }
				return;
			}
			if (Finder.Active())
			{
				if (Key == EGloamKey::Prev || Key == EGloamKey::Next)
				{
					Finder.Next(Key == EGloamKey::Prev ? -1 : 1);
					HighlightResult();
				}
				else if (Key == EGloamKey::Satchel) { LeaveFinder(false); }
				return;
			}
			const int32 Index = Id - PackBase;
			switch (Key)
			{
			case EGloamKey::Act:     if (IsPackId(Id)) { Salvage(Index); } break;
			case EGloamKey::Mark:
				if (IsPackId(Id)) { Lock(Index); }
				else if (IsWornId(Id)) { Seek(static_cast<EGloamSlot>(Id-WornBase)); }
				break;
			case EGloamKey::Drop:    if (IsPackId(Id)) { Drop(Index); } break;
			case EGloamKey::Context: More(Id); break;
			default: FTabPage::Press(Key); break;
			}
		}

	private:
		static constexpr int32 SortId = 10;
		static constexpr int32 ClearId = 11;
		static constexpr float GridX = 600.f;
		static constexpr float GridY = 136.f;

		using FSearch = FGloamGearFinder;
		FSearch Finder;
		int32 Previous = PackBase;
		int32 CompareAt = INDEX_NONE;
		static constexpr int32 FindId = 60, RingId = 61, TakeId = 62, SearchBackId = 63, SearchFitId = 64, FilterBase = 70;

		static void Link(FGloamGui& G, int32 Id, const FSlateRect& BoxAt, const FString& Words)
		{
			G.Hot(Id, BoxAt, 0.f, true);
			G.Plate(BoxAt, G.Hovered == Id ? Lit : Raised, Brass, 9.f, CutTL | CutBR);
			G.Fit(Grow(BoxAt,-5.f), Words, 18.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
		}

		bool CanCompareRings(const UGloamHero& Who, int32 Id) const
		{
			if (!IsPackId(Id) || !Who.Worn(EGloamSlot::RingLeft).IsValid() || !Who.Worn(EGloamSlot::RingRight).IsValid()) { return false; }
			const auto& Item = PackItem(Who, Id - PackBase);
			return Item.IsValid() && Who.CanWear(Item) && GloamHeroScreens::SlotFor(Who, Item) == EGloamSlot::RingLeft;
		}

		EGloamSlot Comparison(const UGloamHero& Who, int32 Id) const
		{
			if (!IsPackId(Id)) { return EGloamSlot::None; }
			if (CompareAt == Id && CanCompareRings(Who, Id)) { return EGloamSlot::RingRight; }
			const auto& Item = PackItem(Who, Id - PackBase);
			return Item.IsValid() ? GloamHeroScreens::SlotFor(Who, Item) : EGloamSlot::None;
		}

		void ToggleRing()
		{
			const int32 Id = FocusNow();
			if (const UGloamHero* Who = Hero(); Who && CanCompareRings(*Who, Id))
			{
				CompareAt = CompareAt == Id ? INDEX_NONE : Id;
				Cue(EGloamCue::UiMove);
			}
		}

		void HighlightResult()
		{
			const auto Selected = Finder.Selected();
			if (Host) { Host->Turned(Selected.Index == INDEX_NONE ? TakeId : PackBase + Selected.Index); }
			Cue(EGloamCue::UiMove);
#if !UE_BUILD_SHIPPING
			UE_LOG(LogGloam, Display, TEXT("FINDER filter %d results %d cell %d slot %d"), static_cast<int32>(Finder.Filter()),
				Finder.Total(Finder.Filter()), Selected.Index, GloamIndex(Selected.Slot));
#endif
		}

		void OpenFinder()
		{
			if (const UGloamHero* Who = Hero())
			{
				Previous = FocusNow();
				Finder.Open(*Who, IsPackId(Previous) ? Previous - PackBase : INDEX_NONE);
				HighlightResult();
			}
		}

		void LeaveFinder(bool bTake)
		{
			const auto Selected = Finder.Selected();
			if (bTake && Selected.Index == INDEX_NONE) { Deny(TEXT("No gear in this group.")); return; }
			Finder.Close();
			const int32 Id = bTake ? PackBase + Selected.Index : Previous;
			if (bTake)
			{
				CompareAt = Selected.Slot == EGloamSlot::RingRight ? Id : INDEX_NONE;
				Cue(EGloamCue::UiAccept);
			}
			if (Host) { Host->Turned(Id); }
		}

		void DrawFinder(FGloamGui& G, const UGloamHero& Who)
		{
			Dark(G);
			const FSearch::EFilter Which = Finder.Filter();
			const auto Selection = Finder.Selected();
			const int32 Total = Finder.Total(Which);
			const bool bFound = Total > 0 && Who.Data().Pack.IsValidIndex(Selection.Index);
			G.Heading(48.f, 32.f, TEXT("Find gear"), 36.f);
			G.Fit(Box(600.f, 36.f, 750.f, 56.f), FSearch::Name(Which), 28.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(Box(1410.f, 36.f, 458.f, 56.f), FString::Printf(TEXT("%d of %d items"), Total, Finder.Total(FSearch::All)), 22.f, InkDim, EGloamAlign::Right);
			G.Rule(48.f, 104.f, 1824.f);
			for (int32 I = 0; I < FSearch::Count; ++I)
			{
				const auto Group = static_cast<FSearch::EFilter>(I);
				const bool bHere = Which == Group;
				const int32 Count = Finder.Total(Group);
				const FSlateRect R = Box(48.f, 134.f + I * 58.f, 512.f, 52.f);
				G.Hot(FilterBase + I, R, 0.f, true);
				G.Plate(R, bHere ? Lit : G.Hovered == FilterBase + I ? Raised : GloamStyle::Plate, bHere ? Amber : BrassDim, 7.f, CutTL | CutBR);
				G.Fit(Box(R.Left+20.f,R.Top+4.f,378.f,44.f), FSearch::Name(Group), 20.f, bHere ? Amber : Count ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
				G.Fit(Box(R.Right-102.f,R.Top+4.f,80.f,44.f), FString::FromInt(Count), 20.f, bHere ? Amber : Count ? Teal : InkDim, EGloamAlign::Right);
			}
			G.Plate(Box(48.f, 840.f, 512.f, 144.f), GloamStyle::Plate, BrassDim, 10.f, CutTL | CutBR);
			FString Tip = FSearch::Tip(Which);
			if (!G.bPad) { Tip.ReplaceInline(TEXT(" Y "), TEXT(" F "), ESearchCase::CaseSensitive); }
			G.Para(68.f, 854.f, 472.f, Tip, 18.f, Ink, 4);

			const int32 OldFocus = G.Focus;
			G.Focus = bFound ? PackBase + Selection.Index : 0;
			for (int32 I = 0; I < Who.Data().Pack.Num(); ++I)
			{
				const auto& Item = PackItem(Who, I);
				const auto R = PackCell(I, GridX, GridY);
				const bool bMatch = Finder.Includes(I);
				G.ItemCell(bMatch ? PackBase + I : 0, R, Item, FString());
				if (Item.IsValid() && !bMatch) { G.Rect(R, FLinearColor(.003f,.006f,.008f,.76f)); }
			}
			G.Focus = OldFocus;
			const float Under = UnderPack(Who, GridY);
			G.Plate(Box(GridX, Under, 760.f, 58.f), Raised, BrassDim, 10.f, CutTL | CutBR);
			const FString Line = !bFound ? FString(TEXT("No items in this group")) :
				FString::Printf(TEXT("Item %d of %d"), Finder.Position()+1, Total);
			G.Fit(Box(GridX+16.f, Under+4.f, 348.f, 50.f), Line, 20.f, bFound ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
			if (bFound && Selection.Score > 0.f)
			{
				G.Fit(Box(GridX+350.f, Under+4.f, 390.f, 50.f),
					FString::Printf(TEXT("+%.1f%% %s"), Selection.Score*100.f, Which == FSearch::Damage ? TEXT("damage") : TEXT("toughness")), 20.f, Teal, EGloamAlign::Right, EGloamFace::Bold);
			}

			const FSlateRect Card(1392.f,128.f,1872.f,984.f);
			if (bFound)
			{
				G.ItemCard(Card, PackItem(Who, Selection.Index), &Who, Selection.Slot);
				if (Selection.Slot != EGloamSlot::None) { DrawWorn(G, FSlateRect(GridX,Under+78.f,GridX+760.f,984.f), Who, Selection.Slot); }
			}
			else
			{
				G.Plate(Card, GloamStyle::Plate, BrassDim, 12.f, CutTL | CutBR);
				G.Heading(1418.f, 158.f, TEXT("No matches"), 26.f);
				const bool bFocus = Which == FSearch::Favoured && Who.Data().LootFocus == EGloamSlot::None;
				G.Para(1418.f, 224.f, 422.f, bFocus ? (G.bPad ? TEXT("Highlight a worn slot and press Y in the satchel to favor that kind of loot.") :
					TEXT("Highlight a worn slot and press F in the satchel to favor that kind of loot.")) :
					TEXT("Try another group. You can come back here when you find more gear."), 20.f, InkDim, 5);
			}
			G.Fit(Box(48.f,1005.f,860.f,56.f), G.bPad ? TEXT("Up / Down   Group       Left / Right   Item") :
				TEXT("W / S   Group       A / D   Item"), 19.f, Ink);
			if (bFound)
			{
				Link(G, TakeId, Box(952.f,1005.f,348.f,54.f), G.bPad ? TEXT("A    Show in satchel") : TEXT("Enter    Show in satchel"));
				Link(G, SearchFitId, Box(1316.f,1005.f,294.f,54.f), G.bPad ? TEXT("R3    Fitting room") : TEXT("V    Fitting room"));
			}
			Link(G, SearchBackId, Box(1626.f,1005.f,246.f,54.f), G.bPad ? TEXT("B    Back") : TEXT("Esc    Back"));
		}

		FGloamFittingRoom Fitting;
		int32 LastFocus=PackBase;
		void ToggleFitting()
		{
			if (Fitting.Active())
			{
				Fitting.Close();
				if (Host) { Host->Turned(LastFocus); }
				Cue(EGloamCue::UiBack);
			}
			else if (Host && Hero())
			{
				if (Finder.Active() && Finder.Selected().Index == INDEX_NONE) { Deny(); return; }
				LastFocus=Finder.Active() ? PackBase + Finder.Selected().Index : FocusNow();
				const int32 CellIndex=IsPackId(LastFocus)?LastFocus-PackBase:INDEX_NONE;
				const auto Ring = Finder.Active() ? Finder.Selected().Slot : Comparison(*Hero(), LastFocus);
				if (!Fitting.Open(Host->GetWorld(),*Hero(),CellIndex,Ring)) { Deny(TEXT("Cannot open the fitting room.")); return; }
				Host->Turned(FGloamFittingRoom::CastId);
				Cue(EGloamCue::UiAccept);
			}
		}

		void Seek(EGloamSlot Slot)
		{
			UGloamHero* Who=Hero();
			if (!Who || !Who->Change([Slot](FGloamHeroSave& S){return GloamFinds::ToggleFocus(S,Slot);})) { Deny(); return; }
			Cue(EGloamCue::UiAccept);
			const EGloamSlot Focus=Who->Data().LootFocus;
			Say(Focus==EGloamSlot::None?FString(TEXT("Automatic loot from the next floor.")):
				TEXT("More drops from the next floor  /  ")+GloamFinds::FocusName(Focus),Amber);
		}

		// The worn items sit round the figure like the marks on a dial.
		void DrawDial(FGloamGui& G, const UGloamHero& Who)
		{
			const FVector2f Hub(308.f, 480.f);
			TArray<FVector2f> Ring;
			for (int32 i = 0; i < 72; ++i) { Ring.Add(Hub + FVector2f(205.f * FMath::Sin(i * UE_PI / 36.f), -298.f * FMath::Cos(i * UE_PI / 36.f))); }
			G.Path(MoveTemp(Ring), BrassDim, 2.f, true);
			DrawFigure(G, Hub, Who.HeroClass());

			static const EGloamSlot Order[] = { EGloamSlot::Helmet, EGloamSlot::Amulet, EGloamSlot::Offhand, EGloamSlot::RingRight, EGloamSlot::Boots,
				EGloamSlot::Gloves, EGloamSlot::RingLeft, EGloamSlot::Weapon, EGloamSlot::Chest };
			for (int32 i = 0; i < UE_ARRAY_COUNT(Order); ++i)
			{
				const float A = FMath::DegreesToRadians(i * 40.f);
				const FVector2f At = Hub + FVector2f(205.f * FMath::Sin(A), -298.f * FMath::Cos(A));
				const FSlateRect R = Box(At.X - 46.f, At.Y - 46.f, 92.f, 92.f);
				G.ItemCell(WornBase + GloamIndex(Order[i]), R, Who.Worn(Order[i]), GloamRules::SlotName(Order[i]).ToString());
				if ((Order[i] == EGloamSlot::RingLeft || Order[i] == EGloamSlot::RingRight)
					&& CanCompareRings(Who, G.Focus) && Order[i] == Comparison(Who, G.Focus))
				{
					G.Plate(Grow(R, 4.f), WithAlpha(Lit, .08f), Teal, 9.f, CutTL | CutBR, 3.f);
				}
			}

			const FGloamSheet& Sheet = Who.Sheet();
			const FString Lines[][2] = {
				{ TEXT("Next floor loot"), GloamFinds::FocusName(Who.Data().LootFocus) },
				{ TEXT("Damage per second"), Short(Sheet.DamagePerSecond) }, { TEXT("Toughness"), Short(Sheet.Toughness) },
				{ TEXT("Health"), Short(Sheet.MaxHealth) }, { GloamClassText::Gauge(Who.HeroClass()), Short(Sheet.MaxMana) } };
			for (int32 i = 0; i < UE_ARRAY_COUNT(Lines); ++i)
			{
				const float Y = 820.f + i * 33.f;
				G.Fit(FSlateRect(72.f, Y, 330.f, Y + 32.f), Lines[i][0], 19.f, InkDim);
				G.Fit(FSlateRect(334.f, Y, 540.f, Y + 32.f), Lines[i][1], 19.f, i==0 ? Amber : Ink, EGloamAlign::Right, EGloamFace::Bold);
			}
		}

		// Leave room for the fitting button and the two upper slots.
		void DrawFigure(FGloamGui& G, const FVector2f& Hub, EGloamHeroClass Class)
		{
			G.Picture(GloamHeroParts::EnumIcon(TEXT("T_Figure_"), Class), GloamClassText::Word(Class), Box(Hub.X - 135.f, Hub.Y - 226.f, 270.f, 423.f), BrassDim);
			const FSlateRect Room=Box(Hub.X-116.f,Hub.Y+174.f,232.f,46.f);
			G.Hot(FGloamFittingRoom::OpenId,Room,0.f,true);
			G.Plate(Room,G.Hovered==FGloamFittingRoom::OpenId?Lit:Raised,Brass,8.f,CutTL|CutBR);
			G.Fit(Grow(Room,-5.f),G.bPad?TEXT("R3   Fitting room"):TEXT("V   Fitting room"),18.f,Amber,EGloamAlign::Centre,EGloamFace::Bold);
		}

		void DrawWorn(FGloamGui& G, const FSlateRect& R, const UGloamHero& Who, EGloamSlot Slot)
		{
			const FGloamItem& Old = Who.Worn(Slot);
			G.Plate(R, WithAlpha(GloamStyle::Plate, 0.8f), BrassDim, 14.f, CutTL | CutBR);
			G.Fit(FSlateRect(R.Left + 22.f, R.Top + 12.f, R.Right - 22.f, R.Top + 42.f), TEXT("Worn now: ") + GloamRules::SlotName(Slot).ToString(), 18.f, InkDim);
			const FSlateRect Inner(R.Left + 22.f, R.Top + 46.f, R.Right - 22.f, R.Bottom - 10.f);
			if (Old.IsValid()) { G.ItemLines(Inner, Old); }
			else { G.Fit(FSlateRect(Inner.Left, Inner.Top, Inner.Right, Inner.Top + 34.f), TEXT("Nothing"), 20.f, InkDim); }
		}

		void DrawPrompts(FGloamGui& G, const UGloamHero& Who)
		{
			TArray<FGloamPrompt> List;
			const int32 Id = G.Focus;
			if (IsPackId(Id) && PackItem(Who, Id - PackBase).IsValid())
			{
				const FGloamItem& Item = PackItem(Who, Id - PackBase);
				if (Who.CanWear(Item)) { List.Add({ EGloamKey::Accept, TEXT("Wear"), 0.f, false }); }
				if (!G.bPad) { List.Add({ EGloamKey::Context, TEXT("More"), 0.f, false }); }
				List.Add({ EGloamKey::Mark, Item.bLocked ? TEXT("Unlock") : TEXT("Lock"), 0.f, false });
				if (!Item.bLocked)
				{
					List.Add({ EGloamKey::Act, TEXT("Salvage (hold)"), 0.f, false });
					List.Add({ EGloamKey::Drop, TEXT("Drop"), 0.f, false });
				}
			}
			else if (IsWornId(Id))
			{
				const EGloamSlot Slot=static_cast<EGloamSlot>(Id-WornBase);
				if (Who.Worn(Slot).IsValid()) { List.Add({EGloamKey::Accept,TEXT("Take off"),0.f,false}); }
				List.Add({EGloamKey::Mark,Who.Data().LootFocus==GloamFinds::FocusSlot(Slot)?TEXT("Clear loot focus"):TEXT("Focus drops here"),0.f,false});
			}
			else if (Id == SortId) { List.Add({ EGloamKey::Accept, TEXT("Sort"), 0.f, false }); }
			else if (Id == ClearId) { List.Add({ EGloamKey::Accept, TEXT("Salvage (hold)"), 0.f, false }); }
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List);
		}

		void PutOn(int32 Index, EGloamSlot Slot)
		{
			UGloamHero* Who = Hero();
			const FName Set = Who ? PackItem(*Who, Index).Set : FName();
			const int32 Before = Who && !Set.IsNone() ? GloamRules::PiecesWorn(Who->Data(), Set) : 0;
			if (!Who || !Who->EquipFromPack(Index, Slot)) { Deny(TEXT("That cannot be worn.")); return; }
			const FGloamSetInfo* Row = Set.IsNone() ? nullptr : GloamRules::FindSet(Set);
			const int32 Now = Row ? GloamRules::PiecesWorn(Who->Data(), Set) : 0;
			const bool bWhole = Row && Now > Before && Now >= Row->Pieces.Num();
			Cue(bWhole ? EGloamCue::SetComplete : EGloamCue::UiEquip);
			if (bWhole) { Say(Row->Name.ToString() + TEXT(" is whole"), GloamRarityColour(EGloamRarity::Matched)); }
			else if (Row && Now > Before && Now > 1) { Say(FString::Printf(TEXT("%s: %d of %d"), *Row->Name.ToString(), Now, Row->Pieces.Num()), GloamRarityColour(EGloamRarity::Matched)); }
		}

		void Wear(int32 Index)
		{
			const UGloamHero* Who = Hero();
			if (!Who || !PackItem(*Who, Index).IsValid()) { Deny(); return; }
			if (!Who->CanWear(PackItem(*Who, Index)))
			{
				const FGloamItemBase* Row = GloamRules::FindBase(PackItem(*Who, Index).Base);
				Deny(Row ? GloamClassText::OnlyFor(Row->ClassMask) + TEXT(".") : FString(TEXT("That cannot be worn.")));
				return;
			}
			const EGloamSlot Slot = GloamHeroScreens::SlotFor(*Who, PackItem(*Who, Index));
			const FGloamItem& Left = Who->Worn(EGloamSlot::RingLeft);
			const FGloamItem& Right = Who->Worn(EGloamSlot::RingRight);
			if (Slot == EGloamSlot::RingLeft && Left.IsValid() && Right.IsValid())
			{
				const auto& Candidate = PackItem(*Who, Index);
				auto Result = [&](EGloamSlot Hand, const TCHAR* Label)
				{
					const FGloamSheet Next = Who->Preview(Candidate, Hand);
					return FString::Printf(TEXT("%s    %+.1f%% damage    %+.1f%% toughness"), Label,
						100.f * (Next.DamagePerSecond / FMath::Max(.01f, Who->Sheet().DamagePerSecond) - 1.f),
						100.f * (Next.Toughness / FMath::Max(.01f, Who->Sheet().Toughness) - 1.f));
				};
				const FString ForecastLeft = Result(EGloamSlot::RingLeft, TEXT("Remove left"));
				const FString ForecastRight = Result(EGloamSlot::RingRight, TEXT("Remove right"));
				const bool bRight = Comparison(*Who, PackBase + Index) == EGloamSlot::RingRight;
				FGloamChoice L{TEXT("Left ring    ") + NameOf(Left), [this, Index]() { PutOn(Index, EGloamSlot::RingLeft); }};
				FGloamChoice R{TEXT("Right ring    ") + NameOf(Right), [this, Index]() { PutOn(Index, EGloamSlot::RingRight); }};
				if (bRight) { Swap(L, R); }
				const FString Details = bRight ? ForecastRight + TEXT("\n") + ForecastLeft : ForecastLeft + TEXT("\n") + ForecastRight;
				Ask(TEXT("Which ring comes off?"), Details, { L, R, { TEXT("Neither"), nullptr } });
				return;
			}
			PutOn(Index, Slot);
		}

		void TakeOff(EGloamSlot Slot)
		{
			UGloamHero* Who = Hero();
			if (!Who || !Who->Worn(Slot).IsValid()) { Deny(); return; }
			if (Who->Unequip(Slot)) { Cue(EGloamCue::UiEquip); }
			else { Deny(TEXT("The satchel is full.")); }
		}

		void Salvage(int32 Index)
		{
			UGloamHero* Who = Hero();
			if (!Who || !PackItem(*Who, Index).IsValid()) { Deny(); return; }
			if (PackItem(*Who, Index).bLocked) { Deny(TEXT("That item is locked.")); return; }
			const int32 Before = Who->Data().Filings;
			const FString Name = NameOf(PackItem(*Who, Index));
			if (!Who->Salvage(Index)) { Deny(); return; }
			Cue(EGloamCue::Filings);
			Say(FString::Printf(TEXT("%s: %s"), *Name, *GloamWords::Filings(Who->Data().Filings - Before)), Amber);
		}

		void Lock(int32 Index)
		{
			UGloamHero* Who = Hero();
			if (!Who || !PackItem(*Who, Index).IsValid()) { Deny(); return; }
			Who->ToggleLock(Index);
			Cue(EGloamCue::UiAccept);
		}

		void Drop(int32 Index)
		{
			UGloamHero* Who = Hero();
			AGloamGameMode* Delve = Mode();
			const AGloamWizard* Wizard = AGloamWizard::Find(Host);
			if (!Who || !PackItem(*Who, Index).IsValid()) { Deny(); return; }
			if (PackItem(*Who, Index).bLocked) { Deny(TEXT("That item is locked.")); return; }
			// Everything that can go wrong is checked before the item leaves the pack.
			if (!Delve || !Wizard || !Delve->IsFloorReady()) { Deny(TEXT("There is no floor to drop it on.")); return; }
			const FVector Feet = Wizard->GetActorLocation();
			const FVector Spot = Delve->ClampToFloor(Feet, Feet + Wizard->GetAim() * 110.0);
			const FGloamItem Taken = Who->TakeFromPack(Index);
			if (!Taken.IsValid()) { Deny(); return; }
			GloamFindSounds::PutDown();
			Delve->DropItem(Taken, Spot);
			Cue(EGloamCue::UiBack);
			Say(TEXT("Dropped ") + NameOf(Taken), Ink);
		}

		// The mouse has one button to spare, so the rest is in a list.
		void More(int32 Id)
		{
			const UGloamHero* Who = Hero();
			if (!Who) { return; }
			if (IsWornId(Id))
			{
				const EGloamSlot Slot=static_cast<EGloamSlot>(Id-WornBase);
				TArray<FGloamChoice> Menu;
				if (Who->Worn(Slot).IsValid()) { Menu.Add({ TEXT("Take off"), [this,Slot](){ TakeOff(Slot); } }); }
				Menu.Add({Who->Data().LootFocus==GloamFinds::FocusSlot(Slot)?TEXT("Clear loot focus"):TEXT("Focus drops here"),[this,Slot](){Seek(Slot);}});
				Menu.Add({TEXT("Back"),nullptr});
				Ask(GloamFinds::FocusName(Slot),TEXT("Starting next floor, more finds will fit this slot. Rarity stays the same."),MoveTemp(Menu));
				return;
			}
			if (!IsPackId(Id) || !PackItem(*Who, Id - PackBase).IsValid()) { return; }
			const int32 Index = Id - PackBase;
			const FGloamItem& Item = PackItem(*Who, Index);
			TArray<FGloamChoice> List;
			if (Who->CanWear(Item)) { List.Add({ TEXT("Wear"), [this, Index]() { Wear(Index); } }); }
			List.Add({ Item.bLocked ? TEXT("Unlock") : TEXT("Lock"), [this, Index]() { Lock(Index); } });
			if (!Item.bLocked)
			{
				List.Add({ FString::Printf(TEXT("Salvage for %s"), *GloamWords::Filings(GloamErrands::SalvageWorth(Who->Data(), Item))), [this, Index]() { Salvage(Index); } });
				List.Add({ TEXT("Drop"), [this, Index]() { Drop(Index); } });
			}
			List.Add({ TEXT("Leave it"), nullptr });
			Ask(NameOf(Item), FString(), MoveTemp(List));
		}
	};

	// ------------------------------------------------------------ Spells and skills

	class FSpellsPage : public FTabPage
	{
	public:
		virtual void Opened() override
		{
			const UGloamHero* Who = Hero();
			Selected = FMath::Clamp(SkillRow(), 1, SkillRows(Who));
			bCards = GloamUiHero::CardsNext() && Who && GloamPaths::IsOpen(Who->Data(), Now());       // a tour asked for them
			GloamUiHero::CardsNext() = false;
			if (bCards) { bMayChange = GloamPathCards::MayChange(Mode(), AGloamWizard::Find(Host), From); }
		}
		virtual void Closing() override { SkillRow() = Selected; }           // the lens page goes on with the same skill
		virtual bool KeepsPlace() const override { return false; }
		virtual int32 FirstFocus() const override { return bCards ? CardBase + 1 : Selected; }

		virtual void Focused(int32 Id, bool bByPad) override { if (bByPad && IsRow(Id) && !bCards) { Selected = Id; } }

		virtual void Draw(FGloamGui& G) override
		{
			const UGloamHero* Who = Hero();
			if (!Who) { Dark(G); G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			DrawFrame(G, *Who);
			const int32 Rows = SkillRows(Who);
			Selected = FMath::Clamp(Selected, 1, Rows);
			for (int32 i = 1; i <= Rows; ++i) { DrawRow(G, *Who, i, SkillRowBox(Rows, i, 48.f, 720.f)); }
			if (bCards) { DrawCards(G, *Who); return; }
			DrawDetail(G, *Who);
			if (bWaiting)
			{
				G.BeginModal();
				G.Cover(FLinearColor(0.f, 0.f, 0.f, 0.66f), FLinearColor(0.f, 0.f, 0.f, 0.60f));
				const FSlateRect R(1000.f, 640.f, 1872.f, 990.f);
				G.Plate(R, GloamStyle::Plate, Amber, 18.f);
				G.Fit(FSlateRect(1030.f, 660.f, 1842.f, 704.f), TEXT("Press the button for ") + GloamRules::Spell(Now()).Name.ToString(), 25.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
				G.Fit(FSlateRect(1030.f, 706.f, 1842.f, 740.f), TEXT("If another one is there, the two change places."), 18.f, Ink, EGloamAlign::Centre);
				DrawPlates(G, *Who, 1100.f, 776.f, 112.f, 142.f);
				G.Prompts({ { EGloamKey::Accept, TEXT("Choose"), 0.f, false }, { EGloamKey::Back, TEXT("Cancel") } });
				return;
			}
			DrawPlates(G, *Who, 1352.f, 868.f, 88.f, 102.f);
			TArray<FGloamPrompt> List;
			if (Who->RankOf(Now()) > 0 && !IsBasic()) { List.Add({ EGloamKey::Accept, TEXT("Choose its button"), 0.f, false }); }
			if (CanRaise(*Who))
			{
				List.Add({ EGloamKey::Act, Who->RankOf(Now()) > 0 ? TEXT("Raise its rank") : TEXT("Learn") });
			}
			List.Add({ EGloamKey::Mark, GloamPaths::IsOpen(Who->Data(), Now()) ? TEXT("Its two paths") : TEXT("Its lenses") });
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			const UGloamHero* Who = Hero();
			if (!Who) { return; }
			if (IsRow(Id))
			{
				Selected = Id;
				if (!bByPad) { Cue(EGloamCue::UiAccept); return; }        // the mouse has the plates at hand
				if (Who->RankOf(Now()) <= 0) { Raise(); return; }
				if (IsBasic()) { DenyBasic(); return; }
				bWaiting = true;
				Cue(EGloamCue::UiAccept);
				SetFocus(PlateBase);
			}
			else if (Id == RaiseId) { Raise(); }
			else if (Id == CardsId) { ShowCards(); }
			else if (Id == CardBase + 1 || Id == CardBase + 2) { TakePath(Id - CardBase); }
			else if (Id >= PlateBase && Id < PlateBase + PlateCount()) { Assign(Id - PlateBase); }
			else if (!bWaiting && !bCards) { FTabPage::Accept(Id, bByPad); }
		}

		virtual void Press(EGloamKey Key) override
		{
			if (bWaiting) { return; }
			if (bCards)
			{
				if (Key == EGloamKey::Act) { TakePath(0); }
				else if (Key == EGloamKey::Mark) { Back(); }
				return;
			}
			const UGloamHero* Who = Hero();
			if (Key == EGloamKey::Act) { Raise(); }
			else if (Key == EGloamKey::Mark && Who && GloamPaths::IsOpen(Who->Data(), Now())) { ShowCards(); }
			else if (Key == EGloamKey::Mark) { Go(EGloamScreen::Lenses); }
			else { FTabPage::Press(Key); }
		}

		virtual bool RawKey(const FKey& Key) override
		{
			if (!bWaiting && !bCards && (Key == EKeys::Gamepad_RightThumbstick || Key == EKeys::R))
			{
				UGloamHero* Owner = Hero();
				const EGloamSpell Spell = Now();
				if (Owner && Owner->Change([Spell](FGloamHeroSave& Save) { return GloamCrests::Cycle(Save,Spell); })) { Cue(EGloamCue::LensSet); }
				else { Deny(TEXT("A class skill needs 20 learned ranks to bear a crest.")); }
				return true;
			}
			if (!bWaiting) { return false; }
			static const FKey Pads[] = { EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_RightShoulder,
				EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_LeftTrigger };
			static const FKey Desk[] = { EKeys::RightMouseButton, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
			for (int32 i = 0; i < PlateCount(); ++i)
			{
				if (Key == Pads[i] || Key == Desk[i]) { Assign(i); return true; }
			}
			return false;
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			if (bWaiting) { return Direction == EGloamKey::Up || Direction == EGloamKey::Down; }
			if (bCards)
			{
				if (Direction == EGloamKey::Left) { SetFocus(CardBase + 1); }
				else if (Direction == EGloamKey::Right) { SetFocus(CardBase + 2); }
				return true;
			}
			if (IsRow(Id))
			{
				if (Direction == EGloamKey::Right) { SetFocus(RaiseId); return true; }
				return Direction == EGloamKey::Left;
			}
			// From the right side only Left leads back, and always to the spell that is shown.
			const UGloamHero* Who = Hero();
			const bool bPaths = Who && GloamPaths::IsOpen(Who->Data(), Now());
			if (Id == RaiseId && Direction == EGloamKey::Up && bPaths) { SetFocus(CardsId); return true; }
			if (Id == CardsId && Direction == EGloamKey::Down) { SetFocus(RaiseId); return true; }
			if (Id == CardsId && Direction == EGloamKey::Right) { SetFocus(PlateBase); return true; }
			if (Direction == EGloamKey::Up || Direction == EGloamKey::Down) { return true; }
			if ((Id == RaiseId || Id == CardsId) && Direction == EGloamKey::Left) { SetFocus(Selected); return true; }
			if (Id == PlateBase + PlateCount() - 1 && Direction == EGloamKey::Right) { return true; }
			return false;
		}

		virtual void Back() override
		{
			if (bWaiting) { bWaiting = false; SetFocus(Selected); return; }
			if (bCards) { bCards = false; if (Host) { Host->Turned(Selected); } return; }
			FTabPage::Back();
		}

		virtual void StartKey() override
		{
			if (bWaiting || bCards) { Back(); return; }
			FTabPage::StartKey();
		}

	private:
		static constexpr int32 RaiseId = 30;
		static constexpr int32 CardsId = 31;
		static constexpr int32 PlateBase = 40;
		static constexpr int32 CardBase = 60;

		// Rows are the places in the class table, 1 to 8, and below them up to three borrowed skills.
		static bool IsRow(int32 Id) { return Id >= 1 && Id <= GloamConst::ClassSpellCount + GloamCalling::Places; }
		EGloamSpell InRow(int32 Id) const
		{
			const UGloamHero* Who = Hero();
			return SkillInRow(Who, FMath::Clamp(Id, 1, SkillRows(Who)));
		}
		EGloamSpell Now() const { return InRow(Selected); }
		bool CanRaise(const UGloamHero& Who) const
		{
			const EGloamSpell Skill = Now();
			const FGloamHeroSave& Save = Who.Data();
			return Save.SpellPoints > 0 && Save.Level >= GloamRules::Spell(Skill).UnlockLevel
				&& Save.SpellRanks.FindRef(Skill) < GloamCalling::TopRank(Save, Skill);
		}

		bool IsBasic() const { return Selected == 1; }
		bool IsLent() const { return Selected > GloamConst::ClassSpellCount; }
		int32 PlateCount() const { return IsLent() ? static_cast<int32>(GloamCalling::Places) : static_cast<int32>(GloamConst::SpellButtons); }      // X, Y and RB come first in both
		void DenyBasic() const { Deny(GloamRules::Spell(Now()).Name.ToString() + TEXT(" always stays on its own button.")); }

		static int32 ButtonOf(const UGloamHero& Who, EGloamSpell Spell)
		{
			for (int32 i = 0; i < GloamConst::SpellButtons; ++i) { if (Who.SpellOn(i) == Spell) { return i; } }
			for (int32 i = 0; i < GloamCalling::Places; ++i) { if (Who.SecondOn(i) == Spell) { return i; } }
			return INDEX_NONE;
		}

		// The cards take the place of the numbers. The old boxes are forgotten, so the highlight goes straight to a card.
		void ShowCards()
		{
			const UGloamHero* Who = Hero();
			if (!Who || !Host) { return; }
			if (!GloamPaths::IsOpen(Who->Data(), Now())) { Deny(FString::Printf(TEXT("Two paths open at learned rank %d."), GloamPaths::FirstRank)); return; }
			bCards = true;
			bMayChange = GloamPathCards::MayChange(Mode(), AGloamWizard::Find(Host), From);
			Cue(EGloamCue::UiAccept);
			Host->Turned(CardBase + FMath::Clamp(GloamPaths::Chosen(Who->Data(), Now()), 1, 2));
		}

		void TakePath(int32 Path)
		{
			UGloamHero* Who = Hero();
			if (!Who || !bCards) { return; }
			const FText Why = GloamPaths::WhyNot(Who->Data(), Now(), Path, bMayChange);
			if (!Why.IsEmpty()) { Deny(Why.ToString()); return; }
			if (!Who->ChoosePath(Now(), Path)) { Deny(); return; }
			Cue(EGloamCue::UiEquip);
			const FString Name = GloamRules::Spell(Now()).Name.ToString();
			Say(Path > 0 ? FString::Printf(TEXT("%s: %s"), *Name, *GloamPaths::Row(Now(), Path).Name.ToString()) : Name + TEXT(" is without a path again"), Amber);
			Back();
		}

		void DrawCards(FGloamGui& G, const UGloamHero& Who)
		{
			G.BeginModal();
			const FSlateRect Side(808.f, 122.f, 1872.f, 990.f);
			G.Plate(Side, GloamStyle::Plate, Brass, 20.f, CutTL | CutBR);
			G.SpellPicture(Now(), Box(842.f, 138.f, 72.f, 72.f));
			G.Fit(FSlateRect(930.f, 136.f, 1838.f, 176.f), GloamRules::Spell(Now()).Name.ToString() + TEXT(": two paths"), 27.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			const int32 Taken = GloamPaths::Chosen(Who.Data(), Now());
			const TCHAR* Hint = Taken == 0 ? TEXT("Choose one. You can change it later at the Mooring or at any bench, for nothing.")
				: bMayChange ? TEXT("Here you can change it for nothing, as often as you like.") : TEXT("You can change it at the Mooring or at any bench, for nothing.");
			G.Fit(FSlateRect(930.f, 178.f, 1838.f, 208.f), Hint, 18.f, Ink);
			GloamPathCards::Draw(G, Who, Now(), FSlateRect(842.f, 226.f, 1838.f, 972.f), CardBase, bMayChange);
			TArray<FGloamPrompt> List;
			if (G.Focus - CardBase != Taken && (Taken == 0 || bMayChange)) { List.Add({ EGloamKey::Accept, TEXT("Take this path"), 0.f, false }); }
			if (Taken > 0 && bMayChange) { List.Add({ EGloamKey::Act, TEXT("Go without a path") }); }
			List.Add({ EGloamKey::Back, TEXT("Back to the skill") });
			G.Prompts(List);
		}

		static FString ButtonName(int32 Button, bool bPad)
		{
			return AGloamController::ButtonLabel(static_cast<EGloamInput>(GloamIndex(EGloamInput::Spell1) + Button), bPad).ToString();
		}

		void Assign(int32 Button)
		{
			UGloamHero* Who = Hero();
			const FString Name = GloamRules::Spell(Now()).Name.ToString();
			if (IsBasic()) { DenyBasic(); }
			else if (!Who || Who->RankOf(Now()) <= 0) { Deny(TEXT("Learn it first.")); }
			else if (IsLent() && Who->SecondOn(Button) == Now()) { Cue(EGloamCue::UiAccept); }                  // it is there already
			else if (IsLent() ? !SetLent(*Who, Button) : !Who->SetButton(Button, Now())) { Deny(); }
			else
			{
				Cue(EGloamCue::UiEquip);
				Say(FString::Printf(TEXT("%s is on %s"), *Name, *ButtonName(Button, Host && Host->IsPad())) + (IsLent() ? TEXT(" in your second hand") : TEXT("")), Amber);
			}
			if (bWaiting) { bWaiting = false; SetFocus(Selected); }
		}

		bool SetLent(UGloamHero& Who, int32 Button) const
		{
			const EGloamSpell Spell = Now();
			return Who.Change([Spell, Button](FGloamHeroSave& Data) { return GloamCalling::SetSecond(Data, Button, Spell); });
		}

		void Raise()
		{
			UGloamHero* Who = Hero();
			if (!Who) { return; }
			const FGloamSpellInfo& Row = GloamRules::Spell(Now());
			const int32* Bought = Who->Data().SpellRanks.Find(Now());
			if (Who->Data().Level < Row.UnlockLevel) { Deny(FString::Printf(TEXT("%s opens at level %d."), *Row.Name.ToString(), Row.UnlockLevel)); return; }
			if (Bought && *Bought >= GloamCalling::TopRank(Who->Data(), Now())) { Deny(IsLent() ? TEXT("A borrowed skill can be taken no further.") : TEXT("Points can take it no further.")); return; }
			if (Who->Data().SpellPoints <= 0) { Deny(FString::Printf(TEXT("No %s points to spend."), GloamClassText::Skill(Who->HeroClass()))); return; }
			if (Who->SpendSpellPoint(Now())) { Cue(EGloamCue::UiEquip); }
			else { Deny(); }
		}

		void DrawRow(FGloamGui& G, const UGloamHero& Who, int32 Id, const FSlateRect& R)
		{
			const EGloamSpell Spell = InRow(Id);
			if (Spell == EGloamSpell::None) { return; }
			const FGloamSpellInfo& Row = GloamRules::Spell(Spell);
			const int32 Rank = Who.RankOf(Spell);
			const bool bOpen = Who.Data().Level >= Row.UnlockLevel;
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			G.Plate(R, bLit ? Lit : Raised, Selected == Id ? Brass : BrassDim, 14.f, CutTL | CutBR);
			const float Tall = R.Bottom - R.Top;
			const float Middle = (R.Top + R.Bottom) * 0.5f;
			const bool bLent = Id > GloamConst::ClassSpellCount;
			G.Rect(FSlateRect(R.Left + 6.f, R.Top + Tall * 0.18f, R.Left + 11.f, R.Bottom - Tall * 0.18f), GloamElementColour(Row.Element));
			G.SpellPicture(Spell, Box(R.Left + 20.f, R.Top + 9.f, Tall - 18.f, Tall - 18.f), Rank > 0 ? 1.f : 0.35f);
			if (GloamPaths::IsWaiting(Who.Data(), Spell)) { GloamPathCards::Fork(G, FVector2f(R.Left + 96.f, R.Bottom - 20.f), 10.f, WithAlpha(Amber, G.Pulse())); }
			const int32 Path = GloamPaths::At(Who.Data(), Spell);
			G.Fit(FSlateRect(R.Left + 118.f, Middle - 37.f, R.Right - 206.f, Middle + 1.f), Row.Name.ToString(), 24.f, bLit ? Amber : Rank > 0 ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
			FString Under = Rank > 0 ? FString::Printf(TEXT("Rank %d"), Rank) : bOpen ? FString(TEXT("Not learned yet"))
				: FString::Printf(TEXT("Opens at level %d"), Row.UnlockLevel);
			if (Path > 0) { Under += TEXT(", ") + GloamPaths::Row(Spell, Path).Name.ToString(); }
			if (bLent) { Under += FString::Printf(TEXT(", of the %s"), *GloamClassText::Word(Who.Data().Calling)); }
			G.Fit(FSlateRect(R.Left + 118.f, Middle + 3.f, R.Right - 206.f, Middle + 35.f), Under, 18.f, Rank > 0 ? Ink : InkDim);
			const int32 Button = ButtonOf(Who, Spell);
			const FString Name = Id == 1 ? AGloamController::ButtonLabel(EGloamInput::Basic, G.bPad).ToString()
				: Button != INDEX_NONE ? ButtonName(Button, G.bPad) : FString();
			if (!Name.IsEmpty()) { G.Badge(R.Right - 22.f - G.BadgeWidth(Name, 17.f), (R.Top + R.Bottom) * 0.5f, Name, 17.f); }
			// The lenses in it, small, beside the button.
			const int32 Places = GloamRules::LensPlaces(Rank);
			for (int32 Place = 0; Place < FMath::Min(2, Places); ++Place)
			{
				const FGloamLens Lens = Who.LensOn(Spell, Place);
				const FVector2f At(R.Right - 176.f + Place * 46.f, (R.Top + R.Bottom) * 0.5f);
				if (Lens.IsValid()) { LensPicture(G, Lens, FSlateRect(At.X - 21.f, At.Y - 21.f, At.X + 21.f, At.Y + 21.f)); }
				else { G.Arc(At, 14.f, 0.f, 360.f, BrassDim, 2.f); }
			}
			if (bLit) { G.FocusFrame(R, 16.f); }
		}

		void DrawPlates(FGloamGui& G, const UGloamHero& Who, float X, float Y, float Size, float Pitch)
		{
			for (int32 i = 0; i < PlateCount(); ++i)
			{
				const FSlateRect R = Box(X + i * Pitch, Y, Size, Size);
				const EGloamSpell Spell = IsLent() ? Who.SecondOn(i) : Who.SpellOn(i);
				G.Hot(PlateBase + i, R);
				const bool bLit = G.Is(PlateBase + i);
				G.Plate(R, bLit ? Lit : Night, Spell == Now() ? Amber : Brass, 12.f, CutTL | CutBR);
				if (Spell != EGloamSpell::None) { G.SpellPicture(Spell, Grow(R, -6.f)); }
				const FString Name = ButtonName(i, G.bPad);
				G.Badge((R.Left + R.Right - G.BadgeWidth(Name)) * 0.5f, R.Bottom + 4.f, Name, 15.f, bLit);
				if (bLit) { G.FocusFrame(R, 14.f); }
			}
		}

		void DrawDetail(FGloamGui& G, const UGloamHero& Who)
		{
			const EGloamSpell Spell = Now();
			const FGloamSpellInfo& Row = GloamRules::Spell(Spell);
			const FGloamSheet& Sheet = Who.Sheet();
			const int32 Rank = Who.RankOf(Spell);
			const int32* Found = Who.Data().SpellRanks.Find(Spell);
			const int32 Bought = Found ? *Found : 0;
			const FSlateRect Side(808.f, 122.f, 1872.f, 990.f);
			G.Plate(Side, GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
			const float X = 842.f;
			const float Room = 996.f;
			G.SpellPicture(Spell, Box(X, 146.f, 112.f, 112.f));
			G.Fit(FSlateRect(X + 134.f, 146.f, X + Room, 196.f), Row.Name.ToString(), 32.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			// A lens may have changed the element.
			FGloamLensEffect Effect;
			GloamRules::Tuned(Who.Data(), Spell, FMath::Max(1, Rank), &Effect);
			const EGloamElement Element = Effect.Element < EGloamElement::Count ? Effect.Element : Row.Element;
			const FString Kind = Rank <= 0 ? FString::Printf(TEXT("%s, not learned"), ElementName(Element))
				: Rank > Bought ? FString::Printf(TEXT("%s, rank %d (%d from gear)"), ElementName(Element), Rank, Rank - Bought)
				: FString::Printf(TEXT("%s, rank %d"), ElementName(Element), Rank);
			G.Fit(FSlateRect(X + 134.f, 200.f, X + Room - 330.f, 234.f), Kind, 20.f, GloamElementColour(Element));
			FString Set;
			for (int32 Place = 0; Place < 2; ++Place)
			{
				const FGloamLens Lens = Who.LensOn(Spell, Place);
				if (Lens.IsValid()) { Set += (Set.IsEmpty() ? FString() : FString(TEXT(", "))) + FString::Printf(TEXT("%s %d"), *GloamRules::Lens(Lens.Kind).Name.ToString(), Lens.Quality); }
			}
			if (!Set.IsEmpty()) { G.Fit(FSlateRect(X + Room - 320.f, 200.f, X + Room, 234.f), TEXT("Lenses: ") + Set, 18.f, Brass, EGloamAlign::Right); }
			G.ParaIn(FSlateRect(X, 272.f, X + Room, 370.f), Row.Blurb.ToString(), 20.f, Ink);

			// Numbers now and one rank further.
			const bool bMore = Bought < GloamCalling::TopRank(Who.Data(), Spell);
			if (!IsLent())
			{
				const FString Hint = GloamCrests::Open(Who.Data(),Spell) ? TEXT("R3 / R   ") + GloamCrests::Description(Who.Data(),Spell)
					: FString::Printf(TEXT("Cap %d    /    Crest at 20 learned ranks"), GloamCrests::Limit(Who.Data().Level));
				G.Fit(FSlateRect(X + 134.f, 236.f, X + Room, 266.f), Hint, 18.f, GloamCrests::Open(Who.Data(),Spell) ? Amber : InkDim);
			}
			const int32 NextRank = Rank > 0 ? Rank + 1 : 1 + Sheet.BonusRanks;
			float Y = 376.f;
			const float ColA = X + 640.f;
			const float ColB = X + Room;
			G.Fit(FSlateRect(X + 400.f, Y, ColA, Y + 30.f), Rank > 0 ? FString::Printf(TEXT("Rank %d"), Rank) : FString(TEXT("Now")), 18.f, InkDim, EGloamAlign::Right);
			if (bMore) { G.Fit(FSlateRect(ColA + 40.f, Y, ColB, Y + 30.f), FString::Printf(TEXT("Rank %d"), NextRank), 18.f, InkDim, EGloamAlign::Right); }
			Y += 32.f;
			G.Rule(X + 5.f, Y, Room);
			Y += 8.f;
			const TArray<FSkillLine> Lines = SkillLines(Who, Spell, Who.Data(), Rank, Who.Data(), NextRank);
			const float LineTall = Lines.Num() > 8 ? 26.f : 31.f;                // lenses add lines; the milestones keep their place
			for (const FSkillLine& One : Lines)
			{
				if (Y + LineTall > 664.f) { break; }
				G.Fit(FSlateRect(X, Y, X + 400.f, Y + LineTall), One.Name, 19.f, Ink);
				G.Fit(FSlateRect(X + 400.f, Y, ColA, Y + LineTall), Rank > 0 ? One.Before : FString(TEXT("-")), 19.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
				if (bMore)
				{
					G.Fit(FSlateRect(ColA + 40.f, Y, ColB, Y + LineTall), One.After, 19.f, One.Change == 0 && Rank > 0 ? InkDim : One.Change < 0 ? Worse : Teal, EGloamAlign::Right, EGloamFace::Bold);
				}
				Y += LineTall;
			}

			Y = FMath::Max(Y + 12.f, 660.f);
			auto Milestone = [&](int32 At, const FText& Promise)
			{
				const bool bReached = Rank >= At;
				G.Disc(FVector2f(X + 9.f, Y + 15.f), 7.f, bReached ? Amber : BrassDim);
				G.Fit(FSlateRect(X + 28.f, Y, X + 130.f, Y + 30.f), FString::Printf(TEXT("Rank %d"), At), 18.f, bReached ? Amber : InkDim, EGloamAlign::Left, EGloamFace::Bold);
				Y += FMath::Max(30.f, G.ParaIn(FSlateRect(X + 140.f, Y, X + Room, Y + 60.f), Promise.ToString(), 18.f, bReached ? Ink : InkDim)) + 8.f;
			};
			Milestone(5, Row.RankFive);
			Milestone(10, Row.RankTen);

			if (!bWaiting)
			{
				const int32 Points = Who.Data().SpellPoints;
				FString RaiseLabel = Rank > 0 ? TEXT("Raise the rank") : TEXT("Learn");
				FString RaiseNote = GloamClassText::Points(Points, GloamClassText::Skill(Who.HeroClass())) + TEXT(" left");
				if (!bMore)
				{
					RaiseLabel = TEXT("Rank limit reached");
					RaiseNote = FString::Printf(TEXT("%d of %d learned ranks"), Bought, GloamCalling::TopRank(Who.Data(), Spell));
				}
				else if (Who.Data().Level < Row.UnlockLevel)
				{
					RaiseLabel = FString::Printf(TEXT("Opens at level %d"), Row.UnlockLevel);
				}
				G.Button(RaiseId, Box(X, 872.f, 440.f, 88.f), RaiseLabel, CanRaise(Who), RaiseNote);
				G.Fit(FSlateRect(1352.f, 832.f, 1852.f, 862.f), IsLent() ? TEXT("The buttons of your second hand") : TEXT("Your buttons"), 18.f, InkDim);
				DrawPathStrip(G, Who, Spell, Box(X, 808.f, 440.f, 54.f));
			}
		}

		// Which path the skill is on, or that there are two to choose from.
		void DrawPathStrip(FGloamGui& G, const UGloamHero& Who, EGloamSpell Spell, const FSlateRect& R)
		{
			if (!GloamPaths::Skills().Contains(Spell)) { return; }
			const float Side = R.Bottom - R.Top;
			const FSlateRect Words(R.Left + Side + 12.f, R.Top, R.Right - 12.f, R.Bottom);
			if (!GloamPaths::IsOpen(Who.Data(), Spell))
			{
				G.Fit(R, FString::Printf(TEXT("Two paths open at learned rank %d"), GloamPaths::FirstRank), 18.f, InkDim);
				return;
			}
			const int32 Path = GloamPaths::Chosen(Who.Data(), Spell);
			const bool bLit = G.Is(CardsId);
			G.Hot(CardsId, R);
			G.Plate(R, bLit ? Lit : Raised, Path > 0 ? Brass : WithAlpha(Amber, G.Pulse()), 12.f, CutTL | CutBR);
			if (Path > 0) { GloamPathCards::Picture(G, GloamPaths::Row(Spell, Path), Box(R.Left + 6.f, R.Top + 4.f, Side - 8.f, Side - 8.f)); }
			else { GloamPathCards::Fork(G, FVector2f(R.Left + Side * 0.5f + 2.f, (R.Top + R.Bottom) * 0.5f), 14.f, Amber); }
			G.Fit(Words, Path > 0 ? TEXT("Path: ") + GloamPaths::Row(Spell, Path).Name.ToString() : FString(TEXT("Two paths are open")), 20.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			if (bLit) { G.FocusFrame(R, 14.f); }
		}

		int32 Selected = 1;
		bool bWaiting = false;
		bool bCards = false;                       // the two paths are shown in place of the numbers
		bool bMayChange = false;                   // looked up when the cards open: the game stands still behind this page
	};

	// ------------------------------------------------------------ Attributes

	class FAttributesPage : public FTabPage
	{
	public:
		virtual int32 FirstFocus() const override { return Group * Rows + 1; }

		virtual void Focused(int32 Id, bool bByPad) override
		{
			if (IsAttribute(Id)) { Group = (Id - 1) / Rows; }
		}

		virtual bool RawKey(const FKey& Key) override
		{
			if (Key == EKeys::Gamepad_LeftTrigger || Key == EKeys::PageUp) { ShowGroup(Group - 1); return true; }
			if (Key == EKeys::Gamepad_RightTrigger || Key == EKeys::PageDown) { ShowGroup(Group + 1); return true; }
			return false;
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			const bool bSide = Direction == EGloamKey::Left || Direction == EGloamKey::Right;
			if (bSide && IsAttribute(Id))
			{
				ShowGroup(Group + (Direction == EGloamKey::Left ? -1 : 1));
				return true;
			}
			if (bSide && Id == FamiliarId)
			{
				ChangeFamiliar(Direction == EGloamKey::Left);
				return true;
			}
			if (bSide && Id == RefundId) { SetFocus(FamiliarId); return true; }
			if (Direction != EGloamKey::Up && Direction != EGloamKey::Down) { return false; }
			const int32 Next = VerticalTarget(Id, Direction == EGloamKey::Down);
			if (Next == INDEX_NONE) { return false; }
			SetFocus(Next);
			return true;
		}

		virtual void Draw(FGloamGui& G) override
		{
			UGloamHero* Who = Hero();
			if (!Who) { Dark(G); G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			DrawFrame(G, *Who);
			const FGloamHeroSave& Save = Who->Data();
			const int32 Points = Save.AttributePoints;
			const FString Bank = Points == 1 ? FString(TEXT("1 point left")) : FString::Printf(TEXT("%d points left"), Points);
			G.Fit(Box(48.f, 122.f, 264.f, 46.f), Bank, 24.f, Points > 0 ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
			DrawGroups(G);
			for (int32 I = 0; I < Rows; ++I) { DrawRow(G, *Who, Group * Rows + I, Box(48.f, 184.f + I * 146.f, 820.f, 130.f)); }

			const FGloamRefundQuote Quote = Who->RefundQuote();
			const bool bRefund = Quote.bHasPoints && Save.Filings >= Quote.Cost;
			G.Button(FamiliarId, Box(48.f, 776.f, 448.f, 92.f), GloamFamiliar::Name(Save), true, GloamFamiliar::Detail(Save));
			G.Picture(GloamFamiliar::Icon(Save), FString(), Box(496.f, 777.f, 90.f, 90.f), Brass);
			G.Button(RefundId, Box(586.f, 776.f, 282.f, 92.f), TEXT("Refund all points"), bRefund,
				Quote.bHasPoints ? ExactFilings(Quote.Cost) : FString(TEXT("None spent")));
			DrawRecord(G, *Who, FSlateRect(48.f, 892.f, 868.f, 990.f));

			// Keep the consequences of the highlighted action above the
			// scrolling sheet, even while looking at a long list of powers.
			const FSlateRect Top(912.f, 122.f, 1852.f, 426.f);
			G.Plate(Top, GloamStyle::Plate, Brass, 18.f, CutTL | CutBR);
			TArray<FGloamPrompt> List;
			if (G.Focus == FamiliarId)
			{
				DrawFamiliars(G, Save);
				List.Add({ EGloamKey::Left, TEXT("Change familiar"), 0.f, false });
				List.Add({ EGloamKey::Accept, TEXT("Next familiar"), 0.f, false });
			}
			else if (G.Focus == RefundId)
			{
				DrawRefund(G, Save, Quote);
				if (bRefund) { List.Add({ EGloamKey::Accept, TEXT("Review refund"), 0.f, false }); }
			}
			else
			{
				const int32 Id = IsAttribute(G.Focus) ? G.Focus : FirstFocus();
				const auto& Preview = Forecast.Get(*Who, static_cast<EGloamAttribute>(Id - 1));
				DrawPreview(G, Preview);
				if (Preview.OneCost > 0)
				{
					List.Add({ EGloamKey::Accept, GloamAttributePreview::SpendLabel(Preview.OneCost), 0.f, false });
					List.Add({ EGloamKey::Act, GloamAttributePreview::SpendLabel(Preview.ManyCost), 0.f, false });
				}
			}
			DrawSheet(G, *Who);
			List.Add({ EGloamKey::Mark, TEXT("Your life") });
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List);
			if (SheetScroll.Most > 1.f)
			{
				G.Fit(Box(1300.f, 1012.f, 548.f, 40.f), G.bPad ? TEXT("Right stick to scroll stats") : TEXT("Mouse wheel to scroll stats"),
					18.f, Ink, EGloamAlign::Right);
			}
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (Id >= GroupBase && Id < GroupBase + Groups) { ShowGroup(Id - GroupBase); return; }
			if (IsAttribute(Id)) { Spend(Id, 1); return; }
			if (Id == FamiliarId) { ChangeFamiliar(false); return; }
			if (Id != RefundId) { FTabPage::Accept(Id, bByPad); return; }
			const UGloamHero* Who = Hero();
			if (!Who) { return; }
			const FGloamRefundQuote Quote = Who->RefundQuote();
			if (!Quote.bHasPoints) { Deny(TEXT("There are no points to refund.")); return; }
			const int32 Cost = Quote.Cost;
			if (Who->Data().Filings < Cost) { Deny(FString::Printf(TEXT("You need %s more."), *ExactFilings(Cost - Who->Data().Filings))); return; }
			Ask(TEXT("Take back every point?"), FString::Printf(TEXT("All attribute, skill and mastery points come back to you, and %s are spent. Skills you no longer know leave their buttons."), *ExactFilings(Cost)),
				{ { TEXT("Take them back"), [this]()
					{
						UGloamHero* Again = Hero();
						if (Again && Again->RefundAll()) { Cue(EGloamCue::LevelUp); }
						else { Deny(TEXT("There is nothing to take back.")); }
					} }, { TEXT("Leave them"), nullptr } });
		}

		virtual void Press(EGloamKey Key) override
		{
			const int32 Id = FocusNow();
			if (Key == EGloamKey::Act) { if (IsAttribute(Id)) { Spend(Id, GloamAttributePreview::Batch); } }
			else if (Key == EGloamKey::Drop) { ShowGroup(Group - 1); }
			else if (Key == EGloamKey::Mark) { if (UGloamUi* Screens = Ui()) { Cue(EGloamCue::UiAccept); Screens->OpenScreen(EGloamScreen::Life); } }
			else { FTabPage::Press(Key); }
		}

		virtual void Scroll(float Amount) override { SheetScroll.By(Amount); }

	private:
#if WITH_DEV_AUTOMATION_TESTS
		friend class FGloamAttributePagesTest;
#endif
		static constexpr int32 Rows = 4;
		static constexpr int32 Groups = 3;
		static constexpr int32 FamiliarId = 21;
		static constexpr int32 RefundId = 22;
		static constexpr int32 GroupBase = 50;
		static_assert(Rows * Groups == GloamCount<EGloamAttribute>() && Rows * Groups < FamiliarId);
		int32 Group = 0;

		static FString ExactFilings(int32 Count)
		{
			return FText::AsNumber(Count).ToString() + (Count == 1 ? TEXT(" filing") : TEXT(" filings"));
		}

		static bool IsAttribute(int32 Id) { return Id >= 1 && Id <= Rows * Groups; }

		int32 VerticalTarget(int32 Id, bool bDown) const
		{
			// The fifth stop is always the familiar. Refund is a separate, confirmed sixth stop.
			const int32 First = FirstFocus();
			const int32 Last = First + Rows - 1;
			if (Id == FamiliarId) { return bDown ? RefundId : Last; }
			if (Id == RefundId) { return bDown ? First : FamiliarId; }
			if (Id < First || Id > Last) { return INDEX_NONE; }
			if (bDown) { return Id == Last ? FamiliarId : Id + 1; }
			return Id == First ? RefundId : Id - 1;
		}

		void ShowGroup(int32 Next)
		{
			const int32 Id = FocusNow();
			const int32 Row = IsAttribute(Id) ? (Id - 1) % Rows : 0;
			Group = (Next + Groups) % Groups;
			if (Host) { Host->Turned(FirstFocus() + Row); }
			Cue(EGloamCue::UiMove);
		}

		void ChangeFamiliar(bool bPrevious)
		{
			if (UGloamHero* Owner = Hero(); Owner && Owner->Change(bPrevious ? GloamFamiliar::Previous : GloamFamiliar::Cycle))
			{
				Cue(EGloamCue::UiEquip);
			}
		}

		void DrawGroups(FGloamGui& G) const
		{
			const TCHAR* Titles[] = { TEXT("Core"), TEXT("Power"), TEXT("Technique") };
			static_assert(UE_ARRAY_COUNT(Titles) == Groups);
			G.Badge(335.f, 146.f, G.bPad ? TEXT("LT") : TEXT("PgUp"), 15.f, true);
			G.Badge(804.f, 146.f, G.bPad ? TEXT("RT") : TEXT("PgDn"), 15.f, true);
			for (int32 i = 0; i < Groups; ++i)
			{
				const int32 Id = GroupBase + i;
				const FSlateRect R = Box(406.f + i * 132.f, 122.f, 126.f, 48.f);
				G.Hot(Id, R, 0.f, true);
				const bool bHere = i == Group;
				const bool bOver = G.Hovered == Id && !G.bPad;
				G.Plate(R, bHere || bOver ? Lit : Raised, bHere ? Brass : BrassDim, 10.f, CutTL | CutBR);
				G.Fit(Grow(R, -6.f), Titles[i], 18.f, bHere ? Amber : Ink, EGloamAlign::Centre, EGloamFace::Bold);
			}
		}

		void Spend(int32 Id, int32 Count)
		{
			UGloamHero* Who = Hero();
			const int32 Price = Who ? GloamAttributePreview::Cost(Who->Data().AttributePoints, Count) : 0;
			int32 Spent = 0;
			while (Who && Spent < Price && Who->SpendAttribute(static_cast<EGloamAttribute>(Id - 1))) { ++Spent; }
			if (Spent > 0) { Cue(EGloamCue::UiEquip); }
			else { Deny(TEXT("No attribute points to spend.")); }
		}

		static FName AttributeIcon(const UGloamHero& Who, EGloamAttribute Which)
		{
			using S = EGloamStat;
			constexpr S Icons[] = { S::Insight, S::Health, S::Mana, S::Reflex, S::WeaponDamage, S::ManaRegen,
				S::Armour, S::Luck, S::CritChance, S::CooldownCut, S::MoveSpeed, S::SpellRanks };
			static_assert(UE_ARRAY_COUNT(Icons) == GloamCount<EGloamAttribute>());
			return Which == EGloamAttribute::Bond ? GloamFamiliar::Icon(Who.Data()) : StatIcon(Icons[GloamIndex(Which)]);
		}

		void DrawRow(FGloamGui& G, const UGloamHero& Who, int32 Index, const FSlateRect& R)
		{
			const EGloamAttribute Which = static_cast<EGloamAttribute>(Index);
			const int32 Id = Index + 1;
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			const bool bCan = Who.Data().AttributePoints > 0;
			G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 16.f, CutTL | CutBR);
			const FName Icon = AttributeIcon(Who, Which);
			const bool bIcon = G.HasPicture(Icon);
			if (bIcon) { G.Picture(Icon, FString(), Box(R.Left + 16.f, R.Top + 28.f, 74.f, 74.f), Brass); }
			const float Left = R.Left + (bIcon ? 100.f : 28.f);
			G.Fit(FSlateRect(Left, R.Top + 10.f, R.Right - 185.f, R.Top + 51.f), GloamRules::AttributeName(Which).ToString(),
				25.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
			G.ParaIn(FSlateRect(Left, R.Top + 54.f, R.Right - 184.f, R.Bottom - 8.f),
				GloamAttributePreview::Blurb(Who, Which), 18.f, Ink);
			const int32 Total = Who.Sheet().Attributes[Index];
			const int32 Bonus = Total - Who.Data().Attributes.FindRef(Which);
			const float Right = R.Right - (bCan ? 72.f : 28.f);
			G.Fit(FSlateRect(R.Right - 174.f, R.Top + (Bonus ? 14.f : 32.f), Right, R.Top + (Bonus ? 78.f : 98.f)),
				FString::FromInt(Total), 36.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
			if (Bonus)
			{
				G.Fit(FSlateRect(R.Right - 173.f, R.Top + 80.f, R.Right - 20.f, R.Top + 112.f),
					FString::Printf(TEXT("%+d bonus"), Bonus), 17.f, Bonus > 0 ? Teal : Coral, EGloamAlign::Right);
			}
			if (bCan)
			{
				const FVector2f Mid(R.Right - 37.f, R.Top + (Bonus ? 46.f : 65.f));
				G.Rect(Box(Mid.X - 13.f, Mid.Y - 2.f, 26.f, 4.f), Amber);
				G.Rect(Box(Mid.X - 2.f, Mid.Y - 13.f, 4.f, 26.f), Amber);
			}
			if (bLit) { G.FocusFrame(R, 18.f); }
		}

		static void DrawPreview(FGloamGui& G, const GloamAttributePreview::FPreview& Preview)
		{
			const bool bReady = Preview.OneCost > 0;
			const bool bBatch = Preview.ManyCost > 1;
			const int32 Base = GloamAttributeBase(Preview.Attribute);
			G.Fit(Box(936.f, 133.f, 370.f, 39.f), bReady ? TEXT("Point preview") : TEXT("Next point preview"),
				23.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(Box(1318.f, 134.f, 510.f, 36.f), FString::Printf(TEXT("%d base      %d invested      %+d bonus"),
				Base, Preview.Own - Base, Preview.Bonus), 18.f, Ink, EGloamAlign::Right);

			// If the last point is all that's left, both buttons do the same
			// thing. Give the value and its change a whole column each.
			constexpr float OneX = 1330.f;
			constexpr float ManyX = 1584.f;
			constexpr float Wide = 244.f;
			auto Header = [&](float Left, const FString& Title, EGloamKey Key, bool bButton)
			{
				if (bButton)
				{
					const FString Label = GloamNav::Label(Key, G.bPad);
					const float Icons = G.BadgeWidth(Label, 15.f) + 12.f;
					const float TextWidth = FMath::Min(G.Measure(Title, 18.f, EGloamFace::Bold).X + 4.f, Wide - Icons);
					const float At = Left + (Wide - Icons - TextWidth) * .5f;
					G.Badge(At, 191.f, Label, 15.f, true);
					G.Fit(Box(At + Icons, 172.f, TextWidth, 38.f), Title, 18.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
				}
				else { G.Fit(Box(Left, 172.f, Wide, 38.f), Title, 18.f, Ink, EGloamAlign::Centre, EGloamFace::Bold); }
			};
			G.Fit(Box(1162.f, 172.f, 148.f, 38.f), TEXT("Now"), 18.f, InkDim, EGloamAlign::Right, EGloamFace::Bold);
			Header(OneX, bReady ? GloamAttributePreview::SpendLabel(Preview.OneCost) : FString(TEXT("With 1 point")),
				EGloamKey::Accept, bReady && bBatch);
			Header(ManyX, bBatch ? GloamAttributePreview::SpendLabel(Preview.ManyCost) : FString(TEXT("Change")), EGloamKey::Act, bBatch);

			const int32 Count = Preview.Lines.Num();
			const float Step = 156.f / FMath::Max(Count, 3);
			const float First = 215.f + (156.f - Count * Step) * .5f;
			for (int32 I = 0; I < Count; ++I)
			{
				const GloamAttributePreview::FLine& Line = Preview.Lines[I];
				const float Top = First + I * Step;
				const float High = Step - 2.f;
				const FLinearColor Tone = I ? Ink : Amber;
				if (I % 2 == 0) { G.Rect(Box(930.f, Top, 902.f, High), WithAlpha(Raised, .6f)); }
				G.Fit(Box(939.f, Top, 220.f, High), Line.Name, 18.f, Tone, EGloamAlign::Left, I ? EGloamFace::Body : EGloamFace::Bold);
				G.Fit(Box(1162.f, Top, 148.f, High), GloamAttributePreview::Value(Line.Unit, Line.Now), 19.f, Tone, EGloamAlign::Right);
				auto Result = [&](float Left, float After)
				{
					const FLinearColor DeltaTone = After == Line.Now ? InkDim : Line.Better(After) ? Teal : Coral;
					const FString NewValue = GloamAttributePreview::Value(Line.Unit, After);
					const FString Delta = GloamAttributePreview::Change(Line, After);
					if (bBatch)
					{
						G.Fit(Box(Left, Top, 134.f, High), NewValue, 19.f, Tone, EGloamAlign::Right, EGloamFace::Bold);
						G.Fit(Box(Left + 145.f, Top, 99.f, High), Delta, 17.f, DeltaTone);
					}
					else
					{
						G.Fit(Box(OneX, Top, Wide, High), NewValue, 20.f, Tone, EGloamAlign::Centre, EGloamFace::Bold);
						G.Fit(Box(ManyX, Top, Wide, High), Delta, 19.f, DeltaTone, EGloamAlign::Centre, EGloamFace::Bold);
					}
				};
				Result(OneX, Line.One);
				if (bBatch) { Result(ManyX, Line.Many); }
			}
			G.Rect(Box(936.f, 377.f, 892.f, 1.f), BrassDim);
			G.Fit(Box(936.f, 381.f, 892.f, 34.f), Preview.Note(), 18.f, Preview.bNoGain ? Amber : Ink);
		}

		static void DrawFamiliars(FGloamGui& G, const FGloamHeroSave& Save)
		{
			G.Fit(Box(936.f, 133.f, 410.f, 39.f), TEXT("Traveling familiar"), 23.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(Box(1354.f, 134.f, 474.f, 36.f), TEXT("Switch freely without spending points"), 18.f, Ink, EGloamAlign::Right);
			FGloamHeroSave Choice;
			Choice.Level = Save.Level;
			for (int32 I = 0; I < 3; ++I)
			{
				Choice.Familiar = Save.Familiar;
				if (I == 0) { GloamFamiliar::Previous(Choice); }
				else if (I == 2) { GloamFamiliar::Cycle(Choice); }
				const bool bCurrent = I == 1;
				const bool bResting = GloamFamiliar::Active(Choice) == GloamFamiliar::Rest;
				const float X = 936.f + 300.f * I;
				G.Plate(Box(X, 182.f, 292.f, 145.f), bCurrent ? Lit : Raised, bCurrent ? Brass : BrassDim, 12.f, CutTL | CutBR);
				G.Fit(Box(X + 80.f, 188.f, 202.f, 30.f), bCurrent ? TEXT("Current") : I == 0 ? TEXT("Previous") : TEXT("Next"),
					17.f, bCurrent ? Amber : InkDim, EGloamAlign::Centre);
				G.Picture(GloamFamiliar::Icon(Choice), FString(), Box(X + 10.f, 190.f, 64.f, 64.f), Brass);
				G.Fit(Box(X + 80.f, 219.f, 202.f, 34.f), GloamFamiliar::Name(Choice), 19.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
				G.ParaIn(Box(X + 16.f, 259.f, 260.f, 60.f), bResting ? FString(TEXT("No familiar follows you.")) : GloamFamiliar::Detail(Choice), 17.f, Ink);
			}
			const FString Call = GloamFamiliar::CallName(Save);
			if (!Call.IsEmpty())
			{
				G.Rect(Box(936.f, 340.f, 3.f, 65.f), Amber);
				G.Fit(Box(954.f, 333.f, 520.f, 37.f), Call, 21.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
				G.Fit(Box(1484.f, 333.f, 340.f, 37.f), G.bPad ? TEXT("Hold A in combat") : TEXT("Hold E in combat"),
					19.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
				G.Fit(Box(954.f, 374.f, 870.f, 34.f), GloamFamiliar::CallDetail(Save), 18.f, Ink);
			}
		}

		static void DrawRefund(FGloamGui& G, const FGloamHeroSave& Save, const FGloamRefundQuote& Quote)
		{
			const bool bEnough = Save.Filings >= Quote.Cost;
			G.Fit(Box(936.f, 133.f, 420.f, 39.f), TEXT("Refund all points"), 23.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(Box(1362.f, 134.f, 466.f, 36.f), Quote.bHasPoints ? FString::Printf(TEXT("Cost    %s"), *ExactFilings(Quote.Cost))
				: FString(TEXT("No points spent")), 19.f, bEnough || !Quote.bHasPoints ? Ink : Coral, EGloamAlign::Right, EGloamFace::Bold);
			const TCHAR* const Pools[] = { TEXT("Attributes"), TEXT("Skills"), TEXT("Masteries") };
			const int32 Available[] = { Save.AttributePoints, Save.SpellPoints, Save.MasteryPoints };
			const int32 Returned[] = { Quote.Attributes, Quote.Skills, Quote.Masteries };
			G.Fit(Box(1190.f, 174.f, 190.f, 36.f), TEXT("Available"), 18.f, InkDim, EGloamAlign::Right);
			G.Fit(Box(1400.f, 174.f, 190.f, 36.f), TEXT("Returned"), 18.f, InkDim, EGloamAlign::Right);
			G.Fit(Box(1610.f, 174.f, 210.f, 36.f), TEXT("After refund"), 18.f, InkDim, EGloamAlign::Right);
			for (int32 I = 0; I < UE_ARRAY_COUNT(Pools); ++I)
			{
				const float Y = 215.f + 44.f * I;
				if (I % 2 == 0) { G.Rect(Box(930.f, Y, 902.f, 42.f), WithAlpha(Raised, .6f)); }
				G.Fit(Box(939.f, Y, 242.f, 42.f), Pools[I], 19.f, Ink);
				G.Fit(Box(1190.f, Y, 190.f, 42.f), FString::FromInt(Available[I]), 19.f, Ink, EGloamAlign::Right);
				G.Fit(Box(1400.f, Y, 190.f, 42.f), FString::Printf(TEXT("%+d"), Returned[I]), 19.f, Returned[I] ? Teal : InkDim, EGloamAlign::Right);
				G.Fit(Box(1610.f, Y, 210.f, 42.f), FString::FromInt(Available[I] + Returned[I]), 19.f, Amber, EGloamAlign::Right, EGloamFace::Bold);
			}
			FString Note = TEXT("After you spend points, you can reclaim them here.");
			if (Quote.bHasPoints)
			{
				Note = bEnough ? FString::Printf(TEXT("You keep %s. Skills you lose leave their buttons."), *ExactFilings(Save.Filings - Quote.Cost))
					: FString::Printf(TEXT("You need %s more to refund these points."), *ExactFilings(Quote.Cost - Save.Filings));
			}
			G.Fit(Box(936.f, 365.f, 892.f, 39.f), Note, 18.f, !bEnough && Quote.bHasPoints ? Coral : Ink);
		}

		// What this hero has done so far.
		void DrawRecord(FGloamGui& G, const UGloamHero& Who, const FSlateRect& R)
		{
			const FGloamHeroSave& Life = Who.Data();
			G.Plate(R, GloamStyle::Plate, BrassDim, 14.f, CutTL | CutBR);
			const TCHAR* const Names[] = { TEXT("Bosses"), TEXT("Side goals"), TEXT("Contracts"), TEXT("Foes felled"), TEXT("Deepest floor") };
			const int32 Values[] = { Life.BossesFelled, Life.BountiesDone, Life.ContractsDone, Life.Kills, Life.DeepestFloor };
			static_assert(UE_ARRAY_COUNT(Names) == UE_ARRAY_COUNT(Values), "One word for each figure");
			const float Wide = (R.Right - R.Left) / UE_ARRAY_COUNT(Names);
			for (int32 i = 0; i < UE_ARRAY_COUNT(Names); ++i)
			{
				const float X = R.Left + i * Wide;
				if (i > 0) { G.Rect(FSlateRect(X - 1.f, R.Top + 18.f, X + 1.f, R.Bottom - 18.f), BrassDim); }
				G.Fit(FSlateRect(X + 12.f, R.Top + 10.f, X + Wide - 12.f, R.Top + 56.f), Short(Values[i]), 28.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
				G.Fit(FSlateRect(X + 10.f, R.Top + 56.f, X + Wide - 10.f, R.Bottom - 10.f), Names[i], 18.f, Ink, EGloamAlign::Centre);
			}
		}

		void DrawSheet(FGloamGui& G, const UGloamHero& Who)
		{
			const FGloamSheet& S = Who.Sheet();
			const FGloamClassInfo& Kind = GloamRules::Class(Who.HeroClass());
			const FString Gauge = GloamClassText::Gauge(Who.HeroClass());
			const int32 Floor = Who.Data().CurrentFloor;
			using Unit = GloamAttributePreview::EUnit;
			auto Amount = [](float V) { return GloamAttributePreview::Value(Unit::Amount, V); };
			auto Rate = [](float V) { return GloamAttributePreview::Value(Unit::Percent, V); };
			struct FRow { FString Name; FString Reading; };
			const FRow Offence[] = {
				{ TEXT("Basic attack DPS"), Amount(S.DamagePerSecond) },
				{ TEXT("Weapon damage"), Amount(S.WeaponDamage) },
				{ TEXT("Critical chance"), Rate(S.CritChance) },
				{ TEXT("Critical bonus"), Rate(S.CritDamage) },
				{ TEXT("Attack speed"), Rate(S.CastRate) },
				{ TEXT("Cooldown time"), Rate(S.CooldownScale) },
				{ TEXT("Basic attack rank"), FString::FromInt(Who.RankOf(Kind.Spells[0])) },
				{ TEXT("Bonus skill ranks"), FString::FromInt(S.BonusRanks) },
				{ TEXT("Companion power"), Rate(S.CompanionScale) },
				{ TEXT("Loot luck"), Rate(S.Luck) } };
			const FRow Defence[] = {
				{ TEXT("Max health"), Amount(S.MaxHealth) },
				{ TEXT("Toughness"), Amount(S.Toughness) },
				{ TEXT("Armor"), Amount(S.Armour) },
				{ FString::Printf(TEXT("Blocked on floor %d"), Floor), Rate(GloamRules::ArmourCut(S.Armour, Floor)) },
				{ TEXT("Other damage reduction"), Rate(S.DamageCut) },
				{ TEXT("Health per kill"), Amount(S.Totals[GloamIndex(EGloamStat::HealthOnKill)]) },
				{ TEXT("Max ") + Gauge, Amount(S.MaxMana) },
				{ Gauge + TEXT(" per second"), Kind.bGaugeStartsEmpty ? FString(TEXT("Combat only")) : Amount(S.ManaPerSecond) },
				{ TEXT("Move speed"), Rate(S.MoveScale) },
				{ TEXT("Slipstep wait"), GloamAttributePreview::Value(Unit::Seconds, S.DodgeCooldown) } };
			static_assert(UE_ARRAY_COUNT(Offence) == UE_ARRAY_COUNT(Defence));

			const FSlateRect Side(912.f, 440.f, 1852.f, 990.f);
			G.Plate(Side, GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
			const FSlateRect View(936.f, 456.f, 1824.f, 972.f);
			const float X = View.Left;
			const float Room = View.Right - View.Left;
			G.BeginScroll(View);
			const float Start = View.Top - SheetScroll.Now;
			float Y = Start;
			constexpr float Split = 32.f;
			const float Width = (Room - Split) * .5f;
			const float OtherX = X + Width + Split;
			G.Fit(Box(X, Y, Width, 32.f), TEXT("Attack and loot"), 19.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(Box(OtherX, Y, Width, 32.f), TEXT("Survival and movement"), 19.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			Y += 36.f;
			for (int32 I = 0; I < UE_ARRAY_COUNT(Offence); ++I)
			{
				auto Row = [&](float Left, const FRow& Entry)
				{
					if (I % 2 == 0) { G.Rect(Box(Left, Y, Width, 31.f), WithAlpha(Raised, .6f)); }
					G.Fit(Box(Left + 5.f, Y, 258.f, 31.f), Entry.Name, 17.f, Ink);
					G.Fit(Box(Left + 268.f, Y, Width - 273.f, 31.f), Entry.Reading, 18.f, Amber, EGloamAlign::Right, EGloamFace::Bold);
				};
				Row(X, Offence[I]);
				Row(OtherX, Defence[I]);
				Y += 31.f;
			}
			// All ten elements fit above the fold, even with active set powers.
			constexpr int32 Across = 5;
			const float Step = (Room + 6.f) / Across;
			G.Fit(Box(X, Y + 4.f, Room, 32.f), TEXT("Damage by element"), 19.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			Y += 40.f;
			for (int32 I = 0; I < GloamCount<EGloamElement>(); ++I)
			{
				const EGloamElement Element = static_cast<EGloamElement>(I);
				const FLinearColor Tone = GloamElementColour(Element);
				const float Left = X + Step * (I % Across);
				const float Top = Y + 62.f * (I / Across);
				G.Rect(Box(Left, Top, Step - 6.f, 57.f), WithAlpha(Tone, .09f));
				G.Rect(Box(Left, Top, 3.f, 57.f), Tone);
				G.Fit(Box(Left + 5.f, Top + 1.f, Step - 16.f, 25.f), ElementName(Element), 16.f, FMath::Lerp(Tone, Ink, .59f), EGloamAlign::Centre);
				G.Fit(Box(Left + 5.f, Top + 26.f, Step - 16.f, 30.f), Rate(S.ElementScale[I]), 18.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
			}
			Y += FMath::DivideAndRoundUp(GloamCount<EGloamElement>(), Across) * 62.f;
			for (int32 i = 1; i < GloamCount<EGloamKeystone>(); ++i)
			{
				const EGloamKeystone Stone = static_cast<EGloamKeystone>(i);
				if (!S.Has(Stone)) { continue; }
				Y += 14.f;
				G.Picture(KeystoneIcon(Stone), FString(), Box(X, Y, 44.f, 44.f), Brass);
				G.Fit(Box(X + 56.f, Y + 4.f, Room - 56.f, 34.f), GloamRules::KeystoneName(Stone).ToString(), 21.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
				Y += 46.f;
				Y += G.Para(X, Y, Room, GloamRules::KeystoneBlurb(Stone).ToString(), 18.f, Ink);
			}
			for (const FGloamSetInfo& Set : GloamRules::Sets())
			{
				if (Set.Power == EGloamSetPower::None || !S.Has(Set.Power)) { continue; }
				Y += 14.f;
				G.Fit(Box(X, Y, Room, 34.f), Set.Name.ToString(), 21.f, GloamRarityColour(EGloamRarity::Matched), EGloamAlign::Left, EGloamFace::Bold);
				Y += 34.f;
				Y += G.Para(X, Y, Room, Set.Blurb.ToString(), 18.f, Ink);
			}
			for (int32 i = 1; i < GloamCount<EGloamPower>(); ++i)
			{
				const EGloamPower Power = static_cast<EGloamPower>(i);
				if (!S.Has(Power)) { continue; }
				Y += 14.f;
				G.Fit(Box(X, Y, Room, 34.f), GloamRules::PowerName(Power).ToString(), 21.f, GloamRarityColour(EGloamRarity::Storied), EGloamAlign::Left, EGloamFace::Bold);
				Y += 34.f;
				Y += G.Para(X, Y, Room, GloamRules::PowerBlurb(Power).ToString(), 18.f, Ink);
			}
			G.EndScroll(View, SheetScroll, Y - Start);
		}

		GloamAttributePreview::FCache Forecast;
		FGloamScroll SheetScroll;
	};

#if WITH_DEV_AUTOMATION_TESTS
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAttributePagesTest, "Gloamdelve.Ui.AttributePages",
		EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

	bool FGloamAttributePagesTest::RunTest(const FString& Parameters)
	{
		FAttributesPage Page;
		TSet<int32> Seen;
		for (int32 Group = 0; Group < FAttributesPage::Groups; ++Group)
		{
			const int32 First = Page.FirstFocus();
			int32 Id = First;
			for (int32 Row = 0; Row < FAttributesPage::Rows; ++Row)
			{
				Seen.Add(Id);
				TestTrue(TEXT("Each visible attribute is spendable"), FAttributesPage::IsAttribute(Id));
				const EGloamAttribute Which = static_cast<EGloamAttribute>(Id - 1);
				TestFalse(TEXT("Attribute has a name"), GloamRules::AttributeName(Which).IsEmpty());
				TestFalse(TEXT("Attribute has an explanation"), GloamRules::AttributeBlurb(Which).IsEmpty());
				const int32 Next = Page.VerticalTarget(Id, true);
				TestEqual(TEXT("Up reverses down"), Page.VerticalTarget(Next, false), Id);
				Id = Next;
			}
			TestEqual(TEXT("Fifth stop is the familiar"), Id, FAttributesPage::FamiliarId);
			TestFalse(TEXT("Cycling a familiar never spends a point"), FAttributesPage::IsAttribute(Id));
			Id = Page.VerticalTarget(Id, true);
			TestEqual(TEXT("Refund has a separate stop"), Id, FAttributesPage::RefundId);
			TestFalse(TEXT("Refund never spends a point"), FAttributesPage::IsAttribute(Id));
			TestEqual(TEXT("Down returns to the first attribute"), Page.VerticalTarget(Id, true), First);
			Page.RawKey(EKeys::Gamepad_RightTrigger);
			const int32 Moved = Page.FirstFocus();
			Page.RawKey(EKeys::Gamepad_LeftTrigger);
			TestEqual(TEXT("LT reverses RT"), Page.FirstFocus(), First);
			Page.RawKey(EKeys::PageDown);
			TestEqual(TEXT("Page Down agrees with RT"), Page.FirstFocus(), Moved);
		}
		TestEqual(TEXT("Each attribute can be reached"), Seen.Num(), GloamCount<EGloamAttribute>());
		TestEqual(TEXT("Right trigger wraps"), Page.FirstFocus(), 1);
		TSet<FString> Elements;
		for (int32 i = 0; i < GloamCount<EGloamElement>(); ++i) { Elements.Add(ElementName(static_cast<EGloamElement>(i))); }
		TestEqual(TEXT("Each element has a distinct label"), Elements.Num(), GloamCount<EGloamElement>());
		return true;
	}
#endif

	// ------------------------------------------------------------ Masteries

	// Three branches side by side. Each runs down through five nodes to a keystone, and on to a node without an end.
	class FMasteriesPage : public FTabPage
	{
	public:
		virtual int32 FirstFocus() const override
		{
			const UGloamHero* Who = Hero();
			if (Who)
			{
				for (const FGloamMasteryNode& Node : GloamRules::Masteries(Who->HeroClass()))
				{
					if (Who->CanSpendMastery(Node.Id)) { return IdOf(Node); }
				}
			}
			return NodeBase;
		}

		virtual void Focused(int32 Id, bool bByPad) override { if (IsNode(Id)) { Selected = Id; LastTier = (Id - NodeBase) % Tiers; } else if (IsCross(Id)) { Selected = Id; } }
		virtual void Step(float DeltaTime) override { Flash = FMath::Max(0.f, Flash - DeltaTime * 1.8f); }

		virtual void Draw(FGloamGui& G) override
		{
			const UGloamHero* Who = Hero();
			if (!Who) { Dark(G); G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			DrawFrame(G, *Who);
			for (int32 i = 0; i < GloamConst::MasteryBranches; ++i)
			{
				const float X = 48.f + i * ColumnStep;
				G.Plate(FSlateRect(X, 110.f, X + ColumnWide, 992.f), WithAlpha(GloamStyle::Plate, 0.65f), BrassDim, 18.f, CutTL | CutBR, 1.5f);
				G.Fit(FSlateRect(X + 24.f, 116.f, X + ColumnWide - 90.f, 158.f), GloamRules::BranchName(Who->HeroClass(), i).ToString().ToUpper(), 24.f, Brass,
					EGloamAlign::Left, EGloamFace::Bold);
				G.Fit(FSlateRect(X + ColumnWide - 90.f, 116.f, X + ColumnWide - 20.f, 158.f), FString::FromInt(SpentIn(*Who, i)), 22.f, InkDim, EGloamAlign::Right, EGloamFace::Bold);
			}
			const TArray<FGloamMasteryNode>& Nodes = GloamRules::Masteries(Who->HeroClass());
			for (const FGloamMasteryNode& Node : Nodes) { DrawLink(G, *Who, Node); }     // lines lie under every node
			for (const FGloamMasteryNode& Node : Nodes) { DrawNode(G, *Who, Node); }
			const FGloamMasteryNode* Now = NodeAt(*Who, Selected);
			if (IsCross(Selected)) { DrawCrossDetail(G, *Who, Selected - CrossBase); }
			else { DrawDetail(G, *Who, Now); }
			for (int32 i = 0; i < GloamCrossroads::PerClass; ++i) { DrawCross(G, *Who, i); }

			TArray<FGloamPrompt> List;
			if (Now && StateOf(*Who, *Now) == EState::Open && Who->MasteryPoints() > 0)
			{
				List.Add({ EGloamKey::Accept, TEXT("Spend 1"), 0.f, false });
				if (Now->MaxRank != 1) { List.Add({ EGloamKey::Act, Now->MaxRank > 0 ? TEXT("Fill it") : TEXT("Spend 5") }); }
			}
			else if (IsCross(Selected) && GloamCrossroads::WhyNot(Who->Data(), Selected - CrossBase) == GloamCrossroads::EWhy::Open)
			{
				List.Add({ EGloamKey::Accept, TEXT("Light it"), 0.f, false });
			}
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (IsNode(Id) || IsCross(Id)) { Selected = Id; Spend(1); }
			else if (Id == SpendId) { Spend(1); }
			else { FTabPage::Accept(Id, bByPad); }
		}

		virtual void Press(EGloamKey Key) override
		{
			if (Key == EGloamKey::Act) { Spend(5); }
			else { FTabPage::Press(Key); }
		}

		// Exact steps through the board, so the stick always lands on the neighbour.
		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			if (!IsNode(Id))
			{
				if (Id == SpendId) { SetFocus(Selected); return true; }
				return IsCross(Id) && SteerCross(Id - CrossBase, Direction);
			}
			if (const int32 Between = CrossBeside(Id, Direction); Between >= 0) { SetFocus(CrossBase + Between); return true; }
			int32 Branch = (Id - NodeBase) / Tiers;
			int32 Tier = (Id - NodeBase) % Tiers;
			switch (Direction)
			{
			case EGloamKey::Up:    Tier = FMath::Max(0, Tier - 1); break;
			case EGloamKey::Down:  Tier = FMath::Min(Tiers - 1, Tier + 1); break;
			case EGloamKey::Left:  Branch = (Branch + GloamConst::MasteryBranches - 1) % GloamConst::MasteryBranches; break;
			case EGloamKey::Right: Branch = (Branch + 1) % GloamConst::MasteryBranches; break;
			default: return false;
			}
			SetFocus(NodeBase + Branch * Tiers + Tier);
			return true;
		}

	private:
		enum class EState : uint8 { Locked, Open, Full };
		static constexpr int32 SpendId = 10;
		static constexpr int32 NodeBase = 100;
		static constexpr int32 Tiers = GloamConst::MasteryTiers + 1;       // with the endless node
		static constexpr float ColumnStep = 408.f;
		static constexpr float ColumnWide = 392.f;

		static bool IsNode(int32 Id) { return Id >= NodeBase && Id < NodeBase + GloamConst::MasteryBranches * Tiers; }
		static constexpr int32 CrossBase = 200;                            // crossroads: in the gap to the right of branch 0, 1 and 2
		static bool IsCross(int32 Id) { return Id >= CrossBase && Id < CrossBase + GloamCrossroads::PerClass; }
		static int32 IdOf(const FGloamMasteryNode& Node) { return NodeBase + Node.Branch * Tiers + Node.Tier; }

		static const FGloamMasteryNode* Find(const UGloamHero& Who, int32 Branch, int32 Tier)
		{
			return GloamRules::Masteries(Who.HeroClass()).FindByPredicate([Branch, Tier](const FGloamMasteryNode& One) { return One.Branch == Branch && One.Tier == Tier; });
		}

		static const FGloamMasteryNode* NodeAt(const UGloamHero& Who, int32 Id)
		{
			return IsNode(Id) ? Find(Who, (Id - NodeBase) / Tiers, (Id - NodeBase) % Tiers) : nullptr;
		}

		// Points needed in the node above: three for a plain node, all five for the keystone, the keystone for the endless one.
		static int32 NeedAbove(int32 Tier)
		{
			return Tier <= 0 ? 0 : Tier == GloamConst::MasteryTiers ? 1 : Tier == GloamConst::MasteryTiers - 1 ? 5 : 3;
		}

		static EState StateOf(const UGloamHero& Who, const FGloamMasteryNode& Node)
		{
			const int32 Rank = Who.MasteryRank(Node.Id);
			if (Node.MaxRank > 0 && Rank >= Node.MaxRank) { return EState::Full; }
			if (Who.CanSpendMastery(Node.Id)) { return EState::Open; }
			const FGloamMasteryNode* Above = Node.Tier > 0 ? Find(Who, Node.Branch, Node.Tier - 1) : nullptr;
			return !Above || Who.MasteryRank(Above->Id) >= NeedAbove(Node.Tier) ? EState::Open : EState::Locked;
		}

		static int32 SpentIn(const UGloamHero& Who, int32 Branch)
		{
			int32 Sum = 0;
			for (const FGloamMasteryNode& Node : GloamRules::Masteries(Who.HeroClass())) { if (Node.Branch == Branch) { Sum += Who.MasteryRank(Node.Id); } }
			return Sum;
		}

		static FVector2f Seat(const FGloamMasteryNode& Node)
		{
			const float X = 48.f + Node.Branch * ColumnStep + 76.f;
			const float Y = Node.Tier < GloamConst::MasteryTiers - 1 ? 210.f + Node.Tier * 116.f : Node.Tier == GloamConst::MasteryTiers - 1 ? 800.f : 930.f;
			return FVector2f(X, Y);
		}

		static float SizeOf(const FGloamMasteryNode& Node) { return Node.Keystone != EGloamKeystone::None ? 54.f : 40.f; }
		static FName IconOf(const FGloamMasteryNode& Node) { return Node.Keystone != EGloamKeystone::None ? KeystoneIcon(Node.Keystone) : StatIcon(Node.PerRank.Stat); }

		void Spend(int32 Count)
		{
			UGloamHero* Who = Hero();
			if (Who && IsCross(Selected)) { LightCross(*Who, Selected - CrossBase); return; }
			const FGloamMasteryNode* Node = Who ? NodeAt(*Who, Selected) : nullptr;
			if (!Node) { Deny(); return; }
			int32 Spent = 0;
			while (Spent < Count && Who->CanSpendMastery(Node->Id) && Who->SpendMastery(Node->Id)) { ++Spent; }
			if (Spent > 0)
			{
				Flash = 1.f;
				Cue(EGloamCue::MasteryGained);
				if (Node->Keystone != EGloamKeystone::None) { Say(Node->Name.ToString() + TEXT(" is yours"), Amber); }
				return;
			}
			const EState State = StateOf(*Who, *Node);
			Deny(State == EState::Full ? TEXT("That one is full.") : State == EState::Locked ? TEXT("The one above needs more points first.") : TEXT("No mastery points to spend."));
		}

		// The line down to the next node fills as this one gathers the points it needs.
		void DrawLink(FGloamGui& G, const UGloamHero& Who, const FGloamMasteryNode& Node)
		{
			const FGloamMasteryNode* Next = Find(Who, Node.Branch, Node.Tier + 1);
			if (!Next) { return; }
			const FVector2f A = Seat(Node) + FVector2f(0.f, SizeOf(Node) + 4.f);
			const FVector2f B = Seat(*Next) - FVector2f(0.f, SizeOf(*Next) + 4.f);
			const float Share = FMath::Clamp(static_cast<float>(Who.MasteryRank(Node.Id)) / FMath::Max(1, NeedAbove(Next->Tier)), 0.f, 1.f);
			G.Rect(FSlateRect(A.X - 4.f, A.Y, A.X + 4.f, B.Y), BrassDim);
			if (Share > 0.f) { G.Rect(FSlateRect(A.X - 3.f, A.Y, A.X + 3.f, FMath::Lerp(A.Y, B.Y, Share)), Share >= 1.f ? Amber : Brass); }
		}

		void DrawNode(FGloamGui& G, const UGloamHero& Who, const FGloamMasteryNode& Node)
		{
			const int32 Id = IdOf(Node);
			const FVector2f At = Seat(Node);
			const float Size = SizeOf(Node);
			const EState State = StateOf(Who, Node);
			const int32 Rank = Who.MasteryRank(Node.Id);
			const bool bReady = State == EState::Open && Who.MasteryPoints() > 0;
			const FSlateRect Row(At.X - 66.f, At.Y - Size - 1.f, At.X + 306.f, At.Y + Size + 1.f);
			G.Hot(Id, Row);
			const bool bLit = G.Is(Id);
			if (bLit) { G.Plate(Row, Lit, Brass, 14.f, CutTL | CutBR); }

			// Locked is dark with a lock, open has a ring that waits to be filled, full is solid brass.
			if (bReady) { G.Disc(At, Size + 7.f, WithAlpha(Amber, 0.20f * G.Pulse())); }
			if (State == EState::Full) { G.Disc(At, Size + 3.f, Brass); }
			G.Disc(At, Size - 4.f, State == EState::Locked ? Night : FLinearColor(0.030f, 0.036f, 0.044f));
			const float Icon = Node.Keystone != EGloamKeystone::None ? Size - 3.f : Size * 0.66f;
			G.Picture(IconOf(Node), FString(), FSlateRect(At.X - Icon, At.Y - Icon, At.X + Icon, At.Y + Icon), Brass, State == EState::Locked ? 0.22f : 1.f);
			if (State != EState::Full)
			{
				G.Arc(At, Size, 0.f, 360.f, State == EState::Locked ? BrassDim : WithAlpha(Brass, 0.55f), 3.f);
				if (Node.MaxRank > 1 && Rank > 0) { G.Band(At, Size - 3.f, Size + 4.f, 0.f, 360.f * Rank / Node.MaxRank, Amber); }
				else if (Node.MaxRank == 0 && Rank > 0) { G.Band(At, Size - 3.f, Size + 4.f, 0.f, 360.f, Amber); }
			}
			if (Node.MaxRank > 1)
			{
				for (int32 i = 0; i < Node.MaxRank; ++i)         // a notch between ranks, so the ring can be counted
				{
					const float Turned = 360.f * i / Node.MaxRank;
					G.Line(Around(At, Size - 4.f, Turned), Around(At, Size + 5.f, Turned), Night, 3.f);
				}
			}
			if (State == EState::Locked) { G.Lock(At, 30.f, InkDim); }
			if (Id == Selected && Flash > 0.f) { G.Arc(At, Size + 6.f + 26.f * (1.f - Flash), 0.f, 360.f, WithAlpha(Amber, Flash), 5.f); }

			const float X = At.X + Size + 16.f;
			const FLinearColor Tone = State == EState::Locked ? InkDim : bLit || State == EState::Full ? Amber : Ink;
			G.Fit(FSlateRect(X, At.Y - 34.f, Row.Right - 10.f, At.Y + 2.f), Node.Name.ToString(), 21.f, Tone, EGloamAlign::Left, EGloamFace::Bold);
			const FString Count = State == EState::Locked ? FString(TEXT("Locked")) : Node.Keystone != EGloamKeystone::None ? FString(Rank > 0 ? TEXT("Yours") : TEXT("Keystone"))
				: Node.MaxRank > 0 ? FString::Printf(TEXT("%d of %d"), Rank, Node.MaxRank) : FString::Printf(TEXT("Rank %d, no end"), Rank);
			G.Fit(FSlateRect(X, At.Y + 2.f, Row.Right - 10.f, At.Y + 32.f), Count, 18.f, bReady ? Amber : InkDim);
			if (bLit) { G.FocusFrame(Row, 16.f); }
		}

		void DrawDetail(FGloamGui& G, const UGloamHero& Who, const FGloamMasteryNode* Node)
		{
			const FSlateRect Side(1284.f, 110.f, 1872.f, 992.f);
			G.Plate(Side, GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
			const float X = Side.Left + 30.f;
			const float Room = Side.Right - Side.Left - 60.f;
			const int32 Points = Who.MasteryPoints();
			if (!Node)
			{
				G.Para(X, 140.f, Room, TEXT("There are no masteries to show for this hero."), 20.f, InkDim);
				return;
			}
			const EState State = StateOf(Who, *Node);
			const int32 Rank = Who.MasteryRank(Node->Id);
			const bool bKey = Node->Keystone != EGloamKeystone::None;
			G.Picture(IconOf(*Node), FString(), Box(X, 136.f, 120.f, 120.f), Brass, State == EState::Locked ? 0.5f : 1.f);
			const float NameHigh = G.Para(X + 142.f, 136.f, Room - 142.f, Node->Name.ToString(), 28.f, Amber, 2, EGloamFace::Bold);
			const FString Kind = GloamRules::BranchName(Node->HeroClass, Node->Branch).ToString() + (bKey ? FString(TEXT(", keystone"))
				: Node->MaxRank > 0 ? FString::Printf(TEXT(", rank %d of %d"), Rank, Node->MaxRank) : FString::Printf(TEXT(", rank %d"), Rank));
			G.Fit(FSlateRect(X + 142.f, 140.f + NameHigh, X + Room, 172.f + NameHigh), Kind, 20.f, Ink);

			float Y = 280.f;
			G.Rule(X + 5.f, Y, Room);
			Y += 20.f;
			if (bKey)
			{
				Y += G.Para(X, Y, Room, GloamRules::KeystoneBlurb(Node->Keystone).ToString(), 21.f, Ink) + 16.f;
			}
			else
			{
				auto Effect = [&](const TCHAR* Head, int32 AtRank, const FLinearColor& Tone)
				{
					FGloamAffix Whole = Node->PerRank;
					Whole.Value *= static_cast<float>(AtRank);
					G.Fit(Box(X, Y, Room, 30.f), Head, 18.f, InkDim);
					G.Fit(Box(X, Y + 30.f, Room, 40.f), AtRank > 0 ? G.StatWords(Whole) : FString(TEXT("Nothing yet")), 24.f, Tone, EGloamAlign::Left, EGloamFace::Bold);
					Y += 84.f;
				};
				Effect(Rank > 0 ? *FString::Printf(TEXT("Now, at rank %d"), Rank) : TEXT("Now"), Rank, Rank > 0 ? Ink : InkDim);
				if (State != EState::Full) { Effect(*FString::Printf(TEXT("At rank %d"), Rank + 1), Rank + 1, Teal); }
				Y += G.Para(X, Y, Room, Node->Blurb.ToString(), 20.f, Ink) + 16.f;
			}
			if (State == EState::Locked)
			{
				if (const FGloamMasteryNode* Above = Find(Who, Node->Branch, Node->Tier - 1))
				{
					G.Rule(X + 5.f, Y, Room);
					Y += 22.f;
					G.Lock(FVector2f(X + 16.f, Y + 16.f), 30.f, Coral);
					const int32 Need = NeedAbove(Node->Tier);
					G.Para(X + 46.f, Y, Room - 46.f, Above->Keystone != EGloamKeystone::None ? FString::Printf(TEXT("Opens once you hold %s."), *Above->Name.ToString())
						: FString::Printf(TEXT("Opens at %d points in %s. It has %d."), Need, *Above->Name.ToString(), Who.MasteryRank(Above->Id)), 20.f, Ink);
				}
			}
			G.Para(X, 800.f, Room, TEXT("Points can be taken back for filings, on the Attributes page."), 18.f, InkDim, 2);
			G.Button(SpendId, Box(X, 878.f, Room, 88.f), State == EState::Full ? TEXT("Full") : State == EState::Locked ? TEXT("Locked") : bKey ? TEXT("Take the keystone") : TEXT("Spend a point"),
				State == EState::Open && Points > 0, GloamClassText::Points(Points, TEXT("mastery")) + TEXT(" left"));
		}

		// ---- Crossroads: a small disc in the gap to the right of a branch. The last one leads round to the first branch, as the stick does.
		// Its left half fills with the points of the branch to its left, the right half with the other one's.
		static FVector2f CrossSeat(int32 Index) { return FVector2f(48.f + (Index + 1) * ColumnStep - 8.f, 500.f); }
		static int32 RightOf(int32 Index) { return (Index + 1) % GloamConst::MasteryBranches; }

		// The two rows that a crossroad lies between lead to it; the others step from branch to branch as before.
		static int32 CrossBeside(int32 Id, EGloamKey Direction)
		{
			const int32 Branch = (Id - NodeBase) / Tiers;
			const int32 Tier = (Id - NodeBase) % Tiers;
			if (Tier != 2 && Tier != 3) { return -1; }
			return Direction == EGloamKey::Right ? Branch : Direction == EGloamKey::Left ? (Branch + GloamConst::MasteryBranches - 1) % GloamConst::MasteryBranches : -1;
		}

		bool SteerCross(int32 Index, EGloamKey Direction)
		{
			const int32 Tier = LastTier == 3 ? 3 : 2;
			switch (Direction)
			{
			case EGloamKey::Left:  SetFocus(NodeBase + Index * Tiers + Tier); return true;
			case EGloamKey::Right: SetFocus(NodeBase + RightOf(Index) * Tiers + Tier); return true;
			case EGloamKey::Up:    SetFocus(NodeBase + Index * Tiers + 2); return true;
			case EGloamKey::Down:  SetFocus(NodeBase + Index * Tiers + 3); return true;
			default: return false;
			}
		}

		void LightCross(UGloamHero& Who, int32 Index)
		{
			using GloamCrossroads::EWhy;
			const EWhy Why = GloamCrossroads::WhyNot(Who.Data(), Index);
			if (Why == EWhy::Open && Who.Change([Index](FGloamHeroSave& Data) { return GloamCrossroads::Light(Data, Index); }))
			{
				Flash = 1.f;
				Cue(EGloamCue::MasteryGained);
				Say(GloamCrossroads::Row(Who.HeroClass(), Index)->Name.ToString() + TEXT(" is lit"), Amber);
				return;
			}
			Deny(Why == EWhy::Lit ? FString(TEXT("That one is lit.")) : Why == EWhy::Waits ? FString(TEXT("This one is not open yet."))
				: Why == EWhy::Points ? FString::Printf(TEXT("A crossroad costs %d mastery points."), GloamCrossroads::Cost)
				: FString::Printf(TEXT("Both branches need %d points first."), GloamCrossroads::Needs));
		}

		void DrawCross(FGloamGui& G, const UGloamHero& Who, int32 Index)
		{
			using GloamCrossroads::EWhy;
			if (!GloamCrossroads::Row(Who.HeroClass(), Index)) { return; }
			const int32 Id = CrossBase + Index;
			const FVector2f At = CrossSeat(Index);
			const FSlateRect Spot(At.X - 24.f, At.Y - 24.f, At.X + 24.f, At.Y + 24.f);
			const EWhy Why = GloamCrossroads::WhyNot(Who.Data(), Index);
			G.Hot(Id, Spot);
			if (Why == EWhy::Open) { G.Disc(At, 27.f, WithAlpha(Amber, 0.25f * G.Pulse())); }
			G.Disc(At, 20.f, Why == EWhy::Lit ? Amber : Night);
			G.Arc(At, 20.f, 0.f, 360.f, BrassDim, 3.f);
			if (Why != EWhy::Lit)
			{
				const float LeftShare = FMath::Min(static_cast<float>(SpentIn(Who, Index)) / GloamCrossroads::Needs, 1.f);
				const float RightShare = FMath::Min(static_cast<float>(SpentIn(Who, RightOf(Index))) / GloamCrossroads::Needs, 1.f);
				if (LeftShare > 0.f) { G.Band(At, 16.f, 22.f, 180.f, 180.f + 180.f * LeftShare, LeftShare >= 1.f ? Amber : Brass); }
				if (RightShare > 0.f) { G.Band(At, 16.f, 22.f, 180.f - 180.f * RightShare, 180.f, RightShare >= 1.f ? Amber : Brass); }
			}
			const FLinearColor Mark = Why == EWhy::Lit ? Night : Why == EWhy::Open ? Amber : BrassDim;     // two ways that meet
			G.Line(At - FVector2f(8.f, 8.f), At + FVector2f(8.f, 8.f), Mark, 3.f);
			G.Line(At - FVector2f(8.f, -8.f), At + FVector2f(8.f, -8.f), Mark, 3.f);
			if (Id == Selected && Flash > 0.f) { G.Arc(At, 24.f + 26.f * (1.f - Flash), 0.f, 360.f, WithAlpha(Amber, Flash), 5.f); }
			if (G.Is(Id)) { G.FocusFrame(Spot, 8.f); }
		}

		void DrawCrossDetail(FGloamGui& G, const UGloamHero& Who, int32 Index)
		{
			using GloamCrossroads::EWhy;
			const GloamCrossroads::FRow* One = GloamCrossroads::Row(Who.HeroClass(), Index);
			if (!One) { return; }
			const EWhy Why = GloamCrossroads::WhyNot(Who.Data(), Index);
			const FSlateRect Side(1296.f, 110.f, 1872.f, 992.f);           // a little narrower: the last crossroad stands at its edge
			G.Plate(Side, GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
			const float X = Side.Left + 30.f;
			const float Room = Side.Right - Side.Left - 60.f;
			float Y = 136.f;
			Y += G.Para(X, Y, Room, One->Name.ToString(), 28.f, Amber, 2, EGloamFace::Bold) + 4.f;
			G.Fit(Box(X, Y, Room, 32.f), TEXT("Crossroad"), 20.f, Ink);
			Y += 48.f;
			G.Rule(X + 5.f, Y, Room);
			Y += 20.f;
			Y += G.Para(X, Y, Room, One->Text.ToString(), 21.f, Ink) + 24.f;
			if (Why == EWhy::Waits) { Y += G.Para(X, Y, Room, One->Waits.ToString(), 20.f, Coral) + 24.f; }
			if (Why != EWhy::Lit)
			{
				G.Fit(Box(X, Y, Room, 30.f), TEXT("Needs"), 18.f, InkDim);
				Y += 34.f;
				for (const int32 Branch : { GloamCrossroads::FirstBranch(Index), GloamCrossroads::SecondBranch(Index) })
				{
					const int32 Have = SpentIn(Who, Branch);
					G.Fit(Box(X, Y, Room, 34.f), FString::Printf(TEXT("%d of %d points in %s"), FMath::Min(Have, GloamCrossroads::Needs), GloamCrossroads::Needs,
						*GloamRules::BranchName(Who.HeroClass(), Branch).ToString()), 21.f, Have >= GloamCrossroads::Needs ? Teal : Ink);
					Y += 38.f;
				}
			}
			const int32 Points = Who.MasteryPoints();
			G.Para(X, 800.f, Room, TEXT("Points can be taken back for filings, on the Attributes page."), 18.f, InkDim, 2);
			G.Button(SpendId, Box(X, 878.f, Room, 88.f), Why == EWhy::Lit ? FString(TEXT("Lit")) : Why == EWhy::Open || Why == EWhy::Points
				? FString::Printf(TEXT("Light it for %d points"), GloamCrossroads::Cost) : FString(TEXT("Locked")), Why == EWhy::Open, GloamClassText::Points(Points, TEXT("mastery")) + TEXT(" left"));
		}

		int32 LastTier = 2;                                                // the row the stick came from, so that it goes on there
		int32 Selected = NodeBase;
		float Flash = 0.f;
	};

	// ------------------------------------------------------------ The Trader

	// A made up stock for looking at the screen. Only a console command fills it, and nothing in it can be bought.
	TArray<FGloamTraderOffer>& ShownOffers()
	{
		static TArray<FGloamTraderOffer> Stock;
		return Stock;
	}

	class FTraderPage : public FGloamPage
	{
	public:
		virtual void Opened() override { Cue(EGloamCue::TraderBell); }
		virtual void Closing() override { ShownOffers().Reset(); }

		virtual int32 FirstFocus() const override
		{
			const TArray<FGloamTraderOffer>& Stock = Offers();
			for (int32 i = 0; i < Stock.Num(); ++i) { if (!Stock[i].bSold) { return OfferBase + i; } }
			return OfferBase;
		}

		virtual void Focused(int32 Id, bool bByPad) override { if (Id >= OfferBase && Id < OfferBase + Offers().Num()) { Selected = Id - OfferBase; } }

		virtual void Draw(FGloamGui& G) override
		{
			Dark(G);
			const UGloamHero* Who = Hero();
			const AGloamGameMode* Delve = Mode();
			const bool bAtHome = Delve && Delve->IsAtMooring();
			KeeperHeading(G, EGloamFolk::Marrow, TEXT("The Trader's Barge"), bAtHome);
			const TCHAR* const Leave = bAtHome ? TEXT("Back") : TEXT("Leave the barge");
			if (!Who) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			Purse(G, 1872.f, 62.f, Who->Data().Filings);

			const TArray<FGloamTraderOffer>& Stock = Offers();
			if (Stock.Num() == 0)
			{
				G.Para(48.f, 150.f, 800.f, bAtHome ? TEXT("The sacks are empty. There will be more after the next floor.") : TEXT("The hold is empty. There is nothing to buy here."), 22.f, Ink);
				TArray<FGloamPrompt> Few;
				if (const FString Lends = GloamLender::Prompt(Who->Data(), 0); !Lends.IsEmpty()) { Few.Add({ EGloamKey::Act, Lends }); }
				Few.Add({ EGloamKey::Back, Leave });
				G.Prompts(Few);
				return;
			}
			Selected = FMath::Clamp(Selected, 0, Stock.Num() - 1);
			const bool bMany = Stock.Num() > 8;                               // two more after an errand: the cards are lower then
			for (int32 i = 0; i < FMath::Min(Stock.Num(), MostOffers); ++i)          // six on a barge, eight at the Mooring
			{
				const FSlateRect Place = Box(48.f + (i % 2) * 424.f, 128.f + (i / 2) * (bMany ? 174.f : 218.f), 408.f, bMany ? 164.f : 206.f);
				DrawOffer(G, *Who, Stock[i], OfferBase + i, Place);
				if (bAtHome && !Stock[i].bSold && GloamRoads::IsKept(*Who, i)) { G.Fit(FSlateRect(Place.Left + 22.f, Place.Bottom - 48.f, Place.Left + 190.f, Place.Bottom - 10.f), TEXT("kept for you"), 18.f, Teal, EGloamAlign::Left, EGloamFace::Bold); }
			}

			const FGloamTraderOffer& Pick = Stock[Selected];
			FGloamItem Shown = Pick.Item;
			Shown.bSeen = true;
			const bool bWears = Who->CanWear(Shown);
			const EGloamSlot Versus = Shown.IsValid() && bWears ? GloamHeroScreens::SlotFor(*Who, Shown) : EGloamSlot::None;
			G.ItemCard(FSlateRect(912.f, 128.f, 1400.f, 992.f), Shown, Who, Versus);

			const float X = 1424.f;
			const float Room = 448.f;
			G.Plate(FSlateRect(X, 128.f, X + Room, 560.f), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
			G.Fit(Box(X + 26.f, 146.f, Room - 52.f, 32.f), TEXT("You wear"), 18.f, InkDim);
			if (Versus != EGloamSlot::None && Who->Worn(Versus).IsValid())
			{
				const FGloamItem& Old = Who->Worn(Versus);
				float Y = 184.f;
				Y += G.Para(X + 26.f, Y, Room - 52.f, NameOf(Old), 22.f, GloamRarityColour(Old.Rarity), 2, EGloamFace::Bold) + 6.f;
				TArray<FGloamAffix> Lines = GloamRules::BaseStats(Old);
				Lines.Append(GloamCraft::Lines(Old));
				for (const FGloamAffix& One : Lines)
				{
					if (Y + 30.f > 512.f) { break; }
					G.Fit(Box(X + 26.f, Y, Room - 52.f, 30.f), G.StatWords(One), 18.f, Ink);
					Y += 30.f;
				}
				if (Old.Power != EGloamPower::None) { G.Fit(Box(X + 26.f, Y, Room - 52.f, 32.f), GloamRules::PowerName(Old.Power).ToString(), 18.f, GloamRarityColour(EGloamRarity::Storied)); }
			}
			else { G.Para(X + 26.f, 184.f, Room - 52.f, bWears ? TEXT("Nothing in that place.") : TEXT("This one is made for other hands. It can still be salvaged."), 20.f, Ink); }

			const FSlateRect Counter(X, 584.f, X + Room, 992.f);
			G.Plate(Counter, GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
			const int32 Owned = Who->Data().Filings;
			auto Line = [&](float Y, const TCHAR* Name, const FString& Value, const FLinearColor& Tone)
			{
				G.Fit(FSlateRect(X + 26.f, Y, X + 230.f, Y + 38.f), Name, 20.f, Ink);
				G.Fit(FSlateRect(X + 230.f, Y, X + Room - 26.f, Y + 38.f), Value, 22.f, Tone, EGloamAlign::Right, EGloamFace::Bold);
			};
			const int32 Price = PriceOf(*Who, Pick);
			const bool bEnough = Owned >= Price;
			Line(606.f, TEXT("Price"), Pick.bSold ? FString(TEXT("Sold")) : Price <= 0 ? FString(TEXT("Free, this once")) : Short(Price), Pick.bSold ? InkDim : bEnough ? Amber : Coral);
			Line(650.f, TEXT("Your filings"), Short(Owned), Ink);
			Line(694.f, bEnough || Pick.bSold ? TEXT("Left after") : TEXT("Short by"), Pick.bSold ? FString(TEXT("-")) : Short(FMath::Abs(Owned - Price)), bEnough ? Ink : Coral);
			Line(738.f, TEXT("Free cells"), FString::FromInt(Who->FreeCells()), Who->FreeCells() > 0 ? Ink : Coral);
			G.Para(X + 26.f, 790.f, Room - 52.f, bAtHome ? TEXT("What you buy goes into the satchel. Nothing is taken back.") : TEXT("What you buy goes into the satchel. The barge is gone once you leave this floor."), 18.f, InkDim, 3);
			G.Button(BuyId, Box(X + 26.f, 886.f, Room - 52.f, 84.f), Pick.bSold ? TEXT("Sold") : TEXT("Hold to buy"), !Pick.bSold && bEnough && Who->FreeCells() > 0,
				Pick.bSold ? FString() : FString::Printf(TEXT("%s filings"), *Short(Price)), HoldSeconds);

			TArray<FGloamPrompt> List;
			if (!Pick.bSold) { List.Add({ EGloamKey::Accept, TEXT("Buy (hold)"), 0.f, false }); }
			// What waited at the end of the Trader's Road: Marrow puts offers aside.
			if (bAtHome && !Pick.bSold && GloamRoads::IsKept(*Who, Selected)) { List.Add({ EGloamKey::Mark, TEXT("Do not keep it") }); }
			else if (bAtHome && !Pick.bSold && GloamRoads::MayKeep(*Who, Selected)) { List.Add({ EGloamKey::Mark, TEXT("Have Marrow keep it") }); }
			if (const FString Lends = GloamLender::Prompt(Who->Data(), Pick.bSold ? 0 : Price); !Lends.IsEmpty()) { List.Add({ EGloamKey::Act, Lends }); }
			List.Add({ EGloamKey::Back, Leave });
			G.Prompts(List);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (Id >= OfferBase && Id < OfferBase + Offers().Num()) { Selected = Id - OfferBase; Buy(); }
			else if (Id == BuyId) { Buy(); }
		}

		// Marrow keeps an offer until the next boss, or lets it go again.
		virtual void Press(EGloamKey Key) override
		{
			UGloamHero* Who = Hero();
			const AGloamGameMode* Delve = Mode();
			if (Key == EGloamKey::Act && Who && Delve && ShownOffers().Num() == 0)
			{
				const TArray<FGloamTraderOffer>& Stock = Offers();
				const bool bThing = Stock.IsValidIndex(Selected) && !Stock[Selected].bSold;
				if (!GloamLender::Open(Delve, bThing ? Selected : INDEX_NONE, bThing ? PriceOf(*Who, Stock[Selected]) : 0)) { Deny(); }
				return;
			}
			if (Key != EGloamKey::Mark || !Who || !Delve || !Delve->IsAtMooring() || ShownOffers().Num() > 0 || !Offers().IsValidIndex(Selected) || Offers()[Selected].bSold) { return; }
			const bool bWas = GloamRoads::IsKept(*Who, Selected);
			if (!bWas && !GloamRoads::MayKeep(*Who, Selected)) { return; }
			if (!GloamRoads::KeepOffer(*Who, Selected)) { Deny(); return; }
			Cue(bWas ? EGloamCue::UiBack : EGloamCue::UiEquip);
			Say(bWas ? TEXT("Marrow puts it back with the others") : TEXT("Marrow keeps it for you until the next boss"), Amber);
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			if (Id == BuyId)
			{
				if (Direction == EGloamKey::Left) { SetFocus(OfferBase + Selected); }
				return true;
			}
			const int32 Index = Id - OfferBase;
			const bool bLastColumn = Index % 2 == 1 || Index == Offers().Num() - 1;
			if (Index >= 0 && Direction == EGloamKey::Right && bLastColumn) { SetFocus(BuyId); return true; }
			return Index >= 0 && Direction == EGloamKey::Left && Index % 2 == 0;
		}

	private:
		static constexpr int32 BuyId = 10;
		static constexpr int32 OfferBase = 100;
		static constexpr float HoldSeconds = 0.35f;
		static constexpr int32 MostOffers = 10;

		const TArray<FGloamTraderOffer>& Offers() const
		{
			const AGloamGameMode* Delve = Mode();
			return Delve && ShownOffers().Num() == 0 ? Delve->GetOffers() : ShownOffers();
		}

		// What the errands take off at the Mooring. The barge knows nothing of them.
		int32 PriceOf(const UGloamHero& Who, const FGloamTraderOffer& Offer) const
		{
			const AGloamGameMode* Delve = Mode();
			return GloamErrands::OfferPrice(Who.Data(), Offer.Price, Delve && Delve->IsAtMooring());
		}

		void Buy()
		{
			const UGloamHero* Who = Hero();
			AGloamGameMode* Delve = Mode();
			const TArray<FGloamTraderOffer>& Stock = Offers();
			if (!Who || !Delve || !Stock.IsValidIndex(Selected)) { Deny(); return; }
			if (ShownOffers().Num() > 0) { Deny(TEXT("This stock is only for show.")); return; }
			const FGloamTraderOffer Pick = Stock[Selected];          // copied: buying changes the list
			if (Pick.bSold) { Deny(TEXT("That one is sold.")); return; }
			if (const int32 Price = PriceOf(*Who, Pick); Who->Data().Filings < Price) { Deny(FString::Printf(TEXT("It costs %s."), *GloamWords::Filings(Price))); return; }
			if (Who->FreeCells() <= 0) { Deny(TEXT("The satchel is full.")); return; }
			if (!Delve->BuyOffer(Selected)) { Deny(TEXT("The trader shakes their head.")); return; }
			Cue(EGloamCue::Filings);
			const FGloamItem Got = Offers().IsValidIndex(Selected) ? Offers()[Selected].Item : Pick.Item;       // Marrow may have given a better one
			Say(NameOf(Got) + TEXT(" is in your satchel"), GloamRarityColour(Got.Rarity));
		}

		void DrawOffer(FGloamGui& G, const UGloamHero& Who, const FGloamTraderOffer& Offer, int32 Id, const FSlateRect& R)
		{
			const FLinearColor Tone = GloamRarityColour(Offer.Item.Rarity);
			const bool bLow = R.Bottom - R.Top < 190.f;
			const float Wide = bLow ? 76.f : 96.f;
			const FSlateRect Seat = Box(R.Left + 16.f, R.Top + (bLow ? 10.f : 16.f), Wide, Wide);
			const bool bLit = G.Is(Id);
			G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 16.f, CutTL | CutBR);
			FGloamItem Shown = Offer.Item;
			Shown.bSeen = true;
			G.ItemCell(0, Seat, Shown, FString());
			G.Hot(Id, R, Offer.bSold ? 0.f : HoldSeconds);              // after the cell, so the mouse finds the whole card
			const float X = R.Left + 30.f + Wide;
			const float High = G.Para(X, R.Top + (bLow ? 6.f : 14.f), R.Right - X - 14.f, NameOf(Shown), bLow ? 18.f : 20.f, Offer.bSold ? InkDim : Tone, 2, EGloamFace::Bold);
			const FGloamItemBase* Row = GloamRules::FindBase(Shown.Base);
			G.Fit(FSlateRect(X, R.Top + (bLow ? 4.f : 16.f) + High, R.Right - 14.f, R.Top + (bLow ? 32.f : 44.f) + High), FString::Printf(TEXT("%s, level %d"), Row ? *Row->Name.ToString() : TEXT("Item"), Shown.ItemLevel), 18.f, InkDim);

			// Two arrows say whether it is worth a closer look.
			const float Y = R.Top + (bLow ? 92.f : 128.f);
			if (!Who.CanWear(Shown))
			{
				// The full list belongs to the item panel. A multi-class item may fit half the roster.
				FString Reason = Row ? GloamClassText::OnlyFor(Row->ClassMask) : FString();
				if (Reason.IsEmpty() || Reason.Len() > 34) { Reason = TEXT("Cannot equip as ") + GloamClassText::Word(Who.HeroClass()); }
				G.Fit(FSlateRect(R.Left + 20.f, Y, R.Right - 16.f, Y + 28.f), Reason, 18.f, Offer.bSold ? InkDim : Worse);
			}
			else
			{
				const FGloamSheet Then = Who.Preview(Shown, GloamHeroScreens::SlotFor(Who, Shown));
				auto Verdict = [&](float At, const TCHAR* Name, float Change)
				{
					ChangeArrow(G, FVector2f(At + 9.f, Y + 14.f), 8.f, Change);
					const FString Words = FMath::Abs(Change) < 0.0005f ? FString(Name) : FString(Name) + TEXT(" ") + GloamStyle::SignedPercent(Change, 0);
					G.Fit(FSlateRect(At + 24.f, Y, FMath::Min(At + 200.f, R.Right - 8.f), Y + 28.f), Words, 17.f, Offer.bSold || FMath::Abs(Change) < 0.0005f ? InkDim : Change > 0.f ? Teal : Worse);
				};
				Verdict(R.Left + 20.f, TEXT("Damage"), ShareOf(Who.Sheet().DamagePerSecond, Then.DamagePerSecond));
				Verdict(R.Left + 208.f, TEXT("Toughness"), ShareOf(Who.Sheet().Toughness, Then.Toughness));
			}
			const int32 Price = PriceOf(Who, Offer);
			const bool bEnough = Who.Data().Filings >= Price;
			G.Fit(FSlateRect(R.Left + 22.f, R.Bottom - (bLow ? 42.f : 48.f), R.Right - 22.f, R.Bottom - (bLow ? 6.f : 10.f)), Price <= 0 ? FString(TEXT("Free")) : FString::Printf(TEXT("%s filings"), *Short(Price)), bLow ? 21.f : 23.f,
				Offer.bSold ? InkDim : bEnough ? Amber : Coral, EGloamAlign::Right, EGloamFace::Bold);
			if (Offer.bSold)
			{
				G.Rect(Grow(R, -3.f), FLinearColor(0.004f, 0.005f, 0.007f, 0.62f));
				const FVector2f Mid = MidOf(R);
				G.Plate(FSlateRect(Mid.X - 100.f, Mid.Y - 34.f, Mid.X + 100.f, Mid.Y + 34.f), Night, Coral, 12.f, CutAll, 3.f);
				G.Fit(FSlateRect(Mid.X - 92.f, Mid.Y - 32.f, Mid.X + 92.f, Mid.Y + 32.f), TEXT("SOLD"), 32.f, Coral, EGloamAlign::Centre, EGloamFace::Bold);
			}
			if (bLit)
			{
				if (G.HoldDone > 0.f) { G.Rect(FSlateRect(R.Left + 4.f, R.Bottom - 11.f, R.Left + 4.f + (R.Right - R.Left - 8.f) * G.HoldDone, R.Bottom - 4.f), Amber); }
				G.FocusFrame(R, 18.f);
			}
		}

		int32 Selected = 0;
	};

	// ------------------------------------------------------------ Tinker's Bench

	// Also Bram's bench at the Mooring. Three things can be done to an item, one below the other on the right.
	class FBenchPage : public FGloamPage
	{
	public:
		virtual void Opened() override
		{
			const UGloamHero* Who = Hero();
			for (int32 i = 0; Who && i < Who->Data().Pack.Num(); ++i)
			{
				if (PackItem(*Who, i).IsValid()) { Selected = i; break; }
			}
		}

		virtual int32 FirstFocus() const override { return PackBase + Selected; }
		virtual void Focused(int32 Id, bool bByPad) override { if (bByPad && IsPackId(Id)) { Selected = Id - PackBase; } }
		virtual float HoldFor(EGloamKey Key) const override { return Key == EGloamKey::Act ? 0.4f : 0.f; }
		virtual void Step(float DeltaTime) override { Fresh = FMath::Max(0.f, Fresh - DeltaTime); }

		virtual void Draw(FGloamGui& G) override
		{
			Dark(G);
			const UGloamHero* Who = Hero();
			const AGloamGameMode* Delve = Mode();
			KeeperHeading(G, EGloamFolk::Bram, TEXT("Tinker's Bench"), Delve && Delve->IsAtMooring());
			if (!Who) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			Purse(G, 1872.f, 62.f, Who->Data().Filings);

			for (int32 i = 0; i < Who->Data().Pack.Num(); ++i)
			{
				const FSlateRect R = PackCell(i, GridX, GridY);
				G.ItemCell(PackBase + i, R, PackItem(*Who, i), FString());
				if (i == Selected && !G.Is(PackBase + i)) { G.Rect(FSlateRect(R.Left + 8.f, R.Bottom + 2.f, R.Right - 8.f, R.Bottom + 6.f), Amber); }
			}
			GloamCraftPages::DrawTabs(G, GloamCraftPages::ETab::Bench, Delve && Delve->IsAtMooring(), GloamForge::OpenAt(Who->Data(), Delve && Delve->IsAtMooring()));
			const float Under = UnderPack(*Who, GridY);
			G.Button(ClearId, Box(GridX, Under, 360.f, 62.f), TEXT("Salvage all Plain"), true, FString(), 0.5f);
			G.Button(PathsId, Box(GridX + 384.f, Under, 372.f, 62.f), TEXT("Change skill paths"));
			G.Para(GridX, Under + 84.f, 760.f, TEXT("Only items in the satchel can be worked on here. Take off what you wear first. Locked items are never salvaged. Half of the parts in an improved item come back."), 18.f, InkDim);
			float LineAt = Under + 172.f;
			for (const FText& Line : GloamFinds::BenchLines(Who->Data().Owed, Who->Data().DeepestFloor))
			{
				G.Fit(Box(GridX, LineAt, 756.f, 28.f), Line.ToString(), 18.f, Amber);
				LineAt += 30.f;
			}

			const FGloamItem& Item = PackItem(*Who, Selected);
			G.ItemCard(FSlateRect(850.f, 128.f, 1330.f, 992.f), Item, Who, Item.IsValid() && Who->CanWear(Item) ? GloamHeroScreens::SlotFor(*Who, Item) : EGloamSlot::None);

			const int32 Owned = Who->Data().Filings;
			const FString Choose = TEXT("choose an item");
			auto Price = [](int32 Cost) { return FString::Printf(TEXT("%s filings"), *Short(Cost)); };

			// Everything new.
			const int32 ReforgePrice = GloamChart::Priced(Who->Data(), Item.IsValid() ? GloamRules::ReforgeCost(Item) : 0);
			G.Plate(Box(SideX, 128.f, SideWide, 236.f), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
			G.Fit(Box(SideX + 26.f, 138.f, SideWide - 52.f, 38.f), TEXT("Reforge"), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			if (FGloamAffix First; Item.IsValid() && GloamLife::ForgeTells(Who->Data(), Selected, First)) { G.Fit(Box(SideX + 156.f, 138.f, SideWide - 182.f, 38.f), TEXT("first: ") + G.StatWords(First), 18.f, Teal, EGloamAlign::Right); }
			G.Para(SideX + 26.f, 176.f, SideWide - 52.f, TEXT("Rolls every added line anew, at the same rarity. A special power stays. The old lines are gone."), 18.f, Ink, 3);
			G.Button(ReforgeId, Box(SideX + 26.f, 272.f, SideWide - 52.f, 78.f), TEXT("Hold to reforge"), ReforgePrice > 0 && Owned >= ReforgePrice,
				!Item.IsValid() ? Choose : ReforgePrice <= 0 ? FString(TEXT("a Plain item has no lines")) : Price(ReforgePrice), 0.4f);

			// One line new.
			const int32 RerollPrice = GloamChart::Priced(Who->Data(), Item.IsValid() && Item.Affixes.Num() > 0 ? GloamErrands::RerollCost(Who->Data(), Item) : 0);
			G.Plate(Box(SideX, 376.f, SideWide, 394.f), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
			G.Fit(Box(SideX + 26.f, 386.f, 200.f, 38.f), TEXT("Re-roll one"), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			if (RerollPrice > 0) { G.Fit(FSlateRect(SideX + 230.f, 386.f, SideX + SideWide - 26.f, 424.f), Price(RerollPrice), 20.f, Owned >= RerollPrice ? Amber : Coral, EGloamAlign::Right, EGloamFace::Bold); }
			G.Fit(Box(SideX + 26.f, 424.f, SideWide - 52.f, 30.f), TEXT("Hold on one to change only that."), 18.f, Ink);
			const int32 Lines = LinesOf(Item);
			for (int32 i = 0; i < Lines; ++i)
			{
				// An improved item can have a sixth line.
				const float Pitch = Lines > 5 ? 50.f : 60.f;
				const FSlateRect R = Box(SideX + 26.f, 462.f + i * Pitch, SideWide - 52.f, Pitch - 8.f);
				if (i == FreshLine && Fresh > 0.f) { G.Rect(Grow(R, 5.f), WithAlpha(Teal, 0.5f * Fresh)); }
				// Lighter letters than on other buttons: some lines are long, and a cut one says nothing.
				G.Button(LineBase + i, R, FString(), Owned >= RerollPrice, FString(), 0.4f, EGloamAlign::Left);
				G.Fit(FSlateRect(R.Left + 16.f, R.Top, R.Right - 14.f, R.Bottom), G.StatWords(GloamCraft::Shown(Item, Item.Affixes[i])), 20.f, Owned < RerollPrice ? InkDim : G.Is(LineBase + i) ? Amber : Ink);
			}
			if (Lines == 0) { G.Fit(Box(SideX + 26.f, 480.f, SideWide - 52.f, 34.f), Item.IsValid() ? TEXT("A Plain item has no lines.") : TEXT("Choose an item."), 18.f, InkDim); }

			// Deeper.
			const int32 Target = Who->Data().DeepestFloor;
			const int32 RaisePrice = GloamChart::Priced(Who->Data(), Item.IsValid() ? GloamErrands::RaiseCost(Who->Data(), Item, Target) : 0);
			G.Plate(Box(SideX, 782.f, SideWide, 210.f), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
			G.Fit(Box(SideX + 26.f, 792.f, 160.f, 38.f), TEXT("Raise"), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			if (RaisePrice > 0) { G.Fit(FSlateRect(SideX + 190.f, 792.f, SideX + SideWide - 26.f, 830.f), FString::Printf(TEXT("level %d becomes %d"), Item.ItemLevel, Target), 19.f, Teal, EGloamAlign::Right); }
			G.Para(SideX + 26.f, 830.f, SideWide - 52.f, TEXT("Up to your deepest floor. A good roll stays a good roll."), 18.f, Ink, 2);
			G.Button(RaiseId, Box(SideX + 26.f, 898.f, SideWide - 52.f, 78.f), TEXT("Raise it"), RaisePrice > 0 && Owned >= RaisePrice,
				!Item.IsValid() ? Choose : RaisePrice <= 0 ? FString(TEXT("it is as deep as you are")) : Price(RaisePrice));

			TArray<FGloamPrompt> List;
			if (IsPackId(G.Focus) && Item.IsValid()) { List.Add({ EGloamKey::Accept, TEXT("Work on it"), 0.f, false }); }
			else if (G.Focus >= LineBase && G.Focus < LineBase + MostLines) { List.Add({ EGloamKey::Accept, TEXT("Re-roll (hold)"), 0.f, false }); }
			if (Item.IsValid())
			{
				List.Add({ EGloamKey::Act, TEXT("Reforge (hold)"), 0.4f });
				List.Add({ EGloamKey::Mark, TEXT("Raise") });
			}
			List.Add({ EGloamKey::Back, TEXT("Leave the bench") });
			G.Prompts(List);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (IsPackId(Id))
			{
				Selected = Id - PackBase;
				Cue(EGloamCue::UiAccept);
				if (bByPad)
				{
					const UGloamHero* Who = Hero();
					SetFocus(Who && LinesOf(PackItem(*Who, Selected)) > 0 ? LineBase : RaiseId);
				}
			}
			else if (Id == ReforgeId) { Rework(); }
			else if (Id == RaiseId) { Lift(); }
			else if (Id == ClearId) { Clear(); }
			else if (Id == PathsId)
			{
				Cue(EGloamCue::UiAccept);
				if (UGloamUi* Screens = Ui()) { Screens->OpenScreen(EGloamScreen::Spells); }      // B there leads back here
			}
			else if (Id >= LineBase && Id < LineBase + MostLines) { RollLine(Id - LineBase); }
			else if (GloamCraftPages::TabAt(Id) != GloamCraftPages::ETab::Count) { GloamCraftPages::Open(Ui(), GloamCraftPages::TabAt(Id)); }
		}

		virtual void Press(EGloamKey Key) override
		{
			if (Key == EGloamKey::Act) { Rework(); }
			else if (Key == EGloamKey::Mark) { Lift(); }
			else if (Key == EGloamKey::Prev || Key == EGloamKey::Next) { Turn(Key == EGloamKey::Next ? 1 : -1); }
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			const UGloamHero* Who = Hero();
			const int32 Lines = Who ? LinesOf(PackItem(*Who, Selected)) : 0;
			const int32 Seat = Id == ReforgeId ? 0 : Id == RaiseId ? Lines + 1 : Id >= LineBase && Id < LineBase + MostLines ? 1 + Id - LineBase : INDEX_NONE;
			if (Seat == INDEX_NONE)
			{
				// Out of the grid to the right, the lines come first: they are what one comes here for.
				if (IsPackId(Id) && Direction == EGloamKey::Right && (Id - PackBase) % GloamConst::PackColumns == GloamConst::PackColumns - 1)
				{
					SetFocus(Lines > 0 ? static_cast<int32>(LineBase) : static_cast<int32>(RaiseId));
					return true;
				}
				return false;
			}
			if (Direction == EGloamKey::Left) { SetFocus(PackBase + Selected); }              // back to the item that is shown
			else if (Direction == EGloamKey::Up || Direction == EGloamKey::Down)
			{
				const int32 Next = (Seat + (Direction == EGloamKey::Down ? 1 : Lines + 1)) % (Lines + 2);
				SetFocus(Next == 0 ? static_cast<int32>(ReforgeId) : Next == Lines + 1 ? static_cast<int32>(RaiseId) : LineBase + Next - 1);
			}
			return true;
		}

	private:
		enum : int32 { ReforgeId = 10, RaiseId = 11, ClearId = 12, PathsId = 13, LineBase = 20 };
		static constexpr int32 MostLines = GloamCraft::MostLines;
		static constexpr float GridX = 48.f;
		static constexpr float GridY = 136.f;
		static constexpr float SideX = 1376.f;
		static constexpr float SideWide = 496.f;

		static int32 LinesOf(const FGloamItem& Item) { return Item.IsValid() ? FMath::Min(static_cast<int32>(MostLines), Item.Affixes.Num()) : 0; }

		void Turn(int32 By)
		{
			const AGloamGameMode* Delve = Mode();
			Cue(EGloamCue::UiMove);
			GloamCraftPages::Open(Ui(), GloamCraftPages::Beside(GloamCraftPages::ETab::Bench, By, Delve && Delve->IsAtMooring(), Hero() && GloamForge::OpenAt(Hero()->Data(), Delve && Delve->IsAtMooring())));
		}

		void Rework()
		{
			UGloamHero* Who = Hero();
			if (!Who || !PackItem(*Who, Selected).IsValid()) { Deny(TEXT("Choose an item first.")); return; }
			const int32 Cost = GloamChart::Priced(Who->Data(), GloamRules::ReforgeCost(PackItem(*Who, Selected)));
			if (Cost <= 0) { Deny(TEXT("A Plain item has nothing to reforge.")); return; }
			if (Who->Data().Filings < Cost) { Deny(FString::Printf(TEXT("It costs %s."), *GloamWords::Filings(Cost))); return; }
			if (Who->Reforge(Selected)) { Cue(EGloamCue::PickupStoried); }
			else { Deny(); }
		}

		void RollLine(int32 Index)
		{
			UGloamHero* Who = Hero();
			if (!Who || Index >= LinesOf(PackItem(*Who, Selected))) { Deny(TEXT("Choose an item first.")); return; }
			const int32 Cost = GloamChart::Priced(Who->Data(), GloamErrands::RerollCost(Who->Data(), PackItem(*Who, Selected)));
			if (Who->Data().Filings < Cost) { Deny(FString::Printf(TEXT("It costs %s."), *GloamWords::Filings(Cost))); return; }
			if (!Who->RerollLine(Selected, Index)) { Deny(); return; }
			Cue(EGloamCue::UiEquip);
			Fresh = 1.f;
			FreshLine = Index;
		}

		void Lift()
		{
			UGloamHero* Who = Hero();
			if (!Who || !PackItem(*Who, Selected).IsValid()) { Deny(TEXT("Choose an item first.")); return; }
			const int32 Cost = GloamChart::Priced(Who->Data(), GloamErrands::RaiseCost(Who->Data(), PackItem(*Who, Selected), Who->Data().DeepestFloor));
			if (Cost <= 0) { Deny(TEXT("It is already as deep as you have been.")); return; }
			if (Who->Data().Filings < Cost) { Deny(FString::Printf(TEXT("It costs %s."), *GloamWords::Filings(Cost))); return; }
			if (Who->Raise(Selected)) { Cue(EGloamCue::UiEquip); }
			else { Deny(); }
		}

		void Clear()
		{
			UGloamHero* Who = Hero();
			if (!Who) { return; }
			const int32 Before = Who->Data().Filings;
			const int32 Count = Who->SalvageBelow(EGloamRarity::Etched);
			if (Count <= 0) { Deny(TEXT("There is nothing Plain to salvage.")); return; }
			Cue(EGloamCue::Filings);
			Say(FString::Printf(TEXT("%d salvaged for %s"), Count, *GloamWords::Filings(Who->Data().Filings - Before)), Amber);
		}

		int32 Selected = 0;
		int32 FreshLine = 0;
		float Fresh = 0.f;                        // fades after a line was rolled, so the eye finds it
	};
}

TSharedPtr<FGloamPage> MakeGloamHeroPage(EGloamScreen Screen)
{
	switch (Screen)
	{
	case EGloamScreen::Satchel:    return MakeShared<GloamHeroScreensLocal::FSatchelPage>();
	case EGloamScreen::Spells:     return MakeShared<GloamHeroScreensLocal::FSpellsPage>();
	case EGloamScreen::Attributes: return MakeShared<GloamHeroScreensLocal::FAttributesPage>();
	case EGloamScreen::Masteries:  return MakeShared<GloamHeroScreensLocal::FMasteriesPage>();
	case EGloamScreen::Trader:     return MakeShared<GloamHeroScreensLocal::FTraderPage>();
	case EGloamScreen::Bench:      return MakeShared<GloamHeroScreensLocal::FBenchPage>();
	default:                       return nullptr;
	}
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
void GloamWordsCheck::ShowStock(const UGloamHero& Who, int32 Seed)
{
	// Made up on the spot, so the screen can be looked at without finding a barge.
	FRandomStream Rng(Seed);
	TArray<FGloamTraderOffer>& Show = GloamHeroScreensLocal::ShownOffers();
	Show.Reset();
	constexpr int32 Count = 8;                             // as many as Marrow has
	for (int32 i = 0; i < Count; ++i)
	{
		FGloamTraderOffer One;
		const EGloamRarity Rarity = static_cast<EGloamRarity>(FMath::Min(i / 2 + 1, GloamIndex(EGloamRarity::Storied)));
		// The last one is for anybody, so gear of another class turns up too.
		One.Item = GloamRules::RollItem(Rng, FMath::Max(1, Who.Data().DeepestFloor), Rarity, EGloamSlot::None,
			i == Count - 1 ? EGloamHeroClass::Count : Who.HeroClass());
		One.Price = GloamRules::BuyPrice(One.Item);
		One.bSold = i == 1;
		Show.Add(MoveTemp(One));
	}
}

void GloamWordsCheck::HideStock() { GloamHeroScreensLocal::ShownOffers().Reset(); }

namespace GloamHeroScreensLocal
{
	void TraderCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamUi* Screens = UGloamUi::Get(World);
		const UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		if (!Screens || !Who) { UE_LOG(LogGloam, Warning, TEXT("Gloam.UiTrader: start a delve first")); return; }
		GloamWordsCheck::ShowStock(*Who, Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 7);
		Screens->OpenScreen(EGloamScreen::Trader);
	}

	FAutoConsoleCommandWithWorldAndArgs TraderCommandEntry(TEXT("Gloam.UiTrader"), TEXT("Opens the Trader with a made up stock that cannot be bought. Gloam.UiTrader <seed>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TraderCommand));
}
#endif
