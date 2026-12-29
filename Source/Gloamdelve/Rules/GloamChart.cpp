#include "Rules/GloamChart.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamAtlas.h"

#include "GloamRules.h"
#include "Math/RandomStream.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamParts.h"

#define LOCTEXT_NAMESPACE "GloamChart"

namespace GloamChartLocal
{
	constexpr int32 PlainRoads = 4;                     // Gilded, Still, Hunting, Trader
	constexpr int32 AllRoads = static_cast<int32>(EGloamRoad::Count) - 1;       // without None

	// Names in Goals. Never rename them. What stands there is kept between 0 and a million by the field book, so dice are cut or split.
	const FName SeenSteps(TEXT("Chart.Steps"));         // one bit for each floor of the stretch that was entered on its road
	const FName Hardest(TEXT("Chart.Hardest"));         // kind + 1
	const FName WalkedFrom(TEXT("Chart.From"));         // the stretch before the first one in Walked, once there are more than 40
	const FName Gift(TEXT("Chart.Gift"));               // stretch * 4, + 1 with a tonic, + 2 with a full gauge
	const FName Keeps(TEXT("Chart.Keeps"));             // stretch * 4 + how many
	const FName Redrawn(TEXT("Chart.Redrawn"));         // the stretch whose roads were asked for again
	const FName Ended(TEXT("Chart.Ended"));             // stretch * 8 + road of the last one that was walked to its end

	FName Owed(int32 Place) { return FName(*FString::Printf(TEXT("Chart.Owed%d"), Place)); }           // the stretch
	FName OwedDice(int32 Place) { return FName(*FString::Printf(TEXT("Chart.OwedDice%d"), Place)); }
	FName KeptLow(int32 Place) { return FName(*FString::Printf(TEXT("Chart.KeptLow%d"), Place)); }     // half the dice + 1
	FName KeptHigh(int32 Place) { return FName(*FString::Printf(TEXT("Chart.KeptHigh%d"), Place)); }
	FName KeptAt(int32 Place) { return FName(*FString::Printf(TEXT("Chart.KeptAt%d"), Place)); }       // floor * 64 + tide * 2, + 1 for the first of a load

	int32 Note(const FGloamHeroSave& Hero, FName Key)
	{
		const int32* Found = Hero.Goals.Find(Key);
		return Found ? *Found : 0;
	}

	void SetNote(FGloamHeroSave& Hero, FName Key, int32 Value)
	{
		if (Value == 0) { Hero.Goals.Remove(Key); }
		else { Hero.Goals.Add(Key, Value); }
	}

	int32 Mix(int32 HeroSeed, int32 Stretch, uint32 Salt)
	{
		return static_cast<int32>(HashCombine(HashCombine(GetTypeHash(HeroSeed), GetTypeHash(Stretch)), Salt));
	}

	int32 Sane(int32 Stretch) { return FMath::Clamp(Stretch, 1, GloamChart::TopStretch); }

	bool IsRoad(EGloamRoad Road) { return Road > EGloamRoad::None && Road < EGloamRoad::Count; }

	// Which of the four is not offered. Never the same twice running, or the same three would lie there again.
	EGloamRoad LeftOut(int32 HeroSeed, int32 Stretch)
	{
		EGloamRoad Last = EGloamRoad::None;
		for (int32 At = 1; At <= Sane(Stretch); ++At)
		{
			FRandomStream Rng(Mix(HeroSeed, At, 0x526F6164u));
			TArray<EGloamRoad, TInlineAllocator<4>> Choices;
			for (int32 Index = 1; Index <= PlainRoads; ++Index)
			{
				const EGloamRoad One = static_cast<EGloamRoad>(Index);
				if (One != Last && !(One == EGloamRoad::Still && At <= GloamChart::StillUntil)) { Choices.Add(One); }
			}
			Last = Choices[Rng.RandHelper(Choices.Num())];
		}
		return Last;
	}

	// The one that is missing among what lies there; None when all four do, or when it is no whole offer.
	EGloamRoad MissingOf(const TArray<EGloamRoad>& Offers)
	{
		EGloamRoad Found = EGloamRoad::None;
		int32 Count = 0;
		for (int32 Index = 1; Index <= PlainRoads; ++Index)
		{
			if (!Offers.Contains(static_cast<EGloamRoad>(Index))) { Found = static_cast<EGloamRoad>(Index); ++Count; }
		}
		return Count == 1 ? Found : EGloamRoad::None;
	}

	TArray<EGloamRoad> Lay(int32 HeroSeed, int32 Stretch, EGloamRoad Without)
	{
		TArray<EGloamRoad> Out;
		for (int32 Index = 1; Index <= PlainRoads; ++Index)
		{
			if (static_cast<EGloamRoad>(Index) != Without) { Out.Add(static_cast<EGloamRoad>(Index)); }
		}
		FRandomStream Rng(Mix(HeroSeed, Stretch, 0x4C617965u));
		for (int32 Index = Out.Num() - 1; Index > 0; --Index) { Out.Swap(Index, Rng.RandHelper(Index + 1)); }
		if (Stretch >= GloamChart::DrownedFrom) { Out.Add(EGloamRoad::Drowned); }
		return Out;
	}

	EGloamRoad AnotherOut(int32 HeroSeed, int32 Stretch, std::initializer_list<EGloamRoad> Not, uint32 Salt)
	{
		TArray<EGloamRoad, TInlineAllocator<4>> Choices;
		for (int32 Index = 1; Index <= PlainRoads; ++Index)
		{
			const EGloamRoad One = static_cast<EGloamRoad>(Index);
			bool bMay = !(One == EGloamRoad::Still && Stretch <= GloamChart::StillUntil);
			for (const EGloamRoad No : Not) { bMay = bMay && One != No; }
			if (bMay) { Choices.Add(One); }
		}
		if (Choices.Num() == 0) { return EGloamRoad::None; }
		FRandomStream Rng(Mix(HeroSeed, Stretch, Salt));
		return Choices[Rng.RandHelper(Choices.Num())];
	}

	// ---- The walked way.
	EGloamRoad WalkedOn(const FGloamHeroSave& Hero, int32 Stretch)
	{
		const int32 Index = Stretch - 1 - FMath::Max(0, Note(Hero, WalkedFrom));
		return Hero.Chart.Walked.IsValidIndex(Index) ? Hero.Chart.Walked[Index] : EGloamRoad::None;
	}

	void SetWalked(FGloamHeroSave& Hero, int32 Stretch, EGloamRoad Road)
	{
		if (Hero.Below.AtlasFrom > 0 && Stretch >= GloamChart::RegionsFrom && Stretch <= GloamChart::TopStretch)
		{
			TArray<uint8>& Route = Hero.Below.AtlasRoute;
			if (Route.Num() < Stretch) { Route.SetNumZeroed(Stretch); }
			Route[Stretch - 1] = 0;
			Route[Stretch - 1] = static_cast<uint8>(GloamIndex(GloamChart::BiomeOf(Hero, GloamChart::LastFloorOf(Stretch), Road)) + 1);
		}
		TArray<EGloamRoad>& Walked = Hero.Chart.Walked;
		int32 From = FMath::Max(0, Note(Hero, WalkedFrom));
		int32 Index = Stretch - 1 - From;
		if (Index < 0) { return; }                      // so long ago that nobody has it written down
		if (Index >= GloamChart::MostWalked)
		{
			const int32 Off = Index - GloamChart::MostWalked + 1;
			Walked.RemoveAt(0, FMath::Min(Off, Walked.Num()));
			From += Off;
			Index -= Off;
			SetNote(Hero, WalkedFrom, From);
		}
		while (Walked.Num() <= Index) { Walked.Add(EGloamRoad::None); }
		Walked[Index] = Road;
	}

	// ---- The lands of round five, the Salt Stair and the Rootwell. GloamRules::BiomeFor does not know them, so the way of a hero from
	// before stays as it was. They join from the stretch on that stands in the save.
	constexpr int32 OldKinds = 9;
	static_assert(static_cast<int32>(EGloamBiome::Salt) == OldKinds && static_cast<int32>(EGloamBiome::Rootwell) == OldKinds + 1, "The lands stand behind the nine");

	// The first stretch that may hold them; 0: this hero does not know them (a bare save of a test, or one that was not repaired yet).
	int32 LandsStretch(const FGloamHeroSave& Hero) { return Hero.Below.LandsFrom > 0 ? GloamChart::StretchOf(Hero.Below.LandsFrom) : 0; }

	// Before the chart leads through regions, each of the two takes the place of an old one, on floors 16 to 35. A hero who joins too
	// late for both meets them on the roads.
	EGloamBiome EarlyLand(int32 HeroSeed, int32 From, int32 Stretch)
	{
		if (From <= 0 || Stretch >= GloamChart::RegionsFrom) { return EGloamBiome::Count; }
		const int32 First = FMath::Max(From, GloamChart::LandsFirst);
		const int32 Room = GloamChart::RegionsFrom - First;
		if (Stretch < First || Room < 2) { return EGloamBiome::Count; }
		FRandomStream Rng(Mix(HeroSeed, First, 0x4C616E64u));
		const int32 SaltAt = Rng.RandHelper(Room);
		const int32 RootAt = (SaltAt + 1 + Rng.RandHelper(Room - 1)) % Room;
		return Stretch - First == SaltAt ? EGloamBiome::Salt : Stretch - First == RootAt ? EGloamBiome::Rootwell : EGloamBiome::Count;
	}

	// The region of a stretch no road leads through.
	EGloamBiome PlainAt(const FGloamHeroSave& Hero, int32 Stretch)
	{
		const EGloamBiome Land = EarlyLand(Hero.HeroSeed, LandsStretch(Hero), Stretch);
		return Land < EGloamBiome::Count ? Land : GloamRules::BiomeFor(GloamChart::LastFloorOf(Stretch), Hero.HeroSeed);
	}

	// ---- Regions: for each road one, for a whole stretch. Lands: the first stretch with the regions of round five, 0 for never.
	void Regions(int32 HeroSeed, int32 Stretch, int32 Lands, EGloamBiome Before, EGloamBiome (&Out)[AllRoads])
	{
		FRandomStream Rng(Mix(HeroSeed, Stretch, 0x52656769u));
		const bool bFirst = Stretch == GloamChart::RegionsFrom;
		const int32 Kinds = Lands > 0 && Stretch >= Lands && !bFirst ? GloamAtlas::OldRegions : OldKinds;
		// Who came too late for floors 16 to 35 finds both on the first roads that may hold them.
		const bool bWelcome = Kinds > OldKinds && Lands > GloamChart::RegionsFrom - 2 && Stretch == FMath::Max(Lands, GloamChart::RegionsFrom + 1);
		TArray<EGloamBiome, TInlineAllocator<16>> Bag;
		for (int32 Index = 0; Index < Kinds; ++Index)
		{
			const EGloamBiome One = static_cast<EGloamBiome>(Index);
			if (One != Before && !(bFirst && (One == EGloamBiome::Town || One == EGloamBiome::Maw)) && !(bWelcome && Index >= OldKinds)) { Bag.Add(One); }
		}
		for (int32 Index = Bag.Num() - 1; Index > 0; --Index) { Bag.Swap(Index, Rng.RandHelper(Index + 1)); }
		for (int32 Index = 0; Index < AllRoads; ++Index) { Out[Index] = Bag[Index]; }
		if (bFirst || bWelcome)
		{
			// The two late regions lie on two of the first three roads. Should the dock or Orla change one of the three, the other is left.
			TArray<EGloamRoad> First = Lay(HeroSeed, Stretch, LeftOut(HeroSeed, Stretch));
			const int32 A = Rng.RandHelper(PlainRoads - 1);
			const int32 B = (A + 1 + Rng.RandHelper(PlainRoads - 2)) % (PlainRoads - 1);
			Out[static_cast<int32>(First[A]) - 1] = bFirst ? EGloamBiome::Town : EGloamBiome::Salt;
			Out[static_cast<int32>(First[B]) - 1] = bFirst ? EGloamBiome::Maw : EGloamBiome::Rootwell;
		}
	}

	// A road chooses among the lands still missing from this circuit, never from those already passed.
	// Near the end several roads may arrive at the same port. Their conditions, seeds and rewards still differ.
	EGloamBiome DrawLand(int32 HeroSeed, int32 At, EGloamRoad Road, FGloamBiomeMask Seen, EGloamBiome Before, int32 AtlasFrom)
	{
		constexpr int32 Count = GloamCount<EGloamBiome>();
		FRandomStream Dice(Mix(HeroSeed, At, 0x41544c53u));
		if (At == GloamChart::RegionsFrom)
		{
			// Keep the two promises printed on old charts. The third road introduces a new land immediately.
			const TArray<EGloamRoad> First = Lay(HeroSeed, At, LeftOut(HeroSeed, At));
			const int32 A = Dice.RandHelper(PlainRoads - 1);
			const int32 B = (A + 1 + Dice.RandHelper(PlainRoads - 2)) % (PlainRoads - 1);
			if (Road == First[A]) { return EGloamBiome::Town; }
			if (Road == First[B]) { return EGloamBiome::Maw; }
		}

		int32 Choices[Count];
		int32 Left = 0;
		// Older saves get their first new destination as soon as the last existing promise is honoured.
		const int32 Begin = At == AtlasFrom ? GloamAtlas::OldRegions : 0;
		for (int32 Index = Begin; Index < Count; ++Index)
		{
			if ((Seen & FGloamBiomeMask::Bit(Index)) == 0u && Index != GloamIndex(Before)) { Choices[Left++] = Index; }
		}
		if (Left == 0) { return GloamRules::BiomeFor(GloamChart::LastFloorOf(At), HeroSeed); }
		// Only the first five elements of the shuffle can ever be selected.
		const int32 Pick = (GloamIndex(Road) - 1) % Left;
		for (int32 Index = 0; Index <= Pick; ++Index) { Swap(Choices[Index], Choices[Index + Dice.RandHelper(Left - Index)]); }
		return static_cast<EGloamBiome>(Choices[Pick]);
	}

	EGloamBiome Pin(const FGloamHeroSave& Hero, int32 At)
	{
		const TArray<uint8>& Route = Hero.Below.AtlasRoute;
		const int32 Id = Route.IsValidIndex(At - 1) ? Route[At - 1] : 0;
		return Id > 0 && Id <= GloamCount<EGloamBiome>() ? static_cast<EGloamBiome>(Id - 1) : EGloamBiome::Count;
	}

	// Shared by the chart preview, the actual floor, and the boss roll. The optional last road
	// is a preview only. A crossing replaces the current pin, never any that came before it.
	EGloamBiome WalkAtlas(const FGloamHeroSave& Hero, int32 End, EGloamRoad LastRoad, TArray<EGloamBiome>* History)
	{
		const int32 Lands = LandsStretch(Hero);
		EGloamBiome Before = EGloamBiome::Count;
		FGloamBiomeMask Seen = 0u;
		for (int32 At = 1; At <= End; ++At)
		{
			const int32 Last = GloamChart::LastFloorOf(At);
			const EGloamRoad Chosen = GloamChart::RoadAt(Hero, Last);
			const EGloamRoad Taken = At == End && IsRoad(LastRoad) ? LastRoad : Chosen;
			EGloamBiome Here = Taken == Chosen ? Pin(Hero, At) : EGloamBiome::Count;
			if (Here == EGloamBiome::Count)
			{
				if (At >= GloamChart::RegionsFrom && At >= Hero.Below.AtlasFrom)
				{
					Here = DrawLand(Hero.HeroSeed, At, IsRoad(Taken) ? Taken : EGloamRoad::Still, Seen, Before, Hero.Below.AtlasFrom);
				}
				else if (At >= GloamChart::RegionsFrom && IsRoad(Taken))
				{
					EGloamBiome Now[AllRoads];
					Regions(Hero.HeroSeed, At, Lands, Before, Now);
					Here = Now[GloamIndex(Taken) - 1];
				}
				else { Here = PlainAt(Hero, At); }
			}
			if (History) { History->Add(Here); }
			Before = Here;
			Seen |= GloamAtlas::Seal(Here);
			if (Seen == GloamAtlas::All) { Seen = 0u; }
		}
		return Before;
	}

	constexpr int32 MostDice = 999983;                  // of a prize
	constexpr int32 DeepestKept = 10000;

	int32 PackKept(const GloamChart::FKept& Offer)
	{
		return FMath::Clamp(Offer.Floor, 1, DeepestKept) * 64 + FMath::Clamp(Offer.Tide, 0, 31) * 2 + (Offer.bFirst ? 1 : 0);
	}

	// The state of a stream is a whole number of 32 bits, any of them. Two halves of it always fit.
	int32 KeptDice(const FGloamHeroSave& Hero, int32 Place)
	{
		const uint32 Low = static_cast<uint32>(FMath::Clamp(Note(Hero, KeptLow(Place)) - 1, 0, 0xFFFF));
		const uint32 High = static_cast<uint32>(FMath::Clamp(Note(Hero, KeptHigh(Place)) - 1, 0, 0xFFFF));
		return static_cast<int32>((High << 16) | Low);
	}

	void SetKept(FGloamHeroSave& Hero, int32 Place, const GloamChart::FKept* Offer)
	{
		const uint32 Dice = Offer ? static_cast<uint32>(Offer->Dice) : 0u;
		SetNote(Hero, KeptLow(Place), Offer ? static_cast<int32>(Dice & 0xFFFFu) + 1 : 0);
		SetNote(Hero, KeptHigh(Place), Offer ? static_cast<int32>(Dice >> 16) + 1 : 0);
		SetNote(Hero, KeptAt(Place), Offer ? PackKept(*Offer) : 0);
	}

	void ForgetKept(FGloamHeroSave& Hero)
	{
		for (int32 Index = 0; Index < GloamChart::MostKept; ++Index) { SetKept(Hero, Index, nullptr); }
		SetNote(Hero, Keeps, 0);
	}

	// What Marrow would ask for a common piece of this kind, at level one. The same figures as GloamRules::BuyPrice.
	float Worth(EGloamRarity Rarity, int32 Floor)
	{
		float Base = 5.f;
		switch (Rarity)
		{
		case EGloamRarity::Etched:  Base = 14.f; break;
		case EGloamRarity::Gilded:  Base = 45.f; break;
		case EGloamRarity::Moonlit: Base = 102.f; break;
		case EGloamRarity::Storied: Base = 160.f; break;
		case EGloamRarity::Matched: Base = 190.f; break;
		case EGloamRarity::Abyssal: Base = 342.f; break;
		default: break;
		}
		return Base * (1.f + 0.1f * static_cast<float>(FMath::Clamp(Floor, 1, 100)));
	}
}

const GloamChart::FRules& GloamChart::Of(EGloamRoad Road)
{
	struct FTable
	{
		FRules Rows[static_cast<int32>(EGloamRoad::Count)];
		FTable()
		{
			FRules& Gilded = Rows[static_cast<int32>(EGloamRoad::Gilded)];
			Gilded.FoeHealth = 1.15f;
			Gilded.FoeDamage = 1.10f;
			Gilded.Luck = 0.25f;
			Gilded.MoreChests = 1;
			Gilded.Omens = 1;
			Gilded.EliteChance = 1.f / 3.f;

			FRules& Still = Rows[static_cast<int32>(EGloamRoad::Still)];
			Still.FoeCount = 0.75f;
			Still.MoreSecrets = 1;
			Still.bNoChampions = true;
			Still.WakeReach = 300.f;

			FRules& Hunting = Rows[static_cast<int32>(EGloamRoad::Hunting)];
			Hunting.Xp = 1.25f;
			Hunting.Parts = 2.f;
			Hunting.MoreChests = -1;
			Hunting.bAllGroups = true;
			Hunting.bBeast = true;

			FRules& Trader = Rows[static_cast<int32>(EGloamRoad::Trader)];
			Trader.Prices = 0.8f;
			Trader.bTrader = true;
			Trader.bCart = true;
			Trader.Elites = 0.5f;

			FRules& Drowned = Rows[static_cast<int32>(EGloamRoad::Drowned)];
			Drowned.FoeHealth = 1.25f;
			Drowned.Luck = 0.30f;
			Drowned.Xp = 1.15f;
			Drowned.MoreChests = 1;
			Drowned.bAllGroups = true;
			Drowned.Deeper = 2;
		}
	};
	static const FTable Table;
	return Table.Rows[GloamChartLocal::IsRoad(Road) ? static_cast<int32>(Road) : 0];
}

int32 GloamChart::StretchOf(int32 Floor) { return (FMath::Max(Floor, 1) - 1) / Floors + 1; }
int32 GloamChart::StepOf(int32 Floor) { return (FMath::Max(Floor, 1) - 1) % Floors + 1; }
int32 GloamChart::LastFloorOf(int32 Stretch) { return FMath::Clamp(Stretch, 1, TopStretch) * Floors; }

// ---------------------------------------------------------------- Laying out, taking, crossing

TArray<EGloamRoad> GloamChart::OffersFor(const FGloamHeroSave& Hero, int32 Stretch, int32 HowMany)
{
	using namespace GloamChartLocal;
	Stretch = Sane(Stretch);
	EGloamRoad Without = EGloamRoad::None;
	if (HowMany < PlainRoads)
	{
		Without = LeftOut(Hero.HeroSeed, Stretch);
		// Orla or the dock may have changed the last three. What really lay there counts.
		const EGloamRoad Before = Hero.Chart.Stretch == Stretch - 1 ? MissingOf(Hero.Chart.Offers) : EGloamRoad::None;
		if (Without == Before) { Without = AnotherOut(Hero.HeroSeed, Stretch, { Before }, 0x416E6F74u); }
	}
	return Lay(Hero.HeroSeed, Stretch, Without);
}

void GloamChart::Roll(FGloamHeroSave& Hero, int32 Stretch, int32 HowMany)
{
	using namespace GloamChartLocal;
	Stretch = Sane(Stretch);
	if (Hero.Chart.Stretch == Stretch && Hero.Chart.Offers.Num() > 0) { return; }
	Hero.Chart.Offers = OffersFor(Hero, Stretch, HowMany);              // looks at the last ones, so it comes first
	Hero.Chart.Stretch = Stretch;
	Hero.Chart.Road = EGloamRoad::None;
	Hero.Chart.bCrossed = false;
	Hero.Chart.Seed = Mix(Hero.HeroSeed, Stretch, 0x43686172u);
	SetNote(Hero, SeenSteps, 0);
	SetNote(Hero, Hardest, 0);
	if (Note(Hero, Keeps) / 4 != Stretch) { ForgetKept(Hero); }
}

bool GloamChart::IsOpen(const FGloamHeroSave& Hero)
{
	return Hero.Chart.Stretch > 0 && Hero.Chart.Offers.Num() > 0 && Hero.Chart.Road == EGloamRoad::None;
}

int32 GloamChart::StretchToChoose(const FGloamHeroSave& Hero)
{
	const int32 Here = StretchOf(Hero.CurrentFloor);
	const bool bLanding = StepOf(Hero.CurrentFloor) == Floors;
	if (IsOpen(Hero) && Hero.Chart.Stretch == (bLanding ? Here + 1 : Here)) { return Hero.Chart.Stretch; }
	// Someone who stands at a boss has the way behind them already.
	return !bLanding && RoadAt(Hero, Hero.CurrentFloor) == EGloamRoad::None ? Here : 0;
}

bool GloamChart::NeedsChoice(const FGloamHeroSave& Hero) { return StretchToChoose(Hero) > 0; }

bool GloamChart::Take(FGloamHeroSave& Hero, EGloamRoad Road)
{
	if (!IsOpen(Hero) || !Hero.Chart.Offers.Contains(Road) || !GloamChartLocal::IsRoad(Road)) { return false; }
	Hero.Chart.Road = Road;
	GloamChartLocal::SetWalked(Hero, Hero.Chart.Stretch, Road);
	return true;
}

bool GloamChart::Settle(FGloamHeroSave& Hero, int32 Floor)
{
	using namespace GloamChartLocal;
	const int32 Step = StepOf(Floor);
	if (Hero.Chart.Stretch != StretchOf(Floor)) { return false; }
	bool bChanged = false;
	if (IsOpen(Hero) && Step < Floors)
	{
		// Always possible, also on a stretch where it is not among the three.
		Hero.Chart.Road = EGloamRoad::Still;
		SetWalked(Hero, Hero.Chart.Stretch, EGloamRoad::Still);
		bChanged = true;
	}
	if (Hero.Chart.Road == EGloamRoad::None) { return bChanged; }
	const int32 Steps = Note(Hero, SeenSteps) | (1 << (Step - 1));
	bChanged |= Steps != Note(Hero, SeenSteps);
	SetNote(Hero, SeenSteps, Steps);
	return bChanged;
}

bool GloamChart::MayCross(const FGloamHeroSave& Hero, int32 Floor)
{
	const FGloamChart& Chart = Hero.Chart;
	if (Floor < 1 || Chart.Stretch != StretchOf(Floor) || Chart.Road == EGloamRoad::None || Chart.bCrossed) { return false; }
	if (!GloamErrands::CrossesAt(Hero, StepOf(Floor))) { return false; }
	for (const EGloamRoad One : Chart.Offers) { if (One != Chart.Road) { return true; } }
	return false;
}

bool GloamChart::Cross(FGloamHeroSave& Hero, EGloamRoad Road)
{
	if (!MayCross(Hero, Hero.CurrentFloor) || Road == Hero.Chart.Road || !Hero.Chart.Offers.Contains(Road) || !GloamChartLocal::IsRoad(Road)) { return false; }
	Hero.Chart.Road = Road;
	Hero.Chart.bCrossed = true;
	GloamChartLocal::SetWalked(Hero, Hero.Chart.Stretch, Road);
	return true;
}

bool GloamChart::MayRedraw(const FGloamHeroSave& Hero)
{
	return IsOpen(Hero) && GloamChartLocal::MissingOf(Hero.Chart.Offers) != EGloamRoad::None
		&& GloamChartLocal::Note(Hero, GloamChartLocal::Redrawn) != Hero.Chart.Stretch && (GloamErrands::MayRedraw(Hero) || GloamLife::Has(Hero, EGloamLifeGift::Redraw));
}

bool GloamChart::Redraw(FGloamHeroSave& Hero, int32 HowMany)
{
	using namespace GloamChartLocal;
	if (!MayRedraw(Hero)) { return false; }
	const int32 Stretch = Hero.Chart.Stretch;
	EGloamRoad Without = EGloamRoad::None;
	if (HowMany < PlainRoads)
	{
		const EGloamRoad Now = MissingOf(Hero.Chart.Offers);
		// Not what lay there on the last stretch either, if there is a way round it.
		const EGloamRoad Before = Stretch > 1 ? LeftOut(Hero.HeroSeed, Stretch - 1) : EGloamRoad::None;
		Without = AnotherOut(Hero.HeroSeed, Stretch, { Now, Before }, 0x5265u);
		if (Without == EGloamRoad::None) { Without = AnotherOut(Hero.HeroSeed, Stretch, { Now }, 0x5265u); }
	}
	Hero.Chart.Offers = Lay(Hero.HeroSeed, Stretch, Without);
	SetNote(Hero, Redrawn, Stretch);
	GloamErrands::NoteRedrawn(Hero);
	return true;
}

EGloamRoad GloamChart::RoadAt(const FGloamHeroSave& Hero, int32 Floor)
{
	const int32 Stretch = StretchOf(Floor);
	if (Hero.Chart.Stretch == Stretch)
	{
		if (Hero.Chart.Road != EGloamRoad::None) { return Hero.Chart.Road; }
		// The roads of a stretch that was walked before lie open again: only its boss still belongs to the old one.
		if (IsOpen(Hero) && StepOf(Floor) < Floors) { return EGloamRoad::None; }
	}
	return GloamChartLocal::WalkedOn(Hero, Stretch);
}

// ---------------------------------------------------------------- Regions

EGloamBiome GloamChart::BiomeOf(const FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road)
{
	using namespace GloamChartLocal;
	const int32 Stretch = Sane(StretchOf(Floor));
	if (Hero.Below.AtlasFrom > 0 && Stretch >= RegionsFrom)
	{
		const EGloamBiome Locked = Pin(Hero, Stretch);
		if (Locked != EGloamBiome::Count && (!IsRoad(Road) || Road == RoadAt(Hero, LastFloorOf(Stretch)))) { return Locked; }
		return WalkAtlas(Hero, Stretch, Road, nullptr);
	}
	if (Stretch < RegionsFrom || !IsRoad(Road))
	{
		// Without the lands exactly the old order, also past the last stretch that is counted.
		const EGloamBiome Land = EarlyLand(Hero.HeroSeed, LandsStretch(Hero), Stretch);
		return Land < EGloamBiome::Count ? Land : GloamRules::BiomeFor(Floor, Hero.HeroSeed);
	}
	const int32 Lands = LandsStretch(Hero);
	EGloamBiome Before = PlainAt(Hero, RegionsFrom - 1);
	EGloamBiome Now[AllRoads];
	for (int32 At = RegionsFrom; ; ++At)
	{
		Regions(Hero.HeroSeed, At, Lands, Before, Now);
		if (At >= Stretch) { break; }
		const EGloamRoad Taken = RoadAt(Hero, LastFloorOf(At));
		Before = IsRoad(Taken) ? Now[static_cast<int32>(Taken) - 1] : GloamRules::BiomeFor(LastFloorOf(At), Hero.HeroSeed);
	}
	return Now[static_cast<int32>(Road) - 1];
}

EGloamBiome GloamChart::BiomeAt(const FGloamHeroSave& Hero, int32 Floor) { return BiomeOf(Hero, Floor, RoadAt(Hero, Floor)); }

int32 GloamChart::LandsFromFor(const FGloamHeroSave& Hero)
{
	// The next stretch, or the one after it when its road is chosen already: that road was promised with a region.
	int32 Next = StretchOf(Hero.CurrentFloor) + 1;
	if (Hero.Chart.Stretch == Next && GloamChartLocal::IsRoad(Hero.Chart.Road)) { ++Next; }
	return LastFloorOf(FMath::Min(Next, TopStretch) - 1) + 1;
}

// The same walk as in BiomeOf, but only once for all of them.
TArray<EGloamBiome> GloamChart::BossRegions(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad LastRoad)
{
	using namespace GloamChartLocal;
	const int32 End = Sane(Stretch);
	TArray<EGloamBiome> Out;
	Out.Reserve(End);
	if (Hero.Below.AtlasFrom > 0 && End >= RegionsFrom)
	{
		WalkAtlas(Hero, End, LastRoad, &Out);
		return Out;
	}
	EGloamBiome Before = EGloamBiome::Count;
	for (int32 At = 1; At <= End; ++At)
	{
		const int32 Last = LastFloorOf(At);
		EGloamBiome Here = PlainAt(Hero, At);
		const EGloamRoad Taken = At < RegionsFrom ? EGloamRoad::None : At == End && IsRoad(LastRoad) ? LastRoad : RoadAt(Hero, Last);
		if (IsRoad(Taken))
		{
			EGloamBiome Now[AllRoads];
			Regions(Hero.HeroSeed, At, LandsStretch(Hero), Before, Now);
			Here = Now[static_cast<int32>(Taken) - 1];
		}
		Out.Add(Here);
		Before = Here;
	}
	return Out;
}

// ---------------------------------------------------------------- Shares with a word from the errands

float GloamChart::LuckOf(const FGloamHeroSave& Hero, EGloamRoad Road)
{
	return Of(Road).Luck + GloamErrands::RoadLuck(Hero, Road);
}

int32 GloamChart::OmensOn(const FGloamHeroSave& Hero, EGloamRoad Road, int32 Floor)
{
	return StepOf(Floor) == Floors || GloamErrands::OmenRests(Hero, Road, Floor) ? 0 : Of(Road).Omens;
}

float GloamChart::PriceShare(const FGloamHeroSave& Hero) { return Of(RoadAt(Hero, Hero.CurrentFloor)).Prices * GloamLife::PriceShare(Hero); }

int32 GloamChart::Priced(const FGloamHeroSave& Hero, int32 Price)
{
	return Price > 0 ? FMath::Max(1, FMath::RoundToInt32(static_cast<float>(Price) * PriceShare(Hero))) : Price;
}

// ---------------------------------------------------------------- The end of a road

GloamChart::FReward GloamChart::BossFelled(FGloamHeroSave& Hero, int32 Floor, EGloamFoeKind Boss, int32 HowMany)
{
	using namespace GloamChartLocal;
	FReward Out;
	const int32 Stretch = StretchOf(Floor);
	if (StepOf(Floor) != Floors) { return Out; }

	// The atlas rewards the region itself, including the opening halls before the first road.
	// A replay, crossing or direct descent to the boss cannot earn a second seal for that location.
	if (Hero.Below.AtlasFrom > 0 && Floor > 0 && GloamRules::Foe(Boss).bBoss)
	{
		const EGloamBiome Region = BiomeAt(Hero, Floor);
		FGloamBiomeMask Seals = Hero.Below.Seals();
		if (Region < EGloamBiome::Count && !GloamAtlas::Cleared(Seals, Region))
		{
			Seals |= GloamAtlas::Seal(Region);
			Hero.Below.SetSeals(Seals);
			Out.AtlasSeals = GloamAtlas::ClearedCount(Seals);
			if (Out.AtlasSeals % GloamAtlas::SealsPerChest == 0)
			{
				Out.AtlasStock = Seals == GloamAtlas::All ? 3 : 1;
				for (int32 Id = 0; Id < GloamCount<EGloamBiome>(); ++Id)
				{
					const EGloamBiome Land = static_cast<EGloamBiome>(Id);
					if (GloamAtlas::Cleared(Seals, Land)) { GloamParts::Add(Hero, GloamParts::OfRegion(Land), Out.AtlasStock); }
				}
			}
		}
	}

	// Who came down by the bell straight to the landing has not walked the road.
	const bool bWalked = (Note(Hero, SeenSteps) & (1 << (Floors - 2))) != 0;
	const float Keeping = Hero.Chart.bCrossed ? GloamErrands::CrossingKeeps(Hero) : 1.f;
	if (Hero.Chart.Stretch == Stretch && Hero.Chart.Road != EGloamRoad::None && bWalked)
	{
		Out.Road = Hero.Chart.Road;
		Out.Stretch = Stretch;
		Out.bGiven = Keeping > 0.f;
		Out.bHalf = Keeping > 0.f && Keeping < 1.f;
	}
	if (Out.bGiven)
	{
		const bool bWhole = !Out.bHalf;
		FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Mix(Hero.HeroSeed, Stretch, 0x456E64u)), GetTypeHash(Hero.BossesFelled))));
		const int32 Dice = 1 + Rng.RandHelper(MostDice);
		switch (Out.Road)
		{
		case EGloamRoad::Gilded:
		case EGloamRoad::Drowned:
			Out.bPrize = true;
			Out.bToken = bWhole;
			break;
		case EGloamRoad::Still:
			Out.bTonic = true;
			Out.bGauge = bWhole;
			break;
		case EGloamRoad::Hunting:
			Out.Page = bWhole ? HardestFoe(Hero) : EGloamFoeKind::Count;
			break;
		case EGloamRoad::Trader:
			Out.Keeps = bWhole ? MostKept : 1;
			break;
		default:
			break;
		}

		if (Out.bPrize)
		{
			int32 Free = INDEX_NONE;
			for (int32 Index = 0; Index < MostOwed && Free == INDEX_NONE; ++Index) { if (Note(Hero, Owed(Index)) == 0) { Free = Index; } }
			if (Free == INDEX_NONE)
			{
				// Three wait already. The oldest is paid out in filings, so that nothing is lost without a trace.
				Hero.Filings += FMath::Max(1, GloamRules::BuyPrice(Prize(Hero, 0)) / 2);
				PrizeTaken(Hero);
				Free = MostOwed - 1;
			}
			SetNote(Hero, Owed(Free), Stretch);
			SetNote(Hero, OwedDice(Free), Dice);
		}
		const EGloamPart Token = Out.bToken ? GloamParts::OfBoss(Boss) : EGloamPart::None;
		Out.bToken = Token != EGloamPart::None;
		if (Out.bToken) { GloamParts::Add(Hero, Token, 1); }
		if (Out.Road == EGloamRoad::Hunting || (Out.Road == EGloamRoad::Drowned && bWhole))
		{
			FGloamLens Lens = GloamRules::RollLens(Rng, Floor, 0.5f);
			Lens.Quality = FMath::Clamp(Lens.Quality, 2, GloamConst::LensQualities);
			Out.LensQuality = Lens.Quality;
			if (Hero.Lenses.Num() < GloamErrands::TrayRoom(Hero)) { Hero.Lenses.Add(Lens); }
			else { Hero.Filings += GloamRules::LensWorth(Lens.Quality); }
		}
	}

	SetNote(Hero, Ended, Out.Road != EGloamRoad::None ? Stretch * 8 + static_cast<int32>(Out.Road) : 0);
	Roll(Hero, Stretch + 1, HowMany);
	if (Out.bTonic) { SetNote(Hero, Gift, (Stretch + 1) * 4 + 1 + (Out.bGauge ? 2 : 0)); }
	if (Out.Keeps > 0) { ForgetKept(Hero); SetNote(Hero, Keeps, (Stretch + 1) * 4 + Out.Keeps); }
	return Out;
}

EGloamRoad GloamChart::EndedRoad(const FGloamHeroSave& Hero, int32 Floor)
{
	const int32 Last = GloamChartLocal::Note(Hero, GloamChartLocal::Ended);
	const EGloamRoad Road = static_cast<EGloamRoad>(Last > 0 ? Last % 8 : 0);
	return Last / 8 == StretchOf(Floor) && GloamChartLocal::IsRoad(Road) ? Road : EGloamRoad::None;
}

bool GloamChart::PrizeWaits(const FGloamHeroSave& Hero) { return PrizeStretch(Hero) > 0; }
int32 GloamChart::PrizeStretch(const FGloamHeroSave& Hero) { return GloamChartLocal::Note(Hero, GloamChartLocal::Owed(0)); }

FGloamItem GloamChart::Prize(const FGloamHeroSave& Hero, int32 Index)
{
	using namespace GloamChartLocal;
	const int32 Stretch = PrizeStretch(Hero);
	if (Stretch <= 0 || Index < 0 || Index >= PrizeChoices) { return FGloamItem(); }
	const int32 Level = LastFloorOf(Stretch) + 1;
	FRandomStream Rng(Note(Hero, OwedDice(0)));
	FGloamItem Made[PrizeChoices];
	for (int32 At = 0; At <= Index; ++At)
	{
		// Three for three different places, as far as the dice allow.
		for (int32 Try = 0; Try < 12; ++Try)
		{
			EGloamRarity Rarity = GloamRules::RollRarity(Rng, Level, 0.5f);
			if (GloamRarityRank(Rarity) < GloamRarityRank(EGloamRarity::Gilded)) { Rarity = EGloamRarity::Gilded; }
			Made[At] = GloamRules::RollItem(Rng, Level, Rarity, EGloamSlot::None, Hero.HeroClass);
			const FGloamItemBase* Base = GloamRules::FindBase(Made[At].Base);
			bool bNew = Base != nullptr;
			for (int32 Other = 0; Other < At && bNew; ++Other)
			{
				const FGloamItemBase* Theirs = GloamRules::FindBase(Made[Other].Base);
				bNew = !Theirs || Theirs->Slot != Base->Slot;
			}
			if (bNew) { break; }
		}
	}
	return Made[Index];
}

bool GloamChart::PrizeTaken(FGloamHeroSave& Hero)
{
	using namespace GloamChartLocal;
	if (!PrizeWaits(Hero)) { return false; }
	for (int32 Index = 0; Index < MostOwed; ++Index)
	{
		SetNote(Hero, Owed(Index), Index + 1 < MostOwed ? Note(Hero, Owed(Index + 1)) : 0);
		SetNote(Hero, OwedDice(Index), Index + 1 < MostOwed ? Note(Hero, OwedDice(Index + 1)) : 0);
	}
	return true;
}

bool GloamChart::GiftDue(const FGloamHeroSave& Hero, int32 Floor, bool& bOutGauge)
{
	const int32 Waiting = GloamChartLocal::Note(Hero, GloamChartLocal::Gift);
	bOutGauge = (Waiting & 2) != 0;
	return Waiting > 0 && Waiting / 4 == StretchOf(Floor) && StepOf(Floor) == 1;
}

bool GloamChart::GiftGiven(FGloamHeroSave& Hero)
{
	const bool bWas = GloamChartLocal::Note(Hero, GloamChartLocal::Gift) != 0;
	GloamChartLocal::SetNote(Hero, GloamChartLocal::Gift, 0);
	return bWas;
}

EGloamFoeKind GloamChart::HardestFoe(const FGloamHeroSave& Hero)
{
	const int32 Index = GloamChartLocal::Note(Hero, GloamChartLocal::Hardest) - 1;
	return Index >= 0 && Index < GloamCount<EGloamFoeKind>() ? static_cast<EGloamFoeKind>(Index) : EGloamFoeKind::Count;
}

bool GloamChart::NoteFoe(FGloamHeroSave& Hero, EGloamFoeKind Kind)
{
	if (Kind >= EGloamFoeKind::Count || GloamRules::Foe(Kind).bBoss) { return false; }
	const EGloamFoeKind Best = HardestFoe(Hero);
	const auto Hardness = [](EGloamFoeKind Which) { const FGloamFoeInfo& Row = GloamRules::Foe(Which); return Row.Health * Row.PackCost; };
	if (Best < EGloamFoeKind::Count && Hardness(Kind) <= Hardness(Best)) { return false; }
	GloamChartLocal::SetNote(Hero, GloamChartLocal::Hardest, GloamIndex(Kind) + 1);
	return true;
}

// ---------------------------------------------------------------- What Marrow keeps

TArray<GloamChart::FKept> GloamChart::Kept(const FGloamHeroSave& Hero)
{
	using namespace GloamChartLocal;
	TArray<FKept> Out;
	for (int32 Index = 0; Index < MostKept; ++Index)
	{
		const int32 At = Note(Hero, KeptAt(Index));
		if (At <= 0) { continue; }
		FKept& One = Out.AddDefaulted_GetRef();
		One.Dice = KeptDice(Hero, Index);
		One.Floor = FMath::Max(1, At / 64);
		One.Tide = (At / 2) % 32;
		One.bFirst = At % 2 != 0;
	}
	return Out;
}

int32 GloamChart::KeepsLeft(const FGloamHeroSave& Hero)
{
	return FMath::Max(0, FMath::Min(GloamChartLocal::Note(Hero, GloamChartLocal::Keeps) % 4, MostKept) - Kept(Hero).Num());
}

bool GloamChart::Keep(FGloamHeroSave& Hero, const FKept& Offer)
{
	using namespace GloamChartLocal;
	if (KeepsLeft(Hero) <= 0 || !Offer.IsValid()) { return false; }
	for (const FKept& One : Kept(Hero)) { if (One.Dice == Offer.Dice) { return false; } }
	for (int32 Index = 0; Index < MostKept; ++Index)
	{
		if (Note(Hero, KeptAt(Index)) != 0) { continue; }
		SetKept(Hero, Index, &Offer);
		return true;
	}
	return false;
}

bool GloamChart::Unkeep(FGloamHeroSave& Hero, int32 Dice)
{
	using namespace GloamChartLocal;
	for (int32 Index = 0; Index < MostKept; ++Index)
	{
		if (Note(Hero, KeptAt(Index)) == 0 || KeptDice(Hero, Index) != Dice) { continue; }
		SetKept(Hero, Index, nullptr);
		return true;
	}
	return false;
}

// The same dice in the same order as AGloamGameMode::RollOffers.
FGloamItem GloamChart::OfferItem(const FKept& Offer, EGloamHeroClass Class)
{
	FRandomStream Rng(Offer.Dice);
	const int32 Floor = FMath::Max(1, Offer.Floor);
	EGloamRarity Rarity = GloamRules::RollRarity(Rng, Floor, 1.f + GloamRules::TideLuck(Offer.Tide));
	const EGloamRarity Least = Offer.bFirst ? EGloamRarity::Gilded : EGloamRarity::Etched;
	if (GloamRarityRank(Rarity) < GloamRarityRank(Least)) { Rarity = Least; }
	return GloamRules::RollItem(Rng, Floor + 1, Rarity, EGloamSlot::None, Class);
}

// ---------------------------------------------------------------- Repair

void GloamChart::Repair(FGloamHeroSave& Hero)
{
	using namespace GloamChartLocal;
	FGloamChart& Chart = Hero.Chart;
	Chart.Stretch = FMath::Clamp(Chart.Stretch, 0, TopStretch);
	TArray<EGloamRoad> Offers;
	for (const EGloamRoad One : Chart.Offers) { if (IsRoad(One)) { Offers.AddUnique(One); } }
	Chart.Offers = MoveTemp(Offers);
	if (!IsRoad(Chart.Road)) { Chart.Road = EGloamRoad::None; }
	if (Chart.Stretch == 0) { Chart.Offers.Reset(); Chart.Road = EGloamRoad::None; }
	else if (Chart.Offers.Num() < 2 && Chart.Road == EGloamRoad::None)
	{
		// Nothing to choose from. Laid out again at the next hatch or bell, with the same dice.
		Chart.Stretch = 0;
		Chart.Offers.Reset();
	}
	if (Chart.Road == EGloamRoad::None) { Chart.bCrossed = false; }
	for (EGloamRoad& One : Chart.Walked) { if (!IsRoad(One)) { One = EGloamRoad::None; } }

	int32 From = FMath::Clamp(Note(Hero, WalkedFrom), 0, TopStretch);
	if (Chart.Walked.Num() > MostWalked)
	{
		const int32 Off = Chart.Walked.Num() - MostWalked;
		Chart.Walked.RemoveAt(0, Off);
		From = FMath::Min(From + Off, TopStretch);
	}
	if (Chart.Walked.Num() < MostWalked) { From = 0; }  // nothing has ever been left out
	SetNote(Hero, WalkedFrom, From);

	SetNote(Hero, SeenSteps, Note(Hero, SeenSteps) & ((1 << Floors) - 1));
	SetNote(Hero, Redrawn, FMath::Clamp(Note(Hero, Redrawn), 0, TopStretch));
	if (HardestFoe(Hero) == EGloamFoeKind::Count) { SetNote(Hero, Hardest, 0); }
	const int32 GiftNow = Note(Hero, Gift);
	if (GiftNow < 0 || GiftNow / 4 > TopStretch + 1 || (GiftNow & 1) == 0) { SetNote(Hero, Gift, 0); }

	// Prizes move up, so that the first place is the only one that has to be asked.
	int32 Stretches[MostOwed] = {};
	int32 Dice[MostOwed] = {};
	int32 Count = 0;
	for (int32 Index = 0; Index < MostOwed; ++Index)
	{
		const int32 Stretch = Note(Hero, Owed(Index));
		if (Stretch <= 0 || Stretch > TopStretch) { continue; }
		Stretches[Count] = Stretch;
		Dice[Count++] = Note(Hero, OwedDice(Index));
	}
	for (int32 Index = 0; Index < MostOwed; ++Index) { SetNote(Hero, Owed(Index), Stretches[Index]); SetNote(Hero, OwedDice(Index), Dice[Index]); }

	const int32 KeepsNow = Note(Hero, Keeps);
	if (KeepsNow <= 0 || KeepsNow / 4 != Chart.Stretch) { ForgetKept(Hero); }
	for (int32 Index = 0; Index < MostKept; ++Index)
	{
		if (Note(Hero, KeptAt(Index)) < 64) { SetKept(Hero, Index, nullptr); }
	}
}

// ---------------------------------------------------------------- Words

FText GloamChart::Name(EGloamRoad Road)
{
	switch (Road)
	{
	case EGloamRoad::Gilded:  return LOCTEXT("Gilded", "The Gilded Road");
	case EGloamRoad::Still:   return LOCTEXT("Still", "Still Water");
	case EGloamRoad::Hunting: return LOCTEXT("Hunting", "The Hunting Ground");
	case EGloamRoad::Trader:  return LOCTEXT("Trader", "The Trader's Road");
	case EGloamRoad::Drowned: return LOCTEXT("Drowned", "The Drowned Road");
	default:                  return LOCTEXT("NoRoad", "No road");
	}
}

FText GloamChart::Blurb(EGloamRoad Road)
{
	switch (Road)
	{
	case EGloamRoad::Gilded:  return LOCTEXT("GildedBlurb", "Someone rich went this way and was followed by people who had noticed.");
	case EGloamRoad::Still:   return LOCTEXT("StillBlurb", "Nobody has complained about this road. Nobody has written about it either.");
	case EGloamRoad::Hunting: return LOCTEXT("HuntingBlurb", "What lives here has learned to work together. So, one hopes, have you and your nerves.");
	case EGloamRoad::Trader:  return LOCTEXT("TraderBlurb", "Lanterns on poles, wheel tracks, and a price for everything, some of them fair.");
	case EGloamRoad::Drowned: return LOCTEXT("DrownedBlurb", "It is on the chart because it was once above the water. It is not the road that moved.");
	default:                  return FText::GetEmpty();
	}
}

TArray<FText> GloamChart::Lines(const FGloamHeroSave& Hero, EGloamRoad Road)
{
	const FRules& Rules = Of(Road);
	const auto More = [](float Share) { return FText::AsNumber(FMath::RoundToInt32(FMath::Abs(Share - 1.f) * 100.f)); };
	switch (Road)
	{
	case EGloamRoad::Gilded:
		return {
			FText::Format(LOCTEXT("Gilded1", "Luck +{0}%, and one more chest on every floor"), FText::AsNumber(FMath::RoundToInt32(LuckOf(Hero, Road) * 100.f))),
			FText::Format(LOCTEXT("Gilded2", "Foes have +{0}% health and hit {1}% harder; one pack in three is led by an elite"), More(Rules.FoeHealth), More(Rules.FoeDamage)),
			OmensOn(Hero, Road, LastFloorOf(1) - 1) > 0 ? LOCTEXT("Gilded3", "An omen on every floor before the boss") : LOCTEXT("Gilded3Rest", "An omen on every floor but one") };
	case EGloamRoad::Still:
		return {
			FText::Format(LOCTEXT("Still1", "{0}% fewer foes, and no champions"), More(Rules.FoeCount)),
			LOCTEXT("Still2", "Packs wake each other only when they are close"),
			LOCTEXT("Still3", "One more hidden room on every floor") };
	case EGloamRoad::Hunting:
		return {
			FText::Format(LOCTEXT("Hunting1", "Experience +{0}%, and foes leave parts twice as often"), More(Rules.Xp)),
			LOCTEXT("Hunting2", "Every pack hunts as a group with a leader; fewer chests"),
			LOCTEXT("Hunting3", "One marked beast on every floor") };
	case EGloamRoad::Trader:
		return {
			FText::Format(LOCTEXT("Trader1", "Everything costs {0}% less, below and at the Mooring"), More(Rules.Prices)),
			LOCTEXT("Trader2", "A trader or a bench on the second and the fourth floor, the smuggler on the third"),
			LOCTEXT("Trader3", "Half as many elites") };
	case EGloamRoad::Drowned:
		return {
			FText::Format(LOCTEXT("Drowned1", "Foes are as strong as {0} floors further down, with +{1}% health"), FText::AsNumber(Rules.Deeper), More(Rules.FoeHealth)),
			LOCTEXT("Drowned2", "Every pack hunts as a group with a leader"),
			FText::Format(LOCTEXT("Drowned3", "Luck +{0}%, experience +{1}%, and one more chest on every floor"), FText::AsNumber(FMath::RoundToInt32(LuckOf(Hero, Road) * 100.f)), More(Rules.Xp)) };
	default:
		return { LOCTEXT("None1", "Floors as they come") };
	}
}

FText GloamChart::AtTheEnd(EGloamRoad Road)
{
	switch (Road)
	{
	case EGloamRoad::Gilded:  return LOCTEXT("GildedEnd", "One of three things, Gilded or better, and one token more of the boss");
	case EGloamRoad::Still:   return LOCTEXT("StillEnd", "The next stretch begins with a full gauge and one tonic more than you can carry");
	case EGloamRoad::Hunting: return LOCTEXT("HuntingEnd", "A lens of quality 2 or better, and a page about the hardest foe you met");
	case EGloamRoad::Trader:  return LOCTEXT("TraderEnd", "Marrow puts two offers aside for you until the next boss");
	case EGloamRoad::Drowned: return LOCTEXT("DrownedEnd", "One of three things, Gilded or better, a token more of the boss and a lens of quality 2 or better");
	default:                  return FText::GetEmpty();
	}
}

FName GloamChart::Icon(EGloamRoad Road)
{
	switch (Road)
	{
	case EGloamRoad::Gilded:  return FName(TEXT("T_Icon_Road_Gilded"));
	case EGloamRoad::Still:   return FName(TEXT("T_Icon_Road_Still"));
	case EGloamRoad::Hunting: return FName(TEXT("T_Icon_Road_Hunting"));
	case EGloamRoad::Trader:  return FName(TEXT("T_Icon_Road_Trader"));
	case EGloamRoad::Drowned: return FName(TEXT("T_Icon_Road_Drowned"));
	default:                  return NAME_None;
	}
}

FString GloamChart::Letter(EGloamRoad Road)
{
	switch (Road)
	{
	case EGloamRoad::Gilded:  return TEXT("G");
	case EGloamRoad::Still:   return TEXT("S");
	case EGloamRoad::Hunting: return TEXT("H");
	case EGloamRoad::Trader:  return TEXT("T");
	case EGloamRoad::Drowned: return TEXT("D");
	default:                  return TEXT("-");
	}
}

FLinearColor GloamChart::Colour(EGloamRoad Road)
{
	switch (Road)
	{
	case EGloamRoad::Gilded:  return FLinearColor(1.00f, 0.62f, 0.16f);
	case EGloamRoad::Still:   return FLinearColor(0.22f, 0.62f, 0.85f);
	case EGloamRoad::Hunting: return FLinearColor(0.85f, 0.22f, 0.14f);
	case EGloamRoad::Trader:  return FLinearColor(0.35f, 0.70f, 0.28f);
	case EGloamRoad::Drowned: return FLinearColor(0.10f, 0.42f, 0.45f);
	default:                  return FLinearColor(0.33f, 0.34f, 0.33f);
	}
}

// ---------------------------------------------------------------- With numbers only

void GloamChart::FHaul::Add(const FHaul& Other)
{
	Xp += Other.Xp;
	Items += Other.Items;
	Filings += Other.Filings;
	Minutes += Other.Minutes;
	Foes += Other.Foes;
	Elites += Other.Elites;
	Chests += Other.Chests;
	Secrets += Other.Secrets;
	Pieces += Other.Pieces;
	Good += Other.Good;
	Lenses += Other.Lenses;
	Parts += Other.Parts;
}

// The chances are those of AGloamGameMode and GloamLayouts; the minutes are what a floor takes a hero of its depth, as played.
GloamChart::FHaul GloamChart::Walk(EGloamRoad Road, int32 Stretch, int32 Seed)
{
	using namespace GloamChartLocal;
	const FRules& Rules = Of(Road);
	FHaul Out;
	FRandomStream Rng(Mix(Seed, Stretch, 0x57616C6Bu));
	Stretch = Sane(Stretch);
	constexpr float FoeCost = 1.25f;                    // of the budget, on average
	constexpr float FoeXp = 2.5f;                       // siltlings
	const auto Item = [&](int32 Floor, float Extra, EGloamRarity Least)
	{
		EGloamRarity Rarity = GloamRules::RollRarity(Rng, Floor, Rules.Luck + Extra);
		if (GloamRarityRank(Rarity) < GloamRarityRank(Least)) { Rarity = Least; }
		++Out.Pieces;
		Out.Good += GloamRarityRank(Rarity) >= GloamRarityRank(EGloamRarity::Gilded) ? 1 : 0;
		Out.Items += Worth(Rarity, Floor);
		return Worth(Rarity, Floor);
	};
	const auto Lens = [&](int32 Quality, int32 Floor) { ++Out.Lenses; Out.Items += 30.f * static_cast<float>(Quality) * (1.f + 0.05f * static_cast<float>(FMath::Min(Floor, 100))); };
	const auto Part = [&](int32 Floor) { ++Out.Parts; Out.Items += 6.f * (1.f + 0.1f * static_cast<float>(FMath::Min(Floor, 100))); };

	for (int32 Step = 1; Step <= Floors; ++Step)
	{
		const int32 Floor = (Stretch - 1) * Floors + Step;
		const float Deep = GloamRules::FoeHealthScale(Floor + Rules.Deeper) / GloamRules::FoeHealthScale(Floor);
		const float DeepXp = GloamRules::FoeXpScale(Floor + Rules.Deeper) / GloamRules::FoeXpScale(Floor);
		const float Fight = 0.35f + 0.65f * Rules.FoeHealth * Deep;                // not all of a fight is waiting for health to go down
		if (Step == Floors)
		{
			Out.Xp += 30.f * Rules.Xp * DeepXp;
			Item(Floor, 0.5f, Floor >= 50 ? EGloamRarity::Storied : (Floor >= 15 ? EGloamRarity::Moonlit : EGloamRarity::Gilded));
			for (int32 Index = 0; Index < 3; ++Index) { Item(Floor, 0.5f, EGloamRarity::Plain); }
			Lens(1, Floor);
			Out.Minutes += 1.2f + 2.4f * Fight;
			continue;
		}

		float Budget = static_cast<float>(GloamRules::FoeBudget(Floor)) * Rules.FoeCount;
		int32 Elites = 0;
		if (!Rules.bNoChampions && Floor >= 12 && Rng.FRand() < 0.4f) { Budget *= 0.88f; Elites += 3; }
		const float Chance = GloamRules::EliteTraitCount(Floor) <= 0 ? 0.f : (Rules.EliteChance > 0.f ? Rules.EliteChance : (Floor >= 15 ? 0.25f : 1.f / 6.f) * Rules.Elites);
		int32 Foes = Elites;
		while (Budget > 0.5f)
		{
			const float Pack = FMath::Min(Budget, Rng.FRandRange(4.f, 7.f));
			Budget -= Pack;
			Foes += FMath::Max(1, FMath::RoundToInt32(Pack / FoeCost));
			Elites += Rng.FRand() < Chance ? 1 : 0;
		}
		const bool bBeast = Rules.bBeast || Rng.FRand() < 0.17f;
		if (bBeast) { ++Foes; ++Elites; }
		Out.Foes += Foes;
		Out.Elites += Elites;
		Out.Xp += (static_cast<float>(Foes - Elites) + 4.f * static_cast<float>(Elites)) * FoeXp * Rules.Xp * DeepXp;
		for (int32 Index = 0; Index < Foes; ++Index)
		{
			const bool bElite = Index < Elites;
			if (bElite) { for (int32 More = Rng.RandRange(1, 2); More > 0; --More) { Item(Floor, 0.5f, EGloamRarity::Plain); } }
			else if (Rng.FRand() < 0.14f) { Item(Floor, 0.f, EGloamRarity::Plain); }
			if (bElite && Rng.FRand() < 0.14f) { Lens(1, Floor); }
			if (Rng.FRand() < 0.25f) { Out.Filings += 1.f + static_cast<float>(Floor / 5); }
			if (Rng.FRand() < (bElite ? GloamParts::FromElite : GloamParts::FromPlain) * Rules.Parts) { Part(Floor); }
		}

		const int32 Chests = FMath::Max(0, 1 + (Rng.FRand() < 0.45f ? 1 : 0) + (Floor >= 12 && Rng.FRand() < 0.6f ? 1 : 0) + (Floor >= 25 ? 1 : 0) + Rules.MoreChests);
		// A good eye finds two of three hidden rooms.
		int32 Secrets = 0;
		for (int32 Index = 1 + (Rng.FRand() < 0.5f ? 1 : 0) + (Floor >= 8 && Rng.FRand() < 0.5f ? 1 : 0) + Rules.MoreSecrets; Index > 0; --Index) { Secrets += Rng.FRand() < 0.67f ? 1 : 0; }
		for (int32 Index = 0; Index < Chests; ++Index) { Item(Floor, 0.f, EGloamRarity::Plain); Item(Floor, 0.f, EGloamRarity::Plain); }
		for (int32 Index = 0; Index < Secrets; ++Index) { Item(Floor, 0.f, EGloamRarity::Etched); Item(Floor, 0.f, EGloamRarity::Etched); }
		Out.Chests += Chests;
		Out.Secrets += Secrets;
		for (int32 Index = 0; Index < GloamParts::RegionShare(Seed + Floor, Floor, false); ++Index) { Part(Floor); }

		for (int32 Index = FMath::Clamp(25 + Floor * 5 / 4, 25, 70) * 3 / 5; Index > 0; --Index)
		{
			if (Rng.FRand() < 0.35f) { Out.Filings += 2.f + static_cast<float>(Floor / 6); }
			if (Rng.FRand() < 0.06f) { Item(Floor, 0.f, EGloamRarity::Plain); }
		}
		if (Rng.FRand() < (Rules.bBeast ? 0.9f : 0.75f))
		{
			Out.Filings += 4.f * static_cast<float>(2 + Floor / 2);
			Out.Xp += 6.f;
			Item(Floor, 0.f, EGloamRarity::Etched);
		}

		float Minutes = 1.9f + 0.075f * static_cast<float>(Foes) * Fight * (Rules.bAllGroups ? 1.10f : 1.f) + 0.28f * static_cast<float>(Elites) * Fight;
		Minutes += 0.12f * static_cast<float>(Chests) + 0.22f * static_cast<float>(Secrets);
		if (Rules.Omens > 0) { Minutes *= 1.03f; }
		if (Rules.FoeDamage > 1.f) { Minutes *= 1.f + 0.3f * (Rules.FoeDamage - 1.f); }
		if (Rules.bTrader && Step % 2 == 0) { Minutes += 0.4f; Item(Floor, 0.5f, EGloamRarity::Etched); }      // the one thing that was worth stopping for
		if (Rules.bCart && Step == 3) { Minutes += 0.7f; Item(Floor, 0.5f, EGloamRarity::Etched); Item(Floor, 0.5f, EGloamRarity::Etched); }
		Out.Minutes += Minutes;
	}

	// Seven in ten filings go over a counter. Lower prices leave the rest of them in the purse.
	if (Rules.Prices < 1.f) { Out.Filings *= 1.f + 0.7f * (1.f / Rules.Prices - 1.f); }

	const int32 End = LastFloorOf(Stretch) + 1;
	switch (Road)
	{
	case EGloamRoad::Gilded:
	case EGloamRoad::Drowned:
	{
		float Best = 0.f;
		for (int32 Index = 0; Index < PrizeChoices; ++Index)
		{
			EGloamRarity Rarity = GloamRules::RollRarity(Rng, End, 0.5f);
			if (GloamRarityRank(Rarity) < GloamRarityRank(EGloamRarity::Gilded)) { Rarity = EGloamRarity::Gilded; }
			Best = FMath::Max(Best, Worth(Rarity, End));
		}
		Out.Items += Best;
		++Out.Pieces;
		++Out.Good;
		Part(End);
		if (Road == EGloamRoad::Drowned) { Lens(2, End); }
		break;
	}
	case EGloamRoad::Still:
		Out.Minutes -= 0.6f;                            // a tonic is a retreat that does not happen
		break;
	case EGloamRoad::Hunting:
		Lens(2, End);
		break;
	case EGloamRoad::Trader:
		// Two that would have been gone. They still have to be paid, so only what the choice is worth counts.
		Out.Items += Worth(EGloamRarity::Gilded, End);
		break;
	default:
		break;
	}
	return Out;
}

GloamChart::FHaul GloamChart::Average(EGloamRoad Road, int32 Stretch, int32 Seeds)
{
	FHaul Sum;
	Seeds = FMath::Clamp(Seeds, 1, 4000);
	for (int32 Seed = 1; Seed <= Seeds; ++Seed) { Sum.Add(Walk(Road, Stretch, Seed * 7919)); }
	const float Share = 1.f / static_cast<float>(Seeds);
	Sum.Xp *= Share;
	Sum.Items *= Share;
	Sum.Filings *= Share;
	Sum.Minutes *= Share;
	for (int32* One : { &Sum.Foes, &Sum.Elites, &Sum.Chests, &Sum.Secrets, &Sum.Pieces, &Sum.Good, &Sum.Lenses, &Sum.Parts })
	{
		*One = FMath::RoundToInt32(static_cast<float>(*One) * Share);
	}
	return Sum;
}

float GloamChart::WorthPerMinute(const FHaul& Haul, const FHaul& Plain)
{
	const auto Share = [](float Mine, float Theirs) { return Theirs > 0.f ? Mine / Theirs : 1.f; };
	const float Sum = 0.40f * Share(Haul.Xp, Plain.Xp) + 0.35f * Share(Haul.Items, Plain.Items) + 0.25f * Share(Haul.Filings, Plain.Filings);
	return Sum / FMath::Max(0.01f, Share(Haul.Minutes, Plain.Minutes));
}

#undef LOCTEXT_NAMESPACE
