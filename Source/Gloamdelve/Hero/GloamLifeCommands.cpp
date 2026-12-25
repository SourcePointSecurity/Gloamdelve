// The console of a life. Commands that change a hero work with a temporary hero only (Gloam.Hero.Temp and what makes one), so that nobody's
// own hero is spoiled by a look.
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Hero/GloamLifeHand.h"
#include "Rules/GloamBuilds.h"
#include "Rules/GloamBirthright.h"
#include "Rules/GloamLife.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamLifeCommandsLocal
{
	UGloamHero* Hero(UWorld* World, bool bToChange)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		if (!Game || !Who) { UE_LOG(LogGloam, Display, TEXT("There is no hero")); return nullptr; }
		if (bToChange && !Game->IsTemporary()) { UE_LOG(LogGloam, Display, TEXT("Only with a temporary hero")); return nullptr; }
		return Who;
	}

	FName Word(const TArray<FString>& Args, int32 At = 0) { return Args.IsValidIndex(At) ? FName(*Args[At]) : FName(); }

	void Tell(const TCHAR* What, const FGloamLifeRow* Row)
	{
		if (Row) { UE_LOG(LogGloam, Display, TEXT("%s: %s (%s). %s. %s"), What, *Row->Name.ToString(), *Row->Id.ToString(), *Row->Gift.ToString(), *Row->Price.ToString()); }
	}

	void RunTell(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Who = Hero(World, false);
		if (!Who) { return; }
		const FGloamHeroSave& Data = Who->Data();
		Tell(TEXT("Origin"), GloamLife::Origin(Data.Life.Origin));
		for (const FGloamLifeHabit& Each : Data.Life.Habits) { Tell(TEXT("Habit"), GloamLife::Habit(Each.Habit)); }
		for (const TPair<int32, FName>& Pair : Data.Life.Memories) { Tell(TEXT("Memory"), GloamLife::Find(Pair.Value)); }
		for (const GloamLife::FMark& Row : GloamLife::Marks()) { if (const int32 Side = GloamLife::SideOf(Data, Row.Id); Side > 0) { Tell(TEXT("Mark"), &Row.Sides[Side - 1]); } }
		for (const FGloamLifeScar& Each : Data.Life.Scars) { Tell(TEXT("Scar"), GloamLife::Scar(Each.Scar)); }
		for (const GloamLife::FMatter& Each : GloamLife::Matters(Data)) { UE_LOG(LogGloam, Display, TEXT("Waits: %s, %s"), *Each.Line.ToString(), *Each.Where.ToString()); }
		if (const UGloamLifeHand* Hand = UGloamLifeHand::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Hand->Describe()); }
	}

	void RunTally(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Who = Hero(World, false);
		if (UGloamLifeHand* Hand = UGloamLifeHand::Get(World)) { Hand->Flush(); }
		if (!Who) { return; }
		TArray<TPair<FName, int32>> All = Who->Data().Life.Tally.Array();
		All.Sort([](const TPair<FName, int32>& A, const TPair<FName, int32>& B) { return A.Key.LexicalLess(B.Key); });
		for (const TPair<FName, int32>& Pair : All)
		{
			if (Args.Num() == 0 || Pair.Key.ToString().Contains(Args[0])) { UE_LOG(LogGloam, Display, TEXT("%-28s %8d   lately %d"), *Pair.Key.ToString(), Pair.Value, GloamLife::Lately(Who->Data(), Pair.Key)); }
		}
	}

	void RunCount(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who || Args.Num() < 1) { return; }
		const int32 By = Args.IsValidIndex(1) ? FCString::Atoi(*Args[1]) : 1;
		const FName What = Word(Args);
		Who->Change([What, By](FGloamHeroSave& Data) { GloamLife::Count(Data, What, By); return false; });
	}

	void RunOrigin(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who) { return; }
		const FName Id = Word(Args);
		if (!GloamLife::Origin(Id))
		{
			for (const FGloamLifeRow& Row : GloamLife::Origins()) { Tell(GloamLife::IsThere(Row.Needs) ? TEXT("Origin") : TEXT("Origin, not yet"), &Row); }
			return;
		}
		Who->Change([Id](FGloamHeroSave& Data) { Data.Life.Origin = Id; GloamBirthright::Give(Data); return true; });
	}

	void RunHabit(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who) { return; }
		const FName Id = Word(Args);
		if (!GloamLife::Habit(Id)) { for (const GloamLife::FHabit& Row : GloamLife::Habits()) { Tell(TEXT("Habit"), &Row); } return; }
		const int32 Place = FMath::Clamp(Args.IsValidIndex(1) ? FCString::Atoi(*Args[1]) : 1, 1, static_cast<int32>(UE_ARRAY_COUNT(GloamLife::HabitLevels)));
		const int32 Level = GloamLife::HabitLevels[Place - 1];
		Who->Change([Id, Level](FGloamHeroSave& Data)
		{
			Data.Life.Habits.RemoveAll([Id, Level](const FGloamLifeHabit& One) { return One.Level == Level || One.Habit == Id; });
			FGloamLifeHabit One;
			One.Level = Level;
			One.Habit = Id;
			Data.Life.Habits.Add(One);
			return true;
		});
	}

	void RunMark(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who) { return; }
		const FName Id = Word(Args);
		const GloamLife::FMark* Row = GloamLife::Mark(Id);
		if (!Row)
		{
			for (const GloamLife::FMark& Each : GloamLife::Marks()) { Tell(*(Each.Id.ToString() + TEXT(" 1")), &Each.Sides[0]); Tell(*(Each.Id.ToString() + TEXT(" 2")), &Each.Sides[1]); }
			return;
		}
		const int32 Side = Args.IsValidIndex(1) ? FCString::Atoi(*Args[1]) : 1;
		const EGloamAttribute Which = Row->Attribute;
		const int32 Points = Row->Points;
		Who->Change([=](FGloamHeroSave& Data)
		{
			int32& Mine = Data.Attributes.FindOrAdd(Which);
			Mine = FMath::Max(Mine, Points);
			return GloamLife::Turn(Data, Id, Side, true) || true;
		});
	}

	void RunScar(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who) { return; }
		const FName Id = Word(Args);
		if (!GloamLife::Scar(Id)) { for (const GloamLife::FScar& Row : GloamLife::Scars()) { Tell(TEXT("Scar"), &Row); } return; }
		Who->Change([Id](FGloamHeroSave& Data)
		{
			if (Data.Life.Scars.Num() >= GloamLife::MostScars) { return false; }
			FGloamLifeScar One;
			One.Scar = Id;
			One.Floor = Data.CurrentFloor;
			Data.Life.Scars.Add(One);
			return true;
		});
	}

	void RunClear(const TArray<FString>& Args, UWorld* World)
	{
		if (UGloamHero* Who = Hero(World, true)) { Who->Change([](FGloamHeroSave& Data) { Data.Life = FGloamLife(); return true; }); }
		if (UGloamLifeHand* Hand = UGloamLifeHand::Get(World)) { Hand->OpenCards(); }
	}

	void RunBuild(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who || Args.Num() < 2) { UE_LOG(LogGloam, Display, TEXT("Gloam.Life.Build keep|on|drop 1..4")); return; }
		const int32 Place = FCString::Atoi(*Args[1]) - 1;
		const FString What = Args[0];
		const double From = FPlatformTime::Seconds();
		const bool bDone = Who->Change([&What, Place](FGloamHeroSave& Data)
		{
			return What == TEXT("keep") ? GloamBuilds::Keep(Data, Place) : What == TEXT("on") ? GloamBuilds::PutOn(Data, Place).bDone : GloamBuilds::Drop(Data, Place);
		});
		UE_LOG(LogGloam, Display, TEXT("%s %d: %s, %.2f ms with everything that follows"), *What, Place + 1, bDone ? TEXT("done") : TEXT("not done"), (FPlatformTime::Seconds() - From) * 1000.0);
	}

	void RunPage(const TArray<FString>& Args, UWorld* World)
	{
		UGloamUi* Screens = UGloamUi::Get(World);
		if (!Screens || !Hero(World, false)) { return; }
		if (Screens->GetScreen() != EGloamScreen::None) { Screens->CloseScreen(); }
		Screens->OpenScreen(Args.Num() == 0 ? EGloamScreen::Life : Args[0] == TEXT("cards") ? EGloamScreen::LifeCards : EGloamScreen::Builds);
	}

	using FMake = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs TellCommand(TEXT("Gloam.Life"), TEXT("Tells what a life has left on the hero, and what the hand of it sees now"), FMake::CreateStatic(&RunTell));
	FAutoConsoleCommandWithWorldAndArgs TallyCommand(TEXT("Gloam.Life.Tally"), TEXT("Everything that was counted. Args: a part of the name"), FMake::CreateStatic(&RunTally));
	FAutoConsoleCommandWithWorldAndArgs CountCommand(TEXT("Gloam.Life.Count"), TEXT("Counts something, to see which habits come. Args: name, how often. Temporary heroes only"), FMake::CreateStatic(&RunCount));
	FAutoConsoleCommandWithWorldAndArgs OriginCommand(TEXT("Gloam.Life.Origin"), TEXT("Gives an origin; lists them without a name. Temporary heroes only"), FMake::CreateStatic(&RunOrigin));
	FAutoConsoleCommandWithWorldAndArgs HabitCommand(TEXT("Gloam.Life.Habit"), TEXT("Gives a habit. Args: name, place 1..4; lists them without a name. Temporary heroes only"), FMake::CreateStatic(&RunHabit));
	FAutoConsoleCommandWithWorldAndArgs MarkCommand(TEXT("Gloam.Life.Mark"), TEXT("Opens a mark and turns it. Args: name, side 1 or 2; lists them without a name. Temporary heroes only"), FMake::CreateStatic(&RunMark));
	FAutoConsoleCommandWithWorldAndArgs ScarCommand(TEXT("Gloam.Life.Scar"), TEXT("Gives a scar; lists them without a name. Temporary heroes only"), FMake::CreateStatic(&RunScar));
	FAutoConsoleCommandWithWorldAndArgs ClearCommand(TEXT("Gloam.Life.Clear"), TEXT("A life without a past. Temporary heroes only"), FMake::CreateStatic(&RunClear));
	FAutoConsoleCommandWithWorldAndArgs BuildCommand(TEXT("Gloam.Life.Build"), TEXT("keep, on or drop, and the hook 1..4. Tells how long it took. Temporary heroes only"), FMake::CreateStatic(&RunBuild));
	FAutoConsoleCommandWithWorldAndArgs PageCommand(TEXT("Gloam.Life.Page"), TEXT("Opens the page of the life. Args: cards or builds for the others"), FMake::CreateStatic(&RunPage));
}
