// Tables of Docs/DESIGN.md sections 2, 3 and 5, and every piece of text that belongs to an enum entry.
#include "Rules/GloamReach.h"
#include "GloamRules.h"
#include "Rules/GloamVigilPowers.h"

#include "Rules/GloamArmoury.h"
#include "Rules/GloamArsenal.h"
#include "Rules/GloamAtlas.h"
#include "Rules/GloamErrands.h"
#include "World/GloamCommissions.h"

#define LOCTEXT_NAMESPACE "GloamTables"

namespace GloamTablesLocal
{
	using GloamRulesInner::ECurve;
	using GloamRulesInner::FAffixRow;
	using GloamRulesInner::FPowerRow;

	constexpr uint32 Bit(EGloamSlot Slot) { return GloamRulesInner::SlotBit(Slot); }

	constexpr uint32 Weapon = Bit(EGloamSlot::Weapon);
	constexpr uint32 Offhand = Bit(EGloamSlot::Offhand);
	constexpr uint32 Helmet = Bit(EGloamSlot::Helmet);
	constexpr uint32 Chest = Bit(EGloamSlot::Chest);
	constexpr uint32 Gloves = Bit(EGloamSlot::Gloves);
	constexpr uint32 Boots = Bit(EGloamSlot::Boots);
	constexpr uint32 Amulet = Bit(EGloamSlot::Amulet);
	constexpr uint32 Rings = Bit(EGloamSlot::RingLeft);
	constexpr uint32 Everything = Weapon | Offhand | Helmet | Chest | Gloves | Boots | Amulet | Rings;

	// ------------------------------------------------------------ Spells

	struct FSpellRow
	{
		FGloamSpellInfo Info;
		FGloamSpellNumbers Base;      // rank 1
		float PerRank = 0.f;
	};

	FSpellRow MakeSpell(EGloamSpell Spell, EGloamElement Element, int32 Unlock, float PerRank, const FGloamSpellNumbers& Base,
		const FText& Name, const FText& Blurb, const FText& RankFive, const FText& RankTen)
	{
		FSpellRow Row;
		Row.Info.Spell = Spell;
		Row.Info.Element = Element;
		Row.Info.UnlockLevel = Unlock;
		Row.Info.Name = Name;
		Row.Info.Blurb = Blurb;
		Row.Info.RankFive = RankFive;
		Row.Info.RankTen = RankTen;
		Row.Base = Base;
		Row.PerRank = PerRank;
		return Row;
	}

	FGloamSpellNumbers Numbers(float Damage, float Mana, float Cooldown, float Range, float Radius, float Seconds, int32 Count)
	{
		FGloamSpellNumbers N;
		N.Damage = Damage;
		N.Mana = Mana;
		N.Cooldown = Cooldown;
		N.Range = Range;
		N.Radius = Radius;
		N.Seconds = Seconds;
		N.Count = Count;
		return N;
	}

	const TArray<FSpellRow>& Spells()
	{
		static const TArray<FSpellRow> Rows = []()
		{
			TArray<FSpellRow> R;
			R.SetNum(GloamCount<EGloamSpell>());       // entry 0 stays empty: EGloamSpell::None
			const auto Put = [&R](FSpellRow&& Row) { R[GloamIndex(Row.Info.Spell)] = MoveTemp(Row); };
			const auto PutFor = [&Put](EGloamHeroClass Who, FSpellRow&& Row)
			{
				Row.Info.HeroClass = Who;
				Put(MoveTemp(Row));
			};

			Put(MakeSpell(EGloamSpell::LampDart, EGloamElement::Ember, 1, 0.10f, Numbers(1.f, -4.f, 0.42f, 1400.f, 0.f, 0.f, 1),
				LOCTEXT("LampDart", "Lamp Dart"),
				LOCTEXT("LampDartBlurb", "Flick a splinter of lamplight ahead of you. Every hit gives back a little mana."),
				LOCTEXT("LampDart5", "Passes through one foe."),
				LOCTEXT("LampDart10", "Every fourth dart bursts for full damage.")));
			Put(MakeSpell(EGloamSpell::GlassLance, EGloamElement::Force, 1, 0.12f, Numbers(2.6f, 16.f, 0.9f, 1100.f, 45.f, 0.f, 0),
				LOCTEXT("GlassLance", "Glass Lance"),
				LOCTEXT("GlassLanceBlurb", "A needle of hard light that strikes everything in a straight line at once."),
				LOCTEXT("GlassLance5", "The lance is much wider."),
				LOCTEXT("GlassLance10", "Also jolts everything it strikes.")));
			Put(MakeSpell(EGloamSpell::TidalRing, EGloamElement::Brine, 1, 0.11f, Numbers(1.8f, 22.f, 5.f, 0.f, 420.f, 0.f, 0),
				LOCTEXT("TidalRing", "Tidal Ring"),
				LOCTEXT("TidalRingBlurb", "Cold water rolls outward from your feet, chilling foes and shoving them back."),
				LOCTEXT("TidalRing5", "Reaches further."),
				LOCTEXT("TidalRing10", "A second ring follows at half damage.")));
			Put(MakeSpell(EGloamSpell::VoltTether, EGloamElement::Volt, 1, 0.11f, Numbers(1.6f, 20.f, 2.5f, 900.f, 500.f, 0.f, 5),
				LOCTEXT("VoltTether", "Volt Tether"),
				LOCTEXT("VoltTetherBlurb", "A live cord that leaps from foe to foe, a little weaker each time. Jolted foes take more damage."),
				LOCTEXT("VoltTether5", "Two more jumps."),
				LOCTEXT("VoltTether10", "Its jolt lasts twice as long.")));
			Put(MakeSpell(EGloamSpell::StillPool, EGloamElement::Brine, 1, 0.11f, Numbers(0.55f, 28.f, 10.f, 900.f, 300.f, 6.f, 0),
				LOCTEXT("StillPool", "Still Pool"),
				LOCTEXT("StillPoolBlurb", "Dark water gathers on the floor and wears down whatever stands in it, twice a second."),
				LOCTEXT("StillPool5", "Lasts two seconds longer."),
				LOCTEXT("StillPool10", "A foe that falls inside keeps the pool going for another second.")));
			Put(MakeSpell(EGloamSpell::LensWard, EGloamElement::Force, 1, 0.06f, Numbers(0.30f, 30.f, 16.f, 0.f, 0.f, 8.f, 0),
				LOCTEXT("LensWard", "Lens Ward"),
				LOCTEXT("LensWardBlurb", "A curved pane closes around you and takes harm in your place until it breaks."),
				LOCTEXT("LensWard5", "Enemy shots that strike it fly back."),
				LOCTEXT("LensWard10", "Your spells deal 20% more while it holds.")));
			Put(MakeSpell(EGloamSpell::Lodestar, EGloamElement::Ember, 11, 0.12f, Numbers(6.5f, 45.f, 12.f, 900.f, 320.f, 0.8f, 0),
				LOCTEXT("Lodestar", "Lodestar"),
				LOCTEXT("LodestarBlurb", "Call down one of the old weights. It lands after a moment, and it lands hard."),
				LOCTEXT("Lodestar5", "Leaves the ground burning."),
				LOCTEXT("Lodestar10", "Anything right under it always takes a critical hit.")));
			Put(MakeSpell(EGloamSpell::LittleOrrery, EGloamElement::Force, 14, 0.11f, Numbers(0.9f, 40.f, 18.f, 0.f, 190.f, 12.f, 3),
				LOCTEXT("LittleOrrery", "Little Orrery"),
				LOCTEXT("LittleOrreryBlurb", "Brass bodies circle you and strike whatever they touch."),
				LOCTEXT("LittleOrrery5", "One more body."),
				LOCTEXT("LittleOrrery10", "The bodies fly outward when the spell ends.")));

			// The Bellwarden. Mana is Pressure; below zero it is gained. For Maul Swing and Deep Toll that is per foe hit and per shout.
			// Maul Swing: Range is the reach of the arc, Radius the slam of the third blow, which deals 1.6 times Damage.
			PutFor(EGloamHeroClass::Bellwarden, MakeSpell(EGloamSpell::MaulSwing, EGloamElement::Force, 1, 0.10f, Numbers(1.25f, -6.f, 0.55f, 200.f, 220.f, 0.f, 3),
				LOCTEXT("MaulSwing", "Maul Swing"),
				LOCTEXT("MaulSwingBlurb", "Three heavy blows with a bell clapper; the third one slams the floor. Every foe hit builds Pressure."),
				LOCTEXT("MaulSwing5", "The third blow staggers."),
				LOCTEXT("MaulSwing10", "Every blow also strikes a second time after 0.25 seconds, at 35% damage.")));
			PutFor(EGloamHeroClass::Bellwarden, MakeSpell(EGloamSpell::AnchorToss, EGloamElement::Brine, 1, 0.11f, Numbers(1.8f, 15.f, 5.f, 900.f, 60.f, 0.f, 1),
				LOCTEXT("AnchorToss", "Anchor Toss"),
				LOCTEXT("AnchorTossBlurb", "Hurl a ship's anchor on its chain. Whatever it strikes is dragged back to your feet."),
				LOCTEXT("AnchorToss5", "Also roots what it drags for 1.5 seconds."),
				LOCTEXT("AnchorToss10", "A second anchor flies out behind you.")));
			PutFor(EGloamHeroClass::Bellwarden, MakeSpell(EGloamSpell::BellSlam, EGloamElement::Force, 1, 0.12f, Numbers(2.6f, 25.f, 6.f, 0.f, 340.f, 0.f, 1),
				LOCTEXT("BellSlam", "Bell Slam"),
				LOCTEXT("BellSlamBlurb", "Bring the clapper down. The floor rings, and everything around you is thrown back and staggered."),
				LOCTEXT("BellSlam5", "The radius grows from 3.4 to 4.3 meters."),
				LOCTEXT("BellSlam10", "Rings again after 0.6 seconds at half damage.")));
			// Radius is half the width of the rush. The burst of rank 10 has its own size, 300.
			PutFor(EGloamHeroClass::Bellwarden, MakeSpell(EGloamSpell::BreakerCharge, EGloamElement::Force, 1, 0.11f, Numbers(2.0f, 15.f, 7.f, 900.f, 90.f, 0.45f, 0),
				LOCTEXT("BreakerCharge", "Breaker Charge"),
				LOCTEXT("BreakerChargeBlurb", "Run shoulder first through the crowd, carry it along and leave it reeling where you stop."),
				LOCTEXT("BreakerCharge5", "Leaves no cooldown if it kills."),
				LOCTEXT("BreakerCharge10", "Ends in a burst of 200% weapon damage, 3 meters in radius.")));
			// Damage is what a melee attacker takes for striking the guard.
			PutFor(EGloamHeroClass::Bellwarden, MakeSpell(EGloamSpell::BrassGuard, EGloamElement::Force, 1, 0.11f, Numbers(0.8f, 20.f, 14.f, 0.f, 0.f, 4.f, 0),
				LOCTEXT("BrassGuard", "Brass Guard"),
				LOCTEXT("BrassGuardBlurb", "Set your feet: 60% less damage taken, at a slower walk. Those who strike you hurt themselves."),
				LOCTEXT("BrassGuard5", "Enemy shots fly back."),
				LOCTEXT("BrassGuard10", "Ends with a burst of all the harm it stopped, up to 600% weapon damage.")));
			// Mana is per second, Damage per turn; Seconds is one turn.
			PutFor(EGloamHeroClass::Bellwarden, MakeSpell(EGloamSpell::Riptide, EGloamElement::Brine, 1, 0.11f, Numbers(0.8f, 12.f, 1.f, 0.f, 230.f, 0.25f, 0),
				LOCTEXT("Riptide", "Riptide"),
				LOCTEXT("RiptideBlurb", "Hold to spin with the maul held out. Pressure drains for as long as you keep turning."),
				LOCTEXT("Riptide5", "Pulls foes in."),
				LOCTEXT("Riptide10", "After 3 seconds of spinning the radius grows to 3.3 meters.")));
			PutFor(EGloamHeroClass::Bellwarden, MakeSpell(EGloamSpell::DeepToll, EGloamElement::Volt, 11, 0.11f, Numbers(1.0f, -30.f, 20.f, 0.f, 700.f, 6.f, 0),
				LOCTEXT("DeepToll", "Deep Toll"),
				LOCTEXT("DeepTollBlurb", "A shout with a bell in it. Jolts foes, weakens their blows by 30%, heals you 3% for each, and gives 30 Pressure."),
				LOCTEXT("DeepToll5", "Also makes you 25% faster for 6 seconds."),
				LOCTEXT("DeepToll10", "Foes below 15% health fall at once. Bosses and elites do not.")));
			PutFor(EGloamHeroClass::Bellwarden, MakeSpell(EGloamSpell::FaultLine, EGloamElement::Ember, 14, 0.12f, Numbers(7.0f, 50.f, 16.f, 1200.f, 110.f, 0.f, 1),
				LOCTEXT("FaultLine", "Fault Line"),
				LOCTEXT("FaultLineBlurb", "Split the floor along your aim. The crack runs ahead and bursts, one stretch after another."),
				LOCTEXT("FaultLine5", "The ground burns for 3 seconds."),
				LOCTEXT("FaultLine10", "The crack splits into three.")));

			// The Harrier. Mana is Focus.
			PutFor(EGloamHeroClass::Harrier, MakeSpell(EGloamSpell::BarbShot, EGloamElement::Force, 1, 0.10f, Numbers(1.05f, -3.f, 0.34f, 1500.f, 0.f, 0.f, 1),
				LOCTEXT("BarbShot", "Barb Shot"),
				LOCTEXT("BarbShotBlurb", "A quick barbed bolt from the reel bow. Every hit gives back a little Focus."),
				LOCTEXT("BarbShot5", "Passes through one foe."),
				LOCTEXT("BarbShot10", "Every fifth shot is a critical hit.")));
			PutFor(EGloamHeroClass::Harrier, MakeSpell(EGloamSpell::FanVolley, EGloamElement::Force, 1, 0.11f, Numbers(0.9f, 20.f, 2.f, 1100.f, 0.f, 0.f, 7),
				LOCTEXT("FanVolley", "Fan Volley"),
				LOCTEXT("FanVolleyBlurb", "Loose a wide fan of bolts at once."),
				LOCTEXT("FanVolley5", "Nine bolts instead of seven."),
				LOCTEXT("FanVolley10", "The bolts come back to you, and can strike again on the way.")));
			PutFor(EGloamHeroClass::Harrier, MakeSpell(EGloamSpell::ReelSnare, EGloamElement::Brine, 1, 0.11f, Numbers(1.5f, 15.f, 6.f, 900.f, 180.f, 20.f, 3),
				LOCTEXT("ReelSnare", "Reel Snare"),
				LOCTEXT("ReelSnareBlurb", "Set a snare on the floor. The first foe to step near springs it, and all around are rooted for 2.5 seconds."),
				LOCTEXT("ReelSnare5", "Also chills and weakens."),
				LOCTEXT("ReelSnare10", "First pulls together everything within 4 meters.")));
			// Damage is one bite of the leap; Seconds is how long the hound stays roused. Rank 10: Radius is the howl.
			PutFor(EGloamHeroClass::Harrier, MakeSpell(EGloamSpell::HoundCall, EGloamElement::Force, 1, 0.11f, Numbers(1.4f, 25.f, 10.f, 1200.f, 0.f, 6.f, 1),
				LOCTEXT("HoundCall", "Hound Call"),
				LOCTEXT("HoundCallBlurb", "Send your hound at a foe. It leaps, staggers its prey, then fights half again as fast for 6 seconds."),
				LOCTEXT("HoundCall5", "Its bites scorch."),
				LOCTEXT("HoundCall10", "Begins with a howl: all foes within 6 meters are weakened by 25%.")));
			// No damage until rank 10, when the smoke scorches: Damage is one hit every half second.
			PutFor(EGloamHeroClass::Harrier, MakeSpell(EGloamSpell::SmokeLamp, EGloamElement::Ember, 1, 0.11f, Numbers(0.f, 20.f, 14.f, 0.f, 320.f, 5.f, 0),
				LOCTEXT("SmokeLamp", "Smoke Lamp"),
				LOCTEXT("SmokeLampBlurb", "Break a smoke lamp at your feet. Foes inside lose you and deal 40% less; you move 25% faster in it."),
				LOCTEXT("SmokeLamp5", "Your next hit from inside the smoke deals 100% more damage."),
				LOCTEXT("SmokeLamp10", "Foes inside are scorched.")));
			// Radius is the half width of the line, Seconds how long the foe is pinned, Count the foes that rank 10 chains to.
			PutFor(EGloamHeroClass::Harrier, MakeSpell(EGloamSpell::PinningHarpoon, EGloamElement::Volt, 1, 0.12f, Numbers(3.4f, 25.f, 5.f, 1300.f, 50.f, 2.f, 0),
				LOCTEXT("PinningHarpoon", "Pinning Harpoon"),
				LOCTEXT("PinningHarpoonBlurb", "A heavy harpoon with a live cable. The first foe it finds is pinned to the spot for 2 seconds."),
				LOCTEXT("PinningHarpoon5", "Passes through everything in its line."),
				LOCTEXT("PinningHarpoon10", "A jolt leaps from it to 3 foes nearby.")));
			PutFor(EGloamHeroClass::Harrier, MakeSpell(EGloamSpell::GullFlock, EGloamElement::Force, 11, 0.11f, Numbers(0.7f, 35.f, 18.f, 1000.f, 0.f, 10.f, 6),
				LOCTEXT("GullFlock", "Gull Flock"),
				LOCTEXT("GullFlockBlurb", "Wind up a flock of clockwork gulls. They hunt by themselves until their springs run down."),
				LOCTEXT("GullFlock5", "Eight gulls instead of six."),
				LOCTEXT("GullFlock10", "Each kill adds 1 second.")));
			// Damage is per 0.3 seconds.
			PutFor(EGloamHeroClass::Harrier, MakeSpell(EGloamSpell::BarbRain, EGloamElement::Ember, 14, 0.12f, Numbers(0.9f, 45.f, 16.f, 900.f, 380.f, 4.f, 0),
				LOCTEXT("BarbRain", "Barb Rain"),
				LOCTEXT("BarbRainBlurb", "A sky of burning barbs comes down on one place, again and again."),
				LOCTEXT("BarbRain5", "Also slows."),
				LOCTEXT("BarbRain10", "The rain follows the nearest foe.")));

			// The Wickblade. Mana is Flow. What skills give (8 for each one that differs from the one before, 2 for each hit) is the kit's work.
			// Wick Cut: Count is the length of the combo. Its last cut crosses both knives for 160% weapon damage, 16/7 of Damage.
			PutFor(EGloamHeroClass::Wickblade, MakeSpell(EGloamSpell::WickCut, EGloamElement::Ember, 1, 0.10f, Numbers(0.7f, -2.f, 0.26f, 170.f, 0.f, 0.f, 4),
				LOCTEXT("WickCut", "Wick Cut"),
				LOCTEXT("WickCutBlurb", "Four quick cuts with burning edges; the fourth crosses both knives. Every hit builds Flow."),
				LOCTEXT("WickCut5", "The fourth cut scorches."),
				LOCTEXT("WickCut10", "At 60 Flow or more, cuts reach 0.6 meters further.")));
			PutFor(EGloamHeroClass::Wickblade, MakeSpell(EGloamSpell::FlickerStep, EGloamElement::Force, 1, 0.11f, Numbers(1.6f, 10.f, 4.f, 700.f, 0.f, 0.f, 0),
				LOCTEXT("FlickerStep", "Flicker Step"),
				LOCTEXT("FlickerStepBlurb", "Go out like a flame and come back behind a foe, knife first. Nothing can hurt you on the way."),
				LOCTEXT("FlickerStep5", "Ready again at once if it kills."),
				LOCTEXT("FlickerStep10", "Leaves a double that repeats the strike.")));
			// Damage is per 0.4 seconds. Count is lamps; Seconds is how long one spins in place.
			PutFor(EGloamHeroClass::Wickblade, MakeSpell(EGloamSpell::LampToss, EGloamElement::Ember, 1, 0.11f, Numbers(0.9f, 15.f, 5.f, 900.f, 160.f, 2.f, 1),
				LOCTEXT("LampToss", "Lamp Toss"),
				LOCTEXT("LampTossBlurb", "Throw a stolen lamp. It spins where it lands and burns whatever stands too close."),
				LOCTEXT("LampToss5", "The lamp flies back to you, through any foe in its way."),
				LOCTEXT("LampToss10", "Two lamps.")));
			// Damage is for each knife, Range how far they fly. The leap has its own length, 420.
			PutFor(EGloamHeroClass::Wickblade, MakeSpell(EGloamSpell::HeelTurn, EGloamElement::Force, 1, 0.11f, Numbers(2.2f, 15.f, 6.f, 900.f, 0.f, 0.f, 5),
				LOCTEXT("HeelTurn", "Heel Turn"),
				LOCTEXT("HeelTurnBlurb", "Leap backward and leave a fan of five knives in the air."),
				LOCTEXT("HeelTurn5", "The knives bleed: 20% weapon damage every half second for 3 seconds."),
				LOCTEXT("HeelTurn10", "For 1 second afterward you have 50% more critical chance.")));
			// Does no harm itself. Damage is what the next hit gains: 1.0 is +100%. Radius is the chill of rank 5.
			PutFor(EGloamHeroClass::Wickblade, MakeSpell(EGloamSpell::GutterOut, EGloamElement::Volt, 1, 0.06f, Numbers(1.0f, 20.f, 14.f, 0.f, 0.f, 3.f, 0),
				LOCTEXT("GutterOut", "Gutter Out"),
				LOCTEXT("GutterOutBlurb", "Pinch out your own light. Foes cannot see you, and your next hit is a critical hit for at least 100% more damage."),
				LOCTEXT("GutterOut5", "Foes within 2.5 meters of where you vanish are chilled."),
				LOCTEXT("GutterOut10", "Every kill while unseen adds 1 second.")));
			// Radius is half the width of the hook's path, Count the hooks. The arc of rank 10 deals 1.5 of its own.
			PutFor(EGloamHeroClass::Wickblade, MakeSpell(EGloamSpell::HookAndPull, EGloamElement::Brine, 1, 0.11f, Numbers(1.8f, 15.f, 7.f, 1000.f, 60.f, 0.f, 1),
				LOCTEXT("HookAndPull", "Hook and Pull"),
				LOCTEXT("HookAndPullBlurb", "Throw a hook on a chain. Small foes fly to you; large ones stay put, and you fly to them."),
				LOCTEXT("HookAndPull5", "Also staggers."),
				LOCTEXT("HookAndPull10", "Ends with a sweep of both knives for 150% weapon damage.")));
			// Damage is for each cut, Count the cuts, Range how far one may jump, Seconds how long it all takes.
			PutFor(EGloamHeroClass::Wickblade, MakeSpell(EGloamSpell::ThousandWicks, EGloamElement::Ember, 11, 0.11f, Numbers(0.55f, 40.f, 16.f, 500.f, 0.f, 1.2f, 10),
				LOCTEXT("ThousandWicks", "Thousand Wicks"),
				LOCTEXT("ThousandWicksBlurb", "Ten cuts in little more than a second, from foe to foe. Nothing can hurt you until the last one."),
				LOCTEXT("ThousandWicks5", "Fourteen cuts."),
				LOCTEXT("ThousandWicks10", "The last cut bursts for 200% weapon damage, 2.6 meters around.")));
			// Seconds is the wait, Count the foes that are marked, Radius how far rank 10 spreads the scorch.
			PutFor(EGloamHeroClass::Wickblade, MakeSpell(EGloamSpell::LastLight, EGloamElement::Ember, 14, 0.12f, Numbers(5.0f, 60.f, 18.f, 900.f, 0.f, 4.f, 1),
				LOCTEXT("LastLight", "Last Light"),
				LOCTEXT("LastLightBlurb", "Put a light inside a foe. After a while it bursts, and gives back 30% of all the harm done to it meanwhile."),
				LOCTEXT("LastLight5", "Marks three foes."),
				LOCTEXT("LastLight10", "The burst spreads scorch to everything within 4 meters.")));

			// The Clockwright. Mana is Tension. Where a skill builds machines, Count is how many and Seconds how long they last.
			PutFor(EGloamHeroClass::Clockwright, MakeSpell(EGloamSpell::RivetShot, EGloamElement::Force, 1, 0.10f, Numbers(0.95f, -3.f, 0.36f, 1300.f, 0.f, 0.f, 1),
				LOCTEXT("RivetShot", "Rivet Shot"),
				LOCTEXT("RivetShotBlurb", "A hot rivet from the key. Every hit gives back a little Tension, and your machines favor what you hit."),
				LOCTEXT("RivetShot5", "Rivets stick. The third in one foe bursts them for 100% weapon damage."),
				LOCTEXT("RivetShot10", "Every fourth shot that hits also winds a machine: 30% faster for 3 seconds.")));
			// Damage is for each shot, twice a second. Range is how far it shoots, Radius the last shot of rank 10.
			PutFor(EGloamHeroClass::Clockwright, MakeSpell(EGloamSpell::SpitterTurret, EGloamElement::Force, 1, 0.11f, Numbers(0.5f, 25.f, 5.f, 900.f, 0.f, 20.f, 1),
				LOCTEXT("SpitterTurret", "Spitter Turret"),
				LOCTEXT("SpitterTurretBlurb", "Bolt a small gun to the floor. It shoots twice a second at whatever comes near, for 20 seconds."),
				LOCTEXT("SpitterTurret5", "Two barrels."),
				LOCTEXT("SpitterTurret10", "Its last shot bursts for 200% weapon damage, 2.4 meters around.")));
			// Damage is for each mouse, Radius its burst, Range how far it looks for prey.
			PutFor(EGloamHeroClass::Clockwright, MakeSpell(EGloamSpell::ClockworkMice, EGloamElement::Ember, 1, 0.11f, Numbers(1.7f, 20.f, 6.f, 1200.f, 160.f, 8.f, 3),
				LOCTEXT("ClockworkMice", "Clockwork Mice"),
				LOCTEXT("ClockworkMiceBlurb", "Three wind-up mice run at the nearest foes and burst."),
				LOCTEXT("ClockworkMice5", "Five mice."),
				LOCTEXT("ClockworkMice10", "They leave embers for 3 seconds where they burst.")));
			// Damage is per 0.8 seconds. Range is how far apart two posts may stand, Radius half the width of the arc between them.
			PutFor(EGloamHeroClass::Clockwright, MakeSpell(EGloamSpell::CoilPost, EGloamElement::Volt, 1, 0.11f, Numbers(0.8f, 25.f, 8.f, 800.f, 60.f, 15.f, 1),
				LOCTEXT("CoilPost", "Coil Post"),
				LOCTEXT("CoilPostBlurb", "Set up a humming post. An arc joins it to every other post within 8 meters and strikes all between them. A post that stands alone sends a weaker arc to your nearest machine, or to you. Posts stand longer at higher ranks."),
				LOCTEXT("CoilPost5", "The arcs also slow."),
				LOCTEXT("CoilPost10", "Three posts close a triangle that hurts everything inside.")));
			// No damage until rank 10: Damage and Radius are the burst of each machine at the end.
			PutFor(EGloamHeroClass::Clockwright, MakeSpell(EGloamSpell::Overwind, EGloamElement::Force, 1, 0.05f, Numbers(0.f, 30.f, 16.f, 0.f, 0.f, 6.f, 0),
				LOCTEXT("Overwind", "Overwind"),
				LOCTEXT("OverwindBlurb", "Turn everything a little too far. Your machines work 60% faster and you cast 25% faster. Higher ranks last longer."),
				LOCTEXT("Overwind5", "Also mends all machines."),
				LOCTEXT("Overwind10", "At the end every machine gives off a burst of 120% weapon damage.")));
			// Damage is for each blow. Radius is the stomp of rank 5.
			PutFor(EGloamHeroClass::Clockwright, MakeSpell(EGloamSpell::WalkingEngine, EGloamElement::Force, 1, 0.11f, Numbers(1.6f, 40.f, 20.f, 0.f, 0.f, 25.f, 1),
				LOCTEXT("WalkingEngine", "Walking Engine"),
				LOCTEXT("WalkingEngineBlurb", "A boiler on legs, as high as your waist. It follows you and fights for 25 seconds, and has 80% of your health."),
				LOCTEXT("WalkingEngine5", "Also stomps, 2.2 meters around."),
				LOCTEXT("WalkingEngine10", "Stays until it falls.")));
			// Damage is per 0.5 seconds. The slam of rank 10 deals 3.0 of its own.
			PutFor(EGloamHeroClass::Clockwright, MakeSpell(EGloamSpell::MagnetCrank, EGloamElement::Brine, 11, 0.11f, Numbers(1.2f, 30.f, 12.f, 900.f, 450.f, 2.5f, 0),
				LOCTEXT("MagnetCrank", "Magnet Crank"),
				LOCTEXT("MagnetCrankBlurb", "Crank up a great magnet. Everything with a nail in it slides to one point and suffers there."),
				LOCTEXT("MagnetCrank5", "Also pulls loose items to you."),
				LOCTEXT("MagnetCrank10", "Ends with a slam of 300% weapon damage.")));
			// Damage is for each pass of a planet, Radius the outermost ring, Count the planets.
			PutFor(EGloamHeroClass::Clockwright, MakeSpell(EGloamSpell::GreatOrrery, EGloamElement::Volt, 14, 0.11f, Numbers(0.9f, 60.f, 20.f, 0.f, 520.f, 8.f, 3),
				LOCTEXT("GreatOrrery", "Great Orrery"),
				LOCTEXT("GreatOrreryBlurb", "The machine you were hired to mend, or a small part of it. Brass planets swing around you in three rings."),
				LOCTEXT("GreatOrrery5", "Five planets."),
				LOCTEXT("GreatOrrery10", "At the end the planets fall: four bursts of 250% weapon damage.")));
#include "Rules/GloamVigilSpells.inl"
			for (const GloamReach::FTechnique& T : GloamReach::Techniques())
			{
				const int32 Slot = GloamReach::Seat(T.Spell);
				const int32 Unlock = Slot == 7 ? 14 : Slot == 6 ? 11 : 1;
				PutFor(T.Hero, MakeSpell(T.Spell,T.Element,Unlock,Slot == 0 ? .10f : Slot == 7 ? .12f : .11f,T.Base,
					FText::FromString(T.Name), FText::FromString(T.Blurb), FText::FromString(T.Five), FText::FromString(T.Ten)));
			}
			return R;
		}();
		return Rows;
	}

	const FSpellRow& SpellRow(EGloamSpell Which)
	{
		const TArray<FSpellRow>& Rows = Spells();
		return Rows[Rows.IsValidIndex(GloamIndex(Which)) ? GloamIndex(Which) : 0];
	}

	// ------------------------------------------------------------ Foes

	constexpr FGloamBiomeMask BiomeBit(EGloamBiome Biome) { return FGloamBiomeMask::Bit(Biome); }

	FGloamFoeInfo MakeFoe(EGloamFoeKind Kind, const FText& Name, float Health, float Damage, float Xp, float Speed, float Radius,
		float HalfHeight, float Weight, float Cost, int32 MinFloor, bool bBoss = false)
	{
		FGloamFoeInfo Row;
		Row.Kind = Kind;
		Row.Name = Name;
		Row.Health = Health;
		Row.Damage = Damage;
		Row.Xp = Xp;
		Row.Speed = Speed;
		Row.CapsuleRadius = Radius;
		Row.CapsuleHalfHeight = HalfHeight;
		Row.SpawnWeight = Weight;
		Row.PackCost = Cost;
		Row.MinFloor = MinFloor;
		Row.bBoss = bBoss;
		return Row;
	}

	const TArray<FGloamFoeInfo>& Foes()
	{
		static const TArray<FGloamFoeInfo> Rows = []()
		{
			TArray<FGloamFoeInfo> R;
			R.SetNum(GloamCount<EGloamFoeKind>());
			const auto Put = [&R](FGloamFoeInfo&& Row) { R[GloamIndex(Row.Kind)] = MoveTemp(Row); };
			const auto PutIn = [&Put](FGloamFoeInfo&& Row, FGloamBiomeMask Biomes, bool bAnimal)
			{
				Row.BiomeMask = GloamAtlas::Extend(Biomes);
				Row.bAnimal = bAnimal;
				Put(MoveTemp(Row));
			};
			constexpr FGloamBiomeMask Halls = BiomeBit(EGloamBiome::DrownedHalls);
			constexpr FGloamBiomeMask Kelp = BiomeBit(EGloamBiome::KelpGardens);
			constexpr FGloamBiomeMask Boiler = BiomeBit(EGloamBiome::BoilerDeeps);
			constexpr FGloamBiomeMask Reef = BiomeBit(EGloamBiome::GlassReef);
			constexpr FGloamBiomeMask Star = BiomeBit(EGloamBiome::StarVault);
			constexpr FGloamBiomeMask Ink = BiomeBit(EGloamBiome::InkArchive);
			constexpr FGloamBiomeMask Frost = BiomeBit(EGloamBiome::FrostedPumps);
			constexpr FGloamBiomeMask Town = BiomeBit(EGloamBiome::Town);
			constexpr FGloamBiomeMask Maw = BiomeBit(EGloamBiome::Maw);
			constexpr FGloamBiomeMask Salt = BiomeBit(EGloamBiome::Salt);
			constexpr FGloamBiomeMask Root = BiomeBit(EGloamBiome::Rootwell);
			constexpr FGloamBiomeMask Anywhere = FGloamBiomeMask::Full();
			//                                                                        health  hit  xp   speed  rad   half   weight cost  from
			Put(MakeFoe(EGloamFoeKind::Siltling, LOCTEXT("Siltling", "Siltling"),           22.f,  6.f, 3.f, 380.f, 30.f, 34.f, 3.0f, 0.5f, 1));
			Put(MakeFoe(EGloamFoeKind::BrassUsher, LOCTEXT("BrassUsher", "Brass Usher"),    70.f, 14.f, 8.f, 230.f, 40.f, 95.f, 2.0f, 1.5f, 1));
			Put(MakeFoe(EGloamFoeKind::WickAngler, LOCTEXT("WickAngler", "Wick Angler"),    34.f,  9.f, 7.f, 260.f, 40.f, 60.f, 1.6f, 1.0f, 2));
			Put(MakeFoe(EGloamFoeKind::Swellcap, LOCTEXT("Swellcap", "Swellcap"),           30.f, 20.f, 5.f, 330.f, 42.f, 56.f, 1.2f, 0.8f, 3));
			Put(MakeFoe(EGloamFoeKind::ChimeTender, LOCTEXT("ChimeTender", "Chime Tender"), 48.f, 5.f, 10.f, 240.f, 36.f, 85.f, 0.7f, 1.5f, 4));
			Put(MakeFoe(EGloamFoeKind::GlassHeron, LOCTEXT("GlassHeron", "Glass Heron"),    44.f, 18.f, 10.f, 270.f, 36.f, 105.f, 1.0f, 1.5f, 6));
			Put(MakeFoe(EGloamFoeKind::OldMeridian, LOCTEXT("OldMeridian", "Old Meridian"), 1600.f, 22.f, 90.f, 200.f, 120.f, 200.f, 0.f, 1.f, 5, true));
			Put(MakeFoe(EGloamFoeKind::Underbloom, LOCTEXT("Underbloom", "The Underbloom"), 1800.f, 20.f, 90.f, 0.f, 170.f, 200.f, 0.f, 1.f, 5, true));

			// Version two. Animals first, then people, then bosses. The last value is where a kind lives.
			PutIn(MakeFoe(EGloamFoeKind::KelpHound, LOCTEXT("KelpHound", "Kelp Hound"), 40.f, 11.f, 6.f, 430.f, 40.f, 48.f, 1.8f, 1.0f, 2), Halls | Kelp | Frost | Town | Salt, true);
			PutIn(MakeFoe(EGloamFoeKind::LanternCrab, LOCTEXT("LanternCrab", "Lantern Crab"), 95.f, 15.f, 9.f, 200.f, 60.f, 45.f, 1.2f, 1.6f, 3), Halls | Reef | Frost | Maw | Salt, true);
			PutIn(MakeFoe(EGloamFoeKind::GutterEel, LOCTEXT("GutterEel", "Gutter Eel"), 46.f, 14.f, 9.f, 340.f, 34.f, 30.f, 1.3f, 1.2f, 6), Kelp | Boiler | Maw | Root, true);
			PutIn(MakeFoe(EGloamFoeKind::CinderMoth, LOCTEXT("CinderMoth", "Cinder Moth"), 14.f, 7.f, 3.f, 420.f, 26.f, 40.f, 1.4f, 0.4f, 7), Boiler | Star | Ink | Town | Root, true);
			PutIn(MakeFoe(EGloamFoeKind::GlassUrchin, LOCTEXT("GlassUrchin", "Glass Urchin"), 60.f, 13.f, 8.f, 0.f, 50.f, 45.f, 0.9f, 1.0f, 8), Reef | Kelp | Frost | Maw | Salt, true);
			PutIn(MakeFoe(EGloamFoeKind::InkRay, LOCTEXT("InkRay", "Ink Ray"), 52.f, 12.f, 9.f, 300.f, 56.f, 60.f, 1.3f, 1.3f, 11), Reef | Star | Ink | Maw, true);
			PutIn(MakeFoe(EGloamFoeKind::DrownedDiver, LOCTEXT("DrownedDiver", "Drowned Diver"), 80.f, 16.f, 10.f, 260.f, 40.f, 92.f, 1.2f, 1.6f, 5), Anywhere, false);
			PutIn(MakeFoe(EGloamFoeKind::TideCantor, LOCTEXT("TideCantor", "Tide Cantor"), 58.f, 9.f, 14.f, 230.f, 36.f, 92.f, 0.5f, 2.0f, 9), Anywhere, false);
			PutIn(MakeFoe(EGloamFoeKind::Lampwright, LOCTEXT("Lampwright", "The Lampwright"), 1700.f, 22.f, 95.f, 230.f, 90.f, 190.f, 0.f, 1.f, 5, true), Anywhere, false);
			PutIn(MakeFoe(EGloamFoeKind::MotherNacre, LOCTEXT("MotherNacre", "Mother Nacre"), 1900.f, 21.f, 95.f, 160.f, 170.f, 150.f, 0.f, 1.f, 5, true), Anywhere, false);

			// Version three, in the same order. The two new places take some of the animals that suit them.
			PutIn(MakeFoe(EGloamFoeKind::BellJelly, LOCTEXT("BellJelly", "Bell Jelly"), 44.f, 11.f, 8.f, 180.f, 50.f, 80.f, 1.2f, 1.1f, 4), Halls | Kelp | Reef | Maw | Root, true);
			PutIn(MakeFoe(EGloamFoeKind::RustBoar, LOCTEXT("RustBoar", "Rust Boar"), 130.f, 20.f, 13.f, 380.f, 58.f, 60.f, 1.0f, 2.0f, 8), Boiler | Halls | Frost | Town | Salt | Root, true);
			PutIn(MakeFoe(EGloamFoeKind::MirrorEelet, LOCTEXT("MirrorEelet", "Mirror Eelet"), 18.f, 8.f, 4.f, 460.f, 22.f, 24.f, 1.4f, 0.5f, 13), Reef | Star | Ink | Salt, true);
			PutIn(MakeFoe(EGloamFoeKind::StarOwl, LOCTEXT("StarOwl", "Star Owl"), 58.f, 14.f, 11.f, 420.f, 44.f, 90.f, 1.1f, 1.5f, 17), Star | Kelp | Ink | Town | Root, true);
			PutIn(MakeFoe(EGloamFoeKind::ShieldBailiff, LOCTEXT("ShieldBailiff", "Shield Bailiff"), 120.f, 14.f, 14.f, 220.f, 42.f, 94.f, 0.8f, 2.2f, 7), Anywhere, false);
			PutIn(MakeFoe(EGloamFoeKind::WickPriest, LOCTEXT("WickPriest", "Wick Priest"), 62.f, 12.f, 15.f, 240.f, 36.f, 92.f, 0.6f, 2.0f, 12), Boiler | Star | Ink | Town | Root, false);
			PutIn(MakeFoe(EGloamFoeKind::BombRunner, LOCTEXT("BombRunner", "Bomb Runner"), 30.f, 24.f, 8.f, 420.f, 34.f, 88.f, 1.1f, 1.0f, 10), Boiler | Halls | Frost | Town | Salt, false);
			PutIn(MakeFoe(EGloamFoeKind::ChoirmasterEbb, LOCTEXT("ChoirmasterEbb", "Choirmaster Ebb"), 2000.f, 21.f, 100.f, 240.f, 80.f, 170.f, 0.f, 1.f, 5, true), Anywhere, false);
			PutIn(MakeFoe(EGloamFoeKind::OrphanEngine, LOCTEXT("OrphanEngine", "The Orphan Engine"), 2300.f, 23.f, 100.f, 200.f, 170.f, 200.f, 0.f, 1.f, 5, true), Anywhere, false);
			// Round four: the bosses of the two regions below the pumps. GloamOmens::BossOf keeps each of them in its own.
			PutIn(MakeFoe(EGloamFoeKind::MayorOfTin, LOCTEXT("MayorOfTin", "The Mayor of Tin"), 2300.f, 22.f, 110.f, 210.f, 95.f, 200.f, 0.f, 1.f, 40, true), Anywhere, false);
			PutIn(MakeFoe(EGloamFoeKind::TheDream, LOCTEXT("TheDream", "The Dream"), 2200.f, 22.f, 110.f, 190.f, 90.f, 200.f, 0.f, 1.f, 40, true), Anywhere, false);
			// Who lives down there and nowhere else.
			PutIn(MakeFoe(EGloamFoeKind::TinWarden, LOCTEXT("TinWarden", "Tin Warden"), 88.f, 14.f, 13.f, 250.f, 40.f, 95.f, 1.0f, 1.8f, 36), Town, false);
			PutIn(MakeFoe(EGloamFoeKind::Shutterback, LOCTEXT("Shutterback", "Shutterback"), 150.f, 19.f, 15.f, 300.f, 58.f, 60.f, 0.9f, 2.2f, 36), Town, true);
			PutIn(MakeFoe(EGloamFoeKind::WaxDancer, LOCTEXT("WaxDancer", "Wax Dancer"), 64.f, 12.f, 9.f, 360.f, 34.f, 92.f, 0.9f, 1.2f, 37), Town, false);
			PutIn(MakeFoe(EGloamFoeKind::ClingLamprey, LOCTEXT("ClingLamprey", "Cling Lamprey"), 34.f, 8.f, 5.f, 400.f, 28.f, 28.f, 1.5f, 0.7f, 41), Maw, true);
			PutIn(MakeFoe(EGloamFoeKind::PearlDigger, LOCTEXT("PearlDigger", "Pearl Digger"), 84.f, 15.f, 13.f, 240.f, 40.f, 90.f, 0.9f, 1.9f, 41), Maw, false);
			PutIn(MakeFoe(EGloamFoeKind::Dreamcalf, LOCTEXT("Dreamcalf", "Dreamcalf"), 120.f, 10.f, 14.f, 120.f, 60.f, 70.f, 0.6f, 1.8f, 42), Maw, true);
			PutIn(MakeFoe(EGloamFoeKind::HookMan, LOCTEXT("HookMan", "Hook Man"), 78.f, 15.f, 11.f, 270.f, 38.f, 92.f, 0.8f, 1.6f, 6), Anywhere, false);
			PutIn(MakeFoe(EGloamFoeKind::LampThief, LOCTEXT("LampThief", "Lamp Thief"), 38.f, 10.f, 8.f, 430.f, 32.f, 88.f, 0.7f, 1.0f, 6), Anywhere, false);

			// Gatekeepers of the further reaches. The boss draw uses their home region, not the pack budget.
			PutIn(MakeFoe(EGloamFoeKind::KilnCaptain, LOCTEXT("KilnCaptain", "The Kiln Captain"), 2380.f, 23.f, 117.f, 192.f, 130.f, 188.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::AshQuay), false);
			PutIn(MakeFoe(EGloamFoeKind::OrchardWidow, LOCTEXT("OrchardWidow", "The Orchard Widow"), 2210.f, 21.f, 114.f, 286.f, 135.f, 154.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::BlackOrchard), false);
			PutIn(MakeFoe(EGloamFoeKind::FerrymanOfRime, LOCTEXT("FerrymanOfRime", "Ferryman of Rime"), 2220.f, 22.f, 115.f, 253.f, 119.f, 165.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::WhiteFerry), false);
			PutIn(MakeFoe(EGloamFoeKind::MoonBroker, LOCTEXT("MoonBroker", "The Moon Broker"), 2130.f, 22.f, 117.f, 214.f, 106.f, 181.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::MoonMarket), false);
			PutIn(MakeFoe(EGloamFoeKind::OssuarySaint, LOCTEXT("OssuarySaint", "The Ossuary Saint"), 2340.f, 21.f, 116.f, 182.f, 120.f, 195.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::CoralGrave), false);
			PutIn(MakeFoe(EGloamFoeKind::WireMother, LOCTEXT("WireMother", "Wire Mother"), 2250.f, 22.f, 117.f, 226.f, 121.f, 169.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::StormLoom), false);
			PutIn(MakeFoe(EGloamFoeKind::PageTurner, LOCTEXT("PageTurner", "The Page Turner"), 2100.f, 22.f, 115.f, 302.f, 103.f, 157.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::PaleLibrary), false);
			PutIn(MakeFoe(EGloamFoeKind::CombRegent, LOCTEXT("CombRegent", "The Comb Regent"), 2150.f, 20.f, 120.f, 254.f, 113.f, 164.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::Hive), false);
			PutIn(MakeFoe(EGloamFoeKind::ChainStar, LOCTEXT("ChainStar", "The Chained Star"), 2450.f, 23.f, 123.f, 166.f, 138.f, 180.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::StarPrison), false);
			PutIn(MakeFoe(EGloamFoeKind::MireBeacon, LOCTEXT("MireBeacon", "The Mire Beacon"), 2380.f, 22.f, 114.f, 221.f, 138.f, 156.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::LanternFen), false);
			PutIn(MakeFoe(EGloamFoeKind::RibKing, LOCTEXT("RibKing", "The Rib King"), 2500.f, 24.f, 120.f, 282.f, 142.f, 151.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::BoneFlats), false);
			PutIn(MakeFoe(EGloamFoeKind::WellSinger, LOCTEXT("WellSinger", "The Well Singer"), 2200.f, 22.f, 116.f, 175.f, 109.f, 194.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::EchoWells), false);
			PutIn(MakeFoe(EGloamFoeKind::ShardHeron, LOCTEXT("ShardHeron", "The Shard Heron"), 2110.f, 24.f, 118.f, 323.f, 104.f, 187.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::NeedleSea), false);
			PutIn(MakeFoe(EGloamFoeKind::TarAdmiral, LOCTEXT("TarAdmiral", "The Tar Admiral"), 2520.f, 23.f, 120.f, 183.f, 144.f, 164.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::TarWharf), false);
			PutIn(MakeFoe(EGloamFoeKind::EclipseTwin, LOCTEXT("EclipseTwin", "The Eclipse Twin"), 2290.f, 22.f, 122.f, 236.f, 122.f, 189.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::TideClock), false);
			PutIn(MakeFoe(EGloamFoeKind::LastAurora, LOCTEXT("LastAurora", "The Last Aurora"), 2680.f, 23.f, 125.f, 239.f, 146.f, 180.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::LastLight), false);
			PutIn(MakeFoe(EGloamFoeKind::AshGunner, LOCTEXT("AshGunner", "Ash Gunner"), 74.f, 13.f, 11.f, 242.f, 38.f, 79.f, 1.1f, 1.5f, 3), Halls | Boiler | Town | Salt, false);
			PutIn(MakeFoe(EGloamFoeKind::ThornDrone, LOCTEXT("ThornDrone", "Thorn Drone"), 37.f, 10.f, 7.f, 400.f, 32.f, 60.f, 1.2f, 0.9f, 4), Kelp | Maw | Root | Halls, false);
			PutIn(MakeFoe(EGloamFoeKind::RimeOarsman, LOCTEXT("RimeOarsman", "Rime Oarsman"), 102.f, 16.f, 14.f, 258.f, 44.f, 96.f, 0.85f, 1.9f, 8), Frost | Reef | Halls | Salt, false);
			PutIn(MakeFoe(EGloamFoeKind::GiltDecoy, LOCTEXT("GiltDecoy", "Gilt Decoy"), 84.f, 11.f, 13.f, 220.f, 45.f, 75.f, 0.69f, 1.7f, 10), Star | Boiler | Town | Ink, false);
			PutIn(MakeFoe(EGloamFoeKind::WireMite, LOCTEXT("WireMite", "Wire Mite"), 28.f, 11.f, 6.f, 415.f, 28.f, 42.f, 1.35f, 0.65f, 6), Boiler | Star | Reef | Frost, false);
			PutIn(MakeFoe(EGloamFoeKind::PaperKite, LOCTEXT("PaperKite", "Paper Kite"), 53.f, 13.f, 10.f, 355.f, 38.f, 71.f, 0.92f, 1.3f, 13), Ink | Star | Town | Kelp, false);
			PutIn(MakeFoe(EGloamFoeKind::BoneLancer, LOCTEXT("BoneLancer", "Bone Lancer"), 113.f, 18.f, 15.f, 289.f, 43.f, 95.f, 0.82f, 2.1f, 15), Halls | Maw | Root | Salt, false);
			PutIn(MakeFoe(EGloamFoeKind::TarLeech, LOCTEXT("TarLeech", "Tar Leech"), 61.f, 13.f, 11.f, 297.f, 41.f, 52.f, 0.89f, 1.4f, 17), Maw | Salt | Boiler | Kelp | Root, false);
			PutIn(MakeFoe(EGloamFoeKind::SableMaw, LOCTEXT("SableMaw", "The Sable Maw"), 2470.f, 23.f, 121.f, 331.f, 128.f, 130.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::SableDelta), false);
			PutIn(MakeFoe(EGloamFoeKind::FacetWarden, LOCTEXT("FacetWarden", "The Facet Warden"), 2680.f, 24.f, 129.f, 180.f, 136.f, 166.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::OpalMine), false);
			PutIn(MakeFoe(EGloamFoeKind::GaleRook, LOCTEXT("GaleRook", "The Gale Rook"), 2160.f, 23.f, 114.f, 345.f, 113.f, 180.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::CrowsNest), false);
			PutIn(MakeFoe(EGloamFoeKind::RootGovernor, LOCTEXT("RootGovernor", "The Root Governor"), 2590.f, 25.f, 124.f, 197.f, 144.f, 195.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::VerdantEngine), false);
			PutIn(MakeFoe(EGloamFoeKind::CenserBear, LOCTEXT("CenserBear", "The Censer Bear"), 2720.f, 24.f, 125.f, 259.f, 147.f, 158.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::RimeTemple), false);
			PutIn(MakeFoe(EGloamFoeKind::TideEmpress, LOCTEXT("TideEmpress", "The Tide Empress"), 2760.f, 24.f, 136.f, 214.f, 131.f, 202.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::SunkenThrone), false);
			PutIn(MakeFoe(EGloamFoeKind::BellDiver, LOCTEXT("BellDiver", "The Bell Diver"), 2490.f, 23.f, 121.f, 245.f, 130.f, 176.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::DrownedHalls), false);
			PutIn(MakeFoe(EGloamFoeKind::TangleHart, LOCTEXT("TangleHart", "The Tangle Hart"), 2380.f, 23.f, 116.f, 327.f, 128.f, 184.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::KelpGardens), false);
			PutIn(MakeFoe(EGloamFoeKind::PistonDrake, LOCTEXT("PistonDrake", "The Piston Drake"), 2600.f, 26.f, 125.f, 270.f, 146.f, 154.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::BoilerDeeps), false);
			PutIn(MakeFoe(EGloamFoeKind::GlassScorpion, LOCTEXT("GlassScorpion", "The Glass Scorpion"), 2400.f, 24.f, 115.f, 297.f, 139.f, 140.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::GlassReef), false);
			PutIn(MakeFoe(EGloamFoeKind::MoonHarvester, LOCTEXT("MoonHarvester", "The Moon Harvester"), 2270.f, 24.f, 114.f, 314.f, 110.f, 175.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::StarVault), false);
			PutIn(MakeFoe(EGloamFoeKind::BlackQuill, LOCTEXT("BlackQuill", "The Black Quill"), 2190.f, 22.f, 111.f, 231.f, 112.f, 166.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::InkArchive), false);
			PutIn(MakeFoe(EGloamFoeKind::WhiteCrucible, LOCTEXT("WhiteCrucible", "The White Crucible"), 2580.f, 25.f, 121.f, 198.f, 133.f, 173.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::FrostedPumps), false);
			PutIn(MakeFoe(EGloamFoeKind::SaltMatron, LOCTEXT("SaltMatron", "The Salt Matron"), 2620.f, 23.f, 124.f, 245.f, 146.f, 147.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::Salt), false);
			PutIn(MakeFoe(EGloamFoeKind::OrchidHydra, LOCTEXT("OrchidHydra", "The Orchid Hydra"), 2700.f, 23.f, 129.f, 223.f, 143.f, 190.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::Rootwell), false);
			PutIn(MakeFoe(EGloamFoeKind::SapphireJudge, LOCTEXT("SapphireJudge", "The Sapphire Judge"), 2550.f, 25.f, 128.f, 225.f, 125.f, 192.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::PearlCourt), false);
			PutIn(MakeFoe(EGloamFoeKind::BronzeAbbot, LOCTEXT("BronzeAbbot", "The Bronze Abbot"), 2660.f, 25.f, 125.f, 206.f, 128.f, 191.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::BrassAbbey), false);
			PutIn(MakeFoe(EGloamFoeKind::FlourTitan, LOCTEXT("FlourTitan", "The Flour Titan"), 2740.f, 25.f, 125.f, 187.f, 143.f, 181.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::EmberMill), false);
			PutIn(MakeFoe(EGloamFoeKind::NightPorter, LOCTEXT("NightPorter", "The Night Porter"), 2410.f, 23.f, 121.f, 247.f, 117.f, 184.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::MoonMarket), false);
			PutIn(MakeFoe(EGloamFoeKind::SpoolHound, LOCTEXT("SpoolHound", "The Spool Hound"), 2320.f, 25.f, 113.f, 364.f, 126.f, 138.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::StormLoom), false);
			PutIn(MakeFoe(EGloamFoeKind::RoyalDrone, LOCTEXT("RoyalDrone", "The Royal Drone"), 2360.f, 23.f, 117.f, 334.f, 111.f, 163.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::Hive), false);
			PutIn(MakeFoe(EGloamFoeKind::FenOracle, LOCTEXT("FenOracle", "The Fen Oracle"), 2550.f, 22.f, 121.f, 241.f, 141.f, 142.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::LanternFen), false);
			PutIn(MakeFoe(EGloamFoeKind::IvoryCarver, LOCTEXT("IvoryCarver", "The Ivory Carver"), 2830.f, 26.f, 133.f, 236.f, 152.f, 173.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::BoneFlats), false);
			PutIn(MakeFoe(EGloamFoeKind::KeeperOfDawn, LOCTEXT("KeeperOfDawn", "The Keeper of Dawn"), 2860.f, 25.f, 140.f, 223.f, 135.f, 201.f, 0.f, 1.f, 40, true), BiomeBit(EGloamBiome::LastLight), false);
			PutIn(MakeFoe(EGloamFoeKind::SiltSkater, LOCTEXT("SiltSkater", "Silt Skater"), 39.f, 11.f, 7.f, 430.f, 32.f, 41.f, 1.12f, 0.85f, 7), Ink | Maw | BiomeBit(EGloamBiome::SableDelta), false);
			PutIn(MakeFoe(EGloamFoeKind::OpalCrab, LOCTEXT("OpalCrab", "Opal Crab"), 103.f, 15.f, 13.f, 241.f, 46.f, 57.f, 0.91f, 1.75f, 10), Reef | Salt | BiomeBit(EGloamBiome::OpalMine), false);
			PutIn(MakeFoe(EGloamFoeKind::RiggingWasp, LOCTEXT("RiggingWasp", "Rigging Wasp"), 42.f, 12.f, 9.f, 402.f, 34.f, 60.f, 1.08f, 0.9f, 12), Town | Star | BiomeBit(EGloamBiome::CrowsNest), false);
			PutIn(MakeFoe(EGloamFoeKind::VineSaw, LOCTEXT("VineSaw", "Vine Saw"), 73.f, 14.f, 12.f, 323.f, 38.f, 57.f, 1.04f, 1.3f, 15), Boiler | Root | BiomeBit(EGloamBiome::VerdantEngine), false);
			PutIn(MakeFoe(EGloamFoeKind::RimeAcolyte, LOCTEXT("RimeAcolyte", "Rime Acolyte"), 70.f, 14.f, 13.f, 245.f, 38.f, 95.f, 0.8f, 1.6f, 16), Frost | Ink | BiomeBit(EGloamBiome::RimeTemple), false);
			PutIn(MakeFoe(EGloamFoeKind::PearlGuard, LOCTEXT("PearlGuard", "Pearl Guard"), 119.f, 18.f, 16.f, 274.f, 44.f, 96.f, 0.79f, 2.15f, 17), Halls | Star | BiomeBit(EGloamBiome::SunkenThrone), false);
			PutIn(MakeFoe(EGloamFoeKind::DepthCharge, LOCTEXT("DepthCharge", "Depth Charge"), 53.f, 19.f, 8.f, 358.f, 36.f, 55.f, 0.87f, 1.2f, 4), Halls | Frost | Boiler, false);
			PutIn(MakeFoe(EGloamFoeKind::Mossback, LOCTEXT("Mossback", "Mossback"), 129.f, 15.f, 16.f, 227.f, 47.f, 76.f, 0.75f, 2.2f, 8), Root | Kelp | Maw, false);
			PutIn(MakeFoe(EGloamFoeKind::CoalWorm, LOCTEXT("CoalWorm", "Coal Worm"), 56.f, 12.f, 9.f, 290.f, 39.f, 48.f, 1.05f, 1.1f, 6), Boiler | Salt | BiomeBit(EGloamBiome::TarWharf), false);
			PutIn(MakeFoe(EGloamFoeKind::StarMoth, LOCTEXT("StarMoth", "Star Moth"), 48.f, 11.f, 9.f, 342.f, 36.f, 65.f, 1.02f, 1.2f, 9), Star | Ink | BiomeBit(EGloamBiome::LastLight), false);
			PutIn(MakeFoe(EGloamFoeKind::InkSnail, LOCTEXT("InkSnail", "Ink Snail"), 92.f, 13.f, 12.f, 228.f, 41.f, 64.f, 0.91f, 1.65f, 12), Ink | Maw | Kelp, false);
			PutIn(MakeFoe(EGloamFoeKind::ChoirMask, LOCTEXT("ChoirMask", "Choir Mask"), 61.f, 15.f, 12.f, 301.f, 36.f, 73.f, 0.73f, 1.5f, 15), Town | Halls | BiomeBit(EGloamBiome::BrassAbbey), false);
#include "GloamSeaBestiary.inl"
			return R;
		}();
		return Rows;
	}

	// ------------------------------------------------------------ Item bases

	FGloamItemBase MakeBase(const TCHAR* Id, EGloamSlot Slot, const FText& Name, std::initializer_list<TPair<EGloamStat, float>> Stats,
		const TCHAR* HeldMesh = nullptr, uint64 ClassMask = ~0ull)
	{
		FGloamItemBase Row;
		Row.Id = FName(Id);
		Row.Slot = Slot;
		Row.Name = Name;
		for (const TPair<EGloamStat, float>& Stat : Stats)
		{
			FGloamAffix& Line = Row.Stats.AddDefaulted_GetRef();
			Line.Stat = Stat.Key;
			Line.Value = Stat.Value;
		}
		Row.HeldMesh = HeldMesh ? FName(HeldMesh) : NAME_None;
		Row.ClassMask = ClassMask;
		return Row;
	}

	// ------------------------------------------------------------ Affixes

	FAffixRow MakeAffix(EGloamStat Stat, float Low, float High, float Grow, ECurve Curve, uint32 Slots, bool bPercent,
		const TCHAR* Word, const FText& Label)
	{
		FAffixRow Row;
		Row.Stat = Stat;
		Row.Low = Low;
		Row.High = High;
		Row.Grow = Grow;
		Row.Curve = Curve;
		Row.Slots = Slots;
		Row.bPercent = bPercent;
		Row.Word = Word;
		Row.Label = Label;
		return Row;
	}

	const TArray<FAffixRow>& Affixes()
	{
		static const TArray<FAffixRow> Rows = []()
		{
			constexpr uint32 Casting = Weapon | Offhand | Amulet | Rings;
			constexpr uint32 Element = Casting | Helmet;
			constexpr uint32 Crit = Weapon | Gloves | Amulet | Rings;
			constexpr ECurve Plain = ECurve::Steps;
			constexpr ECurve Defence = ECurve::Defence;

			TArray<FAffixRow> R;
			R.SetNum(GloamCount<EGloamStat>());
			const auto Put = [&R](FAffixRow&& Row) { R[GloamIndex(Row.Stat)] = MoveTemp(Row); };

			// Weapon damage comes from the base only, so it has no slots here.
			Put(MakeAffix(EGloamStat::WeaponDamage, 0.f, 0.f, 0.f, Plain, 0, false, TEXT("Weighty"), LOCTEXT("StatWeaponDamage", "Weapon Damage")));
			Put(MakeAffix(EGloamStat::Armour, 3.f, 7.f, 0.f, Defence, Helmet | Chest | Gloves | Boots | Offhand, false, TEXT("Riveted"), LOCTEXT("StatArmour", "Armor")));
			Put(MakeAffix(EGloamStat::Health, 8.f, 16.f, 0.f, Defence, Everything & ~Weapon, false, TEXT("Hale"), LOCTEXT("StatHealth", "Health")));
			Put(MakeAffix(EGloamStat::Mana, 6.f, 12.f, 0.3f, Plain, Everything, false, TEXT("Brimming"), LOCTEXT("StatMana", "Mana")));
			Put(MakeAffix(EGloamStat::Insight, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Studious"), LOCTEXT("StatInsight", "Insight")));
			Put(MakeAffix(EGloamStat::Vigor, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Stout"), LOCTEXT("StatVigor", "Vigor")));
			Put(MakeAffix(EGloamStat::Clarity, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Rinsed"), LOCTEXT("StatClarity", "Clarity")));
			Put(MakeAffix(EGloamStat::Reflex, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Quickhand"), LOCTEXT("StatReflex", "Reflex")));
			Put(MakeAffix(EGloamStat::SpellPower, 0.04f, 0.09f, 0.0010f, Plain, Casting, true, TEXT("Lamplit"), LOCTEXT("StatSpellPower", "Spell Power")));
			Put(MakeAffix(EGloamStat::ForcePower, 0.07f, 0.14f, 0.0015f, Plain, Element, true, TEXT("Hard-Pressed"), LOCTEXT("StatForcePower", "Force Power")));
			Put(MakeAffix(EGloamStat::EmberPower, 0.07f, 0.14f, 0.0015f, Plain, Element, true, TEXT("Smoldering"), LOCTEXT("StatEmberPower", "Ember Power")));
			Put(MakeAffix(EGloamStat::BrinePower, 0.07f, 0.14f, 0.0015f, Plain, Element, true, TEXT("Tidewise"), LOCTEXT("StatBrinePower", "Brine Power")));
			Put(MakeAffix(EGloamStat::VoltPower, 0.07f, 0.14f, 0.0015f, Plain, Element, true, TEXT("Crackling"), LOCTEXT("StatVoltPower", "Volt Power")));
			Put(MakeAffix(EGloamStat::Might, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Brawny"), LOCTEXT("StatMight", "Might")));
			Put(MakeAffix(EGloamStat::Spirit, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Spirited"), LOCTEXT("StatSpirit", "Spirit")));
			Put(MakeAffix(EGloamStat::Fortitude, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Tempered"), LOCTEXT("StatFortitude", "Fortitude")));
			Put(MakeAffix(EGloamStat::Fortune, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Favoured"), LOCTEXT("StatFortune", "Fortune")));
			Put(MakeAffix(EGloamStat::Cunning, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Sly"), LOCTEXT("StatCunning", "Cunning")));
			Put(MakeAffix(EGloamStat::Discipline, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Measured"), LOCTEXT("StatDiscipline", "Discipline")));
			Put(MakeAffix(EGloamStat::Agility, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Fleet"), LOCTEXT("StatAgility", "Agility")));
			Put(MakeAffix(EGloamStat::Bond, 2.f, 5.f, 0.15f, Plain, Everything, false, TEXT("Kindred"), LOCTEXT("StatBond", "Bond")));
			Put(MakeAffix(EGloamStat::FrostPower, 0.07f, 0.14f, 0.0015f, Plain, Element, true, TEXT("Glacial"), LOCTEXT("StatFrostPower", "Frost Power")));
			Put(MakeAffix(EGloamStat::VenomPower, 0.07f, 0.14f, 0.0015f, Plain, Element, true, TEXT("Virulent"), LOCTEXT("StatVenomPower", "Venom Power")));
			Put(MakeAffix(EGloamStat::ShadePower, 0.07f, 0.14f, 0.0015f, Plain, Element, true, TEXT("Umbral"), LOCTEXT("StatShadePower", "Shade Power")));
			Put(MakeAffix(EGloamStat::RadiancePower, 0.07f, 0.14f, 0.0015f, Plain, Element, true, TEXT("Sunlit"), LOCTEXT("StatRadiancePower", "Radiance Power")));
			Put(MakeAffix(EGloamStat::EarthPower, 0.07f, 0.14f, 0.0015f, Plain, Element, true, TEXT("Stonebound"), LOCTEXT("StatEarthPower", "Earth Power")));
			Put(MakeAffix(EGloamStat::WindPower, 0.07f, 0.14f, 0.0015f, Plain, Element, true, TEXT("Gale"), LOCTEXT("StatWindPower", "Wind Power")));
			Put(MakeAffix(EGloamStat::CritChance, 0.02f, 0.05f, 0.f, Plain, Crit, true, TEXT("Pinpoint"), LOCTEXT("StatCritChance", "Critical Chance")));
			Put(MakeAffix(EGloamStat::CritDamage, 0.08f, 0.20f, 0.0020f, Plain, Crit, true, TEXT("Splintering"), LOCTEXT("StatCritDamage", "Critical Damage")));
			Put(MakeAffix(EGloamStat::CastSpeed, 0.03f, 0.07f, 0.f, Plain, Weapon | Gloves | Rings, true, TEXT("Nimble"), LOCTEXT("StatCastSpeed", "Cast Speed")));
			Put(MakeAffix(EGloamStat::CooldownCut, 0.03f, 0.06f, 0.f, Plain, Offhand | Helmet | Amulet, true, TEXT("Well-Wound"), LOCTEXT("StatCooldownCut", "Cooldown Reduction")));
			Put(MakeAffix(EGloamStat::ManaRegen, 0.08f, 0.18f, 0.f, Plain, Offhand | Helmet | Chest | Rings, true, TEXT("Welling"), LOCTEXT("StatManaRegen", "Mana Regeneration")));
			Put(MakeAffix(EGloamStat::MoveSpeed, 0.04f, 0.08f, 0.f, Plain, Boots, true, TEXT("Long-Strided"), LOCTEXT("StatMoveSpeed", "Movement Speed")));
			Put(MakeAffix(EGloamStat::DodgeRecharge, 0.06f, 0.14f, 0.f, Plain, Boots | Chest, true, TEXT("Slippery"), LOCTEXT("StatDodgeRecharge", "Slipstep Recharge")));
			Put(MakeAffix(EGloamStat::Luck, 0.05f, 0.12f, 0.f, Plain, Gloves | Boots | Amulet | Rings, true, TEXT("Wishful"), LOCTEXT("StatLuck", "Luck")));
			Put(MakeAffix(EGloamStat::HealthOnKill, 1.f, 3.f, 0.f, Defence, Weapon | Chest | Rings, false, TEXT("Gleaning"), LOCTEXT("StatHealthOnKill", "Health per Kill")));
			Put(MakeAffix(EGloamStat::SpellRanks, 1.f, 1.f, 0.f, Plain, Weapon | Offhand | Amulet, false, TEXT("Well-Read"), LOCTEXT("StatSpellRanks", "to all learned spell ranks")));
			GloamArsenal::AddAffixes(R);
			return R;
		}();
		return Rows;
	}

	// ------------------------------------------------------------ Storied powers

	const TArray<FPowerRow>& Powers()
	{
		static const TArray<FPowerRow> Rows = []()
		{
			TArray<FPowerRow> R;
			R.SetNum(GloamCount<EGloamPower>());       // entry 0 stays empty: EGloamPower::None
			const auto Put = [&R](EGloamPower Which, uint32 Slots, const FText& Name, const FText& Blurb, EGloamHeroClass Who = EGloamHeroClass::Wizard)
			{
				FPowerRow& Row = R[GloamIndex(Which)];
				Row.Power = Which;
				Row.Slots = Slots;
				Row.ClassMask = GloamRulesInner::ClassBit(Who);
				Row.Name = Name;
				Row.Blurb = Blurb;
			};
			Put(EGloamPower::SplitWick, Weapon, LOCTEXT("SplitWick", "Split Wick"),
				LOCTEXT("SplitWickBlurb", "Lamp Dart fires three darts in a fan. Each deals 45% damage and restores 2 mana."));
			Put(EGloamPower::ReturningGlass, Weapon | Offhand, LOCTEXT("ReturningGlass", "Returning Glass"),
				LOCTEXT("ReturningGlassBlurb", "Glass Lance turns back at its end and strikes again for 60% damage."));
			Put(EGloamPower::UndertowKnot, Rings, LOCTEXT("UndertowKnot", "Undertow Knot"),
				LOCTEXT("UndertowKnotBlurb", "Tidal Ring drags foes in, then deals 50% more to any that end up close to you."));
			Put(EGloamPower::LongCircuit, Gloves, LOCTEXT("LongCircuit", "The Long Circuit"),
				LOCTEXT("LongCircuitBlurb", "Volt Tether may strike the same foe again after two jumps, and returns 3 mana per jump."));
			Put(EGloamPower::WalkingPool, Boots, LOCTEXT("WalkingPool", "Walking Pool"),
				LOCTEXT("WalkingPoolBlurb", "Still Pool follows you."));
			Put(EGloamPower::BrokenMirror, Chest | Offhand, LOCTEXT("BrokenMirror", "Broken Mirror"),
				LOCTEXT("BrokenMirrorBlurb", "When Lens Ward ends or breaks, it bursts for 300% weapon damage."));
			Put(EGloamPower::SecondSky, Helmet | Amulet, LOCTEXT("SecondSky", "Second Sky"),
				LOCTEXT("SecondSkyBlurb", "Lodestar calls two more, each at half size and half damage."));
			Put(EGloamPower::BorrowedMoon, Amulet | Rings, LOCTEXT("BorrowedMoon", "Borrowed Moon"),
				LOCTEXT("BorrowedMoonBlurb", "Little Orrery has two more bodies, and each throws a small dart every 1.5 seconds."));
			Put(EGloamPower::EchoStep, Boots, LOCTEXT("EchoStep", "Echo Step"),
				LOCTEXT("EchoStepBlurb", "Slipstep leaves a lantern that draws foes, then bursts for 200% weapon damage."));
			R[GloamIndex(EGloamPower::EchoStep)].ClassMask = ~0ull;      // everybody dodges

			// Version two. Each class has at least one power for every slot, so a Storied find is never a dud.
			Put(EGloamPower::SecondStroke, Weapon | Offhand, LOCTEXT("SecondStroke", "Second Stroke"),
				LOCTEXT("SecondStrokeBlurb", "Maul Swing's heavy third blow comes every second blow."), EGloamHeroClass::Bellwarden);
			Put(EGloamPower::ChainedAnchor, Gloves | Rings, LOCTEXT("ChainedAnchor", "Chained Anchor"),
				LOCTEXT("ChainedAnchorBlurb", "Anchor Toss jumps on to 3 more foes."), EGloamHeroClass::Bellwarden);
			Put(EGloamPower::RollingThunder, Boots | Amulet, LOCTEXT("RollingThunder", "Rolling Thunder"),
				LOCTEXT("RollingThunderBlurb", "Breaker Charge may be used twice before it has to rest."), EGloamHeroClass::Bellwarden);
			Put(EGloamPower::LivingBrass, Chest | Helmet, LOCTEXT("LivingBrass", "Living Brass"),
				LOCTEXT("LivingBrassBlurb", "Brass Guard heals you for 25% of what it stops."), EGloamHeroClass::Bellwarden);
			Put(EGloamPower::SplitBarb, Weapon | Offhand, LOCTEXT("SplitBarb", "Split Barb"),
				LOCTEXT("SplitBarbBlurb", "Barb Shot splits into 3 when it hits. Each splinter deals 40% damage."), EGloamHeroClass::Harrier);
			Put(EGloamPower::TwinHounds, Amulet | Rings, LOCTEXT("TwinHounds", "Twin Hounds"),
				LOCTEXT("TwinHoundsBlurb", "A second hound walks with you."), EGloamHeroClass::Harrier);
			Put(EGloamPower::LingeringSmoke, Boots | Chest, LOCTEXT("LingeringSmoke", "Lingering Smoke"),
				LOCTEXT("LingeringSmokeBlurb", "Slipstep leaves smoke behind for 2 seconds."), EGloamHeroClass::Harrier);
			Put(EGloamPower::StormGulls, Helmet | Gloves, LOCTEXT("StormGulls", "Storm Gulls"),
				LOCTEXT("StormGullsBlurb", "Your gulls strike with volt, and each strike jumps to one more foe."), EGloamHeroClass::Harrier);

			// Version three.
			Put(EGloamPower::FourthKnife, Weapon | Offhand, LOCTEXT("FourthKnife", "The Fourth Knife"),
				LOCTEXT("FourthKnifeBlurb", "Heel Turn throws 9 knives."), EGloamHeroClass::Wickblade);
			Put(EGloamPower::WarmShadow, Boots | Amulet, LOCTEXT("WarmShadow", "Warm Shadow"),
				LOCTEXT("WarmShadowBlurb", "Flicker Step may be used twice before it has to rest."), EGloamHeroClass::Wickblade);
			Put(EGloamPower::TwinWicks, Gloves | Rings, LOCTEXT("TwinWicks", "Twin Wicks"),
				LOCTEXT("TwinWicksBlurb", "The lamps of Lamp Toss follow you."), EGloamHeroClass::Wickblade);
			Put(EGloamPower::LongFuse, Chest | Helmet, LOCTEXT("LongFuse", "Long Fuse"),
				LOCTEXT("LongFuseBlurb", "When Last Light bursts, it also heals you for 10% of your health."), EGloamHeroClass::Wickblade);
			Put(EGloamPower::SpareParts, Weapon | Offhand, LOCTEXT("SpareParts", "Spare Parts"),
				LOCTEXT("SparePartsBlurb", "A turret that ends drops a Clockwork Mouse."), EGloamHeroClass::Clockwright);
			Put(EGloamPower::IronNursery, Chest | Boots, LOCTEXT("IronNursery", "Iron Nursery"),
				LOCTEXT("IronNurseryBlurb", "You may have two Walking Engines."), EGloamHeroClass::Clockwright);
			Put(EGloamPower::LiveWire, Gloves | Rings, LOCTEXT("LiveWire", "Live Wire"),
				LOCTEXT("LiveWireBlurb", "The arcs of Coil Post jolt."), EGloamHeroClass::Clockwright);
			Put(EGloamPower::PocketSun, Helmet | Amulet, LOCTEXT("PocketSun", "Pocket Sun"),
				LOCTEXT("PocketSunBlurb", "The planets of Great Orrery scorch."), EGloamHeroClass::Clockwright);
			GloamArsenal::AddPowers(R);
			GloamVigilPowers::Add(R);
			return R;
		}();
		return Rows;
	}
}

// ---------------------------------------------------------------- Lookups

const FGloamFoeInfo& GloamRules::Foe(EGloamFoeKind Kind)
{
	static const FGloamFoeInfo Empty;
	const TArray<FGloamFoeInfo>& Rows = GloamTablesLocal::Foes();
	return Rows.IsValidIndex(GloamIndex(Kind)) ? Rows[GloamIndex(Kind)] : Empty;
}

const FGloamSpellInfo& GloamRules::Spell(EGloamSpell Which)
{
	return GloamTablesLocal::SpellRow(Which).Info;
}

FGloamSpellNumbers GloamRules::SpellNumbers(EGloamSpell Which, int32 Rank)
{
	const GloamTablesLocal::FSpellRow& Row = GloamTablesLocal::SpellRow(Which);
	FGloamSpellNumbers N = Row.Base;
	const int32 Safe = FMath::Max(Rank, 1);
	const float Steps = static_cast<float>(Safe - 1);
	N.Damage *= 1.f + Row.PerRank * Steps;
	N.Cooldown *= 1.f - FMath::Min(0.01f * Steps, 0.20f);
	GloamReach::Promote(Which,Safe,N);

	// Milestones that change a number. The others are behaviour, and the casting code reads the rank for them.
	switch (Which)
	{
	case EGloamSpell::LampDart:
		if (Safe >= 10) { N.Radius = 150.f; }          // the burst of every fourth dart
		break;
	case EGloamSpell::GlassLance:
		if (Safe >= 5) { N.Radius = 70.f; }
		break;
	case EGloamSpell::TidalRing:
		if (Safe >= 5) { N.Radius = 520.f; }
		break;
	case EGloamSpell::VoltTether:
		if (Safe >= 5) { N.Count = 7; }
		break;
	case EGloamSpell::StillPool:
		if (Safe >= 5) { N.Seconds = 8.f; }
		break;
	case EGloamSpell::LittleOrrery:
		if (Safe >= 5) { N.Count = 4; }
		break;
	case EGloamSpell::AnchorToss:
		if (Safe >= 5) { N.Seconds = 1.5f; }           // the root
		if (Safe >= 10) { N.Count = 2; }
		break;
	case EGloamSpell::BellSlam:
		if (Safe >= 5) { N.Radius = 430.f; }
		if (Safe >= 10) { N.Count = 2; }               // rings
		break;
	case EGloamSpell::BrassGuard:
		N.Seconds += 0.1f * FMath::Min(Steps, 20.f);
		break;
	case EGloamSpell::FaultLine:
		if (Safe >= 5) { N.Seconds = 3.f; }            // the burning ground
		if (Safe >= 10) { N.Count = 3; }
		break;
	case EGloamSpell::FanVolley:
		if (Safe >= 5) { N.Count = 9; }
		break;
	case EGloamSpell::HoundCall:
		if (Safe >= 10) { N.Radius = 600.f; }
		break;
	case EGloamSpell::SmokeLamp:
		N.Seconds += 0.1f * FMath::Min(Steps, 20.f);   // smoke does no harm, so its ranks buy time and room
		N.Radius += 6.f * FMath::Min(Steps, 20.f);
		if (Safe >= 10) { N.Damage = 0.35f * (1.f + Row.PerRank * Steps); }
		break;
	case EGloamSpell::PinningHarpoon:
		if (Safe >= 10) { N.Count = 3; }
		break;
	case EGloamSpell::GullFlock:
		if (Safe >= 5) { N.Count = 8; }
		break;
	case EGloamSpell::LampToss:
		if (Safe >= 10) { N.Count = 2; }
		break;
	case EGloamSpell::GutterOut:
		if (Safe >= 5) { N.Radius = 250.f; }
		break;
	case EGloamSpell::ThousandWicks:
		if (Safe >= 5) { N.Count = 14; }
		if (Safe >= 10) { N.Radius = 260.f; }          // the burst of the last cut
		break;
	case EGloamSpell::LastLight:
		if (Safe >= 5) { N.Count = 3; }
		if (Safe >= 10) { N.Radius = 400.f; }
		break;
	case EGloamSpell::SpitterTurret:
		if (Safe >= 10) { N.Radius = 240.f; }
		break;
	case EGloamSpell::ClockworkMice:
		if (Safe >= 5) { N.Count = 5; }
		break;
	case EGloamSpell::CoilPost:
		N.Seconds += 0.5f * FMath::Min(Steps, 20.f);   // or a third post would hardly ever stand with the other two
		break;
	case EGloamSpell::Overwind:
		N.Seconds += 0.15f * FMath::Min(Steps, 20.f);
		if (Safe >= 10)
		{
			N.Damage = 1.2f * (1.f + Row.PerRank * static_cast<float>(Safe - 10));
			N.Radius = 200.f;
		}
		break;
	case EGloamSpell::WalkingEngine:
		if (Safe >= 5) { N.Radius = 220.f; }
		break;
	case EGloamSpell::GreatOrrery:
		if (Safe >= 5) { N.Count = 5; }
		break;
	case EGloamSpell::BoreWave:       if (Safe >= 5) { N.Radius *= 1.5f; } break;
	case EGloamSpell::FoamMantle:
	case EGloamSpell::Barkskin:
	case EGloamSpell::WildOrchard:    if (Safe >= 5) { N.Seconds += 2.f; } break;
	case EGloamSpell::RimeLattice:
	case EGloamSpell::FurnaceMarch:
	case EGloamSpell::BramblePatch:
	case EGloamSpell::StaticVeil:
	case EGloamSpell::MourningPool:   if (Safe >= 5) { N.Seconds += 1.f; } break;
	case EGloamSpell::DrowningSky:
	case EGloamSpell::CinderFan:
	case EGloamSpell::ForkedSky:
	case EGloamSpell::SkyBreak:       if (Safe >= 5) { N.Count += 2; } break;
	case EGloamSpell::SporeFlight:
	case EGloamSpell::PaleRiders:     if (Safe >= 5) { ++N.Count; } break;
	case EGloamSpell::Moonwell:
	case EGloamSpell::Thunderclap:
	case EGloamSpell::WakeFlame:      if (Safe >= 5) { N.Radius *= 1.25f; } break;
	case EGloamSpell::Crucible:       if (Safe >= 5) { N.Radius *= 1.3f; } break;
	case EGloamSpell::AnvilDrop:      if (Safe >= 5) { N.Seconds = 0.32f; } break;
	case EGloamSpell::SeedBurst:      if (Safe >= 10) { N.Radius *= 1.3f; } break;
	case EGloamSpell::RootKnot:       if (Safe >= 5) { N.Radius = 124.f; } break;
	default:
		break;
	}
	return N;
}

const TArray<FGloamItemBase>& GloamRules::ItemBases()
{
	static const TArray<FGloamItemBase> Rows = []()
	{
		using GloamTablesLocal::MakeBase;
		using S = EGloamStat;
		using P = TPair<EGloamStat, float>;
		constexpr uint64 Wizard = GloamRulesInner::ClassBit(EGloamHeroClass::Wizard);
		constexpr uint64 Bellwarden = GloamRulesInner::ClassBit(EGloamHeroClass::Bellwarden);
		constexpr uint64 Harrier = GloamRulesInner::ClassBit(EGloamHeroClass::Harrier);
		constexpr uint64 Wickblade = GloamRulesInner::ClassBit(EGloamHeroClass::Wickblade);
		constexpr uint64 Clockwright = GloamRulesInner::ClassBit(EGloamHeroClass::Clockwright);
		TArray<FGloamItemBase> R;
		R.Add(MakeBase(TEXT("Lampstaff"), EGloamSlot::Weapon, LOCTEXT("Lampstaff", "Lampstaff"),
			{ P(S::WeaponDamage, 12.f) }, TEXT("SM_HeldLampstaff"), Wizard));
		R.Add(MakeBase(TEXT("BrassRod"), EGloamSlot::Weapon, LOCTEXT("BrassRod", "Brass Rod"),
			{ P(S::WeaponDamage, 9.5f), P(S::CastSpeed, 0.15f) }, TEXT("SM_HeldBrassRod"), Wizard));
		R.Add(MakeBase(TEXT("TuningFork"), EGloamSlot::Weapon, LOCTEXT("TuningFork", "Tuning Fork"),
			{ P(S::WeaponDamage, 10.5f), P(S::CritChance, 0.06f) }, TEXT("SM_HeldTuningFork"), Wizard));
		R.Add(MakeBase(TEXT("HandLens"), EGloamSlot::Offhand, LOCTEXT("HandLens", "Hand Lens"),
			{ P(S::SpellPower, 0.08f) }, TEXT("SM_HeldLens"), Wizard));
		R.Add(MakeBase(TEXT("TideGlobe"), EGloamSlot::Offhand, LOCTEXT("TideGlobe", "Tide Globe"),
			{ P(S::Mana, 18.f), P(S::ManaRegen, 0.10f) }, TEXT("SM_HeldTideGlobe"), Wizard));
		R.Add(MakeBase(TEXT("Logbook"), EGloamSlot::Offhand, LOCTEXT("Logbook", "Water-Stained Logbook"),
			{ P(S::CooldownCut, 0.05f), P(S::Health, 6.f) }, TEXT("SM_HeldLogbook"), Wizard));
		R.Add(MakeBase(TEXT("ReadingHood"), EGloamSlot::Helmet, LOCTEXT("ReadingHood", "Reading Hood"),
			{ P(S::Armour, 4.f), P(S::Mana, 10.f) }));
		R.Add(MakeBase(TEXT("DiversCowl"), EGloamSlot::Helmet, LOCTEXT("DiversCowl", "Diver's Cowl"),
			{ P(S::Armour, 7.f), P(S::Health, 6.f) }));
		R.Add(MakeBase(TEXT("OilclothRobe"), EGloamSlot::Chest, LOCTEXT("OilclothRobe", "Oilcloth Robe"),
			{ P(S::Armour, 7.f), P(S::Health, 10.f) }));
		R.Add(MakeBase(TEXT("UshersCoat"), EGloamSlot::Chest, LOCTEXT("UshersCoat", "Usher's Coat"),
			{ P(S::Armour, 11.f), P(S::Health, 5.f) }));
		R.Add(MakeBase(TEXT("WaxedGloves"), EGloamSlot::Gloves, LOCTEXT("WaxedGloves", "Waxed Gloves"),
			{ P(S::Armour, 3.f), P(S::CastSpeed, 0.04f) }));
		R.Add(MakeBase(TEXT("WireMitts"), EGloamSlot::Gloves, LOCTEXT("WireMitts", "Wire Mitts"),
			{ P(S::Armour, 4.f), P(S::CritDamage, 0.10f) }));
		R.Add(MakeBase(TEXT("SiltWaders"), EGloamSlot::Boots, LOCTEXT("SiltWaders", "Silt Waders"),
			{ P(S::Armour, 5.f), P(S::Health, 5.f) }));
		R.Add(MakeBase(TEXT("FeltSlippers"), EGloamSlot::Boots, LOCTEXT("FeltSlippers", "Felt Slippers"),
			{ P(S::Armour, 2.f), P(S::MoveSpeed, 0.06f) }));
		R.Add(MakeBase(TEXT("PlumbPendant"), EGloamSlot::Amulet, LOCTEXT("PlumbPendant", "Plumb Pendant"),
			{ P(S::SpellPower, 0.06f) }));
		R.Add(MakeBase(TEXT("CordedVial"), EGloamSlot::Amulet, LOCTEXT("CordedVial", "Corded Vial"),
			{ P(S::Health, 12.f), P(S::HealthOnKill, 1.f) }));
		R.Add(MakeBase(TEXT("CogRing"), EGloamSlot::RingLeft, LOCTEXT("CogRing", "Cog Ring"),
			{ P(S::CooldownCut, 0.03f) }));
		R.Add(MakeBase(TEXT("KelpBand"), EGloamSlot::RingLeft, LOCTEXT("KelpBand", "Kelp Band"),
			{ P(S::ManaRegen, 0.12f) }, nullptr, Wizard | Harrier | Clockwright));      // Pressure and Flow never come back by themselves

		// Version two: three weapons and two off hands for each new class, then clothes for everybody.
		// The weights of the weapons make the classes clear floors at the same pace; see the Balance test.
		R.Add(MakeBase(TEXT("ClapperMaul"), EGloamSlot::Weapon, LOCTEXT("ClapperMaul", "Clapper Maul"),
			{ P(S::WeaponDamage, 12.5f) }, TEXT("SM_HeldClapperMaul"), Bellwarden));
		R.Add(MakeBase(TEXT("AnchorHook"), EGloamSlot::Weapon, LOCTEXT("AnchorHook", "Anchor Hook"),
			{ P(S::WeaponDamage, 10.f), P(S::CastSpeed, 0.15f) }, TEXT("SM_HeldAnchorHook"), Bellwarden));
		R.Add(MakeBase(TEXT("BellHammer"), EGloamSlot::Weapon, LOCTEXT("BellHammer", "Bell Hammer"),
			{ P(S::WeaponDamage, 11.5f), P(S::Health, 10.f) }, TEXT("SM_HeldBellHammer"), Bellwarden));
		R.Add(MakeBase(TEXT("TowerPlate"), EGloamSlot::Offhand, LOCTEXT("TowerPlate", "Tower Plate"),
			{ P(S::Armour, 12.f), P(S::Health, 6.f) }, TEXT("SM_HeldTowerPlate"), Bellwarden));
		R.Add(MakeBase(TEXT("BrassBuckler"), EGloamSlot::Offhand, LOCTEXT("BrassBuckler", "Brass Buckler"),
			{ P(S::Armour, 5.f), P(S::CooldownCut, 0.04f) }, TEXT("SM_HeldBrassBuckler"), Bellwarden));
		R.Add(MakeBase(TEXT("ReelBow"), EGloamSlot::Weapon, LOCTEXT("ReelBow", "Reel Bow"),
			{ P(S::WeaponDamage, 12.5f) }, TEXT("SM_HeldReelBow"), Harrier));
		R.Add(MakeBase(TEXT("HarpoonGun"), EGloamSlot::Weapon, LOCTEXT("HarpoonGun", "Harpoon Gun"),
			{ P(S::WeaponDamage, 11.f), P(S::CritChance, 0.06f) }, TEXT("SM_HeldHarpoonGun"), Harrier));
		R.Add(MakeBase(TEXT("TwinCrossbow"), EGloamSlot::Weapon, LOCTEXT("TwinCrossbow", "Twin Crossbow"),
			{ P(S::WeaponDamage, 10.f), P(S::CastSpeed, 0.15f) }, TEXT("SM_HeldTwinCrossbow"), Harrier));
		R.Add(MakeBase(TEXT("BarbQuiver"), EGloamSlot::Offhand, LOCTEXT("BarbQuiver", "Barb Quiver"),
			{ P(S::CritDamage, 0.15f) }, TEXT("SM_HeldBarbQuiver"), Harrier));
		R.Add(MakeBase(TEXT("HuntersHorn"), EGloamSlot::Offhand, LOCTEXT("HuntersHorn", "Hunter's Horn"),
			{ P(S::SpellPower, 0.05f), P(S::MoveSpeed, 0.04f) }, TEXT("SM_HeldHuntersHorn"), Harrier));
		R.Add(MakeBase(TEXT("WickCap"), EGloamSlot::Helmet, LOCTEXT("WickCap", "Wick Cap"),
			{ P(S::Armour, 3.f), P(S::SpellPower, 0.05f) }));
		R.Add(MakeBase(TEXT("BarnacleHelm"), EGloamSlot::Helmet, LOCTEXT("BarnacleHelm", "Barnacle Helm"),
			{ P(S::Armour, 10.f) }));
		R.Add(MakeBase(TEXT("NetmendersVest"), EGloamSlot::Chest, LOCTEXT("NetmendersVest", "Netmender's Vest"),
			{ P(S::Armour, 6.f), P(S::DodgeRecharge, 0.10f) }));
		R.Add(MakeBase(TEXT("BoilerplateCoat"), EGloamSlot::Chest, LOCTEXT("BoilerplateCoat", "Boilerplate Coat"),
			{ P(S::Armour, 15.f) }));
		R.Add(MakeBase(TEXT("LinesmansGrips"), EGloamSlot::Gloves, LOCTEXT("LinesmansGrips", "Linesman's Grips"),
			{ P(S::Armour, 2.f), P(S::CritChance, 0.03f) }));
		R.Add(MakeBase(TEXT("HaulersGauntlets"), EGloamSlot::Gloves, LOCTEXT("HaulersGauntlets", "Hauler's Gauntlets"),
			{ P(S::Armour, 7.f) }));
		R.Add(MakeBase(TEXT("LeadSoles"), EGloamSlot::Boots, LOCTEXT("LeadSoles", "Lead Soles"),
			{ P(S::Armour, 8.f) }));
		R.Add(MakeBase(TEXT("GullfootBoots"), EGloamSlot::Boots, LOCTEXT("GullfootBoots", "Gullfoot Boots"),
			{ P(S::Armour, 3.f), P(S::DodgeRecharge, 0.10f) }));
		R.Add(MakeBase(TEXT("HawserRing"), EGloamSlot::RingLeft, LOCTEXT("HawserRing", "Hawser Ring"),
			{ P(S::Health, 8.f) }));

		// Version three: the same for the Wickblade and the Clockwright.
		R.Add(MakeBase(TEXT("WickKnives"), EGloamSlot::Weapon, LOCTEXT("WickKnives", "Wick Knives"),
			{ P(S::WeaponDamage, 12.f) }, TEXT("SM_HeldWickKnives"), Wickblade));
		R.Add(MakeBase(TEXT("HookKnives"), EGloamSlot::Weapon, LOCTEXT("HookKnives", "Hook Knives"),
			{ P(S::WeaponDamage, 9.5f), P(S::CastSpeed, 0.15f) }, TEXT("SM_HeldHookKnives"), Wickblade));
		R.Add(MakeBase(TEXT("GlassStilettos"), EGloamSlot::Weapon, LOCTEXT("GlassStilettos", "Glass Stilettos"),
			{ P(S::WeaponDamage, 10.5f), P(S::CritChance, 0.06f) }, TEXT("SM_HeldGlassStilettos"), Wickblade));
		R.Add(MakeBase(TEXT("SnuffLamp"), EGloamSlot::Offhand, LOCTEXT("SnuffLamp", "Snuff Lamp"),
			{ P(S::SpellPower, 0.05f), P(S::DodgeRecharge, 0.08f) }, TEXT("SM_HeldSnuffLamp"), Wickblade));
		R.Add(MakeBase(TEXT("ThrowingBelt"), EGloamSlot::Offhand, LOCTEXT("ThrowingBelt", "Throwing Belt"),
			{ P(S::CritDamage, 0.15f) }, TEXT("SM_HeldThrowingBelt"), Wickblade));
		R.Add(MakeBase(TEXT("WindingKey"), EGloamSlot::Weapon, LOCTEXT("WindingKey", "Winding Key"),
			{ P(S::WeaponDamage, 12.f) }, TEXT("SM_HeldWindingKey"), Clockwright));
		R.Add(MakeBase(TEXT("RivetGun"), EGloamSlot::Weapon, LOCTEXT("RivetGun", "Rivet Gun"),
			{ P(S::WeaponDamage, 9.5f), P(S::CastSpeed, 0.15f) }, TEXT("SM_HeldRivetGun"), Clockwright));
		R.Add(MakeBase(TEXT("SpringHammer"), EGloamSlot::Weapon, LOCTEXT("SpringHammer", "Spring Hammer"),
			{ P(S::WeaponDamage, 11.f), P(S::CooldownCut, 0.05f) }, TEXT("SM_HeldSpringHammer"), Clockwright));
		R.Add(MakeBase(TEXT("ToolRoll"), EGloamSlot::Offhand, LOCTEXT("ToolRoll", "Tool Roll"),
			{ P(S::CooldownCut, 0.04f), P(S::Mana, 10.f) }, TEXT("SM_HeldToolRoll"), Clockwright));
		R.Add(MakeBase(TEXT("GearCase"), EGloamSlot::Offhand, LOCTEXT("GearCase", "Gear Case"),
			{ P(S::SpellPower, 0.08f) }, TEXT("SM_HeldGearCase"), Clockwright));
		GloamArsenal::AddBases(R);
		GloamArmoury::AddBases(R);
		return R;
	}();
	return Rows;
}

const FGloamItemBase* GloamRules::FindBase(FName Id)
{
	const FGloamItemBase* Found = Id.IsNone() ? nullptr : ItemBases().FindByPredicate([Id](const FGloamItemBase& Base) { return Base.Id == Id; });
	if (Found || Id.IsNone()) { return Found; }
	const FGloamItemBase* Brought = GloamErrands::OwnBase(Id);                // a few things only errands bring
	return Brought ? Brought : GloamCommissions::OwnBase(Id);                // and twelve only the powers
}

const GloamRulesInner::FAffixRow& GloamRulesInner::Affix(EGloamStat Stat)
{
	static const FAffixRow Empty;
	const TArray<FAffixRow>& Rows = GloamTablesLocal::Affixes();
	return Rows.IsValidIndex(GloamIndex(Stat)) ? Rows[GloamIndex(Stat)] : Empty;
}

const GloamRulesInner::FPowerRow& GloamRulesInner::Power(EGloamPower Which)
{
	const TArray<FPowerRow>& Rows = GloamTablesLocal::Powers();
	return Rows[Rows.IsValidIndex(GloamIndex(Which)) ? GloamIndex(Which) : 0];
}

// ---------------------------------------------------------------- Names

FText GloamRules::AttributeName(EGloamAttribute Attribute)
{
	switch (Attribute)
	{
	case EGloamAttribute::Insight: return LOCTEXT("Insight", "Insight");
	case EGloamAttribute::Vigor:   return LOCTEXT("Vigor", "Vigor");
	case EGloamAttribute::Clarity: return LOCTEXT("Clarity", "Clarity");
	case EGloamAttribute::Reflex:  return LOCTEXT("Reflex", "Reflex");
	case EGloamAttribute::Might: return LOCTEXT("Might", "Might");
	case EGloamAttribute::Spirit: return LOCTEXT("Spirit", "Spirit");
	case EGloamAttribute::Fortitude: return LOCTEXT("Fortitude", "Fortitude");
	case EGloamAttribute::Fortune: return LOCTEXT("Fortune", "Fortune");
	case EGloamAttribute::Cunning: return LOCTEXT("Cunning", "Cunning");
	case EGloamAttribute::Discipline: return LOCTEXT("Discipline", "Discipline");
	case EGloamAttribute::Agility: return LOCTEXT("Agility", "Agility");
	case EGloamAttribute::Bond: return LOCTEXT("Bond", "Bond");
	default: return FText::GetEmpty();
	}
}

FText GloamRules::AttributeBlurb(EGloamAttribute Attribute)
{
	switch (Attribute)
	{
	case EGloamAttribute::Insight: return LOCTEXT("InsightBlurb", "Each point adds 1% to the damage of everything you do.");
	case EGloamAttribute::Vigor:   return LOCTEXT("VigorBlurb", "Each point adds 4 maximum health.");
	case EGloamAttribute::Clarity: return LOCTEXT("ClarityBlurb", "Each point adds 2 to the size of your gauge. Gauges that return on their own also fill a little faster.");
	case EGloamAttribute::Reflex:  return LOCTEXT("ReflexBlurb", "Each point adds 0.1% critical chance and 0.4% Slipstep recharge.");
	case EGloamAttribute::Might: return LOCTEXT("MightBlurb", "Each point adds 0.35% weapon damage.");
	case EGloamAttribute::Spirit: return LOCTEXT("SpiritBlurb", "Each point increases gauge regeneration by 1.25%.");
	case EGloamAttribute::Fortitude: return LOCTEXT("FortitudeBlurb", "Each point adds 1 armor and increases armor by 0.25%.");
	case EGloamAttribute::Fortune: return LOCTEXT("FortuneBlurb", "Each point adds 0.5% luck when finding loot.");
	case EGloamAttribute::Cunning: return LOCTEXT("CunningBlurb", "Each point adds 0.65% critical damage.");
	case EGloamAttribute::Discipline: return LOCTEXT("DisciplineBlurb", "Each point reduces skill cooldowns by 0.16%.");
	case EGloamAttribute::Agility: return LOCTEXT("AgilityBlurb", "Each point adds 0.2% movement speed and 0.25% Slipstep recharge.");
	case EGloamAttribute::Bond: return LOCTEXT("BondBlurb", "Each point adds 0.8% power to familiars and companions.");
	default: return FText::GetEmpty();
	}
}

FText GloamRules::SlotName(EGloamSlot Slot)
{
	switch (Slot)
	{
	case EGloamSlot::Weapon:    return LOCTEXT("SlotWeapon", "Weapon");
	case EGloamSlot::Offhand:   return LOCTEXT("SlotOffhand", "Off Hand");
	case EGloamSlot::Helmet:    return LOCTEXT("SlotHelmet", "Head");
	case EGloamSlot::Chest:     return LOCTEXT("SlotChest", "Body");
	case EGloamSlot::Gloves:    return LOCTEXT("SlotGloves", "Hands");
	case EGloamSlot::Boots:     return LOCTEXT("SlotBoots", "Feet");
	case EGloamSlot::Amulet:    return LOCTEXT("SlotAmulet", "Neck");
	case EGloamSlot::RingLeft:  return LOCTEXT("SlotRingLeft", "Left Ring");
	case EGloamSlot::RingRight: return LOCTEXT("SlotRingRight", "Right Ring");
	default: return FText::GetEmpty();
	}
}

FText GloamRules::RarityName(EGloamRarity Rarity)
{
	switch (Rarity)
	{
	case EGloamRarity::Plain:   return LOCTEXT("Plain", "Plain");
	case EGloamRarity::Etched:  return LOCTEXT("Etched", "Etched");
	case EGloamRarity::Gilded:  return LOCTEXT("Gilded", "Gilded");
	case EGloamRarity::Storied: return LOCTEXT("Storied", "Storied");
	case EGloamRarity::Matched: return LOCTEXT("Matched", "Matched");
	case EGloamRarity::Moonlit: return LOCTEXT("Moonlit", "Moonlit");
	case EGloamRarity::Abyssal: return LOCTEXT("Abyssal", "Abyssal");
	default: return FText::GetEmpty();
	}
}

FText GloamRules::PowerName(EGloamPower Power)
{
	return GloamRulesInner::Power(Power).Name;
}

FText GloamRules::PowerBlurb(EGloamPower Power)
{
	return GloamRulesInner::Power(Power).Blurb;
}

FText GloamRules::TraitName(EGloamTrait Trait)
{
	switch (Trait)
	{
	case EGloamTrait::Kindled:   return LOCTEXT("Kindled", "Kindled");
	case EGloamTrait::Tidebound: return LOCTEXT("Tidebound", "Tidebound");
	case EGloamTrait::Livewired: return LOCTEXT("Livewired", "Livewired");
	case EGloamTrait::Plated:    return LOCTEXT("Plated", "Plated");
	case EGloamTrait::Twinned:   return LOCTEXT("Twinned", "Twinned");
	case EGloamTrait::Overwound: return LOCTEXT("Overwound", "Overwound");
	case EGloamTrait::Siphoning: return LOCTEXT("Siphoning", "Siphoning");
	case EGloamTrait::Shrouded:  return LOCTEXT("Shrouded", "Shrouded");
	case EGloamTrait::Magnetic:  return LOCTEXT("Magnetic", "Magnetic");
	case EGloamTrait::Brooding:  return LOCTEXT("Brooding", "Brooding");
	case EGloamTrait::Mirrored:  return LOCTEXT("Mirrored", "Mirrored");
	case EGloamTrait::Volatile:  return LOCTEXT("Volatile", "Volatile");
	case EGloamTrait::Chained:   return LOCTEXT("Chained", "Chained");
	case EGloamTrait::Homebound:    return LOCTEXT("Homebound", "Homebound");
	case EGloamTrait::Hollowbacked: return LOCTEXT("Hollowbacked", "Hollowbacked");
	case EGloamTrait::Moonlit:      return LOCTEXT("TraitMoonlit", "Moonlit");
	case EGloamTrait::Snaring:      return LOCTEXT("Snaring", "Snaring");
	case EGloamTrait::Resounding:   return LOCTEXT("Resounding", "Resounding");
	case EGloamTrait::Mourning:     return LOCTEXT("Mourning", "Mourning");
	case EGloamTrait::Changeling:   return LOCTEXT("Changeling", "Changeling");
	case EGloamTrait::Ringed:       return LOCTEXT("Ringed", "Ringed");
	default: return FText::GetEmpty();
	}
}

FText GloamRules::EventName(EGloamEvent Event)
{
	switch (Event)
	{
	case EGloamEvent::UnwoundClock:  return LOCTEXT("UnwoundClock", "Unwound Clock");
	case EGloamEvent::SealedCabinet: return LOCTEXT("SealedCabinet", "Sealed Cabinet");
	case EGloamEvent::LampVigil:     return LOCTEXT("LampVigil", "Lamp Vigil");
	case EGloamEvent::TinkersBench:  return LOCTEXT("TinkersBench", "Tinker's Bench");
	case EGloamEvent::MurkyFont:     return LOCTEXT("MurkyFont", "Murky Font");
	case EGloamEvent::Lampfail:      return LOCTEXT("Lampfail", "Lampfail");
	case EGloamEvent::TraderBarge:   return LOCTEXT("TraderBarge", "Trader's Barge");
	case EGloamEvent::BeastNest:     return LOCTEXT("BeastNest", "Beast Nest");
	case EGloamEvent::StrayLantern:  return LOCTEXT("StrayLantern", "Stray Lantern");
	case EGloamEvent::SunkenVault:   return LOCTEXT("SunkenVault", "Sunken Vault");
	case EGloamEvent::DrownedChoir:  return LOCTEXT("EventDrownedChoir", "Drowned Choir");
	case EGloamEvent::Smuggler:      return LOCTEXT("Smuggler", "Smuggler");
	case EGloamEvent::MirrorDuel:    return LOCTEXT("MirrorDuel", "Mirror Duel");
	case EGloamEvent::Cartographer:  return LOCTEXT("Cartographer", "Cartographer");
	default: return FText::GetEmpty();
	}
}

FText GloamRules::BiomeName(EGloamBiome Biome)
{
	switch (Biome)
	{
	case EGloamBiome::DrownedHalls: return LOCTEXT("DrownedHalls", "Drowned Halls");
	case EGloamBiome::KelpGardens:  return LOCTEXT("KelpGardens", "Kelp Gardens");
	case EGloamBiome::BoilerDeeps:  return LOCTEXT("BoilerDeeps", "Boiler Deeps");
	case EGloamBiome::GlassReef:    return LOCTEXT("GlassReef", "Glass Reef");
	case EGloamBiome::StarVault:    return LOCTEXT("StarVault", "Star Vault");
	case EGloamBiome::InkArchive:   return LOCTEXT("InkArchive", "Ink Archive");
	case EGloamBiome::FrostedPumps: return LOCTEXT("FrostedPumps", "Frosted Pumps");
	case EGloamBiome::Town:         return LOCTEXT("BellglassTown", "Bellglass Town");
	case EGloamBiome::Maw:          return LOCTEXT("TheSleeper", "The Sleeper");
	case EGloamBiome::Salt:         return LOCTEXT("TheSaltStair", "The Salt Stair");
	case EGloamBiome::Rootwell:     return LOCTEXT("TheRootwell", "The Rootwell");
	case EGloamBiome::AshQuay:      return LOCTEXT("RegionAshQuay", "Ash Quay");
	case EGloamBiome::PearlCourt:   return LOCTEXT("RegionPearlCourt", "Pearl Court");
	case EGloamBiome::BlackOrchard: return LOCTEXT("RegionBlackOrchard", "Black Orchard");
	case EGloamBiome::WhiteFerry:   return LOCTEXT("RegionWhiteFerry", "The White Ferry");
	case EGloamBiome::BrassAbbey:   return LOCTEXT("RegionBrassAbbey", "Brass Abbey");
	case EGloamBiome::MoonMarket:   return LOCTEXT("RegionMoonMarket", "Moon Market");
	case EGloamBiome::CoralGrave:   return LOCTEXT("RegionCoralGrave", "Coral Grave");
	case EGloamBiome::StormLoom:    return LOCTEXT("RegionStormLoom", "The Storm Loom");
	case EGloamBiome::PaleLibrary:  return LOCTEXT("RegionPaleLibrary", "The Pale Library");
	case EGloamBiome::Hive:         return LOCTEXT("RegionHive", "The Honeycomb");
	case EGloamBiome::StarPrison:   return LOCTEXT("RegionStarPrison", "Star Prison");
	case EGloamBiome::EmberMill:    return LOCTEXT("RegionEmberMill", "Ember Mill");
	case EGloamBiome::LanternFen:   return LOCTEXT("RegionLanternFen", "Lantern Fen");
	case EGloamBiome::BoneFlats:    return LOCTEXT("RegionBoneFlats", "The Bone Flats");
	case EGloamBiome::EchoWells:    return LOCTEXT("RegionEchoWells", "Echo Wells");
	case EGloamBiome::NeedleSea:    return LOCTEXT("RegionNeedleSea", "The Needle Sea");
	case EGloamBiome::TarWharf:     return LOCTEXT("RegionTarWharf", "Tar Wharf");
	case EGloamBiome::TideClock:    return LOCTEXT("RegionTideClock", "The Tide Clock");
	case EGloamBiome::LastLight:    return LOCTEXT("RegionLastLight", "Last Light");
	case EGloamBiome::SableDelta:   return LOCTEXT("RegionSableDelta", "The Sable Delta");
	case EGloamBiome::OpalMine:     return LOCTEXT("RegionOpalMine", "Opal Mine");
	case EGloamBiome::CrowsNest:    return LOCTEXT("RegionCrowsNest", "Crow's Nest");
	case EGloamBiome::VerdantEngine:return LOCTEXT("RegionVerdantEngine", "The Verdant Engine");
	case EGloamBiome::RimeTemple:   return LOCTEXT("RegionRimeTemple", "Rime Temple");
	case EGloamBiome::SunkenThrone: return LOCTEXT("RegionSunkenThrone", "The Sunken Throne");
	case EGloamBiome::WhaleRoad: return LOCTEXT("RegionWhaleRoad", "The Whale Road");
	case EGloamBiome::CopperMarsh: return LOCTEXT("RegionCopperMarsh", "The Copper Marsh");
	case EGloamBiome::MirrorDock: return LOCTEXT("RegionMirrorDock", "Mirror Dock");
	case EGloamBiome::KilnBay: return LOCTEXT("RegionKilnBay", "The Kiln Bay");
	case EGloamBiome::PoppyBanks: return LOCTEXT("RegionPoppyBanks", "The Poppy Banks");
	case EGloamBiome::CompassCourt: return LOCTEXT("RegionCompassCourt", "The Compass Court");
	case EGloamBiome::MothBelfry: return LOCTEXT("RegionMothBelfry", "The Moth Belfry");
	case EGloamBiome::CandleDrift: return LOCTEXT("RegionCandleDrift", "The Candle Drift");
	case EGloamBiome::JettyNine: return LOCTEXT("RegionJettyNine", "Jetty Nine");
	case EGloamBiome::EelRun: return LOCTEXT("RegionEelRun", "The Eel Run");
	case EGloamBiome::LilySteps: return LOCTEXT("RegionLilySteps", "The Lily Steps");
	case EGloamBiome::Sundial: return LOCTEXT("RegionSundial", "The Drowned Sundial");
	case EGloamBiome::MarbleBaths: return LOCTEXT("RegionMarbleBaths", "The Marble Baths");
	case EGloamBiome::GullRookery: return LOCTEXT("RegionGullRookery", "The Gull Rookery");
	case EGloamBiome::Fumarole: return LOCTEXT("RegionFumarole", "The Fumarole");
	case EGloamBiome::SpindleWood: return LOCTEXT("RegionSpindleWood", "The Spindle Wood");
	case EGloamBiome::RubyFissure: return LOCTEXT("RegionRubyFissure", "The Ruby Fissure");
	case EGloamBiome::PaperFleet: return LOCTEXT("RegionPaperFleet", "The Paper Fleet");
	case EGloamBiome::Cistern: return LOCTEXT("RegionCistern", "The Hanging Cistern");
	case EGloamBiome::CoralKilns: return LOCTEXT("RegionCoralKilns", "The Coral Kilns");
	case EGloamBiome::ReefHunt: return LOCTEXT("RegionReefHunt", "The Reef Hunt");
	case EGloamBiome::WindFarm: return LOCTEXT("RegionWindFarm", "The Sea Fans");
	case EGloamBiome::UrchinBed: return LOCTEXT("RegionUrchinBed", "The Urchin Bed");
	case EGloamBiome::AmberWake: return LOCTEXT("RegionAmberWake", "The Amber Wake");
	case EGloamBiome::ChalkMaze: return LOCTEXT("RegionChalkMaze", "The Chalk Maze");
	case EGloamBiome::MoonPool: return LOCTEXT("RegionMoonPool", "The Moon Pool");
	case EGloamBiome::PumiceReach: return LOCTEXT("RegionPumiceReach", "The Pumice Reach");
	case EGloamBiome::DyeWorks: return LOCTEXT("RegionDyeWorks", "The Dye Works");
	case EGloamBiome::SwordGarden: return LOCTEXT("RegionSwordGarden", "The Sword Garden");
	case EGloamBiome::Icebreaker: return LOCTEXT("RegionIcebreaker", "The Icebreaker");
	case EGloamBiome::ConchHall: return LOCTEXT("RegionConchHall", "Conch Hall");
	case EGloamBiome::SharkTeeth: return LOCTEXT("RegionSharkTeeth", "The Shark Teeth");
	case EGloamBiome::OysterBanks: return LOCTEXT("RegionOysterBanks", "The Oyster Banks");
	case EGloamBiome::ThunderHead: return LOCTEXT("RegionThunderHead", "The Thunderhead");
	case EGloamBiome::GlassComet: return LOCTEXT("RegionGlassComet", "The Glass Comet");
	case EGloamBiome::WorldAnchor: return LOCTEXT("RegionWorldAnchor", "The World Anchor");
	default: return FText::GetEmpty();
	}
}

FText GloamRules::BountyLine(const FGloamBountyState& Bounty)
{
	FText Goal;
	switch (Bounty.Kind)
	{
	case EGloamBounty::FellFoes:     Goal = FText::Format(LOCTEXT("BountyFoes", "Fell {0} {0}|plural(one=foe,other=foes)"), Bounty.Need); break;
	case EGloamBounty::FellElites:   Goal = FText::Format(LOCTEXT("BountyElites", "Fell {0} {0}|plural(one=elite,other=elites)"), Bounty.Need); break;
	case EGloamBounty::SmashThings:  Goal = FText::Format(LOCTEXT("BountySmash", "Smash {0} {0}|plural(one=thing,other=things)"), Bounty.Need); break;
	case EGloamBounty::OpenChests:   Goal = FText::Format(LOCTEXT("BountyChests", "Open {0} {0}|plural(one=chest,other=chests)"), Bounty.Need); break;
	case EGloamBounty::BeastHunt:    Goal = LOCTEXT("BountyBeast", "Hunt down the marked beast"); break;
	case EGloamBounty::SwiftDescent: Goal = LOCTEXT("BountySwift", "Reach the hatch in time"); break;
	default: return FText::GetEmpty();
	}
	if (Bounty.bDone)
	{
		return FText::Format(LOCTEXT("BountyDone", "{0}: done"), Goal);
	}
	if (Bounty.bFailed)
	{
		return FText::Format(LOCTEXT("BountyFailed", "{0}: too late"), Goal);
	}
	if (Bounty.Kind == EGloamBounty::SwiftDescent)
	{
		const int32 Left = FMath::CeilToInt32(FMath::Clamp(Bounty.SecondsLeft, 0.f, 3599.f));
		return FText::Format(LOCTEXT("BountyTime", "{0}: {1}"), Goal, FText::AsCultureInvariant(FString::Printf(TEXT("%d:%02d"), Left / 60, Left % 60)));
	}
	// A single quarry needs no count.
	return Bounty.Need > 1 ? FText::Format(LOCTEXT("BountyCount", "{0}: {1}"), Goal, FMath::Clamp(Bounty.Have, 0, Bounty.Need)) : Goal;
}

// ---------------------------------------------------------------- Classes

const FGloamClassInfo& GloamRules::Class(EGloamHeroClass Which)
{
	static const FGloamClassInfo Empty;
	static const TArray<FGloamClassInfo> Rows = []()
	{
		TArray<FGloamClassInfo> R;
		R.SetNum(GloamCount<EGloamHeroClass>());
		const auto Fill = [&R](EGloamHeroClass Who, const TCHAR* StartWeapon, const TCHAR* BodyMesh, float BaseHealth, float PerLevel, float Speed)
			-> FGloamClassInfo&
		{
			FGloamClassInfo& Row = R[GloamIndex(Who)];
			Row.HeroClass = Who;
			Row.StartWeapon = FName(StartWeapon);
			Row.BodyMesh = FName(BodyMesh);
			Row.BaseHealth = BaseHealth;
			Row.HealthPerLevel = PerLevel;
			Row.MoveSpeed = Speed;
			// The spells of a class are its rows of the spell table, in order of unlocking. The first is the basic attack.
			int32 Slot = 0;
			for (int32 Index = 1; Index < GloamCount<EGloamSpell>() && Slot < GloamConst::ClassSpellCount; ++Index)
			{
				const FGloamSpellInfo& Info = Spell(static_cast<EGloamSpell>(Index));
				if (Info.HeroClass == Who)
				{
					Row.Spells[Slot++] = Info.Spell;
				}
			}
			return Row;
		};

		FGloamClassInfo& Wizard = Fill(EGloamHeroClass::Wizard, TEXT("Lampstaff"), TEXT("SK_Wizard"), 80.f, 8.f, 520.f);
		Wizard.Name = LOCTEXT("ClassWizard", "The Wizard");
		Wizard.Blurb = LOCTEXT("ClassWizardBlurb", "Bends lamplight, glass and cold water from a safe distance. Hits hard and wide, and breaks easily.");
		Wizard.GaugeName = LOCTEXT("GaugeMana", "Mana");
		Wizard.GaugeColour = FLinearColor(0.20f, 0.40f, 0.95f);

		FGloamClassInfo& Bellwarden = Fill(EGloamHeroClass::Bellwarden, TEXT("ClapperMaul"), TEXT("SK_Bellwarden"), 120.f, 12.f, 500.f);
		Bellwarden.Name = LOCTEXT("ClassBellwarden", "The Bellwarden");
		Bellwarden.Blurb = LOCTEXT("ClassBellwardenBlurb",
			"Keeper of the drowned bells, in heavy diving brass. Wades in with a great maul, builds Pressure with every blow and lets it out all at once.");
		Bellwarden.GaugeName = LOCTEXT("GaugePressure", "Pressure");
		Bellwarden.GaugeColour = FLinearColor(0.95f, 0.50f, 0.12f);
		Bellwarden.bGaugeStartsEmpty = true;

		FGloamClassInfo& Harrier = Fill(EGloamHeroClass::Harrier, TEXT("ReelBow"), TEXT("SK_Harrier"), 88.f, 9.f, 555.f);
		Harrier.Name = LOCTEXT("ClassHarrier", "The Harrier");
		Harrier.Blurb = LOCTEXT("ClassHarrierBlurb",
			"Hunter of the flooded halls, with a barbed reel bow and a hound at heel. Quick on the feet, clever with snares, never alone.");
		Harrier.GaugeName = LOCTEXT("GaugeFocus", "Focus");
		Harrier.GaugeColour = FLinearColor(0.35f, 0.85f, 0.40f);

		FGloamClassInfo& Wickblade = Fill(EGloamHeroClass::Wickblade, TEXT("WickKnives"), TEXT("SK_Wickblade"), 92.f, 9.f, 575.f);
		Wickblade.Name = LOCTEXT("ClassWickblade", "The Wickblade");
		Wickblade.Blurb = LOCTEXT("ClassWickbladeBlurb",
			"A lamp thief with two hooked knives whose edges burn. Never does the same thing twice running: Flow builds with every change of skill, and every point of it cuts deeper.");
		Wickblade.GaugeName = LOCTEXT("GaugeFlow", "Flow");
		Wickblade.GaugeColour = FLinearColor(0.95f, 0.28f, 0.45f);
		Wickblade.bGaugeStartsEmpty = true;

		FGloamClassInfo& Clockwright = Fill(EGloamHeroClass::Clockwright, TEXT("WindingKey"), TEXT("SK_Clockwright"), 95.f, 10.f, 510.f);
		Clockwright.Name = LOCTEXT("ClassClockwright", "The Clockwright");
		Clockwright.Blurb = LOCTEXT("ClassClockwrightBlurb",
			"A repairer of the great orrery who lets small machines do the fighting. Up to six at once; the oldest folds up first. Choose the ground, wind them up, stand behind them.");
		Clockwright.GaugeName = LOCTEXT("GaugeTension", "Tension");
		Clockwright.GaugeColour = FLinearColor(0.92f, 0.78f, 0.28f);

		FGloamClassInfo& Tidecaller = Fill(EGloamHeroClass::Tidecaller, TEXT("SaltCrook"), TEXT("SK_Tidecaller"), 84.f, 8.5f, 525.f);
		Tidecaller.Name = LOCTEXT("ClassTidecaller", "The Tidecaller");
		Tidecaller.Blurb = LOCTEXT("ClassTidecallerBlurb",
			"Cast from a distance and pull a shoal into one place. Each third Tide spell calls a second wave for free.");
		Tidecaller.GaugeName = LOCTEXT("GaugeTide", "Tide");
		Tidecaller.GaugeColour = FLinearColor(0.12f, 0.84f, 0.87f);

		FGloamClassInfo& Ashsmith = Fill(EGloamHeroClass::Ashsmith, TEXT("AnvilHammer"), TEXT("SK_Ashsmith"), 116.f, 11.5f, 505.f);
		Ashsmith.Name = LOCTEXT("ClassAshsmith", "The Ashsmith");
		Ashsmith.Blurb = LOCTEXT("ClassAshsmithBlurb",
			"Swing a forge hammer through a crowd. Scorch foes with Heat, then quench them in steam. Each foe hit with the hammer stokes your fire.");
		Ashsmith.GaugeName = LOCTEXT("GaugeHeat", "Heat");
		Ashsmith.GaugeColour = FLinearColor(1.f, 0.36f, 0.08f);

		FGloamClassInfo& Thornkeeper = Fill(EGloamHeroClass::Thornkeeper, TEXT("BriarBow"), TEXT("SK_Thornkeeper"), 90.f, 9.f, 550.f);
		Thornkeeper.Name = LOCTEXT("ClassThornkeeper", "The Thornkeeper");
		Thornkeeper.Blurb = LOCTEXT("ClassThornkeeperBlurb",
			"Sow seeds with a bow. Grow thorns underfoot, then burst the seeds on trapped foes. Keep moving as the garden grows.");
		Thornkeeper.GaugeName = LOCTEXT("GaugeSap", "Sap");
		Thornkeeper.GaugeColour = FLinearColor(0.57f, 0.86f, 0.21f);

		FGloamClassInfo& Stormrunner = Fill(EGloamHeroClass::Stormrunner, TEXT("ArcKnives"), TEXT("SK_Stormrunner"), 94.f, 9.f, 585.f);
		Stormrunner.Name = LOCTEXT("ClassStormrunner", "The Stormrunner");
		Stormrunner.Blurb = LOCTEXT("ClassStormrunnerBlurb",
			"Run to build Charge. Cut close with two knives, dash through a line of foes and leap from one spark to the next.");
		Stormrunner.GaugeName = LOCTEXT("GaugeCharge", "Charge");
		Stormrunner.GaugeColour = FLinearColor(0.36f, 0.67f, 1.f);

		FGloamClassInfo& Gravebinder = Fill(EGloamHeroClass::Gravebinder, TEXT("MourningStaff"), TEXT("SK_Gravebinder"), 82.f, 8.f, 515.f);
		Gravebinder.Name = LOCTEXT("ClassGravebinder", "The Gravebinder");
		Gravebinder.Blurb = LOCTEXT("ClassGravebinderBlurb",
			"Call the drowned to your side. Every fallen foe leaves a soul. Bind up to five, then spend them to strengthen the next rite.");
		Gravebinder.GaugeName = LOCTEXT("GaugeVigil", "Vigil");
		Gravebinder.GaugeColour = FLinearColor(0.79f, 0.43f, 1.f);

		for (const GloamReach::FCrew& C : GloamReach::Crews())
		{
			FGloamClassInfo& NewHero = Fill(C.Hero,C.Gear[0],C.Body,C.Health,C.Growth,C.Pace);
			NewHero.Name = FText::FromString(C.Title);
			NewHero.Blurb = FText::FromString(FString(C.Tagline) + TEXT(". ") + C.Trait);
			NewHero.GaugeName = FText::FromString(C.Gauge);
			NewHero.GaugeColour = C.Tint;
		}
		return R;
	}();
	return Rows.IsValidIndex(GloamIndex(Which)) ? Rows[GloamIndex(Which)] : Empty;
}

#undef LOCTEXT_NAMESPACE
