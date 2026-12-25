#include "Rules/GloamForge.h"

#include "GloamRules.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamBirthright.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamParts.h"
#include "Misc/Crc.h"

#define LOCTEXT_NAMESPACE "GloamForge"

namespace GloamForge
{
	namespace Notes
	{
		const FName Core(TEXT("Core"));
		const FName Feat(TEXT("Feat"));
		const FName Ending(TEXT("Ending"));
		const FName Curse(TEXT("Curse"));
		const FName Turned(TEXT("Turned"));
		const FName Story(TEXT("Story"));
		const FName Speaks(TEXT("Speaks"));
	}
}

namespace GloamForgeLocal
{
	struct FTemperRow
	{
		EGloamRarity Rarity;
		int32 Lines;
		int32 Filings;                              // Quick costs what an Etched pattern costs, Slow three times that
		int32 Parts;                                // from the bag
		int32 Rare;                                 // from the drawer
		float Low;                                  // of the range of a line
		float High;
	};

	const FTemperRow& TemperRow(EGloamTemper Temper)
	{
		static const FTemperRow Rows[] =
		{
			{ EGloamRarity::Etched, 2, 40, 5, 1, 0.2f, 0.55f },
			{ EGloamRarity::Gilded, 3, 120, 9, 2, 0.f, 0.9f },
			{ EGloamRarity::Gilded, 4, 150, 13, 3, 0.f, 0.65f },
		};
		return Rows[FMath::Clamp(GloamIndex(Temper), 0, GloamCount<EGloamTemper>() - 1)];
	}

	// By its letters: the hash of an FName is another one in every run of the game.
	uint32 Letters(FName Name) { return FCrc::StrCrc32(*Name.ToString().ToLower()); }

	FRandomStream StreamOf(const FGloamItem& Item, uint32 Salt)
	{
		uint32 Seed = HashCombine(HashCombine(Item.Id.A, Item.Id.B), HashCombine(Item.Id.C, Item.Id.D));
		return FRandomStream(static_cast<int32>(HashCombine(Seed, Salt)));
	}

	template <typename TRow>
	const TRow* RowNamed(const TArray<TRow>& Rows, FName Id)
	{
		return Id.IsNone() ? nullptr : Rows.FindByPredicate([Id](const TRow& Each) { return Each.Id == Id; });
	}

	FGloamItemNote* NoteIn(FGloamItem& Item, FName Kind, FName Row)
	{
		return Item.Notes.FindByPredicate([Kind, Row](const FGloamItemNote& Each) { return Each.Kind == Kind && Each.Row == Row; });
	}

	void Put(FGloamItem& Item, FName Kind, FName Row, int32 Count = 0)
	{
		FGloamItemNote& Fresh = Item.Notes.AddDefaulted_GetRef();
		Fresh.Kind = Kind;
		Fresh.Row = Row;
		Fresh.Count = Count;
	}

	int32 CountNotes(const FGloamItem& Item, FName Kind)
	{
		int32 Found = 0;
		for (const FGloamItemNote& Each : Item.Notes) { Found += Each.Kind == Kind ? 1 : 0; }
		return Found;
	}

	void AddLine(FGloamItem& Item, FRandomStream& Rng, EGloamHeroClass Who, float Low, float High)
	{
		const TArray<EGloamStat> Open = GloamRulesInner::OpenLines(Item, Who);
		if (Open.Num() == 0)
		{
			return;
		}
		FGloamAffix Line;
		Line.Stat = Open[Rng.RandHelper(Open.Num())];
		Line.Value = GloamRulesInner::AffixAt(Line.Stat, Item.ItemLevel, FMath::Lerp(Low, High, Rng.GetFraction()));
		Item.Affixes.Add(Line);
	}

	void SortLines(FGloamItem& Item)
	{
		Item.Affixes.StableSort([](const FGloamAffix& A, const FGloamAffix& B) { return A.Stat < B.Stat; });
	}

	FGuid IdFrom(FRandomStream& Rng)
	{
		const uint32 A = Rng.GetUnsignedInt();
		const uint32 B = Rng.GetUnsignedInt();
		const uint32 C = Rng.GetUnsignedInt();
		return FGuid(A, B, C, Rng.GetUnsignedInt() | 1u);           // never all zero
	}
}

// ---------------------------------------------------------------- Rows by name

const FGloamCoreRow* GloamForge::Core(FName Id) { return GloamForgeLocal::RowNamed(Cores(), Id); }
const FGloamFeatRow* GloamForge::Feat(FName Id) { return GloamForgeLocal::RowNamed(Feats(), Id); }
const FGloamCurseRow* GloamForge::Curse(FName Id) { return GloamForgeLocal::RowNamed(Curses(), Id); }
const FGloamStoryRow* GloamForge::Story(FName Id) { return GloamForgeLocal::RowNamed(Stories(), Id); }

// ---------------------------------------------------------------- The forge

FText GloamForge::TemperName(EGloamTemper Temper)
{
	switch (Temper)
	{
	case EGloamTemper::Slow: return LOCTEXT("Slow", "Slow");
	case EGloamTemper::Over: return LOCTEXT("Over", "Overheated");
	default:                 return LOCTEXT("Quick", "Quick");
	}
}

FText GloamForge::TemperText(EGloamTemper Temper)
{
	switch (Temper)
	{
	case EGloamTemper::Slow: return LOCTEXT("SlowText", "Three lines, weak to strong. Three times the filings.");
	case EGloamTemper::Over: return LOCTEXT("OverText", "Four lines, middling to strong. One in four comes out cursed: stronger, at a price that can be turned.");
	default:                 return LOCTEXT("QuickText", "Two lines, both middling. No surprises.");
	}
}

int32 GloamForge::LinesOf(EGloamTemper Temper) { return GloamForgeLocal::TemperRow(Temper).Lines; }
EGloamRarity GloamForge::RarityOf(EGloamTemper Temper) { return GloamForgeLocal::TemperRow(Temper).Rarity; }

FName GloamForge::CoreIcon(const FGloamCoreRow& Row)
{
	return Row.Part != EGloamPart::None ? GloamParts::Icon(Row.Part) : FName(*(FString(TEXT("T_Icon_Core_")) + Row.Id.ToString()));
}

int32 GloamForge::HaveCore(const FGloamHeroSave& Hero, const FGloamCoreRow& Row)
{
	return Row.Part != EGloamPart::None ? GloamParts::Have(Hero, Row.Part) : Hero.Forge.Cores.FindRef(Row.Id);
}

void GloamForge::AddCore(FGloamHeroSave& Hero, FName Id, int32 Count)
{
	const FGloamCoreRow* Row = Core(Id);
	if (!Row)
	{
		return;
	}
	if (Row->Part != EGloamPart::None)
	{
		GloamParts::Add(Hero, Row->Part, Count);
		return;
	}
	int32& Have = Hero.Forge.Cores.FindOrAdd(Row->Id);
	Have = FMath::Clamp(Have + Count, 0, static_cast<int32>(DrawerMost));
}

GloamForge::FCost GloamForge::Price(const FGloamHeroSave& Hero, const FPlan& Plan)
{
	const GloamForgeLocal::FTemperRow& Temper = GloamForgeLocal::TemperRow(Plan.Temper);
	const FGloamCoreRow* Row = Core(Plan.Core);
	FCost Cost;
	// The factor of the level comes from GloamCraft, so that both ways of making stay side by side whatever is changed there.
	GloamCraft::FPattern Like;
	Like.Rarity = EGloamRarity::Etched;
	Cost.Filings = FMath::RoundToInt32(static_cast<float>(Temper.Filings) / 40.f * static_cast<float>(GloamCraft::Price(Hero, Like).Filings));
	Cost.Cores = Row && Row->Part == EGloamPart::None ? Temper.Rare : Temper.Parts;
	return Cost;
}

EGloamStat GloamForge::SureStat(FName Frame, const FGloamCoreRow& Row, EGloamHeroClass Who)
{
	const FGloamItemBase* Base = GloamRules::FindBase(Frame);
	if (!Base)
	{
		return EGloamStat::Count;
	}
	const bool bNoRefill = Who == EGloamHeroClass::Bellwarden || Who == EGloamHeroClass::Wickblade;     // their gauge does not come back by itself
	for (const EGloamStat Stat : Row.Stats)
	{
		if ((GloamRulesInner::Affix(Stat).Slots & GloamRulesInner::SlotBit(Base->Slot)) != 0 && !(bNoRefill && Stat == EGloamStat::ManaRegen))
		{
			return Stat;
		}
	}
	return EGloamStat::Count;
}

void GloamForge::SureRange(EGloamTemper Temper, EGloamStat Stat, int32 ItemLevel, float& Low, float& High)
{
	const GloamForgeLocal::FTemperRow& Row = GloamForgeLocal::TemperRow(Temper);
	Low = GloamRulesInner::AffixAt(Stat, ItemLevel, Row.Low);
	High = GloamRulesInner::AffixAt(Stat, ItemLevel, Row.High);
}

bool GloamForge::OpenAt(const FGloamHeroSave& Hero, bool bAtMooring) { return bAtMooring || GloamLife::Has(Hero, EGloamLifeGift::EarlyForge); }

bool GloamForge::MayForge(const FGloamHeroSave& Hero, const FPlan& Plan, FText* OutWhy)
{
	const auto No = [OutWhy](const FText& Why)
	{
		if (OutWhy) { *OutWhy = Why; }
		return false;
	};
	const FGloamItemBase* Base = GloamRules::FindBase(Plan.Frame);
	const FGloamCoreRow* Row = Core(Plan.Core);
	if (!Base || !Base->ForClass(Hero.HeroClass) || Plan.Temper >= EGloamTemper::Count)
	{
		return No(LOCTEXT("WhyFrame", "That cannot be made for you."));
	}
	if (!Row)
	{
		return No(LOCTEXT("WhyCore", "It needs a core."));
	}
	if (!Hero.Pack.ContainsByPredicate([](const FGloamItem& Item) { return !Item.IsValid(); }))
	{
		return No(LOCTEXT("WhyRoom", "The satchel is full."));
	}
	const FCost Cost = Price(Hero, Plan);
	if (const int32 Short = Cost.Cores - HaveCore(Hero, *Row); Short > 0)
	{
		return No(FText::Format(LOCTEXT("WhyMore", "{0} more {1} needed."), Short, Row->Name));
	}
	if (Hero.Filings < Cost.Filings)
	{
		return No(FText::Format(LOCTEXT("WhyFilings", "It costs {0} filings."), GloamRules::ShortNumber(Cost.Filings)));
	}
	return true;
}

FGloamItem GloamForge::Forge(FGloamHeroSave& Hero, const FPlan& Plan)
{
	using namespace GloamForgeLocal;
	if (!MayForge(Hero, Plan))
	{
		return FGloamItem();
	}
	const FGloamCoreRow& Row = *Core(Plan.Core);
	const FTemperRow& Temper = TemperRow(Plan.Temper);
	const FCost Cost = Price(Hero, Plan);
	const bool bAlwaysCursed = GloamBirthright::ForgeIsCursed(Hero);

	// From the hero, the plan and how many pieces came before: loading again gives the same piece, and another one follows it.
	uint32 Seed = HashCombine(GetTypeHash(Hero.HeroSeed), GetTypeHash(Hero.Forge.Forged));
	Seed = HashCombine(Seed, HashCombine(Letters(Plan.Frame), Letters(Row.Id)));
	Seed = HashCombine(Seed, GetTypeHash(GloamIndex(Plan.Temper)));
	FRandomStream Rng(static_cast<int32>(Seed));

	if (Row.Part != EGloamPart::None)
	{
		TMap<EGloamPart, int32> Bill;
		Bill.Add(Row.Part, Cost.Cores);
		if (!GloamParts::Pay(Hero, Bill)) { return FGloamItem(); }
	}
	else
	{
		AddCore(Hero, Row.Id, -Cost.Cores);
	}
	Hero.Filings -= Cost.Filings;
	Hero.Forge.Forged = FMath::Min(Hero.Forge.Forged + 1, 1000000);

	FGloamItem Made;
	Made.Id = IdFrom(Rng);
	Made.Base = Plan.Frame;
	Made.Rarity = Temper.Rarity;
	Made.ItemLevel = GloamCraft::MadeLevel(Hero);
	if (const EGloamStat Sure = SureStat(Plan.Frame, Row, Hero.HeroClass); Sure != EGloamStat::Count)
	{
		FGloamAffix Line;
		Line.Stat = Sure;
		Line.Value = GloamRulesInner::AffixAt(Sure, Made.ItemLevel, FMath::Lerp(Temper.Low, Temper.High, Rng.GetFraction()));
		Made.Affixes.Add(Line);
	}
	for (int32 Tries = Temper.Lines - Made.Affixes.Num(); Tries > 0; --Tries)
	{
		AddLine(Made, Rng, Hero.HeroClass, Temper.Low, Temper.High);
	}
	SortLines(Made);
	Put(Made, Notes::Core, Row.Id);
	GloamRulesInner::NameItem(Made);
	const bool bTooHot = Plan.Temper == EGloamTemper::Over && Rng.RandHelper(OverCursedOneIn) == 0;
	if (bTooHot || bAlwaysCursed)
	{
		PutCurse(Made, Rng, Hero.HeroClass);
	}
	const int32 Cell = Hero.Pack.IndexOfByPredicate([](const FGloamItem& Item) { return !Item.IsValid(); });
	Hero.Pack[Cell] = Made;                                          // MayForge has seen the room
	return Made;
}

// ---------------------------------------------------------------- What a piece carries

const FGloamItemNote* GloamForge::NoteOf(const FGloamItem& Item, FName Kind, int32 Nth) { return GloamArmoury::Note(Item, Kind, Nth); }

const FGloamCoreRow* GloamForge::CoreOf(const FGloamItem& Item)
{
	const FGloamItemNote* Found = NoteOf(Item, Notes::Core);
	return Found ? Core(Found->Row) : nullptr;
}

const FGloamStoryRow* GloamForge::StoryOf(const FGloamItem& Item)
{
	const FGloamItemNote* Found = NoteOf(Item, Notes::Story);
	const FGloamStoryRow* Row = Found ? Story(Found->Row) : nullptr;
	return Row && Row->Base == Item.Base ? Row : nullptr;
}

const FGloamCurseRow* GloamForge::CurseOf(const FGloamItem& Item, bool& bOutTurned)
{
	const FGloamItemNote* Bad = NoteOf(Item, Notes::Curse);
	const FGloamItemNote* Good = Bad ? nullptr : NoteOf(Item, Notes::Turned);
	bOutTurned = Good != nullptr;
	return Bad ? Curse(Bad->Row) : Good ? Curse(Good->Row) : nullptr;
}

bool GloamForge::IsCursed(const FGloamItem& Item)
{
	bool bTurned = false;
	return CurseOf(Item, bTurned) && !bTurned;
}

void GloamForge::Rules(const FGloamItem& Item, TFunctionRef<void(FName, const TArray<FGloamGearRule>&)> Each)
{
	if (!Item.IsValid() || Item.Notes.Num() == 0)
	{
		return;
	}
	if (const FGloamStoryRow* Row = StoryOf(Item)) { Each(Row->Id, Row->Rule); }
	if (const FGloamCoreRow* Row = CoreOf(Item)) { Each(Row->Id, Row->Oddity); }
	bool bTurned = false;
	if (const FGloamCurseRow* Row = CurseOf(Item, bTurned)) { Each(Row->Id, bTurned ? Row->Turned : Row->Price); }
	const int32 Most = EndingsFor(Item);
	for (int32 Nth = 0; Nth < Most; ++Nth)
	{
		const FGloamItemNote* Found = NoteOf(Item, Notes::Ending, Nth);
		const FGloamFeatRow* Row = Found ? Feat(Found->Row) : nullptr;
		if (Row) { Each(Row->Id, Row->Endings[FMath::Clamp(Found->Count, 0, 1)]); }
	}
}

namespace GloamForgeLocal
{
	// What a piece can say, and how much of each sort is heard of all that is worn. An unturned curse is no voice: its price always works.
	enum class ESort : uint8 { Core, Deed, Story, Turned, Count };
	constexpr int32 HeardMost[] = { 1, 1, GloamForge::StoriesHeard, GloamForge::TurnedHeard };

	struct FTold
	{
		ESort Sort = ESort::Core;
		FName Row;
		const TArray<FGloamGearRule>* Rule = nullptr;
		EGloamSlot At = EGloamSlot::None;
		bool bAsked = false;
	};
	using FTolds = TArray<FTold, TInlineAllocator<8>>;

	bool IsAsked(const FGloamItem& Item, FName Row)
	{
		return Item.Notes.ContainsByPredicate([Row](const FGloamItemNote& Each) { return Each.Kind == GloamForge::Notes::Speaks && Each.Row == Row; });
	}

	void VoicesOf(const FGloamItem& Item, EGloamSlot At, FTolds& Out)
	{
		using namespace GloamForge;
		if (!Item.IsValid() || Item.Notes.Num() == 0) { return; }
		const auto Add = [&Item, At, &Out](ESort Sort, FName Row, const TArray<FGloamGearRule>& Rule) { Out.Add({ Sort, Row, &Rule, At, IsAsked(Item, Row) }); };
		if (const FGloamStoryRow* Row = StoryOf(Item)) { Add(ESort::Story, Row->Id, Row->Rule); }
		if (const FGloamCoreRow* Row = CoreOf(Item)) { Add(ESort::Core, Row->Id, Row->Oddity); }
		for (int32 Nth = 0; Nth < EndingsFor(Item); ++Nth)
		{
			const FGloamItemNote* Found = NoteOf(Item, Notes::Ending, Nth);
			if (const FGloamFeatRow* Row = Found ? Feat(Found->Row) : nullptr) { Add(ESort::Deed, Row->Id, Row->Endings[FMath::Clamp(Found->Count, 0, 1)]); }
		}
		bool bTurned = false;
		if (const FGloamCurseRow* Row = CurseOf(Item, bTurned); Row && bTurned) { Add(ESort::Turned, Row->Id, Row->Turned); }
	}

	// Those that are heard: first what was asked for, then in the order of the places, because that of a map says nothing.
	FTolds HeardOf(const FGloamHeroSave& Hero)
	{
		FTolds All;
		for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
		{
			if (const FGloamItem* Item = Hero.Worn.Find(static_cast<EGloamSlot>(Index))) { VoicesOf(*Item, static_cast<EGloamSlot>(Index), All); }
		}
		FTolds Out;
		int32 Heard[static_cast<int32>(ESort::Count)] = {};
		for (const bool bAsked : { true, false })
		{
			for (const FTold& Each : All)
			{
				const int32 Sort = static_cast<int32>(Each.Sort);
				if (Each.bAsked == bAsked && Heard[Sort] < HeardMost[Sort]) { ++Heard[Sort]; Out.Add(Each); }
			}
		}
		return Out;
	}

	bool IsHeard(const FTolds& Heard, const FTold& One)
	{
		return Heard.ContainsByPredicate([&One](const FTold& Each) { return Each.At == One.At && Each.Sort == One.Sort && Each.Row == One.Row; });
	}
}

void GloamForge::WornRules(const FGloamHeroSave& Hero, TFunctionRef<void(FName, const TArray<FGloamGearRule>&)> Each)
{
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
	{
		bool bTurned = false;
		const FGloamCurseRow* Row = Pair.Value.IsValid() ? CurseOf(Pair.Value, bTurned) : nullptr;
		if (Row && !bTurned) { Each(Row->Id, Row->Price); }
	}
	for (const GloamForgeLocal::FTold& One : GloamForgeLocal::HeardOf(Hero)) { Each(One.Row, *One.Rule); }
}

int32 GloamForge::VoicesIn(const FGloamItem& Item)
{
	GloamForgeLocal::FTolds All;
	GloamForgeLocal::VoicesOf(Item, EGloamSlot::None, All);
	return All.Num();
}

GloamForge::FVoice GloamForge::VoiceOf(const FGloamHeroSave& Hero, EGloamSlot Slot)
{
	FVoice Out;
	const FGloamItem* Item = Hero.Worn.Find(Slot);
	if (!Item) { return Out; }
	Out.Has = VoicesIn(*Item);
	for (const GloamForgeLocal::FTold& One : GloamForgeLocal::HeardOf(Hero)) { Out.Works += One.At == Slot ? 1 : 0; }
	return Out;
}

bool GloamForge::Speak(FGloamHeroSave& Hero, EGloamSlot Slot, FName Row)
{
	using namespace GloamForgeLocal;
	FGloamItem* Item = Hero.Worn.Find(Slot);
	if (!Item || Row.IsNone())
	{
		return false;
	}
	FTolds Own;
	VoicesOf(*Item, Slot, Own);
	const FTold* Wanted = Own.FindByPredicate([Row](const FTold& Each) { return Each.Row == Row; });
	if (!Wanted)
	{
		return false;
	}
	// It takes the place of another of its sort. Where two are heard, the first one that was asked for before stays.
	const ESort Sort = Wanted->Sort;
	int32 Others = 0;
	for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
	{
		const EGloamSlot At = static_cast<EGloamSlot>(Index);
		FGloamItem* Worn = Hero.Worn.Find(At);
		if (!Worn) { continue; }
		FTolds Its;
		VoicesOf(*Worn, At, Its);
		for (const FTold& Each : Its)
		{
			if (Each.Sort != Sort || !Each.bAsked) { continue; }
			const bool bStays = !(At == Slot && Each.Row == Row) && ++Others < HeardMost[static_cast<int32>(Sort)];
			if (!bStays) { Worn->Notes.RemoveAll([&Each](const FGloamItemNote& Note) { return Note.Kind == Notes::Speaks && Note.Row == Each.Row; }); }
		}
	}
	Put(*Item, Notes::Speaks, Row);
	return true;
}

FName GloamForge::SpeakNext(FGloamHeroSave& Hero, EGloamSlot Slot)
{
	using namespace GloamForgeLocal;
	const FGloamItem* Item = Hero.Worn.Find(Slot);
	if (!Item)
	{
		return NAME_None;
	}
	FTolds Own;
	VoicesOf(*Item, Slot, Own);
	const FTolds Heard = HeardOf(Hero);
	const FTold* Next = Own.FindByPredicate([&Heard](const FTold& Each) { return !IsHeard(Heard, Each); });
	const FName Row = Next ? Next->Row : NAME_None;
	return Speak(Hero, Slot, Row) ? Row : NAME_None;
}

TArray<GloamForge::FLine> GloamForge::Card(const FGloamItem& Item)
{
	TArray<FLine> Out;
	const auto Say = [&Out](FLine::ELook Look, const FText& Text)
	{
		FLine& Line = Out.AddDefaulted_GetRef();
		Line.Look = Look;
		Line.Text = Text;
	};
	if (const FGloamStoryRow* Row = StoryOf(Item))
	{
		Say(FLine::ELook::Rule, GloamGear::Words(Row->Rule));
		Say(FLine::ELook::Way, Row->Tale);
	}
	if (const FGloamCoreRow* Row = CoreOf(Item))
	{
		Say(FLine::ELook::Title, Row->OddName);
		Say(FLine::ELook::Rule, GloamGear::Words(Row->Oddity));
	}
	for (int32 Nth = 0; Nth < EndingsFor(Item); ++Nth)
	{
		const FGloamItemNote* Found = NoteOf(Item, Notes::Ending, Nth);
		if (const FGloamFeatRow* Row = Found ? Feat(Found->Row) : nullptr)
		{
			Say(FLine::ELook::Title, Row->Text);
			Say(FLine::ELook::Rule, GloamGear::Words(Row->Endings[FMath::Clamp(Found->Count, 0, 1)]));
		}
	}
	bool bTurned = false;
	if (const FGloamCurseRow* Row = CurseOf(Item, bTurned))
	{
		if (bTurned)
		{
			Say(FLine::ELook::Title, Row->TurnedName);
			Say(FLine::ELook::Rule, GloamGear::Words(Row->Turned));
		}
		else
		{
			Say(FLine::ELook::Price, GloamGear::Words(Row->Price));
			const int32 Done = FMath::Clamp(NoteOf(Item, Notes::Curse)->Count, 0, Row->Need);
			Say(FLine::ELook::Way, FText::Format(LOCTEXT("TurnLine", "{0} to turn it: {1} of {2}. Then: {3}"), Row->TurnText, Done, Row->Need, GloamGear::Words(Row->Turned)));
			if (Row->Turn == EGloamFeat::FallsDark) { Say(FLine::ELook::Way, FText::FromString(DarkText())); }
		}
	}
	if (const FGloamFeatRow* Row = RipeFeat(Item))
	{
		Say(FLine::ELook::Done, FText::Format(LOCTEXT("Ripe", "It remembers: {0}. Choose its ending at the bench."), Row->Text));
	}
	return Out;
}

void GloamForge::MarkName(FGloamItem& Item)
{
	if (Item.Name.IsEmpty() || Item.Notes.Num() == 0)
	{
		return;
	}
	if (const FGloamStoryRow* Row = StoryOf(Item))
	{
		if (GloamArmoury::OwnName(Item).IsEmpty()) { Item.Name = Row->Name.ToString(); }       // a name that its hero gave it goes first
	}
	bool bTurned = false;
	if (const FGloamCurseRow* Row = CurseOf(Item, bTurned))
	{
		Item.Name = (bTurned ? Row->TurnedName : Row->Name).ToString() + TEXT(" ") + Item.Name;
	}
	for (int32 Nth = 0; Nth < EndingsFor(Item); ++Nth)
	{
		const FGloamItemNote* Found = NoteOf(Item, Notes::Ending, Nth);
		if (const FGloamFeatRow* Row = Found ? Feat(Found->Row) : nullptr)
		{
			Item.Name += TEXT(", ") + Row->Titles[FMath::Clamp(Found->Count, 0, 1)].ToString();
		}
	}
}

EGloamRarity GloamForge::StrengthOf(const FGloamItem& Item)
{
	bool bTurned = false;
	if (Item.Notes.Num() == 0 || !CurseOf(Item, bTurned))
	{
		return Item.Rarity;
	}
	switch (Item.Rarity)
	{
	case EGloamRarity::Plain:  return EGloamRarity::Etched;
	case EGloamRarity::Etched: return EGloamRarity::Gilded;
	case EGloamRarity::Gilded: return EGloamRarity::Moonlit;
	default:                   return EGloamRarity::Abyssal;
	}
}

TArray<FGloamAffix> GloamForge::SheetLines(const FGloamHeroSave& Hero)
{
	FGloamAffix Luck;
	Luck.Stat = EGloamStat::Luck;
	WornRules(Hero, [&Luck](FName, const TArray<FGloamGearRule>& List)
	{
		for (const FGloamGearRule& Each : List) { Luck.Value += Each.Do == EGloamDo::Luck && Each.When == EGloamWhen::Always ? Each.A : 0.f; }
	});
	TArray<FGloamAffix> Out;
	if (Luck.Value != 0.f) { Out.Add(Luck); }
	return Out;
}

namespace GloamForgeLocal
{
	float ShareOf(const FGloamHeroSave& Hero, EGloamDo What, float Least, float Most)
	{
		float Sum = 0.f;
		GloamForge::WornRules(Hero, [&Sum, What](FName, const TArray<FGloamGearRule>& List)
		{
			for (const FGloamGearRule& Each : List) { Sum += Each.Do == What && Each.When == EGloamWhen::Always ? Each.A : 0.f; }
		});
		return 1.f + FMath::Clamp(Sum, Least, Most);
	}
}

float GloamForge::LifeShare(const FGloamHeroSave& Hero) { return GloamForgeLocal::ShareOf(Hero, EGloamDo::Life, -0.4f, 0.2f); }
float GloamForge::FilingsShare(const FGloamHeroSave& Hero) { return GloamForgeLocal::ShareOf(Hero, EGloamDo::Filings, -0.8f, 1.f); }

void GloamForge::RepairItem(FGloamItem& Item)
{
	// Remarks that this version does not know stay and do nothing. Of its own it takes away what stands twice or cannot be.
	int32 Once[4] = {};
	int32 Endings = 0;
	const int32 MostEndings = EndingsFor(Item);
	TArray<FName> Rows;
	Item.Notes.RemoveAll([&](const FGloamItemNote& Each)
	{
		if (Each.Kind == Notes::Core) { return Once[0]++ > 0; }
		if (Each.Kind == Notes::Speaks) { return Once[3]++ > 3; }        // one for each sort of voice
		if (Each.Kind == Notes::Curse || Each.Kind == Notes::Turned) { return Once[1]++ > 0; }
		if (Each.Kind == Notes::Story)
		{
			const FGloamStoryRow* Row = Story(Each.Row);
			return Once[2]++ > 0 || (Row && Row->Base != Item.Base);
		}
		if (Each.Kind == Notes::Ending || Each.Kind == Notes::Feat)
		{
			if (Rows.Contains(Each.Row)) { return true; }
			Rows.Add(Each.Row);
			return Each.Kind == Notes::Ending && (Each.Count < 0 || Each.Count > 1 || Endings++ >= MostEndings);
		}
		return false;
	});
	for (FGloamItemNote& Each : Item.Notes)
	{
		if (Each.Kind == Notes::Feat || Each.Kind == Notes::Curse) { Each.Count = FMath::Clamp(Each.Count, 0, 100000); }
	}
	if (StoryOf(Item)) { Item.Power = EGloamPower::None; }           // it does its one thing and nothing else
}

void GloamForge::RepairHero(FGloamHeroSave& Hero)
{
	for (auto It = Hero.Forge.Cores.CreateIterator(); It; ++It)
	{
		It.Value() = FMath::Clamp(It.Value(), 0, static_cast<int32>(DrawerMost));
		if (It.Key().IsNone() || It.Value() == 0) { It.RemoveCurrent(); }
	}
	Hero.Forge.Beaten.RemoveAll([](FName Each) { return Each.IsNone(); });
	if (Hero.Forge.Beaten.Num() > 200) { Hero.Forge.Beaten.SetNum(200); }
	Hero.Forge.Forged = FMath::Clamp(Hero.Forge.Forged, 0, 1000000);
	Hero.Forge.FloorTold = FMath::Clamp(Hero.Forge.FloorTold, 0, FMath::Max(Hero.FloorVisits, 0));
	Hero.Forge.StoryFloor = FMath::Clamp(Hero.Forge.StoryFloor, 0, FMath::Max(Hero.FloorVisits, 0));
	// Whoever holds a piece has had it, whatever the list says. So a file that was cut short cannot give it twice.
	const auto See = [&Hero](const FGloamItem& Item)
	{
		if (const FGloamStoryRow* Row = StoryOf(Item)) { Hero.Forge.Stories.AddUnique(Row->Id); }
	};
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { See(Pair.Value); }
	for (const FGloamItem& Item : Hero.Pack) { See(Item); }
}

// ---------------------------------------------------------------- Gear that remembers

bool GloamForge::Remembers(const FGloamItem& Item) { return EndingsFor(Item) > 0; }

int32 GloamForge::EndingsFor(const FGloamItem& Item)
{
	if (!Item.IsValid() || GloamRarityRank(Item.Rarity) < GloamRarityRank(EGloamRarity::Gilded))
	{
		return 0;
	}
	return Item.Rarity == EGloamRarity::Storied || Item.Rarity == EGloamRarity::Abyssal ? 2 : 1;
}

TArray<const FGloamFeatRow*> GloamForge::Hears(const FGloamItem& Item)
{
	TArray<const FGloamFeatRow*> Out;
	if (!Remembers(Item))
	{
		return Out;
	}
	constexpr uint32 Salt = 0xFEA75u;
	FRandomStream Rng = GloamForgeLocal::StreamOf(Item, Salt);
	const TArray<FGloamFeatRow>& Table = Feats();
	while (Out.Num() < FeatsHeard)
	{
		Out.AddUnique(&Table[Rng.RandHelper(Table.Num())]);
	}
	return Out;
}

int32 GloamForge::Progress(const FGloamItem& Item, const FGloamFeatRow& Row)
{
	for (const FGloamItemNote& Each : Item.Notes)
	{
		if (Each.Kind == Notes::Feat && Each.Row == Row.Id) { return FMath::Min(Each.Count, Row.Need); }
	}
	return 0;
}

bool GloamForge::IsRipe(const FGloamItem& Item, const FGloamFeatRow& Row)
{
	return GloamForgeLocal::CountNotes(Item, Notes::Ending) < EndingsFor(Item) && Progress(Item, Row) >= Row.Need;
}

const FGloamFeatRow* GloamForge::RipeFeat(const FGloamItem& Item)
{
	for (const FGloamItemNote& Each : Item.Notes)
	{
		const FGloamFeatRow* Row = Each.Kind == Notes::Feat ? Feat(Each.Row) : nullptr;
		if (Row && IsRipe(Item, *Row)) { return Row; }
	}
	return nullptr;
}

bool GloamForge::TakeEnding(FGloamItem& Item, FName FeatId, int32 Which)
{
	const FGloamFeatRow* Row = Feat(FeatId);
	if (!Row || Which < 0 || Which > 1 || !IsRipe(Item, *Row))
	{
		return false;
	}
	FGloamItemNote* Found = GloamForgeLocal::NoteIn(Item, Notes::Feat, Row->Id);
	Found->Kind = Notes::Ending;
	Found->Count = Which;
	if (GloamForgeLocal::CountNotes(Item, Notes::Ending) >= EndingsFor(Item))
	{
		Item.Notes.RemoveAll([](const FGloamItemNote& Each) { return Each.Kind == Notes::Feat; });       // it has nothing more to tell
	}
	GloamRulesInner::NameItem(Item);
	return true;
}

// ---------------------------------------------------------------- Curses

void GloamForge::PutCurse(FGloamItem& Item, FRandomStream& Rng, EGloamHeroClass Who)
{
	bool bTurned = false;
	if (!Item.IsValid() || CurseOf(Item, bTurned))
	{
		return;
	}
	const FGloamCurseRow& Row = Curses()[Rng.RandHelper(Curses().Num())];
	GloamForgeLocal::Put(Item, Notes::Curse, Row.Id);
	GloamForgeLocal::AddLine(Item, Rng, Who, 0.5f, 1.f);
	GloamForgeLocal::SortLines(Item);
	GloamRulesInner::NameItem(Item);
}

void GloamForge::Found(FGloamItem& Item, EGloamHeroClass Who)
{
	if (!Item.IsValid() || Item.ItemLevel < CursedLevel || GloamRarityRank(Item.Rarity) < GloamRarityRank(EGloamRarity::Etched)
		|| Item.Rarity == EGloamRarity::Matched || GloamArmoury::NameOf(Item))
	{
		return;
	}
	constexpr uint32 Salt = 0xC0125Eu;
	FRandomStream Rng = GloamForgeLocal::StreamOf(Item, Salt);
	if (Rng.GetFraction() < CursedShare)
	{
		PutCurse(Item, Rng, Who);
	}
}

// ---------------------------------------------------------------- Counting

bool GloamForge::Listens(const FGloamHeroSave& Hero)
{
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
	{
		if (IsCursed(Pair.Value) || GloamForgeLocal::CountNotes(Pair.Value, Notes::Ending) < EndingsFor(Pair.Value)) { return true; }
	}
	return false;
}

bool GloamForge::Count(FGloamHeroSave& Hero, const int32 (&Times)[GloamCount<EGloamFeat>()], TArray<FText>* OutNews)
{
	bool bNews = false;
	const auto Say = [&bNews, OutNews](const FText& Line)
	{
		bNews = true;
		if (OutNews) { OutNews->Add(Line); }
	};
	for (TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
	{
		FGloamItem& Item = Pair.Value;
		if (IsCursed(Item))
		{
			FGloamItemNote* Found = Item.Notes.FindByPredicate([](const FGloamItemNote& Each) { return Each.Kind == Notes::Curse; });
			const FGloamCurseRow& Row = *Curse(Found->Row);
			Found->Count += Times[GloamIndex(Row.Turn)];
			if (Found->Count >= Row.Need)
			{
				Found->Kind = Notes::Turned;
				Found->Count = 0;
				GloamRulesInner::NameItem(Item);
				Say(FText::Format(LOCTEXT("TurnedNews", "The curse is turned: {0}"), FText::FromString(Item.Name)));
			}
		}
		if (GloamForgeLocal::CountNotes(Item, Notes::Ending) >= EndingsFor(Item))
		{
			continue;
		}
		for (const FGloamFeatRow* Row : Hears(Item))
		{
			const int32 More = Times[GloamIndex(Row->What)];
			if (More <= 0 || GloamForgeLocal::NoteIn(Item, Notes::Ending, Row->Id))
			{
				continue;
			}
			FGloamItemNote* Found = GloamForgeLocal::NoteIn(Item, Notes::Feat, Row->Id);
			if (!Found)
			{
				GloamForgeLocal::Put(Item, Notes::Feat, Row->Id);
				Found = &Item.Notes.Last();
			}
			const bool bWas = Found->Count >= Row->Need;
			Found->Count = FMath::Min(Found->Count + More, Row->Need);
			if (!bWas && Found->Count >= Row->Need)
			{
				Say(FText::Format(LOCTEXT("RipeNews", "{0} remembers. Bram can write its ending"), FText::FromString(Item.Name)));
			}
		}
	}
	return bNews;
}

// ---------------------------------------------------------------- Pieces with a story

TArray<FName> GloamForge::OwnStories(const FGloamHeroSave& Hero)
{
	// One of the two of each way, and two more, so that every hero has something to look for everywhere.
	constexpr uint32 Salt = 0x57027u;
	FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Hero.HeroSeed), Salt)));
	TArray<FName> Out;
	TArray<FName> Rest;
	for (int32 Way = 0; Way < GloamCount<EGloamStoryWay>(); ++Way)
	{
		TArray<FName> There;
		for (const FGloamStoryRow& Row : Stories())
		{
			if (GloamIndex(Row.Way) == Way) { There.Add(Row.Id); }
		}
		if (There.Num() == 0) { continue; }
		const int32 Pick = Rng.RandHelper(There.Num());
		Out.Add(There[Pick]);
		There.RemoveAt(Pick);
		Rest.Append(There);
	}
	while (Out.Num() < StoriesOwn && Rest.Num() > 0)
	{
		const int32 Pick = Rng.RandHelper(Rest.Num());
		Out.Add(Rest[Pick]);
		Rest.RemoveAt(Pick);
	}
	return Out;
}

FGloamItem GloamForge::StoryPiece(const FGloamStoryRow& Row, int32 ItemLevel, int32 HeroSeed)
{
	using namespace GloamForgeLocal;
	FRandomStream Rng(static_cast<int32>(HashCombine(HashCombine(GetTypeHash(HeroSeed), Letters(Row.Id)), 0x9u)));
	FGloamItem Item;
	Item.Id = IdFrom(Rng);
	Item.Base = Row.Base;
	Item.Rarity = EGloamRarity::Storied;
	Item.ItemLevel = FMath::Clamp(ItemLevel, 1, 100);                // RepairItem knows the real limit
	for (int32 Line = 0; Line < 4; ++Line)
	{
		AddLine(Item, Rng, EGloamHeroClass::Count, 0.4f, 1.f);
	}
	SortLines(Item);
	Put(Item, Notes::Story, Row.Id);
	GloamRulesInner::NameItem(Item);
	return Item;
}

bool GloamForge::IsOpen(const FGloamHeroSave& Hero, EGloamStoryWay Way)
{
	if (Hero.Forge.StoryFloor > 0 && Hero.FloorVisits - Hero.Forge.StoryFloor < StoryPause)
	{
		return false;
	}
	for (const FName Id : OwnStories(Hero))
	{
		if (Story(Id)->Way == Way && !Hero.Forge.Stories.Contains(Id)) { return true; }
	}
	return false;
}

FGloamItem GloamForge::Offer(FGloamHeroSave& Hero, EGloamStoryWay Way, int32 ItemLevel, int32 Roll)
{
	if (!IsOpen(Hero, Way))
	{
		return FGloamItem();
	}
	TArray<FName> There;
	for (const FName Id : OwnStories(Hero))
	{
		if (Story(Id)->Way == Way && !Hero.Forge.Stories.Contains(Id)) { There.Add(Id); }
	}
	FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Hero.HeroSeed), GetTypeHash(Roll))));
	const FGloamStoryRow& Row = *Story(There[Rng.RandHelper(There.Num())]);
	Hero.Forge.Stories.Add(Row.Id);
	Hero.Forge.StoryFloor = FMath::Max(Hero.FloorVisits, 1);
	return StoryPiece(Row, ItemLevel, Hero.HeroSeed);
}

FText GloamForge::WayText(EGloamStoryWay Way)
{
	switch (Way)
	{
	case EGloamStoryWay::Nest:      return LOCTEXT("WayNest", "In a beast's nest");
	case EGloamStoryWay::Mirror:    return LOCTEXT("WayMirror", "Behind the mirror, from the other one");
	case EGloamStoryWay::Mapmaker:  return LOCTEXT("WayMap", "From the cartographer");
	case EGloamStoryWay::Smuggler:  return LOCTEXT("WaySmuggler", "In a smuggler's load");
	case EGloamStoryWay::Choir:     return LOCTEXT("WayChoir", "Where the drowned choir sang");
	case EGloamStoryWay::OldBoss:   return LOCTEXT("WayBoss", "From a boss you have beaten before");
	case EGloamStoryWay::Den:       return LOCTEXT("WayDen", "In a rare beast's den");
	case EGloamStoryWay::Debt:      return LOCTEXT("WayDebt", "At the end of a debt");
	case EGloamStoryWay::Spared:    return LOCTEXT("WaySpared", "From someone you spared");
	case EGloamStoryWay::Errand:    return LOCTEXT("WayErrand", "At the end of a long errand");
	default:                        return FText::GetEmpty();
	}
}

bool GloamForge::IsDark(const FGloamFloorInfo& Info)
{
	return Info.Event == EGloamEvent::Lampfail || Info.HasOmen(EGloamOmen::LongNight) || Info.HasOmen(EGloamOmen::HungryDark)
		|| Info.Biome == EGloamBiome::InkArchive || Info.Biome == EGloamBiome::Maw;
}

#undef LOCTEXT_NAMESPACE
