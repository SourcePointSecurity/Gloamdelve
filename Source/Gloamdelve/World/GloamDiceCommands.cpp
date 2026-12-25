// Console commands about the dice, the book against repeats and the end of bad luck. Rules/GloamDice.h, GloamSeen.h, GloamFinds.h.
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamFinds.h"
#include "Rules/GloamSeen.h"
#include "World/GloamForecast.h"
#include "World/GloamRoadPick.h"
#include "World/GloamWalks.h"

namespace GloamDiceCommandsLocal
{
	int32 Word(const TArray<FString>& Args, int32 Index, int32 Else) { return Args.IsValidIndex(Index) ? FCString::Atoi(*Args[Index]) : Else; }

	void Say(const FString& Text)
	{
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines);
		for (const FString& Line : Lines) { UE_LOG(LogGloam, Display, TEXT("%s"), *Line); }
	}

	FString InWords(const GloamSeen::FFacts& Facts)
	{
		FString Out;
		for (const GloamSeen::FFact& One : Facts) { Out += FString::Printf(TEXT("%s%s %s%s"), Out.IsEmpty() ? TEXT("") : TEXT(", "), *One.List.ToString(), *One.Row.ToString(), One.bFixed ? TEXT(" (fixed)") : TEXT("")); }
		return Out;
	}

	void RunSeen(const TArray<FString>& Args, UWorld* World)
	{
		if (const UGloamHero* Hero = UGloamGameInstance::HeroOf(World)) { Say(GloamSeen::Describe(Hero->Data().Seen)); }
	}

	void RunForecast(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Mode || !Hero) { return; }
		const int32 Number = Word(Args, 0, Mode->GetFloorInfo().Seed);
		const int32 Floor = FMath::Max(1, Word(Args, 1, Mode->GetFloorInfo().Floor));
		GloamSeen::FFacts Facts;
		GloamForecast::Read(Number, GloamForecast::Of(Hero->Data(), Floor, GloamChart::RoadAt(Hero->Data(), Floor)), Facts);
		Say(FString::Printf(TEXT("Number %d on floor %d: %s"), Number, Floor, *InWords(Facts)));
	}

	void RunRoadPlans(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { return; }
		for (const FGloamRoadPlan& Plan : Hero->Data().RoadPlans)
		{
			const EGloamRoad Road = static_cast<EGloamRoad>(Plan.Road);
			Say(FString::Printf(TEXT("Stretch %d, %s: road number %d"), Plan.Stretch, *GloamChart::Name(Road).ToString(), Plan.Number));
			TArray<GloamSeen::FFacts> Floors;
			GloamRoadPick::ReadRoad(Hero->Data(), Plan.Stretch, Road, Plan.Number, Floors);
			for (int32 Step = 0; Step < Floors.Num(); ++Step) { Say(FString::Printf(TEXT("  floor %d: %s"), GloamChart::LastFloorOf(Plan.Stretch) - GloamChart::Floors + 1 + Step, *InWords(Floors[Step]))); }
		}
	}

	void RunOwed(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { return; }
		if (Args.Num() > 0)
		{
			Hero->Change([&Args](FGloamHeroSave& Data)
			{
				Data.Owed.FloorsWithoutStoried = Word(Args, 0, 0);
				Data.Owed.RoadsWithoutRed = Word(Args, 1, Data.Owed.RoadsWithoutRed);
				GloamFinds::Repair(Data.Owed);
				return true;
			});
		}
		for (const FText& Line : GloamFinds::BenchLines(Hero->Data().Owed, GloamConst::AbyssalFromFloor)) { Say(Line.ToString()); }
	}

	void RunVariety(const TArray<FString>& Args, UWorld* World)
	{
		const double Began = FPlatformTime::Seconds();
		Say(GloamWalks::Report(Word(Args, 0, 60), Word(Args, 1, 30), Word(Args, 2, 1) != 0));
		Say(FString::Printf(TEXT("%.1f s"), FPlatformTime::Seconds() - Began));
	}

	FAutoConsoleCommandWithWorldAndArgs SeenCommand(TEXT("Gloam.Seen"), TEXT("The hero's book against repeats: what was met, the newest first"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSeen));
	FAutoConsoleCommandWithWorldAndArgs ForecastCommand(TEXT("Gloam.Forecast"), TEXT("What a floor number holds: Gloam.Forecast <number> <floor>, nothing for this floor"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunForecast));
	FAutoConsoleCommandWithWorldAndArgs RoadPlansCommand(TEXT("Gloam.RoadPlans"), TEXT("The numbers of the roads on the chart and what lies on them"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunRoadPlans));
	FAutoConsoleCommandWithWorldAndArgs OwedCommand(TEXT("Gloam.Owed"), TEXT("The counters against bad luck: Gloam.Owed <floors> <roads> sets them. 25 floors make the next elite pay, 12 roads the next boss"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunOwed));
	FAutoConsoleCommandWithWorldAndArgs VarietyCommand(TEXT("Gloam.Variety"), TEXT("Walks made-up heroes down and counts repeats: Gloam.Variety <heroes> <floors> <make plans 0|1>. The game stands still meanwhile"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunVariety));
}
