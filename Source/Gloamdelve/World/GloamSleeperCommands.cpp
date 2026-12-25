// Console commands for The Sleeper: straight to every part and every thing of it, without a hand on the pad.
#include "World/GloamSleeperBody.h"

#include "Gloamdelve.h"
#include "GloamFlowGrid.h"
#include "GloamGameMode.h"
#include "GloamLayout.h"
#include "GloamRegions.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace GloamSleeperCommandsLocal
{
	using GloamSleeper::EPart;
	using GloamSleeper::EPiece;

	const TCHAR* const PieceNames[] = { TEXT("gate"), TEXT("curtain"), TEXT("arch"), TEXT("stairs"), TEXT("cart"), TEXT("tower"), TEXT("pearls"), TEXT("knot"), TEXT("pods"), TEXT("eye") };
	static_assert(UE_ARRAY_COUNT(PieceNames) == static_cast<int32>(EPiece::Count), "One name for each piece");

	struct FPlace
	{
		AGloamGameMode* Mode = nullptr;
		AGloamWizard* Hero = nullptr;
		AGloamSleeperBody* Body = nullptr;
		bool IsValid() const { return Mode && Hero && Body; }
	};

	FPlace Here(UWorld* World)
	{
		FPlace Out;
		Out.Mode = AGloamGameMode::Get(World);
		Out.Hero = AGloamWizard::Find(World);
		Out.Body = Out.Mode && Out.Mode->IsFloorReady() ? AGloamSleeperBody::Find(World) : nullptr;
		if (!Out.IsValid()) { UE_LOG(LogGloam, Display, TEXT("Not in The Sleeper, or on the floor of a boss. Gloam.Sleeper.Go [floor] goes there")); }
		return Out;
	}

	// On the side of the camera, where the hero hides nothing.
	bool Move(const FPlace& Place, const FVector& At, double Aside)
	{
		FVector Spot;
		if (!FGloamExtrasHand::Flow(*Place.Mode).FindFreeNear(At + FVector(-Aside, -Aside, 0.0), 45.f, Spot)) { return false; }
		Spot.Z = Place.Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		const FVector Look = (At - Spot).GetSafeNormal2D();
		return Place.Hero->TeleportTo(Spot, Look.IsZero() ? Place.Hero->GetActorRotation() : FRotator(0.0, Look.Rotation().Yaw, 0.0), false, true);
	}

	void RunGo(const TArray<FString>& Args, UWorld* World)
	{
		if (GEngine) { GEngine->Exec(World, *FString::Printf(TEXT("Gloam.Regions.Go sleeper %d"), Args.Num() > 0 ? FCString::Atoi(*Args[0]) : GloamRegions::From)); }
	}

	void RunPart(const TArray<FString>& Args, UWorld* World)
	{
		const FPlace Place = Here(World);
		if (!Place.IsValid()) { return; }
		const GloamSleeper::FPlan& Plan = GloamSleeper::Now();
		const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Place.Mode);
		for (int32 Index = 0; Index < static_cast<int32>(EPart::Count); ++Index)
		{
			const EPart Part = static_cast<EPart>(Index);
			if (Args.Num() < 1 || !Args[0].Equals(GloamSleeper::PartName(Part), ESearchCase::IgnoreCase)) { continue; }
			// The largest room of it shows most.
			int32 Best = INDEX_NONE;
			for (int32 Room = 0; Room < Plan.Rooms.Num() && Room < Layout.Rooms.Num(); ++Room)
			{
				if (Plan.Rooms[Room] == Part && !Layout.Rooms[Room].bHub && (Best == INDEX_NONE || Layout.Rooms[Room].Cells.Num() > Layout.Rooms[Best].Cells.Num())) { Best = Room; }
			}
			if (Best == INDEX_NONE) { UE_LOG(LogGloam, Display, TEXT("This floor has no %s"), GloamSleeper::PartName(Part)); return; }
			Move(Place, Place.Mode->GetFloorInfo().CellToWorld(Layout.Rooms[Best].Centre), 120.0);
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Sleeper.Part throat|ribs|belly|gills"));
	}

	void RunPiece(const TArray<FString>& Args, UWorld* World)
	{
		const FPlace Place = Here(World);
		if (!Place.IsValid()) { return; }
		for (int32 Index = 0; Index < static_cast<int32>(EPiece::Count); ++Index)
		{
			if (Args.Num() < 1 || !Args[0].Equals(PieceNames[Index], ESearchCase::IgnoreCase)) { continue; }
			FVector At;
			if (Place.Body->FindPiece(static_cast<EPiece>(Index), Place.Hero->GetActorLocation(), At)) { Move(Place, At, 40.0); }
			else { UE_LOG(LogGloam, Display, TEXT("This floor has no %s"), PieceNames[Index]); }
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Sleeper.Piece gate|curtain|arch|stairs|cart|tower|pearls|knot|pods|eye"));
	}

	void RunNoise(const TArray<FString>& Args, UWorld* World)
	{
		const FPlace Place = Here(World);
		if (Place.IsValid()) { Place.Body->SetNoise(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 80.f); }
	}

	void RunTurn(const TArray<FString>& Args, UWorld* World)
	{
		const FPlace Place = Here(World);
		if (Place.IsValid()) { Place.Body->TurnNow(); }
	}

	void RunSpring(const TArray<FString>& Args, UWorld* World)
	{
		const FPlace Place = Here(World);
		FVector At;
		if (!Place.IsValid()) { return; }
		if (!Place.Body->FindSpring(Place.Hero->GetActorLocation(), At)) { UE_LOG(LogGloam, Display, TEXT("This floor has no warm spring")); return; }
		const bool bInside = Args.Num() > 0 && Args[0].Equals(TEXT("in"), ESearchCase::IgnoreCase);
		Move(Place, At, bInside ? 20.0 : 190.0);
		if (!bInside) { Place.Body->SetSpringOff(At); }
	}

	void RunSlit(const TArray<FString>& Args, UWorld* World)
	{
		const FPlace Place = Here(World);
		FVector At;
		if (!Place.IsValid()) { return; }
		if (Place.Body->FindSlit(Place.Hero->GetActorLocation(), At)) { Move(Place, At, 200.0); }
		else { UE_LOG(LogGloam, Display, TEXT("This floor has no gill slit")); }
	}

	// Goes to the eye or the nearest knot; strokes or strikes it when asked.
	void RunEye(const TArray<FString>& Args, UWorld* World)
	{
		const FPlace Place = Here(World);
		FVector At;
		if (!Place.IsValid()) { return; }
		const bool bKnot = Args.Num() > 0 && Args.Last().Equals(TEXT("knot"), ESearchCase::IgnoreCase);
		if (!Place.Body->FindPiece(bKnot ? EPiece::Knot : EPiece::Eye, Place.Hero->GetActorLocation(), At) && !Place.Body->FindPiece(EPiece::Count, Place.Hero->GetActorLocation(), At))
		{
			UE_LOG(LogGloam, Display, TEXT("Nothing to stroke on this floor"));
			return;
		}
		if (FVector::Dist2D(At, Place.Hero->GetActorLocation()) > 300.0) { Move(Place, At, 0.0); }
		if (Args.Num() > 0 && Args[0].Equals(TEXT("stroke"), ESearchCase::IgnoreCase)) { Place.Body->Stroke(At); }
		if (Args.Num() > 0 && Args[0].Equals(TEXT("strike"), ESearchCase::IgnoreCase)) { Place.Mode->SmashCircle(At, 160.f, Place.Hero); }
	}

	// As if the whole floor had been walked in silence: to the hatch.
	void RunSlept(const TArray<FString>& Args, UWorld* World)
	{
		const FPlace Place = Here(World);
		if (!Place.IsValid()) { return; }
		FGloamFloorInfo& Info = FGloamExtrasHand::Info(*Place.Mode);
		for (bool& bSeen : Info.Seen) { bSeen = true; }
		Move(Place, Info.CellToWorld(Info.Exit), 150.0);
	}

	void RunReport(const TArray<FString>& Args, UWorld* World)
	{
		const FPlace Place = Here(World);
		if (Place.IsValid()) { UE_LOG(LogGloam, Display, TEXT("The Sleeper: %s"), *Place.Body->Report()); }
	}

	FAutoConsoleCommandWithWorldAndArgs GoCommand(TEXT("Gloam.Sleeper.Go"), TEXT("A floor of The Sleeper: Gloam.Sleeper.Go [floor]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunGo));
	FAutoConsoleCommandWithWorldAndArgs PartCommand(TEXT("Gloam.Sleeper.Part"), TEXT("To the largest room of throat, ribs, belly or gills"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPart));
	FAutoConsoleCommandWithWorldAndArgs PieceCommand(TEXT("Gloam.Sleeper.Piece"), TEXT("To the nearest gate, curtain, arch, stairs, cart, tower, pearls, knot, pods or eye"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPiece));
	FAutoConsoleCommandWithWorldAndArgs NoiseCommand(TEXT("Gloam.Sleeper.Noise"), TEXT("Sets the noise bar, 0 to 100: Gloam.Sleeper.Noise 80"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunNoise));
	FAutoConsoleCommandWithWorldAndArgs TurnCommand(TEXT("Gloam.Sleeper.Turn"), TEXT("It turns over now"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunTurn));
	FAutoConsoleCommandWithWorldAndArgs SpringCommand(TEXT("Gloam.Sleeper.Spring"), TEXT("To the nearest warm spring, and sets it off. With 'in': only steps into it"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSpring));
	FAutoConsoleCommandWithWorldAndArgs SlitCommand(TEXT("Gloam.Sleeper.Slit"), TEXT("To the nearest gill slit"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSlit));
	FAutoConsoleCommandWithWorldAndArgs EyeCommand(TEXT("Gloam.Sleeper.Eye"), TEXT("To the sleeping eye: Gloam.Sleeper.Eye [stroke|strike] [knot]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunEye));
	FAutoConsoleCommandWithWorldAndArgs SleptCommand(TEXT("Gloam.Sleeper.Slept"), TEXT("To the hatch with the whole floor seen: the gift for whoever has not woken it"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSlept));
	FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Sleeper.Report"), TEXT("Parts, pieces, noise and turns of this floor"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunReport));
}

#endif
