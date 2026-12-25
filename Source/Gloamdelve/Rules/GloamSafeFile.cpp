#include "Rules/GloamSafeFile.h"

#include "Gloamdelve.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace GloamSafeFileLocal
{
	constexpr int32 Tries = 12;
	constexpr float Between = 0.08f;

	// The engine deletes the old file and then renames the new one. A power cut between the two leaves neither.
	bool Swap(const FString& Path, const FString& Part)
	{
#if PLATFORM_WINDOWS
		const auto Name = [](const FString& File)
		{
			FString Full = FPaths::ConvertRelativePathToFull(File).Replace(TEXT("/"), TEXT("\\"));
			return Full.StartsWith(TEXT("\\\\")) ? Full : TEXT("\\\\?\\") + Full;
		};
		return ::MoveFileExW(*Name(Part), *Name(Path), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
		return IFileManager::Get().Move(*Path, *Part, true, true, false, true);
#endif
	}

	bool PutPart(const FString& Part, TConstArrayView<uint8> Bytes)
	{
		TUniquePtr<IFileHandle> Out(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*Part));
		// Without the flush Windows may still hold the bytes when the light goes out, and the name of an empty file stays.
		return Out && Out->Write(Bytes.GetData(), Bytes.Num()) && Out->Flush(true);
	}
}

bool GloamSafeFile::Write(const FString& Path, TConstArrayView<uint8> Bytes)
{
	using namespace GloamSafeFileLocal;
	IFileManager& Files = IFileManager::Get();
	const FString Part = Path + TEXT(".part");
	Files.MakeDirectory(*FPaths::GetPath(Path), true);
	TArray<uint8> Back;
	bool bDone = PutPart(Part, Bytes) && FFileHelper::LoadFileToArray(Back, *Part, FILEREAD_Silent)
		&& Back.Num() == Bytes.Num() && FMemory::Memcmp(Back.GetData(), Bytes.GetData(), Bytes.Num()) == 0;
	if (bDone)
	{
		bDone = Swap(Path, Part);
		for (int32 Try = 1; !bDone && Try < Tries; ++Try)
		{
			if (Try == 1) { FPlatformFileManager::Get().GetPlatformFile().SetReadOnly(*Path, false); }        // copied back from a disc or a backup program
			FPlatformProcess::Sleep(Between);
			bDone = Swap(Path, Part);
		}
	}
	if (!bDone)
	{
		UE_LOG(LogGloam, Warning, TEXT("%s could not be written. What was there before is untouched."), *Path);
		Files.Delete(*Part, false, true, true);
	}
	return bDone;
}
