#include "GloamBody.h"
#include "Hero/GloamGrip.h"
#include "Ui/GloamHeroStage.h"
#include "Rules/GloamVigil.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamWizard.h"
#include "GloamRules.h"
#include "Rules/GloamReach.h"
#include "Hero/GloamBodyAnim.h"
#include "Rules/GloamHdProps.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "TimerManager.h"

FTransform GloamGrip::OnPalm(FName MeshName, const FVector& DefaultShift)
{
	const FString Name = GloamHdProps::HeldKind(GloamHdProps::Plain(MeshName)).ToString();
	if (Name.StartsWith(TEXT("SM_Held")))
	{
		const FName Id(*Name.Mid(7));
		const FName Family = GloamVigil::Fitting(Id);
		// Local smiths build the bow around a centered riser with its string
		// on +X. Cant the returning string past the bracer. The shorter knife
		// handles span -15..10 cm, with 6 cm of grip below the palm center.
		// Match Tools/blender/aurora_grips.py (Blender reverses local Y).
		if (Family != Id && Family == TEXT("ReelBow")) { return FTransform(FRotator(0., -168., 0.), FVector::ZeroVector); }
		if (Family != Id && Family == TEXT("WickKnives")) { return FTransform(FQuat::Identity, FVector(0., 0., 9.)); }
	}
	return FTransform(FQuat::Identity, DefaultShift);
}

namespace GloamBodyLocal
{
	enum class EBeltStyle : uint8 { Flat, Pendant, Round };
	enum class EWhere : uint8 { RightHand, LeftHand, LeftPalm, Shoulder, Forearm, Back, Hip, Breast, Side, Rear, Pack, Arms };

	// Where each held thing goes and how the hands treat it. Shift is where the middle of the mesh lies as seen from the grip:
	// X towards the knuckles, Y out of the palm, Z towards the thumb. On the body itself X points away from it and Z up.
	struct FHeldRow
	{
		const TCHAR* Mesh;
		EWhere Where;
		EGloamHands Hands;     // Count: does not change them
		FVector Shift;
		FVector Tip;           // in the mesh's own space
		EBeltStyle Stow = EBeltStyle::Flat;  // for the spare hand when both palms are needed
	};
	const FHeldRow HeldRows[] =
	{
		{ TEXT("SM_HeldLampstaff"),    EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 8),    FVector(0, 0, 72) },
		{ TEXT("SM_HeldBrassRod"),     EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 24),   FVector(0, 0, 45) },
		{ TEXT("SM_HeldTuningFork"),   EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 30),   FVector(0, 0, 52) },
		{ TEXT("SM_HeldClapperMaul"),  EWhere::RightHand, EGloamHands::Maul,  FVector(0, 0, 28),   FVector(0, 0, 70) },
		{ TEXT("SM_HeldAnchorHook"),   EWhere::RightHand, EGloamHands::Maul,  FVector(0, 0, 26),   FVector(0, 0, 66) },
		{ TEXT("SM_HeldBellHammer"),   EWhere::RightHand, EGloamHands::Maul,  FVector(0, 0, 25),   FVector(0, 0, 58) },
		{ TEXT("SM_HeldReelBow"),      EWhere::LeftHand,  EGloamHands::Bow,   FVector(-9, 0, 0),   FVector(22, 0, 0) },
		{ TEXT("SM_HeldHarpoonGun"),   EWhere::RightHand, EGloamHands::Gun,   FVector(30, 0, 9),   FVector(64, 0, 0) },
		{ TEXT("SM_HeldTwinCrossbow"), EWhere::RightHand, EGloamHands::Gun,   FVector(26, 0, 8),   FVector(46, 0, 0) },
		{ TEXT("SM_DiverHarpoon"),     EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 26),   FVector(0, 0, 95) },
		{ TEXT("SM_UsherMaul"),        EWhere::RightHand, EGloamHands::Maul,  FVector(0, 0, 18),   FVector(0, 0, 55) },
		{ TEXT("SM_CantorReed"),       EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 14),   FVector(0, 0, 70) },
		{ TEXT("SM_ChimeBell"),        EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, -5),   FVector(0, 0, -34) },
		{ TEXT("SM_HeldFogChime"),    EWhere::LeftPalm, EGloamHands::Count, FVector::ZeroVector, FVector(0, 0, -30), EBeltStyle::Pendant },
		{ TEXT("SM_HeldBeaconVane"),  EWhere::LeftPalm, EGloamHands::Count, FVector::ZeroVector, FVector(0, -19, 19), EBeltStyle::Pendant },
		{ TEXT("SM_HeldEmberCage"),   EWhere::LeftPalm, EGloamHands::Count, FVector::ZeroVector, FVector(0, 0, -34), EBeltStyle::Pendant },
		{ TEXT("SM_HeldMoonTarge"),   EWhere::Forearm,  EGloamHands::Count, FVector(10, 0, 0),   FVector(10, -4, 0) },
		{ TEXT("SM_HeldReefHarp"),    EWhere::LeftPalm, EGloamHands::Count, FVector::ZeroVector, FVector(0, 0, 28), EBeltStyle::Pendant },
		{ TEXT("SM_HeldHailglass"),   EWhere::LeftPalm, EGloamHands::Count, FVector::ZeroVector, FVector(0, 0, 34), EBeltStyle::Pendant },
		{ TEXT("SM_HeldLens"),         EWhere::LeftPalm,  EGloamHands::Count, FVector(0, 0, 17),   FVector(0, 0, 6) },
		{ TEXT("SM_HeldTideGlobe"),    EWhere::LeftPalm,  EGloamHands::Count, FVector(2, 14, 2),   FVector(0, 0, 0), EBeltStyle::Round },
		{ TEXT("SM_HeldLogbook"),      EWhere::LeftPalm,  EGloamHands::Count, FVector(0, 4, 9),    FVector(5, 0, 0) },
		{ TEXT("SM_HeldTowerPlate"),   EWhere::Shoulder,  EGloamHands::Count, FVector(15, 0, -4),  FVector(9, 0, 0) },
		{ TEXT("SM_HeldBrassBuckler"), EWhere::Forearm,   EGloamHands::Count, FVector(10, 0, 0),   FVector(7, 0, 0) },
		{ TEXT("SM_HeldBarbQuiver"),   EWhere::Back,      EGloamHands::Count, FVector(17, 0, 2),   FVector(0, 0, 37) },
		{ TEXT("SM_HeldHuntersHorn"),  EWhere::Hip,       EGloamHands::Count, FVector(11, 0, -9),  FVector(20, 0, 0) },
		{ TEXT("SM_HeldWickKnives"),   EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 20),  FVector(8, 0, 28) },
		{ TEXT("SM_HeldHookKnives"),   EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 18),  FVector(8, 0, 26) },
		{ TEXT("SM_HeldGlassStilettos"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 23), FVector(0, 0, 32) },
		{ TEXT("SM_HeldSnuffLamp"),    EWhere::Side,      EGloamHands::Count, FVector(0, 0, 0),    FVector(0, 0, 0) },
		{ TEXT("SM_HeldThrowingBelt"), EWhere::Breast,    EGloamHands::Count, FVector(0, 0, 0),    FVector(0, 0, 0) },
		{ TEXT("SM_HeldWindingKey"),   EWhere::RightHand, EGloamHands::Tool,  FVector(0, 0, 14),   FVector(0, 0, 46) },
		{ TEXT("SM_HeldSpringHammer"), EWhere::RightHand, EGloamHands::Tool,  FVector(0, 0, 21),   FVector(18, 0, 30) },
		{ TEXT("SM_HeldRivetGun"),     EWhere::RightHand, EGloamHands::Gun,   FVector(12.5, 0, 8), FVector(27, 0, 6) },
		{ TEXT("SM_HeldToolRoll"),     EWhere::Rear,      EGloamHands::Count, FVector(0, 0, 0),    FVector(0, 0, 0) },
		{ TEXT("SM_HeldGearCase"),     EWhere::Pack,      EGloamHands::Count, FVector(0, 0, 0),    FVector(0, 0, 0) },
		// The companions have their own grips. Their fallback props have
		// different origins. See GRIPS in art4b_companions_animals.py.
		{ TEXT("SM_WennaDoor"),        EWhere::LeftHand,  EGloamHands::Count,  FVector(9.4, 0, 0),  FVector(8, 0, 0) },
		{ TEXT("SM_WennaKnocker"),     EWhere::RightHand, EGloamHands::Shield, FVector(0, 0, 13),   FVector(0, 0, 44) },
		{ TEXT("SM_IsoltHarpoon"),     EWhere::RightHand, EGloamHands::Spear,  FVector::ZeroVector, FVector(0, 0, 123) },
		{ TEXT("SM_CorvinPole"),       EWhere::RightHand, EGloamHands::Staff,  FVector::ZeroVector, FVector(22.5, 0, 64) },
		{ TEXT("SM_BailiffDoor"),      EWhere::LeftHand,  EGloamHands::Count, FVector(9.5, 0, 0),  FVector(8, 0, 0) },
		{ TEXT("SM_BailiffClub"),      EWhere::RightHand, EGloamHands::Shield, FVector(0, 0, 23),  FVector(0, 0, 36) },
		{ TEXT("SM_TallyLedger"),      EWhere::LeftHand,  EGloamHands::Count, FVector(8.6, 0, 0),  FVector(6.6, 0, 0) },
		{ TEXT("SM_TallyStamp"),       EWhere::RightHand, EGloamHands::Shield, FVector(0, 0, 23),  FVector(0, 0, 40) },
		{ TEXT("SM_PriestCrook"),      EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 14),   FVector(20, 0, 55) },
		{ TEXT("SM_RunnerBarrel"),     EWhere::Arms,      EGloamHands::Barrel, FVector(0, 0, 0),   FVector(20, -5, 24) },
		{ TEXT("SM_ChoirBaton"),       EWhere::RightHand, EGloamHands::Free,  FVector(0, 0, 32),   FVector(0, 0, 40) },
		{ TEXT("SM_OrlaGlass"),        EWhere::RightHand, EGloamHands::Free,  FVector(0, 0, 0),    FVector(20, 0, 0) },
		{ TEXT("SM_BramHammer"),       EWhere::RightHand, EGloamHands::Free,  FVector(0, 0, 15),   FVector(6, 0, 20) },
		{ TEXT("SM_PellLoupe"),        EWhere::RightHand, EGloamHands::Free,  FVector(0, 0, 9),    FVector(0, 0, 8) },
		{ TEXT("SM_MarrowHook"),       EWhere::RightHand, EGloamHands::Free,  FVector(0, 0, 16),   FVector(8, 0, 24) },
		{ TEXT("SM_TobitMug"),         EWhere::RightHand, EGloamHands::Free,  FVector(9, 0, 0),    FVector(0, 0, 6) },
		// The forty of the great armoury, from Ahead/V6/arms/Rows.
		{ TEXT("SM_HeldDriftCrook"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(17.3, 0, 98.2) },
		{ TEXT("SM_HeldSwingLamp"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(41.2, 0, -9.1) },
		{ TEXT("SM_HeldFogCenser"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(43.9, 0, -13.7) },
		{ TEXT("SM_HeldBeaconFlail"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(40.1, 0, 3.9) },
		{ TEXT("SM_HeldDeckBell"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(20.8, 0, 16.2) },
		{ TEXT("SM_HeldTideGong"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(5, 0, 47) },
		{ TEXT("SM_HeldWaterHarp"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(4, 0, 46) },
		{ TEXT("SM_HeldSoundingPole"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(0, 0, 118) },
		{ TEXT("SM_HeldBoatPike"), EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 0), FVector(0, 0, 150) },
		{ TEXT("SM_HeldHeronLance"), EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 0), FVector(2, 0, 170) },
		{ TEXT("SM_HeldEelFork"), EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 0), FVector(0, 0, 136) },
		{ TEXT("SM_HeldSignalPole"), EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 0), FVector(2, 0, 160) },
		{ TEXT("SM_HeldPileDriver"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(32, 0, 84) },
		{ TEXT("SM_HeldMooringStone"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(18.4, 36.2, -7.1) },
		{ TEXT("SM_HeldGrapnelChain"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(25.7, 15.2, 10.1) },
		{ TEXT("SM_HeldLongGaff"), EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 0), FVector(19.1, 0, 98.5) },
		{ TEXT("SM_HeldWeightedNet"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(18.3, 36, -9) },
		{ TEXT("SM_HeldWhaleboneSabre"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(8, 0, 86) },
		{ TEXT("SM_HeldRudderBlade"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(37.4, 0, 70) },
		{ TEXT("SM_HeldRibSaw"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(0, 0, 67.7) },
		{ TEXT("SM_HeldGalleyCleavers"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(15, 0, 32) },
		{ TEXT("SM_HeldBoilerFists"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(21, 0, 0) },
		{ TEXT("SM_HeldPistonGloves"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(29, 0, 0) },
		{ TEXT("SM_HeldShellClaws"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(34, 0, 3) },
		{ TEXT("SM_HeldBellowsGun"), EWhere::RightHand, EGloamHands::Gun, FVector(0, 0, 0), FVector(56, 0, 9) },
		{ TEXT("SM_HeldGullFans"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(6, 0, 49.6) },
		{ TEXT("SM_HeldSailShears"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(3.4, 0, 92) },
		{ TEXT("SM_HeldCuttingWheel"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(27.5, 0, 0) },
		{ TEXT("SM_HeldHatchDoor"), EWhere::Shoulder, EGloamHands::Count, FVector(12, 0, -4), FVector(8, 0, 0) },
		{ TEXT("SM_HeldMirrorPlate"), EWhere::Forearm, EGloamHands::Count, FVector(8, 0, 0), FVector(6, 0, 0) },
		{ TEXT("SM_HeldStarDisc"), EWhere::LeftPalm, EGloamHands::Count, FVector(2, 4, 4), FVector(0, 0, 6) },
		{ TEXT("SM_HeldStormWhistle"), EWhere::Hip, EGloamHands::Count, FVector(9, 0, -9), FVector(10, 0, 6.7) },
		{ TEXT("SM_HeldPsalmSlate"), EWhere::Back, EGloamHands::Count, FVector(25, 0, 2), FVector(3, 0, 34) },
		{ TEXT("SM_HeldJarOfEels"), EWhere::Side, EGloamHands::Count, FVector(0, 0, 0), FVector(0, 0, 0) },
		{ TEXT("SM_HeldEmberBox"), EWhere::Side, EGloamHands::Count, FVector(0, 0, 0), FVector(0, 0, 0) },
		{ TEXT("SM_HeldMoonCandle"), EWhere::Side, EGloamHands::Count, FVector(0, 0, 0), FVector(0, 0, 0) },
		{ TEXT("SM_HeldSpareBlade"), EWhere::Back, EGloamHands::Count, FVector(20, 0, 2), FVector(0, -12.1, 33.3) },
		{ TEXT("SM_HeldPowderHorn"), EWhere::Hip, EGloamHands::Count, FVector(9, 0, -9), FVector(20.3, 0, 14.1) },
		{ TEXT("SM_HeldBrassRat"), EWhere::Pack, EGloamHands::Count, FVector(0, 0, 0), FVector(18.1, 0, 20.4) },
		{ TEXT("SM_HeldSpringArm"), EWhere::Pack, EGloamHands::Count, FVector(0, 0, 0), FVector(30.7, 9, 23.3) },
		// The forty shapes of version 6, from Ahead/V6/arms/Rows.
		{ TEXT("SM_HeldDriftCrook"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(17.3, 0, 98.2) },
		{ TEXT("SM_HeldSwingLamp"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(41.2, 0, -9.1) },
		{ TEXT("SM_HeldFogCenser"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(43.9, 0, -13.7) },
		{ TEXT("SM_HeldBeaconFlail"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(40.1, 0, 3.9) },
		{ TEXT("SM_HeldDeckBell"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(20.8, 0, 16.2) },
		{ TEXT("SM_HeldTideGong"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(5, 0, 47) },
		{ TEXT("SM_HeldWaterHarp"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(4, 0, 46) },
		{ TEXT("SM_HeldSoundingPole"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(0, 0, 118) },
		{ TEXT("SM_HeldBoatPike"), EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 0), FVector(0, 0, 150) },
		{ TEXT("SM_HeldHeronLance"), EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 0), FVector(2, 0, 170) },
		{ TEXT("SM_HeldEelFork"), EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 0), FVector(0, 0, 136) },
		{ TEXT("SM_HeldSignalPole"), EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 0), FVector(2, 0, 160) },
		{ TEXT("SM_HeldPileDriver"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(32, 0, 84) },
		{ TEXT("SM_HeldMooringStone"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(18.4, 36.2, -7.1) },
		{ TEXT("SM_HeldGrapnelChain"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(25.7, 15.2, 10.1) },
		{ TEXT("SM_HeldLongGaff"), EWhere::RightHand, EGloamHands::Spear, FVector(0, 0, 0), FVector(19.1, 0, 98.5) },
		{ TEXT("SM_HeldWeightedNet"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(18.3, 36, -9) },
		{ TEXT("SM_HeldWhaleboneSabre"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(8, 0, 86) },
		{ TEXT("SM_HeldRudderBlade"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(37.4, 0, 70) },
		{ TEXT("SM_HeldRibSaw"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(0, 0, 67.7) },
		{ TEXT("SM_HeldGalleyCleavers"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(15, 0, 32) },
		{ TEXT("SM_HeldBoilerFists"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(21, 0, 0) },
		{ TEXT("SM_HeldPistonGloves"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(29, 0, 0) },
		{ TEXT("SM_HeldShellClaws"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(34, 0, 3) },
		{ TEXT("SM_HeldBellowsGun"), EWhere::RightHand, EGloamHands::Gun, FVector(0, 0, 0), FVector(56, 0, 9) },
		{ TEXT("SM_HeldGullFans"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(6, 0, 49.6) },
		{ TEXT("SM_HeldSailShears"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(3.4, 0, 92) },
		{ TEXT("SM_HeldCuttingWheel"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(27.5, 0, 0) },
		{ TEXT("SM_HeldHatchDoor"), EWhere::Shoulder, EGloamHands::Count, FVector(12, 0, -4), FVector(8, 0, 0) },
		{ TEXT("SM_HeldMirrorPlate"), EWhere::Forearm, EGloamHands::Count, FVector(8, 0, 0), FVector(6, 0, 0) },
		{ TEXT("SM_HeldStarDisc"), EWhere::LeftPalm, EGloamHands::Count, FVector(2, 4, 4), FVector(0, 0, 6) },
		{ TEXT("SM_HeldStormWhistle"), EWhere::Hip, EGloamHands::Count, FVector(9, 0, -9), FVector(10, 0, 6.7) },
		{ TEXT("SM_HeldPsalmSlate"), EWhere::Back, EGloamHands::Count, FVector(25, 0, 2), FVector(3, 0, 34) },
		{ TEXT("SM_HeldJarOfEels"), EWhere::Side, EGloamHands::Count, FVector(0, 0, 0), FVector(0, 0, 0) },
		{ TEXT("SM_HeldEmberBox"), EWhere::Side, EGloamHands::Count, FVector(0, 0, 0), FVector(0, 0, 0) },
		{ TEXT("SM_HeldMoonCandle"), EWhere::Side, EGloamHands::Count, FVector(0, 0, 0), FVector(0, 0, 0) },
		{ TEXT("SM_HeldSpareBlade"), EWhere::Back, EGloamHands::Count, FVector(20, 0, 2), FVector(0, -12.1, 33.3) },
		{ TEXT("SM_HeldPowderHorn"), EWhere::Hip, EGloamHands::Count, FVector(9, 0, -9), FVector(20.3, 0, 14.1) },
		{ TEXT("SM_HeldBrassRat"), EWhere::Pack, EGloamHands::Count, FVector(0, 0, 0), FVector(18.1, 0, 20.4) },
		{ TEXT("SM_HeldSpringArm"), EWhere::Pack, EGloamHands::Count, FVector(0, 0, 0), FVector(30.7, 9, 23.3) },
		// The sixty shapes of round four, from Art/Export5/Weapons/HeldRows_weapons.txt.
		{ TEXT("SM_HeldTideCrook"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(19, 0, 101) },
		{ TEXT("SM_HeldOrreryStaff"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(0, 0, 128) },
		{ TEXT("SM_HeldLanternPole"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(0, 0, 106) },
		{ TEXT("SM_HeldCagedMoon"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(0, 0, 72) },
		{ TEXT("SM_HeldChainedAlmanac"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(4, 0, 62) },
		{ TEXT("SM_HeldQuillWand"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(-21, 0, 66) },
		{ TEXT("SM_HeldLensWand"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(0, 0, 68) },
		{ TEXT("SM_HeldNautilusStaff"), EWhere::RightHand, EGloamHands::Staff, FVector(0, 0, 0), FVector(4.2, 0, 71.5) },
		{ TEXT("SM_HeldWardenOar"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(0, 0, 113) },
		{ TEXT("SM_HeldTollPole"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(0, 0, 122) },
		{ TEXT("SM_HeldGrapnelAnchor"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(0, 0, 113) },
		{ TEXT("SM_HeldPileMaul"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(32, 0, 84) },
		{ TEXT("SM_HeldBollardClub"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(0, 0, 108) },
		{ TEXT("SM_HeldRudderCleaver"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(34.6, 0, 70) },
		{ TEXT("SM_HeldCapstanMaul"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(20, 0, 99) },
		{ TEXT("SM_HeldGongStaff"), EWhere::RightHand, EGloamHands::Maul, FVector(0, 0, 0), FVector(4, 0, 86) },
		{ TEXT("SM_HeldRibBow"), EWhere::LeftHand, EGloamHands::Bow, FVector(0, 0, 0), FVector(14, 0, 0) },
		{ TEXT("SM_HeldHarpBow"), EWhere::LeftHand, EGloamHands::Bow, FVector(0, 0, 0), FVector(12, 0, 2) },
		{ TEXT("SM_HeldJawArbalest"), EWhere::RightHand, EGloamHands::Gun, FVector(0, 0, 0), FVector(64, 0, 12) },
		{ TEXT("SM_HeldRatchetRepeater"), EWhere::RightHand, EGloamHands::Gun, FVector(0, 0, 0), FVector(50, 0, 10) },
		{ TEXT("SM_HeldReelLancer"), EWhere::RightHand, EGloamHands::Gun, FVector(0, 0, 0), FVector(95, 0, 9.5) },
		{ TEXT("SM_HeldFloatSling"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(8, 0, 51) },
		{ TEXT("SM_HeldEelWhip"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(44, -5.1, -55.4) },
		{ TEXT("SM_HeldBellmouthGun"), EWhere::RightHand, EGloamHands::Gun, FVector(0, 0, 0), FVector(46, 0, 9) },
		{ TEXT("SM_HeldCandleSword"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(1, 0, 78) },
		{ TEXT("SM_HeldTideSickle"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(30.4, 0, 33) },
		{ TEXT("SM_HeldStevedoreHook"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(46, 0, -12) },
		{ TEXT("SM_HeldWickFan"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(6, 0, 46) },
		{ TEXT("SM_HeldTrimmerShears"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(0, 0, 60) },
		{ TEXT("SM_HeldTallowPunch"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(66, 0, 0) },
		{ TEXT("SM_HeldSawfishBlade"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(0, 0, 66) },
		{ TEXT("SM_HeldHaloRing"), EWhere::RightHand, EGloamHands::Knives, FVector(0, 0, 0), FVector(24, 0, 0) },
		{ TEXT("SM_HeldJawWrench"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(4, 0, 68) },
		{ TEXT("SM_HeldSprocketSaw"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(22.5, 0, 52) },
		{ TEXT("SM_HeldCoilRod"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(0, 0, 72) },
		{ TEXT("SM_HeldWardCleaver"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(12, 0, 54) },
		{ TEXT("SM_HeldSpringGlove"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(51, 0, 0) },
		{ TEXT("SM_HeldDrumRiveter"), EWhere::RightHand, EGloamHands::Gun, FVector(0, 0, 0), FVector(54, 0, 10) },
		{ TEXT("SM_HeldPendulumMace"), EWhere::RightHand, EGloamHands::Tool, FVector(0, 0, 0), FVector(0, 0, 76.5) },
		{ TEXT("SM_HeldAugerDrill"), EWhere::RightHand, EGloamHands::Gun, FVector(0, 0, 0), FVector(82, 0, 9) },
		{ TEXT("SM_HeldPocketOrrery"), EWhere::LeftPalm, EGloamHands::Count, FVector(2, 4, 4), FVector(0, 0, 8), EBeltStyle::Round },
		{ TEXT("SM_HeldBottledStorm"), EWhere::LeftPalm, EGloamHands::Count, FVector(2, 4, 3), FVector(0, 0, 18), EBeltStyle::Round },
		{ TEXT("SM_HeldTideMirror"), EWhere::LeftPalm, EGloamHands::Count, FVector(0, 0, 2), FVector(4, 0, 8) },
		{ TEXT("SM_HeldAstrolabe"), EWhere::LeftPalm, EGloamHands::Count, FVector(2, 4, 4), FVector(6, 0, -2) },
		{ TEXT("SM_HeldPortholeShield"), EWhere::Forearm, EGloamHands::Count, FVector(8, 0, 0), FVector(8, 0, 0) },
		{ TEXT("SM_HeldHullShield"), EWhere::Shoulder, EGloamHands::Count, FVector(12, 0, -4), FVector(12, 0, 0) },
		{ TEXT("SM_HeldScallopShield"), EWhere::Forearm, EGloamHands::Count, FVector(8, 0, 0), FVector(10, 0, 0) },
		{ TEXT("SM_HeldHandBell"), EWhere::LeftHand, EGloamHands::Count, FVector(0, 0, 0), FVector(0, 0, -21) },
		{ TEXT("SM_HeldBoltCase"), EWhere::Back, EGloamHands::Count, FVector(12, 0, 2), FVector(0, 0, 32) },
		{ TEXT("SM_HeldFloatNet"), EWhere::Hip, EGloamHands::Count, FVector(9, 0, -9), FVector(6, 0, 0) },
		{ TEXT("SM_HeldSpyglass"), EWhere::Hip, EGloamHands::Count, FVector(8, 0, -9), FVector(21.2, 0, -11.3) },
		{ TEXT("SM_HeldSignalFlags"), EWhere::Back, EGloamHands::Count, FVector(12, 0, 2), FVector(0, 0, 40) },
		{ TEXT("SM_HeldCenser"), EWhere::Side, EGloamHands::Count, FVector(0, 0, 0), FVector(0, 0, 0) },
		{ TEXT("SM_HeldMatchBandolier"), EWhere::Breast, EGloamHands::Count, FVector(0, 0, 0), FVector(6, 0, 0) },
		{ TEXT("SM_HeldSnufferCone"), EWhere::LeftHand, EGloamHands::Count, FVector(0, 0, 0), FVector(19, 0, 1) },
		{ TEXT("SM_HeldMirrorBuckler"), EWhere::Forearm, EGloamHands::Count, FVector(8, 0, 0), FVector(11, 0, 0) },
		{ TEXT("SM_HeldBoilerPack"), EWhere::Pack, EGloamHands::Count, FVector(0, 0, 0), FVector(0, 0, 28) },
		{ TEXT("SM_HeldHelperArm"), EWhere::Pack, EGloamHands::Count, FVector(0, 0, 0), FVector(30.7, 9, 23.3) },
		{ TEXT("SM_HeldMetronome"), EWhere::LeftPalm, EGloamHands::Count, FVector(2, 4, 2), FVector(8, 0, 10) },
		{ TEXT("SM_HeldCogBuckler"), EWhere::Forearm, EGloamHands::Count, FVector(8, 0, 0), FVector(10, 0, 0) }
	};

	// What a figure carries when nobody tells it. Heroes are always told.
	struct FCarryRow { const TCHAR* Body; const TCHAR* Right; const TCHAR* Left; };
	const FCarryRow CarryRows[] =
	{
		{ TEXT("SK_Bailiff"),     TEXT("SM_BailiffClub"),  TEXT("SM_BailiffDoor") },
		{ TEXT("SK_MadamTally"),  TEXT("SM_TallyStamp"),   TEXT("SM_TallyLedger") },
		{ TEXT("SK_Priest"),      TEXT("SM_PriestCrook"),  nullptr },
		{ TEXT("SK_Runner"),      TEXT("SM_RunnerBarrel"), nullptr },
		{ TEXT("SK_Choirmaster"), TEXT("SM_ChoirBaton"),   nullptr },
		{ TEXT("SK_Orla"),        TEXT("SM_OrlaGlass"),    nullptr },
		{ TEXT("SK_Bram"),        TEXT("SM_BramHammer"),   nullptr },
		{ TEXT("SK_Pell"),        TEXT("SM_PellLoupe"),    nullptr },
		{ TEXT("SK_Marrow"),      TEXT("SM_MarrowHook"),   nullptr },
		{ TEXT("SK_Tobit"),       TEXT("SM_TobitMug"),     nullptr }
	};

	const FHeldRow* FindHeld(FName Mesh)
	{
		FString Text = GloamHdProps::HeldKind(GloamHdProps::Plain(Mesh)).ToString();
		// Companion gear has both original and HD meshes but no grade suffix.
		if (!Text.StartsWith(TEXT("SM_Held"))) { Text.RemoveFromEnd(TEXT("_HD"), ESearchCase::CaseSensitive); }
		if (Text == TEXT("SM_HeldFerryLedger")) { Text = TEXT("SM_HeldLogbook"); }
		else if (Text == TEXT("SM_HeldGullGlove")) { Text = TEXT("SM_HeldHuntersHorn"); }
		for (const FHeldRow& Row : HeldRows) { if (Text == Row.Mesh) { return &Row; } }
		if (Text.StartsWith(TEXT("SM_Held")))
		{
			const FString Mount = TEXT("SM_Held") + GloamVigil::Fitting(FName(*Text.Mid(7))).ToString();
			for (const FHeldRow& Row : HeldRows) { if (Mount == Row.Mesh) { return &Row; } }
		}
		return nullptr;
	}

	// One equipment slot is the primary weapon, even when a bow is
	// carried on the left. The other slot must leave the palm free for
	// its grip, a two-handed tool's support hand or a matched pair of knives.
	bool BeltInstead(const FHeldRow* Accessory, const FHeldRow* Weapon)
	{
		if (!Accessory || Accessory->Where != EWhere::LeftPalm || !Weapon) { return false; }
		switch (Weapon->Hands)
		{
		case EGloamHands::Bow:
		case EGloamHands::Maul:
		case EGloamHands::Gun:
		case EGloamHands::Spear:
		case EGloamHands::Barrel:
		case EGloamHands::Knives: return true;
		default: return false;
		}
	}

	bool NeedsRehang(FName Accessory, FName Before, FName After)
	{
		if (Accessory.IsNone() || Before == After) { return false; }
		const FHeldRow* Off = FindHeld(Accessory);
		return Off && Off->Where == EWhere::LeftPalm && BeltInstead(Off, FindHeld(Before)) != BeltInstead(Off, FindHeld(After));
	}

	EGloamHands HandsOf(EGloamStance Stance)
	{
		switch (Stance)
		{
		case EGloamStance::Staff:     return EGloamHands::Staff;
		case EGloamStance::TwoHanded: return EGloamHands::Maul;
		case EGloamStance::Bow:       return EGloamHands::Bow;
		case EGloamStance::Lurch:     return EGloamHands::Lamp;
		case EGloamStance::Knives:    return EGloamHands::Knives;
		case EGloamStance::OneHanded: return EGloamHands::Tool;
		case EGloamStance::Shield:    return EGloamHands::Shield;
		case EGloamStance::Barrel:    return EGloamHands::Barrel;
		default:                      return EGloamHands::Free;
		}
	}

	// The pose the mesh was made in, in its own space: it faces +Y and has its left hand at +X.
	FTransform RestOf(const USkeletalMesh* Mesh, const TCHAR* Bone)
	{
		const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
		FTransform Whole = FTransform::Identity;
		for (int32 i = Skeleton.FindBoneIndex(FName(Bone)); i != INDEX_NONE; i = Skeleton.GetParentIndex(i))
		{
			Whole = Whole * Skeleton.GetRefBonePose()[i];
		}
		return Whole;
	}

	FQuat Upright(const FVector& Ahead, const FVector& Up) { return FRotationMatrix::MakeFromZX(Up, Ahead).ToQuat(); }

	// Offhands stow opposite the class lantern. The hero's coat determines
	// the seat, independent of the active weapon. Measurements in cm.
	FTransform BeltPose(EGloamStance Stance, const FHeldRow& Item)
	{
		struct FFit
		{
			double Sign, Hook, Round;
			double Flat, Rear, Pitch, Facing;
		};
		const auto FitFor = [](EGloamStance Pose) -> FFit
		{
			switch (Pose)
			{
			case EGloamStance::TwoHanded: return {  1., 24., 32., 26., -14.,  .28, -.33 };
			case EGloamStance::Bow:       return { -1., 21., 35., 25., -14.,  .28, -.33 };
			case EGloamStance::Knives:    return { -1., 20., 31., 23., -14.,  .28, -.33 };
			case EGloamStance::OneHanded: return {  1., 24., 34., 29., -11.5, .28, -.12 };
			default:                      return { -1., 22., 32., 25., -14.,  .43, -.60 };
			}
		};
		const FFit Fit = FitFor(Stance);
		const double Out = Fit.Sign;
		const FVector Ahead(Out, -.33, 0.);
		if (Item.Stow == EBeltStyle::Pendant)
		{
			// Pivot at the sculpted handle, hanging the long end away
			// from the thigh regardless of how the piece is held in combat.
			const FVector Up(-.55 * Out, .26, 1.);
			return FTransform(Upright(Ahead, Item.Tip.Z > 0. ? -Up : Up), FVector(Out * Fit.Hook, -8.5, 97.));
		}
		if (Item.Stow == EBeltStyle::Round)
		{
			// Globes and bottles have their origins at the centre. Leave
			// room for the glass and keep the cork upright.
			return FTransform(Upright(Ahead, FVector::UpVector), FVector(Out * Fit.Round, -8.5, 85.));
		}
		return FTransform(Upright(FVector(Out, Fit.Facing, 0.), FVector(-Out * Fit.Pitch, .08, 1.)),
			FVector(Out * Fit.Flat, Fit.Rear, 85.));
	}

	// The middle of the closed fist, seen from the hand's bone. The same sums as in Tools/blender/kit_people.py.
	FTransform Grip(const USkeletalMesh* Mesh, bool bRight, FVector* OutOfPalm = nullptr)
	{
		auto At = [Mesh, bRight](const TCHAR* Name)
		{
			return RestOf(Mesh, *(FString(Name) + (bRight ? TEXT("_r") : TEXT("_l")))).GetTranslation();
		};
		const FTransform Hand = RestOf(Mesh, bRight ? TEXT("hand_r") : TEXT("hand_l"));
		const FVector Wrist = Hand.GetTranslation();
		const FVector Ahead = (At(TEXT("middle_01")) - Wrist).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		FVector Thumb = At(TEXT("index_01")) - At(TEXT("pinky_01"));
		Thumb = (Thumb - Ahead * (Thumb | Ahead)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		FVector Out = Ahead ^ Thumb;
		if ((Out | (At(TEXT("middle_03")) - At(TEXT("middle_01")))) < 0.0) { Out = -Out; }
		const FTransform Fist(Upright(Ahead, Thumb), Wrist + Ahead * 8.2 + Out * 2.6);
		if (OutOfPalm) { *OutOfPalm = Fist.InverseTransformVectorNoScale(Out); }
		return Fist.GetRelativeTransform(Hand);
	}

	const FVector BreastAt(0.0, 15.0, 134.0), SideAt(-22.5, 5.0, 82.0), RearAt(0.0, -19.0, 104.0), PackAt(0.0, -22.0, 130.0), ArmsAt(0.0, 31.0, 114.0);

	const FName FlashName(TEXT("Flash")), GlowColourName(TEXT("GlowColour")), GlowAmountName(TEXT("GlowAmount")), DissolveName(TEXT("Dissolve"));
	constexpr float FlashSeconds = 0.12f;
}

UGloamBody::UGloamBody()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	CanCharacterStepUpOn = ECB_No;
	VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
	BoundsScale = 1.6f;                      // nothing measures how far a swung maul or a robe reaches
}

void UGloamBody::Needs(FName MeshName, EGloamStance Stance, TArray<FString>& Packages)
{
	if (MeshName.IsNone()) { return; }
	Packages.AddUnique(TEXT("/Game/Bodies/") + MeshName.ToString());
	UGloamBodyAnim::Needs(GloamBodyLocal::HandsOf(Stance), MeshName, Packages);
	if (Stance == EGloamStance::Bow)
	{
		Packages.AddUnique(TEXT("/Game/Meshes/SM_FxBeam"));
		Packages.AddUnique(TEXT("/Game/Fx/M_FxBeam"));
		Packages.AddUnique(TEXT("/Game/Meshes/SM_HeldArrow"));
	}
}

bool UGloamBody::Dress(FName MeshName, EGloamStance Stance, float Height)
{
	using namespace GloamBodyLocal;
	USkeletalMesh* Shape = nullptr;
	const FString Package = FString::Printf(TEXT("/Game/Bodies/%s"), *MeshName.ToString());
	if (!MeshName.IsNone() && FPackageName::IsValidLongPackageName(Package) && FPackageName::DoesPackageExist(Package))
	{
		Shape = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, *MeshName.ToString()), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (!Shape)
	{
		UE_LOG(LogGloam, Log, TEXT("Body %s is missing"), *MeshName.ToString());
		return false;
	}
	if (Shape->GetRefSkeleton().FindBoneIndex(TEXT("hand_r")) == INDEX_NONE)
	{
		UE_LOG(LogGloam, Warning, TEXT("Body %s is not on the people skeleton"), *MeshName.ToString());
		return false;
	}

	RestString();
	StanceNow = Stance;
	Shown = MeshName;
	EmptyOverrideMaterials();
	Mids.Reset();
	SetSkeletalMeshAsset(Shape);
	SetAnimInstanceClass(UGloamBodyAnim::StaticClass());
	UGloamBodyAnim* Mind = Cast<UGloamBodyAnim>(GetAnimInstance());
	if (!Mind || !Mind->SetHands(HandsOf(Stance), Shown))
	{
		UE_LOG(LogGloam, Log, TEXT("Body %s has no clips to walk with"), *MeshName.ToString());
		SetSkeletalMeshAsset(nullptr);
		bDressed = false;
		return false;
	}

	// The mesh faces +Y and stands on its origin.
	const float Tall = FMath::Max(Height, 0.05f);
	const UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(GetAttachParent());
	const FVector Seat(0.0, 0.0, Capsule ? -Capsule->GetUnscaledCapsuleHalfHeight() : GetRelativeLocation().Z);
	SetRelativeTransform(FTransform(FRotator(0.0, -90.0, 0.0), Seat, FVector(Tall)));
	const ACharacter* Walker = Cast<ACharacter>(GetOwner());
	if (Walker && Walker->GetCharacterMovement()) { AddTickPrerequisiteComponent(Walker->GetCharacterMovement()); }
	if ((Walker && Walker->IsA<AGloamWizard>()) || Tall > 1.5f)
	{
		VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;    // others ask where these hands are
	}

	for (int32 Side = 0; Side < 2; ++Side)
	{
		const bool bRight = Side == 1;
		auto Node = [this](USceneComponent* Under, FName Socket)
		{
			USceneComponent* Made = NewObject<USceneComponent>(GetOwner() ? static_cast<UObject*>(GetOwner()) : this);
			Made->SetupAttachment(Under, Socket);
			if (GetWorld()) { Made->RegisterComponent(); }
			return Made;
		};
		if (!Palm[Side]) { Palm[Side] = Node(this, bRight ? TEXT("hand_r") : TEXT("hand_l")); }
		Palm[Side]->SetRelativeTransform(Grip(Shape, bRight));
		if (!Mount[Side]) { Mount[Side] = Node(this, bRight ? TEXT("hand_r") : TEXT("hand_l")); }
		if (!Thing[Side])
		{
			UStaticMeshComponent* Made = NewObject<UStaticMeshComponent>(GetOwner() ? static_cast<UObject*>(GetOwner()) : this);
			Made->SetupAttachment(Mount[Side]);
			Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Made->SetGenerateOverlapEvents(false);
			Made->SetCanEverAffectNavigation(false);
			if (GetWorld()) { Made->RegisterComponent(); }
			Made->SetVisibility(false);
			Thing[Side] = Made;
		}
		if (!Tip[Side]) { Tip[Side] = Node(Mount[Side], NAME_None); }
	}
	bDressed = true;
	ActNow = EGloamAct::None;
	Mind->Forget();
	bShadeOld = true;
	Carry();
	for (int32 Side = 0; Side < 2; ++Side) { Hang(Side == 1, Held[Side]); }      // a new figure keeps what the old one held
	return true;
}

void UGloamBody::Hold(bool bRight, FName MeshName, EGloamRarity Rarity)
{
	const bool bMoveLeft = bDressed && bRight && GloamBodyLocal::NeedsRehang(Held[0], Held[1], MeshName);
	Metal[bRight ? 1 : 0] = Rarity;
	Held[bRight ? 1 : 0] = MeshName;
	bAsked[bRight ? 1 : 0] = true;
	if (bDressed) { Hang(bRight, MeshName); }
	if (bMoveLeft) { Hang(false, Held[0]); }
#if !UE_BUILD_SHIPPING
	if (bDressed && FParse::Param(FCommandLine::Get(), TEXT("GloamTraceFitting")) && GetOwner()
		&& GetOwner()->IsA<AGloamHeroStage>() && Mount[0] && Thing[0] && Thing[1])
	{
		UE_LOG(LogGloam, Display,
			TEXT("STUDIO GEAR hero %s main %s accessory %s socket %s worn %d twin %d visible %d"),
			*Shown.ToString(), *GetNameSafe(Thing[1]->GetStaticMesh()), *GetNameSafe(Thing[0]->GetStaticMesh()),
			*Mount[0]->GetAttachSocketName().ToString(), bWorn[0] ? 1 : 0, Twin && Twin->IsVisible() ? 1 : 0,
			Thing[0]->IsVisible() ? 1 : 0);
	}
#endif
}

void UGloamBody::Carry()
{
	const FString Name = Shown.ToString();
	FName Own[2];
	for (const GloamBodyLocal::FCarryRow& Row : GloamBodyLocal::CarryRows)
	{
		if (Name != Row.Body) { continue; }
		Own[0] = Row.Left ? FName(Row.Left) : FName();
		Own[1] = Row.Right ? FName(Row.Right) : FName();
	}
	for (int32 Side = 0; Side < 2; ++Side) { if (!bAsked[Side]) { Held[Side] = Own[Side]; } }
}

UStaticMeshComponent* UGloamBody::Extra(TObjectPtr<UStaticMeshComponent>& Made, USceneComponent* Under)
{
	if (!Made && Under)
	{
		Made = NewObject<UStaticMeshComponent>(GetOwner() ? static_cast<UObject*>(GetOwner()) : this);
		Made->SetupAttachment(Under);
		Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Made->SetGenerateOverlapEvents(false);
		Made->SetCanEverAffectNavigation(false);
		if (GetWorld()) { Made->RegisterComponent(); }
		Made->SetVisibility(false);
	}
	return Made;
}

// Knives are one item and one mesh; the left hand gets its own when it holds nothing else.
void UGloamBody::ShowTwin()
{
	using namespace GloamBodyLocal;
	const FHeldRow* Row = FindHeld(Held[1]);
	bPair = Row && Row->Hands == EGloamHands::Knives;
	bTwin = bPair && (Held[0].IsNone() || bWorn[0]);
	if (!bTwin && !Twin) { return; }
	UStaticMeshComponent* Second = Extra(Twin, Palm[0]);
	if (!Second) { bTwin = false; return; }
	if (bTwin)
	{
		if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Second, Held[1]); }
		GloamHdProps::Gild(Second, Metal[1]);
		Second->SetRelativeTransform(Second->GetRelativeTransform() * GloamGrip::OnPalm(Held[1], Row->Shift));
	}
	Second->SetVisibility(bTwin && GoneAge < 0.f);
}

#include "Hero/GloamBowDraw.inl"

// The arrow rides the string between the two hands until release.
void UGloamBody::StepArrow(float DeltaTime)
{
	const UGloamBodyAnim* Mind = Cast<UGloamBodyAnim>(GetAnimInstance());
	const float Draw = Mind && GoneAge < 0.f && Palm[0] && Palm[1] ? Mind->DrawFraction() : -1.f;
	StepString(Draw, DeltaTime);
	const bool bWanted = Draw > .001f;
	if (!bWanted)
	{
		if (Arrow && Arrow->IsVisible()) { Arrow->SetVisibility(false); }
		return;
	}
	UStaticMeshComponent* Shaft = Extra(Arrow, Palm[1]);
	if (!Shaft) { return; }
	if (!Shaft->GetStaticMesh())
	{
		if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Shaft, TEXT("SM_HeldArrow")); }
		if (!Shaft->GetStaticMesh()) { return; }
	}
	const FVector String = BowSide == INDEX_NONE ? Palm[1]->GetComponentLocation() : ArrowNock;
	const FVector Way = (Palm[0]->GetComponentLocation() - String).GetSafeNormal(UE_SMALL_NUMBER, GetRightVector());
	// SM_HeldArrow spans -39..39 cm. The groove is inset half a centimetre.
	Shaft->SetWorldLocationAndRotation(String + Way * 38.5 * GetComponentScale().Z, Way.Rotation());
	Shaft->SetVisibility(true);
}

void UGloamBody::Hang(bool bRight, FName MeshName)
{
	using namespace GloamBodyLocal;
	const int32 Side = bRight ? 1 : 0;
	const USkeletalMesh* Shape = GetSkeletalMeshAsset();
	UGloamBodyAnim* Mind = Cast<UGloamBodyAnim>(GetAnimInstance());
	if (!Shape || !Mind || !Mount[Side] || !Thing[Side] || !Tip[Side]) { return; }
	if (Side == BowSide) { RestString(); }
	const FHeldRow* Row = FindHeld(MeshName);

	if (bRight)
	{
		EGloamHands Hands = Row && Row->Hands != EGloamHands::Count ? Row->Hands : HandsOf(StanceNow);
		// Bare hands do not hold a staff that is not there. The Bellwarden and the Harrier keep their guard.
		if (MeshName.IsNone() && (Hands == EGloamHands::Staff || Hands == EGloamHands::Barrel)) { Hands = EGloamHands::Free; }
		Mind->SetHands(Hands, Shown);
	}
	const bool bAtBelt = !bRight && Row && Row->Where == EWhere::LeftPalm && BeltInstead(Row, FindHeld(Held[1]));
	const EWhere Where = bAtBelt ? EWhere::Side : (Row ? Row->Where : (bRight ? EWhere::RightHand : EWhere::LeftPalm));
	bWorn[Side] = Where == EWhere::Breast || Where == EWhere::Side || Where == EWhere::Rear || Where == EWhere::Pack;
	ShowTwin();
	if (MeshName.IsNone())
	{
		Thing[Side]->SetStaticMesh(nullptr);
		Thing[Side]->SetVisibility(false);
		return;
	}

	FVector Shift = Row && !bAtBelt ? Row->Shift : FVector::ZeroVector;
	const TCHAR* Bone = TEXT("hand_r");
	FTransform Seat;                         // in the space of that bone
	// Places on the trunk, in the figure's own space. Every figure rests in the same pose; the same numbers stand in people3_view.py.
	auto On = [Shape](const TCHAR* Carrier, const FVector& Ahead, const FVector& Up, const FVector& At)
	{
		return FTransform(Upright(Ahead, Up), At).GetRelativeTransform(RestOf(Shape, Carrier));
	};
	switch (Where)
	{
	case EWhere::RightHand:
		Seat = Grip(Shape, true);
		break;
	case EWhere::LeftHand:
	case EWhere::LeftPalm:
		{
			Bone = TEXT("hand_l");
			FVector Out;
			Seat = Grip(Shape, false, &Out);
			Shift = FVector(Shift.X, 0.0, Shift.Z) + Out * Shift.Y;
			break;
		}
	case EWhere::Shoulder:
		{
			Bone = TEXT("upperarm_l");
			const FVector Top = RestOf(Shape, TEXT("upperarm_l")).GetTranslation(), Low = RestOf(Shape, TEXT("lowerarm_l")).GetTranslation();
			const FVector Along = (Top - Low).GetSafeNormal();
			FVector Out = FVector(1.0, 0.0, 0.6);
			Out = (Out - Along * (Out | Along)).GetSafeNormal();
			Seat = FTransform(Upright(Out, Along), FMath::Lerp(Top, Low, 0.35)).GetRelativeTransform(RestOf(Shape, Bone));
			break;
		}
	case EWhere::Forearm:
		{
			Bone = TEXT("lowerarm_l");
			const FVector Top = RestOf(Shape, TEXT("lowerarm_l")).GetTranslation(), Low = RestOf(Shape, TEXT("hand_l")).GetTranslation();
			const FVector Along = (Top - Low).GetSafeNormal();
			FVector Out = FVector(1.0, 0.0, 0.8);          // the back of the forearm
			Out = (Out - Along * (Out | Along)).GetSafeNormal();
			Seat = FTransform(Upright(Out, Along), FMath::Lerp(Top, Low, 0.6)).GetRelativeTransform(RestOf(Shape, Bone));
			break;
		}
	case EWhere::Back:
		{
			Bone = TEXT("spine_04");
			const FVector At = RestOf(Shape, Bone).GetTranslation();
			Seat = FTransform(Upright(FVector(0.0, -1.0, 0.0), FVector(-0.42, 0.0, 1.0)), At).GetRelativeTransform(RestOf(Shape, Bone));
			break;
		}
	case EWhere::Breast:
		Bone = TEXT("spine_04");
		Seat = On(Bone, FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, 1.0), BreastAt);
		break;
	case EWhere::Side:
		Bone = TEXT("pelvis");
		if (bAtBelt)
		{
			Seat = BeltPose(StanceNow, *Row).GetRelativeTransform(RestOf(Shape, Bone));
		}
		else { Seat = On(Bone, FVector(-1.0, 0.3, 0.0), FVector(0.0, 0.0, 1.0), SideAt); }
		break;
	case EWhere::Rear:
		Bone = TEXT("pelvis");
		Seat = On(Bone, FVector(0.0, -1.0, 0.0), FVector(0.0, 0.0, 1.0), RearAt);
		break;
	case EWhere::Pack:
		Bone = TEXT("spine_04");
		Seat = On(Bone, FVector(0.0, -1.0, 0.0), FVector(0.0, 0.0, 1.0), PackAt);
		break;
	case EWhere::Arms:
		Bone = TEXT("spine_05");
		Seat = On(Bone, FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, 1.0), ArmsAt);
		break;
	default:
		{
			Bone = TEXT("pelvis");
			const FVector At = RestOf(Shape, Bone).GetTranslation() + FVector(-11.0, -3.0, 0.0);
			Seat = FTransform(Upright(FVector(-1.0, -0.25, 0.0), FVector(0.0, 0.5, 1.0)), At).GetRelativeTransform(RestOf(Shape, Bone));
			break;
		}
	}
	Mount[Side]->AttachToComponent(this, FAttachmentTransformRules::KeepRelativeTransform, FName(Bone));
	const FTransform InGrip = GloamGrip::OnPalm(MeshName, Shift);
	Mount[Side]->SetRelativeTransform(InGrip * Seat);
	if (Where == EWhere::Hip)                // the horn lies along the hip instead of standing out from it
	{
		Mount[Side]->SetRelativeTransform(FTransform(FRotator(0.0, 90.0, 0.0)) * FTransform(FQuat::Identity, Shift) * Seat);
	}
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Thing[Side], MeshName); }
	GloamHdProps::Gild(Thing[Side], Metal[Side]);
	Thing[Side]->SetVisibility(GoneAge < 0.f);
	FVector End = Row ? Row->Tip : FVector::ZeroVector;
	if (Row && Row->Hands == EGloamHands::Bow && !InGrip.GetRotation().IsIdentity())
	{
		End = FVector(-13., 0., 0.);
	}
	if ((!Row || (Row->Hands == EGloamHands::Knives && !InGrip.GetTranslation().Equals(Shift))) && Thing[Side]->GetStaticMesh())
	{
		const FBox Box = Thing[Side]->GetStaticMesh()->GetBoundingBox();
		End = FVector(0.0, 0.0, Box.Max.Z);
	}
	Tip[Side]->SetRelativeLocation(End);
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("GloamTraceFitting")) && Row && Thing[Side]->GetStaticMesh()
		&& (Shown == TEXT("SK_Wenna") || Shown == TEXT("SK_Isolt") || Shown == TEXT("SK_Corvin")))
	{
		UE_LOG(LogGloam, Display, TEXT("STUDIO FRIEND hero %s gear %s socket %s"),
			*Shown.ToString(), Row->Mesh, *Mount[Side]->GetAttachSocketName().ToString());
	}
#endif
}

USceneComponent* UGloamBody::HandPoint(bool bRight) const
{
	const int32 Side = bRight ? 1 : 0;
	if (!Held[Side].IsNone() && !bWorn[Side] && Tip[Side]) { return Tip[Side]; }
	return Palm[Side];
}

void UGloamBody::Act(EGloamAct What, float Seconds, float Strike)
{
	UGloamBodyAnim* Mind = bDressed ? Cast<UGloamBodyAnim>(GetAnimInstance()) : nullptr;
	if (!Mind) { return; }
	if (What == EGloamAct::None || What >= EGloamAct::Count) { StopAct(); return; }
	if (What == EGloamAct::HurtLight || What == EGloamAct::HurtHeavy)
	{
		const float Hard = What == EGloamAct::HurtHeavy ? 1.f : 0.5f;
		Kick(FVector2D(-5.5 * Hard, FMath::FRandRange(-3.5f, 3.5f) * Hard));
		// A light blow shakes whatever is being done but does not break it off, nor does any blow lift one from the ground.
		const bool bHurting = ActNow == EGloamAct::HurtLight || ActNow == EGloamAct::HurtHeavy;
		if (Mind->IsBusy() && !bHurting && (What == EGloamAct::HurtLight || Mind->IsWhole())) { return; }
	}
	if (Mind->Start(What, Seconds, Strike)) { ActNow = What; }
}

void UGloamBody::StopAct(float BlendSeconds)
{
	if (UGloamBodyAnim* Mind = Cast<UGloamBodyAnim>(GetAnimInstance())) { Mind->Leave(BlendSeconds); }
	ActNow = EGloamAct::None;
}

void UGloamBody::SetAim(const FVector& Direction) { AimNow = Direction; }
void UGloamBody::SetPace(float Rate) { PaceNow = FMath::Clamp(Rate, 0.f, 4.f); }

void UGloamBody::Freeze(float Seconds)
{
	if (UGloamBodyAnim* Mind = Cast<UGloamBodyAnim>(GetAnimInstance())) { Mind->Freeze(Seconds); }
}

void UGloamBody::LookAt(const AActor* Whom)
{
	Watched = Whom;
	if (Whom) { return; }
	if (UGloamBodyAnim* Mind = Cast<UGloamBodyAnim>(GetAnimInstance())) { Mind->LookAway(); }
}

void UGloamBody::Kick(const FVector2D& Way)
{
	if (UGloamBodyAnim* Mind = Cast<UGloamBodyAnim>(GetAnimInstance())) { Mind->Kick(Way); }
}

void UGloamBody::Flash()
{
	FlashLeft = GloamBodyLocal::FlashSeconds;
	bShadeOld = true;
}

void UGloamBody::SetGlow(const FLinearColor& Colour, float Amount)
{
	if (Amount <= 0.f && GlowAmount <= 0.f) { return; }
	if (GlowTint == Colour && GlowAmount == Amount) { return; }
	GlowTint = Colour;
	GlowAmount = FMath::Max(Amount, 0.f);
	bShadeOld = true;
}

void UGloamBody::Dissolve(float Seconds)
{
	GoneAge = 0.f;
	GoneSeconds = FMath::Max(Seconds, 0.05f);
	bShadeOld = true;
}

void UGloamBody::Undissolve()
{
	GoneAge = -1.f;
	bShadeOld = true;
	SetVisibility(true);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (Thing[Side]) { Thing[Side]->SetVisibility(!Held[Side].IsNone()); }
	}
	if (Twin) { Twin->SetVisibility(bTwin); }
}

// Made when first needed: most foes are never struck while in sight.
const TArray<TObjectPtr<UMaterialInstanceDynamic>>& UGloamBody::Skins()
{
	if (Mids.IsEmpty())
	{
		for (int32 i = 0; i < GetNumMaterials(); ++i)
		{
			if (UMaterialInstanceDynamic* Mid = CreateDynamicMaterialInstance(i)) { Mids.Add(Mid); }
		}
	}
	return Mids;
}

void UGloamBody::Shade()
{
	using namespace GloamBodyLocal;
	// The first half of the time it only lies there.
	const float Gone = GoneAge < 0.f ? 0.f : FMath::Clamp((GoneAge / GoneSeconds - 0.5f) * 2.f, 0.f, 1.f);
	const float Struck = FMath::Clamp(FlashLeft / FlashSeconds, 0.f, 1.f) * 0.55f;
	for (const TObjectPtr<UMaterialInstanceDynamic>& Mid : Skins())
	{
		Mid->SetScalarParameterValue(FlashName, Struck);
		Mid->SetVectorParameterValue(GlowColourName, GlowTint);
		Mid->SetScalarParameterValue(GlowAmountName, FMath::Min(GlowAmount * 4.f, 0.25f + GlowAmount * 0.5f));     // more of it hides the figure
		Mid->SetScalarParameterValue(DissolveName, Gone);
	}
	if (GoneAge >= 0.f)
	{
		if (Gone >= 1.f) { SetVisibility(false); }
		if (Gone > 0.35f)
		{
			for (int32 Side = 0; Side < 2; ++Side) { if (Thing[Side]) { Thing[Side]->SetVisibility(false); } }
			if (Twin) { Twin->SetVisibility(false); }
		}
	}
}

void UGloamBody::StepShade(float DeltaTime)
{
	if (FlashLeft > 0.f)
	{
		FlashLeft -= DeltaTime;
		bShadeOld = true;
	}
	if (GoneAge >= 0.f && GoneAge < GoneSeconds)
	{
		GoneAge += DeltaTime;
		bShadeOld = true;
	}
	if (bShadeOld)
	{
		// Untouched materials need no instances of their own.
		if (Mids.IsEmpty() && FlashLeft <= 0.f && GlowAmount <= 0.f && GoneAge < 0.f) { bShadeOld = false; return; }
		bShadeOld = false;
		Shade();
	}
}

void UGloamBody::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick)
{
	if (bDressed)
	{
		if (UGloamBodyAnim* Mind = Cast<UGloamBodyAnim>(GetAnimInstance()))
		{
			const AActor* Figure = GetOwner();
			// AGloamHeroStage limits its own clock to a tenth of a second.
			// Keep the photographed pose and skill light on that same clock.
			// A slow first frame must not skip straight past a bow's release.
			if (Figure && Figure->IsA<AGloamHeroStage>()) { DeltaTime = GloamShowcase::FrameSeconds(DeltaTime); }
			if (const AActor* Whom = Watched.Get())
			{
				// People are looked in the eye, things in the middle.
				const double Eyes = Whom->IsA<ACharacter>() ? Whom->GetSimpleCollisionHalfHeight() * 0.7 : 0.0;
				Mind->LookAt(Whom->GetActorLocation() + FVector(0.0, 0.0, Eyes));
			}
			else { Mind->LookAway(); }
			Mind->Step(DeltaTime, Figure ? Figure->GetVelocity() : FVector::ZeroVector, AimNow, PaceNow);
			if (ActNow != EGloamAct::None) { ActNow = Mind->Doing(); }
			StepArrow(DeltaTime);

			// Seen while the last pose was built. Listeners may do as they like here, no pose is being worked on yet.
			const TArray<UGloamBodyAnim::FStepDown> Steps = MoveTemp(Mind->StepsDown);
			Mind->StepsDown.Reset();
			for (const UGloamBodyAnim::FStepDown& Entry : Steps) { OnFootDown.Broadcast(Entry.bRight, Entry.At); }
		}
		StepShade(DeltaTime);
	}
	Super::TickComponent(DeltaTime, TickType, ThisTick);
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamBodyLocal
{
	AGloamWizard* HeroOf(const UWorld* World) { return Cast<AGloamWizard>(UGameplayStatics::GetPlayerPawn(World, 0)); }

	void BodyCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Hero = HeroOf(World);
		UGloamBody* Body = Hero ? Hero->GetBody() : nullptr;
		if (!Body || Args.IsEmpty()) { UE_LOG(LogGloam, Display, TEXT("Gloam.Body <SK_Name> [Staff|TwoHanded|Bow|Unarmed|Lurch|Knives|OneHanded|Shield|Barrel]; needs a hero with a skinned body")); return; }
		const int64 Stance = Args.Num() > 1 ? StaticEnum<EGloamStance>()->GetValueByNameString(Args[1]) : 0;
		const bool bDone = Body->Dress(FName(*Args[0]), Stance == INDEX_NONE ? EGloamStance::Staff : static_cast<EGloamStance>(Stance));
		UE_LOG(LogGloam, Display, TEXT("%s %s"), *Args[0], bDone ? TEXT("is worn") : TEXT("could not be worn"));
	}

	void HoldCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Hero = HeroOf(World);
		if (!Hero || !Hero->GetBody() || Args.IsEmpty()) { UE_LOG(LogGloam, Display, TEXT("Gloam.Hold <SM_HeldName|None> [left]")); return; }
		Hero->GetBody()->Hold(Args.Num() < 2, FName(*Args[0]));
	}

	// Inspect gear through the real close-up camera. This is intentionally
	// restricted to the disposable preview actor and never alters a save.
	void StageHoldCommand(const TArray<FString>& Args, UWorld* World)
	{
		AActor* Stage = UGameplayStatics::GetActorOfClass(World, AGloamHeroStage::StaticClass());
		UGloamBody* Model = Stage ? Stage->FindComponentByClass<UGloamBody>() : nullptr;
		if (!Model || Args.Num() != 2 || (Args[0] != TEXT("main") && Args[0] != TEXT("off")))
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.StageHold requires a live studio and main|off <item|SM_HeldName|None>"));
			return;
		}
		FName Requested(*Args[1]);
		if (!Requested.IsNone() && !Args[1].StartsWith(TEXT("SM_")))
		{
			const FGloamItemBase* Base = GloamRules::FindBase(Requested);
			if (!Base)
			{
				UE_LOG(LogGloam, Warning, TEXT("StageHold cannot find item %s"), *Requested.ToString());
				return;
			}
			FGloamItem Sample;
			Sample.Base = Requested;
			Sample.ItemLevel = 1;
			Sample.Rarity = EGloamRarity::Plain;
			Requested = GloamHdProps::Held(*Base, Sample);
		}
		Model->Hold(Args[0] == TEXT("main"), Requested);
	}

	// Sample the actual animated palms after an equipment switch. The
	// maul's shaft follows local +Z through the primary grip. A previous
	// weapon's fidget would leave the support hand far off that shaft.
	void StageGripCommand(const TArray<FString>& Args, UWorld* World)
	{
		AActor* Stage = UGameplayStatics::GetActorOfClass(World, AGloamHeroStage::StaticClass());
		UGloamBody* Model = Stage ? Stage->FindComponentByClass<UGloamBody>() : nullptr;
		const USkeletalMesh* Shape = Model ? Model->GetSkeletalMeshAsset() : nullptr;
		const UGloamBodyAnim* Mind = Model ? Cast<UGloamBodyAnim>(Model->GetAnimInstance()) : nullptr;
		if (!Shape || !Mind || Mind->GetHands() != EGloamHands::Maul)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.StageGrip requires a live studio and a maul"));
			return;
		}
		const FTransform Lead = Grip(Shape, true) * Model->GetSocketTransform(TEXT("hand_r"), RTS_Component);
		const FTransform Support = Grip(Shape, false) * Model->GetSocketTransform(TEXT("hand_l"), RTS_Component);
		const FVector Between = Lead.InverseTransformPosition(Support.GetTranslation());
		const bool bIdle = Mind->GetDrive().Layers.ContainsByPredicate([](const FGloamBodyLayer& Layer) { return Layer.bIdle; });
		UE_LOG(LogGloam, Display, TEXT("STUDIO SUPPORT hero %s distance %.3f spacing %.3f fidget %d"),
			*Shape->GetName(), Between.Size2D(), FMath::Abs(Between.Z), bIdle ? 1 : 0);
	}

	// Hit stop, to look at a pose or to see that nothing jumps afterwards.
	void FreezeCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Hero = HeroOf(World);
		if (Hero && Hero->GetBody()) { Hero->GetBody()->Freeze(Args.IsEmpty() ? 0.06f : FMath::Clamp(FCString::Atof(*Args[0]), 0.f, 0.3f)); }
	}

	// People in rows ahead of the hero, each doing what it does best and looking at him.
	void FiguresCommand(const TArray<FString>& Args, UWorld* World)
	{
		static TArray<TWeakObjectPtr<AActor>> Shown;
		for (const TWeakObjectPtr<AActor>& Entry : Shown) { if (Entry.IsValid()) { Entry->Destroy(); } }
		Shown.Reset();
		const AGloamWizard* Hero = HeroOf(World);
		const FString Which = Args.IsEmpty() ? FString(TEXT("new")) : Args[0].ToLower();
		if (!Hero || Which == TEXT("0")) { return; }
		// Right and Left null: whatever the figure carries by itself.
		struct FFigure { int32 Set; const TCHAR* Mesh; EGloamStance Stance; const TCHAR* Right; const TCHAR* Left; EGloamAct Acts[3]; float Height; };
		const FFigure Figures[] =
		{
			{ 0, TEXT("SK_Wizard"), EGloamStance::Staff, TEXT("SM_HeldLampstaff"), TEXT("SM_HeldTideGlobe"), { EGloamAct::CastOne, EGloamAct::CastBoth, EGloamAct::CastUp }, 1.f },
			{ 0, TEXT("SK_Bellwarden"), EGloamStance::TwoHanded, TEXT("SM_HeldClapperMaul"), TEXT("SM_HeldTowerPlate"), { EGloamAct::SwingA, EGloamAct::SwingB, EGloamAct::HeavySwing }, 1.f },
			{ 0, TEXT("SK_Harrier"), EGloamStance::Bow, TEXT("SM_HeldReelBow"), TEXT("SM_HeldBarbQuiver"), { EGloamAct::Shoot, EGloamAct::Volley, EGloamAct::Shoot }, 1.f },
			{ 0, TEXT("SK_Diver"), EGloamStance::Staff, TEXT("SM_DiverHarpoon"), TEXT("None"), { EGloamAct::Thrust, EGloamAct::Throw, EGloamAct::Thrust }, 1.f },
			{ 0, TEXT("SK_Cantor"), EGloamStance::Staff, TEXT("SM_CantorReed"), TEXT("None"), { EGloamAct::CastUp, EGloamAct::CastOne, EGloamAct::Shout }, 1.f },
			{ 0, TEXT("SK_Usher"), EGloamStance::TwoHanded, TEXT("SM_UsherMaul"), TEXT("None"), { EGloamAct::Slam, EGloamAct::HeavySwing, EGloamAct::Slam }, 1.f },
			{ 0, TEXT("SK_Chime"), EGloamStance::Unarmed, TEXT("SM_ChimeBell"), TEXT("None"), { EGloamAct::CastUp, EGloamAct::Shout, EGloamAct::CastUp }, 1.f },
			{ 0, TEXT("SK_Lampwright"), EGloamStance::Lurch, TEXT("None"), TEXT("None"), { EGloamAct::HeavySwing, EGloamAct::Shout, EGloamAct::Throw }, 1.8f },
			{ 1, TEXT("SK_Wickblade"), EGloamStance::Knives, TEXT("SM_HeldWickKnives"), TEXT("SM_HeldSnuffLamp"), { EGloamAct::CutA, EGloamAct::CrossCut, EGloamAct::KnifeFan }, 1.f },
			{ 1, TEXT("SK_Clockwright"), EGloamStance::OneHanded, TEXT("SM_HeldWindingKey"), TEXT("SM_HeldGearCase"), { EGloamAct::KeySwing, EGloamAct::Build, EGloamAct::Shoot }, 1.f },
			{ 1, TEXT("SK_Bailiff"), EGloamStance::Shield, nullptr, nullptr, { EGloamAct::ShieldBash, EGloamAct::SwingA, EGloamAct::Guard }, 1.f },
			{ 1, TEXT("SK_Priest"), EGloamStance::Staff, nullptr, nullptr, { EGloamAct::CastBoth, EGloamAct::CastUp, EGloamAct::Shout }, 1.f },
			{ 1, TEXT("SK_Runner"), EGloamStance::Barrel, nullptr, nullptr, { EGloamAct::CarryRun, EGloamAct::Throw, EGloamAct::CarryRun }, 1.f },
			{ 1, TEXT("SK_Choirmaster"), EGloamStance::Unarmed, nullptr, nullptr, { EGloamAct::Conduct, EGloamAct::CastUp, EGloamAct::Conduct }, 1.8f },
			{ 2, TEXT("SK_Orla"), EGloamStance::Unarmed, nullptr, nullptr, { EGloamAct::Talk, EGloamAct::Use, EGloamAct::Fidget }, 1.f },
			{ 2, TEXT("SK_Bram"), EGloamStance::Unarmed, nullptr, nullptr, { EGloamAct::Build, EGloamAct::Talk, EGloamAct::Cheer }, 1.f },
			{ 2, TEXT("SK_Pell"), EGloamStance::Unarmed, nullptr, nullptr, { EGloamAct::Crank, EGloamAct::Talk, EGloamAct::Cheer }, 1.f },
			{ 2, TEXT("SK_Marrow"), EGloamStance::Unarmed, nullptr, nullptr, { EGloamAct::Talk, EGloamAct::Kneel, EGloamAct::Fidget }, 1.f },
			{ 2, TEXT("SK_Tobit"), EGloamStance::Unarmed, nullptr, nullptr, { EGloamAct::Sit, EGloamAct::Sit, EGloamAct::Talk }, 1.f }
		};
		auto Wanted = [&Which](const FFigure& Entry)
		{
			return Which == TEXT("all") || (Which == TEXT("old") && Entry.Set == 0) || (Which == TEXT("new") && Entry.Set > 0)
				|| (Which == TEXT("folk") && Entry.Set == 2) || FString(Entry.Mesh).ToLower().Contains(Which);
		};
		int32 Many = 0;
		for (const FFigure& Entry : Figures) { if (Wanted(Entry)) { ++Many; } }
		if (Many == 0) { UE_LOG(LogGloam, Display, TEXT("Gloam.Figures [new|old|folk|all|part of a name|0]")); return; }
		const int32 Rows = Many > 9 ? 2 : 1, Per = FMath::DivideAndRoundUp(Many, Rows);

		const FVector Feet = Hero->GetActorLocation() - FVector(0.0, 0.0, Hero->GetSimpleCollisionHalfHeight());
		int32 Number = 0;
		for (const FFigure& Entry : Figures)
		{
			if (!Wanted(Entry)) { continue; }
			// The camera looks along yaw 45, so a line across it runs along yaw 135.
			const double Along = Number % Per - (Per - 1) * 0.5, Deep = 230.0 + 240.0 * (Number / Per);
			const FVector At = Feet + FRotator(0.0, 45.0, 0.0).Vector() * Deep + FRotator(0.0, 135.0, 0.0).Vector() * Along * 165.0;
			++Number;
			AActor* Stand = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FRotator(0.0, 225.0, 0.0), At));
			if (!Stand) { continue; }
			UGloamBody* Body = NewObject<UGloamBody>(Stand);
			Stand->SetRootComponent(Body);
			Body->SetWorldLocationAndRotation(At, FRotator(0.0, 225.0, 0.0));
			Body->RegisterComponent();
			if (!Body->Dress(FName(Entry.Mesh), Entry.Stance, Entry.Height)) { Stand->Destroy(); continue; }
			Body->SetWorldLocationAndRotation(At, FRotator(0.0, 135.0, 0.0));
			if (Entry.Right) { Body->Hold(true, FName(Entry.Right)); }
			if (Entry.Left) { Body->Hold(false, FName(Entry.Left)); }
			Body->LookAt(Hero);
			const TArray<EGloamAct> Acts(Entry.Acts, 3);
			FTimerHandle Again;
			World->GetTimerManager().SetTimer(Again, FTimerDelegate::CreateWeakLambda(Body, [Body, Acts, Turn = 0]() mutable
			{
				const EGloamAct What = Acts[Turn++ % Acts.Num()];
				const bool bLong = What == EGloamAct::Conduct || What == EGloamAct::Talk || What == EGloamAct::Sit || What == EGloamAct::Build || What == EGloamAct::Crank
					|| What == EGloamAct::CarryRun || What == EGloamAct::Guard || What == EGloamAct::Cheer || What == EGloamAct::Kneel;
				Body->Act(What, bLong ? 2.4f : 0.8f, 0.4f);
			}), 2.8f, true, 0.3f + 0.15f * Number);
			Shown.Add(Stand);
		}
		UE_LOG(LogGloam, Display, TEXT("%d figures. Gloam.Figures 0 sends them away."), Shown.Num());
	}

	// The sixty shapes of round four in the hands they were made for, eight figures at a time.
	void ArmsCommand(const TArray<FString>& Args, UWorld* World)
	{
		static TArray<TWeakObjectPtr<AActor>> Shown;
		for (const TWeakObjectPtr<AActor>& Entry : Shown) { if (Entry.IsValid()) { Entry->Destroy(); } }
		Shown.Reset();
		struct FWho { const TCHAR* Mesh; EGloamStance Stance; EGloamAct Act; };
		const FWho Everyone[] =
		{
			{ TEXT("SK_Wizard"), EGloamStance::Staff, EGloamAct::CastOne }, { TEXT("SK_Bellwarden"), EGloamStance::TwoHanded, EGloamAct::SwingA },
			{ TEXT("SK_Harrier"), EGloamStance::Bow, EGloamAct::Shoot }, { TEXT("SK_Wickblade"), EGloamStance::Knives, EGloamAct::CutA },
			{ TEXT("SK_Clockwright"), EGloamStance::OneHanded, EGloamAct::KeySwing }
		};
		const AGloamWizard* Hero = HeroOf(World);
		const int32 Who = Args.IsEmpty() ? INDEX_NONE : FCString::Atoi(*Args[0]) - 1;
		if (!Hero || Who < 0 || Who >= static_cast<int32>(UE_ARRAY_COUNT(Everyone))) { UE_LOG(LogGloam, Display, TEXT("Gloam.Arms <1..5 class> [Plain|Fine|Wondrous] [rarity]. 0 sends them away.")); return; }
		const FString Grade = Args.Num() > 1 ? Args[1] : FString(TEXT("Fine"));
		const int64 Sort = Args.Num() > 2 ? StaticEnum<EGloamRarity>()->GetValueByNameString(Args[2]) : static_cast<int64>(EGloamRarity::Gilded);
		const EGloamRarity Rarity = Sort == INDEX_NONE ? EGloamRarity::Gilded : static_cast<EGloamRarity>(Sort);
		constexpr int32 Weapons = 8, Others = 4, First = static_cast<int32>(UE_ARRAY_COUNT(HeldRows)) - 60;
		const FVector Feet = Hero->GetActorLocation() - FVector(0.0, 0.0, Hero->GetSimpleCollisionHalfHeight());
		for (int32 Number = 0; Number < Weapons; ++Number)
		{
			const FString Right = FString(HeldRows[First + Who * Weapons + Number].Mesh) + TEXT("_") + Grade + TEXT("_HD");
			const FString Left = FString(HeldRows[First + 40 + Who * Others + Number % Others].Mesh) + TEXT("_") + Grade + TEXT("_HD");
			const double Along = Number % Others - (Others - 1) * 0.5, Deep = 40.0 + 260.0 * (Number / Others);
			const FVector At = Feet + FRotator(0.0, 45.0, 0.0).Vector() * Deep + FRotator(0.0, 135.0, 0.0).Vector() * Along * 200.0;
			AActor* Stand = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FRotator(0.0, 225.0, 0.0), At));
			if (!Stand) { continue; }
			UGloamBody* Body = NewObject<UGloamBody>(Stand);
			Stand->SetRootComponent(Body);
			Body->RegisterComponent();
			if (!Body->Dress(FName(Everyone[Who].Mesh), Everyone[Who].Stance, 1.f)) { Stand->Destroy(); continue; }
			Body->SetWorldLocationAndRotation(At, FRotator(0.0, 135.0 + (Number % 2 ? 25.0 : -25.0), 0.0));
			Body->Hold(true, FName(*Right), Rarity);
			Body->Hold(false, FName(*Left), Rarity);
			FTimerHandle Again;
			World->GetTimerManager().SetTimer(Again, FTimerDelegate::CreateWeakLambda(Body, [Body, What = Everyone[Who].Act]() { Body->Act(What, 1.2f, 0.45f); }), 4.f, true, 4.f);
			Shown.Add(Stand);
			UE_LOG(LogGloam, Display, TEXT("Arms %d: %s and %s"), Number + 1, *Right, *Left);
		}
	}

	FAutoConsoleCommandWithWorldAndArgs ArmsConsole(TEXT("Gloam.Arms"), TEXT("The new weapons of a class in eight pairs of hands: Gloam.Arms <1..5> [Plain|Fine|Wondrous] [rarity]. 0 sends them away."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ArmsCommand));
	FAutoConsoleCommandWithWorldAndArgs BodyConsole(TEXT("Gloam.Body"), TEXT("Puts another skinned body on the hero: Gloam.Body <SK_Name> [stance]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BodyCommand));
	FAutoConsoleCommandWithWorldAndArgs HoldConsole(TEXT("Gloam.Hold"), TEXT("Puts something in the hero's hand: Gloam.Hold <SM_Name|None> [left]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&HoldCommand));
	FAutoConsoleCommandWithWorldAndArgs StageHoldConsole(TEXT("Gloam.StageHold"), TEXT("Inspect an item on the preview actor, main|off <item|SM_HeldName|None>."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&StageHoldCommand));
	FAutoConsoleCommandWithWorldAndArgs StageGripConsole(TEXT("Gloam.StageGrip"), TEXT("Measure the support hand on the preview maul."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&StageGripCommand));
	FAutoConsoleCommandWithWorldAndArgs FreezeConsole(TEXT("Gloam.Freeze"), TEXT("Holds the hero's pose as a heavy blow does: Gloam.Freeze [seconds]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FreezeCommand));
	FAutoConsoleCommandWithWorldAndArgs FiguresConsole(TEXT("Gloam.Figures"), TEXT("Lines up people ahead of the hero, acting: Gloam.Figures [new|old|folk|all|part of a name]. 0 sends them away."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FiguresCommand));
}
#endif

// ---------------------------------------------------------------- Tests

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFriendGripTest, "Gloamdelve.Bodies.CompanionGrips",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamFriendGripTest::RunTest(const FString& Parameters)
{
	using namespace GloamBodyLocal;
	const auto Check = [this](const TCHAR* Name, EWhere Where, EGloamHands Hands, const FVector& Shift, const FVector& Tip)
	{
		const FHeldRow* Row = FindHeld(FName(Name));
		if (!TestNotNull(Name, Row)) { return; }
		TestTrue(FString(Name) + TEXT(" uses the intended grip"), Row->Where == Where && Row->Hands == Hands);
		TestTrue(FString(Name) + TEXT(" holds the sculpted handle"), Row->Shift.Equals(Shift, .001));
		TestTrue(FString(Name) + TEXT(" has the sculpted tip"), Row->Tip.Equals(Tip, .001));
		const FString Detailed = FString(Name) + TEXT("_HD");
		TestTrue(Detailed + TEXT(" has a matching mount"), FindHeld(FName(*Detailed)) == Row);
		TestTrue(FString(Name) + TEXT(" available"), FPackageName::DoesPackageExist(FString(TEXT("/Game/Meshes/")) + Name));
		TestTrue(Detailed + TEXT(" available"), FPackageName::DoesPackageExist(FString(TEXT("/Game/Meshes/")) + Detailed));
	};
	Check(TEXT("SM_WennaDoor"), EWhere::LeftHand, EGloamHands::Count, FVector(9.4, 0., 0.), FVector(8., 0., 0.));
	Check(TEXT("SM_WennaKnocker"), EWhere::RightHand, EGloamHands::Shield, FVector(0., 0., 13.), FVector(0., 0., 44.));
	Check(TEXT("SM_IsoltHarpoon"), EWhere::RightHand, EGloamHands::Spear, FVector::ZeroVector, FVector(0., 0., 123.));
	Check(TEXT("SM_CorvinPole"), EWhere::RightHand, EGloamHands::Staff, FVector::ZeroVector, FVector(22.5, 0., 64.));
	TestTrue(TEXT("Isolt can throw the spear"), FPackageName::DoesPackageExist(TEXT("/Game/Bodies/Clips/A_Spear_Throw")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamOffhandMountTest, "Gloamdelve.Bodies.OffhandMounts",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamOffhandMountTest::RunTest(const FString& Parameters)
{
	using namespace GloamBodyLocal;
	const FName Staff(TEXT("SM_HeldLampstaff_Plain")), Key(TEXT("SM_HeldWindingKey"));
	const FName Paired[] = { TEXT("SM_HeldReelBow_Fine_HD"), TEXT("SM_HeldBriarBow"), TEXT("SM_HeldClapperMaul"),
		TEXT("SM_HeldWickKnives"), TEXT("SM_HeldWickKnives_Plain"), TEXT("SM_HeldHarpoonGun"),
		TEXT("SM_HeldBoatPike"), TEXT("SM_RunnerBarrel") };
	for (FName Id : { FName(TEXT("SM_HeldFogChime")), FName(TEXT("SM_HeldBeaconVane")), FName(TEXT("SM_HeldEmberCage")),
		FName(TEXT("SM_HeldReefHarp")), FName(TEXT("SM_HeldHailglass")), FName(TEXT("SM_HeldFerryLedger")) })
	{
		const FHeldRow* Relic = FindHeld(Id);
		TestTrue(Id.ToString() + TEXT(" uses a free palm"), Relic && Relic->Where == EWhere::LeftPalm);
		TestFalse(TEXT("Staff to key keeps a free hand"), NeedsRehang(Id, Staff, Key));
		for (FName Weapon : Paired)
		{
			TestTrue(Weapon.ToString() + TEXT(" leaves the left grip clear"), BeltInstead(Relic, FindHeld(Weapon)));
			TestTrue(TEXT("Weapon change stows the item"), NeedsRehang(Id, Staff, Weapon));
			TestTrue(TEXT("Removing a weapon releases the palm"), NeedsRehang(Id, Weapon, NAME_None));
			TestTrue(TEXT("Weapon change restores the item"), NeedsRehang(Id, Weapon, Key));
			TestFalse(TEXT("Consecutive two-hand weapons retain the belt mount"), NeedsRehang(Id, Weapon, Paired[0]));
		}
	}
	for (const TCHAR* Id : { TEXT("FogChime"), TEXT("EmberCage"), TEXT("MoonTarge"), TEXT("BeaconVane"), TEXT("Hailglass"), TEXT("ReefHarp") })
	{
		const FGloamItemBase* Base = GloamRules::FindBase(FName(Id));
		if (!TestNotNull(Id, Base)) { continue; }
		for (EGloamRarity Rarity : { EGloamRarity::Plain, EGloamRarity::Gilded, EGloamRarity::Abyssal })
		{
			FGloamItem Sample;
			Sample.Base = FName(Id);
			Sample.Rarity = Rarity;
			Sample.ItemLevel = 1;
			const FName ShownMesh = GloamHdProps::Held(*Base, Sample);
			TestEqual(FString(Id) + TEXT(" equips its own sculpt"), GloamHdProps::Plain(ShownMesh), FName(*(FString(TEXT("SM_Held")) + Id)));
		}
	}
	for (const EGloamStance Pose : { EGloamStance::Staff, EGloamStance::TwoHanded, EGloamStance::Bow, EGloamStance::Knives, EGloamStance::OneHanded })
	{
		const bool bRight = Pose == EGloamStance::OneHanded || Pose == EGloamStance::TwoHanded;
		for (const FHeldRow& Item : HeldRows)
		{
			if (Item.Where != EWhere::LeftPalm) { continue; }
			const FTransform Seat = BeltPose(Pose, Item);
			const FVector At = Seat.GetLocation();
			TestTrue(FString(Item.Mesh) + TEXT(" behind the lantern"), (bRight ? At.X : -At.X) >= 20. && At.Y < -6.);
			if (Item.Stow == EBeltStyle::Pendant)
			{
				TestTrue(FString(Item.Mesh) + TEXT(" hangs below its hook"), Seat.TransformPosition(Item.Tip).Z < At.Z - 8.);
			}
			else
			{
				TestTrue(FString(Item.Mesh) + TEXT(" stays upright"), Seat.TransformVector(FVector::UpVector).Z > .89);
			}
		}
	}
	const FName Shield(TEXT("SM_HeldMoonTarge"));
	const FHeldRow* Plate = FindHeld(Shield);
	TestTrue(TEXT("Moon Targe has forearm straps"), Plate && Plate->Where == EWhere::Forearm);
	TestFalse(TEXT("Shield remains strapped on"), NeedsRehang(Shield, Staff, Paired[2]));
	TestFalse(TEXT("A quiver never occupies the grip"), NeedsRehang(TEXT("SM_HeldBarbQuiver"), Staff, Paired[0]));
	TestFalse(TEXT("An empty accessory slot is left alone"), NeedsRehang(NAME_None, Staff, Paired[2]));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBowstringTest, "Gloamdelve.Bodies.Bowstrings",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamBowstringTest::RunTest(const FString& Parameters)
{
	using namespace GloamBowLocal;
	for (const TCHAR* Package : {TEXT("/Game/Meshes/SM_FxBeam"), TEXT("/Game/Fx/M_FxBeam"), TEXT("/Game/Materials/MI_Linen")})
	{
		TestTrue(Package, FPackageName::DoesPackageExist(Package));
	}
	TSet<FName> Models;
	for (const FTie& Tie : Symmetric) { Models.Add(FName(Tie.Name)); }
	TestEqual(TEXT("Unique expansion bow anchors"), Models.Num(), 94);
	Models.Add(TEXT("SM_HeldReelBow"));
	Models.Add(TEXT("SM_HeldRibBow_Fine_HD"));
	Models.Add(TEXT("SM_HeldHarpBow_Plain"));
	for (FName Id : Models)
	{
		FProfile Shape;
		TestTrue(Id.ToString(), Profile(Id, Shape));
		TestTrue(TEXT("Anchors bracket the arrow"), Shape.High.Z > 50. && Shape.Low.Z < -45.);
		const FVector At(Shape.Nock.X < 0. ? -38. : 38., -16., 1.25);
		const FTransform Turn = Roll(Shape.Pivot, Shape.Nock, At, 1.);
		TestTrue(TEXT("Riser stays in the palm"), Turn.TransformPosition(Shape.Pivot).Equals(Shape.Pivot, .001));
		TestTrue(TEXT("Bow rolls into line with the arrow"), FMath::Abs(Turn.InverseTransformPosition(At).Y) < .001);
		for (const FVector& End : {Shape.Low, Shape.High})
		{
			const FVector Point = Turn.TransformPosition(End);
			const FTransform Line = Strand(Point, At, 1.);
			TestTrue(TEXT("String tied to limb"), Line.TransformPosition(FVector(-50., 0., 0.)).Equals(Point, .001));
			TestTrue(TEXT("String tied to nock"), Line.TransformPosition(FVector(50., 0., 0.)).Equals(At, .001));
		}
	}
	FProfile Other;
	TestFalse(TEXT("Quivers have no drawn string"), Profile(TEXT("SM_HeldBarbQuiver"), Other));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBodyPeopleTest, "Gloamdelve.Bodies.People",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamBodyPeopleTest::RunTest(const FString& Parameters)
{
	using namespace GloamBodyLocal;
	const TCHAR* const Everybody[] =
	{
		TEXT("SK_Wizard"), TEXT("SK_Bellwarden"), TEXT("SK_Harrier"), TEXT("SK_Wickblade"), TEXT("SK_Clockwright"), TEXT("SK_Diver"), TEXT("SK_Cantor"),
		TEXT("SK_Usher"), TEXT("SK_Chime"), TEXT("SK_Lampwright"), TEXT("SK_Bailiff"), TEXT("SK_Priest"), TEXT("SK_Runner"), TEXT("SK_Choirmaster"),
		TEXT("SK_Orla"), TEXT("SK_Bram"), TEXT("SK_Pell"), TEXT("SK_Marrow"), TEXT("SK_Tobit")
	};
	for (const TCHAR* Name : Everybody) { TestTrue(FString::Printf(TEXT("Body %s is there"), Name), FPackageName::DoesPackageExist(FString(TEXT("/Game/Bodies/")) + Name)); }
	for (const FCarryRow& Row : CarryRows)
	{
		TestTrue(FString::Printf(TEXT("%s knows how to hold %s"), Row.Body, Row.Right), FindHeld(FName(Row.Right)) != nullptr);
		if (Row.Left) { TestTrue(FString::Printf(TEXT("%s knows how to hold %s"), Row.Body, Row.Left), FindHeld(FName(Row.Left)) != nullptr); }
	}
	TestTrue(TEXT("Ferry ledger shares the logbook seat"), FindHeld(TEXT("SM_HeldFerryLedger")) == FindHeld(TEXT("SM_HeldLogbook")));
	TestTrue(TEXT("Gull glove shares the horn seat"), FindHeld(TEXT("SM_HeldGullGlove")) == FindHeld(TEXT("SM_HeldHuntersHorn")));
	const auto CheckHandle = [this](FName Id)
	{
		const FName Family = GloamVigil::Fitting(Id);
		if (Family != TEXT("ReelBow") && Family != TEXT("WickKnives")) { return; }
		const bool bBow = Family == TEXT("ReelBow");
		const FVector Shift = bBow ? FVector(-9., 0., 0.) : FVector(0., 0., 20.);
		for (const TCHAR* Grade : {TEXT(""), TEXT("_Plain"), TEXT("_Fine_HD"), TEXT("_Wondrous")})
		{
			const FString Name = TEXT("SM_Held") + Id.ToString() + Grade;
			const FTransform Grip = GloamGrip::OnPalm(FName(*Name), Shift);
			const FHeldRow* Row = FindHeld(FName(*Name));
			TestTrue(Name + TEXT(" is in the correct hand"), Row && Row->Where == (bBow ? EWhere::LeftHand : EWhere::RightHand));
			if (Family == Id)
			{
				TestTrue(Name + TEXT(" keeps its original grip"), Grip.Equals(FTransform(FQuat::Identity, Shift)));
			}
			else if (bBow)
			{
				TestTrue(Name + TEXT(" seats the riser on the palm"), Grip.GetTranslation().IsNearlyZero());
				TestTrue(Name + TEXT(" turns the bowstring toward the archer"), Grip.TransformVector(FVector::ForwardVector).X < -.95);
			}
			else
			{
				TestTrue(Name + TEXT(" centers the hand on the knife hilt"), Grip.GetTranslation().Equals(FVector(0., 0., 9.)));
			}
		}
	};
	for (const TCHAR* Id : {TEXT("RoseRecurve"), TEXT("YewLongbow"), TEXT("FoxgloveBow"), TEXT("SurgeFangs"), TEXT("FlashBlades"), TEXT("SkyShears")})
	{
		CheckHandle(FName(Id));
	}
	// Validate the actual class route, including fallback mounts for all the local smiths' arms.
	TSet<FName> Playable;
	for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
	{
		const EGloamHeroClass Which = static_cast<EGloamHeroClass>(i);
		FName Figure;
		EGloamStance Stance;
		AGloamWizard::FigureOf(Which, Figure, Stance);
		Playable.Add(Figure);
		TestTrue(FString::Printf(TEXT("Playable body %s"), *Figure.ToString()),
			FPackageName::DoesPackageExist(TEXT("/Game/Bodies/") + Figure.ToString()));
		const auto CheckGrip = [this, Figure, Stance, &CheckHandle](FName Base)
		{
			CheckHandle(Base);
			const FString Name = TEXT("SM_Held") + Base.ToString();
			const FHeldRow* Row = FindHeld(FName(*Name));
			TestTrue(FString::Printf(TEXT("%s can wield %s in its stance"), *Figure.ToString(), *Name), Row && Row->Hands == HandsOf(Stance));
		};
		CheckGrip(GloamRules::Class(Which).StartWeapon);
		if (GloamReach::Is(Which))
		{
			const GloamReach::FCrew& Crew = GloamReach::Crew(Which);
			for (int32 j = 1; j < 9; ++j) { CheckGrip(FName(Crew.Gear[j])); }
		}
	}
	TestEqual(TEXT("One distinct playable body per class"), Playable.Num(), GloamCount<EGloamHeroClass>());
	// Every stance the game can ask for ends in hands of its own or in bare ones.
	for (int32 i = 0; i < static_cast<int32>(EGloamStance::Count); ++i)
	{
		TestTrue(FString::Printf(TEXT("Stance %d has hands"), i), HandsOf(static_cast<EGloamStance>(i)) < EGloamHands::Count);
	}
	return true;
}
#endif
