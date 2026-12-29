// Rules of the great armoury: lookups, the sum behind each blow, weight, finds. What grows with a hero stands in GloamArmouryGrowth.cpp.
#include "Rules/GloamArmoury.h"
#include "Rules/GloamReach.h"
#include "Rules/GloamAtlas.h"

namespace GloamArmouryLocal
{
	// The weapon each class begins with. Its row is what the class does today, and all others are measured by it.
	struct FMeasure
	{
		const TCHAR* First;
		float Seconds;                              // cooldown of the basic attack at rank 1, from GloamTables
	};

	const FMeasure& MeasureOf(EGloamHeroClass Who)
	{
		static const FMeasure Rows[] = {
			{ TEXT("Lampstaff"), 0.42f }, { TEXT("ClapperMaul"), 0.55f }, { TEXT("ReelBow"), 0.34f }, { TEXT("WickKnives"), 0.26f }, { TEXT("WindingKey"), 0.36f },
			{ TEXT("SaltCrook"), .39f }, { TEXT("AnvilHammer"), .53f }, { TEXT("BriarBow"), .35f }, { TEXT("ArcKnives"), .27f }, { TEXT("MourningStaff"), .41f },
#include "Rules/GloamReachMeasures.inl"
		};
		static_assert(UE_ARRAY_COUNT(Rows) == GloamCount<EGloamHeroClass>());
		return Rows[FMath::Clamp(GloamIndex(Who), 0, GloamCount<EGloamHeroClass>() - 1)];
	}

	// Two rows fell more than a tenth short of the others in the fights on paper (Ahead/Paper/weapons). The rows themselves are written by
	// a tool, so what they lack is added here.
	float Mended(FName Base)
	{
		static const FName Harpoon(TEXT("HarpoonGun"));
		static const FName Hammer(TEXT("SpringHammer"));
		return Base == Harpoon ? 1.08f : Base == Hammer ? 1.07f : 1.f;
	}

	// An average blow of the row of today, in listed hits: the same numbers as GloamRulesInner::BasicBlow.
	float AverageOf(EGloamHeroClass Who)
	{
		return Who == EGloamHeroClass::Bellwarden ? 3.6f / 3.f : Who == EGloamHeroClass::Wickblade ? (3.f + 1.6f / 0.7f) / 4.f : 1.f;
	}

	bool IsFarClass(EGloamHeroClass Who)
	{
		Who = GloamReach::Parent(Who);
		return Who == EGloamHeroClass::Wizard || Who == EGloamHeroClass::Harrier || Who == EGloamHeroClass::Clockwright || Who == EGloamHeroClass::Tidecaller || Who == EGloamHeroClass::Thornkeeper || Who == EGloamHeroClass::Gravebinder;
	}

	float FarthestOf(const TArray<FGloamMove>& Row)
	{
		float Most = 0.f;
		for (const FGloamMove& Move : Row) { Most = FMath::Max(Most, Move.Reach); }
		return Most;
	}

	bool Shoots(const TArray<FGloamMove>& Row)
	{
		return FarthestOf(Row) >= GloamArmoury::ShootReach || Row.ContainsByPredicate([](const FGloamMove& Move)
			{ return Move.Shape == EGloamMove::Shot || Move.Shape == EGloamMove::Fan || Move.Shape == EGloamMove::Toss; });
	}

	float Length(const TArray<FGloamMove>& Row)
	{
		float All = 0.f;
		for (const FGloamMove& Move : Row) { All += Move.Seconds; }
		return All;
	}

	float StrikingLength(const TArray<FGloamMove>& Row)
	{
		float All = 0.f;
		for (const FGloamMove& Move : Row) { All += Move.Shape == EGloamMove::Load ? 0.f : Move.Seconds; }
		return All;
	}

	// The time it takes to load is paid into the blows before it.
	float Paid(const TArray<FGloamMove>& Row) { return Length(Row) / FMath::Max(StrikingLength(Row), 0.01f); }

	// Weights only shift damage inside a row, they never add to it.
	float Balance(const TArray<FGloamMove>& Row)
	{
		float Plain = 0.f;
		float Weighed = 0.f;
		for (const FGloamMove& Move : Row)
		{
			const float Part = Move.Seconds * GloamArmoury::Share(Move);
			Plain += Part;
			Weighed += Part * Move.Weight;
		}
		return Plain / FMath::Max(Weighed, 0.0001f);
	}

	// Listed hits for one second and share 1, so that the first weapon of a class does exactly what the class does today.
	float Norm(EGloamHeroClass Who)
	{
		static const TArray<float> All = []()
		{
			TArray<float> Out;
			for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
			{
				const EGloamHeroClass Each = static_cast<EGloamHeroClass>(Index);
				const FGloamKindRow* First = GloamArmoury::Kind(FName(MeasureOf(Each).First));
				float Shares = 0.f;
				if (First)
				{
					for (const FGloamMove& Move : First->Row) { Shares += Move.Seconds * GloamArmoury::Share(Move); }
				}
				Out.Add(First ? AverageOf(Each) * static_cast<float>(First->Row.Num()) / FMath::Max(Shares, 0.01f) : 1.f);
			}
			return Out;
		}();
		return All[FMath::Clamp(GloamIndex(Who), 0, All.Num() - 1)];
	}

	int32 LastStrike(const TArray<FGloamMove>& Row)
	{
		for (int32 Index = Row.Num() - 1; Index >= 0; --Index)
		{
			if (Row[Index].Shape != EGloamMove::Load) { return Index; }
		}
		return INDEX_NONE;
	}

	// A stranger takes the place of the blow whose time is nearest to its own; of two alike, the later one.
	int32 PlaceFor(const TArray<FGloamMove>& Row, const FGloamMove& Stranger)
	{
		int32 Best = INDEX_NONE;
		float Off = 1000.f;
		for (int32 Index = 0; Index < Row.Num(); ++Index)
		{
			const float Here = FMath::Abs(Row[Index].Seconds - Stranger.Seconds);
			if (Row[Index].Shape != EGloamMove::Load && Here <= Off + 0.0001f)
			{
				Best = Index;
				Off = Here;
			}
		}
		return Best;
	}

	// Every item has rolls of its own that do not touch the stream it was found with.
	FRandomStream OwnStream(const FGloamItem& Item, uint32 Salt)
	{
		return FRandomStream(static_cast<int32>(HashCombine(HashCombine(HashCombine(Item.Id.A, Item.Id.B), HashCombine(Item.Id.C, Item.Id.D)), Salt)));
	}

	template <typename TRow>
	TMap<FName, int32> IndexById(const TArray<TRow>& Rows, FName TRow::* Id)
	{
		TMap<FName, int32> Out;
		for (int32 Index = 0; Index < Rows.Num(); ++Index) { Out.Add(Rows[Index].*Id, Index); }
		return Out;
	}

	template <typename TRow>
	const TRow* Look(const TArray<TRow>& Rows, const TMap<FName, int32>& Index, FName Id)
	{
		const int32* At = Id.IsNone() ? nullptr : Index.Find(Id);
		return At ? &Rows[*At] : nullptr;
	}
}

// ---------------------------------------------------------------- Lookups

#define GLOAM_LOOK(Row, Function, Table, Key) \
	const Row* GloamArmoury::Function(FName Id) \
	{ \
		static const TMap<FName, int32> Index = GloamArmouryLocal::IndexById(Table(), &Row::Key); \
		return GloamArmouryLocal::Look(Table(), Index, Id); \
	}

GLOAM_LOOK(FGloamFamilyRow, Family, Families, Id)
GLOAM_LOOK(FGloamKindRow, Kind, Kinds, Base)
GLOAM_LOOK(FGloamOffhandRow, Offhand, Offhands, Base)
GLOAM_LOOK(FGloamClothFamily, ClothFamily, ClothFamilies, Id)
GLOAM_LOOK(FGloamClothRow, Cloth, Clothes, Base)
GLOAM_LOOK(FGloamNamedRow, FindNamed, Named, Id)
GLOAM_LOOK(FGloamSetRow, FindSetRow, SetRows, Id)
GLOAM_LOOK(FGloamQuirkRow, Quirk, Quirks, Id)
GLOAM_LOOK(FGloamPearlRow, Pearl, Pearls, Id)
GLOAM_LOOK(FGloamEngravingRow, Engraving, Engravings, Id)

#undef GLOAM_LOOK

const FGloamGradeRow& GloamArmoury::Grade(EGloamRarity Rarity)
{
	static const FGloamGradeRow Empty;
	const FGloamGradeRow* Row = Grades().FindByPredicate([Rarity](const FGloamGradeRow& Each) { return Each.Id == Rarity; });
	return Row ? *Row : Empty;
}

uint64 GloamArmoury::ClassesOf(const FGloamKindRow& Kind)
{
	const FGloamFamilyRow* Row = Family(Kind.Family);
	if (Kind.From == 4 || Kind.From == 10)          // those stay with the one class that their own round gave them
	{
		const FGloamItemBase* Base = GloamRules::FindBase(Kind.Base);
		return Base ? Base->ClassMask : 0u;
	}
	return Row ? Row->ClassMask : 0u;
}

// ---------------------------------------------------------------- Rows for the tables of the game

// Runs while GloamRules::ItemBases() is being made: nothing here may ask for that table.
void GloamArmoury::AddBases(TArray<FGloamItemBase>& Rows)
{
	const auto Add = [&Rows](FName Id, EGloamSlot Slot, const FText& Name, const TArray<FGloamAffix>& Stats, FName Mesh, uint64 ClassMask)
	{
		FGloamItemBase& Row = Rows.AddDefaulted_GetRef();
		Row.Id = Id;
		Row.Slot = Slot;
		Row.Name = Name;
		Row.Stats = Stats;
		Row.HeldMesh = Mesh;
		Row.ClassMask = ClassMask;
	};
	const auto Widen = [&Rows](FName Id, uint64 ClassMask)
	{
		if (FGloamItemBase* Row = Rows.FindByPredicate([Id](const FGloamItemBase& Each) { return Each.Id == Id; }))
		{
			Row->ClassMask |= ClassMask;
		}
	};
	for (const FGloamKindRow& Each : Kinds())
	{
		const FGloamFamilyRow* Of = Family(Each.Family);
		if (!Of) { continue; }
		if (Each.From == 11) { Add(Each.Base, EGloamSlot::Weapon, Each.Name, Each.Stats, Each.Mesh, Of->ClassMask); }
		else if (Each.From == 1) { Widen(Each.Base, Of->ClassMask); }
	}
	for (const FGloamOffhandRow& Each : Offhands())
	{
		if (Each.From == 11) { Add(Each.Base, EGloamSlot::Offhand, Each.Name, Each.Stats, Each.Mesh, Each.ClassMask); }
		else if (Each.From == 1) { Widen(Each.Base, Each.ClassMask); }
	}
	for (const FGloamClothRow& Each : Clothes())
	{
		if (Each.From == 11) { Add(Each.Base, Each.Slot, Each.Name, Each.Stats, NAME_None, ~0ull); }
	}
	for (const FGloamJewelRow& Each : Jewels())
	{
		Add(Each.Base, Each.Slot, Each.Name, Each.Stats, NAME_None, ~0ull);
	}
}

void GloamArmoury::AddSets(TArray<FGloamSetInfo>& Rows, TMap<FName, TArray<FText>>& PieceNames)
{
	for (const FGloamSetRow& Each : SetRows())
	{
		FGloamSetInfo& Row = Rows.AddDefaulted_GetRef();
		Row.Id = Each.Id;
		Row.Power = EGloamSetPower::None;           // the mask of the sheet has no room for twenty more: ask WorksOf
		Row.Name = Each.Name;
		Row.Blurb = Each.FourText;
		Row.Pieces = Each.Pieces;
		Row.Two = Each.Two;
		Row.ClassMask = Each.ClassMask;
		PieceNames.Add(Each.Id, Each.PieceNames);
	}
}

// ---------------------------------------------------------------- The sum behind each blow

float GloamArmoury::Share(const FGloamMove& Move)
{
	switch (Move.Shape)
	{
	case EGloamMove::Cut:   return Move.Arc <= 90.f ? 0.95f : Move.Arc <= 140.f ? 0.88f : 0.80f;
	case EGloamMove::Spot:  return 0.92f;
	case EGloamMove::Slam:  return 0.80f;
	case EGloamMove::Ring:  return 0.70f;
	case EGloamMove::Pull:  return 0.85f;
	case EGloamMove::Fan:   return 1.05f;           // when every shot of it strikes
	case EGloamMove::Cone:  return 0.80f;
	case EGloamMove::Toss:  return 0.96f;           // both ways together
	case EGloamMove::Load:  return 0.f;
	default:                return 1.f;
	}
}

bool GloamArmoury::IsNear(const TArray<FGloamMove>& Row, EGloamHeroClass Who)
{
	return GloamArmouryLocal::IsFarClass(Who) && GloamArmouryLocal::FarthestOf(Row) < NearReach;
}

float GloamArmoury::Nearness(const TArray<FGloamMove>& Row, EGloamHeroClass Who)
{
	if (GloamArmouryLocal::IsFarClass(Who))
	{
		return IsNear(Row, Who) ? 1.15f : 1.f;
	}
	return GloamArmouryLocal::Shoots(Row) ? 0.87f : 1.f;
}

FGloamRowNow GloamArmoury::RowWith(const FGloamKindRow& Kind, int32 Spare)
{
	FGloamRowNow Now;
	Now.Kind = &Kind;
	Now.Row = Kind.Row;
	Now.Fit = Kind.Fit * GloamArmouryLocal::Mended(Kind.Base);
	const FGloamFamilyRow* Of = Family(Kind.Family);
	if (Of && Of->Spare.IsValidIndex(Spare) && Spare < 3)
	{
		const int32 Place = GloamArmouryLocal::PlaceFor(Now.Row, Of->Spare[Spare]);
		if (Place != INDEX_NONE)
		{
			Now.Row[Place] = Of->Spare[Spare];
			Now.Stranger = Place;
			Now.Fit *= Kind.SpareFit[Spare];
		}
	}
	return Now;
}

FGloamRowNow GloamArmoury::RowOf(const FGloamItem& Item)
{
	const FGloamKindRow* Row = Item.IsValid() ? Kind(Item.Base) : nullptr;
	if (!Row)
	{
		return FGloamRowNow();
	}
	const FGloamItemNote* Stranger = Note(Item, Notes::Stranger);
	return RowWith(*Row, Stranger && Stranger->Row == Row->Family ? Stranger->Count : INDEX_NONE);
}

float GloamArmoury::Worth(const FGloamRowNow& Now, int32 Blow, EGloamHeroClass Who)
{
	using namespace GloamArmouryLocal;
	if (!Now.Kind || !Now.Row.IsValidIndex(Blow) || Now.Row[Blow].Shape == EGloamMove::Load)
	{
		return 0.f;
	}
	const FGloamMove& Move = Now.Row[Blow];
	const FGloamKindRow& Kind = *Now.Kind;
	if (Kind.Own <= 0.f)
	{
		return Move.Seconds * Share(Move) * Move.Weight * Balance(Now.Row) * Paid(Now.Row) * Nearness(Now.Row, Who) * Norm(Who) * Now.Fit;
	}
	// Round four weighed these itself: they keep that strength for each second, whatever their shapes.
	const float ASecond = Kind.Own * Paid(Kind.Row) / MeasureOf(Who).Seconds * Now.Fit;
	if (Blow != Now.Stranger)
	{
		return Move.Seconds * Move.Weight * ASecond;
	}
	float All = 0.f;
	float Shares = 0.f;
	for (const FGloamMove& Each : Kind.Row)
	{
		if (Each.Shape == EGloamMove::Load) { continue; }
		All += Each.Seconds * Each.Weight * ASecond;
		Shares += Each.Seconds * Share(Each);
	}
	return All / FMath::Max(Shares, 0.01f) * Move.Seconds * Share(Move);
}

float GloamArmoury::HeldSeconds(const FGloamRowNow& Now)
{
	const int32 Last = GloamArmouryLocal::LastStrike(Now.Row);
	return Now.Kind && Last != INDEX_NONE ? Now.Kind->Gather + 0.5f * Now.Row[Last].Seconds : 0.f;
}

float GloamArmoury::HeldWorth(const FGloamRowNow& Now, EGloamHeroClass Who)
{
	// Held to the full, a row is worth 5% more a second than tapped. What the end does besides comes on top.
	constexpr float HeldMore = 1.05f;
	const int32 Last = GloamArmouryLocal::LastStrike(Now.Row);
	if (!Now.Kind || Last == INDEX_NONE)
	{
		return 0.f;
	}
	const float Before = GloamArmouryLocal::Length(Now.Row);
	const float Rate = RowRate(Now, Who);
	return HeldMore * Rate * (Before - Now.Row[Last].Seconds + HeldSeconds(Now)) - (Rate * Before - Worth(Now, Last, Who));
}

float GloamArmoury::RowRate(const FGloamRowNow& Now, EGloamHeroClass Who)
{
	float All = 0.f;
	for (int32 Blow = 0; Blow < Now.Row.Num(); ++Blow) { All += Worth(Now, Blow, Who); }
	return All / FMath::Max(GloamArmouryLocal::Length(Now.Row), 0.01f);
}

float GloamArmoury::GaugeShare(const FGloamRowNow& Now, int32 Blow, EGloamHeroClass Who)
{
	return Now.Row.IsValidIndex(Blow) && Now.Row[Blow].Shape != EGloamMove::Load
		? Now.Row[Blow].Seconds * GloamArmouryLocal::Paid(Now.Row) / GloamArmouryLocal::MeasureOf(Who).Seconds : 0.f;
}

EGloamHide GloamArmoury::HideOf(EGloamFoeKind Foe)
{
	// Used on every basic attack and by the lock indicator. Rows are
	// immutable, so we can index them once instead of scanning 193 entries.
	static const TArray<EGloamHide> HidesByKind = []()
	{
		TArray<EGloamHide> Map;
		Map.Init(EGloamHide::None, GloamCount<EGloamFoeKind>());
		for (const FGloamFoeHide& Each : Hides())
		{
			const int32 I = GloamIndex(Each.Foe);
			if (Map.IsValidIndex(I) && Map[I] == EGloamHide::None) { Map[I] = Each.Hide; }
		}
		return Map;
	}();
	const int32 I = GloamIndex(Foe);
	return HidesByKind.IsValidIndex(I) ? HidesByKind[I] : EGloamHide::None;
}

float GloamArmoury::HurtFactor(EGloamHurt Hurt, EGloamHide Hide)
{
	constexpr float Good = 1.15f;
	constexpr float Poor = 0.90f;
	switch (Hurt)
	{
	case EGloamHurt::Edge:   return Hide == EGloamHide::Soft ? Good : Hide == EGloamHide::Hard ? Poor : 1.f;
	case EGloamHurt::Weight: return Hide == EGloamHide::Hard ? Good : Hide == EGloamHide::Wrapped ? Poor : 1.f;
	case EGloamHurt::Point:  return Hide == EGloamHide::Wrapped ? Good : Hide == EGloamHide::Soft ? Poor : 1.f;
	default:                 return 1.f;
	}
}

// ---------------------------------------------------------------- Weight

int32 GloamArmoury::WeightOf(const FGloamHeroSave& Hero)
{
	int32 Sum = 0;
	for (const EGloamSlot Slot : { EGloamSlot::Helmet, EGloamSlot::Chest, EGloamSlot::Gloves, EGloamSlot::Boots })
	{
		const FGloamItem* Item = Hero.Worn.Find(Slot);
		if (!Item || !Item->IsValid()) { continue; }
		const FGloamClothRow* Row = Cloth(Item->Base);
		Sum += (Row ? Row->Weight : 1) * (Slot == EGloamSlot::Chest ? 2 : 1);      // what only errands bring counts as middle
	}
	return Sum;
}

const FGloamHeftRow& GloamArmoury::HeftRow(int32 Weight)
{
	static const FGloamHeftRow Empty;
	const FGloamHeftRow* Row = Hefts().FindByPredicate([Weight](const FGloamHeftRow& Each) { return Weight >= Each.From && Weight <= Each.To; });
	return Row ? *Row : Empty;
}

const FGloamHeftRow& GloamArmoury::HeftWorn(const FGloamHeroSave& Hero)
{
	constexpr int32 AnyMiddle = 5;
	return HeftRow(Hero.Armoury.bWeightSeen ? WeightOf(Hero) : AnyMiddle);
}

int32 GloamArmoury::PlacesOf(const FGloamHeroSave& Hero, FName ClothFamilyId)
{
	int32 Count = 0;
	for (const EGloamSlot Slot : { EGloamSlot::Helmet, EGloamSlot::Chest, EGloamSlot::Gloves, EGloamSlot::Boots })
	{
		const FGloamItem* Item = Hero.Worn.Find(Slot);
		const FGloamClothRow* Row = Item && Item->IsValid() ? Cloth(Item->Base) : nullptr;
		Count += Row && Row->Family == ClothFamilyId ? 1 : 0;
	}
	return Count;
}

// ---------------------------------------------------------------- Finds

EGloamSlot GloamArmoury::RollSlot(FRandomStream& Rng)
{
	struct FShare { EGloamSlot Slot; int32 Percent; };
	static const FShare Shares[] = { { EGloamSlot::Weapon, 15 }, { EGloamSlot::Offhand, 9 }, { EGloamSlot::Helmet, 13 }, { EGloamSlot::Chest, 13 },
		{ EGloamSlot::Gloves, 13 }, { EGloamSlot::Boots, 13 }, { EGloamSlot::Amulet, 9 }, { EGloamSlot::RingLeft, 15 } };
	int32 Roll = Rng.RandHelper(100);
	for (const FShare& Each : Shares)
	{
		Roll -= Each.Percent;
		if (Roll < 0) { return Each.Slot; }
	}
	return EGloamSlot::RingLeft;
}

FGloamFindPick GloamArmoury::PickBase(FRandomStream& Rng, EGloamRarity Rarity, EGloamSlot Slot, EGloamHeroClass ForClass, const FGloamFindPlace& Place)
{
	const uint64 Wanted = ForClass < EGloamHeroClass::Count ? GloamRulesInner::ClassBit(ForClass) : ~0ull;
	const EGloamSlot Seat = Slot == EGloamSlot::None ? RollSlot(Rng) : Slot;
	const auto Suits = [Wanted, Seat](const FGloamItemBase& Base)
	{
		return (Base.ClassMask & Wanted) != 0 && GloamRulesInner::SlotBit(Base.Slot) == GloamRulesInner::SlotBit(Seat);
	};

	// Both numbers are always drawn, so that what follows in the stream does not depend on whether there is a name.
	const float NameRoll = Rng.GetFraction();
	const float WhichRoll = Rng.GetFraction();
	FGloamFindPick Pick;
	if (NameRoll < Grade(Rarity).Named)
	{
		// Region and boss do not add up: a name is three times as likely where either is right.
		const auto Weight = [&Place](const FGloamNamedRow& Row)
		{
			const bool bHere = GloamAtlas::Belongs(Place.Region, Row.Region) || (Place.Boss < EGloamFoeKind::Count && Row.Boss == Place.Boss);
			return bHere ? 3.f : 1.f;
		};
		TArray<const FGloamNamedRow*> Names;
		float All = 0.f;
		for (const FGloamNamedRow& Row : Named())
		{
			const FGloamItemBase* Base = Row.Rarity == Rarity ? GloamRules::FindBase(Row.Base) : nullptr;
			if (Base && Suits(*Base))
			{
				Names.Add(&Row);
				All += Weight(Row);
			}
		}
		float Left = WhichRoll * All;
		for (const FGloamNamedRow* Row : Names)
		{
			Left -= Weight(*Row);
			if (Left < 0.f || Row == Names.Last())
			{
				Pick.Base = Row->Base;
				Pick.Named = Row->Id;
				return Pick;
			}
		}
	}

	// Regular chest and salvage rolls all use this immutable pool. Avoid scanning
	// the entire catalogue or allocating a fresh array for every monster drop.
	struct FCatalogue
	{
		TArray<const FGloamItemBase*> Pools[GloamCount<EGloamHeroClass>()+1][GloamCount<EGloamSlot>()];
		FCatalogue()
		{
			for (const auto& Base : GloamRules::ItemBases())
			{
				const int32 S=GloamIndex(Base.Slot==EGloamSlot::RingRight?EGloamSlot::RingLeft:Base.Slot);
				Pools[GloamCount<EGloamHeroClass>()][S].Add(&Base);
				for (int32 I=0;I<GloamCount<EGloamHeroClass>();++I)
				{
					if (Base.ForClass(static_cast<EGloamHeroClass>(I))) { Pools[I][S].Add(&Base); }
				}
			}
		}
	};
	if (Seat >= EGloamSlot::Count) { return Pick; }
	static const FCatalogue Book;
	const int32 Column=GloamIndex(Seat==EGloamSlot::RingRight?EGloamSlot::RingLeft:Seat);
	const auto& Choices=Book.Pools[FMath::Min(GloamIndex(ForClass),GloamCount<EGloamHeroClass>())][Column];
	const FGloamFinder Read = !Place.Finder && Place.Hero ? FinderOf(*Place.Hero) : FGloamFinder();
	const FGloamFinder* Finder = Place.Finder ? Place.Finder : Place.Hero ? &Read : nullptr;
	if (Seat == EGloamSlot::Weapon && Finder && Choices.Num() > 0)
	{
		// 60% families in hand on the last ten floors, 25% other families, 15% kinds never held.
		const auto IsUsed = [Finder](const FGloamItemBase* Base)
		{
			const FGloamKindRow* Row = Kind(Base->Id);
			return Row && Finder->Lately.Contains(Row->Family);
		};
		const int32 Roll = Rng.RandHelper(100);
		TArray<const FGloamItemBase*> Group;
		for (const FGloamItemBase* Base : Choices)
		{
			const bool bIn = Roll < 60 ? IsUsed(Base) : Roll < 85 ? !IsUsed(Base) : !Finder->Kinds.Contains(Base->Id);
			if (bIn) { Group.Add(Base); }
		}
		if (Group.Num() > 0) { Pick.Base = Group[Rng.RandHelper(Group.Num())]->Id; return Pick; }
	}
	if (Choices.Num() > 0)
	{
		Pick.Base = Choices[Rng.RandHelper(Choices.Num())]->Id;
	}
	return Pick;
}

void GloamArmoury::Finish(FGloamItem& Item, FName NamedId)
{
	const FGloamNamedRow* Row = FindNamed(NamedId);
	if (Row && Row->Base == Item.Base && Row->Rarity == Item.Rarity && !Note(Item, Notes::Named))
	{
		FGloamItemNote& Mark = Item.Notes.AddDefaulted_GetRef();
		Mark.Kind = Notes::Named;
		Mark.Row = Row->Id;
		Item.Power = EGloamPower::None;             // a named thing does its one thing and nothing else
		GloamRulesInner::NameItem(Item);
	}
	const FGloamKindRow* Weapon = Kind(Item.Base);
	if (Weapon && !Note(Item, Notes::Stranger))
	{
		constexpr uint32 Salt = 0x57A6u;
		FRandomStream Own = GloamArmouryLocal::OwnStream(Item, Salt);
		const float Roll = Own.GetFraction();
		const int32 Which = Own.RandHelper(3);
		if (Roll < Grade(Item.Rarity).Stranger)
		{
			FGloamItemNote& Mark = Item.Notes.AddDefaulted_GetRef();
			Mark.Kind = Notes::Stranger;
			Mark.Row = Weapon->Family;
			Mark.Count = Which;
		}
	}
}

FGloamFinder GloamArmoury::FinderOf(const FGloamHeroSave& Hero)
{
	constexpr int32 Lately = 10;                    // floors
	FGloamFinder Out;
	for (const TPair<FName, int32>& One : Hero.Armoury.FamilyLast) { if (Hero.FloorVisits - One.Value <= Lately) { Out.Lately.Add(One.Key); } }
	// What is in hand counts, also when it was put there long ago.
	const FGloamItem* Weapon = Hero.Worn.Find(EGloamSlot::Weapon);
	if (const FGloamKindRow* Row = Weapon && Weapon->IsValid() ? Kind(Weapon->Base) : nullptr) { Out.Lately.AddUnique(Row->Family); }
	Out.Kinds = Hero.Armoury.KindsHeld;
	return Out;
}

void GloamArmoury::Held(FGloamHeroSave& Hero, FName Base)
{
	if (const FGloamKindRow* Row = Kind(Base))
	{
		Hero.Armoury.FamilyLast.Add(Row->Family, Hero.FloorVisits);
		Hero.Armoury.KindsHeld.AddUnique(Row->Base);
	}
}
