#include "GloamRegions.h"

#include "GloamFoe.h"
#include "GloamFloorState.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamLayout.h"
#include "GloamLayoutShapes4.h"
#include "GloamPickup.h"
#include "GloamRules.h"
#include "GloamSetPieces.h"
#include "GloamSleeper.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeTools.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Rules/GloamChart.h"
#include "World/GloamAir.h"

#define LOCTEXT_NAMESPACE "GloamRegions"

// ---------------------------------------------------------------- Rules

bool GloamRegions::IsNew(EGloamBiome Biome) { return Biome == EGloamBiome::Town || Biome == EGloamBiome::Maw; }

EGloamBiome GloamRegions::BiomeNow(const FGloamHeroSave& Hero, int32 Floor)
{
	// The chart keeps the plain order by itself down to floor 35 and wherever no road was chosen.
	const EGloamBiome Chosen = GloamChart::BiomeAt(Hero, Floor);
	return Chosen < EGloamBiome::Count ? Chosen : GloamRules::BiomeFor(Floor, Hero.HeroSeed);
}

FText GloamRegions::ShapeLine(EGloamShape4 Shape)
{
	switch (Shape)
	{
	case EGloamShape4::LongCut: return LOCTEXT("ShapeLongCut", "The Long Cut");
	case EGloamShape4::Quarter: return LOCTEXT("ShapeQuarter", "The Quarter");
	default:                    return FText::GetEmpty();
	}
}

const TCHAR* GloamRegions::WorkName(EGloamRegionWork Kind)
{
	static const TCHAR* Names[] = { TEXT("Carousel"), TEXT("ClockTower"), TEXT("PostTube"), TEXT("TinOrchestra"), TEXT("SleepingHeart"), TEXT("NerveHarp"), TEXT("SwallowedFerry"), TEXT("DreamPool") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamRegionWork::Count), "One name for each");
	return Kind < EGloamRegionWork::Count ? Names[static_cast<int32>(Kind)] : TEXT("?");
}

const TCHAR* GloamRegions::HazardName(EGloamRegionHazard Kind)
{
	static const TCHAR* Names[] = { TEXT("Tram"), TEXT("Leak"), TEXT("Gulp"), TEXT("Sour") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamRegionHazard::Count), "One name for each");
	return Kind < EGloamRegionHazard::Count ? Names[static_cast<int32>(Kind)] : TEXT("?");
}

EGloamRegionHazard GloamRegions::HazardAt(EGloamBiome Biome, int32 Seed, int32 Index)
{
	if (Biome == EGloamBiome::Town) { return EGloamRegionHazard::Leak; }
	// Turn about, so that a floor with two of them has one of each.
	const uint32 Coin = HashCombine(static_cast<uint32>(Seed), 0x6A17u) & 1u;
	return ((static_cast<uint32>(Index) + Coin) & 1u) == 0 ? EGloamRegionHazard::Gulp : EGloamRegionHazard::Sour;
}

float GloamRegions::SourSize(float Clock)
{
	if (Clock < 0.f) { return 0.f; }
	if (Clock < SourGrows) { return FMath::Lerp(SourLeast, SourMost, Clock / SourGrows); }
	Clock -= SourGrows;
	if (Clock < SourStays) { return SourMost; }
	Clock -= SourStays;
	return Clock < SourShrinks ? FMath::Lerp(SourMost, 0.f, Clock / SourShrinks) : 0.f;
}

float GloamRegions::Breath(float Clock, bool bOut)
{
	if (Clock < 0.f || Clock >= BreathLasts) { return 0.f; }
	// Swells and dies away, so that nobody is jerked along.
	const float Part = Clock / BreathLasts;
	const float Swell = FMath::Clamp(FMath::Min(Part, 1.f - Part) * 6.f, 0.f, 1.f);
	return bOut ? -Swell : Swell;
}

float GloamRegions::BreathPace(float Breath, const FVector& Velocity, const FVector& Along)
{
	const FVector Way = Velocity.GetSafeNormal2D();
	if (Way.IsZero()) { return 1.f; }
	return 1.f + BreathShare * Breath * static_cast<float>(FMath::Clamp(Way | Along, -1.0, 1.0));
}

float GloamRegions::SourFactor(float Armour, int32 Floor)
{
	const float Hard = 1.f - GloamRules::ArmourCut(Armour, Floor);
	const float Soft = 1.f - GloamRules::ArmourCut(Armour * (1.f - SourSoft), Floor);
	return Hard > 0.01f ? FMath::Clamp(Soft / Hard, 1.f, 1.5f) : 1.f;
}

bool GloamRegions::IsClockwork(EGloamFoeKind Kind)
{
	return Kind == EGloamFoeKind::BrassUsher || Kind == EGloamFoeKind::ChimeTender || Kind == EGloamFoeKind::TinWarden || Kind == EGloamFoeKind::WaxDancer;
}

bool GloamRegions::IsSmall(EGloamFoeKind Kind)
{
	if (Kind >= EGloamFoeKind::Count) { return false; }
	const FGloamFoeInfo& Row = GloamRules::Foe(Kind);
	return !Row.bBoss && Row.Speed > 0.f && Row.PackCost <= 0.6f && Row.CapsuleRadius <= 34.f;
}

bool GloamRegions::AllFair()
{
	// A calm player has half a second to look up, the slowest class walks 500 cm/s, and the gulp pulls at the feet meanwhile.
	const float Gulp = GloamFair::FairReaction + GloamFair::OutOfCircle(GulpReach) / (GloamFair::WalkSpeed - GulpPull);
	const float Sour = (SourMost - SourLeast) / SourGrows;
	return GloamFair::Needs(GloamFair::OutOfLine(TramHalf)) <= TramWarn
		&& GloamFair::Needs(GloamFair::OutOfCircle(LeakReach)) <= LeakWarn
		&& GloamFair::Needs(GloamFair::OutOfCircle(SpitReach)) <= SpitWarn
		&& Gulp <= GulpWarn
		&& Sour <= GloamFair::WalkSpeed * 0.25f;
}

TArray<FGloamRail> GloamRegions::Rails(const FGloamLayout& Layout)
{
	TArray<FGloamRail> Out;
	if (Layout.Style == EGloamFloorStyle::Arena || Layout.Style == EGloamFloorStyle::Mooring || Layout.Start.X < 0) { return Out; }

	// Where no rail may lie: beside anything one stands still for, and in rooms that are built up.
	TArray<bool> Shut;
	Shut.Init(false, Layout.Width * Layout.Height);
	auto Close = [&Layout, &Shut](const FIntPoint& Middle, int32 Reach)
	{
		if (Middle.X < 0) { return; }
		for (int32 Y = Middle.Y - Reach; Y <= Middle.Y + Reach; ++Y)
		{
			for (int32 X = Middle.X - Reach; X <= Middle.X + Reach; ++X) { if (Layout.InGrid(FIntPoint(X, Y))) { Shut[Y * Layout.Width + X] = true; } }
		}
	};
	Close(Layout.Start, 2);
	for (const FIntPoint& C : { Layout.Exit, Layout.EventCell, Layout.ShrineCell }) { Close(C, 1); }
	for (const FIntPoint& C : Layout.LampCells) { Close(C, 1); }
	for (const FIntPoint& C : Layout.ChestCells) { Close(C, 1); }
	for (const FIntPoint& C : Layout.HazardCells) { Close(C, 1); }
	// Hatches, machines, pools to fish in, and what a border has lent: a tram would drive through them.
	for (const FIntPoint& C : Layout.Ways.Kept) { Close(C, 0); }
	for (const FGloamNook& Nook : Layout.Secrets) { Close(Nook.Door, 1); }
	if (Layout.Vault.IsValid()) { Close(Layout.Vault.Door, 1); }
	for (const FGloamRoom& Room : Layout.Rooms)
	{
		if (Room.Set < EGloamRoomSet::Carousel && !GloamLayouts::TakesMiddle(Room.Set) && !GloamSetPieces::IsWet(Room.Set) && Room.Set != EGloamRoomSet::Bridge) { continue; }
		for (const FIntPoint& C : Room.Cells) { Close(C, 0); }
	}

	struct FRun { FGloamRail Rail; float Worth = 0.f; };
	TArray<FRun> Runs;
	FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Layout.Seed), 0x72A1u)));
	auto Free = [&Layout, &Shut](const FIntPoint& C) { return Layout.IsOpen(C) && !Shut[C.Y * Layout.Width + C.X]; };
	for (int32 Turned = 0; Turned < 2; ++Turned)
	{
		const FIntPoint Step = Turned == 0 ? FIntPoint(1, 0) : FIntPoint(0, 1);
		const int32 Lines = Turned == 0 ? Layout.Height : Layout.Width;
		const int32 Long = Turned == 0 ? Layout.Width : Layout.Height;
		for (int32 Line = 0; Line < Lines; ++Line)
		{
			int32 Began = INDEX_NONE;
			for (int32 Place = 0; Place <= Long; ++Place)
			{
				const FIntPoint C = Turned == 0 ? FIntPoint(Place, Line) : FIntPoint(Line, Place);
				if (Place < Long && Free(C)) { if (Began == INDEX_NONE) { Began = Place; } continue; }
				const int32 Count = Began == INDEX_NONE ? 0 : Place - Began;
				if (Count >= RailLeast)
				{
					const int32 Cells = FMath::Min(Count, RailMost);
					const int32 First = Began + Dice.RandRange(0, Count - Cells);
					FRun& Made = Runs.AddDefaulted_GetRef();
					Made.Rail.First = Turned == 0 ? FIntPoint(First, Line) : FIntPoint(Line, First);
					Made.Rail.Last = Made.Rail.First + Step * (Cells - 1);
					// Rather through a square than along a tunnel, and not always the longest one.
					int32 Square = 0;
					for (int32 Index = 0; Index < Cells; ++Index) { Square += Layout.At(Made.Rail.First + Step * Index) == EGloamCell::Room ? 1 : 0; }
					Made.Worth = Cells + Square * 0.8f + Dice.FRandRange(0.f, 5.f);
				}
				Began = INDEX_NONE;
			}
		}
	}
	Runs.Sort([](const FRun& A, const FRun& B) { return A.Worth > B.Worth; });
	const int32 Wanted = Layout.Rooms.Num() >= 18 ? 2 : 1;
	for (const FRun& Run : Runs)
	{
		if (Out.Num() >= Wanted) { break; }
		bool bApart = true;
		for (const FGloamRail& Other : Out)
		{
			// Two trams never meet: at least three cells between their boxes.
			const int32 GapX = FMath::Max(FMath::Min(Run.Rail.First.X, Run.Rail.Last.X) - FMath::Max(Other.First.X, Other.Last.X), FMath::Min(Other.First.X, Other.Last.X) - FMath::Max(Run.Rail.First.X, Run.Rail.Last.X));
			const int32 GapY = FMath::Max(FMath::Min(Run.Rail.First.Y, Run.Rail.Last.Y) - FMath::Max(Other.First.Y, Other.Last.Y), FMath::Min(Other.First.Y, Other.Last.Y) - FMath::Max(Run.Rail.First.Y, Run.Rail.Last.Y));
			bApart &= FMath::Max(GapX, GapY) > 3;
		}
		if (bApart) { Out.Add(Run.Rail); }
	}
	return Out;
}

float GloamRegions::Pace(const AGloamCreature& Who)
{
	const UGloamRegionAir* Air = UGloamRegionAir::Get(&Who);
	return Air ? Air->PaceOf(Who) : 1.f;
}

float GloamRegions::Softened(const AGloamCreature& Who)
{
	const UGloamRegionAir* Air = UGloamRegionAir::Get(&Who);
	return Air ? Air->SoftOf(Who) : 1.f;
}

// ---------------------------------------------------------------- The air

UGloamRegionAir* UGloamRegionAir::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGloamRegionAir>() : nullptr;
}

bool UGloamRegionAir::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }
TStatId UGloamRegionAir::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamRegionAir, STATGROUP_Tickables); }

void UGloamRegionAir::Forget()
{
	Clock = GloamRegions::BreathLasts;      // a new floor starts with a whole rest
	Now = 0.f;
	bOut = true;
	Blow(FVector::ZeroVector);
	bCalled = false;
	SlowUntil = SlowBossUntil = 0.0;
	Soured.Reset();
}

void UGloamRegionAir::SlowFoes(float Share, float Seconds, float BossSeconds)
{
	const double Time = GetWorld()->GetTimeSeconds();
	SlowShare = FMath::Clamp(Share, 0.f, 0.9f);
	SlowUntil = Time + Seconds;
	SlowBossUntil = Time + BossSeconds;
}

void UGloamRegionAir::Sour(AGloamCreature& Who, float Seconds) { Soured.Add(&Who, GetWorld()->GetTimeSeconds() + Seconds); }

float UGloamRegionAir::PaceOf(const AGloamCreature& Who) const
{
	float Pace = Now != 0.f ? GloamRegions::BreathPace(Now, Who.GetVelocity(), Along) : 1.f;
	if (SlowUntil > 0.0 && Who.GetTeam() == EGloamTeam::Foe)
	{
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(&Who);
		if (GetWorld()->GetTimeSeconds() < (Foe && Foe->IsBoss() ? SlowBossUntil : SlowUntil)) { Pace *= 1.f - SlowShare; }
	}
	return Pace;
}

float UGloamRegionAir::SoftOf(const AGloamCreature& Who) const
{
	if (Soured.Num() == 0) { return 1.f; }
	const double* Until = Soured.Find(&Who);
	if (!Until || GetWorld()->GetTimeSeconds() >= *Until) { return 1.f; }
	if (Who.GetTeam() != EGloamTeam::Hero) { return 1.f + GloamRegions::SourSoft; }        // a foe's armour is part of its health
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	return Hero && Mode ? GloamRegions::SourFactor(Hero->Sheet().Armour, FMath::Max(1, Mode->GetFloorInfo().Floor)) : 1.f;
}

void UGloamRegionAir::BreatheNow()
{
	Clock = GloamState::BreathEvery(this) - GloamRegions::BreathCall;
	bCalled = false;
}

void UGloamRegionAir::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FGloamFloorInfo* Info = Mode && Mode->IsFloorReady() ? &Mode->GetFloorInfo() : nullptr;
	if (!Info || Info->Floor != KnownFloor || Info->Seed != KnownSeed)
	{
		KnownFloor = Info ? Info->Floor : 0;
		KnownSeed = Info ? Info->Seed : 0;
		Forget();
		if (!Info) { return; }
		Along = Info->Width >= Info->Height ? FVector::ForwardVector : FVector::RightVector;
	}
	const double Time = GetWorld()->GetTimeSeconds();
	if (Soured.Num() > 0)
	{
		for (auto It = Soured.CreateIterator(); It; ++It) { if (!It.Key().IsValid() || Time >= It.Value()) { It.RemoveCurrent(); } }
	}
	if (SlowUntil > 0.0 && Time >= SlowUntil) { SlowUntil = SlowBossUntil = 0.0; }

	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (Info->Biome != EGloamBiome::Maw || Info->IsMooring() || !Hero || Mode->GetBoss())      // it holds its breath for a boss
	{
		Now = 0.f;
		if (bBlows) { Blow(FVector::ZeroVector); }
		return;
	}
	Clock += DeltaTime;
	const FVector Middle(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
	UGloamFx* Fx = UGloamFx::Get(this);
	const float Every = GloamState::BreathEvery(this);      // deep in a dream it breathes seldom
	if (!bCalled && Clock >= Every - GloamRegions::BreathCall)
	{
		bCalled = true;
		if (Fx) { Fx->Cue(EGloamCue::DeepToll, Middle - Along * 700.0, 0.5f); }
		if (!bTold)
		{
			bTold = true;
			if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("BreathHint", "The Sleeper is breathing. Walk with the air, not against it."), FLinearColor(1.f, 0.78f, 0.6f)); }
		}
	}
	if (Clock >= Every)
	{
		Clock = 0.f;
		bCalled = false;
		bOut = !bOut;
		if (AGloamGameMode* Lit = AGloamGameMode::Get(this)) { Lit->DimLights(GloamRegions::BreathLight, GloamRegions::BreathLasts); }
		if (Fx) { Fx->Cue(EGloamCue::GreatBreath, Middle - Along * (bOut ? -500.0 : 500.0), bOut ? 0.85f : 1.f); }
		Carry(Middle);
	}
	Now = GloamRegions::Breath(Clock, bOut);
	if (Now != 0.f) { Drift(Middle, DeltaTime); }
	if (Now != 0.f || bBlows) { Blow(Middle); }
}

void UGloamRegionAir::Blow(const FVector& Hero)
{
	bBlows = Now != 0.f;
	GloamAir::Blow(GloamAir::EFrom::Sleeper, bBlows ? Along * static_cast<double>(Now * GloamSleeper::BreathPush * GloamSleeper::WindAt(Hero)) : FVector::ZeroVector);
}

void UGloamRegionAir::Carry(const FVector& Hero) const
{
	const FVector Way = Along * (bOut ? -1.0 : 1.0) * static_cast<double>(GloamSleeper::BreathCarries * GloamSleeper::WindAt(Hero));
	for (TActorIterator<AGloamPickup> It(GetWorld()); It; ++It)
	{
		if (FVector::DistSquared2D(It->GetActorLocation(), Hero) < FMath::Square(1800.0)) { It->PullTo(It->GetActorLocation() + Way); }
	}
}

void UGloamRegionAir::Drift(const FVector& Middle, float DeltaTime)
{
	MoteLeft -= DeltaTime;
	if (MoteLeft > 0.f) { return; }
	MoteLeft = 0.09f;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const FVector Way = Along * FMath::Sign(Now);
	const FVector Aside(-Along.Y, Along.X, 0.0);
	const FVector At = Middle - Way * FMath::FRandRange(100.f, 800.f) + Aside * FMath::FRandRange(-900.f, 900.f) + FVector(0.0, 0.0, FMath::FRandRange(8.f, 190.f));
	Fx->Motes(EGloamMote::Steam, At, Way, 2, 520.f, 0.08f, 2.6f, FLinearColor(0.75f, 0.6f, 0.55f, 0.4f));
	Fx->Motes(EGloamMote::Dust, FVector(At.X, At.Y, 12.0), Way, 2, 620.f, 0.15f, 1.2f, FLinearColor(0.7f, 0.55f, 0.45f));
}

#undef LOCTEXT_NAMESPACE
