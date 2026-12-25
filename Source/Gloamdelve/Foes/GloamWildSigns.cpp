#include "Foes/GloamWildSigns.h"

#include "Foes/GloamWild.h"
#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamHarbour.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"

namespace GloamWildSignsLocal
{
	constexpr float FoundWithin = 190.f;
	constexpr float GlintsWithin = 1100.f;

	static_assert(GloamWildRules::NumSorts * GloamWildRules::SignsEach <= 64, "KeepFound needs more bits now");
	uint64 BitOf(GloamWildRules::ESort Sort, int32 Which) { return 1ull << (static_cast<int32>(Sort) * GloamWildRules::SignsEach + Which); }

	enum class EShape : uint8 { Track, Heap, One };        // a line that leads to the nest, some pieces in a heap, a single thing

	// All of these are parts that the game has already. A mesh of its own can take the place of any of them by its name.
	struct FLook
	{
		const TCHAR* Mesh;
		EShape Shape;
		int32 Count;
		float X, Y, Z;                      // scale
		float Pitch;
	};
	constexpr FLook Looks[GloamWildRules::NumSorts][GloamWildRules::SignsEach] = {
		{ { TEXT("SM_SiltMound"), EShape::Track, 7, 0.13f, 0.10f, 0.07f, 0.f }, { TEXT("SM_CantorReed"), EShape::Heap, 6, 0.5f, 0.4f, 0.32f, 86.f }, { TEXT("SM_KelpMane"), EShape::One, 1, 0.7f, 0.7f, 0.35f, 0.f } },
		{ { TEXT("SM_CrabShell"), EShape::One, 1, 0.55f, 0.55f, 0.5f, 172.f }, { TEXT("SM_SiltMound"), EShape::Track, 6, 0.22f, 0.03f, 0.05f, 0.f }, { TEXT("SM_WizLantern"), EShape::One, 1, 0.6f, 0.6f, 0.6f, 82.f } },
		{ { TEXT("SM_SiltMound"), EShape::Track, 5, 0.42f, 0.13f, 0.12f, 0.f }, { TEXT("SM_EeletTail"), EShape::Heap, 5, 0.9f, 0.9f, 0.9f, 0.f }, { TEXT("SM_EelFrill"), EShape::One, 1, 0.7f, 0.8f, 0.25f, 0.f } },
		{ { TEXT("SM_MothHindwing"), EShape::Heap, 3, 0.6f, 0.6f, 0.6f, 0.f }, { TEXT("SM_MothWing"), EShape::Heap, 5, 0.45f, 0.45f, 0.5f, 0.f }, { TEXT("SM_MothFeeler"), EShape::Heap, 6, 0.9f, 0.9f, 0.9f, 0.f } },
		{ { TEXT("SM_RayTip"), EShape::Heap, 4, 0.8f, 1.1f, 0.2f, 0.f }, { TEXT("SM_RayTip"), EShape::Track, 7, 0.2f, 0.2f, 0.2f, 0.f }, { TEXT("SM_RayHorn"), EShape::One, 1, 1.2f, 1.2f, 1.2f, 0.f } },
		{ { TEXT("SM_SiltMound"), EShape::Heap, 7, 0.08f, 0.2f, 0.06f, 0.f }, { TEXT("SM_JellyThread"), EShape::Heap, 5, 0.6f, 0.6f, 0.7f, 87.f }, { TEXT("SM_JellyBell"), EShape::One, 1, 0.35f, 0.35f, 0.3f, 0.f } },
		{ { TEXT("SM_SiltMound"), EShape::Track, 6, 0.2f, 0.15f, 0.14f, 0.f }, { TEXT("SM_KelpArm"), EShape::Heap, 6, 0.6f, 0.6f, 1.2f, 84.f }, { TEXT("SM_BoarTail"), EShape::Heap, 3, 0.9f, 1.5f, 0.6f, 0.f } },
		{ { TEXT("SM_EeletFin"), EShape::Heap, 9, 0.6f, 0.6f, 0.7f, 0.f }, { TEXT("SM_NacreShell"), EShape::One, 1, 0.14f, 0.05f, 0.14f, 80.f }, { TEXT("SM_EeletFin"), EShape::Track, 7, 0.7f, 0.7f, 0.7f, 0.f } },
		{ { TEXT("SM_MothBody"), EShape::Heap, 3, 0.7f, 0.9f, 0.8f, 0.f }, { TEXT("SM_OwlTip"), EShape::One, 1, 0.8f, 0.45f, 0.5f, 0.f }, { TEXT("SM_OwlTail"), EShape::Track, 4, 0.4f, 0.12f, 0.4f, 0.f } },
		{ { TEXT("SM_SiltMound"), EShape::Track, 7, 0.17f, 0.04f, 0.05f, 0.f }, { TEXT("SM_HeronWing"), EShape::One, 1, 0.6f, 0.5f, 0.3f, 78.f }, { TEXT("SM_EeletHead"), EShape::Track, 5, 0.9f, 0.9f, 0.9f, 0.f } },
		{ { TEXT("SM_SiltMound"), EShape::Track, 9, 0.08f, 0.06f, 0.05f, 0.f }, { TEXT("SM_EeletFin"), EShape::Heap, 8, 0.4f, 0.35f, 0.8f, 0.f }, { TEXT("SM_SiltMound"), EShape::One, 1, 0.5f, 0.5f, 0.9f, 0.f } },
	};
}

AGloamWildSigns::AGloamWildSigns()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

void AGloamWildSigns::Shapes(TArray<const TCHAR*>& Out)
{
	for (const auto& Sort : GloamWildSignsLocal::Looks)
	{
		for (const GloamWildSignsLocal::FLook& Look : Sort)
		{
			if (!Out.ContainsByPredicate([&Look](const TCHAR* Known) { return FCString::Strcmp(Known, Look.Mesh) == 0; })) { Out.Add(Look.Mesh); }
		}
	}
}

void AGloamWildSigns::Put(FName Mesh, const FTransform& Where)
{
	int32 Place = SheetNames.IndexOfByKey(Mesh);
	if (Place == INDEX_NONE)
	{
		UGloamAssets* Assets = UGloamAssets::Get(this);
		const FGloamMesh Known = Assets ? Assets->Find(Mesh) : FGloamMesh();
		UInstancedStaticMeshComponent* Set = nullptr;
		if (Known.Mesh)
		{
			Set = NewObject<UInstancedStaticMeshComponent>(this);
			Set->SetMobility(EComponentMobility::Movable);
			Set->SetupAttachment(Base);
			Set->SetStaticMesh(Known.Mesh);
			if (Known.Material) { Set->SetMaterial(0, Known.Material); }
			Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Set->SetGenerateOverlapEvents(false);
			Set->SetCanEverAffectNavigation(false);
			Set->SetCastShadow(false);
			Set->SetCullDistances(2600, 3000);
			Set->RegisterComponent();
		}
		Place = SheetNames.Add(Mesh);
		Sheets.Add(Set);
		Fixes.Add(Known.Fix);
	}
	if (UInstancedStaticMeshComponent* Set = Sheets[Place]) { Set->AddInstance(Fixes[Place] * Where, true); }
}

void AGloamWildSigns::Lay(AGloamGameMode& Mode, const GloamWildRules::FGround& Ground, const TArray<int32>& RoomOf, const TArray<GloamWildRules::FNest>& Nests, uint64 Known)
{
	using namespace GloamWildSignsLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	if (Nests.Num() == 0 || RoomOf.Num() < Ground.Wide * Ground.High) { return; }
	GloamWildRules::FSign Out[GloamWildRules::MostSigns];
	const uint32 Seed = HashCombine(static_cast<uint32>(Info.Seed), 0x516Eu);
	const int32 Count = GloamWildRules::LaySigns(Ground, RoomOf.GetData(), Nests.GetData(), Nests.Num(), Seed, Out);
	FRandomStream Rng(static_cast<int32>(Seed));

	for (int32 i = 0; i < Count; ++i)
	{
		const GloamWildRules::FSign& Sign = Out[i];
		const FVector Middle = Info.CellToWorld(FIntPoint(Sign.CellX, Sign.CellY)) + FVector(Rng.FRandRange(-90.f, 90.f), Rng.FRandRange(-90.f, 90.f), 0.0);
		const GloamWildRules::FNest& Nest = Nests[Sign.Nest];
		// A track leads the right way. That is what it is for.
		const FVector To = Info.CellToWorld(FIntPoint(Nest.CellX, Nest.CellY)) - Middle;
		const float Yaw = static_cast<float>(To.Rotation().Yaw);
		const FVector Way = To.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		const FVector Side(-Way.Y, Way.X, 0.0);
		const FLook& Look = Looks[static_cast<int32>(Sign.Sort)][Sign.Which];
		for (int32 Piece = 0; Piece < Look.Count; ++Piece)
		{
			FVector At = Middle;
			FRotator Turn(Look.Pitch, Yaw, 0.f);
			if (Look.Shape == EShape::Track) { At += Way * (Piece - Look.Count * 0.5f) * 38.0 + Side * (Piece % 2 == 0 ? 9.0 : -9.0); }
			else
			{
				Turn.Yaw = Rng.FRandRange(0.f, 360.f);
				if (Look.Shape == EShape::Heap) { At += FVector(Rng.FRandRange(-34.f, 34.f), Rng.FRandRange(-34.f, 34.f), 0.0); }
			}
			At.Z = 3.0;
			Put(Look.Mesh, FTransform(Turn, At, FVector(Look.X, Look.Y, Look.Z) * Rng.FRandRange(0.85f, 1.15f)));
		}
		FLaid& New = Signs.AddDefaulted_GetRef();
		New.Sort = Sign.Sort;
		New.Which = Sign.Which;
		New.At = Middle;
		New.bFound = (Known & BitOf(Sign.Sort, Sign.Which)) != 0;
		if (New.bFound)
		{
			++Found;
			Told |= 1u << static_cast<uint32>(Sign.Sort);
		}
	}
}

uint64 AGloamWildSigns::KeepFound() const
{
	uint64 Out = 0;
	for (const FLaid& One : Signs) { if (One.bFound) { Out |= GloamWildSignsLocal::BitOf(One.Sort, One.Which); } }
	return Out;
}

void AGloamWildSigns::Find(FLaid& Sign)
{
	Sign.bFound = true;
	++Found;
	const uint32 Bit = 1u << static_cast<uint32>(Sign.Sort);
	const FText Words = FText::FromString(ANSI_TO_TCHAR(GloamWildRules::SignText(Sign.Sort, Sign.Which)));
	// The words once for a kind on a floor; the rest is for whoever looks into the book.
	if ((Told & Bit) == 0)
	{
		Told |= Bit;
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(Words, FLinearColor(0.62f, 0.86f, 0.72f)); }
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::PageRustle, Sign.At, 1.1f); }
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	UGloamHarbour* Harbour = Game && !Game->IsLent() ? UGloamHarbour::Get(this) : nullptr;      // a lent hero writes nothing
	const FName Page = GloamFieldBook::IdOf(UGloamWild::KindOf(Sign.Sort));
	if (!Harbour || Page.IsNone()) { return; }
	Harbour->Change([Page](FGloamHarbourSave& Data)
	{
		// Step stays 0 until it has been met: the page says "signs found" and no more.
		int32& Seen = Data.Pages.FindOrAdd(Page).Signs;
		if (Seen >= 100000) { return false; }
		++Seen;
		return true;
	});
}

void AGloamWildSigns::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero || !Hero->IsUp() || Found >= Signs.Num()) { return; }
	const FVector Here = Hero->GetActorLocation();
	GlintIn -= DeltaTime;
	const bool bGlint = GlintIn <= 0.f;
	if (bGlint) { GlintIn = 1.7f; }
	for (FLaid& Sign : Signs)
	{
		if (Sign.bFound) { continue; }
		const double Far = FVector::DistSquared2D(Here, Sign.At);
		if (Far < FMath::Square(GloamWildSignsLocal::FoundWithin)) { Find(Sign); }
		else if (bGlint && Far < FMath::Square(GloamWildSignsLocal::GlintsWithin))
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Glint, Sign.At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 2, 40.f, 0.6f, 0.8f, FLinearColor(0.6f, 0.9f, 0.7f)); }
		}
	}
}
