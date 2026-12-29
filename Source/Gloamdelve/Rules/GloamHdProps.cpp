#include "GloamHdProps.h"

#include "Gloamdelve.h"
#include "GloamQuality.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "GloamRules.h"
#include "Rules/GloamArmouryLooks.h"
#include "World/GloamUsable.h"

namespace GloamHdPropsLocal
{
	TAutoConsoleVariable<int32> PropSwitch(TEXT("Gloam.Look.HdProps"), 1,
		TEXT("1: detailed chests, weapons and things, shaped by their rarity. 0: the simple ones. For what is dressed from now on"));

	const TCHAR* const GradeNames[] = { TEXT("Plain"), TEXT("Etched"), TEXT("Gilded"), TEXT("Moonlit"), TEXT("Storied"), TEXT("Matched"), TEXT("Abyssal") };

	const TCHAR* const HeldGrades[] = { TEXT("Plain"), TEXT("Fine"), TEXT("Wondrous") };

	// The shapes of a base, without SM_Held. The sixtieth, HandBell, waits: the bellwarden needs both hands for the maul. "" is the shape it had before, in its seven grades.
	struct FShapeRow
	{
		const TCHAR* Base;
		const TCHAR* Shapes[3];
	};
	const FShapeRow ShapeRows[] =
	{
		{ TEXT("HarbourCrook"),   { TEXT("TideCrook"),       TEXT("NautilusStaff"),   nullptr } },
		{ TEXT("PrismFan"),       { TEXT("LensWand"),        TEXT("OrreryStaff"),     nullptr } },
		{ TEXT("NeedleWand"),     { TEXT("QuillWand"),       TEXT("ChainedAlmanac"),  nullptr } },
		{ TEXT("MothLantern"),    { TEXT("LanternPole"),     TEXT("CagedMoon"),       nullptr } },
		{ TEXT("PierPike"),       { TEXT("TollPole"),        TEXT("WardenOar"),       nullptr } },
		{ TEXT("TideFlail"),      { TEXT("GrapnelAnchor"),   TEXT("GongStaff"),       nullptr } },
		{ TEXT("PairedClappers"), { TEXT("BollardClub"),     TEXT("RudderCleaver"),   nullptr } },
		{ TEXT("CapstanSledge"),  { TEXT("CapstanMaul"),     TEXT("PileMaul"),        nullptr } },
		{ TEXT("LongArbalest"),   { TEXT("JawArbalest"),     TEXT("ReelLancer"),      nullptr } },
		{ TEXT("ScatterBow"),     { TEXT("BellmouthGun"),    TEXT("HarpBow"),         nullptr } },
		{ TEXT("HomingGaff"),     { TEXT("FloatSling"),      TEXT("EelWhip"),         nullptr } },
		{ TEXT("ReelRepeater"),   { TEXT("RatchetRepeater"), TEXT("RibBow"),          nullptr } },
		{ TEXT("LongTaper"),      { TEXT("CandleSword"),     TEXT("SawfishBlade"),    nullptr } },
		{ TEXT("ReapingSickles"), { TEXT("TideSickle"),      TEXT("StevedoreHook"),   nullptr } },
		{ TEXT("PaperRazors"),    { TEXT("WickFan"),         TEXT("TrimmerShears"),   nullptr } },
		{ TEXT("ChainLamps"),     { TEXT("HaloRing"),        TEXT("TallowPunch"),     nullptr } },
		{ TEXT("BoilerMortar"),   { TEXT("DrumRiveter"),     TEXT("AugerDrill"),      nullptr } },
		{ TEXT("SparkWelder"),    { TEXT("CoilRod"),         TEXT("SprocketSaw"),     nullptr } },
		{ TEXT("SprungSlinger"),  { TEXT("SpringGlove"),     TEXT("PendulumMace"),    nullptr } },
		{ TEXT("ForemansBaton"),  { TEXT("JawWrench"),       TEXT("WardCleaver"),     nullptr } },
		{ TEXT("HandLens"),       { TEXT(""),                TEXT("Astrolabe"),       nullptr } },
		{ TEXT("TideGlobe"),      { TEXT(""),                TEXT("PocketOrrery"),    nullptr } },
		{ TEXT("WeatherGlass"),   { TEXT("BottledStorm"),    TEXT("TideMirror"),      nullptr } },
		{ TEXT("HarbourDoor"),    { TEXT("HullShield"),      TEXT("PortholeShield"),  nullptr } },
		{ TEXT("SpikedFender"),   { TEXT("ScallopShield"),   TEXT(""),                nullptr } },
		{ TEXT("GullGlove"),      { TEXT("GullGlove"),       TEXT("FloatNet"),        TEXT("Spyglass") } },
		{ TEXT("FerryLedger"),    { TEXT("FerryLedger"),     nullptr,                 nullptr } },
		{ TEXT("OiledQuiver"),    { TEXT("BoltCase"),        TEXT("SignalFlags"),     nullptr } },
		{ TEXT("MirrorDirk"),     { TEXT("MirrorBuckler"),   TEXT("SnufferCone"),     nullptr } },
		{ TEXT("SmokePouch"),     { TEXT("Censer"),          TEXT("MatchBandolier"),  nullptr } },
		{ TEXT("SpareBoiler"),    { TEXT("BoilerPack"),      TEXT("HelperArm"),       nullptr } },
		{ TEXT("MagnetBoard"),    { TEXT("CogBuckler"),      TEXT("Metronome"),       nullptr } },
		// Version 6: one shape each.
		{ TEXT("DriftCrook"),        { TEXT("DriftCrook"), nullptr, nullptr } },
		{ TEXT("SwingLamp"),         { TEXT("SwingLamp"), nullptr, nullptr } },
		{ TEXT("FogCenser"),         { TEXT("FogCenser"), nullptr, nullptr } },
		{ TEXT("BeaconFlail"),       { TEXT("BeaconFlail"), nullptr, nullptr } },
		{ TEXT("DeckBell"),          { TEXT("DeckBell"), nullptr, nullptr } },
		{ TEXT("TideGong"),          { TEXT("TideGong"), nullptr, nullptr } },
		{ TEXT("WaterHarp"),         { TEXT("WaterHarp"), nullptr, nullptr } },
		{ TEXT("SoundingPole"),      { TEXT("SoundingPole"), nullptr, nullptr } },
		{ TEXT("BoatPike"),          { TEXT("BoatPike"), nullptr, nullptr } },
		{ TEXT("HeronLance"),        { TEXT("HeronLance"), nullptr, nullptr } },
		{ TEXT("EelFork"),           { TEXT("EelFork"), nullptr, nullptr } },
		{ TEXT("SignalPole"),        { TEXT("SignalPole"), nullptr, nullptr } },
		{ TEXT("PileDriver"),        { TEXT("PileDriver"), nullptr, nullptr } },
		{ TEXT("MooringStone"),      { TEXT("MooringStone"), nullptr, nullptr } },
		{ TEXT("GrapnelChain"),      { TEXT("GrapnelChain"), nullptr, nullptr } },
		{ TEXT("LongGaff"),          { TEXT("LongGaff"), nullptr, nullptr } },
		{ TEXT("WeightedNet"),       { TEXT("WeightedNet"), nullptr, nullptr } },
		{ TEXT("WhaleboneSabre"),    { TEXT("WhaleboneSabre"), nullptr, nullptr } },
		{ TEXT("RudderBlade"),       { TEXT("RudderBlade"), nullptr, nullptr } },
		{ TEXT("RibSaw"),            { TEXT("RibSaw"), nullptr, nullptr } },
		{ TEXT("GalleyCleavers"),    { TEXT("GalleyCleavers"), nullptr, nullptr } },
		{ TEXT("BoilerFists"),       { TEXT("BoilerFists"), nullptr, nullptr } },
		{ TEXT("PistonGloves"),      { TEXT("PistonGloves"), nullptr, nullptr } },
		{ TEXT("ShellClaws"),        { TEXT("ShellClaws"), nullptr, nullptr } },
		{ TEXT("BellowsGun"),        { TEXT("BellowsGun"), nullptr, nullptr } },
		{ TEXT("GullFans"),          { TEXT("GullFans"), nullptr, nullptr } },
		{ TEXT("SailShears"),        { TEXT("SailShears"), nullptr, nullptr } },
		{ TEXT("CuttingWheel"),      { TEXT("CuttingWheel"), nullptr, nullptr } },
		{ TEXT("HatchDoor"),         { TEXT("HatchDoor"), nullptr, nullptr } },
		{ TEXT("MirrorPlate"),       { TEXT("MirrorPlate"), nullptr, nullptr } },
		{ TEXT("StarDisc"),          { TEXT("StarDisc"), nullptr, nullptr } },
		{ TEXT("StormWhistle"),      { TEXT("StormWhistle"), nullptr, nullptr } },
		{ TEXT("PsalmSlate"),        { TEXT("PsalmSlate"), nullptr, nullptr } },
		{ TEXT("JarOfEels"),         { TEXT("JarOfEels"), nullptr, nullptr } },
		{ TEXT("EmberBox"),          { TEXT("EmberBox"), nullptr, nullptr } },
		{ TEXT("MoonCandle"),        { TEXT("MoonCandle"), nullptr, nullptr } },
		{ TEXT("SpareBlade"),        { TEXT("SpareBlade"), nullptr, nullptr } },
		{ TEXT("PowderHorn"),        { TEXT("PowderHorn"), nullptr, nullptr } },
		{ TEXT("BrassRat"),          { TEXT("BrassRat"), nullptr, nullptr } },
		{ TEXT("SpringArm"),         { TEXT("SpringArm"), nullptr, nullptr } },
		{ TEXT("RibBow"),            { TEXT("RibBow"), nullptr, nullptr } },
		{ TEXT("HarpBow"),           { TEXT("HarpBow"), nullptr, nullptr } },
		{ TEXT("Spyglass"),          { TEXT("Spyglass"), nullptr, nullptr } },
	};

	const FShapeRow* ShapesOf(FName Base)
	{
		static const TMap<FName, const FShapeRow*> Rows = []()
		{
			TMap<FName, const FShapeRow*> Made;
			for (const FShapeRow& Row : ShapeRows) { Made.Add(FName(Row.Base), &Row); }
			return Made;
		}();
		const FShapeRow* const* Found = Rows.Find(Base);
		return Found ? *Found : nullptr;
	}

	int32 HeldGradeOf(EGloamRarity Rarity)
	{
		const int32 Rank = GloamRarityRank(Rarity);
		return Rank >= GloamRarityRank(EGloamRarity::Storied) ? 2 : (Rank >= GloamRarityRank(EGloamRarity::Gilded) ? 1 : 0);
	}

	// Asks the disk once for each name.
	bool IsMade(const FString& Name)
	{
		static TMap<FString, bool> Known;
		if (const bool* Before = Known.Find(Name)) { return *Before; }
		return Known.Add(Name, FPackageName::DoesPackageExist(TEXT("/Game/Meshes/") + Name));
	}

	// The great armoury: its forty shapes are drawn (Ahead/V6/arms), one for each base in three grades. True once they are imported.
	bool HasOwnShape(const FGloamItemBase& Base)
	{
		return !Base.HeldMesh.IsNone() && GloamArmouryLooks::Older(Base.Id) != Base.Id && IsMade(Base.HeldMesh.ToString() + TEXT("_Plain"));
	}

	// The shape of the base, or that of an older one as long as its own was never made.
	FName HeldOrOlder(const FGloamItemBase& Base)
	{
		const FName Older = Base.HeldMesh.IsNone() ? Base.Id : GloamArmouryLooks::Older(Base.Id);
		if (Older == Base.Id || IsMade(Base.HeldMesh.ToString())) { return Base.HeldMesh; }
		const FGloamItemBase* Row = GloamRules::FindBase(Older);
		return Row ? Row->HeldMesh : Base.HeldMesh;
	}

	struct FPropNames
	{
		TSet<FName> Listed;                         // every piece of the list, with its ending
		TSet<FName> Asked;                          // the same without the ending: what Find is asked for
		TMap<FName, FName> OldOf;                   // SM_SeaChest_Abyssal -> SM_SeaChest
	};

	const FPropNames& PropNames()
	{
		static const FPropNames Names = []()
		{
			FPropNames Made;
			TArray<FString> All;
#define GLOAM_MESH(MeshName, SizeX, SizeY, SizeZ, PivotAt, StandIn, MainMat, Collision) All.Add(TEXT(#MeshName));
#include "GloamMeshListHdProps.inl"
#include "GloamMeshListFoes4Hd.inl"
#include "GloamMeshListHdLandsProps.inl"
#include "GloamMeshListArt4bHd.inl"
#include "GloamMeshListHomeThingsHd.inl"
#undef GLOAM_MESH
			for (FString Name : All)
			{
				Made.Listed.Add(FName(*Name));
				if (!Name.RemoveFromEnd(TEXT("_HD"), ESearchCase::CaseSensitive)) { Name.RemoveFromEnd(TEXT("_LT"), ESearchCase::CaseSensitive); }
				Made.Asked.Add(FName(*Name));
				for (const TCHAR* Grade : GradeNames)
				{
					FString Old = Name;
					if (Old.RemoveFromEnd(FString(TEXT("_")) + Grade, ESearchCase::CaseSensitive)) { Made.OldOf.Add(FName(*Name), FName(*Old)); }
				}
			}
			return Made;
		}();
		return Names;
	}

	// Null when it is not listed or was never imported. Asks the disk once for each name.
	UStaticMesh* Version(FName Any, const TCHAR* Ending, TMap<FName, TObjectPtr<UStaticMesh>>& Cache)
	{
		const FName Name(*(Any.ToString() + Ending));
		if (!PropNames().Listed.Contains(Name)) { return nullptr; }
		if (const TObjectPtr<UStaticMesh>* Known = Cache.Find(Name)) { return Known->Get(); }
		const FString Package = TEXT("/Game/Meshes/") + Name.ToString();
		UStaticMesh* Found = nullptr;
		if (FPackageName::DoesPackageExist(Package))
		{
			Found = LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name.ToString()), nullptr, LOAD_NoWarn | LOAD_Quiet);
		}
		Cache.Add(Name, Found);
		return Found;
	}
}

bool GloamHdProps::IsOn()
{
	return GloamHdPropsLocal::PropSwitch.GetValueOnGameThread() != 0;
}

FString GloamHdProps::GradeName(EGloamRarity Rarity)
{
	return StaticEnum<EGloamRarity>()->GetNameStringByValue(static_cast<int64>(Rarity));
}

FName GloamHdProps::Graded(FName Old, const FString& Grade)
{
	if (Old.IsNone() || !IsOn()) { return Old; }
	const FName Wanted(*(Old.ToString() + TEXT("_") + Grade));
	return GloamHdPropsLocal::PropNames().OldOf.Contains(Wanted) ? Wanted : Old;
}

FName GloamHdProps::Graded(FName Old, EGloamRarity Rarity)
{
	return Graded(Old, GradeName(Rarity));
}

FName GloamHdProps::Plain(FName Any)
{
	const FName* Old = GloamHdPropsLocal::PropNames().OldOf.Find(Any);
	return Old ? *Old : Any;
}

UStaticMesh* GloamHdProps::Mesh(FName Any, TMap<FName, TObjectPtr<UStaticMesh>>& Cache)
{
	using namespace GloamHdPropsLocal;
	if (!IsOn() || !PropNames().Asked.Contains(Any)) { return nullptr; }
	const bool bLight = GloamQuality::Level() == GloamQuality::Small;
	// Parts of foes have no _LT: for them the plain name is the light version.
	if (bLight && !PropNames().Listed.Contains(FName(*(Any.ToString() + TEXT("_LT"))))) { return nullptr; }
	if (UStaticMesh* Wanted = Version(Any, bLight ? TEXT("_LT") : TEXT("_HD"), Cache)) { return Wanted; }
	return Version(Any, bLight ? TEXT("_HD") : TEXT("_LT"), Cache);          // if only one sort was imported, it serves for all levels
}

FName GloamHdProps::Held(const FGloamItemBase& Base, const FGloamItem& Item)
{
	using namespace GloamHdPropsLocal;
	const FName Before = Graded(HeldOrOlder(Base), Item.Rarity);
	const FShapeRow* Row = IsOn() ? ShapesOf(Base.Id) : nullptr;
	const TConstArrayView<const TCHAR*> Lent = IsOn() ? GloamArmouryLooks::Shapes(Base.Id) : TConstArrayView<const TCHAR*>();
	const bool bOwn = IsOn() && !Row && HasOwnShape(Base);
	if (!Row && !bOwn && Lent.Num() == 0) { return Before; }
	int32 Count = Row ? 0 : Lent.Num();
	while (Row && Count < static_cast<int32>(UE_ARRAY_COUNT(Row->Shapes)) && Row->Shapes[Count]) { ++Count; }
	const uint32 Number = Item.Id.A ^ Item.Id.B ^ Item.Id.C ^ Item.Id.D;
	const int32 Which = static_cast<int32>((Number ^ (Number >> 16)) % static_cast<uint32>(FMath::Max(Count, 1)));
	const FString Shape = bOwn ? Base.Id.ToString() : FString(Row ? Row->Shapes[Which] : Lent[Which]);
	if (Shape.IsEmpty()) { return Before; }
	const FString Name = FString::Printf(TEXT("SM_Held%s_%s"), *Shape, HeldGrades[HeldGradeOf(Item.Rarity)]);
	if (GloamQuality::Level() != GloamQuality::Small && IsMade(Name + TEXT("_HD"))) { return FName(*(Name + TEXT("_HD"))); }
	return IsMade(Name) ? FName(*Name) : Before;
}

FName GloamHdProps::HeldKind(FName Any)
{
	FString Name = Any.ToString();
	if (!Name.StartsWith(TEXT("SM_Held"))) { return Any; }
	Name.RemoveFromEnd(TEXT("_HD"), ESearchCase::CaseSensitive);
	for (const TCHAR* Grade : GloamHdPropsLocal::HeldGrades)
	{
		if (Name.RemoveFromEnd(FString(TEXT("_")) + Grade, ESearchCase::CaseSensitive)) { return FName(*Name); }
	}
	return Any;
}

void GloamHdProps::Gild(UStaticMeshComponent* Part, EGloamRarity Rarity)
{
	const UStaticMesh* Shape = Part ? Part->GetStaticMesh() : nullptr;
	if (!Shape || HeldKind(Shape->GetFName()) == Shape->GetFName()) { return; }
	const TArray<FStaticMaterial>& Slots = Shape->GetStaticMaterials();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FString Slot = Slots[Index].MaterialSlotName.ToString();
		const TCHAR* Sort = Slot.StartsWith(TEXT("Trim_")) ? TEXT("MI_Trim_") : (Slot.StartsWith(TEXT("Heart_")) ? TEXT("MI_Heart_") : nullptr);
		if (!Sort) { continue; }
		const FString Name = Sort + GradeName(Rarity);
		const FString Package = TEXT("/Game/Materials/") + Name;
		if (!FPackageName::DoesPackageExist(Package)) { continue; }
		if (UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet)) { Part->SetMaterial(Index, Skin); }
	}
}

FLinearColor GloamHdProps::ChestLight(const FString& Grade, const FLinearColor& Usual)
{
	if (!IsOn()) { return Usual; }
	if (Grade == TEXT("Etched"))  { return FLinearColor(0.20f, 0.90f, 0.48f); }
	if (Grade == TEXT("Gilded"))  { return FLinearColor(1.00f, 0.74f, 0.24f); }
	if (Grade == TEXT("Moonlit")) { return FLinearColor(0.62f, 0.32f, 1.00f); }
	if (Grade == TEXT("Storied")) { return FLinearColor(1.00f, 0.42f, 0.12f); }
	if (Grade == TEXT("Matched")) { return FLinearColor(0.18f, 0.56f, 1.00f); }
	if (Grade == TEXT("Abyssal")) { return FLinearColor(1.00f, 0.10f, 0.14f); }
	return Usual;
}

// ---------------------------------------------------------------- Trying it out

#if !UE_BUILD_SHIPPING
namespace GloamHdPropsLocal
{
	void ShowChests(const TArray<FString>& Args, UWorld* World)
	{
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* Hero = Player ? Player->GetPawn() : nullptr;
		if (!Hero) { return; }
		const FRotator Turn(0.f, GloamConst::CameraYaw + 180.f, 0.f);
		const FVector Ahead = Turn.Vector(), Side = FRotationMatrix(Turn).GetUnitAxis(EAxis::Y);
		const FVector Middle(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(GradeNames)); ++Index)
		{
			const FVector At = Middle - Ahead * (Index % 2 ? 330.0 : 160.0) + Side * (170.0 * (Index - 3));
			AGloamUsable* Chest = World->SpawnActor<AGloamUsable>(AGloamUsable::StaticClass(), At, Turn, Params);
			if (!Chest) { continue; }
			Chest->Configure(EGloamUsable::SeaChest);
			Chest->DressChest(GradeNames[Index]);
			Chest->SetReady(false);
			Chest->SetLight(GloamHdProps::ChestLight(GradeNames[Index], FLinearColor(1.f, 0.62f, 0.28f)), 25.f, 600.f);
			if (Args.Num() > 0) { Chest->OpenLid(); }
		}
	}

	FAutoConsoleCommandWithWorldAndArgs ShowChestsCommand(TEXT("Gloam.ShowChests"),
		TEXT("Stands the seven chests behind the hero, to look at: Gloam.ShowChests [open]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShowChests));
}
#endif

// ---------------------------------------------------------------- Tests
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.HdProps; Quit" -nullrhi

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHdPropsNamesTest, "Gloamdelve.HdProps.Names",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamHdPropsNamesTest::RunTest(const FString& Parameters)
{
	const GloamHdPropsLocal::FPropNames& Names = GloamHdPropsLocal::PropNames();
	for (const TCHAR* Grade : GloamHdPropsLocal::GradeNames)
	{
		for (const TCHAR* Old : { TEXT("SM_SeaChest"), TEXT("SM_SeaChestLid"), TEXT("SM_HeldLampstaff"), TEXT("SM_HeldClapperMaul"), TEXT("SM_HeldReelBow"),
			TEXT("SM_HeldWickKnives"), TEXT("SM_HeldWindingKey") })
		{
			const FString Graded = FString::Printf(TEXT("%s_%s"), Old, Grade);
			TestTrue(Graded + TEXT(" for the rich levels"), Names.Listed.Contains(FName(*(Graded + TEXT("_HD")))));
			TestTrue(Graded + TEXT(" for the small level"), Names.Listed.Contains(FName(*(Graded + TEXT("_LT")))));
			TestTrue(Graded + TEXT(" finds back"), GloamHdProps::Plain(FName(*Graded)) == FName(Old));
		}
	}
	TestTrue(TEXT("Other names stay"), GloamHdProps::Plain(FName(TEXT("SM_WallSlate"))) == FName(TEXT("SM_WallSlate")));
	TestTrue(TEXT("No grade without a piece"), GloamHdProps::Graded(FName(TEXT("SM_WallSlate")), EGloamRarity::Etched) == FName(TEXT("SM_WallSlate")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHdPropsHeldTest, "Gloamdelve.HdProps.Held",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamHdPropsHeldTest::RunTest(const FString& Parameters)
{
	using namespace GloamHdPropsLocal;
	TSet<FString> Seen;
	int32 Missing = 0;
	for (const FShapeRow& Row : ShapeRows)
	{
		const FGloamItemBase* Base = GloamRules::FindBase(FName(Row.Base));
		if (!TestNotNull(FString(Row.Base) + TEXT(" is a base"), Base)) { continue; }
		for (const TCHAR* Shape : Row.Shapes)
		{
			if (!Shape || !*Shape) { continue; }
			const bool bShared = FCString::Strcmp(Shape, TEXT("RibBow")) == 0 || FCString::Strcmp(Shape, TEXT("HarpBow")) == 0 || FCString::Strcmp(Shape, TEXT("Spyglass")) == 0;
			TestTrue(FString(Shape) + TEXT(" belongs to one base"), bShared || !Seen.Contains(Shape));
			Seen.Add(Shape);
			for (const TCHAR* Grade : HeldGrades)
			{
				for (const TCHAR* Ending : { TEXT(""), TEXT("_HD") })
				{
					const FString Name = FString::Printf(TEXT("SM_Held%s_%s%s"), Shape, Grade, Ending);
					Missing += IsMade(Name) ? 0 : 1;
					TestEqual(Name, GloamHdProps::HeldKind(FName(*Name)).ToString(), FString(TEXT("SM_Held")) + Shape);
				}
			}
		}
		// Different pieces of the same base differ, and one piece always looks the same.
		TSet<FName> Looks;
		for (uint32 Number = 0; Number < 64; ++Number)
		{
			FGloamItem Item;
			Item.Id = FGuid(Number * 2654435761u, 1u, 2u, 3u);
			Item.Base = Base->Id;
			Item.Rarity = EGloamRarity::Gilded;
			const FName Look = GloamHdProps::Held(*Base, Item);
			TestTrue(TEXT("the same again"), Look == GloamHdProps::Held(*Base, Item));
			Looks.Add(Look);
		}
		if (Row.Shapes[1] && IsMade(TEXT("SM_HeldTideCrook_Fine"))) { TestTrue(FString(Row.Base) + TEXT(" has more than one look"), Looks.Num() > 1); }
	}
	TestEqual(TEXT("shapes in use"), Seen.Num(), 101);
	for (FName Own : {FName(TEXT("FerryLedger")),FName(TEXT("GullGlove"))})
	{
		const auto* Base=GloamRules::FindBase(Own);
		if (!TestNotNull(Own.ToString(),Base)) { continue; }
		for (const auto Grade : {EGloamRarity::Plain,EGloamRarity::Gilded,EGloamRarity::Abyssal})
		{
			FGloamItem Piece;
			Piece.Base=Own;
			Piece.Rarity=Grade;
			const FName Display=GloamHdProps::Held(*Base,Piece);
			TestEqual(Own.ToString()+TEXT(" dedicated silhouette"),GloamHdProps::HeldKind(Display).ToString(),FString(TEXT("SM_Held"))+Own.ToString());
		}
	}
	TestEqual(TEXT("shapes that were never imported"), Missing, 0);
	TestTrue(TEXT("an old name stays"), GloamHdProps::HeldKind(FName(TEXT("SM_HeldLampstaff_Plain_LT"))) == FName(TEXT("SM_HeldLampstaff_Plain_LT")));
	return true;
}
#endif
