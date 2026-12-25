#include "Rules/GloamVariety.h"

namespace GloamVarietyLocal
{
	uint32 Mix(uint32 A, uint32 B) { return HashCombine(A, B); }

	// The same for the same rows, whatever order they stand in. Counted by the caller's own table of names, because the hash of an
	// FName is another one in every run of the game.
	class FFaces
	{
	public:
		uint32 Of(const GloamVariety::FFloor& Floor, TConstArrayView<FName> Face)
		{
			uint32 Sum = 0;
			for (const GloamSeen::FFact& Fact : Floor.Facts)
			{
				if (Face.Contains(Fact.List)) { Sum += Mix(Mix(NumberOf(Fact.List), 77u), NumberOf(Fact.Row)) | 1u; }
			}
			return Sum;
		}

	private:
		uint32 NumberOf(FName Name)
		{
			if (const uint32* Found = Known.Find(Name)) { return *Found; }
			return Known.Add(Name, static_cast<uint32>(Known.Num()) + 1u);
		}
		TMap<FName, uint32> Known;
	};

	using FRows = TArray<FName, TInlineAllocator<16>>;
	void RowsOf(const GloamVariety::FFloor& Floor, FName List, FRows& Out)
	{
		Out.Reset();
		for (const GloamSeen::FFact& Fact : Floor.Facts) { if (Fact.List == List) { Out.AddUnique(Fact.Row); } }
	}

	int32 InBoth(const FRows& A, const FRows& B)
	{
		int32 Out = 0;
		for (const FName Row : A) { Out += B.Contains(Row) ? 1 : 0; }
		return Out;
	}

	struct FCount { FName List; FName Row; int32 Met = 0; };
	void CountRows(TConstArrayView<GloamVariety::FWalk> Walks, TArray<FCount>& Out, TMap<FName, int32>& Totals)
	{
		TMap<FName, TMap<FName, int32>> Rows;
		for (const GloamVariety::FWalk& Walk : Walks)
		{
			for (const GloamVariety::FFloor& Floor : Walk.Floors)
			{
				for (const GloamSeen::FFact& Fact : Floor.Facts) { ++Rows.FindOrAdd(Fact.List).FindOrAdd(Fact.Row); ++Totals.FindOrAdd(Fact.List); }
			}
		}
		for (const TPair<FName, TMap<FName, int32>>& List : Rows)
		{
			for (const TPair<FName, int32>& Row : List.Value) { FCount& One = Out.AddDefaulted_GetRef(); One.List = List.Key; One.Row = Row.Key; One.Met = Row.Value; }
		}
	}
}

bool GloamVariety::FFloor::Has(FName List, FName Row) const
{
	return Facts.ContainsByPredicate([List, Row](const GloamSeen::FFact& One) { return One.List == List && One.Row == Row; });
}

bool GloamVariety::FFloor::HasList(FName List) const
{
	return Facts.ContainsByPredicate([List](const GloamSeen::FFact& One) { return One.List == List; });
}

TArray<GloamVariety::FAgain> GloamVariety::Again(TConstArrayView<FWalk> Walks)
{
	TArray<FAgain> Out;
	for (const FWalk& Walk : Walks)
	{
		for (int32 Here = 0; Here < Walk.Floors.Num(); ++Here)
		{
			for (const GloamSeen::FFact& Fact : Walk.Floors[Here].Facts)
			{
				if (Fact.bFixed) { continue; }
				// Back over the floors that have this list at all: a floor without an event is no floor between two events.
				int32 Between = 0;
				int32 Back = 0;
				for (int32 Before = Here - 1; Before >= 0 && Back == 0 && Between < 8; --Before)
				{
					if (!Walk.Floors[Before].HasList(Fact.List)) { continue; }
					++Between;
					if (Walk.Floors[Before].Has(Fact.List, Fact.Row)) { Back = Between; }
				}
				if (Between == 0) { continue; }
				FAgain* Mine = Out.FindByPredicate([&Fact](const FAgain& One) { return One.List == Fact.List; });
				if (!Mine) { Mine = &Out.AddDefaulted_GetRef(); Mine->List = Fact.List; }
				++Mine->Rows;
				Mine->Last += Back == 1 ? 1 : 0;
				Mine->LastTwo += Back >= 1 && Back <= 2 ? 1 : 0;
				Mine->LastFour += Back >= 1 && Back <= 4 ? 1 : 0;
				Mine->LastEight += Back >= 1 ? 1 : 0;
			}
		}
	}
	return Out;
}

int32 GloamVariety::SameFace(TConstArrayView<FWalk> Walks, TConstArrayView<FName> Face, int32* OutFloors)
{
	GloamVarietyLocal::FFaces Faces;
	int32 Same = 0;
	int32 Floors = 0;
	for (const FWalk& Walk : Walks)
	{
		TSet<uint32> Seen;
		for (const FFloor& Floor : Walk.Floors)
		{
			bool bHad = false;
			Seen.Add(Faces.Of(Floor, Face), &bHad);
			Same += bHad ? 1 : 0;
			++Floors;
		}
	}
	if (OutFloors) { *OutFloors = Floors; }
	return Same;
}

int32 GloamVariety::SameStart(TConstArrayView<FWalk> Walks, TConstArrayView<FName> Face, int32 Floors)
{
	GloamVarietyLocal::FFaces Faces;
	TSet<uint32> Seen;
	int32 Same = 0;
	for (const FWalk& Walk : Walks)
	{
		uint32 Print = 1;
		for (int32 Index = 0; Index < FMath::Min(Floors, Walk.Floors.Num()); ++Index) { Print = GloamVarietyLocal::Mix(Print, Faces.Of(Walk.Floors[Index], Face)); }
		bool bHad = false;
		Seen.Add(Print, &bHad);
		Same += bHad ? 1 : 0;
	}
	return Same;
}

int32 GloamVariety::SamePlans(TConstArrayView<FWalk> Walks)
{
	TSet<uint32> Seen;
	int32 Same = 0;
	for (const FWalk& Walk : Walks)
	{
		for (const FFloor& Floor : Walk.Floors)
		{
			if (Floor.Plan == 0) { continue; }
			bool bHad = false;
			Seen.Add(Floor.Plan, &bHad);
			Same += bHad ? 1 : 0;
		}
	}
	return Same;
}

float GloamVariety::Shared(const FWalk& A, const FWalk& B, TConstArrayView<FName> Lists)
{
	using namespace GloamVarietyLocal;
	float Sum = 0.f;
	int32 Counted = 0;
	FRows Mine;
	FRows Theirs;
	for (int32 Index = 0; Index < FMath::Min(A.Floors.Num(), B.Floors.Num()); ++Index)
	{
		for (const FName List : Lists)
		{
			RowsOf(A.Floors[Index], List, Mine);
			RowsOf(B.Floors[Index], List, Theirs);
			if (Mine.Num() == 0 && Theirs.Num() == 0) { continue; }
			++Counted;
			const int32 Fewest = FMath::Min(Mine.Num(), Theirs.Num());
			if (Fewest > 0) { Sum += static_cast<float>(InBoth(Mine, Theirs)) / static_cast<float>(Fewest); }
		}
	}
	return Counted > 0 ? Sum / static_cast<float>(Counted) : 0.f;
}

GloamVariety::FPairs GloamVariety::SharedByPairs(TConstArrayView<FWalk> Walks, TConstArrayView<FName> Lists)
{
	FPairs Out;
	for (int32 Index = 0; Index + 1 < Walks.Num(); ++Index)
	{
		const float Here = Shared(Walks[Index], Walks[Index + 1], Lists);
		Out.Average += Here;
		Out.Most = FMath::Max(Out.Most, Here);
		Out.Least = FMath::Min(Out.Least, Here);
		++Out.Count;
	}
	if (Out.Count > 0) { Out.Average /= static_cast<float>(Out.Count); }
	return Out;
}

int32 GloamVariety::Differ(const FWalk& A, const FWalk& B, TConstArrayView<FName> Lists)
{
	using namespace GloamVarietyLocal;
	int32 Out = 0;
	FRows Mine;
	FRows Theirs;
	for (const FName List : Lists)
	{
		int32 Asked = 0;
		int32 Other = 0;
		for (int32 Index = 0; Index < FMath::Min(A.Floors.Num(), B.Floors.Num()); ++Index)
		{
			RowsOf(A.Floors[Index], List, Mine);
			RowsOf(B.Floors[Index], List, Theirs);
			if (Mine.Num() == 0 && Theirs.Num() == 0) { continue; }
			++Asked;
			// Where a floor has several rows of a list, half of them must be others.
			Other += InBoth(Mine, Theirs) * 2 <= FMath::Max(Mine.Num(), Theirs.Num()) ? 1 : 0;
		}
		Out += Asked > 0 && Other * 2 >= Asked ? 1 : 0;
	}
	return Out;
}

TArray<GloamVariety::FShare> GloamVariety::Shares(TConstArrayView<FWalk> Walks, TConstArrayView<FWalk> Plain, int32 Least)
{
	using namespace GloamVarietyLocal;
	TArray<FCount> Mine;
	TArray<FCount> Bare;
	TMap<FName, int32> MineAll;
	TMap<FName, int32> BareAll;
	CountRows(Walks, Mine, MineAll);
	CountRows(Plain, Bare, BareAll);
	TArray<FShare> Out;
	for (const FCount& One : Bare)
	{
		if (One.Met < Least || MineAll.FindRef(One.List) == 0) { continue; }
		FShare& Row = Out.AddDefaulted_GetRef();
		Row.List = One.List;
		Row.Row = One.Row;
		const FCount* Met = Mine.FindByPredicate([&One](const FCount& Each) { return Each.List == One.List && Each.Row == One.Row; });
		Row.Met = Met ? Met->Met : 0;
		Row.Is = static_cast<float>(Row.Met) / static_cast<float>(MineAll.FindRef(One.List));
		Row.Should = static_cast<float>(One.Met) / static_cast<float>(BareAll.FindRef(One.List));
	}
	return Out;
}

FString GloamVariety::Table(TConstArrayView<FWalk> Walks, TConstArrayView<FWalk> Plain)
{
	FString Out;
	for (const FAgain& One : Again(Walks))
	{
		Out += FString::Printf(TEXT("%-12s %6d met, again after 1: %5.1f%%, within 2: %5.1f%%, 4: %5.1f%%, 8: %5.1f%%\n"), *One.List.ToString(), One.Rows,
			One.ShareLast() * 100.f, One.ShareTwo() * 100.f, One.ShareFour() * 100.f, One.ShareEight() * 100.f);
	}
	TArray<FShare> All = Shares(Walks, Plain);
	const auto Off = [](const FShare& One) { return One.Times() <= 0.f ? 1000.f : FMath::Max(One.Times(), 1.f / One.Times()); };
	All.Sort([&Off](const FShare& A, const FShare& B) { return Off(A) > Off(B); });
	int32 Bad = 0;
	for (const FShare& One : All)
	{
		if (!One.IsTooOften() && !One.IsTooSeldom()) { continue; }
		++Bad;
		Out += FString::Printf(TEXT("too %s: %s %s, %.2f%% of its list and should be %.2f%%\n"), One.IsTooOften() ? TEXT("often") : TEXT("seldom"),
			*One.List.ToString(), *One.Row.ToString(), One.Is * 100.f, One.Should * 100.f);
	}
	if (All.Num() > 0)
	{
		Out += FString::Printf(TEXT("%d of %d rows come too often or too seldom. Furthest from its share: %s %s, %.2f times\n"), Bad, All.Num(),
			*All[0].List.ToString(), *All[0].Row.ToString(), All[0].Times());
	}
	return Out;
}

FString GloamVariety::ToCsv(TConstArrayView<FWalk> Walks)
{
	FString Out = TEXT("walk,floor,plan,list,row\n");
	for (int32 Walk = 0; Walk < Walks.Num(); ++Walk)
	{
		for (const FFloor& Floor : Walks[Walk].Floors)
		{
			for (const GloamSeen::FFact& Fact : Floor.Facts)
			{
				Out += FString::Printf(TEXT("%d,%d,%u,%s,%s\n"), Walk, Floor.Floor, Floor.Plan, *Fact.List.ToString(), *Fact.Row.ToString());
			}
		}
	}
	return Out;
}
