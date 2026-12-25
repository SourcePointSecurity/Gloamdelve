// The save doctor: looks at every save file of the game, says what is wrong and mends it from the newest state that is whole.
// What it says of a file is decided in GloamSaveDoctorRules.h, without Unreal, and tested in Ahead/Core/FloorSave.
//
// Rules of its own:
//   Looking changes nothing. Mending always keeps what is there first, under another name when it cannot be read.
//   It never mends while a hero is in play: what is in memory would be written over it a moment later.
//   A deleted hero is not mended. The page of the lost heroes brings those back, when the player wants it.
//   A file of a later game is left alone.
//
// A new kind of save needs one line in GloamSaveDoctor::Shared.
#pragma once

#include "CoreMinimal.h"
#include "Rules/GloamHeroBackups.h"
#include "Rules/GloamSaveDoctorRules.h"

class UGloamGameInstance;

struct FGloamSaveHealth
{
	FString Slot;                                // the file's name without its end
	FString Name;                                // for the page: the hero's name, or what the file holds
	FString Words;                               // level and floor, and a floor that waits
	bool bShared = false;
	GloamDoctorRules::EVerdict Verdict = GloamDoctorRules::EVerdict::Absent;
	FDateTime Written = FDateTime(0);            // UTC; nought when there is no file
	int64 Size = 0;
	int32 Copies = 0;                            // dated copies, spoilt ones too
	int32 WholeCopies = 0;
	int32 BestCopy = 0;                          // the number of the newest that can be used; 0: none
	FDateTime BestTaken = FDateTime(0);
};

// Works on two folders, so tests can give it two of their own. Not while the save worker is busy.
class FGloamSaveDoctor
{
public:
	FGloamSaveDoctor(const FString& InLive, const FString& InShelf) : Live(InLive), Shelf(InShelf), Copies(InLive, InShelf) {}

	TArray<FGloamSaveHealth> LookAtAll() const;                                  // shared files first, then the heroes, the last written first
	FGloamSaveHealth Look(const FString& Slot, const FString& Name, bool bShared) const;
	bool Mend(const FGloamSaveHealth& One, const FDateTime& Utc) const;          // true when the file is good afterwards
	static FString Says(const FGloamSaveHealth& One);                            // one line for the page

private:
	enum class ERead : uint8 { Missing, Busy, Spoilt, TooNew, Good };
	ERead Read(const FString& Path, FGloamSaveHealth* Out) const;                // Out: name and words from the inside
	FString LivePath(const FString& Slot) const;

	const FString Live;
	const FString Shelf;
	const FGloamBackups Copies;
};

// The doctor of the real saves.
struct FGloamDoctorVisit
{
	static TArray<FGloamSaveHealth> LookAtAll(const UGloamGameInstance& Game);
	// Lets go of the hero that is still in memory first, which writes him. False: nothing could be mended, and nothing is worse than before.
	static bool Mend(UGloamGameInstance& Game, const FGloamSaveHealth& One);
};
