#include "Rules/GloamFast.h"

#include "Gloamdelve.h"
#include "DynamicRHI.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "RenderTimer.h"
#include "SceneView.h"

namespace GloamFastLocal
{
	TAutoConsoleVariable<int32> WalkSwitch(TEXT("Gloam.Fast.Walk"), 1, TEXT("1: foes remember the floor under them for a moment. 0: they look for it in every frame"));
	TAutoConsoleVariable<int32> BreathSwitch(TEXT("Gloam.Fast.Breath"), 1, TEXT("1: bodies that only breathe are posed in every third frame. 0: in every frame"));
	TAutoConsoleVariable<int32> SkinsSwitch(TEXT("Gloam.Fast.Skins"), 1, TEXT("1: parts of one body that wear the same stuff share one skin. 0: each has its own. For bodies made from now on"));
	TAutoConsoleVariable<int32> ViewSwitch(TEXT("Gloam.Fast.View"), 1, TEXT("1: the view is worked out once for all bars and numbers. 0: for each of them"));
	TAutoConsoleVariable<int32> SleepSwitch(TEXT("Gloam.Fast.Sleep"), 1, TEXT("1: chests, levers and loot at rest are not asked every frame. 0: they are. For things that come to rest from now on"));

	constexpr int32 Counters = static_cast<int32>(GloamFast::ECount::Count);
	int64 Counts[Counters] = {};
	uint64 CountedFrom = 0;

	// The view of the interface. Only used in the frame it was taken in.
	TWeakObjectPtr<const APlayerController> ViewPlayer;
	uint64 ViewFrame = 0;
	FMatrix ViewMatrix = FMatrix::Identity;
	FIntRect ViewRect;

	struct FClock
	{
		double Sum = 0.0;
		double Worst = 0.0;
		void Add(double Ms) { Sum += Ms; Worst = FMath::Max(Worst, Ms); }
	};
	FClock Game;
	FClock Draw;
	FClock Send;
	FClock Card;
	int32 ClockFrames = 0;
}

bool GloamFast::Walk()   { return GloamFastLocal::WalkSwitch.GetValueOnGameThread() != 0; }
bool GloamFast::Breath() { return GloamFastLocal::BreathSwitch.GetValueOnGameThread() != 0; }
bool GloamFast::Skins()  { return GloamFastLocal::SkinsSwitch.GetValueOnGameThread() != 0; }
bool GloamFast::View()   { return GloamFastLocal::ViewSwitch.GetValueOnGameThread() != 0; }
bool GloamFast::Sleep()  { return GloamFastLocal::SleepSwitch.GetValueOnGameThread() != 0; }

void GloamFast::Note(ECount What, int32 Number)
{
	const int32 Index = static_cast<int32>(What);
	if (Index >= 0 && Index < GloamFastLocal::Counters) { GloamFastLocal::Counts[Index] += Number; }
}

void GloamFast::OpenView(const APlayerController* Player)
{
	using namespace GloamFastLocal;
	ViewPlayer.Reset();
	const ULocalPlayer* Local = Player && View() ? Player->GetLocalPlayer() : nullptr;
	if (!Local || !Local->ViewportClient) { return; }
	FSceneViewProjectionData Data;
	if (!Local->GetProjectionData(Local->ViewportClient->Viewport, Data)) { return; }
	ViewMatrix = Data.ComputeViewProjectionMatrix();
	ViewRect = Data.GetConstrainedViewRect();
	ViewPlayer = Player;
	ViewFrame = GFrameCounter;
}

bool GloamFast::ToPixels(const APlayerController* Player, const FVector& At, FVector2D& OutPixels)
{
	using namespace GloamFastLocal;
	if (!Player) { return false; }
	Note(ECount::PointAsked);
	if (ViewFrame != GFrameCounter || ViewPlayer.Get() != Player) { return Player->ProjectWorldLocationToScreen(At, OutPixels, true); }
	Note(ECount::PointSpared);
	// The same steps as UGameplayStatics::ProjectWorldToScreen, without working out the view again.
	const bool bBefore = FSceneView::ProjectWorldToScreen(At, ViewRect, ViewMatrix, OutPixels);
	OutPixels -= FVector2D(ViewRect.Min);
	return bBefore && Player->PostProcessWorldToScreen(At, OutPixels, true);
}

void GloamFast::AddClocks()
{
	using namespace GloamFastLocal;
	// The engine writes these once for every frame, for the frame before. Waiting for others is not in them.
	Game.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
	Draw.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime));
	Send.Add(FPlatformTime::ToMilliseconds(GRHIThreadTime));
	Card.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
	++ClockFrames;
}

FString GloamFast::ClockLine()
{
	using namespace GloamFastLocal;
	const double Frames = static_cast<double>(FMath::Max(ClockFrames, 1));
	const FString Line = FString::Printf(TEXT("clocks over %d frames, average (worst) ms: game %.2f (%.1f), drawing %.2f (%.1f), sending %.2f (%.1f), card %.2f (%.1f)"),
		ClockFrames, Game.Sum / Frames, Game.Worst, Draw.Sum / Frames, Draw.Worst, Send.Sum / Frames, Send.Worst, Card.Sum / Frames, Card.Worst);
	Game = Draw = Send = Card = FClock();
	ClockFrames = 0;
	return Line;
}

FString GloamFast::CountLine()
{
	using namespace GloamFastLocal;
	const double Frames = static_cast<double>(FMath::Max<uint64>(GFrameCounter - CountedFrom, 1));
	const auto Per = [Frames](ECount What) { return static_cast<double>(Counts[static_cast<int32>(What)]) / Frames; };
	const FString Line = FString::Printf(
		TEXT("each frame: floors looked for %.1f, spared %.1f; poses %.1f, spared %.1f; points of the view %.1f, spared %.1f; in all: skins %lld, spared %lld; things asleep %lld"),
		Per(ECount::FloorAsked), Per(ECount::FloorSpared), Per(ECount::PoseAsked), Per(ECount::PoseSpared), Per(ECount::PointAsked), Per(ECount::PointSpared),
		Counts[static_cast<int32>(ECount::SkinAsked)], Counts[static_cast<int32>(ECount::SkinSpared)], Counts[static_cast<int32>(ECount::FellAsleep)]);
	FMemory::Memzero(Counts);
	CountedFrom = GFrameCounter;
	return Line;
}

#if !UE_BUILD_SHIPPING
namespace GloamFastLocal
{
	FAutoConsoleCommand ReportCommand(TEXT("Gloam.Fast.Report"), TEXT("What the ways to save time have spared since the last report"),
		FConsoleCommandDelegate::CreateLambda([]()
		{
			UE_LOG(LogGloam, Log, TEXT("FAST walk %d, breath %d, skins %d, view %d, sleep %d; %s"), GloamFast::Walk() ? 1 : 0, GloamFast::Breath() ? 1 : 0,
				GloamFast::Skins() ? 1 : 0, GloamFast::View() ? 1 : 0, GloamFast::Sleep() ? 1 : 0, *GloamFast::CountLine());
		}));
}
#endif
