#include "World/GloamBookAnimals.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamDeeds.h"
#include "World/GloamBookWatch.h"
#include "World/GloamHarbourRafts.h"
#include "World/GloamMooring.h"
#include "World/GloamRoads.h"
#include "World/GloamUsable.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamBookAnimals"

namespace GloamBookAnimalsLocal
{
	using GloamFieldBook::EAnimal;

	constexpr float PetReach = 135.f;
	constexpr double PressRoom = 260.0;                     // this far from anybody who wants to be talked to
	constexpr double Company = 380.0;                       // following: no further behind than this
	constexpr double MeetReach = 620.0;
	constexpr float RoundLong = 900.f;                      // cm that count as a round
	constexpr float PleasedFor = 6.f;

	struct FKind
	{
		const TCHAR* Mesh;
		float Pace;
		float RestLeast;
		float RestMost;
		float High;                                         // the moth does not walk
		float Hop;
	};

	const FKind& KindOf(EAnimal Which)
	{
		static const FKind Cat{ TEXT("SM_CritterCat"), 130.f, 5.f, 20.f, 0.f, 2.6f };
		static const FKind Gull{ TEXT("SM_CritterGull"), 95.f, 2.f, 7.f, 0.f, 5.f };
		static const FKind Crab{ TEXT("SM_CritterCrab"), 80.f, 1.5f, 5.f, 0.f, 1.2f };
		static const FKind Rat{ TEXT("SM_CritterRat"), 165.f, 1.f, 4.f, 0.f, 1.6f };
		static const FKind Moth{ TEXT("SM_CritterMoth"), 110.f, 1.f, 3.f, 120.f, 16.f };
		switch (Which)
		{
		case EAnimal::Gull: return Gull;
		case EAnimal::Crab: return Crab;
		case EAnimal::Rat:  return Rat;
		case EAnimal::Moth: return Moth;
		default:            return Cat;
		}
	}

	FText LineOf(EAnimal Which, int32 Turn)
	{
		static const FText Cats[] = { LOCTEXT("Cat1", "It allows it. You are not told for how long."), LOCTEXT("Cat2", "A noise like a small, contented boiler."), LOCTEXT("Cat3", "It looks past you, at something better.") };
		static const FText Gulls[] = { LOCTEXT("Gull1", "Warm, dry, and entirely without gratitude."), LOCTEXT("Gull2", "It counts your fingers afterward. So do you."), LOCTEXT("Gull3", "It pretends that this did not happen.") };
		static const FText Crabs[] = { LOCTEXT("Crab1", "Click. That was a yes."), LOCTEXT("Crab2", "One claw is raised. A greeting, or a price."), LOCTEXT("Crab3", "The shell is colder than you thought. The crab says the same of you.") };
		static const FText Rats[] = { LOCTEXT("Rat1", "It holds still, like somebody being measured for a coat."), LOCTEXT("Rat2", "Whiskers: all there. It checks."), LOCTEXT("Rat3", "It gives you a crumb. It is your crumb.") };
		static const FText Moths[] = { LOCTEXT("Moth1", "It weighs as much as a good idea."), LOCTEXT("Moth2", "For one breath you are a lamp."), LOCTEXT("Moth3", "Dust on your thumb. It shines a little.") };
		const int32 At = FMath::Abs(Turn) % 3;
		switch (Which)
		{
		case EAnimal::Gull: return Gulls[At];
		case EAnimal::Crab: return Crabs[At];
		case EAnimal::Rat:  return Rats[At];
		case EAnimal::Moth: return Moths[At];
		default:            return Cats[At];
		}
	}
}

AGloamBookAnimals::AGloamBookAnimals()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

void AGloamBookAnimals::Open(AGloamGameMode* InMode, AGloamMooring* InMooring)
{
	if (!InMode || !InMode->GetWorld()) { return; }
	if (AGloamBookAnimals* Made = InMode->GetWorld()->SpawnActor<AGloamBookAnimals>()) { Made->Fill(InMode, InMooring); }
}

bool AGloamBookAnimals::FindSpot(const FVector& Near, double Least, double Most, FVector& Out) const
{
	for (int32 Try = 0; Try < 10; ++Try)
	{
		const FVector Way = FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f).Vector();
		const FVector There = Near + Way * Dice.FRandRange(static_cast<float>(Least), static_cast<float>(Most));
		if (!FGloamBookHand::IsFree(*Mode, There, 40.f)) { continue; }
		// Straight there or not at all.
		if (FVector::DistSquared2D(Mode->ClampToFloor(Near, There), There) > FMath::Square(30.0)) { continue; }
		Out = FVector(There.X, There.Y, 0.0);
		return true;
	}
	return false;
}

void AGloamBookAnimals::AddPet(GloamFieldBook::EAnimal Which, const FVector& At, USceneComponent* Joint)
{
	using namespace GloamBookAnimalsLocal;
	FPet& One = Pets.AddDefaulted_GetRef();
	One.Which = Which;
	One.At = One.Goal = At;
	One.Joint = Joint;
	One.Rest = Dice.FRandRange(0.5f, 4.f);
	if (!Joint)
	{
		USceneComponent* Made = NewObject<USceneComponent>(this);
		Made->SetMobility(EComponentMobility::Movable);
		Made->SetupAttachment(Base);
		Made->SetRelativeLocation(At + FVector(0.0, 0.0, KindOf(Which).High));
		Made->RegisterComponent();
		UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
		Body->SetMobility(EComponentMobility::Movable);
		Body->SetupAttachment(Made);
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Body->RegisterComponent();
		if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, KindOf(Which).Mesh); }
		One.Joint = Made;
	}
	const GloamFieldBook::FEntry* Entry = GloamFieldBook::Find(GloamFieldBook::IdOf(Which));
	if (AGloamUsable* Hand = FGloamBookHand::Place(*Mode, At))
	{
		Hand->OnUsed.BindUObject(this, &AGloamBookAnimals::Pet, Pets.Num() - 1);
		Hand->SetVerb(FText::Format(LOCTEXT("VerbPet", "Pet: {0}"), Entry ? Entry->Name : LOCTEXT("Somebody", "somebody small")));
		Hand->SetReach(PetReach);
		Hand->SetReady(false);
		Pets.Last().Hand = Hand;
	}
}

void AGloamBookAnimals::Fill(AGloamGameMode* InMode, AGloamMooring* InMooring)
{
	using GloamFieldBook::EAnimal;
	Mode = InMode;
	Dice.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), 0x50657473u)));
	for (const FGloamFolkPlace& Each : GloamMooring::Folk()) { Busy.Add(Each.At); }
	Busy.Append({ GloamMooring::BellAt(), GloamMooring::StashAt(), GloamRoads::TableAt(), GloamHarbourRafts::BoardAt(), FVector::ZeroVector });
	for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index) { Busy.Add(GloamHarbourRafts::UseAt(static_cast<EGloamPlace>(Index))); }

	if (InMooring)
	{
		for (int32 Index = 0; Index < FMath::Min(2, InMooring->CatJoints.Num()); ++Index)
		{
			USceneComponent* Cat = InMooring->CatJoints[Index];
			if (Cat) { AddPet(Index == 0 ? EAnimal::CatOne : EAnimal::CatTwo, Cat->GetComponentLocation(), Cat); }
		}
	}
	struct FHome { EAnimal Which; FVector At; };
	const FHome Homes[] = { { EAnimal::Gull, FVector(-1150.0, 900.0, 0.0) }, { EAnimal::Crab, FVector(300.0, -1350.0, 0.0) },
		{ EAnimal::Rat, FVector(1150.0, 250.0, 0.0) }, { EAnimal::Moth, FVector(700.0, 700.0, 0.0) } };
	for (const FHome& Home : Homes)
	{
		FVector At;
		if (FGloamBookHand::FindFree(*Mode, Home.At, 45.f, At)) { AddPet(Home.Which, FVector(At.X, At.Y, 0.0), nullptr); }
	}
	AddLamps();
}

// A lamp for each goal that pays one. They stand round the deck in the colour of the goal.
void AGloamBookAnimals::AddLamps()
{
	using namespace GloamFieldBook;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (!Hero || !Assets) { return; }
	int32 Made = 0;
	for (int32 Which = 1; Which <= LampCount; ++Which)
	{
		if (!Owns(Hero->Data(), EReward::Lamp, Which)) { continue; }
		// Every lamp has a place of its own, so that a new one never moves an old one.
		FVector At = FVector::ZeroVector;
		bool bFound = false;
		for (int32 Try = 0; Try < 14 && !bFound; ++Try)
		{
			const float Angle = Which <= 9 ? 20.f + 40.f * (Which - 1) : 80.f * (Which - 10);
			const FVector Way = FRotator(0.f, Angle + (Try % 2 == 0 ? 1.f : -1.f) * 3.f * Try, 0.f).Vector();
			At = Way * (1420.0 - 70.0 * (Try / 2));
			bFound = FGloamBookHand::IsFree(*Mode, At, 95.f) && !Busy.ContainsByPredicate([&At](const FVector& Each) { return FVector::DistSquared2D(Each, At) < FMath::Square(260.0); });
		}
		if (!bFound) { UE_LOG(LogGloam, Log, TEXT("No room on the deck for the lamp of goal %d"), Which); continue; }

		USceneComponent* Seat = NewObject<USceneComponent>(this);
		Seat->SetupAttachment(Base);
		Seat->SetRelativeLocation(At);
		Seat->RegisterComponent();
		UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
		Body->SetupAttachment(Seat);
		Body->RegisterComponent();
		Assets->Dress(Body, TEXT("SM_LanternStand"));

		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(Base);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetCastShadows(false);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(16.f);
		Light->SetAttenuationRadius(560.f);
		Light->SetLightColor(RewardColour(EReward::Lamp, Which));
		Light->SetRelativeLocation(At + FVector(0.0, 0.0, 215.0));
		Light->RegisterComponent();

		UBoxComponent* Block = NewObject<UBoxComponent>(this);
		Block->SetupAttachment(Base);
		Block->SetRelativeLocation(At + FVector(0.0, 0.0, 110.0));
		Block->SetBoxExtent(FVector(22.0, 22.0, 110.0), false);
		Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Block->SetGenerateOverlapEvents(false);
		Block->RegisterComponent();
		FGloamBookHand::Stand(*Mode, At, 30.f);
		++Made;
	}
	if (Made > 0) { UE_LOG(LogGloam, Log, TEXT("%d lamps of goals burn at the harbor"), Made); }
}

void AGloamBookAnimals::Pet(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamBookAnimalsLocal;
	if (!Pets.IsValidIndex(Index)) { return; }
	FPet& One = Pets[Index];
	if (One.Pleased > 0.f) { return; }
	One.Pleased = PleasedFor;
	One.Rest = FMath::Max(One.Rest, 2.2f);
	One.Goal = One.At;
	const FVector At = One.At + FVector(0.0, 0.0, KindOf(One.Which).High + 35.0);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 9, 90.f, 0.7f, 0.9f, FLinearColor(1.f, 0.82f, 0.5f));
		if (One.Which == EAnimal::Gull) { Fx->Cue(EGloamCue::GullCry, At, 1.35f); }
		else { Fx->Cue(EGloamCue::PageRustle, At, One.Which == EAnimal::Crab ? 1.5f : 0.8f); }
	}
	LastLine = LastLine == INDEX_NONE ? Dice.RandRange(0, 2) : LastLine + 1;
	const GloamFieldBook::FEntry* Entry = GloamFieldBook::Find(GloamFieldBook::IdOf(One.Which));
	if (UGloamUi* Ui = Entry ? UGloamUi::Get(this) : nullptr) { Ui->Caption(Entry->Name, LineOf(One.Which, LastLine)); }
	FGloamDeed Deed;
	Deed.What = EGloamDeed::AnimalPetted;
	Deed.At = One.At;
	Deed.Id = GloamFieldBook::IdOf(One.Which);
	GloamDeeds::Tell(this, Deed);
}

void AGloamBookAnimals::Walk(FPet& One, float DeltaTime)
{
	using namespace GloamBookAnimalsLocal;
	const FKind& Kind = KindOf(One.Which);
	USceneComponent* Joint = One.Joint.Get();
	if (!Joint) { return; }
	double Hop = 0.0;
	const FVector Off = FVector(One.Goal.X - One.At.X, One.Goal.Y - One.At.Y, 0.0);
	const double Far = Off.Size();
	const bool bFlies = One.Which == EAnimal::Moth;
	if (Far > 10.0)
	{
		const FVector Way = Off / Far;
		One.At += Way * FMath::Min(Far, static_cast<double>(Kind.Pace * DeltaTime));
		// A crab goes sideways and has never seen a reason to stop.
		const float Want = static_cast<float>(Way.Rotation().Yaw) + (One.Which == EAnimal::Crab ? 90.f : 0.f);
		One.Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(One.Yaw, Want), -360.f * DeltaTime, 360.f * DeltaTime);
		One.Step += DeltaTime * 13.f;
		Hop = FMath::Abs(FMath::Sin(One.Step)) * Kind.Hop;
	}
	else if ((One.Rest -= DeltaTime) <= 0.f)
	{
		One.Rest = Dice.FRandRange(Kind.RestLeast, Kind.RestMost);
		FVector Next;
		if (FindSpot(One.At, 260.0, 760.0, Next)) { One.Goal = Next; }
	}
	if (bFlies) { One.Step += DeltaTime * 5.f; Hop = FMath::Sin(One.Step) * Kind.Hop; }
	Joint->SetRelativeLocationAndRotation(One.At + FVector(0.0, 0.0, Kind.High + Hop), FRotator(0.f, One.Yaw, bFlies ? 14.f * FMath::Sin(One.Step * 3.f) : 0.f));
}

void AGloamBookAnimals::Tick(float DeltaTime)
{
	using namespace GloamBookAnimalsLocal;
	Super::Tick(DeltaTime);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Hero || !Mode->IsFloorReady()) { return; }
	const FVector Here = Hero->GetActorLocation();
	for (FPet& One : Pets)
	{
		const FVector Before = One.At;
		if (One.Which == EAnimal::CatOne || One.Which == EAnimal::CatTwo)
		{
			// The Mooring walks the cats.
			if (const USceneComponent* Joint = One.Joint.Get()) { One.At = Joint->GetComponentLocation(); One.At.Z = 0.0; }
		}
		else { Walk(One, DeltaTime); }
		One.Pleased = FMath::Max(0.f, One.Pleased - DeltaTime);

		const double Far = FVector::Dist2D(One.At, Here);
		if (!One.bMet && Far < MeetReach)
		{
			One.bMet = true;
			if (UGloamBookWatch* Watch = UGloamBookWatch::Get(this)) { Watch->NotePage(GloamFieldBook::IdOf(One.Which), 0); }
		}
		const float Went = static_cast<float>(FVector::Dist2D(Before, One.At));
		if (!One.bFollowed && Went > 0.f && Went < 60.f && Far < Company && (One.Walked += Went) >= RoundLong)
		{
			One.bFollowed = true;
			if (UGloamBookWatch* Watch = UGloamBookWatch::Get(this)) { Watch->NotePage(GloamFieldBook::IdOf(One.Which), 0, 1); }
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Star, One.At + FVector(0.0, 0.0, KindOf(One.Which).High + 40.0), FVector::UpVector, 12, 130.f, 0.7f, 1.f, FLinearColor(1.f, 0.8f, 0.45f)); }
		}
		if (AGloamUsable* Hand = One.Hand.Get())
		{
			Hand->SetActorLocation(FVector(One.At.X, One.At.Y, 0.0));
			bool bRoom = One.Pleased <= 0.f;
			for (int32 Index = 0; Index < Busy.Num() && bRoom; ++Index) { bRoom = FVector::DistSquared2D(Busy[Index], One.At) > FMath::Square(PressRoom); }
			Hand->SetReady(bRoom);
		}
	}
}

bool AGloamBookAnimals::PlaceOf(GloamFieldBook::EAnimal Which, FVector& Out) const
{
	for (const FPet& One : Pets) { if (One.Which == Which) { Out = One.At; return true; } }
	return false;
}

void AGloamBookAnimals::PetNow(GloamFieldBook::EAnimal Which)
{
	for (int32 Index = 0; Index < Pets.Num(); ++Index) { if (Pets[Index].Which == Which) { Pet(nullptr, nullptr, Index); return; } }
}

// ---------------------------------------------------------------- Console

namespace GloamBookAnimalsLocal
{
	void RunPet(const TArray<FString>& Args, UWorld* World)
	{
		static const TCHAR* const Names[] = { TEXT("CatOne"), TEXT("CatTwo"), TEXT("Gull"), TEXT("Crab"), TEXT("Rat"), TEXT("Moth") };
		static_assert(UE_ARRAY_COUNT(Names) == GloamFieldBook::AnimalCount);
		int32 Which = INDEX_NONE;
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names) && Args.Num() > 0; ++Index) { if (Args[0].Equals(Names[Index], ESearchCase::IgnoreCase)) { Which = Index; } }
		if (Which == INDEX_NONE) { UE_LOG(LogGloam, Display, TEXT("Gloam.FieldBook.Pet CatOne, CatTwo, Gull, Crab, Rat or Moth: walks up to it and pets it. At the harbour")); return; }
		AGloamWizard* Hero = AGloamWizard::Find(World);
		for (TActorIterator<AGloamBookAnimals> It(World); It && Hero; ++It)
		{
			FVector At;
			if (!It->PlaceOf(static_cast<EAnimal>(Which), At)) { continue; }
			FVector Beside;
			const AGloamGameMode* Mode = AGloamGameMode::Get(World);
			if (Mode && FGloamBookHand::FindFree(*Mode, At + FVector(-90.0, -90.0, 0.0), 45.f, Beside)) { Hero->TeleportTo(FVector(Beside.X, Beside.Y, Hero->GetActorLocation().Z), (At - Beside).Rotation(), false, true); }
			It->PetNow(static_cast<EAnimal>(Which));
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("No animals here. Gloam.Mooring goes to the harbour"));
	}

	FAutoConsoleCommandWithWorldAndArgs PetCommand(TEXT("Gloam.FieldBook.Pet"), TEXT("Puts the hero beside an animal of the harbor and pets it"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPet));
}

#undef LOCTEXT_NAMESPACE
