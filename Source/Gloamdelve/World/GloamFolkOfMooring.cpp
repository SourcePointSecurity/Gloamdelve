#include "GloamFolkOfMooring.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamFx.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Rules/GloamCalling.h"
#include "World/GloamWatches.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"

#define LOCTEXT_NAMESPACE "GloamFolk"

namespace GloamFolkOfMooringLocal
{
	using GloamFolkLines::FMood;
	typedef bool (*FWhen)(const FMood&);

	struct FLine
	{
		EGloamFolk Who;
		FText Text;                             // may hold {Hero} {Class} {Floor} {Deepest} {Fell} {Boss} {Next} {NextFloor}
		FWhen When;                             // null: always
	};

	constexpr float LookReach = 900.f;
	constexpr float TurnReach = 560.f;
	constexpr float HalfTall = 90.f;

	// The one line that does not wait for its turn: from level 30 on a hero may choose, and nobody else says so.
	bool CallingWaits(const FMood& M) { return GloamCalling::MayChoose(M.Life) && M.Life.Calling == EGloamHeroClass::Count; }


	const TArray<FLine>& Lines()
	{
		static const TArray<FLine> All = []()
		{
			TArray<FLine> L;
			const auto Say = [&L](EGloamFolk Who, FText&& Text, FWhen When = nullptr) { L.Add({ Who, MoveTemp(Text), When }); };

			// Orla Quill keeps the charts. Exact, a little proud of it.
			Say(EGloamFolk::Orla, LOCTEXT("Orla1", "I drew this floor twice. It was right both times, and different."));
			Say(EGloamFolk::Orla, LOCTEXT("Orla2", "The bell goes to any fifth floor you have stood on. I do not send people to places I have not marked."));
			Say(EGloamFolk::Orla, LOCTEXT("Orla3", "Higher tide, harder foes, better finds. That is the whole of it. Everybody asks for more words."));
			Say(EGloamFolk::Orla, LOCTEXT("Orla4", "Take a contract before you go. You will do the work anyway."));
			Say(EGloamFolk::Orla, LOCTEXT("Orla5", "If a wall shows light, it is not on my chart. Hit it, and tell me what was there."));
			Say(EGloamFolk::Orla, LOCTEXT("Orla6", "Ink runs, brass does not. That is why the marks are brass."));
			Say(EGloamFolk::Orla, LOCTEXT("Orla7", "Floor {Floor} is next. I have left the page open."));
			Say(EGloamFolk::Orla, LOCTEXT("Orla8", "Your deepest mark is {Deepest}. I wrote it in pencil. Do not be offended."));
			Say(EGloamFolk::Orla, LOCTEXT("Orla9", "The Archive floods with ink now and then. I lost two maps and a chair."), [](const FMood& M) { return M.Life.DeepestFloor >= 20; });
			Say(EGloamFolk::Orla, LOCTEXT("Orla10", "From the second tide on, every floor has an omen. Read it on the way in. It is shorter than being wrong."), [](const FMood& M) { return M.Life.OpenTide >= 2; });
			Say(EGloamFolk::Orla, LOCTEXT("Orla11", "{Boss} is off my list. Thank you. I was running out of red."), [](const FMood& M) { return M.Life.LastBoss != EGloamFoeKind::Siltling; });
			Say(EGloamFolk::Orla, LOCTEXT("Orla12", "You came back without your lantern. {Fell}, I hear. I have put a cross there."), [](const FMood& M) { return !M.Life.LastFellBy.IsEmpty(); });
			Say(EGloamFolk::Orla, LOCTEXT("OrlaCalling", "You have outgrown one trade, {Hero}. Go to the fire. The others will lend you three of their skills, and the first time costs nothing."), &CallingWaits);
			Say(EGloamFolk::Orla, LOCTEXT("Orla13", "Tide {Tide}. You chose that yourself, so I will not say anything."), [](const FMood& M) { return M.Life.Tide >= 3; });

			// Bram Copperwright, the smith. Practical, talks to metal.
			Say(EGloamFolk::Bram, LOCTEXT("Bram1", "Give me what you do not wear. I turn it into filings, and filings into what you do."));
			Say(EGloamFolk::Bram, LOCTEXT("Bram2", "A line you do not like can be rolled again. It costs more each time. The metal gets tired."));
			Say(EGloamFolk::Bram, LOCTEXT("Bram3", "Good brass complains when you strike it. Bad brass agrees with you."));
			Say(EGloamFolk::Bram, LOCTEXT("Bram4", "I can raise a piece as far down as you have been. No further. It has to know the place."));
			Say(EGloamFolk::Bram, LOCTEXT("Bram5", "Do not lean on the forge. The last one who did is a different shape now."));
			Say(EGloamFolk::Bram, LOCTEXT("Bram6", "Matched pieces belong together. Lock them, or I will melt them and be sorry."));
			Say(EGloamFolk::Bram, LOCTEXT("Bram7", "Pell says glass is more honest than brass. Pell has never been hit with glass."));
			Say(EGloamFolk::Bram, LOCTEXT("Bram8", "The cat sleeps on the anvil. I work around the cat."));
			Say(EGloamFolk::Bram, LOCTEXT("Bram9", "Your shield has a dent I would like to frame."), [](const FMood& M) { return M.Life.HeroClass == EGloamHeroClass::Bellwarden; });
			Say(EGloamFolk::Bram, LOCTEXT("Bram10", "You build with rivets. Finally, somebody I can talk to."), [](const FMood& M) { return M.Life.HeroClass == EGloamHeroClass::Clockwright; });
			Say(EGloamFolk::Bram, LOCTEXT("Bram11", "Those knives are thin. That is praise."), [](const FMood& M) { return M.Life.HeroClass == EGloamHeroClass::Wickblade; });
			Say(EGloamFolk::Bram, LOCTEXT("Bram12", "The pumps down in the frost were mine once. If one still runs, be polite to it."), [](const FMood& M) { return M.Life.DeepestFloor >= 26; });
			Say(EGloamFolk::Bram, LOCTEXT("Bram13", "{Fell}? Then you need more armor or less courage. I sell neither, but I can help with one."), [](const FMood& M) { return !M.Life.LastFellBy.IsEmpty(); });

			// Pell grinds lenses. Quiet, sees everything twice.
			Say(EGloamFolk::Pell, LOCTEXT("Pell1", "A lens does not make a skill stronger. It makes it look at things differently. The things mind."));
			Say(EGloamFolk::Pell, LOCTEXT("Pell2", "Two of a kind can be joined into a better one. Bring me doubles."));
			Say(EGloamFolk::Pell, LOCTEXT("Pell3", "At rank eight a skill can carry a second lens. Before that it only squints."));
			Say(EGloamFolk::Pell, LOCTEXT("Pell4", "Hold it to the lamp. If you see yourself, turn it round."));
			Say(EGloamFolk::Pell, LOCTEXT("Pell5", "Echo is my favorite. My favorite."));
			Say(EGloamFolk::Pell, LOCTEXT("Pell6", "Elites carry lenses. I do not know what they use them for. Reading, perhaps."));
			Say(EGloamFolk::Pell, LOCTEXT("Pell7", "I dropped one into the water in spring. The fish have been very well informed since."));
			Say(EGloamFolk::Pell, LOCTEXT("Pell8", "You can take a lens out again. It is glass, not a promise."));
			Say(EGloamFolk::Pell, LOCTEXT("Pell9", "Your tray is getting full. A full tray is a decision you have not made."), [](const FMood& M) { return M.Life.Lenses.Num() >= 30; });
			Say(EGloamFolk::Pell, LOCTEXT("Pell10", "You have no loose lenses at all. We can grind one from filings. It will be small, and yours."), [](const FMood& M) { return M.Life.Lenses.Num() == 0; });
			Say(EGloamFolk::Pell, LOCTEXT("Pell11", "A Wizard with a cracked lens is only a person with a stick. Let me see yours."), [](const FMood& M) { return M.Life.HeroClass == EGloamHeroClass::Wizard; });
			Say(EGloamFolk::Pell, LOCTEXT("Pell12", "The Reef grows glass by itself. No polish, no manners. Do not walk on it."), [](const FMood& M) { return M.Life.DeepestFloor >= 15; });

			// Marrow sells what others leave behind. Cheerful about it.
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow1", "Everything here fell off somebody. Nobody you know."));
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow2", "I buy nothing. I find. There is a difference, and it is about the price."));
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow3", "Eight things today. Tomorrow eight others. Do not ask where the first eight went."));
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow4", "That one is not cursed. I had it looked at by someone who left in a hurry."));
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow5", "Filings are filings. I once took a trumpet. Never again."));
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow6", "If you meet my cousin on his barge, do not tell him my prices."));
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow7", "The gulls steal buttons. We have an understanding."));
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow8", "Try the boots. The boots are always good. People run out of them."));
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow9", "You look rich. It suits you. It would suit me."), [](const FMood& M) { return M.Life.Filings >= 2500; });
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow10", "You look poor. Look around anyway. Looking is how it starts."), [](const FMood& M) { return M.Life.Filings < 80; });
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow11", "They say {Fell} got you. I kept your place in the queue."), [](const FMood& M) { return !M.Life.LastFellBy.IsEmpty(); });
			Say(EGloamFolk::Marrow, LOCTEXT("Marrow12", "Floor {Deepest}! Bring me something from down there. Something dry."), [](const FMood& M) { return M.Life.DeepestFloor >= 12; });

			// Old Tobit dived before there was a bell. Knows who waits.
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit1", "The chest is for all of you. What one puts in, another takes out. I only sit on it."));
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit2", "I went down with a rope and a bucket. The bucket was the helmet."));
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit3", "Water remembers the shape of whoever stood in it. Move on before it learns yours."));
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit4", "Every fifth floor somebody is waiting. Drink your tonics before, not during."));
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit5", "A ring on the floor is a promise. Do not be there when it is kept."));
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit6", "My knee says weather. My knee has been wrong since the harbor sank."));
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit7", "Oil barrels, chandeliers, steam. The deep is full of things that would rather fall on them than on you."));
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit8", "Keep your back to a wall and your eye on the quiet one."));
			Say(EGloamFolk::Tobit, LOCTEXT("TobitMeridian", "Floor {NextFloor} is Old Meridian. He counts out loud. Move when the count is odd."), [](const FMood& M) { return M.NextBoss == EGloamFoeKind::OldMeridian; });
			Say(EGloamFolk::Tobit, LOCTEXT("TobitUnderbloom", "The Underbloom has floor {NextFloor}. It does not walk. It does not need to. Cut the vines first."), [](const FMood& M) { return M.NextBoss == EGloamFoeKind::Underbloom; });
			Say(EGloamFolk::Tobit, LOCTEXT("TobitLampwright", "On floor {NextFloor} there is a Lampwright who never went home. There is oil in his barrels. Think about that before he does."), [](const FMood& M) { return M.NextBoss == EGloamFoeKind::Lampwright; });
			Say(EGloamFolk::Tobit, LOCTEXT("TobitNacre", "Mother Nacre keeps floor {NextFloor}. When she shuts, wait. Everybody opens in the end."), [](const FMood& M) { return M.NextBoss == EGloamFoeKind::MotherNacre; });
			Say(EGloamFolk::Tobit, LOCTEXT("TobitEbb", "Choirmaster Ebb has the hall on floor {NextFloor}. The hall is his instrument. Mind what hangs from it."), [](const FMood& M) { return M.NextBoss == EGloamFoeKind::ChoirmasterEbb; });
			Say(EGloamFolk::Tobit, LOCTEXT("TobitEngine", "They built the Orphan Engine and forgot to tell it to stop. Floor {NextFloor}. It turns slowly. You need not."), [](const FMood& M) { return M.NextBoss == EGloamFoeKind::OrphanEngine; });
			Say(EGloamFolk::Tobit, LOCTEXT("TobitMayor", "The Mayor of Tin holds office on floor {NextFloor}. Stand close when he calls his tram. It has never once stopped for him."), [](const FMood& M) { return M.NextBoss == EGloamFoeKind::MayorOfTin; });
			Say(EGloamFolk::Tobit, LOCTEXT("TobitDream", "Floor {NextFloor} is where it dreams. There will be several of it. Do not look at the faces. Look at the floor under them."), [](const FMood& M) { return M.NextBoss == EGloamFoeKind::TheDream; });
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit9", "So {Boss} is gone. It is quieter. I am not sure I like it."), [](const FMood& M) { return M.Life.LastBoss != EGloamFoeKind::Siltling; });
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit10", "{Fell}. Aye. It got me too, once. I was younger, so it took longer."), [](const FMood& M) { return !M.Life.LastFellBy.IsEmpty(); });
			Say(EGloamFolk::Tobit, LOCTEXT("Tobit11", "Good dog you have. Mine was a pike."), [](const FMood& M) { return M.Life.HeroClass == EGloamHeroClass::Harrier; });
			// 5-H3: what they say about the hour and the weather. At the end, so that nobody forgets what he has said already.
			GloamWatches::TellLines([&Say](EGloamFolk Who, FText Words, FWhen When) { Say(Who, MoveTemp(Words), When); });
			return L;
		}();
		return All;
	}
}

FText GloamFolkLines::Next(EGloamFolk Who, const FMood& Mood, FGloamFolkMemory& Memory)
{
	using namespace GloamFolkOfMooringLocal;
	if (Who >= EGloamFolk::Count) { return FText::GetEmpty(); }
	const TArray<FLine>& All = Lines();
	TArray<int32>& Told = Memory.Told[GloamIndex(Who)];
	int32& Last = Memory.Last[GloamIndex(Who)];
	TArray<int32, TInlineAllocator<32>> Plain;
	TArray<int32, TInlineAllocator<32>> Fitting;    // about what this hero did or is
	for (int32 Pass = 0; Pass < 2 && Plain.Num() + Fitting.Num() == 0; ++Pass)
	{
		if (Pass == 1) { Told.Reset(); }
		for (int32 Index = 0; Index < All.Num(); ++Index)
		{
			if (All[Index].Who != Who || Index == Last || Told.Contains(Index) || (All[Index].When && !All[Index].When(Mood))) { continue; }
			(All[Index].When ? Fitting : Plain).Add(Index);
		}
	}
	const bool bFitting = Fitting.Num() > 0 && (Plain.Num() == 0 || FMath::FRand() < 0.6f);
	const TArray<int32, TInlineAllocator<32>>& From = bFitting ? Fitting : Plain;
	if (From.Num() == 0) { return FText::GetEmpty(); }
	const int32* News = Fitting.FindByPredicate([&All](int32 Index) { return All[Index].When == &CallingWaits; });
	Last = News ? *News : From[FMath::RandHelper(From.Num())];
	Told.Add(Last);

	FFormatNamedArguments Names;
	Names.Add(TEXT("Hero"), FText::FromString(Mood.Life.HeroName));
	Names.Add(TEXT("Class"), GloamRules::Class(Mood.Life.HeroClass).Name);
	Names.Add(TEXT("Floor"), Mood.Life.CurrentFloor);
	Names.Add(TEXT("Deepest"), Mood.Life.DeepestFloor);
	Names.Add(TEXT("Tide"), Mood.Life.Tide);
	Names.Add(TEXT("Fell"), FText::FromString(Mood.Life.LastFellBy));
	Names.Add(TEXT("Boss"), GloamRules::Foe(Mood.Life.LastBoss).Name);
	Names.Add(TEXT("Next"), GloamRules::Foe(Mood.NextBoss).Name);
	Names.Add(TEXT("NextFloor"), Mood.NextBossFloor);
	return FText::Format(All[Last].Text, Names);
}

FText GloamFolkLines::Welcome(const FGloamHeroSave& Life, int32 Step)
{
	const bool bOld = Life.Level > 1 || Life.DeepestFloor > 1;
	// The first hero of a new player comes here after two floors, and only two of the five have work for him yet (Rules/GloamFirsts.h).
	if (bOld && Life.DeepestFloor < GloamConst::BossEvery)
	{
		if (Step == 1) { return LOCTEXT("WelcomeEarly2", "Marrow buys what you bring up and sells what others brought. Bram has the bench. The rest of us will have work for you later."); }
		if (Step == 2) { return LOCTEXT("WelcomeEarly3", "When you are ready, the bell hangs behind me. It only knows one direction well."); }
	}
	switch (Step)
	{
	case 0:
		return bOld ? LOCTEXT("WelcomeOld1", "There you are. We tied some rafts together while you were down there. It is called the Mooring, and you are on it.")
			: LOCTEXT("WelcomeNew1", "New lantern. Good. This is the Mooring. It floats, which is more than the rest does.");
	case 1:
		return bOld ? LOCTEXT("WelcomeOld2", "New is this: lenses go into your skills, Pell knows how. Bram has the bench, Tobit keeps a chest for all of you.")
			: LOCTEXT("WelcomeNew2", "Bram has a bench, Pell has glass, Marrow has everything else. Walk around, or do not.");
	case 2:
		return bOld ? LOCTEXT("WelcomeOld3", "And the bell takes you down, to where you were or to any fifth floor you have seen. Mind the tide.")
			: LOCTEXT("WelcomeNew3", "When you are ready, the bell hangs behind me. It only knows one direction well.");
	default:
		return FText::GetEmpty();
	}
}

FText GloamFolkLines::ByTheFire(int32 Roll)
{
	switch (FMath::Abs(Roll) % 8)
	{
	case 0:  return LOCTEXT("Fire1", "I am only resting my eyes. They have been open since the ninth floor.");
	case 1:  return LOCTEXT("Fire2", "You go. I will look after the fire. It is very demanding.");
	case 2:  return LOCTEXT("Fire3", "We should compare notes. Mine got wet.");
	case 3:  return LOCTEXT("Fire4", "I left something for you in the chest. If you find it, it was from me.");
	case 4:  return LOCTEXT("Fire5", "It is odd. I could swear we have never been down there at the same time.");
	case 5:  return LOCTEXT("Fire6", "The cat chose me. I cannot get up now.");
	case 6:  return LOCTEXT("Fire7", "Say hello to the chests for me.");
	default: return LOCTEXT("Fire8", "Still going down? Good. Somebody has to, and today it is not me.");
	}
}

int32 GloamFolkLines::CountFor(EGloamFolk Who)
{
	int32 Count = 0;
	for (const GloamFolkOfMooringLocal::FLine& One : GloamFolkOfMooringLocal::Lines()) { Count += One.Who == Who ? 1 : 0; }
	return Count;
}

// ---------------------------------------------------------------- A person

AGloamMooringPerson::AGloamMooringPerson()
{
	PrimaryActorTick.bCanEverTick = true;
	Trunk = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Trunk"));
	Trunk->InitCapsuleSize(34.f, GloamFolkOfMooringLocal::HalfTall);
	Trunk->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Trunk->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Trunk->SetGenerateOverlapEvents(false);
	Trunk->SetCanEverAffectNavigation(false);
	SetRootComponent(Trunk);
	Figure = CreateDefaultSubobject<UGloamBody>(TEXT("Figure"));
	Figure->SetupAttachment(Trunk);
	StandIn = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StandIn"));
	StandIn->SetupAttachment(Trunk);
	StandIn->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StandIn->SetVisibility(false);
	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Trunk);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetWorldSize(21.f);
	Label->SetTextRenderColor(FColor(226, 190, 128));
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label->SetCastShadow(false);
	Label->SetVisibility(false);
}

void AGloamMooringPerson::Wear(FName Mesh, FName Else, FName Last)
{
	const EGloamStance Stance = EGloamStance::Unarmed;
	if (Figure->Dress(Mesh, Stance) || Figure->Dress(Else, Stance) || Figure->Dress(Last, Stance)) { return; }
	// Dress of a static part writes its transform relative to the capsule, whose middle is 90 above the raft.
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(StandIn, TEXT("SM_TraderFolk")); }
	StandIn->AddRelativeLocation(FVector(0.0, 0.0, -GloamFolkOfMooringLocal::HalfTall));
	StandIn->SetVisibility(true);
}

void AGloamMooringPerson::BeFolk(EGloamFolk InWho)
{
	Who = InWho;
	FullName = GloamRules::FolkName(Who);
	switch (Who)
	{
	case EGloamFolk::Orla:   Wear(TEXT("SK_Orla"), TEXT("SK_Cantor"), TEXT("SK_Wizard")); break;
	case EGloamFolk::Bram:   Wear(TEXT("SK_Bram"), TEXT("SK_Bellwarden"), TEXT("SK_Wizard")); break;
	case EGloamFolk::Pell:   Wear(TEXT("SK_Pell"), TEXT("SK_Wizard"), TEXT("SK_Cantor")); break;
	case EGloamFolk::Marrow: Wear(TEXT("SK_Marrow"), TEXT("SK_Harrier"), TEXT("SK_Wizard")); break;
	default:                 Wear(TEXT("SK_Tobit"), TEXT("SK_Diver"), TEXT("SK_Wizard")); break;
	}
	ActClock = FMath::FRandRange(1.f, 5.f);
}

void AGloamMooringPerson::BeHero(const FGloamHeroSummary& Summary)
{
	bHero = true;
	FullName = FText::FromString(Summary.HeroName);
	Wear(GloamRules::Class(Summary.HeroClass).BodyMesh, TEXT("SK_Wizard"), TEXT("SK_Harrier"));
	Label->SetText(FText::Format(LOCTEXT("Name", "{0}\n{1}"), FullName, FText::Format(LOCTEXT("Level", "level {0}"), Summary.Level)));
	Label->SetVisibility(true);
	ActClock = 0.f;
}

void AGloamMooringPerson::Speak(float Seconds)
{
	TalkLeft = Seconds;
	if (Figure->IsDressed() && !bHero) { Figure->Act(EGloamAct::Talk, Seconds, 0.5f); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Murmur(Who, GetActorLocation() + FVector(0.0, 0.0, 60.0)); }
}

void AGloamMooringPerson::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	using namespace GloamFolkOfMooringLocal;
	if (!bHomeKnown) { bHomeKnown = true; HomeYaw = static_cast<float>(GetActorRotation().Yaw); }
	TalkLeft = FMath::Max(0.f, TalkLeft - DeltaTime);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const double Far = Hero ? FVector::Dist2D(Hero->GetActorLocation(), GetActorLocation()) : 1.0e6;

	const bool bLook = Far < LookReach;
	if (bLook != bLooking)
	{
		bLooking = bLook;
		if (Figure->IsDressed()) { Figure->LookAt(bLook ? Hero : nullptr); }
	}
	if (!bHero)
	{
		// Near: the whole body turns. Else back to the work.
		const float Goal = Far < TurnReach && Far > 60.0 ? static_cast<float>((Hero->GetActorLocation() - GetActorLocation()).Rotation().Yaw) : HomeYaw;
		const float Now = static_cast<float>(GetActorRotation().Yaw);
		const float Off = FMath::FindDeltaAngleDegrees(Now, Goal);
		if (FMath::Abs(Off) > 3.f) { SetActorRotation(FRotator(0.f, Now + FMath::Clamp(Off, -150.f * DeltaTime, 150.f * DeltaTime), 0.f)); }
	}
	else
	{
		// The names face the camera whichever way their owners sit, and fade out of the way when nobody is near.
		Label->SetWorldLocationAndRotation(GetActorLocation() + FVector(0.0, 0.0, 96.0), FRotator(-GloamConst::CameraPitch, GloamConst::CameraYaw + 180.f, 0.f));
		const bool bShow = Far < 1300.0;
		if (Label->IsVisible() != bShow) { Label->SetVisibility(bShow); }
	}

	ActClock -= DeltaTime;
	if (ActClock > 0.f || TalkLeft > 0.f || !Figure->IsDressed()) { return; }
	if (bHero)
	{
		// Long, and begun again a little early, so that nobody stands up in between.
		constexpr float Sitting = 40.f;
		Figure->Act(EGloamAct::Sit, Sitting, 0.5f);
		ActClock = Sitting * 0.9f;
		return;
	}
	const float Roll = FMath::FRand();
	EGloamAct Pick = EGloamAct::Fidget;
	float Seconds = 3.2f;
	if (Who == EGloamFolk::Bram && Roll < 0.6f) { Pick = EGloamAct::Build; Seconds = 2.4f; }
	else if (Who == EGloamFolk::Pell && Roll < 0.6f) { Pick = EGloamAct::Crank; Seconds = 2.8f; }
	else if (Who == EGloamFolk::Orla && Roll < 0.4f) { Pick = EGloamAct::Use; Seconds = 1.8f; }
	else if (Who == EGloamFolk::Marrow && Roll < 0.4f) { Pick = EGloamAct::Cheer; Seconds = 2.4f; }
	Figure->Act(Pick, Seconds, 0.5f);
	ActClock = Seconds + FMath::FRandRange(3.f, 9.f);
}

#undef LOCTEXT_NAMESPACE
