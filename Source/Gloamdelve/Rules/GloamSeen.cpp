#include "Rules/GloamSeen.h"

#include "Rules/GloamDice.h"

namespace GloamSeenLocal
{
	// The lists of today first, then those the next rounds bring: they cost nothing while nobody writes them.
	const GloamSeen::FRule Table[] =
	{
		//  list               not the last   few of the last   weight
		{ TEXT("Shape"),          2,             0,               0.f },
		{ TEXT("Event"),          4,             0,               0.f },
		{ TEXT("Room"),           0,             3,               1.f },    // set pieces in the middle of a room
		{ TEXT("Leader"),         0,             1,               2.f },    // the foe that is met most
		{ TEXT("Omen"),           0,             1,               1.f },
		{ TEXT("Bounty"),         0,             2,               0.5f },
		{ TEXT("Condition"),      1,             0,               0.f },    // 5-B5, for each region: "Condition.GlassReef"
		{ TEXT("Past"),           8,             0,               0.f },    // 5-C2
		{ TEXT("Side"),           4,             0,               0.f },    // side delves
		{ TEXT("Weather"),        1,             0,               0.f },
	};

	FGloamSeenList* Find(FGloamSeen& Book, FName List)
	{
		return Book.Lists.FindByPredicate([List](const FGloamSeenList& One) { return One.List == List; });
	}

	const FGloamSeenList* Find(const FGloamSeen& Book, FName List)
	{
		return Book.Lists.FindByPredicate([List](const FGloamSeenList& One) { return One.List == List; });
	}
}

TConstArrayView<GloamSeen::FRule> GloamSeen::Rules() { return GloamSeenLocal::Table; }

const GloamSeen::FRule* GloamSeen::RuleOf(FName List)
{
	// Asked some hundred times for each floor, so the words are taken apart only once. Game thread only, like all of this.
	static TMap<FName, int32> Known;
	if (const int32* Found = Known.Find(List)) { return *Found == INDEX_NONE ? nullptr : &GloamSeenLocal::Table[*Found]; }
	const FString Word = List.ToString();
	int32 Which = INDEX_NONE;
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(GloamSeenLocal::Table)); ++Index)
	{
		const FString Name(GloamSeenLocal::Table[Index].List);
		if (Word == Name || Word.StartsWith(*(Name + TEXT(".")))) { Which = Index; break; }
	}
	Known.Add(List, Which);
	return Which == INDEX_NONE ? nullptr : &GloamSeenLocal::Table[Which];
}

bool GloamSeen::FScore::operator<(const FScore& Other) const
{
	// Where nothing passes, the oldest repeat wins: the worst one is looked at before how many there are.
	if (Worst != Other.Worst) { return Worst < Other.Worst; }
	if (Sum != Other.Sum) { return Sum < Other.Sum; }
	return Soft < Other.Soft;
}

int32 GloamSeen::Ago(const FGloamSeen& Book, FName List, FName Row)
{
	const FGloamSeenList* Mine = GloamSeenLocal::Find(Book, List);
	const int32 At = Mine ? Mine->Rows.Find(Row) : INDEX_NONE;
	return At == INDEX_NONE || !Mine->When.IsValidIndex(At) ? 0 : Mine->Times - Mine->When[At] + 1;
}

GloamSeen::FScore GloamSeen::Look(const FGloamSeen& Book, const FFacts& Facts)
{
	FScore Out;
	for (const FFact& Fact : Facts)
	{
		if (Fact.bFixed || Fact.Row.IsNone()) { continue; }
		const int32 Back = Ago(Book, Fact.List, Fact.Row);
		Out.Fresh += Back == 0 || Back > LongAgo ? 1 : 0;
		const FRule* Rule = Back > 0 ? RuleOf(Fact.List) : nullptr;
		if (!Rule) { continue; }
		if (Back <= Rule->Not)
		{
			const float Bad = static_cast<float>(Rule->Not - Back + 1) / static_cast<float>(Rule->Not);
			Out.Worst = FMath::Max(Out.Worst, Bad);
			Out.Sum += Bad;
		}
		if (Back <= Rule->Near) { Out.Soft += Rule->Weight * static_cast<float>(Rule->Near - Back + 1); }
	}
	return Out;
}

void GloamSeen::Note(FGloamSeen& Book, const FFacts& Facts)
{
	// All rows of one floor carry the same time, however many pieces its rooms have.
	TArray<FName, TInlineAllocator<16>> Moved;
	for (const FFact& Fact : Facts)
	{
		if (Fact.Row.IsNone() || Fact.List.IsNone()) { continue; }
		FGloamSeenList* Mine = GloamSeenLocal::Find(Book, Fact.List);
		if (!Mine)
		{
			Mine = &Book.Lists.AddDefaulted_GetRef();
			Mine->List = Fact.List;
		}
		if (!Moved.Contains(Fact.List)) { Moved.Add(Fact.List); ++Mine->Times; }
		const int32 At = Mine->Rows.Find(Fact.Row);
		if (At != INDEX_NONE)
		{
			Mine->Rows.RemoveAt(At);
			Mine->When.RemoveAt(At);
		}
		Mine->Rows.Add(Fact.Row);
		Mine->When.Add(Mine->Times);
	}
}

void GloamSeen::Forget(FGloamSeen& Book, FName List)
{
	Book.Lists.RemoveAll([List](const FGloamSeenList& One) { return One.List == List; });
}

void GloamSeen::Repair(FGloamSeen& Book)
{
	TArray<FGloamSeenList> Good;
	for (const FGloamSeenList& One : Book.Lists)
	{
		if (One.List.IsNone() || Good.ContainsByPredicate([&One](const FGloamSeenList& Had) { return Had.List == One.List; })) { continue; }
		FGloamSeenList& Kept = Good.AddDefaulted_GetRef();
		Kept.List = One.List;
		// Newest last, each once, no time later than the clock of the list. The newest are read first, so they win.
		int32 Latest = FMath::Clamp(One.Times, 0, MAX_int32 / 2);
		Kept.Times = Latest;
		for (int32 Index = FMath::Min(One.Rows.Num(), One.When.Num()) - 1; Index >= 0 && Kept.Rows.Num() < MostRows; --Index)
		{
			if (One.Rows[Index].IsNone() || Kept.Rows.Contains(One.Rows[Index])) { continue; }
			Latest = FMath::Clamp(One.When[Index], FMath::Min(1, Latest), Latest);
			Kept.Rows.Add(One.Rows[Index]);
			Kept.When.Add(Latest);
		}
		for (int32 Low = 0, High = Kept.Rows.Num() - 1; Low < High; ++Low, --High)
		{
			Kept.Rows.Swap(Low, High);
			Kept.When.Swap(Low, High);
		}
	}
	Book.Lists = MoveTemp(Good);
}

int32 GloamSeen::Candidate(int32 From, int32 Index)
{
	const int32 Number = GloamDice::Number(From, GloamDice::EWho::Floors, Index);
	return Number != 0 ? Number : 1;                    // 0 means "none" to everybody who keeps one
}

int32 GloamSeen::Pick(const FGloamSeen& Book, int32 From, FReader Read, FScore* OutScore, int32 HowMany)
{
	int32 Best = Candidate(From, 0);
	FScore BestScore;
	for (int32 Index = 0; Index < FMath::Max(1, HowMany); ++Index)
	{
		const int32 Seed = Candidate(From, Index);
		FFacts Facts;
		Read(Seed, Facts);
		const FScore Score = Look(Book, Facts);
		if (Index > 0 && !(Score < BestScore)) { continue; }
		Best = Seed;
		BestScore = Score;
		if (Score.IsClean() && Score.Soft <= 0.f) { break; }     // cannot get better
	}
	if (OutScore) { *OutScore = BestScore; }
	return Best;
}

TArray<int32> GloamSeen::PickSome(const FGloamSeen& Book, int32 From, FReader Read, int32 Plates, int32 HowMany)
{
	TArray<int32> Out;
	FGloamSeen Copy = Book;
	for (int32 Plate = 0; Plate < Plates; ++Plate)
	{
		const int32 Seed = Pick(Copy, GloamDice::Number(From, GloamDice::EWho::Floors, Plate, 1), Read, nullptr, HowMany);
		Out.Add(Seed);
		FFacts Facts;
		Read(Seed, Facts);
		Note(Copy, Facts);
	}
	return Out;
}

FString GloamSeen::Describe(const FGloamSeen& Book)
{
	FString Out;
	for (const FGloamSeenList& One : Book.Lists)
	{
		Out += FString::Printf(TEXT("%s (%d times, %d different):"), *One.List.ToString(), One.Times, One.Rows.Num());
		for (int32 Index = One.Rows.Num() - 1; Index >= FMath::Max(0, One.Rows.Num() - 8); --Index)
		{
			Out += FString::Printf(TEXT(" %s %d"), *One.Rows[Index].ToString(), One.Times - One.When[Index] + 1);
		}
		Out += TEXT("\n");
	}
	return Out;
}
