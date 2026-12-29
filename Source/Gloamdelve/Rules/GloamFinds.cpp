#include "Rules/GloamFinds.h"
#include "Rules/GloamStarSigns.h"
#include "Rules/GloamVigilPowers.h"

#include "GloamRules.h"
#include "Rules/GloamArmoury.h"
#include "Math/RandomStream.h"

#define LOCTEXT_NAMESPACE "GloamFinds"

namespace GloamFindsLocal
{
	using GloamDice::EWho;

	constexpr int32 LongestCount = 1000;                // of the counters in a save
	constexpr int32 UnderTheLid = 64;                   // the further things of a chest have dice from here on

	constexpr uint64 Bit(EGloamStat Which) { return 1ull << static_cast<uint32>(Which); }
	static_assert(static_cast<int32>(EGloamStat::Count) <= 64, "FEyes needs wider sets of bits now");

	constexpr EGloamStat Elements[] = { EGloamStat::ForcePower, EGloamStat::EmberPower, EGloamStat::BrinePower, EGloamStat::VoltPower,
		EGloamStat::FrostPower, EGloamStat::VenomPower, EGloamStat::ShadePower, EGloamStat::RadiancePower, EGloamStat::EarthPower, EGloamStat::WindPower };
	static_assert(static_cast<int32>(EGloamElement::Count) == UE_ARRAY_COUNT(Elements), "One line for each element");

	// The skills each power changes, as its blurb says. A power that is not here serves everybody.
	struct FNeeds { EGloamPower Power; EGloamSpell First; EGloamSpell Second; };
	const FNeeds Needs[] =
	{
		{ EGloamPower::SplitWick,        EGloamSpell::LampDart,         EGloamSpell::None },
		{ EGloamPower::ReturningGlass,   EGloamSpell::GlassLance,       EGloamSpell::None },
		{ EGloamPower::UndertowKnot,     EGloamSpell::TidalRing,        EGloamSpell::None },
		{ EGloamPower::LongCircuit,      EGloamSpell::VoltTether,       EGloamSpell::None },
		{ EGloamPower::WalkingPool,      EGloamSpell::StillPool,        EGloamSpell::None },
		{ EGloamPower::BrokenMirror,     EGloamSpell::LensWard,         EGloamSpell::None },
		{ EGloamPower::SecondSky,        EGloamSpell::Lodestar,         EGloamSpell::None },
		{ EGloamPower::BorrowedMoon,     EGloamSpell::LittleOrrery,     EGloamSpell::None },
		{ EGloamPower::SecondStroke,     EGloamSpell::MaulSwing,        EGloamSpell::None },
		{ EGloamPower::ChainedAnchor,    EGloamSpell::AnchorToss,       EGloamSpell::None },
		{ EGloamPower::RollingThunder,   EGloamSpell::BreakerCharge,    EGloamSpell::None },
		{ EGloamPower::LivingBrass,      EGloamSpell::BrassGuard,       EGloamSpell::None },
		{ EGloamPower::SplitBarb,        EGloamSpell::BarbShot,         EGloamSpell::None },
		{ EGloamPower::TwinHounds,       EGloamSpell::HoundCall,        EGloamSpell::None },
		{ EGloamPower::StormGulls,       EGloamSpell::GullFlock,        EGloamSpell::None },
		{ EGloamPower::FourthKnife,      EGloamSpell::HeelTurn,         EGloamSpell::None },
		{ EGloamPower::WarmShadow,       EGloamSpell::FlickerStep,      EGloamSpell::None },
		{ EGloamPower::TwinWicks,        EGloamSpell::LampToss,         EGloamSpell::None },
		{ EGloamPower::LongFuse,         EGloamSpell::LastLight,        EGloamSpell::None },
		{ EGloamPower::SpareParts,       EGloamSpell::SpitterTurret,    EGloamSpell::None },
		{ EGloamPower::IronNursery,      EGloamSpell::WalkingEngine,    EGloamSpell::None },
		{ EGloamPower::LiveWire,         EGloamSpell::CoilPost,         EGloamSpell::None },
		{ EGloamPower::PocketSun,        EGloamSpell::GreatOrrery,      EGloamSpell::None },
		{ EGloamPower::ThawingDart,      EGloamSpell::LampDart,         EGloamSpell::GlassLance },
		{ EGloamPower::ShatterLine,      EGloamSpell::GlassLance,       EGloamSpell::None },
		{ EGloamPower::TurningTide,      EGloamSpell::TidalRing,        EGloamSpell::None },
		{ EGloamPower::KiteSparks,       EGloamSpell::VoltTether,       EGloamSpell::None },
		{ EGloamPower::FallingHour,      EGloamSpell::Lodestar,         EGloamSpell::None },
		{ EGloamPower::TollingAnchor,    EGloamSpell::AnchorToss,       EGloamSpell::None },
		{ EGloamPower::SurfBreaker,      EGloamSpell::Riptide,          EGloamSpell::None },
		{ EGloamPower::ClosedGate,       EGloamSpell::BrassGuard,       EGloamSpell::None },
		{ EGloamPower::HungryFault,      EGloamSpell::FaultLine,        EGloamSpell::None },
		{ EGloamPower::ReliefBell,       EGloamSpell::BellSlam,         EGloamSpell::None },
		{ EGloamPower::HarpoonersDebt,   EGloamSpell::PinningHarpoon,   EGloamSpell::None },
		{ EGloamPower::BackwardQuiver,   EGloamSpell::FanVolley,        EGloamSpell::None },
		{ EGloamPower::StrayGull,        EGloamSpell::BarbShot,         EGloamSpell::None },
		{ EGloamPower::ThornSnare,       EGloamSpell::ReelSnare,        EGloamSpell::None },
		{ EGloamPower::RainMark,         EGloamSpell::BarbRain,         EGloamSpell::None },
		{ EGloamPower::BurntShadow,      EGloamSpell::FlickerStep,      EGloamSpell::None },
		{ EGloamPower::WideNet,          EGloamSpell::HookAndPull,      EGloamSpell::None },
		{ EGloamPower::ShortFuse,        EGloamSpell::WickCut,          EGloamSpell::ThousandWicks },
		{ EGloamPower::EmptyRoom,        EGloamSpell::GutterOut,        EGloamSpell::None },
		{ EGloamPower::OpenCurtain,      EGloamSpell::ThousandWicks,    EGloamSpell::None },
		{ EGloamPower::ForemansChalk,    EGloamSpell::RivetShot,        EGloamSpell::None },
		{ EGloamPower::MouseKing,        EGloamSpell::ClockworkMice,    EGloamSpell::None },
		{ EGloamPower::SalvageCrank,     EGloamSpell::MagnetCrank,      EGloamSpell::None },
		{ EGloamPower::WarmGears,        EGloamSpell::Overwind,         EGloamSpell::None },
		{ EGloamPower::PocketOrbit,      EGloamSpell::GreatOrrery,      EGloamSpell::None },
	};

	uint64 WantedClasses(EGloamHeroClass Class) { return Class < EGloamHeroClass::Count ? GloamRulesInner::ClassBit(Class) : ~0ull; }

	// Draws a power anew among those that fit the base: only from Allowed, and each with the strongest help it has.
	bool DrawPower(FRandomStream& Rng, FGloamItem& Item, EGloamHeroClass Class, const FGloamPowerMask* Allowed, TConstArrayView<GloamFinds::FHelp> Helps)
	{
		const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
		if (!Base) { return false; }
		struct FChoice { EGloamPower Power; float Weight; };
		TArray<FChoice, TInlineAllocator<16>> Choices;
		float Sum = 0.f;
		for (int32 Index = 1; Index < GloamCount<EGloamPower>(); ++Index)
		{
			const EGloamPower Which = static_cast<EGloamPower>(Index);
			const GloamRulesInner::FPowerRow& Row = GloamRulesInner::Power(Which);
			if ((Allowed && !Allowed->Has(Which)) || (Row.Slots & GloamRulesInner::SlotBit(Base->Slot)) == 0 || (Row.ClassMask & Base->ClassMask & WantedClasses(Class)) == 0) { continue; }
			float Weight = 1.f;
			for (const GloamFinds::FHelp& Help : Helps) { if (Help.Power == Which) { Weight = FMath::Max(Weight, Help.Times); } }
			Choices.Add({ Which, Weight });
			Sum += Weight;
		}
		if (Choices.Num() == 0) { return false; }
		float Roll = Rng.GetFraction() * Sum;
		Item.Power = Choices.Last().Power;
		for (const FChoice& One : Choices)
		{
			if ((Roll -= One.Weight) < 0.f) { Item.Power = One.Power; break; }
		}
		return true;
	}

	// Draws a set anew among those of which this slot has a piece the class can wear. The piece may be another base of the same slot.
	bool DrawSet(FRandomStream& Rng, FGloamItem& Item, EGloamHeroClass Class, const TArray<FName, TInlineAllocator<4>>& Worn, bool bWorn)
	{
		const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
		if (!Base || Worn.Num() == 0) { return false; }
		struct FChoice { FName Set; FName Base; };
		TArray<FChoice, TInlineAllocator<16>> Choices;
		for (const FGloamSetInfo& Set : GloamRules::Sets())
		{
			if (Worn.Contains(Set.Id) != bWorn) { continue; }
			for (const FName Piece : Set.Pieces)
			{
				const FGloamItemBase* Other = GloamRules::FindBase(Piece);
				if (Other && Other->Slot == Base->Slot && (Set.ClassMask & Other->ClassMask & WantedClasses(Class)) != 0) { Choices.Add({ Set.Id, Piece }); }
			}
		}
		if (Choices.Num() == 0) { return false; }
		const FChoice& Pick = Choices[Rng.RandHelper(Choices.Num())];
		Item.Set = Pick.Set;
		Item.Base = Pick.Base;
		return true;
	}

	// Every family line that does not go the way of the lean becomes one that does, as good in its range as the old one was.
	bool TurnLines(FRandomStream& Rng, FGloamItem& Item, EGloamHeroClass Class, uint64 Wanted)
	{
		bool bChanged = false;
		for (int32 Line = 0; Line < Item.Affixes.Num(); ++Line)
		{
			const EGloamStat Had = Item.Affixes[Line].Stat;
			if (!GloamFinds::IsFamilyLine(Had) || (Wanted & Bit(Had)) != 0) { continue; }
			TArray<EGloamStat, TInlineAllocator<16>> Choices;
			for (const EGloamStat One : GloamRulesInner::OpenLines(Item, Class))
			{
				if ((Wanted & Bit(One)) != 0 && !Item.Affixes.ContainsByPredicate([One](const FGloamAffix& Each) { return Each.Stat == One; })) { Choices.Add(One); }
			}
			if (Choices.Num() == 0) { continue; }
			const float Part = FMath::Clamp(GloamRulesInner::AffixPart(Had, Item.ItemLevel, Item.Affixes[Line].Value), 0.f, 1.f);
			Item.Affixes[Line].Stat = Choices[Rng.RandHelper(Choices.Num())];
			Item.Affixes[Line].Value = GloamRulesInner::AffixAt(Item.Affixes[Line].Stat, Item.ItemLevel, Part);
			bChanged = true;
		}
		if (bChanged) { Item.Affixes.Sort([](const FGloamAffix& A, const FGloamAffix& B) { return A.Stat < B.Stat; }); }
		return bChanged;
	}

	EGloamRarity Lesser(int32 Floor) { return Floor >= GloamConst::MoonlitFromFloor ? EGloamRarity::Moonlit : EGloamRarity::Gilded; }

	int32 ItemDice(int32 Seed, const GloamFinds::FGiver& Giver, int32 Index) { return GloamDice::Number(GloamDice::Number(Seed, Giver.Who, Giver.Which), EWho::Item, Index); }

	// What the dice of one item say before anybody asks who keeps the Storied one.
	struct FWish { EGloamRarity Rarity = EGloamRarity::Plain; bool bPromised = false; };
	FWish WishOf(const GloamFinds::FLoad& Load, const GloamFinds::FGiver& Giver, int32 Index)
	{
		using GloamFinds::EGiver;
		EGloamRarity AtLeast = Giver.AtLeast;
		float Extra = Giver.ExtraLuck;
		switch (Giver.Kind)
		{
		case EGiver::Elite: Extra = 0.5f; break;
		case EGiver::Boss:
			Extra = 0.5f;
			if (Index == 0) { AtLeast = Load.Floor >= 50 ? EGloamRarity::Storied : Load.Floor >= 15 ? EGloamRarity::Moonlit : EGloamRarity::Gilded; }
			break;
		default: break;
		}
		FRandomStream Rng(ItemDice(Load.Seed, Giver, Index));
		FWish Out;
		Out.Rarity = GloamRules::RollRarity(Rng, Load.Floor, Load.Luck + Extra);
		if (GloamRarityRank(Out.Rarity) < GloamRarityRank(AtLeast)) { Out.Rarity = AtLeast; Out.bPromised = true; }
		return Out;
	}

	// An item of this floor, by its own dice alone.
	FGloamItem Make(const GloamFinds::FLoad& Load, int32 Dice, EGloamRarity Rarity, bool bOfBoss = false, EGloamSlot Rescue = EGloamSlot::None)
	{
		FRandomStream Rng = GloamDice::Stream(Dice, EWho::Item, 1);
		EGloamSlot Slot = Load.SlotOf ? Load.SlotOf(Rng) : EGloamSlot::None;
		// A background with an explicit preference gets first claim. This
		// independent die can never affect a chest's rarity or number of items.
		const bool bAid=Rescue!=EGloamSlot::None && Slot==EGloamSlot::None;
		if (bAid) { Slot=Rescue; }
		else if (Slot==EGloamSlot::None) { Slot=GloamFinds::WeighSlot(Load.Eyes,Rng); }
		FGloamFindPlace Place;
		Place.Region = Load.Region;
		Place.Boss = bOfBoss ? Load.Boss : EGloamFoeKind::Count;
		Place.Finder = Load.bKnowsFinder ? &Load.Finder : nullptr;
		const auto Draw=[&](int32 Seed) { return GloamFinds::Roll(Seed,Load.Floor,Rarity,Load.Class,&Load.Eyes,Load.Helps,nullptr,Slot,&Place); };
		FGloamItem Found=Draw(Dice);
		if (bAid && Load.Eyes.Protection!=EGloamSlot::None && Load.Class<EGloamHeroClass::Count)
		{
			// If the first tempered drop didn't help, compare complete items.
			// A low raw roll with good affixes can beat a high roll. Use a
			// level-matched class baseline so a saved floor needs no copy
			// of a live hero and revisiting it cannot reroll its rewards.
			FGloamHeroSave Probe;
			Probe.HeroClass=Load.Class;
			Probe.Level=FMath::Max(1,Load.Floor);
			Probe.CurrentFloor=Load.Floor;
			const auto& Kit=GloamRules::Class(Load.Class);
			Probe.Worn.Add(EGloamSlot::Weapon,GloamRulesInner::PlainItem(Kit.StartWeapon,Load.Floor));
			const auto Worth=[&](const FGloamItem& Gear)
			{
				if (!GloamRules::Fits(Gear,Rescue)) { return 0.f; }
				Probe.Worn.Add(Rescue,Gear);
				const FGloamSheet Sheet=GloamRules::BuildSheet(Probe,{});
				return Rescue==EGloamSlot::Weapon ? Sheet.DamagePerSecond : Sheet.Toughness;
			};
			float Best=Worth(Found);
			for (int32 I=0;I<9;++I)
			{
				FGloamItem Extra=Draw(GloamDice::Number(Dice,EWho::Item,220+I));
				if (Extra.Rarity!=Found.Rarity) { continue; }
				const float Quality=Worth(Extra);
				if (Quality>Best) { Found=MoveTemp(Extra); Best=Quality; }
			}
		}
		else if (bAid && Rescue==EGloamSlot::Weapon)
		{
			// Offer the strongest of three compatible weapons at the same rarity.
			// Do not copy the old item or any of its sockets, history or powers.
			const auto Edge=[](const FGloamItem& Gear)
			{
				if (GloamRules::Fits(Gear,EGloamSlot::Weapon))
				{
					for (const auto& Line:GloamRules::BaseStats(Gear)) { if (Line.Stat==EGloamStat::WeaponDamage) { return Line.Value; } }
				}
				return 0.f;
			};
			float Best=Edge(Found);
			for (int32 I=0;I<2;++I)
			{
				FGloamItem Extra=Draw(GloamDice::Number(Dice,EWho::Item,210+I));
				const float Score=Edge(Extra);
				if (Score>Best && Extra.Rarity==Found.Rarity) { Found=MoveTemp(Extra); Best=Score; }
			}
		}
		if (bAid || (Load.Floor>=8 && GloamDice::Stream(Dice,EWho::Item,213).FRand()<.018f))
		{
			for (const auto& Line:GloamRules::BaseStats(Found))
			{
				if (Line.Stat==EGloamStat::WeaponDamage || Line.Stat==EGloamStat::Health || Line.Stat==EGloamStat::Armour)
				{
					FGloamItemNote& Mark=Found.Notes.AddDefaulted_GetRef();
					Mark.Kind=TEXT("VigilTemper"); Mark.Row=TEXT("Forge"); Mark.Count=1;
					break;
				}
			}
		}
		return Found;
	}

	bool WantsLot(const GloamFinds::FLoad& Load, const FWish& Wish) { return !Load.bBossFloor && !Wish.bPromised && Wish.Rarity == EGloamRarity::Storied; }

	int32 ItemsIn(const GloamFinds::FLoad& Load, const GloamFinds::FGiver& Giver)
	{
		using GloamFinds::EGiver;
		const int32 More = Load.bSalvor ? 1 : 0;
		switch (Giver.Kind)
		{
		case EGiver::Foe:
			return GloamDice::Stream(Load.Seed, Giver.Who, Giver.Which, 1).FRand() < GloamFinds::ItemChance * (Load.bLampfail ? 1.f + GloamFinds::LampfailGain : 1.f) ? 1 : 0;
		case EGiver::Elite: return GloamDice::Stream(Load.Seed, Giver.Who, Giver.Which, 1).RandRange(1, 2) + Load.MoreItems + More;
		case EGiver::Boss:  return 4 + More;
		case EGiver::Chest: return Giver.Count + More;
		default:            return Giver.Count;
		}
	}

	// What shows on the lid of a chest: the best of as many rolls as it holds.
	EGloamRarity BestOf(const GloamFinds::FLoad& Load, const GloamFinds::FGiver& Chest, const GloamFinds::FKeeper& Keeper)
	{
		EGloamRarity Best = Chest.AtLeast;
		// Without Salvor's Luck: the lid shows the same to everybody.
		for (int32 Index = 0; Index < Chest.Count; ++Index)
		{
			const FWish Wish = WishOf(Load, Chest, Index);
			const EGloamRarity Is = WantsLot(Load, Wish) && !Keeper.Keeps(GloamFinds::FKeeper::LotOf(Load.Seed, Chest, Index)) ? Lesser(Load.Floor) : Wish.Rarity;
			if (GloamRarityRank(Is) > GloamRarityRank(Best)) { Best = Is; }
		}
		return Best;
	}
}

// ---------------------------------------------------------------- What the hero uses

bool GloamFinds::IsFamilyLine(EGloamStat Stat)
{
	return (Stat >= EGloamStat::ForcePower && Stat <= EGloamStat::VoltPower) || (Stat >= EGloamStat::FrostPower && Stat <= EGloamStat::WindPower) || (Stat >= EGloamStat::VersusOpen && Stat <= EGloamStat::Weave);
}

bool GloamFinds::SkillsOf(EGloamPower Power, TArray<EGloamSpell, TInlineAllocator<2>>& Out)
{
	Out.Reset();
	if (const EGloamSpell Skill = GloamVigilPowers::Skill(Power); Skill != EGloamSpell::None) { Out.Add(Skill); return true; }
	for (const GloamFindsLocal::FNeeds& Row : GloamFindsLocal::Needs)
	{
		if (Row.Power != Power) { continue; }
		Out.Add(Row.First);
		if (Row.Second != EGloamSpell::None) { Out.Add(Row.Second); }
		return true;
	}
	return false;
}

EGloamSlot GloamFinds::FocusSlot(EGloamSlot Slot)
{
	if (Slot>=EGloamSlot::Count) { return EGloamSlot::None; }
	return Slot==EGloamSlot::RingRight ? EGloamSlot::RingLeft : Slot;
}

bool GloamFinds::ToggleFocus(FGloamHeroSave& Hero,EGloamSlot Slot)
{
	if (Slot>=EGloamSlot::Count) { return false; }
	const EGloamSlot Next=FocusSlot(Slot);
	Hero.LootFocus=FocusSlot(Hero.LootFocus)==Next?EGloamSlot::None:Next;
	return true;
}

FString GloamFinds::FocusName(EGloamSlot Slot)
{
	Slot=FocusSlot(Slot);
	if (Slot==EGloamSlot::None) { return TEXT("Automatic"); }
	if (Slot==EGloamSlot::RingLeft) { return TEXT("Rings"); }
	return GloamRules::SlotName(Slot).ToString();
}

EGloamSlot GloamFinds::WeighSlot(const FEyes& Eyes,FRandomStream& Rng)
{
	const int32 Roll=Rng.RandHelper(100);
	if (Roll<24 && Eyes.Focus!=EGloamSlot::None) { return FocusSlot(Eyes.Focus); }
	// Help the oldest useful gear when the player starts falling behind.
	// A preference still leaves most drops open for other builds and slots.
	if (Roll>=76) { return FocusSlot(Eyes.CatchUp); }
	return EGloamSlot::None;
}

bool GloamFinds::Tempered(const FGloamItem& Item)
{
	static const FName Kind(TEXT("VigilTemper")), Row(TEXT("Forge"));
	for (const auto& Mark:Item.Notes) { if (Mark.Kind==Kind && Mark.Row==Row && Mark.Count==1) { return true; } }
	return false;
}

GloamFinds::FEyes GloamFinds::EyesOf(const FGloamHeroSave& Hero)
{
	using namespace GloamFindsLocal;
	FEyes Out;
	Out.Focus=FocusSlot(Hero.LootFocus);
	if (Hero.CurrentFloor>=6)
	{
		const auto* Weapon=Hero.Worn.Find(EGloamSlot::Weapon);
		Out.bFallenBehind=Weapon && Weapon->IsValid();
		for (const auto& Pair:Hero.Worn)
		{
			if (Pair.Value.IsValid() && Pair.Value.ItemLevel>Hero.CurrentFloor-4) { Out.bFallenBehind=false; break; }
		}
		// A very good weapon may be worth holding on to. If no piece got
		// replaced after the first offer, help shore up defence as well.
		if (Out.bFallenBehind)
		{
			bool bWait=false;
			for (const auto& Pair:Hero.Worn) { bWait|=Pair.Value.IsValid() && Pair.Value.ItemLevel==Hero.CurrentFloor-4; }
			if (!bWait)
			{
				int32 OldestProtection=Hero.CurrentFloor;
				for (const EGloamSlot Slot:{EGloamSlot::Chest,EGloamSlot::Helmet,EGloamSlot::Gloves,EGloamSlot::Boots})
				{
					const auto* Each=Hero.Worn.Find(Slot);
					const int32 Age=Each && Each->IsValid()? Each->ItemLevel : 0;
					if (Age<OldestProtection) { Out.Protection=Slot; OldestProtection=Age; }
				}
			}
		}
		int32 Oldest=Hero.CurrentFloor-4;
		for (const EGloamSlot Slot : {EGloamSlot::Weapon,EGloamSlot::Chest,EGloamSlot::Helmet,EGloamSlot::Boots,EGloamSlot::Gloves,EGloamSlot::Offhand})
		{
			const FGloamItem* Item=Hero.Worn.Find(Slot);
			const int32 Level=Item && Item->IsValid()?Item->ItemLevel:0;
			if (Slot==EGloamSlot::Weapon && Level<=Hero.CurrentFloor-3)
			{
				Out.CatchUp=Slot;
				break;
			}
			if (Level<Oldest) { Out.CatchUp=Slot; Oldest=Level; }
		}
	}
	TArray<EGloamSpell, TInlineAllocator<16>> Used;
	Used.AddUnique(GloamRules::Class(Hero.HeroClass).Spells[0]);
	for (const EGloamSpell One : Hero.Buttons) { if (One != EGloamSpell::None) { Used.AddUnique(One); } }
	for (const EGloamSpell One : Hero.SecondButtons) { if (One != EGloamSpell::None) { Used.AddUnique(One); } }

	const uint64 Mine = GloamRulesInner::ClassBit(Hero.HeroClass);
	TArray<EGloamSpell, TInlineAllocator<2>> Skills;
	for (int32 Index = 1; Index < GloamCount<EGloamPower>(); ++Index)
	{
		const EGloamPower Which = static_cast<EGloamPower>(Index);
		if ((GloamRulesInner::Power(Which).ClassMask & Mine) == 0) { continue; }
		if (!SkillsOf(Which, Skills)) { Out.Powers.Add(Which); continue; }     // everybody dodges
		bool bUsed = false;
		for (const EGloamSpell One : Skills) { bUsed |= Used.Contains(One); }
		(bUsed ? Out.Powers : Out.OtherPowers).Add(Which);
	}

	for (const EGloamSpell One : Used) { Out.Lines |= Bit(Elements[GloamIndex(GloamRules::Spell(One).Element)]); }
	for (const TPair<EGloamSlot, FGloamItem>& One : Hero.Worn)
	{
		if (!One.Value.IsValid()) { continue; }
		if (!One.Value.Set.IsNone()) { Out.Sets.AddUnique(One.Value.Set); }
		// A way to fight that is worn already is one the hero has chosen. The elements come from the skills alone.
		for (const FGloamAffix& Line : One.Value.Affixes) { if (Line.Stat >= EGloamStat::VersusOpen && IsFamilyLine(Line.Stat)) { Out.Lines |= Bit(Line.Stat); } }
	}
	for (int32 Index = 0; Index < GloamCount<EGloamStat>(); ++Index)
	{
		const EGloamStat One = static_cast<EGloamStat>(Index);
		if (IsFamilyLine(One) && (Out.Lines & Bit(One)) == 0) { Out.OtherLines |= Bit(One); }
	}
	return Out;
}

GloamFinds::ELean GloamFinds::LeanOf(int32 Dice)
{
	const float Roll = GloamDice::Stream(Dice, GloamDice::EWho::Lean).FRand();
	return Roll < SuitsShare ? ELean::Suits : Roll < SuitsShare + OtherShare ? ELean::Other : ELean::Free;
}

bool GloamFinds::Suits(const FGloamItem& Item, const FEyes& Eyes, ELean Way)
{
	using namespace GloamFindsLocal;
	if (Way == ELean::Free) { return true; }
	const bool bMine = Way == ELean::Suits;
	if (Item.Power != EGloamPower::None && (bMine ? Eyes.Powers : Eyes.OtherPowers).Has(Item.Power)) { return true; }
	if (!Item.Set.IsNone() && Eyes.Sets.Contains(Item.Set) == bMine) { return true; }
	return Item.Affixes.ContainsByPredicate([&Eyes, bMine](const FGloamAffix& Line) { return ((bMine ? Eyes.Lines : Eyes.OtherLines) & Bit(Line.Stat)) != 0; });
}

FGloamItem GloamFinds::Roll(int32 Dice, int32 ItemLevel, EGloamRarity Rarity, EGloamHeroClass Class, const FEyes* Eyes, TConstArrayView<FHelp> Helps, ELean* OutLean, EGloamSlot Slot, const FGloamFindPlace* Place)
{
	using namespace GloamFindsLocal;
	FRandomStream Rng = GloamDice::Stream(Dice, EWho::Item);
	FGloamItem Item = GloamRules::RollItem(Rng, FMath::Max(1, ItemLevel), Rarity, Slot, Class, Place);
	if (OutLean) { *OutLean = ELean::Free; }
	if (!Item.IsValid()) { return Item; }
	// The lean has dice of its own, so the item underneath stays the one its number always gave.
	FRandomStream Turn = GloamDice::Stream(Dice, EWho::Lean, 1);
	const ELean Way = Eyes ? LeanOf(Dice) : ELean::Free;
	bool bChanged = false;
	if (Way == ELean::Free)
	{
		if (Item.Power != EGloamPower::None && Helps.Num() > 0) { bChanged = DrawPower(Turn, Item, Class, nullptr, Helps); }
	}
	else
	{
		const bool bMine = Way == ELean::Suits;
		if (Item.Power != EGloamPower::None) { bChanged = DrawPower(Turn, Item, Class, bMine ? &Eyes->Powers : &Eyes->OtherPowers, Helps); }
		else if (!Item.Set.IsNone()) { bChanged = DrawSet(Turn, Item, Class, Eyes->Sets, bMine); }
		bChanged |= TurnLines(Turn, Item, Class, bMine ? Eyes->Lines : Eyes->OtherLines);
	}
	if (bChanged) { GloamRulesInner::NameItem(Item); }
	if (OutLean) { *OutLean = Way; }
	return Item;
}

// ---------------------------------------------------------------- Who keeps the Storied thing

uint32 GloamFinds::FKeeper::LotOf(int32 Seed, const FGiver& Giver, int32 Item)
{
	return static_cast<uint32>(GloamDice::Number(GloamDice::Number(Seed, Giver.Who, Giver.Which), GloamDice::EWho::Lot, Item));
}

bool GloamFinds::FKeeper::LowestLot(const FLoad& Load, const FGiver& Giver, uint32& Out)
{
	using namespace GloamFindsLocal;
	bool bFound = false;
	const int32 Count = Giver.Kind == EGiver::Chest ? Giver.Count : ItemsIn(Load, Giver);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (!WantsLot(Load, WishOf(Load, Giver, Index))) { continue; }
		const uint32 Lot = LotOf(Load.Seed, Giver, Index);
		if (!bFound || Lot < Out) { Out = Lot; bFound = true; }
	}
	return bFound;
}

void GloamFinds::FKeeper::Fill(const FLoad& Load, TConstArrayView<FGiver> Givers)
{
	bHeld = false;
	Held = 0;
	for (const FGiver& One : Givers)
	{
		uint32 Lot = 0;
		if (LowestLot(Load, One, Lot) && (!bHeld || Lot < Held)) { Held = Lot; bHeld = true; }
	}
}

void GloamFinds::FKeeper::Offer(const FLoad& Load, const FGiver& Late)
{
	if (!bHeld) { bHeld = LowestLot(Load, Late, Held); }
}

// ---------------------------------------------------------------- What is in it

EGloamRarity GloamFinds::Best(const FLoad& Load, const FGiver& Chest, const FKeeper& Keeper) { return GloamFindsLocal::BestOf(Load, Chest, Keeper); }

GloamFinds::FFound GloamFinds::Open(const FLoad& Load, const FGiver& Giver, const FKeeper& Keeper)
{
	using namespace GloamFindsLocal;
	FFound Out;
	const float TideLuck = 1.f + GloamRules::TideLuck(Load.Tide);
	const EGloamRarity Lid = Giver.Kind == EGiver::Chest ? BestOf(Load, Giver, Keeper) : EGloamRarity::Plain;
	const int32 Count = ItemsIn(Load, Giver);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		EGloamRarity Is = Lid;
		if (Giver.Kind != EGiver::Chest)
		{
			const FWish Wish = WishOf(Load, Giver, Index);
			Is = WantsLot(Load, Wish) && !Keeper.Keeps(FKeeper::LotOf(Load.Seed, Giver, Index)) ? Lesser(Load.Floor) : Wish.Rarity;
		}
		else if (Index > 0)
		{
			// The first is the one on the lid, the best of as many rolls as it holds. The others roll again, and nothing in it is better than it looks.
			Is = WishOf(Load, Giver, UnderTheLid + Index).Rarity;
			if (GloamRarityRank(Is) > GloamRarityRank(Lid) || Is == EGloamRarity::Storied) { Is = Giver.AtLeast; }
		}
		EGloamSlot Aid=EGloamSlot::None;
		if (Load.Eyes.bFallenBehind && (Giver.Kind==EGiver::Chest || Giver.Kind==EGiver::Boss))
		{
			if (Index==0) { Aid=EGloamSlot::Weapon; }
			if (Index==1) { Aid=Load.Eyes.Protection; }
		}
		Out.Items.Add(Make(Load, ItemDice(Load.Seed, Giver, Index), Is, Giver.Kind == EGiver::Boss,Aid));
		GloamStarSigns::Scatter(Out.Items.Last(), ItemDice(Load.Seed, Giver, Index), Load.Floor, Giver.Kind == EGiver::Boss, Index == 0,
			Giver.Kind == EGiver::Elite || Giver.Kind == EGiver::Chest || Giver.Kind == EGiver::Bounty);
	}

	const auto Lens = [&Load, &Giver, &Out](int32 Which, float Chance, float ExtraLuck)
	{
		FRandomStream Rng = GloamDice::Stream(GloamDice::Number(Load.Seed, Giver.Who, Giver.Which), EWho::Lens, Which);
		if (Rng.FRand() < Chance) { Out.Lenses.Add(GloamRules::RollLens(Rng, FMath::Max(1, Load.Floor), Load.Luck + ExtraLuck)); }
	};
	switch (Giver.Kind)
	{
	case EGiver::Boss:
		Lens(0, 2.f, 0.3f);                             // certain
		Lens(1, SecondLensFromBoss * TideLuck, 0.f);
		break;
	case EGiver::Elite:  Lens(0, LensFromElite * TideLuck, 0.f); break;
	case EGiver::Chest:  Lens(0, LensFromChest * TideLuck * (Giver.AtLeast >= EGloamRarity::Etched ? 2.f : 1.f), 0.f); break;
	case EGiver::Bounty: Lens(0, LensFromBounty * TideLuck, 0.f); break;
	default: break;
	}
	if (Giver.bLeader && Giver.Kind != EGiver::Boss) { Lens(2, LensFromLeader * TideLuck, 0.f); }

	if (Giver.Kind == EGiver::Foe || Giver.Kind == EGiver::Elite || Giver.Kind == EGiver::Boss)
	{
		FRandomStream Rng = GloamDice::Stream(GloamDice::Number(Load.Seed, Giver.Who, Giver.Which), EWho::Loose);
		if (Rng.FRand() < FilingsChance) { Out.Filings = 1 + Load.Floor / 5; }
		if (Rng.FRand() < MoteChance) { Out.Motes = 1; }
	}
	return Out;
}

// ---------------------------------------------------------------- An end to bad luck

bool GloamFinds::OwesStoried(const FGloamOwed& Owed) { return Owed.FloorsWithoutStoried >= StoriedAfter; }

bool GloamFinds::OwesRed(const FGloamOwed& Owed, int32 Floor)
{
	return Owed.RoadsWithoutRed >= RedAfter && Floor >= GloamConst::AbyssalFromFloor && Floor % GloamConst::BossEvery == 0;
}

FGloamItem GloamFinds::Pay(const FLoad& Load, EGloamRarity Rarity)
{
	return GloamFindsLocal::Make(Load, GloamDice::Number(Load.Seed, GloamDice::EWho::Owed, GloamIndex(Rarity)), Rarity);
}

void GloamFinds::Note(FGloamOwed& Owed, EGloamRarity Dropped)
{
	if (Dropped == EGloamRarity::Storied) { Owed.FloorsWithoutStoried = 0; }
	if (Dropped == EGloamRarity::Abyssal)
	{
		Owed.RoadsWithoutRed = 0;
		Owed.bRedOnRoad = true;
	}
}

void GloamFinds::FloorDone(FGloamOwed& Owed) { Owed.FloorsWithoutStoried = FMath::Min(Owed.FloorsWithoutStoried + 1, GloamFindsLocal::LongestCount); }

void GloamFinds::RoadDone(FGloamOwed& Owed, int32 LastFloor)
{
	if (LastFloor > GloamConst::AbyssalFromFloor && !Owed.bRedOnRoad) { Owed.RoadsWithoutRed = FMath::Min(Owed.RoadsWithoutRed + 1, GloamFindsLocal::LongestCount); }
	Owed.bRedOnRoad = false;
}

void GloamFinds::Repair(FGloamOwed& Owed)
{
	Owed.FloorsWithoutStoried = FMath::Clamp(Owed.FloorsWithoutStoried, 0, GloamFindsLocal::LongestCount);
	Owed.RoadsWithoutRed = FMath::Clamp(Owed.RoadsWithoutRed, 0, GloamFindsLocal::LongestCount);
}

TArray<FText> GloamFinds::BenchLines(const FGloamOwed& Owed, int32 DeepestFloor)
{
	TArray<FText> Out;
	Out.Add(OwesStoried(Owed) ? LOCTEXT("StoriedDue", "The next elite carries something Storied")
		: FText::Format(LOCTEXT("StoriedCount", "Floors without a Storied find: {0} of {1}"), Owed.FloorsWithoutStoried, StoriedAfter));
	if (DeepestFloor >= GloamConst::AbyssalFromFloor)
	{
		Out.Add(Owed.RoadsWithoutRed >= RedAfter ? LOCTEXT("RedDue", "The next boss carries something Abyssal")
			: FText::Format(LOCTEXT("RedCount", "Roads without an Abyssal find: {0} of {1}"), Owed.RoadsWithoutRed, RedAfter));
	}
	return Out;
}

#undef LOCTEXT_NAMESPACE
