#include "World/GloamFallTools.h"

#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Rules/GloamDice.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamHeights.h"

GloamDice::FTurn FGloamExtrasHand::TurnOf(AGloamGameMode& Mode, GloamDice::EWho Who, int32 Which) { return GloamDice::FTurn(Mode.Cup, Mode.LootRng, Mode.EventRng, Who, Which); }

void GloamFallTools::Drain(AGloamWizard& Hero, float Share, EGloamElement Element)
{
	const float Left = Hero.HealthFraction() - Share;
	if (UGloamUi* Ui = UGloamUi::Get(&Hero)) { Ui->Number(Hero.GetActorLocation(), Share * Hero.GetMaxHealth(), false, Element, true); }
	if (UGloamFx* Fx = UGloamFx::Get(&Hero)) { Fx->Cue(EGloamCue::HeroHurt, Hero.GetActorLocation()); }
	if (Left > 0.01f) { FGloamExtrasHand::SetHealth(Hero, Left); return; }
	FGloamHit Hit;
	Hit.Amount = Hero.GetMaxHealth() * 20.f;
	Hit.Element = Element;
	Hit.bStatus = false;
	Hit.Origin = Hero.GetActorLocation();
	Hero.TakeHit(Hit, nullptr);
}

void GloamFallTools::Strike(AGloamCreature& Who, float Share, EGloamElement Element, const FVector& From, float Push, AActor* Causer)
{
	FGloamHit Hit;
	Hit.Amount = Share * Who.GetMaxHealth();
	Hit.Element = Element;
	Hit.bStagger = true;
	Hit.PushSpeed = Push;
	Hit.Origin = From;
	Who.TakeHit(Hit, Causer);
}

void GloamFallTools::PutHero(AGloamGameMode& Mode, AGloamWizard& Hero, const FVector& At)
{
	FVector Spot = At;
	if (!FGloamExtrasHand::Flow(Mode).FindFreeNear(At, 45.f, Spot)) { Spot = At; }
	if (UCharacterMovementComponent* Legs = Hero.GetCharacterMovement()) { Legs->StopMovementImmediately(); }
	Spot = GloamHeights::OnFloor(Spot, Hero.GetSimpleCollisionHalfHeight() + 3.0);
	Hero.SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
}

GloamFallTools::FForce& GloamFallTools::Forced()
{
	static FForce Now;
	return Now;
}
