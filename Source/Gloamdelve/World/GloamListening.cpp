#include "GloamListening.h"

#include "GloamDoors.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamPack.h"
#include "Rules/GloamTrades.h"
#include "World/GloamTradesHand.h"
#include "World/GloamWings.h"
#include "Engine/World.h"
#include "EngineUtils.h"

#define LOCTEXT_NAMESPACE "GloamListening"

namespace GloamListeningLocal
{
	constexpr float WeakShare = 0.3f;
	constexpr float WeakSeconds = 6.f;
	constexpr double Again = 20.0;                      // seconds until the same room is worth listening to again
}

AGloamListening* AGloamListening::Find(const UObject* WorldContext) { return GloamFindOne<AGloamListening>(WorldContext); }

void AGloamListening::Arrive(AGloamGameMode& InMode)
{
	if (!FGloamTradesHand::HasPlace(InMode) || InMode.GetFloorInfo().bBossFloor) { return; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamListening* Me = InMode.GetWorld()->SpawnActor<AGloamListening>(AGloamListening::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return; }
	Me->Mode = &InMode;
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	for (const FGloamDoorway& One : GloamWings::Doorways(FGloamExtrasHand::Layout(InMode)))
	{
		if (One.Inside.Num() == 0 || One.Outside.Num() == 0) { continue; }
		FDoor& Door = Me->Doors.AddDefaulted_GetRef();
		for (const FIntPoint& Cell : One.Inside) { Door.At += Info.CellToWorld(Cell); }
		for (const FIntPoint& Cell : One.Outside) { Door.At += Info.CellToWorld(Cell); }
		Door.At /= One.Inside.Num() + One.Outside.Num();
		Door.Way = FVector(One.Way().X, One.Way().Y, 0.0);  // from the room outwards
		Door.Room = One.Room;
		Door.Beyond = One.Beyond;
	}
}

bool AGloamListening::Hear(int32 Room)
{
	using namespace GloamListeningLocal;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const FGloamLayout& Floor = FGloamExtrasHand::Layout(*Mode);
	if (!Hero || !Floor.Rooms.IsValidIndex(Room)) { return false; }
	const int32 Grade = GloamTrades::GradeOf(FGloamTradesHand::Of(*Hero), GloamTrades::Listening);
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const TSet<FIntPoint> Cells(Floor.Rooms[Room].Cells);
	Shapes.Reset();
	int32 Sleeping = 0, Waiting = 0, Leading = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBuried() || !Cells.Contains(Info.WorldToCell(Foe->GetActorLocation()))) { continue; }
		FShape& One = Shapes.AddDefaulted_GetRef();
		One.At = Foe->GetActorLocation();
		One.High = Foe->GetSimpleCollisionHalfHeight();
		One.Who = UGloamPacks::IsLeader(*Foe) || Foe->IsElite() ? EWho::Leads : Foe->IsAwake() ? EWho::Waits : EWho::Sleeps;
		++(One.Who == EWho::Leads ? Leading : One.Who == EWho::Waits ? Waiting : Sleeping);
		if (Grade >= 5) { Dull.AddUnique(Foe); }
	}
	if (Shapes.Num() == 0) { return false; }
	ShowLeft = ShowSeconds;

	TArray<FText> Words;
	if (Sleeping > 0) { Words.Add(FText::Format(LOCTEXT("Sleep", "{0} asleep"), Sleeping)); }
	if (Waiting > 0) { Words.Add(FText::Format(LOCTEXT("Wait", "{0} awake"), Waiting)); }
	if (Leading > 0) { Words.Add(FText::Format(LOCTEXT("Lead", "{0} giving orders"), Leading)); }
	FText Line = FText::Join(LOCTEXT("Comma", ", "), Words);
	if (Grade >= 3)
	{
		int32 Chests = 0, Others = 0;
		for (TActorIterator<AGloamUsable> It(GetWorld()); It; ++It)
		{
			if (!It->CanUse() || !Cells.Contains(Info.WorldToCell(It->GetActorLocation()))) { continue; }
			++(It->GetKind() == EGloamUsable::SeaChest ? Chests : Others);
		}
		Line = Chests > 0 ? FText::Format(LOCTEXT("GuardChest", "{0}. They guard {1} {1}|plural(one=chest,other=chests)"), Line, Chests)
			: Others > 0 ? FText::Format(LOCTEXT("GuardThing", "{0}. Something stands there that hands can use"), Line) : FText::Format(LOCTEXT("GuardNothing", "{0}. They guard nothing"), Line);
	}
	Tell(Line, FLinearColor(0.62f, 0.72f, 1.f));
	if (UGloamFx* Fx = GetFx()) { Fx->CueUi(EGloamCue::MouseBurst); }
	return true;
}

void AGloamListening::Tick(float DeltaTime)
{
	using namespace GloamListeningLocal;
	Super::Tick(DeltaTime);
	if (!Mode || !Mode->IsFloorReady()) { return; }
	ShowLeft = FMath::Max(0.f, ShowLeft - DeltaTime);
	if (ShowLeft <= 0.f) { Shapes.Reset(); }
	for (int32 Index = Dull.Num() - 1; Index >= 0; --Index)
	{
		AGloamFoe* Foe = Dull[Index].Get();
		if (!Foe || !Foe->IsUp()) { Dull.RemoveAtSwap(Index); continue; }
		if (Foe->IsAwake()) { Foe->Weaken(WeakShare, WeakSeconds); Dull.RemoveAtSwap(Index); }      // nobody has given them a word yet
	}
	const AGloamWizard* Wizard = GetHero();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Wizard || !Hero || GloamTrades::GradeOf(FGloamTradesHand::Of(*Hero), GloamTrades::Listening) < 1) { bAtDoor = false; return; }
	if (Wizard->GetVelocity().SizeSquared2D() > FMath::Square(25.0)) { StoodFor = 0.f; bAtDoor = false; return; }

	// Which doorway, and which side of it he is not on. Looked for ten times a second, only while he stands.
	StoodFor += DeltaTime;
	LookClock -= DeltaTime;
	if (LookClock > 0.f) { return; }
	LookClock = 0.1f;
	const FVector Here = Wizard->GetActorLocation();
	const int32 Rooms = FGloamExtrasHand::Layout(*Mode).Rooms.Num();
	const double Now = GetWorld()->GetTimeSeconds();
	const FDoor* Best = nullptr;
	int32 Room = INDEX_NONE;
	double Least = FMath::Square(double(DoorReach));
	for (const FDoor& One : Doors)
	{
		const double Far = FVector::DistSquared2D(One.At, Here);
		if (Far >= Least) { continue; }
		const bool bOutside = ((Here - One.At) | One.Way) > 0.0;
		const int32 Behind = bOutside ? One.Room : One.Beyond;
		if (Behind < 0 || Behind >= Rooms) { continue; }     // a passage: whoever stands in it can see it
		const double* Before = Heard.Find(Behind);
		if (Before && Now - *Before < Again) { continue; }
		Least = Far;
		Best = &One;
		Room = Behind;
	}
	bAtDoor = Best && !Wizard->GetLocked();
	if (!bAtDoor || StoodFor < StandSeconds) { return; }
	Heard.Add(Room, Now);
	StoodFor = 0.f;
	if (Hear(Room)) { FGloamTradesHand::Learn(*Mode, GloamTrades::Listening, 1, true); }
	else { Tell(LOCTEXT("Still", "Not a sound from in there"), FLinearColor(0.62f, 0.72f, 1.f)); }
}

#undef LOCTEXT_NAMESPACE
