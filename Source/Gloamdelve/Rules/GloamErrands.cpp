// The way of an errand, and what the 50 ends do. The words are in GloamErrandTexts.cpp.
#include "Rules/GloamErrands.h"
#include "Rules/GloamTrades.h"

#include "GloamRules.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamPaths.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

#define LOCTEXT_NAMESPACE "GloamErrandRules"

namespace GloamErrandsLocal
{
	constexpr int32 PathNeed = 40;                      // for each of the two
	constexpr int32 BrassUntil = 11;                    // from this floor on the forge wants slag
	constexpr int32 LastDiveFloor = 50;
	constexpr int32 NoteMost = 1000000;
	constexpr int32 PartKinds = 3;
	constexpr int32 CoatFilings = 600;
	constexpr int32 TopFilings = 2000000000;
	const TCHAR* const PathNote = TEXT("Pell3.");
	const TCHAR* const SkillNote = TEXT("Pell3.Skill.");
	const TCHAR* const SetNote = TEXT("Marrow4.Set.");
	const TCHAR* const CoatNote = TEXT("Marrow3.Coat");

	const EGloamPart Regions[] = { EGloamPart::HallBrass, EGloamPart::KelpCord, EGloamPart::BoilerSlag, EGloamPart::ReefSplinter,
		EGloamPart::VaultSilver, EGloamPart::ArchiveVellum, EGloamPart::PumpFrost };
	const EGloamPart Tokens[] = { EGloamPart::MeridianEye, EGloamPart::BloomHeart, EGloamPart::LampwrightsKey, EGloamPart::NacrePearl,
		EGloamPart::EbbsBaton, EGloamPart::OrphanValve };

	const FName Orla1(TEXT("Orla1"));
	const FName Orla2(TEXT("Orla2"));
	const FName Orla3(TEXT("Orla3"));
	const FName Orla4(TEXT("Orla4"));
	const FName Orla5(TEXT("Orla5"));
	const FName Bram1(TEXT("Bram1"));
	const FName Bram2(TEXT("Bram2"));
	const FName Bram3(TEXT("Bram3"));
	const FName Bram4(TEXT("Bram4"));
	const FName Bram5(TEXT("Bram5"));
	const FName Pell1(TEXT("Pell1"));
	const FName Pell2(TEXT("Pell2"));
	const FName Pell3(TEXT("Pell3"));
	const FName Pell4(TEXT("Pell4"));
	const FName Pell5(TEXT("Pell5"));
	const FName Marrow1(TEXT("Marrow1"));
	const FName Marrow2(TEXT("Marrow2"));
	const FName Marrow3(TEXT("Marrow3"));
	const FName Marrow4(TEXT("Marrow4"));
	const FName Marrow5(TEXT("Marrow5"));
	const FName Tobit1(TEXT("Tobit1"));
	const FName Tobit2(TEXT("Tobit2"));
	const FName Tobit3(TEXT("Tobit3"));
	const FName Tobit4(TEXT("Tobit4"));
	const FName Tobit5(TEXT("Tobit5"));

	FString SpellWord(EGloamSpell Skill) { return StaticEnum<EGloamSpell>()->GetNameStringByValue(static_cast<int64>(Skill)); }

	EGloamSpell SpellOf(const FString& Word)
	{
		const int64 Value = StaticEnum<EGloamSpell>()->GetValueByNameString(Word);
		return Value > 0 && Value < static_cast<int64>(EGloamSpell::Count) ? static_cast<EGloamSpell>(Value) : EGloamSpell::None;
	}

	// Asked for every skill many times a second, so the names are made once.
	FName SkillKey(EGloamSpell Skill)
	{
		static TMap<EGloamSpell, FName> Keys;
		FName& Key = Keys.FindOrAdd(Skill);
		if (Key.IsNone()) { Key = FName(*(FString(SkillNote) + SpellWord(Skill))); }
		return Key;
	}

	FName PathKey(EGloamSpell Skill, int32 Path) { return FName(*FString::Printf(TEXT("%s%s.%d"), PathNote, *SpellWord(Skill), Path)); }

	// "Once a stretch": a stretch ends when its boss falls, so the bosses won are its clock. It never runs backwards.
	int32 Clock(const FGloamHeroSave& Hero) { return FMath::Clamp(Hero.BossesFelled, 0, 100000000) + 1; }
	int32 Memory(const FGloamHeroSave& Hero, FName Id)
	{
		const FGloamErrandState* State = Hero.Errands.Find(Id);
		return State ? State->Have : 0;
	}

	bool Remember(FGloamHeroSave& Hero, FName Id, int32 What)
	{
		FGloamErrandState* State = Hero.Errands.Find(Id);
		if (!State || State->Have == What) { return false; }
		State->Have = What;
		return true;
	}

	bool Has(const FGloamHeroSave& Hero, FName Id, int32 Choice) { return GloamErrands::Chose(Hero, Id) == Choice; }

	int32 PartsOf(const FGloamHeroSave& Hero, EGloamPart Part) { return FMath::Max(Hero.Parts.FindRef(Part), 0); }

	void TakeParts(FGloamHeroSave& Hero, EGloamPart Part, int32 Count)
	{
		int32* Have = Hero.Parts.Find(Part);
		if (!Have) { return; }
		*Have = FMath::Max(*Have - Count, 0);
		if (*Have == 0) { Hero.Parts.Remove(Part); }
	}

	bool BrassWillDo(const FGloamHeroSave& Hero)
	{
		const FGloamErrandState* State = Hero.Errands.Find(Bram1);
		const int32 Taken = State && State->Stage != GloamErrands::Open && State->SinceFloor > 0 ? State->SinceFloor : Hero.DeepestFloor;
		return Taken < BrassUntil;
	}

	// The best five for Pell: of each kind the least good one that will do, and quality 4 before quality 5.
	TArray<int32> LensesForPell(const FGloamHeroSave& Hero)
	{
		TArray<int32> Out;
		TSet<EGloamLens> Kinds;
		for (int32 Quality = 4; Quality <= GloamConst::LensQualities; ++Quality)
		{
			for (int32 Index = 0; Index < Hero.Lenses.Num(); ++Index)
			{
				const FGloamLens& Lens = Hero.Lenses[Index];
				if (Lens.IsValid() && Lens.Quality == Quality && !Kinds.Contains(Lens.Kind))
				{
					Kinds.Add(Lens.Kind);
					Out.Add(Index);
				}
			}
		}
		return Out;
	}

	// Keep existing upgrade rolls where the old hundredths key fits. Deep health and
	// armour rolls can exceed even int64 in hundredths, so hash those floats directly.
	uint32 AffixKey(float Value)
	{
		const float Hundredths = Value * 100.f;
		// SSE RoundToInt32 doubles its input. From 2^23 on a float is already integral.
		if (FMath::Abs(Hundredths) < (1 << 23)) { return GetTypeHash(FMath::RoundToInt32(Hundredths)); }
		return FMath::Abs(static_cast<double>(Hundredths)) <= MAX_int32
			? GetTypeHash(static_cast<int32>(Hundredths)) : GetTypeHash(Value);
	}

	// Knows a thing by what it is. Its id is another one each time the shelves are filled.
	uint32 PrintOf(const FGloamItem& Item)
	{
		uint32 Out = HashCombine(FCrc::StrCrc32(*Item.Base.ToString()), GetTypeHash(Item.ItemLevel));
		for (const FGloamAffix& Line : Item.Affixes) { Out = HashCombine(Out, HashCombine(GetTypeHash(GloamIndex(Line.Stat)), AffixKey(Line.Value))); }
		return Out;
	}

	uint32 Seed(const FGloamHeroSave& Hero, uint32 Salt) { return HashCombine(GetTypeHash(Hero.HeroSeed), HashCombine(Salt, 0xE22u)); }

	int32 FreeCell(const FGloamHeroSave& Hero) { return Hero.Pack.IndexOfByPredicate([](const FGloamItem& Item) { return !Item.IsValid(); }); }

	int32 FreeCells(const FGloamHeroSave& Hero)
	{
		int32 Free = 0;
		for (const FGloamItem& Item : Hero.Pack) { Free += Item.IsValid() ? 0 : 1; }
		return Free;
	}

	void Pay(FGloamHeroSave& Hero, int64 Filings) { Hero.Filings = static_cast<int32>(FMath::Clamp<int64>(static_cast<int64>(Hero.Filings) + Filings, 0, TopFilings)); }

	FGuid SameId(FRandomStream& Rng)
	{
		const uint32 A = Rng.GetUnsignedInt();
		const uint32 B = Rng.GetUnsignedInt();
		const uint32 C = Rng.GetUnsignedInt();
		return FGuid(A, B, C, Rng.GetUnsignedInt() | 1u);
	}

	// A thing of its own kind, that nobody finds by chance: rolled like any other of its rarity.
	FGloamItem Rolled(FName Base, EGloamRarity Rarity, int32 Level, uint32 From, EGloamHeroClass Who)
	{
		FRandomStream Rng(static_cast<int32>(From));
		FGloamItem Item = GloamRulesInner::PlainItem(Base, Level);
		if (!Item.IsValid()) { return Item; }
		Item.Id = SameId(Rng);                          // the same thing again whenever it is looked at
		Item.Rarity = Rarity;
		GloamRulesInner::RollAffixes(Rng, Item, Who);
		return Item;
	}

	FName ProofBase(EGloamSlot Slot)
	{
		switch (Slot)
		{
		case EGloamSlot::Helmet: return TEXT("ShutterHelm");
		case EGloamSlot::Chest:  return TEXT("ShutterCoat");
		case EGloamSlot::Gloves: return TEXT("ShutterGloves");
		case EGloamSlot::Boots:  return TEXT("ShutterBoots");
		default:                 return NAME_None;
		}
	}

	bool HasPiece(const FGloamHeroSave& Hero, FName Set, FName Base)
	{
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { if (Pair.Value.Set == Set && Pair.Value.Base == Base) { return true; } }
		return Hero.Pack.ContainsByPredicate([Set, Base](const FGloamItem& Item) { return Item.Set == Set && Item.Base == Base; });
	}

	bool Fail(FText* OutWhy, const FText& Why)
	{
		if (OutWhy) { *OutWhy = Why; }
		return false;
	}
}

// ---------------------------------------------------------------- Asking

FName GloamErrands::IdOf(EGloamFolk Who, int32 Number)
{
	if (Who >= EGloamFolk::Count || Number < 1 || Number > PerPerson) { return NAME_None; }
	return FName(*FString::Printf(TEXT("%s%d"), *StaticEnum<EGloamFolk>()->GetNameStringByValue(static_cast<int64>(Who)), Number));
}

const GloamErrands::FErrand* GloamErrands::Find(FName Id)
{
	return Id.IsNone() ? nullptr : All().FindByPredicate([Id](const FErrand& Row) { return Row.Id == Id; });
}

int32 GloamErrands::Chose(const FGloamHeroSave& Hero, FName Id)
{
	const FGloamErrandState* State = Hero.Errands.Find(Id);
	return State && State->Stage == Ended && (State->Choice == 1 || State->Choice == 2) ? State->Choice : 0;
}

int32 GloamErrands::StageOf(const FGloamHeroSave& Hero, FName Id)
{
	const FGloamErrandState* State = Hero.Errands.Find(Id);
	return State ? State->Stage : static_cast<int32>(Open);
}

int32 GloamErrands::HaveOf(const FGloamHeroSave& Hero, FName Id)
{
	using namespace GloamErrandsLocal;
	const FErrand* Row = Find(Id);
	if (!Row) { return 0; }
	int32 Have = 0;
	if (Id == Orla5) { for (const EGloamPart Part : Regions) { Have += PartsOf(Hero, Part) > 0 ? 1 : 0; } }
	else if (Id == Bram1) { Have = FMath::Max(PartsOf(Hero, EGloamPart::BoilerSlag), BrassWillDo(Hero) ? PartsOf(Hero, EGloamPart::HallBrass) : 0); }
	else if (Id == Bram5) { Have = StepFiveItems(Hero).Num(); }
	else if (Id == Pell5) { Have = LensesForPell(Hero).Num(); }
	else if (Id == Tobit1) { Have = PartsOf(Hero, EGloamPart::KelpCord); }
	else if (Id == Tobit5)
	{
		int32 Shown = 0;
		for (const EGloamPart Part : Tokens) { Shown += PartsOf(Hero, Part) > 0 ? 1 : 0; }
		Have = Memory(Hero, Id) > 0 || Shown >= UE_ARRAY_COUNT(Tokens) ? 1 : 0;
	}
	else if (Id == Pell3)
	{
		const EGloamSpell Skill = BestPathSkill(Hero);
		if (Skill != EGloamSpell::None) { Have = FMath::Min(PathKills(Hero, Skill, 1), PathNeed) + FMath::Min(PathKills(Hero, Skill, 2), PathNeed); }
		if (StageOf(Hero, Id) >= Done) { Have = Row->Need; }
	}
	else { Have = Memory(Hero, Id); }
	return FMath::Clamp(Have, 0, Row->Need);
}

EGloamPart GloamErrands::PartWanted(const FGloamHeroSave& Hero, FName Id, int32 Dice)
{
	using namespace GloamErrandsLocal;
	const FErrand* Row = Find(Id);
	if (!Row || !Row->bBring || HaveOf(Hero, Id) >= Row->Need) { return EGloamPart::None; }
	if (Id == Tobit1) { return EGloamPart::KelpCord; }
	if (Id == Bram1) { return BrassWillDo(Hero) ? EGloamPart::HallBrass : EGloamPart::BoilerSlag; }
	if (Id != Orla5) { return EGloamPart::None; }
	for (int32 Step = 0; Step < UE_ARRAY_COUNT(Regions); ++Step)
	{
		const EGloamPart Part = Regions[(FMath::Abs(Dice % 7) + Step) % UE_ARRAY_COUNT(Regions)];
		if (PartsOf(Hero, Part) == 0) { return Part; }
	}
	return EGloamPart::None;
}

void GloamErrands::GiveWhatIsAsked(FGloamHeroSave& Hero, FName Id)
{
	using namespace GloamErrandsLocal;
	const FErrand* Row = Find(Id);
	if (!Row || !Row->bBring) { return; }
	if (Id == Orla5) { for (const EGloamPart Part : Regions) { GloamParts::Add(Hero, Part, 1); } }
	else if (Id == Bram1) { GloamParts::Add(Hero, EGloamPart::BoilerSlag, Row->Need); }
	else if (Id == Tobit1) { GloamParts::Add(Hero, EGloamPart::KelpCord, Row->Need); }
	else if (Id == Tobit5) { for (const EGloamPart Part : Tokens) { GloamParts::Add(Hero, Part, 1); } }
	else if (Id == Pell5)
	{
		for (int32 Index = 1; Index <= Row->Need && Hero.Lenses.Num() < TrayRoom(Hero); ++Index)
		{
			FGloamLens& Lens = Hero.Lenses.AddDefaulted_GetRef();
			Lens.Kind = static_cast<EGloamLens>(Index);
			Lens.Quality = 4;
		}
	}
	else if (Id == Bram5)
	{
		const int32 Cell = FreeCell(Hero);
		if (Cell == INDEX_NONE) { return; }
		FGloamItem Ring = Rolled(TEXT("CogRing"), EGloamRarity::Gilded, FMath::Max(Hero.DeepestFloor, 1), Seed(Hero, 0x57E9u), Hero.HeroClass);
		Ring.Id = FGuid::NewGuid();
		Ring.Step = 5;
		Hero.Pack[Cell] = Ring;
	}
}

bool GloamErrands::IsCarried(const FGloamHeroSave& Hero, FName Id) { return StageOf(Hero, Id) == Carried; }

int32 GloamErrands::CountCarried(const FGloamHeroSave& Hero)
{
	int32 Count = 0;
	for (const FErrand& Row : All())
	{
		const int32 Stage = StageOf(Hero, Row.Id);
		Count += Stage == Carried || Stage == Done ? 1 : 0;
	}
	return Count;
}

TArray<FName> GloamErrands::CarriedOnes(const FGloamHeroSave& Hero)
{
	TArray<FName> Out;
	for (const FErrand& Row : All())
	{
		const int32 Stage = StageOf(Hero, Row.Id);
		if (Stage == Carried || Stage == Done) { Out.Add(Row.Id); }
	}
	return Out;
}

FName GloamErrands::NowOf(const FGloamHeroSave& Hero, EGloamFolk Who)
{
	for (int32 Number = 1; Number <= PerPerson; ++Number)
	{
		const FName Id = IdOf(Who, Number);
		const int32 Stage = StageOf(Hero, Id);
		if (Stage == Ended) { continue; }
		if (Stage != Open) { return Id; }
		if (Number == 1) { return Hero.DeepestFloor >= FirstFloor ? Id : FName(); }
		const FGloamErrandState* Before = Hero.Errands.Find(IdOf(Who, Number - 1));
		return Before && Hero.DeepestFloor >= Before->SinceFloor + FloorsBetween ? Id : FName();
	}
	return NAME_None;
}

bool GloamErrands::HasNews(const FGloamHeroSave& Hero, EGloamFolk Who)
{
	const FName Id = NowOf(Hero, Who);
	const FErrand* Row = Find(Id);
	if (!Row) { return false; }
	switch (StageOf(Hero, Id))
	{
	case Open: return CountCarried(Hero) < MostCarried;
	case Done: return true;
	default:   return Row->bBring && HaveOf(Hero, Id) >= Row->Need;
	}
}

FText GloamErrands::NextWhen(const FGloamHeroSave& Hero, EGloamFolk Who)
{
	if (Who >= EGloamFolk::Count || !NowOf(Hero, Who).IsNone()) { return FText::GetEmpty(); }
	const FText Name = GloamRules::FolkName(Who);
	if (Hero.DeepestFloor < FirstFloor) { return FText::Format(LOCTEXT("WhenFirst", "{0} has something for you once you have stood on floor {1}."), Name, FirstFloor); }
	for (int32 Number = 2; Number <= PerPerson; ++Number)
	{
		if (StageOf(Hero, IdOf(Who, Number)) == Ended) { continue; }
		const FGloamErrandState* Before = Hero.Errands.Find(IdOf(Who, Number - 1));
		return FText::Format(LOCTEXT("WhenNext", "{0} will think of something else when you have stood on floor {1}, or beaten the next boss."), Name,
			(Before ? Before->SinceFloor : Hero.DeepestFloor) + FloorsBetween);
	}
	return FText::Format(LOCTEXT("WhenNever", "{0} has nothing more to ask. You have done all five."), Name);
}

FText GloamErrands::TaskLine(const FGloamHeroSave& Hero, FName Id)
{
	using namespace GloamErrandsLocal;
	const FErrand* Row = Find(Id);
	if (!Row) { return FText::GetEmpty(); }
	const int32 Stage = StageOf(Hero, Id);
	if (Stage == Done || Stage == Ended) { return FText::Format(LOCTEXT("LineDone", "{0}: done"), Row->Task); }
	if (Id == Pell3)
	{
		const EGloamSpell Skill = BestPathSkill(Hero);
		if (Skill != EGloamSpell::None)
		{
			return FText::Format(LOCTEXT("LinePaths", "{0}: {1} with {2} {3} of {5}, with {4} {6} of {5}"), Row->Task, GloamRules::Spell(Skill).Name,
				GloamPaths::Row(Skill, 1).Name, FMath::Min(PathKills(Hero, Skill, 1), PathNeed), GloamPaths::Row(Skill, 2).Name, PathNeed,
				FMath::Min(PathKills(Hero, Skill, 2), PathNeed));
		}
	}
	if (Row->Need <= 1) { return Row->Task; }
	return FText::Format(LOCTEXT("LineCount", "{0}: {1} of {2}"), Row->Task, HaveOf(Hero, Id), Row->Need);
}

// ---------------------------------------------------------------- The way of an errand

bool GloamErrands::Take(FGloamHeroSave& Hero, FName Id)
{
	const FErrand* Row = Find(Id);
	if (!Row || NowOf(Hero, Row->Who) != Id || StageOf(Hero, Id) != Open || CountCarried(Hero) >= MostCarried) { return false; }
	FGloamErrandState& State = Hero.Errands.FindOrAdd(Id);
	State.Stage = Carried;
	State.Choice = 0;
	if (State.SinceFloor <= 0) { State.SinceFloor = FMath::Max(Hero.DeepestFloor, 1); }       // put back and taken again: the first time counts
	return true;
}

bool GloamErrands::PutBack(FGloamHeroSave& Hero, FName Id)
{
	if (StageOf(Hero, Id) != Carried) { return false; }
	Hero.Errands.FindChecked(Id).Stage = Open;
	return true;
}

bool GloamErrands::Count(FGloamHeroSave& Hero, FName Id, int32 By)
{
	const FErrand* Row = Find(Id);
	if (!Row || By <= 0 || !IsCarried(Hero, Id)) { return false; }
	FGloamErrandState& State = Hero.Errands.FindChecked(Id);
	State.Have = static_cast<int32>(FMath::Clamp<int64>(static_cast<int64>(State.Have) + By, 0, Row->Need));
	if (State.Have >= Row->Need) { State.Stage = Done; }
	return true;
}

bool GloamErrands::SetHave(FGloamHeroSave& Hero, FName Id, int32 Have)
{
	const FErrand* Row = Find(Id);
	if (!Row || !IsCarried(Hero, Id)) { return false; }
	FGloamErrandState& State = Hero.Errands.FindChecked(Id);
	const int32 Before = State.Have;
	State.Have = FMath::Clamp(Have, 0, Row->Need);
	if (State.Have >= Row->Need) { State.Stage = Done; }
	return State.Have != Before || State.Stage == Done;
}

// What has to be brought may have been spent again since: then the errand goes on.
bool GloamErrands::Look(FGloamHeroSave& Hero)
{
	bool bChanged = false;
	for (const FErrand& Row : All())
	{
		if (!Row.bBring) { continue; }
		const int32 Stage = StageOf(Hero, Row.Id);
		if (Stage != Carried && Stage != Done) { continue; }
		const int32 Now = HaveOf(Hero, Row.Id) >= Row.Need ? Done : Carried;
		if (Now != Stage)
		{
			Hero.Errands.FindChecked(Row.Id).Stage = Now;
			bChanged = true;
		}
	}
	return bChanged;
}

bool GloamErrands::AtHome(FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	bool bChanged = Look(Hero);
	if (IsCarried(Hero, Marrow5) && FreeCells(Hero) == Hero.Pack.Num()) { bChanged |= Count(Hero, Marrow5); }
	return bChanged;
}

bool GloamErrands::BossWon(FGloamHeroSave& Hero)
{
	bool bChanged = false;
	for (const FErrand& Row : All())
	{
		FGloamErrandState* State = Hero.Errands.Find(Row.Id);
		if (State && State->Stage == Ended && State->SinceFloor > 0)
		{
			State->SinceFloor = 0;
			bChanged = true;
		}
	}
	return bChanged;
}

int32 GloamErrands::PathKills(const FGloamHeroSave& Hero, EGloamSpell Skill, int32 Path)
{
	return Skill == EGloamSpell::None || Path < 1 || Path > 2 ? 0 : GloamErrandsLocal::Memory(Hero, GloamErrandsLocal::PathKey(Skill, Path));
}

EGloamSpell GloamErrands::BestPathSkill(const FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	EGloamSpell Best = EGloamSpell::None;
	int32 Most = 0;
	for (const EGloamSpell Skill : GloamPaths::Skills())
	{
		const int32 Here = FMath::Min(PathKills(Hero, Skill, 1), PathNeed) + FMath::Min(PathKills(Hero, Skill, 2), PathNeed);
		if (Here > Most)
		{
			Most = Here;
			Best = Skill;
		}
	}
	return Best;
}

bool GloamErrands::CountPathKill(FGloamHeroSave& Hero, EGloamSpell Skill, int32 Path)
{
	using namespace GloamErrandsLocal;
	if (!IsCarried(Hero, Pell3) || (Path != 1 && Path != 2) || GloamPaths::Row(Skill, Path).Path != Path) { return false; }
	FGloamErrandState& Note = Hero.Errands.FindOrAdd(PathKey(Skill, Path));
	if (Note.Have >= PathNeed) { return false; }
	++Note.Have;
	if (PathKills(Hero, Skill, 1) >= PathNeed && PathKills(Hero, Skill, 2) >= PathNeed)
	{
		FGloamErrandState& State = Hero.Errands.FindChecked(Pell3);
		State.Stage = Done;
		State.Have = PathNeed * 2;
	}
	return true;
}

// ---------------------------------------------------------------- The end

GloamErrands::EWants GloamErrands::Wants(FName Id, int32 Choice)
{
	using namespace GloamErrandsLocal;
	if (Id == Pell2 && Choice == 1) { return EWants::LensThree; }
	if (Id == Pell5 && Choice == 1) { return EWants::LensFive; }
	if (Id == Bram5) { return EWants::ItemFive; }
	if (Id == Marrow4 && Choice == 2) { return EWants::SetName; }
	return EWants::Nothing;
}

TArray<int32> GloamErrands::StepFiveItems(const FGloamHeroSave& Hero)
{
	TArray<int32> Out;
	for (int32 Index = 0; Index < Hero.Pack.Num(); ++Index)
	{
		if (Hero.Pack[Index].IsValid() && Hero.Pack[Index].Step >= 5) { Out.Add(Index); }
	}
	return Out;
}

bool GloamErrands::End(FGloamHeroSave& Hero, FName Id, int32 Choice, const FEnd& With, FText* OutWhy)
{
	using namespace GloamErrandsLocal;
	const FErrand* Row = Find(Id);
	if (!Row || (Choice != 1 && Choice != 2)) { return false; }
	const int32 Stage = StageOf(Hero, Id);
	if (Stage != Done && !(Stage == Carried && Row->bBring)) { return Fail(OutWhy, LOCTEXT("WhyNotDone", "It is not done yet.")); }
	if (Row->bBring && HaveOf(Hero, Id) < Row->Need) { return Fail(OutWhy, LOCTEXT("WhyGone", "You do not have what was asked for any more.")); }

	// First everything that may be in the way, so that nothing is changed by half.
	const EWants Asked = Wants(Id, Choice);
	if ((Asked == EWants::LensThree || Asked == EWants::LensFive) && (With.Lens <= EGloamLens::None || With.Lens >= EGloamLens::Count))
	{
		return Fail(OutWhy, LOCTEXT("WhyLens", "Choose a kind of lens."));
	}
	if (Asked == EWants::LensThree && Hero.Lenses.Num() >= TrayRoom(Hero)) { return Fail(OutWhy, LOCTEXT("WhyTray", "The lens tray is full.")); }
	if (Asked == EWants::ItemFive && !StepFiveItems(Hero).Contains(With.PackIndex)) { return Fail(OutWhy, LOCTEXT("WhyItem", "Choose an item that is improved to step 5.")); }
	if (Id == Bram5 && Choice == 2 && FreeCell(Hero) == INDEX_NONE) { return Fail(OutWhy, LOCTEXT("WhyPack", "The copy needs one free place in your pack.")); }
	if (Id == Marrow5 && Choice == 1 && FreeCells(Hero) < 3) { return Fail(OutWhy, LOCTEXT("WhyPackThree", "That needs three free places in your pack.")); }
	if (Asked == EWants::SetName)
	{
		const FGloamSetInfo* Set = GloamRules::FindSet(With.Set);
		if (!Set || (Set->ClassMask & GloamRulesInner::ClassBit(Hero.HeroClass)) == 0) { return Fail(OutWhy, LOCTEXT("WhySet", "Name a set.")); }
	}

	// What was brought stays here. Tobit only looks at the tokens.
	if (Id == Orla5) { for (const EGloamPart Part : Regions) { TakeParts(Hero, Part, 1); } }
	else if (Id == Bram1) { TakeParts(Hero, PartsOf(Hero, EGloamPart::BoilerSlag) >= Row->Need ? EGloamPart::BoilerSlag : EGloamPart::HallBrass, Row->Need); }
	else if (Id == Tobit1) { TakeParts(Hero, EGloamPart::KelpCord, Row->Need); }
	else if (Id == Pell5)
	{
		TArray<int32> Given = LensesForPell(Hero);
		Given.SetNum(FMath::Min(Given.Num(), Row->Need));
		Given.Sort([](int32 A, int32 B) { return A > B; });
		for (const int32 Index : Given) { Hero.Lenses.RemoveAt(Index); }
	}

	FGloamErrandState& State = Hero.Errands.FindOrAdd(Id);
	State.Stage = Ended;
	State.Choice = Choice;
	State.Have = 0;
	State.SinceFloor = FMath::Max(Hero.DeepestFloor, 1);

	// And what is given at once.
	if (Asked == EWants::LensThree || Asked == EWants::LensFive)
	{
		FGloamLens Lens;
		Lens.Kind = With.Lens;
		Lens.Quality = Asked == EWants::LensFive ? 5 : 3;
		Hero.Lenses.Add(Lens);
	}
	else if (Id == Bram5 && Choice == 1)
	{
		FGloamItem& Item = Hero.Pack[With.PackIndex];
		if (!Item.Id.IsValid()) { Item.Id = FGuid::NewGuid(); }
		Item.bLocked = true;
		State.Have = SignOf(Item);
	}
	else if (Id == Bram5)
	{
		FGloamItem Copy = Hero.Pack[With.PackIndex];
		Copy.Id = FGuid::NewGuid();
		Copy.Rarity = EGloamRarity::Gilded;
		Copy.Set = NAME_None;
		Copy.Power = EGloamPower::None;
		Copy.LentPower = EGloamPower::None;
		Copy.bLocked = false;
		Copy.bSeen = false;
		Copy.Rerolls = 0;
		Copy.Step = 4;                                  // the last blow, and the power that comes with it, is for whoever gets it
		if (Copy.Affixes.Num() > 5) { Copy.Affixes.SetNum(5); }
		if (Copy.Affixes.Num() < 3)
		{
			FRandomStream Rng(static_cast<int32>(Seed(Hero, GetTypeHash(Hero.Pack[With.PackIndex].Id))));
			GloamRulesInner::RollAffixes(Rng, Copy, Hero.HeroClass);
		}
		Copy.Name.Reset();
		GloamRulesInner::NameItem(Copy);
		Hero.Pack[FreeCell(Hero)] = Copy;
	}
	else if (Id == Pell3 && Choice == 2)
	{
		const EGloamSpell Skill = BestPathSkill(Hero);
		if (Skill != EGloamSpell::None)
		{
			FGloamErrandState& Note = Hero.Errands.FindOrAdd(SkillKey(Skill));
			Note.Stage = Ended;
			Note.Have = 1;
		}
	}
	else if (Id == Marrow3 && Choice == 1) { SetCoat(Hero, true); }
	else if (Id == Marrow3) { Pay(Hero, CoatFilings); }
	else if (Asked == EWants::SetName) { OrderSet(Hero, With.Set); }
	else if (Id == Marrow5 && Choice == 1)
	{
		FRandomStream Rng(static_cast<int32>(Seed(Hero, 0x5E1Fu)));
		for (int32 Index = 0; Index < 3; ++Index)
		{
			FGloamItem Item = GloamRules::RollItem(Rng, FMath::Max(Hero.DeepestFloor, 1), EGloamRarity::Gilded, EGloamSlot::None, Hero.HeroClass);
			Item.Id = FGuid::NewGuid();
			Hero.Pack[FreeCell(Hero)] = Item;
		}
	}
	else if (Id == Marrow5) { Hero.Pack.SetNum(FMath::Max(Hero.Pack.Num(), BigPack)); }

	// The counts of the two paths have done their work.
	if (Id == Pell3)
	{
		for (const EGloamSpell Skill : GloamPaths::Skills())
		{
			Hero.Errands.Remove(PathKey(Skill, 1));
			Hero.Errands.Remove(PathKey(Skill, 2));
		}
	}
	return true;
}

// ---------------------------------------------------------------- Loading

void GloamErrands::Repair(FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	const int32 Deepest = FMath::Max(Hero.DeepestFloor, 1);
	TMap<FName, FGloamErrandState> Kept;
	int32 CarriedNow = 0;
	for (const FErrand& Row : All())
	{
		const FGloamErrandState* Found = Hero.Errands.Find(Row.Id);
		if (!Found) { continue; }
		FGloamErrandState State = *Found;
		State.Stage = FMath::Clamp(State.Stage, static_cast<int32>(Open), static_cast<int32>(Ended));
		State.Choice = FMath::Clamp(State.Choice, 0, 2);
		if (State.Stage == Ended && State.Choice == 0) { State.Stage = Done; State.Have = Row.Need; }      // it has to be chosen again
		if (State.Stage != Ended) { State.Choice = 0; }
		// They open one after another, so nobody is further than the first one that has not ended.
		const FGloamErrandState* Before = Row.Number > 1 ? Kept.Find(IdOf(Row.Who, Row.Number - 1)) : nullptr;
		if (Row.Number > 1 && (!Before || Before->Stage != Ended)) { State = FGloamErrandState(); }
		State.SinceFloor = FMath::Clamp(State.SinceFloor, 0, Deepest);
		if (State.Stage == Ended) { State.Have = FMath::Max(State.Have, 0); }
		else { State.Have = FMath::Clamp(State.Have, 0, Row.Need); }
		if (State.Stage == Carried && !Row.bBring && State.Have >= Row.Need) { State.Stage = Done; }
		if (State.Stage == Carried || State.Stage == Done)
		{
			if (++CarriedNow > MostCarried && State.Stage == Carried) { State.Stage = Open; }
		}
		Kept.Add(Row.Id, State);
	}

	// The notes beside them.
	const bool bPathsCount = StageOf(Hero, Pell3) != Ended;
	bool bSkill = false;
	bool bSet = false;
	for (const TPair<FName, FGloamErrandState>& Pair : Hero.Errands)
	{
		const FString Key = Pair.Key.ToString();
		if (Key.StartsWith(SkillNote))
		{
			const EGloamSpell Skill = SpellOf(Key.RightChop(FCString::Strlen(SkillNote)));
			const FGloamErrandState* Own = Kept.Find(Pell3);
			if (bSkill || Skill == EGloamSpell::None || !Own || Own->Stage != Ended || Own->Choice != 2) { continue; }
			bSkill = true;
			FGloamErrandState Note;
			Note.Stage = Ended;
			Note.Have = 1;
			Kept.Add(Pair.Key, Note);
		}
		else if (Key.StartsWith(PathNote))
		{
			FString Word;
			FString Path;
			if (!bPathsCount || !Key.RightChop(FCString::Strlen(PathNote)).Split(TEXT("."), &Word, &Path)) { continue; }
			const EGloamSpell Skill = SpellOf(Word);
			const int32 Which = FCString::Atoi(*Path);
			if (Skill == EGloamSpell::None || (Which != 1 && Which != 2) || Pair.Value.Have <= 0) { continue; }
			FGloamErrandState Note;
			Note.Have = FMath::Min(Pair.Value.Have, PathNeed);
			Kept.Add(PathKey(Skill, Which), Note);
		}
		else if (Key == CoatNote)                       // may be another hero's coat, so it does not ask for this one's errand
		{
			FGloamErrandState Note;
			Note.Stage = Ended;
			Kept.Add(Pair.Key, Note);
		}
		else if (Key.StartsWith(SetNote))
		{
			const FGloamErrandState* Own = Kept.Find(Marrow4);
			if (bSet || !Own || Own->Stage != Ended || Own->Choice != 2 || !GloamRules::FindSet(FName(*Key.RightChop(FCString::Strlen(SetNote))))) { continue; }
			bSet = true;
			FGloamErrandState Note;
			Note.Stage = Ended;
			Kept.Add(Pair.Key, Note);
		}
	}
	Hero.Errands = MoveTemp(Kept);

	// A count that was reached just before the file was written.
	if (IsCarried(Hero, Pell3) && HaveOf(Hero, Pell3) >= PathNeed * 2) { Hero.Errands.FindChecked(Pell3).Stage = Done; }
	if (FGloamErrandState* Two = Hero.Errands.Find(Pell3); Two && Two->Stage == Done && BestPathSkill(Hero) == EGloamSpell::None) { Two->Stage = Carried; Two->Have = 0; }
}

// ---------------------------------------------------------------- Orla

bool GloamErrands::ShowsSecrets(const FGloamHeroSave& Hero, int32 Floor)
{
	return Floor > 0 && Floor % GloamConst::BossEvery == 1 && GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Orla1, 1);
}

bool GloamErrands::ShowsHatch(const FGloamHeroSave& Hero, int32 Floor)
{
	return Floor > 0 && Floor % GloamConst::BossEvery == 3 && GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Orla1, 2);
}

float GloamErrands::CrossingKeeps(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Orla2, 1) ? 0.5f : 0.f; }
bool GloamErrands::CrossesAt(const FGloamHeroSave& Hero, int32 Step) { return Step == 3 || (Step == 2 && GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Orla2, 2)); }
float GloamErrands::RoadLuck(const FGloamHeroSave& Hero, EGloamRoad Road) { return Road == EGloamRoad::Gilded && GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Orla3, 1) ? 0.10f : 0.f; }

bool GloamErrands::OmenRests(const FGloamHeroSave& Hero, EGloamRoad Road, int32 Floor)
{
	return Road == EGloamRoad::Gilded && Floor > 0 && Floor % GloamConst::BossEvery == 1 && GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Orla3, 2);
}

bool GloamErrands::LightsFirstRoom(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Orla4, 1); }
float GloamErrands::FreshXp(const FGloamHeroSave& Hero, bool bFirstFloorOut) { return bFirstFloorOut && GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Orla4, 2) ? 1.08f : 1.f; }
bool GloamErrands::SeesNextRoads(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Orla5, 1); }

bool GloamErrands::MayRedraw(const FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	return Has(Hero, Orla5, 2) && Memory(Hero, Orla5) != Clock(Hero);
}

bool GloamErrands::NoteRedrawn(FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	return MayRedraw(Hero) && Remember(Hero, Orla5, Clock(Hero));
}

// ---------------------------------------------------------------- Bram

int32 GloamErrands::RaiseCost(const FGloamHeroSave& Hero, const FGloamItem& Item, int32 ToLevel)
{
	const int32 Plain = GloamRules::RaiseCost(Item, ToLevel);
	const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
	const bool bBody = Base && (Base->Slot == EGloamSlot::Helmet || Base->Slot == EGloamSlot::Chest || Base->Slot == EGloamSlot::Gloves || Base->Slot == EGloamSlot::Boots);
	const double Share = (GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Bram1, 1) ? 0.85 : 1.0) * (bBody ? GloamHome::ArmorRaiseShare(Hero) : 1.f);
	return Plain > 0 && Share < 1.0 ? FMath::Max(1, FMath::RoundToInt32(Plain * Share)) : Plain;
}

int32 GloamErrands::RerollCost(const FGloamHeroSave& Hero, const FGloamItem& Item)
{
	const int32 Plain = GloamRules::RerollCost(Item);
	return Plain > 0 && GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Bram1, 2) ? FMath::Max(1, FMath::RoundToInt32(Plain * 0.85)) : Plain;
}

float GloamErrands::OneMoreLine(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Bram2, 1) ? 0.25f : 0.f; }

int32 GloamErrands::SalvageWorth(const FGloamHeroSave& Hero, const FGloamItem& Item)
{
	const int32 Plain = GloamRules::SalvageValue(Item);
	const double Share = GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Bram2, 2) ? 1.15 : 1.0;
	return Share > 1.0 ? FMath::CeilToInt32(Plain * Share) : Plain;       // rounded up, or it would do nothing for small things
}

bool GloamErrands::DoorShieldWaits(const FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	return Has(Hero, Bram3, 1) && Memory(Hero, Bram3) == 0;
}

bool GloamErrands::NoteDoorShield(FGloamHeroSave& Hero) { return DoorShieldWaits(Hero) && GloamErrandsLocal::Remember(Hero, GloamErrandsLocal::Bram3, 1); }

FGloamItem GloamErrands::DoorShield(const FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	return Rolled(TEXT("BailiffsDoor"), EGloamRarity::Gilded, FMath::Max(Hero.DeepestFloor, 1), Seed(Hero, 0xD00Eu), Hero.HeroClass);
}

// Three things nobody finds by chance: FindBase knows them, the lists that are rolled from do not.
const FGloamItemBase* GloamErrands::OwnBase(FName Id)
{
	static const TArray<FGloamItemBase> Rows = []()
	{
		TArray<FGloamItemBase> Out;
		const auto Put = [&Out](const TCHAR* Name, EGloamSlot Slot, const FText& Label, EGloamStat FirstStat, float FirstValue, EGloamStat SecondStat, float SecondValue, const TCHAR* Held)
		{
			FGloamItemBase& Row = Out.AddDefaulted_GetRef();
			Row.Id = FName(Name);
			Row.Slot = Slot;
			Row.Name = Label;
			Row.HeldMesh = Held ? FName(Held) : NAME_None;
			FGloamAffix& One = Row.Stats.AddDefaulted_GetRef();
			One.Stat = FirstStat;
			One.Value = FirstValue;
			FGloamAffix& Two = Row.Stats.AddDefaulted_GetRef();
			Two.Stat = SecondStat;
			Two.Value = SecondValue;
		};
		using S = EGloamStat;
		Put(TEXT("BailiffsDoor"), EGloamSlot::Offhand, LOCTEXT("BailiffsDoor", "Bailiff's Door"), S::Armour, 11.f, S::Health, 9.f, TEXT("SM_BailiffDoor"));
		Put(TEXT("ShutterHelm"), EGloamSlot::Helmet, LOCTEXT("ShutterHelm", "Shutter Helm"), S::Armour, 7.f, S::Health, 4.f, nullptr);
		Put(TEXT("ShutterCoat"), EGloamSlot::Chest, LOCTEXT("ShutterCoat", "Shutter Coat"), S::Armour, 11.f, S::Health, 5.f, nullptr);
		Put(TEXT("ShutterGloves"), EGloamSlot::Gloves, LOCTEXT("ShutterGloves", "Shutter Gloves"), S::Armour, 4.f, S::Health, 4.f, nullptr);
		Put(TEXT("ShutterBoots"), EGloamSlot::Boots, LOCTEXT("ShutterBoots", "Shutter Boots"), S::Armour, 5.f, S::Health, 4.f, nullptr);
		return Out;
	}();
	return Rows.FindByPredicate([Id](const FGloamItemBase& Row) { return Row.Id == Id; });
}

FName GloamErrands::LooksLike(FName Base)
{
	static const TMap<FName, FName> Likes =
	{
		{ FName(TEXT("BailiffsDoor")), FName(TEXT("TowerPlate")) }, { FName(TEXT("ShutterHelm")), FName(TEXT("BarnacleHelm")) },
		{ FName(TEXT("ShutterCoat")), FName(TEXT("BoilerplateCoat")) }, { FName(TEXT("ShutterGloves")), FName(TEXT("HaulersGauntlets")) },
		{ FName(TEXT("ShutterBoots")), FName(TEXT("LeadSoles")) },
	};
	const FName* Like = Likes.Find(Base);
	return Like ? *Like : Base;
}

bool GloamErrands::SellsProofCoat(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Bram3, 2); }

FGloamItem GloamErrands::ProofCoat(const FGloamHeroSave& Hero, EGloamSlot Slot)
{
	using namespace GloamErrandsLocal;
	const FName Base = ProofBase(Slot);
	if (Base.IsNone() || !SellsProofCoat(Hero)) { return FGloamItem(); }
	return Rolled(Base, EGloamRarity::Gilded, FMath::Max(Hero.DeepestFloor, 1), Seed(Hero, 0xC0A7u + GloamIndex(Slot) * 101u + static_cast<uint32>(Memory(Hero, Bram3)) * 7919u), Hero.HeroClass);
}

int32 GloamErrands::ProofCoatPrice(const FGloamHeroSave& Hero, EGloamSlot Slot) { return GloamRules::BuyPrice(ProofCoat(Hero, Slot)); }

bool GloamErrands::BuyProofCoat(FGloamHeroSave& Hero, EGloamSlot Slot)
{
	using namespace GloamErrandsLocal;
	FGloamItem Item = ProofCoat(Hero, Slot);
	const int32 Price = GloamRules::BuyPrice(Item);
	const int32 Cell = FreeCell(Hero);
	if (!Item.IsValid() || Price <= 0 || Hero.Filings < Price || Cell == INDEX_NONE) { return false; }
	Pay(Hero, -static_cast<int64>(Price));
	Item.Id = FGuid::NewGuid();
	Hero.Pack[Cell] = Item;
	Remember(Hero, Bram3, FMath::Min(Memory(Hero, Bram3) + 1, NoteMost));
	return true;
}

bool GloamErrands::IsShotProof(const FGloamItem& Item)
{
	static const FName Proof[] = { TEXT("ShutterHelm"), TEXT("ShutterCoat"), TEXT("ShutterGloves"), TEXT("ShutterBoots") };
	for (const FName Base : Proof) { if (Item.Base == Base) { return true; } }
	return false;
}

float GloamErrands::ShotScale(const FGloamHeroSave& Hero)
{
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { if (IsShotProof(Pair.Value)) { return 0.9f; } }
	return 1.f;
}

int32 GloamErrands::PartsLess(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Bram4, 2) ? 1 : 0; }

int32 GloamErrands::SignOf(const FGloamItem& Item) { return FMath::Max(1, static_cast<int32>(GetTypeHash(Item.Id) & 0x7FFFFFFFu)); }

bool GloamErrands::IsSigned(const FGloamHeroSave& Hero, const FGloamItem& Item)
{
	using namespace GloamErrandsLocal;
	return Item.IsValid() && Has(Hero, Bram5, 1) && Memory(Hero, Bram5) == SignOf(Item);
}

// ---------------------------------------------------------------- Pell

float GloamErrands::JoinSkips(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Pell1, 1) ? 0.10f : 0.f; }

int32 GloamErrands::GrindPrice(const FGloamHeroSave& Hero, EGloamLens Kind, int32 Quality)
{
	const int32 Plain = GloamRules::GrindPrice(Quality);
	const bool bColoured = GloamRules::Lens(Kind).Element != EGloamElement::Count;
	return bColoured && GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Pell1, 2) ? FMath::Max(1, Plain / 2) : Plain;
}

float GloamErrands::HeronWait(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Pell2, 2) ? 0.5f : 0.f; }
bool GloamErrands::PathsAnywhere(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Pell3, 1); }

int32 GloamErrands::MoreRank(const FGloamHeroSave& Hero, EGloamSpell Skill)
{
	using namespace GloamErrandsLocal;
	if (Skill == EGloamSpell::None || !Has(Hero, Pell3, 2)) { return 0; }
	return Hero.Errands.Contains(SkillKey(Skill)) ? 1 : 0;
}

bool GloamErrands::GrindsTwo(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Pell4, 1); }

EGloamLens GloamErrands::SecondLens(const FGloamHeroSave& Hero, EGloamLens First)
{
	// Goes by the purse and the kills, as a reforge does: loading again gives the same one.
	constexpr int32 Kinds = static_cast<int32>(EGloamLens::Count) - 1;
	FRandomStream Rng(static_cast<int32>(GloamErrandsLocal::Seed(Hero, HashCombine(GetTypeHash(Hero.Filings), GetTypeHash(Hero.Kills)))));
	const int32 At = (FMath::Clamp(GloamIndex(First), 1, Kinds) - 1 + Rng.RandRange(1, Kinds - 1)) % Kinds;      // never the same kind
	return static_cast<EGloamLens>(At + 1);
}

float GloamErrands::FireHealth(const FGloamHeroSave& Hero) { return Hero.MooringVisits > 0 && GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Pell4, 2) ? 0.05f : 0.f; }
int32 GloamErrands::TrayRoom(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Pell5, 2) ? BigTray : GloamConst::LensTray; }

// ---------------------------------------------------------------- Marrow

int32 GloamErrands::MoreOffers(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Marrow1, 1) ? 2 : 0; }

namespace GloamErrandsLocal
{
	bool FreeThisStretch(const FGloamHeroSave& Hero) { return Has(Hero, Marrow1, 2) && Memory(Hero, Marrow1) != Clock(Hero); }
	bool OwesOne(const FGloamHeroSave& Hero) { return Has(Hero, Marrow3, 2) && Memory(Hero, Marrow3) == 0; }
}

bool GloamErrands::OfferIsFree(const FGloamHeroSave& Hero, bool bAtHome)
{
	return bAtHome && (GloamErrandsLocal::FreeThisStretch(Hero) || GloamErrandsLocal::OwesOne(Hero));
}

int32 GloamErrands::OfferPrice(const FGloamHeroSave& Hero, int32 Price, bool bAtHome)
{
	if (const float Bargained = GloamTrades::PriceShare(Hero.Trades); Price > 0 && Bargained < 1.f) { Price = FMath::Max(1, FMath::FloorToInt32(double(Price) * Bargained)); }
	if (!bAtHome || Price <= 0) { return Price; }
	if (OfferIsFree(Hero, true)) { return 0; }
	return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Bram4, 1) ? FMath::Max(1, FMath::FloorToInt32(Price * 0.95)) : Price;
}

bool GloamErrands::NoteBought(FGloamHeroSave& Hero, bool bAtHome)
{
	using namespace GloamErrandsLocal;
	if (!bAtHome) { return false; }
	if (FreeThisStretch(Hero)) { return Remember(Hero, Marrow1, Clock(Hero)); }        // comes again, so it goes first
	return OwesOne(Hero) && Remember(Hero, Marrow3, 1);
}

bool GloamErrands::BuysItems(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Marrow2, 1); }
int32 GloamErrands::SellWorth(const FGloamHeroSave& Hero, const FGloamItem& Item) { return BuysItems(Hero) ? 2 * GloamRules::SalvageValue(Item) : 0; }

bool GloamErrands::Sell(FGloamHeroSave& Hero, int32 PackIndex)
{
	if (!Hero.Pack.IsValidIndex(PackIndex)) { return false; }
	FGloamItem& Item = Hero.Pack[PackIndex];
	const int32 Worth = SellWorth(Hero, Item);
	if (!Item.IsValid() || Item.bLocked || IsSigned(Hero, Item) || Worth <= 0) { return false; }
	Item.Clear();
	GloamErrandsLocal::Pay(Hero, Worth);
	return true;
}

bool GloamErrands::Betters(const FGloamHeroSave& Hero, FGloamItem& Item)
{
	using namespace GloamErrandsLocal;
	if (!Item.IsValid() || !Has(Hero, Marrow2, 2)) { return false; }
	const EGloamRarity Next = Item.Rarity == EGloamRarity::Plain ? EGloamRarity::Etched : Item.Rarity == EGloamRarity::Etched ? EGloamRarity::Gilded
		: Item.Rarity == EGloamRarity::Gilded ? EGloamRarity::Storied : EGloamRarity::Count;
	if (Next == EGloamRarity::Count) { return false; }
	FRandomStream Rng(static_cast<int32>(Seed(Hero, PrintOf(Item))));
	if (Rng.GetFraction() >= 0.15f) { return false; }
	const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
	if (!Base) { return false; }
	// The same thing again if it can be had, else another one for the same place.
	FGloamItem Better;
	for (int32 Try = 0; Try < 120; ++Try)
	{
		FGloamItem Found = GloamRules::RollItem(Rng, Item.ItemLevel, Next, Base->Slot, Hero.HeroClass);
		if (!Found.IsValid()) { return false; }
		if (!Better.IsValid() || Found.Base == Item.Base) { Better = Found; }
		if (Better.Base == Item.Base) { break; }
	}
	Better.Id = Item.Id;
	Item = Better;
	return true;
}

bool GloamErrands::WearsCoat(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Marrow3, 1); }

bool GloamErrands::CoatOn(const FGloamHeroSave& Hero) { return Hero.Errands.Contains(FName(GloamErrandsLocal::CoatNote)); }

bool GloamErrands::SetCoat(FGloamHeroSave& Hero, bool bOn)
{
	const FName Key(GloamErrandsLocal::CoatNote);
	if (CoatOn(Hero) == bOn) { return false; }
	if (!bOn) { Hero.Errands.Remove(Key); return true; }
	FGloamErrandState Note;
	Note.Stage = Ended;
	Hero.Errands.Add(Key, Note);
	return true;
}

TArray<GloamErrands::FPartOffer> GloamErrands::PartOffers(const FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	TArray<FPartOffer> Out;
	if (!Has(Hero, Marrow4, 1)) { return Out; }
	// Only what grows where the hero has been, and what is carried by foes that live there.
	TArray<EGloamPart> Known;
	const int32 Deepest = FMath::Clamp(Hero.DeepestFloor, 1, 200);
	for (int32 Floor = 1; Floor <= Deepest; Floor += GloamConst::BossEvery)
	{
		const EGloamPart Part = GloamParts::OfRegion(GloamChart::BiomeAt(Hero, Floor));
		if (Part != EGloamPart::None) { Known.AddUnique(Part); }
	}
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
	{
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(Index);
		const EGloamPart Part = GloamParts::OfFoe(Kind);
		if (Part != EGloamPart::None && GloamRules::Foe(Kind).MinFloor <= Deepest) { Known.AddUnique(Part); }
	}
	FRandomStream Rng(static_cast<int32>(Seed(Hero, 0xBA17u + static_cast<uint32>(Clock(Hero)) * 31u)));
	const int32 Now = Memory(Hero, Marrow4);
	const int32 Sold = Now / 8 == Clock(Hero) ? Now % 8 : 0;
	FGloamItem Measure;                                 // prices follow the depth as those of things do
	Measure.Base = TEXT("CogRing");
	Measure.Rarity = EGloamRarity::Etched;
	Measure.ItemLevel = Deepest;
	const int32 One = FMath::Max(1, FMath::RoundToInt32(GloamRules::BuyPrice(Measure) * 0.5f));
	while (Out.Num() < PartKinds && Known.Num() > 0)
	{
		const int32 At = Rng.RandHelper(Known.Num());
		FPartOffer& Offer = Out.AddDefaulted_GetRef();
		Offer.Part = Known[At];
		Offer.Count = GloamParts::GroupOf(Offer.Part) == GloamParts::EGroup::Region ? Rng.RandRange(3, 4) : Rng.RandRange(1, 2);
		Offer.Price = One * Offer.Count;
		if (Has(Hero, Bram4, 1)) { Offer.Price = FMath::Max(1, FMath::FloorToInt32(Offer.Price * 0.95)); }
		Offer.bSold = (Sold & (1 << (Out.Num() - 1))) != 0;
		Known.RemoveAt(At);
	}
	return Out;
}

bool GloamErrands::BuyParts(FGloamHeroSave& Hero, int32 Index)
{
	using namespace GloamErrandsLocal;
	const TArray<FPartOffer> Offers = PartOffers(Hero);
	if (!Offers.IsValidIndex(Index) || Offers[Index].bSold || Hero.Filings < Offers[Index].Price) { return false; }
	Pay(Hero, -static_cast<int64>(Offers[Index].Price));
	GloamParts::Add(Hero, Offers[Index].Part, Offers[Index].Count);
	const int32 Now = Memory(Hero, Marrow4);
	const int32 Sold = Now / 8 == Clock(Hero) ? Now % 8 : 0;
	Remember(Hero, Marrow4, Clock(Hero) * 8 + (Sold | (1 << Index)));
	return true;
}

FName GloamErrands::SetOrdered(const FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	if (!Has(Hero, Marrow4, 2)) { return NAME_None; }
	for (const TPair<FName, FGloamErrandState>& Pair : Hero.Errands)
	{
		const FString Key = Pair.Key.ToString();
		if (Key.StartsWith(SetNote)) { return FName(*Key.RightChop(FCString::Strlen(SetNote))); }
	}
	return NAME_None;
}

bool GloamErrands::OrderSet(FGloamHeroSave& Hero, FName Set)
{
	using namespace GloamErrandsLocal;
	const FGloamSetInfo* Wanted = GloamRules::FindSet(Set);
	if (!Wanted || !Has(Hero, Marrow4, 2) || (Wanted->ClassMask & GloamRulesInner::ClassBit(Hero.HeroClass)) == 0 || SetOrdered(Hero) == Set) { return false; }
	for (auto It = Hero.Errands.CreateIterator(); It; ++It)
	{
		if (It.Key().ToString().StartsWith(SetNote)) { It.RemoveCurrent(); }
	}
	FGloamErrandState Note;
	Note.Stage = Ended;
	Hero.Errands.Add(FName(*(SetNote + Set.ToString())), Note);
	return true;
}

bool GloamErrands::PieceWaits(const FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	return !SetOrdered(Hero).IsNone() && Memory(Hero, Marrow4) != Clock(Hero);
}

FGloamItem GloamErrands::PieceOffer(const FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	const FGloamSetInfo* Set = PieceWaits(Hero) ? GloamRules::FindSet(SetOrdered(Hero)) : nullptr;
	if (!Set || Set->Pieces.Num() == 0) { return FGloamItem(); }
	// A piece the hero does not have yet, as long as there is one.
	const int32 From = Clock(Hero) % Set->Pieces.Num();
	FName Base = Set->Pieces[From];
	for (int32 Step = 0; Step < Set->Pieces.Num(); ++Step)
	{
		const FName Piece = Set->Pieces[(From + Step) % Set->Pieces.Num()];
		if (!HasPiece(Hero, Set->Id, Piece)) { Base = Piece; break; }
	}
	const uint32 Salt = Seed(Hero, 0x5E7u + static_cast<uint32>(Clock(Hero)) * 131u + FCrc::StrCrc32(*Base.ToString()));
	FRandomStream Rng(static_cast<int32>(Salt));
	FGloamItem Item = GloamRulesInner::PlainItem(Base, FMath::Max(Hero.DeepestFloor, 1));
	if (!Item.IsValid()) { return Item; }
	Item.Id = SameId(Rng);
	Item.Rarity = EGloamRarity::Matched;
	Item.Set = Set->Id;
	GloamRulesInner::RollAffixes(Rng, Item, Hero.HeroClass);
	return Item;
}

bool GloamErrands::BuyPiece(FGloamHeroSave& Hero)
{
	using namespace GloamErrandsLocal;
	FGloamItem Item = PieceOffer(Hero);
	const int32 Price = OfferPriceOfPiece(Hero, Item);
	const int32 Cell = FreeCell(Hero);
	if (!Item.IsValid() || Hero.Filings < Price || Cell == INDEX_NONE) { return false; }
	Pay(Hero, -static_cast<int64>(Price));
	Item.Id = FGuid::NewGuid();
	Hero.Pack[Cell] = Item;
	GloamCraft::NoteSet(Hero, Item);                // Bram can make more of it from now on, also when this one is gone
	Remember(Hero, Marrow4, Clock(Hero));
	return true;
}

int32 GloamErrands::OfferPriceOfPiece(const FGloamHeroSave& Hero, const FGloamItem& Item)
{
	const int32 Price = GloamRules::BuyPrice(Item);
	return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Bram4, 1) ? FMath::FloorToInt32(Price * 0.95) : Price;
}

int32 GloamErrands::PackRoom(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Marrow5, 2) ? BigPack : GloamConst::PackSize; }

// ---------------------------------------------------------------- Tobit

int32 GloamErrands::DiveAhead(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Tobit1, 1) ? 2 : 0; }
int32 GloamErrands::StashRoom(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Tobit1, 2) ? BigStash : GloamConst::StashSize; }
float GloamErrands::BossStagger(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Tobit2, 1) ? 1.10f : 1.f; }
float GloamErrands::BellBrings(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Tobit2, 2) ? 0.30f : 0.f; }
float GloamErrands::FriendUpSeconds(const FGloamHeroSave& Hero, float Plain) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Tobit3, 1) ? FMath::Min(Plain, 20.f) : Plain; }
float GloamErrands::MoreBreath(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Tobit3, 2) ? 15.f : 0.f; }

float GloamErrands::BareRing(const FGloamHeroSave& Hero)
{
	if (!GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Tobit4, 1)) { return 0.f; }
	const FGloamItem* Left = Hero.Worn.Find(EGloamSlot::RingLeft);
	const FGloamItem* Right = Hero.Worn.Find(EGloamSlot::RingRight);
	return Left && Left->IsValid() && Right && Right->IsValid() ? 0.f : 0.06f;
}

float GloamErrands::TonicScale(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Tobit4, 2) ? 1.10f : 1.f; }

bool GloamErrands::TobitWaits(const FGloamHeroSave& Hero, int32 Floor)
{
	using namespace GloamErrandsLocal;
	return Floor > 0 && Floor % GloamConst::BossEvery == 0 && Has(Hero, Tobit5, 1) && Memory(Hero, Tobit5) != Clock(Hero);
}

bool GloamErrands::NoteTobitCame(FGloamHeroSave& Hero, int32 Floor)
{
	using namespace GloamErrandsLocal;
	return TobitWaits(Hero, Floor) && Remember(Hero, Tobit5, Clock(Hero));
}

int32 GloamErrands::MoreTonics(const FGloamHeroSave& Hero) { return GloamErrandsLocal::Has(Hero, GloamErrandsLocal::Tobit5, 2) ? 1 : 0; }

void GloamErrands::Lasting(const FGloamHeroSave& Hero, float& InOutDamage, float& InOutHealth)
{
	InOutDamage += BareRing(Hero);
	InOutHealth += FireHealth(Hero);
	if (MoreBreath(Hero) > 0.f) { InOutHealth += 0.04f; }         // breath is worth health where the floor is dry
}

#undef LOCTEXT_NAMESPACE

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamErrandsDeepStockTest, "Gloamdelve.Errands.DeepStock",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamErrandsDeepStockTest::RunTest(const FString&)
{
	using GloamErrandsLocal::AffixKey;
	TestEqual(TEXT("Ordinary rolls keep their old key"), AffixKey(123.25f), GetTypeHash(12325));
	TestEqual(TEXT("A large key still within int32 stays exact"), AffixKey(15000000.f), GetTypeHash(1500000000));
	for (const int32 Level : { 360, 900 })
	{
		const float Scale = GloamRules::ItemDefence(Level);
		TestTrue(TEXT("Even minimum health exceeds the old hundredths range"), 8.0 * Scale * 100.0 > MAX_int32);
		TestTrue(TEXT("Different deep health rolls keep different keys"), AffixKey(8.f * Scale) != AffixKey(16.f * Scale));
	}
	return true;
}
#endif
