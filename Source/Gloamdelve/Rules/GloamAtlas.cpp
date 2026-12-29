#include "Rules/GloamAtlas.h"

namespace GloamAtlasLocal
{
	using B = EGloamBiome;
	using S = EGloamShape5;
	using W = EGloamWeather;

	// The colours in the chart are specified as sRGB swatches. Rendering uses linear values.
	FLinearColor Colour(uint32 RGB)
	{
		return FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(RGB >> 16), static_cast<uint8>(RGB >> 8), static_cast<uint8>(RGB)));
	}

	constexpr FGloamBiomeMask Bit(B Biome) { return GloamAtlas::Seal(Biome); }
}

const GloamAtlas::FLand* GloamAtlas::Find(EGloamBiome Biome)
{
	using namespace GloamAtlasLocal;
	if (!IsDeep(Biome)) { return nullptr; }
	static const FLand Lands[] =
	{
		{ B::AshQuay, TEXT("AshQuay"), B::BoilerDeeps, B::Town, S::Islands, S::Streets, W::Wind,
			Colour(0xff8644), Colour(0x5ee7ff), Colour(0x381923), 0.32f, 0.34f },
		{ B::PearlCourt, TEXT("PearlCourt"), B::GlassReef, B::Town, S::TwinHalls, S::GreatRoom, W::Fog,
			Colour(0xffbfeb), Colour(0x9ce6ff), Colour(0x361743), 0.52f, 0.42f },
		{ B::BlackOrchard, TEXT("BlackOrchard"), B::Rootwell, B::KelpGardens, S::Spiral, S::River, W::Rain,
			Colour(0xc2ff64), Colour(0xf3abff), Colour(0x182014), 0.68f, 0.63f },
		{ B::WhiteFerry, TEXT("WhiteFerry"), B::FrostedPumps, B::Salt, S::Islands, S::LongCut, W::Snow,
			Colour(0x84fff4), Colour(0xe1edff), Colour(0x143144), 0.24f, 0.34f },
		{ B::BrassAbbey, TEXT("BrassAbbey"), B::StarVault, B::BoilerDeeps, S::GreatRoom, S::TwinHalls, W::HotSun,
			Colour(0xffd265), Colour(0x65dacf), Colour(0x342014), 0.72f, 0.65f },
		{ B::MoonMarket, TEXT("MoonMarket"), B::Town, B::InkArchive, S::Streets, S::Quarter, W::Rain,
			Colour(0xfe8de8), Colour(0x62ecca), Colour(0x150d3f), 0.35f, 0.44f },
		{ B::CoralGrave, TEXT("CoralGrave"), B::KelpGardens, B::GlassReef, S::River, S::TwinHalls, W::Fog,
			Colour(0xff9c91), Colour(0x8eebff), Colour(0x163545), 0.43f, 0.42f },
		{ B::StormLoom, TEXT("StormLoom"), B::BoilerDeeps, B::FrostedPumps, S::LongCut, S::Spiral, W::Storm,
			Colour(0x78bfff), Colour(0xfae075), Colour(0x1c2044), 0.59f, 0.55f },
		{ B::PaleLibrary, TEXT("PaleLibrary"), B::InkArchive, B::FrostedPumps, S::TwinHalls, S::Streets, W::Snow,
			Colour(0xafddff), Colour(0xffe3ac), Colour(0x1a2a3b), 0.72f, 0.66f },
		{ B::Hive, TEXT("Hive"), B::Maw, B::BoilerDeeps, S::Hive, S::GreatRoom, W::HotSun,
			Colour(0xffcd55), Colour(0xff845c), Colour(0x392213), 0.64f, 0.72f },
		{ B::StarPrison, TEXT("StarPrison"), B::StarVault, B::GlassReef, S::Spiral, S::Islands, W::Storm,
			Colour(0xc195ff), Colour(0x77deff), Colour(0x13092a), 0.68f, 0.62f },
		{ B::EmberMill, TEXT("EmberMill"), B::InkArchive, B::BoilerDeeps, S::River, S::LongCut, W::Wind,
			Colour(0xff7843), Colour(0xfae574), Colour(0x3f1714), 0.57f, 0.48f },
		{ B::LanternFen, TEXT("LanternFen"), B::KelpGardens, B::Maw, S::River, S::Islands, W::Rain,
			Colour(0xb8fa6b), Colour(0xffec96), Colour(0x112c26), 0.30f, 0.27f },
		{ B::BoneFlats, TEXT("BoneFlats"), B::Salt, B::Maw, S::GreatRoom, S::Islands, W::HotSun,
			Colour(0xffdba3), Colour(0xf58c5b), Colour(0x3e2b1a), 0.26f, 0.24f },
		{ B::EchoWells, TEXT("EchoWells"), B::Rootwell, B::StarVault, S::Spiral, S::TwinHalls, W::Fog,
			Colour(0x77dfec), Colour(0xffd39c), Colour(0x0b2531), 0.86f, 0.78f },
		{ B::NeedleSea, TEXT("NeedleSea"), B::GlassReef, B::FrostedPumps, S::Islands, S::River, W::Snow,
			Colour(0xa9f3ff), Colour(0x85bfff), Colour(0x152e4b), 0.28f, 0.32f },
		{ B::TarWharf, TEXT("TarWharf"), B::Town, B::BoilerDeeps, S::Streets, S::River, W::Rain,
			Colour(0xff9b55), Colour(0xffefba), Colour(0x211626), 0.34f, 0.33f },
		{ B::TideClock, TEXT("TideClock"), B::StarVault, B::Salt, S::TwinHalls, S::Spiral, W::Wind,
			Colour(0xffe983), Colour(0x79e6f4), Colour(0x102541), 0.64f, 0.71f },
		{ B::LastLight, TEXT("LastLight"), B::Salt, B::KelpGardens, S::Islands, S::GreatRoom, W::Fog,
			Colour(0x61ffd7), Colour(0xffb7ea), Colour(0x112042), 0.33f, 0.41f },
		{ B::SableDelta, TEXT("SableDelta"), B::InkArchive, B::Maw, S::River, S::Quarter, W::Rain,
			Colour(0x97d6d8), Colour(0xff7198), Colour(0x1d153c), 0.43f, 0.41f },
		{ B::OpalMine, TEXT("OpalMine"), B::GlassReef, B::Salt, S::LongCut, S::SiltCaves, W::HotSun,
			Colour(0xe9a3ff), Colour(0x70ffda), Colour(0x280b3d), 0.83f, 0.73f },
		{ B::CrowsNest, TEXT("CrowsNest"), B::Town, B::StarVault, S::Islands, S::Causeways, W::Storm,
			Colour(0x94c1ff), Colour(0xffef9e), Colour(0x121b37), 0.84f, 0.71f },
		{ B::VerdantEngine, TEXT("VerdantEngine"), B::BoilerDeeps, B::Rootwell, S::Hive, S::Spiral, W::Wind,
			Colour(0xbcff72), Colour(0xffaf47), Colour(0x122412), 0.68f, 0.63f },
		{ B::RimeTemple, TEXT("RimeTemple"), B::FrostedPumps, B::InkArchive, S::GreatRoom, S::River, W::Snow,
			Colour(0x7ff3ff), Colour(0xffc67e), Colour(0x121c34), 0.56f, 0.53f },
		{ B::SunkenThrone, TEXT("SunkenThrone"), B::DrownedHalls, B::StarVault, S::TwinHalls, S::Galleries, W::Fog,
			Colour(0xffdb68), Colour(0x78cfff), Colour(0x121636), 0.75f, 0.72f },
		{ B::WhaleRoad, TEXT("WhaleRoad"), B::DrownedHalls, B::Maw, S::Causeways, S::LongCut, W::Fog,
			Colour(0x7ce8ff), Colour(0xf2d695), Colour(0x102643), 0.42f, 0.48f },
		{ B::CopperMarsh, TEXT("CopperMarsh"), B::KelpGardens, B::BoilerDeeps, S::River, S::Hive, W::Rain,
			Colour(0x91fff2), Colour(0xf59a51), Colour(0x173932), 0.35f, 0.46f },
		{ B::MirrorDock, TEXT("MirrorDock"), B::GlassReef, B::Town, S::TwinHalls, S::Causeways, W::Rain,
			Colour(0xc7eeff), Colour(0x8ca8ff), Colour(0x241848), 0.46f, 0.39f },
		{ B::KilnBay, TEXT("KilnBay"), B::BoilerDeeps, B::Salt, S::Quarter, S::GreatRoom, W::HotSun,
			Colour(0xff8d43), Colour(0xffc8a7), Colour(0x3d1a20), 0.59f, 0.58f },
		{ B::PoppyBanks, TEXT("PoppyBanks"), B::KelpGardens, B::Rootwell, S::Rings, S::River, W::Wind,
			Colour(0xff6271), Colour(0xfff58c), Colour(0x311924), 0.32f, 0.53f },
		{ B::CompassCourt, TEXT("CompassCourt"), B::StarVault, B::Town, S::GreatRoom, S::Rings, W::Storm,
			Colour(0xffce6a), Colour(0x74faff), Colour(0x20244a), 0.44f, 0.47f },
		{ B::MothBelfry, TEXT("MothBelfry"), B::InkArchive, B::StarVault, S::Spiral, S::Hive, W::Wind,
			Colour(0xe89fff), Colour(0xfdd67f), Colour(0x251438), 0.68f, 0.72f },
		{ B::CandleDrift, TEXT("CandleDrift"), B::DrownedHalls, B::GlassReef, S::Islands, S::Rings, W::Fog,
			Colour(0xffcd69), Colour(0xf7856b), Colour(0x3b1d29), 0.31f, 0.39f },
		{ B::JettyNine, TEXT("JettyNine"), B::Town, B::BoilerDeeps, S::Streets, S::Causeways, W::Storm,
			Colour(0xf2b454), Colour(0x9dfffe), Colour(0x2e2f38), 0.65f, 0.55f },
		{ B::EelRun, TEXT("EelRun"), B::DrownedHalls, B::BoilerDeeps, S::LongCut, S::River, W::Rain,
			Colour(0x3af8f0), Colour(0xf6ec7d), Colour(0x09272b), 0.46f, 0.53f },
		{ B::LilySteps, TEXT("LilySteps"), B::KelpGardens, B::Salt, S::River, S::SiltCaves, W::Rain,
			Colour(0xf495e5), Colour(0xadff9e), Colour(0x0c342b), 0.62f, 0.69f },
		{ B::Sundial, TEXT("Sundial"), B::Salt, B::StarVault, S::Rings, S::Spiral, W::HotSun,
			Colour(0xffe28f), Colour(0xff9367), Colour(0x3a2a15), 0.40f, 0.55f },
		{ B::MarbleBaths, TEXT("MarbleBaths"), B::GlassReef, B::DrownedHalls, S::Galleries, S::GreatRoom, W::Fog,
			Colour(0x82eeff), Colour(0xfff6dc), Colour(0x133947), 0.51f, 0.46f },
		{ B::GullRookery, TEXT("GullRookery"), B::Salt, B::Town, S::Islands, S::Hive, W::Wind,
			Colour(0xffebac), Colour(0x97dfff), Colour(0x2a374d), 0.70f, 0.68f },
		{ B::Fumarole, TEXT("Fumarole"), B::BoilerDeeps, B::Maw, S::SiltCaves, S::LongCut, W::HotSun,
			Colour(0xdff951), Colour(0xffb864), Colour(0x2d3015), 0.44f, 0.37f },
		{ B::SpindleWood, TEXT("SpindleWood"), B::Rootwell, B::KelpGardens, S::Hive, S::Rings, W::Rain,
			Colour(0xadff72), Colour(0xffbc78), Colour(0x222e1a), 0.53f, 0.64f },
		{ B::RubyFissure, TEXT("RubyFissure"), B::GlassReef, B::BoilerDeeps, S::LongCut, S::TwinHalls, W::HotSun,
			Colour(0xff5a83), Colour(0xf4a76a), Colour(0x41142b), 0.63f, 0.52f },
		{ B::PaperFleet, TEXT("PaperFleet"), B::InkArchive, B::DrownedHalls, S::Causeways, S::Islands, W::Wind,
			Colour(0xffdab0), Colour(0x9bd8ff), Colour(0x232f43), 0.35f, 0.43f },
		{ B::Cistern, TEXT("Cistern"), B::DrownedHalls, B::Town, S::Rings, S::Galleries, W::Rain,
			Colour(0x77afff), Colour(0xf1eda1), Colour(0x151849), 0.70f, 0.73f },
		{ B::CoralKilns, TEXT("CoralKilns"), B::GlassReef, B::KelpGardens, S::Hive, S::SiltCaves, W::HotSun,
			Colour(0xff8169), Colour(0x91f5e0), Colour(0x432332), 0.52f, 0.44f },
		{ B::ReefHunt, TEXT("ReefHunt"), B::Maw, B::Town, S::Quarter, S::Causeways, W::Wind,
			Colour(0xecb974), Colour(0xf85e71), Colour(0x382426), 0.43f, 0.47f },
		{ B::WindFarm, TEXT("WindFarm"), B::Town, B::Salt, S::Streets, S::Islands, W::Wind,
			Colour(0xf9f59b), Colour(0xb6fff7), Colour(0x273c42), 0.61f, 0.59f },
		{ B::UrchinBed, TEXT("UrchinBed"), B::KelpGardens, B::GlassReef, S::SiltCaves, S::Rings, W::Fog,
			Colour(0xc376ff), Colour(0x78f6f0), Colour(0x321452), 0.39f, 0.53f },
		{ B::AmberWake, TEXT("AmberWake"), B::Rootwell, B::Maw, S::Hive, S::LongCut, W::HotSun,
			Colour(0xffb235), Colour(0xf2f990), Colour(0x402c11), 0.53f, 0.63f },
		{ B::ChalkMaze, TEXT("ChalkMaze"), B::Salt, B::InkArchive, S::Galleries, S::SiltCaves, W::Wind,
			Colour(0xefebcb), Colour(0x8ccaf3), Colour(0x2e3445), 0.48f, 0.55f },
		{ B::MoonPool, TEXT("MoonPool"), B::StarVault, B::DrownedHalls, S::GreatRoom, S::Spiral, W::Fog,
			Colour(0xc5eaff), Colour(0x999bff), Colour(0x181239), 0.42f, 0.58f },
		{ B::PumiceReach, TEXT("PumiceReach"), B::BoilerDeeps, B::DrownedHalls, S::Islands, S::SiltCaves, W::Storm,
			Colour(0xbaaeff), Colour(0xff9964), Colour(0x221939), 0.39f, 0.35f },
		{ B::DyeWorks, TEXT("DyeWorks"), B::InkArchive, B::Town, S::Quarter, S::River, W::Rain,
			Colour(0x728aff), Colour(0xfd89e0), Colour(0x1e114a), 0.55f, 0.52f },
		{ B::SwordGarden, TEXT("SwordGarden"), B::Rootwell, B::Salt, S::Galleries, S::Rings, W::Wind,
			Colour(0xb4f8aa), Colour(0xe9efff), Colour(0x162e2a), 0.49f, 0.39f },
		{ B::Icebreaker, TEXT("Icebreaker"), B::FrostedPumps, B::Town, S::Causeways, S::TwinHalls, W::Snow,
			Colour(0x97d9ff), Colour(0xf7ebbb), Colour(0x182946), 0.61f, 0.51f },
		{ B::ConchHall, TEXT("ConchHall"), B::GlassReef, B::InkArchive, S::Spiral, S::GreatRoom, W::Fog,
			Colour(0xfeaebe), Colour(0xcffbfc), Colour(0x3f223d), 0.43f, 0.55f },
		{ B::SharkTeeth, TEXT("SharkTeeth"), B::Maw, B::Salt, S::LongCut, S::Causeways, W::Storm,
			Colour(0xf48d82), Colour(0xb8edf8), Colour(0x33151f), 0.48f, 0.43f },
		{ B::OysterBanks, TEXT("OysterBanks"), B::DrownedHalls, B::Salt, S::Quarter, S::Islands, W::Rain,
			Colour(0xfbc6ed), Colour(0xc7ffc5), Colour(0x293b3d), 0.41f, 0.59f },
		{ B::ThunderHead, TEXT("ThunderHead"), B::FrostedPumps, B::StarVault, S::Causeways, S::GreatRoom, W::Storm,
			Colour(0xc0a9ff), Colour(0x8affff), Colour(0x191835), 0.69f, 0.65f },
		{ B::GlassComet, TEXT("GlassComet"), B::StarVault, B::GlassReef, S::Spiral, S::LongCut, W::Snow,
			Colour(0x76ffc3), Colour(0xfbc6ff), Colour(0x132933), 0.65f, 0.71f },
		{ B::WorldAnchor, TEXT("WorldAnchor"), B::DrownedHalls, B::StarVault, S::GreatRoom, S::Causeways, W::Storm,
			Colour(0xffb85d), Colour(0x83edff), Colour(0x231732), 0.68f, 0.74f },
	};
	static_assert(UE_ARRAY_COUNT(Lands) == NewRegions, "One land for every region beyond the first eleven");
	return &Lands[GloamIndex(Biome) - OldRegions];
}

EGloamBiome GloamAtlas::Stone(EGloamBiome Biome)
{
	const FLand* Land = Find(Biome);
	return Land ? Land->Stone : Biome;
}

EGloamBiome GloamAtlas::Guest(EGloamBiome Biome)
{
	const FLand* Land = Find(Biome);
	return Land ? Land->Guest : Biome;
}

FGloamBiomeMask GloamAtlas::Mask(EGloamBiome Biome)
{
	using GloamAtlasLocal::Bit;
	const FLand* Land = Find(Biome);
	return Land ? Bit(Biome) | Bit(Land->Stone) | Bit(Land->Guest) : Bit(Biome);
}

FGloamBiomeMask GloamAtlas::Extend(FGloamBiomeMask Regions)
{
	if (Regions == 0u || Regions == FGloamBiomeMask::Full()) { return Regions; }
	FGloamBiomeMask Expanded = Regions;
	for (int32 Id = OldRegions; Id < GloamCount<EGloamBiome>(); ++Id)
	{
		if ((Mask(static_cast<EGloamBiome>(Id)) & Regions) != 0u) { Expanded |= FGloamBiomeMask::Bit(Id); }
	}
	return Expanded;
}

bool GloamAtlas::Belongs(EGloamBiome Here, EGloamBiome From)
{
	return (Mask(Here) & GloamAtlasLocal::Bit(From)) != 0u;
}

FName GloamAtlas::Landmark(EGloamBiome Biome)
{
	const FLand* Land = Find(Biome);
	return Land ? FName(*FString::Printf(TEXT("SM_Vigil_%s"), Land->Key)) : FName();
}

FName GloamAtlas::Sconce(EGloamBiome Biome)
{
	const FLand* Land = Find(Biome);
	return Land ? FName(*FString::Printf(TEXT("SM_Sconce_%s"), Land->Key)) : FName();
}

EGloamMote GloamAtlas::Drift(EGloamBiome Biome)
{
	static constexpr EGloamMote Flecks[] = {
		EGloamMote::Ember, // AshQuay
		EGloamMote::Bubble, // PearlCourt
		EGloamMote::Leaf, // BlackOrchard
		EGloamMote::Frost, // WhiteFerry
		EGloamMote::Glint, // BrassAbbey
		EGloamMote::Star, // MoonMarket
		EGloamMote::Bubble, // CoralGrave
		EGloamMote::Spark, // StormLoom
		EGloamMote::Page, // PaleLibrary
		EGloamMote::Spore, // Hive
		EGloamMote::Star, // StarPrison
		EGloamMote::Coal, // EmberMill
		EGloamMote::Spore, // LanternFen
		EGloamMote::Dust, // BoneFlats
		EGloamMote::Glint, // EchoWells
		EGloamMote::Frost, // NeedleSea
		EGloamMote::Ember, // TarWharf
		EGloamMote::Spark, // TideClock
		EGloamMote::Glint, // LastLight
		EGloamMote::Page, // SableDelta
		EGloamMote::Glint, // OpalMine
		EGloamMote::Feather, // CrowsNest
		EGloamMote::Leaf, // VerdantEngine
		EGloamMote::Frost, // RimeTemple
		EGloamMote::Bubble, // SunkenThrone
		EGloamMote::Bubble, // WhaleRoad
		EGloamMote::Spore, // CopperMarsh
		EGloamMote::Glint, // MirrorDock
		EGloamMote::Ember, // KilnBay
		EGloamMote::Leaf, // PoppyBanks
		EGloamMote::Spark, // CompassCourt
		EGloamMote::Feather, // MothBelfry
		EGloamMote::Ember, // CandleDrift
		EGloamMote::Spark, // JettyNine
		EGloamMote::Spark, // EelRun
		EGloamMote::Leaf, // LilySteps
		EGloamMote::Dust, // Sundial
		EGloamMote::Bubble, // MarbleBaths
		EGloamMote::Feather, // GullRookery
		EGloamMote::Coal, // Fumarole
		EGloamMote::Leaf, // SpindleWood
		EGloamMote::Glint, // RubyFissure
		EGloamMote::Page, // PaperFleet
		EGloamMote::Bubble, // Cistern
		EGloamMote::Ember, // CoralKilns
		EGloamMote::Feather, // ReefHunt
		EGloamMote::Dust, // WindFarm
		EGloamMote::Spore, // UrchinBed
		EGloamMote::Glint, // AmberWake
		EGloamMote::Dust, // ChalkMaze
		EGloamMote::Star, // MoonPool
		EGloamMote::Coal, // PumiceReach
		EGloamMote::Page, // DyeWorks
		EGloamMote::Leaf, // SwordGarden
		EGloamMote::Frost, // Icebreaker
		EGloamMote::Bubble, // ConchHall
		EGloamMote::Dust, // SharkTeeth
		EGloamMote::Bubble, // OysterBanks
		EGloamMote::Spark, // ThunderHead
		EGloamMote::Star, // GlassComet
		EGloamMote::Spark, // WorldAnchor
	};
	static_assert(UE_ARRAY_COUNT(Flecks) == NewRegions);
	return IsDeep(Biome) ? Flecks[GloamIndex(Biome) - OldRegions] : EGloamMote::Dust;
}
