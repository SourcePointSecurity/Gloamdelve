// Console commands for Bellglass Town and The Sleeper: straight to each region, room and hazard, without a hand on the pad.
#include "GloamRegions.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamLayout.h"
#include "GloamLayoutShapes4.h"
#include "GloamRegionHazards.h"
#include "GloamRegionRooms.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

struct FGloamRegionCommands
{
	static AGloamGameMode* ModeWithHero(UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		if (!Mode || !Game) { return nullptr; }
		if (!Game->GetHero() && !Game->CreateHero(TEXT("Lamplighter"), true)) { return nullptr; }
		return Mode;
	}

	// Beside a place, on the side of the camera, where the hero hides nothing.
	static bool Move(AGloamGameMode* Mode, const FVector& At, double Aside)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(Mode);
		if (!Wizard || !Mode->bReady) { return false; }
		FVector Spot;
		if (!Mode->Flow.FindFreeNear(At + FVector(-Aside, -Aside, 0.0), 45.f, Spot)) { return false; }
		Spot.Z = Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		const FVector Look = (At - Spot).GetSafeNormal2D();
		return Wizard->TeleportTo(Spot, Look.IsZero() ? Wizard->GetActorRotation() : FRotator(0.0, Look.Rotation().Yaw, 0.0), false, true);
	}

	static int32 FloorFrom(const TArray<FString>& Args, int32 Index, int32 Fallback)
	{
		int32 Floor = Args.Num() > Index ? FCString::Atoi(*Args[Index]) : Fallback;
		if (Floor < 1) { Floor = GloamRegions::From; }
		return Floor % GloamConst::BossEvery == 0 ? Floor + 1 : Floor;       // a boss has a floor of its own
	}

	static void RunGo(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		const FString Where = Args.Num() > 0 ? Args[0].ToLower() : FString();
		if (Where == TEXT("off"))
		{
			Mode->ForcedBiome = Mode->ForcedSet = INDEX_NONE;
			Mode->StartLoad(FMath::Max(1, Mode->Info.Floor));
			return;
		}
		if (Where != TEXT("town") && Where != TEXT("sleeper") && Where != TEXT("salt") && Where != TEXT("rootwell"))
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Regions.Go town|sleeper|salt|rootwell [floor], or Gloam.Regions.Go off"));
			return;
		}
		Mode->ForcedSet = INDEX_NONE;
		Mode->ForcedBiome = GloamIndex(Where == TEXT("town") ? EGloamBiome::Town : Where == TEXT("salt") ? EGloamBiome::Salt : Where == TEXT("rootwell") ? EGloamBiome::Rootwell : EGloamBiome::Maw);
		Mode->StartLoad(FloorFrom(Args, 1, GloamRegions::From));
	}

	static void RunRoom(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		FString Names;
		for (int32 Index = static_cast<int32>(EGloamRoomSet::Carousel); Index <= static_cast<int32>(EGloamRoomSet::DreamPool); ++Index)
		{
			const EGloamRoomSet Set = static_cast<EGloamRoomSet>(Index);
			const FString Name = GloamLayouts::SetName(Set);
			Names += TEXT(" ") + Name;
			if (Args.Num() < 1 || !Name.Equals(Args[0], ESearchCase::IgnoreCase)) { continue; }
			Mode->ForcedSet = Index;
			Mode->ForcedBiome = GloamIndex(GloamLayouts::LivesIn(Set, EGloamBiome::Town) ? EGloamBiome::Town : EGloamBiome::Maw);
			Mode->StartLoad(FloorFrom(Args, 1, Mode->Info.Floor));
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Regions.Room <name> [floor], one of:%s. Gloam.Regions.Go off ends it"), *Names);
	}

	static void RunHazard(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamRegionHazards* Hazards = AGloamRegionHazards::Find(World);
		const AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Mode || !Mode->bReady || !Wizard) { return; }
		for (int32 Index = 0; Index < static_cast<int32>(EGloamRegionHazard::Count); ++Index)
		{
			const EGloamRegionHazard Kind = static_cast<EGloamRegionHazard>(Index);
			if (Args.Num() < 1 || !Args[0].Equals(GloamRegions::HazardName(Kind), ESearchCase::IgnoreCase)) { continue; }
			FVector At;
			if (!Hazards || !Hazards->FindNear(Kind, Wizard->GetActorLocation(), At)) { UE_LOG(LogGloam, Display, TEXT("There is no %s on this floor"), GloamRegions::HazardName(Kind)); return; }
			Move(Mode, At, 190.0);
			Hazards->SetOff(At);
			return;
		}
		FString Names;
		for (int32 Index = 0; Index < static_cast<int32>(EGloamRegionHazard::Count); ++Index) { Names += FString(TEXT(" ")) + GloamRegions::HazardName(static_cast<EGloamRegionHazard>(Index)); }
		UE_LOG(LogGloam, Display, TEXT("Gloam.Regions.Hazard <name>: go there and set it off. One of:%s"), *Names);
	}

	// Without a word: to the thing of the room that was asked for, else to the first of these rooms. With "now" it is used as well.
	static void RunUse(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamRegionRooms* Rooms = AGloamRegionRooms::Find(World);
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		FVector At;
		if (!Mode || !Mode->bReady || !Wizard) { return; }
		// Two of these rooms may stand on one floor: the one that Gloam.Regions.Room asked for comes first.
		static_assert(static_cast<int32>(EGloamRoomSet::DreamPool) - static_cast<int32>(EGloamRoomSet::Carousel) == static_cast<int32>(EGloamRegionWork::DreamPool), "rooms and their works stand in the same order");
		const int32 Asked = Mode->ForcedSet - static_cast<int32>(EGloamRoomSet::Carousel);
		const bool bAsked = Rooms && Asked >= 0 && Asked < static_cast<int32>(EGloamRegionWork::Count) && Rooms->FindWork(static_cast<EGloamRegionWork>(Asked), At);
		if (!Rooms || (!bAsked && !Rooms->FindWork(EGloamRegionWork::Count, At))) { UE_LOG(LogGloam, Display, TEXT("No room of these two regions is on this floor")); return; }
		const bool bNow = Args.Num() > 0 && Args[0].Equals(TEXT("now"), ESearchCase::IgnoreCase);
		if (!bNow || FVector::Dist2D(At, Wizard->GetActorLocation()) > 500.0) { Move(Mode, At, 30.0); }
		if (bNow) { Rooms->UseFirst(Wizard); }
		UE_LOG(LogGloam, Display, TEXT("Rooms:%s"), *Rooms->Report());
	}

	static void RunBreath(const TArray<FString>& Args, UWorld* World)
	{
		if (UGloamRegionAir* Air = UGloamRegionAir::Get(World)) { Air->BreatheNow(); }
	}

	// Which regions a hero meets from one floor to another.
	static void RunWhere(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { UE_LOG(LogGloam, Display, TEXT("Gloam.Regions.Where [floor]: needs a hero")); return; }
		const int32 First = FMath::Clamp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : GloamRegions::From, 1, 1000);
		for (int32 Floor = First; Floor < First + 50; Floor += GloamConst::BossEvery)
		{
			UE_LOG(LogGloam, Display, TEXT("Floor %d: %s"), Floor, *GloamRules::BiomeName(GloamRegions::BiomeNow(Hero->Data(), Floor)).ToString());
		}
	}

	static void RunReport(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		const AGloamRegionHazards* Hazards = AGloamRegionHazards::Find(World);
		const AGloamRegionRooms* Rooms = AGloamRegionRooms::Find(World);
		const UGloamRegionAir* Air = UGloamRegionAir::Get(World);
		UE_LOG(LogGloam, Display, TEXT("Regions: floor %d, %s, shape %s. Hazards: %s. Rooms:%s. Breath %.2f"), Mode->Info.Floor, *GloamRules::BiomeName(Mode->Info.Biome).ToString(),
			GloamShapes4::ShapeName(Mode->Layout.Shape), Hazards ? *Hazards->Report() : TEXT("none"), Rooms ? *Rooms->Report() : TEXT(" none"), Air ? Air->BreathNow() : 0.f);
		// Meshes that are missing are drawn as plain shapes, so say which.
		static const TCHAR* const Names[] = { TEXT("SM_HazardTram"), TEXT("SM_HazardTramRail"), TEXT("SM_HazardLeak"), TEXT("SM_HazardLeakJet"), TEXT("SM_HazardGulp"), TEXT("SM_HazardSour"),
			TEXT("SM_Carousel"), TEXT("SM_ClockTower"), TEXT("SM_PostTube"), TEXT("SM_Bandstand"), TEXT("SM_SleeperHeart"), TEXT("SM_NerveHarp"), TEXT("SM_SwallowedFerry"), TEXT("SM_DreamPool") };
		UGloamAssets* Assets = UGloamAssets::Get(World);
		for (const TCHAR* const Name : Names)
		{
			const FGloamMesh Found = Assets ? Assets->Find(FName(Name)) : FGloamMesh();
			if (!Found.Mesh || Found.bStandIn) { UE_LOG(LogGloam, Display, TEXT("  %s is missing"), Name); }
		}
	}
};

namespace GloamRegionConsole
{
	FAutoConsoleCommandWithWorldAndArgs GoCommand(TEXT("Gloam.Regions.Go"), TEXT("Straight to a region: Gloam.Regions.Go town|sleeper [floor]; off goes back to the hero's own way"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamRegionCommands::RunGo));
	FAutoConsoleCommandWithWorldAndArgs RoomCommand(TEXT("Gloam.Regions.Room"), TEXT("A floor with one of the eight rooms near its start: Gloam.Regions.Room <name> [floor]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamRegionCommands::RunRoom));
	FAutoConsoleCommandWithWorldAndArgs HazardCommand(TEXT("Gloam.Regions.Hazard"), TEXT("Go to the nearest hazard of a kind and set it off: tram, leak, gulp or sour"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamRegionCommands::RunHazard));
	FAutoConsoleCommandWithWorldAndArgs UseCommand(TEXT("Gloam.Regions.Use"), TEXT("Go to the thing of the first of these rooms; Gloam.Regions.Use now uses it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamRegionCommands::RunUse));
	FAutoConsoleCommandWithWorldAndArgs BreathCommand(TEXT("Gloam.Regions.Breath"), TEXT("The Sleeper breathes a second from now: in, the next time out"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamRegionCommands::RunBreath));
	FAutoConsoleCommandWithWorldAndArgs WhereCommand(TEXT("Gloam.Regions.Where"), TEXT("The regions of this hero for fifty floors: Gloam.Regions.Where [floor]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamRegionCommands::RunWhere));
	FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Regions.Report"), TEXT("What the two regions have put on this floor, and which of their meshes are missing"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamRegionCommands::RunReport));
}

#endif
