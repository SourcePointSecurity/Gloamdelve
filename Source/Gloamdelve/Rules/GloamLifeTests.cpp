// Origins, habits, marks, scars and builds, without a world. The same file runs in the engine and in Ahead/Core/Life.
#include "GloamHero.h"
#include "GloamRules.h"
#include "Misc/AutomationTest.h"
#include "Rules/GloamBuilds.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamPaths.h"
#if __has_include("Rules/GloamCrossroads.h")
#include "Rules/GloamCrossroads.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamLifeTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using EWhat = EGloamLifeWhat;
	using EWhen = EGloamLifeWhen;

	// Which other parts of the game have come is one list for the whole program. A test says what it needs, and puts back what it found.
	struct FPartsHere
	{
		TArray<EGloamLifeNeed> Were;
		explicit FPartsHere(bool bAll)
		{
			for (int32 Need = 1; Need < static_cast<int32>(EGloamLifeNeed::Count); ++Need) { if (GloamLife::IsThere(static_cast<EGloamLifeNeed>(Need))) { Were.Add(static_cast<EGloamLifeNeed>(Need)); } }
			Set(bAll);
		}
		~FPartsHere() { Set(false); for (const EGloamLifeNeed Each : Were) { GloamLife::Arrived(Each); } }
		void Set(bool bAll) const
		{
			for (int32 Need = 1; Need < static_cast<int32>(EGloamLifeNeed::Count); ++Need)
			{
				if (bAll) { GloamLife::Arrived(static_cast<EGloamLifeNeed>(Need)); } else { GloamLife::Forget(static_cast<EGloamLifeNeed>(Need)); }
			}
		}
	};

	UGloamHero* NewHero(int32 Seed, int32 Level, EGloamHeroClass Class = EGloamHeroClass::Wizard)
	{
		FGloamHeroSave Data;
		Data.HeroSeed = Seed;
		Data.Level = Level;
		Data.HeroClass = Class;
		Data.DeepestFloor = Level;
		Data.CurrentFloor = Level;
		Data.Filings = 100000;
		UGloamHero* Hero = NewObject<UGloamHero>();
		Hero->LoadFrom(Data);
		return Hero;
	}

	// How much of a fight each thing holds. Guesses, but the same for all rows, so they can be weighed against each other.
	float HoldsFor(EWhen When)
	{
		switch (When)
		{
		case EWhen::Always:     return 1.f;
		case EWhen::LowHealth:  return 0.15f;
		case EWhen::FullHealth: return 0.45f;
		case EWhen::FullGauge:  return 0.30f;
		case EWhen::LowGauge:   return 0.30f;
		case EWhen::Still:      return 0.40f;
		case EWhen::AfterHurt:  return 0.35f;
		case EWhen::HeavyPack:  return 0.35f;
		case EWhen::WithFriend: return 0.60f;
		case EWhen::NoFriend:   return 0.40f;
		case EWhen::LongAway:   return 0.55f;
		case EWhen::DarkFloor:  return 0.12f;
		case EWhen::Early:      return 0.45f;
		case EWhen::Late:       return 0.25f;
		case EWhen::Calm:       return 0.45f;
		case EWhen::Alone:      return 0.25f;
		case EWhen::Crowd:      return 0.40f;
		case EWhen::Locked:     return 0.45f;
		case EWhen::NotLocked:  return 0.35f;
		case EWhen::Common:     return 0.60f;
		case EWhen::Elite:      return 0.25f;
		case EWhen::Boss:       return 0.15f;
		case EWhen::Named:      return 0.03f;
		case EWhen::Near:       return 0.50f;
		case EWhen::Far:        return 0.20f;
		case EWhen::Fresh:      return 0.15f;
		case EWhen::Ailing:     return 0.45f;
		case EWhen::Sound:      return 0.55f;
		case EWhen::Opening:    return 0.03f;
		case EWhen::Basic:      return 0.40f;
		case EWhen::SameSkill:  return 0.45f;
		case EWhen::OtherSkill: return 0.55f;
		default:                return 0.30f;       // one of four elements, for a hero who has bent his gear a little towards it
		}
	}

	// Worth of one effect in points: a point is one percent more harm done, or one percent less taken.
	float Worth(const FGloamLifeEffect& Each)
	{
		float Point = 0.f;
		switch (Each.What)
		{
		case EWhat::Strike:       Point = 100.f; break;
		case EWhat::Hurt:         Point = -70.f; break;         // foes' blows can be dodged, so a share of them counts for less
		case EWhat::HazardFoe:    Point = 7.f; break;
		case EWhat::HazardHero:   Point = -6.f; break;
		case EWhat::Speed:        Point = 45.f; break;
		case EWhat::Heal:         Point = 32.f; break;
		case EWhat::Tonic:        Point = 16.f; break;
		case EWhat::Wake:         Point = -7.f; break;
		case EWhat::Gauge:        Point = 25.f; break;
		case EWhat::Filings:      Point = 9.f; break;
		case EWhat::Xp:           Point = 50.f; break;
		case EWhat::Price:        Point = -14.f; break;
		case EWhat::Smash:        Point = 4.f; break;
		case EWhat::Push:         Point = -3.f; break;
		case EWhat::React:        Point = 8.f; break;
		case EWhat::Shrine:       Point = 3.f; break;
		case EWhat::Cast:         Point = 80.f; break;
		case EWhat::Cooldown:     Point = -50.f; break;
		case EWhat::DodgeRest:    Point = -16.f; break;
		case EWhat::Luck:         Point = 25.f; break;
		case EWhat::TonicSeconds: Point = -0.35f; break;
		case EWhat::Tonics:       Point = 4.f; break;
		case EWhat::ChestItems:   Point = 3.f; break;
		case EWhat::LateWindow:   Point = 60.f; break;
		default: break;
		}
		return Point * Each.Value * HoldsFor(Each.When) * (Each.And == EWhen::Always ? 1.f : HoldsFor(Each.And));
	}

	float WorthOf(EGloamLifeGift Gift)
	{
		switch (Gift)
		{
		case EGloamLifeGift::LastBreath:      return 4.f;
		case EGloamLifeGift::SingersWait:     return 0.5f;
		case EGloamLifeGift::FiveSkills:      return 2.f;
		case EGloamLifeGift::FinisherFills:   return 1.5f;
		case EGloamLifeGift::OneSecret:       return 1.5f;
		case EGloamLifeGift::ThirdElement:    return 2.1f;      // one blow in seven or so
		case EGloamLifeGift::BasicElement:    return 2.f;
		case EGloamLifeGift::SmallCannotPush: return 1.f;
		case EGloamLifeGift::StrikeBack:      return 2.7f;
		case EGloamLifeGift::StaggerBurst:    return 1.7f;
		case EGloamLifeGift::EliteFills:      return 1.f;
		case EGloamLifeGift::FreeSkill:       return 1.9f;      // was four when it came every twelve seconds
		case EGloamLifeGift::HeldDodge:       return 2.5f;
		case EGloamLifeGift::WalkThrough:     return 1.f;
		case EGloamLifeGift::SecondDodge:     return 2.2f;      // was four with every ten
		default:                              return 0.f;
		}
	}

	void Weigh(const FGloamLifeRow& Row, float& OutGift, float& OutPrice)
	{
		OutGift = WorthOf(Row.Special);
		OutPrice = 0.f;
		for (const FGloamLifeEffect& Each : Row.Effects) { const float Points = Worth(Each); (Points > 0.f ? OutGift : OutPrice) += FMath::Abs(Points); }
	}

	// Strength of the fight alone: harm done and taken and healing. What finds more or walks further is not in it.
	float Fighting(const FGloamLifeRow& Row)
	{
		float Out = WorthOf(Row.Special);
		if (Row.Special == EGloamLifeGift::OneSecret || Row.Special == EGloamLifeGift::FiveSkills) { Out = 0.f; }
		for (const FGloamLifeEffect& Each : Row.Effects)
		{
			const bool bFight = Each.What != EWhat::Filings && Each.What != EWhat::Xp && Each.What != EWhat::Price && Each.What != EWhat::Smash && Each.What != EWhat::Luck
				&& Each.What != EWhat::Wake && Each.What != EWhat::Shrine && Each.What != EWhat::ChestItems && Each.When != EWhen::Calm;
			Out += bFight ? Worth(Each) : 0.f;
		}
		return Out;
	}

	int32 CountItems(const FGloamHeroSave& Hero, uint32& OutSum)
	{
		int32 Count = 0;
		OutSum = 0;
		for (const FGloamItem& Each : Hero.Pack) { if (Each.IsValid()) { ++Count; OutSum += GetTypeHash(Each.Id); } }
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { if (Pair.Value.IsValid()) { ++Count; OutSum += GetTypeHash(Pair.Value.Id); } }
		return Count;
	}

	int32 CountLenses(const FGloamHeroSave& Hero, int32& OutSum)
	{
		int32 Count = 0;
		OutSum = 0;
		const auto Add = [&](const FGloamLens& Lens) { if (Lens.IsValid()) { ++Count; OutSum += GloamIndex(Lens.Kind) * 1000 + Lens.Quality; } };
		for (const FGloamLens& Each : Hero.Lenses) { Add(Each); }
		for (const TPair<EGloamSpell, FGloamLensRack>& Pair : Hero.SetLenses) { Add(Pair.Value.First); Add(Pair.Value.Second); }
		return Count;
	}

	int32 AllPoints(const FGloamHeroSave& Hero)
	{
		int32 Out = Hero.AttributePoints * 1000000 + Hero.SpellPoints * 1000 + Hero.MasteryPoints;
		for (const TPair<EGloamAttribute, int32>& Pair : Hero.Attributes) { Out += Pair.Value * 1000000; }
		for (const TPair<EGloamSpell, int32>& Pair : Hero.SpellRanks) { Out += Pair.Value * 1000; }
		for (const TPair<FName, int32>& Pair : Hero.Masteries) { Out += Pair.Value; }
		return Out;
	}

	// Spends all points and fills the pack, each time another way.
	void Shape(UGloamHero& Hero, FRandomStream& Rng)
	{
		Hero.AddFilings(20 * Hero.Data().Level);
		Hero.RefundAll();
		const EGloamAttribute Loved = static_cast<EGloamAttribute>(Rng.RandHelper(4));
		while (Hero.Data().AttributePoints > 0) { Hero.SpendAttribute(Rng.FRand() < 0.6f ? Loved : static_cast<EGloamAttribute>(Rng.RandHelper(4))); }
		for (int32 Tries = 0; Tries < 400 && Hero.Data().SpellPoints > 0; ++Tries) { Hero.SpendSpellPoint(GloamRules::Class(Hero.HeroClass()).Spells[Rng.RandHelper(GloamConst::ClassSpellCount)]); }
		const TArray<FGloamMasteryNode>& Nodes = GloamRules::Masteries(Hero.HeroClass());
		for (int32 Tries = 0; Tries < 400 && Hero.MasteryPoints() > 0; ++Tries) { Hero.SpendMastery(Nodes[Rng.RandHelper(Nodes.Num())].Id); }
		for (const EGloamSpell Each : GloamPaths::Skills()) { if (GloamCalling::Knows(Hero.Data(), Each) && GloamPaths::IsOpen(Hero.Data(), Each)) { Hero.ChoosePath(Each, Rng.RandRange(0, 2)); } }
		for (int32 Index = 0; Index < 6; ++Index) { Hero.AddItem(GloamRules::RollItem(Rng, FMath::Max(1, Hero.Data().Level), EGloamRarity::Gilded, EGloamSlot::None, Hero.HeroClass())); }
		for (int32 Index = 0; Index < 6; ++Index) { Hero.EquipFromPack(Rng.RandHelper(Hero.Data().Pack.Num())); }
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Hero.AddLens(GloamRules::RollLens(Rng, Hero.Data().Level, 0.f));
			if (Hero.Data().Lenses.Num() > 0) { Hero.SetLens(GloamRules::Class(Hero.HeroClass()).Spells[Rng.RandHelper(GloamConst::ClassSpellCount)], Rng.RandHelper(2), Rng.RandHelper(Hero.Data().Lenses.Num())); }
		}
		for (const GloamLife::FMark& Row : GloamLife::Marks()) { Hero.Change([&](FGloamHeroSave& Data) { return GloamLife::Turn(Data, Row.Id, Rng.RandRange(1, 2), true); }); }
	}

	void Pretend(FGloamHeroSave& Hero, std::initializer_list<TPair<const TCHAR*, int32>> List)
	{
		for (const TPair<const TCHAR*, int32>& Each : List) { GloamLife::Count(Hero, FName(Each.Key), Each.Value); }
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLifeTablesTest, "Gloamdelve.Life.Tables", GloamLifeTestsLocal::Flags)
bool FGloamLifeTablesTest::RunTest(const FString& Parameters)
{
	using namespace GloamLifeTestsLocal;
	TestEqual(TEXT("origins"), GloamLife::Origins().Num(), 12);
	TestEqual(TEXT("habits"), GloamLife::Habits().Num(), 36);
	TestEqual(TEXT("marks"), GloamLife::Marks().Num(), 12);
	TestEqual(TEXT("scars"), GloamLife::Scars().Num(), 18);
	TestEqual(TEXT("memories"), GloamLife::Memories().Num(), 9);

	TArray<FGloamLifeRow> All;
	All.Append(GloamLife::Origins());
	All.Append(GloamLife::Memories());
	for (const GloamLife::FHabit& Each : GloamLife::Habits()) { All.Add(Each); }
	for (const GloamLife::FScar& Each : GloamLife::Scars()) { All.Add(Each); }
	const int32 WithPrice = All.Num();
	for (const GloamLife::FMark& Each : GloamLife::Marks()) { All.Add(Each.Sides[0]); All.Add(Each.Sides[1]); }
	uint64 Gifts = 0;
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		const FGloamLifeRow& Row = All[Index];
		const FString Name = Row.Id.ToString();
		for (int32 Other = 0; Other < Index; ++Other)
		{
			TestFalse(Name + TEXT(": the id is there twice"), All[Other].Id == Row.Id);
			TestFalse(Name + TEXT(": the name is there twice"), All[Other].Name.EqualTo(Row.Name));
		}
		TestTrue(Name + TEXT(": can be found by its id"), GloamLife::Find(Row.Id) != nullptr && GloamLife::Find(Row.Id)->Id == Row.Id);
		TestTrue(Name + TEXT(": has a name and a gift"), !Row.Name.IsEmpty() && !Row.Gift.IsEmpty());
		TestTrue(Name + TEXT(": fits on a card"), Row.Name.ToString().Len() <= 24 && Row.Gift.ToString().Len() <= 100 && Row.Price.ToString().Len() <= 100);
		TestTrue(Name + TEXT(": does something"), Row.Effects.Num() > 0 || Row.Special != EGloamLifeGift::None);
		if (Index < WithPrice && !Name.StartsWith(TEXT("Memory"))) { TestFalse(Name + TEXT(": has a price"), Row.Price.IsEmpty()); }
		if (Row.Special != EGloamLifeGift::None) { Gifts |= 1ull << static_cast<uint32>(Row.Special); }
		for (const FGloamLifeEffect& Each : Row.Effects)
		{
			const bool bSheet = Each.What == EWhat::Cast || Each.What == EWhat::Cooldown || Each.What == EWhat::DodgeRest || Each.What == EWhat::Luck;
			TestTrue(Name + TEXT(": what stands on the sheet counts always"), !bSheet || (Each.When == EWhen::Always && Each.And == EWhen::Always));
			TestTrue(Name + TEXT(": a figure that is a figure"), Each.Value != 0.f && FMath::Abs(Each.Value) <= 5.f && Each.What < EWhat::Count);
		}
	}
	for (uint32 Gift = 1; Gift < static_cast<uint32>(EGloamLifeGift::Count); ++Gift) { TestTrue(FString::Printf(TEXT("gift %d belongs to a row"), static_cast<int32>(Gift)), (Gifts >> Gift & 1ull) != 0); }
	uint32 Causes = 0;
	for (const GloamLife::FScar& Each : GloamLife::Scars()) { Causes |= Each.Causes; }
	TestEqual(TEXT("every cause has scars"), static_cast<int32>(Causes), 511);
	for (const GloamLife::FHabit& Each : GloamLife::Habits()) { TestTrue(Each.Id.ToString() + TEXT(": goes by something"), Each.Cue.Count && Each.Cue.Per && Each.Cue.Than > 0.f && !Each.Cue.Why.IsEmpty()); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLifeWeightTest, "Gloamdelve.Life.Weight", GloamLifeTestsLocal::Flags)
bool FGloamLifeWeightTest::RunTest(const FString& Parameters)
{
	using namespace GloamLifeTestsLocal;
	float Gift = 0.f;
	float Price = 0.f;
	TArray<float> Nets;
	for (const GloamLife::FHabit& Row : GloamLife::Habits())
	{
		Weigh(Row, Gift, Price);
		AddInfo(FString::Printf(TEXT("%-14ls gift %4.1f  price %4.1f  net %+4.1f"), *Row.Id.ToString(), Gift, Price, Gift - Price));
		TestTrue(Row.Id.ToString() + TEXT(": the gift is more than the price, by four at most"), Gift - Price >= -1.f && Gift - Price <= 4.f);
		TestTrue(Row.Id.ToString() + TEXT(": a habit is felt and is no more than six"), Gift >= 1.f && Gift <= 7.f && Price >= 0.4f && Price <= 6.f);
		Nets.Add(Fighting(Row));
	}
	Nets.Sort();
	const float Habits = Nets.Last(0) + Nets.Last(1) + Nets.Last(2) + Nets.Last(3);
	for (const GloamLife::FScar& Row : GloamLife::Scars())
	{
		Weigh(Row, Gift, Price);
		AddInfo(FString::Printf(TEXT("%-14ls gift %4.1f  price %4.1f  net %+4.1f"), *Row.Id.ToString(), Gift, Price, Gift - Price));
		TestTrue(Row.Id.ToString() + TEXT(": a scar is neither a present nor a ruin"), FMath::Abs(Gift - Price) <= 2.f);
	}
	for (const FGloamLifeRow& Row : GloamLife::Origins()) { TestTrue(Row.Id.ToString() + TEXT(": origins stay within five percent"), FMath::Abs(Fighting(Row)) <= 5.f); }
	// Each side of a mark at most five. All three of one attribute, or the first of all four and the second of two: what a hero of level 60 has.
	float Best = 0.f;
	for (int32 Attribute = 0; Attribute < 4; ++Attribute)
	{
		float Sum = 0.f;
		for (const GloamLife::FMark& Row : GloamLife::Marks())
		{
			const float One = Fighting(Row.Sides[0]);
			TestTrue(Row.Id.ToString() + TEXT(": the fighting side gives five at most"), One <= 5.f && One > 0.f);
			TestTrue(Row.Id.ToString() + TEXT(": the outside side gives no strength"), Fighting(Row.Sides[1]) <= 4.f && Row.Sides[1].Effects.Num() <= 1);
			if (GloamIndex(Row.Attribute) == Attribute) { Sum += One; }
		}
		Best = FMath::Max(Best, Sum);
	}
	AddInfo(FString::Printf(TEXT("the four strongest habits %+.1f, all marks of one attribute %+.1f"), Habits, Best));
	// Round six gives a hero of level 60 at most 25 points: 5 for marks, 4 for habits, 4 for camp and dish, 8 for forged gear and gear that
	// remembers, 4 for the ending of a companion. The last three are weighed where they are made (Docs/SEAMS_V6.md).
	TestTrue(TEXT("both together keep to what the ledger has for them, and half a point"), Habits + Best <= 9.6f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLifeOriginTest, "Gloamdelve.Life.Origins", GloamLifeTestsLocal::Flags)
bool FGloamLifeOriginTest::RunTest(const FString& Parameters)
{
	using namespace GloamLifeTestsLocal;
	const FPartsHere Parts(false);
	TMap<FName, int32> Met;
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		FGloamHeroSave Hero;
		Hero.HeroSeed = Seed * 7919;
		const TArray<FName> First = GloamLife::OriginCards(Hero);
		TestTrue(TEXT("three cards, and one of them is Nobody"), First.Num() == 3 && First.Contains(FName(TEXT("Nobody"))) && First[0] != First[1]);
		FGloamHeroSave Again;
		Again.HeroSeed = Hero.HeroSeed;
		TestTrue(TEXT("loading again deals the same"), GloamLife::OriginCards(Again) == First);
		TestTrue(TEXT("may ask once"), GloamLife::AskAgain(Hero));
		const TArray<FName> Second = GloamLife::OriginCards(Hero);
		TestTrue(TEXT("three others"), Second.Num() == 3 && !First.Contains(Second[0]) && !First.Contains(Second[1]));
		TestFalse(TEXT("and not twice"), GloamLife::AskAgain(Hero));
		TestFalse(TEXT("nothing that is not on the table"), GloamLife::ChooseOrigin(Hero, First[0]));
		TestTrue(TEXT("choose"), GloamLife::ChooseOrigin(Hero, Second[Seed % 3]));
		TestFalse(TEXT("only once"), GloamLife::ChooseOrigin(Hero, Second[0]));
		for (const FName Id : First) { ++Met.FindOrAdd(Id); }
		for (const FName Id : First) { TestTrue(TEXT("what is dealt is there"), GloamLife::IsThere(GloamLife::Origin(Id)->Needs)); }
	}
	TestEqual(TEXT("seven origins are ready in the first wave"), Met.Num(), 7);
	Parts.Set(true);
	Met.Reset();
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		FGloamHeroSave Hero;
		Hero.HeroSeed = Seed * 104729;
		for (const FName Id : GloamLife::OriginCards(Hero)) { ++Met.FindOrAdd(Id); }
	}
	Parts.Set(false);
	TestEqual(TEXT("all twelve once every part has come"), Met.Num(), 12);
	for (const TPair<FName, int32>& Pair : Met) { TestTrue(Pair.Key.ToString() + TEXT(": none is rare"), Pair.Value >= 45); }

	UGloamHero* Hero = NewHero(5, 30);
	Hero->Change([](FGloamHeroSave& Data) { Data.Life.Origin = TEXT("Smuggler"); return true; });
	int32 Traders = 0;
	for (int32 Floor = 1; Floor <= 50; ++Floor)
	{
		const bool bHere = GloamLife::IsExtraTrader(Hero->Data(), Floor);
		Traders += bHere ? 1 : 0;
		TestFalse(TEXT("no trader on a floor that has a bench or a boss"), bHere && (Floor % 5 <= 1));
	}
	TestEqual(TEXT("one more trader in each descent"), Traders, 10);
	TestEqual(TEXT("two trades of his own"), GloamLife::OwnTrades(Hero->Data()).Num(), 2);

	Hero->Change([](FGloamHeroSave& Data) { Data.Life.Origin = TEXT("TwiceDrowned"); return true; });
	FGloamHeroSave Data = Hero->Data();
	TestTrue(TEXT("a last breath"), GloamLife::Use(Data, EGloamLifeGift::LastBreath, 6));
	TestFalse(TEXT("one in a descent"), GloamLife::MayUse(Data, EGloamLifeGift::LastBreath, 6));
	TestTrue(TEXT("the next descent has its own"), GloamLife::MayUse(Data, EGloamLifeGift::LastBreath, 7));

	// Nobody in particular remembers in the descents 2, 4 and 6.
	Hero->Change([](FGloamHeroSave& One) { One.Life.Origin = TEXT("Nobody"); One.DeepestFloor = 5; One.CurrentFloor = 5; return true; });
	TestEqual(TEXT("nothing yet"), GloamLife::MemoryDue(Hero->Data()), 0);
	Hero->Change([](FGloamHeroSave& One) { One.DeepestFloor = 40; return true; });
	for (const int32 Descent : GloamLife::MemoryDescents)
	{
		TestEqual(TEXT("the next memory"), GloamLife::MemoryDue(Hero->Data()), Descent);
		Hero->Change([&](FGloamHeroSave& One)
		{
			const TArray<FName> Cards = GloamLife::MemoryCards(One);
			TestEqual(TEXT("three memories"), Cards.Num(), 3);
			return GloamLife::ChooseMemory(One, Cards[1]);
		});
	}
	TestEqual(TEXT("that was all"), GloamLife::MemoryDue(Hero->Data()), 0);
	TestEqual(TEXT("three different ones"), Hero->Data().Life.Memories.Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLifeHabitTest, "Gloamdelve.Life.Habits", GloamLifeTestsLocal::Flags)
bool FGloamLifeHabitTest::RunTest(const FString& Parameters)
{
	using namespace GloamLifeTestsLocal;
	// One who throws foes into traps and sees many of them fall, and one who holds his eye on a single foe.
	int32 Traps = 0;
	int32 Stares = 0;
	int32 TrapsByOther = 0;
	constexpr int32 Many = 600;
	for (int32 Seed = 1; Seed <= Many; ++Seed)
	{
		FGloamHeroSave One;
		One.HeroSeed = Seed * 31337;
		One.Level = 5;
		FGloamHeroSave Other = One;
		Pretend(One, { { TEXT("Foes"), 200 }, { TEXT("HazardFell"), 60 }, { TEXT("Floors"), 8 }, { TEXT("FightSeconds"), 900 }, { TEXT("Fights"), 60 }, { TEXT("SkillsUsed"), 300 }, { TEXT("SameUsed"), 110 }, { TEXT("Tonics"), 8 }, { TEXT("HarmPercent"), 1300 } });
		Pretend(Other, { { TEXT("Foes"), 200 }, { TEXT("LockSeconds"), 700 }, { TEXT("Floors"), 8 }, { TEXT("FightSeconds"), 900 }, { TEXT("Fights"), 60 }, { TEXT("SkillsUsed"), 300 }, { TEXT("SameUsed"), 110 }, { TEXT("Tonics"), 8 }, { TEXT("HarmPercent"), 1300 } });
		const TArray<FName> Cards = GloamLife::HabitCards(One);
		const TArray<FName> Others = GloamLife::HabitCards(Other);
		TestTrue(TEXT("three different cards"), Cards.Num() == 3 && Cards[0] != Cards[1] && Cards[1] != Cards[2] && Cards[0] != Cards[2]);
		TestTrue(TEXT("the same again"), GloamLife::HabitCards(One) == Cards);
		Traps += Cards.Contains(FName(TEXT("BadNeighbour"))) ? 1 : 0;
		TrapsByOther += Others.Contains(FName(TEXT("BadNeighbour"))) ? 1 : 0;
		Stares += Others.Contains(FName(TEXT("LongStare"))) ? 1 : 0;
	}
	AddInfo(FString::Printf(TEXT("Bad neighbor is dealt to %d of %d who use traps, to %d who do not; Long stare to %d who stare"), Traps, Many, TrapsByOther, Stares));
	TestTrue(TEXT("how one plays shows in the cards"), Traps > TrapsByOther * 2 && Stares > TrapsByOther * 2);

	FGloamHeroSave Hero;
	Hero.HeroSeed = 99;
	Hero.Level = 36;
	Hero.Filings = 5000;
	TArray<FName> Had;
	for (const int32 Level : GloamLife::HabitLevels)
	{
		TestEqual(TEXT("an old hero is asked one after the other"), GloamLife::HabitDue(Hero), Level);
		const TArray<FName> Cards = GloamLife::HabitCards(Hero);
		for (const FName Id : Cards) { TestFalse(TEXT("nothing twice"), Had.Contains(Id)); }
		TestFalse(TEXT("not what does not lie there"), GloamLife::ChooseHabit(Hero, FName(TEXT("NoSuchHabit"))));
		const FName Pick = Level == 25 ? FName() : Cards[0];
		TestTrue(TEXT("take one, or none"), GloamLife::ChooseHabit(Hero, Pick));
		if (!Pick.IsNone()) { Had.Add(Pick); }
	}
	TestEqual(TEXT("nothing is due any more"), GloamLife::HabitDue(Hero), 0);
	TestEqual(TEXT("three habits, one place left bare"), Had.Num(), 3);
	const FName Old = GloamLife::HabitAt(Hero, 15);
	TestTrue(TEXT("another one for filings"), GloamLife::ChangeHabit(Hero, 15));
	TestEqual(TEXT("20 for each level"), Hero.Filings, 5000 - 720);
	TestFalse(TEXT("not two at a time"), GloamLife::ChangeHabit(Hero, 5));
	TestTrue(TEXT("the old one works meanwhile"), GloamLife::HabitAt(Hero, 15) == Old);
	TestTrue(TEXT("no thank you"), GloamLife::ChooseHabit(Hero, FName()));
	TestTrue(TEXT("and it is still there"), GloamLife::HabitAt(Hero, 15) == Old);
	TestTrue(TEXT("once more"), GloamLife::ChangeHabit(Hero, 25));
	const FName New = GloamLife::HabitCards(Hero)[2];
	TestTrue(TEXT("take it"), GloamLife::ChooseHabit(Hero, New));
	TestTrue(TEXT("it stands in its place"), GloamLife::HabitAt(Hero, 25) == New);
	const int32 Purse = Hero.Filings;
	TestTrue(TEXT("three knots pay as well as filings"), GloamLife::ChangeHabit(Hero, 25, true));
	TestEqual(TEXT("and cost none"), Hero.Filings, Purse);
	GloamLife::ChooseHabit(Hero, FName());

	// What counts are the last ten levels, not the first ones.
	FGloamHeroSave Long;
	Long.Level = 5;
	Pretend(Long, { { TEXT("Foes"), 1000 }, { TEXT("HazardFell"), 500 } });
	GloamLife::NoteLevel(Long);
	for (int32 Level = 6; Level <= 25; ++Level) { Long.Level = Level; Pretend(Long, { { TEXT("Foes"), 100 } }); GloamLife::NoteLevel(Long); }
	TestFalse(TEXT("old deeds are forgotten"), GloamLife::Fits(Long, *GloamLife::Habit(FName(TEXT("BadNeighbour")))));
	TestEqual(TEXT("ten levels of foes"), GloamLife::Lately(Long, FName(TEXT("Foes"))), 1000);
	TestEqual(TEXT("three notes are enough"), Long.Life.Notes.Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLifeMarkTest, "Gloamdelve.Life.Marks", GloamLifeTestsLocal::Flags)
bool FGloamLifeMarkTest::RunTest(const FString& Parameters)
{
	using namespace GloamLifeTestsLocal;
	const FPartsHere Parts(false);
	// All points in one attribute.
	const int32 At[] = { 6, 13, 23 };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		for (const int32 Level : { At[Index] - 1, At[Index] })
		{
			UGloamHero* Hero = NewHero(3, Level);
			while (Hero->Data().AttributePoints > 0) { Hero->SpendAttribute(EGloamAttribute::Vigor); }
			const GloamLife::FMark* Row = GloamLife::Mark(FName(*(FString(TEXT("Vigor")) + FString::FromInt(GloamLife::MarkPoints[Index]))));
			TestTrue(TEXT("there is such a mark"), Row != nullptr);
			if (Row) { TestEqual(FString::Printf(TEXT("mark %d at level %d"), GloamLife::MarkPoints[Index], Level), GloamLife::IsOpen(Hero->Data(), *Row), Level >= At[Index]); }
		}
	}
	UGloamHero* Hero = NewHero(4, 40);
	while (Hero->Data().AttributePoints > 0) { Hero->SpendAttribute(EGloamAttribute::Vigor); }
	const FName Deep(TEXT("Vigor40"));
	TestEqual(TEXT("open, and nothing chosen"), GloamLife::SideOf(Hero->Data(), Deep), 0);
	TestTrue(TEXT("the first choice anywhere"), Hero->Change([&](FGloamHeroSave& Data) { return GloamLife::Turn(Data, Deep, GloamLife::Outside, false); }));
	TestEqual(TEXT("one tonic more"), GloamLife::MoreTonics(Hero->Data()), 1);
	TestFalse(TEXT("turned only at home"), Hero->Change([&](FGloamHeroSave& Data) { return GloamLife::Turn(Data, Deep, GloamLife::Fighting, false); }));
	TestTrue(TEXT("at home for nothing"), Hero->Change([&](FGloamHeroSave& Data) { return GloamLife::Turn(Data, Deep, GloamLife::Fighting, true); }));
	TestTrue(TEXT("the other side works"), GloamLife::Has(Hero->Data(), EGloamLifeGift::StrikeBack) && GloamLife::MoreTonics(Hero->Data()) == 0);
	TestFalse(TEXT("what waits for camps cannot be taken"), Hero->Change([&](FGloamHeroSave& Data) { return GloamLife::Turn(Data, FName(TEXT("Vigor70")), GloamLife::Outside, true); }));
	TestFalse(TEXT("nor what is shut"), Hero->Change([&](FGloamHeroSave& Data) { return GloamLife::Turn(Data, FName(TEXT("Insight20")), GloamLife::Outside, true); }));
	Hero->RefundAll();
	TestFalse(TEXT("without its points a mark sleeps"), GloamLife::Has(Hero->Data(), EGloamLifeGift::StrikeBack));
	while (Hero->Data().AttributePoints > 0) { Hero->SpendAttribute(EGloamAttribute::Vigor); }
	TestTrue(TEXT("and wakes with them"), GloamLife::Has(Hero->Data(), EGloamLifeGift::StrikeBack));

	// Sees it coming: what the bench would give is what it does give.
	UGloamHero* Seer = NewHero(8, 40);
	while (Seer->Data().AttributePoints > 0) { Seer->SpendAttribute(EGloamAttribute::Insight); }
	Seer->Change([](FGloamHeroSave& Data) { return GloamLife::Turn(Data, FName(TEXT("Insight40")), GloamLife::Outside, true); });
	FRandomStream Rng(12);
	Seer->AddItem(GloamRules::RollItem(Rng, 30, EGloamRarity::Gilded, EGloamSlot::Helmet, Seer->HeroClass()));
	const int32 Cell = Seer->Data().Pack.IndexOfByPredicate([](const FGloamItem& One) { return One.IsValid(); });
	for (int32 Times = 0; Times < 8; ++Times)
	{
		FGloamAffix Told;
		TestTrue(TEXT("it is told"), GloamLife::ForgeTells(Seer->Data(), Cell, Told));
		TestTrue(TEXT("forged"), Seer->Reforge(Cell));
		const FGloamItem& Item = Seer->Data().Pack[Cell];
		TestTrue(TEXT("and it comes true"), Item.Affixes.Num() > 0 && Item.Affixes[0].Stat == Told.Stat && Item.Affixes[0].Value == Told.Value);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLifeScarTest, "Gloamdelve.Life.Scars", GloamLifeTestsLocal::Flags)
bool FGloamLifeScarTest::RunTest(const FString& Parameters)
{
	using namespace GloamLifeTestsLocal;
	UGloamHero* Hero = NewHero(21, 20);
	Hero->AddXp(GloamRules::XpToNext(20) * 0.5f);
	const float Before = Hero->Data().Xp;
	const auto Fall = [Hero](uint32 Causes)
	{
		const float Had = Hero->Data().Xp;
		Hero->CountDeath();
		Hero->Change([&](FGloamHeroSave& Data) { GloamLife::Fell(Data, Causes, TEXT("Cinder Moth"), Had - Data.Xp); return true; });
	};
	Fall(GloamLife::ByEmber | GloamLife::ByElite);
	TestTrue(TEXT("a tenth is gone"), FMath::IsNearlyEqual(Before - Hero->Data().Xp, GloamRules::XpToNext(20) * GloamLife::ScarCost, 0.5f));
	const TArray<FName> Two = Hero->Data().Life.Fall.Scars;
	TestEqual(TEXT("two scars"), Two.Num(), 2);
	for (const FName Id : Two) { TestTrue(Id.ToString() + TEXT(": belongs to what felled him"), (GloamLife::Scar(Id)->Causes & (GloamLife::ByEmber | GloamLife::ByElite)) != 0); }
	TestFalse(TEXT("not another one"), Hero->Change([](FGloamHeroSave& Data) { return GloamLife::TakeScar(Data, FName(TEXT("SetBone"))); }));
	TestTrue(TEXT("take it"), Hero->Change([&](FGloamHeroSave& Data) { return GloamLife::TakeScar(Data, Two[0]); }));
	TestTrue(TEXT("and the tenth is back"), FMath::IsNearlyEqual(Before, Hero->Data().Xp, 0.5f));
	TestFalse(TEXT("one fall, one scar"), Hero->Change([&](FGloamHeroSave& Data) { return GloamLife::TakeScar(Data, Two[1]); }));

	Fall(GloamLife::ByHazard);
	const float Lost = Hero->Data().Xp;
	TestTrue(TEXT("or let it go"), Hero->Change([](FGloamHeroSave& Data) { GloamLife::LetGo(Data); return true; }));
	TestTrue(TEXT("then nothing comes back"), Hero->Data().Xp == Lost && !GloamLife::MayTakeScar(Hero->Data()));

	// Loading in the moment of the choice deals the same two.
	Fall(GloamLife::ByVolt | GloamLife::ByCrowd);
	UGloamHero* Loaded = NewObject<UGloamHero>();
	Loaded->LoadFrom(Hero->Data());
	TestTrue(TEXT("the same two after loading"), Loaded->Data().Life.Fall.Scars == Hero->Data().Life.Fall.Scars && Loaded->Data().Life.Fall.Scars.Num() == 2);
	Hero->Change([](FGloamHeroSave& Data) { return GloamLife::TakeScar(Data, Data.Life.Fall.Scars[1]); });

	for (int32 Times = 0; Times < 6; ++Times)
	{
		Fall(1u << (Times % 9));
		if (GloamLife::MayTakeScar(Hero->Data())) { Hero->Change([](FGloamHeroSave& Data) { return GloamLife::TakeScar(Data, Data.Life.Fall.Scars[0]); }); }
	}
	TestEqual(TEXT("five scars at most"), Hero->Data().Life.Scars.Num(), GloamLife::MostScars);
	TestFalse(TEXT("then a fall costs its tenth again"), GloamLife::MayTakeScar(Hero->Data()));
	const FName Worst = Hero->Data().Life.Scars[2].Scar;
	TestTrue(TEXT("the doctor takes one away"), Hero->Change([&](FGloamHeroSave& Data) { return GloamLife::HealScar(Data, Worst); }));
	TestEqual(TEXT("four are left"), Hero->Data().Life.Scars.Num(), 4);

	// Seldom the same twice.
	int32 Same = 0;
	TMap<FName, int32> Met;
	for (int32 Seed = 1; Seed <= 1800; ++Seed)
	{
		FGloamHeroSave One;
		One.HeroSeed = Seed * 6151;
		One.Deaths = 1;
		const uint32 Causes = 1u << (Seed % 9);
		GloamLife::Fell(One, Causes, FString(), 0.f);
		for (const FName Id : One.Life.Fall.Scars) { ++Met.FindOrAdd(Id); }
		const FName Taken = One.Life.Fall.Scars[0];
		GloamLife::TakeScar(One, Taken);
		GloamLife::HealScar(One, Taken);
		One.Deaths = 2;
		GloamLife::Fell(One, Causes | 1u << ((Seed + 3) % 9), FString(), 0.f);
		Same += One.Life.Fall.Scars.Contains(Taken) ? 1 : 0;
	}
	TestEqual(TEXT("all eighteen turn up"), Met.Num(), 18);
	AddInfo(FString::Printf(TEXT("a scar that was healed is shown again after the next fall in %d of 1800"), Same));
	TestTrue(TEXT("seldom the same twice"), Same < 540);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLifeFightTest, "Gloamdelve.Life.Fight", GloamLifeTestsLocal::Flags)
bool FGloamLifeFightTest::RunTest(const FString& Parameters)
{
	using namespace GloamLifeTestsLocal;
	FGloamLifeNow Now;
	for (const EGloamLifeGift Gift : { EGloamLifeGift::ThirdElement, EGloamLifeGift::StrikeBack, EGloamLifeGift::StaggerBurst, EGloamLifeGift::FiveSkills, EGloamLifeGift::FreeSkill, EGloamLifeGift::SecondDodge })
	{
		Now.Gifts |= 1ull << static_cast<uint32>(Gift);
	}
	const FGloamLifeNow Bare;
	FGloamLifeFight Fight;
	TestTrue(TEXT("nothing begun"), !Fight.IsOn() && Fight.IsOpening());

	Fight.Step(0.1f, true);
	TestTrue(TEXT("first element"), Fight.ElementShare(Now, EGloamElement::Ember) == 1.f);
	Fight.Landed(Now, EGloamElement::Ember, EGloamSpell::GlassLance, false, false, 1);
	TestFalse(TEXT("the opening is over"), Fight.IsOpening());
	Fight.Step(1.f, true);
	Fight.Landed(Now, EGloamElement::Brine, EGloamSpell::TidalRing, false, false, 1);
	Fight.Step(1.f, true);
	TestTrue(TEXT("an old color is none"), Fight.ElementShare(Now, EGloamElement::Ember) == 1.f);
	TestTrue(TEXT("the third is heavier"), FMath::IsNearlyEqual(Fight.ElementShare(Now, EGloamElement::Volt), 1.14f));
	TestTrue(TEXT("only with the mark"), Fight.ElementShare(Bare, EGloamElement::Volt) == 1.f);
	Fight.Landed(Now, EGloamElement::Volt, EGloamSpell::VoltTether, false, false, 1);
	TestTrue(TEXT("then the count begins anew"), Fight.ElementShare(Now, EGloamElement::Force) == 1.f);
	Fight.Step(7.f, true);
	Fight.Landed(Now, EGloamElement::Ember, EGloamSpell::GlassLance, false, false, 1);
	TestTrue(TEXT("six seconds"), Fight.ElementShare(Now, EGloamElement::Brine) == 1.f);

	Fight.Hurt(5.f, 100.f);
	TestTrue(TEXT("a light blow owes nothing"), Fight.Landed(Now, EGloamElement::Ember, EGloamSpell::None, false, false, 1).Heal == 0.f);
	Fight.Hurt(30.f, 100.f);
	Fight.Step(2.f, true);
	TestTrue(TEXT("a third of a heavy one"), FMath::IsNearlyEqual(Fight.Landed(Now, EGloamElement::Ember, EGloamSpell::None, false, false, 1).Heal, 10.f));
	TestTrue(TEXT("once"), Fight.Landed(Now, EGloamElement::Ember, EGloamSpell::None, false, false, 1).Heal == 0.f);
	Fight.Hurt(30.f, 100.f);
	TestTrue(TEXT("and not again for eight seconds"), Fight.Landed(Now, EGloamElement::Ember, EGloamSpell::None, false, false, 1).Heal == 0.f);
	Fight.Step(9.f, true);
	Fight.Hurt(30.f, 100.f);
	Fight.Step(3.5f, true);
	TestTrue(TEXT("too late is too late"), Fight.Landed(Now, EGloamElement::Ember, EGloamSpell::None, false, false, 1).Heal == 0.f);

	TestTrue(TEXT("the first stagger bursts"), Fight.Landed(Now, EGloamElement::Force, EGloamSpell::None, true, false, 1).bBurst);
	TestFalse(TEXT("not the second"), Fight.Landed(Now, EGloamElement::Force, EGloamSpell::None, true, false, 1).bBurst);

	int32 Fifth = 0;
	const EGloamSpell Five[] = { EGloamSpell::LampDart, EGloamSpell::GlassLance, EGloamSpell::GlassLance, EGloamSpell::TidalRing, EGloamSpell::VoltTether, EGloamSpell::StillPool, EGloamSpell::Lodestar };
	for (const EGloamSpell Each : Five) { Fifth += Fight.Landed(Now, EGloamElement::Force, Each, false, true, 7).bFifthSkill ? 1 : 0; }
	TestEqual(TEXT("five different skills on one elite, told once"), Fifth, 1);
	for (int32 Index = 0; Index < 4; ++Index) { TestFalse(TEXT("another elite counts by itself"), Fight.Landed(Now, EGloamElement::Force, Five[Index], false, true, 8).bFifthSkill); }

	TestFalse(TEXT("not without a full gauge"), Fight.FreeSkill(Now, 0.9f));
	TestTrue(TEXT("a free one"), Fight.FreeSkill(Now, 1.f));
	TestFalse(TEXT("then 25 seconds"), Fight.FreeSkill(Now, 1.f));
	Fight.Step(25.1f, true);
	TestTrue(TEXT("and again"), Fight.FreeSkill(Now, 1.f));
	TestTrue(TEXT("a second dodge"), Fight.SecondDodge(Now));
	TestFalse(TEXT("then 18 seconds"), Fight.SecondDodge(Now));

	TestTrue(TEXT("a fight has a length"), Fight.Length() > 30.f);
	Fight.Step(3.f, false);
	TestTrue(TEXT("a pause is no end"), Fight.IsOn());
	Fight.Step(3.5f, false);
	TestTrue(TEXT("six quiet seconds are"), !Fight.IsOn() && Fight.IsOpening());

	// The moments.
	FGloamLifeMoment Moment;
	Moment.AwakeNear = 0;
	TestTrue(TEXT("calm"), GloamLife::Holds(EWhen::Calm, Moment) && !GloamLife::Holds(EWhen::Early, Moment) && !GloamLife::Holds(EWhen::Near, Moment) && !GloamLife::Holds(EWhen::Force, Moment));
	Moment.AwakeNear = 5;
	Moment.bFoe = Moment.bBlow = Moment.bLocks = true;
	Moment.Distance = 200.f;
	TestTrue(TEXT("in the thick of it"), GloamLife::Holds(EWhen::Crowd, Moment) && GloamLife::Holds(EWhen::NotLocked, Moment) && !GloamLife::Holds(EWhen::Locked, Moment) && GloamLife::Holds(EWhen::Near, Moment) && GloamLife::Holds(EWhen::Force, Moment));
	FGloamLifeNow Stare;
	Stare.Effects = GloamLife::Habit(FName(TEXT("LongStare")))->Effects;
	TestTrue(TEXT("the others hurt more"), FMath::IsNearlyEqual(GloamLife::Share(Stare, EWhat::Hurt, Moment), 1.11f));
	Moment.bLocked = true;
	TestTrue(TEXT("the one held takes more"), FMath::IsNearlyEqual(GloamLife::Share(Stare, EWhat::Strike, Moment), 1.08f) && GloamLife::Share(Stare, EWhat::Hurt, Moment) == 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLifeBuildTest, "Gloamdelve.Life.Builds", GloamLifeTestsLocal::Flags)
bool FGloamLifeBuildTest::RunTest(const FString& Parameters)
{
	using namespace GloamLifeTestsLocal;
	FRandomStream Rng(4711);
	int32 Changes = 0;
	int32 Gone = 0;
	for (int32 Run = 0; Run < 60; ++Run)
	{
		UGloamHero* Hero = NewHero(1000 + Run, Rng.RandRange(2, 90), static_cast<EGloamHeroClass>(Run % 5));
		for (int32 Place = 0; Place < 3; ++Place)
		{
			Shape(*Hero, Rng);
			TestTrue(TEXT("kept"), Hero->Change([&](FGloamHeroSave& Data) { return GloamBuilds::Keep(Data, Place); }));
			TestTrue(TEXT("it is on"), GloamBuilds::IsOn(Hero->Data(), Place));
		}
		TestFalse(TEXT("a fourth only with its mark"), GloamBuilds::Places(Hero->Data()) == 3 && Hero->Change([&](FGloamHeroSave& Data) { return GloamBuilds::Keep(Data, 3); }));
		for (int32 Step = 0; Step < 12; ++Step)
		{
			const int32 Place = Rng.RandHelper(3);
			// Now and then something goes away, or the hero grows, or the pack is full.
			if (Step % 4 == 3) { for (int32 Tries = 0; Tries < 5; ++Tries) { Gone += Hero->Salvage(Rng.RandHelper(Hero->Data().Pack.Num())) ? 1 : 0; } }
			if (Step == 6) { Hero->AddXp(GloamRules::XpToNext(Hero->Data().Level) * 1.5f); }
			if (Step == 9) { while (Hero->AddItem(GloamRules::RollItem(Rng, 10, EGloamRarity::Etched, EGloamSlot::None, Hero->HeroClass()))) {} }
			uint32 SumBefore = 0;
			uint32 SumAfter = 0;
			int32 GlassBefore = 0;
			int32 GlassAfter = 0;
			const int32 Items = CountItems(Hero->Data(), SumBefore);
			const int32 Lenses = CountLenses(Hero->Data(), GlassBefore);
			const int32 Points = AllPoints(Hero->Data());
			const int32 Filings = Hero->Data().Filings;
			GloamBuilds::FReport Report;
			Hero->Change([&](FGloamHeroSave& Data) { Report = GloamBuilds::PutOn(Data, Place); return Report.bDone; });
			++Changes;
			TestEqual(TEXT("no thing is lost or doubled"), CountItems(Hero->Data(), SumAfter), Items);
			TestTrue(TEXT("and they are the same things"), SumBefore == SumAfter);
			TestEqual(TEXT("no lens is lost or doubled"), CountLenses(Hero->Data(), GlassAfter), Lenses);
			TestEqual(TEXT("and they are the same lenses"), GlassAfter, GlassBefore);
			TestEqual(TEXT("no point is lost or found"), AllPoints(Hero->Data()), Points);
			TestEqual(TEXT("it costs nothing"), Hero->Data().Filings, Filings);
			if (Report.bDone && Report.Missing.Num() == 0 && Report.LensesMissing == 0 && Step < 6) { TestTrue(TEXT("he is that build now"), GloamBuilds::IsOn(Hero->Data(), Place)); }

			// The real repair of a loaded hero finds nothing to mend.
			UGloamHero* Loaded = NewObject<UGloamHero>();
			Loaded->LoadFrom(Hero->Data());
			uint32 SumLoaded = 0;
			TestTrue(TEXT("loading changes nothing"), CountItems(Loaded->Data(), SumLoaded) == Items && SumLoaded == SumAfter && AllPoints(Loaded->Data()) == Points
				&& Loaded->Data().AttributePoints == Hero->Data().AttributePoints && Loaded->Data().SpellPoints == Hero->Data().SpellPoints && Loaded->Data().MasteryPoints == Hero->Data().MasteryPoints
				&& Loaded->Data().Buttons == Hero->Data().Buttons && Loaded->Data().Worn.Num() == Hero->Data().Worn.Num() && Loaded->Data().SetLenses.Num() == Hero->Data().SetLenses.Num()
				&& FMath::IsNearlyEqual(Loaded->Sheet().MaxHealth, Hero->Sheet().MaxHealth, 0.01f));
		}
	}
	AddInfo(FString::Printf(TEXT("%d changes of build, %d things salvaged in between"), Changes, Gone));

	// A thing that is gone leaves its place bare and is named.
	UGloamHero* Hero = NewHero(1, 30);
	Hero->AddItem(GloamRules::RollItem(Rng, 20, EGloamRarity::Gilded, EGloamSlot::Helmet, EGloamHeroClass::Wizard));
	Hero->EquipFromPack(Hero->Data().Pack.IndexOfByPredicate([](const FGloamItem& One) { return One.IsValid(); }));
	Hero->Change([](FGloamHeroSave& Data) { return GloamBuilds::Keep(Data, 0, TEXT("With the hat")); });
	Hero->Unequip(EGloamSlot::Helmet);
	Hero->Change([](FGloamHeroSave& Data) { return GloamBuilds::Keep(Data, 1); });
	TestEqual(TEXT("nothing is missing yet"), GloamBuilds::Look(Hero->Data(), 0).Missing.Num(), 0);
	Hero->Salvage(Hero->Data().Pack.IndexOfByPredicate([](const FGloamItem& One) { return One.IsValid(); }));
	const GloamBuilds::FReport Look = GloamBuilds::Look(Hero->Data(), 0);
	TestTrue(TEXT("the hat is missed"), Look.Missing.Num() == 1 && Look.Missing[0] == EGloamSlot::Helmet && Look.bDone);
	TestFalse(TEXT("an empty place cannot be put on"), GloamBuilds::Look(Hero->Data(), 2).bDone);
#if __has_include("Rules/GloamCrossroads.h")
	// The crossroads of the board belong to a build like every other node, and cost what they cost.
	for (int32 Which = 0; Which < 5; ++Which)
	{
		FGloamHeroSave Wide = NewHero(77 + Which, 60, static_cast<EGloamHeroClass>(Which))->Data();
		Wide.Masteries.Reset();
		int32 Spent = 0;
		TMap<int32, int32> InBranch;
		for (const FGloamMasteryNode& Node : GloamRules::Masteries(Wide.HeroClass))
		{
			const int32 Rank = FMath::Min(Node.MaxRank > 0 ? Node.MaxRank : 1, FMath::Max(0, 10 - InBranch.FindRef(Node.Branch)));
			if (Rank <= 0 || !GloamRulesInner::MasteryOpen(Wide.Masteries, Node)) { continue; }
			Wide.Masteries.Add(Node.Id, Rank);
			InBranch.FindOrAdd(Node.Branch) += Rank;
			Spent += Rank;
		}
		Wide.MasteryPoints = Wide.Level - 1 - Spent;
		const int32 Before = Wide.MasteryPoints;
		bool bLit = false;
		for (int32 Index = 0; Index < GloamCrossroads::PerClass && !bLit; ++Index) { bLit = GloamCrossroads::Light(Wide, Index); }
		TestTrue(TEXT("a crossroad is lit"), bLit && Wide.MasteryPoints == Before - GloamCrossroads::Cost);
		const uint8 Lit = GloamCrossroads::Lit(Wide);
		TestTrue(TEXT("a build with a crossroad"), GloamBuilds::Keep(Wide, 0));
		Wide.Masteries.Reset();
		Wide.MasteryPoints = Wide.Level - 1;
		TestTrue(TEXT("put on again"), GloamBuilds::PutOn(Wide, 0).bDone);
		TestTrue(TEXT("it has its crossroad, for its price"), GloamCrossroads::Lit(Wide) == Lit && Wide.MasteryPoints == Before - GloamCrossroads::Cost && GloamBuilds::IsOn(Wide, 0));
	}
#endif
	TestTrue(TEXT("a place can be cleared"), Hero->Change([](FGloamHeroSave& Data) { return GloamBuilds::Drop(Data, 0); }) && !GloamBuilds::At(Hero->Data(), 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLifeRepairTest, "Gloamdelve.Life.Repair", GloamLifeTestsLocal::Flags)
bool FGloamLifeRepairTest::RunTest(const FString& Parameters)
{
	using namespace GloamLifeTestsLocal;
	// A hero of round four: nothing of a life, and the sheet he had.
	UGloamHero* Old = NewHero(3, 45);
	TestTrue(TEXT("no origin, no habit, no scar"), Old->Data().Life.Origin.IsNone() && Old->Data().Life.Habits.Num() == 0 && Old->Data().Life.Scars.Num() == 0);
	TestEqual(TEXT("nothing stands on his sheet"), GloamLife::Lines(Old->Data()).Num(), 0);
	TestTrue(TEXT("he is asked at the fire"), GloamLife::MayChooseOrigin(Old->Data()) && GloamLife::HabitDue(Old->Data()) == 5);
	TestTrue(TEXT("and the page tells him where"), GloamLife::Matters(Old->Data()).Num() >= 3 && GloamLife::Matters(Old->Data()).Num() <= 5);

	FGloamHeroSave Data = Old->Data();
	Data.Life.Origin = TEXT("FromALaterRound");
	FGloamLifeHabit Habit;
	Habit.Level = 5;
	Habit.Habit = TEXT("StrangeHabit");
	Data.Life.Habits.Add(Habit);
	Habit.Level = 7;                                                 // no such place
	Habit.Habit = TEXT("Dancer");
	Data.Life.Habits.Add(Habit);
	Habit.Level = 15;
	Data.Life.Habits.Add(Habit);
	Habit.Level = 25;                                                // twice the same
	Data.Life.Habits.Add(Habit);
	Data.Life.Marks.Add(TEXT("Insight999"), 1);
	Data.Life.Marks.Add(TEXT("Insight20"), 7);
	for (int32 Index = 0; Index < 9; ++Index) { FGloamLifeScar One; One.Scar = Index == 4 ? FName(TEXT("SomeOtherScar")) : GloamLife::Scars()[Index].Id; Data.Life.Scars.Add(One); }
	Data.Life.Tally.Add(TEXT("Foes"), -5);
	Data.Life.Fall.LostXp = -3.f;
	Data.Life.BuildOn = 9;
	Data.Life.HabitCards.At = 11;
	Data.Life.HabitCards.Cards.Add(TEXT("Dancer"));
	UGloamHero* Hero = NewObject<UGloamHero>();
	Hero->LoadFrom(Data);
	const FGloamLife& Life = Hero->Data().Life;
	TestTrue(TEXT("the strange origin is set aside"), Life.Origin.IsNone());
	TestEqual(TEXT("one good habit is left"), Life.Habits.Num(), 1);
	TestEqual(TEXT("no strange marks"), Life.Marks.Num(), 0);
	TestEqual(TEXT("five scars"), Life.Scars.Num(), 5);
	TestEqual(TEXT("four strange names are kept"), Life.Aside.Num(), 4);
	TestTrue(TEXT("broken figures are gone"), !Life.Tally.Contains(TEXT("Foes")) && Life.Fall.Scars.Num() == 0 && Life.BuildOn == INDEX_NONE && Life.HabitCards.Cards.Num() == 0);
	UGloamHero* Twice = NewObject<UGloamHero>();
	Twice->LoadFrom(Hero->Data());
	TestTrue(TEXT("a second repair changes nothing"), Twice->Data().Life.Aside.Num() == 4 && Twice->Data().Life.Scars.Num() == 5 && Twice->Data().Life.Habits.Num() == 1);

	// A name comes back as soon as somebody knows it again.
	FGloamHeroSave Later = Hero->Data();
	for (FGloamLifeAside& Each : Later.Life.Aside)
	{
		if (Each.Part == FName(TEXT("Origin"))) { Each.Name = TEXT("LampKeeper"); }
		if (Each.Part == FName(TEXT("Habit"))) { Each.Name = TEXT("Herder"); }
	}
	GloamLife::Repair(Later);
	TestTrue(TEXT("origin and habit are back"), Later.Life.Origin == FName(TEXT("LampKeeper")) && GloamLife::HabitAt(Later, 5) == FName(TEXT("Herder")) && Later.Life.Aside.Num() == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLifeThousandTest, "Gloamdelve.Life.AThousandLives", GloamLifeTestsLocal::Flags)
bool FGloamLifeThousandTest::RunTest(const FString& Parameters)
{
	using namespace GloamLifeTestsLocal;
	const FPartsHere Parts(true);                          // as in the finished game: whoever is a friend of beasts begins with company
	constexpr int32 Lives = 1000;
	constexpr int32 Descents = 10;
	TMap<FName, int32> Met;
	TArray<TArray<FName>> Sets;
	float LeastShare = 1.f;
	float MostShare = 1.f;
	FRandomStream Rng(20261224);
	int32 Wrong = 0;
	for (int32 Index = 0; Index < Lives; ++Index)
	{
		FGloamHeroSave Hero;
		Hero.HeroSeed = static_cast<int32>(HashCombine(static_cast<uint32>(Index), 77u));
		Hero.Level = 1;
		Hero.Filings = 300;
		Hero.HeroClass = static_cast<EGloamHeroClass>(Index % 5);
		for (int32 Each = 0; Each < 4; ++Each) { Hero.Attributes.Add(static_cast<EGloamAttribute>(Each), 5); }
		// Each player likes other things.
		TArray<float> Likes;
		for (int32 Each = 0; Each < GloamLife::Habits().Num(); ++Each) { Likes.Add(Rng.FRand()); }
		const EGloamAttribute Loved = static_cast<EGloamAttribute>(Rng.RandHelper(4));
		if (Rng.FRand() < 0.3f) { GloamLife::AskAgain(Hero); }
		GloamLife::ChooseOrigin(Hero, GloamLife::OriginCards(Hero)[Rng.RandHelper(3)]);
		for (int32 Floor = 1; Floor <= Descents * GloamConst::BossEvery; ++Floor)
		{
			Hero.CurrentFloor = Floor;
			Hero.DeepestFloor = Floor;
			GloamLife::Count(Hero, TEXT("Floors"));
			GloamLife::Count(Hero, TEXT("Foes"), 30);
			GloamLife::Count(Hero, TEXT("FightSeconds"), 120);
			GloamLife::Count(Hero, TEXT("Fights"), 8);
			GloamLife::Count(Hero, TEXT("SkillsUsed"), 60);
			GloamLife::Count(Hero, TEXT("Blows"), 200);
			for (int32 Each = 0; Each < Likes.Num(); ++Each)
			{
				const GloamLife::FCue& Cue = GloamLife::Habits()[Each].Cue;
				const float Per = FString(Cue.Per) == TEXT("Floors") ? 1.f : FString(Cue.Per) == TEXT("Foes") ? 30.f : FString(Cue.Per) == TEXT("Fights") ? 8.f : FString(Cue.Per) == TEXT("Blows") ? 200.f : FString(Cue.Per) == TEXT("SkillsUsed") ? 60.f : 120.f;
				const FName What(Cue.Count);
				if (What != FName(TEXT("Foes")) && What != FName(TEXT("FightSeconds"))) { GloamLife::Count(Hero, What, FMath::RoundToInt32(Cue.Than * Per * 2.f * Likes[Each] * Rng.FRand())); }
			}
			Hero.Level = FMath::Max(Hero.Level, 1 + Floor * 4 / 5);
			const int32 Points = 5 + 3 * (Hero.Level - 1);
			Hero.Attributes.Add(Loved, FMath::Max(Points, 5));
			GloamLife::NoteLevel(Hero);
			while (GloamLife::HabitDue(Hero) > 0)
			{
				const TArray<FName> Cards = GloamLife::HabitCards(Hero);
				FName Best;
				float Liked = 0.12f;                        // whoever likes none of the three takes none
				for (const FName Id : Cards)
				{
					++Met.FindOrAdd(Id);
					const float Like = Likes[GloamLife::Habits().IndexOfByPredicate([Id](const GloamLife::FHabit& One) { return One.Id == Id; })];
					if (Like > Liked) { Liked = Like; Best = Id; }
				}
				if (!GloamLife::ChooseHabit(Hero, Best)) { ++Wrong; break; }
			}
			while (GloamLife::MemoryDue(Hero) > 0) { if (!GloamLife::ChooseMemory(Hero, GloamLife::MemoryCards(Hero)[Rng.RandHelper(3)])) { ++Wrong; break; } }
			for (const GloamLife::FMark& Row : GloamLife::Marks()) { if (GloamLife::IsOpen(Hero, Row)) { GloamLife::Turn(Hero, Row.Id, Rng.RandRange(1, 2), Rng.FRand() < 0.2f); } }
			if (Rng.FRand() < 0.18f)
			{
				++Hero.Deaths;
				GloamLife::Fell(Hero, 1u << Rng.RandHelper(9) | 1u << Rng.RandHelper(9), TEXT("Somebody"), 10.f);
				for (const FName Id : Hero.Life.Fall.Scars) { ++Met.FindOrAdd(Id); }
				if (GloamLife::MayTakeScar(Hero) && Rng.FRand() < 0.6f) { if (!GloamLife::TakeScar(Hero, Hero.Life.Fall.Scars[Rng.RandHelper(2)])) { ++Wrong; } }
				else { GloamLife::LetGo(Hero); }
			}
			if (Rng.FRand() < 0.05f && Hero.Life.Scars.Num() > 0) { GloamLife::HealScar(Hero, Hero.Life.Scars[0].Scar); }

			const FGloamLifeNow Now = GloamLife::Of(Hero);
			FGloamLifeMoment Moment;
			Moment.bFoe = Moment.bBlow = Moment.bSkill = Moment.bLocks = true;
			Moment.Health = Rng.FRand();
			Moment.Gauge = Rng.FRand();
			Moment.Fight = Rng.FRand() * 40.f;
			Moment.StoodStill = Rng.FRand();
			Moment.SinceHurt = Rng.FRand() * 6.f;
			Moment.Distance = Rng.FRand() * 1200.f;
			Moment.AwakeNear = Rng.RandHelper(8);
			Moment.Element = static_cast<EGloamElement>(Rng.RandHelper(4));
			Moment.bLocked = Rng.FRand() < 0.5f;
			Moment.bElite = Rng.FRand() < 0.3f;
			Moment.bAiling = Rng.FRand() < 0.5f;
			Moment.bFresh = Rng.FRand() < 0.2f;
			Moment.bSame = Rng.FRand() < 0.5f;
			const float Strike = GloamLife::Share(Now, EWhat::Strike, Moment);
			const float Hurt = GloamLife::Share(Now, EWhat::Hurt, Moment);
			LeastShare = FMath::Min(LeastShare, FMath::Min(Strike, Hurt));
			MostShare = FMath::Max(MostShare, FMath::Max(Strike, Hurt));
			const FGloamLife Before = Hero.Life;
			GloamLife::Repair(Hero);                        // a sound life is not touched by its repair
			const bool bSame = Before.Origin == Hero.Life.Origin && Before.Habits.Num() == Hero.Life.Habits.Num() && Before.Scars.Num() == Hero.Life.Scars.Num()
				&& Before.Marks.Num() == Hero.Life.Marks.Num() && Before.Memories.Num() == Hero.Life.Memories.Num() && Before.Tally.Num() == Hero.Life.Tally.Num() && Hero.Life.Aside.Num() == 0;
			Wrong += bSame && Hero.Life.Scars.Num() <= GloamLife::MostScars && Hero.Life.Habits.Num() <= 4 ? 0 : 1;
		}
		TArray<FName> Mine;
		for (const FGloamLifeHabit& Each : Hero.Life.Habits) { if (!Each.Habit.IsNone()) { Mine.Add(Each.Habit); } }
		Sets.Add(Mine);
	}
	TestEqual(TEXT("nothing went wrong in all those lives"), Wrong, 0);
	int32 Habits = 0;
	int32 Rarest = 1000000;
	for (const GloamLife::FHabit& Row : GloamLife::Habits()) { const int32 Times = Met.FindRef(Row.Id); Habits += Times > 0 ? 1 : 0; if (Row.Id != FName(TEXT("GoodCompany"))) { Rarest = FMath::Min(Rarest, Times); } }
	int32 Scars = 0;
	for (const GloamLife::FScar& Row : GloamLife::Scars()) { Scars += Met.FindRef(Row.Id) > 0 ? 1 : 0; }
	TestEqual(TEXT("all habits turn up, also the one that asks for a friend"), Habits, 36);
	TestEqual(TEXT("all scars turn up"), Scars, 18);
	int64 Shared = 0;
	int64 Of = 0;
	for (int32 Index = 1; Index < Sets.Num(); ++Index)
	{
		for (const FName Id : Sets[Index]) { Shared += Sets[Index - 1].Contains(Id) ? 1 : 0; }
		Of += Sets[Index].Num();
	}
	const float Common = static_cast<float>(static_cast<double>(Shared) / static_cast<double>(FMath::Max(Of, static_cast<int64>(1))));
	AddInfo(FString::Printf(TEXT("%d lives of %d descents: two heroes share %.1f%% of their habits; the rarest habit was shown %d times; shares of harm between %.2f and %.2f"), Lives, Descents, Common * 100.f, Rarest, LeastShare, MostShare));
	TestTrue(TEXT("two heroes share less than 40% of their habits"), Common < 0.40f);
	TestTrue(TEXT("harm stays within bounds"), LeastShare > 0.5f && MostShare < 1.9f);
	return true;
}

#endif
