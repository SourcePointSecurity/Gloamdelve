#include "GloamHdStone.h"
#include "Rules/GloamAtlas.h"

#include "Gloamdelve.h"
#include "GloamQuality.h"
#include "GloamTypes.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"

namespace GloamHdStoneLocal
{
	TAutoConsoleVariable<int32> DetailSwitch(TEXT("Gloam.Look.DetailedStone"), 1,
		TEXT("1: carved and worn walls, pillars and floors. 0: the simple ones. Takes effect on the next floor"));

	constexpr int32 MostKinds = 3;

	struct FVersions
	{
		FName Rich[MostKinds];                      // none where there is no such version
		FName Light[MostKinds];
	};

	bool IsImported(FName Name)
	{
		return FPackageName::DoesPackageExist(TEXT("/Game/Meshes/") + Name.ToString());
	}

	// Simple piece -> its versions that are really there. Looked up once.
	const TMap<FName, FVersions>& VersionTable()
	{
		static const TMap<FName, FVersions> Table = []()
		{
			TArray<FString> Names;
#define GLOAM_MESH(MeshName, SizeX, SizeY, SizeZ, PivotAt, StandIn, MainMat, Collision) Names.Add(TEXT(#MeshName));
#if __has_include("GloamMeshListHd.inl")          // written by kit_hd_world.py --list; without it the simple pieces stay
#include "GloamMeshListHd.inl"
#endif
#if __has_include("GloamMeshListHdTown.inl")      // the two regions of round four, written by the art4b scripts
#include "GloamMeshListHdTown.inl"
#endif
#if __has_include("GloamMeshListHdMaw.inl")
#include "GloamMeshListHdMaw.inl"
#endif
#if __has_include("GloamMeshListHdLands.inl")     // round five: the Salt Stair and the Rootwell
#include "GloamMeshListHdLands.inl"
#endif
#undef GLOAM_MESH
			TMap<FName, FVersions> Made;
			for (const FString& Name : Names)
			{
				const int32 Cut = Name.Find(TEXT("_HD"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
				if (Cut == INDEX_NONE || !IsImported(FName(*Name))) { continue; }
				FString Tail = Name.Mid(Cut + 3);
				const bool bLight = Tail.RemoveFromStart(TEXT("L"), ESearchCase::CaseSensitive);
				const int32 Slot = Tail.IsEmpty() ? 0 : FCString::Atoi(*Tail) - 1;
				if (Slot < 0 || Slot >= MostKinds) { continue; }
				FVersions& Row = Made.FindOrAdd(FName(*Name.Left(Cut)));
				(bLight ? Row.Light : Row.Rich)[Slot] = FName(*Name);
			}
			// The lands of round five bring the light version of a piece under its plain name, and the second form of their wall as a
			// piece of its own. Here that one becomes the second version of the wall.
			for (const TCHAR* Set : { TEXT("SM_Salt_"), TEXT("SM_Root_") })
			{
				for (TPair<FName, FVersions>& Row : Made)
				{
					if (Row.Key.ToString().StartsWith(Set) && Row.Value.Light[0].IsNone() && IsImported(Row.Key)) { Row.Value.Light[0] = Row.Key; }
				}
				FVersions* First = Made.Find(FName(*FString::Printf(TEXT("%sWall"), Set)));
				const FVersions* Second = Made.Find(FName(*FString::Printf(TEXT("%sWall2"), Set)));
				if (First && Second) { First->Rich[1] = Second->Rich[0]; First->Light[1] = Second->Light[0]; }
			}
			return Made;
		}();
		return Table;
	}

	const FName* VersionNames(const FVersions& Row)
	{
		// The small level spends no memory on rich pieces. If only one sort was imported, that one serves for all levels.
		const FName* Wanted = GloamQuality::Level() == GloamQuality::Small ? Row.Light : Row.Rich;
		const FName* Other = Wanted == Row.Light ? Row.Rich : Row.Light;
		for (int32 Index = 0; Index < MostKinds; ++Index)
		{
			if (!Wanted[Index].IsNone()) { return Wanted; }
		}
		return Other;
	}
}

int32 GloamHdStone::KindAt(FName Simple, const FVector& At)
{
	using namespace GloamHdStoneLocal;
	if (DetailSwitch.GetValueOnGameThread() == 0) { return 0; }
	const FVersions* Row = VersionTable().Find(Simple);
	if (!Row) { return 0; }
	const FName* Names = VersionNames(*Row);
	int32 There[MostKinds];
	int32 Count = 0;
	for (int32 Index = 0; Index < MostKinds; ++Index)
	{
		if (!Names[Index].IsNone()) { There[Count++] = Index + 1; }
	}
	if (Count < 2) { return Count == 0 ? 0 : There[0]; }
	// Inside a group of three by three cells every row and column holds each version once; each group has an order of its own.
	const int32 X = FMath::RoundToInt32(At.X / (GloamConst::CellSize * 0.5f));
	const int32 Y = FMath::RoundToInt32(At.Y / (GloamConst::CellSize * 0.5f));
	const int32 Step = FMath::FloorToInt32((X + Y) * 0.5f);
	const uint32 Dice = HashCombine(GetTypeHash(FMath::FloorToInt32(X / 6.f)), GetTypeHash(FMath::FloorToInt32(Y / 6.f)));
	const int32 Pick = Step * ((Dice >> 3) % 2 == 0 ? 1 : 2) + static_cast<int32>((Dice >> 5) % 7);
	return There[((Pick % Count) + Count) % Count];
}

FName GloamHdStone::Named(FName Simple, int32 Kind)
{
	using namespace GloamHdStoneLocal;
	if (Kind < 1 || Kind > MostKinds) { return Simple; }
	const FVersions* Row = VersionTable().Find(Simple);
	if (!Row) { return Simple; }
	const FName Name = VersionNames(*Row)[Kind - 1];
	return Name.IsNone() ? Simple : Name;
}

FString GloamHdStone::StateLine()
{
	using namespace GloamHdStoneLocal;
	int32 Rich = 0;
	int32 Light = 0;
	for (const TPair<FName, FVersions>& Row : VersionTable())
	{
		for (int32 Index = 0; Index < MostKinds; ++Index)
		{
			Rich += Row.Value.Rich[Index].IsNone() ? 0 : 1;
			Light += Row.Value.Light[Index].IsNone() ? 0 : 1;
		}
	}
	return FString::Printf(TEXT("Detailed stone %s: %d pieces, %d rich and %d light versions imported"),
		DetailSwitch.GetValueOnGameThread() != 0 ? TEXT("on") : TEXT("off"), VersionTable().Num(), Rich, Light);
}

FName GloamHdStone::Sconce(EGloamBiome Biome)
{
	const FName Key = GloamAtlas::Sconce(Biome);
	return !Key.IsNone() && GloamHdStoneLocal::IsImported(Key) ? Key : NAME_None;
}

FName GloamHdStone::Landmark(EGloamBiome Biome)
{
	if (const GloamAtlas::FLand* Land = GloamAtlas::Find(Biome))
	{
		const FName Vigil = GloamAtlas::Landmark(Biome);
		return GloamHdStoneLocal::IsImported(Vigil) ? Vigil : Landmark(Land->Stone);
	}
	static const TCHAR* const Sets[] = { TEXT("Halls"), TEXT("Kelp"), TEXT("Boiler"), TEXT("Reef"), TEXT("Star"), TEXT("Ink"), TEXT("Frost"), TEXT("Town"), TEXT("Maw"), TEXT("Salt"), TEXT("Root") };
	const int32 Which = static_cast<int32>(Biome);
	if (Which < 0 || Which >= static_cast<int32>(UE_ARRAY_COUNT(Sets))) { return NAME_None; }
	const FName Simple(*FString::Printf(TEXT("SM_%s_Landmark"), Sets[Which]));
	return KindAt(Simple, FVector::ZeroVector) > 0 ? Named(Simple, 1) : FName(NAME_None);
}
