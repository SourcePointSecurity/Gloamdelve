// The bag of parts: what each is called, who leaves it, and how much of it there is. See GloamParts.h.
#include "GloamParts.h"

#include "GloamRules.h"

#define LOCTEXT_NAMESPACE "GloamParts"

namespace GloamPartsLocal
{
	struct FPartRow
	{
		EGloamPart Part;
		GloamParts::EGroup Group;
		EGloamBiome Biome;                          // Count unless it is a region's
		const TCHAR* StandIn;
		FLinearColor Colour;
	};

	const FPartRow PartRows[] =
	{
		{ EGloamPart::HallBrass,      GloamParts::EGroup::Region, EGloamBiome::DrownedHalls, TEXT("SM_BitMetal"),    FLinearColor(1.00f, 0.66f, 0.24f) },
		{ EGloamPart::KelpCord,       GloamParts::EGroup::Region, EGloamBiome::KelpGardens,  TEXT("SM_LootSatchel"), FLinearColor(0.34f, 0.80f, 0.24f) },
		{ EGloamPart::BoilerSlag,     GloamParts::EGroup::Region, EGloamBiome::BoilerDeeps,  TEXT("SM_BitStone"),    FLinearColor(1.00f, 0.36f, 0.10f) },
		{ EGloamPart::ReefSplinter,   GloamParts::EGroup::Region, EGloamBiome::GlassReef,    TEXT("SM_BitGlass"),    FLinearColor(0.36f, 0.90f, 1.00f) },
		{ EGloamPart::VaultSilver,    GloamParts::EGroup::Region, EGloamBiome::StarVault,    TEXT("SM_BitMetal"),    FLinearColor(0.74f, 0.80f, 1.00f) },
		{ EGloamPart::ArchiveVellum,  GloamParts::EGroup::Region, EGloamBiome::InkArchive,   TEXT("SM_BookPile"),    FLinearColor(0.95f, 0.82f, 0.56f) },
		{ EGloamPart::PumpFrost,      GloamParts::EGroup::Region, EGloamBiome::FrostedPumps, TEXT("SM_BitGlass"),    FLinearColor(0.70f, 0.94f, 1.00f) },
		{ EGloamPart::ShellPlate,     GloamParts::EGroup::Foe,    EGloamBiome::Count,        TEXT("SM_BitPot"),      FLinearColor(0.96f, 0.62f, 0.50f) },
		{ EGloamPart::EelNerve,       GloamParts::EGroup::Foe,    EGloamBiome::Count,        TEXT("SM_LootFilings"), FLinearColor(0.42f, 0.62f, 1.00f) },
		{ EGloamPart::MothWax,        GloamParts::EGroup::Foe,    EGloamBiome::Count,        TEXT("SM_LootFilings"), FLinearColor(1.00f, 0.84f, 0.44f) },
		{ EGloamPart::Quill,          GloamParts::EGroup::Foe,    EGloamBiome::Count,        TEXT("SM_BitGlass"),    FLinearColor(0.88f, 0.90f, 0.84f) },
		{ EGloamPart::BoarTusk,       GloamParts::EGroup::Foe,    EGloamBiome::Count,        TEXT("SM_BitStone"),    FLinearColor(0.96f, 0.86f, 0.66f) },
		{ EGloamPart::ToothedWheel,   GloamParts::EGroup::Foe,    EGloamBiome::Count,        TEXT("SM_BitMetal"),    FLinearColor(0.92f, 0.56f, 0.26f) },
		{ EGloamPart::MeridianEye,    GloamParts::EGroup::Boss,   EGloamBiome::Count,        TEXT("SM_LootLens"),    FLinearColor(1.00f, 0.74f, 0.30f) },
		{ EGloamPart::BloomHeart,     GloamParts::EGroup::Boss,   EGloamBiome::Count,        TEXT("SM_LootLens"),    FLinearColor(0.28f, 1.00f, 0.62f) },
		{ EGloamPart::LampwrightsKey, GloamParts::EGroup::Boss,   EGloamBiome::Count,        TEXT("SM_LootLens"),    FLinearColor(1.00f, 0.52f, 0.18f) },
		{ EGloamPart::NacrePearl,     GloamParts::EGroup::Boss,   EGloamBiome::Count,        TEXT("SM_LootLens"),    FLinearColor(0.96f, 0.80f, 0.96f) },
		{ EGloamPart::EbbsBaton,      GloamParts::EGroup::Boss,   EGloamBiome::Count,        TEXT("SM_LootLens"),    FLinearColor(0.56f, 0.52f, 1.00f) },
		{ EGloamPart::OrphanValve,    GloamParts::EGroup::Boss,   EGloamBiome::Count,        TEXT("SM_LootLens"),    FLinearColor(1.00f, 0.34f, 0.20f) },
		{ EGloamPart::TownSpring,     GloamParts::EGroup::Region, EGloamBiome::Town,         TEXT("SM_BitMetal"),    FLinearColor(0.94f, 0.42f, 0.30f) },
		{ EGloamPart::SleeperPearl,   GloamParts::EGroup::Region, EGloamBiome::Maw,          TEXT("SM_BitPot"),      FLinearColor(1.00f, 0.70f, 0.84f) },
		{ EGloamPart::StairSalt,      GloamParts::EGroup::Region, EGloamBiome::Salt,         TEXT("SM_BitStone"),    FLinearColor(0.94f, 0.96f, 1.00f) },
		{ EGloamPart::Heartroot,      GloamParts::EGroup::Region, EGloamBiome::Rootwell,     TEXT("SM_LootSatchel"), FLinearColor(0.78f, 0.50f, 0.26f) },
		{ EGloamPart::KilnAnchor, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.f, 0.39f, 0.16f) },
		{ EGloamPart::WidowSpur, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.65f, 0.92f, 0.24f) },
		{ EGloamPart::OarBlade, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.46f, 0.88f, 1.f) },
		{ EGloamPart::BrokersWeight, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.f, 0.75f, 0.24f) },
		{ EGloamPart::SaintsKnuckle, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.f, 0.67f, 0.7f) },
		{ EGloamPart::CopperSpool, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.32f, 0.71f, 1.f) },
		{ EGloamPart::FrozenQuill, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.85f, 0.91f, 1.f) },
		{ EGloamPart::RoyalSting, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.f, 0.56f, 0.18f) },
		{ EGloamPart::StarShackle, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.62f, 0.45f, 1.f) },
		{ EGloamPart::BogFlame, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.38f, 0.96f, 0.62f) },
		{ EGloamPart::IvoryCrown, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.f, 0.85f, 0.51f) },
		{ EGloamPart::SilverTongue, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.64f, 0.89f, 1.f) },
		{ EGloamPart::HeronSpine, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.62f, 0.98f, 1.f) },
		{ EGloamPart::BlackKeel, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.97f, 0.49f, 0.22f) },
		{ EGloamPart::BlackSun, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.94f, 0.72f, 0.31f) },
		{ EGloamPart::LivingPrism, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.48f, 0.87f, 0.95f) },
		{ EGloamPart::SableFang, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.35f, 0.94f, 0.74f) },
		{ EGloamPart::OpalHeart, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.00f, 0.64f, 0.79f) },
		{ EGloamPart::StormPinion, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.42f, 0.85f, 1.00f) },
		{ EGloamPart::ChlorophyllGear, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.67f, 0.91f, 0.19f) },
		{ EGloamPart::FrostCenser, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.53f, 0.87f, 1.00f) },
		{ EGloamPart::RegaliaPearl, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.00f, 0.77f, 0.38f) },
		{ EGloamPart::DivingBell, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.18f, 0.89f, 0.94f) },
		{ EGloamPart::CrownAntler, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.69f, 0.94f, 0.35f) },
		{ EGloamPart::IronScale, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.00f, 0.44f, 0.18f) },
		{ EGloamPart::ShardPincer, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.73f, 0.98f, 0.43f) },
		{ EGloamPart::PhaseBlade, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.76f, 0.51f, 1.00f) },
		{ EGloamPart::ScriptStone, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.86f, 0.71f, 0.46f) },
		{ EGloamPart::IceValve, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.72f, 0.95f, 1.00f) },
		{ EGloamPart::SaltRuby, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.97f, 0.57f, 0.42f) },
		{ EGloamPart::OrchidEye, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.96f, 0.44f, 0.69f) },
		{ EGloamPart::JurySeal, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.37f, 0.64f, 1.00f) },
		{ EGloamPart::AbbeyGong, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.99f, 0.69f, 0.25f) },
		{ EGloamPart::BurntGrain, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.00f, 0.55f, 0.19f) },
		{ EGloamPart::PortersKey, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.83f, 0.55f, 1.00f) },
		{ EGloamPart::SilkJaw, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.25f, 0.88f, 1.00f) },
		{ EGloamPart::RoyalComb, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.99f, 0.73f, 0.21f) },
		{ EGloamPart::MarshCandle, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.41f, 0.96f, 0.64f) },
		{ EGloamPart::TuskKnife, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.98f, 0.84f, 0.49f) },
		{ EGloamPart::CrownJewel, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.00f, 0.81f, 0.39f) },
		{ EGloamPart::BaleenCrown, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.29f, 0.85f, 0.87f) },
		{ EGloamPart::GreenPenny, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.66f, 0.87f, 0.41f) },
		{ EGloamPart::SilverOar, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.66f, 0.58f, 1.00f) },
		{ EGloamPart::PorcelainHorn, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.97f, 0.44f, 0.22f) },
		{ EGloamPart::PoppyPistil, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.91f, 0.33f, 0.51f) },
		{ EGloamPart::NorthFoil, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.43f, 0.73f, 0.98f) },
		{ EGloamPart::VelvetAntenna, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.96f, 0.76f, 0.60f) },
		{ EGloamPart::VotiveHalo, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.98f, 0.84f, 0.54f) },
		{ EGloamPart::CraneHook, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.87f, 0.57f, 0.29f) },
		{ EGloamPart::DynamoFin, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.33f, 0.92f, 0.87f) },
		{ EGloamPart::LilyTongue, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.42f, 0.87f, 0.50f) },
		{ EGloamPart::NoonFang, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.00f, 0.82f, 0.40f) },
		{ EGloamPart::MarbleChisel, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.49f, 0.87f, 0.85f) },
		{ EGloamPart::BasaltPlume, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.76f, 0.87f, 0.98f) },
		{ EGloamPart::SulfurGland, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.96f, 0.67f, 0.27f) },
		{ EGloamPart::SpiralCone, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.66f, 0.78f, 0.33f) },
		{ EGloamPart::RubySpine, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.98f, 0.40f, 0.55f) },
		{ EGloamPart::FoldedFlag, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.00f, 0.82f, 0.60f) },
		{ EGloamPart::BrimmingJar, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.82f, 0.60f, 0.42f) },
		{ EGloamPart::GlassAnvil, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.97f, 0.54f, 0.26f) },
		{ EGloamPart::WhalersBarb, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.78f, 0.65f, 0.46f) },
		{ EGloamPart::SailSpindle, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.59f, 0.89f, 0.96f) },
		{ EGloamPart::UrchinSceptre, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.64f, 0.92f, 0.43f) },
		{ EGloamPart::AmberWing, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.00f, 0.68f, 0.22f) },
		{ EGloamPart::ChalkHorn, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.95f, 0.84f, 0.75f) },
		{ EGloamPart::EclipseLens, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.58f, 0.42f, 0.83f) },
		{ EGloamPart::PumiceCore, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.84f, 0.57f, 0.44f) },
		{ EGloamPart::IndigoBobbin, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.51f, 0.44f, 0.92f) },
		{ EGloamPart::ReedSabre, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.72f, 0.85f, 0.60f) },
		{ EGloamPart::FrostProw, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.51f, 0.84f, 0.98f) },
		{ EGloamPart::SingingConch, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.89f, 0.68f, 0.92f) },
		{ EGloamPart::SawtoothCrown, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.88f, 0.72f, 0.67f) },
		{ EGloamPart::OysterLatch, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.71f, 0.94f, 0.87f) },
		{ EGloamPart::AntlerRod, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.49f, 0.73f, 0.96f) },
		{ EGloamPart::CometShard, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.25f, 0.89f, 0.59f) },
		{ EGloamPart::WorldLink, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.63f, 0.42f, 0.90f) },
		{ EGloamPart::SootCollar, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.91f, 0.49f, 0.23f) },
		{ EGloamPart::ThornVeil, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.85f, 0.67f, 0.57f) },
		{ EGloamPart::BoneWhistle, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.55f, 0.48f, 0.73f) },
		{ EGloamPart::PrisonLens, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.98f, 0.84f, 0.55f) },
		{ EGloamPart::SailNeedle, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.91f, 0.77f, 0.60f) },
		{ EGloamPart::SunkenDiadem, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.65f, 0.84f, 0.96f) },
		{ EGloamPart::BaleenSextant, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.51f, 0.83f, 0.93f) },
		{ EGloamPart::WestNeedle, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.44f, 0.55f, 0.92f) },
		{ EGloamPart::SpiralTusk, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.79f, 0.95f, 1.00f) },
		{ EGloamPart::AstralEgg, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.00f, 0.80f, 0.46f) },
		{ EGloamPart::StoneKatana, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(0.85f, 0.57f, 0.55f) },
		{ EGloamPart::LostSun, GloamParts::EGroup::Boss, EGloamBiome::Count, TEXT("SM_LootLens"), FLinearColor(1.00f, 0.89f, 0.60f) },
		{ EGloamPart::MayorsChain,    GloamParts::EGroup::Boss,   EGloamBiome::Count,        TEXT("SM_LootLens"),    FLinearColor(1.00f, 0.80f, 0.42f) },
		{ EGloamPart::ClosedEye,      GloamParts::EGroup::Boss,   EGloamBiome::Count,        TEXT("SM_LootLens"),    FLinearColor(0.80f, 0.74f, 1.00f) },
		{ EGloamPart::QuayCinder,     GloamParts::EGroup::Region, EGloamBiome::AshQuay,      TEXT("SM_BitStone"), FLinearColor(1.00f, 0.24f, 0.05f) },
		{ EGloamPart::CourtOpal,      GloamParts::EGroup::Region, EGloamBiome::PearlCourt,   TEXT("SM_BitGlass"), FLinearColor(1.00f, 0.53f, 0.84f) },
		{ EGloamPart::ThornSeed,      GloamParts::EGroup::Region, EGloamBiome::BlackOrchard, TEXT("SM_LootSatchel"), FLinearColor(0.55f, 1.00f, 0.13f) },
		{ EGloamPart::FerryFare,      GloamParts::EGroup::Region, EGloamBiome::WhiteFerry,   TEXT("SM_BitMetal"), FLinearColor(0.23f, 1.00f, 0.91f) },
		{ EGloamPart::AbbeyClapper,   GloamParts::EGroup::Region, EGloamBiome::BrassAbbey,   TEXT("SM_BitMetal"), FLinearColor(1.00f, 0.65f, 0.13f) },
		{ EGloamPart::MoonCoin,       GloamParts::EGroup::Region, EGloamBiome::MoonMarket,   TEXT("SM_BitMetal"), FLinearColor(0.99f, 0.27f, 0.81f) },
		{ EGloamPart::GraveCoral,     GloamParts::EGroup::Region, EGloamBiome::CoralGrave,   TEXT("SM_BitPot"), FLinearColor(1.00f, 0.34f, 0.29f) },
		{ EGloamPart::StormSilk,      GloamParts::EGroup::Region, EGloamBiome::StormLoom,    TEXT("SM_LootSatchel"), FLinearColor(0.19f, 0.53f, 1.00f) },
		{ EGloamPart::WhiteLeaf,      GloamParts::EGroup::Region, EGloamBiome::PaleLibrary,  TEXT("SM_BookPile"), FLinearColor(0.44f, 0.73f, 1.00f) },
		{ EGloamPart::RoyalWax,       GloamParts::EGroup::Region, EGloamBiome::Hive,         TEXT("SM_BitPot"), FLinearColor(1.00f, 0.62f, 0.09f) },
		{ EGloamPart::StarChain,      GloamParts::EGroup::Region, EGloamBiome::StarPrison,   TEXT("SM_BitMetal"), FLinearColor(0.54f, 0.31f, 1.00f) },
		{ EGloamPart::MillChar,       GloamParts::EGroup::Region, EGloamBiome::EmberMill,    TEXT("SM_BitWood"), FLinearColor(1.00f, 0.19f, 0.05f) },
		{ EGloamPart::FenReed,        GloamParts::EGroup::Region, EGloamBiome::LanternFen,   TEXT("SM_LootSatchel"), FLinearColor(0.49f, 0.96f, 0.15f) },
		{ EGloamPart::GiantRib,       GloamParts::EGroup::Region, EGloamBiome::BoneFlats,    TEXT("SM_BitPot"), FLinearColor(1.00f, 0.72f, 0.37f) },
		{ EGloamPart::EchoStone,      GloamParts::EGroup::Region, EGloamBiome::EchoWells,    TEXT("SM_BitStone"), FLinearColor(0.19f, 0.74f, 0.84f) },
		{ EGloamPart::NeedleIce,      GloamParts::EGroup::Region, EGloamBiome::NeedleSea,    TEXT("SM_BitGlass"), FLinearColor(0.40f, 0.90f, 1.00f) },
		{ EGloamPart::BlackPitch,     GloamParts::EGroup::Region, EGloamBiome::TarWharf,     TEXT("SM_BitStone"), FLinearColor(1.00f, 0.33f, 0.09f) },
		{ EGloamPart::HourHand,       GloamParts::EGroup::Region, EGloamBiome::TideClock,    TEXT("SM_BitMetal"), FLinearColor(1.00f, 0.82f, 0.23f) },
		{ EGloamPart::DawnGlass,      GloamParts::EGroup::Region, EGloamBiome::LastLight,    TEXT("SM_BitGlass"), FLinearColor(0.12f, 1.00f, 0.69f) },
		{ EGloamPart::DeltaInk,       GloamParts::EGroup::Region, EGloamBiome::SableDelta,   TEXT("SM_BitPot"), FLinearColor(0.61f, 0.17f, 0.55f) },
		{ EGloamPart::MineOpal,       GloamParts::EGroup::Region, EGloamBiome::OpalMine,     TEXT("SM_BitGlass"), FLinearColor(0.79f, 0.45f, 1.00f) },
		{ EGloamPart::CrowQuill,      GloamParts::EGroup::Region, EGloamBiome::CrowsNest,    TEXT("SM_BitWood"), FLinearColor(0.24f, 0.65f, 1.00f) },
		{ EGloamPart::MossCog,        GloamParts::EGroup::Region, EGloamBiome::VerdantEngine,TEXT("SM_BitMetal"), FLinearColor(0.58f, 0.95f, 0.15f) },
		{ EGloamPart::RimeIncense,    GloamParts::EGroup::Region, EGloamBiome::RimeTemple,   TEXT("SM_BitPot"), FLinearColor(0.41f, 0.86f, 0.97f) },
		{ EGloamPart::ThroneLace,     GloamParts::EGroup::Region, EGloamBiome::SunkenThrone, TEXT("SM_BitGlass"), FLinearColor(1.00f, 0.75f, 0.22f) },
		{ EGloamPart::BaleenComb, GloamParts::EGroup::Region, EGloamBiome::WhaleRoad, TEXT("SM_BitPot"), FLinearColor(0.27f, 0.84f, 1.00f) },
		{ EGloamPart::ReedCopper, GloamParts::EGroup::Region, EGloamBiome::CopperMarsh, TEXT("SM_BitMetal"), FLinearColor(0.36f, 1.00f, 0.91f) },
		{ EGloamPart::GlassKeel, GloamParts::EGroup::Region, EGloamBiome::MirrorDock, TEXT("SM_BitGlass"), FLinearColor(0.64f, 0.88f, 1.00f) },
		{ EGloamPart::FireGlaze, GloamParts::EGroup::Region, EGloamBiome::KilnBay, TEXT("SM_BitPot"), FLinearColor(1.00f, 0.34f, 0.09f) },
		{ EGloamPart::ScarletPollen, GloamParts::EGroup::Region, EGloamBiome::PoppyBanks, TEXT("SM_BitWood"), FLinearColor(1.00f, 0.18f, 0.23f) },
		{ EGloamPart::LodestoneNeedle, GloamParts::EGroup::Region, EGloamBiome::CompassCourt, TEXT("SM_BitMetal"), FLinearColor(1.00f, 0.68f, 0.21f) },
		{ EGloamPart::SilkBell, GloamParts::EGroup::Region, EGloamBiome::MothBelfry, TEXT("SM_BitWood"), FLinearColor(0.84f, 0.43f, 1.00f) },
		{ EGloamPart::PrayerWick, GloamParts::EGroup::Region, EGloamBiome::CandleDrift, TEXT("SM_BitPot"), FLinearColor(1.00f, 0.68f, 0.20f) },
		{ EGloamPart::DockHook, GloamParts::EGroup::Region, EGloamBiome::JettyNine, TEXT("SM_BitMetal"), FLinearColor(0.91f, 0.53f, 0.14f) },
		{ EGloamPart::EelFilament, GloamParts::EGroup::Region, EGloamBiome::EelRun, TEXT("SM_BitMetal"), FLinearColor(0.07f, 0.95f, 0.90f) },
		{ EGloamPart::LilyPearl, GloamParts::EGroup::Region, EGloamBiome::LilySteps, TEXT("SM_BitGlass"), FLinearColor(0.92f, 0.38f, 0.82f) },
		{ EGloamPart::ShadowHand, GloamParts::EGroup::Region, EGloamBiome::Sundial, TEXT("SM_BitMetal"), FLinearColor(1.00f, 0.80f, 0.35f) },
		{ EGloamPart::FoamStone, GloamParts::EGroup::Region, EGloamBiome::MarbleBaths, TEXT("SM_BitStone"), FLinearColor(0.30f, 0.88f, 1.00f) },
		{ EGloamPart::GullBead, GloamParts::EGroup::Region, EGloamBiome::GullRookery, TEXT("SM_BitWood"), FLinearColor(1.00f, 0.86f, 0.49f) },
		{ EGloamPart::SulphurBloom, GloamParts::EGroup::Region, EGloamBiome::Fumarole, TEXT("SM_BitStone"), FLinearColor(0.79f, 0.96f, 0.13f) },
		{ EGloamPart::SpindleBark, GloamParts::EGroup::Region, EGloamBiome::SpindleWood, TEXT("SM_BitWood"), FLinearColor(0.50f, 1.00f, 0.23f) },
		{ EGloamPart::RubySplinter, GloamParts::EGroup::Region, EGloamBiome::RubyFissure, TEXT("SM_BitGlass"), FLinearColor(1.00f, 0.15f, 0.30f) },
		{ EGloamPart::FoldedSail, GloamParts::EGroup::Region, EGloamBiome::PaperFleet, TEXT("SM_BitWood"), FLinearColor(1.00f, 0.75f, 0.51f) },
		{ EGloamPart::CisternChain, GloamParts::EGroup::Region, EGloamBiome::Cistern, TEXT("SM_BitMetal"), FLinearColor(0.25f, 0.51f, 1.00f) },
		{ EGloamPart::CoralGlass, GloamParts::EGroup::Region, EGloamBiome::CoralKilns, TEXT("SM_BitGlass"), FLinearColor(1.00f, 0.29f, 0.20f) },
		{ EGloamPart::TornBarb, GloamParts::EGroup::Region, EGloamBiome::ReefHunt, TEXT("SM_BitMetal"), FLinearColor(0.87f, 0.56f, 0.24f) },
		{ EGloamPart::FurlingPin, GloamParts::EGroup::Region, EGloamBiome::WindFarm, TEXT("SM_BitMetal"), FLinearColor(0.96f, 0.93f, 0.41f) },
		{ EGloamPart::HollowSpine, GloamParts::EGroup::Region, EGloamBiome::UrchinBed, TEXT("SM_BitStone"), FLinearColor(0.62f, 0.25f, 1.00f) },
		{ EGloamPart::ResinDrop, GloamParts::EGroup::Region, EGloamBiome::AmberWake, TEXT("SM_BitGlass"), FLinearColor(1.00f, 0.52f, 0.06f) },
		{ EGloamPart::ChalkFossil, GloamParts::EGroup::Region, EGloamBiome::ChalkMaze, TEXT("SM_BitStone"), FLinearColor(0.89f, 0.86f, 0.66f) },
		{ EGloamPart::EclipseRing, GloamParts::EGroup::Region, EGloamBiome::MoonPool, TEXT("SM_BitMetal"), FLinearColor(0.63f, 0.86f, 1.00f) },
		{ EGloamPart::FloatStone, GloamParts::EGroup::Region, EGloamBiome::PumiceReach, TEXT("SM_BitStone"), FLinearColor(0.57f, 0.50f, 1.00f) },
		{ EGloamPart::IndigoPearl, GloamParts::EGroup::Region, EGloamBiome::DyeWorks, TEXT("SM_BitPot"), FLinearColor(0.23f, 0.33f, 1.00f) },
		{ EGloamPart::SteelGrass, GloamParts::EGroup::Region, EGloamBiome::SwordGarden, TEXT("SM_BitMetal"), FLinearColor(0.53f, 0.95f, 0.48f) },
		{ EGloamPart::FrostRivet, GloamParts::EGroup::Region, EGloamBiome::Icebreaker, TEXT("SM_BitMetal"), FLinearColor(0.39f, 0.75f, 1.00f) },
		{ EGloamPart::ShellTrumpet, GloamParts::EGroup::Region, EGloamBiome::ConchHall, TEXT("SM_BitPot"), FLinearColor(0.99f, 0.50f, 0.59f) },
		{ EGloamPart::SerratedTooth, GloamParts::EGroup::Region, EGloamBiome::SharkTeeth, TEXT("SM_BitStone"), FLinearColor(0.92f, 0.34f, 0.30f) },
		{ EGloamPart::OysterLock, GloamParts::EGroup::Region, EGloamBiome::OysterBanks, TEXT("SM_BitMetal"), FLinearColor(0.97f, 0.63f, 0.88f) },
		{ EGloamPart::StormWire, GloamParts::EGroup::Region, EGloamBiome::ThunderHead, TEXT("SM_BitMetal"), FLinearColor(0.60f, 0.48f, 1.00f) },
		{ EGloamPart::CometTail, GloamParts::EGroup::Region, EGloamBiome::GlassComet, TEXT("SM_BitGlass"), FLinearColor(0.25f, 1.00f, 0.62f) },
		{ EGloamPart::AnchorSeal, GloamParts::EGroup::Region, EGloamBiome::WorldAnchor, TEXT("SM_BitMetal"), FLinearColor(1.00f, 0.56f, 0.16f) },
	};
	static_assert(UE_ARRAY_COUNT(PartRows) == static_cast<int32>(EGloamPart::Count) - 1, "one row for every part");

	const FPartRow* RowFor(EGloamPart Part)
	{
		for (const FPartRow& Row : PartRows) { if (Row.Part == Part) { return &Row; } }
		return nullptr;
	}

	FString EnumName(EGloamPart Part) { return StaticEnum<EGloamPart>()->GetNameStringByValue(static_cast<int64>(Part)); }
}

FText GloamParts::Name(EGloamPart Part)
{
	switch (Part)
	{
	case EGloamPart::HallBrass:      return LOCTEXT("HallBrass", "Hall Brass");
	case EGloamPart::KelpCord:       return LOCTEXT("KelpCord", "Kelp Cord");
	case EGloamPart::BoilerSlag:     return LOCTEXT("BoilerSlag", "Boiler Slag");
	case EGloamPart::ReefSplinter:   return LOCTEXT("ReefSplinter", "Reef Splinter");
	case EGloamPart::VaultSilver:    return LOCTEXT("VaultSilver", "Vault Silver");
	case EGloamPart::ArchiveVellum:  return LOCTEXT("ArchiveVellum", "Archive Vellum");
	case EGloamPart::PumpFrost:      return LOCTEXT("PumpFrost", "Pump Frost");
	case EGloamPart::ShellPlate:     return LOCTEXT("ShellPlate", "Shell Plate");
	case EGloamPart::EelNerve:       return LOCTEXT("EelNerve", "Eel Nerve");
	case EGloamPart::MothWax:        return LOCTEXT("MothWax", "Moth Wax");
	case EGloamPart::Quill:          return LOCTEXT("Quill", "Quill");
	case EGloamPart::BoarTusk:       return LOCTEXT("BoarTusk", "Boar Tusk");
	case EGloamPart::ToothedWheel:   return LOCTEXT("ToothedWheel", "Toothed Wheel");
	case EGloamPart::MeridianEye:    return LOCTEXT("MeridianEye", "Meridian Eye");
	case EGloamPart::BloomHeart:     return LOCTEXT("BloomHeart", "Bloom Heart");
	case EGloamPart::LampwrightsKey: return LOCTEXT("LampwrightsKey", "Lampwright's Key");
	case EGloamPart::NacrePearl:     return LOCTEXT("NacrePearl", "Nacre Pearl");
	case EGloamPart::EbbsBaton:      return LOCTEXT("EbbsBaton", "Ebb's Baton");
	case EGloamPart::OrphanValve:    return LOCTEXT("OrphanValve", "Orphan Valve");
	case EGloamPart::TownSpring:     return LOCTEXT("TownSpring", "Town Spring");
	case EGloamPart::SleeperPearl:   return LOCTEXT("SleeperPearl", "Sleeper Pearl");
	case EGloamPart::StairSalt:      return LOCTEXT("StairSalt", "Stair Salt");
	case EGloamPart::Heartroot:      return LOCTEXT("Heartroot", "Heartroot");
	case EGloamPart::KilnAnchor: return LOCTEXT("KilnAnchor", "Kiln Anchor");
	case EGloamPart::WidowSpur: return LOCTEXT("WidowSpur", "Widow's Spur");
	case EGloamPart::OarBlade: return LOCTEXT("OarBlade", "Frosted Oar Blade");
	case EGloamPart::BrokersWeight: return LOCTEXT("BrokersWeight", "Broker's Weight");
	case EGloamPart::SaintsKnuckle: return LOCTEXT("SaintsKnuckle", "Saint's Knuckle");
	case EGloamPart::CopperSpool: return LOCTEXT("CopperSpool", "Mother's Spool");
	case EGloamPart::FrozenQuill: return LOCTEXT("FrozenQuill", "Frozen Quill");
	case EGloamPart::RoyalSting: return LOCTEXT("RoyalSting", "Royal Sting");
	case EGloamPart::StarShackle: return LOCTEXT("StarShackle", "Star Shackle");
	case EGloamPart::BogFlame: return LOCTEXT("BogFlame", "Captive Flame");
	case EGloamPart::IvoryCrown: return LOCTEXT("IvoryCrown", "Ivory Crown");
	case EGloamPart::SilverTongue: return LOCTEXT("SilverTongue", "Silver Tongue");
	case EGloamPart::HeronSpine: return LOCTEXT("HeronSpine", "Heron's Spine");
	case EGloamPart::BlackKeel: return LOCTEXT("BlackKeel", "Black Keel");
	case EGloamPart::BlackSun: return LOCTEXT("BlackSun", "Black Sun");
	case EGloamPart::LivingPrism: return LOCTEXT("LivingPrism", "Living Prism");
	case EGloamPart::SableFang: return LOCTEXT("SableFang", "Sable Fang");
	case EGloamPart::OpalHeart: return LOCTEXT("OpalHeart", "Opal Heart");
	case EGloamPart::StormPinion: return LOCTEXT("StormPinion", "Storm Pinion");
	case EGloamPart::ChlorophyllGear: return LOCTEXT("ChlorophyllGear", "Chlorophyll Gear");
	case EGloamPart::FrostCenser: return LOCTEXT("FrostCenser", "Frost Censer");
	case EGloamPart::RegaliaPearl: return LOCTEXT("RegaliaPearl", "Regalia Pearl");
	case EGloamPart::DivingBell: return LOCTEXT("DivingBell", "Diving Bell");
	case EGloamPart::CrownAntler: return LOCTEXT("CrownAntler", "Crown Antler");
	case EGloamPart::IronScale: return LOCTEXT("IronScale", "Iron Scale");
	case EGloamPart::ShardPincer: return LOCTEXT("ShardPincer", "Shard Pincer");
	case EGloamPart::PhaseBlade: return LOCTEXT("PhaseBlade", "Phase Blade");
	case EGloamPart::ScriptStone: return LOCTEXT("ScriptStone", "Script Stone");
	case EGloamPart::IceValve: return LOCTEXT("IceValve", "Ice Valve");
	case EGloamPart::SaltRuby: return LOCTEXT("SaltRuby", "Salt Ruby");
	case EGloamPart::OrchidEye: return LOCTEXT("OrchidEye", "Orchid Eye");
	case EGloamPart::JurySeal: return LOCTEXT("JurySeal", "Jury Seal");
	case EGloamPart::AbbeyGong: return LOCTEXT("AbbeyGong", "Abbey Gong");
	case EGloamPart::BurntGrain: return LOCTEXT("BurntGrain", "Burnt Grain");
	case EGloamPart::PortersKey: return LOCTEXT("PortersKey", "Porters Key");
	case EGloamPart::SilkJaw: return LOCTEXT("SilkJaw", "Silk Jaw");
	case EGloamPart::RoyalComb: return LOCTEXT("RoyalComb", "Royal Comb");
	case EGloamPart::MarshCandle: return LOCTEXT("MarshCandle", "Marsh Candle");
	case EGloamPart::TuskKnife: return LOCTEXT("TuskKnife", "Tusk Knife");
	case EGloamPart::CrownJewel: return LOCTEXT("CrownJewel", "Crown Jewel");
	case EGloamPart::BaleenCrown: return LOCTEXT("BaleenCrown", "Baleen Crown");
	case EGloamPart::GreenPenny: return LOCTEXT("GreenPenny", "Green Penny");
	case EGloamPart::SilverOar: return LOCTEXT("SilverOar", "Silver Oar");
	case EGloamPart::PorcelainHorn: return LOCTEXT("PorcelainHorn", "Porcelain Horn");
	case EGloamPart::PoppyPistil: return LOCTEXT("PoppyPistil", "Poppy Pistil");
	case EGloamPart::NorthFoil: return LOCTEXT("NorthFoil", "North Foil");
	case EGloamPart::VelvetAntenna: return LOCTEXT("VelvetAntenna", "Velvet Antenna");
	case EGloamPart::VotiveHalo: return LOCTEXT("VotiveHalo", "Votive Halo");
	case EGloamPart::CraneHook: return LOCTEXT("CraneHook", "Crane Hook");
	case EGloamPart::DynamoFin: return LOCTEXT("DynamoFin", "Dynamo Fin");
	case EGloamPart::LilyTongue: return LOCTEXT("LilyTongue", "Lily Tongue");
	case EGloamPart::NoonFang: return LOCTEXT("NoonFang", "Noon Fang");
	case EGloamPart::MarbleChisel: return LOCTEXT("MarbleChisel", "Marble Chisel");
	case EGloamPart::BasaltPlume: return LOCTEXT("BasaltPlume", "Basalt Plume");
	case EGloamPart::SulfurGland: return LOCTEXT("SulfurGland", "Sulfur Gland");
	case EGloamPart::SpiralCone: return LOCTEXT("SpiralCone", "Spiral Cone");
	case EGloamPart::RubySpine: return LOCTEXT("RubySpine", "Ruby Spine");
	case EGloamPart::FoldedFlag: return LOCTEXT("FoldedFlag", "Folded Flag");
	case EGloamPart::BrimmingJar: return LOCTEXT("BrimmingJar", "Brimming Jar");
	case EGloamPart::GlassAnvil: return LOCTEXT("GlassAnvil", "Glass Anvil");
	case EGloamPart::WhalersBarb: return LOCTEXT("WhalersBarb", "Whalers Barb");
	case EGloamPart::SailSpindle: return LOCTEXT("SailSpindle", "Sail Spindle");
	case EGloamPart::UrchinSceptre: return LOCTEXT("UrchinSceptre", "Urchin Sceptre");
	case EGloamPart::AmberWing: return LOCTEXT("AmberWing", "Amber Wing");
	case EGloamPart::ChalkHorn: return LOCTEXT("ChalkHorn", "Chalk Horn");
	case EGloamPart::EclipseLens: return LOCTEXT("EclipseLens", "Eclipse Lens");
	case EGloamPart::PumiceCore: return LOCTEXT("PumiceCore", "Pumice Core");
	case EGloamPart::IndigoBobbin: return LOCTEXT("IndigoBobbin", "Indigo Bobbin");
	case EGloamPart::ReedSabre: return LOCTEXT("ReedSabre", "Reed Sabre");
	case EGloamPart::FrostProw: return LOCTEXT("FrostProw", "Frost Prow");
	case EGloamPart::SingingConch: return LOCTEXT("SingingConch", "Singing Conch");
	case EGloamPart::SawtoothCrown: return LOCTEXT("SawtoothCrown", "Sawtooth Crown");
	case EGloamPart::OysterLatch: return LOCTEXT("OysterLatch", "Oyster Latch");
	case EGloamPart::AntlerRod: return LOCTEXT("AntlerRod", "Antler Rod");
	case EGloamPart::CometShard: return LOCTEXT("CometShard", "Comet Shard");
	case EGloamPart::WorldLink: return LOCTEXT("WorldLink", "World Link");
	case EGloamPart::SootCollar: return LOCTEXT("SootCollar", "Soot Collar");
	case EGloamPart::ThornVeil: return LOCTEXT("ThornVeil", "Thorn Veil");
	case EGloamPart::BoneWhistle: return LOCTEXT("BoneWhistle", "Bone Whistle");
	case EGloamPart::PrisonLens: return LOCTEXT("PrisonLens", "Prison Lens");
	case EGloamPart::SailNeedle: return LOCTEXT("SailNeedle", "Sail Needle");
	case EGloamPart::SunkenDiadem: return LOCTEXT("SunkenDiadem", "Sunken Diadem");
	case EGloamPart::BaleenSextant: return LOCTEXT("BaleenSextant", "Baleen Sextant");
	case EGloamPart::WestNeedle: return LOCTEXT("WestNeedle", "West Needle");
	case EGloamPart::SpiralTusk: return LOCTEXT("SpiralTusk", "Spiral Tusk");
	case EGloamPart::AstralEgg: return LOCTEXT("AstralEgg", "Astral Egg");
	case EGloamPart::StoneKatana: return LOCTEXT("StoneKatana", "Stone Katana");
	case EGloamPart::LostSun: return LOCTEXT("LostSun", "Lost Sun");
	case EGloamPart::MayorsChain:    return LOCTEXT("MayorsChain", "Mayor's Chain");
	case EGloamPart::ClosedEye:      return LOCTEXT("ClosedEye", "Closed Eye");
	case EGloamPart::QuayCinder:     return LOCTEXT("QuayCinder", "Quay Cinder");
	case EGloamPart::CourtOpal:      return LOCTEXT("CourtOpal", "Court Opal");
	case EGloamPart::ThornSeed:      return LOCTEXT("ThornSeed", "Thorn Seed");
	case EGloamPart::FerryFare:      return LOCTEXT("FerryFare", "Ferry Fare");
	case EGloamPart::AbbeyClapper:   return LOCTEXT("AbbeyClapper", "Abbey Clapper");
	case EGloamPart::MoonCoin:       return LOCTEXT("MoonCoin", "Moon Coin");
	case EGloamPart::GraveCoral:     return LOCTEXT("GraveCoral", "Grave Coral");
	case EGloamPart::StormSilk:      return LOCTEXT("StormSilk", "Storm Silk");
	case EGloamPart::WhiteLeaf:      return LOCTEXT("WhiteLeaf", "White Leaf");
	case EGloamPart::RoyalWax:       return LOCTEXT("RoyalWax", "Royal Wax");
	case EGloamPart::StarChain:      return LOCTEXT("StarChain", "Star Chain");
	case EGloamPart::MillChar:       return LOCTEXT("MillChar", "Mill Char");
	case EGloamPart::FenReed:        return LOCTEXT("FenReed", "Fen Reed");
	case EGloamPart::GiantRib:       return LOCTEXT("GiantRib", "Giant's Rib");
	case EGloamPart::EchoStone:      return LOCTEXT("EchoStone", "Echo Stone");
	case EGloamPart::NeedleIce:      return LOCTEXT("NeedleIce", "Needle Ice");
	case EGloamPart::BlackPitch:     return LOCTEXT("BlackPitch", "Black Pitch");
	case EGloamPart::HourHand:       return LOCTEXT("HourHand", "Hour Hand");
	case EGloamPart::DawnGlass:      return LOCTEXT("DawnGlass", "Dawn Glass");
	case EGloamPart::DeltaInk:       return LOCTEXT("DeltaInk", "Delta Ink");
	case EGloamPart::MineOpal:       return LOCTEXT("MineOpal", "Fire Opal");
	case EGloamPart::CrowQuill:      return LOCTEXT("CrowQuill", "Crow Quill");
	case EGloamPart::MossCog:        return LOCTEXT("MossCog", "Moss Cog");
	case EGloamPart::RimeIncense:    return LOCTEXT("RimeIncense", "Rime Incense");
	case EGloamPart::ThroneLace:     return LOCTEXT("ThroneLace", "Throne Lace");
	case EGloamPart::BaleenComb: return LOCTEXT("BaleenComb", "Baleen Comb");
	case EGloamPart::ReedCopper: return LOCTEXT("ReedCopper", "Reed Copper");
	case EGloamPart::GlassKeel: return LOCTEXT("GlassKeel", "Glass Keel");
	case EGloamPart::FireGlaze: return LOCTEXT("FireGlaze", "Fire Glaze");
	case EGloamPart::ScarletPollen: return LOCTEXT("ScarletPollen", "Scarlet Pollen");
	case EGloamPart::LodestoneNeedle: return LOCTEXT("LodestoneNeedle", "Lodestone Needle");
	case EGloamPart::SilkBell: return LOCTEXT("SilkBell", "Silk Bell");
	case EGloamPart::PrayerWick: return LOCTEXT("PrayerWick", "Prayer Wick");
	case EGloamPart::DockHook: return LOCTEXT("DockHook", "Dock Hook");
	case EGloamPart::EelFilament: return LOCTEXT("EelFilament", "Eel Filament");
	case EGloamPart::LilyPearl: return LOCTEXT("LilyPearl", "Lily Pearl");
	case EGloamPart::ShadowHand: return LOCTEXT("ShadowHand", "Shadow Hand");
	case EGloamPart::FoamStone: return LOCTEXT("FoamStone", "Foam Stone");
	case EGloamPart::GullBead: return LOCTEXT("GullBead", "Gull Bead");
	case EGloamPart::SulphurBloom: return LOCTEXT("SulphurBloom", "Sulphur Bloom");
	case EGloamPart::SpindleBark: return LOCTEXT("SpindleBark", "Spindle Bark");
	case EGloamPart::RubySplinter: return LOCTEXT("RubySplinter", "Ruby Splinter");
	case EGloamPart::FoldedSail: return LOCTEXT("FoldedSail", "Folded Sail");
	case EGloamPart::CisternChain: return LOCTEXT("CisternChain", "Cistern Chain");
	case EGloamPart::CoralGlass: return LOCTEXT("CoralGlass", "Coral Glass");
	case EGloamPart::TornBarb: return LOCTEXT("TornBarb", "Torn Barb");
	case EGloamPart::FurlingPin: return LOCTEXT("FurlingPin", "Furling Pin");
	case EGloamPart::HollowSpine: return LOCTEXT("HollowSpine", "Hollow Spine");
	case EGloamPart::ResinDrop: return LOCTEXT("ResinDrop", "Resin Drop");
	case EGloamPart::ChalkFossil: return LOCTEXT("ChalkFossil", "Chalk Fossil");
	case EGloamPart::EclipseRing: return LOCTEXT("EclipseRing", "Eclipse Ring");
	case EGloamPart::FloatStone: return LOCTEXT("FloatStone", "Float Stone");
	case EGloamPart::IndigoPearl: return LOCTEXT("IndigoPearl", "Indigo Pearl");
	case EGloamPart::SteelGrass: return LOCTEXT("SteelGrass", "Steel Grass");
	case EGloamPart::FrostRivet: return LOCTEXT("FrostRivet", "Frost Rivet");
	case EGloamPart::ShellTrumpet: return LOCTEXT("ShellTrumpet", "Shell Trumpet");
	case EGloamPart::SerratedTooth: return LOCTEXT("SerratedTooth", "Serrated Tooth");
	case EGloamPart::OysterLock: return LOCTEXT("OysterLock", "Oyster Lock");
	case EGloamPart::StormWire: return LOCTEXT("StormWire", "Storm Wire");
	case EGloamPart::CometTail: return LOCTEXT("CometTail", "Comet Tail");
	case EGloamPart::AnchorSeal: return LOCTEXT("AnchorSeal", "Anchor Seal");
	default:                         return FText();
	}
}

FText GloamParts::Where(EGloamPart Part)
{
	switch (Part)
	{
	case EGloamPart::ShellPlate:     return LOCTEXT("FromShell", "Crabs, urchins, eelets and shutterbacks");
	case EGloamPart::EelNerve:       return LOCTEXT("FromEel", "Eels, jellies, rays and lampreys");
	case EGloamPart::MothWax:        return LOCTEXT("FromWax", "Moths, anglers, wick priests and wax dancers");
	case EGloamPart::Quill:          return LOCTEXT("FromQuill", "Herons, owls and dreamcalves");
	case EGloamPart::BoarTusk:       return LOCTEXT("FromTusk", "Boars and hounds");
	case EGloamPart::ToothedWheel:   return LOCTEXT("FromWheel", "Ushers, tenders, bailiffs and divers");
	case EGloamPart::MeridianEye:    return LOCTEXT("FromMeridian", "Old Meridian leaves it");
	case EGloamPart::BloomHeart:     return LOCTEXT("FromBloom", "The Underbloom leaves it");
	case EGloamPart::LampwrightsKey: return LOCTEXT("FromLampwright", "The Lampwright leaves it");
	case EGloamPart::NacrePearl:     return LOCTEXT("FromNacre", "Mother Nacre leaves it");
	case EGloamPart::EbbsBaton:      return LOCTEXT("FromEbb", "Choirmaster Ebb leaves it");
	case EGloamPart::OrphanValve:    return LOCTEXT("FromOrphan", "The Orphan Engine leaves it");
	case EGloamPart::KilnAnchor: return LOCTEXT("FromKilnCaptain", "The Kiln Captain leaves it");
	case EGloamPart::WidowSpur: return LOCTEXT("FromOrchardWidow", "The Orchard Widow leaves it");
	case EGloamPart::OarBlade: return LOCTEXT("FromFerrymanOfRime", "Ferryman of Rime leaves it");
	case EGloamPart::BrokersWeight: return LOCTEXT("FromMoonBroker", "The Moon Broker leaves it");
	case EGloamPart::SaintsKnuckle: return LOCTEXT("FromOssuarySaint", "The Ossuary Saint leaves it");
	case EGloamPart::CopperSpool: return LOCTEXT("FromWireMother", "Wire Mother leaves it");
	case EGloamPart::FrozenQuill: return LOCTEXT("FromPageTurner", "The Page Turner leaves it");
	case EGloamPart::RoyalSting: return LOCTEXT("FromCombRegent", "The Comb Regent leaves it");
	case EGloamPart::StarShackle: return LOCTEXT("FromChainStar", "The Chained Star leaves it");
	case EGloamPart::BogFlame: return LOCTEXT("FromMireBeacon", "The Mire Beacon leaves it");
	case EGloamPart::IvoryCrown: return LOCTEXT("FromRibKing", "The Rib King leaves it");
	case EGloamPart::SilverTongue: return LOCTEXT("FromWellSinger", "The Well Singer leaves it");
	case EGloamPart::HeronSpine: return LOCTEXT("FromShardHeron", "The Shard Heron leaves it");
	case EGloamPart::BlackKeel: return LOCTEXT("FromTarAdmiral", "The Tar Admiral leaves it");
	case EGloamPart::BlackSun: return LOCTEXT("FromEclipseTwin", "The Eclipse Twin leaves it");
	case EGloamPart::LivingPrism: return LOCTEXT("FromLastAurora", "The Last Aurora leaves it");
	case EGloamPart::SableFang: return LOCTEXT("FromSableMaw", "The Sable Maw leaves it");
	case EGloamPart::OpalHeart: return LOCTEXT("FromFacetWarden", "The Facet Warden leaves it");
	case EGloamPart::StormPinion: return LOCTEXT("FromGaleRook", "The Gale Rook leaves it");
	case EGloamPart::ChlorophyllGear: return LOCTEXT("FromRootGovernor", "The Root Governor leaves it");
	case EGloamPart::FrostCenser: return LOCTEXT("FromCenserBear", "The Censer Bear leaves it");
	case EGloamPart::RegaliaPearl: return LOCTEXT("FromTideEmpress", "The Tide Empress leaves it");
	case EGloamPart::DivingBell: return LOCTEXT("FromBellDiver", "The Bell Diver leaves it");
	case EGloamPart::CrownAntler: return LOCTEXT("FromTangleHart", "The Tangle Hart leaves it");
	case EGloamPart::IronScale: return LOCTEXT("FromPistonDrake", "The Piston Drake leaves it");
	case EGloamPart::ShardPincer: return LOCTEXT("FromGlassScorpion", "The Glass Scorpion leaves it");
	case EGloamPart::PhaseBlade: return LOCTEXT("FromMoonHarvester", "The Moon Harvester leaves it");
	case EGloamPart::ScriptStone: return LOCTEXT("FromBlackQuill", "The Black Quill leaves it");
	case EGloamPart::IceValve: return LOCTEXT("FromWhiteCrucible", "The White Crucible leaves it");
	case EGloamPart::SaltRuby: return LOCTEXT("FromSaltMatron", "The Salt Matron leaves it");
	case EGloamPart::OrchidEye: return LOCTEXT("FromOrchidHydra", "The Orchid Hydra leaves it");
	case EGloamPart::JurySeal: return LOCTEXT("FromSapphireJudge", "The Sapphire Judge leaves it");
	case EGloamPart::AbbeyGong: return LOCTEXT("FromBronzeAbbot", "The Bronze Abbot leaves it");
	case EGloamPart::BurntGrain: return LOCTEXT("FromFlourTitan", "The Flour Titan leaves it");
	case EGloamPart::PortersKey: return LOCTEXT("FromNightPorter", "The Night Porter leaves it");
	case EGloamPart::SilkJaw: return LOCTEXT("FromSpoolHound", "The Spool Hound leaves it");
	case EGloamPart::RoyalComb: return LOCTEXT("FromRoyalDrone", "The Royal Drone leaves it");
	case EGloamPart::MarshCandle: return LOCTEXT("FromFenOracle", "The Fen Oracle leaves it");
	case EGloamPart::TuskKnife: return LOCTEXT("FromIvoryCarver", "The Ivory Carver leaves it");
	case EGloamPart::CrownJewel: return LOCTEXT("FromKeeperOfDawn", "The Keeper of Dawn leaves it");
	case EGloamPart::BaleenCrown: return LOCTEXT("FromBaleenMonarch", "The Baleen Monarch leaves it");
	case EGloamPart::GreenPenny: return LOCTEXT("FromVerdigrisLord", "The Verdigris Lord leaves it");
	case EGloamPart::SilverOar: return LOCTEXT("FromSkiffOfMirrors", "The Skiff of Mirrors leaves it");
	case EGloamPart::PorcelainHorn: return LOCTEXT("FromPottersBull", "The Potter's Bull leaves it");
	case EGloamPart::PoppyPistil: return LOCTEXT("FromScarletSleeper", "The Scarlet Sleeper leaves it");
	case EGloamPart::NorthFoil: return LOCTEXT("FromNorthDuelist", "The North Duelist leaves it");
	case EGloamPart::VelvetAntenna: return LOCTEXT("FromDustCantor", "The Dust Cantor leaves it");
	case EGloamPart::VotiveHalo: return LOCTEXT("FromMotherTallow", "Mother Tallow leaves it");
	case EGloamPart::CraneHook: return LOCTEXT("FromHookMarshal", "The Hook Marshal leaves it");
	case EGloamPart::DynamoFin: return LOCTEXT("FromDynamoRay", "The Dynamo Ray leaves it");
	case EGloamPart::LilyTongue: return LOCTEXT("FromReedBaron", "The Reed Baron leaves it");
	case EGloamPart::NoonFang: return LOCTEXT("FromNoonJackal", "The Noon Jackal leaves it");
	case EGloamPart::MarbleChisel: return LOCTEXT("FromFoamSculptor", "The Foam Sculptor leaves it");
	case EGloamPart::BasaltPlume: return LOCTEXT("FromBasaltAlbatross", "The Basalt Albatross leaves it");
	case EGloamPart::SulfurGland: return LOCTEXT("FromSulfurWyrm", "The Sulfur Wyrm leaves it");
	case EGloamPart::SpiralCone: return LOCTEXT("FromScrewPine", "The Screw Pine leaves it");
	case EGloamPart::RubySpine: return LOCTEXT("FromRubyBehemoth", "The Ruby Behemoth leaves it");
	case EGloamPart::FoldedFlag: return LOCTEXT("FromFoldedAdmiral", "The Folded Admiral leaves it");
	case EGloamPart::BrimmingJar: return LOCTEXT("FromJarBearer", "The Jar Bearer leaves it");
	case EGloamPart::GlassAnvil: return LOCTEXT("FromReefSmith", "The Reef Smith leaves it");
	case EGloamPart::WhalersBarb: return LOCTEXT("FromIronHarpoon", "The Iron Harpoon leaves it");
	case EGloamPart::SailSpindle: return LOCTEXT("FromLaceWeaver", "The Lace Weaver leaves it");
	case EGloamPart::UrchinSceptre: return LOCTEXT("FromSpineColossus", "The Spine Colossus leaves it");
	case EGloamPart::AmberWing: return LOCTEXT("FromFossilQueen", "The Fossil Queen leaves it");
	case EGloamPart::ChalkHorn: return LOCTEXT("FromFossilRam", "The Fossil Ram leaves it");
	case EGloamPart::EclipseLens: return LOCTEXT("FromUmbraOracle", "The Umbra Oracle leaves it");
	case EGloamPart::PumiceCore: return LOCTEXT("FromCinderIsle", "The Cinder Isle leaves it");
	case EGloamPart::IndigoBobbin: return LOCTEXT("FromIndigoSpinner", "The Indigo Spinner leaves it");
	case EGloamPart::ReedSabre: return LOCTEXT("FromBladeHeron", "The Blade Heron leaves it");
	case EGloamPart::FrostProw: return LOCTEXT("FromFloeBreaker", "The Floe Breaker leaves it");
	case EGloamPart::SingingConch: return LOCTEXT("FromSpiralSinger", "The Spiral Singer leaves it");
	case EGloamPart::SawtoothCrown: return LOCTEXT("FromSawtoothKing", "The Sawtooth King leaves it");
	case EGloamPart::OysterLatch: return LOCTEXT("FromCageMother", "The Cage Mother leaves it");
	case EGloamPart::AntlerRod: return LOCTEXT("FromLightningStag", "The Lightning Stag leaves it");
	case EGloamPart::CometShard: return LOCTEXT("FromEmeraldMeteor", "The Emerald Meteor leaves it");
	case EGloamPart::WorldLink: return LOCTEXT("FromWorldChain", "The World Chain leaves it");
	case EGloamPart::SootCollar: return LOCTEXT("FromSootHound", "The Soot Hound leaves it");
	case EGloamPart::ThornVeil: return LOCTEXT("FromThornBride", "The Thorn Bride leaves it");
	case EGloamPart::BoneWhistle: return LOCTEXT("FromOssifiedWhaler", "The Ossified Whaler leaves it");
	case EGloamPart::PrisonLens: return LOCTEXT("FromWardenOfGlass", "The Warden of Glass leaves it");
	case EGloamPart::SailNeedle: return LOCTEXT("FromSailmaker", "The Sailmaker leaves it");
	case EGloamPart::SunkenDiadem: return LOCTEXT("FromDrownedHeir", "The Drowned Heir leaves it");
	case EGloamPart::BaleenSextant: return LOCTEXT("FromBoneNavigator", "The Bone Navigator leaves it");
	case EGloamPart::WestNeedle: return LOCTEXT("FromWestViper", "The West Viper leaves it");
	case EGloamPart::SpiralTusk: return LOCTEXT("FromWhiteNarwhal", "The White Narwhal leaves it");
	case EGloamPart::AstralEgg: return LOCTEXT("FromStarCradle", "The Star Cradle leaves it");
	case EGloamPart::StoneKatana: return LOCTEXT("FromPetalRonin", "The Petal Ronin leaves it");
	case EGloamPart::LostSun: return LOCTEXT("FromSunBelow", "The Sun Below leaves it");
	case EGloamPart::MayorsChain:    return LOCTEXT("FromMayor", "The Mayor of Tin leaves it");
	case EGloamPart::ClosedEye:      return LOCTEXT("FromDream", "The Dream leaves it");
	default: break;
	}
	const EGloamBiome Biome = BiomeOf(Part);
	return Biome == EGloamBiome::Count ? FText() : FText::Format(LOCTEXT("FromRegion", "{0}: chests, secrets and broken things"), GloamRules::BiomeName(Biome));
}

FName GloamParts::Icon(EGloamPart Part)
{
	return GloamPartsLocal::RowFor(Part) ? FName(*(TEXT("T_Icon_Part_") + GloamPartsLocal::EnumName(Part))) : FName();
}

FName GloamParts::Mesh(EGloamPart Part)
{
	const GloamPartsLocal::FPartRow* Row = GloamPartsLocal::RowFor(Part);
	if (!Row) { return FName(); }
	if (Part == EGloamPart::MayorsChain) { return FName(TEXT("SM_Token_MayorSeal")); }      // made together with their bosses
	if (Part == EGloamPart::ClosedEye) { return FName(TEXT("SM_Token_DreamPearl")); }
	if (Part >= EGloamPart::KilnAnchor && Row->Group == EGroup::Boss)
	{
		return FName(*(TEXT("SM_GK_Token") + GloamPartsLocal::EnumName(Part)));
	}
	// The tokens lie below as they stand in the museum.
	return FName(*((Row->Group == EGroup::Boss ? TEXT("SM_Harbour_Token_") : TEXT("SM_Part_")) + GloamPartsLocal::EnumName(Part)));
}

FName GloamParts::StandIn(EGloamPart Part)
{
	const GloamPartsLocal::FPartRow* Row = GloamPartsLocal::RowFor(Part);
	return Row ? FName(Row->StandIn) : FName(TEXT("SM_LootFilings"));
}

FLinearColor GloamParts::Colour(EGloamPart Part)
{
	const GloamPartsLocal::FPartRow* Row = GloamPartsLocal::RowFor(Part);
	return Row ? Row->Colour : FLinearColor::White;
}

GloamParts::EGroup GloamParts::GroupOf(EGloamPart Part)
{
	const GloamPartsLocal::FPartRow* Row = GloamPartsLocal::RowFor(Part);
	return Row ? Row->Group : EGroup::None;
}

EGloamBiome GloamParts::BiomeOf(EGloamPart Part)
{
	const GloamPartsLocal::FPartRow* Row = GloamPartsLocal::RowFor(Part);
	return Row ? Row->Biome : EGloamBiome::Count;
}

EGloamPart GloamParts::OfRegion(EGloamBiome Biome)
{
	for (const GloamPartsLocal::FPartRow& Row : GloamPartsLocal::PartRows)
	{
		if (Row.Group == EGroup::Region && Row.Biome == Biome) { return Row.Part; }
	}
	return EGloamPart::None;
}

EGloamPart GloamParts::OfFoe(EGloamFoeKind Kind)
{
	switch (Kind)
	{
	case EGloamFoeKind::AshGunner: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::ThornDrone: return EGloamPart::MothWax;
	case EGloamFoeKind::RimeOarsman: return EGloamPart::ShellPlate;
	case EGloamFoeKind::GiltDecoy: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::WireMite: return EGloamPart::EelNerve;
	case EGloamFoeKind::PaperKite: return EGloamPart::Quill;
	case EGloamFoeKind::BoneLancer: return EGloamPart::BoarTusk;
	case EGloamFoeKind::TarLeech: return EGloamPart::EelNerve;
	case EGloamFoeKind::SiltSkater: return EGloamPart::EelNerve;
	case EGloamFoeKind::OpalCrab: return EGloamPart::ShellPlate;
	case EGloamFoeKind::RiggingWasp: return EGloamPart::MothWax;
	case EGloamFoeKind::VineSaw: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::RimeAcolyte: return EGloamPart::Quill;
	case EGloamFoeKind::PearlGuard: return EGloamPart::ShellPlate;
	case EGloamFoeKind::DepthCharge: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::Mossback: return EGloamPart::BoarTusk;
	case EGloamFoeKind::CoalWorm: return EGloamPart::EelNerve;
	case EGloamFoeKind::StarMoth: return EGloamPart::MothWax;
	case EGloamFoeKind::InkSnail: return EGloamPart::ShellPlate;
	case EGloamFoeKind::ChoirMask: return EGloamPart::Quill;
	case EGloamFoeKind::BonePilot: return EGloamPart::EelNerve;
	case EGloamFoeKind::PennySlug: return EGloamPart::ShellPlate;
	case EGloamFoeKind::EchoSailor: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::GlazeTick: return EGloamPart::ShellPlate;
	case EGloamFoeKind::DrowseBat: return EGloamPart::MothWax;
	case EGloamFoeKind::CompassSquire: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::HushMoth: return EGloamPart::MothWax;
	case EGloamFoeKind::WaxDrifter: return EGloamPart::Quill;
	case EGloamFoeKind::ChainHauler: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::BatteryFry: return EGloamPart::EelNerve;
	case EGloamFoeKind::LilyHopper: return EGloamPart::BoarTusk;
	case EGloamFoeKind::SunScarab: return EGloamPart::ShellPlate;
	case EGloamFoeKind::SoapJelly: return EGloamPart::EelNerve;
	case EGloamFoeKind::CliffGull: return EGloamPart::Quill;
	case EGloamFoeKind::VentImp: return EGloamPart::BoarTusk;
	case EGloamFoeKind::SpindleCrab: return EGloamPart::ShellPlate;
	case EGloamFoeKind::GarnetBorer: return EGloamPart::EelNerve;
	case EGloamFoeKind::PaperSwift: return EGloamPart::Quill;
	case EGloamFoeKind::ChainPot: return EGloamPart::ShellPlate;
	case EGloamFoeKind::CoralAnvil: return EGloamPart::ShellPlate;
	case EGloamFoeKind::NetRunner: return EGloamPart::Quill;
	case EGloamFoeKind::SailKite: return EGloamPart::MothWax;
	case EGloamFoeKind::BarbCreeper: return EGloamPart::ShellPlate;
	case EGloamFoeKind::ResinWasp: return EGloamPart::MothWax;
	case EGloamFoeKind::ChalkCrawler: return EGloamPart::ShellPlate;
	case EGloamFoeKind::ShadowFry: return EGloamPart::EelNerve;
	case EGloamFoeKind::RaftLouse: return EGloamPart::ShellPlate;
	case EGloamFoeKind::DyeLeech: return EGloamPart::EelNerve;
	case EGloamFoeKind::SedgeMantis: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::IceOtter: return EGloamPart::BoarTusk;
	case EGloamFoeKind::TrumpetSnail: return EGloamPart::ShellPlate;
	case EGloamFoeKind::RazorFin: return EGloamPart::EelNerve;
	case EGloamFoeKind::OysterKnight: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::RodKnight: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::MeteorWisp: return EGloamPart::MothWax;
	case EGloamFoeKind::AnchorKeeper: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::AshProwler: return EGloamPart::BoarTusk;
	case EGloamFoeKind::RotBud: return EGloamPart::MothWax;
	case EGloamFoeKind::GraveDiver: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::PrismJailer: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::CordWasp: return EGloamPart::MothWax;
	case EGloamFoeKind::FrostPage: return EGloamPart::BoarTusk;
	case EGloamFoeKind::BluePilot: return EGloamPart::EelNerve;
	case EGloamFoeKind::RibbonAdder: return EGloamPart::EelNerve;
	case EGloamFoeKind::SpearFry: return EGloamPart::EelNerve;
	case EGloamFoeKind::OrbitWisp: return EGloamPart::MothWax;
	case EGloamFoeKind::StoneDueller: return EGloamPart::ToothedWheel;
	case EGloamFoeKind::AnchorSeraph: return EGloamPart::Quill;
	case EGloamFoeKind::LanternCrab:
	case EGloamFoeKind::GlassUrchin:
	case EGloamFoeKind::MirrorEelet:
	case EGloamFoeKind::Shutterback:
	case EGloamFoeKind::PearlDigger:   return EGloamPart::ShellPlate;
	case EGloamFoeKind::GutterEel:
	case EGloamFoeKind::BellJelly:
	case EGloamFoeKind::InkRay:
	case EGloamFoeKind::ClingLamprey:
	case EGloamFoeKind::Siltling:      return EGloamPart::EelNerve;
	case EGloamFoeKind::CinderMoth:
	case EGloamFoeKind::WickAngler:
	case EGloamFoeKind::WickPriest:
	case EGloamFoeKind::WaxDancer:
	case EGloamFoeKind::Swellcap:      return EGloamPart::MothWax;
	case EGloamFoeKind::GlassHeron:
	case EGloamFoeKind::StarOwl:
	case EGloamFoeKind::Dreamcalf:
	case EGloamFoeKind::TideCantor:    return EGloamPart::Quill;
	case EGloamFoeKind::RustBoar:
	case EGloamFoeKind::KelpHound:     return EGloamPart::BoarTusk;
	case EGloamFoeKind::BrassUsher:
	case EGloamFoeKind::ChimeTender:
	case EGloamFoeKind::ShieldBailiff:
	case EGloamFoeKind::DrownedDiver:
	case EGloamFoeKind::BombRunner:
	case EGloamFoeKind::HookMan:
	case EGloamFoeKind::LampThief:
	case EGloamFoeKind::TinWarden:     return EGloamPart::ToothedWheel;
	default:                           return EGloamPart::None;
	}
}

EGloamPart GloamParts::OfBoss(EGloamFoeKind Kind)
{
	switch (Kind)
	{
	case EGloamFoeKind::OldMeridian:    return EGloamPart::MeridianEye;
	case EGloamFoeKind::Underbloom:     return EGloamPart::BloomHeart;
	case EGloamFoeKind::Lampwright:     return EGloamPart::LampwrightsKey;
	case EGloamFoeKind::MotherNacre:    return EGloamPart::NacrePearl;
	case EGloamFoeKind::ChoirmasterEbb: return EGloamPart::EbbsBaton;
	case EGloamFoeKind::OrphanEngine:   return EGloamPart::OrphanValve;
	case EGloamFoeKind::MayorOfTin:     return EGloamPart::MayorsChain;
	case EGloamFoeKind::TheDream:       return EGloamPart::ClosedEye;
	case EGloamFoeKind::KilnCaptain: return EGloamPart::KilnAnchor;
	case EGloamFoeKind::OrchardWidow: return EGloamPart::WidowSpur;
	case EGloamFoeKind::FerrymanOfRime: return EGloamPart::OarBlade;
	case EGloamFoeKind::MoonBroker: return EGloamPart::BrokersWeight;
	case EGloamFoeKind::OssuarySaint: return EGloamPart::SaintsKnuckle;
	case EGloamFoeKind::WireMother: return EGloamPart::CopperSpool;
	case EGloamFoeKind::PageTurner: return EGloamPart::FrozenQuill;
	case EGloamFoeKind::CombRegent: return EGloamPart::RoyalSting;
	case EGloamFoeKind::ChainStar: return EGloamPart::StarShackle;
	case EGloamFoeKind::MireBeacon: return EGloamPart::BogFlame;
	case EGloamFoeKind::RibKing: return EGloamPart::IvoryCrown;
	case EGloamFoeKind::WellSinger: return EGloamPart::SilverTongue;
	case EGloamFoeKind::ShardHeron: return EGloamPart::HeronSpine;
	case EGloamFoeKind::TarAdmiral: return EGloamPart::BlackKeel;
	case EGloamFoeKind::EclipseTwin: return EGloamPart::BlackSun;
	case EGloamFoeKind::LastAurora: return EGloamPart::LivingPrism;
	case EGloamFoeKind::SableMaw: return EGloamPart::SableFang;
	case EGloamFoeKind::FacetWarden: return EGloamPart::OpalHeart;
	case EGloamFoeKind::GaleRook: return EGloamPart::StormPinion;
	case EGloamFoeKind::RootGovernor: return EGloamPart::ChlorophyllGear;
	case EGloamFoeKind::CenserBear: return EGloamPart::FrostCenser;
	case EGloamFoeKind::TideEmpress: return EGloamPart::RegaliaPearl;
	case EGloamFoeKind::BellDiver: return EGloamPart::DivingBell;
	case EGloamFoeKind::TangleHart: return EGloamPart::CrownAntler;
	case EGloamFoeKind::PistonDrake: return EGloamPart::IronScale;
	case EGloamFoeKind::GlassScorpion: return EGloamPart::ShardPincer;
	case EGloamFoeKind::MoonHarvester: return EGloamPart::PhaseBlade;
	case EGloamFoeKind::BlackQuill: return EGloamPart::ScriptStone;
	case EGloamFoeKind::WhiteCrucible: return EGloamPart::IceValve;
	case EGloamFoeKind::SaltMatron: return EGloamPart::SaltRuby;
	case EGloamFoeKind::OrchidHydra: return EGloamPart::OrchidEye;
	case EGloamFoeKind::SapphireJudge: return EGloamPart::JurySeal;
	case EGloamFoeKind::BronzeAbbot: return EGloamPart::AbbeyGong;
	case EGloamFoeKind::FlourTitan: return EGloamPart::BurntGrain;
	case EGloamFoeKind::NightPorter: return EGloamPart::PortersKey;
	case EGloamFoeKind::SpoolHound: return EGloamPart::SilkJaw;
	case EGloamFoeKind::RoyalDrone: return EGloamPart::RoyalComb;
	case EGloamFoeKind::FenOracle: return EGloamPart::MarshCandle;
	case EGloamFoeKind::IvoryCarver: return EGloamPart::TuskKnife;
	case EGloamFoeKind::KeeperOfDawn: return EGloamPart::CrownJewel;
	case EGloamFoeKind::BaleenMonarch: return EGloamPart::BaleenCrown;
	case EGloamFoeKind::VerdigrisLord: return EGloamPart::GreenPenny;
	case EGloamFoeKind::SkiffOfMirrors: return EGloamPart::SilverOar;
	case EGloamFoeKind::PottersBull: return EGloamPart::PorcelainHorn;
	case EGloamFoeKind::ScarletSleeper: return EGloamPart::PoppyPistil;
	case EGloamFoeKind::NorthDuelist: return EGloamPart::NorthFoil;
	case EGloamFoeKind::DustCantor: return EGloamPart::VelvetAntenna;
	case EGloamFoeKind::MotherTallow: return EGloamPart::VotiveHalo;
	case EGloamFoeKind::HookMarshal: return EGloamPart::CraneHook;
	case EGloamFoeKind::DynamoRay: return EGloamPart::DynamoFin;
	case EGloamFoeKind::ReedBaron: return EGloamPart::LilyTongue;
	case EGloamFoeKind::NoonJackal: return EGloamPart::NoonFang;
	case EGloamFoeKind::FoamSculptor: return EGloamPart::MarbleChisel;
	case EGloamFoeKind::BasaltAlbatross: return EGloamPart::BasaltPlume;
	case EGloamFoeKind::SulfurWyrm: return EGloamPart::SulfurGland;
	case EGloamFoeKind::ScrewPine: return EGloamPart::SpiralCone;
	case EGloamFoeKind::RubyBehemoth: return EGloamPart::RubySpine;
	case EGloamFoeKind::FoldedAdmiral: return EGloamPart::FoldedFlag;
	case EGloamFoeKind::JarBearer: return EGloamPart::BrimmingJar;
	case EGloamFoeKind::ReefSmith: return EGloamPart::GlassAnvil;
	case EGloamFoeKind::IronHarpoon: return EGloamPart::WhalersBarb;
	case EGloamFoeKind::LaceWeaver: return EGloamPart::SailSpindle;
	case EGloamFoeKind::SpineColossus: return EGloamPart::UrchinSceptre;
	case EGloamFoeKind::FossilQueen: return EGloamPart::AmberWing;
	case EGloamFoeKind::FossilRam: return EGloamPart::ChalkHorn;
	case EGloamFoeKind::UmbraOracle: return EGloamPart::EclipseLens;
	case EGloamFoeKind::CinderIsle: return EGloamPart::PumiceCore;
	case EGloamFoeKind::IndigoSpinner: return EGloamPart::IndigoBobbin;
	case EGloamFoeKind::BladeHeron: return EGloamPart::ReedSabre;
	case EGloamFoeKind::FloeBreaker: return EGloamPart::FrostProw;
	case EGloamFoeKind::SpiralSinger: return EGloamPart::SingingConch;
	case EGloamFoeKind::SawtoothKing: return EGloamPart::SawtoothCrown;
	case EGloamFoeKind::CageMother: return EGloamPart::OysterLatch;
	case EGloamFoeKind::LightningStag: return EGloamPart::AntlerRod;
	case EGloamFoeKind::EmeraldMeteor: return EGloamPart::CometShard;
	case EGloamFoeKind::WorldChain: return EGloamPart::WorldLink;
	case EGloamFoeKind::SootHound: return EGloamPart::SootCollar;
	case EGloamFoeKind::ThornBride: return EGloamPart::ThornVeil;
	case EGloamFoeKind::OssifiedWhaler: return EGloamPart::BoneWhistle;
	case EGloamFoeKind::WardenOfGlass: return EGloamPart::PrisonLens;
	case EGloamFoeKind::Sailmaker: return EGloamPart::SailNeedle;
	case EGloamFoeKind::DrownedHeir: return EGloamPart::SunkenDiadem;
	case EGloamFoeKind::BoneNavigator: return EGloamPart::BaleenSextant;
	case EGloamFoeKind::WestViper: return EGloamPart::WestNeedle;
	case EGloamFoeKind::WhiteNarwhal: return EGloamPart::SpiralTusk;
	case EGloamFoeKind::StarCradle: return EGloamPart::AstralEgg;
	case EGloamFoeKind::PetalRonin: return EGloamPart::StoneKatana;
	case EGloamFoeKind::SunBelow: return EGloamPart::LostSun;
	default:                            return EGloamPart::None;
	}
}

int32 GloamParts::Have(const FGloamHeroSave& Hero, EGloamPart Part)
{
	const int32* Found = Hero.Parts.Find(Part);
	return Found ? FMath::Clamp(*Found, 0, Most) : 0;
}

void GloamParts::Add(FGloamHeroSave& Hero, EGloamPart Part, int32 Count)
{
	if (GroupOf(Part) == EGroup::None || Count == 0) { return; }
	const int32 Now = static_cast<int32>(FMath::Clamp<int64>(static_cast<int64>(Have(Hero, Part)) + Count, 0, Most));
	if (Now > 0) { Hero.Parts.Add(Part, Now); }
	else { Hero.Parts.Remove(Part); }
}

bool GloamParts::CanPay(const FGloamHeroSave& Hero, const TMap<EGloamPart, int32>& Price)
{
	for (const TPair<EGloamPart, int32>& One : Price)
	{
		if (One.Value > 0 && Have(Hero, One.Key) < One.Value) { return false; }
	}
	return true;
}

bool GloamParts::Pay(FGloamHeroSave& Hero, const TMap<EGloamPart, int32>& Price)
{
	if (!CanPay(Hero, Price)) { return false; }
	for (const TPair<EGloamPart, int32>& One : Price)
	{
		if (One.Value > 0) { Add(Hero, One.Key, -One.Value); }
	}
	return true;
}

int32 GloamParts::Kinds(const FGloamHeroSave& Hero, EGroup Group)
{
	int32 Found = 0;
	for (const GloamPartsLocal::FPartRow& Row : GloamPartsLocal::PartRows)
	{
		if (Row.Group == Group && Have(Hero, Row.Part) > 0) { ++Found; }
	}
	return Found;
}

void GloamParts::Repair(FGloamHeroSave& Hero)
{
	for (auto It = Hero.Parts.CreateIterator(); It; ++It)
	{
		if (GroupOf(It->Key) == EGroup::None || It->Value <= 0) { It.RemoveCurrent(); }
		else { It->Value = FMath::Min(It->Value, Most); }
	}
}

// The four places ask for more than 560 parts of regions, so two to four a floor for ever would take two hundred floors.
// The first region gives two more, which is what the first places are built from; from floor 11 every ten floors give one more.
int32 GloamParts::RegionShare(int32 FloorSeed, int32 Floor, bool bBossFloor)
{
	const FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(FloorSeed), 0x6A27u)));
	const int32 Deeper = Floor <= GloamConst::BossEvery ? 2 : FMath::Clamp((Floor - 1) / 10, 0, 4);
	const int32 Share = Rng.RandRange(2, 4) + Deeper;
	return bBossFloor ? FMath::Max(3, Share) : Share;
}

int32 GloamParts::FromFoe(FRandomStream& Rng, bool bElite, bool bLeader, float Share)
{
	const float Chance = (bLeader ? 1.f : bElite ? FromElite : FromPlain) * FMath::Max(0.f, Share);
	const int32 Sure = FMath::FloorToInt32(Chance);
	return Sure + (Rng.FRand() < Chance - Sure ? 1 : 0);
}

#undef LOCTEXT_NAMESPACE
