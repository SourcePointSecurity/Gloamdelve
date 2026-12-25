// Automation tests for arriving without a stutter. They need no world, no map and no content, and pass with -nullrhi.
#include "World/GloamArrivalRules.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamArrivalTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	TSet<FName> Names(int32 From, int32 Count)
	{
		TSet<FName> Out;
		for (int32 Index = From; Index < From + Count; ++Index) { Out.Add(FName(*FString::Printf(TEXT("/Game/Meshes/SM_Test%d"), Index))); }
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArriveRoomTest, "Gloamdelve.Arrive.Memory", GloamArrivalTestsLocal::Flags)
bool FGloamArriveRoomTest::RunTest(const FString& Parameters)
{
	using namespace GloamArrivalRules;
	TestTrue(TEXT("There is room on a free computer"), HasRoom(8000.0, 12000.0, 0.0, 0, true));
	TestFalse(TEXT("Little free memory stops it"), HasRoom(LeastFreeMb - 1.0, 12000.0, 0.0, 0, true));
	TestFalse(TEXT("So does little that may still be promised"), HasRoom(8000.0, LeastCommitMb - 1.0, 0.0, 0, true));
	TestFalse(TEXT("And too many MB ahead"), HasRoom(8000.0, 12000.0, AheadMb, 0, true));
	TestFalse(TEXT("And too many things ahead"), HasRoom(8000.0, 12000.0, 0.0, AheadThings, true));
	TestTrue(TEXT("The floor that is played may hold more"), HasRoom(8000.0, 12000.0, AheadMb, AheadThings, false));
	TestFalse(TEXT("But not without an end"), HasRoom(8000.0, 12000.0, HeldMb, 0, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArriveBookTest, "Gloamdelve.Arrive.Learned", GloamArrivalTestsLocal::Flags)
bool FGloamArriveBookTest::RunTest(const FString& Parameters)
{
	using namespace GloamArrivalRules;
	using namespace GloamArrivalTestsLocal;
	const FName Here(TEXT("KelpGardens"));
	const FName There(TEXT("Mooring"));
	TArray<FNeed> Book;
	Learn(Book, Here, 1, Names(0, 10));
	Learn(Book, There, 1, Names(100, 5));
	Learn(Book, Here, 0, Names(200, 3));
	TestEqual(TEXT("All of the region are known"), Known(Book, Here, 1, 100).Num(), 10);
	TestEqual(TEXT("Another picture level has files of its own"), Known(Book, Here, 0, 100).Num(), 3);

	// Half of them are not seen any more; the others and one new one are.
	TSet<FName> Next = Names(5, 6);
	Learn(Book, Here, 1, Next);
	const TArray<FName> Order = Known(Book, Here, 1, 100);
	TestEqual(TEXT("Nothing is forgotten at once"), Order.Num(), 11);
	for (int32 Index = 0; Index < Order.Num(); ++Index) { TestEqual(TEXT("What was seen last comes first"), Next.Contains(Order[Index]), Index < 6); }
	for (int32 Visit = 0; Visit < AgeMost; ++Visit) { Learn(Book, Here, 1, Next); }
	TestEqual(TEXT("What nobody sees for long is forgotten"), Known(Book, Here, 1, 100).Num(), 6);
	TestEqual(TEXT("Other places do not grow older with it"), Known(Book, There, 1, 100).Num(), 5);
	TestEqual(TEXT("Most is kept to"), Known(Book, Here, 1, 4).Num(), 4);

	Learn(Book, Here, 1, Names(1000, RowsPerPlace + 60));
	TestEqual(TEXT("No region fills the whole book"), Known(Book, Here, 1, MAX_int32).Num(), RowsPerPlace);
	TestEqual(TEXT("The others stay when one overflows"), Known(Book, There, 1, 100).Num(), 5);

	for (const FNeed& Need : Book)
	{
		FNeed Back;
		if (!ReadNeed(WriteNeed(Need), Back) || Back.Place != Need.Place || Back.Level != Need.Level || Back.Age != Need.Age || Back.Package != Need.Package) { AddError(TEXT("A line does not come back: ") + WriteNeed(Need)); }
	}
	for (const TCHAR* Bad : { TEXT(""), TEXT("||||"), TEXT("KelpGardens|1|0"), TEXT("KelpGardens|x|0|/Game/Meshes/SM_A"), TEXT("KelpGardens|1|-4|/Game/Meshes/SM_A"), TEXT("KelpGardens|1|999999999|/Game/Meshes/SM_A"),
		TEXT("KelpGardens|1|0|/Engine/BasicShapes/Cube"), TEXT("KelpGardens|1|0|/Game/Maps/Delve"), TEXT("KelpGardens|1|0|/Game/a b*c"), TEXT("KelpGardens|77|0|/Game/Meshes/SM_A") })
	{
		FNeed Out;
		TestFalse(FString::Printf(TEXT("A broken line is left out: %s"), Bad), ReadNeed(Bad, Out));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArriveDoorTest, "Gloamdelve.Arrive.Hatches", GloamArrivalTestsLocal::Flags)
bool FGloamArriveDoorTest::RunTest(const FString& Parameters)
{
	using namespace GloamArrivalRules;
	const FName Kelp(TEXT("KelpGardens"));
	const FName Reef(TEXT("GlassReef"));
	const auto Pick = [](double FarA, double FarB, FName PlaceA, FName PlaceB, FName Now, int32 StepsB = 3)
	{
		const FDoor Doors[] = { { FarA, 3, PlaceA }, { FarB, StepsB, PlaceB } };
		return PickDoor(Doors, Now);
	};
	TestEqual(TEXT("Too far from both"), Pick(2100.0, 5000.0, Kelp, Reef, NAME_None), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("Within twenty meters"), Pick(1990.0, 5000.0, Kelp, Reef, NAME_None), 0);
	TestEqual(TEXT("The nearer of two"), Pick(1500.0, 900.0, Kelp, Reef, NAME_None), 1);
	TestEqual(TEXT("A step to the other side does not change it"), Pick(1000.0, 900.0, Kelp, Reef, Kelp), 0);
	TestEqual(TEXT("Clearly nearer does"), Pick(1300.0, 900.0, Kelp, Reef, Kelp), 1);
	TestEqual(TEXT("What is being read is kept a little further away"), Pick(2800.0, 5000.0, Kelp, Reef, Kelp), 0);
	TestEqual(TEXT("But not for ever"), Pick(3300.0, 5000.0, Kelp, Reef, Kelp), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("A hatch behind a wall is not near"), Pick(5000.0, 400.0, Kelp, Reef, NAME_None, 40), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("No hatch at all"), PickDoor(TConstArrayView<FDoor>(), Kelp), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArriveViewTest, "Gloamdelve.Arrive.Views", GloamArrivalTestsLocal::Flags)
bool FGloamArriveViewTest::RunTest(const FString& Parameters)
{
	using namespace GloamArrivalRules;
	constexpr double Reach = 850.0;
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		// A floor of 120 by 120 metres: common sorts lie everywhere, rare ones in one place.
		FRandomStream Dice(Seed);
		TArray<FStood> Things;
		for (int32 Index = 0; Index < 1500; ++Index) { Things.Add({ static_cast<uint32>(Dice.RandRange(1, 60)), FVector2D(Dice.FRandRange(-6000.f, 6000.f), Dice.FRandRange(-6000.f, 6000.f)) }); }
		for (uint32 Rare = 100; Rare < 106; ++Rare) { Things.Add({ Rare, FVector2D(Dice.FRandRange(-6000.f, 6000.f), Dice.FRandRange(-6000.f, 6000.f)) }); }
		TSet<uint32> Seen;
		const TArray<FVector2D> Views = PickViews(Things, Reach, 40, Seen);
		TSet<uint32> Really;
		for (const FVector2D& View : Views) { for (const FStood& Thing : Things) { if (FVector2D::Distance(View, Thing.At) <= Reach) { Really.Add(Thing.Key); } } }
		for (const FStood& Thing : Things) { if (!Really.Contains(Thing.Key) || !Seen.Contains(Thing.Key)) { AddError(FString::Printf(TEXT("Seed %d: sort %d was never seen"), Seed, static_cast<int32>(Thing.Key))); break; } }
		if (Views.Num() > 24) { AddError(FString::Printf(TEXT("Seed %d: %d views, more than anybody has time for"), Seed, Views.Num())); }

		// With little time the first views show most of it, and nothing that was not shown is taken for seen.
		TSet<uint32> Some;
		const TArray<FVector2D> Few = PickViews(Things, Reach, 3, Some);
		TestTrue(TEXT("Never more than asked for"), Few.Num() <= 3);
		TestTrue(TEXT("The best ones come first"), Some.Num() >= 45);
		TestEqual(TEXT("Nothing is left for a second round"), PickViews(Things, Reach, 40, Seen).Num(), 0);
	}
	TSet<uint32> None;
	TestEqual(TEXT("An empty floor needs no view"), PickViews(TArray<FStood>(), Reach, 8, None).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArriveMeterTest, "Gloamdelve.Arrive.Meter", GloamArrivalTestsLocal::Flags)
bool FGloamArriveMeterTest::RunTest(const FString& Parameters)
{
	FGloamWorkBook Work;
	Work.Add("a", 2.0, true);
	Work.Add("a", 4.0, true);
	Work.Add("b", 9.0, false);
	TestEqual(TEXT("The longest of the frame"), Work.TopTime(), 9.0);
	Work.BeginFrame();
	TestTrue(TEXT("A new frame has none"), Work.TopName() == nullptr);
	const TArray<FGloamWorkBook::FRow> Play = Work.Longest(true, 5);
	TestEqual(TEXT("Play and cover are told apart"), Play.Num(), 1);
	TestEqual(TEXT("Counted"), Play.Num() > 0 ? Play[0].Count : 0, 2);
	TestEqual(TEXT("The worst"), Play.Num() > 0 ? Play[0].Worst : 0.0, 4.0);
	static const ANSICHAR* const Many[] = { "c1", "c2", "c3" };
	for (int32 Index = 0; Index < 1000; ++Index) { Work.Add(Many[Index % 3], 1.0, true); }
	TestEqual(TEXT("One row for each name"), Work.Longest(true, 100).Num(), 4);
	Work.Add(nullptr, 5.0, true);
	Work.Reset();
	TestEqual(TEXT("And empty again"), Work.Longest(true, 100).Num(), 0);
	return true;
}

#endif
