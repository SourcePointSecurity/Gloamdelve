// Test the same choice, reservation and persistence code that floor construction uses.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "World/GloamWaystations.h"
#include "World/GloamFloorParts.h"
#include "World/GloamHatches.h"
#include "World/GloamLayout.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamFloorMenu.h"
#include "Rules/GloamHums.h"

namespace GloamStationTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using U = EGloamUsable;
	constexpr int32 Regions = GloamCount<EGloamBiome>();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamStationVarietyTest, "Gloamdelve.Atlas.Waystations.Variety", GloamStationTestsLocal::Flags)
bool FGloamStationVarietyTest::RunTest(const FString& Parameters)
{
	using namespace GloamWaystations;
	using namespace GloamStationTestsLocal;
	TestEqual(TEXT("Eighteen tools for the new crossing"), Total, 18);
	TestTrue(TEXT("Previous object IDs are preserved"), First == 27 && GloamCount<U>() >= First + Total);
	TestTrue(TEXT("One registered station part"), GloamFloorParts::All().FilterByPredicate([](const FGloamFloorPart* Part)
	{
		return Part && FCStringAnsi::Strcmp(Part->Id(), Section) == 0;
	}).Num() == 1);
	TestTrue(TEXT("No tool on landings or in boss rooms"), !Eligible(0) && !Eligible(1) && !Eligible(3) &&
		!Eligible(5) && !Eligible(360) && !Eligible(361) && Eligible(362) && Eligible(364));
	TestTrue(TEXT("Missing ports do not make tools"), Pick(EGloamBiome::Count, 4, 13, true) == U::Count);
	TestTrue(TEXT("Only station actors resolve as tools"), !Find(U::Folk) && !Find(U::RoomThing) && !Find(U::Count));
	TestTrue(TEXT("Filings rise with depth, with a finite ceiling"), Filings(1) == 7 && Filings(120) == 27 &&
		Filings(360) == 67 && Filings(MAX_int32) == 67);

	TSet<U> Choices;
	TSet<FString> Prompts;
	TSet<FName> Bodies;
	TSet<EGloamHum> Signals;
	for (int32 Index = 0; Index < Total; ++Index)
	{
		const U Kind = static_cast<U>(First + Index);
		const FTool* Design = Find(Kind);
		if (!Design || Design->Kind != Kind || !Design->Id[0] || Design->Verb.IsEmpty() || Design->Result.IsEmpty())
		{
			AddError(TEXT("Missing waystation interaction"));
			return false;
		}
		Prompts.Add(Design->Verb.ToString());
		Bodies.Add(Design->Mesh);
		Signals.Add(NearSound(Kind));
		TestFalse(TEXT("A rest floor gets no tools"), Allowed(Kind, true, 0));
		TestTrue(TEXT("Every tool fits below the event cap"), Allowed(Kind, false, GloamFloorMenu::MostExtras - 1));
		TestEqual(TEXT("A full schedule leaves room only for instant tools"), Allowed(Kind, false, GloamFloorMenu::MostExtras), !IsRisk(Kind));
		TestTrue(TEXT("Only warning tools crackle"), IsRisk(Kind) == (NearSound(Kind) == EGloamHum::Crackle));
		TestTrue(TEXT("Only the warning instruments call enemies"), IsRisk(Kind) == (Kind == U::ReefGong || Kind == U::SignalFlare));
		const bool bTrap = (Kind >= U::FrostWheel && Kind <= U::SmokeBellows) || Kind == U::ReefGong;
		TestTrue(TEXT("Only area tools send out a combat pulse"), bTrap == (Reach(Kind) > 0.f));
	}
	TestEqual(TEXT("Readable prompts"), Prompts.Num(), Total);
	TestEqual(TEXT("Independent instrument meshes"), Bodies.Num(), Total);
	TestTrue(TEXT("Five spatial sound groups"), Signals.Num() == 5 && !Signals.Contains(EGloamHum::Count));
	TestTrue(TEXT("No sound on unrelated objects"), NearSound(U::Folk) == EGloamHum::Count && NearSound(U::Count) == EGloamHum::Count);

	TSet<uint32> Pairs;
	int32 Appearances[Total] = {};
	for (int32 Index = 0; Index < Regions; ++Index)
	{
		const auto Region = static_cast<EGloamBiome>(Index);
		uint32 Pair = 0;
		for (const int32 Step : { 2, 4 })
		{
			const FTool* Tool = Usual(Region, Step);
			if (!Tool) { AddError(TEXT("Missing regional tool")); return false; }
			const int32 Slot = GloamIndex(Tool->Kind) - First;
			++Appearances[Slot];
			Pair |= 1u << Slot;
		}
		TestTrue(TEXT("The two tools are different"), Usual(Region, 2) != Usual(Region, 4));
		TestFalse(TEXT("No two regions share a pair of tools"), Pairs.Contains(Pair));
		Pairs.Add(Pair);
		TSet<U> Local;
		for (int32 Floor = Index * 5 + 1; Floor <= Index * 5 + 5; ++Floor)
		{
			const FTool* Shown = Usual(Region, Floor - Index * 5);
			TestTrue(TEXT("The Atlas shows the two tools on eligible floors"), (Shown != nullptr) == Eligible(Floor));
			int32 AsShown = 0;
			for (int32 I = 0; I < 128; ++I)
			{
				const int32 Seed = I * 10991 - 724137;
				const U Kind = Pick(Region, Floor, Seed, true);
				if (Kind != Pick(Region, Floor, Seed, true) || (Find(Kind) != nullptr) != Eligible(Floor) ||
					Pick(Region, Floor, Seed, false) == U::SoundingLead || (Floor == 2 && IsRisk(Kind)))
				{
					AddError(FString::Printf(TEXT("Tool choice at %d on floor %d seed %d"), Index, Floor, Seed));
					return false;
				}
				if (Find(Kind)) { Local.Add(Kind); Choices.Add(Kind); }
				AsShown += Shown && Kind == Shown->Kind ? 1 : 0;
			}
			if (Shown) { TestTrue(TEXT("The customary tool appears in most rolls"), AsShown > 64); }
		}
		TestTrue(TEXT("Visiting cargo varies in every region"), Local.Num() >= 6);
	}
	static_assert(Total <= 32);
	for (const int32 Uses : Appearances)
	{
		TestEqual(TEXT("Equal visibility of the eighteen tools in the Atlas"), Uses, Regions * 2 / Total);
	}
	TestEqual(TEXT("Every tool can appear"), Choices.Num(), Total);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamStationPlacementTest, "Gloamdelve.Atlas.Waystations.Placement", GloamStationTestsLocal::Flags)
bool FGloamStationPlacementTest::RunTest(const FString& Parameters)
{
	using namespace GloamWaystations;
	using namespace GloamStationTestsLocal;
	int32 Found = 0;
	int32 Doors = 0;
	int32 Cases = 0;
	int32 Chests = 0;
	TSet<EGloamBiome> Hosts;
	for (int32 Index = 0; Index < Regions; ++Index)
	{
		const auto Port = static_cast<EGloamBiome>(Index);
		for (int32 I = 0; I < 4; ++I)
		{
			const int32 Seed = 14243 + 829 * Index + 131981 * I;
			const int32 Floor = 5 * Index + (I % 2 ? 2 : 4) + (I >= 2 ? 360 : 0);
			const auto Style = GloamHatches::StyleOf(Floor, Seed);
			const FGloamLayout Layout = GloamLayouts::Make(Seed, Style, Floor, Port);
			++Cases;
			const TArray<FIntPoint> Hatch = Reveal(Layout, U::Sextant);
			const TArray<FIntPoint> Chest = Reveal(Layout, U::TreasureChart);
			const TArray<FIntPoint> Secret = Reveal(Layout, U::SoundingLead);
			TestTrue(TEXT("Sextant finds the landing"), Hatch.Contains(Layout.Exit));
			TestTrue(TEXT("Other tools cannot reveal the floor"), Reveal(Layout, U::TradeCasket).IsEmpty());
			for (const FGloamNook& Nook : Layout.Secrets)
			{
				++Doors;
				TestTrue(TEXT("Only the entrance to a secret is inked"), Secret.Contains(Nook.Door) && !Secret.Contains(Nook.Centre));
			}
			for (const FIntPoint& At : Layout.ChestCells)
			{
				++Chests;
				TestTrue(TEXT("Every chest can be plotted"), Chest.Contains(At));
			}
			for (const auto* Row : { &Hatch, &Chest, &Secret })
			{
				for (const FIntPoint& Cell : *Row) { TestTrue(TEXT("No off-grid map marks"), Layout.InGrid(Cell)); }
			}

			const TSet<FIntPoint> Vacant;
			TestTrue(TEXT("No tool on the arrival or landing"), Fit(Layout, Layout.StartRoom, Vacant, Seed).X < 0 &&
				Fit(Layout, Layout.ExitRoom, Vacant, Seed).X < 0);
			for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
			{
				TArray<FIntPoint> Open;
				const FIntPoint Cell = Fit(Layout, Room, Vacant, Seed, FIntPoint(-1,-1), &Open);
				if (!Layout.InGrid(Cell)) { continue; }
				Hosts.Add(Port);
				++Found;
				const TSet<FIntPoint> Taken{ Cell };
				TestTrue(TEXT("Fresh and resumed floor agree"), Fit(Layout, Room, Vacant, Seed) == Cell &&
					Fit(Layout, Room, Vacant, Seed ^ 7, Cell) == Cell);
				TestTrue(TEXT("Taken floor cells remain unavailable"), Fit(Layout, Room, Taken, Seed, Cell).X < 0);
				TestTrue(TEXT("A wall recess has two independent approaches"), Open.Num() >= 3 && Open[0] == Cell);
				for (const FIntPoint& At : Open)
				{
					TestTrue(TEXT("Approach is on open, level floor away from other interactions"),
						Layout.At(At) == EGloamCell::Room && Layout.Levels.IsSame(Cell, At) && !Layout.Levels.IsMouth(At, 1) &&
						!Layout.ChestCells.Contains(At) && !Layout.Ways.Hatches.Contains(At) && !Layout.LampCells.Contains(At) &&
						At != Layout.ShrineCell && At != Layout.EventCell && At != Layout.Vault.Door);
					for (const FIntPoint& Hazard : Layout.HazardCells)
					{
						if (FMath::Abs(At.X - Hazard.X) <= 1 && FMath::Abs(At.Y - Hazard.Y) <= 1)
						{
							AddError(TEXT("A hazard can strike the hero using a station"));
							return false;
						}
					}
				}
				if (!GloamLayouts::Check(Layout).IsEmpty()) { AddError(TEXT("The route must still be complete")); return false; }
				break;
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d layouts with %d placement candidates across %d regions, %d chests and %d secret doors"),
		Cases, Found, Hosts.Num(), Chests, Doors));
	TestTrue(TEXT("Compatible with most ordinary layouts"), Found > Cases / 2 && Hosts.Num() > Regions * 9 / 10);
	TestTrue(TEXT("Both kinds of optional map targets were tested"), Chests > 0 && Doors > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamStationSaveTest, "Gloamdelve.Atlas.Waystations.Preservation", GloamStationTestsLocal::Flags)
bool FGloamStationSaveTest::RunTest(const FString& Parameters)
{
	using namespace GloamWaystations;
	using namespace GloamStationTestsLocal;
	using namespace GloamFloorCodec;
	FWriter Out;
	Out.List(Section);
	for (int32 Index = 0; Index < Total * 2; ++Index)
	{
		const FStation State{ static_cast<U>(First + Index / 2), FIntPoint(Index + 3, 7), (Index % 2) != 0 };
		State.Write(Out);
	}
	FStation{}.Write(Out);
	Out.Row();
	Out.Int("Present", 1);
	Out.Word("Tool", "AbsentTool");
	Out.Row();
	Out.Int("Present", 1);
	Out.Word("Tool", "WardBell");
	Out.Int("X", -5);
	std::vector<uint8_t> Bytes;
	FHead Header;
	Header.Floor = 359;
	Header.Seed = -716;
	FReader Reader;
	if (!Out.Finish(Header, Bytes) || Reader.Open(Bytes.data(), Bytes.size()) != EFound::Good)
	{
		AddError(TEXT("Could not decode saved stations"));
		return false;
	}
	TestEqual(TEXT("No record for a floor with no instrument"), Reader.NumRows(Section), static_cast<uint32>(Total * 2 + 2));
	for (int32 Index = 0; Index < Total * 2; ++Index)
	{
		const FStation Kept = FStation::Read(Reader.Row(Section, Index));
		TestTrue(TEXT("Instrument names and locations survive"), Kept.Kind == static_cast<U>(First + Index / 2) &&
			Kept.Cell == FIntPoint(Index + 3, 7));
		TestTrue(TEXT("A tool can only be used once"), Kept.Active() == (Index % 2 == 0));
	}
	TestFalse(TEXT("An older save is not given a free station"), FStation::Read(Reader.Row("Older", 0)).Active());
	TestFalse(TEXT("Unknown tools are inert"), FStation::Read(Reader.Row(Section, Total * 2)).Active());
	TestFalse(TEXT("Invalid positions are inert"), FStation::Read(Reader.Row(Section, Total * 2 + 1)).Active());
	return true;
}

#endif
