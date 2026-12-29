#include "Rules/GloamFish.h"
#include "Rules/GloamAtlas.h"

#include "Foes/GloamWildRules.h"
#include "GloamRules.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamDice.h"

#define LOCTEXT_NAMESPACE "GloamFish"

namespace GloamFishLocal
{
	using GloamDice::EWho;
	using EDraw = GloamWildRules::EDraw;

	// Parts of the dice of EWho::Fish.
	enum EPart : int32 { PartDeck = 1, PartOwn = 2, PartCatch = 3, PartOdd = 4 };

	template <typename... T> FGloamBiomeMask Lives(T... Regions) { return ((FGloamBiomeMask::Bit(Regions)) | ...); }
	template <typename... T> uint32 Hours(T... Watches) { return ((1u << static_cast<uint32>(Watches)) | ...); }
	uint32 To(EDraw What) { return 1u << static_cast<uint32>(What); }
	constexpr uint32 Always = 0xFFu;

	int32 StretchOf(int32 Floor) { return (FMath::Max(1, Floor) - 1) / GloamConst::BossEvery; }
	bool HasBoss(int32 Floor) { return FMath::Max(1, Floor) % GloamConst::BossEvery == 0; }

	// The five kinds that belong to the pools of one road, in the order of its floors.
	void OwnersOf(int32 HeroSeed, int32 Stretch, int32 (&Out)[GloamConst::BossEvery])
	{
		int32 Deck[GloamFish::NumKinds];
		for (int32 Index = 0; Index < GloamFish::NumKinds; ++Index) { Deck[Index] = Index; }
		FRandomStream Dice = GloamDice::Stream(HeroSeed, EWho::Fish, Stretch, PartDeck);
		for (int32 Index = 0; Index < GloamConst::BossEvery; ++Index)
		{
			Swap(Deck[Index], Deck[Dice.RandRange(Index, GloamFish::NumKinds - 1)]);
			Out[Index] = Deck[Index];
		}
	}

	float RollWeight(const GloamFish::FKind& Kind, FRandomStream& Dice)
	{
		// Most are small. A great one is a story.
		return FMath::Lerp(Kind.Least, Kind.Most, FMath::Pow(Dice.FRand(), 2.2f));
	}
}

const TArray<GloamFish::FKind>& GloamFish::Kinds()
{
	using namespace GloamFishLocal;
	using B = EGloamBiome;
	using W = EGloamWatch;
	using S = EGloamWeather;
	static const TArray<FKind> Table =
	{
		// Everywhere, or nearly.
		{ TEXT("LanternSprat"), LOCTEXT("LanternSprat", "Lantern Sprat"), LOCTEXT("LanternSpratW", "A spark with fins. Shoals of them light the bilge."),
			FGloamBiomeMask::Full(), Always, Always, 9.f, 0.05f, 0.3f, 0.03f, To(EDraw::Shine), TEXT("Herring"), FLinearColor(1.f, 0.72f, 0.3f), 0.6f },
		{ TEXT("TinHerring"), LOCTEXT("TinHerring", "Tin Herring"), LOCTEXT("TinHerringW", "Rattles when shaken. Nobody knows what is in it."),
			Lives(B::DrownedHalls, B::BoilerDeeps, B::Town) | Sea, Always, Always, 9.f, 0.1f, 0.7f, 0.1f, To(EDraw::Shine), TEXT("Herring"), FLinearColor(0.66f, 0.72f, 0.76f), 0.8f },
		{ TEXT("SiltLoach"), LOCTEXT("SiltLoach", "Silt Loach"), LOCTEXT("SiltLoachW", "Lives in the mud and thinks the world is brown."),
			Lives(B::DrownedHalls, B::KelpGardens, B::Rootwell, B::FrostedPumps), Always, Always, 8.f, 0.1f, 0.9f, 0.12f, To(EDraw::Dark), TEXT("BrownEel"), FLinearColor(0.42f, 0.32f, 0.2f), 0.8f },
		{ TEXT("GutterGudgeon"), LOCTEXT("GutterGudgeon", "Gutter Gudgeon"), LOCTEXT("GutterGudgeonW", "Comes up through drains, offended."),
			Lives(B::DrownedHalls, B::Town, B::InkArchive), Always, Always, 8.f, 0.1f, 1.f, 0.15f, To(EDraw::Water), TEXT("BlindCarp"), FLinearColor(0.45f, 0.5f, 0.36f), 0.8f },
		{ TEXT("RibbonWeedling"), LOCTEXT("RibbonWeedling", "Ribbon Weedling"), LOCTEXT("RibbonWeedlingW", "Half of what you pull up as weed is this."),
			Lives(B::KelpGardens, B::Maw) | Sea, Always, Always, 8.f, 0.05f, 0.5f, 0.08f, To(EDraw::Water), TEXT("GlassShrimp"), FLinearColor(0.3f, 0.62f, 0.3f), 1.1f },
		{ TEXT("PaneMinnow"), LOCTEXT("PaneMinnow", "Pane Minnow"), LOCTEXT("PaneMinnowW", "You see what it had for breakfast."),
			Lives(B::GlassReef, B::StarVault, B::FrostedPumps), Always, Always, 8.f, 0.03f, 0.25f, 0.04f, To(EDraw::Shine), TEXT("GlassShrimp"), FLinearColor(0.7f, 0.95f, 1.f), 0.55f },
		// One for each region, at any hour.
		{ TEXT("CinderCarp"), LOCTEXT("CinderCarp", "Cinder Carp"), LOCTEXT("CinderCarpW", "The pan is not strictly needed."),
			Lives(B::BoilerDeeps), Always, Always, 7.f, 1.f, 6.f, 0.4f, To(EDraw::Flame), TEXT("BlindCarp"), FLinearColor(1.f, 0.36f, 0.12f), 1.2f },
		{ TEXT("PageTurbot"), LOCTEXT("PageTurbot", "Page Turbot"), LOCTEXT("PageTurbotW", "Flat, pale, and printed on one side."),
			Lives(B::InkArchive), Always, Always, 7.f, 0.5f, 4.f, 0.3f, To(EDraw::Ink), TEXT("BlindCarp"), FLinearColor(0.86f, 0.8f, 0.64f), 1.f },
		{ TEXT("FrostSmelt"), LOCTEXT("FrostSmelt", "Frost Smelt"), LOCTEXT("FrostSmeltW", "Snaps if you bend it. So it says."),
			Lives(B::FrostedPumps, B::StarVault), Always, Always, 7.f, 0.1f, 0.8f, 0.15f, To(EDraw::Quiet), TEXT("Herring"), FLinearColor(0.72f, 0.88f, 1.f), 0.8f },
		{ TEXT("ThroatEel"), LOCTEXT("ThroatEel", "Throat Eel"), LOCTEXT("ThroatEelW", "It was here before the throat was."),
			Lives(B::Maw), Always, Always, 7.f, 0.5f, 3.5f, 0.45f, To(EDraw::Blood), TEXT("BrownEel"), FLinearColor(0.78f, 0.3f, 0.34f), 1.4f },
		{ TEXT("RootTench"), LOCTEXT("RootTench", "Root Tench"), LOCTEXT("RootTenchW", "Grows rings, like the thing it lives under."),
			Lives(B::Rootwell), Always, Always, 7.f, 1.f, 5.f, 0.3f, To(EDraw::Grain), TEXT("BlindCarp"), FLinearColor(0.44f, 0.52f, 0.2f), 1.1f },
		{ TEXT("DialSkate"), LOCTEXT("DialSkate", "Dial Skate"), LOCTEXT("DialSkateW", "Always swims to where the stars were."),
			Lives(B::StarVault), Always, Always, 7.f, 1.f, 7.f, 0.5f, To(EDraw::Shine), TEXT("Mussel"), FLinearColor(0.42f, 0.42f, 0.9f), 1.2f },
		{ TEXT("ParasolCrab"), LOCTEXT("ParasolCrab", "Parasol Crab"), LOCTEXT("ParasolCrabW", "Not a fish. It does not care, and neither does the pot."),
			Lives(B::GlassReef) | Sea, Always, Always, 6.f, 0.3f, 2.f, 0.35f, To(EDraw::Grain), TEXT("LampCrab"), FLinearColor(0.95f, 0.45f, 0.4f), 0.8f },
		// These keep hours.
		{ TEXT("BellCarp"), LOCTEXT("BellCarp", "Bell Carp"), LOCTEXT("BellCarpW", "Hums a note when lifted. Every one a different note."),
			Lives(B::DrownedHalls), Hours(W::Still, W::Rising), Always, 5.f, 3.f, 12.f, 0.55f, To(EDraw::Grain), TEXT("BlindCarp"), FLinearColor(0.85f, 0.62f, 0.25f), 1.5f },
		{ TEXT("CellarCarp"), LOCTEXT("CellarCarp", "Cellar Carp"), LOCTEXT("CellarCarpW", "No eyes. It has heard about light and was not impressed."),
			Lives(B::DrownedHalls, B::BoilerDeeps, B::InkArchive), Hours(W::Dark), Always, 5.f, 2.f, 9.f, 0.45f, To(EDraw::Dark), TEXT("BlindCarp"), FLinearColor(0.8f, 0.76f, 0.74f), 1.3f },
		{ TEXT("MirrorDace"), LOCTEXT("MirrorDace", "Mirror Dace"), LOCTEXT("MirrorDaceW", "You look tired in it."),
			Lives(B::GlassReef), Hours(W::Still, W::Ebb), Always, 5.f, 0.3f, 2.f, 0.4f, To(EDraw::Shine), TEXT("Herring"), FLinearColor(0.9f, 0.93f, 1.f), 0.9f },
		{ TEXT("HedgePike"), LOCTEXT("HedgePike", "Hedge Pike"), LOCTEXT("HedgePikeW", "Waits in the kelp like a rolled carpet with teeth."),
			Lives(B::KelpGardens), Hours(W::Rising, W::Dark), Always, 4.f, 4.f, 16.f, 0.8f, To(EDraw::Blood), TEXT("BrownEel"), FLinearColor(0.24f, 0.46f, 0.26f), 1.8f },
		{ TEXT("SteamRuffe"), LOCTEXT("SteamRuffe", "Steam Ruffe"), LOCTEXT("SteamRuffeW", "Whistles. Take it off the hook and it stops."),
			Lives(B::BoilerDeeps), Hours(W::Still, W::Rising), Always, 5.f, 0.4f, 2.5f, 0.35f, To(EDraw::Flame), TEXT("LampCrab"), FLinearColor(0.75f, 0.6f, 0.52f), 0.9f },
		{ TEXT("QuillSquid"), LOCTEXT("QuillSquid", "Quill Squid"), LOCTEXT("QuillSquidW", "Signs whatever it is thrown at."),
			Lives(B::InkArchive), Hours(W::Dark, W::Ebb), Always, 5.f, 0.2f, 1.8f, 0.4f, To(EDraw::Ink), TEXT("GlassShrimp"), FLinearColor(0.2f, 0.18f, 0.36f), 0.9f },
		{ TEXT("MothFlounder"), LOCTEXT("MothFlounder", "Moth Flounder"), LOCTEXT("MothFlounderW", "Comes to a lamp, and is sorry afterward."),
			Lives(B::StarVault), Hours(W::Dark), Always, 4.f, 0.5f, 3.f, 0.35f, To(EDraw::Flame), TEXT("Mussel"), FLinearColor(0.62f, 0.55f, 0.72f), 1.f },
		{ TEXT("IcicleLamprey"), LOCTEXT("IcicleLamprey", "Icicle Lamprey"), LOCTEXT("IcicleLampreyW", "Hold it by the other end."),
			Lives(B::FrostedPumps), Hours(W::Ebb, W::Still), Always, 4.f, 0.4f, 3.f, 0.55f, To(EDraw::Blood), TEXT("BrownEel"), FLinearColor(0.5f, 0.75f, 0.9f), 1.4f },
		{ TEXT("CeilingPerch"), LOCTEXT("CeilingPerch", "Ceiling Perch"), LOCTEXT("CeilingPerchW", "Swims belly up. In Bellglass Town that is the right way."),
			Lives(B::Town), Hours(W::Rising, W::Still), Always, 5.f, 0.4f, 3.f, 0.35f, To(EDraw::Water), TEXT("Herring"), FLinearColor(0.82f, 0.74f, 0.3f), 1.f },
		{ TEXT("PalateSole"), LOCTEXT("PalateSole", "Palate Sole"), LOCTEXT("PalateSoleW", "It tastes you first. That is only fair."),
			Lives(B::Maw), Hours(W::Ebb, W::Dark), Always, 4.f, 0.6f, 4.f, 0.4f, To(EDraw::Blood), TEXT("BlindCarp"), FLinearColor(0.95f, 0.55f, 0.55f), 1.1f },
		{ TEXT("SapSucker"), LOCTEXT("SapSucker", "Sap Sucker"), LOCTEXT("SapSuckerW", "Sweet, and it sticks to everything you own."),
			Lives(B::Rootwell), Hours(W::Rising, W::Ebb), Always, 4.f, 0.2f, 1.6f, 0.3f, To(EDraw::Grain), TEXT("Mussel"), FLinearColor(0.95f, 0.65f, 0.2f), 0.8f },
		// These wait for weather.
		{ TEXT("RainJack"), LOCTEXT("RainJack", "Rain Jack"), LOCTEXT("RainJackW", "Leaps at drops. Now and then it catches one."),
			Lives(B::KelpGardens, B::GlassReef) | Sea, Always, Hours(S::Rain, S::Storm), 5.f, 0.5f, 4.f, 0.5f, To(EDraw::Water), TEXT("Herring"), FLinearColor(0.35f, 0.6f, 0.85f), 1.f },
		{ TEXT("FogWhiting"), LOCTEXT("FogWhiting", "Fog Whiting"), LOCTEXT("FogWhitingW", "Hard to see until it is in the pan, and then it is small."),
			Lives(B::Town, B::DrownedHalls) | Sea, Always, Hours(S::Fog), 5.f, 0.2f, 1.5f, 0.2f, To(EDraw::Quiet), TEXT("Herring"), FLinearColor(0.82f, 0.85f, 0.86f), 0.9f },
		{ TEXT("ThunderConger"), LOCTEXT("ThunderConger", "Thunder Conger"), LOCTEXT("ThunderCongerW", "Wear gloves. Wear two."),
			Lives(B::KelpGardens) | Sea, Always, Hours(S::Storm), 3.f, 3.f, 14.f, 0.9f, To(EDraw::Water), TEXT("BrownEel"), FLinearColor(0.55f, 0.45f, 1.f), 1.9f },
		{ TEXT("SnowChar"), LOCTEXT("SnowChar", "Snow Char"), LOCTEXT("SnowCharW", "Only bites when your fingers no longer do."),
			Lives(B::FrostedPumps, B::StarVault) | Sea, Always, Hours(S::Snow), 5.f, 0.6f, 5.f, 0.5f, To(EDraw::Quiet), TEXT("BlindCarp"), FLinearColor(0.95f, 0.8f, 0.78f), 1.1f },
		{ TEXT("SunMullet"), LOCTEXT("SunMullet", "Sun Mullet"), LOCTEXT("SunMulletW", "Lies on the water and lets the day happen."),
			Lives(B::GlassReef, B::Town) | Sea, Always, Hours(S::HotSun, S::Wind), 5.f, 0.5f, 4.f, 0.3f, To(EDraw::Shine), TEXT("Herring"), FLinearColor(1.f, 0.85f, 0.35f), 1.f },
		{ TEXT("GrandmotherCod"), LOCTEXT("GrandmotherCod", "Grandmother Cod"), LOCTEXT("GrandmotherCodW", "Three old hooks in her lip, worn like brooches."),
			Lives(B::DrownedHalls, B::Maw) | Sea, Hours(W::Dark), Always, 1.f, 12.f, 40.f, 1.f, To(EDraw::Blood), TEXT("BlindCarp"), FLinearColor(0.5f, 0.54f, 0.5f), 2.2f },
	};
	return Table;
}

const GloamFish::FKind* GloamFish::Find(FName Id) { return Id.IsNone() ? nullptr : Kinds().FindByPredicate([Id](const FKind& One) { return One.Id == Id; }); }

// ---------------------------------------------------------------- What bites

FGloamBiomeMask GloamFish::RegionBit(const FPlace& Place) { return Place.bHarbour ? Sea : GloamAtlas::Mask(Place.Biome); }

int32 GloamFish::SeedOfHarbour(int32 HeroSeed, int32 FloorVisits) { return static_cast<int32>(GloamDice::Stir(HashCombine(static_cast<uint32>(HeroSeed), GloamDice::Stir(static_cast<uint32>(FloorVisits) + 0x5EAu)))); }

FName GloamFish::OwnOf(int32 HeroSeed, int32 Floor)
{
	using namespace GloamFishLocal;
	if (HasBoss(Floor)) { return NAME_None; }
	int32 Owners[GloamConst::BossEvery];
	OwnersOf(HeroSeed, StretchOf(Floor), Owners);
	return Kinds()[Owners[(FMath::Max(1, Floor) - 1) % GloamConst::BossEvery]].Id;
}

bool GloamFish::Bites(const FKind& Kind, const FPlace& Place)
{
	return (Kind.Regions & RegionBit(Place)) != 0 && (Kind.Watches & (1u << static_cast<uint32>(Place.Watch))) != 0 && (Kind.Weathers & (1u << static_cast<uint32>(Place.Weather))) != 0;
}

TArray<const GloamFish::FKind*> GloamFish::BitesAt(const FPlace& Place)
{
	using namespace GloamFishLocal;
	const TArray<FKind>& All = Kinds();
	uint32 Kept = 0;                                    // for the pools of this road
	if (!Place.bHarbour)
	{
		int32 Owners[GloamConst::BossEvery];
		OwnersOf(Place.HeroSeed, StretchOf(Place.Floor), Owners);
		for (const int32 One : Owners) { Kept |= 1u << One; }
	}
	TArray<const FKind*> Out;
	for (int32 Try = 0; Try < 4 && Out.Num() == 0; ++Try)
	{
		for (int32 Index = 0; Index < All.Num(); ++Index)
		{
			const FKind& One = All[Index];
			if ((Kept & (1u << Index)) != 0) { continue; }
			if (Try < 3 && (One.Regions & RegionBit(Place)) == 0) { continue; }
			if (Try < 2 && (One.Watches & (1u << static_cast<uint32>(Place.Watch))) == 0) { continue; }
			if (Try < 1 && (One.Weathers & (1u << static_cast<uint32>(Place.Weather))) == 0) { continue; }
			Out.Add(&One);
		}
	}
	return Out;
}

float GloamFish::FightOf(const FKind& Kind, float Weight)
{
	const float Share = Kind.Most > Kind.Least ? FMath::Clamp((Weight - Kind.Least) / (Kind.Most - Kind.Least), 0.f, 1.f) : 0.f;
	return FMath::Clamp(Kind.Fight * (0.75f + 0.4f * Share), 0.f, 1.f);
}

GloamFish::FCatch GloamFish::CatchOf(const FPlace& Place, int32 Index)
{
	using namespace GloamFishLocal;
	FCatch Out;
	FRandomStream Dice = GloamDice::Stream(Place.Seed, EWho::Fish, Index, PartCatch);
	// Always the same rolls in the same order, whatever they are used for.
	const float Pick = Dice.FRand();
	Out.Wait = Dice.FRandRange(5.f, 5.6f);
	Out.Nibbles = Dice.RandRange(1, 2);
	const float Round = Dice.FRandRange(0.f, UE_TWO_PI);
	Out.Stir = FVector2D(FMath::Cos(Round), FMath::Sin(Round)) * Dice.FRandRange(0.35f, 0.85f);

	const FName Own = Place.bHarbour ? FName() : OwnOf(Place.HeroSeed, Place.Floor);
	const int32 OwnAt = Own.IsNone() ? INDEX_NONE : GloamDice::Stream(Place.Seed, EWho::Fish, 0, PartOwn).RandRange(0, CatchesEach - 1);
	if (Index == OwnAt)
	{
		const FKind* Kind = Find(Own);
		Out.Fish = Own;
		Out.bOwn = true;
		Out.Weight = RollWeight(*Kind, Dice);
		Out.Fight = FightOf(*Kind, Out.Weight);
		return Out;
	}

	// The pool's own fish always comes, so the others carry its share of the odd things: over all casts it is one in twelve.
	FRandomStream Luck = GloamDice::Stream(Place.Seed, EWho::Fish, Index, PartOdd);
	const float Others = OwnAt == INDEX_NONE ? 1.f : static_cast<float>(CatchesEach - 1) / CatchesEach;
	if (Luck.FRand() < 1.f / (OddOneIn * Others))
	{
		const int32 Which = Luck.RandRange(0, 2);
		// Nothing bites a hero at home, and nobody finds a chest off the raft every other day.
		if (Place.bHarbour) { Out.Odd = Which == 0 ? EOdd::Lens : EOdd::Purse; }
		else { Out.Odd = Which == 0 ? EOdd::Lens : (Which == 1 ? EOdd::Chest : EOdd::Eel); }
		Out.Fight = Out.Odd == EOdd::Lens ? 0.1f : (Out.Odd == EOdd::Eel ? 0.6f : 0.35f);
		return Out;
	}

	const TArray<const FKind*> May = BitesAt(Place);
	float Sum = 0.f;
	for (const FKind* One : May) { Sum += One->Often; }
	float At = Pick * Sum;
	const FKind* Kind = May.Last();
	for (const FKind* One : May)
	{
		At -= One->Often;
		if (At <= 0.f) { Kind = One; break; }
	}
	Out.Fish = Kind->Id;
	Out.Weight = RollWeight(*Kind, Dice);
	Out.Fight = FightOf(*Kind, Out.Weight);
	return Out;
}

float GloamFish::WaitFor(const FCatch& Catch, const FVector2D& Cast)
{
	const float Near = 1.f - FMath::Clamp(static_cast<float>(FVector2D::Distance(Catch.Stir, Cast)) / 0.7f, 0.f, 1.f);
	return Catch.Wait - 1.2f * Near;
}

// ---------------------------------------------------------------- The line

void GloamFish::FLine::Begin(float InFight, int32 Seed)
{
	*this = FLine();
	Fight = FMath::Clamp(InFight, 0.f, 1.f);
	Dice.Initialize(Seed);
	RunIn = Dice.FRandRange(2.f, 3.5f);
}

GloamFish::FLine::ETell GloamFish::FLine::Step(float DeltaTime, bool bPull)
{
	const float Time = FMath::Clamp(DeltaTime, 0.f, 0.1f);
	ETell Out = ETell::Nothing;
	if (RunLeft > 0.f) { RunLeft -= Time; }
	else
	{
		RunIn -= Time;
		if (!bWarned && RunIn <= RunWarning) { bWarned = true; Out = ETell::RunSoon; }
		if (RunIn <= 0.f)
		{
			RunLeft = 0.8f + 0.6f * Fight;
			RunIn = Dice.FRandRange(2.6f, 4.4f);
			bWarned = false;
			Out = ETell::Run;
		}
	}
	const bool bRuns = RunLeft > 0.f;
	if (bPull)
	{
		Pull += Time * (bRuns ? MostRise : 0.2f + 0.16f * Fight);
		Away -= Time / (4.5f + 3.f * Fight) * (bRuns ? 0.25f : 1.f);
		Slack = 0.f;
	}
	else
	{
		Pull = FMath::Max(0.f, Pull - Eases * Time);
		Away = FMath::Min(1.f, Away + Time * (bRuns ? 0.06f : 0.015f));
		Slack = Pull <= 0.f ? Slack + Time : 0.f;
	}
	if (Away <= 0.f) { Away = 0.f; return ETell::Landed; }
	if (Pull >= 1.f) { Pull = 1.f; return ETell::Snapped; }
	if (Slack >= SlackSeconds) { return ETell::Slipped; }
	return Out;
}

// ---------------------------------------------------------------- The save

GloamFish::FNews GloamFish::Note(FGloamBelowSave& Save, FName Fish, float Weight)
{
	constexpr int32 Most = 9999;                        // as GloamBelow::Repair
	FNews Out;
	if (!Find(Fish)) { return Out; }
	int32& Caught = Save.FishCaught.FindOrAdd(Fish);
	int32& Held = Save.FishHeld.FindOrAdd(Fish);
	float& Best = Save.FishBest.FindOrAdd(Fish);
	Out.bNew = Caught <= 0;
	Out.bBest = !Out.bNew && Weight > Best;
	Caught = FMath::Clamp(Caught + 1, 1, Most);
	Held = FMath::Clamp(Held + 1, 1, Most);
	Best = FMath::Clamp(FMath::Max(Best, Weight), 0.01f, MostWeight);
	return Out;
}

int32 GloamFish::LeftAtHarbour(const FGloamHeroSave& Hero)
{
	return Hero.Below.HarbourFishedOn == Hero.FloorVisits ? FMath::Clamp(CatchesEach - Hero.Below.HarbourFished, 0, CatchesEach) : CatchesEach;
}

void GloamFish::UseAtHarbour(FGloamHeroSave& Hero)
{
	const int32 Used = CatchesEach - LeftAtHarbour(Hero);
	Hero.Below.HarbourFishedOn = Hero.FloorVisits;
	Hero.Below.HarbourFished = FMath::Min(Used + 1, CatchesEach);
}

int32 GloamFish::Known(const FGloamBelowSave& Save)
{
	int32 Out = 0;
	for (const FKind& One : Kinds()) { Out += Save.FishCaught.FindRef(One.Id) > 0 ? 1 : 0; }
	return Out;
}

void GloamFish::Repair(FGloamBelowSave& Save)
{
	Save.HarbourFishedOn = FMath::Max(0, Save.HarbourFishedOn);
	Save.HarbourFished = FMath::Clamp(Save.HarbourFished, 0, CatchesEach);
}

// ---------------------------------------------------------------- The wall

bool GloamFish::MayHang(const FGloamHeroSave& Hero, const TMap<FName, float>& Wall, FName Fish)
{
	return Find(Fish) && Hero.Below.FishHeld.FindRef(Fish) > 0 && !Wall.Contains(Fish);
}

int32 GloamFish::Hang(FGloamHeroSave& Hero, TMap<FName, float>& Wall)
{
	int32 Out = 0;
	for (const FKind& One : Kinds())
	{
		if (!MayHang(Hero, Wall, One.Id)) { continue; }
		const float Best = Hero.Below.FishBest.FindRef(One.Id);
		Wall.Add(One.Id, FMath::Clamp(Best > 0.f ? Best : One.Least, 0.01f, MostWeight));
		int32& Held = Hero.Below.FishHeld.FindOrAdd(One.Id);
		if (--Held <= 0) { Hero.Below.FishHeld.Remove(One.Id); }
		++Out;
	}
	return Out;
}

void GloamFish::RepairWall(TMap<FName, float>& Wall)
{
	// A kind this version does not know stays: it counts for nothing here and is back when a newer version reads the file.
	for (auto It = Wall.CreateIterator(); It; ++It)
	{
		if (It.Key().IsNone()) { It.RemoveCurrent(); continue; }
		It.Value() = FMath::IsFinite(It.Value()) ? FMath::Clamp(It.Value(), 0.01f, MostWeight) : 0.01f;
	}
}

float GloamFish::LuckOf(const TMap<FName, float>& Wall)
{
	int32 Out = 0;
	for (const TPair<FName, float>& One : Wall) { Out += Find(One.Key) ? 1 : 0; }
	return LuckEach * FMath::Min(Out, NumKinds);
}

// ---------------------------------------------------------------- Words

FText GloamFish::WeightWords(float Weight)
{
	FNumberFormattingOptions Shape;
	Shape.MinimumFractionalDigits = Shape.MaximumFractionalDigits = Weight < 10.f ? 2 : 1;
	return FText::Format(LOCTEXT("Weight", "{0} kg"), FText::AsNumber(Weight, &Shape));
}

FText GloamFish::PlaceWords(const FKind& Kind)
{
	if (Kind.Regions == FGloamBiomeMask::Full()) { return LOCTEXT("Everywhere", "Wherever there is water"); }
	TArray<FText> Words;
	for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index)
	{
		if ((Kind.Regions & FGloamBiomeMask::Bit(Index)) != 0) { Words.Add(GloamRules::BiomeName(static_cast<EGloamBiome>(Index))); }
	}
	if ((Kind.Regions & Sea) != 0) { Words.Add(LOCTEXT("Sea", "The harbor")); }
	return FText::Join(LOCTEXT("Comma", ", "), Words);
}

FText GloamFish::TimeWords(const FKind& Kind)
{
	TArray<FText> Words;
	const uint32 AllWatches = (1u << static_cast<uint32>(EGloamWatch::Count)) - 1u;
	const uint32 AllWeathers = (1u << static_cast<uint32>(EGloamWeather::Count)) - 1u;
	if ((Kind.Watches & AllWatches) != AllWatches)
	{
		for (int32 Index = 0; Index < static_cast<int32>(EGloamWatch::Count); ++Index)
		{
			if ((Kind.Watches & (1u << Index)) != 0) { Words.Add(GloamBelow::Name(static_cast<EGloamWatch>(Index))); }
		}
	}
	if ((Kind.Weathers & AllWeathers) != AllWeathers)
	{
		for (int32 Index = 1; Index < static_cast<int32>(EGloamWeather::Count); ++Index)
		{
			if ((Kind.Weathers & (1u << Index)) != 0) { Words.Add(GloamBelow::Name(static_cast<EGloamWeather>(Index))); }
		}
	}
	return FText::Join(LOCTEXT("Comma", ", "), Words);
}

#undef LOCTEXT_NAMESPACE
