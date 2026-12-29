// Item sets: which four pieces belong together, what two of them give and what all four do. Docs/DESIGN_V3.md section 4.
#include "Rules/GloamReach.h"
#include "GloamRules.h"

#include "Rules/GloamArmoury.h"
#include "Rules/GloamCraft.h"

#define LOCTEXT_NAMESPACE "GloamSets"

namespace GloamSetsLocal
{
	struct FBook
	{
		TArray<FGloamSetInfo> Sets;
		TMap<FName, TArray<FText>> PieceNames;          // by set, in the order of Pieces
	};

	struct FPiece
	{
		const TCHAR* Base;
		FText Name;
	};

	const FBook& Book()
	{
		static const FBook All = []()
		{
			FBook B;
			using S = EGloamStat;
			using P = TPair<EGloamStat, float>;
			const auto Put = [&B](const TCHAR* Id, EGloamSetPower Power, uint64 ClassMask, const FText& Name, const FText& Blurb,
				std::initializer_list<P> Two, std::initializer_list<FPiece> Pieces)
			{
				FGloamSetInfo& Row = B.Sets.AddDefaulted_GetRef();
				Row.Id = FName(Id);
				Row.Power = Power;
				Row.Name = Name;
				Row.Blurb = Blurb;
				Row.ClassMask = ClassMask;
				for (const P& Stat : Two)
				{
					FGloamAffix& Line = Row.Two.AddDefaulted_GetRef();
					Line.Stat = Stat.Key;
					Line.Value = Stat.Value;
				}
				TArray<FText>& Names = B.PieceNames.Add(Row.Id);
				for (const FPiece& Piece : Pieces)
				{
					Row.Pieces.Add(FName(Piece.Base));
					Names.Add(Piece.Name);
				}
			};
			constexpr uint64 Everybody = ~0ull;
			const auto Only = [](EGloamHeroClass Who) { return GloamRulesInner::ClassBit(Who); };

			// The sets for everybody leave the hands free, the class sets fill them. Each class set goes with at least one of the
			// others at the same time, and every slot has a piece for every class.
			Put(TEXT("NightWatch"), EGloamSetPower::NightWatch, Everybody, LOCTEXT("NightWatch", "The Night Watch"),
				LOCTEXT("NightWatchBlurb", "A kill while you are at full health gives 25% more damage for 3 seconds."),
				{ P(S::SpellPower, 0.06f), P(S::CritChance, 0.03f) },
				{ { TEXT("DiversCowl"), LOCTEXT("WatchHelmet", "Watchman's Cowl") }, { TEXT("UshersCoat"), LOCTEXT("WatchChest", "Watchman's Coat") },
				{ TEXT("LeadSoles"), LOCTEXT("WatchBoots", "Watchman's Soles") }, { TEXT("PlumbPendant"), LOCTEXT("WatchAmulet", "Watchman's Whistle") } });
			Put(TEXT("SalvorsLuck"), EGloamSetPower::SalvorsLuck, Everybody, LOCTEXT("SalvorsLuck", "Salvor's Luck"),
				LOCTEXT("SalvorsLuckBlurb", "Chests and elites drop one more item."),
				{ P(S::Luck, 0.20f), P(S::Health, 10.f) },
				{ { TEXT("LinesmansGrips"), LOCTEXT("SalvorGloves", "Salvor's Grips") }, { TEXT("GullfootBoots"), LOCTEXT("SalvorBoots", "Salvor's Wet Boots") },
				{ TEXT("CordedVial"), LOCTEXT("SalvorAmulet", "Salvor's Flask") }, { TEXT("CogRing"), LOCTEXT("SalvorRing", "Salvor's Ring") } });
			Put(TEXT("KelpKing"), EGloamSetPower::KelpKing, Everybody, LOCTEXT("KelpKing", "Kelp King's Court"),
				LOCTEXT("KelpKingBlurb", "A third of the ember, brine and volt damage dealt to you is dealt back."),
				{ P(S::Armour, 10.f), P(S::Health, 12.f) },
				{ { TEXT("BarnacleHelm"), LOCTEXT("KelpHelmet", "Kelp King's Crown") }, { TEXT("BoilerplateCoat"), LOCTEXT("KelpChest", "Kelp King's Mantle") },
				{ TEXT("HaulersGauntlets"), LOCTEXT("KelpGloves", "Kelp King's Fists") }, { TEXT("HawserRing"), LOCTEXT("KelpRing", "Kelp King's Seal") } });

			Put(TEXT("AstronomersVigil"), EGloamSetPower::AstronomersVigil, Only(EGloamHeroClass::Wizard), LOCTEXT("AstronomersVigil", "Astronomer's Vigil"),
				LOCTEXT("AstronomersVigilBlurb", "Lodestar drops a second star."),
				{ P(S::EmberPower, 0.10f), P(S::CooldownCut, 0.04f) },
				{ { TEXT("Lampstaff"), LOCTEXT("VigilWeapon", "Vigil Staff") }, { TEXT("HandLens"), LOCTEXT("VigilOffhand", "Vigil Glass") },
				{ TEXT("ReadingHood"), LOCTEXT("VigilHelmet", "Vigil Hood") }, { TEXT("HawserRing"), LOCTEXT("VigilRing", "Vigil Ring") } });
			Put(TEXT("DrownedChoir"), EGloamSetPower::DrownedChoir, Only(EGloamHeroClass::Bellwarden), LOCTEXT("DrownedChoirSet", "Drowned Choir"),
				LOCTEXT("DrownedChoirBlurb", "Bell Slam also rings Deep Toll, at 40% of its strength."),
				{ P(S::ForcePower, 0.10f), P(S::Armour, 8.f) },
				{ { TEXT("ClapperMaul"), LOCTEXT("ChoirWeapon", "Choir Maul") }, { TEXT("TowerPlate"), LOCTEXT("ChoirOffhand", "Choir Plate") },
				{ TEXT("BoilerplateCoat"), LOCTEXT("ChoirChest", "Choir Coat") }, { TEXT("HawserRing"), LOCTEXT("ChoirRing", "Choir Ring") } });
			Put(TEXT("OldHuntress"), EGloamSetPower::OldHuntress, Only(EGloamHeroClass::Harrier), LOCTEXT("OldHuntress", "Old Huntress"),
				LOCTEXT("OldHuntressBlurb", "Your hound strikes with every Fan Volley."),
				{ P(S::CritChance, 0.03f), P(S::MoveSpeed, 0.04f) },
				{ { TEXT("ReelBow"), LOCTEXT("HuntressWeapon", "Huntress Bow") }, { TEXT("HuntersHorn"), LOCTEXT("HuntressOffhand", "Huntress Horn") },
				{ TEXT("LinesmansGrips"), LOCTEXT("HuntressGloves", "Huntress Grips") }, { TEXT("HawserRing"), LOCTEXT("HuntressRing", "Huntress Ring") } });
			Put(TEXT("SnuffedLamp"), EGloamSetPower::SnuffedLamp, Only(EGloamHeroClass::Wickblade), LOCTEXT("SnuffedLamp", "Snuffed Lamp"),
				LOCTEXT("SnuffedLampBlurb", "Gutter Out makes Flicker Step ready again."),
				{ P(S::CritDamage, 0.15f), P(S::DodgeRecharge, 0.08f) },
				{ { TEXT("WickKnives"), LOCTEXT("SnuffedWeapon", "Snuffed Knives") }, { TEXT("SnuffLamp"), LOCTEXT("SnuffedOffhand", "Snuffed Light") },
				{ TEXT("FeltSlippers"), LOCTEXT("SnuffedBoots", "Snuffed Slippers") }, { TEXT("CogRing"), LOCTEXT("SnuffedRing", "Snuffed Ring") } });
			Put(TEXT("MastersBench"), EGloamSetPower::MastersBench, Only(EGloamHeroClass::Clockwright), LOCTEXT("MastersBench", "Master's Bench"),
				LOCTEXT("MastersBenchBlurb", "You may have nine machines instead of six."),
				{ P(S::CastSpeed, 0.05f), P(S::Mana, 10.f) },
				{ { TEXT("WindingKey"), LOCTEXT("BenchWeapon", "Master's Key") }, { TEXT("ToolRoll"), LOCTEXT("BenchOffhand", "Master's Tools") },
				{ TEXT("WireMitts"), LOCTEXT("BenchGloves", "Master's Mitts") }, { TEXT("CogRing"), LOCTEXT("BenchRing", "Master's Cog") } });

			// Round four: a second set for each class, out of the new bases. Hero/GloamPowers4.cpp plays what four pieces do.
			Put(TEXT("LongReckoning"), EGloamSetPower::LongReckoning, Only(EGloamHeroClass::Wizard), LOCTEXT("LongReckoning", "Long Reckoning"),
				LOCTEXT("LongReckoningBlurb", "Each skill that differs from the one before adds 12% to the damage of your skills, up to 48%. The same skill twice in a row starts over. Lamp Darts do not count."),
				{ P(S::CooldownCut, 0.04f), P(S::Mana, 12.f) },
				{ { TEXT("HarbourCrook"), LOCTEXT("ReckonerWeapon", "Reckoner's Crook") }, { TEXT("WeatherGlass"), LOCTEXT("ReckonerOffhand", "Reckoner's Glass") },
				{ TEXT("ChartCap"), LOCTEXT("ReckonerHelmet", "Reckoner's Cap") }, { TEXT("CinderBand"), LOCTEXT("ReckonerRing", "Reckoner's Band") } });
			Put(TEXT("IronTide"), EGloamSetPower::IronTide, Only(EGloamHeroClass::Bellwarden), LOCTEXT("IronTide", "Iron Tide"),
				LOCTEXT("IronTideBlurb", "Every third skill tolls: 140% weapon damage and a stagger, 4.5 meters around you."),
				{ P(S::Armour, 10.f), P(S::ForcePower, 0.08f) },
				{ { TEXT("CapstanSledge"), LOCTEXT("IronTideWeapon", "Iron Tide Sledge") }, { TEXT("HarbourDoor"), LOCTEXT("IronTideOffhand", "Iron Tide Door") },
				{ TEXT("BulkheadPlate"), LOCTEXT("IronTideChest", "Iron Tide Plate") }, { TEXT("BallastBoots"), LOCTEXT("IronTideBoots", "Iron Tide Boots") } });
			Put(TEXT("MarshWalker"), EGloamSetPower::MarshWalker, Only(EGloamHeroClass::Harrier), LOCTEXT("MarshWalker", "Marsh Walker"),
				LOCTEXT("MarshWalkerBlurb", "While you walk your damage grows by 4% a second, up to 32%. Standing still loses it four times as fast."),
				{ P(S::MoveSpeed, 0.05f), P(S::CastSpeed, 0.04f) },
				{ { TEXT("ReelRepeater"), LOCTEXT("MarshWeapon", "Marsh Repeater") }, { TEXT("GullGlove"), LOCTEXT("MarshOffhand", "Marsh Glove") },
				{ TEXT("ReedSlippers"), LOCTEXT("MarshBoots", "Marsh Slippers") }, { TEXT("SailclothJerkin"), LOCTEXT("MarshChest", "Marsh Jerkin") } });
			Put(TEXT("MothsGarb"), EGloamSetPower::MothsGarb, Only(EGloamHeroClass::Wickblade), LOCTEXT("MothsGarb", "Moth's Garb"),
				LOCTEXT("MothsGarbBlurb", "A kill within 2 seconds of a dodge or Flicker Step heals 8% of your health and readies the dodge."),
				{ P(S::DodgeRecharge, 0.10f), P(S::CritChance, 0.03f) },
				{ { TEXT("ReapingSickles"), LOCTEXT("MothWeapon", "Moth's Sickles") }, { TEXT("SmokePouch"), LOCTEXT("MothOffhand", "Moth's Pouch") },
				{ TEXT("GullMask"), LOCTEXT("MothHelmet", "Moth's Mask") }, { TEXT("ThimbleGloves"), LOCTEXT("MothGloves", "Moth's Fingers") } });
			Put(TEXT("NightShift"), EGloamSetPower::NightShift, Only(EGloamHeroClass::Clockwright), LOCTEXT("NightShift", "Night Shift"),
				LOCTEXT("NightShiftBlurb", "For each working machine, up to six, you and your machines deal 4% more damage and you take 3% less harm."),
				{ P(S::CooldownCut, 0.04f), P(S::Health, 12.f) },
				{ { TEXT("ForemansBaton"), LOCTEXT("ShiftWeapon", "Night Shift Baton") }, { TEXT("MagnetBoard"), LOCTEXT("ShiftOffhand", "Night Shift Board") },
				{ TEXT("SignalCoat"), LOCTEXT("ShiftChest", "Night Shift Coat") }, { TEXT("SplicingGloves"), LOCTEXT("ShiftGloves", "Night Shift Gloves") } });
			Put(TEXT("MoonSound"), EGloamSetPower::MoonSound, Only(EGloamHeroClass::Tidecaller), LOCTEXT("MoonSound", "Sound of the Moon"),
				LOCTEXT("MoonSoundBlurb", "Striking Sounding Bell takes 3 seconds off the wait for Moonwell and Drowning Sky."),
				{ P(S::BrinePower, 0.1f), P(S::ManaRegen, 0.14f) },
				{ { TEXT("BreakwaterRod"), LOCTEXT("MoonSoundRod", "The Long Echo") }, { TEXT("MoonShell"), LOCTEXT("MoonSoundGlass", "Speaker of Pearls") },
				{ TEXT("ShoalCrown"), LOCTEXT("MoonSoundHead", "Moonlit Diadem") }, { TEXT("HawserRing"), LOCTEXT("MoonSoundBand", "Low Water Mark") } });
			Put(TEXT("ColdAnvil"), EGloamSetPower::ColdAnvil, Only(EGloamHeroClass::Ashsmith), LOCTEXT("ColdAnvil", "The Cold Anvil"),
				LOCTEXT("ColdAnvilBlurb", "Quench makes Anvil Drop ready immediately and restores 12 Heat."),
				{ P(S::EmberPower, 0.1f), P(S::Armour, 8.f) },
				{ { TEXT("CinderRam"), LOCTEXT("ColdAnvilRam", "Last Rivet") }, { TEXT("SlagShield"), LOCTEXT("ColdAnvilPlate", "Anvil Door") },
				{ TEXT("KilnPlate"), LOCTEXT("ColdAnvilCoat", "The Greavesmith's Debt") }, { TEXT("KilnFists"), LOCTEXT("ColdAnvilHand", "Smothering Fists") } });
			Put(TEXT("SeedBank"), EGloamSetPower::SeedBank, Only(EGloamHeroClass::Thornkeeper), LOCTEXT("SeedBank", "The Seed Vault"),
				LOCTEXT("SeedBankBlurb", "Seed Burst grants a ward worth 10% of maximum health for 3 seconds."),
				{ P(S::CritChance, 0.035f), P(S::ForcePower, 0.1f) },
				{ { TEXT("RoseRecurve"), LOCTEXT("SeedBankBow", "Hedgerow Keeper") }, { TEXT("ThornSheaf"), LOCTEXT("SeedBankSheaf", "Sower's Basket") },
				{ TEXT("GroveHood"), LOCTEXT("SeedBankHood", "The Closed Bud") }, { TEXT("GroveShoes"), LOCTEXT("SeedBankShoes", "Path of Spring") } });
			Put(TEXT("SwiftCircuit"), EGloamSetPower::SwiftCircuit, Only(EGloamHeroClass::Stormrunner), LOCTEXT("SwiftCircuit", "A Circuit in the Sky"),
				LOCTEXT("SwiftCircuitBlurb", "Thunderclap readies Flash Line. Flash Line takes 3 seconds off the wait for Static Veil."),
				{ P(S::VoltPower, 0.1f), P(S::MoveSpeed, 0.05f) },
				{ { TEXT("SurgeFangs"), LOCTEXT("SwiftCircuitBlades", "Lightning Forks") }, { TEXT("SparkSpool"), LOCTEXT("SwiftCircuitGuard", "Gossamer Wire") },
				{ TEXT("RelayCuffs"), LOCTEXT("SwiftCircuitHand", "Blue Fire") }, { TEXT("RelayBoots"), LOCTEXT("SwiftCircuitSoles", "Skywalkers") } });
			Put(TEXT("PaleTithe"), EGloamSetPower::PaleTithe, Only(EGloamHeroClass::Gravebinder), LOCTEXT("PaleTithe", "The Pale Tithe"),
				LOCTEXT("PaleTitheBlurb", "Last Rites and Funeral Pyre each grant a 14% ward for 5 seconds and refresh Bone Chime."),
				{ P(S::SpellPower, 0.075f), P(S::Health, 10.f) },
				{ { TEXT("BoneSpire"), LOCTEXT("PaleTitheStaff", "Last Witness") }, { TEXT("VeilBell"), LOCTEXT("PaleTitheBell", "Door of Bone") },
				{ TEXT("WakeShroud"), LOCTEXT("PaleTitheCoat", "Pallbearer's Coat") }, { TEXT("CordedVial"), LOCTEXT("PaleTitheChain", "A Widow's Tears") } });
			for (const auto& C : GloamReach::Crews())
			{
				const auto Piece = [&C](int32 J)
				{
					return FPiece{C.Gear[J],FText::FromString(FString(TEXT("Sworn ")) + FName::NameToDisplayString(C.Gear[J],false))};
				};
				Put(*(FString(C.Name)+TEXT("Oath")), GloamReach::Oath(C.Hero), Only(C.Hero),
					FText::FromString(FString(C.Name) + TEXT("'s Oath")),
					FText::FromString(TEXT("Each special ability grants a ward for 12% of your health and restores 10 gauge.")),
					{ P(C.Power,.085f),P(C.Other,.085f) },{Piece(8),Piece(12),Piece(22),Piece(28)});
			}
			GloamArmoury::AddSets(B.Sets, B.PieceNames);
			return B;
		}();
		return All;
	}
}

const TArray<FGloamSetInfo>& GloamRules::Sets()
{
	return GloamSetsLocal::Book().Sets;
}

const FGloamSetInfo* GloamRules::FindSet(FName Id)
{
	return Id.IsNone() ? nullptr : Sets().FindByPredicate([Id](const FGloamSetInfo& Each) { return Each.Id == Id; });
}

FText GloamRules::SetPowerName(EGloamSetPower Power)
{
	const FGloamSetInfo* Row = Power == EGloamSetPower::None ? nullptr : Sets().FindByPredicate([Power](const FGloamSetInfo& Each) { return Each.Power == Power; });
	return Row ? Row->Name : FText::GetEmpty();
}

int32 GloamRules::PiecesWorn(const FGloamHeroSave& Hero, FName Set)
{
	const FGloamSetInfo* Row = FindSet(Set);
	if (!Row || (Row->ClassMask & GloamRulesInner::ClassBit(Hero.HeroClass)) == 0)
	{
		return 0;
	}
	// The same ring on both hands is one piece.
	uint32 Found = 0;
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
	{
		const int32 Piece = Pair.Value.IsValid() && Pair.Value.Set == Set ? Row->Pieces.Find(Pair.Value.Base) : INDEX_NONE;
		Found |= Piece != INDEX_NONE ? 1u << Piece : 0u;
	}
	const int32 OnBack = Hero.SecondWeapon.IsValid() && Hero.SecondWeapon.Set == Set ? Row->Pieces.Find(Hero.SecondWeapon.Base) : INDEX_NONE;
	Found |= OnBack != INDEX_NONE ? 1u << OnBack : 0u;
	// A piece at the last step stands for two, once for each set.
	return Found == 0 ? 0 : FMath::Min(static_cast<int32>(FMath::CountBits(Found)) + GloamCraft::MorePieces(Hero, Set), Row->Pieces.Num());
}

const FText& GloamRulesInner::PieceName(FName Set, FName Base)
{
	const FGloamSetInfo* Row = GloamRules::FindSet(Set);
	const TArray<FText>* Names = Row ? GloamSetsLocal::Book().PieceNames.Find(Set) : nullptr;
	const int32 Piece = Row ? Row->Pieces.Find(Base) : INDEX_NONE;
	return Names && Names->IsValidIndex(Piece) ? (*Names)[Piece] : FText::GetEmpty();
}

void GloamRulesInner::RollMatched(FRandomStream& Rng, FGloamItem& Item, uint64 ClassMask, EGloamSlot Slot)
{
	struct FChoice
	{
		const FGloamSetInfo* Set;
		FName Base;
	};
	TArray<FChoice, TInlineAllocator<32>> Choices;
	for (const FGloamSetInfo& Set : GloamRules::Sets())
	{
		for (const FName Piece : Set.Pieces)
		{
			const FGloamItemBase* Base = GloamRules::FindBase(Piece);
			if (Base && (Set.ClassMask & Base->ClassMask & ClassMask) != 0 && (Slot == EGloamSlot::None || SlotBit(Base->Slot) == SlotBit(Slot)))
			{
				Choices.Add({ &Set, Piece });
			}
		}
	}
	Item.Set = NAME_None;
	Item.Base = NAME_None;
	if (Choices.Num() > 0)
	{
		const FChoice& Pick = Choices[Rng.RandHelper(Choices.Num())];
		Item.Set = Pick.Set->Id;
		Item.Base = Pick.Base;
	}
}

#undef LOCTEXT_NAMESPACE
