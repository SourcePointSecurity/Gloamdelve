#include "Rules/GloamTravels.h"

#include "GloamRules.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamConditions.h"
#include "World/GloamPasts.h"

#define LOCTEXT_NAMESPACE "GloamTravels"

const FGloamTravelEntry* GloamTravels::Of(const FGloamBelowSave& Save, int32 Visit)
{
	// Nearly always the last one.
	for (int32 Index = Save.Travels.Num() - 1; Index >= 0; --Index) { if (Save.Travels[Index].Visit == Visit) { return &Save.Travels[Index]; } }
	return nullptr;
}

FGloamTravelEntry* GloamTravels::Of(FGloamBelowSave& Save, int32 Visit)
{
	return const_cast<FGloamTravelEntry*>(Of(static_cast<const FGloamBelowSave&>(Save), Visit));
}

bool GloamTravels::Begin(FGloamBelowSave& Save, const FGloamTravelEntry& Entry)
{
	if (!Entry.Recipe.IsValid()) { return false; }
	if (const FGloamTravelEntry* Old = Of(Save, Entry.Visit); Old && Old->Recipe.Seed == Entry.Recipe.Seed) { return false; }
	Save.Travels.Add(Entry);
	GloamBelow::TrimTravels(Save);
	return true;
}

bool GloamTravels::IsBetter(const FGloamTravelEntry& Entry, const FGloamItem& Item)
{
	if (!Item.IsValid() || Item.Name.IsEmpty()) { return false; }
	return Entry.BestFind.IsEmpty() || GloamRarityRank(Item.Rarity) > GloamRarityRank(Rarity(Entry));
}

bool GloamTravels::Found(FGloamBelowSave& Save, int32 Visit, const FGloamItem& Item)
{
	FGloamTravelEntry* Entry = Of(Save, Visit);
	if (!Entry || !IsBetter(*Entry, Item)) { return false; }
	Entry->BestFind = Item.Name.Left(120);
	Entry->BestRarity = GloamIndex(Item.Rarity);
	return true;
}

int32 GloamTravels::NumFavourites(const FGloamBelowSave& Save)
{
	int32 Count = 0;
	for (const FGloamTravelEntry& One : Save.Travels) { Count += One.bFavourite ? 1 : 0; }
	return Count;
}

GloamTravels::EMark GloamTravels::Mark(FGloamBelowSave& Save, int32 Index)
{
	if (!Save.Travels.IsValidIndex(Index)) { return EMark::Nothing; }
	FGloamTravelEntry& One = Save.Travels[Index];
	if (One.bFavourite) { One.bFavourite = false; return EMark::Taken; }       // it stays until the next floor asks for its place
	if (NumFavourites(Save) >= FGloamBelowSave::MostFavourites) { return EMark::Full; }
	One.bFavourite = true;
	return EMark::Set;
}

bool GloamTravels::PickOld(const FGloamHeroSave& Hero, int32 Seed, FGloamFloorRecipe& Out)
{
	TArray<const FGloamTravelEntry*, TInlineAllocator<FGloamBelowSave::MostFavourites + 1>> Fit;
	for (const FGloamTravelEntry& One : Hero.Below.Travels)
	{
		if (One.bFavourite && One.Recipe.IsValid() && One.Recipe.Seed != Seed && One.Recipe.Style != GloamIndex(EGloamFloorStyle::Arena)) { Fit.Add(&One); }
	}
	if (Fit.Num() == 0) { return false; }
	Out = Fit[static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x7Bu) % static_cast<uint32>(Fit.Num()))]->Recipe;
	return true;
}

// ---------------------------------------------------------------- Words

EGloamRarity GloamTravels::Rarity(const FGloamTravelEntry& Entry)
{
	return static_cast<EGloamRarity>(FMath::Clamp(Entry.BestRarity, 0, GloamCount<EGloamRarity>() - 1));
}

EGloamBiome GloamTravels::Biome(const FGloamTravelEntry& Entry)
{
	return Entry.Recipe.Biome >= 0 && Entry.Recipe.Biome < GloamCount<EGloamBiome>() ? static_cast<EGloamBiome>(Entry.Recipe.Biome) : static_cast<EGloamBiome>(0);
}

FText GloamTravels::Title(const FGloamTravelEntry& Entry)
{
	const FText Past = Entry.Past.IsNone() || !GloamPasts::Find(Entry.Past) ? FText::GetEmpty() : GloamPasts::FloorName(Entry.Past, Entry.Recipe.Seed);
	return Past.IsEmpty() ? GloamRules::BiomeName(Biome(Entry)) : Past;
}

FText GloamTravels::Place(const FGloamTravelEntry& Entry)
{
	return Entry.Condition.IsNone() || !GloamConditions::Find(Entry.Condition) ? GloamRules::BiomeName(Biome(Entry)) : GloamConditions::Place(Biome(Entry), Entry.Condition);
}

FText GloamTravels::Sky(const FGloamTravelEntry& Entry)
{
	if (Entry.Light == EGloamSkyLight::Roof || Entry.Light >= EGloamSkyLight::Count) { return LOCTEXT("Roof", "Under a roof"); }
	const FText Light = GloamBelow::Name(Entry.Light);
	if (Entry.Weather == EGloamWeather::None || Entry.Weather >= EGloamWeather::Count) { return Light; }
	return FText::Format(LOCTEXT("SkyBoth", "{0}, {1}"), Light, GloamBelow::Name(Entry.Weather));
}

FString GloamTravels::Stay(float Seconds)
{
	const int32 Minutes = FMath::FloorToInt32(FMath::Clamp(FMath::IsFinite(Seconds) ? Seconds : 0.f, 0.f, 3.6e6f) / 60.f);
	if (Minutes < 1) { return TEXT("under a minute"); }
	return Minutes < 60 ? FString::Printf(TEXT("%d min"), Minutes) : FString::Printf(TEXT("%d h %d min"), Minutes / 60, Minutes % 60);
}

#undef LOCTEXT_NAMESPACE
