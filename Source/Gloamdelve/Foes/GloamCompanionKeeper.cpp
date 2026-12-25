#include "Foes/GloamCompanionKeeper.h"

#include "Foes/GloamCompanion.h"
#include "Foes/GloamCompanyKeeper.h"
#include "Foes/GloamFoeHand.h"
#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamTrust.h"
#include "Ui/GloamTalkWait.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamGround.h"
#include "World/GloamHazards.h"
#include "World/GloamMooring.h"
#include "World/GloamUsable.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Stats/Stats.h"

#define LOCTEXT_NAMESPACE "GloamCompanionKeeper"

namespace GloamCompanionKeeperLocal
{
	constexpr float StreakGap = 4.f;
	constexpr int32 StreakAt = 10;
	constexpr int32 SmashAt = 6;
	constexpr uint8 MostOfOne = 3;             // times that one thing counts on a floor: twelve chests are not twelve reasons
	constexpr float StillSeconds = 4.f;
	constexpr int32 HonestFight = 8;           // foes felled before a floor without harm is worth something
	constexpr float CaptionSeconds = 4.5f;
	constexpr float QuietBefore = 25.f;        // out of a fight, before somebody says something about nothing

	const FName ShockName(TEXT("Shock"));
	const FLinearColor Warm(1.f, 0.80f, 0.45f);
	const FLinearColor Cold(0.62f, 0.66f, 0.74f);

	EGloamCompanion LookedAt = EGloamCompanion::None;

	FText Short(EGloamCompanion Who) { return GloamCompanions::Row(Who).Short; }
}

// ---------------------------------------------------------------- Places

bool GloamCompanionPlaces::Sits(EGloamCompanion Who) { return Who == EGloamCompanion::Wenna || Who == EGloamCompanion::Corvin; }

FTransform GloamCompanionPlaces::PlaceAt(EGloamCompanion Who)
{
	const auto By = [](double X, double Y, float Yaw) { return FTransform(FRotator(0.f, Yaw, 0.f), FVector(X, Y, 0.0)); };
	// The first three seats belong to the other heroes of this player.
	const TArray<FTransform> Seats = GloamMooring::Seats();
	switch (Who)
	{
	case EGloamCompanion::Wenna:   return Seats.IsValidIndex(3) ? Seats[3] : By(-222.0, 104.0, 335.f);
	case EGloamCompanion::Corvin:  return Seats.IsValidIndex(4) ? Seats[4] : By(104.0, -222.0, 115.f);
	case EGloamCompanion::Isolt:   return By(-300.0, -190.0, 32.f);           // she does not sit on anything that stands on a floor
	case EGloamCompanion::Biscuit: return By(1430.0, -1130.0, 150.f);
	case EGloamCompanion::Young:   return By(1180.0, -1230.0, 135.f);
	default:                       return By(1330.0, -1390.0, 140.f);
	}
}

FTransform GloamCompanionPlaces::HomeAt(EGloamCompanion Who)
{
	const auto By = [](double X, double Y, float Yaw) { return FTransform(FRotator(0.f, Yaw, 0.f), FVector(X, Y, 0.0)); };
	switch (Who)
	{
	case EGloamCompanion::Wenna:   return By(760.0, 1540.0, 250.f);
	case EGloamCompanion::Isolt:   return By(-1190.0, 1480.0, 290.f);
	case EGloamCompanion::Corvin:  return By(1540.0, 640.0, 195.f);
	case EGloamCompanion::Biscuit: return By(1560.0, -1290.0, 160.f);
	case EGloamCompanion::Young:   return By(1180.0, -1560.0, 100.f);
	default:                       return By(1470.0, -1560.0, 140.f);
	}
}

FName GloamCompanionPlaces::HomeMesh(EGloamCompanion Who)
{
	switch (Who)
	{
	case EGloamCompanion::Wenna:   return TEXT("SM_Home_Wenna");
	case EGloamCompanion::Isolt:   return TEXT("SM_Home_Isolt");
	case EGloamCompanion::Corvin:  return TEXT("SM_Home_Corvin");
	case EGloamCompanion::Biscuit: return TEXT("SM_Home_Biscuit");
	case EGloamCompanion::OldNan:  return TEXT("SM_Home_Nan");
	case EGloamCompanion::Young:   return TEXT("SM_Home_Young");
	default:                       return NAME_None;
	}
}

float GloamCompanionPlaces::HomeRadius(EGloamCompanion Who)
{
	switch (Who)
	{
	case EGloamCompanion::Wenna:   return 160.f;
	case EGloamCompanion::Isolt:   return 165.f;
	case EGloamCompanion::Corvin:  return 140.f;
	case EGloamCompanion::Biscuit: return 85.f;
	case EGloamCompanion::Young:   return 110.f;
	default:                       return 125.f;
	}
}

EGloamCompanion GloamCompanionPlaces::WhoWaits(const FGloamHeroSave& Hero, const FGloamFloorInfo& Info, bool bWater)
{
	using namespace GloamCompanions;
	if (Info.bBossFloor || Info.IsMooring() || Info.Floor <= 0) { return EGloamCompanion::None; }
	if (Info.Floor >= WennaFrom && !Known(Hero, EGloamCompanion::Wenna)) { return EGloamCompanion::Wenna; }
	if (Info.Floor >= IsoltFrom && (bWater || Info.Floor >= IsoltAnywhereFrom) && !Known(Hero, EGloamCompanion::Isolt)) { return EGloamCompanion::Isolt; }
	return EGloamCompanion::None;                           // Corvin comes from a priest that falls, the animals come home
}

bool GloamCompanionPlaces::PickWaitingCell(const FGloamFloorInfo& Info, TFunctionRef<bool(const FIntPoint&)> Fits, FIntPoint& Out)
{
	TArray<TPair<int32, FIntPoint>> Found;
	int32 Furthest = 0;
	for (int32 Y = 0; Y < Info.Height; ++Y)
	{
		for (int32 X = 0; X < Info.Width; ++X)
		{
			const FIntPoint Cell(X, Y);
			if (!Info.Cells.IsValidIndex(Info.ToIndex(Cell)) || Info.Cells[Info.ToIndex(Cell)] != EGloamCell::Room) { continue; }
			if (Cell == Info.Start || Cell == Info.Exit || Cell == Info.EventCell || Info.Secrets.Contains(Cell) || !Fits(Cell)) { continue; }
			const int32 Far = FMath::Abs(X - Info.Start.X) + FMath::Abs(Y - Info.Start.Y);
			Furthest = FMath::Max(Furthest, Far);
			Found.Emplace(Far, Cell);
		}
	}
	// Not round the first corner.
	Found.RemoveAll([Furthest](const TPair<int32, FIntPoint>& Each) { return Each.Key * 5 < Furthest * 2 || Each.Key < 2; });
	if (Found.Num() == 0) { return false; }
	// The same floor puts them in the same place, whatever was rolled before.
	FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Info.Seed), GetTypeHash(Info.Floor * 7919 + 65))));
	Out = Found[Rng.RandRange(0, Found.Num() - 1)].Value;
	return true;
}

AGloamCompanionHome::AGloamCompanionHome()
{
	PrimaryActorTick.bCanEverTick = false;
	Look = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Look"));
	Look->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Look);
}

void AGloamCompanionHome::Dress(FName Mesh)
{
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Look, Mesh); }
	// Nobody walks through a wall, but neither the aim nor the camera stops at it.
	Look->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Look->SetCollisionObjectType(ECC_WorldStatic);
	Look->SetCollisionResponseToAllChannels(ECR_Block);
	Look->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Look->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

// ---------------------------------------------------------------- Life

UGloamCompanionKeeper* UGloamCompanionKeeper::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGloamCompanionKeeper>() : nullptr;
}

bool UGloamCompanionKeeper::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UGloamCompanionKeeper::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamCompanionKeeper, STATGROUP_Tickables); }

void UGloamCompanionKeeper::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Waiting.Reserve(32);
	Hearing = GloamDeeds::OnDeed().AddUObject(this, &UGloamCompanionKeeper::Heard);
}

void UGloamCompanionKeeper::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(Hearing);
	if (UGloamHarbour* Harbour = UGloamHarbour::Get(this)) { Harbour->OnStage.RemoveAll(this); }
	Super::Deinitialize();
}

UGloamHero* UGloamCompanionKeeper::Hero() const { return UGloamGameInstance::HeroOf(this); }

AGloamGameMode* UGloamCompanionKeeper::Mode() const { return AGloamGameMode::Get(this); }

EGloamCompanion UGloamCompanionKeeper::Beside() const
{
	const AGloamCompanion* Friend = AGloamCompanion::With(this);
	return Friend ? Friend->GetWho() : EGloamCompanion::None;
}

EGloamCompanion& UGloamCompanionKeeper::LookingAt() { return GloamCompanionKeeperLocal::LookedAt; }

bool UGloamCompanionKeeper::MayChoose() const
{
	const AGloamGameMode* Game = Mode();
	return Game && Game->IsFloorReady() && Game->IsAtMooring();
}

void UGloamCompanionKeeper::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Waiting.Num() > 0)
	{
		// Judging may cause a new deed, so the list is taken away first. Swapped, not copied: both keep their memory.
		static TArray<FTold> Now;
		Now.Reset();
		Swap(Now, Waiting);
		for (const FTold& Told : Now) { Judge(Told); }
	}
	const AGloamGameMode* Game = Mode();
	AGloamWizard* Me = AGloamWizard::Find(this);
	if (!Game || !Game->IsFloorReady() || !Me || !Hero()) { return; }
	if (bArrives)
	{
		bArrives = bAside = false;
		Arrive();
	}
	if (bAside)
	{
		bAside = false;
		if (GloamCompanions::Known(Hero()->Data(), Hero()->Data().With)) { BringAlong(Hero()->Data().With); }
	}
	TalkRest = FMath::Max(TalkRest - DeltaTime, 0.f);
	TickLikes(DeltaTime, *Me);
	TickGift(DeltaTime, *Me);
	TickFight(DeltaTime);
	if (PriestDelay >= 0.f)
	{
		PriestDelay -= DeltaTime;
		if (PriestDelay < 0.f && !GloamCompanions::Known(Hero()->Data(), EGloamCompanion::Corvin))
		{
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Motes(EGloamMote::Smoke, PriestAt + FVector(0.0, 0.0, 60.0), FVector::UpVector, 24, 130.f, 0.8f, 1.8f);
				Fx->Cue(EGloamCue::LampLit, PriestAt, 0.8f);
			}
			Wait(EGloamCompanion::Corvin, PriestAt);
		}
	}
}

// ---------------------------------------------------------------- What it hears

void UGloamCompanionKeeper::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	if (World != GetWorld()) { return; }
	if (Deed.What == EGloamDeed::FloorEntered || Deed.What == EGloamDeed::HarbourEntered) { bArrives = true; }
	FTold Told;
	Told.Deed = Deed;
	if (Deed.What == EGloamDeed::FloorDone)
	{
		// Counted now: in a moment they are gone with their floor.
		if (const AGloamGameMode* Game = Mode())
		{
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Game->GetFoes())
			{
				const AGloamFoe* Foe = Entry.Get();
				if (Foe && Foe->IsUp() && Foe->IsElite() && Foe->IsAwake()) { ++Told.Standing; }
			}
		}
	}
	if (Waiting.Num() < 256) { Waiting.Add(Told); }
}

void UGloamCompanionKeeper::Judge(const FTold& Told)
{
	using namespace GloamCompanionKeeperLocal;
	using EWhat = EGloamCompanionLikes;
	const FGloamDeed& Deed = Told.Deed;
	const AGloamGameMode* Game = Mode();
	const FGloamFloorInfo* Info = Game ? &Game->GetFloorInfo() : nullptr;
	const AGloamWizard* Me = AGloamWizard::Find(this);
	switch (Deed.What)
	{
	case EGloamDeed::FinishingMove: Like(EWhat::FinishingMove); break;
	case EGloamDeed::SecretFound:   Like(EWhat::Secret); break;
	case EGloamDeed::ChestOpened:   Like(EWhat::Chest); break;
	case EGloamDeed::ShrineUsed:    Like(EWhat::Shrine); break;
	case EGloamDeed::ErrandEnded:   Like(EWhat::ErrandEnded); break;
	case EGloamDeed::Reaction:
		if (Deed.Id == ShockName)
		{
			Like(EWhat::WaterReaction);
			if (Deed.Count >= 5) { Like(EWhat::VoltStorm); }
		}
		break;
	case EGloamDeed::TonicDrunk:    if (++Tonics > 2) { Like(EWhat::ManyTonics); } break;
	case EGloamDeed::Dodge:         if (++Dodges == 31) { Like(EWhat::ManyDodges); } break;
	case EGloamDeed::HarmTaken:     bHarmed = true; break;
	case EGloamDeed::ThingSmashed:
		if (++Smashed % SmashAt == 0) { Like(EWhat::Smashing); }
		if (Info && Me)
		{
			// What stands about a trader, a bench or a smuggler belongs to somebody, and so does everything at home.
			const bool bTheirs = Info->Event == EGloamEvent::TraderBarge || Info->Event == EGloamEvent::TinkersBench || Info->Event == EGloamEvent::Smuggler;
			if (Info->IsMooring() || (bTheirs && FVector::DistSquared2D(Me->GetActorLocation(), Info->CellToWorld(Info->EventCell)) < FMath::Square(900.0)))
			{
				Like(EWhat::HarbourThingBroken);
			}
		}
		break;
	case EGloamDeed::FoeFell:
		++Felled;
		Streak = StreakLeft > 0.f ? Streak + 1 : 1;
		StreakLeft = StreakGap;
		if (Streak % StreakAt == 0) { Like(EWhat::LongStreak); }
		if (Deed.Foe == EGloamFoeKind::WickPriest && Info && Info->Floor >= GloamCompanions::CorvinFrom && !Info->bBossFloor)
		{
			++Priests;
			const UGloamHero* Mine = Hero();
			const UGloamGameInstance* Owner = UGloamGameInstance::Get(this);
			if ((Deed.bLeader || Deed.bElite || Priests >= 2) && PriestDelay < 0.f && !Waits.IsValid() && Mine && !(Owner && Owner->IsLent())
				&& !GloamCompanions::Known(Mine->Data(), EGloamCompanion::Corvin))
			{
				PriestAt = GloamKitLib::Flat(Deed.At);
				PriestDelay = 1.4f;
			}
		}
		break;
	case EGloamDeed::FloorDone:
		if (Info && Info->Road == EGloamRoad::Trader) { Like(EWhat::TradersRoad); }
		if (Told.Standing > 0) { Like(EWhat::EliteLeft); }
		if (!bHarmed && Felled >= HonestFight) { Like(EWhat::NoHarmTaken); }
		break;
	default: break;
	}
}

void UGloamCompanionKeeper::Like(EGloamCompanionLikes What)
{
	using namespace GloamCompanionKeeperLocal;
	static_assert(static_cast<int32>(EGloamCompanionLikes::Count) <= 32, "Judged has a place for each");
	UGloamHero* Mine = Hero();
	const EGloamCompanion Who = Beside();
	const FGloamCompanionLike* Why = GloamCompanions::Judge(Who, What);
	uint8& Times = Judged[static_cast<int32>(What)];
	if (!Mine || !Why || Times >= MostOfOne || !GloamCompanions::Known(Mine->Data(), Who)) { return; }
	++Times;
	const int32 OpenBefore = GloamCompanions::SkillsOpen(Mine->Data(), Who);
	const bool bGiftBefore = GloamCompanions::HasGift(Mine->Data(), Who);
	UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	const float Animals = Harbour ? GloamHarbour::AnimalLiking(Harbour->Data()) : 1.f;
	float Moved = 0.f;
	Mine->Change([this, Who, Why, Animals, &Moved](FGloamHeroSave& Save)
	{
		Moved = GloamCompanions::LikeOnFloor(Save, Who, Why->By, Animals, Spent);
		return Moved != 0.f;
	});
	if (Moved != 0.f) { Celebrate(Who, OpenBefore, bGiftBefore, Moved); }
}

void UGloamCompanionKeeper::Celebrate(EGloamCompanion Who, int32 OpenBefore, bool bGiftBefore, float Moved)
{
	using namespace GloamCompanionKeeperLocal;
	UGloamHero* Mine = Hero();
	if (!Mine) { return; }
	UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	AGloamCompanion* Friend = AGloamCompanion::With(this);
	if (Friend)
	{
		Friend->Regear();
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const FVector Over = Friend->GetActorLocation() + FVector(0.0, 0.0, AGloamCompanion::HalfHeight(Who) + 20.0);
			if (Moved > 0.f) { Fx->Motes(EGloamMote::Star, Over, FVector::UpVector, 5, 90.f, 0.5f, 1.f, Warm); }
			else { Fx->Motes(EGloamMote::Smoke, Over, FVector::UpVector, 4, 40.f, 0.4f, 0.8f, Cold); }
		}
	}
	UGloamUi* Ui = UGloamUi::Get(this);
	UGloamFx* Heard = UGloamFx::Get(this);
	const FGloamCompanionRow& R = GloamCompanions::Row(Who);
	const int32 OpenNow = GloamCompanions::SkillsOpen(Mine->Data(), Who);
	if (!bGiftBefore && GloamCompanions::HasGift(Mine->Data(), Who))
	{
		if (Harbour) { Harbour->RefreshLasting(); }
		if (Heard) { Heard->CueUi(EGloamCue::TakeGrand); }
		if (Ui) { Ui->Toast(FText::Format(LOCTEXT("GiftToast", "{0} gives you {1}. {2}"), R.Short, R.GiftName, R.Gift), Warm); }
		Speak(EGloamCompanionTalk::Keepsake, true);
		if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
	}
	else if (OpenNow > OpenBefore)
	{
		if (Heard) { Heard->CueUi(EGloamCue::MasteryGained); }
		if (Ui) { Ui->Toast(FText::Format(LOCTEXT("SkillToast", "{0} trusts you. New: {1}"), R.Short, R.Skills[OpenNow - 1].Name), Warm); }
		Speak(OpenNow >= 3 ? EGloamCompanionTalk::SkillThree : EGloamCompanionTalk::SkillTwo, true);
	}
	else { Speak(Moved > 0.f ? EGloamCompanionTalk::Liked : EGloamCompanionTalk::Disliked, false); }
}

// ---------------------------------------------------------------- Words

bool UGloamCompanionKeeper::Speak(EGloamCompanionTalk When, bool bNow)
{
	using namespace GloamCompanionKeeperLocal;
	if (!bNow && TalkRest > 0.f) { return false; }
	const AGloamGameMode* Game = Mode();
	UGloamUi* Ui = UGloamUi::Get(this);
	AGloamCompanion* Friend = AGloamCompanion::With(this);
	if (!Friend) { Friend = Waits.Get(); }
	// While a boss is awake every eye belongs to the marks on the floor.
	if (!Game || !Ui || !Friend || Game->GetBoss() || (!bNow && Ui->IsPlayBlocked())) { return false; }
	// "Look out" is worth nothing any more once the fight is over, and in it nobody can read. The voice is enough.
	if (!bNow && (When == EGloamCompanionTalk::HeroLow || When == EGloamCompanionTalk::Down || When == EGloamCompanionTalk::Up) && GloamTalkWait::IsFight(this))
	{
		Friend->Say(EGloamVoice::Idle);
		TalkRest = 12.f;
		return true;
	}
	const EGloamCompanion Who = Friend->GetWho();
	const int32 Count = GloamCompanions::LineCount(Who, When);
	if (Count == 0) { return false; }
	int32 Pick = FMath::RandRange(0, Count - 1);
	const int32 Key = static_cast<int32>(When) * 100;
	if (Count > 1 && Key + Pick == LastLine) { Pick = (Pick + 1) % Count; }      // not the same twice running
	LastLine = Key + Pick;
	Ui->Caption(Short(Who), GloamCompanions::Line(Who, When, Pick));
	Friend->Speak(CaptionSeconds);
	Friend->Say(EGloamVoice::Idle);
	TalkRest = GloamCompanions::TalkEvery;
	return true;
}

bool UGloamCompanionKeeper::Tell(EGloamCompanion Who, const FText& Line, bool bNow)
{
	using namespace GloamCompanionKeeperLocal;
	const AGloamGameMode* Game = Mode();
	UGloamUi* Ui = UGloamUi::Get(this);
	if (!Game || !Ui || Line.IsEmpty() || Game->GetBoss() || (!bNow && (TalkRest > 0.f || Ui->IsPlayBlocked()))) { return false; }
	Ui->Caption(Short(Who), Line);
	AGloamCompanion* Friend = AGloamCompanion::With(this);
	if (Friend && Friend->GetWho() == Who)
	{
		Friend->Speak(CaptionSeconds);
		Friend->Say(EGloamVoice::Idle);
	}
	TalkRest = FMath::Max(TalkRest, 12.f);                  // whatever else wants to be said waits for a breath
	return true;
}

void UGloamCompanionKeeper::Vacate(EGloamCompanion Who)
{
	if (AGloamCompanion* Friend = Bodies.FindRef(Who).Get()) { Friend->Destroy(); }
	Bodies.Remove(Who);
	RefreshVerbs();
}

void UGloamCompanionKeeper::SpeakNow(EGloamCompanionTalk When)
{
	TalkRest = 0.f;
	Speak(When, true);
}

void UGloamCompanionKeeper::OnDown(AGloamCompanion& Friend, bool bDown)
{
	bLeftDown = false;
	Speak(bDown ? EGloamCompanionTalk::Down : EGloamCompanionTalk::Up, false);
	if (!bDown) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::HeartBeat, Friend.GetActorLocation()); }
	if (UGloamUi* Ui = UGloamUi::Get(this))
	{
		Ui->Toast(FText::Format(LOCTEXT("DownToast", "{0} is down. Stand close for two seconds to help."), GloamCompanionKeeperLocal::Short(Friend.GetWho())), GloamCompanionKeeperLocal::Cold);
	}
}

void UGloamCompanionKeeper::TickLikes(float DeltaTime, const AGloamWizard& Me)
{
	using namespace GloamCompanionKeeperLocal;
	using EWhat = EGloamCompanionLikes;
	StreakLeft = FMath::Max(StreakLeft - DeltaTime, 0.f);
	AGloamCompanion* Friend = AGloamCompanion::With(this);
	if (!Friend) { return; }
	const UGloamSpellCaster* Caster = Me.GetCaster();
	const bool bFight = Caster && Caster->InFight();

	StoodFor = bFight && Me.IsUp() && Me.GetVelocity().SizeSquared2D() < FMath::Square(20.0) ? StoodFor + DeltaTime : 0.f;
	if (StoodFor > StillSeconds)
	{
		StoodFor = -10.f;                                   // not again at once
		Like(EWhat::StoodStill);
	}
	if (!bLeftDown && !Friend->IsUp() && Friend->DownLeft() < GloamCompanions::DownSeconds - 25.f && Friend->DownLeft() > 0.f)
	{
		bLeftDown = true;
		Like(EWhat::LeftDown);
	}
	// It takes several burns before somebody holds it against you.
	if (Friend->GetSinged() >= SeenSinged + 3) { SeenSinged = Friend->GetSinged(); Like(EWhat::Fire); }
	if (Friend->GetJolted() >= SeenJolted + 3) { SeenJolted = Friend->GetJolted(); Like(EWhat::VoltStorm); }

	if (FirstLine > 0.f)
	{
		FirstLine -= DeltaTime;
		if (FirstLine <= 0.f)
		{
			const AGloamGameMode* Game = Mode();
			Speak(Game && Game->GetFloorInfo().bBossFloor ? EGloamCompanionTalk::Boss : EGloamCompanionTalk::Floor, false);
		}
	}
	QuietFor = bFight ? 0.f : QuietFor + DeltaTime;
	if (QuietFor > QuietBefore)
	{
		QuietFor = -FMath::FRandRange(50.f, 110.f);
		// Round six has better ones, about what is there; the old lines fill the gaps.
		if (!UGloamCompanyKeeper::SaidLately(this)) { Speak(EGloamCompanionTalk::Quiet, false); }
	}
	const bool bLow = Me.IsUp() && Me.HealthFraction() < 0.25f;
	if (bLow && !bLowSaid) { bLowSaid = Speak(EGloamCompanionTalk::HeroLow, false) || TalkRest > 0.f; }
	else if (Me.HealthFraction() > 0.6f) { bLowSaid = false; }
}

// Corvin's lamp. It burns for the hero whether he is there or not.
void UGloamCompanionKeeper::TickGift(float DeltaTime, AGloamWizard& Me)
{
	const UGloamSpellCaster* Caster = Me.GetCaster();
	if (!Me.IsUp() || !Caster || Caster->InFight() || Me.HealthFraction() >= 1.f)
	{
		GiftClock = 0.f;
		return;
	}
	GiftClock += DeltaTime;
	if (GiftClock < GloamCompanions::CorvinEvery) { return; }
	GiftClock = 0.f;
	if (GloamCompanions::HasGift(Hero()->Data(), EGloamCompanion::Corvin)) { Me.Heal(Me.GetMaxHealth() * GloamCompanions::CorvinMend); }
}

// ---------------------------------------------------------------- Arriving

void UGloamCompanionKeeper::Watch(AGloamCompanion* Friend)
{
	if (!Friend) { return; }
	Friend->OnDown.RemoveAll(this);
	Friend->OnDown.AddUObject(this, &UGloamCompanionKeeper::OnDown);
	SeenSinged = Friend->GetSinged();
	SeenJolted = Friend->GetJolted();
}

AGloamCompanion* UGloamCompanionKeeper::BringAlong(EGloamCompanion Who)
{
	const AGloamGameMode* Game = Mode();
	const AGloamWizard* Me = AGloamWizard::Find(this);
	if (!Game || !Me) { return nullptr; }
	const FVector Home = GloamKitLib::FeetOf(Me);
	const FVector Ahead = Me->GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Place = Game->ClampToFloor(Home, Home - FRotator(0.f, 35.f, 0.f).RotateVector(Ahead) * 170.0);
	AGloamCompanion* Friend = AGloamCompanion::Bring(GetWorld(), Who, AGloamCompanion::EPost::Along, Place, static_cast<float>(Ahead.Rotation().Yaw));
	Watch(Friend);
	return Friend;
}

void UGloamCompanionKeeper::Arrive()
{
	Spent = 0.f;
	FMemory::Memzero(Judged, sizeof(Judged));
	Tonics = Dodges = Smashed = Felled = Streak = Priests = 0;
	StreakLeft = StoodFor = 0.f;
	bHarmed = bLeftDown = bLowSaid = false;
	PriestDelay = -1.f;
	QuietFor = 0.f;
	FirstLine = 6.f;
	TrialFor = -1.f;
	Trial.Reset();
	Bodies.Reset();
	Talks.Reset();
	Waits.Reset();
	WaitsTalk.Reset();

	const UGloamHero* Mine = Hero();
	const AGloamGameMode* Game = Mode();
	const EGloamCompanion With = Mine->Data().With;
	if (GloamTrust::IsHere(Mine->Data(), With)) { BringAlong(With); }
	if (Game->IsAtMooring())
	{
		SettleHarbour(true);
		return;
	}
	const FGloamFloorInfo& Info = Game->GetFloorInfo();
	if (Info.Omens.Num() > 0) { Like(EGloamCompanionLikes::Omens); }
	if (Info.Biome == EGloamBiome::BoilerDeeps) { Like(EGloamCompanionLikes::BoilerDeeps); }
	PlanMeeting();
}

// ---------------------------------------------------------------- Meeting them

void UGloamCompanionKeeper::PlanMeeting()
{
	// A lent hero of Today's Dive has no friends to find: what it is told is forgotten with it.
	const UGloamGameInstance* Owner = UGloamGameInstance::Get(this);
	if (Owner && Owner->IsLent()) { return; }
	AGloamGameMode* Game = Mode();
	const FGloamFloorInfo& Info = Game->GetFloorInfo();
	const FGloamHeroSave& Save = Hero()->Data();
	const UGloamWetGround* Ground = UGloamWetGround::Get(this);
	const auto IsWet = [Ground, &Info](const FIntPoint& Cell) { return Ground && Ground->IsWetAt(Info.CellToWorld(Cell), false); };
	const auto IsAlone = [Game, &Info](const FIntPoint& Cell)
	{
		// Nobody waits to be talked to in the middle of a sleeping pack.
		const FVector At = Info.CellToWorld(Cell);
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Game->GetFoes())
		{
			const AGloamFoe* Foe = Entry.Get();
			if (Foe && Foe->IsUp() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(750.0)) { return false; }
		}
		return true;
	};
	FIntPoint Cell;
	const bool bWater = GloamCompanionPlaces::PickWaitingCell(Info, [&IsWet](const FIntPoint& Each) { return IsWet(Each); }, Cell);
	const EGloamCompanion Who = GloamCompanionPlaces::WhoWaits(Save, Info, bWater);
	if (Who == EGloamCompanion::None) { return; }
	const bool bWantsWater = Who == EGloamCompanion::Isolt && bWater;
	if (!GloamCompanionPlaces::PickWaitingCell(Info, [&IsWet, &IsAlone, bWantsWater](const FIntPoint& Each) { return IsAlone(Each) && (!bWantsWater || IsWet(Each)); }, Cell)
		&& !GloamCompanionPlaces::PickWaitingCell(Info, [&IsWet, bWantsWater](const FIntPoint& Each) { return !bWantsWater || IsWet(Each); }, Cell)) { return; }
	const FVector At = Info.CellToWorld(Cell);
	if (Who == EGloamCompanion::Isolt && !bWater) { UGloamWetGround::PuddleLaidAt(this, At, 220.f, 600.f, EGloamElement::Brine, false); }
	Wait(Who, At);
	UE_LOG(LogGloam, Log, TEXT("COMPANION %s waits in cell %d,%d of floor %d"), *GloamCompanions::Row(Who).Short.ToString(), Cell.X, Cell.Y, Info.Floor);
}

AGloamCompanion* UGloamCompanionKeeper::Wait(EGloamCompanion Who, const FVector& At)
{
	AGloamGameMode* Game = Mode();
	if (!Game || Waits.IsValid()) { return nullptr; }
	FVector Spot = At;
	Game->Flow.FindFreeNear(At, 60.f, Spot);
	Spot.Z = 0.0;
	AGloamCompanion* Friend = AGloamCompanion::Bring(GetWorld(), Who, AGloamCompanion::EPost::Waits, Spot, GloamConst::CameraYaw + 180.f);
	AGloamUsable* Talk = Friend ? Game->PlaceUsable(EGloamUsable::Folk, Spot) : nullptr;
	if (!Talk)
	{
		if (Friend) { Friend->Destroy(); }
		return nullptr;
	}
	Talk->OnUsed.BindUObject(this, &UGloamCompanionKeeper::OnTalk, Who);
	Talk->SetVerb(GloamCompanions::Row(Who).bAnimal ? FText::Format(LOCTEXT("VerbPet", "Hold out a hand to {0}"), GloamCompanions::Row(Who).Short)
		: LOCTEXT("VerbStranger", "Talk to the stranger"));
	Talk->SetLight(FLinearColor(1.f, 0.78f, 0.45f), 26.f, 800.f);       // seen from the door of the room
	Waits = Friend;
	WaitsTalk = Talk;
	return Friend;
}

void UGloamCompanionKeeper::OnTalk(AGloamUsable* Thing, AGloamWizard* Wizard, EGloamCompanion Who)
{
	UGloamHero* Mine = Hero();
	AGloamCompanion* Friend = Waits.Get();
	if (!Mine || !Friend || Friend->GetWho() != Who) { return; }
	if (Thing)
	{
		Thing->SetReady(false);
		Thing->SetLight(FLinearColor::White, 0.f);
	}
	const bool bNew = Mine->Change([Who](FGloamHeroSave& Save) { return GloamCompanions::Meet(Save, Who); });
	const FGloamCompanionRow& R = GloamCompanions::Row(Who);
	UGloamUi* Ui = UGloamUi::Get(this);
	const bool bAlone = !AGloamCompanion::With(this);
	if (bAlone)
	{
		Friend->BecomeGuest();
		Watch(Friend);
		Waits.Reset();
		Speak(bNew ? EGloamCompanionTalk::Met : EGloamCompanionTalk::Comes, true);
	}
	else if (Ui)
	{
		// The one beside the hero does not get to answer for the other.
		Ui->Caption(R.Short, GloamCompanions::Line(Who, EGloamCompanionTalk::Leaves, 0));
		Friend->Speak(4.f);
		TalkRest = GloamCompanions::TalkEvery;
	}
	if (Ui && bNew)
	{
		Ui->Toast(FText::Format(bAlone ? LOCTEXT("MetToast", "You have met {0}, {1}. This floor you go together; after that ask at the Mooring.")
			: LOCTEXT("MetToastLater", "You have met {0}, {1}. Ask at the Mooring."), R.Name, R.Trade), GloamCompanionKeeperLocal::Warm);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::ContractDone); }
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
}

// ---------------------------------------------------------------- The Mooring

void UGloamCompanionKeeper::SettleHarbour(bool bJustNow)
{
	UGloamHero* Mine = Hero();
	UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	if (!Mine) { return; }
	if (Harbour)
	{
		Harbour->OnStage.RemoveAll(this);
		Harbour->OnStage.AddUObject(this, &UGloamCompanionKeeper::OnStage);
		const int32 Kennel = Harbour->Stage(EGloamPlace::Kennel);
		for (const EGloamCompanion Who : { EGloamCompanion::Biscuit, EGloamCompanion::OldNan })
		{
			if (Kennel < (Who == EGloamCompanion::Biscuit ? 1 : 2)) { continue; }
			if (!Mine->Change([Who](FGloamHeroSave& Save) { return GloamCompanions::Meet(Save, Who); })) { continue; }
			const FGloamCompanionRow& R = GloamCompanions::Row(Who);
			if (UGloamUi* Ui = UGloamUi::Get(this))
			{
				Ui->Toast(FText::Format(LOCTEXT("MovedIn", "{0} has moved into the kennel."), R.Name), GloamCompanionKeeperLocal::Warm);
				Ui->Caption(R.Short, GloamCompanions::Line(Who, EGloamCompanionTalk::Met, 0));
				TalkRest = GloamCompanions::TalkEvery;
			}
			if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
		}
	}
	for (int32 Index = 1; Index < GloamCount<EGloamCompanion>(); ++Index)
	{
		const EGloamCompanion Who = static_cast<EGloamCompanion>(Index);
		if (GloamTrust::IsHere(Mine->Data(), Who)) { PlaceOne(Who); }     // not those who have left or are at work
	}
	RefreshVerbs();
}

void UGloamCompanionKeeper::PlaceOne(EGloamCompanion Who)
{
	using namespace GloamCompanionPlaces;
	AGloamGameMode* Game = Mode();
	if (!Game || !Game->IsAtMooring()) { return; }
	const FTransform Place = PlaceAt(Who);
	FVector Spot = Place.GetLocation();
	if (!Sits(Who)) { Game->Flow.FindFreeNear(Place.GetLocation(), 45.f, Spot); }
	Spot.Z = 0.0;
	if (!Talks.Contains(Who))
	{
		const FName Mesh = HomeMesh(Who);
		if (GloamFolk4::HasArt(this, Mesh))
		{
			const FTransform Hut = HomeAt(Who);
			if (AGloamCompanionHome* Home = GloamKitLib::Spawn<AGloamCompanionHome>(GetWorld(), Hut.GetLocation(), Hut.Rotator()))
			{
				Home->Dress(Mesh);
				Game->Flow.AddDisc(Hut.GetLocation(), HomeRadius(Who));
			}
		}
		if (AGloamUsable* Talk = Game->PlaceUsable(EGloamUsable::Folk, Spot))
		{
			Talk->OnUsed.BindUObject(this, &UGloamCompanionKeeper::OnHome, Who);
			Talks.Add(Who, Talk);
		}
	}
	if (Hero()->Data().With == Who || Bodies.FindRef(Who).IsValid()) { return; }
	AGloamCompanion* Friend = AGloamCompanion::Bring(GetWorld(), Who, AGloamCompanion::EPost::Home, Spot, static_cast<float>(Place.Rotator().Yaw));
	if (!Friend) { return; }
	Friend->Sit(Sits(Who));
	Bodies.Add(Who, Friend);
}

void UGloamCompanionKeeper::RefreshVerbs()
{
	const UGloamHero* Mine = Hero();
	if (!Mine) { return; }
	for (const TPair<EGloamCompanion, TWeakObjectPtr<AGloamUsable>>& Each : Talks)
	{
		AGloamUsable* Talk = Each.Value.Get();
		if (!Talk) { continue; }
		const FGloamCompanionRow& R = GloamCompanions::Row(Each.Key);
		Talk->SetVerb(FText::Format(Mine->Data().With == Each.Key ? LOCTEXT("VerbPlace", "The place of {0}")
			: R.bAnimal ? LOCTEXT("VerbLook", "Look after {0}") : LOCTEXT("VerbSit", "Talk to {0}"), R.Short));
	}
}

void UGloamCompanionKeeper::OnHome(AGloamUsable* Thing, AGloamWizard* Wizard, EGloamCompanion Who)
{
	if (AGloamCompanion* Friend = Bodies.FindRef(Who).Get())
	{
		Friend->Speak(3.f);
		Friend->Say(EGloamVoice::Idle);
	}
	LookingAt() = Who;
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->OpenScreen(EGloamScreen::Companion); }
}

void UGloamCompanionKeeper::OnStage(EGloamPlace Place, int32 Stage)
{
	if (Place == EGloamPlace::Kennel && MayChoose()) { SettleHarbour(false); }
}

bool UGloamCompanionKeeper::Come(EGloamCompanion Who)
{
	UGloamHero* Mine = Hero();
	if (!Mine || !Mine->Change([Who](FGloamHeroSave& Save) { return GloamCompanions::Come(Save, Who); })) { return false; }
	// Whoever was with the hero goes back to the fire, the new one gets up and comes over.
	const EGloamCompanion Before = Beside();
	if (Before != Who || !AGloamCompanion::With(this))
	{
		if (AGloamCompanion* Old = Bodies.FindRef(Who).Get()) { Old->Destroy(); }
		Bodies.Remove(Who);
		BringAlong(Who);
		if (MayChoose() && Before != EGloamCompanion::None) { PlaceOne(Before); }
	}
	RefreshVerbs();
	Speak(EGloamCompanionTalk::Comes, true);
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
	return true;
}

bool UGloamCompanionKeeper::Stay()
{
	UGloamHero* Mine = Hero();
	if (!Mine) { return false; }
	const EGloamCompanion Before = Mine->Data().With;
	if (!Mine->Change([](FGloamHeroSave& Save) { return GloamCompanions::Stay(Save); })) { return false; }
	Speak(EGloamCompanionTalk::Stays, true);
	if (AGloamCompanion* Friend = AGloamCompanion::With(this)) { Friend->Destroy(); }
	if (MayChoose()) { PlaceOne(Before); }
	RefreshVerbs();
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
	return true;
}

// ---------------------------------------------------------------- Old Nan's lamp

void UGloamCompanionKeeper::Glimpse(const AGloamGameMode& Game, const FVector& At, float Reach, TFunctionRef<void(const FVector&, EGlimpse)> See)
{
	const double Far = FMath::Square(static_cast<double>(Reach));
	if (const AGloamFloorBuilder* Builder = Game.Builder.Get())
	{
		for (int32 Index = 0; Index < Builder->NumNooks(); ++Index)
		{
			if (Builder->IsNookOpen(Index)) { continue; }
			const FVector Wall = Builder->NookWall(Index) + Builder->NookOutward(Index) * 25.0;       // before the wall, not in it
			if (FVector::DistSquared2D(Wall, At) < Far) { See(Wall, EGlimpse::Hidden); }
		}
	}
	if (const AGloamHazards* Hazards = Game.Hazards.Get())
	{
		const FVector Trap = Hazards->NearestTo(At);
		if (!Trap.Equals(At, 1.0) && FVector::DistSquared2D(Trap, At) < Far) { See(Trap, EGlimpse::Trap); }
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Game.GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && Foe->IsBuried() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < Far)
		{
			See(GloamKitLib::FeetOf(Foe), EGlimpse::Buried);
		}
	}
}

// ---------------------------------------------------------------- For the console

bool UGloamCompanionKeeper::MeetNow(EGloamCompanion Who)
{
	const AGloamGameMode* Game = Mode();
	const AGloamWizard* Me = AGloamWizard::Find(this);
	if (!Game || !Game->IsFloorReady() || !Me || !GloamCompanions::IsReal(Who)) { return false; }
	if (AGloamCompanion* Old = Waits.Get()) { Old->Destroy(); }
	if (AGloamUsable* Talk = WaitsTalk.Get()) { Talk->SetReady(false); Talk->SetLight(FLinearColor::White, 0.f); }
	Waits.Reset();
	const FVector Home = GloamKitLib::FeetOf(Me);
	const FVector Ahead = Me->GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	return Wait(Who, Game->ClampToFloor(Home, Home + Ahead * 190.0)) != nullptr;
}

bool UGloamCompanionKeeper::TalkNow()
{
	AGloamCompanion* Friend = Waits.Get();
	if (!Friend) { return false; }
	OnTalk(WaitsTalk.Get(), AGloamWizard::Find(this), Friend->GetWho());
	return true;
}

bool UGloamCompanionKeeper::Give(EGloamCompanionLikes What)
{
	if (Beside() == EGloamCompanion::None) { return false; }
	Judged[static_cast<int32>(What)] = 0;
	Like(What);
	return true;
}

bool UGloamCompanionKeeper::StartFight(int32 Count, EGloamFoeKind Kind)
{
	AGloamGameMode* Game = Mode();
	const AGloamWizard* Me = AGloamWizard::Find(this);
	if (!Game || !Game->IsFloorReady() || Game->IsAtMooring() || !Me) { return false; }
	const FVector Home = GloamKitLib::FeetOf(Me);
	Trial.Reset();
	TrialHealth = 0.0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Way = FRotator(0.f, 360.f * Index / FMath::Max(Count, 1), 0.f).Vector();
		FVector At = Game->ClampToFloor(Home, Home + Way * 620.0);
		Game->Flow.FindFreeNear(At, 50.f, At);
		FGloamFoeSpawn Spawn;
		Spawn.Kind = Kind;
		Spawn.Floor = FMath::Max(Game->GetFloorInfo().Floor, 1);
		Spawn.Location = At;
		Spawn.bAwake = true;
		Spawn.bNoRewards = true;
		if (AGloamFoe* Foe = Game->SpawnFoe(Spawn))
		{
			Trial.Emplace(Foe, Foe->GetMaxHealth());
			TrialHealth += Foe->GetMaxHealth();
		}
	}
	TrialFor = Trial.Num() > 0 ? 0.f : -1.f;
	const AGloamCompanion* Friend = AGloamCompanion::With(this);
	TrialBefore = Friend ? Friend->GetDealt() : 0.0;
	return TrialFor >= 0.f;
}

void UGloamCompanionKeeper::TickFight(float DeltaTime)
{
	if (TrialFor < 0.f) { return; }
	TrialFor += DeltaTime;
	double Left = 0.0;
	for (const TPair<TWeakObjectPtr<AGloamFoe>, float>& Each : Trial)
	{
		const AGloamFoe* Foe = Each.Key.Get();
		if (Foe && Foe->IsUp()) { Left += Foe->GetHealth(); }
	}
	if (Left > 0.0 && TrialFor < 120.f) { return; }
	const AGloamCompanion* Friend = AGloamCompanion::With(this);
	const double Mine = Friend ? Friend->GetDealt() - TrialBefore : 0.0;
	const double Done = TrialHealth - Left;
	UE_LOG(LogGloam, Display, TEXT("COMPANION fight: %d foes, %.0f of %.0f health in %.1f s, the companion did %.0f (%.1f%%, wanted 8 to 15)"),
		Trial.Num(), Done, TrialHealth, TrialFor, Mine, Done > 0.0 ? 100.0 * Mine / Done : 0.0);
	TrialFor = -1.f;
	Trial.Reset();
}

FString UGloamCompanionKeeper::Report() const
{
	const UGloamHero* Mine = Hero();
	if (!Mine) { return TEXT("COMPANION no hero"); }
	FString Out = FString::Printf(TEXT("COMPANION with %s, liking moved %.1f on this floor, foe health x%.2f, keeper %s"),
		*StaticEnum<EGloamCompanion>()->GetNameStringByValue(static_cast<int64>(Mine->Data().With)), Spent, GloamCompanions::FoeHealthShare(this),
		Waits.IsValid() ? *(GloamCompanions::Row(Waits->GetWho()).Short.ToString() + FString::Printf(TEXT(" waits at %s"), *Waits->GetActorLocation().ToCompactString())) : TEXT("has nobody waiting"));
	for (int32 Index = 1; Index < GloamCount<EGloamCompanion>(); ++Index)
	{
		const EGloamCompanion Who = static_cast<EGloamCompanion>(Index);
		if (!GloamCompanions::Known(Mine->Data(), Who)) { continue; }
		const FGloamCompanionStrength S = GloamCompanions::Strength(Mine->Data(), Who);
		Out += FString::Printf(TEXT("\n  %s: liking %.0f, %d skills%s, gear damage x%.2f health x%.2f"), *GloamCompanions::Row(Who).Short.ToString(),
			GloamCompanions::Liking(Mine->Data(), Who), GloamCompanions::SkillsOpen(Mine->Data(), Who), GloamCompanions::HasGift(Mine->Data(), Who) ? TEXT(", gift") : TEXT(""), S.Damage, S.Health);
	}
	if (const AGloamCompanion* Friend = AGloamCompanion::With(this)) { Out += TEXT("\n  ") + Friend->Report(); }
	return Out;
}

#if !UE_BUILD_SHIPPING
namespace GloamCompanionConsole
{
	EGloamCompanion WhoOf(const TArray<FString>& Args) { return Args.Num() > 0 ? GloamCompanions::FromName(Args[0]) : EGloamCompanion::None; }

	void Answer(const TCHAR* What, bool bDone) { UE_LOG(LogGloam, Display, TEXT("COMPANION %s: %s"), What, bDone ? TEXT("done") : TEXT("not possible now")); }

	// Makes sure that the hero knows somebody: the tours start with a new hero.
	void Know(UWorld* World, EGloamCompanion Who)
	{
		if (UGloamHero* Hero = UGloamGameInstance::HeroOf(World)) { Hero->Change([Who](FGloamHeroSave& Save) { return GloamCompanions::Meet(Save, Who); }); }
	}

	void MeetCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(World);
		Answer(TEXT("meet"), Keeper && Keeper->MeetNow(WhoOf(Args)));
	}

	void TalkCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(World);
		Answer(TEXT("talk"), Keeper && Keeper->TalkNow());
	}

	void ComeCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(World);
		const EGloamCompanion Who = WhoOf(Args);
		if (!Keeper || Who == EGloamCompanion::None) { Answer(TEXT("come"), false); return; }
		Know(World, Who);
		Answer(TEXT("come"), Keeper->Come(Who));
	}

	void StayCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(World);
		Answer(TEXT("stay"), Keeper && Keeper->Stay());
	}

	// Gloam.Companion.Like 70: as much as that. Gloam.Companion.Like Chest: as if it had just happened.
	void LikeCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(World);
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		AGloamCompanion* Friend = AGloamCompanion::With(World);
		if (!Keeper || !Hero || !Friend || Args.Num() == 0) { Answer(TEXT("like"), false); return; }
		if (Args[0].IsNumeric())
		{
			const float Goal = FMath::Clamp(FCString::Atof(*Args[0]), 0.f, GloamCompanions::GiftAt);
			const EGloamCompanion Who = Friend->GetWho();
			Hero->Change([Who, Goal](FGloamHeroSave& Save)
			{
				FGloamCompanionState* State = Save.Companions.Find(Who);
				if (!State) { return false; }
				State->Liking = Goal;                       // also downwards: the console may do what the game may not
				State->bKeepsake = State->bKeepsake || Goal >= GloamCompanions::GiftAt;
				return true;
			});
			Friend->Regear();
			if (UGloamHarbour* Harbour = UGloamHarbour::Get(World)) { Harbour->RefreshLasting(); }
			Answer(TEXT("like"), true);
			return;
		}
		static const TCHAR* const Names[] = { TEXT("None"), TEXT("FinishingMove"), TEXT("TradersRoad"), TEXT("HarbourThingBroken"), TEXT("EliteLeft"), TEXT("Secret"),
			TEXT("WaterReaction"), TEXT("BoilerDeeps"), TEXT("StoodStill"), TEXT("Shrine"), TEXT("ErrandEnded"), TEXT("ManyTonics"), TEXT("Omens"), TEXT("LongStreak"),
			TEXT("Smashing"), TEXT("LeftDown"), TEXT("VoltStorm"), TEXT("Chest"), TEXT("NoHarmTaken"), TEXT("Fire"), TEXT("ManyDodges") };
		static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamCompanionLikes::Count), "One name for each");
		for (int32 Index = 1; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			if (Args[0].Equals(Names[Index], ESearchCase::IgnoreCase)) { Answer(Names[Index], Keeper->Give(static_cast<EGloamCompanionLikes>(Index))); return; }
		}
		Answer(TEXT("like"), false);
	}

	void SkillCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamCompanion* Friend = AGloamCompanion::With(World);
		const int32 Skill = Args.Num() > 0 ? FCString::Atoi(*Args[0]) - 1 : 0;
		Answer(TEXT("skill"), Friend && Friend->Use(Skill, true));
	}

	void FallCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamCompanion* Friend = AGloamCompanion::With(World);
		if (!Friend) { Answer(TEXT("fall"), false); return; }
		// The blow has to go through armour, so it is far larger than any health.
		FGloamHit Hit;
		Hit.Amount = Friend->GetMaxHealth() * 1000.f;
		Hit.Origin = Friend->GetActorLocation() + FVector(50.0, 0.0, 0.0);
		Friend->TakeHit(Hit, nullptr);
		Answer(TEXT("fall"), !Friend->IsUp());
	}

	void UpCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamCompanion* Friend = AGloamCompanion::With(World);
		if (Friend) { Friend->GetUp(); }
		Answer(TEXT("up"), Friend != nullptr);
	}

	// Rolls something for every place and puts it on, so that the page has something to show.
	void GearCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { Answer(TEXT("gear"), false); return; }
		const EGloamCompanion Who = Args.Num() > 0 ? WhoOf(Args) : Hero->Data().With;
		FRandomStream Rng(Hero->Data().HeroSeed + 4242);
		bool bAny = false;
		for (int32 Place = 0; Place < GloamCompanions::Places(Who); ++Place)
		{
			const FGloamItem Item = GloamRules::RollItem(Rng, FMath::Max(Hero->Data().Level, 1), EGloamRarity::Gilded, GloamCompanions::SlotOf(Who, Place), Hero->HeroClass());
			const int32 Cell = Hero->Data().Pack.IndexOfByPredicate([](const FGloamItem& Each) { return !Each.IsValid(); });
			if (Cell == INDEX_NONE || !Hero->AddItem(Item)) { break; }
			const int32 At = Hero->Data().Pack.IndexOfByPredicate([&Item](const FGloamItem& Each) { return Each.IsValid() && Each.Id == Item.Id; });
			bAny |= At != INDEX_NONE && Hero->Change([Who, Place, At](FGloamHeroSave& Save) { return GloamCompanions::Give(Save, Who, Place, At); });
		}
		if (AGloamCompanion* Friend = AGloamCompanion::With(World)) { Friend->Regear(); }
		Answer(TEXT("gear"), bAny);
	}

	void PageCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() > 0) { UGloamCompanionKeeper::LookingAt() = WhoOf(Args); }
		if (UGloamUi* Ui = UGloamUi::Get(World)) { Ui->OpenScreen(EGloamScreen::Companion); }
	}

	// Everybody has been met, liked as far as the number says.
	void AllCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { return; }
		const float Liking = Args.Num() > 0 ? FMath::Clamp(FCString::Atof(*Args[0]), 0.f, GloamCompanions::GiftAt) : 0.f;
		Hero->Change([Liking](FGloamHeroSave& Save)
		{
			for (int32 Index = 1; Index < GloamCount<EGloamCompanion>(); ++Index)
			{
				const EGloamCompanion Who = static_cast<EGloamCompanion>(Index);
				GloamCompanions::Meet(Save, Who);
				Save.Companions.FindChecked(Who).Liking = Liking;
			}
			return true;
		});
		Answer(TEXT("all"), true);
	}

	void FightCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(World);
		if (!Keeper) { return; }
		int32 Next = 0;
		const EGloamCompanion Who = WhoOf(Args);
		if (Who != EGloamCompanion::None)
		{
			++Next;
			Know(World, Who);
			Keeper->Come(Who);
		}
		const int32 Count = Args.IsValidIndex(Next) ? FMath::Clamp(FCString::Atoi(*Args[Next]), 1, 40) : 10;
		EGloamFoeKind Kind = EGloamFoeKind::Siltling;
		if (Args.IsValidIndex(Next + 1))
		{
			const int64 Value = StaticEnum<EGloamFoeKind>()->GetValueByNameString(Args[Next + 1]);
			if (Value != INDEX_NONE && Value < static_cast<int64>(EGloamFoeKind::Count)) { Kind = static_cast<EGloamFoeKind>(Value); }
		}
		Answer(TEXT("fight"), Keeper->StartFight(Count, Kind));
	}

	void SayCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(World);
		const int32 When = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 0, static_cast<int32>(EGloamCompanionTalk::Count) - 1) : static_cast<int32>(EGloamCompanionTalk::Floor);
		if (Keeper) { Keeper->SpeakNow(static_cast<EGloamCompanionTalk>(When)); }
	}

	void HomeCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamWizard* Me = AGloamWizard::Find(World);
		const EGloamCompanion Who = WhoOf(Args);
		const UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(World);
		if (!Me || Who == EGloamCompanion::None || !Keeper || !Keeper->MayChoose()) { Answer(TEXT("home"), false); return; }
		const FVector There = GloamCompanionPlaces::PlaceAt(Who).GetLocation();
		const FVector Here = There + (FVector::ZeroVector - There).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector) * 170.0;
		Me->SetActorLocation(FVector(Here.X, Here.Y, Me->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		Answer(TEXT("home"), true);
	}

	void ReportCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (const UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Keeper->Report()); }
	}

	using FRun = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs MeetConsole(TEXT("Gloam.Companion.Meet"), TEXT("Gloam.Companion.Meet <Wenna|Isolt|Corvin|Biscuit|OldNan>: stands before the hero and waits to be spoken to"), FRun::CreateStatic(&MeetCommand));
	FAutoConsoleCommandWithWorldAndArgs TalkConsole(TEXT("Gloam.Companion.Talk"), TEXT("Speaks to whoever waits"), FRun::CreateStatic(&TalkCommand));
	FAutoConsoleCommandWithWorldAndArgs ComeConsole(TEXT("Gloam.Companion.Come"), TEXT("Gloam.Companion.Come <who>: comes along, on any floor, known or not"), FRun::CreateStatic(&ComeCommand));
	FAutoConsoleCommandWithWorldAndArgs StayConsole(TEXT("Gloam.Companion.Stay"), TEXT("Nobody comes along"), FRun::CreateStatic(&StayCommand));
	FAutoConsoleCommandWithWorldAndArgs LikeConsole(TEXT("Gloam.Companion.Like"), TEXT("Gloam.Companion.Like <0..100 or a reason such as Chest>"), FRun::CreateStatic(&LikeCommand));
	FAutoConsoleCommandWithWorldAndArgs SkillConsole(TEXT("Gloam.Companion.Skill"), TEXT("Gloam.Companion.Skill <1..3>: now, whatever its clock says"), FRun::CreateStatic(&SkillCommand));
	FAutoConsoleCommandWithWorldAndArgs FallConsole(TEXT("Gloam.Companion.Fall"), TEXT("Knocks the companion down"), FRun::CreateStatic(&FallCommand));
	FAutoConsoleCommandWithWorldAndArgs UpConsole(TEXT("Gloam.Companion.Up"), TEXT("Gets it up again"), FRun::CreateStatic(&UpCommand));
	FAutoConsoleCommandWithWorldAndArgs GearConsole(TEXT("Gloam.Companion.Gear"), TEXT("Gloam.Companion.Gear [who]: rolls gear and puts it on"), FRun::CreateStatic(&GearCommand));
	FAutoConsoleCommandWithWorldAndArgs PageConsole(TEXT("Gloam.Companion.Page"), TEXT("Gloam.Companion.Page [who]"), FRun::CreateStatic(&PageCommand));
	FAutoConsoleCommandWithWorldAndArgs AllConsole(TEXT("Gloam.Companion.All"), TEXT("Gloam.Companion.All [liking]: all five are known. Go to the Mooring afterwards to see them there"), FRun::CreateStatic(&AllCommand));
	FAutoConsoleCommandWithWorldAndArgs FightConsole(TEXT("Gloam.Companion.Fight"), TEXT("Gloam.Companion.Fight [who] [count] [foe]: a test fight; the log says how much of it the companion did"), FRun::CreateStatic(&FightCommand));
	FAutoConsoleCommandWithWorldAndArgs SayConsole(TEXT("Gloam.Companion.Say"), TEXT("Gloam.Companion.Say <0..14>: a line for that occasion"), FRun::CreateStatic(&SayCommand));
	FAutoConsoleCommandWithWorldAndArgs HomeConsole(TEXT("Gloam.Companion.Home"), TEXT("Gloam.Companion.Home <who>: stands the hero before that one's place, at the Mooring"), FRun::CreateStatic(&HomeCommand));
	FAutoConsoleCommandWithWorldAndArgs ReportConsole(TEXT("Gloam.Companion.Report"), TEXT("Who is there, how much they like the hero, what they did"), FRun::CreateStatic(&ReportCommand));
}
#endif

#undef LOCTEXT_NAMESPACE
