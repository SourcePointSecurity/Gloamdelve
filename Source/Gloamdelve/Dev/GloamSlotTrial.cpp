#include "Dev/GloamSlotTrial.h"

#if !UE_BUILD_SHIPPING
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamStash.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamBuilds.h"
#include "Rules/GloamStarSigns.h"
#include "GloamUi.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rules/GloamHeroSlots.h"
#include "Rules/GloamHeroBackups.h"
#include "Rules/GloamSaveDisk.h"
#include "Ui/GloamMenus.h"

namespace GloamSlotTrial
{
	using namespace GloamHeroSlots;
	static TArray<FGuid> Originals;

	static FString Normalized(const FString& Path)
	{
		FString Full = FPaths::ConvertRelativePathToFull(Path);
		FPaths::NormalizeDirectoryName(Full);
		return Full;
	}

	static bool Isolated()
	{
		FString Own;
		const TCHAR* Command = FCommandLine::Get();
		if (!FParse::Param(Command, TEXT("GloamSlotTrial")))
		{
			UE_LOG(LogGloam, Warning, TEXT("SLOT GUARD requires -GloamSlotTrial"));
			return false;
		}
		if (!FParse::Value(Command, TEXT("-userdir="), Own) || Own.IsEmpty() || FPaths::IsRelative(Own))
		{
			UE_LOG(LogGloam, Warning, TEXT("SLOT GUARD requires an absolute -userdir, received '%s'"), *Own);
			return false;
		}
		Own = Normalized(Own);
		const FString User = Normalized(FPaths::ProjectUserDir());
		const FString Saved = Normalized(FPaths::ProjectSavedDir());
		if (!FPaths::IsSamePath(Own, User) || !FPaths::IsSamePath(Normalized(Own / TEXT("Saved")), Saved))
		{
			UE_LOG(LogGloam, Warning, TEXT("SLOT GUARD mismatching folders. Requested '%s', user '%s', saved '%s'"), *Own, *User, *Saved);
			return false;
		}
		const FString Sentinel = Own / TEXT("gloam_slots.txt");
		if (!IFileManager::Get().FileExists(*Sentinel))
		{
			UE_LOG(LogGloam, Warning, TEXT("SLOT GUARD missing '%s'"), *Sentinel);
			return false;
		}
		return true;
	}

	static bool Check(bool bPassed, const TCHAR* Detail)
	{
		if (!bPassed) { UE_LOG(LogGloam, Error, TEXT("SLOT CHECK FAIL   %s"), Detail); }
		return bPassed;
	}

	// Seed has already verified an empty, isolated test directory and created
	// all fifteen heroes. The caller owns this generated id, never a live slot.
	static bool CheckSpare(UGloamGameInstance& Game, FGuid Id)
	{
		UGloamHero* Active = Game.GetHero();
		UGloamStash* Chest = Game.GetStash();
		if (!Check(Active && Chest && Active->Data().Id == Id && Chest->FreeCells() == Chest->Items().Num()
			&& Active->Data().Pack.IsValidIndex(0) && !Active->Data().Pack[0].IsValid(), TEXT("empty generated chest and pack"))) { return false; }
		const FString OldName = Active->Data().HeroName;
		const FGuid Main = Active->Data().Worn.FindRef(EGloamSlot::Weapon).Id;
		const auto Buttons = Active->Data().Buttons;
		const auto Ranks = Active->Data().SpellRanks;
		FRandomStream Dice(91232);
		FGloamItem Piece = GloamRules::RollItem(Dice,43,EGloamRarity::Gilded,EGloamSlot::Weapon,Active->HeroClass());
		GloamStarSigns::Scatter(Piece,8135,43,true,true,false);
		int32 Points = 0;
		const int32 Sign = GloamStarSigns::Mark(Piece,&Points);
		if (!Check(Main.IsValid() && Piece.IsValid() && Piece.Id.IsValid() && Piece.Id != Main && Sign != INDEX_NONE
			&& Active->AddItem(Piece) && Active->Change([](FGloamHeroSave& Hero)
			{
				Hero.HeroName = TEXT("Iris Gale");
				return GloamArmoury::ToBack(Hero,0) && GloamBuilds::Keep(Hero,0,TEXT("Hearth"));
			}), TEXT("prepare a named build and a signed second weapon"))) { return false; }
		Game.SaveHero(true);
		if (!Check(Game.SelectHero(Id) && Game.GetHero()->Data().HeroName == TEXT("Iris Gale")
			&& Game.GetHero()->Data().SecondWeapon.Id == Piece.Id && Find(Game.ListHeroSlots(),Id) == Capacity,
			TEXT("hero stays in slot 15 through a name change and reload"))) { return false; }
		const auto Copies = Game.ListCopies(Id);
		if (!Check(!Copies.IsEmpty() && Copies[0].Who.HeroName == TEXT("Iris Gale"), TEXT("a copy with both weapons"))) { return false; }
		Active = Game.GetHero();
		if (!Check(Active->Change([](FGloamHeroSave& Hero) { return GloamArmoury::ToBack(Hero,0); })
			&& Chest->PutIn(Active,0) && Chest->Items()[0].Id == Piece.Id, TEXT("move the spare weapon to the chest"))) { return false; }
		Game.ReleaseHero();
		if (!Check(Game.RestoreHero(Id,Copies[0].Number) && Game.SelectHero(Id), TEXT("restore pre-transfer copy into full roster"))) { return false; }
		const auto& Snapshot = Game.GetHero()->Data();
		const FGloamSavedBuild* Build = GloamBuilds::At(Snapshot,0);
		int32 RestoredPoints = 0;
		if (!Check(!Snapshot.SecondWeapon.IsValid() && !Snapshot.Pack[0].IsValid()
			&& Chest->Items()[0].Id == Piece.Id && GloamStarSigns::Mark(Chest->Items()[0],&RestoredPoints) == Sign
			&& RestoredPoints == Points && Snapshot.Worn.FindRef(EGloamSlot::Weapon).Id == Main
			&& Snapshot.Buttons == Buttons && Build && Build->Name == TEXT("Hearth")
			&& Build->Buttons == Buttons && Build->Gear.FindRef(EGloamSlot::Weapon) == Main
			&& !Ranks.IsEmpty() && Snapshot.SpellRanks.Num() == Ranks.Num() && Build->SpellRanks.Num() == Ranks.Num(),
			TEXT("spare only in chest with original sign, primary weapon and build intact"))) { return false; }
		for (const auto& Pair : Ranks)
		{
			if (!Check(Snapshot.SpellRanks.FindRef(Pair.Key) == Pair.Value && Build->SpellRanks.FindRef(Pair.Key) == Pair.Value,
				TEXT("active and saved spell ranks match the original hero"))) { return false; }
		}
		Game.GetHero()->Change([&OldName](FGloamHeroSave& Hero) { Hero.HeroName = OldName; return true; });
		UE_LOG(LogGloam,Display,TEXT("SLOT TRANSFER preserved hero, gear, build and one signed spare at capacity"));
		return true;
	}

	static bool Seed(UGloamGameInstance& Game)
	{
		if (!Check(Originals.IsEmpty() && !Game.GetHero() && Game.ListHeroes().IsEmpty()
			&& Game.ListLostHeroes().IsEmpty() && ReadOrder().IsEmpty(), TEXT("trial needs an empty user directory at the title"))) { return false; }
		static const TCHAR* const Names[] = {
			TEXT("Esther Vane"), TEXT("Bram"), TEXT("Alis Tarn"), TEXT("Quill"), TEXT("Jessamy Reed"),
			TEXT("Hesper"), TEXT("Marrow"), TEXT("Mara"), TEXT("Mara"), TEXT("Cinder Gauge"),
			TEXT("Corvane"), TEXT("Maudlin Slate"), TEXT("Odile"), TEXT("Pell Wick"), TEXT("Iris Bell")
		};
		static_assert(UE_ARRAY_COUNT(Names) == Capacity);
		Originals.SetNum(Capacity);
		for (int32 I = Capacity - 1; I >= 0; --I)
		{
			const EGloamHeroClass Class = static_cast<EGloamHeroClass>((I * 7) % GloamCount<EGloamHeroClass>());
			if (!Check(Game.CreateHero(Names[I], false, Class, I + 1) && Game.GetHero(), TEXT("create in requested slot"))) { return false; }
			FGloamHeroSave Hero = Game.GetHero()->Data();
			Originals[I] = Hero.Id;
			Hero.Level = 1 + I * 3;
			Hero.CurrentFloor = Hero.DeepestFloor = 1 + I * 11;
			Game.GetHero()->LoadFrom(Hero);
			if (!Check(!Game.CreateHero(TEXT("Overwrite"), false, Class, I + 1)
				&& Game.GetHero() && Game.GetHero()->Data().Id == Hero.Id, TEXT("occupied slots cannot be overwritten"))) { return false; }
		}
		if (!Check(!Game.CreateHero(TEXT("Sixteenth")) && Game.GetHero() && Game.GetHero()->Data().Id == Originals[0],
			TEXT("full roster leaves active hero attached"))) { return false; }
		if (!Check(Game.CreateHero(TEXT("Temporary"), true) && Game.IsTemporary(), TEXT("a temporary hero needs no slot"))) { return false; }
		for (int32 I = 0; I < Capacity; ++I)
		{
			if (!Check(Game.SelectHero(Originals[I]) && Game.GetHero() && Game.GetHero()->Data().Id == Originals[I]
				&& Game.GetHero()->Data().HeroName == Names[I] && Game.GetHero()->Data().Level == 1 + I * 3,
				TEXT("all fifteen reload, including two with the same name"))) { return false; }
		}
		// These IDs belong exclusively to saves created in this function. Never delete a directory entry by position.
		const FGuid Last = Originals.Last();
		if (!CheckSpare(Game,Last)) { return false; }
		if (!Check(Game.DeleteHero(Last) && !Game.GetHero() && Available(Game.ListHeroSlots()) == Capacity,
			TEXT("deleting the attached hero clears exactly slot 15"))) { return false; }
		const auto Copies = Game.ListCopies(Last);
		if (!Check(!Copies.IsEmpty() && Copies[0].Who.Id == Last, TEXT("safety copy made before deletion"))) { return false; }
		if (!Check(Game.CreateHero(TEXT("Temporary tenant"), false, EGloamHeroClass::Wizard, Capacity)
			&& Game.GetHero(), TEXT("a new hero can claim the freed slot"))) { return false; }
		const FGuid Tenant = Game.GetHero()->Data().Id;
		if (!Check(!Originals.Contains(Tenant) && !Game.RestoreHero(Last, Copies[0].Number) && Game.GetHero()
			&& Game.GetHero()->Data().Id == Tenant, TEXT("recovery cannot displace a new occupant"))) { return false; }
		// Only the tenant created above in this isolated trial is used. Its primary is whole,
		// but from a newer version. Only the secondary is playable by this version.
		Game.ReleaseHero();
		if (!Check(Game.PresentState(Tenant).Who.HeroName == TEXT("Temporary tenant"), TEXT("tenant finished saving"))) { return false; }
		UGloamSave* Fixture = GloamSaveLocal::ReadHero(Tenant);
		if (!Check(Fixture && Fixture->Hero.Id == Tenant, TEXT("only touch the generated tenant"))) { return false; }
		// Fill the generated tenant's entire dated history. The youngest unprotected
		// entry after one more archive is the requested one, forcing pruning during restore.
		const FGloamBackups Shelf(FGloamBackups::LiveFolder(), FGloamBackups::ShelfFolder());
		const FString TenantSlot = GloamSaveLocal::SlotFor(Tenant);
		const FDateTime Stamp = FDateTime::UtcNow();
		for (int32 I = 0; I < FGloamBackups::Most; ++I)
		{
			Fixture->Hero.HeroName = FString::Printf(TEXT("Tenant %d"), I);
			if (!Check(Shelf.Keep(TenantSlot, GloamSaveLocal::Pack(Fixture), Stamp) == EGloamKept::Kept, TEXT("fill only generated tenant history"))) { return false; }
		}
		const auto History = Game.ListCopies(Tenant);
		if (!Check(History.Num() == FGloamBackups::Most, TEXT("full dated history"))) { return false; }
		const auto& Chosen = History[FGloamBackups::Newest - 1];
		Fixture->Hero.HeroName = TEXT("Before rewind");
		const auto Before = GloamSaveLocal::Pack(Fixture);
		Fixture->Hero.HeroName = TEXT("Playable tenant");
		const auto Good = GloamSaveLocal::Pack(Fixture);
		Fixture->Hero.HeroName = TEXT("Future tenant");
		Fixture->Version = GloamConst::SaveVersion + 1;
		const auto Newer = GloamSaveLocal::Pack(Fixture);
		if (!Check(GloamSaveLocal::IsWhole(Before) && GloamSaveLocal::IsWhole(Newer)
			&& GloamSaveLocal::PutSlot(GloamSaveLocal::BackupFor(Tenant), Before)
			&& GloamSaveLocal::PutSlot(TenantSlot, Newer) && Game.PresentState(Tenant).Who.HeroName == TEXT("Before rewind")
			&& Game.RestoreHero(Tenant, Chosen.Number)
			&& Game.PresentState(Tenant).Who.HeroName == Chosen.Who.HeroName, TEXT("rewind at capacity despite a newer primary"))) { return false; }
		const auto After = Game.ListCopies(Tenant);
		if (!Check(!After.IsEmpty() && After[0].Who.HeroName == TEXT("Before rewind")
			&& Shelf.Entries(TenantSlot).Num() == FGloamBackups::Most
			&& !After.ContainsByPredicate([&Chosen](const FGloamHeroCopy& Entry) { return Entry.Number == Chosen.Number; }),
			TEXT("playable secondary archived and requested copy restored even while pruned"))) { return false; }
		if (!Check(GloamSaveLocal::IsWhole(Good) && GloamSaveLocal::IsWhole(Newer)
			&& GloamSaveLocal::PutSlot(GloamSaveLocal::BackupFor(Tenant), Good)
			&& GloamSaveLocal::PutSlot(GloamSaveLocal::SlotFor(Tenant), Newer)
			&& Game.PresentState(Tenant).Who.HeroName == TEXT("Playable tenant"), TEXT("secondary is readable despite whole primary"))) { return false; }
		if (!Check(Game.DeleteHero(Tenant), TEXT("delete generated fallback tenant"))) { return false; }
		const auto Kept = Game.ListCopies(Tenant);
		if (!Check(!Kept.IsEmpty() && Kept[0].Who.HeroName == TEXT("Playable tenant"), TEXT("archive the playable secondary before deleting both saves"))) { return false; }
		if (!Check(Game.RestoreHero(Last, Copies[0].Number)
			&& Game.RestoreHero(Last, Copies[0].Number), TEXT("restore into a vacancy, then rewind at capacity"))) { return false; }
		return true;
	}

	bool Step(UWorld* World, const FString& Action)
	{
		if (!Check(Isolated(), TEXT("requires -GloamSlotTrial -userdir=<own absolute folder>/ and gloam_slots.txt there"))) { return false; }
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		UGloamUi* Ui = UGloamUi::Get(World);
		if (!Check(Game && Ui, TEXT("game and title UI present"))) { return false; }
		if (Action == TEXT("seed"))
		{
			if (!Seed(*Game)) { return false; }
			Ui->OpenScreen(EGloamScreen::HeroSelect);
		}
		else if (Action == TEXT("reload"))
		{
			// A second process can check the previous process's 15-slot directory without changing it.
			const auto Saved = Game->ListHeroSlots();
			const auto Order = ReadOrder();
			if (!Check(Order.Num() == Capacity && Used(Saved) == Capacity, TEXT("15 heroes survived restart"))) { return false; }
			const UGloamStash* Chest = Game->GetStash();
			if (!Check(Chest && Chest->Items().IsValidIndex(0) && Chest->FreeCells() + 1 == Chest->Items().Num()
				&& Chest->Items()[0].IsValid() && GloamStarSigns::Mark(Chest->Items()[0]) != INDEX_NONE,
				TEXT("one signed spare survived owner deletion, replacement and restart"))) { return false; }
			for (int32 I = 0; I < Capacity; ++I)
			{
				if (!Check(Saved[I].Id == Order[I] && !Saved[I].bDamaged, TEXT("every numbered entry is valid after restart"))) { return false; }
			}
			UE_LOG(LogGloam, Display, TEXT("SLOT CHECK PASS   reload 15/15"));
			return true;
		}
		if (!Check(Originals.Num() == Capacity, TEXT("seed must pass before testing controller input"))) { return false; }
		const auto Rows = Game->ListHeroSlots();
		const bool bCleared = Action == TEXT("cleared") || Action == TEXT("picker");
		const bool bReplaced = Action == TEXT("replaced");
		if (!Check(Rows.Num() == Capacity && Used(Rows) == Capacity - (bCleared ? 1 : 0)
			&& Available(Rows) == (bCleared ? Capacity : 0), TEXT("correct number of active heroes and vacancies"))) { return false; }
		for (int32 I = 0; I < Capacity - (bCleared || bReplaced ? 1 : 0); ++I)
		{
			if (!Check(Rows[I].Id == Originals[I] && !Rows[I].bDamaged, TEXT("original heroes stayed in their assigned slots"))) { return false; }
		}
		if (bCleared || bReplaced)
		{
			if (!Check(!Game->ListCopies(Originals.Last()).IsEmpty(), TEXT("deleted hero is recoverable"))) { return false; }
		}
		if (bReplaced)
		{
			if (!Check(Game->GetHero() && Rows.Last().Id == Game->GetHero()->Data().Id && !Originals.Contains(Rows.Last().Id)
				&& Rows.Last().HeroClass == static_cast<EGloamHeroClass>(GloamMenus::PerPage), TEXT("new hero from class page two occupies slot 15"))) { return false; }
		}
		else if (!Check(Ui->GetScreen() == (Action == TEXT("picker") ? EGloamScreen::NewHero : EGloamScreen::HeroSelect),
			TEXT("expected controller page"))) { return false; }
		UE_LOG(LogGloam, Display, TEXT("SLOT CHECK PASS   %s  %d/%d"), *Action, Used(Rows), Capacity);
		return true;
	}
}
#endif
