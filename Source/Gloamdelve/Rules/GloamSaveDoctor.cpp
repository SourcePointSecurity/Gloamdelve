#include "Rules/GloamSaveDoctor.h"

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamSaveDisk.h"
#include "GloamStash.h"
#include "Rules/GloamFloorSave.h"
#include "Rules/GloamHarbour.h"

#include "GameFramework/SaveGame.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"
#include "Ui/GloamWords.h"

using GloamDoctorRules::EVerdict;

namespace GloamSaveDoctor
{
	struct FShared { const TCHAR* Slot; const TCHAR* Name; };
	// The logbook, the season's stash and the pale lamps of round nine come here when they exist.
	const FShared Shared[] =
	{
		{ TEXT("Stash"), TEXT("Tobit's chest, shared by all heroes") },
		{ TEXT("Harbour"), TEXT("The harbor, shared by all heroes") },
		{ TEXT("Options"), TEXT("Your options") }
	};

	// Every save class of ours has this field, whatever else is in it.
	int32 VersionOf(const USaveGame& Object)
	{
		const FIntProperty* Field = FindFProperty<FIntProperty>(Object.GetClass(), TEXT("Version"));
		return Field ? Field->GetPropertyValue_InContainer(&Object) : 0;
	}
}

FString FGloamSaveDoctor::LivePath(const FString& Slot) const { return Live / (Slot + TEXT(".sav")); }

FGloamSaveDoctor::ERead FGloamSaveDoctor::Read(const FString& Path, FGloamSaveHealth* Out) const
{
	if (!IFileManager::Get().FileExists(*Path)) { return ERead::Missing; }
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *Path, FILEREAD_Silent)) { return ERead::Busy; }
	if (!GloamSaveLocal::IsWhole(Bytes)) { return ERead::Spoilt; }
	const TArray<uint8> Body(Bytes.GetData() + GloamSaveLocal::HeadSize, Bytes.Num() - GloamSaveLocal::HeadSize);
	const USaveGame* Object = UGameplayStatics::LoadGameFromMemory(Body);
	const int32 Version = Object ? GloamSaveDoctor::VersionOf(*Object) : 0;
	if (Version > GloamConst::SaveVersion) { return ERead::TooNew; }
	if (Version < 1) { return ERead::Spoilt; }
	const UGloamSave* Who = Cast<UGloamSave>(Object);
	if (Out && Who)
	{
		if (!Who->Hero.HeroName.IsEmpty()) { Out->Name = Who->Hero.HeroName; }
		Out->Words = FString::Printf(TEXT("level %d, floor %d"), Who->Hero.Level, Who->Hero.CurrentFloor);
		if (const GloamFloorSave::FGlance Waits = GloamFloorSave::Glance(Bytes); Waits.bWaits)
		{
			Out->Words += FString::Printf(TEXT(", %d%% of it explored"), Waits.Seen);
		}
	}
	return ERead::Good;
}

FGloamSaveHealth FGloamSaveDoctor::Look(const FString& Slot, const FString& Name, bool bShared) const
{
	FGloamSaveHealth Out;
	Out.Slot = Slot;
	Out.Name = Name;
	Out.bShared = bShared;
	const FString Main = LivePath(Slot);
	const FString Beside = LivePath(Slot + GloamSaveLocal::BackupEnd);
	const ERead First = Read(Main, &Out);
	const ERead Second = Read(Beside, First == ERead::Good ? nullptr : &Out);
	IFileManager& Files = IFileManager::Get();
	const FString& Dated = First != ERead::Missing ? Main : Beside;
	if (Files.FileExists(*Dated))
	{
		Out.Written = Files.GetTimeStamp(*Dated);
		Out.Size = Files.FileSize(*Dated);
	}

	// Newest first. The one that would be used is really opened, of the others only the check sum is looked at.
	for (const FGloamBackupEntry& Entry : Copies.Entries(Slot))
	{
		++Out.Copies;
		TArray<uint8> Bytes;
		if (!FGloamBackups::ReadWhole(Entry.Path, Bytes)) { continue; }
		if (Out.BestCopy == 0)
		{
			const bool bNameless = First != ERead::Good && Second != ERead::Good;
			if (Read(Entry.Path, bNameless ? &Out : nullptr) != ERead::Good) { continue; }
			Out.BestCopy = Entry.Number;
			Out.BestTaken = Entry.Taken;
		}
		++Out.WholeCopies;
	}

	GloamDoctorRules::FFacts Facts;
	Facts.bMain = First != ERead::Missing;
	Facts.bMainWhole = First == ERead::Good;
	Facts.bBackup = Second != ERead::Missing;
	Facts.bBackupWhole = Second == ERead::Good;
	Facts.bBusy = First == ERead::Busy || Second == ERead::Busy;
	Facts.bTooNew = First == ERead::TooNew || Second == ERead::TooNew;
	Facts.bShared = bShared;
	Facts.WholeCopies = Out.BestCopy > 0 ? Out.WholeCopies : 0;
	Out.Verdict = GloamDoctorRules::Judge(Facts);
	return Out;
}

TArray<FGloamSaveHealth> FGloamSaveDoctor::LookAtAll() const
{
	TArray<FGloamSaveHealth> All;
	for (const GloamSaveDoctor::FShared& One : GloamSaveDoctor::Shared) { All.Add(Look(One.Slot, One.Name, true)); }

	TSet<FString> Slots;                         // a hero counts even when only its backup or its copies are left
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Live / (FString(GloamSaveLocal::SlotStart) + TEXT("*.sav"))), true, false);
	for (const FString& File : Files)
	{
		FString Slot = FPaths::GetBaseFilename(File);
		Slot.RemoveFromEnd(GloamSaveLocal::BackupEnd);
		Slots.Add(Slot);
	}
	for (const FString& Name : Copies.Names()) { if (Name.StartsWith(GloamSaveLocal::SlotStart)) { Slots.Add(Name); } }
	TArray<FGloamSaveHealth> Heroes;
	for (const FString& Slot : Slots)
	{
		FGloamSaveHealth One = Look(Slot, TEXT("Unknown hero"), false);
		if (One.Verdict != EVerdict::Absent) { Heroes.Add(MoveTemp(One)); }
	}
	Heroes.Sort([](const FGloamSaveHealth& A, const FGloamSaveHealth& B) { return A.Written != B.Written ? A.Written > B.Written : A.Slot < B.Slot; });
	All.Append(MoveTemp(Heroes));
	return All;
}

bool FGloamSaveDoctor::Mend(const FGloamSaveHealth& One, const FDateTime& Utc) const
{
	// Looked at again, because the page may have been open for a while.
	const FGloamSaveHealth Now = Look(One.Slot, One.Name, One.bShared);
	if (!GloamDoctorRules::NeedsRepair(Now.Verdict)) { return GloamDoctorRules::IsGreen(Now.Verdict); }

	// What cannot be read is no copy that anybody could choose, but it is not thrown away either.
	for (const FString& Path : { LivePath(Now.Slot), LivePath(Now.Slot + GloamSaveLocal::BackupEnd) })
	{
		if (Read(Path, nullptr) != ERead::Spoilt) { continue; }
		const FString Aside = Shelf / Now.Slot / (FPaths::GetBaseFilename(Path) + Utc.ToString(TEXT("_%Y%m%d_%H%M%S")) + TEXT(".spoilt"));
		if (IFileManager::Get().Copy(*Aside, *Path, true, true) != COPY_OK)
		{
			UE_LOG(LogGloam, Warning, TEXT("%s could not be put aside, so nothing was changed."), *Path);
			return false;
		}
	}

	int32 Number = Now.BestCopy;
	if (Now.Verdict != EVerdict::FromCopy)
	{
		// The better of the two live files first becomes a copy, and that copy then takes both places.
		const FString Better = LivePath(Now.Verdict == EVerdict::BackupBad ? Now.Slot : Now.Slot + GloamSaveLocal::BackupEnd);
		TArray<uint8> Bytes;
		if (!FGloamBackups::ReadWhole(Better, Bytes) || Copies.Keep(Now.Slot, Bytes, Utc) == EGloamKept::Failed) { return false; }
		const TArray<FGloamBackupEntry> List = Copies.Entries(Now.Slot);
		if (List.Num() == 0) { return false; }
		Number = List[0].Number;
	}
	if (!Copies.Restore(Now.Slot, Number, Utc)) { return false; }
	const EVerdict After = Look(Now.Slot, Now.Name, Now.bShared).Verdict;
	UE_LOG(LogGloam, Display, TEXT("%s was mended from copy %d."), *Now.Slot, Number);
	return After == EVerdict::Good;
}

FString FGloamSaveDoctor::Says(const FGloamSaveHealth& One)
{
	const FString Copy = One.BestCopy > 0 ? GloamWords::Date(FGloamBackups::Local(One.BestTaken)) : FString();
	switch (One.Verdict)
	{
	case EVerdict::Absent:     return TEXT("Never written yet");
	case EVerdict::Good:       return TEXT("In good order");
	case EVerdict::BackupBad:  return TEXT("In good order, but the spare beside it is spoiled");
	case EVerdict::FromBackup: return TEXT("Spoiled. The spare beside it is whole, one save older");
	case EVerdict::FromCopy:   return FString::Printf(TEXT("Spoiled. The copy of %s is whole"), *Copy);
	case EVerdict::Gone:       return TEXT("Deleted. The copies are under Lost heroes");
	case EVerdict::Unreadable: return TEXT("Held by another program just now. Look again in a moment");
	case EVerdict::TooNew:     return TEXT("Written by a later version of the game. It is left alone");
	default:                   return TEXT("Spoiled, and no whole copy is left");
	}
}

// ---------------------------------------------------------------- The real saves

TArray<FGloamSaveHealth> FGloamDoctorVisit::LookAtAll(const UGloamGameInstance& Game)
{
	Game.Disk().Finish();
	return FGloamSaveDoctor(FGloamBackups::LiveFolder(), FGloamBackups::ShelfFolder()).LookAtAll();
}

bool FGloamDoctorVisit::Mend(UGloamGameInstance& Game, const FGloamSaveHealth& One)
{
	const UWorld* World = Game.GetWorld();
	const AGloamGameMode* Mode = World ? AGloamGameMode::Get(World) : nullptr;
	if (Mode && Mode->IsFloorReady()) { return false; }                  // somebody plays
	if (Game.GetHero()) { Game.ReleaseHero(); }
	Game.Disk().Finish();
	const bool bDone = FGloamSaveDoctor(FGloamBackups::LiveFolder(), FGloamBackups::ShelfFolder()).Mend(One, FDateTime::UtcNow());
	Game.Disk().SetGood(One.Slot, TArray<uint8>());                      // what was good before is no longer what is on the disk
	// The shared ones are in memory since the game began, as they could be read then.
	if (bDone && Game.GetStash() && One.Slot == Game.GetStash()->SlotName()) { Game.GetStash()->Load(); }
	if (bDone && Game.GetHarbour() && One.Slot == Game.GetHarbour()->SlotName()) { Game.GetHarbour()->Load(); }
	return bDone;
}

namespace GloamSaveDoctor
{
	void RunDoctor(UWorld* World)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		if (!Game) { return; }
		for (const FGloamSaveHealth& One : FGloamDoctorVisit::LookAtAll(*Game))
		{
			UE_LOG(LogGloam, Display, TEXT("%-42s %-24s %lld bytes, %d of %d copies whole. %s"), *One.Slot, *One.Name, One.Size, One.WholeCopies, One.Copies, *FGloamSaveDoctor::Says(One));
		}
	}
	FAutoConsoleCommandWithWorld DoctorCommand(TEXT("Gloam.SaveDoctor"), TEXT("Looks at every save file and says how it is. Changes nothing"), FConsoleCommandWithWorldDelegate::CreateStatic(&RunDoctor));
}
