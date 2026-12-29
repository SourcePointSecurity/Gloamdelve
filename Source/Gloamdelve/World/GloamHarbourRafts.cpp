#include "GloamHarbourRafts.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GloamAssets.h"
#include "GloamFolkOfMooring.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamMooring.h"
#include "GloamPickup.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamFirsts.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamQuality.h"

#define LOCTEXT_NAMESPACE "GloamHarbourRafts"

namespace GloamHarbourRaftsLocal
{
	enum class EMove : uint8 { Still, Sway, Turn, Swing, Gate };

	// A piece of the art, or, with bOld, an older thing that stands in for its stage until the art is there.
	// At and Yaw are against the middle of the raft, front +X. The ones with a place of their own are the split pieces.
	struct FPieceRow
	{
		EGloamPlace Place;
		int32 Step;
		const TCHAR* Mesh;
		FVector At;
		float Yaw;
		FVector Scale;
		EMove Move;
		bool bOld;
	};

	const FVector One(1.0);

	const FPieceRow PieceRows[] =
	{
		// What waits there before anything is built: a buoy with its barrels.
		{ EGloamPlace::Garden, 0, TEXT("SM_Moor_Barrels"), FVector(-60.0, 40.0, -95.0), 20.f, One, EMove::Sway, true },
		{ EGloamPlace::Kennel, 0, TEXT("SM_Moor_Barrels"), FVector(-60.0, -40.0, -95.0), 70.f, One, EMove::Sway, true },
		{ EGloamPlace::Dock,   0, TEXT("SM_Moor_Barrels"), FVector(-60.0, 60.0, -95.0), 130.f, One, EMove::Sway, true },
		{ EGloamPlace::Museum, 0, TEXT("SM_Moor_Barrels"), FVector(-60.0, 0.0, -95.0), 200.f, One, EMove::Sway, true },

		{ EGloamPlace::Garden, 1, TEXT("SM_Harbour_Garden1"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Garden, 1, TEXT("SM_Moor_RaftWorn"), FVector(0.0, 0.0, -4.0), 0.f, FVector(1.6, 1.4, 1.0), EMove::Still, true },
		{ EGloamPlace::Garden, 1, TEXT("SM_GrowthCluster"), FVector(140.0, -160.0, 0.0), 0.f, FVector(0.8), EMove::Still, true },
		{ EGloamPlace::Garden, 1, TEXT("SM_GrowthCluster"), FVector(150.0, 0.0, 0.0), 90.f, FVector(0.7), EMove::Still, true },
		{ EGloamPlace::Garden, 1, TEXT("SM_GrowthCluster"), FVector(140.0, 160.0, 0.0), 200.f, FVector(0.8), EMove::Still, true },
		{ EGloamPlace::Garden, 1, TEXT("SM_LanternStand"), FVector(-230.0, 220.0, 0.0), 0.f, One, EMove::Still, true },
		{ EGloamPlace::Garden, 2, TEXT("SM_Harbour_Garden2"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Garden, 2, TEXT("SM_Harbour_Garden2_Roof"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Garden, 2, TEXT("SM_Moor_Stall"), FVector(-150.0, 0.0, 0.0), 0.f, One, EMove::Still, true },
		{ EGloamPlace::Garden, 2, TEXT("SM_GrowthTall"), FVector(-40.0, -215.0, 0.0), 0.f, FVector(0.8), EMove::Still, true },
		{ EGloamPlace::Garden, 3, TEXT("SM_Harbour_Garden3"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Garden, 3, TEXT("SM_Harbour_Garden3_Crown"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Garden, 3, TEXT("SM_Moor_RaftWorn"), FVector(0.0, -452.0, -4.0), 45.f, FVector(0.75, 0.75, 1.0), EMove::Still, true },
		{ EGloamPlace::Garden, 3, TEXT("SM_GrowthTall"), FVector(20.0, -452.0, 0.0), 0.f, FVector(1.9), EMove::Still, true },
		{ EGloamPlace::Garden, 3, TEXT("SM_LanternStand"), FVector(100.0, -452.0, 0.0), 0.f, One, EMove::Still, true },

		{ EGloamPlace::Kennel, 1, TEXT("SM_Harbour_Kennel1"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Kennel, 1, TEXT("SM_Harbour_Kennel1_Gate"), FVector(306.0, 54.0, 0.0), 0.f, One, EMove::Gate, false },
		{ EGloamPlace::Kennel, 1, TEXT("SM_Moor_RaftWorn"), FVector(0.0, 0.0, -4.0), 180.f, FVector(1.6, 1.4, 1.0), EMove::Still, true },
		{ EGloamPlace::Kennel, 1, TEXT("SM_Moor_Nets"), FVector(-150.0, -90.0, 0.0), 30.f, One, EMove::Still, true },
		{ EGloamPlace::Kennel, 1, TEXT("SM_Moor_Rail"), FVector(290.0, -140.0, 0.0), 0.f, FVector(1.0, 0.6, 1.0), EMove::Still, true },
		{ EGloamPlace::Kennel, 1, TEXT("SM_LanternStand"), FVector(-230.0, 220.0, 0.0), 0.f, One, EMove::Still, true },
		{ EGloamPlace::Kennel, 2, TEXT("SM_Harbour_Kennel2"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Kennel, 2, TEXT("SM_Moor_Rail"), FVector(0.0, -262.0, 0.0), 90.f, FVector(1.0, 1.4, 1.0), EMove::Still, true },
		{ EGloamPlace::Kennel, 2, TEXT("SM_Moor_Rail"), FVector(0.0, 262.0, 0.0), 90.f, FVector(1.0, 1.4, 1.0), EMove::Still, true },
		{ EGloamPlace::Kennel, 2, TEXT("SM_Moor_Barrels"), FVector(110.0, 160.0, 0.0), 0.f, FVector(0.6), EMove::Still, true },
		{ EGloamPlace::Kennel, 3, TEXT("SM_Harbour_Kennel3"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Kennel, 3, TEXT("SM_Moor_Post"), FVector(-200.0, 60.0, 0.0), 0.f, FVector(1.0, 1.0, 2.4), EMove::Still, true },
		{ EGloamPlace::Kennel, 3, TEXT("SM_CritterGull"), FVector(-200.0, 60.0, 396.0), 40.f, One, EMove::Still, true },

		{ EGloamPlace::Dock, 1, TEXT("SM_Harbour_Dock1"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Dock, 1, TEXT("SM_Harbour_Dock1_Boat"), FVector(-40.0, -216.0, -34.0), 0.f, One, EMove::Sway, false },
		{ EGloamPlace::Dock, 1, TEXT("SM_Moor_RaftWorn"), FVector(0.0, 0.0, -4.0), 90.f, FVector(1.4, 1.6, 1.0), EMove::Still, true },
		{ EGloamPlace::Dock, 1, TEXT("SM_Moor_Boat"), FVector(-20.0, 400.0, -48.0), 0.f, FVector(0.9), EMove::Sway, true },
		{ EGloamPlace::Dock, 1, TEXT("SM_Moor_Nets"), FVector(120.0, -160.0, 0.0), 80.f, FVector(0.8), EMove::Still, true },
		{ EGloamPlace::Dock, 2, TEXT("SM_Harbour_Dock2"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Dock, 2, TEXT("SM_Harbour_Dock2_Arm"), FVector(-120.0, 258.0, 0.0), 140.f, One, EMove::Swing, false },
		{ EGloamPlace::Dock, 2, TEXT("SM_Moor_Gantry"), FVector(-190.0, 60.0, 0.0), 90.f, FVector(0.6), EMove::Still, true },
		{ EGloamPlace::Dock, 3, TEXT("SM_Harbour_Dock3"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Dock, 3, TEXT("SM_Harbour_Dock3_Lens"), FVector(-510.0, 0.0, 556.0), 0.f, One, EMove::Turn, false },
		{ EGloamPlace::Dock, 3, TEXT("SM_Moor_Post"), FVector(-240.0, -210.0, 0.0), 0.f, FVector(1.0, 1.0, 2.6), EMove::Still, true },
		{ EGloamPlace::Dock, 3, TEXT("SM_LootLens"), FVector(-240.0, -210.0, 416.0), 0.f, FVector(2.2), EMove::Turn, true },

		{ EGloamPlace::Museum, 1, TEXT("SM_Harbour_Museum1"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Museum, 1, TEXT("SM_Harbour_Museum1_Roof"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Museum, 1, TEXT("SM_Moor_RaftWorn"), FVector(0.0, 0.0, -4.0), 0.f, FVector(1.6, 1.4, 1.0), EMove::Still, true },
		{ EGloamPlace::Museum, 1, TEXT("SM_Moor_Hut"), FVector(-90.0, 0.0, 0.0), 0.f, One, EMove::Still, true },
		{ EGloamPlace::Museum, 2, TEXT("SM_Harbour_Museum2"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Museum, 2, TEXT("SM_LanternStand"), FVector(240.0, 250.0, 0.0), 0.f, One, EMove::Still, true },
		{ EGloamPlace::Museum, 3, TEXT("SM_Harbour_Museum3"), FVector::ZeroVector, 0.f, One, EMove::Still, false },
		{ EGloamPlace::Museum, 3, TEXT("SM_Harbour_Museum3_Stand"), FVector(96.0, 0.0, 3.0), 0.f, One, EMove::Still, false },
		{ EGloamPlace::Museum, 3, TEXT("SM_BrokenDial"), FVector(-90.0, 0.0, 420.0), 0.f, FVector(1.6), EMove::Still, true },
		{ EGloamPlace::Museum, 3, TEXT("SM_Moor_Seat"), FVector(210.0, 0.0, 0.0), 0.f, FVector(1.0, 1.0, 1.7), EMove::Still, true },
	};

	const EGloamPart CaseOrder[] = { EGloamPart::MeridianEye, EGloamPart::BloomHeart, EGloamPart::LampwrightsKey, EGloamPart::NacrePearl, EGloamPart::EbbsBaton, EGloamPart::OrphanValve,
		EGloamPart::MayorsChain, EGloamPart::ClosedEye };           // the last two came later and stand in the second row
	constexpr double CaseHeight = 78.0;             // of the seat that stands in for a case
	constexpr float RiseSeconds = 1.5f;
	constexpr float Dip = 330.f;
	constexpr double SeeReach = 1450.0;             // so near that the place is in the picture
	constexpr float GullSeconds = 2.6f;

	EGloamPlace PagePlace = EGloamPlace::Garden;

	FString NameOfPart(EGloamPart Part) { return StaticEnum<EGloamPart>()->GetNameStringByValue(static_cast<int64>(Part)); }

	uint32 ShownKey(const FGloamHarbourSave& Harbour)
	{
		uint32 Key = Harbour.Hangs.IsValid() ? GetTypeHash(Harbour.Hangs.Id) : 0;
		for (const EGloamPart Token : Harbour.Tokens) { Key = HashCombine(Key, GetTypeHash(Token)); }
		return Key;
	}
}

// ---------------------------------------------------------------- Where and what

FTransform GloamHarbourRafts::PlaceAt(EGloamPlace Place)
{
	// Beyond the rails, where neither the huts nor the boat lie, and on the far side except for the dock, which is low.
	switch (Place)
	{
	case EGloamPlace::Garden: return FTransform(FRotator(0.0, -90.0, 0.0), FVector(1250.0, 2130.0, 0.0));
	case EGloamPlace::Kennel: return FTransform(FRotator(0.0, 180.0, 0.0), FVector(2130.0, -900.0, 0.0));
	case EGloamPlace::Dock:   return FTransform(FRotator(0.0, 0.0, 0.0), FVector(-2130.0, -600.0, 0.0));
	default:                  return FTransform(FRotator(0.0, 180.0, 0.0), FVector(2130.0, 1450.0, 0.0));
	}
}

FVector GloamHarbourRafts::UseAt(EGloamPlace Place)
{
	switch (Place)
	{
	case EGloamPlace::Garden: return FVector(1250.0, 1690.0, 0.0);
	case EGloamPlace::Kennel: return FVector(1560.0, -950.0, 0.0);          // beside the barrels
	case EGloamPlace::Dock:   return FVector(-1690.0, -600.0, 0.0);
	default:                  return FVector(1690.0, 1450.0, 0.0);
	}
}

FVector GloamHarbourRafts::BoardAt() { return FVector(470.0, -470.0, 0.0); }

EGloamFolk GloamHarbourRafts::SpeakerOf(EGloamPlace Place)
{
	switch (Place)
	{
	case EGloamPlace::Garden: return EGloamFolk::Marrow;
	case EGloamPlace::Kennel: return EGloamFolk::Bram;
	case EGloamPlace::Dock:   return EGloamFolk::Tobit;
	default:                  return EGloamFolk::Orla;
	}
}

FText GloamHarbourRafts::LineFor(EGloamPlace Place, int32 Stage)
{
	static const FText Lines[4][3] =
	{
		{
			LOCTEXT("Garden1", "Three pots and not one of them for sale. I must be getting old."),
			LOCTEXT("Garden2", "Glass overhead! Mind the seedlings, they bite when it rains."),
			LOCTEXT("Garden3", "A tree, out here. I counted the leaves. Twice. All of them are ours."),
		},
		{
			LOCTEXT("Kennel1", "Straw is down, gate is hung. If it whines at night, it is not my hammer."),
			LOCTEXT("Kennel2", "Long enough to run, short enough to fetch. I measured it with the cats."),
			LOCTEXT("Kennel3", "A roost for gulls. They steal anyway. Now they steal for us."),
		},
		{
			LOCTEXT("Dock1", "Second boat. The first one was lonely, and so was I."),
			LOCTEXT("Dock2", "Give me a rope and a crane and I will bring up what the deep forgot to nail down."),
			LOCTEXT("Dock3", "That lamp shows a road I thought I had dreamed. Four of them now, on Orla's chart."),
		},
		{
			LOCTEXT("Museum1", "A dry room for paper. You have no idea how rare that is out here."),
			LOCTEXT("Museum2", "Put them behind glass. I sleep better when they cannot look at me."),
			LOCTEXT("Museum3", "Under the dome there is room for one thing with a story. Choose a good one."),
		},
	};
	return Place < EGloamPlace::Count && Stage >= 1 && Stage <= 3 ? Lines[static_cast<int32>(Place)][Stage - 1] : FText();
}

FName GloamHarbourRafts::Pick(const FString& Mesh)
{
	static TMap<FString, bool> Known;               // the disk is asked once for each name
	const auto Exists = [](const FString& Name)
	{
		if (const bool* Asked = Known.Find(Name)) { return *Asked; }
		return Known.Add(Name, FPackageName::DoesPackageExist(TEXT("/Game/Meshes/") + Name));
	};
	const FString Rich = Mesh + TEXT("_HD");
	const bool bRich = Exists(Rich);
	const bool bLight = Exists(Mesh);
	if (bRich && (!bLight || GloamQuality::Level() != GloamQuality::Small)) { return FName(*Rich); }
	return bLight ? FName(*Mesh) : FName();
}

EGloamPlace& GloamHarbourRafts::LookingAt() { return GloamHarbourRaftsLocal::PagePlace; }

void GloamHarbourRafts::LeaveFloor(AGloamGameMode* Mode, bool bGoingHome)
{
	if (!Mode || !Mode->GetWorld() || Mode->GetFloorInfo().Floor <= 0 || Mode->GetFloorInfo().IsMooring()) { return; }
	UGloamHarbour* Harbour = UGloamHarbour::Get(Mode);
	if (!Harbour) { return; }
	Harbour->ForgetLeft();
	if (!bGoingHome) { return; }
	for (TActorIterator<AGloamPickup> It(Mode->GetWorld()); It; ++It)
	{
		if (!It->IsActorBeingDestroyed()) { Harbour->NoteLeft(It->GetItem()); }
	}
}

// ---------------------------------------------------------------- The actor

AGloamHarbourRafts::AGloamHarbourRafts()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	BoardBlock = CreateDefaultSubobject<UBoxComponent>(TEXT("BoardBlock"));
	BoardBlock->SetupAttachment(Base);
	BoardBlock->SetBoxExtent(FVector(35.0, 90.0, 100.0), false);
	BoardBlock->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	BoardBlock->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	BoardBlock->SetGenerateOverlapEvents(false);
}

void AGloamHarbourRafts::Open(AGloamGameMode* InMode, AGloamMooring* InMooring)
{
	if (!InMode || !InMooring || !InMode->GetWorld()) { return; }
	if (AGloamHarbourRafts* Rafts = InMode->GetWorld()->SpawnActor<AGloamHarbourRafts>()) { Rafts->Begin(InMode, InMooring); }
}

void AGloamHarbourRafts::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamHarbour* Harbour = UGloamHarbour::Get(this)) { Harbour->OnChanged.Remove(Listening); }
	Super::EndPlay(Reason);
}

void AGloamHarbourRafts::Begin(AGloamGameMode* InMode, AGloamMooring* InMooring)
{
	Mode = InMode;
	Mooring = InMooring;
	UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	if (!Harbour) { return; }
	for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index)
	{
		const EGloamPlace Place = static_cast<EGloamPlace>(Index);
		UPointLightComponent* Lamp = NewObject<UPointLightComponent>(this);
		Lamp->SetupAttachment(Base);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetCastShadows(false);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(0.f);
		Lamp->SetAttenuationRadius(820.f);
		Lamp->SetLightColor(Place == EGloamPlace::Dock ? FLinearColor(0.75f, 0.86f, 1.f) : FLinearColor(1.f, 0.68f, 0.36f));
		Lamp->SetRelativeLocation(GloamHarbourRafts::PlaceAt(Place).TransformPosition(FVector(60.0, 0.0, 230.0)));
		Lamp->RegisterComponent();
		Lamps.Add(Lamp);
		Rebuild(Place);
		if (AGloamUsable* Look = Mode->PlaceUsable(EGloamUsable::Folk, GloamHarbourRafts::UseAt(Place)))
		{
			Look->OnUsed.BindUObject(this, &AGloamHarbourRafts::OnPlace, Place);
			Look->SetVerb(FText::Format(LOCTEXT("VerbLook", "Look at {0}"), GloamHarbour::Name(Place).ToLower()));
			Look->SetReach(230.f);
			if (!GloamFirsts::IsHere(this, EGloamFirst::Works)) { Look->SetReady(false); }
		}
	}

	// The noticeboard, where everything that grows is written down. It faces the camera and the fire.
	const FVector BoardAt = GloamHarbourRafts::BoardAt();
	const FRotator Facing(0.0, GloamConst::CameraYaw + 180.0, 0.0);
	const FName BoardMesh = GloamHarbourRafts::Pick(TEXT("SM_Harbour_Noticeboard"));
	const bool bOwn = !BoardMesh.IsNone();
	AddPiece(EGloamPlace::Count, 0, bOwn ? BoardMesh : FName(TEXT("SM_Moor_LensBench")), FTransform(Facing, BoardAt, FVector(bOwn ? 1.0 : 0.7)), EMotion::Still);
	BoardBlock->SetWorldLocationAndRotation(BoardAt + FVector(0.0, 0.0, 100.0), Facing);
	Mode->Flow.AddDisc(BoardAt, 80.f);
	if (AGloamUsable* Board = Mode->PlaceUsable(EGloamUsable::Folk, BoardAt))
	{
		Board->OnUsed.BindUObject(this, &AGloamHarbourRafts::OnBoard);
		Board->SetVerb(LOCTEXT("VerbBoard", "Read the noticeboard"));
		Board->SetReach(240.f);
		if (!GloamFirsts::IsHere(this, EGloamFirst::Works)) { Board->SetReady(false); }
	}
	if (Harbour->Stage(EGloamPlace::Kennel) >= 1)
	{
		const FName Kittens = GloamHarbourRafts::Pick(TEXT("SM_Harbour_Life_Kittens"));
		if (!Kittens.IsNone()) { AddPiece(EGloamPlace::Count, 0, Kittens, FTransform(FRotator(0.0, 200.0, 0.0), FVector(330.0, -620.0, 0.0)), EMotion::Still); }
		// The cats have names now.
		for (int32 Index = 0; Index < Mooring->CatJoints.Num(); ++Index)
		{
			UTextRenderComponent* Label = NewObject<UTextRenderComponent>(this);
			Label->SetupAttachment(Base);
			Label->SetMobility(EComponentMobility::Movable);
			Label->SetHorizontalAlignment(EHTA_Center);
			Label->SetVerticalAlignment(EVRTA_TextCenter);
			Label->SetWorldSize(17.f);
			Label->SetTextRenderColor(FColor(226, 190, 128));
			Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Label->SetCastShadow(false);
			Label->SetText(GloamHarbour::CatName(Index));
			Label->SetVisibility(false);
			Label->RegisterComponent();
			CatLabels.Add(Label);
		}
	}
	Listening = Harbour->OnChanged.AddUObject(this, &AGloamHarbourRafts::HarbourChanged);
}

int32 AGloamHarbourRafts::ShownStage(EGloamPlace Place) const
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	if (!Harbour) { return 0; }
	const int32* Seen = Harbour->Data().Seen.Find(Place);
	return FMath::Min(Seen ? *Seen : 0, Harbour->Stage(Place));
}

void AGloamHarbourRafts::AddPiece(EGloamPlace Place, int32 Step, FName Mesh, const FTransform& Rest, EMotion Motion)
{
	USceneComponent* Joint = NewObject<USceneComponent>(this);
	Joint->SetMobility(EComponentMobility::Movable);
	Joint->SetupAttachment(Base);
	Joint->RegisterComponent();
	const FTransform World = Place < EGloamPlace::Count ? Rest * GloamHarbourRafts::PlaceAt(Place) : Rest;
	Joint->SetRelativeTransform(World);
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetupAttachment(Joint);
	Part->RegisterComponent();
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Part, Mesh); }
	Joints.Add(Joint);
	Meshes.Add(Part);
	FPiece& Fact = Facts.AddDefaulted_GetRef();
	Fact.Place = Place;
	Fact.Step = Step;
	Fact.Motion = Motion;
	Fact.Rest = Rest;
}

void AGloamHarbourRafts::Rebuild(EGloamPlace Place)
{
	using namespace GloamHarbourRaftsLocal;
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	if (!Harbour) { return; }
	for (int32 Index = Facts.Num() - 1; Index >= 0; --Index)
	{
		if (Facts[Index].Place != Place) { continue; }
		if (Meshes[Index]) { Meshes[Index]->DestroyComponent(); }
		if (Joints[Index]) { Joints[Index]->DestroyComponent(); }
		Meshes.RemoveAt(Index);
		Joints.RemoveAt(Index);
		Facts.RemoveAt(Index);
	}
	const int32 Stage = Harbour->Stage(Place);
	bool bOwn[GloamHarbour::TopStage + 1] = {};
	for (int32 Step = 1; Step <= Stage; ++Step)
	{
		bOwn[Step] = !GloamHarbourRafts::Pick(FString::Printf(TEXT("SM_Harbour_%s%d"), *StaticEnum<EGloamPlace>()->GetNameStringByValue(static_cast<int64>(Place)), Step)).IsNone();
	}
	for (const FPieceRow& Row : PieceRows)
	{
		if (Row.Place != Place || Row.Step > Stage || (Row.Step == 0 && Stage > 0) || (Row.Step > 0 && Row.bOld == bOwn[Row.Step])) { continue; }
		const FName Mesh = Row.bOld ? FName(Row.Mesh) : GloamHarbourRafts::Pick(Row.Mesh);
		if (Mesh.IsNone()) { continue; }
		AddPiece(Place, Row.Step, Mesh, FTransform(FRotator(0.f, Row.Yaw, 0.f), Row.At, Row.Scale), static_cast<EMotion>(Row.Move));
	}
	if (Place == EGloamPlace::Museum && Stage >= 2) { AddCases(); }
	Built[GloamIndex(Place)] = Stage;
	BuiltShown = ShownKey(Harbour->Data());

	// What the hero has not seen rising yet stays under water until he comes near.
	const int32 Shown = ShownStage(Place);
	for (int32 Step = Shown + 1; Step <= Stage; ++Step) { SetRise(Place, Step, 0.f); }
	if (Lamps.IsValidIndex(GloamIndex(Place))) { Lamps[GloamIndex(Place)]->SetIntensity(Shown > 0 ? 16.f + 7.f * Shown : 0.f); }
}

void AGloamHarbourRafts::AddCases()
{
	using namespace GloamHarbourRaftsLocal;
	const FGloamHarbourSave& Harbour = UGloamHarbour::Get(this)->Data();
	const bool bSteps = !GloamHarbourRafts::Pick(TEXT("SM_Harbour_Museum2")).IsNone();
	const bool bStand = !GloamHarbourRafts::Pick(TEXT("SM_Harbour_Museum3_Stand")).IsNone();
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(CaseOrder)); ++Index)
	{
		// Three to the left and three to the right of the way in.
		const bool bBehind = Index >= 6;
		const double Side = bBehind ? (Index == 6 ? -250.0 : 250.0) : Index < 3 ? -250.0 + 72.0 * Index : 106.0 + 72.0 * (Index - 3);
		FVector At(bBehind ? 175.0 : 265.0, Side, 0.0);
		const FString Token = NameOfPart(CaseOrder[Index]);
		const FName Case = GloamHarbourRafts::Pick(TEXT("SM_Harbour_Case_") + Token);
		const bool bOwn = !Case.IsNone();
		FRotator Looks = FRotator::ZeroRotator;
		if (bOwn || bSteps)
		{
			// The drawn room has its steps for six along both sides, looking inward; the two later ones stand before them.
			const bool bRight = bBehind ? Index == 7 : Index >= 3;
			static const double Along[3] = { 44.0, 144.0, 238.0 };
			At = FVector(bBehind ? -60.0 : Along[Index % 3], bRight ? 306.0 : -306.0, bBehind ? 0.0 : 10.0);
			Looks.Yaw = bRight ? -90.0 : 90.0;
		}
		AddPiece(EGloamPlace::Museum, 2, bOwn ? Case : FName(TEXT("SM_Moor_Seat")), FTransform(Looks, At, bOwn ? One : FVector(0.9, 0.9, CaseHeight / 46.0)), EMotion::Still);
		if (!Harbour.Tokens.Contains(CaseOrder[Index])) { continue; }
		const FName Inside = GloamHarbourRafts::Pick(GloamParts::Mesh(CaseOrder[Index]).ToString());
		const FVector Lies = bOwn && !Inside.IsNone() ? At : At + FVector(0.0, 0.0, CaseHeight);
		AddPiece(EGloamPlace::Museum, 2, Inside.IsNone() ? GloamParts::StandIn(CaseOrder[Index]) : Inside, FTransform(Looks, Lies), Inside.IsNone() ? EMotion::Turn : EMotion::Still);
	}
	// Four stepped rows on each side. Preserve the outer forty cases and the eight
	// original showcases. The inner pair fits twelve smaller plinths on each side.
	const FName Plinth = GloamHarbourRafts::Pick(TEXT("SM_Harbour_Museum3_Stand"));
	int32 Slot = -1;
	for (int32 Index = GloamIndex(EGloamPart::KilnAnchor); Index < GloamCount<EGloamPart>(); ++Index)
	{
		const EGloamPart Token = static_cast<EGloamPart>(Index);
		if (GloamParts::GroupOf(Token) != GloamParts::EGroup::Boss) { continue; }
		++Slot;
		if (!Harbour.Tokens.Contains(Token)) { continue; }
		const bool bOuter = Slot < 40;
		const int32 Across = bOuter ? 10 : 12;
		const int32 Local = bOuter ? Slot : Slot - 40;
		const int32 Shelf = (bOuter ? 0 : 2) + Local / (Across * 2);
		const bool bRight = Local % (Across * 2) >= Across;
		static constexpr double Levels[] = { 90., 57., 39., 21. };
		static constexpr double Sides[] = { 199., 154., 111., 73. };
		if (Shelf >= UE_ARRAY_COUNT(Levels)) { continue; }
		const double Height = Levels[Shelf];
		const double Side = Sides[Shelf];
		const FRotator Looks(0.f, bRight ? -90.f : 90.f, 0.f);
		const FVector At((bOuter ? -20. : -38.) + (bOuter ? 32. : 28.) * (Local % Across), bRight ? Side : -Side, 0.);
		const double Width = bOuter ? 1. : 0.87;
		const FVector Scale = Plinth.IsNone() ? FVector(0.42 * Width, 0.42 * Width, Height / 46.) : FVector(0.375 * Width, 0.375 * Width, Height / 110.);
		AddPiece(EGloamPlace::Museum, 2, Plinth.IsNone() ? FName(TEXT("SM_Moor_Seat")) : Plinth, FTransform(Looks, At, Scale), EMotion::Still);
		const FName Inside = GloamHarbourRafts::Pick(GloamParts::Mesh(Token).ToString());
		AddPiece(EGloamPlace::Museum, 2, Inside.IsNone() ? GloamParts::StandIn(Token) : Inside,
			FTransform(Looks, At + FVector(0., 0., Height), FVector(0.65 * Width)), EMotion::Still);
	}
	if (Harbour.Stages.FindRef(EGloamPlace::Museum) >= 3 && Harbour.Hangs.IsValid())
	{
		AddPiece(EGloamPlace::Museum, 3, FName(TEXT("SM_LootSatchel")), FTransform(FRotator::ZeroRotator, bStand ? FVector(96.0, 0.0, 115.0) : FVector(210.0, 0.0, 112.0)), EMotion::Turn);
	}
}

void AGloamHarbourRafts::SetRise(EGloamPlace Place, int32 Step, float Share)
{
	using namespace GloamHarbourRaftsLocal;
	const float In = FMath::Clamp(Share, 0.f, 1.f);
	// Over the mark and back, like something that swims up and settles.
	const float Up = In >= 1.f ? 1.f : 1.f - FMath::Cos(In * UE_PI * 1.5f) * FMath::Pow(1.f - In, 1.4f);
	for (int32 Index = 0; Index < Facts.Num(); ++Index)
	{
		if (Facts[Index].Place != Place || Facts[Index].Step != Step || !Joints[Index]) { continue; }
		FTransform World = Facts[Index].Rest * GloamHarbourRafts::PlaceAt(Place);
		World.AddToTranslation(FVector(0.0, 0.0, -Dip * (1.f - Up)));
		Joints[Index]->SetRelativeTransform(World);
		if (Meshes[Index]) { Meshes[Index]->SetVisibility(In > 0.f); }
	}
}

void AGloamHarbourRafts::HarbourChanged()
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	if (!Harbour || ScenePlace != EGloamPlace::Count) { return; }
	for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index)
	{
		const EGloamPlace Place = static_cast<EGloamPlace>(Index);
		const bool bShown = Place == EGloamPlace::Museum && BuiltShown != GloamHarbourRaftsLocal::ShownKey(Harbour->Data());
		if (Built[Index] == Harbour->Stage(Place) && !bShown) { continue; }
		bTold &= Built[Index] >= Harbour->Stage(Place);
		Rebuild(Place);
	}
}

void AGloamHarbourRafts::OnPlace(AGloamUsable* Thing, AGloamWizard* Wizard, EGloamPlace Place)
{
	GloamHarbourRafts::LookingAt() = Place;
	OpenPage();
}

void AGloamHarbourRafts::OnBoard(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	OpenPage();
}

void AGloamHarbourRafts::OpenPage()
{
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::PageRustle); }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->OpenScreen(EGloamScreen::Harbour); }
}

// ---------------------------------------------------------------- Coming home

void AGloamHarbourRafts::Arrive()
{
	UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	UGloamUi* Ui = UGloamUi::Get(this);
	if (!Harbour || !Hero) { return; }

	static bool bSaidUnreadable = false;
	if (Ui && !bSaidUnreadable && (Harbour->WasUnreadable() || !Harbour->IsUsable()))
	{
		bSaidUnreadable = true;
		Ui->Toast(LOCTEXT("Unreadable", "The harbor's file could not be read. It was kept, and the harbor begins anew"), FLinearColor(1.f, 0.25f, 0.20f));
	}

	// Tobit has been diving while the hero fought.
	const FGuid Id = Hero->Data().Id;
	const FGloamHarbourGuest* Guest = Harbour->Data().Guests.Find(Id);
	const int32 KillsBefore = Guest ? Guest->KillsAtDive : 0;
	const int32 Kills = Hero->Data().Kills;
	if (Harbour->Stage(EGloamPlace::Dock) >= 2 && Kills - KillsBefore >= GloamHarbour::KillsForDive)
	{
		const FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Hero->Data().HeroSeed), HashCombine(GetTypeHash(Hero->Data().MooringVisits), 0xD17Eu))));
		const TArray<EGloamPart> Choices = GloamHarbour::DiveChoices(Hero->Data());
		EGloamPart Part = Harbour->Data().DiveFor;
		if (!Choices.Contains(Part) && Choices.Num() > 0) { Part = Choices[Rng.RandRange(0, Choices.Num() - 1)]; }
		const int32 Count = Rng.RandRange(2, 5);
		if (Part != EGloamPart::None)
		{
			Harbour->Change([&Id, Kills](FGloamHarbourSave& Data)
			{
				FGloamHarbourGuest& Mine = Data.Guests.FindOrAdd(Id);
				Mine.KillsAtDive = Kills;
				++Mine.Dives;
				return true;
			});
			Hero->Change([Part, Count](FGloamHeroSave& Data) { GloamParts::Add(Data, Part, Count); return true; });
			if (Ui) { Ui->Toast(FText::Format(LOCTEXT("Dive", "Tobit dived: {0} {1}"), Count, GloamParts::Name(Part)), GloamParts::Colour(Part)); }
			FGloamDeed Deed;
			Deed.What = EGloamDeed::PartFound;
			Deed.Part = Part;
			Deed.Count = Count;
			GloamDeeds::Tell(this, Deed);
		}
	}

	// The gull. The hero has the thing at once; the flight is only to look at.
	const FGloamItem Item = GloamHarbour::GullBrings(Harbour->Data()) ? Harbour->TakeFound() : FGloamItem();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Item.IsValid() || !Wizard) { return; }
	const bool bInPack = Hero->AddItem(Item);
	if (!bInPack) { Mode->DropItem(Item, Wizard->GetActorLocation()); }
	if (Ui)
	{
		Ui->Toast(FText::Format(bInPack ? LOCTEXT("GullPack", "A gull brings what you left behind: {0}") : LOCTEXT("GullDrop", "A gull drops {0} at your feet. The satchel is full"), FText::FromString(Item.Name)),
			GloamRarityColour(Item.Rarity));
	}
	GullJoint = NewObject<USceneComponent>(this);
	GullJoint->SetMobility(EComponentMobility::Movable);
	GullJoint->SetupAttachment(Base);
	GullJoint->RegisterComponent();
	UStaticMeshComponent* Bird = NewObject<UStaticMeshComponent>(this);
	Bird->SetMobility(EComponentMobility::Movable);
	Bird->SetupAttachment(GullJoint);
	Bird->RegisterComponent();
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Bird, TEXT("SM_CritterGull")); }
	GullAge = 0.f;
	GullFrom = GloamHarbourRafts::PlaceAt(EGloamPlace::Kennel).TransformPosition(FVector(-150.0, 0.0, 420.0));
	GullTo = Wizard->GetActorLocation() + FVector(0.0, 0.0, 110.0);
	GullJoint->SetRelativeLocation(GullFrom);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::GullCry, GullTo, 1.1f); }
}

void AGloamHarbourRafts::TickGull(float DeltaTime, const AGloamWizard& Wizard)
{
	using namespace GloamHarbourRaftsLocal;
	if (GullAge < 0.f || !GullJoint) { return; }
	const float Before = GullAge / GullSeconds;
	GullAge += DeltaTime;
	const float Part = GullAge / GullSeconds;
	if (Part >= 1.f)
	{
		GullJoint->SetVisibility(false, true);
		GullAge = -1.f;
		return;
	}
	// Down to the hero in the first half, up and away over the water in the second.
	const FVector Away = GullTo + FVector(-900.0, 1400.0, 900.0);
	const float In = Part < 0.5f ? FMath::InterpEaseInOut(0.f, 1.f, Part * 2.f, 1.6f) : FMath::InterpEaseIn(0.f, 1.f, (Part - 0.5f) * 2.f, 1.8f);
	const FVector From = Part < 0.5f ? GullFrom : GullTo;
	const FVector To = Part < 0.5f ? GullTo : Away;
	const FVector At = FMath::Lerp(From, To, In);
	GullJoint->SetRelativeLocationAndRotation(At, FRotator(12.0 * FMath::Sin(GullAge * 16.0), (To - From).Rotation().Yaw, 0.0));
	if (Before < 0.5f && Part >= 0.5f)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Feather, At, FVector::UpVector, 10, 160.f, 0.9f, 1.f);
			Fx->Cue(EGloamCue::Pickup, At);
		}
	}
}

// ---------------------------------------------------------------- Something has grown

void AGloamHarbourRafts::PlayNow(EGloamPlace Place)
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	if (!Harbour || Place >= EGloamPlace::Count || Harbour->Stage(Place) < 1) { return; }
	ScenePlace = Place;
	SceneStage = Harbour->Stage(Place);
	SceneAge = 0.f;
	SceneBeat = 0;
	SetRise(Place, SceneStage, 0.f);
}

void AGloamHarbourRafts::TickScene(float DeltaTime, const AGloamWizard& Wizard)
{
	using namespace GloamHarbourRaftsLocal;
	UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	UGloamUi* Ui = UGloamUi::Get(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Harbour || !Ui) { return; }
	const bool bQuiet = !Ui->IsPlayBlocked();
	QuietFor = bQuiet ? QuietFor + DeltaTime : 0.f;

	if (ScenePlace == EGloamPlace::Count)
	{
		if (QuietFor < 1.6f) { return; }
		double Nearest = SeeReach;
		EGloamPlace Waiting = EGloamPlace::Count;
		for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index)
		{
			const EGloamPlace Place = static_cast<EGloamPlace>(Index);
			if (Harbour->Stage(Place) <= ShownStage(Place)) { continue; }
			if (!bTold && GloamFirsts::IsHere(this, EGloamFirst::Works))
			{
				bTold = true;
				Ui->Toast(FText::Format(LOCTEXT("News", "Hammering over the water: something is new at {0}"), GloamHarbour::Name(Place).ToLower()), FLinearColor(1.f, 0.58f, 0.22f));
				if (Fx) { Fx->Cue(EGloamCue::SmashWood, FMath::Lerp(Wizard.GetActorLocation(), GloamHarbourRafts::UseAt(Place), 0.4), 1.5f); }
			}
			const double Far = FVector::Dist2D(Wizard.GetActorLocation(), GloamHarbourRafts::UseAt(Place));
			if (Far < Nearest) { Nearest = Far; Waiting = Place; }
		}
		if (Waiting == EGloamPlace::Count) { return; }
		ScenePlace = Waiting;
		SceneStage = ShownStage(Waiting) + 1;           // one stage after the other, if two have come at once
		SceneAge = 0.f;
		SceneBeat = 0;
		return;
	}

	const FTransform Place = GloamHarbourRafts::PlaceAt(ScenePlace);
	const FVector Middle = Place.GetLocation();
	SceneAge += DeltaTime;
	SetRise(ScenePlace, SceneStage, (SceneAge - 0.2f) / RiseSeconds);
	constexpr float Beats[] = { 0.2f, 0.62f, 1.0f, 1.32f, 1.7f, 2.3f };
	while (SceneBeat < static_cast<int32>(UE_ARRAY_COUNT(Beats)) && SceneAge >= Beats[SceneBeat])
	{
		const int32 Beat = SceneBeat++;
		if (Beat < 4 && Fx)
		{
			// Four blows of a hammer, each at another corner, and water that runs off.
			const FVector Corner = Place.TransformPosition(FVector(Beat % 2 == 0 ? 230.0 : -200.0, Beat < 2 ? -200.0 : 200.0, 20.0));
			Fx->Cue(EGloamCue::SmashWood, Corner, 1.35f + 0.08f * Beat);
			Fx->Motes(EGloamMote::Splash, Corner - FVector(0.0, 0.0, 40.0), FVector::UpVector, 26, 330.f, 0.6f, 1.3f);
			Fx->Motes(EGloamMote::Splinter, Corner, FVector::UpVector, 8, 260.f, 0.7f, 0.8f);
		}
		else if (Beat == 4)
		{
			if (Fx)
			{
				Fx->Cue(EGloamCue::GullCry, Middle + FVector(0.0, 0.0, 300.0), 1.15f);
				Fx->Cue(EGloamCue::BountyDone, Middle);
				Fx->Motes(EGloamMote::Feather, Middle + FVector(0.0, 0.0, 260.0), FVector::UpVector, 22, 300.f, 0.9f, 1.1f);
				Fx->Motes(EGloamMote::Glint, Middle + FVector(0.0, 0.0, 120.0), FVector::UpVector, 40, 380.f, 0.9f, 1.3f, FLinearColor(1.f, 0.7f, 0.35f));
			}
			for (auto& Gull : Mooring->Gulls) { Gull.High += 240.0; }       // they go up and come down again, see Tick
			if (Lamps.IsValidIndex(GloamIndex(ScenePlace))) { Lamps[GloamIndex(ScenePlace)]->SetIntensity(16.f + 7.f * SceneStage); }
			Ui->Banner(GloamHarbour::Name(ScenePlace), GloamHarbour::StageName(ScenePlace, SceneStage));
		}
		else if (Beat == 5)
		{
			const FName Heard(*FString::Printf(TEXT("%s%d"), *StaticEnum<EGloamPlace>()->GetNameStringByValue(static_cast<int64>(ScenePlace)), SceneStage));
			if (AGloamMooringPerson* Person = Mooring->PersonOf(GloamHarbourRafts::SpeakerOf(ScenePlace))) { Mooring->Say(Person, GloamHarbourRafts::LineFor(ScenePlace, SceneStage)); }
			const EGloamPlace Done = ScenePlace;
			const int32 Stage = SceneStage;
			SetRise(Done, Stage, 1.f);
			Harbour->Change([&](FGloamHarbourSave& Data)
			{
				int32& Seen = Data.Seen.FindOrAdd(Done);
				Seen = FMath::Max(Seen, Stage);
				Data.HeardLines.AddUnique(Heard);
				return true;
			});
			ScenePlace = EGloamPlace::Count;
			QuietFor = 0.f;
			HarbourChanged();                          // whatever was built while this one rose
			return;
		}
	}
}

void AGloamHarbourRafts::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	using namespace GloamHarbourRaftsLocal;
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Mode || !Mooring || !Wizard || !Mode->IsFloorReady()) { return; }
	if (!bArrived)
	{
		bArrived = true;
		Arrive();
	}
	Clock += DeltaTime;
	TickScene(DeltaTime, *Wizard);
	TickGull(DeltaTime, *Wizard);

	// What moves by itself. The one that is rising is left to its scene.
	for (int32 Index = 0; Index < Facts.Num(); ++Index)
	{
		const FPiece& Fact = Facts[Index];
		if (Fact.Motion == EMotion::Still || !Joints[Index] || (Fact.Place == ScenePlace && Fact.Step == SceneStage) || (Meshes[Index] && !Meshes[Index]->IsVisible())) { continue; }
		FTransform Now = Fact.Rest;
		const double Phase = Index * 1.7;
		switch (Fact.Motion)
		{
		case EMotion::Sway:
			Now.AddToTranslation(FVector(0.0, 0.0, 5.0 * FMath::Sin(Clock * 0.9 + Phase)));
			Now.SetRotation(FQuat(FRotator(1.6 * FMath::Sin(Clock * 0.7 + Phase), 0.0, 2.2 * FMath::Sin(Clock * 0.83 + Phase))) * Now.GetRotation());
			break;
		case EMotion::Turn:
			Now.SetRotation(FQuat(FVector::UpVector, FMath::Fmod(Clock * 0.6 + Phase, UE_DOUBLE_TWO_PI)));
			break;
		case EMotion::Swing:
			Now.SetRotation(FQuat(FVector::UpVector, 0.45 * FMath::Sin(Clock * 0.23)) * Now.GetRotation());
			break;
		case EMotion::Gate:
		{
			const double Far = FVector::Dist2D(Wizard->GetActorLocation(), GloamHarbourRafts::UseAt(EGloamPlace::Kennel));
			const double Ajar = FMath::Clamp((700.0 - Far) / 400.0, 0.0, 1.0);
			Now.SetRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(95.0 * Ajar)) * Now.GetRotation());
			break;
		}
		default: break;
		}
		Joints[Index]->SetRelativeTransform(Fact.Place < EGloamPlace::Count ? Now * GloamHarbourRafts::PlaceAt(Fact.Place) : Now);
	}

	// Gulls that were startled come down to where they always fly.
	for (int32 Index = 0; Index < Mooring->Gulls.Num(); ++Index)
	{
		const double Usual = 430.0 + 90.0 * Index;
		double& High = Mooring->Gulls[Index].High;
		if (High > Usual) { High = FMath::Max(Usual, High - 45.0 * DeltaTime); }
	}

	const FRotator ToCamera(-GloamConst::CameraPitch, GloamConst::CameraYaw + 180.f, 0.f);
	for (int32 Index = 0; Index < CatLabels.Num(); ++Index)
	{
		const USceneComponent* Cat = Mooring->CatJoints.IsValidIndex(Index) ? Mooring->CatJoints[Index].Get() : nullptr;
		if (!Cat || !CatLabels[Index]) { continue; }
		const bool bNear = FVector::DistSquared2D(Cat->GetComponentLocation(), Wizard->GetActorLocation()) < FMath::Square(420.0);
		if (CatLabels[Index]->IsVisible() != bNear) { CatLabels[Index]->SetVisibility(bNear); }
		if (bNear) { CatLabels[Index]->SetWorldLocationAndRotation(Cat->GetComponentLocation() + FVector(0.0, 0.0, 58.0), ToCamera); }
	}
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamHarbourRaftsLocal
{
	EGloamPlace PlaceNamed(const TArray<FString>& Args)
	{
		for (int32 Index = 0; Args.Num() > 0 && Index < GloamCount<EGloamPlace>(); ++Index)
		{
			if (StaticEnum<EGloamPlace>()->GetNameStringByValue(Index).Equals(Args[0], ESearchCase::IgnoreCase)) { return static_cast<EGloamPlace>(Index); }
		}
		return EGloamPlace::Count;
	}

	void StandAt(const TArray<FString>& Args, UWorld* World)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Wizard || !Mode || !Mode->GetFloorInfo().IsMooring()) { return; }
		const EGloamPlace Place = PlaceNamed(Args);
		const FVector Board = GloamHarbourRafts::BoardAt() - FVector(120.0, 120.0, 0.0);
		const FVector Spot = Place < EGloamPlace::Count ? GloamHarbourRafts::UseAt(Place) : Board;
		const FVector Inside = Place < EGloamPlace::Count ? Spot - GloamHarbourRafts::PlaceAt(Place).GetRotation().RotateVector(FVector(-60.0, 0.0, 0.0)) : Spot;
		Wizard->SetActorLocation(FVector(Inside.X, Inside.Y, Wizard->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	}

	void PlayScene(const TArray<FString>& Args, UWorld* World)
	{
		for (TActorIterator<AGloamHarbourRafts> It(World); It; ++It) { It->PlayNow(PlaceNamed(Args)); }
	}

	void LeaveThing(const TArray<FString>& Args, UWorld* World)
	{
		// Something for the gull: the best thing of the pack counts as left behind. The hero keeps nothing twice, so it leaves the pack.
		UGloamHarbour* Harbour = UGloamHarbour::Get(World);
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Harbour || !Hero || !Mode) { return; }
		int32 Best = INDEX_NONE;
		for (int32 Index = 0; Index < Hero->Data().Pack.Num(); ++Index)
		{
			const FGloamItem& Item = Hero->Data().Pack[Index];
			if (Item.IsValid() && !Item.bLocked && (Best == INDEX_NONE || GloamRarityRank(Item.Rarity) > GloamRarityRank(Hero->Data().Pack[Best].Rarity))) { Best = Index; }
		}
		if (Best != INDEX_NONE) { Mode->DropItem(Hero->TakeFromPack(Best), AGloamWizard::Find(World) ? AGloamWizard::Find(World)->GetActorLocation() : FVector::ZeroVector); }
	}

	FAutoConsoleCommandWithWorldAndArgs GotoCommand(TEXT("Gloam.Harbour.Goto"), TEXT("Gloam.Harbour.Goto <Garden|Kennel|Dock|Museum|Board>: stands the hero before it, at the Mooring."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&StandAt));
	FAutoConsoleCommandWithWorldAndArgs SceneCommand(TEXT("Gloam.Harbour.Scene"), TEXT("Gloam.Harbour.Scene <place>: plays the scene of its present stage again."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PlayScene));
	FAutoConsoleCommandWithWorldAndArgs LeaveCommand(TEXT("Gloam.Harbour.Leave"), TEXT("Drops the best thing of the pack on this floor, for the gull to bring."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&LeaveThing));
}
#endif

#undef LOCTEXT_NAMESPACE
