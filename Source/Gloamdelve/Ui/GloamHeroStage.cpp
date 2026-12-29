#include "Ui/GloamHeroStage.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "GloamBody.h"
#include "Gloamdelve.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamVisibleGear.h"
#include "Rules/GloamHdProps.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/AutomationTest.h"

namespace GloamHeroLens
{
	// Finish easing before the .24 s pre-cast pause expires. At rest and
	// on most abilities the hero retains the close view of their own kit.
	constexpr float Transition = .22f;

	FVector2f Offset(EGloamSpell Skill)
	{
		switch (Skill)
		{
#include "Ui/GloamSkillLens.inl"
		default: return FVector2f::ZeroVector;
		}
	}

	FVector2f View(const FVector2f& From, EGloamSpell Skill, float Age)
	{
		const FVector2f Goal = Offset(Skill);
		return Age >= Transition ? Goal : From + (Goal - From) * FMath::SmoothStep(0.f, Transition, Age);
	}
}

AGloamHeroStage::AGloamHeroStage()
{
	PrimaryActorTick.bCanEverTick=false;
	USceneComponent* Root=CreateDefaultSubobject<USceneComponent>(TEXT("Studio"));
	SetRootComponent(Root);
	Eye=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Lens"));
	Eye->SetupAttachment(Root);
	Eye->FOVAngle=28.f;
	Eye->bCaptureEveryFrame=false;
	Eye->bCaptureOnMovement=false;
	Eye->bAlwaysPersistRenderingState=true;
	Eye->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
	Eye->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Eye->ShowFlags.SetLumenGlobalIllumination(false);
	Eye->ShowFlags.SetLumenReflections(false);
	Eye->ShowFlags.SetFog(false);
	Eye->ShowFlags.SetVolumetricFog(false);
	Eye->ShowFlags.SetAtmosphere(false);
	Eye->ShowFlags.SetMotionBlur(false);
	Eye->ShowFlags.SetDecals(false);
	Eye->ShowFlags.SetBloom(false);
	Eye->PostProcessSettings.bOverride_AutoExposureMinBrightness=true;
	Eye->PostProcessSettings.bOverride_AutoExposureMaxBrightness=true;
	Eye->PostProcessSettings.AutoExposureMinBrightness=.5f;
	Eye->PostProcessSettings.AutoExposureMaxBrightness=.5f;
	const auto Lamp=[Root](UPointLightComponent* Light,FVector At,FLinearColor Colour,float Power)
	{
		Light->SetupAttachment(Root);
		Light->SetRelativeLocation(At);
		Light->SetLightColor(Colour);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(Power);
		Light->SetAttenuationRadius(790.f);
		Light->SetCastShadows(false);
	};
	KeyLamp=CreateDefaultSubobject<UPointLightComponent>(TEXT("Softbox"));
	Edge=CreateDefaultSubobject<UPointLightComponent>(TEXT("Rim"));
	Bounce=CreateDefaultSubobject<UPointLightComponent>(TEXT("Fill"));
	Flash=CreateDefaultSubobject<UPointLightComponent>(TEXT("Element"));
	Lamp(KeyLamp,FVector(195,-152,256),FLinearColor(1.f,.82f,.64f),39.f);
	Lamp(Edge,FVector(-140,128,224),FLinearColor(.29f,.62f,1.f),36.f);
	Lamp(Bounce,FVector(160,125,102),FLinearColor(.64f,.77f,1.f),10.f);
	Lamp(Flash,FVector(35,-50,131),FLinearColor::White,0.f);
	Body=CreateDefaultSubobject<UGloamBody>(TEXT("Hero"));
	Body->SetupAttachment(Root);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetGenerateOverlapEvents(false);
	Body->SetCanEverAffectNavigation(false);
	Body->SetTickableWhenPaused(true);
	Body->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Plinth=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Plinth->SetupAttachment(Root);
	Plinth->SetRelativeScale3D(FVector(.41,.41,.53));
	Plinth->SetRelativeLocation(FVector(0,0,-6.8));
	Plinth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Plinth->SetGenerateOverlapEvents(false);
	Plinth->SetCanEverAffectNavigation(false);

	// The backplate rides the camera. It is always behind the most extended
	// weapon, even at the widest field setting, without lighting the world.
	Backdrop=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Astrolabe"));
	Backdrop->SetupAttachment(Eye);
	Backdrop->SetRelativeLocationAndRotation(FVector(1600,0,0),FRotator(90,0,0));
	Backdrop->SetRelativeScale3D(FVector(8.04));
	Backdrop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Backdrop->SetGenerateOverlapEvents(false);
	Backdrop->SetCanEverAffectNavigation(false);
	Backdrop->SetCastShadow(false);
}

AGloamHeroStage* AGloamHeroStage::Open(UWorld* World)
{
	if (!World || !FApp::CanEverRender()) { return nullptr; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags|=RF_Transient;
	auto* Stage=World->SpawnActor<AGloamHeroStage>(StaticClass(),FVector(-4800,0,-9700),FRotator::ZeroRotator,Params);
	if (!Stage) { return nullptr; }
	Stage->Target=NewObject<UTextureRenderTarget2D>(Stage);
	Stage->Target->ClearColor=FLinearColor(.006f,.009f,.012f,1.f);
	Stage->Target->InitCustomFormat(Size,Size,PF_FloatR11G11B10,true);
	Stage->Target->UpdateResourceImmediate(true);
	Stage->Eye->TextureTarget=Stage->Target;
	Stage->Eye->ShowOnlyActors.Add(Stage);
	if (UMaterialInterface* Brass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_StudioTide.M_StudioTide")))
	{
		Stage->Sky=UMaterialInstanceDynamic::Create(Brass,Stage);
		Stage->Backdrop->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
		Stage->Backdrop->SetMaterial(0,Stage->Sky);
	}
	Stage->Plinth->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Meshes/SM_ArrivalPlate_HD.SM_ArrivalPlate_HD")));
	Stage->Zoom(0.f);
	return Stage;
}

bool AGloamHeroStage::Show(EGloamHeroClass Who,const UGloamHero* Equipped)
{
	if (Who>=EGloamHeroClass::Count) { return false; }
	if (Who!=Shown)
	{
		EGloamStance Stance;
		FName Name;
		AGloamWizard::FigureOf(Who,Name,Stance);
		bReady=false;
		Body->StopAct(0.f);
		if (!Body->Dress(Name,Stance)) { Shown=EGloamHeroClass::Count; return false; }

		Shown=Who;
		Current=EGloamSpell::None;
		Body->SetGlow(FLinearColor::White,0.f);
		if (Sky) { Sky->SetVectorParameterValue(TEXT("Dye"),GloamRules::Class(Who).GaugeColour); }
		Edge->SetLightColor(FMath::Lerp(FLinearColor(.33f,.64f,1.f),GloamRules::Class(Who).GaugeColour,.55f));
		Frame=0.f;
		// Keep a chosen view between skills, then reframe on a different hero.
		Yaw=-22.f;
		Scale=1.f;
		Framing=FVector2f::ZeroVector;
		FramingStart=Framing;
		FramingAge=GloamHeroLens::Transition;
		Turn(0.f);
		Zoom(0.f);
	}
	if (Equipped && Equipped->HeroClass()==Who)
	{
		for (auto Slot:{EGloamSlot::Weapon,EGloamSlot::Offhand})
		{
			const auto& Item=Equipped->Worn(Slot);
			const auto* Base=Item.IsValid()?GloamRules::FindBase(Item.Base):nullptr;
			Body->Hold(Slot==EGloamSlot::Weapon,Base?GloamHdProps::Held(*Base,Item):FName(),Item.Rarity);
		}
		UGloamVisibleGear::Wear(Body,Equipped);
	}
	else
	{
		FGloamItem Item;
		Item.Base=GloamRules::Class(Who).StartWeapon;
		Item.Rarity=EGloamRarity::Plain;
		Item.ItemLevel=1;
		if (const auto* Base=GloamRules::FindBase(Item.Base)) { Body->Hold(true,GloamHdProps::Held(*Base,Item)); }
		Body->Hold(false,NAME_None);
	}
	PrestreamTextures(4.f,true);
	NextStream=2.f;
	return true;
}

void AGloamHeroStage::Turn(float Degrees)
{
	Yaw=FRotator::NormalizeAxis(Yaw+Degrees);
	Body->SetRelativeRotation(FRotator(0,Yaw-90.f,0));
}
void AGloamHeroStage::Zoom(float Rate)
{
	Scale=FMath::Clamp(Scale+Rate,.85f,1.55f);
	// The default lens holds the entire equipped attack, including long
	// weapons held overhead. Stick zoom remains a relative adjustment.
	float Distance=580.f;
	float Height=101.f;
	switch (Shown)
	{
#include "Ui/GloamStageLens.inl"
	default: break;
	}
	// The analog stick remains a relative zoom. A spell change may need
	// extra headroom, but must never override the player's chosen scale.
	Distance+=Framing.X;
	Height+=Framing.Y;
	const FVector Aim(0,0,Height+42.f*(Scale-1.f));
	const FVector Lens=Aim+FVector(Distance/Scale,0.f,74.f);
	Eye->SetRelativeLocationAndRotation(Lens,(Aim-Lens).Rotation());
}


void AGloamHeroStage::Step(float Dt,int32 Skill,bool bPerform,float Rotation)
{
	if (Shown>=EGloamHeroClass::Count || !Body->IsDressed()) { return; }
	Dt=GloamShowcase::FrameSeconds(Dt);
	// Keep only the model on screen at full texture resolution. This request
	// expires on its own after leaving the view or changing heroes.
	NextStream-=Dt;
	if (NextStream<=0.f) { PrestreamTextures(4.f,true); NextStream=2.f; }
	const EGloamSpell Selected=bPerform && Skill>=0 && Skill<GloamConst::ClassSpellCount
		? GloamRules::Class(Shown).Spells[Skill] : EGloamSpell::None;
	if (Selected!=Current)
	{
		Body->StopAct(.10f);
		Current=Selected;
		Length=0.f;
		Next=.24f;
		Since=0.f;
		// Repeated trigger taps begin from the current interpolated pose.
		FramingStart=Framing;
		FramingAge=0.f;
	}
	if (FramingAge<GloamHeroLens::Transition)
	{
		FramingAge+=Dt;
		const FVector2f Desired=GloamHeroLens::View(FramingStart,Current,FramingAge);
		if (Desired!=Framing) { Framing=Desired; Zoom(0.f); }
	}
#if !UE_BUILD_SHIPPING
	if (Selected==EGloamSpell::None) { bCheckMotion=false; }
#endif
	if (FMath::Abs(Rotation)>.17f) { Turn(-Rotation*146.f*Dt); }
	Since+=Dt;
	Next-=Dt;
	if (Current!=EGloamSpell::None && Next<=0.f)
	{
		const auto Cue=GloamShowcase::Motion(Current);
		// A slower version of the combat pose makes the release easy to inspect.
		Length=FMath::Clamp(Cue.Length*1.46f,.74f,1.95f);
		HitAt=Length*Cue.Release;
		Body->Act(Cue.Act,Length,Cue.Release);
		Since=0.f;
		Next=Length+1.36f;
		Flash->SetLightColor(GloamElementColour(GloamRules::Spell(Current).Element));
#if !UE_BUILD_SHIPPING
		if (FParse::Param(FCommandLine::Get(),TEXT("GloamTracePreview")))
		{
			UE_LOG(LogGloam,Display,TEXT("STUDIO hero %s skill %s act %s yaw %.1f zoom %.2f"),
				*StaticEnum<EGloamHeroClass>()->GetNameStringByValue(GloamIndex(Shown)),
				*StaticEnum<EGloamSpell>()->GetNameStringByValue(GloamIndex(Current)),
				*StaticEnum<EGloamAct>()->GetNameStringByValue(GloamIndex(Cue.Act)),Yaw,Scale);
			if (!Framing.IsZero())
			{
				UE_LOG(LogGloam,Display,TEXT("STUDIO FRAMING skill %s distance %.1f height %.1f"),
					*StaticEnum<EGloamSpell>()->GetNameStringByValue(GloamIndex(Current)),Framing.X,Framing.Y);
			}
			HandStart[0]=Body->GetSocketTransform(TEXT("hand_l"),RTS_Component).GetLocation();
			HandStart[1]=Body->GetSocketTransform(TEXT("hand_r"),RTS_Component).GetLocation();
			Travel=0.;
			bCheckMotion=true;
		}
#endif
	}
#if !UE_BUILD_SHIPPING
	if (bCheckMotion && Length>0.f)
	{
		for (int32 Arm=0;Arm<2;++Arm)
		{
			const FName Socket(Arm?TEXT("hand_r"):TEXT("hand_l"));
			Travel=FMath::Max(Travel,FVector::Dist(HandStart[Arm],Body->GetSocketTransform(Socket,RTS_Component).GetLocation()));
		}
		if (Since>=.33f)
		{
			UE_LOG(LogGloam,Display,TEXT("STUDIO MOTION hero %s skill %s handTravel %.2f"),
				*StaticEnum<EGloamHeroClass>()->GetNameStringByValue(GloamIndex(Shown)),
				*StaticEnum<EGloamSpell>()->GetNameStringByValue(GloamIndex(Current)),Travel);
			bCheckMotion=false;
		}
	}
#endif
	const float Strength=Length>0.f ? FMath::Square(FMath::Max(0.f,1.f-FMath::Abs(Since-HitAt)/.35f)) : 0.f;
	if (Strength>0.f)
	{
		const FVector At=Body->HandPoint(true)?Body->HandPoint(true)->GetComponentLocation():GetActorLocation()+FVector(0,0,145);
		Flash->SetWorldLocation(At+FVector(23,0,15));
	}
	Flash->SetIntensity(Strength*3.4f);
	Frame-=Dt;
	Moment+=Dt;
	if (Frame<=0.f)
	{
		if (Sky) { Sky->SetScalarParameterValue(TEXT("Moment"),Moment); }
		Eye->CaptureSceneDeferred();
		bReady=true;
		Frame=1.f/36.f;
	}
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPreviewLensTest, "Gloamdelve.Bodies.StageFraming",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPreviewLensTest::RunTest(const FString& Parameters)
{
	using namespace GloamHeroLens;
	const FVector2f Rest=FVector2f::ZeroVector;
	TestTrue(TEXT("The ready pose retains the full-size view"),Offset(EGloamSpell::None).IsZero());
	TestTrue(TEXT("Normal frames retain their duration"),GloamShowcase::FrameSeconds(.016f)==.016f);
	TestTrue(TEXT("A capture stall cannot skip a studio draw"),GloamShowcase::FrameSeconds(.48f)==.1f);
	TestTrue(TEXT("A skill is framed before its first cast"),Transition<.24f);
	int32 Changed=0;
	for (int32 Id=1;Id<GloamIndex(EGloamSpell::Count);++Id)
	{
		const EGloamSpell Spell=static_cast<EGloamSpell>(Id);
		const FVector2f End=Offset(Spell);
		if (End.IsZero()) { continue; }
		++Changed;
		TestTrue(TEXT("Headroom and distance increase together"),End.X>0.f && End.Y>=0.f);
		TestTrue(TEXT("The first sample does not jump"),View(Rest,Spell,0.f)==Rest);
		TestTrue(TEXT("The transition reaches the requested lens"),View(Rest,Spell,.24f)==End);
		const FVector2f Mid=View(Rest,Spell,Transition*.5f);
		TestTrue(TEXT("The halfway sample is smooth"),Mid.Equals(End*.5f,.001f));
		TestTrue(TEXT("Switching mid-turn starts from the last view"),View(Mid,EGloamSpell::None,0.f)==Mid);
		TestTrue(TEXT("Stopping playback restores the hero preset"),View(Mid,EGloamSpell::None,.24f)==Rest);
	}
	TestEqual(TEXT("Only the high or wide gestures need a temporary lens"),Changed,20);
	TestTrue(TEXT("The full overhead staff arc receives extra clearance"),Offset(EGloamSpell::CometDrop).X>=80.f);
	return true;
}
#endif
