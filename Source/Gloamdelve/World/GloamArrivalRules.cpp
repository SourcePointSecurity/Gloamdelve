#include "World/GloamArrivalRules.h"

#include "Misc/PackageName.h"

bool GloamArrivalRules::HasRoom(double FreeMb, double CommitMb, double Mb, int32 Things, bool bAhead)
{
	return FreeMb >= LeastFreeMb && CommitMb >= LeastCommitMb && Mb < (bAhead ? AheadMb : HeldMb) && Things < (bAhead ? AheadThings : HeldThings);
}

// ---------------------------------------------------------------- What a region needs

bool GloamArrivalRules::IsOurs(const FString& Package)
{
	return Package.StartsWith(TEXT("/Game/")) && !Package.StartsWith(TEXT("/Game/Maps/"));
}

bool GloamArrivalRules::ReadNeed(const FString& Line, FNeed& Out)
{
	TArray<FString> Parts;
	Line.TrimStartAndEnd().ParseIntoArray(Parts, TEXT("|"));
	if (Parts.Num() != 4 || Parts[0].Len() > 40 || !Parts[1].IsNumeric() || !Parts[2].IsNumeric() || Parts[3].Len() > 200) { return false; }
	Out.Level = FCString::Atoi(*Parts[1]);
	Out.Age = FCString::Atoi(*Parts[2]);
	if (Out.Level < 0 || Out.Level > 9 || Out.Age < 0 || Out.Age > AgeMost || !IsOurs(Parts[3]) || !FPackageName::IsValidLongPackageName(Parts[3])) { return false; }
	Out.Place = FName(*Parts[0]);
	Out.Package = FName(*Parts[3]);
	return true;
}

FString GloamArrivalRules::WriteNeed(const FNeed& Need)
{
	return FString::Printf(TEXT("%s|%d|%d|%s"), *Need.Place.ToString(), Need.Level, Need.Age, *Need.Package.ToString());
}

void GloamArrivalRules::Learn(TArray<FNeed>& Book, FName Place, int32 Level, const TSet<FName>& Seen)
{
	TSet<FName> New = Seen;
	TArray<int32> Mine;
	for (int32 Index = Book.Num() - 1; Index >= 0; --Index)
	{
		FNeed& Row = Book[Index];
		if (Row.Place != Place || Row.Level != Level) { continue; }
		if (New.Remove(Row.Package) > 0) { Row.Age = 0; continue; }
		// Also a second row of one thing, which only a file that somebody has written in can have.
		if (++Row.Age > AgeMost || (Row.Age > 0 && Seen.Contains(Row.Package))) { Book.RemoveAt(Index, EAllowShrinking::No); }
	}
	for (const FName& Package : New)
	{
		FNeed& Row = Book.AddDefaulted_GetRef();
		Row.Place = Place;
		Row.Level = Level;
		Row.Package = Package;
	}
	// The oldest go when there are too many of one place.
	for (int32 Index = 0; Index < Book.Num(); ++Index) { if (Book[Index].Place == Place && Book[Index].Level == Level) { Mine.Add(Index); } }
	if (Mine.Num() > RowsPerPlace)
	{
		Mine.Sort([&Book](int32 A, int32 B) { return Book[A].Age != Book[B].Age ? Book[A].Age < Book[B].Age : Book[A].Package.LexicalLess(Book[B].Package); });
		Mine.RemoveAt(0, RowsPerPlace);
		Mine.Sort([](int32 A, int32 B) { return A > B; });
		for (const int32 Index : Mine) { Book.RemoveAt(Index, EAllowShrinking::No); }
	}
	if (Book.Num() > RowsMost) { Book.RemoveAt(0, Book.Num() - RowsMost); }
}

void GloamArrivalRules::AddUnknown(TArray<FNeed>& Book, const TArray<FNeed>& Other)
{
	TSet<TPair<FName, int32>> Places;
	for (const FNeed& Row : Book) { Places.Add({ Row.Place, Row.Level }); }
	for (const FNeed& Row : Other)
	{
		if (Book.Num() >= RowsMost) { return; }
		if (!Places.Contains({ Row.Place, Row.Level })) { Book.Add(Row); }
	}
}

TArray<FName> GloamArrivalRules::Known(const TArray<FNeed>& Book, FName Place, int32 Level, int32 Most)
{
	TArray<const FNeed*> Mine;
	for (const FNeed& Row : Book) { if (Row.Place == Place && Row.Level == Level) { Mine.Add(&Row); } }
	Mine.Sort([](const FNeed& A, const FNeed& B) { return A.Age != B.Age ? A.Age < B.Age : A.Package.LexicalLess(B.Package); });
	TArray<FName> Out;
	for (int32 Index = 0; Index < Mine.Num() && Out.Num() < Most; ++Index) { Out.Add(Mine[Index]->Package); }
	return Out;
}

// ---------------------------------------------------------------- Which hatch is meant

int32 GloamArrivalRules::PickDoor(TConstArrayView<FDoor> Doors, FName Now)
{
	constexpr double Clearly = 300.0;                   // cm
	int32 Best = INDEX_NONE;
	double BestFar = 0.0;
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		const FDoor& Door = Doors[Index];
		const bool bNow = !Now.IsNone() && Door.Place == Now;
		if (Door.Place.IsNone() || Door.Steps > MostSteps || Door.Far > (bNow ? HatchLeave : HatchReach)) { continue; }
		const double Far = Door.Far - (bNow ? Clearly : 0.0);
		if (Best == INDEX_NONE || Far < BestFar) { Best = Index; BestFar = Far; }
	}
	return Best;
}

// ---------------------------------------------------------------- Everything seen once

TArray<FVector2D> GloamArrivalRules::PickViews(const TArray<FStood>& Things, double Reach, int32 Most, TSet<uint32>& Seen)
{
	TArray<FVector2D> Out;
	if (Reach <= 1.0) { return Out; }
	// One thing of each sort in each square is enough.
	TMap<FIntPoint, TArray<FStood>> Squares;
	TSet<uint32> Wanted;
	for (const FStood& Thing : Things)
	{
		if (Seen.Contains(Thing.Key)) { continue; }
		Wanted.Add(Thing.Key);
		TArray<FStood>& Square = Squares.FindOrAdd(FIntPoint(FMath::FloorToInt32(Thing.At.X / Reach), FMath::FloorToInt32(Thing.At.Y / Reach)));
		if (!Square.ContainsByPredicate([&Thing](const FStood& Other) { return Other.Key == Thing.Key; })) { Square.Add(Thing); }
	}
	const auto Around = [&Squares, &Wanted, Reach](const FIntPoint& Place, TSet<uint32>& Found)
	{
		Found.Reset();
		const FVector2D Middle((Place.X + 0.5) * Reach, (Place.Y + 0.5) * Reach);
		for (int32 X = -1; X <= 1; ++X)
		{
			for (int32 Y = -1; Y <= 1; ++Y)
			{
				const TArray<FStood>* Square = Squares.Find(Place + FIntPoint(X, Y));
				if (!Square) { continue; }
				for (const FStood& Thing : *Square) { if (Wanted.Contains(Thing.Key) && FVector2D::DistSquared(Thing.At, Middle) <= Reach * Reach) { Found.Add(Thing.Key); } }
			}
		}
	};
	TArray<FIntPoint> Places;
	Squares.GetKeys(Places);
	Places.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });
	TSet<uint32> Found;
	while (Wanted.Num() > 0 && Out.Num() < Most)
	{
		int32 Best = INDEX_NONE;
		int32 BestCount = 0;
		for (int32 Index = 0; Index < Places.Num(); ++Index)
		{
			Around(Places[Index], Found);
			if (Found.Num() > BestCount) { Best = Index; BestCount = Found.Num(); }
		}
		if (Best == INDEX_NONE) { break; }
		Around(Places[Best], Found);
		for (const uint32 Key : Found) { Wanted.Remove(Key); Seen.Add(Key); }
		Out.Add(FVector2D((Places[Best].X + 0.5) * Reach, (Places[Best].Y + 0.5) * Reach));
		Places.RemoveAt(Best);
	}
	return Out;
}

// ---------------------------------------------------------------- The longest pieces of work

void FGloamWorkBook::Add(const ANSICHAR* Name, double Ms, bool bPlay)
{
	if (!Name) { return; }
	if (Ms > TopMs) { Top = Name; TopMs = Ms; }
	for (FRow& Row : Rows[bPlay ? 1 : 0])
	{
		if (!Row.Name) { Row.Name = Name; }
		else if (Row.Name != Name && FCStringAnsi::Strcmp(Row.Name, Name) != 0) { continue; }
		++Row.Count;
		Row.Sum += Ms;
		Row.Worst = FMath::Max(Row.Worst, Ms);
		return;
	}
}

void FGloamWorkBook::Reset()
{
	for (FRow (&Half)[Room] : Rows) { for (FRow& Row : Half) { Row = FRow(); } }
	BeginFrame();
}

TArray<FGloamWorkBook::FRow> FGloamWorkBook::Longest(bool bPlay, int32 Most) const
{
	TArray<FRow> Out;
	for (const FRow& Row : Rows[bPlay ? 1 : 0]) { if (Row.Name) { Out.Add(Row); } }
	Out.Sort([](const FRow& A, const FRow& B) { return A.Worst > B.Worst; });
	if (Out.Num() > Most) { Out.SetNum(Most); }
	return Out;
}
