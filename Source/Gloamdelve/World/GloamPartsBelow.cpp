#include "World/GloamPartsBelow.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPickup.h"
#include "GloamWizard.h"
#include "HAL/IConsoleManager.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"

namespace GloamPartsBelowLocal
{
	constexpr float FromBrokenChance = 0.10f;
	constexpr int32 TokensOfRegionBoss = 3;                 // whose token is a region's part
	constexpr int32 MostNews = 3;

	// Foes that others have called in leave nothing, or a hero could stand and wait for more of them.
	bool LeavesNothing(const AGloamGameMode& Mode, const FGloamDeed& Deed)
	{
		for (const TWeakObjectPtr<AGloamFoe>& Weak : Mode.GetFoes())
		{
			const AGloamFoe* Foe = Weak.Get();
			if (Foe && Foe->GetKind() == Deed.Foe && !Foe->IsUp() && Foe->GetActorLocation().Equals(Deed.At, 1.0)) { return Foe->GetSpawn().bNoRewards; }
		}
		return false;
	}
}

// ---------------------------------------------------------------- The share

int32 FGloamPartsShare::FromChest()
{
	const int32 Out = FMath::Min(Left, FMath::Max(2, FMath::DivideAndRoundUp(Left, 2)));
	Left -= Out;
	return Out;
}

int32 FGloamPartsShare::FromBroken(FRandomStream& Rng)
{
	if (Left <= 0 || Rng.FRand() >= GloamPartsBelowLocal::FromBrokenChance) { return 0; }
	--Left;
	return 1;
}

int32 FGloamPartsShare::FromBoss()
{
	const int32 Out = Left;
	Left = 0;
	return Out;
}

// ---------------------------------------------------------------- Listening

UGloamPartsBelow* UGloamPartsBelow::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamPartsBelow>() : nullptr;
}

bool UGloamPartsBelow::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UGloamPartsBelow::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Listening = GloamDeeds::OnDeed().AddUObject(this, &UGloamPartsBelow::Heard);
}

void UGloamPartsBelow::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(Listening);
	Super::Deinitialize();
}

TStatId UGloamPartsBelow::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamPartsBelow, STATGROUP_Tickables);
}

void UGloamPartsBelow::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	for (int32 Index = Latest.Num() - 1; Index >= 0; --Index)
	{
		Latest[Index].Age += DeltaTime;
		if (Latest[Index].Age >= NewsLife) { Latest.RemoveAt(Index); }
	}
}

void UGloamPartsBelow::NewFloor(const AGloamGameMode& Mode)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	Share.Left = Info.IsMooring() || Info.Floor < 1 ? 0 : GloamParts::RegionShare(Info.Seed, Info.Floor, Info.bBossFloor);
	Rng.Initialize(static_cast<int32>(HashCombine(GetTypeHash(Info.Seed), HashCombine(GetTypeHash(Info.Floor), 0x9A47u))));
	if (UGloamHarbour* Harbour = UGloamHarbour::Get(this)) { Harbour->RefreshLasting(); }       // the region has changed, and with it the book's Luck
}

void UGloamPartsBelow::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	if (World != GetWorld()) { return; }
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Mode) { return; }
	const EGloamPart OfHere = GloamParts::OfRegion(Mode->GetFloorInfo().Biome);
	// Chests, rooms and crates do not say where they stood, but the hero has just touched them.
	const FVector Here = !Deed.At.IsNearlyZero() ? Deed.At : Wizard ? Wizard->GetActorLocation() : FVector::ZeroVector;

	switch (Deed.What)
	{
	case EGloamDeed::FloorEntered:
	case EGloamDeed::HarbourEntered:
		NewFloor(*Mode);
		break;
	case EGloamDeed::ChestOpened:  Drop(OfHere, Share.FromChest(), Here); break;
	case EGloamDeed::SecretFound:  Drop(OfHere, Share.FromSecret(), Here); break;
	case EGloamDeed::ThingSmashed: Drop(OfHere, Share.FromBroken(Rng), Here); break;
	case EGloamDeed::FoeFell:
		if (const EGloamPart Own = GloamParts::OfFoe(Deed.Foe); Own != EGloamPart::None && !GloamPartsBelowLocal::LeavesNothing(*Mode, Deed))
		{
			Drop(Own, GloamParts::FromFoe(Rng, Deed.bElite, Deed.bLeader, GloamChart::Of(Mode->GetFloorInfo().Road).Parts), Here);
		}
		break;
	case EGloamDeed::BossFell:
		if (const EGloamPart Token = GloamParts::OfBoss(Deed.Foe); Token != EGloamPart::None)
		{
			Drop(Token, GloamParts::GroupOf(Token) == GloamParts::EGroup::Region ? GloamPartsBelowLocal::TokensOfRegionBoss : 1, Here);
		}
		Drop(OfHere, Share.FromBoss(), Here);
		break;
	case EGloamDeed::PartFound:
		Note(Deed.Part, Deed.Count);
		break;
	default:
		break;
	}
}

void UGloamPartsBelow::Drop(EGloamPart Part, int32 Count, const FVector& At)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || Part == EGloamPart::None || Part >= EGloamPart::Count) { return; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector From(At.X, At.Y, FMath::Clamp(At.Z, 30.0, 120.0));
	// One heap for each two, four heaps at most: enough to see that it was more, and never a carpet.
	int32 Heaps = FMath::Clamp(FMath::DivideAndRoundUp(Count, 2), 0, 4);
	for (int32 Rest = Count; Heaps > 0; --Heaps)
	{
		const int32 Some = Heaps == 1 ? Rest : FMath::DivideAndRoundUp(Rest, Heaps);
		Rest -= Some;
		if (Some <= 0) { return; }
		if (AGloamPickup* Lies = GetWorld()->SpawnActor<AGloamPickup>(AGloamPickup::StaticClass(), From, FRotator::ZeroRotator, Params))
		{
			Lies->HoldPart(Part, Some, Mode->Scatter(At, 60.f, 150.f));
		}
	}
}

void UGloamPartsBelow::Note(EGloamPart Part, int32 Count)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || Part == EGloamPart::None || Count <= 0) { return; }
	FNews* Entry = Latest.FindByPredicate([Part](const FNews& Each) { return Each.Part == Part; });
	if (!Entry)
	{
		if (Latest.Num() >= GloamPartsBelowLocal::MostNews) { Latest.RemoveAt(0); }
		Entry = &Latest.AddDefaulted_GetRef();
		Entry->Part = Part;
		Entry->Icon = GloamParts::Icon(Part);
		Entry->Colour = GloamParts::Colour(Part);
	}
	Entry->Count += Count;
	Entry->Age = 0.f;
	Entry->Words = FString::Printf(TEXT("+%d %s (%d)"), Entry->Count, *GloamParts::Name(Part).ToString(), GloamParts::Have(Hero->Data(), Part));
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamPartsBelowLocal
{
	void DropSome(const TArray<FString>& Args, UWorld* World)
	{
		UGloamPartsBelow* Below = UGloamPartsBelow::Get(World);
		const AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Below || !Wizard) { return; }
		const int32 Count = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 20) : 3;
		const FVector At = Wizard->GetActorLocation() + FRotator(0.0, GloamConst::CameraYaw, 0.0).Vector() * 420.0;     // out of reach, so that it can be looked at
		for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
		{
			const EGloamPart Part = static_cast<EGloamPart>(Index);
			const bool bAll = Args.Num() == 0 || Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase);
			if (bAll || StaticEnum<EGloamPart>()->GetNameStringByValue(Index).Equals(Args[0], ESearchCase::IgnoreCase)) { Below->Drop(Part, bAll ? 1 : Count, At); }
		}
	}

	FAutoConsoleCommandWithWorldAndArgs DropCommand(TEXT("Gloam.Parts.Drop"), TEXT("Gloam.Parts.Drop <part|all> [count]: lets parts fall a few steps up the picture."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DropSome));
}
#endif
