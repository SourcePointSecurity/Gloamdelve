// The mastery boards of Docs/DESIGN_V2.md section 2 and DESIGN_V3.md section 2.3, and the text of keystones and branches.
// A board has three branches. A branch has five nodes of five ranks, a keystone, and an endless node after it.
#include "Rules/GloamReach.h"
#include "GloamRules.h"

#define LOCTEXT_NAMESPACE "GloamMasteries"

namespace GloamMasteriesLocal
{
	using GloamRulesInner::FMasteryExtra;

	constexpr int32 NodeRanks = 5;
	constexpr int32 NeedForNode = 3;         // points in the node above
	constexpr int32 NeedForKeystone = 5;
	constexpr int32 KeystoneTier = GloamConst::MasteryTiers - 1;
	constexpr int32 EndlessTier = GloamConst::MasteryTiers;

	struct FBoards
	{
		TArray<FGloamMasteryNode> Nodes[static_cast<int32>(EGloamHeroClass::Count)];
		TMap<FName, FMasteryExtra> Extras;
	};

	// Fills one branch from top to bottom, so the order in the code is the order on the board.
	class FBranch
	{
	public:
		FBranch(FBoards& InBoards, EGloamHeroClass InClass, int32 InBranch, const TCHAR* InStem)
			: Into(InBoards), Who(InClass), Branch(InBranch), Stem(InStem)
		{
		}

		FBranch& Node(EGloamStat Stat, float PerRank, const FText& Name, const FText& Blurb, const FMasteryExtra& Extra = FMasteryExtra())
		{
			return Add(FString::Printf(TEXT("%s%d"), Stem, Tier), NodeRanks, Stat, PerRank, EGloamKeystone::None, Name, Blurb, Extra);
		}

		FBranch& Key(EGloamKeystone Stone)
		{
			return Add(FString::Printf(TEXT("%sKey"), Stem), 1, EGloamStat::Health, 0.f, Stone,
				GloamRules::KeystoneName(Stone), GloamRules::KeystoneBlurb(Stone), FMasteryExtra());
		}

		FBranch& Endless(EGloamStat Stat, float PerRank, const FText& Name, const FText& Blurb, const FMasteryExtra& Extra = FMasteryExtra())
		{
			return Add(FString::Printf(TEXT("%sEnd"), Stem), 0, Stat, PerRank, EGloamKeystone::None, Name, Blurb, Extra);
		}

	private:
		FBranch& Add(const FString& Id, int32 MaxRank, EGloamStat Stat, float PerRank, EGloamKeystone Stone,
			const FText& Name, const FText& Blurb, const FMasteryExtra& Extra)
		{
			FGloamMasteryNode& Row = Into.Nodes[GloamIndex(Who)].AddDefaulted_GetRef();
			Row.Id = FName(*Id);
			Row.HeroClass = Who;
			Row.Branch = Branch;
			Row.Tier = Tier++;
			Row.MaxRank = MaxRank;
			Row.PerRank.Stat = Stat;
			Row.PerRank.Value = PerRank;
			Row.Keystone = Stone;
			Row.Name = Name;
			Row.Blurb = Blurb;
			if (Extra.Health != 0.f || Extra.Armour != 0.f || Extra.DamageCut != 0.f || Extra.Companion != 0.f)
			{
				Into.Extras.Add(Row.Id, Extra);
			}
			return *this;
		}

		FBoards& Into;
		EGloamHeroClass Who;
		int32 Branch;
		const TCHAR* Stem;
		int32 Tier = 0;
	};

	FMasteryExtra Also(float Health, float Armour, float DamageCut, float Companion)
	{
		FMasteryExtra Row;
		Row.Health = Health;
		Row.Armour = Armour;
		Row.DamageCut = DamageCut;
		Row.Companion = Companion;
		return Row;
	}

	const FBoards& Boards()
	{
		static const FBoards All = []()
		{
			using S = EGloamStat;
			FBoards B;

			// ---------------------------------------------------- Wizard
			FBranch(B, EGloamHeroClass::Wizard, 0, TEXT("WizardFlame"))
				.Node(S::EmberPower, 0.03f, LOCTEXT("Kindling", "Kindling"), LOCTEXT("KindlingBlurb", "A small flame, well fed."))
				.Node(S::CastSpeed, 0.01f, LOCTEXT("QuickMatch", "Quick Match"), LOCTEXT("QuickMatchBlurb", "The next spark is already in your fingers."))
				.Node(S::CritDamage, 0.04f, LOCTEXT("BankedCoals", "Banked Coals"), LOCTEXT("BankedCoalsBlurb", "Heat kept back for the right moment."))
				.Node(S::CritChance, 0.01f, LOCTEXT("Flashpoint", "Flashpoint"), LOCTEXT("FlashpointBlurb", "Anything can catch, once you know where to touch it."))
				.Node(S::EmberPower, 0.04f, LOCTEXT("WhiteHeat", "White Heat"), LOCTEXT("WhiteHeatBlurb", "Past red, past amber."))
				.Key(EGloamKeystone::Everburning)
				.Endless(S::EmberPower, 0.01f, LOCTEXT("LastEmber", "Last Ember"), LOCTEXT("LastEmberBlurb", "It never quite goes out. Has no last rank."));
			FBranch(B, EGloamHeroClass::Wizard, 1, TEXT("WizardTide"))
				.Node(S::Mana, 5.f, LOCTEXT("DeepWell", "Deep Well"), LOCTEXT("DeepWellBlurb", "Room for more than one storm."))
				.Node(S::BrinePower, 0.03f, LOCTEXT("ColdDraught", "Cold Draft"), LOCTEXT("ColdDraughtBlurb", "Water from under the lowest floor."))
				.Node(S::ManaRegen, 0.04f, LOCTEXT("TurningTide", "Turning Tide"), LOCTEXT("TurningTideBlurb", "What goes out comes back."))
				.Node(S::CooldownCut, 0.01f, LOCTEXT("ShortEbb", "Short Ebb"), LOCTEXT("ShortEbbBlurb", "Hardly gone before it returns."))
				.Node(S::VoltPower, 0.04f, LOCTEXT("StormWater", "Storm Water"), LOCTEXT("StormWaterBlurb", "Salt water carries a charge very well."))
				.Key(EGloamKeystone::DeepCurrent)
				.Endless(S::BrinePower, 0.01f, LOCTEXT("OneMoreFathom", "One More Fathom"), LOCTEXT("OneMoreFathomBlurb", "There is always a deeper place. Has no last rank."));
			FBranch(B, EGloamHeroClass::Wizard, 2, TEXT("WizardLens"))
				.Node(S::ForcePower, 0.03f, LOCTEXT("ClearGlass", "Clear Glass"), LOCTEXT("ClearGlassBlurb", "Nothing lost between the eye and the edge."))
				.Node(S::Vigor, 1.f, LOCTEXT("ThickPane", "Thick Pane"), LOCTEXT("ThickPaneBlurb", "Also +1.5% maximum health for each rank."), Also(0.015f, 0.f, 0.f, 0.f))
				.Node(S::CritChance, 0.01f, LOCTEXT("FocalPoint", "Focal Point"), LOCTEXT("FocalPointBlurb", "All the light on one small spot."))
				.Node(S::Armour, 2.f, LOCTEXT("TemperedEdge", "Tempered Edge"), LOCTEXT("TemperedEdgeBlurb", "Also +3% armor for each rank."), Also(0.f, 0.03f, 0.f, 0.f))
				.Node(S::SpellPower, 0.02f, LOCTEXT("BrightLine", "Bright Line"), LOCTEXT("BrightLineBlurb", "Every spell a little sharper."))
				.Key(EGloamKeystone::GlassMind)
				.Endless(S::SpellPower, 0.005f, LOCTEXT("FurtherPolish", "Further Polish"), LOCTEXT("FurtherPolishBlurb", "One more pass with the cloth. Has no last rank."));

			// ---------------------------------------------------- Bellwarden
			FBranch(B, EGloamHeroClass::Bellwarden, 0, TEXT("WardenHull"))
				.Node(S::Armour, 2.f, LOCTEXT("ThickBrass", "Thick Brass"), LOCTEXT("ThickBrassBlurb", "Also +3% armor for each rank."), Also(0.f, 0.03f, 0.f, 0.f))
				.Node(S::Vigor, 2.f, LOCTEXT("DeepLungs", "Deep Lungs"), LOCTEXT("DeepLungsBlurb", "Also +1.5% maximum health for each rank."), Also(0.015f, 0.f, 0.f, 0.f))
				.Node(S::DodgeRecharge, 0.03f, LOCTEXT("SeaLegs", "Sea Legs"), LOCTEXT("SeaLegsBlurb", "Also takes 1% off all harm for each rank."), Also(0.f, 0.f, 0.01f, 0.f))
				.Node(S::HealthOnKill, 1.f, LOCTEXT("SalvageAir", "Salvaged Air"), LOCTEXT("SalvageAirBlurb", "Also +1.5% maximum health for each rank."), Also(0.015f, 0.f, 0.f, 0.f))
				.Node(S::Armour, 3.f, LOCTEXT("Bulkhead", "Bulkhead"), LOCTEXT("BulkheadBlurb", "Also takes 1.5% off all harm for each rank."), Also(0.f, 0.f, 0.015f, 0.f))
				.Key(EGloamKeystone::Unmoved)
				.Endless(S::Vigor, 1.f, LOCTEXT("AnotherPlate", "Another Plate"), LOCTEXT("AnotherPlateBlurb", "Also +0.5% maximum health for each rank. Has no last rank."), Also(0.005f, 0.f, 0.f, 0.f));
			FBranch(B, EGloamHeroClass::Bellwarden, 1, TEXT("WardenBell"))
				.Node(S::ForcePower, 0.03f, LOCTEXT("HeavyClapper", "Heavy Clapper"), LOCTEXT("HeavyClapperBlurb", "More metal, less mercy."))
				.Node(S::CastSpeed, 0.01f, LOCTEXT("EasySwing", "Easy Swing"), LOCTEXT("EasySwingBlurb", "Let the weight do the work."))
				.Node(S::CritChance, 0.01f, LOCTEXT("CrackedNote", "Cracked Note"), LOCTEXT("CrackedNoteBlurb", "You can hear where a thing will break."))
				.Node(S::CritDamage, 0.04f, LOCTEXT("Overtone", "Overtone"), LOCTEXT("OvertoneBlurb", "The sound above the sound."))
				.Node(S::ForcePower, 0.04f, LOCTEXT("GreatBronze", "Great Bronze"), LOCTEXT("GreatBronzeBlurb", "Heard three floors away."))
				.Key(EGloamKeystone::Resonance)
				.Endless(S::ForcePower, 0.01f, LOCTEXT("LongEcho", "Long Echo"), LOCTEXT("LongEchoBlurb", "Still ringing. Has no last rank."));
			FBranch(B, EGloamHeroClass::Bellwarden, 2, TEXT("WardenTide"))
				.Node(S::BrinePower, 0.03f, LOCTEXT("RisingWater", "Rising Water"), LOCTEXT("RisingWaterBlurb", "First the ankles."))
				.Node(S::Mana, 4.f, LOCTEXT("BroadTanks", "Broad Tanks"), LOCTEXT("BroadTanksBlurb", "Raises the most Pressure you can hold."))
				.Node(S::CooldownCut, 0.01f, LOCTEXT("StrongCurrent", "Strong Current"), LOCTEXT("StrongCurrentBlurb", "It carries you into the next blow."))
				.Node(S::MoveSpeed, 0.01f, LOCTEXT("RunningSea", "Running Sea"), LOCTEXT("RunningSeaBlurb", "Heavy boots, following wind."))
				.Node(S::SpellPower, 0.02f, LOCTEXT("BreakingWave", "Breaking Wave"), LOCTEXT("BreakingWaveBlurb", "Everything you do lands harder."))
				.Key(EGloamKeystone::HighWater)
				.Endless(S::SpellPower, 0.005f, LOCTEXT("NoShore", "No Shore"), LOCTEXT("NoShoreBlurb", "Water all the way out. Has no last rank."));

			// ---------------------------------------------------- Harrier
			FBranch(B, EGloamHeroClass::Harrier, 0, TEXT("HarrierPack"))
				.Node(S::ForcePower, 0.02f, LOCTEXT("GoodFeeding", "Good Feeding"), LOCTEXT("GoodFeedingBlurb", "Your animals also gain 3% damage and health for each rank."), Also(0.f, 0.f, 0.f, 0.03f))
				.Node(S::Vigor, 1.f, LOCTEXT("SharedWarmth", "Shared Warmth"), LOCTEXT("SharedWarmthBlurb", "Also +1% maximum health, and your animals gain 3% damage and health, for each rank."), Also(0.01f, 0.f, 0.f, 0.03f))
				.Node(S::MoveSpeed, 0.01f, LOCTEXT("LongLeash", "Long Leash"), LOCTEXT("LongLeashBlurb", "Your animals also gain 3% damage and health for each rank."), Also(0.f, 0.f, 0.f, 0.03f))
				.Node(S::Armour, 2.f, LOCTEXT("OldScars", "Old Scars"), LOCTEXT("OldScarsBlurb", "Your animals also gain 3% damage and health for each rank."), Also(0.f, 0.f, 0.f, 0.03f))
				.Node(S::SpellPower, 0.02f, LOCTEXT("OneMind", "One Mind"), LOCTEXT("OneMindBlurb", "Your animals also gain 4% damage and health for each rank."), Also(0.f, 0.f, 0.f, 0.04f))
				.Key(EGloamKeystone::PackBond)
				.Endless(S::ForcePower, 0.005f, LOCTEXT("AnotherWinter", "Another Winter"), LOCTEXT("AnotherWinterBlurb", "Your animals also gain 1% damage and health for each rank. Has no last rank."), Also(0.f, 0.f, 0.f, 0.01f));
			FBranch(B, EGloamHeroClass::Harrier, 1, TEXT("HarrierPatience"))
				.Node(S::CritDamage, 0.04f, LOCTEXT("SlowBreath", "Slow Breath"), LOCTEXT("SlowBreathBlurb", "In. Out. Now."))
				.Node(S::CritChance, 0.01f, LOCTEXT("FineSights", "Fine Sights"), LOCTEXT("FineSightsBlurb", "A hair to the left makes all the difference."))
				.Node(S::ForcePower, 0.03f, LOCTEXT("WeightedTips", "Weighted Tips"), LOCTEXT("WeightedTipsBlurb", "A little lead behind the barb."))
				.Node(S::ManaRegen, 0.03f, LOCTEXT("StillHands", "Still Hands"), LOCTEXT("StillHandsBlurb", "Focus returns faster."))
				.Node(S::CritDamage, 0.05f, LOCTEXT("SoftSpot", "Soft Spot"), LOCTEXT("SoftSpotBlurb", "Everything has one."))
				.Key(EGloamKeystone::ColdPatience)
				.Endless(S::CritDamage, 0.01f, LOCTEXT("LongWatch", "Long Watch"), LOCTEXT("LongWatchBlurb", "You can wait. Has no last rank."));
			FBranch(B, EGloamHeroClass::Harrier, 2, TEXT("HarrierReel"))
				.Node(S::DodgeRecharge, 0.03f, LOCTEXT("LightBoots", "Light Boots"), LOCTEXT("LightBootsBlurb", "Never where the blow lands."))
				.Node(S::CastSpeed, 0.01f, LOCTEXT("GreasedReel", "Greased Reel"), LOCTEXT("GreasedReelBlurb", "The string is back before the bolt has landed."))
				.Node(S::BrinePower, 0.03f, LOCTEXT("SaltLine", "Salt Line"), LOCTEXT("SaltLineBlurb", "Snares that bite colder."))
				.Node(S::CooldownCut, 0.01f, LOCTEXT("SpareCord", "Spare Cord"), LOCTEXT("SpareCordBlurb", "Always one more loop on the belt."))
				.Node(S::VoltPower, 0.04f, LOCTEXT("LiveCable", "Live Cable"), LOCTEXT("LiveCableBlurb", "Mind the bare end."))
				.Key(EGloamKeystone::QuickReel)
				.Endless(S::SpellPower, 0.005f, LOCTEXT("MoreLine", "More Line"), LOCTEXT("MoreLineBlurb", "Let it run. Has no last rank."));

			// ---------------------------------------------------- Wickblade
			FBranch(B, EGloamHeroClass::Wickblade, 0, TEXT("WickEdge"))
				.Node(S::EmberPower, 0.03f, LOCTEXT("HotEdge", "Hot Edge"), LOCTEXT("HotEdgeBlurb", "Whetted on a chimney pipe."))
				.Node(S::CritChance, 0.01f, LOCTEXT("ThinPlaces", "Thin Places"), LOCTEXT("ThinPlacesBlurb", "Every coat has a seam."))
				.Node(S::CritDamage, 0.04f, LOCTEXT("TwistOfTheWrist", "Twist of the Wrist"), LOCTEXT("TwistOfTheWristBlurb", "Going in is only half of it."))
				.Node(S::ForcePower, 0.03f, LOCTEXT("GoodBalance", "Good Balance"), LOCTEXT("GoodBalanceBlurb", "They fly as well as they cut."))
				.Node(S::EmberPower, 0.04f, LOCTEXT("TrimmedWick", "Trimmed Wick"), LOCTEXT("TrimmedWickBlurb", "Shorter wick, whiter flame."))
				.Key(EGloamKeystone::BleedingLight)
				.Endless(S::CritDamage, 0.01f, LOCTEXT("OneMoreCut", "One More Cut"), LOCTEXT("OneMoreCutBlurb", "To be safe. Has no last rank."));
			FBranch(B, EGloamHeroClass::Wickblade, 1, TEXT("WickShadow"))
				.Node(S::DodgeRecharge, 0.03f, LOCTEXT("SoftSoles", "Soft Soles"), LOCTEXT("SoftSolesBlurb", "The stairs do not remember you."))
				.Node(S::Vigor, 1.f, LOCTEXT("OldHabits", "Old Habits"), LOCTEXT("OldHabitsBlurb", "Also +1.5% maximum health for each rank."), Also(0.015f, 0.f, 0.f, 0.f))
				.Node(S::MoveSpeed, 0.01f, LOCTEXT("QuickExit", "Quick Exit"), LOCTEXT("QuickExitBlurb", "Always know the second door."))
				.Node(S::HealthOnKill, 1.f, LOCTEXT("LightFingers", "Light Fingers"), LOCTEXT("LightFingersBlurb", "Also takes 1% off all harm for each rank."), Also(0.f, 0.f, 0.01f, 0.f))
				.Node(S::VoltPower, 0.04f, LOCTEXT("DarkLantern", "Dark Lantern"), LOCTEXT("DarkLanternBlurb", "Lit, and nobody the wiser."))
				.Key(EGloamKeystone::Afterimage)
				.Endless(S::Vigor, 1.f, LOCTEXT("AnotherAlley", "Another Alley"), LOCTEXT("AnotherAlleyBlurb", "Also +0.5% maximum health for each rank. Has no last rank."), Also(0.005f, 0.f, 0.f, 0.f));
			FBranch(B, EGloamHeroClass::Wickblade, 2, TEXT("WickFlow"))
				.Node(S::Mana, 4.f, LOCTEXT("DeepBreath", "Deep Breath"), LOCTEXT("DeepBreathBlurb", "Raises the most Flow you can hold."))
				.Node(S::CastSpeed, 0.01f, LOCTEXT("BothHands", "Both Hands"), LOCTEXT("BothHandsBlurb", "The left one has caught up."))
				.Node(S::CooldownCut, 0.01f, LOCTEXT("NoPause", "No Pause"), LOCTEXT("NoPauseBlurb", "The end of one is the start of the next."))
				.Node(S::BrinePower, 0.03f, LOCTEXT("WetChain", "Wet Chain"), LOCTEXT("WetChainBlurb", "Cold iron, colder water."))
				.Node(S::SpellPower, 0.02f, LOCTEXT("OneMotion", "One Motion"), LOCTEXT("OneMotionBlurb", "Everything you do lands harder."))
				.Key(EGloamKeystone::NeverTheSame)
				.Endless(S::SpellPower, 0.005f, LOCTEXT("StillMoving", "Still Moving"), LOCTEXT("StillMovingBlurb", "Do not look down. Has no last rank."));

			// ---------------------------------------------------- Clockwright
			FBranch(B, EGloamHeroClass::Clockwright, 0, TEXT("WrightWorks"))
				.Node(S::ForcePower, 0.02f, LOCTEXT("BetterBrass", "Better Brass"), LOCTEXT("BetterBrassBlurb", "Your machines also gain 3% damage and health for each rank."), Also(0.f, 0.f, 0.f, 0.03f))
				.Node(S::Armour, 2.f, LOCTEXT("LeatherApron", "Leather Apron"), LOCTEXT("LeatherApronBlurb", "Your machines also gain 3% damage and health for each rank."), Also(0.f, 0.f, 0.f, 0.03f))
				.Node(S::CooldownCut, 0.01f, LOCTEXT("SpareSprings", "Spare Springs"), LOCTEXT("SpareSpringsBlurb", "Always a pocketful."))
				.Node(S::Vigor, 1.f, LOCTEXT("LongShift", "Long Shift"), LOCTEXT("LongShiftBlurb", "Also +1% maximum health, and your machines gain 3% damage and health, for each rank."), Also(0.01f, 0.f, 0.f, 0.03f))
				.Node(S::SpellPower, 0.02f, LOCTEXT("GoodHands", "Good Hands"), LOCTEXT("GoodHandsBlurb", "Your machines also gain 4% damage and health for each rank."), Also(0.f, 0.f, 0.f, 0.04f))
				.Key(EGloamKeystone::SecondShift)
				.Endless(S::ForcePower, 0.005f, LOCTEXT("OneMoreScrew", "One More Screw"), LOCTEXT("OneMoreScrewBlurb", "Your machines also gain 1% damage and health for each rank. Has no last rank."), Also(0.f, 0.f, 0.f, 0.01f));
			FBranch(B, EGloamHeroClass::Clockwright, 1, TEXT("WrightSpring"))
				.Node(S::ManaRegen, 0.04f, LOCTEXT("SelfWinding", "Self-Winding"), LOCTEXT("SelfWindingBlurb", "Tension returns faster."))
				.Node(S::Mana, 5.f, LOCTEXT("LongSpring", "Long Spring"), LOCTEXT("LongSpringBlurb", "Raises the most Tension you can hold."))
				.Node(S::CastSpeed, 0.01f, LOCTEXT("OiledRatchet", "Oiled Ratchet"), LOCTEXT("OiledRatchetBlurb", "Click, click, click."))
				.Node(S::CritChance, 0.01f, LOCTEXT("TrueBearings", "True Bearings"), LOCTEXT("TrueBearingsBlurb", "No play in them at all."))
				.Node(S::CritDamage, 0.05f, LOCTEXT("SuddenRelease", "Sudden Release"), LOCTEXT("SuddenReleaseBlurb", "Mind your fingers."))
				.Key(EGloamKeystone::TightSpring)
				.Endless(S::SpellPower, 0.005f, LOCTEXT("QuarterTurn", "A Quarter Turn"), LOCTEXT("QuarterTurnBlurb", "It will take a little more. Has no last rank."));
			FBranch(B, EGloamHeroClass::Clockwright, 2, TEXT("WrightOrrery"))
				.Node(S::VoltPower, 0.03f, LOCTEXT("CopperPaths", "Copper Paths"), LOCTEXT("CopperPathsBlurb", "It goes where the wire goes."))
				.Node(S::EmberPower, 0.03f, LOCTEXT("FireBox", "Fire Box"), LOCTEXT("FireBoxBlurb", "Even mice need a boiler."))
				.Node(S::DodgeRecharge, 0.03f, LOCTEXT("FallingWeights", "Falling Weights"), LOCTEXT("FallingWeightsBlurb", "Learn to stand elsewhere."))
				.Node(S::BrinePower, 0.03f, LOCTEXT("ColdMagnet", "Cold Magnet"), LOCTEXT("ColdMagnetBlurb", "It pulls better out of the sea."))
				.Node(S::VoltPower, 0.04f, LOCTEXT("TheLongYear", "The Long Year"), LOCTEXT("TheLongYearBlurb", "The outer ring takes a while. It arrives."))
				.Key(EGloamKeystone::CommonCentre)
				.Endless(S::VoltPower, 0.01f, LOCTEXT("AnotherMoon", "Another Moon"), LOCTEXT("AnotherMoonBlurb", "There is always room for a small one. Has no last rank."));

			// Tidecaller
			FBranch(B, EGloamHeroClass::Tidecaller, 0, TEXT("TidecallerSurf"))
				.Node(S::BrinePower, 0.03f, LOCTEXT("TidecallerSurf0", "Whitecaps"), LOCTEXT("TidecallerSurf0Text", "Cold spray bites through cloth."))
				.Node(S::ManaRegen, 0.04f, LOCTEXT("TidecallerSurf1", "Sluice"), LOCTEXT("TidecallerSurf1Text", "Never let the river stand."))
				.Node(S::CritChance, 0.01f, LOCTEXT("TidecallerSurf2", "Razor Coral"), LOCTEXT("TidecallerSurf2Text", "The edges cut without a sound."))
				.Node(S::ForcePower, 0.03f, LOCTEXT("TidecallerSurf3", "Swell"), LOCTEXT("TidecallerSurf3Text", "The whole sea is behind the blow."))
				.Node(S::SpellPower, 0.02f, LOCTEXT("TidecallerSurf4", "Spring Tide"), LOCTEXT("TidecallerSurf4Text", "Even the deep water rises."))
				.Key(EGloamKeystone::TideTurn)
				.Endless(S::BrinePower, 0.008f, LOCTEXT("TidecallerSurf5", "One More Wave"), LOCTEXT("TidecallerSurf5Text", "Waves keep coming. No last rank."));
			FBranch(B, EGloamHeroClass::Tidecaller, 1, TEXT("TidecallerShelter"))
				.Node(S::Vigor, 1.f, LOCTEXT("TidecallerShelter0", "Closed Gill"), LOCTEXT("TidecallerShelter0Text", "Keep a breath for the swim home."), Also(0.015f, 0.f, 0.f, 0.f))
				.Node(S::Armour, 2.f, LOCTEXT("TidecallerShelter1", "Clamshell"), LOCTEXT("TidecallerShelter1Text", "Its hinges have never tired."))
				.Node(S::HealthOnKill, 1.f, LOCTEXT("TidecallerShelter2", "First Air"), LOCTEXT("TidecallerShelter2Text", "A stolen breath goes a long way."))
				.Node(S::DodgeRecharge, 0.03f, LOCTEXT("TidecallerShelter3", "Slipstream"), LOCTEXT("TidecallerShelter3Text", "Pass beneath the breaking water."))
				.Node(S::Clarity, 2.f, LOCTEXT("TidecallerShelter4", "Air Pocket"), LOCTEXT("TidecallerShelter4Text", "There's always room for one more."))
				.Key(EGloamKeystone::Breakwater)
				.Endless(S::Vigor, 1.f, LOCTEXT("TidecallerShelter5", "Salt Vault"), LOCTEXT("TidecallerShelter5Text", "A second shell. No last rank."), Also(0.004f, 0.f, 0.f, 0.f));
			FBranch(B, EGloamHeroClass::Tidecaller, 2, TEXT("TidecallerDepths"))
				.Node(S::Mana, 5.f, LOCTEXT("TidecallerDepths0", "Sounding Line"), LOCTEXT("TidecallerDepths0Text", "Cast deeper than sight."))
				.Node(S::BrinePower, 0.03f, LOCTEXT("TidecallerDepths1", "Black Water"), LOCTEXT("TidecallerDepths1Text", "Little moves where the light fails."))
				.Node(S::CastSpeed, 0.012f, LOCTEXT("TidecallerDepths2", "Pressure Lock"), LOCTEXT("TidecallerDepths2Text", "One twist and the door gives."))
				.Node(S::CooldownCut, 0.01f, LOCTEXT("TidecallerDepths3", "Ebb Clock"), LOCTEXT("TidecallerDepths3Text", "The river knows the hour."))
				.Node(S::CritDamage, 0.05f, LOCTEXT("TidecallerDepths4", "Sunken Nail"), LOCTEXT("TidecallerDepths4Text", "A splinter of the first wreck."))
				.Key(EGloamKeystone::Downswell)
				.Endless(S::SpellPower, 0.005f, LOCTEXT("TidecallerDepths5", "Fathom"), LOCTEXT("TidecallerDepths5Text", "Still no bottom. No last rank."));

			// Ashsmith
			FBranch(B, EGloamHeroClass::Ashsmith, 0, TEXT("AshsmithCoals"))
				.Node(S::EmberPower, 0.03f, LOCTEXT("AshsmithCoals0", "Coke"), LOCTEXT("AshsmithCoals0Text", "What the flame has left behind."))
				.Node(S::CritDamage, 0.04f, LOCTEXT("AshsmithCoals1", "Narrow Peen"), LOCTEXT("AshsmithCoals1Text", "All that weight in one spot."))
				.Node(S::Mana, 4.f, LOCTEXT("AshsmithCoals2", "Long Tongs"), LOCTEXT("AshsmithCoals2Text", "Hold the work a little longer."))
				.Node(S::CastSpeed, 0.012f, LOCTEXT("AshsmithCoals3", "Double Bellows"), LOCTEXT("AshsmithCoals3Text", "One breath in as one goes out."))
				.Node(S::EmberPower, 0.04f, LOCTEXT("AshsmithCoals4", "Gold Flame"), LOCTEXT("AshsmithCoals4Text", "The hottest color on the hearth."))
				.Key(EGloamKeystone::RedMetal)
				.Endless(S::EmberPower, 0.008f, LOCTEXT("AshsmithCoals5", "Bank the Fire"), LOCTEXT("AshsmithCoals5Text", "Not a coal goes out. No last rank."));
			FBranch(B, EGloamHeroClass::Ashsmith, 1, TEXT("AshsmithTempering"))
				.Node(S::Armour, 3.f, LOCTEXT("AshsmithTempering0", "Riveted Hem"), LOCTEXT("AshsmithTempering0Text", "A good apron comes to the ankles."))
				.Node(S::Vigor, 1.f, LOCTEXT("AshsmithTempering1", "Coal Lung"), LOCTEXT("AshsmithTempering1Text", "Draw a slow breath."), Also(0.015f, 0.f, 0.f, 0.f))
				.Node(S::HealthOnKill, 1.f, LOCTEXT("AshsmithTempering2", "Raked Ashes"), LOCTEXT("AshsmithTempering2Text", "Sleep warm on the stones."))
				.Node(S::BrinePower, 0.035f, LOCTEXT("AshsmithTempering3", "Oil Bath"), LOCTEXT("AshsmithTempering3Text", "Take the brittleness out."))
				.Node(S::Vigor, 2.f, LOCTEXT("AshsmithTempering4", "Tin Lining"), LOCTEXT("AshsmithTempering4Text", "Nothing slips between the rings."))
				.Key(EGloamKeystone::SootCoat)
				.Endless(S::Vigor, 1.f, LOCTEXT("AshsmithTempering5", "Thick Plate"), LOCTEXT("AshsmithTempering5Text", "One more layer. No last rank."), Also(0.005f, 0.f, 0.f, 0.f));
			FBranch(B, EGloamHeroClass::Ashsmith, 2, TEXT("AshsmithAnvil"))
				.Node(S::ForcePower, 0.03f, LOCTEXT("AshsmithAnvil0", "Broad Face"), LOCTEXT("AshsmithAnvil0Text", "Hit the whole billet."))
				.Node(S::CritChance, 0.008f, LOCTEXT("AshsmithAnvil1", "True Edge"), LOCTEXT("AshsmithAnvil1Text", "Mark the iron before you strike."))
				.Node(S::Insight, 2.f, LOCTEXT("AshsmithAnvil2", "Strike True"), LOCTEXT("AshsmithAnvil2Text", "Read the grain of the steel."))
				.Node(S::CooldownCut, 0.01f, LOCTEXT("AshsmithAnvil3", "Rhythm"), LOCTEXT("AshsmithAnvil3Text", "You know this tune."))
				.Node(S::CritDamage, 0.05f, LOCTEXT("AshsmithAnvil4", "Falling Star"), LOCTEXT("AshsmithAnvil4Text", "Let the hammer do the work."))
				.Key(EGloamKeystone::HammerSong)
				.Endless(S::SpellPower, 0.005f, LOCTEXT("AshsmithAnvil5", "Hammerfall"), LOCTEXT("AshsmithAnvil5Text", "The echo travels onward. No last rank."));

			// Thornkeeper
			FBranch(B, EGloamHeroClass::Thornkeeper, 0, TEXT("ThornkeeperBramble"))
				.Node(S::ForcePower, 0.03f, LOCTEXT("ThornkeeperBramble0", "Hardwood"), LOCTEXT("ThornkeeperBramble0Text", "Rings so fine they shine."))
				.Node(S::BrinePower, 0.03f, LOCTEXT("ThornkeeperBramble1", "Bog Water"), LOCTEXT("ThornkeeperBramble1Text", "A quiver of cut reeds."))
				.Node(S::Mana, 5.f, LOCTEXT("ThornkeeperBramble2", "Old Cellar"), LOCTEXT("ThornkeeperBramble2Text", "Keep the roots cool."))
				.Node(S::CritDamage, 0.04f, LOCTEXT("ThornkeeperBramble3", "Buried Wire"), LOCTEXT("ThornkeeperBramble3Text", "Where does metal end and root begin?"))
				.Node(S::CooldownCut, 0.01f, LOCTEXT("ThornkeeperBramble4", "Night Shoots"), LOCTEXT("ThornkeeperBramble4Text", "Growth in the smallest hours."))
				.Key(EGloamKeystone::DeepRoots)
				.Endless(S::ForcePower, 0.008f, LOCTEXT("ThornkeeperBramble5", "Old Stump"), LOCTEXT("ThornkeeperBramble5Text", "Fresh wood every spring. No last rank."));
			FBranch(B, EGloamHeroClass::Thornkeeper, 1, TEXT("ThornkeeperOrchard"))
				.Node(S::HealthOnKill, 1.f, LOCTEXT("ThornkeeperOrchard0", "Fruit Skin"), LOCTEXT("ThornkeeperOrchard0Text", "Keep the peel."))
				.Node(S::Vigor, 1.f, LOCTEXT("ThornkeeperOrchard1", "Greenheart"), LOCTEXT("ThornkeeperOrchard1Text", "Hard as the best hull timber."), Also(0.015f, 0.f, 0.f, 0.f))
				.Node(S::ManaRegen, 0.04f, LOCTEXT("ThornkeeperOrchard2", "First Rain"), LOCTEXT("ThornkeeperOrchard2Text", "The orchard drinks."))
				.Node(S::Armour, 3.f, LOCTEXT("ThornkeeperOrchard3", "Lichen"), LOCTEXT("ThornkeeperOrchard3Text", "A carpet for old wounds."))
				.Node(S::EmberPower, 0.04f, LOCTEXT("ThornkeeperOrchard4", "Fireseed"), LOCTEXT("ThornkeeperOrchard4Text", "Some only open for a flame."))
				.Key(EGloamKeystone::WildGraft)
				.Endless(S::Vigor, 1.f, LOCTEXT("ThornkeeperOrchard5", "Next Summer"), LOCTEXT("ThornkeeperOrchard5Text", "One more harvest. No last rank."), Also(0.004f, 0.f, 0.f, 0.f));
			FBranch(B, EGloamHeroClass::Thornkeeper, 2, TEXT("ThornkeeperFletching"))
				.Node(S::CastSpeed, 0.012f, LOCTEXT("ThornkeeperFletching0", "Bowyer"), LOCTEXT("ThornkeeperFletching0Text", "Know the give of the yew."))
				.Node(S::CritChance, 0.01f, LOCTEXT("ThornkeeperFletching1", "Crow Feather"), LOCTEXT("ThornkeeperFletching1Text", "Born to turn in the wind."))
				.Node(S::DodgeRecharge, 0.03f, LOCTEXT("ThornkeeperFletching2", "Underbrush"), LOCTEXT("ThornkeeperFletching2Text", "Duck where the branch dips."))
				.Node(S::VoltPower, 0.035f, LOCTEXT("ThornkeeperFletching3", "Copper Nock"), LOCTEXT("ThornkeeperFletching3Text", "Even thunder can be caught."))
				.Node(S::MoveSpeed, 0.012f, LOCTEXT("ThornkeeperFletching4", "Soft Moss"), LOCTEXT("ThornkeeperFletching4Text", "Quiet as the foot of a cat."))
				.Key(EGloamKeystone::GreenHarvest)
				.Endless(S::CritDamage, 0.012f, LOCTEXT("ThornkeeperFletching5", "Forked Limb"), LOCTEXT("ThornkeeperFletching5Text", "More string to draw. No last rank."));

			// Stormrunner
			FBranch(B, EGloamHeroClass::Stormrunner, 0, TEXT("StormrunnerCircuit"))
				.Node(S::VoltPower, 0.03f, LOCTEXT("StormrunnerCircuit0", "Copper Wire"), LOCTEXT("StormrunnerCircuit0Text", "Leave the ends bare."))
				.Node(S::Mana, 5.f, LOCTEXT("StormrunnerCircuit1", "Glass Jar"), LOCTEXT("StormrunnerCircuit1Text", "A flash held in the hand."))
				.Node(S::CritChance, 0.01f, LOCTEXT("StormrunnerCircuit2", "Split Second"), LOCTEXT("StormrunnerCircuit2Text", "The moment before the crash."))
				.Node(S::Clarity, 2.f, LOCTEXT("StormrunnerCircuit3", "Clear Sky"), LOCTEXT("StormrunnerCircuit3Text", "See the way through."))
				.Node(S::VoltPower, 0.04f, LOCTEXT("StormrunnerCircuit4", "Storm Glass"), LOCTEXT("StormrunnerCircuit4Text", "It glows when danger is near."))
				.Key(EGloamKeystone::LiveCurrent)
				.Endless(S::VoltPower, 0.009f, LOCTEXT("StormrunnerCircuit5", "Next Flash"), LOCTEXT("StormrunnerCircuit5Text", "No two alike. No last rank."));
			FBranch(B, EGloamHeroClass::Stormrunner, 1, TEXT("StormrunnerTailwind"))
				.Node(S::MoveSpeed, 0.012f, LOCTEXT("StormrunnerTailwind0", "Crosswind"), LOCTEXT("StormrunnerTailwind0Text", "Lean into it."))
				.Node(S::DodgeRecharge, 0.03f, LOCTEXT("StormrunnerTailwind1", "Heel Spark"), LOCTEXT("StormrunnerTailwind1Text", "A quick kick against stone."))
				.Node(S::CastSpeed, 0.012f, LOCTEXT("StormrunnerTailwind2", "Striding Cut"), LOCTEXT("StormrunnerTailwind2Text", "Draw, strike and run."))
				.Node(S::BrinePower, 0.035f, LOCTEXT("StormrunnerTailwind3", "Wet Deck"), LOCTEXT("StormrunnerTailwind3Text", "Ride the tilt instead of fighting it."))
				.Node(S::Vigor, 2.f, LOCTEXT("StormrunnerTailwind4", "Ship Legs"), LOCTEXT("StormrunnerTailwind4Text", "Balance in high seas."))
				.Key(EGloamKeystone::RunningStart)
				.Endless(S::SpellPower, 0.005f, LOCTEXT("StormrunnerTailwind5", "Full Sail"), LOCTEXT("StormrunnerTailwind5Text", "Find the next gust. No last rank."));
			FBranch(B, EGloamHeroClass::Stormrunner, 2, TEXT("StormrunnerThunder"))
				.Node(S::ForcePower, 0.03f, LOCTEXT("StormrunnerThunder0", "Drum Skin"), LOCTEXT("StormrunnerThunder0Text", "A sound to move mountains."))
				.Node(S::Armour, 2.f, LOCTEXT("StormrunnerThunder1", "Ground Wire"), LOCTEXT("StormrunnerThunder1Text", "Let the earth take it."))
				.Node(S::Vigor, 1.f, LOCTEXT("StormrunnerThunder2", "Ballast"), LOCTEXT("StormrunnerThunder2Text", "Keep the keel below the water."), Also(0.015f, 0.f, 0.f, 0.f))
				.Node(S::CritDamage, 0.05f, LOCTEXT("StormrunnerThunder3", "Distant Roar"), LOCTEXT("StormrunnerThunder3Text", "The sound catches up."))
				.Node(S::CooldownCut, 0.01f, LOCTEXT("StormrunnerThunder4", "Echo Chamber"), LOCTEXT("StormrunnerThunder4Text", "Still ringing."))
				.Key(EGloamKeystone::StormEye)
				.Endless(S::CritDamage, 0.012f, LOCTEXT("StormrunnerThunder5", "Long Roll"), LOCTEXT("StormrunnerThunder5Text", "Never quite silent. No last rank."));

			// Gravebinder
			FBranch(B, EGloamHeroClass::Gravebinder, 0, TEXT("GravebinderRequiem"))
				.Node(S::Mana, 5.f, LOCTEXT("GravebinderRequiem0", "Votive Cups"), LOCTEXT("GravebinderRequiem0Text", "A lantern for each traveler."))
				.Node(S::EmberPower, 0.03f, LOCTEXT("GravebinderRequiem1", "Black Wick"), LOCTEXT("GravebinderRequiem1Text", "A flame the tide cannot put out."))
				.Node(S::Insight, 2.f, LOCTEXT("GravebinderRequiem2", "Book of Names"), LOCTEXT("GravebinderRequiem2Text", "Every one matters."))
				.Node(S::CritDamage, 0.04f, LOCTEXT("GravebinderRequiem3", "Whisper"), LOCTEXT("GravebinderRequiem3Text", "The dead speak softly."))
				.Node(S::SpellPower, 0.02f, LOCTEXT("GravebinderRequiem4", "Knell"), LOCTEXT("GravebinderRequiem4Text", "A deep note for a long sleep."))
				.Key(EGloamKeystone::LongVigil)
				.Endless(S::SpellPower, 0.005f, LOCTEXT("GravebinderRequiem5", "Final Verse"), LOCTEXT("GravebinderRequiem5Text", "Another name to add. No last rank."));
			FBranch(B, EGloamHeroClass::Gravebinder, 1, TEXT("GravebinderProcession"))
				.Node(S::HealthOnKill, 1.f, LOCTEXT("GravebinderProcession0", "Mourner"), LOCTEXT("GravebinderProcession0Text", "Take a share of the burden."))
				.Node(S::BrinePower, 0.03f, LOCTEXT("GravebinderProcession1", "Coldwash"), LOCTEXT("GravebinderProcession1Text", "Rinse away the salt."))
				.Node(S::Vigor, 1.f, LOCTEXT("GravebinderProcession2", "Strong Shoulders"), LOCTEXT("GravebinderProcession2Text", "Shoulder the oar."), Also(0.015f, 0.f, 0.f, 0.f))
				.Node(S::DodgeRecharge, 0.03f, LOCTEXT("GravebinderProcession3", "Light Tread"), LOCTEXT("GravebinderProcession3Text", "Mind the sleeping."))
				.Node(S::Armour, 3.f, LOCTEXT("GravebinderProcession4", "Pall"), LOCTEXT("GravebinderProcession4Text", "A heavy silk to ward off dust."))
				.Key(EGloamKeystone::Pallbearer)
				.Endless(S::Vigor, 1.f, LOCTEXT("GravebinderProcession5", "Quiet Path"), LOCTEXT("GravebinderProcession5Text", "Another face in the line. No last rank."), Also(0.005f, 0.f, 0.f, 0.f));
			FBranch(B, EGloamHeroClass::Gravebinder, 2, TEXT("GravebinderLanterns"))
				.Node(S::ForcePower, 0.03f, LOCTEXT("GravebinderLanterns0", "Bone Pipe"), LOCTEXT("GravebinderLanterns0Text", "Play to a quiet audience."))
				.Node(S::ManaRegen, 0.04f, LOCTEXT("GravebinderLanterns1", "Oil Vessel"), LOCTEXT("GravebinderLanterns1Text", "The night has barely begun."))
				.Node(S::VoltPower, 0.035f, LOCTEXT("GravebinderLanterns2", "Wisp Cage"), LOCTEXT("GravebinderLanterns2Text", "Close the latch carefully."))
				.Node(S::CastSpeed, 0.012f, LOCTEXT("GravebinderLanterns3", "Quick Stitch"), LOCTEXT("GravebinderLanterns3Text", "Draw the thread through the eye."))
				.Node(S::CritChance, 0.01f, LOCTEXT("GravebinderLanterns4", "Needle Point"), LOCTEXT("GravebinderLanterns4Text", "Fine enough to pierce a shadow."))
				.Key(EGloamKeystone::BoneChorus)
				.Endless(S::CritDamage, 0.012f, LOCTEXT("GravebinderLanterns5", "More Light"), LOCTEXT("GravebinderLanterns5Text", "Share the flame. No last rank."));
			// Three ways to develop a hero. Mix the first five ranks in each tier or
			// press on to a keystone. Beyond it the last node keeps accepting points.
			for (const auto& C : GloamReach::Crews())
			{
				const int32 I=GloamReach::Index(C.Hero);
				const auto Branch = [&C,&B](int32 N, const auto& Fill)
				{
					const FString Stem=FString(C.Name)+C.Branches[N];
					FBranch Tree(B,C.Hero,N,*Stem);
					// Keep the persistent branch stems even when a local name
					// distinguishes two heroes with the same motif.
					const TCHAR* Label=C.Branches[N];
					if (C.Hero==EGloamHeroClass::Kitewarden && N==0) { Label=TEXT("Kestrel"); }
					if (C.Hero==EGloamHeroClass::Nightjar && N==0) { Label=TEXT("Twilight"); }
					if (C.Hero==EGloamHeroClass::Tollkeeper && N==1) { Label=TEXT("Tithe"); }
					const auto Word = [Label](const TCHAR* Noun) { return FText::FromString(FString(Label) + TEXT(" ") + Noun); };
					Fill(Tree,Word,GloamReach::KeyFor(C.Hero,N));
				};
				Branch(0,[&C,I](FBranch& T,const auto& W,EGloamKeystone Key)
				{
					T.Node(C.Power,.035f,W(TEXT("Spark")),FText::FromString(TEXT("Build up your first element.")))
					 .Node(S::Might,2.f,W(TEXT("Grip")),FText::FromString(TEXT("Strengthen the weapon in hand.")))
					 .Node(I%2?S::CritChance:S::CastSpeed,I%2?.01f:.018f,W(TEXT("Tempo")),FText::FromString(TEXT("Set the rhythm of your basic attack.")))
					 .Node(I%5==1 || I%5==3 ? S::VersusClose : S::VersusFar,.038f,W(TEXT("Reach")),FText::FromString(TEXT("Reward the right distance to a foe.")))
					 .Node(S::Cunning,3.f,W(TEXT("Edge")),FText::FromString(TEXT("Punish a gap in their guard.")))
					 .Key(Key).Endless(C.Power,.008f,W(TEXT("Flame")),FText::FromString(TEXT("Deepen your first element without limit.")));
				});
				Branch(1,[I](FBranch& T,const auto& W,EGloamKeystone Key)
				{
					T.Node(S::Vigor,2.f,W(TEXT("Heart")),FText::FromString(TEXT("Survive a heavier blow.")))
					 .Node(S::Fortitude,2.f,W(TEXT("Mail")),FText::FromString(TEXT("Reinforce worn armor.")),Also(0.f,.012f,0.f,0.f))
					 .Node(I%2?S::Agility:S::DodgeRecharge,I%2?3.f:.036f,W(TEXT("Refuge")),FText::FromString(TEXT("Get out of reach before the next swing.")))
					 .Node(S::Bond,2.f,W(TEXT("Pact")),FText::FromString(TEXT("Strengthen the friends at your side.")),Also(0.f,0.f,0.f,.025f))
					 .Node(S::Health,6.f,W(TEXT("Guard")),FText::FromString(TEXT("Also reduce incoming damage by 1% per rank.")),Also(0.f,0.f,.01f,0.f))
					 .Key(Key).Endless(S::Vigor,1.f,W(TEXT("Wall")),FText::FromString(TEXT("Gain 1 Vigor and 0.25% health per rank.")),Also(.0025f,0.f,0.f,0.f));
				});
				Branch(2,[&C,I](FBranch& T,const auto& W,EGloamKeystone Key)
				{
					T.Node(C.Other,.036f,W(TEXT("Current")),FText::FromString(TEXT("Deepen your second element.")))
					 .Node(S::Spirit,3.f,W(TEXT("Breath")),FText::FromString(TEXT("Build up gauge faster.")))
					 .Node(S::Discipline,3.f,W(TEXT("Cadence")),FText::FromString(TEXT("Bring skills back sooner.")))
					 .Node(I%3 ? S::AfterDodge:S::FullGauge,.045f,W(TEXT("Opening")),FText::FromString(TEXT("Make use of the right moment.")))
					 .Node(S::Fortune,3.f,W(TEXT("Cache")),FText::FromString(TEXT("Seek finer treasures.")))
					 .Key(Key).Endless(S::SpellPower,.005f,W(TEXT("Song")),FText::FromString(TEXT("Strengthen all skills without limit.")));
				});
			}
			return B;
		}();
		return All;
	}
}

// ---------------------------------------------------------------- Lookups

const TArray<FGloamMasteryNode>& GloamRules::Masteries(EGloamHeroClass Which)
{
	static const TArray<FGloamMasteryNode> Empty;
	return Which < EGloamHeroClass::Count ? GloamMasteriesLocal::Boards().Nodes[GloamIndex(Which)] : Empty;
}

const FGloamMasteryNode* GloamRules::FindMastery(FName Id)
{
	if (Id.IsNone())
	{
		return nullptr;
	}
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		const TArray<FGloamMasteryNode>& Nodes = Masteries(static_cast<EGloamHeroClass>(Index));
		if (const FGloamMasteryNode* Found = Nodes.FindByPredicate([Id](const FGloamMasteryNode& Each) { return Each.Id == Id; }))
		{
			return Found;
		}
	}
	return nullptr;
}

const GloamRulesInner::FMasteryExtra& GloamRulesInner::MasteryExtra(FName Node)
{
	static const FMasteryExtra Empty;
	const FMasteryExtra* Found = GloamMasteriesLocal::Boards().Extras.Find(Node);
	return Found ? *Found : Empty;
}

bool GloamRulesInner::MasteryOpen(const TMap<FName, int32>& Ranks, const FGloamMasteryNode& Node)
{
	if (Node.Tier <= 0)
	{
		return true;
	}
	const FGloamMasteryNode* Above = GloamRules::Masteries(Node.HeroClass).FindByPredicate([&Node](const FGloamMasteryNode& Each)
	{
		return Each.Branch == Node.Branch && Each.Tier == Node.Tier - 1;
	});
	const int32* Have = Above ? Ranks.Find(Above->Id) : nullptr;
	const int32 Need = Node.Tier == GloamMasteriesLocal::EndlessTier ? 1
		: Node.Tier == GloamMasteriesLocal::KeystoneTier ? GloamMasteriesLocal::NeedForKeystone : GloamMasteriesLocal::NeedForNode;
	return Have && *Have >= Need;
}

// ---------------------------------------------------------------- Text

FText GloamRules::BranchName(EGloamHeroClass Which, int32 Branch)
{
	static const FText Names[][GloamConst::MasteryBranches] =
	{
		{ LOCTEXT("BranchFlame", "Flame"), LOCTEXT("BranchWizardTide", "Tide"), LOCTEXT("BranchLens", "Lens") },
		{ LOCTEXT("BranchHull", "Hull"), LOCTEXT("BranchBell", "Bell"), LOCTEXT("BranchWardenTide", "Tide") },
		{ LOCTEXT("BranchPack", "Pack"), LOCTEXT("BranchPatience", "Patience"), LOCTEXT("BranchReel", "Reel") },
		{ LOCTEXT("BranchEdge", "Edge"), LOCTEXT("BranchShadow", "Shadow"), LOCTEXT("BranchFlow", "Flow") },
		{ LOCTEXT("BranchWorks", "Works"), LOCTEXT("BranchSpring", "Spring"), LOCTEXT("BranchOrrery", "Orrery") },
		{ LOCTEXT("BranchTidecallerSurf", "Surf"), LOCTEXT("BranchTidecallerShelter", "Shelter"), LOCTEXT("BranchTidecallerDepths", "Depths") },
		{ LOCTEXT("BranchAshsmithCoals", "Coals"), LOCTEXT("BranchAshsmithTempering", "Tempering"), LOCTEXT("BranchAshsmithAnvil", "Anvil") },
		{ LOCTEXT("BranchThornkeeperBramble", "Bramble"), LOCTEXT("BranchThornkeeperOrchard", "Orchard"), LOCTEXT("BranchThornkeeperFletching", "Fletching") },
		{ LOCTEXT("BranchStormrunnerCircuit", "Circuit"), LOCTEXT("BranchStormrunnerTailwind", "Tailwind"), LOCTEXT("BranchStormrunnerThunder", "Thunder") },
		{ LOCTEXT("BranchGravebinderRequiem", "Requiem"), LOCTEXT("BranchGravebinderProcession", "Procession"), LOCTEXT("BranchGravebinderLanterns", "Lanterns") },
#include "Rules/GloamReachBranches.inl"
	};
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamHeroClass::Count), "three branch names per class");
	return Which < EGloamHeroClass::Count && Branch >= 0 && Branch < GloamConst::MasteryBranches ? Names[GloamIndex(Which)][Branch] : FText::GetEmpty();
}

FText GloamRules::KeystoneName(EGloamKeystone Stone)
{
	if (GloamReach::Is(Stone))
	{
		static const TCHAR* const Words[] = {
#include "Rules/GloamReachKeys.inl"
		};
		static_assert(UE_ARRAY_COUNT(Words)==3*GloamReach::Total);
		return FText::FromString(Words[GloamReach::Index(Stone)]);
	}
	switch (Stone)
	{
	case EGloamKeystone::Everburning:  return LOCTEXT("Everburning", "Everburning");
	case EGloamKeystone::DeepCurrent:  return LOCTEXT("DeepCurrent", "Deep Current");
	case EGloamKeystone::GlassMind:    return LOCTEXT("GlassMind", "Glass Mind");
	case EGloamKeystone::Unmoved:      return LOCTEXT("Unmoved", "Unmoved");
	case EGloamKeystone::Resonance:    return LOCTEXT("Resonance", "Resonance");
	case EGloamKeystone::HighWater:    return LOCTEXT("HighWater", "High Water");
	case EGloamKeystone::PackBond:     return LOCTEXT("PackBond", "Pack Bond");
	case EGloamKeystone::ColdPatience: return LOCTEXT("ColdPatience", "Cold Patience");
	case EGloamKeystone::QuickReel:    return LOCTEXT("QuickReel", "Quick Reel");
	case EGloamKeystone::BleedingLight: return LOCTEXT("BleedingLight", "Bleeding Light");
	case EGloamKeystone::Afterimage:   return LOCTEXT("Afterimage", "Afterimage");
	case EGloamKeystone::NeverTheSame: return LOCTEXT("NeverTheSame", "Never the Same");
	case EGloamKeystone::SecondShift:  return LOCTEXT("SecondShift", "Second Shift");
	case EGloamKeystone::TightSpring:  return LOCTEXT("TightSpring", "Tight Spring");
	case EGloamKeystone::CommonCentre: return LOCTEXT("CommonCentre", "Common Center");
	case EGloamKeystone::TideTurn: return LOCTEXT("TideTurn", "Tide Turn");
	case EGloamKeystone::Breakwater: return LOCTEXT("Breakwater", "Breakwater");
	case EGloamKeystone::Downswell: return LOCTEXT("Downswell", "Downswell");
	case EGloamKeystone::RedMetal: return LOCTEXT("RedMetal", "Red Metal");
	case EGloamKeystone::SootCoat: return LOCTEXT("SootCoat", "Soot Coat");
	case EGloamKeystone::HammerSong: return LOCTEXT("HammerSong", "Hammer Song");
	case EGloamKeystone::DeepRoots: return LOCTEXT("DeepRoots", "Deep Roots");
	case EGloamKeystone::WildGraft: return LOCTEXT("WildGraft", "Wild Graft");
	case EGloamKeystone::GreenHarvest: return LOCTEXT("GreenHarvest", "Green Harvest");
	case EGloamKeystone::LiveCurrent: return LOCTEXT("LiveCurrent", "Live Current");
	case EGloamKeystone::RunningStart: return LOCTEXT("RunningStart", "Running Start");
	case EGloamKeystone::StormEye: return LOCTEXT("StormEye", "Storm Eye");
	case EGloamKeystone::LongVigil: return LOCTEXT("LongVigil", "Long Vigil");
	case EGloamKeystone::Pallbearer: return LOCTEXT("Pallbearer", "Pallbearer");
	case EGloamKeystone::BoneChorus: return LOCTEXT("BoneChorus", "Bone Chorus");
	default: return FText::GetEmpty();
	}
}

FText GloamRules::KeystoneBlurb(EGloamKeystone Stone)
{
	if (GloamReach::Is(Stone))
	{
		static const TCHAR* const Words[] = {
#include "Rules/GloamReachTalents.inl"
		};
		static_assert(UE_ARRAY_COUNT(Words)==3*GloamReach::Total);
		return FText::FromString(Words[GloamReach::Index(Stone)]);
	}
	switch (Stone)
	{
	case EGloamKeystone::Everburning:
		return LOCTEXT("EverburningBlurb", "When a scorched foe falls, its fire may spread to foes within 2.5 meters.");
	case EGloamKeystone::DeepCurrent:
		return LOCTEXT("DeepCurrentBlurb", "After you spend 100 mana, your next spell is free and 40% larger.");
	case EGloamKeystone::GlassMind:
		return LOCTEXT("GlassMindBlurb", "+35% damage while you are at full health or a ward is up.");
	case EGloamKeystone::Unmoved:
		return LOCTEXT("UnmovedBlurb", "Harm reaches you slowly, spread over 3 seconds. A kill clears half of what is still to come.");
	case EGloamKeystone::Resonance:
		return LOCTEXT("ResonanceBlurb", "Every fifth hit rings: 100% weapon damage to all foes within 2.2 meters.");
	case EGloamKeystone::HighWater:
		return LOCTEXT("HighWaterBlurb", "Above 80 Pressure you deal 25% more damage and move 25% faster.");
	case EGloamKeystone::PackBond:
		return LOCTEXT("PackBondBlurb", "Your hound copies 35% of the damage you deal to its target.");
	case EGloamKeystone::ColdPatience:
		return LOCTEXT("ColdPatienceBlurb", "Stand still for 0.7 seconds and your next shot deals 2.5 times its damage.");
	case EGloamKeystone::QuickReel:
		return LOCTEXT("QuickReelBlurb", "Slipstep has two charges, and each use makes Fan Volley ready again.");
	case EGloamKeystone::BleedingLight:
		return LOCTEXT("BleedingLightBlurb", "A foe you strike with a critical hit takes 15% more damage for 4 seconds.");
	case EGloamKeystone::Afterimage:
		return LOCTEXT("AfterimageBlurb", "Slipstep leaves a double behind. Foes attack it for 1.5 seconds.");
	case EGloamKeystone::NeverTheSame:
		return LOCTEXT("NeverTheSameBlurb", "After five different skills in a row, the sixth is free and deals 60% more damage.");
	case EGloamKeystone::SecondShift:
		return LOCTEXT("SecondShiftBlurb", "A machine whose time is up has a 30% chance to stay for as long again.");
	case EGloamKeystone::TightSpring:
		return LOCTEXT("TightSpringBlurb", "At full Tension, the next machine you build is built twice.");
	case EGloamKeystone::CommonCentre:
		return LOCTEXT("CommonCentreBlurb", "+4% damage for each of your machines that is standing.");
	case EGloamKeystone::TideTurn:
		return LOCTEXT("TideTurnBlurb", "Every second Tide spell calls a wave instead of every third.");
	case EGloamKeystone::Breakwater:
		return LOCTEXT("BreakwaterBlurb", "Slipstep leaves a cold wave that chills nearby foes and gives you a ward worth 8% of your health for 3 seconds.");
	case EGloamKeystone::Downswell:
		return LOCTEXT("DownswellBlurb", "Your blows deal 25% more damage to chilled foes. Defeating one restores 7 Tide.");
	case EGloamKeystone::RedMetal:
		return LOCTEXT("RedMetalBlurb", "Scorched foes take 25% more damage from you. Your hammer blows restore 4 extra Heat against them.");
	case EGloamKeystone::SootCoat:
		return LOCTEXT("SootCoatBlurb", "While Iron Apron holds, every enemy blow restores 8 Heat and burns nearby foes. Triggers at most twice a second.");
	case EGloamKeystone::HammerSong:
		return LOCTEXT("HammerSongBlurb", "Every fourth Forge Blow slams a wide circle for double damage and staggers its victims.");
	case EGloamKeystone::DeepRoots:
		return LOCTEXT("DeepRootsBlurb", "Your attacks deal 30% more damage to rooted foes. Briar Arrow roots seeded targets for a second.");
	case EGloamKeystone::WildGraft:
		return LOCTEXT("WildGraftBlurb", "Bursting a seed also mends 4% of your maximum health and grants 7 Sap.");
	case EGloamKeystone::GreenHarvest:
		return LOCTEXT("GreenHarvestBlurb", "Every third Briar Arrow splits into three arrows. The extra arrows each deal 65% damage and sow their own seeds.");
	case EGloamKeystone::LiveCurrent:
		return LOCTEXT("LiveCurrentBlurb", "Your strikes deal 25% more damage to jolted foes. An Arc Knife hit against one restores 5 extra Charge.");
	case EGloamKeystone::RunningStart:
		return LOCTEXT("RunningStartBlurb", "Slipstep refills 20 Charge and makes Flash Line ready at once.");
	case EGloamKeystone::StormEye:
		return LOCTEXT("StormEyeBlurb", "While moving, take 18% less damage. While standing still, your skills strike 25% harder.");
	case EGloamKeystone::LongVigil:
		return LOCTEXT("LongVigilBlurb", "Bind up to eight souls. Your rites gain 15% damage per soul instead of 10%.");
	case EGloamKeystone::Pallbearer:
		return LOCTEXT("PallbearerBlurb", "Spend at least three souls in a rite to mend 12% of your health and release a ring of cold.");
	case EGloamKeystone::BoneChorus:
		return LOCTEXT("BoneChorusBlurb", "Soul Thread binds a soul every second hit instead of every third. When a foe falls, gain 8 Vigil.");
	default:
		return FText::GetEmpty();
	}
}

#undef LOCTEXT_NAMESPACE
