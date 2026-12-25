// The mastery boards of Docs/DESIGN_V2.md section 2 and DESIGN_V3.md section 2.3, and the text of keystones and branches.
// A board has three branches. A branch has five nodes of five ranks, a keystone, and an endless node after it.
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
	};
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamHeroClass::Count), "three branch names per class");
	return Which < EGloamHeroClass::Count && Branch >= 0 && Branch < GloamConst::MasteryBranches ? Names[GloamIndex(Which)][Branch] : FText::GetEmpty();
}

FText GloamRules::KeystoneName(EGloamKeystone Stone)
{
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
	default: return FText::GetEmpty();
	}
}

FText GloamRules::KeystoneBlurb(EGloamKeystone Stone)
{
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
	default:
		return FText::GetEmpty();
	}
}

#undef LOCTEXT_NAMESPACE
