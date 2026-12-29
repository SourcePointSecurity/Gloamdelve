// Written by Tools/make_arms_rows.py from Tables/arms_*. Do not change by hand: change the tables and write it again.
#include "Rules/GloamReachGear.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamVigil.h"

#define LOCTEXT_NAMESPACE "GloamArmoury"

namespace GloamArmouryRowsLocal
{
	using M = EGloamMove;
	using S = EGloamStat;
	using B = EGloamBiome;
	using K = EGloamFoeKind;
	using Q = EGloamRarity;
	constexpr uint64 Wizard = GloamRulesInner::ClassBit(EGloamHeroClass::Wizard);
	constexpr uint64 Bellwarden = GloamRulesInner::ClassBit(EGloamHeroClass::Bellwarden);
	constexpr uint64 Harrier = GloamRulesInner::ClassBit(EGloamHeroClass::Harrier);
	constexpr uint64 Wickblade = GloamRulesInner::ClassBit(EGloamHeroClass::Wickblade);
	constexpr uint64 Clockwright = GloamRulesInner::ClassBit(EGloamHeroClass::Clockwright);
	constexpr uint64 Everybody = ~0ull;

	FGloamAffix L(EGloamStat Stat, float Value)
	{
		FGloamAffix Line;
		Line.Stat = Stat;
		Line.Value = Value;
		return Line;
	}
}

const TArray<FGloamFamilyRow>& GloamArmoury::Families()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamFamilyRow> Rows = []()
	{
		TArray<FGloamFamilyRow> R;
		R.Add({ TEXT("Staves"), LOCTEXT("FamilyStaves", "Staves"), Wizard | Clockwright, TEXT("Staff"), TEXT("Staff"), TEXT("Lampstaff"), 20.f, { { M::Jab, 220.f, 0.34f }, { M::Fan, 900.f, 0.5f, 0.f, 3 }, { M::Ring, 200.f, 0.6f } } });
		R.Add({ TEXT("Lamps"), LOCTEXT("FamilyLamps", "Lamps"), Wizard | Wickblade, TEXT("Lamp"), TEXT("OneHanded"), TEXT("SnuffLamp"), 30.f, { { M::Spot, 280.f, 0.55f, 120.f }, { M::Cone, 320.f, 0.5f, 60.f }, { M::Toss, 450.f, 0.5f } } });
		R.Add({ TEXT("Chimes"), LOCTEXT("FamilyChimes", "Chimes"), Wizard | Bellwarden, TEXT("Chime"), TEXT("TwoHanded"), TEXT("TuningFork"), 25.f, { { M::Jab, 700.f, 0.36f }, { M::Slam, 200.f, 0.6f }, { M::Cone, 420.f, 0.55f, 70.f } } });
		R.Add({ TEXT("Spears"), LOCTEXT("FamilySpears", "Spears"), Wizard | Harrier, TEXT("Spear"), TEXT("TwoHanded"), TEXT("AnchorHook"), 35.f, { { M::Ring, 240.f, 0.62f }, { M::Pull, 320.f, 0.48f }, { M::Toss, 600.f, 0.6f } } });
		R.Add({ TEXT("Mauls"), LOCTEXT("FamilyMauls", "Mauls"), Bellwarden | Clockwright, TEXT("TwoHanded"), TEXT("TwoHanded"), TEXT("ClapperMaul"), 70.f, { { M::Lunge, 240.f, 0.6f }, { M::Cut, 260.f, 0.75f, 200.f }, { M::Cone, 300.f, 0.65f, 60.f } } });
		R.Add({ TEXT("Hooks"), LOCTEXT("FamilyHooks", "Hooks"), Bellwarden | Harrier, TEXT("TwoHanded"), TEXT("TwoHanded"), TEXT("AnchorHook"), 45.f, { { M::Slam, 180.f, 0.6f }, { M::Cut, 320.f, 0.6f, 180.f }, { M::Jab, 420.f, 0.45f } } });
		R.Add({ TEXT("Blades"), LOCTEXT("FamilyBlades", "Blades"), Bellwarden | Wickblade, TEXT("Blade"), TEXT("OneHanded"), TEXT("GlassStilettos"), 40.f, { { M::Ring, 210.f, 0.6f }, { M::Lunge, 280.f, 0.4f }, { M::Spot, 200.f, 0.6f, 120.f } } });
		R.Add({ TEXT("Fists"), LOCTEXT("FamilyFists", "Fists"), Bellwarden | Clockwright, TEXT("Fists"), TEXT("Unarmed"), TEXT("BrassBuckler"), 30.f, { { M::Slam, 160.f, 0.44f }, { M::Cut, 170.f, 0.34f, 140.f }, { M::Pull, 220.f, 0.4f } } });
		R.Add({ TEXT("Bows"), LOCTEXT("FamilyBows", "Bows"), Harrier | Wickblade, TEXT("Bow"), TEXT("Bow"), TEXT("ReelBow"), 15.f, { { M::Fan, 800.f, 0.55f, 0.f, 3 }, { M::Spot, 700.f, 0.6f, 120.f }, { M::Shot, 1000.f, 0.3f } } });
		R.Add({ TEXT("Guns"), LOCTEXT("FamilyGuns", "Guns"), Harrier | Clockwright, TEXT("Barrel"), TEXT("Barrel"), TEXT("HarpoonGun"), 25.f, { { M::Cone, 350.f, 0.45f, 50.f }, { M::Shot, 1500.f, 0.6f }, { M::Fan, 600.f, 0.6f, 0.f, 5 } } });
		R.Add({ TEXT("Knives"), LOCTEXT("FamilyKnives", "Knives"), Harrier | Wickblade, TEXT("Knives"), TEXT("Knives"), TEXT("HookKnives"), 15.f, { { M::Lunge, 260.f, 0.3f }, { M::Toss, 400.f, 0.36f }, { M::Ring, 150.f, 0.4f } } });
		R.Add({ TEXT("Tools"), LOCTEXT("FamilyTools", "Tools"), Wickblade | Clockwright, TEXT("Tool"), TEXT("OneHanded"), TEXT("SpringHammer"), 35.f, { { M::Cut, 200.f, 0.46f, 140.f }, { M::Pull, 260.f, 0.46f }, { M::Shot, 600.f, 0.4f } } });
		for (auto& Family : R) { GloamVigil::Extend(Family.ClassMask); }
		return R;
	}();
	return Rows;
}

const TArray<FGloamKindRow>& GloamArmoury::Kinds()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamKindRow> Rows = []()
	{
		TArray<FGloamKindRow> R;
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("Lampstaff");
			Row.Family = TEXT("Staves");
			Row.Name = LOCTEXT("Lampstaff", "Lampstaff");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 170.f;
			Row.SpareFit[0] = 1.06f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Shot, 1400.f, 0.42f }, { M::Shot, 1400.f, 0.42f }, { M::Shot, 1400.f, 0.42f }, { M::Shot, 1400.f, 0.42f } };
			Row.HeldEnd = { { M::Fan, 1400.f, 0.3f, 0.f, 3 } };
			Row.StepBlow = { M::Shot, 1400.f, 0.3f };
			Row.StepWork = { { TEXT("burn"), 1.5f } };
			Row.HeldText = LOCTEXT("LampstaffHeld", "Three darts at once.");
			Row.StepText = LOCTEXT("LampstaffStep", "A dart that leaves fire for 1.5 seconds.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldLampstaff");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("BrassRod");
			Row.Family = TEXT("Staves");
			Row.Name = LOCTEXT("BrassRod", "Brass Rod");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 90.f;
			Row.Fit = 1.14f;
			Row.SpareFit[1] = 0.78f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Shot, 700.f, 0.36f }, { M::Shot, 700.f, 0.36f }, { M::Shot, 700.f, 0.36f }, { M::Cut, 180.f, 0.44f, 90.f } };
			Row.HeldEnd = { { M::Cone, 360.f, 0.3f, 90.f } };
			Row.StepBlow = { M::Cut, 200.f, 0.35f, 120.f };
			Row.Habit = { { TEXT("heavy"), 0.25f }, { TEXT("push"), 120.f } };
			Row.HeldWork = { { TEXT("push"), 360.f } };
			Row.HabitText = LOCTEXT("BrassRodHabit", "Hits 25% harder and pushes, at half the range.");
			Row.HeldText = LOCTEXT("BrassRodHeld", "A push of 3.6 meters.");
			Row.StepText = LOCTEXT("BrassRodStep", "A wide swing.");
			Row.Stats = { L(S::WeaponDamage, 9.5f), L(S::CastSpeed, 0.15f) };
			Row.Mesh = TEXT("SM_HeldBrassRod");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("DriftCrook");
			Row.Family = TEXT("Staves");
			Row.Name = LOCTEXT("DriftCrook", "Drift Crook");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 165.f;
			Row.Fit = 0.78f;
			Row.SpareFit[0] = 1.18f;
			Row.SpareFit[1] = 1.08f;
			Row.SpareFit[2] = 1.16f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Shot, 1100.f, 0.6f }, { M::Shot, 1100.f, 0.6f } };
			Row.HeldEnd = { { M::Spot, 1100.f, 0.2f, 150.f, 1, 5, 0.4f } };
			Row.StepBlow = { M::Ring, 150.f, 0.2f, 0.f, 1, 5, 0.4f };
			Row.Habit = { { TEXT("through"), 9.f }, { TEXT("meet"), 180.f, 0.5f } };
			Row.HeldWork = { { TEXT("halt"), 2.f } };
			Row.StepWork = { { TEXT("orbit"), 2.f } };
			Row.HabitText = LOCTEXT("DriftCrookHabit", "Slow orbs pass through foes. Two that meet burst.");
			Row.HeldText = LOCTEXT("DriftCrookHeld", "The orb stops where you let go and hums for 2 seconds.");
			Row.StepText = LOCTEXT("DriftCrookStep", "An orb circles you for 2 seconds.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::Mana, 8.f) };
			Row.Mesh = TEXT("SM_HeldDriftCrook");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("SoundingPole");
			Row.Family = TEXT("Staves");
			Row.Name = LOCTEXT("SoundingPole", "Sounding Pole");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 190.f;
			Row.SpareFit[0] = 1.14f;
			Row.SpareFit[2] = 1.16f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Spot, 650.f, 0.55f, 120.f }, { M::Spot, 650.f, 0.55f, 120.f }, { M::Spot, 900.f, 0.7f, 120.f } };
			Row.HeldEnd = { { M::Spot, 1000.f, 0.3f, 120.f, 1, 4, 0.12f } };
			Row.StepBlow = { M::Spot, 0.f, 0.35f, 120.f };
			Row.Habit = { { TEXT("lift"), 3.f, 0.6f } };
			Row.HeldWork = { { TEXT("line"), 1000.f } };
			Row.HabitText = LOCTEXT("SoundingPoleHabit", "The third spout lifts a small foe for 0.6 seconds.");
			Row.HeldText = LOCTEXT("SoundingPoleHeld", "Four spouts in a line, 10 meters long.");
			Row.StepText = LOCTEXT("SoundingPoleStep", "A spout where you stood.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::Health, 10.f) };
			Row.Mesh = TEXT("SM_HeldSoundingPole");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("SwingLamp");
			Row.Family = TEXT("Lamps");
			Row.Name = LOCTEXT("SwingLamp", "Swing Lamp");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 60.f;
			Row.Fit = 0.86f;
			Row.Gather = 0.5f;
			Row.Row = { { M::Cut, 260.f, 0.48f, 160.f }, { M::Cut, 260.f, 0.48f, 160.f }, { M::Ring, 240.f, 0.6f } };
			Row.HeldEnd = { { M::Ring, 240.f, 0.1f, 0.f, 1, 5, 0.4f } };
			Row.StepBlow = { M::Toss, 500.f, 0.45f };
			Row.Habit = { { TEXT("flame"), 3.f, 1.5f, 0.5f } };
			Row.HeldWork = { { TEXT("free"), 1.f } };
			Row.HabitText = LOCTEXT("SwingLampHabit", "Every third hit leaves a flame for 1.5 seconds.");
			Row.HeldText = LOCTEXT("SwingLampHeld", "Whirls for as long as you hold, 2 seconds at most.");
			Row.StepText = LOCTEXT("SwingLampStep", "Thrown out and back.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::DodgeRecharge, 0.05f) };
			Row.Mesh = TEXT("SM_HeldSwingLamp");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("FogCenser");
			Row.Family = TEXT("Lamps");
			Row.Name = LOCTEXT("FogCenser", "Fog Censer");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 55.f;
			Row.Fit = 1.04f;
			Row.SpareFit[0] = 0.92f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Cone, 300.f, 0.5f, 70.f }, { M::Cone, 300.f, 0.5f, 70.f }, { M::Cone, 300.f, 0.5f, 70.f } };
			Row.HeldEnd = { { M::Spot, 0.f, 0.1f, 220.f, 1, 6, 0.5f } };
			Row.StepBlow = { M::Ring, 160.f, 0.3f };
			Row.Habit = { { TEXT("fogcrit"), 0.1f } };
			Row.HeldWork = { { TEXT("cloud"), 3.f, 300.f } };
			Row.StepWork = { { TEXT("decoy"), 1.5f } };
			Row.HabitText = LOCTEXT("FogCenserHabit", "Foes in the fog take critical hits 10% more often.");
			Row.HeldText = LOCTEXT("FogCenserHeld", "A cloud for 3 seconds. Foes in it lose you beyond 3 meters.");
			Row.StepText = LOCTEXT("FogCenserStep", "A puff that foes strike at.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::CooldownCut, 0.03f) };
			Row.Mesh = TEXT("SM_HeldFogCenser");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("BeaconFlail");
			Row.Family = TEXT("Lamps");
			Row.Name = LOCTEXT("BeaconFlail", "Beacon Flail");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 80.f;
			Row.Fit = 0.76f;
			Row.Gather = 1.f;
			Row.Row = { { M::Cut, 300.f, 0.65f, 120.f }, { M::Spot, 300.f, 0.75f, 120.f } };
			Row.HeldEnd = { { M::Jab, 900.f, 0.1f, 0.f, 1, 4, 0.3f } };
			Row.StepBlow = { M::Cut, 260.f, 0.35f, 120.f };
			Row.Habit = { { TEXT("ramp"), 0.04f, 0.16f } };
			Row.HeldWork = { { TEXT("turns"), 1.2f } };
			Row.StepWork = { { TEXT("daze"), 0.5f } };
			Row.HabitText = LOCTEXT("BeaconFlailHabit", "4% more damage for each blow without a pause, 16% at most.");
			Row.HeldText = LOCTEXT("BeaconFlailHeld", "A beam of 9 meters that turns with you for 1.2 seconds.");
			Row.StepText = LOCTEXT("BeaconFlailStep", "A flash stops small foes before you.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldBeaconFlail");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("TuningFork");
			Row.Family = TEXT("Chimes");
			Row.Name = LOCTEXT("TuningFork", "Tuning Fork");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 110.f;
			Row.Fit = 1.06f;
			Row.SpareFit[0] = 0.84f;
			Row.SpareFit[1] = 1.06f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Shot, 1300.f, 0.4f }, { M::Shot, 1300.f, 0.4f }, { M::Shot, 1300.f, 0.4f } };
			Row.HeldEnd = { { M::Ring, 420.f, 0.3f } };
			Row.StepBlow = { M::Ring, 200.f, 0.35f };
			Row.Habit = { { TEXT("ringout"), 3.f, 150.f, 0.35f }, { TEXT("nextskill"), 0.15f, 2.f } };
			Row.HabitText = LOCTEXT("TuningForkHabit", "Every third dart rings. Your next skill is 15% stronger.");
			Row.HeldText = LOCTEXT("TuningForkHeld", "The note runs out as a ring of 4.2 meters.");
			Row.StepText = LOCTEXT("TuningForkStep", "Struck on the floor: a ring.");
			Row.Stats = { L(S::WeaponDamage, 10.5f), L(S::CritChance, 0.06f) };
			Row.Mesh = TEXT("SM_HeldTuningFork");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("DeckBell");
			Row.Family = TEXT("Chimes");
			Row.Name = LOCTEXT("DeckBell", "Deck Bell");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 45.f;
			Row.SpareFit[0] = 1.16f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Ring, 200.f, 0.5f }, { M::Ring, 200.f, 0.5f }, { M::Ring, 200.f, 0.5f }, { M::Ring, 320.f, 0.7f } };
			Row.HeldEnd = { { M::Ring, 480.f, 0.3f } };
			Row.StepBlow = { M::Spot, 0.f, 0.35f, 200.f };
			Row.Habit = { { TEXT("wallback"), 0.4f } };
			Row.HeldWork = { { TEXT("grow"), 200.f } };
			Row.HabitText = LOCTEXT("DeckBellHabit", "A ring that meets a wall comes back at 40%.");
			Row.HeldText = LOCTEXT("DeckBellHeld", "A ring that grows to 4.8 meters.");
			Row.StepText = LOCTEXT("DeckBellStep", "It tolls where you stood.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::Armour, 5.f) };
			Row.Mesh = TEXT("SM_HeldDeckBell");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("TideGong");
			Row.Family = TEXT("Chimes");
			Row.Name = LOCTEXT("TideGong", "Tide Gong");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 85.f;
			Row.Fit = 1.04f;
			Row.SpareFit[0] = 1.2f;
			Row.SpareFit[1] = 0.92f;
			Row.SpareFit[2] = 0.94f;
			Row.Gather = 1.f;
			Row.Row = { { M::Cut, 220.f, 0.7f, 180.f }, { M::Cut, 220.f, 0.7f, 180.f }, { M::Cone, 520.f, 0.8f, 100.f } };
			Row.HeldEnd = { { M::Cone, 1000.f, 0.3f, 60.f } };
			Row.StepBlow = { M::Cut, 220.f, 0.35f, 160.f };
			Row.Habit = { { TEXT("push"), 200.f }, { TEXT("knock"), 0.3f } };
			Row.HeldWork = { { TEXT("push"), 300.f } };
			Row.StepWork = { { TEXT("stopshot"), 1.f } };
			Row.HabitText = LOCTEXT("TideGongHabit", "Foes pushed into each other ring.");
			Row.HeldText = LOCTEXT("TideGongHeld", "A tall wave, 10 meters long.");
			Row.StepText = LOCTEXT("TideGongStep", "The gong stops one shot.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldTideGong");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("WaterHarp");
			Row.Family = TEXT("Chimes");
			Row.Name = LOCTEXT("WaterHarp", "Water Harp");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 70.f;
			Row.Fit = 0.82f;
			Row.SpareFit[1] = 1.1f;
			Row.SpareFit[2] = 1.14f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Jab, 700.f, 0.24f }, { M::Jab, 700.f, 0.24f }, { M::Jab, 700.f, 0.24f }, { M::Jab, 700.f, 0.24f }, { M::Jab, 700.f, 0.24f } };
			Row.HeldEnd = { { M::Fan, 900.f, 0.3f, 0.f, 5 } };
			Row.StepBlow = { M::Jab, 500.f, 0.35f };
			Row.Habit = { { TEXT("threeon"), 0.2f } };
			Row.HeldWork = { { TEXT("through"), 9.f } };
			Row.StepWork = { { TEXT("string"), 2.f } };
			Row.HabitText = LOCTEXT("WaterHarpHabit", "Three foes on one string take 20% more.");
			Row.HeldText = LOCTEXT("WaterHarpHeld", "All five strings as a fan.");
			Row.StepText = LOCTEXT("WaterHarpStep", "A string between your old place and the new one cuts for 2 seconds.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::CastSpeed, 0.04f) };
			Row.Mesh = TEXT("SM_HeldWaterHarp");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("BoatPike");
			Row.Family = TEXT("Spears");
			Row.Name = LOCTEXT("BoatPike", "Boat Pike");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 230.f;
			Row.Fit = 1.11f;
			Row.SpareFit[0] = 0.92f;
			Row.SpareFit[2] = 0.9f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Jab, 300.f, 0.36f }, { M::Jab, 300.f, 0.36f }, { M::Cut, 280.f, 0.56f, 150.f } };
			Row.HeldEnd = { { M::Lunge, 420.f, 0.3f } };
			Row.StepBlow = { M::Lunge, 360.f, 0.35f };
			Row.Habit = { { TEXT("tip"), 120.f, 0.35f, 120.f, -0.15f } };
			Row.HeldWork = { { TEXT("through"), 9.f } };
			Row.HabitText = LOCTEXT("BoatPikeHabit", "The last 1.2 meters hit 35% harder, close up 15% softer.");
			Row.HeldText = LOCTEXT("BoatPikeHeld", "A lunge through everything.");
			Row.StepText = LOCTEXT("BoatPikeStep", "A lunge.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldBoatPike");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("HeronLance");
			Row.Family = TEXT("Spears");
			Row.Name = LOCTEXT("HeronLance", "Heron Lance");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 250.f;
			Row.Fit = 0.93f;
			Row.SpareFit[2] = 1.2f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Lunge, 320.f, 0.5f }, { M::Lunge, 320.f, 0.5f }, { M::Jab, 360.f, 0.4f } };
			Row.HeldEnd = { { M::Lunge, 700.f, 0.6f } };
			Row.StepBlow = { M::Lunge, 320.f, 0.25f, 0.f, 1, 2, 0.2f };
			Row.Habit = { { TEXT("run"), 0.06f, 0.36f } };
			Row.HeldWork = { { TEXT("through"), 9.f }, { TEXT("steer"), 60.f } };
			Row.HabitText = LOCTEXT("HeronLanceHabit", "Every meter moved before a blow adds 6%, 36% at most.");
			Row.HeldText = LOCTEXT("HeronLanceHeld", "A run of 7 meters that you steer. It stops at edges.");
			Row.StepText = LOCTEXT("HeronLanceStep", "Two lunges.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::DodgeRecharge, 0.05f) };
			Row.Mesh = TEXT("SM_HeldHeronLance");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("EelFork");
			Row.Family = TEXT("Spears");
			Row.Name = LOCTEXT("EelFork", "Eel Fork");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 200.f;
			Row.Fit = 1.14f;
			Row.SpareFit[2] = 1.18f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Cut, 260.f, 0.44f, 60.f }, { M::Jab, 280.f, 0.38f }, { M::Pull, 300.f, 0.5f } };
			Row.HeldEnd = { { M::Jab, 300.f, 0.3f } };
			Row.StepBlow = { M::Jab, 280.f, 0.35f };
			Row.Habit = { { TEXT("passon"), 1.f } };
			Row.HeldWork = { { TEXT("pin"), 1.2f, 0.4f } };
			Row.StepWork = { { TEXT("behind"), 1.f } };
			Row.HabitText = LOCTEXT("EelForkHabit", "A pinned foe passes wet and shock on to its neighbors.");
			Row.HeldText = LOCTEXT("EelForkHeld", "Pins a foe for 1.2 seconds, a large one for 0.4.");
			Row.StepText = LOCTEXT("EelForkStep", "A jab backward.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::CritChance, 0.02f) };
			Row.Mesh = TEXT("SM_HeldEelFork");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("SignalPole");
			Row.Family = TEXT("Spears");
			Row.Name = LOCTEXT("SignalPole", "Signal Pole");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 240.f;
			Row.SpareFit[2] = 1.2f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Cut, 260.f, 0.52f, 180.f }, { M::Cut, 260.f, 0.52f, 180.f }, { M::Ring, 260.f, 0.66f } };
			Row.HeldEnd = { { M::Ring, 260.f, 0.3f } };
			Row.StepBlow = { M::Cut, 260.f, 0.35f, 180.f };
			Row.Habit = { { TEXT("wideafter"), 0.4f } };
			Row.HeldWork = { { TEXT("flag"), 4.f, 260.f, 0.1f } };
			Row.StepWork = { { TEXT("stopshot"), 9.f, 0.3f } };
			Row.HabitText = LOCTEXT("SignalPoleHabit", "The first cut after the flag is 40% wider.");
			Row.HeldText = LOCTEXT("SignalPoleHeld", "Plants a flag for 4 seconds: you and yours strike 10% faster near it.");
			Row.StepText = LOCTEXT("SignalPoleStep", "A turn that stops shots.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::CooldownCut, 0.03f) };
			Row.Mesh = TEXT("SM_HeldSignalPole");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("ClapperMaul");
			Row.Family = TEXT("Mauls");
			Row.Name = LOCTEXT("ClapperMaul", "Clapper Maul");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 172.f;
			Row.SpareFit[0] = 1.08f;
			Row.SpareFit[1] = 1.14f;
			Row.SpareFit[2] = 1.16f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Cut, 200.f, 0.55f, 120.f }, { M::Cut, 200.f, 0.55f, 120.f }, { M::Slam, 220.f, 0.6f, 0.f, 1, 1, 0.f, 1.613f } };
			Row.HeldEnd = { { M::Slam, 280.f, 0.3f } };
			Row.StepBlow = { M::Slam, 200.f, 0.4f };
			Row.HeldWork = { { TEXT("stagger"), 35.f } };
			Row.HeldText = LOCTEXT("ClapperMaulHeld", "A slam of 2.8 meters that staggers.");
			Row.StepText = LOCTEXT("ClapperMaulStep", "A slam where you land.");
			Row.Stats = { L(S::WeaponDamage, 12.5f) };
			Row.Mesh = TEXT("SM_HeldClapperMaul");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("BellHammer");
			Row.Family = TEXT("Mauls");
			Row.Name = LOCTEXT("BellHammer", "Bell Hammer");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 156.f;
			Row.Fit = 1.2f;
			Row.SpareFit[0] = 0.92f;
			Row.SpareFit[1] = 0.92f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Cut, 190.f, 0.4f, 100.f }, { M::Cut, 190.f, 0.4f, 100.f }, { M::Cut, 190.f, 0.4f, 100.f }, { M::Cut, 190.f, 0.4f, 100.f } };
			Row.HeldEnd = { { M::Cut, 190.f, 0.12f, 100.f, 1, 3, 0.14f }, { M::Ring, 260.f, 0.2f } };
			Row.StepBlow = { M::Cut, 190.f, 0.35f, 160.f };
			Row.Habit = { { TEXT("toll"), 8.f, 260.f, 1.f } };
			Row.HabitText = LOCTEXT("BellHammerHabit", "Every eighth blow tolls all around you.");
			Row.HeldText = LOCTEXT("BellHammerHeld", "Three quick blows and a toll.");
			Row.StepText = LOCTEXT("BellHammerStep", "A wide swing.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::Health, 10.f) };
			Row.Mesh = TEXT("SM_HeldBellHammer");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("PileDriver");
			Row.Family = TEXT("Mauls");
			Row.Name = LOCTEXT("PileDriver", "Pile Driver");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 150.f;
			Row.SpareFit[0] = 0.92f;
			Row.Gather = 1.f;
			Row.Row = { { M::Spot, 180.f, 0.8f, 120.f }, { M::Spot, 180.f, 0.8f, 120.f } };
			Row.HeldEnd = { { M::Spot, 180.f, 0.2f, 120.f, 1, 3, 0.25f } };
			Row.StepBlow = { M::Slam, 240.f, 0.45f };
			Row.Habit = { { TEXT("samefoe"), 15.f }, { TEXT("crack"), 3.f, 0.2f } };
			Row.HabitText = LOCTEXT("PileDriverHabit", "The floor cracks and slows foes. The same foe twice is staggered.");
			Row.HeldText = LOCTEXT("PileDriverHeld", "Three beats on one spot.");
			Row.StepText = LOCTEXT("PileDriverStep", "A slam from above.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldPileDriver");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("MooringStone");
			Row.Family = TEXT("Mauls");
			Row.Name = LOCTEXT("MooringStone", "Mooring Stone");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 60.f;
			Row.Fit = 0.86f;
			Row.SpareFit[0] = 0.9f;
			Row.SpareFit[2] = 0.9f;
			Row.Gather = 1.f;
			Row.Row = { { M::Cut, 320.f, 0.85f, 200.f }, { M::Ring, 320.f, 0.95f } };
			Row.HeldEnd = { { M::Toss, 700.f, 0.6f } };
			Row.StepBlow = { M::Jab, 320.f, 0.45f };
			Row.Habit = { { TEXT("quicken"), 0.25f, 2.f } };
			Row.StepWork = { { TEXT("drag"), 0.5f } };
			Row.HabitText = LOCTEXT("MooringStoneHabit", "Each blow comes 25% sooner than the one before, twice.");
			Row.HeldText = LOCTEXT("MooringStoneHeld", "The stone rolls out 7 meters and comes back.");
			Row.StepText = LOCTEXT("MooringStoneStep", "It drags through your way.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldMooringStone");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("AnchorHook");
			Row.Family = TEXT("Hooks");
			Row.Name = LOCTEXT("AnchorHook", "Anchor Hook");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 160.f;
			Row.Fit = 1.04f;
			Row.SpareFit[0] = 0.94f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Jab, 290.f, 0.45f }, { M::Jab, 290.f, 0.45f }, { M::Pull, 290.f, 0.55f } };
			Row.HeldEnd = { { M::Jab, 500.f, 0.3f } };
			Row.StepBlow = { M::Pull, 350.f, 0.35f };
			Row.Habit = { { TEXT("pull"), 120.f } };
			Row.HeldWork = { { TEXT("pull"), 500.f } };
			Row.HabitText = LOCTEXT("AnchorHookHabit", "Narrow and long. Pulls small foes.");
			Row.HeldText = LOCTEXT("AnchorHookHeld", "Pulls all in a line of 5 meters to you.");
			Row.StepText = LOCTEXT("AnchorHookStep", "A long pull.");
			Row.Stats = { L(S::WeaponDamage, 10.f), L(S::CastSpeed, 0.15f) };
			Row.Mesh = TEXT("SM_HeldAnchorHook");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("GrapnelChain");
			Row.Family = TEXT("Hooks");
			Row.Name = LOCTEXT("GrapnelChain", "Grapnel Chain");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 40.f;
			Row.SpareFit[0] = 0.92f;
			Row.SpareFit[1] = 0.92f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Cut, 340.f, 0.5f, 140.f }, { M::Pull, 480.f, 0.6f }, { M::Cut, 340.f, 0.5f, 140.f } };
			Row.HeldEnd = { { M::Pull, 480.f, 0.3f } };
			Row.StepBlow = { M::Pull, 400.f, 0.35f };
			Row.Habit = { { TEXT("dragged"), 0.5f } };
			Row.HeldWork = { { TEXT("hook"), 2.f } };
			Row.StepWork = { { TEXT("wallhook"), 300.f } };
			Row.HabitText = LOCTEXT("GrapnelChainHabit", "Dragged foes hurt whom they meet.");
			Row.HeldText = LOCTEXT("GrapnelChainHeld", "Hooks a foe and drags it along. A large one draws you to it.");
			Row.StepText = LOCTEXT("GrapnelChainStep", "Hooks a wall and carries you 3 meters further.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::Armour, 5.f) };
			Row.Mesh = TEXT("SM_HeldGrapnelChain");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("LongGaff");
			Row.Family = TEXT("Hooks");
			Row.Name = LOCTEXT("LongGaff", "Long Gaff");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 210.f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Jab, 340.f, 0.34f }, { M::Pull, 340.f, 0.46f }, { M::Slam, 160.f, 0.5f } };
			Row.HeldEnd = { { M::Pull, 340.f, 0.3f } };
			Row.StepBlow = { M::Cut, 300.f, 0.35f, 90.f };
			Row.Habit = { { TEXT("loose"), 1.f } };
			Row.HeldWork = { { TEXT("throw"), 500.f } };
			Row.StepWork = { { TEXT("trip"), 0.6f } };
			Row.HabitText = LOCTEXT("LongGaffHabit", "A thrown foe strikes like a barrel.");
			Row.HeldText = LOCTEXT("LongGaffHeld", "Throws a small foe 5 meters, the way you aim.");
			Row.StepText = LOCTEXT("LongGaffStep", "Trips whoever is before you.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::CritDamage, 0.08f) };
			Row.Mesh = TEXT("SM_HeldLongGaff");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("WeightedNet");
			Row.Family = TEXT("Hooks");
			Row.Name = LOCTEXT("WeightedNet", "Weighted Net");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 120.f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Cone, 260.f, 0.55f, 80.f }, { M::Cone, 260.f, 0.55f, 80.f }, { M::Spot, 400.f, 0.65f, 120.f } };
			Row.HeldEnd = { { M::Spot, 600.f, 0.3f, 180.f } };
			Row.StepBlow = { M::Spot, 0.f, 0.35f, 140.f };
			Row.Habit = { { TEXT("share"), 0.25f } };
			Row.HeldWork = { { TEXT("net"), 2.f, 0.3f } };
			Row.StepWork = { { TEXT("net"), 3.f, 0.3f } };
			Row.HabitText = LOCTEXT("WeightedNetHabit", "Foes in one net share a quarter of all harm.");
			Row.HeldText = LOCTEXT("WeightedNetHeld", "A net of 1.8 meters holds foes for 2 seconds.");
			Row.StepText = LOCTEXT("WeightedNetStep", "A net where you stood.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::Luck, 0.05f) };
			Row.Mesh = TEXT("SM_HeldWeightedNet");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("WhaleboneSabre");
			Row.Family = TEXT("Blades");
			Row.Name = LOCTEXT("WhaleboneSabre", "Whalebone Saber");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 105.f;
			Row.Fit = 0.92f;
			Row.SpareFit[2] = 0.9f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Cut, 210.f, 0.32f, 100.f }, { M::Cut, 210.f, 0.32f, 100.f }, { M::Cut, 210.f, 0.32f, 100.f }, { M::Lunge, 240.f, 0.42f } };
			Row.HeldEnd = { { M::Jab, 500.f, 0.3f } };
			Row.StepBlow = { M::Cut, 220.f, 0.35f, 180.f };
			Row.Habit = { { TEXT("fourthcrit"), 3.f } };
			Row.HeldWork = { { TEXT("through"), 9.f } };
			Row.StepWork = { { TEXT("behind"), 1.f } };
			Row.HabitText = LOCTEXT("WhaleboneSabreHabit", "If three cuts hit, the fourth is a critical hit.");
			Row.HeldText = LOCTEXT("WhaleboneSabreHeld", "A drawn line of 5 meters.");
			Row.StepText = LOCTEXT("WhaleboneSabreStep", "A cut behind you.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::CritChance, 0.02f) };
			Row.Mesh = TEXT("SM_HeldWhaleboneSabre");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("RudderBlade");
			Row.Family = TEXT("Blades");
			Row.Name = LOCTEXT("RudderBlade", "Rudder Blade");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 175.f;
			Row.Fit = 0.9f;
			Row.SpareFit[0] = 0.94f;
			Row.SpareFit[1] = 0.94f;
			Row.SpareFit[2] = 0.94f;
			Row.Gather = 1.f;
			Row.Row = { { M::Cut, 280.f, 0.78f, 160.f }, { M::Cut, 280.f, 0.82f, 200.f }, { M::Spot, 260.f, 0.95f, 120.f } };
			Row.HeldEnd = { { M::Ring, 290.f, 0.2f, 0.f, 1, 2, 0.35f } };
			Row.StepBlow = { M::Cut, 260.f, 0.4f, 120.f };
			Row.Habit = { { TEXT("perfoe"), 0.08f, 0.4f } };
			Row.HeldWork = { { TEXT("steady"), 1.f } };
			Row.StepWork = { { TEXT("parry"), 0.4f } };
			Row.HabitText = LOCTEXT("RudderBladeHabit", "8% more for each foe a blow strikes, 40% at most.");
			Row.HeldText = LOCTEXT("RudderBladeHeld", "Two full turns. Nothing stops you.");
			Row.StepText = LOCTEXT("RudderBladeStep", "The flat stops one blow.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldRudderBlade");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("RibSaw");
			Row.Family = TEXT("Blades");
			Row.Name = LOCTEXT("RibSaw", "Rib Saw");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 95.f;
			Row.Fit = 0.92f;
			Row.SpareFit[2] = 0.9f;
			Row.Gather = 0.5f;
			Row.Row = { { M::Jab, 170.f, 0.2f }, { M::Jab, 170.f, 0.2f }, { M::Jab, 170.f, 0.2f }, { M::Jab, 170.f, 0.2f }, { M::Jab, 170.f, 0.2f }, { M::Jab, 170.f, 0.2f } };
			Row.HeldEnd = { { M::Jab, 170.f, 0.05f, 0.f, 1, 8, 0.12f } };
			Row.StepBlow = { M::Cut, 180.f, 0.3f, 90.f };
			Row.Habit = { { TEXT("wear"), 0.01f, 0.12f, 3.f } };
			Row.HeldWork = { { TEXT("stay"), 1.f } };
			Row.HabitText = LOCTEXT("RibSawHabit", "Each hit: that foe takes 1% more from you, up to 12%.");
			Row.HeldText = LOCTEXT("RibSawHeld", "Stays in the foe and saws for a second.");
			Row.StepText = LOCTEXT("RibSawStep", "A short cut.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::CastSpeed, 0.04f) };
			Row.Mesh = TEXT("SM_HeldRibSaw");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("GalleyCleavers");
			Row.Family = TEXT("Blades");
			Row.Name = LOCTEXT("GalleyCleavers", "Galley Cleavers");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 48.f;
			Row.Fit = 1.04f;
			Row.SpareFit[0] = 0.94f;
			Row.SpareFit[1] = 0.9f;
			Row.SpareFit[2] = 0.84f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Cut, 170.f, 0.28f, 80.f }, { M::Cut, 170.f, 0.28f, 80.f }, { M::Cut, 190.f, 0.44f, 120.f } };
			Row.HeldEnd = { { M::Toss, 600.f, 0.4f } };
			Row.StepBlow = { M::Ring, 180.f, 0.35f };
			Row.Habit = { { TEXT("finish"), 0.2f, 0.35f } };
			Row.HabitText = LOCTEXT("GalleyCleaversHabit", "20% more on foes under 35% health.");
			Row.HeldText = LOCTEXT("GalleyCleaversHeld", "Both are thrown and come back.");
			Row.StepText = LOCTEXT("GalleyCleaversStep", "A cut all around.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::CritDamage, 0.08f) };
			Row.Mesh = TEXT("SM_HeldGalleyCleavers");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("BoilerFists");
			Row.Family = TEXT("Fists");
			Row.Name = LOCTEXT("BoilerFists", "Boiler Fists");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 34.f;
			Row.Fit = 0.78f;
			Row.SpareFit[2] = 1.06f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Jab, 150.f, 0.24f }, { M::Jab, 150.f, 0.24f }, { M::Spot, 150.f, 0.4f, 120.f } };
			Row.HeldEnd = { { M::Cone, 320.f, 0.3f, 50.f } };
			Row.StepBlow = { M::Pull, 180.f, 0.3f };
			Row.Habit = { { TEXT("vent"), 10.f, 180.f, 1.f } };
			Row.StepWork = { { TEXT("liftone"), 0.6f } };
			Row.HabitText = LOCTEXT("BoilerFistsHabit", "Every tenth hit lets off steam all around you.");
			Row.HeldText = LOCTEXT("BoilerFistsHeld", "A burst of steam.");
			Row.StepText = LOCTEXT("BoilerFistsStep", "Lifts a small foe.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::Health, 10.f) };
			Row.Mesh = TEXT("SM_HeldBoilerFists");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("PistonGloves");
			Row.Family = TEXT("Fists");
			Row.Name = LOCTEXT("PistonGloves", "Piston Gloves");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 38.f;
			Row.SpareFit[2] = 1.06f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Lunge, 200.f, 0.34f }, { M::Lunge, 200.f, 0.34f }, { M::Lunge, 260.f, 0.46f } };
			Row.HeldEnd = { { M::Lunge, 400.f, 0.4f } };
			Row.StepBlow = { M::Lunge, 300.f, 0.3f };
			Row.Habit = { { TEXT("newfoe"), 0.05f, 0.3f } };
			Row.HeldWork = { { TEXT("carry"), 400.f, 0.6f } };
			Row.HabitText = LOCTEXT("PistonGlovesHabit", "Each new foe makes the row 5% faster, 30% at most.");
			Row.HeldText = LOCTEXT("PistonGlovesHeld", "Carries you and the foe 4 meters. A wall gives 60% more.");
			Row.StepText = LOCTEXT("PistonGlovesStep", "A long lunge.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::Armour, 5.f) };
			Row.Mesh = TEXT("SM_HeldPistonGloves");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("ShellClaws");
			Row.Family = TEXT("Fists");
			Row.Name = LOCTEXT("ShellClaws", "Shell Claws");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 42.f;
			Row.Fit = 1.22f;
			Row.SpareFit[0] = 0.94f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Cut, 160.f, 0.22f, 90.f }, { M::Cut, 160.f, 0.22f, 90.f }, { M::Cut, 160.f, 0.22f, 90.f }, { M::Cut, 160.f, 0.36f, 120.f } };
			Row.HeldEnd = { { M::Pull, 180.f, 0.3f } };
			Row.StepBlow = { M::Cut, 170.f, 0.3f, 360.f };
			Row.Habit = { { TEXT("frontguard"), 0.2f } };
			Row.HeldWork = { { TEXT("holdfoe"), 2.f } };
			Row.HabitText = LOCTEXT("ShellClawsHabit", "20% less harm from the front while you do not strike.");
			Row.HeldText = LOCTEXT("ShellClawsHeld", "Holds a small foe before you for 2 seconds, then throws it.");
			Row.StepText = LOCTEXT("ShellClawsStep", "Cuts to both sides as you pass.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::Health, 10.f) };
			Row.Mesh = TEXT("SM_HeldShellClaws");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("ReelBow");
			Row.Family = TEXT("Bows");
			Row.Name = LOCTEXT("ReelBow", "Reel Bow");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 150.f;
			Row.SpareFit[1] = 0.84f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Shot, 1500.f, 0.34f }, { M::Shot, 1500.f, 0.34f }, { M::Shot, 1500.f, 0.34f }, { M::Shot, 1500.f, 0.34f }, { M::Shot, 1500.f, 0.34f } };
			Row.HeldEnd = { { M::Shot, 1700.f, 0.3f } };
			Row.StepBlow = { M::Shot, 900.f, 0.25f };
			Row.HeldWork = { { TEXT("through"), 9.f } };
			Row.StepWork = { { TEXT("slide"), 1.f } };
			Row.HeldText = LOCTEXT("ReelBowHeld", "A barb through all, 17 meters.");
			Row.StepText = LOCTEXT("ReelBowStep", "A shot while you slide.");
			Row.Stats = { L(S::WeaponDamage, 12.5f) };
			Row.Mesh = TEXT("SM_HeldReelBow");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("RibBow");
			Row.Family = TEXT("Bows");
			Row.Name = LOCTEXT("RibBow", "Rib Bow");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 185.f;
			Row.SpareFit[1] = 0.82f;
			Row.Gather = 1.f;
			Row.Row = { { M::Shot, 1700.f, 0.8f }, { M::Shot, 1700.f, 0.8f } };
			Row.HeldEnd = { { M::Shot, 1700.f, 0.3f } };
			Row.StepBlow = { M::Shot, 900.f, 0.3f };
			Row.Habit = { { TEXT("through"), 1.f }, { TEXT("farnear"), 1000.f, 0.25f, 400.f, -0.15f } };
			Row.HeldWork = { { TEXT("pinwall"), 1.5f } };
			Row.HabitText = LOCTEXT("RibBowHabit", "Beyond 10 meters 25% more, under 4 meters 15% less.");
			Row.HeldText = LOCTEXT("RibBowHeld", "Pins a foe to the wall behind it for 1.5 seconds.");
			Row.StepText = LOCTEXT("RibBowStep", "A quick shot.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldRibBow");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("HarpBow");
			Row.Family = TEXT("Bows");
			Row.Name = LOCTEXT("HarpBow", "Harp Bow");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 140.f;
			Row.Fit = 1.16f;
			Row.SpareFit[1] = 0.9f;
			Row.SpareFit[2] = 0.94f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Fan, 900.f, 0.44f, 0.f, 3 }, { M::Fan, 900.f, 0.44f, 0.f, 3 }, { M::Fan, 900.f, 0.6f, 0.f, 5 } };
			Row.HeldEnd = { { M::Shot, 900.f, 0.06f, 0.f, 1, 5, 0.09f } };
			Row.StepBlow = { M::Cut, 170.f, 0.3f, 160.f };
			Row.Habit = { { TEXT("twosides"), 0.3f }, { TEXT("through"), 2.f } };
			Row.HabitText = LOCTEXT("HarpBowHabit", "Each arrow goes through two foes. Hits from two sides within a second ring.");
			Row.HeldText = LOCTEXT("HarpBowHeld", "Five arrows, one after another.");
			Row.StepText = LOCTEXT("HarpBowStep", "The strings cut.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::CastSpeed, 0.04f) };
			Row.Mesh = TEXT("SM_HeldHarpBow");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("HarpoonGun");
			Row.Family = TEXT("Guns");
			Row.Name = LOCTEXT("HarpoonGun", "Harpoon Gun");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 124.f;
			Row.Fit = 0.94f;
			Row.SpareFit[0] = 1.1f;
			Row.SpareFit[1] = 0.96f;
			Row.SpareFit[2] = 1.08f;
			Row.Gather = 1.f;
			Row.Row = { { M::Shot, 1400.f, 0.85f }, { M::Shot, 1400.f, 0.85f } };
			Row.HeldEnd = { { M::Shot, 1400.f, 0.3f } };
			Row.StepBlow = { M::Shot, 900.f, 0.35f };
			Row.Habit = { { TEXT("through"), 1.f } };
			Row.HeldWork = { { TEXT("reelto"), 1.f } };
			Row.StepWork = { { TEXT("jerk"), 300.f } };
			Row.HabitText = LOCTEXT("HarpoonGunHabit", "Slow and heavy. Goes through one foe and holds a line.");
			Row.HeldText = LOCTEXT("HarpoonGunHeld", "The line pulls you to a large foe.");
			Row.StepText = LOCTEXT("HarpoonGunStep", "Jerks the foe along.");
			Row.Stats = { L(S::WeaponDamage, 11.f), L(S::CritChance, 0.06f) };
			Row.Mesh = TEXT("SM_HeldHarpoonGun");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("TwinCrossbow");
			Row.Family = TEXT("Guns");
			Row.Name = LOCTEXT("TwinCrossbow", "Twin Crossbow");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 88.f;
			Row.Fit = 0.92f;
			Row.SpareFit[0] = 1.1f;
			Row.SpareFit[2] = 1.06f;
			Row.Gather = 0.4f;
			Row.Row = { { M::Shot, 1200.f, 0.16f }, { M::Shot, 1200.f, 0.16f }, { M::Shot, 1200.f, 0.16f }, { M::Shot, 1200.f, 0.16f }, { M::Shot, 1200.f, 0.16f }, { M::Shot, 1200.f, 0.16f }, { M::Shot, 1200.f, 0.16f }, { M::Shot, 1200.f, 0.16f }, { M::Shot, 1200.f, 0.16f }, { M::Shot, 1200.f, 0.16f }, { M::Load, 0.f, 0.9f, 0.f, 1, 1, 0.f, 0.f } };
			Row.HeldEnd = { { M::Fan, 1200.f, 0.2f, 0.f, 3 } };
			Row.StepBlow = { M::Shot, 1200.f, 0.16f };
			Row.HeldWork = { { TEXT("through"), 1.f } };
			Row.StepWork = { { TEXT("loads"), 1.f } };
			Row.HabitText = LOCTEXT("TwinCrossbowHabit", "Ten quick bolts, then loading.");
			Row.HeldText = LOCTEXT("TwinCrossbowHeld", "The last three bolts at once, through two foes.");
			Row.StepText = LOCTEXT("TwinCrossbowStep", "A dodge loads it.");
			Row.Stats = { L(S::WeaponDamage, 10.f), L(S::CastSpeed, 0.15f) };
			Row.Mesh = TEXT("SM_HeldTwinCrossbow");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("RivetGun");
			Row.Family = TEXT("Guns");
			Row.Name = LOCTEXT("RivetGun", "Rivet Gun");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 53.f;
			Row.Fit = 0.88f;
			Row.SpareFit[0] = 1.24f;
			Row.SpareFit[2] = 1.24f;
			Row.Gather = 0.5f;
			Row.Row = { { M::Shot, 1300.f, 0.12f }, { M::Shot, 1300.f, 0.12f }, { M::Shot, 1300.f, 0.12f }, { M::Load, 0.f, 0.72f, 0.f, 1, 1, 0.f, 0.f } };
			Row.HeldEnd = { { M::Shot, 1300.f, 0.3f } };
			Row.StepBlow = { M::Fan, 700.f, 0.3f, 0.f, 4 };
			Row.Habit = { { TEXT("mark"), 3.f, 0.12f, 3.f } };
			Row.HeldWork = { { TEXT("push"), 200.f } };
			Row.HabitText = LOCTEXT("RivetGunHabit", "Bursts of three. The third marks the foe: 12% more harm.");
			Row.HeldText = LOCTEXT("RivetGunHeld", "A fat rivet that pushes 2 meters.");
			Row.StepText = LOCTEXT("RivetGunStep", "A burst to both sides.");
			Row.Stats = { L(S::WeaponDamage, 9.5f), L(S::CastSpeed, 0.15f) };
			Row.Mesh = TEXT("SM_HeldRivetGun");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("BellowsGun");
			Row.Family = TEXT("Guns");
			Row.Name = LOCTEXT("BellowsGun", "Bellows Gun");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 95.f;
			Row.SpareFit[0] = 0.94f;
			Row.SpareFit[1] = 1.12f;
			Row.SpareFit[2] = 1.18f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Cone, 420.f, 0.18f, 55.f }, { M::Cone, 420.f, 0.18f, 55.f }, { M::Cone, 420.f, 0.18f, 55.f }, { M::Cone, 420.f, 0.18f, 55.f }, { M::Cone, 420.f, 0.18f, 55.f }, { M::Cone, 420.f, 0.18f, 55.f }, { M::Cone, 420.f, 0.18f, 55.f }, { M::Cone, 420.f, 0.18f, 55.f }, { M::Load, 0.f, 0.7f, 0.f, 1, 1, 0.f, 0.f } };
			Row.HeldEnd = { { M::Cone, 300.f, 0.3f, 80.f } };
			Row.StepBlow = { M::Cone, 300.f, 0.3f, 55.f };
			Row.Habit = { { TEXT("close"), 150.f, 0.3f }, { TEXT("feeds"), 1.f } };
			Row.HeldWork = { { TEXT("push"), 500.f } };
			Row.StepWork = { { TEXT("carryon"), 200.f } };
			Row.HabitText = LOCTEXT("BellowsGunHabit", "Feeds flames. Within 1.5 meters 30% more.");
			Row.HeldText = LOCTEXT("BellowsGunHeld", "One blast that pushes 5 meters.");
			Row.StepText = LOCTEXT("BellowsGunStep", "Carries you 2 meters further.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::Mana, 8.f) };
			Row.Mesh = TEXT("SM_HeldBellowsGun");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("WickKnives");
			Row.Family = TEXT("Knives");
			Row.Name = LOCTEXT("WickKnives", "Wick Knives");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 62.f;
			Row.SpareFit[1] = 0.9f;
			Row.Gather = 0.5f;
			Row.Row = { { M::Cut, 170.f, 0.26f, 110.f }, { M::Cut, 170.f, 0.26f, 110.f }, { M::Cut, 170.f, 0.26f, 110.f }, { M::Cut, 170.f, 0.37f, 110.f, 1, 1, 0.f, 1.606f } };
			Row.HeldEnd = { { M::Lunge, 260.f, 0.3f } };
			Row.StepBlow = { M::Cut, 160.f, 0.35f, 360.f };
			Row.HeldWork = { { TEXT("through"), 9.f } };
			Row.HeldText = LOCTEXT("WickKnivesHeld", "Both knives through a line of 2.6 meters.");
			Row.StepText = LOCTEXT("WickKnivesStep", "A cut all around.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldWickKnives");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("HookKnives");
			Row.Family = TEXT("Knives");
			Row.Name = LOCTEXT("HookKnives", "Hook Knives");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 58.f;
			Row.Fit = 1.1f;
			Row.SpareFit[1] = 0.9f;
			Row.Gather = 0.5f;
			Row.Row = { { M::Cut, 165.f, 0.24f, 90.f }, { M::Cut, 165.f, 0.24f, 90.f }, { M::Cut, 165.f, 0.24f, 90.f }, { M::Pull, 180.f, 0.4f } };
			Row.HeldEnd = { { M::Jab, 165.f, 0.1f, 0.f, 1, 5, 0.12f } };
			Row.StepBlow = { M::Cut, 170.f, 0.3f, 120.f };
			Row.Habit = { { TEXT("open"), 4.f, 0.1f, 2.f } };
			Row.HeldWork = { { TEXT("hang"), 1.f } };
			Row.StepWork = { { TEXT("turn"), 1.f } };
			Row.HabitText = LOCTEXT("HookKnivesHabit", "The fourth cut turns the foe and opens its guard: 10% more harm.");
			Row.HeldText = LOCTEXT("HookKnivesHeld", "Hangs on to a large foe for five cuts.");
			Row.StepText = LOCTEXT("HookKnivesStep", "Turns the foe round.");
			Row.Stats = { L(S::WeaponDamage, 9.5f), L(S::CastSpeed, 0.15f) };
			Row.Mesh = TEXT("SM_HeldHookKnives");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("GlassStilettos");
			Row.Family = TEXT("Knives");
			Row.Name = LOCTEXT("GlassStilettos", "Glass Stilettos");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 64.f;
			Row.Fit = 1.08f;
			Row.SpareFit[0] = 0.94f;
			Row.SpareFit[1] = 0.92f;
			Row.Gather = 0.5f;
			Row.Row = { { M::Jab, 180.f, 0.22f }, { M::Jab, 180.f, 0.22f }, { M::Jab, 180.f, 0.22f }, { M::Jab, 180.f, 0.22f } };
			Row.HeldEnd = { { M::Jab, 190.f, 0.3f } };
			Row.StepBlow = { M::Lunge, 260.f, 0.3f };
			Row.Habit = { { TEXT("back"), 0.35f, -0.1f } };
			Row.HeldWork = { { TEXT("frombehind"), 1.4f } };
			Row.StepWork = { { TEXT("through"), 9.f } };
			Row.HabitText = LOCTEXT("GlassStilettosHabit", "35% more from behind, 10% less from the front.");
			Row.HeldText = LOCTEXT("GlassStilettosHeld", "One deep stab, much deeper from behind.");
			Row.StepText = LOCTEXT("GlassStilettosStep", "Ends behind the foe.");
			Row.Stats = { L(S::WeaponDamage, 10.5f), L(S::CritChance, 0.06f) };
			Row.Mesh = TEXT("SM_HeldGlassStilettos");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("GullFans");
			Row.Family = TEXT("Knives");
			Row.Name = LOCTEXT("GullFans", "Gull Fans");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 46.f;
			Row.Fit = 0.88f;
			Row.SpareFit[0] = 1.06f;
			Row.SpareFit[2] = 1.1f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Toss, 450.f, 0.36f }, { M::Toss, 450.f, 0.36f }, { M::Fan, 450.f, 0.5f, 0.f, 3 } };
			Row.HeldEnd = { { M::Ring, 260.f, 0.3f } };
			Row.StepBlow = { M::Toss, 450.f, 0.35f };
			Row.Habit = { { TEXT("catch"), 0.05f, 3.f } };
			Row.HeldWork = { { TEXT("turnshots"), 0.6f } };
			Row.StepWork = { { TEXT("through"), 9.f } };
			Row.HabitText = LOCTEXT("GullFansHabit", "Every catch makes the row 5% faster, three times at most.");
			Row.HeldText = LOCTEXT("GullFansHeld", "An open fan turns shots aside, then cuts all around.");
			Row.StepText = LOCTEXT("GullFansStep", "Thrown from the old place, back through all.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::DodgeRecharge, 0.05f) };
			Row.Mesh = TEXT("SM_HeldGullFans");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("WindingKey");
			Row.Family = TEXT("Tools");
			Row.Name = LOCTEXT("WindingKey", "Winding Key");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 96.f;
			Row.SpareFit[0] = 1.1f;
			Row.SpareFit[1] = 1.08f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Shot, 1300.f, 0.36f }, { M::Shot, 1300.f, 0.36f }, { M::Shot, 1300.f, 0.36f }, { M::Shot, 1300.f, 0.36f } };
			Row.HeldEnd = { { M::Shot, 1300.f, 0.3f } };
			Row.StepBlow = { M::Cut, 180.f, 0.3f, 120.f };
			Row.HeldWork = { { TEXT("wind"), 3.f, 0.25f } };
			Row.HeldText = LOCTEXT("WindingKeyHeld", "Winds up the nearest machine for 3 seconds.");
			Row.StepText = LOCTEXT("WindingKeyStep", "A wide swing.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldWindingKey");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("SpringHammer");
			Row.Family = TEXT("Tools");
			Row.Name = LOCTEXT("SpringHammer", "Spring Hammer");
			Row.From = 1;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 92.f;
			Row.Fit = 1.28f;
			Row.SpareFit[1] = 0.94f;
			Row.SpareFit[2] = 1.18f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Cut, 190.f, 0.44f, 110.f }, { M::Cut, 190.f, 0.44f, 110.f }, { M::Cut, 190.f, 0.44f, 110.f } };
			Row.HeldEnd = { { M::Slam, 200.f, 0.35f } };
			Row.StepBlow = { M::Cut, 190.f, 0.3f, 110.f };
			Row.Habit = { { TEXT("mend"), 0.04f } };
			Row.HeldWork = { { TEXT("jump"), 300.f } };
			Row.StepWork = { { TEXT("machineleap"), 1.f } };
			Row.HabitText = LOCTEXT("SpringHammerHabit", "A blow on your own machine mends it and makes it leap.");
			Row.HeldText = LOCTEXT("SpringHammerHeld", "A jump of 3 meters and a slam.");
			Row.StepText = LOCTEXT("SpringHammerStep", "A machine leaps with you.");
			Row.Stats = { L(S::WeaponDamage, 11.f), L(S::CooldownCut, 0.05f) };
			Row.Mesh = TEXT("SM_HeldSpringHammer");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("SailShears");
			Row.Family = TEXT("Tools");
			Row.Name = LOCTEXT("SailShears", "Sail Shears");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 120.f;
			Row.SpareFit[1] = 1.08f;
			Row.SpareFit[2] = 1.32f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Cut, 200.f, 0.34f, 60.f }, { M::Cut, 200.f, 0.34f, 60.f }, { M::Jab, 230.f, 0.46f } };
			Row.HeldEnd = { { M::Jab, 230.f, 0.3f } };
			Row.StepBlow = { M::Cut, 200.f, 0.3f, 180.f };
			Row.Habit = { { TEXT("spread"), 200.f } };
			Row.HeldWork = { { TEXT("snap"), 0.2f } };
			Row.HabitText = LOCTEXT("SailShearsHabit", "The last blow gives the states of a foe to all around it.");
			Row.HeldText = LOCTEXT("SailShearsHeld", "A snap. Small foes under 20% health fall.");
			Row.StepText = LOCTEXT("SailShearsStep", "Splits in two and cuts both sides.");
			Row.Stats = { L(S::WeaponDamage, 11.5f), L(S::CritDamage, 0.08f) };
			Row.Mesh = TEXT("SM_HeldSailShears");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("CuttingWheel");
			Row.Family = TEXT("Tools");
			Row.Name = LOCTEXT("CuttingWheel", "Cutting Wheel");
			Row.From = 11;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 62.f;
			Row.Fit = 0.66f;
			Row.SpareFit[0] = 1.24f;
			Row.SpareFit[1] = 1.24f;
			Row.SpareFit[2] = 1.26f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Toss, 500.f, 0.6f }, { M::Toss, 500.f, 0.6f } };
			Row.HeldEnd = { { M::Spot, 500.f, 0.1f, 90.f, 1, 5, 0.4f } };
			Row.StepBlow = { M::Ring, 120.f, 0.1f, 0.f, 1, 4, 0.38f };
			Row.Habit = { { TEXT("bounce"), 3.f, 0.15f } };
			Row.HeldWork = { { TEXT("grind"), 2.f } };
			Row.StepWork = { { TEXT("orbit"), 1.5f } };
			Row.HabitText = LOCTEXT("CuttingWheelHabit", "Bounces off walls, three times at most, 15% more each time.");
			Row.HeldText = LOCTEXT("CuttingWheelHeld", "Stays and grinds for 2 seconds.");
			Row.StepText = LOCTEXT("CuttingWheelStep", "Circles you for 1.5 seconds.");
			Row.Stats = { L(S::WeaponDamage, 12.f) };
			Row.Mesh = TEXT("SM_HeldCuttingWheel");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("HarbourCrook");
			Row.Family = TEXT("Staves");
			Row.Name = LOCTEXT("HarbourCrook", "Harbor Crook");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 170.f;
			Row.Own = 0.909f;
			Row.SpareFit[0] = 1.08f;
			Row.SpareFit[2] = 1.08f;
			Row.Gather = 0.9f;
			Row.Row = { { M::Shot, 1120.f, 0.69f }, { M::Shot, 1120.f, 0.69f }, { M::Shot, 1120.f, 0.69f }, { M::Shot, 1120.f, 0.69f } };
			Row.HeldEnd = { { M::Shot, 1120.f, 0.3f } };
			Row.StepBlow = { M::Shot, 900.f, 0.35f };
			Row.Habit = { { TEXT("swell"), 0.45f, 150.f } };
			Row.HeldWork = { { TEXT("burst"), 300.f, 0.6f } };
			Row.StepWork = { { TEXT("burst"), 150.f, 0.45f } };
			Row.HabitText = LOCTEXT("HarbourCrookHabit", "Its hits burst.");
			Row.HeldText = LOCTEXT("HarbourCrookHeld", "One great dart that bursts, 3 meters around.");
			Row.StepText = LOCTEXT("HarbourCrookStep", "A dart that bursts at your heels.");
			Row.Mesh = TEXT("SM_HeldLampstaff");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("PrismFan");
			Row.Family = TEXT("Staves");
			Row.Name = LOCTEXT("PrismFan", "Prism Fan");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 110.f;
			Row.Own = 1.009f;
			Row.SpareFit[0] = 0.94f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Fan, 700.f, 0.46f, 0.f, 3 }, { M::Fan, 700.f, 0.46f, 0.f, 3 }, { M::Fan, 700.f, 0.46f, 0.f, 3 }, { M::Fan, 700.f, 0.46f, 0.f, 3 } };
			Row.HeldEnd = { { M::Fan, 700.f, 0.3f, 0.f, 7 } };
			Row.StepBlow = { M::Fan, 500.f, 0.3f, 0.f, 3 };
			Row.Habit = { { TEXT("near"), 300.f, 0.35f } };
			Row.HabitText = LOCTEXT("PrismFanHabit", "35% more within 3 meters.");
			Row.HeldText = LOCTEXT("PrismFanHeld", "Seven darts in a wide fan.");
			Row.StepText = LOCTEXT("PrismFanStep", "A short fan.");
			Row.Mesh = TEXT("SM_HeldTuningFork");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("NeedleWand");
			Row.Family = TEXT("Staves");
			Row.Name = LOCTEXT("NeedleWand", "Needle Wand");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 90.f;
			Row.Own = 1.f;
			Row.SpareFit[0] = 1.2f;
			Row.SpareFit[2] = 1.24f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Shot, 1400.f, 0.26f }, { M::Shot, 1400.f, 0.26f }, { M::Shot, 1400.f, 0.26f }, { M::Shot, 1400.f, 0.26f }, { M::Shot, 1400.f, 0.26f } };
			Row.HeldEnd = { { M::Shot, 1400.f, 0.04f, 0.f, 1, 6, 0.07f } };
			Row.StepBlow = { M::Shot, 1400.f, 0.2f, 0.f, 1, 2, 0.1f };
			Row.Habit = { { TEXT("through"), 1.f }, { TEXT("stitch"), 5.f, 1.f } };
			Row.HeldWork = { { TEXT("through"), 1.f } };
			Row.HabitText = LOCTEXT("NeedleWandHabit", "Every fifth hit on the same foe strikes twice.");
			Row.HeldText = LOCTEXT("NeedleWandHeld", "Six needles in one breath.");
			Row.StepText = LOCTEXT("NeedleWandStep", "Two needles.");
			Row.Mesh = TEXT("SM_HeldBrassRod");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("MothLantern");
			Row.Family = TEXT("Lamps");
			Row.Name = LOCTEXT("MothLantern", "Moth Lantern");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 60.f;
			Row.Own = 0.92f;
			Row.SpareFit[0] = 0.92f;
			Row.SpareFit[1] = 1.1f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Shot, 1260.f, 0.42f }, { M::Shot, 1260.f, 0.42f }, { M::Shot, 1260.f, 0.42f }, { M::Shot, 1260.f, 0.42f } };
			Row.HeldEnd = { { M::Shot, 1260.f, 0.3f } };
			Row.StepBlow = { M::Shot, 900.f, 0.3f };
			Row.Habit = { { TEXT("ricochet"), 1.f, 0.6f } };
			Row.HeldWork = { { TEXT("ricochet"), 4.f, 0.6f } };
			Row.StepWork = { { TEXT("decoy"), 1.f } };
			Row.HabitText = LOCTEXT("MothLanternHabit", "Every hit leaps on to another foe.");
			Row.HeldText = LOCTEXT("MothLanternHeld", "A moth that leaps on to four more foes.");
			Row.StepText = LOCTEXT("MothLanternStep", "A moth that foes strike at.");
			Row.Mesh = TEXT("SM_HeldSnuffLamp");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("PierPike");
			Row.Family = TEXT("Hooks");
			Row.Name = LOCTEXT("PierPike", "Pier Pike");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 160.f;
			Row.Own = 1.f;
			Row.SpareFit[0] = 1.12f;
			Row.SpareFit[1] = 1.22f;
			Row.SpareFit[2] = 0.9f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Cut, 320.f, 0.52f, 42.f }, { M::Cut, 320.f, 0.52f, 42.f }, { M::Slam, 176.f, 0.57f, 0.f, 1, 1, 0.f, 1.467f } };
			Row.HeldEnd = { { M::Lunge, 460.f, 0.3f } };
			Row.StepBlow = { M::Cut, 320.f, 0.35f, 42.f };
			Row.Habit = { { TEXT("tip"), 120.f, 0.3f } };
			Row.HeldWork = { { TEXT("through"), 9.f } };
			Row.HabitText = LOCTEXT("PierPikeHabit", "30% more beyond 2 meters.");
			Row.HeldText = LOCTEXT("PierPikeHeld", "A lunge of 4.6 meters through everything.");
			Row.StepText = LOCTEXT("PierPikeStep", "A long thrust.");
			Row.Mesh = TEXT("SM_HeldAnchorHook");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("TideFlail");
			Row.Family = TEXT("Mauls");
			Row.Name = LOCTEXT("TideFlail", "Tide Flail");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 172.f;
			Row.Own = 0.8f;
			Row.SpareFit[0] = 1.14f;
			Row.SpareFit[1] = 1.16f;
			Row.SpareFit[2] = 1.16f;
			Row.Gather = 0.8f;
			Row.Row = { { M::Ring, 200.f, 0.5f }, { M::Ring, 200.f, 0.5f }, { M::Ring, 200.f, 0.5f }, { M::Slam, 242.f, 0.54f, 0.f, 1, 1, 0.f, 1.467f } };
			Row.HeldEnd = { { M::Ring, 300.f, 0.15f, 0.f, 1, 3, 0.35f } };
			Row.StepBlow = { M::Ring, 220.f, 0.35f };
			Row.HeldWork = { { TEXT("free"), 1.f } };
			Row.HabitText = LOCTEXT("TideFlailHabit", "Every blow goes all the way around.");
			Row.HeldText = LOCTEXT("TideFlailHeld", "Three wide circles.");
			Row.StepText = LOCTEXT("TideFlailStep", "A circle.");
			Row.Mesh = TEXT("SM_HeldClapperMaul");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("PairedClappers");
			Row.Family = TEXT("Mauls");
			Row.Name = LOCTEXT("PairedClappers", "Paired Clappers");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 156.f;
			Row.Own = 1.1f;
			Row.SpareFit[0] = 1.08f;
			Row.SpareFit[1] = 1.1f;
			Row.SpareFit[2] = 1.14f;
			Row.Gather = 0.5f;
			Row.Row = { { M::Cut, 170.f, 0.33f, 120.f }, { M::Cut, 170.f, 0.33f, 120.f }, { M::Cut, 170.f, 0.33f, 120.f }, { M::Slam, 176.f, 0.36f, 0.f, 1, 1, 0.f, 1.174f } };
			Row.HeldEnd = { { M::Slam, 200.f, 0.1f, 0.f, 1, 4, 0.12f } };
			Row.StepBlow = { M::Cut, 180.f, 0.3f, 160.f };
			Row.Habit = { { TEXT("drum"), 4.f, 0.6f } };
			Row.HeldWork = { { TEXT("stagger"), 20.f } };
			Row.HabitText = LOCTEXT("PairedClappersHabit", "Every fourth hit on the same foe staggers it and hits harder.");
			Row.HeldText = LOCTEXT("PairedClappersHeld", "A roll of four beats that staggers.");
			Row.StepText = LOCTEXT("PairedClappersStep", "A wide clap.");
			Row.Mesh = TEXT("SM_HeldBellHammer");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("CapstanSledge");
			Row.Family = TEXT("Mauls");
			Row.Name = LOCTEXT("CapstanSledge", "Capstan Sledge");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 172.f;
			Row.Own = 0.848f;
			Row.SpareFit[1] = 0.94f;
			Row.Gather = 1.f;
			Row.Row = { { M::Cut, 210.f, 0.91f, 132.f }, { M::Slam, 286.f, 0.99f, 0.f, 1, 1, 0.f, 1.613f } };
			Row.HeldEnd = { { M::Slam, 360.f, 0.4f } };
			Row.StepBlow = { M::Slam, 240.f, 0.5f };
			Row.Habit = { { TEXT("shockline"), 3.f, 650.f, 0.7f } };
			Row.HeldWork = { { TEXT("stagger"), 35.f } };
			Row.HabitText = LOCTEXT("CapstanSledgeHabit", "Every third blow sends a crack 6.5 meters ahead.");
			Row.HeldText = LOCTEXT("CapstanSledgeHeld", "A slam of 3.6 meters.");
			Row.StepText = LOCTEXT("CapstanSledgeStep", "A slow slam.");
			Row.Mesh = TEXT("SM_HeldClapperMaul");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("LongArbalest");
			Row.Family = TEXT("Guns");
			Row.Name = LOCTEXT("LongArbalest", "Long Arbalest");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 124.f;
			Row.Own = 0.85f;
			Row.SpareFit[0] = 1.14f;
			Row.SpareFit[2] = 1.06f;
			Row.Gather = 1.f;
			Row.Row = { { M::Shot, 2025.f, 0.68f }, { M::Shot, 2025.f, 0.68f } };
			Row.HeldEnd = { { M::Shot, 2025.f, 0.3f } };
			Row.StepBlow = { M::Shot, 1200.f, 0.35f };
			Row.Habit = { { TEXT("through"), 2.f }, { TEXT("far"), 1000.f, 0.4f } };
			Row.HeldWork = { { TEXT("through"), 9.f }, { TEXT("push"), 400.f } };
			Row.HabitText = LOCTEXT("LongArbalestHabit", "The farther the foe the harder it hits, up to 40%.");
			Row.HeldText = LOCTEXT("LongArbalestHeld", "A bolt through everything on the screen.");
			Row.StepText = LOCTEXT("LongArbalestStep", "A shot from the hip.");
			Row.Mesh = TEXT("SM_HeldHarpoonGun");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("ScatterBow");
			Row.Family = TEXT("Bows");
			Row.Name = LOCTEXT("ScatterBow", "Scatter Bow");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 88.f;
			Row.Own = 1.042f;
			Row.SpareFit[0] = 0.96f;
			Row.SpareFit[1] = 0.82f;
			Row.SpareFit[2] = 0.92f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Fan, 600.f, 0.41f, 0.f, 5 }, { M::Fan, 600.f, 0.41f, 0.f, 5 }, { M::Fan, 600.f, 0.41f, 0.f, 5 }, { M::Fan, 600.f, 0.41f, 0.f, 5 } };
			Row.HeldEnd = { { M::Fan, 600.f, 0.3f, 0.f, 9 } };
			Row.StepBlow = { M::Fan, 400.f, 0.3f, 0.f, 5 };
			Row.Habit = { { TEXT("near"), 300.f, 0.35f } };
			Row.HeldWork = { { TEXT("push"), 200.f } };
			Row.HabitText = LOCTEXT("ScatterBowHabit", "35% more within 3 meters.");
			Row.HeldText = LOCTEXT("ScatterBowHeld", "Nine bolts at once.");
			Row.StepText = LOCTEXT("ScatterBowStep", "A short burst.");
			Row.Mesh = TEXT("SM_HeldTwinCrossbow");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("HomingGaff");
			Row.Family = TEXT("Hooks");
			Row.Name = LOCTEXT("HomingGaff", "Homing Gaff");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 150.f;
			Row.Own = 1.1f;
			Row.SpareFit[0] = 1.16f;
			Row.SpareFit[1] = 1.12f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Toss, 900.f, 0.41f }, { M::Toss, 900.f, 0.41f }, { M::Toss, 900.f, 0.41f }, { M::Toss, 900.f, 0.41f } };
			Row.HeldEnd = { { M::Toss, 1200.f, 0.4f } };
			Row.StepBlow = { M::Toss, 500.f, 0.35f };
			Row.Habit = { { TEXT("through"), 9.f } };
			Row.HeldWork = { { TEXT("pull"), 300.f } };
			Row.HabitText = LOCTEXT("HomingGaffHabit", "Passes through everything and strikes again on the way home.");
			Row.HeldText = LOCTEXT("HomingGaffHeld", "A long throw that brings foes along on the way home.");
			Row.StepText = LOCTEXT("HomingGaffStep", "A short throw.");
			Row.Mesh = TEXT("SM_HeldReelBow");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("ReelRepeater");
			Row.Family = TEXT("Guns");
			Row.Name = LOCTEXT("ReelRepeater", "Reel Repeater");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 88.f;
			Row.Own = 1.018f;
			Row.SpareFit[0] = 1.08f;
			Row.SpareFit[1] = 0.9f;
			Row.Gather = 0.4f;
			Row.Row = { { M::Shot, 1200.f, 0.19f }, { M::Shot, 1200.f, 0.19f }, { M::Shot, 1200.f, 0.19f }, { M::Shot, 1200.f, 0.19f }, { M::Shot, 1200.f, 0.19f }, { M::Shot, 1200.f, 0.19f } };
			Row.HeldEnd = { { M::Shot, 1200.f, 0.03f, 0.f, 1, 8, 0.05f } };
			Row.StepBlow = { M::Shot, 1200.f, 0.1f, 0.f, 1, 3, 0.08f };
			Row.Habit = { { TEXT("salvo"), 6.f } };
			Row.HabitText = LOCTEXT("ReelRepeaterHabit", "Every sixth shot goes off twice.");
			Row.HeldText = LOCTEXT("ReelRepeaterHeld", "Eight bolts in half a second.");
			Row.StepText = LOCTEXT("ReelRepeaterStep", "Three bolts.");
			Row.Mesh = TEXT("SM_HeldTwinCrossbow");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("LongTaper");
			Row.Family = TEXT("Blades");
			Row.Name = LOCTEXT("LongTaper", "Long Taper");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 64.f;
			Row.Own = 0.875f;
			Row.SpareFit[0] = 0.92f;
			Row.SpareFit[1] = 0.94f;
			Row.SpareFit[2] = 0.8f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Cut, 272.f, 0.31f, 38.f }, { M::Cut, 272.f, 0.31f, 38.f }, { M::Cut, 272.f, 0.44f, 38.f, 1, 1, 0.f, 1.285f } };
			Row.HeldEnd = { { M::Lunge, 420.f, 0.3f } };
			Row.StepBlow = { M::Lunge, 320.f, 0.3f };
			Row.Habit = { { TEXT("fresh"), 0.9f, 0.5f } };
			Row.HeldWork = { { TEXT("through"), 9.f } };
			Row.HabitText = LOCTEXT("LongTaperHabit", "50% more on foes above 90% health.");
			Row.HeldText = LOCTEXT("LongTaperHeld", "A lunge through a line of 4.2 meters.");
			Row.StepText = LOCTEXT("LongTaperStep", "A long lunge.");
			Row.Mesh = TEXT("SM_HeldGlassStilettos");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("ReapingSickles");
			Row.Family = TEXT("Knives");
			Row.Name = LOCTEXT("ReapingSickles", "Reaping Sickles");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 58.f;
			Row.Own = 0.713f;
			Row.SpareFit[1] = 0.88f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Ring, 162.f, 0.3f }, { M::Ring, 162.f, 0.3f }, { M::Ring, 162.f, 0.43f, 0.f, 1, 1, 0.f, 1.205f } };
			Row.HeldEnd = { { M::Ring, 260.f, 0.3f } };
			Row.StepBlow = { M::Ring, 180.f, 0.3f };
			Row.Habit = { { TEXT("pull"), 120.f } };
			Row.HeldWork = { { TEXT("pull"), 260.f } };
			Row.HabitText = LOCTEXT("ReapingSicklesHabit", "Cuts all around you and drags foes closer.");
			Row.HeldText = LOCTEXT("ReapingSicklesHeld", "Drags everything within 2.6 meters to your feet.");
			Row.StepText = LOCTEXT("ReapingSicklesStep", "A circle.");
			Row.Mesh = TEXT("SM_HeldHookKnives");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("PaperRazors");
			Row.Family = TEXT("Knives");
			Row.Name = LOCTEXT("PaperRazors", "Paper Razors");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Edge;
			Row.Length = 62.f;
			Row.Own = 0.943f;
			Row.SpareFit[0] = 0.94f;
			Row.SpareFit[1] = 0.88f;
			Row.Gather = 0.4f;
			Row.Row = { { M::Cut, 153.f, 0.18f, 99.f }, { M::Cut, 153.f, 0.18f, 99.f }, { M::Cut, 153.f, 0.18f, 99.f }, { M::Cut, 153.f, 0.26f, 99.f, 1, 1, 0.f, 1.205f } };
			Row.HeldEnd = { { M::Fan, 600.f, 0.3f, 0.f, 5 } };
			Row.StepBlow = { M::Cut, 160.f, 0.25f, 160.f };
			Row.Habit = { { TEXT("bleed"), 4.f, 0.9f } };
			Row.HabitText = LOCTEXT("PaperRazorsHabit", "Every fourth hit on the same foe opens a wound.");
			Row.HeldText = LOCTEXT("PaperRazorsHeld", "Five razors in a fan.");
			Row.StepText = LOCTEXT("PaperRazorsStep", "A wide cut.");
			Row.Mesh = TEXT("SM_HeldWickKnives");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("ChainLamps");
			Row.Family = TEXT("Lamps");
			Row.Name = LOCTEXT("ChainLamps", "Chain Lamps");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 60.f;
			Row.Own = 0.704f;
			Row.SpareFit[2] = 0.92f;
			Row.Gather = 0.7f;
			Row.Row = { { M::Cut, 323.f, 0.35f, 99.f }, { M::Cut, 323.f, 0.5f, 99.f, 1, 1, 0.f, 0.964f } };
			Row.HeldEnd = { { M::Ring, 320.f, 0.2f, 0.f, 1, 2, 0.4f } };
			Row.StepBlow = { M::Toss, 450.f, 0.4f };
			Row.Habit = { { TEXT("swell"), 0.45f, 150.f } };
			Row.HabitText = LOCTEXT("ChainLampsHabit", "Its hits burst.");
			Row.HeldText = LOCTEXT("ChainLampsHeld", "Two wide circles.");
			Row.StepText = LOCTEXT("ChainLampsStep", "Thrown out and back.");
			Row.Mesh = TEXT("SM_HeldSnuffLamp");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("BoilerMortar");
			Row.Family = TEXT("Guns");
			Row.Name = LOCTEXT("BoilerMortar", "Boiler Mortar");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 92.f;
			Row.Own = 0.842f;
			Row.SpareFit[0] = 1.1f;
			Row.SpareFit[2] = 1.08f;
			Row.Gather = 0.9f;
			Row.Row = { { M::Shot, 975.f, 0.68f }, { M::Shot, 975.f, 0.68f }, { M::Shot, 975.f, 0.68f } };
			Row.HeldEnd = { { M::Spot, 900.f, 0.4f, 260.f } };
			Row.StepBlow = { M::Shot, 600.f, 0.35f };
			Row.Habit = { { TEXT("swell"), 0.45f, 150.f } };
			Row.HeldWork = { { TEXT("burn"), 2.f } };
			Row.StepWork = { { TEXT("burst"), 150.f, 0.45f } };
			Row.HabitText = LOCTEXT("BoilerMortarHabit", "Its hits burst.");
			Row.HeldText = LOCTEXT("BoilerMortarHeld", "A shell that leaves the floor burning for 2 seconds.");
			Row.StepText = LOCTEXT("BoilerMortarStep", "A shell at your heels.");
			Row.Mesh = TEXT("SM_HeldSpringHammer");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("SparkWelder");
			Row.Family = TEXT("Tools");
			Row.Name = LOCTEXT("SparkWelder", "Spark Welder");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Point;
			Row.Length = 53.f;
			Row.Own = 0.88f;
			Row.Gather = 0.5f;
			Row.Row = { { M::Shot, 455.f, 0.18f }, { M::Shot, 455.f, 0.18f }, { M::Shot, 455.f, 0.18f }, { M::Shot, 455.f, 0.18f }, { M::Shot, 455.f, 0.18f }, { M::Shot, 455.f, 0.18f } };
			Row.HeldEnd = { { M::Cone, 455.f, 0.05f, 40.f, 1, 6, 0.12f } };
			Row.StepBlow = { M::Shot, 455.f, 0.1f, 0.f, 1, 2, 0.1f };
			Row.Habit = { { TEXT("through"), 1.f }, { TEXT("near"), 300.f, 0.35f } };
			Row.HabitText = LOCTEXT("SparkWelderHabit", "35% more within 3 meters.");
			Row.HeldText = LOCTEXT("SparkWelderHeld", "A flame that burns for most of a second.");
			Row.StepText = LOCTEXT("SparkWelderStep", "Two sparks.");
			Row.Mesh = TEXT("SM_HeldRivetGun");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("SprungSlinger");
			Row.Family = TEXT("Guns");
			Row.Name = LOCTEXT("SprungSlinger", "Sprung Slinger");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 96.f;
			Row.Own = 0.92f;
			Row.SpareFit[0] = 1.14f;
			Row.SpareFit[2] = 1.12f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Shot, 1105.f, 0.36f }, { M::Shot, 1105.f, 0.36f }, { M::Shot, 1105.f, 0.36f }, { M::Shot, 1105.f, 0.36f } };
			Row.HeldEnd = { { M::Shot, 1105.f, 0.3f } };
			Row.StepBlow = { M::Shot, 900.f, 0.25f };
			Row.Habit = { { TEXT("ricochet"), 1.f, 0.6f } };
			Row.HeldWork = { { TEXT("ricochet"), 5.f, 0.6f } };
			Row.HabitText = LOCTEXT("SprungSlingerHabit", "Every hit leaps on to another foe.");
			Row.HeldText = LOCTEXT("SprungSlingerHeld", "A ball that leaps on to five more foes.");
			Row.StepText = LOCTEXT("SprungSlingerStep", "A quick ball.");
			Row.Mesh = TEXT("SM_HeldWindingKey");
		}
		{
			FGloamKindRow& Row = R.AddDefaulted_GetRef();
			Row.Base = TEXT("ForemansBaton");
			Row.Family = TEXT("Tools");
			Row.Name = LOCTEXT("ForemansBaton", "Foreman's Baton");
			Row.From = 4;
			Row.Hurt = EGloamHurt::Weight;
			Row.Length = 92.f;
			Row.Own = 0.889f;
			Row.SpareFit[0] = 1.22f;
			Row.SpareFit[1] = 1.24f;
			Row.SpareFit[2] = 1.08f;
			Row.Gather = 0.6f;
			Row.Row = { { M::Shot, 1170.f, 0.32f }, { M::Shot, 1170.f, 0.32f }, { M::Shot, 1170.f, 0.32f }, { M::Shot, 1170.f, 0.32f } };
			Row.HeldEnd = { { M::Shot, 1170.f, 0.3f } };
			Row.StepBlow = { M::Shot, 900.f, 0.25f };
			Row.Habit = { { TEXT("foreman"), 0.25f, 4.f } };
			Row.HeldWork = { { TEXT("order"), 4.f, 0.3f } };
			Row.HabitText = LOCTEXT("ForemansBatonHabit", "Marks what it hits for your machines.");
			Row.HeldText = LOCTEXT("ForemansBatonHeld", "All your machines strike this foe 30% harder for 4 seconds.");
			Row.StepText = LOCTEXT("ForemansBatonStep", "A quick shot.");
			Row.Mesh = TEXT("SM_HeldSpringHammer");
		}
		GloamVigil::AddKinds(R);
		GloamReachGear::AddKinds(R);
		return R;
	}();
	return Rows;
}

const TArray<FGloamOffhandRow>& GloamArmoury::Offhands()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamOffhandRow> Rows = []()
	{
		TArray<FGloamOffhandRow> R;
		R.Add({ TEXT("TowerPlate"), TEXT("Shields"), LOCTEXT("TowerPlate", "Tower Plate"), 1, Bellwarden | Clockwright, {}, NAME_None, { { TEXT("calmguard"), 0.4f, 0.4f } }, LOCTEXT("TowerPlateAct", "While you have not struck for 0.4 seconds and face the blow you take 40% less harm.") });
		R.Add({ TEXT("BrassBuckler"), TEXT("Shields"), LOCTEXT("BrassBuckler", "Brass Buckler"), 1, Bellwarden | Clockwright, {}, NAME_None, { { TEXT("latestagger"), 300.f } }, LOCTEXT("BrassBucklerAct", "A dodge at the last moment also staggers small foes within 3 meters.") });
		R.Add({ TEXT("HatchDoor"), TEXT("Shields"), LOCTEXT("HatchDoor", "Hatch Door"), 11, Bellwarden | Clockwright, { L(S::Armour, 9.f), L(S::Health, 8.f) }, TEXT("SM_HeldHatchDoor"), { { TEXT("stopblow"), 9.f } }, LOCTEXT("HatchDoorAct", "Stops the first blow from the front every 9 seconds.") });
		R.Add({ TEXT("MirrorPlate"), TEXT("Shields"), LOCTEXT("MirrorPlate", "Mirror Plate"), 11, Bellwarden | Clockwright, { L(S::Armour, 6.f), L(S::CritDamage, 0.08f) }, TEXT("SM_HeldMirrorPlate"), { { TEXT("sendback"), 5.f } }, LOCTEXT("MirrorPlateAct", "Every 5 seconds one shot flies back to whoever sent it.") });
		R.Add({ TEXT("HandLens"), TEXT("Glasses"), LOCTEXT("HandLens", "Hand Lens"), 1, Wizard | Harrier, {}, NAME_None, { { TEXT("marknear"), 0.08f } }, LOCTEXT("HandLensAct", "The foe nearest your aim is marked and takes 8% more from you.") });
		R.Add({ TEXT("TideGlobe"), TEXT("Glasses"), LOCTEXT("TideGlobe", "Tide Globe"), 1, Wizard | Harrier, {}, NAME_None, { { TEXT("fifthback"), 0.33f } }, LOCTEXT("TideGlobeAct", "Every fifth skill gives back a third of what it cost.") });
		R.Add({ TEXT("Spyglass"), TEXT("Glasses"), LOCTEXT("Spyglass", "Spyglass"), 11, Wizard | Harrier, { L(S::CritChance, 0.03f) }, TEXT("SM_HeldSpyglass"), { { TEXT("farmore"), 700.f, 0.12f } }, LOCTEXT("SpyglassAct", "Foes beyond 7 meters take 12% more from you.") });
		R.Add({ TEXT("StarDisc"), TEXT("Glasses"), LOCTEXT("StarDisc", "Star Disc"), 11, Wizard | Harrier, { L(S::SpellPower, 0.04f) }, TEXT("SM_HeldStarDisc"), { { TEXT("discs"), 2.f, 0.25f } }, LOCTEXT("StarDiscAct", "Two discs circle you and cut whom they touch for 25% weapon damage.") });
		R.Add({ TEXT("Logbook"), TEXT("Voices"), LOCTEXT("Logbook", "Water-Stained Logbook"), 1, Wizard | Harrier | Bellwarden, {}, NAME_None, { { TEXT("newskill"), 0.04f, 0.16f, 6.f } }, LOCTEXT("LogbookAct", "Each different skill within 6 seconds adds 4% damage, 16% at most.") });
		R.Add({ TEXT("HuntersHorn"), TEXT("Voices"), LOCTEXT("HuntersHorn", "Hunter's Horn"), 1, Wizard | Harrier | Bellwarden, {}, NAME_None, { { TEXT("firstsight"), 4.f, 0.1f } }, LOCTEXT("HuntersHornAct", "When a group first sees you, you strike and walk 10% faster for 4 seconds.") });
		R.Add({ TEXT("StormWhistle"), TEXT("Voices"), LOCTEXT("StormWhistle", "Storm Whistle"), 11, Wizard | Harrier | Bellwarden, { L(S::SpellPower, 0.05f), L(S::MoveSpeed, 0.03f) }, TEXT("SM_HeldStormWhistle"), { { TEXT("gust"), 8.f, 1.f } }, LOCTEXT("StormWhistleAct", "Every 8 seconds a gust turns shots aside for one second.") });
		R.Add({ TEXT("PsalmSlate"), TEXT("Voices"), LOCTEXT("PsalmSlate", "Psalm Slate"), 11, Wizard | Harrier | Bellwarden, { L(S::Mana, 10.f), L(S::Health, 6.f) }, TEXT("SM_HeldPsalmSlate"), { { TEXT("standgauge"), 1.5f, 1.f } }, LOCTEXT("PsalmSlateAct", "Stand for 1.5 seconds and your gauge comes back twice as fast.") });
		R.Add({ TEXT("SnuffLamp"), TEXT("Lights"), LOCTEXT("SnuffLamp", "Snuff Lamp"), 1, Wickblade | Wizard, {}, NAME_None, { { TEXT("unheard"), 0.15f } }, LOCTEXT("SnuffLampAct", "Foes notice you 15% later.") });
		R.Add({ TEXT("JarOfEels"), TEXT("Lights"), LOCTEXT("JarOfEels", "Jar of Eels"), 11, Wickblade | Wizard, { L(S::VoltPower, 0.08f) }, TEXT("SM_HeldJarOfEels"), { { TEXT("everyhit"), 10.f, 0.8f, 3.f } }, LOCTEXT("JarOfEelsAct", "Every tenth hit an eel leaps out: 80% weapon damage and a jolt.") });
		R.Add({ TEXT("EmberBox"), TEXT("Lights"), LOCTEXT("EmberBox", "Ember Box"), 11, Wickblade | Wizard, { L(S::EmberPower, 0.08f) }, TEXT("SM_HeldEmberBox"), { { TEXT("coals"), 3.f, 1.f, 200.f } }, LOCTEXT("EmberBoxAct", "Foes you fell leave coals. Three coals close together burst for 100% weapon damage.") });
		R.Add({ TEXT("MoonCandle"), TEXT("Lights"), LOCTEXT("MoonCandle", "Moon Candle"), 11, Wickblade | Wizard, { L(S::HealthOnKill, 1.f), L(S::Mana, 8.f) }, TEXT("SM_HeldMoonCandle"), { { TEXT("calmward"), 10.f, 0.08f } }, LOCTEXT("MoonCandleAct", "After 10 seconds without harm a ward of 8% of your health grows.") });
		R.Add({ TEXT("BarbQuiver"), TEXT("Belts"), LOCTEXT("BarbQuiver", "Barb Quiver"), 1, Harrier | Wickblade, {}, NAME_None, { { TEXT("eighthtwice"), 8.f } }, LOCTEXT("BarbQuiverAct", "Every eighth shot or cut goes off twice.") });
		R.Add({ TEXT("ThrowingBelt"), TEXT("Belts"), LOCTEXT("ThrowingBelt", "Throwing Belt"), 1, Harrier | Wickblade, {}, NAME_None, { { TEXT("slipknives"), 2.f, 0.4f } }, LOCTEXT("ThrowingBeltAct", "Slipstep throws two knives, 40% weapon damage each.") });
		R.Add({ TEXT("SpareBlade"), TEXT("Belts"), LOCTEXT("SpareBlade", "Spare Blade"), 11, Harrier | Wickblade, { L(S::CritChance, 0.02f), L(S::SpellPower, 0.05f) }, TEXT("SM_HeldSpareBlade"), { { TEXT("afterheld"), 0.5f } }, LOCTEXT("SpareBladeAct", "A held end is followed by one more cut.") });
		R.Add({ TEXT("PowderHorn"), TEXT("Belts"), LOCTEXT("PowderHorn", "Powder Horn"), 11, Harrier | Wickblade, { L(S::ForcePower, 0.08f) }, TEXT("SM_HeldPowderHorn"), { { TEXT("firstburst"), 120.f, 4.f, 0.45f } }, LOCTEXT("PowderHornAct", "Every 4 seconds the first hit of a row bursts, 1.2 meters around, for 45% weapon damage.") });
		R.Add({ TEXT("ToolRoll"), TEXT("Cases"), LOCTEXT("ToolRoll", "Tool Roll"), 1, Clockwright | Bellwarden, {}, NAME_None, { { TEXT("scrap"), 3.f, 0.05f } }, LOCTEXT("ToolRollAct", "Things you break mend a machine, or give 3 gauge.") });
		R.Add({ TEXT("GearCase"), TEXT("Cases"), LOCTEXT("GearCase", "Gear Case"), 1, Clockwright | Bellwarden, {}, NAME_None, { { TEXT("freeskill"), 12.f } }, LOCTEXT("GearCaseAct", "Every 12 seconds your next skill costs nothing.") });
		R.Add({ TEXT("BrassRat"), TEXT("Cases"), LOCTEXT("BrassRat", "Brass Rat"), 11, Clockwright | Bellwarden, { L(S::Luck, 0.06f), L(S::Mana, 6.f) }, TEXT("SM_HeldBrassRat"), { { TEXT("rat"), 0.3f } }, LOCTEXT("BrassRatAct", "A rat fetches filings and bites for 30% weapon damage a second.") });
		R.Add({ TEXT("SpringArm"), TEXT("Cases"), LOCTEXT("SpringArm", "Spring Arm"), 11, Clockwright | Bellwarden, { L(S::CastSpeed, 0.04f) }, TEXT("SM_HeldSpringArm"), { { TEXT("backarm"), 2.f, 0.6f } }, LOCTEXT("SpringArmAct", "An arm on your back strikes whoever is behind you every 2 seconds for 60% weapon damage.") });
		R.Add({ TEXT("WeatherGlass"), TEXT("Glasses"), LOCTEXT("WeatherGlass", "Weather Glass"), 4, Wizard, {}, NAME_None, {}, FText() });
		R.Add({ TEXT("FerryLedger"), TEXT("Voices"), LOCTEXT("FerryLedger", "Ferry Ledger"), 4, Wizard, {}, NAME_None, {}, FText() });
		R.Add({ TEXT("HarbourDoor"), TEXT("Shields"), LOCTEXT("HarbourDoor", "Harbor Door"), 4, Bellwarden, {}, NAME_None, {}, FText() });
		R.Add({ TEXT("SpikedFender"), TEXT("Shields"), LOCTEXT("SpikedFender", "Spiked Fender"), 4, Bellwarden, {}, NAME_None, {}, FText() });
		R.Add({ TEXT("GullGlove"), TEXT("Voices"), LOCTEXT("GullGlove", "Gull Glove"), 4, Harrier, {}, NAME_None, {}, FText() });
		R.Add({ TEXT("OiledQuiver"), TEXT("Belts"), LOCTEXT("OiledQuiver", "Oiled Quiver"), 4, Harrier, {}, NAME_None, {}, FText() });
		R.Add({ TEXT("MirrorDirk"), TEXT("Belts"), LOCTEXT("MirrorDirk", "Mirror Dirk"), 4, Wickblade, {}, NAME_None, {}, FText() });
		R.Add({ TEXT("SmokePouch"), TEXT("Belts"), LOCTEXT("SmokePouch", "Smoke Pouch"), 4, Wickblade, {}, NAME_None, {}, FText() });
		R.Add({ TEXT("SpareBoiler"), TEXT("Cases"), LOCTEXT("SpareBoiler", "Spare Boiler"), 4, Clockwright, {}, NAME_None, {}, FText() });
		R.Add({ TEXT("MagnetBoard"), TEXT("Cases"), LOCTEXT("MagnetBoard", "Magnet Board"), 4, Clockwright, {}, NAME_None, {}, FText() });
		for (auto& Hand : R) { if (Hand.From != 4) { GloamVigil::Extend(Hand.ClassMask); } }
		GloamVigil::AddOffhands(R);
		GloamReachGear::AddOffhands(R);
		return R;
	}();
	return Rows;
}

const TArray<FGloamClothFamily>& GloamArmoury::ClothFamilies()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamClothFamily> Rows = []()
	{
		TArray<FGloamClothFamily> R;
		R.Add({ TEXT("Oilcloth"), LOCTEXT("ClothOilcloth", "Oilcloth"), EGloamHeft::Light, { { TEXT("brineless"), 0.06f }, { TEXT("drywalk"), 1.f } }, { { TEXT("slipwave"), 0.8f } }, LOCTEXT("ClothOilclothOne", "6% less Brine harm. Water does not slow you."), LOCTEXT("ClothOilclothFour", "Slipstep through water sends out a wave for 80% weapon damage.") });
		R.Add({ TEXT("Felt"), LOCTEXT("ClothFelt", "Felt"), EGloamHeft::Light, { { TEXT("unheard"), 0.04f } }, { { TEXT("unseenblow"), 0.4f } }, LOCTEXT("ClothFeltOne", "Foes hear you 4% later."), LOCTEXT("ClothFeltFour", "Your first blow on a foe that has not noticed you does 40% more, and wakes nobody.") });
		R.Add({ TEXT("Gullfeather"), LOCTEXT("ClothGullfeather", "Gullfeather"), EGloamHeft::Light, { { TEXT("slipfar"), 0.03f } }, { { TEXT("slipquick"), 3.f, 0.12f } }, LOCTEXT("ClothGullfeatherOne", "Slipstep carries you 3% further."), LOCTEXT("ClothGullfeatherFour", "For 3 seconds after Slipstep you strike 12% faster.") });
		R.Add({ TEXT("Netmail"), LOCTEXT("ClothNetmail", "Netmail"), EGloamHeft::Middle, { { TEXT("shotless"), 0.03f } }, { { TEXT("catchshot"), 6.f, 0.8f } }, LOCTEXT("ClothNetmailOne", "3% less harm from shots."), LOCTEXT("ClothNetmailFour", "Every 6 seconds you catch one shot and throw it back for 80% weapon damage.") });
		R.Add({ TEXT("DiversHide"), LOCTEXT("ClothDiversHide", "Diver's Hide"), EGloamHeft::Middle, { { TEXT("statesless"), 0.08f } }, { { TEXT("shrugstate"), 1.f, 8.f } }, LOCTEXT("ClothDiversHideOne", "Burning, chill and the like last 8% shorter on you."), LOCTEXT("ClothDiversHideFour", "What ails you ends after a second and gives you 8 gauge.") });
		R.Add({ TEXT("Ushers"), LOCTEXT("ClothUshers", "Usher's Livery"), EGloamHeft::Middle, { { TEXT("staggermore"), 0.03f } }, { { TEXT("lateboost"), 0.2f } }, LOCTEXT("ClothUshersOne", "You stagger 3% faster."), LOCTEXT("ClothUshersFour", "After a dodge at the last moment the whole next row does 20% more.") });
		R.Add({ TEXT("Boilerplate"), LOCTEXT("ClothBoilerplate", "Boilerplate"), EGloamHeft::Heavy, { { TEXT("frontless"), 0.03f } }, { { TEXT("steamback"), 0.1f, 1.f, 5.f } }, LOCTEXT("ClothBoilerplateOne", "3% less harm from the front."), LOCTEXT("ClothBoilerplateFour", "A blow of a tenth of your health lets off steam ahead of you, 100% weapon damage, every 5 seconds at most.") });
		R.Add({ TEXT("Bellmetal"), LOCTEXT("ClothBellmetal", "Bellmetal"), EGloamHeft::Heavy, { { TEXT("staggerback"), 3.f } }, { { TEXT("fourthtoll"), 4.f, 1.2f, 260.f, 20.f } }, LOCTEXT("ClothBellmetalOne", "Whoever strikes you is staggered a little."), LOCTEXT("ClothBellmetalFour", "Every fourth blow you take tolls: 120% weapon damage, 2.6 meters around, and a hard stagger.") });
		R.Add({ TEXT("Barnacle"), LOCTEXT("ClothBarnacle", "Barnacle"), EGloamHeft::Heavy, { { TEXT("thorns"), 0.04f } }, { { TEXT("crust"), 1.f, 0.08f } }, LOCTEXT("ClothBarnacleOne", "4% of blows from close by go back."), LOCTEXT("ClothBarnacleFour", "Stand for a second and a crust grows: a ward of 8% of your health. Slipstep breaks it off.") });
		GloamReachGear::AddClothFamilies(R);
		return R;
	}();
	return Rows;
}

const TArray<FGloamClothRow>& GloamArmoury::Clothes()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamClothRow> Rows = []()
	{
		TArray<FGloamClothRow> R;
		R.Add({ TEXT("ReadingHood"), TEXT("Oilcloth"), EGloamSlot::Helmet, 0, 1, LOCTEXT("ReadingHood", "Reading Hood"), {} });
		R.Add({ TEXT("OilclothRobe"), TEXT("Oilcloth"), EGloamSlot::Chest, 0, 1, LOCTEXT("OilclothRobe", "Oilcloth Robe"), {} });
		R.Add({ TEXT("WaxedGloves"), TEXT("Oilcloth"), EGloamSlot::Gloves, 0, 1, LOCTEXT("WaxedGloves", "Waxed Gloves"), {} });
		R.Add({ TEXT("OilskinOvershoes"), TEXT("Oilcloth"), EGloamSlot::Boots, 0, 11, LOCTEXT("OilskinOvershoes", "Oilskin Overshoes"), { L(S::Armour, 2.f), L(S::Mana, 7.f) } });
		R.Add({ TEXT("WickCap"), TEXT("Felt"), EGloamSlot::Helmet, 0, 1, LOCTEXT("WickCap", "Wick Cap"), {} });
		R.Add({ TEXT("FeltCoat"), TEXT("Felt"), EGloamSlot::Chest, 0, 11, LOCTEXT("FeltCoat", "Felt Coat"), { L(S::Armour, 6.f), L(S::SpellPower, 0.05f) } });
		R.Add({ TEXT("FeltGloves"), TEXT("Felt"), EGloamSlot::Gloves, 0, 11, LOCTEXT("FeltGloves", "Felt Gloves"), { L(S::Armour, 2.f), L(S::SpellPower, 0.04f) } });
		R.Add({ TEXT("FeltSlippers"), TEXT("Felt"), EGloamSlot::Boots, 0, 1, LOCTEXT("FeltSlippers", "Felt Slippers"), {} });
		R.Add({ TEXT("GullMask"), TEXT("Gullfeather"), EGloamSlot::Helmet, 0, 4, LOCTEXT("GullMask", "Gull Mask"), {} });
		R.Add({ TEXT("GullfeatherCloak"), TEXT("Gullfeather"), EGloamSlot::Chest, 0, 11, LOCTEXT("GullfeatherCloak", "Gullfeather Cloak"), { L(S::Armour, 7.f), L(S::DodgeRecharge, 0.08f) } });
		R.Add({ TEXT("GullfeatherCuffs"), TEXT("Gullfeather"), EGloamSlot::Gloves, 0, 11, LOCTEXT("GullfeatherCuffs", "Gullfeather Cuffs"), { L(S::Armour, 2.f), L(S::DodgeRecharge, 0.05f) } });
		R.Add({ TEXT("GullfootBoots"), TEXT("Gullfeather"), EGloamSlot::Boots, 0, 1, LOCTEXT("GullfootBoots", "Gullfoot Boots"), {} });
		R.Add({ TEXT("NetCoif"), TEXT("Netmail"), EGloamSlot::Helmet, 1, 11, LOCTEXT("NetCoif", "Net Coif"), { L(S::Armour, 7.f), L(S::CritDamage, 0.06f) } });
		R.Add({ TEXT("NetmendersVest"), TEXT("Netmail"), EGloamSlot::Chest, 1, 1, LOCTEXT("NetmendersVest", "Netmender's Vest"), {} });
		R.Add({ TEXT("WireMitts"), TEXT("Netmail"), EGloamSlot::Gloves, 1, 1, LOCTEXT("WireMitts", "Wire Mitts"), {} });
		R.Add({ TEXT("NetShoes"), TEXT("Netmail"), EGloamSlot::Boots, 1, 11, LOCTEXT("NetShoes", "Net Shoes"), { L(S::Armour, 5.f), L(S::CritDamage, 0.06f) } });
		R.Add({ TEXT("DiversCowl"), TEXT("DiversHide"), EGloamSlot::Helmet, 1, 1, LOCTEXT("DiversCowl", "Diver's Cowl"), {} });
		R.Add({ TEXT("DiversJacket"), TEXT("DiversHide"), EGloamSlot::Chest, 1, 11, LOCTEXT("DiversJacket", "Diver's Jacket"), { L(S::Armour, 9.f), L(S::Health, 8.f) } });
		R.Add({ TEXT("LinesmansGrips"), TEXT("DiversHide"), EGloamSlot::Gloves, 1, 1, LOCTEXT("LinesmansGrips", "Linesman's Grips"), {} });
		R.Add({ TEXT("SiltWaders"), TEXT("DiversHide"), EGloamSlot::Boots, 1, 1, LOCTEXT("SiltWaders", "Silt Waders"), {} });
		R.Add({ TEXT("UshersShako"), TEXT("Ushers"), EGloamSlot::Helmet, 1, 11, LOCTEXT("UshersShako", "Usher's Shako"), { L(S::Armour, 7.f), L(S::CritChance, 0.02f) } });
		R.Add({ TEXT("UshersCoat"), TEXT("Ushers"), EGloamSlot::Chest, 1, 1, LOCTEXT("UshersCoat", "Usher's Coat"), {} });
		R.Add({ TEXT("UshersGloves"), TEXT("Ushers"), EGloamSlot::Gloves, 1, 11, LOCTEXT("UshersGloves", "Usher's Gloves"), { L(S::Armour, 4.f), L(S::CritChance, 0.02f) } });
		R.Add({ TEXT("UshersShoes"), TEXT("Ushers"), EGloamSlot::Boots, 1, 11, LOCTEXT("UshersShoes", "Usher's Shoes"), { L(S::Armour, 5.f), L(S::CritChance, 0.02f) } });
		R.Add({ TEXT("BoilerHelm"), TEXT("Boilerplate"), EGloamSlot::Helmet, 2, 11, LOCTEXT("BoilerHelm", "Boiler Helm"), { L(S::Armour, 9.f), L(S::Health, 4.f) } });
		R.Add({ TEXT("BoilerplateCoat"), TEXT("Boilerplate"), EGloamSlot::Chest, 2, 1, LOCTEXT("BoilerplateCoat", "Boilerplate Coat"), {} });
		R.Add({ TEXT("HaulersGauntlets"), TEXT("Boilerplate"), EGloamSlot::Gloves, 2, 1, LOCTEXT("HaulersGauntlets", "Hauler's Gauntlets"), {} });
		R.Add({ TEXT("LeadSoles"), TEXT("Boilerplate"), EGloamSlot::Boots, 2, 1, LOCTEXT("LeadSoles", "Lead Soles"), {} });
		R.Add({ TEXT("BellCasque"), TEXT("Bellmetal"), EGloamSlot::Helmet, 2, 11, LOCTEXT("BellCasque", "Bell Casque"), { L(S::Armour, 8.f), L(S::ForcePower, 0.05f) } });
		R.Add({ TEXT("BellmetalCuirass"), TEXT("Bellmetal"), EGloamSlot::Chest, 2, 11, LOCTEXT("BellmetalCuirass", "Bellmetal Cuirass"), { L(S::Armour, 12.f), L(S::ForcePower, 0.05f) } });
		R.Add({ TEXT("BellmetalFists"), TEXT("Bellmetal"), EGloamSlot::Gloves, 2, 11, LOCTEXT("BellmetalFists", "Bellmetal Fists"), { L(S::Armour, 5.f), L(S::ForcePower, 0.04f) } });
		R.Add({ TEXT("BellmetalGreaves"), TEXT("Bellmetal"), EGloamSlot::Boots, 2, 11, LOCTEXT("BellmetalGreaves", "Bellmetal Greaves"), { L(S::Armour, 6.f), L(S::ForcePower, 0.04f) } });
		R.Add({ TEXT("BarnacleHelm"), TEXT("Barnacle"), EGloamSlot::Helmet, 2, 1, LOCTEXT("BarnacleHelm", "Barnacle Helm"), {} });
		R.Add({ TEXT("BarnacleMantle"), TEXT("Barnacle"), EGloamSlot::Chest, 2, 11, LOCTEXT("BarnacleMantle", "Barnacle Mantle"), { L(S::Armour, 12.f), L(S::HealthOnKill, 1.f) } });
		R.Add({ TEXT("BarnacleGrips"), TEXT("Barnacle"), EGloamSlot::Gloves, 2, 11, LOCTEXT("BarnacleGrips", "Barnacle Grips"), { L(S::Armour, 5.f), L(S::HealthOnKill, 1.f) } });
		R.Add({ TEXT("BarnacleBoots"), TEXT("Barnacle"), EGloamSlot::Boots, 2, 11, LOCTEXT("BarnacleBoots", "Barnacle Boots"), { L(S::Armour, 6.f), L(S::HealthOnKill, 1.f) } });
		R.Add({ TEXT("ReedSlippers"), TEXT("Oilcloth"), EGloamSlot::Boots, 0, 4, LOCTEXT("ReedSlippers", "Reed Slippers"), {} });
		R.Add({ TEXT("ThimbleGloves"), TEXT("Felt"), EGloamSlot::Gloves, 0, 4, LOCTEXT("ThimbleGloves", "Thimble Gloves"), {} });
		R.Add({ TEXT("SailclothJerkin"), TEXT("Gullfeather"), EGloamSlot::Chest, 0, 4, LOCTEXT("SailclothJerkin", "Sailcloth Jerkin"), {} });
		R.Add({ TEXT("SplicingGloves"), TEXT("Netmail"), EGloamSlot::Gloves, 1, 4, LOCTEXT("SplicingGloves", "Splicing Gloves"), {} });
		R.Add({ TEXT("DocksideBoots"), TEXT("DiversHide"), EGloamSlot::Boots, 1, 4, LOCTEXT("DocksideBoots", "Dockside Boots"), {} });
		R.Add({ TEXT("ChartCap"), TEXT("Ushers"), EGloamSlot::Helmet, 1, 4, LOCTEXT("ChartCap", "Chart Cap"), {} });
		R.Add({ TEXT("SignalCoat"), TEXT("Ushers"), EGloamSlot::Chest, 1, 4, LOCTEXT("SignalCoat", "Signal Coat"), {} });
		R.Add({ TEXT("KettleHelm"), TEXT("Boilerplate"), EGloamSlot::Helmet, 2, 4, LOCTEXT("KettleHelm", "Kettle Helm"), {} });
		R.Add({ TEXT("BulkheadPlate"), TEXT("Boilerplate"), EGloamSlot::Chest, 2, 4, LOCTEXT("BulkheadPlate", "Bulkhead Plate"), {} });
		R.Add({ TEXT("ViceGauntlets"), TEXT("Bellmetal"), EGloamSlot::Gloves, 2, 4, LOCTEXT("ViceGauntlets", "Vice Gauntlets"), {} });
		R.Add({ TEXT("BallastBoots"), TEXT("Barnacle"), EGloamSlot::Boots, 2, 4, LOCTEXT("BallastBoots", "Ballast Boots"), {} });
		GloamVigil::AddClothes(R);
		GloamReachGear::AddClothes(R);
		return R;
	}();
	return Rows;
}

const TArray<FGloamJewelRow>& GloamArmoury::Jewels()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamJewelRow> Rows = []()
	{
		TArray<FGloamJewelRow> R;
		R.Add({ TEXT("TideLocket"), LOCTEXT("TideLocket", "Tide Locket"), EGloamSlot::Amulet, { L(S::Health, 8.f), L(S::DodgeRecharge, 0.06f) }, TEXT("CordedVial") });
		R.Add({ TEXT("GullSkull"), LOCTEXT("GullSkull", "Gull Skull"), EGloamSlot::Amulet, { L(S::CritChance, 0.03f) }, TEXT("PlumbPendant") });
		R.Add({ TEXT("StarDial"), LOCTEXT("StarDial", "Star Dial"), EGloamSlot::Amulet, { L(S::CooldownCut, 0.04f) }, TEXT("PlumbPendant") });
		R.Add({ TEXT("GlassBand"), LOCTEXT("GlassBand", "Glass Band"), EGloamSlot::RingLeft, { L(S::CritDamage, 0.08f) }, TEXT("CogRing") });
		R.Add({ TEXT("SaltRing"), LOCTEXT("SaltRing", "Salt Ring"), EGloamSlot::RingLeft, { L(S::BrinePower, 0.05f), L(S::VoltPower, 0.05f) }, TEXT("KelpBand") });
		R.Add({ TEXT("EyeRing"), LOCTEXT("EyeRing", "Eye Ring"), EGloamSlot::RingLeft, { L(S::Luck, 0.06f) }, TEXT("HawserRing") });
		GloamReachGear::AddJewels(R);
		return R;
	}();
	return Rows;
}

const TArray<FGloamHeftRow>& GloamArmoury::Hefts()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamHeftRow> Rows = []()
	{
		TArray<FGloamHeftRow> R;
		R.Add({ EGloamHeft::Light, 0, 3, 540.f, 0.8f, 0.25f, 0.22f, 0.f, 0.f, 0.35f, 0.85f, 0.15f, 0.f, 0.f, 0.f, 0.f });
		R.Add({ EGloamHeft::Middle, 4, 6, 480.f, 1.f, 0.25f, 0.18f, 0.f, 0.f, 0.2f, 1.f, 0.f, 0.f, 4.f, 0.f, 0.f });
		R.Add({ EGloamHeft::Heavy, 7, 10, 400.f, 1.2f, 0.25f, 0.18f, 0.15f, 0.5f, 0.f, 1.1f, 0.f, 10.f, 0.f, 300.f, 0.4f });
		return R;
	}();
	return Rows;
}

const TArray<FGloamGradeRow>& GloamArmoury::Grades()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamGradeRow> Rows = []()
	{
		TArray<FGloamGradeRow> R;
		R.Add({ Q::Plain, 0, 0, 0.f, 0.f });
		R.Add({ Q::Etched, 0, 4, 0.1f, 0.f });
		R.Add({ Q::Gilded, 1, 0, 0.25f, 0.f });
		R.Add({ Q::Moonlit, 1, 3, 0.4f, 0.2f });
		R.Add({ Q::Storied, 1, 0, 0.25f, 0.45f });
		R.Add({ Q::Matched, 1, 0, 0.f, 0.f });
		R.Add({ Q::Abyssal, 2, 0, 0.6f, 0.45f });
		return R;
	}();
	return Rows;
}

const TArray<FGloamNamedRow>& GloamArmoury::Named()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamNamedRow> Rows = []()
	{
		TArray<FGloamNamedRow> R;
		R.Add({ TEXT("FerrymansLastLight"), TEXT("Lampstaff"), Q::Storied, B::DrownedHalls, K::Lampwright, { { TEXT("everyblow"), 10.f, 2.2f }, { TEXT("through"), 99.f } }, LOCTEXT("NamedFerrymansLastLight", "Ferryman's Last Light"),
			LOCTEXT("NamedFerrymansLastLightBlurb", "Every tenth dart is a small boat of light. It goes through everything for 220% weapon damage.") });
		R.Add({ TEXT("OldArgument"), TEXT("BrassRod"), Q::Moonlit, B::BoilerDeeps, K::OrphanEngine, { { TEXT("collide"), 0.6f } }, LOCTEXT("NamedOldArgument", "Old Argument"),
			LOCTEXT("NamedOldArgumentBlurb", "A foe pushed into another hurts both for 60% weapon damage.") });
		R.Add({ TEXT("SlowMoon"), TEXT("DriftCrook"), Q::Abyssal, B::StarVault, K::OldMeridian, { { TEXT("oneorb"), 0.1f, 2.f } }, LOCTEXT("NamedSlowMoon", "Slow Moon"),
			LOCTEXT("NamedSlowMoonBlurb", "You have one orb and it never ends. It follows you and grows 10% with each foe that falls, to double.") });
		R.Add({ TEXT("TheNinthFathom"), TEXT("SoundingPole"), Q::Storied, B::DrownedHalls, K::MotherNacre, { { TEXT("samespot"), 3.f, 160.f, 4.f, 0.5f } }, LOCTEXT("NamedTheNinthFathom", "The Ninth Fathom"),
			LOCTEXT("NamedTheNinthFathomBlurb", "Three spouts on one spot leave dark water for 4 seconds: 50% weapon damage a second.") });
		R.Add({ TEXT("WidowsLamp"), TEXT("SwingLamp"), Q::Storied, B::InkArchive, K::Lampwright, { { TEXT("flameline"), 400.f, 0.6f } }, LOCTEXT("NamedWidowsLamp", "Widow's Lamp"),
			LOCTEXT("NamedWidowsLampBlurb", "Between two of your flames less than 4 meters apart a line burns for 60% weapon damage a second.") });
		R.Add({ TEXT("BreathOfTheHarbour"), TEXT("FogCenser"), Q::Moonlit, B::FrostedPumps, K::ChoirmasterEbb, { { TEXT("cloudwalks"), 1.f }, { TEXT("cloudlonger"), 2.f } }, LOCTEXT("NamedBreathOfTheHarbour", "Breath of the Harbor"),
			LOCTEXT("NamedBreathOfTheHarbourBlurb", "The cloud walks with you and lasts 2 seconds longer.") });
		R.Add({ TEXT("KeeperUnsleeping"), TEXT("BeaconFlail"), Q::Abyssal, B::GlassReef, K::Lampwright, { { TEXT("every"), 5.f, 1.4f }, { TEXT("round"), 900.f } }, LOCTEXT("NamedKeeperUnsleeping", "Keeper Unsleeping"),
			LOCTEXT("NamedKeeperUnsleepingBlurb", "Every 5 seconds a light turns once around you by itself for 140% weapon damage, 9 meters far.") });
		R.Add({ TEXT("WrongNote"), TEXT("TuningFork"), Q::Storied, B::Town, K::ChoirmasterEbb, { { TEXT("ringback"), 0.2f } }, LOCTEXT("NamedWrongNote", "Wrong Note"),
			LOCTEXT("NamedWrongNoteBlurb", "Each ring comes back to you and goes out once more, at a fifth of its strength.") });
		R.Add({ TEXT("EightBells"), TEXT("DeckBell"), Q::Abyssal, B::Town, K::ChoirmasterEbb, { { TEXT("everyring"), 8.f, 8.f, 0.35f, 1.2f } }, LOCTEXT("NamedEightBells", "Eight Bells"),
			LOCTEXT("NamedEightBellsBlurb", "Every eighth ring is struck eight times in little more than a second, 35% each.") });
		R.Add({ TEXT("LowWaterGong"), TEXT("TideGong"), Q::Moonlit, B::DrownedHalls, K::MotherNacre, { { TEXT("wavepull"), 1.f } }, LOCTEXT("NamedLowWaterGong", "Low Water Gong"),
			LOCTEXT("NamedLowWaterGongBlurb", "Your waves pull where they pushed.") });
		R.Add({ TEXT("TheUnfinishedSong"), TEXT("WaterHarp"), Q::Storied, B::KelpGardens, K::ChoirmasterEbb, { { TEXT("stringstay"), 1.5f, 0.5f } }, LOCTEXT("NamedTheUnfinishedSong", "The Unfinished Song"),
			LOCTEXT("NamedTheUnfinishedSongBlurb", "Strings stay for 1.5 seconds and cut whoever crosses them for 50% weapon damage.") });
		R.Add({ TEXT("LongGrudge"), TEXT("BoatPike"), Q::Moonlit, B::BoilerDeeps, K::Underbloom, { { TEXT("grudge"), 0.3f } }, LOCTEXT("NamedLongGrudge", "Long Grudge"),
			LOCTEXT("NamedLongGrudgeBlurb", "The foe that hurt you last takes 30% more from you.") });
		R.Add({ TEXT("StraightRoadHome"), TEXT("HeronLance"), Q::Storied, B::GlassReef, K::MotherNacre, { { TEXT("lane"), 4.f, 0.2f, 0.5f } }, LOCTEXT("NamedStraightRoadHome", "Straight Road Home"),
			LOCTEXT("NamedStraightRoadHomeBlurb", "Your run leaves a lane for 4 seconds. You are 20% faster on it, and foes burn: 50% weapon damage a second.") });
		R.Add({ TEXT("NineEels"), TEXT("EelFork"), Q::Abyssal, B::KelpGardens, K::Underbloom, { { TEXT("pinleap"), 8.f, 0.7f } }, LOCTEXT("NamedNineEels", "Nine Eels"),
			LOCTEXT("NamedNineEelsBlurb", "A pinned foe throws lightning at eight others for 70% weapon damage each.") });
		R.Add({ TEXT("RedFlagWhiteFlag"), TEXT("SignalPole"), Q::Storied, B::FrostedPumps, K::OrphanEngine, { { TEXT("redwhite"), 0.2f, 0.01f } }, LOCTEXT("NamedRedFlagWhiteFlag", "Red Flag, White Flag"),
			LOCTEXT("NamedRedFlagWhiteFlagBlurb", "Your flags take turns. Red gives 20% more damage, white mends 1% of your health a second.") });
		R.Add({ TEXT("SundaysClapper"), TEXT("ClapperMaul"), Q::Storied, B::Town, K::OldMeridian, { { TEXT("slamfalls"), 3.f, 1.f } }, LOCTEXT("NamedSundaysClapper", "Sunday's Clapper"),
			LOCTEXT("NamedSundaysClapperBlurb", "The slam strikes once more for each foe that fell since the last one, three times at most.") });
		R.Add({ TEXT("QuarterPast"), TEXT("BellHammer"), Q::Moonlit, B::StarVault, K::OldMeridian, { { TEXT("tollfaster"), 4.f, 0.5f } }, LOCTEXT("NamedQuarterPast", "Quarter Past"),
			LOCTEXT("NamedQuarterPastBlurb", "It tolls at every fourth blow, half as loud.") });
		R.Add({ TEXT("TheFoundation"), TEXT("PileDriver"), Q::Abyssal, B::BoilerDeeps, K::OrphanEngine, { { TEXT("posts"), 3.f, 6.f, 0.5f } }, LOCTEXT("NamedTheFoundation", "The Foundation"),
			LOCTEXT("NamedTheFoundationBlurb", "Three beats raise a stone post for 6 seconds, three at most. Each shakes with your blows for 50% weapon damage.") });
		R.Add({ TEXT("PatientStone"), TEXT("MooringStone"), Q::Storied, B::DrownedHalls, K::Underbloom, { { TEXT("stonedraw"), 260.f } }, LOCTEXT("NamedPatientStone", "Patient Stone"),
			LOCTEXT("NamedPatientStoneBlurb", "A stone that lies still draws small foes from 2.6 meters around.") });
		R.Add({ TEXT("ComeAlongNow"), TEXT("AnchorHook"), Q::Moonlit, B::FrostedPumps, K::MotherNacre, { { TEXT("pulledcrit"), 1.f } }, LOCTEXT("NamedComeAlongNow", "Come Along Now"),
			LOCTEXT("NamedComeAlongNowBlurb", "A foe you pulled takes a critical hit from the next blow.") });
		R.Add({ TEXT("TwoEndsOfOneChain"), TEXT("GrapnelChain"), Q::Storied, B::InkArchive, K::OldMeridian, { { TEXT("tie"), 4.f, 0.35f } }, LOCTEXT("NamedTwoEndsOfOneChain", "Two Ends of One Chain"),
			LOCTEXT("NamedTwoEndsOfOneChainBlurb", "Ties two foes together for 4 seconds. The other takes 35% of what one takes.") });
		R.Add({ TEXT("CatchOfTheDay"), TEXT("LongGaff"), Q::Moonlit, B::KelpGardens, K::MotherNacre, { { TEXT("throwmote"), 0.02f, 3.f } }, LOCTEXT("NamedCatchOfTheDay", "Catch of the Day"),
			LOCTEXT("NamedCatchOfTheDayBlurb", "A thrown foe drops a mote of 2% health, every 3 seconds at most.") });
		R.Add({ TEXT("WholeShoal"), TEXT("WeightedNet"), Q::Abyssal, B::GlassReef, K::Underbloom, { { TEXT("netspread"), 5.f } }, LOCTEXT("NamedWholeShoal", "Whole Shoal"),
			LOCTEXT("NamedWholeShoalBlurb", "The net spreads to the next foe, up to five nets.") });
		R.Add({ TEXT("ThinWhiteLine"), TEXT("WhaleboneSabre"), Q::Storied, B::FrostedPumps, K::TheDream, { { TEXT("lineagain"), 0.8f, 0.6f } }, LOCTEXT("NamedThinWhiteLine", "Thin White Line"),
			LOCTEXT("NamedThinWhiteLineBlurb", "The drawn line opens again after 0.8 seconds at 60%.") });
		R.Add({ TEXT("HardToStarboard"), TEXT("RudderBlade"), Q::Storied, B::StarVault, K::Lampwright, { { TEXT("rowarcs"), 160.f, 240.f, 360.f } }, LOCTEXT("NamedHardToStarboard", "Hard to Starboard"),
			LOCTEXT("NamedHardToStarboardBlurb", "The cuts turn further: 160, 240 and 360 degrees.") });
		R.Add({ TEXT("ButchersPatience"), TEXT("RibSaw"), Q::Moonlit, B::BoilerDeeps, K::TheDream, { { TEXT("wearstay"), 8.f, 1.f } }, LOCTEXT("NamedButchersPatience", "Butcher's Patience"),
			LOCTEXT("NamedButchersPatienceBlurb", "The extra harm holds for 8 seconds and goes to the next foe when one falls.") });
		R.Add({ TEXT("CookAndCaptain"), TEXT("GalleyCleavers"), Q::Abyssal, B::Town, K::MayorOfTin, { { TEXT("lefthandpace"), 0.03f, 0.15f }, { TEXT("righthandharm"), 0.03f, 0.15f } }, LOCTEXT("NamedCookAndCaptain", "Cook and Captain"),
			LOCTEXT("NamedCookAndCaptainBlurb", "Foes that fall to the left hand give pace, to the right one harm: 3% each, 15% at most, until you are hit.") });
		R.Add({ TEXT("FullSteam"), TEXT("BoilerFists"), Q::Storied, B::BoilerDeeps, K::OrphanEngine, { { TEXT("ventfaster"), 5.f }, { TEXT("ventstep"), 120.f } }, LOCTEXT("NamedFullSteam", "Full Steam"),
			LOCTEXT("NamedFullSteamBlurb", "Lets off steam at every fifth hit, and it carries you 1.2 meters on.") });
		R.Add({ TEXT("Handshake"), TEXT("PistonGloves"), Q::Moonlit, B::Town, K::MayorOfTin, { { TEXT("wallstick"), 1.4f } }, LOCTEXT("NamedHandshake", "Handshake"),
			LOCTEXT("NamedHandshakeBlurb", "A foe thrown at a wall sticks there for 1.4 seconds.") });
		R.Add({ TEXT("BorrowedBody"), TEXT("ShellClaws"), Q::Abyssal, B::Maw, K::TheDream, { { TEXT("heldstrikes"), 1.f } }, LOCTEXT("NamedBorrowedBody", "Borrowed Body"),
			LOCTEXT("NamedBorrowedBodyBlurb", "The foe you hold strikes its fellows with its own blows.") });
		R.Add({ TEXT("LongWayRound"), TEXT("ReelBow"), Q::Storied, B::KelpGardens, K::Underbloom, { { TEXT("turnonce"), 1.f } }, LOCTEXT("NamedLongWayRound", "Long Way Round"),
			LOCTEXT("NamedLongWayRoundBlurb", "A barb that misses turns once and tries again.") });
		R.Add({ TEXT("SkyNail"), TEXT("RibBow"), Q::Abyssal, B::StarVault, K::OldMeridian, { { TEXT("pinline"), 0.8f } }, LOCTEXT("NamedSkyNail", "Sky Nail"),
			LOCTEXT("NamedSkyNailBlurb", "A line runs from the pinned foe to you. Walk, and it cuts for 80% weapon damage a second.") });
		R.Add({ TEXT("RainOnStrings"), TEXT("HarpBow"), Q::Moonlit, B::KelpGardens, K::TheDream, { { TEXT("arrowsagain"), 5.f, 0.4f } }, LOCTEXT("NamedRainOnStrings", "Rain on Strings"),
			LOCTEXT("NamedRainOnStringsBlurb", "The five arrows fall a second time from above, at 40%.") });
		R.Add({ TEXT("TheLongRope"), TEXT("HarpoonGun"), Q::Storied, B::GlassReef, K::MotherNacre, { { TEXT("ropemany"), 3.f } }, LOCTEXT("NamedTheLongRope", "The Long Rope"),
			LOCTEXT("NamedTheLongRopeBlurb", "One line holds three foes.") });
		R.Add({ TEXT("LeftAndLeftAgain"), TEXT("TwinCrossbow"), Q::Moonlit, B::InkArchive, K::MayorOfTin, { { TEXT("quickload"), 0.4f } }, LOCTEXT("NamedLeftAndLeftAgain", "Left, and Left Again"),
			LOCTEXT("NamedLeftAndLeftAgainBlurb", "If the last bolt felled its foe, loading takes only 0.4 seconds.") });
		R.Add({ TEXT("ShipwrightsTemper"), TEXT("RivetGun"), Q::Storied, B::FrostedPumps, K::OrphanEngine, { { TEXT("threemarks"), 3.f, 1.8f } }, LOCTEXT("NamedShipwrightsTemper", "Shipwright's Temper"),
			LOCTEXT("NamedShipwrightsTemperBlurb", "Three marks on one foe become a plate that bursts for 180% weapon damage.") });
		R.Add({ TEXT("FurnaceMouth"), TEXT("BellowsGun"), Q::Abyssal, B::BoilerDeeps, K::Lampwright, { { TEXT("whitebreath"), 2.f, 0.5f, 0.015f, 0.2f } }, LOCTEXT("NamedFurnaceMouth", "Furnace Mouth"),
			LOCTEXT("NamedFurnaceMouthBlurb", "After 2 seconds the breath is white: 50% more damage, and it costs 1.5% health a second, never the last fifth.") });
		R.Add({ TEXT("TwoCandlesOneWind"), TEXT("WickKnives"), Q::Storied, B::InkArchive, K::Lampwright, { { TEXT("pastcut"), 4.f, 1.f } }, LOCTEXT("NamedTwoCandlesOneWind", "Two Candles, One Wind"),
			LOCTEXT("NamedTwoCandlesOneWindBlurb", "The fourth cut also falls where you stood a second ago.") });
		R.Add({ TEXT("WrongDancePartner"), TEXT("HookKnives"), Q::Moonlit, B::Town, K::ChoirmasterEbb, { { TEXT("turnedstrikes"), 0.8f } }, LOCTEXT("NamedWrongDancePartner", "Wrong Dance Partner"),
			LOCTEXT("NamedWrongDancePartnerBlurb", "A foe you turned round strikes its neighbor once, for 80% weapon damage.") });
		R.Add({ TEXT("ThirteenSplinters"), TEXT("GlassStilettos"), Q::Abyssal, B::GlassReef, K::MotherNacre, { { TEXT("splinters"), 13.f, 0.5f } }, LOCTEXT("NamedThirteenSplinters", "Thirteen Splinters"),
			LOCTEXT("NamedThirteenSplintersBlurb", "Stabs from behind leave splinters. The thirteenth bursts them all for 50% weapon damage each.") });
		R.Add({ TEXT("FlockOfTwo"), TEXT("GullFans"), Q::Moonlit, B::StarVault, K::TheDream, { { TEXT("fancircle"), 1.f } }, LOCTEXT("NamedFlockOfTwo", "Flock of Two"),
			LOCTEXT("NamedFlockOfTwoBlurb", "The fans circle a foe once before they come back.") });
		R.Add({ TEXT("KeyToNothing"), TEXT("WindingKey"), Q::Storied, B::Town, K::MayorOfTin, { { TEXT("windfoe"), 5.f, 3.f } }, LOCTEXT("NamedKeyToNothing", "Key to Nothing"),
			LOCTEXT("NamedKeyToNothingBlurb", "The fifth hit winds a small foe up. It walks for you for 3 seconds.") });
		R.Add({ TEXT("SecondChildhood"), TEXT("SpringHammer"), Q::Moonlit, B::FrostedPumps, K::OrphanEngine, { { TEXT("machinecopies"), 0.5f } }, LOCTEXT("NamedSecondChildhood", "Second Childhood"),
			LOCTEXT("NamedSecondChildhoodBlurb", "A machine you hit copies your next blow at half its strength.") });
		R.Add({ TEXT("CutHere"), TEXT("SailShears"), Q::Storied, B::InkArchive, K::OldMeridian, { { TEXT("snapunder"), 0.3f, 0.1f } }, LOCTEXT("NamedCutHere", "Cut Here"),
			LOCTEXT("NamedCutHereBlurb", "The snap fells small foes under 30% health, elites under 10%.") });
		R.Add({ TEXT("Perpetual"), TEXT("CuttingWheel"), Q::Abyssal, B::BoilerDeeps, K::OrphanEngine, { { TEXT("wheelstays"), 12.f } }, LOCTEXT("NamedPerpetual", "Perpetual"),
			LOCTEXT("NamedPerpetualBlurb", "As long as it meets foes the wheel never comes home: up to twelve bounces.") });
		R.Add({ TEXT("DoorOfTheDrownedHouse"), TEXT("TowerPlate"), Q::Storied, B::DrownedHalls, K::Underbloom, { { TEXT("keepharm"), 4.f } }, LOCTEXT("NamedDoorOfTheDrownedHouse", "Door of the Drowned House"),
			LOCTEXT("NamedDoorOfTheDrownedHouseBlurb", "It keeps what it stops. Your held end lets all of it out, 400% weapon damage at most.") });
		R.Add({ TEXT("VainWater"), TEXT("MirrorPlate"), Q::Moonlit, B::GlassReef, K::MotherNacre, { { TEXT("sentsplits"), 2.f } }, LOCTEXT("NamedVainWater", "Vain Water"),
			LOCTEXT("NamedVainWaterBlurb", "A shot sent back splits in two and seeks.") });
		R.Add({ TEXT("NoEntry"), TEXT("HatchDoor"), Q::Abyssal, B::Maw, K::MayorOfTin, { { TEXT("doorstays"), 3.f } }, LOCTEXT("NamedNoEntry", "No Entry"),
			LOCTEXT("NamedNoEntryBlurb", "The door stays where you slipped from for 3 seconds, and nobody passes.") });
		R.Add({ TEXT("TheKindEye"), TEXT("HandLens"), Q::Moonlit, B::GlassReef, K::TheDream, { { TEXT("warnsooner"), 0.25f } }, LOCTEXT("NamedTheKindEye", "The Kind Eye"),
			LOCTEXT("NamedTheKindEyeBlurb", "The marked foe shows its next blow a quarter of a second sooner.") });
		R.Add({ TEXT("FarSighted"), TEXT("Spyglass"), Q::Storied, B::StarVault, K::OldMeridian, { { TEXT("farcrit"), 8.f, 900.f } }, LOCTEXT("NamedFarSighted", "Second Sight of Land"),
			LOCTEXT("NamedFarSightedBlurb", "Every 8 seconds a foe beyond 9 meters is picked out: your next hit on it is critical and does double.") });
		R.Add({ TEXT("EleventhPlanet"), TEXT("StarDisc"), Q::Abyssal, B::StarVault, K::OldMeridian, { { TEXT("moredisc"), 6.f, 6.f } }, LOCTEXT("NamedEleventhPlanet", "Eleventh Planet"),
			LOCTEXT("NamedEleventhPlanetBlurb", "Each skill adds a disc for 6 seconds, up to six in all.") });
		R.Add({ TEXT("WrittenYesterday"), TEXT("Logbook"), Q::Storied, B::InkArchive, K::ChoirmasterEbb, { { TEXT("repeatskill"), 12.f, 0.5f } }, LOCTEXT("NamedWrittenYesterday", "Written Yesterday"),
			LOCTEXT("NamedWrittenYesterdayBlurb", "Every 12 seconds your last skill happens once more for nothing, at half its strength.") });
		R.Add({ TEXT("WeatherToOrder"), TEXT("StormWhistle"), Q::Moonlit, B::FrostedPumps, K::OrphanEngine, { { TEXT("guststays"), 3.f } }, LOCTEXT("NamedWeatherToOrder", "Weather to Order"),
			LOCTEXT("NamedWeatherToOrderBlurb", "The gust stays for 3 seconds and turns all shots.") });
		R.Add({ TEXT("DarkOfMyOwn"), TEXT("SnuffLamp"), Q::Storied, B::InkArchive, K::Lampwright, { { TEXT("slipdark"), 240.f, 3.f } }, LOCTEXT("NamedDarkOfMyOwn", "Dark of My Own"),
			LOCTEXT("NamedDarkOfMyOwnBlurb", "Slipstep leaves darkness for 3 seconds. Foes in it lose you.") });
		R.Add({ TEXT("NobodysPets"), TEXT("JarOfEels"), Q::Abyssal, B::KelpGardens, K::Underbloom, { { TEXT("eels"), 2.f, 0.4f } }, LOCTEXT("NamedNobodysPets", "Nobody's Pets"),
			LOCTEXT("NamedNobodysPetsBlurb", "Two eels live beside you and bite for 40% weapon damage each.") });
		R.Add({ TEXT("OneMoreThanShown"), TEXT("ThrowingBelt"), Q::Moonlit, B::Town, K::MayorOfTin, { { TEXT("afterrow"), 0.65f } }, LOCTEXT("NamedOneMoreThanShown", "One More Than Shown"),
			LOCTEXT("NamedOneMoreThanShownBlurb", "After the last blow of a row one more knife flies for 65% weapon damage.") });
		R.Add({ TEXT("RatsOfGoodFamily"), TEXT("BrassRat"), Q::Storied, B::Maw, K::OrphanEngine, { { TEXT("morerats"), 4.f } }, LOCTEXT("NamedRatsOfGoodFamily", "Rats of Good Family"),
			LOCTEXT("NamedRatsOfGoodFamilyBlurb", "One more rat for each elite felled on this floor, four at most.") });
		R.Add({ TEXT("ReadTwice"), TEXT("ReadingHood"), Q::Moonlit, B::InkArchive, K::ChoirmasterEbb, { { TEXT("twoelements"), 2.f, 6.f } }, LOCTEXT("NamedReadTwice", "Read Twice"),
			LOCTEXT("NamedReadTwiceBlurb", "Two elements on one foe within 2 seconds give 6 gauge.") });
		R.Add({ TEXT("BurningTheStub"), TEXT("WickCap"), Q::Storied, B::InkArchive, K::Lampwright, { { TEXT("healthforgauge"), 0.5f, 0.2f } }, LOCTEXT("NamedBurningTheStub", "Burning the Stub"),
			LOCTEXT("NamedBurningTheStubBlurb", "With an empty gauge your skills cost health, half as much, never the last fifth.") });
		R.Add({ TEXT("CrownedByTheTide"), TEXT("BarnacleHelm"), Q::Storied, B::DrownedHalls, K::MotherNacre, { { TEXT("elitecut"), 0.02f, 0.12f } }, LOCTEXT("NamedCrownedByTheTide", "Crowned by the Tide"),
			LOCTEXT("NamedCrownedByTheTideBlurb", "Each elite you fell gives 2% less harm on this floor, 12% at most.") });
		R.Add({ TEXT("AirForOne"), TEXT("DiversCowl"), Q::Moonlit, B::DrownedHalls, K::ChoirmasterEbb, { { TEXT("firstfree"), 4.f } }, LOCTEXT("NamedAirForOne", "Air for One"),
			LOCTEXT("NamedAirForOneBlurb", "In the first 4 seconds of a room nothing slows you or sticks to you.") });
		R.Add({ TEXT("KettleSaint"), TEXT("BoilerHelm"), Q::Abyssal, B::BoilerDeeps, K::OrphanEngine, { { TEXT("heat"), 5.f, 0.25f, 0.6f } }, LOCTEXT("NamedKettleSaint", "Kettle Saint"),
			LOCTEXT("NamedKettleSaintBlurb", "Harm heats you. Hot, you are 25% faster for 5 seconds and trail steam for 60% weapon damage a second.") });
		R.Add({ TEXT("InsideTheBell"), TEXT("BellCasque"), Q::Abyssal, B::Town, K::ChoirmasterEbb, { { TEXT("ringsfell"), 160.f, 0.6f } }, LOCTEXT("NamedInsideTheBell", "Inside the Bell"),
			LOCTEXT("NamedInsideTheBellBlurb", "Your rings, tolls and waves also strike 1.6 meters around each foe they fell, for 60% weapon damage.") });
		R.Add({ TEXT("NobodySpecial"), TEXT("WickCap"), Q::Moonlit, B::Town, K::MayorOfTin, { { TEXT("overlooked"), 3.f } }, LOCTEXT("NamedNobodySpecial", "Nobody Special"),
			LOCTEXT("NamedNobodySpecialBlurb", "For 3 seconds in a new room foes go for others first.") });
		R.Add({ TEXT("HighView"), TEXT("GullMask"), Q::Storied, B::GlassReef, K::OldMeridian, { { TEXT("seeelites"), 1.f }, { TEXT("firstonelite"), 0.6f } }, LOCTEXT("NamedHighView", "High View"),
			LOCTEXT("NamedHighViewBlurb", "The map shows elites. Your first blow on one does 60% more, held or not.") });
		R.Add({ TEXT("SieveOfThoughts"), TEXT("NetCoif"), Q::Moonlit, B::InkArchive, K::TheDream, { { TEXT("stateback"), 3.f } }, LOCTEXT("NamedSieveOfThoughts", "Sieve of Thoughts"),
			LOCTEXT("NamedSieveOfThoughtsBlurb", "Every third state meant for you goes to the foe instead.") });
		R.Add({ TEXT("AfterYou"), TEXT("UshersShako"), Q::Storied, B::Town, K::MayorOfTin, { { TEXT("firststriker"), 1.f } }, LOCTEXT("NamedAfterYou", "After You"),
			LOCTEXT("NamedAfterYouBlurb", "The first foe that strikes in a room is staggered, and open for 3 seconds.") });
		R.Add({ TEXT("TheQuietBelow"), TEXT("DiversCowl"), Q::Abyssal, B::Maw, K::TheDream, { { TEXT("slowfirst"), 0.6f, 1.f } }, LOCTEXT("NamedTheQuietBelow", "The Quiet Below"),
			LOCTEXT("NamedTheQuietBelowBlurb", "The first warning in a room slows time to 60% for a second.") });
		R.Add({ TEXT("CoatOfRain"), TEXT("OilclothRobe"), Q::Storied, B::FrostedPumps, K::MotherNacre, { { TEXT("rainround"), 300.f } }, LOCTEXT("NamedCoatOfRain", "Coat of Rain"),
			LOCTEXT("NamedCoatOfRainBlurb", "Rain falls around you, 3 meters far. Foes in it are wet, and take 10% more from brine and volt.") });
		R.Add({ TEXT("BorrowedSilence"), TEXT("FeltCoat"), Q::Moonlit, B::InkArchive, K::Underbloom, { { TEXT("quietfall"), 1.f } }, LOCTEXT("NamedBorrowedSilence", "Borrowed Silence"),
			LOCTEXT("NamedBorrowedSilenceBlurb", "Foes felled from behind wake nobody.") });
		R.Add({ TEXT("NeverLanded"), TEXT("GullfeatherCloak"), Q::Abyssal, B::GlassReef, K::TheDream, { { TEXT("slipholds"), 2.f } }, LOCTEXT("NamedNeverLanded", "Never Landed"),
			LOCTEXT("NamedNeverLandedBlurb", "Slipstep holds two.") });
		R.Add({ TEXT("HoleInEveryNet"), TEXT("NetmendersVest"), Q::Moonlit, B::KelpGardens, K::Underbloom, { { TEXT("slipnet"), 1.2f } }, LOCTEXT("NamedHoleInEveryNet", "Hole in Every Net"),
			LOCTEXT("NamedHoleInEveryNetBlurb", "Slipstep through a foe nets it for 1.2 seconds.") });
		R.Add({ TEXT("NineHoursOfAir"), TEXT("DiversJacket"), Q::Storied, B::DrownedHalls, K::ChoirmasterEbb, { { TEXT("calmward"), 9.f, 0.12f } }, LOCTEXT("NamedNineHoursOfAir", "Nine Hours of Air"),
			LOCTEXT("NamedNineHoursOfAirBlurb", "A ward of 12% health, back after 9 seconds without harm.") });
		R.Add({ TEXT("DoorsClosePromptly"), TEXT("UshersCoat"), Q::Moonlit, B::Town, K::MayorOfTin, { { TEXT("doorslow"), 0.4f, 2.f } }, LOCTEXT("NamedDoorsClosePromptly", "Doors Close Promptly"),
			LOCTEXT("NamedDoorsClosePromptlyBlurb", "Foes that follow you through a doorway are 40% slower for 2 seconds.") });
		R.Add({ TEXT("BoilerBaptism"), TEXT("BoilerplateCoat"), Q::Storied, B::BoilerDeeps, K::OrphanEngine, { { TEXT("fifthlost"), 0.2f, 300.f, 1.5f } }, LOCTEXT("NamedBoilerBaptism", "Boiler Baptism"),
			LOCTEXT("NamedBoilerBaptismBlurb", "At each fifth of health you lose, steam bursts out: 150% weapon damage, 3 meters around.") });
		R.Add({ TEXT("TheParish"), TEXT("BellmetalCuirass"), Q::Abyssal, B::Maw, K::ChoirmasterEbb, { { TEXT("sharedharm"), 0.08f, 0.32f } }, LOCTEXT("NamedTheParish", "The Parish"),
			LOCTEXT("NamedTheParishBlurb", "Companion, hound and machines each carry 8% of your harm, 32% at most.") });
		R.Add({ TEXT("OldHarbourWall"), TEXT("BarnacleMantle"), Q::Storied, B::FrostedPumps, K::MotherNacre, { { TEXT("standshots"), 0.6f } }, LOCTEXT("NamedOldHarbourWall", "Old Harbor Wall"),
			LOCTEXT("NamedOldHarbourWallBlurb", "While you stand still shots do 60% less harm.") });
		R.Add({ TEXT("SecondSkinOfTheEel"), TEXT("OilclothRobe"), Q::Abyssal, B::KelpGardens, K::Underbloom, { { TEXT("voltward"), 0.1f, 0.2f } }, LOCTEXT("NamedSecondSkinOfTheEel", "Second Skin of the Eel"),
			LOCTEXT("NamedSecondSkinOfTheEelBlurb", "A tenth of your Volt damage becomes a ward, up to 20% of your health.") });
		R.Add({ TEXT("Moulting"), TEXT("GullfeatherCloak"), Q::Moonlit, B::StarVault, K::MayorOfTin, { { TEXT("slipfeathers"), 3.f, 0.4f } }, LOCTEXT("NamedMoulting", "Molting"),
			LOCTEXT("NamedMoultingBlurb", "Each Slipstep looses three feathers that seek, 40% weapon damage each.") });
		R.Add({ TEXT("CleanHands"), TEXT("WaxedGloves"), Q::Moonlit, B::InkArchive, K::Lampwright, { { TEXT("firstskillfree"), 1.f } }, LOCTEXT("NamedCleanHands", "Clean Hands"),
			LOCTEXT("NamedCleanHandsBlurb", "Your first skill in each room costs nothing.") });
		R.Add({ TEXT("LiveHands"), TEXT("WireMitts"), Q::Storied, B::FrostedPumps, K::OrphanEngine, { { TEXT("everyhit"), 6.f, 0.5f, 3.f }, { TEXT("leap"), 2.f } }, LOCTEXT("NamedLiveHands", "Live Hands"),
			LOCTEXT("NamedLiveHandsBlurb", "Every sixth basic hit jolts and leaps to two more foes for 50% weapon damage.") });
		R.Add({ TEXT("SteadySteady"), TEXT("LinesmansGrips"), Q::Storied, B::GlassReef, K::OldMeridian, { { TEXT("gatherfaster"), 0.4f } }, LOCTEXT("NamedSteadySteady", "Steady, Steady"),
			LOCTEXT("NamedSteadySteadyBlurb", "Held ends gather 40% faster.") });
		R.Add({ TEXT("HeavierThanItLooks"), TEXT("HaulersGauntlets"), Q::Storied, B::BoilerDeeps, K::TheDream, { { TEXT("asweight"), 1.f }, { TEXT("wallharm"), 0.8f } }, LOCTEXT("NamedHeavierThanItLooks", "Heavier Than It Looks"),
			LOCTEXT("NamedHeavierThanItLooksBlurb", "Any weapon also counts as weight. A foe pushed at a wall takes 80% weapon damage.") });
		R.Add({ TEXT("AlreadyGone"), TEXT("FeltGloves"), Q::Moonlit, B::InkArchive, K::MayorOfTin, { { TEXT("picksfilings"), 1.f } }, LOCTEXT("NamedAlreadyGone", "Already Gone"),
			LOCTEXT("NamedAlreadyGoneBlurb", "A foe struck from behind loses filings, once each, and is too busy counting to strike for a second.") });
		R.Add({ TEXT("Sleight"), TEXT("GullfeatherCuffs"), Q::Storied, B::Town, K::MayorOfTin, { { TEXT("changecrit"), 1.f } }, LOCTEXT("NamedSleight", "Sleight"),
			LOCTEXT("NamedSleightBlurb", "The first blow after changing weapons is critical and does half as much again.") });
		R.Add({ TEXT("Applause"), TEXT("BellmetalFists"), Q::Abyssal, B::Maw, K::ChoirmasterEbb, { { TEXT("twoheld"), 4.f, 350.f, 3.f } }, LOCTEXT("NamedApplause", "Applause"),
			LOCTEXT("NamedApplauseBlurb", "Two held ends within 4 seconds: hands clap, 300% weapon damage, 3.5 meters around.") });
		R.Add({ TEXT("WontLetGo"), TEXT("BarnacleGrips"), Q::Moonlit, B::KelpGardens, K::Underbloom, { { TEXT("threestruck"), 3.f, 0.3f, 2.f } }, LOCTEXT("NamedWontLetGo", "Won't Let Go"),
			LOCTEXT("NamedWontLetGoBlurb", "A foe you struck three times is 30% slower for 2 seconds.") });
		R.Add({ TEXT("LastInvitation"), TEXT("UshersGloves"), Q::Abyssal, B::Maw, K::MayorOfTin, { { TEXT("bow"), 0.2f } }, LOCTEXT("NamedLastInvitation", "Last Invitation"),
			LOCTEXT("NamedLastInvitationBlurb", "Large foes under 20% health bow to you. A does the finishing move.") });
		R.Add({ TEXT("HandOfTheFurnace"), TEXT("HaulersGauntlets"), Q::Abyssal, B::BoilerDeeps, K::Lampwright, { { TEXT("blowfire"), 2.f, 0.4f }, { TEXT("firemends"), 0.01f } }, LOCTEXT("NamedHandOfTheFurnace", "Hand of the Furnace"),
			LOCTEXT("NamedHandOfTheFurnaceBlurb", "Your blows leave fire: 40% weapon damage a second. Your own fire mends you by 1% a second.") });
		R.Add({ TEXT("KneeDeep"), TEXT("SiltWaders"), Q::Moonlit, B::DrownedHalls, K::MotherNacre, { { TEXT("inwater"), 0.15f, 0.1f } }, LOCTEXT("NamedKneeDeep", "Knee Deep"),
			LOCTEXT("NamedKneeDeepBlurb", "In water or silt you are 15% faster and do 10% more damage.") });
		R.Add({ TEXT("NotHereEither"), TEXT("FeltSlippers"), Q::Storied, B::InkArchive, K::TheDream, { { TEXT("picture"), 1.5f } }, LOCTEXT("NamedNotHereEither", "Not Here Either"),
			LOCTEXT("NamedNotHereEitherBlurb", "Slipstep leaves a picture of you for 1.5 seconds, and foes strike at it.") });
		R.Add({ TEXT("WalksTheBottom"), TEXT("LeadSoles"), Q::Storied, B::DrownedHalls, K::Underbloom, { { TEXT("unmoved"), 1.f }, { TEXT("fourthstep"), 4.f, 140.f, 0.3f } }, LOCTEXT("NamedWalksTheBottom", "Walks the Bottom"),
			LOCTEXT("NamedWalksTheBottomBlurb", "Nothing moves you. Every fourth step shakes the floor for 30% weapon damage, 1.4 meters around.") });
		R.Add({ TEXT("ThreeStepsOfAir"), TEXT("GullfootBoots"), Q::Abyssal, B::StarVault, K::TheDream, { { TEXT("slipgap"), 600.f }, { TEXT("slipfar"), 0.25f } }, LOCTEXT("NamedThreeStepsOfAir", "Three Steps of Air"),
			LOCTEXT("NamedThreeStepsOfAirBlurb", "Slipstep carries you a quarter further and crosses gaps of up to 6 meters.") });
		R.Add({ TEXT("DryRoad"), TEXT("OilskinOvershoes"), Q::Moonlit, B::FrostedPumps, K::MotherNacre, { { TEXT("drypuddle"), 3.f } }, LOCTEXT("NamedDryRoad", "Dry Road"),
			LOCTEXT("NamedDryRoadBlurb", "Puddles you cross dry up and give 3 gauge each.") });
		R.Add({ TEXT("RightThisWay"), TEXT("UshersShoes"), Q::Moonlit, B::Town, K::MayorOfTin, { { TEXT("slipwith"), 1.f } }, LOCTEXT("NamedRightThisWay", "Right This Way"),
			LOCTEXT("NamedRightThisWayBlurb", "Companion, hound and machines slip with you and strike 10% faster for 2 seconds.") });
		R.Add({ TEXT("Procession"), TEXT("BellmetalGreaves"), Q::Storied, B::Town, K::ChoirmasterEbb, { { TEXT("walktoll"), 2.f, 1.f, 200.f, 0.5f } }, LOCTEXT("NamedProcession", "Procession"),
			LOCTEXT("NamedProcessionBlurb", "Walk for 2 seconds without a stop, and every second tolls for 50% weapon damage, 2 meters around.") });
		R.Add({ TEXT("LeavesAReef"), TEXT("BarnacleBoots"), Q::Abyssal, B::GlassReef, K::MotherNacre, { { TEXT("slipspikes"), 3.f, 0.7f } }, LOCTEXT("NamedLeavesAReef", "Leaves a Reef"),
			LOCTEXT("NamedLeavesAReefBlurb", "Coral grows in the way of your Slipstep for 3 seconds and does 70% weapon damage a second.") });
		R.Add({ TEXT("WalkerOnTheWeb"), TEXT("NetShoes"), Q::Storied, B::KelpGardens, K::TheDream, { { TEXT("webslonger"), 2.f } }, LOCTEXT("NamedWalkerOnTheWeb", "Walker on the Web"),
			LOCTEXT("NamedWalkerOnTheWebBlurb", "Your nets, lines and strings last twice as long.") });
		R.Add({ TEXT("TheLongStepDown"), TEXT("LeadSoles"), Q::Abyssal, B::Maw, K::Underbloom, { { TEXT("slipslam"), 260.f, 1.8f }, { TEXT("slipslower"), 0.3f } }, LOCTEXT("NamedTheLongStepDown", "The Long Step Down"),
			LOCTEXT("NamedTheLongStepDownBlurb", "Slipstep ends in a slam: 180% weapon damage, 2.6 meters around. It is ready 30% later.") });
		R.Add({ TEXT("TrueDown"), TEXT("PlumbPendant"), Q::Storied, B::StarVault, K::OldMeridian, { { TEXT("lonetarget"), 0.25f } }, LOCTEXT("NamedTrueDown", "True Down"),
			LOCTEXT("NamedTrueDownBlurb", "A skill that hits only one foe does 25% more damage.") });
		R.Add({ TEXT("EveryPoundOfIt"), TEXT("PlumbPendant"), Q::Moonlit, B::BoilerDeeps, K::OrphanEngine, { { TEXT("perweight"), 0.012f } }, LOCTEXT("NamedEveryPoundOfIt", "Every Pound of It"),
			LOCTEXT("NamedEveryPoundOfItBlurb", "Each step of weight you wear gives 1.2% damage.") });
		R.Add({ TEXT("SomebodysTears"), TEXT("CordedVial"), Q::Moonlit, B::DrownedHalls, K::Underbloom, { { TEXT("tonicwash"), 300.f } }, LOCTEXT("NamedSomebodysTears", "Somebody's Tears"),
			LOCTEXT("NamedSomebodysTearsBlurb", "A tonic washes all states off you and wets foes within 3 meters.") });
		R.Add({ TEXT("BottledStorm"), TEXT("CordedVial"), Q::Abyssal, B::KelpGardens, K::ChoirmasterEbb, { { TEXT("tonicstorm"), 6.f, 0.8f }, { TEXT("refill"), 3.f } }, LOCTEXT("NamedBottledStorm", "Bottled Storm"),
			LOCTEXT("NamedBottledStormBlurb", "A tonic lets out a storm for 6 seconds, 80% weapon damage a second. Every third elite refills one.") });
		R.Add({ TEXT("TwoPortraits"), TEXT("TideLocket"), Q::Storied, B::Maw, K::TheDream, { { TEXT("rewind"), 0.2f, 4.f } }, LOCTEXT("NamedTwoPortraits", "Two Portraits"),
			LOCTEXT("NamedTwoPortraitsBlurb", "Once a floor, under a fifth of your health, you get back what you had 4 seconds ago.") });
		R.Add({ TEXT("InAndOut"), TEXT("TideLocket"), Q::Moonlit, B::GlassReef, K::MotherNacre, { { TEXT("inout"), 8.f, 0.16f } }, LOCTEXT("NamedInAndOut", "In and Out"),
			LOCTEXT("NamedInAndOutBlurb", "8 seconds of 16% more damage done, 8 seconds of 16% less taken, by turns.") });
		R.Add({ TEXT("OmenBird"), TEXT("GullSkull"), Q::Moonlit, B::StarVault, K::OldMeridian, { { TEXT("ambushcall"), 2.f, 3.f, 0.25f } }, LOCTEXT("NamedOmenBird", "Omen Bird"),
			LOCTEXT("NamedOmenBirdBlurb", "It calls 2 seconds before an ambush. The 3 seconds after are yours: 25% more damage.") });
		R.Add({ TEXT("WhiteGullBlackGull"), TEXT("GullSkull"), Q::Abyssal, B::GlassReef, K::Lampwright, { { TEXT("twogulls"), 2.f, 0.9f } }, LOCTEXT("NamedWhiteGullBlackGull", "White Gull, Black Gull"),
			LOCTEXT("NamedWhiteGullBlackGullBlurb", "One brings motes from afar. The other strikes every 2 seconds for 90% weapon damage.") });
		R.Add({ TEXT("NoonAtMidnight"), TEXT("StarDial"), Q::Storied, B::StarVault, K::OldMeridian, { { TEXT("resetall"), 60.f } }, LOCTEXT("NamedNoonAtMidnight", "Noon at Midnight"),
			LOCTEXT("NamedNoonAtMidnightBlurb", "Once a minute all your cooldowns end.") });
		R.Add({ TEXT("TheHourNobodyCounts"), TEXT("StarDial"), Q::Abyssal, B::InkArchive, K::OldMeridian, { { TEXT("nextroom"), 5.f, 0.3f } }, LOCTEXT("NamedTheHourNobodyCounts", "The Hour Nobody Counts"),
			LOCTEXT("NamedTheHourNobodyCountsBlurb", "Clear a room, and the next begins with 5 seconds of 30% more damage and pace.") });
		R.Add({ TEXT("AndAnotherThing"), TEXT("CogRing"), Q::Storied, B::InkArchive, K::Lampwright, { { TEXT("twoskills"), 1.f } }, LOCTEXT("NamedAndAnotherThing", "And Another Thing"),
			LOCTEXT("NamedAndAnotherThingBlurb", "Two skills in a row on one foe: the second is ready a second sooner.") });
		R.Add({ TEXT("WoundTooFar"), TEXT("CogRing"), Q::Moonlit, B::Town, K::OrphanEngine, { { TEXT("movecool"), 0.12f } }, LOCTEXT("NamedWoundTooFar", "Wound Too Far"),
			LOCTEXT("NamedWoundTooFarBlurb", "Your cooldowns run 12% faster while you move.") });
		R.Add({ TEXT("GreenPromise"), TEXT("KelpBand"), Q::Moonlit, B::KelpGardens, K::Underbloom, { { TEXT("spillmends"), 0.25f } }, LOCTEXT("NamedGreenPromise", "Green Promise"),
			LOCTEXT("NamedGreenPromiseBlurb", "Gauge that would run over mends you instead.") });
		R.Add({ TEXT("TiedToTheMast"), TEXT("HawserRing"), Q::Storied, B::DrownedHalls, K::MotherNacre, { { TEXT("lastblow"), 1.f, 2.f } }, LOCTEXT("NamedTiedToTheMast", "Tied to the Mast"),
			LOCTEXT("NamedTiedToTheMastBlurb", "Once a floor the last blow leaves you 1 health and 2 seconds of safety.") });
		R.Add({ TEXT("BothEnds"), TEXT("HawserRing"), Q::Moonlit, B::FrostedPumps, K::OrphanEngine, { { TEXT("movedmore"), 0.12f, 3.f } }, LOCTEXT("NamedBothEnds", "Both Ends"),
			LOCTEXT("NamedBothEndsBlurb", "Foes you pushed or pulled take 12% more from you for 3 seconds.") });
		R.Add({ TEXT("ThinIce"), TEXT("GlassBand"), Q::Storied, B::FrostedPumps, K::TheDream, { { TEXT("unhurt"), 6.f, 0.22f } }, LOCTEXT("NamedThinIce", "Thin Ice"),
			LOCTEXT("NamedThinIceBlurb", "After 6 seconds without harm you do 22% more damage, until you are hit.") });
		R.Add({ TEXT("BreakMe"), TEXT("GlassBand"), Q::Abyssal, B::GlassReef, K::MotherNacre, { { TEXT("quarterlost"), 0.25f, 300.f, 2.f, 0.06f } }, LOCTEXT("NamedBreakMe", "Break Me"),
			LOCTEXT("NamedBreakMeBlurb", "At each quarter of health lost: 200% weapon damage, 3 meters around, and 6% more damage on this floor, three times.") });
		R.Add({ TEXT("SaltInIt"), TEXT("SaltRing"), Q::Moonlit, B::DrownedHalls, K::ChoirmasterEbb, { { TEXT("secondstate"), 2.f } }, LOCTEXT("NamedSaltInIt", "Salt in It"),
			LOCTEXT("NamedSaltInItBlurb", "A second state on a foe lasts twice as long.") });
		R.Add({ TEXT("SevenSeas"), TEXT("SaltRing"), Q::Storied, B::KelpGardens, K::MotherNacre, { { TEXT("perelement"), 0.05f, 8.f } }, LOCTEXT("NamedSevenSeas", "Seven Seas"),
			LOCTEXT("NamedSevenSeasBlurb", "5% more damage for each element you used in the last 8 seconds.") });
		R.Add({ TEXT("ItLooksBack"), TEXT("EyeRing"), Q::Abyssal, B::Maw, K::TheDream, { { TEXT("aimedslow"), 0.35f, 0.08f } }, LOCTEXT("NamedItLooksBack", "It Looks Back"),
			LOCTEXT("NamedItLooksBackBlurb", "The foe you aim at is 35% slower, all others are 8% faster. Warnings keep their length.") });
		R.Add({ TEXT("OneGoodEye"), TEXT("EyeRing"), Q::Storied, B::StarVault, K::Lampwright, { { TEXT("critover"), 0.4f, 2.f } }, LOCTEXT("NamedOneGoodEye", "One Good Eye"),
			LOCTEXT("NamedOneGoodEyeBlurb", "Critical chance above 40% becomes critical damage, twofold.") });
		GloamVigil::AddNames(R);
		GloamReachGear::AddNames(R);
		return R;
	}();
	return Rows;
}

const TArray<FGloamPairRow>& GloamArmoury::Pairs()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamPairRow> Rows = []()
	{
		TArray<FGloamPairRow> R;
		R.Add({ TEXT("LoneStagger"), TEXT("TrueDown"), TEXT("OneGoodEye"), { { TEXT("lonestagger"), 15.f } }, LOCTEXT("PairLoneStagger", "True Down also staggers lone foes harder.") });
		R.Add({ TEXT("RainShock"), TEXT("CoatOfRain"), TEXT("LiveHands"), { { TEXT("rainshock"), 1.f } }, LOCTEXT("PairRainShock", "The rain carries the shock to every foe in it.") });
		R.Add({ TEXT("FreeTwice"), TEXT("CleanHands"), TEXT("WrittenYesterday"), { { TEXT("freewhole"), 1.f } }, LOCTEXT("PairFreeTwice", "The free skill is repeated at its whole strength.") });
		R.Add({ TEXT("LongPicture"), TEXT("NotHereEither"), TEXT("NobodySpecial"), { { TEXT("picturelonger"), 1.5f } }, LOCTEXT("PairLongPicture", "The picture stays for 3 seconds.") });
		R.Add({ TEXT("StepsAreRings"), TEXT("EightBells"), TEXT("Procession"), { { TEXT("stepsring"), 1.f } }, LOCTEXT("PairStepsAreRings", "The tolls of your steps count as rings.") });
		R.Add({ TEXT("CutsMend"), TEXT("TwoCandlesOneWind"), TEXT("BurningTheStub"), { { TEXT("cutsmend"), 0.005f } }, LOCTEXT("PairCutsMend", "Each cut gives back half a percent of your health.") });
		R.Add({ TEXT("RatsShare"), TEXT("RatsOfGoodFamily"), TEXT("TheParish"), { { TEXT("ratsshare"), 0.08f, 0.32f } }, LOCTEXT("PairRatsShare", "Each rat carries your harm too, 32% in all at most.") });
		R.Add({ TEXT("RopedSoft"), TEXT("TheLongRope"), TEXT("TiedToTheMast"), { { TEXT("ropedsoft"), 0.15f } }, LOCTEXT("PairRopedSoft", "Foes on the line do 15% less harm to you.") });
		R.Add({ TEXT("IceHolds"), TEXT("ThinIce"), TEXT("BreakMe"), { { TEXT("iceholds"), 1.f } }, LOCTEXT("PairIceHolds", "A crack does not end the ice.") });
		R.Add({ TEXT("DarkWater"), TEXT("KneeDeep"), TEXT("TheNinthFathom"), { { TEXT("darkwater"), 1.f } }, LOCTEXT("PairDarkWater", "The dark water counts as water.") });
		GloamReachGear::AddPairs(R);
		return R;
	}();
	return Rows;
}

const TArray<FGloamSetRow>& GloamArmoury::SetRows()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamSetRow> Rows = []()
	{
		TArray<FGloamSetRow> R;
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("NightFerry");
			Row.Name = LOCTEXT("SetNightFerry", "Night Ferry");
			Row.ClassMask = Everybody;
			Row.Pieces = { TEXT("WickCap"), TEXT("FeltCoat"), TEXT("FeltGloves"), TEXT("TideLocket") };
			Row.PieceNames = { LOCTEXT("SetNightFerry0", "Ferry Cap"), LOCTEXT("SetNightFerry1", "Ferry Coat"), LOCTEXT("SetNightFerry2", "Ferry Gloves"), LOCTEXT("SetNightFerry3", "Ferry Token") };
			Row.TwoWork = { { TEXT("unheard"), 0.12f } };
			Row.Four = { { TEXT("backslip"), 1.f } };
			Row.FourText = LOCTEXT("SetNightFerryFour", "A foe felled from behind makes Slipstep ready again.");
			Row.TwoText = LOCTEXT("SetNightFerryTwo", "Foes hear you 12% less far.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("RainOffice");
			Row.Name = LOCTEXT("SetRainOffice", "The Rain Office");
			Row.ClassMask = Everybody;
			Row.Pieces = { TEXT("ReadingHood"), TEXT("OilclothRobe"), TEXT("OilskinOvershoes"), TEXT("SaltRing") };
			Row.PieceNames = { LOCTEXT("SetRainOffice0", "Clerk's Hood"), LOCTEXT("SetRainOffice1", "Clerk's Robe"), LOCTEXT("SetRainOffice2", "Clerk's Overshoes"), LOCTEXT("SetRainOffice3", "Clerk's Seal") };
			Row.Two = { L(S::BrinePower, 0.1f) };
			Row.Four = { { TEXT("stateslonger"), 0.4f } };
			Row.FourText = LOCTEXT("SetRainOfficeFour", "States you lay on foes last 40% longer.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("GullParliament");
			Row.Name = LOCTEXT("SetGullParliament", "Gull Parliament");
			Row.ClassMask = Everybody;
			Row.Pieces = { TEXT("GullMask"), TEXT("GullfeatherCloak"), TEXT("GullfeatherCuffs"), TEXT("GullfootBoots") };
			Row.PieceNames = { LOCTEXT("SetGullParliament0", "Speaker's Mask"), LOCTEXT("SetGullParliament1", "Speaker's Cloak"), LOCTEXT("SetGullParliament2", "Speaker's Cuffs"), LOCTEXT("SetGullParliament3", "Speaker's Boots") };
			Row.Two = { L(S::DodgeRecharge, 0.1f) };
			Row.Four = { { TEXT("twoslips"), 3.f, 6.f, 0.5f } };
			Row.FourText = LOCTEXT("SetGullParliamentFour", "Two Slipsteps within 3 seconds send out six gulls, 50% weapon damage each.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("NetLoft");
			Row.Name = LOCTEXT("SetNetLoft", "The Net Loft");
			Row.ClassMask = Everybody;
			Row.Pieces = { TEXT("NetCoif"), TEXT("NetmendersVest"), TEXT("WireMitts"), TEXT("NetShoes") };
			Row.PieceNames = { LOCTEXT("SetNetLoft0", "Loft Coif"), LOCTEXT("SetNetLoft1", "Loft Vest"), LOCTEXT("SetNetLoft2", "Loft Mitts"), LOCTEXT("SetNetLoft3", "Loft Shoes") };
			Row.TwoWork = { { TEXT("shotless"), 0.08f } };
			Row.Four = { { TEXT("heldties"), 3.f, 0.25f } };
			Row.FourText = LOCTEXT("SetNetLoftFour", "Your held end ties foes in pairs for 3 seconds. One takes a quarter of what the other takes.");
			Row.TwoText = LOCTEXT("SetNetLoftTwo", "Shots do you 8% less harm.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("StokersShift");
			Row.Name = LOCTEXT("SetStokersShift", "Stokers' Shift");
			Row.ClassMask = Everybody;
			Row.Pieces = { TEXT("BoilerHelm"), TEXT("BoilerplateCoat"), TEXT("HaulersGauntlets"), TEXT("LeadSoles") };
			Row.PieceNames = { LOCTEXT("SetStokersShift0", "Stoker's Helm"), LOCTEXT("SetStokersShift1", "Stoker's Coat"), LOCTEXT("SetStokersShift2", "Stoker's Gauntlets"), LOCTEXT("SetStokersShift3", "Stoker's Soles") };
			Row.Two = { L(S::Armour, 10.f) };
			Row.Four = { { TEXT("fifteenth"), 15.f, 260.f, 2.f } };
			Row.FourText = LOCTEXT("SetStokersShiftFour", "Every fifteenth blow, given or taken, lets off steam: 200% weapon damage, 2.6 meters around.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("ParishBells");
			Row.Name = LOCTEXT("SetParishBells", "Parish Bells");
			Row.ClassMask = Everybody;
			Row.Pieces = { TEXT("BellCasque"), TEXT("BellmetalCuirass"), TEXT("BellmetalFists"), TEXT("BellmetalGreaves") };
			Row.PieceNames = { LOCTEXT("SetParishBells0", "Ringer's Casque"), LOCTEXT("SetParishBells1", "Ringer's Cuirass"), LOCTEXT("SetParishBells2", "Ringer's Fists"), LOCTEXT("SetParishBells3", "Ringer's Greaves") };
			Row.Two = { L(S::ForcePower, 0.08f) };
			Row.Four = { { TEXT("tollstagger"), 10.f, 400.f } };
			Row.FourText = LOCTEXT("SetParishBellsFour", "Your tolls and rings also stagger every foe within 4 meters.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("OldReef");
			Row.Name = LOCTEXT("SetOldReef", "Old Reef");
			Row.ClassMask = Everybody;
			Row.Pieces = { TEXT("BarnacleHelm"), TEXT("BarnacleMantle"), TEXT("BarnacleGrips"), TEXT("BarnacleBoots") };
			Row.PieceNames = { LOCTEXT("SetOldReef0", "Reef Helm"), LOCTEXT("SetOldReef1", "Reef Mantle"), LOCTEXT("SetOldReef2", "Reef Grips"), LOCTEXT("SetOldReef3", "Reef Boots") };
			Row.Two = { L(S::Health, 14.f) };
			Row.Four = { { TEXT("crusttwice"), 2.f, 240.f, 1.5f } };
			Row.FourText = LOCTEXT("SetOldReefFour", "Your crust is twice as thick, and bursts when it breaks: 150% weapon damage, 2.4 meters around.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("FrontOfHouse");
			Row.Name = LOCTEXT("SetFrontOfHouse", "Front of House");
			Row.ClassMask = Everybody;
			Row.Pieces = { TEXT("UshersShako"), TEXT("UshersCoat"), TEXT("UshersGloves"), TEXT("UshersShoes") };
			Row.PieceNames = { LOCTEXT("SetFrontOfHouse0", "House Shako"), LOCTEXT("SetFrontOfHouse1", "House Coat"), LOCTEXT("SetFrontOfHouse2", "House Gloves"), LOCTEXT("SetFrontOfHouse3", "House Shoes") };
			Row.Two = { L(S::CritChance, 0.03f) };
			Row.Four = { { TEXT("waitingmore"), 0.18f } };
			Row.FourText = LOCTEXT("SetFrontOfHouseFour", "Foes that see you but do not strike take 18% more from you.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("DiversUnion");
			Row.Name = LOCTEXT("SetDiversUnion", "Divers' Union");
			Row.ClassMask = Everybody;
			Row.Pieces = { TEXT("DiversCowl"), TEXT("DiversJacket"), TEXT("LinesmansGrips"), TEXT("SiltWaders") };
			Row.PieceNames = { LOCTEXT("SetDiversUnion0", "Union Cowl"), LOCTEXT("SetDiversUnion1", "Union Jacket"), LOCTEXT("SetDiversUnion2", "Union Grips"), LOCTEXT("SetDiversUnion3", "Union Waders") };
			Row.Two = { L(S::Health, 14.f) };
			Row.Four = { { TEXT("lowsafe"), 0.333f, 2.f, 45.f } };
			Row.FourText = LOCTEXT("SetDiversUnionFour", "Under a third of your health nothing hurts you for 2 seconds, every 45 seconds at most.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("PaperLanterns");
			Row.Name = LOCTEXT("SetPaperLanterns", "Paper Lanterns");
			Row.ClassMask = Wizard | Wickblade;
			Row.Pieces = { TEXT("SwingLamp"), TEXT("MoonCandle"), TEXT("WickCap"), TEXT("GlassBand") };
			Row.PieceNames = { LOCTEXT("SetPaperLanterns0", "Paper Lamp"), LOCTEXT("SetPaperLanterns1", "Paper Candle"), LOCTEXT("SetPaperLanterns2", "Paper Cap"), LOCTEXT("SetPaperLanterns3", "Paper Band") };
			Row.Two = { L(S::EmberPower, 0.1f) };
			Row.Four = { { TEXT("flamesfollow"), 220.f } };
			Row.FourText = LOCTEXT("SetPaperLanternsFour", "Flames you made drift after you.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("FishMarket");
			Row.Name = LOCTEXT("SetFishMarket", "Fish Market");
			Row.ClassMask = Bellwarden | Harrier;
			Row.Pieces = { TEXT("LongGaff"), TEXT("LinesmansGrips"), TEXT("SiltWaders"), TEXT("GullSkull") };
			Row.PieceNames = { LOCTEXT("SetFishMarket0", "Market Gaff"), LOCTEXT("SetFishMarket1", "Market Grips"), LOCTEXT("SetFishMarket2", "Market Waders"), LOCTEXT("SetFishMarket3", "Market Charm") };
			Row.Two = { L(S::CritDamage, 0.12f) };
			Row.Four = { { TEXT("bowlover"), 0.8f } };
			Row.FourText = LOCTEXT("SetFishMarketFour", "Foes you throw or pull knock down whom they meet, for 80% weapon damage.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("SawPit");
			Row.Name = LOCTEXT("SetSawPit", "The Saw Pit");
			Row.ClassMask = Bellwarden | Wickblade;
			Row.Pieces = { TEXT("RibSaw"), TEXT("WireMitts"), TEXT("NetmendersVest"), TEXT("CogRing") };
			Row.PieceNames = { LOCTEXT("SetSawPit0", "Pit Saw"), LOCTEXT("SetSawPit1", "Pit Mitts"), LOCTEXT("SetSawPit2", "Pit Vest"), LOCTEXT("SetSawPit3", "Pit Ring") };
			Row.Two = { L(S::CastSpeed, 0.04f) };
			Row.Four = { { TEXT("fifthtwice"), 5.f } };
			Row.FourText = LOCTEXT("SetSawPitFour", "Every fifth hit on the same foe strikes twice.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("DrownedObservatory");
			Row.Name = LOCTEXT("SetDrownedObservatory", "The Drowned Observatory");
			Row.ClassMask = Wizard;
			Row.Pieces = { TEXT("SoundingPole"), TEXT("StarDisc"), TEXT("ReadingHood"), TEXT("GullfeatherCloak"), TEXT("StarDial"), TEXT("EyeRing") };
			Row.PieceNames = { LOCTEXT("SetDrownedObservatory0", "Observatory Pole"), LOCTEXT("SetDrownedObservatory1", "Observatory Disc"), LOCTEXT("SetDrownedObservatory2", "Observatory Hood"), LOCTEXT("SetDrownedObservatory3", "Observatory Cloak"), LOCTEXT("SetDrownedObservatory4", "Observatory Dial"), LOCTEXT("SetDrownedObservatory5", "Observatory Ring") };
			Row.Two = { L(S::CooldownCut, 0.04f) };
			Row.Four = { { TEXT("spoutstar"), 1.f, 0.7f } };
			Row.FourText = LOCTEXT("SetDrownedObservatoryFour", "Your spouts leave a small star that falls a second later for 70% weapon damage.");
			Row.Six = { { TEXT("starsspout"), 1.f } };
			Row.SixText = LOCTEXT("SetDrownedObservatorySix", "Lodestar and Little Orrery count as spouts.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("HighTideGuard");
			Row.Name = LOCTEXT("SetHighTideGuard", "High Tide Guard");
			Row.ClassMask = Bellwarden;
			Row.Pieces = { TEXT("RudderBlade"), TEXT("HatchDoor"), TEXT("BellCasque"), TEXT("BellmetalCuirass"), TEXT("BellmetalGreaves"), TEXT("HawserRing") };
			Row.PieceNames = { LOCTEXT("SetHighTideGuard0", "Tide Blade"), LOCTEXT("SetHighTideGuard1", "Tide Door"), LOCTEXT("SetHighTideGuard2", "Tide Casque"), LOCTEXT("SetHighTideGuard3", "Tide Cuirass"), LOCTEXT("SetHighTideGuard4", "Tide Greaves"), LOCTEXT("SetHighTideGuard5", "Tide Ring") };
			Row.Two = { L(S::Armour, 12.f) };
			Row.Four = { { TEXT("stopcircle"), 1.f } };
			Row.FourText = LOCTEXT("SetHighTideGuardFour", "A blow you stop makes your next cut a full circle, half as strong again.");
			Row.Six = { { TEXT("guardwaves"), 0.6f } };
			Row.SixText = LOCTEXT("SetHighTideGuardSix", "Brass Guard sends out waves as long as it holds: 60% weapon damage a second.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("TheLongSeason");
			Row.Name = LOCTEXT("SetTheLongSeason", "The Long Season");
			Row.ClassMask = Harrier;
			Row.Pieces = { TEXT("RibBow"), TEXT("Spyglass"), TEXT("GullMask"), TEXT("NetmendersVest"), TEXT("LinesmansGrips"), TEXT("GullSkull") };
			Row.PieceNames = { LOCTEXT("SetTheLongSeason0", "Season Bow"), LOCTEXT("SetTheLongSeason1", "Season Glass"), LOCTEXT("SetTheLongSeason2", "Season Mask"), LOCTEXT("SetTheLongSeason3", "Season Vest"), LOCTEXT("SetTheLongSeason4", "Season Grips"), LOCTEXT("SetTheLongSeason5", "Season Charm") };
			Row.Two = { L(S::CritChance, 0.03f) };
			Row.Four = { { TEXT("houndpinned"), 2.f } };
			Row.FourText = LOCTEXT("SetTheLongSeasonFour", "Your hound goes for whatever you pinned and does double damage.");
			Row.Six = { { TEXT("pinpasses"), 600.f } };
			Row.SixText = LOCTEXT("SetTheLongSeasonSix", "When a pinned foe falls, the next one within 6 meters is pinned.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("CurtainCall");
			Row.Name = LOCTEXT("SetCurtainCall", "Curtain Call");
			Row.ClassMask = Wickblade;
			Row.Pieces = { TEXT("GullFans"), TEXT("MoonCandle"), TEXT("UshersShako"), TEXT("FeltCoat"), TEXT("UshersShoes"), TEXT("GlassBand") };
			Row.PieceNames = { LOCTEXT("SetCurtainCall0", "Curtain Fans"), LOCTEXT("SetCurtainCall1", "Curtain Light"), LOCTEXT("SetCurtainCall2", "Curtain Shako"), LOCTEXT("SetCurtainCall3", "Curtain Coat"), LOCTEXT("SetCurtainCall4", "Curtain Shoes"), LOCTEXT("SetCurtainCall5", "Curtain Ring") };
			Row.Two = { L(S::CritDamage, 0.12f) };
			Row.Four = { { TEXT("sixthtwice"), 5.f } };
			Row.FourText = LOCTEXT("SetCurtainCallFour", "After five different skills the sixth plays twice.");
			Row.Six = { { TEXT("marksspread"), 300.f } };
			Row.SixText = LOCTEXT("SetCurtainCallSix", "The marks of Last Light spread to every foe within 3 meters.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("TheNightWorks");
			Row.Name = LOCTEXT("SetTheNightWorks", "The Night Works");
			Row.ClassMask = Clockwright;
			Row.Pieces = { TEXT("CuttingWheel"), TEXT("BrassRat"), TEXT("BoilerHelm"), TEXT("UshersCoat"), TEXT("HaulersGauntlets"), TEXT("CogRing") };
			Row.PieceNames = { LOCTEXT("SetTheNightWorks0", "Works Wheel"), LOCTEXT("SetTheNightWorks1", "Works Rat"), LOCTEXT("SetTheNightWorks2", "Works Helm"), LOCTEXT("SetTheNightWorks3", "Works Coat"), LOCTEXT("SetTheNightWorks4", "Works Gauntlets"), LOCTEXT("SetTheNightWorks5", "Works Ring") };
			Row.Two = { L(S::Mana, 12.f) };
			Row.Four = { { TEXT("machinewheel"), 4.f, 0.9f } };
			Row.FourText = LOCTEXT("SetTheNightWorksFour", "A machine that ends its time leaves a wheel that rolls for 4 seconds: 90% weapon damage.");
			Row.Six = { { TEXT("wheelwinds"), 0.25f, 3.f } };
			Row.SixText = LOCTEXT("SetTheNightWorksSix", "The wheel winds up each machine it passes: 25% faster for 3 seconds.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("HeronCourt");
			Row.Name = LOCTEXT("SetHeronCourt", "Heron Court");
			Row.ClassMask = Wizard | Harrier;
			Row.Pieces = { TEXT("HeronLance"), TEXT("StormWhistle"), TEXT("GullMask"), TEXT("OilclothRobe"), TEXT("GullfootBoots"), TEXT("TideLocket") };
			Row.PieceNames = { LOCTEXT("SetHeronCourt0", "Court Lance"), LOCTEXT("SetHeronCourt1", "Court Whistle"), LOCTEXT("SetHeronCourt2", "Court Mask"), LOCTEXT("SetHeronCourt3", "Court Robe"), LOCTEXT("SetHeronCourt4", "Court Boots"), LOCTEXT("SetHeronCourt5", "Court Locket") };
			Row.Two = { L(S::MoveSpeed, 0.04f) };
			Row.Four = { { TEXT("walklunge"), 1000.f, 2.f, 1.f } };
			Row.FourText = LOCTEXT("SetHeronCourtFour", "Every 10 meters you walk the next lunge goes twice as far and does double damage.");
			Row.Six = { { TEXT("lungeslip"), 3.f } };
			Row.SixText = LOCTEXT("SetHeronCourtSix", "A lunge through three foes makes Slipstep ready again.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("BareKnuckleClub");
			Row.Name = LOCTEXT("SetBareKnuckleClub", "Bare Knuckle Club");
			Row.ClassMask = Bellwarden | Clockwright;
			Row.Pieces = { TEXT("BoilerFists"), TEXT("SpringArm"), TEXT("NetCoif"), TEXT("DiversJacket"), TEXT("BellmetalFists"), TEXT("PlumbPendant") };
			Row.PieceNames = { LOCTEXT("SetBareKnuckleClub0", "Club Fists"), LOCTEXT("SetBareKnuckleClub1", "Club Arm"), LOCTEXT("SetBareKnuckleClub2", "Club Coif"), LOCTEXT("SetBareKnuckleClub3", "Club Jacket"), LOCTEXT("SetBareKnuckleClub4", "Club Knuckles"), LOCTEXT("SetBareKnuckleClub5", "Club Medal") };
			Row.Two = { L(S::Health, 12.f) };
			Row.Four = { { TEXT("count"), 20.f, 0.01f, 3.f } };
			Row.FourText = LOCTEXT("SetBareKnuckleClubFour", "Each blow from close by gives 1% damage, 20 at most. 3 seconds without one end it.");
			Row.Six = { { TEXT("countreach"), 20.f, 2.f } };
			Row.SixText = LOCTEXT("SetBareKnuckleClubSix", "At a count of 20 your fists strike at double reach.");
		}
		{
			FGloamSetRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("RainOfSmallThings");
			Row.Name = LOCTEXT("SetRainOfSmallThings", "Rain of Small Things");
			Row.ClassMask = Harrier | Wickblade;
			Row.Pieces = { TEXT("HarpBow"), TEXT("PowderHorn"), TEXT("WickCap"), TEXT("GullfeatherCloak"), TEXT("WaxedGloves"), TEXT("SaltRing") };
			Row.PieceNames = { LOCTEXT("SetRainOfSmallThings0", "Drizzle Bow"), LOCTEXT("SetRainOfSmallThings1", "Drizzle Horn"), LOCTEXT("SetRainOfSmallThings2", "Drizzle Cap"), LOCTEXT("SetRainOfSmallThings3", "Drizzle Cloak"), LOCTEXT("SetRainOfSmallThings4", "Drizzle Gloves"), LOCTEXT("SetRainOfSmallThings5", "Drizzle Ring") };
			Row.Two = { L(S::CastSpeed, 0.04f) };
			Row.Four = { { TEXT("onemore"), 1.f } };
			Row.FourText = LOCTEXT("SetRainOfSmallThingsFour", "Everything you throw or shoot in numbers has one more.");
			Row.Six = { { TEXT("tenthburst"), 10.f, 0.6f, 160.f } };
			Row.SixText = LOCTEXT("SetRainOfSmallThingsSix", "Every tenth such hit bursts: 60% weapon damage, 1.6 meters around.");
		}
		GloamVigil::AddSets(R);
		GloamReachGear::AddSets(R);
		return R;
	}();
	return Rows;
}

const TArray<FGloamMasteryRow>& GloamArmoury::MasteryRows()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamMasteryRow> Rows = []()
	{
		TArray<FGloamMasteryRow> R;
		R.Add({ TEXT("Staves"), 5, 1, { { TEXT("stepback"), 1.f } }, 0.75f, LOCTEXT("MasteryStaves5a", "The step blow also flies backward.") });
		R.Add({ TEXT("Staves"), 5, 2, { { TEXT("stepready"), 0.4f } }, 1.f, LOCTEXT("MasteryStaves5b", "The step blow makes Slipstep ready 0.4 seconds sooner.") });
		R.Add({ TEXT("Staves"), 10, 1, { { TEXT("heldwalk"), 1.f } }, 1.f, LOCTEXT("MasteryStaves10a", "You gather at full walk.") });
		R.Add({ TEXT("Staves"), 10, 2, { { TEXT("heldtwice"), 0.55f } }, 1.f, LOCTEXT("MasteryStaves10b", "The held end goes off twice, at 55%.") });
		R.Add({ TEXT("Staves"), 15, 1, { { TEXT("firstfaster"), 0.3f } }, 0.94f, LOCTEXT("MasteryStaves15a", "The first blow of a row comes 30% sooner.") });
		R.Add({ TEXT("Staves"), 15, 2, { { TEXT("fifththrough"), 5.f } }, 1.f, LOCTEXT("MasteryStaves15b", "Every fifth blow goes through everything.") });
		R.Add({ TEXT("Staves"), 20, 0, { { TEXT("masterlamp"), 6.f, 1.f, 20.f } }, 1.f, LOCTEXT("MasteryStaves20m", "Harbor Light: a full held end leaves a lamp that shoots for 6 seconds. Every 20 seconds.") });
		R.Add({ TEXT("Lamps"), 5, 1, { { TEXT("stepflame"), 1.5f } }, 0.85f, LOCTEXT("MasteryLamps5a", "The step blow leaves a flame.") });
		R.Add({ TEXT("Lamps"), 5, 2, { { TEXT("steppull"), 120.f } }, 1.f, LOCTEXT("MasteryLamps5b", "The step blow pulls foes 1.2 meters.") });
		R.Add({ TEXT("Lamps"), 10, 1, { { TEXT("heldlasts"), 3.f } }, 0.95f, LOCTEXT("MasteryLamps10a", "The held whirl lasts 3 seconds.") });
		R.Add({ TEXT("Lamps"), 10, 2, { { TEXT("heldwider"), 0.25f } }, 0.9f, LOCTEXT("MasteryLamps10b", "The held end is a quarter wider.") });
		R.Add({ TEXT("Lamps"), 15, 1, { { TEXT("firelonger"), 1.f } }, 0.96f, LOCTEXT("MasteryLamps15a", "Your fire lasts a second longer.") });
		R.Add({ TEXT("Lamps"), 15, 2, { { TEXT("thirdring"), 3.f, 200.f } }, 0.9f, LOCTEXT("MasteryLamps15b", "Every third blow is a ring, 2 meters around.") });
		R.Add({ TEXT("Lamps"), 20, 0, { { TEXT("mastermoon"), 5.f, 0.6f, 20.f } }, 1.f, LOCTEXT("MasteryLamps20m", "Lamp and Moon: a second lamp swings against the first for 5 seconds. Every 20 seconds.") });
		R.Add({ TEXT("Chimes"), 5, 1, { { TEXT("stepstun"), 0.5f } }, 0.9f, LOCTEXT("MasteryChimes5a", "The step blow stuns small foes for half a second.") });
		R.Add({ TEXT("Chimes"), 5, 2, { { TEXT("stepgauge"), 6.f } }, 1.f, LOCTEXT("MasteryChimes5b", "The step blow gives 6 gauge.") });
		R.Add({ TEXT("Chimes"), 10, 1, { { TEXT("heldtwice"), 0.55f } }, 1.f, LOCTEXT("MasteryChimes10a", "The held ring goes out twice, at 55%.") });
		R.Add({ TEXT("Chimes"), 10, 2, { { TEXT("heldstagger"), 20.f } }, 1.f, LOCTEXT("MasteryChimes10b", "The held end staggers much harder.") });
		R.Add({ TEXT("Chimes"), 15, 1, { { TEXT("ringsmeet"), 0.5f } }, 0.96f, LOCTEXT("MasteryChimes15a", "Rings that meet add up.") });
		R.Add({ TEXT("Chimes"), 15, 2, { { TEXT("onemoreblow"), 1.f } }, 1.f, LOCTEXT("MasteryChimes15b", "One more note in each row.") });
		R.Add({ TEXT("Chimes"), 20, 0, { { TEXT("masterbell"), 1.5f, 20.f } }, 1.f, LOCTEXT("MasteryChimes20m", "Low Bell: the whole room rings once. Every 20 seconds.") });
		R.Add({ TEXT("Spears"), 5, 1, { { TEXT("stepfurther"), 120.f } }, 1.f, LOCTEXT("MasterySpears5a", "The step blow carries you 1.2 meters further.") });
		R.Add({ TEXT("Spears"), 5, 2, { { TEXT("stepbothways"), 1.f } }, 0.8f, LOCTEXT("MasterySpears5b", "The step blow also strikes behind you.") });
		R.Add({ TEXT("Spears"), 10, 1, { { TEXT("heldwider"), 0.25f } }, 0.92f, LOCTEXT("MasterySpears10a", "The held end is a quarter wider.") });
		R.Add({ TEXT("Spears"), 10, 2, { { TEXT("heldpin"), 0.4f } }, 0.95f, LOCTEXT("MasterySpears10b", "The held end pins for 0.4 seconds.") });
		R.Add({ TEXT("Spears"), 15, 1, { { TEXT("tiplonger"), 40.f } }, 0.97f, LOCTEXT("MasterySpears15a", "The tip that hits harder is 40 cm longer.") });
		R.Add({ TEXT("Spears"), 15, 2, { { TEXT("thirdlunges"), 3.f } }, 1.f, LOCTEXT("MasterySpears15b", "The third jab lunges.") });
		R.Add({ TEXT("Spears"), 20, 0, { { TEXT("masterreach"), 4.f, 150.f, 20.f } }, 1.f, LOCTEXT("MasterySpears20m", "Long Reach: for 4 seconds every blow reaches 1.5 meters further. Every 20 seconds.") });
		R.Add({ TEXT("Mauls"), 5, 1, { { TEXT("stepunstopped"), 1.f } }, 1.f, LOCTEXT("MasteryMauls5a", "Nothing stops you during the step blow.") });
		R.Add({ TEXT("Mauls"), 5, 2, { { TEXT("stepcrack"), 3.f, 0.2f } }, 0.95f, LOCTEXT("MasteryMauls5b", "The step blow cracks the floor: foes on it are 20% slower.") });
		R.Add({ TEXT("Mauls"), 10, 1, { { TEXT("heldfaster"), 0.7f } }, 0.92f, LOCTEXT("MasteryMauls10a", "The held end is full in 70% of the time.") });
		R.Add({ TEXT("Mauls"), 10, 2, { { TEXT("heldround"), 1.f } }, 0.88f, LOCTEXT("MasteryMauls10b", "The held slam is a ring around you.") });
		R.Add({ TEXT("Mauls"), 15, 1, { { TEXT("secondfaster"), 0.2f } }, 0.95f, LOCTEXT("MasteryMauls15a", "The second blow of a row comes 20% sooner.") });
		R.Add({ TEXT("Mauls"), 15, 2, { { TEXT("thirdpushes"), 300.f } }, 1.f, LOCTEXT("MasteryMauls15b", "The third blow of a row pushes 3 meters.") });
		R.Add({ TEXT("Mauls"), 20, 0, { { TEXT("masterbelow"), 1.f, 2.f, 20.f } }, 1.f, LOCTEXT("MasteryMauls20m", "Sunk Bell: a slam comes back from below after a second. Every 20 seconds.") });
		R.Add({ TEXT("Hooks"), 5, 1, { { TEXT("steppulltwo"), 1.f } }, 0.9f, LOCTEXT("MasteryHooks5a", "The step blow pulls two.") });
		R.Add({ TEXT("Hooks"), 5, 2, { { TEXT("stepboth"), 1.f } }, 1.f, LOCTEXT("MasteryHooks5b", "The step blow throws foe and hero opposite ways.") });
		R.Add({ TEXT("Hooks"), 10, 1, { { TEXT("helddrags"), 3.f } }, 0.92f, LOCTEXT("MasteryHooks10a", "The held end drags three.") });
		R.Add({ TEXT("Hooks"), 10, 2, { { TEXT("heldlands"), 0.5f } }, 0.95f, LOCTEXT("MasteryHooks10b", "The foe lands stunned for half a second.") });
		R.Add({ TEXT("Hooks"), 15, 1, { { TEXT("pulllonger"), 100.f } }, 1.f, LOCTEXT("MasteryHooks15a", "Your pull reaches a meter further.") });
		R.Add({ TEXT("Hooks"), 15, 2, { { TEXT("pulledmore"), 0.15f, 3.f } }, 0.95f, LOCTEXT("MasteryHooks15b", "Foes you pulled take 15% more from you for 3 seconds.") });
		R.Add({ TEXT("Hooks"), 20, 0, { { TEXT("mastercatch"), 500.f, 20.f } }, 1.f, LOCTEXT("MasteryHooks20m", "Whole Catch: all small foes within 5 meters come to you. Every 20 seconds.") });
		R.Add({ TEXT("Blades"), 5, 1, { { TEXT("stepcrit"), 1.f } }, 0.7f, LOCTEXT("MasteryBlades5a", "The step blow is always critical.") });
		R.Add({ TEXT("Blades"), 5, 2, { { TEXT("stepbothways"), 1.f } }, 0.8f, LOCTEXT("MasteryBlades5b", "The step blow cuts both ways.") });
		R.Add({ TEXT("Blades"), 10, 1, { { TEXT("heldlonger"), 200.f } }, 0.95f, LOCTEXT("MasteryBlades10a", "The held line is 2 meters longer.") });
		R.Add({ TEXT("Blades"), 10, 2, { { TEXT("heldwound"), 1.f, 3.f } }, 0.85f, LOCTEXT("MasteryBlades10b", "The held end leaves a wound of 100% weapon damage.") });
		R.Add({ TEXT("Blades"), 15, 1, { { TEXT("onemoreblow"), 1.f } }, 1.f, LOCTEXT("MasteryBlades15a", "One more cut in each row.") });
		R.Add({ TEXT("Blades"), 15, 2, { { TEXT("widercuts"), 20.f } }, 0.97f, LOCTEXT("MasteryBlades15b", "Your cuts are 20 degrees wider.") });
		R.Add({ TEXT("Blades"), 20, 0, { { TEXT("masterpage"), 300.f, 20.f } }, 1.f, LOCTEXT("MasteryBlades20m", "Clean Page: the next cut meets every foe within 3 meters. Every 20 seconds.") });
		R.Add({ TEXT("Fists"), 5, 1, { { TEXT("steplifts"), 0.3f } }, 0.95f, LOCTEXT("MasteryFists5a", "The step blow lifts large foes too, for 0.3 seconds.") });
		R.Add({ TEXT("Fists"), 5, 2, { { TEXT("steptwo"), 2.f } }, 0.55f, LOCTEXT("MasteryFists5b", "The step blow is two blows, at 55% each.") });
		R.Add({ TEXT("Fists"), 10, 1, { { TEXT("heldthrows"), 200.f } }, 1.f, LOCTEXT("MasteryFists10a", "The held end throws 2 meters further.") });
		R.Add({ TEXT("Fists"), 10, 2, { { TEXT("heldring"), 220.f } }, 0.75f, LOCTEXT("MasteryFists10b", "The held end ends in a ring, 2.2 meters around.") });
		R.Add({ TEXT("Fists"), 15, 1, { { TEXT("blowssteps"), 60.f } }, 1.f, LOCTEXT("MasteryFists15a", "Each blow takes you 60 cm forward.") });
		R.Add({ TEXT("Fists"), 15, 2, { { TEXT("tenthhit"), 10.f, 2.f } }, 0.93f, LOCTEXT("MasteryFists15b", "Every tenth hit is three times as hard.") });
		R.Add({ TEXT("Fists"), 20, 0, { { TEXT("masterfists"), 4.f, 2.f, 20.f } }, 1.f, LOCTEXT("MasteryFists20m", "No Apology: 4 seconds of double pace without pushing. Every 20 seconds.") });
		R.Add({ TEXT("Bows"), 5, 1, { { TEXT("steptwo"), 2.f } }, 0.55f, LOCTEXT("MasteryBows5a", "The step blow is two arrows, at 55% each.") });
		R.Add({ TEXT("Bows"), 5, 2, { { TEXT("stepslows"), 0.3f, 2.f } }, 0.95f, LOCTEXT("MasteryBows5b", "The step blow slows by 30% for 2 seconds.") });
		R.Add({ TEXT("Bows"), 10, 1, { { TEXT("heldthrough"), 99.f } }, 0.95f, LOCTEXT("MasteryBows10a", "The held shot goes through everything.") });
		R.Add({ TEXT("Bows"), 10, 2, { { TEXT("heldsplits"), 3.f } }, 0.9f, LOCTEXT("MasteryBows10b", "The held shot splits in three at its end.") });
		R.Add({ TEXT("Bows"), 15, 1, { { TEXT("fullwalk"), 1.f } }, 1.f, LOCTEXT("MasteryBows15a", "You walk at full speed while you shoot.") });
		R.Add({ TEXT("Bows"), 15, 2, { { TEXT("sixthcrit"), 6.f } }, 0.95f, LOCTEXT("MasteryBows15b", "Every sixth shot is critical.") });
		R.Add({ TEXT("Bows"), 20, 0, { { TEXT("masterwaits"), 20.f } }, 1.f, LOCTEXT("MasteryBows20m", "Not Yet: the next arrow waits in the air until you shoot again. Every 20 seconds.") });
		R.Add({ TEXT("Guns"), 5, 1, { { TEXT("stepsloads"), 1.f } }, 0.9f, LOCTEXT("MasteryGuns5a", "The step blow loads your gun.") });
		R.Add({ TEXT("Guns"), 5, 2, { { TEXT("stepsmoke"), 1.f } }, 1.f, LOCTEXT("MasteryGuns5b", "Smoke hides you for a second after the step blow.") });
		R.Add({ TEXT("Guns"), 10, 1, { { TEXT("heldtwice"), 0.55f } }, 1.f, LOCTEXT("MasteryGuns10a", "The held shot goes off twice, at 55%.") });
		R.Add({ TEXT("Guns"), 10, 2, { { TEXT("heldrecoil"), 300.f } }, 1.f, LOCTEXT("MasteryGuns10b", "The held shot pushes you 3 meters back, out of reach.") });
		R.Add({ TEXT("Guns"), 15, 1, { { TEXT("moreshots"), 0.2f } }, 1.f, LOCTEXT("MasteryGuns15a", "A fifth more shots before you load.") });
		R.Add({ TEXT("Guns"), 15, 2, { { TEXT("loadsooner"), 0.25f } }, 1.f, LOCTEXT("MasteryGuns15b", "You load a quarter sooner.") });
		R.Add({ TEXT("Guns"), 20, 0, { { TEXT("masterhands"), 3.f, 20.f } }, 1.f, LOCTEXT("MasteryGuns20m", "All Hands: 3 seconds without loading. Every 20 seconds.") });
		R.Add({ TEXT("Knives"), 5, 1, { { TEXT("stepsecond"), 1.f } }, 0.55f, LOCTEXT("MasteryKnives5a", "A second one follows the step blow.") });
		R.Add({ TEXT("Knives"), 5, 2, { { TEXT("stepbehind"), 1.f } }, 1.f, LOCTEXT("MasteryKnives5b", "The step blow ends behind the foe.") });
		R.Add({ TEXT("Knives"), 10, 1, { { TEXT("heldpicture"), 1.f } }, 0.6f, LOCTEXT("MasteryKnives10a", "The held end leaves a picture of you that cuts too.") });
		R.Add({ TEXT("Knives"), 10, 2, { { TEXT("heldfells"), 0.12f } }, 0.95f, LOCTEXT("MasteryKnives10b", "The held end fells small foes under 12% health.") });
		R.Add({ TEXT("Knives"), 15, 1, { { TEXT("fourthsooner"), 3.f } }, 0.92f, LOCTEXT("MasteryKnives15a", "The strong last cut comes as the third.") });
		R.Add({ TEXT("Knives"), 15, 2, { { TEXT("critpace"), 0.15f, 2.f } }, 1.f, LOCTEXT("MasteryKnives15b", "A critical hit gives 15% pace for 2 seconds.") });
		R.Add({ TEXT("Knives"), 20, 0, { { TEXT("masterdoors"), 5.f, 20.f } }, 1.f, LOCTEXT("MasteryKnives20m", "Hundred Doors: your next five cuts each come from another side. Every 20 seconds.") });
		R.Add({ TEXT("Tools"), 5, 1, { { TEXT("stepwinds"), 3.f, 0.25f } }, 1.f, LOCTEXT("MasteryTools5a", "The step blow winds up machines near you.") });
		R.Add({ TEXT("Tools"), 5, 2, { { TEXT("steptakes"), 1.f } }, 1.f, LOCTEXT("MasteryTools5b", "The step blow takes one state off you.") });
		R.Add({ TEXT("Tools"), 10, 1, { { TEXT("heldtwomachines"), 1.f } }, 0.9f, LOCTEXT("MasteryTools10a", "The held end serves two machines.") });
		R.Add({ TEXT("Tools"), 10, 2, { { TEXT("heldwider"), 0.3f } }, 0.9f, LOCTEXT("MasteryTools10b", "The held end is 30% wider.") });
		R.Add({ TEXT("Tools"), 15, 1, { { TEXT("fourthmouse"), 4.f, 0.4f } }, 0.93f, LOCTEXT("MasteryTools15a", "Every fourth blow leaves a clockwork mouse that runs and bursts.") });
		R.Add({ TEXT("Tools"), 15, 2, { { TEXT("statesharm"), 0.15f } }, 1.f, LOCTEXT("MasteryTools15b", "Your states do 15% more harm.") });
		R.Add({ TEXT("Tools"), 20, 0, { { TEXT("masterwork"), 0.6f, 20.f } }, 1.f, LOCTEXT("MasteryTools20m", "Proper Work: all machines copy your next held end at 60%. Every 20 seconds.") });
		return R;
	}();
	return Rows;
}

const TArray<FGloamQuirkRow>& GloamArmoury::Quirks()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamQuirkRow> Rows = []()
	{
		TArray<FGloamQuirkRow> R;
		R.Add({ TEXT("LastWord"), TEXT("rows"), { { TEXT("lastmore"), 0.12f } }, LOCTEXT("QuirkLastWord", "Last Word"), LOCTEXT("QuirkLastWordBlurb", "The last blow of a row does 12% more.") });
		R.Add({ TEXT("FirstWord"), TEXT("any"), { { TEXT("firstmore"), 0.12f } }, LOCTEXT("QuirkFirstWord", "First Word"), LOCTEXT("QuirkFirstWordBlurb", "The first blow of a row does 12% more.") });
		R.Add({ TEXT("LongArm"), TEXT("any"), { { TEXT("reachmore"), 0.08f } }, LOCTEXT("QuirkLongArm", "Long Arm"), LOCTEXT("QuirkLongArmBlurb", "Reaches 8% further.") });
		R.Add({ TEXT("QuickHand"), TEXT("any"), { { TEXT("rowfaster"), 0.07f } }, LOCTEXT("QuirkQuickHand", "Quick Hand"), LOCTEXT("QuirkQuickHandBlurb", "Its rows are 7% faster.") });
		R.Add({ TEXT("HeavyHead"), TEXT("any"), { { TEXT("staggermore"), 0.15f } }, LOCTEXT("QuirkHeavyHead", "Heavy Head"), LOCTEXT("QuirkHeavyHeadBlurb", "Staggers 15% harder.") });
		R.Add({ TEXT("SteadyHand"), TEXT("held"), { { TEXT("heldwalk"), 1.f } }, LOCTEXT("QuirkSteadyHand", "Steady Hand"), LOCTEXT("QuirkSteadyHandBlurb", "You gather at full walk.") });
		R.Add({ TEXT("LongMemory"), TEXT("any"), { { TEXT("stepwaits"), 0.9f } }, LOCTEXT("QuirkLongMemory", "Long Memory"), LOCTEXT("QuirkLongMemoryBlurb", "The step blow waits for you for 0.9 seconds.") });
		R.Add({ TEXT("BrightEdge"), TEXT("any"), { { TEXT("critgauge"), 2.f } }, LOCTEXT("QuirkBrightEdge", "Bright Edge"), LOCTEXT("QuirkBrightEdgeBlurb", "A critical hit gives 2 gauge.") });
		R.Add({ TEXT("ColdShoulder"), TEXT("any"), { { TEXT("critpush"), 150.f } }, LOCTEXT("QuirkColdShoulder", "Cold Shoulder"), LOCTEXT("QuirkColdShoulderBlurb", "A critical hit pushes 1.5 meters.") });
		R.Add({ TEXT("SmallMercy"), TEXT("any"), { { TEXT("fallmends"), 0.005f } }, LOCTEXT("QuirkSmallMercy", "Small Mercy"), LOCTEXT("QuirkSmallMercyBlurb", "A fall mends half a percent of your health.") });
		R.Add({ TEXT("SecondThought"), TEXT("rows"), { { TEXT("thirdrow"), 3.f, 0.6f } }, LOCTEXT("QuirkSecondThought", "Second Thought"), LOCTEXT("QuirkSecondThoughtBlurb", "Every third row its last blow falls again at 60%.") });
		R.Add({ TEXT("WallFriend"), TEXT("any"), { { TEXT("wallmore"), 0.12f, 200.f } }, LOCTEXT("QuirkWallFriend", "Wall Friend"), LOCTEXT("QuirkWallFriendBlurb", "12% more on foes near a wall.") });
		R.Add({ TEXT("DoorOpener"), TEXT("any"), { { TEXT("breaksharder"), 1.f }, { TEXT("objectmore"), 0.08f } }, LOCTEXT("QuirkDoorOpener", "Door Opener"), LOCTEXT("QuirkDoorOpenerBlurb", "Breaks walls and crates one step faster, and does 8% more to foes in armor.") });
		R.Add({ TEXT("OddOneOut"), TEXT("rows"), { { TEXT("secondmore"), 0.18f } }, LOCTEXT("QuirkOddOneOut", "Odd One Out"), LOCTEXT("QuirkOddOneOutBlurb", "The stranger blow does 18% more. Without one, the second blow of a row.") });
		R.Add({ TEXT("LongStates"), TEXT("any"), { { TEXT("stateslonger"), 0.2f } }, LOCTEXT("QuirkLongStates", "Slow to Forget"), LOCTEXT("QuirkLongStatesBlurb", "States last 20% longer.") });
		R.Add({ TEXT("WarmWelcome"), TEXT("any"), { { TEXT("changemore"), 0.15f, 3.f } }, LOCTEXT("QuirkWarmWelcome", "Warm Welcome"), LOCTEXT("QuirkWarmWelcomeBlurb", "For 3 seconds after you change to it, 15% more damage.") });
		R.Add({ TEXT("Spill"), TEXT("held"), { { TEXT("heldfloor"), 2.f, 0.35f } }, LOCTEXT("QuirkSpill", "Spill"), LOCTEXT("QuirkSpillBlurb", "The held end leaves its element on the floor for 2 seconds.") });
		R.Add({ TEXT("Tenth"), TEXT("any"), { { TEXT("tenthmore"), 10.f, 0.75f } }, LOCTEXT("QuirkTenth", "Tenth Man"), LOCTEXT("QuirkTenthBlurb", "Every tenth blow does three quarters more.") });
		return R;
	}();
	return Rows;
}

const TArray<FGloamPearlRow>& GloamArmoury::Pearls()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamPearlRow> Rows = []()
	{
		TArray<FGloamPearlRow> R;
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Salt");
			Row.Name = LOCTEXT("PearlSalt", "Salt Pearl");
			Row.Parts[0] = { {}, { { TEXT("hitstate"), 0.1f, 2.f } }, LOCTEXT("PearlSaltweapon", "One basic hit in ten makes wet."), false, true, false, 1.2f };
			Row.Parts[1] = { {}, { { TEXT("brineless"), 0.04f } }, LOCTEXT("PearlSaltbody", "4% less Brine harm."), true, true, false, 1.2f };
			Row.Parts[2] = { { L(S::BrinePower, 0.04f) }, {}, LOCTEXT("PearlSaltneck", "4% Brine damage."), false, true, false, 1.2f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Coal");
			Row.Name = LOCTEXT("PearlCoal", "Coal Pearl");
			Row.Parts[0] = { {}, { { TEXT("hitstate"), 0.1f, 1.f } }, LOCTEXT("PearlCoalweapon", "One basic hit in ten sets on fire."), false, true, false, 1.2f };
			Row.Parts[1] = { {}, { { TEXT("emberless"), 0.04f } }, LOCTEXT("PearlCoalbody", "4% less Ember harm."), true, true, false, 1.2f };
			Row.Parts[2] = { { L(S::EmberPower, 0.04f) }, {}, LOCTEXT("PearlCoalneck", "4% Ember damage."), false, true, false, 1.2f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Storm");
			Row.Name = LOCTEXT("PearlStorm", "Storm Pearl");
			Row.Parts[0] = { {}, { { TEXT("hitstate"), 0.083f, 3.f } }, LOCTEXT("PearlStormweapon", "One basic hit in twelve jolts."), false, true, false, 1.2f };
			Row.Parts[1] = { {}, { { TEXT("voltless"), 0.04f } }, LOCTEXT("PearlStormbody", "4% less Volt harm."), true, true, false, 1.2f };
			Row.Parts[2] = { { L(S::VoltPower, 0.04f) }, {}, LOCTEXT("PearlStormneck", "4% Volt damage."), false, true, false, 1.2f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Frost");
			Row.Name = LOCTEXT("PearlFrost", "Frost Pearl");
			Row.Parts[0] = { {}, { { TEXT("hitstate"), 0.1f, 4.f } }, LOCTEXT("PearlFrostweapon", "One basic hit in ten chills."), true, true, false, 1.2f };
			Row.Parts[1] = { {}, { { TEXT("warnpace"), 0.02f } }, LOCTEXT("PearlFrostbody", "2% more pace with a warning under you."), true, true, false, 1.2f };
			Row.Parts[2] = { { L(S::CooldownCut, 0.015f) }, {}, LOCTEXT("PearlFrostneck", "Cooldowns 1.5% shorter."), false, true, false, 1.f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Iron");
			Row.Name = LOCTEXT("PearlIron", "Iron Pearl");
			Row.Parts[0] = { {}, { { TEXT("push"), 60.f } }, LOCTEXT("PearlIronweapon", "Pushes 60 cm further."), true, true, false, 1.2f };
			Row.Parts[1] = { { L(S::Armour, 5.f) }, {}, LOCTEXT("PearlIronbody", "5 armor."), true, true, false, 1.2f };
			Row.Parts[2] = { {}, { { TEXT("staggermore"), 0.04f } }, LOCTEXT("PearlIronneck", "Staggers 4% harder."), false, true, false, 0.8f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Moon");
			Row.Name = LOCTEXT("PearlMoon", "Moon Pearl");
			Row.Parts[0] = { { L(S::CritChance, 0.015f) }, {}, LOCTEXT("PearlMoonweapon", "1.5% critical chance."), false, true, false, 0.8f };
			Row.Parts[1] = { { L(S::DodgeRecharge, 0.03f) }, {}, LOCTEXT("PearlMoonbody", "Slipstep comes back 3% sooner."), true, true, false, 0.9f };
			Row.Parts[2] = { { L(S::CritDamage, 0.05f) }, {}, LOCTEXT("PearlMoonneck", "5% critical damage."), false, true, false, 0.8f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Coral");
			Row.Name = LOCTEXT("PearlCoral", "Coral Pearl");
			Row.Parts[0] = { {}, { { TEXT("hitmends"), 0.4f, 3.f } }, LOCTEXT("PearlCoralweapon", "Each hit mends 0.4 health, 3 a second at most."), true, true, true, 1.2f };
			Row.Parts[1] = { { L(S::Health, 8.f) }, {}, LOCTEXT("PearlCoralbody", "8 health."), true, true, false, 1.2f };
			Row.Parts[2] = { { L(S::HealthOnKill, 1.f) }, {}, LOCTEXT("PearlCoralneck", "A fall mends 1 health."), true, true, false, 1.f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Ink");
			Row.Name = LOCTEXT("PearlInk", "Ink Pearl");
			Row.Parts[0] = { {}, { { TEXT("heldmore"), 0.05f } }, LOCTEXT("PearlInkweapon", "Held ends do 5% more."), false, true, false, 0.8f };
			Row.Parts[1] = { {}, { { TEXT("unheard"), 0.04f } }, LOCTEXT("PearlInkbody", "Foes hear you 4% later."), true, true, false, 1.1f };
			Row.Parts[2] = { { L(S::ManaRegen, 0.05f) }, {}, LOCTEXT("PearlInkneck", "Your gauge comes back 5% faster."), false, false, false, 1.f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Amber");
			Row.Name = LOCTEXT("PearlAmber", "Amber Pearl");
			Row.Parts[0] = { {}, { { TEXT("calmmore"), 0.012f, 0.036f } }, LOCTEXT("PearlAmberweapon", "1.2% more for each blow without harm taken, three times at most."), false, true, true, 1.2f };
			Row.Parts[1] = { {}, { { TEXT("tonicmore"), 0.06f } }, LOCTEXT("PearlAmberbody", "Tonics are 6% stronger."), true, true, false, 1.f };
			Row.Parts[2] = { { L(S::Luck, 0.04f) }, {}, LOCTEXT("PearlAmberneck", "4% Luck."), false, false, false, 1.f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Bone");
			Row.Name = LOCTEXT("PearlBone", "Bone Pearl");
			Row.Parts[0] = { {}, { { TEXT("largemore"), 0.05f } }, LOCTEXT("PearlBoneweapon", "5% more on large foes."), false, true, false, 1.2f };
			Row.Parts[1] = { {}, { { TEXT("largeless"), 0.03f } }, LOCTEXT("PearlBonebody", "3% less harm from large foes."), true, true, false, 1.2f };
			Row.Parts[2] = { {}, { { TEXT("xpmore"), 0.02f } }, LOCTEXT("PearlBoneneck", "2% experience."), false, false, false, 1.f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Glass");
			Row.Name = LOCTEXT("PearlGlass", "Glass Pearl");
			Row.Parts[0] = { {}, { { TEXT("reachmore"), 0.03f } }, LOCTEXT("PearlGlassweapon", "Reaches 3% further."), false, true, false, 0.8f };
			Row.Parts[1] = { {}, { { TEXT("shotsmiss"), 0.02f } }, LOCTEXT("PearlGlassbody", "2% of shots miss you."), true, true, false, 0.9f };
			Row.Parts[2] = { { L(S::CastSpeed, 0.015f) }, {}, LOCTEXT("PearlGlassneck", "1.5% cast speed."), false, true, false, 1.f };
		}
		{
			FGloamPearlRow& Row = R.AddDefaulted_GetRef();
			Row.Id = TEXT("Black");
			Row.Name = LOCTEXT("PearlBlack", "Black Pearl");
			Row.Parts[0] = { {}, { { TEXT("lowmore"), 0.06f, 0.4f } }, LOCTEXT("PearlBlackweapon", "6% more under 40% health."), false, true, false, 1.2f };
			Row.Parts[1] = { {}, { { TEXT("roomward"), 0.03f } }, LOCTEXT("PearlBlackbody", "A ward of 3% health in each new room."), true, true, false, 1.2f };
			Row.Parts[2] = { {}, { { TEXT("powermore"), 0.04f } }, LOCTEXT("PearlBlackneck", "Named powers are 4% stronger."), false, true, false, 0.8f };
		}
		return R;
	}();
	return Rows;
}

const TArray<FGloamChordRow>& GloamArmoury::Chords()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamChordRow> Rows = []()
	{
		TArray<FGloamChordRow> R;
		R.Add({ TEXT("WetWire"), TEXT("Salt"), TEXT("Storm"), { { TEXT("wetjolt"), 1.f } }, LOCTEXT("ChordWetWire", "A jolt on a wet foe leaps on once.") });
		R.Add({ TEXT("SteamVeil"), TEXT("Coal"), TEXT("Salt"), { { TEXT("steamhide"), 0.5f, 8.f } }, LOCTEXT("ChordSteamVeil", "Fire on water: steam hides you for half a second, every 8 seconds at most.") });
		R.Add({ TEXT("SlowBurn"), TEXT("Coal"), TEXT("Ink"), { { TEXT("firelonger"), 1.f } }, LOCTEXT("ChordSlowBurn", "Your fire burns a second longer.") });
		R.Add({ TEXT("BrittleShove"), TEXT("Frost"), TEXT("Iron"), { { TEXT("chillpush"), 2.f } }, LOCTEXT("ChordBrittleShove", "Chilled foes are pushed twice as far.") });
		R.Add({ TEXT("Glint"), TEXT("Moon"), TEXT("Glass"), { { TEXT("critsmall"), 0.3f } }, LOCTEXT("ChordGlint", "A critical hit is followed by a small one, 30% as strong.") });
		R.Add({ TEXT("LastPolyp"), TEXT("Coral"), TEXT("Black"), { { TEXT("lowmend"), 0.1f, 0.2f } }, LOCTEXT("ChordLastPolyp", "Once a floor, under a fifth of your health, a tenth comes back.") });
		R.Add({ TEXT("FossilTrade"), TEXT("Amber"), TEXT("Bone"), { { TEXT("elitefilings"), 2.f } }, LOCTEXT("ChordFossilTrade", "Elites drop their filings twice.") });
		R.Add({ TEXT("Bonebreaker"), TEXT("Iron"), TEXT("Bone"), { { TEXT("staggermore"), 0.08f } }, LOCTEXT("ChordBonebreaker", "You stagger 8% harder.") });
		R.Add({ TEXT("ArcLight"), TEXT("Storm"), TEXT("Glass"), { { TEXT("shotsleap"), 1.f, 0.25f } }, LOCTEXT("ChordArcLight", "Your shots leap on once at a quarter of their strength.") });
		R.Add({ TEXT("WinterMoon"), TEXT("Frost"), TEXT("Moon"), { { TEXT("stepchillcrit"), 1.f } }, LOCTEXT("ChordWinterMoon", "The step blow is critical on chilled foes.") });
		R.Add({ TEXT("OutOfTheDark"), TEXT("Ink"), TEXT("Black"), { { TEXT("darkmore"), 0.2f, 4.f } }, LOCTEXT("ChordOutOfTheDark", "The first blow after 4 seconds without one does 20% more.") });
		R.Add({ TEXT("TideTable"), TEXT("Coral"), TEXT("Amber"), { { TEXT("motesfar"), 300.f } }, LOCTEXT("ChordTideTable", "Motes come to you from 3 meters further.") });
		return R;
	}();
	return Rows;
}

const TArray<FGloamEngravingRow>& GloamArmoury::Engravings()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamEngravingRow> Rows = []()
	{
		TArray<FGloamEngravingRow> R;
		R.Add({ TEXT("Stand"), false, B::BoilerDeeps, { { TEXT("gatherless"), 0.06f } }, LOCTEXT("EngravingStand", "Stand"), LOCTEXT("EngravingStandBlurb", "6% less harm while you gather.") });
		R.Add({ TEXT("FirstOneFree"), false, B::Town, { { TEXT("firsthalf"), 0.5f } }, LOCTEXT("EngravingFirstOneFree", "First One Free"), LOCTEXT("EngravingFirstOneFreeBlurb", "The first blow in a room does half its harm.") });
		R.Add({ TEXT("QuickFeet"), false, B::GlassReef, { { TEXT("fallslip"), 0.3f } }, LOCTEXT("EngravingQuickFeet", "Quick Feet"), LOCTEXT("EngravingQuickFeetBlurb", "Slipstep is ready 0.3 seconds sooner after a fall.") });
		R.Add({ TEXT("DryInside"), false, B::DrownedHalls, { { TEXT("statesless"), 0.25f } }, LOCTEXT("EngravingDryInside", "Dry Inside"), LOCTEXT("EngravingDryInsideBlurb", "What ails you holds 25% shorter.") });
		R.Add({ TEXT("LeadTheWay"), false, B::KelpGardens, { { TEXT("companionless"), 0.2f } }, LOCTEXT("EngravingLeadTheWay", "Lead the Way"), LOCTEXT("EngravingLeadTheWayBlurb", "Your companion takes 20% less harm.") });
		R.Add({ TEXT("WetLining"), false, B::BoilerDeeps, { { TEXT("groundless"), 0.3f } }, LOCTEXT("EngravingWetLining", "Wet Lining"), LOCTEXT("EngravingWetLiningBlurb", "Burning ground does 30% less harm.") });
		R.Add({ TEXT("DeepPockets"), false, B::InkArchive, { { TEXT("onemoretonic"), 1.f } }, LOCTEXT("EngravingDeepPockets", "Deep Pockets"), LOCTEXT("EngravingDeepPocketsBlurb", "You carry one more tonic.") });
		R.Add({ TEXT("GoodSoles"), false, B::FrostedPumps, { { TEXT("sure"), 1.f } }, LOCTEXT("EngravingGoodSoles", "Good Soles"), LOCTEXT("EngravingGoodSolesBlurb", "Ice and silt neither slip nor slow you.") });
		R.Add({ TEXT("Ready"), true, B::StarVault, { { TEXT("actsooner"), 0.2f } }, LOCTEXT("EngravingReady", "Ready"), LOCTEXT("EngravingReadyBlurb", "Your off-hand acts 20% sooner.") });
		R.Add({ TEXT("Louder"), true, B::Town, { { TEXT("actmore"), 0.25f, 0.15f } }, LOCTEXT("EngravingLouder", "Louder"), LOCTEXT("EngravingLouderBlurb", "Your off-hand is 25% stronger and acts 15% later.") });
		R.Add({ TEXT("ForTwo"), true, B::KelpGardens, { { TEXT("acttwo"), 1.f } }, LOCTEXT("EngravingForTwo", "For Two"), LOCTEXT("EngravingForTwoBlurb", "Your off-hand also serves your companion.") });
		R.Add({ TEXT("InPassing"), true, B::Maw, { { TEXT("actchange"), 1.f } }, LOCTEXT("EngravingInPassing", "In Passing"), LOCTEXT("EngravingInPassingBlurb", "Your off-hand also acts when you change weapons.") });
		return R;
	}();
	return Rows;
}

const TArray<FGloamFoeHide>& GloamArmoury::Hides()
{
	using namespace GloamArmouryRowsLocal;
	static const TArray<FGloamFoeHide> Rows = []()
	{
		TArray<FGloamFoeHide> R;
		R.Add({ K::BrassUsher, EGloamHide::Hard });
		R.Add({ K::LanternCrab, EGloamHide::Hard });
		R.Add({ K::GlassUrchin, EGloamHide::Hard });
		R.Add({ K::GlassHeron, EGloamHide::Hard });
		R.Add({ K::RustBoar, EGloamHide::Hard });
		R.Add({ K::ShieldBailiff, EGloamHide::Hard });
		R.Add({ K::OldMeridian, EGloamHide::Hard });
		R.Add({ K::MotherNacre, EGloamHide::Hard });
		R.Add({ K::OrphanEngine, EGloamHide::Hard });
		R.Add({ K::Siltling, EGloamHide::Soft });
		R.Add({ K::Swellcap, EGloamHide::Soft });
		R.Add({ K::WickAngler, EGloamHide::Soft });
		R.Add({ K::KelpHound, EGloamHide::Soft });
		R.Add({ K::GutterEel, EGloamHide::Soft });
		R.Add({ K::InkRay, EGloamHide::Soft });
		R.Add({ K::BellJelly, EGloamHide::Soft });
		R.Add({ K::MirrorEelet, EGloamHide::Soft });
		R.Add({ K::Underbloom, EGloamHide::Soft });
		R.Add({ K::ChimeTender, EGloamHide::Wrapped });
		R.Add({ K::CinderMoth, EGloamHide::Wrapped });
		R.Add({ K::DrownedDiver, EGloamHide::Wrapped });
		R.Add({ K::TideCantor, EGloamHide::Wrapped });
		R.Add({ K::StarOwl, EGloamHide::Wrapped });
		R.Add({ K::WickPriest, EGloamHide::Wrapped });
		R.Add({ K::BombRunner, EGloamHide::Wrapped });
		R.Add({ K::Lampwright, EGloamHide::Wrapped });
		R.Add({ K::ChoirmasterEbb, EGloamHide::Wrapped });
		R.Add({ K::TinWarden, EGloamHide::Hard });
		R.Add({ K::Shutterback, EGloamHide::Hard });
		R.Add({ K::MayorOfTin, EGloamHide::Hard });
		R.Add({ K::ClingLamprey, EGloamHide::Soft });
		R.Add({ K::Dreamcalf, EGloamHide::Soft });
		R.Add({ K::TheDream, EGloamHide::Soft });
		R.Add({ K::WaxDancer, EGloamHide::Wrapped });
		R.Add({ K::PearlDigger, EGloamHide::Wrapped });
		R.Add({ K::HookMan, EGloamHide::Hard });
		R.Add({ K::LampThief, EGloamHide::Wrapped });
		R.Add({ K::KilnCaptain, EGloamHide::Hard });
		R.Add({ K::OrchardWidow, EGloamHide::Soft });
		R.Add({ K::FerrymanOfRime, EGloamHide::Wrapped });
		R.Add({ K::MoonBroker, EGloamHide::Hard });
		R.Add({ K::OssuarySaint, EGloamHide::Hard });
		R.Add({ K::WireMother, EGloamHide::Hard });
		R.Add({ K::PageTurner, EGloamHide::Wrapped });
		R.Add({ K::CombRegent, EGloamHide::Soft });
		R.Add({ K::ChainStar, EGloamHide::Hard });
		R.Add({ K::MireBeacon, EGloamHide::Soft });
		R.Add({ K::RibKing, EGloamHide::Hard });
		R.Add({ K::WellSinger, EGloamHide::Wrapped });
		R.Add({ K::ShardHeron, EGloamHide::Hard });
		R.Add({ K::TarAdmiral, EGloamHide::Wrapped });
		R.Add({ K::EclipseTwin, EGloamHide::Hard });
		R.Add({ K::LastAurora, EGloamHide::Soft });
		R.Add({ K::AshGunner, EGloamHide::Hard });
		R.Add({ K::ThornDrone, EGloamHide::Soft });
		R.Add({ K::RimeOarsman, EGloamHide::Wrapped });
		R.Add({ K::GiltDecoy, EGloamHide::Hard });
		R.Add({ K::WireMite, EGloamHide::Hard });
		R.Add({ K::PaperKite, EGloamHide::Wrapped });
		R.Add({ K::BoneLancer, EGloamHide::Hard });
		R.Add({ K::TarLeech, EGloamHide::Soft });
		R.Add({ K::SableMaw, EGloamHide::Soft });
		R.Add({ K::FacetWarden, EGloamHide::Hard });
		R.Add({ K::GaleRook, EGloamHide::Soft });
		R.Add({ K::RootGovernor, EGloamHide::Hard });
		R.Add({ K::CenserBear, EGloamHide::Wrapped });
		R.Add({ K::TideEmpress, EGloamHide::Wrapped });
		R.Add({ K::BellDiver, EGloamHide::Hard });
		R.Add({ K::TangleHart, EGloamHide::Wrapped });
		R.Add({ K::PistonDrake, EGloamHide::Hard });
		R.Add({ K::GlassScorpion, EGloamHide::Hard });
		R.Add({ K::MoonHarvester, EGloamHide::Soft });
		R.Add({ K::BlackQuill, EGloamHide::Wrapped });
		R.Add({ K::WhiteCrucible, EGloamHide::Hard });
		R.Add({ K::SaltMatron, EGloamHide::Hard });
		R.Add({ K::OrchidHydra, EGloamHide::Soft });
		R.Add({ K::SapphireJudge, EGloamHide::Wrapped });
		R.Add({ K::BronzeAbbot, EGloamHide::Hard });
		R.Add({ K::FlourTitan, EGloamHide::Hard });
		R.Add({ K::NightPorter, EGloamHide::Wrapped });
		R.Add({ K::SpoolHound, EGloamHide::Hard });
		R.Add({ K::RoyalDrone, EGloamHide::Soft });
		R.Add({ K::FenOracle, EGloamHide::Soft });
		R.Add({ K::IvoryCarver, EGloamHide::Hard });
		R.Add({ K::KeeperOfDawn, EGloamHide::Hard });
		R.Add({ K::SiltSkater, EGloamHide::Soft });
		R.Add({ K::OpalCrab, EGloamHide::Hard });
		R.Add({ K::RiggingWasp, EGloamHide::Soft });
		R.Add({ K::VineSaw, EGloamHide::Hard });
		R.Add({ K::RimeAcolyte, EGloamHide::Wrapped });
		R.Add({ K::PearlGuard, EGloamHide::Hard });
		R.Add({ K::DepthCharge, EGloamHide::Hard });
		R.Add({ K::Mossback, EGloamHide::Soft });
		R.Add({ K::CoalWorm, EGloamHide::Soft });
		R.Add({ K::StarMoth, EGloamHide::Soft });
		R.Add({ K::InkSnail, EGloamHide::Hard });
		R.Add({ K::ChoirMask, EGloamHide::Wrapped });
		R.Add({ K::BaleenMonarch, EGloamHide::Soft });
		R.Add({ K::VerdigrisLord, EGloamHide::Hard });
		R.Add({ K::SkiffOfMirrors, EGloamHide::Hard });
		R.Add({ K::PottersBull, EGloamHide::Hard });
		R.Add({ K::ScarletSleeper, EGloamHide::Soft });
		R.Add({ K::NorthDuelist, EGloamHide::Hard });
		R.Add({ K::DustCantor, EGloamHide::Wrapped });
		R.Add({ K::MotherTallow, EGloamHide::Wrapped });
		R.Add({ K::HookMarshal, EGloamHide::Hard });
		R.Add({ K::DynamoRay, EGloamHide::Soft });
		R.Add({ K::ReedBaron, EGloamHide::Soft });
		R.Add({ K::NoonJackal, EGloamHide::Hard });
		R.Add({ K::FoamSculptor, EGloamHide::Hard });
		R.Add({ K::BasaltAlbatross, EGloamHide::Hard });
		R.Add({ K::SulfurWyrm, EGloamHide::Soft });
		R.Add({ K::ScrewPine, EGloamHide::Hard });
		R.Add({ K::RubyBehemoth, EGloamHide::Hard });
		R.Add({ K::FoldedAdmiral, EGloamHide::Wrapped });
		R.Add({ K::JarBearer, EGloamHide::Hard });
		R.Add({ K::ReefSmith, EGloamHide::Hard });
		R.Add({ K::IronHarpoon, EGloamHide::Hard });
		R.Add({ K::LaceWeaver, EGloamHide::Wrapped });
		R.Add({ K::SpineColossus, EGloamHide::Hard });
		R.Add({ K::FossilQueen, EGloamHide::Soft });
		R.Add({ K::FossilRam, EGloamHide::Hard });
		R.Add({ K::UmbraOracle, EGloamHide::Wrapped });
		R.Add({ K::CinderIsle, EGloamHide::Hard });
		R.Add({ K::IndigoSpinner, EGloamHide::Soft });
		R.Add({ K::BladeHeron, EGloamHide::Hard });
		R.Add({ K::FloeBreaker, EGloamHide::Hard });
		R.Add({ K::SpiralSinger, EGloamHide::Hard });
		R.Add({ K::SawtoothKing, EGloamHide::Soft });
		R.Add({ K::CageMother, EGloamHide::Hard });
		R.Add({ K::LightningStag, EGloamHide::Hard });
		R.Add({ K::EmeraldMeteor, EGloamHide::Hard });
		R.Add({ K::WorldChain, EGloamHide::Soft });
		R.Add({ K::SootHound, EGloamHide::Soft });
		R.Add({ K::ThornBride, EGloamHide::Wrapped });
		R.Add({ K::OssifiedWhaler, EGloamHide::Hard });
		R.Add({ K::WardenOfGlass, EGloamHide::Hard });
		R.Add({ K::Sailmaker, EGloamHide::Wrapped });
		R.Add({ K::DrownedHeir, EGloamHide::Hard });
		R.Add({ K::BoneNavigator, EGloamHide::Soft });
		R.Add({ K::WestViper, EGloamHide::Soft });
		R.Add({ K::WhiteNarwhal, EGloamHide::Soft });
		R.Add({ K::StarCradle, EGloamHide::Hard });
		R.Add({ K::PetalRonin, EGloamHide::Hard });
		R.Add({ K::SunBelow, EGloamHide::Wrapped });
		R.Add({ K::BonePilot, EGloamHide::Soft });
		R.Add({ K::PennySlug, EGloamHide::Hard });
		R.Add({ K::EchoSailor, EGloamHide::Wrapped });
		R.Add({ K::GlazeTick, EGloamHide::Hard });
		R.Add({ K::DrowseBat, EGloamHide::Wrapped });
		R.Add({ K::CompassSquire, EGloamHide::Hard });
		R.Add({ K::HushMoth, EGloamHide::Wrapped });
		R.Add({ K::WaxDrifter, EGloamHide::Wrapped });
		R.Add({ K::ChainHauler, EGloamHide::Hard });
		R.Add({ K::BatteryFry, EGloamHide::Soft });
		R.Add({ K::LilyHopper, EGloamHide::Soft });
		R.Add({ K::SunScarab, EGloamHide::Hard });
		R.Add({ K::SoapJelly, EGloamHide::Soft });
		R.Add({ K::CliffGull, EGloamHide::Soft });
		R.Add({ K::VentImp, EGloamHide::Wrapped });
		R.Add({ K::SpindleCrab, EGloamHide::Hard });
		R.Add({ K::GarnetBorer, EGloamHide::Soft });
		R.Add({ K::PaperSwift, EGloamHide::Wrapped });
		R.Add({ K::ChainPot, EGloamHide::Hard });
		R.Add({ K::CoralAnvil, EGloamHide::Hard });
		R.Add({ K::NetRunner, EGloamHide::Hard });
		R.Add({ K::SailKite, EGloamHide::Wrapped });
		R.Add({ K::BarbCreeper, EGloamHide::Hard });
		R.Add({ K::ResinWasp, EGloamHide::Soft });
		R.Add({ K::ChalkCrawler, EGloamHide::Hard });
		R.Add({ K::ShadowFry, EGloamHide::Soft });
		R.Add({ K::RaftLouse, EGloamHide::Hard });
		R.Add({ K::DyeLeech, EGloamHide::Soft });
		R.Add({ K::SedgeMantis, EGloamHide::Soft });
		R.Add({ K::IceOtter, EGloamHide::Soft });
		R.Add({ K::TrumpetSnail, EGloamHide::Hard });
		R.Add({ K::RazorFin, EGloamHide::Soft });
		R.Add({ K::OysterKnight, EGloamHide::Hard });
		R.Add({ K::RodKnight, EGloamHide::Hard });
		R.Add({ K::MeteorWisp, EGloamHide::Wrapped });
		R.Add({ K::AnchorKeeper, EGloamHide::Hard });
		R.Add({ K::AshProwler, EGloamHide::Soft });
		R.Add({ K::RotBud, EGloamHide::Soft });
		R.Add({ K::GraveDiver, EGloamHide::Wrapped });
		R.Add({ K::PrismJailer, EGloamHide::Hard });
		R.Add({ K::CordWasp, EGloamHide::Wrapped });
		R.Add({ K::FrostPage, EGloamHide::Wrapped });
		R.Add({ K::BluePilot, EGloamHide::Soft });
		R.Add({ K::RibbonAdder, EGloamHide::Wrapped });
		R.Add({ K::SpearFry, EGloamHide::Hard });
		R.Add({ K::OrbitWisp, EGloamHide::Wrapped });
		R.Add({ K::StoneDueller, EGloamHide::Hard });
		R.Add({ K::AnchorSeraph, EGloamHide::Wrapped });
		return R;
	}();
	return Rows;
}

#undef LOCTEXT_NAMESPACE
