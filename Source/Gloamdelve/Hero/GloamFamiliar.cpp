#include "Hero/GloamFamiliar.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "Gloamdelve.h"
#include "Hero/GloamTradeHands.h"
#include "GloamGameInstance.h"
#include "GloamAssets.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "Hero/GloamSpellCaster.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

namespace GloamFamiliar
{
	struct FForm
	{
		const TCHAR* Id;
		const TCHAR* Purpose;
		int32 Level;
		EGloamElement Element;
		EGloamCue Sound;
		float Recovery;
		float Flap;
	};
	static const FForm Forms[] = {
		{TEXT("Pip"), TEXT("Raises a ward below half health"), 1, EGloamElement::Force, EGloamCue::PipCall, 22.f, 15.f},
		{TEXT("Bracken"), TEXT("Roots a pursuing enemy"), 1, EGloamElement::Force, EGloamCue::BrackenCall, 7.f, 11.f},
		{TEXT("Cinder"), TEXT("Scorches a foe with a hot rivet"), 5, EGloamElement::Ember, EGloamCue::CinderCall, 3.8f, 21.f},
		{TEXT("Rill"), TEXT("Chills and weakens a foe"), 15, EGloamElement::Brine, EGloamCue::RillCall, 6.f, 9.f},
		{TEXT("Vesper"), TEXT("Jolts a foe and siphons health"), 30, EGloamElement::Volt, EGloamCue::VesperCall, 8.f, 13.f},
	};
	static_assert(UE_ARRAY_COUNT(Forms) == Rest);
	struct FCall
	{
		const TCHAR* Title;
		const TCHAR* Detail;
		int32 Targets;
		float Power;
		float Cooldown;
	};
	static constexpr FCall Calls[] = {
		{ TEXT("Harbor light"), TEXT("Raise a ward before the next hit"), 0, 0.f, 18.f },
		{ TEXT("Briar knot"), TEXT("Root up to four pursuers"), 4, 1.25f, 15.f },
		{ TEXT("Falling cinders"), TEXT("Scorch up to five foes with burning rivets"), 5, 1.95f, 13.f },
		{ TEXT("Breaking wave"), TEXT("Chill and weaken up to five foes"), 5, 1.40f, 16.f },
		{ TEXT("Live wire"), TEXT("Drain life from up to three foes"), 3, 1.75f, 17.f },
	};
	static_assert(UE_ARRAY_COUNT(Calls) == Rest);

	// One short mark per selected body. Keep the spaces between targets clear
	// for enemy warnings. Only Live wire actually draws a path across the room.
	// These colours belong to the animation. Forms still owns the hit element.
	template<typename TFx>
	static void CallMark(TFx& Fx, int32 Choice, int32 Index, const FVector& From, const FVector& At, float Body, double HalfHeight)
	{
		using E = EGloamElement;
		using M = EGloamMote;
		const FVector Up = FVector::UpVector;
		const FVector Feet(At.X, At.Y, FMath::Max(8., At.Z - HalfHeight + 8.));
		const float Radius = FMath::Clamp(Body + 34.f, 66.f, 166.f);
		const FVector Across = FRotator(0., GloamConst::CameraYaw + 90., 0.).Vector();
		switch (Choice)
		{
		case 0: // Harbor light. Two gold bands close around the hero above the expanding seal.
			Fx.Ring(Feet, 144.f, .47f, E::Radiance);
			for (int32 Side : {-1, 1})
			{
				const FVector Out = Across * double(Side);
				Fx.Arc(At, Out, 107.f, 177.f, .55f, E::Radiance);
				Fx.Motes(M::Glint, Feet + Out * 78., Up, 5, 255.f, .18f, .86f, FLinearColor(1.f,.56f,.12f));
			}
			break;
		case 1: // Briar knot. Opposing shoots curl in at the ankles.
			for (int32 Side : {-1, 1})
			{
				const FVector Out = Across * double(Side);
				const FVector Stem = Feet + Up * (24. + Side * 11.);
				Fx.Arc(Stem, Out, Radius, 204.f, .52f, E::Wind);
				Fx.Motes(M::Leaf, Stem + Out * (Radius * .78), Up - Out * .7, 4, 250.f, .24f, .95f, FLinearColor(.26f,.85f,.16f));
			}
			break;
		case 2: // Falling cinders. Slanted, parallel streaks with a spray back off the impact.
		{
			const FVector Above = At + Up * (145. + 12. * (Index % 3)) - Across * 76.;
			Fx.Beam(Above, At, 8.f, .19f + .02f * Index, E::Ember);
			Fx.Motes(M::Coal, Above, At - Above, 4, 570.f, .08f, 1.1f, FLinearColor(.83f,.21f,.04f));
			Fx.Motes(M::Spark, At, Up, 8, 300.f, .81f, .9f, FLinearColor(1.f,.32f,.04f));
			break;
		}
		case 3: // Breaking wave. A widening ripple and a crest of spray that freezes in the air.
			Fx.Ring(Feet, Radius * 1.45f, .38f, E::Brine);
			Fx.Motes(M::Splash, Feet, Up, 12, 450.f, .41f, 1.3f, FLinearColor(.14f,.74f,1.f));
			Fx.Motes(M::Frost, At, Up, 6, 150.f, .85f, .88f, FLinearColor(.61f,.94f,1.f));
			break;
		case 4: // Live wire. Each segment begins at the previous target.
			Fx.Beam(From, At, 5.f, .18f + .035f * Index, E::Volt);
			Fx.Motes(M::Spark, At, Up, 7, 235.f, .72f, .85f, FLinearColor(.68f,.44f,1.f));
			break;
		}
	}

	FString CallName(const FGloamHeroSave& Save)
	{
		const int32 Choice = Active(Save);
		return Choice == Rest ? FString() : FString(Calls[Choice].Title);
	}

	FString CallDetail(const FGloamHeroSave& Save)
	{
		const int32 Choice = Active(Save);
		return Choice == Rest ? FString() : FString(Calls[Choice].Detail);
	}

	bool FSignal::Step(bool bPressed, bool bDown, bool bFree, float Delta)
	{
		if (!bFree || !bDown) { Held = 0.f; bArmed = false; return false; }
		if (bPressed) { Held = 0.f; bArmed = true; }
		if (!bArmed) { return false; }
		Held += FMath::Clamp(Delta,0.f,.10f);
		if (Held < SignalTime) { return false; }
		Held = 0.f;
		bArmed = false;
		return true;
	}
	int32 Active(const FGloamHeroSave& Save)
	{
		const int32 I = Save.Familiar;
		return I == Rest ? Rest : I >= 0 && I < Rest && Save.Level >= Forms[I].Level ? I : 0;
	}
	int32 Rank(int32 Level) { return 1 + FMath::Clamp(Level / 25, 0, 8); }
	static bool Advance(FGloamHeroSave& Save, int32 By)
	{
		int32 Next = Active(Save);
		do { Next = (Next + By + Rest + 1) % (Rest + 1); }
		while (Next != Rest && Save.Level < Forms[Next].Level);
		Save.Familiar = Next;
		return true;
	}
	bool Cycle(FGloamHeroSave& Save) { return Advance(Save, 1); }
	bool Previous(FGloamHeroSave& Save) { return Advance(Save, -1); }
	FString Name(const FGloamHeroSave& Save)
	{
		const int32 I = Active(Save);
		return I == Rest ? TEXT("Familiar resting") : FString::Printf(TEXT("%s   /   Bond %d"), Forms[I].Id, Rank(Save.Level));
	}
	FString Detail(const FGloamHeroSave& Save)
	{
		const int32 I = Active(Save);
		return I == Rest ? FString(TEXT("Call Pip to follow you")) : FString(Forms[I].Purpose);
	}
	FName Icon(const FGloamHeroSave& Save)
	{
		const int32 I = Active(Save);
		return I == Rest ? FName(TEXT("T_Tab_Bell")) : FName(*(FString(TEXT("T_Familiar_")) + Forms[I].Id));
	}
}

void UGloamFamiliar::Dress(int32 Choice)
{
	if (Choice == GloamFamiliar::Rest) { SetVisibility(false,true); Shown = Choice; return; }
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (!Assets) { return; }
	const FString Name = FString(TEXT("SM_Familiar_")) + GloamFamiliar::Forms[Choice].Id;
	auto Make = [this,Assets](TObjectPtr<UStaticMeshComponent>& Part, const FString& Mesh)
	{
		if (!Part)
		{
			Part = NewObject<UStaticMeshComponent>(GetOwner());
			Part->SetupAttachment(this);
			Part->SetCastShadow(false);
			Assets->Dress(Part,FName(*Mesh));
			Part->RegisterComponent();
		}
		else { Assets->Dress(Part,FName(*Mesh)); }
	};
	Make(Shape,Name);
	Make(LeftWing,Name+TEXT("Wing"));
	Make(RightWing,Name+TEXT("Wing"));
	LeftWing->SetRelativeLocation(FVector(0,-9,3));
	RightWing->SetRelativeLocation(FVector(0,9,3));
	RightWing->SetRelativeScale3D(FVector(1,-1,1));
	Shown = Choice;
	SetVisibility(true,true);
	Position = GetOwner()->GetActorLocation();
	Dive = 0.f;
	RestLeft = FMath::Max(RestLeft, 1.2f);
}

void UGloamFamiliar::Follow(AGloamWizard& Me, const UGloamHero* Hero, float Delta, bool bCanAct)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(&Me);
	const int32 Choice = Hero && Me.IsUp() && Mode && Mode->IsFloorReady() ? GloamFamiliar::Active(Hero->Data()) : GloamFamiliar::Rest;
	if (Hero && OwnerId != Hero->Data().Id) { OwnerId = Hero->Data().Id; Shown = INDEX_NONE; RestLeft = 0.f; CallLeft = 0.f; Signal = {}; }
	CallLeft = FMath::Max(0.f,CallLeft-Delta);
	if (Choice != Shown) { Signal = {}; Dress(Choice); }
	if (!Hero || Choice != Shown || Shown == GloamFamiliar::Rest) { return; }

	const auto& Form = GloamFamiliar::Forms[Choice];
	Clock = FMath::Fmod(Clock + Delta, 200.f * PI);
	RestLeft = FMath::Max(RestLeft - Delta,0.f);
	Dive = FMath::Max(0.f,Dive - Delta * 2.6f);
	const FVector Origin = Me.GetActorLocation();
	const FVector Heading = Me.GetVelocity().SizeSquared2D() > 10000. ? Me.GetVelocity().GetSafeNormal2D() : Me.GetAim().GetSafeNormal2D();
	const FVector Side(-Heading.Y,Heading.X,0);
	FVector Goal = Origin - Heading * 88. + Side * (75. + 17.*FMath::Sin(Clock*1.2f));
	Goal.Z += 49. + 12. * FMath::Sin(Clock*3.f);
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(FamiliarFlight),false,&Me);
	FHitResult Wall;
	if (GetWorld()->LineTraceSingleByObjectType(Wall,Origin,Goal,FCollisionObjectQueryParams(ECC_WorldStatic),Query))
	{
		Goal = Origin + FVector(0,0,91);
	}
	const float Lunge = FMath::Sin(Dive*PI);
	if (Dive > 0.f) { Goal += (Target-Goal).GetClampedToMaxSize(170.) * (.55f*Lunge); }
	if (FVector::DistSquared(Goal, Position) > 520.*520.) { Position = Goal; }
	Position = FMath::VInterpTo(Position,Goal,Delta,8.f);
	const float Flap = FMath::Sin(Clock * Form.Flap);
	const FRotator Look = (Dive > 0.f ? (Target-Position) : Heading).Rotation();
	const float Bank = FMath::Clamp(float(FVector::DotProduct(Goal-Position,Side)) * .18f,-20.f,20.f);
	const FRotator Facing = FMath::RInterpTo(GetComponentRotation(),FRotator(Flap*3.f-Lunge*18.f,Look.Yaw,Bank),Delta,10.f);
	SetWorldLocationAndRotation(Position,Facing);
	LeftWing->SetRelativeRotation(FRotator(0,0,16.f+Flap*36.f));
	RightWing->SetRelativeRotation(FRotator(0,0,-16.f-Flap*36.f));
	if (bCanAct && !Mode->IsAtMooring() && RestLeft <= 0.f) { Help(Me,*Hero); }
}

void UGloamFamiliar::Input(AGloamWizard& Me, bool bPressed, bool bDown, bool bFree, float Delta)
{
	if (LastUseFrame + 1 != GFrameCounter) { Signal = {}; }
	LastUseFrame = GFrameCounter;
	if (!bDown || (!bPressed && !Signal.bArmed)) { Signal = {}; return; }
	const auto* Mode = AGloamGameMode::Get(&Me);
	const auto* Hands = UGloamTradeHands::Get(&Me);
	FText Prompt;
	const bool bCan = bFree && CallLeft <= 0.f && Shown >= 0 && Shown < GloamFamiliar::Rest &&
		Mode && Mode->IsFloorReady() && !Mode->IsAtMooring() && Me.IsUp() &&
		Me.GetCaster() && Me.GetCaster()->InFight() && (!Hands || !Hands->IsWorking()) && !Mode->GetInteractPrompt(&Me,Prompt);
	if (!Signal.Step(bPressed,bDown,bCan,Delta)) { return; }
	const auto* Hero = UGloamGameInstance::HeroOf(&Me);
	if (Hero && Hero->Data().Id == OwnerId && Shown == GloamFamiliar::Active(Hero->Data())) { Rally(Me,*Hero); }
}

bool UGloamFamiliar::Rally(AGloamWizard& Me, const UGloamHero& Hero)
{
	UGloamSpellCaster* Caster = Me.GetCaster();
	if (!Caster || Shown < 0 || Shown >= GloamFamiliar::Rest) { return false; }
	const auto& Call = GloamFamiliar::Calls[Shown];
	const auto& Form = GloamFamiliar::Forms[Shown];
	const FVector Origin = Me.GetActorLocation();
	const float RankBonus = float(GloamFamiliar::Rank(Hero.Data().Level)-1);
	const float Scale = Hero.Sheet().CompanionScale;
	TArray<AGloamFoe*> Foes;
	if (Call.Targets)
	{
		TArray<AGloamCreature*> Near;
		Caster->Gather(Origin,1150.f,Near);
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(FamiliarCall),false,&Me);
		for (AGloamCreature* Thing : Near)
		{
			auto* Foe = Cast<AGloamFoe>(Thing);
			if (!IsValid(Foe) || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsUnaware() || !Foe->MayBeLocked()) { continue; }
			const FVector Point = Foe->GetActorLocation();
			if (FMath::Abs(Point.Z-Origin.Z)>180. || GetWorld()->LineTraceTestByObjectType(Origin,Point,FCollisionObjectQueryParams(ECC_WorldStatic),Query)) { continue; }
			Foes.AddUnique(Foe);
		}
		if (Foes.IsEmpty()) { return false; }
		const auto Score = [&](const AGloamFoe& Foe)
		{
			return &Foe == Me.GetLocked() ? -1. : FVector::DistSquared2D(Origin,Foe.GetActorLocation());
		};
		Foes.StableSort([&](const AGloamFoe& A, const AGloamFoe& B) { return Score(A)<Score(B); });
	}

	// One clock belongs to the hero, so changing familiars cannot reset it.
	CallSpan = Call.Cooldown * (1.f-.025f*RankBonus);
	CallLeft = CallSpan;
	RestLeft = FMath::Max(RestLeft,1.25f);
	Target = Foes.IsEmpty() ? Origin : Foes[0]->GetActorLocation();
	Dive = 1.f;
	UGloamFx* Fx = UGloamFx::Get(&Me);
	if (Fx)
	{
		Fx->Cue(Form.Sound,Position,1.12f);
		const auto Glow = Shown == 0 ? EGloamElement::Radiance : Shown == 1 ? EGloamElement::Wind : Form.Element;
		Fx->Motes(EGloamMote::Glint,Position,FVector::UpVector,5,180.f,.7f,.8f,GloamElementColour(Glow));
	}
	if (Shown == 0)
	{
		Me.Shield(Me.GetMaxHealth()*FMath::Min(.45f,(.16f+.008f*RankBonus)*Scale));
		if (Fx) { GloamFamiliar::CallMark(*Fx,Shown,0,Position,Origin,Me.GetSimpleCollisionRadius(),Me.GetSimpleCollisionHalfHeight()); }
	}
	FGloamCredit Credit(Caster,EGloamSpell::None);
	const float Power = Caster->PowerDamage(Call.Power * (1.f+.065f*RankBonus),Form.Element) * Scale;
	int32 Hits = 0;
	FVector Last = Position;
	FVector LastHit = Position;
	for (int32 N=0; N<FMath::Min(Call.Targets,Foes.Num()); ++N)
	{
		AGloamFoe* Foe = Foes[N];
		if (!IsValid(Foe) || !Foe->IsUp() || !Me.IsUp()) { continue; }
		const FVector There = Foe->GetActorLocation();
		if (Fx)
		{
			GloamFamiliar::CallMark(*Fx,Shown,N,Last,There,Foe->GetSimpleCollisionRadius(),Foe->GetSimpleCollisionHalfHeight());
		}
		if (Shown == 1) { Foe->Root(1.65f+.08f*RankBonus); }
		if (Shown == 3) { Foe->Weaken(.22f,3.25f); }
		FGloamHit Hit;
		Hit.Origin=Position;
		Hit.Element=Form.Element;
		Hit.Amount=Power;
		if (Foe->TakeHit(Hit,&Me)>0.f) { ++Hits; LastHit=There; }
		Last=There;
	}
	if (Shown == 4 && Hits && Me.IsUp())
	{
		Me.Heal(Me.GetMaxHealth()*FMath::Min(.19f,.035f*Scale*Hits));
		if (Fx)
		{
			// The return stroke outlasts the bolt. A blocked final link cannot feed it.
			Fx->Beam(LastHit,Origin,4.f,.39f,EGloamElement::Wind);
			Fx->Motes(EGloamMote::Glint,Origin,FVector::UpVector,6,195.f,.54f,.85f,FLinearColor(.17f,1.f,.53f));
		}
	}
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(),TEXT("GloamTraceCasts")))
	{
		UE_LOG(LogGloam,Display,TEXT("RALLY %s %s targets %d hits %d ward %.2f cooldown %.2f"),Form.Id,Call.Title,FMath::Min(Call.Targets,Foes.Num()),Hits,Me.GetWard(),CallSpan);
	}
#endif
	return true;
}

void UGloamFamiliar::Help(AGloamWizard& Me, const UGloamHero& Hero)
{
	RestLeft = .25f;
	UGloamSpellCaster* Caster = Me.GetCaster();
	if (!Caster || (Shown == 0 && (Me.HealthFraction() >= .5f || Me.GetWard() > 0.f))) { return; }
	const auto& Form = GloamFamiliar::Forms[Shown];
	const FVector At = Me.GetActorLocation();
	TArray<AGloamCreature*> Nearby;
	Caster->Gather(At,1050.f,Nearby);
	AGloamFoe* Foe = nullptr;
	double Best = 1050.*1050.;
	for (AGloamCreature* Other : Nearby)
	{
		AGloamFoe* Candidate = Cast<AGloamFoe>(Other);
		if (!Candidate || !Candidate->IsUp() || !Candidate->IsAwake() || Candidate->IsUnaware() || !Candidate->MayBeLocked()) { continue; }
		const FVector There = Candidate->GetActorLocation();
		const double Score = Candidate == Me.GetLocked() ? -1. : FVector::DistSquared2D(At,There);
		if (Score >= Best || FMath::Abs(At.Z-There.Z) > 180.) { continue; }
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(FamiliarSight),false,&Me);
		if (GetWorld()->LineTraceTestByObjectType(At,There,FCollisionObjectQueryParams(ECC_WorldStatic),Query)) { continue; }
		Foe = Candidate;
		Best = Score;
	}
	if (!Foe) { return; }
	const float Bond = float(GloamFamiliar::Rank(Hero.Data().Level)-1);
	RestLeft = Form.Recovery * (1.f-.03f*Bond);
	Dive = 1.f;
	Target = Shown == 0 ? At : Foe->GetActorLocation();
	if (UGloamFx* Fx = UGloamFx::Get(&Me))
	{
		Fx->Cue(Form.Sound,Position,1.f+.014f*Bond);
		Fx->Beam(Position,Target,3.f,.14f,Form.Element);
		Fx->Ring(Target - FVector(0,0,65),94.f,.3f,Form.Element);
		Fx->Sparks(Position,(Target-Position).GetSafeNormal(),7,Form.Element);
	}
	if (Shown == 0) { Me.Shield(Me.GetMaxHealth() * FMath::Min(.45f,(.09f+.006f*Bond)*Hero.Sheet().CompanionScale)); return; }
	if (Shown == 1) { Foe->Root(1.45f+.08f*Bond); }
	if (Shown == 3) { Foe->Weaken(.16f,2.5f); }
	FGloamCredit Credit(Caster, EGloamSpell::None);
	FGloamHit Hit;
	Hit.Origin = Position;
	Hit.Element = Form.Element;
	Hit.Amount = Caster->PowerDamage((Shown==2 ? 1.25f : .72f) * (1.f+.08f*Bond),Form.Element) * Hero.Sheet().CompanionScale;
	const bool bSiphon = Shown == 4;
	if (Foe->TakeHit(Hit,&Me) > 0.f && bSiphon && IsValid(&Me) && Me.IsUp()) { Me.Heal(Me.GetMaxHealth()*FMath::Min(.15f,(.025f+.002f*Bond)*Hero.Sheet().CompanionScale)); }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFamiliarMarks, "Gloamdelve.Vigil.FamiliarMarks", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamFamiliarMarks::RunTest(const FString& Parameters)
{
	using namespace GloamFamiliar;
	// Record the same requests the renderer gets, including at the target cap.
	struct FRecorder
	{
		int32 Bands = 0, Rings = 0, Drops = 0, Links = 0, Particles = 0;
		bool bBounds = true;
		void Arc(const FVector& At, const FVector&, float Radius, float, float, EGloamElement Element)
		{
			++Bands;
			bBounds &= At.Z >= 8. && Radius <= 166.f && (Element == EGloamElement::Radiance || Element == EGloamElement::Wind);
		}
		void Ring(const FVector& At, float Radius, float, EGloamElement)
		{
			++Rings;
			bBounds &= At.Z >= 8. && Radius < 245.f;
		}
		void Beam(const FVector& From, const FVector& To, float, float, EGloamElement Element)
		{
			if (Element == EGloamElement::Volt) { ++Links; }
			else
			{
				++Drops;
				bBounds &= Element == EGloamElement::Ember && From.Z > To.Z && FVector::Dist(From,To) < 200.;
			}
		}
		void Motes(EGloamMote, const FVector&, const FVector&, int32 Count, float, float, float, const FLinearColor&)
		{
			Particles += Count;
		}
	};
	for (int32 Choice = 0; Choice <= Rest; ++Choice)
	{
		FRecorder Fx;
		const int32 Count = Choice == Rest ? 1 : FMath::Max(1, Calls[Choice].Targets);
		for (int32 N = 0; N < Count; ++N)
		{
			CallMark(Fx, Choice, N, FVector(900,0,100), FVector(0,0,70), N == 0 ? 220.f : 24.f, 78.);
		}
		TestTrue(TEXT("Marks fit the body and stay within the particle budget"), Fx.bBounds && Fx.Particles <= 90);
		TestEqual(TEXT("Only Vesper links distant targets"), Fx.Links, Choice == 4 ? Count : 0);
		TestEqual(TEXT("Cinder strikes downward once per foe"), Fx.Drops, Choice == 2 ? Count : 0);
		TestEqual(TEXT("Pip and Bracken bind from both sides"), Fx.Bands, Choice <= 1 ? Count * 2 : 0);
		TestEqual(TEXT("Pip and Rill leave a ripple"), Fx.Rings, Choice == 0 || Choice == 3 ? Count : 0);
		TestEqual(TEXT("Only active pets shed particles"), Fx.Particles > 0, Choice != Rest);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFamiliarCycle, "Gloamdelve.Vigil.Familiars", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamFamiliarCycle::RunTest(const FString& Parameters)
{
	using namespace GloamFamiliar;
	FGloamHeroSave Save;
	TestEqual(TEXT("Pip joins old and new heroes"), Active(Save),0);
	for (int32 Level : {1,4,5,14,15,29,30,100,200,900})
	{
		Save.Level=Level;
		Save.Familiar=0;
		TSet<int32> Seen;
		for (int32 Step=0; Step<=Rest; ++Step)
		{
			const int32 Choice = Active(Save);
			Seen.Add(Choice);
			Cycle(Save);
			Previous(Save);
			TestEqual(TEXT("Left reverses right through unlocked choices"), Active(Save), Choice);
			Cycle(Save);
		}
		TestTrue(TEXT("May travel alone"),Seen.Contains(Rest));
		for (int32 I=0; I<Rest; ++I) { TestEqual(TEXT("Each unlocked familiar is offered"),Seen.Contains(I),Level>=Forms[I].Level); }
	}
	Save.Familiar=255;
	TestEqual(TEXT("Invalid form repairs"),Active(Save),0);
	TestEqual(TEXT("Bond caps at nine"),Rank(900),9);
	TSet<FString> Names;
	for (int32 Choice=0; Choice<Rest; ++Choice)
	{
		Save.Level=200;
		Save.Familiar=static_cast<uint8>(Choice);
		Names.Add(CallName(Save));
		TestFalse(TEXT("Call effect described"),CallDetail(Save).IsEmpty());
		TestTrue(TEXT("Bounded cooldown and targets"), Calls[Choice].Cooldown >= 10.f && Calls[Choice].Targets <= 5);
	}
	TestEqual(TEXT("Each active familiar has a command"),Names.Num(),Rest);
	for (const int32 Rate : {10,15,20,30,45,60,90,120,240})
	{
		FSignal Signal;
		const float Delta = 1.f / Rate;
		int32 Casts = 0;
		for (int32 Frame=0; Frame<Rate*3; ++Frame)
		{
			if (Signal.Step(Frame==0,true,true,Delta))
			{
				Casts++;
				TestTrue(TEXT("Enough time to use an object before the signal"),(Frame+1)*Delta >= SignalTime-.001f);
			}
		}
		TestEqual(TEXT("No repeat while the button stays down"),Casts,1);
		TestFalse(TEXT("A released tap never calls"),Signal.Step(true,false,true,.6f));
		TestFalse(TEXT("A stutter cannot turn a tap into a hold"),Signal.Step(true,true,true,.8f));
		for (int32 Frame=0; Frame<Rate; ++Frame)
		{
			if (Signal.Step(false,true,Frame>1,Delta)) { AddError(TEXT("Interaction stole a call")); return false; }
		}
		TestFalse(TEXT("Returning from a menu requires a new press"),Signal.bArmed);
	}
	return true;
}
#endif
