// Developer shortcuts for all regions, the vigil and the special rooms of Bellglass Town and the Sleeper.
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
#include "Rules/GloamAtlas.h"
#include "Rules/GloamParts.h"
#include "World/GloamVigils.h"
#include "World/GloamWaystations.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

#include "GloamFloorBuilder.h"
#include "GloamHeights.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"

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
	static bool Move(AGloamGameMode* Mode, const FVector& At, double Aside, bool bSideView = false)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(Mode);
		if (!Wizard || !Mode->bReady) { return false; }
		FVector Spot;
		// A tool sits at a wall. Approach from the side where possible, so it
		// stays visible next to even a tall hero in the inspection frame.
		if (!bSideView || !Mode->Flow.FindFreeNear(At + FVector(-Aside, Aside, 0.0), 45.f, Spot) ||
			FVector::DistSquared2D(Spot, At) > FMath::Square(158.0))
		{
			if (!Mode->Flow.FindFreeNear(At + FVector(-Aside, -Aside, 0.0), 45.f, Spot)) { return false; }
		}
		Spot = GloamHeights::OnFloor(Spot, Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0);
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
			if (Args.Num() > 1 && Args[1] == TEXT("0")) { Mode->ForcedSeed = 0; }
			Mode->StartLoad(FMath::Max(1, Mode->Info.Floor));
			return;
		}
		int32 Region = Where == TEXT("sleeper") ? GloamIndex(EGloamBiome::Maw) : INDEX_NONE;
		FString IDs;
		for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index)
		{
			const FString ID = StaticEnum<EGloamBiome>()->GetNameStringByValue(Index);
			if (ID.Equals(Where, ESearchCase::IgnoreCase)) { Region = Index; break; }
			IDs += TEXT(" ") + ID;
		}
		if (Region == INDEX_NONE)
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Regions.Go <region> [floor], or Gloam.Regions.Go off. Regions:%s"), *IDs);
			return;
		}
		if (Args.Num() > 2)
		{
			const UGloamGameInstance* Game = UGloamGameInstance::Get(World);
			const int32 Specified = FCString::Atoi(*Args[2]);
			if (!Game || !Game->IsTemporary() || Game->IsLent() || FString::FromInt(Specified) != Args[2])
			{
				UE_LOG(LogGloam, Error, TEXT("Atlas replay needs a temporary hero and a signed floor seed."));
				return;
			}
			Mode->ForcedSeed = Specified;
		}
		Mode->ForcedSet = INDEX_NONE;
		Mode->ForcedBiome = Region;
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

	static void RunVigil(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Game || !Game->IsTemporary() || Game->IsLent() || !Mode || !Mode->bReady)
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Regions.Vigil requires a temporary hero on a ready campaign floor."));
			return;
		}
		const AGloamVigil* Vigil = GloamFindOne<AGloamVigil>(World);
		if (!Vigil)
		{
			UE_LOG(LogGloam, Display, TEXT("There is no vigil on floor %d. Try another third floor in an atlas region."), Mode->Info.Floor);
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("Vigil visit %s, held %.2f seconds, %d waves"),
			Move(Mode, Vigil->CentrePoint(), 52.0) ? TEXT("ready") : TEXT("blocked"), Vigil->HeldFor(), Vigil->WavesRaised());
	}

	// Locate a real rolled station. The tour still has to press the normal
	// interaction key. No scripted prize, actor creation or state changes.
	static void RunStation(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Game || !Game->IsTemporary() || Game->IsLent() || !Mode || !Mode->bReady)
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Regions.Station requires a temporary hero on a ready campaign floor."));
			return;
		}
		for (const auto& Weak : Mode->Usables)
		{
			AGloamUsable* Body = Weak.Get();
			if (!Body) { continue; }
			const auto* Tool = GloamWaystations::Find(Body->GetKind());
			if (!Tool) { continue; }
			const bool bLook = !Args.IsEmpty() && Args[0].Equals(TEXT("inspect"), ESearchCase::IgnoreCase);
			const bool bNear = bLook || Move(Mode, Body->GetActorLocation(), 101.0, true);
			UGloamAssets* Assets = UGloamAssets::Get(World);
			const FGloamMesh Asset = Assets ? Assets->Find(Tool->Mesh) : FGloamMesh();
			UE_LOG(LogGloam, Display, TEXT("Station floor %d seed %d %s %s %s %s"), Mode->Info.Floor, Mode->Info.Seed,
				*Tool->Mesh.ToString(), Asset.Mesh && !Asset.bStandIn ? TEXT("loaded") : TEXT("missing"),
				bLook ? TEXT("inspect") : bNear ? TEXT("near") : TEXT("blocked"), Body->CanUse() ? TEXT("ready") : TEXT("spent"));
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("Station floor %d seed %d absent"), Mode->Info.Floor, Mode->Info.Seed);
	}

	// A successful asset load alone cannot tell us whether the arrival room
	// contains its sculpture. Log actual instance positions and screen height
	// so the review can flag cropped or distant pieces for visual inspection.
	static void ReportFraming(const AGloamGameMode& Mode, UStaticMesh* Mesh)
	{
		APlayerController* Viewer = Mode.GetWorld()->GetFirstPlayerController();
		if (!Viewer || !Mode.Builder || !Mesh) { return; }
		int32 Width = 0;
		int32 Height = 0;
		Viewer->GetViewportSize(Width, Height);
		if (Width <= 0 || Height <= 0) { return; }
		TInlineComponentArray<UInstancedStaticMeshComponent*> Sets;
		Mode.Builder->GetComponents(Sets);
		int32 Total = 0;
		int32 InFrame = 0;
		FVector2D Best(-1.0, -1.0);
		double Pixels = 0.0;
		const FBox Box = Mesh->GetBoundingBox();
		for (UInstancedStaticMeshComponent* Sheet : Sets)
		{
			if (!Sheet || Sheet->GetStaticMesh() != Mesh || !Sheet->IsVisible()) { continue; }
			Total += Sheet->GetInstanceCount();
			for (int32 I = 0; I < Sheet->GetInstanceCount(); ++I)
			{
				FTransform Pose;
				if (!Sheet->GetInstanceTransform(I, Pose, true)) { continue; }
				FVector Top = Box.GetCenter();
				FVector Foot = Top;
				Top.Z = Box.Max.Z;
				Foot.Z = Box.Min.Z;
				FVector2D A, B;
				if (!Viewer->ProjectWorldLocationToScreen(Pose.TransformPosition(Top), A) ||
					!Viewer->ProjectWorldLocationToScreen(Pose.TransformPosition(Foot), B)) { continue; }
				const FVector2D Centre = (A + B) * .5;
				if (Centre.X <= .04 * Width || Centre.X >= .96 * Width || Centre.Y <= .04 * Height || Centre.Y >= .96 * Height) { continue; }
				++InFrame;
				if (FMath::Abs(A.Y - B.Y) > Pixels) { Best = Centre; Pixels = FMath::Abs(A.Y - B.Y); }
			}
		}
		UE_LOG(LogGloam, Display, TEXT("Atlas framing %s placed %d projected %d centre %.0f %.0f height %.0f of %d"),
			*Mesh->GetName(), Total, InFrame, Best.X, Best.Y, Pixels, Height);
	}

	static void RunReport(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		const bool bVerify = Args.Num() >= 2;
		const FString Here = StaticEnum<EGloamBiome>()->GetNameStringByValue(GloamIndex(Mode->Info.Biome));
		if (bVerify && (!Mode->bReady || !Here.Equals(Args[0], ESearchCase::IgnoreCase) || Mode->Info.Floor != FCString::Atoi(*Args[1])))
		{
			UE_LOG(LogGloam, Error, TEXT("Atlas mismatch, expected %s floor %s, reached %s floor %d, ready %d"),
				*Args[0], *Args[1], *Here, Mode->Info.Floor, Mode->bReady ? 1 : 0);
			return;
		}
		const AGloamRegionHazards* Hazards = AGloamRegionHazards::Find(World);
		const AGloamRegionRooms* Rooms = AGloamRegionRooms::Find(World);
		const UGloamRegionAir* Air = UGloamRegionAir::Get(World);
		UE_LOG(LogGloam, Display, TEXT("Regions: floor %d, %s, shape %s. Hazards: %s. Rooms:%s. Breath %.2f"), Mode->Info.Floor, *GloamRules::BiomeName(Mode->Info.Biome).ToString(),
			GloamShapes4::ShapeName(Mode->Layout.Shape), Hazards ? *Hazards->Report() : TEXT("none"), Rooms ? *Rooms->Report() : TEXT(" none"), Air ? Air->BreathNow() : 0.f);
		// Meshes that are missing are drawn as plain shapes, so say which.
		static const TCHAR* const Names[] = { TEXT("SM_HazardTram"), TEXT("SM_HazardTramRail"), TEXT("SM_HazardLeak"), TEXT("SM_HazardLeakJet"), TEXT("SM_HazardGulp"), TEXT("SM_HazardSour"),
			TEXT("SM_Carousel"), TEXT("SM_ClockTower"), TEXT("SM_PostTube"), TEXT("SM_Bandstand"), TEXT("SM_SleeperHeart"), TEXT("SM_NerveHarp"), TEXT("SM_SwallowedFerry"), TEXT("SM_DreamPool") };
		UGloamAssets* Assets = UGloamAssets::Get(World);
		int32 Missing = 0;
		if (GloamAtlas::IsDeep(Mode->Info.Biome))
		{
			const FName Key = GloamAtlas::Landmark(Mode->Info.Biome);
			const FGloamMesh Found = Assets ? Assets->Find(Key) : FGloamMesh();
			const FName Sconce = GloamAtlas::Sconce(Mode->Info.Biome);
			const FGloamMesh Lamp = Assets ? Assets->Find(Sconce) : FGloamMesh();
			UE_LOG(LogGloam, Display, TEXT("Atlas lamp %s %s"), *Sconce.ToString(), Lamp.Mesh && !Lamp.bStandIn ? TEXT("loaded") : TEXT("missing"));
			Missing += Found.Mesh && !Found.bStandIn ? 0 : 1;
			Missing += Lamp.Mesh && !Lamp.bStandIn ? 0 : 1;
			if (!Found.bStandIn) { ReportFraming(*Mode, Found.Mesh); }
			if (!Lamp.bStandIn) { ReportFraming(*Mode, Lamp.Mesh); }
			const AGloamVigil* Vigil = GloamFindOne<AGloamVigil>(World);
			UE_LOG(LogGloam, Display, TEXT("Atlas seed %d, %s %s, vigil %s, held %.2f seconds, %d waves"), Mode->Info.Seed,
				*Key.ToString(), Found.Mesh && !Found.bStandIn ? TEXT("loaded") : TEXT("missing"),
				!Vigil ? TEXT("absent") : Vigil->WasLit() ? TEXT("lit") : TEXT("waiting"),
				Vigil ? Vigil->HeldFor() : 0.f, Vigil ? Vigil->WavesRaised() : 0);
			if (Vigil)
			{
				const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
				const int32 Stock = Hero ? GloamParts::Have(Hero->Data(), GloamParts::OfRegion(Mode->Info.Biome)) : -1;
				UE_LOG(LogGloam, Display, TEXT("Atlas vigil %s floor %d path %d lit %d held %.2f gold %.2f waves %d stock %d"),
					*Key.ToString(), Mode->Info.Floor, Vigil->PathId(), Vigil->WasLit() ? 1 : 0,
					Vigil->HeldFor(), Vigil->EarnedTime(), Vigil->WavesRaised(), Stock);
			}
		}
		for (const TCHAR* const Name : Names)
		{
			const FGloamMesh Found = Assets ? Assets->Find(FName(Name)) : FGloamMesh();
			if (!Found.Mesh || Found.bStandIn) { ++Missing; UE_LOG(LogGloam, Display, TEXT("  %s is missing"), Name); }
		}
		if (!bVerify) { return; }
		if (Missing > 0)
		{
			UE_LOG(LogGloam, Error, TEXT("Atlas mismatch, %s floor %d has %d missing meshes"), *Here, Mode->Info.Floor, Missing);
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("Atlas checked %s floor %d seed %d"), *Here, Mode->Info.Floor, Mode->Info.Seed);
	}
};

namespace GloamRegionConsole
{
	FAutoConsoleCommandWithWorldAndArgs GoCommand(TEXT("Gloam.Regions.Go"), TEXT("Gloam.Regions.Go <region> [floor] [seed for temporary hero]. Use off to return to the campaign path, off 0 to clear the seed too."),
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
	FAutoConsoleCommandWithWorldAndArgs VigilCommand(TEXT("Gloam.Regions.Vigil"), TEXT("Moves a temporary hero to this floor's vigil, if present. Use the normal interaction to light it."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamRegionCommands::RunVigil));
	FAutoConsoleCommandWithWorldAndArgs StationCommand(TEXT("Gloam.Regions.Station"), TEXT("Find the rolled tool of this floor with a temporary hero. Add inspect to check it without moving."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamRegionCommands::RunStation));
	FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Regions.Report"), TEXT("The region, special rooms, landmark and optional vigil on this floor."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamRegionCommands::RunReport));
}

#endif
