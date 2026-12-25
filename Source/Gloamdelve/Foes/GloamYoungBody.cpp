// The body, the blows and the skills of a raised animal (6-F3). Its shapes are those of the foe it comes from, smaller while it is
// young and in its own colour. What each kind can do stands in Rules/GloamYoungRows.cpp.
#include "Foes/GloamYoungBody.h"

#include "Foes/GloamBrain.h"
#include "Foes/GloamCompanionKeeper.h"
#include "Foes/GloamCompanionThings.h"
#include "Foes/GloamFoeTools.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamReactions.h"
#include "World/GloamGround.h"

#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

#define LOCTEXT_NAMESPACE "GloamYoungBody"

namespace GloamYoungBodyLocal
{
	constexpr float BroadEvery = 16.f;
	constexpr float WarmEvery = 5.f;
	constexpr float WarmShare = 0.01f;
	constexpr float RushPace = 1250.f;         // cm/s
	constexpr float LoudSeconds = 2.f;
	constexpr int32 SpringEvery = 5;

	FGloamYoungOne One;
	FGloamCompanionRow Shown;
	bool bWritten = false;

	FText T(const FString& Word) { return FText::FromString(Word); }

	void Write(const FGloamYoungOne& Now)
	{
		const GloamYoung::FKind* Found = GloamYoung::Kind(Now.Kind);
		const GloamYoung::FKind& Kin = Found ? *Found : GloamYoung::Kinds()[0];
		const GloamYoung::FPower Power = GloamYoung::Power(Now);
		Shown.Who = EGloamCompanion::Young;
		Shown.bAnimal = true;
		Shown.Name = Shown.Short = T(Now.Name);
		Shown.Trade = GloamYoung::Describe(Now);
		Shown.Story = Kin.Story;
		Shown.MeetWhere = LOCTEXT("Where", "Now and then something small sits on a floor where nobody would look for it. With a kennel at the harbor you can take it home, as an egg or by the hand.");
		Shown.Health = Power.Health;
		Shown.Blow = Power.Blow;
		Shown.Every = Power.Every;
		Shown.Reach = Kin.Reach;
		Shown.Element = Power.Element;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Shown.Skills[Index].Name = Kin.Skills[Index].Name;
			Shown.Skills[Index].Blurb = Kin.Skills[Index].Blurb;
			Shown.Skills[Index].Every = Kin.Skills[Index].Every;
		}
		// These four they all share. What only this one likes comes from GloamTrust::Temper.
		const auto Mind = [](int32 Index, EGloamCompanionLikes What, float By, const FText& Words)
		{
			Shown.Likes[Index].What = What;
			Shown.Likes[Index].By = By;
			Shown.Likes[Index].Words = Words;
		};
		Mind(0, EGloamCompanionLikes::LongStreak, 2.f, LOCTEXT("LikeStreak", "ten foes down without a pause"));
		Mind(1, EGloamCompanionLikes::Secret, 2.f, LOCTEXT("LikeSecret", "hidden ways"));
		Mind(2, EGloamCompanionLikes::LeftDown, -2.f, LOCTEXT("LikeLeft", "being left lying"));
		Mind(3, EGloamCompanionLikes::ManyTonics, -1.f, LOCTEXT("LikeTonics", "the smell of a third tonic"));
		Shown.GiftName = LOCTEXT("GiftName", "its first tooth");
		Shown.Gift = LOCTEXT("Gift", "Its young have a trait of their own twice as often.");
		bWritten = true;
	}

	const FGloamCompanionRow& Get()
	{
		if (!bWritten)
		{
			FGloamYoungOne Nobody;
			Nobody.Kind = GloamYoung::Kinds()[0].Id;
			Nobody.Colour = GloamYoung::Colours()[0].Id;
			Nobody.Name = GloamYoung::NameList()[0];
			Write(Nobody);
		}
		return Shown;
	}

	using FLines = TArray<FText>;
	const FLines& Lines(EGloamCompanionTalk When)
	{
		// Nobody hears an animal speak. Somebody writes down what it does.
		static const FLines All[] = {
			{ LOCTEXT("Met1", "(Smells your hand. Sits down on your foot.)"), LOCTEXT("Met2", "(Looks at the kennel. Looks at you. Chooses you.)") },
			{ LOCTEXT("Comes1", "(Is at the hatch before you are.)"), LOCTEXT("Comes2", "(Turns round twice and comes along.)"), LOCTEXT("Comes3", "(Has been waiting for this since breakfast.)") },
			{ LOCTEXT("Stays1", "(Lies down where you will have to step over it later.)"), LOCTEXT("Stays2", "(Watches you go until there is nothing left to watch.)") },
			{ LOCTEXT("Leaves1", "(Goes home by itself. It knows the way.)") },
			{ LOCTEXT("Floor1", "(Smells the air and thinks about it.)"), LOCTEXT("Floor2", "(Walks ahead three steps and waits.)"), LOCTEXT("Floor3", "(Has heard something. It was you.)"), LOCTEXT("Floor4", "(Puts one foot on the new floor, then all the others.)") },
			{ LOCTEXT("Boss1", "(Makes itself big. It is not very big.)"), LOCTEXT("Boss2", "(Stands behind you, but it does stand.)") },
			{ LOCTEXT("Quiet1", "(Turns a stone over, looks under it, turns it back.)"), LOCTEXT("Quiet2", "(Has fallen asleep on its feet.)"), LOCTEXT("Quiet3", "(Follows its own shadow for a while.)") },
			{ LOCTEXT("Liked1", "(Bumps its head against your knee.)"), LOCTEXT("Liked2", "(Hops. Then looks round whether anybody saw.)"), LOCTEXT("Liked3", "(Brings you a pebble. It is a good pebble.)") },
			{ LOCTEXT("Disliked1", "(Turns its back on you, but stays close.)"), LOCTEXT("Disliked2", "(Goes and stands further off than it needs to.)") },
			{ LOCTEXT("Two1", "(Stands taller than yesterday. It has noticed too.)") },
			{ LOCTEXT("Three1", "(Is grown. It does not know what to do with its feet yet.)") },
			{ LOCTEXT("Keep1", "(Puts something small into your hand. It is a tooth. It is proud of it.)") },
			{ LOCTEXT("Down1", "(Lies down and keeps its eyes on you.)"), LOCTEXT("Down2", "(Makes itself very small.)") },
			{ LOCTEXT("Up1", "(Shakes itself and is offended at the floor.)"), LOCTEXT("Up2", "(Is up again. Pretends it was looking for something.)") },
			{ LOCTEXT("Low1", "(Pushes itself between you and all of them.)"), LOCTEXT("Low2", "(Pulls at your sleeve, away from here.)") },
		};
		static_assert(UE_ARRAY_COUNT(All) == static_cast<int32>(EGloamCompanionTalk::Count), "Lines for each occasion");
		return All[When < EGloamCompanionTalk::Count ? static_cast<int32>(When) : 0];
	}

	// Two more of each kind, for a floor and for a quiet moment.
	const FLines* OfKind(EGloamCompanionTalk When)
	{
		if (When != EGloamCompanionTalk::Floor && When != EGloamCompanionTalk::Quiet) { return nullptr; }
		static const TMap<FName, FLines> All = {
			{ TEXT("Hound"), { LOCTEXT("Hound1", "(Has a scent. Has another scent. Cannot decide.)"), LOCTEXT("Hound2", "(Digs a hole in the wrong place and is happy with it.)") } },
			{ TEXT("Crab"), { LOCTEXT("Crab1", "(Goes past you sideways, politely.)"), LOCTEXT("Crab2", "(Polishes the glass of its lamp with one claw.)") } },
			{ TEXT("Jelly"), { LOCTEXT("Jelly1", "(Hangs in the air and hums on one note.)"), LOCTEXT("Jelly2", "(Has caught a leaf in its threads and will not give it back.)") } },
			{ TEXT("Boar"), { LOCTEXT("Boar1", "(Puts its shoulder against the wall, to see who is stronger.)"), LOCTEXT("Boar2", "(Sheds a little rust. Looks at it. Eats it.)") } },
			{ TEXT("Owl"), { LOCTEXT("Owl1", "(Turns its head all the way round. Nothing. Turns it back.)"), LOCTEXT("Owl2", "(Counts the lamps down here and is not satisfied.)") } },
			{ TEXT("Eel"), { LOCTEXT("Eel1", "(Lies in a puddle that was not there before.)"), LOCTEXT("Eel2", "(Crackles in its sleep. The lamp flickers with it.)") } },
			{ TEXT("Ray"), { LOCTEXT("Ray1", "(Writes something in the air with its tail. Crosses it out.)"), LOCTEXT("Ray2", "(Glides once round the room, very close to the wall.)") } },
			{ TEXT("Moth"), { LOCTEXT("Moth1", "(Sits on your lamp. It has gone darker by a moth.)"), LOCTEXT("Moth2", "(Flies into the same pillar twice.)") } },
		};
		return All.Find(One.Kind);
	}
}

// ---------------------------------------------------------------- Which one it is

bool GloamYoungBody::Refresh(const FGloamHeroSave& Hero)
{
	const FGloamYoungOne* Now = GloamYoung::Along(Hero);
	if (!Now || !GloamYoung::Kind(Now->Kind) || Now->EggFloors > 0) { return false; }
	GloamYoungBodyLocal::One = *Now;
	GloamYoungBodyLocal::Write(*Now);
	return true;
}

bool GloamYoungBody::Refresh(const UObject* WorldContext)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(WorldContext);
	return Hero && Refresh(Hero->Data());
}

const FGloamYoungOne& GloamYoungBody::Along() { return GloamYoungBodyLocal::One; }
const FGloamCompanionRow& GloamYoungBody::Row() { return GloamYoungBodyLocal::Get(); }

float GloamYoungBody::HalfHeight()
{
	const GloamYoung::FKind* Kin = GloamYoung::Kind(GloamYoungBodyLocal::One.Kind);
	return (Kin ? Kin->BodyHalf : 44.f) * GloamYoung::SizeOf(GloamYoungBodyLocal::One);
}

int32 GloamYoungBody::SkillsOpen(const FGloamHeroSave& Hero)
{
	const FGloamYoungOne* Now = GloamYoung::Along(Hero);
	return Now ? FMath::Clamp(GloamYoung::StageOf(*Now), 1, 3) : 1;
}

int32 GloamYoungBody::LineCount(EGloamCompanionTalk When)
{
	const TArray<FText>* Own = GloamYoungBodyLocal::OfKind(When);
	return GloamYoungBodyLocal::Lines(When).Num() + (Own ? Own->Num() : 0);
}

FText GloamYoungBody::Line(EGloamCompanionTalk When, int32 Pick)
{
	const TArray<FText>& All = GloamYoungBodyLocal::Lines(When);
	const int32 Count = LineCount(When);
	const int32 At = ((Pick % Count) + Count) % Count;
	return At < All.Num() ? All[At] : (*GloamYoungBodyLocal::OfKind(When))[At - All.Num()];
}

const GloamYoung::FKind& AGloamCompanion::YoungKind() const
{
	const GloamYoung::FKind* Kin = GloamYoung::Kind(Young.Kind);
	return Kin ? *Kin : GloamYoung::Kinds()[0];
}

float AGloamCompanion::HalfNow() const { return Who == EGloamCompanion::Young ? YoungKind().BodyHalf * GloamYoung::SizeOf(Young) : HalfHeight(Who); }

AGloamCompanion* AGloamCompanion::BringYoung(UWorld* World, const FGloamYoungOne& One, const FVector& Floor, float Yaw)
{
	const GloamYoung::FKind* Kin = GloamYoung::Kind(One.Kind);
	if (!World || !Kin || One.EggFloors > 0) { return nullptr; }
	const FTransform Where(FRotator(0.f, Yaw, 0.f), Floor + FVector(0.0, 0.0, Kin->BodyHalf * GloamYoung::SizeOf(One) + 2.0));
	AGloamCompanion* Friend = World->SpawnActorDeferred<AGloamCompanion>(StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Friend) { return nullptr; }
	Friend->Who = EGloamCompanion::Young;
	Friend->Post = EPost::Home;
	Friend->Young = One;
	Friend->FinishSpawning(Where);
	return Friend;
}

// ---------------------------------------------------------------- The body

void AGloamCompanion::BuildYoung()
{
	if (!Puppet) { return; }
	using GloamFoeTools::Seated;
	using GloamFoeTools::Way;
	UGloamPuppet& P = *Puppet;
	const float Run = RunSpeed();
	// The joints of the foes they come from (Foes/GloamAnimals.cpp and GloamAnimals3.cpp), without what belongs to a foe.
	switch (YoungKind().Foe)
	{
	case EGloamFoeKind::LanternCrab:
	{
		P.SetGait(EGloamGait::Crawl, 105.f, Run);
		P.Style.StepHeight = 13.f; P.Style.LeanShare = 0.5f; P.Style.ArmRaise = 0.42f; P.Style.Twist = 0.3f; P.Style.JawOpen = 30.f; P.Style.FootWeight = 0.15f; P.Style.Loose = 0.3f;
		P.AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 44.f));
		P.AddPiece(TEXT("Body"), TEXT("SM_CrabShell"), FTransform(FVector(0.f, 0.f, 6.f)));
		P.AddPiece(TEXT("Body"), TEXT("SM_CrabLantern"), FTransform(FVector(-10.f, 0.f, 24.f)));
		for (const float Right : { -1.f, 1.f })
		{
			const bool bLeft = Right < 0.f;
			const FName Eye = bLeft ? TEXT("FeelerL") : TEXT("FeelerR");
			P.AddJoint(Eye, TEXT("Body"), FVector(40.f, 14.f * Right, 12.f), FRotator(-14.f, 0.f, -8.f * Right));
			P.AddPart(Eye, TEXT("SM_CrabEye"), bLeft);
			P.AddSpring(Eye, FVector(0.f, 0.f, 24.f), 190.f, 9.f, 4.f);
			const FName Arm = bLeft ? TEXT("ArmL") : TEXT("ArmR");
			const FName Claw = bLeft ? TEXT("ClawL") : TEXT("ClawR");
			const FName Pincer = bLeft ? TEXT("PincerL") : TEXT("PincerR");
			P.AddJoint(Arm, TEXT("Body"), FVector(34.f, 42.f * Right, 0.f), FRotator(4.f, 32.f * Right, 0.f));
			P.AddPiece(Arm, TEXT("SM_CrabArm"), FTransform(FVector(18.f, 0.f, 0.f)), bLeft);
			P.AddJoint(Claw, Arm, FVector(38.f, 0.f, 0.f), FRotator(-6.f, -62.f * Right, 0.f));
			P.AddPiece(Claw, TEXT("SM_CrabClaw"), FTransform(FVector(30.f, 0.f, 0.f)), bLeft);
			P.AddJoint(Pincer, Claw, FVector(27.f, 0.f, 10.f));
			P.AddPiece(Pincer, TEXT("SM_CrabPincer"), FTransform(FVector(19.f, 0.f, 3.f)), bLeft);
		}
		for (int32 Index = 0; Index < 6; ++Index)
		{
			const int32 Pair = Index / 2;
			const float Right = ((Index % 2 == 0) == (Pair % 2 == 0)) ? -1.f : 1.f;
			const float Fore = 1.f - static_cast<float>(Pair);
			const FName Leg(*FString::Printf(TEXT("Leg%d"), Index + 1));
			const FName Knee(*FString::Printf(TEXT("Knee%d"), Index + 1));
			P.AddJoint(Leg, TEXT("Body"), FVector(26.f * Fore - 6.f, 44.f * Right, -6.f), FRotator(0.f, -30.f * Fore * Right, -108.f * Right));
			P.AddPart(Leg, TEXT("SM_CrabThigh"), Right < 0.f);
			P.AddJoint(Knee, Leg, FVector(0.f, 0.f, -39.f), FRotator(0.f, 0.f, 92.f * Right));
			P.AddPart(Knee, TEXT("SM_CrabShin"), Right < 0.f);
		}
		break;
	}
	case EGloamFoeKind::BellJelly:
	{
		P.SetGait(EGloamGait::Float, 200.f, Run);
		P.Style.LeanShare = 1.8f; P.Style.Twist = 0.f; P.Style.Loose = 0.f;
		P.AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 118.f));
		P.AddJoint(TEXT("Bell"), TEXT("Body"), FVector::ZeroVector);
		P.AddPiece(TEXT("Bell"), TEXT("SM_JellyBell"), Seated(FVector::ZeroVector, FVector(0.f, 0.f, 3.2f)));
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FName Arm(*FString::Printf(TEXT("HangArm%d"), Index + 1));
			const FVector Out = Way(45.f + 90.f * Index);
			P.AddJoint(Arm, TEXT("Body"), FVector(Out.X * 11.0, Out.Y * 11.0, -4.0), FRotator(6.f * static_cast<float>(Out.X), 45.f + 90.f * Index, 0.f));
			P.AddPiece(Arm, TEXT("SM_JellyArm"), Seated(FVector::ZeroVector, FVector(-0.1f, 0.7f, 0.3f)));
			P.AddSpring(Arm, FVector(0.f, 0.f, -60.f), 40.f, 5.f, 5.f);
		}
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const FName Thread(*FString::Printf(TEXT("Hang%d"), Index + 1));
			const FVector Out = Way(45.f * Index);
			P.AddJoint(Thread, TEXT("Body"), FVector(Out.X * 43.0, Out.Y * 43.0, -14.0), FRotator(0.f, 45.f * Index, 0.f));
			P.AddPiece(Thread, TEXT("SM_JellyThread"), Seated(FVector::ZeroVector, FVector(0.1f)));
			P.AddSpring(Thread, FVector(0.f, 0.f, -80.f), 24.f, 3.4f, 7.f);
		}
		break;
	}
	case EGloamFoeKind::RustBoar:
	{
		P.SetGait(EGloamGait::Walk, 175.f, Run);
		P.Style.StepHeight = 15.f; P.Style.FootWeight = 0.45f; P.Style.Breath = 1.8f; P.Style.Twist = 0.2f; P.Style.HeadYaw = 40.f; P.Style.JawOpen = 18.f; P.Style.Loose = 0.05f;
		P.AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 74.f));
		P.AddPiece(TEXT("Body"), TEXT("SM_BoarChest"), Seated(FVector(14.f, 0.f, 2.f), FVector(-17.3f, 0.7f, 3.5f)));
		P.AddJoint(TEXT("Spine1"), TEXT("Body"), FVector(-14.f, 0.f, 0.f));
		P.AddPiece(TEXT("Spine1"), TEXT("SM_BoarHaunch"), Seated(FVector(-26.f, 0.f, -3.f), FVector(-3.7f, -2.6f, -2.7f)));
		P.AddSpring(TEXT("Spine1"), FVector(-60.f, 0.f, 0.f), 220.f, 18.f, 2.f);
		P.AddJoint(TEXT("Head"), TEXT("Body"), FVector(54.f, 0.f, -2.f), FRotator(-10.f, 0.f, 0.f));
		P.AddPiece(TEXT("Head"), TEXT("SM_BoarHead"), Seated(FVector(24.f, 0.f, 0.f), FVector(-9.4f, 0.f, -1.6f)));
		P.AddJoint(TEXT("Jaw"), TEXT("Head"), FVector(18.f, 0.f, -14.f), FRotator(-8.f, 0.f, 0.f));
		P.AddPiece(TEXT("Jaw"), TEXT("SM_BoarJaw"), Seated(FVector(16.f, 0.f, -4.f), FVector(-6.1f, 0.f, -4.f)));
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const bool bFront = Index < 2;
			const float Right = (Index == 0 || Index == 3) ? -1.f : 1.f;       // diagonal pairs trot together
			const bool bLeft = Right < 0.f;
			const FName Leg(*FString::Printf(TEXT("Leg%d"), Index + 1));
			const FName Knee(*FString::Printf(TEXT("Knee%d"), Index + 1));
			P.AddJoint(Leg, bFront ? TEXT("Body") : TEXT("Spine1"),
				bFront ? FVector(32.f, 22.f * Right, -10.f) : FVector(-34.f, 20.f * Right, -8.f), FRotator(bFront ? -18.f : 26.f, 0.f, 0.f));
			P.AddPiece(Leg, bFront ? TEXT("SM_BoarArm") : TEXT("SM_BoarThigh"),
				Seated(FVector::ZeroVector, bFront ? FVector(-5.2f, 0.f, 5.f) : FVector(-2.8f, -0.7f, 4.7f), bLeft), bLeft);
			P.AddJoint(Knee, Leg, FVector(0.f, 0.f, bFront ? -31.f : -34.f), FRotator(bFront ? 24.f : -40.f, 0.f, 0.f));
			P.AddPiece(Knee, bFront ? TEXT("SM_BoarFore") : TEXT("SM_BoarShank"),
				Seated(FVector::ZeroVector, bFront ? FVector(0.5f, 0.f, 0.2f) : FVector(0.1f, 0.f, 1.7f), bLeft), bLeft);
		}
		P.AddJoint(TEXT("Tail1"), TEXT("Spine1"), FVector(-66.f, 0.f, 8.f), FRotator(40.f, 0.f, 0.f));
		P.AddPiece(TEXT("Tail1"), TEXT("SM_BoarTail"), Seated(FVector(-15.f, 0.f, 0.f), FVector(-2.9f, 0.f, 0.2f)));
		break;
	}
	case EGloamFoeKind::StarOwl:
	{
		P.SetGait(EGloamGait::Float, 260.f, Run);
		P.Style.FlapRate = 4.2f; P.Style.FlapWidth = 26.f; P.Style.LeanShare = 1.8f; P.Style.HeadYaw = 90.f; P.Style.HeadPitch = 60.f; P.Style.Loose = 0.f;
		P.AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 120.f));
		P.AddPiece(TEXT("Body"), TEXT("SM_OwlBody"), Seated(FVector::ZeroVector, FVector(-5.3f, 0.f, 0.6f)));
		P.AddJoint(TEXT("Head"), TEXT("Body"), FVector(26.f, 0.f, 12.f));
		P.AddPiece(TEXT("Head"), TEXT("SM_OwlHead"), Seated(FVector(8.f, 0.f, 4.f), FVector(0.5f, 0.f, 4.6f)));
		for (const float Right : { -1.f, 1.f })
		{
			const bool bLeft = Right < 0.f;
			const FName Wing = bLeft ? TEXT("WingL") : TEXT("WingR");
			const FName Tip = bLeft ? TEXT("WingTipL") : TEXT("WingTipR");
			const FName Foot = bLeft ? TEXT("ClawL") : TEXT("ClawR");
			P.AddJoint(Wing, TEXT("Body"), FVector(8.f, 13.f * Right, 9.f), FRotator(0.f, 0.f, -10.f * Right));
			P.AddPiece(Wing, TEXT("SM_OwlWing"), Seated(FVector(0.f, 45.f * Right, 0.f), FVector(-4.5f, 1.8f, 0.7f), bLeft), bLeft);
			P.AddJoint(Tip, Wing, FVector(2.f, 88.f * Right, 0.f), FRotator(0.f, 0.f, -8.f * Right));
			P.AddPiece(Tip, TEXT("SM_OwlTip"), Seated(FVector(-2.f, 40.f * Right, 0.f), FVector(-7.2f, 0.f, 0.3f), bLeft), bLeft);
			P.AddJoint(Foot, TEXT("Body"), FVector(4.f, 9.f * Right, -15.f), FRotator(-24.f, 0.f, 0.f));
			P.AddPiece(Foot, TEXT("SM_OwlFoot"), Seated(FVector::ZeroVector, FVector(3.f, 0.f, 1.6f), bLeft), bLeft);
		}
		P.AddJoint(TEXT("Tail1"), TEXT("Body"), FVector(-26.f, 0.f, 4.f), FRotator(-6.f, 0.f, 0.f));
		P.AddPiece(TEXT("Tail1"), TEXT("SM_OwlTail"), Seated(FVector(-22.f, 0.f, 0.f), FVector(0.9f, 0.f, 0.2f)));
		break;
	}
	case EGloamFoeKind::GutterEel:
	{
		P.SetGait(EGloamGait::Crawl, 150.f, Run);
		P.Style.Twist = 0.4f; P.Style.JawOpen = 42.f; P.Style.HeadYaw = 50.f; P.Style.Loose = 0.f;
		P.AddJoint(TEXT("Body"), NAME_None, FVector(24.f, 0.f, 21.f));
		P.AddPart(TEXT("Body"), TEXT("SM_EelBody"));
		P.AddJoint(TEXT("Head"), TEXT("Body"), FVector(20.f, 0.f, 4.f), FRotator(10.f, 0.f, 0.f));
		P.AddPiece(TEXT("Head"), TEXT("SM_EelHead"), FTransform(FVector(22.f, 0.f, 3.f)));
		P.AddJoint(TEXT("Jaw"), TEXT("Head"), FVector(6.f, 0.f, -5.f));
		P.AddPiece(TEXT("Jaw"), TEXT("SM_EelJaw"), FTransform(FVector(19.f, 0.f, -4.f)));
		P.AddJoint(TEXT("Frill"), TEXT("Head"), FVector(-2.f, 0.f, 6.f));
		P.AddPart(TEXT("Frill"), TEXT("SM_EelFrill"));
		const FName Names[] = { TEXT("Spine1"), TEXT("Spine2"), TEXT("Spine3"), TEXT("Tail4") };
		const FName Shapes[] = { TEXT("SM_EelBody"), TEXT("SM_EelSlim"), TEXT("SM_EelSlim"), TEXT("SM_EelTail") };
		const float Sizes[] = { 0.95f, 1.f, 0.82f, 0.9f };
		const float Lengths[] = { 38.f, 38.f, 32.f, 52.f };
		FName Above = TEXT("Body");
		float Back = 20.f;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			P.AddJoint(Names[Index], Above, FVector(-Back, 0.f, Index == 0 ? -1.f : -1.5f));
			P.AddPiece(Names[Index], Shapes[Index], FTransform(FQuat::Identity, FVector(Lengths[Index] * -0.5f, 0.f, 0.f), FVector(Sizes[Index])));
			P.AddSpring(Names[Index], FVector(-Lengths[Index], 0.f, 0.f), 95.f, 9.f, 21.f);
			Above = Names[Index];
			Back = Lengths[Index];
		}
		if (USceneComponent* Frill = P.FindJoint(TEXT("Frill"))) { Frill->SetRelativeScale3D(FVector(1.f, 0.6f, 0.6f)); }
		break;
	}
	case EGloamFoeKind::InkRay:
	{
		P.SetGait(EGloamGait::Float, 260.f, Run);
		P.Style.FlapRate = 3.1f; P.Style.FlapWidth = 25.f; P.Style.LeanShare = 2.2f; P.Style.Loose = 0.f;
		P.AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 88.f));
		P.AddPart(TEXT("Body"), TEXT("SM_RayBody"));
		for (const float Right : { -1.f, 1.f })
		{
			const bool bLeft = Right < 0.f;
			const FName Base = bLeft ? TEXT("WingL") : TEXT("WingR");
			const FName Tip = bLeft ? TEXT("WingTipL") : TEXT("WingTipR");
			const FName Horn = bLeft ? TEXT("FeelerL") : TEXT("FeelerR");
			P.AddJoint(Base, TEXT("Body"), FVector(2.f, 13.f * Right, 0.f));
			P.AddPiece(Base, TEXT("SM_RayWing"), FTransform(FVector(0.f, 28.f * Right, 0.f)), bLeft);
			P.AddJoint(Tip, Base, FVector(-6.f, 54.f * Right, 0.f));
			P.AddPiece(Tip, TEXT("SM_RayTip"), FTransform(FVector(-6.f, 20.f * Right, 0.f)), bLeft);
			P.AddJoint(Horn, TEXT("Body"), FVector(50.f, 13.f * Right, -3.f), FRotator(-8.f, -4.f * Right, 0.f));
			P.AddPiece(Horn, TEXT("SM_RayHorn"), FTransform(FVector(13.f, 0.f, 0.f)), bLeft);
		}
		P.AddJoint(TEXT("Tail1"), TEXT("Body"), FVector(-52.f, 0.f, 2.f));
		P.AddPiece(TEXT("Tail1"), TEXT("SM_RayTail"), FTransform(FVector(-34.f, 0.f, 0.f)));
		P.AddSpring(TEXT("Tail1"), FVector(-68.f, 0.f, 0.f), 50.f, 6.f, 9.f);
		P.AddJoint(TEXT("Tail2"), TEXT("Tail1"), FVector(-68.f, 0.f, 0.f));
		P.AddPiece(TEXT("Tail2"), TEXT("SM_RayTail"), FTransform(FQuat::Identity, FVector(-26.f, 0.f, 0.f), FVector(0.78f, 0.6f, 0.6f)));
		P.AddSpring(TEXT("Tail2"), FVector(-56.f, 0.f, 0.f), 34.f, 5.f, 12.f);
		break;
	}
	case EGloamFoeKind::CinderMoth:
	{
		P.SetGait(EGloamGait::Float, 120.f, Run);
		P.Style.FlapRate = 21.f; P.Style.FlapWidth = 46.f; P.Style.LeanShare = 1.8f; P.Style.Loose = 0.5f;
		P.AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 72.f), FRotator(14.f, 0.f, 0.f));
		P.AddPart(TEXT("Body"), TEXT("SM_MothBody"));
		for (const float Right : { -1.f, 1.f })
		{
			const bool bLeft = Right < 0.f;
			const FName Fore = bLeft ? TEXT("WingL") : TEXT("WingR");
			const FName Hind = bLeft ? TEXT("WingTipL") : TEXT("WingTipR");
			const FName Feeler = bLeft ? TEXT("FeelerL") : TEXT("FeelerR");
			P.AddJoint(Fore, TEXT("Body"), FVector(5.f, 5.f * Right, 5.f));
			P.AddPiece(Fore, TEXT("SM_MothWing"), FTransform(FVector(2.f, 25.f * Right, 0.f)), bLeft);
			P.AddJoint(Hind, TEXT("Body"), FVector(-7.f, 5.f * Right, 3.f));
			P.AddPiece(Hind, TEXT("SM_MothHindwing"), FTransform(FVector(-8.f, 16.f * Right, 0.f)), bLeft);
			P.AddJoint(Feeler, TEXT("Body"), FVector(17.f, 3.f * Right, 5.f), FRotator(28.f, 24.f * Right, 0.f));
			P.AddPiece(Feeler, TEXT("SM_MothFeeler"), FTransform(FVector(10.f, 0.f, 0.f)), bLeft);
			P.AddSpring(Feeler, FVector(20.f, 0.f, 0.f), 160.f, 8.f, 9.f);
		}
		break;
	}
	default:
	{
		P.SetGait(EGloamGait::Walk, 190.f, Run);
		P.Style.StepHeight = 17.f; P.Style.LeanShare = 1.4f; P.Style.Breath = 1.5f; P.Style.Twist = 0.35f; P.Style.HeadYaw = 70.f; P.Style.JawOpen = 34.f;
		P.AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 62.f));
		P.AddPiece(TEXT("Body"), TEXT("SM_KelpChest"), FTransform(FVector(16.f, 0.f, 1.f)));
		P.AddPiece(TEXT("Body"), TEXT("SM_KelpMane"), FTransform(FVector(24.f, 0.f, 12.f)));
		P.AddJoint(TEXT("Spine1"), TEXT("Body"), FVector(-8.f, 0.f, 2.f));
		P.AddPiece(TEXT("Spine1"), TEXT("SM_KelpHaunch"), FTransform(FVector(-24.f, 0.f, -2.f)));
		P.AddSpring(TEXT("Spine1"), FVector(-44.f, 0.f, 0.f), 170.f, 15.f, 5.f);
		P.AddJoint(TEXT("Neck"), TEXT("Body"), FVector(38.f, 0.f, 9.f), FRotator(30.f, 0.f, 0.f));
		P.AddPiece(TEXT("Neck"), TEXT("SM_KelpNeck"), FTransform(FVector(11.f, 0.f, 0.f)));
		P.AddJoint(TEXT("Head"), TEXT("Neck"), FVector(27.f, 0.f, 4.f), FRotator(-34.f, 0.f, 0.f));
		P.AddPiece(TEXT("Head"), TEXT("SM_KelpHead"), FTransform(FVector(16.f, 0.f, 3.f)));
		P.AddJoint(TEXT("Jaw"), TEXT("Head"), FVector(6.f, 0.f, -6.f));
		P.AddPiece(TEXT("Jaw"), TEXT("SM_KelpJaw"), FTransform(FVector(14.f, 0.f, -3.f)));
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const bool bFront = Index < 2;
			const float Right = (Index == 0 || Index == 3) ? -1.f : 1.f;
			const FName Leg(*FString::Printf(TEXT("Leg%d"), Index + 1));
			const FName Knee(*FString::Printf(TEXT("Knee%d"), Index + 1));
			P.AddJoint(Leg, bFront ? TEXT("Body") : TEXT("Spine1"),
				bFront ? FVector(26.f, 12.f * Right, -4.f) : FVector(-28.f, 11.f * Right, -2.f), FRotator(bFront ? -22.f : 28.f, 0.f, 0.f));
			P.AddPart(Leg, bFront ? TEXT("SM_KelpArm") : TEXT("SM_KelpThigh"), Right < 0.f);
			P.AddJoint(Knee, Leg, FVector(0.f, 0.f, bFront ? -30.f : -32.f), FRotator(bFront ? 28.f : -42.f, 0.f, 0.f));
			P.AddPart(Knee, bFront ? TEXT("SM_KelpFore") : TEXT("SM_KelpShank"), Right < 0.f);
		}
		P.AddJoint(TEXT("Tail1"), TEXT("Spine1"), FVector(-51.f, 0.f, 8.f), FRotator(24.f, 0.f, 0.f));
		P.AddPiece(TEXT("Tail1"), TEXT("SM_KelpTail"), FTransform(FVector(-15.f, 0.f, 0.f)));
		P.AddJoint(TEXT("Tail2"), TEXT("Tail1"), FVector(-31.f, 0.f, 0.f), FRotator(-12.f, 0.f, 0.f));
		P.AddPiece(TEXT("Tail2"), TEXT("SM_KelpTail"), FTransform(FQuat::Identity, FVector(-13.f, 0.f, 0.f), FVector(0.85f)));
		P.AddJoint(TEXT("Tail3"), TEXT("Tail2"), FVector(-26.f, 0.f, 0.f), FRotator(-14.f, 0.f, 0.f));
		P.AddPiece(TEXT("Tail3"), TEXT("SM_KelpTail"), FTransform(FQuat::Identity, FVector(-10.f, 0.f, 0.f), FVector(0.65f)));
		break;
	}
	}
	P.SetRelativeScale3D(FVector(GloamYoung::SizeOf(Young)));
	if (const GloamYoung::FColour* Coat = GloamYoung::Colour(Young.Colour)) { P.SetGlow(Coat->Tint, Coat->Glow); }
}

// ---------------------------------------------------------------- Blows and harm

void AGloamCompanion::StrikeYoung(AGloamFoe* Foe, const FVector& Way)
{
	using namespace GloamYoungBodyLocal;
	static const FName Springer(TEXT("Springer"));
	static const FName Loud(TEXT("Loud"));
	const FGloamCompanionRow& R = GloamCompanions::Row(Who);
	const bool bWets = R.Element == EGloamElement::Brine;
	++YoungBlows;
	if (GloamYoung::Has(Young, Loud)) { Foe->DrawTo(this, LoudSeconds); }
	if (YoungKind().bThrows)
	{
		FGloamCompanionThrowPlan Plan;
		Plan.From = HandAt();
		Plan.Way = Way;
		Plan.Speed = 1350.f;
		Plan.Range = R.Reach + 120.f;
		Plan.Multiple = R.Blow;
		Plan.Element = R.Element;
		Plan.bWet = bWets;
		Plan.Push = GloamYoung::Has(Young, Springer) && YoungBlows % SpringEvery == 0 ? 420.f : 40.f;
		Plan.Mesh = TEXT("SM_FxDart");
		Plan.MeshScale = FVector(1.1f * GloamYoung::SizeOf(Young));
		Plan.Glow = 5.f;
		AGloamCompanionThrow::Throw(*this, Plan);
		GloamKitLib::Say(this, EGloamCue::DartCast, HandAt(), 1.15f);
		return;
	}
	const FVector At = GloamKitLib::FeetOf(this) + Way * 60.0 + FVector(0.0, 0.0, FMath::Min(HalfNow() + 10.f, 80.f));
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Arc(At, Way, R.Reach * 0.8f, 110.f, 0.13f, R.Element);
		Fx->Sparks(At, Way, 4, R.Element);
		Say(EGloamVoice::Attack);
	}
	if (bWets) { if (UGloamWetGround* Ground = UGloamWetGround::Get(this)) { Ground->MakeWet(*Foe, GloamReactions::WetSeconds, true); } }
	const bool bSpring = GloamYoung::Has(Young, Springer) && YoungBlows % SpringEvery == 0;
	Hurt(Foe, R.Blow, R.Element, bSpring ? 520.f : 70.f, bSpring, bSpring ? 6.f : 0.f);
}

float AGloamCompanion::TakesShare() const
{
	return Who != EGloamCompanion::Young ? 1.f : YoungPower.Harm * (LureLeft > 0.f ? LureShare : 1.f);
}

bool AGloamCompanion::StandsOnce(float Harm)
{
	static const FName Stubborn(TEXT("Stubborn"));
	if (Who != EGloamCompanion::Young || bStoodOnce || Harm <= 0.f || !GloamYoung::Has(Young, Stubborn)) { return false; }
	bStoodOnce = true;                                          // the body is a new one on every floor
	Health = FMath::Max(Health, MaxHealth / 3.f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(GloamKitLib::FeetOf(this), 130.f, 0.35f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Star, GetActorLocation(), FVector::UpVector, 8, 150.f, 0.7f);
		Fx->Cue(EGloamCue::GuardHit, GetActorLocation(), 1.3f);
	}
	return true;
}

float AGloamCompanion::YoungHarmShare(AGloamWizard& Me, float Amount)
{
	static const FName BroadBack(TEXT("BroadBack"));
	if (!IsUp() || !IsAlong() || Amount < Me.GetMaxHealth() * Trained.ShellFrom) { return 1.f; }
	if (FVector::DistSquared2D(Me.GetActorLocation(), GetActorLocation()) > FMath::Square(1000.0)) { return 1.f; }
	float Taken = 0.f;
	for (int32 Skill = 0; Skill < SkillsOpen; ++Skill)
	{
		if (YoungKind().Skills[Skill].Do != GloamYoung::EDo::Shell || SkillLeft(Skill) > 0.f) { continue; }
		Taken = 0.5f;
		Began(Skill);
		break;
	}
	if (Taken <= 0.f && BroadRest <= 0.f && GloamYoung::Has(Young, BroadBack))
	{
		Taken = 1.f / 3.f;
		BroadRest = GloamYoungBodyLocal::BroadEvery;
	}
	if (Taken <= 0.f) { return 1.f; }
	ShellOwed += Amount * Taken;                                // felt in the next moment, as Old Nan does
	HeroHeld += Amount * Taken;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Beam(Me.GetActorLocation(), GetActorLocation(), 7.f, 0.3f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Chip, Me.GetActorLocation(), FVector::UpVector, 8, 220.f, 0.9f);
		Fx->Cue(EGloamCue::GuardHit, Me.GetActorLocation(), 0.75f);
	}
	return 1.f - Taken;
}

uint8 AGloamCompanion::LampShows() const
{
	using EGlimpse = UGloamCompanionKeeper::EGlimpse;
	const auto Bit = [](EGlimpse What) { return static_cast<uint8>(1u << static_cast<uint8>(What)); };
	const uint8 All = Bit(EGlimpse::Hidden) | Bit(EGlimpse::Trap) | Bit(EGlimpse::Buried);
	if (Who == EGloamCompanion::OldNan) { return SkillsOpen >= 2 ? All : 0; }
	if (Who != EGloamCompanion::Young) { return 0; }
	for (int32 Skill = 0; Skill < SkillsOpen; ++Skill) { if (YoungKind().Skills[Skill].Do == GloamYoung::EDo::Lamp) { return All; } }
	static const FName KeenNose(TEXT("KeenNose"));
	static const FName TrapWise(TEXT("TrapWise"));
	static const FName NightEyes(TEXT("NightEyes"));
	uint8 Out = 0;
	if (GloamYoung::Has(Young, KeenNose)) { Out |= Bit(EGlimpse::Hidden); }
	if (GloamYoung::Has(Young, TrapWise)) { Out |= Bit(EGlimpse::Trap); }
	if (GloamYoung::Has(Young, NightEyes)) { Out |= Bit(EGlimpse::Buried); }
	return Out;
}

// ---------------------------------------------------------------- Skills

bool AGloamCompanion::YoungSkill(int32 Skill, bool bForce)
{
	using EDo = GloamYoung::EDo;
	const GloamYoung::FSkill& Row = YoungKind().Skills[FMath::Clamp(Skill, 0, 2)];
	AGloamWizard* Me = Master();
	if (!Me) { return false; }
	switch (Row.Do)
	{
	case EDo::Fetch: FetchSlot = Skill; return FetchThings(bForce);
	case EDo::Herd:  return Herd(bForce);
	case EDo::Snip:  return Snip(bForce);
	case EDo::Round: return YoungRound(Row, bForce);
	case EDo::Rush:  return YoungRush(Skill, bForce);
	case EDo::Bolts: return YoungBolts(Row, bForce);
	case EDo::Howl:
	case EDo::Cheer:
	{
		// The hound's call has round four's numbers, the others stand in their rows.
		if (Row.Do == EDo::Howl) { return Howl(bForce); }
		const AGloamFoe* Foe = Prey.Get();
		if (HowlLeft > 0.f || (!bForce && (!MayStrike(Foe) || (CountNear(Me->GetActorLocation(), 700.f) < 3 && !UGloamGuard::IsLarge(*Foe))))) { return false; }
		YoungBoon(Row.Speed, Row.Share, Row.Seconds);
		return true;
	}
	case EDo::Mend:
	{
		if (!Me->IsUp() || (!bForce && Me->HealthFraction() >= 0.5f) || FVector::DistSquared2D(Me->GetActorLocation(), GetActorLocation()) > FMath::Square(1100.0)) { return false; }
		Me->Heal(Me->GetMaxHealth() * Row.Share);
		BusyLeft = 0.35f;
		if (Puppet) { Puppet->Play(EGloamPose::Cast, 0.4f); }
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const EGloamElement Own = YoungKind().Element;
			Fx->Beam(GetActorLocation(), Me->GetActorLocation(), 6.f, 0.4f, Own);
			Fx->Motes(Own == EGloamElement::Brine ? EGloamMote::Bubble : EGloamMote::Ember, GloamKitLib::FeetOf(Me) + FVector(0.0, 0.0, 30.0), FVector::UpVector, 14, 140.f, 0.7f);
			Fx->Cue(EGloamCue::LampLit, Me->GetActorLocation(), 1.3f);
		}
		return true;
	}
	case EDo::Lure:
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		const FVector Here = GetActorLocation();
		if (!Mode || (!bForce && (CountNear(Here, Row.Reach) < 2 || HealthFraction() < 0.4f))) { return false; }
		LureLeft = Row.Seconds;
		LureShare = Row.Share;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			AGloamFoe* Foe = Entry.Get();
			if (MayStrike(Foe) && FVector::DistSquared2D(Foe->GetActorLocation(), Here) < FMath::Square(Row.Reach)) { Foe->DrawTo(this, Row.Seconds); }
		}
		if (Puppet) { Puppet->Play(EGloamPose::Cast, 0.5f); }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(GloamKitLib::FeetOf(this), Row.Reach, 0.5f, EGloamElement::Force); }
		Say(EGloamVoice::Alert);
		return true;
	}
	// These two answer by themselves: YoungHarmShare and LampShows.
	case EDo::Shell:
	case EDo::Lamp:
	default: return false;
	}
}

void AGloamCompanion::YoungBoon(float Speed, float Harm, float Seconds)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return; }
	HowlSpeed.Stat = EGloamStat::MoveSpeed;
	HowlSpeed.Value = Speed;
	HowlHarm.Stat = EGloamStat::SpellPower;
	HowlHarm.Value = Harm * FMath::Clamp(Hero->Sheet().ElementScale[GloamIndex(EGloamElement::Force)], 1.f, 50.f);      // see Howl
	HowlLeft = Seconds;                                         // EndHowl takes both back
	Hero->AddBoon(HowlSpeed);
	Hero->AddBoon(HowlHarm);
	BusyLeft = 0.5f;
	if (Puppet) { Puppet->Play(EGloamPose::Cast, 0.5f); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(GloamKitLib::FeetOf(this), 380.f, 0.6f, YoungKind().Element);
		if (const AGloamWizard* Me = Master()) { Fx->Motes(EGloamMote::Glint, Me->GetActorLocation(), FVector::UpVector, 16, 170.f, 0.8f); }
	}
	Say(EGloamVoice::Alert);
}

bool AGloamCompanion::YoungRound(const GloamYoung::FSkill& Row, bool bForce)
{
	const AGloamFoe* Quarry = Prey.Get();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || !MayStrike(Quarry) || !Sees(Quarry->GetActorLocation())) { return false; }
	const bool bAfar = YoungKind().bThrows;
	if (RoomTo(Quarry) > (bAfar ? YoungKind().Reach : Row.Reach * 0.7f)) { return false; }
	const FVector Centre = GloamKitLib::Flat(bAfar ? Quarry->GetActorLocation() : GetActorLocation());
	if (!bForce && CountNear(Centre, Row.Reach) < 3 && !UGloamGuard::IsLarge(*Quarry)) { return false; }
	// What binds comes first, what hurts last: it may end the fight.
	UGloamWetGround* Ground = Row.bWets ? UGloamWetGround::Get(this) : nullptr;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!MayStrike(Foe) || FVector::DistSquared2D(Foe->GetActorLocation(), Centre) > FMath::Square(Row.Reach + GloamKitLib::RadiusOf(Foe))) { continue; }
		if (Row.bRoots) { Foe->Root(Row.Seconds); }
		if (Row.Share > 0.f) { Foe->Weaken(GloamKitLib::IsBoss(Foe) ? Row.Share * 0.4f : Row.Share, Row.Seconds); }
		if (Ground) { Ground->MakeWet(*Foe, GloamReactions::WetSeconds, true); }
	}
	if (Puppet) { Puppet->Play(EGloamPose::Strike, 0.4f); }
	BusyLeft = 0.4f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Centre, Row.Reach, 0.35f, Row.Element);
		const EGloamMote Mote = Row.Element == EGloamElement::Brine ? EGloamMote::Splash : Row.Element == EGloamElement::Volt ? EGloamMote::Spark : Row.Element == EGloamElement::Ember ? EGloamMote::Ember : EGloamMote::Dust;
		Fx->Motes(Mote, Centre + FVector(0.0, 0.0, bAfar ? 160.0 : 30.0), bAfar ? -FVector::UpVector : FVector::UpVector, 22, 260.f, 0.9f);
	}
	Say(EGloamVoice::Attack);
	HurtRound(Centre, Row.Reach, Row.Harm, Row.Element, 60.f, Row.bStaggers, Row.bStaggers ? 10.f : 0.f);
	return true;
}

bool AGloamCompanion::YoungBolts(const GloamYoung::FSkill& Row, bool bForce)
{
	AGloamFoe* Next = Prey.Get();
	if (!MayStrike(Next) || !Sees(Next->GetActorLocation()) || RoomTo(Next) > Row.Reach) { return false; }
	if (!bForce && CountNear(Next->GetActorLocation(), Row.Reach) < 2 && !UGloamGuard::IsLarge(*Next)) { return false; }
	UGloamFx* Fx = UGloamFx::Get(this);
	TArray<TWeakObjectPtr<AGloamFoe>, TInlineAllocator<8>> Path;
	FVector From = GetActorLocation();
	// The way first, the blows afterwards: whoever falls may split or burst.
	while (Next && Path.Num() < Row.Count)
	{
		Path.Add(Next);
		if (Fx) { Fx->Beam(From, Next->GetActorLocation(), 6.f, 0.22f, Row.Element); }
		From = Next->GetActorLocation();
		Next = Nearest(From, Row.Reach * 0.8f, [&Path, this, From](const AGloamFoe& Each)
		{
			return !Path.ContainsByPredicate([&Each](const TWeakObjectPtr<AGloamFoe>& Old) { return Old.Get() == &Each; }) && GloamKitLib::OpenBetween(this, From, Each.GetActorLocation());
		});
	}
	if (Puppet) { Puppet->Play(EGloamPose::Cast, 0.3f); }
	BusyLeft = 0.3f;
	Say(EGloamVoice::Attack);
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Path) { if (AGloamFoe* Foe = Entry.Get()) { Hurt(Foe, Row.Harm, Row.Element, 30.f); } }
	return true;
}

bool AGloamCompanion::YoungRush(int32 Skill, bool bForce)
{
	const GloamYoung::FSkill& Row = YoungKind().Skills[Skill];
	const AGloamFoe* Foe = Prey.Get();
	if (!MayStrike(Foe) || !Sees(Foe->GetActorLocation())) { return false; }
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector There = GloamKitLib::FeetOf(Foe);
	const float Far = static_cast<float>(FVector::Dist2D(Here, There));
	if (Far > Row.Reach || (!bForce && Far < 190.f)) { return false; }
	const FVector Way = (There - Here).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	// Past its quarry, but not further than the floor goes, and not into a warning.
	const FVector End = GloamKitLib::Footing(this, Here, Here + Way * FMath::Min(Far + 170.f, Row.Reach));
	const float Long = static_cast<float>(FVector::Dist2D(Here, End));
	if (Long < 150.f || GloamManner::IsWarned(Warnings, End, GloamManner::BodyRoom)) { return false; }
	RushWay = Way;
	RushSpeed = GloamYoungBodyLocal::RushPace;
	RushLeft = Long / RushSpeed + 0.17f;                        // it takes a moment to get going
	RushSkill = Skill;
	Rushed.Reset();
	if (Puppet) { Puppet->Play(EGloamPose::Windup, 0.15f); }
	Say(EGloamVoice::Attack);
	return true;
}

void AGloamCompanion::StepRush(float DeltaTime)
{
	RushLeft -= DeltaTime;
	const GloamYoung::FSkill& Row = YoungKind().Skills[FMath::Clamp(RushSkill, 0, 2)];
	const FVector Here = GloamKitLib::FeetOf(this);
	if (!MayWalkTo(Here, Here + RushWay * 60.0)) { RushLeft = 0.f; return; }   // the wall is there first
	GetCharacterMovement()->MaxWalkSpeed = RushSpeed * SpeedFactor();
	AddMovementInput(RushWay, 1.f);
	Turn(RushWay, DeltaTime * 2.f);
	StuckFor = 0.f;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx) { Fx->Motes(Row.bWets ? EGloamMote::Splash : EGloamMote::Dust, Here + FVector(0.0, 0.0, 15.0), -RushWay, 2, 120.f, 0.6f); }
	const float Wide = GetSimpleCollisionRadius() + 40.f;
	AGloamFoe* Next = Nearest(GetActorLocation(), 260.f, [this, Wide](const AGloamFoe& Each)
	{
		return RoomTo(&Each) < Wide && !Rushed.ContainsByPredicate([&Each](const TWeakObjectPtr<AGloamFoe>& Old) { return Old.Get() == &Each; });
	});
	if (!Next) { return; }                                      // at most one in a frame: that is enough for any crowd
	Rushed.Add(Next);
	if (Row.bWets) { if (UGloamWetGround* Ground = UGloamWetGround::Get(this)) { Ground->MakeWet(*Next, GloamReactions::WetSeconds, true); } }
	if (Fx) { Fx->Sparks(Next->GetActorLocation(), RushWay, 7, Row.Element); }
	Hurt(Next, Row.Harm, Row.Element, 260.f, Row.bStaggers, Row.bStaggers ? 10.f : 0.f);
}

void AGloamCompanion::StepYoung(float DeltaTime)
{
	if (Who != EGloamCompanion::Young) { return; }
	static const FName Magpie(TEXT("Magpie"));
	static const FName WarmSide(TEXT("WarmSide"));
	LureLeft = FMath::Max(LureLeft - DeltaTime, 0.f);
	BroadRest = FMath::Max(BroadRest - DeltaTime, 0.f);
	MagpieRest = FMath::Max(MagpieRest - DeltaTime, 0.f);
	AGloamWizard* Me = Master();
	if (!Me || !Me->IsUp()) { return; }
	if (MagpieRest <= 0.f && !bFetching && GloamYoung::Has(Young, Magpie))
	{
		MagpieRest = 1.5f;
		bool bOwn = false;
		for (int32 Skill = 0; Skill < SkillsOpen; ++Skill) { bOwn = bOwn || YoungKind().Skills[Skill].Do == GloamYoung::EDo::Fetch; }
		if (!bOwn)
		{
			FetchSlot = INDEX_NONE;
			FetchThings(false);
		}
	}
	const bool bBeside = FVector::DistSquared2D(Me->GetActorLocation(), GetActorLocation()) < FMath::Square(600.0);
	WarmRest = bBeside && FightIsOver() && Me->HealthFraction() < 1.f && GloamYoung::Has(Young, WarmSide) ? WarmRest + DeltaTime : 0.f;
	if (WarmRest >= GloamYoungBodyLocal::WarmEvery)
	{
		WarmRest = 0.f;
		Me->Heal(Me->GetMaxHealth() * GloamYoungBodyLocal::WarmShare);
	}
}

#undef LOCTEXT_NAMESPACE
