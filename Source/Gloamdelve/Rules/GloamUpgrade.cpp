#include "Rules/GloamUpgrade.h"

#include "Rules/GloamLastRun.h"
#include "Rules/GloamSafeFile.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

namespace GloamUpgrade
{
	enum class EArchive : uint8 { Unneeded, Ready, Failed };
	enum class EFile : uint8 { Other, Shared, Hero };

	static EFile Kind(const FString& File)
	{
		FString Base = FPaths::GetBaseFilename(File);
		Base.RemoveFromEnd(TEXT("_bak"));
		if (Base.Equals(TEXT("Options")) || Base.Equals(TEXT("Stash")) || Base.Equals(TEXT("Harbour")))
		{
			return EFile::Shared;
		}
		if (!Base.RemoveFromStart(TEXT("Hero_"))) { return EFile::Other; }
		FGuid Id;
		return FGuid::ParseExact(Base,EGuidFormats::Digits,Id) && Id.IsValid() ? EFile::Hero : EFile::Other;
	}

	static EArchive Preserve(const FString& Saved)
	{
		IFileManager& Disk = IFileManager::Get();
		const FString Live = Saved / TEXT("SaveGames");
		const FString Copies = Saved / TEXT("Before_2_0");
		const FString Marker = Copies / TEXT("SNAPSHOT.txt");
		// 1.0 had no slot directory. This generation is outside the live
		// folder, so neither slot enumeration nor backup rotation can find it.
		if (Disk.FileExists(*Marker) || Disk.FileExists(*(Live / TEXT("HeroSlots.order")))) { return EArchive::Unneeded; }
		TArray<FString> Names;
		Disk.FindFiles(Names, *(Live / TEXT("*.sav")), true, false);
		if (!Names.ContainsByPredicate([](const FString& Name) { return Kind(Name)==EFile::Hero; }))
		{
			return EArchive::Unneeded;
		}
		Names.Sort();
		FString Manifest = TEXT("Gloamdelve 2.0\r\nOriginal save files before the first upgrade.\r\nKeep a copy of both versions before switching. Close the game first.\r\n\r\n");
		for (const FString& Name : Names)
		{
			if (Kind(Name)==EFile::Other) { continue; }
			const FString Source = Live / Name;
			const FString Target = Copies / TEXT("SaveGames") / Name;
			if (!Disk.FileExists(*Target))
			{
				// One file at a time. A damaged size cannot exhaust memory at startup.
				const int64 Size = Disk.FileSize(*Source);
				TArray<uint8> Body;
				if (Size < 0 || Size > 64ll*1024*1024 ||
					!FFileHelper::LoadFileToArray(Body,*Source,FILEREAD_Silent) || Body.Num()!=Size ||
					!GloamSafeFile::Write(Target,Body))
				{
					return EArchive::Failed;
				}
			}
			Manifest += Name + TEXT("\r\n");
		}
		FTCHARToUTF8 Encoded(*Manifest);
		const TArrayView<const uint8> Bytes(reinterpret_cast<const uint8*>(Encoded.Get()),Encoded.Length());
		return GloamSafeFile::Write(Marker,Bytes) ? EArchive::Ready : EArchive::Failed;
	}

	void PreserveOldRoster()
	{
		const EArchive State = Preserve(FPaths::ProjectSavedDir());
		if (State==EArchive::Ready) { GloamLastRun::Note(TEXT("Original roster copied to Before_2_0 before upgrade.")); }
		if (State==EArchive::Failed) { GloamLastRun::Note(TEXT("Could not finish the Before_2_0 copy. Check free space and back up SaveGames.")); }
	}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUpgradeFiles, "Gloamdelve.Save.BeforeUpgrade",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamUpgradeFiles::RunTest(const FString& Parameters)
{
	using namespace GloamUpgrade;
	const FString Sandbox = FPaths::ProjectSavedDir()/TEXT("Automation")/(TEXT("Roster_")+FGuid::NewGuid().ToString(EGuidFormats::Digits));
	const FString Live = Sandbox/TEXT("SaveGames");
	const FString Copy = Sandbox/TEXT("Before_2_0/SaveGames");
	IFileManager& Disk = IFileManager::Get();
	if (Disk.DirectoryExists(*Sandbox) || !Disk.MakeDirectory(*Live,true)) { AddError(TEXT("No test folder")); return false; }
	ON_SCOPE_EXIT { Disk.DeleteDirectory(*Sandbox,false,true); };
	const FString Hero = TEXT("Hero_")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const TArray<uint8> First{1,3,4,8}, Second{2,5,6,9};
	TestTrue(TEXT("No folder for a new player"), Preserve(Sandbox)==EArchive::Unneeded);
	for (const FString& File : TArray<FString>{TEXT("Harbour.sav"), TEXT("Options.sav"), TEXT("Stash.sav"), TEXT("Hero_like.sav"), TEXT("Unrelated.sav")})
	{
		TestTrue(TEXT("Shared fixture"), GloamSafeFile::Write(Live/File,First));
	}
	TestTrue(TEXT("No copy on prefix alone"),Preserve(Sandbox)==EArchive::Unneeded);
	TestTrue(TEXT("Only a backup still counts"),GloamSafeFile::Write(Live/(Hero+TEXT("_bak.sav")),First));
	TestTrue(TEXT("Capture"),Preserve(Sandbox)==EArchive::Ready);
	TArray<FString> Names;
	Disk.FindFiles(Names,*(Copy/TEXT("*.sav")),true,false);
	TestEqual(TEXT("Three shared files and the backup"),Names.Num(),4);
	TestFalse(TEXT("Unknown saves stay outside"),Disk.FileExists(*(Copy/TEXT("Unrelated.sav"))));
	TestTrue(TEXT("Simulated later progress"),GloamSafeFile::Write(Live/TEXT("Stash.sav"),Second));
	TestTrue(TEXT("Only once"),Preserve(Sandbox)==EArchive::Unneeded);
	TArray<uint8> Check;
	TestTrue(TEXT("Original untouched"), FFileHelper::LoadFileToArray(Check,*(Copy/TEXT("Stash.sav"))) && Check==First);
	TestTrue(TEXT("Live progress untouched"),FFileHelper::LoadFileToArray(Check,*(Live/TEXT("Stash.sav"))) && Check==Second);
	return true;
}
#endif
