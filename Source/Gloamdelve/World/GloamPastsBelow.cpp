#include "World/GloamPastsBelow.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamParts.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamFloorThings.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamPartsBelow.h"
#include "World/GloamUsable.h"
#include "World/GloamWaysHand.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamPastsBelow"

namespace GloamPastsBelowLocal
{
	using namespace GloamPasts;

	constexpr float LookEvery = 0.25f;
	constexpr double ReadsWithin = 620.0;       // from the clue, in the same room
	constexpr float HintAfter = 6.f;            // seconds after the last line, so that nobody reads two at once
	constexpr float MostBlock = 90.f;           // half of what stands in the way: the rest of its cell stays free
	constexpr float SinkSeconds = 0.35f;
	constexpr double LotsApart = 120.0;
	const FLinearColor Candle(1.f, 0.62f, 0.28f);
	const FLinearColor Lore(0.86f, 0.80f, 0.66f);

	TWeakObjectPtr<AGloamPastsBelow> Live;

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }

	// Held things are modelled upright, as a hand holds them. Here they lie.
	bool Lies(FName Mesh) { return Mesh.ToString().StartsWith(TEXT("SM_Held")); }

	FTransform SeatOf(AActor& Who, FName Mesh, const FVector& At, float Yaw)
	{
		if (!Lies(Mesh)) { return FTransform(FRotator(0.f, Yaw, 0.f), At); }
		const FRotator Turn(90.f, Yaw, 0.f);
		FBox Size(ForceInit);
		bool bSolid = false;
		double Low = 0.0;
		if (GloamFloorThings::BoxOf(Who, Mesh, Size, bSolid)) { Low = Size.TransformBy(FTransform(Turn)).Min.Z; }
		return FTransform(Turn, At + FVector(0.0, 0.0, 2.0 - Low));
	}
}

AGloamPastsBelow::AGloamPastsBelow()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

AGloamPastsBelow* AGloamPastsBelow::Find(const UObject* WorldContext)
{
	AGloamPastsBelow* Known = GloamPastsBelowLocal::Live.Get();
	return Known && WorldContext && Known->GetWorld() == WorldContext->GetWorld() ? Known : nullptr;
}

void AGloamPastsBelow::Arrive(AGloamGameMode& InMode)
{
	if (InMode.GetFloorInfo().IsMooring() || FGloamWaysHand::Layout(InMode).Ways.Past.IsEmpty() || !InMode.GetWorld()) { return; }
	if (AGloamPastsBelow* Made = InMode.GetWorld()->SpawnActor<AGloamPastsBelow>())
	{
		GloamPastsBelowLocal::Live = Made;
		Made->Fill(InMode);
	}
}

void AGloamPastsBelow::Fill(AGloamGameMode& InMode)
{
	Mode = &InMode;
	Plan = FGloamWaysHand::Layout(InMode).Ways.Past;
	Row = GloamPasts::Find(Plan.Past);
	if (!Row) { return; }
	Read.Init(false, Plan.Scenes.Num());
	FillScenes();
	FillFinds();
	Restore();
}

void AGloamPastsBelow::FillScenes()
{
	using namespace GloamPastsBelowLocal;
	// All copies of one thing in one component: a past costs as many draws as it has kinds of things, a dozen at most.
	TMap<FName, TArray<FTransform>> Lie;
	for (const GloamPasts::FScene& Scene : Plan.Scenes)
	{
		const FName Middle = Row->Clues.IsValidIndex(Scene.Clue) ? Row->Clues[Scene.Clue].Middle : FName();
		for (const FProp& Prop : Scene.Props)
		{
			Lie.FindOrAdd(Prop.Mesh).Add(SeatOf(*this, Prop.Mesh, Prop.At, Prop.Yaw));
			FBox Size(ForceInit);
			bool bSolid = false;
			if (Prop.Mesh != Middle || !GloamFloorThings::BoxOf(*this, Prop.Mesh, Size, bSolid) || !bSolid) { continue; }
			// Only the large thing of a scene stops a body. One can always walk over the rest of it.
			const FVector Half = Size.GetExtent();
			const FVector Blocks(FMath::Min(Half.X, double(MostBlock)), FMath::Min(Half.Y, double(MostBlock)), FMath::Clamp(Half.Z, 40.0, 150.0));
			Parts.Add(GloamFloorThings::Block(*this, Base, Prop.At, Blocks, Prop.Yaw));
			FGloamWaysHand::Flow(*Mode).AddDisc(Prop.At, static_cast<float>(FMath::Max(Blocks.X, Blocks.Y)));
		}
	}
	for (const TPair<FName, TArray<FTransform>>& One : Lie)
	{
		FTransform Fix;
		UInstancedStaticMeshComponent* Set = GloamFloorThings::Sheet(*this, Base, One.Key, Fix, EGloamMat::Count);
		if (!Set) { continue; }
		TArray<FTransform> Where;
		Where.Reserve(One.Value.Num());
		for (const FTransform& At : One.Value) { Where.Add(Fix * At); }
		Set->AddInstances(Where, false, true, false);
		Parts.Add(Set);
	}
}

FGloamItem AGloamPastsBelow::RollItem(FRandomStream& Rng, int32 Steps) const
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	// Some steps above what a chest would give, but never Storied: those have their own rules.
	const int32 Top = GloamRarityRank(Info.Floor >= GloamConst::MoonlitFromFloor ? EGloamRarity::Moonlit : EGloamRarity::Gilded);
	const int32 Rank = FMath::Min(Top, GloamRarityRank(GloamRules::RollRarity(Rng, Info.Floor, FGloamWaysHand::Luck(*Mode))) + Steps);
	EGloamRarity Rarity = EGloamRarity::Plain;
	for (int32 Index = 0; Index < GloamCount<EGloamRarity>(); ++Index) { if (GloamRarityRank(static_cast<EGloamRarity>(Index)) == Rank) { Rarity = static_cast<EGloamRarity>(Index); } }
	const EGloamSlot Slot = Row->Loot.Num() > 0 ? Row->Loot[Rng.RandHelper(Row->Loot.Num())] : EGloamSlot::None;
	FGloamFindPlace Where;
	Where.Region = Info.Biome;
	return GloamRules::RollItem(Rng, FMath::Max(1, Info.Floor), Rarity, Slot, Hero ? Hero->HeroClass() : EGloamHeroClass::Count, &Where);
}

void AGloamPastsBelow::FillFinds()
{
	using namespace GloamPastsBelowLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FFind& Seek = Row->Find;
	// Everything is rolled now, out of the number of the floor: loading again changes nothing.
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x46494E44u)));
	if (Seek.Kind == EFind::Marked)
	{
		bMarkedDue = true;
		MarkedItem = RollItem(Rng, Seek.Amount);
		return;
	}
	for (int32 Index = 0; Index < Plan.Finds.Num(); ++Index)
	{
		const FVector At = Info.CellToWorld(Plan.Finds[Index]);
		if (Seek.Kind != EFind::Choose) { AddPlace(At, Rng); continue; }
		// Side by side across the screen.
		const FVector Across = FRotator(0.f, GloamConst::CameraYaw + 90.f, 0.f).Vector();
		for (int32 Lot = 0; Lot < Seek.Count; ++Lot) { AddPlace(At + Across * ((Lot - (Seek.Count - 1) * 0.5) * LotsApart), Rng); }
	}
}

void AGloamPastsBelow::AddPlace(const FVector& At, FRandomStream& Rng)
{
	using namespace GloamPastsBelowLocal;
	const FFind& Seek = Row->Find;
	const int32 Index = Places.Num();
	FPlace& Place = Places.AddDefaulted_GetRef();
	Place.At = At;
	// Of a pair the first is a usual find, and the second the better one: which is which is decided when they are taken.
	if (Seek.Give == EGive::Item) { Place.Item = RollItem(Rng, Seek.Kind == EFind::Pair && Index == 0 ? 0 : Seek.Amount); }

	Place.Seat = NewObject<USceneComponent>(this);
	Place.Seat->SetMobility(EComponentMobility::Movable);
	Place.Seat->SetupAttachment(Base);
	Place.Seat->SetRelativeTransform(SeatOf(*this, Seek.Mesh, At, GloamConst::CameraYaw + 180.f));
	Place.Seat->RegisterComponent();
	Parts.Add(Place.Seat);
	Place.Body = NewObject<UStaticMeshComponent>(this);
	Place.Body->SetMobility(EComponentMobility::Movable);
	Place.Body->SetupAttachment(Place.Seat);
	Place.Body->RegisterComponent();
	Parts.Add(Place.Body);
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Place.Body, Seek.Mesh); }
	Place.Glow = GloamFloorThings::Light(*this, Base, At + FVector(0.0, 0.0, 110.0), Candle, 14.f, 460.f);
	Parts.Add(Place.Glow);

	AGloamUsable* Thing = FGloamWaysHand::Place(*Mode, EGloamUsable::RoomThing, At);
	if (!Thing) { return; }
	FText Verb = Seek.Verb;
	if (Seek.Kind == EFind::Buy) { Verb = FText::Format(LOCTEXT("VerbPay", "{0}: {1} filings"), Seek.Verb, GloamRules::ShortNumber(GloamPasts::PriceOf(Mode->GetFloorInfo().Floor))); }
	else if (Seek.Kind == EFind::Choose)
	{
		// A choice needs something to choose by.
		const FGloamItemBase* Kind = Place.Item.IsValid() ? GloamRules::FindBase(Place.Item.Base) : nullptr;
		if (Kind) { Verb = FText::Format(LOCTEXT("VerbLot", "{0}: {1}"), Seek.Verb, GloamRules::SlotName(Kind->Slot)); }
	}
	Thing->SetVerb(Verb);
	Thing->SetReach(Seek.Kind == EFind::Choose ? 150.f : 200.f);
	Thing->OnUsed.BindUObject(this, &AGloamPastsBelow::Used, Index);
	Place.Handle = Thing;
}

void AGloamPastsBelow::PlaceMarked()
{
	using namespace GloamPastsBelowLocal;
	bMarkedDue = false;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamLayout& Layout = FGloamWaysHand::Layout(*Mode);
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x4D41524Bu)));
	EGloamFoeKind Kind = EGloamFoeKind::Siltling;
	const TArray<EGloamFoeKind, TInlineAllocator<2>> Kinds = GloamPasts::Leans(Plan.Past, Info.Biome, Info.Floor);
	if (Kinds.Num() > 0) { Kind = Kinds[Rng.RandHelper(Kinds.Num())]; }
	else if (!FGloamWaysHand::AnyKind(*Mode, Rng, Kind)) { return; }
	// In the furthest of four rooms, so that one meets it on the way and not at the ladder.
	const FVector Start = Info.CellToWorld(Info.Start);
	FVector Best = Start;
	for (int32 Try = 0; Try < 4 && Layout.Rooms.Num() > 1; ++Try)
	{
		const int32 Room = Rng.RandHelper(Layout.Rooms.Num());
		FVector Spot;
		if (Room == Layout.StartRoom || Layout.Rooms[Room].Cells.Num() == 0) { continue; }
		const FIntPoint Cell = Layout.Rooms[Room].Cells[Rng.RandHelper(Layout.Rooms[Room].Cells.Num())];
		if (FGloamWaysHand::Flow(*Mode).StepsAt(Cell) == MAX_int32 || !FGloamWaysHand::Flow(*Mode).FindFreeNear(Info.CellToWorld(Cell), 90.f, Spot)) { continue; }
		if (FVector::DistSquared2D(Spot, Start) > FVector::DistSquared2D(Best, Start)) { Best = Spot; }
	}
	AGloamFoe* Foe = Best.Equals(Start) ? nullptr : FGloamWaysHand::Elite(*Mode, Rng, Kind, Best);
	if (!Foe) { UE_LOG(LogGloam, Log, TEXT("No place for the marked foe of %s"), *Plan.Past.ToString()); return; }
	Mark(*Foe);
}

void AGloamPastsBelow::Mark(AGloamFoe& Foe)
{
	Marked = &Foe;
	Foe.OnFallen.AddUObject(this, &AGloamPastsBelow::MarkedFell);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Trail(EGloamMote::Glint, Foe.GetRootComponent(), 7.f, 1.2f, GloamPastsBelowLocal::Candle); }
}

void AGloamPastsBelow::MarkAgain(AGloamFoe& Foe)
{
	if (bDone || !bMarkedDue) { return; }
	bMarkedDue = false;
	Mark(Foe);
}

uint32 AGloamPastsBelow::KeepRead() const
{
	uint32 Out = 0;
	for (int32 Index = 0; Index < Read.Num() && Index < 31; ++Index) { Out |= Read[Index] ? 1u << Index : 0u; }
	return Out;
}

void AGloamPastsBelow::RestoreRead(uint32 Bits)
{
	for (int32 Index = 0; Index < Read.Num() && Index < 31; ++Index)
	{
		if ((Bits >> Index & 1u) == 0 || Read[Index]) { continue; }
		Read[Index] = true;
		++Lines;
	}
}

// ---------------------------------------------------------------- Every frame

void AGloamPastsBelow::Tick(float DeltaTime)
{
	using namespace GloamPastsBelowLocal;
	Super::Tick(DeltaTime);
	const AGloamWizard* Wizard = Row && Mode && Mode->IsFloorReady() ? AGloamWizard::Find(this) : nullptr;
	if (!Wizard) { return; }
	if (bMarkedDue) { PlaceMarked(); }
	for (FPlace& Place : Places)
	{
		if (Place.Sinks < 0.f || Place.Sinks >= SinkSeconds) { continue; }
		Place.Sinks += DeltaTime;
		const float Left = FMath::Clamp(1.f - Place.Sinks / SinkSeconds, 0.f, 1.f);
		if (Place.Seat) { Place.Seat->SetRelativeScale3D(FVector(FMath::Max(0.01f, Left))); }
		if (Place.Sinks >= SinkSeconds && Place.Body) { Place.Body->SetVisibility(false); }
	}
	if (HintIn > 0.f)
	{
		HintIn -= DeltaTime;
		if (HintIn <= 0.f && !bDone && Lines < MostLines) { ++Lines; Say(Row->Find.Hint); }
	}
	Look -= DeltaTime;
	if (Look > 0.f) { return; }
	Look = LookEvery;
	ReadRooms(Flat(Wizard->GetActorLocation()));
}

void AGloamPastsBelow::ReadRooms(const FVector& Hero)
{
	using namespace GloamPastsBelowLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamLayout& Layout = FGloamWaysHand::Layout(*Mode);
	const FIntPoint Here = Info.WorldToCell(Hero);
	for (int32 Index = 0; Index < Plan.Scenes.Num(); ++Index)
	{
		const GloamPasts::FScene& Scene = Plan.Scenes[Index];
		if (Read[Index] || FVector::DistSquared2D(Hero, Info.CellToWorld(Scene.Cell)) > FMath::Square(ReadsWithin)) { continue; }
		if (!Layout.Rooms.IsValidIndex(Scene.Room) || !Layout.Rooms[Scene.Room].Cells.Contains(Here)) { continue; }
		Read[Index] = true;
		// The hint follows the first thing that was understood, however it was said.
		if (HintIn < 0.f) { HintIn = HintAfter; }
		if (!Row->Clues.IsValidIndex(Scene.Clue) || Row->Clues[Scene.Clue].Say.IsEmpty() || Lines >= MostLines) { return; }
		++Lines;
		Say(Row->Clues[Scene.Clue].Say);
		return;                                                 // one at a time
	}
}

void AGloamPastsBelow::Say(const FText& Line) const
{
	UGloamUi* Ui = UGloamUi::Get(this);
	if (Ui && !Line.IsEmpty()) { Ui->Toast(Line, GloamPastsBelowLocal::Lore); }
}

// ---------------------------------------------------------------- The find

void AGloamPastsBelow::Shut(FPlace& Place, bool bGone)
{
	Place.bUsed = true;
	if (AGloamUsable* Thing = Place.Handle.Get()) { Thing->SetReady(false); }
	if (bGone) { Place.Sinks = 0.f; }
	if (Place.Glow) { Place.Glow->SetIntensity(bGone ? 0.f : 30.f); }
}

// Before anything is given, as with a chest: a floor that is opened again after the game was closed does not give it twice.
void AGloamPastsBelow::Note(int32 Index)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (!Hero || Index < 0 || Index > 30) { return; }
	Hero->Change([&Info, Index](FGloamHeroSave& Data)
	{
		FGloamWayDown& Way = Data.Ways.Next;
		if (Way.Floor != Info.Floor || Way.Seed != Info.Seed) { return false; }       // a floor of the console or of a daily dive
		Way.Found |= 1 << Index;
		return true;
	});
}

void AGloamPastsBelow::Restore()
{
	using namespace GloamPastsBelowLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || Hero->Data().Ways.Next.Floor != Info.Floor || Hero->Data().Ways.Next.Seed != Info.Seed) { return; }
	const int32 Found = Hero->Data().Ways.Next.Found;
	if (Found == 0) { return; }
	const EFind Kind = Row->Find.Kind;
	for (int32 Index = 0; Index < Places.Num() && Index <= 30; ++Index)
	{
		const bool bTook = (Found & (1 << Index)) != 0;
		if (bTook) { ++Taken; }
		if (bTook || Kind == EFind::Choose) { Shut(Places[Index], true); }
	}
	bDone = Kind == EFind::Marked || (Kind != EFind::Pair && Kind != EFind::Gather) || Taken >= Places.Num();
	if (Kind == EFind::Marked) { bMarkedDue = false; }
}

void AGloamPastsBelow::Used(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamPastsBelowLocal;
	if (!Row || bDone || !Places.IsValidIndex(Index) || Places[Index].bUsed) { return; }
	const FFind& Seek = Row->Find;
	FPlace& Place = Places[Index];
	UGloamUi* Ui = UGloamUi::Get(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Seek.Kind == EFind::Buy)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
		if (!Hero || !Hero->SpendFilings(GloamPasts::PriceOf(Mode->GetFloorInfo().Floor)))
		{
			if (Fx) { Fx->CueUi(EGloamCue::Denied); }
			if (Ui) { Ui->Toast(LOCTEXT("TooDear", "Not enough filings. It will still be here"), Candle); }
			return;
		}
	}
	++Taken;
	Note(Index);
	if (Fx)
	{
		Fx->Cue(Seek.Kind == EFind::Wind ? EGloamCue::LampLit : Seek.Kind == EFind::Dig ? EGloamCue::DoorGrind : EGloamCue::Pickup, Place.At);
		Fx->Motes(Seek.Kind == EFind::Dig ? EGloamMote::Dust : EGloamMote::Glint, Place.At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 18, 260.f, 0.6f, 1.2f, Candle);
	}
	switch (Seek.Kind)
	{
	case EFind::Pair:
	{
		const bool bLast = Taken >= Places.Num();
		// The better of the two is always the second one taken, whichever way round they are walked to.
		const FGloamItem Item = Places.Num() > 1 && bLast ? Places[1].Item : Places[0].Item;
		Shut(Place, true);
		Give(Place.At, Item, 1);
		if (bLast) { Done(Place.At); }
		else { Say(LOCTEXT("OneOfTwo", "One of the two. The other lies far from here")); }
		break;
	}
	case EFind::Gather:
	{
		// What is lit or shut stays where it is; what is taken is gone.
		const bool bStays = Seek.Mesh == TEXT("SM_LanternStand") || Seek.Mesh == TEXT("SM_Lever");
		Shut(Place, !bStays);
		if (Taken < Places.Num()) { Say(FText::Format(LOCTEXT("SomeOfAll", "{0} of {1}"), Taken, Places.Num())); break; }
		Give(Place.At, Place.Item, Seek.Amount);
		Done(Place.At);
		break;
	}
	case EFind::Choose:
		for (int32 Other = 0; Other < Places.Num(); ++Other) { if (Other != Index) { Shut(Places[Other], true); } }
		Shut(Place, true);
		Give(Place.At, Place.Item, Seek.Amount);
		Done(Place.At);
		break;
	default:
		Shut(Place, Seek.Kind == EFind::Dig);
		Give(Place.At, Place.Item, Seek.Amount);
		Done(Place.At);
		break;
	}
}

void AGloamPastsBelow::MarkedFell(AGloamCreature* Who, AActor* Causer)
{
	if (!Who || Who != Marked.Get() || bDone || !Row) { return; }
	Marked.Reset();
	Note(0);
	const FVector At = GloamPastsBelowLocal::Flat(Who->GetActorLocation());
	Give(At, MarkedItem, Row->Find.Amount);
	Done(At);
}

void AGloamPastsBelow::Give(const FVector& At, const FGloamItem& Item, int32 Amount)
{
	using namespace GloamPastsBelowLocal;
	if (!Mode || !Row) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector From = At + FVector(0.0, 0.0, 70.0);
	switch (Row->Find.Give)
	{
	case EGive::Item:    Mode->DropItem(Item, From); break;
	// Two heaps for each step, the size of the heaps an event gives.
	case EGive::Filings: for (int32 Heap = 0; Heap < Amount * 2; ++Heap) { FGloamWaysHand::Loose(*Mode, EGloamPickup::Filings, 3 + Info.Floor / 2, From); } break;
	case EGive::Parts:   if (UGloamPartsBelow* Below = UGloamPartsBelow::Get(this)) { Below->Drop(GloamParts::OfRegion(Info.Biome), Amount, From); } break;
	case EGive::Lens:    for (int32 Index = 0; Index < Amount; ++Index) { FGloamWaysHand::Lens(*Mode, From, 0.3f); } break;
	case EGive::Tonic:   for (int32 Index = 0; Index < Amount; ++Index) { FGloamWaysHand::Loose(*Mode, EGloamPickup::Tonic, 1, From); } break;
	case EGive::Secrets: Reveal(Amount, At); break;
	}
}

// The nearest walls that are hollow begin to shine. Nothing left to find: whoever hid here has left filings.
void AGloamPastsBelow::Reveal(int32 Count, const FVector& At)
{
	const AGloamFloorBuilder* Builder = FGloamWaysHand::Builder(*Mode);
	TArray<int32> Shy;
	for (int32 Nook = 0; Builder && Nook < Builder->NumNooks(); ++Nook) { if (!Builder->IsNookOpen(Nook) && !Builder->IsVault(Nook)) { Shy.Add(Nook); } }
	Shy.Sort([Builder, &At](int32 A, int32 B) { return FVector::DistSquared2D(Builder->NookWall(A), At) < FVector::DistSquared2D(Builder->NookWall(B), At); });
	if (Shy.Num() > Count) { Shy.SetNum(Count); }
	UGloamFx* Fx = UGloamFx::Get(this);
	for (const int32 Nook : Shy)
	{
		const FVector Wall = Builder->NookWall(Nook);
		Parts.Add(GloamFloorThings::Light(*this, Base, Wall + FVector(0.0, 0.0, 150.0), GloamPastsBelowLocal::Candle, 42.f, 760.f));
		if (Fx) { Fx->Beam(At + FVector(0.0, 0.0, 60.0), Wall + FVector(0.0, 0.0, 60.0), 14.f, 1.4f, EGloamElement::Ember); }
	}
	if (Shy.Num() == 0) { for (int32 Heap = 0; Heap < 4; ++Heap) { FGloamWaysHand::Loose(*Mode, EGloamPickup::Filings, 3 + Mode->GetFloorInfo().Floor / 2, At + FVector(0.0, 0.0, 70.0)); } }
	else { Say(Shy.Num() == 1 ? LOCTEXT("OneWall", "A wall shines that did not shine before") : FText::Format(LOCTEXT("ManyWalls", "{0} walls shine that did not shine before"), Shy.Num())); }
}

void AGloamPastsBelow::Done(const FVector& At)
{
	bDone = true;
	Say(Row->Find.Done);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::BountyDone, At);
		Fx->Ring(At, 320.f, 0.8f, EGloamElement::Ember);
	}
}

// ---------------------------------------------------------------- For the console

void AGloamPastsBelow::Finish()
{
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Row || bDone || !Wizard) { return; }
	const FVector At = GloamPastsBelowLocal::Flat(Wizard->GetActorLocation());
	const FGloamItem Item = Places.Num() > 0 ? Places.Last().Item : MarkedItem;
	for (FPlace& Place : Places) { if (!Place.bUsed) { Shut(Place, true); } }
	Give(At, Item, Row->Find.Amount);
	Done(At);
}

FString AGloamPastsBelow::Report() const
{
	int32 Known = 0;
	for (const bool bOne : Read) { Known += bOne; }
	return FString::Printf(TEXT("%s: %d scenes, %d of them read, %d lines said, %d of %d found%s%s"), *Plan.Past.ToString(), Plan.Scenes.Num(), Known, Lines, Taken, Places.Num(),
		Marked.IsValid() ? TEXT(", the marked one walks") : TEXT(""), bDone ? TEXT(", done") : TEXT(""));
}

#undef LOCTEXT_NAMESPACE
