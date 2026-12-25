// Rules of the release: files that survive a power cut, the page of the last run, the window, and a check that never starts by itself.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dev/GloamSelfCheck.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Rules/GloamLastRun.h"
#include "Rules/GloamSafeFile.h"
#include "Rules/GloamSaveDisk.h"
#include "Rules/GloamWindow.h"

#include <atomic>

namespace GloamReleaseTestsLocal
{
	FString NewFolder() { return FPaths::AutomationTransientDir() / TEXT("GloamRelease") / FGuid::NewGuid().ToString(EGuidFormats::Digits); }

	bool Same(const FString& File, const TArray<uint8>& Wanted)
	{
		TArray<uint8> There;
		return FFileHelper::LoadFileToArray(There, *File, FILEREAD_Silent) && There == Wanted;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSafeFileTest, "Gloamdelve.Release.SafeFile", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamSafeFileTest::RunTest(const FString& Parameters)
{
	using namespace GloamReleaseTestsLocal;
	const FString Base = NewFolder();
	const FString File = Base / TEXT("Deep/Hero.sav");
	const TArray<uint8> Old = { 1, 2, 3, 4, 5 };
	const TArray<uint8> New = { 9, 8, 7 };
	TestTrue(TEXT("Writes into a folder that did not exist"), GloamSafeFile::Write(File, Old) && Same(File, Old));
	TestTrue(TEXT("Takes the place of the old file"), GloamSafeFile::Write(File, New) && Same(File, New));
	TestFalse(TEXT("Leaves nothing beside it"), IFileManager::Get().FileExists(*(File + TEXT(".part"))));

	IPlatformFile& Disk = FPlatformFileManager::Get().GetPlatformFile();
	Disk.SetReadOnly(*File, true);
	TestTrue(TEXT("A read-only file is no obstacle"), GloamSafeFile::Write(File, Old) && Same(File, Old));

	// The new file cannot be made: the old one stays as it is.
	IFileManager::Get().MakeDirectory(*(File + TEXT(".part")), true);
	AddExpectedMessage(TEXT("could not be written"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	TestFalse(TEXT("Says so when it fails"), GloamSafeFile::Write(File, New));
	TestTrue(TEXT("And the old file is whole"), Same(File, Old));
	IFileManager::Get().DeleteDirectory(*Base, false, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamOwedSaveTest, "Gloamdelve.Release.SaveIsTriedAgain", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamOwedSaveTest::RunTest(const FString& Parameters)
{
	using namespace GloamReleaseTestsLocal;
	AddExpectedMessage(TEXT("could not be written"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	AddExpectedMessage(TEXT("Could not write save slot"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, -1);
	// No hero bears such a name, so nothing in the game looks at it.
	const FString Slot = TEXT("ReleaseTest_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString File = FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Slot + TEXT(".sav"));
	const FString Wall = File + TEXT(".part");
	const TArray<uint8> Old = { 1, 2, 3 };
	const TArray<uint8> New = { 4, 5, 6, 7 };
	const TSharedRef<std::atomic<int32>, ESPMode::ThreadSafe> Failed = MakeShared<std::atomic<int32>, ESPMode::ThreadSafe>(0);
	const auto Told = [Failed]() { ++*Failed; };
	FGloamSaveDisk Disk;
	TestTrue(TEXT("Written"), Disk.Write(Slot, FString(), Old, Told).GetResult() && !Disk.Owes());

	IFileManager::Get().MakeDirectory(*Wall, true);              // no new file can be made here now, as on a full disk
	TestFalse(TEXT("Not written"), Disk.Write(Slot, FString(), New, Told).GetResult());
	TestTrue(TEXT("It is told, and the old file is whole"), Failed->load() == 1 && Same(File, Old));
	TestTrue(TEXT("The new state is kept"), Disk.Owes() && Disk.Unwritten(Slot) == New);
	Disk.PayOwed();
	TestTrue(TEXT("Tried again it is still kept"), Failed->load() == 2 && Disk.Owes() && Disk.Unwritten(Slot) == New);
	IFileManager::Get().DeleteDirectory(*Wall, false, true);
	Disk.PayOwed();
	TestTrue(TEXT("With room it is written, and nothing is owed any more"), !Disk.Owes() && Disk.Unwritten(Slot).Num() == 0 && Same(File, New));

	IFileManager::Get().MakeDirectory(*Wall, true);
	TestFalse(TEXT("Not written again"), Disk.Write(Slot, FString(), Old, Told).GetResult());
	Disk.Forgive(Slot);
	IFileManager::Get().DeleteDirectory(*Wall, false, true);
	Disk.PayOwed();
	TestTrue(TEXT("What is forgiven never comes back"), Same(File, New));
	IFileManager::Get().Delete(*File, false, true, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLastRunTest, "Gloamdelve.Release.LastRun", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamLastRunTest::RunTest(const FString& Parameters)
{
	using GloamLastRun::EEnd;
	TestTrue(TEXT("The first start has nothing to say"), GloamLastRun::Judge(FString()) == EEnd::Never);
	TestTrue(TEXT("A run without an end was cut off"), GloamLastRun::Judge(TEXT("2026-01-01 10:00:00  Gloamdelve 1.0, Shipping\n")) == EEnd::Cut);
	TestTrue(TEXT("A run with one was not"), GloamLastRun::Judge(TEXT("Gloamdelve 1.0\n2026-01-01 10:00:00  ended by itself\n")) == EEnd::Well);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWindowSizeTest, "Gloamdelve.Release.Window", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamWindowSizeTest::RunTest(const FString& Parameters)
{
	for (const FIntPoint& Screen : { FIntPoint(1280, 720), FIntPoint(1366, 768), FIntPoint(1920, 1080), FIntPoint(3840, 2160), FIntPoint(5120, 1440), FIntPoint(1080, 1920), FIntPoint(0, 0) })
	{
		const FIntPoint Size = GloamWindow::SizeFor(Screen);
		const FIntPoint Room = Screen.X > 0 ? Screen : FIntPoint(1920, 1080);
		TestTrue(FString::Printf(TEXT("%d x %d leaves room around the window (%d x %d)"), Screen.X, Screen.Y, Size.X, Size.Y),
			Size.X > 0 && Size.Y > 0 && Size.X < Room.X && Size.Y < Room.Y);
		TestTrue(TEXT("It is 16 to 9"), FMath::IsNearlyEqual(static_cast<float>(Size.X) / Size.Y, 16.f / 9.f, 0.01f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSelfCheckGateTest, "Gloamdelve.Release.CheckNeverStartsByItself", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamSelfCheckGateTest::RunTest(const FString& Parameters)
{
	const FString Folder = GloamReleaseTestsLocal::NewFolder();
	const TCHAR* const All = TEXT("Gloamdelve -userdir=C:/Somewhere/ -GloamCheck");
	TestFalse(TEXT("Not without the mark"), GloamSelfCheck::MayRun(All, Folder));
	FFileHelper::SaveStringToFile(TEXT("x"), *(Folder / GloamSelfCheck::MarkFile));
	TestTrue(TEXT("With all three"), GloamSelfCheck::MayRun(All, Folder));
	TestFalse(TEXT("Not without a folder of its own"), GloamSelfCheck::MayRun(TEXT("Gloamdelve -GloamCheck"), Folder));
	TestFalse(TEXT("Not without the switch"), GloamSelfCheck::MayRun(TEXT("Gloamdelve -userdir=C:/Somewhere/"), Folder));
	IFileManager::Get().DeleteDirectory(*Folder, false, true);
	return true;
}

#endif
