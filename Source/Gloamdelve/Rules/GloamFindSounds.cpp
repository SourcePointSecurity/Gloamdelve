#include "Rules/GloamFindSounds.h"

#include "GloamFx.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"

namespace GloamFindSoundsLocal
{
	GloamFindSounds::FThrow Air;
	TWeakObjectPtr<const UWorld> AirOf;
	double QuietUntil = -100.0;                                 // seconds of the machine
	double RingsUntil = -100.0;

	constexpr double ChimeSeconds[] = { 1.8, 2.4, 3.2 };        // how long the music waits for a Storied, a Matched and an Abyssal find
}

EGloamCue GloamFindSounds::LandCue(EGloamRarity Rarity)
{
	switch (Rarity)
	{
	case EGloamRarity::Etched:  return EGloamCue::LandEtched;
	case EGloamRarity::Gilded:  return EGloamCue::LandGilded;
	case EGloamRarity::Moonlit: return EGloamCue::LandMoonlit;
	case EGloamRarity::Storied: return EGloamCue::LandStoried;
	case EGloamRarity::Matched: return EGloamCue::LandMatched;
	case EGloamRarity::Abyssal: return EGloamCue::LandAbyssal;
	default:                    return EGloamCue::ItemLands;
	}
}

EGloamCue GloamFindSounds::TakeCue(EGloamRarity Rarity)
{
	const int32 Rank = GloamRarityRank(Rarity);
	if (Rank >= GloamRarityRank(EGloamRarity::Storied)) { return EGloamCue::TakeGrand; }
	if (Rank >= GloamRarityRank(EGloamRarity::Moonlit)) { return EGloamCue::PickupStoried; }
	return Rank >= GloamRarityRank(EGloamRarity::Etched) ? EGloamCue::TakeFine : EGloamCue::Pickup;
}

// Whole steps of the scale, so a better one is also a higher one.
float GloamFindSounds::TakePitch(EGloamRarity Rarity)
{
	switch (Rarity)
	{
	case EGloamRarity::Gilded:  return 1.1225f;
	case EGloamRarity::Matched: return 1.1225f;
	case EGloamRarity::Abyssal: return 1.3348f;
	default:                    return 1.f;
	}
}

EGloamCue GloamFindSounds::BlowCue(EGloamFoeKind Who)
{
	switch (Who)
	{
	case EGloamFoeKind::BrassUsher: case EGloamFoeKind::OldMeridian: case EGloamFoeKind::Lampwright: case EGloamFoeKind::OrphanEngine:
	case EGloamFoeKind::MayorOfTin: case EGloamFoeKind::TinWarden:
		return EGloamCue::Hit;
	case EGloamFoeKind::LanternCrab: case EGloamFoeKind::MotherNacre: case EGloamFoeKind::RustBoar: case EGloamFoeKind::PearlDigger: case EGloamFoeKind::ChimeTender:
		return EGloamCue::HitShell;
	case EGloamFoeKind::GlassHeron: case EGloamFoeKind::GlassUrchin: case EGloamFoeKind::MirrorEelet:
		return EGloamCue::HitGlass;
	case EGloamFoeKind::ShieldBailiff: case EGloamFoeKind::Shutterback:
		return EGloamCue::HitWood;
	case EGloamFoeKind::Siltling: case EGloamFoeKind::Swellcap: case EGloamFoeKind::Underbloom: case EGloamFoeKind::BellJelly: case EGloamFoeKind::WickPriest:
	case EGloamFoeKind::WaxDancer: case EGloamFoeKind::ClingLamprey: case EGloamFoeKind::Dreamcalf:
		return EGloamCue::HitSoft;
	case EGloamFoeKind::CinderMoth: case EGloamFoeKind::StarOwl: case EGloamFoeKind::ChoirmasterEbb: case EGloamFoeKind::TheDream: case EGloamFoeKind::InkRay:
		return EGloamCue::HitPaper;
	default:
		return EGloamCue::HitFlesh;                              // animals and people
	}
}

void GloamFindSounds::FThrow::Add(double Now, int32 Rank)
{
	if (Now - Last > Together || Now < Last) { Best = -1; bRung = false; }
	Last = Now;
	if (Rank > Best) { Best = Rank; bRung = false; }
}

bool GloamFindSounds::FThrow::Rings(int32 Rank)
{
	if (Rank != Best || bRung) { return false; }
	bRung = true;
	return true;
}

void GloamFindSounds::Thrown(const UObject* WorldContext, EGloamRarity Rarity)
{
	using namespace GloamFindSoundsLocal;
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) { return; }
	if (AirOf.Get() != World) { Air = FThrow(); AirOf = World; }
	const bool bQuiet = FPlatformTime::Seconds() < QuietUntil;
	Air.Add(World->GetTimeSeconds(), bQuiet ? -1 : GloamRarityRank(Rarity));
}

void GloamFindSounds::Landed(const UObject* WorldContext, const FVector& At, EGloamRarity Rarity)
{
	using namespace GloamFindSoundsLocal;
	UGloamFx* Fx = UGloamFx::Get(WorldContext);
	if (!Fx) { return; }
	const int32 Rank = GloamRarityRank(Rarity);
	if (Rank < GloamRarityRank(EGloamRarity::Etched) || !Air.Rings(Rank)) { Fx->Cue(EGloamCue::ItemLands, At); return; }
	Fx->Cue(LandCue(Rarity), At);
	const int32 Great = Rank - GloamRarityRank(EGloamRarity::Storied);
	if (Great >= 0) { RingsUntil = FPlatformTime::Seconds() + ChimeSeconds[FMath::Min<int32>(Great, UE_ARRAY_COUNT(ChimeSeconds) - 1)]; }
}

void GloamFindSounds::Taken(const UObject* WorldContext, const FVector& At, EGloamRarity Rarity)
{
	if (UGloamFx* Fx = UGloamFx::Get(WorldContext)) { Fx->Cue(TakeCue(Rarity), At, TakePitch(Rarity)); }
}

void GloamFindSounds::PutDown() { GloamFindSoundsLocal::QuietUntil = FPlatformTime::Seconds() + 0.05; }

float GloamFindSounds::MusicShare() { return FPlatformTime::Seconds() < GloamFindSoundsLocal::RingsUntil ? 0.35f : 1.f; }
