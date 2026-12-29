// Editor only. A fresh Third Person skeleton lacks the costume bones in our meshes.
// Register them without spawning preview actors or queuing sequence compression.
#if WITH_EDITOR
#include "Gloamdelve.h"
#include "Animation/Skeleton.h"
#include "AssetCompilingManager.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

namespace GloamCostumeBones
{
	static TAutoConsoleVariable<int32> Checked(TEXT("Gloam.CostumeMeshesChecked"), 0,
		TEXT("Number of verified meshes in the most recent costume bone pass."), ECVF_ReadOnly);

	static void Merge()
	{
		Checked.AsVariable()->Set(0, ECVF_SetByCode);
		if (!IsRunningCommandlet())
		{
			UE_LOG(LogGloam, Error, TEXT("Use ue_skeleton_bones.py in a separate editor commandlet."));
			return;
		}
		TStrongObjectPtr<USkeleton> Skeleton(LoadObject<USkeleton>(nullptr,
			TEXT("/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin")));
		if (!Skeleton.IsValid())
		{
			UE_LOG(LogGloam, Error, TEXT("No project mannequin skeleton."));
			return;
		}
		TArray<FString> Names;
		IFileManager::Get().FindFiles(Names, *(FPaths::ProjectContentDir() / TEXT("Bodies/SK_*.uasset")), true, false);
		Names.Sort();
		if (Names.IsEmpty())
		{
			UE_LOG(LogGloam, Error, TEXT("No character meshes in Content/Bodies."));
			return;
		}
		TArray<TStrongObjectPtr<USkeletalMesh>> Meshes;
		for (const FString& File : Names)
		{
			const FString Name = FPaths::GetBaseFilename(File);
			const FString Path = FString::Printf(TEXT("/Game/Bodies/%s.%s"), *Name, *Name);
			USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Path);
			if (!Mesh || Mesh->GetSkeleton() != Skeleton.Get())
			{
				UE_LOG(LogGloam, Error, TEXT("Unexpected skeleton or missing body %s"), *Name);
				return;
			}
			Meshes.Emplace(Mesh);
		}
		FAssetCompilingManager::Get().FinishAllCompilation();
		const int32 Before = Skeleton->GetReferenceSkeleton().GetRawBoneNum();
		for (const TStrongObjectPtr<USkeletalMesh>& Mesh : Meshes)
		{
			if (!Skeleton->MergeAllBonesToBoneTree(Mesh.Get(), false))
			{
				UE_LOG(LogGloam, Error, TEXT("Could not merge bones from %s"), *Mesh->GetName());
				return;
			}
		}
		const FReferenceSkeleton& Ref = Skeleton->GetReferenceSkeleton();
		for (const TStrongObjectPtr<USkeletalMesh>& Mesh : Meshes)
		{
			const FReferenceSkeleton& Source = Mesh->GetRefSkeleton();
			for (int32 Index = 0; Index < Source.GetRawBoneNum(); ++Index)
			{
				if (Ref.FindBoneIndex(Source.GetBoneName(Index)) == INDEX_NONE)
				{
					UE_LOG(LogGloam, Error, TEXT("Unregistered bone in %s"), *Mesh->GetName());
					return;
				}
			}
		}
		UE_LOG(LogGloam, Display, TEXT("Verified %d meshes. Bone count %d -> %d."), Meshes.Num(), Before, Ref.GetRawBoneNum());
		Checked.AsVariable()->Set(Meshes.Num(), ECVF_SetByCode);
	}

	static FAutoConsoleCommand Bones(TEXT("Gloam.MergeCostumeBones"), TEXT("Merge the project character bones in memory."),
		FConsoleCommandDelegate::CreateStatic(&Merge));
}
#endif
