#include "Rules/GloamDiscoveries.h"

#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamLife.h"

namespace GloamDiscoveries
{
	// Numeric element IDs are persistent. Do not save a localized name, order
	// dependence or a pointer into a table. Shock on water keeps its old key.
	FName Event(const FPair& Pair)
	{
		const int32 A = GloamIndex(Pair.A), B = GloamIndex(Pair.B);
		return FName(*FString::Printf(TEXT("Pair_%02d_%02d"), FMath::Min(A,B), FMath::Max(A,B)));
	}

	const FPair* FromEvent(FName Id)
	{
		static const TMap<FName,const FPair*> Index = []()
		{
			TMap<FName,const FPair*> Entries;
			for (const auto& Pair : GloamElements::All()) { Entries.Add(Event(Pair), &Pair); }
			return Entries;
		}();
		return Index.FindRef(Id);
	}

	// Keep the order for reopening the guide and use the canonical pair in combat.
	// The field book saves other per-hero preferences alongside the named goals.
	static const FName PinKey(TEXT("Guide.PinnedReaction"));

	const FPair* Pinned(const FGloamHeroSave& Data, EGloamElement* First)
	{
		const int32 Id = Data.Goals.FindRef(PinKey);
		if (Id <= 0 || Id > 0xffff) { return nullptr; }
		const auto A = static_cast<EGloamElement>(Id >> 8);
		const auto B = static_cast<EGloamElement>(Id & 255);
		const FPair* Pair = GloamElements::Find(A,B);
		if (First && Pair) { *First = A; }
		return Pair;
	}

	bool TogglePin(UGloamHero& Hero, EGloamElement First, EGloamElement Next)
	{
		const FPair* Target = GloamElements::Find(First,Next);
		if (!Target) { return false; }
		return Hero.Change([Target, First, Next](FGloamHeroSave& Data)
		{
			if (Pinned(Data) == Target) { Data.Goals.Remove(PinKey); }
			else { Data.Goals.Add(PinKey,(GloamIndex(First) << 8) | GloamIndex(Next)); }
			return true;
		});
	}

	static FName Counter(const FPair& Pair)
	{
		return FName(*(FString(TEXT("React.")) + Event(Pair).ToString()));
	}

	int32 Times(const FGloamHeroSave& Data, const FPair& Pair)
	{
		return GloamLife::Counted(Data,Counter(Pair));
	}

	int32 Total(const FGloamHeroSave& Data)
	{
		int32 N = 0;
		for (const auto& Pair : GloamElements::All()) { N += Times(Data,Pair) > 0 ? 1 : 0; }
		return N;
	}

	bool Eligible(const FGloamFloorInfo& Info, bool bNoRewards)
	{
		return Info.Floor > 0 && !Info.IsMooring() && !Info.bPractice && !bNoRewards;
	}

	float Extra(const FPair& Pair, float Scale)
	{
		return Pair.Extra * Scale;
	}

	FString Hint(EGloamElement First, EGloamElement Next, float Scale)
	{
		using K = GloamElements::EEffect;
		const FPair* Combo=GloamElements::Find(First,Next);
		if (!Combo) { return GloamElements::Trait(Next); }
		const TCHAR* What=TEXT("");
		switch (Combo->Effect)
		{
		case K::Slow: What=TEXT(" and chill"); break;
		case K::Bind: What=TEXT(" and root"); break;
		case K::Stun: What=TEXT(" and interrupt"); break;
		case K::Scatter: What=TEXT(" and knock back"); break;
		case K::Draw: What=TEXT(" and pull"); break;
		case K::Expose: What=TEXT(" and expose"); break;
		case K::Weaken: What=TEXT(" and weaken"); break;
		case K::Poison: What=TEXT(" and poison"); break;
		case K::Burn: What=TEXT(" and burn"); break;
		case K::WetShock: case K::Surge: What=TEXT(" and jolt"); break;
		default: break;
		}
		return FString::Printf(TEXT("%s  +%d%% damage%s"),Combo->Name,FMath::RoundToInt(Extra(*Combo,Scale)*100.f),What);
	}

	FDiscovery Record(UGloamHero& Hero, const FPair& Pair)
	{
		FDiscovery Result;
		const FName Key = Counter(Pair);
		const bool bFirst = GloamLife::Counted(Hero.Data(),Key) == 0;
		// The tally does not affect derived combat stats. Commit the counter
		// before AddLens can broadcast or another target in this sweep reacts.
		Hero.Change([Key](FGloamHeroSave& Data)
		{
			GloamLife::Count(Data,Key);
			return false;
		});
		if (!bFirst || GloamLife::Counted(Hero.Data(),Key) != 1) { return Result; }
		Result.Number = Total(Hero.Data());
		if (Result.Number > 0 && Result.Number % Interval == 0)
		{
			// Fixed per hero and milestone. Saving again, turning a combination
			// around, or changing the floor never rolls the reward again.
			FRandomStream Reward(Hero.Data().HeroSeed ^ (0x23c42b1 + Result.Number*15331));
			const int32 Award = Result.Number / Interval;
			Result.Gift = GloamRules::RollLens(Reward,1,0.f);
			Result.Gift.Quality = FMath::Min(GloamConst::LensQualities, 1+(Award-1)/2);
			if (!Hero.AddLens(Result.Gift))
			{
				Result.Filings = GloamRules::GrindPrice(Result.Gift.Quality);
				Hero.AddFilings(Result.Filings);
			}
		}
		return Result;
	}

	FText Notice(const FPair& Pair, const FDiscovery& New)
	{
		FString Line = FString::Printf(TEXT("%s    %d / %d reactions"),Pair.Name,New.Number,GloamElements::All().Num());
		if (New.Filings > 0)
		{
			Line += FString::Printf(TEXT("    Tray full    +%d filings"),New.Filings);
		}
		else if (New.Gift.IsValid())
		{
			Line += FString::Printf(TEXT("    +%s lens    Quality %d"),*GloamRules::Lens(New.Gift.Kind).Name.ToString(),New.Gift.Quality);
		}
		return FText::FromString(Line);
	}
}
