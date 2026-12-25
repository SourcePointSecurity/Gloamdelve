#include "GloamChoirmaster.h"

#include "GloamBody.h"
#include "GloamBrain.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

namespace GloamChoirmasterLocal
{
	enum EMove : int32 { Rings = 1, Cones, Lines, Baton, Song };

	constexpr float Tall = 330.f;
	constexpr float BodyRadius = 80.f;          // GloamTables: his radius
	constexpr float Beats[4] = { 0.85f, 0.75f, 0.65f, 0.58f };
	constexpr float FinaleAt = 0.15f;           // of his health

	// Rings: a disc round him, then a ring of circles, then a wider one, or the other way round.
	constexpr float RingFuse = 1.f;
	constexpr float DiscRadius = 330.f;
	constexpr float InnerAt = 560.f;
	constexpr float InnerRadius = 170.f;
	constexpr float OuterAt = 880.f;
	constexpr float OuterRadius = 190.f;
	// Cones: circles that grow with the distance, three times round, then in the gaps.
	constexpr float ConeFuse = 1.1f;
	constexpr float ConeAt[4] = { 200.f, 380.f, 620.f, 900.f };
	constexpr float ConeRadius[4] = { 70.f, 130.f, 190.f, 250.f };
	// Lines: a staff of five, then the spaces between them.
	constexpr float LineFuse = 1.f;
	constexpr float LineHalf = 45.f;
	constexpr float LineGap = 240.f;
	constexpr float LineReach = 1100.f;

	constexpr float BatonRadius = 280.f;
	constexpr float BatonWarning = 0.88f;
	constexpr float SongSeconds = 1.8f;
	constexpr float SongBreaks = 0.04f;         // of his health
	constexpr float SongStun = 2.5f;
	constexpr int32 MostSingers = 4;

	using namespace GloamFair;
	constexpr float Inside = BodyRadius + HeroRadius;     // nobody stands closer to his middle than this
	static_assert(Leaves(OutOfCircle(DiscRadius) - Inside, RingFuse), "Disc: 228 of 400");
	static_assert(Leaves(OutOfCircle(InnerRadius), RingFuse), "Inner ring: 180 of 400");
	static_assert(Leaves(OutOfCircle(OuterRadius), RingFuse), "Outer ring: 200 of 400");
	static_assert(InnerAt - OutOfCircle(InnerRadius) > OutOfCircle(DiscRadius), "Between disc and ring there is a line on which nothing lands: 340 to 380");
	static_assert(Leaves(OutOfCircle(ConeRadius[3]), ConeFuse), "Cone: 260 of 450 at its widest");
	static_assert(ConeAt[0] > 2.f * OutOfCircle(ConeRadius[0]) + 30.f, "Between two sets of cones there is room even close to him: their middles are 200 apart, 160 are taken");
	static_assert(Leaves(OutOfLine(LineHalf), LineFuse), "Line: 66 of 400");
	static_assert(LineGap * 0.5f > OutOfLine(LineHalf), "The first staff leaves the second one's lines free");
	static_assert(BatonWarning >= Needs(OutOfCircle(BatonRadius) - Inside), "Baton: half a second to see it, then 178 to walk: 0.86, under every trait");

	const FLinearColor Ebb(0.25f, 0.75f, 0.72f);
}

AGloamChoirmaster::AGloamChoirmaster(const FObjectInitializer& Init) : Super(Init) { FarLimit = 640.f; }

void AGloamChoirmaster::BuildBody()
{
	using namespace GloamChoirmasterLocal;
	if (TryDress(TEXT("SK_Choirmaster"), EGloamStance::OneHanded) || TryDress(TEXT("SK_Cantor"), EGloamStance::Staff) || TryDress(TEXT("SK_Wizard"), EGloamStance::Staff))
	{
		FillHeight(Tall);
		Figure->Hold(true, TEXT("SM_ChoirBaton"));
		return;
	}
	const FTransform Big(FQuat::Identity, FVector::ZeroVector, FVector(2.3));
	Puppet->SetGait(EGloamGait::Walk, 250.f, Row.Speed);
	Puppet->Style.Breath = 2.2f;
	Puppet->Style.Loose = 0.f;
	Puppet->Style.ArmRaise = 1.3f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 14.f));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_ChimeRobe"), Big);
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(5.f, 0.f, 267.f));
	Puppet->AddPiece(TEXT("Head"), TEXT("SM_ChimeHead"), Big);
	Puppet->AddJoint(TEXT("ArmL"), TEXT("Body"), FVector(0.f, -55.f, 239.f), FRotator(24.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("ArmL"), TEXT("SM_ChimeArm"), Big, true);
	Puppet->AddJoint(TEXT("ArmR"), TEXT("Body"), FVector(0.f, 55.f, 239.f), FRotator(58.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("ArmR"), TEXT("SM_ChimeArm"), Big);
	Puppet->AddJoint(TEXT("Stick"), TEXT("ArmR"), FVector(0.f, 0.f, -143.f), FRotator(-30.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Stick"), TEXT("SM_ChoirBaton"), FTransform(FQuat::Identity, FVector(0.0, 0.0, 60.0), FVector(1.8)));
}

int32 AGloamChoirmaster::Movement() const { return HealthFraction() < GloamChoirmasterLocal::FinaleAt ? 3 : FMath::Clamp(GetStage(), 0, 2); }

float AGloamChoirmaster::Beat() const { return GloamChoirmasterLocal::Beats[Movement()]; }

float AGloamChoirmaster::ScoreLength(int32 Which) const
{
	using namespace GloamChoirmasterLocal;
	const bool bLong = Movement() >= 2;
	switch (Which)
	{
	case Rings: return Beat() * (bLong ? 4 : 2) + RingFuse;
	case Cones: return Beat() * (bLong ? 2 : 1) + ConeFuse;
	case Lines: return Beat() * (bLong ? 2 : 1) + LineFuse;
	default:    return 0.3f;
	}
}

bool AGloamChoirmaster::PickOwn(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamChoirmasterLocal;
	if (Distance > 2200.f) { return false; }
	TArray<int32> Options;
	if (Distance < 270.f) { Options.Add(Baton); }
	Options.Add(Rings);
	Options.Add(Cones);
	Options.Add(Lines);
	if (SongRest <= 0.f && CountMinions() < 2) { Options.Reset(); Options.Add(Song); }

	OfferNew(Options, Distance, bClear);
	Out.Id = ChooseMove(Options);
	if (PickNew(Out)) { return true; }
	Out.Recover = 0.9f;                         // he turns a page: the time to strike
	Out.Cooldown = 1.1f - 0.2f * Movement();
	switch (Out.Id)
	{
	case Baton:
		Out.Windup = Unhurried(BatonWarning, Needs(OutOfCircle(BatonRadius) - Inside));
		Out.Strike = 0.3f;
		return true;
	case Song:
		Out.Windup = SongSeconds;
		Out.Strike = 0.4f;
		return true;
	case Rings:
	case Cones:
	case Lines:
		Out.Windup = 0.6f;
		Out.Strike = ScoreLength(Out.Id) + 0.1f;
		return true;
	default:
		return false;
	}
}

void AGloamChoirmaster::WindupBegan(const FGloamFoeMove& Move)
{
	if (WindupNew(Move)) { return; }
	using namespace GloamChoirmasterLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	switch (Move.Id)
	{
	case Baton:
		AimPoint = Feet();
		WarnCircle(AimPoint, BatonRadius, Move.Windup);
		Perform(EGloamAct::Spin, Move, 0.4f);
		if (Fx) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.8f); }
		break;
	case Song:
		SongLeft = Move.Windup;
		SongFrom = Health;
		SongBeat = 0.f;
		Perform(EGloamAct::CastUp, Move, 0.6f);
		Say(EGloamVoice::Idle);
		if (Fx) { Fx->Cue(EGloamCue::OmenToll, GetActorLocation(), 0.9f); }
		break;
	default:
		// One lift of the baton, as for any choir.
		Perform(EGloamAct::Conduct, Move, Move.Strike);
		if (Fx)
		{
			Fx->Cue(EGloamCue::Bell, GetActorLocation(), 1.2f);
			Fx->Motes(EGloamMote::Page, GetActorLocation() + FVector(0.0, 0.0, 80.0), FVector::UpVector, 7, 200.f, 0.9f, 1.4f);
		}
		break;
	}
}

void AGloamChoirmaster::AddNote(const FVector& At, float Radius, float Delay, float Fuse, bool bQuiet)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && !Mode->IsWalkable(At) && FVector::DistSquared2D(At, Feet()) > FMath::Square(300.0)) { return; }   // nobody could stand there
	FGloamFuse Note;
	Note.At = FVector(At.X, At.Y, 0.0);
	Note.Radius = Radius;
	Note.Delay = Delay;
	Note.Fuse = Fuse;
	Note.Share = 0.9f;
	Note.bQuiet = bQuiet;
	Fuses.Add(Note);
}

void AGloamChoirmaster::WriteRings()
{
	using namespace GloamChoirmasterLocal;
	const FVector Here = Feet();
	const bool bInwards = GetStage() >= 1 && Dice.RandHelper(2) == 0;
	const float Turn = Dice.FRandRange(0.f, 36.f);
	const int32 Bars = Movement() >= 2 ? 5 : 3;        // out, in and out again in the last movements
	for (int32 Bar = 0; Bar < Bars; ++Bar)
	{
		int32 Which = Bar < 3 ? Bar : 4 - Bar;
		if (bInwards) { Which = 2 - Which; }
		const float Delay = Beat() * Bar;
		if (Which == 0)
		{
			AddNote(Here, DiscRadius, Delay, RingFuse, false);
			continue;
		}
		const int32 Count = Which == 1 ? 10 : 12;
		for (int32 i = 0; i < Count; ++i)
		{
			AddNote(Here + GloamFoeTools::Way(Turn + i * 360.f / Count) * (Which == 1 ? InnerAt : OuterAt), Which == 1 ? InnerRadius : OuterRadius, Delay, RingFuse, i > 0);
		}
	}
}

void AGloamChoirmaster::WriteCones()
{
	using namespace GloamChoirmasterLocal;
	const FVector Here = Feet();
	const float ToHero = static_cast<float>(FacingTo(AimPoint).Rotation().Yaw);
	const int32 Bars = Movement() >= 2 ? 3 : 2;
	for (int32 Bar = 0; Bar < Bars; ++Bar)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector Along = GloamFoeTools::Way(ToHero + i * 120.f + (Bar % 2) * 60.f);
			for (int32 k = 0; k < 4; ++k) { AddNote(Here + Along * ConeAt[k], ConeRadius[k], Beat() * Bar, ConeFuse, i > 0 || k > 0); }
		}
	}
}

void AGloamChoirmaster::AddStaff(const FVector& Middle, const FVector& Along, float Shift, float Delay)
{
	using namespace GloamChoirmasterLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector Side(-Along.Y, Along.X, 0.0);
	for (int32 i = -2; i <= 2; ++i)
	{
		const FVector Through = Middle + Side * (i * LineGap + Shift);
		if (Mode && !Mode->IsWalkable(Through)) { continue; }
		FGloamFuse Line;
		Line.bLane = true;
		Line.At = StopAtWall(Through, -Along, LineReach);
		Line.To = StopAtWall(Through, Along, LineReach);
		Line.Radius = LineHalf;
		Line.Delay = Delay;
		Line.Fuse = LineFuse;
		Line.Share = 0.9f;
		Line.bQuiet = i != 0;
		Fuses.Add(Line);
	}
}

void AGloamChoirmaster::WriteLines()
{
	using namespace GloamChoirmasterLocal;
	const FVector Along = GloamFoeTools::Way(Dice.FRandRange(0.f, 180.f));
	const FVector Middle = AimPoint;
	AddStaff(Middle, Along, 0.f, 0.f);
	AddStaff(Middle, Along, LineGap * 0.5f, Beat());
	if (Movement() >= 2) { AddStaff(Middle, FVector(-Along.Y, Along.X, 0.0), 0.f, Beat() * 2.f); }
}

void AGloamChoirmaster::StrikeBegan(const FGloamFoeMove& Move)
{
	if (StrikeNew(Move)) { return; }
	using namespace GloamChoirmasterLocal;
	BeatClock = 0.f;
	BeatCount = 0;
	SongLeft = 0.f;
	if (const AGloamWizard* Hero = GetHeroUp())
	{
		if (Move.Id != Baton) { AimPoint = FeetOf(Hero); }
	}
	UGloamFx* Fx = UGloamFx::Get(this);
	switch (Move.Id)
	{
	case Rings: WriteRings(); break;
	case Cones: WriteCones(); break;
	case Lines: WriteLines(); break;
	case Song:  CallSingers(); break;
	case Baton:
		Puppet->Play(EGloamPose::Strike, 0.5f);
		if (Fx)
		{
			Fx->Ring(AimPoint, BatonRadius, 0.25f, EGloamElement::Brine);
			Fx->Motes(EGloamMote::Splash, AimPoint + FVector(0.0, 0.0, 30.0), FVector::UpVector, 26, 460.f, 0.9f, 1.3f);
			Fx->Cue(EGloamCue::FoeStrike, AimPoint, 0.7f);
		}
		StrikeCircle(AimPoint, BatonRadius, MakeHit(1.f, EGloamElement::Force, 560.f), false);
		break;
	default:
		break;
	}
}

void AGloamChoirmaster::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	if (StrikeTickNew(Move, Elapsed, DeltaTime)) { return; }
	using namespace GloamChoirmasterLocal;
	if (Move.Id != Rings && Move.Id != Cones && Move.Id != Lines) { return; }
	BeatClock -= DeltaTime;
	if (BeatClock > 0.f) { return; }
	BeatClock += Beat();
	++BeatCount;
	if (!Figure) { Puppet->Play(BeatCount % 2 == 0 ? EGloamPose::Cast : EGloamPose::Strike, Beat()); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::Bell, GetActorLocation(), 0.85f + 0.12f * (BeatCount % 3));
		Fx->Motes(EGloamMote::Star, GetActorLocation() + FVector(0.0, 0.0, 110.0), FVector::UpVector, 5, 160.f, 0.8f, 1.2f, Ebb);
	}
}

void AGloamChoirmaster::FuseLanded(const FGloamFuse& Fuse)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Up(0.0, 0.0, 20.0);
	if (Fx)
	{
		if (Fuse.bLane)
		{
			Fx->Beam(Fuse.At + Up * 2.0, Fuse.To + Up * 2.0, Fuse.Radius * 1.5f, 0.3f, EGloamElement::Brine);
			for (const float T : { 0.25f, 0.5f, 0.75f }) { Fx->Motes(EGloamMote::Splash, FMath::Lerp(Fuse.At, Fuse.To, T) + Up, FVector::UpVector, 5, 320.f, 0.4f); }
		}
		else
		{
			Fx->Ring(Fuse.At, Fuse.Radius, 0.25f, EGloamElement::Brine);
			Fx->Motes(EGloamMote::Splash, Fuse.At + Up, FVector::UpVector, 7, 360.f, 0.5f, 1.2f);
		}
		if (!Fuse.bQuiet) { Fx->Cue(EGloamCue::FoeStrike, Fuse.At, 1.05f); }
	}
	if (NoteRest > 0.f) { return; }
	const FGloamHit Hit = MakeHit(Fuse.Share, EGloamElement::Brine, 160.f);
	const float Taken = Fuse.bLane ? StrikeLine(Fuse.At, Fuse.To, Fuse.Radius, Hit) : StrikeCircle(Fuse.At, Fuse.Radius, Hit, false);
	if (Taken > 0.f) { NoteRest = 0.35f; }
}

void AGloamChoirmaster::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	EndNew(Move, bCut);
	SongLeft = 0.f;
	if (bCut) { ClearFuses(); }
}

void AGloamChoirmaster::CallSingers()
{
	using namespace GloamChoirmasterLocal;
	SongRest = 20.f;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx) { Fx->Ring(Feet(), 700.f, 0.7f, EGloamElement::Brine); }
	auto Shown = [Fx](const FVector& At)
	{
		if (!Fx) { return; }
		Fx->Ring(At, 110.f, 0.45f, EGloamElement::Brine);
		Fx->Motes(EGloamMote::Splash, At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 16, 280.f, 0.6f, 1.1f, Ebb);
	};
	// Those who have fallen here come first.
	EGloamFoeKind Kind = EGloamFoeKind::Siltling;
	FVector At = FVector::ZeroVector;
	while (CountMinions() < MostSingers && TakeGrave(this, Feet(), 1800.f, Kind, At))
	{
		AGloamFoe* Back = Summon(Kind, At, 0.5f);
		if (!Back) { break; }
		Back->MarkRaised();
		AddMinion(Back);
		Shown(At);
	}
	const float Turn = Dice.FRandRange(0.f, 120.f);
	for (int32 i = 0; CountMinions() < 3 && i < 3; ++i)
	{
		const FVector Place = Feet() + GloamFoeTools::Way(Turn + i * 120.f) * 420.f;
		AddMinion(Summon(i == 0 ? EGloamFoeKind::DrownedDiver : EGloamFoeKind::Siltling, Place, 0.6f));
		Shown(Place);
	}
}

void AGloamChoirmaster::StageBegan(int32 NewStage)
{
	SongRest = FMath::Min(SongRest, 6.f);       // the next verse brings singers
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Page, GetActorLocation() + FVector(0.0, 0.0, 60.0), FVector::UpVector, 30, 420.f, 1.f, 1.5f); }
}

void AGloamChoirmaster::AwakeTick(float DeltaTime)
{
	using namespace GloamChoirmasterLocal;
	Super::AwakeTick(DeltaTime);
	if (!IsUp() || IsEntering()) { return; }
	NoteRest = FMath::Max(NoteRest - DeltaTime, 0.f);
	SongRest = FMath::Max(SongRest - DeltaTime, 0.f);
	if (SongLeft <= 0.f) { return; }
	SongLeft -= DeltaTime;
	if (SongFrom - Health > MaxHealth * SongBreaks)
	{
		// Struck in the middle of the verse: he loses the place.
		SongLeft = 0.f;
		SongRest = 12.f;
		Stagger(SongStun, true);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Cue(EGloamCue::Bell, GetActorLocation(), 0.5f);
			Fx->Motes(EGloamMote::Page, GetActorLocation() + FVector(0.0, 0.0, 60.0), FVector::UpVector, 16, 320.f, 1.f, 1.3f);
		}
		return;
	}
	SongBeat -= DeltaTime;
	if (SongBeat > 0.f) { return; }
	SongBeat = 0.3f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Feet(), 260.f, 0.5f, EGloamElement::Brine);
		Fx->Motes(EGloamMote::Star, GetActorLocation() + FVector(0.0, 0.0, 100.0), FVector::UpVector, 9, 170.f, 0.9f, 1.4f, Ebb);
	}
}
