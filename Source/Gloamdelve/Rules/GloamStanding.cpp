#include "Rules/GloamStanding.h"

#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#if __has_include("Rules/GloamLife.h")
#include "Rules/GloamLife.h"
#define GLOAM_HAS_LIFE 1
#else
#define GLOAM_HAS_LIFE 0
#endif

#define LOCTEXT_NAMESPACE "GloamStanding"

namespace GloamStandingLocal
{
	using namespace GloamPowerRules;

	constexpr int32 Outcast = -20;              // what an origin costs with the power it ran away from
	constexpr int32 MostBlows = 400;            // then all are halved

	const TCHAR* const WayWords[] = { TEXT("Thrown"), TEXT("Close"), TEXT("Around"), TEXT("Lasting"), TEXT("Holding") };
	static_assert(UE_ARRAY_COUNT(WayWords) == static_cast<int32>(EWay::Count), "A word for each way");

	// In the order of GloamPowerRules::EBody.
	constexpr EGloamFoeKind Kinds[] = {
		EGloamFoeKind::BrassUsher, EGloamFoeKind::ChimeTender, EGloamFoeKind::ShieldBailiff, EGloamFoeKind::TinWarden,
		EGloamFoeKind::DrownedDiver, EGloamFoeKind::TideCantor, EGloamFoeKind::WickPriest,
		EGloamFoeKind::BombRunner, EGloamFoeKind::HookMan, EGloamFoeKind::LampThief };
	static_assert(UE_ARRAY_COUNT(Kinds) == NumBodies, "A kind for each body");

	FStanding Read(const FGloamHeroSave& Hero)
	{
		FStanding Out;
		const bool bToday = Hero.Powers.TodayOf == Hero.FloorVisits;
		for (int32 i = 0; i < NumPowers; ++i)
		{
			const FName Word = GloamStanding::Id(static_cast<EPower>(i));
			Out.Points[i] = FMath::Clamp(Hero.Powers.Standing.FindRef(Word), -MostStanding, MostStanding);
			Out.Today[i] = bToday ? Hero.Powers.Today.FindRef(Word) : 0;
		}
		return Out;
	}

	FName OutcastBy(const FGloamHeroSave& Hero, FName& OutOrigin)
	{
		OutOrigin = Hero.Life.Origin;
		return OutOrigin.IsNone() ? FName() : GloamLife::PowerAgainst(OutOrigin);
	}
}

// ---------------------------------------------------------------- The save

int32 GloamStanding::Get(const FGloamHeroSave& Hero, EPower Whom) { return Whom < EPower::Count ? GloamStandingLocal::Read(Hero).Points[GloamPowerRules::Index(Whom)] : 0; }

GloamStanding::EMood GloamStanding::Mood(const FGloamHeroSave& Hero, EPower Whom) { return GloamPowerRules::MoodOf(Get(Hero, Whom)); }

int32 GloamStanding::Change(FGloamHeroSave& Hero, EPower Whom, int32 By)
{
	if (Whom >= EPower::Count || By == 0) { return 0; }
	GloamPowerRules::FStanding Now = GloamStandingLocal::Read(Hero);
	const int32 Real = Now.Change(Whom, By);
	if (Real == 0) { return 0; }
	if (Hero.Powers.TodayOf != Hero.FloorVisits)
	{
		Hero.Powers.Today.Reset();
		Hero.Powers.TodayOf = Hero.FloorVisits;
	}
	const int32 i = GloamPowerRules::Index(Whom);
	Hero.Powers.Standing.Add(Id(Whom), Now.Points[i]);
	Hero.Powers.Today.Add(Id(Whom), Now.Today[i]);
	return Real;
}

int32 GloamStanding::PriceShare(const FGloamHeroSave& Hero, EPower Whom) { return Whom < EPower::Count ? GloamPowerRules::PriceOf(Mood(Hero, Whom)) : 1; }

GloamPowerRules::FStart GloamStanding::Start(const FGloamHeroSave& Hero) { return GloamPowerRules::StartOf(static_cast<uint32>(Hero.HeroSeed)); }

GloamStanding::EPower GloamStanding::Best(const FGloamHeroSave& Hero)
{
	EPower Found = EPower::Count;
	int32 Most = 24;                            // from 25 on they know him
	for (int32 i = 0; i < GloamPowerRules::NumPowers; ++i)
	{
		const int32 Points = Get(Hero, static_cast<EPower>(i));
		if (Points > Most) { Most = Points; Found = static_cast<EPower>(i); }
	}
	return Found;
}

GloamStanding::EPower GloamStanding::Worst(const FGloamHeroSave& Hero)
{
	EPower Found = EPower::Count;
	int32 Least = -24;
	for (int32 i = 0; i < GloamPowerRules::NumPowers; ++i)
	{
		const int32 Points = Get(Hero, static_cast<EPower>(i));
		if (Points < Least) { Least = Points; Found = static_cast<EPower>(i); }
	}
	return Found;
}

void GloamStanding::Settle(FGloamHeroSave& Hero)
{
	FName Origin;
	const EPower Whom = FromId(GloamStandingLocal::OutcastBy(Hero, Origin));
	if (Origin.IsNone() || !Hero.Powers.Origin.IsNone()) { return; }       // an origin is chosen once in a life
	Hero.Powers.Origin = Origin;
	if (Whom >= EPower::Count) { return; }
	// Not through Change: this is no deed of today.
	int32& Points = Hero.Powers.Standing.FindOrAdd(Id(Whom));
	Points = FMath::Clamp(Points + GloamStandingLocal::Outcast, -GloamPowerRules::MostStanding, GloamPowerRules::MostStanding);
}

void GloamStanding::Repair(FGloamPowersSave& Powers)
{
	using namespace GloamPowerRules;
	Powers.Standing.Remove(FName());
	for (TPair<FName, int32>& Each : Powers.Standing) { Each.Value = FMath::Clamp(Each.Value, -MostStanding, MostStanding); }
	for (TPair<FName, int32>& Each : Powers.Today) { Each.Value = FMath::Clamp(Each.Value, -MostOnAFloor, MostOnAFloor); }
	for (TPair<FName, int32>& Each : Powers.Ways) { Each.Value = FMath::Clamp(Each.Value, 0, GloamStandingLocal::MostBlows); }
	Powers.HuntedIn = FMath::Max(Powers.HuntedIn, 0);
	Powers.HelpedIn = FMath::Max(Powers.HelpedIn, 0);
	Powers.PursuedIn = FMath::Max(Powers.PursuedIn, 0);
	Powers.DutiesDone = FMath::Max(Powers.DutiesDone, 0);
	Powers.OffersOf = FMath::Max(Powers.OffersOf, 0);
	// A hunt on a floor with a boss, or on no floor, is no hunt.
	if (!Powers.Hunt.Power.IsNone() && (Powers.Hunt.Floor < WarFrom || StepOf(Powers.Hunt.Floor) == FloorsOfDescent)) { Powers.Hunt = FGloamHuntSave(); }
	Powers.Hunt.Name = FMath::Max(Powers.Hunt.Name, 0);
	if (Powers.Hunt.Traits.Num() > 3) { Powers.Hunt.Traits.SetNum(3); }
	const auto Tidy = [](FGloamDutySave& One)
	{
		One.Need = FMath::Clamp(One.Need, 1, 50);
		One.Done = FMath::Clamp(One.Done, 0, One.Need);
		One.Filings = FMath::Clamp(One.Filings, 0, 100000000);
		One.Until = FMath::Max(One.Until, 0);
	};
	if (Powers.Offers.Num() > 3) { Powers.Offers.SetNum(3); }
	for (FGloamDutySave& One : Powers.Offers) { Tidy(One); }
	Tidy(Powers.Duty);
	// Pieces may be of a later version. Only a doubled one goes.
	TArray<FName> Pieces;
	for (const FName Piece : Powers.Pieces) { if (!Piece.IsNone()) { Pieces.AddUnique(Piece); } }
	Powers.Pieces = MoveTemp(Pieces);
}

bool GloamStanding::TakeRoad(FGloamHeroSave& Hero, FName Who, int32 Descent)
{
	if (Who.IsNone() || Descent < 1) { return false; }
	if (Hero.Powers.PursuedIn == Descent && !Hero.Powers.Pursuer.IsNone()) { return Hero.Powers.Pursuer == Who; }
	Hero.Powers.Pursuer = Who;
	Hero.Powers.PursuedIn = Descent;
	return true;
}

// ---------------------------------------------------------------- How he fights

GloamPowerRules::EWay GloamStanding::WayOf(EGloamSpell Skill)
{
	using GloamPowerRules::EWay;
	switch (Skill)
	{
	// Whatever pulls, roots or throws down. The rest is told by its numbers, so skills of later classes need no line here.
	case EGloamSpell::AnchorToss:
	case EGloamSpell::BellSlam:
	case EGloamSpell::ReelSnare:
	case EGloamSpell::PinningHarpoon:
	case EGloamSpell::HookAndPull:
	case EGloamSpell::Undertow:
	case EGloamSpell::RimeLattice:
	case EGloamSpell::AnvilDrop:
	case EGloamSpell::BramblePatch:
	case EGloamSpell::RootKnot:
	case EGloamSpell::CanopyFall:
	case EGloamSpell::Thunderclap:
	case EGloamSpell::BoneChime:
	case EGloamSpell::FuneralPyre:
	case EGloamSpell::MagnetCrank:     return EWay::Holding;
	default:                           break;
	}
	const FGloamSpellNumbers Row = GloamRules::SpellNumbers(Skill, 1);
	if (Row.Seconds >= 3.f) { return EWay::Lasting; }
	if (Row.Range <= 250.f) { return Row.Radius >= 300.f ? EWay::Around : EWay::Close; }
	return Row.Radius >= 150.f ? EWay::Around : EWay::Thrown;
}

void GloamStanding::CountWay(FGloamHeroSave& Hero, EGloamSpell Skill, int32 Struck)
{
	if (Skill == EGloamSpell::None || Skill >= EGloamSpell::Count || Struck <= 0) { return; }
	int32& Blows = Hero.Powers.Ways.FindOrAdd(GloamStandingLocal::WayWords[static_cast<int32>(WayOf(Skill))]);
	Blows += FMath::Min(Struck, 5);
	if (Blows < GloamStandingLocal::MostBlows) { return; }
	for (TPair<FName, int32>& Each : Hero.Powers.Ways) { Each.Value /= 2; }
}

GloamPowerRules::EWay GloamStanding::MostUsed(const FGloamHeroSave& Hero)
{
	int32 Best = 0;
	int32 Most = 0;
	for (int32 i = 0; i < static_cast<int32>(GloamPowerRules::EWay::Count); ++i)
	{
		const int32 Blows = Hero.Powers.Ways.FindRef(GloamStandingLocal::WayWords[i]);
		if (Blows > Most) { Most = Blows; Best = i; }
	}
	if (Most == 0) { Best = static_cast<int32>(WayOf(Hero.Buttons.Num() > 0 ? Hero.Buttons[0] : EGloamSpell::None)); }
	return static_cast<GloamPowerRules::EWay>(Best);
}

// ---------------------------------------------------------------- Names

FName GloamStanding::Id(EPower Whom) { return Whom < EPower::Count ? FName(ANSI_TO_TCHAR(GloamPowerRules::WordOf(Whom))) : FName(); }

GloamStanding::EPower GloamStanding::FromId(FName Word)
{
	for (int32 i = 0; i < GloamPowerRules::NumPowers; ++i) { if (!Word.IsNone() && Id(static_cast<EPower>(i)) == Word) { return static_cast<EPower>(i); } }
	return EPower::Count;
}

EGloamSide GloamStanding::SideOf(EPower Whom)
{
	switch (Whom)
	{
	case EPower::Office: return EGloamSide::BrassOffice;
	case EPower::Choir:  return EGloamSide::LowChoir;
	case EPower::Hands:  return EGloamSide::FreeHands;
	default:             return EGloamSide::Below;
	}
}

GloamStanding::EPower GloamStanding::Of(EGloamSide Side)
{
	switch (Side)
	{
	case EGloamSide::BrassOffice: return EPower::Office;
	case EGloamSide::LowChoir:    return EPower::Choir;
	case EGloamSide::FreeHands:   return EPower::Hands;
	default:                      return EPower::Count;
	}
}

GloamStanding::EPower GloamStanding::OfKind(EGloamFoeKind Kind) { return Of(GloamSides::PowerOf(Kind)); }

FText GloamStanding::Name(EPower Whom)
{
	switch (Whom)
	{
	case EPower::Office: return LOCTEXT("Office", "the Brass Office");
	case EPower::Choir:  return LOCTEXT("Choir", "the Low Choir");
	case EPower::Hands:  return LOCTEXT("Hands", "the Free Hands");
	default:             return LOCTEXT("Nobody", "nobody");
	}
}

FText GloamStanding::Title(EPower Whom)
{
	switch (Whom)
	{
	case EPower::Office: return LOCTEXT("OfficeTitle", "The Brass Office");
	case EPower::Choir:  return LOCTEXT("ChoirTitle", "The Low Choir");
	case EPower::Hands:  return LOCTEXT("HandsTitle", "The Free Hands");
	default:             return LOCTEXT("NobodyTitle", "Nobody");
	}
}

FText GloamStanding::MoodName(EMood Mood)
{
	switch (Mood)
	{
	case EMood::Hunted:   return LOCTEXT("Hunted", "They hunt you");
	case EMood::Disliked: return LOCTEXT("Disliked", "They dislike you");
	case EMood::Known:    return LOCTEXT("Known", "They let you pass");
	case EMood::Trusted:  return LOCTEXT("Trusted", "They come when you call");
	default:              return LOCTEXT("Stranger", "They do not know you");
	}
}

FLinearColor GloamStanding::Colour(EPower Whom)
{
	switch (Whom)
	{
	case EPower::Office: return FLinearColor(1.00f, 0.72f, 0.26f);
	case EPower::Choir:  return FLinearColor(0.30f, 0.80f, 0.86f);
	case EPower::Hands:  return FLinearColor(0.80f, 0.42f, 0.92f);
	default:             return FLinearColor::White;
	}
}

EGloamFoeKind GloamStanding::KindOf(GloamPowerRules::EBody Body) { return Body < GloamPowerRules::EBody::Count ? GloamStandingLocal::Kinds[static_cast<int32>(Body)] : EGloamFoeKind::BrassUsher; }

bool GloamStanding::BodyOf(EGloamFoeKind Kind, GloamPowerRules::EBody& Out)
{
	for (int32 i = 0; i < GloamPowerRules::NumBodies; ++i)
	{
		if (GloamStandingLocal::Kinds[i] == Kind)
		{
			Out = static_cast<GloamPowerRules::EBody>(i);
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------- With a hero in the world

int32 GloamStanding::Tell(const UObject* WorldContext, EPower Whom, int32 By)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(WorldContext);
	if (!Hero || Whom >= EPower::Count) { return 0; }
	const EMood Before = Mood(Hero->Data(), Whom);
	int32 Real = 0;
	Hero->Change([&Real, Whom, By](FGloamHeroSave& Data)
	{
		Real = Change(Data, Whom, By);
		return Real != 0;
	});
	UGloamUi* Ui = UGloamUi::Get(WorldContext);
	if (Real == 0 || !Ui) { return Real; }
	const FText Number = FText::AsNumber(Real, &FNumberFormattingOptions().SetAlwaysSign(true));
	const EMood Now = Mood(Hero->Data(), Whom);
	Ui->Toast(Now == Before ? FText::Format(LOCTEXT("Changed", "{0} with {1}"), Number, Name(Whom))
		: FText::Format(LOCTEXT("ChangedMood", "{0} with {1}. {2}"), Number, Name(Whom), MoodName(Now)), Colour(Whom));
	return Real;
}

#undef LOCTEXT_NAMESPACE
