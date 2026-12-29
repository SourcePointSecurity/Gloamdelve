#include "World/GloamOwnRoom.h"

#include "GloamAssets.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Rules/GloamCabin.h"
#include "Rules/GloamHappenings.h"
#include "Rules/GloamHome.h"
#include "Ui/GloamHomePage.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamHarbourRafts.h"
#include "World/GloamHomeBelow.h"
#include "World/GloamUsable.h"

#define LOCTEXT_NAMESPACE "GloamOwnRoom"

// Left of the picture, where the deck has its cut corner. The hut looks to the fire.
FVector GloamOwnRoom::DoorAt() { return FVector(-1250.0, 1250.0, 0.0); }
FTransform GloamOwnRoom::HutAt() { return FTransform(FRotator(0.f, -45.f, 0.f), FVector(-1650.0, 1650.0, -6.0)); }

FVector GloamOwnRoom::ThingAt(int32 Place)
{
	static const FVector Places[GloamCabin::Places] = { FVector(-1250.0, 1465.0, 0.0), FVector(-1420.0, 1420.0, 0.0), FVector(-1560.0, 1120.0, 0.0) };
	return Places[FMath::Clamp(Place, 0, GloamCabin::Places - 1)];
}

// It looks at the camera. On the front of the hut the trophies would be seen from the side, the upper row behind the eave.
FTransform GloamOwnRoom::RackAt() { return FTransform(FRotator(0.f, GloamConst::CameraYaw + 180.f, 0.f), FVector(-1215.0, 1640.0, 0.0)); }

FTransform GloamOwnRoom::TrophyAt(int32 Index)
{
	// Eight on the stand, two rows of four.
	const FTransform Rack = RackAt();
	static const double Along[] = { -138.0, -46.0, 46.0, 138.0 };
	const FVector Local(24.0, Along[Index % 4], (Index % 8) < 4 ? 205.0 : 115.0);
	return FTransform(Rack.GetRotation(), Rack.TransformPosition(Local));
}

FName GloamOwnRoom::TrophyMesh(FName Trophy)
{
	const FName Own = GloamHarbourRafts::Pick(TEXT("SM_Trophy_") + Trophy.ToString());
	if (!Own.IsNone()) { return Own; }
	struct FPiece { const TCHAR* Trophy; const TCHAR* Mesh; };
	static const FPiece Pieces[] =
	{
		{ TEXT("OldMeridian"), TEXT("SM_Mayor_HandHour") }, { TEXT("Underbloom"), TEXT("SM_BloomCrown") }, { TEXT("Lampwright"), TEXT("SM_LampwrightLamp") },
		{ TEXT("MotherNacre"), TEXT("SM_NacreShell") }, { TEXT("ChoirmasterEbb"), TEXT("SM_ChoirBaton") }, { TEXT("OrphanEngine"), TEXT("SM_EngineDoor") },
		{ TEXT("MayorOfTin"), TEXT("SM_Mayor_Hat") }, { TEXT("TheDream"), TEXT("SM_DreamArena_Window") },
		{ TEXT("KilnCaptain"), TEXT("SM_GK_KilnHelm") },
		{ TEXT("OrchardWidow"), TEXT("SM_GK_Widow") },
		{ TEXT("FerrymanOfRime"), TEXT("SM_GK_FerryOar") },
		{ TEXT("MoonBroker"), TEXT("SM_GK_BrokerScales") },
		{ TEXT("OssuarySaint"), TEXT("SM_GK_SaintSkull") },
		{ TEXT("WireMother"), TEXT("SM_GK_LoomCoil") },
		{ TEXT("PageTurner"), TEXT("SM_GK_PageMask") },
		{ TEXT("CombRegent"), TEXT("SM_GK_RegentMask") },
		{ TEXT("ChainStar"), TEXT("SM_GK_PrisonEye") },
		{ TEXT("MireBeacon"), TEXT("SM_GK_MireLure") },
		{ TEXT("RibKing"), TEXT("SM_GK_KingSkull") },
		{ TEXT("WellSinger"), TEXT("SM_GK_BellCrown") },
		{ TEXT("ShardHeron"), TEXT("SM_GK_NeedleMask") },
		{ TEXT("TarAdmiral"), TEXT("SM_GK_AdmiralHat") },
		{ TEXT("EclipseTwin"), TEXT("SM_GK_TwinMoon") },
		{ TEXT("LastAurora"), TEXT("SM_GK_AuroraTail") },
		{ TEXT("SableMaw"), TEXT("SM_GK_DeepEelJaw") },
		{ TEXT("FacetWarden"), TEXT("SM_GK_DeepDrillArm") },
		{ TEXT("GaleRook"), TEXT("SM_GK_DeepRookWing") },
		{ TEXT("RootGovernor"), TEXT("SM_GK_DeepLumberArm") },
		{ TEXT("CenserBear"), TEXT("SM_GK_DeepBearHang") },
		{ TEXT("TideEmpress"), TEXT("SM_GK_DeepEmpressArm") },
		{ TEXT("BellDiver"), TEXT("SM_GK_DeepDiverHead") },
		{ TEXT("TangleHart"), TEXT("SM_GK_DeepStagFeeler") },
		{ TEXT("PistonDrake"), TEXT("SM_GK_DeepDrakeTail") },
		{ TEXT("GlassScorpion"), TEXT("SM_GK_DeepScorpionTail") },
		{ TEXT("MoonHarvester"), TEXT("SM_GK_DeepMantisArm") },
		{ TEXT("BlackQuill"), TEXT("SM_GK_DeepQuillTail") },
		{ TEXT("WhiteCrucible"), TEXT("SM_GK_DeepBellowsArm") },
		{ TEXT("SaltMatron"), TEXT("SM_GK_DeepCrabPincer") },
		{ TEXT("OrchidHydra"), TEXT("SM_GK_DeepHydraHead") },
		{ TEXT("SapphireJudge"), TEXT("SM_GK_DeepJudgeArm") },
		{ TEXT("BronzeAbbot"), TEXT("SM_GK_DeepAbbotHead") },
		{ TEXT("FlourTitan"), TEXT("SM_GK_DeepMillSpin1") },
		{ TEXT("NightPorter"), TEXT("SM_GK_DeepPorterArm") },
		{ TEXT("SpoolHound"), TEXT("SM_GK_DeepHoundTail") },
		{ TEXT("RoyalDrone"), TEXT("SM_GK_DeepHornetTail") },
		{ TEXT("FenOracle"), TEXT("SM_GK_DeepToadHang") },
		{ TEXT("IvoryCarver"), TEXT("SM_GK_DeepElephantPincer") },
		{ TEXT("KeeperOfDawn"), TEXT("SM_GK_DeepSunSpin1") },
		{ TEXT("BaleenMonarch"), TEXT("SM_GK_SeaBaleenMonarchHead") },
		{ TEXT("VerdigrisLord"), TEXT("SM_GK_SeaVerdigrisLordHead") },
		{ TEXT("SkiffOfMirrors"), TEXT("SM_GK_SeaSkiffOfMirrorsHead") },
		{ TEXT("PottersBull"), TEXT("SM_GK_SeaPottersBullHead") },
		{ TEXT("ScarletSleeper"), TEXT("SM_GK_SeaScarletSleeperHead") },
		{ TEXT("NorthDuelist"), TEXT("SM_GK_SeaNorthDuelistHead") },
		{ TEXT("DustCantor"), TEXT("SM_GK_SeaDustCantorHead") },
		{ TEXT("MotherTallow"), TEXT("SM_GK_SeaMotherTallowHead") },
		{ TEXT("HookMarshal"), TEXT("SM_GK_SeaHookMarshalHead") },
		{ TEXT("DynamoRay"), TEXT("SM_GK_SeaDynamoRayHead") },
		{ TEXT("ReedBaron"), TEXT("SM_GK_SeaReedBaronHead") },
		{ TEXT("NoonJackal"), TEXT("SM_GK_SeaNoonJackalHead") },
		{ TEXT("FoamSculptor"), TEXT("SM_GK_SeaFoamSculptorHead") },
		{ TEXT("BasaltAlbatross"), TEXT("SM_GK_SeaBasaltAlbatrossHead") },
		{ TEXT("SulfurWyrm"), TEXT("SM_GK_SeaSulfurWyrmHead") },
		{ TEXT("ScrewPine"), TEXT("SM_GK_SeaScrewPineHead") },
		{ TEXT("RubyBehemoth"), TEXT("SM_GK_SeaRubyBehemothHead") },
		{ TEXT("FoldedAdmiral"), TEXT("SM_GK_SeaFoldedAdmiralHead") },
		{ TEXT("JarBearer"), TEXT("SM_GK_SeaJarBearerHead") },
		{ TEXT("ReefSmith"), TEXT("SM_GK_SeaReefSmithHead") },
		{ TEXT("IronHarpoon"), TEXT("SM_GK_SeaIronHarpoonHead") },
		{ TEXT("LaceWeaver"), TEXT("SM_GK_SeaLaceWeaverHead") },
		{ TEXT("SpineColossus"), TEXT("SM_GK_SeaSpineColossusHead") },
		{ TEXT("FossilQueen"), TEXT("SM_GK_SeaFossilQueenHead") },
		{ TEXT("FossilRam"), TEXT("SM_GK_SeaFossilRamHead") },
		{ TEXT("UmbraOracle"), TEXT("SM_GK_SeaUmbraOracleHead") },
		{ TEXT("CinderIsle"), TEXT("SM_GK_SeaCinderIsleHead") },
		{ TEXT("IndigoSpinner"), TEXT("SM_GK_SeaIndigoSpinnerHead") },
		{ TEXT("BladeHeron"), TEXT("SM_GK_SeaBladeHeronHead") },
		{ TEXT("FloeBreaker"), TEXT("SM_GK_SeaFloeBreakerHead") },
		{ TEXT("SpiralSinger"), TEXT("SM_GK_SeaSpiralSingerHead") },
		{ TEXT("SawtoothKing"), TEXT("SM_GK_SeaSawtoothKingHead") },
		{ TEXT("CageMother"), TEXT("SM_GK_SeaCageMotherHead") },
		{ TEXT("LightningStag"), TEXT("SM_GK_SeaLightningStagHead") },
		{ TEXT("EmeraldMeteor"), TEXT("SM_GK_SeaEmeraldMeteorHead") },
		{ TEXT("WorldChain"), TEXT("SM_GK_SeaWorldChainHead") },
		{ TEXT("SootHound"), TEXT("SM_GK_SeaSootHoundHead") },
		{ TEXT("ThornBride"), TEXT("SM_GK_SeaThornBrideHead") },
		{ TEXT("OssifiedWhaler"), TEXT("SM_GK_SeaOssifiedWhalerHead") },
		{ TEXT("WardenOfGlass"), TEXT("SM_GK_SeaWardenOfGlassHead") },
		{ TEXT("Sailmaker"), TEXT("SM_GK_SeaSailmakerHead") },
		{ TEXT("DrownedHeir"), TEXT("SM_GK_SeaDrownedHeirHead") },
		{ TEXT("BoneNavigator"), TEXT("SM_GK_SeaBoneNavigatorHead") },
		{ TEXT("WestViper"), TEXT("SM_GK_SeaWestViperHead") },
		{ TEXT("WhiteNarwhal"), TEXT("SM_GK_SeaWhiteNarwhalHead") },
		{ TEXT("StarCradle"), TEXT("SM_GK_SeaStarCradleHead") },
		{ TEXT("PetalRonin"), TEXT("SM_GK_SeaPetalRoninHead") },
		{ TEXT("SunBelow"), TEXT("SM_GK_SeaSunBelowHead") },
	};
	for (const FPiece& One : Pieces) { if (Trophy == FName(One.Trophy)) { return FName(One.Mesh); } }
	return TEXT("SM_SpecimenCrate");
}

AGloamOwnRoom::AGloamOwnRoom()
{
	PrimaryActorTick.bCanEverTick = false;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Base);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(26.f);
	Lamp->SetAttenuationRadius(900.f);
	Lamp->SetLightColor(FLinearColor(1.f, 0.62f, 0.28f));
	Lamp->SetCastShadows(false);
}

UStaticMeshComponent* AGloamOwnRoom::Lay(FName Mesh, const FTransform& At)
{
	USceneComponent* Joint = NewObject<USceneComponent>(this);
	Joint->SetupAttachment(Base);
	Joint->SetRelativeTransform(At);
	Joint->RegisterComponent();
	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
	Body->SetupAttachment(Joint);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->RegisterComponent();
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, Mesh); }
	return Body;
}

AGloamOwnRoom* AGloamOwnRoom::Open(AGloamGameMode* InMode)
{
	const UGloamHero* Hero = UGloamHomeBelow::HeroWithHouse(InMode);
	if (!Hero || !InMode->GetWorld() || !GloamCabin::HasCabin(Hero->Data())) { return nullptr; }
	AGloamOwnRoom* Room = InMode->GetWorld()->SpawnActor<AGloamOwnRoom>();
	if (!Room) { return nullptr; }
	Room->Mode = InMode;
	// Beyond the rail, so none of it is in anybody's way and the grid need not know it.
	for (const FVector& At : { FVector(-1600.0, 1600.0, -6.0), FVector(-1200.0, 1600.0, -6.0), FVector(-1600.0, 1200.0, -6.0) }) { Room->Lay(TEXT("SM_Moor_RaftWorn"), FTransform(At)); }
	Room->Lay(TEXT("SM_Moor_Hut"), GloamOwnRoom::HutAt());
	Room->Lay(TEXT("SM_Cabin_TrophyRack"), GloamOwnRoom::RackAt());
	Room->Lamp->SetRelativeLocation(GloamOwnRoom::HutAt().TransformPosition(FVector(330.0, 0.0, 260.0)));
	Room->Door = FGloamHomeHand::Place(*InMode, EGloamUsable::Folk, GloamOwnRoom::DoorAt());
	if (Room->Door.IsValid())
	{
		Room->Door->SetReach(170.f);
		Room->Door->OnUsed.BindUObject(Room, &AGloamOwnRoom::OnDoor);
	}
	Room->Refresh();
	return Room;
}

void AGloamOwnRoom::Refresh()
{
	const UGloamHero* Hero = UGloamHomeBelow::HeroWithHouse(this);
	if (!Hero || !Mode) { return; }
	const FGloamHeroSave& Data = Hero->Data();
	if (Door.IsValid())
	{
		const int32 Open = GloamCabin::Unpicked(Data);
		Door->SetVerb(Open > 0 ? FText::Format(LOCTEXT("VerbOpen", "Your room. {0} {0}|plural(one=thing asks,other=things ask) what you want"), Open) : LOCTEXT("Verb", "Your room"));
		Door->SetLight(FLinearColor(1.f, 0.62f, 0.28f), Open > 0 ? 14.f : 0.f, 420.f);
	}

	TArray<FName> Names;
	for (int32 Place = 0; Place < GloamCabin::Places; ++Place) { Names.Add(Data.Home.Standing.IsValidIndex(Place) ? Data.Home.Standing[Place] : FName(NAME_None)); }
	// The rack is finite. Older trophies stay in the cabin album as the newest ones arrive.
	const TArray<FName>& Won = Data.Home.Trophies;
	for (int32 I = Won.Num() - 1; I >= FMath::Max(0, Won.Num() - GloamCabin::RackSize); --I) { Names.Add(Won[I]); }
	if (Names == ShownNames) { return; }
	ShownNames = Names;
	for (const TWeakObjectPtr<AGloamErrandThing>& One : Shown) { FGloamHomeHand::Forget(*Mode, One.Get()); }
	Shown.Reset();
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		AGloamErrandThing* One = nullptr;
		if (Index < GloamCabin::Places)
		{
			const GloamCabin::FThing* Row = GloamCabin::Find(Names[Index]);
			if (!Row) { continue; }
			const FName Mesh = GloamHarbourRafts::Pick(Row->Mesh.ToString());
			One = FGloamHomeHand::Lay(*Mode, Mesh.IsNone() ? Row->StandIn : Mesh, 125.f, GloamOwnRoom::ThingAt(Index));
			if (One) { One->SetActorRotation(FRotator(0.f, -90.f, 0.f)); }
		}
		else if (Index - GloamCabin::Places < GloamCabin::RackSize)
		{
			const FTransform At = GloamOwnRoom::TrophyAt(Index - GloamCabin::Places);
			One = FGloamHomeHand::Lay(*Mode, GloamOwnRoom::TrophyMesh(Names[Index]), 72.f, At.GetLocation(), static_cast<float>(At.GetLocation().Z) - 36.f);
			if (One) { One->SetActorRotation(At.Rotator()); }
		}
		if (!One) { continue; }
		One->SetReady(false);                           // to look at. The page does the rest
		One->SetActorTickEnabled(false);
		Shown.Add(One);
	}
}

void AGloamOwnRoom::OnDoor(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	// The most urgent thing first; the other tabs are one press away.
	const UGloamHero* Hero = UGloamHomeBelow::HeroWithHouse(this);
	if (!Hero) { return; }
	GloamHomePage::Open(this, GloamHappenings::Now(Hero->Data()) ? GloamHomePage::ETab::Happened : GloamCabin::Unpicked(Hero->Data()) == 0 && GloamHome::Unread(Hero->Data()) > 0 ? GloamHomePage::ETab::Letters : GloamHomePage::ETab::Cabin);
}

#undef LOCTEXT_NAMESPACE
