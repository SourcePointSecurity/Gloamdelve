#include "Rules/GloamStarSigns.h"
#include "Rules/GloamFinds.h"
#include "GloamRules.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSignDrawTest, "Gloamdelve.StarSigns.Drops",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamSignDrawTest::RunTest(const FString& Parameters)
{
	using namespace GloamStarSigns;
	FGloamItem Prototype = GloamRulesInner::PlainItem(GloamRules::Class(EGloamHeroClass::Wizard).StartWeapon, 20);
	FGloamItem Empty;
	Scatter(Empty, 17, 45, true, true, true);
	TestTrue(TEXT("No stars on empty slots"), Empty.Notes.IsEmpty());
	Scatter(Prototype, 22, 200, true, true, true);
	TestTrue(TEXT("Plain items remain safe to salvage"), Mark(Prototype) == INDEX_NONE);
	Prototype.Rarity = EGloamRarity::Gilded;
	int32 Signs[Count] = {}, FavoredCount = 0, RichCount = 0, OrdinaryCount = 0;
	constexpr int32 Trials = 72000;
	for (int32 I = 0; I < Trials; ++I)
	{
		const int32 Floor = 1 + I%720;
		const int32 Seed = I*4567 + 71;
		FGloamItem A = Prototype, B = Prototype, Chest = Prototype, Ordinary = Prototype;
		Scatter(A,Seed,Floor,true,true,true);
		Scatter(B,Seed,Floor,true,true,true);
		Scatter(Chest,Seed,Floor,false,true,true);
		Scatter(Ordinary,Seed,Floor,false,true,false);
		int32 P = 0, Q = 0;
		const int32 Id = Mark(A,&P);
		if (Id != Mark(B,&Q) || P != Q) { AddError(TEXT("Sign changed on the same seed")); return false; }
		if (Floor < FirstFloor)
		{
			if (Id != INDEX_NONE || Mark(Chest) != INDEX_NONE || Mark(Ordinary) != INDEX_NONE) { AddError(TEXT("No early marks")); return false; }
			continue;
		}
		if (Id < 0 || Id >= Count || P < 1 || P > 6 || (Floor >= 180 && P < 5) || (Floor < 10 && P > 2))
		{
			AddError(TEXT("Wrong depth, chance or mark on first boss item")); return false;
		}
		const int32 Before = A.Notes.Num();
		Scatter(A,Seed+88,Floor,true,true,false);
		if (A.Notes.Num() != Before) { AddError(TEXT("Scattered twice")); return false; }
		++Signs[Id];
		FavoredCount += Id == Favored(Floor);
		RichCount += Mark(Chest) != INDEX_NONE;
		OrdinaryCount += Mark(Ordinary) != INDEX_NONE;
	}
	for (int32 N : Signs) { TestTrue(TEXT("Each sign can be found"), N > 4900); }
	TestTrue(TEXT("One third local plus independent rolls of the same sign"), FavoredCount > 25400 && FavoredCount < 30500);
	TestTrue(TEXT("Rich drops use the higher rate"), RichCount > 16100 && RichCount < 20200);
	TestTrue(TEXT("Ordinary drops stay uncommon"), OrdinaryCount > 8000 && OrdinaryCount < 10800);
	for (int32 Floor = 1; Floor <= 360; ++Floor)
	{
		TestEqual(TEXT("World cycles remember the local sign"), Favored(Floor), Favored(Floor + 360));
	}
	AddInfo(FString::Printf(TEXT("72000 rolls each. Favored %d. Rich %d. Ordinary %d."),FavoredCount,RichCount,OrdinaryCount));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSignSheetTest, "Gloamdelve.StarSigns.Links",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamSignSheetTest::RunTest(const FString& Parameters)
{
	using namespace GloamStarSigns;
	using ES = EGloamSlot;
	const ES Slots[] = {ES::Helmet,ES::Chest,ES::RingLeft};
	FRandomStream Dice(7216104);
	for (int32 C = 0; C < GloamCount<EGloamHeroClass>(); ++C)
	{
		FGloamHeroSave Hero;
		Hero.HeroClass = static_cast<EGloamHeroClass>(C);
		Hero.Level = 65;
		for (const ES Slot : Slots)
		{
			Hero.Worn.Add(Slot,GloamRules::RollItem(Dice,65,EGloamRarity::Gilded,Slot,Hero.HeroClass));
		}
		const auto Original = GloamRules::BuildSheet(Hero,{});
		for (int32 Id = 0; Id < Count; ++Id)
		{
			const FSign& Pattern = Sign(Id);
			auto Test = Hero;
			for (int32 N = 0; N < 3; ++N)
			{
				auto& Piece = Test.Worn.FindChecked(Slots[N]);
				auto& Note = Piece.Notes.AddDefaulted_GetRef();
				Note.Kind = TEXT("ObservatorySign");
				Note.Row = Pattern.Name;
				Note.Count = 2;
				if (Mark(Piece) != Id || PairedAfter(Test,Piece,Slots[N]) != (N != 0)) { AddError(TEXT("Preview mismatch")); return false; }
				auto Copy = Piece;
				if (!GloamRulesInner::RepairItem(Copy) || Mark(Copy) != Id) { AddError(TEXT("Item repair lost a star")); return false; }
				const auto Worn = GloamRules::BuildSheet(Test,{});
				const int32 Bonus = GloamIndex(Pattern.Bonus);
				if (Worn.Attributes[Id] != Original.Attributes[Id] + 2*(N+1) ||
					!FMath::IsNearlyEqual(Worn.Totals[Bonus] - Original.Totals[Bonus], N ? Pattern.Value : 0.f, .0001f))
				{
					AddError(FString::Printf(TEXT("Incorrect sign effect on %s, piece %d, class %d"), Pattern.Name,N,C)); return false;
				}
			}
			Test.Worn.FindChecked(ES::Chest).Notes.Last().Count = -7;
			Test.Worn.FindChecked(ES::Helmet).Notes.Last().Count = 790;
			const auto NoPair = GloamRules::BuildSheet(Test,{});
			TestTrue(TEXT("Malformed notes ignored"), NoPair.Attributes[Id] == Original.Attributes[Id]+2);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSignSourceTest, "Gloamdelve.StarSigns.Bosses",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamSignSourceTest::RunTest(const FString& Parameters)
{
	using namespace GloamFinds;
	FGiver Giver;
	Giver.Kind = EGiver::Boss;
	Giver.Who = GloamDice::EWho::Foe;
	for (int32 C = 0; C < GloamCount<EGloamHeroClass>(); ++C)
	{
		FLoad Load;
		Load.Class = static_cast<EGloamHeroClass>(C);
		Load.bBossFloor = true;
		for (int32 Depth = 5; Depth <= 720; Depth += 5)
		{
			Load.Floor = Depth;
			Load.Seed = 389*Depth + C + 118;
			const auto Drops = Open(Load, Giver, FKeeper{});
			if (Drops.Items.IsEmpty() || GloamStarSigns::Mark(Drops.Items[0]) == INDEX_NONE)
			{
				AddError(FString::Printf(TEXT("Boss loot was not signed for class %d floor %d"), C,Depth));
				return false;
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTwinStarsTest, "Gloamdelve.StarSigns.TwinStars",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTwinStarsTest::RunTest(const FString& Parameters)
{
	using namespace GloamStarSigns;
	using Slot = EGloamSlot;
	using Rarity = EGloamRarity;
	FGloamFloorInfo Info;
	Info.Floor = 35;
	TestFalse(TEXT("Ordinary floors"), EarnedTwins(Info, false, 7, 7));
	Info.bBossFloor = true;
	TestTrue(TEXT("The arena boss"), EarnedTwins(Info, false, 7, 7));
	TestFalse(TEXT("A drink ends the challenge"), EarnedTwins(Info, true, 7, 7));
	TestFalse(TEXT("A summon or a different boss"), EarnedTwins(Info, false, 7, 4));
	TestFalse(TEXT("Unassigned spawns"), EarnedTwins(Info, false, 0, 0));
	Info.bPractice = true;
	TestFalse(TEXT("The practice raft"), EarnedTwins(Info, false, 7, 7));
	Info.bPractice = false;
	Info.Style = EGloamFloorStyle::Mooring;
	TestFalse(TEXT("At home"), EarnedTwins(Info, false, 7, 7));

	const EGloamHeroClass Who = EGloamHeroClass::Wizard;
	FRandomStream Stream(916753);
	const auto Piece = [&](Slot Place) { return GloamRules::RollItem(Stream, Info.Floor, Rarity::Gilded, Place, Who); };
	const int32 Local = Favored(Info.Floor);
	TArray<FGloamItem> Pairing = {Piece(Slot::Helmet), Piece(Slot::Helmet), Piece(Slot::Chest), Piece(Slot::Boots)};
	auto& Existing = Pairing[0].Notes.AddDefaulted_GetRef();
	Existing.Kind = TEXT("ObservatorySign");
	Existing.Row = Sign((Local + 1) % Count).Name;
	Existing.Count = 3;
	const auto Before = Pairing;
	TestEqual(TEXT("Two compatible slots"), TwinStars(Pairing, Who, Info.Floor, 519), 2);
	int32 Points = 0;
	TestEqual(TEXT("The featured sign"), Mark(Pairing[0], &Points), Local);
	TestEqual(TEXT("Existing point roll kept"), Points, 3);
	TestEqual(TEXT("Same slot skipped"), Mark(Pairing[1]), INDEX_NONE);
	TestEqual(TEXT("The chest makes a pair"), Mark(Pairing[2]), Local);
	TestEqual(TEXT("Two is the limit"), Mark(Pairing[3]), INDEX_NONE);
	auto Copy = Before;
	TwinStars(Copy, Who, Info.Floor, 519);
	TwinStars(Pairing, Who, Info.Floor, 519);
	for (int32 I = 0; I < Before.Num(); ++I)
	{
		const auto& A = Before[I];
		const auto& B = Pairing[I];
		TestTrue(TEXT("Identity, tier and powers preserved"), A.Id == B.Id && A.Base == B.Base && A.Rarity == B.Rarity && A.Power == B.Power && A.Name == B.Name);
		TestEqual(TEXT("Affix count"), A.Affixes.Num(), B.Affixes.Num());
		for (int32 J = 0; J < A.Affixes.Num() && J < B.Affixes.Num(); ++J)
		{
			TestTrue(TEXT("Affix retained"), A.Affixes[J].Stat == B.Affixes[J].Stat && A.Affixes[J].Value == B.Affixes[J].Value);
		}
		int32 P = 0, Q = 0;
		TestTrue(TEXT("Seeded, no duplicate on a second pass"), Mark(B, &P) == Mark(Copy[I], &Q) && P == Q && B.Notes.Num() == Copy[I].Notes.Num());
	}
	TArray<FGloamItem> Rings = {Piece(Slot::RingLeft), Piece(Slot::RingLeft)};
	TestEqual(TEXT("A ring in each hand"), TwinStars(Rings, Who, Info.Floor, 91), 2);
	FGloamHeroSave Worn;
	Worn.Worn.Add(Slot::RingLeft, Rings[0]);
	TestTrue(TEXT("The rings link on the actual comparison card"), PairedAfter(Worn, Rings[1], Slot::RingRight));
	TArray<FGloamItem> Same = {Piece(Slot::Boots), Piece(Slot::Boots)};
	TestEqual(TEXT("One wearable slot"), TwinStars(Same, Who, Info.Floor, 71), 1);
	TestEqual(TEXT("No duplicate on the second boot"), Mark(Same[1]), INDEX_NONE);
	TArray<FGloamItem> Empty = {FGloamItem(), GloamRulesInner::PlainItem(GloamRules::Class(Who).StartWeapon, 35)};
	for (const auto& Item : GloamRules::ItemBases())
	{
		if (Item.ForClass(Who)) { continue; }
		auto Foreign = GloamRulesInner::PlainItem(Item.Id, 35);
		Foreign.Rarity = Rarity::Gilded;
		Empty.Add(Foreign);
		break;
	}
	TestEqual(TEXT("No stars on empty, Plain or class-locked gear"), TwinStars(Empty, Who, Info.Floor, 51), 0);
	for (const auto& Item : Empty) { TestEqual(TEXT("Ineligible piece unchanged"), Mark(Item), INDEX_NONE); }
	return true;
}
#endif
