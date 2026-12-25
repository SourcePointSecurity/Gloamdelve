#include "Rules/GloamPathsWright.h"

#include "GloamRules.h"

#define LOCTEXT_NAMESPACE "GloamPathsWright"

namespace GloamPathsWrightLocal
{
	// How many times something happens that starts at First and comes every so often, up to and with End.
	int32 CountOf(float First, float Every, float End)
	{
		return End + 1.e-4f < First ? 0 : 1 + FMath::FloorToInt32((End + 1.e-4f - First) / FMath::Max(Every, 0.01f));
	}

	constexpr float Window = 10.f;
	constexpr float PassesInOldSky = 6.3f;      // how often a foe is struck in the eight seconds of the old orrery, over its three rings
	constexpr float OldFall = 2.5f / 0.9f;      // rank 10, in D of a pass

	float OneHit(EGloamSpell Spell, int32 Rank)
	{
		return GloamRules::SpellNumbers(Spell, Rank).Damage;
	}
	// What one old turret does in a second, with both barrels. It stands for "a machine" everywhere below.
	float Turret(int32 Rank)
	{
		return 4.f * OneHit(EGloamSpell::SpitterTurret, Rank);
	}
	int32 OldRivets()
	{
		return CountOf(0.06f, 0.36f, Window);
	}
	float OldRivet(int32 Rank)                  // ten seconds against one foe
	{
		const int32 Shots = OldRivets();
		return (Shots + (Shots / 3) / 0.95f) * OneHit(EGloamSpell::RivetShot, Rank);
	}
	float OldMice(int32 Rank)
	{
		return 10.f * (Rank >= 10 ? 1.9f : 1.f) * OneHit(EGloamSpell::ClockworkMice, Rank);
	}
}

void GloamPathsWright::AddRows(TArray<FGloamPathInfo>& Rows)
{
	// The numbers of a row stay at one: the behaviour takes its shares from this file, not from the shared arithmetic.
	const auto Put = [&Rows](EGloamSpell Spell, int32 Path, const TCHAR* Id, const FText& Name, const FText& Blurb)
	{
		FGloamPathInfo& Row = Rows.AddDefaulted_GetRef();
		Row.Spell = Spell;
		Row.Path = Path;
		Row.Id = FName(Id);
		Row.Name = Name;
		Row.Blurb = Blurb;
	};
	Put(EGloamSpell::RivetShot, 1, TEXT("SignalRivet"), LOCTEXT("SignalRivet", "Signal Rivet"),
		LOCTEXT("SignalRivetBlurb", "Your rivet shows the machines where to shoot. They turn to the marked foe, reach further for it and hurt it more. The rivet itself is weaker."));
	Put(EGloamSpell::RivetShot, 2, TEXT("HotHandful"), LOCTEXT("HotHandful", "Hot Handful"),
		LOCTEXT("HotHandfulBlurb", "A handful of hot rivets at short range. A machine they hit works faster for a moment."));
	Put(EGloamSpell::SpitterTurret, 1, TEXT("ShoulderTurret"), LOCTEXT("ShoulderTurret", "Shoulder Turret"),
		LOCTEXT("ShoulderTurretBlurb", "The turret rides on your back and shoots where you look. There is only one, and it is a strong one."));
	Put(EGloamSpell::SpitterTurret, 2, TEXT("Mortar"), LOCTEXT("Mortar", "Mortar"),
		LOCTEXT("MortarBlurb", "A squat gun that throws shells over everything, far and slowly. It cannot hit close by. Two at most."));
	Put(EGloamSpell::ClockworkMice, 1, TEXT("Gnawers"), LOCTEXT("Gnawers", "Gnawers"),
		LOCTEXT("GnawersBlurb", "The mice do not burst. They hang on and gnaw, and each one slows its foe. When it falls they run to the next."));
	Put(EGloamSpell::ClockworkMice, 2, TEXT("Parade"), LOCTEXT("Parade", "Parade"),
		LOCTEXT("ParadeBlurb", "The mice wait in a ring until somebody comes, and then they run and burst."));
	Put(EGloamSpell::CoilPost, 1, TEXT("LiveBelt"), LOCTEXT("LiveBelt", "Live Belt"),
		LOCTEXT("LiveBeltBlurb", "The arc runs from the post to you. Walk, and it sweeps over the floor. Two posts at a time can hold you."));
	Put(EGloamSpell::CoilPost, 2, TEXT("StormJar"), LOCTEXT("StormJar", "Storm Jar"),
		LOCTEXT("StormJarBlurb", "The post fills like a jar for seven seconds. Press again, and all posts let go at once. Lightning close by fills them faster."));
	Put(EGloamSpell::Overwind, 1, TEXT("GreatTurn"), LOCTEXT("GreatTurn", "One Great Turn"),
		LOCTEXT("GreatTurnBlurb", "Wind the machine you look at until it breaks. It works like three, and then it is gone in a bang."));
	Put(EGloamSpell::Overwind, 2, TEXT("WindTheMaker"), LOCTEXT("WindTheMaker", "Wind the Maker"),
		LOCTEXT("WindTheMakerBlurb", "The machines rest, and you take their pace. The more of them rest, the harder you hit. Their time does not run meanwhile."));
	Put(EGloamSpell::WalkingEngine, 1, TEXT("StandingGuard"), LOCTEXT("StandingGuard", "Standing Guard"),
		LOCTEXT("StandingGuardBlurb", "The engine puts itself between you and harm. While it is near it takes a third of what hits you."));
	Put(EGloamSpell::WalkingEngine, 2, TEXT("WoundToRun"), LOCTEXT("WoundToRun", "Wound to Run"),
		LOCTEXT("WoundToRunBlurb", "Press again and the engine runs them over, where you aim. Each run costs a little Tension."));
	Put(EGloamSpell::MagnetCrank, 1, TEXT("TurnedPole"), LOCTEXT("TurnedPole", "Turned Pole"),
		LOCTEXT("TurnedPoleBlurb", "The magnet pushes. Walkers are held off, shots grow slow, and who stands at a wall is pressed against it."));
	Put(EGloamSpell::MagnetCrank, 2, TEXT("HeartOfIron"), LOCTEXT("HeartOfIron", "Heart of Iron"),
		LOCTEXT("HeartOfIronBlurb", "The magnet sits in a foe. Your rivets bend to it, machines hurt it more, and it drags small foes to itself."));
	Put(EGloamSpell::GreatOrrery, 1, TEXT("FixedSky"), LOCTEXT("FixedSky", "Fixed Sky"),
		LOCTEXT("FixedSkyBlurb", "The great orrery stands over one place and does not follow you. Machines under it work faster."));
	Put(EGloamSpell::GreatOrrery, 2, TEXT("ThrownPlanets"), LOCTEXT("ThrownPlanets", "Thrown Planets"),
		LOCTEXT("ThrownPlanetsBlurb", "Press again to throw your planets, one by one, where you aim. Those you keep go on circling."));
}

const TArray<EGloamSpell>& GloamPathsWright::Skills()
{
	static const TArray<EGloamSpell> Those = { EGloamSpell::RivetShot, EGloamSpell::SpitterTurret, EGloamSpell::ClockworkMice, EGloamSpell::CoilPost,
		EGloamSpell::Overwind, EGloamSpell::WalkingEngine, EGloamSpell::MagnetCrank, EGloamSpell::GreatOrrery };
	return Those;
}

const TCHAR* GloamPathsWright::CaseOf(EGloamSpell Spell, int32 Path, bool bGood)
{
	const bool bFirst = Path == 1;
	switch (Spell)
	{
	case EGloamSpell::RivetShot:
		return bFirst ? (bGood ? TEXT("one foe, three turrets at work") : TEXT("one foe, no machines"))
			: (bGood ? TEXT("one foe close by, a turret among the rivets") : TEXT("one foe at four meters, half of them pass by"));
	case EGloamSpell::SpitterTurret:
		return bFirst ? (bGood ? TEXT("one foe that you look at") : TEXT("you look away a third of the time"))
			: (bGood ? TEXT("two foes side by side") : TEXT("one foe"));
	case EGloamSpell::ClockworkMice:
		return bFirst ? (bGood ? TEXT("one large foe") : TEXT("two foes side by side"))
			: (bGood ? TEXT("foes come as soon as they lie there") : TEXT("four of ten mice never run"));
	case EGloamSpell::CoilPost:
		return bFirst ? (bGood ? TEXT("two posts stand, a line lies on the foe") : TEXT("the line lies on it half of the time"))
			: (bGood ? TEXT("set off when full") : TEXT("set off after four seconds"));
	case EGloamSpell::Overwind:
		return bFirst ? (bGood ? TEXT("two turrets, one of them nearly run down") : TEXT("four turrets with time left"))
			: (bGood ? TEXT("three turrets rest, rivets and mice") : TEXT("six turrets rest"));
	case EGloamSpell::WalkingEngine:
		return bFirst ? (bGood ? TEXT("one foe beside you") : TEXT("it is on its way for two fifths of the time"))
			: (bGood ? TEXT("one foe, each run meets it") : TEXT("every second run misses"));
	case EGloamSpell::MagnetCrank:
		return bFirst ? (bGood ? TEXT("one foe at a wall") : TEXT("one foe in the open"))
			: (bGood ? TEXT("one foe, a turret shoots at it") : TEXT("two small foes, no machines"));
	case EGloamSpell::GreatOrrery:
		return bFirst ? (bGood ? TEXT("one foe, a turret stands under it") : TEXT("one foe, no machines"))
			: (bGood ? TEXT("they circle first, and all throws land") : TEXT("two throws miss"));
	default:
		return TEXT("");
	}
}

GloamPathsWright::FBout GloamPathsWright::Bout(EGloamSpell Spell, int32 Path, int32 Rank, bool bGood)
{
	using namespace GloamPathsWrightLocal;
	const int32 K = FMath::Clamp(Rank - GloamPaths::FirstRank, 0, MostGrowth);
	const bool bTen = Rank >= 10;
	const bool bFirst = Path == 1;
	const float D = OneHit(Spell, Rank);
	const float Gun = Turret(Rank);
	FBout Out;
	switch (Spell)
	{
	case EGloamSpell::RivetShot:
	{
		// Rank 10 of the old skill: every fourth rivet that hits winds a machine for three seconds, 30% faster.
		const int32 Shots = OldRivets();
		const auto Winds = [bTen, Gun, Shots](int32 Machines) { return bTen ? 0.3f * Gun * FMath::Min((Shots / 4) * 3.f, Window * Machines) : 0.f; };
		if (bFirst)
		{
			const float More = bGood ? Winds(3) : 0.f;
			Out.Old = OldRivet(Rank) + More;
			Out.Now = (SignalShare * Shots + (Shots / 3) / 0.95f) * D + More + (bGood ? 3.f * Window * Gun * SignalHarm(K) : 0.f);
		}
		else
		{
			Out.Old = OldRivet(Rank) + (bGood ? Winds(1) : 0.f);
			Out.Now = Shots * HandfulRivets * (bGood ? 1.f : 0.5f) * HandfulShare(K) * D + (bGood ? Window * (HandfulWind - 1.f) * Gun : 0.f);
		}
		break;
	}
	case EGloamSpell::SpitterTurret:
		// Two casts in ten seconds, five apart. 0.54: lead, rising and the first shot.
		Out.Old = 2.f * D * (CountOf(0.54f, 0.5f, Window) + CountOf(5.68f, 0.5f, Window));
		if (bFirst)
		{
			const int32 Shots = CountOf(0.44f, ShoulderEvery, Window);
			Out.Now = ShoulderShare(K) * D * (Shots + Shots / 2) * (bGood ? 1.f : 2.f / 3.f);
		}
		else
		{
			const int32 Shells = CountOf(0.64f + MortarFlight, MortarEvery, Window) + CountOf(5.78f + MortarFlight, MortarEvery, Window);
			Out.Now = Shells * (MortarShare(K) + MortarFire * MortarFireSeconds / 0.5f) * D * (bGood ? 2.f : 1.f);
		}
		break;
	case EGloamSpell::ClockworkMice:
		// Ten mice in two casts. Embers of rank 10: six times 0.15.
		if (bFirst)
		{
			const int32 Bites = 5 * (12 + CountOf(7.3f, GnawEvery, Window));
			const float Bang = bTen ? 5.f * GnawBurst : 0.f;    // only those of the first cast are done by then
			Out.Old = OldMice(Rank) * (bGood ? 1.f : 2.f);
			Out.Now = (GnawShare(K) * Bites + Bang * (bGood ? 1.f : 2.f)) * D;
		}
		else
		{
			Out.Old = OldMice(Rank);
			Out.Now = 10.f * (ParadeShare(K) + (bTen ? 0.9f : 0.f)) * D * (bGood ? 1.f : 0.6f);
		}
		break;
	case EGloamSpell::CoilPost:
		Out.Old = CountOf(0.15f, 0.8f, Window) * D;             // two posts stand already
		if (bFirst)
		{
			Out.Now = CountOf(0.13f, BeltEvery, Window) * BeltShare(K) * D * (bGood ? 1.f : 0.5f);
		}
		else
		{
			Out.Now = Window / 8.13f * JarShare(bGood ? JarFull : 4.f, K) * (bTen ? 1.f + JarAgain : 1.f) * D;
		}
		break;
	case EGloamSpell::Overwind:
	{
		const FGloamSpellNumbers Row = GloamRules::SpellNumbers(Spell, Rank);
		const float Rest = Window - 0.16f;
		const float Each = 0.6f * Gun * FMath::Min(Row.Seconds, Rest);           // what the old one adds for each machine
		const float Bursts = bTen ? Row.Damage : 0.f;
		if (bFirst)
		{
			const float Time = TurnSeconds + TurnEach * K;
			const float After = FMath::Max(Rest - Time, 0.f);
			if (bGood)
			{
				// The old one mends the machine that was running down, so it works on; the new one takes it with a bang.
				Out.Old = 2.f * Each + Gun * Rest + Bursts;
				Out.Now = TurnRate * Gun * Time + TurnBang(K) + (bTen ? Gun * After : 0.f);
			}
			else
			{
				Out.Old = 4.f * Each + Bursts;
				Out.Now = (TurnRate - 1.f) * Gun * Time + TurnBang(K) - (bTen ? 0.f : Gun * After);
			}
		}
		else
		{
			// What the machines do not do while they rest they do later, for their time stands still. So it is not counted against it.
			const int32 Machines = bGood ? 3 : 6;
			const float Time = MakerSeconds + MakerEach * K;
			const float Harm = 1.f + MakerHarm * Machines;
			Out.Old = Machines * Each + Bursts;
			Out.Now = (OldRivet(Rank) * (MakerCast * Harm - 1.f) + OldMice(Rank) * (Harm - 1.f)) / Window * Time
				+ (bTen ? Machines * Gun * (WakeRate - 1.f) * FMath::Clamp(Rest - Time, 0.f, WakeSeconds) : 0.f);
		}
		break;
	}
	case EGloamSpell::WalkingEngine:
	{
		constexpr float Blows = 11.f;                           // of the old engine in ten seconds, every third one a stomp
		Out.Old = Blows * D;
		Out.Now = bFirst ? Blows * GuardShare * D * (bGood ? 1.f : 0.6f)
			: ((bGood ? 4.f : 2.f) * RunShare(K) + 6.5f * RunBlow) * D;
		break;
	}
	case EGloamSpell::MagnetCrank:
	{
		const float OldPulls = 5.f + (bTen ? 2.5f : 0.f);
		const float Time = bFirst ? PoleSeconds + PoleEach * K : HeartSeconds + HeartEach * K;
		const int32 Beats = CountOf(0.f, 0.5f, Time - 0.001f);
		if (bFirst)
		{
			Out.Old = OldPulls * D;
			Out.Now = ((bGood ? PoleWall : PoleOpen) * Beats + (bTen ? PoleLast : 0.f)) * D;
		}
		else
		{
			const float Host = HeartShare * Beats + (bTen ? HeartLast : 0.f);
			Out.Old = OldPulls * D * (bGood ? 1.f : 2.f);
			Out.Now = bGood ? Host * D + HeartHarm * Gun * Time : (Host + HeartNear * Beats) * D;
		}
		break;
	}
	case EGloamSpell::GreatOrrery:
		Out.Old = (PassesInOldSky + (bTen ? OldFall : 0.f)) * D;
		if (bFirst)
		{
			const float Time = SkySeconds + SkyEach * K;
			Out.Now = (PassesInOldSky / 8.f * Time * SkyShare + (bTen ? SkyFall : 0.f)) * D + (bGood ? (SkyRate - 1.f) * Gun * Time : 0.f);
		}
		else
		{
			const float Throws = (bTen ? 4.f + ThrowLast : 5.f) - (bGood ? 0.f : 2.f);
			Out.Now = (PassesInOldSky * ThrownShare + Throws * ThrowShare(K)) * D;
		}
		break;
	default:
		break;
	}
	return Out;
}

#undef LOCTEXT_NAMESPACE
