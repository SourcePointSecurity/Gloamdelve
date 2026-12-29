#include "Rules/GloamStarSigns.h"
#include "GloamRules.h"
#include "Rules/GloamDice.h"
#include "Math/RandomStream.h"

namespace GloamStarSigns
{
	namespace
	{
		using S = EGloamStat;
		constexpr FSign Signs[] = {
			{ TEXT("Lantern"), S::Insight,    S::SpellPower,     .05f },
			{ TEXT("Whale"),   S::Vigor,      S::StillGuard,     .08f },
			{ TEXT("Chalice"), S::Clarity,    S::FullGauge,      .09f },
			{ TEXT("Heron"),   S::Reflex,     S::AfterDodge,     .10f },
			{ TEXT("Hammer"),  S::Might,      S::VersusClose,    .07f },
			{ TEXT("Beacon"),  S::Spirit,     S::SpellRanks,     1.f  },
			{ TEXT("Tower"),   S::Fortitude,  S::DodgeRecharge,  .09f },
			{ TEXT("Coin"),    S::Fortune,    S::Luck,           .10f },
			{ TEXT("Needle"),  S::Cunning,    S::CritChance,     .025f },
			{ TEXT("Bell"),    S::Discipline, S::CooldownCut,    .04f },
			{ TEXT("Sail"),    S::Agility,    S::CastSpeed,      .055f },
			{ TEXT("Hound"),   S::Bond,       S::VersusAiling,   .08f }
		};
		static_assert(UE_ARRAY_COUNT(Signs) == Count);
		const FName& Key() { static const FName K(TEXT("ObservatorySign")); return K; }
		const FName& Row(int32 Id)
		{
			struct FKeys
			{
				FName Names[Count];
				FKeys() { for (int32 I = 0; I < Count; ++I) { Names[I] = Signs[I].Name; } }
			};
			static const FKeys Keys;
			return Keys.Names[Id];
		}
	}

	const FSign& Sign(int32 Id) { check(Id >= 0 && Id < Count); return Signs[Id]; }
	int32 Favored(int32 Floor) { return ((FMath::Max(1,Floor)-1)/5) % Count; }

	int32 Mark(const FGloamItem& Item, int32* Points)
	{
		if (Points) { *Points = 0; }
		if (!Item.IsValid() || Item.Notes.IsEmpty()) { return INDEX_NONE; }
		for (const FGloamItemNote& Note : Item.Notes)
		{
			if (Note.Kind != Key() || Note.Count < 1 || Note.Count > 6) { continue; }
			for (int32 Id = 0; Id < Count; ++Id)
			{
				if (Note.Row != Row(Id)) { continue; }
				if (Points) { *Points = Note.Count; }
				return Id;
			}
		}
		return INDEX_NONE;
	}

	FGloamAffix Base(int32 Id, int32 Points)
	{
		FGloamAffix Result;
		Result.Stat = Sign(Id).Attribute;
		Result.Value = static_cast<float>(Points);
		return Result;
	}

	FGloamAffix Pair(int32 Id)
	{
		FGloamAffix Result;
		Result.Stat = Sign(Id).Bonus;
		Result.Value = Sign(Id).Value;
		return Result;
	}

	bool PairedAfter(const FGloamHeroSave& Hero, const FGloamItem& Candidate, EGloamSlot Replacing)
	{
		const int32 Id = Mark(Candidate);
		if (Id == INDEX_NONE) { return false; }
		for (const auto& Worn : Hero.Worn)
		{
			if (Worn.Key != Replacing && Worn.Value.Id != Candidate.Id && Mark(Worn.Value) == Id) { return true; }
		}
		return false;
	}

	void Apply(const FGloamHeroSave& Hero, FGloamSheet& Sheet)
	{
		int32 Points[Count] = {};
		uint8 Pieces[Count] = {};
		for (const auto& Worn : Hero.Worn)
		{
			if (Worn.Key <= EGloamSlot::None || Worn.Key >= EGloamSlot::Count) { continue; }
			int32 Value = 0;
			const int32 Id = Mark(Worn.Value, &Value);
			if (Id == INDEX_NONE) { continue; }
			Points[Id] += Value;
			++Pieces[Id];
		}
		// Resolve in stable order to keep comparisons deterministic across a reload.
		for (int32 Id = 0; Id < Count; ++Id)
		{
			if (!Pieces[Id]) { continue; }
			const FSign& Bonus = Sign(Id);
			Sheet.Totals[GloamIndex(Bonus.Attribute)] += static_cast<float>(Points[Id]);
			if (Pieces[Id] >= 2) { Sheet.Totals[GloamIndex(Bonus.Bonus)] += Bonus.Value; }
		}
	}

	void Scatter(FGloamItem& Item, int32 Dice, int32 Floor, bool bBoss, bool bFirst, bool bRich)
	{
		if (Floor < FirstFloor || !Item.IsValid() || Item.Rarity == EGloamRarity::Plain || Mark(Item) != INDEX_NONE) { return; }
		// Keep this die entirely separate from gear rolls, lens drops and the floor lottery.
		FRandomStream Rng = GloamDice::Stream(Dice, GloamDice::EWho::Item, 431);
		const int32 Chance = bBoss && bFirst ? 100 : bBoss ? 43 : bRich ? 25 : 13;
		if (Rng.RandHelper(100) >= Chance) { return; }
		const int32 Id = Rng.RandHelper(3) == 0 ? Favored(Floor) : Rng.RandHelper(Count);
		const int32 Ceiling = Floor >= 180 ? 6 : Floor >= 80 ? 5 : Floor >= 30 ? 4 : Floor >= 10 ? 3 : 2;
		auto& Note = Item.Notes.AddDefaulted_GetRef();
		Note.Kind = Key();
		Note.Row = Row(Id);
		Note.Count = Rng.RandRange(FMath::Max(1, Ceiling - (bBoss ? 1 : 2)), Ceiling);
	}

	bool EarnedTwins(const FGloamFloorInfo& Info, bool bDrank, int32 ArenaNumber, int32 FallenNumber)
	{
		// A summoned or wandering boss can share the arena boss's kind, never its roll number.
		return Info.bBossFloor && Info.Floor >= FirstFloor && !Info.IsMooring() && !Info.bPractice
			&& !bDrank && ArenaNumber > 0 && ArenaNumber == FallenNumber;
	}

	int32 TwinStars(TArray<FGloamItem>& Items, EGloamHeroClass Who, int32 Floor, int32 Seed)
	{
		if (Floor < FirstFloor || Who >= EGloamHeroClass::Count) { return 0; }
		const FName Featured = Row(Favored(Floor));
		EGloamSlot FirstSlot = EGloamSlot::None;
		FGuid FirstId;
		int32 Selected = 0;
		for (int32 Index = 0; Index < Items.Num(); ++Index)
		{
			FGloamItem& Item = Items[Index];
			if (!Item.IsValid() || Item.Rarity <= EGloamRarity::Plain || Item.Rarity >= EGloamRarity::Count) { continue; }
			const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
			if (!Base || !Base->ForClass(Who) || Base->Slot == EGloamSlot::None || Base->Slot >= EGloamSlot::Count) { continue; }
			if (Selected && (Item.Id == FirstId || (Base->Slot == FirstSlot && FirstSlot != EGloamSlot::RingLeft))) { continue; }

			// Use the normal boss strength roll for an unsigned item. A star that
			// already rolled keeps its points. No other notes or item rolls change.
			if (Mark(Item) == INDEX_NONE)
			{
				Scatter(Item, GloamDice::Number(Seed, GloamDice::EWho::Item, 872, Index), Floor, true, true, false);
			}
			for (FGloamItemNote& Note : Item.Notes)
			{
				if (Note.Kind == Key() && Note.Count >= 1 && Note.Count <= 6)
				{
					Note.Row = Featured;
					++Selected;
					FirstSlot = Base->Slot;
					FirstId = Item.Id;
					break;
				}
			}
			if (Selected == 2) { break; }
		}
		return Selected;
	}
}
