// Optional one-use tools in ordinary rooms. Every one uses the existing
// one-press prompt and leaves the flow grid and the room's exits untouched.
#pragma once

#include "World/GloamUsable.h"

struct FGloamLayout;
enum class EGloamHum : uint8;
namespace GloamFloorCodec { class FWriter; class FRow; }

namespace GloamWaystations
{
	inline constexpr int32 First = static_cast<int32>(EGloamUsable::Sextant);
	inline constexpr int32 Total = static_cast<int32>(EGloamUsable::SignalFlare) - First + 1;
	inline constexpr const char* Section = "PartStation";

	struct FTool
	{
		EGloamUsable Kind;
		const char* Id;
		FName Mesh;
		FText Verb;
		FText Result;
	};

	struct FStation
	{
		EGloamUsable Kind = EGloamUsable::Count;
		FIntPoint Cell = FIntPoint(-1, -1);
		bool bSpent = false;
		bool Active() const { return Kind >= EGloamUsable::Sextant && Kind <= EGloamUsable::SignalFlare && Cell.X >= 0 && Cell.Y >= 0 && !bSpent; }
		void Write(GloamFloorCodec::FWriter& Out) const;
		static FStation Read(const GloamFloorCodec::FRow& Row);
	};

	constexpr bool IsRisk(EGloamUsable Kind)
	{
		return Kind == EGloamUsable::ReefGong || Kind == EGloamUsable::SignalFlare;
	}
	EGloamHum NearSound(EGloamUsable Kind);
	const FTool* Find(EGloamUsable Kind);
	const FTool* Usual(EGloamBiome Region, int32 Step);     // customary tool shown in the chart
	bool Eligible(int32 Floor);
	bool Allowed(EGloamUsable Kind, bool bPlain, int32 Scheduled);
	EGloamUsable Pick(EGloamBiome Region, int32 Floor, int32 Seed, bool bSecrets);
	FIntPoint Fit(const FGloamLayout& Layout, int32 RoomIndex, const TSet<FIntPoint>& Taken, int32 Seed, FIntPoint Wanted = FIntPoint(-1,-1), TArray<FIntPoint>* ClearCells = nullptr);
	TArray<FIntPoint> Reveal(const FGloamLayout& Layout, EGloamUsable Kind);
	float Reach(EGloamUsable Kind);
	int32 Filings(int32 Floor);
}
