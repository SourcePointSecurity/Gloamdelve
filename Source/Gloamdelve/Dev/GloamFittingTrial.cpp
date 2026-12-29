// Development fixtures mutate only the temporary hero created with -GloamAuto or PlayAs.
// They never apply a hit, fire an ability, skip a cooldown or grant a link reward.
#if !UE_BUILD_SHIPPING
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Rules/GloamCrossroads.h"
#include "Rules/GloamLinks.h"
#include "Rules/GloamReach.h"

namespace GloamFittingTrial
{
	static UGloamHero* Temp(UWorld* World)
	{
		auto* Game=UGloamGameInstance::Get(World);
		return Game && Game->IsTemporary() ? Game->GetHero() : nullptr;
	}

	static void Show(const TArray<FString>& Args,UWorld* World)
	{
		UGloamHero* Hero=Temp(World);
		const int32 J=Args.Num()==1?FCString::Atoi(*Args[0]):-1;
		if (!Hero || J<0 || J>2) { return; }
		const auto Who=Hero->HeroClass();
		const auto* Link=GloamLinks::Rule(Who,J);
		if (!Link) { return; }
		const auto& Kit=GloamRules::Class(Who);
		FGloamHeroSave Copy=Hero->Data();
		// Set up points in reachable tiers then buy the actual crossroad.
		Copy.Masteries.Reset();
		for (const auto& Node:GloamRules::Masteries(Who))
		{
			const int32 Need=GloamCrossroads::Needs-GloamCrossroads::PointsIn(Copy.Masteries,Who,Node.Branch);
			if (Need>0 && Node.Tier<3 && GloamRulesInner::MasteryOpen(Copy.Masteries,Node))
			{
				Copy.Masteries.Add(Node.Id,FMath::Min(Need,Node.MaxRank));
			}
		}
		Copy.MasteryPoints=GloamCrossroads::Cost;
		if (!GloamCrossroads::Light(Copy,J)) { UE_LOG(LogGloam,Error,TEXT("TRIAL cannot light %s"),Link->Title); return; }
		Copy.Buttons.Reset();
		for (int32 I:{int32(Link->Start),int32(Link->End),1,2,3,4,5})
		{
			if (I && Copy.Buttons.Num()<5) { Copy.Buttons.AddUnique(Kit.Spells[I]); }
		}
		// All three sets on the 50 Reach crews. Wait a few frames and call
		// CheckFit to inspect actual skinned actor attachments on screen.
		if (GloamReach::Is(Who))
		{
			const auto& Crew=GloamReach::Crew(Who);
			for (int32 I=0;I<4;++I)
			{
				const FName Id(Crew.Gear[13+J*4+I]);
				const auto* Item=GloamRules::FindBase(Id);
				if (!Item || !Item->ForClass(Who)) { UE_LOG(LogGloam,Error,TEXT("TRIAL invalid fitting %s"),*Id.ToString()); return; }
				FGloamItem Gear=GloamRulesInner::PlainItem(Id,20);
				Gear.Rarity=EGloamRarity::Gilded;
				Copy.Worn.Add(Item->Slot,Gear);
			}
		}
		Hero->LoadFrom(Copy);
		if (!GloamCrossroads::Has(Hero->Data(),J)) { UE_LOG(LogGloam,Error,TEXT("TRIAL repair lost %s"),Link->Title); return; }
		UE_LOG(LogGloam,Display,TEXT("TRIAL staged %s index %d"),Link->Title,J);
	}

	static void Check(const TArray<FString>& Args,UWorld* World)
	{
		auto* Hero=Temp(World);
		auto* Pawn=AGloamWizard::Find(World);
		if (!Hero || !Pawn || !GloamReach::Is(Hero->HeroClass())) { return; }
		const auto& Crew=GloamReach::Crew(Hero->HeroClass());
		const TInlineComponentArray<UStaticMeshComponent*> Parts(Pawn);
		TSet<FString> Unique;
		for (auto* P:Parts)
		{
			if (!IsValid(P) || !P->IsRegistered() || !P->GetStaticMesh() || !P->IsVisible()) { continue; }
			FString Stem,Id;
			if (!P->GetStaticMesh()->GetName().Split(TEXT("Crest_"),&Stem,&Id) || !Stem.StartsWith(TEXT("SM_Gear"))) { continue; }
			const FVector Offset=P->GetComponentLocation()-Pawn->GetActorLocation();
			if (Offset.ContainsNaN() || Offset.Size()>260.f || P->GetComponentScale().GetAbsMin()<.001f)
			{
				UE_LOG(LogGloam,Error,TEXT("FITTING bad transform %s"),*Id);
				continue;
			}
			Unique.Add(Id);
		}
		const int32 J=Args.Num()==1?FCString::Atoi(*Args[0]):-1;
		if (J<0 || J>2) { return; }
		int32 Matched=0;
		for (int32 I=0;I<4;++I)
		{
			const TCHAR* Id=Crew.Gear[13+J*4+I];
			if (Unique.Contains(Id)) { ++Matched; }
			else if (I!=3) { UE_LOG(LogGloam,Error,TEXT("FITTING missing %s"),Id); }
		}
		UE_LOG(LogGloam,Display,TEXT("FITTING %s set %d worn %d visible %d"),Crew.Name,J,Matched,Unique.Num());
	}
	static FAutoConsoleCommandWithWorldAndArgs A(TEXT("Gloam.Trial.Link"),TEXT("Dress a temporary hero and prepare a paired-skill test."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Show));
	static FAutoConsoleCommandWithWorldAndArgs B(TEXT("Gloam.Trial.CheckFit"),TEXT("Inspect visible armour on the active temporary hero."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Check));
}
#endif
