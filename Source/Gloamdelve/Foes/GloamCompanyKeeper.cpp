#include "Foes/GloamCompanyKeeper.h"

#include "Foes/GloamCompanion.h"
#include "Foes/GloamCompanionKeeper.h"
#include "Foes/GloamYoungBody.h"
#include "Gloamdelve.h"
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
#include "Rules/GloamDenYoung.h"
#include "Rules/GloamTrails.h"
#include "Rules/GloamParts.h"
#include "World/GloamUsable.h"
#include "World/GloamRecipes.h"
#if __has_include("World/GloamPowers.h")
#include "World/GloamPowers.h"
#define GLOAM_NOTICES_WAR 1
#else
#define GLOAM_NOTICES_WAR 0
#endif

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Stats/Stats.h"
#include "Ui/GloamWords.h"

#if __has_include("Rules/GloamHome.h")
// Captain Weir, who may live in the hero's house, knows the clerks. Said here and not included, so that this file also builds where the house is not joined yet.
namespace GloamHome { void Provide(FName Service); int32 FloorsLess(const FGloamHeroSave& Hero); }
#endif

#define LOCTEXT_NAMESPACE "GloamCompanyKeeper"

namespace GloamCompanyKeeperLocal
{
	constexpr int32 MostOfOne = 3;             // times one deed counts on a floor
	constexpr int32 HonestFight = 8;           // foes felled before a floor counts as cleaned
	constexpr float Hurry = 180.f;             // seconds
	constexpr float LineEvery = 4.4f;          // between two lines of a tale
	constexpr float PeaceReach = 1500.f;       // nothing is told while a foe is awake this near
	constexpr float NestAlone = 750.f;
	constexpr float GuardReach = 450.f;
	constexpr int32 GuardCount = 3;
	constexpr int32 MostShown = 4;             // bodies in the kennel: the harbour is full of people already

	const FLinearColor Warm(1.f, 0.80f, 0.45f);
	const FLinearColor Cold(0.62f, 0.66f, 0.74f);

	FText Short(EGloamCompanion Who) { return GloamCompanions::Row(Who).Short; }

	// Somebody of a power who helps or keeps the peace: no foe that is left over. Without Join/r6-powers_apply.py there is nobody like that.
	template<typename FoeType>
	bool MeansNoHarm(const FoeType& Foe)
	{
		if constexpr (requires { Foe.GetDuty(); })
		{
			using EDuty = decltype(Foe.GetDuty());
			return Foe.GetDuty() == EDuty::Peace || Foe.GetDuty() == EDuty::Helper;
		}
		else { return false; }
	}

	enum class EWord : uint8 { Warns, Leaves, Back };
	// What they say when it has gone too far, when they go, and when they are there again.
	FText Word(EGloamCompanion Who, EWord When)
	{
		const int32 At = static_cast<int32>(When);
		switch (Who)
		{
		case EGloamCompanion::Wenna:
		{
			static const FText All[3] = { LOCTEXT("WennaWarns", "I have packed before. I am quick at it. I only mention it."),
				LOCTEXT("WennaLeaves", "This is my notice. No, keep the door. I have others."), LOCTEXT("WennaBack", "I was passing. Is my chair still by the fire?") };
			return All[At];
		}
		case EGloamCompanion::Isolt:
		{
			static const FText All[3] = { LOCTEXT("IsoltWarns", "One more like that and I row alone."),
				LOCTEXT("IsoltLeaves", "Tide is out. So am I."), LOCTEXT("IsoltBack", "I heard about you. The good part. Move over.") };
			return All[At];
		}
		case EGloamCompanion::Corvin:
		{
			static const FText All[3] = { LOCTEXT("CorvinWarns", "I am losing patience, and I was given very little of it."),
				LOCTEXT("CorvinLeaves", "I shall leave you the matches. Good night."), LOCTEXT("CorvinBack", "I have forgiven you. It took less time than I am ready to admit.") };
			return All[At];
		}
		case EGloamCompanion::Biscuit:
		{
			static const FText All[3] = { LOCTEXT("BiscuitWarns", "(Lies down with his back to you. Sighs loudly.)"),
				LOCTEXT("BiscuitLeaves", "(Picks up his boot and trots away. Does not look round.)"), LOCTEXT("BiscuitBack", "(Is back. Has brought a boot. It is yours.)") };
			return All[At];
		}
		default:
		{
			static const FText All[3] = { LOCTEXT("NanWarns", "(Puts out her lamp when you look at her.)"),
				LOCTEXT("NanLeaves", "(Turns sideways and goes. It takes a while. Nobody dares to laugh.)"), LOCTEXT("NanBack", "(Sits in her old place as if she had never been away.)") };
			return All[At];
		}
		}
	}

	GloamJobs::FWho WhoOf(const FGloamJobRun& Run)
	{
		GloamJobs::FWho Out;
		Out.Who = GloamTrust::WhoIs(Run.Who);
		Out.Young = Run.Young;
		return Out;
	}

	FText Joined(const TArray<FText>& Words)
	{
		TArray<FString> All;
		for (const FText& Each : Words) { All.AddUnique(Each.ToString()); }
		if (All.Num() > 2) { All.SetNum(2); }
		return FText::FromString(FString::Join(All, TEXT("; ")));
	}
}

// ---------------------------------------------------------------- Life

UGloamCompanyKeeper* UGloamCompanyKeeper::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGloamCompanyKeeper>() : nullptr;
}

bool UGloamCompanyKeeper::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UGloamCompanyKeeper::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamCompanyKeeper, STATGROUP_Tickables); }

void UGloamCompanyKeeper::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Waiting.Reserve(32);
	Hearing = GloamDeeds::OnDeed().AddUObject(this, &UGloamCompanyKeeper::Heard);
#if __has_include("Rules/GloamHome.h")
	GloamHome::Provide(TEXT("ShortJobs"));                      // from now on somebody asks for it: Shorter
#endif
}

void UGloamCompanyKeeper::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(Hearing);
	Super::Deinitialize();
}

UGloamHero* UGloamCompanyKeeper::Hero() const
{
	const UGloamGameInstance* Owner = UGloamGameInstance::Get(this);
	return Owner && !Owner->IsLent() ? UGloamGameInstance::HeroOf(this) : nullptr;
}

AGloamGameMode* UGloamCompanyKeeper::Mode() const { return AGloamGameMode::Get(this); }

void UGloamCompanyKeeper::SaveNow() const { if (UGloamGameInstance* Owner = UGloamGameInstance::Get(this)) { Owner->SaveHero(false); } }

bool UGloamCompanyKeeper::AtHome() const
{
	const AGloamGameMode* Game = Mode();
	return Game && Game->IsFloorReady() && Game->IsAtMooring();
}

int32 UGloamCompanyKeeper::KennelStage() const
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	return Harbour ? Harbour->Stage(EGloamPlace::Kennel) : 0;
}

void UGloamCompanyKeeper::ToastNow(const FText& Line, bool bGood) const
{
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(Line, bGood ? GloamCompanyKeeperLocal::Warm : GloamCompanyKeeperLocal::Cold); }
}

void UGloamCompanyKeeper::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Waiting.Num() > 0)
	{
		// Judging may cause a new deed, so the list is taken away first.
		TArray<FHeard> Taken = MoveTemp(Waiting);
		Waiting.Reset();
		for (const FHeard& Each : Taken) { Judge(Each); }
	}
	const AGloamGameMode* Game = Mode();
	const AGloamWizard* Me = AGloamWizard::Find(this);
	if (!Game || !Game->IsFloorReady() || !Me || !Hero()) { return; }
	if (bArrives)
	{
		// The keeper of round four and the floor's own things come first.
		ArriveIn -= DeltaTime;
		if (ArriveIn > 0.f) { return; }
		bArrives = false;
		Arrive();
	}
	const UGloamSpellCaster* Caster = Me->GetCaster();
	SinceBlow = Caster && Caster->InFight() ? 0.f : SinceBlow + DeltaTime;
	FloorFor += DeltaTime;
	SaidAgo += DeltaTime;
	if (Me->IsUp() && Me->HealthFraction() < 0.25f && !bLowNoted)
	{
		static const FName Low(TEXT("Low"));
		bLowNoted = true;
		Now.Add(Low);
	}
	StepWords(DeltaTime);
	StepRemark(DeltaTime);
	CheckRest -= DeltaTime;
	if (CheckRest > 0.f) { return; }
	CheckRest = 0.5f;                                           // nobody notices half a second here
	StepPlaces(CheckRest);
	StepGuards();
	StepLeaving();
}

bool UGloamCompanyKeeper::IsPeace(float Seconds) const
{
	const AGloamGameMode* Game = Mode();
	const AGloamWizard* Me = AGloamWizard::Find(this);
	const UGloamUi* Ui = UGloamUi::Get(this);
	if (!Game || !Me || !Me->IsUp() || !Ui || Ui->IsPlayBlocked() || SinceBlow < Seconds || Game->GetBoss()) { return false; }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Game->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsUnaware() && FVector::DistSquared2D(Foe->GetActorLocation(), Me->GetActorLocation()) < FMath::Square(GloamCompanyKeeperLocal::PeaceReach)) { return false; }
	}
	return true;
}

// ---------------------------------------------------------------- What it hears

void UGloamCompanyKeeper::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	if (World != GetWorld()) { return; }
	switch (Deed.What)
	{
	case EGloamDeed::FloorEntered:
	case EGloamDeed::HarbourEntered:
		bArrives = true;
		ArriveIn = 0.35f;
		return;
	case EGloamDeed::HarmTaken:                                 // the many that mean nothing here
	case EGloamDeed::Dodge:
	case EGloamDeed::SkillUsed:
	case EGloamDeed::ThingSmashed:
		return;
	default: break;
	}
	if (Waiting.Num() >= 256) { return; }
	FHeard& Told = Waiting.AddDefaulted_GetRef();
	Told.Deed = Deed;
	if (Deed.What != EGloamDeed::FloorDone) { return; }
	bGuarded = false;                                           // in a moment they are gone with their floor
	Told.bNobodyUp = true;
	if (const AGloamGameMode* Game = Mode())
	{
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Game->GetFoes())
		{
			const AGloamFoe* Foe = Entry.Get();
			if (Foe && Foe->IsUp() && !GloamCompanyKeeperLocal::MeansNoHarm(*Foe)) { Told.bNobodyUp = false; break; }
		}
	}
}

void UGloamCompanyKeeper::Judge(const FHeard& Told)
{
	using namespace GloamCompanyKeeperLocal;
	static const FName LeaderFelled(TEXT("LeaderFelled")), EliteFelled(TEXT("EliteFelled")), LateDodge(TEXT("LateDodge")), BeastFelled(TEXT("BeastFelled")),
		Improved(TEXT("Improved")), AnimalPetted(TEXT("AnimalPetted")), BigReaction(TEXT("BigReaction")), RoomUsed(TEXT("RoomUsed")), PartsGathered(TEXT("PartsGathered")),
		BackToWall(TEXT("BackToWall")), CleanFloor(TEXT("CleanFloor")), HurriedFloor(TEXT("HurriedFloor"));
	static const FName Chest(TEXT("Chest")), Shrine(TEXT("Shrine")), Secret(TEXT("Secret")), Elite(TEXT("Elite")), Tonic(TEXT("Tonic")), Room(TEXT("Room")),
		PartsWord(TEXT("Parts")), Hasty(TEXT("Hasty")), Thorough(TEXT("Thorough")), Scar(TEXT("Scar"));
	const FGloamDeed& Deed = Told.Deed;
	switch (Deed.What)
	{
	case EGloamDeed::FoeFell:
	{
		++Felled;
		const AGloamWizard* Me = AGloamWizard::Find(this);
		if (Me && Me->IsUp() && Me->HealthFraction() < 0.25f && ++FelledLow == 3) { Do(BackToWall); }
		if (Deed.bLeader) { Do(LeaderFelled); }
		else if (Deed.bElite) { Do(EliteFelled); }
		if (Deed.bLeader || Deed.bElite) { Now.Add(Elite); }
		break;
	}
	case EGloamDeed::LateDodge:    Do(LateDodge); break;
	case EGloamDeed::BeastFelled:  Do(BeastFelled); break;
	case EGloamDeed::ItemImproved: Do(Improved); break;
	case EGloamDeed::AnimalPetted: Do(AnimalPetted); break;
	case EGloamDeed::Reaction:     if (Deed.Count >= 4) { Do(BigReaction); } break;
	case EGloamDeed::PlaceUsed:
		Now.Add(Room);
		if (Deed.Count >= 3) { Do(RoomUsed); }
		break;
	case EGloamDeed::PartFound:
		Now.Add(PartsWord);
		if (Parts < 4 && Parts + Deed.Count >= 4) { Do(PartsGathered); }
		Parts += FMath::Max(Deed.Count, 0);
		break;
	case EGloamDeed::ChestOpened:  Now.Add(Chest); break;
	case EGloamDeed::ShrineUsed:   Now.Add(Shrine); break;
	case EGloamDeed::SecretFound:  Now.Add(Secret); break;
	case EGloamDeed::TonicDrunk:   Now.Add(Tonic); break;
	case EGloamDeed::HeroFell:     NextFloor.AddUnique(Scar); break;
	case EGloamDeed::FloorDone:
		if (Told.bNobodyUp && Felled >= HonestFight) { Do(CleanFloor); NextFloor.AddUnique(Thorough); }
		if (FloorFor > 5.f && FloorFor < Hurry) { Do(HurriedFloor); NextFloor.AddUnique(Hasty); }
		FloorBehind();
		break;
	default: break;
	}
}

void UGloamCompanyKeeper::Do(FName DeedId)
{
	using namespace GloamCompanyKeeperLocal;
	UGloamHero* Mine = Hero();
	UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this);
	if (!Mine || !Keeper || !GloamTrust::Deed(DeedId)) { return; }
	int32& Count = Times.FindOrAdd(DeedId);
	if (++Count > MostOfOne) { return; }
	const AGloamCompanion* Friend = AGloamCompanion::With(this);
	const EGloamCompanion Who = Friend ? Friend->GetWho() : EGloamCompanion::None;
	const bool bHere = GloamTrust::IsHere(Mine->Data(), Who);
	const int32 OpenBefore = bHere ? GloamCompanions::SkillsOpen(Mine->Data(), Who) : 0;
	const bool bGiftBefore = bHere && GloamCompanions::HasGift(Mine->Data(), Who);
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	const float Animals = Harbour ? GloamHarbour::AnimalLiking(Harbour->Data()) : 1.f;
	GloamTrust::FMoved Out;
	const bool bChanged = Mine->Change([&Out, Keeper, Who, DeedId, Animals, bHere](FGloamHeroSave& Save)
	{
		bool bAny = false;
		// Whoever has left hears of it too.
		for (int32 Index = 1; Index <= GloamIndex(EGloamCompanion::OldNan); ++Index)
		{
			const EGloamCompanion Each = static_cast<EGloamCompanion>(Index);
			if (GloamTrust::Bond(Save, Each).bAway) { GloamTrust::Amend(Save, Each, DeedId); bAny = true; }
		}
		if (bHere) { Out = GloamTrust::Did(Save, Who, DeedId, Keeper->FloorSpent(), Animals); }
		return bAny || bHere;                                   // the tally of the endings moves without a word
	});
	if (!bChanged || !bHere) { return; }
	if (Out.By != 0.f)
	{
		if (OpinionOf != Who) { LikedNow.Reset(); DislikedNow.Reset(); }
		OpinionOf = Who;
		const GloamTrust::FDeed& Row = *GloamTrust::Deed(DeedId);
		if (Out.By > 0.f) { LikedNow.Add(Row.Good); }
		else { DislikedNow.Add(Row.Bad); }
	}
	ShowMove(Who, Out, OpenBefore, bGiftBefore);
}

void UGloamCompanyKeeper::ShowMove(EGloamCompanion Who, const GloamTrust::FMoved& Move, int32 OpenBefore, bool bGiftBefore)
{
	using namespace GloamCompanyKeeperLocal;
	const UGloamHero* Mine = Hero();
	if (!Mine) { return; }
	if (const GloamTrust::FSecret* Secret = Move.bWishStep ? GloamTrust::SecretOf(Mine->Data(), Who) : nullptr)
	{
		if (Move.bWishDone)
		{
			ToastNow(FText::Format(LOCTEXT("WishDone", "Done, as {0} wished: {1}"), Short(Who), Secret->WishWords));
			Say(Who, { Secret->Close });
		}
		else { ToastNow(FText::Format(LOCTEXT("WishStep", "{0}: {1} of {2}"), Secret->WishWords, GloamTrust::Bond(Mine->Data(), Who).Wish, Secret->Need)); }
	}
	if (Move.bSkill || Move.bFull)
	{
		if (UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this)) { Keeper->Celebrate(Who, OpenBefore, bGiftBefore, Move.By); }
		if (Move.bFull && GloamTrust::MayEnd(Mine->Data(), Who)) { Later.Add(FText::Format(LOCTEXT("WantsTalk", "{0} has something to decide, and wants you there. Company, X."), Short(Who))); }
	}
	else if (AGloamCompanion* Friend = Move.By != 0.f ? AGloamCompanion::With(this) : nullptr)
	{
		Friend->Regear();
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const FVector Over = Friend->GetActorLocation() + FVector(0.0, 0.0, Friend->GetSimpleCollisionHalfHeight() + 20.0);
			if (Move.By > 0.f) { Fx->Motes(EGloamMote::Star, Over, FVector::UpVector, 5, 90.f, 0.5f, 1.f, Warm); }
			else { Fx->Motes(EGloamMote::Smoke, Over, FVector::UpVector, 4, 40.f, 0.4f, 0.8f, Cold); }
		}
	}
}

void UGloamCompanyKeeper::Notice(const UObject* WorldContext, FName Subject, bool bLasts)
{
	if (UGloamCompanyKeeper* Keeper = Get(WorldContext)) { Keeper->Now.Add(Subject, bLasts); }
}

void UGloamCompanyKeeper::Did(const UObject* WorldContext, FName DeedId)
{
	if (UGloamCompanyKeeper* Keeper = Get(WorldContext)) { Keeper->Do(DeedId); }
}

void UGloamCompanyKeeper::Moved(const UObject* WorldContext, float By)
{
	UGloamCompanyKeeper* Keeper = Get(WorldContext);
	UGloamHero* Mine = Keeper ? Keeper->Hero() : nullptr;
	UGloamCompanionKeeper* Older = UGloamCompanionKeeper::Get(WorldContext);
	const AGloamCompanion* Friend = AGloamCompanion::With(WorldContext);
	if (!Mine || !Older || !Friend || !FMath::IsFinite(By) || By == 0.f || !GloamTrust::IsHere(Mine->Data(), Friend->GetWho())) { return; }
	const EGloamCompanion Who = Friend->GetWho();
	const int32 OpenBefore = GloamCompanions::SkillsOpen(Mine->Data(), Who);
	const bool bGiftBefore = GloamCompanions::HasGift(Mine->Data(), Who);
	GloamTrust::FMoved Out;
	if (Mine->Change([&Out, Older, Who, By](FGloamHeroSave& Save) { Out = GloamTrust::Move(Save, Who, By, Older->FloorSpent()); return Out.By != 0.f; })) { Keeper->ShowMove(Who, Out, OpenBefore, bGiftBefore); }
}

bool UGloamCompanyKeeper::SaidLately(const UObject* WorldContext)
{
	const UGloamCompanyKeeper* Keeper = Get(WorldContext);
	return Keeper && (Keeper->SaidAgo < 60.f || Keeper->Queue.Num() > 0);
}

// ---------------------------------------------------------------- Words

void UGloamCompanyKeeper::Say(EGloamCompanion Who, const TArray<FText>& Lines)
{
	for (const FText& Each : Lines)
	{
		if (Each.IsEmpty() || Queue.Num() >= 16) { continue; }
		FWord& New = Queue.AddDefaulted_GetRef();
		New.Who = Who;
		New.Line = Each;
	}
}

void UGloamCompanyKeeper::StepWords(float DeltaTime)
{
	using namespace GloamCompanyKeeperLocal;
	const UGloamUi* Ui = UGloamUi::Get(this);
	const AGloamGameMode* Game = Mode();
	if (!Ui || Ui->IsPlayBlocked() || !Game || Game->GetBoss() || SinceBlow < 0.5f) { return; }
	LaterRest = FMath::Max(LaterRest - DeltaTime, 0.f);
	if (Later.Num() > 0 && LaterRest <= 0.f)
	{
		ToastNow(Later[0]);
		Later.RemoveAt(0);
		LaterRest = 1.6f;
	}
	if (LikedNow.Num() > 0 || DislikedNow.Num() > 0)
	{
		// One message for a whole fight.
		if (LikedNow.Num() > 0) { ToastNow(FText::Format(LOCTEXT("Liked", "{0} liked that: {1}"), Short(OpinionOf), Joined(LikedNow))); }
		if (DislikedNow.Num() > 0) { ToastNow(FText::Format(LOCTEXT("Disliked", "{0} did not like that: {1}"), Short(OpinionOf), Joined(DislikedNow)), false); }
		LikedNow.Reset();
		DislikedNow.Reset();
	}
	QueueRest = FMath::Max(QueueRest - DeltaTime, 0.f);
	if (Queue.Num() == 0 || QueueRest > 0.f) { return; }
	UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this);
	if (Keeper && Keeper->Tell(Queue[0].Who, Queue[0].Line, true))
	{
		QueueRest = LineEvery;
		SaidAgo = 0.f;
	}
	Queue.RemoveAt(0);
}

void UGloamCompanyKeeper::StepRemark(float DeltaTime)
{
	Now.Step(DeltaTime);
	NoticeRest -= DeltaTime;
	if (NoticeRest > 0.f || Queue.Num() > 0) { return; }
	const UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this);
	if (!Keeper || Keeper->IsTalking() || !IsPeace(GloamNotice::SettleFor))
	{
		NoticeRest = 1.f;                                       // asked again in a moment, not in every frame
		return;
	}
	NoticeRest = Remark() ? GloamNotice::Gap + FMath::FRandRange(0.f, 45.f) : 20.f;
}

void UGloamCompanyKeeper::StepPlaces(float Seconds)
{
	const AGloamGameMode* Game = Mode();
	const AGloamWizard* Me = AGloamWizard::Find(this);
	if (!Game || !Me || Game->IsAtMooring()) { return; }
	const FGloamFloorInfo& Info = Game->GetFloorInfo();
	TArray<FName> What = GloamNotice::OfFloor(Info);
#if GLOAM_NOTICES_WAR
	UGloamPowers::FShown War;
	if (const UGloamPowers* Powers = UGloamPowers::Get(this); Powers && Powers->ShowWar(War)) { What.Add(TEXT("Floor.War")); }
#endif
	const FIntPoint Cell = Info.WorldToCell(Me->GetActorLocation());
	const TArray<FGloamRoom>& Rooms = Game->Layout.Rooms;
	const int32 Before = InRoom;
	if (!Rooms.IsValidIndex(InRoom) || !Rooms[InRoom].Cells.Contains(Cell)) { InRoom = Rooms.IndexOfByPredicate([&Cell](const FGloamRoom& Each) { return Each.Cells.Contains(Cell); }); }
	RoomFor = InRoom == Before ? RoomFor + Seconds : 0.f;
	// Whoever only runs through has seen nothing.
	if (InRoom != INDEX_NONE && RoomFor >= GloamNotice::LookFor && Game->Recipes.IsValidIndex(InRoom))
	{
		if (const FName Room = GloamNotice::OfRoom(Game->Recipes[InRoom].Of(EGloamRoomPart::Middle)); !Room.IsNone()) { What.Add(Room); }
	}
	Now.Hold(What);
}

bool UGloamCompanyKeeper::Remark()
{
	UGloamHero* Mine = Hero();
	const AGloamCompanion* Friend = AGloamCompanion::With(this);
	UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this);
	if (!Mine || !Friend || !Friend->IsUp() || !Keeper) { return false; }
	const EGloamCompanion Who = Friend->GetWho();
	int32 Index = INDEX_NONE;
	FRandomStream Rng(FMath::Rand());                           // which line comes first is nobody's advantage
	Mine->Change([this, Who, &Index, &Rng](FGloamHeroSave& Save)
	{
		Index = GloamNotice::Pick(Save, Who, Now, Rng);
		return Index != INDEX_NONE;
	});
	const TArray<FText>& Lines = GloamNotice::Lines(Who);
	if (!Lines.IsValidIndex(Index) || !Keeper->Tell(Who, Lines[Index], true)) { return false; }
	SaidAgo = 0.f;
	return true;
}

bool UGloamCompanyKeeper::RemarkNow() { return Remark(); }

bool UGloamCompanyKeeper::RemarkOn(FName Subject)
{
	const AGloamCompanion* Friend = AGloamCompanion::With(this);
	UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this);
	const int32 Index = GloamNotice::Subjects().IndexOfByKey(Subject);
	return Friend && Keeper && Index != INDEX_NONE && Keeper->Tell(Friend->GetWho(), GloamNotice::Lines(Friend->GetWho())[Index], true);
}

FString UGloamCompanyKeeper::Noticed() const
{
	const UGloamHero* Mine = Hero();
	const AGloamCompanion* Friend = AGloamCompanion::With(this);
	FString Out = FString::Printf(TEXT("NOTICED room %d for %.1f s, next in %.0f s:"), InRoom, RoomFor, NoticeRest);
	for (const TPair<FName, float>& Each : Now.Fresh)
	{
		const bool bSaid = Mine && Friend && GloamTrust::Bond(Mine->Data(), Friend->GetWho()).Said.Contains(Each.Key);
		Out += FString::Printf(TEXT(" %s%s"), *Each.Key.ToString(), bSaid ? TEXT(" (said)") : TEXT(""));
	}
	return Out;
}

bool UGloamCompanyKeeper::TalkAtCamp()
{
	const UGloamHero* Mine = Hero();
	const AGloamCompanion* Friend = AGloamCompanion::With(this);
	if (!Mine || !Friend || !Friend->IsUp()) { return false; }
	const EGloamCompanion Who = Friend->GetWho();
	if (const GloamTrust::FSecret* Secret = GloamTrust::MayTell(Mine->Data(), Who) ? GloamTrust::SecretOf(Mine->Data(), Who) : nullptr)
	{
		const TArray<FText> Lines = Secret->Lines;
		ToastNow(FText::Format(LOCTEXT("Tells", "{0} tells you something: {1}"), GloamCompanyKeeperLocal::Short(Who), Secret->Title));
		if (!Tell(Who)) { return false; }
		Say(Who, Lines);
		return true;
	}
	return Remark();
}

void UGloamCompanyKeeper::StepLeaving()
{
	using namespace GloamCompanyKeeperLocal;
	UGloamHero* Mine = Hero();
	AGloamCompanion* Friend = AGloamCompanion::With(this);
	if (!Mine || !Friend || !IsPeace(1.f)) { return; }           // InFight itself lasts four seconds after the last blow
	const EGloamCompanion Who = Friend->GetWho();
	if (!GloamTrust::IsOneOfFive(Who)) { return; }
	if (GloamTrust::WantsAway(Mine->Data(), Who))
	{
		if (!Mine->Change([Who](FGloamHeroSave& Save) { return GloamTrust::GoAway(Save, Who); })) { return; }
		Queue.Reset();
		if (UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this)) { Keeper->Tell(Who, Word(Who, EWord::Leaves), true); }
		SaidAgo = 0.f;
		Friend->LeaveInDust();
		ToastNow(FText::Format(LOCTEXT("Left", "{0}: {1}"), Short(Who), GloamTrust::AwayWords(Mine->Data(), Who)), false);
		SaveNow();
		return;
	}
	if (GloamTrust::MayWarn(Mine->Data(), Who))
	{
		if (!Mine->Change([Who](FGloamHeroSave& Save) { return GloamTrust::Warn(Save, Who); })) { return; }
		Say(Who, { Word(Who, EWord::Warns) });
		ToastNow(FText::Format(LOCTEXT("Warned", "{0} thinks of leaving. What they like stands on their page."), Short(Who)), false);
		SaveNow();
		return;
	}
	// The fire is the better place for it, but nobody waits for ever.
	const UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this);
	if (Queue.Num() == 0 && FloorFor > 30.f && SinceBlow > 8.f && Keeper && !Keeper->IsTalking() && GloamTrust::MayTell(Mine->Data(), Who)) { TalkAtCamp(); }
}

// ---------------------------------------------------------------- Floors

void UGloamCompanyKeeper::Arrive()
{
	Times.Reset();
	Felled = FelledLow = Parts = 0;
	FloorFor = 0.f;
	SinceBlow = 100.f;
	bLowNoted = false;
	Queue.Reset();
	QueueRest = 3.f;
	LaterRest = 2.5f;
	if (OfHero != Hero()->Data().HeroSeed)
	{
		// Another hero: what was to be told is none of theirs.
		OfHero = Hero()->Data().HeroSeed;
		Later.Reset();
		LikedNow.Reset();
		DislikedNow.Reset();
		NextFloor.Reset();
	}
	NoticeRest = FMath::Max(NoticeRest, 15.f);
	Now = GloamNotice::FNow();
	InRoom = INDEX_NONE;
	RoomFor = 0.f;
	for (const FName Each : NextFloor) { Now.Add(Each); }
	NextFloor.Reset();
	Nest.Reset();
	NestLook.Reset();
	Bundle.Reset();
	BundleLook.Reset();
	Guards.Reset();
	Kennel.Reset();
	bGuarded = false;
	GuardsOf = 0;

	const UGloamHero* Mine = Hero();
	const AGloamGameMode* Game = Mode();
	GloamYoungBody::Refresh(Mine->Data());
	Now.Add(GloamNotice::OfPlace(Game->GetFloorInfo().Biome), true);
	if (Game->IsAtMooring())
	{
		ShowKennel();
		const EGloamCompanion With = Mine->Data().With;
		if (GloamTrust::MayEnd(Mine->Data(), With))
		{
			const FText News = FText::Format(LOCTEXT("WantsTalk", "{0} has something to decide, and wants you there. Company, X."), GloamCompanyKeeperLocal::Short(With));
			if (!Later.ContainsByPredicate([&News](const FText& Each) { return Each.EqualTo(News); })) { Later.Add(News); }
		}
		return;
	}
	// Who has a scar shows it, and a habit can be seen from beside him.
	const FGloamLife& Life = Mine->Data().Life;
	if (Life.Scars.Num() > 0) { Now.Add(TEXT("Scar"), true); }
	for (const FGloamLifeScar& Each : Life.Scars) { Now.Add(GloamNotice::OfScar(Each.Scar), true); }
	for (const FGloamLifeHabit& Each : Life.Habits)
	{
		Now.Add(GloamNotice::OfHabit(Each.Habit), true);
		if (Each.Habit == TEXT("QuickVisitor") || Each.Habit == TEXT("ShortFuse")) { Now.Add(TEXT("Hasty"), true); }
		if (Each.Habit == TEXT("TidyFloor") || Each.Habit == TEXT("Packrat")) { Now.Add(TEXT("Thorough"), true); }
	}
	PlanNest();
	PlanGuards();
}

void UGloamCompanyKeeper::FloorBehind()
{
	using namespace GloamCompanyKeeperLocal;
	UGloamHero* Mine = Hero();
	if (!Mine) { return; }
	TArray<EGloamCompanion> Back;
	TArray<GloamYoung::FGrown> Grown;
	TArray<int32> Done;
	Mine->Change([&Back, &Grown, &Done](FGloamHeroSave& Save)
	{
		GloamTrust::FloorDone(Save, Back);
		GloamYoung::FloorDone(Save, Grown);
		GloamJobs::FloorDone(Save, Done);
		GloamJobs::Refresh(Save);
		return true;
	});
	// Told when the next floor can be seen: now a cover falls over everything.
	const FGloamHeroSave& Save = Mine->Data();
	for (const EGloamCompanion Who : Back)
	{
		Later.Add(FText::Format(LOCTEXT("BackAgain", "{0} is at the Mooring again. \"{1}\""), Short(Who), Word(Who, EWord::Back)));
	}
	for (const GloamYoung::FGrown& Each : Grown)
	{
		const FGloamYoungOne* One = GloamYoung::Find(Save, Each.Id);
		const GloamYoung::FKind* Kin = One ? GloamYoung::Kind(One->Kind) : nullptr;
		if (!Kin) { continue; }
		if (Each.Stage <= 1) { Later.Add(FText::Format(LOCTEXT("Hatched", "In the kennel an egg has opened: {0}, {1}"), FText::FromString(One->Name), GloamYoung::Describe(*One))); }
		else { Later.Add(FText::Format(LOCTEXT("Grown", "{0} has grown. New: {1}"), FText::FromString(One->Name), Kin->Skills[FMath::Clamp(Each.Stage - 1, 0, 2)].Name)); }
	}
	for (const int32 Index : Done)
	{
		if (!Save.Company.Jobs.IsValidIndex(Index)) { continue; }
		Later.Add(FText::Format(LOCTEXT("JobBack", "{0} is back from work and waits at the Mooring"), GloamJobs::NameOf(Save, WhoOf(Save.Company.Jobs[Index]))));
	}
	SaveNow();
}

void UGloamCompanyKeeper::PassFloors(int32 Count)
{
	for (int32 Index = 0; Index < FMath::Clamp(Count, 0, 200); ++Index) { FloorBehind(); }
	if (AtHome()) { ShowKennel(); }
}

bool UGloamCompanyKeeper::FindCell(int32 Which, FVector& OutAt) const
{
	using namespace GloamCompanyKeeperLocal;
	const AGloamGameMode* Game = Mode();
	if (!Game) { return false; }
	const FGloamFloorInfo& Info = Game->GetFloorInfo();
	const auto Fits = [Game, &Info, Which](const FIntPoint& Cell, bool bAlone)
	{
		if (((Cell.X + Cell.Y) & 1) != (Which & 1)) { return false; }
		const FVector At = Info.CellToWorld(Cell);
		for (const TWeakObjectPtr<AGloamUsable>& Entry : Game->Usables)
		{
			const AGloamUsable* Thing = Entry.Get();
			if (Thing && FVector::DistSquared2D(Thing->GetActorLocation(), At) < FMath::Square(450.0)) { return false; }
		}
		if (!bAlone) { return true; }
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Game->GetFoes())
		{
			const AGloamFoe* Foe = Entry.Get();
			if (Foe && Foe->IsUp() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(NestAlone)) { return false; }
		}
		return true;
	};
	FIntPoint Cell;
	if (!(Which == 0 && GloamCompanionPlaces::PickWaitingCell(Info, [&Fits](const FIntPoint& Each) { return Fits(Each, true); }, Cell))
		&& !GloamCompanionPlaces::PickWaitingCell(Info, [&Fits](const FIntPoint& Each) { return Fits(Each, false); }, Cell)) { return false; }
	OutAt = Info.CellToWorld(Cell);
	Game->Flow.FindFreeNear(Info.CellToWorld(Cell), 60.f, OutAt);
	OutAt.Z = 0.0;
	return true;
}

AActor* UGloamCompanyKeeper::PutLook(const FVector& At, FName Mesh, FName Fallback, float Scale) const
{
	const FName Wanted = GloamKitLib::MeshOr(this, Mesh, Fallback);
	AGloamCompanionHome* Look = GloamKitLib::Spawn<AGloamCompanionHome>(GetWorld(), At, FRotator(0.f, GloamConst::CameraYaw + 180.f, 0.f));
	if (!Look) { return nullptr; }
	Look->Dress(Wanted);
	Look->SetActorScale3D(FVector(Wanted == Mesh ? 1.f : Scale));
	Look->SetActorEnableCollision(false);                       // small things: nobody should get stuck on them
	return Look;
}

// ---------------------------------------------------------------- Nests

void UGloamCompanyKeeper::PlanNest()
{
	const UGloamHero* Mine = Hero();
	const AGloamGameMode* Game = Mode();
	if (!Mine || !Game) { return; }
	const FGloamFloorInfo& Info = Game->GetFloorInfo();
	const FGloamCompany& Company = Mine->Data().Company;
	if (Company.NestSeed == Info.Seed || Company.Young.Num() >= GloamYoung::Places(KennelStage()) || !GloamYoung::FloorHasOne(Info.Seed, Info.Floor, Info.bBossFloor)) { return; }
	FVector At;
	if (FindCell(0, At)) { SetNest(At, GloamYoung::OfFloor(Info.Seed, Info.Biome)); }
}

bool UGloamCompanyKeeper::SetNest(const FVector& At, const FGloamYoungOne& One)
{
	AGloamGameMode* Game = Mode();
	const GloamYoung::FKind* Kin = GloamYoung::Kind(One.Kind);
	AGloamUsable* Thing = Game && Kin ? Game->PlaceUsable(EGloamUsable::Folk, At) : nullptr;
	if (!Thing) { return false; }
	NestOne = One;
	NestBeast = NAME_None;
	Nest = Thing;
	if (One.EggFloors > 0) { NestLook = PutLook(At, TEXT("SM_YoungEgg"), TEXT("SM_BeastNest"), 0.5f); }
	else { NestLook = AGloamCompanion::BringYoung(GetWorld(), One, At, GloamConst::CameraYaw + 180.f); }
	Thing->OnUsed.BindUObject(this, &UGloamCompanyKeeper::OnNest);
	Thing->SetVerb(One.EggFloors > 0 ? FText::Format(LOCTEXT("VerbEgg", "Take the egg of a {0} home"), Kin->Name) : FText::Format(LOCTEXT("VerbYoung", "Hold out a hand to the young {0}"), Kin->Name));
	Thing->SetLight(FLinearColor(1.f, 0.82f, 0.55f), 22.f, 700.f);
	UE_LOG(LogGloam, Log, TEXT("COMPANY a %s %s waits at %s"), One.EggFloors > 0 ? TEXT("nest of a") : TEXT("young"), *One.Kind.ToString(), *At.ToCompactString());
	return true;
}

bool UGloamCompanyKeeper::LeaveYoung(const UObject* WorldContext, FName Beast, EGloamFoeKind Body, const FVector& At)
{
	UGloamCompanyKeeper* Keeper = Get(WorldContext);
	const UGloamHero* Mine = Keeper ? Keeper->Hero() : nullptr;
	const AGloamGameMode* Game = Keeper ? Keeper->Mode() : nullptr;
	const AGloamWizard* Me = AGloamWizard::Find(WorldContext);
	// One waits at a time: a nest that nobody has emptied stays what it is.
	const bool bOther = Keeper && Keeper->NestLook.IsValid();
	if (!Mine || !Game || !Me || bOther || !GloamDenYoung::Waits(Mine->Data(), Beast, Body, Keeper->KennelStage())) { return false; }
	const FGloamFloorInfo& Info = Game->GetFloorInfo();
	const FVector Aside = FVector::CrossProduct(FVector::UpVector, (At - Me->GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector));
	if (!Keeper->SetNest(Game->ClampToFloor(At, At + Aside * 190.0), GloamDenYoung::Roll(Info.Seed, Body, Info.Biome))) { return false; }
	Keeper->NestBeast = Beast;
	Keeper->ToastNow(LOCTEXT("DenYoung", "Something small has stayed behind in the bedding, and looks at you"));
	return true;
}

void UGloamCompanyKeeper::OnNest(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	UGloamHero* Mine = Hero();
	const AGloamGameMode* Game = Mode();
	if (!Mine || !Game || !Thing) { return; }
	const int32 Stage = KennelStage();
	const int32 Seed = Game->GetFloorInfo().Seed;
	int32 Id = 0;
	Mine->Change([this, Stage, Seed, &Id](FGloamHeroSave& Save)
	{
		Id = GloamYoung::Take(Save, NestOne, Stage);
		if (Id > 0 && NestBeast.IsNone()) { Save.Company.NestSeed = Seed; }
		else if (Id > 0) { GloamDenYoung::Taken(Save, NestBeast); }
		return Id > 0;
	});
	const FGloamYoungOne* One = GloamYoung::Find(Mine->Data(), Id);
	if (!One)
	{
		ToastNow(LOCTEXT("KennelFull", "There is no place left in the kennel"), false);
		return;
	}
	Thing->SetReady(false);
	Thing->SetLight(FLinearColor::White, 0.f);
	if (AActor* Look = NestLook.Get())
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Star, Look->GetActorLocation(), FVector::UpVector, 12, 140.f, 0.8f);
			Fx->CueUi(EGloamCue::ContractDone);
		}
		Look->Destroy();
	}
	ToastNow(One->EggFloors > 0 ? FText::Format(LOCTEXT("TookEgg", "An egg. In the kennel it opens after {0} floors."), One->EggFloors)
		: FText::Format(LOCTEXT("TookYoung", "{0}, {1}, goes ahead to the kennel"), FText::FromString(One->Name), GloamYoung::Describe(*One)));
	SaveNow();
}

void UGloamCompanyKeeper::ShowKennel()
{
	using namespace GloamCompanyKeeperLocal;
	for (const TWeakObjectPtr<AActor>& Each : Kennel) { if (AActor* Old = Each.Get()) { Old->Destroy(); } }
	Kennel.Reset();
	const UGloamHero* Mine = Hero();
	const AGloamGameMode* Game = Mode();
	if (!Mine || !Game || KennelStage() < 1) { return; }
	static const FVector Spots[] = { FVector(960.0, -1230.0, 0.0), FVector(1010.0, -1430.0, 0.0), FVector(840.0, -1400.0, 0.0), FVector(1060.0, -1080.0, 0.0) };
	static const FVector Eggs[] = { FVector(1010.0, -1590.0, 0.0), FVector(920.0, -1610.0, 0.0) };
	static_assert(UE_ARRAY_COUNT(Spots) == MostShown, "A place for each that is shown");
	const FGloamHeroSave& Save = Mine->Data();
	const FGloamCompanionState* Along = Save.Companions.Find(EGloamCompanion::Young);
	int32 Shown = 0;
	int32 Nests = 0;
	for (const FGloamYoungOne& Each : Save.Company.Young)
	{
		const int32 Id = Each.Id;
		if (Id == Save.Company.YoungAlong && Along && Along->bKnown) { continue; }       // UGloamCompanionKeeper places that one
		if (Save.Company.Jobs.ContainsByPredicate([Id](const FGloamJobRun& Run) { return Run.Young == Id && Run.Floors > 0; })) { continue; }
		if (Each.EggFloors > 0)
		{
			if (Nests < UE_ARRAY_COUNT(Eggs)) { Kennel.Add(PutLook(Eggs[Nests++], TEXT("SM_YoungEgg"), TEXT("SM_BeastNest"), 0.5f)); }
			continue;
		}
		if (Shown >= MostShown) { continue; }
		FVector At = Spots[Shown];
		Game->Flow.FindFreeNear(Spots[Shown], 45.f, At);
		At.Z = 0.0;
		Kennel.Add(AGloamCompanion::BringYoung(GetWorld(), Each, At, 100.f + 37.f * Shown));
		++Shown;
	}
}

// ---------------------------------------------------------------- What a job could not bring home

UGloamCompanyKeeper::FKeptGuards UGloamCompanyKeeper::KeepGuards() const
{
	FKeptGuards Out;
	const AGloamUsable* Thing = Bundle.Get();
	const UGloamHero* Mine = Hero();
	const int32 Seed = GuardsOf;
	if (!Thing || !Mine || Seed == 0 || !Mine->Data().Company.Jobs.ContainsByPredicate([Seed](const FGloamJobRun& Each) { return Each.Seed == Seed && GloamJobs::HasTrouble(Each); })) { return Out; }
	Out.Seed = Seed;
	Out.At = Thing->GetActorLocation();
	Out.At.Z = 0.0;
	for (const TWeakObjectPtr<AGloamFoe>& Each : Guards) { const AGloamFoe* Foe = Each.Get(); if (Foe && Foe->IsUp()) { Out.Numbers.Add(Foe->GetSpawn().Number); } }
	Out.bFelled = Out.Numbers.Num() == 0;
	return Out;
}

void UGloamCompanyKeeper::PlanGuards()
{
	const UGloamHero* Mine = Hero();
	const AGloamGameMode* Game = Mode();
	const FKeptGuards Kept = MoveTemp(KeptGuards);
	KeptGuards = FKeptGuards();
	if (Mine && Game && Kept.Seed != 0)
	{
		const int32 Before = Mine->Data().Company.Jobs.IndexOfByPredicate([&Kept](const FGloamJobRun& Each) { return Each.Seed == Kept.Seed && GloamJobs::HasTrouble(Each); });
		if (Before != INDEX_NONE) { SetGuards(Kept.At, Before, &Kept); return; }
	}
	if (!Mine || !Game || bGuardsElsewhere || Game->GetFloorInfo().bBossFloor) { return; }
	const int32 Job = GloamJobs::NextTrouble(Mine->Data());
	FVector At;
	if (Job != INDEX_NONE && FindCell(1, At)) { SetGuards(At, Job); }
}

bool UGloamCompanyKeeper::SetGuards(const FVector& At, int32 Job, const FKeptGuards* Kept)
{
	using namespace GloamCompanyKeeperLocal;
	const UGloamHero* Mine = Hero();
	AGloamGameMode* Game = Mode();
	if (!Mine || !Game || !Mine->Data().Company.Jobs.IsValidIndex(Job)) { return false; }
	const FGloamJobRun Run = Mine->Data().Company.Jobs[Job];
	const GloamJobs::FRow* Row = GloamJobs::Row(Run.Row);
	AGloamUsable* Thing = Row ? Game->PlaceUsable(EGloamUsable::Folk, At) : nullptr;
	if (!Thing) { return false; }
	Bundle = Thing;
	Thing->OnUsed.BindUObject(this, &UGloamCompanyKeeper::OnBundle);
	Thing->SetReady(false);
	Thing->SetLight(FLinearColor(1.f, 0.55f, 0.25f), 20.f, 700.f);
	BundleLook = PutLook(At, TEXT("SM_CompanyBundle"), TEXT("SM_SpecimenCrate"), 0.8f);
	Guards.Reset();
	// A floor that was saved brings its foes back by itself: those are taken, not added to. Whoever had fallen stays down.
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Game->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Guards.Num() >= GuardCount || !Foe || !Foe->IsUp() || Foe->GetKind() != Row->Foe) { continue; }
		if (Kept ? Kept->Numbers.Contains(Foe->GetSpawn().Number) : FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(GuardReach)) { Guards.Add(Foe); }
	}
	FRandomStream Rng(Run.Seed);
	const TArray<EGloamTrait> Traits = Game->RollTraits(Rng, 1, false);
	for (int32 Index = Guards.Num(); !Kept && Index < GuardCount; ++Index)
	{
		FGloamFoeSpawn Spawn;
		Spawn.Kind = Row->Foe;
		Spawn.Floor = FMath::Max(Game->GetFloorInfo().Floor, 1);
		if (Index == 0) { Spawn.Traits = Traits; }
		const FVector Beside = At + FRotator(0.f, 120.f * Index + 40.f, 0.f).Vector() * 190.0;
		Spawn.Location = Beside;
		Game->Flow.FindFreeNear(Beside, 50.f, Spawn.Location);
		if (AGloamFoe* Foe = Game->SpawnFoe(Spawn)) { Guards.Add(Foe); }
	}
	GuardsOf = Run.Seed;
	bGuarded = true;
	if (!Kept || !Kept->bFelled) { Later.Add(FText::Format(LOCTEXT("GuardsHere", "What {0} could not bring home lies on this floor. It is guarded."), GloamJobs::NameOf(Mine->Data(), WhoOf(Run)))); }
	UE_LOG(LogGloam, Log, TEXT("COMPANY %d guards of job %s at %s"), Guards.Num(), *Run.Row.ToString(), *At.ToCompactString());
	return true;
}

void UGloamCompanyKeeper::StepGuards()
{
	if (!bGuarded) { return; }
	for (const TWeakObjectPtr<AGloamFoe>& Each : Guards) { const AGloamFoe* Foe = Each.Get(); if (Foe && Foe->IsUp()) { return; } }
	bGuarded = false;
	if (AGloamUsable* Thing = Bundle.Get())
	{
		Thing->SetVerb(LOCTEXT("VerbBundle", "Take the other half"));
		Thing->SetReady(true);
		Thing->SetLight(FLinearColor(1.f, 0.82f, 0.5f), 30.f, 900.f);
	}
}

void UGloamCompanyKeeper::OnBundle(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	UGloamHero* Mine = Hero();
	if (!Mine || !Thing) { return; }
	const int32 Seed = GuardsOf;
	const bool bDone = Mine->Change([Seed](FGloamHeroSave& Save)
	{
		return GloamJobs::Settle(Save, Save.Company.Jobs.IndexOfByPredicate([Seed](const FGloamJobRun& Each) { return Each.Seed == Seed && GloamJobs::HasTrouble(Each); }));
	});
	Thing->SetReady(false);
	Thing->SetLight(FLinearColor::White, 0.f);
	if (AActor* Look = BundleLook.Get()) { Look->Destroy(); }
	if (!bDone) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::BountyDone); }
	ToastNow(LOCTEXT("BundleTaken", "The other half is yours. It lies with the rest at the Mooring: Company, jobs."));
	SaveNow();
}

// ---------------------------------------------------------------- For the page and the camp

bool UGloamCompanyKeeper::Order(EGloamCompanion Who, EGloamManner Manner)
{
	UGloamHero* Mine = Hero();
	if (!Mine || Manner >= EGloamManner::Count || !GloamTrust::IsHere(Mine->Data(), Who)) { return false; }
	Mine->Change([Who, Manner](FGloamHeroSave& Save)
	{
		FName& Kept = GloamTrust::BondFor(Save, Who).Manner;
		const FName New = GloamManner::IdOf(Manner);
		if (Kept == New) { return false; }
		Kept = New;
		return true;
	});
	AGloamCompanion* Friend = AGloamCompanion::With(this);
	if (Friend && Friend->GetWho() == Who)
	{
		Friend->SetManner(Manner);                              // at once, and they say so at once
		if (UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this)) { Keeper->Tell(Who, GloamManner::Answer(Manner, GloamIndex(Who) - 1), true); }
		SaidAgo = 0.f;
	}
	SaveNow();
	return true;
}

bool UGloamCompanyKeeper::BringYoung(int32 Id, FText& OutWhy)
{
	UGloamHero* Mine = Hero();
	UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this);
	if (!Mine || !Keeper) { return false; }
	if (!AtHome()) { OutWhy = LOCTEXT("WhyHome", "They wait at the Mooring. Ask there"); return false; }
	if (!GloamYoung::MayCome(Mine->Data(), Id)) { OutWhy = LOCTEXT("WhyNotCome", "It cannot come along now"); return false; }
	if (Mine->Data().With == EGloamCompanion::Young) { Keeper->Stay(); }              // one of them after the other
	if (!Mine->Change([Id](FGloamHeroSave& Save) { return GloamYoung::Choose(Save, Id); })) { return false; }
	GloamYoungBody::Refresh(Mine->Data());
	Keeper->Vacate(EGloamCompanion::Young);                     // the body that stood there was another one's
	const bool bCame = Keeper->Come(EGloamCompanion::Young);
	ShowKennel();
	SaveNow();
	return bCame;
}

int32 UGloamCompanyKeeper::Shorter() const
{
#if __has_include("Rules/GloamHome.h")
	if (const UGloamHero* Mine = Hero()) { return GloamHome::FloorsLess(Mine->Data()); }
#endif
	return 0;
}

bool UGloamCompanyKeeper::Send(int32 Offer, const GloamJobs::FWho& Who, FText& OutWhy, int32 FloorsLess)
{
	UGloamHero* Mine = Hero();
	if (!Mine) { return false; }
	if (!AtHome()) { OutWhy = LOCTEXT("WhyHomeJobs", "Jobs are given out at the Mooring"); return false; }
	if (!GloamJobs::MayGo(Mine->Data(), Who, &OutWhy)) { return false; }
	FloorsLess += Shorter();
	if (!Mine->Change([Offer, &Who, FloorsLess](FGloamHeroSave& Save) { return GloamJobs::Send(Save, Offer, Who, FloorsLess); })) { return false; }
	UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this);
	if (Who.Young <= 0) { if (Keeper) { Keeper->Vacate(Who.Who); } }
	else
	{
		if (Keeper && Mine->Data().Company.YoungAlong == Who.Young) { Keeper->Vacate(EGloamCompanion::Young); }
		ShowKennel();
	}
	SaveNow();
	return true;
}

bool UGloamCompanyKeeper::Collect(int32 Job, FText& OutWhat)
{
	UGloamHero* Mine = Hero();
	if (!Mine || !Mine->Data().Company.Jobs.IsValidIndex(Job)) { return false; }
	if (!AtHome()) { OutWhat = LOCTEXT("WhyHomePay", "It lies at the Mooring"); return false; }
	const FGloamJobRun Run = Mine->Data().Company.Jobs[Job];
	if (!GloamJobs::IsBack(Run)) { OutWhat = LOCTEXT("WhyNotBack", "Not back yet"); return false; }
	// Nothing is taken off the list before there is room for all of it.
	const GloamJobs::FPay Before = GloamJobs::PayOf(Mine->Data(), Run);
	if (Before.bItem && Mine->FreeCells() <= 0) { OutWhat = LOCTEXT("WhyPack", "The satchel is full"); return false; }
	if (Before.bEgg && Mine->Data().Company.Young.Num() >= GloamYoung::Places(KennelStage())) { OutWhat = LOCTEXT("WhyKennel", "There is no place left in the kennel"); return false; }
	if (Before.bLens)
	{
		FRandomStream Rng(Before.Seed);
		if (!Mine->AddLens(GloamRules::RollLens(Rng, Before.Level, 0.f))) { OutWhat = LOCTEXT("WhyTray", "The lens tray is full"); return false; }
	}
	if (Before.bItem)
	{
		FRandomStream Rng(Before.Seed);
		if (!Mine->AddItem(GloamRules::RollItem(Rng, Before.Level, Before.Rarity, EGloamSlot::None, Mine->HeroClass()))) { OutWhat = LOCTEXT("WhyPack", "The satchel is full"); return false; }
	}
	const int32 Stage = KennelStage();
	GloamJobs::FPay Pay;
	const bool bPaid = Mine->Change([Job, Stage, &Pay](FGloamHeroSave& Save)
	{
		if (!GloamJobs::Collect(Save, Job, Pay)) { return false; }
		for (const TPair<EGloamPart, int32>& Each : Pay.Parts) { GloamParts::Add(Save, Each.Key, Each.Value); }
		if (Pay.bEgg)
		{
			FRandomStream Rng(Pay.Seed);
			const EGloamBiome Anywhere = static_cast<EGloamBiome>(Rng.RandHelper(GloamCount<EGloamBiome>()));
			GloamYoung::Take(Save, GloamYoung::Roll(Rng, Anywhere, true), Stage);
		}
		return true;
	});
	if (!bPaid) { return false; }
	if (Pay.Filings > 0) { Mine->AddFilings(Pay.Filings); }
	TArray<FString> Came;
	if (Pay.Filings > 0) { Came.Add(FString::Printf(TEXT("%s"), *GloamWords::Filings(Pay.Filings))); }
	for (const TPair<EGloamPart, int32>& Each : Pay.Parts) { if (Each.Value > 0) { Came.Add(FString::Printf(TEXT("%d %s"), Each.Value, *GloamParts::Name(Each.Key).ToString())); } }
	if (Pay.bItem) { Came.Add(TEXT("a find for the satchel")); }
	if (Pay.bLens) { Came.Add(TEXT("a lens")); }
	if (Pay.bEgg) { Came.Add(TEXT("an egg")); }
	OutWhat = FText::FromString(FString::Join(Came, TEXT(", ")));
	ShowKennel();
	SaveNow();
	return true;
}

bool UGloamCompanyKeeper::Tell(EGloamCompanion Who)
{
	UGloamHero* Mine = Hero();
	if (!Mine || !Mine->Change([Who](FGloamHeroSave& Save) { return GloamTrust::Tell(Save, Who); })) { return false; }
	SaveNow();
	return true;
}

bool UGloamCompanyKeeper::End(EGloamCompanion Who, int32 Which)
{
	UGloamHero* Mine = Hero();
	if (!Mine || !Mine->Change([Who, Which](FGloamHeroSave& Save) { return GloamTrust::End(Save, Who, Which); })) { return false; }
	if (AGloamCompanion* Friend = AGloamCompanion::With(this)) { Friend->Regear(); }
	if (const GloamTrust::FEnding* Ending = GloamTrust::EndingOf(Mine->Data(), Who))
	{
		Say(Who, Ending->Lines);
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Banner(Ending->Title, Ending->Does); }
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::LevelUp); }
	SaveNow();
	return true;
}

int32 UGloamCompanyKeeper::Pair(int32 A, int32 B, FText& OutWhy)
{
	UGloamHero* Mine = Hero();
	const int32 Stage = KennelStage();
	if (!Mine) { return 0; }
	if (!AtHome()) { OutWhy = LOCTEXT("WhyHomeKennel", "That is done in the kennel, at the Mooring"); return 0; }
	if (!GloamYoung::MayPair(Mine->Data(), A, B, Stage, &OutWhy)) { return 0; }
	int32 Id = 0;
	Mine->Change([A, B, Stage, &Id](FGloamHeroSave& Save) { Id = GloamYoung::Pair(Save, A, B, Stage); return Id > 0; });
	if (Id > 0) { ShowKennel(); SaveNow(); }
	return Id;
}

bool UGloamCompanyKeeper::LetGo(int32 Id)
{
	UGloamHero* Mine = Hero();
	if (!Mine || !AtHome() || !Mine->Change([Id](FGloamHeroSave& Save) { return GloamYoung::LetGo(Save, Id); })) { return false; }
	if (UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this)) { if (!GloamTrust::IsHere(Mine->Data(), EGloamCompanion::Young)) { Keeper->Vacate(EGloamCompanion::Young); } }
	ShowKennel();
	SaveNow();
	return true;
}

bool UGloamCompanyKeeper::NameYoung(int32 Id, const FString& Name)
{
	UGloamHero* Mine = Hero();
	if (!Mine || !Mine->Change([Id, &Name](FGloamHeroSave& Save) { return GloamYoung::Rename(Save, Id, Name); })) { return false; }
	GloamYoungBody::Refresh(Mine->Data());
	SaveNow();
	return true;
}

// ---------------------------------------------------------------- For the console

bool UGloamCompanyKeeper::PutNest()
{
	const AGloamGameMode* Game = Mode();
	const AGloamWizard* Me = AGloamWizard::Find(this);
	if (!Game || !Me || !Game->IsFloorReady() || Game->IsAtMooring()) { return false; }
	const FVector Home = GloamKitLib::FeetOf(Me);
	FRandomStream Rng(FMath::Rand());
	return SetNest(Game->ClampToFloor(Home, Home + Me->GetActorForwardVector().GetSafeNormal2D() * 220.0), GloamYoung::Roll(Rng, Game->GetFloorInfo().Biome, Rng.FRand() < 0.5f));
}

bool UGloamCompanyKeeper::PutGuards()
{
	const UGloamHero* Mine = Hero();
	const AGloamGameMode* Game = Mode();
	FVector At;
	if (!Mine || !Game || !Game->IsFloorReady() || Game->IsAtMooring() || !FindCell(1, At)) { return false; }
	int32 Job = GloamJobs::NextTrouble(Mine->Data());
	if (Job == INDEX_NONE)                                      // only the console comes here: a job that went wrong just now
	{
		Hero()->Change([](FGloamHeroSave& Save)
		{
			FGloamJobRun& Run = Save.Company.Jobs.AddDefaulted_GetRef();
			Run.Row = GloamJobs::Rows()[FMath::RandHelper(GloamJobs::Rows().Num())].Id;
			Run.Who = GloamTrust::IdOf(EGloamCompanion::Isolt);
			Run.Floors = 0;
			Run.Seed = FMath::RandRange(1, MAX_int32 - 1);
			Run.Level = FMath::Max(Save.DeepestFloor, 1);
			Run.End = TEXT("Trouble");
			return true;
		});
		Job = GloamJobs::NextTrouble(Mine->Data());
	}
	return Job != INDEX_NONE && SetGuards(At, Job);
}

bool UGloamCompanyKeeper::WalkToBundle() const
{
	const AGloamUsable* Thing = Bundle.Get();
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Thing || !Wizard) { return false; }
	const FVector Beside = Thing->GetActorLocation() - FRotator(0.f, GloamConst::CameraYaw, 0.f).Vector() * 110.0;
	return Wizard->SetActorLocation(FVector(Beside.X, Beside.Y, Wizard->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
}

FString UGloamCompanyKeeper::Report() const
{
	const UGloamHero* Mine = Hero();
	if (!Mine) { return TEXT("COMPANY no hero of one's own"); }
	const FGloamHeroSave& Save = Mine->Data();
	FString Out = FString::Printf(TEXT("COMPANY %d floors done, kennel %d of %d places, %d jobs, %d offers, next remark in %.0f s, %d lines waiting"), Save.Company.FloorsDone,
		Save.Company.Young.Num(), GloamYoung::Places(KennelStage()), Save.Company.Jobs.Num(), Save.Company.Offers.Num(), FMath::Max(NoticeRest, 0.f), Queue.Num());
	for (int32 Index = 1; Index <= GloamIndex(EGloamCompanion::OldNan); ++Index)
	{
		const EGloamCompanion Who = static_cast<EGloamCompanion>(Index);
		if (!GloamCompanions::Known(Save, Who)) { continue; }
		const FGloamBond& Bond = GloamTrust::Bond(Save, Who);
		FName Likes[2];
		FName Dislike;
		GloamTrust::Temper(Save, Who, Likes, Dislike);
		const GloamTrust::FSecret* Secret = GloamTrust::SecretOf(Save, Who);
		Out += FString::Printf(TEXT("\n  %s: trust %.0f (best %.0f)%s, %s, likes %s %s, not %s, secret %s%s wish %d%s, leans %d:%d, ending %s"), *GloamTrust::IdOf(Who).ToString(), GloamTrust::Now(Save, Who),
			GloamTrust::Best(Save, Who), Bond.bAway ? TEXT(" AWAY") : Bond.bWarned ? TEXT(" warned") : TEXT(""), *GloamManner::Name(GloamManner::FromId(Bond.Manner)).ToString(),
			*Likes[0].ToString(), *Likes[1].ToString(), *Dislike.ToString(), Secret ? *Secret->Id.ToString() : TEXT("none"), Bond.bSecret ? TEXT(" told,") : TEXT(","), Bond.Wish,
			Bond.bWishDone ? TEXT(" done") : TEXT(""), Bond.LeanA, Bond.LeanB, *Bond.Ending.ToString());
	}
	for (const FGloamYoungOne& Each : Save.Company.Young)
	{
		Out += FString::Printf(TEXT("\n  #%d %s, %s, %s and %s, %d floors, trust %.0f%s"), Each.Id, *Each.Name, *GloamYoung::Describe(Each).ToString(), *Each.TraitA.ToString(), *Each.TraitB.ToString(),
			Each.Floors, GloamYoung::TrustOf(Save, Each), Each.Id == Save.Company.YoungAlong ? TEXT(", chosen") : TEXT(""));
	}
	for (const FGloamJobRun& Each : Save.Company.Jobs) { Out += FString::Printf(TEXT("\n  job %s: %s, %d floors left, ends %s"), *Each.Row.ToString(), *GloamJobs::NameOf(Save, GloamCompanyKeeperLocal::WhoOf(Each)).ToString(), Each.Floors, *Each.End.ToString()); }
	return Out;
}

#if !UE_BUILD_SHIPPING
namespace GloamCompanyConsole
{
	void Answer(const TCHAR* What, bool bDone) { UE_LOG(LogGloam, Display, TEXT("COMPANY %s: %s"), What, bDone ? TEXT("done") : TEXT("not possible now")); }
	EGloamCompanion WhoOf(const TArray<FString>& Args) { return Args.Num() > 0 ? GloamCompanions::FromName(Args[0]) : EGloamCompanion::None; }

	void ReportCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (const UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Keeper->Report()); }
	}

	void TrustCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const EGloamCompanion Who = WhoOf(Args);
		if (!Hero || !GloamCompanions::IsReal(Who) || Args.Num() < 2) { Answer(TEXT("trust"), false); return; }
		const float Goal = FMath::Clamp(FCString::Atof(*Args[1]), GloamTrust::Least, GloamTrust::Most);
		Answer(TEXT("trust"), Hero->Change([Who, Goal](FGloamHeroSave& Save)
		{
			GloamCompanions::Meet(Save, Who);
			float Free = 0.f;
			return GloamTrust::Move(Save, Who, Goal - GloamTrust::Now(Save, Who), Free, 1000.f).By != 0.f;
		}));
		if (AGloamCompanion* Friend = AGloamCompanion::With(World)) { Friend->Regear(); }
	}

	void MannerCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World);
		const AGloamCompanion* Friend = AGloamCompanion::With(World);
		Answer(TEXT("manner"), Keeper && Friend && Args.Num() > 0 && Keeper->Order(Friend->GetWho(), static_cast<EGloamManner>(FMath::Clamp(FCString::Atoi(*Args[0]), 0, 2))));
	}

	void TalkCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World);
		Answer(TEXT("talk"), Keeper && Keeper->TalkAtCamp());
	}

	void EndCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World);
		Answer(TEXT("end"), Keeper && Args.Num() > 1 && Keeper->End(WhoOf(Args), FMath::Clamp(FCString::Atoi(*Args[1]) - 1, 0, 1)));
	}

	void DeedCommand(const TArray<FString>& Args, UWorld* World)
	{
		const bool bKnown = Args.Num() > 0 && GloamTrust::Deed(FName(*Args[0]));
		if (bKnown) { UGloamCompanyKeeper::Did(World, FName(*Args[0])); }
		Answer(TEXT("deed"), bKnown);
	}

	// Straight into the kennel, whatever its places: the tours have no harbour of their own.
	void YoungCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const FName Kind = Args.Num() > 0 ? FName(*Args[0]) : GloamYoung::Kinds()[0].Id;
		if (!Hero || !GloamYoung::Kind(Kind)) { Answer(TEXT("young"), false); return; }
		const int32 Floors = Args.Num() > 1 ? FMath::Max(FCString::Atoi(*Args[1]), 0) : 0;
		UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(World);
		if (Keeper && Hero->Data().With == EGloamCompanion::Young) { Keeper->Stay(); }              // one of them after the other
		FRandomStream Rng(FMath::Rand());
		int32 Id = 0;
		Hero->Change([&Rng, &Id, Kind, Floors](FGloamHeroSave& Save)
		{
			FGloamYoungOne One = GloamYoung::Roll(Rng, EGloamBiome::KelpGardens, false);
			One.Kind = Kind;
			One.Floors = Floors;
			Id = GloamYoung::Take(Save, One, 3);
			return Id > 0 && GloamYoung::Choose(Save, Id);
		});
		GloamYoungBody::Refresh(World);
		if (Keeper) { Keeper->Vacate(EGloamCompanion::Young); }
		Answer(TEXT("young"), Id > 0 && Keeper && Keeper->Come(EGloamCompanion::Young));
	}

	void NestCommand(const TArray<FString>& Args, UWorld* World) { UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World); Answer(TEXT("nest"), Keeper && Keeper->PutNest()); }
	void DenYoungCommand(const TArray<FString>& Args, UWorld* World)
	{
		const GloamTrails::FBeast* Row = GloamTrails::Find(Args.Num() > 0 ? FName(*Args[0]) : FName(TEXT("SaltHound")));
		const AGloamWizard* Me = AGloamWizard::Find(World);
		Answer(TEXT("young one of the den"), Row && Me && UGloamCompanyKeeper::LeaveYoung(World, Row->Id, Row->Body, Me->GetActorLocation() + Me->GetActorForwardVector() * 200.0));
	}
	void GuardsCommand(const TArray<FString>& Args, UWorld* World) { UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World); Answer(TEXT("guards"), Keeper && Keeper->PutGuards()); }
	void BundleCommand(const TArray<FString>& Args, UWorld* World) { UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World); Answer(TEXT("bundle"), Keeper && Keeper->WalkToBundle()); }
	void RemarkCommand(const TArray<FString>& Args, UWorld* World) { UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World); Answer(TEXT("remark"), Keeper && Keeper->RemarkNow()); }
	void NoticedCommand(const TArray<FString>& Args, UWorld* World) { if (const UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Keeper->Noticed()); } }
	void RemarkOnCommand(const TArray<FString>& Args, UWorld* World) { UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World); Answer(TEXT("remark on"), Keeper && Args.Num() > 0 && Keeper->RemarkOn(FName(*Args[0]))); }

	void FloorsCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(World);
		if (Keeper) { Keeper->PassFloors(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1); }
		Answer(TEXT("floors"), Keeper != nullptr);
	}

	void PageCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() > 0) { UGloamCompanionKeeper::LookingAt() = WhoOf(Args); }
		if (UGloamUi* Ui = UGloamUi::Get(World)) { Ui->OpenScreen(EGloamScreen::Company); }
	}

	using FRun = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs ReportConsole(TEXT("Gloam.Company.Report"), TEXT("Trust, secrets, leanings, young ones, jobs"), FRun::CreateStatic(&ReportCommand));
	FAutoConsoleCommandWithWorldAndArgs TrustConsole(TEXT("Gloam.Company.Trust"), TEXT("Gloam.Company.Trust <who> <-20..100>"), FRun::CreateStatic(&TrustCommand));
	FAutoConsoleCommandWithWorldAndArgs MannerConsole(TEXT("Gloam.Company.Manner"), TEXT("Gloam.Company.Manner <0 near|1 ahead|2 away>: for whoever is along"), FRun::CreateStatic(&MannerCommand));
	FAutoConsoleCommandWithWorldAndArgs TalkConsole(TEXT("Gloam.Company.Talk"), TEXT("As if at a camp: the secret if it is time, else a remark"), FRun::CreateStatic(&TalkCommand));
	FAutoConsoleCommandWithWorldAndArgs EndConsole(TEXT("Gloam.Company.End"), TEXT("Gloam.Company.End <who> <1|2>: they choose, if they may"), FRun::CreateStatic(&EndCommand));
	FAutoConsoleCommandWithWorldAndArgs DeedConsole(TEXT("Gloam.Company.Deed"), TEXT("Gloam.Company.Deed <LeaderFelled|LateDodge|...>: as if it had just been done"), FRun::CreateStatic(&DeedCommand));
	FAutoConsoleCommandWithWorldAndArgs YoungConsole(TEXT("Gloam.Company.Young"), TEXT("Gloam.Company.Young <Hound|Crab|Jelly|Boar|Owl|Eel|Ray|Moth> [floors]: comes along at once"), FRun::CreateStatic(&YoungCommand));
	FAutoConsoleCommandWithWorldAndArgs NestConsole(TEXT("Gloam.Company.Nest"), TEXT("An egg or a young one before the hero"), FRun::CreateStatic(&NestCommand));
	FAutoConsoleCommandWithWorldAndArgs GuardsConsole(TEXT("Gloam.Company.Guards"), TEXT("Puts up the guards of a job that ended in trouble"), FRun::CreateStatic(&GuardsCommand));
	FAutoConsoleCommandWithWorldAndArgs BundleConsole(TEXT("Gloam.Company.Bundle"), TEXT("Puts the hero beside the other half of a job"), FRun::CreateStatic(&BundleCommand));
	FAutoConsoleCommandWithWorldAndArgs RemarkConsole(TEXT("Gloam.Company.Remark"), TEXT("They notice something now"), FRun::CreateStatic(&RemarkCommand));
	FAutoConsoleCommandWithWorldAndArgs DenYoungConsole(TEXT("Gloam.Company.DenYoung"), TEXT("Gloam.Company.DenYoung [SaltHound|ThreadOwl|...]: as if this beast had just been calmed here. Needs a kennel"), FRun::CreateStatic(&DenYoungCommand));
	FAutoConsoleCommandWithWorldAndArgs RemarkOnConsole(TEXT("Gloam.Company.RemarkOn"), TEXT("Gloam.Company.RemarkOn <Room.Whale|Habit.Packrat|...>: this line, now"), FRun::CreateStatic(&RemarkOnCommand));
	FAutoConsoleCommandWithWorldAndArgs NoticedConsole(TEXT("Gloam.Company.Noticed"), TEXT("What they could speak about here and now, into the log"), FRun::CreateStatic(&NoticedCommand));
	FAutoConsoleCommandWithWorldAndArgs FloorsConsole(TEXT("Gloam.Company.Floors"), TEXT("Gloam.Company.Floors [count]: as if so many floors had been walked"), FRun::CreateStatic(&FloorsCommand));
	FAutoConsoleCommandWithWorldAndArgs PageConsole(TEXT("Gloam.Company.Page"), TEXT("Gloam.Company.Page [who]"), FRun::CreateStatic(&PageCommand));
}
#endif

#undef LOCTEXT_NAMESPACE
