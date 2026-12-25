#include "World/GloamSleeperBody.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBreakables.h"
#include "GloamCreature.h"
#include "GloamDoors.h"
#include "GloamFloorParts.h"
#include "GloamFloorState.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamGround.h"
#include "GloamLayout.h"
#include "GloamPickup.h"
#include "GloamRegions.h"
#include "GloamRules.h"
#include "GloamSetPieces.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeHand.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamHdStone.h"
#include "Rules/GloamQuality.h"
#include "World/GloamBookWatch.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"

#define LOCTEXT_NAMESPACE "GloamSleeperBody"

namespace GloamSleeperBodyLocal
{
	using GloamSleeper::EPiece;

	constexpr float Hears = 4200.f;             // from the hero: what breaks at the other end of the floor wakes nobody
	constexpr float SpringNear = 1800.f;
	constexpr float CombOpen = 240.f;
	constexpr float CombDips = 34.f;            // cm the comb of a gate sinks with a breath
	constexpr float SeamHalf = 14.f;            // of a slit while it is shut
	constexpr float StruckRest = 1.2f;
	constexpr float SeenShare = 0.5f;           // of the floor, before a quiet hero has earned something
	constexpr float HatchNear = 520.f;
	constexpr int32 GiftSlept = 1;
	const FLinearColor Rose(1.f, 0.66f, 0.55f);
	const FLinearColor Calm(0.35f, 0.85f, 0.75f);
	const FLinearColor Angry(1.f, 0.3f, 0.2f);
	const FLinearColor WarmWater(0.6f, 0.95f, 0.9f);

	TWeakObjectPtr<AGloamSleeperBody> Live;

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }

	struct FShape
	{
		const TCHAR* Stem;                      // SM_Maw_<Stem>_HD, _HDL
		const TCHAR* Plain;                     // while that one is missing
		FVector Size;                           // of the detailed piece
		float PlainScale;
		float Candela;                          // 0: it has no light
		FVector LampAt;                         // in the frame of the piece
	};

	const FShape& ShapeOf(EPiece Kind)
	{
		static const FShape Shapes[] = {
			{ TEXT("BaleenGate"), TEXT("SM_Maw_Pillar"), FVector(60.0, 400.0, 320.0), 1.f, 0.f, FVector::ZeroVector },
			{ TEXT("FoldCurtain"), TEXT("SM_Maw_Pillar"), FVector(40.0, 400.0, 320.0), 1.f, 0.f, FVector::ZeroVector },
			{ TEXT("RibArch"), TEXT("SM_Maw_Tall"), FVector(80.0, 420.0, 360.0), 1.2f, 0.f, FVector::ZeroVector },
			{ TEXT("BoneStairs"), TEXT("SM_Maw_Big"), FVector(320.0, 260.0, 140.0), 1.f, 0.f, FVector::ZeroVector },
			{ TEXT("SwallowedCart"), TEXT("SM_Maw_Big"), FVector(260.0, 170.0, 180.0), 0.9f, 9.f, FVector(150.0, 0.0, 120.0) },
			{ TEXT("SwallowedTower"), TEXT("SM_Maw_Tall"), FVector(320.0, 320.0, 440.0), 1.6f, 16.f, FVector(190.0, 0.0, 210.0) },
			{ TEXT("PearlNest"), TEXT("SM_Maw_Low"), FVector(220.0, 220.0, 90.0), 1.3f, 9.f, FVector(0.0, 0.0, 130.0) },
			{ TEXT("NerveCords"), TEXT("SM_Maw_Light"), FVector(150.0, 150.0, 320.0), 1.f, 14.f, FVector(90.0, 0.0, 170.0) },
			{ TEXT("LightPods"), TEXT("SM_Maw_Light"), FVector(150.0, 150.0, 130.0), 0.8f, 14.f, FVector(0.0, 0.0, 170.0) },
			{ TEXT("SleepingEye"), TEXT("SM_Maw_Low"), FVector(400.0, 320.0, 170.0), 2.f, 16.f, FVector(210.0, 0.0, 110.0) },
		};
		static_assert(UE_ARRAY_COUNT(Shapes) == static_cast<int32>(EPiece::Count), "One shape for each piece");
		return Shapes[FMath::Clamp(static_cast<int32>(Kind), 0, static_cast<int32>(EPiece::Count) - 1)];
	}

	// The eye is as long as its cell; a little smaller there is a way round it.
	float ScaleOf(EPiece Kind) { return Kind == EPiece::Eye ? 0.85f : 1.f; }
	bool CanStroke(EPiece Kind) { return Kind == EPiece::Eye || Kind == EPiece::Knot; }

	// Where on the picture a thing goes that slides this way: the camera looks along +X and +Y.
	FText Where(const FVector& Way)
	{
		if (Way.X > 0.5) { return LOCTEXT("UpLeft", "the upper left"); }
		if (Way.Y > 0.5) { return LOCTEXT("UpRight", "the upper right"); }
		if (Way.X < -0.5) { return LOCTEXT("DownRight", "the lower right"); }
		return LOCTEXT("DownLeft", "the lower left");
	}
}

AGloamSleeperBody* AGloamSleeperBody::Find(const UObject* WorldContext)
{
	AGloamSleeperBody* Known = GloamSleeperBodyLocal::Live.Get();
	return Known && !Known->IsActorBeingDestroyed() && WorldContext && Known->GetWorld() == WorldContext->GetWorld() ? Known : nullptr;
}

// ---------------------------------------------------------------- Laying it down

UStaticMeshComponent* AGloamSleeperBody::DressAs(USceneComponent* Seat, const TCHAR* Stem)
{
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (!Assets) { return nullptr; }
	const bool bLight = GloamQuality::Level() == GloamQuality::Small;
	for (int32 Try = 0; Try < 2; ++Try)
	{
		const FName Mesh(*FString::Printf(TEXT("SM_Maw_%s_%s"), Stem, (Try == 0) == bLight ? TEXT("HDL") : TEXT("HD")));
		const FGloamMesh Found = Assets->Find(Mesh);
		if (Found.Mesh && !Found.bStandIn) { return MakeBody(Seat, Mesh); }
	}
	return nullptr;
}

USceneComponent* AGloamSleeperBody::MakeDisc(const FVector& At, float Yaw, const FVector2D& Size, const FLinearColor& Colour, float Glow)
{
	USceneComponent* Seat = MakeSeat(nullptr, At, Yaw, FVector(Size.X / 100.0, Size.Y / 100.0, 1.0));
	UStaticMeshComponent* Body = MakeBody(Seat, TEXT("SM_FxDisc"));
	Body->SetCastShadow(false);
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (UMaterialInterface* Veil = Assets ? Assets->Material(EGloamMat::Veil) : nullptr) { Body->SetMaterial(0, Veil); }
	Tint(Body, Colour, Glow);
	return Seat;
}

void AGloamSleeperBody::LayPiece(const GloamSleeper::FPiece& One)
{
	using namespace GloamSleeperBodyLocal;
	const FShape& Shape = ShapeOf(One.Kind);
	const float Scale = ScaleOf(One.Kind);
	const FVector Size = Shape.Size * Scale;
	const FRotator Turn(0.f, One.Yaw, 0.f);
	const int32 Index = Stands.AddDefaulted();
	FStand& Made = Stands[Index];
	Made.Kind = One.Kind;
	Made.At = Mode->GetFloorInfo().CellToWorld(One.Cell);
	Made.Yaw = One.Yaw;
	Made.High = static_cast<float>(Size.Z);
	Made.Radius = static_cast<float>(FMath::Max(Size.X, Size.Y) * 0.5);
	Made.Seat = MakeSeat(nullptr, Made.At, One.Yaw, FVector(Scale));

	const bool bSpans = GloamSleeper::Spans(One.Kind);
	if (!DressAs(Made.Seat, Shape.Stem))
	{
		// Two posts for something to walk through, else one plain thing that fills the place.
		for (const double Side : { -1.0, 1.0 })
		{
			MakeBody(MakeSeat(Made.Seat, FVector(0.0, bSpans ? Side * 155.0 : 0.0, 0.0), 0.f, FVector(Shape.PlainScale)), Shape.Plain);
			if (!bSpans) { break; }
		}
	}
	else if (One.Kind == EPiece::Gate)
	{
		Made.Comb = MakeSeat(Made.Seat, FVector(0.0, 0.0, CombOpen), 0.f);
		DressAs(Made.Comb, TEXT("BaleenGateComb"));
	}

	if (bSpans)
	{
		// The opening is 220 wide; what lies beside it is solid.
		const double Post = (Size.Y - 220.0) * 0.5;
		for (const double Side : { -1.0, 1.0 })
		{
			const FVector Off = Turn.RotateVector(FVector(0.0, Side * (110.0 + Post * 0.5), 0.0));
			MakeBlock(Made.At + Off + FVector(0.0, 0.0, 150.0), FVector(FMath::Max(Size.X, 50.0), Post, 300.0), One.Yaw, true);
		}
	}
	else
	{
		const double High = FMath::Max(Size.Z, 100.0);
		MakeBlock(Made.At + FVector(0.0, 0.0, High * 0.5), FVector(Size.X * 0.92, Size.Y * 0.92, High), One.Yaw, true);
	}

	if (Shape.Candela > 0.f)
	{
		Made.Candela = Shape.Candela;
		Made.Lamp = MakeLight(Made.Seat, Shape.LampAt, CanStroke(One.Kind) ? Calm : Rose, Shape.Candela, 700.f);
	}
	if (!CanStroke(One.Kind)) { return; }
	const bool bEye = One.Kind == EPiece::Eye;
	AGloamUsable* Hand = MakeHandle(Beside(Made, Size.X * 0.5 + 60.0), bEye ? LOCTEXT("StrokeEye", "Stroke the eyelid: it sleeps deeper") : LOCTEXT("StrokeKnot", "Stroke the nerves: it sleeps deeper"), 190.f);
	if (!Hand) { return; }
	Hand->OnUsed.BindUObject(this, &AGloamSleeperBody::OnStroke, Index);
	Made.Handle = Hand;
}

FVector AGloamSleeperBody::Beside(const FStand& One, double Far) const { return One.At + FRotator(0.f, One.Yaw, 0.f).Vector() * Far; }

void AGloamSleeperBody::LaySlit(const GloamSleeper::FSlit& One)
{
	using namespace GloamSleeperBodyLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	FGill& Made = Gills.AddDefaulted_GetRef();
	Made.At = (Info.CellToWorld(One.Cells[0]) + Info.CellToWorld(One.Cells[1])) * 0.5;
	Made.Along = One.bAlongY ? FVector::RightVector : FVector::ForwardVector;
	Made.Aside = One.bAlongY ? FVector::ForwardVector : FVector::RightVector;
	const float Yaw = One.bAlongY ? 0.f : 90.f;             // the wall piece is long along Y
	static const FName Lip(TEXT("SM_Maw_WallLow"));
	const FName Mesh = GloamHdStone::Named(Lip, GloamHdStone::KindAt(Lip, Made.At));
	Made.Deep = MakeDisc(Made.At + FVector(0.0, 0.0, 1.6), Yaw, FVector2D(SeamHalf * 2.0, GloamSleeper::SlitLong), FLinearColor(0.02f, 0.05f, 0.06f, 0.94f), 0.25f);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Way = Side == 0 ? -1.0 : 1.0;
		Made.Lips[Side] = MakeSeat(nullptr, Made.At + Made.Aside * (Way * SeamHalf), Yaw, FVector(0.5, GloamSleeper::SlitLong / 400.0, 0.2));
		MakeBody(Made.Lips[Side], Mesh);
	}
}

void AGloamSleeperBody::LaySpring(const FIntPoint& Cell, FRandomStream& Dice)
{
	FSpring& Made = Springs.AddDefaulted_GetRef();
	Made.At = Mode->GetFloorInfo().CellToWorld(Cell);
	Made.Rest = Dice.FRandRange(GloamSleeper::SpringFirst * 0.4f, GloamSleeper::SpringLast);     // out of step with each other
	const float Yaw = Dice.FRandRange(0.f, 360.f);
	MakeBody(MakeSeat(nullptr, Made.At, Yaw, FVector(0.7, 0.7, 0.35)), TEXT("SM_HazardSour"));
	Made.Skin = MakeSeat(nullptr, Made.At, Yaw, FVector(2.2, 2.2, 0.06));
	MakeBody(Made.Skin, TEXT("SM_Maw_Breakable"));
}

void AGloamSleeperBody::Lay(AGloamGameMode& InMode)
{
	Mode = &InMode;
	GloamSleeperBodyLocal::Live = this;
	const GloamSleeper::FPlan& Plan = GloamSleeper::Now();
	Stands.Reserve(Plan.Pieces.Num());
	Gills.Reserve(Plan.Slits.Num());
	Springs.Reserve(Plan.Springs.Num());
	Bitten.Reserve(64);
	Crashed.Reserve(64);
	for (const GloamSleeper::FPiece& One : Plan.Pieces) { LayPiece(One); }
	for (const GloamSleeper::FSlit& One : Plan.Slits) { LaySlit(One); }
	FRandomStream Dice = GloamDice::Stream(Plan.Seed, GloamDice::EWho::Breath, 120);
	for (const FIntPoint& One : Plan.Springs) { LaySpring(One, Dice); }
	Dent = MakeDisc(FVector(0.0, 0.0, 1.2), 0.f, FVector2D(150.0, 150.0), FLinearColor(0.16f, 0.03f, 0.03f, 0.3f), 0.f);
	const GloamConditions::FRow* Row = GloamConditions::Find(InMode.GetFloorInfo().Way.Condition);
	StateNoise = Row && Row->Rule == GloamConditions::ERule::Restless ? GloamConditions::RestlessCalls : 1.f;
	RenewWords();
	UE_LOG(LogGloam, Log, TEXT("The Sleeper: %s"), *Report());
}

void AGloamSleeperBody::Begin()
{
	RenewWords();
	// The floor was left in the middle of a turn: what that turn shook loose is still owed.
	for (int32 Turn = 1; Turn <= FMath::Min(Turns, GloamSleeper::MostWakeGifts); ++Turn) { GiveLoose(Turn); }
}

void AGloamSleeperBody::RenewWords()
{
	WordsNext = FText::Format(LOCTEXT("Nearly", "It is nearly awake. The next loud noise rolls it to {0}"), GloamSleeperBodyLocal::Where(GloamSleeper::Now().WayOf(Turns)));
	WordsTurn = FText::Format(LOCTEXT("Turning", "It turns over, to {0}! Walk against it, or hold on to something large"), GloamSleeperBodyLocal::Where(SlideWay));
}

// ---------------------------------------------------------------- What it hears

void AGloamSleeperBody::Hear(GloamSleeper::ENoise What, const FVector& At)
{
	if (!Mode || !Mode->IsFloorReady() || HearsNothing()) { return; }
	const AGloamWizard* Hero = GetHero();
	if (!Hero || !IsNear(At, Hero->GetActorLocation(), GloamSleeperBodyLocal::Hears)) { return; }
	const float Share = StateNoise * GloamSleeper::NoiseShare(GloamSleeper::Now().At(Mode->GetFloorInfo().WorldToCell(At)));
	// Told from inside a blow, so the turn itself begins in the next frame.
	if (Ears.Hear(What, Share)) { bWantsTurn = true; }
}

int32 AGloamSleeperBody::Strike(const FVector& From, const FVector& To, float Reach)
{
	using namespace GloamSleeperBodyLocal;
	if (HearsNothing()) { return 0; }
	int32 Count = 0;
	for (FStand& One : Stands)
	{
		if (!CanStroke(One.Kind) || One.Struck > 0.f || FMath::PointDistToSegment(One.At, Flat(From), Flat(To)) > Reach + One.Radius) { continue; }
		One.Struck = StruckRest;
		const bool bEye = One.Kind == EPiece::Eye;
		Hear(bEye ? GloamSleeper::ENoise::EyeStruck : GloamSleeper::ENoise::KnotStruck, One.At);
		if (UGloamFx* Fx = GetFx())
		{
			Fx->Cue(EGloamCue::DeepToll, One.At, bEye ? 0.55f : 0.9f);
			Fx->Motes(EGloamMote::Splash, One.At + FVector(0.0, 0.0, 90.0), FVector::UpVector, 14, 260.f, 0.8f, 1.f, Rose);
		}
		++Count;
	}
	return Count;
}

void AGloamSleeperBody::OnStroke(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	if (Stands.IsValidIndex(Index) && Phase == EPhase::Asleep && Stands[Index].Rest <= 0.f) { Soothe(Stands[Index]); }
}

void AGloamSleeperBody::Soothe(FStand& One)
{
	using namespace GloamSleeperBodyLocal;
	Ears.Soothe(One.Kind == EPiece::Eye ? GloamSleeper::EyeSoothes : GloamSleeper::KnotSoothes);
	bWantsTurn = false;
	One.Rest = GloamSleeper::SootheRest;
	if (AGloamUsable* Hand = One.Handle.Get()) { Hand->SetReady(false); }
	Tell(LOCTEXT("Soothed", "It breathes deeper. For a while it hears only half of what you do"), Calm);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::WispChime, One.At, 0.5f);
		Fx->Ring(One.At, 420.f, 1.2f, EGloamElement::Brine);
		Fx->Motes(EGloamMote::Glint, One.At + FVector(0.0, 0.0, 110.0), FVector::UpVector, 18, 120.f, 0.8f, 1.f, Calm);
	}
}

// ---------------------------------------------------------------- Every frame

void AGloamSleeperBody::Enter(const FVector& Hero)
{
	const GloamSleeper::EPart Part = GloamSleeper::Now().At(Mode->GetFloorInfo().WorldToCell(Hero));
	if (Part == GloamSleeper::EPart::Count || ((Visited >> static_cast<int32>(Part)) & 1) != 0) { return; }
	Visited |= 1 << static_cast<int32>(Part);
	Tell(GloamSleeper::PartHint(Part), GloamSleeperBodyLocal::Rose);
}

void AGloamSleeperBody::Run(float DeltaTime)
{
	AGloamWizard* Hero = GetHero();
	if (!Hero || !Mode || DeltaTime <= 0.f) { return; }
	const FVector At = GloamSleeperBodyLocal::Flat(Hero->GetActorLocation());
	Ears.Tick(DeltaTime);
	Enter(At);
	switch (Phase)
	{
	case EPhase::Asleep:
		if (bWantsTurn) { BeginTurn(*Hero); }
		break;
	case EPhase::Warning:
		PhaseClock += DeltaTime;
		if (PhaseClock >= GloamSleeper::TurnWarn) { BeginSlide(*Hero); }
		break;
	case EPhase::Sliding:
		PhaseClock += DeltaTime;
		if (PhaseClock >= GloamSleeper::TurnSlide) { EndSlide(*Hero); }
		else { Slide(DeltaTime, *Hero); }
		break;
	}
	TickStands(DeltaTime, At);
	TickGills(DeltaTime, At);
	for (int32 Index = 0; Index < Springs.Num(); ++Index) { TickSpring(Springs[Index], DeltaTime, *Hero); }
	TickSleepGift(DeltaTime, At);
	if (bLoose && IsNear(Loose, At, 420.f)) { bLoose = false; }
	if (Dent)
	{
		// Deeper under somebody who runs or has just landed.
		const double Press = 1.0 + 0.25 * FMath::Clamp(Hero->GetVelocity().Size() / 600.0, 0.0, 1.5);
		Dent->SetRelativeLocation(At + FVector(0.0, 0.0, 1.2));
		Dent->SetRelativeScale3D(FVector(1.5 * Press, 1.5 * Press, 1.0));
	}
}

void AGloamSleeperBody::TickStands(float DeltaTime, const FVector& Hero)
{
	using namespace GloamSleeperBodyLocal;
	const UGloamRegionAir* Air = UGloamRegionAir::Get(this);
	const float Breath = Air ? Air->BreathNow() : 0.f;
	const float Awake = Phase == EPhase::Asleep ? Ears.Level / GloamSleeper::NoiseFull : 1.f;
	for (FStand& One : Stands)
	{
		if (One.Rest > 0.f || One.Struck > 0.f)
		{
			One.Struck = FMath::Max(0.f, One.Struck - DeltaTime);
			One.Rest = FMath::Max(0.f, One.Rest - DeltaTime);
			if (One.Rest <= 0.f) { if (AGloamUsable* Hand = One.Handle.Get()) { Hand->SetReady(true); } }
		}
		if (!One.Seat || !IsNear(One.At, Hero, 3200.f)) { continue; }
		if (One.High > 170.f)
		{
			const float Goal = SinkFor(One.At, Hero, One.High, One.Radius);
			if (!FMath::IsNearlyEqual(One.Sunk, Goal, 0.5f))
			{
				One.Sunk = FMath::FInterpTo(One.Sunk, Goal, DeltaTime, 6.f);
				One.Seat->SetRelativeLocation(One.At - FVector(0.0, 0.0, One.Sunk));
			}
		}
		if (One.Kind == EPiece::Curtain || One.Kind == EPiece::Gate)
		{
			One.Seat->SetRelativeRotation(FRotator(-2.5f * Breath, One.Yaw, 0.f));
			if (One.Comb) { One.Comb->SetRelativeLocation(FVector(0.0, 0.0, CombOpen - CombDips * FMath::Abs(Breath))); }
		}
		if (One.Lamp)
		{
			const float Glow = CanStroke(One.Kind) ? 0.7f + 1.6f * Awake : 1.f + 0.25f * FMath::Abs(Breath);
			One.Lamp->SetIntensity(One.Candela * Glow);
			if (CanStroke(One.Kind)) { One.Lamp->SetLightColor(FMath::Lerp(Calm, Angry, Awake)); }
		}
	}
}

void AGloamSleeperBody::TickGills(float DeltaTime, const FVector& Hero)
{
	using namespace GloamSleeperBodyLocal;
	// They quiver while it warns, and stand open for as long as something slides.
	const float Goal = Phase == EPhase::Sliding ? (PhaseClock < GloamSleeper::TurnSlide - 0.3f ? 1.f : 0.f)
		: Phase == EPhase::Warning ? 0.12f + 0.06f * FMath::Sin(PhaseClock * 34.f) : 0.f;
	for (FGill& One : Gills)
	{
		if (FMath::IsNearlyEqual(One.Open, Goal, 0.004f)) { continue; }
		One.Open = FMath::FInterpTo(One.Open, Goal, DeltaTime, 12.f);
		if (FMath::IsNearlyEqual(One.Open, Goal, 0.004f)) { One.Open = Goal; }
		const double Half = FMath::Lerp(static_cast<double>(SeamHalf), static_cast<double>(GloamSleeper::SlitHalf), static_cast<double>(One.Open));
		if (One.Deep) { One.Deep->SetRelativeScale3D(FVector(Half * 0.02, GloamSleeper::SlitLong / 100.0, 1.0)); }
		for (int32 Side = 0; Side < 2; ++Side)
		{
			if (One.Lips[Side]) { One.Lips[Side]->SetRelativeLocation(One.At + One.Aside * ((Side == 0 ? -1.0 : 1.0) * Half)); }
		}
	}
	if (Phase == EPhase::Asleep) { return; }
	MoteLeft -= DeltaTime;
	UGloamFx* Fx = GetFx();
	if (MoteLeft > 0.f || !Fx) { return; }
	MoteLeft = 0.07f;
	// Everything loose streams the way it will go, already while it warns.
	const FVector Side(-SlideWay.Y, SlideWay.X, 0.0);
	const FVector From = Hero - SlideWay * FMath::FRandRange(0.f, 900.f) + Side * FMath::FRandRange(-900.f, 900.f) + FVector(0.0, 0.0, 14.0);
	Fx->Motes(EGloamMote::Dust, From, SlideWay, 3, Phase == EPhase::Warning ? 260.f : 640.f, 0.12f, 1.5f, FLinearColor(0.75f, 0.55f, 0.45f));
}

// ---------------------------------------------------------------- Turning over

void AGloamSleeperBody::BeginTurn(AGloamWizard& Hero)
{
	bWantsTurn = false;
	Phase = EPhase::Warning;
	PhaseClock = 0.f;
	SlideWay = GloamSleeper::Now().WayOf(Turns);
	Ears.Turned();
	Bitten.Reset();
	Crashed.Reset();
	bHeroBitten = false;
	RenewWords();
	Tell(WordsTurn, GloamSleeperBodyLocal::Angry);
	Hero.Shake(0.35f);
	Mode->DimLights(0.7f, GloamSleeper::TurnWarn + GloamSleeper::TurnSlide);
	const FVector At = GloamSleeperBodyLocal::Flat(Hero.GetActorLocation());
	for (FStand& One : Stands) { if (AGloamUsable* Hand = One.Handle.Get()) { Hand->SetReady(false); One.Rest = FMath::Max(One.Rest, GloamSleeper::TurnWarn + GloamSleeper::TurnSlide); } }
	UGloamFx* Fx = GetFx();
	if (!Fx) { return; }
	Fx->Cue(EGloamCue::SleeperTurn, At, 1.f);
	Fx->Cue(EGloamCue::FaultLine, At - SlideWay * 500.0, 0.6f);
	Fx->Cue(EGloamCue::HazardWarn, At, 0.7f);
	for (FGill& One : Gills)
	{
		if (!IsNear(One.At, At, GloamSleeper::TurnReach)) { continue; }
		const FVector Half = One.Along * (GloamSleeper::SlitLong * 0.5);
		Fx->WarnLine(One.At - Half, One.At + Half, GloamSleeper::SlitHalf * 2.f, GloamSleeper::TurnWarn);
	}
}

void AGloamSleeperBody::BeginSlide(AGloamWizard& Hero)
{
	Phase = EPhase::Sliding;
	PhaseClock = 0.f;
	ShakeLeft = 0.f;
	++Turns;
	const FVector At = GloamSleeperBodyLocal::Flat(Hero.GetActorLocation());
	// Nobody strikes while the ground runs away under him. By number: whoever falls may call others.
	const TArray<TWeakObjectPtr<AGloamFoe>>& Foes = Mode->GetFoes();
	for (int32 Index = 0; Index < Foes.Num(); ++Index)
	{
		AGloamFoe* Foe = Foes[Index].Get();
		if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsBoss() && !Foe->IsBuried() && IsNear(Foe->GetActorLocation(), At, GloamSleeper::TurnReach)) { FGloamFoeHand::Stagger(*Foe, GloamSleeper::TurnSlide + 0.3f, false); }
	}
	for (TActorIterator<AGloamPickup> It(GetWorld()); It; ++It)
	{
		if (IsNear(It->GetActorLocation(), At, GloamSleeper::TurnReach)) { It->PullTo(It->GetActorLocation() + SlideWay * GloamSleeper::SlideWay()); }
	}
	// Barrels and whatever else stands loose, but only behind the hero in the way it all goes: what rolls away from him is no surprise.
	if (AGloamSetPieces* Works = GloamFindOne<AGloamSetPieces>(this))
	{
		// They roll away from whoever struck them, so somebody stands far off on the other side for a moment.
		if (AActor* Far = GetWorld()->SpawnActor<AActor>())
		{
			USceneComponent* Root = NewObject<USceneComponent>(Far);
			Far->SetRootComponent(Root);
			Root->RegisterComponent();
			Far->SetActorLocation(At - SlideWay * 40000.0);
			bOwnBlow = true;
			Works->Smash(At + SlideWay * 900.0, At + SlideWay * 1700.0, 700.f, Far);
			bOwnBlow = false;
			Far->Destroy();
		}
	}
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::DoorGrind, At, 0.5f);
		Fx->Cue(EGloamCue::BossRoar, At + SlideWay * 600.0, 0.4f);
	}
}

bool AGloamSleeperBody::HoldsOn(const FVector& At) const
{
	for (const FStand& One : Stands)
	{
		if (FVector::DistSquared2D(One.At, At) < FMath::Square(static_cast<double>(FMath::Max(GloamSleeper::HoldReach, One.Radius + 70.f)))) { return true; }
	}
	return false;
}

bool AGloamSleeperBody::Swept(AGloamCreature& Who, const FVector& Step, float Clock)
{
	FHitResult Block;
	Who.AddActorWorldOffset(Step, true, &Block);
	AGloamFoe* Foe = ::Cast<AGloamFoe>(&Who);
	if (!Foe || Clock < 0.5f || !Block.bBlockingHit || (Block.ImpactNormal | SlideWay) > -0.6 || ::Cast<AGloamCreature>(Block.GetActor()) || Crashed.Contains(&Who)) { return false; }
	Crashed.Add(&Who);
	FGloamHit Hit;
	Hit.Amount = 22.f * GloamSleeper::CrashShare * GloamRules::FoeHealthScale(FMath::Max(1, Mode->GetFloorInfo().Floor));
	Hit.bStatus = false;
	Hit.Origin = Who.GetActorLocation();
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::MaulHit, Hit.Origin, 0.8f); Fx->Motes(EGloamMote::Dust, Hit.Origin, -SlideWay, 10, 260.f, 0.7f, 1.3f); }
	bOwnBlow = true;
	Who.TakeHit(Hit, nullptr);
	bOwnBlow = false;
	return true;
}

void AGloamSleeperBody::InSlit(AGloamCreature& Who, AGloamWizard& Hero)
{
	const FVector At = GloamSleeperBodyLocal::Flat(Who.GetActorLocation());
	for (const FGill& One : Gills)
	{
		const FVector Off = At - One.At;
		if (One.Open < 0.6f || FMath::Abs(Off | One.Aside) > GloamSleeper::SlitHalf - GloamFair::LineEdge || FMath::Abs(Off | One.Along) > GloamSleeper::SlitLong * 0.5 - 30.0) { continue; }
		UGloamFx* Fx = GetFx();
		if (&Who == &Hero)
		{
			// A dodge carries him over it.
			if (bHeroBitten || FGloamExtrasHand::Dodges(Hero)) { return; }
			bHeroBitten = true;
			FGloamHit Hit;
			Hit.Amount = 9.f * GloamSleeper::SlitHero * GloamRules::FoeDamageScale(FMath::Max(1, Mode->GetFloorInfo().Floor));
			Hit.bStatus = false;
			Hit.Origin = One.At;
			if (Fx) { Fx->Cue(EGloamCue::HazardHit, At, 0.7f); Fx->Motes(EGloamMote::Bubble, At, FVector::UpVector, 16, 240.f, 0.7f); }
			Hero.Shake(0.6f);
			// Set down on the far side, so that it cannot hold him.
			const double Way = Off | SlideWay;
			Hero.AddActorWorldOffset(SlideWay * (GloamSleeper::SlitHalf + 70.0 - Way), true);
			bOwnBlow = true;
			Hero.TakeHit(Hit, nullptr);
			bOwnBlow = false;
			return;
		}
		AGloamFoe* Foe = ::Cast<AGloamFoe>(&Who);
		if (!Foe || Bitten.Contains(&Who)) { return; }
		Bitten.Add(&Who);
		FGloamHit Hit;
		// What is strong enough climbs out again with a wound; the others are simply gone.
		Hit.Amount = Foe->IsElite() ? Foe->GetMaxHealth() * GloamSleeper::SlitElite : Foe->GetMaxHealth() * 6.f;
		Hit.bStatus = false;
		Hit.Origin = One.At;
		if (Fx) { Fx->Cue(EGloamCue::HoleFall, At, 1.f); Fx->Cue(EGloamCue::HazardHit, At, 0.6f); Fx->Motes(EGloamMote::Bubble, At, FVector::UpVector, 22, 300.f, 0.8f, 1.2f); }
		bOwnBlow = true;
		Foe->TakeHit(Hit, nullptr);
		bOwnBlow = false;
		return;
	}
}

void AGloamSleeperBody::Slide(float DeltaTime, AGloamWizard& Hero)
{
	const float Share = GloamSleeper::SlideAt(PhaseClock);
	const FVector Middle = GloamSleeperBodyLocal::Flat(Hero.GetActorLocation());
	ShakeLeft -= DeltaTime;
	if (ShakeLeft <= 0.f) { ShakeLeft = 0.35f; Hero.Shake(0.18f); }
	const FVector Step = SlideWay * (GloamSleeper::TurnSpeed * Share * FMath::Min(DeltaTime, 0.05f));

	const TArray<TWeakObjectPtr<AGloamCreature>>& Friends = AGloamCreature::HeroSide(GetWorld());
	for (int32 Index = 0; Index < Friends.Num(); ++Index)
	{
		AGloamCreature* Who = Friends[Index].Get();
		if (!Who || !Who->IsUp() || HoldsOn(Who->GetActorLocation())) { continue; }
		Swept(*Who, Step, PhaseClock);
		if (Who == &Hero) { InSlit(*Who, Hero); }
	}
	// By number: one that falls may split or call others, and the list grows under us.
	const TArray<TWeakObjectPtr<AGloamFoe>>& Foes = Mode->GetFoes();
	for (int32 Index = 0; Index < Foes.Num(); ++Index)
	{
		AGloamFoe* Foe = Foes[Index].Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBoss() || Foe->IsBuried() || GloamRules::Foe(Foe->GetKind()).Speed <= 0.f) { continue; }
		if (!IsNear(Foe->GetActorLocation(), Middle, GloamSleeper::TurnReach) || HoldsOn(Foe->GetActorLocation())) { continue; }
		if (!Swept(*Foe, Step, PhaseClock)) { InSlit(*Foe, Hero); }
	}
}

void AGloamSleeperBody::EndSlide(AGloamWizard& Hero)
{
	using namespace GloamSleeperBodyLocal;
	Phase = EPhase::Asleep;
	PhaseClock = 0.f;
	const FVector At = Flat(Hero.GetActorLocation());
	const TArray<TWeakObjectPtr<AGloamFoe>>& Foes = Mode->GetFoes();
	for (int32 Index = 0; Index < Foes.Num(); ++Index)
	{
		AGloamFoe* Foe = Foes[Index].Get();
		if (Foe && Foe->IsUp() && !Foe->IsAwake() && IsNear(Foe->GetActorLocation(), At, GloamSleeper::WakesNear)) { Foe->Wake(); }
	}
	RenewWords();
	GiveLoose(Turns);
}

void AGloamSleeperBody::GiveLoose(int32 Turn)
{
	using namespace GloamSleeperBodyLocal;
	// Whoever wakes it on purpose gets what lay stuck in it. Not for him who has been thanked for his quiet already.
	if (Turn < 1 || Turn > GloamSleeper::MostWakeGifts || (Gifts & ((1 << Turn) | GiftSlept)) != 0) { return; }
	const FStand* From = Stands.FindByPredicate([](const FStand& One) { return One.Kind == EPiece::Cart; });
	if (!From) { From = Stands.FindByPredicate([](const FStand& One) { return GloamSleeper::IsGreat(One.Kind); }); }
	if (!From) { return; }
	Gifts |= 1 << Turn;
	const GloamDice::FTurn Dice = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Breath, 130 + Turn);
	const FVector Spot = Beside(*From, From->Radius + 90.0);
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	FGloamExtrasHand::DropLoot(*Mode, Spot, 1, 0.f, Turn == 1 ? EGloamRarity::Etched : EGloamRarity::Plain);
	FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 5 + Floor / 4, Spot + FVector(0.0, 0.0, 60.0));
	Loose = Spot;
	bLoose = true;
	Tell(LOCTEXT("CameLoose", "Something that was swallowed long ago has come loose. It is on your map"), Rose);
}

// ---------------------------------------------------------------- Letting it sleep

void AGloamSleeperBody::TickSleepGift(float DeltaTime, const FVector& Hero)
{
	using namespace GloamSleeperBodyLocal;
	if (Turns > 0 || Gifts != 0 || Phase != EPhase::Asleep) { return; }
	GiftClock -= DeltaTime;
	if (GiftClock > 0.f) { return; }
	GiftClock = 1.f;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	FIntPoint Hatch(-1, -1);
	if (IsNear(Info.CellToWorld(Info.Exit), Hero, HatchNear)) { Hatch = Info.Exit; }
	for (const FIntPoint& One : Info.MoreExits) { if (IsNear(Info.CellToWorld(One), Hero, HatchNear)) { Hatch = One; } }
	if (Hatch.X < 0) { return; }
	int32 Open = 0;
	int32 Seen = 0;
	for (int32 Index = 0; Index < Info.Cells.Num(); ++Index)
	{
		if (Info.Cells[Index] != EGloamCell::Room && Info.Cells[Index] != EGloamCell::Passage) { continue; }
		++Open;
		Seen += Info.Seen.IsValidIndex(Index) && Info.Seen[Index] ? 1 : 0;
	}
	if (Seen < Open * SeenShare) { return; }                // who only ran for the hatch has kept nothing quiet
	Gifts |= GiftSlept;
	const GloamDice::FTurn Dice = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Breath, 130);
	const FVector Spot = Info.CellToWorld(Hatch) + (Hero - Info.CellToWorld(Hatch)).GetSafeNormal2D() * 220.0;
	const FVector Place = Mode->IsWalkable(Spot) ? Spot : Hero;
	FGloamExtrasHand::DropLoot(*Mode, Place, 1, 0.f, EGloamRarity::Etched);
	FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 8 + FMath::Max(1, Info.Floor) / 3, Place + FVector(0.0, 0.0, 60.0));
	Tell(LOCTEXT("Slept", "It has slept through all of it. What it breathes out lies beside the hatch"), Calm);
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::GreatBreath, Place, 0.8f); Fx->Cue(EGloamCue::WispChime, Place, 0.7f); }
}

// ---------------------------------------------------------------- Warm springs

void AGloamSleeperBody::TickSpring(FSpring& One, float DeltaTime, AGloamWizard& Hero)
{
	using namespace GloamSleeperBodyLocal;
	const FVector At = Flat(Hero.GetActorLocation());
	const float Warn = GloamSleeper::SpringWarn * FMath::Max(1.f, GloamState::HazardWarn(this));       // where one wades it warns longer
	switch (One.State)
	{
	case EWater::Resting:
		if (!IsNear(One.At, At, SpringNear)) { return; }
		One.Clock += DeltaTime * GloamState::HazardClock(this);
		if (One.Clock < One.Rest) { return; }
		One.State = EWater::Swelling;
		One.Clock = 0.f;
		if (UGloamFx* Fx = GetFx())
		{
			Fx->WarnCircle(One.At, GloamSleeper::SpringReach, Warn);
			Fx->Cue(EGloamCue::HazardWarn, One.At, 0.75f);
		}
		return;
	case EWater::Swelling:
	{
		One.Clock += DeltaTime;
		const double Part = FMath::Clamp(One.Clock / Warn, 0.f, 1.f);
		if (One.Skin) { One.Skin->SetRelativeScale3D(FVector(2.2 + 0.7 * Part, 2.2 + 0.7 * Part, 0.06 + 0.7 * Part * Part + 0.03 * FMath::Sin(One.Clock * 26.0))); }
		if (One.Clock >= Warn) { Erupt(One); }
		return;
	}
	case EWater::Warm:
		One.Clock += DeltaTime;
		One.Beat -= DeltaTime;
		if (One.Beat <= 0.f)
		{
			One.Beat = 0.5f;
			if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Steam, One.At + FVector(0.0, 0.0, 12.0), FVector::UpVector, 5, 90.f, 0.8f, 2.4f, FLinearColor(0.9f, 0.85f, 0.8f, 0.4f)); }
			// It does everybody good who stands in it: a foe one leaves there gets better as well.
			if (One.bGives && IsNear(One.At, At, GloamSleeper::SpringPoolReach))
			{
				One.bUsed = true;
				Hero.Heal(Hero.GetMaxHealth() * GloamSleeper::SpringHeals * 0.5f);
			}
			const TArray<TWeakObjectPtr<AGloamFoe>>& Foes = Mode->GetFoes();
			for (int32 Index = 0; Index < Foes.Num(); ++Index)
			{
				AGloamFoe* Foe = Foes[Index].Get();
				if (Foe && Foe->IsUp() && !Foe->IsBuried() && IsNear(Foe->GetActorLocation(), One.At, GloamSleeper::SpringPoolReach)) { Foe->Heal(Foe->GetMaxHealth() * GloamSleeper::SpringHeals * 0.5f); }
			}
		}
		if (One.Clock < GloamSleeper::SpringPool) { return; }
		One.State = EWater::Resting;
		One.Clock = 0.f;
		One.Given += One.bUsed ? 1 : 0;                     // only a pool he has stood in counts
		One.bUsed = false;
		One.Rest = FMath::FRandRange(GloamSleeper::SpringFirst, GloamSleeper::SpringLast);
		return;
	}
}

void AGloamSleeperBody::Erupt(FSpring& One)
{
	using namespace GloamSleeperBodyLocal;
	One.State = EWater::Warm;
	One.Clock = 0.f;
	One.Beat = 0.f;
	One.bUsed = false;
	One.bGives = One.Given < GloamSleeper::SpringGives;
	if (One.Skin) { One.Skin->SetRelativeScale3D(FVector(2.2, 2.2, 0.06)); }

	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	const float Reach = GloamSleeper::SpringReach - GloamFair::CircleEdge;
	FGloamHit Hit;
	Hit.PushSpeed = 380.f;
	Hit.Origin = One.At;
	Hit.Amount = 9.f * GloamSleeper::SpringShare * GloamRules::FoeDamageScale(Floor);
	bOwnBlow = true;
	AGloamCreature::HitCircle(GetWorld(), One.At, Reach, Hit, EGloamTeam::Hero, nullptr);
	const FName Page = GloamFieldBook::Place::WarmSpring;
	Hit.Amount = 22.f * GloamSleeper::SpringShare * GloamRules::FoeHealthScale(Floor) * GloamBook::PlaceStrength(this, Page);
	Hit.bStagger = true;
	const TArray<AGloamCreature*> Struck = AGloamCreature::HitCircle(GetWorld(), One.At, Reach, Hit, EGloamTeam::Foe, nullptr);
	bOwnBlow = false;
	if (UGloamBookWatch* Watch = UGloamBookWatch::Get(this)) { Watch->NotePage(Page, Struck.Num() > 0 ? 1 : 0, Struck.Num()); }
	if (UGloamWetGround* Ground = UGloamWetGround::Get(this))
	{
		for (AGloamCreature* Body : Struck) { if (AGloamFoe* Foe = IsValid(Body) && Body->IsUp() ? ::Cast<AGloamFoe>(Body) : nullptr) { Ground->MakeWet(*Foe, 5.f, true); } }
	}
	UGloamWetGround::PuddleLaidAt(this, One.At, GloamSleeper::SpringPoolReach, GloamSleeper::SpringPool, EGloamElement::Brine, false);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::HazardHit, One.At, 0.7f);
		Fx->Cue(EGloamCue::RiptideSpin, One.At, 0.65f);
		Fx->Motes(EGloamMote::Splash, One.At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 40, 520.f, 0.6f, 1.5f, WarmWater);
		Fx->Motes(EGloamMote::Steam, One.At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 18, 240.f, 0.7f, 3.f, FLinearColor(0.9f, 0.85f, 0.8f, 0.5f));
		Fx->Pool(One.At, GloamSleeper::SpringPoolReach, GloamSleeper::SpringPool, EGloamElement::Brine);
		Fx->Haze(One.At, GloamSleeper::SpringPoolReach * 1.2f, GloamSleeper::SpringPool);
	}
}

// ---------------------------------------------------------------- What the screen shows

void AGloamSleeperBody::AddMarks(TArray<FVector>& Out) const { if (bLoose) { Out.Add(Loose); } }

FText AGloamSleeperBody::Line() const
{
	if (Phase != EPhase::Asleep) { return WordsTurn; }
	// The errand of an event has the line for as long as nothing is urgent.
	const bool bBusy = Mode && Mode->GetFloorInfo().Event != EGloamEvent::None;
	if (Ears.Level < (bBusy ? GloamSleeper::NoiseUrgent : GloamSleeper::NoiseShown)) { return FText::GetEmpty(); }
	static const FText Stirs = LOCTEXT("Stirs", "The Sleeper has heard something");
	static const FText Restless = LOCTEXT("RestlessNow", "The Sleeper stirs. Go softly, or stroke its eye");
	return Ears.Level < 40.f ? Stirs : Ears.Level < 72.f ? Restless : WordsNext;
}

float AGloamSleeperBody::Bar() const
{
	if (Phase == EPhase::Warning) { return 1.f; }
	if (Phase == EPhase::Sliding) { return 1.f - PhaseClock / GloamSleeper::TurnSlide; }
	const bool bBusy = Mode && Mode->GetFloorInfo().Event != EGloamEvent::None;
	return Ears.Level < (bBusy ? GloamSleeper::NoiseUrgent : GloamSleeper::NoiseShown) ? -1.f : Ears.Level / GloamSleeper::NoiseFull;
}

// ---------------------------------------------------------------- A floor that is kept

uint32 AGloamSleeperBody::Mark() const
{
	uint32 Out = HashCombineFast(static_cast<uint32>(Turns), static_cast<uint32>(Gifts) + 1u);
	for (const FSpring& One : Springs) { Out = HashCombineFast(Out, static_cast<uint32>(One.Given)); }      // or loading again would fill them up
	return Out;
}

void AGloamSleeperBody::Write(GloamFloorCodec::FWriter& Out) const
{
	Out.Row();
	Out.Real("Noise", Phase == EPhase::Asleep ? Ears.Level : 0.f);
	Out.Real("Deaf", Phase == EPhase::Asleep ? Ears.Deaf : GloamSleeper::QuietAfter);
	// A turn that is only announced has happened when one comes back: nobody is thrown about right after loading.
	Out.Int("Turns", Turns + (Phase == EPhase::Warning ? 1 : 0));
	Out.Int("Gifts", Gifts);
	Out.Int("Visited", Visited);
	int64 Given = 0;
	for (int32 Index = 0; Index < FMath::Min(Springs.Num(), 16); ++Index) { Given |= static_cast<int64>(FMath::Clamp(Springs[Index].Given + (Springs[Index].bUsed ? 1 : 0), 0, 3)) << (Index * 2); }
	Out.Int("Given", Given);
}

void AGloamSleeperBody::Read(const GloamFloorCodec::FReader& In)
{
	const GloamFloorCodec::FRow Row = In.Row("PartSleeper", 0);
	Ears = GloamSleeper::FNoise();
	Ears.Level = Row.Real("Noise");
	Ears.Deaf = Row.Real("Deaf");
	Ears.Repair();
	Turns = FMath::Clamp(Row.Int32("Turns"), 0, 100000);
	Gifts = Row.Int32("Gifts") & ((1 << (GloamSleeper::MostWakeGifts + 1)) - 1);
	Visited = Row.Int32("Visited") & ((1 << static_cast<int32>(GloamSleeper::EPart::Count)) - 1);
	const int64 Given = Row.Int("Given");
	for (int32 Index = 0; Index < FMath::Min(Springs.Num(), 16); ++Index) { Springs[Index].Given = static_cast<int32>((Given >> (Index * 2)) & 3); }
	Phase = EPhase::Asleep;
	bWantsTurn = false;
	RenewWords();
}

// ---------------------------------------------------------------- For the console

void AGloamSleeperBody::SetNoise(float Level)
{
	Ears.Deaf = 0.f;
	Ears.Level = FMath::Clamp(Level, 0.f, GloamSleeper::NoiseFull);
	bWantsTurn = Ears.Level >= GloamSleeper::NoiseFull;
}

void AGloamSleeperBody::TurnNow() { if (Phase == EPhase::Asleep) { bWantsTurn = true; } }

bool AGloamSleeperBody::FindPiece(GloamSleeper::EPiece Kind, const FVector& Near, FVector& Out) const
{
	double Most = TNumericLimits<double>::Max();
	for (const FStand& One : Stands)
	{
		const double Far = FVector::DistSquared2D(One.At, Near);
		if (Far >= Most || (Kind == GloamSleeper::EPiece::Count ? !GloamSleeperBodyLocal::CanStroke(One.Kind) : One.Kind != Kind)) { continue; }
		Most = Far;
		Out = GloamSleeper::Spans(One.Kind) ? One.At : Beside(One, One.Radius + 70.0);
	}
	return Most < TNumericLimits<double>::Max();
}

bool AGloamSleeperBody::FindSlit(const FVector& Near, FVector& Out) const
{
	double Most = TNumericLimits<double>::Max();
	for (const FGill& One : Gills) { const double Far = FVector::DistSquared2D(One.At, Near); if (Far < Most) { Most = Far; Out = One.At; } }
	return Most < TNumericLimits<double>::Max();
}

bool AGloamSleeperBody::FindSpring(const FVector& Near, FVector& Out) const
{
	double Most = TNumericLimits<double>::Max();
	for (const FSpring& One : Springs) { const double Far = FVector::DistSquared2D(One.At, Near); if (Far < Most) { Most = Far; Out = One.At; } }
	return Most < TNumericLimits<double>::Max();
}

void AGloamSleeperBody::SetSpringOff(const FVector& Near)
{
	for (FSpring& One : Springs) { if (One.State == EWater::Resting && IsNear(One.At, Near, 900.f)) { One.Clock = One.Rest = 0.01f; } }
}

bool AGloamSleeperBody::Stroke(const FVector& Near)
{
	for (FStand& One : Stands)
	{
		if (!GloamSleeperBodyLocal::CanStroke(One.Kind) || !IsNear(One.At, Near, 700.f)) { continue; }
		Soothe(One);
		return true;
	}
	return false;
}

FString AGloamSleeperBody::Report() const
{
	const GloamSleeper::FPlan& Plan = GloamSleeper::Now();
	FString Parts2;
	for (const GloamSleeper::EPart Part : Plan.Order) { Parts2 += FString(Parts2.IsEmpty() ? TEXT("") : TEXT(", ")) + GloamSleeper::PartName(Part); }
	return FString::Printf(TEXT("%s; %d pieces (%d arches, %d gates, %d curtains, %d knots, eye %s, cart %s), %d slits, %d springs; noise %.0f, %d turns, gifts %d, next to %s"),
		*Parts2, Plan.Pieces.Num(), Plan.Count(GloamSleeper::EPiece::Arch), Plan.Count(GloamSleeper::EPiece::Gate), Plan.Count(GloamSleeper::EPiece::Curtain), Plan.Count(GloamSleeper::EPiece::Knot),
		Plan.Count(GloamSleeper::EPiece::Eye) > 0 ? TEXT("yes") : TEXT("no"), Plan.Count(GloamSleeper::EPiece::Cart) > 0 ? TEXT("yes") : TEXT("no"), Gills.Num(), Springs.Num(),
		Ears.Level, Turns, Gifts, *GloamSleeperBodyLocal::Where(Plan.WayOf(Turns)).ToString());
}

// ---------------------------------------------------------------- Told by others

void GloamSleeper::Heard(const UObject* WorldContext, ENoise What, const FVector& At)
{
	if (AGloamSleeperBody* Body = AGloamSleeperBody::Find(WorldContext)) { Body->Hear(What, At); }
}

void GloamSleeper::ThingBroke(const UObject* WorldContext, const FVector& At, int32 Breakable, bool bOpened, bool bEmpty)
{
	if (bOpened) { return; }                                // by hand, softly
	const EGloamBreakable Kind = static_cast<EGloamBreakable>(Breakable);
	// A barrel that rolls or burns says that it is a crate and empty. So does a crate one opened first and broke then: that is loud too.
	Heard(WorldContext, Kind == EGloamBreakable::Crate ? (bEmpty ? ENoise::Barrel : ENoise::Crate) : Kind == EGloamBreakable::Urn ? ENoise::Urn : ENoise::Sac, At);
}

void GloamSleeper::BlowLanded(const UObject* WorldContext, const FVector& At, float Reach, const FGloamHit& Hit)
{
	if (Reach >= BurstReach && Hit.bStatus && Hit.Amount > 0.f) { Heard(WorldContext, ENoise::Burst, At); }
}

int32 GloamSleeper::Struck(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach)
{
	AGloamSleeperBody* Body = AGloamSleeperBody::Find(WorldContext);
	return Body ? Body->Strike(From, To, Reach) : 0;
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamSleeperBodyLocal
{
	struct FSleeperPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartSleeper"; }
		virtual int32 Order() const override { return 50; }

		virtual void Keep(AGloamGameMode& Mode) override
		{
			GloamSleeper::SetNow(GloamSleeper::FPlan());
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			if (Info.Biome != EGloamBiome::Maw || Info.bBossFloor) { return; }
			const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
			GloamSleeper::FOthers Others;
			Others.Rooms = FGloamExtrasHand::BusyRooms(Mode);
			Others.Middles = FGloamExtrasHand::MiddleRooms(Mode);
			if (const AGloamDoors* Doors = AGloamDoors::Find(&Mode))
			{
				const FGloamExtras& Extras = Doors->GetPlan();
				Others.Cells = Extras.Keep;
				if (Extras.RestRoom != INDEX_NONE) { Others.Rooms.AddUnique(Extras.RestRoom); Others.Middles.Remove(Extras.RestRoom); }
			}
			GloamSleeper::FPlan Plan = GloamSleeper::Make(Layout, Info, Others);

			// Whoever walks by the grid has to know what is solid. Whatever would cut the floor in two is left out.
			FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(Mode);
			for (int32 Index = 0; Index < Plan.Pieces.Num(); ++Index)
			{
				const GloamSleeper::FPiece& One = Plan.Pieces[Index];
				const FVector At = Info.CellToWorld(One.Cell);
				if (GloamSleeper::Spans(One.Kind))
				{
					const FVector Aside = FRotator(0.f, One.Yaw, 0.f).RotateVector(FVector(0.0, 160.0, 0.0));
					Flow.AddDisc(At + Aside, 48.f);
					Flow.AddDisc(At - Aside, 48.f);
					continue;
				}
				const FGloamFlowGrid::FMark Before = Flow.Save();
				Flow.BlockCell(One.Cell);
				if (!Flow.IsWhole(Info.Start))
				{
					Flow.Restore(Before);
					Plan.Pieces.RemoveAt(Index--);
					continue;
				}
				const FVector Size = ShapeOf(One.Kind).Size * ScaleOf(One.Kind);
				Flow.AddDisc(At, static_cast<float>(FMath::Max(Size.X, Size.Y) * 0.5));
			}
			TArray<FIntPoint> Cells;
			GloamSleeper::AddCells(Plan, Cells);
			FGloamExtrasHand::TakeCells(Mode, Cells);
			GloamSleeper::SetNow(MoveTemp(Plan));
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (!GloamSleeper::Now().IsOn() || !Mode.GetWorld()) { return; }
			if (AGloamSleeperBody* Body = Mode.GetWorld()->SpawnActor<AGloamSleeperBody>()) { Body->Lay(Mode); }
		}

		virtual void Ready(AGloamGameMode& Mode) override { if (AGloamSleeperBody* Body = AGloamSleeperBody::Find(&Mode)) { Body->Begin(); } }
		virtual void Tick(AGloamGameMode& Mode, float DeltaTime) override { if (AGloamSleeperBody* Body = AGloamSleeperBody::Find(&Mode)) { Body->Run(DeltaTime); } }

		virtual void Leave(AGloamGameMode& Mode) override
		{
			GloamSleeper::SetNow(GloamSleeper::FPlan());
			Live.Reset();
		}

		virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override { if (const AGloamSleeperBody* Body = AGloamSleeperBody::Find(&Mode)) { Body->AddMarks(Out); } }

		virtual FText Line(const AGloamGameMode& Mode) const override
		{
			const AGloamSleeperBody* Body = AGloamSleeperBody::Find(&Mode);
			return Body ? Body->Line() : FText::GetEmpty();
		}

		virtual float Bar(const AGloamGameMode& Mode) const override
		{
			const AGloamSleeperBody* Body = AGloamSleeperBody::Find(&Mode);
			return Body ? Body->Bar() : -1.f;
		}

		virtual uint32 Mark(const AGloamGameMode& Mode) const override
		{
			const AGloamSleeperBody* Body = AGloamSleeperBody::Find(&Mode);
			return Body ? Body->Mark() : 0;
		}

		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override { if (const AGloamSleeperBody* Body = AGloamSleeperBody::Find(&Mode)) { Body->Write(Out); } }
		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override { if (AGloamSleeperBody* Body = AGloamSleeperBody::Find(&Mode)) { Body->Read(In); } }
	};

	FSleeperPart SleeperPart;
}

#undef LOCTEXT_NAMESPACE
