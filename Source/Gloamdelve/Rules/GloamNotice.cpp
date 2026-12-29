#include "Rules/GloamNotice.h"
#include "Rules/GloamAtlas.h"

#include "Rules/GloamTrust.h"

int32 GloamNotice::FirstAlways() { return 9; }

FName GloamNotice::OfPlace(EGloamBiome Biome)
{
	if (const GloamAtlas::FLand* Land = GloamAtlas::Find(Biome)) { return FName(Land->Key); }
	switch (Biome)
	{
	case EGloamBiome::DrownedHalls: return TEXT("DrownedHalls");
	case EGloamBiome::KelpGardens:  return TEXT("KelpGardens");
	case EGloamBiome::BoilerDeeps:  return TEXT("BoilerDeeps");
	case EGloamBiome::GlassReef:    return TEXT("GlassReef");
	case EGloamBiome::StarVault:    return TEXT("StarVault");
	case EGloamBiome::InkArchive:   return TEXT("InkArchive");
	case EGloamBiome::FrostedPumps: return TEXT("FrostedPumps");
	case EGloamBiome::Town:         return TEXT("Town");
	case EGloamBiome::Maw:          return TEXT("Maw");
	case EGloamBiome::Salt:         return TEXT("Salt");
	case EGloamBiome::Rootwell:     return TEXT("Rootwell");
	default:                        return FName();
	}
}

void GloamNotice::FNow::Add(FName Subject, bool bLasts)
{
	if (!Subject.IsNone()) { Fresh.Add(Subject, bLasts ? -1.f : FreshFor); }
}

void GloamNotice::FNow::Step(float Seconds)
{
	TArray<FName> Over;
	for (TPair<FName, float>& Pair : Fresh)
	{
		if (Pair.Value < 0.f) { continue; }
		Pair.Value -= Seconds;
		if (Pair.Value <= 0.f) { Over.Add(Pair.Key); }
	}
	for (const FName Each : Over) { Fresh.Remove(Each); }
}

namespace GloamNoticeLocal
{
	// What was just done and the land go first. The rest is drawn: the room most often, then the floor and the hero, then what fits always.
	enum EGroup : uint8 { First, OfTheRoom, OfTheFloor, OfTheHero, Always, Groups };
	constexpr int32 Weight[Groups] = { 0, 4, 3, 3, 2 };

	EGroup GroupOf(int32 Index)
	{
		static const TArray<uint8> All = []()
		{
			TArray<uint8> Out;
			for (const FName Each : GloamNotice::Subjects())
			{
				const FString Name = Each.ToString();
				const int32 At = Out.Num();
				Out.Add(At >= GloamNotice::FirstAlways() && At < GloamNotice::FirstAlways() + GloamNotice::Always ? Always
					: Name.StartsWith(TEXT("Room.")) ? OfTheRoom : Name.StartsWith(TEXT("Floor.")) ? OfTheFloor
					: Name.StartsWith(TEXT("Habit.")) || Name.StartsWith(TEXT("Scar.")) ? OfTheHero : First);
			}
			return Out;
		}();
		return static_cast<EGroup>(All[Index]);
	}
}

int32 GloamNotice::Pick(FGloamHeroSave& Hero, EGloamCompanion Who, const FNow& Now, FRandomStream& Rng)
{
	const FGloamCompanionState* State = Hero.Companions.Find(Who);
	if (GloamTrust::IdOf(Who).IsNone() || !State || !State->bKnown) { return INDEX_NONE; }
	FGloamBond& Between = GloamTrust::BondFor(Hero, Who);
	const TArray<FName>& All = Subjects();
	const auto IsAlways = [](int32 Index) { return Index >= FirstAlways() && Index < FirstAlways() + Always; };
	for (int32 Index = 0; Index < All.Num(); ++Index) { if (Now.Fresh.Contains(All[Index])) { Between.Met.AddUnique(All[Index]); } }
	// Everything that had its moment was said: from the beginning, but not with the one said last.
	FName Last;
	bool bAllSaid = true;
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		if ((IsAlways(Index) || Between.Met.Contains(All[Index])) && !Between.Said.Contains(All[Index])) { bAllSaid = false; break; }
	}
	if (bAllSaid && Between.Said.Num() > 0)
	{
		Last = Between.Said.Last();
		Between.Said.RemoveAt(0, Between.Said.Num() - FMath::Min(8, Between.Said.Num() / 2));       // the newest are still in everybody's ear
		Between.Met.Reset();
		for (int32 Index = 0; Index < All.Num(); ++Index) { if (Now.Fresh.Contains(All[Index])) { Between.Met.Add(All[Index]); } }
	}
	TArray<int32> Ready[GloamNoticeLocal::Groups];
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		const FName Id = All[Index];
		if (Between.Said.Contains(Id) || Id == Last) { continue; }
		if (IsAlways(Index) || Now.Fresh.Contains(Id)) { Ready[GloamNoticeLocal::GroupOf(Index)].Add(Index); }
	}
	int32 Group = GloamNoticeLocal::First;
	if (Ready[Group].Num() == 0)
	{
		int32 Total = 0;
		for (int32 Each = 1; Each < GloamNoticeLocal::Groups; ++Each) { Total += Ready[Each].Num() > 0 ? GloamNoticeLocal::Weight[Each] : 0; }
		if (Total == 0) { return INDEX_NONE; }
		int32 Left = Rng.RandHelper(Total);
		for (int32 Each = 1; Each < GloamNoticeLocal::Groups; ++Each)
		{
			if (Ready[Each].Num() == 0) { continue; }
			Group = Each;
			Left -= GloamNoticeLocal::Weight[Each];
			if (Left < 0) { break; }
		}
	}
	const TArray<int32>& From = Ready[Group];
	const int32 Out = From[Rng.RandHelper(From.Num())];
	Between.Said.Add(All[Out]);
	return Out;
}

void GloamNotice::Repair(FGloamHeroSave& Hero)
{
	// Names of a later version may stay, but not without end.
	for (FGloamBond& Each : Hero.Company.Bonds)
	{
		if (Each.Said.Num() > 400) { Each.Said.Reset(); }
		if (Each.Met.Num() > 400) { Each.Met.Reset(); }
	}
}
