// Console commands of the choices, for looking at them without waiting for the floor that has one.
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "HAL/IConsoleManager.h"
#include "Rules/GloamChoices.h"
#include "Rules/GloamStories.h"
#include "Ui/GloamLenderTalk.h"
#include "World/GloamCrossings.h"
#include "World/GloamKneel.h"

namespace GloamChoicesCommandsLocal
{
	using GloamStoryCore::EKind;

	void Scene(const TArray<FString>& Args, UWorld* World, EKind Kind, const TCHAR* What)
	{
		UGloamCrossings* Choices = UGloamCrossings::Get(World);
		if (!Choices) { return; }
		const std::vector<const GloamStoryCore::FStory*> All = GloamStories::Book().All(Kind);
		if (Args.Num() == 0)
		{
			FString Names;
			for (const GloamStoryCore::FStory* One : All) { Names += GloamStories::Text(One->Id) + TEXT(" "); }
			UE_LOG(LogGloam, Display, TEXT("%d of kind %s: %s"), static_cast<int32>(All.size()), What, *Names);
			return;
		}
		const bool bDone = Choices->Force(Kind, FName(*Args[0]));
		UE_LOG(LogGloam, Display, TEXT("%s %s: %s"), What, *Args[0], bDone ? TEXT("it stands beside you") : TEXT("there is none of that name, or no room here"));
	}

	void Crossing(const TArray<FString>& Args, UWorld* World) { Scene(Args, World, EKind::Crossing, TEXT("crossing")); }
	void Echo(const TArray<FString>& Args, UWorld* World) { Scene(Args, World, EKind::Echo, TEXT("echo")); }
	void Rumour(const TArray<FString>& Args, UWorld* World) { Scene(Args, World, EKind::Rumour, TEXT("rumour")); }

	void Kneel(const TArray<FString>& Args, UWorld* World)
	{
		UGloamKneel* Mercy = UGloamKneel::Get(World);
		UE_LOG(LogGloam, Display, TEXT("Kneel: %s"), Mercy && Mercy->Force() ? TEXT("the nearest one") : TEXT("nobody here has knees"));
	}

	void Collector(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCrossings* Choices = UGloamCrossings::Get(World);
		UE_LOG(LogGloam, Display, TEXT("Collector: %s"), Choices && Choices->ForceCollector() ? TEXT("she is on this floor") : TEXT("not here"));
	}

	void Lender(const TArray<FString>& Args, UWorld* World)
	{
		UE_LOG(LogGloam, Display, TEXT("Lender: %s"), GloamLender::Open(World, INDEX_NONE, 0) ? TEXT("open") : TEXT("not now"));
	}

	void Walk(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCrossings* Choices = UGloamCrossings::Get(World);
		UE_LOG(LogGloam, Display, TEXT("Walk: %s"), Choices && Choices->WalkToNext() ? TEXT("there") : TEXT("nothing waits on this floor"));
	}

	void Report(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { return; }
		const FGloamChoicesSave& Data = Hero->Data().Choices;
		UE_LOG(LogGloam, Display, TEXT("Choices: step %d, normal floors %d, crossing here %s (%s), echo here %s%s"), Data.Step, Data.Walk, *Data.Here.Crossing.ToString(), *Data.Here.Answer.ToString(),
			*Data.Here.Echo.ToString(), Data.Here.bEchoOver ? TEXT(", over") : TEXT(""));
		for (const FGloamEchoWaiting& One : Data.Waiting) { UE_LOG(LogGloam, Display, TEXT("  waits: %s from %s, step %d"), *One.Echo.ToString(), *One.From.ToString(), One.Due); }
		for (const FGloamDebt& One : Data.Debts) { UE_LOG(LogGloam, Display, TEXT("  owes %d until step %d, called %d times, work %d of %d"), One.Owing, One.Due, One.Calls, One.Done, One.Need); }
		for (const FGloamRumour& One : Data.Rumours) { UE_LOG(LogGloam, Display, TEXT("  heard: %s, road %d, floor %d, %s%s"), *One.Id.ToString(), static_cast<int32>(One.Road), One.Floor, One.bTrue ? TEXT("true") : TEXT("false"), One.bFound ? TEXT(", found") : TEXT("")); }
		if (const UGloamCrossings* Choices = UGloamCrossings::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Choices->Report()); }
	}

	void Stories(const TArray<FString>& Args, UWorld* World)
	{
		GloamStories::ReadAgain();
		UE_LOG(LogGloam, Display, TEXT("Stories read again, %d complaints"), GloamStories::Complaints().Num());
	}

	FAutoConsoleCommandWithWorldAndArgs CrossingCommand(TEXT("Gloam.Crossing"), TEXT("Puts a crossing beside the hero: Gloam.Crossing <id>. Without a name: lists them."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Crossing));
	FAutoConsoleCommandWithWorldAndArgs EchoCommand(TEXT("Gloam.Echo"), TEXT("Lets an echo arrive now: Gloam.Echo <id>. Without a name: lists them."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Echo));
	FAutoConsoleCommandWithWorldAndArgs RumourCommand(TEXT("Gloam.Rumour"), TEXT("Makes a rumour true beside the hero: Gloam.Rumour <id>."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Rumour));
	FAutoConsoleCommandWithWorldAndArgs KneelCommand(TEXT("Gloam.Kneel"), TEXT("The nearest of the people kneels."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Kneel));
	FAutoConsoleCommandWithWorldAndArgs CollectorCommand(TEXT("Gloam.Collector"), TEXT("Makes a debt late, or borrows 400 filings first, and calls Madam Tally."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Collector));
	FAutoConsoleCommandWithWorldAndArgs LenderCommand(TEXT("Gloam.Lender"), TEXT("Opens the talk about borrowing."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Lender));
	FAutoConsoleCommandWithWorldAndArgs WalkCommand(TEXT("Gloam.Choices.Walk"), TEXT("Puts the hero beside the next crossing, echo or rumor of this floor."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Walk));
	FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Choices"), TEXT("What the choices know of this hero and of this floor."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Report));
	FAutoConsoleCommandWithWorldAndArgs StoriesCommand(TEXT("Gloam.Stories"), TEXT("Reads Content/Stories again."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Stories));
}
