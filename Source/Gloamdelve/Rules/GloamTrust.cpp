#include "Rules/GloamTrust.h"

#include "Rules/GloamDice.h"

#define LOCTEXT_NAMESPACE "GloamTrust"

namespace GloamTrustLocal
{
	using EWho = EGloamCompanion;

	// Own dice, see GloamDice::EWho: the value goes into the dice and is never changed.
	constexpr GloamDice::EWho TemperDice = static_cast<GloamDice::EWho>(0x54656D00);
	constexpr GloamDice::EWho SecretDice = static_cast<GloamDice::EWho>(0x53656300);

	const FName Names[] = { NAME_None, TEXT("Wenna"), TEXT("Isolt"), TEXT("Corvin"), TEXT("Biscuit"), TEXT("OldNan"), TEXT("Young") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EWho::Count), "One name for each");

	// What may be dealt to each: five likes and four dislikes that suit them. Never the same in both.
	struct FPool
	{
		FName Likes[5];
		FName Dislikes[4];
	};
	const FPool& Pool(EWho Who)
	{
		static const FPool Pools[] = {
			{},
			{ { TEXT("LeaderFelled"), TEXT("BackToWall"), TEXT("CleanFloor"), TEXT("Improved"), TEXT("RoomUsed") },                 // Wenna
				{ TEXT("HurriedFloor"), TEXT("BeastFelled"), TEXT("BigReaction"), TEXT("LateDodge") } },
			{ { TEXT("RoomUsed"), TEXT("LateDodge"), TEXT("HurriedFloor"), TEXT("BeastFelled"), TEXT("BigReaction") },              // Isolt
				{ TEXT("CleanFloor"), TEXT("Improved"), TEXT("BackToWall"), TEXT("PartsGathered") } },
			{ { TEXT("PartsGathered"), TEXT("AnimalPetted"), TEXT("Improved"), TEXT("BigReaction"), TEXT("CleanFloor") },           // Corvin
				{ TEXT("BeastFelled"), TEXT("HurriedFloor"), TEXT("EliteFelled"), TEXT("BackToWall") } },
			{ { TEXT("AnimalPetted"), TEXT("HurriedFloor"), TEXT("LateDodge"), TEXT("EliteFelled"), TEXT("LeaderFelled") },         // Biscuit
				{ TEXT("BeastFelled"), TEXT("BigReaction"), TEXT("Improved"), TEXT("RoomUsed") } },
			{ { TEXT("CleanFloor"), TEXT("PartsGathered"), TEXT("BackToWall"), TEXT("EliteFelled"), TEXT("BeastFelled") },          // Old Nan
				{ TEXT("LateDodge"), TEXT("HurriedFloor"), TEXT("AnimalPetted"), TEXT("RoomUsed") } },
			{ { TEXT("AnimalPetted"), TEXT("EliteFelled"), TEXT("LateDodge"), TEXT("PartsGathered"), TEXT("CleanFloor") },          // a young one
				{ TEXT("BeastFelled"), TEXT("BigReaction"), TEXT("BackToWall"), TEXT("Improved") } },
		};
		static_assert(UE_ARRAY_COUNT(Pools) == static_cast<int32>(EWho::Count), "One pool for each");
		return Pools[Who > EWho::None && Who < EWho::Count ? GloamIndex(Who) : 0];
	}

	// The young ones have opinions of their own, each a different one.
	int32 WhichDice(const FGloamHeroSave& Hero, EWho Who) { return Who == EWho::Young ? 100 + Hero.Company.YoungAlong : GloamIndex(Who); }

	float Sound(float Value, float Low, float High, float Else) { return FMath::IsFinite(Value) ? FMath::Clamp(Value, Low, High) : Else; }
}

// ---------------------------------------------------------------- Names

FName GloamTrust::IdOf(EGloamCompanion Who) { return Who > EGloamCompanion::None && Who < EGloamCompanion::Count ? GloamTrustLocal::Names[GloamIndex(Who)] : FName(); }

EGloamCompanion GloamTrust::WhoIs(FName Id)
{
	for (int32 Index = 1; Index < GloamCount<EGloamCompanion>(); ++Index)
	{
		if (GloamTrustLocal::Names[Index] == Id) { return static_cast<EGloamCompanion>(Index); }
	}
	return EGloamCompanion::None;
}

bool GloamTrust::IsOneOfFive(EGloamCompanion Who) { return Who > EGloamCompanion::None && Who <= EGloamCompanion::OldNan; }

const FGloamBond& GloamTrust::Bond(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	static const FGloamBond Empty;
	const FName Id = IdOf(Who);
	const FGloamBond* Found = Id.IsNone() ? nullptr : Hero.Company.Bonds.FindByPredicate([Id](const FGloamBond& Each) { return Each.Who == Id; });
	return Found ? *Found : Empty;
}

FGloamBond& GloamTrust::BondFor(FGloamHeroSave& Hero, EGloamCompanion Who)
{
	const FName Id = IdOf(Who);
	check(!Id.IsNone());
	if (FGloamBond* Found = Hero.Company.Bonds.FindByPredicate([Id](const FGloamBond& Each) { return Each.Who == Id; })) { return *Found; }
	FGloamBond& New = Hero.Company.Bonds.AddDefaulted_GetRef();
	New.Who = Id;
	return New;
}

float GloamTrust::Now(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	const FGloamCompanionState* State = Hero.Companions.Find(Who);
	return State ? GloamTrustLocal::Sound(State->Liking, Least, Most, 0.f) : 0.f;
}

float GloamTrust::Best(const FGloamHeroSave& Hero, EGloamCompanion Who) { return FMath::Max(Now(Hero, Who), Bond(Hero, Who).Best); }

// ---------------------------------------------------------------- Opinions

const TArray<GloamTrust::FDeed>& GloamTrust::Deeds()
{
	static const TArray<FDeed> All = {
		{ TEXT("LeaderFelled"), 3.f, LOCTEXT("LeaderGood", "felling the one who gives the orders"), LOCTEXT("LeaderBad", "going for whoever gives the orders") },
		{ TEXT("EliteFelled"), 2.f, LOCTEXT("EliteGood", "felling elites"), LOCTEXT("EliteBad", "picking fights with elites") },
		{ TEXT("LateDodge"), 1.f, LOCTEXT("LateGood", "stepping aside at the last moment"), LOCTEXT("LateBad", "waiting until the last moment") },
		{ TEXT("RoomUsed"), 2.f, LOCTEXT("RoomGood", "letting the room strike three at once"), LOCTEXT("RoomBad", "dropping rooms on people") },
		{ TEXT("BeastFelled"), 4.f, LOCTEXT("BeastGood", "bringing down a rare beast"), LOCTEXT("BeastBad", "hunting rare beasts") },
		{ TEXT("Improved"), 3.f, LOCTEXT("ImprovedGood", "gear that is looked after"), LOCTEXT("ImprovedBad", "fussing over gear") },
		{ TEXT("AnimalPetted"), 2.f, LOCTEXT("PettedGood", "a kind hand for an animal"), LOCTEXT("PettedBad", "petting every animal in the harbor") },
		{ TEXT("BackToWall"), 3.f, LOCTEXT("BackGood", "felling three with next to no life left"), LOCTEXT("BackBad", "fighting on with next to no life left") },
		{ TEXT("CleanFloor"), 5.f, LOCTEXT("CleanGood", "leaving nobody standing on a floor"), LOCTEXT("CleanBad", "staying until nobody stands") },
		{ TEXT("HurriedFloor"), 4.f, LOCTEXT("HurryGood", "a floor behind you in under three minutes"), LOCTEXT("HurryBad", "rushing through a floor") },
		{ TEXT("BigReaction"), 2.f, LOCTEXT("ReactionGood", "one reaction that reaches four"), LOCTEXT("ReactionBad", "reactions that go off in all directions") },
		{ TEXT("PartsGathered"), 3.f, LOCTEXT("PartsGood", "four useful things carried home from a floor"), LOCTEXT("PartsBad", "picking up everything that lies about") },
	};
	return All;
}

const GloamTrust::FDeed* GloamTrust::Deed(FName Id) { return Deeds().FindByPredicate([Id](const FDeed& Each) { return Each.Id == Id; }); }

int32 GloamTrust::Tempers() { return 5 * 4 / 2 * 4; }

void GloamTrust::Temper(const FGloamHeroSave& Hero, EGloamCompanion Who, FName OutLikes[2], FName& OutDislike)
{
	const GloamTrustLocal::FPool& From = GloamTrustLocal::Pool(Who);
	const FRandomStream Rng = GloamDice::Stream(Hero.HeroSeed, GloamTrustLocal::TemperDice, GloamTrustLocal::WhichDice(Hero, Who));
	const int32 First = Rng.RandHelper(5);
	const int32 Second = (First + 1 + Rng.RandHelper(4)) % 5;
	OutLikes[0] = From.Likes[FMath::Min(First, Second)];
	OutLikes[1] = From.Likes[FMath::Max(First, Second)];
	OutDislike = From.Dislikes[Rng.RandHelper(4)];
}

float GloamTrust::Worth(const FGloamHeroSave& Hero, EGloamCompanion Who, FName DeedId)
{
	const FDeed* What = IdOf(Who).IsNone() ? nullptr : Deed(DeedId);
	if (!What) { return 0.f; }
	FName Likes[2];
	FName Dislike;
	Temper(Hero, Who, Likes, Dislike);
	float Out = DeedId == Likes[0] || DeedId == Likes[1] ? What->By : DeedId == Dislike ? -FMath::Max(What->By - 1.f, What->By * 0.5f) : 0.f;
	// Whoever has told what they want sees it when somebody does it, even if they used to shake their head at it.
	const FGloamBond& Between = Bond(Hero, Who);
	const FSecret* Told = Between.bSecret && !Between.bWishDone ? SecretOf(Hero, Who) : nullptr;
	if (Told && Told->Wish == DeedId) { Out = FMath::Max(Out, WishBeat); }
	return Out;
}

GloamTrust::FMoved GloamTrust::Move(FGloamHeroSave& Hero, EGloamCompanion Who, float By, float& InOutSpent, float MostAFloor)
{
	FMoved Out;
	FGloamCompanionState* State = IdOf(Who).IsNone() ? nullptr : Hero.Companions.Find(Who);
	if (!State || !State->bKnown || !FMath::IsFinite(By) || By == 0.f) { return Out; }
	FGloamBond& Between = BondFor(Hero, Who);
	const float Before = Now(Hero, Who);
	const float Bottom = !Between.Ending.IsNone() ? FMath::Min(AfterEnding, Before) : IsOneOfFive(Who) ? Least : 0.f;
	const float Step = FMath::Clamp(By, FMath::Min(-MostAFloor - InOutSpent, 0.f), FMath::Max(MostAFloor - InOutSpent, 0.f));
	State->Liking = FMath::Clamp(Before + Step, Bottom, Most);
	Out.By = State->Liking - Before;
	InOutSpent += Out.By;
	const float BestBefore = FMath::Max(Between.Best, Before);
	Between.Best = FMath::Max(BestBefore, State->Liking);
	for (const float Mark : { 30.f, 70.f }) { Out.bSkill = Out.bSkill || (IsOneOfFive(Who) && BestBefore < Mark && Between.Best >= Mark); }
	Out.bFull = BestBefore < Most && Between.Best >= Most;
	if (Out.bFull) { State->bKeepsake = true; }
	if (State->Liking > 0.f) { Between.bWarned = false; }
	return Out;
}

void GloamTrust::Lean(FGloamHeroSave& Hero, EGloamCompanion Who, int32 Which, int32 By)
{
	if (!IsOneOfFive(Who) || Which < 0 || Which > 1 || !Hero.Companions.Contains(Who)) { return; }
	FGloamBond& Between = BondFor(Hero, Who);
	int32& Tally = Which == 0 ? Between.LeanA : Between.LeanB;
	Tally = FMath::Clamp(Tally + By, 0, 100000);
}

GloamTrust::FMoved GloamTrust::Did(FGloamHeroSave& Hero, EGloamCompanion Who, FName DeedId, float& InOutSpent, float AnimalFactor)
{
	FMoved Out;
	if (!Deed(DeedId) || !IsHere(Hero, Who)) { return Out; }
	// Who they become follows from what they see, whether they liked it or not. By its weight: a rare beast says more than one step aside.
	if (const FEnding* Two = Endings(Who))
	{
		for (int32 Which = 0; Which < 2; ++Which) { if (Two[Which].For.Contains(DeedId)) { Lean(Hero, Who, Which, FMath::RoundToInt32(Deed(DeedId)->By)); } }
	}
	const bool bAnimal = Who >= EGloamCompanion::Biscuit;
	float By = Worth(Hero, Who, DeedId);
	if (By > 0.f && bAnimal) { By *= GloamTrustLocal::Sound(AnimalFactor, 1.f, 3.f, 1.f); }
	// Towards the wish it counts even when the floor has given all the trust it can.
	bool bStep = false;
	bool bDone = false;
	{
		FGloamBond& Between = BondFor(Hero, Who);
		const FSecret* Told = Between.bSecret && !Between.bWishDone ? SecretOf(Hero, Who) : nullptr;
		if (Told && Told->Wish == DeedId)
		{
			bStep = true;
			if (++Between.Wish >= Told->Need)
			{
				Between.bWishDone = bDone = true;
				(Told->Lean == 0 ? Between.LeanA : Between.LeanB) += WishLean;
			}
		}
	}
	if (By != 0.f) { Out = Move(Hero, Who, By, InOutSpent); }
	if (bDone)
	{
		float Free = 0.f;                                   // a promise kept is not one of the small things of a floor
		const FMoved More = Move(Hero, Who, WishGift, Free);
		Out.By += More.By;
		Out.bSkill = Out.bSkill || More.bSkill;
		Out.bFull = Out.bFull || More.bFull;
	}
	Out.bWishStep = bStep;
	Out.bWishDone = bDone;
	return Out;
}

// ---------------------------------------------------------------- Leaving and coming back

bool GloamTrust::IsHere(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	const FGloamCompanionState* State = Hero.Companions.Find(Who);
	const FName Id = IdOf(Who);
	if (Id.IsNone() || !State || !State->bKnown || Bond(Hero, Who).bAway) { return false; }
	if (Who == EGloamCompanion::Young)
	{
		const int32 Along = Hero.Company.YoungAlong;
		const FGloamYoungOne* One = Hero.Company.Young.FindByPredicate([Along](const FGloamYoungOne& Each) { return Along > 0 && Each.Id == Along; });
		return One && One->EggFloors <= 0 && !Hero.Company.Jobs.ContainsByPredicate([Along](const FGloamJobRun& Each) { return Each.Young == Along && Each.Floors > 0; });
	}
	return !Hero.Company.Jobs.ContainsByPredicate([Id](const FGloamJobRun& Each) { return Each.Who == Id && Each.Floors > 0; });
}

bool GloamTrust::MayWarn(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	return IsOneOfFive(Who) && IsHere(Hero, Who) && Now(Hero, Who) <= WarnAt && !Bond(Hero, Who).bWarned;
}

bool GloamTrust::Warn(FGloamHeroSave& Hero, EGloamCompanion Who)
{
	if (!MayWarn(Hero, Who)) { return false; }
	BondFor(Hero, Who).bWarned = true;
	return true;
}

bool GloamTrust::WantsAway(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	return IsOneOfFive(Who) && IsHere(Hero, Who) && Now(Hero, Who) <= Least && Bond(Hero, Who).Ending.IsNone();
}

bool GloamTrust::GoAway(FGloamHeroSave& Hero, EGloamCompanion Who)
{
	if (!WantsAway(Hero, Who)) { return false; }
	FGloamBond& Between = BondFor(Hero, Who);
	Between.bAway = true;
	Between.AwayFloors = 0;
	Between.Amends = 0.f;
	if (Hero.With == Who) { Hero.With = EGloamCompanion::None; }
	return true;
}

void GloamTrust::Amend(FGloamHeroSave& Hero, EGloamCompanion Who, FName DeedId)
{
	if (!Bond(Hero, Who).bAway) { return; }
	// They hear of it. What they do not like is not told to them as well: they are angry enough.
	const float By = Worth(Hero, Who, DeedId);
	if (By > 0.f) { FGloamBond& Between = BondFor(Hero, Who); Between.Amends = FMath::Min(Between.Amends + By, 100.f); }
}

void GloamTrust::FloorDone(FGloamHeroSave& Hero, TArray<EGloamCompanion>& OutBack)
{
	Hero.Company.FloorsDone = FMath::Min(Hero.Company.FloorsDone + 1, 1000000000);
	for (FGloamBond& Each : Hero.Company.Bonds)
	{
		const EGloamCompanion Who = WhoIs(Each.Who);
		FGloamCompanionState* State = Hero.Companions.Find(Who);
		if (!Each.bAway || !IsOneOfFive(Who) || !State) { continue; }
		++Each.AwayFloors;
		const bool bWon = Each.AwayFloors >= AwayLeast && Each.Amends >= AmendsNeed;
		if (!bWon && Each.AwayFloors < AwayMost) { continue; }
		State->Liking = bWon ? BackAt : BackAnyway;
		Each.bAway = false;
		Each.bWarned = false;
		Each.AwayFloors = 0;
		Each.Amends = 0.f;
		OutBack.Add(Who);
	}
}

// ---------------------------------------------------------------- The secret

const GloamTrust::FSecret* GloamTrust::SecretOf(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	const TArray<FSecret>& All = Secrets(Who);
	return All.Num() == 0 ? nullptr : &All[GloamDice::Stream(Hero.HeroSeed, GloamTrustLocal::SecretDice, GloamIndex(Who)).RandHelper(All.Num())];
}

bool GloamTrust::MayTell(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	return IsOneOfFive(Who) && IsHere(Hero, Who) && Now(Hero, Who) >= SecretAt && !Bond(Hero, Who).bSecret && SecretOf(Hero, Who);
}

bool GloamTrust::Tell(FGloamHeroSave& Hero, EGloamCompanion Who)
{
	if (!MayTell(Hero, Who)) { return false; }
	const int32 Which = SecretOf(Hero, Who)->Lean;
	BondFor(Hero, Who).bSecret = true;
	Lean(Hero, Who, Which, WishLean);
	return true;
}

// ---------------------------------------------------------------- Who they become

const GloamTrust::FEnding* GloamTrust::EndingOf(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	const FEnding* Two = Endings(Who);
	const FName Id = Bond(Hero, Who).Ending;
	return !Two || Id.IsNone() ? nullptr : Two[0].Id == Id ? &Two[0] : Two[1].Id == Id ? &Two[1] : nullptr;
}

bool GloamTrust::MayEnd(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	return IsOneOfFive(Who) && IsHere(Hero, Who) && Now(Hero, Who) >= Most && Bond(Hero, Who).Ending.IsNone();
}

int32 GloamTrust::OwnWish(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	const FGloamBond& Between = Bond(Hero, Who);
	if (Between.LeanA != Between.LeanB) { return Between.LeanA > Between.LeanB ? 0 : 1; }
	const FSecret* Theirs = SecretOf(Hero, Who);
	return Theirs ? Theirs->Lean : 0;
}

bool GloamTrust::MayTurn(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	const FGloamBond& Between = Bond(Hero, Who);
	const int32 All = Between.LeanA + Between.LeanB;
	return All < 18 || FMath::Abs(Between.LeanA - Between.LeanB) * 4 <= All;
}

bool GloamTrust::End(FGloamHeroSave& Hero, EGloamCompanion Who, int32 Which)
{
	const FEnding* Two = Endings(Who);
	if (!Two || Which < 0 || Which > 1 || !MayEnd(Hero, Who) || (Which != OwnWish(Hero, Who) && !MayTurn(Hero, Who))) { return false; }
	BondFor(Hero, Who).Ending = Two[Which].Id;
	return true;
}

GloamTrust::FTuned GloamTrust::Tuned(FName Ending)
{
	FTuned Out;
	const auto Is = [Ending](const TCHAR* Id) { return Ending == FName(Id); };
	if (Is(TEXT("WennaDoor")))          { Out.HoldSeconds = 4.5f; Out.DoorWidth = 150.f; }
	else if (Is(TEXT("WennaKnocker")))  { Out.Blow = 1.2f; Out.NotTodayHarm = 0.8f; Out.NotTodayStun = 1.4f; }
	else if (Is(TEXT("IsoltAnchor")))   { Out.PinCount = 2; Out.PinSeconds = 2.2f; }
	else if (Is(TEXT("IsoltHarpoon")))  { Out.TideShots = 8; }
	else if (Is(TEXT("CorvinLight")))   { Out.LightMend = 0.08f; Out.LightBelow = 0.65f; }
	else if (Is(TEXT("CorvinDark")))    { Out.NightSeconds = 3.f; Out.Every[2] = 0.85f; }
	else if (Is(TEXT("BiscuitGuard")))  { Out.Blow = 1.25f; Out.Every[1] = 0.8f; }
	else if (Is(TEXT("BiscuitFetch")))  { Out.FetchReach = 2000.f; Out.HowlSeconds = 7.f; }
	else if (Is(TEXT("NanShell")))      { Out.ShellFrom = 0.09f; Out.Every[0] = 0.8f; }
	else if (Is(TEXT("NanClaw")))       { Out.SnipHarm = 2.6f; Out.Every[2] = 0.8f; }
	return Out;
}

// On paper, in points of one per cent of the hero's harm or life. Harm is measured in the hero's weapon damage a second: a hero with
// a kit of his level deals about four, which makes a companion's third 8 to 15 per cent. Every share below was chosen on the side
// that makes an ending look stronger than it is.
float GloamTrust::PointsOf(EGloamCompanion Who, FName Ending)
{
	constexpr float HeroHarm = 4.f;
	constexpr float Busy = 0.8f;                            // of a fight in which the companion strikes at all
	const FTuned Old;
	const FTuned New = Tuned(Ending);
	const auto Harm = [](float Multiples) { return 100.f * Multiples / HeroHarm; };
	const auto Blows = [&](float Blow, float Every) { return Harm((New.Blow - Old.Blow) * Blow / Every * Busy); };
	switch (Who)
	{
	case EGloamCompanion::Wenna:
	{
		// A quarter of all harm to the hero comes flying, and a wider door catches a fifth more of it.
		const float Before = Old.HoldSeconds / 14.f * 0.75f;
		const float After = New.HoldSeconds / (14.f * New.Every[0]) * FMath::Min(0.75f * (New.DoorWidth > Old.DoorWidth ? 1.2f : 1.f), 1.f);
		return Blows(0.30f, 1.2f) + 100.f * 0.25f * (After - Before) + Harm((New.NotTodayHarm - Old.NotTodayHarm) / 14.f)
			+ 100.f * 0.4f * (New.NotTodayStun - Old.NotTodayStun) / 14.f;
	}
	case EGloamCompanion::Isolt:
		// One foe of four pinned does no harm while it lasts, three of four times before it would have.
		return Blows(0.45f, 1.0f) + 100.f * 0.25f * 0.75f * (New.PinSeconds * New.PinCount - Old.PinSeconds) / 12.f * 0.7f
			+ Harm((New.TideShots - Old.TideShots) * 0.8f * 1.3f / 25.f) * 0.8f;
	case EGloamCompanion::Corvin:
		// A light every 24 s in the fights that go badly, one of three; the dark takes nine tenths of the harm of four foes.
		return Blows(0.30f, 1.1f) + 100.f * (New.LightMend * 1.25f - Old.LightMend) * (New.LightBelow > Old.LightBelow ? 1.f : 0.8f) * 0.5f
			+ 100.f * 0.9f * 0.5f * (New.NightSeconds / (30.f * New.Every[2]) - Old.NightSeconds / 30.f);
	case EGloamCompanion::Biscuit:
		return Blows(0.35f, 0.8f) * 0.6f + (New.Every[1] < Old.Every[1] ? 0.8f : 0.f)
			+ (8.f + 0.4f * 10.f) * (New.HowlSeconds - Old.HowlSeconds) / 24.f + (New.FetchReach > Old.FetchReach ? 0.5f : 0.f);
	case EGloamCompanion::OldNan:
	{
		// Half of a large blow of 15 in 100, one in each 12 s at best, in a fight of 30 s in which the hero loses about his life once.
		const auto Held = [](const FTuned& T) { return 0.5f * 0.15f / FMath::Max(12.f * T.Every[0], 9.f) * 30.f * (T.ShellFrom < 0.12f ? 0.36f : 0.32f); };
		return Blows(0.55f, 1.6f) + 100.f * (Held(New) - Held(Old)) + Harm(New.SnipHarm / (14.f * New.Every[2]) - Old.SnipHarm / 14.f);
	}
	default: return 0.f;
	}
}

// ---------------------------------------------------------------- Any save

void GloamTrust::Repair(FGloamHeroSave& Hero)
{
	using GloamTrustLocal::Sound;
	FGloamCompany& All = Hero.Company;
	All.FloorsDone = FMath::Max(All.FloorsDone, 0);
	TArray<FName> Seen;
	for (int32 Index = 0; Index < All.Bonds.Num();)
	{
		FGloamBond& Each = All.Bonds[Index];
		if (Each.Who.IsNone() || Seen.Contains(Each.Who)) { All.Bonds.RemoveAt(Index); continue; }
		Seen.Add(Each.Who);
		++Index;
		Each.Best = Sound(Each.Best, 0.f, Most, 0.f);
		Each.Amends = Sound(Each.Amends, 0.f, 100.f, 0.f);
		Each.AwayFloors = FMath::Clamp(Each.AwayFloors, 0, AwayMost);
		Each.Wish = FMath::Max(Each.Wish, 0);
		Each.LeanA = FMath::Clamp(Each.LeanA, 0, 100000);
		Each.LeanB = FMath::Clamp(Each.LeanB, 0, 100000);
		const EGloamCompanion Who = WhoIs(Each.Who);
		if (!IsOneOfFive(Who)) { Each.bAway = false; continue; }
		if (!Each.Ending.IsNone()) { Each.bAway = false; }
	}
	// Heroes from before there was a bond: what is open stays open.
	for (TPair<EGloamCompanion, FGloamCompanionState>& Pair : Hero.Companions)
	{
		if (!IdOf(Pair.Key).IsNone() && Pair.Value.bKnown)
		{
			const float Trust = Now(Hero, Pair.Key);
			FGloamBond& Between = BondFor(Hero, Pair.Key);
			Between.Best = FMath::Max3(Between.Best, Trust, 0.f);
		}
	}
	if (Hero.With != EGloamCompanion::None && !IsHere(Hero, Hero.With)) { Hero.With = EGloamCompanion::None; }
}

#undef LOCTEXT_NAMESPACE
