#include "Foes/GloamFoeHand.h"

#include "GloamAssets.h"
#include "GloamBrain.h"
#include "GloamController.h"
#include "GloamFx.h"
#include "GloamPuppet.h"
#include "GloamTraits.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Hero/GloamGuard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/PackageName.h"

#define LOCTEXT_NAMESPACE "GloamFoeHand"

// ---------------------------------------------------------------- Another foe

AGloamBrain* FGloamFoeHand::Brain(const AGloamFoe& Foe) { return Foe.GetBrain(); }
UGloamTraits* FGloamFoeHand::Traits(const AGloamFoe& Foe) { return Foe.TraitPart; }
void FGloamFoeHand::Stagger(AGloamFoe& Foe, float Seconds, bool bForce) { Foe.Stagger(Seconds, bForce); }
void FGloamFoeHand::Hasten(AGloamFoe& Foe, float Share, float Seconds) { Foe.Hasten(Share, Seconds); }
void FGloamFoeHand::Say(AGloamFoe& Foe, EGloamVoice What) { Foe.Say(What); }
void FGloamFoeHand::Act(AGloamFoe& Foe, EGloamAct What, float Seconds, float Strike) { Foe.Act(What, Seconds, Strike); }
void FGloamFoeHand::Hush(AGloamFoe& Foe) { Foe.CallLeft = 0.f; }

void FGloamFoeHand::NextIdle(AGloamFoe& Foe, float Seconds) { Foe.IdleVoice = Seconds; }

void FGloamFoeHand::WakeQuietly(AGloamFoe& Foe, float Quiet)
{
	Foe.SetAsleep(false);
	if (Foe.IsRooted()) { Foe.GetCharacterMovement()->DisableMovement(); }
	Foe.CallLeft = 0.f;
	Foe.PreyRest = 2.f;
	Foe.IdleVoice = Quiet;
}

bool FGloamFoeHand::IsBusy(const AGloamFoe& Foe)
{
	const AGloamBrain* Mind = Foe.GetBrain();
	return Mind && (Mind->IsAttacking() || Mind->GetMind() == EGloamMind::Stagger);
}

// ---------------------------------------------------------------- What holds the hero back

namespace GloamHeroBondsLocal
{
	struct FBonds
	{
		TWeakObjectPtr<const AGloamWizard> Hero;
		TArray<TWeakObjectPtr<AGloamFoe>> Clinging;
		float SlowShare = 0.f;
		double SlowUntil = 0.0;
		double HintAfter = 0.0;
	};
	FBonds Bonds;

	double Now(const AGloamWizard& Hero) { return Hero.GetWorld() ? Hero.GetWorld()->GetTimeSeconds() : 0.0; }

	// Another hero, or the same one on another floor, starts without any.
	FBonds& Of(const AGloamWizard& Hero)
	{
		if (Bonds.Hero.Get() != &Hero)
		{
			Bonds = FBonds();
			Bonds.Hero = &Hero;
		}
		return Bonds;
	}

	int32 Count(FBonds& All)
	{
		for (int32 i = All.Clinging.Num() - 1; i >= 0; --i)
		{
			const AGloamFoe* Who = All.Clinging[i].Get();
			if (!Who || !Who->IsUp()) { All.Clinging.RemoveAtSwap(i); }
		}
		return All.Clinging.Num();
	}
}

float GloamHeroBonds::ShareOf(float Slowness, int32 Clinging)
{
	const float Held = 1.f - ClingShare * FMath::Clamp(Clinging, 0, MostClinging);
	return FMath::Max(Held * (1.f - FMath::Clamp(Slowness, 0.f, 0.9f)), LeastSpeed);
}

float GloamHeroBonds::SpeedShare(const AGloamWizard& Hero)
{
	using namespace GloamHeroBondsLocal;
	if (Bonds.Hero.Get() != &Hero) { return 1.f; }
	const float Slowness = Now(Hero) < Bonds.SlowUntil ? Bonds.SlowShare : 0.f;
	const int32 Many = Bonds.Clinging.Num() > 0 ? Count(Bonds) : 0;
	return Slowness <= 0.f && Many == 0 ? 1.f : ShareOf(Slowness, Many);
}

void GloamHeroBonds::Slow(AGloamWizard& Hero, float Share, float Seconds)
{
	using namespace GloamHeroBondsLocal;
	if (Share <= 0.f || Seconds <= 0.f || !Hero.IsUp()) { return; }
	FBonds& All = Of(Hero);
	const double Time = Now(Hero);
	All.SlowShare = Time < All.SlowUntil ? FMath::Max(All.SlowShare, Share) : Share;
	All.SlowUntil = FMath::Max(All.SlowUntil, Time + Seconds);
}

bool GloamHeroBonds::Cling(AGloamWizard& Hero, AGloamFoe& Who)
{
	using namespace GloamHeroBondsLocal;
	FBonds& All = Of(Hero);
	if (!Hero.IsUp() || Count(All) >= MostClinging) { return false; }
	All.Clinging.AddUnique(&Who);
	const double Time = Now(Hero);
	if (Time >= All.HintAfter)
	{
		// The way out is said, not only shown. Seldom enough that nobody tires of it.
		All.HintAfter = Time + 12.0;
		const FText Button = AGloamController::ButtonLabel(EGloamInput::Dodge, true);
		if (UGloamUi* Ui = UGloamUi::Get(&Hero)) { Ui->Toast(FText::Format(LOCTEXT("Shake", "{0}: dodge to shake it off"), Button), FLinearColor(0.55f, 0.9f, 0.85f)); }
	}
	return true;
}

void GloamHeroBonds::LetGo(const AGloamFoe& Who)
{
	GloamHeroBondsLocal::Bonds.Clinging.RemoveAll([&Who](const TWeakObjectPtr<AGloamFoe>& Each) { return Each.Get() == &Who; });
}

int32 GloamHeroBonds::NumClinging(const AGloamWizard& Hero)
{
	using namespace GloamHeroBondsLocal;
	return Bonds.Hero.Get() == &Hero ? Count(Bonds) : 0;
}

void GloamHeroBonds::DodgeBegan(AGloamWizard& Hero)
{
	using namespace GloamHeroBondsLocal;
	if (Bonds.Hero.Get() != &Hero || Bonds.Clinging.Num() == 0) { return; }
	const TArray<TWeakObjectPtr<AGloamFoe>> All = MoveTemp(Bonds.Clinging);     // they take themselves off the list while they fall
	Bonds.Clinging.Reset();
	for (const TWeakObjectPtr<AGloamFoe>& Each : All)
	{
		// A clinging foe lets go when it is staggered, and that is just what a dodge does to it.
		if (AGloamFoe* Who = Each.Get()) { FGloamFoeHand::Stagger(*Who, 1.2f); }
	}
	if (UGloamFx* Fx = UGloamFx::Get(&Hero))
	{
		Fx->Motes(EGloamMote::Splash, Hero.GetActorLocation(), FVector::UpVector, 12, 320.f, 0.9f, 1.f, FLinearColor(0.45f, 0.6f, 0.6f));
		Fx->Cue(EGloamCue::HookThrow, Hero.GetActorLocation(), 1.3f);
	}
}

// ---------------------------------------------------------------- Bodies

bool GloamFolk4::HasArt(const UObject* WorldContext, FName Mesh)
{
	UGloamAssets* Assets = UGloamAssets::Get(WorldContext);
	if (!Assets || Mesh.IsNone()) { return false; }
	// Asked of the packages first: Find would make a stand-in of what does not exist, and warn of it.
	static TMap<FName, bool> There;
	const bool* Known = There.Find(Mesh);
	if (!Known) { Known = &There.Add(Mesh, FPackageName::DoesPackageExist(TEXT("/Game/Meshes/") + Mesh.ToString())); }
	if (!*Known) { return false; }
	const FGloamMesh Found = Assets->Find(Mesh);        // it remembers the answer
	return Found.Mesh && !Found.bStandIn;
}

UStaticMeshComponent* GloamFolk4::Piece(UGloamPuppet& Puppet, FName Joint, FName Mesh, bool bMirrorY, FName OldMesh, const FTransform& OldAt)
{
	if (OldMesh.IsNone() || HasArt(&Puppet, Mesh)) { return Puppet.AddPart(Joint, Mesh, bMirrorY); }
	return Puppet.AddPiece(Joint, OldMesh, OldAt, bMirrorY);
}

UStaticMeshComponent* GloamFolk4::Loose(AGloamFoe& Foe, FName Mesh, FName OldMesh)
{
	UStaticMeshComponent* Made = NewObject<UStaticMeshComponent>(&Foe);
	Made->SetupAttachment(Foe.GetRootComponent());
	Made->SetUsingAbsoluteLocation(true);
	Made->SetUsingAbsoluteRotation(true);
	Made->SetUsingAbsoluteScale(true);
	Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Made->SetGenerateOverlapEvents(false);
	Made->SetCanEverAffectNavigation(false);
	Made->RegisterComponent();
	Foe.AddInstanceComponent(Made);
	if (UGloamAssets* Assets = UGloamAssets::Get(&Foe)) { Assets->Dress(Made, OldMesh.IsNone() || HasArt(&Foe, Mesh) ? Mesh : OldMesh); }
	Made->SetVisibility(false);
	return Made;
}

FVector GloamFolk4::OnCurve(const FVector& From, const FVector& To, float Share, float Height)
{
	const float Along = FMath::Clamp(Share, 0.f, 1.f);
	return FMath::Lerp(From, To, static_cast<double>(Along)) + FVector(0.0, 0.0, 4.f * Height * Along * (1.f - Along));
}

FName GloamFolk4::Look(const TCHAR* Mesh, TCHAR Letter) { return FName(*FString::Printf(TEXT("%s_%c"), Mesh, Letter)); }

// ---------------------------------------------------------------- Marks with a clock of their own

void FGloamOwnMark::Circle(const AGloamFoe& Foe, const FVector& Middle, float Radius, float Seconds)
{
	Cancel(&Foe);
	At = Middle;
	Left = Seconds;
	if (UGloamFx* Fx = UGloamFx::Get(&Foe)) { Handle = GloamGuard::OwnMark(Foe, Fx->WarnCircle(Middle, Radius, Seconds)); }
}

void FGloamOwnMark::Line(const AGloamFoe& Foe, const FVector& From, const FVector& To, float Width, float Seconds)
{
	Cancel(&Foe);
	At = From;
	Left = Seconds;
	if (UGloamFx* Fx = UGloamFx::Get(&Foe)) { Handle = GloamGuard::OwnMark(Foe, Fx->WarnLine(From, To, Width, Seconds)); }
}

bool FGloamOwnMark::Step(float DeltaTime, const UObject* WorldContext)
{
	if (Left <= 0.f) { return false; }
	Left -= DeltaTime;
	if (Handle)
	{
		if (UGloamFx* Fx = UGloamFx::Get(WorldContext)) { Fx->SyncWarning(Handle, Left); }
	}
	if (Left > 0.f) { return false; }
	Left = 0.f;
	Handle = 0;                                 // it has faded by itself
	return true;
}

void FGloamOwnMark::Cancel(const UObject* WorldContext)
{
	Left = 0.f;
	if (Handle == 0) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(WorldContext)) { Fx->CancelWarning(Handle); }
	Handle = 0;
}

#undef LOCTEXT_NAMESPACE
