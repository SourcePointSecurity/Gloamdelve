#include "Rules/GloamDenYoung.h"

#include "Math/RandomStream.h"
#include "Rules/GloamTrails.h"
#include "Rules/GloamYoung.h"

FName GloamDenYoung::KindOf(EGloamFoeKind Body)
{
	if (Body == EGloamFoeKind::GutterEel || Body == EGloamFoeKind::MirrorEelet) { return TEXT("Eel"); }       // one family
	const GloamYoung::FKind* Row = GloamYoung::Kinds().FindByPredicate([Body](const GloamYoung::FKind& Each) { return Each.Foe == Body; });
	return Row ? Row->Id : FName();
}

bool GloamDenYoung::Waits(const FGloamHeroSave& Hero, FName Beast, EGloamFoeKind Body, int32 KennelStage)
{
	const int32* Bits = Hero.Trades.Beasts.Find(Beast);
	return !KindOf(Body).IsNone() && !(Bits && (*Bits & GloamTrails::YoungTaken) != 0) && Hero.Company.Young.Num() < GloamYoung::Places(KennelStage);
}

FGloamYoungOne GloamDenYoung::Roll(int32 FloorSeed, EGloamFoeKind Body, EGloamBiome Biome)
{
	FRandomStream Rng(static_cast<int32>(static_cast<uint32>(FloorSeed) * 2654435761u ^ 0xDE40u));
	FGloamYoungOne Out = GloamYoung::Roll(Rng, Biome, false);
	Out.Kind = KindOf(Body);
	return Out;
}

void GloamDenYoung::Taken(FGloamHeroSave& Hero, FName Beast) { Hero.Trades.Beasts.FindOrAdd(Beast) |= GloamTrails::YoungTaken; }
