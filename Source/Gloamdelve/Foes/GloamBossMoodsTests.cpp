// Measures how different the fights with a boss are, and whether every written pattern leaves a way out: Gloamdelve.Foes.BossFights,
// Gloamdelve.Foes.BossPatterns. Neither needs a world.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamBossMoods.h"
#include "GloamFoeTools.h"

namespace GloamBossMoodsTestLocal
{
	const EGloamFoeKind Everyone[] = { EGloamFoeKind::OldMeridian, EGloamFoeKind::Underbloom, EGloamFoeKind::Lampwright,
		EGloamFoeKind::MotherNacre, EGloamFoeKind::ChoirmasterEbb, EGloamFoeKind::OrphanEngine, EGloamFoeKind::MayorOfTin, EGloamFoeKind::TheDream };

	FString NameOf(EGloamFoeKind Kind) { return StaticEnum<EGloamFoeKind>()->GetNameStringByValue(static_cast<int64>(Kind)); }

	FString KeyOf(const TArray<int32>& Moves)
	{
		FString Key;
		for (const int32 Move : Moves) { Key += FString::Printf(TEXT("%d,"), Move); }
		return Key;
	}

	struct FScored
	{
		EGloamFoeKind Kind;
		float Body;                 // radius
		int32 Move;
	};

	// Those that are made of marks. The thrown ones are checked by the arithmetic in GloamBossMoods.cpp only.
	const FScored Scored[] = {
		{ EGloamFoeKind::OldMeridian, 120.f, GloamBossMove::DayLine }, { EGloamFoeKind::OldMeridian, 120.f, GloamBossMove::PlumbSpiral },
		{ EGloamFoeKind::OldMeridian, 120.f, GloamBossMove::Vault }, { EGloamFoeKind::Underbloom, 170.f, GloamBossMove::Thorns },
		{ EGloamFoeKind::Underbloom, 170.f, GloamBossMove::RootFork }, { EGloamFoeKind::Underbloom, 170.f, GloamBossMove::LeafWheel },
		{ EGloamFoeKind::Lampwright, 90.f, GloamBossMove::LampSkip }, { EGloamFoeKind::Lampwright, 90.f, GloamBossMove::Lash },
		{ EGloamFoeKind::MotherNacre, 170.f, GloamBossMove::TideBand }, { EGloamFoeKind::MotherNacre, 170.f, GloamBossMove::PearlCrown },
		{ EGloamFoeKind::MotherNacre, 170.f, GloamBossMove::Prism }, { EGloamFoeKind::ChoirmasterEbb, 80.f, GloamBossMove::Keys },
		{ EGloamFoeKind::ChoirmasterEbb, 80.f, GloamBossMove::Star }, { EGloamFoeKind::OrphanEngine, 170.f, GloamBossMove::Banked },
		{ EGloamFoeKind::OldMeridian, 120.f, GloamBossMove::LiveLevel }, { EGloamFoeKind::Underbloom, 170.f, GloamBossMove::SapFire },
		{ EGloamFoeKind::Lampwright, 90.f, GloamBossMove::OilRing }, { EGloamFoeKind::MotherNacre, 170.f, GloamBossMove::Streams },
		{ EGloamFoeKind::ChoirmasterEbb, 80.f, GloamBossMove::HighTide }, { EGloamFoeKind::OrphanEngine, 170.f, GloamBossMove::Quench },
		{ EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::TramLine }, { EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::ClockHands },
		{ EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::Carousel }, { EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::Overture },
		{ EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::ByLaw }, { EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::March },
		{ EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::WireFall }, { EGloamFoeKind::TheDream, 90.f, GloamBossMove::FoldingWalls },
		{ EGloamFoeKind::TheDream, 90.f, GloamBossMove::OpenDoor }, { EGloamFoeKind::TheDream, 90.f, GloamBossMove::TossedThings },
		{ EGloamFoeKind::TheDream, 90.f, GloamBossMove::Memories }, { EGloamFoeKind::TheDream, 90.f, GloamBossMove::Breath },
		{ EGloamFoeKind::TheDream, 90.f, GloamBossMove::Lullaby },
	};

	bool Touches(const FGloamFuse& Mark, const FVector& Hero)
	{
		if (!Mark.bLane) { return FVector::DistSquared2D(Mark.At, Hero) < FMath::Square(GloamFair::OutOfCircle(Mark.Radius)); }
		return FVector::DistSquared2D(FMath::ClosestPointOnSegment(Hero, Mark.At, Mark.To), Hero) < FMath::Square(GloamFair::OutOfLine(Mark.Radius));
	}

	float LandsAt(const FGloamFuse& Mark) { return Mark.Delay + Mark.Fuse; }

	// The time that is left over for whoever stands in the worst place, looks for half a second and walks straight out.
	float LeastSpare(const TArray<FGloamFuse>& Marks, float Body)
	{
		float Least = 9.f;
		TArray<float> Times;
		for (const FGloamFuse& Mark : Marks)
		{
			if (!Mark.bAtHero) { Times.AddUnique(LandsAt(Mark)); }
		}
		for (const float Time : Times)
		{
			TArray<FGloamFuse> Own;
			TArray<FGloamFuse> Near;            // and what lands so soon after that nobody can wait for it
			float Announced = 0.f;
			for (const FGloamFuse& Mark : Marks)
			{
				if (Mark.bAtHero || FMath::Abs(LandsAt(Mark) - Time) > 0.14f) { continue; }
				Near.Add(Mark);
				if (FMath::Abs(LandsAt(Mark) - Time) > 0.02f) { continue; }
				Own.Add(Mark);
				Announced = FMath::Max(Announced, Mark.Delay);
			}
			auto Struck = [](const TArray<FGloamFuse>& List, const FVector& At)
			{
				return List.ContainsByPredicate([&At](const FGloamFuse& Mark) { return Touches(Mark, At); });
			};
			for (double X = -1300.0; X <= 1300.0; X += 100.0)
			{
				for (double Y = -1300.0; Y <= 1300.0; Y += 100.0)
				{
					const FVector From(X, Y, 0.0);
					if (From.Size2D() < Body + 32.0 || !Struck(Own, From)) { continue; }
					float Way = 0.f;
					for (bool bOut = false; !bOut && Way < 1000.f;)
					{
						Way += 20.f;
						for (int32 Turn = 0; Turn < 24 && !bOut; ++Turn)
						{
							const FVector To = From + GloamFoeTools::Way(Turn * 15.f) * Way;
							bOut = To.Size2D() >= Body + 32.0 && !Struck(Near, To);
						}
					}
					Least = FMath::Min(Least, Time - Announced - GloamFair::FairReaction - Way / GloamFair::WalkSpeed);
				}
			}
		}
		return Least;
	}

	// How many places there are from which no walk at 500 cm/s gets through the whole pattern. Backwards from its end, on a grid.
	int32 DeadPlaces(const TArray<FGloamFuse>& Marks, float Body)
	{
		constexpr int32 Half = 68;
		constexpr int32 Side = 2 * Half + 1;
		constexpr float Cell = 25.f;
		constexpr float Step = Cell / GloamFair::WalkSpeed;
		auto Place = [](int32 X, int32 Y) { return FVector((X - Half) * Cell, (Y - Half) * Cell, 0.0); };
		TArray<uint8> Free;
		Free.Init(1, Side * Side);
		for (int32 i = 0; i < Free.Num(); ++i) { Free[i] = Place(i / Side, i % Side).Size2D() < Body + 32.f ? 0 : 1; }
		TArray<uint8> Safe = Free;
		TArray<uint8> Next;
		float End = 0.f;
		for (const FGloamFuse& Mark : Marks) { End = FMath::Max(End, LandsAt(Mark)); }
		for (int32 Beat = FMath::FloorToInt32(End / Step) + 1; Beat > FMath::FloorToInt32(GloamFair::FairReaction / Step); --Beat)
		{
			Next = Safe;
			for (int32 X = 0; X < Side; ++X)
			{
				for (int32 Y = 0; Y < Side; ++Y)
				{
					const int32 i = X * Side + Y;
					if (Safe[i] || !Free[i]) { continue; }
					Next[i] = (X > 0 && Safe[i - Side]) || (X < Side - 1 && Safe[i + Side]) || (Y > 0 && Safe[i - 1]) || (Y < Side - 1 && Safe[i + 1]) ? 1 : 0;
				}
			}
			Swap(Safe, Next);
			for (const FGloamFuse& Mark : Marks)
			{
				const float Time = LandsAt(Mark);
				if (Mark.bAtHero || Time <= (Beat - 1) * Step || Time > Beat * Step) { continue; }
				for (int32 i = 0; i < Safe.Num(); ++i)
				{
					if (Safe[i] && Touches(Mark, Place(i / Side, i % Side))) { Safe[i] = 0; }
				}
			}
		}
		int32 Dead = 0;
		for (int32 i = 0; i < Safe.Num(); ++i)
		{
			if (Free[i] && !Safe[i] && FMath::Abs(i / Side - Half) < 52 && FMath::Abs(i % Side - Half) < 52) { ++Dead; }
		}
		return Dead;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBossFightsTest, "Gloamdelve.Foes.BossFights", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamBossFightsTest::RunTest(const FString& Parameters)
{
	using namespace GloamBossMoodsTestLocal;
	TestTrue(TEXT("At least six moods"), static_cast<int32>(EGloamBossMood::Count) - 1 >= 6);
	for (int32 i = 1; i < static_cast<int32>(EGloamBossMood::Count); ++i)
	{
		TestFalse(TEXT("Every mood has its line"), GloamBossMoods::MoodLine(static_cast<EGloamBossMood>(i)).IsEmpty());
	}
	const FRandomStream Dice(77);
	for (const EGloamFoeKind Kind : Everyone)
	{
		const FString Name = NameOf(Kind);
		TArray<TArray<int32>> Sets;
		GloamBossMoods::AllSets(Kind, Sets);
		TArray<int32> New;
		GloamBossMoods::NewMoves(Kind, New);
		TestEqual(*(Name + TEXT(": new attacks")), New.Num(), Kind == EGloamFoeKind::MayorOfTin || Kind == EGloamFoeKind::TheDream ? 7 : 4);
		TSet<FString> SetsSeen;
		TSet<FString> PairsSeen;                // set and mood
		TSet<FString> OrdersSeen;               // and the order of all three thirds
		int32 MoodsSeen[static_cast<int32>(EGloamBossMood::Count)] = {};
		int32 Fights = 0;
		int32 SameMood = 0;
		int32 SameSet = 0;
		int32 BadOrder = 0;
		double Shared = 0.0;                    // of the attacks of two fights in a row, how many are in both
		for (int32 Career = 0; Career < 300; ++Career)
		{
			FGloamBossPast Past;
			for (int32 Fight = 0; Fight < 6; ++Fight)
			{
				const FGloamBossPlan Plan = GloamBossMoods::Draw(Dice.RandHelper(1 << 30), Kind, Past);
				++Fights;
				for (int32 Back = 0; Back < 2 && Back < Past.Fights.Num(); ++Back)
				{
					SameMood += Past.Fights[Back].Mood == Plan.Mood ? 1 : 0;
					SameSet += Past.Fights[Back].Moves == Plan.Moves ? 1 : 0;
				}
				if (Past.Fights.Num() > 0)
				{
					int32 Both = 0;
					for (const int32 Move : Plan.Moves) { Both += Past.Fights[0].Moves.Contains(Move) ? 1 : 0; }
					Shared += static_cast<double>(Both) / FMath::Max(Plan.Moves.Num(), 1);
				}
				for (int32 Third = 0; Third < 3; ++Third)
				{
					const TArray<int32>& Round = Plan.Order[Third];
					bool bGood = Round.Num() == Plan.Moves.Num() + 1;
					for (const int32 Move : Plan.Moves) { bGood &= Round.Contains(Move); }
					for (int32 i = 0; i < Round.Num(); ++i) { bGood &= Round[i] != Round[(i + 1) % Round.Num()]; }
					for (int32 Before = 0; Before < Third; ++Before) { bGood &= !GloamBossMoods::SameRound(Round, Plan.Order[Before]); }
					BadOrder += bGood ? 0 : 1;
				}
				++MoodsSeen[static_cast<int32>(Plan.Mood)];
				const FString Set = KeyOf(Plan.Moves);
				const FString Pair = Set + GloamBossMoods::MoodName(Plan.Mood);
				SetsSeen.Add(Set);
				PairsSeen.Add(Pair);
				OrdersSeen.Add(Pair + KeyOf(Plan.Order[0]) + TEXT("|") + KeyOf(Plan.Order[1]) + TEXT("|") + KeyOf(Plan.Order[2]));
				Past.Note(Plan);
			}
		}
		TestEqual(*(Name + TEXT(": a mood of one of the last two fights again")), SameMood, 0);
		TestEqual(*(Name + TEXT(": a set of one of the last two fights again")), SameSet, 0);
		TestEqual(*(Name + TEXT(": an order that repeats an attack, leaves one out or is the one of another third")), BadOrder, 0);
		TestEqual(*(Name + TEXT(": every set comes up")), SetsSeen.Num(), Sets.Num());
		for (int32 i = 1; i < static_cast<int32>(EGloamBossMood::Count); ++i)
		{
			TestTrue(*(Name + TEXT(": every mood comes up")), MoodsSeen[i] > Fights / (4 * static_cast<int32>(EGloamBossMood::Count)));
		}
		TestTrue(*(Name + TEXT(": at least sixty kinds of fight")), PairsSeen.Num() >= 60);
		TestTrue(*(Name + TEXT(": hardly two fights with the same course")), OrdersSeen.Num() > Fights * 95 / 100);
		AddInfo(FString::Printf(TEXT("%s: %d sets of attacks x %d moods, %d of them seen in %d fights, %d different courses. Two fights in a row share %.0f%% of their attacks"),
			*Name, Sets.Num(), static_cast<int32>(EGloamBossMood::Count) - 1, PairsSeen.Num(), Fights, OrdersSeen.Num(), 100.0 * Shared / (Fights - 300)));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBossPatternsTest, "Gloamdelve.Foes.BossPatterns", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamBossPatternsTest::RunTest(const FString& Parameters)
{
	using namespace GloamBossMoodsTestLocal;
	for (const FScored& One : Scored)
	{
		const FString Name = GloamBossMoods::MoveName(One.Kind, One.Move);
		float Spare = 9.f;
		int32 Dead = 0;
		int32 Most = 0;
		float Longest = 0.f;
		for (int32 Stage = 0; Stage < 3; ++Stage)
		{
			const float Said = GloamBossMoods::ScoreSeconds(One.Move, Stage);
			for (int32 Try = 0; Try < 4; ++Try)
			{
				const float Far[] = { One.Body + 40.f, 350.f, 600.f, 900.f };
				const FRandomStream Dice(100 * One.Move + 10 * Stage + Try);
				FGloamScoreIn In;
				In.Body = One.Body;
				In.Stage = Stage;
				const float Yaw = Dice.FRandRange(0.f, 360.f);
				In.Hero = GloamFoeTools::Way(Yaw) * Far[Try];
				TArray<FGloamFuse> Marks;
				GloamBossMoods::Write(One.Move, In, Dice, Marks);
				TestTrue(*(Name + TEXT(": it has marks")), Marks.Num() > 0);
				TestTrue(*(Name + TEXT(": the blow lasts until the last mark has landed")), GloamBossMoods::Length(Marks) <= Said + 0.01f);
				Marks.RemoveAll([](const FGloamFuse& Mark) { return Mark.Lays != EGloamBossFloor::None; });      // water and oil hurt nobody
				TestTrue(*(Name + TEXT(": something of it strikes")), Marks.Num() > 0);
				for (const FGloamFuse& Mark : Marks)
				{
					const float Way = Mark.bLane ? GloamFair::OutOfLine(Mark.Radius) : GloamFair::OutOfCircle(Mark.Radius);
					TestTrue(*(Name + TEXT(": time to walk out of each mark")), Mark.Fuse >= GloamFair::Needs(Way));
				}
				Most = FMath::Max(Most, Marks.Num());
				Longest = FMath::Max(Longest, GloamBossMoods::Length(Marks));
				Spare = FMath::Min(Spare, LeastSpare(Marks, One.Body));
				Dead = FMath::Max(Dead, DeadPlaces(Marks, One.Body));
			}
		}
		TestTrue(*(Name + TEXT(": half a second to look, and time left over")), Spare >= 0.f);
		TestEqual(*(Name + TEXT(": places without a way through")), Dead, 0);
		AddInfo(FString::Printf(TEXT("%s: at most %d marks in %.1f s, %.2f s to spare in the worst place"), *Name, Most, Longest, Spare));
	}
	// Turned over twice, everything is back where it was, and as far from the middle as before.
	const FVector Through(100.0, -40.0, 0.0);
	const FVector Point(730.0, 210.0, 0.0);
	const FVector Once = GloamBossMoods::MirrorAt(Point, Through, 33.f);
	TestTrue(TEXT("Mirrored at the same distance"), FMath::IsNearlyEqual(FVector::Dist2D(Once, Through), FVector::Dist2D(Point, Through), 0.1));
	TestTrue(TEXT("Mirrored twice"), GloamBossMoods::MirrorAt(Once, Through, 33.f).Equals(Point, 0.1));
	return true;
}

#endif
