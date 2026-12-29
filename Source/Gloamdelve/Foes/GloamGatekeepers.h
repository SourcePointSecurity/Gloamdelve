// The gatekeepers of the further reaches. Their order in the chart and the hall, their three
// exclusive scores and their combat actors all use this table.
#pragma once

#include "GloamBossMoods.h"

namespace GloamGatekeepers
{
	inline constexpr int32 Primaries = 22 + 36;
	inline constexpr int32 Rivals = 18 + 12;
	inline constexpr int32 Count = Primaries + Rivals;

	struct FEntry
	{
		EGloamFoeKind Kind;
		EGloamBiome Region;
		EGloamElement Element;
		EGloamMote Mote;
		EGloamMote Trace;
		EGloamFoeKind Minion;
		FLinearColor Tint;
		int32 Signature;
	};

	constexpr bool IsKeeper(EGloamFoeKind Kind)
	{
		return (Kind >= EGloamFoeKind::KilnCaptain && Kind <= EGloamFoeKind::LastAurora)
			|| (Kind >= EGloamFoeKind::SableMaw && Kind <= EGloamFoeKind::KeeperOfDawn)
			|| (Kind >= EGloamFoeKind::BaleenMonarch && Kind <= EGloamFoeKind::SunBelow);
	}
	// Regular foes were saved between groups. Keep the artwork and fight tables dense.
	constexpr int32 Index(EGloamFoeKind Kind)
	{
		if (Kind >= EGloamFoeKind::BaleenMonarch)
		{
			return 40 + static_cast<int32>(Kind) - static_cast<int32>(EGloamFoeKind::BaleenMonarch);
		}
		return Kind >= EGloamFoeKind::SableMaw
			? 16 + static_cast<int32>(Kind) - static_cast<int32>(EGloamFoeKind::SableMaw)
			: static_cast<int32>(Kind) - static_cast<int32>(EGloamFoeKind::KilnCaptain);
	}
	constexpr bool IsRival(EGloamFoeKind Kind)
	{
		return (Kind >= EGloamFoeKind::BellDiver && Kind <= EGloamFoeKind::KeeperOfDawn)
			|| (Kind >= EGloamFoeKind::SootHound && Kind <= EGloamFoeKind::SunBelow);
	}
	const FEntry* Find(EGloamFoeKind Kind);
	// The element of a boss's standard marks, including the first eight.
	// Individual special attacks can carry their own element.
	EGloamElement SignatureElement(EGloamFoeKind Kind);
	EGloamFoeKind HomeOf(EGloamBiome Region);
	EGloamFoeKind RivalOf(EGloamBiome Region);
	const TCHAR* MoveName(int32 Move);
	void Write(int32 Move, const FGloamScoreIn& In, const FRandomStream& Dice, TArray<FGloamFuse>& Out);
}
