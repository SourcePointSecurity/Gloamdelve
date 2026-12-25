#include "Rules/GloamFamilies.h"

#define LOCTEXT_NAMESPACE "GloamFamilies"

namespace GloamFamiliesLocal
{
	bool bTrial = false;
	constexpr int32 MarksKept = 24;                 // foes that wear a mark at the same time
	const FGloamMove Nothing;

	// The weapon each class began with. Its row describes what the kit does already.
	const FName& FirstOf(EGloamHeroClass Who)
	{
		static const FName Rows[] = { TEXT("Lampstaff"), TEXT("ClapperMaul"), TEXT("ReelBow"), TEXT("WickKnives"), TEXT("WindingKey") };
		static const FName None;
		const int32 Index = GloamIndex(Who);
		return Index >= 0 && Index < static_cast<int32>(UE_ARRAY_COUNT(Rows)) ? Rows[Index] : None;
	}

	const FGloamArmWork* WordOf(const TArray<FGloamArmWork>& List, FName Word)
	{
		return List.FindByPredicate([Word](const FGloamArmWork& Each) { return Each.Word == Word; });
	}
}

bool GloamFamilies::IsOn() { return GloamFamiliesLocal::bTrial; }
void GloamFamilies::SetOn(bool bOn) { GloamFamiliesLocal::bTrial = bOn; }

bool GloamFamilies::HasRow(const FGloamItem& Weapon, EGloamHeroClass Who)
{
	if (!IsOn())
	{
		return false;
	}
	const FGloamKindRow* Kind = Weapon.IsValid() ? GloamArmoury::Kind(Weapon.Base) : nullptr;
	if (!Kind || Kind->From == 4 || Kind->Row.Num() == 0)
	{
		return false;
	}
	// The first weapon of the class stays as it is, unless this one has a blow of another kind in it.
	return Kind->Base != GloamFamiliesLocal::FirstOf(Who) || GloamArmoury::RowOf(Weapon).Stranger != INDEX_NONE;
}

float GloamFamilies::SheetShare(const FGloamHeroSave& Hero)
{
	const FGloamItem* Weapon = Hero.Worn.Find(EGloamSlot::Weapon);
	const FGloamKindRow* First = GloamArmoury::Kind(GloamFamiliesLocal::FirstOf(Hero.HeroClass));
	if (!Weapon || !First || !HasRow(*Weapon, Hero.HeroClass))
	{
		return 1.f;
	}
	const float Usual = GloamArmoury::RowRate(GloamArmoury::RowWith(*First, INDEX_NONE), Hero.HeroClass);
	const FGloamRowNow Now = GloamArmoury::RowOf(*Weapon);
	float More = 1.f;
	if (const FGloamArmWork* Heavy = GloamFamiliesLocal::WordOf(Now.Kind->Habit, TEXT("heavy"))) { More += Heavy->A; }
	return Usual > 0.f ? GloamArmoury::RowRate(Now, Hero.HeroClass) * More / Usual : 1.f;
}

bool GloamFamilies::IsShot(EGloamMove Shape)
{
	return Shape == EGloamMove::Shot || Shape == EGloamMove::Fan || Shape == EGloamMove::Toss;
}

float GloamFamilies::LeadOf(const FGloamMove& Move)
{
	// A blow lands a little before the middle, a shot leaves sooner. The slowest never keep a press waiting for more than a third of a second.
	const float Part = IsShot(Move.Shape) ? 0.32f : 0.42f;
	return FMath::Clamp(Move.Seconds * Part, 0.04f, 0.32f);
}

FText GloamFamilies::Blurb(FName Base)
{
	const FGloamKindRow* Kind = GloamArmoury::Kind(Base);
	if (!Kind || Kind->From == 4 || Kind->Row.Num() == 0) { return FText::GetEmpty(); }
	float Sum = 0.f;
	float Reach = 0.f;
	int32 Blows = 0;
	for (const FGloamMove& Each : Kind->Row)
	{
		if (Each.Shape == EGloamMove::Load) { continue; }
		Sum += Each.Seconds;
		Reach = FMath::Max(Reach, Each.Reach);
		++Blows;
	}
	const float Usual = Sum / FMath::Max(Blows, 1);
	const FText Pace = Usual >= 0.6f ? LOCTEXT("RowSlow", "Slow and heavy") : Usual >= 0.42f ? LOCTEXT("RowCalm", "Unhurried")
		: Usual <= 0.28f ? LOCTEXT("RowQuick", "Very quick") : LOCTEXT("RowEven", "Even paced");
	FNumberFormattingOptions OneDigit;
	OneDigit.MaximumFractionalDigits = 1;
	// Two habits are played a little otherwise than the table says.
	const FText Habit = Base == FName(TEXT("DriftCrook")) ? LOCTEXT("MeetHabit", "Slow orbs pass through foes. The second orb in the same foe bursts.")
		: Base == FName(TEXT("HarpBow")) ? LOCTEXT("SidesHabit", "Arrows go through two foes. Two arrows of one shot in the same foe ring, as do hits from two sides.")
		: Kind->HabitText;
	return FText::Format(LOCTEXT("RowLine", "{0}, reaches {1} meters. {2}"), Pace, FText::AsNumber(Reach * 0.01f, &OneDigit), Habit);
}

// ---------------------------------------------------------------- The hand

const FGloamArmWork* FGloamRowHand::Word(const TCHAR* Which) const
{
	return Now.Kind ? GloamFamiliesLocal::WordOf(Now.Kind->Habit, Which) : nullptr;
}

void FGloamRowHand::Take(const FGloamItem& Weapon, EGloamHeroClass Who)
{
	const bool bOn = GloamFamilies::HasRow(Weapon, Who);
	const FGloamRowNow Next = bOn ? GloamArmoury::RowOf(Weapon) : FGloamRowNow();
	if (Next.Kind == Now.Kind && Next.Stranger == Now.Stranger && Who == Class && (!bOn || Weapon.Id == Id))
	{
		return;
	}
	Now = Next;
	Id = bOn ? Weapon.Id : FGuid();
	Class = Who;
	const FGloamArmWork* Heavy = Word(TEXT("heavy"));
	Plain = Heavy ? 1.f + Heavy->A : 1.f;
	const FGloamArmWork* Mends = Word(TEXT("mend"));
	Mend = Mends ? Mends->A : 0.f;
	bLine = Now.Kind && GloamFamiliesLocal::WordOf(Now.Kind->StepWork, TEXT("jerk"));
	bDodgeLoads = Now.Kind && GloamFamiliesLocal::WordOf(Now.Kind->StepWork, TEXT("loads"));
	Reset();
}

void FGloamRowHand::Reset()
{
	At = 0;
	bStruck = true;
	LastAt = LoadUntil = SkillUntil = -100.f;
	Blows = Number = Streak = 0;
	LandedAt = INDEX_NONE;
	Marked.Reset();
	Opened.Reset();
	Crowd = 1;
	RowHits = Catches = 0;
	bAfterRing = false;
	Meters = Run = 0.f;
	ThisAt = LastAtNumber = INDEX_NONE;
	This.Reset();
	Last.Reset();
	Met.Reset();
	Fogged.Reset();
	Worn.Reset();
	Touched.Reset();
}

const FGloamMove& FGloamRowHand::Move() const
{
	return Now.Row.IsValidIndex(At) ? Now.Row[At] : GloamFamiliesLocal::Nothing;
}

bool FGloamRowHand::IsLast() const
{
	return !Now.Row.IsValidIndex(At + 1) || Now.Row[At + 1].Shape == EGloamMove::Load;
}

void FGloamRowHand::Begin(float Clock)
{
	if (!IsOn())
	{
		return;
	}
	// A blow that a dodge broke off is struck again, not left out. The row waits a little longer than its own slowest blow.
	const float Waits = GloamFamilies::RowMemory + Move().Seconds;
	if (LastAt < 0.f || Clock - LastAt > Waits)
	{
		At = 0;
		Streak = 0;
		RowHits = Catches = 0;
		bAfterRing = false;
		Met.Reset();
	}
	else if (bStruck)
	{
		bAfterRing = Move().Shape == EGloamMove::Ring;
		At = IsLast() ? 0 : At + 1;
		if (At == 0) { RowHits = 0; }
	}
	Crowd = 1;
	bStruck = false;
}

void FGloamRowHand::WentOff(float Clock)
{
	if (!IsOn() || bStruck)
	{
		return;
	}
	bStruck = true;
	LastAt = Clock;
	++Number;
	const FGloamArmWork* Runs = Word(TEXT("run"));
	Run = Runs ? FMath::Min(Runs->A * Meters, Runs->B) : 0.f;
	Meters = 0.f;
	if (Now.Row.IsValidIndex(At + 1) && Now.Row[At + 1].Shape == EGloamMove::Load)
	{
		LoadUntil = Clock + Seconds();
	}
}

float FGloamRowHand::Seconds() const
{
	const FGloamMove& Mine = Move();
	const bool bLoads = Now.Row.IsValidIndex(At + 1) && Now.Row[At + 1].Shape == EGloamMove::Load;
	return Mine.Seconds * Sooner() + (bLoads ? Now.Row[At + 1].Seconds : 0.f);
}

float FGloamRowHand::Share() const
{
	if (!IsOn())
	{
		return 1.f;
	}
	float More = Plain - 1.f + Run;
	if (const FGloamArmWork* Ramp = Word(TEXT("ramp"))) { More += FMath::Min(Ramp->A * Streak, Ramp->B); }
	if (const FGloamArmWork* Salvo = Word(TEXT("salvo")); Salvo && Salvo->A >= 1.f && (Number + 1) % static_cast<int32>(Salvo->A) == 0) { More += 1.f; }
	return GloamArmoury::Worth(Now, At, Class) * (1.f + More);
}

float FGloamRowHand::Gauge() const
{
	return IsOn() ? GloamArmoury::GaugeShare(Now, At, Class) : 1.f;
}

int32 FGloamRowHand::Through() const
{
	const FGloamArmWork* Goes = Word(TEXT("through"));
	return Goes ? FMath::Max(static_cast<int32>(Goes->A), 0) : 0;
}

float FGloamRowHand::Shove() const
{
	constexpr float PlainPull = 140.f;              // of a pulling blow without a word of its own, as in the sums on paper
	if (Move().Shape == EGloamMove::Pull)
	{
		const FGloamArmWork* Pull = Word(TEXT("pull"));
		return -(Pull ? Pull->A : PlainPull);
	}
	if (const FGloamArmWork* Pull = Word(TEXT("pull"))) { return -Pull->A; }
	constexpr float Throw = 340.f;                  // of the blow that throws a foe away
	if (Word(TEXT("loose")) && IsLast()) { return Throw; }
	const FGloamArmWork* Push = Word(TEXT("push"));
	return Push ? Push->A : 0.f;
}

float FGloamRowHand::More(const TArray<FMark>& Marks, uint32 Key, float Clock)
{
	const FMark* Found = Marks.FindByPredicate([Key](const FMark& Each) { return Each.Key == Key; });
	return Found && Found->Until > Clock ? Found->More : 0.f;
}

void FGloamRowHand::Put(TArray<FMark>& Marks, uint32 Key, float Until, float MoreHarm, float Clock)
{
	Marks.RemoveAll([Key, Clock](const FMark& Each) { return Each.Key == Key || Each.Until <= Clock; });
	if (Marks.Num() >= GloamFamiliesLocal::MarksKept)
	{
		Marks.RemoveAt(0);
	}
	FMark& Fresh = Marks.AddDefaulted_GetRef();
	Fresh.Key = Key;
	Fresh.Until = Until;
	Fresh.More = MoreHarm;
}

float FGloamRowHand::Harm(const FGloamRowSeen& Foe, float Clock) const
{
	if (!IsOn())
	{
		return 1.f;
	}
	float Sum = 0.f;
	if (const FGloamArmWork* Back = Word(TEXT("back"))) { Sum += Foe.bBehind ? Back->A : Back->B; }
	if (const FGloamArmWork* Near = Word(TEXT("near"))) { Sum += Foe.Gap < Near->A ? Near->B : 0.f; }
	if (const FGloamArmWork* Close = Word(TEXT("close"))) { Sum += Foe.Gap < Close->A ? Close->B : 0.f; }
	if (const FGloamArmWork* Far = Word(TEXT("far"))) { Sum += Far->A > 0.f ? Far->B * FMath::Clamp(Foe.Gap / Far->A, 0.f, 1.f) : 0.f; }
	if (const FGloamArmWork* Both = Word(TEXT("farnear"))) { Sum += Foe.Gap > Both->A ? Both->B : Foe.Gap < Both->C ? Both->D : 0.f; }
	if (const FGloamArmWork* Fresh = Word(TEXT("fresh"))) { Sum += Foe.Health > Fresh->A ? Fresh->B : 0.f; }
	if (const FGloamArmWork* Finish = Word(TEXT("finish"))) { Sum += Foe.Health < Finish->B ? Finish->A : 0.f; }
	if (const FGloamArmWork* Tip = Word(TEXT("tip"))) { Sum += Foe.Gap > Move().Reach - Tip->A ? Tip->B : Foe.Gap < Tip->C ? Tip->D : 0.f; }
	if (const FGloamArmWork* Three = Word(TEXT("threeon"))) { Sum += Crowd >= 3 ? Three->A : 0.f; }
	if (const FGloamArmWork* Each = Word(TEXT("perfoe"))) { Sum += FMath::Min(Each->A * Crowd, Each->B); }
	Sum += More(Marked, Foe.Key, Clock) + More(Opened, Foe.Key, Clock) + More(Worn, Foe.Key, Clock);
	return 1.f + FMath::Clamp(Sum, -0.5f, GloamFamilies::MostMore);
}

// Once for each blow that landed, whomever it struck first.
void FGloamRowHand::Count(float Clock, TArray<FGloamRowDeed>& Out)
{
	++Blows;
	++Streak;
	++RowHits;
	const auto Nth = [this](const FGloamArmWork* Of) { return Of && Of->A >= 1.f && Blows % static_cast<int32>(Of->A) == 0; };
	if (const FGloamArmWork* Ring = Word(TEXT("ringout")); Nth(Ring))
	{
		FGloamRowDeed& Deed = Out.AddDefaulted_GetRef();
		Deed.What = FGloamRowDeed::EWhat::RingAt;
		Deed.Reach = Ring->B;
		Deed.Share = Ring->C;
	}
	if (const FGloamArmWork* Toll = Word(TEXT("toll")); Nth(Toll))
	{
		FGloamRowDeed& Deed = Out.AddDefaulted_GetRef();
		Deed.What = FGloamRowDeed::EWhat::RingHere;
		Deed.Reach = Toll->B;
		Deed.Share = Toll->C;
	}
	if (const FGloamArmWork* Next = Word(TEXT("nextskill")))
	{
		SkillUntil = Clock + Next->B;
	}
}

void FGloamRowHand::Landed(const FGloamRowSeen& Foe, float Clock, TArray<FGloamRowDeed>& Out)
{
	if (!IsOn())
	{
		return;
	}
	// A shot flies while the next one is already on its way, so each of its hits counts for itself. All that one cut strikes is one blow.
	const bool bShot = GloamFamilies::IsShot(Move().Shape);
	const bool bFirst = bShot || LandedAt != Number;
	LandedAt = Number;
	if (bFirst)
	{
		Count(Clock, Out);
	}
	if (const FGloamArmWork* Mark = Word(TEXT("mark")); Mark && Mark->A >= 1.f && Blows % static_cast<int32>(Mark->A) == 0)
	{
		Put(Marked, Foe.Key, Clock + Mark->C, Mark->B, Clock);
		Out.AddDefaulted();
	}
	if (const FGloamArmWork* Open = Word(TEXT("open")); Open && At + 1 == static_cast<int32>(Open->A))
	{
		Put(Opened, Foe.Key, Clock + Open->C, Open->B, Clock);
		Out.AddDefaulted_GetRef().What = FGloamRowDeed::EWhat::Turn;
	}
	LandedMore(Foe, Clock, Out);
}

bool FGloamRowHand::Dodged(float Clock)
{
	if (!bDodgeLoads)
	{
		return false;
	}
	const bool bWas = IsLoading(Clock) || (bStruck && At > 0);
	At = 0;
	bStruck = true;
	LastAt = -100.f;                                // the next one is the first of a full row
	LoadUntil = -100.f;
	return bWas;
}

float FGloamRowHand::TakeNextSkill(float Clock)
{
	const FGloamArmWork* Next = Word(TEXT("nextskill"));
	const float More = Next && SkillUntil > Clock ? 1.f + Next->A : 1.f;
	SkillUntil = -100.f;
	return More;
}

#undef LOCTEXT_NAMESPACE
