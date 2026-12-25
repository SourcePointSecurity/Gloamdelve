// Console commands for the great armoury, so that every piece of it can be held without looking for it. They change the hero that is
// being played: use Gloam.PlayAs first, which makes a throw-away one.
#include "Rules/GloamArmoury.h"

#if !UE_BUILD_SHIPPING

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"

#include "HAL/IConsoleManager.h"

namespace GloamArmouryCommands
{
	UGloamHero* HeroOrWord(UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { UE_LOG(LogGloam, Warning, TEXT("Gloam.Arms: no hero is being played")); }
		return Hero;
	}

	// Gloam.Arms.Works: everything that works on the hero now, and where it comes from.
	void Works(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = HeroOrWord(World);
		if (!Hero) { return; }
		const FGloamHeroSave& Data = Hero->Data();
		const FGloamWorks Now = GloamArmoury::WorksOf(Data);
		const FGloamHeftRow& Heft = GloamArmoury::HeftWorn(Data);
		UE_LOG(LogGloam, Display, TEXT("ARMS weight %d, Slipstep %.0f cm, hand +%.1f%%, factors of step blow, held end and row %.2f %.2f %.2f, %d lines of pearls"), GloamArmoury::WeightOf(Data), Heft.Slip,
			100.f * Now.FamilyDamage, Now.StepFit, Now.HeldFit, Now.RowFit, Now.Lines.Num());
		for (const FGloamWorks::FOne& One : Now.All)
		{
			UE_LOG(LogGloam, Display, TEXT("  %-20s %-20s %.3f %.3f %.3f %.3f"), *One.Source.ToString(), *One.Work.Word.ToString(), One.Work.A, One.Work.B, One.Work.C, One.Work.D);
		}
	}

	// Gloam.Arms.Give <named thing or base> [level] [spare blow 0 to 2]. A named thing comes with its name and colour, a base as Gilded.
	void Give(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroOrWord(World);
		if (!Hero) { return; }
		const FName Word = Args.Num() > 0 ? FName(*Args[0]) : NAME_None;
		const FGloamNamedRow* Named = GloamArmoury::FindNamed(Word);
		const FGloamItemBase* Base = GloamRules::FindBase(Named ? Named->Base : Word);
		if (!Base)
		{
			UE_LOG(LogGloam, Display, TEXT("Use: Gloam.Arms.Give <named thing or base> [level] [spare blow 0 to 2]. The named things:"));
			for (const FGloamNamedRow& Row : GloamArmoury::Named()) { UE_LOG(LogGloam, Display, TEXT("  %-22s %s, a %s"), *Row.Id.ToString(), *Row.Name.ToString(), *Row.Base.ToString()); }
			return;
		}
		FGloamItem Item = GloamRulesInner::PlainItem(Base->Id, FMath::Clamp(Args.Num() > 1 ? FCString::Atoi(*Args[1]) : Hero->Data().CurrentFloor, 1, 900));
		Item.Rarity = Named ? Named->Rarity : EGloamRarity::Gilded;
		FRandomStream Rng(static_cast<int32>(GetTypeHash(Item.Id)));
		GloamRulesInner::RollAffixes(Rng, Item, Hero->HeroClass());
		GloamArmoury::Finish(Item, Named ? Named->Id : NAME_None);
		const FGloamKindRow* Kind = GloamArmoury::Kind(Item.Base);
		if (Args.Num() > 2 && Kind)
		{
			GloamArmoury::TakeStrangerOut(Item);
			FGloamItemNote& Mark = Item.Notes.AddDefaulted_GetRef();
			Mark.Kind = GloamArmoury::Notes::Stranger;
			Mark.Row = Kind->Family;
			Mark.Count = FMath::Clamp(FCString::Atoi(*Args[2]), 0, 2);
		}
		const bool bAdded = Hero->AddItem(Item);
		UE_LOG(LogGloam, Display, TEXT("%s: %s"), bAdded ? TEXT("In the pack") : TEXT("The pack is full"), *Item.Name);
	}

	// Gloam.Arms.Hold <named thing or base> [level] [spare blow]: the same, and straight into the hand.
	void Hold(const TArray<FString>& Args, UWorld* World)
	{
		Give(Args, World);
		UGloamHero* Hero = HeroOrWord(World);
		if (!Hero || Args.Num() == 0) { return; }
		const FGloamNamedRow* Named = GloamArmoury::FindNamed(FName(*Args[0]));
		const FName Base = Named ? Named->Base : FName(*Args[0]);
		const int32 Place = Hero->Data().Pack.FindLastByPredicate([Base](const FGloamItem& Each) { return Each.IsValid() && Each.Base == Base; });
		const bool bWorn = Place != INDEX_NONE && Hero->EquipFromPack(Place);
		UE_LOG(LogGloam, Display, TEXT("%s"), bWorn ? TEXT("Worn now") : TEXT("This hero cannot wear it"));
	}

	// Gloam.Arms.Row [base]: the row of a kind, or of the weapon in hand, blow by blow.
	void Row(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = HeroOrWord(World);
		if (!Hero) { return; }
		const FGloamKindRow* Kind = Args.Num() > 0 ? GloamArmoury::Kind(FName(*Args[0])) : nullptr;
		const FGloamRowNow Now = Kind ? GloamArmoury::RowWith(*Kind, INDEX_NONE) : GloamArmoury::RowOf(Hero->Data().Worn.FindRef(EGloamSlot::Weapon));
		if (!Now.Kind)
		{
			UE_LOG(LogGloam, Display, TEXT("Use: Gloam.Arms.Row <base of a weapon>. The kinds:"));
			for (const FGloamKindRow& Each : GloamArmoury::Kinds()) { UE_LOG(LogGloam, Display, TEXT("  %-18s %s"), *Each.Base.ToString(), *Each.Family.ToString()); }
			return;
		}
		const EGloamHeroClass Who = Hero->HeroClass();
		UE_LOG(LogGloam, Display, TEXT("%s of the %s: %.2f hits a second, held end %.2f hits in %.2f s"), *Now.Kind->Name.ToString(), *Now.Kind->Family.ToString(), GloamArmoury::RowRate(Now, Who),
			GloamArmoury::HeldWorth(Now, Who), GloamArmoury::HeldSeconds(Now));
		for (int32 Blow = 0; Blow < Now.Row.Num(); ++Blow)
		{
			UE_LOG(LogGloam, Display, TEXT("  %d: shape %d, reach %.0f, %.2f s, %.2f hits, gauge x%.2f%s"), Blow + 1, static_cast<int32>(Now.Row[Blow].Shape), Now.Row[Blow].Reach, Now.Row[Blow].Seconds,
				GloamArmoury::Worth(Now, Blow, Who), GloamArmoury::GaugeShare(Now, Blow, Who), Blow == Now.Stranger ? TEXT(", a stranger") : TEXT(""));
		}
	}

	// Gloam.Arms.Points <family> <points>: what the hero's hand knows. Gloam.Arms.Falls <count> does the same for the weapon in hand.
	void Points(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroOrWord(World);
		if (!Hero) { return; }
		const FGloamFamilyRow* Family = Args.Num() > 1 ? GloamArmoury::Family(FName(*Args[0])) : nullptr;
		if (!Family)
		{
			UE_LOG(LogGloam, Display, TEXT("Use: Gloam.Arms.Points <family> <0 to %d>. The families:"), GloamArmoury::PointsFor(GloamArmoury::TopGrade));
			for (const FGloamFamilyRow& Each : GloamArmoury::Families()) { UE_LOG(LogGloam, Display, TEXT("  %-12s grade %d"), *Each.Id.ToString(), GloamArmoury::GradeIn(Hero->Data(), Each.Id)); }
			return;
		}
		const int32 Wanted = FMath::Clamp(FCString::Atoi(*Args[1]), 0, GloamArmoury::PointsFor(GloamArmoury::TopGrade));
		Hero->Change([Family, Wanted](FGloamHeroSave& Data)
		{
			Data.Armoury.FamilyUse.Add(Family->Id, Wanted);
			return true;
		});
		UE_LOG(LogGloam, Display, TEXT("%s: grade %d"), *Family->Id.ToString(), GloamArmoury::GradeIn(Hero->Data(), Family->Id));
	}

	void Falls(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = HeroOrWord(World);
		if (!Hero || Args.Num() == 0) { return; }
		const int32 Wanted = FMath::Clamp(FCString::Atoi(*Args[0]), 0, 100000);
		const bool bDone = Hero->Change([Wanted](FGloamHeroSave& Data)
		{
			FGloamItem* Weapon = Data.Worn.Find(EGloamSlot::Weapon);
			if (!Weapon || !Weapon->IsValid() || GloamArmoury::Falls(*Weapon) >= Wanted) { return false; }
			while (GloamArmoury::Falls(*Weapon) < Wanted)
			{
				const int32 Before = GloamArmoury::Falls(*Weapon);
				GloamArmoury::AddFall(*Weapon);
				if (GloamArmoury::Falls(*Weapon) == Before) { return false; }                 // no weapon of the table
			}
			return true;
		});
		UE_LOG(LogGloam, Display, TEXT("%s"), bDone ? TEXT("Counted") : TEXT("Nothing changed: no weapon in hand, or it has felled more than that"));
	}

	FAutoConsoleCommandWithWorldAndArgs WorksCommand(TEXT("Gloam.Arms.Works"), TEXT("Everything of the armory that works on the hero now."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Works));
	FAutoConsoleCommandWithWorldAndArgs GiveCommand(TEXT("Gloam.Arms.Give"), TEXT("<named thing or base> [level] [spare blow 0 to 2]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Give));
	FAutoConsoleCommandWithWorldAndArgs HoldCommand(TEXT("Gloam.Arms.Hold"), TEXT("<named thing or base> [level] [spare blow 0 to 2]: into the hand"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Hold));
	FAutoConsoleCommandWithWorldAndArgs RowCommand(TEXT("Gloam.Arms.Row"), TEXT("[base]: the row of a kind or of the weapon in hand"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Row));
	FAutoConsoleCommandWithWorldAndArgs PointsCommand(TEXT("Gloam.Arms.Points"), TEXT("<family> <points> of mastery"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Points));
	FAutoConsoleCommandWithWorldAndArgs FallsCommand(TEXT("Gloam.Arms.Falls"), TEXT("<count>: foes that fell to the weapon in hand"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Falls));
}

#endif
