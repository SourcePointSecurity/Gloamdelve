#include "GloamMeetings.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamLayout.h"
#include "GloamPickup.h"
#include "GloamRecipes.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeHand.h"
#include "Foes/GloamWild.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace GloamMeetingsLocal
{
	constexpr double Near = 3000.0;             // what walks within this is moved every frame
	constexpr double Seen = 2300.0;             // signs are shown within this
	constexpr float FarEvery = 0.5f;

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
	bool Is(const FGloamMeetRow& Row, EGloamMeetFigure Figure) { return Row.Figure == Figure; }
}

UGloamMeetings* UGloamMeetings::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGloamMeetings>() : nullptr;
}

TStatId UGloamMeetings::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamMeetings, STATGROUP_Tickables); }

bool UGloamMeetings::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

void UGloamMeetings::Forget()
{
	Groups.Reset();
	Shares.Reset();
	bBound = false;
	Floor = Seed = 0;
}

void UGloamMeetings::Arrange(AGloamGameMode& Mode, const TArray<FGloamRoomRecipe>& Recipes)
{
	UGloamMeetings* Here = Get(&Mode);
	if (!Here) { return; }
	Here->Forget();
	const FGloamFloorInfo& Info = Mode.Info;
	if (Info.bBossFloor || Info.IsMooring() || Mode.Waiting.Num() == 0) { return; }
	Here->Floor = Info.Floor;
	Here->Seed = Info.Seed;

	// Who stands in which room. Champions and what an event has queued carry traits and keep their kind, but take part.
	TArray<TArray<FGloamMeetFoe>> ByRoom;
	ByRoom.SetNum(Mode.Layout.Rooms.Num());
	TArray<FGloamMeetFoe> All;
	for (int32 Index = 0; Index < Mode.Waiting.Num(); ++Index)
	{
		const FGloamFoeSpawn& Spawn = Mode.Waiting[Index];
		const FGloamFoeInfo& Row = GloamRules::Foe(Spawn.Kind);
		if (Row.bBoss || Spawn.bAwake || Row.Speed <= 0.f) { continue; }
		if (UGloamWild::WillLive(Mode, Spawn)) { continue; }           // animals have a life of their own: two hands would pull at one body
		FGloamMeetFoe Foe;
		Foe.Index = Index;
		Foe.Kind = Spawn.Kind;
		Foe.At = Spawn.Location;
		Foe.Cost = Row.PackCost;
		Foe.Radius = Row.CapsuleRadius;
		Foe.bStays = Spawn.Traits.Num() > 0 || Spawn.Pack > 0 || Spawn.bLeader;
		const FIntPoint Cell = Info.WorldToCell(Spawn.Location);
		const int32 Room = Mode.Layout.Rooms.IndexOfByPredicate([&Cell](const FGloamRoom& Each) { return Each.Cells.Contains(Cell); });
		if (Room == INDEX_NONE) { continue; }
		ByRoom[Room].Add(Foe);
		All.Add(Foe);
	}

	FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x5E4u)));       // its own, so that nothing else on the floor changes
	// First the kinds, for the whole floor: a room that has been arranged must not change any more.
	for (int32 Room = 0; Room < ByRoom.Num(); ++Room)
	{
		if (ByRoom[Room].Num() == 0 || !Recipes.IsValidIndex(Room)) { continue; }
		const FGloamMeetRow* Wanted = GloamMeetRules::Find(Recipes[Room].Of(EGloamRoomPart::Meet));
		if (!Wanted) { continue; }
		// Two foes change places, so the floor keeps what it has rolled.
		for (const TPair<int32, int32>& Pair : GloamMeetRules::Mix(Wanted->Figure, ByRoom[Room], All))
		{
			Swap(Mode.Waiting[Pair.Key].Kind, Mode.Waiting[Pair.Value].Kind);
			const auto Look = [&Mode, &Pair](FGloamMeetFoe& Foe)
			{
				if (Foe.Index != Pair.Key && Foe.Index != Pair.Value) { return; }
				const FGloamFoeInfo& Row = GloamRules::Foe(Mode.Waiting[Foe.Index].Kind);
				Foe.Kind = Row.Kind;
				Foe.Cost = Row.PackCost;
				Foe.Radius = Row.CapsuleRadius;
			};
			for (FGloamMeetFoe& Foe : All) { Look(Foe); }
			for (TArray<FGloamMeetFoe>& Each : ByRoom) { for (FGloamMeetFoe& Foe : Each) { Look(Foe); } }
		}
	}
	for (int32 Room = 0; Room < ByRoom.Num(); ++Room)
	{
		const TArray<FGloamMeetFoe>& Foes = ByRoom[Room];
		if (Foes.Num() == 0 || !Recipes.IsValidIndex(Room)) { continue; }
		const FName Wish = Recipes[Room].Of(EGloamRoomPart::Meet);
		FGroup One;
		if (!GloamMeetRules::Place(Mode.Layout, Info, Mode.Flow, Room, Wish, Foes, Dice, One.Plan)) { continue; }
		One.Row = GloamMeetRules::Find(One.Plan.Id);
		if (!One.Row) { continue; }
		One.Sign = Dice.FRandRange(0.2f, One.Row->SignEvery);
		float Slowest = TNumericLimits<float>::Max();
		for (const FGloamMeetPost& Post : One.Plan.Posts)
		{
			FGloamFoeSpawn& Spawn = Mode.Waiting[Post.Foe];
			Spawn.Location = Post.At;
			Spawn.HealthScale *= One.Row->Health;
			FMember& Who = One.Members.AddDefaulted_GetRef();
			Who.Post = Post;
			Who.Kind = Spawn.Kind;
			Slowest = FMath::Min(Slowest, GloamRules::Foe(Spawn.Kind).Speed);
		}
		One.Speed = Slowest * One.Row->Pace;
		if (One.Row->Pace > 0.f) { One.Gone = One.Plan.Posts.Last().Lag; }                  // the last stands at the first corner
		Here->Groups.Add(MoveTemp(One));
	}
}

// SpawnFoe has moved them a little to a free place, so each post takes the nearest of its kind.
void UGloamMeetings::Bind(AGloamGameMode& Mode)
{
	using namespace GloamMeetingsLocal;
	bBound = true;
	Shares.Reset();
	const TArray<TWeakObjectPtr<AGloamFoe>>& Foes = Mode.GetFoes();
	for (FGroup& One : Groups)
	{
		for (FMember& Who : One.Members)
		{
			double Best = FMath::Square(420.0);
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Foes)
			{
				AGloamFoe* Foe = Entry.Get();
				if (!Foe || !Foe->IsUp() || Foe->IsAwake() || UGloamWild::IsLiving(*Foe) || Foe->GetKind() != Who.Kind || Shares.Contains(TWeakObjectPtr<const AGloamFoe>(Foe))) { continue; }
				const double Off = FVector::DistSquared2D(Foe->GetActorLocation(), Who.Post.At);
				if (Off < Best) { Best = Off; Who.Foe = Foe; }
			}
			AGloamFoe* Foe = Who.Foe.Get();
			if (!Foe) { continue; }
			Shares.Add(TWeakObjectPtr<const AGloamFoe>(Foe), One.Row->Wake);
			Foe->SetActorRotation(FRotator(0.f, Who.Post.Yaw, 0.f));
			if (Is(*One.Row, EGloamMeetFigure::Corners) && !Foe->IsElite()) { Foe->ShowGlass(true); }
		}
		if (Is(*One.Row, EGloamMeetFigure::Watch) && One.Members.Num() > 0) { Mode.DropLoose(EGloamPickup::Filings, 10, One.Plan.Heart); }     // what they stand around
	}
}

float UGloamMeetings::WakeShare(const AGloamFoe& Foe)
{
	const UGloamMeetings* Here = Get(&Foe);
	const float* Share = Here && Here->bBound ? Here->Shares.Find(TWeakObjectPtr<const AGloamFoe>(&Foe)) : nullptr;
	return Share ? *Share : 1.f;
}

void UGloamMeetings::Leave(AGloamFoe& Foe)
{
	using namespace GloamMeetingsLocal;
	UGloamMeetings* Here = Get(&Foe);
	if (!Here || Here->Shares.Remove(TWeakObjectPtr<const AGloamFoe>(&Foe)) == 0) { return; }
	for (FGroup& One : Here->Groups)
	{
		// The place in the file stays empty: its last one gives the length of the whole.
		for (FMember& Who : One.Members)
		{
			if (Who.Foe.Get() != &Foe) { continue; }
			if (Is(*One.Row, EGloamMeetFigure::Corners) && !Foe.IsElite()) { Foe.ShowGlass(false); }
			if (UCharacterMovementComponent* Legs = Foe.GetCharacterMovement()) { Legs->Velocity = FVector::ZeroVector; }
			Who.Foe.Reset();
			return;
		}
	}
}

void UGloamMeetings::Tick(float DeltaTime)
{
	using namespace GloamMeetingsLocal;
	Super::Tick(DeltaTime);
	if (Groups.Num() == 0) { return; }
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Hero || !Mode->IsFloorReady()) { return; }
	if (Mode->GetFloorInfo().Floor != Floor || Mode->GetFloorInfo().Seed != Seed) { Forget(); return; }
	if (!bBound) { Bind(*Mode); }
	Far -= DeltaTime;
	const bool bFar = Far <= 0.f;
	if (bFar) { Far = FarEvery; }

	const FVector At = Flat(Hero->GetActorLocation());
	for (FGroup& One : Groups)
	{
		if (One.bOver) { continue; }
		One.Clock += DeltaTime;
		int32 Asleep = 0;
		int32 Up = 0;
		FVector First = One.Plan.Heart;
		for (FMember& Who : One.Members)
		{
			AGloamFoe* Foe = Who.Foe.Get();
			if (!Foe) { continue; }
			if (!Foe->IsUp())
			{
				if (!Who.bWoke && Is(*One.Row, EGloamMeetFigure::Corners) && !Foe->IsElite()) { Foe->ShowGlass(false); }      // felled in his hiding place
				Who.bWoke = true;
				continue;
			}
			++Up;
			if (Foe->IsAwake())
			{
				if (!Who.bWoke) { Who.bWoke = true; Shares.Remove(TWeakObjectPtr<const AGloamFoe>(Foe)); Woke(One, Who, *Hero); }
				continue;
			}
			if (Asleep++ == 0) { First = Flat(Foe->GetActorLocation()); }
		}
		if (Up == 0) { Finish(One, *Mode); continue; }
		if (Asleep == 0) { continue; }
		const double Away = FVector::Dist2D(First, At);
		if (One.Row->Pace > 0.f)
		{
			One.bRuns = One.bRuns || !Is(*One.Row, EGloamMeetFigure::Chase) || Away < 1900.0;
			if (One.bRuns) { One.Gone += One.Speed * DeltaTime; }
			if (One.bRuns && (Away < Near || bFar)) { Walk(One, DeltaTime, Away < Near); }
		}
		One.Sign -= DeltaTime;
		if (One.Sign <= 0.f)
		{
			One.Sign = One.Row->SignEvery;
			if (Away < Seen) { Show(One, *Hero); ++One.Beats; }
		}
	}
}

// By the time that has gone, not by steps: a group nobody sees costs nothing, and is where it would have been when somebody looks.
void UGloamMeetings::Walk(FGroup& One, float DeltaTime, bool bNear)
{
	const bool bChase = GloamMeetingsLocal::Is(*One.Row, EGloamMeetFigure::Chase);
	const float Whole = One.Members.Num() > 0 ? One.Members.Last().Post.Lag : 0.f;
	bool bThere = bChase;
	for (FMember& Who : One.Members)
	{
		AGloamFoe* Foe = Who.Foe.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsAwake() || Foe->IsRootedNow()) { continue; }
		float Yaw = 0.f;
		// To and fro as one body: the last turns first. A chase goes one way and ends in a corner.
		const float Track = FMath::Max(1.f, One.Plan.Length - Whole);
		float Gone = One.Gone - Who.Post.Lag;
		bool bBack = false;
		if (!bChase)
		{
			const float Round = FMath::Fmod(FMath::Max(0.f, One.Gone - Whole), Track * 2.f);
			bBack = Round > Track;
			Gone = (bBack ? Track * 2.f - Round : Round) + (Whole - Who.Post.Lag);
		}
		const bool bStill = bChase && Gone >= One.Plan.Length - Who.Post.Lag * 0.5f;
		if (bStill) { Gone = One.Plan.Length - Who.Post.Lag * 0.5f; }
		bThere = bThere && bStill;
		FVector To = GloamMeetRules::Along(One.Plan, Gone, Yaw, false);
		if (bBack) { Yaw += 180.f; }
		const FVector Here = Foe->GetActorLocation();
		To.Z = Here.Z;
		Foe->SetActorLocation(To, false);
		const FRotator Now = Foe->GetActorRotation();
		Foe->SetActorRotation(FRotator(0.f, bNear ? FMath::FixedTurn(static_cast<float>(Now.Yaw), Yaw, 300.f * DeltaTime) : Yaw, 0.f));
		// The legs go by the speed of the body, which does not move by itself while it is asleep.
		if (UCharacterMovementComponent* Legs = Foe->GetCharacterMovement()) { Legs->Velocity = bStill || !bNear ? FVector::ZeroVector : FRotator(0.f, Yaw, 0.f).Vector() * One.Speed; }
	}
	if (bThere) { One.Speed = 0.f; }
}

void UGloamMeetings::Show(FGroup& One, const AGloamWizard& Hero)
{
	using namespace GloamMeetingsLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	int32 Turn = 0;
	bool bHeard = false;                                                    // one of them is heard at a time
	for (FMember& Who : One.Members)
	{
		AGloamFoe* Foe = Who.Foe.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsAwake()) { continue; }
		const FVector At = Flat(Foe->GetActorLocation());
		const FVector Way = Foe->GetActorForwardVector();
		const bool bMine = (Turn++ + One.Beats) % 3 == 0;                  // a third of them at a time: it is a room, not a drill
		switch (One.Row->Figure)
		{
		case EGloamMeetFigure::Scattered:
			FGloamFoeHand::Act(*Foe, EGloamAct::Sit, One.Row->SignEvery + 0.3f, 0.f);
			FGloamFoeHand::NextIdle(*Foe, 6.f);                             // sleepers do not chatter
			if (Fx && bMine) { Fx->Motes(EGloamMote::Steam, At + FVector(0.0, 0.0, 70.0), FVector::UpVector, 2, 45.f, 0.25f, 0.7f); }
			break;
		case EGloamMeetFigure::Busy:
			FGloamFoeHand::Act(*Foe, (One.Beats + Turn) % 4 == 0 ? EGloamAct::Crank : EGloamAct::Build, One.Row->SignEvery * 0.9f, 0.5f);
			if (Fx && bMine) { Fx->Motes(EGloamMote::Spark, At + Way * 70.0 + FVector(0.0, 0.0, 85.0), -Way, 5, 220.f, 0.7f, 0.8f); }
			if (Fx && bMine && !bHeard) { bHeard = true; Fx->Cue(EGloamCue::WorkHammer, At, FMath::FRandRange(0.88f, 1.12f)); }
			break;
		case EGloamMeetFigure::Ring:
			FGloamFoeHand::Act(*Foe, EGloamAct::Kneel, One.Row->SignEvery + 0.2f, 0.f);
			if (Fx && bMine) { Fx->Motes(EGloamMote::Chip, One.Plan.Heart + FVector(0.0, 0.0, 30.0), FVector::UpVector, 5, 170.f, 0.9f, 0.7f); }
			if (Fx && bMine && !bHeard) { bHeard = true; Fx->Cue(EGloamCue::WorkDig, One.Plan.Heart, FMath::FRandRange(0.90f, 1.10f)); }
			break;
		case EGloamMeetFigure::Lines:
			FGloamFoeHand::Act(*Foe, (One.Beats + Who.Post.Side) % 2 == 0 ? (bMine ? EGloamAct::SwingA : EGloamAct::Shout) : EGloamAct::Stagger, One.Row->SignEvery * 0.8f, 0.4f);
			if (bMine) { FGloamFoeHand::Say(*Foe, EGloamVoice::Alert); }
			break;
		case EGloamMeetFigure::Corners:
			// Always something to see, whatever the light: two eyes, and dust that trickles.
			if (Fx) { Fx->Motes(EGloamMote::Glint, At + Way * 25.0 + FVector(0.0, 0.0, 140.0), Way, 2, 30.f, 0.15f, 1.1f, FLinearColor(1.f, 0.55f, 0.25f)); }
			if (Fx && bMine) { Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 5, 60.f, 0.7f, 1.1f); }
			FGloamFoeHand::NextIdle(*Foe, 6.f);
			break;
		case EGloamMeetFigure::Watch:
			if (bMine) { FGloamFoeHand::Act(*Foe, EGloamAct::Fidget, 1.4f, 0.f); Foe->SetActorRotation(FRotator(0.f, Who.Post.Yaw + (One.Beats % 2 == 0 ? 35.f : -35.f), 0.f)); }
			if (Fx && Turn == 1) { Fx->Motes(EGloamMote::Glint, One.Plan.Heart + FVector(0.0, 0.0, 30.0), FVector::UpVector, 6, 110.f, 0.5f, 1.2f); }
			break;
		case EGloamMeetFigure::File:
			if (Fx && Turn == 1) { Fx->Motes(EGloamMote::Ember, At + FVector(0.0, 0.0, 150.0), FVector::UpVector, 3, 60.f, 0.4f, 0.8f); }     // the light of the first
			break;
		case EGloamMeetFigure::Chase:
			if (Who.Post.Side == 1) { if (One.Beats % 4 == 0) { FGloamFoeHand::Say(*Foe, EGloamVoice::Alert); } if (Fx) { Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 6, 200.f, 0.8f, 1.5f); } }
			else if (Fx) { Fx->Motes(EGloamMote::Dust, At, -Way, 2, 120.f, 0.6f, 0.8f); }
			break;
		default: break;
		}
	}
}

void UGloamMeetings::Woke(FGroup& One, FMember& Who, const AGloamWizard& Hero)
{
	using namespace GloamMeetingsLocal;
	AGloamFoe* Foe = Who.Foe.Get();
	if (!Foe) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector At = Flat(Foe->GetActorLocation());
	switch (One.Row->Figure)
	{
	case EGloamMeetFigure::Corners:
		// Out of hiding, seen and heard, and with the time to turn round before the first step.
		if (!Foe->IsElite()) { Foe->ShowGlass(false); }
		FGloamFoeHand::Stagger(*Foe, GloamMeetRules::WaitersWarn, true);
		if (Fx) { Fx->WarnCircle(At, 110.f, GloamMeetRules::WaitersWarn); Fx->Cue(EGloamCue::FoeWindup, At); Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 14, 240.f, 0.8f, 1.4f); }
		break;
	case EGloamMeetFigure::Lines:
	{
		// Not done with each other yet, unless the hero stands right there.
		if (FVector::Dist2D(Hero.GetActorLocation(), At) < 500.0) { break; }
		for (const FMember& Other : One.Members)
		{
			AGloamFoe* Enemy = Other.Foe.Get();
			if (Other.Post.Side != Who.Post.Side && Enemy && Enemy->IsUp()) { Foe->DrawTo(Enemy, 2.5f); break; }
		}
		break;
	}
	case EGloamMeetFigure::Scattered:
		FGloamFoeHand::Stagger(*Foe, 0.5f, false);                          // still half asleep
		break;
	default: break;
	}
}

void UGloamMeetings::Finish(FGroup& One, AGloamGameMode& Mode)
{
	One.bOver = true;
	bool bAny = false;
	for (const FMember& Who : One.Members) { bAny = bAny || Who.bWoke; }
	// What was guarded is worth something, but only to who has fought for it.
	if (bAny && One.Row->Figure == EGloamMeetFigure::Watch) { Mode.DropLoot(One.Plan.Heart, 1, 0.3f); }
}

bool UGloamMeetings::FindWay(FName Id, FVector& Out) const
{
	for (const FGroup& One : Groups) { if (Id.IsNone() || One.Plan.Id == Id) { Out = One.Plan.Posts.Num() > 0 ? One.Plan.Posts[0].At : One.Plan.Heart; return true; } }
	return false;
}

FString UGloamMeetings::Report() const
{
	FString Line;
	for (const FGroup& One : Groups) { Line += FString::Printf(TEXT(" %d:%s(%d)"), One.Plan.Room, *One.Plan.Id.ToString(), One.Members.Num()); }
	return Line.IsEmpty() ? FString(TEXT(" none")) : Line;
}
