#include "Rules/GloamFirsts.h"

#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamFloorMenu.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamLessons.h"
#include "World/GloamHatches.h"
#include "World/GloamLevels.h"

namespace GloamFirstsLocal
{
	// The deepest floor of all heroes of this player. The list is read from the disk, so once for each step of the hero in play.
	int32 Deepest(const UGloamGameInstance& Game, const FGloamHeroSave& Life)
	{
		static FGuid Of;
		static int32 At = -1;
		static int32 Known = 1;
		if (Of != Life.Id || At != Life.DeepestFloor)
		{
			Of = Life.Id;
			At = Life.DeepestFloor;
			Known = At;
			for (const FGloamHeroSummary& One : Game.ListHeroes()) { if (!One.bDamaged) { Known = FMath::Max(Known, One.DeepestFloor); } }
		}
		return Known;
	}

	// Heroes that are only lent or made for a look find everything open.
	const UGloamHero* Learning(const UObject* WorldContext, const UGloamGameInstance*& OutGame)
	{
		OutGame = UGloamGameInstance::Get(WorldContext);
		const UGloamHero* Hero = OutGame ? OutGame->GetHero() : nullptr;
		return Hero && !OutGame->IsTemporary() && !OutGame->IsLent() && GloamLessons::IsOn() ? Hero : nullptr;
	}
}

bool GloamFirsts::IsHere(const UObject* WorldContext, EGloamFirst Which)
{
	const UGloamGameInstance* Game = nullptr;
	const UGloamHero* Hero = GloamFirstsLocal::Learning(WorldContext, Game);
	return !Hero || Hero->Data().DeepestFloor >= Floor(Which) || GloamFirstsLocal::Deepest(*Game, Hero->Data()) >= Floor(Which);
}

bool GloamFirsts::IsDue(const UObject* WorldContext, EGloamFirst Which, int32 OnFloor)
{
	const UGloamGameInstance* Game = nullptr;
	return OnFloor >= Floor(Which) || !GloamFirstsLocal::Learning(WorldContext, Game);
}

#if !UE_BUILD_SHIPPING
namespace GloamFirstsLocal
{
	FAutoConsoleCommandWithWorld ListCommand(TEXT("Gloam.Firsts"), TEXT("Writes into the log on which floor, or after which floor at the harbor, each part of the game first shows."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			for (const GloamFirsts::FRow& Row : GloamFirsts::Rows)
			{
				UE_LOG(LogGloam, Display, TEXT("%s %d: %s%s"), Row.bHarbor ? TEXT("harbor, after floor") : TEXT("floor"), Row.Floor, Row.Word,
					Row.bHarbor ? (GloamFirsts::IsHere(World, Row.Which) ? TEXT(" (open)") : TEXT(" (not yet)")) : TEXT(""));
			}
		}));
}
#endif

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFirstsTest, "Gloamdelve.Lessons.Firsts", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamFirstsTest::RunTest(const FString& Parameters)
{
	using namespace GloamFirsts;
	TMap<int32, int32> Below;
	TMap<int32, int32> Harbor;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Rows); ++Index)
	{
		TestEqual(TEXT("The rows stand in the order of the list"), static_cast<int32>(Rows[Index].Which), Index);
		const int32 Count = ++(Rows[Index].bHarbor ? Harbor : Below).FindOrAdd(Rows[Index].Floor);
		TestTrue(FString::Printf(TEXT("%s: two new words at most"), Rows[Index].Word), Count <= Most);
	}

	// What the parts really do.
	const auto Menu = [this](const TCHAR* Id, EGloamFirst Which)
	{
		const GloamFloorMenu::FRow* Row = GloamFloorMenu::Find(Id);
		TestEqual(FString(Id), Row ? Row->FromFloor : 0, Floor(Which));
	};
	Menu(TEXT("SideDelve"), EGloamFirst::SideDelve);
	Menu(TEXT("Machine"), EGloamFirst::Machine);
	Menu(TEXT("LockedWing"), EGloamFirst::LockedWing);
	Menu(TEXT("Crossing"), EGloamFirst::Crossing);
	Menu(TEXT("War"), EGloamFirst::Powers);
	Menu(TEXT("Trail"), EGloamFirst::Trail);
	const auto Fact = [this](GloamBelow::EPart Part, EGloamFirst Which) { TestEqual(FString(GloamBelow::Row(Part).Id), GloamBelow::Row(Part).FromFloor, Floor(Which)); };
	Fact(GloamBelow::EPart::Sky, EGloamFirst::Weather);
	Fact(GloamBelow::EPart::Weather, EGloamFirst::Weather);
	Fact(GloamBelow::EPart::Machine, EGloamFirst::Machine);
	Fact(GloamBelow::EPart::Sunk, EGloamFirst::Sunk);
	Fact(GloamBelow::EPart::Barge, EGloamFirst::Barge);
	Fact(GloamBelow::EPart::Falling, EGloamFirst::Falling);
	Fact(GloamBelow::EPart::Border, EGloamFirst::Border);
	Fact(GloamBelow::EPart::Walker, EGloamFirst::Walker);
	Fact(GloamBelow::EPart::Shoal, EGloamFirst::Shoal);
	Fact(GloamBelow::EPart::Fishing, EGloamFirst::Fishing);
	TestEqual(TEXT("Conditions"), GloamConditions::FromFloor, Floor(EGloamFirst::Condition));
	TestEqual(TEXT("Hatches"), GloamHatches::FromFloor, Floor(EGloamFirst::TwoWays));
	TestEqual(TEXT("Levels"), GloamLevels::LeastFloor, Floor(EGloamFirst::Levels));
	TestEqual(TEXT("Errands"), GloamErrands::FirstFloor, Floor(EGloamFirst::Errands));
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		FGloamHeroSave Hero;
		Hero.HeroSeed = Seed * 7919;
		for (int32 On = 1; On < Floor(EGloamFirst::Person); ++On) { TestTrue(TEXT("Nobody too early"), GloamHome::PersonOn(Hero, On).IsNone()); }
		TestFalse(TEXT("Somebody on the floor that is promised"), GloamHome::PersonOn(Hero, Floor(EGloamFirst::Person)).IsNone());
	}
	return true;
}

#endif
