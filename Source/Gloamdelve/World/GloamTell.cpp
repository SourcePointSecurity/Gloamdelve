#include "World/GloamTell.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamPickup.h"
#include "GloamSetPieces.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamPack.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamPaths.h"
#include "Foes/GloamCompanionKeeper.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamFloorExtras.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

namespace GloamTellLocal
{
	constexpr float SkillSeconds = 1.5f;            // long enough for a dart to arrive and a star to fall
	constexpr double SamePlace = 30.0;              // cm: two works never stand closer

	// How long a thing goes on striking, with a little to spare. World/GloamSetPieces.cpp has the times themselves.
	float SecondsOf(EGloamWork Kind)
	{
		switch (Kind)
		{
		case EGloamWork::OilBarrel:  return 6.f;
		case EGloamWork::RollBarrel: return 5.f;
		case EGloamWork::BookTower:  return 1.f;
		case EGloamWork::InkVat:     return 7.5f;
		case EGloamWork::Chandelier: return 1.2f;
		case EGloamWork::VoltCoil:   return 1.2f;
		case EGloamWork::Vent:       return 7.5f;
		case EGloamWork::Lift:       return 5.5f;
		case EGloamWork::Lever:      return 6.f;            // it may move a lift
		case EGloamWork::Valve:      return 8.f;
		case EGloamWork::TurnLight:  return 4.f;
		default:                     return 0.2f;
		}
	}

	FGloamDeed DeedAt(EGloamDeed What, const FVector& At, int32 Count = 1)
	{
		FGloamDeed Out;
		Out.What = What;
		Out.At = At;
		Out.Count = Count;
		return Out;
	}

	template <typename FList>
	void AddOnce(FList& List, AGloamCreature* Victim)
	{
		if (Victim) { List.AddUnique(TWeakObjectPtr<AGloamCreature>(Victim)); }
	}
}

// ---------------------------------------------------------------- Counting

UGloamTells* UGloamTells::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamTells>() : nullptr;
}

TStatId UGloamTells::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamTells, STATGROUP_Tickables);
}

void UGloamTells::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	EGloamSpell Held = EGloamSpell::None;
	bool bAsked = false;
	for (FSkillCount& One : Skills)
	{
		if (One.Spell == EGloamSpell::None) { continue; }
		if (!bAsked)
		{
			bAsked = true;
			const AGloamWizard* Hero = AGloamWizard::Find(this);
			const UGloamSpellCaster* Caster = Hero ? Hero->GetCaster() : nullptr;
			Held = Caster ? Caster->HeldSkill() : EGloamSpell::None;
		}
		if (One.Spell == Held) { One.Age = 0.f; continue; }         // the whole time it is held down is one use
		One.Age += DeltaTime;
		if (One.Age >= GloamTellLocal::SkillSeconds) { EndSkill(One); }
	}
	for (FPlaceCount& One : Places)
	{
		if (!One.Id.IsNone() && (One.Left -= DeltaTime) <= 0.f) { EndPlace(One); }
	}
}

// Both free the entry before they tell: whoever listens may cast or break something at once.
void UGloamTells::EndSkill(FSkillCount& One)
{
	FGloamDeed Deed;
	Deed.What = EGloamDeed::SkillUsed;
	Deed.Skill = One.Spell;
	Deed.Count = One.Struck.Num();
	One.Spell = EGloamSpell::None;
	One.Struck.Reset();
	if (const UGloamHero* Hero = UGloamGameInstance::HeroOf(this))
	{
		const int32 Path = Hero->PathOf(Deed.Skill);
		if (Path > 0) { Deed.Id = GloamPaths::Row(Deed.Skill, Path).Id; }
	}
	if (const AGloamWizard* Wizard = AGloamWizard::Find(this)) { Deed.At = Wizard->GetActorLocation(); }
	GloamDeeds::Tell(this, Deed);
}

void UGloamTells::EndPlace(FPlaceCount& One)
{
	FGloamDeed Deed = GloamTellLocal::DeedAt(EGloamDeed::PlaceUsed, One.At, One.Struck.Num());
	Deed.Id = One.Id;
	One.Id = FName();
	One.Struck.Reset();
	GloamDeeds::Tell(this, Deed);
}

void UGloamTells::Flush()
{
	for (FSkillCount& One : Skills) { if (One.Spell != EGloamSpell::None) { EndSkill(One); } }
	for (FPlaceCount& One : Places) { if (!One.Id.IsNone()) { EndPlace(One); } }
}

void UGloamTells::Forget()
{
	for (FSkillCount& One : Skills) { One.Spell = EGloamSpell::None; One.Struck.Reset(); }
	for (FPlaceCount& One : Places) { One.Id = FName(); One.Struck.Reset(); }
}

void UGloamTells::BeginSkill(EGloamSpell Spell)
{
	if (Spell == EGloamSpell::None) { return; }
	FSkillCount* Free = nullptr;
	FSkillCount* Oldest = &Skills[0];
	for (FSkillCount& One : Skills)
	{
		if (One.Spell == Spell) { EndSkill(One); }
		if (One.Spell == EGloamSpell::None) { Free = &One; }
		else if (One.Age > Oldest->Age) { Oldest = &One; }
	}
	if (!Free)
	{
		EndSkill(*Oldest);
		Free = Oldest;
	}
	Free->Spell = Spell;
	Free->Age = 0.f;
	Free->Struck.Reset();
}

void UGloamTells::DropSkill(EGloamSpell Spell)
{
	for (FSkillCount& One : Skills) { if (One.Spell == Spell) { One.Spell = EGloamSpell::None; One.Struck.Reset(); } }
}

void UGloamTells::AddStruck(EGloamSpell Spell, AGloamCreature* Victim)
{
	if (Spell == EGloamSpell::None) { return; }
	for (FSkillCount& One : Skills) { if (One.Spell == Spell) { GloamTellLocal::AddOnce(One.Struck, Victim); return; } }
}

void UGloamTells::BeginPlace(FName Id, const FVector& At, float Seconds, int32 Group, bool bHandle)
{
	FPlaceCount* Free = nullptr;
	FPlaceCount* Next = &Places[0];                 // the one that would end first
	for (FPlaceCount& One : Places)
	{
		if (!One.Id.IsNone() && FVector::DistSquared2D(One.At, At) < FMath::Square(GloamTellLocal::SamePlace)) { EndPlace(One); }
		if (One.Id.IsNone()) { Free = &One; }
		else if (One.Left < Next->Left) { Next = &One; }
	}
	if (!Free)
	{
		EndPlace(*Next);
		Free = Next;
	}
	Free->Id = Id;
	Free->At = At;
	Free->Left = Seconds;
	Free->Group = Group;
	Free->bHandle = bHandle;
	Free->Struck.Reset();
}

void UGloamTells::DropPlace(const FVector& At)
{
	for (FPlaceCount& One : Places)
	{
		if (!One.Id.IsNone() && FVector::DistSquared2D(One.At, At) < FMath::Square(GloamTellLocal::SamePlace)) { One.Id = FName(); One.Struck.Reset(); }
	}
}

bool UGloamTells::IsPlaceOpen(const FVector& At) const
{
	for (const FPlaceCount& One : Places)
	{
		if (!One.Id.IsNone() && FVector::DistSquared2D(One.At, At) < FMath::Square(GloamTellLocal::SamePlace)) { return true; }
	}
	return false;
}

void UGloamTells::AddPlaceStruck(const FVector& At, int32 Group, AGloamCreature* Victim)
{
	for (FPlaceCount& One : Places)
	{
		if (One.Id.IsNone()) { continue; }
		const bool bSame = FVector::DistSquared2D(One.At, At) < FMath::Square(GloamTellLocal::SamePlace);
		if (bSame || (One.bHandle && Group != INDEX_NONE && One.Group == Group)) { GloamTellLocal::AddOnce(One.Struck, Victim); }
	}
}

// ---------------------------------------------------------------- From the game mode

void GloamTell::Leaving(const UObject* WorldContext)
{
	UGloamTells* All = UGloamTells::Get(WorldContext);
	if (!All) { return; }
	All->Flush();
	All->LeftBelow = 0;
	for (TActorIterator<AGloamPickup> It(All->GetWorld()); It; ++It)
	{
		if (IsValid(*It)) { ++All->LeftBelow; }
	}
}

void GloamTell::Arrived(const UObject* WorldContext, const FGloamFloorInfo& Info)
{
	UGloamTells* All = UGloamTells::Get(WorldContext);
	if (All)
	{
		All->Forget();
		All->BossBlows = 0;
	}
	if (FGloamExtrasHand::IsInside(WorldContext))
	{
		// A side delve is no new floor: errands lay nothing down in it, the book counts no visit, and no parts or beasts are dealt.
		// Only the friend comes along, and the errands let go of what stands on the floor above.
		if (UGloamErrands* Errands = UGloamErrands::Get(WorldContext)) { Errands->StepAside(); }
		if (UGloamCompanionKeeper* Friends = UGloamCompanionKeeper::Get(WorldContext)) { Friends->StepAside(); }
		return;
	}
	if (Info.bPractice) { return; }                         // neither the harbour nor a floor: nobody has to know
	if (Info.IsMooring()) { GloamDeeds::Tell(WorldContext, EGloamDeed::HarbourEntered, All ? All->LeftBelow : 0); }
	else { GloamDeeds::Tell(WorldContext, EGloamDeed::FloorEntered, Info.Floor); }
}

void GloamTell::FloorDone(const UObject* WorldContext, const FGloamFloorInfo& Info, const FGloamHeroSave& Hero)
{
	GloamDeeds::Tell(WorldContext, EGloamDeed::FloorDone, Info.Floor);
	if (!Info.bBossFloor) { return; }
	FGloamDeed Deed;
	Deed.What = EGloamDeed::StretchDone;
	Deed.Count = FMath::Max(1, (Info.Floor + GloamConst::BossEvery - 1) / GloamConst::BossEvery);
	Deed.Road = GloamChart::EndedRoad(Hero, Info.Floor);         // None: it is an old boss, met again without a road
	GloamDeeds::Tell(WorldContext, Deed);
}

void GloamTell::FoeFell(const AGloamFoe& Foe, EGloamSpell Last, bool bBeast)
{
	FGloamDeed Deed = GloamTellLocal::DeedAt(EGloamDeed::FoeFell, Foe.GetActorLocation());
	Deed.Foe = Foe.GetKind();
	Deed.Skill = Last;
	Deed.bElite = Foe.IsElite();
	Deed.bLeader = UGloamPacks::IsLeader(Foe);
	GloamDeeds::Tell(&Foe, Deed);
	// Felled while it stood open: that is what the companions call a finishing move.
	const UGloamGuard* Guard = UGloamGuard::Get(&Foe);
	if (const FGloamStaggerBar* Bar = Guard ? Guard->BarOf(Foe) : nullptr; Bar && Bar->IsOpen())
	{
		Deed.What = EGloamDeed::FinishingMove;
		GloamDeeds::Tell(&Foe, Deed);
	}
	if (!bBeast) { return; }
	Deed.What = EGloamDeed::BeastFelled;
	GloamDeeds::Tell(&Foe, Deed);
}

void GloamTell::BossWoke(const UObject* WorldContext)
{
	if (UGloamTells* All = UGloamTells::Get(WorldContext)) { All->BossBlows = 0; }
}

void GloamTell::BossFell(const AGloamFoe& Foe)
{
	const UGloamTells* All = UGloamTells::Get(&Foe);
	const AGloamWizard* Hero = AGloamWizard::Find(&Foe);
	FGloamDeed Deed = GloamTellLocal::DeedAt(EGloamDeed::BossFell, Foe.GetActorLocation(), All ? All->BossBlows : 0);
	Deed.Foe = Foe.GetKind();
	Deed.bElite = Foe.IsElite();
	Deed.Amount = Hero ? FMath::Clamp(Hero->GetHealth() / FMath::Max(Hero->GetMaxHealth(), 1.f), 0.f, 1.f) : 0.f;
	GloamDeeds::Tell(&Foe, Deed);
}

// ---------------------------------------------------------------- From the hero

void GloamTell::HeroHurt(const AGloamWizard& Hero, float Share, bool bBlow)
{
	if (Share <= 0.f) { return; }
	if (UGloamTells* All = bBlow ? UGloamTells::Get(&Hero) : nullptr) { ++All->BossBlows; }
	FGloamDeed Deed = GloamTellLocal::DeedAt(EGloamDeed::HarmTaken, Hero.GetActorLocation());
	Deed.Amount = FMath::Min(Share, 1.f);
	GloamDeeds::Tell(&Hero, Deed);
}

void GloamTell::SkillBegan(const UObject* WorldContext, EGloamSpell Spell)
{
	if (UGloamTells* All = UGloamTells::Get(WorldContext)) { All->BeginSkill(Spell); }
}

void GloamTell::SkillFailed(const UObject* WorldContext, EGloamSpell Spell)
{
	if (UGloamTells* All = UGloamTells::Get(WorldContext)) { All->DropSkill(Spell); }
}

void GloamTell::SkillStruck(const UObject* WorldContext, EGloamSpell Spell, AGloamCreature* Victim)
{
	if (UGloamTells* All = UGloamTells::Get(WorldContext)) { All->AddStruck(Spell, Victim); }
}

// ---------------------------------------------------------------- From the rooms

void GloamTell::Reaction(const UObject* WorldContext, FName Id, const FVector& At, int32 Reached)
{
	FGloamDeed Deed = GloamTellLocal::DeedAt(EGloamDeed::Reaction, At, Reached);
	Deed.Id = Id;
	GloamDeeds::Tell(WorldContext, Deed);
}

void GloamTell::PlaceBegan(const UObject* WorldContext, const FGloamWork& Work)
{
	UGloamTells* All = Work.Kind != EGloamWork::ArenaSpot ? UGloamTells::Get(WorldContext) : nullptr;
	if (All) { All->BeginPlace(FName(GloamSetPieces::WorkName(Work.Kind)), Work.At, GloamTellLocal::SecondsOf(Work.Kind), Work.Group, GloamSetPieces::IsUsed(Work.Kind)); }
}

void GloamTell::PlaceNotByHero(const UObject* WorldContext, const FGloamWork& Work)
{
	if (UGloamTells* All = UGloamTells::Get(WorldContext)) { All->DropPlace(Work.At); }
}

void GloamTell::PlaceStruck(const UObject* WorldContext, const FGloamWork& Work, TConstArrayView<AGloamCreature*> Foes)
{
	UGloamTells* All = Foes.Num() > 0 ? UGloamTells::Get(WorldContext) : nullptr;
	if (!All) { return; }
	for (AGloamCreature* Each : Foes) { All->AddPlaceStruck(Work.At, Work.Group, Each); }
}

void GloamTell::PlaceCaught(const UObject* WorldContext, const FGloamWork& Work, AGloamCreature* Foe)
{
	UGloamTells* All = UGloamTells::Get(WorldContext);
	if (!All) { return; }
	if (!All->IsPlaceOpen(Work.At)) { PlaceBegan(WorldContext, Work); }
	All->AddPlaceStruck(Work.At, Work.Group, Foe);
}

// Shops, chests and shrines are no pieces of a room; a chest and a shrine have their own deeds.
void GloamTell::Used(const AGloamUsable& Thing, EGloamUsable What)
{
	const TCHAR* Name = nullptr;
	switch (What)
	{
	case EGloamUsable::WispLantern: Name = TEXT("WispLantern"); break;
	case EGloamUsable::VaultLever:  Name = TEXT("VaultLever"); break;
	case EGloamUsable::ChoirBell:   Name = TEXT("ChoirBell"); break;
	case EGloamUsable::TallMirror:  Name = TEXT("TallMirror"); break;
	case EGloamUsable::ChartMark:   Name = TEXT("ChartMark"); break;
	default: return;
	}
	FGloamDeed Deed = GloamTellLocal::DeedAt(EGloamDeed::PlaceUsed, Thing.GetActorLocation(), 0);
	Deed.Id = FName(Name);
	GloamDeeds::Tell(&Thing, Deed);
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamTellConsole
{
	const TCHAR* const Names[] = { TEXT("FoeFell"), TEXT("BossFell"), TEXT("Reaction"), TEXT("SecretFound"), TEXT("ChestOpened"), TEXT("ShrineUsed"),
		TEXT("ThingSmashed"), TEXT("BeastFelled"), TEXT("PlaceUsed"), TEXT("FinishingMove"), TEXT("LateDodge"), TEXT("Dodge"), TEXT("HarmTaken"), TEXT("TonicDrunk"),
		TEXT("FloorEntered"), TEXT("FloorDone"), TEXT("StretchDone"), TEXT("HarbourEntered"), TEXT("SkillUsed"), TEXT("ErrandEnded"), TEXT("ItemImproved"),
		TEXT("PartFound"), TEXT("FriendDown"), TEXT("FriendUp"), TEXT("AnimalPetted"), TEXT("HeroFell") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamDeed::Count), "One name for each deed");

	FDelegateHandle Watching;
	int32 Told[static_cast<int32>(EGloamDeed::Count)] = {};

	void Heard(const UWorld* World, const FGloamDeed& Deed)
	{
		const int32 Index = static_cast<int32>(Deed.What);
		if (Index >= static_cast<int32>(EGloamDeed::Count)) { return; }
		++Told[Index];
		UE_LOG(LogGloam, Display, TEXT("DEED %s: count %d, amount %.2f, foe %d, skill %s, road %d, id %s%s%s"), Names[Index], Deed.Count, Deed.Amount,
			static_cast<int32>(Deed.Foe), *StaticEnum<EGloamSpell>()->GetNameStringByValue(static_cast<int64>(Deed.Skill)), static_cast<int32>(Deed.Road),
			*Deed.Id.ToString(), Deed.bLeader ? TEXT(", leader") : TEXT(""), Deed.bElite ? TEXT(", elite") : TEXT(""));
	}

	void Watch(const TArray<FString>& Args, UWorld* World)
	{
		const bool bOn = Args.Num() == 0 || FCString::Atoi(*Args[0]) != 0;
		if (bOn && !Watching.IsValid())
		{
			for (int32& Each : Told) { Each = 0; }
			Watching = GloamDeeds::OnDeed().AddStatic(&Heard);
		}
		else if (!bOn && Watching.IsValid())
		{
			GloamDeeds::OnDeed().Remove(Watching);
			Watching.Reset();
		}
		UE_LOG(LogGloam, Display, TEXT("Deeds are %s"), Watching.IsValid() ? TEXT("written into the log") : TEXT("no longer written"));
	}

	void Sums(const TArray<FString>& Args, UWorld* World)
	{
		FString Line;
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			if (Told[Index] > 0) { Line += FString::Printf(TEXT(" %s %d,"), Names[Index], Told[Index]); }
		}
		UE_LOG(LogGloam, Display, TEXT("Deeds told since Gloam.Deeds.Watch 1:%s"), Line.IsEmpty() ? TEXT(" none") : *Line);
	}

	FAutoConsoleCommandWithWorldAndArgs WatchCommand(TEXT("Gloam.Deeds.Watch"), TEXT("Gloam.Deeds.Watch 1: every deed the game tells goes into the log; 0 ends it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Watch));
	FAutoConsoleCommandWithWorldAndArgs SumsCommand(TEXT("Gloam.Deeds.Sums"), TEXT("How many deeds of each kind were told since the watch began"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Sums));
}
#endif
