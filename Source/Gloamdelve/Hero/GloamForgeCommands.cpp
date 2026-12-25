// Console commands of the forge and the weapon families, for trying things out. Not in the shipped game.
#include "Hero/GloamForgeHand.h"

#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamCraft.h"
#include "World/GloamForgeFinds.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Gloamdelve.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

struct FGloamForgeCommands
{
	using FArgs = TArray<FString>;

	static UGloamHero* HeroFor(UWorld* World)
	{
		UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		if (!Who) { UE_LOG(LogGloam, Warning, TEXT("Gloam.Forge: start a delve first")); }
		return Who;
	}

	// The worn piece in a place, 1 the weapon to 9; the weapon when nothing is said.
	static FGloamItem* WornAt(FGloamHeroSave& Data, const FArgs& Args, int32 At)
	{
		const int32 Slot = Args.IsValidIndex(At) ? FCString::Atoi(*Args[At]) : 1;
		FGloamItem* Item = Slot > 0 && Slot < GloamCount<EGloamSlot>() ? Data.Worn.Find(static_cast<EGloamSlot>(Slot)) : nullptr;
		return Item && Item->IsValid() ? Item : nullptr;
	}

	static void Gift(const FArgs& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		if (!Who) { return; }
		const int32 Count = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 0, static_cast<int32>(GloamForge::DrawerMost)) : 50;
		Who->Change([Count](FGloamHeroSave& Data)
		{
			for (const FGloamCoreRow& Row : GloamForge::Cores()) { GloamForge::AddCore(Data, Row.Id, Count - GloamForge::HaveCore(Data, Row)); }
			Data.Filings = FMath::Max(Data.Filings, 200000);
			return true;
		});
	}

	static void Make(const FArgs& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		if (!Who) { return; }
		GloamForge::FPlan Plan;
		Plan.Frame = Args.Num() > 0 ? FName(*Args[0]) : NAME_None;
		Plan.Core = Args.Num() > 1 ? FName(*Args[1]) : GloamForge::Cores()[0].Id;
		const FString Temper = Args.Num() > 2 ? Args[2].ToLower() : FString();
		Plan.Temper = Temper == TEXT("over") ? EGloamTemper::Over : Temper == TEXT("slow") ? EGloamTemper::Slow : EGloamTemper::Quick;
		if (!GloamRules::FindBase(Plan.Frame))
		{
			const TArray<FName> Open = GloamCraft::BasesFor(Who->HeroClass(), EGloamSlot::Weapon);
			Plan.Frame = Open.Num() > 0 ? Open[0] : NAME_None;
		}
		FText Why;
		if (!GloamForge::MayForge(Who->Data(), Plan, &Why)) { UE_LOG(LogGloam, Warning, TEXT("Gloam.Forge.Make: %s"), *Why.ToString()); return; }
		Who->Change([&Plan](FGloamHeroSave& Data)
		{
			const FGloamItem Fruit = GloamForge::Forge(Data, Plan);
			Tell(Fruit);
			return Fruit.IsValid();
		});
	}

	static void Curse(const FArgs& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		if (!Who) { return; }
		Who->Change([&Args](FGloamHeroSave& Data)
		{
			FGloamItem* Item = WornAt(Data, Args, 0);
			if (!Item) { return false; }
			FRandomStream Rng(Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 1);
			GloamForge::PutCurse(*Item, Rng, Data.HeroClass);
			Tell(*Item);
			return true;
		});
	}

	static void Deeds(const FArgs& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		if (!Who) { return; }
		const int32 Count = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 100000) : 1000;
		Who->Change([Count](FGloamHeroSave& Data)
		{
			int32 Times[GloamCount<EGloamFeat>()];
			for (int32& Each : Times) { Each = Count; }
			TArray<FText> News;
			GloamForge::Count(Data, Times, &News);
			for (const FText& Line : News) { UE_LOG(LogGloam, Display, TEXT("Gloam.Forge.Deeds: %s"), *Line.ToString()); }
			return true;
		});
	}

	static void End(const FArgs& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		if (!Who) { return; }
		Who->Change([&Args](FGloamHeroSave& Data)
		{
			FGloamItem* Item = WornAt(Data, Args, 0);
			const FGloamFeatRow* Ripe = Item ? GloamForge::RipeFeat(*Item) : nullptr;
			if (!Ripe) { UE_LOG(LogGloam, Warning, TEXT("Gloam.Forge.End: nothing there is ready. Gloam.Forge.Deeds helps")); return false; }
			const bool bDone = GloamForge::TakeEnding(*Item, Ripe->Id, Args.Num() > 1 && FCString::Atoi(*Args[1]) == 2 ? 1 : 0);
			Tell(*Item);
			return bDone;
		});
	}

	static void Story(const FArgs& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		if (!Who) { return; }
		if (const FGloamStoryRow* Row = Args.Num() > 0 ? GloamForge::Story(FName(*Args[0])) : nullptr)
		{
			const FGloamItem Item = GloamForge::StoryPiece(*Row, GloamCraft::MadeLevel(Who->Data()), Who->Data().HeroSeed);
			if (Who->AddItem(Item)) { Tell(Item); }
			return;
		}
		for (const FName Id : GloamForge::OwnStories(Who->Data()))
		{
			const FGloamStoryRow& Own = *GloamForge::Story(Id);
			UE_LOG(LogGloam, Display, TEXT("Gloam.Forge.Story: %-14s %-28s %s%s"), *Id.ToString(), *Own.Name.ToString(), *GloamForge::WayText(Own.Way).ToString(),
				Who->Data().Forge.Stories.Contains(Id) ? TEXT(" (found)") : TEXT(""));
		}
	}

	static void Show(const FArgs& Args, UWorld* World)
	{
		const UGloamHero* Who = HeroFor(World);
		const AGloamWizard* Me = AGloamWizard::Find(World);
		const UGloamForgeHand* Hand = Me ? UGloamForgeHand::Of(Me->GetCaster()) : nullptr;
		if (!Who || !Hand) { return; }
		UE_LOG(LogGloam, Display, TEXT("Gloam.Forge.Show: %s"), *Hand->Describe());
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Who->Data().Worn) { if (Pair.Value.IsValid()) { Tell(Pair.Value); } }
	}

	static void Tell(const FGloamItem& Item)
	{
		UE_LOG(LogGloam, Display, TEXT("  %s, level %d, %d lines"), *Item.Name, Item.ItemLevel, Item.Affixes.Num());
		for (const GloamForge::FLine& Line : GloamForge::Card(Item)) { UE_LOG(LogGloam, Display, TEXT("    %s"), *Line.Text.ToString()); }
		for (const FGloamFeatRow* Row : GloamForge::Hears(Item)) { UE_LOG(LogGloam, Display, TEXT("    remembers: %s, %d of %d"), *Row->Text.ToString(), GloamForge::Progress(Item, *Row), Row->Need); }
	}
};

namespace GloamForgeCommandsLocal
{
	using FRun = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs GiftCommand(TEXT("Gloam.Forge.Cores"), TEXT("Gloam.Forge.Cores [count]: so many of every core, and filings, for trying the forge."), FRun::CreateStatic(&FGloamForgeCommands::Gift));
	FAutoConsoleCommandWithWorldAndArgs MakeCommand(TEXT("Gloam.Forge.Make"), TEXT("Gloam.Forge.Make [frame id] [core id] [quick|slow|over]: makes one as at the forge, and pays for it."), FRun::CreateStatic(&FGloamForgeCommands::Make));
	FAutoConsoleCommandWithWorldAndArgs CurseCommand(TEXT("Gloam.Forge.Curse"), TEXT("Gloam.Forge.Curse [place 1-9] [number]: puts a curse on what is worn there. Weapon if nothing is said."), FRun::CreateStatic(&FGloamForgeCommands::Curse));
	FAutoConsoleCommandWithWorldAndArgs DeedsCommand(TEXT("Gloam.Forge.Deeds"), TEXT("Gloam.Forge.Deeds [count]: as if every deed had been done so often, for all that is worn."), FRun::CreateStatic(&FGloamForgeCommands::Deeds));
	FAutoConsoleCommandWithWorldAndArgs EndCommand(TEXT("Gloam.Forge.End"), TEXT("Gloam.Forge.End [place 1-9] [1|2]: writes that ending of the first deed that is done."), FRun::CreateStatic(&FGloamForgeCommands::End));
	FAutoConsoleCommandWithWorldAndArgs StoryCommand(TEXT("Gloam.Forge.Story"), TEXT("Gloam.Forge.Story [id]: that piece with a story into the satchel. Without an id: the twelve of this hero and where they are."), FRun::CreateStatic(&FGloamForgeCommands::Story));
	FAutoConsoleCommandWithWorldAndArgs ShowCommand(TEXT("Gloam.Forge.Show"), TEXT("Gloam.Forge.Show: what the weapon in hand and the rules of the worn gear do right now."), FRun::CreateStatic(&FGloamForgeCommands::Show));
}

#endif
