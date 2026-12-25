// What works on a hero, the counting, the open matters and the repair. The tables stand in GloamOrigins, GloamHabits, GloamLifeMarks and GloamScars.
#include "Rules/GloamLife.h"

#include "GloamRules.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamLifeInner.h"
#include "Rules/GloamPaths.h"
#include "Rules/GloamVows.h"

#define LOCTEXT_NAMESPACE "GloamLife"

namespace GloamLifeLocal
{
	bool Parts[static_cast<int32>(EGloamLifeNeed::Count)] = { true };          // None is always there
	constexpr int32 NotesKept = 3;
	constexpr int32 MostNames = 1200;            // of the tally, against broken saves
	constexpr int32 TopCount = 2000000000;

	TArray<GloamLife::FAddMatters>& Askers()
	{
		static TArray<GloamLife::FAddMatters> List;
		return List;
	}

	void Take(FGloamLifeNow& Now, const FGloamLifeRow& Row)
	{
		Now.Effects.Append(Row.Effects);
		if (Row.Special != EGloamLifeGift::None) { Now.Gifts |= 1ull << static_cast<uint32>(Row.Special); }
	}

	const TCHAR* NameOf(EGloamFoeKind Kind)
	{
		// The same words as the enum: what is counted today must still be found when the enum has grown.
		static const TCHAR* const Names[] =
		{
			TEXT("Siltling"), TEXT("BrassUsher"), TEXT("WickAngler"), TEXT("ChimeTender"), TEXT("Swellcap"), TEXT("GlassHeron"),
			TEXT("OldMeridian"), TEXT("Underbloom"), TEXT("KelpHound"), TEXT("LanternCrab"), TEXT("GutterEel"), TEXT("CinderMoth"), TEXT("GlassUrchin"), TEXT("InkRay"),
			TEXT("DrownedDiver"), TEXT("TideCantor"), TEXT("Lampwright"), TEXT("MotherNacre"), TEXT("BellJelly"), TEXT("RustBoar"), TEXT("MirrorEelet"), TEXT("StarOwl"),
			TEXT("ShieldBailiff"), TEXT("WickPriest"), TEXT("BombRunner"), TEXT("ChoirmasterEbb"), TEXT("OrphanEngine"), TEXT("MayorOfTin"), TEXT("TheDream"),
			TEXT("TinWarden"), TEXT("Shutterback"), TEXT("WaxDancer"), TEXT("ClingLamprey"), TEXT("PearlDigger"), TEXT("Dreamcalf"),
		};
		const int32 Index = GloamIndex(Kind);
		return Index < static_cast<int32>(UE_ARRAY_COUNT(Names)) ? Names[Index] : nullptr;
	}
}

// ---------------------------------------------------------------- Shared by the tables

uint32 GloamLifeInner::Seed(const FGloamHeroSave& Hero, const TCHAR* What, int32 At)
{
	uint32 Hash = 2166136261u;
	for (const TCHAR* Each = What; *Each; ++Each) { Hash = (Hash ^ static_cast<uint32>(*Each)) * 16777619u; }
	return HashCombine(HashCombine(static_cast<uint32>(Hero.HeroSeed), Hash), static_cast<uint32>(At));
}

TArray<FName> GloamLifeInner::Deal(FRandomStream& Rng, TArray<FOne> From, int32 HowMany)
{
	TArray<FName> Out;
	while (Out.Num() < HowMany && From.Num() > 0)
	{
		float All = 0.f;
		for (const FOne& Each : From) { All += Each.Weight; }
		float At = Rng.FRand() * All;
		int32 Pick = From.Num() - 1;
		for (int32 Index = 0; Index < From.Num(); ++Index)
		{
			At -= From[Index].Weight;
			if (At < 0.f) { Pick = Index; break; }
		}
		Out.Add(From[Pick].Id);
		From.RemoveAt(Pick);
	}
	return Out;
}

void GloamLifeInner::SetAside(FGloamLife& Life, const TCHAR* Part, FName Name, int32 Number)
{
	if (Name.IsNone()) { return; }
	const FName Which(Part);
	if (Life.Aside.Num() >= 200 || Life.Aside.ContainsByPredicate([&](const FGloamLifeAside& One) { return One.Part == Which && One.Name == Name && One.Number == Number; })) { return; }
	FGloamLifeAside One;
	One.Part = Which;
	One.Name = Name;
	One.Number = Number;
	Life.Aside.Add(One);
}

// ---------------------------------------------------------------- What there is

int32 GloamLife::DescentOf(int32 Floor) { return (FMath::Max(Floor, 1) - 1) / GloamConst::BossEvery + 1; }
void GloamLife::Arrived(EGloamLifeNeed Part) { if (Part < EGloamLifeNeed::Count) { GloamLifeLocal::Parts[static_cast<int32>(Part)] = true; } }
void GloamLife::Forget(EGloamLifeNeed Part) { if (Part < EGloamLifeNeed::Count && Part != EGloamLifeNeed::None) { GloamLifeLocal::Parts[static_cast<int32>(Part)] = false; } }
bool GloamLife::IsThere(EGloamLifeNeed Part) { return Part < EGloamLifeNeed::Count && GloamLifeLocal::Parts[static_cast<int32>(Part)]; }

// ---------------------------------------------------------------- What works on this hero

FGloamLifeNow GloamLife::Of(const FGloamHeroSave& Hero)
{
	using namespace GloamLifeLocal;
	FGloamLifeNow Now;
	const FGloamLife& Life = Hero.Life;
	if (const FGloamLifeRow* Row = Origin(Life.Origin)) { Take(Now, *Row); }
	for (const TPair<int32, FName>& Pair : Life.Memories)
	{
		if (const FGloamLifeRow* Row = Memories().FindByPredicate([&](const FGloamLifeRow& One) { return One.Id == Pair.Value; })) { Take(Now, *Row); }
	}
	for (const FGloamLifeHabit& Each : Life.Habits)
	{
		if (const FHabit* Row = Habit(Each.Habit)) { Take(Now, *Row); }
	}
	if (Life.Marks.Num() > 0)
	{
		for (const FMark& Row : Marks())
		{
			if (const int32 Side = SideOf(Hero, Row.Id); Side > 0) { Take(Now, Row.Sides[Side - 1]); }
		}
	}
	for (const FGloamLifeScar& Each : Life.Scars)
	{
		const FScar* Row = Scar(Each.Scar);
		if (!Row) { continue; }
		const int32 From = Now.Effects.Num();
		Take(Now, *Row);
		if (IsDeep(Hero, Each.Scar)) { for (int32 Index = From; Index < Now.Effects.Num(); ++Index) { Now.Effects[Index].Value *= DeepScar; } }
	}
	for (const FGloamVowOath& Each : Hero.Vows.Sworn) { if (const GloamVows::FVow* Row = GloamVows::Vow(Each.Vow)) { Take(Now, *Row); } }
	return Now;
}

bool GloamLife::Holds(EGloamLifeWhen When, const FGloamLifeMoment& M)
{
	switch (When)
	{
	case EGloamLifeWhen::Always:     return true;
	case EGloamLifeWhen::LowHealth:  return M.Health < 0.30f;
	case EGloamLifeWhen::FullHealth: return M.Health > 0.90f;
	case EGloamLifeWhen::FullGauge:  return M.Gauge > 0.90f;
	case EGloamLifeWhen::LowGauge:   return M.Gauge < 0.25f;
	case EGloamLifeWhen::Still:      return M.StoodStill >= 0.6f;
	case EGloamLifeWhen::AfterHurt:  return M.SinceHurt < 3.f;
	case EGloamLifeWhen::HeavyPack:  return M.PackThings > 30;
	case EGloamLifeWhen::WithFriend: return M.bFriend;
	case EGloamLifeWhen::NoFriend:   return !M.bFriend;
	case EGloamLifeWhen::LongAway:   return M.FloorsAway >= 3;
	case EGloamLifeWhen::DarkFloor:  return M.bDark;
	case EGloamLifeWhen::Early:      return M.AwakeNear > 0 && M.Fight < 8.f;
	case EGloamLifeWhen::Late:       return M.AwakeNear > 0 && M.Fight > 20.f;
	case EGloamLifeWhen::Calm:       return M.AwakeNear == 0;
	case EGloamLifeWhen::Alone:      return M.AwakeNear == 1;
	case EGloamLifeWhen::Crowd:      return M.AwakeNear >= 4;
	case EGloamLifeWhen::Locked:     return M.bFoe && M.bLocked;
	case EGloamLifeWhen::NotLocked:  return M.bFoe && M.bLocks && !M.bLocked;
	case EGloamLifeWhen::Common:     return M.bFoe && !M.bElite && !M.bBoss;
	case EGloamLifeWhen::Elite:      return M.bFoe && M.bElite;
	case EGloamLifeWhen::Boss:       return M.bFoe && M.bBoss;
	case EGloamLifeWhen::Named:      return M.bFoe && M.bNamed;
	case EGloamLifeWhen::Near:       return M.bFoe && M.Distance <= 350.f;
	case EGloamLifeWhen::Far:        return M.bFoe && M.Distance > 900.f;
	case EGloamLifeWhen::Fresh:      return M.bFoe && M.bFresh;
	case EGloamLifeWhen::Ailing:     return M.bFoe && M.bAiling;
	case EGloamLifeWhen::Sound:      return M.bFoe && !M.bAiling;
	case EGloamLifeWhen::Opening:    return M.bBlow && M.bOpening;
	case EGloamLifeWhen::Basic:      return M.bBlow && M.bBasic;
	case EGloamLifeWhen::SameSkill:  return M.bBlow && M.bSkill && M.bSame;
	case EGloamLifeWhen::OtherSkill: return M.bBlow && M.bSkill && !M.bSame;
	case EGloamLifeWhen::Force:      return M.bBlow && M.Element == EGloamElement::Force;
	case EGloamLifeWhen::Ember:      return M.bBlow && M.Element == EGloamElement::Ember;
	case EGloamLifeWhen::Brine:      return M.bBlow && M.Element == EGloamElement::Brine;
	case EGloamLifeWhen::Volt:       return M.bBlow && M.Element == EGloamElement::Volt;
	default:                         return false;
	}
}

float GloamLife::Share(const FGloamLifeNow& Now, EGloamLifeWhat What, const FGloamLifeMoment& Moment)
{
	float Out = 1.f;
	for (const FGloamLifeEffect& Each : Now.Effects)
	{
		if (Each.What == What && Holds(Each.When, Moment) && Holds(Each.And, Moment)) { Out *= 1.f + Each.Value; }
	}
	return FMath::Clamp(Out, 0.25f, 3.f);
}

float GloamLife::Sum(const FGloamLifeNow& Now, EGloamLifeWhat What, const FGloamLifeMoment& Moment)
{
	float Out = 0.f;
	for (const FGloamLifeEffect& Each : Now.Effects)
	{
		if (Each.What == What && Holds(Each.When, Moment) && Holds(Each.And, Moment)) { Out += Each.Value; }
	}
	return Out;
}

// What counts always and has a line on the sheet stands there, so that the Attributes page tells the truth.
TArray<FGloamAffix> GloamLife::Lines(const FGloamHeroSave& Hero)
{
	TArray<FGloamAffix> Out;
	const FGloamLifeNow Now = Of(Hero);
	if (Now.Effects.Num() == 0) { return Out; }
	const auto Put = [&Out](EGloamStat Stat, float Value)
	{
		if (Value == 0.f) { return; }
		FGloamAffix Line;
		Line.Stat = Stat;
		Line.Value = Value;
		Out.Add(Line);
	};
	Put(EGloamStat::CastSpeed, Sum(Now, EGloamLifeWhat::Cast));
	Put(EGloamStat::CooldownCut, -Sum(Now, EGloamLifeWhat::Cooldown));
	Put(EGloamStat::DodgeRecharge, -Sum(Now, EGloamLifeWhat::DodgeRest));
	Put(EGloamStat::Luck, Sum(Now, EGloamLifeWhat::Luck));
	float Regrow = 0.f;                          // of the gauge that fills by itself: only what counts always
	for (const FGloamLifeEffect& Each : Now.Effects)
	{
		if (Each.What == EGloamLifeWhat::Gauge && Each.When == EGloamLifeWhen::Always && Each.And == EGloamLifeWhen::Always) { Regrow += Each.Value; }
	}
	Put(EGloamStat::ManaRegen, Regrow);
	return Out;
}

float GloamLife::PriceShare(const FGloamHeroSave& Hero) { return Share(Of(Hero), EGloamLifeWhat::Price); }
int32 GloamLife::MoreTonics(const FGloamHeroSave& Hero) { return FMath::RoundToInt32(Sum(Of(Hero), EGloamLifeWhat::Tonics)); }
bool GloamLife::Has(const FGloamHeroSave& Hero, EGloamLifeGift Gift) { return Of(Hero).Has(Gift); }

namespace GloamLifeLocal
{
	FName UsedName(EGloamLifeGift Gift)
	{
		switch (Gift)
		{
		case EGloamLifeGift::LastBreath: return FName(TEXT("LastBreath"));
		case EGloamLifeGift::OneDoor:    return FName(TEXT("OneDoor"));
		case EGloamLifeGift::CalledOut:  return FName(TEXT("CalledOut"));
		case EGloamLifeGift::Redraw:     return FName(TEXT("Redraw"));
		default:                         return FName();
		}
	}
}

bool GloamLife::MayUse(const FGloamHeroSave& Hero, EGloamLifeGift Gift, int32 Descent)
{
	const FName Name = GloamLifeLocal::UsedName(Gift);
	return !Name.IsNone() && Has(Hero, Gift) && Hero.Life.Used.FindRef(Name) != Descent + 1;
}

bool GloamLife::Use(FGloamHeroSave& Hero, EGloamLifeGift Gift, int32 Descent)
{
	if (!MayUse(Hero, Gift, Descent)) { return false; }
	Hero.Life.Used.Add(GloamLifeLocal::UsedName(Gift), Descent + 1);
	return true;
}

namespace GloamLifeLocal
{
	// One of the floors two to four of a descent: the first has its bench, or is the very first floor, and the last has the boss.
	bool IsPicked(const FGloamHeroSave& Hero, int32 Floor, EGloamLifeGift Gift, const TCHAR* What)
	{
		const int32 Step = (FMath::Max(Floor, 1) - 1) % GloamConst::BossEvery + 1;
		return Step > 1 && Step < GloamConst::BossEvery && GloamLife::Has(Hero, Gift)
			&& Step == 2 + static_cast<int32>(GloamLifeInner::Seed(Hero, What, GloamLife::DescentOf(Floor)) % static_cast<uint32>(GloamConst::BossEvery - 2));
	}
}

bool GloamLife::IsExtraTrader(const FGloamHeroSave& Hero, int32 Floor) { return GloamLifeLocal::IsPicked(Hero, Floor, EGloamLifeGift::MoreTraders, TEXT("Trader")); }
bool GloamLife::IsVaultFloor(const FGloamHeroSave& Hero, int32 Floor) { return GloamLifeLocal::IsPicked(Hero, Floor, EGloamLifeGift::OneDoor, TEXT("Vault")); }
bool GloamLife::IsCallFloor(const FGloamHeroSave& Hero, int32 Floor) { return GloamLifeLocal::IsPicked(Hero, Floor, EGloamLifeGift::CalledOut, TEXT("Call")); }

bool GloamLife::ForgeTells(const FGloamHeroSave& Hero, int32 PackIndex, FGloamAffix& OutFirst)
{
	if (!Hero.Pack.IsValidIndex(PackIndex) || !Hero.Pack[PackIndex].IsValid() || !Has(Hero, EGloamLifeGift::ForgeTells)) { return false; }
	FGloamItem Copy = Hero.Pack[PackIndex];
	if (GloamRules::ReforgeCost(Copy) <= 0) { return false; }
	// The same dice as UGloamHero::Reforge.
	FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Copy.Id), HashCombine(GetTypeHash(Hero.Filings), GetTypeHash(Hero.Kills)))));
	GloamRulesInner::RollAffixes(Rng, Copy, Hero.HeroClass);
	if (Copy.Affixes.Num() == 0) { return false; }
	OutFirst = Copy.Affixes[0];
	return true;
}

// ---------------------------------------------------------------- Counting

FName GloamLife::FoeName(EGloamFoeKind Kind)
{
	const TCHAR* const Name = GloamLifeLocal::NameOf(Kind);
	if (Name) { return FName(*(FString(TEXT("Foe.")) + Name)); }
	return FName(*(FString(TEXT("Foe.")) + StaticEnum<EGloamFoeKind>()->GetNameStringByValue(static_cast<int64>(Kind))));       // a kind of a later round
}

void GloamLife::Count(FGloamHeroSave& Hero, FName What, int32 By)
{
	if (What.IsNone() || By <= 0) { return; }
	int32* Known = Hero.Life.Tally.Find(What);
	if (!Known)
	{
		if (Hero.Life.Tally.Num() >= GloamLifeLocal::MostNames) { return; }
		Known = &Hero.Life.Tally.Add(What, 0);
	}
	*Known = static_cast<int32>(FMath::Min(static_cast<int64>(*Known) + By, static_cast<int64>(GloamLifeLocal::TopCount)));
}

int32 GloamLife::Counted(const FGloamHeroSave& Hero, FName What) { return Hero.Life.Tally.FindRef(What); }

int32 GloamLife::Lately(const FGloamHeroSave& Hero, FName What)
{
	// The youngest note that is ten levels old, or the oldest there is when the hero has not come so far since.
	const FGloamTallyNote* From = nullptr;
	for (const FGloamTallyNote& Each : Hero.Life.Notes)
	{
		if (Each.Level <= Hero.Level - 10 && (!From || Each.Level > From->Level)) { From = &Each; }
	}
	return FMath::Max(Counted(Hero, What) - (From ? From->Counts.FindRef(What) : 0), 0);
}

void GloamLife::NoteLevel(FGloamHeroSave& Hero)
{
	const int32 At = Hero.Level / 5 * 5;
	FGloamLife& Life = Hero.Life;
	if (At < 5 || Life.Notes.ContainsByPredicate([At](const FGloamTallyNote& One) { return One.Level >= At; })) { return; }
	FGloamTallyNote Note;
	Note.Level = At;
	for (const FHabit& Row : Habits())
	{
		for (const TCHAR* Name : { Row.Cue.Count, Row.Cue.Per })
		{
			if (Name) { if (const int32 Now = Counted(Hero, FName(Name)); Now > 0) { Note.Counts.Add(FName(Name), Now); } }
		}
	}
	Life.Notes.Add(Note);
	while (Life.Notes.Num() > GloamLifeLocal::NotesKept) { Life.Notes.RemoveAt(0); }
}

// ---------------------------------------------------------------- The Life page

const FGloamLifeRow* GloamLife::Find(FName Id)
{
	if (Id.IsNone()) { return nullptr; }
	if (const FGloamLifeRow* Row = Origin(Id)) { return Row; }
	if (const FGloamLifeRow* Row = Habit(Id)) { return Row; }
	if (const FGloamLifeRow* Row = Scar(Id)) { return Row; }
	if (const FGloamLifeRow* Row = Memories().FindByPredicate([Id](const FGloamLifeRow& One) { return One.Id == Id; })) { return Row; }
	for (const FMark& Each : Marks())
	{
		for (const FGloamLifeRow& Side : Each.Sides) { if (Side.Id == Id) { return &Side; } }
	}
	return nullptr;
}

FText GloamLife::Tells(const FGloamLifeRow& Row)
{
	const bool bGift = IsThere(Row.Needs);
	const bool bPrice = IsThere(Row.PriceNeeds);
	if (bGift && bPrice) { return FText(); }
	return !bGift ? LOCTEXT("GiftWaits", "What it gives begins later in this tale") : LOCTEXT("PriceWaits", "The trouble has not found you yet");
}

void GloamLife::AlsoAsk(FAddMatters Who) { if (Who) { GloamLifeLocal::Askers().AddUnique(Who); } }

TArray<GloamLife::FMatter> GloamLife::Matters(const FGloamHeroSave& Hero, int32 Most)
{
	TArray<FMatter> Out;
	const auto Put = [&Out](const FText& Line, const FText& Where)
	{
		FMatter One;
		One.Line = Line;
		One.Where = Where;
		Out.Add(One);
	};
	const FText Fire = LOCTEXT("AtFire", "at the Mooring");
	const FText Here = LOCTEXT("Here", "here");
	if (MayTakeScar(Hero)) { Put(LOCTEXT("MatterFall", "Your last fall asks its price"), Here); }
	if (MayChooseOrigin(Hero)) { Put(LOCTEXT("MatterOrigin", "Nobody knows where you are from"), Fire); }
	if (const int32 Due = HabitDue(Hero); Due > 0) { Put(FText::Format(LOCTEXT("MatterHabit", "A habit has grown at level {0}"), Due), Fire); }
	if (const int32 Due = MemoryDue(Hero); Due > 0) { Put(LOCTEXT("MatterMemory", "Something comes back to you"), Fire); }
	int32 Unturned = 0;
	for (const FMark& Row : Marks()) { Unturned += IsOpen(Hero, Row) && !Hero.Life.Marks.Contains(Row.Id) ? 1 : 0; }
	if (Unturned > 0) { Put(FText::Format(LOCTEXT("MatterMark", "{0} {0}|plural(one=mark waits,other=marks wait) for a side"), Unturned), Here); }
	if (Hero.AttributePoints > 0) { Put(FText::Format(LOCTEXT("MatterPoints", "{0} attribute {0}|plural(one=point,other=points) to spend"), Hero.AttributePoints), LOCTEXT("OtherSide", "on the other side of this page")); }
	if (Hero.Calling == EGloamHeroClass::Count && GloamCalling::MayChoose(Hero)) { Put(LOCTEXT("MatterCalling", "A second calling may be chosen"), LOCTEXT("AtSkills", "on the Skills page")); }
	for (const EGloamSpell Skill : GloamPaths::Skills())
	{
		if (GloamCalling::Knows(Hero, Skill) && GloamPaths::IsWaiting(Hero, Skill))
		{
			Put(FText::Format(LOCTEXT("MatterPath", "{0} has come to a fork"), GloamRules::Spell(Skill).Name), LOCTEXT("AtSkillsToo", "on the Skills page"));
			break;
		}
	}
	for (const FAddMatters Each : GloamLifeLocal::Askers()) { Each(Hero, Out); }
	while (Out.Num() > FMath::Max(Most, 0)) { Out.Pop(); }
	return Out;
}

// ---------------------------------------------------------------- Repair

void GloamLife::Repair(FGloamHeroSave& Hero)
{
	using namespace GloamLifeInner;
	FGloamLife& Life = Hero.Life;

	// What was set aside comes back when its row is known again, if its place is still free.
	const TArray<FGloamLifeAside> Was = Life.Aside;
	Life.Aside.Reset();
	for (const FGloamLifeAside& Each : Was)
	{
		if (Each.Part == FName(TEXT("Origin")) && Origin(Each.Name) && Life.Origin.IsNone()) { Life.Origin = Each.Name; }
		else if (Each.Part == FName(TEXT("Habit")) && Habit(Each.Name) && HabitAt(Hero, Each.Number).IsNone() && !Life.Habits.ContainsByPredicate([&](const FGloamLifeHabit& One) { return One.Habit == Each.Name; }))
		{
			Life.Habits.RemoveAll([&](const FGloamLifeHabit& One) { return One.Level == Each.Number; });
			FGloamLifeHabit One;
			One.Level = Each.Number;
			One.Habit = Each.Name;
			Life.Habits.Add(One);
		}
		else if (Each.Part == FName(TEXT("Scar")) && Scar(Each.Name) && Life.Scars.Num() < MostScars)
		{
			FGloamLifeScar One;
			One.Scar = Each.Name;
			One.Floor = Each.Number;
			Life.Scars.Add(One);
		}
		else if (Each.Part == FName(TEXT("Memory")) && IsMemory(Each.Name) && !Life.Memories.Contains(Each.Number)) { Life.Memories.Add(Each.Number, Each.Name); }
		else if (Each.Part == FName(TEXT("Mark")) && Mark(Each.Name) && !Life.Marks.Contains(Each.Name)) { Life.Marks.Add(Each.Name, Each.Number); }
		else { SetAside(Life, *Each.Part.ToString(), Each.Name, Each.Number); }
	}

	TArray<FName> Broken;
	for (TPair<FName, int32>& Pair : Life.Tally) { if (Pair.Key.IsNone() || Pair.Value < 0) { Broken.Add(Pair.Key); } }
	for (const FName Name : Broken) { Life.Tally.Remove(Name); }
	Life.Notes.RemoveAll([&Hero](const FGloamTallyNote& One) { return One.Level < 5 || One.Level > Hero.Level; });
	Life.Notes.StableSort([](const FGloamTallyNote& A, const FGloamTallyNote& B) { return A.Level < B.Level; });
	while (Life.Notes.Num() > GloamLifeLocal::NotesKept) { Life.Notes.RemoveAt(0); }

	if (!Life.Origin.IsNone() && !Origin(Life.Origin)) { SetAside(Life, TEXT("Origin"), Life.Origin, 0); Life.Origin = FName(); }
	Life.Origins.At = FMath::Clamp(Life.Origins.At, 0, 1);
	Life.Origins.Cards.RemoveAll([](const FName& One) { return Origin(One) == nullptr; });
	if (Life.Origins.Cards.Num() < 3) { Life.Origins.Cards.Reset(); }

	// Habits: one in each place, none twice.
	TArray<FGloamLifeHabit> Kept;
	for (const FGloamLifeHabit& Each : Life.Habits)
	{
		const bool bPlace = IsHabitLevel(Each.Level) && Each.Level <= Hero.Level;
		const bool bKnown = Each.Habit.IsNone() || Habit(Each.Habit) != nullptr;
		const bool bTwice = Kept.ContainsByPredicate([&Each](const FGloamLifeHabit& One) { return One.Level == Each.Level || (!Each.Habit.IsNone() && One.Habit == Each.Habit); });
		if (bPlace && bKnown && !bTwice) { Kept.Add(Each); }
		else if (!bKnown) { SetAside(Life, TEXT("Habit"), Each.Habit, Each.Level); }
	}
	Kept.StableSort([](const FGloamLifeHabit& A, const FGloamLifeHabit& B) { return A.Level < B.Level; });
	Life.Habits = Kept;
	Life.HabitCards.Cards.RemoveAll([](const FName& One) { return Habit(One) == nullptr; });
	if (!IsHabitLevel(Life.HabitCards.At) || Life.HabitCards.At > Hero.Level || Life.HabitCards.Cards.Num() == 0) { Life.HabitCards = FGloamLifeCards(); }

	Life.MemoryCards.Cards.RemoveAll([](const FName& One) { return !IsMemory(One); });
	TArray<int32> Faded;
	for (const TPair<int32, FName>& Pair : Life.Memories)
	{
		if (!IsMemory(Pair.Value)) { Faded.Add(Pair.Key); SetAside(Life, TEXT("Memory"), Pair.Value, Pair.Key); }
	}
	for (const int32 Descent : Faded) { Life.Memories.Remove(Descent); }

	TArray<FName> Lost;
	for (TPair<FName, int32>& Pair : Life.Marks)
	{
		if (!Mark(Pair.Key)) { Lost.Add(Pair.Key); SetAside(Life, TEXT("Mark"), Pair.Key, Pair.Value); }
		else if (Pair.Value != Fighting && Pair.Value != Outside) { Lost.Add(Pair.Key); }
	}
	for (const FName Name : Lost) { Life.Marks.Remove(Name); }

	TArray<FGloamLifeScar> Skin;
	for (const FGloamLifeScar& Each : Life.Scars)
	{
		if (!Scar(Each.Scar)) { SetAside(Life, TEXT("Scar"), Each.Scar, Each.Floor); }
		else if (Skin.Num() < MostScars && !Skin.ContainsByPredicate([&Each](const FGloamLifeScar& One) { return One.Scar == Each.Scar; })) { Skin.Add(Each); }
	}
	Life.Scars = Skin;

	Life.Fall.Scars.RemoveAll([](const FName& One) { return Scar(One) == nullptr; });
	if (!FMath::IsFinite(Life.Fall.LostXp) || Life.Fall.LostXp < 0.f) { Life.Fall = FGloamLifeFall(); }
}

#undef LOCTEXT_NAMESPACE
