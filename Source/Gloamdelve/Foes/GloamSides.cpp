#include "Foes/GloamSides.h"

#include "Foes/GloamLongWalker.h"
#include "Foes/GloamWild.h"
#include "Foes/GloamWildRules.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "World/GloamPowers.h"

namespace GloamSidesLocal
{
	constexpr int32 Sides = static_cast<int32>(EGloamSide::Count);

	struct FTable
	{
		EGloamRegard Regard[Sides][Sides];
		bool bPowers = false;

		FTable()
		{
			for (int32 One = 0; One < Sides; ++One)
			{
				for (int32 Other = 0; Other < Sides; ++Other)
				{
					const bool bHero = One == static_cast<int32>(EGloamSide::Hero) || Other == static_cast<int32>(EGloamSide::Hero);
					const bool bGuest = One == static_cast<int32>(EGloamSide::Swarm) || Other == static_cast<int32>(EGloamSide::Swarm);
					const bool bWild = One == static_cast<int32>(EGloamSide::Wild) || Other == static_cast<int32>(EGloamSide::Wild);
					// People and animals leave each other alone; the guest has a quarrel with everybody.
					Regard[One][Other] = One == Other ? EGloamRegard::Friend : bHero || bGuest ? EGloamRegard::Enemy : bWild ? EGloamRegard::Neutral : EGloamRegard::Friend;
				}
			}
		}
	};
	FTable Table;                           // the game has one world and one thread that asks
}

const TCHAR* GloamSides::Name(EGloamSide Side)
{
	static const TCHAR* const Names[] = { TEXT("Hero"), TEXT("Below"), TEXT("Wild"), TEXT("BrassOffice"), TEXT("LowChoir"), TEXT("FreeHands"), TEXT("Swarm") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamSide::Count), "A name for each side");
	return Side < EGloamSide::Count ? Names[static_cast<int32>(Side)] : TEXT("?");
}

EGloamSide GloamSides::PowerOf(EGloamFoeKind Kind)
{
	switch (Kind)
	{
	case EGloamFoeKind::BrassUsher:
	case EGloamFoeKind::ChimeTender:
	case EGloamFoeKind::ShieldBailiff:
	case EGloamFoeKind::TinWarden:
		return EGloamSide::BrassOffice;
	case EGloamFoeKind::TideCantor:
	case EGloamFoeKind::DrownedDiver:
	case EGloamFoeKind::WickPriest:
		return EGloamSide::LowChoir;
	case EGloamFoeKind::BombRunner:
	case EGloamFoeKind::HookMan:
	case EGloamFoeKind::LampThief:
		return EGloamSide::FreeHands;
	default:
		return EGloamSide::Below;
	}
}

EGloamSide GloamSides::SideOf(const AGloamCreature& Who)
{
	if (Who.GetTeam() == EGloamTeam::Hero) { return EGloamSide::Hero; }
	const AGloamFoe* Foe = ::Cast<AGloamFoe>(&Who);
	if (!Foe || Foe->IsBoss()) { return EGloamSide::Below; }
	if (UGloamWild::IsOfTheWild(*Foe)) { return EGloamSide::Wild; }
	return GloamSidesLocal::Table.bPowers ? PowerOf(Foe->GetKind()) : EGloamSide::Below;
}

EGloamRegard GloamSides::Between(const AGloamCreature& One, const AGloamCreature& Other)
{
	if (&One == &Other) { return EGloamRegard::Friend; }
	// By far the most frequent question first: hero or foe, without a look at anything else.
	if (One.GetTeam() != Other.GetTeam() && !GloamSidesLocal::Table.bPowers) { return EGloamRegard::Enemy; }
	if (One.GetTeam() == EGloamTeam::Hero && Other.GetTeam() == EGloamTeam::Hero) { return EGloamRegard::Friend; }
	const EGloamSide Left = SideOf(One);
	const EGloamSide Right = SideOf(Other);
	if (Left == EGloamSide::Wild && Right == EGloamSide::Wild) { return UGloamWild::RegardOf(*::CastChecked<AGloamFoe>(&One), *::CastChecked<AGloamFoe>(&Other)); }
	return GetRegard(Left, Right);
}

bool GloamSides::AreEnemies(const AGloamCreature& One, const AGloamCreature& Other) { return Between(One, Other) == EGloamRegard::Enemy; }

bool GloamSides::IsHeroSide(const AActor* Who)
{
	const AGloamCreature* Creature = ::Cast<AGloamCreature>(Who);
	return Creature && Creature->GetTeam() == EGloamTeam::Hero;
}

bool GloamSides::IsFoe(const AActor* Who)
{
	const AGloamCreature* Creature = ::Cast<AGloamCreature>(Who);
	if (!Creature || Creature->GetTeam() != EGloamTeam::Foe) { return false; }
	return !GloamSidesLocal::Table.bPowers || GetRegard(EGloamSide::Hero, SideOf(*Creature)) != EGloamRegard::Friend;
}

bool GloamSides::IsStruck(const AGloamCreature& Victim, EGloamTeam Struck, const AActor* Causer)
{
	const AGloamCreature* By = ::Cast<AGloamCreature>(Causer);
	if (Struck == EGloamTeam::Foe)
	{
		if (Victim.GetTeam() != EGloamTeam::Foe) { return false; }
		return !GloamSidesLocal::Table.bPowers || !By || By->GetTeam() != EGloamTeam::Hero || Between(*By, Victim) != EGloamRegard::Friend;
	}
	const AGloamFoe* Foe = ::Cast<AGloamFoe>(By);
	if (Foe && Foe->GetTeam() == EGloamTeam::Hero)
	{
		// Somebody of a power who helps the hero: he strikes whoever is after him, and nobody else.
		const AGloamFoe* Meant = ::Cast<AGloamFoe>(&Victim);
		return Meant && !Meant->KeepsToItself() && AreEnemies(*Foe, Victim);
	}
	if (Victim.GetTeam() == EGloamTeam::Hero) { return !Foe || !Foe->KeepsToItself(); }
	return Foe && Foe != &Victim && AreEnemies(*Foe, Victim);
}

float GloamSides::Softened(const AGloamCreature& Victim, const AActor* Causer)
{
	const AGloamCreature* By = ::Cast<AGloamCreature>(Causer);
	if (!By || By == &Victim || By->GetTeam() != EGloamTeam::Foe || Victim.GetTeam() != EGloamTeam::Foe || !AreEnemies(*By, Victim)) { return 1.f; }
	// In a war of the powers a blow is weighed so that the fight lasts as long on every floor.
	const AGloamFoe* Foe = ::Cast<AGloamFoe>(By);
	const float War = Foe ? UGloamPowers::WarShare(*Foe) : 0.f;
	return War > 0.f ? War : Softer;
}

void GloamSides::Harmed(AGloamCreature& Victim, FGloamHarm& Harm, float Taken, AActor* Causer)
{
	if (Victim.GetTeam() != EGloamTeam::Foe) { return; }
	const AGloamCreature* By = ::Cast<AGloamCreature>(Causer);
	// A foe that bursts by itself, or is caught in the burst of a friend, was as good as felled by the hero, as it always was.
	const bool bByEnemy = AGloamLongWalker::IsWalker(Causer) || (By && By != &Victim && By->GetTeam() == EGloamTeam::Foe && AreEnemies(*By, Victim));       // nor is what the Long Walker treads on
	(bByEnemy ? Harm.Foes : Harm.Hero) += FMath::Max(Taken, 0.f);
	UGloamWild::WasStruck(Victim, Causer);
	UGloamPowers::WasStruck(Victim, Causer);
}

bool GloamSides::IsWholePrize(const FGloamHarm& Harm) { return GloamWildRules::PrizeOf({ Harm.Hero, Harm.Foes }) == GloamWildRules::EPrize::Whole; }

void GloamSides::UsePowers(bool bOn) { GloamSidesLocal::Table.bPowers = bOn; }

void GloamSides::SetRegard(EGloamSide One, EGloamSide Other, EGloamRegard How)
{
	if (One == Other || One >= EGloamSide::Count || Other >= EGloamSide::Count || One == EGloamSide::Wild || Other == EGloamSide::Wild) { return; }
	GloamSidesLocal::Table.Regard[static_cast<int32>(One)][static_cast<int32>(Other)] = How;
	GloamSidesLocal::Table.Regard[static_cast<int32>(Other)][static_cast<int32>(One)] = How;
}

EGloamRegard GloamSides::GetRegard(EGloamSide One, EGloamSide Other)
{
	return One < EGloamSide::Count && Other < EGloamSide::Count ? GloamSidesLocal::Table.Regard[static_cast<int32>(One)][static_cast<int32>(Other)] : EGloamRegard::Neutral;
}

void GloamSides::Reset() { GloamSidesLocal::Table = GloamSidesLocal::FTable(); }
