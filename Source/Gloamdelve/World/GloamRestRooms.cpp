#include "GloamRestRooms.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamDoors.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamWild.h"
#include "Rules/GloamFloorCodec.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

#if __has_include("GloamMeetings.h")
#include "GloamMeetings.h"
#define GLOAM_HAS_MEETINGS 1
#else
#define GLOAM_HAS_MEETINGS 0
#endif

#define LOCTEXT_NAMESPACE "GloamRestRooms"

namespace GloamRestRoomsLocal
{
	const FLinearColor Warm(1.f, 0.52f, 0.2f);
	constexpr float FireCandela = 60.f;
	constexpr float OfferFar = 230.f;                   // from the fire to a gift
	constexpr double Unseen = 2600.0;                   // cm: only foes further away than this change their rooms
	constexpr float DarkSeconds = 1.6f;                 // while he sits the lamps are low, and they move
	const FName HiddenRoomId(TEXT("HiddenRoom"));

	int32 VisitOf(const UGloamHero& Hero) { return Hero.Data().FloorVisits; }
}

// ---------------------------------------------------------------- The gifts

const TArray<GloamRestGifts::FGift>& GloamRestGifts::All()
{
	static const TArray<FGift> Table =
	{
		{ TEXT("LightFeet"),   LOCTEXT("LightFeet", "Light feet: 8% faster"),                              EGloamStat::MoveSpeed, 0.08f, false },
		{ TEXT("WarmBelly"),   LOCTEXT("WarmBelly", "A warm belly: 10% more health"),                      EGloamStat::Health, 0.10f, true },
		{ GloamRestRoomsLocal::HiddenRoomId, LOCTEXT("Hidden", "A drawing in the ash: the way to a hidden room"), EGloamStat::Count, 0.f, false },
		{ TEXT("SteadyHand"),  LOCTEXT("SteadyHand", "A steady hand: 6% more critical blows"),              EGloamStat::CritChance, 0.06f, false },
		{ TEXT("LongBreath"),  LOCTEXT("LongBreath", "A long breath: 25% more gauge back"),                 EGloamStat::ManaRegen, 0.25f, false },
		{ TEXT("QuickHeels"),  LOCTEXT("QuickHeels", "Quick heels: the dodge is back 20% sooner"),          EGloamStat::DodgeRecharge, 0.20f, false },
		{ TEXT("DryCoat"),     LOCTEXT("DryCoat", "A dry coat: 20% more armor"),                          EGloamStat::Armour, 0.20f, true },
		{ TEXT("LuckyPenny"),  LOCTEXT("LuckyPenny", "A lucky penny: 20% more luck"),                       EGloamStat::Luck, 0.20f, false },
		{ TEXT("HotIron"),     LOCTEXT("HotIron", "Hot iron: 10% more damage"),                            EGloamStat::SpellPower, 0.10f, false },
		{ TEXT("ClearHead"),   LOCTEXT("ClearHead", "A clear head: skills are back 10% sooner"),            EGloamStat::CooldownCut, 0.10f, false },
		{ TEXT("NimbleFingers"), LOCTEXT("NimbleFingers", "Nimble fingers: 10% quicker blows and spells"),  EGloamStat::CastSpeed, 0.10f, false },
		{ TEXT("RedThread"),   LOCTEXT("RedThread", "A red thread: every kill heals 1% of your health"),    EGloamStat::HealthOnKill, 0.01f, true },
	};
	return Table;
}

const GloamRestGifts::FGift* GloamRestGifts::Find(FName Id) { return All().FindByPredicate([Id](const FGift& One) { return One.Id == Id; }); }

TArray<FName> GloamRestGifts::Draw(int32 Seed, bool bHidden)
{
	TArray<FName> Left;
	for (const FGift& One : All()) { if (bHidden || One.Id != GloamRestRoomsLocal::HiddenRoomId) { Left.Add(One.Id); } }
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x4E57u)));
	TArray<FName> Out;
	while (Out.Num() < Offered && Left.Num() > 0)
	{
		const int32 Index = Rng.RandRange(0, Left.Num() - 1);
		Out.Add(Left[Index]);
		Left.RemoveAt(Index);
	}
	return Out;
}

FGloamAffix GloamRestGifts::Line(const FGift& Gift, const FGloamSheet& Sheet)
{
	FGloamAffix Out;
	Out.Stat = Gift.Stat;
	Out.Value = Gift.Value;
	if (Gift.bOfWhole) { Out.Value = FMath::Max(1.f, Gift.Value * (Gift.Stat == EGloamStat::Armour ? Sheet.Armour : Sheet.MaxHealth)); }
	// Damage as a share of what he deals now, as the shrine does it: on top of 200% ten more would hardly be felt.
	if (Gift.Stat == EGloamStat::SpellPower) { Out.Value = Gift.Value * FMath::Max(1.f, Sheet.ElementScale[GloamIndex(EGloamElement::Force)]); }
	return Out;
}

// ---------------------------------------------------------------- The room

AGloamRestRoom* AGloamRestRoom::Find(const UObject* WorldContext) { return GloamFindOne<AGloamRestRoom>(WorldContext); }

void AGloamRestRoom::Arrive(AGloamGameMode& InMode, const FGloamExtras& Extras)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamRestRoom* Me = InMode.GetWorld()->SpawnActor<AGloamRestRoom>(AGloamRestRoom::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return; }
	Me->Mode = &InMode;
	Me->Place = InMode.GetFloorInfo().CellToWorld(Extras.RestCell);
	Me->RoomNumber = Extras.RestRoom;
	Me->Build();
}

void AGloamRestRoom::Build()
{
	using namespace GloamRestRoomsLocal;
	Put(TEXT("SM_Moor_FirePit"), Place, 0.f);
	MakeBlock(Place + FVector(0.0, 0.0, 30.0), FVector(130.0, 130.0, 60.0), 45.f, true);
	Fire = MakeLight(nullptr, Place + FVector(0.0, 0.0, 130.0), Warm, FireCandela, 1200.f);
	// Two things to sit on, on the side the camera does not look over.
	for (const double Side : { -1.0, 1.0 }) { Put(TEXT("SM_SpecimenCrate"), Place + FVector(170.0, Side * 120.0, 0.0), static_cast<float>(Side) * 24.f, FVector(0.7, 1.1, 0.5)); }
	AGloamUsable* Thing = MakeHandle(Place, LOCTEXT("Sit", "Sit by the fire"), 240.f);
	Seat = Thing;
	if (Thing) { Thing->OnUsed.BindUObject(this, &AGloamRestRoom::OnSit); }
}

FIntPoint AGloamRestRoom::HiddenRoom() const
{
	// Once it is found its cells are open.
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FIntPoint* Cell = Info.Secrets.FindByPredicate([&Info](const FIntPoint& One) { return !Info.IsOpen(One); });
	return Cell ? *Cell : FIntPoint(-1, -1);
}

void AGloamRestRoom::OnSit(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (bSat || !Wizard) { return; }
	if (Mode->GetDanger() > 0.f && !Wizard->MayCallHome())
	{
		Tell(LOCTEXT("NotNow", "Not with somebody after you"));
		return;
	}
	bSat = true;
	Thing->SetReady(false);
	Wizard->AddTonic();
	Wizard->Perform(EGloamAct::Sit, 1.6f);
	MoveIn = GloamRestRoomsLocal::DarkSeconds * 0.5f;
	Mode->DimLights(0.15f, GloamRestRoomsLocal::DarkSeconds);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::Tonic, Place);
		Fx->Motes(EGloamMote::Ember, Place + FVector(0.0, 0.0, 60.0), FVector::UpVector, 40, 240.f, 0.6f, 1.2f);
	}
	Tell(LOCTEXT("Rested", "A tonic, and one of three things until the next hatch"));
	OfferGifts();
}

void AGloamRestRoom::OfferGifts()
{
	using namespace GloamRestRoomsLocal;
	if (bChosen || Offers.Num() > 0) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	// Drawn from the floor: leaving and coming back offers the same three.
	Offer = GloamRestGifts::Draw(Info.Seed, Info.Secrets.Num() > 0);
	if (HiddenRoom().X < 0 && Offer.Contains(HiddenRoomId))
	{
		// Found on the way here. One that is not among them takes its place.
		for (const GloamRestGifts::FGift& One : GloamRestGifts::All())
		{
			if (One.Id != HiddenRoomId && !Offer.Contains(One.Id)) { Offer[Offer.IndexOfByKey(HiddenRoomId)] = One.Id; break; }
		}
	}
	for (int32 Index = 0; Index < Offer.Num(); ++Index)
	{
		const GloamRestGifts::FGift* Gift = GloamRestGifts::Find(Offer[Index]);
		// Three places on the near side of the fire, as the camera sees it: left, middle, right.
		const double Angle = FMath::DegreesToRadians(double(GloamConst::CameraYaw) + 180.0 + (Index - 1) * 62.0);
		const FVector At = Place + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * OfferFar;
		USceneComponent* Holder = MakeSeat(nullptr, At + FVector(0.0, 0.0, 70.0), 0.f, FVector(0.5));
		MakeBody(Holder, TEXT("SM_WispLantern"));
		OfferSeats.Add(Holder);
		AGloamUsable* Thing = Gift ? MakeHandle(At, Gift->Name, 130.f) : nullptr;
		Offers.Add(Thing);
		if (!Thing) { continue; }
		Thing->SetLight(Warm, 9.f, 300.f);
		Thing->OnUsed.BindUObject(this, &AGloamRestRoom::OnGift, Index);
	}
}

void AGloamRestRoom::OnGift(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const GloamRestGifts::FGift* Gift = Offer.IsValidIndex(Index) ? GloamRestGifts::Find(Offer[Index]) : nullptr;
	if (bChosen || !Hero || !Gift) { return; }
	bChosen = true;
	for (const TWeakObjectPtr<AGloamUsable>& One : Offers)
	{
		if (One.IsValid()) { One->SetReady(false); One->SetLight(FLinearColor::White, 0.f); }
	}
	for (USceneComponent* Holder : OfferSeats) { if (Holder) { Holder->SetVisibility(false, true); } }
	const FName Id = Gift->Id;
	Hero->Change([Id](FGloamHeroSave& Data)
	{
		Data.Sides.RestGift = Id;
		Data.Sides.RestVisit = Data.FloorVisits;
		return true;
	});
	if (Gift->Stat < EGloamStat::Count) { Hero->AddBoon(GloamRestGifts::Line(*Gift, Hero->Sheet())); }
	Tell(FText::Format(LOCTEXT("Chosen", "{0}, until the next hatch"), Gift->Name));
	if (UGloamFx* Fx = GetFx())
	{
		Fx->CueUi(EGloamCue::MasteryGained);
		if (Wizard) { Fx->Motes(EGloamMote::Star, Wizard->GetActorLocation(), FVector::UpVector, 24, 260.f, 0.7f, 1.1f, GloamRestRoomsLocal::Warm); }
	}
}

void AGloamRestRoom::GiveAgain()
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || Hero->Data().Sides.RestVisit != GloamRestRoomsLocal::VisitOf(*Hero)) { return; }
	const GloamRestGifts::FGift* Gift = GloamRestGifts::Find(Hero->Data().Sides.RestGift);
	if (!Gift) { return; }
	bSat = bChosen = true;
	if (Seat.IsValid()) { Seat->SetReady(false); }
	if (Gift->Stat < EGloamStat::Count) { Hero->AddBoon(GloamRestGifts::Line(*Gift, Hero->Sheet())); }
}

int32 AGloamRestRoom::MoveSleepers()
{
	using namespace GloamRestRoomsLocal;
	const FGloamLayout& Floor = FGloamExtrasHand::Layout(*Mode);
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const AGloamDoors* Doors = AGloamDoors::Find(this);
	if (!Wizard || Info.bBossFloor) { return 0; }
	const FVector Here = Wizard->GetActorLocation();

	// Rooms that may change their guests: far from him, not the first one, and not behind the lock.
	TArray<int32> Rooms;
	for (int32 Index = 0; Index < Floor.Rooms.Num(); ++Index)
	{
		if (Index == Floor.StartRoom || Index == RoomNumber || (Doors && Doors->GetPlan().Wing.Rooms.Contains(Index))) { continue; }
		if (Floor.Rooms[Index].Cells.Num() < 4 || FVector::Dist2D(Info.CellToWorld(Floor.Rooms[Index].Centre), Here) < Unseen) { continue; }
		Rooms.Add(Index);
	}
	if (Rooms.Num() < 2) { return 0; }
	TMap<FIntPoint, int32> RoomOf;
	for (int32 Number = 0; Number < Rooms.Num(); ++Number) { for (const FIntPoint& Cell : Floor.Rooms[Rooms[Number]].Cells) { RoomOf.Add(Cell, Number); } }

	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x3EEDu)));
	const int32 Shift = Rng.RandRange(1, Rooms.Num() - 1);      // all by the same step, so every pack stays together
	int32 Moved = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsAwake() || Foe->IsBoss() || Foe->IsBuried()) { continue; }
		if (UGloamWild::IsLiving(*Foe)) { continue; }                // an animal goes where it likes
		const int32* From = RoomOf.Find(Info.WorldToCell(Foe->GetActorLocation()));
		if (!From) { continue; }
		const FGloamRoom& To = Floor.Rooms[Rooms[(*From + Shift) % Rooms.Num()]];
		const FVector Wanted = Info.CellToWorld(To.Cells[Rng.RandRange(0, To.Cells.Num() - 1)]) + FVector(Rng.FRandRange(-130.f, 130.f), Rng.FRandRange(-130.f, 130.f), 0.0);
		FVector Spot;
		if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(Wanted, Foe->GetSimpleCollisionRadius() + 10.f, Spot) || FVector::Dist2D(Spot, Here) < Unseen * 0.7) { continue; }
		Spot.Z = Foe->GetActorLocation().Z;
#if GLOAM_HAS_MEETINGS
		// Whoever walked a round or lay in wait would be back there in the next frame.
		UGloamMeetings::Leave(*Foe);
#endif
		if (Foe->TeleportTo(Spot, FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), false, true)) { ++Moved; }
	}
	UE_LOG(LogGloam, Log, TEXT("Rest room: %d sleepers changed their rooms"), Moved);
	return Moved;
}

void AGloamRestRoom::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode || !Mode->IsFloorReady() || FGloamExtrasHand::IsReopening(*Mode)) { return; }
	if (!bStarted)
	{
		bStarted = true;
		GiveAgain();
		if (bSat && !bChosen) { if (Seat.IsValid()) { Seat->SetReady(false); } OfferGifts(); }      // he had sat down and not yet chosen
	}
	Clock += DeltaTime;
	if (Fire) { Fire->SetIntensity(GloamRestRoomsLocal::FireCandela * (0.86f + 0.1f * FMath::Sin(Clock * 9.1f) + 0.06f * FMath::Sin(Clock * 23.7f))); }
	if (MoveIn > 0.f && (MoveIn -= DeltaTime) <= 0.f) { MoveSleepers(); }
	const AGloamWizard* Wizard = GetHero();
	if (!Wizard || FVector::DistSquared2D(Wizard->GetActorLocation(), Place) > FMath::Square(2200.0)) { return; }
	for (USceneComponent* Holder : OfferSeats) { if (Holder && !bChosen) { Holder->AddLocalRotation(FRotator(0.f, 40.f * DeltaTime, 0.f)); } }
	MoteClock -= DeltaTime;
	if (MoteClock > 0.f) { return; }
	MoteClock = 0.12f;
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Motes(EGloamMote::Ember, Place + FVector(0.0, 0.0, 45.0), FVector::UpVector, 2, 130.f, 0.35f, 1.f);
		if (FMath::FRand() < 0.3f) { Fx->Motes(EGloamMote::Smoke, Place + FVector(0.0, 0.0, 90.0), FVector::UpVector, 1, 90.f, 0.3f, 1.2f); }
	}
}

void AGloamRestRoom::AddMarks(TArray<FVector>& Out) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Mode || !Hero || !bChosen || Hero->Data().Sides.RestGift != GloamRestRoomsLocal::HiddenRoomId) { return; }
	const FIntPoint Cell = HiddenRoom();
	if (Cell.X >= 0) { Out.Add(Mode->GetFloorInfo().CellToWorld(Cell)); }
}

void AGloamRestRoom::Write(GloamFloorCodec::FWriter& Out) const
{
	Out.List("Rest");
	Out.Row();
	Out.Flag("Sat", bSat);
}

void AGloamRestRoom::Read(const GloamFloorCodec::FReader& In) { bSat = In.Row("Rest", 0).Flag("Sat"); }

#undef LOCTEXT_NAMESPACE
