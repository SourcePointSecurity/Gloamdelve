#include "Rules/GloamArmouryLooks.h"
#include "Rules/GloamVigil.h"

#include "GloamRules.h"
#include "Rules/GloamArmoury.h"
#include "Misc/AutomationTest.h"

namespace GloamArmouryLooksLocal
{
	struct FLook
	{
		const TCHAR* Base = nullptr;
		const TCHAR* Older = nullptr;                // null: the row of jewels says it
		TArray<const TCHAR*> Shapes;
	};

	const TMap<FName, FLook>& Looks()
	{
		static const TMap<FName, FLook> Rows = []()
		{
			TMap<FName, FLook> Out;
			for (const FLook& Each : TArray<FLook>{
				// Weapons. The shape decides how they are held, so a pole goes to a pole and a short thing to a short one.
				{ TEXT("DriftCrook"), TEXT("Lampstaff"), { TEXT("TideCrook"), TEXT("NautilusStaff") } },
				{ TEXT("SoundingPole"), TEXT("BrassRod"), { TEXT("QuillWand"), TEXT("OrreryStaff") } },
				{ TEXT("SwingLamp"), TEXT("SnuffLamp"), { TEXT("CagedMoon"), TEXT("LanternPole") } },
				{ TEXT("FogCenser"), TEXT("SnuffLamp"), { TEXT("LanternPole") } },
				{ TEXT("BeaconFlail"), TEXT("SnuffLamp"), { TEXT("PendulumMace"), TEXT("CagedMoon") } },
				{ TEXT("DeckBell"), TEXT("BellHammer"), { TEXT("GongStaff") } },
				{ TEXT("TideGong"), TEXT("TuningFork"), { TEXT("GongStaff"), TEXT("TollPole") } },
				{ TEXT("WaterHarp"), TEXT("TuningFork"), { TEXT("OrreryStaff"), TEXT("LensWand") } },
				{ TEXT("BoatPike"), TEXT("AnchorHook"), { TEXT("TollPole"), TEXT("WardenOar") } },
				{ TEXT("HeronLance"), TEXT("AnchorHook"), { TEXT("TollPole") } },
				{ TEXT("EelFork"), TEXT("AnchorHook"), { TEXT("GrapnelAnchor") } },
				{ TEXT("SignalPole"), TEXT("Lampstaff"), { TEXT("LanternPole"), TEXT("WardenOar") } },
				{ TEXT("PileDriver"), TEXT("ClapperMaul"), { TEXT("PileMaul"), TEXT("CapstanMaul") } },
				{ TEXT("MooringStone"), TEXT("ClapperMaul"), { TEXT("BollardClub") } },
				{ TEXT("GrapnelChain"), TEXT("AnchorHook"), { TEXT("GrapnelAnchor") } },
				{ TEXT("LongGaff"), TEXT("AnchorHook"), { TEXT("TollPole"), TEXT("GrapnelAnchor") } },
				{ TEXT("WeightedNet"), TEXT("AnchorHook"), { TEXT("GrapnelAnchor") } },
				{ TEXT("WhaleboneSabre"), TEXT("GlassStilettos"), { TEXT("SawfishBlade"), TEXT("CandleSword") } },
				{ TEXT("RudderBlade"), TEXT("ClapperMaul"), { TEXT("RudderCleaver") } },
				{ TEXT("RibSaw"), TEXT("GlassStilettos"), { TEXT("SawfishBlade") } },
				{ TEXT("GalleyCleavers"), TEXT("HookKnives"), { TEXT("TideSickle") } },
				{ TEXT("BoilerFists"), TEXT("SpringHammer"), { TEXT("TallowPunch"), TEXT("SpringGlove") } },
				{ TEXT("PistonGloves"), TEXT("SpringHammer"), { TEXT("SpringGlove"), TEXT("TallowPunch") } },
				{ TEXT("ShellClaws"), TEXT("HookKnives"), { TEXT("TideSickle"), TEXT("StevedoreHook") } },
				{ TEXT("RibBow"), TEXT("ReelBow"), { TEXT("RibBow") } },
				{ TEXT("HarpBow"), TEXT("ReelBow"), { TEXT("HarpBow") } },
				{ TEXT("BellowsGun"), TEXT("RivetGun"), { TEXT("BellmouthGun") } },
				{ TEXT("GullFans"), TEXT("WickKnives"), { TEXT("WickFan") } },
				{ TEXT("SailShears"), TEXT("SpringHammer"), { TEXT("TrimmerShears") } },
				{ TEXT("CuttingWheel"), TEXT("WindingKey"), { TEXT("SprocketSaw"), TEXT("HaloRing") } },
				// Off-hands.
				{ TEXT("HatchDoor"), TEXT("TowerPlate"), { TEXT("HullShield"), TEXT("PortholeShield") } },
				{ TEXT("MirrorPlate"), TEXT("BrassBuckler"), { TEXT("MirrorBuckler") } },
				{ TEXT("Spyglass"), TEXT("HandLens"), { TEXT("Spyglass") } },
				{ TEXT("StarDisc"), TEXT("HandLens"), { TEXT("Astrolabe"), TEXT("PocketOrrery") } },
				{ TEXT("StormWhistle"), TEXT("HuntersHorn"), {} },
				{ TEXT("PsalmSlate"), TEXT("Logbook"), {} },
				{ TEXT("JarOfEels"), TEXT("TideGlobe"), { TEXT("BottledStorm") } },
				{ TEXT("EmberBox"), TEXT("SnuffLamp"), { TEXT("Censer") } },
				{ TEXT("MoonCandle"), TEXT("SnuffLamp"), {} },
				{ TEXT("SpareBlade"), TEXT("ThrowingBelt"), {} },
				{ TEXT("PowderHorn"), TEXT("ThrowingBelt"), { TEXT("MatchBandolier") } },
				{ TEXT("BrassRat"), TEXT("ToolRoll"), { TEXT("Metronome") } },
				{ TEXT("SpringArm"), TEXT("GearCase"), { TEXT("HelperArm") } },
				// Clothes, by weight: a heavy helmet is not a cap.
				{ TEXT("OilskinOvershoes"), TEXT("FeltSlippers"), {} },
				{ TEXT("FeltCoat"), TEXT("OilclothRobe"), {} },
				{ TEXT("FeltGloves"), TEXT("WaxedGloves"), {} },
				{ TEXT("GullfeatherCloak"), TEXT("OilclothRobe"), {} },
				{ TEXT("GullfeatherCuffs"), TEXT("WireMitts"), {} },
				{ TEXT("NetCoif"), TEXT("DiversCowl"), {} },
				{ TEXT("NetShoes"), TEXT("SiltWaders"), {} },
				{ TEXT("DiversJacket"), TEXT("NetmendersVest"), {} },
				{ TEXT("UshersShako"), TEXT("WickCap"), {} },
				{ TEXT("UshersGloves"), TEXT("LinesmansGrips"), {} },
				{ TEXT("UshersShoes"), TEXT("GullfootBoots"), {} },
				{ TEXT("BoilerHelm"), TEXT("BarnacleHelm"), {} },
				{ TEXT("BellCasque"), TEXT("BarnacleHelm"), {} },
				{ TEXT("BellmetalCuirass"), TEXT("BoilerplateCoat"), {} },
				{ TEXT("BellmetalFists"), TEXT("HaulersGauntlets"), {} },
				{ TEXT("BellmetalGreaves"), TEXT("LeadSoles"), {} },
				{ TEXT("BarnacleMantle"), TEXT("BoilerplateCoat"), {} },
				{ TEXT("BarnacleGrips"), TEXT("HaulersGauntlets"), {} },
				{ TEXT("BarnacleBoots"), TEXT("LeadSoles"), {} } })
			{
				Out.Add(FName(Each.Base), Each);
			}
			for (const FGloamJewelRow& Each : GloamArmoury::Jewels())
			{
				if (!Each.Icon.IsNone()) { Out.Add(Each.Base).Older = nullptr; }
			}
			return Out;
		}();
		return Rows;
	}
}

FName GloamArmouryLooks::Older(FName Base)
{
	const GloamArmouryLooksLocal::FLook* Row = GloamArmouryLooksLocal::Looks().Find(Base);
	if (!Row) { return GloamVigil::Fitting(Base); }
	if (Row->Older) { return FName(Row->Older); }
	const FGloamJewelRow* Jewel = GloamArmoury::Jewels().FindByPredicate([Base](const FGloamJewelRow& Each) { return Each.Base == Base; });
	return Jewel ? Jewel->Icon : Base;
}

TConstArrayView<const TCHAR*> GloamArmouryLooks::Shapes(FName Base)
{
	const GloamArmouryLooksLocal::FLook* Row = GloamArmouryLooksLocal::Looks().Find(Base);
	return Row ? TConstArrayView<const TCHAR*>(Row->Shapes) : TConstArrayView<const TCHAR*>();
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArmouryLooksTest, "Gloamdelve.Armoury.Looks", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamArmouryLooksTest::RunTest(const FString& Parameters)
{
	int32 New = 0;
	const auto Look = [this, &New](FName Base)
	{
		++New;
		const FGloamItemBase* Mine = GloamRules::FindBase(Base);
		const FGloamItemBase* Older = GloamRules::FindBase(GloamArmouryLooks::Older(Base));
		if (!TestTrue(Base.ToString() + TEXT(" looks like something older"), Mine && Older && Older != Mine)) { return; }
		const bool bWeapon = Mine->Slot == EGloamSlot::Weapon;
		// A Snuff Lamp hangs on the belt: a lamp in the hand may borrow its picture, but then it needs a shape that is held.
		TestTrue(Base.ToString() + TEXT(" is of the same sort"), Older->Slot == Mine->Slot || (bWeapon && GloamArmouryLooks::Shapes(Base).Num() > 0));
		TestTrue(Base.ToString() + TEXT(" does not borrow from a borrower"), GloamArmouryLooks::Older(Older->Id) == Older->Id);
	};
	for (const FGloamKindRow& Row : GloamArmoury::Kinds()) { if (Row.From == 11) { Look(Row.Base); } }
	for (const FGloamOffhandRow& Row : GloamArmoury::Offhands()) { if (Row.From == 11) { Look(Row.Base); } }
	for (const FGloamClothRow& Row : GloamArmoury::Clothes()) { if (Row.From == 11) { Look(Row.Base); } }
	for (const FGloamJewelRow& Row : GloamArmoury::Jewels()) { Look(Row.Base); }
	TestTrue(TEXT("all of the great armoury"), New >= 60);
	TestTrue(TEXT("older things look like themselves"), GloamArmouryLooks::Older(TEXT("Lampstaff")) == FName(TEXT("Lampstaff")));
	return true;
}
#endif
