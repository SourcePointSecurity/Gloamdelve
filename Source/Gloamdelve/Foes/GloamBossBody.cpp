#include "GloamBossBody.h"

#include "GloamPuppet.h"
#include "Rules/GloamQuality.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/PackageName.h"

namespace GloamBossBodyLocal
{
	void PutOn(UGloamPuppet& Puppet, const GloamBossBody::FPiece& Piece, FName Own, bool bShadow)
	{
		UStaticMeshComponent* Part = nullptr;
		if (!Own.IsNone()) { Part = Puppet.AddPart(FName(Piece.Joint), Own, Piece.bLeft); }
		else if (Piece.Old) { Part = Puppet.AddPiece(FName(Piece.Joint), FName(Piece.Old), FTransform(Piece.OldTurn.Quaternion(), Piece.OldAt, Piece.OldScale), Piece.bLeft); }
		if (Part && !bShadow) { Part->SetCastShadow(false); }
	}
}

bool GloamBossBody::Has(const FString& MeshName)
{
	return FPackageName::DoesPackageExist(TEXT("/Game/Meshes/") + MeshName);
}

void GloamBossBody::Versions(const TCHAR* Own, TArray<FString>& Out)
{
	for (const TCHAR* Ending : { TEXT(""), TEXT("_HD"), TEXT("_Hurt"), TEXT("_Hurt_HD") }) { Out.Add(FString(Own) + Ending); }
}

FName GloamBossBody::Best(const TCHAR* Own, bool bHurt)
{
	if (!Own) { return NAME_None; }
	const bool bRich = GloamQuality::Level() != GloamQuality::Small;
	const FString Whole(Own);
	// The version for the other quality level is better than a sound piece on a battered body, or than none.
	for (const bool bWorn : { true, false })
	{
		if (bWorn && !bHurt) { continue; }
		const FString Name = bWorn ? Whole + TEXT("_Hurt") : Whole;
		const FString First = bRich ? Name + TEXT("_HD") : Name;
		if (Has(First)) { return FName(*First); }
		const FString Second = bRich ? Name : Name + TEXT("_HD");
		if (Has(Second)) { return FName(*Second); }
	}
	return NAME_None;
}

FName GloamBossBody::Loose(const TCHAR* Own, const TCHAR* Old, float OldScale, float& OutScale)
{
	const FName Drawn = Best(Own);
	OutScale = Drawn.IsNone() ? OldScale : 1.f;
	return Drawn.IsNone() ? FName(Old) : Drawn;
}

const TCHAR* GloamBossBody::Thing(const TCHAR* Own, const TCHAR* Old)
{
	const FName Drawn = Best(Own);
	if (Drawn.IsNone()) { return Old; }
	// The letters stay where they are, however many names are added after them.
	static TMap<FName, TUniquePtr<FString>> Kept;
	TUniquePtr<FString>& Name = Kept.FindOrAdd(Drawn);
	if (!Name) { Name = MakeUnique<FString>(Drawn.ToString()); }
	return **Name;
}

void GloamBossBody::Wear(UGloamPuppet& Puppet, TConstArrayView<FPiece> Pieces, bool bShadow)
{
	for (const FPiece& Piece : Pieces) { GloamBossBodyLocal::PutOn(Puppet, Piece, Best(Piece.Own), bShadow); }
}

void GloamBossBody::WearHurt(UGloamPuppet& Puppet, TConstArrayView<FPiece> Pieces)
{
	for (const FPiece& Piece : Pieces)
	{
		const FName Battered = Best(Piece.Own, true);
		if (Battered.IsNone() || !Battered.ToString().Contains(TEXT("_Hurt"))) { continue; }
		Puppet.SwapPart(FName(Piece.Joint), NAME_None);
		GloamBossBodyLocal::PutOn(Puppet, Piece, Battered, true);
	}
}
