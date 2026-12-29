#pragma once

#include "GloamTypes.h"

namespace GloamOuterFoes
{
	enum EAttack : int32
	{
		Wait, Scatter, Mortar, Spines, Sting, SweepOar, FreezeWake, Rally, TossCoins,
		Discharge, ArcJump, Fold, ReturnLeaf, Thrust, Joust, Drain, PitchPool,
		Slipstream, SiltScreen, JewelVice, CrystalFork, CablePull, SquallFan,
		SawRoll, RootShear, ColdPsalm, RimeSeal, ShieldDrive, SpearTriplet,
		Breach, BurstPlate, MossPound, SeedBeds, Underfire, SlagSpit,
		StarReturn, MidnightDive, InkWake, SpiralJet, CallToArms, ChorusFall,
		BaleenFlight, IvorySpray, PennyCrush, CopperSpit, LookingGlass, OarRecall,
		KilnHiss, BiscuitRoll, CrimsonSip, RedDust, NeedleBuckler, DuelistFoil,
		SoftChime, WingDust, TaperDrip, VotiveStars, WinchCrush, ReturnHook,
		CellSkip, DynamoPair, TongueSnare, ReedVault, HaloGuard, DuneRoll,
		FoamBubble, SoapSplash, GullSwoop, FeatherDart, VentKick, SulfurSpit,
		CorkscrewVice, PineRake, BoreThrough, RubySplinters, PaperFold, SwiftReturn,
		ClaySweep, PotDrop, ForgeVice, AnvilSparks, CastMesh, KeelBash,
		SailDive, GustRibbon, ThornBurst, BlackBarbs, AmberDart, ResinVolley,
		ChalkRoll, BoneDust, MoonSip, NightScales, IslandShell, PumicePounce,
		IndigoDrain, DyeJet, SickleCut, ReedSpring, FloeSlide, OtterSplash,
		ShellHymn, TrumpetFan, FangSnap, SawFin, PearlMantle, CageProngs,
		SkyDrive, RaisedRod, MeteorDive, CometTrail, ChainSlam, ShacklePull,
		HoundPounce, SootBite, BudCloud, BriarSoothe, GravePlunge, IvoryTines,
		PrismBars, CellSeal, NeedleSting, RiggingNet, RoyalFavour, CourtIce,
		SextantBite, BlueScales, MagnetFang, RibbonLeap, TuskLunge, IvoryFork,
		StarHymn, OrbitalRays, HeldStone, DrawSword, AnchorHymn, SunPinions,
		AttackCount
	};
	struct FPlan
	{
		EAttack Id = Wait;
		float Warning = 0.f;
		float Span = 0.f;
		float Rest = 0.f;
		float Radius = 0.f;
		float Range = 0.f;
		bool bMelee = false;
	};
	// Profile is constant from the plan through to the hit. The same marks drive both.
	enum class EMark : uint8 { Self, Target, Rush, Jump, Fan, Fork, Line, Pair, Pinch, Arch };
	// Movement and support happen only after committing to the announced strike.
	enum class EFollow : uint8 { None, Sidestep, Withdraw, Return, Open, Brace, Roll, Pool, Burrow, Mend, Haste, Siphon };
	struct FPattern
	{
		FPlan Plan;
		EMark Shape;
		EGloamElement Element;
		EGloamCue Cue;
		float Share;
		float Push;
		int32 Shots;
		float Spread;
		float Speed;
		EFollow Follow = EFollow::None;
	};

	// Read from the same immutable pattern as the warning. Both the actor and
	// the frame-stepped tests use these durations after a committed wind-up.
	constexpr float RecoverySeconds(const FPattern& Form)
	{
		if (Form.Follow == EFollow::Brace) { return 1.05f; }
		if (Form.Follow == EFollow::Roll || Form.Follow == EFollow::Open) { return 0.92f; }
		return 0.62f;
	}
	constexpr float RallyCooldown(const FPattern& Form)
	{
		if (Form.Follow == EFollow::Mend) { return 10.5f; }
		if (Form.Follow == EFollow::Haste) { return 8.75f; }
		return 0.f;
	}
	constexpr float ExposedSeconds(const FPattern& Form)
	{
		if (Form.Follow == EFollow::Brace) { return 1.75f; }
		if (Form.Follow == EFollow::Roll || Form.Follow == EFollow::Open) { return 1.46f; }
		return 0.f;
	}
	constexpr bool IsSeaFoe(EGloamFoeKind Kind)
	{
		return Kind >= EGloamFoeKind::BonePilot && Kind <= EGloamFoeKind::AnchorSeraph;
	}
	constexpr bool IsSeaAttack(int32 Id) { return Id >= BaleenFlight && Id < AttackCount; }
	const FPattern* Pattern(int32 Attack);
	FPlan PickDeep(EGloamFoeKind Kind, float Distance, bool bSecond, bool bCanRally);
	FPlan Pick(EGloamFoeKind Kind, float Distance, bool bClear, bool bSecond, bool bCanRally);
}
