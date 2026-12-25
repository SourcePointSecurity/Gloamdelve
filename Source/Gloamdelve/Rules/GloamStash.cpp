// Old Tobit's chest: 120 places shared by all heroes, in a file of its own. See GloamStash.h for how an item changes files.
#include "GloamStash.h"

#include "Async/Async.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamErrands.h"
#include "GloamSaveDisk.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "UObject/Package.h"

namespace GloamStashLocal
{
	bool HasItem(const FGloamHeroSave& Hero, const FGuid& Id)
	{
		if ((Hero.SecondWeapon.IsValid() && Hero.SecondWeapon.Id == Id)
			|| Hero.Pack.ContainsByPredicate([&Id](const FGloamItem& Item) { return Item.IsValid() && Item.Id == Id; }))
		{
			return true;
		}
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
		{
			if (Pair.Value.IsValid() && Pair.Value.Id == Id)
			{
				return true;
			}
		}
		for (const TPair<EGloamCompanion, FGloamCompanionState>& Pair : Hero.Companions)      // it may have been given on since
		{
			if (Pair.Value.Gear.ContainsByPredicate([&Id](const FGloamItem& Item) { return Item.IsValid() && Item.Id == Id; }))
			{
				return true;
			}
		}
		return false;
	}

	int32 CellOf(const TArray<FGloamItem>& Cells, const FGuid& Id)
	{
		return Cells.IndexOfByPredicate([&Id](const FGloamItem& Item) { return Item.IsValid() && Item.Id == Id; });
	}

	int32 FreeCell(const TArray<FGloamItem>& Cells)
	{
		return Cells.IndexOfByPredicate([](const FGloamItem& Item) { return !Item.IsValid(); });
	}
}

UGloamGameInstance* UGloamStash::Game() const
{
	return GetTypedOuter<UGloamGameInstance>();
}

int32 UGloamStash::FreeCells() const
{
	int32 Free = 0;
	for (const FGloamItem& Item : Cells)
	{
		Free += Item.IsValid() ? 0 : 1;
	}
	return Free;
}

bool UGloamStash::Holds(const FGuid& ItemId) const
{
	return ItemId.IsValid() && GloamStashLocal::CellOf(Cells, ItemId) != INDEX_NONE;
}

// ---------------------------------------------------------------- The file

void UGloamStash::Load()
{
	Cells.Reset();
	Cells.SetNum(GloamConst::StashSize);     // the file may know of a larger one, see below
	Moves.Reset();
	bUnreadable = false;
	bWasUnreadable = false;
	bRefused = false;
	bPlayAlong = false;

	UGloamGameInstance* Owner = Game();
	if (!Owner)
	{
		return;
	}
	Owner->Disk().Finish();

	const FString Backup = Slot + GloamSaveLocal::BackupEnd;
	TArray<uint8> Bytes;
	const UGloamStashSave* Found = GloamSaveLocal::Read<UGloamStashSave>(Slot, &Bytes);
	if (!Found)
	{
		bUnreadable = UGameplayStatics::DoesSaveGameExist(Slot, 0);
		Found = GloamSaveLocal::Read<UGloamStashSave>(Backup, &Bytes);
		bUnreadable |= !Found && UGameplayStatics::DoesSaveGameExist(Backup, 0);
	}
	Owner->Disk().SetGood(Slot, MoveTemp(Bytes));
	if (Found)
	{
		if (Found->Items.Num() > GloamConst::StashSize) { Cells.SetNum(GloamErrands::BigStash); }
		TSet<FGuid> Known;
		int32 Next = 0;
		for (const FGloamItem& Saved : Found->Items)
		{
			const int32 Cell = Next++;
			if (!Saved.IsValid())
			{
				continue;
			}
			FGloamItem Item = Saved;
			const int32 Place = Cells.IsValidIndex(Cell) && !Cells[Cell].IsValid() ? Cell : GloamStashLocal::FreeCell(Cells);
			if (Place == INDEX_NONE || !GloamRulesInner::RepairItem(Item))
			{
				// Something this version does not know. It is not thrown away: the file is copied before it is written again.
				UE_LOG(LogGloam, Warning, TEXT("The stash holds something unknown, '%s'."), *Saved.Base.ToString());
				bUnreadable = true;
				continue;
			}
			if (Known.Contains(Item.Id))
			{
				Item.Id = FGuid::NewGuid();
			}
			Known.Add(Item.Id);
			Cells[Place] = MoveTemp(Item);
		}

		// Moves that were cut short. The hero's file says who has the item.
		for (const FGloamStashMove& Note : Found->Moves)
		{
			const UGloamSave* Who = Note.Hero.IsValid() ? GloamSaveLocal::ReadHero(Note.Hero) : nullptr;
			const bool bHeroHasIt = Who && GloamStashLocal::HasItem(Who->Hero, Note.Item.Id);
			const int32 Cell = GloamStashLocal::CellOf(Cells, Note.Item.Id);
			if (bHeroHasIt && Cell != INDEX_NONE)
			{
				Cells[Cell].Clear();
			}
			else if (!bHeroHasIt && Cell == INDEX_NONE)
			{
				FGloamItem Item = Note.Item;
				const int32 Place = GloamStashLocal::FreeCell(Cells);
				if (Place != INDEX_NONE && GloamRulesInner::RepairItem(Item))
				{
					Cells[Place] = MoveTemp(Item);
				}
			}
			UE_LOG(LogGloam, Display, TEXT("Settled an unfinished move of '%s': the %s has it."), *Note.Item.Name, bHeroHasIt ? TEXT("hero") : TEXT("stash"));
		}
	}
	bWasUnreadable = bUnreadable;
	if (bUnreadable)
	{
		UE_LOG(LogGloam, Warning, TEXT("The stash could not be read in full. The old file will be kept under another name."));
	}
	if (Found && Found->Moves.Num() > 0)
	{
		Save(false);                         // without the notes, and before any hero is written again
	}
}

bool UGloamStash::SetAside()
{
	const FString Stamp = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
	for (const FString& Name : { Slot, Slot + GloamSaveLocal::BackupEnd })
	{
		if (!UGameplayStatics::DoesSaveGameExist(Name, 0))
		{
			continue;
		}
		TArray<uint8> Bytes;
		if (!UGameplayStatics::LoadDataFromSlot(Bytes, Name, 0))
		{
			bRefused = true;                 // it cannot even be copied, so nothing may be written over it
			UE_LOG(LogGloam, Error, TEXT("The stash file %s cannot be read or copied. The stash stays shut."), *Name);
			return false;
		}
		const FString Aside = Name + TEXT("_kept_") + Stamp;
		if (Bytes.Num() > 0 && !GloamSaveLocal::PutSlot(Aside, Bytes))
		{
			bRefused = true;
			UE_LOG(LogGloam, Error, TEXT("The stash file %s could not be copied. The stash stays shut."), *Name);
			return false;
		}
	}
	bUnreadable = false;
	return true;
}

bool UGloamStash::Save(bool bBlocking)
{
	UGloamGameInstance* Owner = Game();
	if (!Owner || bRefused)
	{
		return false;
	}
	if (bPlayAlong)
	{
		return true;
	}
	if (bUnreadable && !SetAside())
	{
		return false;
	}
	UGloamStashSave* Object = NewObject<UGloamStashSave>(GetTransientPackage());
	Object->Version = GloamConst::SaveVersion;
	Object->Items = Cells;
	Object->Moves = Moves;
	UE::Tasks::TTask<bool> Task = Owner->Disk().Write(Slot, Slot + GloamSaveLocal::BackupEnd, GloamSaveLocal::Pack(Object),
		[WeakOwner = TWeakObjectPtr<UGloamGameInstance>(Owner)]()
		{
			AsyncTask(ENamedThreads::GameThread, [WeakOwner]()
			{
				if (UGloamGameInstance* Still = WeakOwner.Get())
				{
					Still->NoteSaveFailed();
				}
			});
		});
	return bBlocking ? Task.GetResult() : true;
}

void UGloamStash::EndPlayAlong()
{
	if (bPlayAlong)
	{
		Load();
		OnChanged.Broadcast();
	}
}

void UGloamStash::Grow(int32 Room)
{
	const int32 Wanted = FMath::Min(Room, GloamErrands::BigStash);
	if (bRefused || Wanted <= Cells.Num()) { return; }
	Cells.SetNum(Wanted);
	Save(false);                             // its length in the file is what remembers it
	OnChanged.Broadcast();
}

// ---------------------------------------------------------------- Moves

bool UGloamStash::MayMove(const UGloamHero* Hero) const
{
	const UGloamGameInstance* Owner = Game();
	return Owner && Hero && Owner->GetHero() == Hero && !bRefused && Cells.Num() >= GloamConst::StashSize;
}

// The second and the third write of a move. False when the hero could not be written; the caller then puts everything back.
bool UGloamStash::Finish(UGloamHero* Hero)
{
	UGloamGameInstance* Owner = Game();
	return Owner && Owner->GetHero() == Hero && Owner->WriteHero(true);
}

bool UGloamStash::PutIn(UGloamHero* Hero, int32 PackIndex)
{
	if (!MayMove(Hero) || !Hero->Data().Pack.IsValidIndex(PackIndex))
	{
		return false;
	}
	const FGloamItem Item = Hero->Data().Pack[PackIndex];
	const int32 Cell = GloamStashLocal::FreeCell(Cells);
	if (!Item.IsValid() || Item.bLocked || Cell == INDEX_NONE)
	{
		return false;
	}
	bPlayAlong |= Game()->bTemporaryHero;    // a hero that is never saved must not change what the others own

	Cells[Cell] = Item;
	Cells[Cell].bSeen = true;
	if (!bPlayAlong)
	{
		FGloamStashMove& Note = Moves.AddDefaulted_GetRef();
		Note.Hero = Hero->Data().Id;
		Note.Item = Item;
		if (!Save(true))
		{
			Cells[Cell].Clear();
			Moves.Reset();
			return false;
		}
		if (StopAfterWrite == 1) { return false; }
	}
	Hero->TakeFromPack(PackIndex);
	if (!bPlayAlong)
	{
		const bool bWritten = Finish(Hero);
		if (StopAfterWrite == 2) { return false; }
		Moves.Reset();
		if (!bWritten)
		{
			Hero->AddItem(Item);
			Hero->MovePack(GloamStashLocal::CellOf(Hero->Data().Pack, Item.Id), PackIndex);     // back to where it was
			Cells[Cell].Clear();
			Save(false);
			return false;
		}
		Save(false);                         // in the queue before any later write of the hero, so the note can go stale unseen
	}
	OnChanged.Broadcast();
	return true;
}

bool UGloamStash::TakeOut(UGloamHero* Hero, int32 Index)
{
	if (!MayMove(Hero) || !Cells.IsValidIndex(Index) || !Cells[Index].IsValid() || Hero->FreeCells() <= 0)
	{
		return false;
	}
	bPlayAlong |= Game()->bTemporaryHero;

	const FGloamItem Item = Cells[Index];
	if (!bPlayAlong)
	{
		FGloamStashMove& Note = Moves.AddDefaulted_GetRef();
		Note.Hero = Hero->Data().Id;
		Note.Item = Item;
		if (!Save(true))
		{
			Moves.Reset();
			return false;
		}
		if (StopAfterWrite == 1) { return false; }
	}
	bool bMoved = Hero->AddItem(Item);
	if (!bPlayAlong)
	{
		const bool bWritten = bMoved && Finish(Hero);
		if (StopAfterWrite == 2) { return false; }
		Moves.Reset();
		if (bMoved && !bWritten)
		{
			Hero->TakeFromPack(GloamStashLocal::CellOf(Hero->Data().Pack, Item.Id));
			bMoved = false;
		}
	}
	if (bMoved)
	{
		Cells[Index].Clear();
	}
	Save(false);
	OnChanged.Broadcast();
	return bMoved;
}

bool UGloamStash::Move(int32 From, int32 To)
{
	if (bRefused || !Cells.IsValidIndex(From) || !Cells.IsValidIndex(To) || From == To || !Cells[From].IsValid())
	{
		return false;
	}
	Cells.Swap(From, To);
	Save(false);
	OnChanged.Broadcast();
	return true;
}

void UGloamStash::Sort()
{
	if (!bRefused)
	{
		GloamRulesInner::SortItems(Cells);
		Save(false);
		OnChanged.Broadcast();
	}
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamStashLocal
{
	void Show(const TArray<FString>& Args, UWorld* World)
	{
		UGloamGameInstance* Owner = UGloamGameInstance::Get(World);
		UGloamStash* Stash = Owner ? Owner->GetStash() : nullptr;
		if (!Stash)
		{
			UE_LOG(LogGloam, Display, TEXT("There is no stash."));
			return;
		}
		if (Args.Num() > 1 && (Args[0] == TEXT("in") || Args[0] == TEXT("out")))
		{
			const int32 Index = FCString::Atoi(*Args[1]);
			const bool bDone = Args[0] == TEXT("in") ? Stash->PutIn(Owner->GetHero(), Index) : Stash->TakeOut(Owner->GetHero(), Index);
			UE_LOG(LogGloam, Display, TEXT("%s"), bDone ? TEXT("Moved.") : TEXT("Not possible."));
		}
		UE_LOG(LogGloam, Display, TEXT("Stash: %d of %d places free%s"), Stash->FreeCells(), Stash->Items().Num(), Stash->IsUsable() ? TEXT("") : TEXT(", shut"));
		for (int32 Index = 0; Index < Stash->Items().Num(); ++Index)
		{
			if (const FGloamItem& Item = Stash->Items()[Index]; Item.IsValid())
			{
				UE_LOG(LogGloam, Display, TEXT("  %d: %s, level %d"), Index, *Item.Name, Item.ItemLevel);
			}
		}
	}

	FAutoConsoleCommandWithWorldAndArgs StashCommand(TEXT("Gloam.Stash"),
		TEXT("Gloam.Stash [in <pack cell> | out <stash cell>]: lists the shared stash, or moves one item."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Show));
}
#endif
