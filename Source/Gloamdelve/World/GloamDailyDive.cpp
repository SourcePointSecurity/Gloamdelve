#include "World/GloamDailyDive.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamHarbour.h"
#include "World/GloamBookWatch.h"
#include "World/GloamBreakables.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamPickup.h"
#include "World/GloamSetPieces.h"
#include "World/GloamTell.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamDailyDive"

namespace GloamDailyDiveLocal
{
	constexpr float AfterFall = 2.2f;               // the fall is shown in full
	constexpr float BeforePage = 1.1f;
	constexpr float LastCall = 60.f;                // seconds left when the clock turns red
	constexpr float LeadersKept = 0.42f;            // share of the foes that stay when all of them are elites
	constexpr double BeastSafe = 1500.0;            // from the start
	constexpr int32 MostBarrels = 26;
	constexpr double SplinterReach = 190.0;
	constexpr float SplinterShare = 0.4f;
	constexpr int32 BeastCount = 2;

	const FLinearColor DiveColour(1.f, 0.72f, 0.34f);
	const FLinearColor BeastColour(1.f, 0.52f, 0.16f);

	FString Minutes(float Seconds)
	{
		const int32 Whole = FMath::Max(0, FMath::FloorToInt32(Seconds));
		return FString::Printf(TEXT("%d:%02d"), Whole / 60, Whole % 60);
	}
}

// ---------------------------------------------------------------- The game mode's inside, for a dive

bool FGloamBookHand::IsIdle(const AGloamGameMode& Mode) { return Mode.Phase == AGloamGameMode::ELoad::Idle; }

void FGloamBookHand::BeginFloors(AGloamGameMode& Mode, int32 Floor, EGloamBiome Region)
{
	// The lent hero has an empty book and the seed of the day, so the floors are the same for everybody.
	Mode.KillsTowardTonic = 0;
	Mode.ForcedBiome = static_cast<int32>(Region);
	Mode.StartLoad(Floor);
}

void FGloamBookHand::EndFloors(AGloamGameMode& Mode, int32 HomeFloor, bool bLoad)
{
	Mode.ForcedBiome = INDEX_NONE;
	Mode.KillsTowardTonic = 0;
	if (!bLoad) { return; }
	// Lent things stay below: the raft at the harbour must not fish them up for the own hero.
	TArray<AGloamPickup*> Loose;
	for (TActorIterator<AGloamPickup> It(Mode.GetWorld()); It; ++It) { Loose.Add(*It); }
	for (AGloamPickup* Each : Loose) { if (IsValid(Each)) { Each->Destroy(); } }
	Mode.StartLoad(FMath::Max(1, HomeFloor), true);
}

void FGloamBookHand::DropTonic(AGloamGameMode& Mode, const FVector& At) { Mode.DropLoose(EGloamPickup::Tonic, 1, At + FVector(0.0, 0.0, 80.0)); }
bool FGloamBookHand::IsFree(const AGloamGameMode& Mode, const FVector& At, float Margin) { return Mode.Flow.IsFree(At, Margin); }
void FGloamBookHand::NoDeathPage(AGloamGameMode& Mode) { Mode.DeathClock = 0.f; }
bool FGloamBookHand::IsHatchOpen(const AGloamGameMode& Mode) { return Mode.bHatchOpen; }

void FGloamBookHand::MakeLeaders(AGloamGameMode& Mode, FRandomStream& Rng)
{
	TArray<FGloamFoeSpawn>& Queue = Mode.Waiting;
	int32 Plain = 0;
	for (const FGloamFoeSpawn& One : Queue) { Plain += GloamRules::Foe(One.Kind).bBoss ? 0 : 1; }
	const int32 Keep = FMath::Max(8, FMath::RoundToInt32(Plain * GloamDailyDiveLocal::LeadersKept));
	int32 Left = Plain - Keep;
	for (int32 Index = Queue.Num() - 1; Index >= 0 && Left > 0; --Index)
	{
		// Every other one from the end, and then once more: no room is emptied and none keeps all.
		if (GloamRules::Foe(Queue[Index].Kind).bBoss || Queue[Index].Traits.Num() > 0 || Rng.FRand() < 0.35f) { continue; }
		Queue.RemoveAt(Index);
		--Left;
	}
	for (int32 Index = Queue.Num() - 1; Index >= 0 && Left > 0; --Index)
	{
		if (GloamRules::Foe(Queue[Index].Kind).bBoss || Queue[Index].Traits.Num() > 0) { continue; }
		Queue.RemoveAt(Index);
		--Left;
	}
	for (FGloamFoeSpawn& One : Queue)
	{
		if (GloamRules::Foe(One.Kind).bBoss || One.Traits.Num() > 0) { continue; }
		// A chain needs a second end, which nobody promises here.
		for (const EGloamTrait Trait : Mode.RollTraits(Rng, 2, false)) { if (Trait != EGloamTrait::Chained && One.Traits.Num() == 0) { One.Traits.Add(Trait); } }
	}
}

bool FGloamBookHand::BeastFor(AGloamGameMode& Mode, FRandomStream& Rng, FGloamFoeSpawn& Out)
{
	const FGloamFloorInfo& Info = Mode.Info;
	EGloamFoeKind Kind = EGloamFoeKind::Siltling;
	if (!Mode.PickKind(Rng, Info.Floor, 100.f, false, AGloamGameMode::EKin::Animal, Kind) && !Mode.PickKind(Rng, Info.Floor, 100.f, false, AGloamGameMode::EKin::Any, Kind)) { return false; }
	TArray<FVector> Spots;
	const FVector Start = Info.CellToWorld(Info.Start);
	for (int32 Room = 0; Room < Mode.Layout.Rooms.Num(); ++Room)
	{
		if (Room == Mode.Layout.StartRoom) { continue; }
		for (const FIntPoint& Cell : Mode.Layout.Rooms[Room].Cells)
		{
			const FVector At = Info.CellToWorld(Cell);
			if (FVector::Dist2D(At, Start) < GloamDailyDiveLocal::BeastSafe || !Mode.Flow.IsFree(At, 80.f)) { continue; }
			// Not in the round room of a boss: one thing at a time.
			if (Info.bBossFloor && FVector::Dist2D(At, Info.CellToWorld(Mode.Layout.BossCell)) < GloamConst::CellSize * 6.0) { continue; }
			Spots.Add(At);
		}
	}
	if (Spots.Num() == 0) { return false; }
	Out = FGloamFoeSpawn();
	Out.Kind = Kind;
	Out.Floor = Info.Floor;
	Out.Traits = Mode.RollTraits(Rng, FMath::Max(1, GloamRules::EliteTraitCount(Info.Floor)), false);
	Out.Traits.Remove(EGloamTrait::Chained);
	Out.Traits.Remove(EGloamTrait::Twinned);                // which of the two would be the marked one?
	if (Out.Traits.Num() == 0) { Out.Traits.Add(EGloamTrait::Volatile); }
	Out.HealthScale = 1.4f;
	Out.Location = Spots[Rng.RandRange(0, Spots.Num() - 1)];
	return true;
}

void FGloamBookHand::AddBarrels(AGloamGameMode& Mode, FRandomStream& Rng, TArray<FGloamWork>& Works)
{
	const FGloamLayout& Plan = Mode.Layout;
	const FGloamFloorInfo& Info = Mode.Info;
	TArray<FIntPoint> Clear;                                // what somebody has to walk up to
	Clear.Append({ Plan.Start, Plan.Exit, Plan.EventCell, Plan.ShrineCell, Plan.GateInside, Plan.GateOutside, Plan.BossCell });
	Clear.Append(Plan.ChestCells);
	Clear.Append(Plan.LampCells);
	int32 Made = 0;
	for (int32 Room = 0; Room < Plan.Rooms.Num() && Made < GloamDailyDiveLocal::MostBarrels; ++Room)
	{
		if (Room == Plan.StartRoom) { continue; }
		TArray<FIntPoint> Cells(Plan.Rooms[Room].Cells);
		for (int32 Index = Cells.Num() - 1; Index > 0; --Index) { Cells.Swap(Index, Rng.RandRange(0, Index)); }
		int32 Here = 0;
		const int32 Wanted = 2 + (Cells.Num() >= 16 ? 1 : 0);
		for (const FIntPoint& Cell : Cells)
		{
			if (Here >= Wanted || Made >= GloamDailyDiveLocal::MostBarrels) { break; }
			// Open ground on all sides, so that no barrel ever stands in the only way.
			bool bOpen = true;
			for (int32 DY = -1; DY <= 1 && bOpen; ++DY) { for (int32 DX = -1; DX <= 1 && bOpen; ++DX) { bOpen = Plan.IsOpen(Cell + FIntPoint(DX, DY)); } }
			if (!bOpen || Clear.ContainsByPredicate([&Cell](const FIntPoint& Each) { return FMath::Max(FMath::Abs(Each.X - Cell.X), FMath::Abs(Each.Y - Cell.Y)) <= 1; })) { continue; }
			const FVector At = Info.CellToWorld(Cell) + FVector(Rng.FRandRange(-90.f, 90.f), Rng.FRandRange(-90.f, 90.f), 0.0);
			if (!Mode.Flow.IsFree(At, 110.f)) { continue; }
			if (Works.ContainsByPredicate([&At](const FGloamWork& One) { return FVector::DistSquared2D(One.At, At) < FMath::Square(330.0); })) { continue; }
			FGloamWork& One = Works.AddDefaulted_GetRef();
			One.Kind = EGloamWork::OilBarrel;
			One.At = At;
			One.Yaw = Rng.FRandRange(0.f, 360.f);
			Mode.Flow.AddDisc(At, 39.f);
			++Here;
			++Made;
		}
	}
	UE_LOG(LogGloam, Log, TEXT("Delivery Day: %d barrels more"), Made);
}

// ---------------------------------------------------------------- Begin and end

UGloamDailyDive* UGloamDailyDive::Get(const UObject* WorldContext)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
	return Game ? Game->GetSubsystem<UGloamDailyDive>() : nullptr;
}

FRandomStream UGloamDailyDive::Dice(const FGloamFloorInfo& Info, uint32 Salt) const
{
	return FRandomStream(static_cast<int32>(HashCombine(HashCombine(static_cast<uint32>(Now.Seed), static_cast<uint32>(Info.Floor)), Salt)));
}

bool UGloamDailyDive::Begin(int32 Date, FString& OutWhyNot)
{
	UGloamGameInstance* Game = Cast<UGloamGameInstance>(GetGameInstance());
	AGloamGameMode* Mode = AGloamGameMode::Get(Game);
	const UGloamHero* Own = Game ? Game->GetHero() : nullptr;
	if (!Game || !Mode || !Own) { OutWhyNot = TEXT("Nobody is here to dive."); return false; }
	if (bOn || Game->IsLent()) { OutWhyNot = TEXT("One dive at a time."); return false; }
	if (!GloamDaily::MayDive(Own->Data())) { OutWhyNot = FString::Printf(TEXT("Orla lends nobody below level %d a bell."), GloamDaily::FromLevel); return false; }
	if (!FGloamBookHand::IsIdle(*Mode) || !Mode->IsFloorReady() || !Mode->IsAtMooring()) { OutWhyNot = TEXT("It starts at the harbor's bell."); return false; }

	if (UGloamBookWatch* Watch = UGloamBookWatch::Get(Mode)) { Watch->Flush(); }
	const GloamDaily::FPlan Plan = GloamDaily::PlanOf(Date);
	const FGloamHeroSave Lent = GloamDaily::Lend(Own->Data(), Plan);
	if (!Game->LendHero(Lent)) { OutWhyNot = TEXT("Your hero could not be written down first, so nothing was lent. Is the disk full?"); return false; }
	Now = Plan;
	const FGloamHeroSave Kept = *Game->OwnData();
	Game->GetHero()->Change([&Kept, &Plan](FGloamHeroSave& Data) { GloamDaily::Furnish(Data, Kept, Plan); return true; });
	if (UGloamHarbour* Harbour = Plan.Twist == EGloamTwist::OneTonic ? UGloamHarbour::Get(Mode) : nullptr)
	{
		// The brews of the garden are tonics by another name. The harbour forgets this with the lent hero.
		const FGuid Id = Game->GetHero()->Data().Id;
		const int32 Stretch = GloamChart::StretchOf(Plan.FirstFloor);
		Harbour->Change([Id, Stretch](FGloamHarbourSave& Data)
		{
			FGloamHarbourGuest& Guest = Data.Guests.FindOrAdd(Id);
			Guest.Stretch = Stretch;
			Guest.Drunk = 99;
			return true;
		});
	}
	Count = GloamDaily::FRun();
	Last = FResult();
	Beasts.Reset();
	bOn = true;
	bTonicDrunk = bTold = false;
	EndIn = OpenIn = -1.f;
	UE_LOG(LogGloam, Display, TEXT("Today's Dive, day %d: %s, region %d, omen %d, floors %d to %d"), Plan.Date, *GloamDaily::TwistName(Plan.Twist).ToString(),
		GloamIndex(Plan.Region), GloamIndex(Plan.Omen), Plan.FirstFloor, Plan.LastFloor);
	FGloamBookHand::BeginFloors(*Mode, Plan.FirstFloor, Plan.Region);
	return true;
}

// The lent hero is gone by another way: the title, another hero.
void UGloamDailyDive::Forget()
{
	bOn = false;
	EndIn = OpenIn = -1.f;
	Beasts.Reset();
	if (AGloamGameMode* Mode = AGloamGameMode::Get(GetGameInstance())) { FGloamBookHand::EndFloors(*Mode, 1, false); }
}

void UGloamDailyDive::End(bool bReached, bool bTimeUp)
{
	UGloamGameInstance* Game = Cast<UGloamGameInstance>(GetGameInstance());
	AGloamGameMode* Mode = AGloamGameMode::Get(Game);
	if (!bOn || !Game || !Mode) { return; }
	bOn = false;
	EndIn = -1.f;
	Beasts.Reset();
	Count.bReached = bReached;
	const EGloamHeroClass Class = Game->GetHero() ? Game->GetHero()->Data().HeroClass : EGloamHeroClass::Wizard;
	const GloamDaily::FPoints Points = GloamDaily::PointsFor(Count, Now);
	if (UGloamTells* Tells = UGloamTells::Get(Mode)) { Tells->Forget(); }     // what is still being counted belongs to the lent hero
	if (!Game->ReturnHero() || !Game->GetHero()) { Forget(); return; }

	bool bBest = false;
	if (UGloamHarbour* Harbour = UGloamHarbour::Get(Mode))
	{
		const int32 Date = Now.Date;
		const float Seconds = Count.Seconds;
		Harbour->Change([&bBest, Date, Class, &Points, Seconds](FGloamHarbourSave& Data)
		{
			bBest = GloamDaily::Note(Data, Date, Class, Points.Sum, Seconds);
			return bBest;
		});
	}
	Last.bFresh = true;
	Last.bBest = bBest;
	Last.bTimeUp = bTimeUp;
	Last.Plan = Now;
	Last.Run = Count;
	Last.Points = Points;
	UE_LOG(LogGloam, Display, TEXT("Today's Dive is over: %d points (reached %d, time %d, reactions %d, standing %d, blows %d) in %.0f s%s"), Points.Sum, Points.Reached,
		Points.Time, Points.Reactions, Points.Standing, Points.Blows, Count.Seconds, bBest ? TEXT(", a new best") : TEXT(""));
	FGloamBookHand::EndFloors(*Mode, Game->GetHero()->Data().CurrentFloor, true);
}

FString UGloamDailyDive::HudLine() const
{
	using namespace GloamDailyDiveLocal;
	if (Now.Limit > 0.f) { return FString::Printf(TEXT("Today's Dive, %s left"), *Minutes(Now.Limit - Count.Seconds)); }
	return FString::Printf(TEXT("Today's Dive, %s"), *Minutes(Count.Seconds));
}

bool UGloamDailyDive::IsLate() const
{
	return Now.Limit > 0.f ? Now.Limit - Count.Seconds <= GloamDailyDiveLocal::LastCall : Count.Seconds > Now.Par * 1.5f;
}

// ---------------------------------------------------------------- While it runs

void UGloamDailyDive::Step(float DeltaTime)
{
	using namespace GloamDailyDiveLocal;
	const UGloamGameInstance* Game = Cast<UGloamGameInstance>(GetGameInstance());
	AGloamGameMode* Mode = AGloamGameMode::Get(Game);
	if (!Game || !Mode) { return; }
	UGloamUi* Ui = UGloamUi::Get(Mode);
	if (!bOn)
	{
		if (OpenIn >= 0.f && (OpenIn -= DeltaTime) < 0.f && Last.bFresh && Mode->IsAtMooring() && Ui && Ui->GetScreen() == EGloamScreen::None) { Ui->OpenScreen(EGloamScreen::Daily); }
		return;
	}
	if (!Game->IsLent()) { Forget(); return; }
	if (!Mode->IsFloorReady()) { return; }
	if (EndIn >= 0.f)
	{
		if ((EndIn -= DeltaTime) < 0.f) { End(false); }
		return;
	}
	Count.Seconds += DeltaTime;
	if (Now.Limit > 0.f)
	{
		if (!bTold && Now.Limit - Count.Seconds <= LastCall)
		{
			bTold = true;
			if (Ui) { Ui->Toast(LOCTEXT("LastMinute", "One minute left"), FLinearColor(1.f, 0.35f, 0.25f)); }
			if (UGloamFx* Fx = UGloamFx::Get(Mode)) { Fx->CueUi(EGloamCue::OmenToll); }
		}
		if (Count.Seconds >= Now.Limit) { End(false, true); return; }
	}
	if (Beasts.Num() == 0) { return; }
	GlowRest -= DeltaTime;
	const bool bGlow = GlowRest <= 0.f;
	if (bGlow) { GlowRest = 0.5f; }
	for (FBeast& One : Beasts)
	{
		AGloamFoe* Foe = One.Foe.Get();
		if (One.bPaid) { continue; }
		if (Foe && Foe->IsUp())
		{
			One.At = Foe->GetActorLocation();
			if (bGlow && Foe->IsAwake()) { Foe->ShowGlow(BeastColour, 0.7f); }       // the glow fades by itself, so it is lit again and again
			continue;
		}
		One.bPaid = true;
		FGloamBookHand::DropTonic(*Mode, One.At);
		if (Ui) { Ui->Toast(LOCTEXT("BeastDown", "A marked beast is down. It carried a tonic, and no longer needs it"), DiveColour); }
	}
}

void UGloamDailyDive::Heard(const FGloamDeed& Deed)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(GetGameInstance());
	if (!bOn)
	{
		if (Deed.What == EGloamDeed::HarbourEntered && Last.bFresh) { OpenIn = GloamDailyDiveLocal::BeforePage; }
		return;
	}
	if (!Mode) { return; }
	switch (Deed.What)
	{
	case EGloamDeed::FloorEntered:
		Beasts.Reset();
		if (Now.Twist == EGloamTwist::TwoBeasts) { PlaceBeasts(*Mode); }
		if (UGloamUi* Ui = Deed.Count == Now.FirstFloor ? UGloamUi::Get(Mode) : nullptr) { Ui->Toast(GloamDaily::TwistBlurb(Now.Twist), GloamDailyDiveLocal::DiveColour); }
		break;
	case EGloamDeed::Reaction:
		if (!Deed.Id.IsNone()) { Count.Reactions.AddUnique(Deed.Id); }
		break;
	case EGloamDeed::TonicDrunk: bTonicDrunk = true; break;
	case EGloamDeed::HeroFell:
		// No death page: there is nothing to try again and nothing lost.
		Count.bFell = true;
		FGloamBookHand::NoDeathPage(*Mode);
		EndIn = GloamDailyDiveLocal::AfterFall;
		break;
	default: break;
	}
}

void UGloamDailyDive::PlaceBeasts(AGloamGameMode& Mode)
{
	FRandomStream Rng = Dice(Mode.GetFloorInfo(), 0x42656173u);
	for (int32 Index = 0; Index < GloamDailyDiveLocal::BeastCount; ++Index)
	{
		FGloamFoeSpawn Spawn;
		if (!FGloamBookHand::BeastFor(Mode, Rng, Spawn)) { continue; }
		AGloamFoe* Foe = Mode.SpawnFoe(Spawn);
		if (!Foe) { continue; }
		FBeast& One = Beasts.AddDefaulted_GetRef();
		One.Foe = Foe;
		One.At = Spawn.Location;
	}
}

// ---------------------------------------------------------------- Hooks

bool UGloamDailyDive::Has(const UObject* WorldContext, EGloamTwist Twist)
{
	const UGloamDailyDive* Dive = Get(WorldContext);
	return Dive && Dive->bOn && Dive->Now.Twist == Twist;
}

bool UGloamDailyDive::AtHatch(const UObject* WorldContext)
{
	UGloamDailyDive* Dive = Get(WorldContext);
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	if (!Dive || !Dive->bOn || !Mode || !Mode->IsFloorReady() || Mode->GetFloorInfo().Floor < Dive->Now.LastFloor) { return false; }
	if (Dive->EndIn >= 0.f) { return true; }                // fell in the same moment
	if (UGloamFx* Fx = UGloamFx::Get(WorldContext)) { Fx->CueUi(EGloamCue::Descend); }
	Dive->End(true);
	return true;
}

bool UGloamDailyDive::Leaving(const UObject* WorldContext)
{
	UGloamDailyDive* Dive = Get(WorldContext);
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	if (!Dive || !Dive->bOn || !Mode || Mode->IsAtMooring()) { return false; }
	if (!Mode->IsFloorReady()) { return true; }
	// The bell beside a felled boss goes home from the end of the way: that counts like the hatch.
	Dive->End(!Dive->Count.bFell && Mode->GetFloorInfo().bBossFloor && Mode->GetFloorInfo().Floor >= Dive->Now.LastFloor && FGloamBookHand::IsHatchOpen(*Mode));
	return true;
}

void UGloamDailyDive::BlowTaken(const UObject* WorldContext)
{
	UGloamDailyDive* Dive = Get(WorldContext);
	if (Dive && Dive->bOn) { ++Dive->Count.Blows; }
}

float UGloamDailyDive::ReactionScale(const UObject* WorldContext) { return Has(WorldContext, EGloamTwist::DoubleReactions) ? 2.f : 1.f; }

int32 UGloamDailyDive::TonicLimit(const UObject* WorldContext)
{
	return Has(WorldContext, EGloamTwist::OneTonic) ? (Get(WorldContext)->bTonicDrunk ? 0 : 1) : -1;
}

void UGloamDailyDive::Mark(AGloamGameMode& Mode, FGloamFloorInfo& Info)
{
	const UGloamDailyDive* Dive = Get(&Mode);
	if (!Dive || !Dive->bOn) { return; }
	Info.Omens.Reset();
	if (Dive->Now.Omen != EGloamOmen::None) { Info.Omens.Add(Dive->Now.Omen); }
	if (Dive->Now.Twist == EGloamTwist::Dark) { Info.Omens.AddUnique(EGloamOmen::LongNight); }
}

void UGloamDailyDive::ShapeFoes(AGloamGameMode& Mode)
{
	const UGloamDailyDive* Dive = Get(&Mode);
	if (!Dive || !Dive->bOn || Dive->Now.Twist != EGloamTwist::Leaders) { return; }
	FRandomStream Rng = Dive->Dice(Mode.GetFloorInfo(), 0x4C656164u);
	FGloamBookHand::MakeLeaders(Mode, Rng);
}

TArray<FGloamWork> UGloamDailyDive::Works(AGloamGameMode& Mode, const TArray<FGloamWork>& Plan)
{
	TArray<FGloamWork> All = Plan;
	const UGloamDailyDive* Dive = Get(&Mode);
	if (Dive && Dive->bOn && Dive->Now.Twist == EGloamTwist::Barrels)
	{
		FRandomStream Rng = Dive->Dice(Mode.GetFloorInfo(), 0x4F696Cu);
		FGloamBookHand::AddBarrels(Mode, Rng, All);
	}
	return All;
}

TArray<FGloamBreakSpot> UGloamDailyDive::Breaks(AGloamGameMode& Mode, const TArray<FGloamBreakSpot>& Plan)
{
	TArray<FGloamBreakSpot> All = Plan;
	const UGloamDailyDive* Dive = Get(&Mode);
	if (!Dive || !Dive->bOn || Dive->Now.Twist != EGloamTwist::AllSmashes) { return All; }
	FRandomStream Rng = Dive->Dice(Mode.GetFloorInfo(), 0x536D6173u);
	const auto IsTaken = [&All](const FVector& At) { return All.ContainsByPredicate([&At](const FGloamBreakSpot& One) { return FVector::DistSquared2D(One.At, At) < FMath::Square(85.0); }); };
	for (const FGloamBreakSpot& One : Plan)
	{
		// Beside the first one, where there was room for a thing already: along the walls and in the corners.
		for (int32 Try = 0; Try < 5; ++Try)
		{
			const float Turn = Rng.FRandRange(0.f, 2.f * UE_PI);
			const double Far = Rng.FRandRange(100.f, 150.f);
			const FVector At = One.At + FVector(FMath::Cos(Turn) * Far, FMath::Sin(Turn) * Far, 0.0);
			if (!FGloamBookHand::IsFree(Mode, At, 45.f) || IsTaken(At)) { continue; }
			FGloamBreakSpot& Twin = All.Add_GetRef(One);
			Twin.At = At;
			Twin.Yaw = Rng.FRandRange(0.f, 360.f);
			break;
		}
	}
	return All;
}

void UGloamDailyDive::ThingBroke(AGloamGameMode& Mode, const FVector& At)
{
	using namespace GloamDailyDiveLocal;
	if (!Has(&Mode, EGloamTwist::AllSmashes)) { return; }
	FGloamHit Splinters;
	Splinters.Amount = 22.f * SplinterShare * GloamRules::FoeHealthScale(FMath::Max(1, Mode.GetFloorInfo().Floor));
	Splinters.Origin = At;
	Splinters.bStagger = true;
	Splinters.PushSpeed = 160.f;
	AGloamCreature::HitCircle(Mode.GetWorld(), At, SplinterReach, Splinters, EGloamTeam::Foe, nullptr);
	if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->Motes(EGloamMote::Spark, At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 8, 320.f, 1.f, 0.8f, DiveColour); }
}

void UGloamDailyDive::AddMarks(const UObject* WorldContext, TArray<FVector>& Out)
{
	const UGloamDailyDive* Dive = Get(WorldContext);
	if (!Dive || !Dive->bOn) { return; }
	for (const FBeast& One : Dive->Beasts) { if (!One.bPaid) { Out.Add(One.At); } }
}

// ---------------------------------------------------------------- Console

namespace GloamDailyDiveLocal
{
	// "Gloam.Daily.Dive Barrels" looks for the next day with that twist, so that it is always a day the rules really make.
	int32 DateFor(const TArray<FString>& Args)
	{
		const int32 Today = GloamDaily::Today();
		if (Args.Num() == 0) { return Today; }
		if (Args[0].IsNumeric()) { return Today + FMath::Clamp(FCString::Atoi(*Args[0]), -100000, 100000); }
		static const TCHAR* const Names[] = { TEXT("Leaders"), TEXT("OneTonic"), TEXT("DoubleReactions"), TEXT("NoHazards"), TEXT("AllSmashes"), TEXT("Dark"), TEXT("TwoBeasts"),
			TEXT("Barrels"), TEXT("HalfTime"), TEXT("BothCallings") };
		static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamTwist::Count));
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			if (!Args[0].Equals(Names[Index], ESearchCase::IgnoreCase)) { continue; }
			for (int32 Day = Today; Day < Today + 40; ++Day) { if (GloamDaily::PlanOf(Day).Twist == static_cast<EGloamTwist>(Index)) { return Day; } }
		}
		UE_LOG(LogGloam, Display, TEXT("Twists: Leaders OneTonic DoubleReactions NoHazards AllSmashes Dark TwoBeasts Barrels HalfTime BothCallings, or a number of days from today"));
		return Today;
	}

	void RunDive(const TArray<FString>& Args, UWorld* World)
	{
		FString Why;
		UGloamDailyDive* Dive = UGloamDailyDive::Get(World);
		if (!Dive || !Dive->Begin(DateFor(Args), Why)) { UE_LOG(LogGloam, Display, TEXT("No dive: %s"), *Why); }
	}

	void RunPlan(const TArray<FString>& Args, UWorld* World)
	{
		const int32 First = DateFor(Args);
		for (int32 Day = First; Day < First + 10; ++Day)
		{
			const GloamDaily::FPlan Plan = GloamDaily::PlanOf(Day);
			UE_LOG(LogGloam, Display, TEXT("%s: %s. %s Par %s"), *GloamDaily::DateLine(Day).ToString(), *GloamDaily::TwistName(Plan.Twist).ToString(), *GloamDaily::Preview(Plan).ToString(), *Minutes(Plan.Par));
		}
	}

	void RunEnd(const TArray<FString>& Args, UWorld* World)
	{
		// As if the last hatch had been used, or "fell": as if the hero had fallen.
		UGloamDailyDive* Dive = UGloamDailyDive::Get(World);
		if (!Dive || !Dive->IsOn()) { UE_LOG(LogGloam, Display, TEXT("No dive is running")); return; }
		if (Args.Num() > 0) { GloamDeeds::Tell(World, EGloamDeed::HeroFell); return; }
		Dive->Finish();
	}

	void RunState(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamDailyDive* Dive = UGloamDailyDive::Get(World);
		const UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		if (!Dive || !Game) { return; }
		UE_LOG(LogGloam, Display, TEXT("Dive %s, hero %s, %.0f s, %d blows, %d kinds of reaction, twist %s"), Dive->IsOn() ? TEXT("on") : TEXT("off"), Game->IsLent() ? TEXT("lent") : TEXT("own"),
			Dive->Tally().Seconds, Dive->Tally().Blows, Dive->Tally().Reactions.Num(), *GloamDaily::TwistName(Dive->ThisPlan().Twist).ToString());
	}

	FAutoConsoleCommandWithWorldAndArgs DiveCommand(TEXT("Gloam.Daily.Dive"), TEXT("Starts a daily dive from the harbor: nothing for today, a number of days from today, or the name of a twist"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunDive));
	FAutoConsoleCommandWithWorldAndArgs PlanCommand(TEXT("Gloam.Daily.Plan"), TEXT("Lists ten days of dives"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPlan));
	FAutoConsoleCommandWithWorldAndArgs EndCommand(TEXT("Gloam.Daily.End"), TEXT("Ends the dive as if the last hatch had been used; with any word, as if the hero had fallen"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunEnd));
	FAutoConsoleCommandWithWorldAndArgs StateCommand(TEXT("Gloam.Daily.State"), TEXT("Whether a dive runs, and its counts so far"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunState));
}

#undef LOCTEXT_NAMESPACE
