// Dated copies of heroes and the stash. See GloamHeroBackups.h.
#include "Rules/GloamHeroBackups.h"

#include "GloamSaveDisk.h"
#include "GloamSafeFile.h"
#include "Gloamdelve.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace GloamBackupsLocal
{
	const TCHAR* const End = TEXT(".sav");

	// "000012_20261223_201501"
	bool ReadName(const FString& File, FGloamBackupEntry& Out)
	{
		TArray<FString> Parts;
		FPaths::GetBaseFilename(File).ParseIntoArray(Parts, TEXT("_"), false);
		if (Parts.Num() != 3 || Parts[0].Len() < 1 || Parts[0].Len() > 9 || Parts[1].Len() != 8 || Parts[2].Len() != 6)
		{
			return false;
		}
		for (const FString& Part : Parts)
		{
			for (const TCHAR Letter : Part)
			{
				if (!FChar::IsDigit(Letter)) { return false; }
			}
		}
		const auto Piece = [&Parts](int32 Part, int32 From, int32 Count) { return FCString::Atoi(*Parts[Part].Mid(From, Count)); };
		const int32 Year = Piece(1, 0, 4);
		const int32 Month = Piece(1, 4, 2);
		const int32 Day = Piece(1, 6, 2);
		const int32 Hour = Piece(2, 0, 2);
		const int32 Minute = Piece(2, 2, 2);
		const int32 Second = Piece(2, 4, 2);
		if (!FDateTime::Validate(Year, Month, Day, Hour, Minute, Second, 0))
		{
			return false;
		}
		Out.Number = FCString::Atoi(*Parts[0]);
		Out.Taken = FDateTime(Year, Month, Day, Hour, Minute, Second);
		return true;
	}
}

FString FGloamBackups::LiveFolder()
{
	return FPaths::ProjectSavedDir() / TEXT("SaveGames");
}

FString FGloamBackups::ShelfFolder()
{
	return LiveFolder() / TEXT("Backups");
}

FString FGloamBackups::LivePath(const FString& Name) const
{
	return Live / (Name + GloamBackupsLocal::End);
}

FDateTime FGloamBackups::Local(const FDateTime& Utc)
{
	if (Utc.GetTicks() <= 0)
	{
		return Utc;
	}
	const double Minutes = (FDateTime::Now() - FDateTime::UtcNow()).GetTotalMinutes();
	return Utc + FTimespan::FromMinutes(FMath::RoundToDouble(Minutes));
}

bool FGloamBackups::IsDue(int32 BossesBefore, int32 BossesNow, int32 LevelBefore, int32 LevelNow)
{
	return BossesNow > BossesBefore || LevelNow / 5 > LevelBefore / 5;
}

// ---------------------------------------------------------------- Files

bool FGloamBackups::ReadWhole(const FString& Path, TArray<uint8>& OutBytes)
{
	return IFileManager::Get().FileExists(*Path) && FFileHelper::LoadFileToArray(OutBytes, *Path, FILEREAD_Silent) && GloamSaveLocal::IsWhole(OutBytes);
}

bool FGloamBackups::Put(const FString& Path, const TArray<uint8>& Bytes)
{
	return GloamSaveLocal::IsWhole(Bytes) && GloamSafeFile::Write(Path, Bytes);
}

bool FGloamBackups::ReadLive(const FString& Name, TArray<uint8>& OutBytes) const
{
	return ReadWhole(LivePath(Name), OutBytes) || ReadWhole(LivePath(Name + GloamSaveLocal::BackupEnd), OutBytes);
}

TArray<FString> FGloamBackups::Names() const
{
	TArray<FString> Found;
	IFileManager::Get().FindFiles(Found, *(Shelf / TEXT("*")), false, true);
	Found.Sort();
	return Found;
}

TArray<FGloamBackupEntry> FGloamBackups::Entries(const FString& Name) const
{
	const FString Folder = Shelf / Name;
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Folder / (FString(TEXT("*")) + GloamBackupsLocal::End)), true, false);
	TArray<FGloamBackupEntry> List;
	for (const FString& File : Files)
	{
		FGloamBackupEntry One;
		if (GloamBackupsLocal::ReadName(File, One))
		{
			One.Path = Folder / File;
			List.Add(MoveTemp(One));
		}
	}
	List.Sort([](const FGloamBackupEntry& A, const FGloamBackupEntry& B) { return A.Number > B.Number; });
	return List;
}

TArray<FString> FGloamBackups::LostHeroes() const
{
	TArray<FString> Lost;
	for (const FString& Name : Names())
	{
		TArray<uint8> Bytes;
		if (!Name.StartsWith(GloamSaveLocal::SlotStart) || ReadLive(Name, Bytes))
		{
			continue;
		}
		for (const FGloamBackupEntry& One : Entries(Name))
		{
			if (ReadWhole(One.Path, Bytes))
			{
				Lost.Add(Name);
				break;
			}
		}
	}
	return Lost;
}

// ---------------------------------------------------------------- Keeping

EGloamKept FGloamBackups::Keep(const FString& Name, const TArray<uint8>& Bytes, const FDateTime& Utc) const
{
	if (!GloamSaveLocal::IsWhole(Bytes))
	{
		UE_LOG(LogGloam, Warning, TEXT("No copy of %s was made: what should be copied is not whole."), *Name);
		return EGloamKept::Failed;
	}
	const TArray<FGloamBackupEntry> Old = Entries(Name);
	TArray<uint8> Last;
	if (Old.Num() > 0 && ReadWhole(Old[0].Path, Last) && Last == Bytes)
	{
		return EGloamKept::Same;
	}
	const int32 Number = Old.Num() > 0 ? Old[0].Number + 1 : 1;
	const FString Path = Shelf / Name / FString::Printf(TEXT("%06d_%s%s"), Number, *Utc.ToString(TEXT("%Y%m%d_%H%M%S")), GloamBackupsLocal::End);
	if (!Put(Path, Bytes))
	{
		UE_LOG(LogGloam, Warning, TEXT("A copy of %s could not be written. The save itself is not affected."), *Name);
		return EGloamKept::Failed;
	}
	Thin(Name);                              // only now, when the new one has been read again
	return EGloamKept::Kept;
}

bool FGloamBackups::KeepLive(const FString& Name, const FDateTime& Utc) const
{
	TArray<uint8> Bytes;
	return ReadLive(Name, Bytes) && Keep(Name, Bytes, Utc) != EGloamKept::Failed;
}

void FGloamBackups::Thin(const FString& Name) const
{
	TArray<FGloamBackupEntry> List = Entries(Name);
	IFileManager& Files = IFileManager::Get();
	// Damaged copies go first. One that cannot even be opened may only be busy, so it stays.
	for (int32 Index = List.Num() - 1; Index > 0 && List.Num() > Most; --Index)
	{
		TArray<uint8> Bytes;
		if (FFileHelper::LoadFileToArray(Bytes, *List[Index].Path, FILEREAD_Silent) && !GloamSaveLocal::IsWhole(Bytes)
			&& Files.Delete(*List[Index].Path, false, true, true))
		{
			List.RemoveAt(Index);
		}
	}
	TArray<FDateTime> Taken;
	for (const FGloamBackupEntry& One : List)
	{
		Taken.Add(Local(One.Taken));         // the days of the player, not those of Greenwich
	}
	for (const int32 Index : Spare(Taken))
	{
		if (!Files.Delete(*List[Index].Path, false, true, true))
		{
			UE_LOG(LogGloam, Warning, TEXT("An old copy could not be removed: %s"), *List[Index].Path);
		}
	}
}

TArray<int32> FGloamBackups::Spare(const TArray<FDateTime>& Taken)
{
	TArray<int32> Out;
	TArray<int32> Left;
	for (int32 Index = 0; Index < Taken.Num(); ++Index)
	{
		Left.Add(Index);
	}
	while (Left.Num() > Most)
	{
		// First a copy with a newer one of the same day. When every day has only one: the one whose loss leaves the
		// smallest hole for its age, so the copies stand further apart the older they are. The oldest day always stays.
		int32 Worst = INDEX_NONE;
		double Least = TNumericLimits<double>::Max();
		bool bTwin = false;
		for (int32 At = Newest; At < Left.Num(); ++At)
		{
			const FDateTime Own = Taken[Left[At]];
			const FDateTime Newer = Taken[Left[At - 1]];
			const bool bSameDay = Own.GetDate() == Newer.GetDate();
			if (!bSameDay && (bTwin || At == Left.Num() - 1))
			{
				continue;
			}
			const FTimespan Hole = Newer - (bSameDay ? Own : Taken[Left[At + 1]]);
			const double Age = FMath::Abs((Taken[Left[0]] - Own).GetTotalDays());
			const double Weight = FMath::Abs(Hole.GetTotalDays()) / (1.0 + Age);
			if (Worst == INDEX_NONE || (bSameDay && !bTwin) || Weight < Least)
			{
				Worst = At;
				Least = Weight;
				bTwin = bSameDay;
			}
		}
		Out.Add(Left[Worst]);
		Left.RemoveAt(Worst);
	}
	return Out;
}

// ---------------------------------------------------------------- Bringing one back

// A live file that cannot be read is no copy that anybody could choose, but it is not thrown away either.
void FGloamBackups::SetAside(const FString& Name) const
{
	for (const FString& Each : { LivePath(Name), LivePath(Name + GloamSaveLocal::BackupEnd) })
	{
		if (IFileManager::Get().FileSize(*Each) > 0)
		{
			const FString Aside = Shelf / Name / TEXT("Unreadable.old");
			if (IFileManager::Get().Copy(*Aside, *Each, true, true) != COPY_OK)
			{
				UE_LOG(LogGloam, Warning, TEXT("The unreadable file %s could not be put aside."), *Each);
			}
			return;
		}
	}
}

bool FGloamBackups::Restore(const FString& Name, int32 Number, const FDateTime& Utc, const TArray<uint8>& Playable) const
{
	const TArray<FGloamBackupEntry> List = Entries(Name);
	const FGloamBackupEntry* Wanted = List.FindByPredicate([Number](const FGloamBackupEntry& One) { return One.Number == Number; });
	TArray<uint8> Bytes;
	if (!Wanted || !ReadWhole(Wanted->Path, Bytes))
	{
		UE_LOG(LogGloam, Warning, TEXT("Copy %d of %s is damaged or gone. Nothing was changed."), Number, *Name);
		return false;
	}
	TArray<uint8> Present;
	if (!ReadLive(Name, Present))
	{
		SetAside(Name);
	}
	else if (Keep(Name, Present, Utc) == EGloamKept::Failed)
	{
		UE_LOG(LogGloam, Warning, TEXT("The present state of %s could not be kept, so nothing was changed."), *Name);
		return false;
	}
	// Keep the supported secondary too. The requested bytes are already in memory,
	// so pruning a full shelf cannot take the requested copy away mid-restore.
	if (!Playable.IsEmpty() && Playable != Present && Keep(Name, Playable, Utc) == EGloamKept::Failed) { return false; }
	// The present state is safe by now. The _bak first, so that a power cut leaves the old file or the new one.
	if (!Put(LivePath(Name + GloamSaveLocal::BackupEnd), Bytes) || !Put(LivePath(Name), Bytes))
	{
		UE_LOG(LogGloam, Warning, TEXT("Copy %d of %s could not be put in place."), Number, *Name);
		return false;
	}
	return true;
}
