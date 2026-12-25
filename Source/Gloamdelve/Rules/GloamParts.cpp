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
		{ EGloamPart::MayorsChain,    GloamParts::EGroup::Boss,   EGloamBiome::Count,        TEXT("SM_LootLens"),    FLinearColor(1.00f, 0.80f, 0.42f) },
		{ EGloamPart::ClosedEye,      GloamParts::EGroup::Boss,   EGloamBiome::Count,        TEXT("SM_LootLens"),    FLinearColor(0.80f, 0.74f, 1.00f) },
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
	case EGloamPart::MayorsChain:    return LOCTEXT("MayorsChain", "Mayor's Chain");
	case EGloamPart::ClosedEye:      return LOCTEXT("ClosedEye", "Closed Eye");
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
