#include "Ui/GloamHeroScreens.h"

#include "GloamController.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamCrossroads.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Gloamdelve.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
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

		virtual void Focused(int32 Id, bool bByPad) override
		{
			if (UGloamHero* Who = Hero(); Who && IsPackId(Id)) { Who->MarkSeen(Id - PackBase); }
		}

		virtual void Draw(FGloamGui& G) override
		{
			const UGloamHero* Who = Hero();
			if (!Who) { Dark(G); G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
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
				const EGloamSlot Versus = Item.IsValid() && Who->CanWear(Item) ? GloamHeroScreens::SlotFor(*Who, Item) : EGloamSlot::None;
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
		}

		virtual float HoldFor(EGloamKey Key) const override { return Key == EGloamKey::Act ? 0.4f : 0.f; }

		virtual void Accept(int32 Id, bool bByPad) override
		{
			UGloamHero* Who = Hero();
			if (!Who) { return; }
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
			const int32 Index = Id - PackBase;
			switch (Key)
			{
			case EGloamKey::Act:     if (IsPackId(Id)) { Salvage(Index); } break;
			case EGloamKey::Mark:    if (IsPackId(Id)) { Lock(Index); } break;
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
			}

			const FGloamSheet& Sheet = Who.Sheet();
			const FString Lines[][2] = {
				{ TEXT("Damage per second"), Short(Sheet.DamagePerSecond) }, { TEXT("Toughness"), Short(Sheet.Toughness) },
				{ TEXT("Health"), Short(Sheet.MaxHealth) }, { GloamClassText::Gauge(Who.HeroClass()), Short(Sheet.MaxMana) } };
			for (int32 i = 0; i < UE_ARRAY_COUNT(Lines); ++i)
			{
				const float Y = 846.f + i * 34.f;
				G.Fit(FSlateRect(72.f, Y, 330.f, Y + 32.f), Lines[i][0], 19.f, InkDim);
				G.Fit(FSlateRect(340.f, Y, 540.f, Y + 32.f), Lines[i][1], 19.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
			}
		}

		// The hero's own body, 300 x 470: as much as the ring leaves free. The lamp is in the picture, at the belt or on the staff.
		void DrawFigure(FGloamGui& G, const FVector2f& Hub, EGloamHeroClass Class)
		{
			G.Picture(GloamHeroParts::EnumIcon(TEXT("T_Figure_"), Class), GloamClassText::Word(Class), Box(Hub.X - 150.f, Hub.Y - 235.f, 300.f, 470.f), BrassDim);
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
			else if (IsWornId(Id) && Who.Worn(static_cast<EGloamSlot>(Id - WornBase)).IsValid()) { List.Add({ EGloamKey::Accept, TEXT("Take off"), 0.f, false }); }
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
				Ask(TEXT("Which ring comes off?"), FString(), {
					{ TEXT("Left: ") + NameOf(Left), [this, Index]() { PutOn(Index, EGloamSlot::RingLeft); } },
					{ TEXT("Right: ") + NameOf(Right), [this, Index]() { PutOn(Index, EGloamSlot::RingRight); } },
					{ TEXT("Neither"), nullptr } });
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
			if (IsWornId(Id)) { TakeOff(static_cast<EGloamSlot>(Id - WornBase)); return; }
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
			List.Add({ EGloamKey::Act, Who->RankOf(Now()) > 0 ? TEXT("Raise its rank") : TEXT("Learn") });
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
			if (GloamPaths::IsWaiting(Who.Data(), Spell)) { GloamPathCards::Fork(G, FVector2f(R.Left + 8.f + Tall, R.Bottom - 20.f), 10.f, WithAlpha(Amber, G.Pulse())); }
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
				const bool bCan = Points > 0 && bMore && Who.Data().Level >= Row.UnlockLevel;
				G.Button(RaiseId, Box(X, 872.f, 440.f, 88.f), Rank > 0 ? TEXT("Raise the rank") : TEXT("Learn"), bCan,
					GloamClassText::Points(Points, GloamClassText::Skill(Who.HeroClass())) + TEXT(" left"));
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
		virtual int32 FirstFocus() const override { return 1; }

		virtual void Draw(FGloamGui& G) override
		{
			const UGloamHero* Who = Hero();
			if (!Who) { Dark(G); G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			DrawFrame(G, *Who);
			const int32 Points = Who->Data().AttributePoints;
			G.Fit(Box(48.f, 122.f, 820.f, 44.f), Points == 1 ? FString(TEXT("1 point to spend")) : FString::Printf(TEXT("%d points to spend"), Points), 26.f,
				Points > 0 ? Amber : InkDim, EGloamAlign::Left, EGloamFace::Bold);
			for (int32 i = 0; i < GloamCount<EGloamAttribute>(); ++i) { DrawRow(G, *Who, i, Box(48.f, 184.f + i * 146.f, 820.f, 130.f)); }
			const int32 Cost = RefundCost(*Who);
			G.Button(RefundId, Box(48.f, 776.f, 820.f, 92.f), TEXT("Take back every point"), Who->Data().Filings >= Cost,
				FString::Printf(TEXT("attributes, skills and masteries, for %s filings"), *Short(Cost)));
			DrawRecord(G, *Who, FSlateRect(48.f, 892.f, 868.f, 990.f));
			DrawSheet(G, *Who);
			TArray<FGloamPrompt> List;
			if (G.Focus == RefundId) { List.Add({ EGloamKey::Accept, TEXT("Choose"), 0.f, false }); }
			else
			{
				List.Add({ EGloamKey::Accept, TEXT("Spend 1"), 0.f, false });
				List.Add({ EGloamKey::Act, TEXT("Spend 10"), 0.f, false });
			}
			List.Add({ EGloamKey::Mark, TEXT("Your life") });
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (Id >= 1 && Id <= GloamCount<EGloamAttribute>()) { Spend(Id, 1); return; }
			if (Id != RefundId) { FTabPage::Accept(Id, bByPad); return; }
			const UGloamHero* Who = Hero();
			if (!Who) { return; }
			const int32 Cost = RefundCost(*Who);
			if (Who->Data().Filings < Cost) { Deny(FString::Printf(TEXT("It costs %s."), *GloamWords::Filings(Cost))); return; }
			Ask(TEXT("Take back every point?"), FString::Printf(TEXT("All attribute, skill and mastery points come back to you, and %s are spent. Skills you no longer know leave their buttons."), *GloamWords::Filings(Cost)),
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
			if (Key == EGloamKey::Act) { if (Id >= 1 && Id <= GloamCount<EGloamAttribute>()) { Spend(Id, 10); } }
			else if (Key == EGloamKey::Mark) { if (UGloamUi* Screens = Ui()) { Cue(EGloamCue::UiAccept); Screens->OpenScreen(EGloamScreen::Life); } }
			else { FTabPage::Press(Key); }
		}

		virtual void Scroll(float Amount) override { SheetScroll.By(Amount); }

	private:
		static constexpr int32 RefundId = 10;

		static int32 RefundCost(const UGloamHero& Who) { return 20 * Who.Data().Level; }

		void Spend(int32 Id, int32 Count)
		{
			UGloamHero* Who = Hero();
			int32 Spent = 0;
			while (Who && Spent < Count && Who->SpendAttribute(static_cast<EGloamAttribute>(Id - 1))) { ++Spent; }
			if (Spent > 0) { Cue(EGloamCue::UiEquip); }
			else { Deny(TEXT("No attribute points to spend.")); }
		}

		void DrawRow(FGloamGui& G, const UGloamHero& Who, int32 Index, const FSlateRect& R)
		{
			const EGloamAttribute Which = static_cast<EGloamAttribute>(Index);
			const int32 Id = Index + 1;
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			const bool bCan = Who.Data().AttributePoints > 0;
			G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 16.f, CutTL | CutBR);
			G.Fit(FSlateRect(R.Left + 28.f, R.Top + 16.f, R.Right - 270.f, R.Top + 58.f), GloamRules::AttributeName(Which).ToString(), 26.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
			FString Blurb = GloamRules::AttributeBlurb(Which).ToString();
			if (Which == EGloamAttribute::Clarity)
			{
				// Said for this class alone, which also makes it short enough for the row.
				const FString Gauge = GloamClassText::Gauge(Who.HeroClass());
				Blurb = GloamRules::Class(Who.HeroClass()).bGaugeStartsEmpty ? FString::Printf(TEXT("Each point adds 2 to the most %s you can hold."), *Gauge)
					: FString::Printf(TEXT("Each point adds 2 to your most %s, which also returns a little faster."), *Gauge);
			}
			G.Para(R.Left + 28.f, R.Top + 62.f, R.Right - R.Left - 290.f, Blurb, 18.f, Ink, 2);
			const int32* Found = Who.Data().Attributes.Find(Which);
			const int32 Spent = Found ? *Found : 0;
			const int32 Total = Who.Sheet().Attributes[Index];
			G.Fit(FSlateRect(R.Right - 250.f, R.Top + 14.f, R.Right - 90.f, R.Top + 76.f), FString::FromInt(Total), 40.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
			if (Total != Spent) { G.Fit(FSlateRect(R.Right - 250.f, R.Top + 82.f, R.Right - 90.f, R.Top + 112.f), FString::Printf(TEXT("%d from gear"), Total - Spent), 18.f, InkDim, EGloamAlign::Right); }
			const FVector2f Mid(R.Right - 44.f, (R.Top + R.Bottom) * 0.5f);
			G.Rect(FSlateRect(Mid.X - 14.f, Mid.Y - 3.f, Mid.X + 14.f, Mid.Y + 3.f), bCan ? Amber : BrassDim);
			G.Rect(FSlateRect(Mid.X - 3.f, Mid.Y - 14.f, Mid.X + 3.f, Mid.Y + 14.f), bCan ? Amber : BrassDim);
			if (bLit) { G.FocusFrame(R, 18.f); }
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
			const AGloamGameMode* Delve = Mode();
			const int32 Floor = Delve && Delve->GetFloorInfo().Floor > 0 ? Delve->GetFloorInfo().Floor : Who.Data().CurrentFloor;
			struct FLine { FString Name; FString Value; };
			const FGloamClassInfo& Kind = GloamRules::Class(Who.HeroClass());
			const FString Gauge = GloamClassText::Gauge(Who.HeroClass());
			TArray<FLine> Lines = {
				{ TEXT("Damage per second"), Short(S.DamagePerSecond) },
				{ TEXT("Toughness"), Short(S.Toughness) },
				{ TEXT("Weapon damage"), Short(S.WeaponDamage) },
				{ TEXT("Force damage"), Percent(S.ElementScale[GloamIndex(EGloamElement::Force)]) },
				{ TEXT("Ember damage"), Percent(S.ElementScale[GloamIndex(EGloamElement::Ember)]) },
				{ TEXT("Brine damage"), Percent(S.ElementScale[GloamIndex(EGloamElement::Brine)]) },
				{ TEXT("Volt damage"), Percent(S.ElementScale[GloamIndex(EGloamElement::Volt)]) },
				{ TEXT("Crit chance"), Percent(S.CritChance, 1) },
				{ TEXT("Extra damage on a crit"), Percent(S.CritDamage) },
				{ TEXT("Attack speed"), Percent(S.CastRate) },
				{ TEXT("Cooldown time"), Percent(S.CooldownScale) },
				{ TEXT("Health"), Short(S.MaxHealth) },
				{ TEXT("Armor"), FString::Printf(TEXT("%s, stops %s on floor %d"), *Short(S.Armour), *Percent(GloamRules::ArmourCut(S.Armour, Floor)), Floor) },
				{ TEXT("Health per kill"), Short(S.Totals[GloamIndex(EGloamStat::HealthOnKill)]) },
				{ TEXT("Most ") + Gauge, Short(S.MaxMana) },
				{ Gauge + TEXT(" per second"), Kind.bGaugeStartsEmpty ? FString(TEXT("only from blows")) : FString::Printf(TEXT("%.1f"), S.ManaPerSecond) },
				{ TEXT("Move speed"), Percent(S.MoveScale) },
				{ TEXT("Slipstep wait"), FString::Printf(TEXT("%.2f s"), S.DodgeCooldown) },
				{ TEXT("Luck"), Percent(S.Luck) },
				{ TEXT("Skill ranks from gear"), FString::FromInt(S.BonusRanks) } };
			if (S.DamageCut > 0.f) { Lines.Insert(FLine{ TEXT("Taken off all harm"), Percent(S.DamageCut, 1) }, 13); }
			if (Kind.HeroClass == EGloamHeroClass::Harrier) { Lines.Add(FLine{ TEXT("Strength of hound and gulls"), Percent(S.CompanionScale) }); }
			if (Kind.HeroClass == EGloamHeroClass::Clockwright) { Lines.Add(FLine{ TEXT("Strength of machines"), Percent(S.CompanionScale) }); }

			const FSlateRect Side(912.f, 122.f, 1852.f, 990.f);
			G.Plate(Side, GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
			const FSlateRect View(Side.Left + 28.f, Side.Top + 18.f, Side.Right - 28.f, Side.Bottom - 18.f);
			const float X = View.Left;
			const float Room = View.Right - View.Left;
			G.BeginScroll(View);
			const float Start = View.Top - SheetScroll.Now;
			float Y = Start;
			for (int32 i = 0; i < Lines.Num(); ++i)
			{
				if (i % 2 == 0) { G.Rect(FSlateRect(X - 8.f, Y, View.Right + 8.f, Y + 38.f), WithAlpha(Raised, 0.45f)); }
				G.Fit(FSlateRect(X, Y, X + Room * 0.48f, Y + 38.f), Lines[i].Name, 20.f, Ink);
				G.Fit(FSlateRect(X + Room * 0.5f, Y, View.Right, Y + 38.f), Lines[i].Value, 20.f, Amber, EGloamAlign::Right, EGloamFace::Bold);
				Y += 38.f;
			}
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

		FGloamScroll SheetScroll;
	};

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
				G.Fit(FSlateRect(R.Left + 20.f, Y, R.Right - 16.f, Y + 28.f), Row ? GloamClassText::OnlyFor(Row->ClassMask) : FString(TEXT("Not for you")), 18.f, Offer.bSold ? InkDim : Worse);
			}
			else
			{
				const FGloamSheet Then = Who.Preview(Shown, GloamHeroScreens::SlotFor(Who, Shown));
				auto Verdict = [&](float At, const TCHAR* Name, float Change)
				{
					ChangeArrow(G, FVector2f(At + 9.f, Y + 14.f), 8.f, Change);
					const FString Words = FMath::Abs(Change) < 0.0005f ? FString(Name) : FString::Printf(TEXT("%s %s%.0f%%"), Name, Change > 0.f ? TEXT("+") : TEXT("-"), FMath::Abs(Change) * 100.f);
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
