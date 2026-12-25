// The console of the vows. Commands that change a hero work with a temporary hero only, as those of Hero/GloamLifeCommands.cpp do.
//
//   Gloam.Vows                 what is sworn, the table, the cord, and all fourteen
//   Gloam.Vow.Swear <Id>       swears it, whatever lies on the table; without a name: the first card
//   Gloam.Vow.Break <Id>       takes the word back
//   Gloam.Vow.Keep             as if a boss had fallen after enough floors
//   Gloam.Vow.Knots <n>
//   Gloam.Vow.Time <seconds>   so long on this floor already
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "Hero/GloamVowHand.h"
#include "Rules/GloamVows.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace GloamVowCommandsLocal
{
	UGloamHero* Hero(UWorld* World, bool bToChange)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		if (!Game || !Who) { UE_LOG(LogGloam, Display, TEXT("There is no hero")); return nullptr; }
		if (bToChange && !Game->IsTemporary()) { UE_LOG(LogGloam, Display, TEXT("Only with a temporary hero")); return nullptr; }
		return Who;
	}

	FName Word(const TArray<FString>& Args) { return Args.Num() > 0 ? FName(*Args[0]) : FName(); }

	void RunTell(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Who = Hero(World, false);
		if (!Who) { return; }
		const FGloamHeroSave& Data = Who->Data();
		for (const FGloamVowOath& Each : Data.Vows.Sworn)
		{
			FString Voice;
			for (const FName Skill : Each.Voice) { Voice += TEXT(" ") + Skill.ToString(); }
			UE_LOG(LogGloam, Display, TEXT("Sworn: %s, %d floors, %s. %s%s"), *Each.Vow.ToString(), Each.Walked, *GloamVows::Progress(Data, Each).ToString(), *GloamVows::HeardLine(Data, Each).ToString(), *Voice);
		}
		for (const FName Each : Data.Vows.Cards) { UE_LOG(LogGloam, Display, TEXT("On the table: %s. %s"), *Each.ToString(), *GloamVows::WhyNot(Data, Each).ToString()); }
		for (const GloamVows::FVow& Row : GloamVows::Vows())
		{
			UE_LOG(LogGloam, Display, TEXT("%-13s %s: %s / %s%s"), *Row.Id.ToString(), *Row.Name.ToString(), *Row.Price.ToString(), *Row.Gift.ToString(), GloamVows::Fits(Data, Row) ? TEXT("") : TEXT(" (not for this hero yet)"));
		}
		if (const UGloamVowHand* Hand = UGloamVowHand::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Hand->Describe()); }
	}

	void RunSwear(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who) { return; }
		FName Id = Word(Args);
		FText Why;
		const bool bDone = Who->Change([&Id, &Why](FGloamHeroSave& Data)
		{
			const TArray<FName> Cards = GloamVows::Cards(Data);
			if (Id.IsNone() && Cards.Num() > 0) { Id = Cards[0]; }
			if (GloamVows::Vow(Id)) { Data.Vows.Cards.AddUnique(Id); }
			Data.Vows.Taken = FMath::Min(Data.Vows.Taken, Data.Vows.Sworn.Num());
			Why = GloamVows::WhyNot(Data, Id);
			return GloamVows::Swear(Data, Id);
		});
		UE_LOG(LogGloam, Display, TEXT("%s: %s"), *Id.ToString(), bDone ? TEXT("sworn") : *Why.ToString());
	}

	void RunBreak(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who || Who->Data().Vows.Sworn.Num() == 0) { return; }
		const FName Id = Args.Num() > 0 ? Word(Args) : Who->Data().Vows.Sworn[0].Vow;
		const bool bDone = Who->Change([Id](FGloamHeroSave& Data) { return GloamVows::Break(Data, Id); });
		UE_LOG(LogGloam, Display, TEXT("%s: %s"), *Id.ToString(), bDone ? TEXT("broken") : TEXT("was not sworn"));
	}

	void RunKeep(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who) { return; }
		Who->Change([](FGloamHeroSave& Data)
		{
			for (FGloamVowOath& Each : Data.Vows.Sworn) { Each.Walked = FMath::Max(Each.Walked, GloamVows::LeastFloors); }
			return GloamVows::BossFell(Data, Data.DeepestFloor).Num() > 0;
		});
		RunTell(Args, World);
	}

	void RunKnots(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who || Args.Num() == 0) { return; }
		const int32 Many = FMath::Clamp(FCString::Atoi(*Args[0]), 0, 99);
		Who->Change([Many](FGloamHeroSave& Data) { Data.Vows.Knots = Many; return true; });
	}

	void RunTime(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = Hero(World, true);
		if (!Who || Args.Num() == 0) { return; }
		const float Seconds = FMath::Clamp(static_cast<float>(FCString::Atof(*Args[0])), 0.f, 3600.f);
		Who->Change([Seconds](FGloamHeroSave& Data) { Data.Vows.Seconds = Seconds; return false; });
	}

	FAutoConsoleCommandWithWorldAndArgs Tell(TEXT("Gloam.Vows"), TEXT("What is sworn, the table, the cord, and all fourteen vows"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunTell));
	FAutoConsoleCommandWithWorldAndArgs SwearOne(TEXT("Gloam.Vow.Swear"), TEXT("Swears a vow by its name (a temporary hero only)"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSwear));
	FAutoConsoleCommandWithWorldAndArgs BreakOne(TEXT("Gloam.Vow.Break"), TEXT("Takes a word back (a temporary hero only)"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunBreak));
	FAutoConsoleCommandWithWorldAndArgs KeepAll(TEXT("Gloam.Vow.Keep"), TEXT("Ends what is sworn as if a boss had fallen (a temporary hero only)"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunKeep));
	FAutoConsoleCommandWithWorldAndArgs Knots(TEXT("Gloam.Vow.Knots"), TEXT("So many knots in the cord (a temporary hero only)"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunKnots));
	FAutoConsoleCommandWithWorldAndArgs Time(TEXT("Gloam.Vow.Time"), TEXT("So many seconds on this floor already (a temporary hero only)"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunTime));
}

#endif
