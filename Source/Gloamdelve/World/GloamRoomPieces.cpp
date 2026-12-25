#include "GloamRoomPieces.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamDebris.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamGround.h"
#include "GloamHero.h"
#include "GloamPickup.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeHand.h"
#include "Rules/GloamDeeds.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"

#define LOCTEXT_NAMESPACE "GloamRoomPieces"

namespace GloamRoomPiecesLocal
{
	const FLinearColor Amber(1.f, 0.72f, 0.3f);
	const FLinearColor Rose(1.f, 0.45f, 0.4f);
	const FLinearColor Sea(0.35f, 0.75f, 0.8f);

	constexpr float AwakeWithin = 2600.f;           // beyond it a piece only counts its time
	constexpr double HangsAt = 420.0;               // nets, weights, the load of the crane
	constexpr double ViewSlope = 1.15;              // how much lower a thing may be for each cm it stands nearer to the camera
	constexpr float ScaleTips = 2.f;                // weight that has to be on one pan more than on the other
	constexpr float Again = 0.35f;                  // of the first blow, for those who stay in fire or metal
	constexpr int32 MostCells = 48;                 // of water in a dock

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
	FVector Turned(float Yaw, double Length) { return FRotator(0.f, Yaw, 0.f).Vector() * Length; }
	bool Is(const FGloamPieceRow& Row, const TCHAR* Id) { return FCString::Strcmp(Row.Id, Id) == 0; }

	// No wall between two points of the floor. Things that stand about do not count: blast and water go round them.
	bool IsOpenWay(const FGloamFloorInfo& Info, const FVector& From, const FVector& To)
	{
		const int32 Steps = FMath::Max(1, FMath::CeilToInt32(FVector::Dist2D(From, To) / 100.0));
		for (int32 Step = 0; Step <= Steps; ++Step) { if (!Info.IsOpen(Info.WorldToCell(FMath::Lerp(From, To, double(Step) / Steps)))) { return false; } }
		return true;
	}

	FText VerbOf(const FGloamPieceRow& Row)
	{
		if (Is(Row, TEXT("SluiceGate"))) { return LOCTEXT("VerbSluice", "Raise the gate"); }
		if (Is(Row, TEXT("Furnace"))) { return LOCTEXT("VerbFurnace", "Open the furnace"); }
		if (Is(Row, TEXT("GreatFan"))) { return LOCTEXT("VerbFan", "Start the fan"); }
		if (Is(Row, TEXT("WindingStair"))) { return LOCTEXT("VerbStair", "Take the stair"); }
		if (Is(Row, TEXT("LadderWell"))) { return LOCTEXT("VerbLadder", "Climb down"); }
		if (Is(Row, TEXT("Hole"))) { return LOCTEXT("VerbHole", "Jump"); }
		if (Is(Row, TEXT("Slipway"))) { return LOCTEXT("VerbSlip", "Knock out the chocks"); }
		if (Is(Row, TEXT("BellFoundry"))) { return LOCTEXT("VerbPour", "Pour the metal"); }
		if (Is(Row, TEXT("RockingCrane"))) { return LOCTEXT("VerbCrane", "Swing the crane"); }
		if (Is(Row, TEXT("NetYard"))) { return LOCTEXT("VerbNet", "Drop the net"); }
		if (Is(Row, TEXT("RopeBridge"))) { return LOCTEXT("VerbBridge", "Cut the bridge"); }
		if (Is(Row, TEXT("GrainSilo"))) { return LOCTEXT("VerbSilo", "Open the hatch"); }
		if (Is(Row, TEXT("Skylight"))) { return LOCTEXT("VerbLight", "Pull down the glass"); }
		if (Is(Row, TEXT("StackedCages"))) { return LOCTEXT("VerbCages", "Open the cages"); }
		if (Is(Row, TEXT("DryDock"))) { return LOCTEXT("VerbDock", "Turn the dock gate"); }
		if (Is(Row, TEXT("LoomHall"))) { return LOCTEXT("VerbLoom", "Cut the threads"); }
		if (Is(Row, TEXT("FlowerClock"))) { return LOCTEXT("VerbFlower", "Reach into the flower"); }
		if (Is(Row, TEXT("KiteLoft"))) { return LOCTEXT("VerbKite", "Take the kite"); }
		if (Is(Row, TEXT("LongTable"))) { return LOCTEXT("VerbTable", "Kick the table"); }
		if (Is(Row, TEXT("WaxWorks"))) { return LOCTEXT("VerbWax", "Stoke the brazier"); }
		return LOCTEXT("VerbCandle", "Light the candle");
	}

	// The stand-ins are other things of other sizes; the meshes that are wanted need none of this.
	void Fit(const FGloamPieceRow& Row, float& Turn, FVector& Scale)
	{
		Turn = 0.f;
		Scale = FVector::OneVector;
		if (Is(Row, TEXT("LongTable"))) { Turn = 90.f; Scale = FVector(1.6, 1.0, 1.0); }
		else if (Is(Row, TEXT("GrainSilo"))) { Scale = FVector(2.0, 2.0, 2.4); }
		else if (Is(Row, TEXT("StackedCages"))) { Scale = FVector(1.0, 0.8, 1.4); }
		else if (Is(Row, TEXT("LoomHall"))) { Scale = FVector(1.6, 0.55, 1.8); }
		else if (Is(Row, TEXT("RockingCrane"))) { Scale = FVector(1.0, 1.0, 0.7); }
		else if (Is(Row, TEXT("GreatScale"))) { Scale = FVector(0.7, 0.7, 0.8); }
		else if (Is(Row, TEXT("Hole"))) { Scale = FVector(1.6, 1.6, 0.3); }
		else if (Is(Row, TEXT("FlowerClock"))) { Scale = FVector(1.3, 1.3, 0.5); }
		else if (Is(Row, TEXT("KiteLoft"))) { Scale = FVector(0.6, 0.45, 0.45); }
		else if (Is(Row, TEXT("EchoDome"))) { Scale = FVector(1.4, 1.4, 1.0); }
	}

	void Tell(const UObject* Context, EGloamCue Cue, const FVector& At, float Pitch = 1.f) { if (UGloamFx* Fx = UGloamFx::Get(Context)) { Fx->Cue(Cue, At, Pitch); } }
	void Say(const UObject* Context, const FText& Line, const FLinearColor& Colour = Amber) { if (UGloamUi* Ui = UGloamUi::Get(Context)) { Ui->Toast(Line, Colour); } }
}

// ---------------------------------------------------------------- Making

AGloamRoomPieces::AGloamRoomPieces()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

FGloamPieceUsed& AGloamRoomPieces::OnMachine()
{
	static FGloamPieceUsed Used;
	return Used;
}

FGloamPieceUsed& AGloamRoomPieces::OnWay()
{
	static FGloamPieceUsed Used;
	return Used;
}

AGloamRoomPieces* AGloamRoomPieces::Find(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	for (TActorIterator<AGloamRoomPieces> It(World); It; ++It) { if (!It->IsActorBeingDestroyed()) { return *It; } }
	return nullptr;
}

void AGloamRoomPieces::Arrive(AGloamGameMode* InMode, const TArray<FGloamPieceWork>& Plan)
{
	if (!InMode || !InMode->GetWorld() || Plan.Num() == 0) { return; }
	if (AGloamRoomPieces* Made = InMode->GetWorld()->SpawnActor<AGloamRoomPieces>()) { Made->Fill(InMode, Plan); }
}

void AGloamRoomPieces::Fill(AGloamGameMode* InMode, const TArray<FGloamPieceWork>& Plan)
{
	Mode = InMode;
	Dice.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), 0x3E2Du)));
	Pieces.SetNum(Plan.Num());
	bool bEcho = false;
	for (int32 Index = 0; Index < Plan.Num(); ++Index)
	{
		Pieces[Index].Plan = Plan[Index];
		Pieces[Index].Row = GloamPieceRules::Find(Plan[Index].Id);
		if (!Pieces[Index].Row) { continue; }
		Make(Index);
		bEcho = bEcho || GloamRoomPiecesLocal::Is(*Pieces[Index].Row, TEXT("EchoDome"));
	}
	if (bEcho) { DeedHandle = GloamDeeds::OnDeed().AddUObject(this, &AGloamRoomPieces::DeedDone); }
}

void AGloamRoomPieces::EndPlay(const EEndPlayReason::Type Reason)
{
	if (DeedHandle.IsValid()) { GloamDeeds::OnDeed().Remove(DeedHandle); }
	DeedHandle.Reset();
	// A floor can end while the hero hangs on the kite: he must not stay out of sight.
	if (FlightLeft > 0.f) { Land(true); }
	Super::EndPlay(Reason);
}

AGloamRoomPieces::FPart AGloamRoomPieces::MakePart(FName Mesh, const FVector& At, float Yaw, const FVector& Scale)
{
	FPart Part;
	Part.Home = At;
	Part.Seat = NewObject<USceneComponent>(this);
	Part.Seat->SetMobility(EComponentMobility::Movable);
	Part.Seat->SetupAttachment(Base);
	Part.Seat->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	Part.Seat->SetRelativeScale3D(Scale);
	Part.Seat->RegisterComponent();
	Parts.Add(Part.Seat);
	Part.Body = NewObject<UStaticMeshComponent>(this);
	Part.Body->SetMobility(EComponentMobility::Movable);
	Part.Body->SetupAttachment(Part.Seat);
	Part.Body->RegisterComponent();
	Parts.Add(Part.Body);
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Part.Body, Mesh); }
	return Part;
}

UBoxComponent* AGloamRoomPieces::MakeBlock(FPiece& One, const FVector& At, const FVector& Size, float Yaw, bool bOn)
{
	UBoxComponent* Block = NewObject<UBoxComponent>(this);
	Block->SetupAttachment(Base);
	Block->SetRelativeLocationAndRotation(FVector(At.X, At.Y, Size.Z * 0.5), FRotator(0.f, Yaw, 0.f));
	Block->SetBoxExtent(Size * 0.5, false);
	Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Block->SetGenerateOverlapEvents(false);
	Block->SetCanEverAffectNavigation(bOn);
	Block->CanCharacterStepUpOn = ECB_No;
	if (!bOn) { Block->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	Block->RegisterComponent();
	Parts.Add(Block);
	One.Blocks.Add(Block);
	return Block;
}

void AGloamRoomPieces::SwitchBlock(UBoxComponent* Block, bool bOn)
{
	if (!Block) { return; }
	Block->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Block->SetCanEverAffectNavigation(bOn);
}

AGloamUsable* AGloamRoomPieces::MakeHandle(FPiece& One, int32 Index, int32 Which, const FVector& At, const FText& Verb, float Candela)
{
	// Where the plan put a lever there is one to see; everything else is reached for where it stands.
	const bool bLever = One.Plan.bHandle && FVector::Dist2D(At, One.Plan.At) > 60.0 && One.Row->Shape != EGloamPieceShape::None;
	const bool bDock = GloamRoomPiecesLocal::Is(*One.Row, TEXT("DryDock"));
	AGloamUsable* Thing = Mode->PlaceUsable(bDock ? EGloamUsable::Valve : bLever ? EGloamUsable::Lever : EGloamUsable::RoomThing, At);
	if (!Thing) { return nullptr; }
	Thing->SetVerb(Verb);
	Thing->SetLight(GloamRoomPiecesLocal::Amber, Candela, 380.f);
	Thing->OnUsed.BindUObject(this, &AGloamRoomPieces::Pulled, Index * 8 + Which);
	One.Handles.Add(Thing);
	return Thing;
}

void AGloamRoomPieces::Make(int32 Index)
{
	using namespace GloamRoomPiecesLocal;
	FPiece& One = Pieces[Index];
	const FGloamPieceRow& Row = *One.Row;
	const FVector At = One.Plan.At;
	const FText Verb = VerbOf(Row);
	One.Now = At;
	One.Way = (One.Plan.To - At).GetSafeNormal2D();
	if (One.Way.IsZero()) { One.Way = Turned(One.Plan.Yaw, 1.0); }

	float Turn = 0.f;
	FVector Scale;
	Fit(Row, Turn, Scale);
	const bool bPlain = !Is(Row, TEXT("NetYard")) && !Is(Row, TEXT("Skylight")) && !Is(Row, TEXT("DryDock")) && !Is(Row, TEXT("EelRace")) && !Is(Row, TEXT("WaxWorks"))
		&& !Is(Row, TEXT("CandleChapel"));
	if (bPlain)
	{
		const double Height = Is(Row, TEXT("RopeBridge")) ? 2.0 : Is(Row, TEXT("KiteLoft")) ? 160.0 : 0.0;
		One.Main = MakePart(FName(Row.Mesh), At + FVector(0.0, 0.0, Height), One.Plan.Yaw + Turn, Scale);
		if (!Row.Size.IsZero()) { MakeBlock(One, At, Row.Size, One.Plan.Yaw); }
	}
	if (One.Plan.bHandle && !Is(Row, TEXT("WaxWorks"))) { MakeHandle(One, Index, 0, One.Plan.HandleAt, Verb, 6.f); }

	if (Is(Row, TEXT("GreatScale")))
	{
		for (const FVector& Pan : One.Plan.Spots) { One.More.Add(MakePart(TEXT("SM_ArrivalPlate"), Pan + FVector(0.0, 0.0, 6.0), 0.f, FVector(0.9, 0.9, 1.0))); }
	}
	else if (Is(Row, TEXT("RockingCrane")) && One.Plan.Spots.Num() > 0)
	{
		One.More.Add(MakePart(TEXT("SM_AnchorFallen"), One.Plan.Spots[0] + FVector(0.0, 0.0, 70.0), One.Plan.Yaw, FVector(0.8, 0.8, 0.8)));
	}
	else if (Is(Row, TEXT("NetYard")))
	{
		One.Main = MakePart(FName(Row.Mesh), At + FVector(0.0, 0.0, HangsAt), 0.f, FVector(One.Plan.Reach / 110.0, One.Plan.Reach / 110.0, 0.6));
		GloamDebris::SwayPart(One.Main.Body);
	}
	else if (Is(Row, TEXT("Skylight")))
	{
		// The glass itself is above the picture; its pale patch on the floor shows where it is.
		One.Main = MakePart(TEXT("SM_FxDisc"), At + FVector(0.0, 0.0, 3.0), 0.f, FVector(One.Plan.Reach / 60.0, One.Plan.Reach / 60.0, 0.5));
		if (!Shaft)
		{
			Shaft = NewObject<USpotLightComponent>(this);
			Shaft->SetMobility(EComponentMobility::Movable);
			Shaft->SetupAttachment(Base);
			Shaft->SetIntensityUnits(ELightUnits::Candelas);
			Shaft->SetIntensity(900.f);
			Shaft->SetAttenuationRadius(1300.f);
			Shaft->SetInnerConeAngle(13.f);
			Shaft->SetOuterConeAngle(19.f);
			Shaft->SetLightColor(FLinearColor(0.85f, 0.92f, 1.f));
			Shaft->SetCastShadows(false);
			Shaft->SetVisibility(false);
			Shaft->RegisterComponent();
			Parts.Add(Shaft.Get());
		}
	}
	else if (Is(Row, TEXT("RopeBridge")))
	{
		// Under it the drop: dark, and shut for everybody while the bridge is gone.
		One.More.Add(MakePart(TEXT("SM_FxDisc"), At + FVector(0.0, 0.0, 1.0), 0.f, FVector(4.4, 4.4, 0.3)));
		if (One.More[0].Body) { One.More[0].Body->SetVisibility(false); }
		MakeBlock(One, At, FVector(400.0, 400.0, 220.0), 0.f, false);
		for (int32 Post = 0; Post < One.Plan.Spots.Num(); ++Post)
		{
			One.More.Add(MakePart(TEXT("SM_Lever"), One.Plan.Spots[Post], 0.f));
			MakeHandle(One, Index, Post, One.Plan.Spots[Post], Verb, 4.f);
		}
	}
	else if (Is(Row, TEXT("GrainSilo")))
	{
		One.More.Add(MakePart(TEXT("SM_SiltMound"), One.Plan.To - FVector(0.0, 0.0, 120.0), 0.f, FVector(One.Plan.Reach / 90.0, One.Plan.Reach / 90.0, 2.2)));
		if (One.More[0].Body) { One.More[0].Body->SetVisibility(false); }
	}
	else if (Is(Row, TEXT("LoomHall")))
	{
		One.More.Add(MakePart(TEXT("SM_ChoirBell"), One.Plan.To + FVector(0.0, 0.0, HangsAt), One.Plan.Yaw, FVector(1.1, 1.1, 0.6)));
		MakeHandle(One, Index, 0, One.Plan.At, Verb, 3.f);
	}
	else if (Is(Row, TEXT("DryDock")))
	{
		// One sheet of water for the whole room, which rises and falls as one.
		UGloamAssets* Assets = UGloamAssets::Get(this);
		const FGloamMesh Tile = Assets ? Assets->Find(TEXT("SM_FxBeam")) : FGloamMesh();
		if (Tile.Mesh)
		{
			One.Water = NewObject<UInstancedStaticMeshComponent>(this);
			One.Water->SetMobility(EComponentMobility::Movable);
			One.Water->SetupAttachment(Base);
			One.Water->SetStaticMesh(Tile.Mesh);
			One.Water->SetMaterial(0, Assets->Material(EGloamMat::Water));
			One.Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			One.Water->SetGenerateOverlapEvents(false);
			One.Water->SetCanEverAffectNavigation(false);
			One.Water->SetCastShadow(false);
			One.Water->RegisterComponent();
			Parts.Add(One.Water);
			for (int32 Cell = 0; Cell < One.Plan.Spots.Num() && Cell < MostCells; ++Cell)
			{
				One.Water->AddInstance(Tile.Fix * FTransform(FQuat::Identity, One.Plan.Spots[Cell], FVector(4.0, 4.0, 0.04)));
			}
		}
		One.Value = 1.f;                                    // it begins full: something can be seen on the ground
	}
	else if (Is(Row, TEXT("WaxWorks")))
	{
		One.Main = MakePart(TEXT("SM_Moor_FirePit"), At, 0.f, FVector(0.7, 0.7, 1.0));
		MakeHandle(One, Index, 0, At, Verb, 7.f);
		for (int32 Figure = 0; Figure < One.Plan.Spots.Num(); ++Figure)
		{
			const FVector Spot = One.Plan.Spots[Figure];
			One.More.Add(MakePart(FName(Row.Mesh), Spot, static_cast<float>((At - Spot).Rotation().Yaw), FVector(0.75, 0.75, 0.72)));
			MakeBlock(One, Spot, Row.Size, static_cast<float>((Spot - At).Rotation().Yaw));
			// Two or three are flesh, never the same ones.
			if (Dice.FRand() < 0.45f && FMath::CountBits(static_cast<uint32>(One.Side)) < 3) { One.Side |= 1 << Figure; }
		}
		if (One.Side == 0) { One.Side = 1 << Dice.RandRange(0, FMath::Max(0, One.Plan.Spots.Num() - 1)); }
	}
	else if (Is(Row, TEXT("CandleChapel")))
	{
		One.Main = MakePart(TEXT("SM_VaultDoor"), At, One.Plan.Yaw, FVector(3.0, 0.95, 0.95));
		MakeBlock(One, At, FVector(150.0, 380.0, 300.0), One.Plan.Yaw);
		for (int32 Candle = 0; Candle < One.Plan.Spots.Num(); ++Candle)
		{
			One.More.Add(MakePart(FName(Row.Mesh), One.Plan.Spots[Candle], 0.f));
			MakeBlock(One, One.Plan.Spots[Candle], Row.Size, 0.f);
			MakeHandle(One, Index, Candle, One.Plan.Spots[Candle], Verb, 0.f);
		}
	}
	else if (Is(Row, TEXT("StackedCages")))
	{
		One.More.Add(MakePart(FName(Row.Mesh), At + FVector(0.0, 0.0, 100.0), One.Plan.Yaw + 14.f, FVector(0.8, 0.7, 1.0)));
	}
	else if (Is(Row, TEXT("FlowerClock"))) { SetReady(One, false); }
	One.Beat = Dice.FRandRange(0.f, 0.5f);                  // not all of them look round in the same frame
}

void AGloamRoomPieces::SetReady(FPiece& One, bool bReady)
{
	for (const TWeakObjectPtr<AGloamUsable>& Handle : One.Handles)
	{
		if (AGloamUsable* Thing = Handle.Get())
		{
			Thing->SetReady(bReady);
			Thing->SetLight(GloamRoomPiecesLocal::Amber, bReady ? 6.f : 0.f, 380.f);
			if (bReady) { Thing->ShutLid(); }
		}
	}
}

// Along the same row of discs that GloamSetPieces::Claim laid.
void AGloamRoomPieces::ClearGround(const FVector& At, const FVector& Size, float Yaw)
{
	const bool bLongX = Size.X > Size.Y;
	const double Short = FMath::Min(Size.X, Size.Y);
	const double Long = FMath::Max(Size.X, Size.Y);
	const FVector Along = FRotator(0.f, Yaw, 0.f).RotateVector(bLongX ? FVector::ForwardVector : FVector::RightVector);
	const int32 Discs = FMath::Clamp(FMath::CeilToInt32(Long / FMath::Max(Short, 60.0)), 1, 5);
	for (int32 Index = 0; Index < Discs; ++Index)
	{
		const double Off = Discs > 1 ? FMath::Lerp(-0.5, 0.5, double(Index) / (Discs - 1)) * (Long - Short) : 0.0;
		Mode->Flow.RemoveDisc(At + Along * Off);
	}
}

void AGloamRoomPieces::Free(FPiece& One)
{
	for (UBoxComponent* Block : One.Blocks) { SwitchBlock(Block, false); }
	One.Blocks.Reset();
	if (Mode && !One.Row->Size.IsZero()) { ClearGround(One.Plan.At, One.Row->Size, One.Plan.Yaw); }
}

void AGloamRoomPieces::Break(FPart& Part, const FVector& Way, float Strength)
{
	if (!Part.Body) { return; }
	GloamDebris::ShatterPart(Part.Body, Way, Strength);
	Part.Body->SetVisibility(false);
	Part.Body = nullptr;
}

// ---------------------------------------------------------------- From outside

int32 AGloamRoomPieces::Smashed(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach)
{
	using namespace GloamRoomPiecesLocal;
	AGloamRoomPieces* Here = Find(WorldContext);
	if (!Here) { return 0; }
	int32 Count = 0;
	const FVector A = Flat(From);
	const FVector B = Flat(To);
	const auto Near = [&A, &B, Reach](const FVector& At, double Body) { return FMath::PointDistToSegment(At, A, B) < Reach + Body; };
	for (FPiece& One : Here->Pieces)
	{
		if (!One.Row || One.bAsked) { continue; }
		const FGloamPieceRow& Row = *One.Row;
		if (Is(Row, TEXT("WaxWorks")))
		{
			// A blow breaks a figure, whatever it is made of.
			for (int32 Figure = 0; Figure < One.Plan.Spots.Num(); ++Figure)
			{
				if ((One.Bits & (1 << Figure)) != 0 || !Near(One.Plan.Spots[Figure], 50.0)) { continue; }
				One.Bits |= 1 << Figure;
				const int32 Index = static_cast<int32>(&One - Here->Pieces.GetData());
				Here->Queue.Add({ 0.f, [Here, Index, Figure] { Here->StepOut(Index, Figure, true); } });
				++Count;
			}
			continue;
		}
		if (!One.Clock.IsReady()) { continue; }
		bool bHit = false;
		if (Is(Row, TEXT("RopeBridge"))) { for (const FVector& Post : One.Plan.Spots) { bHit = bHit || Near(Post, 45.0); } }
		else if (Is(Row, TEXT("LoomHall")) || Is(Row, TEXT("GrainSilo")) || Is(Row, TEXT("StackedCages")) || Is(Row, TEXT("LongTable"))) { bHit = Near(One.Now, 90.0); }
		if (!bHit) { continue; }
		One.bAsked = true;                                  // it starts in the next tick: this call comes from inside a blow
		++Count;
	}
	return Count;
}

void AGloamRoomPieces::AddMarks(const UObject* WorldContext, TArray<FVector>& Out)
{
	const AGloamRoomPieces* Here = Find(WorldContext);
	if (!Here) { return; }
	for (const FPiece& One : Here->Pieces) { if (One.Row && One.bSeen && One.Handles.Num() > 0 && One.Clock.State != EGloamPieceState::Spent) { Out.Add(One.Now); } }
}

void AGloamRoomPieces::Keep(TArray<FGloamPieceState>& Out) const
{
	for (const FPiece& One : Pieces)
	{
		if (!One.Row || (One.Clock.Used == 0 && One.Bits == 0)) { continue; }
		FGloamPieceState& State = Out.AddDefaulted_GetRef();
		State.Number = One.Plan.Number;
		State.Id = One.Plan.Id;
		State.Used = static_cast<uint8>(FMath::Clamp(One.Clock.Used, 0, 255));
		State.Bits = One.Bits;
	}
}

int32 AGloamRoomPieces::NumSpent() const
{
	int32 Count = 0;
	for (const FPiece& One : Pieces) { Count += One.Row && One.Clock.State == EGloamPieceState::Spent ? 1 : 0; }
	return Count;
}

void AGloamRoomPieces::Restore(const TArray<FGloamPieceState>& From)
{
	for (const FGloamPieceState& State : From)
	{
		FPiece* One = Pieces.FindByPredicate([&State](const FPiece& Each) { return Each.Row && Each.Plan.Number == State.Number && Each.Plan.Id == State.Id; });
		if (!One) { continue; }
		One->Clock.Used = State.Used;
		One->Bits = State.Bits;
		Rest(*One);
	}
}

// Nothing is given and nobody is woken here: only the look of what has been done before.
void AGloamRoomPieces::Rest(FPiece& One)
{
	using namespace GloamRoomPiecesLocal;
	const FGloamPieceRow& Row = *One.Row;
	const bool bDone = Row.Uses > 0 && One.Clock.Used >= Row.Uses;
	if (Is(Row, TEXT("WaxWorks")) || Is(Row, TEXT("CandleChapel")))
	{
		for (int32 Which = 0; Which < One.More.Num(); ++Which)
		{
			if ((One.Bits & (1 << Which)) == 0) { continue; }
			if (Is(Row, TEXT("WaxWorks")))
			{
				if (One.More[Which].Body) { One.More[Which].Body->SetVisibility(false); }
				if (One.Blocks.IsValidIndex(Which)) { SwitchBlock(One.Blocks[Which], false); }
				if (One.Plan.Spots.IsValidIndex(Which)) { ClearGround(One.Plan.Spots[Which], Row.Size, 0.f); }
			}
			else if (AGloamUsable* Candle = One.Handles.IsValidIndex(Which) ? One.Handles[Which].Get() : nullptr)
			{
				Candle->SetReady(false);
				Candle->SetLight(Amber, 16.f, 520.f);
			}
		}
		if (Is(Row, TEXT("CandleChapel")) && One.Bits == (1 << GloamPieceRules::Candles) - 1)
		{
			if (One.Main.Body) { One.Main.Body->SetVisibility(false); }
			if (One.Blocks.Num() > 0) { SwitchBlock(One.Blocks[0], false); }
			ClearGround(One.Plan.At, FVector(150.0, 380.0, 300.0), One.Plan.Yaw);        // as when it gave way
			One.Clock.State = EGloamPieceState::Spent;
		}
	}
	if (!bDone) { return; }
	One.Clock.State = EGloamPieceState::Spent;
	SetReady(One, false);
	if (Is(Row, TEXT("Slipway")) || Is(Row, TEXT("StackedCages")) || Is(Row, TEXT("LongTable")))
	{
		if (One.Main.Body) { One.Main.Body->SetVisibility(false); }
		for (FPart& Part : One.More) { if (Part.Body) { Part.Body->SetVisibility(false); } }
		Free(One);
	}
	else if (Is(Row, TEXT("KiteLoft"))) { if (One.Main.Body) { One.Main.Body->SetVisibility(false); } }
	else if (Is(Row, TEXT("LoomHall")) && One.More.Num() > 0) { One.More[0].Seat->SetRelativeLocation(One.Plan.To); }
}

bool AGloamRoomPieces::FindNear(const FVector& At, FName Id, FVector& Out) const
{
	double Best = TNumericLimits<double>::Max();
	for (const FPiece& One : Pieces)
	{
		if (!Id.IsNone() && One.Plan.Id != Id) { continue; }
		const double Far = FVector::DistSquared2D(One.Plan.At, At);
		if (Far < Best) { Best = Far; Out = One.Plan.bHandle ? One.Plan.HandleAt : One.Plan.At; }
	}
	return Best < TNumericLimits<double>::Max();
}

void AGloamRoomPieces::UseNear(AGloamWizard* Wizard)
{
	if (!Wizard) { return; }
	FPiece* Best = nullptr;
	double BestFar = TNumericLimits<double>::Max();
	for (FPiece& One : Pieces)
	{
		const double Far = FVector::DistSquared2D(One.Now, Wizard->GetActorLocation());
		if (One.Row && Far < BestFar) { BestFar = Far; Best = &One; }
	}
	if (!Best) { return; }
	for (const TWeakObjectPtr<AGloamUsable>& Handle : Best->Handles) { if (Handle.IsValid() && Handle->CanUse()) { Handle->Use(Wizard); return; } }
	Start(*Best);
}

FString AGloamRoomPieces::Report() const
{
	FString Line;
	for (const FPiece& One : Pieces) { Line += FString::Printf(TEXT(" %d:%s(state %d, used %d)"), One.Plan.Number, *One.Plan.Id.ToString(), static_cast<int32>(One.Clock.State), One.Clock.Used); }
	return Line.IsEmpty() ? FString(TEXT(" none")) : Line;
}

// ---------------------------------------------------------------- Being used

bool AGloamRoomPieces::Start(FPiece& One)
{
	One.bAsked = false;
	if (!One.Clock.Start(*One.Row)) { return false; }
	SetReady(One, false);
	One.Struck.Reset();
	return true;
}

void AGloamRoomPieces::Pulled(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Code)
{
	using namespace GloamRoomPiecesLocal;
	const int32 Index = Code / 8;
	const int32 Which = Code % 8;
	if (!Pieces.IsValidIndex(Index) || !Mode || !Mode->IsFloorReady() || !Thing || !Wizard) { return; }
	FPiece& One = Pieces[Index];
	const FGloamPieceRow& Row = *One.Row;
	if (One.Plan.bHandle && (Is(Row, TEXT("WindingStair")) || Is(Row, TEXT("LadderWell")) || Is(Row, TEXT("Hole"))))
	{
		if (OnWay().IsBound()) { OnWay().Broadcast(Mode, One.Plan, Wizard); return; }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Denied); }
		Say(this, LOCTEXT("WayShut", "It is choked with silt further down"), Rose);
		return;
	}
	if (Is(Row, TEXT("CandleChapel"))) { Wizard->Perform(EGloamAct::Use, 0.7f); LightCandle(Index, Which, *Wizard); return; }
	if (Is(Row, TEXT("FlowerClock"))) { Wizard->Perform(EGloamAct::Use, 0.6f); PickFlower(One, *Wizard); return; }
	if (Is(Row, TEXT("KiteLoft"))) { Fly(One, Index, *Wizard); return; }
	if (Is(Row, TEXT("LongTable")))
	{
		// Away from whoever kicks it, along the way it can slide.
		const FVector Axis = Turned(One.Plan.Yaw, 1.0);
		One.Way = (Axis | (One.Now - Flat(Wizard->GetActorLocation()))) >= 0.0 ? Axis : -Axis;
	}
	if (!Start(One)) { return; }
	Wizard->Perform(Is(Row, TEXT("LongTable")) ? EGloamAct::ShieldBash : EGloamAct::Use, 0.7f);
	Thing->OpenLid();
	Tell(this, EGloamCue::Lever, Thing->GetActorLocation());
	FGloamDeed Deed;
	Deed.What = EGloamDeed::PlaceUsed;
	Deed.Id = One.Plan.Id;
	Deed.At = One.Plan.At;
	GloamDeeds::Tell(this, Deed);
	if (Is(Row, TEXT("SluiceGate")) || Is(Row, TEXT("Furnace")) || Is(Row, TEXT("GreatFan"))) { OnMachine().Broadcast(Mode, One.Plan, Wizard); }
}

// Whatever a hero casts within the middle of the dome sounds once more a moment later, where it was aimed.
void AGloamRoomPieces::DeedDone(const UWorld* World, const FGloamDeed& Deed)
{
	using namespace GloamRoomPiecesLocal;
	if (Deed.What != EGloamDeed::SkillUsed || Deed.Skill == EGloamSpell::None || World != GetWorld() || EchoRest > 0.f) { return; }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const UGloamHero* Self = UGloamGameInstance::HeroOf(this);
	if (!Hero || !Self || !Mode || !Mode->IsFloorReady()) { return; }
	const FVector Here = Flat(Hero->GetActorLocation());
	const FPiece* Dome = Pieces.FindByPredicate([&Here](const FPiece& One) { return One.Row && Is(*One.Row, TEXT("EchoDome")) && FVector::DistSquared2D(One.Plan.At, Here) < FMath::Square(GloamPieceRules::EchoReach); });
	if (!Dome) { return; }
	EchoRest = 0.35f;
	const EGloamSpell Skill = Deed.Skill;
	const AActor* Aimed = Hero->GetAimTarget();
	const FVector Place = Aimed ? Flat(Aimed->GetActorLocation()) : Mode->ClampToFloor(Here, Here + Hero->GetAim() * 450.0);
	const FVector Middle = Dome->Plan.At;
	Queue.Add({ GloamPieceRules::EchoAfter, [this, Skill, Place, Middle]
	{
		AGloamWizard* Caster = AGloamWizard::Find(this);
		const UGloamHero* Now = UGloamGameInstance::HeroOf(this);
		if (!Caster || !Caster->IsUp() || !Now) { return; }
		FGloamHit Hit;
		FGloamLensEffect Effect;
		GloamRules::Tuned(Now->Data(), Skill, FMath::Max(1, Now->RankOf(Skill)), &Effect);
		Hit.Amount = GloamRules::TunedDamage(Now->Sheet(), Now->Data(), Skill, FMath::Max(1, Now->RankOf(Skill))) * GloamPieceRules::EchoShare;
		if (Effect.Element != EGloamElement::Count) { Hit.Element = Effect.Element; }
		Hit.Origin = Place;
		constexpr float Wide = 220.f;
		if (Hit.Amount > 0.f) { AGloamCreature::HitCircle(GetWorld(), Place, Wide, Hit, EGloamTeam::Foe, Caster); }
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Ring(Middle, GloamPieceRules::EchoReach, 0.5f, Hit.Element);
			Fx->Ring(Place, Wide, 0.45f, Hit.Element);
			Fx->Cue(EGloamCue::WispChime, Place, 0.6f);
		}
	} });
}

// ---------------------------------------------------------------- Striking

void AGloamRoomPieces::ForAll(TFunctionRef<void(AGloamCreature&, bool)> Do) const
{
	// Copies: a blow can end somebody, and what falls may call others into the list.
	const TArray<TWeakObjectPtr<AGloamFoe>> Foes = Mode->GetFoes();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Foes) { AGloamFoe* Foe = Entry.Get(); if (Foe && Foe->IsUp() && !Foe->IsBuried()) { Do(*Foe, true); } }
	const TArray<TWeakObjectPtr<AGloamCreature>> Ours = AGloamCreature::HeroSide(GetWorld());
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Ours) { AGloamCreature* Who = Entry.Get(); if (Who && Who->IsUp()) { Do(*Who, false); } }
}

void AGloamRoomPieces::Blow(FPiece& One, const FVector& From, const FVector& To, float Half, const FVector& Way, float Scale)
{
	using namespace GloamRoomPiecesLocal;
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	const FGloamPieceRow& Row = *One.Row;
	ForAll([&](AGloamCreature& Who, bool bFoe)
	{
		const FVector At = Flat(Who.GetActorLocation());
		const FVector Near = FMath::ClosestPointOnSegment(At, Flat(From), Flat(To));
		if (FVector::DistSquared2D(At, Near) > FMath::Square(Half + (bFoe ? Who.GetSimpleCollisionRadius() : 0.f))) { return; }       // the hero has to be in it with his middle
		if (One.Struck.Contains(TWeakObjectPtr<AGloamCreature>(&Who)) || !IsOpenWay(Mode->GetFloorInfo(), Near, At)) { return; }
		One.Struck.Add(&Who);
		FGloamHit Hit;
		Hit.Element = Row.Element;
		Hit.Amount = Scale * (bFoe ? 22.f * Row.FoeShare * GloamRules::FoeHealthScale(Floor) : 9.f * Row.HeroShare * GloamRules::FoeDamageScale(Floor));
		Hit.PushSpeed = Row.Push * (bFoe ? 1.f : 0.5f) * FMath::Min(1.f, Scale * 2.f);
		Hit.Origin = Way.IsZero() ? Near : At - Way * 100.0;
		Hit.bStagger = bFoe && Scale >= 1.f;
		Who.TakeHit(Hit, nullptr);
	});
}

void AGloamRoomPieces::Carry(const FVector& From, const FVector& To, float Half, const FVector& Speed, float Drag, float DeltaTime)
{
	using namespace GloamRoomPiecesLocal;
	ForAll([&](AGloamCreature& Who, bool bFoe)
	{
		if (bFoe && (!static_cast<AGloamFoe&>(Who).IsAwake() || static_cast<AGloamFoe&>(Who).IsBoss())) { return; }
		const FVector At = Flat(Who.GetActorLocation());
		if (FMath::PointDistToSegment(At, Flat(From), Flat(To)) > Half) { return; }
		// It has walked its own way this frame already, so a part of that is taken back.
		const FVector Move = (Speed - Flat(Who.GetVelocity()) * Drag) * DeltaTime;
		if (!Move.IsNearlyZero(0.01) && Mode->IsWalkable(At + Move)) { Who.SetActorLocation(Who.GetActorLocation() + Move, true); }
	});
}

FVector AGloamRoomPieces::Heart(const FPiece& One) const
{
	using namespace GloamRoomPiecesLocal;
	if (Is(*One.Row, TEXT("GreatScale"))) { return One.Plan.Spots.IsValidIndex(One.Side) ? One.Plan.Spots[One.Side] : One.Plan.At; }
	return Is(*One.Row, TEXT("Furnace")) || Is(*One.Row, TEXT("GrainSilo")) || Is(*One.Row, TEXT("LoomHall")) ? One.Plan.To : One.Plan.At;
}

void AGloamRoomPieces::Warn(FPiece& One)
{
	using namespace GloamRoomPiecesLocal;
	const FGloamPieceRow& Row = *One.Row;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	switch (Row.Shape)
	{
	case EGloamPieceShape::Circle: Fx->WarnCircle(Heart(One), One.Plan.Reach, Row.Warn); break;
	case EGloamPieceShape::Line:
	{
		const FVector To = Is(Row, TEXT("LongTable")) ? One.Now + One.Way * Row.Length : One.Plan.To;
		Fx->WarnLine(One.Now, To, One.Plan.Reach * 2.f, Row.Warn);
		break;
	}
	case EGloamPieceShape::Spots: for (const FVector& Spot : One.Plan.Spots) { Fx->WarnCircle(Spot, One.Plan.Reach, Row.Warn); } break;
	default: break;
	}
	Fx->Cue(EGloamCue::HazardWarn, One.Now);
	// The great machine of a floor sounds by itself.
	const bool bSmall = !Mode || Mode->GetFloorInfo().Below.Machine == EGloamMachineKind::None;
	if (bSmall && Is(Row, TEXT("SluiceGate"))) { Fx->Cue(EGloamCue::SluiceTurn, One.Now, 1.1f); }
	if (bSmall && Is(Row, TEXT("GreatFan"))) { Fx->Cue(EGloamCue::FanStart, One.Now, 1.1f); }
	if (Is(Row, TEXT("Slipway")) || Is(Row, TEXT("DryDock"))) { Fx->Cue(EGloamCue::DoorGrind, One.Now, 0.7f); }
	if (Is(Row, TEXT("RockingCrane"))) { Fx->Cue(EGloamCue::Overwind, One.Now, 0.7f); }
	if (Is(Row, TEXT("EelRace"))) { Fx->Cue(EGloamCue::CoilHum, (One.Plan.At + One.Plan.To) * 0.5); }
}

void AGloamRoomPieces::Strike(FPiece& One)
{
	using namespace GloamRoomPiecesLocal;
	const FGloamPieceRow& Row = *One.Row;
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Middle = Heart(One);
	One.Struck.Reset();
	One.Beat = 0.f;
	// Those that fall or burst do it now; those that run do it frame by frame in Run.
	if (Row.Shape == EGloamPieceShape::Circle && Row.bStrikes)
	{
		Blow(One, Middle, Middle, One.Plan.Reach, FVector::ZeroVector);
		if (Fx) { Fx->Cue(EGloamCue::HazardHit, Middle); Fx->Burst(Middle, One.Plan.Reach, Row.Element, 0.8f); }
	}

	if (Is(Row, TEXT("Furnace")))
	{
		if (Fx) { One.Now = One.Plan.At; Fx->Pool(Middle, One.Plan.Reach, Row.Act, EGloamElement::Ember); Fx->Haze(Middle, One.Plan.Reach, Row.Act); }
	}
	else if (Is(Row, TEXT("GreatScale")))
	{
		// What the other pan has carried all the time comes up.
		const int32 Light = 1 - One.Side;
		if ((One.Bits & 1) == 0 && One.Plan.Spots.IsValidIndex(Light))
		{
			One.Bits |= 1;
			Mode->PlaceChest(One.Plan.Spots[Light], 2, EGloamRarity::Etched);
			Tell(this, EGloamCue::MachineFold, One.Plan.Spots[Light]);
		}
		if (Fx) { Fx->Cue(EGloamCue::ChandelierFall, Middle, 0.8f); }
	}
	else if (Is(Row, TEXT("Slipway")))
	{
		Free(One);
		if (Fx) { Fx->Cue(EGloamCue::BarrelRoll, One.Now, 0.6f); }
	}
	else if (Is(Row, TEXT("BellFoundry")))
	{
		Blow(One, One.Plan.At, One.Plan.To, One.Plan.Reach, FVector::ZeroVector);
		if (Fx)
		{
			const double Long = FVector::Dist2D(One.Plan.At, One.Plan.To);
			for (double Step = 160.0; Step < Long; Step += 170.0) { Fx->Pool(One.Plan.At + One.Way * Step, 100.f, Row.Act, EGloamElement::Ember); }
			Fx->Beam(One.Plan.At + FVector(0.0, 0.0, 60.0), One.Plan.To + FVector(0.0, 0.0, 10.0), One.Plan.Reach, 0.6f, EGloamElement::Ember);
			Fx->Cue(EGloamCue::HazardHit, One.Plan.At, 0.8f);
			Fx->Cue(EGloamCue::DeepToll, One.Plan.To, 1.2f);
		}
	}
	else if (Is(Row, TEXT("NetYard")))
	{
		ForAll([&](AGloamCreature& Who, bool bFoe)
		{
			if (FVector::DistSquared2D(Who.GetActorLocation(), Middle) < FMath::Square(One.Plan.Reach)) { Who.Root(bFoe ? GloamPieceRules::NetHolds : GloamPieceRules::NetHolds * 0.5f); }
		});
		if (Fx) { Fx->Cue(EGloamCue::HookThrow, Middle, 0.7f); Fx->Motes(EGloamMote::Dust, Middle, FVector::UpVector, 24, 220.f, 1.f, 1.6f); }
	}
	else if (Is(Row, TEXT("RopeBridge")))
	{
		ShutBridge(One, true);
		Tell(this, EGloamCue::SmashWood, Middle, 0.7f);
	}
	else if (Is(Row, TEXT("GrainSilo")))
	{
		if (One.More.Num() > 0 && One.More[0].Body) { One.More[0].Body->SetVisibility(true); }
		if (Fx) { Fx->Motes(EGloamMote::Dust, Middle + FVector(0.0, 0.0, 200.0), -FVector::UpVector, 60, 400.f, 0.5f, 1.8f, FLinearColor(0.9f, 0.75f, 0.4f)); }
		const int32 Index = static_cast<int32>(&One - Pieces.GetData());
		Queue.Add({ 1.2f, [this, Index]
		{
			const FVector At = Pieces[Index].Plan.To;
			const float Roll = Dice.FRand();
			if (Roll < 0.3f) { Mode->SpawnPack(At, 0.f, 300.f, 3.f, true); Say(this, LOCTEXT("SiloFoes", "Something was asleep in the grain"), Rose); return; }
			Mode->DropLoot(At, Roll < 0.75f ? 2 : 1, 0.2f);
			if (Roll >= 0.75f) { Mode->DropLoose(EGloamPickup::Mote, 1, At); }
		} });
	}
	else if (Is(Row, TEXT("Skylight")))
	{
		if (One.Main.Body) { One.Main.Body->SetVisibility(false); }
		if (Fx) { Fx->Cue(EGloamCue::SmashGlass, Middle); Fx->Motes(EGloamMote::Glint, Middle + FVector(0.0, 0.0, 160.0), -FVector::UpVector, 50, 700.f, 0.6f, 1.4f); }
	}
	else if (Is(Row, TEXT("StackedCages")))
	{
		TSet<const AGloamFoe*> Before;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes()) { Before.Add(Entry.Get()); }
		// Animals of this floor, without rewards: they belong to nobody.
		const int32 Came = Mode->SpawnPack(One.Plan.At, 100.f, 520.f, 2.5f, true, true, true);
		Mode->SpawnComing(true);                            // all of them now: who came is counted below
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes()) { if (Entry.IsValid() && !Before.Contains(Entry.Get())) { One.Beasts.Add(Entry); } }
		if (Came == 0) { Mode->DropLoot(One.Plan.HandleAt, 1, 0.f); }
		for (FPart& Part : One.More) { Break(Part, FVector::UpVector, 1.f); }
		Break(One.Main, One.Way, 1.1f);
		Free(One);
		Tell(this, EGloamCue::SmashWood, One.Plan.At);
		Tell(this, EGloamCue::HoundBark, One.Plan.At);
	}
	else if (Is(Row, TEXT("DryDock")))
	{
		One.bBy = !One.bBy;                                 // true: it runs out
		Tell(this, EGloamCue::MagnetPull, One.Plan.At, 0.6f);
	}
	else if (Is(Row, TEXT("EelRace")))
	{
		Blow(One, One.Plan.At, One.Plan.To, One.Plan.Reach, FVector::ZeroVector);
		if (Fx)
		{
			Fx->Beam(One.Plan.At + FVector(0.0, 0.0, 12.0), One.Plan.To + FVector(0.0, 0.0, 12.0), One.Plan.Reach * 0.8f, Row.Act, EGloamElement::Volt);
			Fx->Cue(EGloamCue::HazardHit, (One.Plan.At + One.Plan.To) * 0.5, 1.4f);
			for (int32 Step = 1; Step < 6; ++Step) { Fx->Motes(EGloamMote::Spark, FMath::Lerp(One.Plan.At, One.Plan.To, Step / 6.0) + FVector(0.0, 0.0, 10.0), FVector::UpVector, 5, 320.f, 0.8f, 1.f); }
		}
	}
	else if (Is(Row, TEXT("LoomHall")))
	{
		if (One.More.Num() > 0 && One.More[0].Seat) { One.More[0].Seat->SetRelativeLocation(Middle); }
		if (Fx) { Fx->Cue(EGloamCue::BellSlam, Middle); Fx->Motes(EGloamMote::Dust, Middle, FVector::UpVector, 30, 320.f, 1.f, 1.6f); Fx->Scar(Middle, 160.f, EGloamElement::Force); }
	}
	else if (Is(Row, TEXT("LongTable")))
	{
		// Off its place; it stands again where it comes to rest.
		for (UBoxComponent* Block : One.Blocks) { SwitchBlock(Block, false); }
		ClearGround(One.Now, Row.Size, One.Plan.Yaw);
		Tell(this, EGloamCue::DoorGrind, One.Now, 1.4f);
	}
	else if (Is(Row, TEXT("WaxWorks"))) { MeltAll(static_cast<int32>(&One - Pieces.GetData())); }
}

void AGloamRoomPieces::Run(FPiece& One, float DeltaTime)
{
	using namespace GloamRoomPiecesLocal;
	const FGloamPieceRow& Row = *One.Row;
	UGloamFx* Fx = UGloamFx::Get(this);
	One.Beat += DeltaTime;
	const float Share = FMath::Clamp(One.Clock.Clock / FMath::Max(Row.Act, 0.01f), 0.f, 1.f);

	if (Is(Row, TEXT("SluiceGate")) || Is(Row, TEXT("GreatFan")))
	{
		// The stream runs out to its end first, then it holds.
		const bool bFan = Is(Row, TEXT("GreatFan"));
		const FVector End = FMath::Lerp(One.Plan.At, One.Plan.To, FMath::Clamp(One.Clock.Clock / 0.35f, 0.f, 1.f));
		Blow(One, One.Plan.At, End, One.Plan.Reach, One.Way);
		Carry(One.Plan.At, End, One.Plan.Reach, One.Way * (bFan ? 420.0 : 300.0), 0.f, DeltaTime);
		if (One.Main.Seat)
		{
			if (bFan) { One.Main.Seat->SetRelativeRotation(FRotator(0.f, One.Plan.Yaw, FMath::Fmod(One.Clock.Clock * 540.f, 360.f))); }
			else { One.Main.Seat->SetRelativeLocation(One.Plan.At + FVector(0.0, 0.0, 180.0 * FMath::Sin(Share * UE_DOUBLE_PI))); }
		}
		if (One.Beat > 0.1f && Fx)
		{
			One.Beat = 0.f;
			Fx->Motes(bFan ? EGloamMote::Dust : EGloamMote::Splash, One.Plan.At + One.Way * 60.0 + FVector(0.0, 0.0, 70.0), One.Way, bFan ? 6 : 12, 1100.f, 0.18f, 1.6f);
		}
	}
	else if (Is(Row, TEXT("Furnace")) || Is(Row, TEXT("BellFoundry")))
	{
		// Whoever stays in it, or walks into it, burns once a second.
		if (One.Beat < 1.f) { return; }
		One.Beat = 0.f;
		One.Struck.Reset();
		if (Is(Row, TEXT("Furnace"))) { Blow(One, One.Plan.To, One.Plan.To, One.Plan.Reach, FVector::ZeroVector, Again); }
		else { Blow(One, One.Plan.At, One.Plan.To, One.Plan.Reach, FVector::ZeroVector, Again); }
	}
	else if (Is(Row, TEXT("GreatScale")))
	{
		One.Value = FMath::Sin(Share * UE_PI);
		for (int32 Pan = 0; Pan < One.More.Num(); ++Pan) { if (One.More[Pan].Seat) { One.More[Pan].Seat->SetRelativeLocation(One.More[Pan].Home + FVector(0.0, 0.0, Pan == One.Side ? -4.0 * One.Value : 34.0 * One.Value)); } }
	}
	else if (Is(Row, TEXT("Slipway")))
	{
		const double Long = FVector::Dist2D(One.Plan.At, One.Plan.To);
		const double Gone = FMath::Min(Long, FMath::Min(1.0, One.Clock.Clock / 0.4) * One.Clock.Clock * 950.0);
		One.Now = One.Plan.At + One.Way * Gone;
		Blow(One, One.Now, One.Now + One.Way * 230.0, One.Plan.Reach, One.Way);
		if (One.Main.Seat) { One.Main.Seat->SetRelativeLocation(One.Now); }
		if (One.Beat > 0.08f && Fx) { One.Beat = 0.f; Fx->Motes(EGloamMote::Splinter, One.Now, -One.Way, 4, 260.f, 0.7f, 1.f); }
		if (Gone >= Long - 1.0 && One.Main.Body)
		{
			Break(One.Main, One.Way, 1.6f);
			if (Fx) { Fx->Cue(EGloamCue::SmashWood, One.Now, 0.6f); Fx->Motes(EGloamMote::Dust, One.Now, FVector::UpVector, 40, 360.f, 1.f, 1.8f); }
			if (AGloamWizard* Hero = AGloamWizard::Find(this)) { Hero->Shake(0.4f); }
			Mode->DropLoose(EGloamPickup::Filings, 12, One.Now - One.Way * 120.0);
		}
	}
	else if (Is(Row, TEXT("RockingCrane")) && One.Plan.Spots.Num() > 0)
	{
		const double Arm = FVector::Dist2D(One.Plan.Spots[0], One.Plan.At);
		const float Smooth = Share * Share * (3.f - 2.f * Share);
		const float Angle = One.Plan.Yaw + 180.f * (One.Side == 0 ? Smooth : 1.f - Smooth);
		const FVector Load = One.Plan.At + Turned(Angle, Arm);
		const FVector Tangent = Turned(Angle + (One.Side == 0 ? 90.f : -90.f), 1.0);
		Blow(One, Load, Load, One.Plan.Reach * 0.85f, Tangent);
		if (One.More.Num() > 0 && One.More[0].Seat) { One.More[0].Seat->SetRelativeLocationAndRotation(Load + FVector(0.0, 0.0, 70.0 - 40.0 * FMath::Sin(Share * UE_PI)), FRotator(0.f, Angle, 0.f)); }
	}
	else if (Is(Row, TEXT("NetYard")))
	{
		const double High = FMath::Max(8.0, HangsAt * (1.0 - One.Clock.Clock / 0.25));
		if (One.Main.Seat) { One.Main.Seat->SetRelativeLocation(One.Plan.At + FVector(0.0, 0.0, High)); }
	}
	else if (Is(Row, TEXT("LongTable")))
	{
		const FVector Next = One.Now + One.Way * (1300.0 * (1.0 - Share) + 60.0) * DeltaTime;
		if (One.bBy || !Mode->Flow.IsFree(Next + One.Way * 100.0, 10.f)) { One.bBy = true; return; }
		One.Now = Next;
		Blow(One, One.Now, One.Now + One.Way * 60.0, One.Plan.Reach, One.Way);
		if (One.Main.Seat) { One.Main.Seat->SetRelativeLocation(One.Now); }
	}
	else if (Is(Row, TEXT("GrainSilo"))) { TickHeap(One, DeltaTime); }
	else if (Is(Row, TEXT("Skylight")))
	{
		if (One.Beat < 0.25f) { return; }
		One.Beat = 0.f;
		// Dazzled once in four seconds: a room that holds everybody for good would be no fight.
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			AGloamFoe* Foe = Entry.Get();
			if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBoss() || Foe->IsBuried() || One.Struck.Contains(TWeakObjectPtr<AGloamCreature>(Foe))) { continue; }
			if (FVector::DistSquared2D(Foe->GetActorLocation(), One.Plan.At) > FMath::Square(One.Plan.Reach)) { continue; }
			One.Struck.Add(Foe);
			Foe->Root(1.2f);
			Foe->Weaken(0.35f, 4.f);
		}
		One.Value += 0.25f;
		if (One.Value >= 4.f) { One.Value = 0.f; One.Struck.Reset(); }
	}
	else if (Is(Row, TEXT("StackedCages"))) { TickBeasts(One, DeltaTime); }
	else if (Is(Row, TEXT("DryDock")))
	{
		One.Value = One.bBy ? 1.f - Share : Share;
		// The water takes everybody along a little: to the drain in the middle, or away from it.
		ForAll([&](AGloamCreature& Who, bool bFoe)
		{
			const FVector At = Flat(Who.GetActorLocation());
			if ((bFoe && static_cast<AGloamFoe&>(Who).IsBoss()) || !One.Plan.Spots.ContainsByPredicate([&At](const FVector& Spot) { return FMath::Abs(Spot.X - At.X) < 200.0 && FMath::Abs(Spot.Y - At.Y) < 200.0; })) { return; }
			const FVector Pull = (One.Plan.At - At).GetSafeNormal2D() * (One.bBy ? GloamPieceRules::Current : -GloamPieceRules::Current) * DeltaTime;
			if (Mode->IsWalkable(At + Pull)) { Who.SetActorLocation(Who.GetActorLocation() + Pull, true); }
		});
	}
	else if (Is(Row, TEXT("RopeBridge")) && One.Main.Seat)
	{
		One.Main.Seat->SetRelativeLocation(One.Main.Home - FVector(0.0, 0.0, 300.0 * Share));
	}
}

void AGloamRoomPieces::Ended(FPiece& One)
{
	using namespace GloamRoomPiecesLocal;
	const FGloamPieceRow& Row = *One.Row;
	if (Is(Row, TEXT("SluiceGate")))
	{
		// It leaves a wet floor, which carries sparks.
		for (const double Step : { 0.3, 0.55, 0.8 }) { UGloamWetGround::PuddleLaidAt(this, FMath::Lerp(One.Plan.At, One.Plan.To, Step), 170.f, 12.f, EGloamElement::Brine, true); }
		if (One.Main.Seat) { One.Main.Seat->SetRelativeLocation(One.Plan.At); }
		Tell(this, EGloamCue::DoorGrind, One.Plan.At, 0.9f);
	}
	else if (Is(Row, TEXT("RockingCrane"))) { One.Side = 1 - One.Side; }
	else if (Is(Row, TEXT("RopeBridge"))) { if (One.Main.Body) { One.Main.Body->SetVisibility(false); } }
	else if (Is(Row, TEXT("GrainSilo"))) { if (One.More.Num() > 0 && One.More[0].Seat) { One.More[0].Seat->SetRelativeLocation(One.Plan.To - FVector(0.0, 0.0, 45.0)); } }
	else if (Is(Row, TEXT("DryDock")))
	{
		One.Value = One.bBy ? 0.f : 1.f;
		if (One.bBy && (One.Bits & 1) == 0)
		{
			One.Bits |= 1;
			Mode->PlaceChest(One.Plan.At, 2, EGloamRarity::Etched);
			Say(this, LOCTEXT("DockEmpty", "The water was hiding something"));
		}
	}
	else if (Is(Row, TEXT("LongTable")))
	{
		One.bBy = false;
		One.Plan.At = One.Now;                              // only for this visit: loading puts a table back that still stands
		if (One.Clock.State == EGloamPieceState::Spent) { Break(One.Main, One.Way, 1.2f); Tell(this, EGloamCue::SmashWood, One.Now); return; }
		for (UBoxComponent* Block : One.Blocks) { if (Block) { Block->SetRelativeLocation(FVector(One.Now.X, One.Now.Y, Row.Size.Z * 0.5)); SwitchBlock(Block, true); } }
		const FVector Along = Turned(One.Plan.Yaw + 90.f, 1.0);
		for (const double Off : { -105.0, 0.0, 105.0 }) { Mode->Flow.AddDisc(One.Now + Along * Off, 55.f); }
		for (const TWeakObjectPtr<AGloamUsable>& Handle : One.Handles) { if (Handle.IsValid()) { Handle->SetActorLocation(One.Now); } }
	}
}

void AGloamRoomPieces::Back(FPiece& One)
{
	using namespace GloamRoomPiecesLocal;
	const FGloamPieceRow& Row = *One.Row;
	if (Is(Row, TEXT("RopeBridge"))) { ShutBridge(One, false); }
	if (Is(Row, TEXT("NetYard")) && One.Main.Seat) { One.Main.Seat->SetRelativeLocation(One.Main.Home); }
	SetReady(One, true);
}

// ---------------------------------------------------------------- Every frame

void AGloamRoomPieces::Tick(float DeltaTime)
{
	using namespace GloamRoomPiecesLocal;
	Super::Tick(DeltaTime);
	if (FlightLeft > 0.f) { TickFlight(DeltaTime); }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Mode->IsFloorReady() || !Hero) { return; }
	FloorClock += DeltaTime;
	EchoRest = FMath::Max(0.f, EchoRest - DeltaTime);

	// What was put off. Taken out first, because it may put off something itself.
	for (int32 Index = Queue.Num() - 1; Index >= 0; --Index)
	{
		Queue[Index].Left -= DeltaTime;
		if (Queue[Index].Left > 0.f) { continue; }
		const TFunction<void()> Do = MoveTemp(Queue[Index].Do);
		Queue.RemoveAt(Index);
		Do();
	}

	const FVector At = Flat(Hero->GetActorLocation());
	const FPiece* Lit = nullptr;
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		FPiece& One = Pieces[Index];
		if (!One.Row) { continue; }
		if (One.bAsked)
		{
			if (Is(*One.Row, TEXT("LongTable"))) { const FVector Axis = Turned(One.Plan.Yaw, 1.0); One.Way = (Axis | (One.Now - At)) >= 0.0 ? Axis : -Axis; }
			Start(One);
			One.bAsked = false;
		}
		const double Far = FVector::DistSquared2D(One.Now, At);
		const bool bNear = Far < FMath::Square(AwakeWithin);
		One.bSeen = One.bSeen || (Far < FMath::Square(900.0) && Hero->IsUp());
		// What has been set going runs on, whether anybody looks or not. The rest costs one comparison.
		if (One.Clock.State != EGloamPieceState::Ready && One.Clock.State != EGloamPieceState::Spent)
		{
			const uint8 What = One.Clock.Step(*One.Row, DeltaTime);
			if (What & GloamPieceEvent::Warns) { Warn(One); }
			if (What & GloamPieceEvent::Strikes) { Strike(One); }
			if (One.Clock.State == EGloamPieceState::Acting) { Run(One, DeltaTime); }
			if (What & GloamPieceEvent::Ends) { Ended(One); }
			if (What & GloamPieceEvent::IsBack) { Back(One); }
		}
		if (!bNear) { continue; }
		TickIdle(One, Index, DeltaTime, *Hero);
		Hide(One, DeltaTime, At);
		if (Is(*One.Row, TEXT("Skylight")) && One.Clock.State == EGloamPieceState::Acting && (!Lit || Far < FVector::DistSquared2D(Lit->Plan.At, At))) { Lit = &One; }
	}
	if (Shaft)
	{
		Shaft->SetVisibility(Lit != nullptr);
		if (Lit) { Shaft->SetRelativeLocationAndRotation(Lit->Plan.At + FVector(0.0, 0.0, 950.0), FRotator(-90.f, 0.f, 0.f)); }
	}
}

void AGloamRoomPieces::TickIdle(FPiece& One, int32 Index, float DeltaTime, const AGloamWizard& Hero)
{
	using namespace GloamRoomPiecesLocal;
	const FGloamPieceRow& Row = *One.Row;
	if (Is(Row, TEXT("DryDock"))) { TickWater(One, DeltaTime); return; }
	if (One.Clock.State != EGloamPieceState::Ready) { return; }
	const bool bScale = Is(Row, TEXT("GreatScale"));
	const bool bEels = Is(Row, TEXT("EelRace"));
	const bool bFlower = Is(Row, TEXT("FlowerClock"));
	const bool bWax = Is(Row, TEXT("WaxWorks"));
	if (!bScale && !bEels && !bFlower && !bWax) { return; }
	One.Beat -= DeltaTime;
	if (One.Beat > 0.f) { return; }
	One.Beat = 0.25f;
	if (bScale) { TickScale(One); }
	else if (bFlower) { TickFlower(One); }
	else if (bWax) { TickWax(One, Index, Hero); }
	else if (FMath::PointDistToSegment(Flat(Hero.GetActorLocation()), One.Plan.At, One.Plan.To) < 1300.0) { One.Clock.Start(Row); }      // the eels strike by themselves, as long as somebody is there to see it
}

void AGloamRoomPieces::TickScale(FPiece& One)
{
	// By what a foe costs of the floor's budget: a brute is as good as a crowd. The hero weighs too little to do it alone.
	float Weight[2] = { 0.f, 0.f };
	if (One.Plan.Spots.Num() < 2) { return; }
	ForAll([&](AGloamCreature& Who, bool bFoe)
	{
		for (int32 Pan = 0; Pan < 2; ++Pan)
		{
			if (FVector::DistSquared2D(Who.GetActorLocation(), One.Plan.Spots[Pan]) > FMath::Square(One.Plan.Reach)) { continue; }
			Weight[Pan] += bFoe ? FMath::Max(0.7f, GloamRules::Foe(static_cast<AGloamFoe&>(Who).GetKind()).PackCost) : 0.7f;
		}
	});
	if (FMath::Abs(Weight[0] - Weight[1]) < GloamRoomPiecesLocal::ScaleTips) { return; }
	One.Side = Weight[0] > Weight[1] ? 0 : 1;
	Start(One);
}

// ---------------------------------------------------------------- Rope Bridge

void AGloamRoomPieces::ShutBridge(FPiece& One, bool bShut)
{
	using namespace GloamRoomPiecesLocal;
	if (bShut)
	{
		// Whoever is still there after the fall climbs out on the nearer side.
		const FVector Axis = Turned(One.Plan.Yaw, 1.0);
		ForAll([&](AGloamCreature& Who, bool bFoe)
		{
			const FVector Off = Flat(Who.GetActorLocation()) - One.Plan.At;
			if (FMath::Max(FMath::Abs(Off.X), FMath::Abs(Off.Y)) > 205.0) { return; }
			FVector Bank = One.Plan.At + Axis * ((Off | Axis) >= 0.0 ? 330.0 : -330.0);
			FVector Clear;
			if (Mode->Flow.FindFreeNear(Bank, Who.GetSimpleCollisionRadius() + 6.f, Clear)) { Bank = Clear; }
			Bank.Z = Who.GetActorLocation().Z;
			Who.TeleportTo(Bank, Who.GetActorRotation(), false, true);
		});
		Mode->Flow.AddDisc(One.Plan.At, 190.f);
	}
	else
	{
		Mode->Flow.RemoveDisc(One.Plan.At);
		if (One.Main.Seat) { One.Main.Seat->SetRelativeLocation(One.Main.Home); }
		if (One.Main.Body) { One.Main.Body->SetVisibility(true); }
		Tell(this, EGloamCue::MachineFold, One.Plan.At);
	}
	// Foes that follow the flow go round by the other way: the grid keeps the cell shut as long as the bridge is gone.
	const int32 Cell = Mode->GetFloorInfo().ToIndex(One.Plan.Cell);
	FGloamFlowGrid::FMark Mark = Mode->Flow.Save();
	if (Mark.Shut.IsValidIndex(Cell))
	{
		if (bShut)
		{
			One.Side = Mark.Shut[Cell];                     // as it was
			Mode->Flow.BlockCell(One.Plan.Cell);
		}
		else
		{
			Mark.Shut[Cell] = static_cast<uint8>(One.Side);
			Mode->Flow.Restore(Mark);
		}
	}
	for (UBoxComponent* Block : One.Blocks) { SwitchBlock(Block, bShut); }
	if (One.More.Num() > 0 && One.More[0].Body) { One.More[0].Body->SetVisibility(bShut); }
}

// ---------------------------------------------------------------- Grain, water, animals

void AGloamRoomPieces::TickHeap(FPiece& One, float DeltaTime)
{
	const double Up = FMath::Clamp(One.Clock.Clock / 0.8, 0.0, 1.0) * FMath::Clamp((One.Row->Act - One.Clock.Clock) / 2.0, 0.0, 1.0);
	if (One.More.Num() > 0 && One.More[0].Seat) { One.More[0].Seat->SetRelativeLocation(One.Plan.To - FVector(0.0, 0.0, 45.0 * (1.0 - Up))); }
	Carry(One.Plan.To, One.Plan.To, One.Plan.Reach, FVector::ZeroVector, GloamPieceRules::HeapSlow, DeltaTime);
}

void AGloamRoomPieces::TickWater(FPiece& One, float DeltaTime)
{
	if (One.Water) { One.Water->SetRelativeLocation(FVector(0.0, 0.0, -14.0 + 24.0 * One.Value)); }
	One.Beat -= DeltaTime;
	if (One.Beat > 0.f || One.Value < 0.6f) { return; }
	One.Beat = 1.f;
	// Standing in it chills, and carries sparks. Water is laid only where somebody is, so a dock costs as much as a few puddles.
	int32 Laid = 0;
	ForAll([&](AGloamCreature& Who, bool bFoe)
	{
		if (bFoe && !static_cast<AGloamFoe&>(Who).IsAwake()) { return; }
		const FVector At = GloamRoomPiecesLocal::Flat(Who.GetActorLocation());
		if (!One.Plan.Spots.ContainsByPredicate([&At](const FVector& Spot) { return FMath::Abs(Spot.X - At.X) < 200.0 && FMath::Abs(Spot.Y - At.Y) < 200.0; })) { return; }
		if (Laid++ < 12) { UGloamWetGround::PuddleLaidAt(this, At, 220.f, 1.2f, EGloamElement::Brine, true); }
		if (!bFoe) { return; }                              // the hero only gets wet feet
		FGloamHit Cold;
		Cold.Element = EGloamElement::Brine;
		Who.TakeHit(Cold, nullptr);
	});
}

// They go for whatever is nearest, for as long as the piece acts. Their own blows only ever meet the hero's side, so these are dealt here.
void AGloamRoomPieces::TickBeasts(FPiece& One, float DeltaTime)
{
	if (One.Beat < 0.8f) { return; }
	One.Beat = 0.f;
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	const TArray<TWeakObjectPtr<AGloamFoe>> Foes = Mode->GetFoes();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : One.Beasts)
	{
		AGloamFoe* Beast = Entry.Get();
		if (!Beast || !Beast->IsUp()) { continue; }
		AGloamFoe* Prey = nullptr;
		double Best = FMath::Square(1100.0);
		for (const TWeakObjectPtr<AGloamFoe>& Each : Foes)
		{
			AGloamFoe* Foe = Each.Get();
			if (!Foe || !Foe->IsUp() || Foe->IsBuried() || Foe->IsBoss() || One.Beasts.Contains(Each)) { continue; }
			const double Far = FVector::DistSquared2D(Foe->GetActorLocation(), Beast->GetActorLocation());
			if (Far < Best) { Best = Far; Prey = Foe; }
		}
		const AGloamWizard* Hero = AGloamWizard::Find(this);
		if (!Prey || (Hero && FVector::DistSquared2D(Hero->GetActorLocation(), Beast->GetActorLocation()) < Best * 0.5)) { continue; }     // nobody else about, or the hero is much nearer: then it is his
		Beast->DrawTo(Prey, 1.4f);
		if (Best > FMath::Square(150.0 + Prey->GetSimpleCollisionRadius())) { continue; }
		FGloamHit Bite;
		Bite.Amount = 22.f * 0.6f * GloamRules::FoeHealthScale(Floor);
		Bite.Origin = Beast->GetActorLocation();
		Bite.bStagger = true;
		Prey->TakeHit(Bite, Beast);
		Prey->DrawTo(Beast, 2.f);                           // and it bites back at what bit it
		GloamRoomPiecesLocal::Tell(this, EGloamCue::HoundBite, Beast->GetActorLocation());
	}
}

// ---------------------------------------------------------------- Flower Clock

void AGloamRoomPieces::TickFlower(FPiece& One)
{
	using namespace GloamRoomPiecesLocal;
	const bool bOpen = GloamPieceRules::IsFlowerOpen(One.Plan.Number, FloorClock) && (One.Bits & 3) != 3;
	if (bOpen == One.bBy) { return; }
	One.bBy = bOpen;
	SetReady(One, bOpen);
	if (One.Main.Seat) { One.Main.Seat->SetRelativeScale3D(bOpen ? FVector(1.7, 1.7, 1.1) : FVector(1.3, 1.3, 0.5)); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::WispChime, One.Plan.At, bOpen ? 1.f : 0.7f);
		if (bOpen) { Fx->Motes(EGloamMote::Spore, One.Plan.At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 16, 160.f, 0.8f, 1.3f, Amber); }
	}
}

void AGloamRoomPieces::PickFlower(FPiece& One, AGloamWizard& Hero)
{
	using namespace GloamRoomPiecesLocal;
	if (!One.bBy) { return; }
	// Two gifts in the order they come: one to mend, one to keep. Then it stays shut.
	const bool bFirst = (One.Bits & 1) == 0;
	One.Bits |= bFirst ? 1 : 2;
	if (bFirst) { Hero.Heal(Hero.GetMaxHealth() * 0.35f); Hero.AddTonic(1); }
	else { Mode->DropLoose(EGloamPickup::Mote, 1, One.Plan.At); Mode->DropLoose(EGloamPickup::Filings, 25, One.Plan.At); }
	SetReady(One, false);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Tonic, One.Plan.At, 1.2f); Fx->Motes(EGloamMote::Leaf, One.Plan.At + FVector(0.0, 0.0, 50.0), FVector::UpVector, 20, 260.f, 0.9f, 1.1f); }
	// The same opening gives nothing more: it stays as open but empty until it has shut once.
}

// ---------------------------------------------------------------- Kite Loft

void AGloamRoomPieces::Fly(FPiece& One, int32 Index, AGloamWizard& Hero)
{
	using namespace GloamRoomPiecesLocal;
	if (FlightLeft > 0.f) { return; }
	bool bBusy = false;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		bBusy = bBusy || (Foe && Foe->IsUp() && Foe->IsAwake() && FVector::DistSquared2D(Foe->GetActorLocation(), One.Plan.At) < FMath::Square(260.0));
	}
	if (bBusy)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Denied); }
		Say(this, LOCTEXT("KiteBusy", "Not with something at your heels"), Rose);
		return;
	}
	if (!Start(One)) { return; }
	FlightOf = Index;
	FlightLeft = One.Row->Act;
	Flyer = &Hero;
	Hero.SetInputEnabled(false);
	Hero.SetActorHiddenInGame(true);
	// The body goes at once, as in a post tube: nothing can strike what is no longer there. The kite is what one sees crossing.
	FVector Spot = One.Plan.To;
	FVector Clear;
	if (Mode->Flow.FindFreeNear(Spot, 45.f, Clear)) { Spot = Clear; }
	Spot.Z = Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
	Hero.TeleportTo(Spot, One.Way.Rotation(), false, true);
	Tell(this, EGloamCue::GullCry, One.Plan.At);
	Tell(this, EGloamCue::MagnetPull, One.Plan.At, 1.4f);
}

void AGloamRoomPieces::TickFlight(float DeltaTime)
{
	using namespace GloamRoomPiecesLocal;
	FlightLeft -= DeltaTime;
	FPiece* One = Pieces.IsValidIndex(FlightOf) ? &Pieces[FlightOf] : nullptr;
	if (One && One->Main.Seat)
	{
		const double Share = FMath::Clamp(1.0 - FlightLeft / One->Row->Act, 0.0, 1.0);
		const FVector At = FMath::Lerp(One->Plan.At, One->Plan.To, Share) + FVector(0.0, 0.0, 160.0 + 260.0 * FMath::Sin(Share * UE_DOUBLE_PI));
		One->Main.Seat->SetRelativeLocation(At);
	}
	if (FlightLeft <= 0.f) { FlightLeft = 0.f; Land(false); }
}

void AGloamRoomPieces::Land(bool bEnding)
{
	using namespace GloamRoomPiecesLocal;
	AGloamWizard* Hero = Flyer.Get();
	Flyer.Reset();
	FlightLeft = 0.f;
	if (Hero)
	{
		Hero->SetActorHiddenInGame(false);
		if (Hero->IsUp()) { Hero->SetInputEnabled(true); }
	}
	if (!Pieces.IsValidIndex(FlightOf) || !Mode) { return; }
	FPiece& One = Pieces[FlightOf];
	FlightOf = INDEX_NONE;
	if (!Hero || bEnding) { return; }
	Break(One.Main, One.Way, 0.8f);                         // it flies once
	Tell(this, EGloamCue::SmokePuff, One.Plan.To, 1.1f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(One.Plan.To, 240.f, 0.35f, EGloamElement::Force); }
	FGloamHit Puff;                                         // carries nothing but its push
	Puff.PushSpeed = 700.f;
	Puff.Origin = One.Plan.To;
	Puff.bStagger = true;
	AGloamCreature::HitCircle(GetWorld(), One.Plan.To, 240.f, Puff, EGloamTeam::Foe, nullptr, false);
}

// ---------------------------------------------------------------- Wax Works

EGloamFoeKind AGloamRoomPieces::Local() const
{
	EGloamFoeKind Best = EGloamFoeKind::Siltling;
	float Cost = 0.f;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (!Foe || Foe->IsBoss()) { continue; }
		const FGloamFoeInfo& Row = GloamRules::Foe(Foe->GetKind());
		if (!Row.bAnimal && Row.PackCost <= 2.f && Row.PackCost > Cost && Row.Speed > 0.f) { Cost = Row.PackCost; Best = Foe->GetKind(); }
	}
	return Best;
}

void AGloamRoomPieces::TickWax(FPiece& One, int32 Index, const AGloamWizard& Hero)
{
	using namespace GloamRoomPiecesLocal;
	const FVector At = Flat(Hero.GetActorLocation());
	for (int32 Figure = 0; Figure < One.Plan.Spots.Num(); ++Figure)
	{
		const bool bFlesh = (One.Side & (1 << Figure)) != 0;
		if ((One.Bits & (1 << Figure)) != 0 || !bFlesh || !Hero.IsUp()) { continue; }
		const FVector Spot = One.Plan.Spots[Figure];
		const double Far = FVector::Dist2D(Spot, At);
		// Those of flesh breathe: whoever looks closely sees it before he goes past.
		if (Far < 900.0 && Dice.FRand() < 0.12f) { if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Steam, Spot + FVector(0.0, 0.0, 190.0), One.Way, 2, 60.f, 0.3f, 0.7f); } }
		if (Far > 230.0) { continue; }
		One.Bits |= 1 << Figure;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->WarnCircle(Spot, 130.f, 1.f); Fx->Cue(EGloamCue::IceCrack, Spot, 1.2f); }
		Queue.Add({ 1.f, [this, Index, Figure] { StepOut(Index, Figure, false); } });
	}
}

void AGloamRoomPieces::StepOut(int32 Index, int32 Figure, bool bStaggered)
{
	using namespace GloamRoomPiecesLocal;
	if (!Pieces.IsValidIndex(Index) || !Pieces[Index].More.IsValidIndex(Figure)) { return; }
	FPiece& One = Pieces[Index];
	const FVector Spot = One.Plan.Spots[Figure];
	Break(One.More[Figure], (Spot - One.Plan.At).GetSafeNormal2D(), 0.9f);
	if (One.Blocks.IsValidIndex(Figure)) { SwitchBlock(One.Blocks[Figure], false); }
	ClearGround(Spot, One.Row->Size, 0.f);
	Tell(this, EGloamCue::SmashPot, Spot, 0.8f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Chip, Spot + FVector(0.0, 0.0, 90.0), FVector::UpVector, 18, 260.f, 0.9f, 1.f, FLinearColor(0.95f, 0.88f, 0.7f)); }
	if ((One.Side & (1 << Figure)) == 0)
	{
		// Wax through and through. Now and then somebody has left something in it.
		if (Dice.FRand() < 0.35f) { Mode->DropLoose(EGloamPickup::Filings, 8, Spot); }
	}
	else
	{
		FGloamFoeSpawn Spawn;
		Spawn.Kind = Local();
		Spawn.Floor = Mode->GetFloorInfo().Floor;
		Spawn.Location = Spot;
		Spawn.bAwake = true;
		AGloamFoe* Foe = Mode->SpawnFoe(Spawn);
		if (Foe && bStaggered) { FGloamFoeHand::Stagger(*Foe, 1.6f, true); }
	}
	if (One.Bits == (1 << One.Plan.Spots.Num()) - 1)
	{
		if (One.Clock.State == EGloamPieceState::Ready) { One.Clock.State = EGloamPieceState::Spent; SetReady(One, false); }
		Mode->DropLoot(One.Plan.At, 1, 0.3f);               // nobody stands here any more
	}
}

// The heat: what is wax melts, what is not comes out with its eyes full of it.
void AGloamRoomPieces::MeltAll(int32 Index)
{
	FPiece& One = Pieces[Index];
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Haze(One.Plan.At, 700.f, 1.6f); Fx->Ring(One.Plan.At, 700.f, 0.8f, EGloamElement::Ember); Fx->Cue(EGloamCue::LampLit, One.Plan.At, 0.7f); }
	for (int32 Figure = 0; Figure < One.Plan.Spots.Num(); ++Figure)
	{
		if ((One.Bits & (1 << Figure)) != 0) { continue; }
		One.Bits |= 1 << Figure;
		Queue.Add({ 0.15f * (Figure + 1), [this, Index, Figure] { StepOut(Index, Figure, true); } });
	}
}

// ---------------------------------------------------------------- Candle Chapel

void AGloamRoomPieces::LightCandle(int32 Index, int32 Which, AGloamWizard& Hero)
{
	using namespace GloamRoomPiecesLocal;
	FPiece& One = Pieces[Index];
	if (!One.Plan.Spots.IsValidIndex(Which) || (One.Bits & (1 << Which)) != 0) { return; }
	One.Bits |= 1 << Which;
	const FVector Candle = One.Plan.Spots[Which];
	if (AGloamUsable* Thing = One.Handles.IsValidIndex(Which) ? One.Handles[Which].Get() : nullptr) { Thing->SetReady(false); Thing->SetLight(Amber, 16.f, 520.f); }
	Tell(this, EGloamCue::LampLit, Candle);
	if (One.Bits == (1 << GloamPieceRules::Candles) - 1) { OpenWall(One); }
	// Each wakes one: out of the dark on the other side of the candle, never at the hero's back.
	FVector Spot = Candle + (Candle - Flat(Hero.GetActorLocation())).GetSafeNormal2D() * 240.0;
	FVector Clear;
	if (Mode->Flow.FindFreeNear(Spot, 50.f, Clear)) { Spot = Clear; }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->WarnCircle(Spot, 120.f, One.Row->Warn); Fx->Motes(EGloamMote::Smoke, Spot, FVector::UpVector, 14, 140.f, 0.6f, 1.6f); }
	Queue.Add({ One.Row->Warn, [this, Spot]
	{
		FGloamFoeSpawn Spawn;
		Spawn.Kind = Local();
		Spawn.Floor = Mode->GetFloorInfo().Floor;
		Spawn.Location = Spot;
		Spawn.bAwake = true;
		Mode->SpawnFoe(Spawn);
	} });
}

void AGloamRoomPieces::OpenWall(FPiece& One)
{
	using namespace GloamRoomPiecesLocal;
	One.Clock.Used = 1;
	One.Clock.State = EGloamPieceState::Spent;
	Break(One.Main, Turned(One.Plan.Yaw, 1.0), 1.3f);
	if (One.Blocks.Num() > 0) { SwitchBlock(One.Blocks[0], false); }
	ClearGround(One.Plan.At, FVector(150.0, 380.0, 300.0), One.Plan.Yaw);
	Mode->PlaceChest(One.Plan.At, 3, EGloamRarity::Gilded);
	Tell(this, EGloamCue::DoorGrind, One.Plan.At, 0.6f);
	Tell(this, EGloamCue::Bell, One.Plan.At);
	Say(this, LOCTEXT("ChapelOpen", "Five flames. The wall gives way"));
}

// ---------------------------------------------------------------- Out of the way of the camera

// The same rule by which the builder's tall things sink. Hanging things rise instead. The boxes that stop a body stay where they are.
void AGloamRoomPieces::Hide(FPiece& One, float DeltaTime, const FVector& Hero)
{
	using namespace GloamRoomPiecesLocal;
	const FGloamPieceRow& Row = *One.Row;
	const bool bHangs = Is(Row, TEXT("NetYard")) || Is(Row, TEXT("LoomHall"));
	if (bHangs)
	{
		FPart* Part = Is(Row, TEXT("NetYard")) ? &One.Main : One.More.Num() > 0 ? &One.More[0] : nullptr;
		if (!Part || !Part->Seat || One.Clock.State == EGloamPieceState::Acting || One.Clock.State == EGloamPieceState::Spent || One.Clock.State == EGloamPieceState::Resting) { return; }
		const float Goal = FVector::DistSquared2D(Part->Home, Hero) < FMath::Square(620.0) && One.Clock.State == EGloamPieceState::Ready ? 520.f : 0.f;
		if (FMath::IsNearlyEqual(One.Sunk, Goal, 0.5f)) { return; }
		One.Sunk = FMath::FInterpConstantTo(One.Sunk, Goal, DeltaTime, 900.f);
		Part->Seat->SetRelativeLocation(Part->Home + FVector(0.0, 0.0, One.Sunk));
		return;
	}
	if (Row.Size.Z < 180.0 || !One.Main.Seat || !One.Main.Body || One.Clock.State == EGloamPieceState::Acting || Is(Row, TEXT("WaxWorks")) || Is(Row, TEXT("CandleChapel"))) { return; }
	const double Angle = FMath::DegreesToRadians(double(GloamConst::CameraYaw));
	const FVector2D Toward(-FMath::Cos(Angle), -FMath::Sin(Angle));
	const FVector2D Off = FVector2D(One.Plan.At) - FVector2D(Hero);
	const double Radius = FMath::Max(Row.Size.X, Row.Size.Y) * 0.5;
	float Goal = 0.f;
	if (Off.SizeSquared() < FMath::Square(900.0))
	{
		const double Along = Off | Toward;
		if (Along > 10.0 && FMath::Abs(Off ^ Toward) < Radius + 48.0) { Goal = static_cast<float>(FMath::Max(0.0, Row.Size.Z - FMath::Max(50.0, FMath::Max(0.0, Along - Radius) * ViewSlope))); }
	}
	if (FMath::IsNearlyEqual(One.Sunk, Goal, 0.5f)) { return; }
	One.Sunk = FMath::FInterpConstantTo(One.Sunk, Goal, DeltaTime, Goal > One.Sunk ? 1500.f : 700.f);
	One.Main.Seat->SetRelativeLocation(One.Main.Home - FVector(0.0, 0.0, One.Sunk));
}

#undef LOCTEXT_NAMESPACE
