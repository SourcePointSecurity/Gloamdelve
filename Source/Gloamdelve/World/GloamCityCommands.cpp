// Console commands for Bellglass City: a floor with the house one wants, then to each lamp, door and pane, without a hand on the pad.
#include "GloamCityStreets.h"

#include "Gloamdelve.h"
#include "GloamFlowGrid.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace GloamCityCommands
{
	// The city of the floor, once it can be walked on. Says so when there is none.
	AGloamCityStreets* Ready(UWorld* World, AGloamGameMode*& OutMode, AGloamWizard*& OutWizard)
	{
		OutMode = AGloamGameMode::Get(World);
		OutWizard = AGloamWizard::Find(World);
		AGloamCityStreets* City = AGloamCityStreets::Live(World);
		if (!City || !OutMode || !OutWizard || !OutMode->IsFloorReady())
		{
			UE_LOG(LogGloam, Display, TEXT("City: this floor is none. Gloam.City.Go [house] [floor] makes one"));
			return nullptr;
		}
		return City;
	}

	// Beside a place, on the side of the camera, where the hero hides nothing.
	bool Move(AGloamGameMode& Mode, AGloamWizard& Wizard, const FVector& At, double Aside)
	{
		FVector Spot;
		if (!FGloamExtrasHand::Flow(Mode).FindFreeNear(At + FVector(-Aside, -Aside, 0.0), 45.f, Spot)) { return false; }
		Spot.Z = Wizard.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		const FVector Look = (At - Spot).GetSafeNormal2D();
		return Wizard.TeleportTo(Spot, Look.IsZero() ? Wizard.GetActorRotation() : FRotator(0.0, Look.Rotation().Yaw, 0.0), false, true);
	}

	FString Names()
	{
		FString All;
		for (const GloamCity::FHouse& Row : GloamCity::Houses()) { All += FString(TEXT(" ")) + Row.Id; }
		return All;
	}

	// Count when no kind was named; false when the name is wrong.
	bool KindFrom(const TArray<FString>& Args, EGloamHouse& Out)
	{
		Out = EGloamHouse::Count;
		if (Args.Num() < 1 || Args[0].IsNumeric() || GloamCity::FindHouse(Args[0], Out)) { return true; }
		UE_LOG(LogGloam, Display, TEXT("City: no house of that name. There are:%s"), *Names());
		return false;
	}

	void RunGo(const TArray<FString>& Args, UWorld* World)
	{
		EGloamHouse Kind = EGloamHouse::Count;
		if (!World || !GEngine || !KindFrom(Args, Kind)) { return; }
		int32 Floor = 36;
		for (const FString& Arg : Args) { if (Arg.IsNumeric()) { Floor = FMath::Clamp(FCString::Atoi(*Arg), 1, 9999); } }
		GloamCityStreets::Force(Kind);
		GEngine->Exec(World, *FString::Printf(TEXT("Gloam.Regions.Go town %d"), Floor));
	}

	void RunHouse(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr;
		AGloamWizard* Wizard = nullptr;
		EGloamHouse Kind = EGloamHouse::Count;
		const AGloamCityStreets* City = Ready(World, Mode, Wizard);
		FVector At;
		if (!City || !KindFrom(Args, Kind)) { return; }
		if (!City->HouseAt(Kind, At)) { UE_LOG(LogGloam, Display, TEXT("City: there is no such house here. %s"), *City->Report()); return; }
		Move(*Mode, *Wizard, At, 0.0);
	}

	void RunUse(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr;
		AGloamWizard* Wizard = nullptr;
		EGloamHouse Kind = EGloamHouse::Count;
		AGloamCityStreets* City = Ready(World, Mode, Wizard);
		if (!City || !KindFrom(Args, Kind)) { return; }
		if (!City->UseHouse(Kind)) { UE_LOG(LogGloam, Display, TEXT("City: there is no such house here")); }
		UE_LOG(LogGloam, Display, TEXT("City: %s"), *City->Report());
	}

	void RunLamp(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr;
		AGloamWizard* Wizard = nullptr;
		AGloamCityStreets* City = Ready(World, Mode, Wizard);
		FVector At;
		if (!City) { return; }
		if (!City->LampNear(Wizard->GetActorLocation(), At)) { UE_LOG(LogGloam, Display, TEXT("City: no lamps, the state of the region has its own")); return; }
		if (Args.Num() > 0 && Args[0] == TEXT("light")) { City->LightNear(At); return; }
		Move(*Mode, *Wizard, At, 110.0);
	}

	void RunKnock(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr;
		AGloamWizard* Wizard = nullptr;
		AGloamCityStreets* City = Ready(World, Mode, Wizard);
		FVector At;
		if (!City) { return; }
		if (!City->FrontNear(Wizard->GetActorLocation(), At)) { UE_LOG(LogGloam, Display, TEXT("City: no door left to knock at")); return; }
		if (Args.Num() > 0 && Args[0] == TEXT("now")) { City->KnockNear(At); return; }
		Move(*Mode, *Wizard, At, 60.0);
	}

	void RunPane(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr;
		AGloamWizard* Wizard = nullptr;
		AGloamCityStreets* City = Ready(World, Mode, Wizard);
		if (!City) { return; }
		const double Aside = Args.Num() > 0 ? FMath::Clamp(FCString::Atod(*Args[0]), 0.0, 2000.0) : 260.0;
		City->DropPane(Wizard->GetActorLocation() + FVector(Aside, 0.0, 0.0));
	}

	void RunReport(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = nullptr;
		AGloamWizard* Wizard = nullptr;
		if (const AGloamCityStreets* City = Ready(World, Mode, Wizard)) { UE_LOG(LogGloam, Display, TEXT("City: %s"), *City->Report()); }
	}

	FAutoConsoleCommandWithWorldAndArgs Go(TEXT("Gloam.City.Go"), TEXT("Gloam.City.Go [house] [floor]: a floor of Bellglass City, with this house on it"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunGo));
	FAutoConsoleCommandWithWorldAndArgs House(TEXT("Gloam.City.House"), TEXT("Gloam.City.House [house]: into it. Without a name the next one nobody has used"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunHouse));
	FAutoConsoleCommandWithWorldAndArgs Use(TEXT("Gloam.City.Use"), TEXT("Gloam.City.Use [house]: what A does at its thing"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunUse));
	FAutoConsoleCommandWithWorldAndArgs Lamp(TEXT("Gloam.City.Lamp"), TEXT("To the nearest street lamp. 'light' lights it"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunLamp));
	FAutoConsoleCommandWithWorldAndArgs Knock(TEXT("Gloam.City.Knock"), TEXT("To the nearest shut door. 'now' knocks"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunKnock));
	FAutoConsoleCommandWithWorldAndArgs Pane(TEXT("Gloam.City.Pane"), TEXT("Gloam.City.Pane [cm]: a pane falls this far beside the hero"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPane));
	FAutoConsoleCommandWithWorldAndArgs Report(TEXT("Gloam.City.Report"), TEXT("Houses, lamps, squares and the next pane"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunReport));
}

#endif
