#include "Rules/GloamQuality.h"

#include "Async/Async.h"
#include "Containers/Ticker.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Gloamdelve.h"
#include "GloamGameMode.h"
#include "GloamUi.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RHIGlobals.h"
#include "RHIStats.h"
#include "UnrealClient.h"

#include <atomic>

// How a level gets into the engine. DefaultEngine.ini sets the small pools with the priority of project settings and
// [SystemSettings]. The engine's own quality groups are weaker than both, so they cannot raise them. The values here come from
// Config\DefaultScalability.ini, sections [GloamLook@0..2], and are set as "game override", one step above those files and below the
// command line and the console: what someone types by hand always wins. The value from before is remembered and put back.
//
// How automatic decides. Two numbers: the graphics memory within reach, and the time the card needs for a frame.
//   Memory: the smaller of what Windows grants the game (DXGI budget, from the RHI) and what is really free on the card plus what the
//   game holds already. The second number is needed because the budget stays high while other programs fill the card, as the engine
//   says itself in D3D12Adapter.cpp:1945. It comes from the NVIDIA driver's nvml.dll, which every NVIDIA driver installs. On other
//   cards it is unknown and automatic stops at high.
//   Moments: at start, on the title screens, behind the cover of a new floor (up or down), and during play only down, only when
//   nothing is near. Always one step.

namespace GloamQualityLocal
{
	static TAutoConsoleVariable<int32> Switch(TEXT("Gloam.Look.Quality"), 1,
		TEXT("1: picture levels small, high and ultra. 0: only the settings from before, which are the same as small."));

	constexpr double SmoothMs = 1000.0 / 60.0;
	constexpr double RoomToRise = 1.1;               // a level has to fit with a tenth to spare before it is taken
	constexpr double RoomToStay = 0.8;               // and is left when a fifth is missing, so that it does not go back and forth
	constexpr double RoomByHand = 0.5;               // a level chosen by hand may be tight, but with half of it missing the game stands still
	constexpr double StuckMs = 200.0;                // fewer than five pictures a second
	constexpr int32 StuckWindows = 2;                // for so many windows in a row: down at once, fight or not
	constexpr double HighCosts = 1.25;               // guesses of how much longer a frame takes one level up
	constexpr double UltraCosts = 1.4;
	constexpr double RiseUnderMs = 16.0;
	constexpr double ShortSeconds = 10.0;            // memory has to be short for this long
	constexpr double WindowSeconds = 5.0;            // frame time is judged in windows of this length
	constexpr int32 SlowWindows = 4;                 // so many in a row
	constexpr double CalmSeconds = 4.0;              // and no foe near for this long
	constexpr double SettleSeconds = 3.0;            // the start of a floor is not judged
	constexpr double BarSeconds = 1800.0;            // a level that was too slow is left alone for half an hour
	constexpr double ProbeSeconds = 2.0;
	constexpr double MB = 1024.0 * 1024.0;

	// One level, as the ini file has it.
	struct FTable
	{
		bool bFound = false;
		double NeedsMB = 0.0;
		double PerMegapixel = 0.0;
		double PixelShare = 1.0;
		double HistoryUpTo = 0.0;
		TArray<TPair<FString, FString>> Lines;
	};

	// ------------------------------------------------------------ Rules without an engine, so that they can be tested

	struct FReading
	{
		double RoomMB = 0.0;                         // graphics memory the game could have, with what it holds
		bool bCard = false;                          // the card's own free memory is part of it
		double GpuMs = 0.0;                          // 0 when not measured at the present level
		double PlayedSeconds = 0.0;
	};

	static double RoomFrom(double BudgetMB, double OwnMB, double CardFreeMB)
	{
		if (CardFreeMB < 0.0) { return FMath::Max(0.0, BudgetMB); }
		const double Card = CardFreeMB + FMath::Max(0.0, OwnMB);
		return BudgetMB > 0.0 ? FMath::Min(BudgetMB, Card) : Card;
	}

	static bool FitsUp(int32 To, const FReading& R, double NeedsMB)
	{
		return R.RoomMB >= NeedsMB * RoomToRise && (To < GloamQuality::Ultra || R.bCard);
	}

	static bool SmoothUp(int32 To, const FReading& R)
	{
		if (To >= GloamQuality::Ultra) { return R.PlayedSeconds >= 20.0 && R.GpuMs > 0.0 && R.GpuMs * UltraCosts <= RiseUnderMs; }
		return R.GpuMs <= 0.0 || R.GpuMs * HighCosts <= RiseUnderMs;
	}

	// The level to go to, at most one step from Now. Needs and Barred have one entry for each level.
	static int32 Decide(int32 Now, const FReading& R, const double* Needs, const bool* Barred)
	{
		if (Now > GloamQuality::Small && R.RoomMB < Needs[Now] * RoomToStay) { return Now - 1; }
		if (Now + 1 < GloamQuality::Levels && !Barred[Now + 1] && FitsUp(Now + 1, R, Needs[Now + 1]) && SmoothUp(Now + 1, R)) { return Now + 1; }
		return Now;
	}

	// The richest level up to the one chosen by hand that can run at all.
	static int32 HandLevel(int32 Wanted, const FReading& R, const double* Needs, const bool* Barred)
	{
		for (int32 To = Wanted; To > GloamQuality::Small; --To)
		{
			if (!Barred[To] && (!R.bCard || R.RoomMB >= Needs[To] * RoomByHand)) { return To; }
		}
		return GloamQuality::Small;
	}

	static double PixelsOfHeight(double Height) { return Height * Height * 16.0 / 9.0; }

	// Pixels the engine renders by itself for a window of so many pixels: BaseEngine.ini:2254-2259 and the straight lines between those
	// points, LegacyScreenPercentageDriver.cpp:400-418. Below 720 lines it renders all of them.
	static double PixelsByEngine(double Shown)
	{
		static const double Window[] = { PixelsOfHeight(720.0), PixelsOfHeight(2160.0), PixelsOfHeight(4320.0) };
		static const double Rendered[] = { PixelsOfHeight(720.0), PixelsOfHeight(1080.0), PixelsOfHeight(1440.0) };
		if (Shown <= Window[0]) { return Shown; }
		const int32 Part = Shown <= Window[1] ? 0 : 1;
		const double Along = FMath::Clamp((Shown - Window[Part]) / (Window[Part + 1] - Window[Part]), 0.0, 1.0);
		return FMath::Lerp(Rendered[Part], Rendered[Part + 1], Along);
	}

	// In percent of the window's width, as r.ScreenPercentage wants it.
	static double PercentFor(double Shown, double PixelShare)
	{
		if (Shown <= 0.0) { return 100.0; }
		return FMath::Clamp(100.0 * FMath::Sqrt(PixelsByEngine(Shown) * PixelShare / Shown), 25.0, 100.0);
	}

	// ------------------------------------------------------------ The card's own free memory

	static std::atomic<int64> CardFree{ -1 };
	static std::atomic<int64> CardTotal{ 0 };
	static std::atomic<bool> bProbing{ false };

	struct FNvmlMemory                                // nvmlMemory_t, version 1
	{
		unsigned long long Total = 0;
		unsigned long long Free = 0;
		unsigned long long Used = 0;
	};
	using FNvmlInit = int (*)();
	using FNvmlCount = int (*)(unsigned int*);
	using FNvmlDevice = int (*)(unsigned int, void**);
	using FNvmlMemoryInfo = int (*)(void*, FNvmlMemory*);

	static FNvmlMemoryInfo AskMemory = nullptr;
	static void* Card = nullptr;

	static void ReadCard()
	{
		FNvmlMemory Now;
		if (AskMemory && Card && AskMemory(Card, &Now) == 0 && Now.Total > 0)
		{
			CardTotal = static_cast<int64>(Now.Total);
			CardFree = static_cast<int64>(Now.Free);
		}
		else
		{
			CardFree = -1;
		}
	}

	static void FindCard()
	{
#if PLATFORM_WINDOWS
		if (GRHIVendorId != 0x10DE) { return; }
		// The full path, so that no other file of this name can be picked up.
		const FString File = FPaths::Combine(FPlatformMisc::GetEnvironmentVariable(TEXT("SystemRoot")), TEXT("System32"), TEXT("nvml.dll"));
		if (!FPaths::FileExists(File)) { return; }
		void* Library = FPlatformProcess::GetDllHandle(*File);
		if (!Library) { return; }
		const FNvmlInit Init = reinterpret_cast<FNvmlInit>(FPlatformProcess::GetDllExport(Library, TEXT("nvmlInit_v2")));
		const FNvmlCount Count = reinterpret_cast<FNvmlCount>(FPlatformProcess::GetDllExport(Library, TEXT("nvmlDeviceGetCount_v2")));
		const FNvmlDevice Device = reinterpret_cast<FNvmlDevice>(FPlatformProcess::GetDllExport(Library, TEXT("nvmlDeviceGetHandleByIndex_v2")));
		const FNvmlMemoryInfo Memory = reinterpret_cast<FNvmlMemoryInfo>(FPlatformProcess::GetDllExport(Library, TEXT("nvmlDeviceGetMemoryInfo")));
		unsigned int Many = 0;
		if (!Init || !Count || !Device || !Memory || Init() != 0 || Count(&Many) != 0) { return; }
		unsigned long long Largest = 0;
		for (unsigned int Index = 0; Index < Many; ++Index)
		{
			void* One = nullptr;
			FNvmlMemory Has;
			if (Device(Index, &One) == 0 && One && Memory(One, &Has) == 0 && Has.Total > Largest)
			{
				Largest = Has.Total;
				Card = One;
			}
		}
		AskMemory = Memory;
		ReadCard();
#endif
	}

	static void ReadCardLater()
	{
		if (!AskMemory || !Card || bProbing.exchange(true)) { return; }
		AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, []()
		{
			ReadCard();
			bProbing = false;
		});
	}

	// ------------------------------------------------------------ What runs now

	static int32 LiveLevel = GloamQuality::Small;
	static int32 LiveWish = GloamQuality::Automatic;
	static bool bStarted = false;
	static bool bDecideSoon = true;                  // the first decision, and the one after the wish changed
	static FTable Tables[GloamQuality::Levels];
	static TMap<FString, FString> Before;            // console variables that were changed, with their value from before
	static double BarredUntil[GloamQuality::Levels] = {};
	static FIntPoint Window = FIntPoint::ZeroValue;

	static double OwnMB = 0.0;
	static double BudgetMB = 0.0;
	static double DemotedMB = 0.0;

	static double LastTime = 0.0;
	static double NextProbe = 0.0;
	static double NextLook = 0.0;
	static double ShortFor = 0.0;
	static double CalmFor = 0.0;
	static double ReadyFor = 0.0;
	static int32 CoveredFrames = 0;
	static bool bAskDown = false;                    // too slow for too long; waiting for a calm moment
	static double PartSeconds = 0.0;                 // the present window of five seconds
	static double PartGpu = 0.0;
	static int32 PartFrames = 0;
	static int32 SlowInARow = 0;
	static int32 StuckInARow = 0;
	static double LevelGpu = 0.0;                    // since this level began
	static double LevelSeconds = 0.0;
	static int64 LevelFrames = 0;

	struct FMeasure
	{
		int64 Frames = 0;
		int64 Late = 0;
		double Seconds = 0.0;
		double WorstMs = 0.0;
		double Gpu = 0.0;
		double MostMB = 0.0;
		double LeastFreeMB = -1.0;
	};
	static FMeasure Measure;

	static double Megapixels() { return Window.X > 0 ? static_cast<double>(Window.X) * Window.Y / 1.0e6 : 1.44; }
	static double NeedOf(int32 Which) { return Tables[Which].NeedsMB + Tables[Which].PerMegapixel * FMath::Max(0.0, Megapixels() - 1.44); }
	static double CardFreeMB() { const int64 Free = CardFree; return Free < 0 ? -1.0 : Free / MB; }
	static FString Gigabytes(double Megabytes) { return FString::Printf(TEXT("%.1f GB"), FMath::Max(0.0, Megabytes) / 1024.0); }
	static bool IsOn() { return bStarted && Switch.GetValueOnGameThread() != 0; }

	static void ReadMemory()
	{
		FRHIMemoryStats Stats;
		if (GDynamicRHI) { RHIGetMemoryStats(Stats); }
		if (Stats.IsValid())
		{
			OwnMB = Stats.UsedLocal / MB;
			BudgetMB = Stats.BudgetLocal / MB;
			DemotedMB = Stats.DemotedLocal / MB;
		}
		else
		{
			// Shipping builds do not fill it in (D3D12CommandContext.cpp:747). Then the game's share is taken as four fifths of its need.
			OwnMB = LevelSeconds > 0.0 ? NeedOf(LiveLevel) * RoomToStay : 0.0;
			BudgetMB = DemotedMB = 0.0;
		}
		Measure.MostMB = FMath::Max(Measure.MostMB, OwnMB);
		const double Free = CardFreeMB();
		if (Free >= 0.0) { Measure.LeastFreeMB = Measure.LeastFreeMB < 0.0 ? Free : FMath::Min(Measure.LeastFreeMB, Free); }
	}

	static FReading Reading()
	{
		FReading R;
		const double Free = CardFreeMB();
		R.bCard = Free >= 0.0;
		R.RoomMB = RoomFrom(BudgetMB, OwnMB, Free);
		R.GpuMs = LevelFrames > 60 ? LevelGpu / LevelFrames : 0.0;
		R.PlayedSeconds = LevelSeconds;
		return R;
	}

	static void ReadTables()
	{
		for (int32 Which = 0; Which < GloamQuality::Levels; ++Which)
		{
			FTable& Table = Tables[Which];
			Table = FTable();
			TArray<FString> Lines;
			Table.bFound = GConfig && GConfig->GetSection(*FString::Printf(TEXT("GloamLook@%d"), Which), Lines, GScalabilityIni);
			for (const FString& Line : Lines)
			{
				FString Key, Value;
				if (!Line.Split(TEXT("="), &Key, &Value)) { continue; }
				Key.TrimStartAndEndInline();
				Value.TrimStartAndEndInline();
				if (Key == TEXT("NeedsMB")) { Table.NeedsMB = FCString::Atod(*Value); }
				else if (Key == TEXT("NeedsMBPerMegapixel")) { Table.PerMegapixel = FCString::Atod(*Value); }
				else if (Key == TEXT("PixelShare")) { Table.PixelShare = FMath::Clamp(FCString::Atod(*Value), 0.25, 8.0); }
				else if (Key == TEXT("HistoryUpTo")) { Table.HistoryUpTo = FCString::Atod(*Value); }
				else { Table.Lines.Emplace(Key, Value); }
			}
		}
		if (!Tables[GloamQuality::High].bFound || !Tables[GloamQuality::Ultra].bFound)
		{
			UE_LOG(LogGloam, Warning, TEXT("Picture quality: Config\\DefaultScalability.ini has no [GloamLook@1] or [GloamLook@2], so the picture stays small."));
		}
	}

	static bool Put(const FString& Key, const FString& Value)
	{
		IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Key);
		if (!Variable) { return false; }
		const uint32 SetBy = static_cast<uint32>(Variable->GetFlags()) & static_cast<uint32>(ECVF_SetByMask);
		if (SetBy > static_cast<uint32>(ECVF_SetByGameOverride)) { return true; }      // typed by hand or on the command line: it stays
		if (Variable->GetString() != Value) { Variable->Set(*Value, ECVF_SetByGameOverride); }
		return true;
	}

	// Sets the values of a level, and puts back those it does not name.
	static void Apply(int32 To)
	{
		TMap<FString, FString> Wanted;
		if (To > GloamQuality::Small)
		{
			const FTable& Table = Tables[To];
			for (const TPair<FString, FString>& Line : Table.Lines) { Wanted.Add(Line.Key, Line.Value); }
			if (Window.X > 0)
			{
				// Set as a plain percentage: r.ScreenPercentage.Auto.PixelCountMultiplier is only read when a percentage is set by hand,
				// where nothing uses it (LegacyScreenPercentageDriver.cpp:222-226).
				const double Shown = static_cast<double>(Window.X) * Window.Y;
				double Percent = PercentFor(Shown, Table.PixelShare);
				if (const FString* Old = Before.Find(TEXT("r.ScreenPercentage"))) { Percent = FMath::Max(Percent, FCString::Atod(**Old)); }
				else if (const IConsoleVariable* Now = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))) { Percent = FMath::Max<double>(Percent, Now->GetFloat()); }
				Wanted.Add(TEXT("r.ScreenPercentage"), FString::Printf(TEXT("%.1f"), Percent));      // never coarser than small
				if (Megapixels() <= Table.HistoryUpTo) { Wanted.Add(TEXT("r.TSR.History.ScreenPercentage"), TEXT("200")); }
			}
		}
		for (const TPair<FString, FString>& Old : Before)
		{
			if (!Wanted.Contains(Old.Key)) { Put(Old.Key, Old.Value); }
		}
		int32 Missing = 0;
		for (const TPair<FString, FString>& Line : Wanted)
		{
			const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Line.Key);
			if (!Variable || Variable->TestFlags(ECVF_ReadOnly))
			{
				++Missing;
				UE_LOG(LogGloam, Warning, TEXT("Picture quality: %s %s."), *Line.Key, Variable ? TEXT("can only change at start") : TEXT("does not exist"));
				continue;
			}
			if (!Before.Contains(Line.Key)) { Before.Add(Line.Key, Variable->GetString()); }
			Put(Line.Key, Line.Value);
		}
		if (Missing > 0) { UE_LOG(LogGloam, Warning, TEXT("Picture quality: %d lines of level %d were left out."), Missing, To); }
	}

	static void Forget()                             // frame times of another level or window say nothing about this one
	{
		bAskDown = false;
		PartSeconds = PartGpu = LevelGpu = LevelSeconds = ShortFor = 0.0;
		PartFrames = SlowInARow = StuckInARow = 0;
		LevelFrames = 0;
		ReadyFor = FMath::Min(ReadyFor, 0.0);        // the new pools fill first
	}

	static void Change(int32 To, const TCHAR* Why)
	{
		if (To > GloamQuality::Small && !Tables[To].bFound) { To = GloamQuality::Small; }
		if (To == LiveLevel) { return; }
		const FReading R = Reading();
		LiveLevel = To;
		Apply(To);
		UE_LOG(LogGloam, Display, TEXT("Picture quality: %s, %s. Within reach %.0f MB, wanted %.0f MB, card time before %.1f ms."),
			GloamQuality::Name(To), Why, R.RoomMB, NeedOf(To), R.GpuMs);
		Forget();
	}

	// By hand: asked when the wish changes, on the title and behind the cover of a new floor.
	static void ReconsiderHand()
	{
		if (LiveWish == GloamQuality::Automatic || !IsOn()) { return; }
		ReadMemory();
		double Needs[GloamQuality::Levels];
		bool Barred[GloamQuality::Levels];
		const double Now = FPlatformTime::Seconds();
		for (int32 Which = 0; Which < GloamQuality::Levels; ++Which)
		{
			Needs[Which] = NeedOf(Which);
			Barred[Which] = Now < BarredUntil[Which];
		}
		const int32 Best = HandLevel(LiveWish, Reading(), Needs, Barred);
		// What runs already has shown that it runs, so only a new wish or a stuck picture takes it away.
		const int32 HandTop = LiveLevel <= LiveWish ? FMath::Max(Best, LiveLevel) : Best;
		Change(HandTop, HandTop == LiveWish ? TEXT("chosen by hand") : TEXT("less than was chosen by hand, the graphics card has no room for more"));
	}

	// Automatic, one step up or down.
	static void Reconsider(bool bUp, const TCHAR* Why)
	{
		if (LiveWish != GloamQuality::Automatic || !IsOn()) { return; }
		ReadMemory();
		double Needs[GloamQuality::Levels];
		bool Barred[GloamQuality::Levels];
		const double Now = FPlatformTime::Seconds();
		for (int32 Which = 0; Which < GloamQuality::Levels; ++Which)
		{
			Needs[Which] = NeedOf(Which);
			Barred[Which] = !bUp || !Tables[Which].bFound || Now < BarredUntil[Which];
		}
		Change(Decide(LiveLevel, Reading(), Needs, Barred), Why);
	}

	static void StepDownForSpeed()
	{
		if (LiveLevel > GloamQuality::Small)
		{
			BarredUntil[LiveLevel] = FPlatformTime::Seconds() + BarSeconds;
			Change(LiveLevel - 1, TEXT("frames took too long"));
		}
		bAskDown = false;
	}

	static bool Tick(float)
	{
		const double Now = FPlatformTime::Seconds();
		const double Step = LastTime > 0.0 ? Now - LastTime : 0.0;
		LastTime = Now;
		UGameViewportClient* View = GEngine ? GEngine->GameViewport.Get() : nullptr;
		UWorld* World = View ? View->GetWorld() : nullptr;
		if (!World || !View->Viewport) { return true; }

		if (Now >= NextProbe)
		{
			NextProbe = Now + ProbeSeconds;
			ReadCardLater();
			ReadMemory();
			const FIntPoint Size = View->Viewport->GetSizeXY();
			if (Size.X > 0 && Size.Y > 0 && Size != Window)
			{
				Window = Size;
				if (LiveLevel > GloamQuality::Small) { Apply(LiveLevel); }
				Forget();
			}
		}

		if (!IsOn())
		{
			if (LiveLevel != GloamQuality::Small) { Change(GloamQuality::Small, TEXT("levels are switched off")); }
			bDecideSoon = true;
		}
		else if (LiveWish != GloamQuality::Automatic)
		{
			if (bDecideSoon) { bDecideSoon = false; ReconsiderHand(); }
		}
		else if (bDecideSoon)
		{
			bDecideSoon = false;
			Reconsider(true, TEXT("automatic, at the start"));
		}

		const AGloamGameMode* Delve = AGloamGameMode::Get(World);
		const UGloamUi* Screens = UGloamUi::Get(World);
		const EGloamScreen Screen = Screens ? Screens->GetScreen() : EGloamScreen::None;
		const bool bReady = Delve && Delve->IsFloorReady();

		// Behind the cover of a new floor, before it is built: the cover stands for three frames first (AGloamGameMode, phase Cover).
		if (Delve && !bReady && Screen == EGloamScreen::None)
		{
			ReadyFor = 0.0;
			if (++CoveredFrames == 2)
			{
				if (bAskDown) { StepDownForSpeed(); }
				else { Reconsider(true, TEXT("automatic, at a new floor")); ReconsiderHand(); }
			}
			return true;
		}
		CoveredFrames = 0;
		if (!bReady)
		{
			// The title and the pages before play. Someone may just have closed another program because the settings page said so.
			if (Now >= NextLook) { NextLook = Now + 5.0; Reconsider(true, TEXT("automatic, before play")); ReconsiderHand(); }
			return true;
		}
		if (World->IsPaused() || Screen != EGloamScreen::None) { CalmFor = 0.0; return true; }

		ReadyFor += Step;
		if (ReadyFor < SettleSeconds) { return true; }

		const double GpuMs = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
		const double Ms = Step * 1000.0;
		++Measure.Frames;
		Measure.Seconds += Step;
		Measure.Gpu += GpuMs;
		Measure.WorstMs = FMath::Max(Measure.WorstMs, Ms);
		if (Ms > SmoothMs) { ++Measure.Late; }

		LevelSeconds += Step;
		LevelGpu += GpuMs;
		++LevelFrames;
		PartSeconds += Step;
		PartGpu += GpuMs;
		++PartFrames;
		if (PartSeconds >= WindowSeconds)
		{
			SlowInARow = PartGpu / PartFrames > SmoothMs ? SlowInARow + 1 : 0;
			bAskDown = LiveWish == GloamQuality::Automatic && SlowInARow >= SlowWindows && LiveLevel > GloamQuality::Small;
			StuckInARow = PartSeconds * 1000.0 / PartFrames > StuckMs ? StuckInARow + 1 : 0;
			if (StuckInARow >= StuckWindows && LiveLevel > GloamQuality::Small) { StepDownForSpeed(); return true; }
			PartSeconds = PartGpu = 0.0;
			PartFrames = 0;
		}

		if (LiveWish != GloamQuality::Automatic || LiveLevel == GloamQuality::Small || !IsOn()) { return true; }
		const double Free = CardFreeMB();
		const bool bShort = Reading().RoomMB < NeedOf(LiveLevel) * RoomToStay || (Free >= 0.0 && Free < 400.0) || DemotedMB > 100.0;
		ShortFor = bShort ? ShortFor + Step : 0.0;
		CalmFor = Delve->GetDanger() <= 0.f && !Delve->GetBoss() ? CalmFor + Step : 0.0;
		if (CalmFor < CalmSeconds) { return true; }
		if (bAskDown) { StepDownForSpeed(); }
		else if (ShortFor >= ShortSeconds) { Change(LiveLevel - 1, TEXT("graphics memory ran short")); }
		return true;
	}

	// "auto", "small", "high", "ultra" or a number. False when it is none of them.
	static bool Read(const FString& Word, int32& Wanted)
	{
		if (Word.StartsWith(TEXT("auto"))) { Wanted = GloamQuality::Automatic; return true; }
		for (int32 Which = 0; Which < GloamQuality::Levels; ++Which)
		{
			if (Word.Equals(GloamQuality::Name(Which), ESearchCase::IgnoreCase)) { Wanted = Which; return true; }
		}
		if (!Word.IsNumeric()) { return false; }
		Wanted = FMath::Clamp(FCString::Atoi(*Word), GloamQuality::Automatic, GloamQuality::Levels - 1);
		return true;
	}

	static void Start()
	{
		if (bStarted || GIsEditor || IsRunningCommandlet() || !FApp::CanEverRender()) { return; }
		ReadTables();
		FindCard();
		if (GConfig) { GConfig->GetInt(TEXT("GloamQuality"), TEXT("Wish"), LiveWish, GGameUserSettingsIni); }
		LiveWish = FMath::Clamp(LiveWish, GloamQuality::Automatic, GloamQuality::Levels - 1);

		// Tours are compared with each other, so they stay small whatever else the computer is doing, unless they ask for a level.
		FString Word;
#if !UE_BUILD_SHIPPING
		if (FParse::Value(FCommandLine::Get(), TEXT("GloamTour="), Word)) { LiveWish = GloamQuality::Small; }
#endif
		if (FParse::Value(FCommandLine::Get(), TEXT("GloamQuality="), Word) && !Read(Word, LiveWish))
		{
			UE_LOG(LogGloam, Warning, TEXT("-GloamQuality=%s is not auto, small, high or ultra."), *Word);
		}
		bStarted = true;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick), 0.f);
		UE_LOG(LogGloam, Display, TEXT("Picture quality: wish %s, card %.0f MB with %.0f MB free (-1: unknown)."),
			GloamQuality::Name(LiveWish), CardTotal.load() / MB, CardFreeMB());
	}

	// Runs once the engine is up and before the first frame (LaunchEngineLoop.cpp:5111).
	static FDelayedAutoRegisterHelper StartHook(EDelayedRegisterRunPhase::EndOfEngineInit, []() { Start(); });

	static void Command(const TArray<FString>& Words, UWorld*)
	{
		int32 Wanted = LiveWish;
		if (Words.Num() > 0 && Words[0].Equals(TEXT("report"), ESearchCase::IgnoreCase))
		{
			UE_LOG(LogGloam, Display, TEXT("%s"), *GloamQuality::MeasureLine());
			return;
		}
		if (Words.Num() > 0 && !Read(Words[0], Wanted))
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Quality auto, small, high, ultra or report."));
			return;
		}
		if (Words.Num() > 0) { GloamQuality::SetWish(Wanted, false); }
		UE_LOG(LogGloam, Display, TEXT("Gloam.Quality: wish %s, now %s. %s %s"), GloamQuality::Name(LiveWish), GloamQuality::Name(LiveLevel),
			*GloamQuality::StateLine(), *GloamQuality::AdviceLine());
	}

	static FAutoConsoleCommandWithWorldAndArgs QualityCommand(TEXT("Gloam.Quality"),
		TEXT("Picture quality until the game closes: auto, small, high or ultra. report: average and worst frame time and memory since the last report."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Command));
}

int32 GloamQuality::Level()
{
	return GloamQualityLocal::LiveLevel;
}

int32 GloamQuality::Motes(int32 Count)
{
	static const float Share[Levels] = { 1.f, 1.5f, 2.f };
	return Count <= 3 ? Count : FMath::RoundToInt32(Count * Share[FMath::Clamp(Level(), 0, Levels - 1)]);
}

int32 GloamQuality::Wish()
{
	return GloamQualityLocal::LiveWish;
}

void GloamQuality::SetWish(int32 Wanted, bool bKeep)
{
	using namespace GloamQualityLocal;
	LiveWish = FMath::Clamp(Wanted, Automatic, Levels - 1);
	bDecideSoon = true;
	for (double& Until : BarredUntil) { Until = 0.0; }
	if (bKeep && bStarted && GConfig)
	{
		GConfig->SetInt(TEXT("GloamQuality"), TEXT("Wish"), LiveWish, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

const TCHAR* GloamQuality::Name(int32 LevelOrAutomatic)
{
	switch (LevelOrAutomatic)
	{
	case Small: return TEXT("Small");
	case High: return TEXT("High");
	case Ultra: return TEXT("Ultra");
	default: return TEXT("Automatic");
	}
}

FString GloamQuality::StateLine()
{
	using namespace GloamQualityLocal;
	FString Line = FString::Printf(TEXT("%s now."), Name(LiveLevel));
	const double Free = CardFreeMB();
	if (Free >= 0.0)
	{
		Line += FString::Printf(TEXT(" %s of the graphics card's %s are free."), *Gigabytes(Free), *Gigabytes(CardTotal.load() / MB));
	}
	if (BudgetMB > 0.0) { Line += FString::Printf(TEXT(" The game uses %s."), *Gigabytes(OwnMB)); }
	else if (Free < 0.0) { Line += TEXT(" How much graphics memory is free is not known on this computer."); }
	return Line;
}

FString GloamQuality::AdviceLine()
{
	using namespace GloamQualityLocal;
	if (!IsOn()) { return TEXT("Quality levels are switched off, so the picture is the small one."); }
	if (!Tables[High].bFound || !Tables[Ultra].bFound) { return TEXT("The file with the richer levels is missing, so only small is there."); }

	const FReading R = Reading();
	const TCHAR* const Close = TEXT("Closing other programs that use the graphics card allows a higher level.");
	if (LiveLevel > Small && R.RoomMB < NeedOf(LiveLevel))
	{
		return FString::Printf(TEXT("%s wants about %s and the game can have %s. If the picture stutters, close other programs that use the graphics card or choose a lower level."),
			Name(LiveLevel), *Gigabytes(NeedOf(LiveLevel)), *Gigabytes(R.RoomMB));
	}
	if (LiveLevel == Ultra) { return TEXT("This is the richest level there is."); }

	const int32 Next = LiveLevel + 1;
	if (LiveWish > LiveLevel && FPlatformTime::Seconds() < BarredUntil[Next])
	{
		return FString::Printf(TEXT("%s was chosen, but the picture stood still with it, so %s is shown. %s"), Name(LiveWish), *FString(Name(LiveLevel)).ToLower(), Close);
	}
	if (Next == Ultra && !R.bCard && LiveWish == Automatic)
	{
		return TEXT("Automatic stops at high, because the free memory of this graphics card cannot be read. Ultra can be chosen by hand.");
	}
	if (R.RoomMB < NeedOf(Next) * RoomToRise)
	{
		return FString::Printf(TEXT("%s wants about %s and the game can have %s. %s"), Name(Next), *Gigabytes(NeedOf(Next) * RoomToRise), *Gigabytes(R.RoomMB), Close);
	}
	if (LiveWish != Automatic) { return FString::Printf(TEXT("There is memory for %s too."), *FString(Name(Next)).ToLower()); }
	if (FPlatformTime::Seconds() < BarredUntil[Next])
	{
		return FString::Printf(TEXT("%s was too slow a while ago, so automatic leaves it alone for half an hour."), Name(Next));
	}
	if (R.GpuMs > 0.0 && !SmoothUp(Next, R) && R.PlayedSeconds >= 20.0)
	{
		return FString::Printf(TEXT("There is memory for %s, but it would not stay at 60 pictures a second."), *FString(Name(Next)).ToLower());
	}
	return FString::Printf(TEXT("There is memory for %s. Automatic tries it at the next floor if the picture stays smooth."), *FString(Name(Next)).ToLower());
}

FString GloamQuality::MeasureLine()
{
	using namespace GloamQualityLocal;
	ReadMemory();
	const FMeasure M = Measure;
	Measure = FMeasure();
	static const IConsoleVariable* Percent = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
	static const IConsoleVariable* Textures = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.PoolSize"));
	const double Frames = static_cast<double>(FMath::Max<int64>(1, M.Frames));
	return FString::Printf(TEXT("QUALITY level %s (wish %s), window %dx%d at %.0f percent (0: engine's choice); frames %lld, average %.1f ms, worst %.1f ms, over 16.7 ms %.1f percent, card %.1f ms; ")
		TEXT("memory now %.0f MB, most %.0f MB, moved out %.0f MB, budget %.0f MB, card free %.0f MB, least %.0f MB; texture pool %d MB"),
		Name(LiveLevel), Name(LiveWish), Window.X, Window.Y, Percent ? Percent->GetFloat() : 0.f, M.Frames, M.Seconds * 1000.0 / Frames, M.WorstMs,
		100.0 * M.Late / Frames, M.Gpu / Frames, OwnMB, M.MostMB, DemotedMB, BudgetMB, CardFreeMB(), M.LeastFreeMB,
		Textures ? Textures->GetInt() : 0);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamQualityStepsTest, "Gloamdelve.Quality.Steps",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamQualityStepsTest::RunTest(const FString& Parameters)
{
	using namespace GloamQualityLocal;
	const double Needs[] = { 3300.0, 5200.0, 7800.0 };
	const bool Free[] = { false, false, false };
	const bool NoUltra[] = { false, false, true };

	FReading R;
	R.bCard = true;
	R.RoomMB = 2300.0;
	TestEqual(TEXT("a full card stays small"), Decide(0, R, Needs, Free), 0);
	TestEqual(TEXT("a full card leaves ultra by one step"), Decide(2, R, Needs, Free), 1);
	R.RoomMB = 20000.0;
	TestEqual(TEXT("an empty card goes to high first"), Decide(0, R, Needs, Free), 1);
	TestEqual(TEXT("ultra waits for a measured frame time"), Decide(1, R, Needs, Free), 1);
	R.GpuMs = 9.0;
	R.PlayedSeconds = 60.0;
	TestEqual(TEXT("ultra when frames are quick"), Decide(1, R, Needs, Free), 2);
	TestEqual(TEXT("not when it was too slow before"), Decide(1, R, Needs, NoUltra), 1);
	R.bCard = false;
	TestEqual(TEXT("not when the card's free memory is unknown"), Decide(1, R, Needs, Free), 1);
	R.bCard = true;
	R.GpuMs = 14.0;
	TestEqual(TEXT("not when frames are slow"), Decide(1, R, Needs, Free), 1);
	TestEqual(TEXT("and high neither"), Decide(0, R, Needs, Free), 0);
	R.GpuMs = 9.0;
	R.RoomMB = 5000.0;
	TestEqual(TEXT("between leaving and taking a level nothing moves, from below"), Decide(0, R, Needs, Free), 0);
	TestEqual(TEXT("and from above"), Decide(1, R, Needs, Free), 1);

	R.RoomMB = 3460.0;
	TestEqual(TEXT("ultra by hand is not begun with less than half the memory"), HandLevel(2, R, Needs, Free), 1);
	R.RoomMB = 4300.0;
	TestEqual(TEXT("ultra by hand may be tight"), HandLevel(2, R, Needs, Free), 2);
	TestEqual(TEXT("not when the picture stood still with it"), HandLevel(2, R, Needs, NoUltra), 1);
	R.RoomMB = 900.0;
	TestEqual(TEXT("small always runs"), HandLevel(2, R, Needs, Free), 0);
	R.bCard = false;
	TestEqual(TEXT("without knowledge of the card the hand decides"), HandLevel(2, R, Needs, Free), 2);

	TestEqual(TEXT("the card's free memory counts, not the budget"), RoomFrom(22000.0, 3000.0, 2200.0), 5200.0);
	TestEqual(TEXT("the budget is the limit when it is lower"), RoomFrom(4000.0, 3000.0, 9000.0), 4000.0);
	TestEqual(TEXT("only the budget without the card"), RoomFrom(9000.0, 3000.0, -1.0), 9000.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamQualityPixelsTest, "Gloamdelve.Quality.Pixels",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamQualityPixelsTest::RunTest(const FString& Parameters)
{
	using namespace GloamQualityLocal;
	TestEqual(TEXT("720 lines are rendered in full"), PercentFor(PixelsOfHeight(720.0), 1.0), 100.0, 0.01);
	TestEqual(TEXT("2160 lines from half the width"), PercentFor(PixelsOfHeight(2160.0), 1.0), 50.0, 0.01);
	TestEqual(TEXT("twice the pixels there"), PercentFor(PixelsOfHeight(2160.0), 2.0), 70.71, 0.01);
	TestEqual(TEXT("never more than the window"), PercentFor(PixelsOfHeight(900.0), 2.0), 100.0, 0.01);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamQualityFileTest, "Gloamdelve.Quality.File",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamQualityFileTest::RunTest(const FString& Parameters)
{
	using namespace GloamQualityLocal;
	ReadTables();
	for (int32 Which = 0; Which < GloamQuality::Levels; ++Which)
	{
		TestTrue(FString::Printf(TEXT("level %d is in Config\\DefaultScalability.ini"), Which), Tables[Which].bFound);
		TestTrue(FString::Printf(TEXT("level %d says what it needs"), Which), Tables[Which].NeedsMB > 0.0);
		for (const TPair<FString, FString>& Line : Tables[Which].Lines)
		{
			const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Line.Key);
			TestTrue(FString::Printf(TEXT("%s exists and may change while the game runs"), *Line.Key), Variable && !Variable->TestFlags(ECVF_ReadOnly));
		}
	}
	TestEqual(TEXT("small changes nothing"), Tables[GloamQuality::Small].Lines.Num(), 0);
	TestTrue(TEXT("each level needs more than the one before"), Tables[0].NeedsMB < Tables[1].NeedsMB && Tables[1].NeedsMB < Tables[2].NeedsMB);
	return true;
}
#endif
