#include "Rules/GloamPathRowsHarrier.h"

#include "GloamRules.h"

#define LOCTEXT_NAMESPACE "GloamPathsHarrier"

namespace GloamHarrierWaysLocal
{
	constexpr float BarbPeriod = 0.34f;       // seconds between two old barbs
	constexpr float DrawRest = 0.40f;         // Long Draw: share of that before the next draw begins
	constexpr float DrawLead = 0.06f;

	float Grown(int32 Learned)
	{
		return static_cast<float>(FMath::Clamp(Learned - GloamPaths::FirstRank, 0, GloamConst::MaxRank - GloamPaths::FirstRank));
	}

	// ---- Who is caught, by the shape of the blow and by the case. Everything below is a rule of thumb, the same one for the old
	// skill and for its paths; the bouts of part 7.3 are the real measure.

	float InRound(EGloamHarrierCase Case, float Radius)
	{
		switch (Case)
		{
		case EGloamHarrierCase::Ring: return FMath::Clamp(8.f * FMath::Square((Radius + 35.f) / 300.f), 1.f, 8.f);
		case EGloamHarrierCase::Line: return FMath::Clamp(2.f * (Radius + 35.f) / 200.f, 1.f, 6.f);
		default:                      return 1.f;
		}
	}

	// A line from the hero through the foe that he aims at.
	float OnWay(EGloamHarrierCase Case, float Length, float HalfWidth)
	{
		switch (Case)
		{
		case EGloamHarrierCase::Ring: return FMath::Clamp(8.f * FMath::Min(Length, 650.f) * 2.f * (HalfWidth + 35.f) / (UE_PI * 90000.f), 1.f, 8.f);
		case EGloamHarrierCase::Line: return 1.f + FMath::Min(Length / 200.f, 5.f) * FMath::Min((HalfWidth + 35.f) / 135.f, 1.f);
		default:                      return 1.f;
		}
	}

	float Pick(EGloamHarrierCase Case, float One, float Ring, float Line)
	{
		return Case == EGloamHarrierCase::One ? One : (Case == EGloamHarrierCase::Ring ? Ring : Line);
	}
}

FGloamHarrierWay GloamHarrierWays::Of(FName Id, int32 Learned, int32 Rank)
{
	const float K = GloamHarrierWaysLocal::Grown(Learned);
	const bool bTen = Rank >= 10;
	const float Lamp = 1.f + 0.11f * FMath::Max(Rank - 1, 0);        // grows as the scorch of the old lamp does: 2 at rank 10
	FGloamHarrierWay W;
	if (Id == FName(TEXT("LongDraw")))
	{
		W.Main = 2.85f + 0.005f * K;   // fully drawn
		W.Side = 0.60f;                // a tap
		W.Every = 0.85f;               // seconds to draw
		W.Hold = 1.5f;                 // stays drawn so long, then goes by itself
		W.Reach = 1900.f;
		W.Radius = 18.f;               // half the width of the way it takes
		W.Growth = -0.08f;             // each foe behind the first
		W.Most = 0.60f;                // but never less than this
	}
	else if (Id == FName(TEXT("RunningShots")))
	{
		W.Main = 0.80f;
		W.Growth = 0.05f;              // of the pace, for each hit in a row
		W.Most = 0.45f + 0.004f * K;
		W.Reach = 850.f;
		W.Rest = 0.8f;                 // standing for so long ends the row
		W.Hold = 1.2f;                 // and so does this long without a hit
	}
	else if (Id == FName(TEXT("AllRound")))
	{
		W.Main = 0.70f;
		W.Count = 13;                  // of rank 5, five of them close together to the front
		W.Reach = 700.f;
		W.Radius = 260.f;              // the leap
		W.Seconds = 0.18f;
	}
	else if (Id == FName(TEXT("ThreadedVolley")))
	{
		W.Main = 0.566f;
		W.Count = 9;                   // of rank 5
		W.Every = 0.10f;
		W.Growth = 0.07f + 0.003f * K; // on the same foe
		W.Most = 3.f;
		W.Reach = 1100.f;
		W.Hold = 0.8f;                 // rank 10: the last one pins, and it hits twice as hard
	}
	else if (Id == FName(TEXT("Tripwire")))
	{
		W.Main = 0.40f;                // a snare that shuts
		W.Side = 0.78f + 0.001f * K;   // a wire
		W.Count = 4;                   // snares at most; the wires are one fewer
		W.Reach = 700.f;               // length of a wire
		W.Radius = 30.f;               // half its width
		W.Rest = 3.f;
		W.Seconds = 20.f;
		W.Hold = 0.7f;                 // stagger
	}
	else if (Id == FName(TEXT("ThrownNet")))
	{
		W.Main = 0.92f;
		W.Reach = 900.f;
		W.Speed = 1500.f;
		W.Radius = 210.f;
		W.Hold = 1.7f + 0.05f * K;
	}
	else if (Id == FName(TEXT("Fetch")))
	{
		W.Main = 2.10f + 0.02f * K;    // the bite with which it takes hold
		W.Reach = 1200.f;
		W.Speed = 900.f;
		W.Growth = 420.f;              // cm per second while it drags
		W.Radius = 150.f;              // to within this of the hero
		W.Hold = 1.4f + 0.04f * K;     // large foes
		W.Seconds = 4.f;               // roused
	}
	else if (Id == FName(TEXT("StayClose")))
	{
		W.Main = 1.36f + 0.012f * K;   // bites back
		W.Count = Learned >= 13 ? 4 : 3;     // blows it stops. It bites back for the first three only
		W.Seconds = 8.f;
		W.Rest = 4.f;                  // rank 10: roused after the last one
	}
	else if (Id == FName(TEXT("CarriedSmoke")))
	{
		W.Main = 0.f;
		W.Radius = 170.f;
		W.Seconds = 3.5f + 0.08f * K;
		W.Growth = 0.70f;              // more for the first hit out of the smoke
		W.Most = 0.40f;                // less harm from outside
		W.Rest = 0.6f;                 // a shot shows the hero for so long
		W.Burn = bTen ? 0.45f * Lamp : 0.f;
	}
	else if (Id == FName(TEXT("BitterSmoke")))
	{
		W.Main = 0.f;
		W.Reach = 900.f;
		W.Radius = 300.f + 5.f * K;
		W.Seconds = 4.f;
		W.Every = 1.f;
		W.Weapon = 0.65f * Lamp;       // of a small foe. A large one half as much, a boss does not strike
		W.Burn = bTen ? 0.175f * Lamp : 0.f;
	}
	else if (Id == FName(TEXT("LightningRod")))
	{
		W.Main = 0.75f;
		W.Side = 0.035f;               // a spark
		W.Count = bTen ? 3 : 2;
		W.Seconds = 5.f + 0.05f * K;
		W.Every = 0.25f;
		W.Reach = 1300.f;
		W.Radius = 420.f;
	}
	else if (Id == FName(TEXT("WallNail")))
	{
		W.Main = 0.76f;
		W.Side = 0.27f;                // at the wall
		W.Third = 0.55f;               // whoever stands in the way of those that are carried
		W.Reach = 1300.f;
		W.Radius = 550.f;              // of way; a large foe goes less than half of it
		W.Speed = 2200.f;
		W.Hold = 2.8f + 0.02f * K;
		W.Growth = 0.10f;              // more of everything while it hangs there
		W.Count = 2;                   // carried, from rank 5
	}
	else if (Id == FName(TEXT("OnTheMark")))
	{
		W.Main = 0.55f + 0.005f * K;
		W.Count = 8;                   // of rank 5
		W.Every = 0.7f;
		W.Seconds = 10.f;
		W.Reach = 1000.f;
		W.Growth = 0.20f;              // less harm from the mobbed foe
		W.Most = 12.f;                 // degrees that its shots go astray
	}
	else if (Id == FName(TEXT("ShoreWatch")))
	{
		W.Main = 0.76f + 0.006f * K;
		W.Side = bTen ? 0.60f : 0.f;   // a shot dropped on the shooter
		W.Count = 8;
		W.Every = 1.0f;
		W.Rest = 2.0f;                 // after a stopped shot
		W.Seconds = 10.f;
		W.Reach = 380.f;
	}
	else if (Id == FName(TEXT("WalkingRain")))
	{
		W.Main = 0.80f + 0.004f * K;
		W.Radius = 230.f;
		W.Seconds = 4.5f;
		W.Every = 0.3f;
		W.Speed = 430.f;
		W.Reach = 900.f;
	}
	else if (Id == FName(TEXT("NailField")))
	{
		W.Main = 9.f + 0.02f * K;
		W.Side = 0.25f;                // each half second they walk on nails
		W.Third = bTen ? 1.f : 0.f;    // the nails fly up at the end
		W.Every = 1.2f;                // until it falls
		W.Radius = 300.f;
		W.Seconds = 8.f;               // of rank 5
		W.Reach = 900.f;
	}
	return W;
}

void GloamHarrierWays::AddRows(TArray<FGloamPathInfo>& Rows)
{
	const auto Put = [&Rows](EGloamSpell Spell, int32 Path, const TCHAR* Id, const FText& Name, const FText& Blurb) -> FGloamPathInfo&
	{
		FGloamPathInfo& Row = Rows.AddDefaulted_GetRef();
		Row.Spell = Spell;
		Row.Path = Path;
		Row.Id = FName(Id);
		Row.Name = Name;
		Row.Blurb = Blurb;
		return Row;
	};

	// The damage stays that of the old skill here: a path has blows of several kinds, and Of has a share for each.
	FGloamPathInfo& Draw = Put(EGloamSpell::BarbShot, 1, TEXT("LongDraw"), LOCTEXT("LongDraw", "Long Draw"),
		LOCTEXT("LongDrawBlurb", "Hold the button to draw the bow, let go to shoot. A full draw goes through everything in its way, but you walk slowly meanwhile."));
	Draw.Way = EGloamPathWay::Held;
	Draw.Numbers.Walk = 0.6f;
	Draw.Numbers.Cooldown = GloamHarrierWaysLocal::DrawRest;
	Draw.Numbers.Beats = 1;
	Put(EGloamSpell::BarbShot, 2, TEXT("RunningShots"), LOCTEXT("RunningShots", "Running Shots"),
		LOCTEXT("RunningShotsBlurb", "Keep moving and keep hitting, and you shoot faster and faster. Standing still or missing ends it. The barbs do not fly as far."));

	Put(EGloamSpell::FanVolley, 1, TEXT("AllRound"), LOCTEXT("AllRound", "All Round"),
		LOCTEXT("AllRoundBlurb", "Leap aside and shoot in every direction. The left stick sets the leap. It is not a dodge: blows still land."));
	Put(EGloamSpell::FanVolley, 2, TEXT("ThreadedVolley"), LOCTEXT("ThreadedVolley", "Threaded Volley"),
		LOCTEXT("ThreadedVolleyBlurb", "The bolts go one after another where you aim. Each one that finds the same foe bites deeper than the last."));

	Put(EGloamSpell::ReelSnare, 1, TEXT("Tripwire"), LOCTEXT("Tripwire", "Tripwire"),
		LOCTEXT("TripwireBlurb", "Two snares that lie close to each other join with a wire. Whoever crosses it falls. The wire tightens again after three seconds."));
	Put(EGloamSpell::ReelSnare, 2, TEXT("ThrownNet"), LOCTEXT("ThrownNet", "Thrown Net"),
		LOCTEXT("ThrownNetBlurb", "A net flies out, opens at the first foe and holds all under it at once."));

	Put(EGloamSpell::HoundCall, 1, TEXT("Fetch"), LOCTEXT("Fetch", "Fetch"),
		LOCTEXT("FetchBlurb", "The hound runs to the foe you point at and drags it to you. A large one it only holds fast."));
	Put(EGloamSpell::HoundCall, 2, TEXT("StayClose"), LOCTEXT("StayClose", "Stay Close"),
		LOCTEXT("StayCloseBlurb", "The hound stands before you, takes blows that were meant for you, and bites whoever struck. It cannot fall meanwhile."));

	Put(EGloamSpell::SmokeLamp, 1, TEXT("CarriedSmoke"), LOCTEXT("CarriedSmoke", "Carried Smoke"),
		LOCTEXT("CarriedSmokeBlurb", "The smoke goes with you, and foes lose you. A shot shows you for a moment, so choose your shots."));
	Put(EGloamSpell::SmokeLamp, 2, TEXT("BitterSmoke"), LOCTEXT("BitterSmoke", "Bitter Smoke"),
		LOCTEXT("BitterSmokeBlurb", "Throw the lamp far ahead. Foes in its smoke strike at each other. It does not hide you."));

	Put(EGloamSpell::PinningHarpoon, 1, TEXT("LightningRod"), LOCTEXT("LightningRod", "Lightning Rod"),
		LOCTEXT("LightningRodBlurb", "The harpoon stands in the last foe it meets. Your other hits on that foe send sparks to those near it."));
	Put(EGloamSpell::PinningHarpoon, 2, TEXT("WallNail"), LOCTEXT("WallNail", "Wall Nail"),
		LOCTEXT("WallNailBlurb", "The harpoon carries foes along until it meets a wall, and nails them to it. There they take more harm."));

	Put(EGloamSpell::GullFlock, 1, TEXT("OnTheMark"), LOCTEXT("OnTheMark", "On the Mark"),
		LOCTEXT("OnTheMarkBlurb", "All gulls mob one foe, the one you look at. It strikes weaker, and its shots go astray."));
	Put(EGloamSpell::GullFlock, 2, TEXT("ShoreWatch"), LOCTEXT("ShoreWatch", "Shore Watch"),
		LOCTEXT("ShoreWatchBlurb", "The gulls circle you, snatch shots out of the air and dive at whatever comes close."));

	Put(EGloamSpell::BarbRain, 1, TEXT("WalkingRain"), LOCTEXT("WalkingRain", "Walking Rain"),
		LOCTEXT("WalkingRainBlurb", "A small, thick cloud of barbs. Walk it across the room with the right stick."));
	Put(EGloamSpell::BarbRain, 2, TEXT("NailField"), LOCTEXT("NailField", "Nail Field"),
		LOCTEXT("NailFieldBlurb", "One great fall of barbs after a long warning. The floor stays full of nails."));
}

float GloamHarrierWays::DrawShare(const FGloamHarrierWay& Way, float Drawn)
{
	// Late in the draw it grows faster: letting go too early never pays.
	const float Part = FMath::Clamp(Drawn, 0.f, 1.f);
	return FMath::Lerp(Way.Side, Way.Main, Part * FMath::Lerp(0.6f, 1.f, Part));
}

float GloamHarrierWays::BehindShare(const FGloamHarrierWay& Way, int32 Place)
{
	return FMath::Max(1.f + Way.Growth * FMath::Max(Place, 0), Way.Most);
}

float GloamHarrierWays::RowShare(const FGloamHarrierWay& Way, int32 Before)
{
	return 1.f + FMath::Min(Way.Growth * FMath::Max(Before, 0), Way.Most);
}

float GloamHarrierWays::Worth(EGloamSpell Spell, int32 Path, int32 Rank, EGloamHarrierCase Case)
{
	using namespace GloamHarrierWaysLocal;
	const FGloamPathInfo& Row = GloamPaths::Row(Spell, Path);
	const FGloamHarrierWay W = Of(Row.Id, Rank, Rank);
	const bool bTen = Rank >= 10;
	float Old = 1.f;
	float New = 1.f;
	switch (Spell)
	{
	case EGloamSpell::BarbShot:                               // per second. The old one goes through one foe
		Old = FMath::Min(OnWay(Case, 1500.f, 18.f), 2.f) / BarbPeriod;
		if (Path == 1)
		{
			float Left = OnWay(Case, W.Reach, W.Radius);
			float Sum = 0.f;
			for (int32 Place = 0; Left > 0.f; ++Place, Left -= 1.f)
			{
				Sum += BehindShare(W, Place) * FMath::Min(Left, 1.f);
			}
			New = W.Main * Sum / (DrawLead + W.Every + BarbPeriod * DrawRest);
		}
		else
		{
			New = W.Main * (1.f + W.Most) / BarbPeriod * FMath::Min(OnWay(Case, W.Reach, 18.f), 2.f);
		}
		break;
	case EGloamSpell::FanVolley:
	{
		// How many bolts find somebody. At rank 10 the old ones and those of the first path come home and hit once more, a third of them.
		const float Home = bTen ? 1.35f : 1.f;
		Old = Pick(Case, 5.5f, 5.4f, 3.f) * Home;
		if (Path == 1)
		{
			New = Pick(Case, 5.6f, 10.02f, 4.3f) * Home * W.Main;
		}
		else
		{
			const int32 Hits = Case == EGloamHarrierCase::Line ? 6 : W.Count;      // some go past in a passage
			const int32 Falls = Case == EGloamHarrierCase::One ? W.Count : 3;       // a small foe falls after so many
			New = 0.f;
			for (int32 Index = 0; Index < Hits; ++Index)
			{
				New += W.Main * RowShare(W, Index % Falls) * (bTen && Index == Hits - 1 ? 2.f : 1.f);
			}
		}
		break;
	}
	case EGloamSpell::ReelSnare:                              // for each snare set; one lies ready all the time
		Old = InRound(Case, 180.f);
		New = Path == 1 ? W.Main * InRound(Case, 180.f) + W.Side * Pick(Case, 1.f, 1.5f * 1.84f, 2.f * 1.2f) : W.Main * InRound(Case, W.Radius);
		break;
	case EGloamSpell::HoundCall:                              // bites while it is roused, always at one foe
		Old = 3.6f;
		New = Path == 1 ? W.Main + W.Seconds * 2.6f / 6.f : W.Main * Pick(Case, 2.f, 3.f, 3.f);
		break;
	case EGloamSpell::PinningHarpoon:
		Old = OnWay(Case, 1300.f, 50.f);
		if (Path == 1)
		{
			const float Sparks = Case == EGloamHarrierCase::One ? 0.f : W.Seconds / 0.36f * W.Count;    // a barb each 0.34 s sets them off
			New = W.Main * Old + W.Side * Sparks;
		}
		else
		{
			// The one large foe is struck in front of a wall; in the other cases every second harpoon finds one.
			const float Carried = Pick(Case, 1.f, 2.f, 2.f);
			const float Wall = Pick(Case, 1.f, 0.5f, 0.5f);
			New = Carried * (W.Main + W.Side * Wall) + W.Third * Pick(Case, 0.f, 1.f, 1.7f)
				+ 0.85f * W.Hold * W.Growth * Carried * Wall;        // the hero's barbs meanwhile: 0.85 D a second
		}
		break;
	case EGloamSpell::GullFlock:                              // for each bird, ten seconds
		Old = 7.1f;
		New = W.Main * W.Seconds / W.Every * (Path == 1 ? Pick(Case, 1.f, 0.8f, 0.85f) : Pick(Case, 0.8f, 1.f, 0.75f));
		break;
	case EGloamSpell::BarbRain:                               // foes walk out of the old one; the small cloud goes after them
		Old = 4.f / 0.3f * InRound(Case, 380.f) * 0.6f;
		New = Path == 1 ? W.Main * W.Seconds / W.Every * 0.8f * InRound(Case, W.Radius)
			: W.Main * Pick(Case, 1.f, 0.8f, 0.8f) * InRound(Case, W.Radius) + W.Side * 8.f * Pick(Case, 0.f, 6.f, 2.f) + W.Third * Pick(Case, 1.f, 5.f, 2.5f);
		break;
	default:
		break;
	}
	return New / FMath::Max(Old, 0.01f);
}

float GloamHarrierWays::SmokeWorth(int32 Path, int32 Rank, EGloamHarrierCase Case)
{
	using namespace GloamHarrierWaysLocal;
	const FGloamSpellNumbers Old = GloamRules::SpellNumbers(EGloamSpell::SmokeLamp, Rank);
	const float Shot = GloamRules::SpellNumbers(EGloamSpell::PinningHarpoon, Rank).Damage;    // the best one to spend the smoke on
	constexpr float Stays = 0.6f;          // foes do not stand in a cloud that lies still for all of its time
	if (Path == 0)
	{
		return Shot + (Rank >= 10 ? Old.Damage * Old.Seconds * 2.f * Stays * InRound(Case, Old.Radius) : 0.f);
	}
	const FGloamHarrierWay W = Of(GloamPaths::Row(EGloamSpell::SmokeLamp, Path).Id, Rank, Rank);
	if (Path == 1)
	{
		// A harpoon and two volleys fired out of the smoke, each counted for one foe only: what they do to the others about makes
		// up for the barbs that are held back to stay unseen.
		const float Fan = GloamRules::SpellNumbers(EGloamSpell::FanVolley, Rank).Damage;
		return W.Growth * (Shot + 2.f * Fan) + W.Burn * W.Seconds * 2.f * InRound(Case, W.Radius);
	}
	const float Foes = InRound(Case, W.Radius);
	return (Case == EGloamHarrierCase::One ? 0.f : W.Weapon * W.Seconds / W.Every * Foes) + W.Burn * W.Seconds * 2.f * Stays * Foes;
}

#undef LOCTEXT_NAMESPACE
