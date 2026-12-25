// Round five: console commands for the ways down, the states of the regions, the pasts and the floor menu.
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamFloorMenu.h"
#include "World/GloamFloorState.h"
#include "World/GloamHatches.h"
#include "World/GloamHatchesBelow.h"
#include "World/GloamPasts.h"
#include "World/GloamPastsBelow.h"
#include "World/GloamWaysHand.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

struct FGloamWaysCommands
{
	static AGloamGameMode* ModeWithHero(UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		if (!Mode || !Game) { return nullptr; }
		if (!Game->GetHero() && !Game->CreateHero(TEXT("Lamplighter"), true)) { return nullptr; }
		return Mode;
	}

	static void Print(const FString& Text)
	{
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines);
		for (const FString& Line : Lines) { UE_LOG(LogGloam, Display, TEXT("%s"), *Line); }
	}

	// A floor that would be like this is looked for and built as it is, so that what one sees is a floor of the game.
	static void Look(AGloamGameMode& Mode, int32 Biome, TFunctionRef<bool(const FGloamWayDown&)> IsIt)
	{
		int32 Floor = FMath::Max(GloamConditions::FromFloor, Mode.GetFloorInfo().Floor);
		if (Floor % GloamConst::BossEvery == 0) { ++Floor; }
		const EGloamBiome Region = Biome != INDEX_NONE ? static_cast<EGloamBiome>(Biome) : GloamRules::BiomeFor(Floor, 0);
		for (int32 Seed = 1; Seed < 20000; ++Seed)
		{
			if (!IsIt(GloamHatches::Read(Floor, Seed * 7919, Region))) { continue; }
			FGloamWaysHand::Force(Mode, Seed * 7919, Biome);
			UE_LOG(LogGloam, Display, TEXT("Floor %d, number %d. Gloam.Condition off goes back to normal"), Floor, Seed * 7919);
			FGloamWaysHand::Load(Mode, Floor);
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("No floor like that among 20000 numbers"));
	}

	static bool Off(AGloamGameMode& Mode, const TArray<FString>& Args)
	{
		if (Args.Num() == 0 || !Args[0].Equals(TEXT("off"), ESearchCase::IgnoreCase)) { return false; }
		FGloamWaysHand::Force(Mode, 0, INDEX_NONE);
		if (Mode.GetFloorInfo().Floor > 0) { FGloamWaysHand::Load(Mode, Mode.GetFloorInfo().Floor); }
		return true;
	}

	static void RunCondition(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode || Off(*Mode, Args)) { return; }
		const GloamConditions::FRow* Row = Args.Num() > 0 ? GloamConditions::Find(FName(*Args[0])) : nullptr;
		if (!Row)
		{
			if (const AGloamFloorState* State = AGloamFloorState::Find(World)) { Print(State->Report()); }
			FString Names;
			for (const GloamConditions::FRow& One : GloamConditions::Rows()) { Names += TEXT(" ") + One.Id.ToString(); }
			Print(TEXT("Gloam.Condition <name>, off, or one of:") + Names);
			return;
		}
		const FName Id = Row->Id;
		Look(*Mode, GloamIndex(Row->Biome), [Id](const FGloamWayDown& Way) { return Way.Condition == Id; });
	}

	static void RunPast(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode || Off(*Mode, Args)) { return; }
		if (Args.Num() > 0 && Args[0].Equals(TEXT("find"), ESearchCase::IgnoreCase))
		{
			if (AGloamPastsBelow* Below = AGloamPastsBelow::Find(World)) { Below->Finish(); }
			return;
		}
		const GloamPasts::FRow* Row = Args.Num() > 0 ? GloamPasts::Find(FName(*Args[0])) : nullptr;
		if (!Row)
		{
			if (const AGloamPastsBelow* Below = AGloamPastsBelow::Find(World)) { Print(Below->Report()); }
			FString Names;
			for (const GloamPasts::FRow& One : GloamPasts::Rows()) { Names += TEXT(" ") + One.Id.ToString(); }
			Print(TEXT("Gloam.Past <name>, off, find (gives what there is to find), or one of:") + Names);
			return;
		}
		const FName Id = Row->Id;
		const EGloamBiome Now = Mode->GetFloorInfo().Biome;
		Look(*Mode, Mode->GetFloorInfo().Floor > 0 && Now < EGloamBiome::Count ? GloamIndex(Now) : INDEX_NONE, [Id](const FGloamWayDown& Way) { return Way.Past == Id; });
	}

	// Danger and gain are not in the number of a floor but in the save. Only a floor of the hero's own has them.
	static void RunDanger(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		UGloamHero* Hero = Mode ? UGloamGameInstance::HeroOf(World) : nullptr;
		if (!Hero) { return; }
		const FName Danger = Args.Num() > 0 ? FName(*Args[0]) : NAME_None;
		const FName Gain = Args.Num() > 1 ? FName(*Args[1]) : NAME_None;
		if (Args.Num() == 0 || GloamHatches::DangerOf(Danger).Id.IsNone() || (Args.Num() > 1 && !GloamHatches::GainOf(Gain)))
		{
			FString Names;
			for (const GloamHatches::FGain& One : GloamHatches::Gains()) { Names += TEXT(" ") + One.Id.ToString(); }
			Print(TEXT("Gloam.Danger Quiet, Rough or Cruel, and a gain if you like:") + Names);
			return;
		}
		const int32 Floor = Mode->GetFloorInfo().Floor;
		const bool bDone = Hero->Change([Floor, Danger, Gain](FGloamHeroSave& Data)
		{
			if (Data.Ways.Next.Floor != Floor) { return false; }
			Data.Ways.Next.Danger = Danger;
			Data.Ways.Next.Gain = Gain;
			return true;
		});
		if (!bDone) { UE_LOG(LogGloam, Display, TEXT("This is not a floor of the hero's own way")); return; }
		FGloamWaysHand::Force(*Mode, 0, INDEX_NONE);
		FGloamWaysHand::Load(*Mode, Floor);
	}

	static void RunHatches(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		AGloamHatchesBelow* Below = AGloamHatchesBelow::Find(World);
		if (Below && Args.Num() > 0 && Args[0].Equals(TEXT("read"), ESearchCase::IgnoreCase)) { Below->ReadAll(); }
		if (Below) { Print(Below->Report()); }
		if (Hero) { Print(GloamHatches::Report(Hero->Data().Ways)); }
	}

	static void RunPage(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (AGloamHatchesBelow* Below = AGloamHatchesBelow::Find(World); Below && Args.Num() == 0) { Below->ReadAll(); }
		if (!Mode || !AGloamHatchesBelow::Ask(*Mode)) { UE_LOG(LogGloam, Display, TEXT("Only one hatch lies on this floor")); }
	}

	static void RunSetOff(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamFloorState* State = AGloamFloorState::Find(World)) { State->SetOff(); }
	}

	static void RunMenu(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const int32 Floor = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : Mode ? Mode->GetFloorInfo().Floor : 0;
		const int32 Seed = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : Mode ? Mode->GetFloorInfo().Seed : 1;
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const GloamFloorMenu::FMenu Menu = GloamFloorMenu::Deal(FMath::Max(1, Floor), Seed, Hero ? Hero->Data().Ways.Waiting : TArray<FName>());
		FString Out = FString::Printf(TEXT("Floor %d, number %d%s\n"), Floor, Seed, Menu.bPlain ? TEXT(": a plain floor") : TEXT(""));
		for (const FName One : Menu.Extras) { Out += TEXT("  lies here: ") + One.ToString() + TEXT("\n"); }
		for (const FName One : Menu.Waiting) { Out += TEXT("  has to wait: ") + One.ToString() + TEXT("\n"); }
		for (const GloamFloorMenu::FRow& Row : GloamFloorMenu::Rows()) { Out += FString::Printf(TEXT("  %s: %.0f%%, from floor %d, %s\n"), *Row.Id.ToString(), Row.Share * 100.f, Row.FromFloor, GloamFloorMenu::IsOpen(Row.Id) ? TEXT("open") : TEXT("not built yet")); }
		Print(Out);
	}
};

namespace GloamWaysCommandsLocal
{
	using FRun = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs Condition(TEXT("Gloam.Condition"), TEXT("Gloam.Condition <name>: a floor of its region in this state. off: back to normal. Alone: what this floor has"), FRun::CreateStatic(&FGloamWaysCommands::RunCondition));
	FAutoConsoleCommandWithWorldAndArgs Past(TEXT("Gloam.Past"), TEXT("Gloam.Past <name>: a floor with this past. find: gives what there is to find. off: back to normal"), FRun::CreateStatic(&FGloamWaysCommands::RunPast));
	FAutoConsoleCommandWithWorldAndArgs Danger(TEXT("Gloam.Danger"), TEXT("Gloam.Danger <Quiet|Rough|Cruel> [gain]: this floor again, with that on its plate"), FRun::CreateStatic(&FGloamWaysCommands::RunDanger));
	FAutoConsoleCommandWithWorldAndArgs Hatches(TEXT("Gloam.Hatches"), TEXT("The hatches of this floor and the ways the hero remembers. read: as if every plate had been read"), FRun::CreateStatic(&FGloamWaysCommands::RunHatches));
	FAutoConsoleCommandWithWorldAndArgs Page(TEXT("Gloam.HatchPage"), TEXT("Opens the plates of this floor, all of them read. Any word behind it: only the exit's"), FRun::CreateStatic(&FGloamWaysCommands::RunPage));
	FAutoConsoleCommandWithWorldAndArgs SetOff(TEXT("Gloam.SetOff"), TEXT("Oil, weed and crystals near the hero go off now"), FRun::CreateStatic(&FGloamWaysCommands::RunSetOff));
	FAutoConsoleCommandWithWorldAndArgs Menu(TEXT("Gloam.FloorMenu"), TEXT("Gloam.FloorMenu [floor] [number]: which extras lie there"), FRun::CreateStatic(&FGloamWaysCommands::RunMenu));
}
