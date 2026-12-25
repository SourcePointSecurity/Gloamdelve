// How the two bosses of round four, second half, put on their bodies: the pieces made for them (Docs/ART_V4B.md, part Bosses) as
// soon as they are imported, in the version for the quality level and for a body that has taken blows; pieces of older creatures
// until then. Also for the things of their arenas.
#pragma once

#include "CoreMinimal.h"
#include "Containers/ArrayView.h"

class UGloamPuppet;

namespace GloamBossBody
{
	// One piece on one joint. The old piece needs a place of its own, because it was drawn for another body.
	struct FPiece
	{
		const TCHAR* Joint = nullptr;
		const TCHAR* Own = nullptr;             // drawn with its pivot on the joint
		bool bLeft = false;                     // turned over: the pair was drawn for the right side
		const TCHAR* Old = nullptr;             // null: nothing is there until its own piece is
		FVector OldAt = FVector::ZeroVector;
		FRotator OldTurn = FRotator::ZeroRotator;
		FVector OldScale = FVector::OneVector;
	};

	bool Has(const FString& MeshName);                              // imported
	FName Best(const TCHAR* Own, bool bHurt = false);               // None when no version of it is there
	FName Loose(const TCHAR* Own, const TCHAR* Old, float OldScale, float& OutScale);     // for things that stand in the world

	// The name of a thing in an arena, good for as long as the program runs.
	const TCHAR* Thing(const TCHAR* Own, const TCHAR* Old);

	void Wear(UGloamPuppet& Puppet, TConstArrayView<FPiece> Pieces, bool bShadow = true);
	void WearHurt(UGloamPuppet& Puppet, TConstArrayView<FPiece> Pieces);    // dents and tears, for the pieces that have them

	// Everything there is of one piece: plain, for high quality, and both of them battered.
	void Versions(const TCHAR* Own, TArray<FString>& Out);
}
