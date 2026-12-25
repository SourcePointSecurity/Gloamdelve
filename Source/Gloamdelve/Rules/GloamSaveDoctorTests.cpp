// Tests of the save doctor. In a folder of their own under the temporary files of the computer, never in the folder of the saves.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamGameInstance.h"
#include "GloamSaveDisk.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rules/GloamSaveDoctor.h"
#include "UObject/Package.h"

namespace GloamSaveDoctorTestLocal
{
	using GloamDoctorRules::EVerdict;
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	struct FWard
	{
		const FString Root = FPaths::Combine(FPlatformProcess::UserTempDir(), TEXT("GloamDoctorTest_") + FGuid::NewGuid().ToString(EGuidFormats::Digits));
		const FString Live = Root / TEXT("Live");
		const FString Shelf = Root / TEXT("Shelf");
		const FGloamBackups Copies = FGloamBackups(Live, Shelf);
		const FGloamSaveDoctor Doctor = FGloamSaveDoctor(Live, Shelf);
		const FString Slot = GloamSaveLocal::SlotFor(FGuid(1, 2, 3, 4));

		~FWard() { IFileManager::Get().DeleteDirectory(*Root, false, true); }
		FString File(const TCHAR* End = TEXT("")) const { return Live / (Slot + End + TEXT(".sav")); }
		FGloamSaveHealth Look() const { return Doctor.Look(Slot, TEXT("?"), false); }

		static TArray<uint8> Hero(int32 Level, int32 Version = GloamConst::SaveVersion)
		{
			UGloamSave* Object = NewObject<UGloamSave>(GetTransientPackage());
			Object->Version = Version;
			Object->Hero.Id = FGuid(1, 2, 3, 4);
			Object->Hero.HeroName = TEXT("Patient");
			Object->Hero.Level = Level;
			return GloamSaveLocal::Pack(Object);
		}
		static bool Spoil(const FString& Path)
		{
			TArray<uint8> Bytes;
			if (!FFileHelper::LoadFileToArray(Bytes, *Path, FILEREAD_Silent) || Bytes.Num() < 40) { return false; }
			Bytes[Bytes.Num() / 2] ^= 0x5A;
			return FFileHelper::SaveArrayToFile(Bytes, *Path);
		}
		int32 LevelNow(const TCHAR* End = TEXT("")) const
		{
			TArray<uint8> Bytes;
			const UGloamSave* Found = FGloamBackups::ReadWhole(File(End), Bytes) ? GloamSaveLocal::Unpack<UGloamSave>(Bytes) : nullptr;
			return Found ? Found->Hero.Level : -1;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDoctorMendTest, "Gloamdelve.Rules.SaveDoctor.Mend", GloamSaveDoctorTestLocal::Flags)
bool FGloamDoctorMendTest::RunTest(const FString& Parameters)
{
	using namespace GloamSaveDoctorTestLocal;
	const FDateTime Day(2026, 12, 24, 12, 0, 0);
	FWard Ward;
	TestTrue(TEXT("nothing there"), Ward.Look().Verdict == EVerdict::Absent);

	TestTrue(TEXT("written"), FFileHelper::SaveArrayToFile(Ward.Hero(12), *Ward.File()) && FFileHelper::SaveArrayToFile(Ward.Hero(11), *Ward.File(TEXT("_bak")))
		&& Ward.Copies.Keep(Ward.Slot, Ward.Hero(9), Day) == EGloamKept::Kept);
	const FGloamSaveHealth Fine = Ward.Look();
	TestTrue(TEXT("in good order"), Fine.Verdict == EVerdict::Good);
	TestEqual(TEXT("its name"), Fine.Name, FString(TEXT("Patient")));
	TestEqual(TEXT("one copy"), Fine.WholeCopies, 1);
	TestTrue(TEXT("mending a good one changes nothing"), Ward.Doctor.Mend(Fine, Day) && Ward.LevelNow() == 12 && Ward.LevelNow(TEXT("_bak")) == 11);

	TestTrue(TEXT("the spare is spoiled"), Ward.Spoil(Ward.File(TEXT("_bak"))) && Ward.Look().Verdict == EVerdict::BackupBad);
	TestTrue(TEXT("mended"), Ward.Doctor.Mend(Ward.Look(), Day + FTimespan::FromMinutes(1)));
	TestEqual(TEXT("the save is the same"), Ward.LevelNow(), 12);
	TestEqual(TEXT("and its spare is whole"), Ward.LevelNow(TEXT("_bak")), 12);

	TestTrue(TEXT("an older spare"), FFileHelper::SaveArrayToFile(Ward.Hero(11), *Ward.File(TEXT("_bak"))));
	TestTrue(TEXT("the save is spoiled"), Ward.Spoil(Ward.File()) && Ward.Look().Verdict == EVerdict::FromBackup);
	TestTrue(TEXT("mended from the spare"), Ward.Doctor.Mend(Ward.Look(), Day + FTimespan::FromMinutes(2)));
	TestEqual(TEXT("which wins over all copies"), Ward.LevelNow(), 11);
	TArray<FString> Aside;
	IFileManager::Get().FindFiles(Aside, *(Ward.Shelf / Ward.Slot / TEXT("*.spoilt")), true, false);
	TestEqual(TEXT("nothing spoiled was thrown away"), Aside.Num(), 2);

	TestTrue(TEXT("both are spoiled"), Ward.Spoil(Ward.File()) && Ward.Spoil(Ward.File(TEXT("_bak"))) && Ward.Look().Verdict == EVerdict::FromCopy);
	TestTrue(TEXT("mended from the newest copy"), Ward.Doctor.Mend(Ward.Look(), Day + FTimespan::FromMinutes(3)));
	TestEqual(TEXT("the newest one"), Ward.LevelNow(), 11);
	TestTrue(TEXT("good again"), Ward.Look().Verdict == EVerdict::Good);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDoctorLeavesTest, "Gloamdelve.Rules.SaveDoctor.Leaves", GloamSaveDoctorTestLocal::Flags)
bool FGloamDoctorLeavesTest::RunTest(const FString& Parameters)
{
	using namespace GloamSaveDoctorTestLocal;
	const FDateTime Day(2026, 12, 24, 12, 0, 0);
	FWard Ward;
	const TArray<uint8> Later = Ward.Hero(30, GloamConst::SaveVersion + 1);
	TestTrue(TEXT("of a later game"), FFileHelper::SaveArrayToFile(Later, *Ward.File()) && Ward.Copies.Keep(Ward.Slot, Ward.Hero(9), Day) == EGloamKept::Kept);
	TestTrue(TEXT("is known as one"), Ward.Look().Verdict == EVerdict::TooNew);
	TestFalse(TEXT("and not mended"), Ward.Doctor.Mend(Ward.Look(), Day));
	TArray<uint8> Now;
	TestTrue(TEXT("not one byte of it"), FFileHelper::LoadFileToArray(Now, *Ward.File()) && Now == Later);

	TestTrue(TEXT("a deleted hero"), IFileManager::Get().Delete(*Ward.File()) && Ward.Look().Verdict == EVerdict::Gone);
	Ward.Doctor.Mend(Ward.Look(), Day);
	TestFalse(TEXT("does not come back by itself"), IFileManager::Get().FileExists(*Ward.File()));
	TestTrue(TEXT("a shared file does"), Ward.Doctor.Look(Ward.Slot, TEXT("?"), true).Verdict == EVerdict::FromCopy);
	return true;
}

#endif
