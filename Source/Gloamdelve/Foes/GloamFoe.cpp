#include "GloamFoe.h"

#include "GloamAnimals.h"
#include "GloamAnimals3.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamBosses.h"
#include "GloamBrain.h"
#include "GloamGatekeepers.h"
#include "GloamGateActors.h"
#include "GloamSeaActors.h"
#include "GloamChoirmaster.h"
#include "GloamFolk.h"
#include "GloamFolk3.h"
#include "GloamGreatBosses.h"
#include "Gloamdelve.h"
#include "GloamFoeKinds.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamMirrorHero.h"
#include "GloamOrphanEngine.h"
#include "GloamMayor.h"
#include "GloamDream.h"
#include "GloamTownFolk.h"
#include "GloamMawFolk.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamTraits.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeWalk.h"
#include "Foes/GloamFreeHands.h"
#include "Foes/GloamPack.h"
#include "Hero/GloamLifeHand.h"
#include "Foes/GloamWild.h"
#include "Fx/GloamSparks.h"
#include "Hero/GloamGuard.h"
#include "Rules/GloamFindSounds.h"
#include "World/GloamBookWatch.h"
#include "World/GloamDebris.h"
#include "World/GloamFloorState.h"
#include "World/GloamGround.h"
#include "World/GloamRoads.h"
#include "World/GloamSky.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "World/GloamFloorExtras.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

TSubclassOf<AGloamFoe> AGloamFoe::SummonClass;

namespace GloamFoeLocal
{
	constexpr float NeighbourReach = 500.f;
	constexpr float NeighbourDelay = 0.3f;
	constexpr float EliteHealth = 2.6f;
	constexpr float EliteHealthPerTrait = 0.35f;
	constexpr float EliteDamage = 1.25f;
	constexpr float EliteSize = GloamFair::EliteGrowth;
	constexpr float FairEdge = 22.f;            // circles and lines count the hero's middle more than the hem of the robe
	constexpr float ShotHeight = 75.f;          // over the 60 cm rim of the well; every other wall blocks at full height

	constexpr float CorpseSeconds = 4.6f;
	constexpr float BossCorpseSeconds = 6.5f;
	constexpr float PreyReach = 380.f;          // a companion this close may draw the eye of a foe
	constexpr float ForgetReach = 4600.f;       // further from the hero than this, a foe lies down again
	constexpr float LookReach = 1500.f;
	constexpr float ThrownFrom = 300.f;         // a hero who strikes from further away than this has thrown something
	constexpr float KeptShare = 0.4f;           // what is left of a blow on a foe that a Wick Priest holds by a wick

	// Every table with one row per kind is in this file. Whoever adds a kind adds it to both.
	static_assert(GloamCount<EGloamFoeKind>() == 193, "Add the new kind to ClassFor and StuffOf");

	struct FGrave
	{
		TWeakObjectPtr<const UWorld> World;
		EGloamFoeKind Kind = EGloamFoeKind::Siltling;
		FVector At = FVector::ZeroVector;
		double Since = 0.0;
	};
	constexpr double GraveSeconds = 28.0;
	constexpr int32 MostGraves = 40;
	TArray<FGrave> Graves;

	void SweepGraves(const UWorld* World)
	{
		const double Now = World ? World->GetTimeSeconds() : 0.0;
		Graves.RemoveAll([World, Now](const FGrave& Grave) { return Grave.World.Get() != World || Now - Grave.Since > GraveSeconds || Now < Grave.Since; });
	}

	bool MayRise(EGloamFoeKind Kind)
	{
		return Kind == EGloamFoeKind::Siltling || Kind == EGloamFoeKind::KelpHound || Kind == EGloamFoeKind::DrownedDiver;
	}

	// What comes off a foe when it is struck, and more of it when it falls.
	struct FStuff
	{
		EGloamMote First = EGloamMote::Blood;
		EGloamMote Second = EGloamMote::Dust;
		FLinearColor Tint = FLinearColor::White;
		FLinearColor SecondTint = FLinearColor::White;
	};

	FStuff StuffOf(EGloamFoeKind Kind)
	{
		if (const auto* Gate = GloamGatekeepers::Find(Kind)) { return { Gate->Mote, Gate->Trace, Gate->Tint, FLinearColor::White }; }
		const FLinearColor Pale(0.35f, 0.62f, 0.68f);           // sea blood is blue
		const FLinearColor Brass(1.f, 0.72f, 0.3f);
		switch (Kind)
		{
		case EGloamFoeKind::Siltling:     return { EGloamMote::Splash, EGloamMote::Chip, FLinearColor(0.3f, 0.26f, 0.2f), FLinearColor(0.5f, 0.46f, 0.38f) };
		case EGloamFoeKind::BrassUsher:   return { EGloamMote::Spark, EGloamMote::Chip, Brass, Brass };
		case EGloamFoeKind::OldMeridian:  return { EGloamMote::Spark, EGloamMote::Chip, Brass, Brass };
		case EGloamFoeKind::Lampwright:   return { EGloamMote::Spark, EGloamMote::Ember, Brass, FLinearColor::White };
		case EGloamFoeKind::WickAngler:   return { EGloamMote::Blood, EGloamMote::Bubble, FLinearColor(0.1f, 0.42f, 0.4f), FLinearColor::White };
		case EGloamFoeKind::ChimeTender:  return { EGloamMote::Dust, EGloamMote::Blood, FLinearColor(0.55f, 0.52f, 0.46f), Pale };
		case EGloamFoeKind::Swellcap:     return { EGloamMote::Spore, EGloamMote::Splash, FLinearColor(0.5f, 0.75f, 0.3f), FLinearColor(0.35f, 0.5f, 0.3f) };
		case EGloamFoeKind::GlassHeron:   return { EGloamMote::Glint, EGloamMote::Chip, FLinearColor(0.6f, 0.85f, 1.f), Brass };
		case EGloamFoeKind::Underbloom:   return { EGloamMote::Leaf, EGloamMote::Blood, FLinearColor(0.25f, 0.5f, 0.3f), FLinearColor(0.35f, 0.55f, 0.2f) };
		case EGloamFoeKind::KelpHound:    return { EGloamMote::Blood, EGloamMote::Leaf, FLinearColor(0.28f, 0.04f, 0.05f), FLinearColor(0.16f, 0.32f, 0.16f) };
		case EGloamFoeKind::LanternCrab:  return { EGloamMote::Chip, EGloamMote::Blood, FLinearColor(0.75f, 0.42f, 0.3f), Pale };
		case EGloamFoeKind::GutterEel:    return { EGloamMote::Blood, EGloamMote::Splash, FLinearColor(0.2f, 0.05f, 0.1f), FLinearColor(0.35f, 0.5f, 0.52f) };
		case EGloamFoeKind::CinderMoth:   return { EGloamMote::Ember, EGloamMote::Dust, FLinearColor::White, FLinearColor(0.35f, 0.28f, 0.24f) };
		case EGloamFoeKind::GlassUrchin:  return { EGloamMote::Chip, EGloamMote::Glint, FLinearColor(0.55f, 0.45f, 0.85f), FLinearColor(0.8f, 0.75f, 1.f) };
		case EGloamFoeKind::InkRay:       return { EGloamMote::Blood, EGloamMote::Splash, FLinearColor(0.03f, 0.03f, 0.07f), FLinearColor(0.05f, 0.05f, 0.1f) };
		case EGloamFoeKind::DrownedDiver: return { EGloamMote::Blood, EGloamMote::Bubble, FLinearColor(0.12f, 0.2f, 0.18f), FLinearColor::White };
		case EGloamFoeKind::TideCantor:   return { EGloamMote::Blood, EGloamMote::Dust, FLinearColor(0.12f, 0.2f, 0.18f), FLinearColor(0.5f, 0.55f, 0.6f) };
		case EGloamFoeKind::MotherNacre:  return { EGloamMote::Chip, EGloamMote::Blood, FLinearColor(0.9f, 0.8f, 0.85f), Pale };
		case EGloamFoeKind::BellJelly:    return { EGloamMote::Bubble, EGloamMote::Splash, FLinearColor(0.55f, 0.9f, 0.95f), FLinearColor(0.35f, 0.6f, 0.65f) };
		case EGloamFoeKind::RustBoar:     return { EGloamMote::Blood, EGloamMote::Chip, FLinearColor(0.25f, 0.04f, 0.03f), FLinearColor(0.5f, 0.24f, 0.1f) };
		case EGloamFoeKind::MirrorEelet:  return { EGloamMote::Glint, EGloamMote::Blood, FLinearColor(0.75f, 0.7f, 1.f), Pale };
		case EGloamFoeKind::StarOwl:      return { EGloamMote::Feather, EGloamMote::Star, FLinearColor(0.75f, 0.74f, 0.7f), FLinearColor(0.7f, 0.8f, 1.f) };
		case EGloamFoeKind::ShieldBailiff: return { EGloamMote::Splinter, EGloamMote::Dust, FLinearColor(0.4f, 0.28f, 0.18f), FLinearColor(0.4f, 0.36f, 0.32f) };
		case EGloamFoeKind::WickPriest:   return { EGloamMote::Ember, EGloamMote::Dust, FLinearColor::White, FLinearColor(0.75f, 0.68f, 0.5f) };
		case EGloamFoeKind::BombRunner:   return { EGloamMote::Dust, EGloamMote::Splinter, FLinearColor(0.35f, 0.3f, 0.26f), FLinearColor(0.42f, 0.3f, 0.2f) };
		case EGloamFoeKind::ChoirmasterEbb: return { EGloamMote::Page, EGloamMote::Splash, FLinearColor(0.85f, 0.82f, 0.72f), FLinearColor(0.2f, 0.4f, 0.42f) };
		case EGloamFoeKind::OrphanEngine: return { EGloamMote::Spark, EGloamMote::Steam, Brass, FLinearColor::White };
		case EGloamFoeKind::MayorOfTin:   return { EGloamMote::Chip, EGloamMote::Spark, FLinearColor(0.72f, 0.74f, 0.76f), Brass };
		case EGloamFoeKind::TheDream:     return { EGloamMote::Feather, EGloamMote::Star, FLinearColor(0.78f, 0.74f, 0.9f), FLinearColor(1.f, 0.82f, 0.6f) };
		case EGloamFoeKind::TinWarden:    return { EGloamMote::Spark, EGloamMote::Chip, Brass, FLinearColor(0.62f, 0.66f, 0.7f) };
		case EGloamFoeKind::Shutterback:  return { EGloamMote::Splinter, EGloamMote::Dust, FLinearColor(0.42f, 0.3f, 0.2f), FLinearColor(0.5f, 0.46f, 0.4f) };
		case EGloamFoeKind::WaxDancer:    return { EGloamMote::Splash, EGloamMote::Ember, FLinearColor(0.95f, 0.88f, 0.7f), FLinearColor::White };
		case EGloamFoeKind::ClingLamprey: return { EGloamMote::Splash, EGloamMote::Bubble, FLinearColor(0.42f, 0.55f, 0.56f), FLinearColor::White };
		case EGloamFoeKind::PearlDigger:  return { EGloamMote::Blood, EGloamMote::Chip, FLinearColor(0.32f, 0.1f, 0.12f), FLinearColor(0.88f, 0.84f, 0.8f) };
		case EGloamFoeKind::Dreamcalf:    return { EGloamMote::Steam, EGloamMote::Glint, FLinearColor(0.78f, 0.86f, 0.9f), Pale };
		case EGloamFoeKind::HookMan:      return { EGloamMote::Dust, EGloamMote::Chip, FLinearColor(0.32f, 0.27f, 0.3f), FLinearColor(0.45f, 0.42f, 0.4f) };
		case EGloamFoeKind::LampThief:    return { EGloamMote::Dust, EGloamMote::Glint, FLinearColor(0.26f, 0.2f, 0.3f), FLinearColor(1.f, 0.75f, 0.35f) };
		case EGloamFoeKind::AshGunner: return { EGloamMote::Coal, EGloamMote::Smoke, FLinearColor(1.00f, 0.49f, 0.24f), FLinearColor::White };
		case EGloamFoeKind::ThornDrone: return { EGloamMote::Spore, EGloamMote::Leaf, FLinearColor(0.56f, 0.84f, 0.31f), FLinearColor::White };
		case EGloamFoeKind::RimeOarsman: return { EGloamMote::Frost, EGloamMote::Splash, FLinearColor(0.59f, 0.82f, 1.00f), FLinearColor::White };
		case EGloamFoeKind::GiltDecoy: return { EGloamMote::Glint, EGloamMote::Spark, FLinearColor(1.00f, 0.79f, 0.31f), FLinearColor::White };
		case EGloamFoeKind::WireMite: return { EGloamMote::Spark, EGloamMote::Steam, FLinearColor(0.40f, 0.74f, 1.00f), FLinearColor::White };
		case EGloamFoeKind::PaperKite: return { EGloamMote::Page, EGloamMote::Feather, FLinearColor(0.87f, 0.76f, 0.44f), FLinearColor::White };
		case EGloamFoeKind::BoneLancer: return { EGloamMote::Chip, EGloamMote::Dust, FLinearColor(1.00f, 0.84f, 0.63f), FLinearColor::White };
		case EGloamFoeKind::TarLeech: return { EGloamMote::Smoke, EGloamMote::Ember, FLinearColor(0.85f, 0.43f, 0.23f), FLinearColor::White };
		case EGloamFoeKind::SiltSkater: return { EGloamMote::Splash, EGloamMote::Smoke, FLinearColor(0.32f, 0.91f, 0.72f), FLinearColor::White };
		case EGloamFoeKind::OpalCrab: return { EGloamMote::Glint, EGloamMote::Chip, FLinearColor(0.98f, 0.61f, 0.82f), FLinearColor::White };
		case EGloamFoeKind::RiggingWasp: return { EGloamMote::Feather, EGloamMote::Spark, FLinearColor(0.54f, 0.81f, 1.00f), FLinearColor::White };
		case EGloamFoeKind::VineSaw: return { EGloamMote::Leaf, EGloamMote::Spark, FLinearColor(0.68f, 0.97f, 0.25f), FLinearColor::White };
		case EGloamFoeKind::RimeAcolyte: return { EGloamMote::Frost, EGloamMote::Ash, FLinearColor(0.57f, 0.88f, 1.00f), FLinearColor::White };
		case EGloamFoeKind::PearlGuard: return { EGloamMote::Glint, EGloamMote::Splash, FLinearColor(0.96f, 0.77f, 0.49f), FLinearColor::White };
		case EGloamFoeKind::DepthCharge: return { EGloamMote::Steam, EGloamMote::Bubble, FLinearColor(0.19f, 0.86f, 1.00f), FLinearColor::White };
		case EGloamFoeKind::Mossback: return { EGloamMote::Leaf, EGloamMote::Spore, FLinearColor(0.59f, 0.89f, 0.31f), FLinearColor::White };
		case EGloamFoeKind::CoalWorm: return { EGloamMote::Ember, EGloamMote::Coal, FLinearColor(0.98f, 0.39f, 0.19f), FLinearColor::White };
		case EGloamFoeKind::StarMoth: return { EGloamMote::Feather, EGloamMote::Star, FLinearColor(0.82f, 0.55f, 1.00f), FLinearColor::White };
		case EGloamFoeKind::InkSnail: return { EGloamMote::Smoke, EGloamMote::Page, FLinearColor(0.73f, 0.48f, 0.93f), FLinearColor::White };
		case EGloamFoeKind::ChoirMask: return { EGloamMote::Glint, EGloamMote::Dust, FLinearColor(0.99f, 0.75f, 0.37f), FLinearColor::White };
		case EGloamFoeKind::BonePilot: return { EGloamMote::Splash, EGloamMote::Steam, FLinearColor(0.29f, 0.85f, 0.87f), FLinearColor::White };
		case EGloamFoeKind::PennySlug: return { EGloamMote::Spore, EGloamMote::Spark, FLinearColor(0.66f, 0.87f, 0.41f), FLinearColor::White };
		case EGloamFoeKind::EchoSailor: return { EGloamMote::Glint, EGloamMote::Smoke, FLinearColor(0.66f, 0.58f, 1.00f), FLinearColor::White };
		case EGloamFoeKind::GlazeTick: return { EGloamMote::Ember, EGloamMote::Chip, FLinearColor(0.97f, 0.44f, 0.22f), FLinearColor::White };
		case EGloamFoeKind::DrowseBat: return { EGloamMote::Leaf, EGloamMote::Spore, FLinearColor(0.91f, 0.33f, 0.51f), FLinearColor::White };
		case EGloamFoeKind::CompassSquire: return { EGloamMote::Spark, EGloamMote::Glint, FLinearColor(0.43f, 0.73f, 0.98f), FLinearColor::White };
		case EGloamFoeKind::HushMoth: return { EGloamMote::Dust, EGloamMote::Feather, FLinearColor(0.96f, 0.76f, 0.60f), FLinearColor::White };
		case EGloamFoeKind::WaxDrifter: return { EGloamMote::Ember, EGloamMote::Glint, FLinearColor(0.98f, 0.84f, 0.54f), FLinearColor::White };
		case EGloamFoeKind::ChainHauler: return { EGloamMote::Dust, EGloamMote::Spark, FLinearColor(0.87f, 0.57f, 0.29f), FLinearColor::White };
		case EGloamFoeKind::BatteryFry: return { EGloamMote::Spark, EGloamMote::Bubble, FLinearColor(0.33f, 0.92f, 0.87f), FLinearColor::White };
		case EGloamFoeKind::LilyHopper: return { EGloamMote::Bubble, EGloamMote::Leaf, FLinearColor(0.42f, 0.87f, 0.50f), FLinearColor::White };
		case EGloamFoeKind::SunScarab: return { EGloamMote::Glint, EGloamMote::Dust, FLinearColor(1.00f, 0.82f, 0.40f), FLinearColor::White };
		case EGloamFoeKind::SoapJelly: return { EGloamMote::Bubble, EGloamMote::Chip, FLinearColor(0.49f, 0.87f, 0.85f), FLinearColor::White };
		case EGloamFoeKind::CliffGull: return { EGloamMote::Feather, EGloamMote::Chip, FLinearColor(0.76f, 0.87f, 0.98f), FLinearColor::White };
		case EGloamFoeKind::VentImp: return { EGloamMote::Ember, EGloamMote::Smoke, FLinearColor(0.96f, 0.67f, 0.27f), FLinearColor::White };
		case EGloamFoeKind::SpindleCrab: return { EGloamMote::Leaf, EGloamMote::Dust, FLinearColor(0.66f, 0.78f, 0.33f), FLinearColor::White };
		case EGloamFoeKind::GarnetBorer: return { EGloamMote::Chip, EGloamMote::Glint, FLinearColor(0.98f, 0.40f, 0.55f), FLinearColor::White };
		case EGloamFoeKind::PaperSwift: return { EGloamMote::Page, EGloamMote::Feather, FLinearColor(1.00f, 0.82f, 0.60f), FLinearColor::White };
		case EGloamFoeKind::ChainPot: return { EGloamMote::Chip, EGloamMote::Splash, FLinearColor(0.82f, 0.60f, 0.42f), FLinearColor::White };
		case EGloamFoeKind::CoralAnvil: return { EGloamMote::Ember, EGloamMote::Spark, FLinearColor(0.97f, 0.54f, 0.26f), FLinearColor::White };
		case EGloamFoeKind::NetRunner: return { EGloamMote::Dust, EGloamMote::Splash, FLinearColor(0.78f, 0.65f, 0.46f), FLinearColor::White };
		case EGloamFoeKind::SailKite: return { EGloamMote::Feather, EGloamMote::Glint, FLinearColor(0.59f, 0.89f, 0.96f), FLinearColor::White };
		case EGloamFoeKind::BarbCreeper: return { EGloamMote::Spore, EGloamMote::Chip, FLinearColor(0.64f, 0.92f, 0.43f), FLinearColor::White };
		case EGloamFoeKind::ResinWasp: return { EGloamMote::Glint, EGloamMote::Dust, FLinearColor(1.00f, 0.68f, 0.22f), FLinearColor::White };
		case EGloamFoeKind::ChalkCrawler: return { EGloamMote::Dust, EGloamMote::Chip, FLinearColor(0.95f, 0.84f, 0.75f), FLinearColor::White };
		case EGloamFoeKind::ShadowFry: return { EGloamMote::Star, EGloamMote::Smoke, FLinearColor(0.58f, 0.42f, 0.83f), FLinearColor::White };
		case EGloamFoeKind::RaftLouse: return { EGloamMote::Chip, EGloamMote::Smoke, FLinearColor(0.84f, 0.57f, 0.44f), FLinearColor::White };
		case EGloamFoeKind::DyeLeech: return { EGloamMote::Smoke, EGloamMote::Spore, FLinearColor(0.51f, 0.44f, 0.92f), FLinearColor::White };
		case EGloamFoeKind::SedgeMantis: return { EGloamMote::Leaf, EGloamMote::Chip, FLinearColor(0.72f, 0.85f, 0.60f), FLinearColor::White };
		case EGloamFoeKind::IceOtter: return { EGloamMote::Frost, EGloamMote::Splash, FLinearColor(0.51f, 0.84f, 0.98f), FLinearColor::White };
		case EGloamFoeKind::TrumpetSnail: return { EGloamMote::Splash, EGloamMote::Bubble, FLinearColor(0.89f, 0.68f, 0.92f), FLinearColor::White };
		case EGloamFoeKind::RazorFin: return { EGloamMote::Chip, EGloamMote::Blood, FLinearColor(0.88f, 0.72f, 0.67f), FLinearColor::White };
		case EGloamFoeKind::OysterKnight: return { EGloamMote::Splash, EGloamMote::Glint, FLinearColor(0.71f, 0.94f, 0.87f), FLinearColor::White };
		case EGloamFoeKind::RodKnight: return { EGloamMote::Spark, EGloamMote::Feather, FLinearColor(0.49f, 0.73f, 0.96f), FLinearColor::White };
		case EGloamFoeKind::MeteorWisp: return { EGloamMote::Ember, EGloamMote::Star, FLinearColor(0.25f, 0.89f, 0.59f), FLinearColor::White };
		case EGloamFoeKind::AnchorKeeper: return { EGloamMote::Smoke, EGloamMote::Chip, FLinearColor(0.63f, 0.42f, 0.90f), FLinearColor::White };
		case EGloamFoeKind::AshProwler: return { EGloamMote::Coal, EGloamMote::Smoke, FLinearColor(0.91f, 0.49f, 0.23f), FLinearColor::White };
		case EGloamFoeKind::RotBud: return { EGloamMote::Leaf, EGloamMote::Spore, FLinearColor(0.85f, 0.67f, 0.57f), FLinearColor::White };
		case EGloamFoeKind::GraveDiver: return { EGloamMote::Chip, EGloamMote::Splash, FLinearColor(0.55f, 0.48f, 0.73f), FLinearColor::White };
		case EGloamFoeKind::PrismJailer: return { EGloamMote::Glint, EGloamMote::Star, FLinearColor(0.98f, 0.84f, 0.55f), FLinearColor::White };
		case EGloamFoeKind::CordWasp: return { EGloamMote::Feather, EGloamMote::Page, FLinearColor(0.91f, 0.77f, 0.60f), FLinearColor::White };
		case EGloamFoeKind::FrostPage: return { EGloamMote::Frost, EGloamMote::Glint, FLinearColor(0.65f, 0.84f, 0.96f), FLinearColor::White };
		case EGloamFoeKind::BluePilot: return { EGloamMote::Bubble, EGloamMote::Frost, FLinearColor(0.51f, 0.83f, 0.93f), FLinearColor::White };
		case EGloamFoeKind::RibbonAdder: return { EGloamMote::Spark, EGloamMote::Smoke, FLinearColor(0.44f, 0.55f, 0.92f), FLinearColor::White };
		case EGloamFoeKind::SpearFry: return { EGloamMote::Frost, EGloamMote::Steam, FLinearColor(0.79f, 0.95f, 1.00f), FLinearColor::White };
		case EGloamFoeKind::OrbitWisp: return { EGloamMote::Glint, EGloamMote::Star, FLinearColor(1.00f, 0.80f, 0.46f), FLinearColor::White };
		case EGloamFoeKind::StoneDueller: return { EGloamMote::Leaf, EGloamMote::Chip, FLinearColor(0.85f, 0.57f, 0.55f), FLinearColor::White };
		case EGloamFoeKind::AnchorSeraph: return { EGloamMote::Star, EGloamMote::Glint, FLinearColor(1.00f, 0.89f, 0.60f), FLinearColor::White };
		default:                          return {};
		}
	}

	const TCHAR* const FirstWords[] = {
		TEXT("Harrow"), TEXT("Salt"), TEXT("Tarn"), TEXT("Wane"), TEXT("Gutter"), TEXT("Murk"), TEXT("Fathom"),
		TEXT("Rust"), TEXT("Sallow"), TEXT("Ebb"), TEXT("Cinder"), TEXT("Lull"), TEXT("Mire"), TEXT("Quill")
	};
	const TCHAR* const SecondWords[] = {
		TEXT("Lit"), TEXT("Wound"), TEXT("Tolled"), TEXT("Struck"), TEXT("Sworn"), TEXT("Fed"), TEXT("Worn"),
		TEXT("Kept"), TEXT("Drowned"), TEXT("Hushed"), TEXT("Turned"), TEXT("Marked")
	};
}

AGloamFoe::AGloamFoe(const FObjectInitializer& Init)
	: Super(Init.SetDefaultSubobjectClass<UGloamFoeWalk>(ACharacter::CharacterMovementComponentName))
{
	Team = EGloamTeam::Foe;
	AIControllerClass = AGloamBrain::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	UCharacterMovementComponent* Walk = GetCharacterMovement();
	Walk->bOrientRotationToMovement = true;
	Walk->bUseControllerDesiredRotation = false;
	Walk->RotationRate = FRotator(0.f, 540.f, 0.f);
	Walk->MaxAcceleration = 1900.f;
	Walk->BrakingDecelerationWalking = 1900.f;
	Walk->bCanWalkOffLedges = false;
	Walk->bEnablePhysicsInteraction = false;
	Walk->bUseRVOAvoidance = false;             // crowd following steers instead; the two must not mix
	GetCapsuleComponent()->SetGenerateOverlapEvents(false);      // nobody listens, and every step would gather all that is touched
}

TSubclassOf<AGloamFoe> AGloamFoe::ClassFor(EGloamFoeKind Kind)
{
	if (SummonClass) { return SummonClass; }
	switch (Kind)
	{
	case EGloamFoeKind::Siltling:    return AGloamSiltling::StaticClass();
	case EGloamFoeKind::BrassUsher:  return AGloamBrassUsher::StaticClass();
	case EGloamFoeKind::WickAngler:  return AGloamWickAngler::StaticClass();
	case EGloamFoeKind::ChimeTender: return AGloamChimeTender::StaticClass();
	case EGloamFoeKind::Swellcap:    return AGloamSwellcap::StaticClass();
	case EGloamFoeKind::GlassHeron:  return AGloamGlassHeron::StaticClass();
	case EGloamFoeKind::OldMeridian: return AGloamOldMeridian::StaticClass();
	case EGloamFoeKind::Underbloom:  return AGloamUnderbloom::StaticClass();
	case EGloamFoeKind::KelpHound:    return AGloamKelpHound::StaticClass();
	case EGloamFoeKind::LanternCrab:  return AGloamLanternCrab::StaticClass();
	case EGloamFoeKind::GutterEel:    return AGloamGutterEel::StaticClass();
	case EGloamFoeKind::CinderMoth:   return AGloamCinderMoth::StaticClass();
	case EGloamFoeKind::GlassUrchin:  return AGloamGlassUrchin::StaticClass();
	case EGloamFoeKind::InkRay:       return AGloamInkRay::StaticClass();
	case EGloamFoeKind::DrownedDiver: return AGloamDrownedDiver::StaticClass();
	case EGloamFoeKind::TideCantor:   return AGloamTideCantor::StaticClass();
	case EGloamFoeKind::Lampwright:   return AGloamLampwright::StaticClass();
	case EGloamFoeKind::MotherNacre:  return AGloamMotherNacre::StaticClass();
	case EGloamFoeKind::BellJelly:    return AGloamBellJelly::StaticClass();
	case EGloamFoeKind::RustBoar:     return AGloamRustBoar::StaticClass();
	case EGloamFoeKind::MirrorEelet:  return AGloamMirrorEelet::StaticClass();
	case EGloamFoeKind::StarOwl:      return AGloamStarOwl::StaticClass();
	case EGloamFoeKind::ShieldBailiff: return AGloamShieldBailiff::StaticClass();
	case EGloamFoeKind::WickPriest:   return AGloamWickPriest::StaticClass();
	case EGloamFoeKind::BombRunner:   return AGloamBombRunner::StaticClass();
	case EGloamFoeKind::ChoirmasterEbb: return AGloamChoirmaster::StaticClass();
	case EGloamFoeKind::OrphanEngine: return AGloamOrphanEngine::StaticClass();
	case EGloamFoeKind::MayorOfTin:   return AGloamMayor::StaticClass();
	case EGloamFoeKind::TheDream:     return AGloamDream::StaticClass();
	case EGloamFoeKind::TinWarden:    return AGloamTinWarden::StaticClass();
	case EGloamFoeKind::Shutterback:  return AGloamShutterback::StaticClass();
	case EGloamFoeKind::WaxDancer:    return AGloamWaxDancer::StaticClass();
	case EGloamFoeKind::ClingLamprey: return AGloamClingLamprey::StaticClass();
	case EGloamFoeKind::PearlDigger:  return AGloamPearlDigger::StaticClass();
	case EGloamFoeKind::Dreamcalf:    return AGloamDreamcalf::StaticClass();
	case EGloamFoeKind::HookMan:      return AGloamHookMan::StaticClass();
	case EGloamFoeKind::LampThief:    return AGloamLampThief::StaticClass();
	case EGloamFoeKind::KilnCaptain: return AGloamKilnCaptain::StaticClass();
	case EGloamFoeKind::OrchardWidow: return AGloamOrchardWidow::StaticClass();
	case EGloamFoeKind::FerrymanOfRime: return AGloamFerrymanOfRime::StaticClass();
	case EGloamFoeKind::MoonBroker: return AGloamMoonBroker::StaticClass();
	case EGloamFoeKind::OssuarySaint: return AGloamOssuarySaint::StaticClass();
	case EGloamFoeKind::WireMother: return AGloamWireMother::StaticClass();
	case EGloamFoeKind::PageTurner: return AGloamPageTurner::StaticClass();
	case EGloamFoeKind::CombRegent: return AGloamCombRegent::StaticClass();
	case EGloamFoeKind::ChainStar: return AGloamChainStar::StaticClass();
	case EGloamFoeKind::MireBeacon: return AGloamMireBeacon::StaticClass();
	case EGloamFoeKind::RibKing: return AGloamRibKing::StaticClass();
	case EGloamFoeKind::WellSinger: return AGloamWellSinger::StaticClass();
	case EGloamFoeKind::ShardHeron: return AGloamShardHeron::StaticClass();
	case EGloamFoeKind::TarAdmiral: return AGloamTarAdmiral::StaticClass();
	case EGloamFoeKind::EclipseTwin: return AGloamEclipseTwin::StaticClass();
	case EGloamFoeKind::LastAurora: return AGloamLastAurora::StaticClass();
	case EGloamFoeKind::AshGunner: return AGloamAshGunner::StaticClass();
	case EGloamFoeKind::ThornDrone: return AGloamThornDrone::StaticClass();
	case EGloamFoeKind::RimeOarsman: return AGloamRimeOarsman::StaticClass();
	case EGloamFoeKind::GiltDecoy: return AGloamGiltDecoy::StaticClass();
	case EGloamFoeKind::WireMite: return AGloamWireMite::StaticClass();
	case EGloamFoeKind::PaperKite: return AGloamPaperKite::StaticClass();
	case EGloamFoeKind::BoneLancer: return AGloamBoneLancer::StaticClass();
	case EGloamFoeKind::TarLeech: return AGloamTarLeech::StaticClass();
	case EGloamFoeKind::SableMaw: return AGloamSableMaw::StaticClass();
	case EGloamFoeKind::FacetWarden: return AGloamFacetWarden::StaticClass();
	case EGloamFoeKind::GaleRook: return AGloamGaleRook::StaticClass();
	case EGloamFoeKind::RootGovernor: return AGloamRootGovernor::StaticClass();
	case EGloamFoeKind::CenserBear: return AGloamCenserBear::StaticClass();
	case EGloamFoeKind::TideEmpress: return AGloamTideEmpress::StaticClass();
	case EGloamFoeKind::BellDiver: return AGloamBellDiver::StaticClass();
	case EGloamFoeKind::TangleHart: return AGloamTangleHart::StaticClass();
	case EGloamFoeKind::PistonDrake: return AGloamPistonDrake::StaticClass();
	case EGloamFoeKind::GlassScorpion: return AGloamGlassScorpion::StaticClass();
	case EGloamFoeKind::MoonHarvester: return AGloamMoonHarvester::StaticClass();
	case EGloamFoeKind::BlackQuill: return AGloamBlackQuill::StaticClass();
	case EGloamFoeKind::WhiteCrucible: return AGloamWhiteCrucible::StaticClass();
	case EGloamFoeKind::SaltMatron: return AGloamSaltMatron::StaticClass();
	case EGloamFoeKind::OrchidHydra: return AGloamOrchidHydra::StaticClass();
	case EGloamFoeKind::SapphireJudge: return AGloamSapphireJudge::StaticClass();
	case EGloamFoeKind::BronzeAbbot: return AGloamBronzeAbbot::StaticClass();
	case EGloamFoeKind::FlourTitan: return AGloamFlourTitan::StaticClass();
	case EGloamFoeKind::NightPorter: return AGloamNightPorter::StaticClass();
	case EGloamFoeKind::SpoolHound: return AGloamSpoolHound::StaticClass();
	case EGloamFoeKind::RoyalDrone: return AGloamRoyalDrone::StaticClass();
	case EGloamFoeKind::FenOracle: return AGloamFenOracle::StaticClass();
	case EGloamFoeKind::IvoryCarver: return AGloamIvoryCarver::StaticClass();
	case EGloamFoeKind::KeeperOfDawn: return AGloamKeeperOfDawn::StaticClass();
	case EGloamFoeKind::SiltSkater: return AGloamSiltSkater::StaticClass();
	case EGloamFoeKind::OpalCrab: return AGloamOpalCrab::StaticClass();
	case EGloamFoeKind::RiggingWasp: return AGloamRiggingWasp::StaticClass();
	case EGloamFoeKind::VineSaw: return AGloamVineSaw::StaticClass();
	case EGloamFoeKind::RimeAcolyte: return AGloamRimeAcolyte::StaticClass();
	case EGloamFoeKind::PearlGuard: return AGloamPearlGuard::StaticClass();
	case EGloamFoeKind::DepthCharge: return AGloamDepthCharge::StaticClass();
	case EGloamFoeKind::Mossback: return AGloamMossback::StaticClass();
	case EGloamFoeKind::CoalWorm: return AGloamCoalWorm::StaticClass();
	case EGloamFoeKind::StarMoth: return AGloamStarMoth::StaticClass();
	case EGloamFoeKind::InkSnail: return AGloamInkSnail::StaticClass();
	case EGloamFoeKind::ChoirMask: return AGloamChoirMask::StaticClass();
	case EGloamFoeKind::BaleenMonarch: return AGloamBaleenMonarch::StaticClass();
	case EGloamFoeKind::VerdigrisLord: return AGloamVerdigrisLord::StaticClass();
	case EGloamFoeKind::SkiffOfMirrors: return AGloamSkiffOfMirrors::StaticClass();
	case EGloamFoeKind::PottersBull: return AGloamPottersBull::StaticClass();
	case EGloamFoeKind::ScarletSleeper: return AGloamScarletSleeper::StaticClass();
	case EGloamFoeKind::NorthDuelist: return AGloamNorthDuelist::StaticClass();
	case EGloamFoeKind::DustCantor: return AGloamDustCantor::StaticClass();
	case EGloamFoeKind::MotherTallow: return AGloamMotherTallow::StaticClass();
	case EGloamFoeKind::HookMarshal: return AGloamHookMarshal::StaticClass();
	case EGloamFoeKind::DynamoRay: return AGloamDynamoRay::StaticClass();
	case EGloamFoeKind::ReedBaron: return AGloamReedBaron::StaticClass();
	case EGloamFoeKind::NoonJackal: return AGloamNoonJackal::StaticClass();
	case EGloamFoeKind::FoamSculptor: return AGloamFoamSculptor::StaticClass();
	case EGloamFoeKind::BasaltAlbatross: return AGloamBasaltAlbatross::StaticClass();
	case EGloamFoeKind::SulfurWyrm: return AGloamSulfurWyrm::StaticClass();
	case EGloamFoeKind::ScrewPine: return AGloamScrewPine::StaticClass();
	case EGloamFoeKind::RubyBehemoth: return AGloamRubyBehemoth::StaticClass();
	case EGloamFoeKind::FoldedAdmiral: return AGloamFoldedAdmiral::StaticClass();
	case EGloamFoeKind::JarBearer: return AGloamJarBearer::StaticClass();
	case EGloamFoeKind::ReefSmith: return AGloamReefSmith::StaticClass();
	case EGloamFoeKind::IronHarpoon: return AGloamIronHarpoon::StaticClass();
	case EGloamFoeKind::LaceWeaver: return AGloamLaceWeaver::StaticClass();
	case EGloamFoeKind::SpineColossus: return AGloamSpineColossus::StaticClass();
	case EGloamFoeKind::FossilQueen: return AGloamFossilQueen::StaticClass();
	case EGloamFoeKind::FossilRam: return AGloamFossilRam::StaticClass();
	case EGloamFoeKind::UmbraOracle: return AGloamUmbraOracle::StaticClass();
	case EGloamFoeKind::CinderIsle: return AGloamCinderIsle::StaticClass();
	case EGloamFoeKind::IndigoSpinner: return AGloamIndigoSpinner::StaticClass();
	case EGloamFoeKind::BladeHeron: return AGloamBladeHeron::StaticClass();
	case EGloamFoeKind::FloeBreaker: return AGloamFloeBreaker::StaticClass();
	case EGloamFoeKind::SpiralSinger: return AGloamSpiralSinger::StaticClass();
	case EGloamFoeKind::SawtoothKing: return AGloamSawtoothKing::StaticClass();
	case EGloamFoeKind::CageMother: return AGloamCageMother::StaticClass();
	case EGloamFoeKind::LightningStag: return AGloamLightningStag::StaticClass();
	case EGloamFoeKind::EmeraldMeteor: return AGloamEmeraldMeteor::StaticClass();
	case EGloamFoeKind::WorldChain: return AGloamWorldChain::StaticClass();
	case EGloamFoeKind::SootHound: return AGloamSootHound::StaticClass();
	case EGloamFoeKind::ThornBride: return AGloamThornBride::StaticClass();
	case EGloamFoeKind::OssifiedWhaler: return AGloamOssifiedWhaler::StaticClass();
	case EGloamFoeKind::WardenOfGlass: return AGloamWardenOfGlass::StaticClass();
	case EGloamFoeKind::Sailmaker: return AGloamSailmaker::StaticClass();
	case EGloamFoeKind::DrownedHeir: return AGloamDrownedHeir::StaticClass();
	case EGloamFoeKind::BoneNavigator: return AGloamBoneNavigator::StaticClass();
	case EGloamFoeKind::WestViper: return AGloamWestViper::StaticClass();
	case EGloamFoeKind::WhiteNarwhal: return AGloamWhiteNarwhal::StaticClass();
	case EGloamFoeKind::StarCradle: return AGloamStarCradle::StaticClass();
	case EGloamFoeKind::PetalRonin: return AGloamPetalRonin::StaticClass();
	case EGloamFoeKind::SunBelow: return AGloamSunBelow::StaticClass();
	case EGloamFoeKind::BonePilot: return AGloamBonePilot::StaticClass();
	case EGloamFoeKind::PennySlug: return AGloamPennySlug::StaticClass();
	case EGloamFoeKind::EchoSailor: return AGloamEchoSailor::StaticClass();
	case EGloamFoeKind::GlazeTick: return AGloamGlazeTick::StaticClass();
	case EGloamFoeKind::DrowseBat: return AGloamDrowseBat::StaticClass();
	case EGloamFoeKind::CompassSquire: return AGloamCompassSquire::StaticClass();
	case EGloamFoeKind::HushMoth: return AGloamHushMoth::StaticClass();
	case EGloamFoeKind::WaxDrifter: return AGloamWaxDrifter::StaticClass();
	case EGloamFoeKind::ChainHauler: return AGloamChainHauler::StaticClass();
	case EGloamFoeKind::BatteryFry: return AGloamBatteryFry::StaticClass();
	case EGloamFoeKind::LilyHopper: return AGloamLilyHopper::StaticClass();
	case EGloamFoeKind::SunScarab: return AGloamSunScarab::StaticClass();
	case EGloamFoeKind::SoapJelly: return AGloamSoapJelly::StaticClass();
	case EGloamFoeKind::CliffGull: return AGloamCliffGull::StaticClass();
	case EGloamFoeKind::VentImp: return AGloamVentImp::StaticClass();
	case EGloamFoeKind::SpindleCrab: return AGloamSpindleCrab::StaticClass();
	case EGloamFoeKind::GarnetBorer: return AGloamGarnetBorer::StaticClass();
	case EGloamFoeKind::PaperSwift: return AGloamPaperSwift::StaticClass();
	case EGloamFoeKind::ChainPot: return AGloamChainPot::StaticClass();
	case EGloamFoeKind::CoralAnvil: return AGloamCoralAnvil::StaticClass();
	case EGloamFoeKind::NetRunner: return AGloamNetRunner::StaticClass();
	case EGloamFoeKind::SailKite: return AGloamSailKite::StaticClass();
	case EGloamFoeKind::BarbCreeper: return AGloamBarbCreeper::StaticClass();
	case EGloamFoeKind::ResinWasp: return AGloamResinWasp::StaticClass();
	case EGloamFoeKind::ChalkCrawler: return AGloamChalkCrawler::StaticClass();
	case EGloamFoeKind::ShadowFry: return AGloamShadowFry::StaticClass();
	case EGloamFoeKind::RaftLouse: return AGloamRaftLouse::StaticClass();
	case EGloamFoeKind::DyeLeech: return AGloamDyeLeech::StaticClass();
	case EGloamFoeKind::SedgeMantis: return AGloamSedgeMantis::StaticClass();
	case EGloamFoeKind::IceOtter: return AGloamIceOtter::StaticClass();
	case EGloamFoeKind::TrumpetSnail: return AGloamTrumpetSnail::StaticClass();
	case EGloamFoeKind::RazorFin: return AGloamRazorFin::StaticClass();
	case EGloamFoeKind::OysterKnight: return AGloamOysterKnight::StaticClass();
	case EGloamFoeKind::RodKnight: return AGloamRodKnight::StaticClass();
	case EGloamFoeKind::MeteorWisp: return AGloamMeteorWisp::StaticClass();
	case EGloamFoeKind::AnchorKeeper: return AGloamAnchorKeeper::StaticClass();
	case EGloamFoeKind::AshProwler: return AGloamAshProwler::StaticClass();
	case EGloamFoeKind::RotBud: return AGloamRotBud::StaticClass();
	case EGloamFoeKind::GraveDiver: return AGloamGraveDiver::StaticClass();
	case EGloamFoeKind::PrismJailer: return AGloamPrismJailer::StaticClass();
	case EGloamFoeKind::CordWasp: return AGloamCordWasp::StaticClass();
	case EGloamFoeKind::FrostPage: return AGloamFrostPage::StaticClass();
	case EGloamFoeKind::BluePilot: return AGloamBluePilot::StaticClass();
	case EGloamFoeKind::RibbonAdder: return AGloamRibbonAdder::StaticClass();
	case EGloamFoeKind::SpearFry: return AGloamSpearFry::StaticClass();
	case EGloamFoeKind::OrbitWisp: return AGloamOrbitWisp::StaticClass();
	case EGloamFoeKind::StoneDueller: return AGloamStoneDueller::StaticClass();
	case EGloamFoeKind::AnchorSeraph: return AGloamAnchorSeraph::StaticClass();
	default:                         return AGloamSiltling::StaticClass();
	}
}

void AGloamFoe::Setup(const FGloamFoeSpawn& InSpawn)
{
	Spawn = InSpawn;
	Row = GloamRules::Foe(Spawn.Kind);
	Dice.Initialize(static_cast<int32>(HashCombine(GetTypeHash(Spawn.Location), static_cast<uint32>(FMath::Rand()))));

	GetCapsuleComponent()->SetCapsuleSize(Row.CapsuleRadius, FMath::Max(Row.CapsuleHalfHeight, Row.CapsuleRadius));

	float HealthShare = Spawn.HealthScale;
	float DamageShare = Spawn.DamageScale;
	if (IsElite())
	{
		HealthShare *= GloamFoeLocal::EliteHealth * (1.f + GloamFoeLocal::EliteHealthPerTrait * (Spawn.Traits.Num() - 1));
		DamageShare *= GloamFoeLocal::EliteDamage;
	}
	SetMaxHealth(Row.Health * GloamRules::FoeHealthScale(Spawn.Floor) * HealthShare, true);
	BaseHit = Row.Damage * GloamRules::FoeDamageScale(Spawn.Floor) * DamageShare;
	if (Row.bBoss) { ChillShare = 0.15f; }

	GetCharacterMovement()->MaxWalkSpeed = Row.Speed;
	RollName();
}

void AGloamFoe::RollName()
{
	FoeName = Row.Name;
	if (!IsElite()) { return; }
	const FString Whole = Row.Name.ToString();
	FString Before;
	FString Last;
	if (!Whole.Split(TEXT(" "), &Before, &Last, ESearchCase::IgnoreCase, ESearchDir::FromEnd)) { Last = Whole; }
	const TCHAR* First = GloamFoeLocal::FirstWords[Dice.RandHelper(UE_ARRAY_COUNT(GloamFoeLocal::FirstWords))];
	const TCHAR* Second = GloamFoeLocal::SecondWords[Dice.RandHelper(UE_ARRAY_COUNT(GloamFoeLocal::SecondWords))];
	FoeName = FText::FromString(FString::Printf(TEXT("%s-%s %s"), First, Second, *Last));
}

void AGloamFoe::BeginPlay()
{
	// Size and height first: the body and the brain read them. The walking surface is always Z = 0.
	if (IsElite()) { SetActorScale3D(FVector(GloamFoeLocal::EliteSize)); }
	FVector At = GetActorLocation();
	At.Z = GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f;
	SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
	AimPoint = Feet() + GetActorForwardVector() * 100.f;

	Super::BeginPlay();
	BuildBody();

	if (Spawn.Traits.Num() > 0)
	{
		TraitPart = NewObject<UGloamTraits>(this);
		TraitPart->Begin(this, Spawn.Traits);
		TraitPart->RegisterComponent();
	}

	const bool bWanted = Spawn.bAwake || bAwake;
	bAwake = false;
	SetAsleep(true);
	if (bWanted) { Rouse(true); }
}

void AGloamFoe::EndPlay(const EEndPlayReason::Type Reason)
{
	DropToken();
	CancelWarnings();
	Super::EndPlay(Reason);
}

bool AGloamFoe::IsBoss() const { return GloamRules::Foe(Spawn.Kind).bBoss; }
bool AGloamFoe::IsAwake() const { return bAwake; }

int32 AGloamFoe::CountAwake(const UObject* WorldContext)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	if (!Mode) { return 0; }
	int32 Count = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		if (Entry.IsValid() && Entry->IsUp() && Entry->bAwake) { ++Count; }
	}
	return Count;
}

void AGloamFoe::Wake() { Rouse(false); }

bool AGloamFoe::Rouse(bool bForce)
{
	if (bAwake) { return true; }
	if (bFallen) { return false; }
	if (!bForce && GloamState::StandsStill(*this)) { return false; }      // brass in a vault that has stopped: a noise does not wind it
	if (!HasActorBegunPlay())
	{
		bAwake = true;                          // BeginPlay does the rest
		return true;
	}
	if (!IsBoss() && CountAwake(this) >= MostAwake)
	{
		if (!bForce)
		{
			bEager = true;                      // called for, but there is no room yet: its brain keeps asking
			return false;
		}
		MakeRoom();
	}
	bAwake = true;
	bEager = false;
	FarFor = 0.f;
	WokeUp();
	if (UGloamSparks* Real = IsBoss() ? UGloamSparks::Get(this) : nullptr) { Real->BossWakes(GetRootComponent(), GetSimpleCollisionRadius(), GloamFoeLocal::StuffOf(Spawn.Kind).Tint); }
	return true;
}

// The awake foe that would be missed least lies down for a while.
bool AGloamFoe::MakeRoom()
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return true; }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const FVector Middle = Hero ? Hero->GetActorLocation() : GetActorLocation();
	AGloamFoe* Furthest = nullptr;
	double Best = FMath::Square(500.0);         // never one that is at the hero's throat
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Other = Entry.Get();
		if (!Other || Other == this || !Other->IsUp() || !Other->bAwake || Other->IsBoss() || Other->bBuried) { continue; }
		const AGloamBrain* Brain = Other->GetBrain();
		if (Brain && Brain->IsAttacking()) { continue; }
		const double Far = FVector::DistSquared2D(Middle, Other->GetActorLocation());
		if (Far > Best)
		{
			Best = Far;
			Furthest = Other;
		}
	}
	if (!Furthest) { return false; }
	Furthest->Doze(true);
	return true;
}

void AGloamFoe::Doze(bool bWantsBack)
{
	if (!bAwake || bFallen || IsBoss()) { return; }
	bAwake = false;
	bEager = bWantsBack;
	DropToken();
	CancelWarnings();
	StopActing();
	Prey.Reset();
	LureActor.Reset();
	PreyLeft = LureLeft = 0.f;
	DozedOff();
	if (TraitPart) { TraitPart->LetGo(); }
	SetAsleep(true);
}

// Sleepers keep only their brain, which looks up three times a second.
void AGloamFoe::SetAsleep(bool bOn)
{
	SetActorTickEnabled(!bOn);
	UCharacterMovementComponent* Walk = GetCharacterMovement();
	if (bOn) { Walk->StopMovementImmediately(); }
	Walk->SetComponentTickEnabled(!bOn);
	if (Puppet) { Puppet->SetComponentTickEnabled(!bOn && !Figure); }
	if (Figure) { Figure->SetComponentTickEnabled(!bOn); }
	if (TraitPart) { TraitPart->SetComponentTickEnabled(!bOn); }
	if (AGloamBrain* Brain = GetBrain()) { Brain->SetAsleep(bOn); }
}

// The game mode plays the boss cue and banner, so nothing is announced here but its own voice.
void AGloamFoe::WokeUp()
{
	SetAsleep(false);
	if (IsRooted()) { GetCharacterMovement()->DisableMovement(); }
	CallLeft = GloamFoeLocal::NeighbourDelay;
	PreyRest = FMath::FRandRange(0.5f, 2.f);
	IdleVoice = FMath::FRandRange(3.f, 9.f);
	Say(EGloamVoice::Alert);
}

void AGloamFoe::WakeNeighbours()
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return; }
	const FVector Here = GetActorLocation();
	const float Calls = GloamState::CallReach(Mode->GetFloorInfo(), GloamRoads::WakeReach(Mode->GetFloorInfo(), GloamFoeLocal::NeighbourReach));
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Other = Entry.Get();
		if (Other && Other != this && Other->IsUp() && !Other->bAwake && !Other->KeepsToItself()
			&& FVector::DistSquared2D(Here, Other->GetActorLocation()) < FMath::Square(Calls)
			&& !FGloamExtrasHand::IsMuffled(this, Here, Other->GetActorLocation()))      // a shut door between them
		{
			Other->Wake();
		}
	}
}

void AGloamFoe::DrawTo(AActor* Lure, float Seconds)
{
	if (IsBoss() || bFallen || !Lure || Seconds <= 0.f) { return; }
	LureActor = Lure;
	LureLeft = Seconds;
	Rouse(true);
}

void AGloamFoe::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bFallen) { return; }
	if (GetActorLocation().Z < -600.f)
	{
		// Pushed out of the world somehow. It must not keep the floor or a boss gate waiting.
		UE_LOG(LogGloam, Warning, TEXT("%s fell out of the floor and was removed"), *GetName());
		Fall(nullptr);
		return;
	}
	if (!bAwake) { return; }

	if (CallLeft > 0.f)
	{
		CallLeft -= DeltaTime;
		if (CallLeft <= 0.f && !GloamDuty::IsOwn(Duty)) { WakeNeighbours(); }      // a war is no alarm
	}
	if (LureLeft > 0.f)
	{
		LureLeft -= DeltaTime;
		if (LureLeft <= 0.f) { LureActor.Reset(); }
	}
	HasteLeft = FMath::Max(HasteLeft - DeltaTime, 0.f);
	VoiceRest = FMath::Max(VoiceRest - DeltaTime, 0.f);
	IdleVoice -= DeltaTime;
	if (IdleVoice <= 0.f)
	{
		IdleVoice = FMath::FRandRange(6.f, 16.f);
		if (!bBuried) { Say(EGloamVoice::Idle); }
	}
	WatchPrey(DeltaTime);

	const float Pace = TravelPace();
	GetCharacterMovement()->MaxWalkSpeed = Row.Speed * Pace;
	const AActor* Target = TargetActor();
	const float ToTarget = Target ? static_cast<float>(FVector::Dist2D(GetActorLocation(), Target->GetActorLocation())) : 0.f;
	if (Puppet && !Figure)
	{
		if (Target && ToTarget < GloamFoeLocal::LookReach) { Puppet->SetLook(Target->GetActorLocation() + FVector(0.0, 0.0, 30.0)); }
		else { Puppet->ClearLook(); }
	}
	if (Figure)
	{
		Figure->SetAim(Target && ToTarget < GloamFoeLocal::LookReach ? FacingTo(Target->GetActorLocation()) : GetActorForwardVector());
		Figure->SetPace(FMath::Max(Pace, 0.4f));
	}

	// The hero ran past and is long gone. Lying down again makes room for others.
	const AGloamWizard* Hero = GetHeroUp();
	const bool bFar = Hero && !Spawn.bAwake && !IsBoss()
		&& FVector::DistSquared2D(Hero->GetActorLocation(), GetActorLocation()) > FMath::Square(GloamFoeLocal::ForgetReach);
	FarFor = bFar ? FarFor + DeltaTime : 0.f;
	if (FarFor > 4.f && !bBuried)
	{
		Doze(false);
		return;
	}
	AwakeTick(DeltaTime);
}

// ---------------------------------------------------------------- Companions of the hero

void AGloamFoe::Hunt(AGloamCreature* Who, float Seconds)
{
	Prey = Who;
	PreyLeft = Seconds;
	PreyRest = Seconds + Dice.FRandRange(4.f, 7.f);
}

void AGloamFoe::WatchPrey(float DeltaTime)
{
	PreyRest = FMath::Max(PreyRest - DeltaTime, 0.f);
	if (PreyLeft > 0.f)
	{
		PreyLeft -= DeltaTime;
		if (PreyLeft <= 0.f || !Prey.IsValid() || !Prey->IsUp())
		{
			PreyLeft = 0.f;
			Prey.Reset();
		}
		return;
	}
	PreyLook -= DeltaTime;
	if (PreyLook > 0.f || PreyRest > 0.f || KeepsToItself() || IsBoss() || IsRooted()) { return; }
	PreyLook = 0.4f;
	const AGloamWizard* Hero = GetHeroUp();
	const FVector Here = GetActorLocation();
	const double ToHero = Hero ? FVector::DistSquared2D(Here, Hero->GetActorLocation()) : UE_BIG_NUMBER;
	for (const TWeakObjectPtr<AGloamCreature>& Entry : HeroSide(GetWorld()))
	{
		AGloamCreature* Friend = Entry.Get();
		if (!Friend || Friend == Hero || !Friend->IsUp()) { continue; }
		const double Far = FVector::DistSquared2D(Here, Friend->GetActorLocation());
		if (Far > FMath::Square(GloamFoeLocal::PreyReach) || Far > ToHero) { continue; }
		if (Dice.FRand() < 0.45f) { Hunt(Friend, Dice.FRandRange(1.5f, 2.5f)); }
		else { PreyRest = 1.5f; }
		return;
	}
}

float AGloamFoe::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	if (bBuried) { return -1.f; }
	Rouse(true);
	if (IsThrown(Hit, Causer))
	{
		// A bailiff who holds his door in the way takes what was meant for those behind him.
		AGloamShieldBailiff* Door = AGloamShieldBailiff::Between(*this, Causer->GetActorLocation());
		if (Door)
		{
			Door->Clang(Causer->GetActorLocation());
			UGloamPacks::DoorStruck(*Door);
			if (UGloamGuard* Guard = UGloamGuard::Get(this)) { Guard->DoorStruck(*Door, Hit); }
			return -1.f;
		}
	}
	LastElement = Hit.Element;
	const FVector Away = (GetActorLocation() - Hit.Origin).GetSafeNormal2D();
	LastBlow = Away * FMath::Clamp(120.f + FMath::Max(Hit.PushSpeed, 0.f) * 0.7f, 120.f, 620.f);
	AGloamCreature* Biter = Cast<AGloamCreature>(Causer);
	if (Biter && GloamSides::IsHeroSide(Biter) && !Biter->IsA<AGloamWizard>() && Biter->IsUp()
		&& PreyLeft <= 0.f && PreyRest <= 0.f && !IsBoss() && !IsRooted() && Dice.FRand() < 0.6f)
	{
		Hunt(Biter, Dice.FRandRange(1.5f, 2.5f));
	}
	float Amount = Hit.Amount * (GloamSides::IsHeroSide(Biter) ? GloamBook::DamageTo(this, GetKind()) : 1.f);       // a full page of the field book
	Amount *= GloamLifeWorld::HazardShare(*this, Hit, Causer);
	const FGloamHit Whole = Hit;                // for the stagger bar: the next lines take push and stagger away
	if (IsBoss() || IsRooted())
	{
		Hit.PushSpeed = 0.f;
		Hit.bStagger = false;
	}
	else if (IsElite()) { Hit.PushSpeed *= 0.6f; }
	if (TraitPart) { Amount = TraitPart->Filter(Hit, Amount, Causer); }
	if (Amount < 0.f) { return Amount; }        // thrown back: not even its push arrives
	if (IsKept())
	{
		Amount *= GloamFoeLocal::KeptShare;
		if (Hit.bStatus)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Ember, GetActorLocation() + FVector(0.0, 0.0, 40.0), FVector::UpVector, 5, 140.f, 0.6f); }
		}
	}
	Amount = GloamNacre::Weigh(*this, Whole, Amount);     // a Pearl Digger's shell takes its part first
	if (Hit.bStagger) { Stagger(0.7f); }
	if (UGloamGuard* Guard = UGloamGuard::Get(this)) { Amount = Guard->Weigh(*this, Whole, Amount); }
	return Amount;
}

bool AGloamFoe::TurnsShots() const { return TraitPart && TraitPart->IsMirroring(); }

bool AGloamFoe::IsKept() const
{
	const AGloamFoe* Priest = Keeper.Get();
	return Priest && Priest != this && Priest->IsUp() && Priest->IsAwake() && Priest->KeepsOthers();
}

// Hits do not say what dealt them. Ticks do not count, and neither do companions: they come close to bite.
bool AGloamFoe::IsThrown(const FGloamHit& Hit, const AActor* Causer) const
{
	if (!Hit.bStatus || !Causer || !Causer->IsA<AGloamWizard>()) { return false; }
	const float Far = static_cast<float>(FVector::Dist2D(Causer->GetActorLocation(), GetActorLocation()));
	return Far - GetSimpleCollisionRadius() > GloamFoeLocal::ThrownFrom;
}

void AGloamFoe::HurtShown(const FGloamHit& Hit, float Amount)
{
	Super::HurtShown(Hit, Amount);
	const float Weight = FMath::Clamp(Amount / FMath::Max(MaxHealth, 1.f) * 4.f, 0.2f, 1.f);
	if (Figure)
	{
		Figure->Flash();
		const AGloamBrain* Brain = GetBrain();
		if (!IsBoss() && Brain && Brain->GetMind() != EGloamMind::Windup && Brain->GetMind() != EGloamMind::Strike
			&& Brain->GetMind() != EGloamMind::Stagger)
		{
			Figure->Act(Weight > 0.8f ? EGloamAct::HurtHeavy : EGloamAct::HurtLight, 0.4f, 0.2f);
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const GloamFoeLocal::FStuff Stuff = GloamFoeLocal::StuffOf(Spawn.Kind);
		const FVector Way = (LastBlow.GetSafeNormal() + FVector(0.0, 0.0, 0.5)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		const FVector At = GetActorLocation() - LastBlow.GetSafeNormal() * GetSimpleCollisionRadius() * 0.4f;
		const int32 Count = 4 + FMath::RoundToInt32(Weight * 8.f) + (Hit.bCrit ? 5 : 0);
		Fx->Motes(Stuff.First, At, Way, Count, 260.f, 0.45f, 1.f, Stuff.Tint);
		Fx->Motes(Stuff.Second, At, Way, Count / 2, 180.f, 0.7f, 1.f, Stuff.SecondTint);
	}
	if (Health > 0.f && VoiceRest <= 0.f)
	{
		VoiceRest = 0.4f;
		Say(EGloamVoice::Hurt);
	}
}

void AGloamFoe::FallShown()
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const GloamFoeLocal::FStuff Stuff = GloamFoeLocal::StuffOf(Spawn.Kind);
	const FVector At = GetActorLocation();
	const float Size = FMath::Clamp(GetSimpleCollisionRadius() / 40.f, 0.6f, 3.f);
	const FVector Way = (LastBlow.GetSafeNormal() * 0.8 + FVector::UpVector).GetSafeNormal();
	Fx->Motes(Stuff.First, At, Way, FMath::RoundToInt32(16.f * Size), 320.f, 0.75f, 1.f + 0.2f * Size, Stuff.Tint);
	Fx->Motes(Stuff.Second, At, FVector::UpVector, FMath::RoundToInt32(10.f * Size), 240.f, 0.9f, 1.f + 0.2f * Size, Stuff.SecondTint);
}

void AGloamFoe::Fall(AActor* Causer)
{
	if (bFallen) { return; }
#if !UE_BUILD_SHIPPING
	// A natural detonation has no recovery phase. The trial must distinguish a
	// self-triggered burst from a hero kill, an interruption or the tour cleanup.
	if (Causer == this && Spawn.bNoRewards && (Spawn.Kind == EGloamFoeKind::Swellcap || Spawn.Kind == EGloamFoeKind::BombRunner))
	{
		const auto* Trace = IConsoleManager::Get().FindConsoleVariable(TEXT("Gloam.PackTrace"));
		if (Trace && Trace->GetInt() != 0)
		{
			const FString KindName = StaticEnum<EGloamFoeKind>()->GetNameStringByValue(GloamIndex(Spawn.Kind));
			UE_LOG(LogGloam, Display, TEXT("PACK BURST %s %u %.4f"), *KindName, static_cast<uint32>(GetUniqueID()), GetWorld()->GetTimeSeconds());
		}
	}
#endif
	if (bBuried) { Bury(false); }
	if (bGlass) { ShowGlass(false); }
	DropToken();
	CancelWarnings();
	if (AGloamBrain* Brain = GetBrain()) { Brain->Halt(); }

	const bool bBoss = IsBoss();
	Keeper.Reset();
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector At = GetActorLocation();
		Fx->Cue(bBoss ? EGloamCue::BossFall : (IsElite() ? EGloamCue::EliteFall : EGloamCue::FoeFall), At);
		if (!bBoss) { Fx->Cue(GloamFindSounds::BlowCue(Spawn.Kind), At, 0.68f); }             // what it was made of comes down
		if (IsElite()) { Fx->Cue(EGloamCue::EliteBurst, At); }
		// Ash, ice, sparks or dust: it ends the way it was ended. Whoever burst by himself has shown that already.
		if (Causer && Causer != this) { Fx->FallOf(At, GetSimpleCollisionRadius(), LastElement, IsElite() || bBoss); }
		if (UGloamSparks* Real = bBoss ? UGloamSparks::Get(this) : nullptr) { Real->BossFall(At, GetSimpleCollisionRadius(), LastElement); }
	}
	// The body keeps a little of the colour while it comes apart: frosted, glowing or charged.
	if (Causer && LastElement != EGloamElement::Force) { ShowGlow(GloamElementColour(LastElement), LastElement == EGloamElement::Volt ? 0.9f : 0.6f); }
	if (GloamFoeLocal::MayRise(Spawn.Kind) && !bRaised && !IsElite() && !SummonClass)
	{
		GloamFoeLocal::SweepGraves(GetWorld());
		if (GloamFoeLocal::Graves.Num() >= GloamFoeLocal::MostGraves) { GloamFoeLocal::Graves.RemoveAt(0); }
		GloamFoeLocal::FGrave& Grave = GloamFoeLocal::Graves.AddDefaulted_GetRef();
		Grave.World = GetWorld();
		Grave.Kind = Spawn.Kind;
		Grave.At = Feet();
		Grave.Since = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	}
	Say(EGloamVoice::Fall);
	FallShown();
	const float Left = bBoss ? GloamFoeLocal::BossCorpseSeconds : GloamFoeLocal::CorpseSeconds;
	SetLifeSpan(Left);
	if (TraitPart) { TraitPart->FoeFell(); }
	UGloamTraits::Mourn(*this);
	Super::Fall(Causer);
	SetActorTickEnabled(true);                  // the rest of the fall is drawn even if it was asleep
	if (Figure)
	{
		Figure->SetComponentTickEnabled(true);
		Figure->Act(EGloamAct::Fall, 1.6f, 0.5f);
		Figure->Dissolve(Left - 0.3f);
		if (Causer && Causer != this && !IsRooted() && !GloamSky::IsGoingOver(*this)) { GloamDebris::PushFallen(this, LastBlow); }
	}
	else if (Puppet)
	{
		Puppet->SetComponentTickEnabled(true);
		Puppet->SetLift(0.f);
		Puppet->SetBlow(LastBlow);
		Puppet->Collapse(Left - 0.2f);
	}
}

// ---------------------------------------------------------------- Body

bool AGloamFoe::TryDress(FName MeshName, EGloamStance Stance, float Height)
{
	UGloamBody* Skinned = NewObject<UGloamBody>(this);
	Skinned->SetupAttachment(GetCapsuleComponent());
	Skinned->SetRelativeLocation(FVector(0.0, 0.0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	Skinned->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Skinned->SetGenerateOverlapEvents(false);
	Skinned->SetCanEverAffectNavigation(false);
	Skinned->RegisterComponent();
	if (!Skinned->Dress(MeshName, Stance, Height))
	{
		Skinned->DestroyComponent();
		return false;
	}
	Figure = Skinned;
	Figure->OnFootDown.AddWeakLambda(this, [this](bool bRight, const FVector& At)
	{
		UGloamFx* Fx = UGloamFx::Get(this);
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		if (Fx && !bFallen) { Fx->Footstep(At, Mode ? Mode->SurfaceAt(At) : EGloamSurface::Stone, IsBoss() ? 1.f : 0.3f); }
	});
	if (Puppet) { Puppet->SetComponentTickEnabled(false); }
	return true;
}

void AGloamFoe::Act(EGloamAct What, float Seconds, float Strike)
{
	if (Figure) { Figure->Act(What, FMath::Max(Seconds, 0.05f), FMath::Clamp(Strike, 0.f, 1.f)); }
}

void AGloamFoe::Perform(EGloamAct What, const FGloamFoeMove& Move, float After)
{
	if (Puppet) { Puppet->Play(EGloamPose::Windup, Move.Windup); }
	const float Whole = FMath::Max(Move.Windup + After, 0.1f);
	Act(What, Whole, Move.Windup / Whole);
}

void AGloamFoe::StopActing()
{
	if (Figure) { Figure->StopAct(0.2f); }
	if (Puppet) { Puppet->Play(EGloamPose::None, 0.1f); }
}

void AGloamFoe::Say(EGloamVoice What)
{
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Voice(Spawn.Kind, What, GetActorLocation()); }
}

void AGloamFoe::ShowGlow(const FLinearColor& Colour, float Amount)
{
	if (Figure) { Figure->SetGlow(Colour, Amount); }
	else if (Puppet) { Puppet->SetGlow(Colour, Amount); }
}

void AGloamFoe::ShowGlass(bool bOn)
{
	if (bGlass == bOn) { return; }
	bGlass = bOn;
	if (!Figure)
	{
		if (Puppet) { Puppet->SetGlass(bOn); }
		return;
	}
	TArray<USceneComponent*> Held;
	Figure->GetChildrenComponents(true, Held);
	for (USceneComponent* Thing : Held)
	{
		if (UStaticMeshComponent* Piece = Cast<UStaticMeshComponent>(Thing)) { Piece->SetVisibility(!bOn); }
	}
	Figure->SetCastShadow(!bOn);
	if (!bOn)
	{
		for (int32 Slot = 0; Slot < FigureClothes.Num(); ++Slot) { Figure->SetMaterial(Slot, FigureClothes[Slot]); }
		FigureClothes.Reset();
		return;
	}
	UGloamAssets* Assets = UGloamAssets::Get(this);
	UMaterialInterface* Veil = Assets ? Assets->Material(EGloamMat::Veil) : nullptr;
	UMaterialInstanceDynamic* Skin = Veil ? UMaterialInstanceDynamic::Create(Veil, this) : nullptr;
	if (!Skin) { return; }
	UGloamAssets::Paint(Skin, FLinearColor(0.35f, 0.5f, 0.62f, 0.09f), 0.12f);
	FigureClothes.Reset();
	for (int32 Slot = 0; Slot < Figure->GetNumMaterials(); ++Slot)
	{
		FigureClothes.Add(Figure->GetMaterial(Slot));
		Figure->SetMaterial(Slot, Skin);
	}
}

// Under the floor it passes below everybody, and nothing can touch it.
void AGloamFoe::Bury(bool bOn)
{
	if (bBuried == bOn) { return; }
	bBuried = bOn;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, bOn ? ECR_Ignore : ECR_Block);
	if (Puppet) { Puppet->SetShown(!bOn); }
}

int32 AGloamFoe::CountGraves(const UObject* WorldContext, const FVector& Near, float Radius)
{
	GloamFoeLocal::SweepGraves(WorldContext ? WorldContext->GetWorld() : nullptr);
	int32 Count = 0;
	for (const GloamFoeLocal::FGrave& Grave : GloamFoeLocal::Graves)
	{
		if (FVector::DistSquared2D(Grave.At, Near) < FMath::Square(Radius)) { ++Count; }
	}
	return Count;
}

bool AGloamFoe::TakeGrave(const UObject* WorldContext, const FVector& Near, float Radius, EGloamFoeKind& OutKind, FVector& OutAt)
{
	GloamFoeLocal::SweepGraves(WorldContext ? WorldContext->GetWorld() : nullptr);
	for (int32 i = GloamFoeLocal::Graves.Num() - 1; i >= 0; --i)
	{
		const GloamFoeLocal::FGrave& Grave = GloamFoeLocal::Graves[i];
		if (FVector::DistSquared2D(Grave.At, Near) >= FMath::Square(Radius)) { continue; }
		OutKind = Grave.Kind;
		OutAt = Grave.At;
		GloamFoeLocal::Graves.RemoveAt(i);
		return true;
	}
	return false;
}

int32 AGloamFoe::PackPlace(int32& OutCount, float Radius) const
{
	OutCount = 1;
	int32 Place = 0;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return 0; }
	bool bPassed = false;
	const FVector Here = GetActorLocation();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Other = Entry.Get();
		if (Other == this)
		{
			bPassed = true;
			continue;
		}
		if (!Other || !Other->IsUp() || !Other->bAwake || Other->GetKind() != GetKind()) { continue; }
		if (FVector::DistSquared2D(Here, Other->GetActorLocation()) > FMath::Square(Radius)) { continue; }
		++OutCount;
		if (!bPassed) { ++Place; }
	}
	return Place;
}

// ---------------------------------------------------------------- Tools

AGloamBrain* AGloamFoe::GetBrain() const { return Cast<AGloamBrain>(GetController()); }

AGloamWizard* AGloamFoe::GetHeroUp() const
{
	AGloamWizard* Hero = AGloamWizard::Find(this);
	return Hero && Hero->IsUp() && Hero->CanBeDamaged() ? Hero : nullptr;        // behind the cover he stands there already, and nobody sees him
}

AActor* AGloamFoe::TargetActor() const
{
	if (GloamDuty::IsOwn(Duty))
	{
		AGloamFoe* Meant = Opponent.Get();
		return Meant && Meant->IsUp() ? Meant : nullptr;
	}
	if (LureLeft > 0.f)
	{
		if (AActor* Lure = LureActor.Get()) { return Lure; }
	}
	if (PreyLeft > 0.f && Prey.IsValid() && Prey->IsUp()) { return Prey.Get(); }
	if (bLiving) { return UGloamWild::TargetOf(*this); }
	return GetHeroUp();
}

AGloamCreature* AGloamFoe::Quarry() const
{
	AGloamCreature* Target = Cast<AGloamCreature>(TargetActor());
	if (Target && Target->IsUp() && GloamSides::AreEnemies(*this, *Target) && !(KeepsToItself() && GloamSides::IsHeroSide(Target))) { return Target; }
	return KeepsToItself() ? nullptr : GetHeroUp();
}

FVector AGloamFoe::Feet() const { return FeetOf(this); }

FVector AGloamFoe::FeetOf(const AActor* Actor) const
{
	const FVector At = Actor ? Actor->GetActorLocation() : GetActorLocation();
	return FVector(At.X, At.Y, 0.f);
}

FVector AGloamFoe::FacingTo(const FVector& Point) const
{
	const FVector Direction = (Point - GetActorLocation()).GetSafeNormal2D();
	return Direction.IsZero() ? GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector) : Direction;
}

FVector AGloamFoe::StopAtWall(const FVector& From, const FVector& Direction, float Length) const
{
	const FVector A(From.X, From.Y, GloamFoeLocal::ShotHeight);
	const FVector B = A + FVector(Direction.X, Direction.Y, 0.f) * Length;
	FVector End = B;
	FHitResult Block;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamStopAtWall), false);
	const UWorld* World = GetWorld();
	if (World && World->LineTraceSingleByObjectType(Block, A, B, FCollisionObjectQueryParams(ECC_WorldStatic), Params)
		&& !Block.bStartPenetrating)
	{
		End = Block.Location;
	}
	End.Z = 0.f;
	return End;
}

bool AGloamFoe::SeesPoint(const FVector& Point) const { return GloamSky::InSight(GetActorLocation(), Point, IsBoss()) && SightClear(GetWorld(), GetActorLocation(), Point); }

float AGloamFoe::GapTo(const AGloamCreature* Other) const
{
	if (!Other) { return UE_BIG_NUMBER; }
	return static_cast<float>(FVector::Dist2D(GetActorLocation(), Other->GetActorLocation()))
		- GetSimpleCollisionRadius() - Other->GetSimpleCollisionRadius();
}

bool AGloamFoe::Glide(AGloamCreature* Who, const FVector& Delta, bool bSlide) const
{
	UCharacterMovementComponent* Walk = Who ? Who->GetCharacterMovement() : nullptr;
	if (!Walk || !Walk->UpdatedComponent) { return false; }
	FHitResult Block;
	Walk->SafeMoveUpdatedComponent(Delta, Walk->UpdatedComponent->GetComponentQuat(), true, Block);
	if (!Block.IsValidBlockingHit()) { return true; }
	if (bSlide) { static_cast<UMovementComponent*>(Walk)->SlideAlongSurface(Delta, 1.f - Block.Time, Block.Normal, Block, false); }
	return false;
}

FGloamHit AGloamFoe::MakeHit(float Share, EGloamElement Element, float Push) const
{
	FGloamHit Hit;
	Hit.Amount = BaseHit * Share * DealtScale();
	Hit.Element = Element;
	Hit.PushSpeed = Push;
	Hit.Origin = Feet();
	return Hit;
}

void AGloamFoe::NoteDealt(float Amount)
{
	if (TraitPart && Amount > 0.f) { TraitPart->Dealt(Amount); }
}

float AGloamFoe::StrikeOne(AGloamCreature* Who, const FGloamHit& Hit)
{
	if (!Who || !Who->IsUp()) { return 0.f; }
	const float Before = Who->GetHealth();
	Who->TakeHit(Hit, this);
	const float Taken = FMath::Max(Before - Who->GetHealth(), 0.f);
	NoteDealt(Taken);
	return Taken;
}

float AGloamFoe::StrikeHero(const FGloamHit& Hit) { return StrikeOne(GetHeroUp(), Hit); }

float AGloamFoe::StrikeCircle(const FVector& At, float Radius, const FGloamHit& Hit, bool bNeedSight)
{
	const AGloamWizard* Hero = GetHeroUp();
	const float Before = Hero ? Hero->GetHealth() : 0.f;
	FGloamHit Placed = Hit;
	Placed.Origin = At;
	HitCircle(GetWorld(), At, FMath::Max(Radius - GloamFoeLocal::FairEdge, 10.f), Placed, EGloamTeam::Hero, this, bNeedSight);
	if (TraitPart) { TraitPart->Struck(At, At, Radius, false, Hit); }
	const float Taken = Hero ? FMath::Max(Before - Hero->GetHealth(), 0.f) : 0.f;
	NoteDealt(Taken);
	UGloamWetGround::FoeStruckFloor(*this, At, At, Radius, Hit);     // trial: volt runs on through water
	return Taken;
}

float AGloamFoe::StrikeLine(const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit)
{
	const AGloamWizard* Hero = GetHeroUp();
	const float Before = Hero ? Hero->GetHealth() : 0.f;
	FGloamHit Placed = Hit;
	if (Hero)
	{
		// Push sideways off the line, not along it.
		Placed.Origin = FMath::ClosestPointOnSegment(FeetOf(Hero), From, To);
	}
	HitLine(GetWorld(), From, To, FMath::Max(HalfWidth - GloamFoeLocal::FairEdge * 0.5f, 6.f), Placed, EGloamTeam::Hero, this);
	if (TraitPart) { TraitPart->Struck(From, To, HalfWidth, true, Hit); }
	const float Taken = Hero ? FMath::Max(Before - Hero->GetHealth(), 0.f) : 0.f;
	NoteDealt(Taken);
	UGloamWetGround::FoeStruckFloor(*this, From, To, HalfWidth, Hit);     // trial: volt runs on through water
	return Taken;
}

void AGloamFoe::WarnCircle(const FVector& At, float Radius, float Seconds)
{
	if (KeepsToItself()) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Warnings.Add(GloamGuard::OwnMark(*this, Fx->WarnCircle(At, Radius, Seconds))); }
}

void AGloamFoe::WarnLine(const FVector& From, const FVector& To, float Width, float Seconds)
{
	if (KeepsToItself()) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Warnings.Add(GloamGuard::OwnMark(*this, Fx->WarnLine(From, To, Width, Seconds))); }
}

void AGloamFoe::CancelWarnings()
{
	if (Warnings.Num() == 0) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (const int32 Handle : Warnings) { Fx->CancelWarning(Handle); }
	}
	Warnings.Reset();
}

void AGloamFoe::Stagger(float Seconds, bool bForce)
{
	if (bFallen || (IsBoss() && !bForce)) { return; }
	if (AGloamBrain* Brain = GetBrain()) { Brain->Stun(Seconds); }
	if (Puppet) { Puppet->Play(EGloamPose::Stagger, Seconds); }
	Act(EGloamAct::Stagger, Seconds, 0.2f);
}

bool AGloamFoe::TakeToken()
{
	if (bHasToken) { return true; }
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	bHasToken = !Mode || KeepsToItself() || Mode->TakeAttackToken(this);        // no turn taken away from those who are after the hero
	return bHasToken;
}

void AGloamFoe::DropToken()
{
	if (!bHasToken) { return; }
	bHasToken = false;
	if (AGloamGameMode* Mode = AGloamGameMode::Get(this)) { Mode->ReturnAttackToken(this); }
}

void AGloamFoe::Hasten(float Share, float Seconds)
{
	HasteShare = FMath::Max(HasteLeft > 0.f ? HasteShare : 0.f, Share);
	HasteLeft = FMath::Max(HasteLeft, Seconds);
}

int32 AGloamFoe::CheerNearby(float Radius, float HealShare, float Haste, float Seconds)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return 0; }
	int32 Count = 0;
	const FVector Here = GetActorLocation();
	UGloamFx* Fx = UGloamFx::Get(this);
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Other = Entry.Get();
		if (!Other || Other == this || !Other->IsUp() || Other->IsBoss() || GloamSides::AreEnemies(*this, *Other)) { continue; }
		if (FVector::DistSquared2D(Here, Other->GetActorLocation()) > FMath::Square(Radius)) { continue; }
		++Count;
		if (HealShare > 0.f) { Other->Heal(Other->GetMaxHealth() * HealShare); }
		if (Seconds > 0.f) { Other->Hasten(Haste, Seconds); }
		if (Fx && Seconds > 0.f) { Fx->Sparks(Other->GetActorLocation(), FVector::UpVector, 3, EGloamElement::Force); }
	}
	return Count;
}

float AGloamFoe::TravelPace() const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	return SpeedFactor() * (HasteLeft > 0.f ? 1.f + HasteShare : 1.f) * (TraitPart ? TraitPart->Pace() : 1.f) * (Mode ? Mode->FoeSpeedShare() : 1.f);
}

float AGloamFoe::AttackPace() const { return (TraitPart ? TraitPart->Pace() : 1.f) * GloamState::BlowPace(*this); }

// The brain divides the times of a move by AttackPace; this puts back what would be missing.
float AGloamFoe::Unhurried(float Seconds, float Least) const { return FMath::Max(Seconds, Least * AttackPace()); }

float AGloamFoe::EventHealthShare() const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	return Mode ? Mode->FoeHealthShare() : 1.f;
}

namespace GloamFoeLocal
{
	// A clipped formation can put several requests at the same point. The navigation
	// grid knows the walls, but not the live bodies already standing there. Check the
	// same collision channel a walker will use before Unreal adjusts the spawn.
	bool FindFooting(AGloamGameMode& Mode, const FVector& From, FGloamFoeSpawn& Order, int32 Rings)
	{
		UWorld* World = Mode.GetWorld();
		if (!World) { return false; }
		const FGloamFoeInfo& Row = GloamRules::Foe(Order.Kind);
		const float Scale = !Row.bBoss && !Order.Traits.IsEmpty() ? EliteSize : 1.f;
		const float Radius = FMath::Max(46.f, Row.CapsuleRadius * Scale + 8.f);
		const float Tall = FMath::Max(Radius, Row.CapsuleHalfHeight * Scale);
		const FCollisionShape Shape = FCollisionShape::MakeCapsule(Radius, Tall);
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamFoeFooting), false);
		const FVector Aim = Mode.ClampToFloor(From, FVector(Order.Location.X, Order.Location.Y, 0.));
		for (int32 Ring = 0; Ring <= Rings; ++Ring)
		{
			const int32 Places = FMath::Max(1, Ring * 7);
			for (int32 I = 0; I < Places; ++I)
			{
				const FVector Offset = GloamFoeTools::Way(I * 360.f / Places + Ring * 17.f) * (Ring * Radius * 2.1f);
				const FVector At = Ring == 0 ? Aim : Mode.ClampToFloor(From, Aim + Offset);
				if (FVector::DistSquared2D(At, From) < FMath::Square(Radius + 60.f) || !Mode.IsWalkable(At)) { continue; }
				if (World->OverlapBlockingTestByChannel(At + FVector(0., 0., Tall + 2.), FQuat::Identity, ECC_Pawn, Shape, Params)) { continue; }
				FHitResult Floor;
				if (!World->LineTraceSingleByChannel(Floor, At + FVector(0., 0., 18.), At - FVector(0., 0., 18.), ECC_Pawn, Params)
					|| Floor.bStartPenetrating || Floor.ImpactNormal.Z < 0.75f || FMath::Abs(Floor.ImpactPoint.Z) > 6.) { continue; }
				Order.Location = At;
				return true;
			}
		}
		return false;
	}
}

AGloamFoe* AGloamFoe::Summon(EGloamFoeKind Kind, const FVector& At, float HealthShare)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return nullptr; }
	FGloamFoeSpawn Extra;
	Extra.Kind = Kind;
	Extra.Floor = Spawn.Floor;
	Extra.Location = At;
	if (!GloamFoeLocal::FindFooting(*Mode, Feet(), Extra, 2)) { return nullptr; }
	Extra.HealthScale = HealthShare;            // SpawnFoe adds the share of tide, omens and event itself
	Extra.bAwake = true;
	Extra.bNoRewards = true;
	return Mode->SpawnFoe(Extra);
}

// ---------------------------------------------------------------- Commands

#if !UE_BUILD_SHIPPING
namespace GloamFoeLocal
{
	template <typename TEnum>
	bool ReadEnum(const FString& Text, TEnum& Out)
	{
		const UEnum* Names = StaticEnum<TEnum>();
		for (int32 i = 0; i < GloamCount<TEnum>(); ++i)
		{
			if (Names->GetNameStringByValue(i).StartsWith(Text, ESearchCase::IgnoreCase))
			{
				Out = static_cast<TEnum>(i);
				return true;
			}
		}
		return false;
	}

	void SpawnCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		FGloamFoeSpawn Order;
		if (!Mode || !Hero || Args.Num() == 0 || Args[0].IsEmpty() || !ReadEnum(Args[0], Order.Kind))
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Foe <kind> [traits...]: needs a running floor and a foe name such as Siltling or OldMeridian"));
			return;
		}
		for (int32 i = 1; i < Args.Num(); ++i)
		{
			TArray<FString> Words;
			Args[i].ParseIntoArray(Words, TEXT(","));
			for (const FString& Word : Words)
			{
				EGloamTrait Trait = EGloamTrait::Kindled;
				if (ReadEnum(Word, Trait)) { Order.Traits.AddUnique(Trait); }
				else { UE_LOG(LogGloam, Display, TEXT("Unknown trait: %s"), *Word); }
			}
		}
		const FVector From(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.f);
		Order.Floor = FMath::Max(Mode->GetFloorInfo().Floor, 1);
		Order.Location = Mode->ClampToFloor(From, From + Hero->GetAim() * 480.f);         // well inside the picture
		Order.bAwake = true;
		if (!Mode->SpawnFoe(Order)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Foe: the game mode did not spawn it")); }
	}

	void KillAllCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		const TArray<TWeakObjectPtr<AGloamFoe>> Everyone = Mode->GetFoes();     // a copy: falling foes may add more
		int32 Count = 0;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Everyone)
		{
			AGloamFoe* Target = Entry.Get();
			if (!Target || !Target->IsUp()) { continue; }
			if (Target->IsBuried()) { Target->Unearth(); }
			FGloamHit Hit;
			Hit.Amount = Target->GetMaxHealth() * 100.f;    // enough through plates and a closed bloom
			Hit.bStatus = false;
			Target->TakeHit(Hit, AGloamWizard::Find(World));
			++Count;
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.KillAll: %d foes"), Count);
	}

	// One of each common kind in a half circle, at peace, to look at.
	void ParadeCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Mode || !Hero) { return; }
		if (IConsoleVariable* Peace = IConsoleManager::Get().FindConsoleVariable(TEXT("Gloam.Peace"))) { Peace->Set(1, ECVF_SetByConsole); }
		const FVector From(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.f);
		TArray<EGloamFoeKind> Kinds;
		for (int32 i = 0; i < GloamCount<EGloamFoeKind>(); ++i)
		{
			const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(i);
			if (!GloamRules::Foe(Kind).bBoss) { Kinds.Add(Kind); }
		}
		for (int32 i = 0; i < Kinds.Num(); ++i)
		{
			FGloamFoeSpawn Order;
			Order.Kind = Kinds[i];
			Order.Floor = FMath::Max(Mode->GetFloorInfo().Floor, 1);
			const FVector Way = Hero->GetAim().RotateAngleAxis((i % 8 - 3.5f) * 26.f, FVector::UpVector);
			Order.Location = Mode->ClampToFloor(From, From + Way * (480.f + 280.f * (i / 8)));
			Order.bAwake = true;
			Order.bNoRewards = true;
			Mode->SpawnFoe(Order);
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Parade: %d kinds. Gloam.Peace 0 lets them fight."), Kinds.Num());
	}

	// Plays one pose on every foe that is awake.
	void PoseCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		static const TCHAR* const Names[] = { TEXT("None"), TEXT("Windup"), TEXT("Strike"), TEXT("Cast"), TEXT("Dodge"), TEXT("Stagger"), TEXT("Fall") };
		static const EGloamAct Acts[] = { EGloamAct::None, EGloamAct::Slam, EGloamAct::SwingA, EGloamAct::CastOne, EGloamAct::Dash, EGloamAct::Stagger, EGloamAct::Fall };
		int32 Which = 5;
		for (int32 i = 0; i < UE_ARRAY_COUNT(Names); ++i)
		{
			if (Args.Num() > 0 && FCString::Stricmp(*Args[0], Names[i]) == 0) { Which = i; }
		}
		const float Seconds = Args.Num() > 1 ? FMath::Clamp(FCString::Atof(*Args[1]), 0.1f, 10.f) : 1.f;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			if (!Entry.IsValid() || !Entry->IsUp() || !Entry->IsAwake()) { continue; }
			if (Entry->GetPuppet()) { Entry->GetPuppet()->Play(static_cast<EGloamPose>(Which), Seconds); }
			if (UGloamBody* Skinned = Entry->FindComponentByClass<UGloamBody>()) { Skinned->Act(Acts[Which], Seconds); }
		}
	}

	void AwakeCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		int32 Up = 0;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes()) { Up += Entry.IsValid() && Entry->IsUp() ? 1 : 0; }
		UE_LOG(LogGloam, Display, TEXT("Gloam.Awake: %d of %d standing foes are awake, at most %d"), AGloamFoe::CountAwake(World), Up, AGloamFoe::MostAwake);
	}

	void SwarmCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		EGloamFoeKind Kind = EGloamFoeKind::CinderMoth;
		if (!Mode || !Hero || (Args.Num() > 0 && !ReadEnum(Args[0], Kind))) { return; }
		const int32 Count = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 60) : 6;
		const FVector From(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.f);
		const float Step = GloamRules::Foe(Kind).CapsuleRadius + 24.f;
		// Optional polar placement for the live pack trial. Keep ordinary swarms on their original spiral.
		const bool bPlaced = Args.Num() > 3;
		const float Reach = bPlaced ? FMath::Clamp(FCString::Atof(*Args[3]), 115.f, 1250.f) : 700.f;
		const float Degrees = Args.Num() > 4 ? FCString::Atof(*Args[4]) : 0.f;
		int32 Spawned = 0;
		for (int32 i = 0; i < Count; ++i)
		{
			FGloamFoeSpawn Order;
			Order.Kind = Kind;
			Order.Floor = Args.Num() > 2 ? FMath::Clamp(FCString::Atoi(*Args[2]), 1, 999) : FMath::Max(Mode->GetFloorInfo().Floor, 1);
			const FVector Way = Hero->GetAim().RotateAngleAxis(i * 137.5f, FVector::UpVector);
			Order.Location = From + Hero->GetAim().RotateAngleAxis(Degrees, FVector::UpVector) * Reach;
			if (!bPlaced || Count > 1) { Order.Location += Way * (Step * FMath::Sqrt(i + 0.5f)); }
			Order.bAwake = true;
			// Only a scripted Development tour can request a representative
			// rewarding target. Ordinary test swarms remain ineligible.
			FString TourFile;
			Order.bNoRewards = !(Args.Num() > 5 && Args[5] == TEXT("discovery") &&
				FParse::Value(FCommandLine::Get(),TEXT("GloamTour="),TourFile) && !TourFile.IsEmpty());
			if (FindFooting(*Mode, From, Order, 9) && Mode->SpawnFoe(Order)) { ++Spawned; }
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Swarm: %d/%d placed on clear ground"), Spawned, Count);
	}

	void MirrorCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		EGloamHeroClass Class = EGloamHeroClass::Count;
		if (!Mode || !Hero || (Args.Num() > 0 && !ReadEnum(Args[0], Class))) { return; }
		const FVector From(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.f);
		if (!AGloamMirrorHero::Conjure(World, Mode->ClampToFloor(From, From + Hero->GetAim() * 600.f), 1.f, true, Class))
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Mirror: the game mode did not spawn it"));
		}
	}

	void ChampionsCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		EGloamFoeKind Kind = EGloamFoeKind::BrassUsher;
		if (!Mode || !Hero || (Args.Num() > 0 && !ReadEnum(Args[0], Kind))) { return; }
		// Two on a chain and one that throws shots back: every new trait but one is on the floor.
		const EGloamTrait Worn[] = { EGloamTrait::Chained, EGloamTrait::Chained, EGloamTrait::Mirrored };
		const FVector From(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.f);
		const FVector Side(-Hero->GetAim().Y, Hero->GetAim().X, 0.0);
		for (int32 i = 0; i < 3; ++i)
		{
			FGloamFoeSpawn Order;
			Order.Kind = Kind;
			Order.Floor = FMath::Max(Mode->GetFloorInfo().Floor, 1);
			Order.Location = Mode->ClampToFloor(From, From + Hero->GetAim() * 700.f + Side * ((i - 1) * 190.0));
			Order.Traits.Add(Worn[i]);
			Order.bAwake = true;
			Mode->SpawnFoe(Order);
		}
	}

	void StageCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		const int32 Wanted = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1;
		const TArray<TWeakObjectPtr<AGloamFoe>> Everyone = Mode->GetFoes();     // a copy: a new stage may call others in
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Everyone)
		{
			AGloamBoss* Boss = Cast<AGloamBoss>(Entry.Get());
			if (Boss && Boss->IsUp() && Boss->IsAwake()) { Boss->ForceStage(Wanted); }
		}
	}

	void EntranceCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		int32 Count = 0;
		if (Mode)
		{
			const TArray<TWeakObjectPtr<AGloamFoe>> Everyone = Mode->GetFoes();
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Everyone)
			{
				AGloamBoss* Boss = Cast<AGloamBoss>(Entry.Get());
				if (!Boss || !Boss->IsUp()) { continue; }
				Boss->ReplayEntrance();
				++Count;
			}
		}
		if (Count == 0) { UE_LOG(LogGloam, Display, TEXT("Gloam.Entrance: no boss stands on this floor")); }
	}

	// Count actual placements, including mirrored pairs. The new creatures have
	// between three and seven named moving parts, in addition to reused limbs.
	int32 ExpectedPieces(EGloamFoeKind Kind)
	{
		constexpr uint8 SeaPieces[] =
		{
			6, 5, 7, 5, 7, 7, 7, 7, // BaleenMonarch to MotherTallow
			5, 5, 3, 5, 5, 7, 6, 7, // HookMarshal to ScrewPine
			4, 7, 5, 5, 7, 6, 3, 7, // RubyBehemoth to FossilQueen
			5, 5, 4, 6, 7, 7, 7, 6, // FossilRam to SawtoothKing
			5, 5, 5, 7, 4, 7, 7, 5, // CageMother to WardenOfGlass
			7, 6, 7, 6, 6, 5, 6, 7, // Sailmaker to SunBelow
			5, 5, 4, 4, 5, 4, 7, 5, // BonePilot to WaxDrifter
			5, 5, 3, 4, 7, 5, 6, 4, // ChainHauler to SpindleCrab
			4, 5, 5, 4, 5, 5, 3, 7, // GarnetBorer to ResinWasp
			4, 5, 4, 4, 6, 3, 5, 6, // ChalkCrawler to RazorFin
			4, 4, 3, 5, 4, 7, 4, 4, // OysterKnight to PrismJailer
			7, 6, 5, 4, 5, 3, 4, 7, // CordWasp to AnchorSeraph
		};
		constexpr int32 Start = GloamIndex(EGloamFoeKind::BaleenMonarch);
		static_assert(UE_ARRAY_COUNT(SeaPieces) == GloamIndex(EGloamFoeKind::AnchorSeraph) - Start + 1);
		const int32 Index = GloamIndex(Kind) - Start;
		if (Index >= 0 && Index < static_cast<int32>(UE_ARRAY_COUNT(SeaPieces))) { return SeaPieces[Index]; }
		constexpr uint8 KeepersAndFriends[] =
		{
			5, 5, 7, 5, 5, 7, 7, 7, 4, 6, 4, 7,
			5, 5, 4, 6, 2, 3, 3, 2, 2, 3, 3, 3,
			6, 5, 5, 5, 5, 7, 5, 5, 5, 5, 6, 5,
			5, 5, 6, 5, 6, 5, 6, 4, 5, 5, 6, 5,
			4, 3, 4, 3, 4, 4, 2, 3, 3, 3, 4, 4,
		};
		constexpr int32 First = GloamIndex(EGloamFoeKind::KilnCaptain);
		static_assert(UE_ARRAY_COUNT(KeepersAndFriends) == Start - First);
		const int32 Earlier = GloamIndex(Kind) - First;
		return Earlier >= 0 && Earlier < Start - First ? KeepersAndFriends[Earlier] : 1;
	}

	int32 CountParts(const AGloamFoe& Foe)
	{
		int32 Pieces = 0;
		const bool bOriginal = Foe.GetKind() < EGloamFoeKind::KilnCaptain;
		if (bOriginal)
		{
			// Several of the first region's foes fight on a skeletal body.
			TInlineComponentArray<UGloamBody*> Bodies(&Foe);
			for (const UGloamBody* Body : Bodies)
			{
				if (Body && Body->GetSkeletalMeshAsset() && Body->IsVisible()) { ++Pieces; }
			}
		}
		TInlineComponentArray<UStaticMeshComponent*> Shapes(&Foe);
		for (const UStaticMeshComponent* Shape : Shapes)
		{
			if (!Shape || !Shape->GetStaticMesh()) { continue; }
			const FString Name = Shape->GetStaticMesh()->GetName();
			if (Name.StartsWith(TEXT("SM_GK_")) || (bOriginal && (Foe.IsBuried() || Shape->IsVisible()) && Name.StartsWith(TEXT("SM_")) && !Name.StartsWith(TEXT("SM_Fx"))))
			{
				++Pieces;
			}
		}
		return Pieces;
	}

	void FoeCheck(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		EGloamFoeKind Kind = EGloamFoeKind::Count;
		if (!Mode || Args.IsEmpty() || !ReadEnum(Args[0], Kind) || GloamRules::Foe(Kind).bBoss)
		{
			UE_LOG(LogGloam, Error, TEXT("Gloam.FoeCheck <kind> requires an ordinary foe"));
			return;
		}
		int32 Alive = 0, Ready = 0;
		for (const auto& One : Mode->GetFoes())
		{
			if (!One.IsValid() || !One->IsUp() || One->GetKind() != Kind) { continue; }
			++Alive;
			if (One->IsAwake() && One->GetActorLocation().Z > 0. && CountParts(*One.Get()) >= ExpectedPieces(Kind)) { ++Ready; }
		}
		if (Ready > 0)
		{
			UE_LOG(LogGloam, Display, TEXT("FOE CHECK OK %s, %d/%d active with required meshes"), *Args[0], Ready, Alive);
		}
		else
		{
			UE_LOG(LogGloam, Error, TEXT("FOE CHECK FAIL %s, %d/%d active, need %d pieces"), *Args[0], Ready, Alive, ExpectedPieces(Kind));
		}
	}

	// Visual regression tours should see the actual actor, not just a successful load.
	void BossCheck(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		EGloamFoeKind Wanted = EGloamFoeKind::Count;
		if (!Mode || Args.Num() < 2 || !ReadEnum(Args[0], Wanted) || !GloamRules::Foe(Wanted).bBoss)
		{
			UE_LOG(LogGloam, Error, TEXT("Gloam.BossCheck <kind> <enter|1|2|down> requires a boss floor"));
			return;
		}
		AGloamBoss* Found = nullptr;
		int32 Alive = 0;
		for (const TWeakObjectPtr<AGloamFoe>& One : Mode->GetFoes())
		{
			if (AGloamBoss* Boss = Cast<AGloamBoss>(One.Get()); Boss && Boss->IsUp())
			{
				++Alive;
				if (Boss->GetKind() == Wanted) { Found = Boss; }
			}
		}
		const bool bDown = Args[1] == TEXT("down");
		const bool bEnter = Args[1] == TEXT("enter");
		const int32 Pieces = Found ? CountParts(*Found) : 0;
		const bool bCorrect = Found && Alive == 1 && Found->IsAwake() && Found->GetActorLocation().Z > 0.
			&& Pieces >= ExpectedPieces(Wanted)
			&& (bEnter ? Found->IsEntering() : !Found->IsEntering() && Found->GetStage() == FCString::Atoi(*Args[1]));
		if (Mode->GetFloorInfo().bBossFloor && (bDown ? Alive == 0 : bCorrect))
		{
			UE_LOG(LogGloam, Display, TEXT("BOSS CHECK OK %s %s, %d gatekeeper pieces"), *Args[0], *Args[1], Pieces);
		}
		else
		{
			UE_LOG(LogGloam, Error, TEXT("BOSS CHECK FAIL %s %s, %d alive, %d pieces, stage %d, entrance %d"), *Args[0], *Args[1],
				Alive, Pieces, Found ? Found->GetStage() : -1, Found && Found->IsEntering() ? 1 : 0);
		}
	}

	void FaceBoss(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Mode || !Hero) { return; }
		for (const TWeakObjectPtr<AGloamFoe>& One : Mode->GetFoes())
		{
			if (!One.IsValid() || !One->IsBoss() || !One->IsUp()) { continue; }
			const FVector Origin = One->GetActorLocation();
			const FVector Toward = (Hero->GetActorLocation() - Origin).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
			for (int32 I = 0; I < 12; ++I)
			{
				const FVector Way = Toward.RotateAngleAxis(30.f * I, FVector::UpVector);
				FVector Spot = Mode->ClampToFloor(Origin, Origin + Way * 648.);
				if (FVector::Dist2D(Spot, Origin) < 482. || !Mode->IsWalkable(Spot)) { continue; }
				Spot.Z = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3.f;
				if (Hero->TeleportTo(Spot, (-Way).Rotation())) { Hero->GetCharacterMovement()->StopMovementImmediately(); return; }
			}
		}
		UE_LOG(LogGloam, Warning, TEXT("Gloam.FaceBoss could not find a safe place in reach"));
	}

	FAutoConsoleCommandWithWorldAndArgs PackCheckConsole(TEXT("Gloam.FoeCheck"),
		TEXT("Verify a live ordinary foe and its moving parts. Gloam.FoeCheck <kind>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FoeCheck));
	FAutoConsoleCommandWithWorldAndArgs CheckConsole(TEXT("Gloam.BossCheck"),
		TEXT("Verify a live boss, entrance, stage or defeat. Gloam.BossCheck <kind> <enter|1|2|down>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BossCheck));
	FAutoConsoleCommandWithWorldAndArgs FaceConsole(TEXT("Gloam.FaceBoss"),
		TEXT("Step into reach of a boss for a combat tour"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FaceBoss));
	FAutoConsoleCommandWithWorldAndArgs EntranceConsole(TEXT("Gloam.Entrance"),
		TEXT("Plays the entrance of the living boss again, or wakes it for its first"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&EntranceCommand));
	FAutoConsoleCommandWithWorldAndArgs ParadeConsole(TEXT("Gloam.Parade"),
		TEXT("Spawns one of every common foe around the hero, at peace (Gloam.Peace 0 ends that)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ParadeCommand));
	FAutoConsoleCommandWithWorldAndArgs PoseConsole(TEXT("Gloam.Pose"),
		TEXT("Plays a pose on every awake foe: Gloam.Pose <Windup|Strike|Cast|Dodge|Stagger|Fall|None> [seconds]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PoseCommand));
	FAutoConsoleCommandWithWorldAndArgs AwakeConsole(TEXT("Gloam.Awake"), TEXT("Prints how many foes are awake"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&AwakeCommand));
	FAutoConsoleCommandWithWorldAndArgs SwarmConsole(TEXT("Gloam.Swarm"), TEXT("Spawns a group ahead of the hero: Gloam.Swarm [kind] [count] [floor] [range cm] [yaw degrees]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SwarmCommand));
	FAutoConsoleCommandWithWorldAndArgs MirrorConsole(TEXT("Gloam.Mirror"),
		TEXT("Spawns the hero's reflection ahead of the hero: Gloam.Mirror [Wizard|Bellwarden|Harrier|Wickblade|Clockwright]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&MirrorCommand));
	FAutoConsoleCommandWithWorldAndArgs ChampionsConsole(TEXT("Gloam.Champions"),
		TEXT("Spawns three elites that fight together, two of them chained: Gloam.Champions [kind]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ChampionsCommand));
	FAutoConsoleCommandWithWorldAndArgs StageConsole(TEXT("Gloam.BossStage"),
		TEXT("Takes awake bosses down to a change of their fight: Gloam.BossStage <1|2>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&StageCommand));
	FAutoConsoleCommandWithWorldAndArgs SpawnConsole(TEXT("Gloam.Foe"),
		TEXT("Spawns a foe ahead of the hero: Gloam.Foe <kind> [trait trait ...], e.g. Gloam.Foe KelpHound Shrouded"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpawnCommand));
	FAutoConsoleCommandWithWorldAndArgs KillAllConsole(TEXT("Gloam.KillAll"),
		TEXT("Fells every foe on the floor. Twinned elites still split; run it again."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&KillAllCommand));
}
#endif
