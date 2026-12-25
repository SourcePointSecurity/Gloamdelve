// The promises of round five's ways down, inside the engine. The long counts run without it: Ahead/Core/Hatches.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "GloamRules.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamFloorMenu.h"
#include "World/GloamHatches.h"
#include "World/GloamLayout.h"
#include "World/GloamLayoutShapes5.h"
#include "World/GloamLevels.h"
#include "World/GloamPasts.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamWaysTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FGloamHeroSave Somebody(int32 HeroSeed, int32 Floor)
	{
		FGloamHeroSave Hero;
		Hero.HeroSeed = HeroSeed;
		Hero.CurrentFloor = Floor;
		Hero.FloorVisits = 1;
		return Hero;
	}

	// In the words of GloamHatches::ShapeOf, but from the floor that stands and not from its number.
	FName ShapeMade(EGloamFloorStyle Rolled, const FGloamLayout& Layout)
	{
		const FGloamShapeNotes& Notes = Layout.Notes;
		if (Notes.First == EGloamShape5::None) { return GloamHatches::ShapeName(Rolled, Layout.Shape); }
		const FString First = GloamShapes5::ShapeName(Notes.First);
		return FName(*(Notes.IsPair() ? First + TEXT("+") + GloamShapes5::ShapeName(Notes.Second) : First));
	}

	// The floor as AGloamGameMode::MakeFloor builds it.
	FGloamLayout Build(const GloamHatches::FPlate& Plate, FGloamFloorInfo& Info)
	{
		Info.Floor = Plate.Way.Floor;
		Info.Seed = Plate.Way.Seed;
		Info.Biome = Plate.Biome;
		Info.Way = Plate.Way;
		Info.Style = GloamHatches::StyleOf(Info.Floor, Info.Seed);
		Info.bBossFloor = Info.Floor % GloamConst::BossEvery == 0;
		FGloamLayout Layout = GloamLayouts::Make(Info.Seed, Info.Style, Info.Floor, Info.Biome);
		Info.Width = Layout.Width;
		Info.Height = Layout.Height;
		GloamFloorPlans::Shape(Layout, Info, GloamHatches::HowMany(Info.Floor, Info.Seed));
		return Layout;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWaysPlatesTest, "Gloamdelve.Ways.TruePlates", GloamWaysTestsLocal::Flags)
bool FGloamWaysPlatesTest::RunTest(const FString& Parameters)
{
	using namespace GloamWaysTestsLocal;
	int32 Choices = 0;
	int32 Wanted = 0;
	for (int32 Floor = GloamHatches::FromFloor; Floor < 43; ++Floor)
	{
		const FGloamHeroSave Hero = Somebody(4711 + Floor * 31, Floor);
		const TArray<GloamHatches::FPlate> Plates = GloamHatches::Offer(Hero, Floor, 1000 + Floor * 77);
		Choices += Plates.Num() > 1;
		// One hatch leads to a boss and one leads on from it, so three floors of five have a choice.
		const bool bChoice = Floor % GloamConst::BossEvery != 0 && (Floor + 1) % GloamConst::BossEvery != 0;
		Wanted += bChoice;
		TestTrue(FString::Printf(TEXT("Floor %d has two or three hatches, or the one of a boss"), Floor), bChoice ? Plates.Num() == 2 || Plates.Num() == 3 : Plates.Num() == 0);
		for (const GloamHatches::FPlate& Plate : Plates)
		{
			FGloamHeroSave After = Hero;
			TestTrue(TEXT("A plate can be taken"), GloamHatches::Take(After, Plate));
			After.CurrentFloor = Floor + 1;
			GloamHatches::Settle(After, Floor + 1);
			TestEqual(TEXT("The floor has the number of the plate"), After.Ways.Next.Seed, Plate.Way.Seed);
			TestEqual(TEXT("Its state is the one on the plate"), After.Ways.Next.Condition, Plate.Way.Condition);
			TestEqual(TEXT("Its danger is the one on the plate"), After.Ways.Next.Danger, Plate.Way.Danger);
			FGloamFloorInfo Info;
			const FGloamLayout Layout = Build(Plate, Info);
			// A floor with levels has a shape on each of them; those are looked at below.
			if (Layout.Levels.IsFlat() && !Layout.bPlain) { TestEqual(TEXT("The shape on the plate is the shape of the floor"), ShapeMade(Info.Style, Layout), Plate.Way.Shape); }
			const FString Broken = GloamFloorPlans::Check(Layout, Info, GloamHatches::HowMany(Info.Floor, Info.Seed));
			TestTrue(FString::Printf(TEXT("Floor %d, number %d: %s"), Info.Floor, Info.Seed, *Broken), Broken.IsEmpty());
		}
	}
	TestEqual(TEXT("Every floor that is not about a boss has a choice"), Choices, Wanted);

	// Many numbers for floors with levels: every shape on the plate stands on one of them. The Rootwell has three levels whatever its
	// shapes are, so now and then it has to do without.
	int32 WithLevels = 0;
	int32 Without = 0;
	for (int32 Index = 1; Index <= 440; ++Index)
	{
		const int32 Floor = 4 + Index % 50;
		const int32 Seed = Index * 7919;
		const EGloamBiome Biome = static_cast<EGloamBiome>(Index % GloamCount<EGloamBiome>());
		if (Floor % GloamConst::BossEvery == 0) { continue; }
		const EGloamFloorStyle Style = GloamHatches::StyleOf(Floor, Seed);
		if (GloamLevels::CountFor(Seed, Floor, Style, Biome) < 2) { continue; }
		const FGloamLayout Layout = GloamLayouts::Make(Seed, Style, Floor, Biome);
		if (Layout.Levels.IsFlat()) { continue; }
		++WithLevels;
		const FGloamFaces Faces = GloamShapes5::FacesFor(Seed, Style, Floor, Biome);
		for (const EGloamShape5 Shape : { Faces.First, Faces.Second })
		{
			const bool bThere = Shape == EGloamShape5::None || Layout.Levels.Levels.ContainsByPredicate([Shape](const FGloamLevel& One) { return One.Shape == Shape; });
			if (GloamLevels::MustHave(Biome)) { Without += bThere ? 0 : 1; continue; }
			TestTrue(FString::Printf(TEXT("Floor %d, number %d: %s stands on a level"), Floor, Seed, GloamShapes5::ShapeName(Shape)), bThere);
		}
	}
	AddInfo(FString::Printf(TEXT("%d floors with levels held against their plates, %d shapes missing in the Rootwell"), WithLevels, Without));
	TestTrue(TEXT("The Rootwell nearly always keeps its plate"), Without <= 1);
	TestTrue(TEXT("Floors with levels were among them"), WithLevels > 50);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWaysTablesTest, "Gloamdelve.Ways.Tables", GloamWaysTestsLocal::Flags)
bool FGloamWaysTablesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Three states for each region"), GloamConditions::Rows().Num(), GloamCount<EGloamBiome>() * GloamConditions::EachRegion);
	TestTrue(TEXT("Every warning leaves half a second and a walk"), GloamConditions::AllFair());
	TestEqual(TEXT("Pasts"), GloamPasts::Rows().Num(), GloamPasts::Many);
	for (const GloamPasts::FRow& Row : GloamPasts::Rows())
	{
		int32 Said = 0;
		for (const GloamPasts::FClue& Clue : Row.Clues) { Said += !Clue.Say.IsEmpty(); }
		TestTrue(FString::Printf(TEXT("%s has clues and two lines"), *Row.Id.ToString()), Row.Clues.Num() >= GloamPasts::LeastClues && Said == 2 && !Row.Find.Hint.IsEmpty());
		TestTrue(FString::Printf(TEXT("%s can be named"), *Row.Id.ToString()), !GloamPasts::FloorName(Row.Id, 12345).IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWaysMenuTest, "Gloamdelve.Ways.FloorMenu", GloamWaysTestsLocal::Flags)
bool FGloamWaysMenuTest::RunTest(const FString& Parameters)
{
	// Whatever is open in this build and whatever is due: never more than three, nothing lost, nothing twice.
	TArray<FName> Due;
	for (const GloamFloorMenu::FRow& Row : GloamFloorMenu::Rows()) { if (GloamFloorMenu::IsOpen(Row.Id)) { Due.Add(Row.Id); } }
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		const int32 Floor = 1 + Seed % 40;
		const GloamFloorMenu::FMenu Menu = GloamFloorMenu::Deal(Floor, Seed, Due);
		TestTrue(TEXT("At most three extras"), Menu.Extras.Num() <= GloamFloorMenu::MostExtras);
		TestTrue(TEXT("None on a boss floor"), Floor % GloamConst::BossEvery != 0 || Menu.Extras.Num() == 0);
		for (const FName One : Due) { TestTrue(TEXT("What is due comes or waits"), Menu.Extras.Contains(One) != Menu.Waiting.Contains(One)); }
	}
	return true;
}

#endif
