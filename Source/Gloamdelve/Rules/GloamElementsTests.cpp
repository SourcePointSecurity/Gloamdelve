#include "Rules/GloamElements.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamReactionTests, "Gloamdelve.Elements.Reactions", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamReactionTests::RunTest(const FString& Parameters)
{
	using namespace GloamElements;
	using Element=EGloamElement;
	TestEqual(TEXT("Ten elements"), GloamCount<Element>(), 10);
	TestEqual(TEXT("45 unordered pairs"), All().Num(), 45);
	TSet<FString> Names;
	TSet<FString> Descriptions;
	TSet<EEffect> Effects;
	for (int32 A=0; A<GloamCount<Element>(); ++A)
	{
		const Element First=static_cast<Element>(A);
		TestTrue(TEXT("Trait is short enough to read"), !Trait(First).IsEmpty() && Trait(First).Len()<=60);
		Descriptions.Add(Trait(First));
		TestTrue(TEXT("Two usable motes"), Primary(First)<EGloamMote::Count && Secondary(First)<EGloamMote::Count && Primary(First)!=Secondary(First));
		TestNull(TEXT("No reaction to the empty element"), Find(Element::Count,First));
		TestNull(TEXT("No reaction to itself"), Find(First,First));
		for (int32 B=0; B<GloamCount<Element>(); ++B)
		{
			if (B==A) { continue; }
			const Element Next=static_cast<Element>(B);
			const FCombo* Pair=Find(First,Next);
			if (!TestNotNull(TEXT("Pair resolves"),Pair)) { continue; }
			TestTrue(TEXT("Lookup returns correct pair"), (Pair->A==First && Pair->B==Next) || (Pair->A==Next && Pair->B==First));
			TestTrue(TEXT("Same reaction in either direction"),Pair==Find(Next,First));
			TestFalse(TEXT("Distinct colours"), GloamElementColour(First).Equals(GloamElementColour(Next),0.04f));
			const FString Hint=ComboHint(First,Next);
			TestTrue(TEXT("Hint shows name, damage and fits"), Hint.StartsWith(Pair->Name) && Hint.Contains(TEXT("%")) && Hint.Len()<=60);
			TestTrue(TEXT("Reaction limits"), Pair->Extra>0.f && Pair->Extra<=.6f && Pair->Duration>=0.f && Pair->Duration<=5.f);
			Names.Add(Pair->Name);
			Effects.Add(Pair->Effect);
			FPrimer Primer;
			TestNull(TEXT("Clean target"), Primer.Preview(Next));
			Primer.Commit(First,false);
			Primer.Step(Window-.05f);
			TestNull(TEXT("Same element is safe"), Primer.Preview(First));
			TestTrue(TEXT("Still within window"),Primer.Preview(Next)==Pair);
			TestTrue(TEXT("Preview never consumes"),Primer.Preview(Next)==Pair);
			Primer.Commit(Next,true);
			TestNull(TEXT("Reaction consumed"),Primer.Preview(First));
			Primer.Step(Recovery-.01f);
			Primer.Commit(First,false);
			TestNull(TEXT("Rapid hits cannot reprime"),Primer.Preview(Next));
			Primer.Step(.01f);
			Primer.Commit(First,false);
			TestTrue(TEXT("Recovery completed"),Primer.Preview(Next)==Pair);
			for (int32 I=0; I<195; ++I) { Primer.Step(1.f/60.f); }
			TestNull(TEXT("Unspent primer expires"),Primer.Preview(Next));
		}
	}
	TestEqual(TEXT("Every trait has its own hint"),Descriptions.Num(),10);
	TestEqual(TEXT("Every pair has its own name"),Names.Num(),45);
	TestEqual(TEXT("All effects represented"),Effects.Num(),12);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVenomTests, "Gloamdelve.Elements.Venom", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamVenomTests::RunTest(const FString& Parameters)
{
	using namespace GloamElements;
	for (const int32 Steps : {1,2,6,60,90,180,360,432,720,1500})
	{
		for (int32 Doses=1; Doses<=5; ++Doses)
		{
			FDose Dose;
			for (int32 D=0; D<Doses; ++D) { TestTrue(TEXT("Apply"),Dose.Add(100.f)); }
			TestEqual(TEXT("Capped layers"), Dose.Layers, FMath::Min(Doses,3));
			TestFalse(TEXT("Reject chip damage"),Dose.Add(8.f));
			float Total=0.f;
			for (int32 I=0; I<Steps; ++I) { Total+=Dose.Step(3.f/Steps); }
			TestTrue(TEXT("Exactly six ticks regardless of frame rate"), FMath::IsNearlyEqual(Total,33.f*(1.f+.4f*(FMath::Min(Doses,3)-1)),.0001f));
			TestEqual(TEXT("Cleared on expiry"),Dose.Layers,0);
			TestEqual(TEXT("No ticks after expiry"),Dose.Step(5.f),0.f);
		}
	}
	FDose Dose;
	TestFalse(TEXT("Reject negative damage"),Dose.Add(-1.f));
	Dose.Add(20.f);
	TestEqual(TEXT("No immediate tick"), Dose.Step(.4f),0.f);
	Dose.Add(200.f);
	TestTrue(TEXT("Keep first tick on refresh with stronger dose"), FMath::IsNearlyEqual(Dose.Step(.1f),15.4f,.0001f));
	TestTrue(TEXT("Hitch beyond expiry settles all remaining ticks"), FMath::IsNearlyEqual(Dose.Step(30.f),77.f,.001f));
	return true;
}
#endif
