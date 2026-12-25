// Gloamdelve.World.*: doors, wings, rest rooms and side delves, as far as rules without a world go. The long runs with their
// numbers stand in Core/SideDelves; these are the short ones that belong to the game.
#include "GloamSidePlans.h"
#include "GloamWings.h"
#include "GloamRestRooms.h"
#include "GloamHatches.h"
#include "GloamLayout.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamSideTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FGloamFloorRecipe Recipe(int32 Floor, int32 Seed)
	{
		FGloamFloorRecipe One;
		One.Floor = Floor;
		One.Seed = Seed;
		One.Style = static_cast<int32>(EGloamFloorStyle::Rings);
		return One;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSidePlansTest, "Gloamdelve.World.SidePlans", GloamSideTestsLocal::Flags)
bool FGloamSidePlansTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("at least ten kinds"), GloamSidePlans::Rows().Num() >= 10);
	TSet<FName> Names;
	const FGloamFloorRecipe Old = GloamSideTestsLocal::Recipe(9, 4711);
	for (const FGloamSideRow& Row : GloamSidePlans::Rows())
	{
		Names.Add(FName(Row.Id));
		for (int32 Seed = 1; Seed <= 25; ++Seed)
		{
			const int32 Floor = FMath::Max(Row.MinFloor, Seed * 2);
			const FGloamSidePlan Plan = GloamSidePlans::Make(Row.Kind, Seed * 7919, Floor, EGloamBiome::Town, &Old);
			const FString Wrong = GloamSidePlans::Check(Plan);
			if (!Wrong.IsEmpty()) { AddError(FString::Printf(TEXT("%s, seed %d: %s"), Row.Id, Seed * 7919, *Wrong)); }
			const FGloamSidePlan Again = GloamSidePlans::Make(Row.Kind, Seed * 7919, Floor, EGloamBiome::Town, &Old);
			TestTrue(TEXT("the same seed gives the same rooms"), Plan.Layout.Cells == Again.Layout.Cells && Plan.Marks.Num() == Again.Marks.Num());
		}
	}
	TestEqual(TEXT("every kind has a name of its own"), Names.Num(), GloamSidePlans::Rows().Num());
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		const EGloamRarity Grade = GloamSidePlans::PrizeRarity(Seed, 10, 0.f);
		TestTrue(TEXT("a prize is Gilded or better"), Grade >= EGloamRarity::Gilded);
		TestTrue(TEXT("nothing Abyssal before its floor"), Grade != EGloamRarity::Abyssal);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSidePickTest, "Gloamdelve.World.SidePick", GloamSideTestsLocal::Flags)
bool FGloamSidePickTest::RunTest(const FString& Parameters)
{
	FGloamSideSave Save;
	TSet<FName> Met;
	for (int32 Visit = 0; Visit < 300; ++Visit)
	{
		const EGloamSideKind Kind = GloamSidePlans::Pick(Visit * 104729 + 17, 30, EGloamBiome::Town, Save.LastKinds, true);
		const FName Id(GloamSidePlans::Row(Kind).Id);
		TestFalse(TEXT("never one of the last four"), Save.LastKinds.Contains(Id));
		Save.NoteKind(Id);
		Met.Add(Id);
	}
	TestEqual(TEXT("a hero meets them all"), Met.Num(), GloamSidePlans::Rows().Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWingsTest, "Gloamdelve.World.Wings", GloamSideTestsLocal::Flags)
bool FGloamWingsTest::RunTest(const FString& Parameters)
{
	const EGloamFloorStyle Styles[] = { EGloamFloorStyle::Rings, EGloamFloorStyle::Galleries, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Causeways, EGloamFloorStyle::Hive };
	int32 Which = 0;
	for (const EGloamFloorStyle Style : Styles)
	{
		for (int32 Seed = 1; Seed <= 12; ++Seed)
		{
			// All regions in turn: Bellglass Town alone is all streets.
			const EGloamBiome Biome = static_cast<EGloamBiome>(Which++ % GloamCount<EGloamBiome>());
			const FGloamLayout Layout = GloamLayouts::Make(Seed * 6151, Style, 5 + Seed, Biome, EGloamFoeKind::Count, 0);
			FGloamExtraWish Wish;
			Wish.bWing = Wish.bShortCut = Wish.bRest = Wish.bSide = true;
			const FGloamExtras Extras = GloamWings::Make(Layout, Wish, Seed * 6151);
			const FString Wrong = GloamWings::Check(Layout, Extras);
			if (!Wrong.IsEmpty()) { AddError(FString::Printf(TEXT("style %d, seed %d: %s"), static_cast<int32>(Style), Seed * 6151, *Wrong)); }
			TestEqual(TEXT("the same doors after loading"), GloamWings::Make(Layout, Wish, Seed * 6151).Doors.Num(), Extras.Doors.Num());
		}
	}
	// Floors as the game draws them, each bare and then with its hatches and the clues of its past. Nobody may be kept from those, so they
	// bar most rooms from a wing.
	constexpr int32 Floors = 300;
	int32 Bare = 0;
	int32 Played = 0;
	TMap<int32, FIntPoint> ByStyle;         // of a style: floors with a wing, floors
	for (int32 Seed = 1; Seed <= Floors; ++Seed)
	{
		FGloamFloorInfo Info;
		Info.Seed = Seed * 6151;
		Info.Floor = 5 + Seed % 40;
		if (Info.Floor % GloamConst::BossEvery == 0) { ++Info.Floor; }
		Info.Biome = static_cast<EGloamBiome>(Seed % GloamCount<EGloamBiome>());
		FGloamLayout Layout = GloamLayouts::Make(Info.Seed, GloamHatches::StyleOf(Info.Floor, Info.Seed), Info.Floor, Info.Biome);
		Info.Style = Layout.Style;
		Info.Way = GloamHatches::Read(Info.Floor, Info.Seed, Info.Biome);
		Info.Width = Layout.Width;
		Info.Height = Layout.Height;
		FGloamExtraWish Wish;
		Wish.bWing = Wish.bShortCut = Wish.bRest = Wish.bSide = true;
		Wish.bLamps = false;
		Bare += GloamWings::Make(Layout, Wish, Info.Seed).Wing.IsValid() ? 1 : 0;
		GloamFloorPlans::Shape(Layout, Info, GloamHatches::HowMany(Info.Floor, Info.Seed));
		const FGloamExtras Extras = GloamWings::Make(Layout, Wish, Info.Seed);
		const FString Wrong = GloamWings::Check(Layout, Extras);
		if (!Wrong.IsEmpty()) { AddError(FString::Printf(TEXT("floor %d, seed %d: %s"), Info.Floor, Info.Seed, *Wrong)); }
		Played += Extras.Wing.IsValid() ? 1 : 0;
		ByStyle.FindOrAdd(static_cast<int32>(Info.Style), FIntPoint::ZeroValue) += FIntPoint(Extras.Wing.IsValid() ? 1 : 0, 1);
	}
	for (const TPair<int32, FIntPoint>& One : ByStyle) { AddInfo(FString::Printf(TEXT("style %s: a wing fits %d of %d"), *StaticEnum<EGloamFloorStyle>()->GetNameStringByValue(One.Key), One.Value.X, One.Value.Y)); }
	AddInfo(FString::Printf(TEXT("a wing fits %d of %d bare floors, and %d with their hatches and clues"), Bare, Floors, Played));
	TestTrue(TEXT("wings find a place on a good part of the bare floors"), Bare * 4 > Floors);
	TestTrue(TEXT("and on two in five of those that have their hatches and clues"), Played * 5 > Floors * 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRestGiftsTest, "Gloamdelve.World.RestGifts", GloamSideTestsLocal::Flags)
bool FGloamRestGiftsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("twelve gifts"), GloamRestGifts::All().Num(), 12);
	TSet<FName> Met;
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		const TArray<FName> Three = GloamRestGifts::Draw(Seed, true);
		TestEqual(TEXT("three to choose from"), Three.Num(), GloamRestGifts::Offered);
		for (const FName& Id : Three) { Met.Add(Id); TestNotNull(TEXT("each is in the list"), GloamRestGifts::Find(Id)); }
		TestTrue(TEXT("three different ones"), Three.Num() == 3 && Three[0] != Three[1] && Three[1] != Three[2] && Three[0] != Three[2]);
		TestTrue(TEXT("loading does not draw again"), Three == GloamRestGifts::Draw(Seed, true));
	}
	TestEqual(TEXT("all of them turn up"), Met.Num(), 12);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSideSaveTest, "Gloamdelve.World.SideSave", GloamSideTestsLocal::Flags)
bool FGloamSideSaveTest::RunTest(const FString& Parameters)
{
	FGloamSideSave Save;                                    // what an old hero gets
	Save.Repair();
	TestTrue(TEXT("an old hero has nothing and nothing breaks"), Save.LastKinds.Num() == 0 && Save.Past.Num() == 0 && Save.Done.Num() == 0 && Save.RestVisit == 0 && Save.SideVisit == 0);
	for (int32 Floor = 1; Floor <= 200; ++Floor) { Save.NoteFloor(GloamSideTestsLocal::Recipe(Floor, Floor * 13)); }
	TestEqual(TEXT("sixty floors at most"), Save.Past.Num(), FGloamSideSave::MostPast);
	TestEqual(TEXT("the newest last"), Save.Past.Last().Floor, 200);
	Save.Past.Add(FGloamFloorRecipe());                     // damaged
	Save.Repair();
	for (const FGloamFloorRecipe& One : Save.Past) { TestTrue(TEXT("only floors that can be built"), One.IsValid()); }
	return true;
}

#endif
