#include "Hero/GloamWickPaths.h"

#include "Hero/GloamGuard.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWickKit.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamWizard.h"

#include "CoreGlobals.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace GloamWickPathsLocal
{
	constexpr int32 ComboCuts = 4;
	constexpr float ComboMemory = 1.1f;            // as in GloamWickKit.cpp, like the next ones
	constexpr float CrossShare = 1.6f / 0.7f;
	constexpr float KnifeSpeed = 1900.f;
	constexpr float KnifeDegrees = 60.f;
	constexpr int32 FourthKnives = 4;
	constexpr float LeapLength = 420.f;
	constexpr float BleedShare = 0.2f / 2.2f;
	constexpr int32 BleedBeats = 6;
	constexpr float HookSpeed = 3800.f;
	constexpr float FlowMark = 60.f;
	constexpr float PushFade = 0.18f;              // seconds; a push goes about speed times this. GloamCreature.cpp
	constexpr float TooEarly = 0.12f;              // after the first half has landed
	constexpr float MostBlow = 60.f;               // times the damage of the weapon, before crits: the hard stop of the design

	const FLinearColor DarkTint(0.26f, 0.13f, 0.46f);

	// The two that others ask about. There is one hero, so there is one of each.
	TWeakObjectPtr<UGloamChangedPlaces> Swapped;
	TWeakObjectPtr<UGloamLongDark> Darkness;

	float Between(const FVector& A, const FVector& B)
	{
		return static_cast<float>(FVector::Dist2D(A, B));
	}

	FVector WayTo(const FVector& From, const FVector& To, const FVector& Else)
	{
		return (To - From).GetSafeNormal2D(UE_SMALL_NUMBER, Else);
	}

	bool IsUp(const AGloamCreature* Who)
	{
		return IsValid(Who) && Who->IsUp();
	}

	// Large: whoever has a stagger bar.
	bool IsSmall(const AGloamCreature* Who)
	{
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(Who);
		return Foe && GloamKitLib::CanBeMoved(Foe) && !UGloamGuard::IsLarge(*Foe);
	}

	FQuat Spin(float Degrees, float Lean = 0.f)
	{
		return FRotator(Lean, FMath::Fmod(Degrees, 360.f), 0.f).Quaternion();
	}
}

bool GloamWickWorld::Hides(const AGloamWizard& Who)
{
	const UGloamLongDark* Dark = GloamWickPathsLocal::Darkness.Get();
	const UGloamSpellCaster* Hands = Who.GetCaster();
	return Dark && Dark->IsDark() && Hands && Hands->FindKit<UGloamWickKit>() != nullptr;
}

void GloamWickWorld::FoeStruck(const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit, const AActor* Causer)
{
	if (UGloamChangedPlaces* Path = GloamWickPathsLocal::Swapped.Get())
	{
		Path->FoeStruck(From, To, HalfWidth, Hit, Causer);
	}
}

// ---------------------------------------------------------------- Props

AGloamWickProp* AGloamWickProp::Make(UGloamSpellCaster* InCaster, const FVector& At)
{
	AGloamWickProp* Prop = InCaster ? GloamKitLib::Spawn<AGloamWickProp>(InCaster->GetWorld(), At) : nullptr;
	if (Prop)
	{
		Prop->SourceCaster = InCaster;
		InCaster->Remember(Prop);
	}
	return Prop;
}

int32 AGloamWickProp::Add(FName Mesh, const FLinearColor& Colour, float Glow, const FVector& Scale)
{
	if (USceneComponent* Joint = AddBody(Mesh, Colour, Glow, Scale))
	{
		Joint->SetWorldLocation(GetActorLocation());
	}
	return BodyJoints.Num() - 1;
}

int32 AGloamWickProp::AddCord(int32 Links)
{
	const int32 First = BodyJoints.Num();
	for (int32 Index = 0; Index < Links; ++Index)
	{
		Add(TEXT("SM_FxChainLink"), FLinearColor::White, -1.f, FVector(1.3, 1.0, 1.0));
	}
	return First;
}

void AGloamWickProp::Put(int32 Index, const FVector& At, const FQuat& Turn)
{
	if (USceneComponent* Joint = Part(Index))
	{
		Joint->SetWorldLocationAndRotation(At, Turn);
	}
}

void AGloamWickProp::Show(int32 Index, bool bOn)
{
	if (USceneComponent* Joint = Part(Index))
	{
		Joint->SetVisibility(bOn, true);
	}
}

void AGloamWickProp::LayCord(int32 First, int32 Links, const FVector& From, const FVector& To, float Sag)
{
	const FVector Along = To - From;
	const FQuat Lay = Along.ToOrientationQuat();
	for (int32 Index = 0; Index < Links; ++Index)
	{
		const float Share = (Index + 0.5f) / Links;
		Put(First + Index, From + Along * Share - FVector(0.0, 0.0, FMath::Sin(Share * UE_PI) * Sag),
			Lay * FQuat(FVector::ForwardVector, (Index % 2) * UE_HALF_PI));
	}
}

AGloamWickShadow* AGloamWickShadow::Rise(UGloamSpellCaster* InCaster, const FVector& At, const FVector& Facing)
{
	if (!InCaster)
	{
		return nullptr;
	}
	const FVector Look = Facing.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	AGloamWickShadow* Twin = GloamKitLib::Spawn<AGloamWickShadow>(InCaster->GetWorld(), GloamKitLib::Flat(At), FRotator(0.0, Look.Rotation().Yaw, 0.0));
	if (!Twin)
	{
		return nullptr;
	}
	Twin->SourceCaster = InCaster;
	UGloamBody* Copy = NewObject<UGloamBody>(Twin);
	Copy->SetupAttachment(Twin->GetRootComponent());
	Copy->SetCastShadow(false);
	Copy->RegisterComponent();
	Twin->AddInstanceComponent(Copy);
	if (Copy->Dress(GloamRules::Class(EGloamHeroClass::Wickblade).BodyMesh, EGloamStance::Knives))
	{
		Copy->Hold(true, TEXT("SM_HeldWickKnives"));
		Copy->SetGlow(GloamWickPathsLocal::DarkTint, 1.6f);
		Twin->Figure = Copy;
	}
	else
	{
		Copy->DestroyComponent();
		if (USceneComponent* Lamp = Twin->AddBody(TEXT("SM_FxLamp"), GloamWickPathsLocal::DarkTint, 2.f, FVector(1.5)))
		{
			Lamp->SetRelativeLocation(FVector(0.0, 0.0, 95.0));
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(Twin))
	{
		Fx->Trail(EGloamMote::Smoke, Twin->GetRootComponent(), 26.f, 1.f, GloamWickPathsLocal::DarkTint);
	}
	InCaster->Remember(Twin);
	return Twin;
}

void AGloamWickShadow::Cut(const FVector& At, const FVector& Look, EGloamAct Act, float Seconds)
{
	const FVector Way = Look.GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	SetActorLocationAndRotation(GloamKitLib::Flat(At), FRotator(0.0, Way.Rotation().Yaw, 0.0));
	if (Figure)
	{
		Figure->Act(Act, Seconds, 0.3f);
	}
}

void AGloamWickShadow::Leave()
{
	if (Figure)
	{
		Figure->Dissolve(0.3f);
	}
	SetLifeSpan(0.35f);
}

// ---------------------------------------------------------------- What every path uses

UClass* UGloamWickPath::ClassFor(FName Id)
{
	if (Id == FName(TEXT("CrossedWicks")))    { return UGloamCrossedWicks::StaticClass(); }
	if (Id == FName(TEXT("LongWick")))        { return UGloamLongWick::StaticClass(); }
	if (Id == FName(TEXT("TheWayBack")))      { return UGloamTheWayBack::StaticClass(); }
	if (Id == FName(TEXT("ChangedPlaces")))   { return UGloamChangedPlaces::StaticClass(); }
	if (Id == FName(TEXT("KickedLamp")))      { return UGloamKickedLamp::StaticClass(); }
	if (Id == FName(TEXT("HungLamp")))        { return UGloamHungLampPath::StaticClass(); }
	if (Id == FName(TEXT("KnivesHome")))      { return UGloamKnivesHome::StaticClass(); }
	if (Id == FName(TEXT("OverTheShoulder"))) { return UGloamOverTheShoulder::StaticClass(); }
	if (Id == FName(TEXT("LongDark")))        { return UGloamLongDark::StaticClass(); }
	if (Id == FName(TEXT("SecondShadow")))    { return UGloamSecondShadow::StaticClass(); }
	if (Id == FName(TEXT("SwingLine")))       { return UGloamSwingLine::StaticClass(); }
	if (Id == FName(TEXT("TwoHooks")))        { return UGloamTwoHooks::StaticClass(); }
	if (Id == FName(TEXT("OneLongLine")))     { return UGloamOneLongLine::StaticClass(); }
	if (Id == FName(TEXT("AllForOne")))       { return UGloamAllForOne::StaticClass(); }
	if (Id == FName(TEXT("ShortFuse")))       { return UGloamShortFuse::StaticClass(); }
	if (Id == FName(TEXT("SlowCandle")))      { return UGloamSlowCandle::StaticClass(); }
	return nullptr;
}

UGloamWickKit* UGloamWickPath::Kit() const
{
	return Caster ? Caster->FindKit<UGloamWickKit>() : nullptr;
}

void UGloamWickPath::Join()
{
	if (UGloamWickKit* Own = Kit())
	{
		Own->Paths.AddUnique(this);
	}
}

bool UGloamWickPath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	Join();
	UGloamWickKit* Own = Kit();
	return Own && Own->Cast(Row.Spell, Numbers, Rank);         // which calls Go
}

void UGloamWickPath::Step(float DeltaTime)
{
	Join();
	if (Kit() && Lives())
	{
		const FGloamCredit Credit(Caster, Row.Spell);
		Run(DeltaTime);
	}
}

void UGloamWickPath::Clear()
{
	Drop();
	if (UGloamWickKit* Own = Kit())
	{
		Own->Paths.Remove(this);
	}
}

FGloamWickWay UGloamWickPath::Tune() const
{
	return GloamWickWays::Of(Row.Id, RankNow());
}

const FGloamLensEffect& UGloamWickPath::Lens() const
{
	return GloamKitLib::LensOf(Caster, Row.Spell);
}

float UGloamWickPath::Long() const
{
	return FMath::Clamp(Lens().LengthScale, 0.25f, 4.f);
}

float UGloamWickPath::Wide() const
{
	return GloamKitLib::AreaOf(Caster, Row.Spell);
}

bool UGloamWickPath::HasLens() const
{
	return Lens().Element != EGloamElement::Count;
}

FGloamHit UGloamWickPath::Blade(float Share) const
{
	return Caster->HitOf(Row.Spell, Share / FMath::Max(Row.Numbers.Damage, 0.01f));
}

FGloamHit UGloamWickPath::Due(float Share) const
{
	FGloamHit Hit = Blade(Share);
	Hit.Amount *= Gift;
	return Hit;
}

float UGloamWickPath::Strike(AGloamCreature* Victim, const FGloamHit& Hit) const
{
	return GloamKitLib::Strike(Caster, Victim, Hit);
}

bool UGloamWickPath::IsKeptDown() const
{
	return Caster->IsHeldDown(Row.Spell);
}

bool UGloamWickPath::InFlow() const
{
	const AGloamWizard* Me = Hero();
	const UGloamWickKit* Own = Kit();
	if (Me && Own && Own->IsSecond())
	{
		return Me->GetMana() >= GloamWickPathsLocal::FlowMark / 100.f * Me->GetMaxMana();        // another gauge: the same share of it
	}
	return Me && Me->GetMana() >= GloamWickPathsLocal::FlowMark;
}

bool UGloamWickPath::Lives() const
{
	const AGloamWizard* Me = Hero();
	return Me && Me->IsUp();
}

TArray<AGloamCreature*> UGloamWickPath::Within(const FVector& Middle, const FVector& Way, float Reach, float Degrees) const
{
	TArray<AGloamCreature*> Found;
	const FVector Heart = GloamKitLib::Flat(Middle);
	Caster->Gather(Heart, Reach, Found);
	Found.RemoveAll([this, &Heart, &Way, Degrees](const AGloamCreature* Each)
	{
		// To the edge of the body, and who stands on the hero's toes is always struck: as GloamKitLib::StrikeArc.
		const FVector Off = GloamKitLib::Flat(Each->GetActorLocation()) - Heart;
		const float Distance = static_cast<float>(Off.Size());
		const float Body = GloamKitLib::RadiusOf(Each);
		if (Distance > Body + 45.f)
		{
			const float Turn = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>((Off / Distance) | Way), -1.f, 1.f)));
			if (Turn - FMath::RadiansToDegrees(FMath::Atan2(Body, Distance)) > Degrees * 0.5f)
			{
				return true;
			}
		}
		return !Caster->CanSee(Heart, Each);
	});
	Found.Sort([&Heart](const AGloamCreature& A, const AGloamCreature& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Heart) < FVector::DistSquared2D(B.GetActorLocation(), Heart);
	});
	return Found;
}

AGloamCreature* UGloamWickPath::Next(const FVector& At, float Reach, TFunctionRef<bool(const AGloamCreature*)> bSkip) const
{
	TArray<AGloamCreature*> Found;
	Caster->Gather(At, Reach, Found);
	AGloamCreature* Best = nullptr;
	double Least = TNumericLimits<double>::Max();
	for (AGloamCreature* Each : Found)
	{
		const double Off = FVector::DistSquared2D(Each->GetActorLocation(), At);
		if (Off < Least && !bSkip(Each) && Caster->CanSee(At, Each))
		{
			Least = Off;
			Best = Each;
		}
	}
	return Best;
}

void UGloamWickPath::Round(const FVector& At, float Radius, const FGloamHit& Main, float Others, AGloamCreature* First) const
{
	const FVector Heart = GloamKitLib::Flat(At);
	GloamKitLib::SmashAround(Caster, Heart, Radius);
	TArray<AGloamCreature*> Found = Within(Heart, FVector::ForwardVector, Radius, 720.f);
	AGloamCreature* Best = GloamWickPathsLocal::IsUp(First) ? First : (Found.Num() > 0 ? Found[0] : nullptr);
	Found.Remove(Best);
	FGloamHit Hit = Main;
	Hit.Origin = Heart;
	if (Best)
	{
		Strike(Best, Hit);
	}
	Hit.Amount *= Others;
	for (AGloamCreature* Each : Found)
	{
		if (Lives() && GloamWickPathsLocal::IsUp(Each))
		{
			Strike(Each, Hit);
		}
	}
}

void UGloamWickPath::Chill(const FVector& At, float Reach) const
{
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(At, Reach, 0.25f, EGloamElement::Brine);
		Fx->Motes(EGloamMote::Frost, At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 18, 260.f, 1.f, 1.1f);
	}
	FGloamHit Cold;                                            // no harm, only the chill
	Cold.Element = EGloamElement::Brine;
	Cold.Origin = At;
	for (AGloamCreature* Each : Within(At, FVector::ForwardVector, Reach, 720.f))
	{
		if (GloamWickPathsLocal::IsUp(Each))
		{
			Each->TakeHit(Cold, Hero());
		}
	}
}

void UGloamWickPath::Flash(const FVector& At, float Radius, EGloamElement Element, float Strength) const
{
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		const FVector Chest = UGloamSpellCaster::Raised(At);
		Fx->Burst(Chest, FMath::Min(Radius, 260.f), Element, Strength);
		Fx->Ring(At, Radius, 0.2f, Element);
		Fx->Scar(At, FMath::Min(Radius * 0.6f, 150.f), Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Element), Chest, FVector::UpVector, FMath::RoundToInt32(18.f * Strength), 520.f, 1.f, 1.1f);
	}
}

void UGloamWickPath::ShowCut(int32 Turn, const FVector& Way, float Reach, float Degrees, EGloamElement Light, bool bCross) const
{
	const FVector Ground = Feet();
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		const FVector Air = Ground + FVector(0.0, 0.0, 68.0 + 13.0 * (Turn % 3));
		if (bCross)
		{
			Fx->Arc(Air, FRotator(0.f, 24.f, 0.f).RotateVector(Way), Reach + 24.f, Degrees, 0.17f, Light);
			Fx->Arc(Air + FVector(0.0, 0.0, 16.0), FRotator(0.f, -24.f, 0.f).RotateVector(Way), Reach + 24.f, Degrees, 0.2f, Light);
			Fx->Motes(UGloamSpellCaster::MoteOf(Light), Air + Way * Reach * 0.6f, Way, 14, 430.f, 0.5f);
		}
		else
		{
			Fx->Arc(Air, FRotator(0.f, Turn % 2 == 0 ? 10.f : -10.f, 0.f).RotateVector(Way), Reach + 14.f, Degrees, 0.11f, Light);
			Fx->Motes(UGloamSpellCaster::MoteOf(Light), Air + Way * Reach * 0.7f, Way, 3, 260.f, 0.5f, 0.6f);
		}
	}
	GloamKitLib::Say(Caster, bCross ? EGloamCue::KnifeCross : EGloamCue::KnifeCut, Ground, (0.94f + 0.06f * Turn) * FMath::FRandRange(0.96f, 1.05f));
}

EGloamElement UGloamWickPath::Shown(const FGloamHit& Hit) const
{
	return Hit.Element == EGloamElement::Force ? EGloamElement::Ember : Hit.Element;
}

int32 UGloamWickPath::NextCut() const
{
	UGloamWickKit* Own = Kit();
	const int32 Turn = Own->CutNow % GloamWickPathsLocal::ComboCuts;
	if (!Caster->IsEcho())
	{
		Own->Combo = (Turn + 1) % GloamWickPathsLocal::ComboCuts;
		Own->ComboLeft = GloamWickPathsLocal::ComboMemory;
	}
	return Turn;
}

void UGloamWickPath::CrossNext() const
{
	UGloamWickKit* Own = Kit();
	Own->Combo = GloamWickPathsLocal::ComboCuts - 1;
	Own->ComboLeft = GloamWickPathsLocal::ComboMemory;
}

void UGloamWickPath::NoLunge() const
{
	Kit()->LungeLeft = 0.f;
}

FVector UGloamWickPath::BladeWay(float Reach) const
{
	return Kit()->BladeAim(Reach);
}

bool UGloamWickPath::OldStep(const FGloamSpellNumbers& Numbers, int32 Rank) const
{
	return Kit()->Flicker(Numbers, Rank);
}

void UGloamWickPath::OldHook(const FGloamSpellNumbers& Numbers, int32 Rank) const
{
	Kit()->Hook(Numbers, Rank);
}

void UGloamWickPath::Night(const FGloamSpellNumbers& Numbers, int32 Rank) const
{
	UGloamWickKit* Own = Kit();
	Own->Gutter(Numbers, Rank);
	Own->NightRank = 0;                                        // no kill makes it longer
	Own->NightHitLeft = Own->NightLeft;                        // the sure blow goes with the dark
}

bool UGloamWickPath::NightSpent() const
{
	return Kit()->NightHits <= 0;
}

void UGloamWickPath::EndNight() const
{
	if (UGloamWickKit* Own = Kit())
	{
		Own->EndNight();
	}
}

void UGloamWickPath::Jump(const FVector& Spot, const FVector& Look) const
{
	Kit()->JumpTo(Spot, Look);
}

void UGloamWickPath::Puff(const FVector& At) const
{
	Kit()->Smoke(At);
}

void UGloamWickPath::Safe(float Seconds) const
{
	UGloamWickKit* Own = Kit();
	Own->SafeLeft = FMath::Max(Own->SafeLeft, Seconds);
}

void UGloamWickPath::Sharp(float Seconds) const
{
	Kit()->SharpLeft = Seconds;
}

void UGloamWickPath::Meant(AGloamCreature* Who) const
{
	UGloamWickKit* Own = Kit();
	Own->Fresh = Who;
	Own->FreshLeft = 1.2f;
}

void UGloamWickPath::Leap(const FVector& Way, float Length) const
{
	UGloamWickKit* Own = Kit();
	Own->SlideWay = Way;
	Own->SlideLength = Length;
	Own->SlideLeft = Own->SlideSeconds;
	if (UCharacterMovementComponent* Walk = Hero() ? Hero()->GetCharacterMovement() : nullptr)
	{
		Walk->StopMovementImmediately();
	}
}

bool UGloamWickPath::SpareStep(float Cooldown) const
{
	UGloamWickKit* Own = Kit();
	if (Own->SpareSteps <= 0 || Caster->IsEcho() || !Caster->HasPower(EGloamPower::WarmShadow))
	{
		return false;
	}
	Own->SpareSteps = 0;
	Own->SpareClock = Cooldown * GloamKitLib::SheetOf(Caster).CooldownScale / Caster->PowerShare(EGloamPower::WarmShadow);
	Caster->ClearCooldown(EGloamSpell::FlickerStep);
	return true;
}

void UGloamWickPath::FreeStep() const
{
	UGloamWickKit* Own = Kit();
	Caster->ClearCooldown(EGloamSpell::FlickerStep);
	Own->SpareSteps = 1;
	Own->SpareClock = 0.f;
}

void UGloamWickPath::Bleed(AGloamCreature* Victim) const
{
	const float PerBeat = Caster->HitOf(EGloamSpell::HeelTurn, GloamWickPathsLocal::BleedShare).Amount;
	Kit()->Bleed(Victim, PerBeat, FMath::Max(FMath::RoundToInt32(GloamWickPathsLocal::BleedBeats * Long()), 1));
}

void UGloamWickPath::NoteSwing(const FVector& From, const FVector& Way, float Reach, float Degrees) const
{
	Kit()->NoteBlow(From, Way, Reach, Degrees, Row.Spell);
}

void UGloamWickPath::Act(EGloamAct What, float Seconds, float Lands) const
{
	if (AGloamWizard* Me = Hero())
	{
		Me->Perform(What, Seconds / Kit()->Pace(), Lands);
	}
}

FVector UGloamWickPath::StickNow() const
{
	const AGloamWizard* Me = Hero();
	return Me ? Me->Intent.Move : FVector::ZeroVector;
}

bool UGloamWickPath::CutPressed()
{
	const AGloamWizard* Me = Hero();
	const bool bNow = Me && (Me->Intent.Held & (1u << FGloamIntent::BasicBit)) != 0;
	const bool bFresh = bNow && !bCutDown;
	bCutDown = bNow;
	return bFresh;
}

void UGloamWickPath::StopRush() const
{
	AGloamWizard* Me = Hero();
	if (Me && Me->IsRushing())
	{
		Me->EndRush();
	}
}

// ---------------------------------------------------------------- Crossed Wicks

bool UGloamCrossedWicks::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const int32 Turn = NextCut();
	const FGloamWickWay W = Tune();
	if (Rank < 10 || !InFlow())
	{
		Cut(Turn, Numbers.Range, Rank, W.Main, true);
		return true;
	}
	// Two at half the weight: twice as many bites.
	Cut(Turn, Numbers.Range, Rank, W.Side, true);
	const TWeakObjectPtr<UGloamCrossedWicks> Weak(this);
	const float Reach = Numbers.Range;
	const float Share = W.Side * Gift;
	Caster->Later(0.07f, [Weak, Turn, Reach, Rank, Share]()
	{
		UGloamCrossedWicks* Self = Weak.Get();
		if (Self && Self->Kit() && Self->Lives())
		{
			Self->Cut(Turn, Reach, Rank, Share, false);
		}
	});
	return true;
}

void UGloamCrossedWicks::Cut(int32 Turn, float Reach, int32 Rank, float Share, bool bLoud)
{
	using namespace GloamWickPathsLocal;
	const FGloamWickWay W = Tune();
	const bool bCross = Turn == ComboCuts - 1;
	const FVector Ground = Feet();
	const FVector Way = BladeWay(Reach);
	const float Degrees = GloamKitLib::ArcOf(Caster, Row.Spell, W.Degrees);
	FGloamHit Hit = Blade(Share * (bCross ? CrossShare : 1.f));
	Hit.PushSpeed = bCross ? 200.f : 30.f;                     // he is not to be driven out of reach
	Hit.Origin = Ground;
	const EGloamElement Light = Shown(Hit);
	if (!HasLens() && !bCross)
	{
		Hit.Element = EGloamElement::Force;
	}
	ShowCut(bLoud ? Turn : Turn + 1, Way, Reach, Degrees, Light, bCross && bLoud);
	NoteSwing(Ground, Way, Reach, Degrees);
	GloamKitLib::SmashAround(Caster, Ground + Way * Reach * 0.55f, Reach * 0.55f);
	const TArray<AGloamCreature*> Victims = Within(Ground, Way, Reach, Degrees);
	if (Victims.Num() == 0)
	{
		return;
	}

	// The bites belong to one foe. As long as he is struck, others beside him change nothing.
	if (!Deep.IsValid() || !Victims.Contains(Deep.Get()))
	{
		Deep = Victims[0];
		Bites = 0;
	}
	AGloamCreature* First = Deep.Get();
	for (AGloamCreature* Each : Victims)
	{
		if (!Lives() || !IsUp(Each))
		{
			continue;
		}
		FGloamHit One = Hit;
		if (Each == First)
		{
			One.Amount *= 1.f + W.Growth * FMath::Min(static_cast<float>(Bites), W.Most);
			++Bites;
			Kept = W.Seconds;
			if (Bites == FMath::RoundToInt32(W.Most))
			{
				Flash(Each->GetActorLocation(), 90.f, Light, 0.6f);
				GloamKitLib::Say(Caster, EGloamCue::LampLit, Each->GetActorLocation(), 1.6f);
			}
		}
		Strike(Each, One);
	}
	AGloamWizard* Me = Hero();
	if (!Lives())
	{
		return;
	}
	if (bCross && bLoud)
	{
		Me->HitStop(0.03f, IsUp(First) ? First : nullptr);
		Me->KickCamera(Way, 0.35f);
		Buzz(0.45f, 0.09f);
	}
	else
	{
		Buzz(0.18f, 0.04f);
	}
}

void UGloamCrossedWicks::Run(float DeltaTime)
{
	Kept -= DeltaTime;
	AGloamCreature* Who = Deep.Get();
	if (Kept <= 0.f || !GloamWickPathsLocal::IsUp(Who))
	{
		Deep.Reset();
		Bites = 0;
		return;
	}
	Glimmer -= DeltaTime;
	if (Glimmer <= 0.f && Bites > 2)
	{
		// He glows the more, the deeper the cuts have become.
		Glimmer = 0.2f;
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Motes(EGloamMote::Ember, UGloamSpellCaster::Raised(Who->GetActorLocation()), FVector::UpVector, 1 + FMath::Min(Bites, 12) / 3, 120.f, 1.f, 0.8f);
		}
	}
}

void UGloamCrossedWicks::Drop()
{
	Deep.Reset();
	Bites = 0;
	Kept = 0.f;
}

// ---------------------------------------------------------------- Long Wick

bool UGloamLongWick::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickPathsLocal;
	const FGloamWickWay W = Tune();
	AGloamWizard* Me = Hero();
	const int32 Cut = NextCut();
	const bool bCross = Cut == ComboCuts - 1;
	const FVector Ground = Feet();
	const float Length = Numbers.Range;
	const FVector Way = BladeWay(Length);
	const float Degrees = GloamKitLib::ArcOf(Caster, Row.Spell, W.Degrees);
	const float Tip = Length - W.Radius * Long();              // from here on it hurts most

	FGloamHit Near = Blade(W.Main * (bCross ? CrossShare : 1.f));
	FGloamHit Far = Blade(W.Side * (bCross ? CrossShare : 1.f));
	const EGloamElement Light = Shown(Near);
	for (FGloamHit* Each : { &Near, &Far })
	{
		Each->Origin = Ground;
		Each->PushSpeed = bCross ? 0.f : 40.f;
		if (!HasLens() && !bCross && !(Each == &Far && Rank >= 10 && InFlow()))
		{
			Each->Element = EGloamElement::Force;
		}
	}

	// The knives leave the hands. Run moves them.
	Turn = Cut;
	Swing = Way;
	Reach = Length;
	Half = Degrees * 0.5f;
	Time = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Arc(Ground + FVector(0.0, 0.0, 76.0), Way, Length, Degrees, bCross ? 0.2f : 0.14f, Light);
		Fx->Motes(UGloamSpellCaster::MoteOf(Light), Ground + Way * Length + FVector(0.0, 0.0, 70.0), Way, bCross ? 12 : 4, 300.f, 0.6f, 0.8f);
	}
	GloamKitLib::Say(Caster, bCross ? EGloamCue::KnifeCross : EGloamCue::KnifeThrow, Ground, (0.98f + 0.06f * Cut) * FMath::FRandRange(0.96f, 1.05f));
	NoteSwing(Ground, Way, Length, Degrees);
	GloamKitLib::SmashAlong(Caster, Ground, Ground + Way * Length, 60.f);

	const TArray<AGloamCreature*> Victims = Within(Ground, Way, Length, Degrees);
	bool bTip = false;
	for (AGloamCreature* Each : Victims)
	{
		if (!Lives() || !IsUp(Each))
		{
			continue;
		}
		const bool bFar = Between(Each->GetActorLocation(), Ground) - GloamKitLib::RadiusOf(Each) >= Tip;
		FGloamHit One = bFar ? Far : Near;
		if (bCross && IsSmall(Each))
		{
			One.PushSpeed = -W.Third / PushFade;               // to the hero, and back to where the tip can reach him again
		}
		bTip |= bFar;
		Strike(Each, One);
	}
	if (Victims.Num() > 0 && Lives())
	{
		if (bCross || bTip)
		{
			Me->HitStop(bCross ? 0.03f : 0.02f, IsUp(Victims[0]) ? Victims[0] : nullptr);
		}
		if (bCross)
		{
			Me->KickCamera(-Way, 0.3f);
		}
		Buzz(bCross ? 0.45f : (bTip ? 0.28f : 0.14f), bCross ? 0.09f : 0.04f);
	}
	return true;
}

void UGloamLongWick::Run(float DeltaTime)
{
	constexpr int32 Links = 10;
	NoLunge();                                                 // the point of it is to keep away
	AGloamWizard* Me = Hero();
	AGloamWickProp* Iron = Knives.Get();
	if (Time >= 1.f)
	{
		if (Iron)
		{
			Iron->Destroy();
			Knives.Reset();
		}
		return;
	}
	if (!Iron)
	{
		Iron = AGloamWickProp::Make(Caster, Me->HandAt(true));
		if (!Iron)
		{
			Time = 1.f;
			return;
		}
		Iron->Add(TEXT("SM_FxKnife"), FLinearColor::White, -1.f, FVector(1.5));
		Iron->Add(TEXT("SM_FxKnife"), FLinearColor::White, -1.f, FVector(1.5));
		Iron->AddCord(Links * 2);
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Trail(EGloamMote::Ember, Iron->Part(0), 60.f, 0.8f);
			Fx->Trail(EGloamMote::Ember, Iron->Part(1), 60.f, 0.8f);
		}
		Knives = Iron;
	}
	Time = FMath::Min(Time + DeltaTime / 0.24f, 1.f);
	const float Out = FMath::Sin(FMath::Min(Time * 1.15f, 1.f) * UE_PI);
	const bool bCross = Turn == GloamWickPathsLocal::ComboCuts - 1;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		// One knife a cut, by turns; at the fourth both, from the outside in.
		const bool bFlies = bCross || Turn % 2 == Index;
		const float Side = Index == 0 ? 1.f : -1.f;
		const FVector Hand = Me->HandAt(Index == 0);
		const FVector Way = FRotator(0.f, Half * Side * (1.f - 2.f * Time), 0.f).RotateVector(Swing);
		const FVector Point = bFlies ? FMath::Lerp(Hand, Feet() + Way * Reach + FVector(0.0, 0.0, 72.0), static_cast<double>(Out)) : Hand;
		Iron->Show(Index, bFlies);
		Iron->Put(Index, Point, (Point - Hand).GetSafeNormal(UE_SMALL_NUMBER, Swing).ToOrientationQuat());
		for (int32 Link = 0; Link < Links; ++Link)
		{
			Iron->Show(2 + Index * Links + Link, bFlies);
		}
		Iron->LayCord(2 + Index * Links, Links, Hand, Point, 14.f);
	}
}

void UGloamLongWick::Drop()
{
	if (AGloamWickProp* Iron = Knives.Get())
	{
		Iron->Destroy();
	}
	Knives.Reset();
	Time = 1.f;
}

// ---------------------------------------------------------------- The Way Back

bool UGloamTheWayBack::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	if (bOpen && !Caster->IsEcho())
	{
		bSoon = true;                                          // only the console comes here
		return true;
	}
	const FVector Old = Feet();
	if (!OldStep(Numbers, Rank))
	{
		return false;
	}
	if (!Lives() || Caster->IsEcho() || GloamWickPathsLocal::Between(Old, Feet()) < 60.f)
	{
		return true;
	}
	Drop();
	Spot = Old;
	bOpen = true;
	bKept = IsKeptDown();
	Ends = Tune().Seconds * Long();
	if (AGloamWickProp* Lamp = AGloamWickProp::Make(Caster, Spot + FVector(0.0, 0.0, 55.0)))
	{
		Lamp->Add(TEXT("SM_FxLamp"), GloamElementColour(EGloamElement::Ember), 3.f, FVector(0.8));
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Trail(EGloamMote::Ember, Lamp->Part(0), 24.f, 0.9f);
		}
		Light = Lamp;
	}
	return true;
}

bool UGloamTheWayBack::Press()
{
	bSoon |= bOpen;
	return bOpen;
}

void UGloamTheWayBack::Run(float DeltaTime)
{
	if (!bOpen)
	{
		return;
	}
	Age += DeltaTime;
	bKept &= IsKeptDown();
	const float Rest = FMath::Clamp(1.f - Age / Ends, 0.f, 1.f);
	Pulse -= DeltaTime;
	if (Pulse <= 0.f)
	{
		Pulse = FMath::Lerp(0.14f, 0.45f, Rest);               // it flickers before it goes out
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Ring(Spot, 60.f, 0.4f, EGloamElement::Ember);
		}
	}
	if (AGloamWickProp* Lamp = Light.Get())
	{
		Lamp->Put(0, Spot + FVector(0.0, 0.0, 55.0 + 9.0 * FMath::Sin(Age * 6.f)), GloamWickPathsLocal::Spin(Age * 160.f));
	}
	if (((bSoon && Age >= GloamWickPathsLocal::TooEarly) || (bKept && Age >= 0.5f)) && !Hero()->IsRushing())
	{
		Return();
	}
	else if (Age >= Ends)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Motes(EGloamMote::Smoke, UGloamSpellCaster::Raised(Spot), FVector::UpVector, 8, 100.f, 1.f, 0.9f);
		}
		Drop();
	}
}

void UGloamTheWayBack::Return()
{
	using namespace GloamWickPathsLocal;
	const FGloamWickWay W = Tune();
	const FVector From = Feet();
	const FVector Home = GloamKitLib::Footing(Caster, Spot, Spot);
	Drop();                                                    // the window is over, whatever happens below
	const FVector Way = WayTo(From, Home, Hero()->GetAim());
	const TArray<AGloamCreature*> OnTheWay = GloamKitLib::FoesOnLine(Caster, From, Home, W.Radius);
	FGloamHit Hit = Due(W.Side);
	Hit.Origin = From;
	Hit.PushSpeed = 60.f;
	const EGloamElement Glow = Shown(Hit);

	NoteSwing(From, Way, Between(From, Home), 20.f);
	GloamKitLib::SmashAlong(Caster, From, Home, W.Radius);
	Puff(From);
	Jump(Home, -Way);
	Safe(0.16f);
	Puff(Home);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Beam(UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(Home), 30.f, 0.22f, Glow);
	}
	GloamKitLib::Say(Caster, EGloamCue::Flicker, Home, 1.22f);
	Buzz(0.3f, 0.07f);

	bool bFelled = false;
	AGloamCreature* First = nullptr;
	for (AGloamCreature* Each : OnTheWay)
	{
		if (!Lives() || !IsUp(Each))
		{
			continue;
		}
		Strike(Each, Hit);
		First = First ? First : Each;
		bFelled |= !IsUp(Each);
		Hit.Amount *= W.Growth;
	}
	if (!First || !Lives())
	{
		return;
	}
	Hero()->HitStop(0.03f, IsUp(First) ? First : nullptr);
	Hero()->KickCamera(Way, 0.3f);
	if (bFelled)
	{
		FreeStep();
	}
}

void UGloamTheWayBack::Drop()
{
	if (AGloamWickProp* Lamp = Light.Get())
	{
		Lamp->Destroy();
	}
	Light.Reset();
	bOpen = false;
	bSoon = false;
	bKept = false;
	Age = 0.f;
	Pulse = 0.f;
}

// ---------------------------------------------------------------- Changed Places

bool UGloamChangedPlaces::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickPathsLocal;
	AGloamWizard* Me = Hero();
	AGloamCreature* Prey = GloamKitLib::Quarry(Caster, Numbers.Range, 55.f);
	if (!Prey)
	{
		return OldStep(Numbers, Rank);                         // a way out, as before
	}
	const FGloamWickWay W = Tune();
	const FVector Mine = Feet();
	const FVector His = GloamKitLib::FeetOf(Prey);
	const FVector Way = WayTo(Mine, His, Me->GetAim());
	const bool bSmall = IsSmall(Prey);
	FGloamHit Hit = Blade(bSmall ? W.Main : W.Side);
	Hit.bStagger = true;

	FVector Spot = GloamKitLib::Footing(Caster, His, His);
	if (!bSmall && !GloamKitLib::PlaceBeside(Caster, Prey, Way, Spot))
	{
		Spot = GloamKitLib::Footing(Caster, Mine, His - Way * (GloamKitLib::RadiusOf(Prey) + 48.f));
	}
	const FVector Look = bSmall ? -Way : WayTo(Spot, His, Way);
	UGloamFx* Fx = UGloamFx::Get(Caster);
	Puff(Mine);
	if (Fx)
	{
		Fx->Beam(UGloamSpellCaster::Raised(Mine), UGloamSpellCaster::Raised(Spot), 16.f, 0.16f, Shown(Hit));
	}
	Jump(Spot, Look);
	Safe(0.14f);
	if (bSmall)
	{
		Prey->SetActorLocation(FVector(Mine.X, Mine.Y, Prey->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	}
	Puff(Spot);
	GloamKitLib::Say(Caster, EGloamCue::Flicker, Spot, FMath::FRandRange(0.82f, 0.9f));
	Buzz(0.3f, 0.07f);
	SpareStep(Numbers.Cooldown);

	NoteSwing(Spot, Look, 130.f, 90.f);
	Hit.Origin = Spot;
	if (bSmall)
	{
		Swapped = this;
		FDazed& New = Dazed.AddDefaulted_GetRef();
		New.Who = Prey;
		New.Left = W.Seconds;
		if (Fx)
		{
			Fx->Ring(Mine, 110.f, 0.3f, EGloamElement::Volt);
			Fx->Arc(Mine + FVector(0.0, 0.0, 84.0), Way, 120.f, 200.f, 0.16f, Shown(Hit));
		}
		if (Rank >= 10)
		{
			// The double stands beside the dazed one: whoever strikes at it strikes him.
			FGloamDoublePlan Plan;
			Plan.Seconds = W.Rest;
			Plan.bLures = true;
			AGloamDouble::Leave(Caster, GloamKitLib::Footing(Caster, Mine, Mine + FVector(-Way.Y, Way.X, 0.0) * 60.0), Way, Plan);
		}
	}
	else
	{
		Meant(Prey);
		if (Fx)
		{
			Fx->Arc(Spot + FVector(0.0, 0.0, 88.0), Look, 140.f, 90.f, 0.16f, Shown(Hit));
		}
	}
	Strike(Prey, Hit);
	if (!Lives())
	{
		return true;
	}
	const bool bFelled = !IsUp(Prey);
	Me->HitStop(0.03f, bFelled ? nullptr : Prey);
	Me->KickCamera(Look, 0.3f);
	if (bFelled)
	{
		FreeStep();
	}
	return true;
}

void UGloamChangedPlaces::FoeFell(AGloamCreature* Who)
{
	// Only while it is dazed.
	if (Dazed.RemoveAll([Who](const FDazed& Each) { return Each.Who.Get() == Who; }) > 0)
	{
		FreeStep();
	}
}

void UGloamChangedPlaces::FoeStruck(const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit, const AActor* Causer)
{
	for (const FDazed& Each : Dazed)
	{
		AGloamCreature* Who = Each.Who.Get();
		if (!GloamWickPathsLocal::IsUp(Who) || Who == Causer || Hit.Amount <= 0.f)
		{
			continue;
		}
		const FVector Spot = GloamKitLib::FeetOf(Who);
		const FVector Near = FMath::ClosestPointOnSegment(Spot, GloamKitLib::Flat(From), GloamKitLib::Flat(To));
		if (GloamWickPathsLocal::Between(Spot, Near) <= HalfWidth + GloamKitLib::RadiusOf(Who))
		{
			FFriendly& Blow = Blows.AddDefaulted_GetRef();
			Blow.Who = Who;
			Blow.From = Near;
			Blow.Amount = Hit.Amount * Tune().Growth;
			Blow.Element = Hit.Element;
		}
	}
}

void UGloamChangedPlaces::Run(float DeltaTime)
{
	const TArray<FFriendly> Now = MoveTemp(Blows);
	Blows.Reset();
	for (const FFriendly& Each : Now)
	{
		AGloamCreature* Who = Each.Who.Get();
		if (!GloamWickPathsLocal::IsUp(Who))
		{
			continue;
		}
		FGloamHit Hit;
		Hit.Amount = Each.Amount;
		Hit.Element = Each.Element;
		Hit.Origin = Each.From;
		GloamKitLib::Say(Caster, EGloamCue::CombatHeavy, Who->GetActorLocation(), 1.1f);
		Who->TakeHit(Hit, Hero());
	}
	for (int32 Index = Dazed.Num() - 1; Index >= 0; --Index)
	{
		if (!Dazed.IsValidIndex(Index))
		{
			continue;
		}
		FDazed& Each = Dazed[Index];
		AGloamCreature* Who = Each.Who.Get();
		Each.Left -= DeltaTime;
		if (!GloamWickPathsLocal::IsUp(Who) || Each.Left <= 0.f)
		{
			Dazed.RemoveAt(Index);
			continue;
		}
		Each.Beat -= DeltaTime;
		if (Each.Beat <= 0.f)
		{
			Each.Beat = 0.25f;
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Motes(EGloamMote::Star, Who->GetActorLocation() + FVector(0.0, 0.0, Who->GetSimpleCollisionHalfHeight() + 20.0), FVector::UpVector, 3, 90.f, 1.f, 0.8f);
			}
			if (Each.Left > 0.5f)
			{
				FGloamHit Daze;                                // a stagger is 0.7 s long, so it is begun again in time
				Daze.bStatus = false;
				Daze.bStagger = true;
				Daze.Origin = Who->GetActorLocation();
				Who->TakeHit(Daze, Hero());
			}
		}
	}
}

void UGloamChangedPlaces::Drop()
{
	Dazed.Reset();
	Blows.Reset();
}

// ---------------------------------------------------------------- Kicked Lamp

bool UGloamKickedLamp::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickPathsLocal;
	if (Caster->IsEcho())
	{
		for (FGloamKickLamp& Each : Lamps)
		{
			Each.bTwice = true;
		}
		return true;
	}
	const FGloamWickWay W = Tune();
	const FVector Ground = Feet();
	const int32 Count = FMath::Max(Numbers.Count, 1);
	const FVector Middle = GloamKitLib::Flat(Caster->PickGround(Numbers.Range, 0.25f));
	const FVector Way = WayTo(Ground, Middle, Hero()->GetAim());
	const FVector Side(-Way.Y, Way.X, 0.0);
	const EGloamElement Glow = Blade(1.f).Element;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (Lamps.Num() >= 6)
		{
			if (AGloamWickProp* Oldest = Lamps[0].Body.Get())
			{
				Oldest->Destroy();
			}
			Lamps.RemoveAt(0);
		}
		FGloamKickLamp& New = Lamps.AddDefaulted_GetRef();
		New.From = Ground;
		New.At = Ground;
		New.To = GloamKitLib::Footing(Caster, Middle, Middle + Side * ((Index - (Count - 1) * 0.5f) * 130.f));
		New.Left = W.Seconds * Long();
		New.Turn = 360.f * Index / Count;
		if (AGloamWickProp* Lamp = AGloamWickProp::Make(Caster, Ground + FVector(0.0, 0.0, 90.0)))
		{
			Lamp->Add(TEXT("SM_FxLamp"), GloamElementColour(Glow), -1.f, FVector(1.2));
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Trail(UGloamSpellCaster::MoteOf(Glow), Lamp->Part(0), 40.f, 0.9f, GloamElementColour(Glow));
			}
			New.Body = Lamp;
		}
	}
	GloamKitLib::Say(Caster, EGloamCue::KnifeThrow, Ground, 0.8f);
	Buzz(0.2f, 0.06f);
	return true;
}

void UGloamKickedLamp::Swung(const FVector& From, const FVector& Way, float Reach, float Degrees, EGloamSpell Which)
{
	const FGloamWickWay W = Tune();
	for (FGloamKickLamp& Each : Lamps)
	{
		if (Each.Stage != FGloamKickLamp::EStage::Lies || Each.Rest > 0.f)
		{
			continue;
		}
		const FVector Off = Each.At - GloamKitLib::Flat(From);
		const float Distance = static_cast<float>(Off.Size2D());
		const float Ahead = static_cast<float>(Off | Way);
		const float Beside = FMath::Abs(static_cast<float>(FVector::CrossProduct(Way, Off).Z));
		const float Turn = Distance > 1.f ? FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Ahead / Distance, -1.f, 1.f))) : 0.f;
		if (Distance > 60.f && (Distance > Reach + 40.f || (Turn > Degrees * 0.5f + 8.f && (Ahead < 0.f || Beside > 55.f))))
		{
			continue;
		}
		Each.Stage = FGloamKickLamp::EStage::Flies;
		Each.Time = 0.f;
		++Each.Kicks;
		Each.From = Each.At;
		Each.To = GloamKitLib::StopAtWall(Caster, Each.At, Each.At + Way * W.Reach * Long());
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Sparks(Each.At + FVector(0.0, 0.0, 50.0), Way, 8, EGloamElement::Ember);
		}
		GloamKitLib::Say(Caster, EGloamCue::LampSpin, Each.At, 1.35f);
		Buzz(0.35f, 0.06f);
	}
}

void UGloamKickedLamp::Burst(const FVector& At, float Share)
{
	if (!Lives() || !Kit())
	{
		return;
	}
	const float Radius = NumbersNow().Radius;
	FGloamHit Hit = Due(Tune().Main * Share * Caster->PowerSkill(EGloamPower::TwinWicks));
	Hit.PushSpeed = 160.f;
	Flash(At, Radius, Hit.Element, 0.8f + 0.5f * Share);
	GloamKitLib::Say(Caster, EGloamCue::MarkBurst, At, FMath::FRandRange(1.2f, 1.35f));
	GloamKitLib::StrikeRound(Caster, At, Radius, Hit);
	if (Lives())
	{
		Hero()->Shake(0.18f);
		Buzz(0.4f, 0.09f);
	}
}

void UGloamKickedLamp::Run(float DeltaTime)
{
	using namespace GloamWickPathsLocal;
	using EStage = FGloamKickLamp::EStage;
	const FGloamWickWay W = Tune();
	const FVector Ground = Feet();
	const bool bFollows = Caster->HasPower(EGloamPower::TwinWicks);
	UGloamFx* Fx = UGloamFx::Get(Caster);
	for (int32 Index = Lamps.Num() - 1; Index >= 0; --Index)
	{
		if (!Lamps.IsValidIndex(Index))
		{
			continue;                                          // a burst below ended the fight
		}
		FGloamKickLamp& Each = Lamps[Index];
		Each.Time += DeltaTime;
		Each.Rest -= DeltaTime;
		Each.Left -= DeltaTime;
		float Height = 45.f;
		bool bBursts = false;
		bool bGone = false;
		switch (Each.Stage)
		{
		case EStage::Thrown:
		{
			const float Flight = FMath::Clamp(Between(Each.From, Each.To) / 2100.f, 0.10f, 0.40f);
			const float Share = FMath::Min(Each.Time / Flight, 1.f);
			Each.At = FMath::Lerp(Each.From, Each.To, static_cast<double>(Share));
			Height += FMath::Sin(Share * UE_PI) * 90.f;
			if (Share >= 1.f)
			{
				Each.Stage = EStage::Lies;
				if (Fx)
				{
					Fx->Ring(Each.At, 90.f, 0.25f, EGloamElement::Ember);
				}
			}
			break;
		}
		case EStage::Lies:
			if (bFollows)
			{
				// Twin Wicks: it rolls along at the hero's side.
				const FVector Want = GloamKitLib::Footing(Caster, Ground, Ground + FRotator(0.f, Each.Turn, 0.f).RotateVector(Hero()->GetAim()) * 95.0);
				Each.At = FMath::VInterpConstantTo(Each.At, Want, DeltaTime, 900.f);
			}
			Each.Pulse -= DeltaTime;
			if (Each.Pulse <= 0.f)
			{
				Each.Pulse = Each.Left < 1.2f ? 0.18f : 0.5f;
				if (Fx)
				{
					Fx->Ring(Each.At, 70.f, 0.4f, EGloamElement::Ember);
				}
			}
			bGone = Each.Left <= 0.f;
			break;
		case EStage::Flies:
		{
			const FVector Old = Each.At;
			const FVector Gap = Each.To - Old;
			const float Stride = W.Speed * DeltaTime;
			const bool bThere = Gap.Size2D() <= Stride;
			Each.At = bThere ? Each.To : Old + Gap.GetSafeNormal2D() * Stride;
			const TArray<AGloamCreature*> Met = GloamKitLib::FoesOnLine(Caster, Old, Each.At, 45.f);
			if (Met.Num() > 0)
			{
				Each.At = GloamKitLib::FeetOf(Met[0]);
			}
			bBursts = bThere || Met.Num() > 0;
			break;
		}
		case EStage::Home:
		{
			const FVector Gap = Ground - Each.At;
			const float Stride = W.Speed * DeltaTime;
			Height += 40.f;
			if (Gap.Size2D() <= Stride + 60.f)
			{
				Each.Stage = EStage::Lies;
				Each.bCameBack = true;
				Each.Rest = 0.15f;
				Each.Left = 2.5f;
				GloamKitLib::Say(Caster, EGloamCue::LampLit, Each.At, 1.3f);
			}
			else
			{
				Each.At += Gap.GetSafeNormal2D() * Stride;
			}
			break;
		}
		}

		AGloamWickProp* Body = Each.Body.Get();
		if (Body)
		{
			const bool bMoves = Each.Stage == EStage::Flies || Each.Stage == EStage::Home;
			Body->Put(0, Each.At + FVector(0.0, 0.0, Height), Spin(Each.Time * (bMoves ? 1500.f : 60.f), bMoves ? 40.f : 0.f));
		}
		if (!bBursts && !bGone)
		{
			continue;
		}

		// First the lamp itself is set right, then it bursts: after that Each may be gone.
		const FVector At = Each.At;
		const float Share = Each.bCameBack ? W.Side : 1.f;
		const bool bTwice = bBursts && Each.bTwice;
		Each.bTwice = false;
		if (bGone || Each.bCameBack)
		{
			if (Body)
			{
				Body->Destroy();
			}
			Lamps.RemoveAt(Index);
			if (bGone)
			{
				if (Fx)
				{
					Fx->Motes(EGloamMote::Smoke, At + FVector(0.0, 0.0, 50.0), FVector::UpVector, 8, 110.f, 1.f, 0.9f);
				}
				continue;
			}
		}
		else
		{
			Each.Stage = Each.Kicks >= W.Count ? EStage::Home : EStage::Lies;
			Each.Rest = 0.25f;
			Each.Left = FMath::Max(Each.Left, 1.5f);
			Each.Time = 0.f;
		}
		if (bTwice)
		{
			const TWeakObjectPtr<UGloamKickedLamp> Weak(this);
			Caster->Later(0.18f, [Weak, At, Share]()
			{
				if (UGloamKickedLamp* Self = Weak.Get())
				{
					Self->Burst(At, Share);
				}
			});
		}
		Burst(At, Share);
		if (!Lives())
		{
			return;
		}
	}
}

void UGloamKickedLamp::Drop()
{
	for (const FGloamKickLamp& Each : Lamps)
	{
		if (AGloamWickProp* Body = Each.Body.Get())
		{
			Body->Destroy();
		}
	}
	Lamps.Reset();
}

// ---------------------------------------------------------------- Hung Lamp

bool UGloamHungLampPath::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickPathsLocal;
	if (Caster->IsEcho())
	{
		for (FGloamHungLamp& Each : Lamps)
		{
			Each.bTwice = true;
		}
		return true;
	}
	const FGloamWickWay W = Tune();
	const FVector Ground = Feet();
	const int32 Count = FMath::Max(Numbers.Count, 1);
	const FVector Middle = GloamKitLib::Flat(Caster->PickGround(Numbers.Range, 0.25f));
	const FVector Way = WayTo(Ground, Middle, Hero()->GetAim());
	const FVector Side(-Way.Y, Way.X, 0.0);
	const EGloamElement Glow = Blade(1.f).Element;
	UGloamFx* Fx = UGloamFx::Get(Caster);
	for (int32 Index = 0; Index < Count && Lamps.Num() < 6; ++Index)
	{
		FGloamHungLamp& New = Lamps.AddDefaulted_GetRef();
		New.From = Ground;
		// The circles lie half over each other: in the middle both lamps answer.
		New.At = GloamKitLib::Footing(Caster, Middle, Middle + Side * ((Index - (Count - 1) * 0.5f) * Numbers.Radius));
		New.Ends = W.Seconds * Long();
		New.Turn = 360.f * Index / Count;
		if (AGloamWickProp* Lamp = AGloamWickProp::Make(Caster, Ground + FVector(0.0, 0.0, 90.0)))
		{
			Lamp->Add(TEXT("SM_FxLamp"), GloamElementColour(Glow), 3.f, FVector(1.6));
			if (Fx)
			{
				Fx->Trail(UGloamSpellCaster::MoteOf(Glow), Lamp->Part(0), 30.f, 1.f, GloamElementColour(Glow));
			}
			New.Body = Lamp;
		}
		if (Fx)
		{
			New.Pool = Fx->Pool(New.At, Numbers.Radius, New.Ends, Glow);
			Fx->Ring(New.At, Numbers.Radius, 0.3f, Glow);
		}
	}
	GloamKitLib::Say(Caster, EGloamCue::KnifeThrow, Ground, 0.7f);
	Buzz(0.2f, 0.06f);
	return true;
}

void UGloamHungLampPath::Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit, float Dealt)
{
	if (Dealt <= 0.f || !Hit.bStatus || Which == EGloamSpell::LampToss || Which == EGloamSpell::GutterOut)
	{
		return;                                                // its own tongues, and the cuts of a shadow
	}
	const float Radius = NumbersNow().Radius;
	const float Every = Tune().Every;
	for (FGloamHungLamp& Each : Lamps)
	{
		if (Each.Rest > 0.f || Each.Age < 0.2f || GloamWickPathsLocal::Between(Feet(), Each.At) > Radius)
		{
			continue;
		}
		Each.Rest = Every;
		Each.Flare = 1.f;
		FTongue& One = Tongues.AddDefaulted_GetRef();
		One.From = Each.At;
		One.Not = Victim;
		One.Wait = 0.05f;
		if (Each.bTwice)
		{
			FTongue Again = One;
			Again.Wait = 0.16f;
			Again.Share = 0.5f;
			Tongues.Add(Again);
		}
	}
}

void UGloamHungLampPath::Lick(const FTongue& Flame)
{
	using namespace GloamWickPathsLocal;
	const FGloamWickWay W = Tune();
	AGloamCreature* First = Flame.Not.Get();
	AGloamCreature* Goal = Next(Flame.From, W.Reach * Long(), [First](const AGloamCreature* Each) { return Each == First; });
	float Share = W.Main * Flame.Share * Caster->PowerSkill(EGloamPower::TwinWicks);
	if (!Goal)
	{
		if (!IsUp(First))
		{
			return;
		}
		Goal = First;                                          // alone with one foe: it licks at him, but weaker
		Share *= W.Side;
	}
	FGloamHit Hit = Due(Share);
	Hit.Origin = Flame.From;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Beam(Flame.From + FVector(0.0, 0.0, 190.0), UGloamSpellCaster::Raised(Goal->GetActorLocation()), 12.f, 0.14f, Hit.Element);
	}
	GloamKitLib::Say(Caster, EGloamCue::LampSpin, Goal->GetActorLocation(), FMath::FRandRange(1.4f, 1.6f));
	Strike(Goal, Hit);
}

void UGloamHungLampPath::Run(float DeltaTime)
{
	using namespace GloamWickPathsLocal;
	const FGloamWickWay W = Tune();
	const FVector Ground = Feet();
	const float Radius = NumbersNow().Radius;
	const bool bFollows = Caster->HasPower(EGloamPower::TwinWicks);
	UGloamFx* Fx = UGloamFx::Get(Caster);

	TArray<FTongue> Ready;
	for (int32 Index = Tongues.Num() - 1; Index >= 0; --Index)
	{
		Tongues[Index].Wait -= DeltaTime;
		if (Tongues[Index].Wait <= 0.f)
		{
			Ready.Add(Tongues[Index]);
			Tongues.RemoveAt(Index);
		}
	}
	for (const FTongue& Each : Ready)
	{
		if (!Lives())
		{
			return;
		}
		Lick(Each);
	}

	for (int32 Index = Lamps.Num() - 1; Index >= 0; --Index)
	{
		if (!Lamps.IsValidIndex(Index) || !Lives())
		{
			continue;
		}
		FGloamHungLamp& Each = Lamps[Index];
		Each.Age += DeltaTime;
		Each.Rest -= DeltaTime;
		Each.Flare = FMath::Max(Each.Flare - DeltaTime * 4.f, 0.f);
		if (bFollows)
		{
			Each.At = Ground + FRotator(0.f, Each.Turn + Each.Age * 40.f, 0.f).Vector() * 60.0;
			if (Fx)
			{
				Fx->MovePool(Each.Pool, Each.At);
			}
		}
		const bool bNow = Between(Ground, Each.At) <= Radius;
		if (bNow && !Each.bUnder && Fx)
		{
			Fx->Ring(Each.At, Radius, 0.35f, EGloamElement::Ember);     // now it answers
		}
		Each.bUnder = bNow;
		AGloamWickProp* Body = Each.Body.Get();
		if (Body)
		{
			const float Share = FMath::Min(Each.Age / 0.22f, 1.f);
			const FVector Hangs = Each.At + FVector(0.0, 0.0, 190.0 + 8.0 * FMath::Sin(Each.Age * 3.f));
			Body->Put(0, FMath::Lerp(Each.From + FVector(0.0, 0.0, 90.0), Hangs, static_cast<double>(Share)), Spin(Each.Age * 50.f));
			if (USceneComponent* Joint = Body->Part(0))
			{
				Joint->SetRelativeScale3D(FVector(1.6 + 0.5 * Each.Flare));
			}
		}
		if (Each.Age < Each.Ends)
		{
			continue;
		}
		const FVector At = Each.At;
		if (Fx)
		{
			Fx->EndPool(Each.Pool);
		}
		if (Body)
		{
			Body->Destroy();
		}
		Lamps.RemoveAt(Index);
		FGloamHit Hit = Due(W.Third);
		Hit.PushSpeed = 220.f;
		Flash(At, W.Rest * Wide(), Hit.Element, 1.3f);
		GloamKitLib::Say(Caster, EGloamCue::MarkBurst, At, 1.05f);
		GloamKitLib::StrikeRound(Caster, At, W.Rest * Wide(), Hit);
	}
}

void UGloamHungLampPath::Drop()
{
	UGloamFx* Fx = Caster ? UGloamFx::Get(Caster) : nullptr;
	for (const FGloamHungLamp& Each : Lamps)
	{
		if (AGloamWickProp* Body = Each.Body.Get())
		{
			Body->Destroy();
		}
		if (Fx)
		{
			Fx->EndPool(Each.Pool);
		}
	}
	Lamps.Reset();
	Tongues.Reset();
}

// ---------------------------------------------------------------- Knives Home

bool UGloamKnivesHome::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickPathsLocal;
	const bool bEcho = Caster->IsEcho();
	if (Knives.Num() > 0 && !bEcho)
	{
		bSoon = true;                                          // only the console comes here
		return true;
	}
	const FGloamWickWay W = Tune();
	const FVector Ground = Feet();
	const FVector Way = GloamKitLib::ShotAim(Caster, KnifeSpeed);
	const int32 Count = FMath::Max(Numbers.Count, 1) + Caster->PowerCount(EGloamPower::FourthKnife, FourthKnives);
	const float Fan = GloamKitLib::ArcOf(Caster, Row.Spell, KnifeDegrees);
	AGloamWickProp* Iron = Body.Get();
	if (!Iron)
	{
		Iron = AGloamWickProp::Make(Caster, Ground + FVector(0.0, 0.0, 80.0));
		Body = Iron;
	}
	if (!Iron)
	{
		return false;
	}
	if (!bEcho)
	{
		Age = 0.f;
		Ends = W.Seconds * Long();
		bSoon = false;
		bCalled = false;
		bKept = IsKeptDown();
	}
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const FLinearColor Glow = GloamElementColour(Shown(Blade(1.f)));
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Part = Count > 1 ? static_cast<float>(Index) / static_cast<float>(Count - 1) - 0.5f : 0.f;
		FKnife& New = Knives.AddDefaulted_GetRef();
		New.Way = FRotator(0.f, Part * Fan, 0.f).RotateVector(Way);
		New.At = Ground;
		New.Room = Between(Ground, GloamKitLib::StopAtWall(Caster, Ground, Ground + New.Way * Numbers.Range));
		New.Part = Iron->Add(TEXT("SM_FxKnife"), FLinearColor::White, -1.f, FVector(1.3));
		if (Fx)
		{
			Fx->Trail(EGloamMote::Ember, Iron->Part(New.Part), 14.f, 0.7f, Glow);
		}
	}
	Leap(-Way, LeapLength * Long());
	NoteSwing(Ground, Way, Numbers.Range, Fan);
	if (Fx)
	{
		Fx->Arc(Ground + FVector(0.0, 0.0, 90.0), Way, 150.f, Fan + 25.f, 0.14f, Shown(Blade(1.f)));
		Fx->Motes(EGloamMote::Dust, Ground, Way, 12, 300.f, 0.7f, 1.4f);
	}
	GloamKitLib::Say(Caster, EGloamCue::KnifeThrow, Ground, FMath::FRandRange(0.95f, 1.06f));
	Hero()->KickCamera(Way, 0.25f);
	Buzz(0.3f, 0.08f);
	return true;
}

bool UGloamKnivesHome::Press()
{
	bSoon |= Knives.Num() > 0;
	return Knives.Num() > 0;
}

void UGloamKnivesHome::Call()
{
	bCalled = true;
	for (FKnife& Each : Knives)
	{
		Each.Stage = EStage::Home;
		Each.Hurt.Reset();
	}
	if (RankNow() >= 10)
	{
		Sharp(1.f);
	}
	const FVector Ground = Feet();
	Hero()->GlowHand(EGloamElement::Ember, 0.8f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Ground, 110.f, 0.22f, EGloamElement::Ember);
	}
	GloamKitLib::Say(Caster, EGloamCue::HookThrow, Ground, 1.4f);
	Buzz(0.35f, 0.07f);
}

void UGloamKnivesHome::Run(float DeltaTime)
{
	using namespace GloamWickPathsLocal;
	AGloamWickProp* Iron = Body.Get();
	if (Knives.Num() == 0 || !Iron)
	{
		if (Iron || Knives.Num() > 0)
		{
			Drop();
		}
		return;
	}
	Age += DeltaTime;
	bKept &= IsKeptDown();
	const FGloamWickWay W = Tune();
	const bool bOut = Knives.ContainsByPredicate([](const FKnife& Each) { return Each.Stage == EStage::Out; });
	if (!bCalled && ((bSoon && (!bOut || Age >= 0.4f)) || (bKept && !bOut && Age >= 0.75f) || Age >= Ends))
	{
		Call();                                                // at the end they come by themselves
	}
	Pulse -= DeltaTime;
	const bool bGlints = Pulse <= 0.f;
	if (bGlints)
	{
		Pulse = Age > Ends - 1.f ? 0.15f : 0.45f;
	}
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const FVector Ground = Feet();
	for (int32 Index = Knives.Num() - 1; Index >= 0; --Index)
	{
		if (!Knives.IsValidIndex(Index) || !Lives())
		{
			continue;
		}
		FKnife& Each = Knives[Index];
		const FVector Old = Each.At;
		if (Each.Stage == EStage::Out)
		{
			const float Stride = FMath::Min(KnifeSpeed * DeltaTime, Each.Room);
			Each.At += Each.Way * Stride;
			Each.Room -= Stride;
			const TArray<AGloamCreature*> Met = GloamKitLib::FoesOnLine(Caster, Old, Each.At, 18.f);
			AGloamCreature* Victim = Met.Num() > 0 ? Met[0] : nullptr;
			if (Victim || Each.Room <= 1.f)
			{
				Each.Stage = EStage::Stuck;
				// Behind whom it struck, so that the way home goes through him.
				Each.At = Victim ? GloamKitLib::Footing(Caster, Old, GloamKitLib::FeetOf(Victim) + Each.Way * (GloamKitLib::RadiusOf(Victim) + 30.f)) : Each.At;
				Iron->Put(Each.Part, Each.At + FVector(0.0, 0.0, 22.0), FRotator(-65.0, Each.Way.Rotation().Yaw, 0.0).Quaternion());
				if (Fx)
				{
					Fx->Motes(EGloamMote::Spark, Each.At + FVector(0.0, 0.0, 15.0), FVector::UpVector, 3, 160.f, 0.8f, 0.6f);
				}
			}
			else
			{
				Iron->Put(Each.Part, Each.At + FVector(0.0, 0.0, 80.0), Each.Way.ToOrientationQuat() * FQuat(FVector::RightVector, Age * 22.f));
			}
			if (Victim)
			{
				FGloamHit Hit = Due(W.Main);
				Hit.Origin = Old;
				Hit.PushSpeed = 40.f;                          // he is to stay between the hero and the knife
				Strike(Victim, Hit);
			}
		}
		else if (Each.Stage == EStage::Stuck)
		{
			if (bGlints && Fx)
			{
				Fx->Motes(EGloamMote::Glint, Each.At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 1, 40.f, 1.f, 1.f, FLinearColor(1.f, 0.6f, 0.3f));
			}
		}
		else
		{
			const FVector Gap = Ground - Old;
			const float Stride = W.Speed * DeltaTime;
			const bool bThere = Gap.Size2D() <= Stride + 45.f;
			const FVector Way = Gap.GetSafeNormal2D(UE_SMALL_NUMBER, Each.Way);
			Each.At = bThere ? Ground : Old + Way * Stride;
			const FVector Now = Each.At;
			Iron->Put(Each.Part, Now + FVector(0.0, 0.0, 80.0), Way.ToOrientationQuat() * FQuat(FVector::RightVector, Age * 30.f));
			TArray<AGloamCreature*> Met = GloamKitLib::FoesOnLine(Caster, Old, Now, W.Radius);
			Met.RemoveAll([&Each](const AGloamCreature* Who) { return Each.Hurt.Contains(Who); });
			for (AGloamCreature* Who : Met)
			{
				Each.Hurt.Add(Who);
			}
			if (bThere)
			{
				Iron->Show(Each.Part, false);
				Knives.RemoveAt(Index);                        // Each is gone from here on
				GloamKitLib::Say(Caster, EGloamCue::KnifeCut, Ground, 1.35f);
			}
			for (AGloamCreature* Who : Met)
			{
				if (Lives() && IsUp(Who))
				{
					FGloamHit Hit = Due(W.Side);
					Hit.Origin = Old;
					Hit.PushSpeed = 50.f;
					Strike(Who, Hit);
					Bleed(Who);
				}
			}
		}
	}
	if (Knives.Num() == 0)
	{
		Drop();
	}
}

void UGloamKnivesHome::Drop()
{
	if (AGloamWickProp* Iron = Body.Get())
	{
		Iron->Destroy();
	}
	Body.Reset();
	Knives.Reset();
	bSoon = false;
	bKept = false;
	bCalled = false;
	Age = 0.f;
	Pulse = 0.f;
}

// ---------------------------------------------------------------- Over the Shoulder

bool UGloamOverTheShoulder::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickPathsLocal;
	AGloamWizard* Me = Hero();
	const FGloamWickWay W = Tune();
	const FVector Ground = Feet();
	float Length = W.Reach * Long();
	AGloamCreature* Over = GloamKitLib::Quarry(Caster, Length + 150.f, 70.f);
	FVector Way = Me->GetAim();
	if (Over)
	{
		// He always lands behind the foe, if the leap can be made that long.
		Way = WayTo(Ground, GloamKitLib::FeetOf(Over), Way);
		const float Need = Between(Ground, Over->GetActorLocation()) + GloamKitLib::RadiusOf(Over) + 75.f;
		Length = FMath::Clamp(Need, Length, Length + 220.f);
	}
	if (!Me->Rush(Way, Length, 0.30f, true))
	{
		return false;
	}
	Safe(W.Seconds);
	bLeaping = true;
	Last = Ground;
	Prey = Over;
	Width = W.Radius * Wide();
	KnivesLeft = W.Count;
	More = FMath::Max(Lens().Extra, 0) + (Caster->HasPower(EGloamPower::FourthKnife) ? 1 : 0);
	Cut.Reset();
	NoteSwing(Ground, Way, Length, 30.f);
	Act(EGloamAct::Roll, 0.42f, 0.4f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(EGloamMote::Dust, Ground, -Way, 14, 320.f, 0.7f, 1.4f);
		Fx->Motes(EGloamMote::Ember, UGloamSpellCaster::Raised(Ground), Way, 12, 300.f, 0.7f);
	}
	GloamKitLib::Say(Caster, EGloamCue::KnifeThrow, Ground, 1.15f);
	Me->KickCamera(Way, 0.3f);
	Buzz(0.3f, 0.08f);
	return true;
}

void UGloamOverTheShoulder::Run(float DeltaTime)
{
	using namespace GloamWickPathsLocal;
	if (!bLeaping)
	{
		return;
	}
	const FGloamWickWay W = Tune();
	const FVector Now = Feet();
	const bool bDown = !Hero()->IsRushing();
	UGloamFx* Fx = UGloamFx::Get(Caster);
	if (Between(Last, Now) > 1.f)
	{
		const TArray<AGloamCreature*> Under = GloamKitLib::FoesOnLine(Caster, Last, Now, Width);
		Last = Now;
		for (AGloamCreature* Each : Under)
		{
			if (!Lives() || !bLeaping)
			{
				return;
			}
			if (!IsUp(Each) || Cut.Contains(Each) || KnivesLeft <= 0)
			{
				continue;
			}
			// The one who is leapt over always gets his, whoever came first.
			const bool bMain = Prey.IsValid() ? Prey.Get() == Each : Cut.Num() == 0;
			if (!bMain && KnivesLeft <= 1 && Prey.IsValid() && !Cut.Contains(Prey.Get()))
			{
				continue;
			}
			Cut.Add(Each);
			--KnivesLeft;
			const FVector Chest = UGloamSpellCaster::Raised(Each->GetActorLocation());
			FGloamHit Hit = Due(bMain ? W.Main : W.Side);
			Hit.Origin = Now;
			Hit.PushSpeed = 0.f;
			if (Fx)
			{
				Fx->Beam(Now + FVector(0.0, 0.0, 170.0), Chest, 8.f, 0.12f, Shown(Hit));
				Fx->Sparks(Chest, FVector::UpVector, 5, Shown(Hit));
			}
			GloamKitLib::Say(Caster, EGloamCue::KnifeCut, Chest, FMath::FRandRange(1.05f, 1.25f));
			const int32 Knives = (bMain ? 2 : 1) + More;
			for (int32 Knife = 0; Knife < Knives && Lives() && IsUp(Each); ++Knife)
			{
				Strike(Each, Hit);
			}
			if (Lives())
			{
				Bleed(Each);
				Buzz(0.3f, 0.05f);
			}
		}
	}
	if (!bDown || !Lives())
	{
		return;
	}
	bLeaping = false;
	if (RankNow() >= 10)
	{
		Sharp(1.f);
	}
	if (AGloamCreature* Over = Prey.Get(); IsUp(Over))
	{
		GloamKitLib::LookTo(Hero(), GloamKitLib::FeetOf(Over) - Now);
		Meant(Over);
	}
	if (Fx)
	{
		Fx->Motes(EGloamMote::Dust, Now, FVector::UpVector, 10, 210.f, 0.9f, 1.3f);
		Fx->Ring(Now, 90.f, 0.2f, EGloamElement::Ember);
	}
}

void UGloamOverTheShoulder::Drop()
{
	bLeaping = false;
	Prey.Reset();
	Cut.Reset();
}

// ---------------------------------------------------------------- Long Dark

bool UGloamLongDark::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	GloamWickPathsLocal::Darkness = this;
	bSecond = Rank >= 10;
	Darken(Tune().Seconds * Long(), Rank);
	return true;
}

void UGloamLongDark::Darken(float Seconds, int32 Rank)
{
	// What the first blow gets is added to the damage of a crit, so it is worth the same whatever the gear says about crits.
	FGloamSpellNumbers Numbers = NumbersNow();
	Numbers.Seconds = Seconds;
	Numbers.Damage = Tune().Main * Gift / (1.f + GloamKitLib::SheetOf(Caster).CritDamage);
	Night(Numbers, Rank);
	bDark = true;
	bBroken = false;
	bFelled = false;
	Left = Seconds;
}

float UGloamLongDark::Pace() const
{
	return bDark ? Tune().Speed : 1.f;
}

void UGloamLongDark::Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit, float Dealt)
{
	if (bDark && !bBroken && Dealt > 0.f && Hit.bStatus && NightSpent())
	{
		bBroken = true;
		bFelled = !Victim->IsUp();
	}
}

void UGloamLongDark::Run(float DeltaTime)
{
	if (!bDark)
	{
		return;
	}
	Left -= DeltaTime;
	if (!bBroken)
	{
		bDark = Left > 0.f;                                    // the kit lets it end by itself
		return;
	}
	const FGloamWickWay W = Tune();
	const FVector Ground = Feet();
	bDark = false;
	EndNight();
	Caster->GainMana(W.Third * Caster->GiftScale(Row.Spell));
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(EGloamMote::Smoke, UGloamSpellCaster::Raised(Ground), FVector::UpVector, 16, 260.f, 1.f, 1.3f, GloamWickPathsLocal::DarkTint);
		Fx->Motes(EGloamMote::Ember, UGloamSpellCaster::Raised(Ground), FVector::UpVector, 14, 240.f, 1.f);
	}
	Buzz(0.4f, 0.1f);
	if (bFelled && bSecond)
	{
		bSecond = false;
		Darken(W.Rest * Long(), 1);                            // without a new chill
	}
}

void UGloamLongDark::Drop()
{
	if (bDark)
	{
		EndNight();
	}
	bDark = false;
	bBroken = false;
	bSecond = false;
}

// ---------------------------------------------------------------- Second Shadow

bool UGloamSecondShadow::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const FGloamWickWay W = Tune();
	AGloamWizard* Me = Hero();
	const FVector Ground = Feet();
	const FVector Aim = Me->GetAim();
	Drop();
	Shadow = AGloamWickShadow::Rise(Caster, GloamKitLib::Footing(Caster, Ground, Ground + FVector(-Aim.Y, Aim.X, 0.0) * 80.0), Aim);
	if (!Shadow.IsValid())
	{
		return false;
	}
	Left = W.Seconds * Long();
	Beat = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(UGloamSpellCaster::Raised(Ground), 120.f, EGloamElement::Volt, 0.5f);
		Fx->Motes(EGloamMote::Smoke, Ground + FVector(0.0, 0.0, 50.0), FVector::UpVector, 28, 220.f, 1.f, 1.7f, GloamWickPathsLocal::DarkTint);
	}
	GloamKitLib::Say(Caster, EGloamCue::GutterOut, Ground, 0.85f);
	Buzz(0.25f, 0.18f);
	Chill(Ground, 250.f * Wide());
	if (Caster->HasSet(EGloamSetPower::SnuffedLamp))
	{
		FreeStep();
	}
	return true;
}

void UGloamSecondShadow::Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit, float Dealt)
{
	const bool bBlade = Which == EGloamSpell::WickCut || Which == EGloamSpell::FlickerStep || Which == EGloamSpell::ThousandWicks;
	if (Left <= 0.f || !bBlade || Dealt <= 0.f || !Hit.bStatus || LastFrame == GFrameCounter || Copies.Num() >= 8)
	{
		return;
	}
	LastFrame = GFrameCounter;                                 // all that one blow strikes is struck in one frame: the shadow takes the first
	FCopy& New = Copies.AddDefaulted_GetRef();
	New.Who = Victim;
	New.Hit = Hit;
	New.Hit.Amount *= Tune().Main * Gift / (Hit.bCrit ? 1.f + GloamKitLib::SheetOf(Caster).CritDamage : 1.f);     // it rolls its own
	New.Hit.bCrit = false;
	New.Hit.bStagger = false;
	New.Hit.bStatus = false;                                   // no Flow and no fire from it
	New.Hit.PushSpeed = 0.f;
}

void UGloamSecondShadow::Lure() const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(Caster);
	AGloamWickShadow* Twin = Shadow.Get();
	if (!Mode || !Twin)
	{
		return;
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && Foe->IsAwake() && Foe->GetUniqueID() % 2 == 0
			&& FVector::Dist2D(Foe->GetActorLocation(), Twin->GetActorLocation()) < 1100.0)
		{
			Foe->DrawTo(Twin, 0.45f);                          // half of them; bosses do not care
		}
	}
}

void UGloamSecondShadow::Run(float DeltaTime)
{
	using namespace GloamWickPathsLocal;
	AGloamWickShadow* Twin = Shadow.Get();
	if (Left <= 0.f || !Twin)
	{
		Left = 0.f;
		Copies.Reset();
		return;
	}
	Left -= DeltaTime;
	Beat -= DeltaTime;
	if (Beat <= 0.f)
	{
		Beat = 0.3f;
		Lure();
	}
	UGloamFx* Fx = UGloamFx::Get(Caster);
	TArray<FCopy> Ready;
	for (int32 Index = Copies.Num() - 1; Index >= 0; --Index)
	{
		Copies[Index].Wait -= DeltaTime;
		if (Copies[Index].Wait <= 0.f)
		{
			Ready.Add(Copies[Index]);
			Copies.RemoveAt(Index);
		}
	}
	for (FCopy& Each : Ready)
	{
		AGloamCreature* Who = Each.Who.Get();
		if (!IsUp(Who) || !Shadow.IsValid())
		{
			continue;
		}
		// On the other side of him, so that he stands between the two.
		const FVector Heart = GloamKitLib::FeetOf(Who);
		FVector Spot = GloamKitLib::FeetOf(Twin);
		GloamKitLib::PlaceBeside(Caster, Who, WayTo(Feet(), Heart, FVector::ForwardVector), Spot);
		const FVector Look = WayTo(Spot, Heart, FVector::ForwardVector);
		bOtherHand = !bOtherHand;
		Twin->Cut(Spot, Look, bOtherHand ? EGloamAct::CutA : EGloamAct::CutB, 0.32f);
		if (Fx)
		{
			Fx->Arc(Spot + FVector(0.0, 0.0, 82.0), Look, 140.f, 100.f, 0.13f, EGloamElement::Volt);
			Fx->Motes(EGloamMote::Smoke, UGloamSpellCaster::Raised(Spot), Look, 4, 140.f, 0.7f, 0.9f, DarkTint);
		}
		GloamKitLib::Say(Caster, EGloamCue::KnifeCut, Spot, FMath::FRandRange(0.72f, 0.8f));
		Each.Hit.Origin = Spot;
		Caster->Strike(Who, Each.Hit);
		if (!Lives())
		{
			return;
		}
	}
	if (Left > 0.f || !Shadow.IsValid())
	{
		return;
	}

	const FGloamWickWay W = Tune();
	const FVector At = GloamKitLib::FeetOf(Twin);
	const FVector Look = Twin->GetActorForwardVector();
	Shadow.Reset();
	Copies.Reset();
	Twin->Cut(At, Look, EGloamAct::CrossCut, 0.4f);
	Twin->Leave();
	if (W.Third <= 0.f)
	{
		return;
	}
	const float Radius = W.Radius * Wide();
	FGloamHit Hit;
	Hit.Element = EGloamElement::Ember;
	Hit.Amount = Caster->PowerDamage(W.Third, Hit.Element) * Gift;
	Hit.PushSpeed = 260.f;
	if (Fx)
	{
		Fx->Arc(At + FVector(0.0, 0.0, 80.0), Look, Radius, 340.f, 0.2f, EGloamElement::Volt);
		Fx->Arc(At + FVector(0.0, 0.0, 95.0), -Look, Radius, 340.f, 0.2f, EGloamElement::Ember);
	}
	GloamKitLib::Say(Caster, EGloamCue::KnifeCross, At, 0.8f);
	GloamKitLib::StrikeRound(Caster, At, Radius, Hit);
}

void UGloamSecondShadow::Drop()
{
	if (AGloamWickShadow* Twin = Shadow.Get())
	{
		Twin->Leave();
	}
	Shadow.Reset();
	Copies.Reset();
	Left = 0.f;
}

// ---------------------------------------------------------------- Swing Line

bool UGloamSwingLine::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickPathsLocal;
	if (Caster->IsEcho())
	{
		Spare = FMath::Min(Spare + 1, 2);                      // an echo is a free use
		return true;
	}
	if (Stage != EStage::None)
	{
		return true;
	}
	const FVector Ground = Feet();
	const FVector Way = GloamKitLib::ShotAim(Caster, HookSpeed);
	Head = Ground;
	Goal = GloamKitLib::StopAtWall(Caster, Ground, Ground + Way * Numbers.Range);
	Held.Reset();
	Stage = EStage::Out;
	Time = 0.f;
	CutPressed();                                              // from here on only a new press counts
	const float Rest = Numbers.Cooldown * GloamKitLib::SheetOf(Caster).CooldownScale;
	if (Spare > 0)
	{
		--Spare;
		Caster->ClearCooldown(Row.Spell);
	}
	SpareClock = Rest;                                         // both come back together
	if (AGloamWickProp* Prop = AGloamWickProp::Make(Caster, Ground + FVector(0.0, 0.0, 80.0)))
	{
		Prop->Add(TEXT("SM_FxHook"), FLinearColor::White, -1.f, FVector(1.1));
		Prop->AddCord(16);
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Trail(EGloamMote::Splash, Prop->Part(0), 30.f, 0.7f, GloamElementColour(EGloamElement::Brine));
		}
		Iron = Prop;
	}
	GloamKitLib::Say(Caster, EGloamCue::HookThrow, Ground, FMath::FRandRange(0.95f, 1.05f));
	Buzz(0.3f, 0.08f);
	return true;
}

void UGloamSwingLine::Draw() const
{
	if (AGloamWickProp* Prop = Iron.Get())
	{
		const FVector Hand = Hero()->HandAt(true);
		const FVector Point = Head + FVector(0.0, 0.0, 90.0);
		Prop->Put(0, Point, (Point - Hand).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector).ToOrientationQuat());
		Prop->LayCord(1, 16, Hand, Point, Stage == EStage::Flies ? 2.f : 20.f);
	}
}

void UGloamSwingLine::Run(float DeltaTime)
{
	using namespace GloamWickPathsLocal;
	const bool bCut = CutPressed();
	if (SpareClock > 0.f)
	{
		SpareClock -= DeltaTime;
		if (SpareClock <= 0.f)
		{
			Spare = FMath::Max(Spare, 1);
		}
	}
	if (Stage == EStage::None)
	{
		return;
	}
	AGloamWizard* Me = Hero();
	const FGloamWickWay W = Tune();
	Time += DeltaTime;
	if (Stage == EStage::Out)
	{
		const FGloamSpellNumbers Numbers = NumbersNow();
		const FVector Old = Head;
		const FVector Gap = Goal - Head;
		const float Stride = HookSpeed * DeltaTime;
		const bool bThere = Gap.Size2D() <= Stride;
		Head = bThere ? Goal : Head + Gap.GetSafeNormal2D() * Stride;
		GloamKitLib::SmashAlong(Caster, Old, Head, 40.f);
		const TArray<AGloamCreature*> Met = GloamKitLib::FoesOnLine(Caster, Old, Head, Numbers.Radius);
		if (Met.Num() > 0)
		{
			Held = Met[0];
			Head = GloamKitLib::FeetOf(Met[0]);
		}
		if (Met.Num() > 0 || bThere)
		{
			// It bites into whatever is there: a foe, a wall, and at full length the floor.
			const FVector Ground = Feet();
			const float Room = Between(Ground, Head) - (Held.IsValid() ? GloamKitLib::RadiusOf(Held.Get()) + 50.f : 45.f);
			const FVector Way = WayTo(Ground, Head, Me->GetAim());
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Sparks(Head + FVector(0.0, 0.0, 90.0), -Way, 9, EGloamElement::Brine);
			}
			GloamKitLib::Say(Caster, EGloamCue::AnchorHit, Head, 1.35f);
			Buzz(0.45f, 0.09f);
			Stage = EStage::Flies;
			Time = 0.f;
			if (Held.IsValid())
			{
				Meant(Held.Get());
			}
			if (Room > 40.f && Me->Rush(Way, Room, Room / W.Speed, true))
			{
				Act(EGloamAct::Dash, Room / W.Speed + 0.12f, 0.8f);
				GloamKitLib::Say(Caster, EGloamCue::ChargeRush, Ground, 1.4f);
			}
			else
			{
				Land(false);
				return;
			}
		}
	}
	else if (bCut && RankNow() >= 10 && Me->IsRushing())
	{
		StopRush();
		Land(true);
		return;
	}
	else if (!Me->IsRushing() || Time > 1.5f)
	{
		Land(false);
		return;
	}
	Draw();
}

void UGloamSwingLine::Land(bool bEarly)
{
	using namespace GloamWickPathsLocal;
	AGloamWizard* Me = Hero();
	const FGloamWickWay W = Tune();
	AGloamCreature* First = Held.Get();
	const FVector Ground = Feet();
	const float Radius = W.Radius * Wide();
	Drop();
	Safe(W.Seconds);
	if (RankNow() >= 10)
	{
		CrossNext();                                           // the momentum goes into the next cut
	}
	const bool bNear = IsUp(First) && Between(Ground, First->GetActorLocation()) <= Radius + GloamKitLib::RadiusOf(First);
	FGloamHit Hit = Due(W.Main);
	Hit.bStagger = true;
	Hit.PushSpeed = 300.f;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Arc(Ground + FVector(0.0, 0.0, 50.0), Me->GetActorForwardVector(), Radius, bEarly ? 200.f : 330.f, 0.18f, Hit.Element);
		Fx->Ring(Ground, Radius, 0.18f, Hit.Element);
		Fx->Motes(EGloamMote::Dust, Ground, FVector::UpVector, 14, 300.f, 1.f, 1.4f);
	}
	GloamKitLib::Say(Caster, EGloamCue::CombatHeavy, Ground, 1.15f);
	const bool bAny = Within(Ground, FVector::ForwardVector, Radius, 720.f).Num() > 0;
	Round(Ground, Radius, Hit, W.Side / W.Main, bNear ? First : nullptr);
	if (bAny && Lives())
	{
		Me->HitStop(0.03f, bNear && IsUp(First) ? First : nullptr);
		Me->KickCamera(Me->GetActorForwardVector(), 0.4f);
		Buzz(0.5f, 0.1f);
	}
}

void UGloamSwingLine::Drop()
{
	if (AGloamWickProp* Prop = Iron.Get())
	{
		Prop->Destroy();
	}
	Iron.Reset();
	Held.Reset();
	Stage = EStage::None;
	Time = 0.f;
}

// ---------------------------------------------------------------- Two Hooks

bool UGloamTwoHooks::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWickPathsLocal;
	if (Caster->IsEcho())
	{
		if (Tied.Num() >= 2)
		{
			++Crashes;                                         // they fly together once more
			Pull();
			CrashIn = FMath::Max(CrashIn, 0.17f);
		}
		return true;
	}
	const FGloamWickWay W = Tune();
	const FVector Ground = Feet();
	const FVector Way = GloamKitLib::ShotAim(Caster, HookSpeed);
	const FVector End = GloamKitLib::StopAtWall(Caster, Ground, Ground + Way * Numbers.Range);
	const float Side = Numbers.Radius * Wide();
	const TArray<AGloamCreature*> Met = GloamKitLib::FoesOnLine(Caster, Ground, End, Side);
	AGloamCreature* First = Met.Num() > 0 ? Met[0] : nullptr;
	if (!First || !Next(GloamKitLib::FeetOf(First), W.Reach * Long(), [First](const AGloamCreature* Each) { return Each == First; }))
	{
		OldHook(Numbers, Rank);                                // nobody to tie him to
		return true;
	}
	Untie();
	Foes = W.Count + FMath::Max(Lens().Extra, 0);
	HalfWidth = Side;
	Head = Ground;
	Goal = End;
	bOut = true;
	if (AGloamWickProp* Prop = AGloamWickProp::Make(Caster, Ground + FVector(0.0, 0.0, 80.0)))
	{
		for (int32 Index = 0; Index < Foes; ++Index)
		{
			Prop->Add(TEXT("SM_FxHook"), FLinearColor::White, -1.f, FVector(1.0));
		}
		Prop->AddCord(Links * (Foes - 1));
		Iron = Prop;
	}
	NoteSwing(Ground, Way, Numbers.Range, 10.f);
	GloamKitLib::Say(Caster, EGloamCue::HookThrow, Ground, 0.9f);
	Buzz(0.3f, 0.08f);
	return true;
}

void UGloamTwoHooks::Tie(AGloamCreature* First)
{
	using namespace GloamWickPathsLocal;
	const FGloamWickWay W = Tune();
	bOut = false;
	TArray<AGloamCreature*> Those;
	Those.Add(First);
	while (Those.Num() < Foes)
	{
		// Always the next one from the last: a chain, not a star.
		AGloamCreature* Other = Next(GloamKitLib::FeetOf(Those.Last()), W.Reach * Long(), [&Those](const AGloamCreature* Each) { return Those.Contains(Each); });
		if (!Other)
		{
			break;
		}
		Those.Add(Other);
	}
	GloamKitLib::Say(Caster, EGloamCue::AnchorHit, First->GetActorLocation(), 1.35f);
	Buzz(0.45f, 0.09f);
	if (Those.Num() < 2)
	{
		Untie();                                               // the other one has run away meanwhile
		FGloamHit Hit = Due(1.f);
		Hit.Origin = Feet();
		Hit.bStagger = true;
		Strike(First, Hit);
		return;
	}
	Meant(First);
	// They meet halfway, or at the one who does not budge.
	Meet = (GloamKitLib::FeetOf(Those[0]) + GloamKitLib::FeetOf(Those[1])) * 0.5;
	for (AGloamCreature* Each : Those)
	{
		if (!GloamKitLib::CanBeMoved(Each))
		{
			Meet = GloamKitLib::FeetOf(Each);
			break;
		}
	}
	for (AGloamCreature* Each : Those)
	{
		FTied& New = Tied.AddDefaulted_GetRef();
		New.Who = Each;
		New.Health = Each->GetHealth();
	}
	Left = W.Seconds * Long();
	Beat = 0.f;
	Crashes = 1;
	CrashIn = 0.17f;
	Pull();
}

void UGloamTwoHooks::Pull() const
{
	for (const FTied& Each : Tied)
	{
		AGloamCreature* Who = Each.Who.Get();
		if (GloamWickPathsLocal::IsUp(Who) && GloamKitLib::CanBeMoved(Who))
		{
			FGloamHit Tug;                                     // no harm yet; TakeHit cuts the speed to what is needed to arrive
			Tug.bStatus = false;
			Tug.PushSpeed = -7000.f;
			Tug.Origin = Meet;
			Who->TakeHit(Tug, Hero());
		}
	}
}

void UGloamTwoHooks::Crash()
{
	using namespace GloamWickPathsLocal;
	--Crashes;
	const FGloamWickWay W = Tune();
	FGloamHit Hit = Due(W.Main);
	Hit.bStagger = true;
	Hit.Origin = Meet;
	const FVector Chest = UGloamSpellCaster::Raised(Meet);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(Chest, 110.f, Hit.Element, 1.f);
		Fx->Sparks(Chest, FVector::UpVector, 12, Hit.Element);
		Fx->Ring(Meet, 120.f, 0.18f, Hit.Element);
	}
	GloamKitLib::Say(Caster, EGloamCue::CombatHeavy, Meet, 0.9f);
	TArray<AGloamCreature*> Those;
	for (const FTied& Each : Tied)
	{
		Those.Add(Each.Who.Get());
	}
	for (AGloamCreature* Each : Those)
	{
		if (Lives() && IsUp(Each))
		{
			Strike(Each, Hit);
		}
	}
	if (Lives())
	{
		Hero()->HitStop(0.03f, Those.Num() > 0 && IsUp(Those[0]) ? Those[0] : nullptr);
		Hero()->Shake(0.15f);
		Buzz(0.55f, 0.1f);
	}
	for (FTied& Each : Tied)
	{
		const AGloamCreature* Who = Each.Who.Get();
		Each.Health = IsUp(Who) ? Who->GetHealth() : 0.f;      // the crash itself is not shared
	}
	if (Crashes > 0)
	{
		CrashIn = 0.3f;
	}
}

void UGloamTwoHooks::Run(float DeltaTime)
{
	using namespace GloamWickPathsLocal;
	AGloamWickProp* Prop = Iron.Get();
	const FVector Hand = Hero()->HandAt(true);
	if (bOut)
	{
		const FVector Old = Head;
		const FVector Gap = Goal - Head;
		const float Stride = HookSpeed * DeltaTime;
		const bool bThere = Gap.Size2D() <= Stride;
		Head = bThere ? Goal : Head + Gap.GetSafeNormal2D() * Stride;
		GloamKitLib::SmashAlong(Caster, Old, Head, HalfWidth);
		const TArray<AGloamCreature*> Met = GloamKitLib::FoesOnLine(Caster, Old, Head, HalfWidth);
		if (Prop)
		{
			const FVector Point = Head + FVector(0.0, 0.0, 78.0);
			for (int32 Index = 0; Index < Foes; ++Index)
			{
				Prop->Put(Index, Point + FVector(0.0, 0.0, 12.0 * Index), (Point - Hand).ToOrientationQuat());
			}
			Prop->LayCord(Foes, Links * (Foes - 1), Hand, Point, 20.f);
		}
		if (Met.Num() > 0)
		{
			Tie(Met[0]);
		}
		else if (bThere)
		{
			Untie();
		}
		return;
	}
	if (Tied.Num() == 0)
	{
		return;
	}
	if (CrashIn > 0.f)
	{
		CrashIn -= DeltaTime;
		if (CrashIn <= 0.f)
		{
			Crash();
			if (!Lives() || Tied.Num() == 0)
			{
				return;
			}
		}
	}

	// What was taken from one since the last frame is owed by the others.
	Left -= DeltaTime;
	Beat -= DeltaTime;
	const float Share = Tune().Side;
	int32 Up = 0;
	bool bDown = false;
	for (int32 Index = 0; Index < Tied.Num(); ++Index)
	{
		const AGloamCreature* Who = Tied[Index].Who.Get();
		const float Now = IsUp(Who) ? Who->GetHealth() : 0.f;
		const float Lost = CrashIn > 0.f ? 0.f : FMath::Max(Tied[Index].Health - Now, 0.f);
		Tied[Index].Health = Now;
		Up += Now > 0.f ? 1 : 0;
		bDown |= Now <= 0.f;
		for (int32 Other = 0; Lost > 0.f && Other < Tied.Num(); ++Other)
		{
			Tied[Other].Owed += Other == Index ? 0.f : Lost * Share;
		}
	}
	if (Beat <= 0.f || bDown || Left <= 0.f)
	{
		Beat = 0.15f;
		TArray<TPair<TWeakObjectPtr<AGloamCreature>, float>> Bill;
		for (FTied& Each : Tied)
		{
			if (Each.Owed > 0.5f)
			{
				Bill.Emplace(Each.Who, Each.Owed);
				Each.Owed = 0.f;
			}
		}
		for (const TPair<TWeakObjectPtr<AGloamCreature>, float>& Each : Bill)
		{
			AGloamCreature* Who = Each.Key.Get();
			if (!IsUp(Who) || !Lives())
			{
				continue;
			}
			FGloamHit Hit;
			Hit.Amount = Each.Value;                           // crits and all are in it already
			Hit.Element = EGloamElement::Brine;
			Hit.bStatus = false;
			Hit.Origin = Who->GetActorLocation();
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Motes(EGloamMote::Splash, UGloamSpellCaster::Raised(Who->GetActorLocation()), FVector::UpVector, 5, 200.f, 0.9f, 0.8f, GloamElementColour(EGloamElement::Brine));
			}
			Who->TakeHit(Hit, Hero());
		}
		for (FTied& Each : Tied)
		{
			const AGloamCreature* Who = Each.Who.Get();
			Each.Health = IsUp(Who) ? Who->GetHealth() : 0.f;  // shared harm is not shared again
		}
	}
	Tied.RemoveAll([](const FTied& Each) { return !IsUp(Each.Who.Get()); });
	if (Tied.Num() < 2 || Up < 2 || Left <= 0.f || Between(GloamKitLib::FeetOf(Tied[0].Who.Get()), GloamKitLib::FeetOf(Tied[1].Who.Get())) > 1500.f)
	{
		Untie();
		return;
	}
	if (Prop)
	{
		for (int32 Index = 0; Index < Foes; ++Index)
		{
			const bool bUsed = Tied.IsValidIndex(Index);
			Prop->Show(Index, bUsed);
			if (bUsed)
			{
				Prop->Put(Index, UGloamSpellCaster::Raised(Tied[Index].Who->GetActorLocation()));
			}
			if (Index == 0)
			{
				continue;
			}
			const int32 Cord = Foes + (Index - 1) * Links;
			for (int32 Link = 0; Link < Links; ++Link)
			{
				Prop->Show(Cord + Link, bUsed);
			}
			if (bUsed)
			{
				Prop->LayCord(Cord, Links, UGloamSpellCaster::Raised(Tied[Index - 1].Who->GetActorLocation()),
					UGloamSpellCaster::Raised(Tied[Index].Who->GetActorLocation()), 18.f);
			}
		}
	}
}

void UGloamTwoHooks::Untie()
{
	if (AGloamWickProp* Prop = Iron.Get())
	{
		Prop->Destroy();
	}
	Iron.Reset();
	Tied.Reset();
	bOut = false;
	CrashIn = 0.f;
	Crashes = 0;
	Left = 0.f;
}

void UGloamTwoHooks::Drop()
{
	Untie();
}

// ---------------------------------------------------------------- One Long Line

bool UGloamOneLongLine::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	if (bRuns)
	{
		return true;
	}
	const FGloamWickWay W = Tune();
	const FVector Stick = StickNow();
	Heading = Stick.Size2D() > 0.2 ? Stick.GetSafeNormal2D() : Hero()->GetAim();
	bRuns = true;
	bEnds = false;
	Left = W.Seconds * Long();
	Drawn = Feet();
	Walked.Reset();
	Walked.Add(Drawn);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Drawn, 130.f, 0.25f, EGloamElement::Ember);
	}
	GloamKitLib::Say(Caster, EGloamCue::ThousandCuts, Drawn, 0.9f);
	Buzz(0.4f, 0.12f);
	return true;
}

void UGloamOneLongLine::Dodged()
{
	bEnds = bRuns;                                             // the line cuts where it has been drawn so far
}

void UGloamOneLongLine::Run(float DeltaTime)
{
	if (!bRuns)
	{
		return;
	}
	AGloamWizard* Me = Hero();
	const FGloamWickWay W = Tune();
	Left -= DeltaTime;
	const FVector Now = Feet();
	if (FVector::Dist2D(Walked.Last(), Now) > 25.0)
	{
		Walked.Add(Now);
	}
	if (Left <= 0.f || bEnds)
	{
		Finish();
		return;
	}

	// The stick bends the way; without it he runs straight on.
	const FVector Stick = StickNow();
	if (Stick.Size2D() > 0.2)
	{
		const float Have = static_cast<float>(Heading.Rotation().Yaw);
		const float Want = static_cast<float>(Stick.Rotation().Yaw);
		Heading = FRotator(0.f, FMath::FixedTurn(Have, Want, 620.f * DeltaTime), 0.f).Vector();
	}
	Safe(0.1f);
	Me->Rush(Heading, W.Speed * 0.12f, 0.12f, true);           // begun anew in every frame; the wizard carries him, around corners as well
	if (FVector::Dist2D(Drawn, Now) > 110.0)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Beam(Drawn + FVector(0.0, 0.0, 45.0), Now + FVector(0.0, 0.0, 45.0), 12.f, Left + 0.25f, Shown(Blade(1.f)));
			Fx->Motes(EGloamMote::Ember, Now + FVector(0.0, 0.0, 40.0), FVector::UpVector, 4, 140.f, 1.f, 0.8f);
		}
		GloamKitLib::Say(Caster, EGloamCue::KnifeCut, Now, FMath::FRandRange(1.2f, 1.4f));
		Drawn = Now;
	}
}

void UGloamOneLongLine::Finish()
{
	using namespace GloamWickPathsLocal;
	const TArray<FVector> Path = MoveTemp(Walked);
	Walked.Reset();
	bRuns = false;
	bEnds = false;
	StopRush();
	AGloamWizard* Me = Hero();
	const FGloamWickWay W = Tune();
	const FVector Ground = Feet();
	double Far = 0.0;
	for (const FVector& Knot : Path)
	{
		Far = FMath::Max(Far, FVector::Dist2D(Knot, Ground));
	}
	TArray<AGloamCreature*> Found;
	Caster->Gather(Ground, static_cast<float>(Far) + W.Radius, Found);
	TArray<TPair<AGloamCreature*, int32>> Crossed;
	for (AGloamCreature* Each : Found)
	{
		const FVector Spot = GloamKitLib::FeetOf(Each);
		const int32 Passes = GloamWickWays::Passes(Path, Spot, W.Radius + GloamKitLib::RadiusOf(Each));
		FVector Near = Path[0];
		for (const FVector& Knot : Path)
		{
			Near = FVector::DistSquared2D(Knot, Spot) < FVector::DistSquared2D(Near, Spot) ? Knot : Near;
		}
		if (Passes > 0 && Caster->CanSee(Near, Each))
		{
			Crossed.Emplace(Each, FMath::Min(Passes, W.Count));
		}
	}

	FGloamHit Hit = Due(GloamWickWays::LineShare(W, Crossed.Num()));
	const EGloamElement Glow = Shown(Hit);
	const float Most = Caster->PowerDamage(MostBlow, Hit.Element);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		// The whole line flares up at once.
		for (int32 Index = 4; Index < Path.Num() + 3; Index += 4)
		{
			const FVector From = Path[Index - 4] + FVector(0.0, 0.0, 60.0);
			const FVector To = Path[FMath::Min(Index, Path.Num() - 1)] + FVector(0.0, 0.0, 60.0);
			Fx->Beam(From, To, 44.f, 0.24f, Glow);
		}
	}
	GloamKitLib::Say(Caster, EGloamCue::KnifeCross, Ground, 0.75f);
	AGloamCreature* First = Crossed.Num() > 0 ? Crossed[0].Key : nullptr;
	for (const TPair<AGloamCreature*, int32>& Each : Crossed)
	{
		if (!Lives() || !IsUp(Each.Key))
		{
			continue;
		}
		FGloamHit One = Hit;
		One.Amount = FMath::Min(Hit.Amount * Each.Value, Most);
		One.Origin = Ground;
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Burst(UGloamSpellCaster::Raised(Each.Key->GetActorLocation()), 60.f + 40.f * Each.Value, Glow, 0.7f * Each.Value);
		}
		Strike(Each.Key, One);
	}
	if (!Lives())
	{
		return;
	}
	if (W.Third > 0.f)
	{
		const float Radius = 260.f * Wide();
		FGloamHit End = Due(W.Third);
		End.PushSpeed = 420.f;
		Flash(Ground, Radius, Glow, 1.5f);
		GloamKitLib::Say(Caster, EGloamCue::MarkBurst, Ground, 1.2f);
		GloamKitLib::StrikeRound(Caster, Ground, Radius, End);
	}
	if (Lives() && First)
	{
		Me->HitStop(0.05f, IsUp(First) ? First : nullptr);
		Me->Shake(0.35f);
		Buzz(0.7f, 0.15f);
	}
}

void UGloamOneLongLine::Drop()
{
	bRuns = false;                                             // the last short rush ends by itself
	bEnds = false;
	Left = 0.f;
	Walked.Reset();
}

// ---------------------------------------------------------------- All for One

bool UGloamAllForOne::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamCreature* First = GloamKitLib::Quarry(Caster, Numbers.Range, 180.f);
	if (!First)
	{
		return false;                                          // nobody to dance with: keep the Flow
	}
	Prey = First;
	bDances = true;
	bLast = false;
	bEmpty = false;
	bFree = Gift > 1.f;
	Time = 0.f;
	Beat = 0.f;
	Cuts = 0;
	GloamKitLib::Say(Caster, EGloamCue::ThousandCuts, Feet(), 1.1f);
	return true;
}

float UGloamAllForOne::HoldCost(float DeltaTime)
{
	if (!bDances || bFree)
	{
		return 0.f;
	}
	// 20 Flow is what it takes to begin, with a lens in it more or less; the drain goes with that.
	const float Cost = Tune().Rest * NumbersNow().Mana / 20.f * DeltaTime;
	bEmpty = Hero()->GetMana() < Cost * 2.f;
	return Cost;
}

void UGloamAllForOne::Released()
{
	bLast = bDances;
	bDances = false;
}

void UGloamAllForOne::Dodged()
{
	bLast = false;                                             // whoever runs away has no last cut
	bDances = false;
}

float UGloamAllForOne::HarmShare() const
{
	return bDances ? 1.f - Tune().Growth : 1.f;
}

void UGloamAllForOne::Run(float DeltaTime)
{
	if (bLast)
	{
		LastCut();
		return;
	}
	if (!bDances)
	{
		return;
	}
	const FGloamWickWay W = Tune();
	Time += DeltaTime;
	Beat -= DeltaTime;
	if (Beat <= 0.f)
	{
		Beat = FMath::Max(Beat + W.Every, 0.f);
		Cut();
	}
	if (bDances && Lives() && Time >= W.Seconds * Long())
	{
		bDances = false;                                       // see IsDone: the button may stay down
		LastCut();
	}
}

void UGloamAllForOne::Cut()
{
	using namespace GloamWickPathsLocal;
	AGloamWizard* Me = Hero();
	const FVector From = Feet();
	AGloamCreature* Who = Prey.Get();
	if (!IsUp(Who))
	{
		// A fall carries him on, from rank 10.
		const float Range = NumbersNow().Range;
		Who = RankNow() >= 10 || Cuts == 0 ? Next(From, Range, [](const AGloamCreature*) { return false; }) : nullptr;
		Prey = Who;
		if (!Who)
		{
			bDances = false;
			return;
		}
	}
	++Cuts;
	const FVector Heart = GloamKitLib::FeetOf(Who);
	const FVector Out = WayTo(Heart, From, FVector::ForwardVector);
	FVector Spot = From;
	// Round and round, a sixth of the circle with every cut.
	if (GloamKitLib::PlaceBeside(Caster, Who, FRotator(0.f, 62.f, 0.f).RotateVector(Out), Spot))
	{
		Jump(Spot, Heart - Spot);
	}
	const FVector Look = WayTo(Spot, Heart, Me->GetAim());
	FGloamHit Hit = Due(Tune().Main);
	Hit.Origin = Spot;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		if (Between(From, Spot) > 20.f)
		{
			Fx->Beam(UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(Spot), 8.f, 0.16f, Shown(Hit));
		}
		Fx->Arc(Spot + FVector(0.0, 0.0, 60.0 + 14.0 * (Cuts % 4)), Look, 140.f, 150.f, 0.1f, Shown(Hit));
		Fx->Motes(EGloamMote::Ember, Spot + FVector(0.0, 0.0, 40.0), FVector::UpVector, 3, 160.f, 1.f, 0.8f);
	}
	GloamKitLib::Say(Caster, EGloamCue::KnifeCut, Spot, 0.95f + 0.02f * FMath::Min(Cuts, 28));
	if (Cuts % 8 == 1)
	{
		Act(EGloamAct::Flurry, 1.2f);
	}
	NoteSwing(Spot, Look, 140.f, 150.f);
	Strike(Who, Hit);
	if (Lives())
	{
		Buzz(0.22f, 0.05f);
		Me->KickCamera(Look, 0.08f);
	}
}

void UGloamAllForOne::LastCut()
{
	using namespace GloamWickPathsLocal;
	bLast = false;
	AGloamCreature* Who = Prey.Get();
	Prey.Reset();
	AGloamWizard* Me = Hero();
	if (!IsUp(Who) || Between(Feet(), Who->GetActorLocation()) > 320.f)
	{
		return;
	}
	const FGloamWickWay W = Tune();
	const FVector Heart = GloamKitLib::FeetOf(Who);
	const FVector Look = WayTo(Feet(), Heart, Me->GetAim());
	FGloamHit Hit = Due(W.Side * (bEmpty ? 2.f : 1.f));
	Hit.PushSpeed = 420.f;
	Hit.bStagger = true;
	Hit.Origin = Feet();
	Safe(0.12f);
	GloamKitLib::LookTo(Me, Look);
	Act(EGloamAct::CrossCut, 0.5f, 0.12f);
	ShowCut(GloamWickPathsLocal::ComboCuts - 1, Look, 190.f, 150.f, Shown(Hit), true);
	if (bEmpty || W.Radius > 0.f)
	{
		Flash(Heart, FMath::Max(W.Radius * Wide(), 120.f), Shown(Hit), bEmpty ? 1.5f : 0.9f);
	}
	if (W.Radius > 0.f)
	{
		Round(Heart, W.Radius * Wide(), Hit, 1.f, Who);
	}
	else
	{
		Strike(Who, Hit);
	}
	if (Lives())
	{
		Me->HitStop(bEmpty ? 0.05f : 0.03f, IsUp(Who) ? Who : nullptr);
		Me->KickCamera(Look, 0.5f);
		Buzz(0.7f, 0.14f);
	}
}

void UGloamAllForOne::Drop()
{
	bDances = false;
	bLast = false;
	Prey.Reset();
}

// ---------------------------------------------------------------- Short Fuse

bool UGloamShortFuse::Has(const AGloamCreature* Who) const
{
	return Lights.ContainsByPredicate([Who](const FLight& Each) { return Each.Who.Get() == Who; });
}

void UGloamShortFuse::Light(AGloamCreature* Who, const FVector& From, float Seconds, const TSharedPtr<FThrow>& By)
{
	const EGloamElement Glow = Due(1.f).Element;
	FLight& New = Lights.AddDefaulted_GetRef();
	New.Who = Who;
	New.At = GloamKitLib::FeetOf(Who);
	New.Left = Seconds;
	New.By = By;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Beam(From, UGloamSpellCaster::Raised(New.At), 6.f, 0.18f, Glow);
		New.Trail = Fx->Trail(UGloamSpellCaster::MoteOf(Glow), Who->GetRootComponent(), 12.f, 0.8f, GloamElementColour(Glow));
	}
}

bool UGloamShortFuse::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamCreature* First = GloamKitLib::Quarry(Caster, Numbers.Range, 70.f);
	if (!First)
	{
		return false;
	}
	const FGloamWickWay W = Tune();
	const FVector Heart = GloamKitLib::FeetOf(First);
	const FVector Hand = Hero()->HandAt(true);
	const TSharedPtr<FThrow> By = MakeShared<FThrow>();
	By->Hands = FMath::RoundToInt32(W.Third);
	By->bHeals = !Caster->IsEcho() && Caster->HasPower(EGloamPower::LongFuse);

	TArray<AGloamCreature*> Those = Within(Heart, FVector::ForwardVector, W.Reach * Wide(), 720.f);
	Those.Remove(First);
	Those.Insert(First, 0);
	int32 Spare = W.Count + FMath::Max(Lens().Extra, 0);
	const int32 Before = Lights.Num();
	for (AGloamCreature* Each : Those)
	{
		if (Spare > 0)
		{
			// One after the other, so that the bursts run through the crowd.
			Light(Each, Hand, W.Seconds + 0.05f * (Lights.Num() - Before), By);
			--Spare;
		}
	}
	// What is left over sits down beside the others: a single foe gets more than one.
	const int32 Most = FMath::RoundToInt32(W.Most);
	for (int32 Pass = 1; Pass < Most; ++Pass)
	{
		for (int32 Index = Before; Index < Lights.Num() && Spare > 0; ++Index, --Spare)
		{
			++Lights[Index].Stack;
		}
	}
	GloamKitLib::Say(Caster, EGloamCue::MarkSet, Heart, 1.25f);
	Buzz(0.3f, 0.1f);
	return true;
}

void UGloamShortFuse::HandOn(const FVector& At, const TSharedPtr<FThrow>& By)
{
	if (!By.IsValid() || By->Hands <= 0)
	{
		return;
	}
	if (AGloamCreature* Who = Next(At, 450.f, [this](const AGloamCreature* Each) { return Has(Each); }))
	{
		--By->Hands;
		Light(Who, UGloamSpellCaster::Raised(At), 0.6f, By);
	}
}

void UGloamShortFuse::Burst(const FLight& Which)
{
	const FGloamWickWay W = Tune();
	const float Radius = W.Radius * Wide();
	FGloamHit Hit = Due(W.Main * Which.Stack);
	Hit.PushSpeed = 120.f;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(UGloamSpellCaster::Raised(Which.At), 110.f + 25.f * Which.Stack, Hit.Element, 0.8f + 0.25f * Which.Stack);
		Fx->Ring(Which.At, Radius, 0.18f, Hit.Element);
	}
	GloamKitLib::Say(Caster, EGloamCue::MarkBurst, Which.At, FMath::FRandRange(1.25f, 1.5f));
	if (Which.By.IsValid() && Which.By->bHeals)
	{
		Which.By->bHeals = false;                              // Long Fuse, once for each cast
		Hero()->Heal(Hero()->GetMaxHealth() * 0.1f * Caster->PowerShare(EGloamPower::LongFuse));
	}
	AGloamCreature* Who = Which.Who.Get();
	Round(Which.At, Radius, Hit, W.Side, Who);
	if (!Lives())
	{
		return;
	}
	Buzz(0.35f, 0.07f);
	Hero()->Shake(0.12f);
	if (!GloamWickPathsLocal::IsUp(Who))
	{
		HandOn(Which.At, Which.By);
	}
}

void UGloamShortFuse::Run(float DeltaTime)
{
	UGloamFx* Fx = UGloamFx::Get(Caster);
	for (int32 Index = Lights.Num() - 1; Index >= 0; --Index)
	{
		if (!Lights.IsValidIndex(Index) || !Lives())
		{
			continue;
		}
		FLight& Each = Lights[Index];
		Each.Left -= DeltaTime;
		const AGloamCreature* Who = Each.Who.Get();
		const bool bUp = GloamWickPathsLocal::IsUp(Who);
		if (bUp)
		{
			Each.At = GloamKitLib::FeetOf(Who);
			Each.Pulse -= DeltaTime;
			if (Each.Pulse <= 0.f)
			{
				Each.Pulse = 0.4f;
				if (Fx)
				{
					Fx->Ring(Each.At, 55.f, 0.35f, EGloamElement::Ember);
				}
			}
			if (Each.Left > 0.f)
			{
				continue;
			}
		}
		const FLight Done = Each;
		Lights.RemoveAt(Index);
		if (Fx)
		{
			Fx->EndTrail(Done.Trail);
		}
		if (bUp)
		{
			Burst(Done);
		}
		else
		{
			HandOn(Done.At, Done.By);
		}
	}
}

void UGloamShortFuse::Drop()
{
	if (UGloamFx* Fx = Caster ? UGloamFx::Get(Caster) : nullptr)
	{
		for (const FLight& Each : Lights)
		{
			Fx->EndTrail(Each.Trail);
		}
	}
	Lights.Reset();
}

// ---------------------------------------------------------------- Slow Candle

float UGloamSlowCandle::ShareOf(const FCandle& Each) const
{
	const FGloamWickWay W = Tune();
	const float Whole = FMath::Max(Due(1.f).Amount, 0.01f);
	return FMath::Min(W.Main + W.Growth * Each.Gathered / Whole, W.Most);
}

void UGloamSlowCandle::Settle(FCandle& Each, AGloamCreature* Who, const FVector& From) const
{
	const EGloamElement Glow = Due(1.f).Element;
	UGloamFx* Fx = UGloamFx::Get(Caster);
	if (Fx)
	{
		Fx->EndTrail(Each.Trail);
	}
	Each.Trail = 0;
	Each.Who = Who;
	Each.At = GloamKitLib::FeetOf(Who);
	Each.Health = Who->GetHealth();
	if (Fx)
	{
		Fx->Beam(From, UGloamSpellCaster::Raised(Each.At), 8.f, 0.22f, Glow);
		Each.Trail = Fx->Trail(UGloamSpellCaster::MoteOf(Glow), Who->GetRootComponent(), 18.f, 1.f, GloamElementColour(Glow));
	}
}

bool UGloamSlowCandle::Go(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	if (Caster->IsEcho())
	{
		bTwice = Candles.Num() > 0;
		return true;
	}
	if (Candles.Num() > 0)
	{
		bSoon = true;                                          // only the console comes here
		return true;
	}
	AGloamCreature* First = GloamKitLib::Quarry(Caster, Numbers.Range, 70.f);
	if (!First)
	{
		return false;
	}
	const FGloamWickWay W = Tune();
	const FVector Hand = Hero()->HandAt(true);
	TArray<AGloamCreature*> Those;
	Those.Add(First);
	for (int32 More = FMath::Max(Lens().Extra, 0); More > 0; --More)
	{
		if (AGloamCreature* Other = Next(GloamKitLib::FeetOf(First), 650.f, [&Those](const AGloamCreature* Each) { return Those.Contains(Each); }))
		{
			Those.Add(Other);
		}
	}
	for (AGloamCreature* Each : Those)
	{
		Settle(Candles.AddDefaulted_GetRef(), Each, Hand);
	}
	Age = 0.f;
	Ends = W.Seconds * Long();
	bSoon = false;
	bTwice = false;
	bKept = IsKeptDown();
	bHeals = Caster->HasPower(EGloamPower::LongFuse);
	GloamKitLib::Say(Caster, EGloamCue::MarkSet, GloamKitLib::FeetOf(First), 0.85f);
	Buzz(0.3f, 0.1f);
	return true;
}

bool UGloamSlowCandle::Press()
{
	bSoon |= Candles.Num() > 0;
	return Candles.Num() > 0;
}

void UGloamSlowCandle::Run(float DeltaTime)
{
	using namespace GloamWickPathsLocal;
	if (Candles.Num() == 0)
	{
		return;
	}
	const FGloamWickWay W = Tune();
	Age += DeltaTime;
	bKept &= IsKeptDown();
	bool bAllFull = true;
	bool bWild = false;
	UGloamFx* Fx = UGloamFx::Get(Caster);
	for (FCandle& Each : Candles)
	{
		AGloamCreature* Who = Each.Who.Get();
		if (IsUp(Who))
		{
			Each.At = GloamKitLib::FeetOf(Who);
			Each.Gathered += FMath::Max(Each.Health - Who->GetHealth(), 0.f);
			Each.Health = Who->GetHealth();
		}
		else if (!Each.bWild)
		{
			// The last of his health counts, and then it looks for another one.
			Each.Gathered += Each.Health;
			Each.Health = 0.f;
			AGloamCreature* Other = Next(Each.At, 650.f, [this](const AGloamCreature* One)
			{
				return Candles.ContainsByPredicate([One](const FCandle& Known) { return Known.Who.Get() == One; });
			});
			if (Other)
			{
				Settle(Each, Other, UGloamSpellCaster::Raised(Each.At));
			}
			else
			{
				Each.bWild = true;
				Each.Who.Reset();
			}
		}
		bWild |= Each.bWild;

		const float Share = ShareOf(Each) / W.Most;
		if (Share >= 0.999f && !Each.bFull)
		{
			Each.bFull = true;                                 // as large as it gets: now it may be blown out
			Flash(Each.At, 120.f, EGloamElement::Ember, 0.8f);
			GloamKitLib::Say(Caster, EGloamCue::LampLit, Each.At, 1.5f);
			Buzz(0.5f, 0.12f);
		}
		bAllFull &= Each.bFull;
		Each.Pulse -= DeltaTime;
		if (Each.Pulse <= 0.f)
		{
			Each.Pulse = Each.bFull ? 0.16f : FMath::Lerp(0.6f, 0.3f, Share);
			if (Fx)
			{
				Fx->Ring(Each.At, 55.f + 75.f * Share, Each.Pulse + 0.05f, EGloamElement::Ember);
				Fx->Motes(EGloamMote::Ember, UGloamSpellCaster::Raised(Each.At), FVector::UpVector, 1 + FMath::RoundToInt32(5.f * Share), 130.f, 0.9f, 0.7f + 0.6f * Share);
			}
		}
	}
	const bool bByHand = Age >= W.Rest && (bSoon || (bKept && bAllFull));
	if (bByHand || bWild || Age >= Ends)
	{
		BlowOut();
	}
}

void UGloamSlowCandle::BlowOut()
{
	const TArray<FCandle> Those = MoveTemp(Candles);
	Candles.Reset();
	const bool bAgain = bTwice;
	bTwice = false;
	bSoon = false;
	bKept = false;
	for (const FCandle& Each : Those)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->EndTrail(Each.Trail);
		}
		if (!Lives())
		{
			continue;
		}
		if (bAgain)
		{
			const TWeakObjectPtr<UGloamSlowCandle> Weak(this);
			const FCandle Copy = Each;
			Caster->Later(0.3f, [Weak, Copy]()
			{
				if (UGloamSlowCandle* Self = Weak.Get())
				{
					Self->Burst(Copy, 1.f / 3.f);
				}
			});
		}
		Burst(Each, 1.f);
	}
}

void UGloamSlowCandle::Burst(const FCandle& Which, float Part)
{
	using namespace GloamWickPathsLocal;
	if (!Lives() || !Kit())
	{
		return;
	}
	AGloamWizard* Me = Hero();
	const FGloamWickWay W = Tune();
	const float Radius = W.Radius * Wide();
	const float Share = ShareOf(Which);
	AGloamCreature* Who = Which.Who.Get();
	const FVector At = IsUp(Who) ? GloamKitLib::FeetOf(Who) : Which.At;
	FGloamHit Hit = Due(Share * Part);
	Hit.Amount = FMath::Min(Hit.Amount, Caster->PowerDamage(MostBlow, Hit.Element));
	Hit.PushSpeed = 300.f;
	const float Size = FMath::Clamp(Share / W.Most, 0.f, 1.f) * Part;
	Flash(At, Radius, Hit.Element, 0.8f + 1.4f * Size);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		const FVector Chest = UGloamSpellCaster::Raised(At);
		Fx->Beam(Chest, Chest + FVector(0.0, 0.0, 300.0 + 350.0 * Size), 14.f + 20.f * Size, 0.3f, Hit.Element);
		Fx->Haze(Chest, 220.f, 0.6f);
	}
	GloamKitLib::Say(Caster, EGloamCue::MarkBurst, At, 1.15f - 0.25f * Size);
	if (bHeals)
	{
		bHeals = false;
		Me->Heal(Me->GetMaxHealth() * 0.1f * Caster->PowerShare(EGloamPower::LongFuse));
	}
	Round(At, Radius, Hit, W.Side, IsUp(Who) ? Who : nullptr);
	if (Lives())
	{
		Me->HitStop(0.03f + 0.03f * Size, IsUp(Who) ? Who : nullptr);
		Me->Shake(0.2f + 0.3f * Size);
		Buzz(0.5f + 0.4f * Size, 0.2f);
	}
}

void UGloamSlowCandle::Drop()
{
	if (UGloamFx* Fx = Caster ? UGloamFx::Get(Caster) : nullptr)
	{
		for (const FCandle& Each : Candles)
		{
			Fx->EndTrail(Each.Trail);
		}
	}
	Candles.Reset();
	bSoon = false;
	bKept = false;
	bTwice = false;
}
