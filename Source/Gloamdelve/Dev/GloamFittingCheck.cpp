// Exercises the actual satchel UI with a deterministic pack. Only available
// to a test launch with an explicit isolated profile and opt-in switch.
#include "GloamHero.h"
#include "Rules/GloamStarSigns.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamFamiliar.h"
#include "GloamWizard.h"
#if !UE_BUILD_SHIPPING
#include "GloamGameInstance.h"
#include "GloamRules.h"
#include "Gloamdelve.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"

namespace GloamFittingCheck
{
	static void Run(const TArray<FString>& Args,UWorld* World)
	{
		FString Profile;
		if (!FParse::Param(FCommandLine::Get(),TEXT("GloamFittingTest")) ||
			!FParse::Value(FCommandLine::Get(),TEXT("-UserDir="),Profile) || !Profile.Contains(TEXT("QA_"))) { return; }
		UGloamHero* Owner=UGloamGameInstance::HeroOf(World);
		if (!Owner || Args.Num()!=1) { return; }
		static TArray<FGloamItem> Pack;
		static TMap<EGloamSlot,FGloamItem> Worn;
		static FGuid Id;
		if (Args[0].StartsWith(TEXT("rally")))
		{
			const int32 Choice = FCString::Atoi(*Args[0].Mid(5));
			auto* Wizard = AGloamWizard::Find(World);
			if (!Wizard || !Wizard->GetCaster() || Choice < 0 || Choice > GloamFamiliar::Rest || Owner->Data().Level<30 ||
				!UGloamGameInstance::Get(World)->IsTemporary())
			{
				UE_LOG(LogGloam,Error,TEXT("Pet trial requires a temporary level 30 hero")); return;
			}
			Owner->Change([&](FGloamHeroSave& Save) { Save.Familiar=static_cast<uint8>(Choice); return true; });
			Wizard->GetCaster()->NoteFight();
			UE_LOG(LogGloam,Display,TEXT("FITTING familiar %d"), GloamFamiliar::Active(Owner->Data()));
			return;
		}
		if (Args[0] == TEXT("stars") || Args[0] == TEXT("stars2") || Args[0] == TEXT("stars3"))
		{
			if (!UGloamGameInstance::Get(World)->IsTemporary()) { return; }
			FRandomStream Seed(Args[0] == TEXT("stars2") ? 1736 : Args[0] == TEXT("stars3") ? 28531 : 91378);
			int32 I = 0;
			for (const auto Slot : {EGloamSlot::Helmet,EGloamSlot::Chest,EGloamSlot::Chest,EGloamSlot::Gloves,
				EGloamSlot::Boots,EGloamSlot::Weapon,EGloamSlot::Offhand,EGloamSlot::RingLeft})
			{
				auto Piece = GloamRules::RollItem(Seed,65,EGloamRarity::Gilded,Slot,Owner->HeroClass());
				const int32 Desired = I<2 ? 0 : I<4 ? 2 : I-1;
				const FGloamItem Original = Piece;
				for (int32 Roll=0; Roll<1024 && GloamStarSigns::Mark(Piece)!=Desired; ++Roll)
				{
					Piece = Original;
					GloamStarSigns::Scatter(Piece,379*Roll+91,65,true,true,true);
				}
				if (!Owner->CanWear(Piece) || GloamStarSigns::Mark(Piece)!=Desired || !Owner->AddItem(Piece))
				{
					UE_LOG(LogGloam,Error,TEXT("Star trial unable to prepare piece %d"), I); return;
				}
				++I;
			}
			UE_LOG(LogGloam,Display,TEXT("FITTING 8 signed items ready")); return;
		}
		if (Args[0]==TEXT("checkstars"))
		{
			const auto& Sheet = Owner->Sheet();
			UE_LOG(LogGloam,Display,TEXT("FITTING stars helmet %d chest %d damage %.3f"),
				GloamStarSigns::Mark(Owner->Worn(EGloamSlot::Helmet)),GloamStarSigns::Mark(Owner->Worn(EGloamSlot::Chest)),Sheet.DamagePerSecond);
			return;
		}
		if (Args[0]==TEXT("harbour"))
		{
			for (const TCHAR* Code : {TEXT("BarnacleHelm"),TEXT("SignalCoat"),TEXT("GroveWraps"),TEXT("UshersShoes"),
				TEXT("ChartCap"),TEXT("BellmetalCuirass"),TEXT("WireMitts"),TEXT("KilnSabatons")})
			{
				const FGloamItem Item = GloamRulesInner::PlainItem(FName(Code), 60);
				if (!Owner->CanWear(Item) || !Owner->AddItem(Item))
				{
					UE_LOG(LogGloam,Error,TEXT("FITTING missing harbour piece %s"), Code);
					return;
				}
			}
			UE_LOG(LogGloam,Display,TEXT("FITTING 8 additions"));
			return;
		}
		if (Args[0]==TEXT("prepare"))
		{
			const auto Class=Owner->HeroClass();
			FRandomStream Rand(91842+GloamIndex(Class));
			for (const EGloamSlot Slot : {EGloamSlot::Weapon,EGloamSlot::Chest,EGloamSlot::Helmet,EGloamSlot::Gloves,
				EGloamSlot::Boots,EGloamSlot::Offhand,EGloamSlot::Amulet,EGloamSlot::RingLeft})
			{
				const auto& Item=GloamRules::RollItem(Rand,60,EGloamRarity::Gilded,Slot,Class);
				if (!Owner->CanWear(Item) || !Owner->AddItem(Item))
				{
					UE_LOG(LogGloam,Error,TEXT("FITTING unable to add %s"),*Item.Base.ToString());
					return;
				}
			}
			UE_LOG(LogGloam,Display,TEXT("FITTING 8 additions"));
		}
		else if (Args[0]==TEXT("before"))
		{
			Id=Owner->Data().Id;
			Worn=Owner->Data().Worn;
			Pack=Owner->Data().Pack;
			UE_LOG(LogGloam,Display,TEXT("FITTING snapshot %d worn, %d cells"),Worn.Num(),Pack.Num());
		}
		else if (Args[0]==TEXT("after"))
		{
			const auto& Live=Owner->Data();
			bool bSame=Live.Id==Id && Live.Pack.Num()==Pack.Num() && Live.Worn.Num()==Worn.Num() && !Pack.IsEmpty();
			const auto Equal=[](const FGloamItem& A,const FGloamItem& B)
			{
				return FGloamItem::StaticStruct()->CompareScriptStruct(&A,&B,0);
			};
			for (int32 I=0; bSame && I<Pack.Num(); ++I) { bSame=Equal(Pack[I],Live.Pack[I]); }
			for (const auto& Pair:Worn)
			{
				const auto* Item=Live.Worn.Find(Pair.Key);
				bSame=bSame && Item && Equal(Pair.Value,*Item);
			}
			if (!bSame) { UE_LOG(LogGloam,Error,TEXT("FITTING equipment changed during preview")); }
			else { UE_LOG(LogGloam,Display,TEXT("FITTING inventory identical")); }
		}
	}
	static FAutoConsoleCommandWithWorldAndArgs Command(TEXT("Gloam.FittingCheck"),TEXT("Check a test inventory before and after one preview."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run));
}
#endif
