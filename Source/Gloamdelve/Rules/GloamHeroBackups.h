// Dated copies of every hero and of the shared stash, in a folder 'Backups' inside the folder of the saves.
// One folder per file: Hero_<id> and Stash. The files in them are whole save files, named by number and date (UTC).
// OWNER: package 1.
//
// Nothing here ever writes to a live file except Restore. All of it is plain file work without engine objects, so it runs
// on the worker of FGloamSaveDisk, in order with the other writes. Call it elsewhere only after that worker has finished.
#pragma once

#include "CoreMinimal.h"

enum class EGloamKept : uint8 { Kept, Same, Failed };          // Same: the newest copy says the same already

struct FGloamBackupEntry
{
	int32 Number = 0;                                          // counts up; the order does not depend on the clock
	FDateTime Taken = FDateTime(0);                            // UTC
	FString Path;
};

class FGloamBackups
{
public:
	static constexpr int32 Most = 12;                          // copies of one file
	static constexpr int32 Newest = 6;                         // of these, always kept

	FGloamBackups(const FString& InLive, const FString& InShelf) : Live(InLive), Shelf(InShelf) {}
	static FString LiveFolder();                               // where the engine keeps the saves of this game
	static FString ShelfFolder();                              // 'Backups' in there

	EGloamKept Keep(const FString& Name, const TArray<uint8>& Bytes, const FDateTime& Utc) const;
	bool KeepLive(const FString& Name, const FDateTime& Utc) const;      // a copy of the live file, or of its _bak. True when there is a copy of it now
	bool Restore(const FString& Name, int32 Number, const FDateTime& Utc, const TArray<uint8>& Playable = {}) const;  // the present state is kept as a copy first, or nothing is changed

	TArray<FGloamBackupEntry> Entries(const FString& Name) const;        // newest first; not read, so some may be damaged
	TArray<FString> Names() const;                                       // everything that has a folder
	TArray<FString> LostHeroes() const;                                  // copies that can be read, but no live file
	bool ReadLive(const FString& Name, TArray<uint8>& OutBytes) const;   // the live file, else its _bak
	static bool ReadWhole(const FString& Path, TArray<uint8>& OutBytes); // false when it is missing or damaged

	// Which copies may go, as places in a list that runs from the newest to the oldest, so that Most are left.
	static TArray<int32> Spare(const TArray<FDateTime>& Taken);
	// A boss has fallen, or another fifth level was reached.
	static bool IsDue(int32 BossesBefore, int32 BossesNow, int32 LevelBefore, int32 LevelNow);
	static FDateTime Local(const FDateTime& Utc);                        // for showing it

private:
	FString LivePath(const FString& Name) const;
	static bool Put(const FString& Path, const TArray<uint8>& Bytes);    // written aside, read again, then moved into place
	void Thin(const FString& Name) const;
	void SetAside(const FString& Name) const;

	const FString Live;
	const FString Shelf;
};
