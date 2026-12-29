#include "GloamDream.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBossBody.h"
#include "GloamBrain.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Rules/GloamChart.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamDreamLocal
{
	enum EOwnMark : int32 { Ray = 1, Burst = 2 };           // below those of GloamBossMoods

	constexpr int32 ThingCount = 5;
	constexpr int32 RoomCount = 8;
	constexpr float RoomAway = 880.f;
	constexpr float RoomHigh = 235.f;           // over everybody's head: these are no things to bump into

	constexpr float ChooseSeconds = 7.f;
	constexpr float PlayPause = 24.f;
	constexpr float RingAway = 560.f;
	constexpr float BareSeconds = 4.2f;
	constexpr float BareHurt = 1.6f;            // blows count this much more
	constexpr float LostSeconds = 2.8f;
	constexpr float LostHurt = 1.35f;
	constexpr float ShadeHealth = 26.f;
	constexpr int32 MostMist = 5;

	constexpr int32 MostShades = 5;             // in the last third; with the Dream itself six
	constexpr float RayHalf = 55.f;
	constexpr float RayFuse = 1.5f;
	constexpr float BurstRadius = 150.f;
	constexpr float BurstFuse = 1.2f;
	using namespace GloamFair;
	// All rays meet at the hero. Between six of them there is always one gap of 60 degrees or more: twice the width to its middle.
	static_assert(RayFuse >= Needs(OutOfLine(RayHalf) * 2.f), "Rays: 152 to the middle of the widest gap, 0.80 of 1.50 s");
	static_assert(BurstFuse >= Needs(OutOfCircle(BurstRadius)), "What a wrong one leaves: 160, 0.82 of 1.20 s");

	// The body, joint by joint: Docs/ART_V4B.md. Old pieces stand in for it: robes of the Chime Tender, arms of the Bell Jelly.
	const GloamBossBody::FPiece Pieces[] =
	{
		{ TEXT("Body"), TEXT("SM_Dream_Body"), false, TEXT("SM_ChimeRobe"), FVector(0.0, 0.0, -20.0), FRotator::ZeroRotator, FVector(1.5, 1.8, 1.15) },
		{ TEXT("HangSkirt"), TEXT("SM_Dream_Skirt"), false, TEXT("SM_ChimeRobe"), FVector(0.0, 0.0, -190.0), FRotator::ZeroRotator, FVector(2.3, 2.3, 1.6) },
		{ TEXT("Head"), TEXT("SM_Dream_Hood"), false, TEXT("SM_ChimeHead"), FVector(-4.0, 0.0, -4.0), FRotator::ZeroRotator, FVector(2.2, 2.5, 2.0) },
		{ TEXT("Heart"), TEXT("SM_Dream_Heart"), false, TEXT("SM_NacrePearl"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.5) },
		{ TEXT("Face"), TEXT("SM_Dream_Face"), false, TEXT("SM_ChimeHead"), FVector(4.0, 0.0, -22.0), FRotator::ZeroRotator, FVector(0.8, 1.2, 1.2) },
		{ TEXT("ArmL"), TEXT("SM_Dream_Sleeve"), true, TEXT("SM_ChimeArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(2.1, 2.1, 1.2) },
		{ TEXT("ArmR"), TEXT("SM_Dream_Sleeve"), false, TEXT("SM_ChimeArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(2.1, 2.1, 1.2) },
		{ TEXT("ElbowL"), TEXT("SM_Dream_Cuff"), true, TEXT("SM_ChimeArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.7, 1.7, 1.28) },
		{ TEXT("ElbowR"), TEXT("SM_Dream_Cuff"), false, TEXT("SM_ChimeArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.7, 1.7, 1.28) },
		{ TEXT("WristL"), TEXT("SM_Dream_Hand"), true, TEXT("SM_JellyArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.1, 1.1, 0.8) },
		{ TEXT("WristR"), TEXT("SM_Dream_Hand"), false, TEXT("SM_JellyArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.1, 1.1, 0.8) },
		{ TEXT("SpinMist1"), TEXT("SM_Dream_MistA"), false, TEXT("SM_FxDisc"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(3.2, 3.2, 1.0) },
		{ TEXT("SpinMist2"), TEXT("SM_Dream_MistB"), false, TEXT("SM_FxDisc"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(2.3, 2.3, 1.0) },
		{ TEXT("Tail1"), TEXT("SM_Dream_TrailA"), false, TEXT("SM_JellyArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.0, 1.0, 2.0) },
		{ TEXT("Tail2"), TEXT("SM_Dream_TrailB"), false, TEXT("SM_JellyArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.0, 1.0, 2.4) },
		{ TEXT("Tail3"), TEXT("SM_Dream_TrailA"), false, TEXT("SM_JellyArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.0, 1.0, 2.0) },
		{ TEXT("Tail4"), TEXT("SM_Dream_TrailB"), false, TEXT("SM_JellyArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.0, 1.0, 2.4) },
		{ TEXT("Tail5"), TEXT("SM_Dream_TrailA"), false, TEXT("SM_JellyArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.0, 1.0, 2.0) },
		{ TEXT("Tail6"), TEXT("SM_Dream_TrailB"), false, TEXT("SM_JellyArm"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.0, 1.0, 2.4) },
	};

	struct FThing { const TCHAR* Own; const TCHAR* Old; float Scale; };
	const FThing Things[ThingCount] =
	{
		{ TEXT("SM_Dream_Book"), TEXT("SM_BookPile"), 0.9f },
		{ TEXT("SM_Dream_Lamp"), TEXT("SM_FxLamp"), 1.3f },
		{ TEXT("SM_Dream_Bow"), TEXT("SM_JellyArm"), 1.3f },
		{ TEXT("SM_Dream_Door"), TEXT("SM_TallMirror"), 0.45f },
		{ TEXT("SM_Dream_Clock"), TEXT("SM_FxOrreryBall"), 1.4f },
	};

	// Four things by which a region is known at once.
	void LandmarksOf(EGloamBiome Biome, const TCHAR* (&Out)[4])
	{
		const auto Set = [&Out](const TCHAR* A, const TCHAR* B, const TCHAR* C, const TCHAR* D)
		{
			Out[0] = A;
			Out[1] = B;
			Out[2] = C;
			Out[3] = D;
		};
		switch (Biome)
		{
		case EGloamBiome::KelpGardens:  Set(TEXT("SM_Kelp_Tall"), TEXT("SM_Kelp_Light"), TEXT("SM_Kelp_Big"), TEXT("SM_Kelp_Low")); break;
		case EGloamBiome::BoilerDeeps:  Set(TEXT("SM_Boiler_Tall"), TEXT("SM_Boiler_Light"), TEXT("SM_Boiler_Big"), TEXT("SM_Boiler_Low")); break;
		case EGloamBiome::GlassReef:    Set(TEXT("SM_Reef_Tall"), TEXT("SM_Reef_Light"), TEXT("SM_Reef_Big"), TEXT("SM_Reef_Low")); break;
		case EGloamBiome::StarVault:    Set(TEXT("SM_Star_Tall"), TEXT("SM_Star_Light"), TEXT("SM_Star_Big"), TEXT("SM_Star_Low")); break;
		case EGloamBiome::InkArchive:   Set(TEXT("SM_Ink_Tall"), TEXT("SM_Ink_Light"), TEXT("SM_Ink_Big"), TEXT("SM_Ink_Low")); break;
		case EGloamBiome::FrostedPumps: Set(TEXT("SM_Frost_Tall"), TEXT("SM_Frost_Light"), TEXT("SM_Frost_Big"), TEXT("SM_Frost_Low")); break;
		case EGloamBiome::Town:         Set(TEXT("SM_Town_Tall"), TEXT("SM_Town_Light"), TEXT("SM_Town_Big"), TEXT("SM_Town_Low")); break;
		case EGloamBiome::Maw:          Set(TEXT("SM_Maw_Tall"), TEXT("SM_Maw_Light"), TEXT("SM_Maw_Big"), TEXT("SM_Maw_Low")); break;
		case EGloamBiome::Salt:         Set(TEXT("SM_Salt_Tall"), TEXT("SM_Salt_Light"), TEXT("SM_Salt_Big"), TEXT("SM_Salt_Low")); break;
		case EGloamBiome::Rootwell:     Set(TEXT("SM_Root_Tall"), TEXT("SM_Root_Light"), TEXT("SM_Root_Big"), TEXT("SM_Root_Low")); break;
		default:                        Set(TEXT("SM_Halls_Statue"), TEXT("SM_Halls_Bookcase"), TEXT("SM_Halls_Table"), TEXT("SM_Halls_Urn")); break;
		}
	}

	void Shown(UStaticMeshComponent* Part, bool bOn)
	{
		if (Part && Part->GetVisibleFlag() != bOn) { Part->SetVisibility(bOn); }
	}

	const FLinearColor Pale(0.78f, 0.74f, 0.9f);
}

AGloamDream::AGloamDream(const FObjectInitializer& Init) : Super(Init) { FarLimit = 520.f; }

void AGloamDream::BuildFigure(UGloamPuppet& Doll, float Speed, bool bShadow)
{
	using namespace GloamDreamLocal;
	Doll.SetGait(EGloamGait::Float, 200.f, FMath::Max(Speed, 100.f));
	Doll.Style.LeanShare = 0.7f;
	Doll.Style.Breath = 2.2f;
	Doll.Style.Bend = 0.8f;
	Doll.Style.Twist = 0.6f;
	Doll.Style.HeadYaw = 50.f;
	Doll.Style.Loose = 0.2f;
	const auto Joint = [&Doll](const TCHAR* Name, const TCHAR* Parent, const FVector& At, const FRotator& Rest = FRotator::ZeroRotator)
	{
		Doll.AddJoint(FName(Name), Parent ? FName(Parent) : FName(NAME_None), At, Rest);
	};
	Joint(TEXT("Body"), nullptr, FVector(0.0, 0.0, 250.0));
	Joint(TEXT("HangSkirt"), TEXT("Body"), FVector(0.0, 0.0, -20.0));
	Joint(TEXT("Head"), TEXT("Body"), FVector(14.0, 0.0, 120.0));
	Joint(TEXT("Face"), TEXT("Head"), FVector(34.0, 0.0, 44.0), FRotator(30.f, 0.f, 0.f));
	Joint(TEXT("Heart"), TEXT("Face"), FVector(-7.0, 0.0, 0.0), FRotator(90.f, 0.f, 0.f));           // in the hollow of the mask: seen when the face has turned
	Joint(TEXT("ArmL"), TEXT("Body"), FVector(0.0, -72.0, 78.0), FRotator(24.f, 0.f, 22.f));
	Joint(TEXT("ArmR"), TEXT("Body"), FVector(0.0, 72.0, 78.0), FRotator(24.f, 0.f, -22.f));
	Joint(TEXT("ElbowL"), TEXT("ArmL"), FVector(0.0, 0.0, -78.0), FRotator(50.f, 0.f, 0.f));
	Joint(TEXT("ElbowR"), TEXT("ArmR"), FVector(0.0, 0.0, -78.0), FRotator(50.f, 0.f, 0.f));
	Joint(TEXT("WristL"), TEXT("ElbowL"), FVector(0.0, 0.0, -84.0), FRotator(-10.f, 0.f, 0.f));
	Joint(TEXT("WristR"), TEXT("ElbowR"), FVector(0.0, 0.0, -84.0), FRotator(-10.f, 0.f, 0.f));
	Joint(TEXT("SpinMist1"), nullptr, FVector(0.0, 0.0, 40.0));
	Joint(TEXT("SpinMist2"), nullptr, FVector(0.0, 0.0, 150.0));
	for (int32 i = 0; i < 6; ++i)
	{
		const FString Name = FString::Printf(TEXT("Tail%d"), i + 1);
		const float Yaw = 30.f + i * 60.f;
		Doll.AddJoint(FName(*Name), TEXT("Body"), GloamFoeTools::Way(Yaw) * 62.0 + FVector(0.0, 0.0, -16.0), FRotator(0.f, Yaw, 0.f));
	}
	GloamBossBody::Wear(Doll, Pieces, bShadow);
	Doll.AddSpring(TEXT("HangSkirt"), FVector(0.0, 0.0, -150.0), 34.f, 4.f, 3.f);
	for (int32 i = 0; i < 6; ++i) { Doll.AddSpring(FName(*FString::Printf(TEXT("Tail%d"), i + 1)), FVector(16.0, 0.0, -130.0), 26.f, 3.4f, 9.f); }
}

void AGloamDream::BuildBody()
{
	using namespace GloamDreamLocal;
	Home = Feet();
	BuildFigure(*Puppet, Row.Speed, true);

	// What gives it away: on every quality level and in any light it lies dark on the floor.
	ShadowPart = MakeLoose(TEXT("SM_FxDisc"));
	ShadowPart->SetCastShadow(false);
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (UMaterialInterface* Ink = Assets ? Assets->Material(EGloamMat::Ink) : nullptr) { ShadowPart->SetMaterial(0, Ink); }
	ShadowSize = ShadowPart->GetRelativeScale3D();

	for (const FThing& Thing : Things)
	{
		float Size = 1.f;
		UStaticMeshComponent* Part = MakeLoose(GloamBossBody::Loose(Thing.Own, Thing.Old, Thing.Scale, Size));
		Part->SetCastShadow(false);
		ThingSizes.Add(Part->GetRelativeScale3D() * Size);
		Part->SetWorldScale3D(ThingSizes.Last());
		Part->SetWorldLocation(Feet() + FVector(0.0, 0.0, 200.0));
		ThingParts.Add(Part);
	}

	// The regions this hero has come through, in an order of their own. The same floor of the same hero dreams the same dream.
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const UGloamHero* Dreamer = UGloamGameInstance::HeroOf(this);
	const int32 Floor = FMath::Max(Mode ? Mode->GetFloorInfo().Floor : 1, 1);
	FRandomStream Order((Mode ? Mode->GetFloorInfo().Seed : 7) ^ 0x51EEB);
	if (Dreamer)
	{
		for (int32 At = 1; At < Floor; At += 5) { Remembered.AddUnique(GloamChart::BiomeAt(Dreamer->Data(), At)); }
	}
	Remembered.Remove(EGloamBiome::Maw);
	if (Remembered.Num() == 0)
	{
		for (int32 i = 0; i < GloamIndex(EGloamBiome::Maw); ++i) { Remembered.Add(static_cast<EGloamBiome>(i)); }
	}
	for (int32 i = Remembered.Num() - 1; i > 0; --i) { Remembered.Swap(i, Order.RandHelper(i + 1)); }
	Remembered.Add(EGloamBiome::Maw);

	const float Turn = Order.FRandRange(0.f, 45.f);
	for (int32 i = 0; i < RoomCount; ++i)
	{
		UStaticMeshComponent* Part = MakeLoose(TEXT("SM_Maw_Light"));
		Part->SetCastShadow(false);
		FVector At = Home + GloamFoeTools::Way(Turn + i * 360.f / RoomCount) * RoomAway;
		if (Mode) { At = Mode->ClampToFloor(Home, At); }
		Part->SetWorldLocation(FVector(At.X, At.Y, RoomHigh));
		Shown(Part, false);
		RoomParts.Add(Part);
		RoomSizes.Add(FVector::OneVector);
	}
	PutAway();
}

void AGloamDream::PutAway()
{
	using namespace GloamDreamLocal;
	Throws.Reset();
	RoomShare = 0.f;
	bRoomFolds = false;
	Shown(ShadowPart.Get(), false);
	for (const TObjectPtr<UStaticMeshComponent>& Part : ThingParts) { Shown(Part.Get(), false); }
	for (const TObjectPtr<UStaticMeshComponent>& Part : RoomParts) { Shown(Part.Get(), false); }
}

float AGloamDream::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	using namespace GloamDreamLocal;
	const float Amount = Super::FilterHit(Hit, Causer);
	if (Amount <= 0.f) { return Amount; }
	// A blow of the hero, not what still burns on it. Whether that ends the game is looked at in the tick, outside of the blow.
	if (Playing == EPlay::Choosing && Hit.bStatus && ::Cast<AGloamWizard>(Causer)) { bFound = true; }
	if (BareLeft > 0.f) { return Amount * BareHurt; }
	return LostLeft > 0.f ? Amount * LostHurt : Amount;
}

bool AGloamDream::IsIdle() const
{
	const AGloamBrain* Brain = GetBrain();
	return Brain && (Brain->GetMind() == EGloamMind::Chase || Brain->GetMind() == EGloamMind::Hold);
}

// ---------------------------------------------------------------- Attacks

bool AGloamDream::PickOwn(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (Distance > 2000.f) { return false; }
	TArray<int32> Options;
	OfferNew(Options, Distance, bClear);
	if (CountMinions() >= 3) { Options.Remove(GloamBossMove::MistCall); }
	if (Options.Num() == 0) { return false; }
	Out.Id = ChooseMove(Options);
	return PickNew(Out);
}

void AGloamDream::WindupBegan(const FGloamFoeMove& Move)
{
	WindupNew(Move);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const FVector At = GetActorLocation();
	switch (Move.Id)
	{
	case GloamBossMove::FoldingWalls:
	case GloamBossMove::OpenDoor:     Fx->Cue(EGloamCue::DoorGrind, At, 0.6f); break;
	case GloamBossMove::TossedThings: Fx->Cue(EGloamCue::PageRustle, At, 0.7f); break;
	case GloamBossMove::Memories:     Fx->Cue(EGloamCue::WispChime, At, 0.6f); break;
	case GloamBossMove::Breath:       Fx->Cue(EGloamCue::MagnetPull, At, 0.5f); break;
	case GloamBossMove::Lullaby:      Fx->Cue(EGloamCue::WispChime, At, 0.8f); break;
	case GloamBossMove::MistCall:     Fx->Cue(EGloamCue::OmenToll, At, 0.8f); break;
	default: break;
	}
}

void AGloamDream::StrikeBegan(const FGloamFoeMove& Move)
{
	StrikeNew(Move);
	switch (Move.Id)
	{
	case GloamBossMove::TossedThings:
		// The things hang where their lines begin, and fly when those end.
		Throws.Reset();
		ThrowClock = 0.f;
		for (const FGloamFuse& Fuse : Fuses)
		{
			if (Fuse.Tag != GloamBossMove::TossedThings || Fuse.bAnnounced) { continue; }
			FThrow& Throw = Throws.AddDefaulted_GetRef();
			Throw.From = Fuse.At;
			Throw.To = Fuse.To;
			Throw.When = Fuse.Delay + Fuse.Fuse;
		}
		break;
	case GloamBossMove::Breath:
		BreathClock = 0.f;
		break;
	case GloamBossMove::MistCall:
		CallMist();
		break;
	default:
		break;
	}
}

void AGloamDream::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) { StrikeTickNew(Move, Elapsed, DeltaTime); }

void AGloamDream::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	EndNew(Move, bCut);
	BreathClock = -1.f;
	if (bCut) { Throws.Reset(); }
}

void AGloamDream::MarkLanded(const FGloamFuse& Fuse)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx || Fuse.bQuiet || Fuse.Lays != EGloamBossFloor::None) { return; }
	switch (Fuse.Tag)
	{
	case GloamBossMove::FoldingWalls:
	case GloamBossMove::OpenDoor:
		Fx->Cue(EGloamCue::DoorGrind, Fuse.At, 1.3f);
		break;
	case GloamBossMove::TossedThings:
		Fx->Cue(EGloamCue::KnifeThrow, Fuse.At, 0.6f);
		break;
	case GloamBossMove::Breath:
		Fx->Cue(EGloamCue::SmokePuff, GetActorLocation(), 0.5f);
		Fx->Motes(EGloamMote::Feather, GetActorLocation(), FVector::UpVector, 24, 420.f, 1.f, 1.6f, GloamDreamLocal::Pale);
		break;
	case GloamBossMove::Lullaby:
		Fx->Cue(EGloamCue::Bell, Fuse.At, 1.5f);
		break;
	default:
		break;
	}
}

// Those come back who live where the room pretends to be. They are mist: a third of the health they had, and no shadow either.
void AGloamDream::CallMist()
{
	using namespace GloamDreamLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return; }
	const FGloamBiomeMask Region = FGloamBiomeMask::Bit(RoomNow);
	TArray<EGloamFoeKind> Kinds;
	for (int32 i = 0; i < GloamCount<EGloamFoeKind>(); ++i)
	{
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(i);
		const FGloamFoeInfo& Info = GloamRules::Foe(Kind);
		// Small walkers only: nobody who stands still, and nobody who is a fight of his own.
		if (Info.bBoss || Info.SpawnWeight <= 0.f || Info.Speed < 200.f || Info.PackCost > 1.6f || (Info.BiomeMask & Region) == 0) { continue; }
		Kinds.Add(Kind);
	}
	if (Kinds.Num() == 0) { Kinds.Add(EGloamFoeKind::Siltling); }
	const int32 Count = FMath::Min(2 + GetStage(), MostMist - CountMinions());
	const float Turn = Dice.FRandRange(0.f, 360.f);
	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector At = Feet() + GloamFoeTools::Way(Turn + i * 360.f / FMath::Max(Count, 1)) * 300.0;
		AGloamFoe* Ghost = Summon(Kinds[Dice.RandHelper(Kinds.Num())], At, 0.35f);
		if (!Ghost) { continue; }
		Ghost->MarkRaised();
		Ghost->ShowGlow(Pale, 0.7f);
		TInlineComponentArray<UMeshComponent*> Bodies(Ghost);
		for (UMeshComponent* Part : Bodies) { Part->SetCastShadow(false); }
		AddMinion(Ghost);
		if (Fx) { Fx->Motes(EGloamMote::Frost, Ghost->GetActorLocation(), FVector::UpVector, 16, 190.f, 1.f, 2.4f, Pale); }
	}
	if (Fx) { Fx->Cue(EGloamCue::Descend, GetActorLocation(), 0.7f); }
}

// ---------------------------------------------------------------- Several of it

void AGloamDream::BeginShadows()
{
	using namespace GloamDreamLocal;
	if (!IsUp() || IsEntering() || Playing != EPlay::None || BareLeft > 0.f) { return; }
	if (AGloamBrain* Brain = GetBrain()) { Brain->CutMove(); }
	ClearFuses();
	Throws.Reset();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Hero = GetHeroUp();
	const int32 Count = FMath::Min(3 + GetStage(), MostShades);
	// In a ring, the hero opposite a gap, and nobody knows which place is whose.
	const FVector ToHero = Hero ? FeetOf(Hero) - Home : FVector::ForwardVector;
	const float Turn = static_cast<float>(ToHero.Rotation().Yaw) + 180.f / (Count + 1);
	TArray<FVector> Places;
	for (int32 i = 0; i <= Count; ++i)
	{
		const FVector Wanted = Home + GloamFoeTools::Way(Turn + i * 360.f / (Count + 1)) * RingAway;
		const FVector At = Mode ? Mode->ClampToFloor(Home, Wanted) : Wanted;
		Places.Add(FVector(At.X, At.Y, 0.0));
	}
	for (int32 i = Places.Num() - 1; i > 0; --i) { Places.Swap(i, Dice.RandHelper(i + 1)); }

	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		Fx->Cue(EGloamCue::OmenToll, GetActorLocation(), 0.6f);
		Fx->Motes(EGloamMote::Feather, GetActorLocation(), FVector::UpVector, 40, 360.f, 1.f, 1.8f, Pale);
	}
	Shades.Reset();
	ShadeSpots.Reset();
	SummonClass = AGloamDreamShade::StaticClass();
	for (int32 i = 1; i < Places.Num(); ++i)
	{
		AGloamFoe* Shade = Summon(EGloamFoeKind::Siltling, Places[i]);
		if (!Shade) { continue; }
		Shades.Add(Shade);
		ShadeSpots.Add(Places[i]);
	}
	SummonClass = nullptr;
	PlayRest = PlayPause;
	if (Shades.Num() == 0) { return; }          // the floor is full; it stays as it is

	const FVector Now = GetActorLocation();
	SetActorLocation(FVector(Places[0].X, Places[0].Y, Now.Z), false, nullptr, ETeleportType::TeleportPhysics);
	if (Hero) { SetActorRotation(FRotator(0.f, static_cast<float>(FacingTo(FeetOf(Hero)).Rotation().Yaw), 0.f)); }
	if (Fx)
	{
		for (const FVector& At : Places) { Fx->Motes(EGloamMote::Star, At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 14, 260.f, 0.7f, 1.4f, Pale); }
	}
	Playing = EPlay::Choosing;
	PlayLeft = ChooseSeconds;
	bFound = false;
}

void AGloamDream::WitherShades()
{
	const TArray<TWeakObjectPtr<AGloamFoe>> Standing = Shades;
	Shades.Reset();
	ShadeSpots.Reset();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Standing)
	{
		AGloamDreamShade* Shade = ::Cast<AGloamDreamShade>(Entry.Get());
		if (Shade && Shade->IsUp()) { Shade->Wither(); }
	}
}

void AGloamDream::EndShadows(bool bCaught)
{
	using namespace GloamDreamLocal;
	Playing = EPlay::None;
	bFound = false;
	PlayRest = PlayPause;
	WitherShades();
	if (!bCaught) { return; }
	ClearFuses();
	BareLeft = BareSeconds;
	Stagger(BareSeconds, true);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector At = GetActorLocation();
		Fx->Cue(EGloamCue::SmashGlass, At, 0.7f);
		Fx->Cue(EGloamCue::Bell, At, 1.2f);
		Fx->Ring(Feet(), 360.f, 0.5f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Star, At + FVector(0.0, 0.0, 120.0), GetActorForwardVector() + FVector::UpVector, 40, 380.f, 0.8f, 1.6f);
	}
	if (AGloamWizard* Hero = GetHeroUp()) { Hero->Shake(0.35f); }
}

// Nobody has found it: all of them reach out for the hero at once.
void AGloamDream::StrikeFromAll()
{
	using namespace GloamDreamLocal;
	const AGloamWizard* Hero = GetHeroUp();
	if (!Hero)
	{
		EndShadows(false);
		return;
	}
	const FVector To = FeetOf(Hero);
	TArray<FVector> From;
	From.Add(Feet());
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Shades)
	{
		if (Entry.IsValid() && Entry->IsUp()) { From.Add(FeetOf(Entry.Get())); }
	}
	for (int32 i = 0; i < From.Num(); ++i)
	{
		FGloamFuse Mark;
		Mark.bLane = true;
		Mark.At = From[i];
		Mark.To = To;
		Mark.Radius = RayHalf;
		Mark.Fuse = RayFuse;
		Mark.Tag = Ray;
		Mark.bQuiet = i > 0;
		Fuses.Add(Mark);
	}
	Playing = EPlay::Striking;
	PlayLeft = RayFuse + 0.3f;
	Puppet->Play(EGloamPose::Windup, RayFuse);
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Shades)
	{
		if (Entry.IsValid() && Entry->IsUp() && Entry->GetPuppet()) { Entry->GetPuppet()->Play(EGloamPose::Windup, RayFuse); }
	}
}

void AGloamDream::FuseLanded(const FGloamFuse& Fuse)
{
	using namespace GloamDreamLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		if (Fuse.bLane)
		{
			Fx->Beam(Fuse.At + FVector(0.0, 0.0, 70.0), Fuse.To + FVector(0.0, 0.0, 40.0), Fuse.Radius * 1.3f, 0.35f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Star, Fuse.To + FVector(0.0, 0.0, 30.0), FVector::UpVector, 6, 260.f, 0.8f, 1.2f);
		}
		else { Fx->Burst(Fuse.At + FVector(0.0, 0.0, 40.0), Fuse.Radius, EGloamElement::Force, 0.8f); }
		if (!Fuse.bQuiet) { Fx->Cue(EGloamCue::FoeStrike, Fuse.At, 0.6f); }
	}
	if (BlowRest > 0.f) { return; }             // of those that land together only one strikes
	const FGloamHit Hit = MakeHit(Fuse.Share, EGloamElement::Force, 240.f);
	const float Taken = Fuse.bLane ? StrikeLine(Fuse.At, Fuse.To, Fuse.Radius, Hit) : StrikeCircle(Fuse.At, Fuse.Radius, Hit, false);
	if (Taken > 0.f) { BlowRest = 0.35f; }
}

void AGloamDream::TickShadows(float DeltaTime)
{
	using namespace GloamDreamLocal;
	PlayRest = FMath::Max(PlayRest - DeltaTime, 0.f);
	BlowRest = FMath::Max(BlowRest - DeltaTime, 0.f);
	LostLeft = FMath::Max(LostLeft - DeltaTime, 0.f);
	if (BareLeft > 0.f)
	{
		BareLeft = FMath::Max(BareLeft - DeltaTime, 0.f);
		return;
	}
	if (Playing == EPlay::None)
	{
		if (PlayRest <= 0.f && IsIdle() && Fuses.Num() == 0)
		{
			ChangeRoom();
			LostLeft = 0.f;                     // here it knows very well where it is
			BeginShadows();
		}
		return;
	}
	PlayLeft -= DeltaTime;
	if (Playing == EPlay::Striking)
	{
		if (PlayLeft <= 0.f) { EndShadows(false); }
		return;
	}
	if (bFound)
	{
		EndShadows(true);
		return;
	}
	// Where a wrong one was struck down, it bursts a moment later.
	for (int32 i = Shades.Num() - 1; i >= 0; --i)
	{
		if (Shades[i].IsValid() && Shades[i]->IsUp()) { continue; }
		FGloamFuse Mark;
		Mark.At = ShadeSpots[i];
		Mark.Radius = BurstRadius;
		Mark.Fuse = BurstFuse;
		Mark.Share = 0.8f;
		Mark.Tag = Burst;
		Fuses.Add(Mark);
		Shades.RemoveAt(i);
		ShadeSpots.RemoveAt(i);
	}
	if (PlayLeft > 0.f) { return; }
	StrikeFromAll();
}

// ---------------------------------------------------------------- The room

void AGloamDream::ChangeRoom()
{
	if (Remembered.Num() == 0) { return; }
	const EGloamBiome Before = RoomNow;
	// In the last third it is afraid and stays where it lives.
	RoomNow = GetStage() >= 2 ? EGloamBiome::Maw : Remembered[RoomPlace % FMath::Max(Remembered.Num() - 1, 1)];
	++RoomPlace;
	bRoomFolds = RoomShare > 0.05f && Before != RoomNow;
	if (!bRoomFolds) { DressRoom(); }
	LostLeft = GloamDreamLocal::LostSeconds;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->SetWeather(RoomNow, true);
		Fx->Cue(EGloamCue::PageRustle, GetActorLocation(), 0.5f);
		Fx->Cue(EGloamCue::OrreryPass, GetActorLocation(), 0.6f);
	}
}

void AGloamDream::DressRoom()
{
	using namespace GloamDreamLocal;
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (!Assets) { return; }
	const TCHAR* Marks[4] = {};
	LandmarksOf(RoomNow, Marks);
	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 i = 0; i < RoomParts.Num(); ++i)
	{
		UStaticMeshComponent* Part = RoomParts[i];
		if (!Part) { continue; }
		const FVector At = Part->GetComponentLocation();
		Assets->Dress(Part, FName(Marks[i % 4]));
		RoomSizes[i] = Part->GetRelativeScale3D() * (i % 4 == 2 ? 0.55 : 0.75);
		Part->SetWorldLocation(At);
		if (Fx) { Fx->Motes(EGloamMote::Star, At, FVector::UpVector, 6, 160.f, 1.f, 1.2f, Pale); }
	}
}

// They hang over the rim of the room, every other one with its head down, and turn slowly.
void AGloamDream::TickRoom(float DeltaTime)
{
	using namespace GloamDreamLocal;
	RoomShare = FMath::Clamp(RoomShare + (bRoomFolds ? -2.2f : 1.1f) * DeltaTime, 0.f, 1.f);
	if (bRoomFolds && RoomShare <= 0.f)
	{
		bRoomFolds = false;
		DressRoom();
	}
	Turning = FMath::Fmod(Turning + DeltaTime, 720.f);
	const float Grown = FMath::Max(FMath::SmoothStep(0.f, 1.f, RoomShare), 0.02f);
	for (int32 i = 0; i < RoomParts.Num(); ++i)
	{
		UStaticMeshComponent* Part = RoomParts[i];
		if (!Part) { continue; }
		const FVector At = Part->GetComponentLocation();
		const bool bUpsideDown = i % 2 == 1;
		const float Bob = 14.f * FMath::Sin(Turning * 0.7f + i * 1.3f);
		Part->SetWorldLocationAndRotation(FVector(At.X, At.Y, RoomHigh + (bUpsideDown ? 190.f : 0.f) + Bob), FRotator(0.f, Turning * (i % 3 == 0 ? 6.f : -4.f) + i * 45.f, bUpsideDown ? 180.f : 0.f));
		Part->SetWorldScale3D(RoomSizes[i] * Grown);
		Shown(Part, RoomShare > 0.02f);
	}
}

void AGloamDream::StageBegan(int32 NewStage)
{
	Throws.Reset();
	ChangeRoom();
	PlayRest = 4.5f;                            // after a first look round there are several of it
	if (NewStage >= 2) { GloamBossBody::WearHurt(*Puppet, GloamDreamLocal::Pieces); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Feather, GetActorLocation(), FVector::UpVector, 40, 420.f, 1.f, 1.9f, GloamDreamLocal::Pale); }
}

// ---------------------------------------------------------------- Its body and what circles it

void AGloamDream::TickThings(float DeltaTime)
{
	using namespace GloamDreamLocal;
	ThrowClock += DeltaTime;
	const FVector Here = Feet();
	const bool bAway = Playing != EPlay::None;            // they would tell which one it is
	for (int32 i = 0; i < ThingParts.Num(); ++i)
	{
		UStaticMeshComponent* Part = ThingParts[i];
		if (!Part) { continue; }
		Shown(Part, !bAway);
		if (bAway) { continue; }
		constexpr float Flight = 0.24f;
		const FThrow* Next = nullptr;
		for (int32 k = i; k < Throws.Num(); k += ThingParts.Num())
		{
			if (ThrowClock < Throws[k].When + Flight) { Next = &Throws[k]; break; }
		}
		const float Yaw = Turning * 48.f + i * 360.f / ThingParts.Num();
		FVector Wanted = Here + GloamFoeTools::Way(Yaw) * 175.0 + FVector(0.0, 0.0, 215.0 + 30.0 * FMath::Sin(Turning * 1.4f + i * 2.f));
		float Haste = 5.f;
		if (Next && ThrowClock > Next->When - 1.1f)
		{
			const float T = FMath::Clamp((ThrowClock - Next->When) / Flight, 0.f, 1.f);
			Wanted = FMath::Lerp(Next->From, Next->To, static_cast<double>(T)) + FVector(0.0, 0.0, 85.0);
			Haste = T > 0.f ? 0.f : 9.f;
		}
		const FVector At = Haste <= 0.f ? Wanted : FMath::VInterpTo(Part->GetComponentLocation(), Wanted, DeltaTime, Haste);
		Part->SetWorldLocationAndRotation(At, FRotator(20.f * FMath::Sin(Turning + i), Turning * 40.f + i * 70.f, Haste <= 0.f ? ThrowClock * 900.f : 0.f));
		Part->SetWorldScale3D(ThingSizes[i]);
	}
	if (Throws.Num() > 0 && ThrowClock > Throws.Last().When + 1.f) { Throws.Reset(); }
}

void AGloamDream::ShapeBody(float DeltaTime)
{
	using namespace GloamDreamLocal;
	// The face turns away and shows its hollow side, and the light behind it.
	FaceTurn = FMath::FInterpTo(FaceTurn, BareLeft > 0.f ? 180.f : (LostLeft > 0.f && Playing == EPlay::None ? 75.f : 0.f), DeltaTime, 7.f);
	if (USceneComponent* Mask = Puppet->FindJoint(TEXT("Face"))) { Mask->SetRelativeRotation(FRotator(30.f, 0.f, 0.f).Quaternion() * FRotator(0.f, FaceTurn, 0.f).Quaternion()); }
	if (USceneComponent* Light = Puppet->FindJoint(TEXT("Heart"))) { Light->SetRelativeScale3D(FVector(1.f + (BareLeft > 0.f ? 0.7f + 0.25f * FMath::Sin(Turning * 9.f) : 0.f))); }

	float Wanted = 1.f;
	if (BreathClock >= 0.f)
	{
		BreathClock += DeltaTime;
		Wanted = 1.06f + 0.16f * FMath::Sin(BreathClock * UE_PI / 1.4f);     // one breath takes two beats of the score
	}
	Swell = FMath::FInterpTo(Swell, Wanted, DeltaTime, 6.f);
	if (USceneComponent* Chest = Puppet->FindJoint(TEXT("Body"))) { Chest->SetRelativeScale3D(FVector(Swell)); }

	if (UStaticMeshComponent* Dark = ShadowPart.Get())
	{
		const FVector Here = Feet();
		Dark->SetWorldLocationAndRotation(Here + FVector(-40.0, 55.0, 2.0), FRotator(0.f, 126.f, 0.f));
		Dark->SetWorldScale3D(ShadowSize * FVector(3.4, 2.0, 0.5));
		Shown(Dark, true);
	}
}

void AGloamDream::AwakeTick(float DeltaTime)
{
	Super::AwakeTick(DeltaTime);
	if (!IsUp()) { return; }
	if (IsEntering())
	{
		// It rises out of the floor with the first room round it.
		if (RoomPlace == 0) { ChangeRoom(); }
		bRose = false;
		Puppet->SetLift(-330.f * (1.f - FMath::SmoothStep(0.f, 0.7f, EntranceShare())));
	}
	else
	{
		if (!bRose)
		{
			bRose = true;
			Puppet->SetLift(0.f);
			if (RoomPlace == 0) { ChangeRoom(); }
			LostLeft = 0.f;
		}
		TickShadows(DeltaTime);
		if (!IsUp()) { return; }
	}
	TickRoom(DeltaTime);
	TickThings(DeltaTime);
	ShapeBody(DeltaTime);
}

void AGloamDream::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	const FVector At = GetActorLocation();
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		// Everything it held up comes down or goes out.
		for (const TObjectPtr<UStaticMeshComponent>& Part : ThingParts)
		{
			if (Part) { Fx->Motes(EGloamMote::Page, Part->GetComponentLocation(), FVector::UpVector, 6, 200.f, 1.f, 1.4f); }
		}
		for (const TObjectPtr<UStaticMeshComponent>& Part : RoomParts)
		{
			if (Part && Part->GetVisibleFlag()) { Fx->Motes(EGloamMote::Star, Part->GetComponentLocation(), FVector::DownVector, 10, 220.f, 0.9f, 1.4f, GloamDreamLocal::Pale); }
		}
		Fx->Motes(EGloamMote::Feather, At, FVector::UpVector, 70, 460.f, 1.f, 2.2f, GloamDreamLocal::Pale);
		Fx->Cue(EGloamCue::OmenToll, At, 1.4f);
	}
	PutAway();
	Puppet->SetLift(0.f);
	Playing = EPlay::None;
	WitherShades();
	// Those of mist go with it. A blow of nobody ends them, so they count for nothing.
	const TArray<TWeakObjectPtr<AGloamFoe>> Mist = Minions;
	Minions.Reset();
	Super::Fall(Causer);
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mist)
	{
		AGloamFoe* Ghost = Entry.Get();
		if (!Ghost || !Ghost->IsUp()) { continue; }
		FGloamHit End;
		End.Amount = Ghost->GetMaxHealth() * 100.f;
		End.bStatus = false;
		End.Origin = Ghost->GetActorLocation();
		Ghost->TakeHit(End, nullptr);
	}
}

// ---------------------------------------------------------------- Those that only look like it

AGloamDreamShade::AGloamDreamShade(const FObjectInitializer& Init) : Super(Init) {}

void AGloamDreamShade::Setup(const FGloamFoeSpawn& InSpawn)
{
	Super::Setup(InSpawn);
	// There is no foe kind for a shade, so the row it was spawned with is replaced here: the size of the Dream, the health of a cup.
	const FGloamFoeInfo& Dream = GloamRules::Foe(EGloamFoeKind::TheDream);
	Row.Speed = 0.f;
	Row.CapsuleRadius = Dream.CapsuleRadius;
	Row.CapsuleHalfHeight = Dream.CapsuleHalfHeight;
	GetCapsuleComponent()->SetCapsuleSize(Row.CapsuleRadius, Row.CapsuleHalfHeight);
	SetMaxHealth(GloamDreamLocal::ShadeHealth * GloamRules::FoeHealthScale(InSpawn.Floor) * InSpawn.HealthScale, true);
	FoeName = Dream.Name;
}

void AGloamDreamShade::BuildBody() { AGloamDream::BuildFigure(*Puppet, 0.f, false); }

void AGloamDreamShade::FallShown()
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	Fx->Motes(EGloamMote::Feather, GetActorLocation(), FVector::UpVector, 30, 300.f, 1.f, 1.8f, GloamDreamLocal::Pale);
	Fx->Cue(EGloamCue::WispChime, GetActorLocation(), 0.7f);
}

// ---------------------------------------------------------------- Trying it out

#if !UE_BUILD_SHIPPING
namespace GloamDreamLocal
{
	AGloamDream* Awake(UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamDream* Dream = Mode ? ::Cast<AGloamDream>(Mode->GetBoss()) : nullptr;
		if (!Dream) { UE_LOG(LogGloam, Display, TEXT("The Dream is not awake here. Gloam.Boss TheDream, then Gloam.Goto exit")); }
		return Dream;
	}

	void ShadowsCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamDream* Dream = Awake(World)) { Dream->BeginShadows(); }
	}

	void FindCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamDream* Dream = Awake(World)) { Dream->Uncover(); }
	}

	void RoomCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamDream* Dream = Awake(World)) { Dream->ChangeRoom(); }
	}

	FAutoConsoleCommandWithWorldAndArgs ShadowsConsole(TEXT("Gloam.Bosses.Shadows"),
		TEXT("There are several of the Dream now; only the real one has a shadow"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShadowsCommand));
	FAutoConsoleCommandWithWorldAndArgs FindConsole(TEXT("Gloam.Bosses.Find"),
		TEXT("As if the real Dream had been struck among its shades: its weak moment"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FindCommand));
	FAutoConsoleCommandWithWorldAndArgs RoomConsole(TEXT("Gloam.Bosses.Room"),
		TEXT("The Dream remembers another region round the arena"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RoomCommand));
}
#endif
