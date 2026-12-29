// Checks of the foe tables that need no world: Gloamdelve.Foes.*
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamFoe.h"
#include "GloamFoeTools.h"
#include "GloamRules.h"
#include "GloamTraits.h"
#include "GloamTypes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFoeKindsTest, "Gloamdelve.Foes.Kinds",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamFoeKindsTest::RunTest(const FString& Parameters)
{
	TSet<UClass*> Classes;
	const UEnum* Names = StaticEnum<EGloamFoeKind>();
	int32 Bosses = 0;
	for (int32 i = 0; i < GloamCount<EGloamFoeKind>(); ++i)
	{
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(i);
		const FString Name = Names->GetNameStringByValue(i);
		const FGloamFoeInfo& Row = GloamRules::Foe(Kind);
		TestTrue(Name + TEXT(" has its own row"), Row.Kind == Kind);
		TestTrue(Name + TEXT(" can be felled"), Row.Health > 0.f && Row.Damage > 0.f);
		TestTrue(Name + TEXT(" has a size"), Row.CapsuleRadius > 5.f && Row.CapsuleHalfHeight > 5.f);
		bool bKnown = false;
		Classes.Add(AGloamFoe::ClassFor(Kind).Get(), &bKnown);
		TestFalse(Name + TEXT(" has a class of its own"), bKnown);
		Bosses += Row.bBoss ? 1 : 0;
	}
	TestEqual(TEXT("Ninety-six bosses"), Bosses, 96);
	TestEqual(TEXT("Ninety-seven ordinary foes"), Classes.Num() - Bosses, 97);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFoeTraitsTest, "Gloamdelve.Foes.Traits",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamFoeTraitsTest::RunTest(const FString& Parameters)
{
	const UEnum* Names = StaticEnum<EGloamTrait>();
	for (int32 i = 0; i < GloamCount<EGloamTrait>(); ++i)
	{
		const FLinearColor Mine = UGloamTraits::TraitColour(static_cast<EGloamTrait>(i));
		for (int32 k = 0; k < i; ++k)
		{
			TestFalse(Names->GetNameStringByValue(i) + TEXT(" looks different from ") + Names->GetNameStringByValue(k),
				Mine.Equals(UGloamTraits::TraitColour(static_cast<EGloamTrait>(k)), 0.04f));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFoeFairTest, "Gloamdelve.Foes.Fair",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamFoeFairTest::RunTest(const FString& Parameters)
{
	// The attacks are checked where their numbers stand. This keeps the measure itself honest.
	for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
	{
		const FGloamClassInfo& Row = GloamRules::Class(static_cast<EGloamHeroClass>(i));
		TestTrue(TEXT("No class walks slower than the attacks are measured by"), Row.MoveSpeed >= GloamFair::WalkSpeed);
	}
	TestTrue(TEXT("A circle of 220 can be left in 0.9 s"), GloamFair::Leaves(GloamFair::OutOfCircle(220.f), 0.9f));
	TestFalse(TEXT("One of 400 cannot"), GloamFair::Leaves(GloamFair::OutOfCircle(400.f), 0.9f));
	TestFalse(TEXT("Nothing can be left faster than one reacts"), GloamFair::Leaves(0.f, 0.1f));
	return true;
}

#endif
