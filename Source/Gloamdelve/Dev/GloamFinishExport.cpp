// Export paired meshes from an existing project for Tools/finish_bake.cpp.
// Only CPU data, no map or actor needed. Never modifies a loaded asset.
#if WITH_EDITOR
#include "Gloamdelve.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "StaticMeshResources.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace GloamFinishExport
{
	// The GPU fallback for a Nanite asset can be reduced to only 3,000
	// triangles. Read source model zero instead, with a vertex per corner.
	static bool Original(FArchive& Out,const UStaticMesh& Shape)
	{
		if (!Shape.IsMeshDescriptionValid(0)) { return false; }
		const FMeshDescription* Raw=Shape.GetMeshDescription(0);
		if (!Raw || !Raw->Triangles().Num()) { return false; }
		FStaticMeshConstAttributes Attributes(*Raw);
		const auto Points=Raw->GetVertexPositions();
		const auto Normals=Attributes.GetVertexInstanceNormals();
		const auto Colours=Attributes.GetVertexInstanceColors();
		if (!Normals.IsValid() || !Colours.IsValid()) { return false; }
		uint32 V=Raw->Triangles().Num()*3, UVs=0;
		Out<<V<<V<<V<<UVs;
		for (const FTriangleID Face:Raw->Triangles().GetElementIDs())
		{
			for (const FVertexInstanceID Id:Raw->GetTriangleVertexInstances(Face))
			{
				const FVector3f Point=Points[Raw->GetVertexInstanceVertex(Id)];
				const FVector3f Normal=Normals[Id];
				const FVector4f Rgba=Colours[Id];
				FColor Colour=FLinearColor(Rgba.X,Rgba.Y,Rgba.Z,Rgba.W).ToFColor(true);
				float Fields[]={Point.X,Point.Y,Point.Z,Normal.X,Normal.Y,Normal.Z,0.f,0.f};
				Out.Serialize(Fields,sizeof(Fields));
				Out.Serialize(&Colour,sizeof(FColor));
			}
		}
		for (uint32 I=0;I<V;++I) { Out<<I; }
		UE_LOG(LogGloam,Display,TEXT("FINISH original %s faces %u"),*Shape.GetName(),V/3);
		return !Out.IsError();
	}

	static bool Mesh(FArchive& Out, const FString& Name, bool bCage)
	{
		const FString Asset=TEXT("/Game/Meshes/SM_")+Name+TEXT(".SM_")+Name;
		UStaticMesh* Shape=LoadObject<UStaticMesh>(nullptr,*Asset);
		if (!bCage && Shape) { return Original(Out,*Shape); }
		if (!Shape || !Shape->GetRenderData() || Shape->GetRenderData()->LODResources.IsEmpty()) { return false; }
		const FStaticMeshLODResources& Lod=Shape->GetRenderData()->LODResources[0];
		const auto& Positions=Lod.VertexBuffers.PositionVertexBuffer;
		const auto& Static=Lod.VertexBuffers.StaticMeshVertexBuffer;
		const auto& Colours=Lod.VertexBuffers.ColorVertexBuffer;
		uint32 V=Positions.GetNumVertices();
		uint32 N=Lod.IndexBuffer.GetNumIndices();
		uint32 C=Colours.GetNumVertices();
		uint32 UVs=Static.GetNumTexCoords();
		if (!V || !N || (bCage && UVs<2) || N%3 || !Positions.GetVertexData() || !Static.GetTangentData()) { return false; }
		Out<<V<<N<<C<<UVs;
		for (uint32 I=0;I<V;++I)
		{
			FVector3f Point=Positions.VertexPosition(I);
			const FVector4f Normal=Static.VertexTangentZ(I);
			const FVector2f St=Static.GetVertexUV(I,bCage?1:0);
			FColor Colour=C==V ? Colours.VertexColor(I) : FColor(128,128,128,0);
			float Raw[]={Point.X,Point.Y,Point.Z,Normal.X,Normal.Y,Normal.Z,St.X,St.Y};
			Out.Serialize(Raw,sizeof(Raw));
			Out.Serialize(&Colour,sizeof(FColor));
		}
		const FIndexArrayView Indices=Lod.IndexBuffer.GetArrayView();
		if (uint32(Indices.Num())!=N) { return false; }
		for (uint32 I=0;I<N;++I)
		{
			uint32 Index=Indices[I];
			Out<<Index;
		}
		return !Out.IsError();
	}

	static bool Map(FArchive& Out,const FString& Key)
	{
		const FString Asset=TEXT("/Game/Textures/Hd/T_")+Key+TEXT(".T_")+Key;
		UTexture2D* Tex=LoadObject<UTexture2D>(nullptr,*Asset);
		if (!Tex || Tex->Source.GetFormat()!=TSF_BGRA8) { return false; }
		int32 W=Tex->Source.GetSizeX(),H=Tex->Source.GetSizeY();
		TArray64<uint8> Bytes;
		if (!Tex->Source.GetMipData(Bytes,0) || Bytes.Num()!=int64(W)*H*4) { return false; }
		Out<<W<<H;
		Out.Serialize(Bytes.GetData(),Bytes.Num());
		return !Out.IsError();
	}

	static void Export(const TArray<FString>& Args)
	{
		const FString Dest=FPaths::ProjectSavedDir()/TEXT("GloamFinish2K");
		TArray<FString> Keys;
		if (Args.IsEmpty() || !FFileHelper::LoadFileToStringArray(Keys,*Args[0])) { UE_LOG(LogGloam,Error,TEXT("FINISH no input list")); return; }
		IFileManager::Get().MakeDirectory(*Dest,true);
		int32 Good=0;
		for (FString Key:Keys)
		{
			Key.TrimStartAndEndInline();
			if (Key.IsEmpty() || !Key.Equals(FPaths::GetCleanFilename(Key)) || Key.Contains(TEXT("."))) { continue; }
			const FString High=Key.Contains(TEXT("_HDL"))?Key.Replace(TEXT("_HDL"),TEXT("_HD")):Key+TEXT("_HD");
			const FString Path=Dest/(Key+TEXT(".finish"));
			if (FPaths::FileExists(Path)) { ++Good; continue; }
			const FString Temp=Path+TEXT(".partial");
			TUniquePtr<FArchive> File(IFileManager::Get().CreateFileWriter(*Temp));
			if (!File) { UE_LOG(LogGloam,Error,TEXT("FINISH output error %s"),*Key); return; }
			uint32 Magic=0x454e4946;
			*File<<Magic;
			const bool bLow=Mesh(*File,Key,true);
			const bool bHigh=bLow && Mesh(*File,High,false);
			const bool bNormals=bHigh && Map(*File,Key+TEXT("_N"));
			const bool bPaint=bNormals && Map(*File,Key+TEXT("_P"));
			const bool bOk=File->Close() && bPaint;
			File.Reset();
			if (bOk && IFileManager::Get().Move(*Path,*Temp))
			{
				UE_LOG(LogGloam,Display,TEXT("FINISH pair %s"),*Key);
				++Good;
			}
			else { UE_LOG(LogGloam,Error,TEXT("FINISH %s failed low %d high %d normals %d paint %d"),*Key,bLow,bHigh,bNormals,bPaint); }
		}
		UE_LOG(LogGloam,Display,TEXT("FINISH complete %d / %d"),Good,Keys.Num());
	}
	static FAutoConsoleCommand Command(TEXT("Gloam.ExportFinish"),TEXT("Export light and detailed authored geometry and original texture maps."),FConsoleCommandWithArgsDelegate::CreateStatic(&Export));
}
#endif
