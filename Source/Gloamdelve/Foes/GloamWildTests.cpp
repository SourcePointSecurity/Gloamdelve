// Checks of the animals, the sides and the plants that need no world: Gloamdelve.Wild.*
// How they live for hours is tested without the engine, see Core/Wild.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Foes/GloamSides.h"
#include "Foes/GloamWild.h"
#include "GloamRules.h"
#include "World/GloamPlantRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWildRowsTest, "Gloamdelve.Wild.Rows",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamWildRowsTest::RunTest(const FString& Parameters)
{
	// Dots and bodies are the same animals: the table of the rules is a copy, and it must stay one.
	for (int32 i = 0; i < GloamWildRules::NumSorts; ++i)
	{
		const GloamWildRules::ESort Sort = static_cast<GloamWildRules::ESort>(i);
		const GloamWildRules::FRow& Dot = GloamWildRules::Row(Sort);
		const EGloamFoeKind Kind = UGloamWild::KindOf(Sort);
		const FGloamFoeInfo& Body = GloamRules::Foe(Kind);
		const FString Name = ANSI_TO_TCHAR(Dot.Name);
		GloamWildRules::ESort Back = GloamWildRules::ESort::Count;
		TestTrue(*(Name + TEXT(": there and back")), UGloamWild::SortOf(Kind, Back) && Back == Sort);
		TestEqual(*(Name + TEXT(": health")), static_cast<float>(Dot.Health), Body.Health, 0.01f);
		TestEqual(*(Name + TEXT(": blow")), static_cast<float>(Dot.Blow), Body.Damage, 0.01f);
		TestEqual(*(Name + TEXT(": speed")), static_cast<float>(Dot.Speed), Body.Speed, 0.01f);
		TestEqual(*(Name + TEXT(": cost")), static_cast<float>(Dot.Cost), Body.PackCost, 0.01f);
		TestFalse(*(Name + TEXT(": no boss")), Body.bBoss);
	}
	GloamWildRules::ESort None = GloamWildRules::ESort::Count;
	TestFalse(TEXT("people are no animals"), UGloamWild::SortOf(EGloamFoeKind::BrassUsher, None));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWildSidesTest, "Gloamdelve.Wild.Sides",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamWildSidesTest::RunTest(const FString& Parameters)
{
	GloamSides::Reset();
	for (int32 One = 0; One < static_cast<int32>(EGloamSide::Count); ++One)
	{
		for (int32 Other = 0; Other < static_cast<int32>(EGloamSide::Count); ++Other)
		{
			const EGloamSide Left = static_cast<EGloamSide>(One);
			const EGloamSide Right = static_cast<EGloamSide>(Other);
			TestTrue(TEXT("both see it the same way"), GloamSides::GetRegard(Left, Right) == GloamSides::GetRegard(Right, Left));
			if (One != Other && Left == EGloamSide::Hero) { TestTrue(TEXT("everybody is against the hero, as before"), GloamSides::GetRegard(Left, Right) == EGloamRegard::Enemy); }
		}
		TestTrue(TEXT("friends among themselves"), GloamSides::GetRegard(static_cast<EGloamSide>(One), static_cast<EGloamSide>(One)) == EGloamRegard::Friend);
	}
	TestTrue(TEXT("the powers are at peace before round six"), GloamSides::GetRegard(EGloamSide::BrassOffice, EGloamSide::LowChoir) == EGloamRegard::Friend);
	GloamSides::SetRegard(EGloamSide::BrassOffice, EGloamSide::LowChoir, EGloamRegard::Enemy);
	TestTrue(TEXT("a war has two ends"), GloamSides::GetRegard(EGloamSide::LowChoir, EGloamSide::BrassOffice) == EGloamRegard::Enemy);
	GloamSides::SetRegard(EGloamSide::Wild, EGloamSide::Hero, EGloamRegard::Friend);
	TestTrue(TEXT("nobody makes a treaty with animals"), GloamSides::GetRegard(EGloamSide::Wild, EGloamSide::Hero) == EGloamRegard::Enemy);
	GloamSides::Reset();

	// What a fall is worth.
	TestTrue(TEXT("the hero's alone"), GloamSides::IsWholePrize({ 100.f, 0.f }));
	TestTrue(TEXT("nobody's: a trap or the edge of the world, as before"), GloamSides::IsWholePrize({ 0.f, 0.f }));
	TestTrue(TEXT("a third is enough"), GloamSides::IsWholePrize({ 34.f, 66.f }));
	TestFalse(TEXT("a scratch is not"), GloamSides::IsWholePrize({ 10.f, 90.f }));

	const int32 Kinds = GloamCount<EGloamFoeKind>();
	for (int32 i = 0; i < Kinds; ++i)
	{
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(i);
		GloamWildRules::ESort Sort = GloamWildRules::ESort::Count;
		const bool bBoss = GloamRules::Foe(Kind).bBoss;
		if (bBoss || UGloamWild::SortOf(Kind, Sort)) { TestTrue(TEXT("bosses and animals belong to no power"), GloamSides::PowerOf(Kind) == EGloamSide::Below); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWildPlantsTest, "Gloamdelve.Wild.Plants",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamWildPlantsTest::RunTest(const FString& Parameters)
{
	using namespace GloamPlantRules;
	for (int32 i = 0; i < NumPlants; ++i)
	{
		FPlant One;
		One.Kind = static_cast<EPlant>(i);
		if (!Touch(One, EBy::Step) && !Touch(One, EBy::Blow)) { TestTrue(TEXT("only the moss cannot be set off"), One.Kind == EPlant::SleeperMoss); continue; }
		int32 Deeds = 0;
		for (int32 k = 0; k < 1000; ++k) { Deeds += GloamPlantRules::Step(One, 0.1) == ENow::Deed ? 1 : 0; }
		TestEqual(TEXT("one deed"), Deeds, 1);
	}
	return true;
}

#endif
