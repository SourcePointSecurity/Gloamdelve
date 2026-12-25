#include "GloamEvents.h"

#include "GloamBreakables.h"
#include "GloamDebris.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamOmens.h"
#include "GloamPickup.h"
#include "GloamRules.h"
#include "Gloamdelve.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamMirrorHero.h"
#include "World/GloamForgeFinds.h"
#include "World/GloamLevelLinks.h"
#include "EngineUtils.h"

#define LOCTEXT_NAMESPACE "GloamEvents"

namespace GloamEventsLocal
{
	constexpr float ClockSeconds = 45.f;
	constexpr float WaveEvery = 9.f;
	constexpr float ClockLeash = 2400.f;        // leave this circle and the clock runs down
	constexpr float LeashGrace = 5.f;
	constexpr float VigilSeconds = 75.f;
	constexpr int32 LampCount = 3;
	constexpr float NestWakes = 950.f;
	constexpr float NestEvery = 5.5f;
	constexpr int32 NestFedWaves = 3;           // later ones carry nothing, or the nest would be a farm
	constexpr float LanternShy = 560.f;
	constexpr float LanternPace = 640.f;
	constexpr float LanternHigh = 135.f;
	constexpr float KeeperWakes = 2600.f;

	constexpr float ChoirSeconds = 48.f;
	constexpr float ChoirVoice = 17.f;          // a bell sounds this long after it was rung
	constexpr float ChoirLow = 5.f;             // from here on it is heard to fade
	constexpr float ChoirWave = 11.f;
	constexpr float CartPace = 235.f;
	constexpr float CartLeash = 950.f;
	constexpr float CartTouch = 270.f;          // foes nearer than this stop it and pull it apart
	constexpr float CartLasts = 26.f;           // seconds with one foe at it
	constexpr float CartWave = 11.f;
	constexpr int32 MarkCount = 3;
	constexpr float OtherXp = 4.f;              // of the kind of foe it is listed as: what an elite of that kind gives

	const FLinearColor Glass(0.45f, 0.85f, 1.f);
	const FLinearColor Amber(1.f, 0.58f, 0.22f);
	const FLinearColor Teal(0.05f, 0.75f, 0.62f);
	const FLinearColor Coral(1.f, 0.25f, 0.20f);
	const FLinearColor Wisp(0.55f, 1.f, 0.82f);
}

void UGloamFloorEvent::Begin(AGloamGameMode* InMode, EGloamEvent InKind, const FGloamLayout& Layout)
{
	Mode = InMode;
	Kind = InKind;
	State = EGloamEventState::Idle;
	const GloamDice::FTurn Turn(Mode->Cup, Mode->LootRng, Mode->EventRng, GloamDice::EWho::Event, GloamIndex(Kind), 2);

	auto Stand = [this](EGloamUsable What, const FIntPoint& Cell)
	{
		AGloamUsable* Thing = Mode->PlaceUsable(What, Mode->GetFloorInfo().CellToWorld(Cell));
		if (Thing)
		{
			Thing->OnUsed.BindUObject(this, &UGloamFloorEvent::OnUsed);
			Things.Add(Thing);
		}
		return Thing;
	};

	switch (Kind)
	{
	case EGloamEvent::UnwoundClock:
		if (AGloamUsable* Thing = Stand(EGloamUsable::UnwoundClock, Layout.EventCell)) { Thing->SetLight(GloamEventsLocal::Amber, 14.f); }
		break;
	case EGloamEvent::SealedCabinet:
		if (AGloamUsable* Thing = Stand(EGloamUsable::SealedCabinet, Layout.EventCell)) { Thing->SetLight(GloamEventsLocal::Coral, 14.f); }
		break;
	case EGloamEvent::LampVigil:
		for (const FIntPoint& Cell : Layout.LampCells) { Stand(EGloamUsable::VigilLamp, Cell); }
		break;
	case EGloamEvent::TinkersBench:
		if (AGloamUsable* Thing = Stand(EGloamUsable::TinkersBench, Layout.EventCell)) { Thing->SetLight(GloamEventsLocal::Amber, 30.f); }
		break;
	case EGloamEvent::MurkyFont:
		if (AGloamUsable* Thing = Stand(EGloamUsable::MurkyFont, Layout.EventCell)) { Thing->SetLight(GloamEventsLocal::Teal, 18.f); }
		break;
	case EGloamEvent::TraderBarge:
		if (AGloamUsable* Thing = Stand(EGloamUsable::TraderBarge, Layout.EventCell)) { Thing->SetLight(GloamEventsLocal::Amber, 55.f, 1000.f); }
		break;
	case EGloamEvent::BeastNest:
		if (AGloamUsable* Thing = Stand(EGloamUsable::BeastNest, Layout.EventCell)) { Thing->SetLight(GloamEventsLocal::Coral, 16.f, 700.f); }
		NestLeft = 9;
		break;
	case EGloamEvent::StrayLantern:
		PlotLantern(Layout);
		if (AGloamUsable* Thing = Stand(EGloamUsable::WispLantern, Layout.EventCell))
		{
			Thing->SetReady(false);
			Thing->SetLight(GloamEventsLocal::Wisp, 46.f, 950.f);
			Thing->SetActorLocation(Mode->GetFloorInfo().CellToWorld(Layout.EventCell) + FVector(0.0, 0.0, GloamEventsLocal::LanternHigh));
			if (UGloamFx* Fx = UGloamFx::Get(Mode)) { LanternTrail = Fx->Trail(EGloamMote::Glint, Thing->GetRootComponent(), 12.f, 1.f, GloamEventsLocal::Wisp); }
		}
		break;
	case EGloamEvent::SunkenVault:
		VaultDoor = Mode->GetFloorInfo().CellToWorld(Layout.Vault.Door);
		if (AGloamUsable* Thing = Stand(EGloamUsable::VaultLever, Layout.EventCell)) { Thing->SetLight(GloamEventsLocal::Teal, 26.f, 700.f); }
		break;
	case EGloamEvent::DrownedChoir:
		HangChoir(Layout);
		break;
	case EGloamEvent::Smuggler:
		if (AGloamUsable* Thing = Stand(EGloamUsable::SmugglerCart, Layout.EventCell)) { Thing->SetLight(GloamEventsLocal::Amber, 30.f, 800.f); }
		break;
	case EGloamEvent::MirrorDuel:
		if (AGloamUsable* Thing = Stand(EGloamUsable::TallMirror, Layout.EventCell)) { Thing->SetLight(GloamEventsLocal::Glass, 26.f, 800.f); }
		break;
	case EGloamEvent::Cartographer:
		for (const FIntPoint& Cell : Layout.LampCells)
		{
			if (Things.Num() >= GloamEventsLocal::MarkCount) { break; }
			if (AGloamUsable* Thing = Stand(EGloamUsable::ChartMark, Cell)) { Thing->SetLight(GloamEventsLocal::Teal, 22.f, 750.f); }
		}
		break;
	default:
		break;
	}
}

void UGloamFloorEvent::Stop()
{
	if (State == EGloamEventState::Running) { State = EGloamEventState::Lost; }
	for (AGloamUsable* Thing : Things)
	{
		if (IsValid(Thing)) { Thing->SetReady(false); }
	}
}

void UGloamFloorEvent::OnUsed(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (!Mode || !Thing) { return; }
	switch (Kind)
	{
	case EGloamEvent::UnwoundClock:  WindClock(Thing); break;
	case EGloamEvent::SealedCabinet: BreakSeal(Thing); break;
	case EGloamEvent::LampVigil:     LightLamp(Thing); break;
	case EGloamEvent::MurkyFont:     DrinkFont(Thing); break;
	case EGloamEvent::BeastNest:     HitNest(); break;
	case EGloamEvent::SunkenVault:   OpenVault(Thing); break;
	case EGloamEvent::DrownedChoir:  RingChoir(Thing); break;
	case EGloamEvent::Smuggler:      LoadCart(Thing); break;
	case EGloamEvent::MirrorDuel:    LookIn(Thing); break;
	case EGloamEvent::Cartographer:  CopyMark(Thing); break;
	case EGloamEvent::TraderBarge:
		if (UGloamFx* Fx = UGloamFx::Get(Mode)) { Fx->Cue(EGloamCue::TraderBell, Thing->GetActorLocation()); }
		if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->OpenScreen(EGloamScreen::Trader); }
		break;
	case EGloamEvent::TinkersBench:
		if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->OpenScreen(EGloamScreen::Bench); }
		break;
	default: break;
	}
}

// ---------------------------------------------------------------- Unwound Clock

void UGloamFloorEvent::WindClock(AGloamUsable* Thing)
{
	Thing->SetReady(false);
	Thing->SetLight(GloamEventsLocal::Amber, 45.f, 1100.f);
	State = EGloamEventState::Running;
	Clock = 0.f;
	NextWave = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(Mode)) { Fx->Cue(EGloamCue::Bell, Thing->GetActorLocation()); }
	if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Banner(GloamRules::EventName(Kind), LOCTEXT("ClockUnder", "Hold out until the hand comes round")); }
}

void UGloamFloorEvent::SendWave()
{
	if (Things.Num() == 0 || !IsValid(Things[0])) { return; }
	const float Budget = FMath::Clamp(GloamRules::FoeBudget(Mode->GetFloorInfo().Floor) * 0.12f, 3.f, 7.f);
	Mode->SpawnPack(Things[0]->GetActorLocation(), 750.f, 1300.f, Budget, true);
	if (UGloamFx* Fx = UGloamFx::Get(Mode)) { Fx->Cue(EGloamCue::Bell, Things[0]->GetActorLocation(), 0.8f); }
}

// ---------------------------------------------------------------- Sealed Cabinet

void UGloamFloorEvent::BreakSeal(AGloamUsable* Cabinet)
{
	Cabinet->SetReady(false);
	Cabinet->SetLight(GloamEventsLocal::Coral, 0.f);
	State = EGloamEventState::Running;
	const FVector At = Cabinet->GetActorLocation();
	const FVector Front = Cabinet->GetActorForwardVector();
	const FVector Side = Cabinet->GetActorRightVector();
	for (const float Way : { -1.f, 1.f })
	{
		if (AGloamFoe* Guard = Mode->SpawnElite(At + Front * 170.f + Side * 120.f * Way, true)) { Guards.Add(Guard); }
	}
	if (UGloamFx* Fx = UGloamFx::Get(Mode))
	{
		Fx->Cue(EGloamCue::ChestOpen, At, 0.7f);
		Fx->Burst(At + FVector(0.0, 0.0, 110.0), 260.f, EGloamElement::Force);
	}
	if (Guards.Num() == 0) { Win(LOCTEXT("CabinetEmpty", "The cabinet was unguarded")); return; }
	if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Banner(GloamRules::EventName(Kind), LOCTEXT("CabinetUnder", "Two were shut in, and both are awake")); }
}

void UGloamFloorEvent::FoeFell(AGloamFoe* Foe)
{
	if (Kind == EGloamEvent::SunkenVault && State == EGloamEventState::Idle && Guards.Contains(Foe))
	{
		++GuardsDown;
		OpenVault(Things.Num() > 0 ? Things[0].Get() : nullptr);
		return;
	}
	if (Kind == EGloamEvent::MirrorDuel && State == EGloamEventState::Running && Foe == Other.Get())
	{
		Win(LOCTEXT("MirrorWon", "One of you is left. It is you, as far as anybody can tell"));
		return;
	}
	if (Kind != EGloamEvent::SealedCabinet || State != EGloamEventState::Running || !Guards.Contains(Foe)) { return; }
	if (++GuardsDown >= Guards.Num()) { Win(LOCTEXT("CabinetWon", "The cabinet gives up what it held")); }
}

// ---------------------------------------------------------------- Lamp Vigil

void UGloamFloorEvent::LightLamp(AGloamUsable* Lamp)
{
	Lamp->SetReady(false);
	Lamp->SetLight(GloamEventsLocal::Amber, 80.f, 1200.f);
	const FVector At = Lamp->GetActorLocation();
	if (UGloamFx* Fx = UGloamFx::Get(Mode))
	{
		Fx->Cue(EGloamCue::LampLit, At, 1.f + 0.12f * LampsLit);
		Fx->Ring(At, 420.f, 0.7f, EGloamElement::Ember);
	}
	if (State == EGloamEventState::Idle)
	{
		State = EGloamEventState::Running;
		Clock = 0.f;
		if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Banner(GloamRules::EventName(Kind), LOCTEXT("VigilUnder", "Light the other two before this one gutters")); }
	}
	++LampsLit;
	if (LampsLit >= GloamEventsLocal::LampCount || LampsLit >= Things.Num()) { Win(LOCTEXT("VigilWon", "Three lamps hold. Your spells burn brighter on this floor")); }
	else if (UGloamUi* Ui = UGloamUi::Get(Mode))
	{
		Ui->Toast(FText::Format(LOCTEXT("VigilCount", "{0} of {1} lamps lit"), LampsLit, GloamEventsLocal::LampCount), GloamEventsLocal::Amber);
	}
	// Every lamp wakes a pack, the last one too.
	const float Budget = FMath::Clamp(GloamRules::FoeBudget(Mode->GetFloorInfo().Floor) * 0.15f, 3.5f, 8.f);
	Mode->SpawnPack(At, 550.f, 1050.f, Budget, true);
}

// ---------------------------------------------------------------- Murky Font

void UGloamFloorEvent::DrinkFont(AGloamUsable* Font)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(Mode);
	if (!Hero) { return; }
	Font->SetReady(false);
	Font->SetLight(GloamEventsLocal::Teal, 3.f);
	State = EGloamEventState::Won;

	FGloamAffix Gain;
	FGloamAffix Price;
	bool bPrice = true;
	const GloamDice::FTurn Turn(Mode->Cup, Mode->LootRng, Mode->EventRng, GloamDice::EWho::Event, GloamIndex(Kind), 1);
	switch (Mode->EventRng.RandRange(0, 3))
	{
	case 0:
		Gain.Stat = EGloamStat::SpellPower; Gain.Value = 0.30f;
		Price.Stat = EGloamStat::Health; Price.Value = -FMath::RoundToFloat(Hero->Sheet().MaxHealth * 0.15f);
		break;
	case 1:
		Gain.Stat = EGloamStat::CastSpeed; Gain.Value = 0.25f;
		Price.Stat = EGloamStat::ManaRegen; Price.Value = -0.20f;
		break;
	case 2:
		Gain.Stat = EGloamStat::MoveSpeed; Gain.Value = 0.20f;
		Price.Stat = EGloamStat::SpellPower; Price.Value = -0.10f;
		break;
	default:
		Gain.Stat = EGloamStat::Luck; Gain.Value = 0.40f;
		bPrice = false;
		Mode->WakeScale = 1.5f;
		break;
	}
	Hero->AddBoon(Gain);
	if (bPrice) { Hero->AddBoon(Price); }

	if (UGloamUi* Ui = UGloamUi::Get(Mode))
	{
		Ui->Toast(GloamRules::StatLine(Gain), GloamEventsLocal::Teal);
		Ui->Toast(bPrice ? GloamRules::StatLine(Price) : LOCTEXT("FontWake", "Sleepers stir from further away"), GloamEventsLocal::Coral);
	}
	if (UGloamFx* Fx = UGloamFx::Get(Mode))
	{
		Fx->Cue(EGloamCue::Tonic, Font->GetActorLocation(), 0.7f);
		Fx->Ring(Font->GetActorLocation(), 300.f, 0.6f, EGloamElement::Brine);
	}
}

// ---------------------------------------------------------------- Beast Nest

bool UGloamFloorEvent::HasNest(FVector& OutAt) const
{
	if (Kind != EGloamEvent::BeastNest || NestLeft <= 0 || Things.Num() == 0 || !IsValid(Things[0])) { return false; }
	if (State != EGloamEventState::Idle && State != EGloamEventState::Running) { return false; }
	OutAt = Things[0]->GetActorLocation();
	return true;
}

void UGloamFloorEvent::WakeNest()
{
	if (State != EGloamEventState::Idle) { return; }
	State = EGloamEventState::Running;
	Clock = 0.f;
	NextWave = 0.5f;
	if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Banner(GloamRules::EventName(Kind), LOCTEXT("NestUnder", "They will keep coming until it is broken")); }
}

void UGloamFloorEvent::HitNest()
{
	FVector At;
	if (!Mode || NestRest > 0.f || !HasNest(At)) { return; }
	WakeNest();
	NestRest = 0.22f;
	--NestLeft;
	AGloamUsable* Nest = Things[0];
	Nest->Shudder(0.3f);
	const FVector Middle = At + FVector(0.0, 0.0, 70.0);
	UGloamFx* Fx = UGloamFx::Get(Mode);
	if (Fx)
	{
		Fx->Motes(EGloamMote::Splinter, Middle, FVector::UpVector, 12, 320.f, 0.8f);
		Fx->Cue(EGloamCue::HitWood, Middle, 0.75f + 0.05f * NestLeft);
	}
	if (NestLeft > 0) { return; }

	if (!GloamDebris::Shatter(Mode, TEXT("SM_BeastNest"), Nest->GetActorTransform(), FVector::UpVector, 1.3f) && Mode->Breakables)
	{
		Mode->Breakables->Throw(EGloamBit::Wood, Middle, FVector::UpVector, 26, 420.f, 1.3f);
		Mode->Breakables->Throw(EGloamBit::Pot, Middle, FVector::UpVector, 16, 380.f, 1.2f);
	}
	if (Fx)
	{
		Fx->Burst(Middle, 260.f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Dust, Middle, FVector::UpVector, 26, 240.f, 0.9f, 2.f);
		Fx->Cue(EGloamCue::SmashWood, Middle, 0.7f);
	}
	Nest->SetReady(false);
	Nest->Unblock();
	Nest->SetLight(GloamEventsLocal::Coral, 0.f);
	Nest->SetActorHiddenInGame(true);
	Mode->Flow.RemoveDisc(At);
	Win(LOCTEXT("NestWon", "The nest falls apart, and what they had dragged in lies open"));
}

void UGloamFloorEvent::TickNest()
{
	if (Clock < NextWave) { return; }
	const int32 Wave = FMath::RoundToInt32((NextWave - 0.5f) / GloamEventsLocal::NestEvery);
	NextWave += GloamEventsLocal::NestEvery;
	FVector At;
	if (!HasNest(At) || Mode->CountAwakeNear(At, 1600.f) >= 12) { return; }
	const float Budget = FMath::Clamp(GloamRules::FoeBudget(Mode->GetFloorInfo().Floor) * 0.08f, 2.f, 5.f);
	Mode->SpawnPack(At, 200.f, 650.f, Budget, true, true, Wave >= GloamEventsLocal::NestFedWaves);
	Things[0]->Shudder(0.5f);
}

// ---------------------------------------------------------------- Stray Lantern

void UGloamFloorEvent::PlotLantern(const FGloamLayout& Layout)
{
	// To a room some way off, over the middles of the cells.
	const TArray<int32> FromHere = GloamLayouts::Distances(Layout, Layout.EventCell);
	auto StepsTo = [&Layout](const TArray<int32>& Steps, const FIntPoint& C) { return Layout.InGrid(C) ? Steps[C.Y * Layout.Width + C.X] : INDEX_NONE; };
	FIntPoint Goal = Layout.EventCell;
	int32 BestScore = MIN_int32;
	for (const FGloamRoom& Room : Layout.Rooms)
	{
		const int32 Far = StepsTo(FromHere, Room.Centre);
		if (Room.bHub || Far < 6 || Room.Centre == Layout.Start || Room.Centre == Layout.Exit) { continue; }
		const int32 Score = -FMath::Abs(Far - 18) * 4 + Mode->EventRng.RandRange(0, 12);
		if (Score > BestScore) { BestScore = Score; Goal = Room.Centre; }
	}
	const TArray<int32> FromGoal = GloamLayouts::Distances(Layout, Goal);
	Path.Empty();
	PathAt = 0;
	FIntPoint Here = Layout.EventCell;
	Path.Add(Mode->GetFloorInfo().CellToWorld(Here));
	for (int32 Left = StepsTo(FromGoal, Here); Left > 0; --Left)
	{
		static const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
		for (const FIntPoint& Way : Ways)
		{
			if (StepsTo(FromGoal, Here + Way) == Left - 1) { Here += Way; break; }
		}
		Path.Add(Mode->GetFloorInfo().CellToWorld(Here));
	}
}

void UGloamFloorEvent::TickLantern(float DeltaTime)
{
	const AGloamWizard* Wizard = AGloamWizard::Find(Mode);
	AGloamUsable* Light = Things.Num() > 0 ? Things[0].Get() : nullptr;
	if (!Wizard || !IsValid(Light) || Path.Num() == 0) { return; }
	UGloamFx* Fx = UGloamFx::Get(Mode);
	FVector At = Light->GetActorLocation();
	const double Far = FVector::Dist2D(At, Wizard->GetActorLocation());
	const FVector Next = Path[FMath::Min(PathAt, Path.Num() - 1)];
	if (Far < GloamEventsLocal::LanternShy && State == EGloamEventState::Running)
	{
		const FVector Way = (Next - At).GetSafeNormal2D();
		At += Way * FMath::Min<double>(GloamEventsLocal::LanternPace * DeltaTime, FVector::Dist2D(Next, At));
		if (FVector::Dist2D(Next, At) < 20.0)
		{
			++PathAt;
			if (Fx && PathAt % 4 == 0) { Fx->Cue(EGloamCue::WispChime, At, 0.9f + 0.02f * PathAt); }
		}
	}
	At.Z = GloamEventsLocal::LanternHigh + 14.0 * FMath::Sin(Clock * 2.4);
	Light->SetActorLocationAndRotation(At, FRotator(0.f, Clock * 40.f, 0.f));
	if (PathAt < Path.Num()) { return; }

	// It has come to where it wanted to be.
	const FVector Ground(At.X, At.Y, 0.0);
	if (Fx)
	{
		Fx->Motes(EGloamMote::Dust, Ground, FVector::UpVector, 30, 260.f, 0.8f, 1.8f);
		Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 40, 300.f, 0.9f, 1.3f, GloamEventsLocal::Wisp);
		Fx->Cue(EGloamCue::DoorGrind, Ground, 1.3f);
		Fx->EndTrail(LanternTrail);
	}
	Light->SetLight(GloamEventsLocal::Wisp, 0.f);
	Light->SetActorHiddenInGame(true);
	Win(LOCTEXT("LanternWon", "The light sinks into the floor, and something rises where it went"));
}

// ---------------------------------------------------------------- Sunken Vault

void UGloamFloorEvent::OpenVault(AGloamUsable* Lever)
{
	if (State != EGloamEventState::Idle) { return; }
	State = EGloamEventState::Won;
	const bool bPulled = Guards.Num() == 0 || GuardsDown == 0;
	if (IsValid(Lever))
	{
		Lever->SetReady(false);
		Lever->OpenLid();
		Lever->SetLight(GloamEventsLocal::Teal, 5.f);
	}
	Mode->OpenVault();
	GloamForgeFinds::EventWon(*Mode, Kind, FVector::ZeroVector);
	if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Banner(GloamRules::EventName(Kind), LOCTEXT("VaultUnder", "Somewhere a heavy door sinks. Mind the floor inside")); }
	if (bPulled && IsValid(Lever))
	{
		// The noise of the lever brings company.
		const float Budget = FMath::Clamp(GloamRules::FoeBudget(Mode->GetFloorInfo().Floor) * 0.12f, 3.f, 7.f);
		Mode->SpawnPack(Lever->GetActorLocation(), 650.f, 1200.f, Budget, true);
	}
}

// ---------------------------------------------------------------- Drowned Choir

// Three bells in one room: near enough to run between them, too far to stand between them.
void UGloamFloorEvent::HangChoir(const FGloamLayout& Layout)
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const TArray<int32> Steps = GloamLayouts::Distances(Layout, Layout.EventCell);
	TArray<FVector> Places = { Info.CellToWorld(Layout.EventCell) };
	for (const double Least : { 780.0, 600.0, 420.0 })
	{
		for (int32 Index = 0; Index < Steps.Num() && Places.Num() < 3; ++Index)
		{
			const FIntPoint Cell(Index % Layout.Width, Index / Layout.Width);
			if (Steps[Index] < 1 || Steps[Index] > 4 || Layout.At(Cell) != EGloamCell::Room || Cell == Layout.Start || Cell == Layout.Exit || Layout.ChestCells.Contains(Cell)) { continue; }
			const FVector Spot = Info.CellToWorld(Cell);
			bool bApart = Mode->Flow.IsFree(Spot, 90.f);
			for (const FVector& Hung : Places) { bApart = bApart && FVector::DistSquared2D(Hung, Spot) >= FMath::Square(Least); }
			if (bApart) { Places.Add(Spot); }
		}
	}
	for (const FVector& Spot : Places)
	{
		AGloamUsable* Bell = Mode->PlaceUsable(EGloamUsable::ChoirBell, Spot);
		if (!Bell) { continue; }
		Bell->OnUsed.BindUObject(this, &UGloamFloorEvent::OnUsed);
		Bell->SetLight(GloamEventsLocal::Teal, 14.f, 650.f);
		Things.Add(Bell);
	}
	Voices.Init(0.f, Things.Num());
}

void UGloamFloorEvent::RingChoir(AGloamUsable* Bell)
{
	const int32 Index = Things.IndexOfByKey(Bell);
	if (!Voices.IsValidIndex(Index) || (State != EGloamEventState::Idle && State != EGloamEventState::Running)) { return; }
	UGloamFx* Fx = UGloamFx::Get(Mode);
	if (State == EGloamEventState::Idle)
	{
		State = EGloamEventState::Running;
		Clock = 0.f;
		NextWave = 1.5f;
		WavesSent = 0;
		for (float& Voice : Voices) { Voice = GloamEventsLocal::ChoirVoice * 0.75f; }     // the first one calls the others
		if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Banner(GloamRules::EventName(Kind), LOCTEXT("ChoirUnder", "Ring each again before it falls silent")); }
	}
	Voices[Index] = GloamEventsLocal::ChoirVoice;
	Bell->Shudder(0.8f);
	const FVector At = Bell->GetActorLocation();
	if (Fx)
	{
		Fx->Cue(EGloamCue::OmenToll, At, 0.9f + 0.16f * Index);
		Fx->Ring(At, 460.f, 0.7f, EGloamElement::Brine);
	}
	// The sound pushes the singers back a little, which is the reason to ring early.
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && !Foe->IsBoss() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(460.0)) { Foe->Root(0.8f); }
	}
}

void UGloamFloorEvent::TickChoir(float DeltaTime)
{
	UGloamFx* Fx = UGloamFx::Get(Mode);
	for (int32 Index = 0; Index < Voices.Num(); ++Index)
	{
		AGloamUsable* Bell = Things[Index];
		if (!IsValid(Bell)) { continue; }
		const float Before = Voices[Index];
		Voices[Index] -= DeltaTime;
		if (Before > GloamEventsLocal::ChoirLow && Voices[Index] <= GloamEventsLocal::ChoirLow)
		{
			if (Fx) { Fx->WarnCircle(Bell->GetActorLocation(), 190.f, GloamEventsLocal::ChoirLow); Fx->Cue(EGloamCue::Bell, Bell->GetActorLocation(), 0.5f); }
			if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Toast(LOCTEXT("ChoirFades", "A bell is falling silent"), GloamEventsLocal::Coral); }
		}
		// The light tells how long it has; changed in steps, because each change costs a little.
		const int32 Now = FMath::CeilToInt32(FMath::Max(0.f, Voices[Index]));
		if (Now != FMath::CeilToInt32(Before)) { Bell->SetLight(Now > 5 ? GloamEventsLocal::Teal : GloamEventsLocal::Coral, 6.f + 34.f * Now / GloamEventsLocal::ChoirVoice, 750.f); }
		if (Voices[Index] <= 0.f) { Lose(LOCTEXT("ChoirLost", "One bell is silent, and the choir goes home")); return; }
	}
	if (Clock >= GloamEventsLocal::ChoirSeconds)
	{
		for (AGloamUsable* Bell : Things) { if (IsValid(Bell)) { Bell->SetReady(false); } }
		Win(LOCTEXT("ChoirWon", "The last note holds. Something rises to it"));
		return;
	}
	if (Clock < NextWave || Things.Num() == 0 || !IsValid(Things[0])) { return; }
	NextWave += GloamEventsLocal::ChoirWave;
	if (Mode->CountAwakeNear(Things[0]->GetActorLocation(), 1700.f) >= 14) { return; }
	const float Budget = FMath::Clamp(GloamRules::FoeBudget(Mode->GetFloorInfo().Floor) * 0.10f, 3.f, 6.5f);
	Mode->SpawnPack(Things[0]->GetActorLocation(), 700.f, 1250.f, Budget, true, false, ++WavesSent > 3);
}

// ---------------------------------------------------------------- Smuggler

void UGloamFloorEvent::LoadCart(AGloamUsable* Cart)
{
	if (State != EGloamEventState::Idle) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	// The way to the hatch round everything that stands in the rooms, from middle to middle.
	// On a floor with levels the hatch may lie on another one. No cart takes a stair: then it goes to the way that leads there.
	const FIntPoint From = Info.WorldToCell(Cart->GetActorLocation());
	const auto Plot = [&](const FIntPoint& Goal)
	{
	FGloamFlowGrid Way = Mode->Flow;
	Way.FlowFrom(Goal);
	Path.Empty();
	PathAt = 0;
	FIntPoint Here = From;
	int32 Left = MAX_int32;
	for (int32 Guard = 0; Guard < 400 && Here != Goal; ++Guard)
	{
		FIntPoint Best = Here;
		for (int32 DY = -1; DY <= 1; ++DY)
		{
			for (int32 DX = -1; DX <= 1; ++DX)
			{
				const FIntPoint Next = Here + FIntPoint(DX, DY);
				if (Next == Here || !Info.IsOpen(Next)) { continue; }
				// Corners only where both sides are free, or it would drive through a pillar.
				if (DX != 0 && DY != 0 && (Way.StepsAt(Here + FIntPoint(DX, 0)) == MAX_int32 || Way.StepsAt(Here + FIntPoint(0, DY)) == MAX_int32)) { continue; }
				const int32 Steps = Next == Goal ? 0 : Way.StepsAt(Next);
				if (Steps < Left) { Left = Steps; Best = Next; }
			}
		}
		if (Best == Here) { break; }
		Here = Best;
		Path.Add(Info.CellToWorld(Here));
	}
	return Here == Goal && Path.Num() > 0;
	};
	bool bFound = Plot(Info.Exit);
	if (!bFound)
	{
		FIntPoint Best(-1, -1);
		int32 Most = 0;
		for (TActorIterator<AGloamLevelLink> It(Mode->GetWorld()); It; ++It)
		{
			for (const bool bTop : { true, false })
			{
				// One that leads to the level of the hatch comes first, then the longest way: a cart that has arrived at once is no event.
				const FIntPoint Mouth = It->GetPlan().Mouth(bTop);
				if (!Plot(Mouth)) { continue; }
				const int32 Worth = Path.Num() + (Mode->Layout.Levels.LevelOf(Info.Exit) == It->GetPlan().LevelAt(!bTop) ? 1000 : 0);
				if (Worth > Most) { Most = Worth; Best = Mouth; }
			}
		}
		bFound = Most > 0 && Plot(Best);
	}
	if (!bFound)
	{
		UE_LOG(LogGloam, Warning, TEXT("The smuggler finds no way to the hatch"));
		if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Toast(LOCTEXT("CartStuck", "The smuggler looks at the way and shakes his head. He stays here"), GloamEventsLocal::Amber); }
		State = EGloamEventState::Lost;
		Cart->SetReady(false);
		return;
	}
	Cart->SetReady(false);
	State = EGloamEventState::Running;
	Clock = 0.f;
	NextWave = 7.f;
	WavesSent = 0;
	CartHealth = 1.f;
	Mode->Flow.RemoveDisc(Cart->GetActorLocation());
	if (UGloamFx* Fx = UGloamFx::Get(Mode)) { Fx->Cue(EGloamCue::TraderBell, Cart->GetActorLocation()); }
	if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Banner(GloamRules::EventName(Kind), LOCTEXT("CartUnder", "Stay close. It rolls while nobody holds on to it")); }
}

void UGloamFloorEvent::TickCart(float DeltaTime)
{
	const AGloamWizard* Wizard = AGloamWizard::Find(Mode);
	AGloamUsable* Cart = Things.Num() > 0 ? Things[0].Get() : nullptr;
	if (!Wizard || !IsValid(Cart) || Path.Num() == 0) { return; }
	UGloamFx* Fx = UGloamFx::Get(Mode);
	FVector At = Cart->GetActorLocation();
	const int32 Holding = Mode->CountAwakeNear(At, GloamEventsLocal::CartTouch);
	CartHurtShown = FMath::Max(0.f, CartHurtShown - DeltaTime);
	if (Holding > 0)
	{
		// More of them pull harder, but not three times as hard.
		CartHealth -= DeltaTime * (0.6f + 0.4f * FMath::Min(Holding, 4)) / GloamEventsLocal::CartLasts;
		if (CartHurtShown <= 0.f)
		{
			CartHurtShown = 0.8f;
			Cart->Shudder(0.35f);
			if (Fx) { Fx->Motes(EGloamMote::Splinter, At + FVector(0.0, 0.0, 80.0), FVector::UpVector, 6, 240.f, 0.8f); Fx->Cue(EGloamCue::HitWood, At, 0.8f); }
		}
		if (CartHealth <= 0.f)
		{
			CartHealth = 0.f;
			if (Fx) { Fx->Cue(EGloamCue::SmashWood, At, 0.7f); Fx->Motes(EGloamMote::Splinter, At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 40, 420.f, 0.9f, 1.3f); }
			if (!GloamDebris::Shatter(Mode, TEXT("SM_SmugglerCart"), Cart->GetActorTransform(), FVector::UpVector, 1.2f) && Mode->Breakables) { Mode->Breakables->Throw(EGloamBit::Wood, At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 26, 380.f, 1.3f); }
			Cart->SetActorHiddenInGame(true);
			Lose(LOCTEXT("CartLost", "The cart is kindling. The smuggler was never here"));
			return;
		}
	}
	else if (FVector::DistSquared2D(At, Wizard->GetActorLocation()) < FMath::Square(GloamEventsLocal::CartLeash))
	{
		const FVector Next = Path[FMath::Min(PathAt, Path.Num() - 1)];
		const FVector Way = (Next - At).GetSafeNormal2D();
		const double Far = FVector::Dist2D(Next, At);
		At += Way * FMath::Min<double>(GloamEventsLocal::CartPace * DeltaTime, Far);
		FRotator Turn = Cart->GetActorRotation();
		if (Far > 5.0) { Turn = FMath::RInterpTo(Turn, FRotator(0.0, Way.Rotation().Yaw, 0.0), DeltaTime, 4.f); }
		Cart->SetActorLocationAndRotation(At, Turn);
		if (FVector::Dist2D(Next, At) < 25.0)
		{
			++PathAt;
			if (Fx && PathAt % 2 == 0) { Fx->Cue(EGloamCue::BarrelRoll, At, 1.2f); Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 5, 80.f, 0.8f); }
		}
		// It stops before the hatch, not on it.
		if (PathAt >= Path.Num() - 1 && FVector::Dist2D(At, Path.Last()) < 430.0)
		{
			Win(LOCTEXT("CartWon", "The smuggler pays, and forgets your name on purpose"));
			return;
		}
	}
	if (Clock < NextWave) { return; }
	NextWave += GloamEventsLocal::CartWave;
	if (Mode->CountAwakeNear(At, 1700.f) >= 12) { return; }
	const float Budget = FMath::Clamp(GloamRules::FoeBudget(Mode->GetFloorInfo().Floor) * 0.08f, 2.5f, 5.5f);
	Mode->SpawnPack(At, 650.f, 1200.f, Budget, true, false, ++WavesSent > 5);
}

// ---------------------------------------------------------------- Mirror Duel

void UGloamFloorEvent::LookIn(AGloamUsable* Mirror)
{
	if (State != EGloamEventState::Idle) { return; }
	Mirror->SetReady(false);
	Mirror->SetLight(GloamEventsLocal::Glass, 60.f, 1100.f);
	State = EGloamEventState::Running;
	Clock = 0.f;
	const FVector At = Mirror->GetActorLocation();
	FGloamFoeSpawn Spawn;
	Spawn.Kind = EGloamFoeKind::DrownedDiver;           // only for the tables; the class below brings its own numbers
	Spawn.Floor = Mode->GetFloorInfo().Floor;
	Spawn.Location = At + Mirror->GetActorForwardVector() * 200.f;
	Spawn.HealthScale = 1.f;
	Spawn.bAwake = true;
	Spawn.bNoRewards = true;                            // Win pays for it
	AGloamFoe* Foe = Mode->SpawnAs(Spawn, AGloamMirrorHero::StaticClass());
	Other = Foe;
	bOtherMade = Foe != nullptr;
	if (UGloamFx* Fx = UGloamFx::Get(Mode))
	{
		Fx->Cue(EGloamCue::IceCrack, At, 0.7f);
		Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 150.0), Mirror->GetActorForwardVector(), 60, 460.f, 0.7f, 1.3f, GloamEventsLocal::Glass);
	}
	if (!Foe) { Win(LOCTEXT("MirrorEmpty", "Nobody looks back")); return; }
	if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Banner(Foe->GetFoeName(), LOCTEXT("MirrorUnder", "It knows what you know")); }
}

// ---------------------------------------------------------------- Cartographer

void UGloamFloorEvent::CopyMark(AGloamUsable* Mark)
{
	if (State != EGloamEventState::Idle && State != EGloamEventState::Running) { return; }
	Mark->SetReady(false);
	Mark->SetLight(GloamEventsLocal::Amber, 34.f, 900.f);
	++MarksFound;
	const FVector At = Mark->GetActorLocation();
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	// What was surveyed from here goes on the map.
	const FIntPoint Middle = Info.WorldToCell(At);
	for (int32 DY = -7; DY <= 7; ++DY)
	{
		for (int32 DX = -7; DX <= 7; ++DX) { if (DX * DX + DY * DY <= 52) { Mode->Reveal(Middle + FIntPoint(DX, DY)); } }
	}
	if (UGloamFx* Fx = UGloamFx::Get(Mode))
	{
		Fx->Cue(EGloamCue::PageRustle, At);
		Fx->Cue(EGloamCue::LampLit, At, 1.f + 0.12f * MarksFound);
		Fx->Ring(At, 420.f, 0.7f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Page, At + FVector(0.0, 0.0, 120.0), FVector::UpVector, 14, 220.f, 0.8f);
	}
	if (MarksFound >= Things.Num()) { Win(LOCTEXT("MarksWon", "The survey is whole, and so is your map")); return; }
	UGloamUi* Ui = UGloamUi::Get(Mode);
	if (State == EGloamEventState::Idle)
	{
		State = EGloamEventState::Running;
		if (Ui) { Ui->Banner(GloamRules::EventName(Kind), LOCTEXT("MarksUnder", "The other marks are on your map now")); }
	}
	else if (Ui) { Ui->Toast(FText::Format(LOCTEXT("MarksCount", "{0} of {1} marks copied"), MarksFound, Things.Num()), GloamEventsLocal::Teal); }
}

void UGloamFloorEvent::GetMarks(TArray<FVector>& OutAt) const
{
	if (State != EGloamEventState::Running) { return; }
	if (Kind == EGloamEvent::Cartographer || Kind == EGloamEvent::LampVigil || Kind == EGloamEvent::DrownedChoir)
	{
		for (const AGloamUsable* Thing : Things) { if (IsValid(Thing) && Thing->CanUse()) { OutAt.Add(Thing->GetActorLocation()); } }
	}
	else if ((Kind == EGloamEvent::Smuggler || Kind == EGloamEvent::StrayLantern) && Things.Num() > 0 && IsValid(Things[0])) { OutAt.Add(Things[0]->GetActorLocation()); }
	else if (Kind == EGloamEvent::MirrorDuel && Other.IsValid()) { OutAt.Add(Other->GetActorLocation()); }
}

// ---------------------------------------------------------------- Before it starts

void UGloamFloorEvent::TickIdle()
{
	const AGloamWizard* Wizard = AGloamWizard::Find(Mode);
	if (!Wizard || Things.Num() == 0 || !IsValid(Things[0])) { return; }
	const double Far = FVector::Dist2D(Wizard->GetActorLocation(), Things[0]->GetActorLocation());
	switch (Kind)
	{
	case EGloamEvent::BeastNest:
		if (Far < GloamEventsLocal::NestWakes) { WakeNest(); }
		break;
	case EGloamEvent::StrayLantern:
		if (Far < 1000.0)
		{
			State = EGloamEventState::Running;
			if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Banner(GloamRules::EventName(Kind), LOCTEXT("LanternUnder", "A shy light. See where it goes")); }
			if (UGloamFx* Fx = UGloamFx::Get(Mode)) { Fx->Cue(EGloamCue::WispChime, Things[0]->GetActorLocation()); }
		}
		break;
	case EGloamEvent::TraderBarge:
		if (!bGreeted && Far < 1100.0)
		{
			bGreeted = true;
			if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Toast(LOCTEXT("TraderNear", "A trader's barge is moored here"), GloamEventsLocal::Amber); }
			if (UGloamFx* Fx = UGloamFx::Get(Mode)) { Fx->Cue(EGloamCue::TraderBell, Things[0]->GetActorLocation()); }
		}
		break;
	case EGloamEvent::SunkenVault:
		if (!bKeeperMade && FVector::Dist2D(Wizard->GetActorLocation(), VaultDoor) < GloamEventsLocal::KeeperWakes)
		{
			bKeeperMade = true;
			if (AGloamFoe* Keeper = Mode->SpawnElite(VaultDoor, false)) { Guards.Add(Keeper); }
		}
		break;
	default:
		break;
	}
}

// ---------------------------------------------------------------- Running and ending

void UGloamFloorEvent::Tick(float DeltaTime)
{
	if (!Mode) { return; }
	NestRest = FMath::Max(0.f, NestRest - DeltaTime);
	if (State == EGloamEventState::Idle) { TickIdle(); }
	if (State != EGloamEventState::Running) { return; }
	Clock += DeltaTime;
	if (Kind == EGloamEvent::BeastNest) { TickNest(); return; }
	if (Kind == EGloamEvent::StrayLantern) { TickLantern(DeltaTime); return; }
	if (Kind == EGloamEvent::DrownedChoir) { TickChoir(DeltaTime); return; }
	if (Kind == EGloamEvent::Smuggler) { TickCart(DeltaTime); return; }
	if (Kind == EGloamEvent::MirrorDuel)
	{
		// It may have been swallowed by the floor instead of falling.
		const AGloamFoe* Foe = Other.Get();
		if (bOtherMade && (!Foe || !Foe->IsUp()) && Clock > 1.f) { Win(LOCTEXT("MirrorGone", "The glass is empty again")); }
		return;
	}

	if (Kind == EGloamEvent::UnwoundClock)
	{
		AGloamUsable* Thing = Things.Num() > 0 ? Things[0].Get() : nullptr;
		if (!IsValid(Thing)) { State = EGloamEventState::Lost; return; }
		Thing->SetHand(Clock / GloamEventsLocal::ClockSeconds);
		if (Clock >= GloamEventsLocal::ClockSeconds) { Win(LOCTEXT("ClockWon", "The clock strikes, and something unlocks")); return; }
		if (Clock >= NextWave) { NextWave += GloamEventsLocal::WaveEvery; SendWave(); }

		const AGloamWizard* Wizard = AGloamWizard::Find(Mode);
		const bool bAway = Wizard && FVector::Dist2D(Wizard->GetActorLocation(), Thing->GetActorLocation()) > GloamEventsLocal::ClockLeash;
		AwayFor = bAway ? AwayFor + DeltaTime : 0.f;
		if (!bAway) { bWarnedAway = false; }
		else if (!bWarnedAway)
		{
			bWarnedAway = true;
			if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Toast(LOCTEXT("ClockAway", "The clock is slowing. Go back to it"), GloamEventsLocal::Coral); }
		}
		if (AwayFor >= GloamEventsLocal::LeashGrace) { Lose(LOCTEXT("ClockLost", "The clock has run down")); }
	}
	else if (Kind == EGloamEvent::LampVigil && Clock >= GloamEventsLocal::VigilSeconds)
	{
		Lose(LOCTEXT("VigilLost", "The lamps gutter out"));
	}
}

void UGloamFloorEvent::Win(const FText& Line)
{
	State = EGloamEventState::Won;
	// The reward has dice of its own, not those of the foe that happened to be the last.
	const GloamDice::FTurn Turn(Mode->Cup, Mode->LootRng, Mode->EventRng, GloamDice::EWho::Event, GloamIndex(Kind));
	const FVector At = Things.Num() > 0 && IsValid(Things[0]) ? Things[0]->GetActorLocation() : FVector::ZeroVector;
	const int32 Floor = Mode->GetFloorInfo().Floor;
	if (UGloamFx* Fx = UGloamFx::Get(Mode)) { Fx->Cue(EGloamCue::Bell, At, 1.3f); }
	if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Toast(Line, GloamEventsLocal::Amber); }
	GloamForgeFinds::EventWon(*Mode, Kind, At);

	switch (Kind)
	{
	case EGloamEvent::UnwoundClock:
		if (Things.Num() > 0 && IsValid(Things[0])) { Mode->PlaceChest(At + Things[0]->GetActorForwardVector() * 230.f, 3, EGloamRarity::Etched); }
		break;
	case EGloamEvent::SealedCabinet:
		if (Things.Num() > 0 && IsValid(Things[0]))
		{
			const FVector Front = At + Things[0]->GetActorForwardVector() * 150.f;
			Mode->DropLoot(Front, 1, 0.f, EGloamRarity::Gilded);
			for (int32 Heap = 0; Heap < 3; ++Heap) { Mode->DropLoose(EGloamPickup::Filings, 3 + Floor / 2, Front); }
		}
		break;
	case EGloamEvent::BeastNest:
		Mode->DropLoot(At, 2, 0.f, EGloamRarity::Etched);
		for (int32 Heap = 0; Heap < 4; ++Heap) { Mode->DropLoose(EGloamPickup::Filings, 3 + Floor / 2, At); }
		Mode->DropLoose(EGloamPickup::Mote, 1, At);
		break;
	case EGloamEvent::StrayLantern:
		Mode->PlaceChest(At, 3, EGloamRarity::Etched);
		break;
	case EGloamEvent::DrownedChoir:
	{
		// In front of the hero, not under the bells.
		const AGloamWizard* Wizard = AGloamWizard::Find(Mode);
		Mode->PlaceChest(Wizard ? Wizard->GetActorLocation() + Wizard->GetActorForwardVector() * 160.f : At, 3, EGloamRarity::Etched);
		Mode->DropLens(At, 0.3f);
		break;
	}
	case EGloamEvent::Smuggler:
		Mode->DropLoot(At, 1, 0.3f, EGloamRarity::Gilded);
		Mode->DropLoot(At, 2, 0.f, EGloamRarity::Etched);
		for (int32 Heap = 0; Heap < 5; ++Heap) { Mode->DropLoose(EGloamPickup::Filings, 3 + Floor / 2, At); }
		break;
	case EGloamEvent::MirrorDuel:
	{
		const FVector Front = Things.Num() > 0 && IsValid(Things[0]) ? At + Things[0]->GetActorForwardVector() * 190.f : At;
		Mode->DropLoot(Front, 1, 0.5f, EGloamRarity::Gilded);
		Mode->DropLens(Front, 0.5f);
		Mode->DropLoose(EGloamPickup::Tonic, 1, Front);
		UGloamHero* Hero = bOtherMade ? UGloamGameInstance::HeroOf(Mode) : nullptr;
		if (Hero) { Hero->AddXp(GloamRules::Foe(EGloamFoeKind::DrownedDiver).Xp * GloamRules::FoeXpScale(Floor) * GloamEventsLocal::OtherXp * GloamOmens::XpShare(Mode->GetFloorInfo())); }
		break;
	}
	case EGloamEvent::Cartographer:
	{
		const AGloamWizard* Wizard = AGloamWizard::Find(Mode);
		const FVector Here = Wizard ? Wizard->GetActorLocation() : At;
		Mode->Info.Seen.Init(true, Mode->Info.Cells.Num());
		Mode->DropLens(Here, 0.2f);
		Mode->DropLoot(Here, 1, 0.f, EGloamRarity::Etched);
		for (int32 Heap = 0; Heap < 3; ++Heap) { Mode->DropLoose(EGloamPickup::Filings, 3 + Floor / 2, Here); }
		break;
	}
	case EGloamEvent::LampVigil:
	{
		// The reward lands at the hero, because any of the three lamps may be the last.
		const AGloamWizard* Wizard = AGloamWizard::Find(Mode);
		const FVector Here = Wizard ? Wizard->GetActorLocation() : At;
		FGloamAffix Bright;
		Bright.Stat = EGloamStat::SpellPower;
		Bright.Value = 0.15f;
		if (UGloamHero* Hero = UGloamGameInstance::HeroOf(Mode)) { Hero->AddBoon(Bright); }
		Mode->DropLoose(EGloamPickup::Tonic, 1, Here);
		Mode->DropLoot(Here, 2, 0.f);
		break;
	}
	default:
		break;
	}
}

void UGloamFloorEvent::Lose(const FText& Line)
{
	State = EGloamEventState::Lost;
	for (AGloamUsable* Thing : Things)
	{
		if (IsValid(Thing)) { Thing->SetReady(false); Thing->SetLight(GloamEventsLocal::Amber, 0.f); }
	}
	if (UGloamUi* Ui = UGloamUi::Get(Mode)) { Ui->Toast(Line, GloamEventsLocal::Coral); }
	if (UGloamFx* Fx = UGloamFx::Get(Mode)) { Fx->CueUi(EGloamCue::Denied); }
}

FText UGloamFloorEvent::GetObjective() const
{
	if (State != EGloamEventState::Running) { return FText(); }
	switch (Kind)
	{
	case EGloamEvent::UnwoundClock:
		return FText::Format(LOCTEXT("ClockLine", "Survive by the clock: {0}"), FMath::CeilToInt32(FMath::Max(0.f, GloamEventsLocal::ClockSeconds - Clock)));
	case EGloamEvent::SealedCabinet:
		return FText::Format(LOCTEXT("CabinetLine", "Fell the two from the cabinet: {0} left"), FMath::Max(0, Guards.Num() - GuardsDown));
	case EGloamEvent::LampVigil:
		return FText::Format(LOCTEXT("VigilLine", "Light the lamps: {0} of {1}"), LampsLit, GloamEventsLocal::LampCount);
	case EGloamEvent::BeastNest:
		return LOCTEXT("NestLine", "Break the nest");
	case EGloamEvent::StrayLantern:
		return LOCTEXT("LanternLine", "Follow the light");
	case EGloamEvent::DrownedChoir:
		return FText::Format(LOCTEXT("ChoirLine", "Keep all three bells ringing: {0}"), FMath::CeilToInt32(FMath::Max(0.f, GloamEventsLocal::ChoirSeconds - Clock)));
	case EGloamEvent::Smuggler:
		if (Mode && Path.Num() > 0 && Mode->GetFloorInfo().WorldToCell(Path.Last()) != Mode->GetFloorInfo().Exit)
		{
			return FText::Format(LOCTEXT("CartLineLevel", "Bring the cart to the way to the next level: {0}% whole"), FMath::CeilToInt32(CartHealth * 100.f));
		}
		return FText::Format(LOCTEXT("CartLine", "Bring the cart to the hatch: {0}% whole"), FMath::CeilToInt32(CartHealth * 100.f));
	case EGloamEvent::MirrorDuel:
		return LOCTEXT("MirrorLine", "Beat yourself");
	case EGloamEvent::Cartographer:
		return FText::Format(LOCTEXT("MarkLine", "Copy the survey marks: {0} of {1}"), MarksFound, Things.Num());
	default:
		return FText();
	}
}

float UGloamFloorEvent::GetProgress() const
{
	if (State != EGloamEventState::Running) { return -1.f; }
	switch (Kind)
	{
	case EGloamEvent::UnwoundClock: return FMath::Clamp(Clock / GloamEventsLocal::ClockSeconds, 0.f, 1.f);
	case EGloamEvent::LampVigil:    return FMath::Clamp(1.f - Clock / GloamEventsLocal::VigilSeconds, 0.f, 1.f);
	case EGloamEvent::BeastNest:    return FMath::Clamp(1.f - NestLeft / 9.f, 0.f, 1.f);
	case EGloamEvent::DrownedChoir: return FMath::Clamp(Clock / GloamEventsLocal::ChoirSeconds, 0.f, 1.f);
	case EGloamEvent::Cartographer: return Things.Num() > 0 ? FMath::Clamp(static_cast<float>(MarksFound) / Things.Num(), 0.f, 1.f) : -1.f;
	case EGloamEvent::MirrorDuel:   return Other.IsValid() ? 1.f - Other->HealthFraction() : -1.f;
	case EGloamEvent::Smuggler:
	case EGloamEvent::StrayLantern: return Path.Num() > 0 ? FMath::Clamp(static_cast<float>(PathAt) / Path.Num(), 0.f, 1.f) : -1.f;
	default:                        return -1.f;
	}
}

#undef LOCTEXT_NAMESPACE
