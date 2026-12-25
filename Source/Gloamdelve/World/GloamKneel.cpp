#include "World/GloamKneel.h"

#include "Foes/GloamCompanyKeeper.h"
#include "World/GloamHireKeeper.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Foes/GloamBrain.h"
#include "Foes/GloamFoeHand.h"
#include "Rules/GloamChoices.h"
#include "Rules/GloamStories.h"
#include "Ui/GloamTalkPage.h"
#include "World/GloamChoicesHand.h"
#include "World/GloamCrossings.h"
#include "World/GloamGuest.h"
#include "World/GloamUsable.h"

#define LOCTEXT_NAMESPACE "GloamKneel"

namespace GloamKneelLocal
{
	using GloamStoryCore::EKneel;

	// He who is hammering his buttons needs a moment to see what has happened: until then the blows do not decide anything.
	constexpr float Grace = 1.1f;
	constexpr int32 GradeForMore = 5;            // of Bargaining: whoever kneels tells what he knows and gives what he carries
	constexpr float GraceHealth = 0.7f;
	constexpr float LeavesAfter = 1500.f;           // the hero has walked on
	constexpr int32 LastOnes = 2;

	struct FRow { EGloamFoeKind Kind; const TCHAR* Body; const char* Power; };
	const FRow Rows[] = {
		{ EGloamFoeKind::ShieldBailiff, TEXT("SK_Bailiff"), "Office" },
		{ EGloamFoeKind::TideCantor,    TEXT("SK_Cantor"),  "Choir" },
		{ EGloamFoeKind::DrownedDiver,  TEXT("SK_Diver"),   "Choir" },
		{ EGloamFoeKind::WickPriest,    TEXT("SK_Priest"),  "Choir" },
		{ EGloamFoeKind::BombRunner,    TEXT("SK_Runner"),  "Hands" },
	};
	const FRow* RowOf(EGloamFoeKind Kind)
	{
		for (const FRow& One : Rows) { if (One.Kind == Kind) { return &One; } }
		return nullptr;
	}

	const FLinearColor Lamp(1.f, 0.76f, 0.42f);
}

UGloamKneel* UGloamKneel::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamKneel>() : nullptr;
}

bool UGloamKneel::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }
TStatId UGloamKneel::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamKneel, STATGROUP_Tickables); }
bool UGloamKneel::HasKnees(EGloamFoeKind Kind) { return GloamKneelLocal::RowOf(Kind) != nullptr; }

void UGloamKneel::LetPromptGo()
{
	if (AGloamUsable* Thing = Use.Get()) { Thing->SetReady(false); Thing->SetLight(FLinearColor::White, 0.f); }
	Use = nullptr;
}

void UGloamKneel::Arrived()
{
	if (AGloamFoe* Foe = Who.Get()) { Foe->OnHurt.Remove(Blow); }
	Led.Reset();
	Who = nullptr;
	Use = nullptr;
	Offered.clear();
	Answer = INDEX_NONE;
	bStruck = bShown = false;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	// On the daily floor everybody is alone with the same foes, and nobody asks for mercy.
	bDone = !Hero || !Game || Game->IsLent() || Hero->Data().Choices.Here.bKnelt;
}

void UGloamKneel::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Beat += DeltaTime;
	const bool bHolds = Who.IsValid();
	if (Beat < (bHolds ? 0.1f : 0.25f)) { return; }
	const float Seconds = FMath::Min(Beat, 0.5f);
	Beat = 0.f;
	if (bDone && !bHolds) { return; }
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const UGloamUi* Screens = UGloamUi::Get(this);
	if (!Mode || !Mode->IsFloorReady() || Mode->IsAtMooring() || (Screens && Screens->IsPlayBlocked())) { return; }
	if (bHolds) { Hold(*Mode, Seconds); }
	else { Look(*Mode); }
}

void UGloamKneel::Look(AGloamGameMode& Mode)
{
	using namespace GloamKneelLocal;
	struct FCount { int32 Up = 0; bool bLeader = false; AGloamFoe* Weak = nullptr; };
	TMap<int32, FCount> Groups;
	for (const TWeakObjectPtr<AGloamFoe>& One : Mode.GetFoes())
	{
		AGloamFoe* Foe = One.Get();
		if (!Foe || !Foe->IsUp() || Foe->GetSpawn().Pack <= 0) { continue; }
		FCount& Here = Groups.FindOrAdd(Foe->GetSpawn().Pack);
		++Here.Up;
		if (Foe->GetSpawn().bLeader) { Here.bLeader = true; Led.Add(Foe->GetSpawn().Pack); }
		if (Foe->IsAwake() && !Foe->IsElite() && !Foe->IsBoss() && !Foe->IsBuried() && Foe->HealthFraction() < GloamStoryCore::KneelBelow && HasKnees(Foe->GetKind())) { Here.Weak = Foe; }
	}
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Wizard || !Wizard->IsUp()) { return; }
	for (const TPair<int32, FCount>& One : Groups)
	{
		if (!One.Value.Weak || One.Value.bLeader || One.Value.Up > LastOnes || !Led.Contains(One.Key)) { continue; }
		if (FVector::DistSquared2D(One.Value.Weak->GetActorLocation(), Wizard->GetActorLocation()) > FMath::Square(1300.0)) { continue; }
		if (!GloamStoryCore::MayKneel(static_cast<uint32>(Mode.GetFloorInfo().Seed), One.Key)) { continue; }
		Kneel(Mode, *One.Value.Weak);
		return;
	}
}

bool UGloamKneel::Force()
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Mode || !Wizard || Who.IsValid()) { return false; }
	AGloamFoe* Best = nullptr;
	double BestFar = 0.0;
	for (const TWeakObjectPtr<AGloamFoe>& One : Mode->GetFoes())
	{
		AGloamFoe* Foe = One.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBoss() || !HasKnees(Foe->GetKind())) { continue; }
		const double Far = FVector::DistSquared2D(Foe->GetActorLocation(), Wizard->GetActorLocation());
		if (!Best || Far < BestFar) { Best = Foe; BestFar = Far; }
	}
	if (!Best) { return false; }
	Kneel(*Mode, *Best);
	return true;
}

void UGloamKneel::Kneel(AGloamGameMode& Mode, AGloamFoe& Foe)
{
	using namespace GloamKneelLocal;
	Who = &Foe;
	bDone = true;
	bStruck = bShown = false;
	Answer = INDEX_NONE;
	Left = GloamStoryCore::KneelSeconds;
	Since = 0.f;
	HadHealth = Foe.GetHealth();
	Seed = GloamStoryCore::Mix(static_cast<uint32>(Mode.GetFloorInfo().Seed), 0xC4u, static_cast<uint32>(Foe.GetSpawn().Pack));
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this)) { Hero->Change([](FGloamHeroSave& Data) { Data.Choices.Here.bKnelt = true; return true; }); }

	FGloamChoicesHand::Quiet(Mode, Foe);
	FGloamChoicesHand::Spare(Foe, GraceHealth);
	if (AGloamBrain* Brain = FGloamFoeHand::Brain(Foe)) { Brain->Stun(1.f); }
	FGloamFoeHand::Hush(Foe);
	FGloamFoeHand::NextIdle(Foe, 60.f);
	FGloamFoeHand::Act(Foe, EGloamAct::Kneel, GloamStoryCore::KneelSeconds + 30.f, 0.5f);
	Blow = Foe.OnHurt.AddUObject(this, &UGloamKneel::Struck);

	if (AGloamUsable* Thing = FGloamChoicesHand::Listener(Mode, FVector(Foe.GetActorLocation().X, Foe.GetActorLocation().Y, 0.0)))
	{
		Thing->SetVerb(LOCTEXT("Verb", "Hear them out"));
		Thing->SetLight(Lamp, 30.f, 600.f);
		Thing->OnUsed.BindUObject(this, &UGloamKneel::Used);
		Use = Thing;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(Foe.GetActorLocation(), 190.f, 0.7f, EGloamElement::Brine); Fx->Cue(EGloamCue::WeaponDown, Foe.GetActorLocation()); }
	if (UGloamUi* Screens = UGloamUi::Get(this)) { Screens->Caption(Foe.GetFoeName(), LOCTEXT("Mercy", "drops the weapon and kneels."), true); }
}

void UGloamKneel::Hold(AGloamGameMode& Mode, float Seconds)
{
	using namespace GloamKneelLocal;
	AGloamFoe& Foe = *Who.Get();
	if (!Foe.IsUp()) { Foe.OnHurt.Remove(Blow); LetPromptGo(); Who = nullptr; return; }
	Since += Seconds;
	if (AGloamBrain* Brain = FGloamFoeHand::Brain(Foe)) { Brain->Stun(1.f); }
	if (Answer != INDEX_NONE) { Done(Mode); return; }
	if (!bShown && Since >= Grace)
	{
		bShown = true;
		bStruck = false;
		FGloamChoicesHand::SetHealth(Foe, FMath::Min(HadHealth, Foe.GetHealth()));
	}
	if (bStruck)
	{
		Foe.OnHurt.Remove(Blow);
		LetPromptGo();
		Who = nullptr;
		FGloamHit Hit;
		Hit.Amount = Foe.GetMaxHealth() * 20.f;
		Hit.Origin = Foe.GetActorLocation() - Foe.GetActorForwardVector() * 60.0;      // past his shield
		Hit.bStatus = false;
		Foe.TakeHit(Hit, AGloamWizard::Find(this));
		return;
	}
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const bool bFar = !Wizard || FVector::DistSquared2D(Wizard->GetActorLocation(), Foe.GetActorLocation()) > FMath::Square(static_cast<double>(LeavesAfter));
	// The eight seconds are for deciding. As long as somebody else is still fighting he has other things to do.
	if (bFar || GloamTalk::IsCalm(this, &Foe)) { Left -= Seconds; }
	if (Left <= 0.f) { Runs(Mode); }
}

void UGloamKneel::Struck(AGloamCreature* Creature, float Amount, const FGloamHit& Hit)
{
	// bStatus is false for the ticks of a burn that he had before; those decide nothing.
	if (Creature == Who.Get() && bShown && Hit.bStatus) { bStruck = true; }
}

// ---------------------------------------------------------------- Mercy

void UGloamKneel::Used(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	using namespace GloamKneelLocal;
	AGloamFoe* Foe = Who.Get();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const FRow* Row = Foe ? RowOf(Foe->GetKind()) : nullptr;
	if (!Row || !Hero || Answer != INDEX_NONE) { return; }
	if (!GloamTalk::IsCalm(this, Foe))
	{
		if (UGloamUi* Screens = UGloamUi::Get(this)) { Screens->Toast(LOCTEXT("NotYet", "Not while the others are still fighting"), FLinearColor(1.f, 0.25f, 0.20f)); }
		return;
	}
	const std::string Kind = GloamStories::Std(StaticEnum<EGloamFoeKind>()->GetNameStringByValue(static_cast<int64>(Foe->GetKind())));
	const GloamStoryCore::FStory Story = GloamStoryCore::KneelTalk(GloamStories::Book(), Kind, Seed, GloamStories::MayHire(Hero->Data(), Row->Power));

	FGloamTalk Talk;
	Talk.Title = TEXT("On their knees");
	Talk.Speaker = Foe->GetFoeName().ToString();
	Talk.Picture = FName(*(TEXT("T_Talk_") + FString(Row->Body).RightChop(3)));
	for (const std::string& Line : Story.Says) { Talk.Lines.Add(GloamStories::Text(Line)); }
	Offered.clear();
	const bool bMore = GloamStories::TradeOf(Hero->Data(), TEXT("Bargaining")) >= GradeForMore;
	for (const GloamStoryCore::FAnswer& One : Story.Answers)
	{
		for (int32 Which = 0; Which < static_cast<int32>(EKneel::Count); ++Which)
		{
			if (One.Id != GloamStoryCore::WordOf(static_cast<EKneel>(Which))) { continue; }
			const TCHAR* const More = !bMore ? TEXT("") : Which == static_cast<int32>(EKneel::Ask) ? TEXT(". You ask for an item as well")
				: Which == static_cast<int32>(EKneel::Take) ? TEXT(". You ask what they know as well") : TEXT("");
			const bool bWork = Which == static_cast<int32>(EKneel::Come);
			Talk.Answers.Add({ GloamStories::Text(One.Text), bWork ? UGloamHireKeeper::PriceLine(this) : FString(), GloamStories::Text(One.Hint) + More, bWork ? UGloamHireKeeper::WhyNot(this) : FString() });
			Offered.push_back(static_cast<EKneel>(Which));
		}
	}
	Talk.Leave = TEXT("Not yet");
	Talk.bEvenInAFight = true;
	Talk.Chosen = [this, Story](int32 Which) -> FString
	{
		if (Which < 0 || Which >= static_cast<int32>(Offered.size()) || !Who.IsValid()) { return FString(); }
		const FString Said = Decided(Offered[Which]);
		return Said.IsEmpty() ? GloamStories::Text(Story.Answers[Which].Reply) : Said;
	};
	Talk.After = [this](int32) { Left = FMath::Max(Left, 3.f); };        // he has asked: they wait a little longer
	GloamTalk::Open(this, MoveTemp(Talk));
}

FString UGloamKneel::Decided(GloamStoryCore::EKneel What)
{
	using namespace GloamKneelLocal;
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FRow* Row = Who.IsValid() ? RowOf(Who->GetKind()) : nullptr;
	if (!Hero || !Mode || !Row) { return FString(); }
	const int32 Floor = Mode->GetFloorInfo().Floor;
	const uint32 Dice = Seed;
	Hero->Change([What, Row, Dice, Floor](FGloamHeroSave& Data)
	{
		if (What == EKneel::LetGo) { GloamStories::MovePower(Data, Row->Power, GloamStoryCore::PowerLetGo); ++Data.Choices.Spared; }
		if (What == EKneel::Take) { GloamStories::MovePower(Data, Row->Power, GloamStoryCore::PowerTake); }
		if (const std::string Echo = GloamStoryCore::KneelEcho(What, Dice); !Echo.empty()) { GloamChoices::Plant(Data, GloamStories::Name(Echo), TEXT("Kneel"), Floor); }
		return true;
	});
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
	Answer = static_cast<int32>(What);
	UGloamCompanyKeeper::Notice(this, What == EKneel::LetGo ? TEXT("Answer.Kind") : What == EKneel::Take ? TEXT("Answer.Took") : TEXT("Answer"));
	return FString();
}

void UGloamKneel::Done(AGloamGameMode& Mode)
{
	using namespace GloamKneelLocal;
	const EKneel What = static_cast<EKneel>(Answer);
	const AGloamFoe* Foe = Who.Get();
	const FVector At(Foe->GetActorLocation().X, Foe->GetActorLocation().Y, 0.0);
	UGloamCrossings* Choices = UGloamCrossings::Get(this);
	const UGloamHero* Asker = UGloamGameInstance::HeroOf(this);
	const bool bMore = Asker && GloamStories::TradeOf(Asker->Data(), TEXT("Bargaining")) >= GradeForMore;
	const auto Tells = [&]()
	{
		if (!Choices) { return; }
		if (GloamStoryCore::AskTellsSecret(Seed)) { Choices->ShowNearestSecret(At); }
		else
		{
			GloamStoryCore::FDo Trap;
			Trap.Verb = GloamStoryCore::EDo::Ambush;
			Trap.Name = "people";
			Trap.Amount = 3;
			Choices->AmbushLater(Trap, true);
			Choices->Tell(TEXT("The others lie in wait. The place is on your map"), Lamp);
		}
	};
	const auto Gives = [&]() { FGloamChoicesHand::DropFrom(Mode, At, 1, EGloamRarity::Plain); };
	switch (What)
	{
	case EKneel::Ask:  Tells(); if (bMore) { Gives(); } break;
	case EKneel::Take: Gives(); if (bMore) { Tells(); } break;
	case EKneel::Come:
	{
		const TFunction<bool(const UObject*, EGloamFoeKind, const FVector&)>& Take = GloamStories::Hire().Take;
		if (Take && Take(this, Foe->GetKind(), At))
		{
			// He is on this side now; the one who fought is gone without having fallen.
			LetPromptGo();
			AGloamFoe* Before = Who.Get();
			Who = nullptr;
			Before->OnHurt.Remove(Blow);
			Before->Destroy();
			return;
		}
		break;
	}
	default: break;
	}
	Runs(Mode);
}

void UGloamKneel::Runs(AGloamGameMode& Mode)
{
	using namespace GloamKneelLocal;
	AGloamFoe* Foe = Who.Get();
	Who = nullptr;
	LetPromptGo();
	if (!Foe) { return; }
	Foe->OnHurt.Remove(Blow);
	const FRow* Row = RowOf(Foe->GetKind());
	const FVector At(Foe->GetActorLocation().X, Foe->GetActorLocation().Y, 0.0);
	const FRotator Facing = Foe->GetActorRotation();
	// A foe that is destroyed has not fallen: no reward, no body, no deed.
	Foe->SetActorEnableCollision(false);
	Foe->Destroy();
	if (!Row) { return; }
	if (AGloamGuest* Guest = FGloamChoicesHand::Stand(Mode, FName(Row->Body), std::string(), At, false))
	{
		Guest->SetActorRotation(Facing);
		Guest->Leave();
	}
}

#undef LOCTEXT_NAMESPACE
