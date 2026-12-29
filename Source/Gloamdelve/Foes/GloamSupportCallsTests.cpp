#include "Foes/GloamSupportCalls.h"
#include "Foes/GloamRoomPlan.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace GloamSupportTests
{
	struct FCount
	{
		int32 Pairs = 0;
		int32 Targets = 0;
		int32 Calls = 0;
		int32 Hymns = 0;
	};

	const TCHAR* Exercise(FCount& Count)
	{
		using K = EGloamFoeKind;
		namespace O = GloamOuterFoes;
		namespace C = GloamSupportCalls;
		namespace B = GloamBossMove;
		for (int32 Index = 0; Index < GloamCount<K>(); ++Index)
		{
			const K Kind = static_cast<K>(Index);
			const bool Always = Kind == K::TideCantor || Kind == K::ChimeTender || Kind == K::WickPriest;
			const bool Helper = GloamRoomPlan::IsSupport(Kind) && Kind != K::PearlDigger;
			int32 Interrupts = 0;
			for (int32 Move = 0; Move < O::AttackCount; ++Move)
			{
				++Count.Pairs;
				const bool Allowed = C::CanUnlink(Kind, Move, true, false, false);
				if (C::CanUnlink(Kind, Move, false, true, false) != Always
					|| C::CanUnlink(Kind, Move, false, false, false)
					|| C::CanUnlink(Kind, Move, false, false, true) != Always)
				{
					return TEXT("Idle enemy became an unintended Corvin target");
				}
				if (!Always && Allowed)
				{
					++Count.Calls;
					if (C::AfterCut(Kind, Move, 0.f) != 4.f || C::AfterCut(Kind, Move, 8.f) != 8.f)
					{
						return TEXT("An interrupted rally can be repeated immediately or shortened a cooldown");
					}
				}
				else if (C::AfterCut(Kind, Move, 0.f) != 0.f)
				{
					return TEXT("An unrelated move inherited a rally cooldown");
				}
				if (Allowed) { ++Interrupts; }
				if (O::IsSeaFoe(Kind) && C::Sings(Kind, Move, false)) { ++Count.Hymns; }
			}
			if (Interrupts != (Always ? static_cast<int32>(O::AttackCount) : Helper ? 1 : 0))
			{
				return TEXT("Corvin does not have exactly the intended support reactions");
			}
			if (Interrupts) { ++Count.Targets; }
		}

		// A support call and an ordinary shot or a boss move can have
		// the same integer ID. Only songs should benefit from Choir orphan.
		if (!C::Sings(K::TrumpetSnail, O::ShellHymn, false) || C::Sings(K::TrumpetSnail, O::TrumpetFan, false)
			|| C::Sings(K::RodKnight, O::RaisedRod, false) || C::Sings(K::Siltling, B::Voices, false)
			|| !C::Sings(K::RimeAcolyte, O::ColdPsalm, false) || C::Sings(K::RimeAcolyte, O::RimeSeal, false)
			|| !C::Sings(K::StarCradle, B::CradleSong, true) || C::Sings(K::StarCradle, B::OrbitNest, true)
			|| !C::Sings(K::SpiralSinger, B::Voices, true) || !C::Sings(K::TheDream, B::Lullaby, true)
			|| C::CanUnlink(K::SpiralSinger, O::Rally, true, true, true))
		{
			return TEXT("A song, ordinary move or boss ID was misclassified");
		}
		if (Count.Targets != 14 || Count.Calls != 11 || Count.Hymns != 4) { return TEXT("Unexpected support roster"); }
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSupportCallsTest, "Gloamdelve.Gatekeepers.SupportCalls",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamSupportCallsTest::RunTest(const FString& Parameters)
{
	GloamSupportTests::FCount Count;
	if (const TCHAR* Error = GloamSupportTests::Exercise(Count)) { AddError(Error); return false; }
	AddInfo(FString::Printf(TEXT("%d species/move combinations, %d Corvin targets, %d additional interrupted calls, %d ocean hymns"),
		Count.Pairs, Count.Targets, Count.Calls, Count.Hymns));
	return true;
}
#endif
