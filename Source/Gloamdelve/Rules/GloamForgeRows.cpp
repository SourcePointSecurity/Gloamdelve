// The tables of the forge: 24 cores, 30 deeds with two endings each, 16 curses, 20 pieces with a story. The text of every rule is made
// from its numbers (GloamGear::Words), so only names and tales are written here. Core/Forge plays every row and says what it is worth:
// oddities and endings stay within four in a hundred, curses are paid for. Run it after a change.
#include "Rules/GloamForge.h"

#define LOCTEXT_NAMESPACE "GloamForgeRows"

namespace GloamForgeRowsLocal
{
	using W = EGloamWhen;
	using D = EGloamDo;
	using I = EGloamIf;
	using S = EGloamStat;
	using P = EGloamPart;
	using F = EGloamFeat;
	using E = EGloamElement;
	using R = FGloamGearRule;
	using FRules = TArray<FGloamGearRule>;

	R All(D What, float A) { return R(W::Always, What, A); }

	struct FCoreMaker
	{
		TArray<FGloamCoreRow> Rows;
		void operator()(const TCHAR* Id, P Part, std::initializer_list<S> Stats, FText Name, FText OddName, FRules Oddity, FText Where = FText::GetEmpty())
		{
			FGloamCoreRow& Row = Rows.AddDefaulted_GetRef();
			Row.Id = Id;
			Row.Part = Part;
			int32 At = 0;
			for (const S Each : Stats) { Row.Stats[At++] = Each; }
			Row.Name = Name;
			Row.OddName = OddName;
			Row.Oddity = MoveTemp(Oddity);
			Row.Where = Where;
		}
	};

	struct FFeatMaker
	{
		TArray<FGloamFeatRow> Rows;
		void operator()(const TCHAR* Id, F What, int32 Need, FText Text, FText First, FRules One, FText Second, FRules Two)
		{
			FGloamFeatRow& Row = Rows.AddDefaulted_GetRef();
			Row.Id = Id;
			Row.What = What;
			Row.Need = Need;
			Row.Text = Text;
			Row.Titles[0] = First;
			Row.Titles[1] = Second;
			Row.Endings[0] = MoveTemp(One);
			Row.Endings[1] = MoveTemp(Two);
		}
	};

	struct FCurseMaker
	{
		TArray<FGloamCurseRow> Rows;
		void operator()(const TCHAR* Id, FText Name, FRules Price, F Turn, int32 Need, FText TurnText, FText TurnedName, FRules Turned)
		{
			FGloamCurseRow& Row = Rows.AddDefaulted_GetRef();
			Row.Id = Id;
			Row.Name = Name;
			Row.Price = MoveTemp(Price);
			Row.Turn = Turn;
			Row.Need = Need;
			Row.TurnText = TurnText;
			Row.TurnedName = TurnedName;
			Row.Turned = MoveTemp(Turned);
		}
	};

	struct FStoryMaker
	{
		TArray<FGloamStoryRow> Rows;
		void operator()(const TCHAR* Id, const TCHAR* Base, EGloamStoryWay Way, FText Name, FText Tale, FRules Rule)
		{
			FGloamStoryRow& Row = Rows.AddDefaulted_GetRef();
			Row.Id = Id;
			Row.Base = Base;
			Row.Way = Way;
			Row.Name = Name;
			Row.Tale = Tale;
			Row.Rule = MoveTemp(Rule);
		}
	};
}

// ---------------------------------------------------------------- Cores. Each oddity gives a little and takes a little.

const TArray<FGloamCoreRow>& GloamForge::Cores()
{
	using namespace GloamForgeRowsLocal;
	static const TArray<FGloamCoreRow> Table = []
	{
		FCoreMaker Row;
		// ---- The regions of round four. Their line is the one that a pattern gives (GloamCraft::SureStat), so the same part never says two things.
		Row(TEXT("HallBrass"), P::HallBrass, { S::Armour, S::Vigor, S::Vigor, S::Vigor }, LOCTEXT("HallBrass", "Hall Brass"), LOCTEXT("HallBrassOdd", "Heavy Hinges"),
			{ All(D::Guard, 0.05f), All(D::Pace, -0.02f) });
		Row(TEXT("KelpCord"), P::KelpCord, { S::Health, S::HealthOnKill, S::Vigor, S::Vigor }, LOCTEXT("KelpCord", "Kelp Cord"), LOCTEXT("KelpCordOdd", "Still Growing"),
			{ R(W::FightEnds, D::Mend, 0.035f), R(W::Hurt, D::Pace, -0.10f).For(1.f).Again(4.f) });
		Row(TEXT("BoilerSlag"), P::BoilerSlag, { S::EmberPower, S::CritDamage, S::HealthOnKill, S::Vigor }, LOCTEXT("BoilerSlag", "Boiler Slag"), LOCTEXT("BoilerSlagOdd", "Never Quite Cold"),
			{ R(W::Beat, D::Round, 0.3f).Again(5.f).Wide(260.f).As(E::Ember), All(D::Loud, 0.20f) });
		Row(TEXT("ReefSplinter"), P::ReefSplinter, { S::CritChance, S::CritDamage, S::Reflex, S::Reflex }, LOCTEXT("ReefSplinter", "Reef Splinter"), LOCTEXT("ReefSplinterOdd", "Keen and Brittle"),
			{ R(W::Crit, D::Again, 0.22f), All(D::Guard, -0.02f) });
		Row(TEXT("VaultSilver"), P::VaultSilver, { S::CastSpeed, S::CooldownCut, S::DodgeRecharge, S::Reflex }, LOCTEXT("VaultSilver", "Vault Silver"), LOCTEXT("VaultSilverOdd", "Ticks by Itself"),
			{ R(W::Beat, D::Sooner, 0.8f).Again(8.f), All(D::Loud, 0.10f) });
		Row(TEXT("ArchiveVellum"), P::ArchiveVellum, { S::Insight, S::Insight, S::Insight, S::Insight }, LOCTEXT("ArchiveVellum", "Archive Vellum"), LOCTEXT("ArchiveVellumOdd", "Written in the Margin"),
			{ R(W::Used, D::Harm, 0.06f).For(2.f).Every(2), All(D::Pace, -0.01f) });
		Row(TEXT("PumpFrost"), P::PumpFrost, { S::BrinePower, S::ManaRegen, S::Clarity, S::Clarity }, LOCTEXT("PumpFrost", "Pump Frost"), LOCTEXT("PumpFrostOdd", "Cold to the Touch"),
			{ R(W::Hurt, D::Round, 0.4f).Again(6.f).Wide(240.f).As(E::Brine), All(D::Haste, -0.01f) });

		// ---- The regions from floor 36 on.
		Row(TEXT("TownSpring"), P::TownSpring, { S::CastSpeed, S::MoveSpeed, S::DodgeRecharge, S::Reflex }, LOCTEXT("TownSpring", "Town Spring"), LOCTEXT("TownSpringOdd", "Overwound"),
			{ R(W::Dodge, D::Haste, 0.09f).For(2.f), R(W::FightEnds, D::Pace, -0.08f).For(4.f) });
		Row(TEXT("SleeperPearl"), P::SleeperPearl, { S::HealthOnKill, S::Luck, S::Health, S::Vigor }, LOCTEXT("SleeperPearl", "Sleeper Pearl"), LOCTEXT("SleeperPearlOdd", "Half Asleep"),
			{ All(D::Harm, 0.08f).Where(I::Still, 1.f), All(D::Pace, -0.02f) });

		// ---- Foes.
		Row(TEXT("ShellPlate"), P::ShellPlate, { S::Armour, S::Health, S::Vigor, S::Vigor }, LOCTEXT("ShellPlate", "Shell Plate"), LOCTEXT("ShellPlateOdd", "Pulled In"),
			{ All(D::Guard, 0.11f).Where(I::Hurting, 0.5f), All(D::Pace, -0.05f).Where(I::Hurting, 0.5f) });
		Row(TEXT("EelNerve"), P::EelNerve, { S::VoltPower, S::CastSpeed, S::Reflex, S::Reflex }, LOCTEXT("EelNerve", "Eel Nerve"), LOCTEXT("EelNerveOdd", "Twitches"),
			{ R(W::Basic, D::Bolt, 0.55f).Every(9).As(E::Volt), R(W::Hurt, D::Gauge, -0.02f) });
		Row(TEXT("MothWax"), P::MothWax, { S::EmberPower, S::SpellPower, S::Insight, S::Insight }, LOCTEXT("MothWax", "Moth Wax"), LOCTEXT("MothWaxOdd", "Drawn to the Light"),
			{ All(D::Harm, 0.10f).Where(I::Dark), All(D::Loud, 0.15f) });
		Row(TEXT("Quill"), P::Quill, { S::CooldownCut, S::ManaRegen, S::Clarity, S::Clarity }, LOCTEXT("Quill", "Quill"), LOCTEXT("QuillOdd", "Light in the Hand"),
			{ All(D::Pace, 0.04f), All(D::Guard, -0.02f) });
		Row(TEXT("BoarTusk"), P::BoarTusk, { S::CritDamage, S::Armour, S::Vigor, S::Vigor }, LOCTEXT("BoarTusk", "Boar Tusk"), LOCTEXT("BoarTuskOdd", "Heavier Blows, Louder Steps"),
			{ R(W::Basic, D::Harm, 0.045f), R(W::Basic, D::Push, 80.f).Every(5), All(D::Loud, 0.25f) });
		Row(TEXT("ToothedWheel"), P::ToothedWheel, { S::CooldownCut, S::CastSpeed, S::Reflex, S::Reflex }, LOCTEXT("ToothedWheel", "Toothed Wheel"), LOCTEXT("ToothedWheelOdd", "Bites Every Twelfth"),
			{ R(W::Basic, D::RoundAt, 0.5f).Every(12).Wide(200.f), All(D::Size, -0.02f) });

		// ---- The drawer: two regions that are new, then beasts, powers and wrecks. Their parts of the game put them there (GloamForge::AddCore).
		Row(TEXT("StairSalt"), P::StairSalt, { S::BrinePower, S::Health, S::Clarity, S::Clarity }, LOCTEXT("StairSalt", "Stair Salt"), LOCTEXT("StairSaltOdd", "Dries the Mouth"),
			{ R(W::Fall, D::Harm, 0.05f).For(3.f), All(D::Tonics, -0.10f) });
		Row(TEXT("Heartroot"), P::Heartroot, { S::Health, S::HealthOnKill, S::Vigor, S::Vigor }, LOCTEXT("Heartroot", "Heartroot"), LOCTEXT("HeartrootOdd", "Takes Hold"),
			{ R(W::Basic, D::Hold, 0.6f).Every(14).Where(I::Small), All(D::Guard, 0.06f).Where(I::Still, 1.f), All(D::Pace, -0.02f) });
		Row(TEXT("WhaleAmber"), P::None, { S::Luck, S::Health, S::Vigor, S::Vigor }, LOCTEXT("WhaleAmber", "Whale Amber"), LOCTEXT("WhaleAmberOdd", "Smells of Money"),
			{ All(D::Filings, 0.15f), All(D::Loud, 0.30f) }, LOCTEXT("WhaleAmberFrom", "A rare beast"));
		Row(TEXT("MoonScale"), P::None, { S::CritChance, S::DodgeRecharge, S::Reflex, S::Reflex }, LOCTEXT("MoonScale", "Moon Scale"), LOCTEXT("MoonScaleOdd", "Slips Away"),
			{ R(W::LateDodge, D::Harm, 0.12f).For(3.f), R(W::Hurt, D::Harm, -0.04f).For(3.f) }, LOCTEXT("MoonScaleFrom", "A rare beast"));
		Row(TEXT("OldKingAntler"), P::None, { S::CritDamage, S::SpellPower, S::Insight, S::Insight }, LOCTEXT("OldKingAntler", "Old King's Antler"), LOCTEXT("OldKingAntlerOdd", "Looks for Its Equal"),
			{ All(D::Harm, 0.06f).Where(I::Large), All(D::Harm, -0.02f).Where(I::Small) }, LOCTEXT("OldKingAntlerFrom", "A rare beast"));
		Row(TEXT("BellBronze"), P::None, { S::SpellPower, S::Armour, S::Vigor, S::Vigor }, LOCTEXT("BellBronze", "Bell Bronze"), LOCTEXT("BellBronzeOdd", "Rings When Struck"),
			{ R(W::Hurt, D::Round, 0.35f).Again(5.f).Wide(300.f), R(W::Hurt, D::Loud, 0.5f).For(5.f) }, LOCTEXT("BellBronzeFrom", "The Bellmen"));
		Row(TEXT("TollCoin"), P::None, { S::Luck, S::CooldownCut, S::Clarity, S::Clarity }, LOCTEXT("TollCoin", "Toll Coin"), LOCTEXT("TollCoinOdd", "Paid in Advance"),
			{ R(W::FightBegins, D::Gauge, 0.12f), R(W::FightEnds, D::Gauge, -0.05f) }, LOCTEXT("TollCoinFrom", "The Toll House"));
		Row(TEXT("KeelIron"), P::None, { S::Armour, S::Health, S::Vigor, S::Vigor }, LOCTEXT("KeelIron", "Keel Iron"), LOCTEXT("KeelIronOdd", "Holds Its Course"),
			{ All(D::Harm, 0.05f).Where(I::Walking, 2.f), All(D::Harm, -0.03f).Where(I::Still, 1.f) }, LOCTEXT("KeelIronFrom", "A wreck"));
		Row(TEXT("DrownedGlass"), P::None, { S::SpellPower, S::Mana, S::Insight, S::Insight }, LOCTEXT("DrownedGlass", "Drowned Glass"), LOCTEXT("DrownedGlassOdd", "Shows What Was"),
			{ All(D::Size, 0.05f), All(D::Life, -0.02f) }, LOCTEXT("DrownedGlassFrom", "A wreck"));
		return Row.Rows;
	}();
	return Table;
}

// ---------------------------------------------------------------- Deeds and their two endings: mostly one that strikes and one that keeps.

const TArray<FGloamFeatRow>& GloamForge::Feats()
{
	using namespace GloamForgeRowsLocal;
	static const TArray<FGloamFeatRow> Table = []
	{
		FFeatMaker Row;
		Row(TEXT("Hundreds"), F::Falls, 400, LOCTEXT("Hundreds", "400 foes felled"),
			LOCTEXT("Hundreds1", "the Reaping"), { R(W::Fall, D::Harm, 0.05f).For(4.f) },
			LOCTEXT("Hundreds2", "the Weary"), { R(W::Fall, D::Mend, 0.015f).Every(5) });
		Row(TEXT("Nightfalls"), F::FallsDark, 80, LOCTEXT("Nightfalls", "80 foes felled in the dark"),
			LOCTEXT("Nightfalls1", "Lightless"), { All(D::Harm, 0.08f).Where(I::Dark) },
			LOCTEXT("Nightfalls2", "Night Eyes"), { All(D::Guard, 0.09f).Where(I::Dark), All(D::Loud, -0.20f) });
		Row(TEXT("Burners"), F::FallsFire, 100, LOCTEXT("Burners", "100 foes felled by fire"),
			LOCTEXT("Burners1", "Cinderborn"), { R(W::Fall, D::RoundAt, 0.8f).Every(3).Wide(240.f).As(E::Ember) },
			LOCTEXT("Burners2", "Well Tempered"), { All(D::Harm, 0.05f).Where(I::Ailing) });
		Row(TEXT("Stormwater"), F::FallsStorm, 100, LOCTEXT("Stormwater", "100 foes felled by water or lightning"),
			LOCTEXT("Stormwater1", "Stormwater"), { R(W::Skill, D::Bolt, 0.6f).Every(6).As(E::Volt) },
			LOCTEXT("Stormwater2", "Low Tide"), { R(W::Skill, D::Weaken, 0.075f).For(3.f).Again(2.f) });
		Row(TEXT("Drownings"), F::FallsWater, 80, LOCTEXT("Drownings", "80 foes felled by water"),
			LOCTEXT("Drownings1", "the Undertow"), { R(W::Fall, D::RoundAt, 0.7f).Every(5).Wide(260.f).As(E::Brine) },
			LOCTEXT("Drownings2", "the Slack"), { R(W::Fall, D::Gauge, 0.03f).Every(2) });
		Row(TEXT("SickRoom"), F::FallsAiling, 120, LOCTEXT("SickRoom", "120 burning, chilled or jolted foes felled"),
			LOCTEXT("SickRoom1", "Bitter Medicine"), { All(D::Harm, 0.05f).Where(I::Ailing) },
			LOCTEXT("SickRoom2", "Quarantine"), { All(D::Guard, 0.05f).Where(I::Crowded, 3.f) });
		Row(TEXT("LongShots"), F::FallsFar, 100, LOCTEXT("LongShots", "100 foes felled beyond 7 meters"),
			LOCTEXT("LongShots1", "Far Sight"), { All(D::Harm, 0.06f).Where(I::Far, 700.f) },
			LOCTEXT("LongShots2", "Safe Distance"), { All(D::Guard, 0.06f).Where(I::Lone) });
		Row(TEXT("ArmsLength"), F::FallsNear, 120, LOCTEXT("ArmsLength", "120 foes felled within 3 meters"),
			LOCTEXT("ArmsLength1", "Arm's Length"), { All(D::Harm, 0.05f).Where(I::Near, 300.f) },
			LOCTEXT("ArmsLength2", "Thick of It"), { All(D::Guard, 0.06f).Where(I::Crowded, 3.f) });
		Row(TEXT("Backs"), F::FallsBehind, 50, LOCTEXT("Backs", "50 foes felled from behind"),
			LOCTEXT("Backs1", "the Unseen"), { All(D::Harm, 0.09f).Where(I::Behind) },
			LOCTEXT("Backs2", "Soft Soles"), { All(D::Loud, -0.30f), All(D::Pace, 0.02f) });
		Row(TEXT("Clean"), F::FallsCrit, 100, LOCTEXT("Clean", "100 foes felled by critical hits"),
			LOCTEXT("Clean1", "Clean Edges"), { R(W::Crit, D::Harm, 0.035f).For(2.f) },
			LOCTEXT("Clean2", "Lucky Dents"), { R(W::Crit, D::Sooner, 0.3f).Again(2.f) });
		Row(TEXT("LastLegs"), F::FallsHurting, 60, LOCTEXT("LastLegs", "60 foes felled with less than 40% health"),
			LOCTEXT("LastLegs1", "Cornered"), { All(D::Harm, 0.10f).Where(I::Hurting, 0.4f) },
			LOCTEXT("LastLegs2", "Stubborn"), { All(D::Guard, 0.12f).Where(I::Hurting, 0.4f) });
		Row(TEXT("Unhurt"), F::FallsHale, 200, LOCTEXT("Unhurt", "200 foes felled with more than 90% health"),
			LOCTEXT("Unhurt1", "Unmarked"), { All(D::Harm, 0.05f).Where(I::Hale, 0.9f) },
			LOCTEXT("Unhurt2", "Polished"), { R(W::FightBegins, D::Ward, 0.035f) });
		Row(TEXT("PlainWork"), F::FallsBasic, 200, LOCTEXT("PlainWork", "200 foes felled by the basic attack"),
			LOCTEXT("PlainWork1", "Plain Work"), { R(W::Basic, D::Harm, 0.05f) },
			LOCTEXT("PlainWork2", "Good Habits"), { R(W::Basic, D::Haste, 0.06f).For(3.f).Every(10) });
		Row(TEXT("Craft"), F::FallsSkill, 200, LOCTEXT("Craft", "200 foes felled by skills"),
			LOCTEXT("Craft1", "Long Studied"), { R(W::Skill, D::Harm, 0.05f) },
			LOCTEXT("Craft2", "Wide Read"), { All(D::Size, 0.05f) });
		Row(TEXT("Throngs"), F::FallsCrowd, 100, LOCTEXT("Throngs", "100 foes felled with four or more around you"),
			LOCTEXT("Throngs1", "Elbow Room"), { R(W::Beat, D::Round, 0.4f).Again(4.f).Wide(260.f).Where(I::Crowded, 3.f) },
			LOCTEXT("Throngs2", "Unmoved"), { All(D::Guard, 0.06f).Where(I::Crowded, 3.f) });
		Row(TEXT("Dancers"), F::FallsDodged, 80, LOCTEXT("Dancers", "80 foes felled within 2 s of a dodge"),
			LOCTEXT("Dancers1", "Counterstep"), { All(D::Harm, 0.075f).Where(I::Dodged, 1.5f) },
			LOCTEXT("Dancers2", "Never There"), { R(W::Dodge, D::Pace, 0.12f).For(2.f) });
		Row(TEXT("Elites"), F::Elites, 25, LOCTEXT("Elites", "25 elites felled"),
			LOCTEXT("Elites1", "Head Taker"), { All(D::Harm, 0.05f).Where(I::Large) },
			LOCTEXT("Elites2", "Trophy"), { R(W::EliteFall, D::Mend, 0.135f) });
		Row(TEXT("Leaders"), F::Leaders, 15, LOCTEXT("Leaders", "15 leaders of a pack felled"),
			LOCTEXT("Leaders1", "Mutiny"), { R(W::EliteFall, D::Round, 1.2f).Wide(500.f) },
			LOCTEXT("Leaders2", "The Word"), { R(W::FightBegins, D::Harm, 0.095f).For(5.f) });
		Row(TEXT("Finishers"), F::Finishers, 30, LOCTEXT("Finishers", "30 foes felled while they stood open"),
			LOCTEXT("Finishers1", "Full Stop"), { All(D::Harm, 0.09f).Where(I::Failing, 0.3f) },
			LOCTEXT("Finishers2", "Second Wind"), { R(W::EliteFall, D::Sooner, 3.f) });
		Row(TEXT("ThreeCrowns"), F::Bosses, 3, LOCTEXT("ThreeCrowns", "3 bosses felled"),
			LOCTEXT("ThreeCrowns1", "Kingless"), { All(D::Harm, 0.06f).Where(I::Fresh, 0.7f) },
			LOCTEXT("ThreeCrowns2", "Crowned"), { All(D::Life, 0.04f) });
		Row(TEXT("Sober"), F::BossDry, 1, LOCTEXT("Sober", "A boss felled without a tonic"),
			LOCTEXT("Sober1", "Sober"), { All(D::Harm, 0.05f).Where(I::Dry) },
			LOCTEXT("Sober2", "the Full Flask"), { All(D::Tonics, 0.135f) });
		Row(TEXT("Spotless"), F::BossClean, 1, LOCTEXT("Spotless", "A boss felled with at most three blows taken"),
			LOCTEXT("Spotless1", "Spotless"), { All(D::Harm, 0.05f).Where(I::Hale, 0.8f) },
			LOCTEXT("Spotless2", "Untouched"), { R(W::Beat, D::Ward, 0.03f).Again(24.f) });
		Row(TEXT("ByAThread"), F::BossHurting, 1, LOCTEXT("ByAThread", "A boss felled with less than 30% health left"),
			LOCTEXT("ByAThread1", "By a Thread"), { All(D::Harm, 0.12f).Where(I::Hurting, 0.3f) },
			LOCTEXT("ByAThread2", "Not Yet"), { R(W::Hurt, D::Ward, 0.095f).Where(I::Hurting, 0.3f).Again(20.f) });
		Row(TEXT("LateSteps"), F::LateDodges, 40, LOCTEXT("LateSteps", "40 dodges at the last moment"),
			LOCTEXT("LateSteps1", "Hair's Breadth"), { R(W::LateDodge, D::Round, 0.75f).Wide(280.f).Again(1.5f) },
			LOCTEXT("LateSteps2", "Held Breath"), { R(W::LateDodge, D::Gauge, 0.10f).Again(1.5f) });
		Row(TEXT("Alchemy"), F::Reactions, 80, LOCTEXT("Alchemy", "80 foes caught in reactions"),
			LOCTEXT("Alchemy1", "Bad Mixture"), { R(W::Skill, D::RoundAt, 0.7f).Every(7).Wide(220.f).As(E::Volt) },
			LOCTEXT("Alchemy2", "Good Mixture"), { R(W::Used, D::Mend, 0.01f).Again(4.f) });
		Row(TEXT("TheHouse"), F::Places, 40, LOCTEXT("TheHouse", "40 foes struck by things of the rooms"),
			LOCTEXT("TheHouse1", "House Rules"), { R(W::Basic, D::Push, 120.f).Every(5), R(W::Basic, D::Harm, 0.03f) },
			LOCTEXT("TheHouse2", "Well Placed"), { All(D::Guard, 0.06f).Where(I::Still, 1.f) });
		Row(TEXT("Nosy"), F::Secrets, 12, LOCTEXT("Nosy", "12 secret places found"),
			LOCTEXT("Nosy1", "the Curious"), { All(D::Luck, 0.06f) },
			LOCTEXT("Nosy2", "the Thorough"), { All(D::Filings, 0.12f) });
		Row(TEXT("DryRoad"), F::FloorsDry, 6, LOCTEXT("DryRoad", "6 floors without a tonic"),
			LOCTEXT("DryRoad1", "Dry Road"), { All(D::Guard, 0.05f).Where(I::Dry) },
			LOCTEXT("DryRoad2", "Rationed"), { R(W::Tonic, D::Harm, 0.12f).For(8.f) });
		Row(TEXT("Calm"), F::FloorsCalm, 6, LOCTEXT("Calm", "6 floors without falling below half health"),
			LOCTEXT("Calm1", "the Even Hand"), { All(D::Harm, 0.04f).Where(I::Hale, 0.5f) },
			LOCTEXT("Calm2", "the Calm"), { R(W::Floor, D::Ward, 0.15f) });
		Row(TEXT("Wreckage"), F::Smashed, 250, LOCTEXT("Wreckage", "250 things smashed"),
			LOCTEXT("Wreckage1", "Bull at a Gate"), { All(D::Harm, 0.05f).Where(I::Walking, 1.5f) },
			LOCTEXT("Wreckage2", "Magpie"), { All(D::Filings, 0.10f), All(D::Luck, 0.02f) });
		return Row.Rows;
	}();
	return Table;
}

// ---------------------------------------------------------------- Curses. The way out always leads through what the price asks for.

const TArray<FGloamCurseRow>& GloamForge::Curses()
{
	using namespace GloamForgeRowsLocal;
	static const TArray<FGloamCurseRow> Table = []
	{
		FCurseMaker Row;
		Row(TEXT("Thirsty"), LOCTEXT("Thirsty", "Thirsty"), { R(W::Floor, D::Tonic, -1.f) },
			F::FallsDark, 60, LOCTEXT("ThirstyTurn", "Fell 60 foes in the dark"),
			LOCTEXT("ThirstyTurned", "Quenched"), { All(D::Tonics, 0.60f).Where(I::Dry), R(W::Tonic, D::Ward, 0.05f) });
		Row(TEXT("Leaden"), LOCTEXT("Leaden", "Leaden"), { All(D::Pace, -0.10f) },
			F::LateDodges, 25, LOCTEXT("LeadenTurn", "Dodge 25 blows at the last moment"),
			LOCTEXT("LeadenTurned", "Featherweight"), { All(D::Pace, 0.07f) });
		Row(TEXT("Chattering"), LOCTEXT("Chattering", "Chattering"), { All(D::Loud, 0.80f), All(D::Guard, -0.05f) },
			F::Leaders, 8, LOCTEXT("ChatteringTurn", "Fell 8 leaders of a pack"),
			LOCTEXT("ChatteringTurned", "Tight-Lipped"), { All(D::Loud, -0.40f), All(D::Harm, 0.08f).Where(I::Fresh, 0.8f) });
		Row(TEXT("Hungry"), LOCTEXT("Hungry", "Hungry"), { R(W::Beat, D::Self, 0.012f).Again(3.f) },
			F::Falls, 200, LOCTEXT("HungryTurn", "Feed it: fell 200 foes"),
			LOCTEXT("HungryTurned", "Well Fed"), { R(W::Fall, D::Mend, 0.02f).Every(3) });
		Row(TEXT("Jealous"), LOCTEXT("Jealous", "Jealous"), { R(W::Skill, D::Harm, -0.12f) },
			F::FallsBasic, 120, LOCTEXT("JealousTurn", "Fell 120 foes with the basic attack"),
			LOCTEXT("JealousTurned", "Devoted"), { R(W::Basic, D::Harm, 0.10f) });
		Row(TEXT("Proud"), LOCTEXT("Proud", "Proud"), { R(W::Basic, D::Harm, -0.12f) },
			F::FallsSkill, 120, LOCTEXT("ProudTurn", "Fell 120 foes with skills"),
			LOCTEXT("ProudTurned", "Accomplished"), { R(W::Skill, D::Harm, 0.08f) });
		Row(TEXT("Brittle"), LOCTEXT("Brittle", "Brittle"), { All(D::Life, -0.12f) },
			F::FloorsCalm, 4, LOCTEXT("BrittleTurn", "Leave 4 floors without falling below half health"),
			LOCTEXT("BrittleTurned", "Annealed"), { All(D::Life, 0.07f) });
		Row(TEXT("Leaking"), LOCTEXT("Leaking", "Leaking"), { R(W::Beat, D::Gauge, -0.05f).Again(2.f) },
			F::Skills, 200, LOCTEXT("LeakingTurn", "Use 200 skills"),
			LOCTEXT("LeakingTurned", "Brimming"), { R(W::Beat, D::Gauge, 0.05f).Again(2.f) });
		Row(TEXT("Grudging"), LOCTEXT("Grudging", "Grudging"), { All(D::Harm, -0.18f).Where(I::Large) },
			F::Elites, 15, LOCTEXT("GrudgingTurn", "Fell 15 elites"),
			LOCTEXT("GrudgingTurned", "Vindicated"), { All(D::Harm, 0.10f).Where(I::Large) });
		Row(TEXT("Shy"), LOCTEXT("Shy", "Shy"), { All(D::Harm, -0.15f).Where(I::Near, 350.f) },
			F::FallsNear, 80, LOCTEXT("ShyTurn", "Fell 80 foes within 3 meters all the same"),
			LOCTEXT("ShyTurned", "Bold"), { All(D::Harm, 0.09f).Where(I::Near, 350.f) });
		Row(TEXT("Homesick"), LOCTEXT("Homesick", "Homesick"), { All(D::Harm, -0.14f).Where(I::FirstMinute, 90.f) },
			F::Shrines, 5, LOCTEXT("HomesickTurn", "Use 5 shrines"),
			LOCTEXT("HomesickTurned", "Well Traveled"), { All(D::Harm, 0.12f).Where(I::FirstMinute, 60.f) });
		Row(TEXT("Miserly"), LOCTEXT("Miserly", "Miserly"), { All(D::Filings, -0.40f), All(D::Luck, -0.08f) },
			F::Chests, 20, LOCTEXT("MiserlyTurn", "Open 20 chests"),
			LOCTEXT("MiserlyTurned", "Generous"), { All(D::Filings, 0.25f), All(D::Luck, 0.05f) });
		Row(TEXT("Vengeful"), LOCTEXT("Vengeful", "Vengeful"), { R(W::Crit, D::Self, 0.01f).Again(1.f) },
			F::FallsCrit, 80, LOCTEXT("VengefulTurn", "Fell 80 foes with critical hits"),
			LOCTEXT("VengefulTurned", "Forgiving"), { R(W::Crit, D::Mend, 0.008f).Again(1.f) });
		Row(TEXT("Restless"), LOCTEXT("Restless", "Restless"), { All(D::Guard, -0.18f).Where(I::Still, 0.8f) },
			F::FallsDodged, 60, LOCTEXT("RestlessTurn", "Fell 60 foes within 2 s of a dodge"),
			LOCTEXT("RestlessTurned", "Unresting"), { All(D::Harm, 0.08f).Where(I::Walking, 1.f) });
		Row(TEXT("Moonstruck"), LOCTEXT("Moonstruck", "Moonstruck"), { R(W::Dodge, D::Gauge, -0.10f) },
			F::Reactions, 60, LOCTEXT("MoonstruckTurn", "Catch 60 foes in reactions"),
			LOCTEXT("MoonstruckTurned", "Moonlit Path"), { R(W::Dodge, D::Round, 0.8f).Wide(260.f).As(E::Volt).Again(1.f) });
		Row(TEXT("Doomed"), LOCTEXT("Doomed", "Doomed"), { All(D::Guard, -0.12f) },
			F::Bosses, 2, LOCTEXT("DoomedTurn", "Fell 2 bosses while you wear it"),
			LOCTEXT("DoomedTurned", "Spared"), { All(D::Guard, 0.07f), R(W::Hurt, D::Round, 0.4f).Wide(300.f).Again(6.f) });
		return Row.Rows;
	}();
	return Table;
}

// ---------------------------------------------------------------- Pieces with a story. Clothes and jewels only, so that every class may wear all of them.

const TArray<FGloamStoryRow>& GloamForge::Stories()
{
	using namespace GloamForgeRowsLocal;
	using Way = EGloamStoryWay;
	static const TArray<FGloamStoryRow> Table = []
	{
		FStoryMaker Row;
		Row(TEXT("BroodMother"), TEXT("TarRing"), Way::Nest, LOCTEXT("BroodMother", "Brood Mother's Ring"),
			LOCTEXT("BroodMotherTale", "It lay in the middle of the nest, under the last egg. Something had polished it for years."),
			{ R(W::Fall, D::Bolt, 0.9f).Every(2).As(E::Brine) });
		Row(TEXT("WarmStraw"), TEXT("SiltWaders"), Way::Nest, LOCTEXT("WarmStraw", "Boots Full of Straw"),
			LOCTEXT("WarmStrawTale", "Someone hid in the nest for a whole winter, and was not eaten."),
			{ R(W::FightEnds, D::Mend, 0.09f), All(D::Loud, -0.25f) });
		Row(TEXT("LeftHand"), TEXT("WireMitts"), Way::Mirror, LOCTEXT("LeftHand", "The Other One's Gloves"),
			LOCTEXT("LeftHandTale", "Both are left gloves. You took them off yourself, and you were still wearing yours."),
			{ R(W::Basic, D::Again, 1.f).Every(8) });
		Row(TEXT("Silvering"), TEXT("SaltLocket"), Way::Mirror, LOCTEXT("Silvering", "Silvering"),
			LOCTEXT("SilveringTale", "The back of a mirror, folded small. It keeps whatever last looked into it."),
			{ R(W::Hurt, D::Round, 1.1f).Wide(350.f).Again(8.f), All(D::Guard, 0.04f) });
		Row(TEXT("LastChart"), TEXT("ChartCap"), Way::Mapmaker, LOCTEXT("LastChart", "The Last Chart, Folded"),
			LOCTEXT("LastChartTale", "She drew the way out, folded a hat from it and stayed."),
			{ All(D::Pace, 0.10f).Where(I::FirstMinute, 45.f), All(D::Harm, 0.10f).Where(I::FirstMinute, 45.f) });
		Row(TEXT("TrueNorth"), TEXT("BrokenCompass"), Way::Mapmaker, LOCTEXT("TrueNorth", "True North"),
			LOCTEXT("TrueNorthTale", "It points at whoever is strongest in the room. Mostly it turns away from you."),
			{ All(D::Harm, 0.12f).Where(I::Large), All(D::Harm, -0.03f).Where(I::Small) });
		Row(TEXT("FalseBottom"), TEXT("SignalCoat"), Way::Smuggler, LOCTEXT("FalseBottom", "Coat With a False Lining"),
			LOCTEXT("FalseBottomTale", "Nine pockets, and a tenth that only opens when nobody asks."),
			{ R(W::Floor, D::Tonic, 1.f), All(D::Filings, 0.10f) });
		Row(TEXT("HushMoney"), TEXT("TwinBand"), Way::Smuggler, LOCTEXT("HushMoney", "Hush Money"),
			LOCTEXT("HushMoneyTale", "Two rings welded into one, so that neither half can talk."),
			{ All(D::Loud, -0.50f), All(D::Harm, 0.12f).Where(I::Fresh, 0.9f) });
		Row(TEXT("LowNote"), TEXT("TallyWhistle"), Way::Choir, LOCTEXT("LowNote", "The Lowest Note"),
			LOCTEXT("LowNoteTale", "A whistle too deep to hear. The choir stopped to listen, and never went on."),
			{ R(W::Used, D::Round, 1.4f).Every(6).Wide(420.f), R(W::Skill, D::Stagger, 1.f).Every(8) });
		Row(TEXT("WetSheets"), TEXT("ReadingHood"), Way::Choir, LOCTEXT("WetSheets", "Hood of Wet Pages"),
			LOCTEXT("WetSheetsTale", "All the parts are sewn in, and one line is yours."),
			{ R(W::Used, D::Sooner, 1.f).Every(4) });
		Row(TEXT("OldEnemy"), TEXT("KettleHelm"), Way::OldBoss, LOCTEXT("OldEnemy", "Helm of an Old Enemy"),
			LOCTEXT("OldEnemyTale", "The dent is from last time. So is the respect."),
			{ All(D::Guard, 0.12f).Where(I::Hurting, 0.35f), R(W::Hurt, D::Harm, 0.10f).For(3.f) });
		Row(TEXT("SecondCrown"), TEXT("CogRing"), Way::OldBoss, LOCTEXT("SecondCrown", "The Smaller Crown"),
			LOCTEXT("SecondCrownTale", "It fell twice from the same head. The second time it was yours."),
			{ R(W::EliteFall, D::Harm, 0.20f).For(8.f) });
		Row(TEXT("Moult"), TEXT("SailclothJerkin"), Way::Den, LOCTEXT("Moult", "The Molt"),
			LOCTEXT("MoultTale", "The beast had outgrown it. You have not."),
			{ R(W::Hurt, D::Ward, 0.09f).Again(15.f) });
		Row(TEXT("MilkTooth"), TEXT("KnottedRing"), Way::Den, LOCTEXT("MilkTooth", "Milk Tooth"),
			LOCTEXT("MilkToothTale", "As long as a finger. Whatever lost it was very young."),
			{ R(W::Fall, D::Harm, 0.04f).For(6.f), R(W::Fall, D::Haste, 0.05f).For(6.f) });
		Row(TEXT("Receipt"), TEXT("DocksideBoots"), Way::Debt, LOCTEXT("Receipt", "Paid in Full"),
			LOCTEXT("ReceiptTale", "The bill is nailed under the sole. You hear it with every step."),
			{ All(D::Life, 0.06f), All(D::Luck, 0.05f) });
		Row(TEXT("Collateral"), TEXT("PlumbPendant"), Way::Debt, LOCTEXT("Collateral", "Collateral"),
			LOCTEXT("CollateralTale", "They kept it until you had paid. It is lighter than you remember."),
			{ R(W::FightBegins, D::Gauge, 0.35f) });
		Row(TEXT("ThankYou"), TEXT("ReedSlippers"), Way::Spared, LOCTEXT("ThankYou", "Slippers, With Thanks"),
			LOCTEXT("ThankYouTale", "Left at the hatch with a note: you had me, and you put it down."),
			{ R(W::Dodge, D::Mend, 0.02f).Again(3.f), All(D::Pace, 0.03f) });
		Row(TEXT("OneShot"), TEXT("CinderBand"), Way::Spared, LOCTEXT("OneShot", "The Shot Not Fired"),
			LOCTEXT("OneShotTale", "A bullet, hammered into a ring by the one it was meant for."),
			{ R(W::Beat, D::Harm, 0.45f).For(2.f).Again(15.f) });
		Row(TEXT("LongWay"), TEXT("CordedVial"), Way::Errand, LOCTEXT("LongWay", "The Long Way Round"),
			LOCTEXT("LongWayTale", "You carried it four floors for someone who then said: keep it."),
			{ R(W::Tonic, D::Round, 3.f).Wide(450.f).As(E::Ember), All(D::Tonics, 0.15f) });
		Row(TEXT("SpareKeys"), TEXT("LinesmansGrips"), Way::Errand, LOCTEXT("SpareKeys", "Gloves With Spare Keys"),
			LOCTEXT("SpareKeysTale", "Forty keys, all bent. One of them fits, whatever it is."),
			{ R(W::LateDodge, D::Sooner, 2.f).Again(2.f), All(D::Luck, 0.06f) });
		return Row.Rows;
	}();
	return Table;
}

#undef LOCTEXT_NAMESPACE
