#include "Rules/GloamVigilPowers.h"
#include "Rules/GloamReach.h"
#include "Rules/GloamCraft.h"

#define LOCTEXT_NAMESPACE "GloamVigilPowers"
namespace GloamVigilPowers
{
	using P = EGloamPower;
	using S = EGloamSpell;
	using namespace GloamRulesInner;
	enum class E : uint8 { None, Extra, Damage, Mana, Range, Radius, Seconds, Cooldown };
	constexpr uint32 Weapon = SlotBit(EGloamSlot::Weapon), Offhand = SlotBit(EGloamSlot::Offhand);
	constexpr uint32 Helmet = SlotBit(EGloamSlot::Helmet), Chest = SlotBit(EGloamSlot::Chest);
	constexpr uint32 Gloves = SlotBit(EGloamSlot::Gloves), Boots = SlotBit(EGloamSlot::Boots);
	constexpr uint32 Amulet = SlotBit(EGloamSlot::Amulet), Rings = SlotBit(EGloamSlot::RingLeft);
	struct FEffect
	{
		P Power;
		S Spell;
		uint32 Slots;
		E First;
		int32 Amount;
		E Second;
		int32 More;
		FText Name;
		FText Description;
	};
	constexpr int32 Size = static_cast<int32>(S::FuneralPyre) - static_cast<int32>(S::SaltNeedle) + 1;
	static_assert(Size == static_cast<int32>(P::AshenWake) - static_cast<int32>(P::SaltPrism) + 1);

	// Keep text next to the effect. Amounts are percentages except for extra projectiles.
	static TConstArrayView<FEffect> Effects()
	{
		static const FEffect All[] = {
			{P::SaltPrism, S::SaltNeedle, Weapon | Gloves, E::Extra, 1, E::Damage, -30,
				LOCTEXT("SaltPrism", "Salt Prism"), LOCTEXT("SaltPrismInfo", "Salt Needle fires another shard. Each shard deals 70% damage.")},
			{P::PierBreaker, S::BoreWave, Weapon | Offhand | Rings, E::Radius, 45, E::Range, 15,
				LOCTEXT("PierBreaker", "Pier Breaker"), LOCTEXT("PierBreakerInfo", "Bore Wave is 45% wider and travels 15% farther.")},
			{P::SeafloorEcho, S::SoundingBell, Helmet | Rings | Chest, E::Mana, -30, E::Range, 25,
				LOCTEXT("SeafloorEcho", "Seafloor Echo"), LOCTEXT("SeafloorEchoInfo", "Sounding Bell costs 30% less Tide and rings 25% farther out.")},
			{P::SunkenCompass, S::Undertow, Gloves | Boots | Amulet, E::Radius, 30, E::Cooldown, -15,
				LOCTEXT("SunkenCompass", "Sunken Compass"), LOCTEXT("SunkenCompassInfo", "Undertow pulls from 30% farther away and recharges 15% sooner.")},
			{P::SealFur, S::FoamMantle, Chest | Offhand | Helmet, E::Seconds, 40, E::Mana, -15,
				LOCTEXT("SealFur", "Seal Fur"), LOCTEXT("SealFurInfo", "Foam Mantle lasts 40% longer and costs 15% less Tide.")},
			{P::HoarBloom, S::RimeLattice, Boots | Rings | Gloves, E::Radius, 30, E::Damage, 18,
				LOCTEXT("HoarBloom", "Hoar Bloom"), LOCTEXT("HoarBloomInfo", "Rime Lattice catches a 30% wider area and hits 18% harder.")},
			{P::PearlTide, S::Moonwell, Amulet | Helmet | Weapon, E::Seconds, 30, E::Radius, 15,
				LOCTEXT("PearlTide", "Pearl Tide"), LOCTEXT("PearlTideInfo", "Moonwell lasts 30% longer. Its pulses reach 15% farther.")},
			{P::CloudSluice, S::DrowningSky, Weapon | Offhand | Chest | Amulet, E::Extra, 2, E::None, 0,
				LOCTEXT("CloudSluice", "Cloud Sluice"), LOCTEXT("CloudSluiceInfo", "Drowning Sky calls down two more columns of water.")},
			{P::HammerTongs, S::ForgeBlow, Weapon | Gloves, E::Range, 30, E::Mana, 25,
				LOCTEXT("HammerTongs", "Hammer and Tongs"), LOCTEXT("HammerTongsInfo", "Forge Blow reaches 30% farther and earns 25% more Heat.")},
			{P::IronRiver, S::Crucible, Weapon | Offhand | Rings, E::Radius, 30, E::Seconds, 25,
				LOCTEXT("IronRiver", "Iron River"), LOCTEXT("IronRiverInfo", "The Crucible pool spreads 30% farther and burns 25% longer.")},
			{P::FireBellows, S::CinderFan, Helmet | Rings | Chest, E::Extra, 2, E::None, 0,
				LOCTEXT("FireBellows", "Fire Bellows"), LOCTEXT("FireBellowsInfo", "Cinder Fan hurls two extra coals.")},
			{P::TripHammer, S::AnvilDrop, Gloves | Boots | Amulet, E::Seconds, -45, E::Damage, 15,
				LOCTEXT("TripHammer", "Trip Hammer"), LOCTEXT("TripHammerInfo", "Anvil Drop lands 45% sooner and deals 15% more damage.")},
			{P::BlackEnamel, S::IronApron, Chest | Offhand | Helmet, E::Seconds, 35, E::Cooldown, -10,
				LOCTEXT("BlackEnamel", "Black Enamel"), LOCTEXT("BlackEnamelInfo", "Iron Apron lasts 35% longer and recharges 10% sooner.")},
			{P::SteamJacket, S::Quench, Boots | Rings | Gloves, E::Radius, 45, E::Mana, -20,
				LOCTEXT("SteamJacket", "Steam Jacket"), LOCTEXT("SteamJacketInfo", "Quench floods 45% farther out and costs 20% less Heat.")},
			{P::MarchingHearth, S::FurnaceMarch, Amulet | Helmet | Weapon, E::Seconds, 40, E::None, 0,
				LOCTEXT("MarchingHearth", "Marching Hearth"), LOCTEXT("MarchingHearthInfo", "Furnace March lasts 40% longer.")},
			{P::OreHeart, S::WhiteHeat, Weapon | Offhand | Chest | Amulet, E::Seconds, -40, E::Radius, 22,
				LOCTEXT("OreHeart", "Ore Heart"), LOCTEXT("OreHeartInfo", "White Heat erupts 40% sooner over a 22% larger radius.")},
			{P::ForkedYew, S::BriarArrow, Weapon | Gloves, E::Extra, 1, E::Damage, -30,
				LOCTEXT("ForkedYew", "Forked Yew"), LOCTEXT("ForkedYewInfo", "Briar Arrow fires a second seed arrow. Each deals 70% damage.")},
			{P::FenceThorns, S::BramblePatch, Weapon | Offhand | Rings, E::Radius, 30, E::Seconds, 25,
				LOCTEXT("FenceThorns", "Fence of Thorns"), LOCTEXT("FenceThornsInfo", "Bramble Patch grows 30% wider and lives 25% longer.")},
			{P::Germination, S::SeedBurst, Helmet | Rings | Chest, E::Range, 20, E::Damage, 20,
				LOCTEXT("Germination", "Germination"), LOCTEXT("GerminationInfo", "Seed Burst finds hosts 20% farther away and hits 20% harder.")},
			{P::Puffcap, S::SporeFlight, Gloves | Boots | Amulet, E::Extra, 2, E::None, 0,
				LOCTEXT("Puffcap", "Puffcap"), LOCTEXT("PuffcapInfo", "Spore Flight sends out two extra spores.")},
			{P::AnnualRings, S::Barkskin, Chest | Offhand | Helmet, E::Seconds, 40, E::Mana, -15,
				LOCTEXT("AnnualRings", "Annual Rings"), LOCTEXT("AnnualRingsInfo", "Barkskin lasts 40% longer and costs 15% less Sap.")},
			{P::Taproot, S::RootKnot, Boots | Rings | Gloves, E::Radius, 35, E::Seconds, 40,
				LOCTEXT("Taproot", "Taproot"), LOCTEXT("TaprootInfo", "Root Knot is 35% wider and holds foes 40% longer.")},
			{P::HighBoughs, S::WildOrchard, Amulet | Helmet | Weapon, E::Seconds, 30, E::Radius, 15,
				LOCTEXT("HighBoughs", "High Boughs"), LOCTEXT("HighBoughsInfo", "Wild Orchard bears fruit 30% longer over a 15% larger radius.")},
			{P::WidowmakerBough, S::CanopyFall, Weapon | Offhand | Chest | Amulet, E::Seconds, -35, E::Damage, 20,
				LOCTEXT("WidowmakerBough", "Falling Bough"), LOCTEXT("WidowmakerBoughInfo", "Canopy Fall lands 35% sooner and deals 20% more damage.")},
			{P::StormEdge, S::ArcKnife, Weapon | Gloves, E::Range, 30, E::Mana, 25,
				LOCTEXT("StormEdge", "Storm Edge"), LOCTEXT("StormEdgeInfo", "Arc Knife reaches 30% farther and earns 25% more Charge.")},
			{P::CopperLadder, S::ForkedSky, Weapon | Offhand | Rings, E::Extra, 2, E::None, 0,
				LOCTEXT("CopperLadder", "Copper Ladder"), LOCTEXT("CopperLadderInfo", "Forked Sky chains to two more foes.")},
			{P::SheetRain, S::Cloudburst, Helmet | Rings | Chest, E::Radius, 35, E::Mana, -20,
				LOCTEXT("SheetRain", "Sheet Rain"), LOCTEXT("SheetRainInfo", "Cloudburst breaks over a 35% larger radius and costs 20% less Charge.")},
			{P::LightRail, S::FlashLine, Gloves | Boots | Amulet, E::Range, 22, E::Cooldown, -20,
				LOCTEXT("LightRail", "Light Rail"), LOCTEXT("LightRailInfo", "Flash Line reaches 22% farther and recharges 20% sooner.")},
			{P::StElmosVeil, S::StaticVeil, Chest | Offhand | Helmet, E::Seconds, 45, E::None, 0,
				LOCTEXT("StElmosVeil", "Lantern Veil"), LOCTEXT("StElmosVeilInfo", "Static Veil lasts 45% longer.")},
			{P::PressureFront, S::Thunderclap, Boots | Rings | Gloves, E::Radius, 30, E::Cooldown, -15,
				LOCTEXT("PressureFront", "Pressure Front"), LOCTEXT("PressureFrontInfo", "Thunderclap reaches 30% farther and recharges 15% sooner.")},
			{P::RollingStorm, S::BallLightning, Amulet | Helmet | Weapon, E::Seconds, 25, E::Radius, 20,
				LOCTEXT("RollingStorm", "Rolling Storm"), LOCTEXT("RollingStormInfo", "Ball Lightning lasts 25% longer and its arcs reach 20% farther.")},
			{P::RainOfGlass, S::SkyBreak, Weapon | Offhand | Chest | Amulet, E::Extra, 3, E::None, 0,
				LOCTEXT("RainOfGlass", "Rain of Glass"), LOCTEXT("RainOfGlassInfo", "Sky Break rains down three extra bolts.")},
			{P::CrossStitch, S::SoulThread, Weapon | Gloves, E::Extra, 1, E::Damage, -30,
				LOCTEXT("CrossStitch", "Cross Stitch"), LOCTEXT("CrossStitchInfo", "Soul Thread plucks a second ray. Each deals 70% damage.")},
			{P::PaleBeacon, S::WakeFlame, Weapon | Offhand | Rings, E::Radius, 30, E::Damage, 18,
				LOCTEXT("PaleBeacon", "Pale Beacon"), LOCTEXT("PaleBeaconInfo", "Wake Flame reaches 30% farther around its mark and hits 18% harder.")},
			{P::HollowBone, S::BoneChime, Helmet | Rings | Chest, E::Radius, 35, E::Cooldown, -15,
				LOCTEXT("HollowBone", "Hollow Bone"), LOCTEXT("HollowBoneInfo", "Bone Chime carries 35% farther and recharges 15% sooner.")},
			{P::NightProcession, S::PaleRiders, Gloves | Boots | Amulet, E::Extra, 2, E::None, 0,
				LOCTEXT("NightProcession", "Night Procession"), LOCTEXT("NightProcessionInfo", "Pale Riders summons two more charging spirits.")},
			{P::LongMourning, S::Shroud, Chest | Offhand | Helmet, E::Seconds, 40, E::Mana, -15,
				LOCTEXT("LongMourning", "Long Mourning"), LOCTEXT("LongMourningInfo", "Shroud lasts 40% longer and costs 15% less Vigil.")},
			{P::BlackWater, S::MourningPool, Boots | Rings | Gloves, E::Seconds, 35, E::Radius, 15,
				LOCTEXT("BlackWater", "Black Water"), LOCTEXT("BlackWaterInfo", "Mourning Pool drains for 35% longer over a 15% larger radius.")},
			{P::LastBreath, S::LastRites, Amulet | Helmet | Weapon, E::Damage, 25, E::Mana, -25,
				LOCTEXT("LastBreath", "Last Breath"), LOCTEXT("LastBreathInfo", "Last Rites strikes 25% harder and costs 25% less Vigil.")},
			{P::AshenWake, S::FuneralPyre, Weapon | Offhand | Chest | Amulet, E::Seconds, -40, E::Radius, 25,
				LOCTEXT("AshenWake", "Ashen Wake"), LOCTEXT("AshenWakeInfo", "Funeral Pyre ignites 40% sooner. Its flames reach 25% farther.")},
		};
		static_assert(UE_ARRAY_COUNT(All) == Size);
		return MakeArrayView(All);
	}

	// Two complementary effects, including the fractional strength of a museum imprint.
	static FEffect RelicOf(const GloamReach::FTechnique& T)
	{
		const int32 Seat = GloamReach::Seat(T.Spell);
		const int32 Kind = GloamReach::Index(T.Hero);
		const auto Make = [&T](uint32 Places, E First, int32 By, E Second, int32 Amount, const TCHAR* What)
		{
			return FEffect{ GloamReach::Relic(T.Spell), T.Spell, Places, First, By, Second, Amount,
				FText::FromString(T.PowerName), FText::FromString(FString(T.Name) + TEXT(" ") + What) };
		};
		if (Seat == 0)
		{
			if (T.Base.Count && Kind % 2 == 0) { return Make(Weapon|Gloves|Rings,E::Extra,1,E::Damage,-15,TEXT("fires one more shot at 85% damage each.")); }
			return Make(Weapon|Offhand|Gloves,E::Cooldown,-17,E::Range,22,TEXT("recovers 17% sooner and reaches 22% farther."));
		}
		if (Seat == 4)
		{
			return Kind%2 ? Make(Chest|Helmet|Offhand,E::Seconds,35,E::Mana,-40,TEXT("lasts 35% longer and costs 40% less."))
				: Make(Chest|Amulet|Helmet,E::Cooldown,-25,E::Radius,33,TEXT("recovers 25% sooner with 33% more radius."));
		}
		if (Seat == 3 && T.Base.Range > 0.f)
		{
			return Make(Boots|Gloves|Amulet,E::Range,25,E::Cooldown,-24,TEXT("reaches 25% farther and recovers 24% sooner."));
		}
		if (T.Base.Seconds > 0.f && T.Base.Radius > 0.f)
		{
			return Make(Offhand|Amulet|Rings|Boots,E::Seconds,32,E::Radius,18,TEXT("lasts 32% longer with 18% more radius."));
		}
		if (T.Base.Count > 0)
		{
			return Seat >= 6 ? Make(Gloves|Weapon|Amulet,E::Extra,3,E::Mana,-20,TEXT("strikes three more times and costs 20% less."))
				: Make(Helmet|Offhand|Weapon|Rings,E::Extra,2,E::Cooldown,-12,TEXT("adds two strikes and recovers 12% sooner."));
		}
		if (T.Base.Radius > 0.f && (Kind + Seat)%2)
		{
			return Make(Chest|Rings|Gloves,E::Radius,34,E::Damage,26,TEXT("gains 34% radius and 26% damage."));
		}
		return Make(Weapon|Boots|Amulet|Rings,E::Mana,-33,E::Damage,30,TEXT("costs 33% less and deals 30% more damage."));
	}

	static TConstArrayView<FEffect> Relics()
	{
		static const TArray<FEffect> All = []()
		{
			TArray<FEffect> Data;
			Data.Reserve(GloamReach::Techniques().Num());
			for (const auto& T : GloamReach::Techniques()) { Data.Add(RelicOf(T)); }
			return Data;
		}();
		return All;
	}

	void Add(TArray<FPowerRow>& Rows)
	{
		for (const TConstArrayView<FEffect> Group : {Effects(),Relics()})
		for (const FEffect& Effect : Group)
		{
			FPowerRow& Row = Rows[GloamIndex(Effect.Power)];
			Row.Power = Effect.Power;
			Row.Slots = Effect.Slots;
			Row.ClassMask = ClassBit(GloamRules::Spell(Effect.Spell).HeroClass);
			Row.Name = Effect.Name;
			Row.Blurb = Effect.Description;
		}
	}

	S Skill(P Power)
	{
		const int32 At = GloamIndex(Power) - GloamReach::FirstPower;
		if (At >= 0 && At < GloamReach::Width * GloamReach::Total) { return Relics()[At].Spell; }
		const int32 I = GloamIndex(Power) - GloamIndex(P::SaltPrism);
		return I >= 0 && I < Size ? Effects()[I].Spell : S::None;
	}

	P PowerFor(S Spell)
	{
		if (GloamReach::Is(Spell)) { return GloamReach::Relic(Spell); }
		const int32 I = GloamIndex(Spell) - GloamIndex(S::SaltNeedle);
		return I >= 0 && I < Size ? Effects()[I].Power : P::None;
	}

	void Shape(const FGloamHeroSave& Hero, S Which, FGloamSpellNumbers& N)
	{
		const int32 I = GloamIndex(Which) - GloamIndex(S::SaltNeedle);
		if (!GloamReach::Is(Which) && (I < 0 || I >= Size)) { return; }
		const FEffect& Row = GloamReach::Is(Which) ? Relics()[GloamReach::Index(Which)] : Effects()[I];
		const float Share = GloamCraft::PowerShare(Hero,Row.Power);
		if (Share <= 0.f) { return; }
		const auto Change = [&N,Share](E Type, int32 Amount)
		{
			const float By = FMath::Max(0.3f,1.f + 0.01f * Share * Amount);
			switch (Type)
			{
			case E::Extra:    N.Count += GloamCraft::HowMany(Amount,Share); break;
			case E::Damage:   N.Damage *= By; break;
			case E::Mana:     N.Mana *= By; break;
			case E::Range:    N.Range *= By; break;
			case E::Radius:   N.Radius *= By; break;
			case E::Seconds:  N.Seconds *= By; break;
			case E::Cooldown: N.Cooldown *= By; break;
			default: break;
			}
		};
		Change(Row.First,Row.Amount);
		Change(Row.Second,Row.More);
	}
}

#undef LOCTEXT_NAMESPACE
