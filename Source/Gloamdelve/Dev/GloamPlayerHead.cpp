#include "GloamPlayerHead.h"

#if !UE_BUILD_SHIPPING

namespace GloamPlayerHeadLocal
{
	constexpr float Body = 34.f;                        // of the hero
	constexpr float Margin = 26.f;                      // nobody stops on the very edge
	constexpr float DodgeWay = 420.f;
	constexpr float Farthest = 720.f;                   // that it looks for a safe place
	constexpr float PressSeconds = 0.13f;
	constexpr float HeldSeconds = 1.4f;
}

const GloamPlayerHead::FHabits& GloamPlayerHead::Of(GloamPlayerRules::ESkill Skill)
{
	static const FHabits All[] =
	{
		{ 0.60f, 0.45f, 0.30f, 0.90f, 9.f },
		{ 0.35f, 0.80f, 0.45f, 0.60f, 5.f },
		{ 0.20f, 0.96f, 0.50f, 0.40f, 2.f },
	};
	return All[FMath::Clamp(static_cast<int32>(Skill), 0, 2)];
}

float GloamPlayerHead::Depth(const FMark& Mark, const FVector2D& At)
{
	const FVector2D Closest = Mark.bLine ? FMath::ClosestPointOnSegment2D(At, Mark.From, Mark.To) : Mark.From;
	return Mark.Half + GloamPlayerHeadLocal::Body - static_cast<float>(FVector2D::Distance(Closest, At));
}

void GloamPlayerHead::FHead::Begin(GloamPlayerRules::ESkill InSkill, int32 Seed)
{
	*this = FHead();
	Skill = InSkill;
	Dice.Initialize(Seed);
	for (float& One : Since) { One = 30.f; }
}

void GloamPlayerHead::FHead::Calm()
{
	Known.Reset();
	Target = 0;
	Holding = INDEX_NONE;
	Drinks = -1.f;
	Decides = RestLeft = 0.f;
}

bool GloamPlayerHead::FHead::Knows(const FMark& Mark) const
{
	return Known.ContainsByPredicate([&Mark](const FKnown& One)
	{
		return One.bHere && One.bSeen && One.NoticedIn <= 0.f && One.Mark.bLine == Mark.bLine && One.Mark.From == Mark.From && One.Mark.To == Mark.To && One.Mark.Half == Mark.Half;
	});
}

// A mark is noticed or it is not, once; then it takes the time a person needs. The marks have no names, so a mark is the one of the
// frame before when it has the same shape, lands at the same moment and has not jumped.
void GloamPlayerHead::FHead::Look(const FView& View, float DeltaTime)
{
	const FHabits& Its = Of(Skill);
	for (FKnown& One : Known) { One.bHere = false; One.NoticedIn -= DeltaTime; One.Mark.Left -= DeltaTime; }
	for (const FMark& Mark : View.Marks)
	{
		FKnown* Same = Known.FindByPredicate([&Mark](const FKnown& One)
		{
			return !One.bHere && One.Mark.bLine == Mark.bLine && FMath::Abs(One.Mark.Half - Mark.Half) < 2.f && FMath::Abs(One.Mark.Left - Mark.Left) < 0.15f
				&& FVector2D::DistSquared(One.Mark.From, Mark.From) < FMath::Square(120.0);
		});
		if (!Same)
		{
			Same = &Known.AddDefaulted_GetRef();
			Same->bSeen = Dice.FRand() < Its.Sees;
			Same->NoticedIn = Its.Reacts * Dice.FRandRange(0.8f, 1.2f);
			++Marked;
			Noticed += Same->bSeen ? 1 : 0;
		}
		Same->Mark = Mark;
		Same->bHere = true;
	}
	Known.RemoveAllSwap([](const FKnown& One) { return !One.bHere; });
}

// The nearest place outside of everything it has noticed.
bool GloamPlayerHead::FHead::Flee(const FView& View, FHands& Out) const
{
	using namespace GloamPlayerHeadLocal;
	TArray<const FMark*, TInlineAllocator<16>> Seen;
	for (const FMark& Mark : View.Marks) { if (Knows(Mark)) { Seen.Add(&Mark); } }
	if (Seen.Num() == 0) { return false; }
	const auto Danger = [&Seen](const FVector2D& At, float WalkedFor)
	{
		float Sum = 0.f;
		for (const FMark* Mark : Seen)
		{
			if (Mark->Left < WalkedFor - 0.25f) { continue; }       // it will have landed by then
			const float Deep = Depth(*Mark, At) + Margin;
			if (Deep > 0.f) { Sum += 1.f + Deep * 0.002f; }
		}
		return Sum;
	};
	if (Danger(View.Me, 0.f) <= 0.f) { return false; }
	float Hurry = 9.f;
	for (const FMark* Mark : Seen) { if (Depth(*Mark, View.Me) > 0.f) { Hurry = FMath::Min(Hurry, Mark->Left); } }
	float Best = TNumericLimits<float>::Max();
	float BestWay = 0.f;
	for (int32 Turn = 0; Turn < 24; ++Turn)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Turn / 24.0;
		const FVector2D Way(FMath::Cos(Angle), FMath::Sin(Angle));
		for (float Step = 60.f; Step <= Farthest; Step += 60.f)
		{
			const FVector2D At = View.Me + Way * Step;
			if (View.Free && !View.Free(At)) { break; }
			const float Bad = Danger(At, Step / FMath::Max(View.Pace, 1.f));
			const float Cost = Bad * 5000.f + Step;
			if (Cost < Best) { Best = Cost; BestWay = Step; Out.Move = Way; }
			if (Bad <= 0.f) { break; }
		}
	}
	if (Best == TNumericLimits<float>::Max()) { return false; }
	// Walking would come too late, and the slip carries far enough only when it is near.
	const float Walks = BestWay / FMath::Max(View.Pace, 1.f);
	Out.bDodge = View.bDodgeReady && Walks > Hurry - 0.08f && Hurry < DodgeWay / FMath::Max(View.Pace, 1.f);
	Out.bFlees = true;
	return true;
}

int32 GloamPlayerHead::FHead::PickFoe(const FView& View) const
{
	int32 Best = INDEX_NONE;
	double Least = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < View.Foes.Num(); ++Index)
	{
		const FFoe& Foe = View.Foes[Index];
		// The near and the nearly fallen first. Whoever it fights already gets some credit, so that it does not dither.
		const double Cost = FVector2D::Distance(Foe.At, View.Me) * (0.6 + 0.4 * Foe.Health) + (Foe.bAwake ? 0.0 : 500.0) + (Foe.bClear ? 0.0 : 700.0)
			- (Foe.Id == Target ? 160.0 : 0.0) - (Foe.Weight > 2.f ? 120.0 : 0.0);
		if (Cost < Least) { Least = Cost; Best = Index; }
	}
	return Best;
}

int32 GloamPlayerHead::FHead::PickSkill(const FView& View, const FFoe& Foe)
{
	const double Away = FVector2D::Distance(Foe.At, View.Me) - Foe.Radius;
	int32 Near = 0;
	for (const FFoe& Other : View.Foes) { Near += FVector2D::DistSquared(Other.At, Foe.At) < FMath::Square(260.0) ? 1 : 0; }
	int32 Best = INDEX_NONE;
	float Most = 0.f;
	for (int32 Index = 0; Index < Skills; ++Index)
	{
		const FSkill& One = View.Skill[Index];
		if (One.Use == EUse::None || !One.bReady || (One.Use != EUse::Guard && Away > One.Reach)) { continue; }
		if (One.Use != EUse::Guard && One.Use != EUse::Leap && !Foe.bClear) { continue; }
		float Worth = 1.f;
		switch (One.Use)
		{
		case EUse::Crowd:  Worth = 0.5f + 0.3f * FMath::Min(Near, 5); break;
		case EUse::Single: Worth = Foe.Weight > 2.f ? 1.5f : 0.9f; break;
		case EUse::Guard:  Worth = View.Health < 0.7f || Near >= 3 ? 1.4f : 0.5f; break;
		case EUse::Leap:   Worth = Away < View.Keeps * 0.5f || Away > View.Keeps * 1.4f ? 1.2f : 0.5f; break;
		default: break;
		}
		Worth *= 1.f + 0.05f * FMath::Min(Since[Index], 20.f);       // every skill gets its turn
		if (Worth > Most) { Most = Worth; Best = Index; }
	}
	return Best;
}

GloamPlayerHead::FHands GloamPlayerHead::FHead::Think(const FView& View, float DeltaTime)
{
	const FHabits& Its = Of(Skill);
	FHands Out;
	for (float& One : Since) { One += DeltaTime; }
	Look(View, DeltaTime);
	const bool bFlees = Flee(View, Out);

	// A tonic, after the moment it takes to look at one's own health.
	if (View.Health < Its.DrinksAt && View.Tonics > 0)
	{
		if (Drinks < 0.f) { Drinks = Its.Reacts; }
		else if ((Drinks -= DeltaTime) <= 0.f) { Out.bTonic = true; Drinks = 1.5f; }
	}
	else { Drinks = -1.f; }

	const int32 At = PickFoe(View);
	if (At == INDEX_NONE) { Target = 0; Holding = INDEX_NONE; return Out; }
	const FFoe& Foe = View.Foes[At];
	const bool bSameFoe = Target == Foe.Id;
	Target = Out.Target = Foe.Id;
	const double Away = FVector2D::Distance(Foe.At, View.Me);
	const FVector2D To = Away > 1.0 ? (Foe.At - View.Me) / Away : FVector2D(1.0, 0.0);

	RestLeft -= DeltaTime;
	if ((Decides -= DeltaTime) <= 0.f)
	{
		Decides = Its.Holds * Dice.FRandRange(0.7f, 1.3f);
		Stray = Dice.FRandRange(-Its.Strays, Its.Strays);
		if (Dice.FRand() < 0.3f) { Side = -Side; }
	}
	Out.Aim = To.GetRotated(Stray);

	if (Holding == INDEX_NONE && RestLeft <= 0.f && !bFlees)
	{
		Holding = PickSkill(View, Foe);
		if (Holding != INDEX_NONE) { HoldLeft = View.Skill[Holding].bHeld ? GloamPlayerHeadLocal::HeldSeconds : GloamPlayerHeadLocal::PressSeconds; Since[Holding] = 0.f; }
	}
	if (Holding != INDEX_NONE)
	{
		HoldLeft -= DeltaTime;
		Out.Held |= 1u << (Holding + 1);
		if (HoldLeft <= 0.f || (bFlees && View.Skill[Holding].bHeld)) { Holding = INDEX_NONE; RestLeft = Its.Holds * Dice.FRandRange(0.4f, 0.9f); }
	}
	else if (Foe.bClear && Away - Foe.Radius < View.BasicReach) { Out.Held |= 1u; }

	if (bFlees) { return Out; }
	const bool bChangeLine = View.ChangeLine != 0 && View.ChangeLine == Foe.Id;
	const double StandOff = bChangeLine ? 160.0 : View.Keeps;
	const double Approach = bChangeLine ? StandOff + 60.0 : FMath::Max(View.Keeps * 1.6f, View.BasicReach);
	if (!Foe.bClear || Away - Foe.Radius > Approach)
	{
		// The waypoint belongs to last frame's foe. A new foe may be on the opposite side.
		Out.Move = !bSameFoe || View.Round.IsNearlyZero() ? To : View.Round;
		return Out;
	}
	// Keeps the distance of its class and walks round while that is right. Nobody stands still in a fight.
	const double In = FMath::Clamp((Away - Foe.Radius - StandOff) / 140.0, -1.0, 1.0);
	const auto Go = [&](double Forward, double Around) { return To * Forward + FVector2D(-To.Y, To.X) * Around; };
	const auto Shut = [&View](const FVector2D& Way) { return View.Free && !View.Free(View.Me + Way * 110.0); };
	FVector2D Way = Go(In, (1.0 - FMath::Abs(In)) * 0.7 * Side);
	if (Shut(Way)) { Side = -Side; Way = Go(In, Side); }
	if (Shut(Way)) { Way = Go(0.5, Side); }
	Out.Move = Way.GetClampedToMaxSize(1.0);
	return Out;
}

#endif
