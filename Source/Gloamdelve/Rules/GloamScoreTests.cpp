// Run with Gloamdelve.Sound.Arrangements. Pure synthesis, no audio device required.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Rules/GloamScore.h"

namespace GloamScoreTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	bool SameNotes(const GloamScore::FPlan& A, const GloamScore::FPlan& B)
	{
		if (A.Region != B.Region || A.Beats != B.Beats || A.FramesPerBeat != B.FramesPerBeat || A.Swing != B.Swing || A.bTrade != B.bTrade) { return false; }
		for (int32 I = 0; I < 4; ++I) { if (A.Harmony[I] != B.Harmony[I]) { return false; } }
		for (int32 I = 0; I < 5; ++I) { if (A.Subject[I] != B.Subject[I]) { return false; } }
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArrangementTest, "Gloamdelve.Sound.Arrangements.MusicForEachFloor", GloamScoreTestsLocal::Flags)
bool FGloamArrangementTest::RunTest(const FString& Parameters)
{
	using namespace GloamScore;
	using namespace GloamScoreTestsLocal;
	TSet<int32> Meters;
	int32 DifferentFloor = 0;
	int32 DifferentSeed = 0;
	int32 Total = 0;
	for (int32 Region = 0; Region < GloamCount<EGloamBiome>(); ++Region)
	{
		const float Root = Hz(Region, 0);
		TestTrue(TEXT("Every region closes at an octave"), FMath::IsNearlyEqual(Hz(Region, 5), 2.f * Root, 0.001f));
		for (int32 Step = 1; Step <= 20; ++Step)
		{
			if (!(Hz(Region, Step) > Hz(Region, Step - 1))) { AddError(TEXT("Nonascending temperament")); return false; }
		}
		for (int32 Seed = -26; Seed <= 26; ++Seed)
		{
			for (int32 Step = 1; Step <= 5; ++Step)
			{
				const int32 Floor = Region * 5 + Step;
				const FPlan A = Write(Region, Floor, Seed);
				const FPlan B = Write(Region, Floor, Seed);
				if (A.Pattern != B.Pattern || !SameNotes(A, B) || A.Tempo() < 64.f || A.Tempo() > 114.f)
				{
					AddError(TEXT("The same chart must give the same playable arrangement"));
					return false;
				}
				for (const int32 Degree : A.Subject)
				{
					if (Degree < 0 || Degree > 6) { AddError(TEXT("A flourish escaped its register")); return false; }
				}
				Meters.Add(A.Beats);
				DifferentFloor += SameNotes(A, Write(Region, Floor + 1, Seed)) ? 0 : 1;
				DifferentSeed += SameNotes(A, Write(Region, Floor, Seed + 1)) ? 0 : 1;
				++Total;
			}
		}
	}
	TestTrue(TEXT("All three meters occur"), Meters.Contains(3) && Meters.Contains(4) && Meters.Contains(5));
	TestTrue(TEXT("Descending changes the composition"), DifferentFloor > Total * 99 / 100);
	TestTrue(TEXT("A new seed changes what is played"), DifferentSeed > Total * 99 / 100);
	TestTrue(TEXT("Cache distinguishes new floors within a biome"), Key(2, 4, -27) != Key(2, 5, -27));
	TestTrue(TEXT("Negative and positive seeds stay distinct"), Key(2, 4, -27) != Key(2, 4, 27));
	TestTrue(TEXT("The harbour and title keep their old performances"), Key(GloamSynth::HomePlace, 4, 37) == 0ull && Key(GloamSynth::TitlePlace, 8, 13) == 0ull);
	const FMix Quiet = Balance(-1.f, false);
	const FMix Tense = Balance(2.f, false);
	const FMix Fight = Balance(1.f, true);
	TestTrue(TEXT("Danger raises percussion while leaving space for the boss"), Quiet.Pulse == 0.f && Tense.Pulse > 0.5f && Quiet.Boss == 0.f && Tense.Boss == 0.f);
	TestTrue(TEXT("Entering a boss fight brings in horns and clears the middle voices"), Fight.Boss > 0.5f && Fight.Pulse < Tense.Pulse && Fight.Notes < Tense.Notes);
	AddInfo(FString::Printf(TEXT("%d deterministic arrangements. %d distinct neighbours, %d distinct rerolls."), Total, DifferentFloor, DifferentSeed));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArrangementRenderTest, "Gloamdelve.Sound.Arrangements.StereoLoops", GloamScoreTestsLocal::Flags)
bool FGloamArrangementRenderTest::RunTest(const FString& Parameters)
{
	using namespace GloamScore;
	const FPlan Plan = Write(GloamIndex(EGloamBiome::CrowsNest), 165, 391);
	for (int32 I = 0; I < GloamCount<EGloamLayer>(); ++I)
	{
		const EGloamLayer Layer = static_cast<EGloamLayer>(I);
		const TArray<int16> Sound = Render(Plan, Layer);
		TestEqual(TEXT("A full number of four-bar cadences"), Bars(Layer) % 4, 0);
		TestEqual(TEXT("Exact beat and stereo length"), Sound.Num(), 2 * Bars(Layer) * Plan.FramesPerBar());
		if (Sound.Num() < 4) { return false; }
		int32 Peak = 0;
		bool bStereo = false;
		for (int32 Ear = 0; Ear < 2; ++Ear)
		{
			int32 Within = 0;
			for (int32 Frame = Ear + 2; Frame < Sound.Num(); Frame += 2)
			{
				const int32 Value = Sound[Frame];
				bStereo |= Sound[Frame] != Sound[Frame ^ 1];
				Peak = FMath::Max(Peak, FMath::Abs(Value));
				Within = FMath::Max(Within, FMath::Abs(Value - Sound[Frame - 2]));
			}
			const int32 Seam = FMath::Abs(static_cast<int32>(Sound[Ear]) - Sound[Sound.Num() - 2 + Ear]);
			TestTrue(TEXT("No click between the end and start"), Seam <= Within * 1.1f);
		}
		TestTrue(TEXT("Audible stereo stem with headroom"), Peak > 2500 && Peak < 20000 && bStereo);
	}
	return true;
}

#endif
