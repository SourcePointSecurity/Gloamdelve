#include "World/GloamBorderThings.h"
#include "Rules/GloamAtlas.h"

#include "Gloamdelve.h"
#include "GloamFlowGrid.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHazards.h"
#include "GloamLayout.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamDaily.h"
#include "World/GloamDailyDive.h"
#include "World/GloamFloorParts.h"
#include "World/GloamFloorThings.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamBorders"

namespace GloamBorderThingsLocal
{
	constexpr int32 MostLights = 8;

	GloamBorders::FPlan Now;                            // of the floor that is there; empty between floors
	int32 LentNow = 0;                                  // foes that changed places
	EGloamBiome Forced = EGloamBiome::Count;            // of the console
	bool bForced = false;                               // with Count: no borders at all
}

// ---------------------------------------------------------------- What stands there

void AGloamBorderThings::Fill(AGloamGameMode& InMode, const GloamBorders::FPlan& Plan)
{
	Mode = &InMode;
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(InMode);
	const TArray<GloamBorders::FPiece> Kinds = GloamBorders::Pieces(Plan.Old);
	const FLinearColor Colour = GloamBorders::LightOf(Plan.Old);
	int32 Lights = 0;
	for (int32 Index = 0; Index < Kinds.Num(); ++Index)
	{
		const GloamBorders::FPiece& Kind = Kinds[Index];
		TArray<FTransform> Rows;
		for (const GloamBorders::FSeat& One : Plan.Seats)
		{
			if (One.Piece != Index) { continue; }
			const FVector At = Info.CellToWorld(One.Cell) + One.Off;
			Rows.Add(FTransform(FRotator(0.f, One.Yaw, 0.f), At, FVector(Kind.Scale)));
			++Pieces;
			if (Index == 0 && Lights < GloamBorderThingsLocal::MostLights)
			{
				const FVector Out = -One.Off.GetSafeNormal2D();
				Parts.Add(GloamFloorThings::Light(*this, Base, At + Out * 50.0 + FVector(0.0, 0.0, 205.0), Colour, 15.f, 720.f));
				++Lights;
			}
			if (!Kind.bSolid) { continue; }
			// The numbers of the plan and not the box of the mesh: a stand-in must not close a way.
			const double Yaw = One.Yaw + (Kind.bTurned ? 90.0 : 0.0);
			Parts.Add(GloamFloorThings::Block(*this, Base, At, Kind.Size * 0.5, static_cast<float>(Yaw)));
			// A row of discs along the wall.
			const FVector Along = FRotator(0.0, Yaw, 0.0).RotateVector(FVector::RightVector);
			const int32 Discs = FMath::Clamp(FMath::CeilToInt32(Kind.Size.Y / FMath::Max(Kind.Size.X, 60.0)), 1, 4);
			const double Round = FMath::Min(Kind.Size.X, Kind.Size.Y) * 0.5;
			for (int32 Disc = 0; Disc < Discs; ++Disc)
			{
				const double Off = Discs > 1 ? FMath::Lerp(-0.5, 0.5, double(Disc) / (Discs - 1)) * (Kind.Size.Y - 2.0 * Round) : 0.0;
				Flow.AddDisc(At + Along * Off, static_cast<float>(Round));
			}
		}
		if (Rows.Num() == 0) { continue; }
		FTransform Fix;
		UInstancedStaticMeshComponent* Set = GloamFloorThings::Sheet(*this, Base, Kind.Mesh, Fix, Kind.Skin, Kind.Tint == FLinearColor::White ? nullptr : &Kind.Tint);
		if (!Set) { continue; }
		Parts.Add(Set);
		for (FTransform& Row : Rows) { Row = Fix * Row; }
		Set->AddInstances(Rows, false, true, false);
	}
}

// ---------------------------------------------------------------- Foes

void GloamBorders::LendFoes(const FGloamLayout& Layout, const FGloamFloorInfo& Info, TArray<FGloamFoeSpawn>& Waiting)
{
	using namespace GloamBorderThingsLocal;
	LentNow = LendFoes(Now, Layout, Info, Waiting);
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamBorderThingsLocal
{
	struct FBordersPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartBorders"; }
		virtual int32 Order() const override { return 110; }                  // after whatever puts things of its own on the plan
		virtual void Opens() override { GloamBelow::Open(GloamBelow::EPart::Border); }

		virtual bool Make(AGloamGameMode& Mode) override
		{
			FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			if (bForced && !Info.bBossFloor && !Info.Below.HasOwnPlan() && !FGloamExtrasHand::IsReopening(Mode)) { Info.Below.Border = Forced == Info.Biome ? EGloamBiome::Count : Forced; }
			return false;
		}

		virtual void Shape(AGloamGameMode& Mode) override
		{
			FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
			Now = GloamBorders::PlanFor(Layout, FGloamExtrasHand::Info(Mode));
			LentNow = 0;
			GloamBorders::Apply(Layout, Now);
		}

		virtual void Keep(AGloamGameMode& Mode) override
		{
			// A coil or a mast stands in the middle of its cell, as in AGloamGameMode::MakeRest and in the part of the Salt Stair.
			if (Now.Old != EGloamBiome::DrownedHalls && Now.Old != EGloamBiome::Salt) { return; }
			for (const FIntPoint& Cell : Now.Hazards) { FGloamExtrasHand::Flow(Mode).BlockCell(Cell); }
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			UWorld* World = Mode.GetWorld();
			if (!World || !Now.IsThere()) { return; }
			if (AGloamBorderThings* Things = World->SpawnActor<AGloamBorderThings>()) { Things->Fill(Mode, Now); }
			if (UGloamDailyDive::Has(&Mode, EGloamTwist::NoHazards)) { return; }
			AGloamHazards* Own = nullptr;
			for (TActorIterator<AGloamHazards> It(World); It; ++It) { if (!It->IsActorBeingDestroyed()) { Own = *It; break; } }
			AGloamHazards* Lent = World->SpawnActor<AGloamHazards>();
			if (!Lent) { return; }
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			TArray<FVector> Spots;
			for (const FIntPoint& Cell : Now.Hazards) { Spots.Add(Info.CellToWorld(Cell)); }
			Lent->Home.Append(Now.Home);
			Lent->Fill(&Mode, FGloamExtrasHand::Flow(Mode), Spots, Now.Old);
			if (Own) { Own->Beside = Lent; }
			Hazards = Lent;
		}

		virtual void Ready(AGloamGameMode& Mode) override
		{
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			if (!Now.IsThere() || Info.IsMooring() || FGloamExtrasHand::IsInside(&Mode) || FGloamExtrasHand::IsReopening(Mode)) { return; }
			if (UGloamUi* Ui = UGloamUi::Get(&Mode))
			{
				Ui->Toast(FText::Format(LOCTEXT("Arrive", "{0} and {1} grow into each other here."), GloamRules::BiomeName(Now.Old), GloamRules::BiomeName(Info.Biome)), GloamBorders::LightOf(Now.Old));
			}
		}

		virtual void Leave(AGloamGameMode& Mode) override
		{
			// The game mode clears its own hazards; this one is ours.
			if (AGloamHazards* Lent = Hazards.Get()) { Lent->Destroy(); }
			Hazards.Reset();
			Now = GloamBorders::FPlan();
			LentNow = 0;
		}

	private:
		TWeakObjectPtr<AGloamHazards> Hazards;
	};
	FBordersPart BordersPart;
}

// ---------------------------------------------------------------- Console

namespace GloamBordersConsole
{
	const TCHAR* Words[] = { TEXT("halls"), TEXT("kelp"), TEXT("boiler"), TEXT("reef"), TEXT("star"), TEXT("ink"), TEXT("frost"), TEXT("town"), TEXT("maw"), TEXT("salt"), TEXT("root") };
	static_assert(UE_ARRAY_COUNT(Words) == GloamAtlas::OldRegions, "Preserve console shorthand for the first eleven regions");

	EGloamBiome Named(const TArray<FString>& Args)
	{
		for (int32 Index = 0; Args.Num() > 0 && Index < UE_ARRAY_COUNT(Words); ++Index) { if (Args[0].Equals(Words[Index], ESearchCase::IgnoreCase)) { return static_cast<EGloamBiome>(Index); } }
		for (int32 Index = GloamAtlas::OldRegions; Args.Num() > 0 && Index < GloamCount<EGloamBiome>(); ++Index)
		{
			const EGloamBiome Here = static_cast<EGloamBiome>(Index);
			if (Args[0].Equals(GloamAtlas::Find(Here)->Key, ESearchCase::IgnoreCase)) { return Here; }
		}
		return EGloamBiome::Count;
	}

	bool Settle(const TArray<FString>& Args)
	{
		using namespace GloamBorderThingsLocal;
		const FString First = Args.Num() > 0 ? Args[0].ToLower() : FString();
		if (First == TEXT("off")) { bForced = false; Forced = EGloamBiome::Count; return true; }
		if (First == TEXT("none")) { bForced = true; Forced = EGloamBiome::Count; return true; }
		const EGloamBiome Old = Named(Args);
		if (Old == EGloamBiome::Count) { UE_LOG(LogGloam, Display, TEXT("Choose halls, kelp, boiler, reef, star, ink, frost, town, maw, salt, root or an atlas region such as AshQuay. Use none or off to clear.")); return false; }
		bForced = true;
		Forced = Old;
		return true;
	}

	void Force(const TArray<FString>& Args, UWorld* World)
	{
		if (Settle(Args)) { UE_LOG(LogGloam, Display, TEXT("From the next floor on")); }
	}

	void Go(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		if (!Mode || !Game || (!Game->GetHero() && !Game->CreateHero(TEXT("Lamplighter"), true)) || !Settle(Args)) { return; }
		int32 Floor = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : FMath::Max(6, Mode->GetFloorInfo().Floor);
		if (Floor % GloamConst::BossEvery == 0) { ++Floor; }
		FGloamExtrasHand::Load(*Mode, FMath::Max(1, Floor));
	}

	bool Move(AGloamGameMode* Mode, const FVector& At)
	{
		AGloamWizard* Hero = AGloamWizard::Find(Mode);
		FVector Spot;
		if (!Hero || !Mode->IsFloorReady() || !FGloamExtrasHand::Flow(*Mode).FindFreeNear(At, 45.f, Spot)) { return false; }
		Spot.Z = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		return Hero->TeleportTo(Spot, Hero->GetActorRotation(), false, true);
	}

	void Room(const TArray<FString>& Args, UWorld* World)
	{
		using namespace GloamBorderThingsLocal;
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode || !Now.IsThere()) { UE_LOG(LogGloam, Display, TEXT("No border on this floor")); return; }
		const int32 Which = Now.Rooms[FMath::Clamp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0, 0, Now.Rooms.Num() - 1)];
		const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Mode);
		if (Layout.Rooms.IsValidIndex(Which)) { Move(Mode, Mode->GetFloorInfo().CellToWorld(Layout.Rooms[Which].Centre)); }
	}

	void Hazard(const TArray<FString>& Args, UWorld* World)
	{
		using namespace GloamBorderThingsLocal;
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode || Now.Hazards.Num() == 0) { UE_LOG(LogGloam, Display, TEXT("No lent hazard on this floor")); return; }
		Move(Mode, Mode->GetFloorInfo().CellToWorld(Now.Hazards[0]) - FVector(230.0, 230.0, 0.0));
	}

	void Report(const TArray<FString>& Args, UWorld* World)
	{
		using namespace GloamBorderThingsLocal;
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		if (!Now.IsThere()) { UE_LOG(LogGloam, Display, TEXT("BORDER none on floor %d, seed %d"), Info.Floor, Info.Seed); return; }
		FString Foes;
		for (const EGloamFoeKind Kind : Now.Foes) { Foes += TEXT(" ") + GloamRules::Foe(Kind).Name.ToString() + TEXT(","); }
		const AGloamBorderThings* Things = GloamFindOne<AGloamBorderThings>(Mode);
		UE_LOG(LogGloam, Display, TEXT("BORDER floor %d, seed %d: %s in %s, pattern %s, %d rooms, %d pieces, %d hazards; lent:%s %d foes changed places"), Info.Floor, Info.Seed,
			*GloamRules::BiomeName(Now.Old).ToString(), *GloamRules::BiomeName(Info.Biome).ToString(), GloamBorders::PatternName(Now.Pattern), Now.Rooms.Num(), Things ? Things->NumPieces() : 0, Now.Hazards.Num(), *Foes, LentNow);
	}

	FAutoConsoleCommandWithWorldAndArgs ForceCommand(TEXT("Gloam.Borders.Force"), TEXT("Which region grows into every floor from the next on: Gloam.Borders.Force <region>|none|off"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Force));
	FAutoConsoleCommandWithWorldAndArgs GoCommand(TEXT("Gloam.Borders.Go"), TEXT("A floor into which this region grows: Gloam.Borders.Go <region> [floor]. Gloam.Biome says which region it grows into"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Go));
	FAutoConsoleCommandWithWorldAndArgs RoomCommand(TEXT("Gloam.Borders.Room"), TEXT("To a room of the old region: Gloam.Borders.Room [number]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Room));
	FAutoConsoleCommandWithWorldAndArgs HazardCommand(TEXT("Gloam.Borders.Hazard"), TEXT("Beside the first hazard the old region has lent"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Hazard));
	FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Borders.Report"), TEXT("What the border of this floor is made of"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Report));
}

#undef LOCTEXT_NAMESPACE
