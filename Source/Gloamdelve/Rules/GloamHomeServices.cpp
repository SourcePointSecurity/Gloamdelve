// What the people of the house do for a hero. See GloamHome.h. Nothing here lasts: a service is information, a choice, or help that
// ends with the descent. The figures of every service are also in the words of Tables/home_people.txt; check_home.py compares them.
#include "GloamHome.h"

#include "GloamRules.h"
#include "Math/RandomStream.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamParts.h"

#define LOCTEXT_NAMESPACE "GloamHomeServices"

namespace GloamHomeLocal
{
	constexpr int32 PapersEvery = 3;
	constexpr int32 LoanFloors = 2;                     // floors of filings that Sark lends
	constexpr float LoanCosts = 1.2f;
	constexpr int32 DearTimes = 3;
	constexpr int32 RefundParts = 5;
	constexpr int32 NetParts = 3;
	constexpr int32 TopFilings = 2000000000;

	// First services whose other half is made by another part of round six or seven. Until that part says Provide they are not offered.
	const FName Waiting[] = { TEXT("MoreCards"), TEXT("ShortJobs"), TEXT("Scar"), TEXT("Debts"), TEXT("FalsePapers") };
	bool There[UE_ARRAY_COUNT(Waiting)] = {};

	// These come again with each visit and not with each descent.
	bool IsOfVisit(FName Service) { return Service == FName(TEXT("SecondStock")); }
	int32 ClockOf(const FGloamHeroSave& Hero, FName Service) { return IsOfVisit(Service) ? Hero.MooringVisits : Hero.Home.Descent; }

	void Earn(FGloamHeroSave& Hero, int32 Filings)
	{
		Hero.Filings = static_cast<int32>(FMath::Clamp(static_cast<int64>(Hero.Filings) + Filings, static_cast<int64>(0), static_cast<int64>(TopFilings)));
	}

	// A region the hero has been to, chosen by dice.
	EGloamPart KnownPart(const FGloamHeroSave& Hero, FRandomStream& Rng)
	{
		const int32 Floor = 1 + Rng.RandHelper(FMath::Clamp(Hero.DeepestFloor, 1, 100));
		return GloamParts::OfRegion(GloamChart::BiomeAt(Hero, Floor));
	}

	bool MayGoToMirelle(const FGloamHeroSave& Hero, const FGloamItem& Item)
	{
		return Item.IsValid() && !Item.bLocked && !GloamErrands::IsSigned(Hero, Item) && GloamRules::FindBase(Item.Base);
	}
}

// ---------------------------------------------------------------- Open or not

void GloamHome::Provide(FName Service)
{
	using namespace GloamHomeLocal;
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Waiting)); ++Index) { There[Index] |= Waiting[Index] == Service; }
}

bool GloamHome::IsProvided(FName Service)
{
	using namespace GloamHomeLocal;
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Waiting)); ++Index) { if (Waiting[Index] == Service) { return There[Index]; } }
	return true;
}

bool GloamHome::IsOpen(const FGloamHeroSave& Hero, FName Service)
{
	int32 Which = 0;
	const FPerson* Row = Giver(Service, &Which);
	if (!Row || !Lives(Hero, Row->Id) || !IsProvided(Service)) { return false; }
	const int32 Step = StateOf(Hero, Row->Id)->Step;
	return Step >= (Which == 0 || !IsProvided(Row->Service[0]) ? ServesFrom : SecondFrom);
}

bool GloamHome::IsReady(const FGloamHeroSave& Hero, FName Service)
{
	if (!IsOpen(Hero, Service)) { return false; }
	int32 Which = 0;
	const FGloamHomePerson* State = StateOf(Hero, Giver(Service, &Which)->Id);
	return (Which == 0 ? State->UsedOne : State->UsedTwo) != GloamHomeLocal::ClockOf(Hero, Service);
}

bool GloamHome::Use(FGloamHeroSave& Hero, FName Service)
{
	if (!IsReady(Hero, Service)) { return false; }
	int32 Which = 0;
	FGloamHomePerson* State = StateOf(Hero, Giver(Service, &Which)->Id);
	(Which == 0 ? State->UsedOne : State->UsedTwo) = GloamHomeLocal::ClockOf(Hero, Service);
	return true;
}

bool GloamHome::IsFirstFloor(int32 Floor) { return Floor >= 1 && (Floor - 1) % GloamConst::BossEvery == 0; }

// ---------------------------------------------------------------- Questions of others

int32 GloamHome::MoreBrews(const FGloamHeroSave& Hero) { return IsOpen(Hero, TEXT("MoreBrew")) ? 1 : 0; }
int32 GloamHome::MoreCards(const FGloamHeroSave& Hero) { return IsOpen(Hero, TEXT("MoreCards")) ? 1 : 0; }
int32 GloamHome::FloorsLess(const FGloamHeroSave& Hero) { return IsOpen(Hero, TEXT("ShortJobs")) ? 1 : 0; }
int32 GloamHome::GoalOf(const FGloamHeroSave& Hero, int32 Need) { return Need > 1 && IsOpen(Hero, TEXT("ShortGoals")) ? FMath::Max(1, FMath::FloorToInt32(Need * 0.75f)) : Need; }
int32 GloamHome::MoreScars(const FGloamHeroSave& Hero) { return IsReady(Hero, TEXT("Scar")) ? 1 : 0; }
int32 GloamHome::MoreDebts(const FGloamHeroSave& Hero) { return IsOpen(Hero, TEXT("Debts")) ? 1 : 0; }
int32 GloamHome::MoreHands(const FGloamHeroSave& Hero) { return IsOpen(Hero, TEXT("TwoHands")) ? 1 : 0; }
int32 GloamHome::MoreVows(const FGloamHeroSave& Hero) { return IsOpen(Hero, TEXT("Vow")) ? 1 : 0; }
float GloamHome::ArmorRaiseShare(const FGloamHeroSave& Hero) { return IsOpen(Hero, TEXT("ArmorRaise")) ? 0.75f : 1.f; }
int32 GloamHome::MoreSecrets(const FGloamHeroSave& Hero) { return IsOpen(Hero, TEXT("MoreSecret")) ? 1 : 0; }
int32 GloamHome::BarrelsAtBoss(const FGloamHeroSave& Hero) { return IsOpen(Hero, TEXT("Barrels")) ? 3 : 0; }
float GloamHome::BossWeak(const FGloamHeroSave& Hero) { return IsOpen(Hero, TEXT("BossBell")) ? 0.15f : 0.f; }

bool GloamHome::PapersHold(const FGloamHeroSave& Hero)
{
	using namespace GloamHomeLocal;
	// Which of three it is belongs to the hero, and it is one of every three, not one of three on average.
	const uint32 Third = static_cast<uint32>(Dice(Hero, TEXT("FalsePapers"), Hero.Home.Descent / PapersEvery)) % PapersEvery;
	return IsOpen(Hero, TEXT("FalsePapers")) && static_cast<uint32>(Hero.Home.Descent % PapersEvery) == Third;
}

int32 GloamHome::OpenFloor(const FGloamHeroSave& Hero)
{
	return IsOpen(Hero, TEXT("WholeMap")) ? 1 + static_cast<int32>(static_cast<uint32>(Dice(Hero, TEXT("WholeMap"), Hero.Home.Descent)) % static_cast<uint32>(GloamConst::BossEvery - 1)) : 0;
}

float GloamHome::RoomLight(const FGloamHeroSave& Hero, float Share)
{
	return Share < 1.f && IsOpen(Hero, TEXT("Light")) ? Share + (1.f - Share) * 0.5f : Share;
}

float GloamHome::LossOfFall(FGloamHeroSave& Hero, float Share) { return Share > 0.f && Use(Hero, TEXT("FirstFall")) ? 0.f : Share; }

// ---------------------------------------------------------------- Dov and the roads

EGloamRoad GloamHome::RoadInstead(const FGloamHeroSave& Hero, EGloamRoad Offered)
{
	if (!GloamChart::IsOpen(Hero) || !Hero.Chart.Offers.Contains(Offered)) { return EGloamRoad::None; }
	// Still Water is a promise of the first stretches: nobody rows that one away.
	if (Offered == EGloamRoad::Still && Hero.Chart.Stretch <= GloamChart::StillUntil) { return EGloamRoad::None; }
	TArray<EGloamRoad> Others;
	for (int32 Index = 1; Index < GloamCount<EGloamRoad>(); ++Index)
	{
		const EGloamRoad Road = static_cast<EGloamRoad>(Index);
		if (Hero.Chart.Offers.Contains(Road) || (Road == EGloamRoad::Drowned && Hero.Chart.Stretch < GloamChart::DrownedFrom)) { continue; }
		Others.Add(Road);
	}
	if (Others.Num() == 0) { return EGloamRoad::None; }
	return Others[static_cast<int32>(static_cast<uint32>(Dice(Hero, TEXT("SwapRoad"), Hero.Chart.Stretch, GloamIndex(Offered))) % static_cast<uint32>(Others.Num()))];
}

bool GloamHome::CanSwapRoad(const FGloamHeroSave& Hero)
{
	return IsReady(Hero, TEXT("SwapRoad")) && Hero.Chart.Offers.ContainsByPredicate([&Hero](const EGloamRoad Road) { return RoadInstead(Hero, Road) != EGloamRoad::None; });
}

bool GloamHome::SwapRoad(FGloamHeroSave& Hero, EGloamRoad Offered)
{
	const EGloamRoad New = RoadInstead(Hero, Offered);
	if (New == EGloamRoad::None || !Use(Hero, TEXT("SwapRoad"))) { return false; }
	for (EGloamRoad& Road : Hero.Chart.Offers) { if (Road == Offered) { Road = New; } }
	return true;
}

bool GloamHome::KeepReward(FGloamHeroSave& Hero)
{
	if (!Hero.Chart.bCrossed || !Use(Hero, TEXT("EasyCrossing"))) { return false; }
	Hero.Chart.bCrossed = false;
	return true;
}

// ---------------------------------------------------------------- Grist

int32 GloamHome::TradePrice(const FGloamHeroSave& Hero) { return !IsOpen(Hero, TEXT("Trade")) ? 0 : IsOpen(Hero, TEXT("Wreck")) ? 2 : 3; }

bool GloamHome::Trade(FGloamHeroSave& Hero, EGloamPart From, EGloamPart To)
{
	using namespace GloamParts;
	const int32 Price = TradePrice(Hero);
	// Tokens of bosses are earned, not traded. What the hero has never been near cannot be asked for: a region has to be known.
	if (Price <= 0 || From == To || GroupOf(From) == EGroup::None || GroupOf(From) == EGroup::Boss || GroupOf(To) == EGroup::None || GroupOf(To) == EGroup::Boss) { return false; }
	if (Have(Hero, To) >= Most) { return false; }
	TMap<EGloamPart, int32> Bill;
	Bill.Add(From, Price);
	if (!Pay(Hero, Bill)) { return false; }
	Add(Hero, To, 1);
	return true;
}

// ---------------------------------------------------------------- Tam

const TArray<GloamHome::FDish>& GloamHome::Dishes()
{
	static const TArray<FDish> Rows =
	{
		{ TEXT("Skate"),   LOCTEXT("DishSkate", "Quick skate"),        LOCTEXT("DishSkateDoes", "+5% movement speed until the boss has fallen"),      EGloamStat::MoveSpeed,     0.05f },
		{ TEXT("Mussels"), LOCTEXT("DishMussels", "Lamp mussels"),     LOCTEXT("DishMusselsDoes", "+15% to what fills your gauge until the boss has fallen"), EGloamStat::ManaRegen, 0.15f },
		{ TEXT("Eel"),     LOCTEXT("DishEel", "Eel in a hurry"),       LOCTEXT("DishEelDoes", "+12% faster dodge until the boss has fallen"),         EGloamStat::DodgeRecharge, 0.12f },
		{ TEXT("Roe"),     LOCTEXT("DishRoe", "Roe of the lucky fish"), LOCTEXT("DishRoeDoes", "+10% luck until the boss has fallen"),                EGloamStat::Luck,          0.10f },
	};
	return Rows;
}

bool GloamHome::Cook(FGloamHeroSave& Hero, FName Dish)
{
	if (!Dishes().ContainsByPredicate([Dish](const FDish& Row) { return Row.Id == Dish; }) || !Use(Hero, TEXT("Dish"))) { return false; }
	Hero.Home.Dish = Dish;
	return true;
}

FGloamAffix GloamHome::DishLine(const FGloamHeroSave& Hero)
{
	FGloamAffix Out;
	if (const FDish* Row = Dishes().FindByPredicate([&Hero](const FDish& One) { return One.Id == Hero.Home.Dish; })) { Out.Stat = Row->Stat; Out.Value = Row->Value; }
	return Out;
}

// ---------------------------------------------------------------- Sark, Bettany, Una

int32 GloamHome::LoanOf(const FGloamHeroSave& Hero) { return Hero.Home.Owing == 0 && IsReady(Hero, TEXT("Loan")) ? FloorPay(Hero) * GloamHomeLocal::LoanFloors : 0; }

bool GloamHome::Borrow(FGloamHeroSave& Hero)
{
	const int32 Loan = LoanOf(Hero);
	if (Loan <= 0 || !Use(Hero, TEXT("Loan"))) { return false; }
	GloamHomeLocal::Earn(Hero, Loan);
	Hero.Home.Owing = FMath::CeilToInt32(Loan * GloamHomeLocal::LoanCosts);
	return true;
}

bool GloamHome::StrikeContract(FGloamHeroSave& Hero, int32 Index)
{
	if (!Hero.Contracts.IsValidIndex(Index) || Hero.Contracts[Index].IsDone() || !IsReady(Hero, TEXT("FreeStrike"))) { return false; }
	FRandomStream Rng(Dice(Hero, TEXT("FreeStrike"), Hero.Home.Descent, Index));
	const FGloamContractState New = GloamRules::RollContract(Rng, Hero);
	if (New.Kind == EGloamContract::None || !Use(Hero, TEXT("FreeStrike"))) { return false; }
	Hero.Contracts[Index] = New;
	return true;
}

// What UGloamHero::Raise does, without the bill.
bool GloamHome::RaiseFree(FGloamHeroSave& Hero, int32 PackIndex)
{
	if (!Hero.Pack.IsValidIndex(PackIndex)) { return false; }
	FGloamItem& Item = Hero.Pack[PackIndex];
	const int32 Target = FMath::Clamp(Hero.DeepestFloor, 1, 900);
	if (!Item.IsValid() || GloamRules::RaiseCost(Item, Target) <= 0 || !Use(Hero, TEXT("FreeRaise"))) { return false; }
	for (FGloamAffix& Line : Item.Affixes)
	{
		const float Part = GloamRulesInner::AffixPart(Line.Stat, Item.ItemLevel, Line.Value);
		Line.Value = GloamRulesInner::AffixAt(Line.Stat, Target, Part);
	}
	Item.ItemLevel = Target;
	return true;
}

EGloamPart GloamHome::FormPart(const FGloamHeroSave& Hero)
{
	return IsReady(Hero, TEXT("Refund")) ? GloamParts::OfRegion(GloamChart::BiomeAt(Hero, FMath::Max(1, Hero.CurrentFloor))) : EGloamPart::None;
}

bool GloamHome::BeginBout(FGloamHeroSave& Hero, bool bHard)
{
	// The bout is spent when it begins: who leaves the ring half way has had it.
	return (!bHard || IsOpen(Hero, TEXT("HardBout"))) && Use(Hero, TEXT("Bout"));
}

int32 GloamHome::WinBout(FGloamHeroSave& Hero, bool bHard, bool& bOutLens)
{
	int32 Purse = FMath::Max(1, FloorPay(Hero) / 2);
	bOutLens = bHard && Hero.Lenses.Num() < GloamErrands::TrayRoom(Hero);
	if (bOutLens)
	{
		FRandomStream Rng(Dice(Hero, TEXT("Bout"), Hero.Home.Descent));
		Hero.Lenses.Add(GloamRules::RollLens(Rng, FMath::Max(1, Hero.DeepestFloor), 0.f));
	}
	else if (bHard) { Purse *= 2; }                     // the tray is full
	GloamHomeLocal::Earn(Hero, Purse);
	return Purse;
}

int32 GloamHome::FillForm(FGloamHeroSave& Hero)
{
	const EGloamPart Part = FormPart(Hero);
	if (Part == EGloamPart::None || !Use(Hero, TEXT("Refund"))) { return 0; }
	GloamParts::Add(Hero, Part, GloamHomeLocal::RefundParts);
	return GloamHomeLocal::RefundParts;
}

// ---------------------------------------------------------------- Mirelle

int32 GloamHome::DearPrice(const FGloamHeroSave& Hero, int32 PackIndex)
{
	if (!Hero.Pack.IsValidIndex(PackIndex) || !IsReady(Hero, TEXT("TrueValue")) || !GloamHomeLocal::MayGoToMirelle(Hero, Hero.Pack[PackIndex])) { return 0; }
	if (LinesItem(Hero) == PackIndex) { return 0; }
	return GloamErrands::SalvageWorth(Hero, Hero.Pack[PackIndex]) * GloamHomeLocal::DearTimes;
}

bool GloamHome::SellDear(FGloamHeroSave& Hero, int32 PackIndex)
{
	const int32 Price = DearPrice(Hero, PackIndex);
	if (Price <= 0 || !Use(Hero, TEXT("TrueValue"))) { return false; }
	GloamCraft::GiveBack(Hero, Hero.Pack[PackIndex]);
	Hero.Pack[PackIndex].Clear();
	GloamHomeLocal::Earn(Hero, Price);
	return true;
}

int32 GloamHome::LinesItem(const FGloamHeroSave& Hero)
{
	if (!Hero.Home.LinesFor.IsValid()) { return INDEX_NONE; }
	return Hero.Pack.IndexOfByPredicate([&Hero](const FGloamItem& One) { return One.IsValid() && One.Id == Hero.Home.LinesFor && One.Affixes.IsValidIndex(Hero.Home.LinesAt); });
}

int32 GloamHome::LinesPrice(const FGloamHeroSave& Hero, int32 PackIndex, int32 LineIndex)
{
	if (!Hero.Pack.IsValidIndex(PackIndex) || !IsOpen(Hero, TEXT("TwoLines")) || LinesItem(Hero) != INDEX_NONE) { return 0; }
	const FGloamItem& Item = Hero.Pack[PackIndex];
	return Item.IsValid() && Item.Affixes.IsValidIndex(LineIndex) ? GloamChart::Priced(Hero, GloamErrands::RerollCost(Hero, Item)) : 0;
}

bool GloamHome::LayLines(FGloamHeroSave& Hero, int32 PackIndex, int32 LineIndex)
{
	const int32 Price = LinesPrice(Hero, PackIndex, LineIndex);
	if (Price <= 0 || Hero.Filings < Price) { return false; }
	FGloamItem& Item = Hero.Pack[PackIndex];
	Hero.Filings -= Price;
	++Item.Rerolls;                                     // as with Bram: the next one is dearer, whatever is chosen now
	Hero.Home.LinesFor = Item.Id;
	Hero.Home.LinesAt = LineIndex;
	return true;
}

FGloamAffix GloamHome::LineOffer(const FGloamHeroSave& Hero, int32 Which)
{
	const int32 Cell = LinesItem(Hero);
	if (Cell == INDEX_NONE) { return FGloamAffix(); }
	const FGloamItem& Item = Hero.Pack[Cell];
	const int32 Line = Hero.Home.LinesAt;
	if (Which <= 0) { return Item.Affixes[Line]; }
	// The dice are the thing itself and how often it was changed, so looking away and back shows the same two.
	FGloamAffix Out;
	FGloamAffix First;
	for (int32 Try = 0, Found = 0; Try < 12; ++Try)
	{
		FGloamItem Copy = Item;
		FRandomStream Rng(static_cast<int32>(HashCombine(HashCombine(GetTypeHash(Item.Id), GetTypeHash(Item.Rerolls * 16 + Line)), GetTypeHash(Dice(Hero, TEXT("TwoLines"), Try)))));
		if (!GloamRulesInner::RerollOne(Rng, Copy, Line, Hero.HeroClass)) { return Item.Affixes[Line]; }
		Out = Copy.Affixes[Line];
		if (Found == 1 && Out.Stat == First.Stat) { continue; }     // two of a kind are no choice
		if (++Found == Which) { return Out; }
		First = Out;
	}
	return Out;                                         // a thing with one kind of line only: the last throw
}

bool GloamHome::ChooseLine(FGloamHeroSave& Hero, int32 Which)
{
	const int32 Cell = LinesItem(Hero);
	if (Cell == INDEX_NONE || Which < 0 || Which > 2) { return false; }
	if (Which > 0)
	{
		const FGloamAffix New = LineOffer(Hero, Which);
		Hero.Pack[Cell].Affixes[Hero.Home.LinesAt] = New;
		GloamRulesInner::NameItem(Hero.Pack[Cell]);
	}
	Hero.Home.LinesFor.Invalidate();
	Hero.Home.LinesAt = INDEX_NONE;
	return true;
}

// ---------------------------------------------------------------- Coming home

namespace GloamHomeLocal
{
	// What the Passenger may have done. Each says whether there was anything to do; none can hurt. Nobody is told, not even by the log.
	bool PassengerDoes(FGloamHeroSave& Hero, int32 What, FRandomStream& Rng)
	{
		switch (What)
		{
		case 0:
			Earn(Hero, GloamHome::FloorPay(Hero) / 2);
			return true;
		case 1:
			if (const EGloamPart Part = KnownPart(Hero, Rng); Part != EGloamPart::None) { GloamParts::Add(Hero, Part, 4); return true; }
			return false;
		case 2:
		{
			TArray<int32> Dull;
			for (int32 Index = 0; Index < Hero.Lenses.Num(); ++Index) { if (Hero.Lenses[Index].IsValid() && Hero.Lenses[Index].Quality < 3) { Dull.Add(Index); } }
			if (Dull.Num() == 0) { return false; }
			++Hero.Lenses[Dull[Rng.RandHelper(Dull.Num())]].Quality;
			return true;
		}
		case 3:
			for (FGloamContractState& One : Hero.Contracts)
			{
				if (One.Kind != EGloamContract::None && One.Need > 3 && One.Have < One.Need - 1) { ++One.Have; return true; }
			}
			return false;
		case 4:
		{
			TArray<FName> Others = GloamHome::Those(Hero, GloamHome::LivesHere);
			Others.Remove(TEXT("Passenger"));
			if (Others.Num() == 0) { return false; }
			GloamHome::Vote(Hero, Others[Rng.RandHelper(Others.Num())], 1);
			return true;
		}
		case 5:
			if (Hero.Home.MoreTonics > 0) { return false; }
			Hero.Home.MoreTonics = 1;
			return true;
		case 6:
		{
			const float Next = GloamRules::XpToNext(Hero.Level);
			if (Hero.Xp >= Next * 0.9f) { return false; }           // never a new level: that has a place where it is told
			Hero.Xp += Next * 0.05f;
			return true;
		}
		default:
			if (Hero.Home.Owing <= 0) { return false; }
			Hero.Home.Owing -= FMath::CeilToInt32(Hero.Home.Owing * 0.25f);
			return true;
		}
	}
	constexpr int32 PassengerWays = 8;
}

EGloamPart GloamHome::PartAside(const FGloamHeroSave& Hero, FName Id)
{
	FRandomStream Rng(Dice(Hero, Id, Hero.Home.Descent, 77));
	return GloamHomeLocal::KnownPart(Hero, Rng);
}

TArray<FName> GloamHome::CameHome(FGloamHeroSave& Hero)
{
	using namespace GloamHomeLocal;
	TArray<FName> Loud;
	if (Hero.Home.Visit >= Hero.MooringVisits) { return Loud; }
	Hero.Home.Visit = Hero.MooringVisits;
	if (IsOpen(Hero, TEXT("Net")))
	{
		FRandomStream Rng(Dice(Hero, TEXT("Net"), Hero.MooringVisits));
		if (const EGloamPart Part = KnownPart(Hero, Rng); Part != EGloamPart::None)
		{
			GloamParts::Add(Hero, Part, NetParts);
			Loud.Add(TEXT("Net"));
		}
	}
	const int32 Changes = !IsOpen(Hero, TEXT("Change")) ? 0 : IsOpen(Hero, TEXT("Changes")) ? 2 : 1;
	FRandomStream Rng(Dice(Hero, TEXT("Change"), Hero.MooringVisits));
	int32 From = Rng.RandHelper(PassengerWays);
	for (int32 Done = 0, Try = 0; Done < Changes && Try < PassengerWays; ++Try, From = (From + 3) % PassengerWays) { Done += PassengerDoes(Hero, From, Rng) ? 1 : 0; }
	return Loud;
}

TArray<GloamHome::FGift> GloamHome::GiftsNow(const FGloamHeroSave& Hero)
{
	TArray<FGift> Out;
	if (Hero.MooringVisits <= Hero.Home.GiftTaken || !IsOpen(Hero, TEXT("Gift"))) { return Out; }
	FRandomStream Rng(Dice(Hero, TEXT("Gift"), Hero.MooringVisits));
	const int32 Count = IsOpen(Hero, TEXT("TwoGifts")) ? 2 : 1;
	int32 Kind = Rng.RandHelper(4);
	for (int32 Index = 0; Index < Count; ++Index, Kind = (Kind + 1 + Rng.RandHelper(2)) % 4)
	{
		FGift& One = Out.AddDefaulted_GetRef();
		switch (Kind)
		{
		case 0: One = { TEXT("Bottle"), LOCTEXT("GiftBottle", "A small tonic, corked with a thumbprint"), 1, EGloamPart::None }; break;
		case 1: One = { TEXT("Purse"), LOCTEXT("GiftPurse", "Filings, counted three times"), GloamHome::FloorPay(Hero) / 3, EGloamPart::None }; break;
		case 2:
			One = { TEXT("Pocket"), FText::GetEmpty(), 4, GloamHomeLocal::KnownPart(Hero, Rng) };
			One.Name = FText::Format(LOCTEXT("GiftPocket", "Four of {0}, warm from a pocket"), GloamParts::Name(One.Part));
			break;
		default: One = { TEXT("Glass"), LOCTEXT("GiftGlass", "A lens that somebody had lost"), 1, EGloamPart::None }; break;
		}
	}
	return Out;
}

bool GloamHome::TakeGift(FGloamHeroSave& Hero, int32 Index)
{
	const TArray<FGift> Gifts = GiftsNow(Hero);
	if (!Gifts.IsValidIndex(Index)) { return false; }
	const FGift& Gift = Gifts[Index];
	if (Gift.Id == FName(TEXT("Bottle"))) { Hero.Home.MoreTonics = FMath::Min(Hero.Home.MoreTonics + Gift.Count, 5); }
	else if (Gift.Id == FName(TEXT("Purse"))) { GloamHomeLocal::Earn(Hero, Gift.Count); }
	else if (Gift.Id == FName(TEXT("Pocket"))) { GloamParts::Add(Hero, Gift.Part, Gift.Count); }
	else
	{
		if (Hero.Lenses.Num() >= GloamErrands::TrayRoom(Hero)) { return false; }
		FRandomStream Rng(Dice(Hero, TEXT("GiftGlass"), Hero.MooringVisits));
		Hero.Lenses.Add(GloamRules::RollLens(Rng, FMath::Max(1, Hero.DeepestFloor), 0.f));
	}
	Hero.Home.GiftTaken = Hero.MooringVisits;
	return true;
}

int32 GloamHome::TakeTonics(FGloamHeroSave& Hero)
{
	const int32 Count = Hero.Home.MoreTonics;
	Hero.Home.MoreTonics = 0;
	return Count;
}

#undef LOCTEXT_NAMESPACE
