#include "Rules/GloamBirthright.h"

#include "GloamRules.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamLifeInner.h"
#include "Rules/GloamYoung.h"

void GloamBirthright::Introduce()
{
	GloamLife::Arrived(EGloamLifeNeed::Beds);
	GloamLife::Arrived(EGloamLifeNeed::Forge);
	GloamLife::Arrived(EGloamLifeNeed::Beasts);
	GloamHome::AlsoBeds(+[](const FGloamHeroSave& Hero) { return GloamLife::Has(Hero, EGloamLifeGift::OneMoreBed) ? 1 : 0; });
	// The other halves of these services: GloamHabits, GloamScars with the page of the house, GloamStories.
	GloamHome::Provide(TEXT("MoreCards"));
	GloamHome::Provide(TEXT("Scar"));
	GloamHome::Provide(TEXT("Debts"));
}

void GloamBirthright::Give(FGloamHeroSave& Hero)
{
	if (!GloamLife::Has(Hero, EGloamLifeGift::YoungAnimal)) { return; }
	FRandomStream Rng(static_cast<int32>(GloamLifeInner::Seed(Hero, TEXT("BeastFriend"), 0)));
	// It needs no kennel: it has slept beside him so far. An old hero whose kennel is full gets it all the same.
	constexpr int32 LargestKennel = 3;
	FGloamYoungOne One = GloamYoung::Roll(Rng, EGloamBiome::DrownedHalls, false);
	int32 Id = GloamYoung::Take(Hero, One, LargestKennel);
	if (Id > 0 && GloamYoung::Choose(Hero, Id) && Hero.With == EGloamCompanion::None) { Hero.With = EGloamCompanion::Young; }
}

bool GloamBirthright::IsAnimal(EGloamFoeKind Kind)
{
	switch (Kind)
	{
	case EGloamFoeKind::KelpHound: case EGloamFoeKind::LanternCrab: case EGloamFoeKind::GutterEel: case EGloamFoeKind::CinderMoth: case EGloamFoeKind::GlassUrchin:
	case EGloamFoeKind::InkRay: case EGloamFoeKind::BellJelly: case EGloamFoeKind::RustBoar: case EGloamFoeKind::MirrorEelet: case EGloamFoeKind::StarOwl:
	case EGloamFoeKind::GlassHeron: case EGloamFoeKind::ClingLamprey: case EGloamFoeKind::Dreamcalf:
		return true;
	default:
		return false;
	}
}

bool GloamBirthright::TakesFilings(const FGloamHeroSave& Hero, EGloamFoeKind From) { return !IsAnimal(From) || !GloamLife::Has(Hero, EGloamLifeGift::YoungAnimal); }
bool GloamBirthright::ForgeIsCursed(const FGloamHeroSave& Hero) { return Hero.Forge.Forged == 0 && GloamLife::Has(Hero, EGloamLifeGift::EarlyForge); }
