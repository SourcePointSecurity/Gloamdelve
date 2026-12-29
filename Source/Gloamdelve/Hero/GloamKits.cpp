// Which class gets which kit, and console commands to show the parts of all four quickly.
#include "Rules/GloamReach.h"
#include "GloamKit.h"

#include "Gloamdelve.h"
#include "Hero/GloamHarrierKit.h"
#include "Hero/GloamVigilKit.h"
#include "Hero/GloamHound.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWardenKit.h"
#include "Hero/GloamWickKit.h"
#include "Hero/GloamWrightKit.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "HAL/IConsoleManager.h"

UGloamKit* UGloamKit::Make(EGloamHeroClass Which, UGloamSpellCaster* InCaster)
{
	if (!InCaster)
	{
		return nullptr;
	}
	UGloamKit* Made = nullptr;
	switch (GloamReach::Is(Which) ? EGloamHeroClass::Tidecaller : Which)
	{
	case EGloamHeroClass::Bellwarden: Made = NewObject<UGloamWardenKit>(InCaster); break;
	case EGloamHeroClass::Harrier:    Made = NewObject<UGloamHarrierKit>(InCaster); break;
	case EGloamHeroClass::Wickblade:  Made = NewObject<UGloamWickKit>(InCaster); break;
	case EGloamHeroClass::Clockwright: Made = NewObject<UGloamWrightKit>(InCaster); break;
	case EGloamHeroClass::Tidecaller:
	case EGloamHeroClass::Ashsmith:
	case EGloamHeroClass::Thornkeeper:
	case EGloamHeroClass::Stormrunner:
	case EGloamHeroClass::Gravebinder:
	{
		UGloamVigilKit* NewHand = NewObject<UGloamVigilKit>(InCaster);
		NewHand->SetCalling(Which);
		Made = NewHand;
		break;
	}
	default:                          return nullptr;             // the Wizard's spells live in the caster
	}
	Made->Setup(InCaster);
	return Made;
}

#if !UE_BUILD_SHIPPING
namespace GloamKitsLocal
{
	// Gloam.KitAll [seconds between]: the eight skills of the hero's class, one after another, free and at once.
	void ShowAll(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Me = AGloamWizard::Find(World);
		UGloamSpellCaster* Caster = Me ? Me->GetCaster() : nullptr;
		if (!Caster)
		{
			return;
		}
		const float Apart = Args.Num() > 0 ? FMath::Clamp(FCString::Atof(*Args[0]), 0.3f, 20.f) : 1.8f;
		const TWeakObjectPtr<UGloamSpellCaster> Weak(Caster);
		int32 Turn = 0;
		for (const EGloamSpell Spell : GloamRules::Class(Me->HeroClass()).Spells)
		{
			if (Spell != EGloamSpell::None)
			{
				Caster->Later(Turn++ * Apart, [Weak, Spell]()
				{
					if (UGloamSpellCaster* Hand = Weak.Get())
					{
						UE_LOG(LogGloam, Display, TEXT("Gloam.KitAll: %s"), *StaticEnum<EGloamSpell>()->GetNameStringByValue(static_cast<int64>(Spell)));
						Hand->ForceCast(Spell);
					}
				});
			}
		}
	}

	// Gloam.Hound <where|call|pounce|hurt|fall>
	void HoundCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Me = AGloamWizard::Find(World);
		UGloamSpellCaster* Caster = Me ? Me->GetCaster() : nullptr;
		const UGloamHarrierKit* Kit = Caster ? Caster->FindKit<UGloamHarrierKit>() : nullptr;
		if (!Kit)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Hound: only a Harrier has one. Try Gloam.PlayAs Harrier 20"));
			return;
		}
		const FString What = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("where"));
		if (What == TEXT("call"))
		{
			Caster->ForceCast(EGloamSpell::HoundCall);
			return;
		}
		const TArray<TWeakObjectPtr<AGloamHound>> Pack = Kit->GetHounds();
		for (const TWeakObjectPtr<AGloamHound>& Entry : Pack)
		{
			AGloamHound* Each = Entry.Get();
			if (!Each)
			{
				continue;
			}
			if (What == TEXT("pounce"))
			{
				Each->Pounce(GloamKitLib::Quarry(Caster, 1200.f, 180.f));
			}
			if (What == TEXT("fall") || What == TEXT("hurt"))
			{
				FGloamHit Blow;
				Blow.Amount = Each->GetMaxHealth() * (What == TEXT("fall") ? 100.f : 0.3f);
				Blow.Origin = Each->GetActorLocation() + Each->GetActorForwardVector() * 80.0;
				Each->TakeHit(Blow, nullptr);
			}
			UE_LOG(LogGloam, Display, TEXT("Hound at %s, health %.0f of %.0f, %s, prey %s"), *Each->GetActorLocation().ToCompactString(),
				Each->GetHealth(), Each->GetMaxHealth(), Each->IsUp() ? TEXT("up") : TEXT("down"), *GetNameSafe(Each->GetPrey()));
		}
	}

	// Gloam.Wick <state|flow|double>
	void WickCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Me = AGloamWizard::Find(World);
		UGloamSpellCaster* Caster = Me ? Me->GetCaster() : nullptr;
		const UGloamWickKit* Kit = Caster ? Caster->FindKit<UGloamWickKit>() : nullptr;
		if (!Kit)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Wick: only for a Wickblade. Try Gloam.PlayAs Wickblade 20"));
			return;
		}
		const FString What = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("state"));
		if (What == TEXT("flow"))
		{
			Caster->GainMana(1000.f);
		}
		else if (What == TEXT("double"))
		{
			FGloamDoublePlan Plan;
			Plan.Seconds = 5.f;
			Plan.bLures = true;
			AGloamDouble::Leave(Caster, GloamKitLib::FeetOf(Me), Me->GetAim(), Plan);
		}
		UE_LOG(LogGloam, Display, TEXT("Wickblade: %s"), *Kit->Describe());
	}

	// Gloam.Machines <state|all|wind|fold>
	void MachinesCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Me = AGloamWizard::Find(World);
		UGloamSpellCaster* Caster = Me ? Me->GetCaster() : nullptr;
		UGloamWrightKit* Kit = Caster ? Caster->FindKit<UGloamWrightKit>() : nullptr;
		if (!Kit)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Machines: only for a Clockwright. Try Gloam.PlayAs Clockwright 20"));
			return;
		}
		const FString What = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("state"));
		if (What == TEXT("all"))
		{
			// Two posts, because one alone only makes the weak arc.
			static const EGloamSpell Order[] = { EGloamSpell::WalkingEngine, EGloamSpell::SpitterTurret, EGloamSpell::CoilPost, EGloamSpell::CoilPost,
				EGloamSpell::MagnetCrank };
			const TWeakObjectPtr<UGloamSpellCaster> Weak(Caster);
			float When = 0.f;
			for (const EGloamSpell Spell : Order)
			{
				Caster->Later(When, [Weak, Spell]()
				{
					if (UGloamSpellCaster* Hand = Weak.Get())
					{
						Hand->ForceCast(Spell);
					}
				});
				When += 1.1f;
			}
		}
		else if (What == TEXT("wind"))
		{
			Caster->ForceCast(EGloamSpell::Overwind);
		}
		else if (What == TEXT("fold"))
		{
			Kit->FoldAll();
		}
		UE_LOG(LogGloam, Display, TEXT("Clockwright: %s"), *Kit->Describe());
	}

	FAutoConsoleCommandWithWorldAndArgs ShowAllConsole(TEXT("Gloam.KitAll"),
		TEXT("Gloam.KitAll [seconds between]: all eight skills of the class, one after another."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShowAll));
	FAutoConsoleCommandWithWorldAndArgs HoundConsole(TEXT("Gloam.Hound"), TEXT("Gloam.Hound <where|call|pounce|hurt|fall>: the Harrier's hound."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&HoundCommand));
	FAutoConsoleCommandWithWorldAndArgs WickConsole(TEXT("Gloam.Wick"),
		TEXT("Gloam.Wick <state|flow|double>: the Wickblade's Flow and row of skills, a full gauge, or an afterimage that lures."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&WickCommand));
	FAutoConsoleCommandWithWorldAndArgs MachinesConsole(TEXT("Gloam.Machines"),
		TEXT("Gloam.Machines <state|all|wind|fold>: lists the Clockwright's machines, builds one of each, overwinds or folds them."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&MachinesCommand));
}
#endif
