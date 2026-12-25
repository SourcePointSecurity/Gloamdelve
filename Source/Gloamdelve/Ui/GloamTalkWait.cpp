#include "Ui/GloamTalkWait.h"

#include "GloamFoe.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Misc/AutomationTest.h"

void FGloamHeldTalk::Hold(const FString& Name, const FString& Words, const FLinearColor& Colour)
{
	if (Words.IsEmpty() || Lines.ContainsByPredicate([&Words](const FLine& One) { return One.Words == Words; })) { return; }
	while (Lines.Num() >= Most) { Lines.RemoveAt(0); }
	FLine One;
	One.Name = Name;
	One.Words = Words;
	One.Colour = Colour;
	Lines.Add(MoveTemp(One));
}

bool FGloamHeldTalk::Step(float DeltaTime, bool bFight, bool bFree, FLine& Out)
{
	Calm = bFight ? 0.f : Calm + DeltaTime;
	for (FLine& One : Lines) { One.Age += DeltaTime; }
	Lines.RemoveAll([](const FLine& One) { return One.Age > Patience; });
	if (Lines.Num() == 0 || !bFree || Calm < Settle) { return false; }
	Out = Lines[0];
	Lines.RemoveAt(0);
	return true;
}

bool GloamTalkWait::IsFight(const UObject* WorldContext)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	const AGloamWizard* Hero = AGloamWizard::Find(WorldContext);
	if (!Mode || !Hero || Mode->IsAtMooring() || !Hero->IsUp()) { return false; }
	if (Mode->GetBoss()) { return true; }
	const FVector Here = Hero->GetActorLocation();
	return Mode->GetFoes().ContainsByPredicate([&Here](const TWeakObjectPtr<AGloamFoe>& Entry)
	{
		const AGloamFoe* Foe = Entry.Get();
		return Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsUnaware() && FVector::DistSquared2D(Foe->GetActorLocation(), Here) < FMath::Square(Near);
	});
}

// ---------------------------------------------------------------- Tests

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTalkWaitTest, "Gloamdelve.Ui.TalkWaits",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTalkWaitTest::RunTest(const FString& Parameters)
{
	FGloamHeldTalk Held;
	FGloamHeldTalk::FLine Out;
	Held.Hold(TEXT("Orla"), TEXT("One"));
	Held.Hold(TEXT("Orla"), TEXT("Two"));
	Held.Hold(TEXT("Orla"), TEXT("Two"));
	bool bEarly = false;
	for (int32 Step = 0; Step < 200; ++Step) { bEarly |= Held.Step(0.1f, true, true, Out); }
	TestFalse(TEXT("Nothing is said in twenty seconds of fight"), bEarly);
	TestFalse(TEXT("Nor right after it"), Held.Step(0.5f, false, true, Out));
	TestFalse(TEXT("Nor over another line"), Held.Step(FGloamHeldTalk::Settle, false, false, Out));
	TestTrue(TEXT("Then the first comes first"), Held.Step(0.1f, false, true, Out) && Out.Words == TEXT("One") && Out.Name == TEXT("Orla"));
	TestTrue(TEXT("And the other after it, once"), Held.Step(0.1f, false, true, Out) && Out.Words == TEXT("Two") && !Held.IsWaiting());
	for (int32 Index = 0; Index < 9; ++Index) { Held.Hold(FString(), FString::FromInt(Index)); }
	TestTrue(TEXT("Only the last few are kept"), Held.Step(2.f, false, true, Out) && Out.Words == TEXT("6"));
	for (int32 Step = 0; Step < 100; ++Step) { Held.Step(1.f, true, true, Out); }
	TestFalse(TEXT("What is old is forgotten"), Held.IsWaiting());
	return true;
}

#endif
