#include "World/GloamErrandsBelow.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHarbourRafts.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamVowHand.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamFirsts.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamPaths.h"
#include "GloamStash.h"
#include "World/GloamEvents.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamFolkOfMooring.h"
#include "World/GloamMooring.h"
#include "World/GloamPickup.h"

#define LOCTEXT_NAMESPACE "GloamErrandsBelow"

namespace GloamErrandsBelowLocal
{
	constexpr float DepthReach = 170.f;
	constexpr float DepthSeconds = 2.f;
	constexpr int32 SmugglerFrom = 6;               // the game mode's own rule for the later events
	constexpr int32 ArchiveOr = 26;
	constexpr int32 KeepsakeFrom = 50;
	constexpr float TobitAfter = 9.f;               // seconds of a boss fight
	constexpr float TobitStays = 6.f;

	const FLinearColor Amber(1.f, 0.58f, 0.22f);
	const FLinearColor Teal(0.05f, 0.75f, 0.62f);
	const FLinearColor Glass(0.45f, 0.85f, 1.f);
	const FLinearColor Coral(1.f, 0.25f, 0.20f);

	const FName Orla1(TEXT("Orla1"));
	const FName Orla2(TEXT("Orla2"));
	const FName Orla3(TEXT("Orla3"));
	const FName Orla4(TEXT("Orla4"));
	const FName Bram2(TEXT("Bram2"));
	const FName Bram3(TEXT("Bram3"));
	const FName Bram4(TEXT("Bram4"));
	const FName Pell1(TEXT("Pell1"));
	const FName Pell2(TEXT("Pell2"));
	const FName Pell4(TEXT("Pell4"));
	const FName Marrow1(TEXT("Marrow1"));
	const FName Marrow2(TEXT("Marrow2"));
	const FName Marrow3(TEXT("Marrow3"));
	const FName Marrow4(TEXT("Marrow4"));
	const FName Tobit2(TEXT("Tobit2"));
	const FName Tobit3(TEXT("Tobit3"));
	const FName Tobit4(TEXT("Tobit4"));
	const FName Tobit5(TEXT("Tobit5"));
	const FName CoatKept(TEXT("Errand.Coat"));      // among what the harbour has heard: one of the heroes left the coat to all

	bool IsDark(const FGloamFloorInfo& Info)
	{
		return Info.Event == EGloamEvent::Lampfail || Info.HasOmen(EGloamOmen::LongNight) || Info.HasOmen(EGloamOmen::HungryDark);
	}

	// What stands beside the five once an errand has ended: one thing for each end, and its longest side.
	struct FSight { const TCHAR* Mesh; float Largest; };
	const FSight Sights[static_cast<int32>(EGloamFolk::Count)][GloamErrands::PerPerson][2] =
	{
		{ { { TEXT("SM_HeldLogbook"), 46.f }, { TEXT("SM_ValveWheel"), 52.f } }, { { TEXT("SM_OrlaGlass"), 56.f }, { TEXT("SM_Telescope"), 96.f } },
			{ { TEXT("SM_LootFilings"), 48.f }, { TEXT("SM_PaperLantern"), 58.f } }, { { TEXT("SM_WispLantern"), 60.f }, { TEXT("SM_WizLantern"), 48.f } },
			{ { TEXT("SM_GlobeStand"), 88.f }, { TEXT("SM_BookPile"), 66.f } } },
		{ { { TEXT("SM_EngineCoal"), 58.f }, { TEXT("SM_Gears"), 80.f } }, { { TEXT("SM_BramHammer"), 72.f }, { TEXT("SM_HeldSpringHammer"), 84.f } },
			{ { TEXT("SM_BailiffDoor"), 120.f }, { TEXT("SM_DivingSuit"), 130.f } }, { { TEXT("SM_OilBarrel"), 76.f }, { TEXT("SM_RollBarrel"), 76.f } },
			{ { TEXT("SM_HeldWindingKey"), 74.f }, { TEXT("SM_HeldToolRoll"), 50.f } } },
		{ { { TEXT("SM_LootLens"), 44.f }, { TEXT("SM_GrowthCluster"), 60.f } }, { { TEXT("SM_HeldLens"), 44.f }, { TEXT("SM_HeronHead"), 52.f } },
			{ { TEXT("SM_TinkersBench"), 96.f }, { TEXT("SM_PellLoupe"), 40.f } }, { { TEXT("SM_VigilLamp"), 130.f }, { TEXT("SM_LanternStand"), 130.f } },
			{ { TEXT("SM_HeldTideGlobe"), 46.f }, { TEXT("SM_SpecimenCrate"), 70.f } } },
		{ { { TEXT("SM_SmugglerCart"), 120.f }, { TEXT("SM_LootSatchel"), 52.f } }, { { TEXT("SM_MarrowHook"), 60.f }, { TEXT("SM_SeaChest"), 74.f } },
			{ { TEXT("SM_WizHood"), 60.f }, { TEXT("SM_LootFilings"), 54.f } }, { { TEXT("SM_BoarHead"), 66.f }, { TEXT("SM_HeldTowerPlate"), 90.f } },
			{ { TEXT("SM_Halls_Urn"), 64.f }, { TEXT("SM_HeldGearCase"), 58.f } } },
		{ { { TEXT("SM_DiverHelm"), 48.f }, { TEXT("SM_Moor_StashChest"), 70.f } }, { { TEXT("SM_ChoirBell"), 86.f }, { TEXT("SM_ChimeBell"), 64.f } },
			{ { TEXT("SM_HeldSnuffLamp"), 46.f }, { TEXT("SM_Boiler_Clutter"), 60.f } }, { { TEXT("SM_EelHead"), 50.f }, { TEXT("SM_LootTonic"), 40.f } },
			{ { TEXT("SM_DiverHarpoon"), 110.f }, { TEXT("SM_TobitMug"), 30.f } } },
	};
	// To the right of the person and towards the fire, in cm: nobody works there, and nothing of it is in the way.
	const FVector2D SightSpots[GloamErrands::PerPerson] = { { -112.0, 6.0 }, { 112.0, 6.0 }, { -150.0, 78.0 }, { 136.0, 82.0 }, { -92.0, -84.0 } };
}

// ---------------------------------------------------------------- One thing

void AGloamErrandThing::Show(FName Mesh, float Largest, float Lift)
{
	DressBody(Mesh);
	const UStaticMesh* Shape = Body->GetStaticMesh();
	if (!Shape) { return; }
	const FBoxSphereBounds Size = Shape->GetBounds().TransformBy(Body->GetRelativeTransform());
	const double Scale = Largest / FMath::Max(2.0 * Size.BoxExtent.GetMax(), 1.0);
	BodySeat->SetRelativeScale3D(FVector(Scale));
	// Whatever its pivot is, its middle is here and its foot on the floor.
	BodySeat->SetRelativeLocation(FVector(-Size.Origin.X * Scale, -Size.Origin.Y * Scale, Lift - (Size.Origin.Z - Size.BoxExtent.Z) * Scale));
	Glow->SetRelativeLocation(FVector(0.0, 0.0, Lift + Size.BoxExtent.Z * Scale * 2.0 + 25.0));
}

bool AGloamPickup::GoHome(float Share, FRandomStream& Dice)
{
	UGloamHero* Owner4 = UGloamGameInstance::HeroOf(this);
	if (!Owner4 || Share <= 0.f || IsActorBeingDestroyed()) { return false; }
	if (What == EGloamPickup::Filings)
	{
		if (Amount <= 0 || GloamVowWorld::LeavesFilings(this)) { return false; }
		Owner4->AddFilings(FMath::CeilToInt32(Amount * Share));
	}
	else
	{
		if (Dice.GetFraction() >= Share) { return false; }
		const bool bRoom = What == EGloamPickup::Item ? Item.IsValid() && Owner4->AddItem(Item) : What == EGloamPickup::Lens && Lens.IsValid() && Owner4->AddLens(Lens);
		if (!bRoom) { return false; }
	}
	Destroy();
	return true;
}

// ---------------------------------------------------------------- Life

UGloamErrands* UGloamErrands::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamErrands>() : nullptr;
}

bool UGloamErrands::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

void UGloamErrands::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Ear = GloamDeeds::OnDeed().AddUObject(this, &UGloamErrands::Heard);
}

void UGloamErrands::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(Ear);
	Super::Deinitialize();
}

TStatId UGloamErrands::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamErrands, STATGROUP_Tickables);
}

AGloamGameMode* UGloamErrands::Delve() const { return AGloamGameMode::Get(this); }
UGloamHero* UGloamErrands::Hero() const { return UGloamGameInstance::HeroOf(this); }

void UGloamErrands::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Beat += DeltaTime;
	if (Beat < 0.1f) { return; }
	const float Seconds = FMath::Min(Beat, 0.5f);
	Beat = 0.f;
	const AGloamGameMode* Mode = Delve();
	if (!Mode || !Mode->IsFloorReady() || !Hero()) { return; }
	WearCoat();
	if (Mode->IsAtMooring()) { return; }
	TickThings(Seconds);
	TickBoss(Seconds);
}

// ---------------------------------------------------------------- Listening

void UGloamErrands::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	using namespace GloamErrandsBelowLocal;
	if (World != GetWorld()) { return; }
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	switch (Deed.What)
	{
	case EGloamDeed::FloorEntered:   ArriveBelow(); break;
	case EGloamDeed::HarbourEntered: ArriveHome(); break;
	case EGloamDeed::FoeFell:        FellDown(Deed); break;
	case EGloamDeed::BossFell:       Who->Change([](FGloamHeroSave& Data) { return GloamErrands::BossWon(Data); }); break;
	case EGloamDeed::Reaction:       Did(Pell1); break;
	case EGloamDeed::StretchDone:    if (Deed.Road == EGloamRoad::Gilded) { Did(Orla3); } break;
	case EGloamDeed::PlaceUsed:
		if (Deed.Count > 0 && (Deed.Id == FName(TEXT("OilBarrel")) || Deed.Id == FName(TEXT("RollBarrel")))) { Did(Bram4); }
		else if (Deed.Id == FName(TEXT("ChoirBell")) && GloamErrands::IsCarried(Who->Data(), Tobit2))
		{
			if (Rung.ContainsByPredicate([&Deed](const FVector& At) { return FVector::DistSquared2D(At, Deed.At) < FMath::Square(100.0); })) { break; }
			Rung.Add(Deed.At);
			if (Who->Change([this](FGloamHeroSave& Data) { return GloamErrands::SetHave(Data, Tobit2, Rung.Num()); }))
			{
				Told(Tobit2, GloamErrands::StageOf(Who->Data(), Tobit2) == GloamErrands::Done);
			}
		}
		break;
	case EGloamDeed::FloorDone:
		if (!GloamErrands::IsCarried(Who->Data(), Tobit3)) { break; }
		if (Who->Data().With != EGloamCompanion::None) { Did(Tobit3); }
		else if (Who->Change([](FGloamHeroSave& Data) { return GloamErrands::HaveOf(Data, Tobit3) > 0 && GloamErrands::SetHave(Data, Tobit3, 0); }))
		{
			if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("Alone", "That floor you walked alone. Tobit begins to count again"), Coral); }
		}
		break;
	default: break;
	}
}

void UGloamErrands::Did(FName Id, int32 By)
{
	UGloamHero* Who = Hero();
	if (!Who || !GloamErrands::IsCarried(Who->Data(), Id)) { return; }
	if (!Who->Change([Id, By](FGloamHeroSave& Data) { return GloamErrands::Count(Data, Id, By); })) { return; }
	Told(Id, GloamErrands::StageOf(Who->Data(), Id) == GloamErrands::Done);
}

void UGloamErrands::Told(FName Id, bool bDone)
{
	using namespace GloamErrandsBelowLocal;
	const GloamErrands::FErrand* Row = GloamErrands::Find(Id);
	const UGloamHero* Who = Hero();
	UGloamUi* Ui = UGloamUi::Get(this);
	if (!Row || !Who || !Ui) { return; }
	if (bDone)
	{
		Ui->Banner(Row->Name, FText::Format(LOCTEXT("DoneUnder", "It is done. {0} waits at the Mooring to hear of it"), GloamRules::FolkName(Row->Who)));
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::BountyDone); }
		if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
		return;
	}
	// Long counts say something every tenth time only.
	const int32 Have = GloamErrands::HaveOf(Who->Data(), Id);
	if (Row->Need <= 15 || Have % 10 == 0) { Ui->Toast(GloamErrands::TaskLine(Who->Data(), Id), Amber); }
}

void UGloamErrands::FellDown(const FGloamDeed& Deed)
{
	using namespace GloamErrandsBelowLocal;
	UGloamHero* Who = Hero();
	AGloamGameMode* Mode = Delve();
	if (!Who || !Mode) { return; }
	const FGloamHeroSave& Data = Who->Data();
	if (Deed.Foe == EGloamFoeKind::ShieldBailiff)
	{
		Did(Bram3);
		if (GloamErrands::DoorShieldWaits(Data))
		{
			UGloamUi* Ui = UGloamUi::Get(this);
			FGloamItem Door = GloamErrands::DoorShield(Data);
			Door.Id = FGuid::NewGuid();
			// Only once, so it goes into the pack and is not left lying. Without room the next bailiff has it.
			if (Who->AddItem(Door))
			{
				Who->Change([](FGloamHeroSave& Save) { return GloamErrands::NoteDoorShield(Save); });
				if (Ui) { Ui->Banner(FText::FromString(Door.Name), LOCTEXT("DoorUnder", "He owed Bram a door. It is in your satchel")); }
				if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::PickupStoried, Deed.At); }
			}
			else if (Ui) { Ui->Toast(LOCTEXT("DoorFull", "Your satchel is full. The next bailiff has a door for you too"), Coral); }
		}
	}
	else if (Deed.Foe == EGloamFoeKind::GutterEel) { if (GloamErrands::IsCarried(Data, Tobit4) && WasInWater(Deed.At)) { Did(Tobit4); } }
	else if (Deed.Foe == EGloamFoeKind::GlassHeron && GloamErrands::IsCarried(Data, Pell2))
	{
		const TWeakObjectPtr<AGloamFoe>* Found = Mode->GetFoes().FindByPredicate([&Deed](const TWeakObjectPtr<AGloamFoe>& Entry)
		{
			const AGloamFoe* Foe = Entry.Get();
			return Foe && !Foe->IsUp() && Foe->GetKind() == Deed.Foe && FVector::DistSquared(Foe->GetActorLocation(), Deed.At) < 4.0;
		});
		if (Found && !Shot.Contains(*Found)) { Did(Pell2); }
		else if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("HeronLate", "That heron had already shot. Pell wants one that has not"), Glass); }
	}

	// The two paths of one skill.
	const int32 Path = Deed.Skill != EGloamSpell::None && GloamErrands::IsCarried(Data, FName(TEXT("Pell3"))) ? Who->PathOf(Deed.Skill) : 0;
	if (Path > 0 && Who->Change([&Deed, Path](FGloamHeroSave& Save) { return GloamErrands::CountPathKill(Save, Deed.Skill, Path); }))
	{
		const bool bDone = GloamErrands::StageOf(Data, FName(TEXT("Pell3"))) == GloamErrands::Done;
		if (bDone || GloamErrands::PathKills(Data, Deed.Skill, Path) % 10 == 0) { Told(FName(TEXT("Pell3")), bDone); }
	}
}

void UGloamErrands::HeronShot(const AGloamFoe& Heron)
{
	Shot.AddUnique(TWeakObjectPtr<AGloamFoe>(const_cast<AGloamFoe*>(&Heron)));
}

void UGloamErrands::HuntedFell(AGloamCreature* Who, AActor* Causer)
{
	const int32 Index = Hunted.IndexOfByPredicate([Who](const FHunted& One) { return One.Foe.Get() == Who; });
	if (Index == INDEX_NONE) { return; }
	const FName Id = Hunted[Index].Errand;
	Hunted.RemoveAt(Index);
	Did(Id);
}

bool UGloamErrands::WasInWater(const FVector& At) const
{
	const AGloamGameMode* Mode = Delve();
	if (!Mode) { return false; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (Info.HasOmen(EGloamOmen::FloodedFloor) || Mode->SurfaceAt(At) == EGloamSurface::Water) { return true; }
	if (!Mode->Builder) { return false; }
	// It swims up to the rim to bite, and nobody should have to measure where the water ends.
	const FIntPoint Cell = Info.WorldToCell(At);
	for (int32 Y = -1; Y <= 1; ++Y)
	{
		for (int32 X = -1; X <= 1; ++X)
		{
			const FIntPoint There = Cell + FIntPoint(X, Y);
			if (Info.InGrid(There) && Mode->Builder->IsWet(There) && FVector::DistSquared2D(Info.CellToWorld(There), At) < FMath::Square(420.0)) { return true; }
		}
	}
	return false;
}

// ---------------------------------------------------------------- Arriving

void UGloamErrands::Forget()
{
	Placed.Reset();
	Hunted.Reset();
	Taken.Reset();
	Rung.Reset();
	Shot.Reset();
	Table.Reset();
	Guest.Reset();
	bEventSeen = false;
	bWarned = false;
	FightFor = 0.f;
	GuestLeft = 0.f;
}

void UGloamErrands::ArriveBelow()
{
	using namespace GloamErrandsBelowLocal;
	Forget();
	AGloamGameMode* Mode = Delve();
	UGloamHero* Who = Hero();
	if (!Mode || !Who) { return; }
	FGloamFloorInfo& Info = Mode->Info;
	if (bFromHome) { FreshFloor = Info.Floor; }
	else if (FreshFloor != Info.Floor) { FreshFloor = 0; }                    // the same floor again after a fall is still the first
	bFromHome = false;

	// Bells count on one floor.
	Who->Change([](FGloamHeroSave& Data) { return GloamErrands::IsCarried(Data, Tobit2) && GloamErrands::HaveOf(Data, Tobit2) > 0 && GloamErrands::SetHave(Data, Tobit2, 0); });

	// Orla's marks.
	const auto Reveal = [&Info, Mode](const FIntPoint& Middle, int32 Reach)
	{
		for (int32 Y = -Reach; Y <= Reach; ++Y)
		{
			for (int32 X = -Reach; X <= Reach; ++X)
			{
				const FIntPoint There = Middle + FIntPoint(X, Y);
				const bool bShut = !Info.IsOpen(There) && Mode->Layout.Secrets.ContainsByPredicate([&There](const FGloamNook& One) { return One.Holds(There); });
				if (Info.InGrid(There) && !bShut && X * X + Y * Y <= Reach * Reach + 1) { Info.Seen[Info.ToIndex(There)] = true; }
			}
		}
	};
	if (GloamErrands::ShowsHatch(Who->Data(), Info.Floor)) { Reveal(Info.Exit, 1); }
	if (GloamErrands::LightsFirstRoom(Who->Data()) && Mode->Layout.Rooms.IsValidIndex(Mode->Layout.StartRoom))
	{
		for (const FIntPoint& Cell : Mode->Layout.Rooms[Mode->Layout.StartRoom].Cells) { if (Info.InGrid(Cell)) { Reveal(Cell, 1); } }
		if (AGloamErrandThing* Lamp = Lay(*Mode, TEXT("SM_WizLantern"), 46.f, Info.CellToWorld(Mode->Layout.Rooms[Mode->Layout.StartRoom].Centre), 250.f))
		{
			Lamp->SetReady(false);
			Lamp->SetLight(FLinearColor(1.f, 0.72f, 0.42f), 90.f, 1700.f);
		}
	}
	PlaceAll();
}

void UGloamErrands::PlaceAll()
{
	using namespace GloamErrandsBelowLocal;
	AGloamGameMode* Mode = Delve();
	const UGloamHero* Who = Hero();
	if (!Mode || !Who || !Mode->IsFloorReady() || Mode->IsAtMooring()) { return; }
	const TArray<FName> Ones = GloamErrands::CarriedOnes(Who->Data());
	int32 Stands = 0;
	FName Last;
	for (const FName Id : Ones)
	{
		if (!GloamErrands::IsCarried(Who->Data(), Id) || Placed.ContainsByPredicate([Id](const FPlaced& One) { return One.Errand == Id; })) { continue; }
		const int32 Before = Placed.Num() + Hunted.Num();
		// Each errand has dice of its own, so that taking another one does not move its things.
		FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), FCrc::StrCrc32(*Id.ToString()))));
		PlaceFor(*Mode, Id, Rng);
		if (Placed.Num() + Hunted.Num() > Before) { ++Stands; Last = Id; }
	}
	UGloamUi* Ui = Stands > 0 ? UGloamUi::Get(this) : nullptr;
	const GloamErrands::FErrand* Row = GloamErrands::Find(Last);
	if (!Ui || !Row) { return; }
	Ui->Toast(Stands == 1 ? FText::Format(LOCTEXT("OneHere", "On this floor, and on your map: {0}"), Row->Name)
		: FText::Format(LOCTEXT("SomeHere", "On this floor, and on your map: {0} of your errands"), Stands), Amber);
}

void UGloamErrands::PlaceFor(AGloamGameMode& Mode, FName Id, FRandomStream& Rng)
{
	using namespace GloamErrandsBelowLocal;
	const FGloamFloorInfo& Info = Mode.Info;
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	FVector At;

	// ---- What may stand on a floor with a boss too.
	if (Id == Tobit5)
	{
		if (Info.Floor < KeepsakeFrom || !FindPlace(Mode, Rng, At)) { return; }
		if (AGloamErrandThing* Thing = Lay(Mode, TEXT("SM_DiverHelm"), 62.f, At))
		{
			Thing->SetVerb(LOCTEXT("VerbKeepsake", "Take the old helmet"));
			Thing->SetLight(Glass, 26.f, 700.f);
			Note(EWhat::Keepsake, Id, Thing, At);
		}
		return;
	}
	if (Info.bBossFloor) { return; }

	if (Id == Orla1)
	{
		// In one of the secret rooms, away from where its chest will stand.
		const int32 Rooms = Mode.Builder ? Mode.Layout.Secrets.Num() : 0;
		if (Rooms == 0 || Mode.Builder->NumNooks() < Rooms) { return; }
		const int32 Nook = Rng.RandHelper(Rooms);
		const FGloamNook& Room = Mode.Layout.Secrets[Nook];
		FIntPoint Cell = Room.Centre;
		for (const FIntPoint& One : Room.Cells) { if (One != Room.Centre) { Cell = One; break; } }
		At = Info.CellToWorld(Cell);
		if (Cell == Room.Centre) { At += (At - Mode.Builder->NookWall(Nook)).GetSafeNormal2D() * -120.0; }
		if (AGloamErrandThing* Thing = Lay(Mode, TEXT("SM_HeldLogbook"), 46.f, At, 8.f))
		{
			Thing->SetVerb(LOCTEXT("VerbSheet", "Take the torn chart"));
			Thing->SetReady(false);
			Thing->SetActorHiddenInGame(true);
			FPlaced& One = Note(EWhat::Sheet, Id, Thing, At);
			One.Nook = Nook;
			One.MarkAt = Mode.Builder->NookWall(Nook);
		}
	}
	else if (Id == Orla2)
	{
		if (!FindPlace(Mode, Rng, At)) { return; }
		if (AGloamErrandThing* Thing = Lay(Mode, TEXT("SM_ChartMark"), 90.f, At))
		{
			Thing->SetReady(false);                         // one only has to stand there
			Thing->SetLight(Teal, 24.f, 750.f);
			Note(EWhat::Depth, Id, Thing, At);
		}
	}
	else if (Id == Orla4)
	{
		if ((Info.Biome != EGloamBiome::InkArchive && Info.Floor < ArchiveOr) || !FindPlace(Mode, Rng, At)) { return; }
		if (AGloamErrandThing* Thing = Lay(Mode, TEXT("SM_WispLantern"), 62.f, At))
		{
			Thing->SetVerb(LOCTEXT("VerbLamp", "Take the surveyor's lamp"));
			Thing->SetLight(FLinearColor(1.f, 0.78f, 0.45f), 30.f, 850.f);
			Note(EWhat::Keepsake, Id, Thing, At);
		}
	}
	else if (Id == Marrow3)
	{
		if (!FindPlace(Mode, Rng, At)) { return; }
		if (AGloamErrandThing* Thing = Lay(Mode, TEXT("SM_WizHood"), 74.f, At))
		{
			Thing->SetVerb(LOCTEXT("VerbCoat", "Look at the coat"));
			Thing->SetLight(Amber, 20.f, 650.f);
			Note(EWhat::Coat, Id, Thing, At);
		}
	}
	else if (Id == Bram2 || Id == Marrow4) { PlaceHunted(Mode, Id, Rng); }
	else if (Id == Bram3 || Id == Pell2)
	{
		// One more of its kind than the floor has by itself.
		if (!FindPlace(Mode, Rng, At)) { return; }
		FGloamFoeSpawn Spawn;
		Spawn.Kind = Id == Bram3 ? EGloamFoeKind::ShieldBailiff : EGloamFoeKind::GlassHeron;
		Spawn.Floor = Info.Floor;
		Spawn.Location = At;
		if (AGloamFoe* Foe = Mode.SpawnFoe(Spawn)) { Hunted.Add({ Foe, NAME_None }); }      // marked, but it is counted by its kind
	}
	else if (Id == Tobit4)
	{
		TArray<FVector> Water;
		for (int32 Index = 0; Index < Info.Cells.Num() && Mode.Builder; ++Index)
		{
			const FIntPoint Cell(Index % Info.Width, Index / Info.Width);
			const FVector Middle = Info.CellToWorld(Cell);
			const bool bWet = Mode.Builder->IsWet(Cell) || Info.HasOmen(EGloamOmen::FloodedFloor);
			if (bWet && Info.Cells[Index] == EGloamCell::Room && Mode.Flow.StepsAt(Cell) != MAX_int32 && FVector::DistSquared2D(Middle, Info.CellToWorld(Info.Start)) > FMath::Square(1100.0)) { Water.Add(Middle); }
		}
		for (int32 Index = 0; Index < 2 && Water.Num() > 0; ++Index)
		{
			const int32 Pick = Rng.RandHelper(Water.Num());
			FGloamFoeSpawn Spawn;
			Spawn.Kind = EGloamFoeKind::GutterEel;
			Spawn.Floor = Info.Floor;
			Spawn.Location = Water[Pick];
			Water.RemoveAt(Pick);
			if (AGloamFoe* Foe = Mode.SpawnFoe(Spawn)) { Hunted.Add({ Foe, NAME_None }); }
		}
	}
	else if (Id == Pell4)
	{
		const int32 Lacks = 3 - GloamErrands::HaveOf(Who->Data(), Id);
		const int32 Count = FMath::Min(Lacks, IsDark(Info) ? 3 : Info.Omens.Num() > 0 ? 2 : 1);
		for (int32 Index = 0; Index < Count && FindPlace(Mode, Rng, At); ++Index)
		{
			AGloamErrandThing* Thing = Lay(Mode, NAME_None, 0.f, At);
			if (!Thing) { continue; }
			Thing->Configure(EGloamUsable::VigilLamp);
			Mode.Flow.AddDisc(At, Thing->GetBlockRadius());
			Thing->SetVerb(LOCTEXT("VerbPellLamp", "Put out Pell's lamp"));
			Thing->SetLight(Glass, 28.f, 800.f);
			Note(EWhat::Lamp, Id, Thing, At);
		}
	}
	else if (Id == Marrow2)
	{
		if (Info.Event == EGloamEvent::SealedCabinet || Info.Event == EGloamEvent::SunkenVault) { Note(EWhat::Lock, Id, nullptr, Info.CellToWorld(Info.EventCell)); }
		if (!FindPlace(Mode, Rng, At)) { return; }
		if (AGloamErrandThing* Thing = Lay(Mode, NAME_None, 0.f, At))
		{
			Thing->Configure(EGloamUsable::SeaChest);
			Mode.Flow.AddDisc(At, Thing->GetBlockRadius());
			Thing->SetVerb(LOCTEXT("VerbLock", "Force the lock. It will be heard"));
			Thing->SetLight(Coral, 18.f, 650.f);
			Note(EWhat::Lock, Id, Thing, At);
		}
	}
	else if (Id == Marrow1) { if (Info.Event == EGloamEvent::Smuggler) { Note(EWhat::Lock, Id, nullptr, Info.CellToWorld(Info.EventCell)); } }
	else if (Id == Tobit2)
	{
		if (Info.Event == EGloamEvent::DrownedChoir) { Note(EWhat::Bell, Id, nullptr, Info.CellToWorld(Info.EventCell)); return; }
		for (int32 Index = 0; Index < 3 && FindPlace(Mode, Rng, At); ++Index)
		{
			AGloamErrandThing* Thing = Lay(Mode, NAME_None, 0.f, At);
			if (!Thing) { continue; }
			Thing->Configure(EGloamUsable::ChoirBell);
			if (Thing->GetBlockRadius() > 0.f) { Mode.Flow.AddDisc(At, Thing->GetBlockRadius()); }
			Thing->SetVerb(LOCTEXT("VerbBell", "Ring the bell"));
			Thing->SetLight(Teal, 16.f, 700.f);
			Note(EWhat::Bell, Id, Thing, At);
		}
	}
	else if (const EGloamPart Part = GloamErrands::PartWanted(Who->Data(), Id, Info.Floor); Part != EGloamPart::None)
	{
		if (GloamErrands::Find(Id)->Need > 7) { PlaceParts(Mode, Id, Part, Rng.RandRange(2, 3), Rng); }
		else { PlaceParts(Mode, Id, Part, 1, Rng); }
	}
}

void UGloamErrands::PlaceParts(AGloamGameMode& Mode, FName Id, EGloamPart Part, int32 Count, FRandomStream& Rng)
{
	FVector At;
	if (!FindPlace(Mode, Rng, At)) { return; }
	const FName Own = GloamHarbourRafts::Pick(GloamParts::Mesh(Part).ToString());          // as AGloamPickup::HoldPart: not every part has a shape of its own
	AGloamErrandThing* Thing = Lay(Mode, Own.IsNone() ? GloamParts::StandIn(Part) : Own, 52.f, At);
	if (!Thing) { return; }
	Thing->SetVerb(FText::Format(LOCTEXT("VerbParts", "Take {0} {1}"), Count, GloamParts::Name(Part)));
	Thing->SetLight(GloamErrandsBelowLocal::Amber, 16.f, 520.f);
	FPlaced& One = Note(EWhat::Parts, Id, Thing, At);
	One.Part = Part;
	One.Count = Count;
}

void UGloamErrands::PlaceHunted(AGloamGameMode& Mode, FName Id, FRandomStream& Rng)
{
	FGloamFoeSpawn Spawn;
	FVector At;
	const int32 Floor = Mode.Info.Floor;
	if (!FindPlace(Mode, Rng, At) || !Mode.PickKind(Rng, Floor, 100.f, false, AGloamGameMode::EKin::Any, Spawn.Kind)) { return; }
	Spawn.Floor = Floor;
	Spawn.Traits = Mode.RollTraits(Rng, FMath::Max(1, GloamRules::EliteTraitCount(Floor)), false);
	Spawn.HealthScale = 1.25f;
	Spawn.Location = At;
	AGloamFoe* Foe = Mode.SpawnFoe(Spawn);
	if (!Foe) { return; }
	Foe->OnFallen.AddUObject(this, &UGloamErrands::HuntedFell);
	Hunted.Add({ Foe, Id });
	// It glitters, so that one knows it among others.
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Trail(EGloamMote::Glint, Foe->GetRootComponent(), 7.f, 1.2f, GloamErrandsBelowLocal::Amber); }
}

bool UGloamErrands::FindPlace(AGloamGameMode& Mode, FRandomStream& Rng, FVector& OutAt)
{
	const FGloamLayout& Plan = Mode.Layout;
	const FGloamFloorInfo& Info = Mode.Info;
	const int32 Rooms = Plan.Rooms.Num();
	if (Rooms == 0) { return false; }
	const auto IsSpare = [&Plan, &Mode](const FIntPoint& Cell)
	{
		if (Plan.At(Cell) != EGloamCell::Room || Cell == Plan.EventCell || Cell == Plan.ShrineCell || Cell == Plan.Start || Cell == Plan.Exit || Cell == Plan.BossCell) { return false; }
		return !Plan.LampCells.Contains(Cell) && !Plan.ChestCells.Contains(Cell) && !Plan.HazardCells.Contains(Cell) && Mode.Flow.StepsAt(Cell) != MAX_int32;
	};
	// First far from each other and not where one arrives; then wherever there is room.
	for (const double Apart : { 1500.0, 700.0, 300.0 })
	{
		const int32 From = Rng.RandHelper(Rooms);
		for (int32 Step = 0; Step < Rooms; ++Step)
		{
			const int32 Index = (From + Step) % Rooms;
			const FGloamRoom& Room = Plan.Rooms[Index];
			if (Index == Plan.StartRoom || Room.Cells.Num() == 0 || (Info.bBossFloor && (Index == Plan.ExitRoom || Room.Cells.Contains(Plan.BossCell))) || (Apart > 1000.0 && (Index == Plan.ExitRoom || Room.bHub))) { continue; }
			for (int32 Try = 0; Try < 10; ++Try)
			{
				const FIntPoint Cell = Room.Cells[Rng.RandHelper(Room.Cells.Num())];
				if (!IsSpare(Cell)) { continue; }
				const FVector Spot = Info.CellToWorld(Cell) + FVector(Rng.FRandRange(-70.f, 70.f), Rng.FRandRange(-70.f, 70.f), 0.0);
				if (!Mode.Flow.IsFree(Spot, 85.f) || Taken.ContainsByPredicate([&Spot, Apart](const FVector& One) { return FVector::DistSquared2D(One, Spot) < FMath::Square(Apart); })) { continue; }
				Taken.Add(Spot);
				OutAt = Spot;
				return true;
			}
		}
	}
	return false;
}

AGloamErrandThing* UGloamErrands::Lay(AGloamGameMode& Mode, FName Mesh, float Largest, const FVector& At, float Lift)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamErrandThing* Thing = Mode.GetWorld()->SpawnActor<AGloamErrandThing>(AGloamErrandThing::StaticClass(), FVector(At.X, At.Y, 0.0), FRotator(0.f, GloamConst::CameraYaw + 180.f, 0.f), Params);
	if (!Thing) { return nullptr; }
	if (!Mesh.IsNone())
	{
		Thing->Configure(EGloamUsable::Loot);
		Thing->Show(Mesh, Largest, Lift);
	}
	Mode.Usables.Add(Thing);
	return Thing;
}

UGloamErrands::FPlaced& UGloamErrands::Note(EWhat What, FName Id, AGloamUsable* Thing, const FVector& At)
{
	const int32 Index = Placed.AddDefaulted();
	FPlaced& One = Placed[Index];
	One.What = What;
	One.Errand = Id;
	One.Thing = Thing;
	One.At = One.MarkAt = At;
	if (Thing) { Thing->OnUsed.BindUObject(this, &UGloamErrands::Used, Index); }
	return One;
}

// ---------------------------------------------------------------- What the hero does with them

void UGloamErrands::Used(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamErrandsBelowLocal;
	AGloamGameMode* Mode = Delve();
	UGloamHero* Who = Hero();
	if (!Placed.IsValidIndex(Index) || Placed[Index].bSpent || !Thing || !Mode || !Who) { return; }
	FPlaced& One = Placed[Index];
	const FVector At = Thing->GetActorLocation();
	UGloamFx* Fx = UGloamFx::Get(this);
	const float Few = FMath::Clamp(GloamRules::FoeBudget(Mode->GetFloorInfo().Floor) * 0.10f, 2.5f, 6.f);
	const FName Id = One.Errand;
	One.bSpent = true;
	switch (One.What)
	{
	case EWhat::Parts:
	{
		const EGloamPart Part = One.Part;
		const int32 Count = One.Count;
		if (!Who->Change([Part, Count](FGloamHeroSave& Data) { GloamParts::Add(Data, Part, Count); return true; })) { break; }
		FGloamDeed Deed;
		Deed.What = EGloamDeed::PartFound;
		Deed.Part = Part;
		Deed.Count = Count;
		Deed.At = At;
		GloamDeeds::Tell(this, Deed);
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(GloamErrands::TaskLine(Who->Data(), Id), Amber); }
		if (Fx) { Fx->Cue(EGloamCue::Pickup, At); }
		Thing->Destroy();
		return;
	}
	case EWhat::Lamp:
		Thing->SetReady(false);
		Thing->SetLight(Glass, 0.f);
		if (Fx) { Fx->Cue(EGloamCue::GutterOut, At); Fx->Motes(EGloamMote::Smoke, At + FVector(0.0, 0.0, 150.0), FVector::UpVector, 24, 120.f, 0.5f); }
		Mode->SpawnPack(At, 600.f, 1050.f, Few, true);                        // the dark comes nearer when it goes out
		break;
	case EWhat::Lock:
	{
		// Its place makes its number: what lies in it is the same whenever it is opened.
		GloamFinds::FGiver Giver;
		Giver.Who = GloamDice::EWho::Errand;
		Giver.Which = Mode->Info.ToIndex(Mode->Info.WorldToCell(At));
		Giver.Kind = GloamFinds::EGiver::Chest;
		Giver.Count = 2;
		Giver.AtLeast = EGloamRarity::Etched;
		Mode->OneStoried.Offer(Mode->Holds, Giver);
		Mode->OnChestUsed(Thing, Wizard, Giver);
		if (Fx) { Fx->Cue(EGloamCue::Bell, At, 0.7f); }
		Mode->SpawnPack(At, 600.f, 1050.f, Few, true);
		break;
	}
	case EWhat::Bell:
		// It is counted where all bells are heard: GloamTell told of this one just before.
		Thing->SetReady(false);
		Thing->Shudder(0.8f);
		Thing->SetLight(Teal, 40.f, 900.f);
		if (Fx) { Fx->Cue(EGloamCue::OmenToll, At, 0.9f + 0.16f * Rung.Num()); Fx->Ring(At, 460.f, 0.7f, EGloamElement::Brine); }
		Mode->SpawnPack(At, 650.f, 1100.f, Few, true);
		return;
	case EWhat::Coat:
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Caption(FText::FromString(Who->Data().HeroName), LOCTEXT("CoatName", "There is a name sewn in. It is Marrow's writing, and not Marrow's name.")); }
		if (Fx) { Fx->Cue(EGloamCue::Pickup, At); }
		Thing->Destroy();
		break;
	default:
		if (Fx) { Fx->Cue(EGloamCue::PickupStoried, At); Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 30, 260.f, 0.6f, 1.2f, Amber); }
		Thing->Destroy();
		break;
	}
	Did(Id);
}

void UGloamErrands::TickThings(float Seconds)
{
	using namespace GloamErrandsBelowLocal;
	AGloamGameMode* Mode = Delve();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Mode || !Wizard) { return; }

	// What ends with the event of the floor.
	if (!bEventSeen && Mode->Event && Mode->Event->GetState() == EGloamEventState::Won)
	{
		bEventSeen = true;
		const EGloamEvent Kind = Mode->Event->GetKind();
		if (Kind == EGloamEvent::Smuggler) { Did(Marrow1); }
		else if (Kind == EGloamEvent::SealedCabinet || Kind == EGloamEvent::SunkenVault) { Did(Marrow2); }
		for (FPlaced& One : Placed) { if (!One.Thing.IsValid() && One.Errand != Tobit2) { One.bSpent = true; } }
	}

	for (int32 Index = 0; Index < Placed.Num(); ++Index)
	{
		FPlaced& One = Placed[Index];
		if (One.bSpent) { continue; }
		if (One.Nook != INDEX_NONE && Mode->Builder && One.Nook < Mode->Builder->NumNooks() && Mode->Builder->IsNookOpen(One.Nook))
		{
			One.Nook = INDEX_NONE;
			One.MarkAt = One.At;
			if (AGloamUsable* Thing = One.Thing.Get())
			{
				Thing->SetActorHiddenInGame(false);
				Thing->SetReady(true);
				Thing->SetLight(Amber, 20.f, 500.f);
			}
		}
		if (One.What != EWhat::Depth) { continue; }
		const bool bNear = Wizard->IsUp() && FVector::DistSquared2D(Wizard->GetActorLocation(), One.At) < FMath::Square(DepthReach);
		if (!bNear) { One.Stood = 0.f; continue; }
		if (One.Stood <= 0.f)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(One.At, DepthReach * 1.3f, DepthSeconds, EGloamElement::Brine); Fx->Cue(EGloamCue::WispChime, One.At); }
			if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("DepthStand", "Stand here until the line has run out"), Teal); }
		}
		One.Stood += Seconds;
		if (One.Stood < DepthSeconds) { continue; }
		One.bSpent = true;
		if (AGloamUsable* Thing = One.Thing.Get()) { Thing->SetLight(Teal, 5.f); }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::LampLit, One.At, 1.2f); Fx->Motes(EGloamMote::Glint, One.At, FVector::UpVector, 30, 320.f, 0.4f, 1.2f, Teal); }
		Did(One.Errand);
		break;                                              // Did may change what is carried; the rest has time until the next beat
	}
}

// ---------------------------------------------------------------- Bosses

void UGloamErrands::TickBoss(float Seconds)
{
	using namespace GloamErrandsBelowLocal;
	if (GuestLeft > 0.f && (GuestLeft -= Seconds) <= 0.f)
	{
		if (AGloamMooringPerson* Tobit = Guest.Get())
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Burst(Tobit->GetActorLocation(), 130.f, EGloamElement::Brine, 0.6f); Fx->Cue(EGloamCue::SmokePuff, Tobit->GetActorLocation()); }
			Tobit->Destroy();
		}
	}
	AGloamGameMode* Mode = Delve();
	const UGloamHero* Who = Hero();
	if (!Mode || !Who || !Mode->GetFloorInfo().bBossFloor) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (!bWarned)
	{
		if ((FightFor += Seconds) < 2.5f) { return; }           // after the name of the floor has been read
		bWarned = true;
		FightFor = 0.f;
		const FText Line = GloamErrands::Chose(Who->Data(), Tobit2) == 1 && Mode->Boss.IsValid() ? GloamErrands::WeakMoment(Info.BossKind) : FText::GetEmpty();
		UGloamUi* Ui = Line.IsEmpty() ? nullptr : UGloamUi::Get(this);
		if (Ui) { Ui->Caption(GloamRules::FolkName(EGloamFolk::Tobit), Line, true); }      // it is about this very fight
	}
	AGloamFoe* Foe = Mode->GetBoss();
	if (!Foe || Foe->IsEntering()) { return; }
	FightFor += Seconds;
	if (FightFor >= TobitAfter && GloamErrands::TobitWaits(Who->Data(), Info.Floor)) { TobitComes(*Mode, *Foe); }
}

void UGloamErrands::TobitComes(AGloamGameMode& Mode, AGloamFoe& Boss)
{
	using namespace GloamErrandsBelowLocal;
	UGloamGuard* Guard = UGloamGuard::Get(this);
	UGloamHero* Who = Hero();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Guard || !Who || !Wizard || !Wizard->IsUp()) { return; }
	const int32 Floor = Mode.GetFloorInfo().Floor;
	if (!Who->Change([Floor](FGloamHeroSave& Data) { return GloamErrands::NoteTobitCame(Data, Floor); })) { return; }

	// Beside the hero, on the side away from the boss.
	const FVector Hers = Wizard->GetActorLocation();
	const FVector Way = (Hers - Boss.GetActorLocation()).GetSafeNormal2D();
	FVector At = Mode.ClampToFloor(FVector(Hers.X, Hers.Y, 0.0), FVector(Hers.X, Hers.Y, 0.0) + Way.RotateAngleAxis(50.0, FVector::UpVector) * 260.0);
	Mode.Flow.FindFreeNear(At, 45.f, At);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AGloamMooringPerson* Tobit = GetWorld()->SpawnActor<AGloamMooringPerson>(AGloamMooringPerson::StaticClass(), FVector(At.X, At.Y, 90.0), (-Way).Rotation(), Params))
	{
		Tobit->BeFolk(EGloamFolk::Tobit);
		Tobit->SetActorEnableCollision(false);                  // nobody gets stuck on him in the middle of a fight
		Tobit->Speak(3.f);
		Guest = Tobit;
		GuestLeft = TobitStays;
	}
	Guard->FillBars(1.f / 3.f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(At + FVector(0.0, 0.0, 60.0), 200.f, EGloamElement::Brine);
		Fx->Beam(At + FVector(0.0, 0.0, 110.0), Boss.GetActorLocation(), 14.f, 0.5f, EGloamElement::Brine);
		Fx->Cue(EGloamCue::HarpoonHit, Boss.GetActorLocation());
	}
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Caption(GloamRules::FolkName(EGloamFolk::Tobit), LOCTEXT("TobitHere", "One more dive, I said. This is the one. Hit it where I did."), true); }
}

// ---------------------------------------------------------------- For the game mode

void UGloamErrands::ShapeFloor(FGloamLayout& Plan, int32 Floor, EGloamBiome Biome) const
{
	using namespace GloamErrandsBelowLocal;
	const UGloamHero* Who = Hero();
	if (!Who || Floor % GloamConst::BossEvery == 0) { return; }
	const bool bBarrels = GloamErrands::IsCarried(Who->Data(), Bram4);
	const bool bWater = GloamErrands::IsCarried(Who->Data(), Tobit4);
	const auto Force = [&Plan, Biome](std::initializer_list<EGloamRoomSet> Any)
	{
		for (const EGloamRoomSet Set : Any) { if (Plan.Rooms.ContainsByPredicate([Set](const FGloamRoom& Room) { return Room.Set == Set; })) { return; } }
		for (const EGloamRoomSet Set : Any) { if (GloamLayouts::LivesIn(Set, Biome) && GloamLayouts::ForceSet(Plan, Set) != INDEX_NONE) { return; } }
	};
	// Both would ask for the same room, so with both it is one today and the other tomorrow.
	if (bBarrels && (!bWater || Floor % 2 == 0)) { Force({ EGloamRoomSet::OilStore, EGloamRoomSet::BarrelRun }); }
	else if (bWater) { Force({ EGloamRoomSet::Pool }); }
}

EGloamEvent UGloamErrands::WantsEvent(int32 Floor) const
{
	const UGloamHero* Who = Hero();
	return Who && Floor >= GloamErrandsBelowLocal::SmugglerFrom && GloamErrands::IsCarried(Who->Data(), GloamErrandsBelowLocal::Marrow1) ? EGloamEvent::Smuggler : EGloamEvent::None;
}

void UGloamErrands::AddMarks(TArray<FVector>& OutAt) const
{
	const AGloamGameMode* Mode = Delve();
	const UGloamHero* Who = Hero();
	if (!Mode || !Who || Mode->IsAtMooring() || !Mode->IsFloorReady()) { return; }
	for (const FPlaced& One : Placed) { if (!One.bSpent && GloamErrands::IsCarried(Who->Data(), One.Errand)) { OutAt.Add(One.MarkAt); } }
	for (const FHunted& One : Hunted) { if (const AGloamFoe* Foe = One.Foe.Get(); Foe && Foe->IsUp()) { OutAt.Add(Foe->GetActorLocation()); } }
	if (Mode->Builder && GloamErrands::ShowsSecrets(Who->Data(), Mode->GetFloorInfo().Floor))
	{
		for (int32 Index = 0; Index < Mode->Builder->NumNooks(); ++Index)
		{
			if (!Mode->Builder->IsVault(Index) && !Mode->Builder->IsNookOpen(Index)) { OutAt.Add(Mode->Builder->NookWall(Index)); }
		}
	}
}

float UGloamErrands::XpShare() const
{
	const UGloamHero* Who = Hero();
	const AGloamGameMode* Mode = Delve();
	return Who && Mode ? GloamErrands::FreshXp(Who->Data(), FreshFloor > 0 && Mode->GetFloorInfo().Floor == FreshFloor) : 1.f;
}

void UGloamErrands::BringHome()
{
	const UGloamHero* Who = Hero();
	const AGloamGameMode* Mode = Delve();
	const float Share = Who ? GloamErrands::BellBrings(Who->Data()) : 0.f;
	if (Share <= 0.f || !Mode) { return; }
	TArray<AGloamPickup*> Left;
	for (TActorIterator<AGloamPickup> It(GetWorld()); It; ++It) { Left.Add(*It); }
	FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), 0xBE11u)));
	int32 Count = 0;
	for (AGloamPickup* One : Left) { Count += IsValid(One) && One->GoHome(Share, Dice) ? 1 : 0; }
	UGloamUi* Ui = Count > 0 ? UGloamUi::Get(this) : nullptr;
	if (Ui) { Ui->Toast(LOCTEXT("BellBrought", "The bell has brought some of what you left lying"), GloamErrandsBelowLocal::Amber); }
}

FText UGloamErrands::LineFor(EGloamFolk Who)
{
	const UGloamHero* Life = Hero();
	if (!Life || Who >= EGloamFolk::Count) { return FText::GetEmpty(); }
	if (Calls[GloamIndex(Who)]++ % 3 != 0) { return FText::GetEmpty(); }          // in between they have their usual lines
	TArray<TPair<FName, FText>, TInlineAllocator<GloamErrands::PerPerson>> Lines;
	for (int32 Number = 1; Number <= GloamErrands::PerPerson; ++Number)
	{
		const GloamErrands::FErrand* Row = GloamErrands::Find(GloamErrands::IdOf(Who, Number));
		const int32 Choice = Row ? GloamErrands::Chose(Life->Data(), Row->Id) : 0;
		if (Choice > 0 && !Row->After[Choice - 1].IsEmpty()) { Lines.Emplace(Row->Id, Row->After[Choice - 1]); }
	}
	if (Lines.Num() == 0) { return FText::GetEmpty(); }
	int32 Pick = (Calls[GloamIndex(Who)] / 3 + Life->Data().MooringVisits) % Lines.Num();
	if (Lines.Num() > 1 && Lines[Pick].Key == Saying) { Pick = (Pick + 1) % Lines.Num(); }
	Saying = Lines[Pick].Key;
	return Lines[Pick].Value;
}

// ---------------------------------------------------------------- At home

void UGloamErrands::ArriveHome()
{
	using namespace GloamErrandsBelowLocal;
	Forget();
	bFromHome = true;
	Visited = EGloamFolk::Count;
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	Who->Change([](FGloamHeroSave& Data) { return GloamErrands::AtHome(Data); });
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	if (UGloamStash* Chest = Game ? Game->GetStash() : nullptr) { Chest->Grow(GloamErrands::StashRoom(Who->Data())); }
	SetTheTable();
	int32 News = 0;
	EGloamFolk From = EGloamFolk::Count;
	for (int32 Index = 0; Index < GloamCount<EGloamFolk>(); ++Index)
	{
		if (GloamErrands::HasNews(Who->Data(), static_cast<EGloamFolk>(Index))) { ++News; From = static_cast<EGloamFolk>(Index); }
	}
	UGloamUi* Ui = News > 0 && GloamFirsts::IsHere(this, EGloamFirst::Errands) ? UGloamUi::Get(this) : nullptr;
	if (Ui)
	{
		Ui->Toast(News == 1 ? FText::Format(LOCTEXT("NewsOne", "{0} wants a word with you"), GloamRules::FolkName(From))
			: News == GloamCount<EGloamFolk>() ? LOCTEXT("NewsAll", "All five want a word with you") : FText::Format(LOCTEXT("NewsSome", "{0} of the five want a word with you"), News), Amber);
	}
}

bool UGloamErrands::HasPage(EGloamFolk Who) const
{
	const UGloamHero* Life = Hero();
	return Life && !GloamErrands::NowOf(Life->Data(), Who).IsNone();
}

void UGloamErrands::Ended(FName Id, int32 Choice)
{
	using namespace GloamErrandsBelowLocal;
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	if (GloamErrands::WearsCoat(Who->Data()) && !OwnsCoat())
	{
		if (UGloamHarbour* Harbour = UGloamHarbour::Get(this)) { Harbour->Change([](FGloamHarbourSave& Data) { Data.HeardLines.Add(CoatKept); return true; }); }
	}
	UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	if (UGloamStash* Chest = Game ? Game->GetStash() : nullptr) { Chest->Grow(GloamErrands::StashRoom(Who->Data())); }
	if (UGloamHarbour* Harbour = UGloamHarbour::Get(this)) { Harbour->RefreshLasting(); }
	if (Game) { Game->SaveHero(false); }
	SetTheTable();
	FGloamDeed Deed;
	Deed.What = EGloamDeed::ErrandEnded;
	Deed.Id = Id;
	Deed.Count = Choice;
	GloamDeeds::Tell(this, Deed);
}

void UGloamErrands::SetTheTable()
{
	using namespace GloamErrandsBelowLocal;
	for (const TWeakObjectPtr<AActor>& One : Table) { if (AActor* Thing = One.Get()) { Thing->Destroy(); } }
	Table.Reset();
	const AGloamGameMode* Mode = Delve();
	const UGloamHero* Who = Hero();
	if (!Mode || !Who || !Mode->IsAtMooring()) { return; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const FGloamFolkPlace& Place : GloamMooring::Folk())
	{
		const FVector Front = FRotator(0.0, Place.Yaw, 0.0).Vector();
		const FVector Right(-Front.Y, Front.X, 0.0);
		for (int32 Index = 0; Index < GloamErrands::PerPerson; ++Index)
		{
			const int32 Choice = GloamErrands::Chose(Who->Data(), GloamErrands::IdOf(Place.Who, Index + 1));
			if (Choice == 0) { continue; }
			const FSight& Sight = Sights[GloamIndex(Place.Who)][Index][Choice - 1];
			const FVector At = Place.At + Right * SightSpots[Index].X + Front * SightSpots[Index].Y;
			AGloamErrandThing* Thing = GetWorld()->SpawnActor<AGloamErrandThing>(AGloamErrandThing::StaticClass(), FVector(At.X, At.Y, 0.0), FRotator(0.f, Place.Yaw + 14.f * (Index - 2), 0.f), Params);
			if (!Thing) { continue; }
			Thing->Configure(EGloamUsable::Loot);
			Thing->Show(FName(Sight.Mesh), Sight.Largest);
			Thing->SetReady(false);
			Table.Add(Thing);
		}
	}
}

// ---------------------------------------------------------------- The coat

bool UGloamErrands::OwnsCoat() const
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	return Harbour && Harbour->Data().HeardLines.Contains(GloamErrandsBelowLocal::CoatKept);
}

// A short cape on the back, cut from the cloth of the theatre. It hangs on the spine, so it leans and rolls with the hero.
void UGloamErrands::WearCoat()
{
	const UGloamHero* Who = Hero();
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	UGloamBody* Figure = Wizard ? Wizard->GetBody() : nullptr;
	const bool bWanted = Who && Figure && Figure->IsDressed() && Wizard->IsUp() && GloamErrands::CoatOn(Who->Data()) && (OwnsCoat() || GloamErrands::WearsCoat(Who->Data()));
	UStaticMeshComponent* Cape = Coat.Get();
	if (Cape && (!bWanted || Cape->GetOwner() != Wizard))
	{
		Cape->DestroyComponent();
		Coat.Reset();
		Cape = nullptr;
	}
	if (!bWanted || Cape) { return; }
	const FName Bone(TEXT("spine_04"));
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (!Assets || !Figure->DoesSocketExist(Bone) || Figure->Acting() != EGloamAct::None || !Wizard->GetVelocity().IsNearlyZero(5.0)) { return; }      // it is fitted while the hero stands

	const FGloamMesh Cloth = Assets->Find(TEXT("SM_StageCurtain"));
	if (!Cloth.Mesh) { return; }
	Cape = NewObject<UStaticMeshComponent>(Wizard);
	Cape->SetMobility(EComponentMobility::Movable);
	Cape->SetStaticMesh(Cloth.Mesh);
	if (Cloth.Material) { Cape->SetMaterial(0, Cloth.Material); }
	Cape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cape->SetCanEverAffectNavigation(false);
	Cape->SetGenerateOverlapEvents(false);
	Cape->SetupAttachment(Figure, Bone);
	Cape->RegisterComponent();

	// The curtain is 40 x 400 x 340 cm and stands on its foot. Here it is as wide as the shoulders and reaches to the knees.
	const float Half = Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Front = Wizard->GetActorForwardVector().GetSafeNormal2D();
	const FVector Spine = Figure->GetSocketLocation(Bone);
	const double Feet = Wizard->GetActorLocation().Z - Half;
	const double Top = FMath::Max(Spine.Z + 14.0, Feet + 90.0);
	const double Tall = (Top - Feet) * 0.70;
	const FVector At = FVector(Spine.X, Spine.Y, Top - Tall) - Front * 19.0;
	const FTransform Hang(FRotationMatrix::MakeFromXZ(-Front, FVector::UpVector).ToQuat(), At, FVector(0.22, 0.125, Tall / 340.0));
	Cape->SetWorldTransform(Cloth.Fix * Hang);
	Coat = Cape;
}

// ---------------------------------------------------------------- For the tours

bool UGloamErrands::WalkToNext()
{
	AGloamGameMode* Mode = Delve();
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Mode || !Wizard) { return false; }
	TArray<FVector> Marks;
	for (const FPlaced& One : Placed)
	{
		if (One.bSpent) { continue; }
		if (One.Nook != INDEX_NONE) { Mode->OpenNook(One.Nook); }
		Marks.Add(One.At);
	}
	for (const FHunted& One : Hunted) { if (const AGloamFoe* Foe = One.Foe.Get(); Foe && Foe->IsUp()) { Marks.Add(Foe->GetActorLocation()); } }
	if (Marks.Num() == 0) { return false; }
	FVector Spot = Marks[0] + FVector(-130.0, -110.0, 0.0);
	Mode->Flow.FindFreeNear(Spot, 50.f, Spot);
	const float Half = Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	return Wizard->TeleportTo(FVector(Spot.X, Spot.Y, Half + 5.0), Wizard->GetActorRotation(), false, true);
}

#if !UE_BUILD_SHIPPING
namespace GloamErrandsConsole
{
	UGloamErrands* Of(UWorld* World)
	{
		UGloamErrands* All = UGloamErrands::Get(World);
		if (!All || !UGloamGameInstance::HeroOf(World)) { UE_LOG(LogGloam, Display, TEXT("Errands need a hero who is in the game")); return nullptr; }
		return All;
	}

	// Whatever an end asks to be chosen: the first that will do.
	GloamErrands::FEnd AnyEnd(const FGloamHeroSave& Data, FName Id, int32 Choice)
	{
		GloamErrands::FEnd With;
		With.Lens = EGloamLens::Ember;
		const TArray<int32> Fives = GloamErrands::StepFiveItems(Data);
		if (GloamErrands::Wants(Id, Choice) == GloamErrands::EWants::ItemFive && Fives.Num() > 0) { With.PackIndex = Fives[0]; }
		for (const FGloamSetInfo& Set : GloamRules::Sets())
		{
			if (Set.ClassMask & (1ull << static_cast<uint32>(Data.HeroClass))) { With.Set = Set.Id; break; }
		}
		return With;
	}

	// Brings one errand to a stage whatever came before it. The ones before it end with their first choice.
	bool Bring(UGloamHero& Who, FName Id, int32 Stage, int32 Choice)
	{
		const GloamErrands::FErrand* Row = GloamErrands::Find(Id);
		if (!Row) { return false; }
		return Who.Change([Row, Stage, Choice](FGloamHeroSave& Data)
		{
			Data.DeepestFloor = FMath::Max(Data.DeepestFloor, GloamErrands::FirstFloor);
			for (int32 Number = 1; Number < Row->Number; ++Number)
			{
				FGloamErrandState& Before = Data.Errands.FindOrAdd(GloamErrands::IdOf(Row->Who, Number));
				if (Before.Stage == GloamErrands::Ended) { continue; }
				Before.Stage = GloamErrands::Ended;
				Before.Choice = 1;
				Before.Have = 0;
			}
			for (int32 Number = 1; Number < Row->Number; ++Number) { Data.Errands.FindChecked(GloamErrands::IdOf(Row->Who, Number)).SinceFloor = 0; }
			FGloamErrandState& State = Data.Errands.FindOrAdd(Row->Id);
			const int32 Wanted = FMath::Clamp(Stage, 0, static_cast<int32>(GloamErrands::Ended));
			State.Stage = FMath::Min(Wanted, static_cast<int32>(GloamErrands::Done));
			State.Choice = 0;
			State.Have = State.Stage == GloamErrands::Done ? Row->Need : 0;
			State.SinceFloor = 1;
			if (State.Stage == GloamErrands::Done)
			{
				if (Row->bBring) { GloamErrands::GiveWhatIsAsked(Data, Row->Id); }
				// Two Paths knows only what was felled, so it is felled here.
				const EGloamSpell Skill = GloamPaths::Skills().Num() > 0 ? GloamRules::Class(Data.HeroClass).Spells[1] : EGloamSpell::None;
				if (Row->Id == FName(TEXT("Pell3")) && Skill != EGloamSpell::None)
				{
					State.Stage = GloamErrands::Carried;
					for (int32 Path = 1; Path <= 2; ++Path) { for (int32 Kill = 0; Kill < Row->Need; ++Kill) { GloamErrands::CountPathKill(Data, Skill, Path); } }
				}
			}
			if (Wanted == GloamErrands::Ended)
			{
				// The real end, with all that it gives. A full satchel must not stop the command: then only the choice is set.
				const int32 Way = FMath::Clamp(Choice, 1, 2);
				if (!GloamErrands::End(Data, Row->Id, Way, AnyEnd(Data, Row->Id, Way)))
				{
					FGloamErrandState& Forced = Data.Errands.FindOrAdd(Row->Id);
					Forced.Stage = GloamErrands::Ended;
					Forced.Choice = Way;
					Forced.Have = 0;
					Forced.SinceFloor = Data.DeepestFloor;
				}
			}
			// Room for it: whoever carries three already puts back the others of this kind.
			for (const FName Other : GloamErrands::CarriedOnes(Data))
			{
				if (Other != Row->Id && GloamErrands::CountCarried(Data) > GloamErrands::MostCarried) { Data.Errands.FindChecked(Other).Stage = GloamErrands::Open; }
			}
			GloamErrands::Repair(Data);
			return true;
		});
	}

	void ErrandCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamErrands* All = Of(World);
		if (!All) { return; }
		UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		const FName Id = Args.Num() > 0 ? FName(*Args[0]) : FName();
		if (!GloamErrands::Find(Id))
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Errand <Orla1..Tobit5> <0 open | 1 carried | 2 done | 3 ended> [choice 1 or 2]. Now:"));
			for (const GloamErrands::FErrand& Row : GloamErrands::All())
			{
				UE_LOG(LogGloam, Display, TEXT("  %-8s stage %d, choice %d, %d of %d  %s"), *Row.Id.ToString(), GloamErrands::StageOf(Who->Data(), Row.Id), GloamErrands::Chose(Who->Data(), Row.Id),
					GloamErrands::HaveOf(Who->Data(), Row.Id), Row.Need, *Row.Name.ToString());
			}
			return;
		}
		const int32 Stage = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 1;
		const int32 Choice = Args.Num() > 2 ? FCString::Atoi(*Args[2]) : 1;
		if (!Bring(*Who, Id, Stage, Choice)) { return; }
		if (Stage == GloamErrands::Ended) { All->Ended(Id, Choice); }
		UE_LOG(LogGloam, Display, TEXT("%s is at stage %d, choice %d"), *Id.ToString(), GloamErrands::StageOf(Who->Data(), Id), GloamErrands::Chose(Who->Data(), Id));
	}

	void PageCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamErrands* All = Of(World);
		UGloamUi* Ui = All ? UGloamUi::Get(World) : nullptr;
		if (!Ui) { return; }
		const int64 Which = Args.Num() > 0 ? StaticEnum<EGloamFolk>()->GetValueByNameString(Args[0]) : 0;
		if (Which < 0 || Which >= static_cast<int64>(EGloamFolk::Count)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Errands.Page <Orla|Bram|Pell|Marrow|Tobit>")); return; }
		All->Visit(static_cast<EGloamFolk>(Which));
		Ui->CloseScreen();
		Ui->OpenScreen(EGloamScreen::Errand);
	}

	void PlaceCommand(const TArray<FString>& Args, UWorld* World) { if (UGloamErrands* All = Of(World)) { All->PlaceAll(); } }
	void NextCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamErrands* All = Of(World);
		if (All && !All->WalkToNext()) { UE_LOG(LogGloam, Display, TEXT("Nothing of an errand is left on this floor")); }
	}

	void ResetCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamErrands* All = Of(World);
		if (!All) { return; }
		UGloamGameInstance::HeroOf(World)->Change([](FGloamHeroSave& Data) { Data.Errands.Reset(); return true; });
		All->SetTheTable();
	}

	void EndAllCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamErrands* All = Of(World);
		if (!All) { return; }
		const int32 Choice = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 2) : 1;
		UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		for (const GloamErrands::FErrand& Row : GloamErrands::All()) { Bring(*Who, Row.Id, GloamErrands::Ended, Choice); }
		All->Ended(TEXT("Tobit5"), Choice);
	}

	FAutoConsoleCommandWithWorldAndArgs ErrandConsole(TEXT("Gloam.Errand"), TEXT("Brings an errand to a stage: Gloam.Errand Orla1 2, Gloam.Errand Bram4 3 2. Changes the saved hero. Without words: a list"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ErrandCommand));
	FAutoConsoleCommandWithWorldAndArgs PageConsole(TEXT("Gloam.Errands.Page"), TEXT("Opens the errand page of one of the five: Gloam.Errands.Page Bram"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PageCommand));
	FAutoConsoleCommandWithWorldAndArgs PlaceConsole(TEXT("Gloam.Errands.Place"), TEXT("Puts what the carried errands need on this floor"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PlaceCommand));
	FAutoConsoleCommandWithWorldAndArgs NextConsole(TEXT("Gloam.Errands.Next"), TEXT("The hero stands beside the next thing of an errand on this floor"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&NextCommand));
	FAutoConsoleCommandWithWorldAndArgs ResetConsole(TEXT("Gloam.Errands.Reset"), TEXT("Forgets all errands of this hero"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ResetCommand));
	FAutoConsoleCommandWithWorldAndArgs EndAllConsole(TEXT("Gloam.Errands.EndAll"), TEXT("All 25 have ended with this choice: Gloam.Errands.EndAll 2. Changes the saved hero"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&EndAllCommand));
}
#endif

#undef LOCTEXT_NAMESPACE
