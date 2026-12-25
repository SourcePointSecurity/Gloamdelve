// What the save doctor says about one save file. Plain rules without Unreal, tested in Ahead/Core/FloorSave.
#pragma once

#include <cstdint>

namespace GloamDoctorRules
{
	struct FFacts
	{
		bool bMain = false;                      // the file is there
		bool bMainWhole = false;                 // its length and its check sum are right
		bool bBackup = false;                    // the one beside it, _bak
		bool bBackupWhole = false;
		bool bBusy = false;                      // one of them is there and cannot be opened at all just now
		bool bTooNew = false;                    // whole, and written by a later game
		bool bShared = false;                    // belongs to all heroes: stash, harbour, options
		int32_t WholeCopies = 0;                 // dated copies that could be put in place
	};

	enum class EVerdict : uint8_t
	{
		Absent,          // never written
		Good,
		BackupBad,       // the save is whole, only the one beside it is not
		FromBackup,      // the save is spoilt or gone, the one beside it is whole
		FromCopy,        // both are spoilt or gone, a dated copy is whole
		Gone,            // a hero that was deleted; the copies are the way back, and only the player takes it
		Unreadable,      // held by another program: look again later, change nothing
		TooNew,
		Lost             // spoilt, and nothing whole is left
	};

	inline EVerdict Judge(const FFacts& Facts)
	{
		if (Facts.bBusy) { return EVerdict::Unreadable; }
		if (Facts.bTooNew) { return EVerdict::TooNew; }
		if (Facts.bMain && Facts.bMainWhole) { return !Facts.bBackup || Facts.bBackupWhole ? EVerdict::Good : EVerdict::BackupBad; }
		if (Facts.bBackup && Facts.bBackupWhole) { return EVerdict::FromBackup; }
		if (!Facts.bMain && !Facts.bBackup)
		{
			if (Facts.WholeCopies == 0) { return EVerdict::Absent; }
			return Facts.bShared ? EVerdict::FromCopy : EVerdict::Gone;
		}
		return Facts.WholeCopies > 0 ? EVerdict::FromCopy : EVerdict::Lost;
	}

	inline bool IsGreen(EVerdict What) { return What == EVerdict::Good || What == EVerdict::Absent || What == EVerdict::Gone; }
	inline bool NeedsRepair(EVerdict What) { return What == EVerdict::BackupBad || What == EVerdict::FromBackup || What == EVerdict::FromCopy; }
}
