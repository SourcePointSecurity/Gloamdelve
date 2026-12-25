// Tests of the dated copies. They work in a folder of their own under the temporary files of the computer, never in the
// folder of the saves, and use no game instance.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamSaveDisk.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rules/GloamHeroBackups.h"
#include "UObject/Package.h"

namespace GloamBackupsTestLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	// A new empty folder that goes away with the test.
	struct FTrialFolder
	{
		const FString Root = FPaths::Combine(FPlatformProcess::UserTempDir(), TEXT("GloamBackupsTest_") + FGuid::NewGuid().ToString(EGuidFormats::Digits));
		const FGloamBackups Copies = FGloamBackups(Root / TEXT("Live"), Root / TEXT("Shelf"));

		~FTrialFolder() { IFileManager::Get().DeleteDirectory(*Root, false, true); }
		FString LiveFile(const FString& Name) const { return Root / TEXT("Live") / (Name + TEXT(".sav")); }
		bool WriteLive(const FString& Name, const TArray<uint8>& Bytes) const { return FFileHelper::SaveArrayToFile(Bytes, *LiveFile(Name)); }

		TArray<uint8> ReadLive(const FString& Name) const
		{
			TArray<uint8> Bytes;
			FFileHelper::LoadFileToArray(Bytes, *LiveFile(Name), FILEREAD_Silent);
			return Bytes;
		}
	};

	// As version one wrote it: none of the fields that came later. The engine leaves out what has its default value.
	TArray<uint8> OldHero(const FGuid& Id, int32 Level, int32 Filings = 0)
	{
		UGloamSave* Old = NewObject<UGloamSave>(GetTransientPackage());
		Old->Version = 1;
		Old->Hero.Id = Id;
		Old->Hero.HeroName = TEXT("Old Friend");
		Old->Hero.HeroSeed = 77;
		Old->Hero.Level = Level;
		Old->Hero.Filings = Filings;
		Old->Hero.CurrentFloor = 9;
		Old->Hero.DeepestFloor = 11;
		Old->Hero.Worn.Add(EGloamSlot::Weapon, GloamRulesInner::PlainItem(TEXT("TuningFork"), 9));
		return GloamSaveLocal::Pack(Old);
	}

	const UGloamSave* Open(const FString& Path)
	{
		TArray<uint8> Bytes;
		return FGloamBackups::ReadWhole(Path, Bytes) ? GloamSaveLocal::Unpack<UGloamSave>(Bytes) : nullptr;
	}

	bool Spoil(const FString& Path)
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *Path, FILEREAD_Silent) || Bytes.Num() < 40) { return false; }
		Bytes[Bytes.Num() / 2] ^= 0x5A;
		return FFileHelper::SaveArrayToFile(Bytes, *Path);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBackupsKeepTest, "Gloamdelve.Rules.Backups.Keep", GloamBackupsTestLocal::Flags)
bool FGloamBackupsKeepTest::RunTest(const FString& Parameters)
{
	using namespace GloamBackupsTestLocal;
	FTrialFolder Folder;
	const FGuid Id = FGuid::NewGuid();
	const FString Slot = GloamSaveLocal::SlotFor(Id);
	const FDateTime Day(2026, 3, 1, 12, 0, 0);
	const TArray<uint8> First = OldHero(Id, 3);

	TestFalse(TEXT("nothing to copy yet"), Folder.Copies.KeepLive(Slot, Day));
	TestTrue(TEXT("live file"), First.Num() > 100 && Folder.WriteLive(Slot, First));
	TestTrue(TEXT("a copy"), Folder.Copies.KeepLive(Slot, Day));
	TestTrue(TEXT("the same again is no second one"), Folder.Copies.Keep(Slot, First, Day + FTimespan::FromHours(1.0)) == EGloamKept::Same);
	const TArray<uint8> Second = OldHero(Id, 4);
	// The clock was set back in between: the order still holds.
	TestTrue(TEXT("a changed hero is"), Folder.Copies.Keep(Slot, Second, Day - FTimespan::FromDays(2.0)) == EGloamKept::Kept);
	const TArray<FGloamBackupEntry> List = Folder.Copies.Entries(Slot);
	if (TestEqual(TEXT("two copies"), List.Num(), 2))
	{
		const UGloamSave* Newest = Open(List[0].Path);
		TestTrue(TEXT("newest first"), List[0].Number == 2 && List[1].Number == 1 && Newest && Newest->Hero.Level == 4);
		TestTrue(TEXT("the date is in the name"), List[1].Taken == Day);
	}
	TestTrue(TEXT("the live file is untouched"), Folder.ReadLive(Slot) == First);
	TestEqual(TEXT("one folder"), Folder.Copies.Names().Num(), 1);

	// Without a main file its _bak is copied.
	const FString Other = GloamSaveLocal::SlotFor(FGuid::NewGuid());
	TestTrue(TEXT("from the _bak"), Folder.WriteLive(Other + TEXT("_bak"), Second) && Folder.Copies.KeepLive(Other, Day) && Folder.Copies.Entries(Other).Num() == 1);

	TestTrue(TEXT("a boss"), FGloamBackups::IsDue(2, 3, 7, 7));
	TestTrue(TEXT("a fifth level, also when jumped over"), FGloamBackups::IsDue(0, 0, 4, 5) && FGloamBackups::IsDue(0, 0, 4, 11));
	TestFalse(TEXT("neither"), FGloamBackups::IsDue(1, 1, 5, 9) || FGloamBackups::IsDue(0, 0, 1, 1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBackupsThinTest, "Gloamdelve.Rules.Backups.Thin", GloamBackupsTestLocal::Flags)
bool FGloamBackupsThinTest::RunTest(const FString& Parameters)
{
	using namespace GloamBackupsTestLocal;

	// Forty days with three copies each, one after the other, as they come in play.
	const FDateTime Start(2026, 1, 1, 9, 0, 0);
	TArray<FDateTime> Taken;                                         // newest first
	for (int32 Index = 0; Index < 120; ++Index)
	{
		Taken.Insert(Start + FTimespan::FromDays(Index / 3) + FTimespan::FromHours(Index % 3), 0);
		TArray<int32> Out = FGloamBackups::Spare(Taken);
		TestTrue(TEXT("no more than need be"), Out.Num() == FMath::Max(0, Taken.Num() - FGloamBackups::Most));
		for (const int32 Each : Out) { TestTrue(TEXT("never one of the newest"), Each >= FGloamBackups::Newest); }
		Out.Sort([](int32 A, int32 B) { return A > B; });
		for (const int32 Each : Out) { Taken.RemoveAt(Each); }
	}
	TestEqual(TEXT("as many as allowed"), Taken.Num(), FGloamBackups::Most);
	TestTrue(TEXT("the first day is still there"), Taken.Last().GetDate() == Start.GetDate());
	for (int32 Index = FGloamBackups::Newest + 1; Index < Taken.Num(); ++Index)
	{
		TestTrue(TEXT("one for each older day"), Taken[Index].GetDate() != Taken[Index - 1].GetDate());
	}
	TestTrue(TEXT("a few are left alone"), FGloamBackups::Spare({ Start, Start, Start }).Num() == 0);

	// The same with files. The damaged one is the first to go.
	FTrialFolder Folder;
	const FGuid Id = FGuid::NewGuid();
	const FString Slot = GloamSaveLocal::SlotFor(Id);
	for (int32 Index = 1; Index <= FGloamBackups::Most; ++Index)
	{
		TestTrue(TEXT("kept"), Folder.Copies.Keep(Slot, OldHero(Id, Index), Start + FTimespan::FromDays(Index)) == EGloamKept::Kept);
	}
	const TArray<FGloamBackupEntry> Full = Folder.Copies.Entries(Slot);
	if (!TestEqual(TEXT("full"), Full.Num(), FGloamBackups::Most)) { return false; }
	TestTrue(TEXT("one is spoiled"), Spoil(Full[2].Path));
	TestTrue(TEXT("one more"), Folder.Copies.Keep(Slot, OldHero(Id, 50), Start + FTimespan::FromDays(60)) == EGloamKept::Kept);
	const TArray<FGloamBackupEntry> After = Folder.Copies.Entries(Slot);
	TestEqual(TEXT("still full"), After.Num(), FGloamBackups::Most);
	TestFalse(TEXT("the spoiled one is gone"), After.ContainsByPredicate([&Full](const FGloamBackupEntry& One) { return One.Number == Full[2].Number; }));
	TestTrue(TEXT("the oldest is not"), After.Num() > 0 && After.Last().Number == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBackupsRestoreTest, "Gloamdelve.Rules.Backups.Restore", GloamBackupsTestLocal::Flags)
bool FGloamBackupsRestoreTest::RunTest(const FString& Parameters)
{
	using namespace GloamBackupsTestLocal;
	AddExpectedMessage(TEXT("Nothing was changed"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	FTrialFolder Folder;
	const FGuid Id = FGuid::NewGuid();
	const FString Slot = GloamSaveLocal::SlotFor(Id);
	const FDateTime Day(2026, 3, 1, 12, 0, 0);
	const TArray<uint8> Early = OldHero(Id, 12, 40);
	const TArray<uint8> Middle = OldHero(Id, 15, 80);
	const TArray<uint8> Late = OldHero(Id, 20, 900);
	const TArray<uint8> Chest = OldHero(FGuid::NewGuid(), 1);        // stands for the stash: any whole file will do
	Folder.Copies.Keep(Slot, Early, Day);
	Folder.Copies.Keep(Slot, Middle, Day + FTimespan::FromDays(1.0));
	TestTrue(TEXT("live files"), Folder.WriteLive(Slot, Late) && Folder.WriteLive(Slot + TEXT("_bak"), Middle) && Folder.WriteLive(TEXT("Stash"), Chest));

	// A damaged copy, or none, changes nothing.
	TArray<FGloamBackupEntry> List = Folder.Copies.Entries(Slot);
	if (!TestEqual(TEXT("two copies"), List.Num(), 2)) { return false; }
	TestTrue(TEXT("one is spoiled"), Spoil(List[0].Path) && !Open(List[0].Path));
	TestFalse(TEXT("a damaged copy is refused"), Folder.Copies.Restore(Slot, List[0].Number, Day));
	TestFalse(TEXT("so is one that does not exist"), Folder.Copies.Restore(Slot, 99, Day));
	TestTrue(TEXT("nothing was touched"), Folder.ReadLive(Slot) == Late && Folder.ReadLive(Slot + TEXT("_bak")) == Middle && Folder.Copies.Entries(Slot).Num() == 2);

	TestTrue(TEXT("bring back the first"), Folder.Copies.Restore(Slot, List[1].Number, Day + FTimespan::FromDays(2.0)));
	TestTrue(TEXT("both live files are that copy"), Folder.ReadLive(Slot) == Early && Folder.ReadLive(Slot + TEXT("_bak")) == Early);
	TestTrue(TEXT("the stash is as it was"), Folder.ReadLive(TEXT("Stash")) == Chest);
	List = Folder.Copies.Entries(Slot);
	const UGloamSave* Kept = List.Num() > 0 ? Open(List[0].Path) : nullptr;
	TestTrue(TEXT("the present state was kept first"), Kept && Kept->Hero.Level == 20 && Kept->Hero.Filings == 900);
	TestTrue(TEXT("and can be had again"), List.Num() == 3 && Folder.Copies.Restore(Slot, List[0].Number, Day + FTimespan::FromDays(3.0)) && Folder.ReadLive(Slot) == Late);

	// A save of version one comes back with everything, under its own id.
	const UGloamSave* Read = List.Num() == 3 ? Open(List[2].Path) : nullptr;
	if (TestTrue(TEXT("the old save is read"), Read != nullptr))
	{
		UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
		Hero->LoadFrom(Read->Hero);
		TestTrue(TEXT("the same hero"), Hero->Data().Id == Id && Hero->Data().Level == 12 && Hero->Data().Filings == 40 && Hero->Data().DeepestFloor == 11);
		TestTrue(TEXT("with the gear"), Hero->Worn(EGloamSlot::Weapon).Base == FName(TEXT("TuningFork")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBackupsLostTest, "Gloamdelve.Rules.Backups.Lost", GloamBackupsTestLocal::Flags)
bool FGloamBackupsLostTest::RunTest(const FString& Parameters)
{
	using namespace GloamBackupsTestLocal;
	FTrialFolder Folder;
	const FGuid Id = FGuid::NewGuid();
	const FString Slot = GloamSaveLocal::SlotFor(Id);
	const FDateTime Day(2026, 3, 1, 12, 0, 0);
	const TArray<uint8> Bytes = OldHero(Id, 12);
	TestTrue(TEXT("live and copied"), Folder.WriteLive(Slot, Bytes) && Folder.Copies.KeepLive(Slot, Day));
	TestTrue(TEXT("the stash too"), Folder.WriteLive(TEXT("Stash"), Bytes) && Folder.Copies.KeepLive(TEXT("Stash"), Day));
	TestEqual(TEXT("nobody is lost"), Folder.Copies.LostHeroes().Num(), 0);

	// Only the _bak is left: the game still reads that, so this hero is not lost either.
	TestTrue(TEXT("moved"), IFileManager::Get().Move(*Folder.LiveFile(Slot + TEXT("_bak")), *Folder.LiveFile(Slot)));
	TestEqual(TEXT("still nobody"), Folder.Copies.LostHeroes().Num(), 0);

	TestTrue(TEXT("both gone"), IFileManager::Get().Delete(*Folder.LiveFile(Slot + TEXT("_bak"))) && IFileManager::Get().Delete(*Folder.LiveFile(TEXT("Stash"))));
	const TArray<FString> Lost = Folder.Copies.LostHeroes();
	TestTrue(TEXT("found, and the stash is no hero"), Lost.Num() == 1 && Lost[0] == Slot);
	const TArray<FGloamBackupEntry> List = Folder.Copies.Entries(Slot);
	TestTrue(TEXT("brought back"), List.Num() == 1 && Folder.Copies.Restore(Slot, List[0].Number, Day) && Folder.ReadLive(Slot) == Bytes);
	TestEqual(TEXT("nobody is lost now"), Folder.Copies.LostHeroes().Num(), 0);

	// Unreadable instead of gone. What is left of the file is put aside.
	TArray<uint8> Junk;
	Junk.Init(0x11, 300);
	TestTrue(TEXT("ruined"), Folder.WriteLive(Slot, Junk) && Folder.WriteLive(Slot + TEXT("_bak"), Junk));
	TestEqual(TEXT("found again"), Folder.Copies.LostHeroes().Num(), 1);
	TestTrue(TEXT("brought back again"), List.Num() == 1 && Folder.Copies.Restore(Slot, List[0].Number, Day) && Folder.ReadLive(Slot) == Bytes);
	TArray<uint8> Aside;
	TestTrue(TEXT("the ruined file was put aside"), FFileHelper::LoadFileToArray(Aside, *(Folder.Root / TEXT("Shelf") / Slot / TEXT("Unreadable.old")), FILEREAD_Silent) && Aside == Junk);

	// Nothing but damaged copies: there is nobody to bring back.
	const FString Other = GloamSaveLocal::SlotFor(FGuid::NewGuid());
	TestTrue(TEXT("a copy without a hero"), Folder.Copies.Keep(Other, Bytes, Day) == EGloamKept::Kept);
	TestEqual(TEXT("is a lost hero"), Folder.Copies.LostHeroes().Num(), 1);
	const TArray<FGloamBackupEntry> Only = Folder.Copies.Entries(Other);
	TestTrue(TEXT("unless it is damaged"), Only.Num() == 1 && Spoil(Only[0].Path) && Folder.Copies.LostHeroes().Num() == 0);
	return true;
}

#endif
