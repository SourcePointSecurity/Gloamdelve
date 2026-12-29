// The fourteen vows and their rules. The figures are weighed in GloamVowsTests.cpp, by the same measure as origins and habits.
#include "Rules/GloamVows.h"

#include "GloamRules.h"
#include "Foes/GloamCompanion.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamLifeInner.h"
#include "Rules/GloamTrust.h"

#define LOCTEXT_NAMESPACE "GloamVows"

namespace GloamVowsLocal
{
	using EWhat = EGloamLifeWhat;
	using EWhen = EGloamLifeWhen;
	using EAct = EGloamVowAct;
	using FVow = GloamVows::FVow;

	constexpr int32 VoicesOfOne = 3;
	constexpr int32 SkillsForOne = 5;            // with the basic one: below that the promise costs nothing
	constexpr int32 CoatFromLevel = 8;
	constexpr int32 CoatPieces = 5;
	constexpr int32 MostHeard = 2;               // of the people of the house
	constexpr float SeenWeight = 0.35f;          // of one that has been sworn lately
	constexpr float LongestStay = 36000.f;
	constexpr int32 TopCount = 1000000;
	constexpr int32 ALot = 1000;

	FVow Make(const TCHAR* Id, EAct Act, int32 Limit, const FText& Name, const FText& Promise, const FText& Gift, const FText& Warns, const TArray<FGloamLifeEffect>& Effects, EGloamLifeGift Special = EGloamLifeGift::None)
	{
		FVow Out;
		Out.Id = FName(Id);
		Out.Act = Act;
		Out.Limit = Limit;
		Out.Name = Name;
		Out.Price = Promise;
		Out.Gift = Gift;
		Out.Warns = Warns;
		Out.Effects = Effects;
		Out.Special = Special;
		return Out;
	}

	const TArray<FVow>& Table()
	{
		static const TArray<FVow> Rows =
		{
			Make(TEXT("OpenHand"), EAct::Filings, 0, LOCTEXT("OpenHand", "Open hand"), LOCTEXT("OpenHandRule", "You pick up no filings. They stay where they fall"),
				LOCTEXT("OpenHandGift", "3 of 10 finds are one step rarer, up to Moonlit"), FText(), {}),
			Make(TEXT("OneVoice"), EAct::Skill, 0, LOCTEXT("OneVoice", "One voice"), LOCTEXT("OneVoiceRule", "Below you use three skills only: the first three you call on. Your basic attack is free"),
				LOCTEXT("OneVoiceGift", "These three strike 20% harder"), LOCTEXT("OneVoiceWarns", "You swore to speak with three skills"),
				{ { EWhat::Strike, 0.20f, EWhen::SameSkill }, { EWhat::Strike, 0.20f, EWhen::OtherSkill } }),
			Make(TEXT("NoSleep"), EAct::Camp, 0, LOCTEXT("NoSleep", "No sleep"), LOCTEXT("NoSleepRule", "You light no fire and rest at no camp"),
				LOCTEXT("NoSleepGift", "You walk 12% faster"), LOCTEXT("NoSleepWarns", "You swore not to rest"), { { EWhat::Speed, 0.12f } }),
			Make(TEXT("DryThroat"), EAct::Tonic, 0, LOCTEXT("DryThroat", "Dry throat"), LOCTEXT("DryThroatRule", "You drink nothing below, no tonic and no brew"),
				LOCTEXT("DryThroatGift", "An elite that falls gives you back a quarter of your health"), LOCTEXT("DryThroatWarns", "You swore to drink nothing"), {}),
			Make(TEXT("NoWayBack"), EAct::Home, 0, LOCTEXT("NoWayBack", "No way back"), LOCTEXT("NoWayBackRule", "You do not come home before the vow ends. Only a fall may carry you there"),
				LOCTEXT("NoWayBackGift", "From the third floor on you strike 16% harder"), LOCTEXT("NoWayBackWarns", "You swore not to come home yet"), { { EWhat::Strike, 0.16f, EWhen::LongAway } }),
			Make(TEXT("ShutLids"), EAct::Chest, 0, LOCTEXT("ShutLids", "Shut lids"), LOCTEXT("ShutLidsRule", "You open no chest"),
				LOCTEXT("ShutLidsGift", "Every boss leaves four finds more"), LOCTEXT("ShutLidsWarns", "You swore to leave the lids shut"), {}),
			Make(TEXT("MeasuredStep"), EAct::Dodge, 12, LOCTEXT("MeasuredStep", "Measured step"), LOCTEXT("MeasuredStepRule", "You dodge at most 12 times on a floor"),
				LOCTEXT("MeasuredStepGift", "Blows hurt you 15% less"), LOCTEXT("MeasuredStepWarns", "You swore to dodge no more than this"), { { EWhat::Hurt, -0.15f } }),
			Make(TEXT("ShortCandle"), EAct::Time, 360, LOCTEXT("ShortCandle", "Short candle"), LOCTEXT("ShortCandleRule", "You leave every floor within 6 minutes. A boss may take longer"),
				LOCTEXT("ShortCandleGift", "Skills come back 12% sooner"), LOCTEXT("ShortCandleWarns", "Your candle burns low"), { { EWhat::Cooldown, -0.12f } }),
			Make(TEXT("NoneLeft"), EAct::Leave, 0, LOCTEXT("NoneLeft", "None left"), LOCTEXT("NoneLeftRule", "You leave no floor before 7 of 10 of its foes have fallen"),
				LOCTEXT("NoneLeftGift", "You learn 15% more from everything"), LOCTEXT("NoneLeftWarns", "You swore to leave none behind"), { { EWhat::Xp, 0.15f } }),
			Make(TEXT("OwnFeet"), EAct::Friend, 0, LOCTEXT("OwnFeet", "On my own feet"), LOCTEXT("OwnFeetRule", "Nobody goes down with you"),
				LOCTEXT("OwnFeetGift", "You strike 10% harder, and blows hurt you 8% less"), LOCTEXT("OwnFeetWarns", "You swore to go alone"),
				{ { EWhat::Strike, 0.10f, EWhen::NoFriend }, { EWhat::Hurt, -0.08f, EWhen::NoFriend } }),
			Make(TEXT("OldCoat"), EAct::Change, 0, LOCTEXT("OldCoat", "The old coat"), LOCTEXT("OldCoatRule", "You change nothing you wear, weapons and rings included"),
				LOCTEXT("OldCoatGift", "Blows hurt you 14% less"), LOCTEXT("OldCoatWarns", "You swore to keep on what you wear. Put it back before you leave this floor"), { { EWhat::Hurt, -0.14f } }),
			Make(TEXT("OweNobody"), EAct::Deal, 0, LOCTEXT("OweNobody", "Owe nobody"), LOCTEXT("OweNobodyRule", "Below you use no shrine and no font, and you buy from nobody"),
				LOCTEXT("OweNobodyGift", "Your gauge fills 20% faster, and everything heals you 15% more"), LOCTEXT("OweNobodyWarns", "You swore to take nothing from anybody"),
				{ { EWhat::Gauge, 0.20f }, { EWhat::Heal, 0.15f } }),
			Make(TEXT("KnockFirst"), EAct::Sleeper, 3, LOCTEXT("KnockFirst", "Knock first"), LOCTEXT("KnockFirstRule", "You strike nobody who sleeps. It may happen three times on a floor"),
				LOCTEXT("KnockFirstGift", "In the first 8 seconds of a fight you strike 18% harder"), LOCTEXT("KnockFirstWarns", "You swore to strike no sleeper"), { { EWhat::Strike, 0.18f, EWhen::Early } }),
			Make(TEXT("ShutChart"), EAct::Map, 0, LOCTEXT("ShutChart", "Shut chart"), LOCTEXT("ShutChartRule", "You look at no map, and the small one is gone as well"),
				LOCTEXT("ShutChartGift", "At a door you hear how many wait behind it, and foes notice you from 30% less far"), LOCTEXT("ShutChartWarns", "You swore to find your own way"),
				{ { EWhat::Wake, -0.30f } }, EGloamLifeGift::HearRoom),
		};
		return Rows;
	}

	FName CountOf(EAct Act)
	{
		switch (Act)
		{
		case EAct::Dodge:   return FName(TEXT("Dodge"));
		case EAct::Sleeper: return FName(TEXT("Sleeper"));
		default:            return FName();
		}
	}

	FName FellName() { return FName(TEXT("Fell")); }

	FName NameOf(EGloamSpell Skill) { return FName(*StaticEnum<EGloamSpell>()->GetNameStringByValue(static_cast<int64>(Skill))); }

	int32 SkillsInHand(const FGloamHeroSave& Hero)
	{
		int32 Out = 0;
		for (int32 Index = 1; Index < GloamCount<EGloamSpell>(); ++Index)
		{
			const EGloamSpell Skill = static_cast<EGloamSpell>(Index);
			Out += GloamCalling::Knows(Hero, Skill) && (GloamCalling::IsBorrowed(Hero, Skill) || GloamRules::Spell(Skill).UnlockLevel <= Hero.Level) ? 1 : 0;
		}
		return Out;
	}

	TArray<FGuid> CoatOf(const FGloamHeroSave& Hero)
	{
		TArray<FGuid> Out;
		for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
		{
			if (const FGloamItem* Item = Hero.Worn.Find(static_cast<EGloamSlot>(Index)); Item && Item->IsValid()) { Out.Add(Item->Id); }
		}
		if (Hero.SecondWeapon.IsValid()) { Out.Add(Hero.SecondWeapon.Id); }         // on the back: whoever draws it changes nothing
		return Out;
	}

	// Two promises that nobody could keep together.
	bool Clash(FName A, FName B)
	{
		const FName Slow(TEXT("NoneLeft"));
		const FName Quick(TEXT("ShortCandle"));
		return (A == Slow && B == Quick) || (A == Quick && B == Slow);
	}

	FGloamVowOath* Mine(FGloamHeroSave& Hero, FName Id) { return Hero.Vows.Sworn.FindByPredicate([Id](const FGloamVowOath& One) { return One.Vow == Id; }); }

	int32 FreeCell(const FGloamHeroSave& Hero) { return Hero.Pack.IndexOfByPredicate([](const FGloamItem& Item) { return !Item.IsValid(); }); }

	FRandomStream GiftDice(const FGloamHeroSave& Hero, const TCHAR* What, const FGloamVowGift& Gift) { return FRandomStream(static_cast<int32>(GloamLifeInner::Seed(Hero, What, Gift.Number))); }
}

// ---------------------------------------------------------------- What there is

const TArray<GloamVows::FVow>& GloamVows::Vows() { return GloamVowsLocal::Table(); }
const GloamVows::FVow* GloamVows::Vow(FName Id) { return Vows().FindByPredicate([Id](const FVow& One) { return One.Id == Id; }); }

int32 GloamVows::Most(const FGloamHeroSave& Hero) { return FMath::Clamp(1 + GloamHome::MoreVows(Hero), 1, FGloamVowsSave::MostSworn); }

bool GloamVows::Fits(const FGloamHeroSave& Hero, const FVow& Row)
{
	using namespace GloamVowsLocal;
	switch (Row.Act)
	{
	// Leave the first five levels free for learning the six starting controls, as before.
	case EAct::Skill: return Hero.Level >= 6 && SkillsInHand(Hero) >= SkillsForOne;
	case EAct::Change: return Hero.Level >= CoatFromLevel && CoatOf(Hero).Num() >= CoatPieces;
	case EAct::Friend:
		for (const TPair<EGloamCompanion, FGloamCompanionState>& Pair : Hero.Companions) { if (Pair.Value.bKnown) { return true; } }
		return Hero.With != EGloamCompanion::None;
	default: return true;
	}
}

TArray<FName> GloamVows::Cards(FGloamHeroSave& Hero)
{
	using namespace GloamVowsLocal;
	FGloamVowsSave& Save = Hero.Vows;
	if (Save.Cards.Num() > 0) { return Save.Cards; }
	TArray<GloamLifeInner::FOne> From;
	for (const FVow& Row : Vows())
	{
		if (Oath(Hero, Row.Id) || !Fits(Hero, Row)) { continue; }
		GloamLifeInner::FOne One;
		One.Id = Row.Id;
		One.Weight = Save.Lately.Contains(Row.Id) ? SeenWeight : 1.f;
		From.Add(One);
	}
	// The one he swore last is not asked of him again at once.
	if (Save.Lately.Num() > 0) { const FName Last = Save.Lately.Last(); From.RemoveAll([Last](const GloamLifeInner::FOne& One) { return One.Id == Last; }); }
	FRandomStream Rng(static_cast<int32>(GloamLifeInner::Seed(Hero, TEXT("Vow"), Save.Deal)));
	Save.Cards = GloamLifeInner::Deal(Rng, From, CardCount);
	return Save.Cards;
}

FText GloamVows::WhyNot(const FGloamHeroSave& Hero, FName Id)
{
	const FVow* Row = Vow(Id);
	if (!Row || !Hero.Vows.Cards.Contains(Id)) { return LOCTEXT("NotAsked", "Nobody asks this of you now."); }
	if (Oath(Hero, Id)) { return LOCTEXT("Already", "You have sworn this."); }
	if (FMath::Max(Hero.Vows.Taken, Hero.Vows.Sworn.Num()) >= Most(Hero))
	{
		return Hero.Vows.Sworn.Num() > 0 ? LOCTEXT("Enough", "One word at a time. This one holds until a boss falls.") : LOCTEXT("Cheap", "You broke your word. Nobody takes another before the next boss has fallen.");
	}
	for (const FGloamVowOath& Each : Hero.Vows.Sworn)
	{
		if (const FVow* Other = Vow(Each.Vow); Other && GloamVowsLocal::Clash(Each.Vow, Id)) { return FText::Format(LOCTEXT("Clash", "Nobody could keep this together with {0}."), Other->Name); }
	}
	return FText();
}

bool GloamVows::Swear(FGloamHeroSave& Hero, FName Id)
{
	using namespace GloamVowsLocal;
	if (!WhyNot(Hero, Id).IsEmpty()) { return false; }
	FGloamVowsSave& Save = Hero.Vows;
	FGloamVowOath One;
	One.Vow = Id;
	// Who hears it: two people of the house, and the friend who would have gone along.
	FRandomStream Rng(static_cast<int32>(GloamLifeInner::Seed(Hero, TEXT("VowHeard"), Save.Deal * 2 + Save.Taken)));
	TArray<FName> House = GloamHome::Those(Hero, GloamHome::LivesHere);
	while (House.Num() > 0 && One.Heard.Num() < MostHeard)
	{
		const int32 Pick = Rng.RandHelper(House.Num());
		One.Heard.Add(House[Pick]);
		House.RemoveAt(Pick);
	}
	if (const FName Friend = GloamTrust::IdOf(Hero.With); !Friend.IsNone()) { One.Heard.Add(Friend); }
	const FVow& Row = *Vow(Id);
	if (Row.Act == EAct::Friend) { Hero.With = EGloamCompanion::None; }              // whoever stood beside him stays at the harbour
	if (Row.Act == EAct::Change) { One.Coat = CoatOf(Hero); }
	Save.Sworn.Add(One);
	++Save.Taken;
	Save.Lately.Remove(Id);
	Save.Lately.Add(Id);
	while (Save.Lately.Num() > FGloamVowsSave::MostLately) { Save.Lately.RemoveAt(0); }
	GloamLife::Count(Hero, TEXT("VowsSworn"));
	return true;
}

// ---------------------------------------------------------------- While it holds

const FGloamVowOath* GloamVows::Oath(const FGloamHeroSave& Hero, FName Id) { return Hero.Vows.Sworn.FindByPredicate([Id](const FGloamVowOath& One) { return One.Vow == Id; }); }

const GloamVows::FVow* GloamVows::Against(const FGloamHeroSave& Hero, EGloamVowAct Act)
{
	if (Act == EGloamVowAct::None) { return nullptr; }
	for (const FGloamVowOath& Each : Hero.Vows.Sworn) { if (const FVow* Row = Vow(Each.Vow); Row && Row->Act == Act) { return Row; } }
	return nullptr;
}

int32 GloamVows::Done(const FGloamHeroSave& Hero, EGloamVowAct Act)
{
	const FName What = GloamVowsLocal::CountOf(Act);
	return What.IsNone() ? 0 : Hero.Vows.Here.FindRef(What);
}

int32 GloamVows::Left(const FGloamHeroSave& Hero, EGloamVowAct Act)
{
	const FVow* Row = Against(Hero, Act);
	if (!Row) { return GloamVowsLocal::ALot; }
	return GloamVowsLocal::CountOf(Act).IsNone() ? 0 : FMath::Max(Row->Limit - Done(Hero, Act), 0);
}

void GloamVows::Note(FGloamHeroSave& Hero, EGloamVowAct Act)
{
	const FName What = GloamVowsLocal::CountOf(Act);
	if (What.IsNone() || !Against(Hero, Act)) { return; }
	int32& Many = Hero.Vows.Here.FindOrAdd(What);
	Many = FMath::Min(Many + 1, GloamVowsLocal::TopCount);
}

float GloamVows::SecondsLeft(const FGloamHeroSave& Hero)
{
	const FVow* Row = Against(Hero, EGloamVowAct::Time);
	return Row ? FMath::Max(static_cast<float>(Row->Limit) - Hero.Vows.Seconds, 0.f) : -1.f;
}

bool GloamVows::IsVoice(const FGloamHeroSave& Hero, EGloamSpell Skill)
{
	const FVow* Row = Against(Hero, EGloamVowAct::Skill);
	const FGloamVowOath* One = Row ? Oath(Hero, Row->Id) : nullptr;
	return !One || Skill == EGloamSpell::None || One->Voice.Num() < GloamVowsLocal::VoicesOfOne || One->Voice.Contains(GloamVowsLocal::NameOf(Skill));
}

void GloamVows::Speak(FGloamHeroSave& Hero, EGloamSpell Skill)
{
	const FVow* Row = Against(Hero, EGloamVowAct::Skill);
	FGloamVowOath* One = Row ? GloamVowsLocal::Mine(Hero, Row->Id) : nullptr;
	if (One && Skill != EGloamSpell::None && One->Voice.Num() < GloamVowsLocal::VoicesOfOne) { One->Voice.AddUnique(GloamVowsLocal::NameOf(Skill)); }
}

bool GloamVows::WearsTheSame(const FGloamHeroSave& Hero)
{
	const FVow* Row = Against(Hero, EGloamVowAct::Change);
	const FGloamVowOath* One = Row ? Oath(Hero, Row->Id) : nullptr;
	if (!One) { return true; }
	const TArray<FGuid> Now = GloamVowsLocal::CoatOf(Hero);
	if (Now.Num() != One->Coat.Num()) { return false; }
	for (const FGuid& Each : Now) { if (!One->Coat.Contains(Each)) { return false; } }
	return true;
}

EGloamRarity GloamVows::Rarer(const FGloamHeroSave& Hero, EGloamRarity Was, int32 Dice, int32 Floor)
{
	if (!Against(Hero, EGloamVowAct::Filings) || FRandomStream(Dice).GetFraction() >= RarerChance) { return Was; }
	switch (Was)
	{
	case EGloamRarity::Plain:  return EGloamRarity::Etched;
	case EGloamRarity::Etched: return EGloamRarity::Gilded;
	case EGloamRarity::Gilded: return Floor >= GloamConst::MoonlitFromFloor ? EGloamRarity::Moonlit : Was;
	default:                   return Was;           // Storied, Matched and Abyssal things have rules of their own
	}
}

bool GloamVows::MayLeave(const FGloamHeroSave& Hero, int32 Fell, int32 Stand)
{
	const int32 All = FMath::Max(Fell, 0) + FMath::Max(Stand, 0);
	return !Against(Hero, EGloamVowAct::Leave) || Stand <= 0 || static_cast<float>(Stand) <= MostStand * static_cast<float>(All);
}

// ---------------------------------------------------------------- Floors

void GloamVows::Enter(FGloamHeroSave& Hero, int32 Seed)
{
	if (Hero.Vows.FloorSeed == Seed) { return; }
	Hero.Vows.FloorSeed = Seed;
	Hero.Vows.Seconds = 0.f;
	Hero.Vows.Here.Reset();
}

void GloamVows::FoeFell(FGloamHeroSave& Hero)
{
	if (!Against(Hero, EGloamVowAct::Leave)) { return; }
	int32& Many = Hero.Vows.Here.FindOrAdd(GloamVowsLocal::FellName());
	Many = FMath::Min(Many + 1, GloamVowsLocal::TopCount);
}

bool GloamVows::Counts(const FGloamHeroSave& Hero, int32 Floor) { return Floor > Hero.DeepestFloor - NotBelow; }

void GloamVows::FloorDone(FGloamHeroSave& Hero, int32 Floor, bool bBossFloor)
{
	if (bBossFloor || !Counts(Hero, Floor)) { return; }          // the floor of a boss is counted when he falls
	for (FGloamVowOath& Each : Hero.Vows.Sworn) { Each.Walked = FMath::Min(Each.Walked + 1, GloamVowsLocal::TopCount); }
}

int32 GloamVows::FloorsLeft(const FGloamVowOath& Sworn) { return FMath::Max(LeastFloors - 1 - Sworn.Walked, 0); }

// ---------------------------------------------------------------- How it ends

TArray<GloamVows::FEnd> GloamVows::BossFell(FGloamHeroSave& Hero, int32 Floor)
{
	TArray<FEnd> Out;
	if (!Counts(Hero, Floor)) { return Out; }
	FGloamVowsSave& Save = Hero.Vows;
	if (Against(Hero, EGloamVowAct::Change) && !WearsTheSame(Hero))
	{
		FEnd One;
		if (Break(Hero, Against(Hero, EGloamVowAct::Change)->Id, &One)) { Out.Add(One); }
	}
	TArray<FGloamVowOath> Holds;
	for (FGloamVowOath& Each : Save.Sworn)
	{
		const bool bEnds = FloorsLeft(Each) <= 0;
		Each.Walked = FMath::Min(Each.Walked + 1, GloamVowsLocal::TopCount);
		if (!bEnds) { Holds.Add(Each); continue; }
		FEnd One;
		One.Vow = Each.Vow;
		One.bKept = true;
		Out.Add(One);
		++Save.Kept.FindOrAdd(Each.Vow);
		++Save.Knots;
		FGloamVowGift Gift;
		Gift.Number = KeptInAll(Hero);
		Gift.Floor = FMath::Max(Floor, 1);
		Save.Gifts.Add(Gift);
		while (Save.Gifts.Num() > FGloamVowsSave::MostGifts) { Save.Gifts.RemoveAt(0); }
		GloamLife::Count(Hero, TEXT("VowsKept"));
	}
	Save.Sworn = Holds;
	// Another descent, other cards.
	++Save.Deal;
	Save.Taken = Save.Sworn.Num();
	Save.Cards.Reset();
	return Out;
}

bool GloamVows::Break(FGloamHeroSave& Hero, FName Id, FEnd* Out)
{
	const FGloamVowOath* One = Oath(Hero, Id);
	if (!One) { return false; }
	FEnd End;
	End.Vow = Id;
	End.Heard = One->Heard;
	for (const FName Each : End.Heard)
	{
		if (const EGloamCompanion Who = GloamTrust::WhoIs(Each); Who != EGloamCompanion::None)
		{
			float Spent = 0.f;                              // of no floor: this happens once
			GloamTrust::Move(Hero, Who, -TrustLost, Spent);
		}
		else { GloamHome::Vote(Hero, Each, -1); }
	}
	Hero.Vows.Sworn.RemoveAll([Id](const FGloamVowOath& Each) { return Each.Vow == Id; });
	Hero.Vows.Broken = FMath::Min(Hero.Vows.Broken + 1, GloamVowsLocal::TopCount);
	GloamLife::Count(Hero, TEXT("VowsBroken"));
	if (Out) { *Out = End; }
	return true;
}

FText GloamVows::NamesOf(const TArray<FName>& Heard)
{
	TArray<FText> Names;
	for (const FName Each : Heard)
	{
		const EGloamCompanion Who = GloamTrust::WhoIs(Each);
		if (Who == EGloamCompanion::Young) { Names.Add(LOCTEXT("YoungOne", "the animal beside you")); }
		else if (Who != EGloamCompanion::None) { Names.Add(GloamCompanions::Row(Who).Short); }
		else if (const GloamHome::FPerson* Person = GloamHome::Find(Each)) { Names.Add(Person->Name); }
	}
	FText Out;
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		Out = Index == 0 ? Names[0] : FText::Format(Index == Names.Num() - 1 ? LOCTEXT("LastName", "{0} and {1}") : LOCTEXT("NextName", "{0}, {1}"), Out, Names[Index]);
	}
	return Out;
}

// ---------------------------------------------------------------- Thanks

FGloamLens GloamVows::LensOf(const FGloamHeroSave& Hero, const FGloamVowGift& Gift)
{
	FRandomStream Rng = GloamVowsLocal::GiftDice(Hero, TEXT("VowLens"), Gift);
	FGloamLens Out = GloamRules::RollLens(Rng, 1, 0.f);
	Out.Quality = LensQuality;
	return Out;
}

FGloamItem GloamVows::ItemOf(const FGloamHeroSave& Hero, const FGloamVowGift& Gift)
{
	if (Gift.Floor < GloamConst::MatchedFromFloor) { return FGloamItem(); }
	FRandomStream Rng = GloamVowsLocal::GiftDice(Hero, TEXT("VowItem"), Gift);
	return GloamRules::RollItem(Rng, Gift.Floor, EGloamRarity::Matched, EGloamSlot::None, Hero.HeroClass);
}

FText GloamVows::WhyNoGift(const FGloamHeroSave& Hero, bool bItem)
{
	if (Hero.Vows.Gifts.Num() == 0) { return LOCTEXT("NoGift", "Nothing waits for you here."); }
	if (bItem && !ItemOf(Hero, Hero.Vows.Gifts[0]).IsValid()) { return FText::Format(LOCTEXT("NoSetsYet", "Matched things are found from floor {0} on."), GloamConst::MatchedFromFloor); }
	if (bItem && GloamVowsLocal::FreeCell(Hero) == INDEX_NONE) { return LOCTEXT("PackFull", "The satchel is full. Make room first."); }
	if (!bItem && Hero.Lenses.Num() >= GloamErrands::TrayRoom(Hero)) { return LOCTEXT("TrayFull", "The lens tray is full. Join some, or salvage some."); }
	return FText();
}

bool GloamVows::TakeGift(FGloamHeroSave& Hero, bool bItem)
{
	if (!WhyNoGift(Hero, bItem).IsEmpty()) { return false; }
	const FGloamVowGift Gift = Hero.Vows.Gifts[0];
	Hero.Vows.Gifts.RemoveAt(0);
	if (!bItem) { Hero.Lenses.Add(LensOf(Hero, Gift)); return true; }
	const FGloamItem Item = ItemOf(Hero, Gift);
	Hero.Pack[GloamVowsLocal::FreeCell(Hero)] = Item;
	GloamCraft::NoteSet(Hero, Item);                        // it does not come through UGloamHero::AddItem
	return true;
}

int32 GloamVows::KeptInAll(const FGloamHeroSave& Hero)
{
	int32 Out = 0;
	for (const TPair<FName, int32>& Pair : Hero.Vows.Kept) { Out += Pair.Value; }
	return Out;
}

bool GloamVows::MayPayHabit(const FGloamHeroSave& Hero) { return Hero.Vows.Knots >= KnotsForHabit; }

bool GloamVows::PayHabit(FGloamHeroSave& Hero, int32 Level)
{
	if (!MayPayHabit(Hero) || !GloamLife::ChangeHabit(Hero, Level, true)) { return false; }
	Hero.Vows.Knots -= KnotsForHabit;
	return true;
}

// ---------------------------------------------------------------- Words

FText GloamVows::Progress(const FGloamHeroSave& Hero, const FGloamVowOath& Sworn)
{
	if (!Counts(Hero, Hero.CurrentFloor)) { return LOCTEXT("TooHigh", "floors so far above your deepest do not count"); }
	const int32 Yet = FloorsLeft(Sworn);
	return Yet > 0 ? FText::Format(LOCTEXT("FloorsYet", "{0} {0}|plural(one=floor,other=floors) more, then until a boss falls"), Yet) : LOCTEXT("UntilBoss", "until the next boss falls");
}

FText GloamVows::CordLine(const FGloamHeroSave& Hero)
{
	const int32 Knots = Hero.Vows.Knots;
	if (Knots <= 0) { return FText(); }
	return Knots >= KnotsForHabit ? FText::Format(LOCTEXT("CordFull", "{0} knots: one habit may change for nothing"), Knots)
		: FText::Format(LOCTEXT("Cord", "{0} of {1} knots for another habit"), Knots, KnotsForHabit);
}

FText GloamVows::HeardLine(const FGloamHeroSave& Hero, const FGloamVowOath& Sworn)
{
	const FText Names = NamesOf(Sworn.Heard);
	return Names.IsEmpty() ? LOCTEXT("OrlaHeard", "Only Orla heard it.") : FText::Format(LOCTEXT("TheyHeard", "Orla heard it, and so did {0}."), Names);
}

void GloamVows::Introduce()
{
	GloamHome::Provide(TEXT("Vow"));
	GloamLife::AlsoAsk(+[](const FGloamHeroSave& Hero, TArray<GloamLife::FMatter>& Out)
	{
		if (Hero.Vows.Gifts.Num() == 0) { return; }
		GloamLife::FMatter One;
		One.Line = LOCTEXT("MatterGift", "You kept your word. The thanks wait");
		One.Where = LOCTEXT("AtBell", "at the bell");
		Out.Add(One);
	});
}

// ---------------------------------------------------------------- Repair

void FGloamVowsSave::Repair()
{
	// A vow that nobody knows any more cannot be kept: it is let go, without blame.
	TArray<FGloamVowOath> Good;
	for (FGloamVowOath& Each : Sworn)
	{
		if (!GloamVows::Vow(Each.Vow) || Good.Num() >= MostSworn || Good.ContainsByPredicate([&Each](const FGloamVowOath& One) { return One.Vow == Each.Vow; })) { continue; }
		Each.Walked = FMath::Clamp(Each.Walked, 0, GloamVowsLocal::TopCount);
		while (Each.Voice.Num() > GloamVowsLocal::VoicesOfOne) { Each.Voice.RemoveAt(Each.Voice.Num() - 1); }
		Good.Add(Each);
	}
	Sworn = Good;
	Deal = FMath::Clamp(Deal, 0, GloamVowsLocal::TopCount);
	Taken = FMath::Clamp(Taken, 0, MostSworn);
	Broken = FMath::Clamp(Broken, 0, GloamVowsLocal::TopCount);
	Knots = FMath::Clamp(Knots, 0, GloamVowsLocal::TopCount);
	Cards.RemoveAll([](const FName& One) { return GloamVows::Vow(One) == nullptr; });
	while (Cards.Num() > GloamVows::CardCount) { Cards.RemoveAt(Cards.Num() - 1); }
	while (Lately.Num() > MostLately) { Lately.RemoveAt(0); }
	for (TPair<FName, int32>& Pair : Kept) { Pair.Value = FMath::Clamp(Pair.Value, 0, GloamVowsLocal::TopCount); }
	for (TPair<FName, int32>& Pair : Here) { Pair.Value = FMath::Clamp(Pair.Value, 0, GloamVowsLocal::TopCount); }
	while (Gifts.Num() > MostGifts) { Gifts.RemoveAt(0); }
	for (FGloamVowGift& Each : Gifts) { Each.Floor = FMath::Clamp(Each.Floor, 1, 100000); }
	if (!FMath::IsFinite(Seconds) || Seconds < 0.f) { Seconds = 0.f; }
	Seconds = FMath::Min(Seconds, GloamVowsLocal::LongestStay);
}

#undef LOCTEXT_NAMESPACE
