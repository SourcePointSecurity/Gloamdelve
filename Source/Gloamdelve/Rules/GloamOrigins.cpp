// Where a hero comes from: twelve origins, of which three are dealt, and the memories of the one who does not know.
#include "Rules/GloamLife.h"
#include "Rules/GloamLifeInner.h"
#include "Rules/GloamBirthright.h"

#define LOCTEXT_NAMESPACE "GloamOrigins"

namespace GloamOriginsLocal
{
	using EWhat = EGloamLifeWhat;
	using EWhen = EGloamLifeWhen;
	using ENeed = EGloamLifeNeed;

	struct FMore
	{
		const TCHAR* First = nullptr;           // trades
		const TCHAR* Second = nullptr;
		const TCHAR* Echo = nullptr;
		const TCHAR* Power = nullptr;
	};
	struct FOrigin
	{
		FGloamLifeRow Row;
		FMore More;
	};

	const FName Nobody(TEXT("Nobody"));

	FOrigin Make(const TCHAR* Id, const FText& Name, const FText& Gift, const FText& Price, EGloamLifeGift Special, ENeed Needs, ENeed PriceNeeds, const FMore& More, const TArray<FGloamLifeEffect>& Effects = {})
	{
		FOrigin Out;
		Out.Row.Id = FName(Id);
		Out.Row.Name = Name;
		Out.Row.Gift = Gift;
		Out.Row.Price = Price;
		Out.Row.Special = Special;
		Out.Row.Needs = Needs;
		Out.Row.PriceNeeds = PriceNeeds;
		Out.Row.Effects = Effects;
		Out.More = More;
		return Out;
	}

	const TCHAR* const Way = TEXT("Wayfinding");
	const TCHAR* const Field = TEXT("Fieldcraft");
	const TCHAR* const Salvage = TEXT("Salvaging");
	const TCHAR* const Locks = TEXT("Locks");
	const TCHAR* const Bargain = TEXT("Bargaining");
	const TCHAR* const Listen = TEXT("Listening");

	const TArray<FOrigin>& Table()
	{
		static const TArray<FOrigin> Rows =
		{
			Make(TEXT("RaftChild"), LOCTEXT("RaftChild", "Raft child"), LOCTEXT("RaftChildGift", "One bed more stands ready at the harbor"),
				LOCTEXT("RaftChildPrice", "An old friend will come and collect a promise"), EGloamLifeGift::OneMoreBed, ENeed::Beds, ENeed::Echoes,
				{ Way, Field, TEXT("OldPromise"), nullptr }),
			Make(TEXT("Clerk"), LOCTEXT("Clerk", "Runaway clerk"), LOCTEXT("ClerkGift", "You kept one key: a vault opens to you once in each descent"),
				LOCTEXT("ClerkPrice", "The Brass Office has not forgotten your desk"), EGloamLifeGift::OneDoor, ENeed::None, ENeed::Powers,
				{ Locks, Bargain, TEXT("EmptyDesk"), TEXT("BrassOffice") }),
			Make(TEXT("ChoirOrphan"), LOCTEXT("ChoirOrphan", "Choir orphan"), LOCTEXT("ChoirOrphanGift", "Whoever sings waits one second longer before the song reaches you"),
				LOCTEXT("ChoirOrphanPrice", "The Free Hands do not trust your voice"), EGloamLifeGift::SingersWait, ENeed::None, ENeed::Powers,
				{ Listen, Field, TEXT("OldHymn"), TEXT("FreeHands") }),
			Make(TEXT("TwiceDrowned"), LOCTEXT("TwiceDrowned", "Twice drowned"), LOCTEXT("TwiceDrownedGift", "Once in each descent a deadly blow leaves you one point of health"),
				LOCTEXT("TwiceDrownedPrice", "Tonics heal you a quarter less"), EGloamLifeGift::LastBreath, ENeed::None, ENeed::None,
				{ Listen, Way, TEXT("ThirdTime"), nullptr }, { { EWhat::Tonic, -0.25f } }),
			Make(TEXT("Smuggler"), LOCTEXT("Smuggler", "Smuggler's hand"), LOCTEXT("SmugglerGift", "On one floor more of each descent a trader waits"),
				LOCTEXT("SmugglerPrice", "Somebody wants the last cargo back"), EGloamLifeGift::MoreTraders, ENeed::None, ENeed::Echoes,
				{ Salvage, Bargain, TEXT("LastCargo"), nullptr }),
			Make(TEXT("BeastFriend"), LOCTEXT("BeastFriend", "Beast friend"), LOCTEXT("BeastFriendGift", "A young animal walks with you from the first day"),
				LOCTEXT("BeastFriendPrice", "You take no filings from animals"), EGloamLifeGift::YoungAnimal, ENeed::Beasts, ENeed::Beasts,
				{ Field, Listen, TEXT("OpenCage"), nullptr }),
			Make(TEXT("Apprentice"), LOCTEXT("Apprentice", "Failed apprentice"), LOCTEXT("ApprenticeGift", "You can work the forge at every bench of the deep, not only at home"),
				LOCTEXT("ApprenticePrice", "The first thing you forge is cursed"), EGloamLifeGift::EarlyForge, ENeed::Forge, ENeed::Forge,
				{ Salvage, Locks, TEXT("OldMaster"), nullptr }),
			Make(TEXT("LampKeeper"), LOCTEXT("LampKeeper", "Lamp keeper"), LOCTEXT("LampKeeperGift", "Hidden rooms glow on your map from two rooms away"),
				LOCTEXT("LampKeeperPrice", "On dark floors foes notice you from a third further away"), EGloamLifeGift::SecretsNear, ENeed::None, ENeed::None,
				{ Way, Listen, TEXT("DarkTower"), nullptr }, { { EWhat::Wake, 0.33f, EWhen::DarkFloor } }),
			Make(TEXT("Duelist"), LOCTEXT("Duelist", "Hall duelist"), LOCTEXT("DuelistGift", "The first blow of a fight is 40% stronger"),
				LOCTEXT("DuelistPrice", "Once in each descent an elite calls you out by name, and strikes you 20% harder"), EGloamLifeGift::CalledOut, ENeed::None, ENeed::None,
				{ Bargain, Way, TEXT("Second"), nullptr }, { { EWhat::Strike, 0.40f, EWhen::Opening }, { EWhat::Hurt, 0.20f, EWhen::Named } }),
			Make(TEXT("Cook"), LOCTEXT("Cook", "Ship's cook"), LOCTEXT("CookGift", "You know five dishes already"),
				LOCTEXT("CookPrice", "Without a meal you walk 5% slower"), EGloamLifeGift::FiveDishes, ENeed::Dishes, ENeed::Dishes,
				{ Field, Salvage, TEXT("LostGalley"), nullptr }),
			Make(TEXT("Debtor"), LOCTEXT("Debtor", "Debtor"), LOCTEXT("DebtorGift", "Your first weapon is a Gilded one"),
				LOCTEXT("DebtorPrice", "It was not paid for: you owe 600 filings"), EGloamLifeGift::GildedStart, ENeed::Debt, ENeed::Debt,
				{ Bargain, Locks, TEXT("Collector"), nullptr }),
			// Always one of the three: whoever wants no past does not have to take one.
			Make(TEXT("Nobody"), LOCTEXT("Nobody", "Nobody in particular"), LOCTEXT("NobodyGift", "In the second, fourth and sixth descent something comes back to you, and you choose what"),
				LOCTEXT("NobodyPrice", "At the harbor nobody knows you either"), EGloamLifeGift::Memories, ENeed::None, ENeed::Beds,
				{ nullptr, nullptr, nullptr, nullptr }),
		};
		return Rows;
	}

	const FOrigin* Of(FName Id) { return Table().FindByPredicate([Id](const FOrigin& One) { return One.Row.Id == Id; }); }

	TArray<FName> Fresh(const FGloamHeroSave& Hero, int32 Times)
	{
		TArray<GloamLifeInner::FOne> From;
		for (const FOrigin& Each : Table())
		{
			if (Each.Row.Id == Nobody || !GloamLife::IsThere(Each.Row.Needs)) { continue; }
			if (Times > 0 && Hero.Life.Origins.Cards.Contains(Each.Row.Id)) { continue; }       // three OTHERS
			GloamLifeInner::FOne One;
			One.Id = Each.Row.Id;
			From.Add(One);
		}
		FRandomStream Rng(static_cast<int32>(GloamLifeInner::Seed(Hero, TEXT("Origin"), Times)));
		TArray<FName> Out = GloamLifeInner::Deal(Rng, From, 2);
		Out.Add(Nobody);
		return Out;
	}

	FGloamLifeRow Memory(const TCHAR* Id, const FText& Name, const FText& Gift, const TArray<FGloamLifeEffect>& Effects, EGloamLifeGift Special = EGloamLifeGift::None)
	{
		FGloamLifeRow Out;
		Out.Id = FName(Id);
		Out.Name = Name;
		Out.Gift = Gift;
		Out.Effects = Effects;
		Out.Special = Special;
		return Out;
	}
}

const TArray<FGloamLifeRow>& GloamLife::Origins()
{
	static const TArray<FGloamLifeRow> Rows = []
	{
		TArray<FGloamLifeRow> Out;
		for (const GloamOriginsLocal::FOrigin& Each : GloamOriginsLocal::Table()) { Out.Add(Each.Row); }
		return Out;
	}();
	return Rows;
}

const FGloamLifeRow* GloamLife::Origin(FName Id)
{
	return Id.IsNone() ? nullptr : Origins().FindByPredicate([Id](const FGloamLifeRow& One) { return One.Id == Id; });
}

bool GloamLife::MayChooseOrigin(const FGloamHeroSave& Hero) { return Hero.Life.Origin.IsNone(); }

TArray<FName> GloamLife::OriginCards(FGloamHeroSave& Hero)
{
	if (!MayChooseOrigin(Hero)) { return {}; }
	if (Hero.Life.Origins.Cards.Num() < 3) { Hero.Life.Origins.Cards = GloamOriginsLocal::Fresh(Hero, Hero.Life.Origins.At); }
	return Hero.Life.Origins.Cards;
}

bool GloamLife::MayAskAgain(const FGloamHeroSave& Hero) { return MayChooseOrigin(Hero) && Hero.Life.Origins.At == 0; }

bool GloamLife::AskAgain(FGloamHeroSave& Hero)
{
	if (!MayAskAgain(Hero)) { return false; }
	OriginCards(Hero);                                      // nobody can skip a hand that was not looked at
	const TArray<FName> Next = GloamOriginsLocal::Fresh(Hero, 1);
	if (Next.Num() < 3) { return false; }
	Hero.Life.Origins.At = 1;
	Hero.Life.Origins.Cards = Next;
	return true;
}

bool GloamLife::ChooseOrigin(FGloamHeroSave& Hero, FName Id)
{
	if (!MayChooseOrigin(Hero) || !Origin(Id) || !OriginCards(Hero).Contains(Id)) { return false; }
	Hero.Life.Origin = Id;
	GloamBirthright::Give(Hero);
	return true;
}

TArray<FName> GloamLife::OwnTrades(const FGloamHeroSave& Hero) { return TradesOf(Hero.Life.Origin); }

TArray<FName> GloamLife::TradesOf(FName Origin)
{
	TArray<FName> Out;
	if (const GloamOriginsLocal::FOrigin* Row = GloamOriginsLocal::Of(Origin))
	{
		for (const TCHAR* Name : { Row->More.First, Row->More.Second }) { if (Name) { Out.Add(FName(Name)); } }
	}
	return Out;
}

float GloamLife::LearnShare(const FGloamHeroSave& Hero) { return Hero.Life.Origin == GloamOriginsLocal::Nobody ? 1.25f : 1.f; }

FName GloamLife::EchoOf(FName Id)
{
	const GloamOriginsLocal::FOrigin* Row = GloamOriginsLocal::Of(Id);
	return Row && Row->More.Echo ? FName(Row->More.Echo) : FName();
}

FName GloamLife::PowerAgainst(FName Id)
{
	const GloamOriginsLocal::FOrigin* Row = GloamOriginsLocal::Of(Id);
	return Row && Row->More.Power ? FName(Row->More.Power) : FName();
}

// ---------------------------------------------------------------- Memories

// Small, and none of them makes a blow heavier: they are for the way down.
const TArray<FGloamLifeRow>& GloamLife::Memories()
{
	using namespace GloamOriginsLocal;
	static const TArray<FGloamLifeRow> Rows =
	{
		Memory(TEXT("MemoryStairs"), LOCTEXT("MemoryStairs", "Endless stairs"), LOCTEXT("MemoryStairsGift", "While nobody is after you, you walk 8% faster"), { { EWhat::Speed, 0.08f, EWhen::Calm } }),
		Memory(TEXT("MemoryKitchen"), LOCTEXT("MemoryKitchen", "A warm kitchen"), LOCTEXT("MemoryKitchenGift", "Tonics give a tenth more"), { { EWhat::Tonic, 0.10f } }),
		Memory(TEXT("MemoryMarket"), LOCTEXT("MemoryMarket", "Market day"), LOCTEXT("MemoryMarketGift", "The Mooring asks 6% less of you"), { { EWhat::Price, -0.06f } }),
		Memory(TEXT("MemoryWall"), LOCTEXT("MemoryWall", "A knock behind the wall"), LOCTEXT("MemoryWallGift", "One hidden room of each floor stands on your map"), {}, EGloamLifeGift::OneSecret),
		Memory(TEXT("MemorySocks"), LOCTEXT("MemorySocks", "Bare feet, cold floor"), LOCTEXT("MemorySocksGift", "Foes notice you from 12% less far"), { { EWhat::Wake, -0.12f } }),
		Memory(TEXT("MemoryChapel"), LOCTEXT("MemoryChapel", "Candles for somebody"), LOCTEXT("MemoryChapelGift", "What a shrine gives lasts a third longer"), { { EWhat::Shrine, 0.33f } }),
		Memory(TEXT("MemoryAttic"), LOCTEXT("MemoryAttic", "The attic"), LOCTEXT("MemoryAtticGift", "Broken things hide something a fifth more often"), { { EWhat::Smash, 0.20f } }),
		Memory(TEXT("MemoryLesson"), LOCTEXT("MemoryLesson", "Somebody taught you this"), LOCTEXT("MemoryLessonGift", "You learn 3% more from every foe"), { { EWhat::Xp, 0.03f } }),
		Memory(TEXT("MemoryIce"), LOCTEXT("MemoryIce", "Thin ice"), LOCTEXT("MemoryIceGift", "Traps and hazards hurt you a fifth less"), { { EWhat::HazardHero, -0.20f } }),
	};
	return Rows;
}

bool GloamLifeInner::IsMemory(FName Id)
{
	return !Id.IsNone() && GloamLife::Memories().ContainsByPredicate([Id](const FGloamLifeRow& One) { return One.Id == Id; });
}

int32 GloamLife::MemoryDue(const FGloamHeroSave& Hero)
{
	if (Hero.Life.Origin != GloamOriginsLocal::Nobody) { return 0; }
	for (const int32 Descent : MemoryDescents)
	{
		if (Descent <= DescentOf(Hero.DeepestFloor) && !Hero.Life.Memories.Contains(Descent)) { return Descent; }
	}
	return 0;
}

TArray<FName> GloamLife::MemoryCards(FGloamHeroSave& Hero)
{
	const int32 Due = MemoryDue(Hero);
	if (Due == 0) { return {}; }
	FGloamLifeCards& Table = Hero.Life.MemoryCards;
	if (Table.At != Due || Table.Cards.Num() == 0)
	{
		TArray<GloamLifeInner::FOne> From;
		for (const FGloamLifeRow& Each : Memories())
		{
			bool bHas = false;
			for (const TPair<int32, FName>& Pair : Hero.Life.Memories) { bHas = bHas || Pair.Value == Each.Id; }
			GloamLifeInner::FOne One;
			One.Id = Each.Id;
			if (!bHas) { From.Add(One); }
		}
		FRandomStream Rng(static_cast<int32>(GloamLifeInner::Seed(Hero, TEXT("Memory"), Due)));
		Table.At = Due;
		Table.Cards = GloamLifeInner::Deal(Rng, From, 3);
	}
	return Table.Cards;
}

bool GloamLife::ChooseMemory(FGloamHeroSave& Hero, FName Id)
{
	const int32 Due = MemoryDue(Hero);
	if (Due == 0 || !MemoryCards(Hero).Contains(Id)) { return false; }
	Hero.Life.Memories.Add(Due, Id);
	Hero.Life.MemoryCards = FGloamLifeCards();
	return true;
}

#undef LOCTEXT_NAMESPACE
