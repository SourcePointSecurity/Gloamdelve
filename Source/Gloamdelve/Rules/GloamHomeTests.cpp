// Tests of the house: a thousand lives, each service, the cabin, heroes ashore and the bouts. Also run by Ahead/Core/Home without the engine.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Math/RandomStream.h"
#include "Rules/GloamAshore.h"
#include "Rules/GloamBoxing.h"
#include "Rules/GloamCabin.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamHappenings.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamParts.h"

namespace GloamHomeTestsLocal
{
	constexpr EAutomationTestFlags HomeTestFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FGloamHeroSave NewHero(int32 Seed)
	{
		FGloamHeroSave Hero;
		Hero.Id = FGuid::NewGuid();
		Hero.HeroSeed = Seed;
		Hero.Level = 10;
		Hero.Filings = 5000;
		Hero.CurrentFloor = Hero.DeepestFloor = 1;
		return Hero;
	}

	// A hero in whose house this person lives, whoever the dice would send.
	FGloamHeroSave With(FName Id, int32 Step = 0, int32 Seed = 11)
	{
		FGloamHeroSave Hero = NewHero(Seed);
		Hero.CurrentFloor = Hero.DeepestFloor = 11;
		Hero.MooringVisits = 1;
		FGloamHomePerson& One = Hero.Home.People.AddDefaulted_GetRef();
		One.Id = Id;
		One.Where = GloamHome::LivesHere;
		One.Step = Step;
		return Hero;
	}

	// One way of playing: what a descent of it looks like in deeds. Rough figures of the simulated players of round four.
	struct FManner { const TCHAR* Name; float Secrets, Chests, Shrines, Smashed, Beasts, Works, Finish, Close, Falls, Tonics, Errands, Crafts, Pets, Mixes, Elites, Foes, Ups, Downs, Harm, Parts, Minutes; };
	const FManner Manners[] =
	{
		{ TEXT("careful"),  3.f, 7.f, 3.f,  9.f, 0.4f, 5.f, 3.f,  4.f, 0.f,  2.f, 0.6f, 2.f, 1.f,  8.f,  6.f, 110.f, 1.f,  1.f, 1.2f, 26.f, 55.f },
		{ TEXT("wild"),     1.f, 5.f, 1.f, 70.f, 0.8f, 3.f, 9.f,  8.f, 0.9f, 11.f, 0.3f, 2.f, 0.f, 18.f, 11.f, 190.f, 1.f, 2.5f, 7.f, 22.f, 32.f },
		{ TEXT("quick"),    0.f, 2.f, 1.f, 14.f, 0.1f, 1.f, 3.f,  7.f, 0.3f,  5.f, 0.1f, 1.f, 0.f,  6.f,  4.f,  80.f, 0.f,  1.f, 3.f,  9.f, 18.f },
		{ TEXT("ordinary"), 1.6f, 5.f, 2.f, 30.f, 0.5f, 3.f, 5.f, 5.f, 0.4f,  6.f, 0.4f, 1.6f, 0.5f, 11.f, 8.f, 140.f, 0.8f, 1.5f, 4.f, 20.f, 36.f },
	};
	constexpr int32 MannerCount = UE_ARRAY_COUNT(Manners);

	void Play(FGloamHeroSave& Hero, const FManner& How, FRandomStream& Rng)
	{
		const auto Some = [&Hero, &Rng](const TCHAR* What, float About) { GloamHome::Count(Hero, What, FMath::RoundToFloat(About * Rng.FRandRange(0.5f, 1.5f) + Rng.FRandRange(-0.4f, 0.4f))); };
		Some(TEXT("SecretFound"), How.Secrets); Some(TEXT("ChestOpened"), How.Chests); Some(TEXT("ShrineUsed"), How.Shrines); Some(TEXT("ThingSmashed"), How.Smashed);
		Some(TEXT("BeastFelled"), How.Beasts); Some(TEXT("PlaceUsed"), How.Works); Some(TEXT("FinishingMove"), How.Finish); Some(TEXT("LateDodge"), How.Close);
		Some(TEXT("HeroFell"), How.Falls); Some(TEXT("TonicDrunk"), How.Tonics); Some(TEXT("ErrandEnded"), How.Errands); Some(TEXT("ItemImproved"), How.Crafts);
		Some(TEXT("AnimalPetted"), How.Pets); Some(TEXT("Reaction"), How.Mixes); Some(TEXT("Elites"), How.Elites); Some(TEXT("Foes"), How.Foes);
		Some(TEXT("FriendUp"), How.Ups); Some(TEXT("FriendDown"), How.Downs); Some(TEXT("PartFound"), How.Parts);
		GloamHome::Count(Hero, TEXT("Harm"), How.Harm * Rng.FRandRange(0.6f, 1.4f));
		Hero.SecondsPlayed += How.Minutes * 60.f * Rng.FRandRange(0.8f, 1.2f);
	}

	FString WrongWith(const FGloamHeroSave& Hero)
	{
		const FGloamHome& Home = Hero.Home;
		if (GloamHome::Those(Hero, GloamHome::LivesHere).Num() > GloamHome::Beds) { return TEXT("more people than beds"); }
		if (Home.People.Num() > GloamHome::Meets) { return TEXT("more than twelve people"); }
		if (Home.Letters.Num() > GloamHome::MostLetters) { return TEXT("too many letters"); }
		if (Hero.Filings < 0 || Home.Owing < 0 || Home.Banked < 0) { return TEXT("money below nothing"); }
		if (Home.Standing.Num() > GloamCabin::Places || Home.Things.Num() > 10 || Home.MoreTonics > 5) { return TEXT("the cabin or the tonics"); }
		for (const FGloamHomePerson& One : Home.People)
		{
			if (One.Step < -3 || One.Step > 3 || One.Due < -4 || One.Due > 4 || One.Where < 0 || One.Where > 2 || (One.bWarned && One.Step > -3)) { return FString(TEXT("bounds of ")) + One.Id.ToString(); }
		}
		return FString();
	}

	// What Repair makes of a good save has to be that save.
	bool SamePeople(const FGloamHome& A, const FGloamHome& B)
	{
		if (A.People.Num() != B.People.Num() || A.Letters.Num() != B.Letters.Num() || A.Things != B.Things || A.Standing != B.Standing || A.Past != B.Past || A.Event != B.Event
			|| A.Descent != B.Descent || A.Owing != B.Owing || A.Banked != B.Banked || A.Trophies != B.Trophies || A.Spent != B.Spent || A.Tally.Num() != B.Tally.Num()) { return false; }
		for (int32 Index = 0; Index < A.People.Num(); ++Index)
		{
			const FGloamHomePerson& X = A.People[Index];
			const FGloamHomePerson& Y = B.People[Index];
			if (X.Id != Y.Id || X.Where != Y.Where || X.Step != Y.Step || X.Due != Y.Due || X.bWarned != Y.bWarned || X.Learned != Y.Learned || X.Told != Y.Told || X.UsedOne != Y.UsedOne) { return false; }
		}
		return true;
	}
}

using namespace GloamHomeTestsLocal;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHomeLivesTest, "Gloamdelve.Home.A thousand lives", HomeTestFlags)
bool FGloamHomeLivesTest::RunTest(const FString&)
{
	constexpr int32 Lives = 1000;
	constexpr int32 Stretches = 24;
	TMap<FName, int32> Met;
	int32 Turned[7] = {};
	int64 Stood[7] = {};                                // after every descent, not only at the end
	int32 Saw[7] = {};                                  // lives in which somebody stood there at least once
	int32 Laid = 0, StepsSeen = 0, Rests = 0;
	int32 Left = 0, Warned = 0, Learned = 0, Judged = 0, Moved = 0, Letters = 0, Judgements = 0;
	int32 TwelfthAt = 0;
	int32 ByManner[MannerCount] = {};
	float FirstThree = 0.f;
	int32 Again = MAX_int32;
	TMap<FName, int32> Stories;
	for (int32 Life = 0; Life < Lives; ++Life)
	{
		FGloamHeroSave Hero = NewHero(Life * 7919 + 13);
		FRandomStream Rng(Life * 31 + 5);
		const FManner& How = Manners[Life % MannerCount];
		TArray<FName> Told;
		bool bSaw[7] = {};
		for (int32 Stretch = 1; Stretch <= Stretches; ++Stretch)
		{
			for (int32 Step = 1; Step <= GloamConst::BossEvery; ++Step)
			{
				Hero.CurrentFloor = (Stretch - 1) * GloamConst::BossEvery + Step;
				Hero.DeepestFloor = FMath::Max(Hero.DeepestFloor, Hero.CurrentFloor);
				const FName Who = GloamHome::PersonOn(Hero, Hero.CurrentFloor);
				if (Who.IsNone()) { continue; }
				if (Hero.CurrentFloor == 1 || Step == GloamConst::BossEvery) { TestTrue(TEXT("nobody on the first floor nor at a boss"), false); }
				if (GloamHome::PersonOn(Hero, Hero.CurrentFloor) != Who) { TestTrue(TEXT("asked twice, the same person"), false); }
				// One in ten is passed by. They have to turn up again.
				if (Rng.FRand() < 0.1f) { continue; }
				TestTrue(TEXT("met"), GloamHome::Meet(Hero, Who));
				++Met.FindOrAdd(Who);
				if (Stretch <= 3) { FirstThree += 1.f; }
				if (Hero.Home.People.Num() == GloamHome::Meets) { TwelfthAt += Stretch; }
			}
			Play(Hero, How, Rng);
			++Hero.BossesFelled;
			for (const GloamHome::FChange& One : GloamHome::EndDescent(Hero))
			{
				Moved += One.By != 0 ? 1 : 0;
				Warned += One.bWarned ? 1 : 0;
				Left += One.bLeft ? 1 : 0;
				Laid += One.Part != EGloamPart::None ? 1 : 0;
				if (One.bLeft) { ++Stood[0]; }
				if (FMath::Abs(One.By) > 1) { TestTrue(TEXT("one step at most"), false); }
			}
			for (const FGloamHomePerson& One : Hero.Home.People)
			{
				if (One.Where != GloamHome::LivesHere) { continue; }
				++Stood[One.Step + 3];
				bSaw[One.Step + 3] = true;
				Rests += One.Step < GloamHome::ServesFrom ? 1 : 0;
			}
			GloamCabin::EndDescent(Hero);
			if (GloamHappenings::Deal(Hero))
			{
				const FName Now = Hero.Home.Event;
				++Stories.FindOrAdd(Now);
				const int32 At = Told.FindLast(Now);
				if (At != INDEX_NONE) { Again = FMath::Min(Again, Told.Num() - At); }
				Told.Add(Now);
				// Home, and an answer: the first that can be paid.
				const int32 First = Rng.RandHelper(2);
				if (!GloamHappenings::Answer(Hero, First) && !GloamHappenings::Answer(Hero, 1 - First)) { TestTrue(TEXT("let it be"), GloamHappenings::Answer(Hero, GloamHappenings::LetItBe)); }
			}
			++Hero.MooringVisits;
			GloamHome::CameHome(Hero);
			const TArray<FName> Guests = GloamHome::Those(Hero, GloamHome::Waits);
			for (const FName& Guest : Guests)
			{
				if (GloamHome::HasFreeBed(Hero)) { TestTrue(TEXT("a free bed"), GloamHome::TakeIn(Hero, Guest)); continue; }
				TestFalse(TEXT("no bed without somebody going"), GloamHome::TakeIn(Hero, Guest));
				// The coldest goes, now and then the guest does.
				if (Rng.FRand() < 0.3f) { GloamHome::SendOn(Hero, Guest); continue; }
				FName Coldest;
				int32 Lowest = 99;
				for (const FGloamHomePerson& One : Hero.Home.People) { if (One.Where == GloamHome::LivesHere && One.Step < Lowest) { Lowest = One.Step; Coldest = One.Id; } }
				TestTrue(TEXT("in place of somebody"), GloamHome::TakeIn(Hero, Guest, Coldest));
			}
			for (const FName& Id : GloamHome::Those(Hero, GloamHome::LivesHere)) { if (GloamHome::NextLine(Hero, Id).IsEmpty()) { TestTrue(TEXT("somebody has nothing to say"), false); } }
			for (int32 Index = 0; Index < Hero.Home.Letters.Num(); ++Index) { Letters += GloamHome::ReadLetter(Hero, Index) ? 1 : 0; }
			const FString Wrong = WrongWith(Hero);
			if (!Wrong.IsEmpty()) { TestTrue(FString::Printf(TEXT("life %d, stretch %d: %s"), Life, Stretch, *Wrong), false); }
		}
		FGloamHeroSave Again2 = Hero;
		GloamHome::Repair(Again2);
		if (!SamePeople(Hero.Home, Again2.Home)) { TestTrue(FString::Printf(TEXT("life %d: Repair changed a good save"), Life), false); }
		for (const FGloamHomePerson& One : Hero.Home.People)
		{
			if (One.Where != GloamHome::LivesHere) { continue; }
			++Turned[One.Step + 3];
			++Judged;
			Learned += One.Learned.Num();
			ByManner[Life % MannerCount] += One.Step;
		}
		Judgements += 1;
		for (int32 Index = 0; Index < 7; ++Index) { Saw[Index] += bSaw[Index] ? 1 : 0; StepsSeen += bSaw[Index] ? 1 : 0; }
	}
	TestEqual(TEXT("everybody turns up"), Met.Num(), 24);
	int32 Least = MAX_int32, MostOf = 0;
	for (const TPair<FName, int32>& One : Met) { Least = FMath::Min(Least, One.Value); MostOf = FMath::Max(MostOf, One.Value); }
	TestTrue(FString::Printf(TEXT("nobody is rare: %d to %d of a thousand lives"), Least, MostOf), Least > 380 && MostOf < 620);
	TestTrue(FString::Printf(TEXT("no happening again before %d others"), Again), Again > GloamHappenings::Apart || Again == MAX_int32);
	TestTrue(TEXT("somebody leaves, but not everybody"), Left > 0);
	int32 LeastTold = MAX_int32;
	for (const TPair<FName, int32>& One : Stories) { LeastTold = FMath::Min(LeastTold, One.Value); }
	TestEqual(TEXT("every happening happens"), Stories.Num(), GloamHappenings::Rows().Num());
	AddInfo(FString::Printf(TEXT("met %d to %d times; three stretches bring %.1f people, the twelfth comes in stretch %.1f"), Least, MostOf, FirstThree / Lives, TwelfthAt / static_cast<float>(Lives)));
	AddInfo(FString::Printf(TEXT("after %d descents those in the house stand at -3..3: %d %d %d %d %d %d %d"), Stretches, Turned[0], Turned[1], Turned[2], Turned[3], Turned[4], Turned[5], Turned[6]));
	int64 AllStood = 0;
	for (const int64 One : Stood) { AllStood += One; }
	const auto Part = [AllStood](int64 One) { return 100.0 * static_cast<double>(One) / static_cast<double>(FMath::Max<int64>(1, AllStood)); };
	AddInfo(FString::Printf(TEXT("over all descents, in %% of the time: %.1f %.1f %.1f %.1f %.1f %.1f %.1f"), Part(Stood[0]), Part(Stood[1]), Part(Stood[2]), Part(Stood[3]), Part(Stood[4]), Part(Stood[5]), Part(Stood[6])));
	AddInfo(FString::Printf(TEXT("lives of a thousand that see the step: %d %d %d %d %d %d %d; %.1f of the seven in one life"), Saw[0], Saw[1], Saw[2], Saw[3], Saw[4], Saw[5], Saw[6], StepsSeen / static_cast<float>(Lives)));
	AddInfo(FString::Printf(TEXT("somebody moves in %.0f%% of the judgements; a service rests in %.1f%% of them; %.1f times a life somebody lays materials aside"), Part(Moved), Part(Rests), Laid / static_cast<float>(Lives)));
	// Liking has to mean something: no step holds everybody, every step occurs, and one life sees most of them.
	for (int32 Index = 0; Index < 7; ++Index) { TestTrue(FString::Printf(TEXT("step %d occurs and does not swallow the others"), Index - 3), Part(Stood[Index]) > 0.8 && Part(Stood[Index]) < 35.0); }
	TestTrue(TEXT("one life sees most of the steps"), StepsSeen > 5.5f * Lives);
	AddInfo(FString::Printf(TEXT("a life: %.1f moves, %.2f warnings, %.2f walk out, %.1f letters; %.1f of five words learned about each"), Moved / static_cast<float>(Lives),
		Warned / static_cast<float>(Lives), Left / static_cast<float>(Lives), Letters / static_cast<float>(Lives), Learned / static_cast<float>(FMath::Max(1, Judged))));
	for (int32 Index = 0; Index < MannerCount; ++Index) { AddInfo(FString::Printf(TEXT("  %s: middle step %.2f"), Manners[Index].Name, ByManner[Index] / (6.f * Lives / MannerCount))); }
	AddInfo(FString::Printf(TEXT("happenings: the rarest %d times in %d; the nearest repeat after %d"), LeastTold, Lives * Stretches, Again));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHomeOthersTest, "Gloamdelve.Home.Two heroes meet other people", HomeTestFlags)
bool FGloamHomeOthersTest::RunTest(const FString&)
{
	double Shared = 0.0;
	double SharedEarly = 0.0;
	int32 Pairs = 0;
	for (int32 A = 0; A < 60; ++A)
	{
		const TArray<FName> Mine = GloamHome::MeetsOf(A * 104729 + 1);
		TestEqual(TEXT("twelve"), Mine.Num(), GloamHome::Meets);
		for (int32 B = A + 1; B < 60; ++B)
		{
			const TArray<FName> Yours = GloamHome::MeetsOf(B * 104729 + 1);
			int32 Both = 0;
			int32 Early = 0;
			for (int32 Index = 0; Index < Mine.Num(); ++Index)
			{
				Both += Yours.Contains(Mine[Index]) ? 1 : 0;
				if (Index < 6) { const int32 At = Yours.Find(Mine[Index]); Early += At != INDEX_NONE && At < 6 ? 1 : 0; }
			}
			Shared += Both / static_cast<double>(2 * GloamHome::Meets - Both);
			SharedEarly += Early / static_cast<double>(12 - Early);
			++Pairs;
		}
	}
	TestTrue(FString::Printf(TEXT("two heroes share %.0f%% of the people both know, %.0f%% of the first six"), 100.0 * Shared / Pairs, 100.0 * SharedEarly / Pairs), Shared / Pairs < 0.4);
	AddInfo(FString::Printf(TEXT("two heroes share %.0f%% of all they meet, and %.0f%% of the first six"), 100.0 * Shared / Pairs, 100.0 * SharedEarly / Pairs));
	TestTrue(TEXT("the same seed, the same people"), GloamHome::MeetsOf(5) == GloamHome::MeetsOf(5));
	TestTrue(TEXT("neighboring seeds, other people"), GloamHome::MeetsOf(5) != GloamHome::MeetsOf(6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHomeOldTest, "Gloamdelve.Home.Old and broken saves", HomeTestFlags)
bool FGloamHomeOldTest::RunTest(const FString&)
{
	// A hero of round four who has felled twenty bosses: no house, and it begins on the next floor.
	FGloamHeroSave Old = NewHero(3);
	Old.BossesFelled = 20;
	Old.MooringVisits = 60;
	Old.SecondsPlayed = 90000.f;
	Old.CurrentFloor = Old.DeepestFloor = 101;
	GloamHome::Repair(Old);
	TestEqual(TEXT("an old hero has nobody"), Old.Home.People.Num(), 0);
	int32 Found = 0;
	for (int32 Floor = 101; Floor <= 135; ++Floor) { const FName Who = GloamHome::PersonOn(Old, Floor); if (!Who.IsNone() && GloamHome::Meet(Old, Who)) { ++Found; } }
	TestEqual(TEXT("and has met all twelve within seven stretches"), Found, GloamHome::Meets);
	TestTrue(TEXT("his cabin is there at once"), GloamCabin::Grow(Old) && Old.Home.Things.Num() == GloamCabin::FirstThings && Old.Home.Standing.Num() == GloamCabin::Places);

	// Somebody from a later build is kept, does nothing and takes no bed.
	FGloamHeroSave Later = With(TEXT("SomebodyOfRoundTwelve"));
	Later.Home.Event = TEXT("ATaleOfRoundTwelve");
	Later.Home.Things = { TEXT("Samovar") };
	Later.Home.Standing = { TEXT("Samovar") };
	GloamHome::Repair(Later);
	TestEqual(TEXT("an unknown person is kept"), Later.Home.People.Num(), 1);
	TestEqual(TEXT("and lives nowhere yet"), GloamHome::Those(Later, GloamHome::LivesHere).Num(), 0);
	TestTrue(TEXT("an unknown thing is kept"), Later.Home.Standing.Num() == 1 && !GloamCabin::Stands(Later, TEXT("Samovar")));
	TestTrue(TEXT("an unknown tale is no tale"), GloamHappenings::Now(Later) == nullptr);
	Later.Home.Descent = 3;
	TestTrue(TEXT("and does not stand in the way of the next"), GloamHappenings::Deal(Later));
	GloamHome::EndDescent(Later);
	GloamCabin::EndDescent(Later);

	// Nonsense in every field.
	FRandomStream Rng(99);
	const auto Any = [&Rng]() { return static_cast<int32>(Rng.GetUnsignedInt()); };
	for (int32 Try = 0; Try < 400; ++Try)
	{
		FGloamHeroSave Bad = NewHero(Any());
		Bad.MooringVisits = FMath::Abs(Any() % 50);
		FGloamHome& Home = Bad.Home;
		for (int32 Index = 0; Index < 30; ++Index)
		{
			FGloamHomePerson& One = Home.People.AddDefaulted_GetRef();
			One.Id = Index % 5 == 0 ? FName(NAME_None) : GloamHome::People()[Rng.RandHelper(24)].Id;
			One.Where = Any() % 5; One.Step = Any() % 9; One.Due = Any(); One.Turned = Any(); One.Met = Any(); One.Moved = Any(); One.bWarned = Rng.RandBool();
			for (int32 Told = 0; Told < Rng.RandHelper(60); ++Told) { One.Told.Add(Any()); }
		}
		Home.Descent = Any(); Home.Owing = Any(); Home.MoreTonics = Any(); Home.LinesAt = Any(); Home.LinesFor = FGuid::NewGuid(); Home.Visit = Any(); Home.GiftTaken = Any();
		Home.Banked = Any(); Home.Doubled = Any(); Home.PicksFor = Any();
		Home.Tally.Add(TEXT("Foes"), std::numeric_limits<float>::quiet_NaN()); Home.Since = std::numeric_limits<float>::infinity();
		for (int32 Index = 0; Index < 40; ++Index) { FGloamHomeLetter& One = Home.Letters.AddDefaulted_GetRef(); One.From = GloamHome::People()[Index % 24].Id; One.Line = Any(); One.Filings = Any(); }
		Home.Standing = { TEXT("Radio"), TEXT("Radio"), TEXT("Aquarium"), NAME_None };
		Home.Things = { TEXT("Radio") };
		GloamHome::Repair(Bad);
		TestEqual(TEXT("one place, once"), Home.Standing.Num(), 1);
		FGloamHeroSave Twice = Bad;
		GloamHome::Repair(Twice);
		if (!SamePeople(Bad.Home, Twice.Home)) { TestTrue(TEXT("mended once is mended"), false); }
		TSet<FName> Known;
		for (const FGloamHomePerson& One : Home.People) { if (Known.Contains(One.Id)) { TestTrue(TEXT("somebody lives twice"), false); } Known.Add(One.Id); }
		// And it can be played on.
		for (int32 Descent = 0; Descent < 3; ++Descent) { GloamHome::EndDescent(Bad); GloamCabin::EndDescent(Bad); GloamHappenings::Deal(Bad); GloamHappenings::Answer(Bad, 0); ++Bad.MooringVisits; GloamHome::CameHome(Bad); }
		if (Bad.Filings < 0 || Home.Letters.Num() > GloamHome::MostLetters) { TestTrue(TEXT("played on after mending"), false); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHomeLikingTest, "Gloamdelve.Home.What they think", HomeTestFlags)
bool FGloamHomeLikingTest::RunTest(const FString&)
{
	// Hanne likes chests, hidden places and late dodges; she hates smashing and falling.
	FGloamHeroSave Hero = With(TEXT("Hanne"));
	GloamHome::Count(Hero, TEXT("ChestOpened"), 6);
	GloamHome::Count(Hero, TEXT("SecretFound"), 3);
	GloamHome::Count(Hero, TEXT("LateDodge"), 9);
	TArray<GloamHome::FChange> Changes = GloamHome::EndDescent(Hero);
	const FGloamHomePerson* State = GloamHome::StateOf(Hero, TEXT("Hanne"));
	TestTrue(TEXT("three likes, one step"), Changes.Num() == 1 && Changes[0].By == 1 && State->Step == 1);
	TestTrue(TEXT("and she says why"), !GloamHome::WhyLine(*State).IsEmpty() && State->Learned.Contains(TEXT("Chests")));
	TestTrue(TEXT("a friend tells of one thing more"), State->Learned.Contains(TEXT("Secrets")) && State->Learned.Num() == 2);
	GloamHome::Count(Hero, TEXT("ChestOpened"), 6);
	GloamHome::Count(Hero, TEXT("HeroFell"), 1);
	Changes = GloamHome::EndDescent(Hero);
	TestTrue(TEXT("one of each is too little for a friend"), Changes.Num() == 1 && Changes[0].By == -1 && State->Step == 0 && State->Why == FName(TEXT("Falls")));
	TestTrue(TEXT("the tally begins again"), Hero.Home.Tally.Num() == 0);
	TestEqual(TEXT("a descent without a deed changes nothing"), GloamHome::EndDescent(Hero).Num(), 0);

	// The rule by itself: more good never does harm, whoever stands higher needs no less, and every step but the ends can be left both ways.
	for (int32 Step = GloamHome::Lowest; Step <= GloamHome::Highest; ++Step)
	{
		for (int32 Bad = 0; Bad < 2; ++Bad)
		{
			for (int32 Sum = -5; Sum <= 6; ++Sum)
			{
				const int32 Turn = GloamHome::TurnOf(Step, Sum, Bad != 0);
				if (Turn < -1 || Turn > 1 || GloamHome::TurnOf(Step, Sum + 1, Bad != 0) < Turn) { TestTrue(TEXT("more good never does harm"), false); }
				if (Step < GloamHome::Highest - 1 && GloamHome::TurnOf(Step + 1, Sum, Bad != 0) > Turn && Step >= 0) { TestTrue(TEXT("higher up it takes no less"), false); }
			}
			TestTrue(TEXT("three likes lift anybody, two hates lower anybody"), GloamHome::TurnOf(Step, 3, Bad != 0) == 1 && GloamHome::TurnOf(Step, -2, Bad != 0) == -1);
		}
		TestFalse(TEXT("every step says what it means"), GloamHome::StepMeans(Step).IsEmpty());
	}

	// The same with Hanne, as StepMeans tells it.
	const auto After = [](int32 Step, int32 Likes, int32 Falls) { FGloamHeroSave One = With(TEXT("Hanne"), Step); if (Likes > 0) { GloamHome::Count(One, TEXT("ChestOpened"), 9); }
		if (Likes > 1) { GloamHome::Count(One, TEXT("SecretFound"), 3); } if (Likes > 2) { GloamHome::Count(One, TEXT("LateDodge"), 9); } if (Falls > 0) { GloamHome::Count(One, TEXT("HeroFell"), 2); }
		GloamHome::Count(One, TEXT("PartFound"), 1); GloamHome::EndDescent(One); return GloamHome::StateOf(One, TEXT("Hanne"))->Step; };
	TestTrue(TEXT("polite"), After(0, 1, 0) == 1 && After(0, 1, 1) == 0 && After(0, 0, 0) == 0 && After(0, 0, 1) == -1);
	TestTrue(TEXT("friendly"), After(1, 2, 0) == 2 && After(1, 1, 0) == 1 && After(1, 0, 0) == 0 && After(1, 1, 1) == 0);
	TestTrue(TEXT("warm"), After(2, 3, 0) == 3 && After(2, 2, 0) == 2 && After(2, 1, 0) == 2 && After(2, 1, 1) == 1);
	TestTrue(TEXT("fond"), After(3, 2, 0) == 3 && After(3, 1, 0) == 2 && After(3, 3, 1) == 3);
	TestTrue(TEXT("wary and cool"), After(-1, 1, 1) == -2 && After(-1, 2, 1) == 0 && After(-1, 0, 0) == -1 && After(-2, 1, 0) == -1);
	{
		// Somebody who had expected more says so, and it is not taken for one of the five things.
		FGloamHeroSave Quiet = With(TEXT("Hanne"), 3);
		GloamHome::Count(Quiet, TEXT("PartFound"), 1);
		GloamHome::EndDescent(Quiet);
		const FGloamHomePerson* Her = GloamHome::StateOf(Quiet, TEXT("Hanne"));
		TestTrue(TEXT("expected more"), Her->Step == 2 && Her->Learned.Num() == 0 && !GloamHome::WhyLine(*Her).IsEmpty() && GloamHome::WhyLine(*Her).ToString() != TEXT("It was not down there. It was here, at home."));
	}
	{
		// Whoever is fond lays the same three materials aside, however often the end of the descent is loaded again.
		FGloamHeroSave Dear = With(TEXT("Hanne"), 3);
		GloamHome::Count(Dear, TEXT("ChestOpened"), 9);
		GloamHome::Count(Dear, TEXT("SecretFound"), 3);
		FGloamHeroSave Loaded = Dear;
		const TArray<GloamHome::FChange> First = GloamHome::EndDescent(Dear);
		const TArray<GloamHome::FChange> Second = GloamHome::EndDescent(Loaded);
		TestTrue(TEXT("laid aside"), First.Num() == 1 && First[0].Part != EGloamPart::None && GloamParts::Have(Dear, First[0].Part) == GloamHome::PutBy);
		TestTrue(TEXT("and not rolled again"), Second.Num() == 1 && Second[0].Part == First[0].Part);
		TestEqual(TEXT("not after a descent that nobody saw"), GloamHome::EndDescent(Dear).Num(), 0);
	}

	// Down to the end: warned once with a hint, then one more descent, then gone, then letters.
	int32 WarnedAt = 0, LeftAt = 0;
	for (int32 Descent = 1; Descent <= 12 && LeftAt == 0; ++Descent)
	{
		GloamHome::Count(Hero, TEXT("HeroFell"), 2);
		for (const GloamHome::FChange& One : GloamHome::EndDescent(Hero)) { if (One.bWarned) { WarnedAt = Descent; } if (One.bLeft) { LeftAt = Descent; } }
		if (WarnedAt == Descent) { TestTrue(TEXT("the warning says what would please her"), GloamHome::StateOf(Hero, TEXT("Hanne"))->Learned.Num() >= 3); }
	}
	TestTrue(FString::Printf(TEXT("warned after %d, gone after %d"), WarnedAt, LeftAt), WarnedAt == 3 && LeftAt == 4);
	TestFalse(TEXT("who left cold does not come back"), GloamHome::MayComeBack(Hero, TEXT("Hanne")));
	for (int32 Descent = 0; Descent < 12; ++Descent) { GloamHome::EndDescent(Hero); }
	TestTrue(TEXT("but she writes"), GloamHome::Unread(Hero) > 0);

	// Saved in the last moment.
	FGloamHeroSave Saved = With(TEXT("Hanne"), -3);
	GloamHome::Count(Saved, TEXT("HeroFell"), 1);
	GloamHome::EndDescent(Saved);
	TestTrue(TEXT("warned"), GloamHome::StateOf(Saved, TEXT("Hanne"))->bWarned);
	GloamHome::Count(Saved, TEXT("ChestOpened"), 9);
	GloamHome::EndDescent(Saved);
	TestTrue(TEXT("and stays after a good one"), GloamHome::Lives(Saved, TEXT("Hanne")) && !GloamHome::StateOf(Saved, TEXT("Hanne"))->bWarned && GloamHome::StateOf(Saved, TEXT("Hanne"))->Step == -2);

	// Everybody can be pleased and hurt by some descent, and the page shows the step before the boss falls.
	for (const GloamHome::FPerson& Row : GloamHome::People())
	{
		bool bUp = false, bDown = false;
		for (int32 Try = 0; Try < 400 && !(bUp && bDown); ++Try)
		{
			FGloamHeroSave One = With(Row.Id, 0, Try);
			FRandomStream Rng(Try * 7 + 3);
			One.Home.Since = 0.f;
			One.SecondsPlayed = 0.f;
			Play(One, Manners[Try % MannerCount], Rng);
			FName Why;
			const int32 Now = GloamHome::Weigh(One, Row, Why);
			GloamHome::EndDescent(One);
			if (GloamHome::StateOf(One, Row.Id)->Step != Now) { TestTrue(TEXT("what the page says comes true"), false); }
			bUp |= Now > 0;
			bDown |= Now < 0;
		}
		TestTrue(FString::Printf(TEXT("%s can be pleased and hurt"), *Row.Id.ToString()), bUp && bDown);
	}

	// Beds.
	FGloamHeroSave House = NewHero(21);
	const TArray<FName> Mine = GloamHome::MeetsOf(21);
	for (int32 Index = 0; Index < 7; ++Index) { TestTrue(TEXT("met"), GloamHome::Meet(House, Mine[Index])); }
	TestFalse(TEXT("nobody twice"), GloamHome::Meet(House, Mine[0]));
	for (const GloamHome::FPerson& Row : GloamHome::People()) { if (!Mine.Contains(Row.Id)) { TestFalse(TEXT("nobody who is not one of the twelve"), GloamHome::Meet(House, Row.Id)); break; } }
	for (int32 Index = 0; Index < 6; ++Index) { TestTrue(TEXT("six beds"), GloamHome::TakeIn(House, Mine[Index])); }
	TestFalse(TEXT("no seventh"), GloamHome::TakeIn(House, Mine[6]));
	TestTrue(TEXT("one for another"), GloamHome::TakeIn(House, Mine[6], Mine[2]) && !GloamHome::Lives(House, Mine[2]) && GloamHome::Lives(House, Mine[6]));
	TestFalse(TEXT("not back at once"), GloamHome::AskBack(House, Mine[2]));
	GloamHome::EndDescent(House);
	GloamHome::EndDescent(House);
	TestTrue(TEXT("two descents later"), GloamHome::AskBack(House, Mine[2]) && GloamHome::Those(House, GloamHome::Waits).Num() == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHomeServicesTest, "Gloamdelve.Home.What they do", HomeTestFlags)
bool FGloamHomeServicesTest::RunTest(const FString&)
{
	// Everybody does something from the first day, and one thing more from step 2 on.
	for (const GloamHome::FPerson& Row : GloamHome::People())
	{
		const FGloamHeroSave New = With(Row.Id);
		const FGloamHeroSave Warm = With(Row.Id, GloamHome::SecondFrom);
		const int32 First = (GloamHome::IsOpen(New, Row.Service[0]) ? 1 : 0) + (GloamHome::IsOpen(New, Row.Service[1]) ? 1 : 0);
		const int32 Then = (GloamHome::IsOpen(Warm, Row.Service[0]) ? 1 : 0) + (GloamHome::IsOpen(Warm, Row.Service[1]) ? 1 : 0);
		TestEqual(FString::Printf(TEXT("%s does one thing"), *Row.Id.ToString()), First, 1);
		TestTrue(FString::Printf(TEXT("%s, warm"), *Row.Id.ToString()), Then == (GloamHome::IsProvided(Row.Service[0]) ? 2 : 1));
		int32 Which = -1;
		const FGloamHeroSave Wary = With(Row.Id, GloamHome::ServesFrom);
		const FGloamHeroSave Cool = With(Row.Id, GloamHome::ServesFrom - 1);
		TestTrue(TEXT("the wary still do it"), GloamHome::IsOpen(Wary, Row.Service[0]) || GloamHome::IsOpen(Wary, Row.Service[1]));
		TestFalse(TEXT("the cool do nothing"), GloamHome::IsOpen(Cool, Row.Service[0]) || GloamHome::IsOpen(Cool, Row.Service[1]));
		TestTrue(TEXT("found by the service"), GloamHome::Giver(Row.Service[1], &Which) == &Row && Which == 1);
	}
	const FGloamHeroSave Nobody = NewHero(4);
	// The three whose first service waited for another part of the game. Hired hands and vows are there now, KeepPower never came.
	const FGloamHeroSave Porters = With(TEXT("Dunns"), GloamHome::SecondFrom);
	const FGloamHeroSave Smith = With(TEXT("Una"), GloamHome::SecondFrom);
	const FGloamItem Coat = GloamRulesInner::PlainItem(TEXT("BoilerplateCoat"), 20);
	const FGloamItem Maul = GloamRulesInner::PlainItem(TEXT("ClapperMaul"), 20);
	TestTrue(TEXT("the porters bring a second hand, once they are warm"), GloamHome::MoreHands(Porters) == 1 && GloamHome::MoreHands(With(TEXT("Dunns"))) == 0 && GloamHome::MoreHands(Nobody) == 0);
	TestTrue(TEXT("armor is raised for less, weapons are not"), GloamErrands::RaiseCost(Smith, Coat, 30) < GloamErrands::RaiseCost(Nobody, Coat, 30) && GloamErrands::RaiseCost(Smith, Maul, 30) == GloamErrands::RaiseCost(Nobody, Maul, 30));
	TestTrue(TEXT("Jory rings from the first day and hears a second vow when he is warm"), GloamHome::BossWeak(With(TEXT("Jory"))) > 0.f && GloamHome::MoreVows(With(TEXT("Jory"))) == 0 && GloamHome::MoreVows(With(TEXT("Jory"), GloamHome::SecondFrom)) == 1);
	TestNull(TEXT("KeepPower"), GloamHome::Giver(TEXT("KeepPower")));
	TestTrue(TEXT("an empty house changes nothing"), GloamHome::MoreBrews(Nobody) == 0 && GloamHome::GoalOf(Nobody, 20) == 20 && GloamHome::RoomLight(Nobody, 0.4f) == 0.4f && GloamHome::BossWeak(Nobody) == 0.f
		&& GloamHome::BarrelsAtBoss(Nobody) == 0 && GloamHome::OpenFloor(Nobody) == 0 && GloamHome::DishLine(Nobody).Value == 0.f && GloamHome::GiftsNow(Nobody).Num() == 0);

	// Dov: the road that was taken away is the one that is not offered any more, and not twice.
	{
		FGloamHeroSave Hero = With(TEXT("Dov"));
		GloamChart::Roll(Hero, 3, 3);
		TestTrue(TEXT("a chart to swap on"), GloamChart::IsOpen(Hero) && GloamHome::CanSwapRoad(Hero));
		const EGloamRoad Off = Hero.Chart.Offers[1];
		const EGloamRoad New = GloamHome::RoadInstead(Hero, Off);
		const int32 Before = Hero.Chart.Offers.Num();
		TestTrue(TEXT("swapped"), New != Off && GloamHome::SwapRoad(Hero, Off) && Hero.Chart.Offers.Contains(New) && !Hero.Chart.Offers.Contains(Off) && Hero.Chart.Offers.Num() == Before);
		TestFalse(TEXT("once a descent"), GloamHome::SwapRoad(Hero, New));
		GloamHome::EndDescent(Hero);
		TestTrue(TEXT("again after a boss"), GloamHome::IsReady(Hero, TEXT("SwapRoad")));
		FGloamHeroSave Warm = With(TEXT("Dov"), 2);
		Warm.Chart.bCrossed = true;
		TestTrue(TEXT("a crossing forgiven, once"), GloamHome::KeepReward(Warm) && !Warm.Chart.bCrossed);
		Warm.Chart.bCrossed = true;
		TestFalse(TEXT("not twice"), GloamHome::KeepReward(Warm));
	}
	// Grist: three for one and two for one, never tokens.
	{
		FGloamHeroSave Hero = With(TEXT("Grist"));
		EGloamPart Regions[2] = { EGloamPart::None, EGloamPart::None };
		EGloamPart Boss = EGloamPart::None;
		for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
		{
			const EGloamPart Part = static_cast<EGloamPart>(Index);
			if (GloamParts::GroupOf(Part) == GloamParts::EGroup::Region) { if (Regions[0] == EGloamPart::None) { Regions[0] = Part; } else if (Regions[1] == EGloamPart::None) { Regions[1] = Part; } }
			if (GloamParts::GroupOf(Part) == GloamParts::EGroup::Boss && Boss == EGloamPart::None) { Boss = Part; }
		}
		GloamParts::Add(Hero, Regions[0], 7);
		if (Boss != EGloamPart::None) { GloamParts::Add(Hero, Boss, 5); TestFalse(TEXT("no tokens"), GloamHome::Trade(Hero, Boss, Regions[1]) || GloamHome::Trade(Hero, Regions[0], Boss)); }
		TestTrue(TEXT("twice"), GloamHome::Trade(Hero, Regions[0], Regions[1]) && GloamHome::Trade(Hero, Regions[0], Regions[1]));
		TestFalse(TEXT("one is left, too few"), GloamHome::Trade(Hero, Regions[0], Regions[1]));
		TestTrue(TEXT("nothing lost"), GloamParts::Have(Hero, Regions[0]) == 1 && GloamParts::Have(Hero, Regions[1]) == 2);
		Hero.Home.People[0].Step = 2;
		TestTrue(TEXT("two for one, and back again never wins"), GloamHome::TradePrice(Hero) == 2 && GloamHome::Trade(Hero, Regions[1], Regions[0]) && GloamParts::Have(Hero, Regions[0]) == 2);
	}
	// Tam cooks once, and it is over with the boss.
	{
		FGloamHeroSave Hero = With(TEXT("Tam"));
		TestFalse(TEXT("not on the card"), GloamHome::Cook(Hero, TEXT("Whale")));
		TestTrue(TEXT("cooked"), GloamHome::Cook(Hero, TEXT("Skate")) && GloamHome::DishLine(Hero).Stat == EGloamStat::MoveSpeed);
		TestFalse(TEXT("one dish"), GloamHome::Cook(Hero, TEXT("Eel")));
		GloamHome::EndDescent(Hero);
		TestTrue(TEXT("eaten"), GloamHome::DishLine(Hero).Value == 0.f && GloamHome::IsReady(Hero, TEXT("Dish")));
	}
	// Sark lends, and takes a fifth more; who cannot pay goes on owing, and never below nothing.
	{
		FGloamHeroSave Hero = With(TEXT("Sark"), 2);           // her first service is the second debt, once the crossings are there
		const int32 Before = Hero.Filings;
		const int32 Loan = GloamHome::LoanOf(Hero);
		TestTrue(TEXT("a loan"), Loan > 0 && GloamHome::Borrow(Hero) && Hero.Filings == Before + Loan);
		TestFalse(TEXT("no second one"), GloamHome::Borrow(Hero));
		Hero.Filings = 10;
		GloamHome::EndDescent(Hero);
		TestTrue(TEXT("the rest is still owed"), Hero.Filings == 0 && Hero.Home.Owing > 0 && GloamHome::LoanOf(Hero) == 0 && Hero.Home.People[0].Due < 0);
		Hero.Filings = Before + Loan;
		const int32 Rest = Hero.Home.Owing;
		GloamHome::EndDescent(Hero);
		TestTrue(TEXT("paid"), Hero.Home.Owing == 0 && Hero.Filings == Before + Loan - Rest);
	}
	// Mirelle: the two lines are on the table before one is chosen, and stay there.
	{
		int32 Same = 0;
		for (int32 Seed = 0; Seed < 200; ++Seed)
		{
			FGloamHeroSave Hero = With(TEXT("Mirelle"), 2, Seed);
			FRandomStream Rng(Seed);
			Hero.Pack.Add(GloamRules::RollItem(Rng, 11, EGloamRarity::Gilded, EGloamSlot::None, Hero.HeroClass));
			Hero.Pack.Add(GloamRules::RollItem(Rng, 11, EGloamRarity::Etched, EGloamSlot::None, Hero.HeroClass));
			Hero.Filings = 1000000;
			const int32 Lines = Hero.Pack[0].Affixes.Num();
			if (Lines == 0) { continue; }
			const FGloamAffix Was = Hero.Pack[0].Affixes[0];
			const int32 Price = GloamHome::LinesPrice(Hero, 0, 0);
			if (!GloamHome::LayLines(Hero, 0, 0)) { TestTrue(TEXT("lines laid"), false); continue; }
			const FGloamAffix One = GloamHome::LineOffer(Hero, 1);
			const FGloamAffix Two = GloamHome::LineOffer(Hero, 2);
			FGloamHeroSave Loaded = Hero;
			GloamHome::Repair(Loaded);
			const FGloamAffix OneAgain = GloamHome::LineOffer(Loaded, 1);
			if (OneAgain.Stat != One.Stat || OneAgain.Value != One.Value) { TestTrue(TEXT("loading again shows the same two"), false); }
			if (One.Stat == Two.Stat) { ++Same; }
			TestTrue(TEXT("paid, and nothing else can be laid"), Hero.Filings == 1000000 - Price && GloamHome::LinesPrice(Hero, 1, 0) == 0 && GloamHome::DearPrice(Hero, 0) == 0);
			const int32 Take = Seed % 3;
			// Paid is paid: it can be chosen when she has turned cool, and when she has gone.
			if (Seed / 3 % 3 == 1) { Hero.Home.People[0].Step = -2; }
			if (Seed / 3 % 3 == 2) { GloamHome::SendOn(Hero, TEXT("Mirelle")); }
			TestTrue(TEXT("chosen"), GloamHome::ChooseLine(Hero, Take));
			const FGloamAffix Now = Hero.Pack[0].Affixes[0];
			const FGloamAffix& Meant = Take == 0 ? Was : Take == 1 ? One : Two;
			if (Now.Stat != Meant.Stat || Now.Value != Meant.Value || Hero.Pack[0].Affixes.Num() != Lines || Hero.Pack[0].Rerolls != 1) { TestTrue(TEXT("got what was chosen"), false); }
			TestFalse(TEXT("chosen once"), GloamHome::ChooseLine(Hero, 1));
		}
		AddInfo(FString::Printf(TEXT("Mirelle's two lines were of one kind in %d of 200"), Same));
		TestTrue(TEXT("two lines are two kinds"), Same < 10);
		FGloamHeroSave Hero = With(TEXT("Mirelle"), 2);
		FRandomStream Rng(6);
		Hero.Pack.Add(GloamRules::RollItem(Rng, 11, EGloamRarity::Etched, EGloamSlot::None, Hero.HeroClass));
		Hero.Pack.Add(GloamRules::RollItem(Rng, 11, EGloamRarity::Etched, EGloamSlot::None, Hero.HeroClass));
		Hero.Pack[1].bLocked = true;
		TestEqual(TEXT("nothing that is locked"), GloamHome::DearPrice(Hero, 1), 0);
		const int32 Worth = GloamHome::DearPrice(Hero, 0);
		TestTrue(TEXT("three times the worth"), Worth == 3 * GloamErrands::SalvageWorth(Hero, Hero.Pack[0]));
		const int32 Had = Hero.Filings;
		TestTrue(TEXT("sold"), GloamHome::SellDear(Hero, 0) && Hero.Filings == Had + Worth && !Hero.Pack[0].IsValid());
		TestFalse(TEXT("one thing"), GloamHome::SellDear(Hero, 1));
	}
	// Una raises a thing: every line keeps its place in its range.
	{
		FGloamHeroSave Hero = With(TEXT("Una"), 2);
		Hero.DeepestFloor = 40;
		FRandomStream Rng(8);
		Hero.Pack.Add(GloamRules::RollItem(Rng, 12, EGloamRarity::Gilded, EGloamSlot::None, Hero.HeroClass));
		const int32 Lines = Hero.Pack[0].Affixes.Num();
		TestTrue(TEXT("raised for nothing"), GloamHome::RaiseFree(Hero, 0) && Hero.Pack[0].ItemLevel == 40 && Hero.Pack[0].Affixes.Num() == Lines && Hero.Filings == 5000);
		TestFalse(TEXT("once"), GloamHome::RaiseFree(Hero, 0));
	}
	// Bettany, Nineteen, Pallas, Weir, Perrin, Thessa.
	{
		FGloamHeroSave Hero = With(TEXT("Bettany"), 2);        // her first is the fourth card of the habits
		FRandomStream Rng(2);
		Hero.Contracts.Add(GloamRules::RollContract(Rng, Hero));
		TestTrue(TEXT("a contract struck out, once"), GloamHome::StrikeContract(Hero, 0) && !GloamHome::StrikeContract(Hero, 0) && Hero.Contracts[0].Kind != EGloamContract::None);
		FGloamHeroSave Usher = With(TEXT("Nineteen"), 2);
		const EGloamPart Part = GloamHome::FormPart(Usher);
		TestTrue(TEXT("a form"), Part != EGloamPart::None && GloamHome::FillForm(Usher) == 5 && GloamParts::Have(Usher, Part) == 5 && GloamHome::FillForm(Usher) == 0);
		FGloamHeroSave Doctor = With(TEXT("Pallas"), 2);
		TestTrue(TEXT("the first fall is free, the second not"), GloamHome::LossOfFall(Doctor, 0.1f) == 0.f && GloamHome::LossOfFall(Doctor, 0.1f) == 0.1f);
		TestTrue(TEXT("a quarter less"), GloamHome::GoalOf(With(TEXT("Weir"), 2), 20) == 15 && GloamHome::GoalOf(With(TEXT("Weir"), 2), 1) == 1);
		const int32 Open = GloamHome::OpenFloor(With(TEXT("Perrin"), 2));
		TestTrue(TEXT("a floor before the boss"), Open >= 1 && Open < GloamConst::BossEvery);
		TestTrue(TEXT("half of the dark"), FMath::Abs(GloamHome::RoomLight(With(TEXT("Thessa")), 0.5f) - 0.75f) < 0.001f && GloamHome::RoomLight(With(TEXT("Thessa")), 1.f) == 1.f);
		int32 Held = 0;
		const int32 WasThere = GloamHome::IsProvided(TEXT("FalsePapers")) ? 1 : 0;
		GloamHome::Provide(TEXT("FalsePapers"));
		for (int32 Descent = 0; Descent < 30; ++Descent) { FGloamHeroSave One = With(TEXT("Nineteen")); One.Home.Descent = Descent; Held += GloamHome::PapersHold(One) ? 1 : 0; }
		TestEqual(TEXT("papers hold in ten of thirty descents"), Held, 10);
		AddInfo(FString::Printf(TEXT("the side for the false papers was %s there before this test"), WasThere ? TEXT("already") : TEXT("not")));
	}
	// Coming home: once a visit, and the Passenger never takes anything.
	{
		int32 Busy = 0;
		for (int32 Seed = 0; Seed < 300; ++Seed)
		{
			FGloamHeroSave Hero = With(TEXT("Passenger"), 2, Seed);
			FRandomStream Rng(Seed);
			Hero.Lenses.Add(GloamRules::RollLens(Rng, 11, 0.f));
			Hero.Contracts.Add(GloamRules::RollContract(Rng, Hero));
			Hero.Home.Owing = Seed % 3 == 0 ? 100 : 0;
			FGloamHeroSave Was = Hero;
			GloamHome::CameHome(Hero);
			int32 Parts = 0, PartsWere = 0;
			for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index) { Parts += GloamParts::Have(Hero, static_cast<EGloamPart>(Index)); PartsWere += GloamParts::Have(Was, static_cast<EGloamPart>(Index)); }
			if (Hero.Filings < Was.Filings || Parts < PartsWere || Hero.Lenses[0].Quality < Was.Lenses[0].Quality || Hero.Home.Owing > Was.Home.Owing || Hero.Xp < Was.Xp || Hero.Level != Was.Level || Hero.Contracts[0].Have < Was.Contracts[0].Have) { TestTrue(TEXT("nothing gets worse"), false); }
			const int32 Changes = (Hero.Filings != Was.Filings ? 1 : 0) + (Parts != PartsWere ? 1 : 0) + (Hero.Lenses[0].Quality != Was.Lenses[0].Quality ? 1 : 0) + (Hero.Home.Owing != Was.Home.Owing ? 1 : 0)
				+ (Hero.Xp != Was.Xp ? 1 : 0) + (Hero.Contracts[0].Have != Was.Contracts[0].Have ? 1 : 0) + (Hero.Home.MoreTonics != Was.Home.MoreTonics ? 1 : 0);
			Busy += Changes == 2 ? 1 : 0;
			const FGloamHeroSave Then = Hero;
			GloamHome::CameHome(Hero);
			TestTrue(TEXT("once a visit"), Then.Filings == Hero.Filings && Then.Home.MoreTonics == Hero.Home.MoreTonics);
		}
		TestEqual(TEXT("two changes at step 2"), Busy, 300);
		FGloamHeroSave Boy = With(TEXT("Tam"), 2);
		TestTrue(TEXT("the net is loud"), GloamHome::CameHome(Boy).Contains(TEXT("Net")));
	}
	// Nim.
	{
		TMap<FName, int32> Kinds;
		for (int32 Seed = 0; Seed < 200; ++Seed)
		{
			FGloamHeroSave Hero = With(TEXT("Nim"), 2, Seed);
			const TArray<GloamHome::FGift> Gifts = GloamHome::GiftsNow(Hero);
			if (Gifts.Num() != 2 || Gifts[0].Id == Gifts[1].Id) { TestTrue(TEXT("two different gifts"), false); continue; }
			++Kinds.FindOrAdd(Gifts[0].Id);
			TestTrue(TEXT("one is taken, the other is gone"), GloamHome::TakeGift(Hero, Seed % 2) && GloamHome::GiftsNow(Hero).Num() == 0);
			++Hero.MooringVisits;
			TestEqual(TEXT("and there are others next time"), GloamHome::GiftsNow(Hero).Num(), 2);
		}
		TestEqual(TEXT("four kinds"), Kinds.Num(), 4);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHomeHappeningsTest, "Gloamdelve.Home.Happenings", HomeTestFlags)
bool FGloamHomeHappeningsTest::RunTest(const FString&)
{
	for (const GloamHappenings::FRow& Row : GloamHappenings::Rows())
	{
		FGloamHeroSave Hero = NewHero(8);
		Hero.CurrentFloor = Hero.DeepestFloor = 21;
		Hero.Home.Descent = 9;
		for (const FName& Id : Row.Who) { FGloamHomePerson& One = Hero.Home.People.AddDefaulted_GetRef(); One.Id = Id; One.Where = GloamHome::LivesHere; }
		TestTrue(TEXT("may happen"), GloamHappenings::MayHappen(Hero, Row));
		if (Row.Who.Num() > 0) { FGloamHeroSave Alone = Hero; Alone.Home.People.Empty(); TestFalse(TEXT("not without them"), GloamHappenings::MayHappen(Alone, Row)); }
		for (int32 Which = 0; Which < Row.Answers.Num(); ++Which)
		{
			FGloamHeroSave Rich = Hero;
			Rich.Filings = 100000;
			for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index) { GloamParts::Add(Rich, static_cast<EGloamPart>(Index), 50); }
			Rich.Home.Event = Row.Id;
			TestFalse(TEXT("the page says what it does"), GloamHappenings::WhatItDoes(Rich, Row.Answers[Which]).IsEmpty());
			TestTrue(TEXT("can be paid"), GloamHappenings::Answer(Rich, Which) && Rich.Home.Event.IsNone());
			TestFalse(TEXT("answered once"), GloamHappenings::Answer(Rich, Which));
			FGloamHeroSave Poor = Hero;
			Poor.Filings = 0;
			Poor.Home.Event = Row.Id;
			const bool bCould = GloamHappenings::CanAnswer(Poor, Which);
			GloamHappenings::Answer(Poor, Which);
			if (Poor.Filings < 0 || (!bCould && Poor.Home.Event != Row.Id)) { TestTrue(TEXT("nobody pays what he does not have"), false); }
		}
		// Whoever has nothing at all is never stuck with a question.
		FGloamHeroSave Poor = Hero;
		Poor.Filings = 0;
		Poor.Home.Event = Row.Id;
		bool bWay = GloamHappenings::CanAnswer(Poor, GloamHappenings::LetItBe);
		for (int32 Which = 0; Which < Row.Answers.Num(); ++Which) { bWay |= GloamHappenings::CanAnswer(Poor, Which); }
		TestTrue(FString::Printf(TEXT("%s: a way out for the poor"), *Row.Id.ToString()), bWay);
	}
	// An empty house: at least fifteen returns before one comes again.
	for (int32 Seed = 0; Seed < 60; ++Seed)
	{
		FGloamHeroSave Hero = NewHero(Seed);
		TArray<FName> Told;
		for (int32 Descent = 1; Descent <= 60; ++Descent)
		{
			Hero.Home.Descent = Descent;
			if (!GloamHappenings::Deal(Hero)) { TestTrue(TEXT("something always happens"), false); break; }
			const int32 At = Told.FindLast(Hero.Home.Event);
			// The first weeks have thirteen tales only: then the oldest one comes.
			if (At != INDEX_NONE && Told.Num() - At < 13) { TestTrue(FString::Printf(TEXT("again after %d"), Told.Num() - At), false); }
			Told.Add(Hero.Home.Event);
			Hero.Home.Event = NAME_None;
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHomeCabinTest, "Gloamdelve.Home.The cabin", HomeTestFlags)
bool FGloamHomeCabinTest::RunTest(const FString&)
{
	FGloamHeroSave Hero = NewHero(17);
	Hero.CurrentFloor = Hero.DeepestFloor = 6;
	TestFalse(TEXT("no cabin before the first boss"), GloamCabin::Grow(Hero));
	Hero.BossesFelled = 1;
	TestTrue(TEXT("three things and they stand"), GloamCabin::Grow(Hero) && Hero.Home.Things.Num() == 3 && Hero.Home.Standing.Num() == 3 && GloamCabin::Unpicked(Hero) == 3);
	const EGloamFoeKind Bosses[] = { EGloamFoeKind::OldMeridian, EGloamFoeKind::Underbloom, EGloamFoeKind::Lampwright, EGloamFoeKind::MotherNacre, EGloamFoeKind::ChoirmasterEbb, EGloamFoeKind::OrphanEngine, EGloamFoeKind::MayorOfTin, EGloamFoeKind::TheDream };
	for (const EGloamFoeKind Boss : Bosses)
	{
		const FName Trophy = GloamCabin::TrophyOf(Boss);
		TestTrue(TEXT("a trophy with a name"), GloamCabin::Hang(Hero, Trophy) && !GloamCabin::TrophyName(Trophy).IsEmpty());
		TestFalse(TEXT("each once"), GloamCabin::Hang(Hero, Trophy));
	}
	TestTrue(TEXT("eight trophies, nine things; the tenth waits for bosses of later rounds"), Hero.Home.Things.Num() == 9 && GloamCabin::NextAt(Hero) == 10);
	TestTrue(TEXT("no trophy of a small foe"), GloamCabin::TrophyOf(EGloamFoeKind::Count).IsNone());
	Hero.Home.Trophies.Add(TEXT("SomebodyLater"));
	Hero.Home.Trophies.Add(TEXT("AndAnother"));
	GloamCabin::Grow(Hero);
	TestEqual(TEXT("all ten"), Hero.Home.Things.Num(), 10);

	for (const GloamCabin::FThing& Row : GloamCabin::Things())
	{
		if (!GloamCabin::Stands(Hero, Row.Id)) { TestTrue(TEXT("put up in the first place"), GloamCabin::Stand(Hero, Row.Id, 0)); }
		for (const GloamCabin::FAnswer& Answer : Row.Answers)
		{
			// The radio says one floor and keeps to it; a new one is heard only after the picks of the last descent are gone.
			if (Row.Id == FName(TEXT("Radio"))) { Hero.Home.Picks.Remove(Row.Id); }
			TestTrue(TEXT("picked"), GloamCabin::Pick(Hero, Row.Id, Answer.Id) && GloamCabin::Picked(Hero, Row.Id) == Answer.Id);
			TestFalse(TEXT("has words"), GloamCabin::AnswerText(Hero, Row, Answer).IsEmpty());
		}
		TestTrue(TEXT("not what it does not offer"), !GloamCabin::Pick(Hero, Row.Id, TEXT("Nonsense")));
		if (Row.Id == FName(TEXT("Strongbox"))) { continue; }
		TestTrue(TEXT("comes true once"), GloamCabin::Spend(Hero, Row.Id) && !GloamCabin::Spend(Hero, Row.Id) && GloamCabin::Picked(Hero, Row.Id).IsNone());
		const TArray<FName>& Standing = Hero.Home.Standing;
		TestTrue(TEXT("what was used stays where it is"), !GloamCabin::PutAway(Hero, Row.Id) && Standing.Contains(Row.Id));
		GloamHome::EndDescent(Hero);
		GloamCabin::EndDescent(Hero);
		TestTrue(TEXT("a new choice for the next descent"), GloamCabin::MayPick(Hero, Row.Id));
	}
	// Three choices of the map table are three rooms, others next time.
	int32 Others = 0;
	for (int32 Descent = 0; Descent < 50; ++Descent)
	{
		Hero.Home.Descent = Descent;
		const FName A = GloamCabin::RoomFor(Hero, TEXT("A"));
		TestTrue(TEXT("three rooms"), !A.IsNone() && A != GloamCabin::RoomFor(Hero, TEXT("B")) && A != GloamCabin::RoomFor(Hero, TEXT("C")) && !GloamCabin::RoomName(A).IsEmpty());
		Hero.Home.Descent = Descent + 1;
		Others += GloamCabin::RoomFor(Hero, TEXT("A")) != A ? 1 : 0;
	}
	TestTrue(TEXT("mostly others in the next descent"), Others > 40);

	// The strongbox: never makes money out of moving money about.
	FGloamHeroSave Rich = NewHero(5);
	Rich.BossesFelled = 1;
	Rich.Home.Things = Rich.Home.Standing = { TEXT("Strongbox") };
	Rich.Filings = 6000;
	TestTrue(TEXT("half"), GloamCabin::Pick(Rich, TEXT("Strongbox"), TEXT("Half")) && Rich.Filings == 3000 && Rich.Home.Banked == 3000);
	TestTrue(TEXT("rather a tenth"), GloamCabin::Pick(Rich, TEXT("Strongbox"), TEXT("Some")) && Rich.Filings == 5400 && Rich.Home.Banked == 600);
	TestTrue(TEXT("taken back"), GloamCabin::Pick(Rich, TEXT("Strongbox"), NAME_None) && Rich.Filings == 6000 && Rich.Home.Banked == 0);
	GloamCabin::Pick(Rich, TEXT("Strongbox"), TEXT("Half"));
	GloamHome::EndDescent(Rich);
	GloamCabin::EndDescent(Rich);
	TestTrue(TEXT("a sixth more"), Rich.Filings == 6500 && Rich.Home.Banked == 0);

	// The tackle box: six finds.
	FGloamHeroSave Fisher = NewHero(6);
	Fisher.Home.Things = Fisher.Home.Standing = { TEXT("TackleBox") };
	GloamCabin::Pick(Fisher, TEXT("TackleBox"), TEXT("Region"));
	const EGloamPart Region = GloamParts::OfRegion(EGloamBiome::DrownedHalls);
	int32 Doubled = 0;
	for (int32 Find = 0; Find < 10; ++Find) { if (GloamCabin::Doubles(Fisher, Region) != EGloamPart::None) { ++Doubled; GloamCabin::NoteDouble(Fisher); } }
	TestTrue(TEXT("six finds"), Doubled == GloamCabin::DoubledFinds && Fisher.Home.Spent.Num() == 1);
	{
		FGloamHeroSave Listener = NewHero(5);
		Listener.Home.Things = { TEXT("Radio") };
		TestTrue(TEXT("the radio is asked once"), GloamCabin::Stand(Listener, TEXT("Radio"), 0) && GloamCabin::Pick(Listener, TEXT("Radio"), TEXT("Two")) && !GloamCabin::Pick(Listener, TEXT("Radio"), TEXT("Three")));
		GloamCabin::PutAway(Listener, TEXT("Radio"));
		GloamCabin::Stand(Listener, TEXT("Radio"), 0);
		TestTrue(TEXT("carrying it out and in again does not change that"), GloamCabin::Picked(Listener, TEXT("Radio")) == FName(TEXT("Two")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHomeAshoreTest, "Gloamdelve.Home.Heroes ashore", HomeTestFlags)
bool FGloamHomeAshoreTest::RunTest(const FString&)
{
	TArray<FGloamAshore> All;
	TArray<FGloamHeroSave> Heroes;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		FGloamHeroSave One = NewHero(Index);
		One.Level = 40 + Index;
		One.HeroName = FString::Printf(TEXT("Hero %d"), Index);
		One.HeroClass = static_cast<EGloamHeroClass>(Index % GloamCount<EGloamHeroClass>());
		Heroes.Add(One);
	}
	FGloamHeroSave Young = NewHero(40);
	FText Why;
	TestTrue(TEXT("not before 40"), !GloamAshore::MaySettle(All, Young, &Why) && !Why.IsEmpty());
	for (int32 Index = 0; Index < 3; ++Index) { TestTrue(TEXT("settled"), GloamAshore::Settle(All, Heroes[Index], TEXT("Diver"), Index == 1 ? FName(TEXT("Oath")) : FName(NAME_None))); }
	TestFalse(TEXT("at most three"), GloamAshore::Settle(All, Heroes[3]));
	TestFalse(TEXT("nobody twice"), GloamAshore::MaySettle(All, Heroes[0]));
	TestEqual(TEXT("cards for new heroes, no two alike"), GloamAshore::Cards(All).Num(), 2);
	TestTrue(TEXT("he comes back, and there is room again"), GloamAshore::ComeBack(All, Heroes[1].Id) && All.Num() == 2 && GloamAshore::Settle(All, Heroes[3]));
	TArray<FGloamAshore> Twice = All;
	Twice.Append(All);
	GloamAshore::Repair(Twice);
	TestEqual(TEXT("mended"), Twice.Num(), 3);

	// Each class does something, once a descent for each hero.
	const TCHAR* Classes[] = { TEXT("Wizard"), TEXT("Bellwarden"), TEXT("Harrier"), TEXT("Wickblade"), TEXT("Clockwright"), TEXT("Scrivener"), TEXT("Stillkeeper") };
	for (const TCHAR* Class : Classes)
	{
		FGloamAshore One;
		One.Id = FGuid::NewGuid();
		One.Class = Class;
		FGloamHeroSave Guest = With(TEXT("Hanne"));
		Guest.Id = FGuid::NewGuid();
		FRandomStream Rng(3);
		Guest.Lenses.Add(GloamRules::RollLens(Rng, 5, 0.f));
		Guest.Lenses[0].Quality = 1;
		FText Line;
		const FString Name = FString(Class);
		TestTrue(Name + TEXT(" helps"), GloamAshore::Help(One, Guest, Line) && !Line.IsEmpty());
		TestFalse(Name + TEXT(" once"), GloamAshore::Help(One, Guest, Line));
		TestFalse(Name + TEXT(" says why not"), GloamAshore::MayHelp(One, Guest, &Why) || Why.IsEmpty());
		GloamHome::EndDescent(Guest);
		TestTrue(Name + TEXT(" again after a boss"), GloamAshore::MayHelp(One, Guest));
	}
	FGloamAshore Strange;
	Strange.Id = FGuid::NewGuid();
	Strange.Class = TEXT("ClassOfRoundTwenty");
	TestTrue(TEXT("a class nobody knows does nothing"), !GloamAshore::MayHelp(Strange, Heroes[0]) && GloamAshore::ClassOf(Strange) == EGloamHeroClass::Count && !GloamAshore::Offers(Strange).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHomeBoxingTest, "Gloamdelve.Home.A bout with Bo", HomeTestFlags)
bool FGloamHomeBoxingTest::RunTest(const FString&)
{
	using namespace GloamBoxing;
	int32 Blows = 0, Openings = 0, Reached = 0;
	{
		using namespace GloamHomeTestsLocal;
		FGloamHeroSave Hero = With(TEXT("Bo"));
		TestTrue(TEXT("no hard bout for a stranger"), !GloamHome::BeginBout(Hero, true));
		TestTrue(TEXT("one bout a descent"), GloamHome::BeginBout(Hero, false) && !GloamHome::BeginBout(Hero, false));
		GloamHome::EndDescent(Hero);
		GloamHome::StateOf(Hero, TEXT("Bo"))->Step = GloamHome::SecondFrom;
		TestTrue(TEXT("a hard one for a friend, and then no plain one"), GloamHome::BeginBout(Hero, true) && !GloamHome::BeginBout(Hero, false));
		const int32 Had = Hero.Filings;
		bool bLens = false;
		const int32 Purse = GloamHome::WinBout(Hero, true, bLens);
		TestTrue(TEXT("the prize"), Purse > 0 && Hero.Filings == Had + Purse && bLens && Hero.Lenses.Num() == 1);
	}
	float Least = 100.f, Long = 0.f;
	for (int32 Seed = 0; Seed < 300; ++Seed)
	{
		const bool bHard = Seed % 2 == 1;
		const TArray<FBlow> Bout = Plan(Seed, bHard);
		TestEqual(TEXT("three rounds"), Bout.Num(), Rounds * BlowsOfRound(bHard));
		// A hero at 500 cm/s who needs half a second to understand each mark, stepping out by the shortest way.
		FVector Hero(180.0, 0.0, 0.0);
		const FVector Bo = FVector::ZeroVector;
		FScore Score;
		float Seconds = 0.f;
		for (const FBlow& Blow : Bout)
		{
			Seconds += Blow.Seconds + Blow.Rest;
			const float Way = (Blow.Seconds - React) * Pace;
			const FVector Mark = Hero;
			if (Blow.What == EBlow::Open)
			{
				++Openings;
				++Score.Openings;
				// Towards Bo as far as it goes, and stop at arm's length.
				const double Far = Hero.Size2D();
				const double Near = FMath::Max(Far - Way, 90.0);
				Hero = Hero * (Near / Far);
				if (Hero.Size2D() <= OpenReach) { ++Score.Used; ++Reached; }
				continue;
			}
			++Blows;
			Least = FMath::Min(Least, Blow.Seconds);
			TestTrue(TEXT("half a second and the way out"), Blow.Seconds >= LeastSeconds(Blow.What, Blow.Size));
			const FVector Out = Hero.GetSafeNormal2D();
			const FVector Side(-Out.Y, Out.X, 0.0);
			if (Blow.What == EBlow::Round) { Hero += Out * FMath::Max(0.0, FMath::Min(double(Way), Blow.Size + HeroWide + 1.0 - Hero.Size2D())); }
			else { Hero += Side * FMath::Min(double(Way), Blow.Size + HeroWide + 1.0); }
			if (Lands(Blow, Bo, Mark, Hero)) { ++Score.Struck; }
			if (Hero.Size2D() > RingWide) { TestTrue(TEXT("the ring is wide enough"), false); }
			// In the rest he drifts back towards Bo.
			const double Back = FMath::Max(120.0, Hero.Size2D() - Blow.Rest * Pace);
			Hero = Hero.GetSafeNormal2D() * FMath::Min(Back, Hero.Size2D());
		}
		if (Score.Struck > 0) { TestTrue(FString::Printf(TEXT("bout %d: struck %d times though he did all he could"), Seed, Score.Struck), false); }
		if (!HasWon(Score, bHard)) { TestTrue(FString::Printf(TEXT("bout %d: %d of %d openings"), Seed, Score.Used, Score.Openings), false); }
		Long = FMath::Max(Long, Seconds);
	}
	FScore Out;
	Out.Struck = MostStruck + 1;
	Out.Used = Out.Openings = 9;
	TestTrue(TEXT("four blows and he is out"), IsOut(Out) && !HasWon(Out, false));
	AddInfo(FString::Printf(TEXT("%d blows in 300 bouts, the shortest warning %.2f s; %d of %d openings reached; the longest bout %.0f s"), Blows, Least, Reached, Openings, Long));
	return true;
}

#endif
