// Console commands for the Rootwell: each door, hazard, bud and room, without a hand on the pad. Tools/tours/v5_rootwell.txt walks
// through all of it. A floor with one of its rooms: Gloam.Room RootStair, WellMouth or SapPress.
#include "GloamRootwell.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamFlowGrid.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace GloamRootwellCommandsLocal
{
	struct FHere
	{
		AGloamGameMode* Mode = nullptr;
		AGloamRootwell* Roots = nullptr;
		AGloamWizard* Wizard = nullptr;
		explicit operator bool() const { return Mode && Roots && Wizard; }
	};

	FHere Here(UWorld* World)
	{
		FHere Out;
		Out.Mode = AGloamGameMode::Get(World);
		if (Out.Mode && Out.Mode->IsFloorReady())
		{
			Out.Roots = AGloamRootwell::Find(World);
			Out.Wizard = AGloamWizard::Find(World);
		}
		if (!Out) { UE_LOG(LogGloam, Display, TEXT("This is not the Rootwell. Gloam.Rootwell.Go [InBud|Drought|RootWar|plain] [floor] goes there")); }
		return Out;
	}

	// Beside a place, on the side of the camera, where the hero hides nothing.
	bool Move(const FHere& Place, const FVector& At, double Aside)
	{
		FVector Spot;
		if (!FGloamExtrasHand::Flow(*Place.Mode).FindFreeNear(At + FVector(-Aside, -Aside, 0.0), 45.f, Spot)) { return false; }
		Spot.Z = Place.Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		const FVector Look = (At - Spot).GetSafeNormal2D();
		return Place.Wizard->TeleportTo(Spot, Look.IsZero() ? Place.Wizard->GetActorRotation() : FRotator(0.0, Look.Rotation().Yaw, 0.0), false, true);
	}

	void Say(const FHere& Place) { UE_LOG(LogGloam, Display, TEXT("The Rootwell: %s"), *Place.Roots->Report()); }

	void RunGo(const TArray<FString>& Args, UWorld* World)
	{
		if (!GEngine) { return; }
		const FString State = Args.Num() > 0 ? Args[0] : FString();
		for (const TCHAR* const Name : { TEXT("InBud"), TEXT("Drought"), TEXT("RootWar") })
		{
			// The state looks for a floor of its region by itself.
			if (State.Equals(Name, ESearchCase::IgnoreCase)) { GEngine->Exec(World, *(FString(TEXT("Gloam.Condition ")) + Name)); return; }
		}
		const int32 Floor = FMath::Max(16, FCString::Atoi(*(Args.Num() > 1 ? Args[1] : State)));
		GEngine->Exec(World, *FString::Printf(TEXT("Gloam.Regions.Go rootwell %d"), Floor));
	}

	void RunDoor(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		if (!Place) { return; }
		const bool bShut = Args.Num() > 0 && Args[0].Equals(TEXT("shut"), ESearchCase::IgnoreCase);
		FVector At;
		if (!Place.Roots->PlaceOfDoor(bShut, Place.Wizard->GetActorLocation(), At)) { UE_LOG(LogGloam, Display, TEXT("No root door of this floor is %s now"), bShut ? TEXT("shut") : TEXT("open")); return; }
		Move(Place, At, 230.0);
		Say(Place);
	}

	void RunTurn(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		if (!Place) { return; }
		if (!Place.Roots->TurnNow()) { UE_LOG(LogGloam, Display, TEXT("Nothing to turn: the roots creak already, or this floor has no root doors")); }
		Say(Place);
	}

	void RunLoop(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		FVector At;
		if (!Place) { return; }
		if (!Place.Roots->PlaceOfHazard(GloamRootwell::EHazard::Loop, Place.Wizard->GetActorLocation(), At)) { UE_LOG(LogGloam, Display, TEXT("There is no root loop on this floor")); return; }
		Move(Place, At, 0.0);                               // into it: it feels a foot and nothing else
		Place.Roots->SetOff(At);
	}

	void RunTap(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		FVector At;
		if (!Place) { return; }
		if (!Place.Roots->PlaceOfHazard(GloamRootwell::EHazard::Tap, Place.Wizard->GetActorLocation(), At)) { UE_LOG(LogGloam, Display, TEXT("There is no tap root on this floor")); return; }
		Move(Place, At, 190.0);
		Place.Roots->SetOff(At);
	}

	// Beside a bud. With "now" he is hurt first and steps up to it.
	void RunBud(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		FVector At;
		if (!Place) { return; }
		if (!Place.Roots->PlaceOfBud(Place.Wizard->GetActorLocation(), At)) { UE_LOG(LogGloam, Display, TEXT("No bud is left here. Gloam.Rootwell.Go InBud")); return; }
		const bool bNow = Args.Num() > 0 && Args[0].Equals(TEXT("now"), ESearchCase::IgnoreCase);
		if (bNow) { FGloamExtrasHand::SetHealth(*Place.Wizard, 0.5f); }
		Move(Place, At, bNow ? 20.0 : 170.0);
	}

	void RunRoom(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		if (!Place) { return; }
		EGloamRoomSet Set = EGloamRoomSet::None;
		bool bNow = false;
		for (const FString& Word : Args)
		{
			bNow = bNow || Word.Equals(TEXT("now"), ESearchCase::IgnoreCase);
			for (const EGloamRoomSet One : { EGloamRoomSet::RootStair, EGloamRoomSet::WellMouth, EGloamRoomSet::SapPress }) { if (Word.Equals(GloamLayouts::SetName(One), ESearchCase::IgnoreCase)) { Set = One; } }
		}
		FVector At;
		if (!Place.Roots->PlaceOfRoom(Set, At)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Rootwell.Room [RootStair|WellMouth|SapPress] [now]: it is not on this floor. Gloam.Room <name> makes one that has it")); return; }
		Move(Place, At, 190.0);
		if (!bNow) { return; }
		bool bUsed = false;
		for (const EGloamRoomSet One : { EGloamRoomSet::RootStair, EGloamRoomSet::WellMouth, EGloamRoomSet::SapPress }) { if (!bUsed && (Set == One || Set == EGloamRoomSet::None)) { bUsed = Place.Roots->UseRoom(One, Place.Wizard); } }
		if (!bUsed) { UE_LOG(LogGloam, Display, TEXT("It has given all it had, or the roots are moving already")); }
		Say(Place);
	}

	// Beside the nearest shut door, or an open one, and fire to it. Works in every state, so that it can be looked at.
	void RunBurn(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		FVector At;
		if (!Place) { return; }
		const FVector From = Place.Wizard->GetActorLocation();
		if (!Place.Roots->PlaceOfDoor(true, From, At) && !Place.Roots->PlaceOfDoor(false, From, At)) { UE_LOG(LogGloam, Display, TEXT("There is no root door on this floor")); return; }
		Move(Place, At, 250.0);
		if (!Place.Roots->BurnNear(At)) { UE_LOG(LogGloam, Display, TEXT("It burns already, or has burned")); }
	}

	void RunReport(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		if (!Place) { return; }
		Say(Place);
		// Meshes that are missing are drawn as plain shapes, so say which.
		static const TCHAR* const Names[] = { TEXT("SM_RootDoor"), TEXT("SM_RootDoorHalf"), TEXT("SM_HazardSnare"), TEXT("SM_HazardSnareShut"), TEXT("SM_HazardTap"), TEXT("SM_HazardTapRoot"),
			TEXT("SM_Root_BudShut"), TEXT("SM_Root_BudOpen"), TEXT("SM_RootStair"), TEXT("SM_WellMouth"), TEXT("SM_SapPress") };
		UGloamAssets* Assets = UGloamAssets::Get(World);
		for (const TCHAR* const Name : Names)
		{
			const FGloamMesh Found = Assets ? Assets->Find(FName(Name)) : FGloamMesh();
			if (!Found.Mesh || Found.bStandIn) { UE_LOG(LogGloam, Display, TEXT("  %s is missing"), Name); }
		}
	}

	using FRun = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs GoCommand(TEXT("Gloam.Rootwell.Go"), TEXT("A floor of the Rootwell: Gloam.Rootwell.Go [InBud|Drought|RootWar|plain] [floor]. Every fifth floor is a boss and has no root doors"), FRun::CreateStatic(&RunGo));
	FAutoConsoleCommandWithWorldAndArgs DoorCommand(TEXT("Gloam.Rootwell.Door"), TEXT("Beside the nearest open root door; Gloam.Rootwell.Door shut: beside a shut one"), FRun::CreateStatic(&RunDoor));
	FAutoConsoleCommandWithWorldAndArgs TurnCommand(TEXT("Gloam.Rootwell.Turn"), TEXT("The roots begin to creak; five seconds later the doors change"), FRun::CreateStatic(&RunTurn));
	FAutoConsoleCommandWithWorldAndArgs LoopCommand(TEXT("Gloam.Rootwell.Loop"), TEXT("Into the nearest root loop"), FRun::CreateStatic(&RunLoop));
	FAutoConsoleCommandWithWorldAndArgs TapCommand(TEXT("Gloam.Rootwell.Tap"), TEXT("Beside the nearest tap root, and it comes down"), FRun::CreateStatic(&RunTap));
	FAutoConsoleCommandWithWorldAndArgs BudCommand(TEXT("Gloam.Rootwell.Bud"), TEXT("Beside the nearest bud; Gloam.Rootwell.Bud now: hurt, and right up to it"), FRun::CreateStatic(&RunBud));
	FAutoConsoleCommandWithWorldAndArgs RoomCommand(TEXT("Gloam.Rootwell.Room"), TEXT("Gloam.Rootwell.Room [RootStair|WellMouth|SapPress] [now]: beside its thing, and with now it is used"), FRun::CreateStatic(&RunRoom));
	FAutoConsoleCommandWithWorldAndArgs BurnCommand(TEXT("Gloam.Rootwell.Burn"), TEXT("Beside the nearest root door, and fire to it, as in a drought"), FRun::CreateStatic(&RunBurn));
	FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Rootwell.Report"), TEXT("Levels, doors, hazards, buds and rooms of this floor, and which meshes are missing"), FRun::CreateStatic(&RunReport));
}

#endif
