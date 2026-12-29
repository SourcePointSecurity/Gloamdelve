#pragma once

#include "GloamTypes.h"

class UGloamHero;

namespace GloamAttributePreview
{
	constexpr int32 Batch = 10;
	constexpr int32 Cost(int32 Available, int32 Requested)
	{
		return Available <= 0 || Requested <= 0 ? 0 : (Available < Requested ? Available : Requested);
	}

	enum class EUnit : uint8 { Points, Amount, Percent, Seconds };

	struct FLine
	{
		FString Name;
		EUnit Unit;
		float Now;
		float One;
		float Many;
		bool bLowerIsBetter = false;
		bool bAtLimit = false;

		bool Better(float After) const { return bLowerIsBetter ? After < Now : After > Now; }
	};

	struct FPreview
	{
		EGloamAttribute Attribute = EGloamAttribute::Count;
		int32 Own = 0;              // starting points and investments, without bonuses
		int32 Bonus = 0;
		int32 Available = 0;
		int32 OneCost = 0;
		int32 ManyCost = 0;
		int32 NextMark = 0;
		bool bGaugeFromBlows = false;
		bool bNoGain = false;
		TArray<FLine> Lines;       // attribute total first, then the stats it affects

		FString Note() const;
	};

	// With zero points, One is an explicitly hypothetical next point at the
	// current level. OneCost and ManyCost still show what can actually be spent.
	FPreview Calculate(const UGloamHero& Hero, EGloamAttribute Attribute);
	FString Blurb(const UGloamHero& Hero, EGloamAttribute Attribute);
	FString Value(EUnit Unit, float Number);
	FString Change(const FLine& Line, float After);
	FString SpendLabel(int32 Cost);

	// A page can be painted hundreds of times without focus or gear changing.
	// Rebuild the two trial sheets only when the selection or the hero changes.
	class FCache
	{
	public:
		FCache() = default;
		~FCache();
		FCache(const FCache&) = delete;
		FCache& operator=(const FCache&) = delete;
		const FPreview& Get(UGloamHero& Hero, EGloamAttribute Attribute);

	private:
		void Detach();
		void Invalidate() { bDirty = true; }
		TWeakObjectPtr<UGloamHero> Owner;
		FDelegateHandle Handle;
		bool bDirty = true;
		FPreview Cached;
	};
}
