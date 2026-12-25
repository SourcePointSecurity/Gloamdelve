#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Rules/GloamSeen.h"

namespace GloamSeenTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using GloamSeen::FFact;
	using GloamSeen::FFacts;

	const FName Shape(TEXT("Shape"));
	const FName Event(TEXT("Event"));
	const FName Room(TEXT("Room"));

	FFacts One(FName List, FName Row) { FFacts Out; Out.Emplace(List, Row); return Out; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSeenBookTest, "Gloamdelve.Seen.TheBookRemembers", GloamSeenTestsLocal::Flags)
bool FGloamSeenBookTest::RunTest(const FString& Parameters)
{
	using namespace GloamSeenTestsLocal;
	FGloamSeen Book;
	TestEqual(TEXT("An empty book knows nothing"), GloamSeen::Ago(Book, Shape, TEXT("Rings")), 0);
	GloamSeen::Note(Book, One(Shape, TEXT("Rings")));
	GloamSeen::Note(Book, One(Shape, TEXT("Hive")));
	GloamSeen::Note(Book, One(Event, TEXT("LampVigil")));
	TestEqual(TEXT("Last"), GloamSeen::Ago(Book, Shape, TEXT("Hive")), 1);
	TestEqual(TEXT("The one before, though an event came in between"), GloamSeen::Ago(Book, Shape, TEXT("Rings")), 2);

	const float Newest = GloamSeen::Look(Book, One(Shape, TEXT("Hive"))).Worst;
	const float Older = GloamSeen::Look(Book, One(Shape, TEXT("Rings"))).Worst;
	TestTrue(TEXT("The oldest repeat is the smaller evil"), Newest > Older && Older > 0.f);
	TestTrue(TEXT("Something new is clean"), GloamSeen::Look(Book, One(Shape, TEXT("SiltCaves"))).IsClean());
	FFacts Must;
	Must.Emplace(Shape, TEXT("Hive"), true);
	TestTrue(TEXT("What every number has is no reason to complain"), GloamSeen::Look(Book, Must).IsClean());

	// Pieces of one floor are met at the same time, and a list has no end.
	FFacts Many;
	for (int32 Index = 0; Index < 200; ++Index) { Many.Emplace(Room, FName(*FString::Printf(TEXT("Piece%d"), Index))); }
	GloamSeen::Note(Book, Many);
	TestEqual(TEXT("The first piece"), GloamSeen::Ago(Book, Room, TEXT("Piece0")), 1);
	TestEqual(TEXT("The last piece"), GloamSeen::Ago(Book, Room, TEXT("Piece199")), 1);
	for (int32 Floor = 0; Floor < 300; ++Floor) { GloamSeen::Note(Book, Many); }
	TestEqual(TEXT("A row stands in the book once"), Book.Lists.FindByPredicate([](const FGloamSeenList& Each) { return Each.List == FName(TEXT("Room")); })->Rows.Num(), 200);

	// A place of its own for every region.
	GloamSeen::Note(Book, One(TEXT("Condition.GlassReef"), TEXT("Frozen")));
	GloamSeen::Note(Book, One(TEXT("Condition.Town"), TEXT("Dark")));
	TestFalse(TEXT("The reef had this state the last time"), GloamSeen::Look(Book, One(TEXT("Condition.GlassReef"), TEXT("Frozen"))).IsClean());
	TestTrue(TEXT("Another place, another memory"), GloamSeen::Look(Book, One(TEXT("Condition.Town"), TEXT("Frozen"))).IsClean());
	TestTrue(TEXT("A list nobody minds"), GloamSeen::RuleOf(TEXT("Nonsense")) == nullptr && GloamSeen::RuleOf(TEXT("Eventful")) == nullptr);

	// A save that somebody has cut or mended by hand.
	FGloamSeen Broken = Book;
	Broken.Lists[0].When.Reset();
	FGloamSeenList& Odd = Broken.Lists.AddDefaulted_GetRef();
	Odd.List = TEXT("FromTheFuture");
	Odd.Times = 5;
	Odd.Rows = { TEXT("A"), TEXT("B"), TEXT("A"), FName(), TEXT("C") };
	Odd.When = { 1, 99, 3, 4, -7 };
	GloamSeen::Repair(Broken);
	const FGloamSeenList* Kept = Broken.Lists.FindByPredicate([](const FGloamSeenList& Each) { return Each.List == FName(TEXT("FromTheFuture")); });
	if (!TestTrue(TEXT("A list of a later version is kept"), Kept != nullptr)) { return false; }
	TestTrue(TEXT("Each row once, none without a time"), Kept->Rows.Num() == 3 && Kept->When.Num() == 3);
	bool bOrder = true;
	for (int32 Index = 1; Index < Kept->When.Num(); ++Index) { bOrder &= Kept->When[Index] >= Kept->When[Index - 1]; }
	TestTrue(TEXT("In order, and none later than now"), bOrder && Kept->When.Last() <= Kept->Times);
	FGloamSeen Whole = Book;
	GloamSeen::Repair(Whole);
	TestTrue(TEXT("Nothing is mended where nothing is broken"), GloamSeen::Describe(Whole) == GloamSeen::Describe(Book));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSeenPickTest, "Gloamdelve.Seen.TheBestNumberIsTaken", GloamSeenTestsLocal::Flags)
bool FGloamSeenPickTest::RunTest(const FString& Parameters)
{
	using namespace GloamSeenTestsLocal;
	const FName Rows[] = { TEXT("A"), TEXT("B"), TEXT("C"), TEXT("D"), TEXT("E"), TEXT("F") };
	const auto Read = [&Rows](int32 Seed, FFacts& Out)
	{
		Out.Emplace(Shape, Rows[static_cast<uint32>(Seed) % 6u]);
		Out.Emplace(Event, Rows[static_cast<uint32>(Seed) / 64u % 6u]);
	};
	FGloamSeen Book;
	int32 Met[6] = {};
	int32 Repeats = 0;
	for (int32 Floor = 1; Floor <= 600; ++Floor)
	{
		const int32 Seed = GloamSeen::Pick(Book, Floor * 7919, Read);
		TestEqual(TEXT("Asked again it says the same"), GloamSeen::Pick(Book, Floor * 7919, Read), Seed);
		FFacts Facts;
		Read(Seed, Facts);
		Repeats += GloamSeen::Look(Book, Facts).IsClean() ? 0 : 1;
		++Met[static_cast<uint32>(Seed) % 6u];
		GloamSeen::Note(Book, Facts);
	}
	TestEqual(TEXT("Not one repeat that should not be"), Repeats, 0);
	int32 Least = MAX_int32;
	for (const int32 One : Met) { Least = FMath::Min(Least, One); }
	TestTrue(TEXT("All shapes still come"), Least > 60);

	// More rules than rows: whatever is taken, it is the oldest.
	const auto Few = [&Rows](int32 Seed, FFacts& Out) { Out.Emplace(Event, Rows[static_cast<uint32>(Seed) % 3u]); };
	FGloamSeen Small;
	for (const FName Row : { Rows[0], Rows[1], Rows[2] }) { GloamSeen::Note(Small, One(Event, Row)); }
	FFacts Taken;
	Few(GloamSeen::Pick(Small, 5, Few), Taken);
	TestTrue(TEXT("When nothing passes the oldest repeat wins"), Taken[0].Row == Rows[0]);

	const TArray<int32> Plates = GloamSeen::PickSome(Book, 99, Read, 3);
	TSet<FName> Shapes;
	for (const int32 Seed : Plates) { FFacts Facts; Read(Seed, Facts); Shapes.Add(Facts[0].Row); }
	TestEqual(TEXT("Three plates show three shapes"), Shapes.Num(), 3);
	return true;
}

#endif
