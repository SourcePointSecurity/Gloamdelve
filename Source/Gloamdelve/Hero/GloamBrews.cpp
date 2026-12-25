#include "GloamBrews.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "Hero/GloamForgeHand.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamHarbour.h"

#define LOCTEXT_NAMESPACE "GloamBrews"

namespace GloamBrewsLocal
{
	constexpr float PlainHeal = 0.40f;              // as a tonic
	constexpr float PlainSeconds = 1.5f;
	constexpr float RedHeal = 0.50f;
	constexpr float RedSeconds = 6.f;
	constexpr float BlueGauge = 40.f;
	constexpr float BlueHeal = 0.20f;
	constexpr float StillSeconds = 1.f;
	constexpr float SaltFactor = 2.f;

	TWeakObjectPtr<const AGloamWizard> Salted;      // who has drunk Salt and not used it yet. A new floor brings a new body, and it is gone
}

bool FGloamBrews::Drink(AGloamWizard& Wizard)
{
	UGloamHarbour* Harbour = UGloamHarbour::Get(&Wizard);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Wizard);
	const AGloamGameMode* Mode = AGloamGameMode::Get(&Wizard);
	if (!Harbour || !Hero || !Wizard.IsUp() || Wizard.TonicLeft > 0.f || (Mode && Mode->GetFloorInfo().IsMooring())) { return false; }
	const EGloamBrew Brew = GloamHarbour::NextBrew(Hero->Data(), Harbour->Data());
	if (Brew >= EGloamBrew::Count) { return false; }
	const bool bHurt = Wizard.GetHealth() < Wizard.GetMaxHealth() - 0.5f;
	const bool bWanted = bHurt || (Brew == EGloamBrew::Blue && Wizard.GetMana() < Wizard.GetMaxMana() - 5.f) || (Brew == EGloamBrew::Salt && !HasSalt(&Wizard));
	if (!bWanted) { return false; }

	const FGuid Id = Hero->Data().Id;
	const int32 Stretch = GloamHarbour::StretchOf(Hero->Data());
	Harbour->Change([&Id, Stretch](FGloamHarbourSave& Data)
	{
		FGloamHarbourGuest& Guest = Data.Guests.FindOrAdd(Id);
		if (Guest.Stretch != Stretch) { Guest.Stretch = Stretch; Guest.Drunk = 0; }
		++Guest.Drunk;
		return true;
	});
	Pour(Wizard, static_cast<uint8>(Brew));
	GloamDeeds::Tell(&Wizard, EGloamDeed::TonicDrunk);
	return true;
}

void FGloamBrews::Pour(AGloamWizard& Wizard, uint8 Brew)
{
	using namespace GloamBrewsLocal;
	const EGloamBrew What = static_cast<EGloamBrew>(Brew);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Wizard);
	const float Better = Hero ? GloamErrands::TonicScale(Hero->Data()) : 1.f;
	float Share = PlainHeal;
	float Seconds = PlainSeconds;
	EGloamElement Light = EGloamElement::Ember;
	switch (What)
	{
	case EGloamBrew::Red:   Share = RedHeal; Seconds = RedSeconds; break;
	case EGloamBrew::Blue:  Share = BlueHeal; Wizard.GainMana(BlueGauge); Light = EGloamElement::Volt; break;
	case EGloamBrew::Still: Wizard.SafeLeft = FMath::Max(Wizard.SafeLeft, StillSeconds); Light = EGloamElement::Force; break;
	case EGloamBrew::Salt:  Salted = &Wizard; Light = EGloamElement::Brine; break;
	default: break;
	}
	Wizard.TonicLeft = Seconds;
	Wizard.TonicPerSecond = Wizard.GetMaxHealth() * Share * Better / Seconds;

	Wizard.TonicPerSecond *= UGloamForgeHand::TonicShare(Wizard.GetCaster());
	const FLinearColor Colour = GloamHarbour::BrewColour(What);
	const FVector At = Wizard.GetActorLocation();
	if (UGloamFx* Fx = UGloamFx::Get(&Wizard))
	{
		Fx->Cue(EGloamCue::Tonic, At, What == EGloamBrew::Red ? 0.85f : 1.15f);
		Fx->Motes(EGloamMote::Bubble, At, FVector::UpVector, 18, 150.f, 0.7f, 1.1f, Colour);
		Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 10, 220.f, 0.8f, 0.8f, Colour);
		if (What == EGloamBrew::Still) { Fx->Ring(At, 150.f, 0.35f, EGloamElement::Force); }
	}
	Wizard.GlowHand(Light, 0.6f);
	if (Wizard.GetCaster() && !Wizard.GetCaster()->CastRecently()) { Wizard.Perform(EGloamAct::Drink, 0.8f, 0.4f); }      // a swing is not cut off
	if (UGloamUi* Ui = UGloamUi::Get(&Wizard)) { Ui->Toast(FText::Format(LOCTEXT("Drunk", "{0} from the garden"), GloamHarbour::BrewName(What)), Colour); }
}

bool FGloamBrews::HasSalt(const UObject* WorldContext)
{
	const AGloamWizard* Who = GloamBrewsLocal::Salted.Get();
	return Who && WorldContext && Who->GetWorld() == WorldContext->GetWorld() && Who->IsUp();
}

float FGloamBrews::TakeSalt(const AActor* Causer)
{
	// Machines and hounds of the hero count too: whatever is on the hero's side.
	const AGloamCreature* By = ::Cast<AGloamCreature>(Causer);
	if (!GloamSides::IsHeroSide(By) || !HasSalt(Causer)) { return 1.f; }
	const AGloamWizard* Who = GloamBrewsLocal::Salted.Get();
	GloamBrewsLocal::Salted.Reset();
	if (UGloamFx* Fx = UGloamFx::Get(Causer)) { Fx->Motes(EGloamMote::Glint, Who->GetActorLocation(), FVector::UpVector, 24, 320.f, 1.f, 1.2f, GloamHarbour::BrewColour(EGloamBrew::Salt)); }
	return GloamBrewsLocal::SaltFactor;
}

#if !UE_BUILD_SHIPPING
namespace GloamBrewsLocal
{
	void PourNow(const TArray<FString>& Args, UWorld* World)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		const int64 Brew = Args.Num() > 0 ? StaticEnum<EGloamBrew>()->GetValueByNameString(Args[0]) : 0;
		if (!Wizard || Brew < 0 || Brew >= static_cast<int64>(EGloamBrew::Count)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Harbour.Pour <Red|Blue|Still|Salt>")); return; }
		FGloamBrews::Pour(*Wizard, static_cast<uint8>(Brew));
	}

	FAutoConsoleCommandWithWorldAndArgs PourCommand(TEXT("Gloam.Harbour.Pour"), TEXT("Gloam.Harbour.Pour <Red|Blue|Still|Salt>: the hero drinks this brew at once, whatever is in the pots."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PourNow));
}
#endif

#undef LOCTEXT_NAMESPACE
