#include "GloamGround.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamDailyDive.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamSky.h"
#include "GloamSunkRules.h"
#include "GloamTell.h"
#include "GloamWizard.h"
#include "Hero/GloamBrews.h"
#include "Hero/GloamLifeHand.h"
#include "Hero/GloamSpellCaster.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamGroundLocal
{
	constexpr float HalfCell = GloamConst::CellSize * 0.5f;
	constexpr float Low = 8.f;                  // height at which volt runs through water
	constexpr float SightHeight = 75.f;         // as everywhere: over the rim of the well, under every wall
	constexpr float LookEvery = 0.25f;
	constexpr float DripEvery = 0.45f;
	constexpr float DripReach = 2200.f;
	constexpr float JoinSeconds = 0.22f;
	constexpr float IdleRest = 0.15f;           // after volt on a wet foe with nobody else near

	FVector OnFloor(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
	FVector2D Flat(const FVector& At) { return FVector2D(At.X, At.Y); }

	// These pass over the water. Brine still wets them.
	bool Flies(EGloamFoeKind Kind) { return Kind == EGloamFoeKind::CinderMoth || Kind == EGloamFoeKind::StarOwl || Kind == EGloamFoeKind::InkRay; }
}

UGloamWetGround* UGloamWetGround::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGloamWetGround>() : nullptr;
}

TStatId UGloamWetGround::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamWetGround, STATGROUP_Tickables); }

void UGloamWetGround::Deinitialize()
{
	Clear(true);
	Super::Deinitialize();
}

double UGloamWetGround::Clock() const { return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0; }

// ---------------------------------------------------------------- What it is told

void UGloamWetGround::CreatureStruck(AGloamCreature& Who, const FGloamHit& Hit, float Raw, AActor* Causer)
{
	if (!GloamReactions::IsOn() || Who.GetTeam() != EGloamTeam::Foe) { return; }
	AGloamFoe* Foe = ::Cast<AGloamFoe>(&Who);
	UGloamWetGround* Ground = Foe ? Get(Foe) : nullptr;
	if (Ground) { Ground->React(*Foe, Hit, Raw, Causer); }
}

void UGloamWetGround::FoeStruckFloor(AGloamFoe& Foe, const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit)
{
	if (Hit.Element != EGloamElement::Volt || Hit.Amount <= 0.f || !GloamReactions::IsOn()) { return; }
	if (UGloamWetGround* Ground = Get(&Foe)) { Ground->RunToHero(Foe, From, To, HalfWidth, Hit); }
}

// Puddles are noted while the trial is off as well, so that it can be switched on in the middle of a fight.
void UGloamWetGround::PuddleLaid(const AActor* On, float Radius, EGloamElement Element, bool bHeroMade)
{
	UGloamWetGround* Ground = On && Element == EGloamElement::Brine && Radius > 0.f ? Get(On) : nullptr;
	if (!Ground) { return; }
	FPuddle One;
	One.On = On;
	One.Radius = Radius;
	One.bOnActor = true;
	One.bHeroMade = bHeroMade;
	Ground->AddPuddle(MoveTemp(One));
}

void UGloamWetGround::PuddleLaidAt(const UObject* WorldContext, const FVector& At, float Radius, float Seconds, EGloamElement Element, bool bHeroMade)
{
	UGloamWetGround* Ground = Element == EGloamElement::Brine && Radius > 0.f ? Get(WorldContext) : nullptr;
	if (!Ground) { return; }
	FPuddle One;
	One.At = At;
	One.Radius = Radius;
	One.Until = Ground->Clock() + GloamSky::Stay(EGloamElement::Brine, Seconds);
	One.bHeroMade = bHeroMade;
	Ground->AddPuddle(MoveTemp(One));
}

void UGloamWetGround::AddPuddle(FPuddle&& One)
{
	Puddles.RemoveAll([this](const FPuddle& Each) { return !IsThere(Each); });
	Puddles.Add(MoveTemp(One));
}

bool UGloamWetGround::IsThere(const FPuddle& One) const { return One.bOnActor ? One.On.IsValid() : One.Until > Clock(); }

FVector UGloamWetGround::MiddleOf(const FPuddle& One)
{
	const AActor* On = One.On.Get();
	return On ? On->GetActorLocation() : One.At;
}

// ---------------------------------------------------------------- Who and what is wet

bool UGloamWetGround::IsWetAt(const FVector& At, bool bHeroMade) const
{
	if (GloamSky::IsWet()) { return true; }                    // it rains on everybody
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && Mode->SurfaceAt(At) == EGloamSurface::Water) { return true; }
	for (const FPuddle& One : Puddles)
	{
		if ((bHeroMade || !One.bHeroMade) && IsThere(One) && FVector::DistSquared2D(MiddleOf(One), At) <= FMath::Square(One.Radius)) { return true; }
	}
	return false;
}

bool UGloamWetGround::Wades(const AGloamFoe& Foe) const
{
	return !Foe.IsBuried() && !GloamGroundLocal::Flies(Foe.GetKind()) && IsWetAt(Foe.GetActorLocation(), true);
}

bool UGloamWetGround::IsWet(const AGloamFoe& Foe) const
{
	const FWetness* Known = Wets.Find(TWeakObjectPtr<AGloamFoe>(const_cast<AGloamFoe*>(&Foe)));
	return (Known && Known->Until > Clock()) || Wades(Foe) || GloamSunk::IsUnder(Foe.GetActorLocation());
}

void UGloamWetGround::MakeWet(AGloamFoe& Foe, float Seconds, bool bShown)
{
	const double Time = Clock();
	FWetness& State = Wets.FindOrAdd(TWeakObjectPtr<AGloamFoe>(&Foe));
	const bool bNew = State.Until <= Time;
	State.Until = FMath::Max(State.Until, Time + Seconds);
	if (!bNew) { return; }
	State.NextDrip = Time + GloamGroundLocal::DripEvery;
	if (UGloamFx* Fx = bShown ? UGloamFx::Get(this) : nullptr)
	{
		Fx->Motes(EGloamMote::Splash, Foe.GetActorLocation() + FVector(0.0, 0.0, 30.0), FVector::UpVector, 9, 210.f, 0.8f, 0.9f, GloamElementColour(EGloamElement::Brine));
	}
}

// Whoever stands in water is wet, and stays so for a moment outside it. Wet foes drip, so that one can see whom volt will find.
void UGloamWetGround::TickWet()
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return; }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && Foe->IsAwake() && Wades(*Foe)) { MakeWet(*Foe, GloamReactions::WadeSeconds, false); }
	}

	const double Time = Clock();
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	for (auto It = Wets.CreateIterator(); It; ++It)
	{
		const AGloamFoe* Foe = It.Key().Get();
		if (!Foe || !Foe->IsUp() || It.Value().Until <= Time)
		{
			It.RemoveCurrent();
			continue;
		}
		if (!Fx || !Hero || It.Value().NextDrip > Time || Foe->IsBuried()
			|| FVector::DistSquared2D(Hero->GetActorLocation(), Foe->GetActorLocation()) > FMath::Square(GloamGroundLocal::DripReach)) { continue; }
		It.Value().NextDrip = Time + GloamGroundLocal::DripEvery;
		Fx->Motes(EGloamMote::Splash, Foe->GetActorLocation() + FVector(0.0, 0.0, 20.0), FVector::DownVector, 3, 60.f, 0.9f, 0.7f, GloamElementColour(EGloamElement::Brine));
	}
	for (auto It = StunAfter.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || It.Value() <= Time) { It.RemoveCurrent(); }
	}
}

// ---------------------------------------------------------------- The rules at work

void UGloamWetGround::React(AGloamFoe& Foe, const FGloamHit& Hit, float Raw, AActor* Causer)
{
	if (Hit.Element == EGloamElement::Brine) { MakeWet(Foe, GloamReactions::WetSeconds, true); }
	if (bLanding || Raw <= 0.f) { return; }
	uint8 States = GloamReactions::Dry;
	if (IsWet(Foe)) { States |= GloamReactions::Wet; }
	if (Foe.IsChilled()) { States |= GloamReactions::Chilled; }
	if (Foe.IsScorched()) { States |= GloamReactions::Scorched; }
	if (States == GloamReactions::Dry) { return; }
	for (const GloamReactions::FRow& Row : GloamReactions::Table())
	{
		if (GloamReactions::Answers(Row, Hit.Element, States, Hit.bStatus) && Run(Row, Foe, Raw, Causer)) { return; }
	}
}

bool UGloamWetGround::Run(const GloamReactions::FRow& Row, AGloamFoe& Foe, float Raw, AActor* Causer)
{
	switch (Row.Reaction)
	{
	case EGloamReaction::Shock:
	{
		GloamReactions::FRow Wide = GloamSunk::Shock(Row, Foe.GetActorLocation());        // the mark Wide waters, and what else reaches further
		GloamLifeWorld::Widen(this, Wide);
		return StartShock(Wide, Foe, Raw, Causer);
	}
	case EGloamReaction::Steam: return GloamSunk::Bubbles(Foe);         // under water only, see GloamSunkRules.h
	default:                    return false;           // Explosion gets its case here
	}
}

bool UGloamWetGround::StartShock(const GloamReactions::FRow& Row, AGloamFoe& Foe, float Raw, AActor* Causer)
{
	using namespace GloamGroundLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamCreature* By = ::Cast<AGloamCreature>(Causer);
	const bool bHeroSide = GloamSides::IsHeroSide(By);
	float& Rest = bHeroSide ? HeroRest : FloorRest;
	if (!Mode || Rest > 0.f) { return false; }

	// Everybody and everything wet around, the struck foe first.
	FShock Shock;
	TArray<GloamReactions::FNode> Nodes;
	const FVector Middle = Foe.GetActorLocation();
	const auto AddBody = [&Shock, &Nodes](AGloamFoe* Who)
	{
		GloamReactions::FNode& Node = Nodes.AddDefaulted_GetRef();
		Node.At = Flat(Who->GetActorLocation());
		Node.bBody = true;
		Shock.Bodies.Add(Who);
		Shock.Spots.Add(Who->GetActorLocation());
		Shock.Sizes.Add(0.f);
	};
	AddBody(&Foe);
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Other = Entry.Get();
		if (!Other || Other == &Foe || !Other->IsUp() || Other->IsBuried()) { continue; }
		if (FVector::DistSquared2D(Middle, Other->GetActorLocation()) <= FMath::Square(Row.Reach) && IsWet(*Other)) { AddBody(Other); }
	}
	if (Nodes.Num() > 1)
	{
		const int32 FirstGround = Nodes.Num();
		AddGround(Middle, Row.Reach, true, Nodes);
		for (int32 Index = FirstGround; Index < Nodes.Num(); ++Index)
		{
			Shock.Bodies.AddDefaulted();
			Shock.Spots.Add(FVector(Nodes[Index].At, Low));
			Shock.Sizes.Add(FMath::Max(Nodes[Index].Half, Nodes[Index].Round));
		}
		Shock.Way = GloamReactions::Spread(Nodes, 0, Row, [this, &Nodes](int32 A, int32 B) { return MayPass(Nodes[A], Nodes[B]); });
	}
	if (Shock.Way.Num() < 2)
	{
		Rest = IdleRest;                        // nobody to pass it to; do not look again with every shot
		return false;
	}
	Rest = Row.Rest;

	Shock.Causer = Causer;
	Shock.StepSeconds = Row.StepSeconds;
	Shock.Amount = Raw * Row.Share;
	const AGloamWizard* Hero = bHeroSide ? AGloamWizard::Find(this) : nullptr;
	if (const UGloamSpellCaster* Caster = Hero ? Hero->GetCaster() : nullptr)
	{
		// Between two bounds, so that neither a tiny spark is wasted nor a falling star doubled.
		const float One = Caster->PowerDamage(1.f, EGloamElement::Volt);
		Shock.Amount = FMath::Clamp(Shock.Amount, One * Row.Least, One * Row.Most);
	}
	Shock.Amount *= UGloamDailyDive::ReactionScale(this);
	Shock.Amount *= FGloamBrews::TakeSalt(Causer);      // the brew Salt from the garden

	Wets.Remove(TWeakObjectPtr<AGloamFoe>(&Foe));       // the volt dries it: brine again before the next one, unless it stands in water
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Middle, 120.f, 0.25f, EGloamElement::Volt);
		Fx->Motes(EGloamMote::Spark, Middle, FVector::UpVector, 16, 380.f, 0.9f, 1.f, GloamElementColour(EGloamElement::Volt));
		Fx->Cue(EGloamCue::HazardHit, Middle, 1.3f);
	}
	int32 Struck = 0;
	for (int32 Index = 1; Index < Shock.Way.Num(); ++Index) { Struck += Nodes[Shock.Way[Index].Node].bBody ? 1 : 0; }
	UE_LOG(LogGloam, Log, TEXT("SHOCK by %s: %d foes, %d pieces of wet ground, %d steps deep, %.0f damage at first"), bHeroSide ? TEXT("the hero") : TEXT("the floor"),
		Struck, Shock.Way.Num() - 1 - Struck, Shock.Way.Last().Step, Shock.Amount);
	Shocks.Add(MoveTemp(Shock));
	if (bHeroSide) { GloamTell::Reaction(this, TEXT("Shock"), Middle, Struck); }
	return true;
}

void UGloamWetGround::Land(FShock& Shock, int32 Index)
{
	const GloamReactions::FStep Step = Shock.Way[Index];
	const int32 Before = Shock.Way[Step.From].Node;
	AGloamFoe* Giver = Shock.Bodies[Before].Get();
	AGloamFoe* Foe = Shock.Bodies[Step.Node].Get();
	if (Giver) { Shock.Spots[Before] = Giver->GetActorLocation(); }
	if (Foe) { Shock.Spots[Step.Node] = Foe->GetActorLocation(); }
	const FVector From = Shock.Spots[Before];
	const FVector At = Shock.Spots[Step.Node];
	const float Size = Shock.Sizes[Step.Node];
	const FLinearColor Violet = GloamElementColour(EGloamElement::Volt);

	Join(Giver, From, Foe, At);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx && Shock.Sounded < Step.Step)
	{
		Shock.Sounded = Step.Step;              // one sound for each step, higher every time, however many it reaches
		Fx->Cue(EGloamCue::CoilHum, At, FMath::Min(1.f + 0.06f * Step.Step, 1.8f));
	}
	if (Size > 0.f)
	{
		if (Fx)
		{
			Fx->Ring(At, Size * 0.95f, 0.35f, EGloamElement::Volt);
			Fx->Motes(EGloamMote::Spark, At, FVector::UpVector, 6, 260.f, 0.8f, 0.8f, Violet);
		}
		return;
	}
	if (!Foe || !Foe->IsUp() || Foe->IsBuried()) { return; }

	if (Fx) { Fx->Motes(EGloamMote::Spark, At, FVector::UpVector, 9, 320.f, 0.9f, 1.f, Violet); }
	if (UGloamBody* Skinned = Foe->FindComponentByClass<UGloamBody>()) { Skinned->Flash(); }
	else if (UGloamPuppet* Doll = Foe->GetPuppet()) { Doll->Flash(); }

	const TWeakObjectPtr<AGloamFoe> Key(Foe);
	const double Time = Clock();
	const double* Held = StunAfter.Find(Key);
	const bool bStagger = !Held || *Held <= Time;
	if (bStagger) { StunAfter.Add(Key, Time + GloamReactions::StunSeconds); }
	Wets.Remove(Key);

	// Not a blow but a share of one: no jolt of its own, no hit stop, and neither a door nor a mirror is in its way.
	FGloamHit Hit;
	Hit.Amount = Shock.Amount * Step.Strength;
	Hit.Element = EGloamElement::Volt;
	Hit.bStatus = false;
	Hit.bStagger = bStagger;
	Hit.Origin = From;
	const TGuardValue<bool> Guard(bLanding, true);
	Foe->TakeHit(Hit, Shock.Causer.Get());      // last: it may fell it
}

void UGloamWetGround::Join(AActor* From, const FVector& FromAt, AActor* To, const FVector& ToAt)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	if (!From || !To)
	{
		Fx->Beam(FromAt, ToAt, 10.f, GloamGroundLocal::JoinSeconds, EGloamElement::Volt);
		return;
	}
	if (const int32 Handle = Fx->Chain(From->GetRootComponent(), To->GetRootComponent(), EGloamElement::Volt))
	{
		FJoin& Made = Joins.AddDefaulted_GetRef();
		Made.Handle = Handle;
		Made.Left = GloamGroundLocal::JoinSeconds;
	}
}

void UGloamWetGround::AddGround(const FVector& Around, float Reach, bool bHeroMade, TArray<GloamReactions::FNode>& Out) const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return; }
	const FGloamFloorInfo& Facts = Mode->GetFloorInfo();
	const FIntPoint Middle = Facts.WorldToCell(Around);
	const int32 Wide = FMath::CeilToInt32(Reach / GloamConst::CellSize);
	for (int32 Y = Middle.Y - Wide; Y <= Middle.Y + Wide; ++Y)
	{
		for (int32 X = Middle.X - Wide; X <= Middle.X + Wide; ++X)
		{
			const FIntPoint Cell(X, Y);
			if (!Facts.IsOpen(Cell)) { continue; }
			const FVector At = Facts.CellToWorld(Cell);
			if (FVector::DistSquared2D(At, Around) > FMath::Square(Reach) || Mode->SurfaceAt(At) != EGloamSurface::Water) { continue; }
			GloamReactions::FNode& Node = Out.AddDefaulted_GetRef();
			Node.At = GloamGroundLocal::Flat(At);
			Node.Half = GloamGroundLocal::HalfCell;
		}
	}
	for (const FPuddle& One : Puddles)
	{
		if ((One.bHeroMade && !bHeroMade) || !IsThere(One)) { continue; }
		const FVector At = MiddleOf(One);
		if (FVector::DistSquared2D(At, Around) > FMath::Square(Reach)) { continue; }
		GloamReactions::FNode& Node = Out.AddDefaulted_GetRef();
		Node.At = GloamGroundLocal::Flat(At);
		Node.Round = One.Radius;
	}
}

// What touches passes. Over a gap, a wall stops it.
bool UGloamWetGround::MayPass(const GloamReactions::FNode& A, const GloamReactions::FNode& B) const
{
	if (GloamReactions::Gap(A, B) <= 1.0) { return true; }
	const UWorld* World = GetWorld();
	if (!World) { return false; }
	const FVector2D Start = GloamReactions::Nearest(A, B.At);
	const FVector2D End = GloamReactions::Nearest(B, A.At);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamShockWay), false);
	FHitResult Block;
	return !World->LineTraceSingleByObjectType(Block, FVector(Start, GloamGroundLocal::SightHeight), FVector(End, GloamGroundLocal::SightHeight),
		FCollisionObjectQueryParams(ECC_WorldStatic), Params) || Block.bStartPenetrating;
}

// ---------------------------------------------------------------- Foes use it too

// A volt attack that touches water runs through it to a hero who stands in the same water. It never hurts on the way: a mark
// appears where the hero is by then, and only who is still in the mark and still in the water is shocked.
void UGloamWetGround::RunToHero(AGloamFoe& Foe, const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit)
{
	using namespace GloamGroundLocal;
	if (LiveRest > 0.f) { return; }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero || !Hero->IsUp()) { return; }
	const FVector Feet = OnFloor(Hero->GetActorLocation());
	if (!IsWetAt(Feet, false)) { return; }

	const GloamReactions::FRow& Row = GloamReactions::RowOf(EGloamReaction::Shock);
	TArray<GloamReactions::FNode> Nodes;
	GloamReactions::FNode& Strike = Nodes.AddDefaulted_GetRef();
	Strike.At = Flat(FMath::ClosestPointOnSegment(OnFloor(Feet), OnFloor(From), OnFloor(To)));
	Strike.Round = HalfWidth;
	GloamReactions::FNode& Goal = Nodes.AddDefaulted_GetRef();
	Goal.At = Flat(Feet);
	Goal.bBody = true;
	AddGround(Feet, Row.Reach, false, Nodes);           // moves the list: Strike and Goal end here
	bool bTouches = false;
	for (int32 Index = 2; Index < Nodes.Num() && !bTouches; ++Index) { bTouches = GloamReactions::Gap(Nodes[0], Nodes[Index]) <= 0.0; }
	if (!bTouches) { return; }

	const TArray<GloamReactions::FStep> Way = GloamReactions::Spread(Nodes, 0, Row, [this, &Nodes](int32 A, int32 B) { return MayPass(Nodes[A], Nodes[B]); });
	const int32 Last = Way.IndexOfByPredicate([](const GloamReactions::FStep& Step) { return Step.Node == 1; });
	if (Last == INDEX_NONE) { return; }

	LiveRest = GloamReactions::LiveRest;
	FLive& One = Lives.AddDefaulted_GetRef();
	for (int32 Index = Last; Index != INDEX_NONE; Index = Way[Index].From) { One.Way.Insert(FVector(Nodes[Way[Index].Node].At, Low), 0); }
	One.Causer = &Foe;
	One.Amount = Hit.Amount * GloamReactions::LiveShare * Way[Last].Strength;
	UE_LOG(LogGloam, Log, TEXT("LIVE WATER: volt of %s runs to the hero in %d steps"), *Foe.GetFoeName().ToString(), Way[Last].Step);
}

bool UGloamWetGround::TickLive(FLive& One, float DeltaTime)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const FLinearColor Violet = GloamElementColour(EGloamElement::Volt);
	One.Age += DeltaTime;
	if (!One.bMarked)
	{
		const float Every = GloamReactions::RowOf(EGloamReaction::Shock).StepSeconds;
		while (One.Next < One.Way.Num() && One.Next * Every <= One.Age)
		{
			Join(nullptr, One.Way[One.Next - 1], nullptr, One.Way[One.Next]);
			if (Fx) { Fx->Cue(EGloamCue::CoilHum, One.Way[One.Next], FMath::Min(0.8f + 0.06f * One.Next, 1.5f)); }
			++One.Next;
		}
		if (One.Next < One.Way.Num()) { return true; }
		// The hero may have left the water by now: then it is over.
		if (!Hero || !Hero->IsUp() || !IsWetAt(GloamGroundLocal::OnFloor(Hero->GetActorLocation()), false)) { return false; }
		One.bMarked = true;
		One.Age = 0.f;
		One.At = GloamGroundLocal::OnFloor(Hero->GetActorLocation());
		if (Fx)
		{
			One.Warning = Fx->WarnCircle(One.At, GloamReactions::LiveRadius, GloamReactions::LiveWarning);
			Fx->Cue(EGloamCue::HazardWarn, One.At, 1.4f);
		}
		return true;
	}
	if (One.Age < GloamReactions::LiveWarning)
	{
		if (Fx && One.Age >= One.NextSpark)
		{
			One.NextSpark = One.Age + 0.12f;
			const FVector Aside = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * (GloamReactions::LiveRadius * FMath::Sqrt(FMath::FRand()));
			Fx->Motes(EGloamMote::Spark, One.At + Aside + FVector(0.0, 0.0, GloamGroundLocal::Low), FVector::UpVector, 3, 190.f, 0.7f, 0.7f, Violet);
		}
		return true;
	}

	if (Fx)
	{
		Fx->Ring(One.At, GloamReactions::LiveRadius, 0.3f, EGloamElement::Volt);
		Fx->Motes(EGloamMote::Spark, One.At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 22, 420.f, 0.7f, 1.f, Violet);
		Fx->Cue(EGloamCue::HazardHit, One.At, 1.25f);
	}
	FGloamHit Hit;
	Hit.Amount = One.Amount;
	Hit.Element = EGloamElement::Volt;
	Hit.Origin = One.At;
	int32 Struck = 0;
	const TArray<TWeakObjectPtr<AGloamCreature>> Friends = AGloamCreature::HeroSide(GetWorld());     // a copy: the list renews itself
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Friends)
	{
		AGloamCreature* Friend = Entry.Get();
		if (!Friend || !Friend->IsUp()) { continue; }
		const FVector Feet = GloamGroundLocal::OnFloor(Friend->GetActorLocation());
		if (FVector::DistSquared2D(Feet, One.At) > FMath::Square(GloamReactions::LiveRadius) || !IsWetAt(Feet, false)) { continue; }
		++Struck;
		Friend->TakeHit(Hit, One.Causer.Get());
	}
	UE_LOG(LogGloam, Log, TEXT("LIVE WATER: %d of the hero's side stood in it, %.0f damage each"), Struck, One.Amount);
	return false;
}

// ---------------------------------------------------------------- Every frame

void UGloamWetGround::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || !Mode->IsFloorReady())
	{
		Clear(true);
		return;
	}
	if (!GloamReactions::IsOn())
	{
		Clear(false);
		return;
	}
	HeroRest = FMath::Max(HeroRest - DeltaTime, 0.f);
	FloorRest = FMath::Max(FloorRest - DeltaTime, 0.f);
	LiveRest = FMath::Max(LiveRest - DeltaTime, 0.f);
	LookLeft -= DeltaTime;
	if (LookLeft <= 0.f)
	{
		LookLeft = GloamGroundLocal::LookEvery;
		TickWet();
	}

	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 Index = Joins.Num() - 1; Index >= 0; --Index)
	{
		if ((Joins[Index].Left -= DeltaTime) > 0.f) { continue; }
		if (Fx) { Fx->EndPool(Joins[Index].Handle); }
		Joins.RemoveAtSwap(Index);
	}

	// Nothing is added to Shocks while one lands (bLanding), so these places hold.
	for (int32 Index = Shocks.Num() - 1; Index >= 0; --Index)
	{
		FShock& Shock = Shocks[Index];
		Shock.Age += DeltaTime;
		while (Shock.Next < Shock.Way.Num() && Shock.Way[Shock.Next].Step * Shock.StepSeconds <= Shock.Age)
		{
			const int32 Due = Shock.Next++;
			Land(Shock, Due);
		}
		if (Shock.Next >= Shock.Way.Num()) { Shocks.RemoveAt(Index); }
	}

	// Taken out while it runs: a shock on the hero may make a foe strike back, and that may start another.
	TArray<FLive> Running = MoveTemp(Lives);
	Lives.Reset();
	for (FLive& One : Running)
	{
		if (TickLive(One, DeltaTime)) { Lives.Add(MoveTemp(One)); }
	}
}

void UGloamWetGround::Clear(bool bPuddles)
{
	if (Joins.Num() > 0 || Lives.Num() > 0)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			for (const FJoin& One : Joins) { Fx->EndPool(One.Handle); }
			for (const FLive& One : Lives)
			{
				if (One.Warning != 0) { Fx->CancelWarning(One.Warning); }
			}
		}
	}
	Joins.Reset();
	Lives.Reset();
	Shocks.Reset();
	Wets.Reset();
	StunAfter.Reset();
	HeroRest = FloorRest = LiveRest = LookLeft = 0.f;
	if (bPuddles) { Puddles.Reset(); }
}

FString UGloamWetGround::Report() const
{
	int32 There = 0;
	for (const FPuddle& One : Puddles) { There += IsThere(One) ? 1 : 0; }
	int32 Soaked = 0;
	int32 Standing = 0;
	if (const AGloamGameMode* Mode = AGloamGameMode::Get(this))
	{
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			const AGloamFoe* Foe = Entry.Get();
			if (!Foe || !Foe->IsUp()) { continue; }
			++Standing;
			Soaked += IsWet(*Foe) ? 1 : 0;
		}
	}
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	return FString::Printf(TEXT("trial %s, %d of %d foes wet, %d puddles, %d shocks and %d live waters running, hero %s"), GloamReactions::IsOn() ? TEXT("on") : TEXT("off"),
		Soaked, Standing, There, Shocks.Num(), Lives.Num(), Hero && IsWetAt(GloamGroundLocal::OnFloor(Hero->GetActorLocation()), false) ? TEXT("in water") : TEXT("on dry ground"));
}

// ---------------------------------------------------------------- Commands

#if !UE_BUILD_SHIPPING
namespace GloamGroundLocal
{
	void WetCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (const UGloamWetGround* Ground = UGloamWetGround::Get(World)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Trial.Wet: %s"), *Ground->Report()); }
	}

	// To the nearest cell of water that has water on all four sides, or at least to any water.
	void WaterCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Mode || !Hero || !Mode->IsFloorReady()) { return; }
		const FGloamFloorInfo& Facts = Mode->GetFloorInfo();
		const auto Water = [Mode, &Facts](const FIntPoint& Cell) { return Facts.IsOpen(Cell) && Mode->SurfaceAt(Facts.CellToWorld(Cell)) == EGloamSurface::Water; };
		double Best = TNumericLimits<double>::Max();
		FVector Goal = FVector::ZeroVector;
		for (int32 Y = 0; Y < Facts.Height; ++Y)
		{
			for (int32 X = 0; X < Facts.Width; ++X)
			{
				const FIntPoint Cell(X, Y);
				const FVector At = Facts.CellToWorld(Cell);
				if (!Water(Cell) || !Mode->IsWalkable(At)) { continue; }
				const bool bWide = Water(Cell + FIntPoint(1, 0)) && Water(Cell - FIntPoint(1, 0)) && Water(Cell + FIntPoint(0, 1)) && Water(Cell - FIntPoint(0, 1));
				const double Far = FVector::Dist2D(At, Hero->GetActorLocation()) + (bWide ? 0.0 : 1.0e6);
				if (Far < Best) { Best = Far; Goal = At; }
			}
		}
		if (Best == TNumericLimits<double>::Max()) { UE_LOG(LogGloam, Display, TEXT("Gloam.Trial.Water: no water on this floor. Gloam.Room VoltBath makes some")); return; }
		Goal.Z = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		Hero->TeleportTo(Goal, Hero->GetActorRotation(), false, true);
	}

	// The nearest foe strikes the floor beside the hero with volt, as a Gutter Eel does but without its own warning and blow.
	void FoeVoltCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Mode || !Hero) { return; }
		AGloamFoe* Nearest = nullptr;
		double Best = TNumericLimits<double>::Max();
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			AGloamFoe* Foe = Entry.Get();
			const double Far = Foe && Foe->IsUp() ? FVector::DistSquared2D(Foe->GetActorLocation(), Hero->GetActorLocation()) : TNumericLimits<double>::Max();
			if (Far < Best) { Best = Far; Nearest = Foe; }
		}
		if (!Nearest) { UE_LOG(LogGloam, Display, TEXT("Gloam.Trial.FoeVolt: needs a foe on the floor")); return; }
		const FVector At = GloamGroundLocal::OnFloor(Hero->GetActorLocation()) + Hero->GetAim().GetSafeNormal2D() * (Args.Num() > 0 ? FCString::Atof(*Args[0]) : 420.f);
		FGloamHit Hit;
		Hit.Amount = Hero->GetMaxHealth() * 0.15f;
		Hit.Element = EGloamElement::Volt;
		Hit.Origin = At;
		if (UGloamFx* Fx = UGloamFx::Get(World))
		{
			Fx->Burst(At + FVector(0.0, 0.0, 50.0), 150.f, EGloamElement::Volt, 0.9f);
			Fx->Ring(At, 150.f, 0.25f, EGloamElement::Volt);
			Fx->Cue(EGloamCue::FoeStrike, At, 1.2f);
		}
		UGloamWetGround::FoeStruckFloor(*Nearest, At, At, 150.f, Hit);
	}

	FAutoConsoleCommandWithWorldAndArgs WetConsole(TEXT("Gloam.Trial.Wet"), TEXT("Logs who and what is wet"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&WetCommand));
	FAutoConsoleCommandWithWorldAndArgs WaterConsole(TEXT("Gloam.Trial.Water"), TEXT("Moves the hero into the nearest water of the floor"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&WaterCommand));
	FAutoConsoleCommandWithWorldAndArgs FoeVoltConsole(TEXT("Gloam.Trial.FoeVolt"), TEXT("A foe's volt strikes the floor before the hero: Gloam.Trial.FoeVolt [distance]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FoeVoltCommand));
}
#endif
