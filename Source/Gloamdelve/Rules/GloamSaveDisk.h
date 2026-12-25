// How a save reaches the disk: our own few bytes in front of the engine's data, a backup before every write, and one queue
// for all writes. Used by the game instance (heroes, options) and the stash. Package 1 only.
#pragma once

#include "CoreMinimal.h"
#include "GloamGameInstance.h"
#include "GloamSafeFile.h"
#include "Gloamdelve.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "PlatformFeatures.h"
#include "SaveGameSystem.h"
#include "Tasks/Pipe.h"
#include "Tasks/Task.h"

namespace GloamSaveLocal
{
	inline const TCHAR* const OptionsSlot = TEXT("Options");
	inline const TCHAR* const SlotStart = TEXT("Hero_");
	inline const TCHAR* const BackupEnd = TEXT("_bak");
	inline constexpr int32 LongestName = 24;

	// Our own few bytes in front of the engine's data. The checksum lets us refuse a broken file before parsing it.
	inline constexpr uint32 Mark = 0x4D4F4C47;          // "GLOM"
	inline constexpr int32 HeadSize = 12;               // mark, length, checksum

	inline FString SlotFor(const FGuid& Id)
	{
		return SlotStart + Id.ToString(EGuidFormats::Digits);
	}

	inline FString BackupFor(const FGuid& Id)
	{
		return SlotFor(Id) + BackupEnd;
	}

	// The engine writes into the old file, so a power cut in that moment leaves a broken one. Reading stays with the engine: same place.
	inline bool PutSlot(const FString& Slot, const TArray<uint8>& Bytes)
	{
		return GloamSafeFile::Write(FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Slot + TEXT(".sav")), Bytes);
	}

	inline void PutNumber(TArray<uint8>& Bytes, uint32 Value)
	{
		for (int32 Shift = 0; Shift < 32; Shift += 8)
		{
			Bytes.Add(static_cast<uint8>((Value >> Shift) & 0xFF));
		}
	}

	inline uint32 GetNumber(const TArray<uint8>& Bytes, int32 At)
	{
		return static_cast<uint32>(Bytes[At]) | (static_cast<uint32>(Bytes[At + 1]) << 8)
			| (static_cast<uint32>(Bytes[At + 2]) << 16) | (static_cast<uint32>(Bytes[At + 3]) << 24);
	}

	inline TArray<uint8> Pack(USaveGame* Object)
	{
		TArray<uint8> Body;
		TArray<uint8> Bytes;
		if (UGameplayStatics::SaveGameToMemory(Object, Body) && Body.Num() > 0)
		{
			Bytes.Reserve(Body.Num() + HeadSize);
			PutNumber(Bytes, Mark);
			PutNumber(Bytes, static_cast<uint32>(Body.Num()));
			PutNumber(Bytes, FCrc::MemCrc32(Body.GetData(), Body.Num()));
			Bytes.Append(Body);
		}
		return Bytes;
	}

	// One of our files, and complete. Says nothing about what is inside.
	inline bool IsWhole(const TArray<uint8>& Bytes)
	{
		return Bytes.Num() > HeadSize && GetNumber(Bytes, 0) == Mark && GetNumber(Bytes, 4) == static_cast<uint32>(Bytes.Num() - HeadSize)
			&& GetNumber(Bytes, 8) == FCrc::MemCrc32(Bytes.GetData() + HeadSize, Bytes.Num() - HeadSize);
	}

	template <typename T>
	T* Unpack(const TArray<uint8>& Bytes)
	{
		if (!IsWhole(Bytes))
		{
			return nullptr;
		}
		const TArray<uint8> Body(Bytes.GetData() + HeadSize, Bytes.Num() - HeadSize);
		T* Object = ::Cast<T>(UGameplayStatics::LoadGameFromMemory(Body));
		return Object && Object->Version >= 1 && Object->Version <= GloamConst::SaveVersion ? Object : nullptr;
	}

	// Null when the slot is missing or unreadable. OutBytes is only filled on success.
	template <typename T>
	T* Read(const FString& Slot, TArray<uint8>* OutBytes = nullptr)
	{
		if (!UGameplayStatics::DoesSaveGameExist(Slot, 0))
		{
			return nullptr;
		}
		TArray<uint8> Bytes;
		T* Object = UGameplayStatics::LoadDataFromSlot(Bytes, Slot, 0) ? Unpack<T>(Bytes) : nullptr;
		if (!Object)
		{
			UE_LOG(LogGloam, Warning, TEXT("Save slot %s could not be read."), *Slot);
		}
		else if (OutBytes)
		{
			*OutBytes = MoveTemp(Bytes);
		}
		return Object;
	}

	// The main slot, else the backup.
	inline UGloamSave* ReadHero(const FGuid& Id, TArray<uint8>* OutBytes = nullptr, bool* bOutFromBackup = nullptr)
	{
		UGloamSave* Found = Read<UGloamSave>(SlotFor(Id), OutBytes);
		if (bOutFromBackup) { *bOutFromBackup = Found == nullptr; }
		return Found ? Found : Read<UGloamSave>(BackupFor(Id), OutBytes);
	}
}

// Runs all writes one after another on a worker thread, so an old save can never land on top of a newer one.
class FGloamSaveDisk
{
public:
	FGloamSaveDisk() : Pipe(TEXT("GloamSaves"))
	{
		IPlatformFeaturesModule::Get().GetSaveGameSystem();     // the first call loads a module: do that on the game thread
	}

	~FGloamSaveDisk() { Finish(); }

	void Finish() { Pipe.WaitUntilEmpty(); }

	// With a backup slot, the last good bytes of Slot go there first. Whatever fails, one of the two files stays whole.
	UE::Tasks::TTask<bool> Write(const FString& Slot, const FString& Backup, TArray<uint8> Bytes, TFunction<void()> OnFailed)
	{
		return Pipe.Launch(TEXT("GloamSaveWrite"),
			[Shared = Good, Left = Owed, Slot, Backup, Bytes = MoveTemp(Bytes), OnFailed = MoveTemp(OnFailed)]() mutable -> bool
			{
				return Put(*Shared, *Left, Slot, Backup, MoveTemp(Bytes), OnFailed);
			});
	}

	// Tries once more what could not be written, for instance a hero that was left while the disk was full. On the worker: nobody waits.
	void PayLater()
	{
		Pipe.Launch(TEXT("GloamSaveAgain"), [Shared = Good, Left = Owed]()
		{
			TMap<FString, FOwed> Again = MoveTemp(*Left);
			Left->Reset();
			for (TPair<FString, FOwed>& One : Again) { Put(*Shared, *Left, One.Key, One.Value.Backup, MoveTemp(One.Value.Bytes), One.Value.OnFailed); }
		});
	}

	// The same, and waits for the disk.
	void PayOwed() { PayLater(); Finish(); }

	bool Owes() { Finish(); return Owed->Num() > 0; }
	// What is newer than the file, because the file could not be written. Empty: the file is the newest.
	TArray<uint8> Unwritten(const FString& Slot) { Finish(); const FOwed* One = Owed->Find(Slot); return One ? One->Bytes : TArray<uint8>(); }
	void Forgive(const FString& Slot) { Finish(); Owed->Remove(Slot); }

	// Any other file work that has to keep its place among the writes.
	UE::Tasks::TTask<bool> Queue(TFunction<bool()> Job)
	{
		return Pipe.Launch(TEXT("GloamSaveJob"), [Job = MoveTemp(Job)]() -> bool { return Job(); });
	}

	void SetGood(const FString& Slot, TArray<uint8> Bytes)
	{
		Finish();
		// Only one hero is played at a time; the stash has an entry of its own.
		for (auto It = Good->CreateIterator(); It; ++It)
		{
			if (It->Key == Slot || (Slot.StartsWith(GloamSaveLocal::SlotStart) && It->Key.StartsWith(GloamSaveLocal::SlotStart)))
			{
				It.RemoveCurrent();
			}
		}
		if (Bytes.Num() > 0)
		{
			Good->Add(Slot, MoveTemp(Bytes));
		}
	}

private:
	struct FOwed
	{
		FString Backup;
		TArray<uint8> Bytes;
		TFunction<void()> OnFailed;
	};

	// On the worker only.
	static bool Put(TMap<FString, TArray<uint8>>& Shared, TMap<FString, FOwed>& Left, const FString& Slot, const FString& Backup, TArray<uint8> Bytes, const TFunction<void()>& OnFailed)
	{
		bool bDone = Bytes.Num() > 0;
		if (bDone && !Backup.IsEmpty())
		{
			const TArray<uint8>* Old = Shared.Find(Slot);
			bDone = GloamSaveLocal::PutSlot(Backup, Old ? *Old : Bytes);
		}
		bDone = bDone && GloamSaveLocal::PutSlot(Slot, Bytes);
		Left.Remove(Slot);
		if (!bDone && Bytes.Num() > 0) { Left.Add(Slot, FOwed{ Backup, Bytes, OnFailed }); }
		if (bDone && !Backup.IsEmpty()) { Shared.Add(Slot, MoveTemp(Bytes)); }
		if (!bDone)
		{
			UE_LOG(LogGloam, Error, TEXT("Could not write save slot %s."), *Slot);
			OnFailed();
		}
		return bDone;
	}

	// Both belong to the worker; anybody else calls Finish first.
	TSharedRef<TMap<FString, FOwed>, ESPMode::ThreadSafe> Owed = MakeShared<TMap<FString, FOwed>, ESPMode::ThreadSafe>();
	UE::Tasks::FPipe Pipe;
	TSharedRef<TMap<FString, TArray<uint8>>, ESPMode::ThreadSafe> Good = MakeShared<TMap<FString, TArray<uint8>>, ESPMode::ThreadSafe>();
};
