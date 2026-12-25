#include "World/GloamHomeFigure.h"

#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Rules/GloamHome.h"
#include "World/GloamHarbourRafts.h"

#define LOCTEXT_NAMESPACE "GloamHomeFigure"

namespace GloamHomeFigureLocal
{
	constexpr float HalfTall = 90.f;
	constexpr double NameReach = 1000.0;
	constexpr double LookReach = 900.0;
	constexpr double TurnReach = 560.0;
	constexpr double FullReach = 1500.0;                 // beyond it the body moves at a quarter of the pace of the picture
	constexpr float LazyBeat = 1.f / 15.f;
	constexpr float WalkPace = 430.f;
	constexpr double KeepBehind = 170.0;
	constexpr double LostAt = 1900.0;

	// Who looks how in the shared bodies: trim and hands as multipliers of the painted sheets, height of the figure.
	struct FLook { const TCHAR* Id; FLinearColor Trim; FLinearColor Skin; float Height; };
	const FLook Looks[] =
	{
		{ TEXT("Hanne"), FLinearColor(0.130f, 0.221f, 0.260f), FLinearColor(1.040f, 1.063f, 1.111f), 0.97f },
		{ TEXT("Dov"), FLinearColor(0.390f, 0.299f, 0.169f), FLinearColor(0.800f, 0.683f, 0.644f), 1.03f },
		{ TEXT("Ysmay"), FLinearColor(0.468f, 0.325f, 0.130f), FLinearColor(0.880f, 0.810f, 0.778f), 0.92f },
		{ TEXT("Corrin"), FLinearColor(0.130f, 0.130f, 0.143f), FLinearColor(1.100f, 1.063f, 1.089f), 0.92f },
		{ TEXT("Bettany"), FLinearColor(0.273f, 0.247f, 0.286f), FLinearColor(0.720f, 0.651f, 0.622f), 0.96f },
		{ TEXT("Dunns"), FLinearColor(0.169f, 0.247f, 0.312f), FLinearColor(1.040f, 0.984f, 0.978f), 1.04f },
		{ TEXT("Weir"), FLinearColor(0.546f, 0.468f, 0.312f), FLinearColor(1.000f, 0.873f, 0.844f), 1.03f },
		{ TEXT("Ebba"), FLinearColor(0.520f, 0.494f, 0.416f), FLinearColor(1.120f, 1.143f, 1.222f), 1.01f },
		{ TEXT("Nineteen"), FLinearColor(0.312f, 0.046f, 0.039f), FLinearColor(1.000f, 1.000f, 1.000f), 1.05f },
		{ TEXT("Mirelle"), FLinearColor(0.520f, 0.351f, 0.104f), FLinearColor(1.000f, 1.032f, 1.133f), 0.98f },
		{ TEXT("Tam"), FLinearColor(0.442f, 0.091f, 0.058f), FLinearColor(1.160f, 1.143f, 1.156f), 0.80f },
		{ TEXT("Grist"), FLinearColor(0.312f, 0.312f, 0.286f), FLinearColor(0.800f, 0.841f, 0.911f), 1.02f },
		{ TEXT("Bo"), FLinearColor(0.468f, 0.429f, 0.351f), FLinearColor(0.900f, 0.810f, 0.778f), 1.06f },
		{ TEXT("Lune"), FLinearColor(0.520f, 0.507f, 0.468f), FLinearColor(1.140f, 1.254f, 1.444f), 0.98f },
		{ TEXT("Quince"), FLinearColor(0.156f, 0.247f, 0.195f), FLinearColor(1.100f, 1.063f, 1.111f), 0.95f },
		{ TEXT("Pallas"), FLinearColor(0.338f, 0.058f, 0.058f), FLinearColor(0.490f, 0.413f, 0.356f), 1.02f },
		{ TEXT("Sark"), FLinearColor(0.208f, 0.182f, 0.221f), FLinearColor(1.060f, 1.159f, 1.333f), 0.98f },
		{ TEXT("Jory"), FLinearColor(0.416f, 0.078f, 0.046f), FLinearColor(0.680f, 0.587f, 0.511f), 1.01f },
		{ TEXT("Nim"), FLinearColor(0.468f, 0.351f, 0.130f), FLinearColor(1.060f, 1.190f, 1.356f), 0.83f },
		{ TEXT("Osk"), FLinearColor(0.169f, 0.182f, 0.208f), FLinearColor(0.940f, 0.921f, 0.956f), 1.07f },
		{ TEXT("Thessa"), FLinearColor(0.130f, 0.260f, 0.247f), FLinearColor(1.120f, 1.111f, 1.133f), 0.99f },
		{ TEXT("Perrin"), FLinearColor(0.494f, 0.182f, 0.065f), FLinearColor(0.840f, 0.778f, 0.733f), 1.02f },
		{ TEXT("Una"), FLinearColor(0.416f, 0.221f, 0.091f), FLinearColor(0.620f, 0.540f, 0.480f), 0.99f },
		{ TEXT("Passenger"), FLinearColor(0.143f, 0.195f, 0.195f), FLinearColor(0.840f, 1.397f, 1.822f), 1.09f },
	};

	void Attach(UStaticMeshComponent* Part, USkeletalMeshComponent* Body, UGloamAssets* Assets, const FString& Mesh, FName Bone)
	{
		const FName Found = GloamHarbourRafts::Pick(Mesh);
		if (Found.IsNone() || !Assets || !Body->DoesSocketExist(Bone)) { return; }
		Part->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, Bone);
		Assets->Dress(Part, Found);                            // identity: these meshes are made in the space of the bone
		Part->SetVisibility(true);
	}
}

AGloamHomeFigure::AGloamHomeFigure()
{
	PrimaryActorTick.bCanEverTick = true;
	Trunk = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Trunk"));
	Trunk->InitCapsuleSize(34.f, GloamHomeFigureLocal::HalfTall);
	Trunk->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Trunk->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Trunk->SetGenerateOverlapEvents(false);
	Trunk->SetCanEverAffectNavigation(false);
	SetRootComponent(Trunk);
	Figure = CreateDefaultSubobject<UGloamBody>(TEXT("Figure"));
	Figure->SetupAttachment(Trunk);
	StandIn = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StandIn"));
	StandIn->SetupAttachment(Trunk);
	StandIn->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StandIn->SetVisibility(false);
	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(Figure);
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Head->SetVisibility(false);
	Gear = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Gear"));
	Gear->SetupAttachment(Figure);
	Gear->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Gear->SetVisibility(false);
	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Trunk);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetWorldSize(19.f);
	Label->SetTextRenderColor(FColor(226, 190, 128));
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label->SetCastShadow(false);
	Label->SetVisibility(false);
}

AGloamHomeFigure* AGloamHomeFigure::Stand(UWorld* World, const FVector& Floor, float Yaw)
{
	if (!World) { return nullptr; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamHomeFigure* One = World->SpawnActor<AGloamHomeFigure>(AGloamHomeFigure::StaticClass(), FVector(Floor.X, Floor.Y, GloamHomeFigureLocal::HalfTall), FRotator(0.f, Yaw, 0.f), Params);
	if (One) { One->HomeYaw = Yaw; }
	return One;
}

bool AGloamHomeFigure::Wear(FName Mesh, FName Else, float Height)
{
	const EGloamStance Stance = EGloamStance::Unarmed;
	if (Figure->Dress(Mesh, Stance, Height)) { return true; }
	if (Figure->Dress(Else, Stance) || Figure->Dress(TEXT("SK_Wizard"), Stance)) { return false; }
	// Dress of a static part writes its transform against the capsule, whose middle is 90 above the floor.
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(StandIn, TEXT("SM_TraderFolk")); }
	StandIn->AddRelativeLocation(FVector(0.0, 0.0, -GloamHomeFigureLocal::HalfTall));
	StandIn->SetVisibility(true);
	return false;
}

void AGloamHomeFigure::BePerson(FName Id)
{
	const GloamHome::FPerson* Row = GloamHome::Find(Id);
	if (!Row) { return; }
	Who = Id;
	FullName = Row->Name;
	const uint32 Mark = GloamHome::Mark(Id);
	Habit = static_cast<float>(Mark % 97u) / 97.f;
	ActClock = 1.f + Habit * 4.f;
	const GloamHomeFigureLocal::FLook* Look = nullptr;
	for (const GloamHomeFigureLocal::FLook& One : GloamHomeFigureLocal::Looks) { if (Id == FName(One.Id)) { Look = &One; break; } }
	// The shared bodies have no head of their own. The bodies of round four have one, so nothing is put on those.
	if (Wear(FName(*(TEXT("SK_Crew_") + Row->Body.ToString())), Row->StandIn, Look ? Look->Height : 1.f))
	{
		UGloamAssets* Assets = UGloamAssets::Get(this);
		GloamHomeFigureLocal::Attach(Head, Figure, Assets, TEXT("SM_CrewHead_") + Id.ToString(), TEXT("head"));
		GloamHomeFigureLocal::Attach(Gear, Figure, Assets, TEXT("SM_CrewGear_") + Id.ToString(), TEXT("spine_04"));
		if (Look) { Tone(Row->Coat, Look->Trim, Look->Skin); }
	}
	Note(Second);
}

void AGloamHomeFigure::Tone(const FLinearColor& Coat, const FLinearColor& Trim, const FLinearColor& Skin)
{
	static const FName CoatName(TEXT("Coat")), TrimName(TEXT("Trim")), SkinName(TEXT("Skin"));
	const TArray<FName> Slots = Figure->GetMaterialSlotNames();
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		const FLinearColor* Tint = Slots[i] == CoatName ? &Coat : Slots[i] == TrimName ? &Trim : Slots[i] == SkinName ? &Skin : nullptr;
		if (!Tint) { continue; }
		// UGloamBody takes the same instance later for flash and dissolve, so the colour stays.
		if (UMaterialInstanceDynamic* Mid = Figure->CreateDynamicMaterialInstance(i)) { Mid->SetVectorParameterValue(TEXT("Tint"), *Tint); }
	}
}

void AGloamHomeFigure::BeHero(const FString& Name, EGloamHeroClass Class, int32 Level)
{
	Who = NAME_None;
	FullName = FText::FromString(Name);
	Habit = 0.9f;
	Wear(Class < EGloamHeroClass::Count ? GloamRules::Class(Class).BodyMesh : FName(TEXT("SK_Wizard")), TEXT("SK_Harrier"));
	Note(FText::Format(LOCTEXT("Ashore", "level {0}, ashore"), Level));
}

void AGloamHomeFigure::Note(const FText& Words)
{
	Second = Words;
	Label->SetText(Second.IsEmpty() ? FullName : FText::Format(LOCTEXT("Two", "{0}\n{1}"), FullName, Second));
}

void AGloamHomeFigure::Hold(FName MeshName)
{
	if (Figure->IsDressed()) { Figure->Hold(true, MeshName); }
}

void AGloamHomeFigure::SetSolid(bool bOn) { SetActorEnableCollision(bOn); }

void AGloamHomeFigure::Fade(float Seconds)
{
	FadeLeft = FMath::Max(0.1f, Seconds);
	FadeWhole = FadeLeft;
	Label->SetVisibility(false);
	if (Figure->IsDressed()) { Figure->Dissolve(FadeLeft); }
}

void AGloamHomeFigure::Say(const FText& Line, FName Cry)
{
	if (Line.IsEmpty()) { return; }
	const float Seconds = FMath::Clamp(1.2f + 0.035f * Line.ToString().Len(), 1.6f, 6.f);
	TalkLeft = Seconds;
	if (Figure->IsDressed()) { Figure->Act(EGloamAct::Talk, Seconds, 0.5f); }
	// Five voices for all of them, the same one for the same person.
	const EGloamFolk Voice = static_cast<EGloamFolk>(GloamHome::Mark(Cry.IsNone() ? Who : Cry) % static_cast<uint32>(GloamCount<EGloamFolk>()));
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Murmur(Voice, GetActorLocation() + FVector(0.0, 0.0, 60.0)); }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Caption(FullName, Line); }
}

void AGloamHomeFigure::Cheer()
{
	if (Figure->IsDressed()) { Figure->Act(EGloamAct::Cheer, 2.f, 0.4f); }
	ActClock = 3.f;
}

void AGloamHomeFigure::Strike(int32 Which, float Seconds, float Lands)
{
	const float Whole = FMath::Max(0.2f, Seconds);
	if (Figure->IsDressed()) { Figure->Act(Which == 0 ? EGloamAct::SwingA : Which == 1 ? EGloamAct::Thrust : EGloamAct::HeavySwing, Whole, FMath::Clamp(Lands / Whole, 0.05f, 0.95f)); }
}

void AGloamHomeFigure::Tire(float Seconds)
{
	if (Figure->IsDressed()) { Figure->Act(EGloamAct::Stagger, FMath::Max(0.3f, Seconds), 0.5f); }
}

void AGloamHomeFigure::PutAt(const FVector& Floor, float Yaw)
{
	HomeYaw = Yaw;
	SetActorLocationAndRotation(FVector(Floor.X, Floor.Y, GloamHomeFigureLocal::HalfTall), FRotator(0.f, Yaw, 0.f));
}

void AGloamHomeFigure::Follow(bool bOn)
{
	bFollows = bOn;
	Way.Reset();
	if (!bOn) { HomeYaw = static_cast<float>(GetActorRotation().Yaw); }
}

void AGloamHomeFigure::TickFollow(float DeltaTime, const FVector& Hero)
{
	using namespace GloamHomeFigureLocal;
	const FVector Here = GetActorLocation();
	const FVector Goal(Hero.X, Hero.Y, 0.0);
	if (Way.Num() == 0 || FVector::DistSquared2D(Way.Last(), Goal) > FMath::Square(60.0)) { Way.Add(Goal); }
	if (FVector::Dist2D(Here, Hero) > LostAt)
	{
		// A lift, a tube or a long rush: it has found another way round.
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		const FVector To = Mode ? Mode->ClampToFloor(Goal, Goal + FVector(-120.0, -120.0, 0.0)) : Goal;
		SetActorLocation(FVector(To.X, To.Y, HalfTall));
		Way.Reset();
		return;
	}
	if (FVector::Dist2D(Here, Hero) < KeepBehind)
	{
		// Near enough. What was walked in the meantime need not be walked again.
		Way.Reset();
		return;
	}
	float Left = WalkPace * DeltaTime;
	FVector Now(Here.X, Here.Y, 0.0);
	const FVector Before = Now;
	while (Left > 0.f && Way.Num() > 0)
	{
		const double Far = FVector::Dist2D(Now, Way[0]);
		if (Far > Left) { Now += (Way[0] - Now).GetSafeNormal2D() * Left; break; }
		Now = Way[0];
		Left -= static_cast<float>(Far);
		Way.RemoveAt(0);
	}
	const FVector Step = Now - Before;
	SetActorLocation(FVector(Now.X, Now.Y, HalfTall));
	if (Step.SizeSquared2D() > 0.01)
	{
		// The legs are read from the owner's velocity, and this owner has no movement of its own.
		Trunk->ComponentVelocity = Step / FMath::Max(DeltaTime, 0.001f);
		if (Figure->IsDressed()) { Figure->SetAim(Step.GetSafeNormal2D()); }
		const float Yaw = static_cast<float>(Step.Rotation().Yaw);
		const float Off = FMath::FindDeltaAngleDegrees(static_cast<float>(GetActorRotation().Yaw), Yaw);
		SetActorRotation(FRotator(0.f, static_cast<float>(GetActorRotation().Yaw) + FMath::Clamp(Off, -500.f * DeltaTime, 500.f * DeltaTime), 0.f));
	}
}

void AGloamHomeFigure::TickHands(float DeltaTime)
{
	ActClock -= DeltaTime;
	if (ActClock > 0.f || TalkLeft > 0.f || !Figure->IsDressed()) { return; }
	// Everybody has a favourite thing to do with the hands, and does something else one time in three.
	static const EGloamAct Favourites[] = { EGloamAct::Build, EGloamAct::Crank, EGloamAct::Use, EGloamAct::Fidget, EGloamAct::Kneel, EGloamAct::Fidget };
	const int32 Mine = FMath::Min(static_cast<int32>(Habit * UE_ARRAY_COUNT(Favourites)), static_cast<int32>(UE_ARRAY_COUNT(Favourites)) - 1);
	const EGloamAct Pick = FMath::FRand() < 0.67f ? Favourites[Mine] : EGloamAct::Fidget;
	const float Seconds = Pick == EGloamAct::Fidget ? 3.2f : 2.4f;
	Figure->Act(Pick, Seconds, 0.5f);
	ActClock = Seconds + FMath::FRandRange(3.f, 9.f);
}

void AGloamHomeFigure::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	using namespace GloamHomeFigureLocal;
	Trunk->ComponentVelocity = FVector::ZeroVector;
	if (FadeLeft > 0.f)
	{
		FadeLeft -= DeltaTime;
		const float Gone = FMath::Clamp((1.f - FadeLeft / FadeWhole - 0.5f) * 2.f, 0.f, 1.f);      // the same course as UGloamBody::Shade
		for (UStaticMeshComponent* Part : { Head.Get(), Gear.Get() })
		{
			for (int32 i = 0; Part && Part->IsVisible() && i < Part->GetNumMaterials(); ++i)
			{
				if (UMaterialInstanceDynamic* Mid = Part->CreateDynamicMaterialInstance(i)) { Mid->SetScalarParameterValue(TEXT("Dissolve"), Gone); }
			}
		}
		if (FadeLeft <= 0.f) { Destroy(); }
		return;
	}
	TalkLeft = FMath::Max(0.f, TalkLeft - DeltaTime);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const double Far = Hero ? FVector::Dist2D(Hero->GetActorLocation(), GetActorLocation()) : 1.0e6;

	// At the harbour at most fourteen move at full pace: whoever is far off is drawn fewer times.
	const bool bNowFar = Far > FullReach;
	if (bNowFar != bFar)
	{
		bFar = bNowFar;
		Figure->SetComponentTickInterval(bFar ? LazyBeat : 0.f);
	}

	const bool bLook = Far < LookReach && !bFollows;
	if (bLook != bLooking)
	{
		bLooking = bLook;
		if (Figure->IsDressed()) { Figure->LookAt(bLook ? Hero : nullptr); }
	}
	if (bFollows && Hero) { TickFollow(DeltaTime, Hero->GetActorLocation()); }
	else
	{
		const float Goal = bMinded && Hero && Far < TurnReach && Far > 60.0 ? static_cast<float>((Hero->GetActorLocation() - GetActorLocation()).Rotation().Yaw) : HomeYaw;
		const float Now = static_cast<float>(GetActorRotation().Yaw);
		const float Off = FMath::FindDeltaAngleDegrees(Now, Goal);
		if (FMath::Abs(Off) > 3.f) { SetActorRotation(FRotator(0.f, Now + FMath::Clamp(Off, (bMinded ? -150.f : -400.f) * DeltaTime, (bMinded ? 150.f : 400.f) * DeltaTime), 0.f)); }
		if (bMinded) { TickHands(DeltaTime); }
	}

	const bool bShow = Far < NameReach;
	if (Label->IsVisible() != bShow) { Label->SetVisibility(bShow); }
	if (bShow) { Label->SetWorldLocationAndRotation(GetActorLocation() + FVector(0.0, 0.0, Head->IsVisible() ? FMath::Max(118.0, Head->Bounds.Origin.Z + Head->Bounds.BoxExtent.Z + 14.0 - GetActorLocation().Z) : 118.0), FRotator(-GloamConst::CameraPitch, GloamConst::CameraYaw + 180.f, 0.f)); }
}

#undef LOCTEXT_NAMESPACE
