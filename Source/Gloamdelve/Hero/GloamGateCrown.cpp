#include "Hero/GloamGateCrown.h"

#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamWizard.h"
#include "Rules/GloamHarbour.h"

UGloamGateCrown::UGloamGateCrown()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetCastShadow(false);
	SetVisibility(false);
}

void UGloamGateCrown::Bind(AGloamWizard& Wearer)
{
	UGloamHarbour* Home = UGloamHarbour::Get(&Wearer);
	if (!Home) { return; }
	UGloamGateCrown* Crown = NewObject<UGloamGateCrown>(&Wearer);
	Crown->SetMobility(EComponentMobility::Movable);
	Crown->SetupAttachment(Wearer.GetRootComponent());
	Crown->RegisterComponent();
	Crown->Harbour = Home;
	Crown->Listener = Home->OnChanged.AddUObject(Crown, &UGloamGateCrown::Changed);
	Crown->Changed();
}

void UGloamGateCrown::Changed()
{
	if (!Harbour.IsValid()) { return; }
	const FGloamHarbourSave& Now = Harbour->Data();
	const bool bWear = !Now.bHideGateCrown && GloamHarbour::HasGateCrown(Now);
	if (bWorn == bWear) { return; }
	if (bWear)
	{
		if (!GetStaticMesh())
		{
			UGloamAssets* Assets = UGloamAssets::Get(this);
			if (!Assets) { return; }
			Assets->Dress(this, TEXT("SM_GK_AuroraSky"));
			SetRelativeScale3D(GetRelativeScale3D() * 0.36);
		}
		Pose(0.f);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Star, GetComponentLocation(), FVector::UpVector, 10, 93.f, 0.73f, 0.9f);
		}
	}
	bWorn = bWear;
	SetVisibility(bWorn);
	SetComponentTickEnabled(bWorn);
}

void UGloamGateCrown::Pose(float Seconds)
{
	const float Drift = FMath::Sin(Seconds * 2.f);
	SetRelativeLocationAndRotation(FVector(0., 0., 129. + 5. * Drift),
		FRotator(9.f * Drift, 36.f * Seconds, 6.f * FMath::Cos(Seconds * 2.f)));
}

void UGloamGateCrown::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	const AGloamWizard* Hero = Cast<AGloamWizard>(GetOwner());
	if (!bWorn || !Hero || !Hero->IsUp()) { SetVisibility(false); return; }
	if (!IsVisible()) { SetVisibility(true); }
	Phase += DeltaTime;
	Pose(Phase);
}

void UGloamGateCrown::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamHarbour* Home = Harbour.Get()) { Home->OnChanged.Remove(Listener); }
	Super::EndPlay(Reason);
}
