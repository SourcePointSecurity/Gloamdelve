// Hero slots, saving and options. A save is written to the backup slot first, then to the main slot, always in order.
#include "GloamGameInstance.h"
#include "Rules/GloamChart.h"
#include "Hero/GloamLifeHand.h"

#include "Async/Async.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamHarbour.h"
#include "GloamHero.h"
#include "GloamHeroBackups.h"
#include "GloamHeroSlots.h"
#include "GloamRules.h"
#include "GloamSaveDisk.h"
#include "GloamStash.h"
#include "GloamUi.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "PlatformFeatures.h"
#include "Rules/GloamLastRun.h"
#include "Rules/GloamUpgrade.h"
#include "SaveGameSystem.h"
#include "UObject/Package.h"
#include "World/GloamArrival.h"
#include "World/GloamFloorKeeper.h"

#define LOCTEXT_NAMESPACE "GloamGameInstance"

namespace GloamGameInstanceLocal
{
	FGloamOptions Tidy(FGloamOptions Options)
	{
		const FGloamOptions Defaults;
		const auto Fix = [](float& Value, float Low, float High, float Default)
		{
			Value = FMath::IsFinite(Value) ? FMath::Clamp(Value, Low, High) : Default;
		};
		Fix(Options.MasterVolume, 0.f, 1.f, Defaults.MasterVolume);
		Fix(Options.EffectsVolume, 0.f, 1.f, Defaults.EffectsVolume);
		Fix(Options.AmbienceVolume, 0.f, 1.f, Defaults.AmbienceVolume);
		Fix(Options.ShakeScale, 0.f, 2.f, Defaults.ShakeScale);
		Fix(Options.MoveDeadZone, 0.05f, 0.80f, Defaults.MoveDeadZone);
		Fix(Options.AimDeadZone, 0.05f, 0.80f, Defaults.AimDeadZone);
		Fix(Options.AimAssist, 0.f, 1.f, Defaults.AimAssist);
		return Options;
	}

	FGloamHeroCopy Describe(const FGuid& Id, const UGloamSave* Found)
	{
		FGloamHeroCopy Copy;
		FGloamHeroSummary& Row = Copy.Who;
		Row.Id = Id;
		if (!Found)
		{
			Row.HeroName = LOCTEXT("Unreadable", "Unreadable").ToString();
			Row.bDamaged = true;
			return Copy;
		}
		Row.HeroName = Found->Hero.HeroName;
		Row.HeroClass = Found->Hero.HeroClass < EGloamHeroClass::Count ? Found->Hero.HeroClass : EGloamHeroClass::Wizard;
		Row.Level = Found->Hero.Level;
		Row.CurrentFloor = Found->Hero.CurrentFloor;
		Row.DeepestFloor = Found->Hero.DeepestFloor;
		Row.SecondsPlayed = Found->Hero.SecondsPlayed;
		Row.LastPlayed = Found->Hero.LastPlayed;
		Copy.Filings = Found->Hero.Filings;
		Copy.BossesFelled = Found->Hero.BossesFelled;
		return Copy;
	}

	// The bytes of a copy, read and understood.
	bool ReadCopy(const FGuid& Id, const FGloamBackupEntry& Entry, FGloamHeroCopy& Out)
	{
		TArray<uint8> Bytes;
		const UGloamSave* Found = FGloamBackups::ReadWhole(Entry.Path, Bytes) ? GloamSaveLocal::Unpack<UGloamSave>(Bytes) : nullptr;
		if (!Found)
		{
			UE_LOG(LogGloam, Warning, TEXT("This copy cannot be read and is left out: %s"), *Entry.Path);
			return false;
		}
		Out = Describe(Id, Found);
		Out.Number = Entry.Number;
		Out.Taken = Entry.Taken;
		return true;
	}

	bool IdOf(FString Slot, FGuid& Out)
	{
		return Slot.RemoveFromStart(GloamSaveLocal::SlotStart) && FGuid::ParseExact(Slot, EGuidFormats::Digits, Out);
	}
}

// ---------------------------------------------------------------- Lookup and lifetime

UGloamGameInstance* UGloamGameInstance::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetGameInstance<UGloamGameInstance>() : nullptr;
}

UGloamHero* UGloamGameInstance::HeroOf(const UObject* WorldContext)
{
	const UGloamGameInstance* Game = Get(WorldContext);
	return Game ? Game->GetHero() : nullptr;
}

void UGloamGameInstance::Init()
{
	GloamLastRun::Begin();
	GloamUpgrade::PreserveOldRoster();             // before options, stash or harbour can be rewritten
	Backups = MakeShared<FGloamBackups>(FGloamBackups::LiveFolder(), FGloamBackups::ShelfFolder());
	LoadOptions();                           // before the subsystems, which read the volumes
	Stash = NewObject<UGloamStash>(this);
	Stash->Load();
	Harbour = NewObject<UGloamHarbour>(this);
	Harbour->Load();
	Super::Init();
}

void UGloamGameInstance::Shutdown()
{
	SaveHero(true);
	Detach();
	if (bOptionsDirty)
	{
		WriteOptions();
	}
	StopTimers();
	if (DiskPtr)
	{
		if (DiskPtr->Owes()) { DiskPtr->PayOwed(); }
		if (DiskPtr->Owes()) { GloamLastRun::Note(TEXT("the last save could not be written, so the one before it counts")); }
	}
	GloamLastRun::End();
	Super::Shutdown();
}

FGloamSaveDisk& UGloamGameInstance::Disk() const
{
	if (!DiskPtr)
	{
		DiskPtr = MakeShared<FGloamSaveDisk>();
	}
	return *DiskPtr;
}

void UGloamGameInstance::StopTimers()
{
	FTSTicker::RemoveTicker(HeroTimer);
	FTSTicker::RemoveTicker(OptionsTimer);
	HeroTimer.Reset();
	OptionsTimer.Reset();
}

void UGloamGameInstance::Attach(const FGloamHeroSave& Data, bool bTemporary)
{
	Hero = NewObject<UGloamHero>(this);
	Hero->LoadFrom(Data);
	bTemporaryHero = bTemporary;
	CopiedLevel = Hero->Data().Level;
	CopiedBosses = Hero->Data().BossesFelled;
	Hero->OnChanged.AddUObject(this, &UGloamGameInstance::OnHeroChanged);
	Hero->OnLevelUp.AddUObject(this, &UGloamGameInstance::OnHeroLevelUp);
	if (Harbour) { Harbour->HeroCame(Hero); }
}

void UGloamGameInstance::Detach()
{
	UGloamFloorKeeper::HeroLeft(*this);      // first of all, while the hero is still there
	OwnHero.Reset();                         // if a lent hero was here: the own one was written before
	FTSTicker::RemoveTicker(HeroTimer);
	HeroTimer.Reset();
	if (Harbour) { Harbour->HeroWent(); }
	if (Hero)
	{
		Hero->OnChanged.RemoveAll(this);
		Hero->OnLevelUp.RemoveAll(this);
		Hero = nullptr;
	}
	bTemporaryHero = false;
	if (Stash)
	{
		Stash->EndPlayAlong();
	}
}

// ---------------------------------------------------------------- Heroes

TArray<FGloamHeroSummary> UGloamGameInstance::ListHeroes() const
{
	Disk().Finish();

	TArray<FString> Slots;
	if (ISaveGameSystem* System = IPlatformFeaturesModule::Get().GetSaveGameSystem())
	{
		System->GetSaveGameNames(Slots, 0);
	}
	TSet<FGuid> Ids;                         // a hero counts even when only its backup is left
	for (FString Slot : Slots)
	{
		Slot.RemoveFromEnd(GloamSaveLocal::BackupEnd);
		FGuid Id;
		if (GloamGameInstanceLocal::IdOf(Slot, Id))
		{
			Ids.Add(Id);
		}
	}

	TArray<FGloamHeroSummary> List;
	for (const FGuid& Id : Ids)
	{
		List.Add(GloamGameInstanceLocal::Describe(Id, GloamSaveLocal::ReadHero(Id)).Who);
	}
	List.Sort([](const FGloamHeroSummary& A, const FGloamHeroSummary& B) { return A.LastPlayed > B.LastPlayed; });
	return List;
}

TArray<FGloamHeroSummary> UGloamGameInstance::ListHeroSlots() const
{
	const auto Live = ListHeroes(); // finishes earlier writes, then reads only real heroes
	return GloamHeroSlots::Arrange(Live, GloamHeroSlots::ReadOrder());
}

void UGloamGameInstance::RememberSlots(TArray<FGloamHeroSummary> Slots) const
{
	auto Task = Disk().Queue([Rows = MoveTemp(Slots)]() { return GloamHeroSlots::WriteOrder(Rows); });
	if (!Task.GetResult())
	{
		// Hero and backup saves already succeeded, so keep them available even if the small order file is missing.
		UE_LOG(LogGloam, Warning, TEXT("The order of the hero slots could not be saved. All live saves are still available."));
	}
}

bool UGloamGameInstance::CreateHero(const FString& Name, bool bTemporary, EGloamHeroClass Class, int32 SlotNumber)
{
	TArray<FGloamHeroSummary> Slots;
	if (!bTemporary)
	{
		// Recheck at commit, not just on the title screen. A rejected choice leaves the current hero attached.
		Slots = ListHeroSlots();
		SlotNumber = GloamHeroSlots::Available(Slots, SlotNumber);
		if (!SlotNumber) { return false; }
	}
	ReleaseHero();

	FGloamHeroSave Fresh;
	Fresh.Id = FGuid::NewGuid();
	Fresh.HeroName = Name.TrimStartAndEnd().Left(GloamSaveLocal::LongestName);
	Fresh.HeroClass = Class < EGloamHeroClass::Count ? Class : EGloamHeroClass::Wizard;
	Fresh.HeroSeed = static_cast<int32>(GetTypeHash(FGuid::NewGuid()));
	Fresh.Below.LandsFrom = 1;               // a new hero knows the regions of round five from the start
	Fresh.Below.AtlasFrom = GloamChart::RegionsFrom;
	Fresh.LastPlayed = FDateTime::UtcNow();
	Fresh.Worn.Add(EGloamSlot::Weapon, GloamRulesInner::PlainItem(GloamRules::Class(Fresh.HeroClass).StartWeapon, 1));
	Fresh.Worn[EGloamSlot::Weapon].bSeen = true;
	Attach(Fresh, bTemporary);               // LoadFrom fills in the starting attributes, spells and buttons

	if (!bTemporary)
	{
		Disk().SetGood(GloamSaveLocal::SlotFor(Fresh.Id), TArray<uint8>());
		if (!WriteHero(true))
		{
			Detach();                        // better to say so now than to lose hours of play later
			Disk().Forgive(GloamSaveLocal::SlotFor(Fresh.Id));       // or he would turn up by himself once there is room again
			if (UGameplayStatics::DoesSaveGameExist(GloamSaveLocal::BackupFor(Fresh.Id), 0)) { UGameplayStatics::DeleteGameInSlot(GloamSaveLocal::BackupFor(Fresh.Id), 0); }
			return false;
		}
		Slots[SlotNumber - 1].Id = Fresh.Id;
		RememberSlots(MoveTemp(Slots));
	}
	return true;
}

bool UGloamGameInstance::SelectHero(const FGuid& Id)
{
	ReleaseHero();
	if (Disk().Owes()) { Disk().PayOwed(); }     // else an older state would be read

	bool bFromBackup = false;
	TArray<uint8> Bytes = Id.IsValid() ? Disk().Unwritten(GloamSaveLocal::SlotFor(Id)) : TArray<uint8>();      // still no room: he goes on as he was left
	const UGloamSave* Found = GloamSaveLocal::Unpack<UGloamSave>(Bytes);
	if (!Found && Id.IsValid()) { Found = GloamSaveLocal::ReadHero(Id, &Bytes, &bFromBackup); }
	if (!Found)
	{
		UE_LOG(LogGloam, Warning, TEXT("Hero %s could not be loaded."), *Id.ToString());
		return false;
	}
	FGloamHeroSave Data = Found->Hero;
	Data.Id = Id;                            // the slot name decides
	if (Stash)
	{
		// After a damaged file an older copy of the hero may still hold what has gone into the stash since.
		const auto Settle = [this](FGloamItem& Item)
		{
			if (Item.IsValid() && Stash->Holds(Item.Id))
			{
				UE_LOG(LogGloam, Warning, TEXT("'%s' is in the stash already, so the hero does not have it."), *Item.Name);
				Item.Clear();
			}
		};
		for (FGloamItem& Item : Data.Pack) { Settle(Item); }
		Settle(Data.SecondWeapon);   // a backup can predate putting the spare weapon into the shared chest
		for (TPair<EGloamSlot, FGloamItem>& Pair : Data.Worn) { Settle(Pair.Value); }
		for (TPair<EGloamCompanion, FGloamCompanionState>& Pair : Data.Companions) { for (FGloamItem& Item : Pair.Value.Gear) { Settle(Item); } }
	}
	if (Harbour) { GloamHarbour::Repair(Data, Harbour->Data()); }
	Disk().SetGood(GloamSaveLocal::SlotFor(Id), Bytes);
	UGloamFloorKeeper::HeroRead(*this, Id, Bytes);
	KeepCopies(GloamSaveLocal::SlotFor(Id), MoveTemp(Bytes));    // in the queue before anything this hero will write
	Attach(Data, false);
	if (bFromBackup)
	{
		UE_LOG(LogGloam, Warning, TEXT("Hero %s was loaded from its backup."), *Id.ToString());
		if (UGloamUi* Ui = GetWorld() ? UGloamUi::Get(this) : nullptr)
		{
			Ui->Toast(LOCTEXT("FromBackup", "The last save was damaged. An earlier one was loaded."));
		}
	}
	return true;
}

bool UGloamGameInstance::DeleteHero(const FGuid& Id)
{
	if (!Id.IsValid()) { return false; }
	// The caller may be passing the current hero's own Id by reference.
	const FGuid Target = Id;
	const FString Main = GloamSaveLocal::SlotFor(Target);
	const FString Backup = GloamSaveLocal::BackupFor(Target);
	auto Slots = ListHeroSlots();
	const int32 Place = GloamHeroSlots::Find(Slots, Target);
	if (!Place) { return false; }

	// Keep the latest playable state under Lost heroes. A copy failure must leave the
	// original in place, including when the only good file is the secondary save.
	if (Hero && Hero->Data().Id == Target && !bTemporaryHero) { SaveHero(true); }
	if (Disk().Owes()) { Disk().PayOwed(); }
	if (!Disk().Unwritten(Main).IsEmpty()) { return false; }
	if (Backups && !Slots[Place - 1].bDamaged)
	{
		// A whole primary can still be unreadable here (for example, a newer save version).
		// Preserve that file too, but the copy shown in Lost heroes must be the one we can play.
		TArray<uint8> Playable;
		bool bFromBackup = false;
		if (!GloamSaveLocal::ReadHero(Target, &Playable, &bFromBackup)) { return false; }
		auto Copy = Disk().Queue([Shelf = Backups, Main, Now = FDateTime::UtcNow(), bFromBackup, Playable = MoveTemp(Playable)]()
		{
			if (bFromBackup && !Shelf->KeepLive(Main, Now)) { return false; }
			return Shelf->Keep(Main, Playable, Now) != EGloamKept::Failed;
		});
		if (!Copy.GetResult()) { return false; }
	}

	if (Hero && Hero->Data().Id == Target) { Detach(); }
	Disk().Forgive(Main);
	// Remove the secondary first. A partial deletion still lists the remaining hero.
	for (const FString& Slot : { Backup, Main })
	{
		if (UGameplayStatics::DoesSaveGameExist(Slot, 0) && !UGameplayStatics::DeleteGameInSlot(Slot, 0)) { return false; }
	}
	if (UGameplayStatics::DoesSaveGameExist(Main, 0) || UGameplayStatics::DoesSaveGameExist(Backup, 0)) { return false; }
	Slots[Place - 1] = FGloamHeroSummary();
	RememberSlots(MoveTemp(Slots));
	return true;
}

void UGloamGameInstance::ReleaseHero()
{
	SaveHero(false);
	Detach();
}

void UGloamGameInstance::SaveHero(bool bBlocking)
{
	if (UGloamLifeHand* Life = UGloamLifeHand::Get(this)) { Life->Flush(); }      // what was counted since the last floor
	WriteHero(bBlocking);
}

bool UGloamGameInstance::WriteHero(bool bBlocking)
{
	FTSTicker::RemoveTicker(HeroTimer);
	HeroTimer.Reset();
	if (!Hero || bTemporaryHero)
	{
		return false;
	}
	if (UGloamFloorKeeper::Postpones(*this, bBlocking)) { return true; }     // written at the end of this frame, together with the floor
	const GloamArrival::FStep Timed("save: hero and floor");
	UGloamSave* Object = NewObject<UGloamSave>(GetTransientPackage());
	Object->Version = GloamConst::SaveVersion;
	Object->Hero = Hero->Data();
	Object->Hero.LastPlayed = FDateTime::UtcNow();

	const FGuid& Id = Object->Hero.Id;
	TArray<uint8> Bytes = GloamSaveLocal::Pack(Object);
	UGloamFloorKeeper::Append(*this, Id, Bytes);
	UE::Tasks::TTask<bool> Task = Disk().Write(GloamSaveLocal::SlotFor(Id), GloamSaveLocal::BackupFor(Id), Bytes,
		[WeakThis = TWeakObjectPtr<UGloamGameInstance>(this)]()
		{
			AsyncTask(ENamedThreads::GameThread, [WeakThis]()
			{
				if (UGloamGameInstance* Game = WeakThis.Get())
				{
					Game->NoteSaveFailed();
				}
			});
		});
	if (FGloamBackups::IsDue(CopiedBosses, Object->Hero.BossesFelled, CopiedLevel, Object->Hero.Level))
	{
		CopiedBosses = Object->Hero.BossesFelled;
		CopiedLevel = Object->Hero.Level;
		KeepCopies(GloamSaveLocal::SlotFor(Id), Bytes);
	}
	return bBlocking ? Task.GetResult() : true;
}

// ---------------------------------------------------------------- Older copies

void UGloamGameInstance::KeepCopies(const FString& HeroSlot, TArray<uint8> Bytes) const
{
	if (!Backups)
	{
		return;
	}
	Disk().Queue([Shelf = Backups, HeroSlot, StashSlot = Stash ? Stash->SlotName() : FString(),
		HarbourSlot = Harbour ? Harbour->SlotName() : FString(), Bytes = MoveTemp(Bytes), Now = FDateTime::UtcNow()]()
	{
		const bool bHero = Shelf->Keep(HeroSlot, Bytes, Now) != EGloamKept::Failed;
		const bool bStash = StashSlot.IsEmpty() || Shelf->KeepLive(StashSlot, Now);
		const bool bHarbour = HarbourSlot.IsEmpty() || Shelf->KeepLive(HarbourSlot, Now) || !UGameplayStatics::DoesSaveGameExist(HarbourSlot, 0);
		return bHero && bStash && bHarbour;
	});
}

TArray<FGloamHeroCopy> UGloamGameInstance::ListCopies(const FGuid& Id) const
{
	TArray<FGloamHeroCopy> List;
	if (Backups && Id.IsValid())
	{
		Disk().Finish();
		for (const FGloamBackupEntry& Entry : Backups->Entries(GloamSaveLocal::SlotFor(Id)))
		{
			FGloamHeroCopy Copy;
			if (GloamGameInstanceLocal::ReadCopy(Id, Entry, Copy))
			{
				List.Add(MoveTemp(Copy));
			}
		}
	}
	return List;
}

TArray<FGloamHeroCopy> UGloamGameInstance::ListLostHeroes() const
{
	TArray<FGloamHeroCopy> List;
	if (!Backups)
	{
		return List;
	}
	Disk().Finish();
	for (const FString& Name : Backups->LostHeroes())
	{
		FGuid Id;
		if (!GloamGameInstanceLocal::IdOf(Name, Id))
		{
			continue;
		}
		for (const FGloamBackupEntry& Entry : Backups->Entries(Name))
		{
			FGloamHeroCopy Copy;
			if (GloamGameInstanceLocal::ReadCopy(Id, Entry, Copy))
			{
				List.Add(MoveTemp(Copy));
				break;
			}
		}
	}
	List.Sort([](const FGloamHeroCopy& A, const FGloamHeroCopy& B) { return A.Taken > B.Taken; });
	return List;
}

FGloamHeroCopy UGloamGameInstance::PresentState(const FGuid& Id) const
{
	Disk().Finish();
	return GloamGameInstanceLocal::Describe(Id, Id.IsValid() ? GloamSaveLocal::ReadHero(Id) : nullptr);
}

bool UGloamGameInstance::RestoreHero(const FGuid& RequestedId, int32 Number)
{
	// The selected ID may belong to the live hero released below.
	const FGuid Id = RequestedId;
	if (!Backups || !Id.IsValid())
	{
		return false;
	}
	auto Slots = ListHeroSlots();
	int32 Place = GloamHeroSlots::Find(Slots, Id);
	// Rewinding a live save does not need a spare slot. A lost hero does.
	if (!Place) { Place = GloamHeroSlots::Available(Slots); }
	if (!Place) { return false; }
	if (Hero && Hero->Data().Id == Id)
	{
		ReleaseHero();                       // its last state goes to the disk, and from there into a copy
	}
	if (Disk().Owes()) { Disk().PayOwed(); }     // the present state, so that the copy made below has it
	const FString Slot = GloamSaveLocal::SlotFor(Id);
	// Keep the newest state selectable even if only an older, smaller backup
	// would fit on disk. A pending save on a different hero is independent.
	if (!Disk().Unwritten(Slot).IsEmpty()) { return false; }
	const TArray<FGloamBackupEntry> Entries = Backups->Entries(Slot);
	const FGloamBackupEntry* Entry = Entries.FindByPredicate([Number](const FGloamBackupEntry& One) { return One.Number == Number; });
	FGloamHeroCopy Copy;
	if (!Entry || !GloamGameInstanceLocal::ReadCopy(Id, *Entry, Copy))
	{
		return false;
	}
	// A CRC-valid primary can still be from another version. Resolve the playable
	// bytes on the game thread, leaving the worker to archive them in order.
	TArray<uint8> Playable;
	if (Slots[Place - 1].Id == Id && !Slots[Place - 1].bDamaged && !GloamSaveLocal::ReadHero(Id, &Playable)) { return false; }
	UE::Tasks::TTask<bool> Task = Disk().Queue([Shelf = Backups, Slot, Number, Now = FDateTime::UtcNow(), Playable = MoveTemp(Playable)]()
	{
		return Shelf->Restore(Slot, Number, Now, Playable);
	});
	const bool bDone = Task.GetResult();
	Disk().SetGood(Slot, TArray<uint8>());   // what was good before is no longer what is on the disk
	if (bDone)
	{
		Disk().Forgive(Slot);                // it would land on top of the hero who was brought back
		Slots[Place - 1].Id = Id;
		RememberSlots(MoveTemp(Slots));
		UE_LOG(LogGloam, Display, TEXT("%s was brought back from copy %d: level %d, floor %d."), *Copy.Who.HeroName, Number, Copy.Who.Level, Copy.Who.CurrentFloor);
	}
	return bDone;
}

// ---------------------------------------------------------------- Messages and timers

void UGloamGameInstance::NoteSaveFailed()
{
	GloamLastRun::Note(TEXT("a save could not be written"));
	if (UGloamUi* Ui = GetWorld() ? UGloamUi::Get(this) : nullptr)
	{
		Ui->Toast(Hero ? LOCTEXT("SaveFailedPlaying", "Your hero could not be saved. Is the disk full? The game goes on trying, so do not quit yet.")
			: LOCTEXT("SaveFailed", "Saving failed. Check the free space on your disk. The save before this one is still whole."), FLinearColor(1.f, 0.25f, 0.20f));
	}
	if (HeroTimer.IsValid()) { return; }
	// Without this the next try would wait for the next change of the hero, and a hero who was left meanwhile would lose what he found.
	HeroTimer = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
	{
		HeroTimer.Reset();
		if (Hero && !bTemporaryHero) { SaveHero(false); }
		Disk().PayLater();                   // the chest, the harbor, or a hero who was left before this one came
		return false;
	}), 15.f);
}

void UGloamGameInstance::OnHeroChanged()
{
	if (!Hero || bTemporaryHero || HeroTimer.IsValid())
	{
		return;                              // changes within the same two seconds share one save
	}
	// The core ticker runs while the game is paused, and gear is mostly changed on a paused screen.
	HeroTimer = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
	{
		HeroTimer.Reset();
		SaveHero(false);
		Disk().PayLater();                   // a chest that found no room while this timer ran has none of its own
		return false;
	}), 2.f);
}

void UGloamGameInstance::OnHeroLevelUp(int32 NewLevel)
{
	SaveHero(false);

	UWorld* World = GetWorld();
	if (!World || !Hero)
	{
		return;
	}
	if (UGloamFx* Fx = UGloamFx::Get(World))
	{
		Fx->CueUi(EGloamCue::LevelUp);
	}
	UGloamUi* Ui = UGloamUi::Get(World);
	if (!Ui)
	{
		return;
	}
	Ui->Banner(FText::Format(LOCTEXT("LevelTitle", "Level {0}"), FText::AsNumber(NewLevel)),
		FText::Format(LOCTEXT("LevelUnder", "To spend: {0} attribute, {1} skill, {2} mastery"),
			FText::AsNumber(Hero->Data().AttributePoints), FText::AsNumber(Hero->Data().SpellPoints), FText::AsNumber(Hero->Data().MasteryPoints)));
	// The level display names the new skills.
}

// ---------------------------------------------------------------- Options

void UGloamGameInstance::LoadOptions()
{
	if (const UGloamOptionsSave* Found = GloamSaveLocal::Read<UGloamOptionsSave>(GloamSaveLocal::OptionsSlot))
	{
		Options = GloamGameInstanceLocal::Tidy(Found->Options);
	}
}

void UGloamGameInstance::WriteOptions()
{
	bOptionsDirty = false;
	UGloamOptionsSave* Object = NewObject<UGloamOptionsSave>(GetTransientPackage());
	Object->Version = GloamConst::SaveVersion;
	Object->Options = Options;
	Disk().Write(GloamSaveLocal::OptionsSlot, FString(), GloamSaveLocal::Pack(Object), []() {});
}

void UGloamGameInstance::SetOptions(const FGloamOptions& InOptions)
{
	Options = GloamGameInstanceLocal::Tidy(InOptions);
	bOptionsDirty = true;
	if (!OptionsTimer.IsValid())
	{
		// A slider sends many changes a second; one write covers them.
		OptionsTimer = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
		{
			OptionsTimer.Reset();
			WriteOptions();
			return false;
		}), 0.5f);
	}
	OnOptionsChanged.Broadcast();
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamConsoleLocal
{
	UGloamHero* HeroForCommand(UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero)
		{
			UE_LOG(LogGloam, Display, TEXT("No hero is selected."));
		}
		return Hero;
	}

	void GiveItem(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroForCommand(World);
		if (!Hero)
		{
			return;
		}
		int64 Rarity = INDEX_NONE;
		if (Args.Num() > 0)
		{
			Rarity = Args[0].IsNumeric() ? FCString::Atoi(*Args[0]) : StaticEnum<EGloamRarity>()->GetValueByNameString(Args[0]);
		}
		if (Rarity < 0 || Rarity >= GloamCount<EGloamRarity>())
		{
			UE_LOG(LogGloam, Display, TEXT("Use: Gloam.Item <Plain|Etched|Gilded|Storied|Matched or 0 to 4> [level]. Matched needs level 10."));
			return;
		}
		int32 Level = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : Hero->Data().CurrentFloor;
		Level = Rarity == GloamIndex(EGloamRarity::Matched) ? FMath::Max(Level, GloamConst::MatchedFromFloor) : Level;
		FRandomStream Rng(static_cast<int32>(GetTypeHash(FGuid::NewGuid())));
		const FGloamItem Item = GloamRules::RollItem(Rng, Level, static_cast<EGloamRarity>(Rarity), EGloamSlot::None, Hero->HeroClass());
		const bool bAdded = Hero->AddItem(Item);
		UE_LOG(LogGloam, Display, TEXT("%s: %s, level %d"), bAdded ? TEXT("Added") : TEXT("The pack is full"), *Item.Name, Item.ItemLevel);
	}

	void SetLevel(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroForCommand(World);
		const int32 Level = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		if (!Hero || Level < 1)
		{
			UE_LOG(LogGloam, Display, TEXT("Use: Gloam.Level <n>"));
			return;
		}
		const int32 Before = Hero->Data().Level;
		FGloamHeroSave Data = Hero->Data();
		Data.Level = Level;
		Data.Xp = 0.f;
		Hero->LoadFrom(Data);                // works out the points for the new level
		if (Hero->Data().Level > Before)
		{
			Hero->OnLevelUp.Broadcast(Hero->Data().Level);
		}
	}

	void GiveFilings(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroForCommand(World);
		if (Hero && Args.Num() > 0)
		{
			Hero->AddFilings(FCString::Atoi(*Args[0]));
			UE_LOG(LogGloam, Display, TEXT("Filings: %d"), Hero->Data().Filings);
		}
	}

	void PlayClass(const TArray<FString>& Args, UWorld* World)
	{
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		const int64 Class = Args.Num() > 0 ? StaticEnum<EGloamHeroClass>()->GetValueByNameString(Args[0]) : INDEX_NONE;
		if (!Game || Class < 0 || Class >= GloamCount<EGloamHeroClass>())
		{
			UE_LOG(LogGloam, Display, TEXT("Use: Gloam.Class <Wizard|Bellwarden|Harrier|Wickblade|Clockwright> [level] [floor]"));
			return;
		}
		// A temporary hero: the one that was being played is saved and left alone.
		const EGloamHeroClass Which = static_cast<EGloamHeroClass>(Class);
		if (!Game->CreateHero(Args[0], true, Which) || !Game->GetHero())
		{
			return;
		}
		UGloamHero* Hero = Game->GetHero();
		FGloamHeroSave Data = Hero->Data();
		Data.Level = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 1000) : 1;
		Data.DeepestFloor = Args.Num() > 2 ? FMath::Clamp(FCString::Atoi(*Args[2]), 1, 900) : 1;
		for (const EGloamSpell Spell : GloamRules::Class(Which).Spells)
		{
			if (GloamRules::Spell(Spell).UnlockLevel <= Data.Level)
			{
				Data.SpellRanks.Add(Spell, 1);
			}
		}
		Hero->LoadFrom(Data);                // if the points do not cover the ranks, the starting build comes back
		int32 Button = 0;
		for (const EGloamSpell Spell : GloamRules::Class(Which).Spells)
		{
			if (Button < GloamConst::SpellButtons && Hero->RankOf(Spell) > 0 && Hero->SetButton(Button, Spell))
			{
				++Button;
			}
		}
		if (AGloamGameMode* Mode = AGloamGameMode::Get(World))
		{
			if (UGloamUi* Ui = UGloamUi::Get(World))
			{
				Ui->CloseScreen();
			}
			Mode->BeginDelve(Data.DeepestFloor);
		}
	}

	void FillMastery(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroForCommand(World);
		if (!Hero)
		{
			return;
		}
		const int32 Branch = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : INDEX_NONE;
		if (Branch < 0 || Branch >= GloamConst::MasteryBranches)
		{
			UE_LOG(LogGloam, Display, TEXT("Use: Gloam.Mastery <branch 0 to 2>. It spends every point there, from the top down."));
			return;
		}
		for (const FGloamMasteryNode& Node : GloamRules::Masteries(Hero->HeroClass()))
		{
			while (Node.Branch == Branch && Hero->SpendMastery(Node.Id)) {}
		}
		UE_LOG(LogGloam, Display, TEXT("%s: %d mastery points left"),
			*GloamRules::BranchName(Hero->HeroClass(), Branch).ToString(), Hero->Data().MasteryPoints);
	}

	void ShowSheet(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = HeroForCommand(World);
		if (!Hero)
		{
			return;
		}
		const FGloamSheet& Sheet = Hero->Sheet();
		const FGloamClassInfo& Who = GloamRules::Class(Hero->HeroClass());
		UE_LOG(LogGloam, Display, TEXT("%s, level %d: health %.0f, %s %.0f (+%.1f a second), weapon %.1f, armor %.0f, crit %.0f%% for +%.0f%%"),
			*Who.Name.ToString(), Hero->Data().Level, Sheet.MaxHealth, *Who.GaugeName.ToString(), Sheet.MaxMana, Sheet.ManaPerSecond,
			Sheet.WeaponDamage, Sheet.Armour, Sheet.CritChance * 100.f, Sheet.CritDamage * 100.f);
		UE_LOG(LogGloam, Display, TEXT("damage a second %.1f, toughness %.0f, tide %d of %d, active set powers %d"),
			Sheet.DamagePerSecond, Sheet.Toughness, Hero->Data().Tide, Hero->Data().OpenTide, Sheet.SetPowers.Num());
		UE_LOG(LogGloam, Display, TEXT("damage cut %.1f%%, animals x%.2f, points to spend: %d attribute, %d skill, %d mastery"),
			Sheet.DamageCut * 100.f, Sheet.CompanionScale, Hero->Data().AttributePoints, Hero->Data().SpellPoints, Hero->Data().MasteryPoints);
		for (const EGloamSpell Spell : Who.Spells)
		{
			const int32 Rank = Hero->RankOf(Spell);
			UE_LOG(LogGloam, Display, TEXT("  %s: rank %d, damage %.1f"), *GloamRules::Spell(Spell).Name.ToString(), Rank,
				GloamRules::TunedDamage(Sheet, Hero->Data(), Spell, FMath::Max(Rank, 1)));
		}
		for (const TPair<FName, int32>& Pair : Hero->Data().Masteries)
		{
			UE_LOG(LogGloam, Display, TEXT("  mastery %s: %d"), *Pair.Key.ToString(), Pair.Value);
		}
	}

	void GiveLens(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroForCommand(World);
		const int64 Kind = Args.Num() > 0 ? StaticEnum<EGloamLens>()->GetValueByNameString(Args[0]) : INDEX_NONE;
		if (!Hero || Kind <= 0 || Kind >= GloamCount<EGloamLens>())
		{
			UE_LOG(LogGloam, Display, TEXT("Use: Gloam.GiveLens <Broad|Long|Split|Swift|Heavy|Thrifty|Hungry|Echo|Ember|Brine|Volt|Gather|Shatter|Guard|Force|Frost|Venom|Shade|Radiance|Earth|Wind> [quality]"));
			return;
		}
		FGloamLens Lens;
		Lens.Kind = static_cast<EGloamLens>(Kind);
		Lens.Quality = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, GloamConst::LensQualities) : 1;
		const bool bAdded = Hero->AddLens(Lens);
		UE_LOG(LogGloam, Display, TEXT("%s: %s"), bAdded ? TEXT("Added") : TEXT("The tray is full"), *GloamRules::LensBlurb(Lens).ToString());
	}

	void GiveSet(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroForCommand(World);
		const FGloamSetInfo* Set = Args.Num() > 0 ? GloamRules::FindSet(FName(*Args[0])) : nullptr;
		if (!Hero || !Set)
		{
			UE_LOG(LogGloam, Display, TEXT("Use: Gloam.Set <name> [level]. It puts all four pieces in the pack. The names:"));
			for (const FGloamSetInfo& Each : GloamRules::Sets())
			{
				UE_LOG(LogGloam, Display, TEXT("  %s"), *Each.Id.ToString());
			}
			return;
		}
		const int32 Level = FMath::Clamp(Args.Num() > 1 ? FCString::Atoi(*Args[1]) : Hero->Data().CurrentFloor, GloamConst::MatchedFromFloor, 900);
		FRandomStream Rng(static_cast<int32>(GetTypeHash(FGuid::NewGuid())));
		for (const FName Piece : Set->Pieces)
		{
			FGloamItem Item = GloamRulesInner::PlainItem(Piece, Level);
			Item.Rarity = EGloamRarity::Matched;
			Item.Set = Set->Id;
			GloamRulesInner::RollAffixes(Rng, Item, Hero->HeroClass());
			if (!Hero->AddItem(Item))
			{
				UE_LOG(LogGloam, Display, TEXT("The pack is full."));
				return;
			}
		}
	}

	void ChooseTide(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroForCommand(World);
		if (!Hero || Args.Num() == 0)
		{
			UE_LOG(LogGloam, Display, TEXT("Use: Gloam.Tide <0 to 10>. It opens the tide if need be; it holds from the next floor on."));
			return;
		}
		const int32 Tide = FMath::Clamp(FCString::Atoi(*Args[0]), 0, GloamConst::MaxTide);
		if (Tide > Hero->Data().OpenTide)
		{
			FGloamHeroSave Data = Hero->Data();
			Data.OpenTide = Tide;
			Hero->LoadFrom(Data);
		}
		Hero->SetTide(Tide);
		UE_LOG(LogGloam, Display, TEXT("Tide %d of %d: foes x%.2f health, x%.2f damage, x%.2f experience"), Hero->Tide(), Hero->Data().OpenTide,
			GloamRules::TideHealth(Tide), GloamRules::TideDamage(Tide), GloamRules::TideXp(Tide));
	}

	void ShowContracts(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroForCommand(World);
		if (!Hero)
		{
			return;
		}
		const int32 Finish = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : INDEX_NONE;
		if (Hero->Data().Contracts.IsValidIndex(Finish))
		{
			const FGloamContractState Goal = Hero->Data().Contracts[Finish];
			Hero->CountContract(Goal.Kind, Goal.Need, Goal.Skill, Goal.Omen);
		}
		for (int32 Index = 0; Index < Hero->Data().Contracts.Num(); ++Index)
		{
			const FGloamContractState& Each = Hero->Data().Contracts[Index];
			UE_LOG(LogGloam, Display, TEXT("  %d: %s (%d filings, %s%s)"), Index, *GloamRules::ContractLine(Each).ToString(), Each.Filings,
				*GloamRules::Lens(Each.Lens.Kind).Name.ToString(), Each.bItem ? TEXT(", an item") : TEXT(""));
		}
	}

	void ShowBackups(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		if (!Game)
		{
			return;
		}
		Game->ListHeroes();                  // waits for the writes
		const FGloamBackups Shelf(FGloamBackups::LiveFolder(), FGloamBackups::ShelfFolder());
		const TArray<FString> Lost = Shelf.LostHeroes();
		const TArray<FString> Names = Shelf.Names();
		UE_LOG(LogGloam, Display, TEXT("%d with older copies, in %s"), Names.Num(), *FPaths::ConvertRelativePathToFull(FGloamBackups::ShelfFolder()));
		for (const FString& Name : Names)
		{
			const TArray<FGloamBackupEntry> Entries = Shelf.Entries(Name);
			UE_LOG(LogGloam, Display, TEXT("%s: %d of at most %d%s"), *Name, Entries.Num(), FGloamBackups::Most, Lost.Contains(Name) ? TEXT(", lost: no save that can be read") : TEXT(""));
			FGuid Id;
			const bool bHero = GloamGameInstanceLocal::IdOf(Name, Id);
			for (const FGloamBackupEntry& Entry : Entries)
			{
				const FString When = FGloamBackups::Local(Entry.Taken).ToString(TEXT("%d.%m.%Y %H:%M"));
				TArray<uint8> Bytes;
				const bool bWhole = FGloamBackups::ReadWhole(Entry.Path, Bytes);
				FGloamHeroCopy Copy;
				if (bHero && bWhole && GloamGameInstanceLocal::ReadCopy(Id, Entry, Copy))
				{
					UE_LOG(LogGloam, Display, TEXT("  %d, %s: %s, level %d, floor %d, %.0f minutes played"), Entry.Number, *When, *Copy.Who.HeroName,
						Copy.Who.Level, Copy.Who.CurrentFloor, Copy.Who.SecondsPlayed / 60.f);
				}
				else
				{
					UE_LOG(LogGloam, Display, TEXT("  %d, %s: %s"), Entry.Number, *When, bWhole ? TEXT("good") : TEXT("damaged"));
				}
			}
		}
	}

	FAutoConsoleCommandWithWorldAndArgs BackupsCommand(TEXT("Gloam.Backups"), TEXT("Gloam.Backups: lists the older copies of all heroes and of the stash."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShowBackups));
	FAutoConsoleCommandWithWorldAndArgs LensCommand(TEXT("Gloam.GiveLens"), TEXT("Gloam.GiveLens <kind> [quality]: puts a lens in the tray."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GiveLens));
	FAutoConsoleCommandWithWorldAndArgs SetCommand(TEXT("Gloam.Set"), TEXT("Gloam.Set <name> [level]: puts the four pieces of a set in the pack."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GiveSet));
	FAutoConsoleCommandWithWorldAndArgs TideCommand(TEXT("Gloam.Tide"), TEXT("Gloam.Tide <0 to 10>: opens and chooses a tide."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ChooseTide));
	FAutoConsoleCommandWithWorldAndArgs ContractCommand(TEXT("Gloam.Contract"),
		TEXT("Gloam.Contract [0 to 2]: lists the contracts; with a number, that one is done at once."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShowContracts));
	FAutoConsoleCommandWithWorldAndArgs ClassCommand(TEXT("Gloam.Class"),
		TEXT("Gloam.Class <Wizard|Bellwarden|Harrier|Wickblade|Clockwright> [level] [floor]: starts a delve with a temporary hero of that class."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PlayClass));
	FAutoConsoleCommandWithWorldAndArgs MasteryCommand(TEXT("Gloam.Mastery"),
		TEXT("Gloam.Mastery <branch 0 to 2>: spends all mastery points in one branch."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FillMastery));
	FAutoConsoleCommandWithWorldAndArgs SheetCommand(TEXT("Gloam.Sheet"), TEXT("Gloam.Sheet: writes the hero's numbers to the log."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShowSheet));
	FAutoConsoleCommandWithWorldAndArgs ItemCommand(TEXT("Gloam.Item"), TEXT("Gloam.Item <rarity> [level]: puts a random item in the pack."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GiveItem));
	FAutoConsoleCommandWithWorldAndArgs LevelCommand(TEXT("Gloam.Level"), TEXT("Gloam.Level <n>: sets the hero's level."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetLevel));
	FAutoConsoleCommandWithWorldAndArgs FilingsCommand(TEXT("Gloam.Filings"), TEXT("Gloam.Filings <n>: adds filings."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GiveFilings));
}
#endif

#undef LOCTEXT_NAMESPACE
