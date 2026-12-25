#include "GloamMooring.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamFolkOfMooring.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Rules/GloamFirsts.h"
#include "World/GloamRoads.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "World/GloamErrandsBelow.h"

#define LOCTEXT_NAMESPACE "GloamMooring"

namespace GloamMooringLocal
{
	constexpr float Hear = 430.f;               // people speak up when the hero comes this near
	constexpr float WaterZ = -42.f;
	constexpr int32 MostFellows = 3;
	constexpr float FishFlight = 0.95f;

	void Put(FGloamSetPlan& Out, const TCHAR* Mesh, double X, double Y, float Yaw, const FVector& Size, bool bSolid = true, const FVector& Scale = FVector::OneVector, double Z = 0.0, bool bHangs = false)
	{
		FGloamSetThing& One = Out.Things.AddDefaulted_GetRef();
		One.Mesh = FName(Mesh);
		One.At = FVector(X, Y, Z);
		One.Yaw = Yaw;
		One.Scale = Scale;
		One.Size = Size * Scale;
		One.bSolid = bSolid;
		One.bHangs = bHangs;
	}

	void Light(FGloamSetPlan& Out, double X, double Y, double Z, float Candela, float Radius)
	{
		Out.Glows.Add({ FVector(X, Y, Z), Candela, Radius });
	}

	// Where the cats like to be.
	const FVector CatSpots[] =
	{
		FVector(250.0, -330.0, 0.0), FVector(-330.0, 260.0, 0.0), FVector(1380.0, -330.0, 0.0), FVector(-820.0, 1320.0, 0.0),
		FVector(-1300.0, -500.0, 0.0), FVector(700.0, -1250.0, 0.0), FVector(980.0, 760.0, 0.0), FVector(-1500.0, -1500.0, 0.0),
	};
}

// The fire is in the middle of the world. +X and +Y lie away from the camera: everybody works there, with the water behind.
void GloamMooring::Plan(const FGloamFloorInfo& Facts, FGloamSetPlan& Out)
{
	using namespace GloamMooringLocal;
	Put(Out, TEXT("SM_Moor_FirePit"), 0.0, 0.0, 20.f, FVector(170.0, 170.0, 50.0));
	for (const FTransform& Seat : Seats())
	{
		Put(Out, TEXT("SM_Moor_Seat"), Seat.GetLocation().X, Seat.GetLocation().Y, static_cast<float>(Seat.Rotator().Yaw), FVector(60.0, 60.0, 46.0));
	}

	// Along the +X side: the forge, the lens bench, the charts.
	Put(Out, TEXT("SM_Moor_Forge"), 1655.0, -600.0, 180.f, FVector(200.0, 260.0, 240.0));
	Put(Out, TEXT("SM_Moor_Barrels"), 1690.0, -860.0, 40.f, FVector(160.0, 160.0, 120.0), true, FVector(0.8));
	Put(Out, TEXT("SM_Moor_LensBench"), 1700.0, 240.0, 180.f, FVector(120.0, 220.0, 150.0));
	Put(Out, TEXT("SM_Moor_ChartTable"), 1680.0, 1060.0, 180.f, FVector(160.0, 240.0, 110.0));

	// Along the +Y side: the stall, the gramophone, the stash. The chest itself is placed by the actor.
	Put(Out, TEXT("SM_Moor_Stall"), -600.0, 1655.0, -90.f, FVector(220.0, 320.0, 270.0));
	Put(Out, TEXT("SM_Moor_Gramophone"), -290.0, 1715.0, -80.f, FVector(70.0, 90.0, 130.0));

	// The gantry stands over the bell, across the view. Its feet are to the left and right of it.
	const FVector Bell = BellAt();
	Put(Out, TEXT("SM_Moor_Gantry"), Bell.X, Bell.Y, -45.f, FVector(420.0, 120.0, 620.0), false);

	// Posts with lamps between them, above the heads of those who work there.
	const FVector Post(40.0, 40.0, 160.0);
	const FVector PostTall(1.0, 1.0, 2.2);
	for (const double Along : { -940.0, -140.0, 660.0 })
	{
		Put(Out, TEXT("SM_Moor_Post"), 1765.0, Along, 0.f, Post, false, PostTall);
		Put(Out, TEXT("SM_Moor_Post"), Along, 1765.0, 90.f, Post, false, PostTall);
	}
	int32 Strings = 0;
	for (const double Along : { -740.0, -340.0, 60.0, 460.0 })
	{
		Put(Out, TEXT("SM_Moor_LampString"), 1765.0, Along, 0.f, FVector(20.0, 400.0, 80.0), false, FVector::OneVector, 350.0, true);
		Put(Out, TEXT("SM_Moor_LampString"), Along, 1765.0, 90.f, FVector(20.0, 400.0, 80.0), false, FVector::OneVector, 350.0, true);
		if (Strings++ % 2 == 0)
		{
			Light(Out, 1700.0, Along + 200.0, 260.0, 17.f, 760.f);
			Light(Out, Along + 200.0, 1700.0, 260.0, 17.f, 760.f);
		}
	}
	Light(Out, 0.0, 0.0, 130.0, 60.f, 1300.f);
	Light(Out, 1490.0, -560.0, 130.0, 24.f, 620.f);
	Light(Out, Bell.X - 230.0, Bell.Y - 230.0, 240.0, 26.f, 900.f);
	Light(Out, -1560.0, -1560.0, 190.0, 18.f, 850.f);

	// Low things on the near side, so that nothing stands before the picture.
	Put(Out, TEXT("SM_Moor_Barrels"), -1690.0, 330.0, 0.f, FVector(160.0, 160.0, 120.0));
	Put(Out, TEXT("SM_Moor_Barrels"), 500.0, -1695.0, 70.f, FVector(160.0, 160.0, 120.0));
	Put(Out, TEXT("SM_Moor_Barrels"), -1130.0, -2090.0, 25.f, FVector(160.0, 160.0, 120.0));
	Put(Out, TEXT("SM_Moor_Nets"), -1660.0, 620.0, 15.f, FVector(200.0, 200.0, 60.0), false);
	Put(Out, TEXT("SM_Moor_Nets"), 180.0, -1660.0, 95.f, FVector(200.0, 200.0, 60.0), false);
	Put(Out, TEXT("SM_Moor_Nets"), -2050.0, -1130.0, 40.f, FVector(200.0, 200.0, 60.0), false);
	Put(Out, TEXT("SM_Moor_Post"), -2140.0, -2140.0, 0.f, Post, true);
	Put(Out, TEXT("SM_Moor_Post"), -1080.0, -1180.0, 0.f, Post, true);

	// The boat, alongside in the gap of the rail.
	const FVector Berth = Facts.CellToWorld(BoatCell);
	Put(Out, TEXT("SM_Moor_Boat"), Berth.X - 325.0, Berth.Y, 90.f, FVector(460.0, 180.0, 130.0), true, FVector::OneVector, -48.0);

	// Where they sleep: two huts on rafts of their own behind the rails.
	for (const double Along : { -200.0, 200.0 })
	{
		Put(Out, TEXT("SM_Moor_RaftWorn"), 2015.0, Along - 180.0, 0.f, FVector(400.0, 400.0, 30.0), false, FVector::OneVector, -6.0, true);
		Put(Out, TEXT("SM_Moor_RaftWorn"), Along + 40.0, 2015.0, 90.f, FVector(400.0, 400.0, 30.0), false, FVector::OneVector, -6.0, true);
	}
	Put(Out, TEXT("SM_Moor_Hut"), 2050.0, -180.0, 180.f, FVector(420.0, 460.0, 420.0), true, FVector::OneVector, -6.0);
	Put(Out, TEXT("SM_Moor_Hut"), 40.0, 2050.0, -90.f, FVector(420.0, 460.0, 420.0), true, FVector::OneVector, -6.0);
}

TArray<FGloamFolkPlace> GloamMooring::Folk()
{
	return
	{
		{ EGloamFolk::Orla,   FVector(1530.0, 1000.0, 0.0), 205.f },
		{ EGloamFolk::Bram,   FVector(1470.0, -560.0, 0.0), 190.f },
		{ EGloamFolk::Pell,   FVector(1560.0, 250.0, 0.0), 200.f },
		{ EGloamFolk::Marrow, FVector(-560.0, 1470.0, 0.0), 260.f },
		{ EGloamFolk::Tobit,  FVector(110.0, 1640.0, 0.0), 255.f },
	};
}

TArray<FTransform> GloamMooring::Seats()
{
	TArray<FTransform> Out;
	for (const double Angle : { 45.0, 100.0, -10.0, 155.0, -65.0 })
	{
		const FVector Way = FRotator(0.0, Angle, 0.0).Vector();
		Out.Add(FTransform(FRotator(0.0, Angle + 180.0, 0.0), Way * 245.0));
	}
	return Out;
}

FVector GloamMooring::BellAt() { return FVector(1200.0, 1200.0, 0.0); }
FVector GloamMooring::StashAt() { return FVector(330.0, 1700.0, 0.0); }

// ---------------------------------------------------------------- Life

AGloamMooring::AGloamMooring()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	Fire = CreateDefaultSubobject<USceneComponent>(TEXT("Fire"));
	Fire->SetupAttachment(Base);
	Fire->SetRelativeLocation(FVector(0.0, 0.0, 34.0));
}

UStaticMeshComponent* AGloamMooring::Animal(FName Mesh, USceneComponent*& OutJoint)
{
	OutJoint = NewObject<USceneComponent>(this);
	OutJoint->SetMobility(EComponentMobility::Movable);
	OutJoint->SetupAttachment(Base);
	OutJoint->RegisterComponent();
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetupAttachment(OutJoint);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->RegisterComponent();
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Part, Mesh); }
	return Part;
}

void AGloamMooring::Fill(AGloamGameMode* InMode, bool bFirstVisit)
{
	using namespace GloamMooringLocal;
	Mode = InMode;
	if (!Mode) { return; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const TArray<FGloamFolkPlace> Places = GloamMooring::Folk();
	for (int32 Index = 0; Index < Places.Num(); ++Index)
	{
		const FGloamFolkPlace& Place = Places[Index];
		AGloamMooringPerson* Person = GetWorld()->SpawnActor<AGloamMooringPerson>(AGloamMooringPerson::StaticClass(), Place.At + FVector(0.0, 0.0, 90.0), FRotator(0.f, Place.Yaw, 0.f), Params);
		People.Add(Person);
		Greeted.Add(false);
		if (Person) { Person->BeFolk(Place.Who); }
		if (AGloamUsable* Talk = Mode->PlaceUsable(EGloamUsable::Folk, Place.At))
		{
			Talk->OnUsed.BindUObject(this, &AGloamMooring::OnFolk, Index);
			Talk->SetVerb(FText::Format(Place.Who == EGloamFolk::Marrow ? LOCTEXT("VerbTrade", "Trade with {0}") : LOCTEXT("VerbTalkTo", "Talk to {0}"), GloamRules::FolkName(Place.Who)));
		}
		Mode->Flow.AddDisc(Place.At, 36.f);
	}
	if (AGloamUsable* Bell = Mode->PlaceUsable(EGloamUsable::MooringBell, GloamMooring::BellAt()))
	{
		Bell->OnUsed.BindUObject(this, &AGloamMooring::OnBell);
		Bell->SetReach(330.f);
	}
	if (AGloamUsable* Table = Mode->PlaceUsable(EGloamUsable::Folk, GloamRoads::TableAt())) 
	{
		GloamRoads::DressTable(*Mode, *Table);
		if (!GloamFirsts::IsHere(this, EGloamFirst::Chart)) { Table->SetReady(false); }
	}
	// The fire itself: whoever sits down there chooses a second calling. The fellows on their seats are nearer when one stands by them.
	if (AGloamUsable* Hearth = Mode->PlaceUsable(EGloamUsable::Folk, FVector::ZeroVector))
	{
		Hearth->OnUsed.BindUObject(this, &AGloamMooring::OnFire);
		Hearth->SetVerb(LOCTEXT("VerbFire", "Sit by the fire"));
		Hearth->SetReach(215.f);
	}
	if (AGloamUsable* Stash = Mode->PlaceUsable(EGloamUsable::Stash, GloamMooring::StashAt()))
	{
		Stash->OnUsed.BindUObject(this, &AGloamMooring::OnStash);
		Stash->SetActorRotation(FRotator(0.f, -90.f, 0.f));
		Chest = Stash;
	}

	// The player's other heroes sit by the fire.
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	const UGloamHero* Hero = Game ? Game->GetHero() : nullptr;
	const TArray<FTransform> Seats = GloamMooring::Seats();
	if (Game && Hero)
	{
		for (const FGloamHeroSummary& Other : Game->ListHeroes())
		{
			if (Fellows.Num() >= MostFellows) { break; }
			if (Other.bDamaged || Other.Id == Hero->Data().Id) { continue; }
			const int32 Index = Fellows.Num();
			const FTransform& Seat = Seats[Index];
			AGloamMooringPerson* Person = GetWorld()->SpawnActor<AGloamMooringPerson>(AGloamMooringPerson::StaticClass(), Seat.GetLocation() + FVector(0.0, 0.0, 90.0), Seat.Rotator(), Params);
			if (!Person) { continue; }
			Person->BeHero(Other);
			Fellows.Add(Person);
			if (AGloamUsable* Talk = Mode->PlaceUsable(EGloamUsable::Folk, Seat.GetLocation()))
			{
				Talk->OnUsed.BindUObject(this, &AGloamMooring::OnFellow, Index);
				Talk->SetVerb(FText::Format(LOCTEXT("VerbGreet", "Greet {0}"), Person->GetFullName()));
				Talk->SetReach(190.f);
			}
		}
	}

	for (int32 Index = 0; Index < 2; ++Index)
	{
		USceneComponent* Joint = nullptr;
		Animal(TEXT("SM_CritterCat"), Joint);
		CatJoints.Add(Joint);
		FCat& Cat = Cats.AddDefaulted_GetRef();
		Cat.At = Cat.Goal = CatSpots[Index * 2];
		Cat.Yaw = 200.f + 70.f * Index;
		Cat.Rest = 5.f + 6.f * Index;
		Joint->SetRelativeLocationAndRotation(Cat.At, FRotator(0.f, Cat.Yaw, 0.f));
	}
	for (int32 Index = 0; Index < 4; ++Index)
	{
		USceneComponent* Joint = nullptr;
		if (UStaticMeshComponent* Part = Animal(TEXT("SM_CritterGull"), Joint)) { Part->SetCastShadow(false); }
		GullJoints.Add(Joint);
		Gulls.Add({ 1500.0 + 420.0 * Index, 430.0 + 90.0 * Index, 1.7 * Index, (Index % 2 == 0 ? 1.0 : -1.0) * (0.30 - 0.04 * Index) });
	}
	USceneComponent* Joint = nullptr;
	Animal(TEXT("SM_CritterFish"), Joint);
	Joint->SetVisibility(false, true);
	FishJoint = Joint;

	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Trail(EGloamMote::Ember, Fire, 16.f, 1.1f, FLinearColor(1.f, 0.55f, 0.2f));
		Fx->Trail(EGloamMote::Smoke, Fire, 3.f, 1.5f, FLinearColor(0.25f, 0.24f, 0.24f));
	}
	if (bFirstVisit) { WelcomeStep = 0; WelcomeClock = 1.6f; }
	TalkClock = bFirstVisit ? 2.f : 1.2f;
}

AGloamMooringPerson* AGloamMooring::PersonOf(EGloamFolk Who) const
{
	for (const TObjectPtr<AGloamMooringPerson>& One : People) { if (One && One->GetWho() == Who) { return One; } }
	return nullptr;
}

void AGloamMooring::Say(AGloamMooringPerson* Person, const FText& Line)
{
	if (!Person || Line.IsEmpty()) { return; }
	const float Seconds = FMath::Clamp(1.2f + 0.035f * Line.ToString().Len(), 1.6f, 5.f);
	Person->Speak(Seconds);
	TalkClock = Seconds + 2.5f;
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Caption(Person->GetFullName(), Line); }
}

void AGloamMooring::Greet(EGloamFolk Who)
{
	if (AGloamMooringPerson* Person = Mode ? PersonOf(Who) : nullptr) { Say(Person, Mode->NextFolkLine(Who)); }
}

void AGloamMooring::GreetAll(float Seconds)
{
	ParadeEvery = FMath::Max(1.f, Seconds);
	ParadeClock = 0.f;
	ParadeAt = 0;
}

void AGloamMooring::Open(EGloamScreen Screen)
{
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->OpenScreen(Screen); }
}

void AGloamMooring::OnFolk(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	if (!People.IsValidIndex(Index) || !People[Index]) { return; }
	const EGloamFolk Who = People[Index]->GetWho();
	if (Greeted.IsValidIndex(Index)) { Greeted[Index] = true; }
	WelcomeStep = INDEX_NONE;                   // who asks something has heard enough of the welcome
	Greet(Who);
	// In the first hours not all of them have work for him yet: they only say a word.
	if ((Who == EGloamFolk::Orla && !GloamFirsts::IsHere(this, EGloamFirst::Contracts)) || (Who == EGloamFolk::Pell && !GloamFirsts::IsHere(this, EGloamFirst::LensBench))) { return; }
	if (UGloamErrands* Errands = UGloamErrands::Get(this))
	{
		Errands->Visit(Who);
		if (Errands->HasPage(Who) || (Who == EGloamFolk::Tobit && GloamFirsts::IsHere(this, EGloamFirst::Errands))) { Open(EGloamScreen::Errand); return; }      // their own page is one press further
	}
	switch (Who)
	{
	case EGloamFolk::Orla:   Open(EGloamScreen::Contracts); break;
	case EGloamFolk::Bram:   Open(EGloamScreen::Bench); break;
	case EGloamFolk::Pell:   Open(EGloamScreen::LensGrinder); break;
	case EGloamFolk::Marrow: Open(EGloamScreen::Trader); break;
	default: break;                             // Tobit only talks; the chest beside him opens by itself
	}
}

void AGloamMooring::OnFellow(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	if (Fellows.IsValidIndex(Index)) { Say(Fellows[Index], GloamFolkLines::ByTheFire(FMath::RandRange(0, 1000))); }
}

void AGloamMooring::OnBell(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Bell, Thing->GetActorLocation() + FVector(0.0, 0.0, 200.0), 0.7f); }
	Thing->Shudder(0.6f);
	WelcomeStep = INDEX_NONE;
	if (Mode && GloamRoads::AskAtBell(*Mode)) { return; }          // the chart first; it leads on to the bell
	Open(EGloamScreen::Bell);
}

void AGloamMooring::OnFire(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	WelcomeStep = INDEX_NONE;
	Open(EGloamScreen::Calling);
}

void AGloamMooring::OnStash(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::StashOpen, Thing->GetActorLocation()); }
	Thing->OpenLid();
	bChestOpen = true;
	Open(EGloamScreen::Stash);
}

void AGloamMooring::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	using namespace GloamMooringLocal;
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Hero || !Mode->IsFloorReady()) { return; }
	const UGloamUi* Ui = UGloamUi::Get(this);
	const bool bQuiet = !Ui || Ui->GetScreen() == EGloamScreen::None;
	if (bChestOpen && bQuiet)
	{
		bChestOpen = false;
		if (AGloamUsable* Lid = Chest.Get()) { Lid->ShutLid(); }
	}

	TalkClock -= DeltaTime;
	if (ParadeAt != INDEX_NONE)
	{
		if ((ParadeClock -= DeltaTime) <= 0.f)
		{
			ParadeClock = ParadeEvery;
			if (People.IsValidIndex(ParadeAt) && People[ParadeAt]) { Greet(People[ParadeAt]->GetWho()); }
			ParadeAt = People.IsValidIndex(ParadeAt + 1) ? ParadeAt + 1 : INDEX_NONE;
		}
	}
	else if (WelcomeStep != INDEX_NONE)
	{
		if (bQuiet && (WelcomeClock -= DeltaTime) <= 0.f)
		{
			const UGloamHero* Life = UGloamGameInstance::HeroOf(this);
			const FText Line = Life ? GloamFolkLines::Welcome(Life->Data(), WelcomeStep) : FText();
			if (Line.IsEmpty()) { WelcomeStep = INDEX_NONE; TalkClock = 3.f; }
			else
			{
				Say(PersonOf(EGloamFolk::Orla), Line);
				++WelcomeStep;
				WelcomeClock = 2.9f + 0.056f * Line.ToString().Len();
			}
		}
	}
	else if (TalkClock <= 0.f && bQuiet)
	{
		TalkClock = 0.25f;
		for (int32 Index = 0; Index < People.Num(); ++Index)
		{
			if (!People[Index] || Greeted[Index] || FVector::DistSquared2D(People[Index]->GetActorLocation(), Hero->GetActorLocation()) > FMath::Square(Hear)) { continue; }
			Greeted[Index] = true;
			Greet(People[Index]->GetWho());
			break;
		}
	}
	if ((HazeClock -= DeltaTime) <= 0.f)
	{
		HazeClock = 2.f;
		UGloamFx* Fx = FVector::DistSquared2D(Hero->GetActorLocation(), GetActorLocation()) < FMath::Square(1800.0) ? UGloamFx::Get(this) : nullptr;
		if (Fx) { Fx->Haze(GetActorLocation() + FVector(0.0, 0.0, 80.0), 160.f, 3.f); }
	}
	TickAnimals(DeltaTime, Hero);
}

void AGloamMooring::TickAnimals(float DeltaTime, const AGloamWizard* Hero)
{
	using namespace GloamMooringLocal;
	for (int32 Index = 0; Index < Cats.Num(); ++Index)
	{
		FCat& Cat = Cats[Index];
		USceneComponent* Joint = CatJoints[Index];
		const double Far = FVector::Dist2D(Cat.At, Cat.Goal);
		double Hop = 0.0;
		if (Far > 14.0)
		{
			// Straight on, but never through anything: when something is in the way, that is a good place to sit down.
			const FVector Way = (Cat.Goal - Cat.At).GetSafeNormal2D();
			const FVector Next = Cat.At + Way * (130.0 * DeltaTime);
			if (!Mode->IsWalkable(Next + Way * 24.0) && Mode->IsWalkable(Cat.At)) { Cat.Goal = Cat.At; Cat.Rest = FMath::FRandRange(3.f, 8.f); }
			else { Cat.At = Next; }
			Cat.Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Cat.Yaw, static_cast<float>(Way.Rotation().Yaw)), -260.f * DeltaTime, 260.f * DeltaTime);
			Cat.Step += DeltaTime * 11.f;
			Hop = FMath::Abs(FMath::Sin(Cat.Step)) * 2.6;
		}
		else if ((Cat.Rest -= DeltaTime) <= 0.f)
		{
			Cat.Goal = CatSpots[FMath::RandHelper(UE_ARRAY_COUNT(CatSpots))];
			Cat.Rest = FMath::FRandRange(7.f, 22.f);
		}
		if (Joint) { Joint->SetRelativeLocationAndRotation(Cat.At + FVector(0.0, 0.0, Hop), FRotator(0.f, Cat.Yaw, 0.f)); }
	}

	for (int32 Index = 0; Index < Gulls.Num(); ++Index)
	{
		FGull& Gull = Gulls[Index];
		Gull.Angle = FMath::Fmod(Gull.Angle + Gull.Turn * DeltaTime, UE_DOUBLE_TWO_PI);
		const double Bob = FMath::Sin(Gull.Angle * 3.0 + Index) * 60.0;
		const double Side = Gull.Turn > 0.0 ? 1.0 : -1.0;
		const FVector At(FMath::Cos(Gull.Angle) * Gull.Wide + 500.0, FMath::Sin(Gull.Angle) * Gull.Wide * 0.8 + 500.0, Gull.High + Bob);
		const double Heading = FMath::RadiansToDegrees(FMath::Atan2(FMath::Cos(Gull.Angle) * 0.8, -FMath::Sin(Gull.Angle))) + (Side > 0.0 ? 0.0 : 180.0);
		if (USceneComponent* Joint = GullJoints[Index]) { Joint->SetRelativeLocationAndRotation(At, FRotator(0.0, Heading, -22.0 * Side)); }
	}
	UGloamFx* Fx = UGloamFx::Get(this);
	if ((GullClock -= DeltaTime) <= 0.f && Gulls.Num() > 0)
	{
		GullClock = FMath::FRandRange(14.f, 34.f);
		const int32 Who = FMath::RandHelper(Gulls.Num());
		if (Fx && GullJoints[Who]) { Fx->Cue(EGloamCue::GullCry, GullJoints[Who]->GetComponentLocation(), FMath::FRandRange(1.05f, 1.25f)); }
	}

	// A fish now and then, out where it can be seen.
	const float Before = FishAge;
	FishAge += DeltaTime;
	if (Before < 0.f && FishAge >= 0.f)
	{
		const double Around = FMath::DegreesToRadians(FMath::FRandRange(-75.f, 165.f));
		const double Far = FMath::FRandRange(2250.0, 2900.0);
		FishFrom = FVector(FMath::Cos(Around) * Far, FMath::Sin(Around) * Far, WaterZ);
		const FVector Way = FRotator(0.0, FMath::FRandRange(0.f, 360.f), 0.0).Vector();
		FishTo = FishFrom + Way * 190.0;
		if (FishJoint) { FishJoint->SetVisibility(true, true); }
		if (Fx) { Fx->Motes(EGloamMote::Splash, FishFrom, FVector::UpVector, 12, 230.f, 0.4f, 0.9f); }
	}
	if (FishAge < 0.f || !FishJoint) { return; }
	const double Part = FishAge / FishFlight;
	if (Part >= 1.0)
	{
		FishAge = -FMath::FRandRange(3.f, 9.f);
		FishJoint->SetVisibility(false, true);
		if (Fx) { Fx->Motes(EGloamMote::Splash, FishTo, FVector::UpVector, 16, 260.f, 0.5f, 1.f); }
		return;
	}
	const double Rise = 4.0 * Part * (1.0 - Part);
	FRotator Nose = (FishTo - FishFrom).Rotation();
	Nose.Pitch = FMath::Lerp(62.0, -62.0, Part);
	FishJoint->SetRelativeLocationAndRotation(FMath::Lerp(FishFrom, FishTo, Part) + FVector(0.0, 0.0, Rise * 120.0), Nose);
}

#undef LOCTEXT_NAMESPACE
