// The rules of the two bosses of the regions from floor 36 on, and of the blows that answer water and oil: Gloamdelve.Bosses.*.
// None of it needs a world. That every pattern leaves a way out is checked for all bosses in GloamBossMoodsTests.cpp.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamBossBody.h"
#include "GloamBossMoods.h"
#include "GloamFoeTools.h"
#include "GloamRules.h"
#include "Rules/GloamParts.h"
#include "World/GloamOmens.h"

namespace GloamNewBossesTestLocal
{
	bool IsNewcomer(EGloamFoeKind Kind) { return Kind == EGloamFoeKind::MayorOfTin || Kind == EGloamFoeKind::TheDream; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewBossesOrderTest, "Gloamdelve.Bosses.Order", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamNewBossesOrderTest::RunTest(const FString& Parameters)
{
	using namespace GloamNewBossesTestLocal;
	int32 Astray = 0;
	int32 Missed = 0;
	int32 Early = 0;
	int32 Twice = 0;
	int32 Regions = 0;
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		bool bTownSeen = false;
		bool bMawSeen = false;
		EGloamFoeKind Before = EGloamFoeKind::Count;
		for (int32 Floor = GloamConst::BossEvery; Floor <= 90; Floor += GloamConst::BossEvery)
		{
			const EGloamFoeKind Kind = GloamOmens::BossOf(Floor, Seed);
			const EGloamBiome Region = GloamRules::BiomeFor(Floor, Seed);
			Twice += Kind == Before ? 1 : 0;
			Before = Kind;
			Early += IsNewcomer(Kind) && Floor <= 35 ? 1 : 0;
			Astray += (Kind == EGloamFoeKind::MayorOfTin && Region != EGloamBiome::Town) || (Kind == EGloamFoeKind::TheDream && Region != EGloamBiome::Maw) ? 1 : 0;
			if (Region == EGloamBiome::Town && !bTownSeen)
			{
				bTownSeen = true;
				++Regions;
				Missed += Kind == EGloamFoeKind::MayorOfTin ? 0 : 1;
			}
			if (Region == EGloamBiome::Maw && !bMawSeen)
			{
				bMawSeen = true;
				++Regions;
				Missed += Kind == EGloamFoeKind::TheDream ? 0 : 1;
			}
		}
	}
	TestTrue(TEXT("The new regions are met within 90 floors"), Regions >= 60);
	TestEqual(TEXT("Neither leaves its own region"), Astray, 0);
	TestEqual(TEXT("Each waits at the first end of its region"), Missed, 0);
	TestEqual(TEXT("Neither comes before floor 36"), Early, 0);
	TestEqual(TEXT("Never the same twice running"), Twice, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewBossesTablesTest, "Gloamdelve.Bosses.Tables", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamNewBossesTablesTest::RunTest(const FString& Parameters)
{
	TSet<EGloamPart> Tokens;
	int32 Bosses = 0;
	for (int32 i = 0; i < GloamCount<EGloamFoeKind>(); ++i)
	{
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(i);
		const FGloamFoeInfo& Info = GloamRules::Foe(Kind);
		if (!Info.bBoss) { continue; }
		++Bosses;
		const FString Who = Info.Name.ToString();
		const EGloamPart Token = GloamParts::OfBoss(Kind);
		TestTrue(*(Who + TEXT(" leaves a token")), Token != EGloamPart::None && GloamParts::GroupOf(Token) == GloamParts::EGroup::Boss);
		TestFalse(*(Who + TEXT(": no other boss leaves the same")), Tokens.Contains(Token));
		Tokens.Add(Token);
		TestFalse(*(Who + TEXT(": the token has a name")), GloamParts::Name(Token).IsEmpty());
		TestFalse(*(Who + TEXT(": and a place where it comes from")), GloamParts::Where(Token).IsEmpty());

		// Six to eight attacks for the newcomers, each with a name of its own for the console.
		TArray<int32> Moves;
		GloamBossMoods::AllMoves(Kind, Moves);
		if (GloamNewBossesTestLocal::IsNewcomer(Kind)) { TestTrue(*(Who + TEXT(" has six to eight attacks")), Moves.Num() >= 6 && Moves.Num() <= 8); }
		TSet<FString> Names;
		for (const int32 Move : Moves) { Names.Add(GloamBossMoods::MoveName(Kind, Move)); }
		TestEqual(*(Who + TEXT(": every attack has its own name")), Names.Num(), Moves.Num());
	}
	TestEqual(TEXT("Bosses"), Bosses, 96);
	return true;
}

// "Stand close when he calls his tram": whoever does so and steps aside always has it run through him.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewBossesTramTest, "Gloamdelve.Bosses.Tram", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamNewBossesTramTest::RunTest(const FString& Parameters)
{
	const float Body = GloamRules::Foe(EGloamFoeKind::MayorOfTin).CapsuleRadius;
	int32 Passed = 0;
	for (int32 Angle = 0; Angle < 360; Angle += 5)
	{
		for (const double Far : { 150.0, 260.0, 395.0 })
		{
			FGloamScoreIn In;
			In.Hero = GloamFoeTools::Way(static_cast<float>(Angle)) * Far;
			In.Body = Body;
			TArray<FGloamFuse> Marks;
			GloamBossMoods::Write(GloamBossMove::TramLine, In, FRandomStream(Angle), Marks);
			bool bHits = false;
			for (const FGloamFuse& Mark : Marks)
			{
				bHits |= FVector::Dist2D(FMath::ClosestPointOnSegment(In.Boss, Mark.At, Mark.To), In.Boss) <= Mark.Radius + Body;
			}
			Passed += bHits ? 0 : 1;
		}
	}
	TestEqual(TEXT("Times it passed him by"), Passed, 0);
	return true;
}

// Whatever is poured out hurts nobody by itself, lies there before the blow that answers it is over, and is answered.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewBossesFloorTest, "Gloamdelve.Bosses.Floor", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamNewBossesFloorTest::RunTest(const FString& Parameters)
{
	const int32 Pouring[] = { GloamBossMove::LiveLevel, GloamBossMove::SapFire, GloamBossMove::OilRing, GloamBossMove::Streams, GloamBossMove::HighTide,
		GloamBossMove::Quench, GloamBossMove::WireFall, GloamBossMove::Memories };
	for (const int32 Move : Pouring)
	{
		for (int32 Third = 0; Third < 3; ++Third)
		{
			FGloamScoreIn In;
			In.Body = 120.f;
			In.Stage = Third;
			TArray<FGloamFuse> Marks;
			GloamBossMoods::Write(Move, In, FRandomStream(Move * 31 + Third), Marks);
			int32 Poured = 0;
			int32 Harmful = 0;
			int32 Dry = 0;
			float LastBlow = 0.f;
			for (const FGloamFuse& Mark : Marks)
			{
				if (Mark.Lays == EGloamBossFloor::None) { LastBlow = FMath::Max(LastBlow, Mark.Delay + Mark.Fuse); }
			}
			for (const FGloamFuse& Mark : Marks)
			{
				if (Mark.Lays == EGloamBossFloor::None) { continue; }
				++Poured;
				Harmful += Mark.Share > 0.f ? 1 : 0;
				Dry += Mark.Delay + Mark.Fuse + Mark.PatchSeconds < LastBlow ? 1 : 0;
			}
			const FString Name = FString::Printf(TEXT("Attack %d, third %d"), Move, Third + 1);
			TestTrue(*(Name + TEXT(" pours something out")), Poured > 0);
			TestTrue(*(Name + TEXT(" strikes as well")), LastBlow > 0.f);
			TestEqual(*(Name + TEXT(": what is poured hurts nobody")), Harmful, 0);
			TestEqual(*(Name + TEXT(": it still lies there at the last blow")), Dry, 0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewBossesBodyTest, "Gloamdelve.Bosses.Body", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamNewBossesBodyTest::RunTest(const FString& Parameters)
{
	TArray<FString> Four;
	GloamBossBody::Versions(TEXT("SM_Mayor_Head"), Four);
	TestEqual(TEXT("Versions of a piece"), Four.Num(), 4);
	TestTrue(TEXT("The battered one"), Four.Contains(TEXT("SM_Mayor_Head_Hurt_HD")));
	// A piece nobody has drawn is not asked for: the old one takes its place, at the size it was given for that.
	float Size = 0.f;
	TestTrue(TEXT("Nothing drawn"), GloamBossBody::Best(TEXT("SM_NobodyDrewThis")).IsNone());
	TestTrue(TEXT("The old piece"), GloamBossBody::Loose(TEXT("SM_NobodyDrewThis"), TEXT("SM_BookPile"), 0.5f, Size) == FName(TEXT("SM_BookPile")) && Size == 0.5f);
	TestTrue(TEXT("The old thing"), FCString::Strcmp(GloamBossBody::Thing(TEXT("SM_NobodyDrewThis"), TEXT("SM_BookPile")), TEXT("SM_BookPile")) == 0);
	return true;
}

#endif
