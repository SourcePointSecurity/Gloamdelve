// Console: one command for each new thing of the rooms of round five. A recipe is wished for with Gloam.Recipe and holds until it is
// ended; the game mode asks GloamRoomWishes::Now() when it deals the rooms of a floor.
#include "GloamRoomWishes.h"

#include "Gloamdelve.h"
#include "GloamGameMode.h"
#include "GloamGreatSights.h"
#include "GloamMeetings.h"
#include "GloamPieceRules.h"
#include "GloamRoomGround.h"
#include "GloamRoomPieces.h"
#include "GloamWizard.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamRoomWishesLocal
{
	GloamRecipes::FWish Wish;
	FName Sight;
}

const GloamRecipes::FWish& GloamRoomWishes::Now() { return GloamRoomWishesLocal::Wish; }
FName GloamRoomWishes::Sight() { return GloamRoomWishesLocal::Sight; }

#if !UE_BUILD_SHIPPING

namespace GloamRoomWishesLocal
{
	// Beside a thing, on free floor.
	bool GoTo(UWorld* World, const FVector& At)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Mode || !Hero || !Mode->IsFloorReady()) { return false; }
		for (float Away = 180.f; Away <= 900.f; Away += 90.f)
		{
			for (int32 Turn = 0; Turn < 12; ++Turn)
			{
				FVector Spot = At + FRotator(0.f, 225.f + 30.f * Turn, 0.f).Vector() * Away;
				if (!Mode->IsWalkable(Spot)) { continue; }
				Spot.Z = Hero->GetActorLocation().Z;
				return Hero->TeleportTo(Spot, (At - Spot).Rotation(), false, true);
			}
		}
		return false;
	}

	void RunRecipe(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() == 0)
		{
			for (int32 Place = 0; Place < static_cast<int32>(EGloamRoomPart::Count); ++Place)
			{
				FString Line;
				for (const FGloamRecipeRow& Row : GloamRecipes::Rows()) { if (Row.Place == static_cast<EGloamRoomPart>(Place)) { Line += TEXT(" ") + FString(Row.Id); } }
				UE_LOG(LogGloam, Display, TEXT("%s:%s"), GloamRecipes::PlaceName(static_cast<EGloamRoomPart>(Place)), *Line);
			}
			UE_LOG(LogGloam, Display, TEXT("Gloam.Recipe <name> [<name> ...]: rooms get these from the next floor on. Gloam.Recipe none ends it. Then Gloam.Floor makes a floor"));
			return;
		}
		Wish = GloamRecipes::FWish();
		for (const FString& Arg : Args)
		{
			const FName Id(*Arg);
			if (GloamRecipes::Find(EGloamRoomPart::Middle, Id)) { Wish.Middle = Id; Wish.bMachines = Wish.bWays = true; }
			else if (GloamRecipes::Find(EGloamRoomPart::Edge, Id)) { Wish.Edge = Id; }
			else if (GloamRecipes::Find(EGloamRoomPart::Ground, Id)) { Wish.Ground = Id; }
			else if (GloamRecipes::Find(EGloamRoomPart::State, Id)) { Wish.State = Id; }
			else if (GloamRecipes::Find(EGloamRoomPart::Meet, Id)) { Wish.Meet = Id; }
			else if (!Arg.Equals(TEXT("none"), ESearchCase::IgnoreCase)) { UE_LOG(LogGloam, Display, TEXT("No part of a room is called %s"), *Arg); }
		}
	}

	void RunPiece(const TArray<FString>& Args, UWorld* World)
	{
		AGloamRoomPieces* Pieces = AGloamRoomPieces::Find(World);
		AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Pieces || !Hero) { UE_LOG(LogGloam, Display, TEXT("No room pieces on this floor")); return; }
		if (Args.Num() > 0 && Args[0].Equals(TEXT("use"), ESearchCase::IgnoreCase)) { Pieces->UseNear(Hero); return; }
		FVector At;
		if (Pieces->FindNear(Hero->GetActorLocation(), Args.Num() > 0 ? FName(*Args[0]) : FName(), At)) { GoTo(World, At); }
		UE_LOG(LogGloam, Display, TEXT("Room pieces:%s"), *Pieces->Report());
	}

	void RunMeet(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamMeetings* Meetings = UGloamMeetings::Get(World);
		if (!Meetings) { return; }
		FVector At;
		if (Args.Num() > 0 && Meetings->FindWay(FName(*Args[0]), At)) { GoTo(World, At + FVector(900.0, 0.0, 0.0)); }
		UE_LOG(LogGloam, Display, TEXT("Meetings:%s"), *Meetings->Report());
	}

	void RunSight(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() > 0)
		{
			Sight = Args[0].Equals(TEXT("none"), ESearchCase::IgnoreCase) ? FName() : FName(*Args[0]);
			if (!Sight.IsNone() && !GloamSightRules::Find(Sight)) { Sight = FName(); }
			FString Line;
			for (const FGloamSightRow& Row : GloamSightRules::Rows()) { Line += TEXT(" ") + FString(Row.Id); }
			UE_LOG(LogGloam, Display, TEXT("Sight of the next floors: %s. One of:%s, or none to end it"), *Sight.ToString(), *Line);
			return;
		}
		if (const AGloamGreatSight* Here = AGloamGreatSight::Find(World)) { GoTo(World, Here->GetWork().At + FVector(-700.0, -700.0, 0.0)); }
		else { UE_LOG(LogGloam, Display, TEXT("No great sight on this floor")); }
	}

	void RunGround(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamRoomGround* Ground = AGloamRoomGround::Find(World);
		UE_LOG(LogGloam, Display, TEXT("Ground:%s"), Ground ? *Ground->Report() : TEXT(" nothing"));
	}

	FAutoConsoleCommandWithWorldAndArgs RecipeCommand(TEXT("Gloam.Recipe"), TEXT("What rooms are put together from: Gloam.Recipe lists all, Gloam.Recipe <names> wishes for some, Gloam.Recipe none ends it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunRecipe));
	FAutoConsoleCommandWithWorldAndArgs PieceCommand(TEXT("Gloam.Piece"), TEXT("Go to a room piece: Gloam.Piece [<name>], use the nearest: Gloam.Piece use"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPiece));
	FAutoConsoleCommandWithWorldAndArgs MeetCommand(TEXT("Gloam.Meet"), TEXT("What the foes of this floor are doing; Gloam.Meet <name> goes there"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunMeet));
	FAutoConsoleCommandWithWorldAndArgs SightCommand(TEXT("Gloam.Sight"), TEXT("Go to the great sight of the floor; Gloam.Sight <name> wishes for one on the next floors, none ends it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSight));
	FAutoConsoleCommandWithWorldAndArgs GroundCommand(TEXT("Gloam.Ground"), TEXT("What lies on the floors of the rooms"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunGround));
}

#endif
