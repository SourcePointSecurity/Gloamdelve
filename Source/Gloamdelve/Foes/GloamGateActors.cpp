#include "GloamGateActors.h"

#include "GloamBrain.h"
#include "Gloamdelve.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamGatekeepers.h"
#include "GloamKeeperMotion.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"

namespace GloamGateActorsLocal
{
	EGloamCue Voice(int32 Move)
	{
		using namespace GloamBossMove;
		switch (Move)
		{
		case AnchorFall: return EGloamCue::AnchorThrow;
		case SilkCradle: return EGloamCue::SnareSet;
		case FerryWake: return EGloamCue::BargeHorn;
		case Counterweight: return EGloamCue::TraderBell;
		case BoneChoir: return EGloamCue::DeepToll;
		case Shuttle: return EGloamCue::CoilHum;
		case Blotter: return EGloamCue::PageRustle;
		case BroodCells: return EGloamCue::BudOpen;
		case LockChain: return EGloamCue::MagnetPull;
		case FenLures: return EGloamCue::WispChime;
		case Stampede: return EGloamCue::ChargeRush;
		case Undertone: return EGloamCue::BellSlam;
		case SpearDive: return EGloamCue::GullCry;
		case BlackFleet: return EGloamCue::OilPour;
		case BlackNoon: return EGloamCue::OmenToll;
		case ColourTide: return EGloamCue::GreatBreath;
		case InkSpill: return EGloamCue::WaterDrain;
		case DiamondCut: return EGloamCue::WorkDig;
		case RopeStorm: return EGloamCue::WindGust;
		case LogSaw: return EGloamCue::FanStart;
		case IncenseTrail: return EGloamCue::GroundFreeze;
		case ImperialTide: return EGloamCue::WaterRise;
		case Descent: return EGloamCue::Plunge;
		case AntlerLock: return EGloamCue::RootCreak;
		case KilnBlast: return EGloamCue::FurnaceLight;
		case TwinClaws: return EGloamCue::SnareSnap;
		case HalfMoon: return EGloamCue::KnifeCross;
		case CrossHatch: return EGloamCue::MapTurn;
		case PressureLeak: return EGloamCue::IceCrack;
		case SaltFingers: return EGloamCue::CrustCrack;
		case TripleBloom: return EGloamCue::TapRoot;
		case FinalAppeal: return EGloamCue::WatchBell;
		case Procession: return EGloamCue::BellSlam;
		case Millstones: return EGloamCue::DoorGrind;
		case GateLatch: return EGloamCue::DoorLocked;
		case Tripwire: return EGloamCue::HoundBark;
		case HoneyBomb: return EGloamCue::MouseBurst;
		case ReedMaze: return EGloamCue::WispChime;
		case ChiselStroke: return EGloamCue::StoneShake;
		case Sunrise: return EGloamCue::LodestarCall;
		case SpoutRun: return EGloamCue::WaterRise;
		case PennyRain: return EGloamCue::SnareSnap;
		case GhostRace: return EGloamCue::MapTurn;
		case KilnRush: return EGloamCue::ChargeRush;
		case SleepWalk: return EGloamCue::BudOpen;
		case TrueNorth: return EGloamCue::KnifeCross;
		case BellDust: return EGloamCue::BellSlam;
		case WaxWake: return EGloamCue::GreatBreath;
		case HookSwing: return EGloamCue::HookThrow;
		case PowerLoop: return EGloamCue::MagnetPull;
		case LongTongue: return EGloamCue::Plunge;
		case NoonShadow: return EGloamCue::WatchBell;
		case BasinFlow: return EGloamCue::WaterDrain;
		case Breakwater: return EGloamCue::GullCry;
		case VentRake: return EGloamCue::FurnaceLight;
		case SpiralRoot: return EGloamCue::TapRoot;
		case RedRift: return EGloamCue::StoneShake;
		case PaperSquall: return EGloamCue::WindGust;
		case HangingJars: return EGloamCue::DoorGrind;
		case CoralForge: return EGloamCue::FurnaceLight;
		case SpearCast: return EGloamCue::HookThrow;
		case WindRose: return EGloamCue::FanStart;
		case PinCushion: return EGloamCue::SnareSnap;
		case AmberDrop: return EGloamCue::MouseBurst;
		case RamGate: return EGloamCue::ChargeRush;
		case BlackHalo: return EGloamCue::OmenToll;
		case IslandDrift: return EGloamCue::CrustCrack;
		case DyeThread: return EGloamCue::PoolCast;
		case ReedFencing: return EGloamCue::KnifeCross;
		case BowWave: return EGloamCue::IceCrack;
		case EchoChamber: return EGloamCue::DeepToll;
		case FrenzyRun: return EGloamCue::ChargeRush;
		case IronBasket: return EGloamCue::WaterRise;
		case SkyBranch: return EGloamCue::MagnetPull;
		case StarCrash: return EGloamCue::BlastSmall;
		case WorldSink: return EGloamCue::GreatBreath;
		case SootTrail: return EGloamCue::HoundBark;
		case WeddingCircle: return EGloamCue::BudOpen;
		case DeadWater: return EGloamCue::OmenToll;
		case GlassBars: return EGloamCue::LodestarCall;
		case CanvasRip: return EGloamCue::WindGust;
		case FrostDecree: return EGloamCue::GroundFreeze;
		case BluePassage: return EGloamCue::IceCrack;
		case CompassCoil: return EGloamCue::KnifeCross;
		case IvoryRush: return EGloamCue::Plunge;
		case FirstLight: return EGloamCue::LodestarCall;
		case StoneDraw: return EGloamCue::KnifeCross;
		case FirstDawn: return EGloamCue::GreatBreath;
		default: return EGloamCue::FoeWindup;
		}
	}

	// Cap the prison's pull. The narrow chain and the round seal at its centre leave the
	// slowest walker half a second to recognise them even while walking against the pull.
	constexpr float DrawSpeed = 52.f;
	static_assert((GloamFair::WalkSpeed - DrawSpeed) * (1.16f - GloamFair::FairReaction) > GloamFair::OutOfLine(61.f));
	static_assert((GloamFair::WalkSpeed - DrawSpeed) * (1.298f - GloamFair::FairReaction) > GloamFair::OutOfCircle(269.f));
}

FText AGloamGateBoss::CombatRead() const
{
	if (IsOpenToCounter()) { return NSLOCTEXT("Gloam", "KeeperOpen", "Exposed    +30% damage"); }
	if (!bShowingSignature || !GloamGatekeepers::IsKeeper(GetKind())) { return FText::GetEmpty(); }
	static const FText Hints[] =
	{
		NSLOCTEXT("Gloam", "KeeperTell0", "Sidestep the anchor and cross the chain"),
		NSLOCTEXT("Gloam", "KeeperTell1", "Step between the eggs before they hatch"),
		NSLOCTEXT("Gloam", "KeeperTell2", "Cross the wake after the ferry passes"),
		NSLOCTEXT("Gloam", "KeeperTell3", "Move off the scales as they tip"),
		NSLOCTEXT("Gloam", "KeeperTell4", "Break through the circle before it closes"),
		NSLOCTEXT("Gloam", "KeeperTell5", "Step behind the weaving shuttle"),
		NSLOCTEXT("Gloam", "KeeperTell6", "Follow the quill across the page"),
		NSLOCTEXT("Gloam", "KeeperTell7", "Leave the middle of the hive"),
		NSLOCTEXT("Gloam", "KeeperTell8", "Walk across the pull and away from the seal"),
		NSLOCTEXT("Gloam", "KeeperTell9", "Cross the beams and leave the old pools"),
		NSLOCTEXT("Gloam", "KeeperTell10", "Step aside and pass behind the charging skull"),
		NSLOCTEXT("Gloam", "KeeperTell11", "Follow a ring out as it passes"),
		NSLOCTEXT("Gloam", "KeeperTell12", "Dodge the landing and stay inside the fan"),
		NSLOCTEXT("Gloam", "KeeperTell13", "Leave the oil before the broadside"),
		NSLOCTEXT("Gloam", "KeeperTell14", "Cross the hands and keep walking"),
		NSLOCTEXT("Gloam", "KeeperTell15", "Cross the tide and stay out of the water"),
		NSLOCTEXT("Gloam", "KeeperTell16", "Cross the wake before the jaws meet"),
		NSLOCTEXT("Gloam", "KeeperTell17", "Leave the diamond through a corner"),
		NSLOCTEXT("Gloam", "KeeperTell18", "Step between the paired ropes"),
		NSLOCTEXT("Gloam", "KeeperTell19", "Stay inside the turning saw"),
		NSLOCTEXT("Gloam", "KeeperTell20", "Cross the trail after each paw lands"),
		NSLOCTEXT("Gloam", "KeeperTell21", "Follow the gap in the two wave fronts"),
		NSLOCTEXT("Gloam", "KeeperTell22", "Wait for the bell, then move into the splash"),
		NSLOCTEXT("Gloam", "KeeperTell23", "Sidestep the charge, then follow a horn"),
		NSLOCTEXT("Gloam", "KeeperTell24", "Stand beside the jaws as the breath widens"),
		NSLOCTEXT("Gloam", "KeeperTell25", "Stay between the claws, dodge the sting"),
		NSLOCTEXT("Gloam", "KeeperTell26", "Follow the sickle through the open crescent"),
		NSLOCTEXT("Gloam", "KeeperTell27", "Walk into the squares between the strokes"),
		NSLOCTEXT("Gloam", "KeeperTell28", "Go behind the leaking valve"),
		NSLOCTEXT("Gloam", "KeeperTell29", "Step around the ends of the salt fingers"),
		NSLOCTEXT("Gloam", "KeeperTell30", "Dodge three blooms and leave the pools"),
		NSLOCTEXT("Gloam", "KeeperTell31", "Leave the stand before the verdict lands"),
		NSLOCTEXT("Gloam", "KeeperTell32", "Keep to one side of the procession"),
		NSLOCTEXT("Gloam", "KeeperTell33", "Cross the rollers before they grind together"),
		NSLOCTEXT("Gloam", "KeeperTell34", "Pass through the swinging doorway"),
		NSLOCTEXT("Gloam", "KeeperTell35", "Step over the thread after the hound passes"),
		NSLOCTEXT("Gloam", "KeeperTell36", "Leave the oil before the wax ignites"),
		NSLOCTEXT("Gloam", "KeeperTell37", "Go around the short ends of the reeds"),
		NSLOCTEXT("Gloam", "KeeperTell38", "Stand beside the chisel as the tusk splits"),
		NSLOCTEXT("Gloam", "KeeperTell39", "Move into the hub as the sun rises"),
		NSLOCTEXT("Gloam", "KeeperTell40", "Cross behind a spout, then leave the tail lane"),
		NSLOCTEXT("Gloam", "KeeperTell41", "Leave the coin ring before the middle turns green"),
		NSLOCTEXT("Gloam", "KeeperTell42", "Let the twin skiffs pass, then cross the middle"),
		NSLOCTEXT("Gloam", "KeeperTell43", "Step aside, then follow the bull through fired clay"),
		NSLOCTEXT("Gloam", "KeeperTell44", "Trace the path between the poppies. Keep moving"),
		NSLOCTEXT("Gloam", "KeeperTell45", "Stand between the compass points. Turn with the foil"),
		NSLOCTEXT("Gloam", "KeeperTell46", "Move into the quiet half when the bell tilts"),
		NSLOCTEXT("Gloam", "KeeperTell47", "Leave each candle behind before it burns through"),
		NSLOCTEXT("Gloam", "KeeperTell48", "Circle past the hook as its chain swings back"),
		NSLOCTEXT("Gloam", "KeeperTell49", "Walk out of the wet circuit before it sparks"),
		NSLOCTEXT("Gloam", "KeeperTell50", "Move off the tongue, then slip between the lily pads"),
		NSLOCTEXT("Gloam", "KeeperTell51", "Follow the shadow. Leave it when the jackal bites"),
		NSLOCTEXT("Gloam", "KeeperTell52", "Cross each basin behind the receding wave"),
		NSLOCTEXT("Gloam", "KeeperTell53", "Shelter in the lee. Cross when the wings fold"),
		NSLOCTEXT("Gloam", "KeeperTell54", "Pass between vents after the ground cools"),
		NSLOCTEXT("Gloam", "KeeperTell55", "Slip through the spiral as the roots grow"),
		NSLOCTEXT("Gloam", "KeeperTell56", "Dodge the fissure, then step inside the broken edge"),
		NSLOCTEXT("Gloam", "KeeperTell57", "Walk behind the paper birds as they dive"),
		NSLOCTEXT("Gloam", "KeeperTell58", "Leave the shadow of each jar before it breaks"),
		NSLOCTEXT("Gloam", "KeeperTell59", "Wait beside the anvil, then dodge the flying sparks"),
		NSLOCTEXT("Gloam", "KeeperTell60", "Cross over the cable while the spear comes back"),
		NSLOCTEXT("Gloam", "KeeperTell61", "Move between the turning blades. Leave the hub last"),
		NSLOCTEXT("Gloam", "KeeperTell62", "Step outside the pins before the centre bristles"),
		NSLOCTEXT("Gloam", "KeeperTell63", "Lead the queen away from the honeyed ground"),
		NSLOCTEXT("Gloam", "KeeperTell64", "Stand beyond a horn. Cross the chalk at the gap"),
		NSLOCTEXT("Gloam", "KeeperTell65", "Step outside one moon before the next one falls"),
		NSLOCTEXT("Gloam", "KeeperTell66", "Step off the smoking islands before they collide"),
		NSLOCTEXT("Gloam", "KeeperTell67", "Cross a wet thread after it snaps. Avoid the dye"),
		NSLOCTEXT("Gloam", "KeeperTell68", "Sidestep a thrust, then move inside the scissor cut"),
		NSLOCTEXT("Gloam", "KeeperTell69", "Slip behind the prow and follow the widening wake"),
		NSLOCTEXT("Gloam", "KeeperTell70", "Step between echoes as the note travels out"),
		NSLOCTEXT("Gloam", "KeeperTell71", "Dodge the first bite, then move away from the wake"),
		NSLOCTEXT("Gloam", "KeeperTell72", "Leave the cage through its open face"),
		NSLOCTEXT("Gloam", "KeeperTell73", "Duck between the antlers. Leave the wet branches"),
		NSLOCTEXT("Gloam", "KeeperTell74", "Leave the impact. Return inside its green flare"),
		NSLOCTEXT("Gloam", "KeeperTell75", "Step between the chains before the anchor drops"),
		NSLOCTEXT("Gloam", "KeeperTell76", "Stay upwind. Turn into the trail after it burns"),
		NSLOCTEXT("Gloam", "KeeperTell77", "Slip out of the wreath before the petals fall"),
		NSLOCTEXT("Gloam", "KeeperTell78", "Walk out of the wake before the bones rise"),
		NSLOCTEXT("Gloam", "KeeperTell79", "Follow the gap as the bars slide across the cell"),
		NSLOCTEXT("Gloam", "KeeperTell80", "Move alongside the seam as each stitch tears"),
		NSLOCTEXT("Gloam", "KeeperTell81", "Leave the crown before the ice seals the court"),
		NSLOCTEXT("Gloam", "KeeperTell82", "Enter the blue channel and pass the sounding line"),
		NSLOCTEXT("Gloam", "KeeperTell83", "Circle out from the fangs as the coil tightens"),
		NSLOCTEXT("Gloam", "KeeperTell84", "Duck behind the tusk. Follow its spiral"),
		NSLOCTEXT("Gloam", "KeeperTell85", "Wait in the dark between the orbiting stars"),
		NSLOCTEXT("Gloam", "KeeperTell86", "Leave the blade line, then turn with the petals"),
		NSLOCTEXT("Gloam", "KeeperTell87", "Wait by the sun, then escape through a dark spoke"),
	};
	static_assert(UE_ARRAY_COUNT(Hints) == GloamGatekeepers::Count);
	return Hints[GloamGatekeepers::Index(GetKind())];
}

bool AGloamGateBoss::PickOwn(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > 1260.f || !Fuses.IsEmpty()) { return false; }
	TArray<int32> Options;
	OfferNew(Options, Distance, bClear);
	Out.Id = ChooseMove(Options);
	if (!PickNew(Out)) { return false; }
	Out.TurnRate = 165.f;
	const auto* Gate = GloamGatekeepers::Find(GetKind());
	if (Gate && Out.Id == Gate->Signature)
	{
		// Room after every signature for a melee counter, even in the last stage.
		Out.Recover = 1.30f;
		Out.Windup = Unhurried(0.72f, 0.72f);
	}
	return true;
}

bool AGloamGateBoss::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!Target || !bClear || Distance > FarLimit * 1.55f) { return false; }
	Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, (NearLimit + FarLimit) * 0.5f, OrbitSign);
	Out.Pace = OpenFor > 0.f ? 0.28f : 0.78f + 0.10f * GetStage();
	Out.bFaceTravel = false;
	return true;
}

void AGloamGateBoss::WindupBegan(const FGloamFoeMove& Move)
{
	WindupNew(Move);
	const auto* Gate = GloamGatekeepers::Find(GetKind());
	if (!Gate || Gate->Signature != Move.Id) { return; }
	bShowingSignature = true;
	if (Puppet) { Puppet->Rush(1.5f); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(GloamGateActorsLocal::Voice(Move.Id), GetActorLocation(), 0.77f + 0.07f * GetStage());
		Fx->Motes(Gate->Mote, GetActorLocation(), FVector::UpVector, 23, 220.f, 0.70f, 1.7f, Gate->Tint);
	}
}

void AGloamGateBoss::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamBossMove;
	StrikeNew(Move);
#if !UE_BUILD_SHIPPING
	UE_LOG(LogGloam, Log, TEXT("GATE STRIKE %s %s, stage %d, %d marks"), *GetName(), GloamBossMoods::MoveName(GetKind(), Move.Id), GetStage(), Fuses.Num());
#endif
	MotionSeconds = 0.f;
	if (Fuses.IsEmpty() || Fuses[0].Tag != Move.Id) { return; }
	const FGloamFuse& First = Fuses[0];
	// A dash or dive is the motion of the warning itself. Only its marked floor can
	// deal damage. A wall or another body can stop the actor, never add an extra hit.
	if ((Move.Id == Stampede || Move.Id == FerryWake || Move.Id == InkSpill || Move.Id == Tripwire
		|| Move.Id == AntlerLock || Move.Id == PrismBurrow || Move.Id == ChiselStroke
		|| Move.Id == KilnRush || Move.Id == RamGate || Move.Id == BowWave || Move.Id == FrenzyRun
		|| Move.Id == SootTrail || Move.Id == IvoryRush || Move.Id == StoneDraw || Move.Id == PumiceRoll
		|| Move.Id == MillRace || Move.Id == CrystalShoulder) && First.bLane)
	{
		From = Feet();
		Landing = First.To;
		MotionDelay = First.Fuse - 0.38f;
		MotionSeconds = 0.68f;
		switch (Move.Id)
		{
		case FerryWake: MotionHeight = 87.f; break;
		case InkSpill: MotionHeight = -64.f; break;
		case Tripwire: MotionHeight = 51.f; break;
		case AntlerLock: MotionHeight = 112.f; break;
		case PrismBurrow: MotionHeight = -128.f; break;
		case ChiselStroke: MotionHeight = 27.f; break;
		case KilnRush: MotionHeight = 44.f; break;
		case RamGate: MotionHeight = 84.f; break;
		case BowWave: MotionHeight = -64.f; break;
		case FrenzyRun: MotionHeight = -106.f; break;
		case SootTrail: MotionHeight = 96.f; break;
		case IvoryRush: MotionHeight = 114.f; break;
		case StoneDraw: MotionHeight = 17.f; break;
		case PumiceRoll: MotionHeight = 58.f; break;
		case MillRace: MotionHeight = 136.f; break;
		case CrystalShoulder: MotionHeight = 23.f; break;
		default: MotionHeight = 0.f; break;
		}
	}
	else if ((Move.Id == SpearDive || Move.Id == Descent || Move.Id == StarCrash
		|| Move.Id == PadLeap || Move.Id == SparrowDive || Move.Id == SmogLeap || Move.Id == CraneStep) && !First.bLane)
	{
		From = Feet();
		Landing = First.At;
		MotionDelay = 0.12f;
		MotionSeconds = First.Fuse - MotionDelay;
		switch (Move.Id)
		{
		case Descent: MotionHeight = 235.f; break;
		case StarCrash: MotionHeight = 397.f; break;
		case PadLeap: MotionHeight = 252.f; break;
		case SparrowDive: MotionHeight = 281.f; break;
		case SmogLeap: MotionHeight = 193.f; break;
		case CraneStep: MotionHeight = 158.f; break;
		default: MotionHeight = 327.f; break;
		}
	}
}

void AGloamGateBoss::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamBossMove;
	StrikeTickNew(Move, Elapsed, DeltaTime);
	if (!IsUp()) { return; }
	if (MotionSeconds > 0.f && Elapsed >= MotionDelay)
	{
		const float U = FMath::Clamp((Elapsed - MotionDelay) / MotionSeconds, 0.f, 1.f);
		// The final frame must still glide all the way, even after a hitch.
		if (Elapsed - DeltaTime < MotionDelay + MotionSeconds)
		{
			const FVector Wish = FMath::Lerp(From, Landing, static_cast<double>(FMath::SmoothStep(0.f, 1.f, U)));
			Glide(this, Wish - Feet(), false);
		}
	}
	if (Move.Id == LockChain && Elapsed < Move.Strike - 0.35f)
	{
		if (AGloamWizard* Hero = GetHeroUp(); Hero && !Hero->IsRushing() && GapTo(Hero) > 24.f && SeesPoint(Hero->GetActorLocation()))
		{
			Glide(Hero, -FacingTo(FeetOf(Hero)) * (GloamGateActorsLocal::DrawSpeed * DeltaTime), true);
		}
	}
	if (Puppet && Move.Id >= AnchorFall && GloamGatekeepers::IsKeeper(GetKind()))
	{
		const auto Frame = GloamKeeperMotion::Strike(GloamGatekeepers::Index(GetKind()), GetStage(),
			bShowingSignature, OrbitSign, Elapsed, Move.Strike, MotionDelay, MotionSeconds, MotionHeight);
		Puppet->SetLift(Frame.Lift);
		Puppet->SetTurn(FRotator(Frame.Pitch, Frame.Yaw, Frame.Roll));
	}
}

void AGloamGateBoss::Uncover(float Seconds)
{
	OpenFor = FMath::Max(OpenFor, Seconds);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::WardBreak, GetActorLocation(), 0.88f);
		Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 26, 176.f, 1.f, 1.6f, FLinearColor(1.f, 0.78f, 0.19f));
	}
}

void AGloamGateBoss::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	EndNew(Move, bCut);
	bShowingSignature = false;
	MotionSeconds = 0.f;
	if (Puppet)
	{
		Puppet->SetLift(0.f);
		Puppet->SetTurn(FRotator::ZeroRotator);
		Puppet->Rush(0.f);
	}
	if (bCut || !IsUp()) { return; }
	const auto* Gate = GloamGatekeepers::Find(GetKind());
	if (Gate && Gate->Signature == Move.Id)
	{
		OrbitSign *= -1.f;
		const bool bLong = Move.Id == GloamBossMove::Stampede || Move.Id == GloamBossMove::SpearDive
			|| Move.Id == GloamBossMove::AntlerLock || Move.Id == GloamBossMove::Tripwire || Move.Id == GloamBossMove::Descent
			|| Move.Id == GloamBossMove::KilnRush || Move.Id == GloamBossMove::RamGate || Move.Id == GloamBossMove::BowWave
			|| Move.Id == GloamBossMove::FrenzyRun || Move.Id == GloamBossMove::StarCrash || Move.Id == GloamBossMove::SootTrail
			|| Move.Id == GloamBossMove::IvoryRush || Move.Id == GloamBossMove::StoneDraw;
		Uncover(bLong ? 2.6f : 1.85f);
	}
}

float AGloamGateBoss::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const float Damage = Super::FilterHit(Hit, Causer);
	return OpenFor > 0.f ? 1.30f * Damage : Damage;
}

void AGloamGateBoss::CallGuard(const FVector& At, float Share, int32 Limit)
{
	if (CountMinions() >= Limit) { return; }
	const auto* Gate = GloamGatekeepers::Find(GetKind());
	if (!Gate) { return; }
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Hero = GetHeroUp();
	if (!Mode || !Hero || !Mode->IsWalkable(At) || !SeesPoint(At + FVector(0., 0., 72.))) { return; }
	if (FVector::DistSquared2D(At, FeetOf(Hero)) < 230. * 230. || FVector::DistSquared2D(At, Feet()) < 250. * 250.) { return; }
	AddMinion(Summon(Gate->Minion, At, Share));
}

void AGloamGateBoss::MarkLanded(const FGloamFuse& Mark)
{
	using namespace GloamBossMove;
	if (Mark.bEcho || Mark.Lays != EGloamBossFloor::None || Mark.Tag < AnchorFall) { return; }
	const auto* Gate = GloamGatekeepers::Find(GetKind());
	if (!Gate) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	// The echo mood repeats damage but never summons an extra pack. Standing on
	// an egg when it hatches prevents a spawn, at the cost of risking the blow.
	if (!Mark.bLane)
	{
		switch (Mark.Tag)
		{
		case SilkCradle:
			if (Mark.Radius < 140.f) { CallGuard(Mark.At, 0.72f, 2 + GetStage() / 2); }
			break;
		case BoneChoir:
			CallGuard(Mark.At, 0.45f, GetStage() == 0 ? 1 : 2);
			break;
		case BroodCells:
			if (Mark.Radius > 130.f && Mark.Radius < 150.f) { CallGuard(Mark.At, 0.58f, 2 + GetStage()); }
			if (Mark.Radius > 170.f) { CheerNearby(950.f, 0.f, 0.18f, 3.f); }
			break;
		case FenLures:
			if (Mark.PatchSeconds > 0.f) { CallGuard(Mark.At, 0.52f, 1 + GetStage()); }
			break;
		case TripleBloom: case ThunderNest: case HoneyBomb:
			if (Mark.Radius <= 136.f && !Mark.bAtHero) { CallGuard(Mark.At, 0.48f, 1 + GetStage()); }
			break;
		case FinalAppeal: case PearlEdict:
			if (Mark.Radius < 149.f && !Mark.bAtHero) { CallGuard(Mark.At, 0.54f, 1 + GetStage() / 2); }
			break;
		case HighChorus: case BrokenSeal:
			if (GetStage() > 0 && Mark.Radius <= 119.f) { CallGuard(Mark.At, 0.48f, GetStage()); }
			break;
		case IncenseTrail: case MineFall: case SideDoor:
			if (GetStage() == 2 && Mark.Radius >= 150.f) { CallGuard(Mark.At, 0.56f, 1); }
			break;
		case WeddingCircle: case AmberDrop: case SleepWalk:
			if (Mark.PatchSeconds > 0.f) { CallGuard(Mark.At, 0.46f, 1 + GetStage()); }
			break;
		case BubbleNest: case HiveWake: case OrbitNest: case LampMarch:
			if (!Mark.bAtHero && Mark.Radius < 170.f) { CallGuard(Mark.At, 0.52f, 2 + GetStage() / 2); }
			break;
		case PaperSquall: case BellDust: case WhitePearls: case FirstLight:
			if (!Mark.bAtHero && GetStage() > 0) { CallGuard(Mark.At, 0.54f, GetStage()); }
			break;
		case FrostDecree: case DeadWater: case WorldSink:
			if (GetStage() == 2 && Mark.Radius > 160.f) { CallGuard(Mark.At, 0.62f, 2); }
			break;
		case Counterweight:
			if (Mark.Radius > 200.f && GetStage() > 0) { CallGuard(Mark.At, 0.55f, 1); }
			break;
		default: break;
		}
	}
	if (!Fx || Mark.bQuiet) { return; }
	const FVector At = Mark.bLane ? FMath::Lerp(Mark.At, Mark.To, 0.50) : Mark.At;
	if (bStrongImpact && !Mark.bLane && Mark.Radius >= 180.f)
	{
		Fx->Beam(GetActorLocation(), At + FVector(0., 0., 25.), 18.f, 0.21f, Gate->Element);
	}
	if (Gate->Element == EGloamElement::Ember) { Fx->Haze(At, 107.f, 0.60f); }
	if (Mark.Tag == Shuttle || Mark.Tag == BlackNoon) { Fx->Cue(EGloamCue::ThunderStrike, At, 0.85f); }
	if (Mark.Tag == Blotter || Mark.Tag == TurnLeaf) { Fx->Cue(EGloamCue::PageRustle, At, 0.60f); }
	if (Mark.Tag == Undertone) { Fx->Cue(EGloamCue::Bell, At, 0.72f + 0.08f * GetStage()); }
}

void AGloamGateBoss::StageBegan(int32 NewStage)
{
	OrbitSign *= -1.f;
	if (Puppet)
	{
		Puppet->Style.FlapRate *= 1.14f;
		Puppet->SetSag(NewStage * 7.f);
	}
	const auto* Gate = GloamGatekeepers::Find(GetKind());
	if (!Gate) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(Gate->Trace, GetActorLocation(), FVector::UpVector, 36, 365.f, 1.2f, 2.1f, Gate->Tint);
		Fx->Ring(Feet(), 540.f, 0.51f, Gate->Element);
	}
}

void AGloamGateBoss::AwakeTick(float DeltaTime)
{
	Super::AwakeTick(DeltaTime);
	if (!IsUp()) { return; }
	OpenFor = FMath::Max(0.f, OpenFor - DeltaTime);
	TraceLeft -= DeltaTime;
	if (TraceLeft > 0.f) { return; }
	TraceLeft = OpenFor > 0.f ? 0.14f : 0.42f;
	const auto* Gate = GloamGatekeepers::Find(GetKind());
	if (!Gate) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		if (OpenFor > 0.f)
		{
			Fx->Motes(EGloamMote::Glint, GetActorLocation() + FVector(0., 0., 64.), FVector::UpVector, 7, 147.f, 0.9f, 1.8f, FLinearColor(1.f, 0.76f, 0.19f));
		}
		else
		{
			Fx->Motes(Gate->Trace, GetActorLocation(), FVector::UpVector, 3 + GetStage(), 124.f, 1.3f, 1.2f, Gate->Tint);
		}
	}
}
