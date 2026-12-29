#include "Hero/GloamPathSkills.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamController.h"
#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Hero/GloamPathsHarrier.h"
#include "Hero/GloamPathsWarden.h"
#include "Hero/GloamPathsWizard.h"
#include "Hero/GloamPathSkillsWright.h"
#include "Hero/GloamVigilKit.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWickPaths.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamPathSkillsLocal
{
	constexpr float SurgeEvery = 100.f;       // mana to spend for Deep Current: the same as SurgeAfter in GloamSpellCaster.cpp
	constexpr float ReturnAfter = 0.22f;      // Returning Glass, as with the old lance
	constexpr float ReturnShare = 0.6f;
	constexpr float BeamPose = 7.f;           // seconds the arms may stay stretched out; then the move begins again
	constexpr int32 BeamFine = 4;             // pieces that each straight part of the beam is drawn with
	constexpr float BeamLag = 20.f;           // degrees that one part of the beam may trail the one before it
	constexpr float MarkDegrees = 50.f;       // a beam that nobody steers looks this far to the side for its next foe
	constexpr float Fuse = 0.12f;             // a lance has to be seen before it bursts

	float BodyRadius(const AGloamCreature* Foe)
	{
		return Foe->GetCapsuleComponent() ? Foe->GetCapsuleComponent()->GetScaledCapsuleRadius() : 30.f;
	}

	FVector OnFloor(const FVector& At)
	{
		return FVector(At.X, At.Y, 0.0);
	}

	FVector Heading(float Yaw)
	{
		return FRotator(0.f, Yaw, 0.f).Vector();
	}
}

// ---------------------------------------------------------------- What every path may use

void UGloamPathSkill::Setup(UGloamSpellCaster* InCaster, const FGloamPathInfo& InRow)
{
	Caster = InCaster;
	Row = InRow;
}

AGloamWizard* UGloamPathSkill::Hero() const
{
	return Caster ? Caster->GetWizard() : nullptr;
}

FVector UGloamPathSkill::Feet() const
{
	const AGloamWizard* Who = Hero();
	return Who ? GloamPathSkillsLocal::OnFloor(Who->GetActorLocation()) : FVector::ZeroVector;
}

int32 UGloamPathSkill::RankNow() const
{
	return Caster->RankOf(Row.Spell);
}

FGloamSpellNumbers UGloamPathSkill::NumbersNow() const
{
	return Caster->Numbers(Row.Spell);
}

bool UGloamPathSkill::IsSteered() const
{
	const AGloamWizard* Who = Hero();
	return Who && (!Who->Intent.bPad || !Who->Intent.Look.IsNearlyZero(0.01) || Who->LookHold > 0.f || Who->GetLocked() != nullptr);
}

float UGloamPathSkill::SurgeNow() const
{
	return Caster->SurgeSize;
}

float UGloamPathSkill::OldCooldown() const
{
	return Caster->FullCooldown(Row.Spell) / FMath::Max(Row.Numbers.Cooldown, 0.01f);
}

float UGloamPathSkill::LeadNow() const
{
	return Caster->Casting.Lead;
}

float UGloamPathSkill::RestNow() const
{
	return FMath::Max(Caster->Casting.End - Caster->Casting.Lead, 0.f);
}

void UGloamPathSkill::StartCooldown() const
{
	const int32 Index = GloamIndex(Row.Spell);
	Caster->Total[Index] = Caster->FullCooldown(Row.Spell);
	Caster->Left[Index] = Caster->Total[Index];
}

void UGloamPathSkill::CooldownTo(float Share) const
{
	StartCooldown();
	Caster->Left[GloamIndex(Row.Spell)] *= FMath::Clamp(Share, 0.f, 1.f);
}

void UGloamPathSkill::GuardAgain() const
{
	const float Ward = Caster->LensOn(Row.Spell).Ward;
	if (Ward > 0.f)
	{
		Caster->LendWard(Ward);
	}
}

void UGloamPathSkill::Jolt(AGloamCreature* Victim) const
{
	Caster->Jolt(Victim);
}

void UGloamPathSkill::Line(const FVector& From, const FVector& To, float HalfWidth, float Amount, bool bJolts) const
{
	Caster->LanceLine(From, To, HalfWidth, Amount, bJolts);
}

void UGloamPathSkill::Buzz(float Strength, float Seconds) const
{
	if (AGloamController* Pad = AGloamController::Find(Caster))
	{
		Pad->Rumble(Strength, Seconds);
	}
}

bool UGloamPathSkill::PayHold(float DeltaTime)
{
	if (IsDone())
	{
		return false;
	}
	AGloamWizard* Who = Hero();
	const float Cost = HoldCost(DeltaTime);
	if (!Who || !Who->PayMana(Cost))
	{
		return false;
	}
	if (Cost > 0.f && Caster->HasStone(EGloamKeystone::DeepCurrent))
	{
		Caster->ManaSpent += Cost;
		if (Caster->ManaSpent >= GloamPathSkillsLocal::SurgeEvery)
		{
			Caster->ManaSpent -= GloamPathSkillsLocal::SurgeEvery;
			Caster->bSurge = true;
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Cue(EGloamCue::RingCast, Feet(), 1.5f);
			}
		}
	}
	return true;
}

FVector UGloamPathSkill::StopAt(const FVector& From, const FVector& To, bool& bOutWall) const
{
	const AGloamWizard* Who = Hero();
	const UWorld* World = Who ? Who->GetWorld() : nullptr;
	bOutWall = false;
	if (!World)
	{
		return To;
	}
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamPathWay), false, Who);
	FHitResult Wall;
	bOutWall = World->LineTraceSingleByChannel(Wall, UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(To), ECC_Visibility, Params);
	return bOutWall ? FVector(Wall.ImpactPoint.X, Wall.ImpactPoint.Y, 0.0) : To;
}

int32 UGloamPathSkill::Smash(const FVector& From, const FVector& To, float HalfWidth) const
{
	AGloamGameMode* Mode = AGloamGameMode::Get(Caster);
	return Mode && Mode->IsFloorReady() ? Mode->SmashLine(From, To, HalfWidth, Hero()) : 0;
}

void UGloamPathSkill::StrikeAlong(const TArray<FVector>& Way, float HalfWidth, const FGloamHit& Hit, bool bJolts) const
{
	if (Way.Num() < 2)
	{
		return;
	}
	double Far = 0.0;
	for (const FVector& Knot : Way)
	{
		Far = FMath::Max(Far, FVector::Dist2D(Knot, Way[0]));
	}
	TArray<AGloamCreature*> Found;
	Caster->Gather(Way[0], static_cast<float>(Far) + HalfWidth, Found);
	FGloamHit One = Hit;
	One.Origin = Way[0];
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each) || !Each->IsUp())
		{
			continue;
		}
		const FVector Spot = GloamPathSkillsLocal::OnFloor(Each->GetActorLocation());
		FVector Near = Way[0];
		double Best = TNumericLimits<double>::Max();
		for (int32 Index = 1; Index < Way.Num(); ++Index)
		{
			const FVector Here = FMath::ClosestPointOnSegment(Spot, Way[Index - 1], Way[Index]);
			const double Gap = FVector::Dist2D(Spot, Here);
			if (Gap < Best)
			{
				Best = Gap;
				Near = Here;
			}
		}
		if (Best > HalfWidth + GloamPathSkillsLocal::BodyRadius(Each) || !Caster->CanSee(Near, Each))
		{
			continue;
		}
		Caster->Strike(Each, One);
		if (bJolts)
		{
			Jolt(Each);
		}
	}
}

// ---------------------------------------------------------------- The book

UClass* UGloamPathBook::ClassFor(FName Id)
{
	if (Id == FName(TEXT("HeldLight")))     { return UGloamHeldLight::StaticClass(); }
	if (Id == FName(TEXT("StandingGlass"))) { return UGloamStandingGlass::StaticClass(); }
	if (UClass* Wright = UGloamWrightPath::ClassOf(Id)) { return Wright; }
	if (UClass* Harrier = UGloamHarrierPath::ClassFor(Id)) { return Harrier; }
	if (UClass* Warden = GloamWardenPathClass(Id)) { return Warden; }
	if (UClass* Wick = UGloamWickPath::ClassFor(Id)) { return Wick; }
	if (UClass* Wizard = GloamWizardPaths::ClassFor(Id)) { return Wizard; }
	if (UClass* Vigil = UGloamVigilPath::ClassFor(Id)) { return Vigil; }
	return nullptr;
}

void UGloamPathBook::Shape(EGloamSpell Spell, FGloamSpellNumbers& Numbers) const
{
	if (const UGloamPathSkill* Path = Of(Spell))
	{
		Numbers = GloamPaths::Shape(Path->GetRow(), Numbers);
	}
}

bool UGloamPathBook::GoOff(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank)
{
	UGloamPathSkill* Path = Of(Spell);
	return Path && Path->GoOff(Numbers, Rank);
}

bool UGloamPathBook::Press(EGloamSpell Spell)
{
	UGloamPathSkill* Path = Of(Spell);
	return Path && Path->Press();
}

bool UGloamPathBook::IsBusy(EGloamSpell Spell) const
{
	const UGloamPathSkill* Path = Of(Spell);
	return Path && Path->IsBusy();
}

float UGloamPathBook::ActSeconds(EGloamSpell Spell, float Own) const
{
	const UGloamPathSkill* Path = Of(Spell);
	return Path ? Path->ActSeconds(Own) : Own;
}

bool UGloamPathBook::IsHeld(EGloamSpell Spell) const
{
	const UGloamPathSkill* Path = Of(Spell);
	return Path && Path->IsHeld();
}

UGloamPathSkill* UGloamPathBook::Running() const
{
	return Caster && Caster->Channel != EGloamSpell::None && IsHeld(Caster->Channel) ? Of(Caster->Channel) : nullptr;
}

bool UGloamPathBook::PayHold(float DeltaTime)
{
	UGloamPathSkill* Path = Running();
	return !Path || Path->PayHold(DeltaTime);
}

void UGloamPathBook::Hold(float DeltaTime)
{
	if (UGloamPathSkill* Path = Running())
	{
		Path->Hold(DeltaTime);
	}
}

void UGloamPathBook::Ended(EGloamSpell Spell)
{
	if (IsHeld(Spell))
	{
		Of(Spell)->Released();
	}
}

bool UGloamPathBook::LetsRun(EGloamSpell Spell) const
{
	const UGloamPathSkill* Path = Running();
	return Path && Path->LetsBasic() && Caster->IsBasic(Spell);
}

float UGloamPathBook::WalkShare() const
{
	const UGloamPathSkill* Path = Running();
	return Path ? FMath::Clamp(Path->GetRow().Numbers.Walk, 0.f, 1.f) : 1.f;
}

void UGloamPathBook::Refresh()
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(Caster);
	const bool bOn = Hero && GloamPaths::IsOn();
	for (const EGloamSpell Spell : GloamPaths::Skills())
	{
		const int32 Wanted = bOn ? Hero->PathOf(Spell) : 0;
		UGloamPathSkill* Now = Of(Spell);
		if ((Now ? Now->GetRow().Path : 0) == Wanted) { continue; }
		const FGloamPathInfo& Row = GloamPaths::Row(Spell, Wanted);
		UClass* Kind = Row.Path > 0 ? ClassFor(Row.Id) : nullptr;
		if ((Now ? Now->GetRow().Path : 0) == (Kind ? Row.Path : 0))
		{
			continue;
		}
		if (Now)
		{
			if (Caster->Channel == Spell)
			{
				Caster->EndChannel();
			}
			Now->Clear();
			Open.Remove(Spell);
		}
		if (Kind)
		{
			UGloamPathSkill* Made = NewObject<UGloamPathSkill>(this, Kind);
			Made->Setup(Caster, Row);
			Open.Add(Spell, Made);
		}
		Caster->ForgetTuned();
	}
}

void UGloamPathBook::Step(float DeltaTime)
{
	if (!Caster)
	{
		return;
	}
	Refresh();
	TArray<UGloamPathSkill*, TInlineAllocator<8>> Those;
	for (const TPair<EGloamSpell, TObjectPtr<UGloamPathSkill>>& Each : Open)
	{
		Those.Add(Each.Value);
	}
	for (UGloamPathSkill* Each : Those)
	{
		Each->Step(DeltaTime);
	}
}

void UGloamPathBook::Reset()
{
	for (const TPair<EGloamSpell, TObjectPtr<UGloamPathSkill>>& Each : Open)
	{
		if (Each.Value)
		{
			Each.Value->Clear();
		}
	}
}

// ---------------------------------------------------------------- Held Light: the look

namespace GloamPathSkillsLocal
{
	// What the beam hits is worked out along a few straight parts. What is seen is a curve through the same points, in BeamFine steps
	// for each part. A beam that a wall cuts short has fewer points: the steps that are left over lie at its end.
	FVector OnCurve(const FVector& Hand, const TArray<FVector>& Way, int32 Step)
	{
		auto Point = [&Hand, &Way](int32 Index) { return Index <= 0 ? Hand : UGloamSpellCaster::Raised(Way[FMath::Min(Index, Way.Num() - 1)]); };
		auto Pull = [&Point, &Way](int32 Index) { return Index <= 0 || Index >= Way.Num() - 1 ? FVector::ZeroVector : (Point(Index + 1) - Point(Index - 1)) * 0.5; };
		const int32 From = Step / BeamFine;
		const double Part = static_cast<double>(Step % BeamFine) / BeamFine;
		const FVector A = Point(From);
		const FVector B = Point(From + 1);
		if (Part <= 0.0) { return A; }
		const FVector Out = From == 0 ? (B - A) - Pull(1) * 0.5 : Pull(From);                       // the ends leave straight, without an extra swing
		const FVector In = From + 1 >= Way.Num() - 1 ? (B - A) - Pull(From) * 0.5 : Pull(From + 1);
		return FMath::CubicInterp(A, Out, B, In, Part);
	}

	// A flash along one straight part of the way, drawn on the curve.
	void FlashAlong(UGloamFx& Fx, const FVector& Hand, const TArray<FVector>& Way, int32 Of, float Width, float Seconds, EGloamElement Element)
	{
		for (int32 Step = Of * BeamFine; Step < (Of + 1) * BeamFine; ++Step)
		{
			const FVector A = OnCurve(Hand, Way, Step);
			const FVector B = OnCurve(Hand, Way, Step + 1);
			const FVector More = (B - A) * 0.0217;                  // as in UGloamFx: ribbons that meet fade into each other
			Fx.Beam(A - More, B + More, Width, Seconds, Element);
		}
	}
}

void AGloamGlassBeam::Shine(UGloamSpellCaster* InCaster, EGloamElement Element, int32 Knots)
{
	Caster = InCaster;
	const FLinearColor Colour = GloamElementColour(Element);
	for (int32 Index = 0; Index <= Knots * GloamPathSkillsLocal::BeamFine; ++Index)
	{
		USceneComponent* Knot = NewObject<USceneComponent>(this);
		Knot->SetupAttachment(GetRootComponent());
		Knot->RegisterComponent();
		AddInstanceComponent(Knot);
		Knot->SetWorldLocation(GetActorLocation());
		Joints.Add(Knot);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (int32 Index = 1; Index < Joints.Num(); ++Index)
		{
			Links.Add(Fx->Chain(Joints[Index - 1], Joints[Index], Element, 1.f / GloamPathSkillsLocal::BeamFine));
		}
	}
	AddGlow(Joints[0], Colour, 6.f, 260.f);
	AddGlow(Joints.Last(), Colour, 9.f, 420.f);
	AddGlow(Joints[Joints.Num() / 2], Colour, 5.f, 420.f);
	AddTrail(UGloamSpellCaster::MoteOf(Element), Joints.Last(), 34.f, 0.8f, Colour);
}

void AGloamGlassBeam::Follow(const FVector& Hand, const TArray<FVector>& Way)
{
	if (Way.Num() == 0)
	{
		return;
	}
	for (int32 Index = 0; Index < Joints.Num(); ++Index)
	{
		if (Joints[Index]) { Joints[Index]->SetWorldLocation(GloamPathSkillsLocal::OnCurve(Hand, Way, Index)); }
	}
}

void AGloamGlassBeam::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamFx* Fx = Links.Num() > 0 ? UGloamFx::Get(this) : nullptr)
	{
		for (const int32 Link : Links)
		{
			Fx->EndPool(Link);
		}
	}
	Links.Reset();
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Held Light: the skill

float UGloamHeldLight::ActSeconds(float Own) const
{
	return GloamPathSkillsLocal::BeamPose;
}

float UGloamHeldLight::OneTurn() const
{
	return GloamPaths::Turn(OldCooldown(), Lead, Rest);
}

bool UGloamHeldLight::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	UWorld* World = Who ? Who->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}
	Clear();
	Lead = LeadNow();
	Rest = RestNow();
	Wide = SurgeNow();
	FreeLeft = Wide > 1.f ? OneTurn() : 0.f;                   // Deep Current pays for as much as one old lance
	NextBeat = 0.f;
	Beats = 0;
	bPaidFirst = false;
	LookRest = 0.f;
	Mark = ::Cast<AGloamCreature>(Who->GetAimTarget());
	for (float& Yaw : Yaws)
	{
		Yaw = static_cast<float>(Who->GetAim().Rotation().Yaw);
	}
	Lay();

	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamGlassBeam* Made = World->SpawnActor<AGloamGlassBeam>(AGloamGlassBeam::StaticClass(), Who->HandAt(), FRotator::ZeroRotator, Params);
	if (!Made)
	{
		return false;
	}
	Made->Shine(Caster, Element, Parts);
	Made->Follow(Who->HandAt(), Way);
	Caster->Remember(Made);
	Beam = Made;

	Who->GlowHand(Element, 1.f);
	Who->Shake(0.1f);
	Buzz(0.3f, 0.1f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Cue(EGloamCue::LanceCast, Feet(), 0.8f);
		if (FreeLeft > 0.f)
		{
			Fx->Ring(Feet(), 170.f, 0.3f, EGloamElement::Brine);
			Fx->Motes(EGloamMote::Splash, Feet(), FVector::UpVector, 16, 260.f, 0.6f);
		}
	}
	return true;                                               // the first blow falls with the first Hold, a frame from now
}

bool UGloamHeldLight::Press()
{
	return Caster->CastingNow() == Row.Spell && Caster->IsWindingUp();     // else that press would begin the beam a second time
}

void UGloamHeldLight::Step(float DeltaTime)
{
	// The long pose must not stay when the cast was dropped before the beam was there. No other spell of the Wizard uses it.
	const AGloamWizard* Who = Hero();
	UGloamBody* Figure = Who && !Beam.IsValid() && Caster->CastingNow() != Row.Spell ? Who->GetBody() : nullptr;
	if (Figure && Figure->Acting() == EGloamAct::Thrust)
	{
		Figure->StopAct(0.15f);
	}
}

float UGloamHeldLight::HoldCost(float DeltaTime)
{
	if (FreeLeft > 0.f)
	{
		FreeLeft -= DeltaTime;
		bPaidFirst = true;
		return 0.f;
	}
	const float Mana = FMath::Max(NumbersNow().Mana, 0.f);
	// The first beat is paid for at once, or short taps would be nearly free.
	const float Ahead = bPaidFirst ? 0.f : Mana / FMath::Max(Row.Numbers.Beats, 1);
	bPaidFirst = true;
	return Ahead + Mana * DeltaTime / OneTurn();
}

void UGloamHeldLight::Bend(TArrayView<float> Turns, float Goal, float Near, float Far, float DeltaTime)
{
	for (int32 Index = 0; Index < Turns.Num(); ++Index)
	{
		const float Want = Index == 0 ? Goal : Turns[Index - 1];
		const float Most = (Index == 0 ? Near : Far) * DeltaTime;
		float Yaw = Turns[Index] + FMath::Clamp(FMath::FindDeltaAngleDegrees(Turns[Index], Want), -Most, Most);
		if (Index > 0)
		{
			Yaw = Want + FMath::Clamp(FMath::FindDeltaAngleDegrees(Want, Yaw), -GloamPathSkillsLocal::BeamLag, GloamPathSkillsLocal::BeamLag);
		}
		Turns[Index] = FMath::UnwindDegrees(Yaw);
	}
}

AGloamCreature* UGloamHeldLight::PickMark() const
{
	const FVector From = Feet();
	TArray<AGloamCreature*> Found;
	Caster->Gather(From, NumbersNow().Range, Found);
	AGloamCreature* Best = nullptr;
	float Least = GloamPathSkillsLocal::MarkDegrees;
	for (AGloamCreature* Each : Found)
	{
		const FVector Gap = GloamPathSkillsLocal::OnFloor(Each->GetActorLocation()) - From;
		const float Off = FMath::Abs(FMath::FindDeltaAngleDegrees(Yaws[0], static_cast<float>(Gap.Rotation().Yaw)));
		if (Off < Least && Caster->CanSee(From, Each))
		{
			Least = Off;
			Best = Each;
		}
	}
	return Best;
}

// With the thumb on the button nobody holds the right stick, and the hero's aim would swing round to wherever he walks. So the
// beam holds on to its foe by itself then, and to its direction when there is none: walking sideways sweeps it along.
void UGloamHeldLight::Steer(float DeltaTime)
{
	const AGloamWizard* Who = Hero();
	LookRest -= DeltaTime;
	float Goal = Yaws[0];
	if (IsSteered())
	{
		Goal = static_cast<float>(Who->GetAim().Rotation().Yaw);
		Mark = ::Cast<AGloamCreature>(Who->GetAimTarget());
	}
	else
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(Caster);
		const bool bHelp = !Game || Game->GetOptions().AimAssist > 0.f;
		const FVector From = Feet();
		const AGloamCreature* Held = Mark.Get();
		if (!bHelp || !Held || !Held->IsUp() || FVector::Dist2D(Held->GetActorLocation(), From) > NumbersNow().Range + 60.f || !Caster->CanSee(From, Held))
		{
			Mark.Reset();
			if (bHelp && LookRest <= 0.f)
			{
				LookRest = 0.1f;
				Mark = PickMark();
			}
		}
		if (const AGloamCreature* Next = Mark.Get())
		{
			const FVector Gap = GloamPathSkillsLocal::OnFloor(Next->GetActorLocation()) - From;
			Goal = Gap.Size() > 5.0 ? static_cast<float>(Gap.Rotation().Yaw) : Goal;
		}
	}
	Bend(Yaws, Goal, Row.Numbers.Near, Row.Numbers.Far, DeltaTime);
}

void UGloamHeldLight::Lay()
{
	const FVector From = Feet();
	const float Range = NumbersNow().Range;
	Way.Reset();
	Way.Add(From);
	bWall = false;
	for (int32 Index = 0; Index < Parts && !bWall; ++Index)
	{
		const FVector Last = Way.Last();
		const FVector Next = From + GloamPathSkillsLocal::Heading(Yaws[Index]) * (Range * (Index + 1) / Parts);
		Way.Add(StopAt(Last, Next, bWall));
	}
}

void UGloamHeldLight::Hold(float DeltaTime)
{
	AGloamWizard* Who = Hero();
	if (!Who || !Beam.IsValid())
	{
		return;
	}
	Steer(DeltaTime);
	Lay();
	Beam->Follow(Who->HandAt(), Way);
	Who->FaceFor(GloamPathSkillsLocal::Heading(Yaws[0]), 0.15f);
	if (const UGloamBody* Figure = Who->GetBody())
	{
		if (Figure->Acting() == EGloamAct::None)
		{
			Who->Perform(EGloamAct::Thrust, GloamPathSkillsLocal::BeamPose, 0.02f);     // after a stagger, or when the pose ran out
		}
	}

	NextBeat -= DeltaTime;
	for (int32 Most = 4; NextBeat <= 0.f && Most > 0; --Most)  // at most four in one frame, after a long one
	{
		NextBeat += OneTurn() / FMath::Max(Row.Numbers.Beats, 1);
		Beat();
		if (!Beam.IsValid())
		{
			return;                                            // that blow ended the fight
		}
	}
}

void UGloamHeldLight::Beat()
{
	const int32 Whole = FMath::Max(Row.Numbers.Beats, 1);
	++Beats;
	const FGloamCredit Credit(Caster, Row.Spell);
	const float HalfWidth = NumbersNow().Radius * (FreeLeft > 0.f ? Wide : 1.f);
	const bool bJolts = RankNow() >= 10;
	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	const TArray<FVector> Now = Way;                           // a blow may clear the beam

	AGloamWizard* Who = Hero();
	Who->GlowHand(Element, 0.7f);
	Buzz(0.1f, 0.07f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		// One part flares at each beat, the next one at the next: the light is seen to run outward.
		const int32 Flare = (Beats - 1) % FMath::Max(Now.Num() - 1, 1);
		const FVector Tip = UGloamSpellCaster::Raised(Now.Last());
		const FVector Back = (Now[0] - Now.Last()).GetSafeNormal2D();
		GloamPathSkillsLocal::FlashAlong(*Fx, Who->HandAt(), Now, Flare, HalfWidth * 0.6f, 0.24f, Element);
		Fx->Motes(bWall ? EGloamMote::Splinter : EGloamMote::Glint, Tip, Back + FVector(0.0, 0.0, 0.5), 5, 240.f, 0.7f, 0.8f, GloamElementColour(Element));
		if ((Beats - 1) % Whole == 0)
		{
			Fx->Cue(EGloamCue::CoilHum, Now[0], FMath::FRandRange(1.45f, 1.55f));
		}
	}

	const FVector Along = (Now.Last() - Now[Now.Num() - 2]).GetSafeNormal2D();
	for (int32 Index = 1; Index < Now.Num(); ++Index)
	{
		const bool bEnd = Index == Now.Num() - 1;
		Smash(Now[Index - 1], Now[Index] + Along * (bEnd && bWall ? 40.0 : 0.0), HalfWidth);
	}
	if (!Beam.IsValid())
	{
		return;
	}
	const FGloamHit Hit = Caster->HitOf(Row.Spell, 1.f / Whole);
	StrikeAlong(Now, HalfWidth, Hit, bJolts);
	if (!Beam.IsValid())
	{
		return;
	}

	if (Caster->HasPower(EGloamPower::ReturningGlass))
	{
		FGloamHit Again = Hit;
		Again.Amount *= GloamPathSkillsLocal::ReturnShare * Caster->PowerShare(EGloamPower::ReturningGlass);
		const TWeakObjectPtr<UGloamHeldLight> Weak(this);
		Caster->Later(GloamPathSkillsLocal::ReturnAfter, [Weak, Now, HalfWidth, Again, bJolts]()
		{
			if (const UGloamHeldLight* Self = Weak.Get())
			{
				if (UGloamFx* Fx = UGloamFx::Get(Self->Caster))
				{
					Fx->Beam(UGloamSpellCaster::Raised(Now.Last()), UGloamSpellCaster::Raised(Now[Now.Num() - 2]), 14.f, 0.16f, Again.Element);
				}
				Self->StrikeAlong(Now, HalfWidth, Again, bJolts);
			}
		});
	}
	if (Beats % Whole == 0)
	{
		TurnDone();
	}
}

// What the old lance does once for each cast, the beam does once for each turn: the Guard and the Echo lens.
void UGloamHeldLight::TurnDone()
{
	GuardAgain();
	const float Chance = Caster->LensOn(Row.Spell).EchoChance;
	if (Chance <= 0.f || FMath::FRand() >= Chance)
	{
		return;
	}
	const TArray<FVector> Before = Way;
	const TWeakObjectPtr<UGloamHeldLight> Weak(this);
	Caster->Later(GloamFeel::EchoAfter, [Weak, Before]()
	{
		const UGloamHeldLight* Self = Weak.Get();
		if (!Self || !Self->Hero())
		{
			return;
		}
		const TArray<FVector> Now = Self->Beam.IsValid() ? Self->Way : Before;     // the beam may have moved on, or ended
		const float HalfWidth = Self->NumbersNow().Radius;
		const FGloamHit Hit = Self->Caster->HitOf(Self->Row.Spell);                 // a whole turn at one blow
		if (UGloamFx* Fx = UGloamFx::Get(Self->Caster))
		{
			for (int32 Index = 0; Index + 1 < Now.Num(); ++Index)
			{
				GloamPathSkillsLocal::FlashAlong(*Fx, Self->Hero()->HandAt(), Now, Index, HalfWidth * 0.9f, 0.26f, Hit.Element);
			}
			Fx->Ring(Self->Feet(), 95.f, 0.22f, Hit.Element);
			Fx->Ring(Self->Feet(), 125.f, 0.4f, Hit.Element);
			Fx->Cue(EGloamCue::LanceCast, Self->Feet(), 1.15f);
		}
		Self->StrikeAlong(Now, HalfWidth, Hit, Self->RankNow() >= 10);
	});
}

void UGloamHeldLight::Clear()
{
	if (AGloamGlassBeam* Thing = Beam.Get())
	{
		const AGloamWizard* Who = Hero();
		if (UGloamFx* Fx = Way.Num() > 1 ? UGloamFx::Get(Caster) : nullptr)
		{
			for (int32 Index = 1; Index < Way.Num(); ++Index)
			{
				Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Way[Index]), FVector::UpVector, 5, 150.f, 1.f, 0.8f);
			}
		}
		Thing->Destroy();
		UGloamBody* Figure = Who ? Who->GetBody() : nullptr;
		if (Figure && Figure->Acting() == EGloamAct::Thrust)
		{
			Figure->StopAct(0.15f);
		}
	}
	Beam.Reset();
	Mark.Reset();
	Way.Reset();
	FreeLeft = 0.f;
}

// ---------------------------------------------------------------- Standing Glass: the lance that waits

void AGloamStuckLance::Stick(UGloamSpellCaster* InCaster, AGloamCreature* InHost, const FVector& Direction, EGloamElement InElement)
{
	Caster = InCaster;
	Host = InHost;
	Element = InElement;
	Gap = InHost ? GetActorLocation() - InHost->GetActorLocation() : FVector::ZeroVector;
	const FLinearColor Colour = GloamElementColour(Element);
	USceneComponent* Holder = nullptr;
	AddBody(TEXT("SM_FxShard"), Colour, 5.f, 1.f, Holder);
	Joint = Holder;
	const FRotator Slant(-17.f, static_cast<float>(Direction.Rotation().Yaw), 0.f);    // it came from the hand and points a little down
	Joint->SetWorldRotation(Slant);
	Joint->SetWorldLocation(GetActorLocation() - Slant.Vector() * 55.0);
	Joint->SetRelativeScale3D(FVector(7.0, 1.6, 1.6));
	Lamp = AddGlow(nullptr, Colour, 3.f, 340.f);
	AddTrail(UGloamSpellCaster::MoteOf(Element), GetRootComponent(), 14.f, 0.7f, Colour);
}

void AGloamStuckLance::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (const AGloamCreature* Who = Host.Get())
	{
		if (Who->IsUp())
		{
			const FVector At = Who->GetActorLocation() + Gap;
			SetActorLocation(FVector(At.X, At.Y, GetActorLocation().Z));
		}
		else
		{
			Host.Reset();                                      // it stays where its foe fell, and can still be set off there
		}
	}

	const float Strong = Share();
	if (Lamp)
	{
		Lamp->SetIntensity(3.f + 15.f * Strong * Strong + (Strong >= 1.f ? 4.f * FMath::Sin(Stood * 14.f) : 0.f));
	}
	if (Joint)
	{
		const double Thick = 1.6 + 1.2 * Strong;
		Joint->SetRelativeScale3D(FVector(7.0, Thick, Thick));
	}
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Floor = GloamPathSkillsLocal::OnFloor(GetActorLocation());
	Pulse -= DeltaTime;
	if (Fx && Pulse <= 0.f)
	{
		Pulse = 0.55f;
		Fx->Ring(Floor, Radius, 0.4f, Element);                // as far as the burst will reach
	}
	if (!bShone && Strong >= 1.f)
	{
		bShone = true;                                         // seen, heard and felt: it will not get any stronger
		if (Fx)
		{
			Fx->Cue(EGloamCue::MarkSet, Floor, 1.4f);
			Fx->Motes(EGloamMote::Star, GetActorLocation(), FVector::UpVector, 14, 260.f, 0.8f, 1.f, GloamElementColour(Element));
		}
		if (AGloamController* Pad = bEcho ? nullptr : AGloamController::Find(this))
		{
			Pad->Rumble(0.22f, 0.06f);
		}
	}
}

// ---------------------------------------------------------------- Standing Glass: the skill

AGloamStuckLance* UGloamStandingGlass::Own() const
{
	for (const TWeakObjectPtr<AGloamStuckLance>& Each : Standing)
	{
		AGloamStuckLance* Glass = Each.Get();
		if (Glass && !Glass->bEcho)
		{
			return Glass;
		}
	}
	return nullptr;
}

bool UGloamStandingGlass::Press()
{
	if (AGloamStuckLance* Glass = Own())
	{
		Glass->bWanted = true;
		return true;
	}
	if (Caster->CastingNow() == Row.Spell && Caster->IsWindingUp())
	{
		bSoon = true;                                          // nothing pressed is lost: it bursts as soon as it has landed
		return true;
	}
	return false;
}

AGloamCreature* UGloamStandingGlass::FirstAlong(const FVector& From, const FVector& To, float HalfWidth) const
{
	const double Length = FVector::Dist2D(From, To);
	const FVector Along = (To - From).GetSafeNormal2D();
	TArray<AGloamCreature*> Found;
	Caster->Gather((From + To) * 0.5, static_cast<float>(Length) * 0.5f + HalfWidth, Found);
	AGloamCreature* First = nullptr;
	double Least = TNumericLimits<double>::Max();
	for (AGloamCreature* Each : Found)
	{
		const FVector Spot = GloamPathSkillsLocal::OnFloor(Each->GetActorLocation());
		const FVector Near = FMath::ClosestPointOnSegment(Spot, From, To);
		const double Way = (Spot - From) | Along;
		if (Way < Least && FVector::Dist2D(Spot, Near) <= HalfWidth + GloamPathSkillsLocal::BodyRadius(Each) && Caster->CanSee(Near, Each))
		{
			Least = Way;
			First = Each;
		}
	}
	return First;
}

bool UGloamStandingGlass::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	UWorld* World = Who ? Who->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}
	const bool bAgain = Caster->IsEcho();
	const bool bAtOnce = bSoon && !bAgain;
	if (!bAgain)
	{
		bSoon = false;
		if (AGloamStuckLance* Old = Own())
		{
			Burst(*Old);                                       // only Gloam.Cast comes here with one standing
			if (!Who->IsUp())
			{
				return false;
			}
		}
		Caster->ClearCooldown(Row.Spell);                      // it starts with the burst
	}

	const FVector From = Feet();
	const FVector Aim = Who->GetAim();
	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	const FVector Far = From + Aim * Numbers.Range;
	FVector To = Far;
	TWeakObjectPtr<AGloamCreature> Struck;
	bool bWall = false;
	for (int32 Try = 0; Try < 5; ++Try)                        // glass goes through crates and urns, as before, but not past its foe
	{
		To = StopAt(From, Far, bWall);
		AGloamCreature* First = FirstAlong(From, To, Numbers.Radius);
		Struck = First;
		if (First)
		{
			const double Length = FVector::Dist2D(From, To);
			To = From + Aim * FMath::Clamp((GloamPathSkillsLocal::OnFloor(First->GetActorLocation()) - From) | Aim, 0.0, Length);
		}
		const int32 Broken = Smash(From, To + Aim * (bWall && !First ? 40.0 : 0.0), Numbers.Radius);
		if (Broken == 0 || First || !bWall)
		{
			break;
		}
	}
	AGloamCreature* Foe = Struck.Get();
	Foe = Foe && Foe->IsUp() ? Foe : nullptr;
	if (!Foe && bWall)
	{
		To -= Aim * 25.0;                                      // in front of the wall, so that the burst sees the room
	}

	Who->GlowHand(Element, 1.f);
	Who->Shake(0.1f);
	Buzz(0.26f, 0.08f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Beam(Who->HandAt(), UGloamSpellCaster::Raised(To), 26.f, 0.16f, Element);
		Fx->Motes(EGloamMote::Splinter, UGloamSpellCaster::Raised(To), -Aim + FVector(0.0, 0.0, 0.5), 9, 300.f, 0.6f, 0.9f, GloamElementColour(Element));
		Fx->Cue(EGloamCue::LanceCast, From, bAgain ? 1.3f : 1.12f);
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamStuckLance* Glass = World->SpawnActor<AGloamStuckLance>(AGloamStuckLance::StaticClass(), UGloamSpellCaster::Raised(To), FRotator::ZeroRotator, Params);
	if (!Glass)
	{
		return false;
	}
	Glass->Full = FMath::Max(Row.Numbers.Full * OldCooldown(), 0.2f);
	Glass->Life = FMath::Max(Row.Numbers.Seconds * Caster->LensOn(Row.Spell).LengthScale, Glass->Full + 0.5f);
	Glass->HalfWidth = Numbers.Radius;
	Glass->Radius = Numbers.Radius * Row.Numbers.Reach;
	Glass->bEcho = bAgain;
	Glass->bWanted = bAtOnce;
	Glass->bKept = !bAgain && Caster->IsHeldDown(Row.Spell);
	Glass->Stick(Caster, Foe, Aim, Element);
	Standing.Add(Glass);
	Caster->Remember(Glass);

	if (Foe)
	{
		FGloamHit Hit = Caster->HitOf(Row.Spell, Row.Numbers.First);
		Hit.Origin = From;
		Caster->Strike(Foe, Hit);
		if (Rank >= 10)
		{
			Jolt(Foe);
		}
	}
	return true;
}

void UGloamStandingGlass::Step(float DeltaTime)
{
	bSoon = bSoon && Caster->CastingNow() == Row.Spell;        // a dodge has dropped that cast
	Standing.RemoveAll([](const TWeakObjectPtr<AGloamStuckLance>& Each) { return !Each.IsValid(); });
	if (Standing.Num() == 0)
	{
		return;
	}
	const bool bDown = Caster->IsHeldDown(Row.Spell);
	const TArray<TWeakObjectPtr<AGloamStuckLance>> Those = Standing;
	for (const TWeakObjectPtr<AGloamStuckLance>& Each : Those)
	{
		AGloamStuckLance* Glass = Each.Get();
		if (!Glass)
		{
			continue;                                          // an earlier burst has ended the fight
		}
		Glass->Stood += DeltaTime;
		Glass->bKept = Glass->bKept && bDown;
		// Who keeps the button down wants the skill again and again, as with every other skill. An echo waits for the lance
		// it came with; when that one is gone it goes off by itself.
		const bool bStrong = Glass->Share() >= 1.f;
		const bool bAlone = Glass->bEcho && !Own();
		if ((Glass->bWanted && Glass->Stood >= GloamPathSkillsLocal::Fuse) || Glass->Stood >= Glass->Life || (bStrong && (Glass->bKept || bAlone)))
		{
			Burst(*Glass);
		}
	}
}

void UGloamStandingGlass::Burst(AGloamStuckLance& Glass)
{
	const FVector At = GloamPathSkillsLocal::OnFloor(Glass.GetActorLocation());
	const float Strong = Glass.Share();
	const float Reach = Glass.Radius;
	const float HalfWidth = Glass.HalfWidth;
	const bool bWasEcho = Glass.bEcho;
	Standing.RemoveAll([&Glass](const TWeakObjectPtr<AGloamStuckLance>& Each) { return !Each.IsValid() || Each.Get() == &Glass; });
	Glass.Destroy();
	if (!bWasEcho)
	{
		StartCooldown();
		for (const TWeakObjectPtr<AGloamStuckLance>& Each : Standing)
		{
			Each->bWanted = true;                              // the echoes go with it
		}
	}

	const FGloamCredit Credit(Caster, Row.Spell);
	const bool bJolts = RankNow() >= 10;
	const float Part = GloamPaths::BurstShare(Row.Numbers, Strong);
	FGloamHit Hit = Caster->HitOf(Row.Spell, Part);
	Hit.bStagger = Strong >= 1.f;                              // only patience staggers
	const FLinearColor Colour = GloamElementColour(Hit.Element);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(UGloamSpellCaster::Raised(At), Reach, Hit.Element, 0.5f + 0.9f * Strong);
		Fx->Motes(EGloamMote::Splinter, UGloamSpellCaster::Raised(At), FVector::UpVector, 10 + FMath::RoundToInt32(26.f * Strong), 380.f + 260.f * Strong, 1.f, 1.f, Colour);
		Fx->Scar(At, Reach * (0.4f + 0.3f * Strong), Hit.Element);
		Fx->Cue(Strong >= 1.f ? EGloamCue::MarkBurst : EGloamCue::WardBreak, At, FMath::FRandRange(1.15f, 1.3f) - 0.2f * Strong);
	}
	if (AGloamWizard* Who = Hero())
	{
		Who->Shake(0.08f + 0.16f * Strong);
	}
	Buzz(0.15f + 0.35f * Strong, 0.06f + 0.1f * Strong);

	if (Caster->HasPower(EGloamPower::ReturningGlass))
	{
		// The whole lance comes home: what it did when it stuck and what it did now, at the share the old one returns with.
		const float Amount = Caster->HitOf(Row.Spell, (Row.Numbers.First + Part) * GloamPathSkillsLocal::ReturnShare * Caster->PowerShare(EGloamPower::ReturningGlass)).Amount;
		const TWeakObjectPtr<UGloamStandingGlass> Weak(this);
		Caster->Later(GloamPathSkillsLocal::ReturnAfter, [Weak, At, HalfWidth, Amount, bJolts]()
		{
			if (const UGloamStandingGlass* Self = Weak.Get())
			{
				Self->Line(At, Self->Feet(), HalfWidth, Amount, bJolts);
			}
		});
	}

	const TArray<AGloamCreature*> Found = Caster->StrikeCircle(At, Reach, Hit);      // last: it may end the fight
	for (AGloamCreature* Each : Found)
	{
		if (bJolts)
		{
			Jolt(Each);
		}
	}
}

void UGloamStandingGlass::Clear()
{
	const TArray<TWeakObjectPtr<AGloamStuckLance>> Those = MoveTemp(Standing);
	Standing.Reset();
	bSoon = false;
	for (const TWeakObjectPtr<AGloamStuckLance>& Each : Those)
	{
		if (AGloamStuckLance* Glass = Each.Get())
		{
			Glass->Destroy();
		}
	}
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamPathSkillsLocal
{
	EGloamSpell SkillNamed(const FString& Word)
	{
		const UEnum* Names = StaticEnum<EGloamSpell>();
		for (int32 Index = 1; Index < GloamCount<EGloamSpell>(); ++Index)
		{
			if (Word.Equals(Names->GetNameStringByValue(Index), ESearchCase::IgnoreCase))
			{
				return static_cast<EGloamSpell>(Index);
			}
		}
		return EGloamSpell::None;
	}

	// Gloam.Trial.Path <skill> <0|1|2>. Without words: what there is, and the arithmetic.
	void ChoosePath(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		if (Args.Num() < 2)
		{
			for (const EGloamSpell Spell : GloamPaths::Skills())
			{
				const int32 Rank = FMath::Max(Who ? Who->RankOf(Spell) : 0, GloamPaths::FirstRank);
				UE_LOG(LogGloam, Display, TEXT("Gloam.Trial.Path: %s"), *GloamPaths::Sums(Spell, Rank));
			}
			return;
		}
		const EGloamSpell Spell = SkillNamed(Args[0]);
		const int32 Path = FCString::Atoi(*Args[1]);
		if (!Who || Spell == EGloamSpell::None || !Who->ChoosePath(Spell, Path))
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Trial.Path <skill> <0|1|2>: %s"), Who ? TEXT("there is no such path") : TEXT("there is no hero"));
			return;
		}
		if (Path > 0)
		{
			GloamPaths::SwitchOn();
		}
		const FText& Name = Path > 0 ? GloamPaths::Row(Spell, Path).Name : GloamRules::Spell(Spell).Name;
		UE_LOG(LogGloam, Display, TEXT("Gloam.Trial.Path: %s goes %d, %s"), *Args[0], Path, *Name.ToString());
		if (Path > 0 && !GloamPaths::IsOpen(Who->Data(), Spell))
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Trial.Path: the learned rank is %d and has to be %d, so the path sleeps. Gloam.Learn 8 helps, but it changes the saved hero"),
				Who->Data().SpellRanks.FindRef(Spell), GloamPaths::FirstRank);
		}
		if (UGloamUi* Ui = UGloamUi::Get(World))
		{
			Ui->Toast(Name, GloamElementColour(GloamRules::Spell(Spell).Element));
		}
	}

	struct FPathMeter
	{
		TWeakObjectPtr<AGloamCreature> Post;
		FDelegateHandle Ear;
		float Dealt = 0.f;
		float Even = 0.f;                     // the same with the luck of the crits taken out
		int32 Blows = 0;
		double Until = 0.0;                   // the caster may drop its own reminder, and no foe may stay unhurt for good
	};

	// Gloam.Trial.PathMeter [seconds]: makes the foe aimed at a post that cannot fall, and counts what it takes.
	void MeterPath(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Me = AGloamWizard::Find(World);
		UGloamSpellCaster* Hand = Me ? Me->GetCaster() : nullptr;
		const UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		AGloamCreature* Post = Me ? ::Cast<AGloamCreature>(Me->GetAimTarget()) : nullptr;
		if (!Hand || !Who || !Post)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Trial.PathMeter: aim at a foe first"));
			return;
		}
		const float Seconds = Args.Num() > 0 ? FMath::Clamp(FCString::Atof(*Args[0]), 1.f, 60.f) : 10.f;
		const float Extra = Who->Sheet().CritDamage;
		const float Unit = GloamRules::TunedDamage(Who->Sheet(), Who->Data(), EGloamSpell::GlassLance, FMath::Max(Who->RankOf(EGloamSpell::GlassLance), 1));
		const TSharedRef<FPathMeter> Meter = MakeShared<FPathMeter>();
		Meter->Post = Post;
		Meter->Until = World->GetTimeSeconds() + Seconds;
		Meter->Ear = Post->OnHurt.AddLambda([Meter, Extra](AGloamCreature* Struck, float Amount, const FGloamHit& Hit)
		{
			if (!Struck->GetWorld() || Struck->GetWorld()->GetTimeSeconds() > Meter->Until + 0.1)
			{
				return;
			}
			Meter->Dealt += Amount;
			Meter->Even += Hit.bCrit ? Amount / (1.f + Extra) : Amount;
			++Meter->Blows;
			Struck->Heal(Amount);
		});
		Hand->Later(Seconds, [Meter, Seconds, Unit]()
		{
			if (AGloamCreature* Old = Meter->Post.Get())
			{
				Old->OnHurt.Remove(Meter->Ear);
			}
			UE_LOG(LogGloam, Display, TEXT("Gloam.Trial.PathMeter: %.1f s, %d blows, %.0f damage, %.0f without crits, which is %.2f old lances"),
				Seconds, Meter->Blows, Meter->Dealt, Meter->Even, Meter->Even / FMath::Max(Unit, 0.01f));
		});
	}

	FAutoConsoleCommandWithWorldAndArgs PathConsole(TEXT("Gloam.Trial.Path"),
		TEXT("Gloam.Trial.Path GlassLance <0|1|2>: the way a skill goes from rank 6. Without words it logs the arithmetic"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ChoosePath));
	FAutoConsoleCommandWithWorldAndArgs PathMeterConsole(TEXT("Gloam.Trial.PathMeter"),
		TEXT("Gloam.Trial.PathMeter [seconds]: the foe aimed at cannot fall for so long, and the damage it takes is counted"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&MeterPath));
}
#endif
