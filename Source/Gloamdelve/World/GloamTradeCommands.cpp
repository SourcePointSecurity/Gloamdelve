// Round six: console commands for the trades, the camp, the larder and the trails.
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "Hero/GloamTradeHands.h"
#include "Rules/GloamCampRules.h"
#include "Rules/GloamKitchen.h"
#include "Rules/GloamTrades.h"
#include "Rules/GloamTrails.h"
#include "World/GloamCamp.h"
#include "World/GloamListening.h"
#include "World/GloamTracks.h"
#include "World/GloamTradePlaces.h"
#include "World/GloamTradesHand.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

struct FGloamTradeCommands
{
	static bool Ready(UWorld* World, AGloamGameMode*& Mode, AGloamWizard*& Wizard, UGloamHero*& Hero)
	{
		Mode = AGloamGameMode::Get(World);
		Wizard = AGloamWizard::Find(World);
		Hero = UGloamGameInstance::HeroOf(World);
		if (Mode && Wizard && Hero) { return true; }
		UE_LOG(LogGloam, Display, TEXT("No hero stands on a floor"));
		return false;
	}

	static void Trade(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr; AGloamWizard* Wizard = nullptr; UGloamHero* Hero = nullptr;
		if (!Ready(World, Mode, Wizard, Hero)) { return; }
		const GloamTrades::FTrade* Which = Args.Num() > 0 ? GloamTrades::Find(FName(*Args[0])) : nullptr;
		if (Which)
		{
			const FName Id = Which->Id;
			const int32 Points = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 10;
			Hero->Change([Id, Points](FGloamHeroSave& Data) { GloamTrades::Learn(Data.Trades, Id, Points); return true; });
		}
		const FGloamTradesSave& Save = FGloamTradesHand::Of(*Hero);
		for (const GloamTrades::FTrade& One : GloamTrades::All())
		{
			UE_LOG(LogGloam, Display, TEXT("%s: grade %d of %d, %d points, next at %d%s"), *One.Id.ToString(), GloamTrades::GradeOf(Save, One.Id), GloamTrades::CapOf(Save, One.Id),
				GloamTrades::PointsOf(Save, One.Id), GloamTrades::NextAt(Save, One.Id), GloamTrades::IsOwn(Save, One.Id) ? TEXT(", his own") : TEXT(""));
		}
		const AGloamTradePlaces* Places = AGloamTradePlaces::Find(World);
		for (int32 Index = 0; Places && Index < Places->Num(); ++Index)
		{
			const FVector At = Places->PlaceOf(Index);
			UE_LOG(LogGloam, Display, TEXT("place %d: %s at %.0f %.0f"), Index, *Places->KindOf(Index).ToString(), At.X, At.Y);
		}
	}

	// On the side of the camera, looking at it. Without the test for room, which refuses a place that has furniture beside it.
	static void Beside(AGloamWizard& Wizard, const FVector& At, double Far)
	{
		const FVector Way = FRotator(0.0, GloamConst::CameraYaw, 0.0).Vector();
		Wizard.TeleportTo(FVector(At.X - Way.X * Far, At.Y - Way.Y * Far, Wizard.GetActorLocation().Z), Way.Rotation(), false, true);
	}

	static void Place(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr; AGloamWizard* Wizard = nullptr; UGloamHero* Hero = nullptr;
		AGloamTradePlaces* Places = AGloamTradePlaces::Find(World);
		if (!Ready(World, Mode, Wizard, Hero) || !Places || Args.Num() == 0) { return; }
		int32 Index = FCString::Atoi(*Args[0]);
		const bool bTry = Args[0].Equals(TEXT("trylock"), ESearchCase::IgnoreCase);
		if (bTry) { Index = Places->Num(); }
		if (!bTry && !Args[0].IsNumeric())                                           // the name of a kind, or "lock": the first place with one
		{
			for (Index = 0; Index < Places->Num(); ++Index)
			{
				const FName Id = Places->KindOf(Index);
				const GloamTrades::FKind* Kind = GloamTrades::FindKind(Id);
				if (Id == FName(*Args[0]) || (Args[0] == TEXT("lock") && Kind && Kind->bLock)) { break; }
			}
		}
		if (Index >= Places->Num() && (bTry || Args[0] == TEXT("lock")))              // none here: one to try the hand on, worth nothing
		{
			if (UGloamTradeHands* Hands = UGloamTradeHands::Get(World))
			{
				UGloamTradeHands::FWork Task;
				Task.Name = NSLOCTEXT("GloamTradeCommands", "TryLock", "A lock");
				Task.At = Wizard->GetActorLocation();
				Task.bLock = true;
				Task.Lock = GloamLockFeel::Make(FMath::Rand(), Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 3, bTry ? 0 : GloamTrades::GradeOf(FGloamTradesHand::Of(*Hero), TEXT("Locks")));
				const double Began = FPlatformTime::Seconds();
				Task.Then = [Began](UGloamTradeHands::EEnd How) { UE_LOG(LogGloam, Display, TEXT("LOCK %s after %.1f s"), How == UGloamTradeHands::EEnd::Done ? TEXT("open") : TEXT("lost"), FPlatformTime::Seconds() - Began); };
				Hands->Begin(*Wizard, MoveTemp(Task));
			}
			return;
		}
		if (Index < 0 || Index >= Places->Num()) { UE_LOG(LogGloam, Display, TEXT("No such place on this floor")); return; }
		if (Args.Num() == 1) { Beside(*Wizard, Places->PlaceOf(Index), 110.0); }
		else { Places->Work(Index, Args[1].Equals(TEXT("good"), ESearchCase::IgnoreCase)); }
	}

	static void Camp(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr; AGloamWizard* Wizard = nullptr; UGloamHero* Hero = nullptr;
		AGloamCamp* Fire = AGloamCamp::Find(World);
		if (!Ready(World, Mode, Wizard, Hero)) { return; }
		if (!Fire) { UE_LOG(LogGloam, Display, TEXT("This floor has no dry room")); return; }
		if (Args.Num() == 0) { Beside(*Wizard, Fire->GetPlace(), 160.0); return; }
		if (Args[0].Equals(TEXT("light"), ESearchCase::IgnoreCase))
		{
			Hero->Change([](FGloamHeroSave& Data) { Data.Trades.CampStretch = 0; Data.Trades.CampSeed = 0; return true; });     // as if this descent had had none
			Fire->Light();
			return;
		}
		if (GloamCampRules::FindVisitor(FName(*Args[0]))) { Fire->Visit(FName(*Args[0])); return; }
		for (const GloamCampRules::FVisitor& One : GloamCampRules::Visitors()) { UE_LOG(LogGloam, Display, TEXT("%s"), *One.Id.ToString()); }
	}

	static void Trail(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr; AGloamWizard* Wizard = nullptr; UGloamHero* Hero = nullptr;
		if (!Ready(World, Mode, Wizard, Hero)) { return; }
		const FString Word = Args.Num() > 0 ? Args[0] : FString();
		AGloamTracks* Tracks = AGloamTracks::Find(World);
		if (Word.Equals(TEXT("right"), ESearchCase::IgnoreCase) || Word.Equals(TEXT("wrong"), ESearchCase::IgnoreCase))
		{
			if (Tracks) { Tracks->Choose(Word.Equals(TEXT("right"), ESearchCase::IgnoreCase)); }
			return;
		}
		if (Word.Equals(TEXT("go"), ESearchCase::IgnoreCase))
		{
			if (Tracks) { Beside(*Wizard, Tracks->Here(), 160.0); }
			else { UE_LOG(LogGloam, Display, TEXT("This floor has no trail")); }
			return;
		}
		AGloamTracks::Want(FName(*Word));
		UE_LOG(LogGloam, Display, TEXT("The next floor has a trail, if it has room for one. Beasts:"));
		for (const GloamTrails::FBeast& One : GloamTrails::Beasts()) { UE_LOG(LogGloam, Display, TEXT("%s"), *One.Id.ToString()); }
	}

	static void Dish(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr; AGloamWizard* Wizard = nullptr; UGloamHero* Hero = nullptr;
		UGloamTradeHands* Hands = UGloamTradeHands::Get(World);
		if (!Ready(World, Mode, Wizard, Hero) || !Hands) { return; }
		const GloamKitchen::FMeal* Meal = Args.Num() > 0 ? GloamKitchen::FindMeal(FName(*Args[0])) : nullptr;
		if (!Meal)
		{
			for (const GloamKitchen::FMeal& One : GloamKitchen::Meals()) { UE_LOG(LogGloam, Display, TEXT("%s: %s and %s. %s"), *One.Id.ToString(), *One.First.ToString(), *GloamKitchen::SecondOf(Hero->Data().HeroSeed, One.Id).ToString(), *One.Does.ToString()); }
			return;
		}
		if (Meal->bBrew) { Hands->Pour(*Wizard, Meal->Id); return; }
		const FName Id = Meal->Id;
		Hero->Change([Id](FGloamHeroSave& Data) { Data.Trades.Dish = Id; Data.Trades.DishSpent = 0; return true; });
		Hands->Eaten();
	}

	static void Larder(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr; AGloamWizard* Wizard = nullptr; UGloamHero* Hero = nullptr;
		if (!Ready(World, Mode, Wizard, Hero)) { return; }
		const int32 Count = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 3;
		Hero->Change([Count](FGloamHeroSave& Data) { for (const GloamKitchen::FFood& One : GloamKitchen::Foods()) { GloamKitchen::Put(Data.Trades, One.Id, Count); } return true; });
	}

	static void Hear(const TArray<FString>& Args, UWorld* World)
	{
		AGloamListening* Ear = AGloamListening::Find(World);
		if (Ear && Args.Num() > 0 && !Ear->Hear(FCString::Atoi(*Args[0]))) { UE_LOG(LogGloam, Display, TEXT("Nobody is in that room")); }
	}
};

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorldAndArgs GloamTradeCommand(TEXT("Gloam.Trade"), TEXT("Gloam.Trade [trade] [points]: learns, and lists trades and the places of this floor"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamTradeCommands::Trade), ECVF_Cheat);
static FAutoConsoleCommandWithWorldAndArgs GloamPlaceCommand(TEXT("Gloam.Place"), TEXT("Gloam.Place N|lock|trylock [good|bad]: goes to a place of the trades, or does what comes of it. trylock [0-3]: a lock to try the hand on, at once. Gloam.Place.Hand 60 works it by itself"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamTradeCommands::Place), ECVF_Cheat);
static FAutoConsoleCommandWithWorldAndArgs GloamCampCommand(TEXT("Gloam.Camp"), TEXT("Gloam.Camp [light|visitor]: goes to the dry room, lights the fire once more, or brings somebody"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamTradeCommands::Camp), ECVF_Cheat);
static FAutoConsoleCommandWithWorldAndArgs GloamTrailCommand(TEXT("Gloam.Trail"), TEXT("Gloam.Trail [beast|go|right|wrong]: a trail on the next floor; goes to its next mark; chooses there"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamTradeCommands::Trail), ECVF_Cheat);
static FAutoConsoleCommandWithWorldAndArgs GloamDishCommand(TEXT("Gloam.Dish"), TEXT("Gloam.Dish [meal]: eats or drinks it; without a name all of them with this hero's recipes"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamTradeCommands::Dish), ECVF_Cheat);
static FAutoConsoleCommandWithWorldAndArgs GloamLarderCommand(TEXT("Gloam.Larder"), TEXT("Gloam.Larder [count]: so many of every food"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamTradeCommands::Larder), ECVF_Cheat);
static FAutoConsoleCommandWithWorldAndArgs GloamHearCommand(TEXT("Gloam.Hear"), TEXT("Gloam.Hear room: listens to it as if at its doorway"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamTradeCommands::Hear), ECVF_Cheat);
#endif
