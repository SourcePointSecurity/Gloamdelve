// Console commands of the house, for tours and for trying things out. None of them exists in a shipped game.
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Gloamdelve.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Rules/GloamCabin.h"
#include "Rules/GloamHappenings.h"
#include "Rules/GloamHome.h"
#include "Ui/GloamHomePage.h"
#include "World/GloamCrew.h"
#include "World/GloamHomeBelow.h"
#include "World/GloamHomeFigure.h"

namespace GloamHomeCommandsLocal
{
	UGloamHero* Who(UWorld* World) { return UGloamHomeBelow::HeroWithHouse(World); }
	void After(UWorld* World) { if (AGloamCrew* Crew = AGloamCrew::Find(World)) { Crew->Refresh(); } }
	FName Named(const TArray<FString>& Args) { return Args.Num() > 0 ? FName(*Args[0]) : FName(NAME_None); }

	void Report(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = Who(World);
		if (!Hero) { return; }
		const FGloamHeroSave& Data = Hero->Data();
		UE_LOG(LogGloam, Display, TEXT("House: descent %d, event '%s', letters %d, tonics %d, owing %d, banked %d"), Data.Home.Descent, *Data.Home.Event.ToString(), Data.Home.Letters.Num(), Data.Home.MoreTonics, Data.Home.Owing, Data.Home.Banked);
		for (const FGloamHomePerson& One : Data.Home.People)
		{
			FName Why;
			const GloamHome::FPerson* Row = GloamHome::Find(One.Id);
			UE_LOG(LogGloam, Display, TEXT("  %s: where %d, step %d, would move %d"), *One.Id.ToString(), One.Where, One.Step, Row ? GloamHome::Weigh(Data, *Row, Why) : 0);
		}
		for (const FName& Id : GloamHome::MeetsOf(Data.HeroSeed)) { UE_LOG(LogGloam, Display, TEXT("  may meet: %s"), *Id.ToString()); }
		for (const TPair<FName, float>& One : Data.Home.Tally) { UE_LOG(LogGloam, Display, TEXT("  counted %s: %.1f"), *One.Key.ToString(), One.Value); }
	}

	void Meet(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = Who(World);
		UGloamHomeBelow* Below = UGloamHomeBelow::Get(World);
		if (!Hero || !Below) { return; }
		const int32 Count = Args.Num() > 0 && Args[0].IsNumeric() ? FCString::Atoi(*Args[0]) : 0;
		if (Count <= 0) { Below->Met(Named(Args)); After(World); return; }
		int32 Done = 0;
		for (const FName& Id : GloamHome::MeetsOf(Hero->Data().HeroSeed)) { if (Done < Count && GloamHome::MayMeet(Hero->Data(), Id)) { Below->Met(Id); ++Done; } }
		After(World);
	}

	// For looking at a full house: whoever is named, or the first six who wait, moves in. A second word is the step of liking.
	void Bed(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = Who(World);
		if (!Hero) { return; }
		Hero->Change([&Args](FGloamHeroSave& Data)
		{
			const FName Id = Named(Args);
			if (GloamHome::Find(Id) && !GloamHome::StateOf(Data, Id)) { FGloamHomePerson& New = Data.Home.People.AddDefaulted_GetRef(); New.Id = Id; }
			for (const FName& Guest : GloamHome::Those(Data, GloamHome::Waits)) { if (Id.IsNone() || Guest == Id) { GloamHome::TakeIn(Data, Guest); } }
			if (FGloamHomePerson* State = GloamHome::StateOf(Data, Id); State && Args.Num() > 1) { State->Step = FMath::Clamp(FCString::Atoi(*Args[1]), GloamHome::Lowest, GloamHome::Highest); }
			return true;
		});
		After(World);
	}

	void Descent(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = Who(World);
		if (!Hero) { return; }
		const int32 Count = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 50) : 1;
		Hero->Change([Count](FGloamHeroSave& Data)
		{
			for (int32 Index = 0; Index < Count; ++Index)
			{
				for (const GloamHome::FChange& One : GloamHome::EndDescent(Data)) { UE_LOG(LogGloam, Display, TEXT("  %s %+d%s%s"), *One.Id.ToString(), One.By, One.bWarned ? TEXT(", warns") : TEXT(""), One.bLeft ? TEXT(", left") : TEXT("")); }
				GloamCabin::EndDescent(Data);
				GloamHappenings::Deal(Data);
			}
			return true;
		});
		After(World);
	}

	void Event(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = Who(World);
		const FName Id = Named(Args);
		if (!Hero || !GloamHappenings::Find(Id)) { return; }
		Hero->Change([Id](FGloamHeroSave& Data) { Data.Home.Event = Id; return true; });
		GloamHomePage::Open(World, GloamHomePage::ETab::Happened);
	}

	void Things(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = Who(World);
		if (!Hero) { return; }
		const int32 First = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : INDEX_NONE;
		Hero->Change([First](FGloamHeroSave& Data)
		{
			const TArray<GloamCabin::FThing>& All = GloamCabin::Things();
			for (const GloamCabin::FThing& One : All) { Data.Home.Things.AddUnique(One.Id); }
			if (First >= 0 && !All.IsEmpty())
			{
				Data.Home.Standing.Reset();
				for (int32 Place = 0; Place < FMath::Min(GloamCabin::Places, All.Num()); ++Place) { Data.Home.Standing.Add(All[(First + Place) % All.Num()].Id); }
			}
			for (const EGloamFoeKind Boss : { EGloamFoeKind::OldMeridian, EGloamFoeKind::Underbloom, EGloamFoeKind::Lampwright, EGloamFoeKind::MotherNacre, EGloamFoeKind::ChoirmasterEbb, EGloamFoeKind::OrphanEngine, EGloamFoeKind::MayorOfTin, EGloamFoeKind::TheDream }) { Data.Home.Trophies.AddUnique(GloamCabin::TrophyOf(Boss)); }
			Data.BossesFelled = FMath::Max(1, Data.BossesFelled);
			Data.Home.Descent = FMath::Max(1, Data.Home.Descent);
			return true;
		});
		After(World);
	}

	void Page(const TArray<FString>& Args, UWorld* World)
	{
		const int32 Tab = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		GloamHomePage::Open(World, static_cast<GloamHomePage::ETab>(FMath::Clamp(Tab, 0, static_cast<int32>(GloamHomePage::ETab::Count) - 1)), Args.Num() > 1 ? FName(*Args[1]) : FName(NAME_None));
	}

	void Talk(const TArray<FString>& Args, UWorld* World) { if (AGloamCrew* Crew = AGloamCrew::Find(World)) { Crew->SayAll(); } }

	// Bo is made to like the hero and to have time.
	void Bout(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = Who(World);
		if (!Hero) { return; }
		Bed({ TEXT("Bo"), TEXT("2") }, World);
		Hero->Change([](FGloamHeroSave& Data) { if (FGloamHomePerson* Bo = GloamHome::StateOf(Data, TEXT("Bo"))) { Bo->UsedOne = -1; } return true; });
		if (AGloamCrew* Crew = AGloamCrew::Find(World)) { Crew->Box(Args.Num() > 0 && Args[0].Equals(TEXT("hard"), ESearchCase::IgnoreCase)); }
	}

	// The hero stands beside whoever is to be met on this floor.
	void Walk(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHomeBelow* Below = UGloamHomeBelow::Get(World);
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (Args.Num() > 0 && Wizard)                                       // up at the harbour: to this person on the deck
		{
			for (TActorIterator<AGloamHomeFigure> It(World); It; ++It)
			{
				if (It->GetId() != Named(Args)) { continue; }
				const FVector Side = It->GetActorLocation() - FRotator(0.0, GloamConst::CameraYaw, 0.0).Vector() * 130.0;
				Wizard->SetActorLocation(FVector(Side.X, Side.Y, Wizard->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
				return;
			}
			UE_LOG(LogGloam, Display, TEXT("Not on the deck"));
			return;
		}
		if (!Below || !Wizard || !Mode || Below->Waiting().IsNone()) { UE_LOG(LogGloam, Display, TEXT("Nobody is to be met on this floor")); return; }
		const FVector At = FGloamHomeHand::FreeNear(*Mode, Below->WaitingAt() + FVector(-150.0, -150.0, 0.0), 50.f);
		Wizard->SetActorLocation(FVector(At.X, At.Y, Wizard->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	}

	// For tours that look at one place: the hero's room, the ring, a thing on the deck.
	void Stand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Wizard || Args.Num() < 2) { return; }
		Wizard->SetActorLocation(FVector(FCString::Atod(*Args[0]), FCString::Atod(*Args[1]), Wizard->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	}

	using FDo = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs One(TEXT("Gloam.Home"), TEXT("Writes the house into the log: who, what they think, what was counted"), FDo::CreateStatic(&Report));
	FAutoConsoleCommandWithWorldAndArgs Two(TEXT("Gloam.Home.Meet"), TEXT("<Id or number>: this person, or so many of the hero's own twelve, has been helped"), FDo::CreateStatic(&Meet));
	FAutoConsoleCommandWithWorldAndArgs Three(TEXT("Gloam.Home.Bed"), TEXT("[Id [step]]: moves in; without a name whoever waits"), FDo::CreateStatic(&Bed));
	FAutoConsoleCommandWithWorldAndArgs Four(TEXT("Gloam.Home.Descent"), TEXT("[number]: so many bosses have fallen, as far as the house is concerned"), FDo::CreateStatic(&Descent));
	FAutoConsoleCommandWithWorldAndArgs Five(TEXT("Gloam.Home.Event"), TEXT("<Id>: this has happened, see Tables/home_happenings.txt"), FDo::CreateStatic(&Event));
	FAutoConsoleCommandWithWorldAndArgs Six(TEXT("Gloam.Home.Things"), TEXT("[number]: everything for the cabin, and all trophies; with a number three things from there on stand in the room"), FDo::CreateStatic(&Things));
	FAutoConsoleCommandWithWorldAndArgs Seven(TEXT("Gloam.Home.Page"), TEXT("[0 to 4 [Id]]: opens the page there"), FDo::CreateStatic(&Page));
	FAutoConsoleCommandWithWorldAndArgs Eight(TEXT("Gloam.Home.Talk"), TEXT("Everybody on the deck says a line, one after the other"), FDo::CreateStatic(&Talk));
	FAutoConsoleCommandWithWorldAndArgs Nine(TEXT("Gloam.Home.Bout"), TEXT("[hard]: boxes with Bo"), FDo::CreateStatic(&Bout));
	FAutoConsoleCommandWithWorldAndArgs Ten(TEXT("Gloam.Home.Walk"), TEXT("[Id]: to whoever is to be met on this floor, or to this person on the deck"), FDo::CreateStatic(&Walk));
	FAutoConsoleCommandWithWorldAndArgs Eleven(TEXT("Gloam.Stand"), TEXT("<x> <y>: the hero stands there"), FDo::CreateStatic(&Stand));
}

#endif
