// Combat state and common spell components of the five Vigil heroes.
#include "Hero/GloamVigilKit.h"
#include "Ui/GloamHeroStage.h"
#include "Rules/GloamReach.h"

#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "Gloamdelve.h"
#include "Misc/CommandLine.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSecondHand.h"
#include "Hero/GloamSpellCaster.h"
#include "World/GloamBookWatch.h"

namespace GloamVigilLocal
{
	struct FGesture
	{
		EGloamSpell Spell;
		EGloamAct Act;
		EGloamCue Cue;
		EGloamMote Mote;
		float Lead;
		float Recovery;
		float Length;
		float Walk;
	};

	// Lead is the impact time. The flourish at the end of the act can be cut short by movement or a new skill.
	const FGesture* Gesture(EGloamSpell Spell)
	{
		static constexpr FGesture Rows[] = {
			// Tidecaller
			{ EGloamSpell::SaltNeedle,    EGloamAct::CastOne,     EGloamCue::DartCast,       EGloamMote::Splash,    0.07f, 0.21f, 0.42f, 0.92f },
			{ EGloamSpell::BoreWave,      EGloamAct::CastBoth,    EGloamCue::WaterRise,      EGloamMote::Splash,    0.13f, 0.32f, 0.55f, 0.67f },
			{ EGloamSpell::SoundingBell,  EGloamAct::Shout,       EGloamCue::DeepToll,       EGloamMote::Bubble,    0.18f, 0.37f, 0.66f, 0.54f },
			{ EGloamSpell::Undertow,      EGloamAct::Place,       EGloamCue::WaterDrain,     EGloamMote::Bubble,    0.16f, 0.32f, 0.56f, 0.68f },
			{ EGloamSpell::FoamMantle,    EGloamAct::Guard,       EGloamCue::WardCast,       EGloamMote::Splash,    0.04f, 0.22f, 0.46f, 0.9f },
			{ EGloamSpell::RimeLattice,   EGloamAct::Slam,        EGloamCue::GroundFreeze,   EGloamMote::Frost,     0.19f, 0.4f, 0.67f, 0.46f },
			{ EGloamSpell::Moonwell,      EGloamAct::CastUp,      EGloamCue::AirBell,        EGloamMote::Star,      0.17f, 0.38f, 0.68f, 0.52f },
			{ EGloamSpell::DrowningSky,   EGloamAct::CastUp,      EGloamCue::ThunderFar,     EGloamMote::Frost,     0.23f, 0.49f, 0.86f, 0.47f },
			// Ashsmith
			{ EGloamSpell::ForgeBlow,     EGloamAct::SwingA,      EGloamCue::MaulSwing,      EGloamMote::Coal,      0.14f, 0.33f, 0.57f, 0.76f },
			{ EGloamSpell::Crucible,      EGloamAct::Slam,        EGloamCue::FurnaceLight,   EGloamMote::Ember,     0.16f, 0.36f, 0.62f, 0.58f },
			{ EGloamSpell::CinderFan,     EGloamAct::Throw,       EGloamCue::BlastSmall,     EGloamMote::Coal,      0.12f, 0.29f, 0.48f, 0.79f },
			{ EGloamSpell::AnvilDrop,     EGloamAct::HeavySwing,  EGloamCue::WorkHammer,     EGloamMote::Chip,      0.21f, 0.43f, 0.78f, 0.4f },
			{ EGloamSpell::IronApron,     EGloamAct::Guard,       EGloamCue::GuardUp,        EGloamMote::Ember,     0.04f, 0.25f, 0.48f, 0.88f },
			{ EGloamSpell::Quench,        EGloamAct::Shout,       EGloamCue::GroundQuench,   EGloamMote::Steam,     0.13f, 0.32f, 0.56f, 0.72f },
			{ EGloamSpell::FurnaceMarch,  EGloamAct::Shout,       EGloamCue::ChargeRush,     EGloamMote::Coal,      0.1f, 0.35f, 0.53f, 1.f },
			{ EGloamSpell::WhiteHeat,     EGloamAct::Slam,        EGloamCue::FaultLine,      EGloamMote::Ember,     0.23f, 0.47f, 0.89f, 0.44f },
			// Thornkeeper
			{ EGloamSpell::BriarArrow,    EGloamAct::Shoot,       EGloamCue::BowShot,        EGloamMote::Leaf,      0.065f, 0.19f, 0.36f, 0.96f },
			{ EGloamSpell::BramblePatch,  EGloamAct::Place,       EGloamCue::SnareSet,       EGloamMote::Leaf,      0.14f, 0.34f, 0.52f, 0.72f },
			{ EGloamSpell::SeedBurst,     EGloamAct::Shout,       EGloamCue::BudOpen,        EGloamMote::Spore,     0.12f, 0.3f, 0.54f, 0.83f },
			{ EGloamSpell::SporeFlight,   EGloamAct::Volley,      EGloamCue::BowVolley,      EGloamMote::Spore,     0.1f, 0.31f, 0.5f, 0.84f },
			{ EGloamSpell::Barkskin,      EGloamAct::Place,       EGloamCue::RootClose,      EGloamMote::Leaf,      0.05f, 0.24f, 0.46f, 0.88f },
			{ EGloamSpell::RootKnot,      EGloamAct::Shoot,       EGloamCue::TapRoot,        EGloamMote::Leaf,      0.16f, 0.36f, 0.65f, 0.72f },
			{ EGloamSpell::WildOrchard,   EGloamAct::CastUp,      EGloamCue::RootCreak,      EGloamMote::Spore,     0.2f, 0.44f, 0.72f, 0.56f },
			{ EGloamSpell::CanopyFall,    EGloamAct::CastUp,      EGloamCue::CrustCrack,     EGloamMote::Leaf,      0.22f, 0.48f, 0.87f, 0.5f },
			// Stormrunner
			{ EGloamSpell::ArcKnife,      EGloamAct::CutA,        EGloamCue::KnifeCut,       EGloamMote::Spark,     0.065f, 0.16f, 0.3f, 0.95f },
			{ EGloamSpell::ForkedSky,     EGloamAct::KnifeFan,    EGloamCue::TetherCast,     EGloamMote::Spark,     0.12f, 0.26f, 0.51f, 0.86f },
			{ EGloamSpell::Cloudburst,    EGloamAct::Throw,       EGloamCue::Plunge,         EGloamMote::Splash,    0.1f, 0.28f, 0.49f, 0.88f },
			{ EGloamSpell::FlashLine,     EGloamAct::Blink,       EGloamCue::Flicker,        EGloamMote::Spark,     0.035f, 0.22f, 0.38f, 1.f },
			{ EGloamSpell::StaticVeil,    EGloamAct::Guard,       EGloamCue::GutterOut,      EGloamMote::Glint,     0.04f, 0.2f, 0.42f, 1.f },
			{ EGloamSpell::Thunderclap,   EGloamAct::CrossCut,    EGloamCue::ThunderStrike,  EGloamMote::Dust,      0.125f, 0.3f, 0.49f, 0.77f },
			{ EGloamSpell::BallLightning, EGloamAct::Throw,       EGloamCue::CoilHum,        EGloamMote::Spark,     0.15f, 0.34f, 0.57f, 0.85f },
			{ EGloamSpell::SkyBreak,      EGloamAct::Flurry,      EGloamCue::ThousandCuts,   EGloamMote::Star,      0.18f, 0.4f, 0.82f, 0.74f },
			// Gravebinder
			{ EGloamSpell::SoulThread,    EGloamAct::CastOne,     EGloamCue::WispChime,      EGloamMote::Star,      0.08f, 0.24f, 0.43f, 0.91f },
			{ EGloamSpell::WakeFlame,     EGloamAct::Place,       EGloamCue::LampLit,        EGloamMote::Ash,       0.14f, 0.32f, 0.56f, 0.68f },
			{ EGloamSpell::BoneChime,     EGloamAct::Slam,        EGloamCue::Bell,           EGloamMote::Ash,       0.18f, 0.39f, 0.63f, 0.48f },
			{ EGloamSpell::PaleRiders,    EGloamAct::CastBoth,    EGloamCue::GreatBreath,    EGloamMote::Smoke,     0.16f, 0.35f, 0.59f, 0.64f },
			{ EGloamSpell::Shroud,        EGloamAct::Guard,       EGloamCue::WardCast,       EGloamMote::Star,      0.04f, 0.24f, 0.46f, 0.83f },
			{ EGloamSpell::MourningPool,  EGloamAct::Place,       EGloamCue::PoolCast,       EGloamMote::Bubble,    0.16f, 0.32f, 0.56f, 0.74f },
			{ EGloamSpell::LastRites,     EGloamAct::CastUp,      EGloamCue::MarkSet,        EGloamMote::Star,      0.19f, 0.4f, 0.73f, 0.51f },
			{ EGloamSpell::FuneralPyre,   EGloamAct::CastBoth,    EGloamCue::LodestarCall,   EGloamMote::Ash,       0.23f, 0.47f, 0.88f, 0.45f },
#include "Hero/GloamReachGestures.inl"
		};
		const int32 Index = GloamIndex(Spell) - GloamIndex(EGloamSpell::SaltNeedle);
		return Index >= 0 && Index < static_cast<int32>(UE_ARRAY_COUNT(Rows)) && Rows[Index].Spell == Spell ? &Rows[Index] : nullptr;
	}

	bool MovingFast(const AGloamWizard* Hero)
	{
		return Hero && (Hero->IsRushing() || Hero->GetVelocity().SizeSquared2D() > 100.0 * 100.0);
	}
}

UClass* UGloamVigilPath::ClassFor(FName Id)
{
	// Do not walk the path table on every frame of every open skill.
	static const TSet<FName> Keys = []()
	{
		TSet<FName> Known;
		for (const FGloamPathInfo& Each : GloamPaths::All())
		{
			if (UGloamVigilKit::HasGesture(Each.Spell)) { Known.Add(Each.Id); }
		}
		return Known;
	}();
	return Keys.Contains(Id) ? StaticClass() : nullptr;
}

bool UGloamVigilPath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	UGloamVigilKit* Hand = Caster ? ::Cast<UGloamVigilKit>(Caster->KitOf(Row.Spell)) : nullptr;
	return Hand && Hand->CastPath(Row.Spell, Numbers, Rank, Row.Path);
}

bool UGloamVigilKit::HasGesture(EGloamSpell Spell) { return GloamVigilLocal::Gesture(Spell) != nullptr; }

GloamShowcase::FMotion GloamShowcase::Motion(EGloamSpell Spell)
{
	using A=EGloamAct;
	// The opening beat of each original kit. Later kits share their
	// combat gesture table directly with the preview.
	static constexpr A Acts[]={
		A::CastOne,A::Thrust,A::Slam,A::Throw,A::Place,A::Guard,A::CastUp,A::CastBoth,
		A::SwingA,A::Throw,A::Slam,A::Dash,A::Guard,A::Spin,A::Shout,A::Slam,
		A::Shoot,A::Volley,A::Place,A::Shout,A::Place,A::Shoot,A::CastUp,A::CastUp,
		A::CutA,A::Blink,A::Throw,A::KnifeFan,A::CastOne,A::Hook,A::Flurry,A::Thrust,
		A::CastOne,A::Build,A::Throw,A::Build,A::Crank,A::Build,A::Crank,A::CastUp
	};
	static_assert(UE_ARRAY_COUNT(Acts)==GloamIndex(EGloamSpell::SaltNeedle)-1);
	if (const auto* Row=GloamVigilLocal::Gesture(Spell))
	{
		return {Row->Act,Row->Length,FMath::Clamp(Row->Lead/FMath::Max(Row->Length,.01f),.05f,.88f)};
	}
	const int32 At=GloamIndex(Spell)-1;
	if (At<0 || At>=int32(UE_ARRAY_COUNT(Acts))) { return {A::None,0.f,.5f}; }
	const float Length=Acts[At]==A::Flurry?1.36f:(At%8>=6?.82f:At%8==0?.42f:.59f);
	return {Acts[At],Length,.34f};
}


bool UGloamVigilKit::Active() const
{
	return Caster && IsValid(Hero()) && Hero()->IsUp() && (IsSecond() ? Caster->GetSecondKit() : Caster->GetKit()) == this;
}

bool UGloamVigilKit::Has(EGloamKeystone Stone) const { return !IsSecond() && Caster && Caster->HasStone(Stone); }
FVector UGloamVigilKit::Feet() const { return GloamKitLib::FeetOf(Hero()); }

FVector UGloamVigilKit::AimSpot(const FSkill& Skill, float Lead) const
{
	return GloamKitLib::StopAtWall(Caster, Feet(), Caster->PickGround(Skill.N.Range, Lead));
}

void UGloamVigilKit::Begin(EGloamSpell Spell, float& OutLead, float& OutWhole)
{
	const GloamVigilLocal::FGesture* Found = GloamVigilLocal::Gesture(Spell);
	if (!Found || !Active()) { return; }
	auto Motion = *Found;
	if (GloamReach::Is(Spell) && GloamReach::Seat(Spell)==0)
	{
		using F = GloamReach::EForm;
		const F Form = GloamReach::Technique(Spell).Form;
		if (Form==F::Sweep) { Motion.Act=Combo==0?EGloamAct::SwingA:Combo==1?EGloamAct::SwingB:EGloamAct::Slam; }
		if (Form==F::Twin) { Motion.Act=Combo==0?EGloamAct::CutA:Combo==1?EGloamAct::CutB:EGloamAct::CrossCut; }
	}
	if (Spell == EGloamSpell::ForgeBlow)
	{
		Motion.Act = Combo % 3 == 0 ? EGloamAct::SwingA : Combo % 3 == 1 ? EGloamAct::SwingB : EGloamAct::SwingC;
		if (Has(EGloamKeystone::HammerSong) && (Blows + 1) % 4 == 0) { Motion.Act = EGloamAct::Slam; }
	}
	if (Spell == EGloamSpell::ArcKnife)
	{
		Motion.Act = Combo % 3 == 0 ? EGloamAct::CutA : Combo % 3 == 1 ? EGloamAct::CutB : EGloamAct::CrossCut;
	}
	UGloamPowers4::Pace(Caster, Spell, Motion.Lead, Motion.Recovery, Motion.Length);
	OutLead = Motion.Lead;
	OutWhole = Motion.Recovery;
	const UGloamSecondHand* Other = Caster->Hand();
	const float Speed = FMath::Max(0.1f, GloamKitLib::SheetOf(this).CastRate * (Other ? Other->RateOf(Spell) : 1.f));
	Hero()->Perform(Motion.Act, Motion.Length / Speed, Motion.Lead / FMath::Max(Motion.Length, 0.01f));
	const EGloamElement Element = Caster->ElementOf(Spell);
	const bool bBasic = Spell == GloamRules::Class(Calling).Spells[0];
	Hero()->GlowHand(Element, bBasic ? 0.3f : 0.65f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(Motion.Mote, Hero()->HandAt(), Hero()->GetAim(), bBasic ? 3 : 10, 145.f, 0.82f, 0.78f, GloamRules::Class(Calling).GaugeColour);
	}
}

float UGloamVigilKit::WalkWhileCasting(EGloamSpell Spell) const
{
	const GloamVigilLocal::FGesture* Motion = GloamVigilLocal::Gesture(Spell);
	return Motion ? Motion->Walk : 0.7f;
}

bool UGloamVigilKit::Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank)
{
	return CastPath(Spell, Numbers, Rank, 0);
}

bool UGloamVigilKit::CastPath(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank, int32 Path)
{
	const GloamVigilLocal::FGesture* Motion = GloamVigilLocal::Gesture(Spell);
	if (!Motion || !Active() || GloamRules::Spell(Spell).HeroClass != Calling) { return false; }

	FSkill Skill;
	Skill.Spell = Spell;
	Skill.N = Numbers;
	Skill.Rank = FMath::Max(Rank, 1);
	Skill.Route = Path;
	Skill.From = Feet();
	Skill.Way = Hero()->GetAim().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Skill.Gift = Caster->GiftScale(Spell);
	Skill.Hit = Caster->HitOf(Spell);
	Skill.bEcho = Caster->IsEcho();
	Skill.bElementLens = Caster->LensOn(Spell).Element != EGloamElement::Count;
#if !UE_BUILD_SHIPPING
	static const bool bShowHit=FParse::Param(FCommandLine::Get(),TEXT("GloamTraceElements"));
	if (bShowHit)
	{
		UE_LOG(LogGloam,Display,TEXT("ELEMENT cast %s rank %d lens %d as %s"),
			*StaticEnum<EGloamSpell>()->GetNameStringByValue(GloamIndex(Spell)),Skill.Rank,Skill.bElementLens,
			*StaticEnum<EGloamElement>()->GetNameStringByValue(GloamIndex(Skill.Hit.Element)));
	}
#endif

	bool bDone = false;
	switch (Calling)
	{
	case EGloamHeroClass::Tidecaller:  bDone = Tidecaller(Skill); break;
	case EGloamHeroClass::Ashsmith:    bDone = Ashsmith(Skill); break;
	case EGloamHeroClass::Thornkeeper: bDone = Thornkeeper(Skill); break;
	case EGloamHeroClass::Stormrunner: bDone = Stormrunner(Skill); break;
	case EGloamHeroClass::Gravebinder: bDone = Gravebinder(Skill); break;
	default: bDone = GloamReach::Is(Calling) && ReachCast(Skill); break;
	}
	if (bDone && !Skill.bEcho && Active())
	{
		GloamKitLib::Say(this, Motion->Cue, Skill.From, 0.92f + 0.04f * (GloamIndex(Spell) % 5));
		if (!IsSecond() && Calling == EGloamHeroClass::Tidecaller && Spell != EGloamSpell::SaltNeedle)
		{
			if (++Waves >= (Has(EGloamKeystone::TideTurn) ? 2 : 3))
			{
				Waves = 0;
				if (UGloamBookWatch* Book = UGloamBookWatch::Get(this)) { Book->AddGoal(TEXT("TideRoar")); }
				const FVector Centre = Feet();
				FGloamHit Wave;
				Wave.Origin = Centre;
				Wave.Element = EGloamElement::Brine;
				Wave.Amount = Caster->PowerDamage(0.96f, Wave.Element);
				Wave.PushSpeed = 280.f;
				Caster->Blast(Centre, 495.f, 0.38f, Wave);
				if (UGloamFx* Fx = UGloamFx::Get(this))
				{
					Fx->Motes(EGloamMote::Splash, Centre, FVector::UpVector, 28, 380.f, 1.5f, 1.f, GloamRules::Class(Calling).GaugeColour);
				}
				GloamKitLib::Say(this, EGloamCue::Surfacing, Centre, 0.92f);
			}
		}
	}
	return bDone;
}

void UGloamVigilKit::Soon(float After, TFunction<void()> Do)
{
	if (!Active()) { return; }
	const TWeakObjectPtr<UGloamVigilKit> Weak(this);
	const uint32 Started = Generation;
	Caster->Later(After, [Weak, Started, Action = MoveTemp(Do)]()
	{
		const UGloamVigilKit* Hand = Weak.Get();
		if (Hand && Hand->Generation == Started && Hand->Active()) { Action(); }
	});
}

void UGloamVigilKit::Reset()
{
	++Generation;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (const int32 Handle : Pools) { Fx->EndPool(Handle); }
	}
	Pools.Reset();
	Seeds.Reset();
	Combo = Blows = Waves = Souls = 0;
	Steady = Hardened = HiddenEdge = StillStorm = StormRadius = 0.f;
	SoulYaw = 0.f;
	ComboLeft = Moving = MarksLeft = SpeedLeft = SpeedBoost = SafeLeft = GuardLeft = CounterLeft = 0.f;
	bGuardHit = false;
	GuardCast = FSkill();
}

void UGloamVigilKit::Step(float DeltaTime, uint32 Held)
{
	if (!Active()) { return; }
	if (ComboLeft > 0.f && (ComboLeft -= DeltaTime) <= 0.f) { Combo = 0; }
	SpeedLeft -= DeltaTime;
	SafeLeft -= DeltaTime;
	CounterLeft -= DeltaTime;
	if (GuardLeft > 0.f)
	{
		GuardLeft -= DeltaTime;
		const bool bWard = GuardCast.Spell == EGloamSpell::Shroud || GuardCast.Spell == EGloamSpell::FoamMantle ||
			(GloamReach::Is(GuardCast.Spell) && GloamReach::Technique(GuardCast.Spell).Form == GloamReach::EForm::Shell);
		if (GuardLeft <= 0.f || (bWard && Hero()->GetWard() <= 0.01f)) { EndGuard(); }
	}
	if (!Active()) { return; }
	if (!IsSecond() && Calling == EGloamHeroClass::Stormrunner)
	{
		Moving = GloamVigilLocal::MovingFast(Hero()) ? Moving + DeltaTime : 0.f;
		if (Moving > 0.f) { Caster->GainMana(8.f * DeltaTime); }
	}
	if (GloamReach::Is(Calling))
	{
		Hardened -= DeltaTime;
		HiddenEdge -= DeltaTime;
		StillStorm -= DeltaTime;
		const bool bMoving = GloamVigilLocal::MovingFast(Hero());
		Steady = bMoving ? 0.f : Steady + DeltaTime;
		using C = EGloamHeroClass;
		const bool bRunning = Calling == C::Falconer || Calling == C::Sparkmason || Calling == C::Emberfox;
		const bool bSteady = Calling == C::Anchorite || Calling == C::Saltknight || Calling == C::Ironclad || Calling == C::Hymnist;
		if (!IsSecond() && ((bRunning && bMoving) || (bSteady && Steady > .55f))) { Caster->GainMana(6.f * DeltaTime); }
		return;
	}
	if (Seeds.Num() == 0 && Souls == 0) { return; }
	MarksLeft -= DeltaTime;
	const bool bShow = MarksLeft <= 0.f;
	if (bShow) { MarksLeft = 0.24f; }
	UGloamFx* Fx = bShow ? UGloamFx::Get(this) : nullptr;
	for (auto It = Seeds.CreateIterator(); It; ++It)
	{
		AGloamCreature* Foe = It.Key().Get();
		It.Value() -= DeltaTime;
		if (!Foe || !Foe->IsUp() || It.Value() <= 0.f) { It.RemoveCurrent(); continue; }
		if (Fx)
		{
			Fx->Motes(EGloamMote::Leaf, Foe->GetActorLocation() + FVector(0, 0, 38), FVector::UpVector, 2, 62.f, 0.3f, 0.9f, FLinearColor(0.53f, 1.f, 0.23f));
		}
	}
	if (Fx && Souls > 0)
	{
		const FVector Here = Hero()->GetActorLocation();
		const FLinearColor Tint = GloamRules::Class(Calling).GaugeColour;
		for (int32 i = 0; i < Souls; ++i)
		{
			const float Yaw = SoulYaw + i * 360.f / Souls;
			Fx->Motes(EGloamMote::Star, Here + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(83, 0, 48)), FVector::UpVector, 1, 32.f, 0.12f, 0.76f, Tint);
		}
		SoulYaw = FMath::Fmod(SoulYaw + 18.f, 360.f);
	}
}

FString UGloamVigilKit::Meter() const
{
	if (!IsSecond() && GloamReach::Is(Calling))
	{
		return FString::Printf(TEXT("%s  %d / 4"),GloamReach::Crew(Calling).Branches[0],Waves);
	}
	switch (Calling)
	{
	case EGloamHeroClass::Tidecaller: return IsSecond() ? FString() : FString::Printf(TEXT("Wave  %d / %d"), Waves, Has(EGloamKeystone::TideTurn) ? 2 : 3);
	case EGloamHeroClass::Ashsmith: return IsSecond() ? FString() : FString::Printf(TEXT("Hammer  %d / 3"), Combo % 3);
	case EGloamHeroClass::Thornkeeper: return Seeds.Num() ? FString::Printf(TEXT("Seeds  %d"), Seeds.Num()) : FString();
	case EGloamHeroClass::Gravebinder: return FString::Printf(TEXT("Souls  %d / %d"), Souls, Has(EGloamKeystone::LongVigil) ? 8 : 5);
	case EGloamHeroClass::Stormrunner: return !IsSecond() && Moving > 0.f ? FString(TEXT("Charging")) : FString();
	default: return FString();
	}
}

float UGloamVigilKit::MoveFactor() const
{
	const float Brace = GuardLeft > 0.f && GuardCast.Spell == EGloamSpell::StaticVeil && GuardCast.First() ? 0.8f : 1.f;
	return Brace * (SpeedLeft > 0.f ? 1.f + SpeedBoost : 1.f);
}

void UGloamVigilKit::Haste(float Bonus, float Seconds)
{
	SpeedBoost = Bonus;
	SpeedLeft = Seconds;
}

void UGloamVigilKit::Guard(const FSkill& Skill)
{
	using S = EGloamSpell;
	GuardCast = Skill;
	GuardLeft = Skill.N.Seconds;
	bGuardHit = false;
	CounterLeft = 0.f;
	const bool bFoam = Skill.Spell == S::FoamMantle;
	const bool bShroud = Skill.Spell == S::Shroud;
	if (bFoam || bShroud)
	{
		const float Share = bFoam ? (Skill.First() ? 0.32f : 0.20f) : (Skill.First() ? 0.38f : 0.25f);
		Caster->TimedWard(Share * Skill.Gift, GuardLeft);
		if (bShroud && Skill.Rank >= 5) { Haste(0.25f, GuardLeft); }
	}
	if (Skill.Spell == S::StaticVeil && Skill.Rank >= 10) { Caster->GainMana(20.f * Skill.Gift); }
	if (Skill.Spell == S::IronApron && Skill.Second()) { Haste(0.3f, GuardLeft); }

	const bool bOpens = bShroud || (bFoam && Skill.Second()) || (Skill.Spell == S::IronApron && Skill.First())
		|| (Skill.Spell == S::StaticVeil && Skill.Second()) || (Skill.Spell == S::Barkskin && Skill.Second());
	if (bOpens)
	{
		Pulse(Skill.From, Skill.N.Radius, Skill.Hit);
		const FTargets Struck = GloamKitLib::StrikeRound(Caster, Skill.From, Skill.N.Radius, Skill.Hit);
		for (AGloamCreature* Each : Struck)
		{
			if (!IsValid(Each) || !Each->IsUp()) { continue; }
			if (bFoam) { Each->Root(1.f); }
			if (Skill.Spell == S::StaticVeil) { Each->Weaken(0.22f, 3.f); }
			if (Skill.Spell == S::Barkskin && Skill.Rank >= 10) { Seed(Each); }
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Skill.From, 150.f, 0.32f, Skill.Hit.Element);
		Fx->Motes(EGloamMote::Glint, Skill.From, FVector::UpVector, 15, 250.f, 0.54f, 1.2f, GloamRules::Class(Calling).GaugeColour);
	}
}

void UGloamVigilKit::EndGuard()
{
	const FSkill Skill = GuardCast;
	GuardLeft = 0.f;
	GuardCast = FSkill();
	if (GloamReach::Is(Skill.Spell))
	{
		const FGloamCredit Credit(Caster,Skill.Spell);
		using F = GloamReach::EForm;
		const F Form = GloamReach::Technique(Skill.Spell).Form;
		if (Form != F::Parry || !bGuardHit) { ReachRing(Feet(),Skill.N.Radius,Skill.Blow(1.f,190.f),true); }
		GloamKitLib::Say(this, EGloamCue::WardBreak, Feet(), .86f);
		return;
	}
	if (Skill.Spell == EGloamSpell::Shroud)
	{
		if (Skill.Rank >= 10) { Bind(1); }
		if (!Skill.Second()) { return; }
	}
	if (Skill.Spell == EGloamSpell::Barkskin) { return; }
	const FGloamCredit Credit(Caster, Skill.Spell);
	const FVector At = Feet();
	const bool bApron = Skill.Spell == EGloamSpell::IronApron;
	const bool bDouble = bApron && bGuardHit && Skill.Rank >= 10;
	const FGloamHit Hit = Skill.Blow(bDouble ? 2.f : 1.f, 150.f);
	Pulse(At, Skill.N.Radius, Hit, true);
	GloamKitLib::Say(this, EGloamCue::WardBreak, At, 0.93f);
	for (AGloamCreature* Foe : GloamKitLib::StrikeRound(Caster, At, Skill.N.Radius, Hit))
	{
		if (!IsValid(Foe) || !Foe->IsUp()) { continue; }
		if (Skill.Second() && bApron) { Foe->Weaken(0.28f, 5.f); }
		if (Skill.Second() && (Skill.Spell == EGloamSpell::FoamMantle || Skill.Spell == EGloamSpell::Shroud)) { Foe->Root(1.f); }
	}
}

void UGloamVigilKit::Thorns()
{
	const FSkill Skill = GuardCast;
	const bool bApron = Skill.Spell == EGloamSpell::IronApron;
	if (bApron) { Caster->GainMana(8.f); }
	const FGloamCredit Credit(Caster, Skill.Spell);
	Soon(0.f, [this, Skill, bApron]()
	{
		const FVector At = Feet();
		const FGloamHit Hit = Skill.Blow(bApron ? 0.65f : 1.f);
		Pulse(At, Skill.N.Radius, Hit);
		for (AGloamCreature* Foe : GloamKitLib::StrikeRound(Caster, At, Skill.N.Radius, Hit))
		{
			if (!bApron && IsValid(Foe) && Foe->IsUp())
			{
				if (Skill.First()) { Foe->Root(1.f); }
				if (Skill.Rank >= 10) { Seed(Foe); }
			}
		}
	});
}

float UGloamVigilKit::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	if (GloamReach::Is(Calling)) { return ReachBlock(Hit); }
	if (SafeLeft > 0.f)
	{
		Hit.bStatus = false;
		Hit.PushSpeed = 0.f;
		return 0.f;
	}
	const float Base = Hit.Amount * (Has(EGloamKeystone::StormEye) && GloamVigilLocal::MovingFast(Hero()) ? 0.82f : 1.f);
	if (GuardLeft <= 0.f || Hit.Amount <= 0.f) { return Base; }
	bGuardHit = true;
	if (Hit.bStatus && CounterLeft <= 0.f && (GuardCast.Spell == EGloamSpell::Barkskin ||
		(GuardCast.Spell == EGloamSpell::IronApron && Has(EGloamKeystone::SootCoat))))
	{
		CounterLeft = 0.5f;
		Thorns();
	}
	switch (GuardCast.Spell)
	{
	case EGloamSpell::IronApron: return Base * (GuardCast.Rank >= 5 ? 0.4f : 0.55f);
	case EGloamSpell::Barkskin: return Base * 0.65f;
	case EGloamSpell::StaticVeil: return Base * (GuardCast.First() ? 0.5f : 0.7f);
	default: return Base;
	}
}

bool UGloamVigilKit::TurnsShots() const
{
	return GuardLeft > 0.f && (GuardCast.Spell == EGloamSpell::StaticVeil ||
		(GuardCast.Spell == EGloamSpell::FoamMantle && GuardCast.Rank >= 10));
}

float UGloamVigilKit::HarmFactor(const AGloamCreature* Victim, EGloamSpell Which) const
{
	if (!Victim || IsSecond()) { return 1.f; }
	switch (Calling)
	{
	case EGloamHeroClass::Tidecaller: return Victim->IsChilled() && Has(EGloamKeystone::Downswell) ? 1.25f : 1.f;
	case EGloamHeroClass::Ashsmith: return Victim->IsScorched() && Has(EGloamKeystone::RedMetal) ? 1.25f : 1.f;
	case EGloamHeroClass::Thornkeeper: return Victim->IsRootedNow() && Has(EGloamKeystone::DeepRoots) ? 1.3f : 1.f;
	case EGloamHeroClass::Stormrunner:
		return (Victim->IsJolted() && Has(EGloamKeystone::LiveCurrent) ? 1.25f : 1.f) *
			(Has(EGloamKeystone::StormEye) && !GloamVigilLocal::MovingFast(Hero()) ? 1.25f : 1.f);
	default: return 1.f;
	}
}

void UGloamVigilKit::Struck(AGloamCreature* Victim, EGloamSpell Which)
{
	if (!Victim || IsSecond()) { return; }
	switch (Which)
	{
	case EGloamSpell::BriarArrow:
		if (Has(EGloamKeystone::DeepRoots) && Seeds.Contains(Victim)) { Victim->Root(1.f); }
		Seed(Victim);
		break;
	case EGloamSpell::ArcKnife:
		if (Has(EGloamKeystone::LiveCurrent) && Victim->IsJolted()) { Caster->GainMana(5.f); }
		break;
	case EGloamSpell::ForgeBlow:
		if (Has(EGloamKeystone::RedMetal) && Victim->IsScorched()) { Caster->GainMana(4.f); }
		break;
	case EGloamSpell::SoulThread:
		if (++Blows >= (Has(EGloamKeystone::BoneChorus) ? 2 : 3)) { Bind(1); Blows = 0; }
		if (Caster->RankOf(Which) >= 10 && Hero()) { Hero()->Heal(Hero()->GetMaxHealth() * 0.01f); }
		break;
	default: break;
	}
}

void UGloamVigilKit::Dodged(const FVector& From)
{
	if (!Active()) { return; }
	if (!IsSecond() && (Calling == EGloamHeroClass::Rimeblade || Calling == EGloamHeroClass::Dunestalker ||
		Calling == EGloamHeroClass::Mothdancer || Calling == EGloamHeroClass::Revenant))
	{
		Waves = FMath::Min(3, Waves + 1);
	}
	if (Has(EGloamKeystone::Breakwater))
	{
		const FGloamCredit Credit(Caster, EGloamSpell::None);
		Caster->TimedWard(0.08f, 3.f);
		FGloamHit Hit;
		Hit.Origin = From;
		Hit.Element = EGloamElement::Brine;
		Hit.Amount = Caster->PowerDamage(0.8f, Hit.Element);
		Pulse(From, 300.f, Hit);
		GloamKitLib::StrikeRound(Caster, From, 300.f, Hit);
	}
	if (Has(EGloamKeystone::RunningStart))
	{
		Caster->GainMana(20.f);
		Caster->ClearCooldown(EGloamSpell::FlashLine);
	}
}

void UGloamVigilKit::FoeFell(AGloamCreature* Who)
{
	if (!Who) { return; }
	Seeds.Remove(Who);
	if (!IsSecond() && Calling == EGloamHeroClass::Gravebinder) { Bind(1); }
	if (Has(EGloamKeystone::BoneChorus)) { Caster->GainMana(8.f); }
	if (Has(EGloamKeystone::Downswell) && Who->IsChilled()) { Caster->GainMana(7.f); }
}

void UGloamVigilKit::Bind(int32 Count)
{
	if (!Active() || Count <= 0) { return; }
	const int32 Max = Has(EGloamKeystone::LongVigil) ? 8 : 5;
	const int32 Before = Souls;
	Souls = FMath::Min(Max, Souls + Count);
	if (Before != Souls)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Star, Hero()->HandAt(), FVector::UpVector, 5, 110.f, 0.55f, 1.2f, GloamRules::Class(Calling).GaugeColour);
			if (Souls == Max) { Fx->Cue(EGloamCue::WispChime, Feet(), 1.22f); }
		}
	}
}

void UGloamVigilKit::Seed(AGloamCreature* Victim)
{
	if (!IsValid(Victim) || !Victim->IsUp() || !Active()) { return; }
	const bool bNew = !Seeds.Contains(Victim);
	Seeds.Add(Victim, 8.f);
	if (bNew && Caster->RankOf(EGloamSpell::BriarArrow) >= 10) { Victim->Weaken(0.2f, 2.f); }
}
