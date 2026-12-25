// Round five: tells the forecast (World/GloamForecast) which past and which state of the region a floor number holds. From then on the
// book against repeats, the roads of the chart and the variety meter count them like shapes and events. Nothing calls this file: it
// puts itself in when the program starts, and the lists are only asked later.
#include "Rules/GloamConditions.h"
#include "World/GloamForecast.h"
#include "World/GloamPasts.h"

namespace GloamWaysTablesLocal
{
	// Every region has a memory of its own. Never rename: saved in the book.
	FName ListOf(EGloamBiome Biome)
	{
		static const TArray<FName> Names = []()
		{
			TArray<FName> Out;
			for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index) { Out.Add(FName(*(TEXT("Condition.") + GloamForecast::BiomeRow(static_cast<EGloamBiome>(Index)).ToString()))); }
			return Out;
		}();
		return Names.IsValidIndex(GloamIndex(Biome)) ? Names[GloamIndex(Biome)] : FName();
	}

	const bool bTold = []()
	{
		GloamForecast::AddTable(TEXT("Past"), [](int32 Seed, const GloamForecast::FAsk& Ask)
		{
			static const FName List(TEXT("Past"));
			return GloamSeen::FFact(List, GloamPasts::Pick(Ask.Floor, Seed));
		});
		GloamForecast::AddTable(TEXT("Condition"), [](int32 Seed, const GloamForecast::FAsk& Ask)
		{
			return GloamSeen::FFact(ListOf(Ask.Biome), GloamConditions::Pick(Ask.Biome, Ask.Floor, Seed));
		});
		return true;
	}();
}
