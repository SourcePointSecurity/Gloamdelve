#include "Rules/GloamWays.h"

uint32 GloamWays::Hash(const FString& Word)
{
	// FNV-1a over lower case letters: names do not know upper and lower case.
	uint32 Sum = 2166136261u;
	for (int32 Index = 0; Index < Word.Len(); ++Index)
	{
		const TCHAR Letter = Word[Index];
		const uint32 Low = static_cast<uint32>(Letter >= TEXT('A') && Letter <= TEXT('Z') ? Letter - TEXT('A') + TEXT('a') : Letter);
		Sum = (Sum ^ (Low & 0xFFu)) * 16777619u;
	}
	return Sum;
}

uint32 GloamWays::Hash(FName Name) { return Hash(Name.ToString()); }

int32 GloamWays::FaceOf(const FString& Region, const FGloamWayDown& Way)
{
	uint32 Sum = Hash(Region);
	Sum = HashCombine(Sum, Hash(Way.Shape));
	Sum = HashCombine(Sum, Hash(Way.Condition));
	Sum = HashCombine(Sum, Hash(Way.Past));
	return static_cast<int32>(Sum);
}

void GloamWays::Remember(FGloamWaysSave& Ways, const FString& Region, const FGloamWayDown& Way)
{
	if (!Way.IsValid()) { return; }
	Ways.Walked.Add(Way);
	Ways.Faces.Add(FaceOf(Region, Way));
	Repair(Ways);
}

bool GloamWays::HasFace(const FGloamWaysSave& Ways, int32 Face) { return Ways.Faces.Contains(Face); }

bool GloamWays::Ask(FGloamWaysSave& Ways, FName Extra)
{
	if (Extra.IsNone() || Ways.Waiting.Contains(Extra) || Ways.Waiting.Num() >= MostWaiting) { return false; }
	Ways.Waiting.Add(Extra);
	return true;
}

void GloamWays::Repair(FGloamWaysSave& Ways)
{
	Ways.Walked.RemoveAll([](const FGloamWayDown& One) { return !One.IsValid(); });
	if (Ways.Walked.Num() > MostWalked) { Ways.Walked.RemoveAt(0, Ways.Walked.Num() - MostWalked); }
	if (Ways.Faces.Num() > MostFaces) { Ways.Faces.RemoveAt(0, Ways.Faces.Num() - MostFaces); }
	Ways.Waiting.RemoveAll([](const FName& One) { return One.IsNone(); });
	if (Ways.Waiting.Num() > MostWaiting) { Ways.Waiting.RemoveAt(0, Ways.Waiting.Num() - MostWaiting); }
	Ways.Picked = FMath::Max(0, Ways.Picked);
	// A list with a gap would put the plates at other hatches, so it is all or nothing. Offer makes it anew.
	if (Ways.Offered.Num() > MostOffered || Ways.Offered.ContainsByPredicate([](const FGloamWayDown& One) { return !One.IsValid(); }))
	{
		Ways.Offered.Reset();
		Ways.OfferedAt = 0;
	}
	if (Ways.Next.Floor < 0 || Ways.Next.Visit < 0) { Ways.Next = FGloamWayDown(); }
}
