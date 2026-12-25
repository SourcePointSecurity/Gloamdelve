#include "World/GloamFloorState.h"

#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeTools.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamFloorThings.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamPasts.h"
#include "World/GloamRegions.h"
#include "World/GloamRootwell.h"
#include "World/GloamSetPieces.h"
#include "World/GloamSleeper.h"
#include "World/GloamUsable.h"
#include "World/GloamWaysHand.h"
#include "World/GloamSky.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

#define LOCTEXT_NAMESPACE "GloamFloorState"

namespace GloamFloorStateLocal
{
	// It has grown fast to its place. (The foe's own IsRooted is not for others.)
	bool IsGrown(const AGloamFoe& Foe) { return GloamRules::Foe(Foe.GetKind()).Speed <= 0.f; }

	using GloamConditions::ERule;

	constexpr double Awake = 2600.0;            // further from the hero than this nothing starts
	constexpr double HalfCell = GloamConst::CellSize * 0.5;
	constexpr float SiltHigh = 190.f;
	constexpr float BlowGap = 0.18f;            // one swing counts once, however many circles it is made of
	constexpr float ValveSleeps = 24.f;         // so that a valve is a moment of peace and not a switch
	constexpr float SongStep = 0.3f;            // from crystal to crystal
	constexpr int32 MostFlames = 24;            // patches that burn at the same time
	constexpr int32 MostWalkers = 12;
	constexpr int32 RingFlames = 6;
	constexpr double RingAway = 310.0;
	constexpr float LampCandela = 26.f;
	const FLinearColor Lamplight(1.f, 0.74f, 0.42f);
	const FLinearColor Starfire(1.f, 0.55f, 0.28f);
	const FLinearColor DryWeed(0.55f, 0.42f, 0.20f);
	const FLinearColor Milk(0.72f, 0.95f, 1.f);

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }

	const GloamConditions::FRow* RowOf(const FGloamFloorInfo& Info)
	{
		if (Info.Way.Condition.IsNone() || Info.IsMooring()) { return nullptr; }
		const GloamConditions::FRow* Found = GloamConditions::Find(Info.Way.Condition);
		return Found && Found->Biome == Info.Biome ? Found : nullptr;
	}

	const GloamConditions::FRow* RowNow(const UObject* WorldContext)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
		return Mode ? RowOf(Mode->GetFloorInfo()) : nullptr;
	}

	// SpeedFactor is asked by every creature in every frame, so the way here must be short: one pointer, and no search on floors without a state.
	TWeakObjectPtr<AGloamFloorState> Live;
}

// ---------------------------------------------------------------- What the rest of the game asks

void GloamState::AddWorks(const FGloamLayout& Layout, const FGloamFloorInfo& Info, TArray<FGloamWork>& Works)
{
	for (const FIntPoint& Cell : Layout.Ways.Beams)
	{
		FGloamWork& One = Works.AddDefaulted_GetRef();
		One.Kind = EGloamWork::TurnLight;
		One.At = Info.CellToWorld(Cell);
		One.Reach = 950.f;
	}
}

void GloamState::Tone(const FGloamFloorInfo& Info, UExponentialHeightFogComponent& Fog, UPostProcessComponent& Post, UDirectionalLightComponent& Fill, UDirectionalLightComponent& Key)
{
	const GloamConditions::FRow* Row = GloamFloorStateLocal::RowOf(Info);
	if (!Row) { return; }
	// On top of what the region has just set, so that a change to its own look is felt here too.
	Fog.SetFogInscatteringColor(Fog.FogInscatteringLuminance * Row->Mist);
	Fog.SetFogDensity(Fog.FogDensity * Row->Fog);
	Fill.SetLightColor(Fill.GetLightColor() * Row->Light);
	Key.SetLightColor(Key.GetLightColor() * Row->Light);
	Post.Settings.ColorSaturation = FVector4(Post.Settings.ColorSaturation.X * Row->Colour, Post.Settings.ColorSaturation.Y * Row->Colour, Post.Settings.ColorSaturation.Z * Row->Colour, Post.Settings.ColorSaturation.W);
}

float GloamState::LampShare(const FGloamFloorInfo& Info)
{
	const GloamConditions::FRow* Row = GloamFloorStateLocal::RowOf(Info);
	return Row ? Row->Lamps : 1.f;
}

FLinearColor GloamState::LampColour(const FGloamFloorInfo& Info, const FLinearColor& Usual)
{
	const GloamConditions::FRow* Row = GloamFloorStateLocal::RowOf(Info);
	return Row ? Usual * Row->Lamp : Usual;
}

void GloamState::Arrive(AGloamGameMode& Mode)
{
	if (!GloamFloorStateLocal::RowOf(Mode.GetFloorInfo()) || !Mode.GetWorld()) { return; }
	if (AGloamFloorState* Made = Mode.GetWorld()->SpawnActor<AGloamFloorState>()) { Made->Fill(Mode); }
}

float GloamState::Pace(const AGloamCreature& Who)
{
	const AGloamFloorState* State = AGloamFloorState::Find(&Who);
	return State ? State->PaceAt(Who) : 1.f;
}

float GloamState::BlowPace(const AGloamFoe& Foe)
{
	const AGloamFloorState* State = AGloamFloorState::Find(&Foe);
	return State && !State->IsHall() && State->GetRow()->Rule == GloamConditions::ERule::DeepFreeze ? State->GetRow()->FoePace : 1.f;
}

float GloamState::WarnShare(const AGloamFoe& Foe)
{
	const AGloamFloorState* State = AGloamFloorState::Find(&Foe);
	const AGloamWizard* Hero = State && !State->IsHall() ? AGloamWizard::Find(&Foe) : nullptr;
	if (!Hero) { return 1.f; }
	FVector Way;
	const bool bCarried = State->PullAt(Hero->GetActorLocation(), Way);
	return GloamConditions::WarnShare(State->PaceAt(*Hero), bCarried ? GloamConditions::CurrentPull : 0.f);
}

float GloamState::Hurt(const AGloamCreature& Who, EGloamElement Element)
{
	if (Element != EGloamElement::Ember) { return 1.f; }
	const GloamConditions::FRow* Row = GloamFloorStateLocal::RowNow(&Who);
	return Row && Row->Rule == GloamConditions::ERule::Feverish ? GloamConditions::FeverFire : 1.f;
}

float GloamState::WakeShare(const AGloamFoe& Foe)
{
	const AGloamFloorState* State = AGloamFloorState::Find(&Foe);
	if (!State) { return 1.f; }
	float Share = State->GetRow()->Wake;
	const AGloamWizard* Hero = State->GetRow()->Biome == EGloamBiome::Town ? AGloamWizard::Find(&Foe) : nullptr;
	if (Hero && State->InLamplight(Hero->GetActorLocation()))
	{
		Share *= GloamConditions::LampWake;
		if (GloamConditions::IsLightShy(Foe.GetKind())) { Share *= GloamConditions::LampShy; }
	}
	return Share;
}

bool GloamState::StandsStill(const AGloamFoe& Foe)
{
	if (Foe.IsBoss() || !GloamRegions::IsClockwork(Foe.GetKind())) { return false; }
	const GloamConditions::FRow* Row = GloamFloorStateLocal::RowNow(&Foe);
	return Row && Row->Rule == GloamConditions::ERule::Stopped;
}

float GloamState::CallReach(const FGloamFloorInfo& Info, float Usual)
{
	const float Past = GloamPasts::WakeReach(Info.Way.Past, Usual);
	const GloamConditions::FRow* Row = GloamFloorStateLocal::RowOf(Info);
	return Row && Row->Rule == GloamConditions::ERule::Restless ? Past * GloamConditions::RestlessCalls : Past;
}

float GloamState::StartShare(const UObject* WorldContext)
{
	const AGloamFloorState* State = AGloamFloorState::Find(WorldContext);
	return State && !State->IsHall() && State->GetRow()->Rule == GloamConditions::ERule::DeepFreeze ? GloamConditions::SlideStart : 1.f;
}

float GloamState::StopShare(const UObject* WorldContext)
{
	const AGloamFloorState* State = AGloamFloorState::Find(WorldContext);
	return State && !State->IsHall() && State->GetRow()->Rule == GloamConditions::ERule::DeepFreeze ? GloamConditions::SlideStop : 1.f;
}

float GloamState::HazardClock(const UObject* WorldContext)
{
	const AGloamFloorState* State = AGloamFloorState::Find(WorldContext);
	return !State ? 1.f : State->IsPeace() ? 0.f : State->GetRow()->Hazards;
}

float GloamState::HazardWarn(const UObject* WorldContext)
{
	const AGloamFloorState* State = AGloamFloorState::Find(WorldContext);
	return State && !State->IsHall() ? GloamConditions::WarnShare(State->GetRow()->HeroPace) : 1.f;
}

float GloamState::BreathEvery(const UObject* WorldContext)
{
	const GloamConditions::FRow* Row = GloamFloorStateLocal::RowNow(WorldContext);
	return Row && Row->Rule == GloamConditions::ERule::Dreaming ? GloamConditions::DreamBreath : GloamRegions::BreathEvery;
}

void GloamState::BlowLanded(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach, const FGloamHit& Hit)
{
	GloamSleeper::BlowLanded(WorldContext, From, Reach, Hit);
	// Ticks light nothing: a burning foe would otherwise set fire to whatever it walks over, for as long as it burns.
	if (!Hit.bStatus || (Hit.Element != EGloamElement::Ember && Hit.Element != EGloamElement::Volt)) { return; }
	if (Hit.Element == EGloamElement::Ember) { AGloamRootwell::Heard(WorldContext, From, To, Reach); }      // roots burn in a drought
	AGloamFloorState* State = AGloamFloorState::Find(WorldContext);
	if (State && !State->IsOurs()) { State->Heard(GloamFloorStateLocal::Flat(From), GloamFloorStateLocal::Flat(To), Reach, Hit.Element); }
}

int32 GloamState::Smashed(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach)
{
	AGloamFloorState* State = AGloamFloorState::Find(WorldContext);
	return State ? State->Blow(GloamFloorStateLocal::Flat(From), GloamFloorStateLocal::Flat(To), Reach) : 0;
}

// ---------------------------------------------------------------- The actor

AGloamFloorState::AGloamFloorState()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(Base);
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetIntensity(0.f);
	Flash->SetAttenuationRadius(800.f);
	Flash->SetCastShadows(false);
	Flash->SetVisibility(false);
}

AGloamFloorState* AGloamFloorState::Find(const UObject* WorldContext)
{
	AGloamFloorState* Known = GloamFloorStateLocal::Live.Get();
	return Known && Known->Row && WorldContext && Known->GetWorld() == WorldContext->GetWorld() ? Known : nullptr;
}

void AGloamFloorState::EndPlay(const EEndPlayReason::Type Reason)
{
	if (GloamFloorStateLocal::Live.Get() == this) { GloamFloorStateLocal::Live.Reset(); }
	Super::EndPlay(Reason);
}

void AGloamFloorState::Fill(AGloamGameMode& InMode)
{
	using namespace GloamFloorStateLocal;
	Mode = &InMode;
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	Row = RowOf(Info);
	if (!Row) { return; }
	Plan = FGloamWaysHand::Layout(InMode).Ways;
	bHall = Info.bBossFloor;
	Dice.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x57A7Eu)));
	NextFall = Dice.FRandRange(4.f, 8.f);
	NextSpread = GloamConditions::SpreadEvery;
	Live = this;
	// In the hall of a boss the plan holds what GloamArenas::Lay put there: at the walls, never in his way.
	// The lights that turn are made by AGloamSetPieces; the way round them is ours.
	for (const FIntPoint& Cell : Plan.Beams) { FGloamWaysHand::Flow(InMode).AddDisc(Info.CellToWorld(Cell), 78.f); }
	FillPatches(Info);
	FillSilt(Info);
	FillCurtains(Info);
	FillCurrents(Info);
	FillCrystals(Info);
	FillLamps(Info);
	FillStar(Info);
	FillValves(Info);
}

int32 AGloamFloorState::SheetOf(FName Mesh, EGloamMat Skin, const FLinearColor* Tint)
{
	// One mesh in one skin: the skin's number is part of the name.
	const FName Name(Mesh, static_cast<int32>(Skin) + 1);
	const int32 Known = SheetNames.Find(Name);
	if (Known != INDEX_NONE) { return Known; }
	FTransform Fix;
	UInstancedStaticMeshComponent* Set = GloamFloorThings::Sheet(*this, Base, Mesh, Fix, Skin, Tint);
	if (!Set) { return INDEX_NONE; }
	Parts.Add(Set);
	SheetNames.Add(Name);
	return Sheets.Add({ Set, Fix });
}

AGloamFloorState::FRowOf AGloamFloorState::Add(int32 Sheet, const FTransform& Where)
{
	FRowOf Out;
	if (!Sheets.IsValidIndex(Sheet) || !Sheets[Sheet].Set) { return Out; }
	Out.Sheet = Sheet;
	Out.Index = Sheets[Sheet].Set->GetInstanceCount();
	Sheets[Sheet].Set->AddInstances({ Sheets[Sheet].Fix * Where }, false, true, false);
	return Out;
}

void AGloamFloorState::Show(const FRowOf& Which, const FTransform& Where)
{
	if (!Sheets.IsValidIndex(Which.Sheet) || !Sheets[Which.Sheet].Set) { return; }
	Sheets[Which.Sheet].Set->UpdateInstanceTransform(Which.Index, Sheets[Which.Sheet].Fix * Where, true, true, true);
}

FVector AGloamFloorState::AtWall(const FIntPoint& Cell, double Off, float& OutYaw) const
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector Middle = Info.CellToWorld(Cell);
	OutYaw = GloamConst::CameraYaw + 180.f;
	// The two walls the camera looks at first.
	for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) })
	{
		if (Info.IsOpen(Cell + Way)) { continue; }
		const FVector To(Way.X, Way.Y, 0.0);
		OutYaw = static_cast<float>((-To).Rotation().Yaw);
		return Middle + To * Off;
	}
	return Middle;
}

UPointLightComponent* AGloamFloorState::AddLight(const FVector& At, const FLinearColor& Colour, float Candela, float Radius)
{
	UPointLightComponent* Made = GloamFloorThings::Light(*this, Base, At, Colour, Candela, Radius);
	Parts.Add(Made);
	return Made;
}

void AGloamFloorState::AddBlock(const FVector& At, const FVector& Half, TArray<UBoxComponent*>* Out)
{
	UBoxComponent* Block = GloamFloorThings::Block(*this, Base, At, Half);
	Parts.Add(Block);
	if (Out) { Out->Add(Block); }
}

// ---------------------------------------------------------------- Laying it out

void AGloamFloorState::FillPatches(const FGloamFloorInfo& Info)
{
	using namespace GloamFloorStateLocal;
	// Water of a cracked bell is the builder's: it knows how water looks and that volt runs through it.
	if (Row->Soak != EGloamSoak::Oil && Row->Soak != EGloamSoak::Weed) { return; }
	const bool bOil = Row->Soak == EGloamSoak::Oil;
	const int32 Sheet = bOil ? SheetOf(TEXT("SM_FxPatchB"), EGloamMat::Ink) : SheetOf(TEXT("SM_Kelp_Clutter"), EGloamMat::Count, &DryWeed);
	for (const FIntPoint& Cell : Plan.Patches)
	{
		FPatch& One = Patches.AddDefaulted_GetRef();
		One.At = Info.CellToWorld(Cell) + FVector(Dice.FRandRange(-40.f, 40.f), Dice.FRandRange(-40.f, 40.f), 0.0);
		const double Wide = Dice.FRandRange(0.9f, 1.1f);
		One.Lies = bOil ? FTransform(FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f), One.At + FVector(0.0, 0.0, -1.2), FVector(3.3 * Wide, 2.7 * Wide, 1.0))
			: FTransform(FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f), One.At - FVector(0.0, 0.0, 7.0), FVector(2.1 * Wide, 2.1 * Wide, 1.7));       // only what grows shows, not the edge of its bed
		One.Row = Add(Sheet, One.Lies);
	}
}

void AGloamFloorState::FillSilt(const FGloamFloorInfo& Info)
{
	using namespace GloamFloorStateLocal;
	if (Plan.Silt.Num() == 0) { return; }
	FGloamFlowGrid& Flow = FGloamWaysHand::Flow(*Mode);
	const int32 Mounds = SheetOf(TEXT("SM_SiltMound"));
	const int32 Stones = SheetOf(TEXT("SM_Halls_Rubble"));
	for (const FGloamBar& Bar : Plan.Silt)
	{
		FBar& One = Silt.AddDefaulted_GetRef();
		One.Plan = Bar;
		const FVector Way(Bar.Way.X, Bar.Way.Y, 0.0);
		const FVector Along(-Way.Y, Way.X, 0.0);
		for (const FIntPoint& Cell : Bar.Cells)
		{
			const FVector Middle = Info.CellToWorld(Cell) + Way * HalfCell;
			Flow.BlockEdge(Cell, Cell + Bar.Way);
			AddBlock(Middle, FVector(FMath::Abs(Way.X) * 62.0 + FMath::Abs(Along.X) * HalfCell, FMath::Abs(Way.Y) * 62.0 + FMath::Abs(Along.Y) * HalfCell, SiltHigh * 0.5), &One.Blocks);
			for (int32 Part = 0; Part < 3; ++Part)
			{
				const FVector At = Middle + Along * (Part - 1) * 135.0 + Way * Dice.FRandRange(-26.f, 26.f);
				const bool bStone = Part == 1;
				const FTransform Lies(FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f), At, bStone ? FVector(1.0, 1.0, 2.2) : FVector(1.35, 1.35, Dice.FRandRange(3.9f, 4.8f)));
				One.Rows.Add(Add(bStone ? Stones : Mounds, Lies));
				One.Lie.Add(Lies);
			}
		}
		const FVector First = Info.CellToWorld(Bar.Cells[0]) + Way * HalfCell;
		const FVector Last = Info.CellToWorld(Bar.Cells.Last()) + Way * HalfCell;
		const FVector Side = Bar.Cells.Num() > 1 ? (Last - First).GetSafeNormal2D() : Along;
		One.From = First - Side * HalfCell;
		One.To = Last + Side * HalfCell;
	}
}

void AGloamFloorState::FillCurtains(const FGloamFloorInfo& Info)
{
	using namespace GloamFloorStateLocal;
	const int32 Strands = Plan.Curtains.Num() > 0 ? SheetOf(TEXT("SM_Kelp_Tall")) : INDEX_NONE;
	for (const FGloamBar& Bar : Plan.Curtains)
	{
		FBar& One = Curtains.AddDefaulted_GetRef();
		One.Plan = Bar;
		const FVector Way(Bar.Way.X, Bar.Way.Y, 0.0);
		const FVector Along(-Way.Y, Way.X, 0.0);
		for (const FIntPoint& Cell : Bar.Cells)
		{
			const FVector Middle = Info.CellToWorld(Cell) + Way * HalfCell;
			for (int32 Strand = 0; Strand < 5; ++Strand)
			{
				// They grow down from the lintel, so the plant stands on its head.
				const FTransform Hangs(FRotator(180.f, Dice.FRandRange(0.f, 360.f), 0.f), Middle + Along * (Strand - 2) * 82.0 + Way * Dice.FRandRange(-14.f, 14.f) + FVector(0.0, 0.0, 312.0),
					FVector(0.62, 0.62, Dice.FRandRange(0.98f, 1.1f)));
				One.Rows.Add(Add(Strands, Hangs));
				One.Lie.Add(Hangs);
			}
			// Stops looks and thrown things, but nobody who walks: those ask for WorldStatic by its kind, walkers for what blocks them.
			UBoxComponent* Veil = NewObject<UBoxComponent>(this);
			Veil->SetupAttachment(Base);
			Veil->SetRelativeLocation(Middle + FVector(0.0, 0.0, 155.0));
			Veil->SetBoxExtent(FVector(FMath::Abs(Way.X) * 10.0 + FMath::Abs(Along.X) * HalfCell, FMath::Abs(Way.Y) * 10.0 + FMath::Abs(Along.Y) * HalfCell, 155.0), false);
			Veil->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Veil->SetCollisionObjectType(ECC_WorldStatic);
			Veil->SetCollisionResponseToAllChannels(ECR_Ignore);
			Veil->SetGenerateOverlapEvents(false);
			Veil->SetCanEverAffectNavigation(false);
			Veil->RegisterComponent();
			Parts.Add(Veil);
			One.Blocks.Add(Veil);
		}
		const FVector First = Info.CellToWorld(Bar.Cells[0]) + Way * HalfCell;
		const FVector Last = Info.CellToWorld(Bar.Cells.Last()) + Way * HalfCell;
		const FVector Side = Bar.Cells.Num() > 1 ? (Last - First).GetSafeNormal2D() : Along;
		One.From = First - Side * HalfCell;
		One.To = Last + Side * HalfCell;
	}
}

void AGloamFloorState::FillCurrents(const FGloamFloorInfo& Info)
{
	if (Plan.Currents.Num() == 0) { return; }
	const int32 Sheet = SheetOf(TEXT("SM_FxDisc"), EGloamMat::Water);
	for (const FGloamCurrent& Run : Plan.Currents)
	{
		for (const FIntPoint& Cell : Run.Cells)
		{
			Pulls.Add(Info.ToIndex(Cell), Run.Way);
			// Long drops that overlap: seen from above it is one stream.
			Add(Sheet, FTransform(FRotator(0.f, Run.Way.X != 0 ? 0.f : 90.f, 0.f), Info.CellToWorld(Cell) + FVector(0.0, 0.0, 1.8), FVector(4.9, 2.1, 0.6)));
		}
	}
	Pulls.GetKeys(PullCells);
}

void AGloamFloorState::FillCrystals(const FGloamFloorInfo& Info)
{
	using namespace GloamFloorStateLocal;
	if (Row->Rule != ERule::Singing && Row->Rule != ERule::Milky) { return; }
	const int32 Sheet = SheetOf(TEXT("SM_Reef_Light"));
	FGloamFlowGrid& Flow = FGloamWaysHand::Flow(*Mode);
	for (const FIntPoint& Cell : Plan.Spots)
	{
		float Yaw = 0.f;
		FCrystal& One = Crystals.AddDefaulted_GetRef();
		One.At = AtWall(Cell, 128.0, Yaw);
		Add(Sheet, FTransform(FRotator(0.f, Yaw + Dice.FRandRange(-20.f, 20.f), 0.f), One.At, FVector(1.25, 1.25, 1.1)));
		AddBlock(One.At, FVector(36.0, 36.0, 110.0));
		Flow.AddDisc(One.At, 40.f);
	}
	// Two when they strike, four in the fog. They move to whatever is near.
	for (int32 Index = 0; Index < (Row->Rule == ERule::Milky ? 4 : 2) && Crystals.Num() > 0; ++Index)
	{
		UPointLightComponent* Lit = AddLight(FVector(0.0, 0.0, 160.0), Milk, 0.f, 620.f);
		Lit->SetVisibility(false);
		Glows.Add(Lit);
	}
}

void AGloamFloorState::FillLamps(const FGloamFloorInfo& Info)
{
	using namespace GloamFloorStateLocal;
	if (Row->Rule != ERule::LampsLit && Row->Rule != ERule::LampsOut) { return; }
	const bool bLit = Row->Rule == ERule::LampsLit;
	const int32 Sheet = SheetOf(TEXT("SM_Town_Light"));
	FGloamFlowGrid& Flow = FGloamWaysHand::Flow(*Mode);
	for (const FIntPoint& Cell : Plan.Spots)
	{
		float Yaw = 0.f;
		const int32 Index = Lamps.AddDefaulted();
		const FVector At = AtWall(Cell, 128.0, Yaw);
		Lamps[Index].At = At;
		Add(Sheet, FTransform(FRotator(0.f, Yaw, 0.f), At));
		AddBlock(At, FVector(26.0, 26.0, 110.0));
		Flow.AddDisc(At, 32.f);
		Lamps[Index].Light = AddLight(At + FRotator(0.f, Yaw, 0.f).Vector() * 45.0 + FVector(0.0, 0.0, 205.0), Lamplight, bLit ? LampCandela : 0.f, GloamConditions::LampReach);
		if (bLit) { Lamps[Index].Left = -1.f; continue; }
		Lamps[Index].Light->SetVisibility(false);
		if (AGloamUsable* Handle = FGloamWaysHand::Place(*Mode, EGloamUsable::RoomThing, At))
		{
			Handle->SetVerb(LOCTEXT("LightLamp", "Light the street lamp"));
			Handle->SetReach(200.f);
			Handle->OnUsed.BindUObject(this, &AGloamFloorState::LampUsed, Index);
			Lamps[Index].Handle = Handle;
		}
	}
}

void AGloamFloorState::FillStar(const FGloamFloorInfo& Info)
{
	using namespace GloamFloorStateLocal;
	if (Plan.Crater == INDEX_NONE || !Info.IsOpen(Plan.Star)) { return; }
	const FVector Middle = Info.CellToWorld(Plan.Star);
	// The star lies behind the chest, seen by the camera; both stand inside the ring.
	const FVector Behind = FVector(1.0, 1.0, 0.0).GetSafeNormal() * 135.0;
	Add(SheetOf(TEXT("SM_FxLodestar")), FTransform(FRotator(24.f, 40.f, 12.f), Middle + Behind + FVector(0.0, 0.0, 42.0), FVector(1.15)));
	AddBlock(Middle + Behind, FVector(58.0, 58.0, 60.0));
	FGloamWaysHand::Flow(*Mode).AddDisc(Middle + Behind, 62.f);
	AddLight(Middle + Behind + FVector(0.0, 0.0, 170.0), Starfire, 75.f, 1250.f);
	const float Whole = GloamConditions::StarWarn + GloamConditions::StarBurns + GloamConditions::StarRests;
	for (int32 Index = 0; Index < RingFlames; ++Index)
	{
		FFlame& One = Flames.AddDefaulted_GetRef();
		One.At = Middle + FRotator(0.f, 360.f / RingFlames * Index, 0.f).Vector() * RingAway;
		// Opposite ones burn together, neighbours never: there is always a way in and a way out.
		One.Clock = -Whole / 3.f * (Index % 3);
	}
}

void AGloamFloorState::FillValves(const FGloamFloorInfo& Info)
{
	for (const FIntPoint& Cell : Plan.Valves)
	{
		float Yaw = 0.f;
		AGloamUsable* Thing = FGloamWaysHand::Place(*Mode, EGloamUsable::Valve, AtWall(Cell, 118.0, Yaw));
		if (!Thing) { continue; }
		Thing->SetActorRotation(FRotator(0.f, Yaw, 0.f));
		Thing->SetVerb(LOCTEXT("PeaceValve", "Let the pressure off"));
		Thing->SetLight(FLinearColor(1.f, 0.62f, 0.3f), 12.f, 480.f);
		Thing->OnUsed.BindUObject(this, &AGloamFloorState::ValveUsed);
		Valves.Add(Thing);
	}
}

// ---------------------------------------------------------------- Asked

float AGloamFloorState::PaceAt(const AGloamCreature& Who) const
{
	if (bHall || !Mode) { return 1.f; }
	const bool bFoe = Who.GetTeam() == EGloamTeam::Foe;
	float Share = 1.f;
	const float Own = bFoe ? Row->FoePace : Row->HeroPace;
	if (Own != 1.f)
	{
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		bool bHeld = Row->Soak == EGloamSoak::None;                 // without anything on the floor it holds everywhere
		if (!bHeld)
		{
			const FIntPoint Cell = Info.WorldToCell(Who.GetActorLocation());
			bHeld = Info.InGrid(Cell) && Plan.SoakAt(Info.ToIndex(Cell)) != EGloamSoak::None;
		}
		if (bHeld && bFoe && Row->bLargeWade && GloamConditions::IsLarge(Who.GetSimpleCollisionRadius())) { bHeld = false; }
		if (bHeld) { Share *= Own; }
	}
	if (bFoe && Lamps.Num() > 0)
	{
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(&Who);
		if (Foe && GloamConditions::IsLightShy(Foe->GetKind()) && InLamplight(Who.GetActorLocation())) { Share *= GloamConditions::LampShy; }
	}
	return Share;
}

bool AGloamFloorState::PullAt(const FVector& At, FVector& Out) const
{
	if (Pulls.Num() == 0 || !Mode) { return false; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FIntPoint Cell = Info.WorldToCell(At);
	const FIntPoint* Way = Info.InGrid(Cell) ? Pulls.Find(Info.ToIndex(Cell)) : nullptr;
	if (!Way) { return false; }
	Out = FVector(Way->X, Way->Y, 0.0);
	return true;
}

bool AGloamFloorState::InLamplight(const FVector& At) const
{
	for (const FLamp& One : Lamps) { if (One.Left != 0.f && FVector::DistSquared2D(One.At, At) < FMath::Square(GloamConditions::LampReach)) { return true; } }
	return false;
}

// ---------------------------------------------------------------- Told

int32 AGloamFloorState::Blow(const FVector& From, const FVector& To, float Reach)
{
	using namespace GloamFloorStateLocal;
	if (!Mode || !Mode->IsFloorReady()) { return 0; }
	int32 Count = 0;
	const double Now = GetWorld()->GetTimeSeconds();
	auto Touches = [&](const FBar& One)
	{
		if (One.bOpen) { return false; }
		FVector OnBar;
		FVector OnBlow;
		FMath::SegmentDistToSegmentSafe(One.From, One.To, From, To, OnBar, OnBlow);
		return FVector::DistSquared2D(OnBar, OnBlow) < FMath::Square(Reach + 70.0);
	};
	for (FBar& One : Curtains) { if (Touches(One)) { Open(One, false); ++Count; } }
	for (FBar& One : Silt)
	{
		if (!Touches(One) || Now - One.Last < BlowGap) { continue; }
		One.Last = Now;
		++Count;
		if (++One.Struck >= GloamConditions::SiltBlows) { Open(One, true); continue; }
		// It sinks with every blow, so that one sees how much is left.
		const double Left = 1.0 - 0.26 * One.Struck;
		for (int32 Index = 0; Index < One.Rows.Num(); ++Index)
		{
			FTransform Low = One.Lie[Index];
			Low.SetScale3D(Low.GetScale3D() * FVector(1.0, 1.0, Left));
			Show(One.Rows[Index], Low);
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const FVector Middle = (One.From + One.To) * 0.5 + FVector(0.0, 0.0, 90.0);
			Fx->Motes(EGloamMote::Dust, Middle, FVector::UpVector, 26, 240.f, 0.9f, 2.f, FLinearColor(0.72f, 0.6f, 0.42f));
			Fx->Cue(EGloamCue::SmashPot, Middle, 0.7f + 0.1f * One.Struck);
		}
	}
	return Count;
}

void AGloamFloorState::Open(FBar& Bar, bool bSilt, bool bQuiet)
{
	Bar.bOpen = true;
	for (int32 Index = 0; Index < Bar.Rows.Num(); ++Index)
	{
		FTransform None = Bar.Lie[Index];
		None.SetScale3D(FVector::ZeroVector);
		Show(Bar.Rows[Index], None);
	}
	for (UBoxComponent* Block : Bar.Blocks)
	{
		if (!Block) { continue; }
		Parts.Remove(Block);
		Block->DestroyComponent();
	}
	Bar.Blocks.Reset();
	UGloamFx* Fx = bQuiet ? nullptr : UGloamFx::Get(this);
	const FVector Middle = (Bar.From + Bar.To) * 0.5 + FVector(0.0, 0.0, 120.0);
	if (!bSilt)
	{
		if (Fx)
		{
			Fx->Motes(EGloamMote::Leaf, Middle, -FVector::UpVector, 34, 160.f, 0.9f, 1.8f, FLinearColor(0.10f, 0.42f, 0.27f));
			Fx->Cue(EGloamCue::PageRustle, Middle, 0.7f);
		}
		return;
	}
	FGloamFlowGrid& Flow = FGloamWaysHand::Flow(*Mode);
	for (const FIntPoint& Cell : Bar.Plan.Cells) { Flow.FreeEdge(Cell, Cell + Bar.Plan.Way); }
	FGloamWaysHand::FlowAgain(*Mode);
	if (Fx)
	{
		Fx->Motes(EGloamMote::Dust, Middle, FVector::UpVector, 60, 330.f, 1.f, 2.6f, FLinearColor(0.72f, 0.6f, 0.42f));
		Fx->Motes(EGloamMote::Chip, Middle, FVector::UpVector, 24, 380.f, 0.8f, 1.3f);
		Fx->Cue(EGloamCue::DoorGrind, Middle, 1.4f);
	}
	if (AGloamWizard* Wizard = bQuiet ? nullptr : AGloamWizard::Find(this)) { Wizard->Shake(0.3f); }
}

void AGloamFloorState::Heard(const FVector& From, const FVector& To, float Reach, EGloamElement Element)
{
	if (Element == EGloamElement::Ember)
	{
		for (FPatch& One : Patches)
		{
			if (One.Stage == Lying && FMath::PointDistToSegmentSquared(One.At, From, To) < FMath::Square(Reach + GloamConditions::FireReach)) { Light(One); }
		}
		return;
	}
	if (Row->Rule != GloamConditions::ERule::Singing) { return; }
	int32 First = INDEX_NONE;
	double Best = FMath::Square(Reach + 60.0);
	for (int32 Index = 0; Index < Crystals.Num(); ++Index)
	{
		const double Far = FMath::PointDistToSegmentSquared(Crystals[Index].At, From, To);
		if (Crystals[Index].Stage == Lying && Crystals[Index].Clock >= 0.f && Far < Best) { Best = Far; First = Index; }
	}
	if (First != INDEX_NONE) { Sing(First); }
}

void AGloamFloorState::Light(FPatch& Patch)
{
	Patch.Stage = Warned;
	Patch.Clock = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->WarnCircle(Patch.At, GloamConditions::FireReach, GloamConditions::FireWarn);
		Fx->Motes(EGloamMote::Ember, Patch.At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 8, 140.f, 0.6f, 0.9f);
		Fx->Cue(EGloamCue::HazardWarn, Patch.At, 1.25f);
	}
}

// From crystal to crystal: always the nearest one that has not been reached, as far as the volt carries.
void AGloamFloorState::Sing(int32 First)
{
	using namespace GloamFloorStateLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	int32 At = First;
	for (int32 Step = 0; Step < GloamConditions::SongMost && At != INDEX_NONE; ++Step)
	{
		FCrystal& One = Crystals[At];
		One.Stage = Warned;
		One.Clock = -SongStep * Step;
		if (Fx && Step == 0)
		{
			Fx->WarnCircle(One.At, GloamConditions::SongReach, GloamConditions::SongWarn);
			Fx->Cue(EGloamCue::CoilHum, One.At, 1.4f);
		}
		int32 Next = INDEX_NONE;
		double Best = FMath::Square(static_cast<double>(GloamConditions::SongNext));
		for (int32 Index = 0; Index < Crystals.Num(); ++Index)
		{
			const double Far = FVector::DistSquared2D(Crystals[Index].At, One.At);
			if (Crystals[Index].Stage == Lying && Far < Best) { Best = Far; Next = Index; }
		}
		if (Fx && Next != INDEX_NONE) { Fx->Beam(One.At + FVector(0.0, 0.0, 170.0), Crystals[Next].At + FVector(0.0, 0.0, 170.0), 10.f, 0.35f + SongStep * Step, EGloamElement::Volt); }
		At = Next;
	}
}

// Foes have far more health than the hero deals with, so the same blow counts for more on them. It strikes a little inside its mark.
void AGloamFloorState::Struck(const FVector& At, float Reach, float HeroShare, float FoeShare, EGloamElement Element, float Push, bool bStatus)
{
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	const float Inside = FMath::Max(Reach - GloamFair::CircleEdge, 20.f);
	FGloamHit Hit;
	Hit.Element = Element;
	Hit.PushSpeed = Push;
	Hit.Origin = At;
	Hit.bStatus = bStatus;
	Hit.Amount = 9.f * HeroShare * GloamRules::FoeDamageScale(Floor);
	bOurs = true;
	AGloamCreature::HitCircle(GetWorld(), At, Inside, Hit, EGloamTeam::Hero, nullptr);
	Hit.Amount = 22.f * FoeShare * GloamRules::FoeHealthScale(Floor);
	AGloamCreature::HitCircle(GetWorld(), At, Inside, Hit, EGloamTeam::Foe, nullptr);
	bOurs = false;
}

void AGloamFloorState::Flare(const FVector& At, const FLinearColor& Colour, float Candela)
{
	Flash->SetRelativeLocation(At + FVector(0.0, 0.0, 130.0));
	Flash->SetLightColor(Colour);
	FlashFull = Candela;
	FlashLeft = 0.35f;
	Flash->SetVisibility(true);
}

void AGloamFloorState::ValveUsed(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	Peace = GloamConditions::PeaceSeconds;
	ValveRest = GloamFloorStateLocal::ValveSleeps;
	for (const TWeakObjectPtr<AGloamUsable>& Entry : Valves) { if (AGloamUsable* One = Entry.Get()) { One->SetReady(false); One->OpenLid(); } }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::Lever, Thing->GetActorLocation());
		Fx->Motes(EGloamMote::Steam, Thing->GetActorLocation() + FVector(0.0, 0.0, 110.0), FVector::UpVector, 40, 420.f, 0.3f, 2.f);
	}
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("Peace", "The vents hold their breath for ten seconds."), GloamFloorStateLocal::Lamplight); }
}

void AGloamFloorState::LampUsed(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	if (!Lamps.IsValidIndex(Index)) { return; }
	Lamps[Index].Left = GloamConditions::LampSeconds;
	Thing->SetReady(false);
	if (Lamps[Index].Light) { Lamps[Index].Light->SetVisibility(true); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::LampLit, Lamps[Index].At);
		Fx->Motes(EGloamMote::Ember, Lamps[Index].At + FVector(0.0, 0.0, 205.0), FVector::UpVector, 14, 150.f, 0.7f, 0.9f);
	}
}

// ---------------------------------------------------------------- Every frame

void AGloamFloorState::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (FlashLeft > 0.f)
	{
		FlashLeft = FMath::Max(0.f, FlashLeft - DeltaTime);
		Flash->SetIntensity(FlashFull * FMath::Square(FlashLeft / 0.35f));
		if (FlashLeft <= 0.f) { Flash->SetVisibility(false); }
	}
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Row || !Mode || !Mode->IsFloorReady() || !Wizard) { return; }
	const FVector Hero = GloamFloorStateLocal::Flat(Wizard->GetActorLocation());
	Peace = FMath::Max(0.f, Peace - DeltaTime);
	if (ValveRest > 0.f)
	{
		ValveRest -= DeltaTime;
		if (ValveRest <= 0.f) { for (const TWeakObjectPtr<AGloamUsable>& Entry : Valves) { if (AGloamUsable* One = Entry.Get()) { One->ShutLid(); One->SetReady(true); } } }
	}
	if (Patches.Num() > 0) { TickPatches(DeltaTime, Hero); }
	if (Pulls.Num() > 0) { TickCurrents(DeltaTime, Hero); }
	if (Crystals.Num() > 0) { TickCrystals(DeltaTime, Hero); }
	if (Lamps.Num() > 0) { TickLamps(DeltaTime); }
	if (Flames.Num() > 0) { TickStar(DeltaTime, Hero); }
	switch (Row->Rule)
	{
	case GloamConditions::ERule::Burnt:
	case GloamConditions::ERule::Feverish:    TickFalling(DeltaTime, Hero); break;
	case GloamConditions::ERule::CrackedBell: TickSpread(DeltaTime); break;
	case GloamConditions::ERule::GoodOrder:   TickWalkers(DeltaTime, Hero); break;
	default: break;
	}
}

void AGloamFloorState::TickPatches(float DeltaTime, const FVector& Hero)
{
	using namespace GloamFloorStateLocal;
	using namespace GloamConditions;
	UGloamFx* Fx = UGloamFx::Get(this);
	int32 Burn = 0;
	for (const FPatch& One : Patches) { Burn += One.Stage == Warned || One.Stage == Burning; }
	const bool bOil = Row->Soak == EGloamSoak::Oil;
	TArray<FVector, TInlineAllocator<8>> Catching;
	for (FPatch& One : Patches)
	{
		if (One.Stage == Lying) { continue; }
		One.Clock += DeltaTime;
		if (One.Stage == Warned)
		{
			if (One.Clock < FireWarn) { continue; }
			One.Stage = Burning;
			One.Clock = One.Beat = 0.f;
			if (Fx)
			{
				One.Pool = Fx->Pool(One.At, FireReach, GloamSky::Stay(EGloamElement::Ember, FireLasts), EGloamElement::Ember);
				Fx->Burst(One.At, FireReach, EGloamElement::Ember, 0.7f);
				if (FVector::DistSquared2D(One.At, Hero) < FMath::Square(1300.0)) { Fx->Cue(EGloamCue::HazardHit, One.At, 1.2f); }
			}
			Flare(One.At, Starfire, 80.f);
			Struck(One.At, FireReach, FireShare, FireShare * 3.f, EGloamElement::Ember, 0.f, true);
			Catching.Add(One.At);
		}
		else if (One.Stage == Burning)
		{
			One.Beat += DeltaTime;
			if (One.Beat >= FireEvery)
			{
				One.Beat -= FireEvery;
				Struck(One.At, FireReach, FireShare, FireShare * 3.f, EGloamElement::Ember, 0.f, false);
			}
			// Weed shrinks away in its own fire; oil is simply gone.
			FTransform Less = One.Lies;
			Less.SetScale3D(Less.GetScale3D() * FMath::Clamp(1.f - One.Clock / GloamSky::Stay(EGloamElement::Ember, FireLasts), 0.f, 1.f));
			Show(One.Row, Less);
			if (One.Clock < GloamSky::Stay(EGloamElement::Ember, FireLasts)) { continue; }
			One.Stage = Gone;
			One.Clock = 0.f;
			One.Pool = 0;
			if (Fx) { Fx->Scar(One.At, FireReach, EGloamElement::Ember); }
		}
		else if (bOil && One.Clock >= FireRest)
		{
			// It seeps back, and burns again only once it lies there whole.
			const float Part = FMath::Clamp((One.Clock - FireRest) / 2.f, 0.f, 1.f);
			FTransform Back = One.Lies;
			Back.SetScale3D(Back.GetScale3D() * Part);
			Show(One.Row, Back);
			if (Part >= 1.f) { One.Stage = Lying; One.Clock = 0.f; }
		}
	}
	for (const FVector& From : Catching)
	{
		for (FPatch& One : Patches)
		{
			if (Burn >= MostFlames) { return; }
			if (One.Stage == Lying && FVector::DistSquared2D(One.At, From) < FMath::Square(FireNext)) { Light(One); ++Burn; }
		}
	}
}

void AGloamFloorState::TickCurrents(float DeltaTime, const FVector& Hero)
{
	auto Carry = [&](AGloamCreature& Body)
	{
		FVector Way;
		if (PullAt(Body.GetActorLocation(), Way)) { Body.AddActorWorldOffset(Way * GloamConditions::CurrentPull * DeltaTime, true); }
	};
	for (const TWeakObjectPtr<AGloamCreature>& Entry : AGloamCreature::HeroSide(GetWorld())) { if (AGloamCreature* Body = Entry.Get()) { if (Body->IsUp()) { Carry(*Body); } } }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		// Whoever sleeps lies firmly; what is rooted or under the ground does too.
		if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsBoss() && !Foe->IsBuried() && !GloamFloorStateLocal::IsGrown(*Foe)) { Carry(*Foe); }
	}
	NextMote -= DeltaTime;
	UGloamFx* Fx = NextMote <= 0.f ? UGloamFx::Get(this) : nullptr;
	if (!Fx) { return; }
	NextMote = 0.07f;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (int32 Try = 0; Try < 6; ++Try)
	{
		const int32 Index = PullCells[Dice.RandHelper(PullCells.Num())];
		const FVector At = Info.CellToWorld(FIntPoint(Index % Info.Width, Index / Info.Width));
		if (FVector::DistSquared2D(At, Hero) > FMath::Square(1500.0)) { continue; }
		const FIntPoint Way = Pulls[Index];
		const FVector Aside(-Way.Y, Way.X, 0.0);
		Fx->Motes(EGloamMote::Bubble, At + Aside * Dice.FRandRange(-90.f, 90.f) + FVector(0.0, 0.0, 9.0), FVector(Way.X, Way.Y, 0.0), 3, 330.f, 0.06f, 1.4f, FLinearColor(0.7f, 0.92f, 1.f));
	}
}

void AGloamFloorState::TickCrystals(float DeltaTime, const FVector& Hero)
{
	using namespace GloamFloorStateLocal;
	using namespace GloamConditions;
	UGloamFx* Fx = UGloamFx::Get(this);
	for (FCrystal& One : Crystals)
	{
		if (One.Stage == Lying) { continue; }
		const float Before = One.Clock;
		One.Clock += DeltaTime;
		if (One.Stage == Warned)
		{
			// The mark of the next one appears when the volt gets there, and then lasts as long as the first.
			if (Before < 0.f && One.Clock >= 0.f && Fx) { Fx->WarnCircle(One.At, SongReach, SongWarn); Fx->Cue(EGloamCue::CoilHum, One.At, 1.5f); }
			if (One.Clock < SongWarn) { continue; }
			One.Stage = Gone;
			One.Clock = 0.f;
			if (Fx)
			{
				Fx->Burst(One.At, SongReach, EGloamElement::Volt, 0.9f);
				Fx->Sparks(One.At + FVector(0.0, 0.0, 170.0), FVector::UpVector, 16, EGloamElement::Volt);
				Fx->Cue(EGloamCue::HazardHit, One.At, 1.5f);
			}
			Flare(One.At, GloamElementColour(EGloamElement::Volt), 110.f);
			Struck(One.At, SongReach, SongShare, SongShare * 3.f, EGloamElement::Volt, 160.f, true);
		}
		else if (One.Clock >= SongRest) { One.Stage = Lying; One.Clock = 0.f; }
	}

	// Lights for whichever is near: a few looks a second are enough, the light itself fades in every frame.
	const bool bMilky = Row->Rule == ERule::Milky;
	NextGlow -= DeltaTime;
	if (NextGlow <= 0.f)
	{
		NextGlow = 0.15f;
		TArray<TPair<double, int32>, TInlineAllocator<32>> Near;
		for (int32 Index = 0; Index < Crystals.Num(); ++Index)
		{
			if (!bMilky && Crystals[Index].Stage != Warned) { continue; }
			double Far = FVector::DistSquared2D(Crystals[Index].At, Hero);
			if (bMilky)
			{
				// Foes count as well: a light behind the fog says that somebody walks there.
				bool bFelt = Far < FMath::Square(MilkyFeels);
				for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
				{
					if (bFelt) { break; }
					const AGloamFoe* Foe = Entry.Get();
					bFelt = Foe && Foe->IsUp() && Foe->IsAwake() && FVector::DistSquared2D(Foe->GetActorLocation(), Crystals[Index].At) < FMath::Square(MilkyFeels);
				}
				if (!bFelt) { continue; }
			}
			if (Far < FMath::Square(Awake)) { Near.Add(TPair<double, int32>(Far, Index)); }
		}
		Near.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
		for (int32 Index = 0; Index < Glows.Num(); ++Index)
		{
			const bool bOn = Near.IsValidIndex(Index);
			if (bOn) { Glows[Index]->SetRelativeLocation(Crystals[Near[Index].Value].At + FVector(0.0, 0.0, 170.0)); }
			Glows[Index]->SetIntensity(bOn ? (bMilky ? 34.f : 60.f) : 0.f);
			Glows[Index]->SetVisibility(bOn);
		}
	}
}

void AGloamFloorState::TickLamps(float DeltaTime)
{
	for (FLamp& One : Lamps)
	{
		if (One.Left <= 0.f) { continue; }
		One.Left = FMath::Max(0.f, One.Left - DeltaTime);
		// The last seven seconds it gutters, so that nobody is surprised by the dark.
		const float Dying = FMath::Clamp(One.Left / 7.f, 0.f, 1.f);
		if (One.Light) { One.Light->SetIntensity(GloamFloorStateLocal::LampCandela * Dying * (Dying < 1.f ? 0.8f + 0.2f * FMath::Sin(One.Left * 19.f) : 1.f)); }
		if (One.Left > 0.f) { continue; }
		if (One.Light) { One.Light->SetVisibility(false); }
		if (AGloamUsable* Handle = One.Handle.Get()) { Handle->SetReady(true); }
	}
}

void AGloamFloorState::TickStar(float DeltaTime, const FVector& Hero)
{
	using namespace GloamConditions;
	if (FVector::DistSquared2D(Mode->GetFloorInfo().CellToWorld(Plan.Star), Hero) > FMath::Square(GloamFloorStateLocal::Awake)) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	for (FFlame& One : Flames)
	{
		One.Clock += DeltaTime;
		if (One.Stage == Lying)
		{
			if (One.Clock < StarRests) { continue; }
			One.Stage = Warned;
			One.Clock = 0.f;
			if (Fx) { Fx->WarnCircle(One.At, StarReach, StarWarn); }
		}
		else if (One.Stage == Warned)
		{
			if (One.Clock < StarWarn) { continue; }
			One.Stage = Burning;
			One.Clock = One.Beat = 0.f;
			if (Fx) { Fx->Pool(One.At, StarReach, StarBurns, EGloamElement::Ember); }
			Struck(One.At, StarReach, FireShare, FireShare * 3.f, EGloamElement::Ember, 0.f, true);
		}
		else
		{
			One.Beat += DeltaTime;
			if (One.Beat >= FireEvery) { One.Beat -= FireEvery; Struck(One.At, StarReach, FireShare, FireShare * 3.f, EGloamElement::Ember, 0.f, false); }
			if (One.Clock >= StarBurns) { One.Stage = Lying; One.Clock = 0.f; }
		}
	}
}

// Shelves that let go of their books, and steam that finds a way through the floor.
void AGloamFloorState::TickFalling(float DeltaTime, const FVector& Hero)
{
	using namespace GloamConditions;
	const bool bBooks = Row->Rule == ERule::Burnt;
	const float Reach = bBooks ? BookReach : SteamReach;
	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 Index = Falling.Num() - 1; Index >= 0; --Index)
	{
		FFalling& One = Falling[Index];
		One.Left -= DeltaTime;
		if (One.Left > 0.f) { continue; }
		const FVector At = One.At;
		Falling.RemoveAtSwap(Index);
		if (Fx)
		{
			if (bBooks)
			{
				Fx->Motes(EGloamMote::Page, At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 26, 260.f, 0.9f, 1.4f);
				Fx->Motes(EGloamMote::Ash, At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 20, 180.f, 1.f, 1.2f);
				Fx->Cue(EGloamCue::SmashWood, At, 0.8f);
			}
			else
			{
				Fx->Motes(EGloamMote::Steam, At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 44, 620.f, 0.25f, 2.2f);
				Fx->Haze(At, Reach, 0.9f);
				Fx->Cue(EGloamCue::HazardHit, At, 0.8f);
			}
		}
		Struck(At, Reach, bBooks ? BookShare : SteamShare, (bBooks ? BookShare : SteamShare) * 3.f, bBooks ? EGloamElement::Force : EGloamElement::Ember, bBooks ? 0.f : 220.f, true);
	}
	NextFall -= DeltaTime;
	if (NextFall > 0.f) { return; }
	NextFall = bBooks ? Dice.FRandRange(BookFirst, BookLast) : Dice.FRandRange(SteamFirst, SteamLast);
	// Near the hero, but not always on him: a place in sight, for books one below a wall.
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FIntPoint Here = Info.WorldToCell(Hero);
	for (int32 Try = 0; Try < 14; ++Try)
	{
		const FIntPoint Cell = Here + FIntPoint(Dice.RandRange(-2, 2), Dice.RandRange(-2, 2));
		if (!Info.IsOpen(Cell) || Info.Cells[Info.ToIndex(Cell)] != EGloamCell::Room || Plan.Kept.Contains(Cell)) { continue; }
		float Yaw = 0.f;
		const bool bWall = !Info.IsOpen(Cell + FIntPoint(1, 0)) || !Info.IsOpen(Cell + FIntPoint(0, 1));
		if (bBooks && !bWall) { continue; }
		const FVector At = bBooks ? AtWall(Cell, 70.0, Yaw) : Info.CellToWorld(Cell) + FVector(Dice.FRandRange(-120.f, 120.f), Dice.FRandRange(-120.f, 120.f), 0.0);
		Falling.Add({ At, bBooks ? BookWarn : SteamWarn });
		if (Fx)
		{
			Fx->WarnCircle(At, Reach, bBooks ? BookWarn : SteamWarn);
			Fx->Motes(bBooks ? EGloamMote::Page : EGloamMote::Steam, At + FVector(0.0, 0.0, bBooks ? 260.0 : 10.0), bBooks ? -FVector::UpVector : FVector::UpVector, 7, 90.f, 0.5f);
			Fx->Cue(bBooks ? EGloamCue::PageRustle : EGloamCue::HazardWarn, At, bBooks ? 0.8f : 0.7f);
		}
		return;
	}
}

void AGloamFloorState::Spread(int32 Cells, TArray<FIntPoint>& OutFresh)
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (int32 Count = 0; Count < Cells && Spreads < Plan.Spread.Num(); ++Count, ++Spreads)
	{
		const FIntPoint Cell = Plan.Spread[Spreads];
		if (!Info.IsOpen(Cell)) { continue; }
		OutFresh.Add(Cell);
		const int32 Index = Info.ToIndex(Cell);
		if (Plan.Soak.IsValidIndex(Index)) { Plan.Soak[Index] = EGloamSoak::Water; }
	}
	if (AGloamFloorBuilder* Builder = FGloamWaysHand::Builder(*Mode)) { Builder->Flood(OutFresh); }
}

AGloamFloorState::FKept AGloamFloorState::Keep() const
{
	FKept Out;
	Out.Marks.Reserve(Silt.Num() + Curtains.Num() + Patches.Num());
	for (const FBar& One : Silt) { Out.Marks.Add(One.bOpen ? 1 : 0); }
	for (const FBar& One : Curtains) { Out.Marks.Add(One.bOpen ? 1 : 0); }
	for (const FPatch& One : Patches) { Out.Marks.Add(One.Stage == Lying ? 0 : 1); }       // what burns just now is burnt by then
	for (const FLamp& One : Lamps) { Out.Lamps.Add(One.Left); }
	Out.Spreads = Spreads;
	Out.ValveRest = ValveRest;
	return Out;
}

void AGloamFloorState::Restore(const FKept& Kept)
{
	if (Kept.Marks.Num() == Silt.Num() + Curtains.Num() + Patches.Num())
	{
		int32 At = 0;
		for (FBar& One : Silt) { if (Kept.Marks[At++] != 0 && !One.bOpen) { Open(One, true, true); } }
		for (FBar& One : Curtains) { if (Kept.Marks[At++] != 0 && !One.bOpen) { Open(One, false, true); } }
		for (FPatch& One : Patches)
		{
			if (Kept.Marks[At++] == 0) { continue; }
			One.Stage = Gone;                                       // oil seeps back in its own time
			One.Clock = 0.f;
			FTransform None = One.Lies;
			None.SetScale3D(FVector::ZeroVector);
			Show(One.Row, None);
		}
	}
	if (Kept.Lamps.Num() == Lamps.Num())
	{
		for (int32 Index = 0; Index < Lamps.Num(); ++Index)
		{
			if (Kept.Lamps[Index] <= 0.f || Lamps[Index].Left < 0.f) { continue; }
			Lamps[Index].Left = FMath::Min(Kept.Lamps[Index], GloamConditions::LampSeconds);
			if (Lamps[Index].Light) { Lamps[Index].Light->SetVisibility(true); }       // TickLamps says how bright
			if (AGloamUsable* Handle = Lamps[Index].Handle.Get()) { Handle->SetReady(false); }
		}
	}
	if (Kept.Spreads > Spreads)
	{
		TArray<FIntPoint> Fresh;
		Spread(FMath::Min(Kept.Spreads, Plan.Spread.Num()) - Spreads, Fresh);
	}
	ValveRest = FMath::Clamp(Kept.ValveRest, 0.f, GloamFloorStateLocal::ValveSleeps);
	if (ValveRest > 0.f) { for (const TWeakObjectPtr<AGloamUsable>& Entry : Valves) { if (AGloamUsable* One = Entry.Get()) { One->SetReady(false); One->OpenLid(); } } }
}

void AGloamFloorState::TickSpread(float DeltaTime)
{
	NextSpread -= DeltaTime;
	if (NextSpread > 0.f || Spreads >= Plan.Spread.Num()) { return; }
	NextSpread = GloamConditions::SpreadEvery;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	TArray<FIntPoint> Fresh;
	Spread(GloamConditions::SpreadCells, Fresh);
	UGloamFx* Fx = UGloamFx::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Fx || !Wizard) { return; }
	for (const FIntPoint& Cell : Fresh)
	{
		const FVector At = Info.CellToWorld(Cell);
		if (FVector::DistSquared2D(At, Wizard->GetActorLocation()) < FMath::Square(1800.0)) { Fx->Motes(EGloamMote::Splash, At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 18, 210.f, 0.9f, 1.3f); }
	}
}

// ---------------------------------------------------------------- Rounds in the archive

void AGloamFloorState::PickWalkers()
{
	using namespace GloamFloorStateLocal;
	bPicked = true;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamFlowGrid& Flow = FGloamWaysHand::Flow(*Mode);
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		if (Walkers.Num() >= MostWalkers) { return; }
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsAwake() || Foe->IsBoss() || Foe->IsBuried() || GloamFloorStateLocal::IsGrown(*Foe) || GloamRules::Foe(Foe->GetKind()).bAnimal || Dice.FRand() > 0.6f) { continue; }
		const FVector Home = Flat(Foe->GetActorLocation());
		// To and fro along the longest free line out of eight.
		FVector Best = Home;
		for (int32 Way = 0; Way < 8; ++Way)
		{
			const FVector To = Home + FRotator(0.f, 45.f * Way + Dice.FRandRange(-12.f, 12.f), 0.f).Vector() * Dice.FRandRange(500.f, 1100.f);
			if (Info.IsOpen(Info.WorldToCell(To)) && Flow.IsFree(To, 40.f) && Flow.IsLineClear(Home, To) && FVector::DistSquared2D(Home, To) > FVector::DistSquared2D(Home, Best)) { Best = To; }
		}
		if (FVector::DistSquared2D(Home, Best) < FMath::Square(450.0)) { continue; }
		FWalker& One = Walkers.AddDefaulted_GetRef();
		One.Foe = Foe;
		One.A = Home;
		One.B = Best;
		One.Rest = Dice.FRandRange(0.f, 2.f);
	}
}

void AGloamFloorState::TickWalkers(float DeltaTime, const FVector& Hero)
{
	using namespace GloamFloorStateLocal;
	if (!bPicked) { PickWalkers(); }
	for (int32 Index = Walkers.Num() - 1; Index >= 0; --Index)
	{
		FWalker& One = Walkers[Index];
		AGloamFoe* Foe = One.Foe.Get();
		// Once it has seen the hero it belongs to its own brain, for good.
		if (!Foe || !Foe->IsUp() || Foe->IsAwake()) { Walkers.RemoveAtSwap(Index); continue; }
		UCharacterMovementComponent* Legs = Foe->GetCharacterMovement();
		const bool bNear = FVector::DistSquared2D(Foe->GetActorLocation(), Hero) < FMath::Square(Awake);
		if (Legs->IsComponentTickEnabled() != bNear) { Legs->SetComponentTickEnabled(bNear); }
		if (!bNear) { continue; }
		if (One.Rest > 0.f) { One.Rest -= DeltaTime; continue; }
		const FVector To = One.bBack ? One.A : One.B;
		const FVector Off = Flat(To - Foe->GetActorLocation());
		if (Off.SizeSquared() < FMath::Square(45.0) || One.Stuck > 1.2f)
		{
			One.bBack = !One.bBack;
			One.Rest = Dice.FRandRange(1.f, 2.6f);
			One.Stuck = 0.f;
			Legs->StopMovementImmediately();
			continue;
		}
		const FVector Way = Off.GetSafeNormal2D();
		Legs->MaxWalkSpeed = GloamRules::Foe(Foe->GetKind()).Speed * GloamConditions::PatrolPace;
		One.Stuck = Foe->GetVelocity().SizeSquared2D() < FMath::Square(20.0) ? One.Stuck + DeltaTime : 0.f;
		Foe->AddMovementInput(Way);
		Foe->SetActorRotation(FMath::RInterpConstantTo(Foe->GetActorRotation(), FRotator(0.0, Way.Rotation().Yaw, 0.0), DeltaTime, 220.f));
	}
}

// ---------------------------------------------------------------- For the console

void AGloamFloorState::SetOff()
{
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Wizard || !Mode) { return; }
	const FVector Here = GloamFloorStateLocal::Flat(Wizard->GetActorLocation());
	Heard(Here, Here, 900.f, EGloamElement::Ember);
	Heard(Here, Here, 900.f, EGloamElement::Volt);
	NextFall = NextSpread = 0.f;
}

FString AGloamFloorState::Report() const
{
	int32 Soaked = 0;
	for (const EGloamSoak One : Plan.Soak) { Soaked += One != EGloamSoak::None; }
	return FString::Printf(TEXT("%s%s: %d soaked cells, %d patches, %d walls of silt, %d curtains, %d cells that pull, %d crystals, %d lamps, %d valves, %d lights that turn, %d walkers, %d cells reached by the water"),
		*Row->Id.ToString(), bHall ? TEXT(" (hall of a boss)") : TEXT(""), Soaked, Patches.Num(), Silt.Num(), Curtains.Num(), Pulls.Num(), Crystals.Num(), Lamps.Num(), Valves.Num(), Plan.Beams.Num(), Walkers.Num(), Spreads);
}

#undef LOCTEXT_NAMESPACE
