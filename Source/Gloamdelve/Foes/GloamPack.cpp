#include "Foes/GloamPack.h"
#include "Rules/GloamAtlas.h"

#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamBrain.h"
#include "Gloamdelve.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamFoeTools.h"
#include "GloamWizard.h"
#include "World/GloamSetPieces.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Rules/GloamChart.h"

namespace GloamPackLocal
{
	TAutoConsoleVariable<bool> PacksSwitch(TEXT("Gloam.Trial.Packs"), true,
		TEXT("Trial: 1: groups with a leader appear on floors from 3 on; takes effect on the next floor"));

	constexpr float LeaderHealth = 1.5f;
	constexpr float HealEvery = 4.5f;
	constexpr float HealShare = 0.07f;                  // of the health of whoever is hurt most
	constexpr float HealGathered = 0.12f;               // of everybody, when they have gathered
	constexpr float HealReach = 800.f;
	constexpr float FallBack = 650.f;
	constexpr float LoseSight = 1000.f;                 // runners further away than this come up first
	const FLinearColor Banner(1.f, 0.62f, 0.22f);
	constexpr int32 IdStep = 16;                        // the lower part of a pack's number is its group
	constexpr float EliteLeader = 0.35f;                // chance from floor 20 on
	constexpr int32 EliteLeaderFrom = 20;
	constexpr int32 BossCallsFrom = 20;
	constexpr float BossCallsAt = 0.6f;                 // of its health
	static_assert(static_cast<int32>(EGloamGroup::Count) <= IdStep, "a pack's number has no room for more groups");
	static_assert(GloamPackRules::FireWarning + 0.5f >= GloamFair::Needs(GloamFair::OutOfCircle(GloamPackRules::FireRadius)), "Word There, a barrel: 240 to walk, 0.98 of 1.5 s");

	constexpr FGloamBiomeMask HomeBit(EGloamBiome Biome) { return FGloamBiomeMask::Bit(Biome); }

	// The deep floors mix the groups, so the names say who they are and not where they live.
	TArray<FGloamGroupRow> MakeRows()
	{
		using K = EGloamFoeKind;
		using R = EGloamPackRole;
		constexpr FGloamBiomeMask Halls = HomeBit(EGloamBiome::DrownedHalls);
		constexpr FGloamBiomeMask Kelp = HomeBit(EGloamBiome::KelpGardens);
		constexpr FGloamBiomeMask Boiler = HomeBit(EGloamBiome::BoilerDeeps);
		constexpr FGloamBiomeMask Reef = HomeBit(EGloamBiome::GlassReef);
		constexpr FGloamBiomeMask Star = HomeBit(EGloamBiome::StarVault);
		constexpr FGloamBiomeMask Ink = HomeBit(EGloamBiome::InkArchive);
		constexpr FGloamBiomeMask Frost = HomeBit(EGloamBiome::FrostedPumps);
		constexpr FGloamBiomeMask Salt = HomeBit(EGloamBiome::Salt);
		constexpr FGloamBiomeMask Root = HomeBit(EGloamBiome::Rootwell);
		TArray<FGloamGroupRow> Out;
		Out.SetNum(static_cast<int32>(EGloamGroup::Count));
		auto Put = [&Out](EGloamGroup Which, int32 From, FGloamBiomeMask Homes, K Leader, const FText& Name) -> FGloamGroupRow&
		{
			FGloamGroupRow& Made = Out[static_cast<int32>(Which)];
			Made.Group = Which;
			Made.FromFloor = From;
			Made.Homes = Homes;
			Made.Leader = Leader;
			Made.LeaderName = Name;
			return Made;
		};
		{
			FGloamGroupRow& Row = Put(EGloamGroup::KelpHunt, 3, Halls | Kelp | Frost | Salt, K::KelpHound, NSLOCTEXT("GloamPack", "LeadHunt", "The Lead Hound"));
			Row.LeaderSize = 1.33f;
			Row.LeaderHealth = 2.f;
			Row.Members = { { K::KelpHound, R::Runner, 3, 5 } };
		}
		Put(EGloamGroup::SerjeantsWatch, GloamPackRules::FromFloor, FGloamBiomeMask::Full(), K::ShieldBailiff, NSLOCTEXT("GloamPack", "Leader", "The Lamp Serjeant"))
			.Members = { { K::WickPriest, R::Healer, 1, 1 }, { K::KelpHound, R::Runner, 2, 3 } };
		Put(EGloamGroup::BoarDrive, 8, Boiler | Halls | Frost, K::RustBoar, NSLOCTEXT("GloamPack", "LeadBoar", "The Drove Boar"))
			.Members = { { K::Swellcap, R::Free, 4, 6 }, { K::KelpHound, R::Runner, 1, 1 } };
		Put(EGloamGroup::SunkenChoir, 9, FGloamBiomeMask::Full(), K::TideCantor, NSLOCTEXT("GloamPack", "LeadChoir", "The First Voice"))
			.Members = { { K::DrownedDiver, R::Shield, 2, 2 }, { K::Siltling, R::Runner, 3, 5 } };
		Put(EGloamGroup::SalvageCrew, 10, Boiler | Halls | Frost | Ink | Salt, K::DrownedDiver, NSLOCTEXT("GloamPack", "LeadCrew", "The Foreman Below"))
			.Members = { { K::BombRunner, R::Runner, 2, 2 }, { K::BrassUsher, R::Shield, 1, 1 }, { K::WickAngler, R::Shooter, 1, 1 } };
		Put(EGloamGroup::WickVigil, 12, Boiler | Star | Ink | Root, K::WickPriest, NSLOCTEXT("GloamPack", "LeadVigil", "The Vigil Keeper"))
			.Members = { { K::BrassUsher, R::Shield, 2, 2 }, { K::CinderMoth, R::Runner, 2, 3 } };
		{
			FGloamGroupRow& Row = Put(EGloamGroup::ReefNursery, 13, Reef | Kelp, K::LanternCrab, NSLOCTEXT("GloamPack", "LeadNursery", "The Nursery Crab"));
			Row.bStays = true;
			Row.Members = { { K::GlassUrchin, R::Free, 2, 2 }, { K::MirrorEelet, R::Runner, 4, 5 }, { K::BellJelly, R::Free, 1, 1 } };
		}
		Put(EGloamGroup::SilentCourt, 17, Star | Reef | Ink | Kelp | Root, K::StarOwl, NSLOCTEXT("GloamPack", "LeadCourt", "The Silent Judge"))
			.Members = { { K::GlassHeron, R::Shooter, 2, 2 }, { K::InkRay, R::Runner, 2, 2 } };
		{
			FGloamGroupRow& Row = Put(EGloamGroup::TinBeat, 36, HomeBit(EGloamBiome::Town), K::TinWarden, NSLOCTEXT("GloamPack", "LeadBeat", "The Beat Captain"));
			Row.bOnlyHome = true;
			Row.Members = { { K::BrassUsher, R::Shield, 2, 2 }, { K::BrassUsher, R::Free, 2, 2 } };
		}
		{
			FGloamGroupRow& Row = Put(EGloamGroup::PearlDiggers, 41, HomeBit(EGloamBiome::Maw), K::PearlDigger, NSLOCTEXT("GloamPack", "LeadDiggers", "The Seam Boss"));
			Row.bOnlyHome = true;
			Row.Members = { { K::ClingLamprey, R::Runner, 3, 3 }, { K::LanternCrab, R::Shield, 1, 1 } };
		}
		return Out;
	}

	FVector FlatWay(const FVector& From, const FVector& To, const FVector& Else)
	{
		return FVector(To.X - From.X, To.Y - From.Y, 0.0).GetSafeNormal(UE_SMALL_NUMBER, Else);
	}
}

// ---------------------------------------------------------------- Rules

FVector GloamPackRules::Turned(const FVector& Way, float Degrees) { return Way.RotateAngleAxis(Degrees, FVector::UpVector); }

FVector GloamPackRules::WayRound(const FVector& Here, const FVector& Centre, const FVector& Wanted, float Ring, float& OutLeft)
{
	const FVector Goal = Wanted.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Gap(Here.X - Centre.X, Here.Y - Centre.Y, 0.0);
	const float Far = static_cast<float>(Gap.Size());
	const FVector Out = Far > 1.f ? Gap / Far : Goal;
	OutLeft = static_cast<float>((Goal * Ring - Gap).Size());
	if (OutLeft < 60.f) { return FVector::ZeroVector; }
	const FVector Side(-Out.Y, Out.X, 0.0);
	const float Angle = FMath::RadiansToDegrees(static_cast<float>(FMath::Atan2(Side | Goal, Out | Goal)));
	const float Round = FMath::Clamp(Angle / 35.f, -1.f, 1.f);
	const float Away = FMath::Clamp((Ring - Far) / 130.f, -1.2f, 1.2f);
	return (Side * Round + Out * Away).GetSafeNormal2D();
}

float GloamPackRules::Strength(TConstArrayView<FVector2f> HealthOfMost)
{
	float Now = 0.f;
	float Most = 0.f;
	for (const FVector2f& One : HealthOfMost)
	{
		Now += FMath::Clamp(One.X, 0.f, One.Y);
		Most += FMath::Max(One.Y, 0.f);
	}
	return Most > 0.f ? Now / Most : 0.f;
}

TArray<FGloamFoeSpawn> GloamPackRules::Group(int32 Floor, const FVector& Middle, const FVector& ToHero, int32 Id)
{
	const FVector Ahead = ToHero.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Side(-Ahead.Y, Ahead.X, 0.0);
	TArray<FGloamFoeSpawn> Out;
	auto Add = [&](EGloamFoeKind Kind, const FVector& At, float HealthScale)
	{
		FGloamFoeSpawn& Spawn = Out.AddDefaulted_GetRef();
		Spawn.Kind = Kind;
		Spawn.Floor = Floor;
		Spawn.Location = At;
		Spawn.HealthScale = HealthScale;
		Spawn.Pack = Id;
	};
	Add(EGloamFoeKind::ShieldBailiff, Middle + Ahead * 90.0, GloamPackLocal::LeaderHealth);
	Out[0].bLeader = Id > 0;                            // the same four without a group have nobody to look up to
	Add(EGloamFoeKind::WickPriest, Middle - Ahead * 130.0, 1.f);
	Add(EGloamFoeKind::KelpHound, Middle + Side * 190.0, 1.f);
	Add(EGloamFoeKind::KelpHound, Middle - Side * 190.0, 1.f);
	return Out;
}

const FGloamGroupRow& GloamPackRules::Row(EGloamGroup Which)
{
	static const TArray<FGloamGroupRow> Rows = GloamPackLocal::MakeRows();
	const int32 Index = static_cast<int32>(Which);
	return Rows[Rows.IsValidIndex(Index) ? Index : static_cast<int32>(EGloamGroup::SerjeantsWatch)];
}

EGloamPackRole GloamPackRules::RoleOf(EGloamGroup Which, EGloamFoeKind Kind)
{
	const FGloamGroupMember* Found = Row(Which).Members.FindByPredicate([Kind](const FGloamGroupMember& Each) { return Each.Kind == Kind; });
	return Found ? Found->Role : EGloamPackRole::Free;
}

TArray<FGloamFoeSpawn> GloamPackRules::Muster(EGloamGroup Which, int32 Floor, const FVector& Middle, const FVector& ToHero, int32 Id, FRandomStream& Rng)
{
	const FGloamGroupRow& Of = Row(Which);
	const FVector Ahead = ToHero.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Side(-Ahead.Y, Ahead.X, 0.0);
	TArray<FGloamFoeSpawn> Out;
	auto Add = [&](EGloamFoeKind Kind, const FVector& Where, float HealthScale)
	{
		FGloamFoeSpawn& Spawn = Out.AddDefaulted_GetRef();
		Spawn.Kind = Kind;
		Spawn.Floor = Floor;
		Spawn.Location = Where;
		Spawn.HealthScale = HealthScale;
		Spawn.Pack = Id;
	};
	Add(Of.Leader, Middle + Ahead * 90.0, Of.LeaderHealth);
	Out[0].bLeader = Id > 0;
	int32 Places[6] = {};
	for (const FGloamGroupMember& Each : Of.Members)
	{
		int32 Most = Each.Most;
		if (Which == EGloamGroup::SerjeantsWatch && Floor < TwoFromFloor) { Most = Each.Least; }      // the third hound comes later
		const int32 Many = Rng.RandRange(Each.Least, FMath::Max(Most, Each.Least));
		for (int32 i = 0; i < Many; ++i)
		{
			const int32 Place = Places[static_cast<int32>(Each.Role)]++;
			const double Way = Place % 2 == 0 ? 1.0 : -1.0;
			const double Step = 1.0 + Place / 2;
			FVector Where = Middle;
			switch (Each.Role)
			{
			case EGloamPackRole::Healer:  Where -= Ahead * 130.0; break;
			case EGloamPackRole::Shield:  Where += Ahead * 170.0 + Side * (Way * 95.0 * Step); break;
			case EGloamPackRole::Runner:  Where += Side * (Way * (120.0 + 80.0 * Step)) - Ahead * (30.0 * (Step - 1.0)); break;
			case EGloamPackRole::Shooter: Where += Side * (Way * 90.0 * Step) - Ahead * 210.0; break;
			default:                      Where += Turned(Ahead, 60.f + 72.f * Place) * 190.0; break;
			}
			Add(Each.Kind, Where + FVector(Rng.FRandRange(-20.f, 20.f), Rng.FRandRange(-20.f, 20.f), 0.0), 1.f);
		}
	}
	return Out;
}

float GloamPackRules::Price(TConstArrayView<FGloamFoeSpawn> Spawns)
{
	float Sum = 0.f;
	for (const FGloamFoeSpawn& Each : Spawns) { Sum += GloamRules::Foe(Each.Kind).PackCost; }
	return Sum;
}

EGloamGroup GloamPackRules::Pick(int32 Floor, EGloamBiome Biome, uint32 Without, FRandomStream& Rng)
{
	const FGloamBiomeMask Here = GloamAtlas::Mask(Biome);
	int32 Weights[static_cast<int32>(EGloamGroup::Count)] = {};
	int32 Sum = 0;
	for (int32 i = 0; i < static_cast<int32>(EGloamGroup::Count); ++i)
	{
		const FGloamGroupRow& Each = Row(static_cast<EGloamGroup>(i));
		const bool bHome = (Each.Homes & Here) != 0;
		if (Floor < Each.FromFloor || (Without & (1u << i)) != 0 || (!bHome && (Each.bOnlyHome || Floor < EveryoneFrom))) { continue; }
		// Who lives here comes more often than a guest, and most often who lives nowhere else.
		Weights[i] = !bHome ? 1 : (Each.bOnlyHome ? 5 : (Each.Homes == FGloamBiomeMask::Full() ? 2 : 3));
		Sum += Weights[i];
	}
	if (Sum <= 0) { return EGloamGroup::Count; }
	int32 Roll = Rng.RandHelper(Sum);
	for (int32 i = 0; i < static_cast<int32>(EGloamGroup::Count); ++i)
	{
		Roll -= Weights[i];
		if (Roll < 0) { return static_cast<EGloamGroup>(i); }
	}
	return EGloamGroup::Count;
}

int32 GloamPackRules::HowMany(int32 Floor, int32 Rooms)
{
	if (Floor < FirstFloor || Rooms < 2) { return 0; }
	if (Floor >= ThreeFromFloor && Rooms >= 8) { return 3; }
	return Floor >= TwoFromFloor && Rooms >= 6 ? 2 : 1;
}

bool GloamPackRules::Knows(EGloamPackWord Word, int32 Floor, EGloamGroup Which, bool bAhead)
{
	switch (Word)
	{
	case EGloamPackWord::Now:
	case EGloamPackWord::Back:    return Floor >= FirstFloor;
	case EGloamPackWord::CloseUp: return Floor >= (bAhead ? FirstFloor : TwoFromFloor);
	case EGloamPackWord::Help:    return Floor >= (bAhead ? TwoFromFloor : 18);
	case EGloamPackWord::There:   return Which == EGloamGroup::SalvageCrew || Floor >= (bAhead ? 18 : ThreeFromFloor);       // the crew works with barrels every day
	default:                      return false;
	}
}

bool GloamPackRules::LaneClear(const FVector& From, const FVector& To, const FVector& Friend)
{
	const FVector A(From.X, From.Y, 0.0);
	const FVector B(To.X, To.Y, 0.0);
	const FVector Him(Friend.X, Friend.Y, 0.0);
	return FVector::DistSquared(FMath::ClosestPointOnSegment(Him, A, B), Him) > FMath::Square(static_cast<double>(ShotLane));
}

FText GloamPackRules::GroupName(EGloamGroup Which)
{
	switch (Which)
	{
	case EGloamGroup::KelpHunt:       return NSLOCTEXT("GloamPack", "KelpHunt", "The Kelp Hunt");
	case EGloamGroup::SerjeantsWatch: return NSLOCTEXT("GloamPack", "SerjeantsWatch", "The Serjeant's Watch");
	case EGloamGroup::BoarDrive:      return NSLOCTEXT("GloamPack", "BoarDrive", "The Boar Drive");
	case EGloamGroup::SunkenChoir:    return NSLOCTEXT("GloamPack", "SunkenChoir", "The Sunken Choir");
	case EGloamGroup::SalvageCrew:    return NSLOCTEXT("GloamPack", "SalvageCrew", "The Salvage Crew");
	case EGloamGroup::WickVigil:      return NSLOCTEXT("GloamPack", "WickVigil", "The Wick Vigil");
	case EGloamGroup::ReefNursery:    return NSLOCTEXT("GloamPack", "ReefNursery", "The Reef Nursery");
	case EGloamGroup::SilentCourt:    return NSLOCTEXT("GloamPack", "SilentCourt", "The Silent Court");
	case EGloamGroup::TinBeat:        return NSLOCTEXT("GloamPack", "TinBeat", "The Tin Beat");
	case EGloamGroup::PearlDiggers:   return NSLOCTEXT("GloamPack", "PearlDiggers", "The Pearl Diggers");
	default:                          return FText::GetEmpty();
	}
}

bool FGloamPackMind::Step(bool bLeaderUp, float Strength, bool bGathered, float DeltaTime)
{
	Clock += DeltaTime;
	EGloamPackPhase Next = Phase;
	if (!bLeaderUp && Phase != EGloamPackPhase::Shaken && Phase != EGloamPackPhase::Done) { Next = EGloamPackPhase::Shaken; }
	else
	{
		switch (Phase)
		{
		case EGloamPackPhase::Fight:
			if (!bRegrouped && Strength <= GloamPackRules::HalfStrength) { Next = EGloamPackPhase::Regroup; }
			break;
		case EGloamPackPhase::Regroup:
			if (Clock >= GloamPackRules::RegroupMost || (bGathered && Clock >= GloamPackRules::RegroupLeast)) { Next = EGloamPackPhase::Fight; }
			break;
		case EGloamPackPhase::Shaken:
			if (Clock >= GloamPackRules::ShakenSeconds) { Next = EGloamPackPhase::Done; }
			break;
		default:
			break;
		}
	}
	if (Next == Phase) { return false; }
	if (Next == EGloamPackPhase::Regroup) { bRegrouped = true; }
	Phase = Next;
	Clock = 0.f;
	return true;
}

void FGloamRunnerMind::Step(bool bFrontBusy, bool bStruck, float DeltaTime)
{
	RushLeft = FMath::Max(RushLeft - DeltaTime, 0.f);
	if (!MayRush()) { Waited += DeltaTime; }
	bool bSent = false;
	if (SentIn > 0.f)
	{
		SentIn = FMath::Max(SentIn - DeltaTime, 0.f);
		bSent = SentIn <= 0.f;
	}
	if (!bFrontBusy && !bStruck && !bSent && Waited < GloamPackRules::Patience) { return; }
	RushLeft = GloamPackRules::RushSeconds;
	Waited = 0.f;
}

// ---------------------------------------------------------------- Who belongs to whom

UGloamPacks* UGloamPacks::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamPacks>() : nullptr;
}

TStatId UGloamPacks::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamPacks, STATGROUP_Tickables);
}

int32 UGloamPacks::NextId(EGloamGroup Which)
{
	static int32 Last = 0;                              // never twice, so that a group of the floor before cannot be meant
	return ++Last * GloamPackLocal::IdStep + static_cast<int32>(Which);
}

EGloamGroup UGloamPacks::GroupOf(int32 Id)
{
	const int32 Index = Id > 0 ? Id % GloamPackLocal::IdStep : static_cast<int32>(EGloamGroup::SerjeantsWatch);
	return Index < static_cast<int32>(EGloamGroup::Count) ? static_cast<EGloamGroup>(Index) : EGloamGroup::SerjeantsWatch;
}

UGloamPacks::FPack* UGloamPacks::PackOf(int32 Id)
{
	return Packs.FindByPredicate([Id](const FPack& Each) { return Each.Id == Id; });
}

UGloamPacks::FMember* UGloamPacks::FindRole(FPack& Pack, EGloamPackRole Role)
{
	return Pack.Members.FindByPredicate([Role](const FMember& Each) { return Each.Role == Role && Each.Foe.IsValid() && Each.Foe->IsUp(); });
}

AGloamFoe* UGloamPacks::Guarded(FPack& Pack)
{
	const FMember* Found = FindRole(Pack, EGloamPackRole::Healer);
	if (!Found) { Found = FindRole(Pack, EGloamPackRole::Leader); }
	return Found ? Found->Foe.Get() : nullptr;
}

int32 UGloamPacks::NumOf(const FPack& Pack, EGloamPackRole Role)
{
	int32 Many = 0;
	for (const FMember& Each : Pack.Members) { Many += Each.Role == Role ? 1 : 0; }
	return Many;
}

void UGloamPacks::Join(AGloamFoe& Foe)
{
	const int32 Id = Foe.GetSpawn().Pack;
	if (Id <= 0) { return; }
	FPack* Pack = PackOf(Id);
	if (!Pack)
	{
		Pack = &Packs.AddDefaulted_GetRef();
		Pack->Id = Id;
		Pack->Which = GroupOf(Id);
		Pack->Home = Foe.GetActorLocation();
	}
	const bool bLeads = Foe.GetSpawn().bLeader;
	EGloamPackRole Role = bLeads ? EGloamPackRole::Leader : GloamPackRules::RoleOf(Pack->Which, Foe.GetKind());
	// Four ushers walk with a warden: the first two hold the front, the others do as they like.
	if (Pack->Which == EGloamGroup::TinBeat && Role == EGloamPackRole::Shield && NumOf(*Pack, EGloamPackRole::Shield) >= 2) { Role = EGloamPackRole::Free; }
	const int32 Place = NumOf(*Pack, Role);
	FMember& Me = Pack->Members.AddDefaulted_GetRef();
	Me.Foe = &Foe;
	Me.Role = Role;
	Me.Place = Place;
	Me.Side = Place % 2 == 0 ? 1.f : -1.f;
	Me.Rush.Waited = -0.8f * Place;                     // those who lose patience do not lose it all at once
	Me.MaxHealth = Foe.GetMaxHealth();
	Foe.OnHurt.AddUObject(this, &UGloamPacks::MemberHurt);
	if (!bLeads) { return; }
	const FGloamGroupRow& Row = GloamPackRules::Row(Pack->Which);
	Pack->Home = Foe.GetActorLocation();
	Foe.FoeName = Row.LeaderName;
	if (Row.LeaderSize != 1.f && Foe.GetPuppet()) { Foe.GetPuppet()->SetRelativeScale3D(FVector(Row.LeaderSize)); }
	RaiseBanner(*Pack, Foe);
}

void UGloamPacks::MemberHurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit)
{
	if (!Hit.bStatus) { return; }                       // burning does not count as being busy with somebody
	for (FPack& Pack : Packs)
	{
		for (FMember& Me : Pack.Members)
		{
			if (Me.Foe.Get() != Who) { continue; }
			Me.StruckLeft = GloamPackRules::FrontMemory;
			// Whoever strikes the healer over the leader's head has to look out for the hounds as well.
			if (Me.Role != EGloamPackRole::Runner) { Pack.FrontLeft = GloamPackRules::FrontMemory; }
			return;
		}
	}
}

void UGloamPacks::DoorStruck(const AGloamFoe& Holder)
{
	if (Holder.GetSpawn().Pack <= 0) { return; }
	UGloamPacks* All = Get(&Holder);
	if (FPack* Pack = All ? All->PackOf(Holder.GetSpawn().Pack) : nullptr) { Pack->FrontLeft = GloamPackRules::FrontMemory; }
}

bool UGloamPacks::IsLeader(const AGloamFoe& Foe) { return Foe.GetSpawn().Pack > 0 && Foe.GetSpawn().bLeader; }

bool UGloamPacks::Holds(const AGloamFoe& Foe, double FarSquared)
{
	if (Foe.GetSpawn().Pack <= 0 || Foe.GetSpawn().bLeader || FarSquared < FMath::Square(static_cast<double>(GloamPackRules::AlarmReach))) { return false; }
	UGloamPacks* All = Get(&Foe);
	FPack* Pack = All ? All->PackOf(Foe.GetSpawn().Pack) : nullptr;
	const FMember* First = Pack ? FindRole(*Pack, EGloamPackRole::Leader) : nullptr;
	// Only a warden walks about without having seen anybody. While he does, the ushers of his beat stand and wait for his whistle.
	return First && First->Foe->GetKind() == EGloamFoeKind::TinWarden && (!First->Foe->IsAwake() || First->Foe->IsUnaware());
}

bool UGloamPacks::IsRoused(const AGloamFoe& Foe)
{
	if (Foe.GetSpawn().Pack <= 0) { return false; }
	UGloamPacks* All = Get(&Foe);
	const FPack* Pack = All ? All->PackOf(Foe.GetSpawn().Pack) : nullptr;
	return Pack && Pack->Members.ContainsByPredicate([&Foe](const FMember& Each)
	{
		const AGloamFoe* Who = Each.Foe.Get();
		return Who && Who != &Foe && Who->IsUp() && Who->IsAwake() && !Who->IsUnaware();
	});
}

// ---------------------------------------------------------------- Orders

bool UGloamPacks::Ask(AGloamFoe& Foe, const AActor& Target, float Distance, bool bClear, FGloamPackOrder& Out)
{
	if (Foe.GetSpawn().Pack <= 0) { return false; }
	UGloamPacks* All = Get(&Foe);
	FPack* Pack = All ? All->PackOf(Foe.GetSpawn().Pack) : nullptr;
	if (!Pack) { return false; }
	FMember* Me = Pack->Members.FindByPredicate([&Foe](const FMember& Each) { return Each.Foe.Get() == &Foe; });
	return Me && All->Order(*Pack, *Me, Target, Distance, bClear, Out);
}

bool UGloamPacks::Order(FPack& Pack, FMember& Me, const AActor& Target, float Distance, bool bClear, FGloamPackOrder& Out)
{
	using namespace GloamPackRules;
	AGloamFoe& Foe = *Me.Foe;
	const EGloamPackPhase Phase = Pack.Mind.Phase;
	if (Me.FleeLeft > 0.f)
	{
		// Off and away, and one by one they dare to come back.
		Out.bHoldFire = true;
		Out.bMove = true;
		const FVector From = Target.GetActorLocation();
		Walk(Foe, From, GloamPackLocal::FlatWay(From, Foe.GetActorLocation(), FVector::ForwardVector), 1500.f, 1.f, Out);
		return true;
	}
	if (Phase == EGloamPackPhase::Done || (Me.Role == EGloamPackRole::Free && Phase != EGloamPackPhase::Shaken)) { return false; }
	if (Phase == EGloamPackPhase::Shaken || Pack.HeartLeft > 0.f)
	{
		Out.bHoldFire = true;
		Out.bMove = true;                               // to nowhere: they stand and look
		return true;
	}
	const FMember* First = FindRole(Pack, EGloamPackRole::Leader);
	if (!First || !Target.IsA<AGloamWizard>()) { return false; }     // drawn away by a lure or a hound: as any other foe
	const AGloamFoe& Leader = *First->Foe;
	const FVector Here = Foe.GetActorLocation();
	const FVector Hero = Target.GetActorLocation();
	const FVector Front = Leader.GetActorLocation();
	const bool bRegroup = Phase == EGloamPackPhase::Regroup;

	switch (Me.Role)
	{
	case EGloamPackRole::Leader:
		if (Pack.HelpLeft > 0.f)
		{
			Out.bHoldFire = true;                       // he stands and calls: the moment to stop him
			Out.bMove = true;
			Out.Walk.bFaceTravel = false;
			return true;
		}
		if (!bRegroup && Pack.CloseLeft > 0.f && FindRole(Pack, EGloamPackRole::Healer) && Distance > ShieldFree)
		{
			const FVector Behind = Guarded(Pack)->GetActorLocation();
			Out.bMove = true;
			Walk(Foe, Behind, GloamPackLocal::FlatWay(Behind, Hero, FVector::ForwardVector), 130.f, 1.f, Out);
			return true;
		}
		if (!bRegroup && Row(Pack.Which).bStays && Distance > 520.f && FVector::Dist2D(Here, Pack.Home) > 160.0)
		{
			Out.bMove = true;                           // the young are here, not over there
			Out.Walk.Way = GloamPackLocal::FlatWay(Here, Pack.Home, FVector::ForwardVector);
			return true;
		}
		if (!bRegroup) { return false; }                // his own way of coming on behind the door is just right
		Out.bMove = true;
		// Backwards, with the door up. Whoever follows too closely is still struck.
		if (FVector::Dist2D(Here, Pack.Rally) > 70.0) { Out.Walk.Way = GloamPackLocal::FlatWay(Here, Pack.Rally, FVector::ForwardVector); }
		Out.Walk.bFaceTravel = false;
		return true;

	case EGloamPackRole::Healer:
	{
		Out.bHoldFire = bRegroup;
		Out.bMove = true;
		if (FVector::Dist2D(Here, Front) > 700.0 || !Foe.SeesPoint(Front))
		{
			Out.Goal = const_cast<AGloamFoe*>(&Leader);
			return true;
		}
		Walk(Foe, Front, GloamPackLocal::FlatWay(Hero, Front, FVector::ForwardVector), HealerBehind, 1.f, Out);
		return true;
	}

	case EGloamPackRole::Shield:
	{
		// Between the hero and whoever has to be guarded. Whoever comes near enough gets what a shield gives.
		const AGloamFoe* Who = Guarded(Pack);
		if (bRegroup) { Who = &Leader; }
		const bool bClose = Pack.CloseLeft > 0.f;
		if (!Who || Distance < ShieldFree * (bClose ? 0.7f : 1.f)) { return false; }
		const FVector Behind = Who->GetActorLocation();
		Out.bMove = true;
		Out.bHoldFire = bRegroup;
		if (!Foe.SeesPoint(Behind)) { Out.Goal = const_cast<AGloamFoe*>(Who); }
		else { Walk(Foe, Behind, Turned(GloamPackLocal::FlatWay(Behind, Hero, FVector::ForwardVector), (bClose ? 22.f : 38.f) * Me.Side), ShieldAhead, bClose ? 1.f : 0.9f, Out); }
		return true;
	}

	case EGloamPackRole::Shooter:
	{
		for (const FMember& Each : Pack.Members)
		{
			const AGloamFoe* Other = Each.Foe.Get();
			if (Other && Other != &Foe && Other->IsUp() && !LaneClear(Here, Hero, Other->GetActorLocation())) { Out.bHoldFire = true; }
		}
		if (bRegroup) { Out.bHoldFire = true; }
		if (!bClear) { return Out.bHoldFire; }
		const int32 Many = FMath::Max(NumOf(Pack, EGloamPackRole::Shooter), 1);
		Out.bMove = true;
		Walk(Foe, Hero, Turned(GloamPackLocal::FlatWay(Hero, Front, FVector::ForwardVector), ShooterTurn * (Me.Place - (Many - 1) * 0.5f)), ShooterRing, 0.8f, Out);
		return true;
	}

	default:
		break;
	}

	// Runners.
	if (Pack.FireLeft > 0.f && Pack.FireRunner.Get() == &Foe && !Pack.FireMark.IsOn())
	{
		Out.bHoldFire = true;
		Out.bMove = true;
		if (FVector::Dist2D(Here, Pack.FireAt) > 90.0) { Out.Walk.Way = GloamPackLocal::FlatWay(Here, Pack.FireAt, FVector::ForwardVector); }
		return true;
	}
	if (bRegroup)
	{
		Out.bHoldFire = true;
		Out.bMove = true;
		if (!Foe.SeesPoint(Front)) { Out.Goal = const_cast<AGloamFoe*>(&Leader); }
		else { Walk(Foe, Front, Turned(GloamPackLocal::FlatWay(Front, Hero, FVector::ForwardVector), 80.f * Me.Side), 210.f, 1.f, Out); }
		return true;
	}
	if (Me.Rush.MayRush()) { return false; }            // let loose: they circle and leap as hounds do
	Out.bHoldFire = true;
	if (!bClear || Distance > GloamPackLocal::LoseSight) { return true; }    // come up first, by their own way
	Out.bMove = true;
	Walk(Foe, Hero, Turned(GloamPackLocal::FlatWay(Hero, Front, FVector::ForwardVector), RunnerTurn * Me.Side), RunnerRing, 0.85f, Out);
	return true;
}

// Round a point to a place beside it, never into a wall.
void UGloamPacks::Walk(const AGloamFoe& Foe, const FVector& Centre, const FVector& Wanted, float Ring, float Pace, FGloamPackOrder& Out)
{
	float Left = 0.f;
	const FVector Here = Foe.GetActorLocation();
	const FVector Way = GloamPackRules::WayRound(Here, Centre, Wanted, Ring, Left);
	Out.Walk.bFaceTravel = Left > 260.f;                // near its place it looks at the hero again
	Out.Walk.Pace = Left > 160.f ? Pace : Pace * 0.55f;
	if (Way.IsNearlyZero()) { return; }
	const AGloamGameMode* Mode = AGloamGameMode::Get(&Foe);
	for (const float Aside : { 0.f, 40.f, -40.f, 80.f, -80.f })
	{
		const FVector Try = GloamPackRules::Turned(Way, Aside);
		if (!Mode || Mode->IsWalkable(Here + Try * 120.0))
		{
			Out.Walk.Way = Try;
			return;
		}
	}
}

FVector UGloamPacks::RallyPoint(const AGloamFoe& Leader, const FVector& Hero) const
{
	const FVector Here = Leader.GetActorLocation();
	const AGloamGameMode* Mode = AGloamGameMode::Get(&Leader);
	if (!Mode) { return Here; }
	const FVector Away = GloamPackLocal::FlatWay(Hero, Here, -Leader.GetActorForwardVector());
	FVector Best = Here;
	double BestScore = 0.0;
	for (const float Aside : { 0.f, 35.f, -35.f, 70.f, -70.f })
	{
		const FVector End = Mode->ClampToFloor(Here, Here + GloamPackRules::Turned(Away, Aside) * GloamPackLocal::FallBack);
		const double Score = FVector::Dist2D(End, Here) - FMath::Abs(Aside) * 2.0;
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = End;
		}
	}
	return Best;
}

// ---------------------------------------------------------------- The course of the fight

void UGloamPacks::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	BossLook -= DeltaTime;
	if (BossLook <= 0.f)
	{
		BossLook = 0.5f;
		WatchBoss();
	}
	for (int32 i = Packs.Num() - 1; i >= 0; --i)
	{
		// A boss counts for its group only while somebody of it stands.
		const bool bLed = Packs[i].bBossLed;
		const bool bAny = Packs[i].Members.ContainsByPredicate([bLed](const FMember& Each) { return Each.Foe.IsValid() && Each.Foe->IsUp() && !(bLed && Each.Role == EGloamPackRole::Leader); });
		if (bAny) { StepPack(Packs[i], DeltaTime); }
		else
		{
			Packs[i].FireMark.Cancel(this);
			LowerBanner(Packs[i]);
			Packs.RemoveAt(i);
		}
	}
}

void UGloamPacks::StepPack(FPack& Pack, float DeltaTime)
{
	using namespace GloamPackRules;
	TArray<FVector2f, TInlineAllocator<12>> Health;     // the largest group has nine
	bool bAwake = false;
	float Seconds = DeltaTime;
	for (FMember& Me : Pack.Members)
	{
		const AGloamFoe* Foe = Me.Foe.Get();
		const bool bUp = Foe && Foe->IsUp();
		Health.Emplace(bUp ? Foe->GetHealth() : 0.f, bUp ? Foe->GetMaxHealth() : Me.MaxHealth);
		if (!bUp) { continue; }
		Me.FleeLeft = FMath::Max(Me.FleeLeft - DeltaTime, 0.f);
		if (Pack.bBossLed && Me.Role == EGloamPackRole::Leader) { continue; }
		bAwake |= Foe->IsAwake() && !Foe->IsUnaware();
		Seconds = DeltaTime * Foe->CustomTimeDilation;  // slowed foes also think slowly
	}
	if (!bAwake) { return; }

	Pack.WakeLeft -= Seconds;
	if (Pack.WakeLeft <= 0.f)
	{
		Pack.WakeLeft = 0.4f;
		for (FMember& Me : Pack.Members)
		{
			AGloamFoe* Foe = Me.Foe.Get();
			if (Foe && Foe->IsUp() && !Foe->IsAwake()) { Foe->Wake(); }
		}
	}
	StepFire(Pack, Seconds);

	const FMember* First = FindRole(Pack, EGloamPackRole::Leader);
	AGloamFoe* Leader = First ? First->Foe.Get() : nullptr;
	const bool bGathered = Leader && FVector::Dist2D(Leader->GetActorLocation(), Pack.Rally) < 90.0;
	if (Pack.Mind.Step(Leader != nullptr, Strength(Health), bGathered, Seconds)) { PhaseBegan(Pack); }
	if (!Leader || Pack.Mind.Phase == EGloamPackPhase::Shaken || Pack.Mind.Phase == EGloamPackPhase::Done) { return; }

	Pack.FrontLeft = FMath::Max(Pack.FrontLeft - Seconds, 0.f);
	const AGloamWizard* Hero = Leader->GetHeroUp();
	const AGloamBrain* Brain = Leader->GetBrain();
	const bool bNear = Hero && FVector::Dist2D(Hero->GetActorLocation(), Leader->GetActorLocation()) < FrontReach && Leader->SeesPoint(Hero->GetActorLocation());
	const bool bBusy = bNear || Pack.FrontLeft > 0.f || (Brain && Brain->IsAttacking());
	Pack.HeartLeft = FMath::Max(Pack.HeartLeft - Seconds, 0.f);
	Pack.CloseLeft -= Seconds;                          // goes on below zero: that is the rest until it may be said again
	if (Pack.bBossLed)
	{
		// They look at their master. When it reels, so do they.
		const bool bDown = Brain && Brain->GetMind() == EGloamMind::Stagger;
		if (bDown && !Pack.bBossDown) { Pack.HeartLeft = ShakenSeconds; }
		Pack.bBossDown = bDown;
	}
	else
	{
		if (bBusy) { Pack.FrontLeft = FMath::Max(Pack.FrontLeft, 0.1f); }
		StepWords(Pack, *Leader, Hero, Seconds);
	}
	for (FMember& Me : Pack.Members)
	{
		Me.StruckLeft = FMath::Max(Me.StruckLeft - Seconds, 0.f);
		if (Me.Role != EGloamPackRole::Runner) { continue; }
		if (Pack.Mind.Phase == EGloamPackPhase::Regroup) { Me.Rush.CallBack(); }
		else { Me.Rush.Step(bBusy && Pack.bBossLed, Me.StruckLeft > 0.f, Seconds); }       // otherwise the leader says when
	}

	if (UPointLightComponent* Light = Pack.Light.Get())
	{
		const float Beat = GetWorld() ? static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 1000.0)) : 0.f;
		const float Calm = Pack.Mind.Phase == EGloamPackPhase::Regroup ? 95.f + 45.f * FMath::Sin(Beat * 12.f) : 60.f + 7.f * FMath::Sin(Beat * 5.f);
		const float Level = Pack.HelpLeft > 0.f ? 170.f + 90.f * FMath::Sin(Beat * 20.f) : Calm + 260.f * FMath::Clamp(Pack.FlareLeft / 0.7f, 0.f, 1.f);
		Light->SetIntensity(Level);
	}

	Pack.HealLeft -= Seconds;
	if (Pack.HealLeft <= 0.f)
	{
		Pack.HealLeft = GloamPackLocal::HealEvery;
		Heal(Pack, 0.f);
	}
}

// ---------------------------------------------------------------- Words

void UGloamPacks::Say(FPack& Pack, AGloamFoe& Leader, EGloamPackWord Word)
{
	Pack.WordRest = GloamPackRules::WordRest;
	Pack.FlareLeft = 0.7f;
	EGloamCue Sound = EGloamCue::Bell;
	float Pitch = 1.f;
	EGloamMote Mote = EGloamMote::Ember;
	FLinearColor Tint = FLinearColor::White;
	EGloamPackRole Hears = EGloamPackRole::Runner;
	switch (Word)
	{
	case EGloamPackWord::Now:     Pitch = 1.5f; break;
	case EGloamPackWord::Back:    Pitch = 0.8f; Mote = EGloamMote::Smoke; Tint = GloamPackLocal::Banner; break;
	case EGloamPackWord::CloseUp: Sound = EGloamCue::GuardUp; Pitch = 0.7f; Mote = EGloamMote::Glint; Tint = FLinearColor(0.5f, 0.75f, 1.f); Hears = EGloamPackRole::Shield; break;
	case EGloamPackWord::Help:    Sound = EGloamCue::OmenToll; Pitch = 1.4f; Mote = EGloamMote::Star; Tint = FLinearColor(1.f, 0.5f, 0.35f); break;
	case EGloamPackWord::There:   Sound = EGloamCue::HookThrow; Pitch = 0.7f; Mote = EGloamMote::Spark; break;
	default: return;
	}
	UE_LOG(LogGloam, Log, TEXT("pack %d: word %d"), Pack.Id, static_cast<int32>(Word));
	Leader.Say(EGloamVoice::Alert);
	if (!Leader.IsRooted() && Leader.GetBrain() && !Leader.GetBrain()->IsAttacking())
	{
		Leader.Act(EGloamAct::Shout, 0.8f, 0.3f);
		if (Leader.GetPuppet()) { Leader.GetPuppet()->Play(EGloamPose::Cast, 0.7f); }
	}
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	Fx->Cue(Sound, Leader.GetActorLocation(), Pitch);
	Fx->Motes(Mote, Leader.GetActorLocation() + FVector(0.0, 0.0, Leader.GetSimpleCollisionHalfHeight() + 90.0), FVector::UpVector, 16, 200.f, 0.8f, 1.2f, Tint);
	if (Word == EGloamPackWord::Help) { return; }
	for (const FMember& Each : Pack.Members)
	{
		const AGloamFoe* Foe = Each.Foe.Get();
		const bool bMeant = Word == EGloamPackWord::There ? Pack.FireRunner.Get() == Foe : (Word == EGloamPackWord::Back || Each.Role == Hears);
		if (!Foe || !bMeant || !Foe->IsUp() || Foe->IsBuried()) { continue; }
		Fx->Motes(Mote, Foe->GetActorLocation() + FVector(0.0, 0.0, Foe->GetSimpleCollisionHalfHeight() + 12.0), FVector::UpVector, 6, 130.f, 0.4f, 1.1f, Tint);
	}
}

bool UGloamPacks::TryWord(FPack& Pack, AGloamFoe& Leader, const AGloamWizard& Hero, EGloamPackWord Word)
{
	using namespace GloamPackRules;
	const FVector There = Hero.GetActorLocation();
	switch (Word)
	{
	case EGloamPackWord::Now:
	{
		if (Pack.NowRest > 0.f || Pack.FrontLeft <= 0.f) { return false; }
		// Two that stand ready on two sides. When only one side is left, one alone goes.
		FMember* Ready[2] = {};
		for (FMember& Each : Pack.Members)
		{
			const AGloamFoe* Foe = Each.Foe.Get();
			if (Each.Role != EGloamPackRole::Runner || !Foe || !Foe->IsUp() || !Foe->IsAwake() || Each.Rush.MayRush() || Each.Rush.SentIn > 0.f || Pack.FireRunner.Get() == Foe) { continue; }
			if (FVector::DistSquared2D(Foe->GetActorLocation(), There) > FMath::Square(static_cast<double>(GloamPackLocal::LoseSight))) { continue; }
			FMember*& Slot = Ready[Each.Side > 0.f ? 0 : 1];
			if (!Slot || Each.Rush.Waited > Slot->Rush.Waited) { Slot = &Each; }
		}
		if (!Ready[0] && !Ready[1]) { return false; }
		Say(Pack, Leader, Word);
		Pack.NowRest = 3.2f;
		float Off = 0.35f;                              // the word is out before anybody runs
		for (FMember* Each : Ready)
		{
			if (!Each) { continue; }
			Each->Rush.Send(Off);
			Off += NowGap;
		}
		return true;
	}

	case EGloamPackWord::CloseUp:
	{
		if (Pack.CloseLeft > -5.f) { return false; }
		const FMember* Mender = FindRole(Pack, EGloamPackRole::Healer);
		const FMember* First = FindRole(Pack, EGloamPackRole::Leader);
		const bool bShields = FindRole(Pack, EGloamPackRole::Shield) != nullptr;
		const bool bMenderHit = Mender && Mender->StruckLeft > FrontMemory - 0.6f;
		const bool bLeaderHit = bShields && First && First->StruckLeft > FrontMemory - 0.6f && Leader.HealthFraction() < 0.6f;
		if (!bMenderHit && !bLeaderHit) { return false; }
		Say(Pack, Leader, Word);
		Pack.CloseLeft = CloseSeconds;
		return true;
	}

	case EGloamPackWord::Help:
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		if (Pack.bHelped || !Pack.Mind.bRegrouped || !Mode) { return false; }
		const bool bAny = Mode->GetFoes().ContainsByPredicate([&Leader](const TWeakObjectPtr<AGloamFoe>& Entry)
		{
			const AGloamFoe* Foe = Entry.Get();
			return Foe && Foe->IsUp() && !Foe->IsAwake() && !Foe->IsBoss() && FVector::DistSquared2D(Foe->GetActorLocation(), Leader.GetActorLocation()) < FMath::Square(static_cast<double>(HelpReach));
		});
		if (!bAny) { return false; }
		Pack.bHelped = true;
		Pack.HelpLeft = HelpSeconds;
		Pack.HelpHealth = Leader.GetHealth();
		if (AGloamBrain* Brain = Leader.GetBrain(); Brain && Brain->IsAttacking()) { Brain->CutMove(); }
		Say(Pack, Leader, Word);
		return true;
	}

	case EGloamPackWord::There:
	{
		if (Pack.FireLeft > 0.f) { return false; }
		UWorld* World = GetWorld();
		TActorIterator<AGloamSetPieces> Pieces(World);
		FVector Barrel;
		if (!Pieces || !Pieces->FindFire(There, FireRadius * 0.85f, Barrel)) { return false; }
		FMember* Best = nullptr;
		double BestFar = FMath::Square(static_cast<double>(FireReach));
		for (FMember& Each : Pack.Members)
		{
			const AGloamFoe* Foe = Each.Foe.Get();
			if (Each.Role != EGloamPackRole::Runner || !Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBuried() || Each.Rush.MayRush()) { continue; }
			const double Far = FVector::DistSquared2D(Foe->GetActorLocation(), Barrel);
			if (Far > BestFar || !Foe->SeesPoint(Barrel)) { continue; }
			BestFar = Far;
			Best = &Each;
		}
		if (!Best) { return false; }
		Pack.FireAt = Barrel;
		Pack.FireRunner = Best->Foe;
		Pack.FireLeft = 5.f;
		Say(Pack, Leader, Word);
		return true;
	}

	default:
		return false;                                   // Back comes with its phase
	}
}

void UGloamPacks::StepWords(FPack& Pack, AGloamFoe& Leader, const AGloamWizard* Hero, float DeltaTime)
{
	using namespace GloamPackRules;
	Pack.WordRest = FMath::Max(Pack.WordRest - DeltaTime, 0.f);
	Pack.NowRest = FMath::Max(Pack.NowRest - DeltaTime, 0.f);
	Pack.FlareLeft = FMath::Max(Pack.FlareLeft - DeltaTime, 0.f);
	const AGloamBrain* Brain = Leader.GetBrain();
	const bool bDazed = Brain && Brain->GetMind() == EGloamMind::Stagger;
	if (Pack.HelpLeft > 0.f)
	{
		if (bDazed || Leader.GetHealth() < Pack.HelpHealth - Leader.GetMaxHealth() * HelpStop)
		{
			Pack.HelpLeft = 0.f;                        // nobody has heard it
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Denied, Leader.GetActorLocation(), 1.1f); }
			return;
		}
		Pack.HelpLeft -= DeltaTime;
		if (Pack.HelpLeft <= 0.f) { Answer(Pack, Leader); }
		return;
	}
	if (!Hero || bDazed || Pack.WordRest > 0.f || Pack.Mind.Phase != EGloamPackPhase::Fight || !Leader.IsAwake() || Leader.IsUnaware()) { return; }
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || Mode->GetBoss()) { return; }           // in an arena only one voice counts
	const int32 Floor = Mode->GetFloorInfo().Floor;
	const bool bAhead = Mode->GetFloorInfo().Road == EGloamRoad::Hunting;
	if (Knows(EGloamPackWord::CloseUp, Floor, Pack.Which, bAhead) && TryWord(Pack, Leader, *Hero, EGloamPackWord::CloseUp)) { return; }
	if (Knows(EGloamPackWord::Help, Floor, Pack.Which, bAhead) && TryWord(Pack, Leader, *Hero, EGloamPackWord::Help)) { return; }
	Pack.FireLook -= DeltaTime;
	if (Pack.FireLook <= 0.f)
	{
		Pack.FireLook = 0.5f;
		if (Knows(EGloamPackWord::There, Floor, Pack.Which, bAhead) && TryWord(Pack, Leader, *Hero, EGloamPackWord::There)) { return; }
	}
	TryWord(Pack, Leader, *Hero, EGloamPackWord::Now);
}

// The nearest sleepers, a room of them and no more.
void UGloamPacks::Answer(FPack& Pack, const AGloamFoe& Leader)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return; }
	const AGloamFoe* Near = nullptr;
	double Best = FMath::Square(static_cast<double>(GloamPackRules::HelpReach));
	TArray<AGloamFoe*, TInlineAllocator<32>> Asleep;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsAwake() || Foe->IsBoss()) { continue; }
		Asleep.Add(Foe);
		const double Far = FVector::DistSquared2D(Foe->GetActorLocation(), Leader.GetActorLocation());
		if (Far >= Best) { continue; }
		Best = Far;
		Near = Foe;
	}
	if (!Near) { return; }
	const FVector Middle = Near->GetActorLocation();
	UGloamFx* Fx = UGloamFx::Get(this);
	int32 Many = 0;
	for (AGloamFoe* Foe : Asleep)
	{
		if (Many >= 6 || FVector::DistSquared2D(Foe->GetActorLocation(), Middle) > FMath::Square(520.0)) { continue; }
		++Many;
		Foe->Wake();
		if (Fx) { Fx->Motes(EGloamMote::Star, Foe->GetActorLocation() + FVector(0.0, 0.0, Foe->GetSimpleCollisionHalfHeight() + 20.0), FVector::UpVector, 8, 150.f, 0.5f, 1.2f, FLinearColor(1.f, 0.5f, 0.35f)); }
	}
	if (Fx) { Fx->Cue(EGloamCue::OmenToll, Middle, 1.6f); }
}

// A runner on its way to a barrel, the mark round it, and the spark.
void UGloamPacks::StepFire(FPack& Pack, float DeltaTime)
{
	using namespace GloamPackRules;
	if (Pack.FireLeft <= 0.f && !Pack.FireMark.IsOn()) { return; }
	Pack.FireLeft = FMath::Max(Pack.FireLeft - DeltaTime, 0.f);
	AGloamFoe* Runner = Pack.FireRunner.Get();
	const AGloamBrain* Brain = Runner && Runner->IsUp() ? Runner->GetBrain() : nullptr;
	if (!Brain || Brain->GetMind() == EGloamMind::Stagger)
	{
		Pack.FireMark.Cancel(this);                     // stopped: the barrel stays what it was
		Pack.FireLeft = 0.f;
		Pack.FireRunner.Reset();
		return;
	}
	if (Pack.FireMark.IsOn())
	{
		if (!Pack.FireMark.Step(DeltaTime, this)) { return; }
		TActorIterator<AGloamSetPieces> Pieces(GetWorld());
		if (Pieces) { Pieces->Smash(Pack.FireAt, Pack.FireAt, 30.f, Runner); }
		Pack.FireLeft = 0.f;
		Pack.FireRunner.Reset();
		return;
	}
	if (Pack.FireLeft <= 0.f) { Pack.FireRunner.Reset(); return; }
	if (FVector::DistSquared2D(Runner->GetActorLocation(), Pack.FireAt) > FMath::Square(150.0)) { return; }
	Pack.FireMark.Circle(*Runner, Pack.FireAt, FireRadius, FireWarning);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::HazardWarn, Pack.FireAt, 1.2f);
		Fx->Motes(EGloamMote::Spark, Pack.FireAt + FVector(0.0, 0.0, 90.0), FVector::UpVector, 14, 260.f, 0.8f);
	}
}

bool UGloamPacks::Prompt(EGloamPackWord Word)
{
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero) { return false; }
	FPack* Best = nullptr;
	double BestFar = UE_DOUBLE_BIG_NUMBER;
	for (FPack& Each : Packs)
	{
		const FMember* First = FindRole(Each, EGloamPackRole::Leader);
		if (!First || Each.bBossLed || !First->Foe->IsAwake()) { continue; }
		const double Far = FVector::DistSquared2D(First->Foe->GetActorLocation(), Hero->GetActorLocation());
		if (Far < BestFar) { Best = &Each; BestFar = Far; }
	}
	if (!Best) { return false; }
	AGloamFoe& Leader = *FindRole(*Best, EGloamPackRole::Leader)->Foe;
	if (Word == EGloamPackWord::Back)
	{
		Best->Mind.bRegrouped = true;
		Best->Mind.Phase = EGloamPackPhase::Regroup;
		Best->Mind.Clock = 0.f;
		PhaseBegan(*Best);
		return true;
	}
	// As if the moment had come.
	Best->NowRest = 0.f;
	Best->FrontLeft = GloamPackRules::FrontMemory;
	Best->CloseLeft = -10.f;
	Best->bHelped = false;
	const bool bWas = Best->Mind.bRegrouped;
	if (Word == EGloamPackWord::Help) { Best->Mind.bRegrouped = true; }
	if (Word == EGloamPackWord::CloseUp)
	{
		if (FMember* Mender = FindRole(*Best, EGloamPackRole::Healer)) { Mender->StruckLeft = GloamPackRules::FrontMemory; }
	}
	const bool bSaid = TryWord(*Best, Leader, *Hero, Word);
	if (!bSaid) { Best->Mind.bRegrouped = bWas; }
	return bSaid;
}

// ---------------------------------------------------------------- Helpers of a boss

void UGloamPacks::WatchBoss()
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	AGloamFoe* Boss = Mode && Mode->IsFloorReady() && GloamPackLocal::PacksSwitch.GetValueOnGameThread() ? Mode->GetBoss() : nullptr;
	if (!Boss) { return; }
	if (BossWatched.Get() != Boss)
	{
		BossWatched = Boss;
		bBossCalled = false;
	}
	if (bBossCalled || !Boss->IsUp() || Mode->GetFloorInfo().Floor < GloamPackLocal::BossCallsFrom || Boss->HealthFraction() > GloamPackLocal::BossCallsAt) { return; }
	const bool bEbb = Boss->GetKind() == EGloamFoeKind::ChoirmasterEbb;
	if (!bEbb && Boss->GetKind() != EGloamFoeKind::MotherNacre) { return; }
	bBossCalled = true;

	const EGloamGroup Which = bEbb ? EGloamGroup::SunkenChoir : EGloamGroup::ReefNursery;
	const int32 Id = NextId(Which);
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0xB055u)));
	const AGloamWizard* Hero = Boss->GetHeroUp();
	const FVector Here = Boss->Feet();
	const FVector ToHero = Hero ? Hero->GetActorLocation() - Here : Boss->GetActorForwardVector();
	FPack& Pack = Packs.AddDefaulted_GetRef();
	Pack.Id = Id;
	Pack.Which = Which;
	Pack.Home = Here;
	Pack.bBossLed = true;
	Pack.Mind.bRegrouped = true;                        // it does not fall back for them
	FMember& Master = Pack.Members.AddDefaulted_GetRef();
	Master.Foe = Boss;
	Master.Role = EGloamPackRole::Leader;
	Master.MaxHealth = Boss->GetMaxHealth();

	TArray<FGloamFoeSpawn> Group = GloamPackRules::Muster(Which, Info.Floor, Here, ToHero, Id, Rng);
	for (int32 i = 1; i < Group.Num(); ++i)             // without its leader: they have one
	{
		FGloamFoeSpawn& Each = Group[i];
		const FVector Off = Each.Location - Here;
		Each.Location = Mode->ClampToFloor(Here, Here + Off + Off.GetSafeNormal2D() * Boss->GetSimpleCollisionRadius());
		Each.bAwake = true;
		Each.bNoRewards = true;
		Mode->SpawnFoe(Each);                           // it joins by its number; Pack is not valid any more after this
	}
	Boss->Say(EGloamVoice::Alert);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Here, 420.f, 0.7f, EGloamElement::Brine);
		Fx->Cue(EGloamCue::OmenToll, Here, 1.2f);
	}
	UE_LOG(LogGloam, Log, TEXT("the boss calls group %d"), static_cast<int32>(Which));
}

// Share 0: the one that is hurt most, a little. Above zero: everybody, this much.
void UGloamPacks::Heal(FPack& Pack, float Share)
{
	AGloamFoe* Healer = Guarded(Pack);                  // the mender, or a leader who mends as well
	const AGloamBrain* Brain = Healer ? Healer->GetBrain() : nullptr;
	// Struck so hard that his wicks went out, he can do nothing for anybody.
	if (!Brain || !Healer->IsAwake() || !Healer->KeepsOthers() || Brain->GetMind() == EGloamMind::Stagger) { return; }
	TArray<AGloamFoe*, TInlineAllocator<6>> Hurt;
	for (const FMember& Me : Pack.Members)
	{
		AGloamFoe* Foe = Me.Foe.Get();
		if (!Foe || !Foe->IsUp() || Foe->HealthFraction() >= 0.98f) { continue; }
		if (FVector::Dist2D(Foe->GetActorLocation(), Healer->GetActorLocation()) > GloamPackLocal::HealReach || !Healer->SeesPoint(Foe->GetActorLocation())) { continue; }
		if (Share > 0.f || Hurt.Num() == 0) { Hurt.Add(Foe); }
		else if (Foe->HealthFraction() < Hurt[0]->HealthFraction()) { Hurt[0] = Foe; }
	}
	if (Hurt.Num() == 0) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector From = Healer->GetActorLocation() + FVector(0.0, 0.0, 60.0);
	for (AGloamFoe* Foe : Hurt)
	{
		Foe->Heal(Foe->GetMaxHealth() * (Share > 0.f ? Share : GloamPackLocal::HealShare));
		if (!Fx) { continue; }
		const FVector To = Foe->GetActorLocation() + FVector(0.0, 0.0, 30.0);
		if (Foe != Healer) { Fx->Beam(From, To, 16.f, 0.5f, EGloamElement::Ember); }
		Fx->Motes(EGloamMote::Glint, To, FVector::UpVector, 14, 170.f, 0.7f, 1.f, FLinearColor(0.55f, 1.f, 0.5f));
	}
	if (Fx) { Fx->Cue(EGloamCue::WispChime, Healer->GetActorLocation(), 0.8f); }
	if (!Brain->IsAttacking()) { Healer->Act(EGloamAct::CastUp, 0.8f, 0.4f); }
}

void UGloamPacks::PhaseBegan(FPack& Pack)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	const FMember* First = FindRole(Pack, EGloamPackRole::Leader);
	AGloamFoe* Leader = First ? First->Foe.Get() : nullptr;
	switch (Pack.Mind.Phase)
	{
	case EGloamPackPhase::Regroup:
	{
		if (!Leader) { return; }
		UE_LOG(LogGloam, Log, TEXT("TRIAL pack %d falls back to gather"), Pack.Id);
		const AGloamWizard* Hero = Leader->GetHeroUp();
		Pack.Rally = RallyPoint(*Leader, Hero ? Hero->GetActorLocation() : Leader->GetActorLocation() + Leader->GetActorForwardVector() * 100.0);
		for (FMember& Me : Pack.Members)
		{
			AGloamFoe* Foe = Me.Foe.Get();
			if (Foe && Foe->IsUp()) { Foe->Hasten(0.35f, GloamPackRules::RegroupMost); }      // legs only: no blow comes sooner by it
		}
		Say(Pack, *Leader, EGloamPackWord::Back);
		if (Fx) { Fx->Ring(Leader->Feet(), 420.f, 0.7f, EGloamElement::Ember); }
		break;
	}
	case EGloamPackPhase::Fight:
		if (!Leader) { return; }
		UE_LOG(LogGloam, Log, TEXT("TRIAL pack %d comes on again"), Pack.Id);
		Heal(Pack, GloamPackLocal::HealGathered);
		Pack.HealLeft = GloamPackLocal::HealEvery;
		if (Fx) { Fx->Cue(EGloamCue::Bell, Leader->GetActorLocation(), 1.1f); }
		break;

	case EGloamPackPhase::Shaken:
		UE_LOG(LogGloam, Log, TEXT("TRIAL pack %d has lost its leader"), Pack.Id);
		LowerBanner(Pack);
		Pack.HelpLeft = 0.f;
		for (FMember& Me : Pack.Members)
		{
			AGloamFoe* Foe = Me.Foe.Get();
			if (!Foe || !Foe->IsUp() || !Foe->IsAwake()) { continue; }
			AGloamBrain* Brain = Foe->GetBrain();
			if (Brain && Brain->GetMind() != EGloamMind::Stagger) { Brain->CutMove(); }
			Foe->Act(EGloamAct::HurtHeavy, 1.2f, 0.2f);
			Foe->Say(EGloamVoice::Hurt);
			if (Fx) { Fx->Motes(EGloamMote::Smoke, Foe->GetActorLocation() + FVector(0.0, 0.0, Foe->GetSimpleCollisionHalfHeight()), FVector::UpVector, 12, 130.f, 0.7f, 1.2f, FLinearColor(0.5f, 0.5f, 0.55f)); }
		}
		break;

	case EGloamPackPhase::Done:
		for (int32 i = 0; i < Pack.Members.Num(); ++i)
		{
			FMember& Me = Pack.Members[i];
			AGloamFoe* Foe = Me.Foe.Get();
			if (!Foe || !Foe->IsUp()) { continue; }
			Foe->Weaken(GloamPackRules::LostShare, GloamPackRules::LostSeconds);
			// Hounds without a first hound run, and so do the small ones of the choir. They come back one by one.
			if (Pack.Which == EGloamGroup::KelpHunt) { Me.FleeLeft = 3.f + 2.2f * i; }
			else if (Pack.Which == EGloamGroup::SunkenChoir && Foe->GetKind() == EGloamFoeKind::Siltling) { Me.FleeLeft = 3.f + 0.8f * i; }
		}
		break;

	default:
		break;
	}
}

// ---------------------------------------------------------------- The banner light

// A burning line above his head with a lamp at its end. Nothing else among the foes carries its light so high.
void UGloamPacks::RaiseBanner(FPack& Pack, AGloamFoe& Leader)
{
	const float Top = Leader.GetSimpleCollisionHalfHeight();
	auto Joint = [&Leader](float Height)
	{
		USceneComponent* Made = NewObject<USceneComponent>(&Leader);
		Made->SetupAttachment(Leader.GetRootComponent());
		Made->SetMobility(EComponentMobility::Movable);
		Made->SetRelativeLocation(FVector(-22.0, 0.0, Height));
		Made->RegisterComponent();
		Leader.AddInstanceComponent(Made);
		return Made;
	};
	USceneComponent* Low = Joint(Top - 25.f);
	USceneComponent* High = Joint(Top + 95.f);
	High->SetRelativeScale3D(FVector(1.7));

	if (UGloamAssets* Assets = UGloamAssets::Get(this))
	{
		UStaticMeshComponent* Lamp = NewObject<UStaticMeshComponent>(&Leader);
		Lamp->SetupAttachment(High);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetCastShadow(false);
		Assets->Dress(Lamp, TEXT("SM_WizLantern"));
		Lamp->RegisterComponent();
		Leader.AddInstanceComponent(Lamp);
		Pack.Lamp = Lamp;
	}
	UPointLightComponent* Light = NewObject<UPointLightComponent>(&Leader);
	Light->SetupAttachment(High);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(60.f);
	Light->SetLightColor(GloamPackLocal::Banner, false);
	Light->SetAttenuationRadius(480.f);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
	Leader.AddInstanceComponent(Light);
	Pack.Light = Light;

	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Pack.Pole = Fx->Chain(Low, High, EGloamElement::Ember);
		Pack.Embers = Fx->Trail(EGloamMote::Ember, High, 9.f, 1.f);
	}
}

void UGloamPacks::LowerBanner(FPack& Pack)
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		if (Pack.Pole != 0) { Fx->EndPool(Pack.Pole); }
		if (Pack.Embers != 0) { Fx->EndTrail(Pack.Embers); }
	}
	Pack.Pole = 0;
	Pack.Embers = 0;
	if (UStaticMeshComponent* Lamp = Pack.Lamp.Get()) { Lamp->SetVisibility(false); }
	if (UPointLightComponent* Light = Pack.Light.Get()) { Light->SetVisibility(false); }
}

// ---------------------------------------------------------------- On floors

float UGloamPacks::Plan(const FGloamFloorInfo& Info, TArray<TArray<FIntPoint>>& Homes, TArray<FGloamFoeSpawn>& Waiting)
{
	using namespace GloamPackRules;
	if (!GloamPackLocal::PacksSwitch.GetValueOnGameThread() || Info.bBossFloor || Info.IsMooring() || Info.Floor < FirstFloor) { return 0.f; }
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x9Au)));      // its own dice: the others fall as before
	int32 Count = HowMany(Info.Floor, Homes.Num());
	// On some roads every pack is such a group, as far as the budget of the floor goes. One room is always left for the rest.
	const GloamChart::FRules& Road = GloamChart::Of(Info.Road);
	if (Road.bAllGroups) { Count = FMath::Max(Count, FMath::FloorToInt32(GloamRules::FoeBudget(Info.Floor) * Road.FoeCount * 0.88f / Cost)); }
	float Spent = 0.f;
	uint32 Met = 0;
	for (int32 i = 0; i < Count && Homes.Num() >= 2; ++i)
	{
		EGloamGroup Which = Pick(Info.Floor, Info.Biome, Info.Floor < ThreeFromFloor ? Met : 0u, Rng);
		if (Which == EGloamGroup::Count && Met != 0) { Which = Pick(Info.Floor, Info.Biome, 0u, Rng); }     // all of them are here already
		if (Which == EGloamGroup::Count) { break; }     // nobody lives here yet
		Met |= 1u << static_cast<uint32>(Which);
		const TArray<FIntPoint> Home = Homes.Pop();     // a room of their own
		if (Home.Num() == 0) { continue; }
		const FVector Middle = Info.CellToWorld(Home[Rng.RandRange(0, Home.Num() - 1)]);
		TArray<FGloamFoeSpawn> Group = Muster(Which, Info.Floor, Middle, Info.CellToWorld(Info.Start) - Middle, NextId(Which), Rng);
		if (Info.Floor >= GloamPackLocal::EliteLeaderFrom && Rng.FRand() < GloamPackLocal::EliteLeader)
		{
			// One trait. Neither a chain nor a twin: a group has one leader, and he is tied to nobody.
			EGloamTrait Trait = EGloamTrait::Plated;
			for (int32 Try = 0; Try < 6; ++Try)
			{
				const EGloamTrait Rolled = static_cast<EGloamTrait>(Rng.RandHelper(GloamCount<EGloamTrait>()));
				if (Rolled == EGloamTrait::Chained || Rolled == EGloamTrait::Twinned) { continue; }
				Trait = Rolled;
				break;
			}
			Group[0].Traits = { Trait };
			Group[0].HealthScale = 1.f;                 // an elite has enough of its own
		}
		for (FGloamFoeSpawn& Spawn : Group)
		{
			if (!Info.IsOpen(Info.WorldToCell(Spawn.Location))) { Spawn.Location = Middle; }
			Waiting.Add(Spawn);
		}
		Spent += Price(Group);
		UE_LOG(LogGloam, Log, TEXT("group %d waits at %.0f %.0f on floor %d"), static_cast<int32>(Which), Middle.X, Middle.Y, Info.Floor);
	}
	return Spent;
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamPackLocal
{
	TArray<TWeakObjectPtr<AGloamFoe>> Called;           // by the command below

	void PackCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Mode || !Hero || !Mode->IsFloorReady()) { return; }
		const FString Word = Args.IsEmpty() ? FString() : Args[0].ToLower();
		if (Word == TEXT("fell"))
		{
			AGloamFoe* Leader = Called.Num() > 0 ? Called[0].Get() : nullptr;
			if (!Leader || !Leader->IsUp()) { return; }
			FGloamHit Blow;
			Blow.Amount = Leader->GetMaxHealth() * 20.f;
			Blow.bStatus = false;                       // else his door would take it
			Blow.Origin = Hero->GetActorLocation();
			Leader->TakeHit(Blow, nullptr);
			return;
		}
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Called)
		{
			if (AGloamFoe* Foe = Entry.Get()) { Foe->Destroy(); }
		}
		Called.Reset();
		if (Word == TEXT("clear") || Word == TEXT("0")) { return; }
		const bool bOld = Word == TEXT("old");

		// Ahead first, else wherever there is room.
		const FVector Here(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
		const FVector Ahead = Hero->GetAim().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		FVector Middle = Here;
		double Best = 0.0;
		for (const float Aside : { 0.f, 30.f, -30.f, 60.f, -60.f, 90.f, -90.f, 130.f, -130.f, 180.f })
		{
			const FVector End = Mode->ClampToFloor(Here, Here + GloamPackRules::Turned(Ahead, Aside) * 850.0);
			const double Far = FVector::Dist2D(End, Here);
			if (Far <= Best + 40.0) { continue; }
			Best = Far;
			Middle = End;
			if (Far > 780.0) { break; }
		}
		TArray<FGloamFoeSpawn> Group = GloamPackRules::Group(Mode->GetFloorInfo().Floor, Middle, Here - Middle, bOld ? 0 : UGloamPacks::NextId());
		for (FGloamFoeSpawn& Spawn : Group)
		{
			Spawn.bAwake = true;
			Spawn.bNoRewards = true;                    // a trial, not a purse
			if (AGloamFoe* Foe = Mode->SpawnFoe(Spawn)) { Called.Add(Foe); }
		}
		UE_LOG(LogGloam, Display, TEXT("TRIAL %s: %d foes, %.0f away"), bOld ? TEXT("the same four without a leader") : TEXT("a pack with a leader"), Called.Num(), Best);
	}

	FAutoConsoleCommandWithWorldAndArgs PackConsole(TEXT("Gloam.Trial.Pack"),
		TEXT("Trial: a group with a leader in front of the hero: Gloam.Trial.Pack [old: the same four, each for itself | fell: ends the leader | clear]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PackCommand));
}
#endif
