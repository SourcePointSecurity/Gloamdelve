#include "GloamKitchen.h"
#include "Rules/GloamAtlas.h"

#include "GloamTypes.h"
#include "Math/RandomStream.h"

#define LOCTEXT_NAMESPACE "GloamKitchen"

namespace GloamKitchenLocal
{
	constexpr FGloamBiomeMask Everywhere = FGloamBiomeMask::Full();
	// The two regions of round five, by their numbers: these rules are also built beside the types of round four.
	constexpr uint32 Salt = 1u << 9;
	constexpr uint32 Rootwell = 1u << 10;
	constexpr FGloamBiomeMask In(EGloamBiome A) { return FGloamBiomeMask::Bit(A); }
	template <typename... T> constexpr FGloamBiomeMask In(EGloamBiome A, T... More) { return In(A) | In(More...); }

	FName PairOf(FName A, FName B)
	{
		// One name whichever came first into the pot: the order of the table decides.
		const TArray<GloamKitchen::FFood>& All = GloamKitchen::Foods();
		const int32 X = All.IndexOfByPredicate([A](const GloamKitchen::FFood& One) { return One.Id == A; });
		const int32 Y = All.IndexOfByPredicate([B](const GloamKitchen::FFood& One) { return One.Id == B; });
		const FString Pair = (X < Y ? A : B).ToString() + TEXT("+") + (X < Y ? B : A).ToString();
		return FName(*Pair);
	}

	// The second halves for one hero, in the order of Meals: no pair makes two things, and none is the same thing twice.
	const TArray<FName>& SecondsOf(int32 HeroSeed)
	{
		static int32 KeptFor = 0;
		static TArray<FName> Kept;
		if (Kept.Num() > 0 && KeptFor == HeroSeed) { return Kept; }
		KeptFor = HeroSeed;
		Kept.Empty();
		FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(HeroSeed), 0xF00Du)));
		TArray<FName> Pairs;
		const TArray<GloamKitchen::FFood>& All = GloamKitchen::Foods();
		for (const GloamKitchen::FMeal& Meal : GloamKitchen::Meals())
		{
			const GloamKitchen::FFood* First = GloamKitchen::FindFood(Meal.First);
			FName Second;
			for (int32 Go = 0; Go < 400 && Second.IsNone(); ++Go)
			{
				const GloamKitchen::FFood& One = All[Rng.RandRange(0, All.Num() - 1)];
				// Both halves must be known to the same hero sooner or later, so rare with rare is left out for the first tries.
				if (One.Id == Meal.First || Pairs.Contains(PairOf(Meal.First, One.Id))) { continue; }
				if (Go < 200 && First && First->Regions != Everywhere && (First->Regions & One.Regions) == 0) { continue; }
				Second = One.Id;
			}
			Pairs.Add(PairOf(Meal.First, Second));
			Kept.Add(Second);
		}
		return Kept;
	}
}

// ---------------------------------------------------------------- What grows, swims and is left behind

const TArray<GloamKitchen::FFood>& GloamKitchen::Foods()
{
	using namespace GloamKitchenLocal;
	using B = EGloamBiome;
	static const TArray<FFood> Table =
	{
		{ TEXT("Wallmint"),    LOCTEXT("Wallmint", "Wallmint"),        ESort::Herb, Everywhere, FLinearColor(0.35f, 0.75f, 0.42f) },
		{ TEXT("Lampmoss"),    LOCTEXT("Lampmoss", "Lampmoss"),        ESort::Herb, Everywhere, FLinearColor(0.85f, 0.75f, 0.30f) },
		{ TEXT("Saltroot"),    LOCTEXT("Saltroot", "Saltroot"),        ESort::Herb, Everywhere, FLinearColor(0.80f, 0.78f, 0.70f) },
		{ TEXT("Hallnettle"),  LOCTEXT("Hallnettle", "Hall nettle"),   ESort::Herb, In(B::DrownedHalls, B::InkArchive, B::Town), FLinearColor(0.30f, 0.55f, 0.35f) },
		{ TEXT("SweetKelp"),   LOCTEXT("SweetKelp", "Sweet kelp"),     ESort::Herb, In(B::KelpGardens, B::GlassReef, B::Maw), FLinearColor(0.20f, 0.60f, 0.35f) },
		{ TEXT("Coalpepper"),  LOCTEXT("Coalpepper", "Coalpepper"),    ESort::Herb, In(B::BoilerDeeps, B::FrostedPumps, B::Town), FLinearColor(0.90f, 0.28f, 0.15f) },
		{ TEXT("Glasswort"),   LOCTEXT("Glasswort", "Glasswort"),      ESort::Herb, In(B::GlassReef, B::StarVault) | Salt, FLinearColor(0.45f, 0.85f, 0.80f) },
		{ TEXT("Starseed"),    LOCTEXT("Starseed", "Starseed"),        ESort::Herb, In(B::StarVault, B::InkArchive), FLinearColor(0.75f, 0.80f, 1.0f) },
		{ TEXT("Inkcap"),      LOCTEXT("Inkcap", "Inkcap"),            ESort::Herb, In(B::InkArchive, B::DrownedHalls, B::KelpGardens) | Rootwell, FLinearColor(0.25f, 0.22f, 0.40f) },
		{ TEXT("Frostfennel"), LOCTEXT("Frostfennel", "Frost fennel"), ESort::Herb, In(B::FrostedPumps, B::StarVault), FLinearColor(0.70f, 0.90f, 1.0f) },
		{ TEXT("Drowsebell"),  LOCTEXT("Drowsebell", "Drowsebell"),    ESort::Herb, In(B::Maw, B::KelpGardens, B::Town) | Rootwell, FLinearColor(0.70f, 0.45f, 0.75f) },

		{ TEXT("BrownEel"),    LOCTEXT("BrownEel", "Brown eel"),       ESort::Fish, In(B::DrownedHalls, B::KelpGardens, B::InkArchive), FLinearColor(0.45f, 0.32f, 0.20f) },
		{ TEXT("LampCrab"),    LOCTEXT("LampCrab", "Lamp crab"),       ESort::Fish, In(B::BoilerDeeps, B::GlassReef, B::Town), FLinearColor(0.95f, 0.45f, 0.20f) },
		{ TEXT("Herring"),     LOCTEXT("Herring", "Herring"),          ESort::Fish, Everywhere, FLinearColor(0.65f, 0.72f, 0.80f) },
		{ TEXT("GlassShrimp"), LOCTEXT("GlassShrimp", "Glass shrimp"), ESort::Fish, In(B::GlassReef, B::StarVault, B::FrostedPumps) | Salt, FLinearColor(0.80f, 0.95f, 0.95f) },
		{ TEXT("BlindCarp"),   LOCTEXT("BlindCarp", "Blind carp"),     ESort::Fish, In(B::Maw, B::DrownedHalls, B::BoilerDeeps) | Rootwell, FLinearColor(0.80f, 0.72f, 0.62f) },
		{ TEXT("Mussel"),      LOCTEXT("Mussel", "Black mussel"),      ESort::Fish, Everywhere, FLinearColor(0.20f, 0.22f, 0.30f) },

		{ TEXT("Mothdown"),    LOCTEXT("Mothdown", "Moth down"),       ESort::Beast, Everywhere, FLinearColor(0.85f, 0.80f, 0.72f) },
		{ TEXT("HoneyWax"),    LOCTEXT("HoneyWax", "Honey wax"),       ESort::Beast, Everywhere, FLinearColor(0.95f, 0.70f, 0.20f) },
		{ TEXT("MarrowBone"),  LOCTEXT("MarrowBone", "Marrow bone"),   ESort::Beast, In(B::Maw, B::DrownedHalls, B::BoilerDeeps, B::FrostedPumps), FLinearColor(0.90f, 0.86f, 0.76f) },
		{ TEXT("Hopperleg"),   LOCTEXT("Hopperleg", "Hopper leg"),     ESort::Beast, In(B::KelpGardens, B::GlassReef, B::Maw), FLinearColor(0.50f, 0.65f, 0.25f) },
		{ TEXT("SmokeFat"),    LOCTEXT("SmokeFat", "Smoked fat"),      ESort::Beast, In(B::BoilerDeeps, B::Town, B::InkArchive), FLinearColor(0.70f, 0.52f, 0.35f) },
		{ TEXT("QuillEgg"),    LOCTEXT("QuillEgg", "Speckled egg"),    ESort::Beast, In(B::StarVault, B::Town, B::InkArchive), FLinearColor(0.82f, 0.85f, 0.75f) },
		{ TEXT("Magpiecrumb"), LOCTEXT("Magpiecrumb", "Nest sugar"),   ESort::Beast, In(B::StarVault, B::GlassReef, B::KelpGardens), FLinearColor(1.0f, 0.90f, 0.75f) },
	};
	return Table;
}

const GloamKitchen::FFood* GloamKitchen::FindFood(FName Id) { return Foods().FindByPredicate([Id](const FFood& One) { return One.Id == Id; }); }

TArray<FName> GloamKitchen::Found(ESort Sort, int32 Biome, int32 Seed, int32 Count)
{
	TArray<FName> Own, Any, Out;
	for (const FFood& One : Foods())
	{
		if (One.Sort != Sort) { continue; }
		if (One.Regions == GloamKitchenLocal::Everywhere) { Any.Add(One.Id); }
		else if ((One.Regions & GloamAtlas::Mask(static_cast<EGloamBiome>(FMath::Clamp(Biome, 0, GloamCount<EGloamBiome>() - 1)))) != 0) { Own.Add(One.Id); }
	}
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x6E2Bu)));
	while (Out.Num() < Count && Own.Num() + Any.Num() > 0)
	{
		// The region's own first: that is why one goes there.
		TArray<FName>& From = Any.Num() == 0 || (Own.Num() > 0 && Rng.FRand() < 0.65f) ? Own : Any;
		const int32 At = Rng.RandRange(0, From.Num() - 1);
		Out.Add(From[At]);
		if (Own.Num() + Any.Num() > 1) { From.RemoveAt(At); }
	}
	return Out;
}

// ---------------------------------------------------------------- Dishes and brews

const TArray<GloamKitchen::FMeal>& GloamKitchen::Meals()
{
	static const TArray<FMeal> Table =
	{
		{ TEXT("EelBroth"),       LOCTEXT("EelBroth", "Eel broth"),             LOCTEXT("EelBrothD", "Volt still hurts, but it no longer jolts you."), TEXT("BrownEel") },
		{ TEXT("SaltHerring"),    LOCTEXT("SaltHerring", "Salted herring"),     LOCTEXT("SaltHerringD", "Brine still hurts, but it no longer slows you."), TEXT("Herring") },
		{ TEXT("AshBread"),       LOCTEXT("AshBread", "Ash bread"),             LOCTEXT("AshBreadD", "You no longer burn on when ember has struck you."), TEXT("Lampmoss") },
		{ TEXT("PepperCrab"),     LOCTEXT("PepperCrab", "Pepper crab"),         LOCTEXT("PepperCrabD", "Your first blow at each foe sets it alight."), TEXT("LampCrab") },
		{ TEXT("GlassNoodles"),   LOCTEXT("GlassNoodles", "Glass noodles"),     LOCTEXT("GlassNoodlesD", "Every tenth blow bursts and strikes all who stand close."), TEXT("Glasswort") },
		{ TEXT("CoalCakes"),      LOCTEXT("CoalCakes", "Coal cakes"),           LOCTEXT("CoalCakesD", "Foes that fall while they burn go off, and hurt the others."), TEXT("Coalpepper") },
		{ TEXT("LoudChowder"),    LOCTEXT("LoudChowder", "Loud chowder"),       LOCTEXT("LoudChowderD", "The first foe to fall in a fight pins the others for a second."), TEXT("Mussel") },
		{ TEXT("NettlePie"),      LOCTEXT("NettlePie", "Nettle pie"),           LOCTEXT("NettlePieD", "Who strikes you from close by is stung in return."), TEXT("Hallnettle") },
		{ TEXT("MarrowToast"),    LOCTEXT("MarrowToast", "Marrow toast"),       LOCTEXT("MarrowToastD", "Below a third of your health no blow can push you about."), TEXT("MarrowBone") },
		{ TEXT("HopperStew"),     LOCTEXT("HopperStew", "Hopper stew"),         LOCTEXT("HopperStewD", "A dodge at the last moment is ready again at once."), TEXT("Hopperleg") },
		{ TEXT("LanternJelly"),   LOCTEXT("LanternJelly", "Lantern jelly"),     LOCTEXT("LanternJellyD", "A dodge at the last moment gives 15 of your gauge back."), TEXT("GlassShrimp") },
		{ TEXT("SmokedDumpling"), LOCTEXT("SmokedDumpling", "Smoked dumplings"), LOCTEXT("SmokedDumplingD", "Who stands beside you when you dodge strikes more weakly for 2 s."), TEXT("SmokeFat") },
		{ TEXT("MossSoup"),       LOCTEXT("MossSoup", "Moss soup"),             LOCTEXT("MossSoupD", "Out of a fight, standing still mends you slowly, up to 60%."), TEXT("Wallmint") },
		{ TEXT("SugaredKelp"),    LOCTEXT("SugaredKelp", "Sugared kelp"),       LOCTEXT("SugaredKelpD", "Every chest and every hidden room mends a tenth of your health."), TEXT("SweetKelp") },
		{ TEXT("QuietPorridge"),  LOCTEXT("QuietPorridge", "Quiet porridge"),   LOCTEXT("QuietPorridgeD", "Sleepers hear you only from half as far."), TEXT("Drowsebell") },
		{ TEXT("StarGruel"),      LOCTEXT("StarGruel", "Star gruel"),           LOCTEXT("StarGruelD", "You wake knowing where each hatch lies: it is on the map."), TEXT("Starseed") },
		{ TEXT("MagpiePudding"),  LOCTEXT("MagpiePudding", "Magpie pudding"),   LOCTEXT("MagpiePuddingD", "Filings, tonics and parts come to you from far away."), TEXT("Magpiecrumb") },
		{ TEXT("SmugglersPot"),   LOCTEXT("SmugglersPot", "Smuggler's pot"),    LOCTEXT("SmugglersPotD", "The first tonic you drink on each floor is not used up."), TEXT("BlindCarp") },
		{ TEXT("SailorsHash"),    LOCTEXT("SailorsHash", "Old sailor's hash"),  LOCTEXT("SailorsHashD", "Once, a blow that would fell you leaves you standing."), TEXT("Saltroot"), false, 1 },
		{ TEXT("EggInFrost"),     LOCTEXT("EggInFrost", "Egg in frost"),        LOCTEXT("EggInFrostD", "A tonic also puts a cold ring round you that slows whoever is near."), TEXT("Frostfennel") },

		// The first four are those of the garden at the harbour, and do the same.
		{ TEXT("Red"),    LOCTEXT("Red", "Red brew"),       LOCTEXT("RedD", "Heals more than a tonic, but slowly."), TEXT("Coalpepper"), true },
		{ TEXT("Blue"),   LOCTEXT("Blue", "Blue brew"),     LOCTEXT("BlueD", "Fills your gauge, and heals a little."), TEXT("Glasswort"), true },
		{ TEXT("Still"),  LOCTEXT("Still", "Still brew"),   LOCTEXT("StillD", "Nothing can hurt you for a second."), TEXT("Drowsebell"), true },
		{ TEXT("Salt"),   LOCTEXT("Salt", "Salt brew"),     LOCTEXT("SaltD", "Your next reaction strikes twice as hard."), TEXT("Saltroot"), true },
		{ TEXT("Smoke"),  LOCTEXT("Smoke", "Smoke flask"),  LOCTEXT("SmokeD", "Who is near stands still for a moment and strikes weakly."), TEXT("SmokeFat"), true },
		{ TEXT("Light"),  LOCTEXT("Light", "Light flask"),  LOCTEXT("LightD", "A flash cuts off every blow round you and shows the rooms near by."), TEXT("Lampmoss"), true },
		{ TEXT("Calm"),   LOCTEXT("Calm", "Honey flask"),   LOCTEXT("CalmD", "Beasts near you lie down and sleep."), TEXT("HoneyWax"), true },
		{ TEXT("Rinse"),  LOCTEXT("Rinse", "Mint rinse"),   LOCTEXT("RinseD", "Washes off fire, cold and volt, and keeps them off for 5 s."), TEXT("Wallmint"), true },
	};
	return Table;
}

const TArray<GloamKitchen::FMeal>& GloamKitchen::Plain()
{
	static const TArray<FMeal> Table =
	{
		{ TEXT("Broth"),    LOCTEXT("Broth", "Thin broth"),       LOCTEXT("BrothD", "Your gauge fills a tenth faster."), FName() },
		{ TEXT("Toast"),    LOCTEXT("Toast", "Toast"),            LOCTEXT("ToastD", "You walk 3% faster."), FName() },
		{ TEXT("Porridge"), LOCTEXT("Porridge", "Porridge"),      LOCTEXT("PorridgeD", "4% more health."), FName() },
	};
	return Table;
}

const GloamKitchen::FMeal* GloamKitchen::FindMeal(FName Id)
{
	const FMeal* Out = Meals().FindByPredicate([Id](const FMeal& One) { return One.Id == Id; });
	return Out ? Out : Plain().FindByPredicate([Id](const FMeal& One) { return One.Id == Id; });
}

FName GloamKitchen::SecondOf(int32 HeroSeed, FName Meal)
{
	const int32 At = Meals().IndexOfByPredicate([Meal](const FMeal& One) { return One.Id == Meal; });
	return At == INDEX_NONE ? FName() : GloamKitchenLocal::SecondsOf(HeroSeed)[At];
}

FName GloamKitchen::MealOf(int32 HeroSeed, FName A, FName B)
{
	const TArray<FName>& Seconds = GloamKitchenLocal::SecondsOf(HeroSeed);
	for (int32 At = 0; At < Meals().Num(); ++At)
	{
		const FName First = Meals()[At].First;
		if ((First == A && Seconds[At] == B) || (First == B && Seconds[At] == A)) { return Meals()[At].Id; }
	}
	return FName();
}

bool GloamKitchen::IsHalf(int32 HeroSeed, FName A, FName B)
{
	return MealOf(HeroSeed, A, B).IsNone() && Meals().ContainsByPredicate([A, B](const FMeal& One) { return One.First == A || One.First == B; });
}

// ---------------------------------------------------------------- The bag and the pot

int32 GloamKitchen::Have(const FGloamTradesSave& Save, FName Food) { const int32* Count = Save.Larder.Find(Food); return Count ? *Count : 0; }

int32 GloamKitchen::HaveAny(const FGloamTradesSave& Save, ESort Sort)
{
	int32 Out = 0;
	for (const FFood& One : Foods()) { Out += One.Sort == Sort ? Have(Save, One.Id) : 0; }
	return Out;
}

void GloamKitchen::Put(FGloamTradesSave& Save, FName Food, int32 Count)
{
	if (!FindFood(Food) || Count == 0) { return; }
	int32& Now = Save.Larder.FindOrAdd(Food);
	Now = FMath::Clamp(Now + Count, 0, FGloamTradesSave::MostOfAKind);
}

bool GloamKitchen::TakeAny(FGloamTradesSave& Save, ESort Sort, int32 Count)
{
	if (HaveAny(Save, Sort) < Count) { return false; }
	for (int32 Taken = 0; Taken < Count; ++Taken)
	{
		FName Most;
		for (const FFood& One : Foods()) { if (One.Sort == Sort && Have(Save, One.Id) > Have(Save, Most)) { Most = One.Id; } }
		--Save.Larder.FindOrAdd(Most);
	}
	return true;
}

bool GloamKitchen::Knows(const FGloamTradesSave& Save, FName Meal) { return Save.Dishes.Contains(Meal); }
bool GloamKitchen::Tried(const FGloamTradesSave& Save, FName A, FName B) { return Save.Failed.Contains(GloamKitchenLocal::PairOf(A, B)); }

bool GloamKitchen::CanCook(const FGloamTradesSave& Save, int32 HeroSeed, FName Meal)
{
	const FMeal* Row = FindMeal(Meal);
	if (!Row) { return false; }
	return Row->First.IsNone() || (Knows(Save, Meal) && Have(Save, Row->First) > 0 && Have(Save, SecondOf(HeroSeed, Meal)) > 0);
}

GloamKitchen::ETry GloamKitchen::Try(FGloamTradesSave& Save, int32 HeroSeed, FName A, FName B, FName& OutMeal)
{
	OutMeal = FName();
	if (A == B || Have(Save, A) <= 0 || Have(Save, B) <= 0) { return ETry::NotThere; }
	--Save.Larder.FindOrAdd(A);
	--Save.Larder.FindOrAdd(B);
	OutMeal = MealOf(HeroSeed, A, B);
	if (const FMeal* Row = OutMeal.IsNone() ? nullptr : FindMeal(OutMeal))
	{
		Save.Dishes.AddUnique(OutMeal);
		return Row->bBrew ? ETry::Brew : ETry::Dish;
	}
	Save.Failed.AddUnique(GloamKitchenLocal::PairOf(A, B));
	OutMeal = Plain()[0].Id;
	return IsHalf(HeroSeed, A, B) ? ETry::Half : ETry::Nothing;
}

FName GloamKitchen::Teach(FGloamTradesSave& Save, int32 Seed)
{
	TArray<FName> Left;
	for (const FMeal& One : Meals()) { if (!Knows(Save, One.Id)) { Left.Add(One.Id); } }
	if (Left.Num() == 0) { return FName(); }
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x7EACu)));
	const FName Out = Left[Rng.RandRange(0, Left.Num() - 1)];
	Save.Dishes.Add(Out);
	return Out;
}

void GloamKitchen::KnowFromBirth(FGloamTradesSave& Save, int32 HeroSeed, int32 Count)
{
	for (int32 At = 0; At < Count; ++At) { Teach(Save, static_cast<int32>(HashCombine(static_cast<uint32>(HeroSeed), static_cast<uint32>(At)))); }
}

// ---------------------------------------------------------------- Eaten and drunk

bool GloamKitchen::IsEaten(const FGloamTradesSave& Save, FName Meal)
{
	if (Save.Dish.IsNone() || Save.Dish != Meal) { return false; }
	const FMeal* Row = FindMeal(Meal);
	return Row && (Row->Uses == 0 || Save.DishSpent < Row->Uses);
}

bool GloamKitchen::Spend(FGloamTradesSave& Save, FName Meal)
{
	if (!IsEaten(Save, Meal)) { return false; }
	++Save.DishSpent;
	return true;
}

FName GloamKitchen::NextFlask(const FGloamTradesSave& Save, int32 Tonics) { return Tonics > 0 && Save.Flasks.Num() > 0 ? Save.Flasks[0] : FName(); }

bool GloamKitchen::FillFlask(FGloamTradesSave& Save, FName Brew)
{
	const FMeal* Row = FindMeal(Brew);
	if (!Row || !Row->bBrew || Save.Flasks.Num() >= FGloamTradesSave::MostFlasks) { return false; }
	Save.Flasks.Add(Brew);
	return true;
}

FName GloamKitchen::DrinkFlask(FGloamTradesSave& Save)
{
	if (Save.Flasks.Num() == 0) { return FName(); }
	const FName Out = Save.Flasks[0];
	Save.Flasks.RemoveAt(0);
	return Out;
}

void GloamKitchen::Homecoming(FGloamTradesSave& Save)
{
	Save.Dish = FName();
	Save.DishSpent = 0;
}

#undef LOCTEXT_NAMESPACE
