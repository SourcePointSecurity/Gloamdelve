#include "Rules/GloamWindow.h"

#include "Gloamdelve.h"
#include "Rules/GloamLastRun.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CoreMisc.h"
#include "Misc/DelayedAutoRegister.h"
#include "UnrealEngine.h"

namespace GloamWindowLocal
{
	constexpr float Share = 0.8f;                   // of the screen, for a window
	constexpr int32 Behind = 30;                    // pictures a second while another program is in front
	bool bWasActive = false;
	bool bSlowed = false;
	bool bWasWindow = false;

	UGameUserSettings* Settings() { return GEngine ? GEngine->GetGameUserSettings() : nullptr; }

	bool Look(float)
	{
		UGameUserSettings* Mine = Settings();
		if (!Mine || !FSlateApplication::IsInitialized()) { return true; }

		// Alt+Enter leaves a window as large as the screen, with its frame outside it.
		const bool bWindow = !GloamWindow::IsFull();
		if (bWindow && !bWasWindow)
		{
			const FIntPoint Screen = Mine->GetDesktopResolution();
			if (GSystemResolution.ResX >= Screen.X && GSystemResolution.ResY >= Screen.Y) { GloamWindow::SetFull(false); }
		}
		bWasWindow = bWindow;

		// The game waits while another program is in front, so it need not keep the graphics card busy.
		const bool bActive = FSlateApplication::Get().IsActive();
		bWasActive |= bActive;
		if (const bool bSlow = bWasActive && !bActive; bSlow != bSlowed)
		{
			bSlowed = bSlow;
			if (IConsoleVariable* Limit = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
			{
				Limit->Set(bSlow ? static_cast<float>(Behind) : Mine->GetFrameRateLimit(), ECVF_SetByGameSetting);
			}
		}
		return true;
	}

	void Start()
	{
		// Tours and measurements want to know how fast the game could be, and are never in front.
		if (GIsEditor || IsRunningCommandlet() || !FApp::CanEverRender() || GloamLastRun::IsTrial()) { return; }
		if (UGameUserSettings* Mine = Settings())
		{
			// In step with the screen, whether it shows 60 or 240 pictures a second: no torn pictures, and the title page does not
			// draw a thousand of them.
			Mine->SetVSyncEnabled(true);
			if (IConsoleVariable* Step = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))) { Step->Set(1, ECVF_SetByGameSetting); }
		}
		bWasWindow = !GloamWindow::IsFull();
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Look), 0.25f);
	}

	FDelayedAutoRegisterHelper StartHook(EDelayedRegisterRunPhase::EndOfEngineInit, []() { Start(); });
}

bool GloamWindow::IsFull() { return GSystemResolution.WindowMode != EWindowMode::Windowed; }

FIntPoint GloamWindow::SizeFor(const FIntPoint& Screen)
{
	const FIntPoint Known = Screen.X > 0 && Screen.Y > 0 ? Screen : FIntPoint(1920, 1080);
	const int32 Wide = FMath::Min(FMath::RoundToInt32(Known.X * GloamWindowLocal::Share), FMath::RoundToInt32(Known.Y * GloamWindowLocal::Share * 16.f / 9.f));
	return FIntPoint(Wide, FMath::RoundToInt32(Wide * 9.f / 16.f));
}

void GloamWindow::SetFull(bool bFull)
{
	UGameUserSettings* Mine = GloamWindowLocal::Settings();
	if (!Mine) { return; }
	const FIntPoint Screen = Mine->GetDesktopResolution();
	Mine->SetFullscreenMode(bFull ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
	Mine->SetScreenResolution(bFull && Screen.X > 0 ? Screen : SizeFor(Screen));
	Mine->ApplyResolutionSettings(false);
	Mine->ConfirmVideoMode();
	Mine->SaveSettings();
}
