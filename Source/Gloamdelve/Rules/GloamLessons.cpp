#include "Rules/GloamLessons.h"

#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"

namespace GloamLessonsLocal
{
	const TCHAR* const Section = TEXT("GloamLessons");
	constexpr uint32 All = (1u << static_cast<uint32>(EGloamLesson::Count)) - 1;

	int32 Rounds = 0;

	uint32 BitOf(EGloamLesson Which) { return 1u << static_cast<uint32>(Which); }
}

float GloamLessons::MostSeconds(EGloamLesson Which)
{
	switch (Which)
	{
	case EGloamLesson::Move:   return 60.f;         // somebody has put the pad down
	case EGloamLesson::Hit:    return 30.f;
	case EGloamLesson::Harbor: return 16.f;
	default:                   return 14.f;
	}
}

bool GloamLessons::IsMoment(EGloamLesson Which, const FNow& Now, const FState& State)
{
	if (!Now.bPlay || State.Has(Which)) { return false; }
	const bool bCalm = !Now.bFight && !Now.bHurt;
	switch (Which)
	{
	case EGloamLesson::Move:   return bCalm && Now.SinceArrived > 1.5f;
	case EGloamLesson::Hit:    return Now.bFight;
	case EGloamLesson::Skill:  return Now.bFight && Now.bSkillReady && State.Has(EGloamLesson::Hit);
	case EGloamLesson::Dodge:  return (Now.bHurt || (Now.bClose && State.Has(EGloamLesson::Skill))) && Now.bFight && State.Has(EGloamLesson::Hit);
	case EGloamLesson::Loot:   return bCalm && Now.bLootNear;
	case EGloamLesson::Wear:   return bCalm && Now.bBetterInPack;
	case EGloamLesson::Level:  return bCalm && Now.bPoints;
	case EGloamLesson::Hatch:  return bCalm && Now.bHatchNear && !Now.bHome;
	case EGloamLesson::Harbor: return Now.bHome && Now.SinceArrived > 1.5f;
	default:                   return false;
	}
}

EGloamLesson GloamLessons::Pick(const FNow& Now, const FState& State)
{
	// In a fight first what saves the hero; out of it first what lies nearest.
	const EGloamLesson Order[] = { EGloamLesson::Dodge, EGloamLesson::Hit, EGloamLesson::Skill, EGloamLesson::Move, EGloamLesson::Loot,
		EGloamLesson::Wear, EGloamLesson::Level, EGloamLesson::Harbor, EGloamLesson::Hatch };
	static_assert(UE_ARRAY_COUNT(Order) == static_cast<int32>(EGloamLesson::Count), "Every lesson has its place");
	for (const EGloamLesson Which : Order) { if (IsMoment(Which, Now, State)) { return Which; } }
	return EGloamLesson::Count;
}

void GloamLessons::Did(FState& State, EGloamLesson Which)
{
	if (Which >= EGloamLesson::Count || State.Has(Which)) { return; }
	State.Done |= GloamLessonsLocal::BitOf(Which);
	if (State.Shown != Which) { return; }
	State.Shown = EGloamLesson::Count;
	State.Praised = Which;
	State.PraiseLeft = PraiseSeconds;
	State.Rest = Between + PraiseSeconds;
}

bool GloamLessons::Step(FState& State, const FNow& Now, float DeltaTime)
{
	const uint32 Before = State.Done;
	State.Rest = FMath::Max(0.f, State.Rest - DeltaTime);
	State.PraiseLeft = FMath::Max(0.f, State.PraiseLeft - DeltaTime);
	if (State.PraiseLeft <= 0.f) { State.Praised = EGloamLesson::Count; }
	if (State.Shown < EGloamLesson::Count && State.Has(State.Shown)) { State.Shown = EGloamLesson::Count; }
	if (State.Shown < EGloamLesson::Count)
	{
		State.Age += DeltaTime;
		float& Read = State.Read[static_cast<int32>(State.Shown)];
		Read += DeltaTime;
		State.Lost = IsMoment(State.Shown, Now, State) ? 0.f : State.Lost + DeltaTime;
		if (Read >= MostSeconds(State.Shown)) { State.Done |= GloamLessonsLocal::BitOf(State.Shown); }
		if (Read >= MostSeconds(State.Shown) || State.Lost > LetGo || !Now.bPlay)
		{
			State.Shown = EGloamLesson::Count;
			State.Rest = Between;
		}
	}
	else if (State.Rest <= 0.f && State.PraiseLeft <= 0.f)
	{
		State.Shown = Pick(Now, State);
		State.Age = State.Lost = 0.f;
	}
	return State.Done != Before;
}

// ---------------------------------------------------------------- Kept on this computer

bool GloamLessons::IsOn()
{
	bool bOn = true;
	if (GConfig) { GConfig->GetBool(GloamLessonsLocal::Section, TEXT("On"), bOn, GGameUserSettingsIni); }
	return bOn;
}

void GloamLessons::SetOn(bool bOn)
{
	if (!GConfig || bOn == IsOn()) { return; }
	GConfig->SetBool(GloamLessonsLocal::Section, TEXT("On"), bOn, GGameUserSettingsIni);
	if (bOn)
	{
		GConfig->SetInt(GloamLessonsLocal::Section, TEXT("Done"), 0, GGameUserSettingsIni);
		++GloamLessonsLocal::Rounds;
	}
	GConfig->Flush(false, GGameUserSettingsIni);
}

int32 GloamLessons::Round() { return GloamLessonsLocal::Rounds; }

uint32 GloamLessons::Kept()
{
	int32 Done = 0;
	if (GConfig) { GConfig->GetInt(GloamLessonsLocal::Section, TEXT("Done"), Done, GGameUserSettingsIni); }
	return static_cast<uint32>(Done) & GloamLessonsLocal::All;
}

void GloamLessons::Keep(uint32 Done)
{
	if (!GConfig || Done == Kept()) { return; }
	GConfig->SetInt(GloamLessonsLocal::Section, TEXT("Done"), static_cast<int32>(Done & GloamLessonsLocal::All), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

bool GloamLessons::IsNewPlayer() { return (Kept() & GloamLessonsLocal::BitOf(EGloamLesson::Harbor)) == 0; }

// ---------------------------------------------------------------- Tests

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLessonsRunTest, "Gloamdelve.Lessons.FirstHalfHour", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamLessonsRunTest::RunTest(const FString& Parameters)
{
	using namespace GloamLessons;
	FState State;
	FNow Now;
	Now.bPlay = true;
	const auto Run = [&State, &Now](float Seconds) { for (float Left = Seconds; Left > 0.f; Left -= 0.1f) { Now.SinceArrived += 0.1f; Step(State, Now, 0.1f); } };

	Run(1.f);
	TestTrue(TEXT("Nothing at once"), State.Shown == EGloamLesson::Count);
	Run(1.f);
	TestTrue(TEXT("Then how to walk"), State.Shown == EGloamLesson::Move);
	Did(State, EGloamLesson::Move);
	TestTrue(TEXT("Gone when it is done, with a nod"), State.Shown == EGloamLesson::Count && State.Praised == EGloamLesson::Move);
	Now.bFight = Now.bSkillReady = true;
	Run(1.f);
	TestTrue(TEXT("Quiet between two"), State.Shown == EGloamLesson::Count);
	Run(2.f);
	TestTrue(TEXT("The first foe: the blow, not the skill"), State.Shown == EGloamLesson::Hit);
	Did(State, EGloamLesson::Hit);
	Run(3.f);
	TestTrue(TEXT("Now the skill"), State.Shown == EGloamLesson::Skill);
	Now.bHurt = true;
	Run(1.f);
	TestTrue(TEXT("One at a time"), State.Shown == EGloamLesson::Skill);
	Did(State, EGloamLesson::Skill);
	Run(3.f);
	TestTrue(TEXT("The dodge, after the first wound"), State.Shown == EGloamLesson::Dodge);
	Now.bFight = Now.bHurt = false;
	Now.bPoints = true;
	Run(1.5f);
	TestTrue(TEXT("The moment has passed"), State.Shown == EGloamLesson::Count);
	TestFalse(TEXT("But it was not learned"), State.Has(EGloamLesson::Dodge));
	Did(State, EGloamLesson::Dodge);
	Run(2.f);
	TestTrue(TEXT("Calm: the point to spend"), State.Shown == EGloamLesson::Level);
	Run(20.f);
	TestTrue(TEXT("Read is read"), State.Shown == EGloamLesson::Count && State.Has(EGloamLesson::Level));
	Did(State, EGloamLesson::Loot);
	Now = FNow();
	Now.bPlay = Now.bLootNear = true;
	Run(5.f);
	TestTrue(TEXT("What was done without a word is never told"), State.Shown == EGloamLesson::Count);
	Now.bPlay = false;
	Now.bHome = true;
	Run(5.f);
	TestTrue(TEXT("Nothing under a page"), State.Shown == EGloamLesson::Count);
	Now.bPlay = true;
	Run(2.f);
	TestTrue(TEXT("The harbor"), State.Shown == EGloamLesson::Harbor);
	for (int32 Index = 0; Index < static_cast<int32>(EGloamLesson::Count); ++Index) { Did(State, static_cast<EGloamLesson>(Index)); }
	TestTrue(TEXT("All of them"), State.HasAll());
	return true;
}

#endif
