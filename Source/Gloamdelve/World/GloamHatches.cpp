#include "World/GloamHatches.h"
#include "Rules/GloamAtlas.h"
#include "Rules/GloamTrades.h"

#include "GloamLayout.h"
#include "GloamLayoutShapes4.h"
#include "GloamRules.h"
#include "Math/RandomStream.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamSeen.h"
#include "World/GloamForecast.h"
#include "World/GloamPasts.h"
#include "World/GloamRoadPick.h"

// Set this to 1 in the same change in which GloamLayouts::Make learns the shapes of round five. The plate has to ask the same
// question as the floor; the test TruePlates fails when one of them does not.
#ifndef GLOAM_HATCHES_SHAPES5
#define GLOAM_HATCHES_SHAPES5 1
#endif
#if GLOAM_HATCHES_SHAPES5
#include "GloamLayoutShapes5.h"
#endif

#define LOCTEXT_NAMESPACE "GloamHatches"

const FName GloamHatches::Quiet(TEXT("Quiet"));
const FName GloamHatches::Rough(TEXT("Rough"));
const FName GloamHatches::Cruel(TEXT("Cruel"));

const FName GloamHatches::GainChest(TEXT("Chest"));
const FName GloamHatches::GainRoom(TEXT("Room"));
const FName GloamHatches::GainLens(TEXT("Lens"));
const FName GloamHatches::GainParts(TEXT("Parts"));
const FName GloamHatches::GainFilings(TEXT("Filings"));
const FName GloamHatches::GainTonic(TEXT("Tonic"));
const FName GloamHatches::GainXp(TEXT("Xp"));
const FName GloamHatches::GainTrader(TEXT("Trader"));

namespace GloamHatchesLocal
{
	using namespace GloamHatches;

	constexpr float QuietFoes = 0.8f;
	constexpr float CruelFoes = 1.25f;

	int32 NumberFrom(uint32 Dice, int32 Index)
	{
		const int32 Number = static_cast<int32>(HashCombine(Dice, static_cast<uint32>(Index) * 7919u + 1u));
		return Number != 0 ? Number : 1;                // 0 means no number everywhere in this game
	}

	// The hero has gone on: what was due on the last floor and found its place there no longer waits.
	void Onward(FGloamWaysSave& Ways)
	{
		if (Ways.Waiting.Num() == 0 || Ways.Walked.Num() == 0) { return; }
		const FGloamWayDown Last = Ways.Walked.Last();
		Ways.Waiting = GloamFloorMenu::Deal(Last.Floor, Last.Seed, Ways.Waiting).Waiting;
	}

	// Goes into the faces a hero remembers: never change one.
	FString RegionWord(EGloamBiome Biome)
	{
		static const TCHAR* const Words[] = { TEXT("DrownedHalls"), TEXT("KelpGardens"), TEXT("BoilerDeeps"), TEXT("GlassReef"), TEXT("StarVault"),
			TEXT("InkArchive"), TEXT("FrostedPumps"), TEXT("Town"), TEXT("Maw"), TEXT("Salt"), TEXT("Rootwell") };
		static_assert(UE_ARRAY_COUNT(Words) == GloamAtlas::OldRegions, "Preserve old face IDs");
		if (const GloamAtlas::FLand* Land = GloamAtlas::Find(Biome)) { return Land->Key; }
		return GloamIndex(Biome) < GloamAtlas::OldRegions ? FString(Words[GloamIndex(Biome)]) : FString();
	}

	// The same shape, or two floors of which one half is the same: the Hive with the River, and the River alone.
	bool SharesShape(FName A, FName B)
	{
		if (A == B) { return true; }
		const FString One = A.ToString();
		const FString Two = B.ToString();
		if (!One.Contains(TEXT("+")) && !Two.Contains(TEXT("+"))) { return false; }
		FString OneFirst = One, OneSecond = One, TwoFirst = Two, TwoSecond = Two;
		One.Split(TEXT("+"), &OneFirst, &OneSecond);
		Two.Split(TEXT("+"), &TwoFirst, &TwoSecond);
		return OneFirst == TwoFirst || OneFirst == TwoSecond || OneSecond == TwoFirst || OneSecond == TwoSecond;
	}

	bool IsBossFloor(int32 Floor) { return Floor % GloamConst::BossEvery == 0; }

	template <typename T>
	void Shuffle(TArray<T>& List, FRandomStream& Rng)
	{
		for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Rng.RandHelper(Index + 1)); }
	}
}

// ---------------------------------------------------------------- Danger and gain

const TArray<GloamHatches::FDanger>& GloamHatches::Dangers()
{
	using namespace GloamHatchesLocal;
	static const TArray<FDanger> List =
	{
		{ Quiet, LOCTEXT("Quiet", "Quiet"), LOCTEXT("QuietLine", "A fifth fewer foes. No more luck than usual"), QuietFoes, 0.f, false, FLinearColor(0.42f, 0.78f, 0.80f), 1 },
		{ Rough, LOCTEXT("Rough", "Rough"), LOCTEXT("RoughLine", "As many foes as ever. A little more luck"), 1.f, 0.10f, false, FLinearColor(0.95f, 0.70f, 0.32f), 2 },
		{ Cruel, LOCTEXT("Cruel", "Cruel"), LOCTEXT("CruelLine", "A quarter more foes, much more luck. The last chest holds gilded work"), CruelFoes, 0.35f, true, FLinearColor(0.95f, 0.36f, 0.28f), 3 },
	};
	return List;
}

const GloamHatches::FDanger& GloamHatches::DangerOf(FName Id)
{
	static const FDanger Usual;
	const FDanger* Row = Id.IsNone() ? nullptr : Dangers().FindByPredicate([Id](const FDanger& One) { return One.Id == Id; });
	return Row ? *Row : Usual;
}

const TArray<GloamHatches::FGain>& GloamHatches::Gains()
{
	static const TArray<FGain> List =
	{
		{ GainChest,   LOCTEXT("Chest", "One chest more"),                                     TEXT("T_Bounty_OpenChests"),   1.4f },
		{ GainRoom,    LOCTEXT("Room", "One more hidden room"),                                TEXT("T_Contract_FindSecrets"),  1.0f },
		{ GainLens,    LOCTEXT("Lens", "A lens in the last chest"),                            TEXT("T_Tab_Lenses"),    1.0f },
		{ GainParts,   LOCTEXT("Parts", "Three times {0} in the last chest"),                  TEXT("T_Tab_Bench"),    1.0f },
		{ GainFilings, LOCTEXT("Filings", "Half as many filings again"),                       TEXT("T_Tab_Trader"), 1.0f },
		{ GainTonic,   LOCTEXT("Tonic", "Somebody left a tonic at the foot of the ladder"),    TEXT("T_Item_CordedVial"),   0.8f },
		{ GainXp,      LOCTEXT("Xp", "A tenth more experience"),                               TEXT("T_Stat_Ranks"),      1.0f },
		{ GainTrader,  LOCTEXT("Trader", "A trader has tied up below"),                        TEXT("T_Icon_Road_Trader"),  0.8f },
	};
	return List;
}

const GloamHatches::FGain* GloamHatches::GainOf(FName Id)
{
	return Id.IsNone() ? nullptr : Gains().FindByPredicate([Id](const FGain& One) { return One.Id == Id; });
}

FText GloamHatches::GainLine(FName Id, EGloamBiome Biome)
{
	const FGain* Row = GainOf(Id);
	return !Row ? FText::GetEmpty() : Id == GainParts ? FText::Format(Row->Line, GloamParts::Name(GloamParts::OfRegion(Biome))) : Row->Line;
}

// ---------------------------------------------------------------- Reading a number

EGloamFloorStyle GloamHatches::StyleOf(int32 Floor, int32 Seed)
{
	return GloamForecast::StyleOf(Seed, Floor);         // the one AGloamGameMode::MakeFloor asks
}

FName GloamHatches::ShapeName(EGloamFloorStyle Style, EGloamShape4 Shape)
{
	switch (Shape)
	{
	case EGloamShape4::LongCut: return TEXT("LongCut");
	case EGloamShape4::Quarter: return TEXT("Quarter");
	default: break;
	}
	switch (Style)
	{
	case EGloamFloorStyle::Galleries: return TEXT("Galleries");
	case EGloamFloorStyle::SiltCaves: return TEXT("SiltCaves");
	case EGloamFloorStyle::Causeways: return TEXT("Causeways");
	case EGloamFloorStyle::Hive:      return TEXT("Hive");
	case EGloamFloorStyle::Arena:     return TEXT("Arena");
	default:                          return TEXT("Rings");
	}
}

FName GloamHatches::ShapeOf(int32 Floor, int32 Seed, EGloamBiome Biome)
{
	const EGloamFloorStyle Style = StyleOf(Floor, Seed);
#if GLOAM_HATCHES_SHAPES5
	const FGloamFaces Faces = GloamShapes5::FacesFor(Seed, Style, Floor, Biome);
	if (Faces.First != EGloamShape5::None)
	{
		const FString Word = Faces.Second == EGloamShape5::None ? FString(GloamShapes5::ShapeName(Faces.First))
			: FString::Printf(TEXT("%s+%s"), GloamShapes5::ShapeName(Faces.First), GloamShapes5::ShapeName(Faces.Second));
		return FName(*Word);
	}
#endif
	return ShapeName(Style, GloamShapes4::ShapeFor(Seed, Style, Biome));
}

FText GloamHatches::ShapeLine(FName Shape)
{
#if GLOAM_HATCHES_SHAPES5
	FString Word = Shape.ToString(), Rest;
	Shape.ToString().Split(TEXT("+"), &Word, &Rest);
	auto Named = [](const FString& One)
	{
		for (int32 Index = 1; Index < static_cast<int32>(EGloamShape5::Count); ++Index)
		{
			if (One.Equals(GloamShapes5::ShapeName(static_cast<EGloamShape5>(Index)), ESearchCase::IgnoreCase)) { return static_cast<EGloamShape5>(Index); }
		}
		return EGloamShape5::None;
	};
	FGloamShapeNotes Notes;
	Notes.First = Named(Word);
	Notes.Second = Named(Rest);
	if (Notes.First != EGloamShape5::None) { return GloamShapes5::LineOf(Notes); }
#endif
	struct FLine { FName Id; FText Line; };
	static const TArray<FLine> Lines =
	{
		{ TEXT("Rings"),     LOCTEXT("ShapeRings", "The Ring Walks") },
		{ TEXT("Galleries"), LOCTEXT("ShapeGalleries", "The Long Galleries") },
		{ TEXT("SiltCaves"), LOCTEXT("ShapeCaves", "The Silt Caves") },
		{ TEXT("Causeways"), LOCTEXT("ShapeCauseways", "The Causeways") },
		{ TEXT("Hive"),      LOCTEXT("ShapeHive", "The Hive") },
		{ TEXT("LongCut"),   LOCTEXT("ShapeLongCut", "The Long Cut") },
		{ TEXT("Quarter"),   LOCTEXT("ShapeQuarter", "The Quarter") },
		{ TEXT("Arena"),     LOCTEXT("ShapeArena", "Something large is awake below") },
	};
	const FLine* Row = Lines.FindByPredicate([Shape](const FLine& One) { return One.Id == Shape; });
	return Row ? Row->Line : FText::GetEmpty();
}

FGloamWayDown GloamHatches::Read(int32 Floor, int32 Seed, EGloamBiome Biome)
{
	FGloamWayDown Out;
	Out.Floor = Floor;
	Out.Seed = Seed;
	Out.Shape = ShapeOf(Floor, Seed, Biome);
	Out.Condition = GloamConditions::Pick(Biome, Floor, Seed);
	Out.Past = GloamPasts::Pick(Floor, Seed);
	return Out;
}

int32 GloamHatches::Repeats(const FGloamWaysSave& Ways, EGloamBiome Biome, const FGloamWayDown& Way, const TArray<FGloamWayDown>& Beside)
{
	int32 Sum = 0;
	const int32 Last = Ways.Walked.Num() - 1;
	for (int32 Back = 0; Back <= FMath::Min(Last, GloamPasts::Fresh); ++Back)
	{
		const FGloamWayDown& Before = Ways.Walked[Last - Back];
		if (Back < 3 && GloamHatchesLocal::SharesShape(Before.Shape, Way.Shape)) { Sum += Back == 0 ? 1000 : Back == 1 ? 300 : 40; }
		if (Back < GloamPasts::Fresh && !Way.Past.IsNone() && Before.Past == Way.Past) { Sum += 1000; }
	}
	// The state in which the hero saw this region last, and the one of the floor before in any case.
	if (Last >= 0 && Ways.Walked[Last].Condition == Way.Condition) { Sum += Bearable; }
	else
	{
		for (int32 Index = Last; Index >= 0; --Index)
		{
			const GloamConditions::FRow* Row = GloamConditions::Find(Ways.Walked[Index].Condition);
			if (!Row || Row->Biome != Biome) { continue; }
			if (Row->Id == Way.Condition) { Sum += Bearable; }
			break;
		}
	}
	// The same foes at the front twice in a row make two floors feel like one.
	if (Last >= 0 && !Way.Past.IsNone())
	{
		const auto Now = GloamPasts::Leans(Way.Past, Biome, Way.Floor);
		const auto Then = GloamPasts::Leans(Ways.Walked[Last].Past, Biome, Way.Floor);
		for (const EGloamFoeKind Kind : Now) { if (Then.Contains(Kind)) { Sum += 50; } }
	}
	if (GloamWays::HasFace(Ways, GloamWays::FaceOf(GloamHatchesLocal::RegionWord(Biome), Way))) { Sum += 2000; }
	for (const FGloamWayDown& Other : Beside)
	{
		if (GloamHatchesLocal::SharesShape(Other.Shape, Way.Shape)) { Sum += 80; }
		if (Other.Past == Way.Past && !Way.Past.IsNone()) { Sum += 200; }
		if (Other.Condition == Way.Condition) { Sum += 45; }
	}
	return Sum;
}

int32 GloamHatches::LeastRepeated(const FGloamHeroSave& Hero, EGloamBiome Biome, int32 Floor, uint32 Dice, const TArray<FGloamWayDown>& Beside)
{
	const GloamForecast::FAsk Ask = GloamForecast::Of(Hero, Floor, GloamChart::RoadAt(Hero, Floor));
	int32 Best = GloamHatchesLocal::NumberFrom(Dice, 0);
	int32 Least = MAX_int32;
	for (int32 Index = 0; Index < Numbers && Least > 0; ++Index)
	{
		const int32 Seed = GloamHatchesLocal::NumberFrom(Dice, Index);
		int32 Sum = Repeats(Hero.Ways, Biome, Read(Floor, Seed, Biome), Beside);
		if (Sum >= Least) { continue; }
		// What the list of the ways does not know stands in the book: an event of the last four floors weighs as much as a state.
		GloamSeen::FFacts Facts;
		GloamForecast::Read(Seed, Ask, Facts);
		const GloamSeen::FScore Score = GloamSeen::Look(Hero.Seen, Facts);
		Sum += FMath::RoundToInt32(Score.Sum * 90.f + Score.Soft * 4.f);
		if (Sum < Least) { Least = Sum; Best = Seed; }
	}
	return Best;
}

// ---------------------------------------------------------------- The choice

int32 GloamHatches::HowMany(int32 Floor, int32 Seed, int32 More)
{
	// One hatch leads to a boss and one leads on from it: there is nothing to choose.
	if (Floor < FromFloor || GloamHatchesLocal::IsBossFloor(Floor) || GloamHatchesLocal::IsBossFloor(Floor + 1)) { return 1; }
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x54485245u)));
	Rng.FRand();
	return FMath::Min(3, (Rng.FRand() < ThreeShare ? 3 : 2) + More);
}

namespace GloamHatchesLocal
{
	// At low water two rooms lie open that would be hidden. Where rock is scarce there is none left for one more, so that state
	// and that gain never stand on one plate.
	bool TakesTheRock(const FGloamWayDown& Way)
	{
		const GloamConditions::FRow* Row = GloamConditions::Find(Way.Condition);
		return Row && Row->BareRooms > 0;
	}
}

TArray<GloamHatches::FPlate> GloamHatches::Offer(const FGloamHeroSave& Hero, int32 Floor, int32 Seed)
{
	using namespace GloamHatchesLocal;
	TArray<FPlate> Out;
	const int32 Many = HowMany(Floor, Seed, GloamTrades::MoreHatches(Hero.Trades));
	if (Many < 2) { return Out; }
	const int32 Next = Floor + 1;
	const EGloamBiome Biome = GloamChart::BiomeAt(Hero, Next);

	// What was offered is what comes.
	if (Hero.Ways.OfferedAt == Seed && Hero.Ways.Offered.Num() == Many && Hero.Ways.Offered[0].Floor == Next)
	{
		for (const FGloamWayDown& Way : Hero.Ways.Offered) { Out.Add({ Way, Biome }); }
		return Out;
	}

	TArray<FGloamWayDown> Beside;
	for (int32 Index = 0; Index < Many; ++Index)
	{
		const uint32 Dice = HashCombine(HashCombine(static_cast<uint32>(Seed), 0x504C4154u), static_cast<uint32>(Index));
		FPlate& Plate = Out.AddDefaulted_GetRef();
		Plate.Biome = Biome;
		const int32 Planned = Index == 0 ? GloamRoadPick::PlannedFloor(Hero, Next, GloamChart::RoadAt(Hero, Next)) : 0;
		if (Planned != 0) { Plate.Way = Read(Next, Planned, Biome); }
		if (Planned == 0 || Repeats(Hero.Ways, Biome, Plate.Way, Beside) >= Bearable) { Plate.Way = Read(Next, LeastRepeated(Hero, Biome, Next, Dice, Beside), Biome); }
		Beside.Add(Plate.Way);
	}

	// Danger and gain are not read from the number: they are dealt out, so that no two hatches of a floor have the same.
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x44414E47u)));
	TArray<FName> Words = { Quiet, Rough, Cruel };
	Shuffle(Words, Rng);
	TArray<FGain> Left = Gains();
	for (int32 Index = 0; Index < Many; ++Index)
	{
		Out[Index].Way.Danger = Words[Index];
		auto WeightOf = [&](const FGain& One) { return One.Id == GainRoom && TakesTheRock(Out[Index].Way) ? 0.f : One.Weight; };
		float Sum = 0.f;
		for (const FGain& One : Left) { Sum += WeightOf(One); }
		float Roll = Rng.FRand() * Sum;
		int32 Pick = INDEX_NONE;
		for (int32 At = 0; At < Left.Num(); ++At)
		{
			const float Weight = WeightOf(Left[At]);
			if (Weight <= 0.f) { continue; }
			Pick = At;
			Roll -= Weight;
			if (Roll <= 0.f) { break; }
		}
		Out[Index].Way.Gain = Left[Pick].Id;
		Left.RemoveAt(Pick);
	}
	return Out;
}

GloamHatches::FPlate GloamHatches::Under(const FPlate& Plate, const FGloamHeroSave& Hero, EGloamRoad Road)
{
	FPlate Out;
	Out.Biome = GloamChart::BiomeOf(Hero, Plate.Way.Floor, Road);
	Out.Way = Read(Plate.Way.Floor, Plate.Way.Seed, Out.Biome);
	Out.Way.Danger = Plate.Way.Danger;
	Out.Way.Gain = Plate.Way.Gain == GainRoom && GloamHatchesLocal::TakesTheRock(Out.Way) ? GainChest : Plate.Way.Gain;
	return Out;
}

// ---------------------------------------------------------------- The saved hero

bool GloamHatches::Take(FGloamHeroSave& Hero, const FPlate& Plate)
{
	if (!Plate.Way.IsValid()) { return false; }
	Hero.Ways.Next = Plate.Way;
	Hero.Ways.Next.Visit = 0;
	++Hero.Ways.Picked;
	return true;
}

GloamFloorMenu::FMenu GloamHatches::MenuOf(const FGloamHeroSave& Hero, int32 Floor, int32 Seed) { return GloamFloorMenu::Deal(Floor, Seed, Hero.Ways.Waiting); }

namespace GloamHatchesLocal
{
	// The plates of this floor, chosen once.
	void LayPlates(FGloamHeroSave& Hero)
	{
		FGloamWaysSave& Ways = Hero.Ways;
		Ways.Offered.Reset();
		Ways.PlatesRead = 0;
		const TArray<FPlate> Plates = Offer(Hero, Ways.Next.Floor, Ways.Next.Seed);
		for (const FPlate& Plate : Plates) { Ways.Offered.Add(Plate.Way); }
		Ways.OfferedAt = Plates.Num() > 0 ? Ways.Next.Seed : 0;
	}
}

bool GloamHatches::Settle(FGloamHeroSave& Hero, int32 Floor, EGloamEvent Wanted)
{
	using namespace GloamHatchesLocal;
	FGloamWaysSave& Ways = Hero.Ways;
	const EGloamBiome Biome = GloamChart::BiomeAt(Hero, Floor);
	const int32 Visit = FMath::Max(1, Hero.FloorVisits);
	// The same dice as before there were plates: they hang on the hero, the floor and the count of floors.
	const uint32 Dice = HashCombine(HashCombine(static_cast<uint32>(Hero.HeroSeed), static_cast<uint32>(Floor)), static_cast<uint32>(Visit));

	if (Ways.Next.Floor == Floor && Ways.Next.IsValid())
	{
		// Another road or a changed table: a state that this region does not know is read again.
		const GloamConditions::FRow* Row = GloamConditions::Find(Ways.Next.Condition);
		if (Row && Row->Biome != Biome) { Ways.Next.Condition = GloamConditions::Pick(Biome, Floor, Ways.Next.Seed); }
		if (Ways.Next.Visit == 0)
		{
			Ways.Next.Visit = Visit;
			Onward(Ways);
			GloamWays::Remember(Ways, RegionWord(Biome), Ways.Next);
			// Whichever hatch it was: the road does not send him to this floor a second time.
			GloamRoadPick::Strike(Hero, Floor, GloamChart::RoadAt(Hero, Floor));
			LayPlates(Hero);
			return true;
		}
		// The very same visit: a floor that was kept while the game was closed is made again as it was.
		if (Ways.Next.Visit == Visit) { return false; }
		// Been there: the same place with other rooms, as after every fall. It is no new floor for the memory.
		Ways.Next.Visit = Visit;
		Ways.Next.Found = 0;
		Ways.Next.Seed = NumberFrom(Dice, 0);
		for (int32 Index = 0; Index < Numbers; ++Index)
		{
			const int32 Seed = NumberFrom(Dice, Index);
			if (ShapeOf(Floor, Seed, Biome) == Ways.Next.Shape) { Ways.Next.Seed = Seed; break; }
		}
		Ways.Next.Shape = ShapeOf(Floor, Ways.Next.Seed, Biome);
		// The list keeps one entry for the place, and its number is that of the rooms that stand now: Onward asks by it which extras
		// this floor had, and MenuOf has told the floor by the same one.
		if (Ways.Walked.Num() > 0 && Ways.Walked.Last().Floor == Floor)
		{
			Ways.Walked.Last().Seed = Ways.Next.Seed;
			Ways.Walked.Last().Shape = Ways.Next.Shape;
			Ways.Walked.Last().Visit = Visit;
		}
		LayPlates(Hero);
		return true;
	}

	// No plate led here. The road has a number for the floor, or the book finds one; when that repeats what must not be, another.
	const int32 Told = GloamRoadPick::TakeFloor(Hero, GloamForecast::Of(Hero, Floor, GloamChart::RoadAt(Hero, Floor), Wanted));
	Ways.Next = Read(Floor, Told, Biome);
	if (Repeats(Ways, Biome, Ways.Next, {}) >= Bearable) { Ways.Next = Read(Floor, LeastRepeated(Hero, Biome, Floor, Dice, {}), Biome); }
	Ways.Next.Visit = Visit;
	Onward(Ways);
	GloamWays::Remember(Ways, RegionWord(Biome), Ways.Next);
	LayPlates(Hero);
	return true;
}

// ---------------------------------------------------------------- What they do

float GloamHatches::FoeCount(const FGloamFloorInfo& Info, float Before)
{
	if (Info.Way.Danger == Quiet) { return FMath::Min(Before, 1.f) * GloamHatchesLocal::QuietFoes; }
	return Before * DangerOf(Info.Way.Danger).Foes;
}

float GloamHatches::FoeTaste(const FGloamFloorInfo& Info, EGloamFoeKind Kind)
{
	return GloamConditions::FoeTaste(Info.Way.Condition, Kind) * GloamPasts::FoeTaste(Info.Way.Past, Info.Biome, Info.Floor, Kind);
}

float GloamHatches::Luck(const FGloamFloorInfo& Info) { return DangerOf(Info.Way.Danger).Luck; }
float GloamHatches::Filings(const FGloamFloorInfo& Info) { return Info.Way.Gain == GainFilings ? FilingsMore : 1.f; }
float GloamHatches::Xp(const FGloamFloorInfo& Info) { return Info.Way.Gain == GainXp ? XpMore : 1.f; }

EGloamEvent GloamHatches::EventFor(const FGloamFloorInfo& Info, const FGloamLayout& Layout, EGloamEvent Before)
{
	if (Info.Way.Gain != GainTrader || Info.bBossFloor || Layout.EventCell.X < 0) { return Before; }
	return Before == EGloamEvent::Smuggler ? Before : EGloamEvent::TraderBarge;      // the cart of the Trader's Road is a trader too
}

EGloamRarity GloamHatches::LeastIn(const FGloamFloorInfo& Info, const FGloamLayout& Layout, const FIntPoint& Chest)
{
	return DangerOf(Info.Way.Danger).bGilded && Chest == Layout.Ways.LastChest ? EGloamRarity::Gilded : EGloamRarity::Plain;
}

// ---------------------------------------------------------------- Words

FText GloamHatches::Whither(const FVector& From, const FVector& To)
{
	// The camera looks along the diagonal between +X and +Y, so that is up on the screen, and +Y without X is right.
	const double Up = (To.X - From.X) + (To.Y - From.Y);
	const double Right = (To.Y - From.Y) - (To.X - From.X);
	const bool bUp = FMath::Abs(Up) > FMath::Abs(Right) * 0.42;
	const bool bSide = FMath::Abs(Right) > FMath::Abs(Up) * 0.42;
	FText Way;
	if (bUp && bSide)
	{
		Way = Up > 0.0 ? (Right > 0.0 ? LOCTEXT("UpRight", "up and to the right") : LOCTEXT("UpLeft", "up and to the left"))
			: (Right > 0.0 ? LOCTEXT("DownRight", "down and to the right") : LOCTEXT("DownLeft", "down and to the left"));
	}
	else if (bUp) { Way = Up > 0.0 ? LOCTEXT("Up", "straight up") : LOCTEXT("Down", "straight down"); }
	else { Way = Right > 0.0 ? LOCTEXT("Right", "to the right") : LOCTEXT("Left", "to the left"); }
	const double Cells = FVector::Dist2D(From, To) / GloamConst::CellSize;
	const FText Far = Cells < 13.0 ? LOCTEXT("Near", "not far") : Cells < 22.0 ? LOCTEXT("Middling", "a fair walk") : LOCTEXT("Far", "a long way");
	return FText::Format(LOCTEXT("Whither", "{0}, {1}"), Way, Far);
}

FString GloamHatches::Report(const FGloamWaysSave& Ways)
{
	auto Line = [](const FGloamWayDown& Way)
	{
		return FString::Printf(TEXT("floor %d, number %d, visit %d: %s, state %s, past %s, danger %s, gain %s\n"), Way.Floor, Way.Seed, Way.Visit, *Way.Shape.ToString(),
			*Way.Condition.ToString(), *Way.Past.ToString(), *Way.Danger.ToString(), *Way.Gain.ToString());
	};
	FString Out = TEXT("now: ") + Line(Ways.Next);
	for (const FGloamWayDown& Way : Ways.Walked) { Out += TEXT("  ") + Line(Way); }
	Out += FString::Printf(TEXT("%d faces remembered, %d extras waiting, %d hatches chosen\n"), Ways.Faces.Num(), Ways.Waiting.Num(), Ways.Picked);
	return Out;
}

#undef LOCTEXT_NAMESPACE
