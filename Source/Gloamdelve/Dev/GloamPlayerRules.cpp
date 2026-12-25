#include "GloamPlayerRules.h"

#if !UE_BUILD_SHIPPING

#include "Misc/Char.h"
#include "Misc/Parse.h"

namespace GloamPlayerRulesLocal
{
	bool ClassNamed(const FString& Word, EGloamHeroClass& Out)
	{
		const UEnum* Names = StaticEnum<EGloamHeroClass>();
		for (int32 Index = 0; Names && Index < GloamCount<EGloamHeroClass>(); ++Index)
		{
			if (Word.Equals(Names->GetNameStringByValue(Index), ESearchCase::IgnoreCase)) { Out = static_cast<EGloamHeroClass>(Index); return true; }
		}
		return false;
	}
}

// ---------------------------------------------------------------- What was asked for

bool GloamPlayerRules::ReadClasses(const FString& Words, TArray<EGloamHeroClass>& Out, FString& OutWhy)
{
	Out.Reset();
	TArray<FString> Each;
	Words.ParseIntoArray(Each, TEXT(","));
	for (FString Word : Each)
	{
		Word.TrimStartAndEndInline();
		EGloamHeroClass Which = EGloamHeroClass::Wizard;
		if (Word.Equals(TEXT("all"), ESearchCase::IgnoreCase))
		{
			for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index) { Out.AddUnique(static_cast<EGloamHeroClass>(Index)); }
		}
		else if (GloamPlayerRulesLocal::ClassNamed(Word, Which)) { Out.AddUnique(Which); }
		else { OutWhy = FString::Printf(TEXT("no class is called %s"), *Word); return false; }
	}
	if (Out.Num() == 0) { OutWhy = TEXT("no class was named: Wizard, Bellwarden, Harrier, Wickblade, Clockwright or all"); }
	return Out.Num() > 0;
}

bool GloamPlayerRules::ReadPlan(const TCHAR* Line, FPlan& Out, FString& OutWhy)
{
	Out = FPlan();
	OutWhy.Reset();
	FString Words;
	if (!FParse::Value(Line, TEXT("-GloamPlayer="), Words, false)) { return false; }
	if (!ReadClasses(Words, Out.Classes, OutWhy)) { return false; }
	FParse::Value(Line, TEXT("-GloamPlayerFloors="), Out.Floors);
	FParse::Value(Line, TEXT("-GloamPlayerMinutes="), Out.Minutes);
	FParse::Value(Line, TEXT("-GloamPlayerFrom="), Out.From);
	FParse::Value(Line, TEXT("-GloamPlayerSpeed="), Out.Speed);
	FParse::Value(Line, TEXT("-GloamPlayerSeed="), Out.Seed);
	FParse::Value(Line, TEXT("-GloamPlayerOut="), Out.Folder);
	FString Skill;
	if (FParse::Value(Line, TEXT("-GloamPlayerSkill="), Skill))
	{
		if (Skill.Equals(TEXT("new"), ESearchCase::IgnoreCase)) { Out.Skill = ESkill::New; }
		else if (Skill.Equals(TEXT("fair"), ESearchCase::IgnoreCase)) { Out.Skill = ESkill::Fair; }
		else if (Skill.Equals(TEXT("sharp"), ESearchCase::IgnoreCase)) { Out.Skill = ESkill::Sharp; }
		else { OutWhy = FString::Printf(TEXT("-GloamPlayerSkill is new, fair or sharp, not %s"), *Skill); return false; }
	}
	Out.Floors = FMath::Clamp(Out.Floors, 0, 500);
	Out.Minutes = FMath::Clamp(Out.Minutes, 0.5f, 600.f);
	Out.From = FMath::Clamp(Out.From, 1, 500);
	Out.Speed = FMath::Clamp(Out.Speed, 1.f, MostSpeed);
	return true;
}

float GloamPlayerRules::SpeedFor(float Wanted, float RealFrame)
{
	const float Most = RealFrame > 0.f ? LongestStep / RealFrame : MostSpeed;
	return FMath::Clamp(FMath::Min(Wanted, Most), 1.f, MostSpeed);
}

// ---------------------------------------------------------------- Stuck

GloamPlayerRules::EHelp GloamPlayerRules::FWatch::Step(float DeltaTime)
{
	Since += DeltaTime;
	if (Since < Limit + Helped * HelpEvery) { return EHelp::None; }
	++Helped;
	return Helped == 1 ? EHelp::Wander : Helped == 2 ? EHelp::Carry : EHelp::NextFloor;
}

bool GloamPlayerRules::FNearer::Note(const FString& Goal, float Away)
{
	float& Closest = Best.FindOrAdd(Goal, TNumericLimits<float>::Max());
	if (Closest == TNumericLimits<float>::Max()) { Closest = Away; return false; }        // to have a goal is no progress yet
	if (Away > Closest - Step) { return false; }
	Closest = Away;
	return true;
}

// ---------------------------------------------------------------- What a floor has cost

void GloamPlayerRules::FFrames::Add(float Seconds)
{
	const float Long = FMath::Max(Seconds, 0.f) * 1000.f;
	++In[FMath::Clamp(FMath::FloorToInt32(Long), 0, Buckets - 1)];
	Sum += Long;
	Longest = FMath::Max(Longest, Long);
	++Count;
}

void GloamPlayerRules::FFrames::Add(const FFrames& Other)
{
	for (int32 Index = 0; Index < Buckets; ++Index) { In[Index] += Other.In[Index]; }
	Sum += Other.Sum;
	Longest = FMath::Max(Longest, Other.Longest);
	Count += Other.Count;
}

float GloamPlayerRules::FFrames::Slow() const
{
	const int32 Above = Count / 100;
	int32 Seen = 0;
	for (int32 Index = Buckets - 1; Index >= 0; --Index)
	{
		Seen += In[Index];
		if (Seen > Above) { return Index == Buckets - 1 ? Longest : FMath::Min(static_cast<float>(Index + 1), Longest); }
	}
	return 0.f;
}

int32 GloamPlayerRules::FTally::Items() const
{
	int32 Sum = 0;
	for (const int32 One : Found) { Sum += One; }
	return Sum;
}

void GloamPlayerRules::FTally::Add(const FTally& Other)
{
	Seconds += Other.Seconds;
	FightSeconds += Other.FightSeconds;
	Deaths += Other.Deaths;
	Blows += Other.Blows;
	Lost += Other.Lost;
	Damage += Other.Damage;
	Foes += Other.Foes;
	LivesTimed += Other.LivesTimed;
	LivesSum += Other.LivesSum;
	for (int32 Index = 0; Index < GloamCount<EGloamRarity>(); ++Index) { Found[Index] += Other.Found[Index]; }
	Tonics += Other.Tonics;
	Stuck += Other.Stuck;
	Frames.Add(Other.Frames);
}

FString GloamPlayerRules::FTally::Best() const
{
	int32 Top = INDEX_NONE;
	for (int32 Index = 0; Index < GloamCount<EGloamRarity>(); ++Index)
	{
		if (Found[Index] > 0 && (Top == INDEX_NONE || GloamRarityRank(static_cast<EGloamRarity>(Index)) > GloamRarityRank(static_cast<EGloamRarity>(Top)))) { Top = Index; }
	}
	const UEnum* Names = StaticEnum<EGloamRarity>();
	return Top == INDEX_NONE || !Names ? FString(TEXT("-")) : Names->GetNameStringByValue(Top);
}

FString GloamPlayerRules::FTally::FoundLine() const
{
	const UEnum* Names = StaticEnum<EGloamRarity>();
	FString Out;
	for (int32 Index = 0; Names && Index < GloamCount<EGloamRarity>(); ++Index)
	{
		if (Found[Index] > 0) { Out += FString::Printf(TEXT("%s%s %d"), Out.IsEmpty() ? TEXT("") : TEXT(" "), *Names->GetNameStringByValue(Index), Found[Index]); }
	}
	return Out;
}

// ---------------------------------------------------------------- The table

FString GloamPlayerRules::Cell(const FString& Text)
{
	FString Out = Text.Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" "));
	if (!Out.Contains(TEXT(",")) && !Out.Contains(TEXT("\""))) { return Out; }
	return TEXT("\"") + Out.Replace(TEXT("\""), TEXT("\"\"")) + TEXT("\"");
}

FString GloamPlayerRules::Row(const TArray<FString>& Cells)
{
	FString Out;
	for (int32 Index = 0; Index < Cells.Num(); ++Index) { Out += (Index > 0 ? TEXT(",") : TEXT("")) + Cell(Cells[Index]); }
	return Out;
}

const TArray<FString>& GloamPlayerRules::Heads()
{
	static const TArray<FString> All = {
		TEXT("what"), TEXT("class"), TEXT("minute"), TEXT("floor"), TEXT("seed"), TEXT("region"), TEXT("place"), TEXT("seconds"), TEXT("end"), TEXT("deaths"),
		TEXT("blows"), TEXT("lives_lost"), TEXT("tonics"), TEXT("damage_s"), TEXT("foes"), TEXT("foe_life_s"), TEXT("level"), TEXT("items"), TEXT("best"), TEXT("found"),
		TEXT("seen"), TEXT("frame_ms"), TEXT("frame_1pct_ms"), TEXT("frame_worst_ms"), TEXT("memory_mb"), TEXT("commit_mb"), TEXT("stuck"), TEXT("note") };
	return All;
}

FString GloamPlayerRules::Kind(const FString& Line)
{
	FString Out;
	bool bNumber = false;
	for (int32 Index = 0; Index < Line.Len(); ++Index)
	{
		const TCHAR Letter = Line[Index];
		const bool bHex = Letter == TEXT('0') && Index + 1 < Line.Len() && Line[Index + 1] == TEXT('x');
		if (bHex)
		{
			Index += 2;
			while (Index < Line.Len() && FChar::IsHexDigit(Line[Index])) { ++Index; }
			--Index;
		}
		if (bHex || FChar::IsDigit(Letter))
		{
			if (!bNumber) { Out.AppendChar(TEXT('#')); }
			bNumber = true;
			continue;
		}
		// 12.5 and 1,200 are one number.
		if (bNumber && (Letter == TEXT('.') || Letter == TEXT(',')) && Index + 1 < Line.Len() && FChar::IsDigit(Line[Index + 1])) { continue; }
		bNumber = false;
		Out.AppendChar(Letter);
	}
	return Out.Left(160);
}

// ---------------------------------------------------------------- Pages

EGloamKey GloamPlayerRules::WayTo(const TArray<FGloamHot>& Hots, const FSlateRect& From, int32 FromId, int32 WantedId, int32& OutSteps)
{
	OutSteps = 0;
	if (FromId == WantedId) { return EGloamKey::None; }
	struct FStep { int32 Id; EGloamKey First; int32 Far; };
	TArray<FStep> Open;
	TSet<int32> Known;
	Known.Add(FromId);
	Open.Add({ FromId, EGloamKey::None, 0 });
	for (int32 At = 0; At < Open.Num() && Open.Num() < 2000; ++At)
	{
		const FStep Now = Open[At];
		const FGloamHot* Box = Hots.FindByPredicate([&Now](const FGloamHot& One) { return One.Id == Now.Id; });
		for (const EGloamKey Way : { EGloamKey::Up, EGloamKey::Down, EGloamKey::Left, EGloamKey::Right })
		{
			const int32 Next = GloamNav::Pick(Hots, At == 0 || !Box ? From : Box->Box, Now.Id, Way);
			if (Next == 0 || Known.Contains(Next)) { continue; }
			Known.Add(Next);
			const EGloamKey First = At == 0 ? Way : Now.First;
			if (Next == WantedId) { OutSteps = Now.Far + 1; return First; }
			Open.Add({ Next, First, Now.Far + 1 });
		}
	}
	return EGloamKey::None;
}

// Today's Dive lends level 30 for floor 23 to 25. A hero who came down floor by floor is about there.
int32 GloamPlayerRules::LevelFor(int32 Floor) { return FMath::Clamp(FMath::RoundToInt32(Floor * 1.2f), 1, 200); }

#endif
