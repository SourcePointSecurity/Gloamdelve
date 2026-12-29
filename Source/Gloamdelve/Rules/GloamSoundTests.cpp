// Automation tests of what round five sounds like: the later cues, the loops, the short tunes, and what is heard where. They need no
// world, no sound device and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Sound; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Rules/GloamFindSounds.h"
#include "Rules/GloamHums.h"
#include "Rules/GloamSoundBank.h"
#include "Rules/GloamVoices.h"

namespace GloamSoundTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	int32 Loudest(const TArray<int16>& Samples)
	{
		int32 Peak = 0;
		for (const int16 Value : Samples) { Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Value))); }
		return Peak;
	}

	int32 HowMany(const GloamHums::FMix& Mix)
	{
		int32 Count = 0;
		for (const float One : Mix.Level) { Count += One > 0.f ? 1 : 0; }
		return Count;
	}

	// The biggest step within a loop, and the one where it closes; for one ear.
	void Steps(const TArray<int16>& Samples, int32 Channels, int32 Ear, int32& Within, int32& Seam)
	{
		Within = 0;
		const int32 Frames = Samples.Num() / Channels;
		for (int32 Index = 1; Index < Frames; ++Index)
		{
			Within = FMath::Max(Within, FMath::Abs(static_cast<int32>(Samples[Index * Channels + Ear]) - static_cast<int32>(Samples[(Index - 1) * Channels + Ear])));
		}
		Seam = Frames > 0 ? FMath::Abs(static_cast<int32>(Samples[Ear]) - static_cast<int32>(Samples[(Frames - 1) * Channels + Ear])) : 0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSoundCuesTest, "Gloamdelve.Sound.Cues", GloamSoundTestsLocal::Flags)
bool FGloamSoundCuesTest::RunTest(const FString& Parameters)
{
	using namespace GloamSoundTestsLocal;
	int32 Later = 0;
	for (int32 Index = 0; Index < GloamCount<EGloamCue>(); ++Index)
	{
		const EGloamCue Which = static_cast<EGloamCue>(Index);
		const GloamSynth::FLaterCue* Row = GloamSynth::LaterCue(Which);
		const FString Label = StaticEnum<EGloamCue>()->GetNameStringByValue(Index);
		TestTrue(Label + TEXT(" has a row if it is one of round five"), (Row != nullptr) == (Index >= GloamIndex(EGloamCue::DoorOpen)));
		if (!Row) { continue; }
		++Later;
		TestTrue(Label + TEXT(" loud, long and often enough"), Row->Loud > 0.f && Row->Loud <= 1.f && Row->Seconds > 0.1f && Row->Seconds <= 8.f
			&& Row->Variants >= 1 && Row->Variants <= GloamSynth::MostVariants);
		for (int32 Variant = 0; Variant < Row->Variants; ++Variant)
		{
			const TArray<int16> Samples = GloamSynth::BakeCue(Which, Variant);
			TestTrue(FString::Printf(TEXT("%s %d is audible"), *Label, Variant), Samples.Num() > 2000 && Loudest(Samples) > 20000);
			TestTrue(FString::Printf(TEXT("%s %d starts and ends quietly"), *Label, Variant), Samples.Num() > 0
				&& FMath::Abs(static_cast<int32>(Samples[0])) < 1500 && FMath::Abs(static_cast<int32>(Samples.Last())) < 200);
		}
	}
	TestTrue(TEXT("Forty and more of them"), Later >= 40);

	for (const EGloamSurface Ground : { EGloamSurface::Salt, EGloamSurface::Flesh, EGloamSurface::Snow })
	{
		for (const bool bHeavy : { false, true })
		{
			TestTrue(TEXT("The new grounds can be heard"), Loudest(GloamSynth::BakeStep(Ground, bHeavy, 0)) > 6000);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSoundFindsTest, "Gloamdelve.Sound.Finds", GloamSoundTestsLocal::Flags)
bool FGloamSoundFindsTest::RunTest(const FString& Parameters)
{
	// A better find is louder and rings longer than any below it, and each rarity has a sound of its own.
	TArray<EGloamRarity> Order;
	for (int32 Index = 0; Index < GloamCount<EGloamRarity>(); ++Index) { Order.Add(static_cast<EGloamRarity>(Index)); }
	Order.Sort([](EGloamRarity A, EGloamRarity B) { return GloamRarityRank(A) < GloamRarityRank(B); });
	int32 LongBefore = 0;
	float LoudBefore = 0.f;
	TSet<EGloamCue> Seen;
	for (const EGloamRarity Rarity : Order)
	{
		const EGloamCue Which = GloamFindSounds::LandCue(Rarity);
		const FString Label = StaticEnum<EGloamRarity>()->GetNameStringByValue(static_cast<int64>(Rarity));
		bool bThere = false;
		Seen.Add(Which, &bThere);
		TestFalse(Label + TEXT(" has a sound of its own"), bThere);
		const int32 Milliseconds = static_cast<int32>(1000.0 * GloamSynth::BakeCue(Which, 0).Num() / GloamSynth::RateOf(Which));
		TestTrue(Label + TEXT(" rings longer than the one below"), Milliseconds > LongBefore);
		TestTrue(Label + TEXT(" is louder than the one below"), GloamSynth::Loudness(Which) > LoudBefore);
		TestTrue(Label + TEXT(" is taken with a sound"), GloamFindSounds::TakeCue(Rarity) < EGloamCue::Count && GloamFindSounds::TakePitch(Rarity) >= 1.f);
		if (Which != EGloamCue::ItemLands) { TestTrue(Label + TEXT(" is in tune"), GloamSynth::IsTuned(Which)); }
		LongBefore = Milliseconds;
		LoudBefore = GloamSynth::Loudness(Which);
	}

	// Of one chest only the best rings, whatever the order; what falls later has its own turn.
	GloamFindSounds::FThrow Throw;
	Throw.Add(10.0, 1);
	Throw.Add(10.0, 4);
	Throw.Add(10.1, 4);
	Throw.Add(10.2, 2);
	TestFalse(TEXT("The small one is silent"), Throw.Rings(1));
	TestTrue(TEXT("The best rings"), Throw.Rings(4));
	TestFalse(TEXT("Once"), Throw.Rings(4));
	TestFalse(TEXT("And nothing after it"), Throw.Rings(2));
	Throw.Add(10.4, 6);
	TestTrue(TEXT("A better one while it rings is heard"), Throw.Rings(6));
	Throw.Add(12.0, 1);
	TestTrue(TEXT("The next throw begins anew"), Throw.Rings(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSoundBlowsTest, "Gloamdelve.Sound.Blows", GloamSoundTestsLocal::Flags)
bool FGloamSoundBlowsTest::RunTest(const FString& Parameters)
{
	TMap<EGloamCue, int32> Heard;
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
	{
		const EGloamCue Which = GloamFindSounds::BlowCue(static_cast<EGloamFoeKind>(Index));
		TestTrue(TEXT("A blow is a blow"), Which == EGloamCue::Hit || (Which >= EGloamCue::HitFlesh && Which <= EGloamCue::HitPaper));
		TestEqual(TEXT("Heard all the time, so there are six"), GloamSynth::Variants(Which), 6);
		++Heard.FindOrAdd(Which);
	}
	TestEqual(TEXT("All seven kinds of stuff are used"), Heard.Num(), 7);
	for (const TPair<EGloamCue, int32>& Each : Heard) { TestTrue(TEXT("None of them is most of the game"), Each.Value * 5 <= GloamCount<EGloamFoeKind>() * 2); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSoundLoopsTest, "Gloamdelve.Sound.Loops", GloamSoundTestsLocal::Flags)
bool FGloamSoundLoopsTest::RunTest(const FString& Parameters)
{
	using namespace GloamSoundTestsLocal;
	for (int32 Index = 0; Index < GloamHums::Num; ++Index)
	{
		const EGloamHum Which = static_cast<EGloamHum>(Index);
		const FString Label = GloamHums::Name(Which);
		TestTrue(Label + TEXT(" is found by its name"), GloamHums::Find(Label) == Which);
		const int32 Channels = GloamSynth::IsWide(Which) ? 2 : 1;
		const TArray<int16> Samples = GloamSynth::BakeHum(Which);
		TestEqual(Label + TEXT(" has whole frames"), Samples.Num() % Channels, 0);
		TestTrue(Label + TEXT(" is long enough not to be noticed"), Samples.Num() / Channels >= 8 * GloamSynth::HumRate(Which));
		TestTrue(Label + TEXT(" is audible"), Loudest(Samples) > 6000 && GloamSynth::HumLoudness(Which) > 0.f && GloamSynth::HumLoudness(Which) <= 1.f);
		for (int32 Ear = 0; Ear < Channels; ++Ear)
		{
			int32 Within = 0, Seam = 0;
			Steps(Samples, Channels, Ear, Within, Seam);
			TestTrue(Label + TEXT(" closes without a jump"), Seam <= Within);
		}
	}
	TestTrue(TEXT("Nobody has another name"), GloamHums::Find(TEXT("Nobody")) == EGloamHum::Count && GloamHums::FindPhrase(TEXT("")) == EGloamPhrase::Count);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSoundAirTest, "Gloamdelve.Sound.Air", GloamSoundTestsLocal::Flags)
bool FGloamSoundAirTest::RunTest(const FString& Parameters)
{
	using namespace GloamSoundTestsLocal;
	using namespace GloamHums;

	// Whatever comes together: never more loops than allowed, the head under water always hears the deep, and the music stays music.
	bool bFew = true, bDeep = true, bMusic = true, bClear = true;
	for (int32 Rule = 0; Rule <= static_cast<int32>(GloamConditions::ERule::Count); ++Rule)
	{
		for (int32 Weather = 0; Weather < static_cast<int32>(EGloamWeather::Count); ++Weather)
		{
			for (int32 Watch = 0; Watch < static_cast<int32>(EGloamWatch::Count); ++Watch)
			{
				for (int32 Rest = 0; Rest < 64; ++Rest)
				{
					FAsk Ask;
					Ask.Rule = static_cast<GloamConditions::ERule>(Rule);
					Ask.Weather = static_cast<EGloamWeather>(Weather);
					Ask.Watch = static_cast<EGloamWatch>(Watch);
					Ask.Place = (Rule + Weather * 3 + Watch * 5 + Rest) % GloamCount<EGloamBiome>();
					Ask.Light = (Rest & 1) != 0 ? EGloamSkyLight::Noon : EGloamSkyLight::Roof;
					Ask.bUnder = (Rest & 2) != 0;
					Ask.bBoss = (Rest & 4) != 0;
					Ask.bBelow = (Rest & 8) != 0;
					Ask.Journey = static_cast<EGloamJourney>((Rest >> 4) % static_cast<int32>(EGloamJourney::Count));
					FMix Air;
					Mix(Ask, Air);
					bFew &= HowMany(Air) <= MostInAir;
					for (const float One : Air.Level) { bFew &= One >= 0.f && One <= 1.f; }
					bDeep &= Ask.bUnder == (Air.Of(EGloamHum::Deep) > 0.5f);
					const FGloamMood Mood = MoodOf(Ask);
					bMusic &= Mood.Pitch >= LowestPitch && Mood.Pitch <= HighestPitch && Mood.Bed >= 0.4f && Mood.Notes >= 0.3f && Mood.Least >= 0.f && Mood.Least <= 0.8f
						&& (Mood.Dull == 0.f || Mood.Dull >= 500.f) && Mood.FarPace > 0.f && Mood.FarShare >= 0.f && Mood.FarShare <= 1.f;
					bClear &= !Ask.bBoss || Ask.bUnder || Mood.Dull == 0.f;
				}
			}
		}
	}
	TestTrue(TEXT("Five loops at most, none too loud"), bFew);
	TestTrue(TEXT("The deep under water, and only there"), bDeep);
	for (int32 Place = 0; Place < GloamCount<EGloamBiome>(); ++Place)
	{
		TestTrue(FString::Printf(TEXT("Region %d leaves the deep for submerged listeners"), Place),
			OfRegion(static_cast<EGloamBiome>(Place)) != EGloamHum::Deep);
	}
	// Compare the actual mixed pairs, independent of which voice is louder.
	// In calm weather each region should be identifiable from its ambience.
	static_assert(Num <= 32);
	TSet<uint32> Heard;
	for (int32 Place = 0; Place < GloamCount<EGloamBiome>(); ++Place)
	{
		FAsk Ask;
		Ask.Place = Place;
		Ask.Seed = -1097;
		FMix Air;
		Mix(Ask, Air);
		uint32 Voices = 0;
		for (int32 I = 0; I < Num; ++I)
		{
			if (Air.Level[I] > 0.f) { Voices |= 1u << I; }
		}
		TestTrue(TEXT("No weather under the roof"), (Voices & 63u) == 0u);
		TestTrue(TEXT("Each quiet room has a distinct combination"), HowMany(Air) == 2 && !Heard.Contains(Voices));
		Heard.Add(Voices);
		Ask.bBoss = true;
		Mix(Ask, Air);
		TestEqual(TEXT("The quieter loop yields when the keeper wakes"), HowMany(Air), 1);
	}
	TestEqual(TEXT("A pair for every region"), Heard.Num(), GloamCount<EGloamBiome>());
	TestTrue(TEXT("The music keeps within its limits"), bMusic);
	TestTrue(TEXT("Nothing muffles a boss"), bClear);

	// Each thing has a voice of its own.
	TSet<EGloamHum> Used;
	for (int32 Weather = 1; Weather < static_cast<int32>(EGloamWeather::Count); ++Weather)
	{
		FAsk Ask;
		Ask.Weather = static_cast<EGloamWeather>(Weather);
		const EGloamHum Which = OfWeather(Ask.Weather);
		bool bWas = false;
		Used.Add(Which, &bWas);
		TestTrue(TEXT("Each weather has its own loop"), Which < EGloamHum::Count && !bWas);
		if (Which >= EGloamHum::Count) { continue; }
		FMix Air;
		Mix(Ask, Air);
		TestTrue(TEXT("Under a roof there is no weather"), Air.Of(Which) == 0.f);
		Ask.Light = EGloamSkyLight::Dusk;
		Mix(Ask, Air);
		const float Outside = Air.Of(Which);
		TestTrue(TEXT("Under the sky it is heard"), Outside > 0.3f);
		Ask.bBelow = true;
		Mix(Ask, Air);
		TestTrue(TEXT("and faintly on the level below"), Air.Of(Which) > 0.f && Air.Of(Which) < 0.5f * Outside);
	}
	for (int32 Kind = 1; Kind < static_cast<int32>(EGloamMachineKind::Count); ++Kind)
	{
		const EGloamHum Which = OfMachine(static_cast<EGloamMachineKind>(Kind));
		bool bWas = false;
		Used.Add(Which, &bWas);
		TestTrue(TEXT("Each machine has its own loop"), Which < EGloamHum::Count && !bWas);
	}
	for (int32 Rule = 0; Rule < static_cast<int32>(GloamConditions::ERule::Count); ++Rule)
	{
		FAsk Ask;
		Ask.Rule = static_cast<GloamConditions::ERule>(Rule);
		const FGloamMood Mood = MoodOf(Ask);
		TestTrue(FString::Printf(TEXT("State %d has far noises of its own"), Rule), Mood.FarShare > 0.f && Mood.FarA != Mood.FarB);
		TestFalse(FString::Printf(TEXT("State %d changes the music"), Rule), Mood == MoodOf(FAsk()));
	}
	TestTrue(TEXT("Still water and running water"), OfWater(EGloamWater::Knee, false) == EGloamHum::Lap && OfWater(EGloamWater::Knee, true) == EGloamHum::Stream && OfWater(EGloamWater::Dry, true) == EGloamHum::Count);
	FAsk Snowed;
	Snowed.Weather = EGloamWeather::Snow;
	TestFalse(TEXT("No snow underfoot under a roof"), MoodOf(Snowed).bSnow);
	Snowed.Light = EGloamSkyLight::Morning;
	TestTrue(TEXT("Snow underfoot under the sky"), MoodOf(Snowed).bSnow);
	Snowed.bBelow = true;
	TestFalse(TEXT("but not on the level below"), MoodOf(Snowed).bSnow);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSoundTunesTest, "Gloamdelve.Sound.Tunes", GloamSoundTestsLocal::Flags)
bool FGloamSoundTunesTest::RunTest(const FString& Parameters)
{
	using namespace GloamSoundTestsLocal;
	using namespace GloamHums;

	TArray<FTune> Tunes;
	bool bWhole = true, bCloses = true;
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		const FTune Tune = TuneOf(Seed * 7919);
		bWhole &= IsSame(Tune, TuneOf(Seed * 7919)) && Tune.Num >= 4 && Tune.Num <= FTune::Most;
		for (int32 Index = 0; Index < Tune.Num; ++Index) { bWhole &= Tune.Beats[Index] > 0.f && Tune.Step[Index] >= 0; }
		const int32 Last = Tune.Step[Tune.Num - 1];
		bCloses &= Last == 10 || Last == 11 || Last == 15;
		Tunes.Add(Tune);
	}
	int32 Twins = 0;
	for (int32 A = 0; A < Tunes.Num(); ++A) { for (int32 B = A + 1; B < Tunes.Num(); ++B) { Twins += IsSame(Tunes[A], Tunes[B]) ? 1 : 0; } }
	TestTrue(TEXT("The number of a floor gives one tune, four to six notes"), bWhole);
	TestTrue(TEXT("and it comes home"), bCloses);
	TestTrue(FString::Printf(TEXT("%d of 19900 pairs of floors share a tune"), Twins), Twins <= 20);

	// Each instrument once, and each of the five on one of them.
	const int32 Places = GloamCount<EGloamBiome>() + 2;
	for (int32 Place = 0; Place < Places; ++Place)
	{
		const EGloamPhrase Which = static_cast<EGloamPhrase>(Place % static_cast<int32>(EGloamPhrase::Count));
		const TArray<int16> Samples = GloamSynth::BakePhrase(Place, Which, 4711 + Place);
		TestTrue(FString::Printf(TEXT("%s at place %d is audible and short"), GloamHums::Name(Which), Place), Loudest(Samples) > 6000
			&& Samples.Num() > GloamSynth::MusicRate && Samples.Num() <= static_cast<int32>(GloamSynth::PhraseSeconds * GloamSynth::MusicRate) + 1);
		TestTrue(TEXT("and ends quietly"), Samples.Num() > 0 && FMath::Abs(static_cast<int32>(Samples.Last())) < 200);
	}
	for (int32 Index = 0; Index < static_cast<int32>(EGloamPhrase::Count); ++Index)
	{
		const EGloamPhrase Which = static_cast<EGloamPhrase>(Index);
		TestTrue(TEXT("Each is found by its name"), GloamHums::FindPhrase(GloamHums::Name(Which)) == Which);
	}

	// When a fight is over. A small one is not worth it, and not twice in a short time.
	const auto Fight = [](FCalm& Calm, float Danger, float Seconds)
	{
		int32 Told = 0;
		for (float Done = 0.f; Done < Seconds; Done += 0.1f) { Told += Calm.Step(Danger, 0.1f) ? 1 : 0; }
		return Told;
	};
	FCalm Calm;
	TestEqual(TEXT("Nothing during a fight"), Fight(Calm, 0.8f, CalmAfter + 4.f), 0);
	TestEqual(TEXT("Once when it is over"), Fight(Calm, 0.f, 20.f), 1);
	Fight(Calm, 0.8f, CalmAfter + 4.f);
	TestEqual(TEXT("Not again so soon"), Fight(Calm, 0.f, 20.f), 0);
	Fight(Calm, 0.f, CalmRest);
	Fight(Calm, 0.2f, CalmAfter + 4.f);
	TestEqual(TEXT("Not after a small one"), Fight(Calm, 0.f, 5.f), 0);
	return true;
}

#endif
