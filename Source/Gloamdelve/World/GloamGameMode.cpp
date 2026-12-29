#include "GloamGameMode.h"

#include "GloamAssets.h"

#include "Gloamdelve.h"
#include "GloamController.h"
#include "Foes/GloamCompanion.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "Hero/GloamLifeHand.h"
#include "Hero/GloamVowHand.h"
#include "GloamRules.h"
#include "Dev/GloamSelfCheck.h"
#include "Rules/GloamLastRun.h"
#include "GloamUi.h"
#include "GloamBody.h"
#include "GloamWizard.h"
#include "GloamBreakables.h"
#include "GloamCritters.h"
#include "GloamDebris.h"
#include "GloamEvents.h"
#include "GloamFloorBuilder.h"
#include "GloamFolkOfMooring.h"
#include "GloamGround.h"
#include "World/GloamArchitecture.h"
#include "GloamHarbourRafts.h"
#include "GloamHazards.h"
#include "GloamMooring.h"
#include "GloamNavBounds.h"
#include "GloamPickup.h"
#include "GloamGreatSights.h"
#include "GloamMeetings.h"
#include "GloamRegionRooms.h"
#include "GloamRoomGround.h"
#include "GloamRoomPieces.h"
#include "GloamRoomWishes.h"
#include "GloamRegions.h"
#include "GloamLayoutCuts.h"
#include "GloamLayoutShapes5.h"
#include "GloamLevelLinks.h"
#include "GloamSetPieces.h"
#include "World/GloamPractice.h"
#include "GloamTell.h"
#include "GloamUsable.h"
#include "World/GloamArrival.h"
#include "World/GloamBookAnimals.h"
#include "World/GloamBookWatch.h"
#include "World/GloamBorders.h"
#include "World/GloamDailyDive.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamCrossings.h"
#include "World/GloamForgeFinds.h"
#include "World/GloamFishing.h"
#include "World/GloamSunkRules.h"
#include "Foes/GloamWild.h"
#include "Foes/GloamHunters.h"
#include "World/GloamCommissions.h"
#include "World/GloamPowers.h"
#include "World/GloamPlants.h"
#include "World/GloamFloorExtras.h"
#include "Hero/GloamTradeHands.h"
#include "World/GloamListening.h"
#include "World/GloamTracks.h"
#include "World/GloamTradePlaces.h"
#include "World/GloamFloorParts.h"
#include "World/GloamFloorState.h"
#include "World/GloamHatches.h"
#include "World/GloamHatchesBelow.h"
#include "World/GloamPastsBelow.h"
#include "World/GloamFloorKeeper.h"
#include "World/GloamGreatMachines.h"
#include "World/GloamWaters.h"
#include "World/GloamCrew.h"
#include "World/GloamHomeBelow.h"
#include "World/GloamRoadPick.h"
#include "World/GloamRoads.h"
#include "World/GloamSleeper.h"
#include "World/GloamSoundscape.h"
#include "Foes/GloamBosses.h"
#include "Foes/GloamMawFolk.h"
#include "Foes/GloamPack.h"
#include "Foes/GloamRoomPlan.h"
#include "Foes/GloamOuterFoes.h"
#include "Foes/GloamTraits.h"
#include "Hero/GloamFlow4.h"
#include "Hero/GloamLens.h"
#include "Hero/GloamPathsWarden.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamFirsts.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamFinds.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamHdProps.h"
#include "Rules/GloamSurfaces.h"
#include "World/GloamSky.h"
#include "World/GloamTitleScene.h"
#include "Ui/GloamTeach.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "NavigationSystem.h"

#define LOCTEXT_NAMESPACE "GloamGameMode"

namespace GloamGameModeLocal
{
	constexpr float CellSize = GloamConst::CellSize;
	constexpr int32 MostStanding = 130;         // hard limit including summons and event waves
	constexpr double SpawnSlice = 0.012;        // seconds of foe spawning in one tick
	constexpr double BuildSlice = 0.012;
	constexpr double PathsLimit = 1.6;          // seconds to wait for the navmesh
	constexpr float DeathPause = 1.8f;
	constexpr float ArenaReach = 4.6f * CellSize;
	constexpr int32 KillsPerTonic = 25;
	constexpr float LampfailLight = 0.45f;
	constexpr float LampfailFoes = 1.25f;
	constexpr float LampfailGain = GloamFinds::LampfailGain;       // more xp, loot and Luck
	constexpr float EliteXp = 4.f;
	constexpr float ShrineSeconds = 60.f;
	constexpr float StreakGap = 3.f;            // seconds between two kills of one streak
	constexpr float DodgeSmash = 62.f;
	constexpr int32 ChampionsFrom = 12;
	constexpr float ChampionChance = 0.4f;
	constexpr int32 MarrowsStock = 8;
	constexpr float WetJump = 460.f;            // how far volt jumps on a flooded floor
	constexpr double WallReach = 170.0;         // half the width of a cracked wall that can be hit

	const FLinearColor Amber(1.f, 0.58f, 0.22f);

	// A thing that breaks is known by its place, to ten centimetres.
	int32 PlaceNumber(const FVector& At) { return FMath::RoundToInt32(At.X * 0.1) * 8192 + FMath::RoundToInt32(At.Y * 0.1); }

	FText StyleLine(EGloamFloorStyle Style)
	{
		switch (Style)
		{
		case EGloamFloorStyle::Galleries: return LOCTEXT("StyleGalleries", "The Long Galleries");
		case EGloamFloorStyle::SiltCaves: return LOCTEXT("StyleCaves", "The Silt Caves");
		case EGloamFloorStyle::Arena:     return LOCTEXT("StyleArena", "Something large is awake below");
		case EGloamFloorStyle::Causeways: return LOCTEXT("StyleCauseways", "The Causeways");
		case EGloamFloorStyle::Hive:      return LOCTEXT("StyleHive", "The Hive");
		case EGloamFloorStyle::Mooring:   return LOCTEXT("StyleMooring", "Rafts, lamps, and somebody awake");
		default:                          return LOCTEXT("StyleRings", "The Ring Walks");
		}
	}

	bool IsOld(EGloamFoeKind Kind) { return GloamIndex(Kind) < GloamIndex(EGloamFoeKind::OldMeridian); }

	bool IsPlain(EGloamFoeKind Kind) { return !GloamRules::Foe(Kind).bBoss && GloamRules::Foe(Kind).SpawnWeight > 0.f; }
}

AGloamGameMode::AGloamGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;            // loading may be asked for from a paused menu
	DefaultPawnClass = nullptr;
	SpectatorClass = nullptr;                               // no free camera on the title screen
	PlayerControllerClass = AGloamController::StaticClass();
}

AGloamGameMode* AGloamGameMode::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetAuthGameMode<AGloamGameMode>() : nullptr;
}

void AGloamGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	// Nothing: SpawnWizard gives the player a body when a floor is ready.
}

void AGloamGameMode::BeginPlay()
{
	Super::BeginPlay();
	UWorld* World = GetWorld();
	Builder = World->SpawnActor<AGloamFloorBuilder>();
	Bounds = World->SpawnActor<AGloamNavBounds>();
	if (Builder) { Builder->SetLook(EGloamBiome::DrownedHalls); }
	GloamFloorParts::Open();
	bNeedsScreen = true;
	ScreenTicks = 0;
}

void AGloamGameMode::OpenFirstScreen()
{
	bNeedsScreen = false;
	GloamSelfCheck::Begin();                                 // only with its switch, and only in a folder made for it
#if !UE_BUILD_SHIPPING
	const TCHAR* Line = FCommandLine::Get();
	FParse::Value(Line, TEXT("-GloamSeed="), ForcedSeed);
	int32 Dives = 0;
	if (FParse::Value(Line, TEXT("-GloamDive="), Dives)) { DivesLeft = FMath::Max(0, Dives); }

	int32 AutoFloor = 0;
	if (FParse::Value(Line, TEXT("-GloamAuto="), AutoFloor) && AutoFloor > 0)
	{
		UGloamGameInstance* Game = UGloamGameInstance::Get(this);
		if (Game && Game->CreateHero(TEXT("Lamplighter"), true))
		{
			UE_LOG(LogGloam, Log, TEXT("GloamAuto: floor %d with a temporary hero"), AutoFloor);
			StartLoad(AutoFloor);
			return;
		}
		UE_LOG(LogGloam, Error, TEXT("GloamAuto: could not make a temporary hero"));
	}
#endif
	if (UGloamUi* Ui = UGloamUi::Get(this))
	{
		Ui->ShowHud(false);
		Ui->OpenScreen(EGloamScreen::Title);
		if (GloamLastRun::Before() == GloamLastRun::EEnd::Cut && !GloamLastRun::IsTrial())
		{
			Ui->Toast(LOCTEXT("CutOff", "The game stopped without closing last time. Your heroes are here, as they were last saved."));
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->SetAmbience(0, false); Fx->SetSoundscape(EGloamBiome::DrownedHalls, false, 0.f); }
	GloamTitleScene::Open(*this);
}

// ---------------------------------------------------------------- Flow

void AGloamGameMode::BeginDelve(int32 Floor)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { UE_LOG(LogGloam, Warning, TEXT("BeginDelve without a hero")); ReturnToTitle(); return; }
	StartLoad(FMath::Clamp(Floor, 1, FMath::Max(1, Hero->Data().DeepestFloor)));
}

// The harbour lies beside the delve: nothing about the hero's floor changes, except that a beaten boss is behind them.
void AGloamGameMode::PassBoss()
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (Hero && bReady && !bHeroDown && Info.bBossFloor && bHatchOpen && !Info.IsMooring() && Hero->Data().CurrentFloor == Info.Floor)
	{
		CountOmens(*Hero);
		Hero->SetFloor(Info.Floor + 1);
	}
}

void AGloamGameMode::GoToMooring()
{
	if (Phase != ELoad::Idle) { return; }
	if (UGloamDailyDive::Leaving(this)) { return; }         // a lent hero goes no further than this; the own one comes home
	if (UGloamPractice::Leaving(this)) { return; }          // the same for the practice raft
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { UE_LOG(LogGloam, Warning, TEXT("GoToMooring without a hero")); ReturnToTitle(); return; }
	PassBoss();
	StartLoad(Hero->Data().CurrentFloor, true);
}

bool AGloamGameMode::MayTravelTo(int32 Floor) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || Floor < 1) { return false; }
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	return Floor == Hero->Data().CurrentFloor || (Floor % GloamConst::BossEvery == 0 && Floor <= Hero->Data().DeepestFloor)
		|| (Harbour && GloamHarbour::BellStops(Hero->Data(), Harbour->Data(), Floor));
}

void AGloamGameMode::TravelTo(int32 Floor)
{
	if (!MayTravelTo(Floor)) { UE_LOG(LogGloam, Log, TEXT("The bell does not go to floor %d"), Floor); return; }
	StartLoad(Floor);
}

void AGloamGameMode::OnHomeBellUsed(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::BellTravel); }
	if (UGloamErrands* Errands = UGloamErrands::Get(this)) { Errands->BringHome(); }
	GoToMooring();
}

void AGloamGameMode::Descend()
{
	if (!bReady || bHeroDown) { return; }
	if (Info.IsMooring()) { StartLoad(Info.Floor); return; }
	if (UGloamDailyDive::AtHatch(this)) { return; }
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this))
	{
		CountOmens(*Hero);
		Hero->Change([](FGloamHeroSave& Data) { GloamFinds::FloorDone(Data.Owed); return true; });
		// Who has never seen the harbor is taken there once, after the second floor. The next floor waits.
		if (GloamTeach::GoesHomeFirst(*this))
		{
			Hero->SetFloor(Info.Floor + 1);
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::BellTravel); }
			StartLoad(Info.Floor + 1, true);
			if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->SetLoading(true, LOCTEXT("LoadingHomeFirst", "A bell rings below the hatch. Up to the Mooring first")); }
			return;
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Descend); }
	StartLoad(Info.Floor + 1);
}

void AGloamGameMode::RetryFloor()
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { ReturnToTitle(); return; }
	StartLoad(Info.Floor > 0 ? Info.Floor : Hero->Data().CurrentFloor);
}

void AGloamGameMode::ReturnToTitle()
{
	UGloamFloorKeeper::Leaving(*this);                      // while everything still stands
	Phase = ELoad::Idle;
	DivesLeft = 0;
	ClearFloor();
	LastSkill = EGloamSpell::None;
	FolkMemory.Reset();
	KillsTowardTonic = 0;
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->ReleaseHero(); }
	if (Builder) { Builder->SetLook(EGloamBiome::DrownedHalls); }
	if (UGloamUi* Ui = UGloamUi::Get(this))
	{
		Ui->SetLoading(false);
		Ui->ShowHud(false);
		Ui->OpenScreen(EGloamScreen::Title);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->SetAmbience(0, false); Fx->SetSoundscape(EGloamBiome::DrownedHalls, false, 0.f); }
	GloamTitleScene::Open(*this);
}

// ---------------------------------------------------------------- Loading

void AGloamGameMode::StartLoad(int32 Floor, bool bHome)
{
	if (Phase != ELoad::Idle) { return; }                   // one at a time; a second press during loading is ignored
	if (!bHome && UGloamPractice::Leaving(this)) { return; }        // no lent hero of the practice raft ever goes down
	LoadFloor = FMath::Max(1, Floor);
	bLoadHome = bHome;
	LoadTicks = 0;
	Phase = ELoad::Cover;
	bReady = false;
	if (Event) { Event->Stop(); }
	if (AGloamWizard* Wizard = AGloamWizard::Find(this)) { Wizard->SetInputEnabled(false); }
	if (UGloamUi* Ui = UGloamUi::Get(this))
	{
		Ui->SetLoading(true, bHome ? LOCTEXT("LoadingHome", "Coming up to the Mooring") : FText::Format(LOCTEXT("LoadingLine", "Floor {0}"), LoadFloor));
		if (Ui->GetScreen() != EGloamScreen::None) { Ui->OpenScreen(EGloamScreen::None); }   // also ends any pause
	}
}

void AGloamGameMode::TickLoad()
{
	++LoadTicks;
	switch (Phase)
	{
	case ELoad::Cover:
		if (LoadTicks >= 3) { Phase = ELoad::Clear; }       // the cover has been drawn by now
		break;

	case ELoad::Clear:
	{
		const GloamArrival::FStep Step("cover: clearing the old floor");
		ClearFloor();
		GloamArrival::Crossing(*this, LoadFloor, bLoadHome);        // what the next floor needs is held through the clean-up
		// Everything from the last floor goes now, behind the cover, instead of piling up over a long session.
		// The same floor again, after a fall, finds its art still there.
		if (UGloamAssets* Assets = GloamFlow4::HoldArt(this, LoadFloor, bLoadHome) ? nullptr : UGloamAssets::Get(this)) { Assets->Forget(); }
		if (GEngine) { GEngine->ForceGarbageCollection(true); }
		LoadTicks = 0;
		Phase = ELoad::Build;
		break;
	}

	case ELoad::Build:
		if (LoadTicks < 2) { break; }                       // let the collection run first
		if (!UGloamGameInstance::HeroOf(this))
		{
			UE_LOG(LogGloam, Warning, TEXT("The hero went away while a floor was loading"));
			ReturnToTitle();
			return;
		}
		if (bLoadHome)
		{
			const GloamArrival::FStep Step("cover: planning the Mooring");
			MakeMooring();
		}
		else if (bRestWaits) { MakeRest(); }
		else { MakeFloor(); }
		if (bRestWaits) { break; }                          // its second half comes with the next picture
		Phase = ELoad::Raise;
		break;

	case ELoad::Raise:
		// The cover keeps moving while the pieces go up a few at a time.
		if (Builder && !Builder->Step(Flow, GloamFlow4::LoadSlice(GloamGameModeLocal::BuildSlice))) { break; }
		Phase = ELoad::Dress;
		break;

	case ELoad::Dress:
		if (Info.IsMooring())
		{
			// Nobody hunts here, so there is no navmesh to wait for.
			const GloamArrival::FStep Step("dress: the Mooring");
			OpenMooring();
			Phase = ELoad::Finish;
			break;
		}
		if (!DressFloor(GloamFlow4::LoadSlice(GloamGameModeLocal::BuildSlice))) { break; }
		GloamArrival::Stands(*this);                        // while the paths are worked out, everything is looked at once
		DressNext = 0;
		LoadTicks = 0;
		Phase = ELoad::Settle;
		break;

	case ELoad::Settle:
		if (LoadTicks < 3) { break; }                       // bounds changes are queued for the next navigation tick
		PathsSince = FPlatformTime::Seconds();
		Phase = ELoad::Paths;
		break;

	case ELoad::Paths:
	{
		const double Waited = FPlatformTime::Seconds() - PathsSince;
		const bool bFound = ArePathsReady();
		if (DressNext == 0 && !bFound && Waited < GloamGameModeLocal::PathsLimit) { break; }
		if (DressNext > 0) {}                               // told already
		else if (bFound) { UE_LOG(LogGloam, Log, TEXT("Floor %d: navmesh ready after %.2f s"), Info.Floor, Waited); }
		else { UE_LOG(LogGloam, Warning, TEXT("Floor %d: no navmesh after %.1f s, foes will use the flow grid"), Info.Floor, Waited); }
		if (!FGloamFloorHand::QueuesFoes(*this))            // a floor that is opened again has its foes, its goal and its finds already
		{
			// In three pictures, always in this order: they throw the same dice.
			const GloamArrival::FStep Step(DressNext == 0 ? "cover: choosing the foes" : DressNext == 1 ? "cover: arranging meetings" : "cover: filling chests");
			if (DressNext == 0)
			{
				QueueFoes();
				UGloamDailyDive::ShapeFoes(*this);
			}
			else if (DressNext == 1)
			{
				FGloamExtrasHand::ShutPlain(*this, true);
				UGloamMeetings::Arrange(*this, Recipes);
				FGloamExtrasHand::ShutPlain(*this, false);
			}
			else
			{
				if (!FGloamExtrasHand::IsInside(this)) { UGloamHomeBelow::BeforeGoal(*this); RollBounty(); UGloamHomeBelow::AfterGoal(*this); }
				FillFinds();
				if (!FGloamExtrasHand::IsInside(this)) { NoteFloor(); }
			}
			if (++DressNext < 3) { break; }
		}
		DressNext = 0;
		Phase = ELoad::Foes;
		break;
	}

	case ELoad::Foes:
	{
		if (FGloamFloorHand::Raises(*this, GloamFlow4::LoadSlice(GloamGameModeLocal::SpawnSlice))) { break; }
		if (bBeastWaits)
		{
			bBeastWaits = false;
			Beast = SpawnFoe(BeastSpawn);
			if (!Beast.IsValid()) { Bounty = FGloamBountyState(); }
		}
		const double Until = FPlatformTime::Seconds() + GloamFlow4::LoadSlice(GloamGameModeLocal::SpawnSlice);
		while (Waiting.Num() > 0)
		{
			const FGloamFoeSpawn Next = Waiting.Pop(EAllowShrinking::No);
			AGloamFoe* Foe = SpawnFoe(Next);
			if (Foe && GloamRules::Foe(Next.Kind).bBoss)
			{
				Boss = Foe;
				if (AGloamBoss* Great = Cast<AGloamBoss>(Foe)) { Great->OnStage.AddUObject(this, &AGloamGameMode::BossTurned); }
			}
			if (FPlatformTime::Seconds() >= Until) { break; }
		}
		if (Waiting.Num() == 0) { Phase = ELoad::Finish; }
		break;
	}

	case ELoad::Finish:
		if (!GloamFlow4::WarmUp(this)) { break; }           // what play would have to load in the middle of a fight
		if (!GloamArrival::Shown(*this)) { break; }         // and draw for the first time
		if (!AGloamWizard::Find(this))
		{
			// Still behind the cover: his figure, his clips and his pipelines are not there from one picture to the next.
			const GloamArrival::FStep Step("cover: the hero comes");
			SpawnWizard();
			if (AGloamWizard* Early = AGloamWizard::Find(this)) { Early->SetInputEnabled(false); Early->SetCanBeDamaged(false); }      // nobody's prey yet
		}
		if (!GloamArrival::Stood(*this)) { break; }
		{
			const GloamArrival::FStep Step("cover: opening it");
			FinishLoad();
		}
		break;

	default:
		break;
	}
}

void AGloamGameMode::ClearFloor()
{
	GloamTitleScene::Leave(*this);
	GloamHarbourRafts::LeaveFloor(this, bLoadHome && Phase != ELoad::Idle);
	bReady = false;
	GloamTell::Leaving(this);
	GloamBook::Flush(this);
	GloamSurfaces::Forget(this);
	UGloamWild::LeaveFloor(this);                           // the plants are an actor and go with the others
	UGloamPowers::LeaveFloor(this);
	UGloamHunters::LeaveFloor(this);
	UGloamCommissions::LeaveFloor(this);
	GloamFloorParts::Leave(*this);
	if (Event) { Event->Stop(); }
	Event = nullptr;

	if (APlayerController* Player = GetWorld()->GetFirstPlayerController())
	{
		if (Player->GetPawn()) { Player->UnPossess(); }
	}

	// Every actor of ours goes, including shots and pools of other packages, except the few that live all session.
	const UPackage* Ours = AGloamGameMode::StaticClass()->GetOutermost();
	TArray<AActor*> Doomed;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Thing = *It;
		if (Thing->GetClass()->GetOutermost() != Ours || Thing == Builder.Get() || Thing == Bounds.Get()) { continue; }
		if (Thing->IsA<AGameModeBase>() || Thing->IsA<APlayerController>()) { continue; }
		Doomed.Add(Thing);
	}
	for (AActor* Thing : Doomed)
	{
		if (IsValid(Thing)) { Thing->Destroy(); }
	}

	Breakables = nullptr;
	Hazards = nullptr;
	Critters = nullptr;
	SetPieces = nullptr;
	Mooring = nullptr;
	Wetted.Empty();
	WetClock = 0.f;
	Hunger = GloamOmens::FHunger();
	bTonicTaken = false;
	Bounty = FGloamBountyState();
	Offers.Empty();
	bBeastWaits = false;
	Beast = nullptr;
	ShrineKind = INDEX_NONE;                                // the boon itself ends with the floor
	ShrineLeft = 0.f;
	Streak = 0;
	StreakLeft = 0.f;
	Danger = 0.f;
	DodgeLeft = 0.f;
	Foes.Empty();
	Usables.Empty();
	TokenHolders.Empty();
	Waiting.Empty();
	Coming.Empty();
	DressNext = 0;
	bRestWaits = false;
	Boss = nullptr;
	Hatch = nullptr;
	bBossSeen = false;
	bGateShut = false;
	bHatchOpen = false;
	Holds = GloamFinds::FLoad();
	OneStoried = GloamFinds::FKeeper();
	ShutChests.Empty();
	bHeroDown = false;
	DeathClock = 0.f;
	WakeScale = 1.f;
	HeroCell = FIntPoint(-1, -1);
	Flow.Reset();
	Layout = FGloamLayout();
	Recipes.Reset();
	Sight = FGloamSightWork();
	Info = FGloamFloorInfo();
	if (Builder) { Builder->Clear(); }
	if (Bounds) { Bounds->SetFloorBox(FBox(ForceInit)); }   // drops the old navmesh tiles
}

void AGloamGameMode::MakeFloor()
{
	UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const GloamArrival::FStep Step("cover: planning the floor");
	BuildBegan = FPlatformTime::Seconds();
	if (FGloamExtrasHand::MakeSide(*this)) { return; }      // a side delve stands in for the floor; its visit is not counted

	if (!FGloamFloorHand::Begins(*this, *Hero))             // true: this floor was left half explored, and it is the same visit still
	{
		Hero->SetFloor(LoadFloor);                          // also counts the visit and ends all boons
		LoadFloor = Hero->Data().CurrentFloor;
		GloamRoads::Settle(*Hero, LoadFloor);
	}

	FloorAsk = GloamForecast::Of(Hero->Data(), LoadFloor, GloamChart::RoadAt(Hero->Data(), LoadFloor));
	if (const UGloamErrands* Errands = UGloamErrands::Get(this)) { FloorAsk.Wanted = Errands->WantsEvent(LoadFloor); }
	if (FloorAsk.Wanted == EGloamEvent::None) { FloorAsk.Wanted = GloamLifeWorld::WantsEvent(this, LoadFloor); }
	if (ForcedBiome != INDEX_NONE) { FloorAsk.Biome = static_cast<EGloamBiome>(ForcedBiome); }
	else if (ForcedSeed != 0) { FloorAsk.Biome = GloamRules::BiomeFor(LoadFloor, 0); }

	// The number of the floor: the one of the road, or the one of 64 that repeats least of what this hero has met.
	// One that is opened again keeps its own: the book has it already, and the road has used it up.
	// Behind a hatch lies what its plate said (GloamHatches, which asks the road and the book). The lent hero of a daily dive goes
	// the way without plates: that floor has to be the same for everybody.
	const bool bOwnWay = ForcedSeed == 0 && !Game->IsLent();
	const int32 Kept = FGloamFloorHand::KeptSeed(*this);    // of a floor that was left half explored: the plate was settled when he came to it
	if (bOwnWay && Kept == 0) { Hero->Change([this](FGloamHeroSave& Data) { return GloamHatches::Settle(Data, LoadFloor, FloorAsk.Wanted); }); }
	if (Kept == 0) { Game->SaveHero(false); }
	int32 Seed = Kept != 0 ? Kept : bOwnWay ? Hero->Data().Ways.Next.Seed : ForcedSeed;
	if (Seed == 0) { Hero->Change([this, &Seed](FGloamHeroSave& Data) { Seed = GloamRoadPick::TakeFloor(Data, FloorAsk); return true; }); }
	Cup.Fill(Seed);
	EventRng.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0xE7u)));
	LootRng.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x10u)));

	EGloamFloorStyle Style = GloamForecast::StyleOf(Seed, LoadFloor);
	if (ForcedStyle != INDEX_NONE && Style != EGloamFloorStyle::Arena) { Style = static_cast<EGloamFloorStyle>(ForcedStyle); }
	const EGloamBiome Biome = FloorAsk.Biome;
	const EGloamFoeKind BossKind = PickBoss(LoadFloor);
	FGloamExtrasHand::Remember(*this, Seed, Style, Biome, BossKind);
	Layout = GloamLayouts::Make(Seed, Style, LoadFloor, Biome, BossKind, GloamForecast::AsideOf(Seed, Biome));
	if (Layout.bPlain) { UE_LOG(LogGloam, Warning, TEXT("Floor %d seed %d: no layout passed, using the plain one"), LoadFloor, Seed); }
	TArray<EGloamRoomSet> WereSets;
	for (const FGloamRoom& Room : Layout.Rooms) { WereSets.Add(Room.Set); }
	if (ForcedSet != INDEX_NONE)
	{
		const EGloamRoomSet Wanted = static_cast<EGloamRoomSet>(ForcedSet);
		if (GloamLayouts::ForceSet(Layout, Wanted) == INDEX_NONE) { UE_LOG(LogGloam, Display, TEXT("No room of this floor can hold %s. Try again, or another floor"), GloamLayouts::SetName(Wanted)); }
	}
	else if (const UGloamErrands* Errands = UGloamErrands::Get(this)) { Errands->ShapeFloor(Layout, LoadFloor, Biome); }
	if (ForcedSet == INDEX_NONE) { UGloamHomeBelow::ShapeFloor(*this, Seed, FGloamFloorHand::KeptSeed(*this) != 0); }

	Info = FGloamFloorInfo();
	Info.Floor = LoadFloor;
	Info.Seed = Seed;
	Info.Style = Layout.Style;
	Info.bBossFloor = LoadFloor % GloamConst::BossEvery == 0;
	Info.Biome = Biome;
	Info.BossKind = BossKind;
	if (bOwnWay) { Info.Way = Hero->Data().Ways.Next; }
	else if (ForcedSeed != 0) { Info.Way = GloamHatches::Read(LoadFloor, Seed, Biome); }
	if (const GloamConditions::FRow* State = GloamConditions::Find(Info.Way.Condition); State && State->Biome != Biome) { Info.Way.Condition = GloamConditions::Pick(Biome, LoadFloor, Seed); }      // Gloam.Biome asks for another region
	Info.Tide = Hero->Tide();
	Info.Omens = GloamRules::OmensFor(LoadFloor, Info.Tide, Seed);
	if (ForcedOmen > 0) { Info.Omens = { static_cast<EGloamOmen>(ForcedOmen) }; }
	UGloamDailyDive::Mark(*this, Info);
	AGloamTracks::Ask(*this, *Hero, LoadFloor);              // a trail asks the floor menu for its place before anybody reads it
	UGloamCrossings::Enter(*this, *Hero, LoadFloor);          // asks the floor menu for a crossing: before anybody reads it
	GloamRoads::Mark(*Hero, Info);
	GloamOmens::AddBoons(*Hero, Info);
	// Sky, weather, hour, machine, journey: Info.Below. A journey or another hall of a boss brings a plan of its own.
	const bool bNeedsPlan = ForcedSet != INDEX_NONE || ForcedEvent != EGloamEvent::None || FloorAsk.Wanted != EGloamEvent::None || Layout.Rooms.Num() != WereSets.Num()
		|| Layout.Rooms.ContainsByPredicate([this, &WereSets](const FGloamRoom& Room) { return Room.Set != WereSets[static_cast<int32>(&Room - Layout.Rooms.GetData())]; });
	if (GloamFloorParts::Make(*this, bNeedsPlan))
	{
		WereSets.Reset();
		for (const FGloamRoom& Room : Layout.Rooms) { WereSets.Add(Room.Set); }
	}
	Info.Width = Layout.Width;
	Info.Height = Layout.Height;
	Info.Cells = Layout.Cells;
	Info.Seen.Init(false, Info.Cells.Num());
	Info.Start = Layout.Start;
	Info.Exit = Layout.Exit;
	const bool bAsked = ForcedEvent != EGloamEvent::None;
	Info.Event = RollEvent(LoadFloor);
	if (!bAsked) { Info.Event = GloamHatches::EventFor(Info, Layout, GloamRoads::EventFor(Info, Layout, Info.Event)); }
	if (Info.Below.HasOwnPlan()) { Info.Event = EGloamEvent::None; }
	FGloamFloorHand::Pins(*this, *Hero);
	if (!Info.Below.HasOwnPlan()) { GloamRoads::Shape(Layout, Info); UGloamHomeBelow::HideRooms(*this); }
	// After the road, whose chests and secrets it has to know. It digs rooms, so the cells are written down again.
	if (!Info.Below.HasOwnPlan()) { GloamFloorPlans::Shape(Layout, Info, Game->IsLent() ? 1 : GloamHatches::HowMany(LoadFloor, Seed, Hero ? GloamTrades::MoreHatches(Hero->Data().Trades) : 0)); }
	GloamFloorParts::Shape(*this);
	Info.Cells = Layout.Cells;
	Info.MoreExits = Layout.Ways.Hatches;
	KeepRoom = INDEX_NONE;
	if (ForcedSet != INDEX_NONE)
	{
		// It may have been that already, without a change.
		KeepRoom = Layout.Rooms.IndexOfByPredicate([this](const FGloamRoom& Room) { return Room.Set == static_cast<EGloamRoomSet>(ForcedSet); });
	}
	for (int32 Room = 0; Room < WereSets.Num() && Room < Layout.Rooms.Num(); ++Room) { if (Layout.Rooms[Room].Set != WereSets[Room]) { KeepRoom = Room; } }
	bRestWaits = true;
}

// What stands in the rooms: the longest part of the plan, so it has a picture of its own.
void AGloamGameMode::MakeRest()
{
	const GloamArrival::FStep Step("cover: choosing the rooms");
	bRestWaits = false;
	const EGloamBiome Biome = Info.Biome;
	GloamRecipes::FWish Wish = GloamRoomWishes::Now();
	if (KeepRoom != INDEX_NONE) { Wish.KeepRoom = KeepRoom; }
	GloamGreatMachines::Wish(*this, Wish);
	Recipes = GloamRecipes::Deal(Layout, Biome, Wish);
	GloamSightRules::Pick(Layout, Biome, Recipes, Sight, Wish.KeepRoom, GloamRoomWishes::Sight());
	// After everything that may still change the plan.
	GloamShapes5::Recheck(Layout);
	if (GloamCuts::IsOn())
	{
		Layout.Cuts = GloamCuts::Plan(Layout);
		Info.Slants = GloamCuts::ByCell(Layout, Layout.Cuts);
	}
	const bool bPlaced = Info.Event != EGloamEvent::None && Info.Event != EGloamEvent::Lampfail && Info.Event != EGloamEvent::Cartographer;
	Info.EventCell = bPlaced ? Layout.EventCell : FIntPoint(-1, -1);

	for (const FGloamNook& Secret : Layout.Secrets) { Info.Secrets.Add(Secret.Centre); }

	Flow.Load(Info);
	Flow.SetRoots(GloamLevels::Roots(Layout));              // each level has to stay whole by itself
	// Known before the furniture goes in, so that nothing is put where it would close the way round them.
	if (bPlaced && Info.Event != EGloamEvent::StrayLantern && Info.Event != EGloamEvent::Smuggler) { Flow.BlockCell(Layout.EventCell); }
	if (Info.Event == EGloamEvent::LampVigil || Info.Event == EGloamEvent::Cartographer) { for (const FIntPoint& Cell : Layout.LampCells) { Flow.BlockCell(Cell); } }
	if (Layout.ShrineCell.X >= 0) { Flow.BlockCell(Layout.ShrineCell); }
	if (Info.Biome == EGloamBiome::DrownedHalls) { for (const FIntPoint& Cell : Layout.HazardCells) { Flow.BlockCell(Cell); } }
	if (FGloamFloorHand::Differs(*this)) { MakeFloor(); return; }        // once at most: the kept floor is given up by then
	FGloamExtrasHand::Plan(*this);
	if (Builder)
	{
		Builder->Begin(Layout, Info, Info.Event == EGloamEvent::SunkenVault);
		Builder->SetRecipes(Recipes, Sight);
	}
	FGloamExtrasHand::Keep(*this);
	AGloamTradePlaces::Plan(*this);                         // before the furniture
	AGloamTracks::Plan(*this);
	GloamFloorParts::Keep(*this);
}

void AGloamGameMode::MakeMooring()
{
	if (FGloamPracticeHand::Make(*this)) { return; }
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	BuildBegan = FPlatformTime::Seconds();
	Hero->ClearBoons();
	bFirstVisit = Hero->Data().MooringVisits == 0;
	if (!UGloamPractice::ComesBack(this)) { Hero->CountMooring(); }     // back from the raft it is the same visit, with the same dice
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }

	const FGloamHeroSave& Life = Hero->Data();
	const int32 Seed = static_cast<int32>(HashCombine(GetTypeHash(Life.HeroSeed), GetTypeHash(Life.MooringVisits)));
	EventRng.Initialize(Seed);
	LootRng.Initialize(Seed ^ 0x55);
	Cup.Fill(Seed);
	Layout = GloamLayouts::MakeMooring();
	Info = FGloamFloorInfo();
	Info.Floor = FMath::Max(1, Life.CurrentFloor);
	Info.Seed = Seed;
	Info.Style = Layout.Style;
	Info.Biome = GloamChart::BiomeAt(Life, Info.Floor);
	Info.Tide = Hero->Tide();
	Info.Width = Layout.Width;
	Info.Height = Layout.Height;
	Info.Cells = Layout.Cells;
	Info.Seen.Init(true, Info.Cells.Num());                 // nobody has to look for anything here
	GloamFloorParts::Harbour(*this);
	Info.Start = Layout.Start;
	Info.Exit = Layout.Exit;
	Flow.Load(Info);
	if (Builder) { Builder->Begin(Layout, Info, false); }
}

void AGloamGameMode::OpenMooring()
{
	if (FGloamPracticeHand::Open(*this)) { return; }
	RollOffers(GloamGameModeLocal::MarrowsStock + (UGloamGameInstance::HeroOf(this) ? GloamErrands::MoreOffers(UGloamGameInstance::HeroOf(this)->Data()) : 0));
	FillFinds();
	Mooring = GetWorld()->SpawnActor<AGloamMooring>();
	if (Mooring) { Mooring->Fill(this, bFirstVisit); }
	AGloamHarbourRafts::Open(this, Mooring);
	AGloamBookAnimals::Open(this, Mooring);
	UGloamPractice::AtHarbour(*this);
	AGloamCrew::Open(this, Mooring);
	GloamFloorParts::Home(*this);
	UE_LOG(LogGloam, Log, TEXT("The Mooring, visit %d, built in %.0f ms"), UGloamGameInstance::HeroOf(this) ? UGloamGameInstance::HeroOf(this)->Data().MooringVisits : 0,
		(FPlatformTime::Seconds() - BuildBegan) * 1000.0);
}

FText AGloamGameMode::NextFolkLine(EGloamFolk Who)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || Who >= EGloamFolk::Count) { return FText::GetEmpty(); }
	UGloamErrands* Errands = UGloamErrands::Get(this);
	const FText Since = Errands ? Errands->LineFor(Who) : FText::GetEmpty();
	if (!Since.IsEmpty()) { return Since; }
	if (!FolkMemory.IsValid()) { FolkMemory = MakeShared<FGloamFolkMemory>(); }
	const int32 BossFloor = GloamOmens::NextBossFloor(Hero->Data().CurrentFloor);
	const GloamFolkLines::FMood Mood{ Hero->Data(), GloamOmens::BossOf(Hero->Data(), BossFloor), BossFloor };
	return GloamFolkLines::Next(Who, Mood, *FolkMemory);
}

// The loose things, once the walls stand: one after another and always in this order, because they throw the same dice.
bool AGloamGameMode::DressFloor(double Seconds)
{
	const double Until = FPlatformTime::Seconds() + Seconds;
	if (DressNext == 0 && FGloamExtrasHand::DressSide(*this)) { return true; }
	for (;;)
	{
		const int32 Step = DressNext++;
		if (Step == 0) { DressWays(); }
		else if (Step <= HelperSteps) { SpawnHelper(Step - 1); }
		else if (!DressMore(Step - HelperSteps - 1)) { return true; }
		if (FPlatformTime::Seconds() >= Until) { return false; }
	}
}

void AGloamGameMode::DressWays()
{
	const GloamArrival::FStep Timed("dress: ways down");
	const float Light = GloamOmens::RoomLight(Info) * (Info.Event == EGloamEvent::Lampfail ? GloamGameModeLocal::LampfailLight : 1.f);
	if (Builder && Light < 1.f) { Builder->SetRoomLight(UGloamHomeBelow::RoomLight(this, FMath::Max(Light, 0.3f))); }

	if (AGloamUsable* Way = PlaceUsable(EGloamUsable::Hatch, Info.CellToWorld(Info.Exit)))
	{
		Way->OnUsed.BindUObject(this, &AGloamGameMode::OnHatchUsed);
		Way->SetReady(false);
		Hatch = Way;
	}
	if (!Info.bBossFloor) { OpenHatch(true); }
	if (Layout.ShrineCell.X >= 0)
	{
		if (AGloamUsable* Shrine = PlaceUsable(EGloamUsable::Shrine, Info.CellToWorld(Layout.ShrineCell)))
		{
			Shrine->OnUsed.BindUObject(this, &AGloamGameMode::OnShrineUsed);
			Shrine->SetLight(FLinearColor(0.35f, 0.85f, 1.f), 32.f, 800.f);
		}
	}
}

bool AGloamGameMode::DressMore(int32 Step)
{
	if (Step == 0)
	{
		const GloamArrival::FStep Timed("dress: levels and chests");
		AGloamLevelsKeeper::Arrive(this);
		if (!FGloamFloorHand::PlacesChests(*this)) { for (const FIntPoint& Cell : Layout.ChestCells) { PlaceChest(Info.CellToWorld(Cell), 2, GloamHatches::LeastIn(Info, Layout, Cell)); } }
		return true;
	}
	if (Step == 1)
	{
		const GloamArrival::FStep Timed("dress: state, past and hatches");
		GloamState::Arrive(*this);                          // these three go with the floor by themselves
		AGloamPastsBelow::Arrive(*this);
		AGloamHatchesBelow::Arrive(*this);
		return true;
	}
	if (Step == 2)
	{
		const GloamArrival::FStep Timed("dress: event");
		Event = NewObject<UGloamFloorEvent>(this);
		Event->Begin(this, Info.Event, Layout);
		if (Info.Event == EGloamEvent::TraderBarge) { RollOffers(GloamConst::TraderStock); }
		return true;
	}
	if (Step == 3)
	{
		const GloamArrival::FStep Timed("dress: doors and side rooms");
		FGloamExtrasHand::Dress(*this);
		AGloamTradePlaces::Arrive(*this);
		AGloamTracks::Arrive(*this);
		AGloamListening::Arrive(*this);
		return true;
	}
	if (GloamFloorParts::DressOne(*this, Step - 4)) { return true; }
	if (Bounds && Builder) { Bounds->SetFloorBox(Builder->GetFloorBox()); }
	UE_LOG(LogGloam, Log, TEXT("Floor %d: seed %d, biome %d, style %d, event %d, %d x %d cells, %d rooms, %d secrets, %d things to break, %d tries, built in %.0f ms"),
		Info.Floor, Info.Seed, GloamIndex(Info.Biome), GloamIndex(Info.Style), GloamIndex(Info.Event), Info.Width, Info.Height, Layout.Rooms.Num(),
		Layout.Secrets.Num(), Breakables ? Breakables->NumLeft() : 0, Layout.Tries, (FPlatformTime::Seconds() - BuildBegan) * 1000.0);
	return false;
}

void AGloamGameMode::SpawnHelpers() { for (int32 Step = 0; Step < HelperSteps; ++Step) { SpawnHelper(Step); } }

void AGloamGameMode::SpawnHelper(int32 Step)
{
	static const ANSICHAR* const Names[] = { "dress: helpers", "dress: set pieces", "dress: region rooms", "dress: room pieces", "dress: great sight", "dress: ground of rooms",
		"dress: things to break", "dress: hazards", "dress: critters", "dress: plants" };
	static_assert(UE_ARRAY_COUNT(Names) == HelperSteps, "a name for each step");
	if (Step < 0 || Step >= HelperSteps) { return; }
	const GloamArrival::FStep Timed(Names[Step]);
	UWorld* World = GetWorld();
	if (Step == 0)
	{
		Breakables = World->SpawnActor<AGloamBreakables>();
		Hazards = World->SpawnActor<AGloamHazards>();
		Critters = World->SpawnActor<AGloamCritters>();
		SetPieces = World->SpawnActor<AGloamSetPieces>();
	}
	if (!Builder) { return; }
	if (Step == 1 && SetPieces)
	{
		TArray<FGloamWork> Works = UGloamDailyDive::Works(*this, Builder->SetWorks());
		Works = UGloamHomeBelow::Works(*this, Works);
		GloamState::AddWorks(Layout, Info, Works);
		SetPieces->Fill(this, Works);
	}
	if (Step == 2) { AGloamRegionRooms::Arrive(this, Builder->GetSetPlan()); }
	if (Step == 3) { AGloamRoomPieces::Arrive(this, Builder->GetPieceWorks()); }
	if (Step == 4) { AGloamGreatSight::Arrive(this, Builder->GetSight()); }
	if (Step == 5)
	{
		TArray<GloamRecipes::FPatch> Patches;
		GloamRecipes::LayGround(Layout, Info, Recipes, Patches);
		AGloamRoomGround::Arrive(this, Patches);
	}
	if (Step == 6 && Breakables) { Breakables->Fill(this, &Flow, UGloamDailyDive::Breaks(*this, Builder->BreakSpots()), Info.Biome); }
	if (Step == 7 && Hazards && !UGloamDailyDive::Has(this, EGloamTwist::NoHazards))
	{
		TArray<FVector> Spots;
		for (const FIntPoint& Cell : Layout.HazardCells) { Spots.Add(Info.CellToWorld(Cell)); }
		Hazards->Fill(this, Flow, Spots, Info.Biome);
	}
	if (Step == 8 && Critters) { Critters->Fill(this, *Builder); }
	if (Step == 9) { AGloamPlants::Grow(*this); }
}

EGloamEvent AGloamGameMode::RollEvent(int32 Floor)
{
	// The number of the floor says it, with the bench, the errands and the road. A forced one changes nothing else.
	EGloamEvent Result = GloamForecast::EventOf(Info.Seed, FloorAsk, &Layout);
	if (ForcedEvent != EGloamEvent::None && Floor % GloamConst::BossEvery != 0 && Layout.EventCell.X >= 0) { Result = ForcedEvent; }
	if (Result == EGloamEvent::SunkenVault && !Layout.Vault.IsValid()) { Result = EGloamEvent::SealedCabinet; }
	ForcedEvent = EGloamEvent::None;
	return Result;
}

bool AGloamGameMode::ArePathsReady() const
{
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav || Nav->IsNavigationBuildInProgress()) { return false; }
	const ANavigationData* Data = Nav->GetDefaultNavDataInstance();
	if (!Data) { return false; }
	const FVector Reach(150.0, 150.0, 120.0);
	FNavLocation Found;
	// The boss floor's exit may be covered by nothing else, so both ends are plain floor.
	return Nav->ProjectPointToNavigation(Info.CellToWorld(Info.Start), Found, Reach, Data)
		&& Nav->ProjectPointToNavigation(Info.CellToWorld(Info.Exit), Found, Reach, Data);
}

void AGloamGameMode::SpawnWizard()
{
	const AGloamWizard* Model = GetDefault<AGloamWizard>();
	const float Tall = Model->GetCapsuleComponent() ? Model->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 92.f;
	const FVector At = Info.CellToWorld(Info.Start) + FVector(0.0, 0.0, Tall + 2.0);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamWizard* Wizard = GetWorld()->SpawnActor<AGloamWizard>(AGloamWizard::StaticClass(), At, FRotator(0.f, GloamConst::CameraYaw, 0.f), Params);
	if (!Wizard) { UE_LOG(LogGloam, Error, TEXT("The wizard could not be spawned")); return; }
	if (APlayerController* Player = GetWorld()->GetFirstPlayerController()) { Player->Possess(Wizard); }
	Wizard->Restore();
}

void AGloamGameMode::FinishLoad()
{
	if (!AGloamWizard::Find(this)) { SpawnWizard(); }
	if (AGloamWizard* There = AGloamWizard::Find(this))
	{
		There->SetCanBeDamaged(true);
		There->Restore();
		There->SetInputEnabled(true);                       // only here: whoever has fallen gets up in this moment, and it has to be seen
	}
	Phase = ELoad::Idle;
	bReady = true;
	HeroCell = Info.Start;
	Flow.FlowFrom(HeroCell);
	Reveal(HeroCell);
	FlowClock = RescueClock = 0.f;
	DiveClock = 0.f;

	if (Info.bBossFloor && !Boss.IsValid())
	{
		// Fine where he had fallen before the floor was left.
		if (!FGloamFloorHand::QueuesFoes(*this)) { UE_LOG(LogGloam, Error, TEXT("Floor %d has no boss, so the hatch stays open"), Info.Floor); }
		OpenHatch(true);
	}
	const bool bHome = Info.IsMooring();
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->SetAmbience(Info.Floor, false);
		Fx->SetHome(bHome);
		if (!bHome) { Fx->SetWeather(Info.Biome, false); Fx->SetSoundscape(Info.Biome, false, 0.f); }
	}
	MoodClock = 0.f;
	LastDodge = 0.f;
	if (const AGloamWizard* Wizard = AGloamWizard::Find(this)) { TonicsSeen = Wizard->GetTonics(); }
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this))
	{
		Hero->OnContractDone.RemoveAll(this);
		Hero->OnContractDone.AddUObject(this, &AGloamGameMode::ContractDone);
		if (!bHome) { Hero->CountContract(EGloamContract::ReachFloorInTide, Info.Floor); }
	}
	if (UGloamUi* Ui = UGloamUi::Get(this))
	{
		Ui->SetLoading(false);
		Ui->ShowHud(true);
		if (Info.bPractice) { Ui->Banner(LOCTEXT("PracticeTitle", "The Practice Raft"), LOCTEXT("PracticeUnder", "Your hero is lent. All will be as it was")); }
		else if (bHome) { Ui->Banner(LOCTEXT("MooringTitle", "The Mooring"), GloamGameModeLocal::StyleLine(Info.Style)); }
		else
		{
			FText Under = Info.Event == EGloamEvent::Lampfail ? LOCTEXT("LampfailUnder", "Lampfail: the lights are failing") : GloamGameModeLocal::StyleLine(Info.Style);
			// Two shapes, or one of the six of round five, have a line of their own.
			const FText Kind = Layout.Notes.IsPair() || GloamShapes5::IsNew(Layout.Notes.First) ? GloamShapes5::LineOf(Layout.Notes) : GloamRegions::ShapeLine(Layout.Shape);
			if (Info.Event != EGloamEvent::Lampfail && !Kind.IsEmpty()) { Under = Kind; }
			if (Info.Omens.Num() == 1) { Under = FText::Format(LOCTEXT("OneOmen", "Tide {0}: {1}"), Info.Tide, GloamRules::OmenName(Info.Omens[0])); }
			else if (Info.Omens.Num() > 1) { Under = FText::Format(LOCTEXT("TwoOmens", "Tide {0}: {1} and {2}"), Info.Tide, GloamRules::OmenName(Info.Omens[0]), GloamRules::OmenName(Info.Omens[1])); }
			else if (Info.Tide > 0) { Under = FText::Format(LOCTEXT("TideUnder", "{0}. Tide {1}"), Under, Info.Tide); }
			Under = GloamRoads::BannerLine(Info, Under);
			// The road takes the place of the line about the shape, so a new shape is named before it.
			const FText Shape = Info.Road != EGloamRoad::None && Info.Event != EGloamEvent::Lampfail ? Kind : FText::GetEmpty();
			if (!Shape.IsEmpty()) { Under = FText::Format(LOCTEXT("ShapeAndRoad", "{0}. {1}"), Shape, Under); }
			// The name of the floor tells its past; the region and its state stand below it.
			const FText Past = GloamPasts::FloorName(Info.Way.Past, Info.Seed);
			const FText Place = GloamConditions::Place(Info.Biome, Info.Way.Condition);
			if (const GloamConditions::FRow* State = GloamConditions::Find(Info.Way.Condition); State && Info.Omens.Num() == 0 && Info.Event != EGloamEvent::Lampfail) { Under = State->Under; }
			if (!Past.IsEmpty()) { Under = FText::Format(LOCTEXT("PlaceUnder", "{0}. {1}"), Place, Under); }
			Ui->Banner(FText::Format(LOCTEXT("FloorTitle", "Floor {0}: {1}"), Info.Floor, Past.IsEmpty() ? AGloamGreatSight::FloorName(this, Place) : Past), Under);
		}
	}
	if (UGloamFx* Fx = Info.Omens.Num() > 0 ? UGloamFx::Get(this) : nullptr) { Fx->Cue(EGloamCue::OmenToll, Info.CellToWorld(Info.Start)); }
	const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();
	UE_LOG(LogGloam, Log, TEXT("Floor %d ready: %d foes, %.0f MB used"), Info.Floor, Foes.Num(), Memory.UsedPhysical / (1024.0 * 1024.0));
	const bool bGate = Info.bBossFloor && Layout.GateInside.X >= 0;
	const FVector GateAt = bGate ? (Info.CellToWorld(Layout.GateInside) + Info.CellToWorld(Layout.GateOutside)) * 0.5 : FVector::ZeroVector;
	GloamShots::Arrived(this, Info, bGate ? &GateAt : nullptr);
	FGloamFloorHand::Settles(*this);
	GloamRoads::Arrived(*this);
	if (UGloamCrossings* Choices = UGloamCrossings::Get(this)) { Choices->Arrived(*this); }
	GloamFloorParts::Ready(*this);
	OnFloorReady.Broadcast();
	GloamTell::Arrived(this, Info);
	GloamFirsts::IsHere(this, EGloamFirst::Tide);         // asks the disk for the other heroes now, under the cover, and not in a fight
	FGloamFloorHand::Opened(*this);
}

// ---------------------------------------------------------------- Every frame

void AGloamGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bNeedsScreen)
	{
		// The first local player may arrive after BeginPlay.
		if (UGloamUi::Get(this) || ++ScreenTicks > 120) { OpenFirstScreen(); }
		return;
	}
	if (Phase != ELoad::Idle) { TickLoad(); return; }
	if (!bReady) { GloamTitleScene::Tick(*this, DeltaTime); }
	if (bReady && !GetWorld()->IsPaused()) { TickPlay(DeltaTime); }
}

void AGloamGameMode::TickPlay(float DeltaTime)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Hero || !Wizard) { return; }

	if (bHeroDown)
	{
		if (DeathClock > 0.f && GloamFlow4::FallSkipped(this, GloamGameModeLocal::DeathPause - DeathClock)) { DeathClock = UE_SMALL_NUMBER; }
		if (DeathClock > 0.f && (DeathClock -= DeltaTime) <= 0.f)
		{
			if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->OpenScreen(EGloamScreen::Death); }
		}
		return;
	}

	Hero->AddPlayTime(DeltaTime);
	SpawnComing(false);
	GloamFloorParts::Tick(*this, DeltaTime);
	GloamTeach::Tick(*this, DeltaTime);
	const FIntPoint Cell = Info.WorldToCell(Wizard->GetActorLocation());
	FlowClock += DeltaTime;
	if (Cell != HeroCell && Info.IsOpen(Cell) && FlowClock >= 0.1f)
	{
		HeroCell = Cell;
		FlowClock = 0.f;
		Flow.FlowFrom(HeroCell);
		Reveal(HeroCell);
	}

	if (Info.IsMooring())
	{
		RescueClock += DeltaTime;
		if (RescueClock >= 0.5f) { RescueClock = 0.f; RescueFallen(); }
		return;
	}
	if (const UGloamSpellCaster* Caster = Wizard->GetCaster())
	{
		const EGloamSpell Now = Caster->CastingNow() != EGloamSpell::None ? Caster->CastingNow() : Caster->HeldSkill();
		if (Now != EGloamSpell::None) { LastSkill = Now; }
	}
	if (Event)
	{
		const GloamArrival::FStep Timed("the event of the floor");
		Event->Tick(DeltaTime);
	}
	TickOmens(DeltaTime, Wizard);
	TickShrine(DeltaTime, Wizard);
	TickBounty(DeltaTime, Wizard);
	TickMood(DeltaTime, Wizard);
	if (Info.bBossFloor) { TickBoss(Wizard); }

	RescueClock += DeltaTime;
	if (RescueClock >= 0.5f)
	{
		RescueClock = 0.f;
		RescueFallen();
	}

	if (DivesLeft > 0 && (DiveClock += DeltaTime) >= 1.5f)
	{
		--DivesLeft;
		UE_LOG(LogGloam, Log, TEXT("GloamDive: %d to go"), DivesLeft);
		Descend();
	}
}

void AGloamGameMode::Reveal(const FIntPoint& Cell)
{
	constexpr int32 SeesFar = 3;
	for (int32 DY = -SeesFar; DY <= SeesFar; ++DY)
	{
		for (int32 DX = -SeesFar; DX <= SeesFar; ++DX)
		{
			const FIntPoint There = Cell + FIntPoint(DX, DY);
			if (DX * DX + DY * DY > SeesFar * SeesFar + 1 || !Info.InGrid(There)) { continue; }
			// A shut room must not show on the map.
			bool bShut = false;
			for (const FGloamNook& Secret : Layout.Secrets) { bShut = bShut || (!Info.IsOpen(There) && Secret.Holds(There)); }
			if (!bShut) { Info.Seen[Info.ToIndex(There)] = true; }
		}
	}
}

void AGloamGameMode::RescueFallen()
{
	auto Lift = [this](AGloamCreature* Body)
	{
		if (!Body || !Body->IsUp() || Body->GetActorLocation().Z > -150.0) { return; }
		FVector Spot = Info.CellToWorld(Info.Start);
		Flow.FindFreeNear(Body->GetActorLocation(), 50.f, Spot);
		const float Tall = Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		Body->GetCharacterMovement()->StopMovementImmediately();
		Body->TeleportTo(FVector(Spot.X, Spot.Y, Tall + 5.0), Body->GetActorRotation(), false, true);
		UE_LOG(LogGloam, Warning, TEXT("%s fell out of the floor and was put back"), *Body->GetName());
	};
	Lift(AGloamWizard::Find(this));
	for (const TWeakObjectPtr<AGloamFoe>& Foe : Foes) { Lift(Foe.Get()); }

	Foes.RemoveAll([](const TWeakObjectPtr<AGloamFoe>& Foe) { return !Foe.IsValid(); });
	Usables.RemoveAll([](const TWeakObjectPtr<AGloamUsable>& Thing) { return !Thing.IsValid(); });
}

// ---------------------------------------------------------------- Floor facts

FText AGloamGameMode::GetObjective() const
{
	if (!bReady) { return FText(); }
	if (const FText Fish = GloamFishing::Line(this); !Fish.IsEmpty()) { return Fish; }          // at the harbour too, where no part is asked
	if (Info.bPractice) { return LOCTEXT("ObjectivePractice", "Nothing is won or lost here. The boat goes home when you are done"); }
	if (Info.IsMooring()) { return LOCTEXT("ObjectiveMooring", "The bell goes down when you are ready"); }
	if (const FText Side = FGloamExtrasHand::Line(this); !Side.IsEmpty()) { return Side; }
	if (const FText Part = GloamFloorParts::Line(*this); !Part.IsEmpty()) { return Part; }
	if (Info.bBossFloor && !bHatchOpen)
	{
		const AGloamFoe* Awake = GetBoss();
		return Awake ? FText::Format(LOCTEXT("ObjectiveBoss", "Bring down {0}"), Awake->GetFoeName()) : LOCTEXT("ObjectiveArena", "Go on to the round room");
	}
	if (Event)
	{
		const FText Line = Event->GetObjective();
		if (!Line.IsEmpty()) { return Line; }
	}
	const int32 At = Info.ToIndex(Info.Exit);
	const bool bFound = Info.Seen.IsValidIndex(At) && Info.Seen[At];
	return bFound ? LOCTEXT("ObjectiveDown", "Descend by the hatch") : LOCTEXT("ObjectiveFind", "Find the hatch");
}

float AGloamGameMode::GetObjectiveProgress() const
{
	if (bReady && FGloamExtrasHand::IsInside(this)) { return FGloamExtrasHand::Bar(this); }
	if (const float Part = bReady ? GloamFloorParts::Bar(*this) : -1.f; Part >= 0.f) { return Part; }
	return bReady && Event ? Event->GetProgress() : -1.f;
}

AGloamFoe* AGloamGameMode::GetBoss() const
{
	AGloamFoe* Found = Boss.Get();
	return Found && Found->IsUp() && Found->IsAwake() ? Found : nullptr;
}

bool AGloamGameMode::GetBeastPlace(FVector& OutAt) const
{
	const AGloamFoe* Marked = Beast.Get();
	if (!bReady || Bounty.Kind != EGloamBounty::BeastHunt || Bounty.bDone || Bounty.bFailed || !Marked || !Marked->IsUp()) { return false; }
	OutAt = Marked->GetActorLocation();
	return true;
}

void AGloamGameMode::GetMarks(TArray<FVector>& OutAt) const
{
	OutAt.Reset();
	if (bReady && Event) { Event->GetMarks(OutAt); }
	if (bReady) { AGloamRegionRooms::AddMarks(this, OutAt); }
	if (bReady) { AGloamRoomPieces::AddMarks(this, OutAt); AGloamGreatSight::AddMarks(this, OutAt); }
	if (bReady) { FGloamExtrasHand::AddMarks(this, OutAt); GloamFloorParts::AddMarks(*this, OutAt); }
	if (const AGloamTradePlaces* Trades = AGloamTradePlaces::Find(this)) { Trades->AddMarks(this, OutAt); }
	if (const AGloamTracks* Tracks = AGloamTracks::Find(this)) { Tracks->AddMarks(OutAt); }
	if (const UGloamErrands* Errands = UGloamErrands::Get(this)) { Errands->AddMarks(OutAt); }
	if (const UGloamCrossings* Choices = UGloamCrossings::Get(this)) { Choices->AddMarks(OutAt); }
	GloamLifeWorld::AddMarks(*this, OutAt);
	if (bReady) { UGloamHomeBelow::AddMarks(this, OutAt); }
	if (bReady) { UGloamDailyDive::AddMarks(this, OutAt); }
}

bool AGloamGameMode::IsWalkable(const FVector& At) const { return Flow.IsFree(At); }

FVector AGloamGameMode::ClampToFloor(const FVector& From, const FVector& To) const
{
	return Flow.IsLoaded() ? Flow.Clamp(From, To) : From;
}

FVector AGloamGameMode::FlowToHero(const FVector& From) const
{
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	return Wizard ? Flow.Direction(From, Wizard->GetActorLocation()) : FVector::ZeroVector;
}

// ---------------------------------------------------------------- Foes

float AGloamGameMode::GetWakeScale() const { return WakeScale * UGloamHomeBelow::WakeShare(this) * GloamLifeWorld::WakeShare(this) * UGloamTradeHands::WakeShare(this); }

float AGloamGameMode::FoeHealthShare() const
{
	return GloamOmens::FoeHealth(Info) * (Info.Event == EGloamEvent::Lampfail ? GloamGameModeLocal::LampfailFoes : 1.f) * GloamCompanions::FoeHealthShare(this);
}

float AGloamGameMode::FoeDamageShare() const
{
	return GloamOmens::FoeDamage(Info) * (Info.Event == EGloamEvent::Lampfail ? GloamGameModeLocal::LampfailFoes : 1.f);
}

float AGloamGameMode::FoeSpeedShare() const { return GloamOmens::FoeSpeed(Info); }

AGloamFoe* AGloamGameMode::SpawnFoe(const FGloamFoeSpawn& Wanted) { return SpawnAs(Wanted, nullptr); }

AGloamFoe* AGloamGameMode::SpawnAs(const FGloamFoeSpawn& Wanted, TSubclassOf<AGloamFoe> Type)
{
	if (Info.Floor <= 0 || (Info.IsMooring() && !Info.bPractice) || (!bReady && Phase != ELoad::Foes)) { return nullptr; }
	const GloamArrival::FStep Timed("a foe is made");
	const FGloamFoeInfo& Row = GloamRules::Foe(Wanted.Kind);
	if (Foes.Num() >= GloamGameModeLocal::MostStanding && !Row.bBoss)
	{
		Foes.RemoveAll([](const TWeakObjectPtr<AGloamFoe>& Foe) { return !Foe.IsValid() || !Foe->IsUp(); });
		if (Foes.Num() >= GloamGameModeLocal::MostStanding) { return nullptr; }
	}

	FGloamFoeSpawn Spawn = Wanted;
	if (Spawn.Floor < 1) { Spawn.Floor = Info.Floor; }
	NumberFoe(Spawn);
	Spawn.HealthScale *= FoeHealthShare();
	Spawn.DamageScale *= FoeDamageShare();
	const float Growth = Spawn.Traits.Num() > 0 && !Row.bBoss ? 1.2f : 1.f;
	FVector Spot = Spawn.Location;
	if (!Row.bBoss) { Flow.FindFreeNear(Spawn.Location, Row.CapsuleRadius * Growth + 8.f, Spot); }
	Spot.Z = 0.0;
	Spawn.Location = Spot;

	float Yaw = Cup.Looks().FRandRange(0.f, 360.f);
	if (const AGloamWizard* Wizard = AGloamWizard::Find(this)) { Yaw = (Wizard->GetActorLocation() - Spot).Rotation().Yaw; }
	const FTransform Place(FRotator(0.f, Yaw, 0.f), Spot + FVector(0.0, 0.0, Row.CapsuleHalfHeight * Growth + 3.0));
	if (!Type) { Type = AGloamFoe::ClassFor(Spawn.Kind); }
	if (!Type) { UE_LOG(LogGloam, Error, TEXT("No class for foe kind %d"), GloamIndex(Spawn.Kind)); return nullptr; }
	AGloamFoe* Foe = GetWorld()->SpawnActorDeferred<AGloamFoe>(Type, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Foe) { return nullptr; }
	Foe->Setup(Spawn);
	Foe->OnFallen.AddUObject(this, &AGloamGameMode::HandleFoeFallen);
	Foe->FinishSpawning(Place);
	Foes.Add(Foe);
	if (UGloamPacks* Packs = Spawn.Pack > 0 ? UGloamPacks::Get(this) : nullptr) { Packs->Join(*Foe); }
	UGloamWild::Join(*Foe);
	UGloamPowers::Join(*Foe);
	if (Foe->IsElite() && Info.HasOmen(EGloamOmen::LongNight)) { Foe->ShowGlow(FLinearColor(1.f, 0.72f, 0.35f), 0.9f); }     // in the dark they are what one sees
	return Foe;
}

bool GloamRoomPlan::IsSupport(EGloamFoeKind Kind)
{
	using K = EGloamFoeKind;
	using namespace GloamOuterFoes;
	if (!IsSeaFoe(Kind))
	{
		return Kind == K::ChimeTender || Kind == K::TideCantor || Kind == K::WickPriest || Kind == K::PearlDigger
			|| Kind == K::GiltDecoy || Kind == K::RimeAcolyte || Kind == K::ChoirMask;
	}
	const int32 First = BaleenFlight + 2 * (GloamIndex(Kind) - GloamIndex(K::BonePilot));
	return RallyCooldown(*Pattern(First)) > 0.f || RallyCooldown(*Pattern(First + 1)) > 0.f;
}

// Limit large knockback charges to a pair. Small darting fish and insects
// with a light sting can still gather in a shoal.
bool GloamRoomPlan::IsHeavy(EGloamFoeKind Kind)
{
	using K = EGloamFoeKind;
	using namespace GloamOuterFoes;
	if (!IsSeaFoe(Kind))
	{
		return Kind == K::StarOwl || Kind == K::RustBoar || Kind == K::ShieldBailiff || Kind == K::BombRunner
			|| Kind == K::Shutterback || Kind == K::BoneLancer || Kind == K::VineSaw
			|| Kind == K::DepthCharge || Kind == K::PearlGuard;
	}
	const int32 First = BaleenFlight + 2 * (GloamIndex(Kind) - GloamIndex(K::BonePilot));
	for (int32 Attack = First; Attack < First + 2; ++Attack)
	{
		const FPattern& Form = *Pattern(Attack);
		if ((Form.Shape == EMark::Rush || Form.Shape == EMark::Jump) && Form.Push >= 250.f) { return true; }
	}
	return false;
}

namespace GloamGameModeLocal
{
	// Keep the rolled position when it has space. A second monster landing on
	// top of an earlier one obscures both silhouettes, particularly a small
	// healer behind a shield. Try the other corners of the same group without
	// spending another random number or stepping into a different room.
	void SpaceMember(const FGloamFloorInfo& Info, const TArray<FIntPoint>& Near, TArray<FGloamFoeSpawn>& Waiting)
	{
		FGloamFoeSpawn& Newcomer = Waiting.Last();
		const auto Radius = [](const FGloamFoeSpawn& One)
		{
			return GloamRules::Foe(One.Kind).CapsuleRadius * (One.Traits.IsEmpty() ? 1.f : 1.2f);
		};
		const float Own = Radius(Newcomer);
		const auto Clear = [&](const FVector& Candidate, float Space)
		{
			for (int32 Index = Waiting.Num() - 2; Index >= 0; --Index)
			{
				const FGloamFoeSpawn& Other = Waiting[Index];
				const double Dist = FVector::DistSquared2D(Candidate, Other.Location);
				if (Dist < 260. * 260. && Dist < FMath::Square(Own + Radius(Other) + Space)) { return false; }
			}
			return true;
		};
		if (Clear(Newcomer.Location, 48.f)) { return; }
		const FIntPoint Original = Info.WorldToCell(Newcomer.Location);
		const int32 First = FMath::Max(0, Near.IndexOfByKey(Original));
		const float Shift = FMath::Min(112.f, 0.5f * GloamConst::CellSize - Own - 10.f);
		// Prefer a clear silhouette. In a crowded corner, protect at
		// least the physical footprint before asking the navmesh to fit it.
		for (const float Space : { 48.f, 4.f })
		{
			for (int32 Slot = 0; Slot < 5; ++Slot)
			{
				const FVector Offset = Slot == 0 ? FVector::ZeroVector :
					FVector(((Slot - 1) & 1) ? Shift : -Shift, ((Slot - 1) & 2) ? Shift : -Shift, 0.f);
				for (int32 K = 0; K < Near.Num(); ++K)
				{
					const FVector Candidate = Info.CellToWorld(Near[(First + K) % Near.Num()]) + Offset;
					if (Clear(Candidate, Space)) { Newcomer.Location = Candidate; return; }
				}
			}
		}
	}

	enum class ERoomKin : uint8 { Any, Old, New, Animal };

	template<typename EKin>
	bool PickKind(const FGloamFloorInfo& Info, FRandomStream& Rng, int32 Floor, float MaxCost, bool bAllowSupport, EKin Kin, EGloamFoeKind& Out)
	{
		const FGloamBiomeMask Here = FGloamBiomeMask::Bit(Info.Biome);
		auto Allowed = [Floor, MaxCost, bAllowSupport, Kin, Here](EGloamFoeKind Kind)
		{
			const FGloamFoeInfo& Row = GloamRules::Foe(Kind);
			if (!GloamGameModeLocal::IsPlain(Kind) || Row.MinFloor > Floor || Row.PackCost > MaxCost || (Row.BiomeMask & Here) == 0) { return false; }
			if (!bAllowSupport && GloamRoomPlan::IsSupport(Kind)) { return false; }
			switch (Kin)
			{
			case EKin::Old:    return GloamGameModeLocal::IsOld(Kind);
			case EKin::New:    return !GloamGameModeLocal::IsOld(Kind);
			case EKin::Animal: return Row.bAnimal;
			default:           return true;
			}
		};
		float Sum = 0.f;
		for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
		{
			const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(Index);
			if (Allowed(Kind)) { Sum += GloamRules::Foe(Kind).SpawnWeight * GloamOmens::FoeTaste(Info.Seed, Kind) * GloamHatches::FoeTaste(Info, Kind) * GloamSky::FoeTaste(Info, Kind); Out = Kind; }
		}
		if (Sum <= 0.f) { return false; }
		float Roll = Rng.FRand() * Sum;
		for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
		{
			const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(Index);
			if (!Allowed(Kind)) { continue; }
			Roll -= GloamRules::Foe(Kind).SpawnWeight * GloamOmens::FoeTaste(Info.Seed, Kind) * GloamHatches::FoeTaste(Info, Kind) * GloamSky::FoeTaste(Info, Kind);
			if (Roll <= 0.f) { Out = Kind; break; }
		}
		return true;
	}

	TArray<EGloamTrait> RollTraits(FRandomStream& Rng, int32 Count, bool bForBoss)
	{
		TArray<EGloamTrait> All;
		for (int32 Index = 0; Index < GloamCount<EGloamTrait>(); ++Index)
		{
			const EGloamTrait Trait = static_cast<EGloamTrait>(Index);
			// A boss does not split, hide, hang on a chain or go off like a barrel.
			if (!bForBoss || UGloamTraits::MaySuitBoss(Trait)) { All.Add(Trait); }
		}
		TArray<EGloamTrait> Out;
		while (Out.Num() < Count && All.Num() > 0)
		{
			const int32 Index = Rng.RandRange(0, All.Num() - 1);
			Out.Add(All[Index]);
			All.RemoveAt(Index);
		}
		return Out;
	}

	int32 QueueChampions(const FGloamFloorInfo& Info, TArray<FGloamFoeSpawn>& Waiting, FRandomStream& Rng, const TArray<FIntPoint>& Home)
	{
		FGloamFoeSpawn One;
		One.Floor = Info.Floor;
		if (Home.Num() == 0 || !PickKind(Info, Rng, Info.Floor, 1.7f, false, ERoomKin::Any, One.Kind)) { return 0; }
		// The same gifts for all three, so that the fight is one riddle and not three. Twins of three would be nine.
		const int32 Count = FMath::Max(1, GloamRules::EliteTraitCount(Info.Floor)) + GloamOmens::MoreTraits(Info);
		One.Traits = RollTraits(Rng, Count + 1, false);
		One.Traits.Remove(EGloamTrait::Twinned);
		if (One.Traits.Num() > Count) { One.Traits.SetNum(Count); }
		One.HealthScale = 0.8f;
		const FVector Middle = Info.CellToWorld(Home[Rng.RandRange(0, Home.Num() - 1)]);
		for (int32 Index = 0; Index < 3; ++Index)
		{
			One.Location = Middle + FRotator(0.0, 120.0 * Index + 30.0, 0.0).Vector() * 130.0;
			if (!Info.IsOpen(Info.WorldToCell(One.Location))) { One.Location = Middle; }
			Waiting.Add(One);
		}
		return 3;
	}
}

EGloamFoeKind AGloamGameMode::PickBoss(int32 Floor)
{
	if (ForcedBoss != EGloamFoeKind::Count) { return ForcedBoss; }
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	return Hero ? GloamOmens::BossOf(Hero->Data(), Floor) : GloamOmens::BossOf(Floor, 0);
}

bool AGloamGameMode::PickKind(FRandomStream& Rng, int32 Floor, float MaxCost, bool bAllowSupport, EKin Kin, EGloamFoeKind& Out) const
{
	return GloamGameModeLocal::PickKind(Info, Rng, Floor, MaxCost, bAllowSupport, Kin, Out);
}

TArray<EGloamTrait> AGloamGameMode::RollTraits(FRandomStream& Rng, int32 Count, bool bForBoss) const
{
	return GloamGameModeLocal::RollTraits(Rng, Count, bForBoss);
}

int32 AGloamGameMode::QueueChampions(FRandomStream& Rng, const TArray<FIntPoint>& Home)
{
	return GloamGameModeLocal::QueueChampions(Info, Waiting, Rng, Home);
}

void AGloamGameMode::QueueFoes()
{
	if (FGloamExtrasHand::QueueSide(*this)) { return; }
	GloamRoomPlan::Queue(Info, Layout, Waiting,
		[this](int32 Room) { return FGloamExtrasHand::IsQuiet(*this, Room); },
		[this](float FullBudget, float& Budget, GloamRoomPlan::FHomes& Homes)
		{
			Budget -= UGloamPacks::Plan(Info, Homes, Waiting);      // trial: groups with a leader; 0 and no change while Gloam.Trial.Packs is off
			UGloamPowers::Begin(*this);
			Budget -= UGloamPowers::Plan(*this, FullBudget, Homes, Waiting);      // two powers at war: they choose their rooms first
			Budget -= UGloamWild::Plan(*this, FullBudget, Homes, Waiting);        // animals that live here, with dice of their own
		});
	// Border substitutions belong to the live floor and access its active plan.
	if (!Info.bBossFloor && !Waiting.IsEmpty()) { GloamBorders::LendFoes(Layout, Info, Waiting); }
}

void GloamRoomPlan::Queue(const FGloamFloorInfo& Info, const FGloamLayout& Layout, TArray<FGloamFoeSpawn>& Waiting,
	TFunctionRef<bool(int32)> Quiet, TFunctionRef<void(float, float&, FHomes&)> Reserve, TArray<int32>* PackStarts)
{
	using namespace GloamGameModeLocal;
	if (PackStarts) { PackStarts->Reset(); }
	Waiting.Empty();
	if (Info.Below.Journey == EGloamJourney::Barge) { return; }         // they climb on board while it rides: World/GloamBarge
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0xF0u)));
	const int32 Floor = Info.Floor;

	if (Info.bBossFloor)
	{
		FGloamFoeSpawn& Spawn = Waiting.AddDefaulted_GetRef();
		Spawn.Kind = Info.BossKind;
		Spawn.Floor = Floor;
		Spawn.Traits = RollTraits(Rng, Floor >= 35 ? 2 : (Floor >= 15 ? 1 : 0), true);
		Spawn.Location = Info.CellToWorld(Layout.BossCell);
		return;
	}

	// Cells far enough from the start, room by room.
	const FVector Start = Info.CellToWorld(Info.Start);
	TArray<TArray<FIntPoint>> Homes;
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		if (Room == Layout.StartRoom || Quiet(Room)) { continue; }
		TArray<FIntPoint> Cells;
		for (const FIntPoint& Cell : Layout.Rooms[Room].Cells)
		{
			// Half a cell more than the rule, because foes stand anywhere inside a cell.
			if (Info.IsOpen(Cell) && FVector::Dist2D(Info.CellToWorld(Cell), Start) >= SafeStart + GloamConst::CellSize * 0.75f && !Layout.Levels.IsMouth(Cell, 2)) { Cells.Add(Cell); }
		}
		if (Cells.Num() < 3) { continue; }
		for (int32 Times = GloamLevels::TimesOf(GloamLevels::Air(Layout.Levels.AirAt(Layout.Rooms[Room].Centre)).PackShare, Rng); Times > 0; --Times) { Homes.Add(Cells); }
	}
	if (Homes.Num() == 0) { return; }
	for (int32 Index = Homes.Num() - 1; Index > 0; --Index) { Homes.Swap(Index, Rng.RandRange(0, Index)); }

	const float FullBudget = GloamRules::FoeBudget(Floor) * GloamOmens::FoeBudget(Info);
	float Budget = FullBudget;
	float OldSpent = 0.f;
	const int32 EliteTraits = GloamRules::EliteTraitCount(Floor) > 0 ? GloamRules::EliteTraitCount(Floor) + GloamOmens::MoreTraits(Info) : 0;
	const float EliteChance = GloamRoads::EliteChance(Info, Floor >= 15 ? 0.25f : 1.f / 6.f);
	const bool bChampions = Rng.FRand() < GloamGameModeLocal::ChampionChance;
	if (bChampions && Floor >= GloamGameModeLocal::ChampionsFrom && GloamRoads::MayHaveChampions(Info))
	{
		// They are the last in line, so that no pack is put on top of them.
		QueueChampions(Info, Waiting, Rng, Homes.Pop());
		Budget -= FullBudget * 0.12f;
		if (Homes.Num() == 0) { return; }
	}
	Reserve(FullBudget, Budget, Homes);
	if (Homes.IsEmpty()) { return; }
	for (int32 Pack = 0; Budget >= 0.5f && Waiting.Num() < MostFoes && Pack < 60; ++Pack)
	{
		const TArray<FIntPoint>& Home = Homes[Pack % Homes.Num()];
		const FIntPoint Heart = Home[Rng.RandRange(0, Home.Num() - 1)];
		TArray<FIntPoint> Near;
		for (const FIntPoint& Cell : Home)
		{
			if (FMath::Abs(Cell.X - Heart.X) <= 1 && FMath::Abs(Cell.Y - Heart.Y) <= 1) { Near.Add(Cell); }
		}

		// The foes of version one may be everywhere, but from floor 4 they are no more than half of what is met.
		const bool bOldFull = Floor >= 4 && OldSpent >= FullBudget * 0.42f;
		const ERoomKin Kin = Floor < 4 ? ERoomKin::Any : (bOldFull || Rng.FRand() < 0.55f ? ERoomKin::New : ERoomKin::Old);
		EGloamFoeKind Kinds[2] = { EGloamFoeKind::Siltling, EGloamFoeKind::Siltling };
		if (!PickKind(Info, Rng, Floor, 100.f, false, Kin, Kinds[0]) && !PickKind(Info, Rng, Floor, 100.f, false, ERoomKin::Any, Kinds[0])) { break; }
		if (!PickKind(Info, Rng, Floor, 100.f, true, Kin, Kinds[1]) && !PickKind(Info, Rng, Floor, 100.f, true, ERoomKin::Any, Kinds[1])) { break; }
		int32 Size = Rng.RandRange(3, 7);
		int32 Least = 3;
		float PackBudget = FMath::Min(Budget, Rng.FRandRange(4.f, 7.f));
		if (Kinds[0] == EGloamFoeKind::CinderMoth) { Size = Least = Rng.RandRange(5, 8); }       // a swarm
		else if (Kinds[0] == EGloamFoeKind::KelpHound) { Size = Rng.RandRange(2, 4); Least = 2; }  // a hunting pack
		else if (Kinds[0] == EGloamFoeKind::MirrorEelet) { Size = Least = Rng.RandRange(5, 7); }  // a school
		else if (Kinds[0] == EGloamFoeKind::StarOwl || Kinds[0] == EGloamFoeKind::RustBoar || Kinds[0] == EGloamFoeKind::ShieldBailiff) { Size = FMath::Min(Size, 4); Least = 2; }
		else if (Kinds[0] == EGloamFoeKind::GlassUrchin || Kinds[0] == EGloamFoeKind::BombRunner) { Least = 2; }
		else if (Kinds[0] == EGloamFoeKind::WaxDancer) { Size = Least = 2; }                       // one couple
		else if (Kinds[0] == EGloamFoeKind::Dreamcalf) { Size = Least = 1; }                       // it wants to be left alone
		else if (Kinds[0] == EGloamFoeKind::Shutterback) { Size = Rng.RandRange(1, 2); Least = 1; }
		else if (Kinds[0] == EGloamFoeKind::ClingLamprey) { Size = Rng.RandRange(3, 5); }
		if (Kinds[0] != EGloamFoeKind::Dreamcalf && Kinds[0] != EGloamFoeKind::WaxDancer) { Size = GloamPasts::PackSize(Info.Way.Past, Size, Least); }     // in pairs, or in few and larger groups
		const bool bElite = EliteTraits > 0 && Rng.FRand() < EliteChance;
		const float Mixed = Kinds[0] == EGloamFoeKind::WaxDancer ? 0.f : (Kinds[0] == EGloamFoeKind::CinderMoth || Kinds[0] == EGloamFoeKind::MirrorEelet ? 0.15f : 0.4f);
		if (PackStarts) { PackStarts->Add(Waiting.Num()); }
		float Spent = 0.f;
		int32 Supports = 0;
		int32 Heavies = 0;                                  // three of a kind that charges, dives or runs with a bomb are no fight but a queue
		bool bChained = false;
		for (int32 Member = 0; Member < Size && Waiting.Num() < MostFoes; ++Member)
		{
			EGloamFoeKind Kind = Kinds[Member > 0 && Rng.FRand() < Mixed ? 1 : 0];
			if (GloamRoomPlan::IsSupport(Kind) && ++Supports > 1) { Kind = Kinds[0]; }
			const bool bHeavy = IsHeavy(Kind);
			if (bHeavy && ++Heavies > 2) { break; }
			const float Cost = GloamRules::Foe(Kind).PackCost;
			// A few at least, however dear they are; after that the budget decides.
			if (Member >= Least && Spent + Cost > PackBudget) { break; }
			FGloamFoeSpawn& Spawn = Waiting.AddDefaulted_GetRef();
			Spawn.Kind = Kind;
			Spawn.Floor = Floor;
			if (bElite && Member == 0) { Spawn.Traits = RollTraits(Rng, EliteTraits, false); bChained = Spawn.Traits.Contains(EGloamTrait::Chained); }
			// A chain needs two ends.
			else if (bChained && Member == 1) { Spawn.Traits = { EGloamTrait::Chained }; }
			Spawn.Location = Info.CellToWorld(Near[Rng.RandRange(0, Near.Num() - 1)]) + FVector(Rng.FRandRange(-140.f, 140.f), Rng.FRandRange(-140.f, 140.f), 0.0);
			SpaceMember(Info, Near, Waiting);
			Spent += Cost;
			if (GloamGameModeLocal::IsOld(Kind)) { OldSpent += Cost; }
		}
		Budget -= Spent;
	}
}

int32 AGloamGameMode::SpawnPack(const FVector& Around, float Nearest, float Furthest, float Budget, bool bAwake, bool bAnimals, bool bNoRewards)
{
	const GloamDice::FTurn Turn(Cup, LootRng, EventRng, Info.ToIndex(Info.WorldToCell(Around)));       // the second wave of one place is another one than the first
	// Only cells that can be walked to from here, so nobody appears behind a wall with no way round.
	const TArray<int32> Steps = GloamLayouts::Distances(Layout, Info.WorldToCell(Around));
	TArray<FIntPoint> Cells;
	for (float Relax = 1.f; Relax > 0.2f && Cells.Num() < 2; Relax -= 0.3f)
	{
		Cells.Reset();
		for (int32 Index = 0; Index < Steps.Num(); ++Index)
		{
			if (Steps[Index] == INDEX_NONE || Steps[Index] * GloamConst::CellSize > Furthest * 1.8f) { continue; }
			const FIntPoint Cell(Index % Layout.Width, Index / Layout.Width);
			const double Far = FVector::Dist2D(Info.CellToWorld(Cell), Around);
			if (Far >= Nearest * Relax && Far <= Furthest) { Cells.Add(Cell); }
		}
	}
	if (Cells.Num() == 0) { return 0; }

	int32 Count = 0;
	while (Budget > 0.f && Count < 7)
	{
		EGloamFoeKind Kind = EGloamFoeKind::Siltling;
		const float Dearest = FMath::Max(Budget, 0.5f);
		const bool bFound = bAnimals && PickKind(EventRng, Info.Floor, Dearest, false, EKin::Animal, Kind);
		if (!bFound && !PickKind(EventRng, Info.Floor, Dearest, Count > 1, EKin::Any, Kind)) { break; }
		FGloamFoeSpawn Spawn;
		Spawn.Kind = Kind;
		Spawn.Floor = Info.Floor;
		Spawn.bAwake = bAwake;
		Spawn.bNoRewards = bNoRewards;
		Spawn.Location = Info.CellToWorld(Cells[EventRng.RandRange(0, Cells.Num() - 1)]) + FVector(EventRng.FRandRange(-120.f, 120.f), EventRng.FRandRange(-120.f, 120.f), 0.0);
		Budget -= GloamRules::Foe(Kind).PackCost;
		// Two at once, the others one by one in the next pictures: seven new bodies in one picture would stop it.
		if (Count >= 2)
		{
			SpawnSoon(Spawn);
			++Count;
		}
		else if (const AGloamFoe* Foe = SpawnFoe(Spawn))
		{
			++Count;
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Burst(Foe->GetActorLocation(), 110.f, EGloamElement::Brine, 0.5f); Fx->Cue(EGloamCue::Surfacing, Foe->GetActorLocation(), 0.9f); }
		}
	}
	return Count;
}

void AGloamGameMode::SpawnSoon(FGloamFoeSpawn Spawn)
{
	NumberFoe(Spawn);
	Coming.Add(MoveTemp(Spawn));
}

void AGloamGameMode::SpawnComing(bool bAll)
{
	do
	{
		if (Coming.Num() == 0) { return; }
		const FGloamFoeSpawn Next = Coming[0];
		Coming.RemoveAt(0, EAllowShrinking::No);
		const AGloamFoe* Foe = SpawnFoe(Next);
		if (UGloamFx* Fx = Foe ? UGloamFx::Get(this) : nullptr) { Fx->Burst(Foe->GetActorLocation(), 110.f, EGloamElement::Brine, 0.5f); Fx->Cue(EGloamCue::Surfacing, Foe->GetActorLocation(), 0.9f); }
	}
	while (bAll);
}

AGloamFoe* AGloamGameMode::SpawnElite(const FVector& At, bool bAwake)
{
	const GloamDice::FTurn Turn(Cup, LootRng, EventRng, Info.ToIndex(Info.WorldToCell(At)));
	FGloamFoeSpawn Spawn;
	if (!PickKind(EventRng, Info.Floor, 100.f, false, EKin::Any, Spawn.Kind)) { return nullptr; }
	Spawn.Floor = Info.Floor;
	Spawn.Traits = RollTraits(EventRng, FMath::Max(1, GloamRules::EliteTraitCount(Info.Floor)) + GloamOmens::MoreTraits(Info), false);
	Spawn.Location = At;
	Spawn.bAwake = bAwake;
	return SpawnFoe(Spawn);
}

bool AGloamGameMode::TakeAttackToken(AGloamFoe* Foe)
{
	TokenHolders.RemoveAll([](const TWeakObjectPtr<AGloamFoe>& Holder) { return !Holder.IsValid() || !Holder->IsUp(); });
	if (!Foe || TokenHolders.Contains(Foe)) { return Foe != nullptr; }
	if (TokenHolders.Num() >= (Info.Floor >= 20 ? 6 : 4)) { return false; }
	TokenHolders.Add(Foe);
	return true;
}

void AGloamGameMode::ReturnAttackToken(AGloamFoe* Foe)
{
	TokenHolders.Remove(Foe);
}

void AGloamGameMode::HandleFoeFallen(AGloamCreature* Who, AActor* Causer)
{
	AGloamFoe* Foe = Cast<AGloamFoe>(Who);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Foe || !Hero || !bReady) { return; }
	ReturnAttackToken(Foe);
	if (Info.bPractice) { return; }                         // a dummy: nothing is won, counted or told
	const bool bWhole = GloamSides::IsWholePrize(Foe->GetHarm());
	const bool bTouched = bWhole || Foe->GetHarm().Hero > 0.f;
	const float Prize = bWhole ? 1.f : GloamSides::HalfPrize;
	const FVector At = Foe->GetActorLocation();
	if (bTouched) { GloamLifeWorld::FoeFell(*this, *Foe, Causer); }
	const bool bBoss = Foe->IsBoss();
	const bool bElite = Foe->IsElite();
	const float LampfailShare = Info.Event == EGloamEvent::Lampfail ? 1.f + GloamGameModeLocal::LampfailGain : 1.f;

	if (bTouched)
	{
		Hero->CountKill();
		GloamRoads::FoeFell(*Hero, Foe->GetKind(), Info);
		GloamSunk::FoeFell(At);
	}
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (bTouched && Wizard && Wizard->IsUp())
	{
		const float Back = Hero->Sheet().Totals[GloamIndex(EGloamStat::HealthOnKill)];
		if (Back > 0.f) { Wizard->Heal(Back); }
		if (++KillsTowardTonic >= GloamGameModeLocal::KillsPerTonic)
		{
			KillsTowardTonic = 0;
			Wizard->AddTonic();
		}
	}

	if (!Foe->GetSpawn().bNoRewards)
	{
		const UGloamErrands* Errands = UGloamErrands::Get(this);
		Hero->AddXp(GloamLifeWorld::XpShare(this) * Prize * (Errands ? Errands->XpShare() : 1.f) * GloamRules::Foe(Foe->GetKind()).Xp * GloamRules::FoeXpScale(Foe->GetSpawn().Floor) * (bElite ? GloamGameModeLocal::EliteXp : 1.f) * LampfailShare * GloamOmens::XpShare(Info));
		if (!bBoss && UGloamPacks::IsLeader(*Foe))
		{
			// Whoever gave the word is worth as much again, and now and then carries a lens (GloamFinds).
			Hero->AddXp(GloamLifeWorld::XpShare(this) * Prize * GloamRules::Foe(Foe->GetKind()).Xp * GloamRules::FoeXpScale(Foe->GetSpawn().Floor) * GloamOmens::XpShare(Info));
		}
		if (bWhole) { GiveOfFoe(*Foe, At); }
	}

	if (bTouched && !Foe->GetSpawn().bNoRewards)
	{
		CountStreak(At);
		AddBounty(EGloamBounty::FellFoes);
		if (bElite)
		{
			AddBounty(EGloamBounty::FellElites);
			if (LastSkill != EGloamSpell::None) { Hero->CountContract(EGloamContract::ElitesWithSkill, 1, LastSkill); }
		}
	}
	if (bTouched) { GloamTell::FoeFell(*Foe, LastSkill, Foe == Beast.Get()); }
	if (Foe == Beast.Get()) { AddBounty(EGloamBounty::BeastHunt); }
	if (Hazards) { Hazards->Disturb(At, 330.f); }
	if (bElite) { GloamSleeper::Heard(this, GloamSleeper::ENoise::Elite, At); }
	if (Event) { Event->FoeFell(Foe); }
	if (bBoss && Foe == Boss.Get()) { BossFell(Foe, Hero); }
}

void AGloamGameMode::BossFell(AGloamFoe* Foe, UGloamHero* Hero)
{
	Hero->CountBoss();
	if (const AGloamWizard* Wizard = AGloamWizard::Find(this); Wizard && Wizard->IsUp() && Wizard->GetBody()) { Wizard->GetBody()->Act(EGloamAct::Cheer, 2.2f, 0.3f); }
	const int32 OpenBefore = Hero->Data().OpenTide;
	Hero->BossBeatenAt(Info.Tide, Foe->GetKind());
	GloamForgeFinds::BossDown(*this, *Hero, Foe->GetKind(), Foe->GetActorLocation());
	GloamTell::BossFell(*Foe);
	if (!bTonicTaken) { Hero->CountContract(EGloamContract::BossWithoutTonic); }
	if (SetPieces) { SetPieces->Quiet(); }
	OpenHatch(false);
	UGloamUi* Ui = UGloamUi::Get(this);
	if (Ui && Hero->Data().OpenTide > OpenBefore && GloamFirsts::IsHere(this, EGloamFirst::Tide)) { Ui->Toast(FText::Format(LOCTEXT("TideOpen", "Tide {0} is open. Orla has the chart"), Hero->Data().OpenTide), FLinearColor(0.45f, 0.85f, 1.f)); }

	// Two ways on: the hatch, or the bell beside it that goes home first.
	const FVector Down = Info.CellToWorld(Info.Exit);
	FVector Spot;
	bool bFound = false;
	for (const FVector& Aside : { FVector(300.0, -300.0, 0.0), FVector(-300.0, 300.0, 0.0), FVector(-330.0, -330.0, 0.0), FVector(330.0, 330.0, 0.0) })
	{
		bFound = bFound || (Flow.IsFree(Down + Aside, 80.f) && Flow.IsLineClear(Info.CellToWorld(Layout.BossCell), Down + Aside));
		if (bFound) { Spot = Down + Aside; break; }
	}
	if (!bFound) { bFound = Flow.FindFreeNear(Down + FVector(-300.0, -300.0, 0.0), 80.f, Spot); }
	if (AGloamUsable* Bell = bFound ? PlaceUsable(EGloamUsable::HomeBell, BesideHero(Spot)) : nullptr)
	{
		Bell->OnUsed.BindUObject(this, &AGloamGameMode::OnHomeBellUsed);
		Bell->SetLight(FLinearColor(0.45f, 0.85f, 1.f), 30.f, 800.f);
	}
	if (Ui) { Ui->Toast(LOCTEXT("TwoWays", "Hatch: go on. Bell: home first"), GloamGameModeLocal::Amber); }
	Hero->Change([this](FGloamHeroSave& Data) { GloamFinds::RoadDone(Data.Owed, Info.Floor); return true; });
	GloamRoads::BossFell(*this, *Hero, Foe->GetKind());
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->SetAmbience(Info.Floor, false);
		Fx->SetWeather(Info.Biome, false);
	}
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
}

void AGloamGameMode::BossTurned(AGloamBoss* Who, int32 Stage)
{
	if (SetPieces && Who && Who == Boss.Get()) { SetPieces->SetStage(Stage); }
}

void AGloamGameMode::TickBoss(const AGloamWizard* Wizard)
{
	if (bHatchOpen) { return; }
	AGloamFoe* Foe = Boss.Get();
	if (!Foe) { if (SetPieces) { SetPieces->Quiet(); } OpenHatch(false); return; }        // removed without falling, so do not trap the hero
	if (bBossSeen)
	{
		const int32 Tonics = Wizard->GetTonics();
		bTonicTaken = bTonicTaken || Tonics < TonicsSeen;
		TonicsSeen = Tonics;
	}

	const double Far = FVector::Dist2D(Wizard->GetActorLocation(), Info.CellToWorld(Layout.BossCell));
	const bool bInside = Far < GloamGameModeLocal::ArenaReach;
	if (bInside && !bGateShut && Layout.GateInside.X >= 0)
	{
		bGateShut = true;
		Flow.SetGate(Layout.GateInside, Layout.GateOutside, true);
		Flow.FlowFrom(HeroCell);
		if (Builder) { Builder->SetGate(true); }
	}
	if (!bBossSeen && (bInside || Foe->IsAwake()))
	{
		bBossSeen = true;
		GloamTell::BossWoke(this);
		bTonicTaken = false;
		TonicsSeen = Wizard->GetTonics();
		if (!Foe->IsAwake()) { Foe->Wake(); }
		const AGloamBoss* Moody = ::Cast<AGloamBoss>(Foe);          // its mood in this fight, see Foes/GloamBossMoods.h
		const FText Mood = Moody ? Moody->MoodLine() : FText::GetEmpty();
		if (UGloamUi* Ui = UGloamUi::Get(this))
		{
			Ui->Banner(Foe->GetFoeName(), Mood.IsEmpty() ? LOCTEXT("BossUnder", "The way back is shut") : Mood);
			if (!Info.bPractice && !Foe->GetSpawn().bNoRewards)
			{
				Ui->Toast(LOCTEXT("TwinStarsOffer", "Twin Stars    Skip tonics and brews for a chance at a matching pair."), FLinearColor(.44f, .82f, 1.f));
			}
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Cue(EGloamCue::BossWake, Foe->GetActorLocation());
			Fx->SetAmbience(Info.Floor, true);
			Fx->SetWeather(Info.Biome, true);
		}
	}
}

void AGloamGameMode::OpenHatch(bool bQuiet)
{
	if (bHatchOpen) { return; }
	bHatchOpen = true;
	if (AGloamUsable* Way = Hatch.Get())
	{
		Way->SetReady(true);
		Way->SetLight(GloamGameModeLocal::Amber, 40.f, 900.f);
		if (!bQuiet)
		{
			GloamShots::HatchOpened(this, Way->GetActorLocation());
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Ring(Way->GetActorLocation(), 380.f, 0.9f, EGloamElement::Ember);
				Fx->Cue(EGloamCue::HatchOpen, Way->GetActorLocation());
				GloamSound::Hum(Way, EGloamHum::Draught, Way->GetActorLocation(), 0.75f, 1500.f);
			}
		}
	}
	if (bGateShut)
	{
		bGateShut = false;
		Flow.SetGate(Layout.GateInside, Layout.GateOutside, false);
		Flow.FlowFrom(HeroCell);
		if (Builder) { Builder->SetGate(false); }
	}
	if (!bQuiet)
	{
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("HatchOpen", "The hatch is open"), GloamGameModeLocal::Amber); }
	}
}

// ---------------------------------------------------------------- Rewards

FVector AGloamGameMode::Scatter(const FVector& At, float Least, float Most) const
{
	// How things land may differ from time to time, and must not move the dice of what they are.
	const double Angle = Cup.Looks().FRand() * UE_DOUBLE_TWO_PI;
	const double Far = Cup.Looks().FRandRange(Least, Most);
	FVector From = At;
	if (!Flow.IsFree(From)) { Flow.FindFreeNear(At, 20.f, From); }
	const FVector To = Flow.Clamp(From, From + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Far);
	return FVector(To.X, To.Y, 0.0);
}

FVector AGloamGameMode::BesideHero(const FVector& Spot) const
{
	const AGloamWizard* Wizard = bReady ? AGloamWizard::Find(this) : nullptr;
	if (!Wizard || FVector::DistSquared2D(Wizard->GetActorLocation(), Spot) > FMath::Square(135.0)) { return Spot; }
	const FVector Here(Wizard->GetActorLocation().X, Wizard->GetActorLocation().Y, 0.0);
	for (int32 Index = 0; Index < 16; ++Index)
	{
		const FVector There = Flow.Inset(Here + FRotator(0.0, 45.0 * Index, 0.0).Vector() * (Index < 8 ? 190.0 : 280.0));
		if (FVector::DistSquared2D(There, Here) > FMath::Square(150.0) && Flow.IsFree(There, 80.f) && Flow.IsLineClear(Here, There)) { return There; }
	}
	return Spot;
}

void AGloamGameMode::DropItem(const FGloamItem& Item, const FVector& At)
{
	if (!Item.IsValid()) { return; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector From(At.X, At.Y, FMath::Clamp(At.Z, 30.0, 120.0));
	if (AGloamPickup* Drop = GetWorld()->SpawnActor<AGloamPickup>(AGloamPickup::StaticClass(), From, FRotator::ZeroRotator, Params))
	{
		Drop->HoldItem(Item, Scatter(At, 70.f, 170.f));
		GloamShots::Treasure(Drop, Item.Rarity);
		Usables.Add(Drop);
	}
	else
	{
		// Never lose an item: hand it back to the pack.
		UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
		if (!Hero || !Hero->AddItem(Item)) { UE_LOG(LogGloam, Error, TEXT("Item %s could not be dropped"), *Item.Name); }
	}
}

void AGloamGameMode::DropLoose(EGloamPickup What, int32 Amount, const FVector& At)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector From(At.X, At.Y, FMath::Clamp(At.Z, 30.0, 120.0));
	if (AGloamPickup* Drop = GetWorld()->SpawnActor<AGloamPickup>(AGloamPickup::StaticClass(), From, FRotator::ZeroRotator, Params))
	{
		Drop->HoldLoose(What, Amount, Scatter(At, 50.f, 130.f));
	}
}

float AGloamGameMode::LuckNow(float Extra) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	return (Hero ? Hero->Sheet().Luck : 0.f) + Extra + GloamRoads::Luck(Hero, Info) + GloamHatches::Luck(Info) + GloamRules::TideLuck(Info.Tide) + (Info.Event == EGloamEvent::Lampfail ? GloamGameModeLocal::LampfailGain : 0.f);
}

void AGloamGameMode::DropLens(const FVector& At, float ExtraLuck)
{
	const GloamDice::FTurn Turn(Cup, LootRng, EventRng, Info.ToIndex(Info.WorldToCell(At)));
	LayLens(GloamRules::RollLens(LootRng, FMath::Max(1, Info.Floor), Holds.Luck + ExtraLuck), At);
}

void AGloamGameMode::DropLoot(const FVector& At, int32 Count, float ExtraLuck, EGloamRarity AtLeast)
{
	// Somebody who says no name: a set piece, a crate, an event. Its place or the turn that is open makes the number.
	const GloamDice::FTurn Turn(Cup, LootRng, EventRng, Info.ToIndex(Info.WorldToCell(At)));
	GloamFinds::FGiver Giver;
	Giver.Who = GloamDice::EWho::Elsewhere;
	Giver.Which = Cup.NextBorn();
	Giver.Kind = GloamFinds::EGiver::Other;
	Giver.Count = Count;
	Giver.ExtraLuck = ExtraLuck;
	Giver.AtLeast = AtLeast;
	OneStoried.Offer(Holds, Giver);                         // one Storied find per normal floor is enough to stay a surprise
	Give(Giver, At);
}

void AGloamGameMode::HeroFell(AGloamWizard* Wizard, AActor* Causer)
{
	if (bHeroDown || !bReady) { return; }
	if (FGloamExtrasHand::Fell(*this, Wizard)) { return; }  // in a side delve: he wakes at its door
	bHeroDown = true;
	DeathClock = GloamGameModeLocal::DeathPause;
	DivesLeft = 0;
	FellBy = FText();
	if (const AGloamFoe* Foe = Cast<AGloamFoe>(Causer)) { FellBy = Foe->GetFoeName(); }
	if (Wizard) { Wizard->SetInputEnabled(false); }
	if (Event) { Event->Stop(); }
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this)) 
	{
		Hero->NoteFellBy(FellBy.ToString());
		const float XpBefore = Hero->Data().Xp;
		Hero->CountDeath();
		GloamLifeWorld::Fell(*Hero, this, XpBefore);
	}
	GloamDeeds::Tell(this, EGloamDeed::HeroFell);
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
}

FText AGloamGameMode::GetFellBy() const { return FellBy; }

// ---------------------------------------------------------------- Things on the floor

AGloamUsable* AGloamGameMode::PlaceUsable(EGloamUsable What, const FVector& At)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// Turned to face the camera.
	const FRotator Turn(0.f, GloamConst::CameraYaw + 180.f, 0.f);
	AGloamUsable* Thing = GetWorld()->SpawnActor<AGloamUsable>(AGloamUsable::StaticClass(), FVector(At.X, At.Y, 0.0), Turn, Params);
	if (!Thing) { UE_LOG(LogGloam, Error, TEXT("Could not place usable %d"), GloamIndex(What)); return nullptr; }
	Thing->Configure(What);
	Usables.Add(Thing);
	if (Thing->GetBlockRadius() > 0.f)
	{
		Flow.AddDisc(At, Thing->GetBlockRadius());
		// These lean on something or stand small in a cell of their own: whoever placed them has kept the way round free.
		const bool bSmall = What == EGloamUsable::SeaChest || What == EGloamUsable::Lever || What == EGloamUsable::Valve || What == EGloamUsable::Organ || What == EGloamUsable::ChoirBell
			|| What == EGloamUsable::HomeBell || What == EGloamUsable::Stash || What == EGloamUsable::MooringBell || What == EGloamUsable::Fountain || What == EGloamUsable::Globe;
		if (!bSmall) { Flow.BlockCell(Info.WorldToCell(At)); }
	}
	return Thing;
}

void AGloamGameMode::PlaceChest(const FVector& At, int32 Count, EGloamRarity AtLeast)
{
	FVector Spot = At;
	Flow.FindFreeNear(At, 80.f, Spot);
	Spot = BesideHero(Spot);
	if (AGloamUsable* Chest = PlaceUsable(EGloamUsable::SeaChest, Spot))
	{
		// Where it was meant to stand makes its number, not where there was room beside the hero.
		const GloamDice::FTurn Turn(Cup, LootRng, EventRng, Info.ToIndex(Info.WorldToCell(At)));
		GloamFinds::FGiver Giver;
		Giver.Who = GloamDice::EWho::Chest;
		Giver.Which = Cup.NextBorn();
		Giver.Kind = GloamFinds::EGiver::Chest;
		Giver.Count = Count;
		Giver.AtLeast = AtLeast;
		Chest->OnUsed.BindUObject(this, &AGloamGameMode::OnChestUsed, Giver);
		FGloamFloorHand::NoteChest(*this, *Chest, Giver);
		if (Holds.Seed == 0) { ShutChests.Add({ Chest, Giver }); }     // the lid waits until everybody on the floor is known
		else
		{
			OneStoried.Offer(Holds, Giver);
			ShowLid(*Chest, Giver);
		}
		if (bReady)                                         // not for those that were always there
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(Spot, 260.f, 0.6f, EGloamElement::Ember); }
		}
	}
	else { DropLoot(Spot, Count, 0.f, AtLeast); }           // the reward must not be lost
}

void AGloamGameMode::OnHatchUsed(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (UGloamDailyDive::AtHatch(this)) { return; }         // the end of a daily dive has no roads behind it
	if (AGloamHatchesBelow::Ask(*this)) { return; }         // two or three plates; the crossing of roads is on the same page
	if (GloamRoads::AskAtHatch(*this)) { return; }          // the chart opens, and goes down by itself
	Descend();
}

void AGloamGameMode::OnChestUsed(AGloamUsable* Thing, AGloamWizard* Wizard, GloamFinds::FGiver Chest)
{
	Thing->SetReady(false);
	Thing->OpenLid();
	Thing->SetLight(GloamGameModeLocal::Amber, 6.f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector Top = Thing->GetActorLocation() + FVector(0.0, 0.0, 80.0);
		Fx->Cue(EGloamCue::ChestOpen, Top);
		Fx->Motes(EGloamMote::Glint, Top, FVector::UpVector, 40, 380.f, 0.5f, 1.3f, GloamGameModeLocal::Amber);
	}
	AddBounty(EGloamBounty::OpenChests);
	GloamDeeds::Tell(this, EGloamDeed::ChestOpened);
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this)) { Hero->CountContract(EGloamContract::OpenChests); }
	const GloamDice::FTurn Turn(Cup, LootRng, EventRng, Chest.Who, Chest.Which);
	Give(Chest, Thing->GetActorLocation() + Thing->GetActorForwardVector() * 130.f);
	if (const int32 More = GloamLifeWorld::ChestItems(this); More > 0) { DropLoot(Thing->GetActorLocation() + Thing->GetActorForwardVector() * 130.f, More, 0.f); }
}

AGloamUsable* AGloamGameMode::NearestUsable(const AGloamWizard* Wizard) const
{
	if (!bReady || bHeroDown || !Wizard || !Wizard->IsUp()) { return nullptr; }
	AGloamUsable* Best = nullptr;
	double BestFar = TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<AGloamUsable>& Entry : Usables)
	{
		AGloamUsable* Thing = Entry.Get();
		if (!Thing || !Thing->CanUse()) { continue; }
		const double Far = FVector::Dist2D(Thing->GetActorLocation(), Wizard->GetActorLocation());
		if (Far <= Thing->GetReach() && Far < BestFar) { Best = Thing; BestFar = Far; }
	}
	return Best;
}

namespace GloamGameModeLocal
{
	// The shut crate the hero would open now, unless something else is nearer.
	int32 CrateBefore(const AGloamBreakables* Breakables, const AGloamWizard* Wizard, const AGloamUsable* Thing)
	{
		constexpr float Reach = 185.f;
		double Far = 0.0;
		const int32 Crate = Breakables && Wizard && Wizard->IsUp() ? Breakables->FindShut(Wizard->GetActorLocation(), Reach, Far) : INDEX_NONE;
		if (Crate == INDEX_NONE || !Thing) { return Crate; }
		return Far <= FVector::Dist2D(Thing->GetActorLocation(), Wizard->GetActorLocation()) ? Crate : INDEX_NONE;
	}
}

bool AGloamGameMode::GetInteractPrompt(const AGloamWizard* Wizard, FText& OutVerb) const
{
	if (!bReady || bHeroDown) { return false; }
	const AGloamUsable* Thing = NearestUsable(Wizard);
	const int32 Crate = GloamGameModeLocal::CrateBefore(Breakables, Wizard, Thing);
	if (Crate != INDEX_NONE)
	{
		OutVerb = Breakables->CrateVerb(Crate);
		return true;
	}
	if (!Thing) { return false; }
	OutVerb = Thing->GetVerb();
	return true;
}

bool AGloamGameMode::Interact(AGloamWizard* Wizard)
{
	if (!bReady || bHeroDown) { return false; }
	AGloamUsable* Thing = NearestUsable(Wizard);
	const int32 Crate = GloamGameModeLocal::CrateBefore(Breakables, Wizard, Thing);
	if (Crate != INDEX_NONE) { Breakables->Open(Crate); return true; }
	if (!Thing) { return false; }
	if (GloamVowWorld::Stops(this, *Thing)) { return true; }             // he swore not to: it is said once
	Thing->Use(Wizard);
	return true;
}

// ---------------------------------------------------------------- Things that break

int32 AGloamGameMode::SmashCircle(const FVector& At, float Radius, AActor* Causer)
{
	if (!bReady || Radius <= 0.f) { return 0; }
	GloamWardenBells::Blow(this, At, At, Radius);
	const int32 Others = SmashOthers(At, At, Radius, Causer);
	return Others + (Breakables ? Breakables->SmashCircle(At, Radius) : 0);
}

int32 AGloamGameMode::SmashLine(const FVector& From, const FVector& To, float HalfWidth, AActor* Causer)
{
	if (!bReady || HalfWidth <= 0.f) { return 0; }
	GloamWardenBells::Blow(this, From, To, HalfWidth);
	const int32 Others = SmashOthers(From, To, HalfWidth, Causer);
	return Others + (Breakables ? Breakables->SmashLine(From, To, HalfWidth) : 0);
}

int32 AGloamGameMode::SmashOthers(const FVector& A, const FVector& B, float Reach, AActor* Causer)
{
	// Hazards name nobody. Only what the hero's side does may open a secret or hurt a nest.
	if (!Causer || !Builder) { return 0; }
	const FVector From(A.X, A.Y, 0.0);
	const FVector To(B.X, B.Y, 0.0);
	int32 Count = SetPieces ? SetPieces->Smash(From, To, Reach, Causer) : 0;
	Count += AGloamRegionRooms::Smashed(this, From, To, Reach);
	Count += AGloamRoomPieces::Smashed(this, From, To, Reach);
	Count += FGloamExtrasHand::Struck(*this, From, To, Reach);
	Count += AGloamStomachStone::Blow(this, From, To, Reach, Causer);
	Count += GloamState::Smashed(this, From, To, Reach);     // silt and curtains of kelp
	Count += GloamSleeper::Struck(this, From, To, Reach);    // its eye, or a knot of nerves
	FVector Nest;
	if (Event && Event->HasNest(Nest) && FMath::PointDistToSegmentSquared(Nest, From, To) < FMath::Square(Reach + 95.f))
	{
		Event->HitNest();
		++Count;
	}
	for (int32 Index = 0; Index < Builder->NumNooks(); ++Index)
	{
		if (Builder->IsNookOpen(Index) || Builder->IsVault(Index)) { continue; }
		const FVector Out = Builder->NookOutward(Index);
		const FVector Wall = Builder->NookWall(Index);
		const FVector Along = FVector(-Out.Y, Out.X, 0.0) * GloamGameModeLocal::WallReach;
		FVector OnWall;
		FVector OnBlow;
		FMath::SegmentDistToSegmentSafe(Wall - Along, Wall + Along, From, To, OnWall, OnBlow);
		// A blow counts from the room side only.
		if (((From - Wall) | Out) < -30.0 || FVector::DistSquared2D(OnWall, OnBlow) > FMath::Square(Reach + 45.f)) { continue; }
		OpenNook(Index);
		++Count;
	}
	return Count;
}

void AGloamGameMode::OpenNook(int32 Index)
{
	if (!Builder || Index < 0 || Index >= Builder->NumNooks() || Builder->IsNookOpen(Index)) { return; }
	const FGloamNook Nook = Builder->NookPlan(Index);
	const bool bVault = Builder->IsVault(Index);
	const FVector Wall = Builder->NookWall(Index);
	const FVector Out = Builder->NookOutward(Index);
	Builder->OpenNook(Index);
	GloamShots::DoorOpened(this, Wall);
	GloamLayouts::OpenNook(Layout, Nook);
	Info.Cells = Layout.Cells;
	Flow.OpenCells(Nook.Cells, EGloamCell::Room);
	Flow.OpenCells({ Nook.Throat }, EGloamCell::Passage);
	Flow.FlowFrom(HeroCell);
	for (const FIntPoint& Cell : Nook.Cells) { if (Info.InGrid(Cell)) { Info.Seen[Info.ToIndex(Cell)] = !bVault || Info.Seen[Info.ToIndex(Cell)]; } }
	Reveal(HeroCell);

	UGloamFx* Fx = UGloamFx::Get(this);
	if (bVault)
	{
		if (Fx)
		{
			Fx->Cue(EGloamCue::DoorGrind, Wall);
			Fx->Motes(EGloamMote::Dust, Wall, FVector::UpVector, 30, 200.f, 0.9f, 2.f);
		}
		return;
	}
	const FVector Middle = Wall + FVector(0.0, 0.0, 130.0);
	const FName WallMesh = GloamArchitecture::PartFor(Info.Biome, TEXT("Wall"));
	const bool bPieces = GloamDebris::Shatter(this, WallMesh, FTransform(Out.Rotation(), Wall), Out, 1.4f);
	if (Breakables && !bPieces)
	{
		Breakables->Throw(EGloamBit::Stone, Middle, Out, 34, 380.f, 1.8f);
		Breakables->Throw(EGloamBit::Stone, Middle + FVector(0.0, 0.0, 90.0), Out, 20, 260.f, 1.2f);
	}
	if (Fx)
	{
		Fx->Motes(EGloamMote::Dust, Middle, Out, 60, 330.f, 0.8f, 2.4f);
		Fx->Motes(EGloamMote::Chip, Middle, Out, 40, 480.f, 0.7f, 1.4f);
		Fx->Cue(EGloamCue::DoorGrind, Middle, 1.5f);
		Fx->Cue(EGloamCue::SmashPot, Middle, 0.6f);
	}
	GloamSound::Found(this);
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this)) { Hero->CountContract(EGloamContract::FindSecrets); }
	GloamDeeds::Tell(this, EGloamDeed::SecretFound);
	if (AGloamWizard* Wizard = AGloamWizard::Find(this)) { Wizard->Shake(0.45f); }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("SecretFound", "A hidden room"), GloamGameModeLocal::Amber); }
	PlaceChest(Info.CellToWorld(Nook.Centre), 2, EGloamRarity::Etched);
}

// The last nook is the vault, when there is one.
void AGloamGameMode::OpenVault()
{
	const int32 Index = Builder ? Builder->NumNooks() - 1 : INDEX_NONE;
	if (Index < 0 || !Builder->IsVault(Index) || Builder->IsNookOpen(Index)) { return; }
	const FGloamNook Vault = Builder->NookPlan(Index);
	OpenNook(Index);

	// Three chests at the far end, and hazards between them and the door, never side by side.
	TArray<FIntPoint> Cells = Vault.Cells;
	Cells.Sort([&Vault](const FIntPoint& A, const FIntPoint& B)
	{
		const int32 FarA = FMath::Abs(A.X - Vault.Throat.X) + FMath::Abs(A.Y - Vault.Throat.Y);
		const int32 FarB = FMath::Abs(B.X - Vault.Throat.X) + FMath::Abs(B.Y - Vault.Throat.Y);
		return FarA != FarB ? FarA > FarB : (A.X != B.X ? A.X < B.X : A.Y < B.Y);
	});
	auto Apart = [](const TArray<FIntPoint>& List, const FIntPoint& C, int32 Least)
	{
		for (const FIntPoint& Other : List) { if (FMath::Max(FMath::Abs(C.X - Other.X), FMath::Abs(C.Y - Other.Y)) < Least) { return false; } }
		return true;
	};
	TArray<FIntPoint> Chests;
	for (const FIntPoint& Cell : Cells)
	{
		if (Chests.Num() < 3 && Apart(Chests, Cell, 2)) { Chests.Add(Cell); }
	}
	for (const FIntPoint& Cell : Chests) { PlaceChest(Info.CellToWorld(Cell), 2, EGloamRarity::Etched); }
	TArray<FIntPoint> Traps;
	TArray<FVector> Spots;
	for (const FIntPoint& Cell : Cells)
	{
		// Every trap has free cells beside it, so there is always a way round.
		if (Traps.Num() >= 5 || Chests.Contains(Cell) || !Apart(Traps, Cell, 2) || !Apart({ Vault.Throat }, Cell, 2)) { continue; }
		Traps.Add(Cell);
		Spots.Add(Info.CellToWorld(Cell));
	}
	if (Hazards && !UGloamDailyDive::Has(this, EGloamTwist::NoHazards)) { Hazards->Fill(this, Flow, Spots, Info.Biome); }
	Flow.FlowFrom(HeroCell);
}

void AGloamGameMode::ThingBroke(const FVector& At, EGloamBreakable Kind, bool bOpened, bool bEmpty)
{
	if (!bReady) { return; }
	if (Hazards) { Hazards->Disturb(At, 320.f); }
	UGloamDailyDive::ThingBroke(*this, At);
	GloamSleeper::ThingBroke(this, At, GloamIndex(Kind), bOpened, bEmpty);
	if (bEmpty) { return; }                                 // counted and emptied when it was opened
	AddBounty(EGloamBounty::SmashThings);
	GloamDeeds::Tell(this, EGloamDeed::ThingSmashed);
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this)) { Hero->CountContract(EGloamContract::SmashMany); }
	const FVector From = At + FVector(0.0, 0.0, 80.0);
	const GloamDice::FTurn Turn(Cup, LootRng, EventRng, GloamDice::EWho::Breakable, GloamGameModeLocal::PlaceNumber(At));

	const int32 Heap = 1 + Info.Floor / 6;
	bool bAny = false;
	const float More = GloamBook::PlaceStrength(this, GloamFieldBook::Place::Crate) * GloamLifeWorld::SmashShare(this);
	if (LootRng.FRand() < 0.35f * More) { DropLoose(EGloamPickup::Filings, Heap + LootRng.RandRange(0, 2), From); bAny = true; }
	if (LootRng.FRand() < 0.12f * More) { DropLoose(EGloamPickup::Mote, 1, From); bAny = true; }
	if (LootRng.FRand() < 0.06f * More) { DropLoot(From, 1, 0.f); bAny = true; }
	if (LootRng.FRand() < 0.03f * More) { DropLoose(EGloamPickup::Tonic, 1, From); bAny = true; }
	// Who takes the trouble to open one by hand never finds it empty.
	if (bOpened && !bAny) { DropLoose(EGloamPickup::Filings, Heap, From); }

	if (Kind != EGloamBreakable::Crate || LootRng.FRand() >= 0.04f) { return; }
	FGloamFoeSpawn Spawn;
	Spawn.Kind = EGloamFoeKind::Siltling;
	Spawn.Floor = Info.Floor;
	Spawn.Location = At;
	Spawn.bAwake = true;
	if (SpawnFoe(Spawn))
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Bubble, From, FVector::UpVector, 26, 260.f, 0.7f, 1.2f, FLinearColor(0.3f, 1.f, 0.65f)); }
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("SpecimenOut", "The specimen was not dead"), FLinearColor(0.3f, 1.f, 0.65f)); }
	}
}

void AGloamGameMode::ShowCrateHint()
{
	UGloamUi* Ui = UGloamUi::Get(this);
	if (bCrateHintShown || !bReady || (Ui && Ui->GetScreen() != EGloamScreen::None)) { return; }      // not over a page
	bCrateHintShown = true;
	const AGloamController* Player = AGloamController::Find(this);
	if (Ui) { Ui->ToastLater(FText::Format(LOCTEXT("CrateHint", "Crates open with {0}, and break when struck"), AGloamController::ButtonLabel(EGloamInput::Interact, !Player || Player->IsUsingPad())), GloamGameModeLocal::Amber); }
}

EGloamSurface AGloamGameMode::SurfaceAt(const FVector& At) const
{
	if (GloamWaters::IsWetAt(this, At)) { return EGloamSurface::Water; }
	return Builder ? Builder->SurfaceAt(At) : EGloamSurface::Stone;
}

void AGloamGameMode::DimLights(float Scale, float Seconds)
{
	if (Builder) { Builder->Dim(Scale, Seconds); }
}

// ---------------------------------------------------------------- Shrines

void AGloamGameMode::OnShrineUsed(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || !Wizard) { return; }
	EndShrine();
	Thing->SetReady(false);
	Thing->SetLight(FLinearColor(0.35f, 0.85f, 1.f), 3.f);
	{
		const GloamDice::FTurn Turn(Cup, LootRng, EventRng, GloamDice::EWho::Shrine, 0);
		ShrineKind = EventRng.RandRange(0, 3);
	}
	ShrineLeft = GloamGameModeLocal::ShrineSeconds * GloamBook::PlaceStrength(this, GloamFieldBook::Place::Shrine) * GloamLifeWorld::ShrineShare(this);
	ShrineBoon = FGloamAffix();
	FText Line;
	FLinearColor Colour = GloamGameModeLocal::Amber;
	switch (ShrineKind)
	{
	case 0:
		ShrineBoon.Stat = EGloamStat::MoveSpeed;
		ShrineBoon.Value = 0.30f;
		Line = LOCTEXT("ShrineSpeed", "Quick feet for a minute");
		Colour = FLinearColor(0.35f, 0.85f, 1.f);
		break;
	case 1:
		// A share of what the hero deals now, not of the bare weapon.
		ShrineBoon.Stat = EGloamStat::SpellPower;
		ShrineBoon.Value = 0.30f * FMath::Max(1.f, Hero->Sheet().ElementScale[GloamIndex(EGloamElement::Force)]);
		Line = LOCTEXT("ShrinePower", "A heavy hand for a minute");
		Colour = FLinearColor(1.f, 0.35f, 0.25f);
		break;
	case 2:
		Line = LOCTEXT("ShrineHeal", "Wounds close for a minute");
		Colour = FLinearColor(0.35f, 1.f, 0.55f);
		break;
	default:
		Line = LOCTEXT("ShrineFilings", "Twice the filings for a minute");
		break;
	}
	if (ShrineBoon.Value > 0.f) { Hero->AddBoon(ShrineBoon); }
	GloamDeeds::Tell(this, EGloamDeed::ShrineUsed);
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(Line, Colour); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector At = Thing->GetActorLocation();
		Fx->Cue(EGloamCue::Bell, At, 1.5f);
		Fx->Ring(At, 420.f, 0.8f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Star, At + FVector(0.0, 0.0, 150.0), FVector::UpVector, 50, 340.f, 0.8f, 1.3f, Colour);
	}
}

void AGloamGameMode::EndShrine()
{
	if (ShrineKind == INDEX_NONE) { return; }
	if (ShrineBoon.Value > 0.f)
	{
		FGloamAffix Back = ShrineBoon;
		Back.Value = -Back.Value;
		if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this)) { Hero->AddBoon(Back); }
	}
	ShrineBoon = FGloamAffix();
	ShrineKind = INDEX_NONE;
	ShrineLeft = 0.f;
}

void AGloamGameMode::TickShrine(float DeltaTime, AGloamWizard* Wizard)
{
	if (ShrineKind == INDEX_NONE) { return; }
	const float Before = ShrineLeft;
	ShrineLeft -= DeltaTime;
	// Once a second, or every small step would show a number.
	if (ShrineKind == 2 && FMath::FloorToInt32(Before) != FMath::FloorToInt32(ShrineLeft)) { Wizard->Heal(Wizard->GetMaxHealth() * 0.02f); }
	if (ShrineLeft > 0.f) { return; }
	EndShrine();
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("ShrineOver", "The shrine's gift is spent")); }
}

float AGloamGameMode::FilingsScale() const { return (ShrineKind == 3 && ShrineLeft > 0.f ? 2.f : 1.f) * GloamHatches::Filings(Info) * GloamLifeWorld::FilingsShare(this); }

// ---------------------------------------------------------------- Side goal

void AGloamGameMode::RollBounty()
{
	Bounty = FGloamBountyState();
	bBeastWaits = false;
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0xB0u)));
	if (Info.bBossFloor || Info.Below.Journey == EGloamJourney::Barge) { return; }       // a ride takes as long as it takes
	int32 Elites = 0;
	int32 Rewarding = 0;
	for (const FGloamFoeSpawn& One : Waiting) { Elites += One.Traits.Num() > 0 ? 1 : 0; Rewarding += One.bNoRewards || One.War > 0 ? 0 : 1; }      // whoever has a war of his own may be gone before the hero comes
	const int32 Smashable = Breakables ? Breakables->NumLeft() : 0;
	const int32 Chests = Layout.ChestCells.Num();
	EGloamFoeKind BeastKind = EGloamFoeKind::Siltling;
	const bool bBeasts = Waiting.Num() > 0 && PickKind(Rng, Info.Floor, 100.f, false, EKin::Animal, BeastKind);

	TArray<EGloamBounty> Choices;
	if (Rewarding >= 12) { Choices.Add(EGloamBounty::FellFoes); }
	if (Elites >= 2) { Choices.Add(EGloamBounty::FellElites); }
	if (Smashable >= 14) { Choices.Add(EGloamBounty::SmashThings); }
	if (Chests + Layout.Secrets.Num() >= 2) { Choices.Add(EGloamBounty::OpenChests); }
	if (bBeasts) { Choices.Add(EGloamBounty::BeastHunt); }
	Choices.Add(EGloamBounty::SwiftDescent);
	uint32 May = 0;
	for (const EGloamBounty One : Choices) { May |= 1u << GloamIndex(One); }
	EGloamBounty Kind = GloamForecast::BountyOf(Info.Seed, FloorAsk, May);     // the first floor and the road have a word in it
	if (ForcedBounty != EGloamBounty::None && Choices.Contains(ForcedBounty)) { Kind = ForcedBounty; }
	ForcedBounty = EGloamBounty::None;

	Bounty.Kind = Kind;
	switch (Kind)
	{
	case EGloamBounty::FellFoes:    Bounty.Need = FMath::Clamp(FMath::RoundToInt32(Rewarding * Rng.FRandRange(0.4f, 0.6f)), 10, 60); break;
	case EGloamBounty::FellElites:  Bounty.Need = FMath::Min(Elites, 3); break;
	case EGloamBounty::SmashThings: Bounty.Need = FMath::Clamp(FMath::RoundToInt32(Smashable * 0.45f), 10, 25); break;
	case EGloamBounty::OpenChests:  Bounty.Need = FMath::Min(Chests + Layout.Secrets.Num(), 3); break;
	case EGloamBounty::SwiftDescent:
	{
		const TArray<int32> Steps = GloamLevels::Distances(Layout, Layout.Start);
		const int32 Way = Steps.IsValidIndex(Info.ToIndex(Info.Exit)) ? FMath::Max(0, Steps[Info.ToIndex(Info.Exit)]) : 0;
		Bounty.SecondsLeft = FMath::Clamp(110.f + Way * 3.2f, 150.f, 300.f);
		break;
	}
	case EGloamBounty::BeastHunt:
		BeastSpawn = FGloamFoeSpawn();
		BeastSpawn.Kind = BeastKind;
		BeastSpawn.Floor = Info.Floor;
		BeastSpawn.Traits = RollTraits(Rng, FMath::Max(1, GloamRules::EliteTraitCount(Info.Floor)), false);
		BeastSpawn.HealthScale = 1.4f;
		BeastSpawn.Location = Waiting[Rng.RandRange(0, Waiting.Num() - 1)].Location;
		bBeastWaits = true;
		break;
	default:
		break;
	}
}

void AGloamGameMode::AddBounty(EGloamBounty Kind, int32 Count)
{
	if (Bounty.Kind != Kind || Kind == EGloamBounty::None || Bounty.bDone || Bounty.bFailed || !bReady) { return; }
	Bounty.Have = FMath::Min(Bounty.Have + Count, Bounty.Need);
	if (Bounty.Have >= Bounty.Need) { FinishBounty(); }
}

void AGloamGameMode::FinishBounty()
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (Bounty.bDone || !Hero) { return; }
	Bounty.bDone = true;
	Bounty.Have = Bounty.Need;
	Hero->CountBounty();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const FVector At = Wizard ? Wizard->GetActorLocation() : Info.CellToWorld(Info.Start);
	// The full completed goal remains in the objective list. Keep the
	// notification at the side, away from attacks still on their way.
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(GloamRules::BountyLine(Bounty), GloamGameModeLocal::Amber); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::BountyDone, At);
		Fx->Ring(At, 340.f, 0.8f, EGloamElement::Ember);
		Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 60, 420.f, 0.8f, 1.4f, GloamGameModeLocal::Amber);
	}
	for (int32 Heap = 0; Heap < 4; ++Heap) { DropLoose(EGloamPickup::Filings, 2 + Info.Floor / 2, At); }
	GiveOfBounty(At);
	Hero->AddXp(0.20f * GloamRules::XpToNext(Hero->Data().Level));
}

void AGloamGameMode::TickBounty(float DeltaTime, const AGloamWizard* Wizard)
{
	if (Bounty.bDone || Bounty.bFailed) { return; }
	// A beast that vanished without falling (swallowed by the floor, say) must not leave a goal nobody can reach.
	if (Bounty.Kind == EGloamBounty::BeastHunt && !Beast.IsValid()) { Bounty = FGloamBountyState(); return; }
	if (Bounty.Kind != EGloamBounty::SwiftDescent) { return; }
	Bounty.SecondsLeft -= DeltaTime;
	if (FVector::DistSquared2D(Wizard->GetActorLocation(), Info.CellToWorld(Info.Exit)) < FMath::Square(420.0)) { FinishBounty(); return; }
	if (Bounty.SecondsLeft > 0.f) { return; }
	Bounty.SecondsLeft = 0.f;
	Bounty.bFailed = true;
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("SwiftLost", "Too slow for the bounty"), FLinearColor(1.f, 0.35f, 0.28f)); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Denied); }
}

// ---------------------------------------------------------------- Trader

void AGloamGameMode::RollOffers(int32 Stock)
{
	Offers.Empty();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const int32 Level = FMath::Max(1, Info.Floor) + 1;
	for (int32 Index = 0; Index < Stock; ++Index)
	{
		FRandomStream Own = GloamDice::Stream(Info.Seed, GloamDice::EWho::Offer, Index);
		GloamRoads::NoteOffer(Index, Own, Info);            // GloamChart::OfferItem makes the same item again, so no other dice in between and no lean to the hero
		// Never anything plain, and one good piece in every load.
		EGloamRarity Rarity = GloamRules::RollRarity(Own, Info.Floor, 1.f + GloamRules::TideLuck(Info.Tide));
		const EGloamRarity Least = Index == 0 ? EGloamRarity::Gilded : EGloamRarity::Etched;
		if (GloamRarityRank(Rarity) < GloamRarityRank(Least)) { Rarity = Least; }
		FGloamTraderOffer& Offer = Offers.AddDefaulted_GetRef();
		Offer.Item = GloamRules::RollItem(Own, Level, Rarity, EGloamSlot::None, Hero ? Hero->HeroClass() : EGloamHeroClass::Count);
		Offer.Price = FMath::Max(1, GloamRules::BuyPrice(Offer.Item));
	}
	GloamRoads::FinishOffers(Hero, Info, Offers);
	UGloamPowers::NameTrader(*this, Offers);                // whose barge it is; whoever dislikes him asks double
}

bool AGloamGameMode::BuyOffer(int32 Index)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!bReady || bHeroDown || !Hero || !Offers.IsValidIndex(Index)) { return false; }
	FGloamTraderOffer& Offer = Offers[Index];
	if (Offer.bSold || !Offer.Item.IsValid() || Hero->FreeCells() <= 0) { return false; }
	const int32 Price = GloamErrands::OfferPrice(Hero->Data(), Offer.Price, Info.IsMooring());
	if (Price > 0 && !Hero->SpendFilings(Price)) { return false; }
	FGloamItem Bought = Offer.Item;
	const bool bBetter = Info.IsMooring() && GloamErrands::Betters(Hero->Data(), Bought);
	if (!Hero->AddItem(Bought)) { Hero->AddFilings(Price); return false; }
	Offer.bSold = true;
	Offer.Item = Bought;
	if (Info.IsMooring()) { Hero->Change([](FGloamHeroSave& Data) { return GloamErrands::NoteBought(Data, true); }); }
	if (UGloamUi* Ui = bBetter ? UGloamUi::Get(this) : nullptr) { Ui->Toast(FText::Format(LOCTEXT("BetterOne", "Marrow has given you the better one: {0}"), FText::FromString(Bought.Name)), GloamGameModeLocal::Amber); }
	GloamRoads::OfferBought(*Hero, Index);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Filings); }
	return true;
}

// ---------------------------------------------------------------- Omens and contracts

void AGloamGameMode::CountOmens(UGloamHero& Hero) const
{
	for (const EGloamOmen Omen : Info.Omens) { Hero.CountContract(EGloamContract::BeatOmen, 1, EGloamSpell::None, Omen); }
	GloamTell::FloorDone(this, Info, Hero.Data());
}

void AGloamGameMode::ContractDone(const FGloamContractState& Contract)
{
	if (!GloamFirsts::IsHere(this, EGloamFirst::Contracts)) { return; }        // Orla pays all the same, once she has told of them
	if (UGloamUi* Ui = UGloamUi::Get(this))
	{
		Ui->Toast(GloamRules::ContractLine(Contract), GloamGameModeLocal::Amber);          // says "done" itself
		Ui->ToastLater(LOCTEXT("ContractWhere", "Orla has something for you at the Mooring"));
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::ContractDone); }
}

void AGloamGameMode::TickOmens(float DeltaTime, AGloamWizard* Wizard)
{
	if (Info.Omens.Num() == 0) { return; }
	Hunger.Tick(*this, *Wizard, DeltaTime);
	if (!Info.HasOmen(EGloamOmen::FloodedFloor) || GloamReactions::IsOn() || (WetClock -= DeltaTime) > 0.f) { return; }     // trial: UGloamWetGround does it
	WetClock = 0.2f;

	// Everything stands in water. Whoever has just been jolted passes it on, once, to the nearest that has not.
	Wetted.RemoveAll([](const TWeakObjectPtr<AGloamFoe>& One) { return !One.IsValid() || !One->IsUp() || !One->IsJolted(); });
	const UGloamSpellCaster* Caster = Wizard->GetCaster();
	if (!Caster) { return; }
	int32 Jumps = 0;
	for (int32 Index = 0; Index < Foes.Num() && Jumps < 4; ++Index)
	{
		AGloamFoe* From = Foes[Index].Get();
		if (!From || !From->IsUp() || !From->IsJolted() || Wetted.Contains(From)) { continue; }
		Wetted.Add(From);
		AGloamFoe* To = nullptr;
		double Best = FMath::Square(double(GloamGameModeLocal::WetJump));
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Foes)
		{
			AGloamFoe* Other = Entry.Get();
			if (!Other || Other == From || !Other->IsUp() || !Other->IsAwake() || Other->IsBuried() || Other->IsJolted()) { continue; }
			const double Far = FVector::DistSquared2D(Other->GetActorLocation(), From->GetActorLocation());
			if (Far < Best) { Best = Far; To = Other; }
		}
		if (!To) { continue; }
		++Jumps;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Beam(From->GetActorLocation() * FVector(1.0, 1.0, 0.2), To->GetActorLocation() * FVector(1.0, 1.0, 0.2), 9.f, 0.2f, EGloamElement::Volt); }
		FGloamHit Hit;
		Hit.Amount = Caster->PowerDamage(0.45f, EGloamElement::Volt);
		Hit.Element = EGloamElement::Volt;
		Hit.Origin = From->GetActorLocation();
		To->TakeHit(Hit, Wizard);                           // may fell it, which may change the list of foes
	}
}

// ---------------------------------------------------------------- Mood

int32 AGloamGameMode::CountAwakeNear(const FVector& At, float Radius) const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Foes)
	{
		const AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsUnaware() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(Radius)) { ++Count; }
	}
	return Count;
}

float AGloamGameMode::GetDanger() const { return bReady ? Danger : 0.f; }

void AGloamGameMode::CountStreak(const FVector& At)
{
	Streak = StreakLeft > 0.f ? Streak + 1 : 1;
	StreakLeft = GloamGameModeLocal::StreakGap;
	if (UGloamHero* Hero = Streak >= 5 ? UGloamGameInstance::HeroOf(this) : nullptr) { Hero->CountContract(EGloamContract::StreakOf, Streak); }
	if (Streak < 5 || (Streak != 5 && Streak % 10 != 0)) { return; }
	const FLinearColor Colour = Streak >= 20 ? FLinearColor(1.f, 0.42f, 0.30f) : GloamGameModeLocal::Amber;
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(FText::Format(LOCTEXT("StreakLine", "{0} in one breath"), Streak), Colour); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Bell, At, FMath::Min(1.9f, 1.3f + 0.02f * Streak)); }
	DropLoose(EGloamPickup::Filings, 1 + Streak / 5 + Info.Floor / 6, At);
	if (Streak >= 10) { DropLoose(EGloamPickup::Mote, 1, At); }
}

void AGloamGameMode::TickMood(float DeltaTime, const AGloamWizard* Wizard)
{
	StreakLeft = FMath::Max(0.f, StreakLeft - DeltaTime);

	// A dodge or a rush goes straight through crates.
	const float Dodge = Wizard->DodgeFraction();
	if (Dodge > LastDodge + 0.2f) { DodgeLeft = 0.32f; }
	LastDodge = Dodge;
	DodgeLeft = FMath::Max(0.f, DodgeLeft - DeltaTime);
	if (Breakables && (DodgeLeft > 0.f || Wizard->IsRushing())) { Breakables->SmashCircle(Wizard->GetActorLocation(), GloamGameModeLocal::DodgeSmash); }

	MoodClock -= DeltaTime;
	if (MoodClock > 0.f) { return; }
	MoodClock = 0.4f;
	const bool bBossUp = GetBoss() != nullptr;
	const float Goal = bBossUp ? 1.f : FMath::Clamp(CountAwakeNear(Wizard->GetActorLocation(), 1800.f) / 9.f, 0.f, 1.f);
	// Up at once, down slowly, so the music does not flutter between two packs.
	Danger = Goal > Danger ? FMath::Min(Goal, Danger + 0.35f) : FMath::Max(Goal, Danger - 0.06f);
	if (Danger < 0.01f) { Danger = 0.f; }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->SetSoundscape(Info.Biome, bBossUp, Danger); }
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING

struct FGloamWorldCommands
{
	static AGloamGameMode* ModeWithHero(UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		if (!Mode || !Game) { return nullptr; }
		if (!Game->GetHero() && !Game->CreateHero(TEXT("Lamplighter"), true)) { return nullptr; }
		return Mode;
	}

	static void RunFloor(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1 || FCString::Atoi(*Args[0]) < 1) { UE_LOG(LogGloam, Display, TEXT("Gloam.Floor <n>, from 1")); return; }
		if (AGloamGameMode* Mode = ModeWithHero(World)) { Mode->StartLoad(FCString::Atoi(*Args[0])); }
	}

	static void RunSeed(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		if (Args.Num() < 1)
		{
			UE_LOG(LogGloam, Display, TEXT("Seed %d on floor %d. Gloam.Seed <n> rebuilds with that seed, Gloam.Seed 0 goes back to normal"), Mode->Info.Seed, Mode->Info.Floor);
			return;
		}
		Mode->ForcedSeed = FCString::Atoi(*Args[0]);
		if (Mode->Info.Floor > 0) { Mode->StartLoad(Mode->Info.Floor); }
	}

	static void RunEvent(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		EGloamEvent Wanted = EGloamEvent::None;
		FString Names;
		const UEnum* Enum = StaticEnum<EGloamEvent>();
		for (int32 Index = 1; Index < GloamCount<EGloamEvent>(); ++Index)
		{
			const FString Name = Enum->GetNameStringByValue(Index);
			Names += TEXT(" ") + Name;
			if (Args.Num() > 0 && Name.Equals(Args[0], ESearchCase::IgnoreCase)) { Wanted = static_cast<EGloamEvent>(Index); }
		}
		if (Wanted == EGloamEvent::None) { UE_LOG(LogGloam, Display, TEXT("Gloam.Event <name>, one of:%s"), *Names); return; }
		Mode->ForcedEvent = Wanted;
		int32 Floor = FMath::Max(1, Mode->Info.Floor);
		if (Floor % GloamConst::BossEvery == 0) { ++Floor; }   // boss floors have no events
		Mode->StartLoad(Floor);
	}

	static void RunReveal(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamGameMode* Mode = AGloamGameMode::Get(World)) { Mode->Info.Seen.Init(true, Mode->Info.Cells.Num()); }
	}

	static void RunDive(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		Mode->DivesLeft = Args.Num() > 0 ? FMath::Max(0, FCString::Atoi(*Args[0])) : 20;
		Mode->DiveClock = 0.f;
		if (Mode->Info.Floor == 0) { Mode->StartLoad(1); }
	}

	// The value named by the first argument; prints the names when there is none. INDEX_NONE for no match.
	static int32 Named(const TArray<FString>& Args, const UEnum* Enum, int32 Count, const TCHAR* Command)
	{
		FString Names;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FString Name = Enum->GetNameStringByValue(Index);
			Names += TEXT(" ") + Name;
			if (Args.Num() > 0 && Name.Equals(Args[0], ESearchCase::IgnoreCase)) { return Index; }
		}
		UE_LOG(LogGloam, Display, TEXT("%s <name>, one of:%s"), Command, *Names);
		return INDEX_NONE;
	}

	static void Again(AGloamGameMode* Mode, bool bNormal)
	{
		int32 Floor = FMath::Max(1, Mode->Info.Floor);
		if (bNormal && Floor % GloamConst::BossEvery == 0) { ++Floor; }
		Mode->StartLoad(Floor);
	}

	static void RunBiome(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		Mode->ForcedBiome = Named(Args, StaticEnum<EGloamBiome>(), GloamCount<EGloamBiome>(), TEXT("Gloam.Biome"));
		Again(Mode, false);
	}

	static void RunStyle(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		Mode->ForcedStyle = Named(Args, StaticEnum<EGloamFloorStyle>(), GloamCount<EGloamFloorStyle>(), TEXT("Gloam.Style"));
		if (Mode->ForcedStyle == GloamIndex(EGloamFloorStyle::Arena) || Mode->ForcedStyle == GloamIndex(EGloamFloorStyle::Mooring)) { Mode->ForcedStyle = INDEX_NONE; }   // these have floors of their own
		Again(Mode, true);
	}

	static void RunBounty(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		if (Args.Num() > 0 && Args[0].Equals(TEXT("done"), ESearchCase::IgnoreCase))
		{
			if (Mode->bReady && Mode->Bounty.Kind != EGloamBounty::None) { Mode->FinishBounty(); }
			return;
		}
		const int32 Wanted = Named(Args, StaticEnum<EGloamBounty>(), GloamCount<EGloamBounty>(), TEXT("Gloam.Bounty done, or Gloam.Bounty"));
		if (Wanted <= 0) { return; }
		Mode->ForcedBounty = static_cast<EGloamBounty>(Wanted);
		Again(Mode, true);
	}

	static void RunSmash(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Mode || !Wizard) { return; }
		const float Radius = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 600.f;
		const double Began = FPlatformTime::Seconds();
		const int32 Broke = Mode->SmashCircle(Wizard->GetActorLocation(), Radius, Wizard);
		UE_LOG(LogGloam, Display, TEXT("Broke %d things in %.2f ms"), Broke, (FPlatformTime::Seconds() - Began) * 1000.0);
	}

	static void RunSecrets(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode || !Mode->bReady || !Mode->Builder) { return; }
		for (int32 Index = 0; Index < Mode->Builder->NumNooks(); ++Index)
		{
			if (Mode->Builder->IsVault(Index)) { Mode->OpenVault(); }
			else { Mode->OpenNook(Index); }
		}
		const FGloamFloorInfo& Info = Mode->Info;
		int32 Cut = 0;
		for (int32 Index = 0; Index < Info.Cells.Num(); ++Index)
		{
			const FIntPoint Cell(Index % Info.Width, Index / Info.Width);
			if (Info.IsOpen(Cell) && Mode->Flow.StepsAt(Cell) == MAX_int32) { ++Cut; }
		}
		// Cells under furniture count as cut off too, so a few are normal.
		UE_LOG(LogGloam, Display, TEXT("%d shut rooms opened, %d open cells hold furniture or cannot be reached"), Mode->Builder->NumNooks(), Cut);
	}

	static bool MoveHero(AGloamGameMode* Mode, const FVector& At)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(Mode);
		FVector Spot;
		if (!Wizard || !Mode->bReady || !Mode->Flow.FindFreeNear(At + FVector(-110.0, -110.0, 0.0), 45.f, Spot)) { return false; }
		Spot.Z = Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		return Wizard->TeleportTo(Spot, Wizard->GetActorRotation(), false, true);
	}

	static void RunShrine(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Mode || !Wizard || !Mode->bReady) { return; }
		if (AGloamUsable* Shrine = Mode->PlaceUsable(EGloamUsable::Shrine, Wizard->GetActorLocation() + Wizard->GetActorForwardVector() * 230.0))
		{
			Shrine->OnUsed.BindUObject(Mode, &AGloamGameMode::OnShrineUsed);
			Shrine->SetLight(FLinearColor(0.35f, 0.85f, 1.f), 32.f, 800.f);
		}
	}

	static void RunCrate(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Mode || !Wizard || !Mode->bReady || !Mode->Breakables) { return; }
		if (Args.Num() > 0 && Args[0].Equals(TEXT("tide"), ESearchCase::IgnoreCase))
		{
			const int32 Seal = Mode->Breakables->TideCrate();
			if (Seal == INDEX_NONE)
			{
				UE_LOG(LogGloam, Display, TEXT("TIDESEAL absent or spent floor %d seed %d"), Mode->Info.Floor, Mode->Info.Seed);
				return;
			}
			const FVector At = Mode->Breakables->SpotOf(Seal);
			if (Args.Num() > 1 && Args[1].Equals(TEXT("smash"), ESearchCase::IgnoreCase))
			{
				Mode->Breakables->SmashCircle(At, 1.f);
				return;
			}
			// Search all sides. A crate may sit against a wall or just behind a
			// second crate. Verify the actual interaction priority at the landing.
			AGloamWizard* Player = AGloamWizard::Find(World);
			if (!Player) { return; }
			for (int32 Try = 0; Try < 16; ++Try)
			{
				const double Angle = 2.0 * UE_DOUBLE_PI * Try / 16;
				FVector Spot = At + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * 133.0;
				double Far = 0.0;
				if (!Mode->Flow.IsFree(Spot, 46.f) || !Mode->IsWalkable(Spot) ||
					Mode->Breakables->FindShut(Spot, 185.f, Far) != Seal) { continue; }
				Spot.Z += Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
				if (!Player->TeleportTo(Spot, Player->GetActorRotation(), false, true) ||
					GloamGameModeLocal::CrateBefore(Mode->Breakables, Player, Mode->NearestUsable(Player)) != Seal) { continue; }
				FText Verb;
				Mode->GetInteractPrompt(Player, Verb);
				UE_LOG(LogGloam, Display, TEXT("TIDESEAL ready floor %d seed %d crate %d verb %s"), Mode->Info.Floor, Mode->Info.Seed, Seal, *Verb.ToString());
				if (Args.Num() > 1 && Args[1].Equals(TEXT("open"), ESearchCase::IgnoreCase)) { Mode->Interact(Player); }
				return;
			}
			UE_LOG(LogGloam, Warning, TEXT("TIDESEAL no approach to crate %d floor %d seed %d"), Seal, Mode->Info.Floor, Mode->Info.Seed);
			return;
		}
		const int32 Crate = Mode->Breakables->NearestLeft(Wizard->GetActorLocation());
		if (Crate == INDEX_NONE) { UE_LOG(LogGloam, Display, TEXT("No shut crate is left on this floor")); return; }
		MoveHero(Mode, Mode->Breakables->SpotOf(Crate));
		if (Args.Num() > 0 && Args[0].Equals(TEXT("open"), ESearchCase::IgnoreCase)) { Mode->Breakables->Open(Crate); }
	}

	static void RunLook(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode || !Mode->Builder) { return; }
		auto Part = [&Args](int32 Index, float Normal) { return Args.IsValidIndex(Index) ? FCString::Atof(*Args[Index]) : Normal; };
		Mode->Builder->Tune(Part(0, 1.f), Part(1, 1.f), Part(2, 1.f), Part(3, 0.f));
		UE_LOG(LogGloam, Display, TEXT("Gloam.Look <fill> <key> <lamps> <exposure>: now %.2f %.2f %.2f %.2f"), Part(0, 1.f), Part(1, 1.f), Part(2, 1.f), Part(3, 0.f));
	}

	static void RunGoto(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const FString Where = Args.Num() > 0 ? Args[0].ToLower() : FString();
		if (!Mode || !Mode->bReady) { return; }
		const FGloamFloorInfo& Info = Mode->Info;
		FVector At = FVector::ZeroVector;
		bool bFound = true;
		if (Where == TEXT("exit")) { At = Info.CellToWorld(Info.Exit); }
		else if (Where == TEXT("event") && Info.EventCell.X >= 0) { At = Info.CellToWorld(Info.EventCell); }
		else if (Where == TEXT("shrine") && Mode->Layout.ShrineCell.X >= 0) { At = Info.CellToWorld(Mode->Layout.ShrineCell); }
		else if (Where == TEXT("chest") && Mode->Layout.ChestCells.Num() > 0) { At = Info.CellToWorld(Mode->Layout.ChestCells[0]); }
		else if (Where == TEXT("hazard") && Mode->Layout.HazardCells.Num() > 0) { At = Info.CellToWorld(Mode->Layout.HazardCells[0]) - FVector(180.0, 180.0, 0.0); }
		else if (Where == TEXT("secret") && Mode->Builder && Mode->Builder->NumNooks() > 0) { At = Mode->Builder->NookWall(0) + Mode->Builder->NookOutward(0) * 260.0; }
		else if (Where == TEXT("mark"))
		{
			TArray<FVector> Marks;
			Mode->GetMarks(Marks);
			bFound = Marks.Num() > 0;
			if (bFound) { At = Marks[0]; }
		}
		else { bFound = false; }
		if (!bFound || !MoveHero(Mode, At)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Goto exit, event, shrine, chest, hazard, secret or mark. This floor may not have every one")); }
	}

	static void RunMooring(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamGameMode* Mode = ModeWithHero(World)) { Mode->GoToMooring(); }
	}

	static void RunTravel(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode || Args.Num() < 1) { UE_LOG(LogGloam, Display, TEXT("Gloam.Travel <floor>: by the bell, so only to the current floor or a fifth floor that was reached")); return; }
		Mode->TravelTo(FCString::Atoi(*Args[0]));
	}

	static void RunRoom(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		Mode->ForcedSet = INDEX_NONE;
		FString Names;
		for (int32 Index = 1; Index < static_cast<int32>(EGloamRoomSet::Count); ++Index)
		{
			const FString Name = GloamLayouts::SetName(static_cast<EGloamRoomSet>(Index));
			Names += TEXT(" ") + Name;
			if (Args.Num() > 0 && Name.Equals(Args[0], ESearchCase::IgnoreCase)) { Mode->ForcedSet = Index; }
		}
		if (Mode->ForcedSet == INDEX_NONE) { UE_LOG(LogGloam, Display, TEXT("Gloam.Room <name>: puts this room near the start of every floor. Nothing ends it. One of:%s"), *Names); return; }
		if (GloamLayouts::LivesIn(static_cast<EGloamRoomSet>(Mode->ForcedSet), Mode->Info.Biome)) { Again(Mode, true); return; }
		for (int32 Biome = 0; Biome < GloamCount<EGloamBiome>(); ++Biome)
		{
			if (!GloamLayouts::LivesIn(static_cast<EGloamRoomSet>(Mode->ForcedSet), static_cast<EGloamBiome>(Biome))) { continue; }
			Mode->ForcedBiome = Biome;
			UE_LOG(LogGloam, Display, TEXT("It is not known here, so the biome changes too. Gloam.Biome ends that"));
			break;
		}
		Again(Mode, true);
	}

	// Walks to the first room that holds the forced set, or to the nearest working part.
	static void RunWorks(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Mode || !Wizard || !Mode->bReady || !Mode->SetPieces) { return; }
		if (Args.Num() > 0 && Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase)) { Mode->SetPieces->SetOffAll(); return; }
		if (Args.Num() > 0 && Args[0].Equals(TEXT("room"), ESearchCase::IgnoreCase))
		{
			for (const FGloamRoom& Room : Mode->Layout.Rooms)
			{
				if (static_cast<int32>(Room.Set) == Mode->ForcedSet) { MoveHero(Mode, Mode->Info.CellToWorld(Room.Centre) - FVector(200.0, 200.0, 0.0)); return; }
			}
			return;
		}
		FVector At;
		EGloamWork Kind = EGloamWork::OilBarrel;
		if (!Mode->SetPieces->FindNear(Wizard->GetActorLocation(), At, Kind)) { UE_LOG(LogGloam, Display, TEXT("Nothing on this floor works, or all of it has been used")); return; }
		UE_LOG(LogGloam, Display, TEXT("%d working parts, the nearest is %s"), Mode->SetPieces->NumWorks(), GloamSetPieces::WorkName(Kind));
		MoveHero(Mode, At);
	}

	static void RunOmen(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		Mode->ForcedOmen = FMath::Max(0, Named(Args, StaticEnum<EGloamOmen>(), GloamCount<EGloamOmen>(), TEXT("Gloam.Omen")));
		Again(Mode, true);
	}

	static void RunBoss(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		const int32 Wanted = Named(Args, StaticEnum<EGloamFoeKind>(), GloamCount<EGloamFoeKind>(), TEXT("Gloam.Boss"));
		const bool bBoss = Wanted != INDEX_NONE && GloamRules::Foe(static_cast<EGloamFoeKind>(Wanted)).bBoss;
		Mode->ForcedBoss = bBoss ? static_cast<EGloamFoeKind>(Wanted) : EGloamFoeKind::Count;
		if (bBoss) { Mode->StartLoad(GloamOmens::NextBossFloor(FMath::Max(1, Mode->Info.Floor))); }
	}

	static void RunArena(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode || !Mode->SetPieces || Args.Num() < 1) { UE_LOG(LogGloam, Display, TEXT("Gloam.Arena <1|2>: changes the arena as at the boss's first or second turn. Gloam.BossStage turns the boss as well")); return; }
		Mode->SetPieces->SetStage(FCString::Atoi(*Args[0]));
	}

	static void RunChampions(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Mode || !Wizard || !Mode->bReady || Mode->Info.IsMooring()) { return; }
		FVector Spot;
		if (!Mode->Flow.FindFreeNear(Wizard->GetActorLocation() + Wizard->GetActorForwardVector() * 700.0, 60.f, Spot)) { return; }
		Mode->Waiting.Empty();
		Mode->QueueChampions(Mode->EventRng, { Mode->Info.WorldToCell(Spot) });
		const TArray<FGloamFoeSpawn> Three = MoveTemp(Mode->Waiting);
		Mode->Waiting.Empty();
		for (const FGloamFoeSpawn& One : Three) { Mode->SpawnFoe(One); }
	}

	static void RunFolk(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode || !Mode->Mooring) { UE_LOG(LogGloam, Display, TEXT("Nobody is here. Gloam.Mooring first")); return; }
		Mode->Mooring->GreetAll(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 5.f);
	}

	static void RunDropLens(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Mode || !Wizard || !Mode->bReady) { return; }
		for (int32 Left = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 20) : 1; Left > 0; --Left) { Mode->DropLens(Wizard->GetActorLocation() + Wizard->GetActorForwardVector() * 250.0); }
	}
};

namespace GloamGameModeLocal
{
	FAutoConsoleCommandWithWorldAndArgs FloorCommand(TEXT("Gloam.Floor"), TEXT("Load a floor: Gloam.Floor <n>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunFloor));
	FAutoConsoleCommandWithWorldAndArgs SeedCommand(TEXT("Gloam.Seed"), TEXT("Use one seed for every floor: Gloam.Seed <n>, 0 ends it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunSeed));
	FAutoConsoleCommandWithWorldAndArgs EventCommand(TEXT("Gloam.Event"), TEXT("Rebuild this floor with an event: Gloam.Event <name>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunEvent));
	FAutoConsoleCommandWithWorldAndArgs RevealCommand(TEXT("Gloam.Reveal"), TEXT("Show the whole map of this floor"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunReveal));
	FAutoConsoleCommandWithWorldAndArgs DiveCommand(TEXT("Gloam.Dive"), TEXT("Go down n floors by itself and log the memory used: Gloam.Dive <n>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunDive));
	FAutoConsoleCommandWithWorldAndArgs BiomeCommand(TEXT("Gloam.Biome"), TEXT("Use one biome for every floor: Gloam.Biome <name>, nothing ends it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunBiome));
	FAutoConsoleCommandWithWorldAndArgs StyleCommand(TEXT("Gloam.Style"), TEXT("Use one floor shape: Gloam.Style <name>, nothing ends it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunStyle));
	FAutoConsoleCommandWithWorldAndArgs BountyCommand(TEXT("Gloam.Bounty"), TEXT("Rebuild this floor with a side goal: Gloam.Bounty <name>, or finish it: Gloam.Bounty done"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunBounty));
	FAutoConsoleCommandWithWorldAndArgs SmashCommand(TEXT("Gloam.Smash"), TEXT("Break everything around the hero: Gloam.Smash <radius>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunSmash));
	FAutoConsoleCommandWithWorldAndArgs SecretsCommand(TEXT("Gloam.Secrets"), TEXT("Open all shut rooms of this floor"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunSecrets));
	FAutoConsoleCommandWithWorldAndArgs ShrineCommand(TEXT("Gloam.Shrine"), TEXT("Put a shrine in front of the hero"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunShrine));
	FAutoConsoleCommandWithWorldAndArgs CrateCommand(TEXT("Gloam.Crate"), TEXT("Go to a shut crate. Gloam.Crate [open] or Gloam.Crate tide [open|smash]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunCrate));
	FAutoConsoleCommandWithWorldAndArgs LookCommand(TEXT("Gloam.Look"), TEXT("Try other light: Gloam.Look <fill> <key> <lamps> <exposure>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunLook));
	FAutoConsoleCommandWithWorldAndArgs GotoCommand(TEXT("Gloam.Goto"), TEXT("Move the hero: Gloam.Goto exit|event|shrine|chest|hazard|secret"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunGoto));
	FAutoConsoleCommandWithWorldAndArgs MooringCommand(TEXT("Gloam.Mooring"), TEXT("Go to the Mooring"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunMooring));
	FAutoConsoleCommandWithWorldAndArgs TravelCommand(TEXT("Gloam.Travel"), TEXT("Take the bell to a floor: Gloam.Travel <n>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunTravel));
	FAutoConsoleCommandWithWorldAndArgs RoomCommand(TEXT("Gloam.Room"), TEXT("Have one kind of room on every floor: Gloam.Room <name>, nothing ends it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunRoom));
	FAutoConsoleCommandWithWorldAndArgs WorksCommand(TEXT("Gloam.Works"), TEXT("Go to the nearest thing that works: Gloam.Works, to the forced room: Gloam.Works room, set all off: Gloam.Works all"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunWorks));
	FAutoConsoleCommandWithWorldAndArgs OmenCommand(TEXT("Gloam.Omen"), TEXT("Have one omen on every floor: Gloam.Omen <name>, nothing ends it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunOmen));
	FAutoConsoleCommandWithWorldAndArgs BossCommand(TEXT("Gloam.Boss"), TEXT("Go to the next boss floor with this boss: Gloam.Boss <name>, nothing ends it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunBoss));
	FAutoConsoleCommandWithWorldAndArgs ArenaCommand(TEXT("Gloam.Arena"), TEXT("Change the arena without the boss: Gloam.Arena <1|2>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunArena));
	FAutoConsoleCommandWithWorldAndArgs ChampionsCommand(TEXT("Gloam.ChampionPack"), TEXT("A pack of champions as a floor rolls it, before the hero"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunChampions));
	FAutoConsoleCommandWithWorldAndArgs FolkCommand(TEXT("Gloam.Folk"), TEXT("Everybody at the Mooring says something: Gloam.Folk <seconds between them>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunFolk));
	FAutoConsoleCommandWithWorldAndArgs DropLensCommand(TEXT("Gloam.DropLens"), TEXT("Drop lenses as loot: Gloam.DropLens <n>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamWorldCommands::RunDropLens));
}

#endif

#undef LOCTEXT_NAMESPACE
