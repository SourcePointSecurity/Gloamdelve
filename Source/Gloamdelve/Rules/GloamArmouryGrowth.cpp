// The part of the armoury that grows with a hero: remarks on items, names, mastery, notches, pearls, engravings, and what all of it does.
#include "Rules/GloamArmoury.h"
#include "Rules/GloamVigil.h"

#define LOCTEXT_NAMESPACE "GloamArmouryGrowth"

const FName GloamArmoury::Notes::Named(TEXT("Named"));
const FName GloamArmoury::Notes::Stranger(TEXT("Stranger"));
const FName GloamArmoury::Notes::Notch(TEXT("Notch"));
const FName GloamArmoury::Notes::Quirk(TEXT("Quirk"));
const FName GloamArmoury::Notes::Called(TEXT("Called"));
const FName GloamArmoury::Notes::Pearl(TEXT("Pearl"));
const FName GloamArmoury::Notes::Engraved(TEXT("Engraved"));
const FName GloamArmoury::Notes::Dye(TEXT("Dye"));

namespace GloamArmouryGrowthLocal
{
	constexpr int32 MostCount = 1000000;

	uint32 HashOf(const FGloamItem& Item, uint32 Salt)
	{
		return HashCombine(HashCombine(HashCombine(Item.Id.A, Item.Id.B), HashCombine(Item.Id.C, Item.Id.D)), Salt);
	}

	void AddNote(FGloamItem& Item, FName Kind, FName Row, int32 Count)
	{
		FGloamItemNote& Mark = Item.Notes.AddDefaulted_GetRef();
		Mark.Kind = Kind;
		Mark.Row = Row;
		Mark.Count = Count;
	}

	FGloamItemNote* Find(FGloamItem& Item, FName Kind)
	{
		return Item.Notes.FindByPredicate([Kind](const FGloamItemNote& Each) { return Each.Kind == Kind; });
	}

	int32 CountOf(const FGloamItem& Item, FName Kind)
	{
		int32 Count = 0;
		for (const FGloamItemNote& Each : Item.Notes) { Count += Each.Kind == Kind ? 1 : 0; }
		return Count;
	}

	EGloamSlot SlotOf(const FGloamItem& Item)
	{
		const FGloamItemBase* Base = Item.IsValid() ? GloamRules::FindBase(Item.Base) : nullptr;
		return Base ? Base->Slot : EGloamSlot::None;
	}

	const FGloamItem* InSlot(const FGloamHeroSave& Hero, EGloamSlot Slot)
	{
		const FGloamItem* Item = Hero.Worn.Find(Slot);
		return Item && Item->IsValid() ? Item : nullptr;
	}

	// The places whose gear works. The second weapon rests, with its pearls and its name.
	const TArray<EGloamSlot>& Working()
	{
		static const TArray<EGloamSlot> Slots = { EGloamSlot::Weapon, EGloamSlot::Offhand, EGloamSlot::Helmet, EGloamSlot::Chest, EGloamSlot::Gloves, EGloamSlot::Boots,
			EGloamSlot::Amulet, EGloamSlot::RingLeft, EGloamSlot::RingRight };
		return Slots;
	}

	bool IsCloth(EGloamSlot Slot)
	{
		return Slot == EGloamSlot::Helmet || Slot == EGloamSlot::Chest || Slot == EGloamSlot::Gloves || Slot == EGloamSlot::Boots;
	}

	struct FSeated
	{
		const FGloamPearlRow* Row;
		int32 Size;
		int32 Place;
		int32 ItemLevel;
	};

	TArray<FSeated> PearlsOn(const FGloamHeroSave& Hero)
	{
		TArray<FSeated> Out;
		for (const EGloamSlot Slot : { EGloamSlot::Weapon, EGloamSlot::Chest, EGloamSlot::Amulet })
		{
			const FGloamItem* Item = InSlot(Hero, Slot);
			if (!Item) { continue; }
			int32 Free = GloamArmoury::Seats(*Item);
			for (const FGloamItemNote& Each : Item->Notes)
			{
				const FGloamPearlRow* Row = Each.Kind == GloamArmoury::Notes::Pearl ? GloamArmoury::Pearl(Each.Row) : nullptr;
				if (Row && Free > 0 && Out.Num() < GloamArmoury::PearlsWorking)
				{
					--Free;
					Out.Add({ Row, FMath::Clamp(Each.Count, 1, GloamArmoury::PearlSizes), GloamArmoury::PearlPlace(*Item), Item->ItemLevel });
				}
			}
		}
		return Out;
	}

	int32 ForkShift(int32 AtGrade) { return AtGrade == 5 ? 0 : AtGrade == 10 ? 2 : AtGrade == 15 ? 4 : INDEX_NONE; }

	// Names for a weapon that has felled a thousand. What is saved is first * 100 + second: new words only at the end.
	const TArray<FText>& FirstWords()
	{
		static const TArray<FText> Words = { LOCTEXT("OldWord", "Old"), LOCTEXT("PatientWord", "Patient"), LOCTEXT("LastWord", "Last"), LOCTEXT("HonestWord", "Honest"),
			LOCTEXT("CrookedWord", "Crooked"), LOCTEXT("QuietWord", "Quiet"), LOCTEXT("SaltyWord", "Salty"), LOCTEXT("BorrowedWord", "Borrowed"),
			LOCTEXT("SundayWord", "Sunday"), LOCTEXT("LuckyWord", "Lucky"), LOCTEXT("NinthWord", "Ninth"), LOCTEXT("StubbornWord", "Stubborn") };
		return Words;
	}

	const TArray<FText>& SecondWords()
	{
		static const TArray<FText> Words = { LOCTEXT("ReasonWord", "Reason"), LOCTEXT("NeighbourWord", "Neighbor"), LOCTEXT("PromiseWord", "Promise"), LOCTEXT("AnswerWord", "Answer"),
			LOCTEXT("CompanyWord", "Company"), LOCTEXT("MercyWord", "Mercy"), LOCTEXT("TideWord", "Tide"), LOCTEXT("HabitWord", "Habit"),
			LOCTEXT("ReceiptWord", "Receipt"), LOCTEXT("AuntWord", "Aunt"), LOCTEXT("GoodbyeWord", "Goodbye"), LOCTEXT("ReckoningWord", "Reckoning") };
		return Words;
	}

	FString TwoWords(int32 Code)
	{
		const int32 A = Code / 100;
		const int32 B = Code % 100;
		return FirstWords().IsValidIndex(A) && SecondWords().IsValidIndex(B) ? FText::Format(LOCTEXT("WeaponName", "{0} {1}"), FirstWords()[A], SecondWords()[B]).ToString() : FString();
	}

	// Two offers that share no word.
	void TwoOffers(const FGloamItem& Item, int32 (&Codes)[2])
	{
		constexpr uint32 Salt = 0x4A3Eu;
		FRandomStream Own(static_cast<int32>(HashOf(Item, Salt)));
		const int32 A = Own.RandHelper(FirstWords().Num());
		const int32 B = Own.RandHelper(SecondWords().Num());
		const int32 OtherA = (A + 1 + Own.RandHelper(FirstWords().Num() - 1)) % FirstWords().Num();
		const int32 OtherB = (B + 1 + Own.RandHelper(SecondWords().Num() - 1)) % SecondWords().Num();
		Codes[0] = A * 100 + B;
		Codes[1] = OtherA * 100 + OtherB;
	}

	void Collect(FGloamWorks& Out, const TArray<FGloamArmWork>& Work, FName Source, float Strength = 1.f, bool bBothGrow = false)
	{
		for (const FGloamArmWork& Each : Work)
		{
			FGloamWorks::FOne& One = Out.All.AddDefaulted_GetRef();
			One.Work = Each;
			One.Work.A *= Strength;
			One.Work.B *= bBothGrow ? Strength : 1.f;
			One.Source = Source;
			GloamVigil::Apply(Out, One.Work);
		}
	}
}

// ---------------------------------------------------------------- Works

const FGloamArmWork* FGloamWorks::Find(FName Word) const
{
	const FOne* One = All.FindByPredicate([Word](const FOne& Each) { return Each.Work.Word == Word; });
	return One ? &One->Work : nullptr;
}

float FGloamWorks::Sum(FName Word) const
{
	float Total = 0.f;
	for (const FOne& Each : All) { Total += Each.Work.Word == Word ? Each.Work.A : 0.f; }
	return Total;
}

// ---------------------------------------------------------------- Remarks

const FGloamItemNote* GloamArmoury::Note(const FGloamItem& Item, FName Kind, int32 Nth)
{
	for (const FGloamItemNote& Each : Item.Notes)
	{
		if (Each.Kind == Kind && Nth-- == 0) { return &Each; }
	}
	return nullptr;
}

const FGloamNamedRow* GloamArmoury::NameOf(const FGloamItem& Item)
{
	const FGloamItemNote* Mark = Note(Item, Notes::Named);
	const FGloamNamedRow* Row = Mark ? FindNamed(Mark->Row) : nullptr;
	return Row && Row->Base == Item.Base && Row->Rarity == Item.Rarity ? Row : nullptr;
}

bool GloamArmoury::TakeStrangerOut(FGloamItem& Item)
{
	return Item.Notes.RemoveAll([](const FGloamItemNote& Each) { return Each.Kind == Notes::Stranger; }) > 0;
}

// ---------------------------------------------------------------- Named things

bool GloamArmoury::IsWorn(const FGloamHeroSave& Hero, FName NamedId)
{
	for (const EGloamSlot Slot : GloamArmouryGrowthLocal::Working())
	{
		const FGloamItem* Item = GloamArmouryGrowthLocal::InSlot(Hero, Slot);
		const FGloamNamedRow* Row = Item ? NameOf(*Item) : nullptr;
		if (Row && Row->Id == NamedId) { return true; }
	}
	return false;
}

bool GloamArmoury::IsAwake(const FGloamHeroSave& Hero, FName NamedId)
{
	// The list also remembers things that are not worn now. Of those that are, the first four work.
	int32 Before = 0;
	for (const FName Each : Hero.Armoury.AwakeNames)
	{
		if (!IsWorn(Hero, Each)) { continue; }
		if (Each == NamedId) { return Before < AwakeMost; }
		++Before;
	}
	return false;
}

bool GloamArmoury::SetAwake(FGloamHeroSave& Hero, FName NamedId, bool bAwake)
{
	TArray<FName>& List = Hero.Armoury.AwakeNames;
	if (!bAwake)
	{
		return List.Remove(NamedId) > 0;
	}
	if (!IsWorn(Hero, NamedId) || IsAwake(Hero, NamedId))
	{
		return false;
	}
	int32 Awake = 0;
	for (const FName Each : List) { Awake += IsWorn(Hero, Each) && Each != NamedId ? 1 : 0; }
	if (Awake >= AwakeMost)
	{
		return false;
	}
	List.Remove(NamedId);
	List.Add(NamedId);
	return true;
}

bool GloamArmoury::WakeIfRoom(FGloamHeroSave& Hero, FName NamedId)
{
	return SetAwake(Hero, NamedId, true);
}

bool GloamArmoury::PairWorks(const FGloamHeroSave& Hero, const FGloamPairRow& Pair)
{
	return IsWorn(Hero, Pair.First) && IsWorn(Hero, Pair.Second);
}

// ---------------------------------------------------------------- Mastery

int32 GloamArmoury::PointsFor(int32 Grade)
{
	const int32 N = FMath::Clamp(Grade, 0, TopGrade);
	return 20 * N + 5 * N * (N + 1);                // grade n costs 20 + 10 n
}

int32 GloamArmoury::GradeOf(int32 Points)
{
	int32 Grade = 0;
	while (Grade < TopGrade && Points >= PointsFor(Grade + 1)) { ++Grade; }
	return Grade;
}

int32 GloamArmoury::GradeIn(const FGloamHeroSave& Hero, FName FamilyId)
{
	return GradeOf(Hero.Armoury.FamilyUse.FindRef(FamilyId));
}

bool GloamArmoury::AddUse(FGloamHeroSave& Hero, FName FamilyId, bool bElite, bool bBoss)
{
	if (!Family(FamilyId))
	{
		return false;
	}
	int32& Points = Hero.Armoury.FamilyUse.FindOrAdd(FamilyId);
	const int32 Before = GradeOf(Points);
	Points = FMath::Min(Points + (bBoss ? 25 : bElite ? 5 : 1), PointsFor(TopGrade));
	return GradeOf(Points) > Before;
}

int32 GloamArmoury::Fork(const FGloamHeroSave& Hero, FName FamilyId, int32 AtGrade)
{
	const int32 Shift = GloamArmouryGrowthLocal::ForkShift(AtGrade);
	if (Shift == INDEX_NONE || GradeIn(Hero, FamilyId) < AtGrade)
	{
		return 0;
	}
	const int32 Choice = (Hero.Armoury.FamilyForks.FindRef(FamilyId) >> Shift) & 3;
	return Choice <= 2 ? Choice : 0;
}

bool GloamArmoury::SetFork(FGloamHeroSave& Hero, FName FamilyId, int32 AtGrade, int32 Choice)
{
	const int32 Shift = GloamArmouryGrowthLocal::ForkShift(AtGrade);
	if (Shift == INDEX_NONE || Choice < 0 || Choice > 2 || GradeIn(Hero, FamilyId) < AtGrade)
	{
		return false;
	}
	uint8& Bits = Hero.Armoury.FamilyForks.FindOrAdd(FamilyId);
	const uint8 New = static_cast<uint8>((Bits & ~(3 << Shift)) | (Choice << Shift));
	const bool bOther = New != Bits;
	Bits = New;
	return bOther;
}

// ---------------------------------------------------------------- Notches

int32 GloamArmoury::Falls(const FGloamItem& Item)
{
	const FGloamItemNote* Mark = Note(Item, Notes::Notch);
	return Mark ? FMath::Max(Mark->Count, 0) : 0;
}

int32 GloamArmoury::AddFall(FGloamItem& Item)
{
	using namespace GloamArmouryGrowthLocal;
	if (!Kind(Item.Base))
	{
		return 0;
	}
	FGloamItemNote* Mark = Find(Item, Notes::Notch);
	if (!Mark)
	{
		AddNote(Item, Notes::Notch, NAME_None, 0);
		Mark = Find(Item, Notes::Notch);
	}
	Mark->Count = FMath::Clamp(Mark->Count + 1, 1, MostCount);
	return Mark->Count == FirstNotch ? 1 : Mark->Count == SecondNotch ? 2 : Mark->Count == NameNotch ? 3 : 0;
}

int32 GloamArmoury::QuirksOpen(const FGloamItem& Item)
{
	const int32 Count = Falls(Item);
	const int32 Earned = (Count >= FirstNotch ? 1 : 0) + (Count >= SecondNotch ? 1 : 0);
	return Kind(Item.Base) ? FMath::Max(Earned - GloamArmouryGrowthLocal::CountOf(Item, Notes::Quirk), 0) : 0;
}

TArray<FName> GloamArmoury::QuirkOffers(const FGloamItem& Item, int32 NotchNumber)
{
	TArray<FName> Out;
	const FGloamKindRow* Row = Kind(Item.Base);
	if (!Row || NotchNumber < 1 || NotchNumber > 2)
	{
		return Out;
	}
	int32 Strikes = 0;
	for (const FGloamMove& Move : Row->Row) { Strikes += Move.Shape != EGloamMove::Load ? 1 : 0; }
	static const FName NeedsRows(TEXT("rows"));
	TArray<FName> Pool;
	for (const FGloamQuirkRow& Each : Quirks())
	{
		if (Each.Needs != NeedsRows || Strikes >= 3) { Pool.Add(Each.Id); }
	}
	// Six are drawn from the weapon's own number: three for the first notch, the other three for the second.
	constexpr uint32 Salt = 0x9E17u;
	FRandomStream Own(static_cast<int32>(GloamArmouryGrowthLocal::HashOf(Item, Salt)));
	for (int32 Drawn = 0; Drawn < 6 && Pool.Num() > 0; ++Drawn)
	{
		const int32 At = Own.RandHelper(Pool.Num());
		if (Drawn / 3 == NotchNumber - 1) { Out.Add(Pool[At]); }
		Pool.RemoveAt(At);
	}
	return Out;
}

TArray<FString> GloamArmoury::NameOffers(const FGloamItem& Item)
{
	int32 Codes[2];
	GloamArmouryGrowthLocal::TwoOffers(Item, Codes);
	return { GloamArmouryGrowthLocal::TwoWords(Codes[0]), GloamArmouryGrowthLocal::TwoWords(Codes[1]) };
}

bool GloamArmoury::TakeName(FGloamItem& Item, int32 Offer)
{
	if (Falls(Item) < NameNotch || Offer < 0 || Offer > 1 || Note(Item, Notes::Called) || NameOf(Item))
	{
		return false;
	}
	int32 Codes[2];
	GloamArmouryGrowthLocal::TwoOffers(Item, Codes);
	GloamArmouryGrowthLocal::AddNote(Item, Notes::Called, NAME_None, Codes[Offer]);
	return true;
}

FString GloamArmoury::OwnName(const FGloamItem& Item)
{
	if (const FGloamNamedRow* Row = NameOf(Item))
	{
		return Row->Name.ToString();
	}
	const FGloamItemNote* Mark = Note(Item, Notes::Called);
	return Mark ? GloamArmouryGrowthLocal::TwoWords(Mark->Count) : FString();
}

bool GloamArmoury::TakeQuirk(FGloamItem& Item, FName QuirkId)
{
	if (QuirksOpen(Item) == 0)
	{
		return false;
	}
	for (int32 Number = 1; Number <= 2; ++Number)
	{
		const bool bEarned = Falls(Item) >= (Number == 1 ? FirstNotch : SecondNotch);
		const bool bTaken = Item.Notes.ContainsByPredicate([Number](const FGloamItemNote& Each) { return Each.Kind == Notes::Quirk && Each.Count == Number; });
		if (bEarned && !bTaken && QuirkOffers(Item, Number).Contains(QuirkId))
		{
			GloamArmouryGrowthLocal::AddNote(Item, Notes::Quirk, QuirkId, Number);
			return true;
		}
	}
	return false;
}

void GloamArmoury::KeepStone(FGloamHeroSave& Hero, const FGloamItem& Salvaged)
{
	const FGloamKindRow* Row = Kind(Salvaged.Base);
	const int32 Half = FMath::Min(Falls(Salvaged) / 2, StoneMost);
	if (Row && Half > 0)
	{
		int32& Stone = Hero.Armoury.Whetstones.FindOrAdd(Row->Family);
		Stone = FMath::Max(Stone, Half);            // one stone for each family: the better one stays
	}
}

bool GloamArmoury::UseStone(FGloamHeroSave& Hero, FGloamItem& Item)
{
	using namespace GloamArmouryGrowthLocal;
	const FGloamKindRow* Row = Kind(Item.Base);
	const int32 Stone = Row ? Hero.Armoury.Whetstones.FindRef(Row->Family) : 0;
	if (Stone <= Falls(Item))
	{
		return false;                               // it lifts a weapon up to its count, it does not add to one that knows more
	}
	Item.Notes.RemoveAll([](const FGloamItemNote& Each) { return Each.Kind == Notes::Notch; });
	AddNote(Item, Notes::Notch, NAME_None, FMath::Min(Stone, StoneMost));
	Hero.Armoury.Whetstones.Remove(Row->Family);
	return true;
}

// ---------------------------------------------------------------- Pearls

int32 GloamArmoury::PearlPlace(const FGloamItem& Item)
{
	switch (GloamArmouryGrowthLocal::SlotOf(Item))
	{
	case EGloamSlot::Weapon: return 0;
	case EGloamSlot::Chest:  return 1;
	case EGloamSlot::Amulet: return 2;
	default:                 return INDEX_NONE;
	}
}

int32 GloamArmoury::Seats(const FGloamItem& Item)
{
	const int32 Place = PearlPlace(Item);
	if (Place == INDEX_NONE)
	{
		return 0;
	}
	const FGloamGradeRow& Row = Grade(Item.Rarity);
	constexpr uint32 Salt = 0x5EA7u;
	const bool bMore = Row.MoreOneIn > 0 && GloamArmouryGrowthLocal::HashOf(Item, Salt) % static_cast<uint32>(Row.MoreOneIn) == 0;
	const int32 Count = Row.Seats + (bMore ? 1 : 0);
	return Place == 2 && Item.Rarity != EGloamRarity::Plain ? FMath::Max(Count, 1) : Count;     // an amulet has its seat from Etched on
}

FName GloamArmoury::PearlKey(FName PearlId, int32 Size)
{
	return FName(*(PearlId.ToString() + FString::FromInt(FMath::Clamp(Size, 1, PearlSizes))));
}

float GloamArmoury::PearlStrength(int32 Size)
{
	return Size >= 3 ? 2.4f : Size == 2 ? 1.6f : 1.f;
}

bool GloamArmoury::SeatPearl(FGloamHeroSave& Hero, FGloamItem& Item, FName PearlId, int32 Size)
{
	using namespace GloamArmouryGrowthLocal;
	if (!Pearl(PearlId) || Size < 1 || Size > PearlSizes || CountOf(Item, Notes::Pearl) >= Seats(Item))
	{
		return false;
	}
	int32* Loose = Hero.Armoury.Pearls.Find(PearlKey(PearlId, Size));
	if (!Loose || *Loose < 1)
	{
		return false;
	}
	--*Loose;
	AddNote(Item, Notes::Pearl, PearlId, Size);
	return true;
}

bool GloamArmoury::TakePearl(FGloamHeroSave& Hero, FGloamItem& Item, int32 Seat)
{
	for (int32 Index = 0; Index < Item.Notes.Num(); ++Index)
	{
		const FGloamItemNote Mark = Item.Notes[Index];
		if (Mark.Kind != Notes::Pearl || Seat-- != 0) { continue; }
		if (!Pearl(Mark.Row)) { return false; }     // a pearl of a later version stays where it is
		++Hero.Armoury.Pearls.FindOrAdd(PearlKey(Mark.Row, Mark.Count));
		Item.Notes.RemoveAt(Index);
		return true;
	}
	return false;
}

void GloamArmoury::PearlsBack(FGloamHeroSave& Hero, FGloamItem& Item)
{
	int32 Seat = 0;
	while (Note(Item, Notes::Pearl, Seat))
	{
		if (!TakePearl(Hero, Item, Seat)) { ++Seat; }
	}
}

bool GloamArmoury::JoinPearls(FGloamHeroSave& Hero, FName PearlId, int32 Size)
{
	int32* Loose = Pearl(PearlId) && Size >= 1 && Size < PearlSizes ? Hero.Armoury.Pearls.Find(PearlKey(PearlId, Size)) : nullptr;
	if (!Loose || *Loose < 3)
	{
		return false;
	}
	*Loose -= 3;
	++Hero.Armoury.Pearls.FindOrAdd(PearlKey(PearlId, Size + 1));
	return true;
}

TArray<const FGloamChordRow*> GloamArmoury::ChordsWorn(const FGloamHeroSave& Hero)
{
	TMap<FName, int32> Left;
	for (const GloamArmouryGrowthLocal::FSeated& Each : GloamArmouryGrowthLocal::PearlsOn(Hero)) { ++Left.FindOrAdd(Each.Row->Id); }
	TArray<const FGloamChordRow*> Out;
	for (const FGloamChordRow& Each : Chords())
	{
		// Each pearl sounds in one chord only.
		if (Out.Num() < ChordsMost && Left.FindRef(Each.First) > 0 && Left.FindRef(Each.Second) > 0)
		{
			--Left.FindOrAdd(Each.First);
			--Left.FindOrAdd(Each.Second);
			Out.Add(&Each);
		}
	}
	return Out;
}

// ---------------------------------------------------------------- Engravings

int32 GloamArmoury::EngravePrice(float LevelFactor, bool bUna)
{
	return FMath::RoundToInt32(60.f * FMath::Max(LevelFactor, 1.f) * (bUna ? 1.f : 1.2f));
}

bool GloamArmoury::CanEngrave(const FGloamHeroSave& Hero, const FGloamItem& Item, FName EngravingId)
{
	const FGloamEngravingRow* Row = Engraving(EngravingId);
	const EGloamSlot Slot = GloamArmouryGrowthLocal::SlotOf(Item);
	const FGloamItemNote* Mark = Note(Item, Notes::Engraved);
	return Row && Hero.Armoury.Rubbings.Contains(EngravingId) && Item.Rarity != EGloamRarity::Plain
		&& (Row->bOffhand ? Slot == EGloamSlot::Offhand : GloamArmouryGrowthLocal::IsCloth(Slot)) && !(Mark && Mark->Row == EngravingId);
}

bool GloamArmoury::Engrave(FGloamHeroSave& Hero, FGloamItem& Item, FName EngravingId)
{
	if (!CanEngrave(Hero, Item, EngravingId))
	{
		return false;
	}
	Item.Notes.RemoveAll([](const FGloamItemNote& Each) { return Each.Kind == Notes::Engraved; });
	GloamArmouryGrowthLocal::AddNote(Item, Notes::Engraved, EngravingId, 1);
	return true;
}

// ---------------------------------------------------------------- Sets, and all together

int32 GloamArmoury::SetPieces(const FGloamHeroSave& Hero, FName SetId)
{
	return FindSetRow(SetId) ? GloamRules::PiecesWorn(Hero, SetId) : 0;
}

FGloamWorks GloamArmoury::WorksOf(const FGloamHeroSave& Hero)
{
	using namespace GloamArmouryGrowthLocal;
	FGloamWorks Out;

	// The weapon in hand: its habit, its quirks, and what the hand knows about its family.
	const FGloamItem* Weapon = InSlot(Hero, EGloamSlot::Weapon);
	if (const FGloamKindRow* Row = Weapon ? Kind(Weapon->Base) : nullptr)
	{
		Collect(Out, Row->Habit, Row->Base);
		int32 Taken = 0;
		for (const FGloamItemNote& Each : Weapon->Notes)
		{
			const FGloamQuirkRow* Known = Each.Kind == Notes::Quirk ? Quirk(Each.Row) : nullptr;
			if (Known && Taken++ < 2) { Collect(Out, Known->Work, Known->Id); }
		}
		const int32 Grade = GradeIn(Hero, Row->Family);
		Out.FamilyDamage = GradeDamage * static_cast<float>(Grade);
		for (const FGloamMasteryRow& Each : MasteryRows())
		{
			if (Each.Family != Row->Family || Each.Grade > Grade) { continue; }
			if (Each.Grade < TopGrade && Fork(Hero, Row->Family, Each.Grade) != Each.Choice) { continue; }
			Collect(Out, Each.Work, Row->Family);
			float& Fit = Each.Grade == 5 ? Out.StepFit : Each.Grade == 10 ? Out.HeldFit : Out.RowFit;
			Fit *= Each.Fit;
		}
	}

	const FGloamItem* Other = InSlot(Hero, EGloamSlot::Offhand);
	if (const FGloamOffhandRow* Row = Other ? Offhand(Other->Base) : nullptr)
	{
		Collect(Out, Row->Act, Row->Base);
	}

	for (const FGloamClothFamily& Each : ClothFamilies())
	{
		const int32 Places = PlacesOf(Hero, Each.Id);
		for (int32 Index = 0; Index < Places; ++Index) { Collect(Out, Each.One, Each.Id); }
		if (Places >= 4) { Collect(Out, Each.Four, Each.Id); }
	}

	for (const FName Each : Hero.Armoury.AwakeNames)
	{
		const FGloamNamedRow* Row = FindNamed(Each);
		if (Row && IsAwake(Hero, Each)) { Collect(Out, Row->Work, Row->Id); }
	}
	for (const FGloamPairRow& Each : Pairs())
	{
		if (PairWorks(Hero, Each)) { Collect(Out, Each.Work, Each.Id); }
	}

	for (const FGloamSetRow& Each : SetRows())
	{
		const int32 Pieces = SetPieces(Hero, Each.Id);
		if (Pieces >= 2) { Collect(Out, Each.TwoWork, Each.Id); }
		if (Pieces >= 4) { Collect(Out, Each.Four, Each.Id); }
		if (Pieces >= 6) { Collect(Out, Each.Six, Each.Id); }
	}

	// All pearls together give at most nine percent of damage and nine of safety.
	const TArray<FSeated> Seated = PearlsOn(Hero);
	float Damage = 0.f;
	float Safety = 0.f;
	for (const FSeated& Each : Seated)
	{
		const FGloamPearlPart& Part = Each.Row->Parts[Each.Place];
		(Part.bSafety ? Safety : Damage) += Part.bCounts ? Part.Worth * PearlStrength(Each.Size) : 0.f;
	}
	for (const FSeated& Each : Seated)
	{
		const FGloamPearlPart& Part = Each.Row->Parts[Each.Place];
		const float All = Part.bSafety ? Safety : Damage;
		const float Strength = PearlStrength(Each.Size) * (Part.bCounts && All > PearlCap ? PearlCap / All : 1.f);
		Collect(Out, Part.Work, Each.Row->Id, Strength, Part.bBothGrow);
		for (const FGloamAffix& Line : Part.Stats)
		{
			const bool bGrows = Line.Stat == EGloamStat::Health || Line.Stat == EGloamStat::Armour;
			FGloamAffix& Added = Out.Lines.AddDefaulted_GetRef();
			Added.Stat = Line.Stat;
			Added.Value = Line.Value * Strength * (bGrows ? GloamRules::ItemDefence(Each.ItemLevel) : 1.f);
		}
	}
	for (const FGloamChordRow* Each : ChordsWorn(Hero)) { Collect(Out, Each->Work, Each->Id); }

	int32 Engraved = 0;
	for (const EGloamSlot Slot : { EGloamSlot::Offhand, EGloamSlot::Helmet, EGloamSlot::Chest, EGloamSlot::Gloves, EGloamSlot::Boots })
	{
		const FGloamItem* Item = InSlot(Hero, Slot);
		const FGloamItemNote* Mark = Item ? Note(*Item, Notes::Engraved) : nullptr;
		const FGloamEngravingRow* Row = Mark ? Engraving(Mark->Row) : nullptr;
		if (Row && Row->bOffhand == (Slot == EGloamSlot::Offhand) && Engraved < EngravingsMost)
		{
			++Engraved;
			Collect(Out, Row->Work, Row->Id);
		}
	}
	return Out;
}

bool GloamArmoury::ToBack(FGloamHeroSave& Hero, int32 PackIndex)
{
	if (Hero.Level < SecondWeaponLevel || !Hero.Pack.IsValidIndex(PackIndex))
	{
		return false;
	}
	FGloamItem& Cell = Hero.Pack[PackIndex];
	const FGloamItemBase* Base = Cell.IsValid() ? GloamRules::FindBase(Cell.Base) : nullptr;
	const bool bFits = Cell.IsValid() ? Base && Base->Slot == EGloamSlot::Weapon && Base->ForClass(Hero.HeroClass) : Hero.SecondWeapon.IsValid();
	if (!bFits)
	{
		return false;
	}
	FGloamItem Off = MoveTemp(Hero.SecondWeapon);
	Hero.SecondWeapon = MoveTemp(Cell);
	Hero.SecondWeapon.bSeen = true;
	Cell = MoveTemp(Off);
	return true;
}

bool GloamArmoury::SwapWeapons(FGloamHeroSave& Hero)
{
	if (Hero.Level < SecondWeaponLevel || !Hero.SecondWeapon.IsValid())
	{
		return false;
	}
	FGloamItem Drawn = MoveTemp(Hero.SecondWeapon);
	Hero.SecondWeapon = Hero.Worn.FindRef(EGloamSlot::Weapon);
	Held(Hero, Drawn.Base);
	Hero.Worn.Add(EGloamSlot::Weapon, MoveTemp(Drawn));
	Hero.Armoury.bSecondOut = !Hero.Armoury.bSecondOut;
	return true;
}

// ---------------------------------------------------------------- Repair

void GloamArmoury::RepairItem(FGloamItem& Item)
{
	// Remarks this version does not know stay. Of its own it takes away what stands twice, and numbers that cannot be.
	int32 Named = 0;
	int32 Stranger = 0;
	int32 Notch = 0;
	int32 Engraved = 0;
	int32 Called = 0;
	uint32 Quirks = 0;
	Item.Notes.RemoveAll([&](const FGloamItemNote& Each)
	{
		if (Each.Kind.IsNone()) { return true; }
		if (Each.Kind == Notes::Named) { return Named++ > 0; }
		if (Each.Kind == Notes::Stranger) { return Each.Count < 0 || Each.Count > 2 || Stranger++ > 0; }
		if (Each.Kind == Notes::Notch) { return Notch++ > 0; }
		if (Each.Kind == Notes::Engraved) { return Engraved++ > 0; }
		if (Each.Kind == Notes::Called) { return Each.Count < 0 || Called++ > 0; }
		if (Each.Kind == Notes::Quirk)
		{
			const uint32 Bit = Each.Count == 1 || Each.Count == 2 ? 1u << Each.Count : 0u;
			const bool bBad = Bit == 0 || (Quirks & Bit) != 0;
			Quirks |= Bit;
			return bBad;
		}
		return false;
	});
	for (FGloamItemNote& Each : Item.Notes)
	{
		if (Each.Kind == Notes::Notch) { Each.Count = FMath::Clamp(Each.Count, 0, GloamArmouryGrowthLocal::MostCount); }
		if (Each.Kind == Notes::Pearl) { Each.Count = FMath::Clamp(Each.Count, 1, PearlSizes); }
	}
	if (NameOf(Item)) { Item.Power = EGloamPower::None; }
}

void GloamArmoury::RepairHero(FGloamHeroSave& Hero)
{
	FGloamArmourySave& Save = Hero.Armoury;
	if (!Save.bStarted)
	{
		Save.bStarted = true;
		if (Hero.FloorVisits == 0)
		{
			Save.bWeightSeen = true;                // a new hero learns weight with the first heavy coat, nothing changes for them
		}
		constexpr int32 OldLevel = 30;
		if (Hero.Level > OldLevel)
		{
			const auto Know = [&Save](const FGloamItem& Item)
			{
				const FGloamKindRow* Row = Item.IsValid() ? Kind(Item.Base) : nullptr;
				if (Row)
				{
					int32& Points = Save.FamilyUse.FindOrAdd(Row->Family);
					Points = FMath::Max(Points, PointsFor(5));
				}
			};
			for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { Know(Pair.Value); }
			for (const FGloamItem& Item : Hero.Pack) { Know(Item); }
			Know(Hero.SecondWeapon);
		}
	}
	for (TPair<FName, int32>& Pair : Save.FamilyUse) { Pair.Value = FMath::Clamp(Pair.Value, 0, PointsFor(TopGrade)); }
	for (TPair<FName, int32>& Pair : Save.Whetstones) { Pair.Value = FMath::Clamp(Pair.Value, 0, StoneMost); }
	constexpr int32 MostPearls = 9999;
	for (TPair<FName, int32>& Pair : Save.Pearls) { Pair.Value = FMath::Clamp(Pair.Value, 0, MostPearls); }

	// Names, rubbings and kinds of a later version stay in the lists; only what stands twice goes.
	for (TArray<FName>* List : { &Save.AwakeNames, &Save.Rubbings, &Save.KindsHeld })
	{
		TArray<FName> Once;
		for (const FName Each : *List)
		{
			if (!Each.IsNone()) { Once.AddUnique(Each); }
		}
		*List = MoveTemp(Once);
	}
	// More pearls than seats can only come from a change of the rules: the last ones go back into the tray.
	const auto Trim = [&Hero](FGloamItem& Item)
	{
		while (Item.IsValid() && GloamArmouryGrowthLocal::CountOf(Item, Notes::Pearl) > Seats(Item)
			&& TakePearl(Hero, Item, GloamArmouryGrowthLocal::CountOf(Item, Notes::Pearl) - 1)) {}
	};
	for (TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { Trim(Pair.Value); }
	for (FGloamItem& Item : Hero.Pack) { Trim(Item); }
	Trim(Hero.SecondWeapon);
}

#undef LOCTEXT_NAMESPACE
