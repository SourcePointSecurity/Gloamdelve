#include "GloamHeroSlots.h"

#include "GloamSaveDisk.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"

// Only the order is extra. Never use it to construct a save filename. An ID must have
// come from a live save or its backup before it can appear in the list.
namespace GloamHeroSlots
{
	int32 Find(TConstArrayView<FGloamHeroSummary> Slots, const FGuid& Id)
	{
		if (!Id.IsValid()) { return 0; }
		for (int32 I = 0; I < Slots.Num(); ++I) { if (Slots[I].Id == Id) { return I + 1; } }
		return 0;
	}

	int32 Used(TConstArrayView<FGloamHeroSummary> Slots)
	{
		int32 Taken = 0;
		for (const auto& Row : Slots) { Taken += Row.Id.IsValid() ? 1 : 0; }
		return Taken;
	}

	int32 Available(TConstArrayView<FGloamHeroSummary> Slots, int32 Preferred)
	{
		if (Slots.Num() > Capacity || Preferred < 0 || Preferred > Capacity) { return 0; }
		for (int32 I = 0; I < Slots.Num(); ++I)
		{
			if (!Slots[I].Id.IsValid() && (!Preferred || Preferred == I + 1)) { return I + 1; }
		}
		return 0;
	}

	TArray<FGloamHeroSummary> Arrange(TArray<FGloamHeroSummary> Live, TConstArrayView<FGuid> Order)
	{
		TArray<FGloamHeroSummary> Out;
		Out.SetNum(Capacity);
		// Stable across clock changes, play order and platform directory enumeration.
		Live.Sort([](const FGloamHeroSummary& A, const FGloamHeroSummary& B) { return A.Id < B.Id; });
		for (int32 I = 0; I < FMath::Min(Order.Num(), Capacity); ++I)
		{
			if (!Order[I].IsValid() || Find(Out, Order[I])) { continue; }
			const int32 Place = Find(Live, Order[I]);
			if (Place) { Out[I] = Live[Place - 1]; }
		}
		int32 Empty = 0;
		for (const auto& Row : Live)
		{
			if (!Row.Id.IsValid() || Find(Out, Row.Id)) { continue; }
			while (Empty < Capacity && Out[Empty].Id.IsValid()) { ++Empty; }
			if (Empty < Capacity) { Out[Empty++] = Row; }
			else { Out.Add(Row); }
		}
		return Out;
	}

	// A compact, checksummed directory of GUIDs beside the existing SaveGame files.
	// Do not make it a hero save. The save doctor and dated copies need no new format.
	static FString Path() { return FPaths::ProjectSavedDir() / TEXT("SaveGames/HeroSlots.order"); }
	static constexpr uint32 Marker = 0x31544C53;  // SLT1
	static constexpr int32 Length = 8 + Capacity * 16;

	static TArray<uint8> Encode(TConstArrayView<FGloamHeroSummary> Slots)
	{
		TArray<uint8> Bytes;
		Bytes.Reserve(Length);
		GloamSaveLocal::PutNumber(Bytes, Marker);
		for (int32 I = 0; I < Capacity; ++I)
		{
			const FGuid Id = Slots.IsValidIndex(I) ? Slots[I].Id : FGuid();
			for (uint32 Word : { Id.A, Id.B, Id.C, Id.D }) { GloamSaveLocal::PutNumber(Bytes, Word); }
		}
		GloamSaveLocal::PutNumber(Bytes, FCrc::MemCrc32(Bytes.GetData(), Bytes.Num()));
		return Bytes;
	}

	static TArray<FGuid> Decode(const TArray<uint8>& Bytes)
	{
		using GloamSaveLocal::GetNumber;
		TArray<FGuid> Order;
		if (Bytes.Num() != Length || GetNumber(Bytes, 0) != Marker
			|| GetNumber(Bytes, Length - 4) != FCrc::MemCrc32(Bytes.GetData(), Length - 4)) { return Order; }
		for (int32 I = 0; I < Capacity; ++I)
		{
			const int32 At = 4 + I * 16;
			Order.Emplace(GetNumber(Bytes, At), GetNumber(Bytes, At + 4), GetNumber(Bytes, At + 8), GetNumber(Bytes, At + 12));
		}
		return Order;
	}

	TArray<FGuid> ReadOrder()
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *Path(), FILEREAD_Silent)) { return {}; }
		return Decode(Bytes);
	}

	bool WriteOrder(TConstArrayView<FGloamHeroSummary> Slots)
	{
		return GloamSafeFile::Write(Path(), Encode(Slots));
	}
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHeroSlotsTest, "Gloamdelve.Saves.NumberedRoster",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamHeroSlotsTest::RunTest(const FString& Parameters)
{
	using namespace GloamHeroSlots;
	TArray<FGloamHeroSummary> Live;
	for (int32 I = 0; I < Capacity; ++I)
	{
		FGloamHeroSummary& Row = Live.AddDefaulted_GetRef();
		Row.Id = FGuid(100 - I, 77, 2, 1);
		Row.HeroName = TEXT("Same name");
		Row.bDamaged = I == 3;
	}
	const auto Legacy = Arrange(Live, {});
	TestEqual(TEXT("All older saves including a damaged row are accounted for"), Used(Legacy), 15);
	TestEqual(TEXT("No sixteenth slot"), Available(Legacy), 0);
	const auto Bytes = Encode(Legacy);
	const auto Order = Decode(Bytes);
	Swap(Live[0], Live[14]);
	const auto Sorted = Arrange(Live, Order);
	for (int32 I = 0; I < Capacity; ++I)
	{
		TestTrue(TEXT("Changing last-played order cannot move a hero"), Legacy[I].Id == Sorted[I].Id);
	}
	TArray<uint8> Broken = Bytes;
	Broken[12] ^= 0x4F;
	TestTrue(TEXT("Damaged order is ignored"), Decode(Broken).IsEmpty());
	Broken.SetNum(5);
	TestTrue(TEXT("Truncated order is ignored"), Decode(Broken).IsEmpty());
	FGloamHeroSummary Extra;
	Extra.Id = FGuid(222, 3, 4, 5);
	Live.Add(Extra);
	const auto Overflow = Arrange(Live, Order);
	TestTrue(TEXT("Legacy overflow is readable without authorising new saves"), Find(Overflow, Extra.Id) == 16 && !Available(Overflow));
	Live.Pop();
	for (const int32 Empty : { 1, 5, 6, 10, 11, 15 })
	{
		auto Fewer = Live;
		Fewer.RemoveAt(Find(Fewer, Order[Empty - 1]) - 1);
		const auto Freed = Arrange(Fewer, Order);
		TestEqual(TEXT("Deletion frees exactly its numbered slot"), Available(Freed), Empty);
		TestTrue(TEXT("An occupied or out-of-range slot cannot be overwritten"), !Available(Freed, Empty == 1 ? 2 : 1)
			&& !Available(Freed, -1) && !Available(Freed, 16));
		TestEqual(TEXT("Explicit choice of the same slot"), Available(Freed, Empty), Empty);
		Fewer.Add(Extra);
		TestEqual(TEXT("A new identity reuses a free slot"), Find(Arrange(Fewer, Order), Extra.Id), Empty);
	}
	auto Duplicate = Order;
	Duplicate[1] = Duplicate[0];
	Duplicate[11] = FGuid(1, 2, 3, 4);
	const auto Repaired = Arrange(Live, Duplicate);
	TestEqual(TEXT("Stale order and duplicates never hide a live hero"), Used(Repaired), 15);
	for (const auto& Row : Live) { TestTrue(TEXT("Every live hero is reachable"), Find(Repaired, Row.Id) > 0); }
	return true;
}
#endif
