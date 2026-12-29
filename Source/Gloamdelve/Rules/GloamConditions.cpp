#include "Rules/GloamConditions.h"

#include "Foes/GloamFoeTools.h"
#include "GloamRules.h"
#include "Math/RandomStream.h"
#include "Rules/GloamConditionRows.h"

#define LOCTEXT_NAMESPACE "GloamConditions"

namespace GloamConditionsLocal
{
	using namespace GloamConditions;

	constexpr bool Fair(float Reach, float Seconds) { return Seconds >= GloamFair::Needs(GloamFair::OutOfCircle(Reach)); }
	static_assert(Fair(FireReach, FireWarn), "a patch must give time to leave before it burns");
	static_assert(Fair(SongReach, SongWarn), "a crystal must hum long enough");
	static_assert(Fair(BookReach, BookWarn), "falling books must be seen coming");
	static_assert(Fair(SteamReach, SteamWarn), "steam must be seen coming");
	static_assert(Fair(StarReach, StarWarn), "the ring around the star must be seen coming");
	static_assert(FireRest > FireLasts * 4.f, "what has burned must stay away long enough to be a way through");

	constexpr float Largest = 55.f;                     // radius of a body that wades without minding: crab, boar, ray
}

const TArray<GloamConditions::FRow>& GloamConditions::Rows()
{
	static const TArray<FRow> List = []()
	{
		TArray<FRow> R;
		GloamConditionRows::Fill(R);
		GloamConditionRows::FillLands(R);
		GloamConditionRows::FillAtlas(R);
		return R;
	}();
	return List;
}

const GloamConditions::FRow* GloamConditions::Find(FName Id)
{
	return Id.IsNone() ? nullptr : Rows().FindByPredicate([Id](const FRow& Row) { return Row.Id == Id; });
}

const GloamConditions::FRow& GloamConditions::Of(ERule Rule)
{
	// One prototype per rule precedes the regional variations.
	const TArray<FRow>& List = Rows();
	return List[FMath::Clamp(static_cast<int32>(Rule), 0, static_cast<int32>(ERule::Count) - 1)];
}

TArray<const GloamConditions::FRow*, TInlineAllocator<3>> GloamConditions::In(EGloamBiome Biome)
{
	TArray<const FRow*, TInlineAllocator<3>> Out;
	for (const FRow& Row : Rows()) { if (Row.Biome == Biome) { Out.Add(&Row); } }
	return Out;
}

FName GloamConditions::Pick(EGloamBiome Biome, int32 Floor, int32 Seed)
{
	if (Floor < FromFloor) { return NAME_None; }
	const TArray<const FRow*, TInlineAllocator<3>> Here = In(Biome);
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x5B50C0DEu)));
	const bool bPlain = Rng.FRand() < PlainShare;
	const int32 Which = Rng.RandHelper(FMath::Max(1, Here.Num()));      // rolled in any case: the same dice for every region
	return bPlain || Here.Num() == 0 ? FName(NAME_None) : Here[Which]->Id;
}

FText GloamConditions::Place(EGloamBiome Biome, FName Condition)
{
	const FText Region = GloamRules::BiomeName(Biome);
	const FRow* Row = Find(Condition);
	return Row ? FText::Format(LOCTEXT("PlaceAfter", "{0}, {1}"), Region, Row->After) : Region;
}

float GloamConditions::FoeTaste(FName Condition, EGloamFoeKind Kind)
{
	const FRow* Row = Find(Condition);
	const FTaste* Taste = Row ? Row->Foes.FindByPredicate([Kind](const FTaste& One) { return One.Kind == Kind; }) : nullptr;
	return Taste ? Taste->Share : 1.f;
}

float GloamConditions::WarnShare(float HeroPace, float Pull)
{
	const float Speed = GloamFair::WalkSpeed * FMath::Clamp(HeroPace, 0.25f, 1.f) - FMath::Clamp(Pull, 0.f, 300.f);
	return FMath::Clamp(GloamFair::WalkSpeed / FMath::Max(Speed, 100.f), 1.f, 1.6f);
}

bool GloamConditions::AllFair()
{
	using namespace GloamConditionsLocal;
	return Fair(FireReach, FireWarn) && Fair(SongReach, SongWarn) && Fair(BookReach, BookWarn) && Fair(SteamReach, SteamWarn) && Fair(StarReach, StarWarn);
}

bool GloamConditions::IsLightShy(EGloamFoeKind Kind)
{
	switch (Kind)
	{
	case EGloamFoeKind::StarOwl:
	case EGloamFoeKind::KelpHound:
	case EGloamFoeKind::DrownedDiver:
	case EGloamFoeKind::Siltling:
	case EGloamFoeKind::GutterEel:
	case EGloamFoeKind::MirrorEelet:
		return true;
	default:
		return false;
	}
}

bool GloamConditions::IsLarge(float CapsuleRadius) { return CapsuleRadius >= GloamConditionsLocal::Largest; }

#undef LOCTEXT_NAMESPACE
