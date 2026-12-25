#include "Rules/GloamLastRun.h"

#include "Gloamdelve.h"

#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "RHI.h"

namespace GloamLastRunLocal
{
	const TCHAR* const EndWord = TEXT("ended by itself");
	constexpr int32 MostLines = 200;                // of one run; a page, not a log
	FCriticalSection Gate;
	GloamLastRun::EEnd Earlier = GloamLastRun::EEnd::Never;
	int32 Lines = 0;
	bool bOpen = false;

	FString File() { return FPaths::ProjectSavedDir() / TEXT("LastRun.txt"); }

	void Add(const FString& Line)
	{
		const FString Full = FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S  ")) + Line + LINE_TERMINATOR;
		FFileHelper::SaveStringToFile(Full, *File(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append | FILEWRITE_Silent);
	}
}

GloamLastRun::EEnd GloamLastRun::Judge(const FString& Page)
{
	if (Page.TrimStartAndEnd().IsEmpty()) { return EEnd::Never; }
	return Page.Contains(GloamLastRunLocal::EndWord) ? EEnd::Well : EEnd::Cut;
}

bool GloamLastRun::IsTrial()
{
	const TCHAR* Line = FCommandLine::Get();
	FString Word;
	return FApp::IsUnattended() || FParse::Param(Line, TEXT("GloamCheck")) || FParse::Value(Line, TEXT("-GloamTour="), Word)
		|| FParse::Value(Line, TEXT("-GloamAuto="), Word) || FParse::Value(Line, TEXT("-GloamDive="), Word);
}

void GloamLastRun::Begin()
{
	using namespace GloamLastRunLocal;
	if (GIsEditor || IsRunningCommandlet() || !FApp::CanEverRender()) { return; }
	FScopeLock Lock(&Gate);
	if (bOpen) { return; }
	bOpen = true;
	Lines = 0;
	FString Page;
	FFileHelper::LoadFileToString(Page, *File(), FFileHelper::EHashOptions::None, FILEREAD_Silent);
	Earlier = Judge(Page);
	if (Earlier == EEnd::Cut) { IFileManager::Get().Copy(*(FPaths::ProjectSavedDir() / TEXT("LastRun_cut.txt")), *File(), true, true); }
	IFileManager::Get().Delete(*File(), false, true, true);

	FString Version;
	if (GConfig) { GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni); }
	Add(FString::Printf(TEXT("Gloamdelve %s, %s"), *Version, LexToString(FApp::GetBuildConfiguration())));
	Add(FString::Printf(TEXT("Windows %s, %s, %d GB of memory"), *FPlatformMisc::GetOSVersion(), *FPlatformMisc::GetCPUBrand().TrimStartAndEnd(), FPlatformMemory::GetConstants().TotalPhysicalGB));
	Add(FString::Printf(TEXT("graphics card %s, driver %s"), *GRHIAdapterName, *GRHIAdapterUserDriverVersion));
}

GloamLastRun::EEnd GloamLastRun::Before()
{
	const EEnd Was = GloamLastRunLocal::Earlier;
	GloamLastRunLocal::Earlier = EEnd::Never;
	return Was;
}

void GloamLastRun::Note(const FString& Line)
{
	using namespace GloamLastRunLocal;
	FScopeLock Lock(&Gate);
	if (bOpen && ++Lines <= MostLines) { Add(Line); }
}

void GloamLastRun::End()
{
	using namespace GloamLastRunLocal;
	FScopeLock Lock(&Gate);
	if (!bOpen) { return; }
	bOpen = false;
	Add(EndWord);
}
