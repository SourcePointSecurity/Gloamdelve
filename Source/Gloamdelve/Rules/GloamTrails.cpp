#include "GloamTrails.h"
#include "Rules/GloamAtlas.h"

#include "World/GloamLayout.h"
#include "Math/RandomStream.h"

#define LOCTEXT_NAMESPACE "GloamTrails"

namespace GloamTrailsLocal
{
	constexpr FGloamBiomeMask In(EGloamBiome A) { return FGloamBiomeMask::Bit(A); }
	template <typename... T> constexpr FGloamBiomeMask In(EGloamBiome A, T... More) { return In(A) | In(More...); }
	constexpr FGloamBiomeMask Everywhere = FGloamBiomeMask::Full();
	// The two regions of round five, by their numbers: these rules are also built beside the types of round four.
	constexpr uint32 Salt = 1u << 9;
	constexpr uint32 Rootwell = 1u << 10;
	constexpr int32 LeastWay = 5;                       // steps from one mark to the next
	constexpr int32 MostWay = 16;

	TArray<int32> StepsFrom(const FGloamLayout& Layout, const FIntPoint& From)
	{
		TArray<int32> Out;
		Out.Init(INDEX_NONE, Layout.Width * Layout.Height);
		if (!Layout.IsOpen(From)) { return Out; }
		TArray<FIntPoint> Line;
		Line.Add(From);
		Out[From.Y * Layout.Width + From.X] = 0;
		for (int32 At = 0; At < Line.Num(); ++At)
		{
			const FIntPoint Here = Line[At];
			for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) })
			{
				const FIntPoint Next = Here + Way;
				if (!Layout.IsOpen(Next) || Out[Next.Y * Layout.Width + Next.X] != INDEX_NONE) { continue; }
				Out[Next.Y * Layout.Width + Next.X] = Out[Here.Y * Layout.Width + Here.X] + 1;
				Line.Add(Next);
			}
		}
		return Out;
	}
}

bool GloamTrails::IsDue(int32 HeroSeed, int32 Floor, bool bBoss)
{
	if (bBoss || Floor < FromFloor) { return false; }
	return FRandomStream(static_cast<int32>(HashCombine(HashCombine(static_cast<uint32>(HeroSeed), 0x7A11u), static_cast<uint32>(Floor)))).FRand() < Share;
}

bool GloamTrails::Fits(ERule Rule, const FFacts& Facts)
{
	switch (Rule)
	{
	case ERule::Dark:    return Facts.bDark;
	case ERule::Flooded: return Facts.bFlooded;
	case ERule::Crowded: return Facts.bCrowded;
	case ERule::Cold:    return GloamAtlas::Belongs(static_cast<EGloamBiome>(Facts.Biome), EGloamBiome::FrostedPumps);
	case ERule::Deep:    return Facts.Floor >= 25;
	default:             return true;
	}
}

// ---------------------------------------------------------------- Ten beasts

const TArray<GloamTrails::FBeast>& GloamTrails::Beasts()
{
	using namespace GloamTrailsLocal;
	using B = EGloamBiome;
	using K = EGloamFoeKind;
	static const TArray<FBeast> Table =
	{
		// Five that ask for nothing: every region has one of them.
		{ TEXT("TallowHart"), LOCTEXT("TallowHart", "The Tallow Hart"), LOCTEXT("TallowHartH", "It licks lamps. Where it has been, the light is out."), LOCTEXT("TallowHartP", "Tallow hide"),
			K::RustBoar, ERule::Any, In(B::DrownedHalls, B::Town) | Rootwell, FLinearColor(1.f, 0.78f, 0.42f), 2.4f,
			{ { LOCTEXT("TH1r", "Past a lamp that has gone out"), LOCTEXT("TH1w", "Past a lamp that burns") },
			  { LOCTEXT("TH2r", "Tongue marks on cold brass"), LOCTEXT("TH2w", "Warm wax, not touched") },
			  { LOCTEXT("TH3r", "Into the dark side passage"), LOCTEXT("TH3w", "Along the bright gallery") },
			  { LOCTEXT("TH4r", "A bracket bent downward, black"), LOCTEXT("TH4w", "A bracket with its flame still on") } } },
		{ TEXT("PaperAdder"), LOCTEXT("PaperAdder", "The Paper Adder"), LOCTEXT("PaperAdderH", "It hates the wet. It would rather climb than cross a puddle."), LOCTEXT("PaperAdderP", "Folded skin"),
			K::GutterEel, ERule::Any, In(B::InkArchive, B::BoilerDeeps), FLinearColor(0.95f, 0.92f, 0.80f), 2.f,
			{ { LOCTEXT("PA1r", "Over the dry pipes"), LOCTEXT("PA1w", "Through the puddle") },
			  { LOCTEXT("PA2r", "A crease in the dust on a shelf"), LOCTEXT("PA2w", "A ripple in the gutter") },
			  { LOCTEXT("PA3r", "Up, across the crates"), LOCTEXT("PA3w", "Down, where it drips") },
			  { LOCTEXT("PA4r", "Dry scales on a ledge"), LOCTEXT("PA4w", "Wet scales on the floor") } } },
		{ TEXT("BellBackCrab"), LOCTEXT("BellBackCrab", "The Bell-Backed Crab"), LOCTEXT("BellBackCrabH", "It walks sideways and only to the left. It scrapes along one wall."), LOCTEXT("BellBackCrabP", "Ringing shell"),
			K::LanternCrab, ERule::Any, In(B::GlassReef, B::KelpGardens) | Salt, FLinearColor(0.95f, 0.62f, 0.25f), 2.8f,
			{ { LOCTEXT("BB1r", "Scratches along the left wall"), LOCTEXT("BB1w", "Scratches along the right wall") },
			  { LOCTEXT("BB2r", "Prints that go crosswise"), LOCTEXT("BB2w", "Prints that go straight") },
			  { LOCTEXT("BB3r", "Left at the broken pillar"), LOCTEXT("BB3w", "Right at the broken pillar") },
			  { LOCTEXT("BB4r", "A line in the plaster, on one side only"), LOCTEXT("BB4w", "Lines in the plaster, on both sides") } } },
		{ TEXT("ThreadOwl"), LOCTEXT("ThreadOwl", "The Thread Owl"), LOCTEXT("ThreadOwlH", "It never sits lower than your head. It drops threads, always red ones."), LOCTEXT("ThreadOwlP", "Red down"),
			K::StarOwl, ERule::Any, In(B::StarVault, B::Town, B::InkArchive) | Rootwell, FLinearColor(0.85f, 0.25f, 0.30f), 2.f,
			{ { LOCTEXT("TO1r", "A red thread on a high hook"), LOCTEXT("TO1w", "A white thread on a high hook") },
			  { LOCTEXT("TO2r", "Droppings from a beam"), LOCTEXT("TO2w", "Droppings under a bench") },
			  { LOCTEXT("TO3r", "Red fluff on top of the door"), LOCTEXT("TO3w", "Red fluff under the door, swept there") },
			  { LOCTEXT("TO4r", "A nest hole, high up"), LOCTEXT("TO4w", "A burrow, low down") } } },
		{ TEXT("SaltHound"), LOCTEXT("SaltHound", "The Salt Hound"), LOCTEXT("SaltHoundH", "It hunts alone and limps on one leg: three prints, never four."), LOCTEXT("SaltHoundP", "Salt pelt"),
			K::KelpHound, ERule::Any, In(B::FrostedPumps, B::Maw, B::BoilerDeeps) | Salt, FLinearColor(0.85f, 0.90f, 0.95f), 2.4f,
			{ { LOCTEXT("SH1r", "Three prints and a drag"), LOCTEXT("SH1w", "Four prints, even") },
			  { LOCTEXT("SH2r", "One set of prints"), LOCTEXT("SH2w", "Many prints, side by side") },
			  { LOCTEXT("SH3r", "Salt in every third print"), LOCTEXT("SH3w", "Mud in every print") },
			  { LOCTEXT("SH4r", "A bone gnawed from one side"), LOCTEXT("SH4w", "A bone that several have torn at") } } },

		// Five with a rule.
		{ TEXT("CandleMoth"), LOCTEXT("CandleMoth", "The Moth of a Hundred Candles"), LOCTEXT("CandleMothH", "In the long night it goes to every light, and never past one."), LOCTEXT("CandleMothP", "Wing glass"),
			K::CinderMoth, ERule::Dark, In(B::DrownedHalls, B::KelpGardens, B::BoilerDeeps, B::GlassReef, B::StarVault, B::InkArchive, B::Town) | Rootwell, FLinearColor(1.f, 0.55f, 0.2f), 2.2f,
			{ { LOCTEXT("CM1r", "Toward the glow"), LOCTEXT("CM1w", "Away from the glow") },
			  { LOCTEXT("CM2r", "Wing dust round a lamp"), LOCTEXT("CM2w", "Wing dust in a black corner") },
			  { LOCTEXT("CM3r", "A singed scale on warm glass"), LOCTEXT("CM3w", "A whole scale on cold stone") },
			  { LOCTEXT("CM4r", "Where the lanterns hang closest"), LOCTEXT("CM4w", "Where there are none") } } },
		{ TEXT("FerryEel"), LOCTEXT("FerryEel", "The Ferryman's Eel"), LOCTEXT("FerryEelH", "It follows the flood. It swims against the stream, never with it."), LOCTEXT("FerryEelP", "Oiled skin"),
			K::MirrorEelet, ERule::Flooded, In(B::DrownedHalls, B::KelpGardens, B::GlassReef, B::Maw, B::FrostedPumps, B::Town), FLinearColor(0.35f, 0.75f, 0.85f), 2.4f,
			{ { LOCTEXT("FE1r", "Up the current"), LOCTEXT("FE1w", "Down the current") },
			  { LOCTEXT("FE2r", "Slime on the near side of the step"), LOCTEXT("FE2w", "Slime washed over the step") },
			  { LOCTEXT("FE3r", "Weed bent toward you"), LOCTEXT("FE3w", "Weed bent away from you, floating") },
			  { LOCTEXT("FE4r", "To where the water comes in"), LOCTEXT("FE4w", "To where it runs off") } } },
		{ TEXT("RimeHeron"), LOCTEXT("RimeHeron", "The Rime Heron"), LOCTEXT("RimeHeronH", "It stands where it is coldest, and its breath freezes on whatever it passes."), LOCTEXT("RimeHeronP", "Frost quills"),
			K::GlassHeron, ERule::Cold, In(B::FrostedPumps), FLinearColor(0.72f, 0.90f, 1.f), 2.2f,
			{ { LOCTEXT("RH1r", "Fresh rime on the pipe"), LOCTEXT("RH1w", "Drops on the pipe, thawing") },
			  { LOCTEXT("RH2r", "A thin print, frozen hard"), LOCTEXT("RH2w", "A thin print, half melted") },
			  { LOCTEXT("RH3r", "Away from the warm boiler"), LOCTEXT("RH3w", "Toward the warm boiler") },
			  { LOCTEXT("RH4r", "An icicle that grew sideways"), LOCTEXT("RH4w", "A puddle under a vent") } } },
		{ TEXT("Rattlefoot"), LOCTEXT("Rattlefoot", "Old Rattlefoot"), LOCTEXT("RattlefootH", "It steals from sleepers. Where the crowd is thickest it goes on tiptoe, heel up."), LOCTEXT("RattlefootP", "Spined leather"),
			K::GlassUrchin, ERule::Crowded, Everywhere, FLinearColor(0.65f, 0.50f, 0.90f), 2.6f,
			{ { LOCTEXT("RF1r", "Toes only, close to the bunks"), LOCTEXT("RF1w", "Whole feet, far from the bunks") },
			  { LOCTEXT("RF2r", "An empty pocket, turned out"), LOCTEXT("RF2w", "A full pocket") },
			  { LOCTEXT("RF3r", "Between the sleepers"), LOCTEXT("RF3w", "Round the empty room") },
			  { LOCTEXT("RF4r", "A dropped spoon"), LOCTEXT("RF4w", "A dropped stone") } } },
		{ TEXT("MileRay"), LOCTEXT("MileRay", "The Mile-Deep Ray"), LOCTEXT("MileRayH", "It rises only far down. It leaves no print, only things that lie the wrong way round."), LOCTEXT("MileRayP", "Black sail"),
			K::InkRay, ERule::Deep, Everywhere, FLinearColor(0.30f, 0.32f, 0.60f), 2.8f,
			{ { LOCTEXT("MR1r", "A cup standing on its rim"), LOCTEXT("MR1w", "A cup standing as it should") },
			  { LOCTEXT("MR2r", "A book open face down"), LOCTEXT("MR2w", "Clear footprints in the dust") },
			  { LOCTEXT("MR3r", "Chairs on the table"), LOCTEXT("MR3w", "Chairs at the table") },
			  { LOCTEXT("MR4r", "A picture turned to the wall"), LOCTEXT("MR4w", "A trail of slime") } } },
	};
	return Table;
}

const GloamTrails::FBeast* GloamTrails::Find(FName Id) { return Beasts().FindByPredicate([Id](const FBeast& One) { return One.Id == Id; }); }

FName GloamTrails::Pick(const FFacts& Facts, int32 Seed, const FGloamTradesSave& Save)
{
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0xBEA5u)));
	FName Best;
	float Most = -100.f;
	for (const FBeast& One : Beasts())
	{
		const float Roll = Rng.FRand();                 // always drawn, so that a new row at the end moves no other
		if ((One.Regions & GloamAtlas::Mask(static_cast<EGloamBiome>(FMath::Clamp(Facts.Biome, 0, GloamCount<EGloamBiome>() - 1)))) == 0 || !Fits(One.Rule, Facts)) { continue; }
		float Weight = One.Rule == ERule::Any ? Roll : FMath::Max(Roll, Rng.FRand());
		if (Save.LastBeasts.Num() > 0 && Save.LastBeasts.Last() == One.Id) { Weight -= 2.f; }
		else if (Save.LastBeasts.Contains(One.Id)) { Weight -= 0.35f; }
		if (Weight > Most) { Most = Weight; Best = One.Id; }
	}
	return Best;
}

// ---------------------------------------------------------------- On the floor

GloamTrails::FTrail GloamTrails::Lay(const FGloamLayout& Layout, FName Beast, int32 Seed, const TSet<FIntPoint>& Avoid)
{
	using namespace GloamTrailsLocal;
	FTrail Out;
	const FBeast* Row = Find(Beast);
	if (!Row) { return Out; }
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x7A1Cu)));

	// Marks lie in the middle of rooms and passages, never on the cell of something else.
	TArray<FIntPoint> Places;
	for (int32 Y = 0; Y < Layout.Height; ++Y)
	{
		for (int32 X = 0; X < Layout.Width; ++X)
		{
			const FIntPoint Cell(X, Y);
			if (!Layout.IsOpen(Cell) || Avoid.Contains(Cell) || Layout.ChestCells.Contains(Cell) || Layout.HazardCells.Contains(Cell) || Layout.LampCells.Contains(Cell)
				|| Cell == Layout.Start || Cell == Layout.Exit || Cell == Layout.EventCell || Cell == Layout.ShrineCell) { continue; }
			Places.Add(Cell);
		}
	}
	auto At = [&Layout](const TArray<int32>& Steps, const FIntPoint& Cell) { return Steps[Cell.Y * Layout.Width + Cell.X]; };
	const TArray<int32> FromStart = StepsFrom(Layout, Layout.Start);
	const int32 Wanted = Rng.RandRange(LeastMarks, MostMarks);

	FIntPoint Here = Layout.Start;
	TArray<FIntPoint> Way;                              // the marks, and the den at the end
	for (int32 Index = 0; Index <= Wanted; ++Index)
	{
		const TArray<int32> Steps = StepsFrom(Layout, Here);
		TArray<FIntPoint> Good;
		for (const FIntPoint& Cell : Places)
		{
			const int32 Far = At(Steps, Cell);
			if (Far < LeastWay || Far > MostWay) { continue; }
			// Never close to an earlier mark, so that it leads through the floor and not in a ring.
			if (Way.ContainsByPredicate([&Cell](const FIntPoint& One) { return FMath::Abs(One.X - Cell.X) + FMath::Abs(One.Y - Cell.Y) < LeastWay; })) { continue; }
			Good.Add(Cell);
		}
		if (Good.Num() == 0) { break; }
		// Of three the one that is furthest from the start: a trail goes somewhere.
		FIntPoint Best = Good[Rng.RandRange(0, Good.Num() - 1)];
		for (int32 Go = 0; Go < 2; ++Go) { const FIntPoint Other = Good[Rng.RandRange(0, Good.Num() - 1)]; if (At(FromStart, Other) > At(FromStart, Best)) { Best = Other; } }
		Way.Add(Best);
		Here = Best;
	}
	if (Way.Num() < LeastMarks + 1) { return Out; }
	Out.Beast = Beast;
	Out.Den = Way.Last();
	Way.RemoveAt(Way.Num() - 1);
	int32 LastSign = INDEX_NONE;
	for (int32 Index = 0; Index < Way.Num(); ++Index)
	{
		FFork Fork;
		Fork.Mark = Way[Index];
		const FIntPoint Next = Index + 1 < Way.Num() ? Way[Index + 1] : Out.Den;
		const TArray<int32> Steps = StepsFrom(Layout, Fork.Mark);
		// The wrong way leads somewhere else at once: what lies furthest from the right one, about as many steps away.
		int32 Most = 0;
		for (const FIntPoint& Cell : Places)
		{
			const int32 Far = At(Steps, Cell);
			if (Far < 3 || Far > MostWay) { continue; }
			const int32 Off = FMath::Abs(Cell.X - Next.X) + FMath::Abs(Cell.Y - Next.Y);
			if (Off > Most) { Most = Off; Fork.Wrong = Cell; }
		}
		if (Fork.Wrong.X < 0) { Fork.Wrong = Next; }
		Fork.Sign = Rng.RandRange(0, 3);
		if (Fork.Sign == LastSign) { Fork.Sign = (Fork.Sign + 1) % 4; }
		LastSign = Fork.Sign;
		Fork.bRightFirst = Rng.FRand() < 0.5f;
		Out.Marks.Add(Fork);
	}
	return Out;
}

// ---------------------------------------------------------------- Following it

void GloamTrails::Begin(FGloamTradesSave& Save, int32 FloorSeed)
{
	if (Save.TrailSeed == FloorSeed) { return; }
	Save.TrailSeed = FloorSeed;
	Save.TrailStep = 0;
	Save.TrailWrong = 0;
	Save.bTrailDone = false;
}

GloamTrails::EStep GloamTrails::Choose(FGloamTradesSave& Save, const FTrail& Trail, bool bRight, bool bForgiven)
{
	if (Save.bTrailDone || !Trail.IsValid()) { return EStep::Lost; }
	if (bRight)
	{
		++Save.TrailStep;
		return Save.TrailStep >= Trail.Marks.Num() ? EStep::Den : EStep::On;
	}
	++Save.TrailWrong;
	if (Save.TrailWrong == 1 && bForgiven) { return EStep::Forgiven; }
	if (Save.TrailWrong >= MostWrong + (bForgiven ? 1 : 0))
	{
		Save.bTrailDone = true;
		return EStep::Lost;
	}
	// One mark is lost: he has to take it up again one mark further back.
	Save.TrailStep = FMath::Max(0, Save.TrailStep - 1);
	return EStep::Wrong;
}

int32 GloamTrails::MarksLeft(const FGloamTradesSave& Save, const FTrail& Trail) { return FMath::Max(0, Trail.Marks.Num() - Save.TrailStep); }

void GloamTrails::Met(FGloamTradesSave& Save, FName Beast, int32 How)
{
	if (!Find(Beast)) { return; }
	int32& Bits = Save.Beasts.FindOrAdd(Beast);
	Bits |= How & 15;
	if ((How & Seen) != 0)
	{
		Save.LastBeasts.Remove(Beast);
		Save.LastBeasts.Add(Beast);
		while (Save.LastBeasts.Num() > 6) { Save.LastBeasts.RemoveAt(0); }
	}
	if ((How & (Hunted | Calmed)) != 0)
	{
		// The hide of one that was hunted is whole; one that was calmed leaves what it sheds.
		int32& Count = Save.Hides.FindOrAdd(Beast);
		Count = FMath::Clamp(Count + ((How & Hunted) != 0 ? 2 : 1), 0, 999);
	}
}

int32 GloamTrails::HidesOf(const FGloamTradesSave& Save, FName Beast) { const int32* Count = Save.Hides.Find(Beast); return Count ? *Count : 0; }

bool GloamTrails::PayHides(FGloamTradesSave& Save, FName Beast, int32 Count)
{
	if (Count <= 0 || HidesOf(Save, Beast) < Count) { return false; }
	Save.Hides.FindOrAdd(Beast) -= Count;
	return true;
}

#undef LOCTEXT_NAMESPACE
