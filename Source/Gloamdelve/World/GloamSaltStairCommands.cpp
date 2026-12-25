// Console commands for the Salt Stair: crust, ships, finds, wind and rooms, without a hand on the pad. Tools/tours/v5_salt.txt walks
// through all of it. A floor with one of its rooms: Gloam.Room StrandedShip, SaltMill, SaltPans or DigSite.
#include "GloamSaltStairLand.h"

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

namespace GloamSaltStairCommandsLocal
{
	struct FHere
	{
		AGloamGameMode* Mode = nullptr;
		AGloamSaltStair* Land = nullptr;
		AGloamWizard* Wizard = nullptr;
		explicit operator bool() const { return Mode && Land && Wizard; }
	};

	FHere Here(UWorld* World)
	{
		FHere Out;
		Out.Mode = AGloamGameMode::Get(World);
		if (Out.Mode && Out.Mode->IsFloorReady() && Out.Mode->GetFloorInfo().Biome == EGloamBiome::Salt)
		{
			Out.Land = AGloamSaltStair::Find(World);
			Out.Wizard = AGloamWizard::Find(World);
		}
		if (!Out) { UE_LOG(LogGloam, Display, TEXT("This is not the Salt Stair. Gloam.Salt.Go [DustWind|Mirror|NightFrost|plain] [floor] goes there")); }
		return Out;
	}

	// Beside a place, on the side of the camera, where the hero hides nothing.
	bool Move(const FHere& Place, const FVector& At, double Aside)
	{
		FVector Spot;
		if (!FGloamExtrasHand::Flow(*Place.Mode).FindFreeNear(At + FVector(-Aside, -Aside, 0.0), 45.f, Spot)) { return false; }
		Spot.Z = Place.Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		const FVector Look = (At - Spot).GetSafeNormal2D();
		return Place.Wizard->TeleportTo(Spot, Look.IsNearlyZero() ? Place.Wizard->GetActorRotation() : FRotator(0.0, Look.Rotation().Yaw, 0.0), false, true);
	}

	void Say(const FHere& Place) { UE_LOG(LogGloam, Display, TEXT("The Salt Stair: %s"), *Place.Land->Report()); }

	// To the nearest thing with this name. False: there is none on this floor.
	bool GoTo(const FHere& Place, const TCHAR* What, double Aside, FVector* Out = nullptr)
	{
		FVector At;
		if (!Place.Land->FindSpot(What, At)) { UE_LOG(LogGloam, Display, TEXT("There is no %s on this floor"), What); return false; }
		if (Out) { *Out = At; }
		return Move(Place, At, Aside);
	}

	bool HasNow(const TArray<FString>& Args)
	{
		for (const FString& Word : Args) { if (Word.Equals(TEXT("now"), ESearchCase::IgnoreCase)) { return true; } }
		return false;
	}

	void RunGo(const TArray<FString>& Args, UWorld* World)
	{
		if (!GEngine) { return; }
		const FString State = Args.Num() > 0 ? Args[0] : FString();
		for (const TCHAR* const Name : { TEXT("DustWind"), TEXT("Mirror"), TEXT("NightFrost") })
		{
			// The state looks for a floor of its region by itself.
			if (State.Equals(Name, ESearchCase::IgnoreCase)) { GEngine->Exec(World, *(FString(TEXT("Gloam.Condition ")) + Name)); return; }
		}
		const int32 Floor = FMath::Max(16, FCString::Atoi(*(Args.Num() > 1 ? Args[1] : State)));
		GEngine->Exec(World, *FString::Printf(TEXT("Gloam.Regions.Go salt %d"), Floor));
	}

	void RunCrust(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		FVector At;
		if (!Place) { return; }
		// "in": onto it, to feel it give way. Otherwise beside it.
		const bool bIn = Args.Num() > 0 && Args[0].Equals(TEXT("in"), ESearchCase::IgnoreCase);
		if (GoTo(Place, TEXT("crust"), bIn ? 0.0 : 230.0, &At) && (bIn || HasNow(Args))) { Place.Land->Crack(At); }
	}

	void RunShip(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		if (!Place) { return; }
		const FString Name = Args.Num() > 0 && !Args[0].Equals(TEXT("now"), ESearchCase::IgnoreCase) ? Args[0].ToLower() : FString(TEXT("ship"));
		if (GoTo(Place, *Name, 40.0) && HasNow(Args) && !Place.Land->UseNear(Place.Wizard)) { UE_LOG(LogGloam, Display, TEXT("Nothing to use there now")); }
	}

	void RunRoom(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		if (!Place) { return; }
		for (const TCHAR* const Name : { TEXT("mill"), TEXT("pans"), TEXT("rig") })
		{
			FVector At;
			if ((Args.Num() > 0 && !HasNow(Args) && !Args[0].Equals(Name, ESearchCase::IgnoreCase)) || (Args.Num() > 1 && !Args[0].Equals(Name, ESearchCase::IgnoreCase))) { continue; }
			if (!Place.Land->FindSpot(Name, At)) { continue; }
			Move(Place, At, 190.0);
			if (HasNow(Args) && !Place.Land->UseNear(Place.Wizard)) { UE_LOG(LogGloam, Display, TEXT("It rests, or it has given all it had")); }
			Say(Place);
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Salt.Room [mill|pans|rig] [now]: it is not on this floor. Gloam.Room SaltMill, SaltPans or DigSite makes one that has it"));
	}

	void RunDig(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		FVector At;
		if (!Place) { return; }
		const bool bMound = Args.Num() > 0 && Args[0].Equals(TEXT("mound"), ESearchCase::IgnoreCase);
		if (GoTo(Place, bMound ? TEXT("mound") : TEXT("find"), 230.0, &At) && HasNow(Args)) { Place.Land->Dig(At); }
		Say(Place);
	}

	void RunBoom(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		if (Place && GoTo(Place, TEXT("boom"), 310.0) && HasNow(Args)) { Place.Land->GustNow(); }
	}

	void RunVane(const TArray<FString>& Args, UWorld* World)
	{
		if (const FHere Place = Here(World)) { GoTo(Place, TEXT("vane"), 170.0); }
	}

	void RunGust(const TArray<FString>& Args, UWorld* World)
	{
		if (const FHere Place = Here(World)) { Place.Land->GustNow(); Say(Place); }
	}

	void RunReport(const TArray<FString>& Args, UWorld* World)
	{
		const FHere Place = Here(World);
		if (!Place) { return; }
		Say(Place);
		// Meshes that are missing are drawn as plain shapes, so say which.
		static const TCHAR* const Names[] = { TEXT("SM_Salt_FloorAlt"), TEXT("SM_HazardCrust"), TEXT("SM_HazardCrustSunk"), TEXT("SM_HazardBoom"), TEXT("SM_HazardBoomArm"), TEXT("SM_ShipRibs"),
			TEXT("SM_Salt_WallAlt"), TEXT("SM_Salt_WallLow"), TEXT("SM_Salt_WindVane"), TEXT("SM_Salt_WindVaneHead"), TEXT("SM_Salt_DigMound"), TEXT("SM_SaltMill"), TEXT("SM_SaltMillSails"),
			TEXT("SM_SaltPans"), TEXT("SM_DigRig"), TEXT("SM_Moor_Nets"), TEXT("SM_ChoirBell"), TEXT("SM_Moor_ChartTable") };
		UGloamAssets* Assets = UGloamAssets::Get(World);
		for (const TCHAR* const Name : Names)
		{
			const FGloamMesh Found = Assets ? Assets->Find(FName(Name)) : FGloamMesh();
			if (!Found.Mesh || Found.bStandIn) { UE_LOG(LogGloam, Display, TEXT("  %s is missing"), Name); }
		}
	}

	using FRun = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs GoCommand(TEXT("Gloam.Salt.Go"), TEXT("A floor of the Salt Stair: Gloam.Salt.Go [DustWind|Mirror|NightFrost|plain] [floor]"), FRun::CreateStatic(&RunGo));
	FAutoConsoleCommandWithWorldAndArgs CrustCommand(TEXT("Gloam.Salt.Crust"), TEXT("Beside the nearest whole crust; now: and it gives way; in: on top of it"), FRun::CreateStatic(&RunCrust));
	FAutoConsoleCommandWithWorldAndArgs ShipCommand(TEXT("Gloam.Salt.Ship"), TEXT("Gloam.Salt.Ship [ribs|ferry|netter|tender|gunboat] [now]: into the nearest, and with now its thing is used"), FRun::CreateStatic(&RunShip));
	FAutoConsoleCommandWithWorldAndArgs RoomCommand(TEXT("Gloam.Salt.Room"), TEXT("Gloam.Salt.Room [mill|pans|rig] [now]: beside its thing, and with now it is used"), FRun::CreateStatic(&RunRoom));
	FAutoConsoleCommandWithWorldAndArgs DigCommand(TEXT("Gloam.Salt.Dig"), TEXT("Gloam.Salt.Dig [mound] [now]: beside the nearest find, and with now it comes out"), FRun::CreateStatic(&RunDig));
	FAutoConsoleCommandWithWorldAndArgs BoomCommand(TEXT("Gloam.Salt.Boom"), TEXT("Beside the nearest boom; now: and a gust gets up"), FRun::CreateStatic(&RunBoom));
	FAutoConsoleCommandWithWorldAndArgs VaneCommand(TEXT("Gloam.Salt.Vane"), TEXT("Beside the nearest wind vane"), FRun::CreateStatic(&RunVane));
	FAutoConsoleCommandWithWorldAndArgs GustCommand(TEXT("Gloam.Salt.Gust"), TEXT("The next gust, now"), FRun::CreateStatic(&RunGust));
	FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Salt.Report"), TEXT("Crust, finds, ships, rooms and wind of this floor, and which meshes are missing"), FRun::CreateStatic(&RunReport));
}

#endif
