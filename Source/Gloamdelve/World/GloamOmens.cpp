#include "GloamOmens.h"
#include "Foes/GloamGatekeepers.h"

#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamChart.h"
#include "World/GloamRoads.h"
#include "World/GloamHatches.h"

namespace GloamOmensLocal
{
	constexpr float SwarmMore = 1.4f;
	constexpr float SwarmHealth = 0.75f;
	constexpr float GlassShare = 1.4f;
	constexpr float NightXp = 1.25f;
	constexpr float NightLight = 0.42f;
	constexpr float HungerWarn = 2.1f;          // seconds of standing still before the ring shows
	constexpr float HungerBite = 3.f;
	constexpr float HungerReach = 30.f;         // cm that still count as standing still

	EGloamFoeKind BossIn(int32 Floor, int32 HeroSeed, TConstArrayView<EGloamBiome> Regions, int32 AtlasFrom = 0);

	void Give(UGloamHero& Hero, EGloamStat Stat, float Value)
	{
		FGloamAffix Boon;
		Boon.Stat = Stat;
		Boon.Value = Value;
		Hero.AddBoon(Boon);
	}
}

float GloamOmens::FoeHealth(const FGloamFloorInfo& Info)
{
	return GloamRoads::FoeHealth(Info) * GloamRules::TideHealth(Info.Tide) * (Info.HasOmen(EGloamOmen::Swarming) ? GloamOmensLocal::SwarmHealth : 1.f);
}

float GloamOmens::FoeDamage(const FGloamFloorInfo& Info)
{
	return GloamRoads::FoeDamage(Info) * GloamRules::TideDamage(Info.Tide) * (Info.HasOmen(EGloamOmen::GlassBones) ? GloamOmensLocal::GlassShare : 1.f);
}

float GloamOmens::FoeSpeed(const FGloamFloorInfo& Info) { return Info.HasOmen(EGloamOmen::SwiftTide) ? 1.2f : 1.f; }
float GloamOmens::FoeBudget(const FGloamFloorInfo& Info) { return GloamHatches::FoeCount(Info, GloamRoads::FoeCount(Info)) * (Info.HasOmen(EGloamOmen::Swarming) ? GloamOmensLocal::SwarmMore : 1.f); }
float GloamOmens::XpShare(const FGloamFloorInfo& Info) { return GloamRoads::Xp(Info) * GloamHatches::Xp(Info) * GloamRules::TideXp(Info.Tide) * (Info.HasOmen(EGloamOmen::LongNight) ? GloamOmensLocal::NightXp : 1.f); }
int32 GloamOmens::MoreTraits(const FGloamFloorInfo& Info) { return Info.HasOmen(EGloamOmen::IronShoal) ? 1 : 0; }
int32 GloamOmens::MoreItems(const FGloamFloorInfo& Info) { return Info.HasOmen(EGloamOmen::IronShoal) ? 1 : 0; }
float GloamOmens::RoomLight(const FGloamFloorInfo& Info) { return Info.HasOmen(EGloamOmen::LongNight) ? GloamOmensLocal::NightLight : 1.f; }

void GloamOmens::AddBoons(UGloamHero& Hero, const FGloamFloorInfo& Info)
{
	using GloamOmensLocal::Give;
	// Shares of power add up with what the gear gives, so each is taken from what the hero has now: 40% more is 40% more at any depth.
	const FGloamSheet& Sheet = Hero.Sheet();
	const float Power = Sheet.ElementScale[GloamIndex(EGloamElement::Force)];
	const float Brine = Sheet.ElementScale[GloamIndex(EGloamElement::Brine)];
	const float Move = Sheet.MoveScale;
	const float Cooldown = Sheet.CooldownScale;
	for (const EGloamOmen Omen : Info.Omens)
	{
		switch (Omen)
		{
		case EGloamOmen::FloodedFloor: Give(Hero, EGloamStat::BrinePower, 0.30f * Brine); break;
		case EGloamOmen::GlassBones:   Give(Hero, EGloamStat::SpellPower, (GloamOmensLocal::GlassShare - 1.f) * Power); break;
		case EGloamOmen::SwiftTide:    Give(Hero, EGloamStat::MoveSpeed, 0.10f * Move); break;
		case EGloamOmen::QuietBells:
			Give(Hero, EGloamStat::SpellPower, 0.25f * Power);
			Give(Hero, EGloamStat::CooldownCut, -0.20f * Cooldown);
			break;
		default: break;
		}
	}
}

int32 GloamOmens::NextBossFloor(int32 Floor)
{
	return FMath::DivideAndRoundUp(FMath::Max(1, Floor), GloamConst::BossEvery) * GloamConst::BossEvery;
}

EGloamFoeKind GloamOmens::BossOf(int32 Floor, int32 HeroSeed) { return GloamOmensLocal::BossIn(Floor, HeroSeed, {}); }

EGloamFoeKind GloamOmens::BossOf(const FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road)
{
	return GloamOmensLocal::BossIn(Floor, Hero.HeroSeed, GloamChart::BossRegions(Hero, GloamChart::StretchOf(Floor), Road), Hero.Below.AtlasFrom);
}

// Regions: one for each boss floor. Where there is none, the order of the seed counts.
EGloamFoeKind GloamOmensLocal::BossIn(int32 Floor, int32 HeroSeed, TConstArrayView<EGloamBiome> Regions, int32 AtlasFrom)
{
	using GloamOmens::NextBossFloor;
	EGloamFoeKind Last = EGloamFoeKind::Count;
	EGloamFoeKind Before = EGloamFoeKind::Count;
	bool bMayorMet = false;
	bool bDreamMet = false;
	TSet<EGloamFoeKind> Seen;
	TSet<EGloamBiome> Visited;
	for (int32 At = GloamConst::BossEvery; At <= NextBossFloor(Floor); At += GloamConst::BossEvery)
	{
		const int32 Which = At / GloamConst::BossEvery - 1;
		const EGloamBiome Region = Regions.IsValidIndex(Which) ? Regions[Which] : GloamRules::BiomeFor(At, HeroSeed);
		const bool bTown = Region == EGloamBiome::Town;
		const bool bMaw = Region == EGloamBiome::Maw;
		const EGloamFoeKind Host = GloamGatekeepers::HomeOf(Region);
		// The rival never replaces a first visit or a promise made before this chart.
		// Use the same route history while previewing, replaying or loading this floor.
		const EGloamFoeKind Rival = AtlasFrom > 0 && Which + 1 >= AtlasFrom && Visited.Contains(Region)
			? GloamGatekeepers::RivalOf(Region) : EGloamFoeKind::Count;
		Visited.Add(Region);
		const EGloamFoeKind Debut = Host != EGloamFoeKind::Count && !Seen.Contains(Host) ? Host : Rival;
		if (Debut != EGloamFoeKind::Count && !Seen.Contains(Debut) && GloamRules::Foe(Debut).MinFloor <= At)
		{
			Before = Last;
			Last = Debut;
			Seen.Add(Last);
			continue;
		}
		FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(HeroSeed), GetTypeHash(At * 977))));
		// At least two others lie between the same one, as long as there are enough of them.
		TArray<EGloamFoeKind, TInlineAllocator<16>> Choices;
		for (int32 Care = 0; Care < 3 && Choices.Num() == 0; ++Care)
		{
			for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
			{
				const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(Index);
				const FGloamFoeInfo& Row = GloamRules::Foe(Kind);
				if (!Row.bBoss || Row.MinFloor > At || (Care < 2 && Kind == Last) || (Care < 1 && Kind == Before)) { continue; }
				// Two of them never leave their own region. Whoever comes there for the first time meets them for certain.
				if ((Kind == EGloamFoeKind::MayorOfTin && !bTown) || (Kind == EGloamFoeKind::TheDream && !bMaw)) { continue; }
				if (GloamGatekeepers::IsKeeper(Kind) && Kind != Host && Kind != Rival) { continue; }
				Choices.Add(Kind);
				const bool bGuest = (bTown && (Kind == EGloamFoeKind::OrphanEngine || Kind == EGloamFoeKind::Lampwright))
					|| (bMaw && (Kind == EGloamFoeKind::MotherNacre || Kind == EGloamFoeKind::ChoirmasterEbb));
				const bool bHost = Kind == Rival || Kind == Host || Kind == EGloamFoeKind::MayorOfTin || Kind == EGloamFoeKind::TheDream;
				for (int32 More = bHost ? 3 : (bGuest ? 1 : 0); More > 0; --More) { Choices.Add(Kind); }     // likelier in later rounds
			}
		}
		if (Choices.Num() == 0) { return EGloamFoeKind::OldMeridian; }
		// The chart's open halls make up for any of the first six bosses missed in the
		// original seven stretches. Leave pre-atlas histories and their saved floors alone.
		if (AtlasFrom > 0 && Which + 1 >= AtlasFrom && !bTown && !bMaw && Host == EGloamFoeKind::Count)
		{
			if (Choices.ContainsByPredicate([&Seen](EGloamFoeKind Kind) { return !Seen.Contains(Kind); }))
			{
				Choices.RemoveAll([&Seen](EGloamFoeKind Kind) { return Seen.Contains(Kind); });
			}
		}
		Before = Last;
		Last = Choices[Rng.RandRange(0, Choices.Num() - 1)];
		if (bTown && !bMayorMet) { Last = EGloamFoeKind::MayorOfTin; bMayorMet = true; }
		if (bMaw && !bDreamMet) { Last = EGloamFoeKind::TheDream; bDreamMet = true; }
		Seen.Add(Last);
	}
	return Last;
}

float GloamOmens::FoeTaste(int32 Seed, EGloamFoeKind Kind)
{
	FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Seed), GetTypeHash(GloamIndex(Kind) * 4099 + 17))));
	return 0.2f * FMath::Pow(15.f, Rng.FRand());
}

void GloamOmens::FHunger::Tick(AGloamGameMode& Mode, AGloamWizard& Wizard, float DeltaTime)
{
	using namespace GloamOmensLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	if (!Info.HasOmen(EGloamOmen::HungryDark)) { return; }
	const FVector Here(Wizard.GetActorLocation().X, Wizard.GetActorLocation().Y, 0.0);
	const UGloamUi* Ui = UGloamUi::Get(&Mode);
	// Not beside the arrival plate, and not while a chest or a word is being read.
	const bool bSafe = !Wizard.IsUp() || (Ui && Ui->GetScreen() != EGloamScreen::None) || FVector::DistSquared2D(Here, Info.CellToWorld(Info.Start)) < FMath::Square(700.0);
	if (bSafe || FVector::DistSquared2D(Here, StoodAt) > FMath::Square(double(HungerReach))) { StoodAt = Here; StoodFor = 0.f; return; }
	const float Before = StoodFor;
	StoodFor += DeltaTime;
	UGloamFx* Fx = UGloamFx::Get(&Mode);
	if (Before < HungerWarn && StoodFor >= HungerWarn && Fx)
	{
		Fx->WarnCircle(Here, 130.f, HungerBite - HungerWarn);
		Fx->Cue(EGloamCue::HazardWarn, Here, 0.55f);
	}
	if (StoodFor < HungerBite) { return; }
	StoodFor = HungerWarn - 0.6f;               // staying put is bitten again, and sooner
	FGloamHit Bite;
	Bite.Amount = 9.f * 1.1f * GloamRules::FoeDamageScale(FMath::Max(1, Info.Floor)) * GloamRules::TideDamage(Info.Tide);
	Bite.bStatus = false;
	Bite.Origin = Here;
	Wizard.TakeHit(Bite, nullptr);
	if (Fx)
	{
		Fx->Motes(EGloamMote::Smoke, Here, FVector::UpVector, 26, 210.f, 0.8f, 1.8f, FLinearColor(0.02f, 0.02f, 0.05f));
		Fx->Cue(EGloamCue::HazardHit, Here, 0.55f);
	}
}
