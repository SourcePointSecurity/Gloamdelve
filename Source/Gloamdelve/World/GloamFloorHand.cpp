// Takes a floor apart into rows and puts it back. The only file that knows the private parts of everything that stands on a
// floor; whoever changes one of them finds here what has to be kept of it. When it is written: GloamFloorKeeper.cpp.
//
// Every value is read with the default 0 (or an empty word), because the writer leaves noughts out.
#include "World/GloamFloorKeeper.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamFloorParts.h"

#include "Gloamdelve.h"
#include "GloamBreakables.h"
#include "GloamEvents.h"
#include "GloamFloorBuilder.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHazards.h"
#include "GloamHero.h"
#include "GloamPickup.h"
#include "GloamRegionRooms.h"
#include "GloamRules.h"
#include "GloamSetPieces.h"
#include "GloamStash.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamBosses.h"
#include "Foes/GloamCompanion.h"
#include "Foes/GloamCompanionKeeper.h"
#include "Foes/GloamPack.h"
#include "Hero/GloamLens.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamFloorSave.h"
#include "Rules/GloamHdProps.h"
#include "Rules/GloamParts.h"
#include "World/GloamBookWatch.h"
#include "World/GloamDoors.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamOmens.h"
#include "World/GloamPartsBelow.h"
#include "World/GloamPowers.h"
#include "World/GloamRoomPieces.h"
#if __has_include("World/GloamFloorState.h")
#include "World/GloamFloorState.h"
#include "World/GloamPastsBelow.h"
#endif
#if __has_include("Foes/GloamWild.h")
#include "Foes/GloamWild.h"
#include "World/GloamPlants.h"
#endif

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

#define LOCTEXT_NAMESPACE "GloamFloorHand"

namespace GloamFloorHandLocal
{
	using GloamFloorSave::Value;
	using GloamFloorSave::Word;

	const FLinearColor Amber(1.f, 0.58f, 0.22f);
	const FLinearColor Quiet(0.45f, 0.85f, 1.f);
	constexpr float SafeSeconds = 3.f;           // in which nothing can hurt after a floor has opened
	constexpr uint8 WorkSpent = 3;               // GloamSetPiecesLocal::Spent
	constexpr uint8 WorkRunning = 2;

	void Put(GloamFloorCodec::FWriter& Out, const char* Key, const FVector& At)
	{
		Out.Place(Key, static_cast<float>(At.X), static_cast<float>(At.Y), static_cast<float>(At.Z));
	}

	FVector Get(const GloamFloorCodec::FRow& Row, const char* Key, const FVector& Else = FVector::ZeroVector)
	{
		float X = 0.f;
		float Y = 0.f;
		float Z = 0.f;
		// No floor is larger than a kilometre. What lies outside is a mistake, whoever made it.
		return Row.Place(Key, X, Y, Z) && FMath::Max3(FMath::Abs(X), FMath::Abs(Y), FMath::Abs(Z)) < 100000.f ? FVector(X, Y, Z) : Else;
	}

	FString Text(const char* Utf) { return FString(UTF8_TO_TCHAR(Utf)); }

	void Mix(uint32& Sum, int32 Number) { Sum = HashCombineFast(Sum, GetTypeHash(Number)); }
	void Mix(uint32& Sum, const FIntPoint& Cell) { Mix(Sum, Cell.X); Mix(Sum, Cell.Y); }
	void Mix(uint32& Sum, const FVector& At) { Mix(Sum, FMath::RoundToInt32(At.X)); Mix(Sum, FMath::RoundToInt32(At.Y)); }

	void PutDice(GloamFloorCodec::FWriter& Out, const char* Name, const FRandomStream& Dice)
	{
		Out.Row();
		Out.Word("Of", Name);
		Out.Int("Now", Dice.GetCurrentSeed());
	}

	// A stream goes on from where it was when it is begun with its present seed.
	void SetDice(const GloamFloorCodec::FReader& In, const char* Name, FRandomStream& Dice)
	{
		for (uint32 Index = 0; Index < In.NumRows("Dice"); ++Index)
		{
			const GloamFloorCodec::FRow Row = In.Row("Dice", Index);
			if (FCStringAnsi::Strcmp(Row.Word("Of"), Name) == 0) { Dice.Initialize(Row.Int32("Now")); return; }
		}
	}

	bool HasItem(const FGloamHeroSave& Hero, const FGuid& Id)
	{
		for (const FGloamItem& Item : Hero.Pack) { if (Item.IsValid() && Item.Id == Id) { return true; } }
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { if (Pair.Value.IsValid() && Pair.Value.Id == Id) { return true; } }
		for (const TPair<EGloamCompanion, FGloamCompanionState>& Pair : Hero.Companions)
		{
			for (const FGloamItem& Item : Pair.Value.Gear) { if (Item.IsValid() && Item.Id == Id) { return true; } }
		}
		return false;
	}

	// Somebody has it already: then the one on the ground is the copy.
	bool IsTaken(const UObject* WorldContext, const FGloamHeroSave& Hero, const FGuid& Id)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
		return HasItem(Hero, Id) || (Game && Game->GetStash() && Game->GetStash()->Holds(Id));
	}

	bool IsOwnFloor(const UObject* WorldContext)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
		return Game && Game->GetHero() && !Game->IsTemporary();
	}

	bool FightsBoss(const AGloamFoe* Boss, bool bSeen, bool bHatchOpen) { return Boss && Boss->IsUp() && bSeen && !bHatchOpen; }

	int32 TrialNow()
	{
		static const IConsoleVariable* Switch = IConsoleManager::Get().FindConsoleVariable(TEXT("Gloam.Trial.FloorSave"));
		return Switch ? Switch->GetInt() : 1;
	}
}

// ---------------------------------------------------------------- Small looks

bool FGloamFloorHand::IsOver(const AGloamGameMode& Mode)
{
	return Mode.Info.IsMooring() || Mode.bHeroDown || (Mode.Phase != AGloamGameMode::ELoad::Idle && Mode.bLoadHome);
}

bool FGloamFloorHand::Guards(AGloamWizard& Wizard)
{
	if (Wizard.SafeLeft <= 0.f) { return false; }
	const UGloamSpellCaster* Caster = Wizard.GetCaster();
	if (Caster && Caster->CastRecently())
	{
		Wizard.SafeLeft = FMath::Min(Wizard.SafeLeft, 0.05f);       // whoever strikes can be struck
		return false;
	}
	return true;
}

uint32 FGloamFloorHand::Marks(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper)
{
	using namespace GloamFloorHandLocal;
	uint32 Sum = 0x600D;
	UGloamFloorKeeper::FNotes& Notes = Keeper.Notes;
	int32 Emptied = 0;
	for (const UGloamFloorKeeper::FChest& One : Notes.Chests)
	{
		const AGloamUsable* Chest = One.Thing.Get();
		Emptied += !Chest || !Chest->CanUse() ? 1 : 0;
	}
	Mix(Sum, Notes.Chests.Num());
	Mix(Sum, Emptied);
	Mix(Sum, Mode.Event ? static_cast<int32>(Mode.Event->GetState()) + 8 * Mode.Event->LampsLit + 64 * Mode.Event->MarksFound : 0);
	Mix(Sum, Mode.bHatchOpen ? 1 : 0);
	Mix(Sum, Mode.ShrineKind);
	for (const FGloamTraderOffer& Offer : Mode.Offers) { Mix(Sum, Offer.bSold ? 1 : 0); }
	for (int32 Index = 0; Mode.Builder && Index < Mode.Builder->NumNooks(); ++Index) { Mix(Sum, Mode.Builder->IsNookOpen(Index) ? 1 : 0); }
	if (const AGloamDoors* Doors = GloamFindOne<AGloamDoors>(&Mode)) { Mix(Sum, Doors->Mark()); }
	if (const AGloamRoomPieces* Pieces = GloamFindOne<AGloamRoomPieces>(&Mode)) { Mix(Sum, Pieces->NumSpent()); }
	Mix(Sum, static_cast<int32>(GloamFloorParts::Marks(Mode)));

	// The room, looked up only when the hero has come to another cell.
	if (Notes.Cell != Mode.HeroCell)
	{
		Notes.Cell = Mode.HeroCell;
		const int32 Room = Mode.Layout.Rooms.IndexOfByPredicate([&Mode](const FGloamRoom& One) { return One.Cells.Contains(Mode.HeroCell); });
		if (Room != Notes.Room)
		{
			Notes.Room = Room;
			if (Room != INDEX_NONE)
			{
				if (const AGloamWizard* Wizard = AGloamWizard::Find(&Mode)) { Notes.Door = Wizard->GetActorLocation() * FVector(1.0, 1.0, 0.0); }
				Notes.Rooms.Add(Room);
			}
		}
	}
	Mix(Sum, Notes.Rooms.Num());
	return Sum;
}

// Rooms, cells and what the furniture is put around. Taken before anything has been opened.
uint32 FGloamFloorHand::PlanMark(const AGloamGameMode& Mode)
{
	using namespace GloamFloorHandLocal;
	const FGloamLayout& Plan = Mode.Layout;
	uint32 Sum = GloamFloorCodec::CheckSum(reinterpret_cast<const uint8*>(Plan.Cells.GetData()), static_cast<size_t>(Plan.Cells.Num()) * sizeof(EGloamCell));
	Mix(Sum, Plan.Width);
	Mix(Sum, Plan.Height);
	Mix(Sum, Plan.Start);
	Mix(Sum, Plan.Exit);
	Mix(Sum, Plan.EventCell);
	Mix(Sum, Plan.ShrineCell);
	Mix(Sum, Plan.BossCell);
	Mix(Sum, static_cast<int32>(Mode.Info.Biome));
	for (const FGloamRoom& Room : Plan.Rooms) { Mix(Sum, static_cast<int32>(Room.Set)); Mix(Sum, Room.Cells.Num()); }
	for (const FIntPoint& Cell : Plan.ChestCells) { Mix(Sum, Cell); }
	for (const FIntPoint& Cell : Plan.HazardCells) { Mix(Sum, Cell); }
#if __has_include("World/GloamFloorPlan.h")
	for (const FIntPoint& Cell : Plan.Ways.Hatches) { Mix(Sum, Cell); }
	for (const FIntPoint& Cell : Plan.Ways.Spots) { Mix(Sum, Cell); }
	for (const FGloamBar& Bar : Plan.Ways.Silt) { for (const FIntPoint& Cell : Bar.Cells) { Mix(Sum, Cell); } }
#endif
	for (const FIntPoint& Cell : Plan.LampCells) { Mix(Sum, Cell); }
	for (const FGloamNook& Nook : Plan.Secrets) { Mix(Sum, Nook.Centre); Mix(Sum, Nook.Throat); }
	Mix(Sum, Plan.Vault.IsValid() ? Plan.Vault.Centre : FIntPoint(-1, -1));
	return Sum;
}

// The parts of that mark, one by one. A floor that will not open again shows in the log which part of its plan has moved.
FString FGloamFloorHand::PlanParts(const AGloamGameMode& Mode)
{
	using namespace GloamFloorHandLocal;
	const FGloamLayout& Plan = Mode.Layout;
	const auto Of = [](const TArray<FIntPoint>& Cells) { uint32 Sum = 0; for (const FIntPoint& Cell : Cells) { Mix(Sum, Cell); } return Sum; };
	uint32 Sets = 0;
	for (const FGloamRoom& Room : Plan.Rooms) { Mix(Sets, static_cast<int32>(Room.Set)); Mix(Sets, Room.Cells.Num()); }
	uint32 Silt = 0;
	for (const FGloamBar& Bar : Plan.Ways.Silt) { for (const FIntPoint& Cell : Bar.Cells) { Mix(Silt, Cell); } }
	uint32 Nooks = 0;
	for (const FGloamNook& Nook : Plan.Secrets) { Mix(Nooks, Nook.Centre); Mix(Nooks, Nook.Throat); }
	return FString::Printf(TEXT("%d x %d, biome %d, event %d, journey %d, machine %d, state %s, cells %08x, start %d %d, exit %d %d, at %d %d, shrine %d %d, rooms %d %08x, chests %d %08x, hazards %d %08x, hatches %d %08x, spots %d %08x, silt %08x, lamps %d %08x, nooks %d %08x, vault %d"),
		Plan.Width, Plan.Height, static_cast<int32>(Mode.Info.Biome), static_cast<int32>(Mode.Info.Event), static_cast<int32>(Mode.Info.Below.Journey), static_cast<int32>(Mode.Info.Below.Machine), *Mode.Info.Way.Condition.ToString(),
		GloamFloorCodec::CheckSum(reinterpret_cast<const uint8*>(Plan.Cells.GetData()), static_cast<size_t>(Plan.Cells.Num()) * sizeof(EGloamCell)),
		Plan.Start.X, Plan.Start.Y, Plan.Exit.X, Plan.Exit.Y, Plan.EventCell.X, Plan.EventCell.Y, Plan.ShrineCell.X, Plan.ShrineCell.Y, Plan.Rooms.Num(), Sets, Plan.ChestCells.Num(), Of(Plan.ChestCells),
		Plan.HazardCells.Num(), Of(Plan.HazardCells), Plan.Ways.Hatches.Num(), Of(Plan.Ways.Hatches), Plan.Ways.Spots.Num(), Of(Plan.Ways.Spots), Silt, Plan.LampCells.Num(), Of(Plan.LampCells), Plan.Secrets.Num(), Nooks, Plan.Vault.IsValid() ? 1 : 0);
}

// Everything that is kept by its place in a list: when this fits, the lists fit.
uint32 FGloamFloorHand::FurnitureMark(const AGloamGameMode& Mode)
{
	using namespace GloamFloorHandLocal;
	uint32 Sum = 0xF00D;
	if (Mode.Breakables) { for (const AGloamBreakables::FThing& One : Mode.Breakables->Things) { Mix(Sum, static_cast<int32>(One.Kind)); Mix(Sum, One.At); } }
	if (Mode.SetPieces) { for (const AGloamSetPieces::FWork& One : Mode.SetPieces->Works) { Mix(Sum, static_cast<int32>(One.Plan.Kind)); Mix(Sum, One.Plan.At); } }
	if (const AGloamRegionRooms* Region = AGloamRegionRooms::Find(&Mode))
	{
		for (const AGloamRegionRooms::FWork& One : Region->Works) { Mix(Sum, static_cast<int32>(One.Plan.Kind)); Mix(Sum, One.Plan.At); }
	}
	return Sum;
}

// ---------------------------------------------------------------- Taking

bool FGloamFloorHand::Write(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, std::vector<uint8>& Out)
{
	using namespace GloamFloorHandLocal;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Hero || !Mode.bReady || !AGloamWizard::Find(&Mode) || Hero->Data().CurrentFloor != Mode.Info.Floor) { Out.clear(); return false; }
	Mode.SpawnComing(true);                              // of a pack that is still coming, everybody has to stand

	GloamFloorCodec::FHead Head;
	Head.World = GloamFloorSave::WorldNumber;
	GloamFloorSave::Sign(Head, Hero->Data().Id);
	Head.HeroSeed = Hero->Data().HeroSeed;
	Head.Floor = Mode.Info.Floor;
	Head.Visit = Hero->Data().FloorVisits;
	Head.Seed = Mode.Info.Seed;
	Head.Plan = Keeper.Notes.Plan;
	Head.Furniture = Keeper.Notes.Furniture;
	Head.Taken = FDateTime::UtcNow().GetTicks();
	int32 Open = 0;
	int32 Seen = 0;
	for (int32 Index = 0; Index < Mode.Info.Cells.Num() && Index < Mode.Info.Seen.Num(); ++Index)
	{
		if (Mode.Info.Cells[Index] != EGloamCell::Room && Mode.Info.Cells[Index] != EGloamCell::Passage) { continue; }
		++Open;
		Seen += Mode.Info.Seen[Index] ? 1 : 0;
	}
	Head.Seen = static_cast<uint8>(Open > 0 ? Seen * 100 / Open : 0);

	// A fight with a boss is never kept half done: before the gate again, and the boss whole.
	const bool bBossFight = FightsBoss(Mode.Boss.Get(), Mode.bBossSeen, Mode.bHatchOpen);
	FWriter& To = Keeper.Writer;
	To.Reset();
	WriteFloor(Mode, Keeper, To, bBossFight);
	WriteHero(Mode, Keeper, To, bBossFight);
	WriteFoes(Mode, To, bBossFight);
	WriteThings(Mode, Keeper, To);
	WriteEvent(Mode, To);
	WriteWorks(Mode, To, bBossFight);
	WriteOthers(Mode, To);
	WriteLater(Mode, To);
	return To.Finish(Head, Out);
}

void FGloamFloorHand::WriteFloor(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, FWriter& Out, bool bBossFight)
{
	using namespace GloamFloorHandLocal;
	const FGloamFloorInfo& Info = Mode.Info;
	Out.List("Floor");
	Out.Row();
	// The choices that depend on more than the seed.
	Out.Word("Biome", Word(Info.Biome));
	Out.Word("BossKind", Word(Info.BossKind));
	Out.Word("Event", Word(Info.Event));
	Out.Word("Road", Word(Info.Road));
	Out.Int("Tide", Info.Tide);
	// What has happened on it.
	Out.Flag("BossSeen", Mode.bBossSeen && !bBossFight);
	Out.Flag("HatchOpen", Mode.bHatchOpen);
	Out.Real("WakeScale", Mode.WakeScale);
	Out.Int("KillsTowardTonic", Mode.KillsTowardTonic);
	Out.Int("Streak", Mode.Streak);
	Out.Real("StreakLeft", Mode.StreakLeft);
	Out.Word("LastSkill", Word(Mode.LastSkill));
	Out.Flag("TonicTaken", Mode.bTonicTaken);
	Put(Out, "HungerAt", Mode.Hunger.StoodAt);
	Out.Real("HungerFor", Mode.Hunger.StoodFor);
	Out.Int("Shrine", Mode.ShrineKind + 1);               // 0: none
	Out.Real("ShrineLeft", Mode.ShrineLeft);
	Out.Word("ShrineStat", Word(Mode.ShrineBoon.Stat));
	Out.Real("ShrineValue", Mode.ShrineBoon.Value);
	Out.Word("Goal", Word(Mode.Bounty.Kind));
	Out.Int("GoalHave", Mode.Bounty.Have);
	Out.Int("GoalNeed", Mode.Bounty.Need);
	Out.Real("GoalLeft", Mode.Bounty.SecondsLeft);
	Out.Flag("GoalDone", Mode.Bounty.bDone);
	Out.Flag("GoalFailed", Mode.Bounty.bFailed);

	Out.List("Omen");
	for (const EGloamOmen Omen : Info.Omens) { Out.Row(); Out.Word("Is", Word(Omen)); }
	Out.List("Room");
	for (const int32 Set : Keeper.Notes.Sets) { Out.Row(); Out.Int("Set", Set); }
	Out.List("Nook");
	for (int32 Index = 0; Mode.Builder && Index < Mode.Builder->NumNooks(); ++Index)
	{
		if (Mode.Builder->IsNookOpen(Index)) { Out.Row(); Out.Int("Number", Index + 1); }
	}

	TArray<uint8, TInlineAllocator<1024>> Bits;
	Bits.SetNumZeroed((Info.Seen.Num() + 7) / 8);
	for (int32 Index = 0; Index < Info.Seen.Num(); ++Index) { if (Info.Seen[Index]) { Bits[Index / 8] |= 1 << (Index % 8); } }
	Out.List("Seen");
	Out.Row();
	Out.Int("Cells", Info.Seen.Num());
	Out.Blob("Bits", Bits.GetData(), static_cast<size_t>(Bits.Num()));

	Out.List("Dice");
	PutDice(Out, "Loot", Mode.LootRng);
	PutDice(Out, "Event", Mode.EventRng);
	if (Mode.SetPieces) { PutDice(Out, "Works", Mode.SetPieces->Dice); }
	if (const AGloamRegionRooms* Region = AGloamRegionRooms::Find(&Mode)) { PutDice(Out, "Region", Region->Dice); }
	if (const UGloamPartsBelow* Parts = UGloamPartsBelow::Get(&Mode)) { PutDice(Out, "Parts", Parts->Rng); }
	WriteFinds(Mode, Out);
}

// What the finds of this floor are decided by. It was read when the floor began and stays so: whoever leaves and comes back in
// other gear must find what would have been found before.
void FGloamFloorHand::WriteFinds(const AGloamGameMode& Mode, FWriter& Out)
{
	using namespace GloamFloorHandLocal;
	const GloamFinds::FLoad& Holds = Mode.Holds;
	Out.List("Finds");
	Out.Row();
	Out.Real("Luck", Holds.Luck);
	Out.Flag("Lampfail", Holds.bLampfail);
	Out.Flag("Salvor", Holds.bSalvor);
	Out.Flag("KnowsFinder", Holds.bKnowsFinder);
	Out.Int("MoreItems", Holds.MoreItems);
	Out.Word("Class", Word(Holds.Class));
	// Older floors store the low word only. Absent integer fields decode to zero.
	static_assert(FGloamPowerMask::WordCount == 8, "Add a field for the next power word");
	Out.Int("Powers", static_cast<int64>(Holds.Eyes.Powers.Bits[0]));
	Out.Int("OtherPowers", static_cast<int64>(Holds.Eyes.OtherPowers.Bits[0]));
	Out.Int("PowersHigh", static_cast<int64>(Holds.Eyes.Powers.Bits[1]));
	Out.Int("PowersThird", static_cast<int64>(Holds.Eyes.Powers.Bits[2]));
	Out.Int("PowersFourth", static_cast<int64>(Holds.Eyes.Powers.Bits[3]));
	Out.Int("PowersFifth", static_cast<int64>(Holds.Eyes.Powers.Bits[4]));
	Out.Int("PowersSixth", static_cast<int64>(Holds.Eyes.Powers.Bits[5]));
	Out.Int("PowersSeventh", static_cast<int64>(Holds.Eyes.Powers.Bits[6]));
	Out.Int("PowersEighth", static_cast<int64>(Holds.Eyes.Powers.Bits[7]));
	Out.Int("OtherPowersHigh", static_cast<int64>(Holds.Eyes.OtherPowers.Bits[1]));
	Out.Int("OtherPowersThird", static_cast<int64>(Holds.Eyes.OtherPowers.Bits[2]));
	Out.Int("OtherPowersFourth", static_cast<int64>(Holds.Eyes.OtherPowers.Bits[3]));
	Out.Int("OtherPowersFifth", static_cast<int64>(Holds.Eyes.OtherPowers.Bits[4]));
	Out.Int("OtherPowersSixth", static_cast<int64>(Holds.Eyes.OtherPowers.Bits[5]));
	Out.Int("OtherPowersSeventh", static_cast<int64>(Holds.Eyes.OtherPowers.Bits[6]));
	Out.Int("OtherPowersEighth", static_cast<int64>(Holds.Eyes.OtherPowers.Bits[7]));
	Out.Int("Lines", static_cast<int64>(Holds.Eyes.Lines));
	Out.Int("OtherLines", static_cast<int64>(Holds.Eyes.OtherLines));
	Out.Int("LootFocus",GloamIndex(Holds.Eyes.Focus));
	Out.Int("LootCatchUp",GloamIndex(Holds.Eyes.CatchUp));
	Out.Int("LootBehind",Holds.Eyes.bFallenBehind?1:0);
	Out.Int("LootProtection",GloamIndex(Holds.Eyes.Protection));
	Out.Flag("StoriedHeld", Mode.OneStoried.IsHeld());
	Out.Int("StoriedLot", Mode.OneStoried.GetLot());
	Out.List("FindsSet");
	for (const FName Set : Holds.Eyes.Sets) { Out.Row(); Out.Word("Is", TCHAR_TO_UTF8(*Set.ToString())); }
	Out.List("FindsFamily");
	for (const FName Family : Holds.Finder.Lately) { Out.Row(); Out.Word("Is", TCHAR_TO_UTF8(*Family.ToString())); }
	Out.List("FindsKind");
	for (const FName Weapon : Holds.Finder.Kinds) { Out.Row(); Out.Word("Is", TCHAR_TO_UTF8(*Weapon.ToString())); }
	Out.List("FindsHelp");
	for (const GloamFinds::FHelp& Help : Holds.Helps) { Out.Row(); Out.Word("Power", Word(Help.Power)); Out.Real("Times", Help.Times); }
	// How often something has happened in one place, so that the next wave there is another one than the last.
	const TArray<int32> Counts = Mode.Cup.Pack();
	Out.List("Cup");
	for (const int32 Count : Counts) { Out.Row(); Out.Int("Is", Count); }
}

void FGloamFloorHand::WriteHero(const AGloamGameMode& Mode, const UGloamFloorKeeper& Keeper, FWriter& Out, bool bBossFight)
{
	using namespace GloamFloorHandLocal;
	const AGloamWizard& Wizard = *AGloamWizard::Find(&Mode);
	FVector Here = Wizard.GetActorLocation() * FVector(1.0, 1.0, 0.0);
	if (const AGloamRegionRooms* Region = AGloamRegionRooms::Find(&Mode); Region && Region->TravelLeft > 0.f && Region->Works.IsValidIndex(Region->TravelTo))
	{
		Here = Region->Works[Region->TravelTo].Plan.HandleAt;        // inside a post tube: he has got out at its far end
	}
	const FVector Gate = Mode.Info.CellToWorld(Mode.Layout.GateOutside.X >= 0 ? Mode.Layout.GateOutside : Mode.Info.Start);
	Out.List("Hero");
	Out.Row();
	Put(Out, "At", bBossFight ? Gate : Here);
	Put(Out, "Door", bBossFight ? Gate : Keeper.Notes.Door);
	Out.Real("Yaw", static_cast<float>(Wizard.GetActorRotation().Yaw));
	Out.Real("Health", Wizard.Health);
	Out.Real("Mana", Wizard.Mana);
	Out.Real("Ward", Wizard.Ward);
	Out.Int("Tonics", Wizard.Tonics);
	Out.Real("DodgeLeft", Wizard.DodgeLeft);
	Out.Real("DodgeTotal", Wizard.DodgeTotal);
	Out.Int("DodgesReady", Wizard.DodgesReady);
	Out.Real("TonicLeft", Wizard.TonicLeft);
	Out.Real("TonicTick", Wizard.TonicTick);
	Out.Real("TonicPerSecond", Wizard.TonicPerSecond);
	const UGloamSpellCaster* Caster = Wizard.GetCaster();
	if (!Caster) { return; }
	Out.Real("WardLeft", Caster->WardLeft);
	Out.Int("WardRank", Caster->WardRank);
	Out.Real("LentLeft", Caster->LentLeft);
	Out.List("Cooldown");
	for (int32 Index = 0; Index < GloamCount<EGloamSpell>(); ++Index)
	{
		if (Caster->Left[Index] <= 0.f) { continue; }
		Out.Row();
		Out.Word("Skill", Word(static_cast<EGloamSpell>(Index)));
		Out.Real("Left", Caster->Left[Index]);
		Out.Real("Total", Caster->Total[Index]);
	}
}

void FGloamFloorHand::WriteFoes(AGloamGameMode& Mode, FWriter& Out, bool bBossFight)
{
	using namespace GloamFloorHandLocal;
	const UGloamErrands* Errands = UGloamErrands::Get(&Mode);
	Out.List("Foes");
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.Foes)
	{
		const AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp()) { continue; }
		const FGloamFoeSpawn& Spawn = Foe->Spawn;
		const bool bWhole = bBossFight && Foe == Mode.Boss.Get();
		if (bBossFight && !bWhole && Spawn.bNoRewards) { continue; }       // called by the boss, and he will call them again
		// An awake dreamcalf has torn itself into three with a share of its health each. It does so again when it wakes, so only the
		// first one is kept, and whole.
		const bool bDreams = Spawn.Kind == EGloamFoeKind::Dreamcalf;
		if (bDreams && Spawn.bNoRewards) { continue; }
		Out.Row();
		Out.Word("Kind", Word(Spawn.Kind));
		if (Foe->GetClass() != AGloamFoe::ClassFor(Spawn.Kind)) { Out.Word("Class", TCHAR_TO_UTF8(*Foe->GetClass()->GetPathName())); }
		Out.Int("Number", Spawn.Number);             // its dice: what it carries
		Put(Out, "At", (bWhole ? Spawn.Location : Foe->GetActorLocation()) * FVector(1.0, 1.0, 0.0));
		Out.Real("Yaw", static_cast<float>(Foe->GetActorRotation().Yaw));
		if (!bDreams) { Out.Real("Full", Foe->MaxHealth); }
		Out.Real("Health", bWhole ? Foe->MaxHealth : Foe->Health);
		Out.Real("Hit", Foe->BaseHit);
		Out.Int("Floor", Spawn.Floor);
		Out.Real("HealthScale", Spawn.HealthScale);
		Out.Real("DamageScale", Spawn.DamageScale);
		bool bAwake = Foe->bAwake && !bWhole;
#if __has_include("Foes/GloamWild.h")
		bAwake &= !UGloamWild::IsLiving(*Foe);              // that one has eyes for its own kind only
		if (UGloamWild::IsOfTheWild(*Foe))
		{
			Out.Int("Wild", static_cast<int64>(UGloamWild::Keep(*Foe)));
			Put(Out, "Nest", UGloamWild::NestOf(*Foe));
		}
		Out.Real("HarmHero", Foe->HarmTaken.Hero);         // half a prize stays half a prize
		Out.Real("HarmFoes", Foe->HarmTaken.Foes);
#endif
#if __has_include("World/GloamPastsBelow.h")
		if (const AGloamPastsBelow* Past = AGloamPastsBelow::Find(&Mode)) { Out.Flag("Marked", Past->IsMarked(*Foe)); }
#endif
		Out.Flag("Awake", bAwake);
		UGloamPowers::KeepFoe(*Foe, Out);
		Out.Flag("NoRewards", Spawn.bNoRewards);
		Out.Flag("Raised", Foe->bRaised);
		Out.Int("Pack", Spawn.Pack);
		Out.Flag("Leader", Spawn.bLeader);
		Out.Flag("Boss", Foe == Mode.Boss.Get());
		Out.Flag("Beast", Foe == Mode.Beast.Get());
		static const char* const TraitKeys[] = { "TraitA", "TraitB", "TraitC", "TraitD", "TraitE", "TraitF" };
		for (int32 Index = 0; Index < Spawn.Traits.Num() && Index < static_cast<int32>(UE_ARRAY_COUNT(TraitKeys)); ++Index) { Out.Word(TraitKeys[Index], Word(Spawn.Traits[Index])); }
		if (Spawn.Traits.Num() > 0 || Foe->IsBoss()) { Out.Word("Name", TCHAR_TO_UTF8(*Foe->FoeName.ToString())); }
		if (Mode.Event)
		{
			Out.Flag("Guard", Mode.Event->Guards.ContainsByPredicate([Foe](const TWeakObjectPtr<AGloamFoe>& One) { return One.Get() == Foe; }));
			Out.Flag("Mirror", Mode.Event->Other.Get() == Foe);
		}
		if (!Errands) { continue; }
		if (const UGloamErrands::FHunted* Wanted = Errands->Hunted.FindByPredicate([Foe](const UGloamErrands::FHunted& One) { return One.Foe.Get() == Foe; }))
		{
			Out.Word("Errand", TCHAR_TO_UTF8(*Wanted->Errand.ToString()));
		}
		Out.Flag("Shot", Errands->Shot.ContainsByPredicate([Foe](const TWeakObjectPtr<AGloamFoe>& One) { return One.Get() == Foe; }));
	}
}

void FGloamFloorHand::WriteLook(const AGloamUsable& Thing, FWriter& Out)
{
	using namespace GloamFloorHandLocal;
	Put(Out, "At", Thing.GetActorLocation());
	Out.Real("Yaw", static_cast<float>(Thing.GetActorRotation().Yaw));
	Out.Word("Usable", Word(Thing.Kind));
	Out.Flag("Ready", Thing.bReady);
	Out.Flag("Lid", Thing.bLidOpen);
	Out.Flag("Hidden", Thing.IsHidden());
	if (!Thing.Glow || !Thing.Glow->IsVisible() || Thing.Glow->Intensity <= 0.f) { return; }
	const FLinearColor Colour = Thing.Glow->GetLightColor();
	Out.Real("Candela", Thing.Glow->Intensity);
	Out.Real("Radius", Thing.Glow->AttenuationRadius);
	Out.Place("Colour", Colour.R, Colour.G, Colour.B);
}

void FGloamFloorHand::WriteThings(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, FWriter& Out)
{
	using namespace GloamFloorHandLocal;
	Out.List("Chest");
	for (const UGloamFloorKeeper::FChest& One : Keeper.Notes.Chests)
	{
		const AGloamUsable* Chest = One.Thing.Get();
		if (!Chest) { continue; }
		Out.Row();
		Put(Out, "At", Chest->GetActorLocation());
		Out.Int("Who", static_cast<int64>(static_cast<uint32>(One.Giver.Who)));
		Out.Int("Which", One.Giver.Which);
		Out.Int("Count", One.Giver.Count);
		Out.Word("AtLeast", Word(One.Giver.AtLeast));
		Out.Flag("Open", !Chest->bReady);
	}

	// Shrine, hatch and the bell that goes home. Everything else that can be used belongs to somebody who writes it himself.
	Out.List("Usable");
	for (const TWeakObjectPtr<AGloamUsable>& Entry : Mode.Usables)
	{
		const AGloamUsable* Thing = Entry.Get();
		if (!Thing || (Thing->Kind != EGloamUsable::Shrine && Thing->Kind != EGloamUsable::HomeBell)) { continue; }
		Out.Row();
		Out.Word("Kind", Thing->Kind == EGloamUsable::Shrine ? "Shrine" : "HomeBell");
		WriteLook(*Thing, Out);
	}

	Out.List("Loot");
	for (TActorIterator<AGloamPickup> It(Mode.GetWorld()); It; ++It)
	{
		const AGloamPickup& Drop = **It;
		if (Drop.IsActorBeingDestroyed() || (Drop.What == EGloamPickup::Item && !Drop.Item.IsValid())) { continue; }
		Out.Row();
		Out.Word("What", Word(Drop.What));
		Put(Out, "At", Drop.bPulled ? Drop.PulledTo : Drop.RestsAt);
		Out.Int("Amount", Drop.Amount);
		if (Drop.What == EGloamPickup::Part) { Out.Word("Part", Word(Drop.Holds)); }
		if (Drop.What == EGloamPickup::Lens)
		{
			TArray<uint8> Bytes;
			GloamFloorSave::WriteLens(Drop.Lens, Bytes);
			Out.Blob("Lens", Bytes.GetData(), static_cast<size_t>(Bytes.Num()));
		}
		if (Drop.What == EGloamPickup::Item)
		{
			// Nothing changes a thing while it lies there, so it is turned into bytes only once.
			TArray<uint8>& Bytes = Keeper.Notes.Things.FindOrAdd(Drop.Item.Id);
			if (Bytes.Num() == 0) { GloamFloorSave::WriteItem(Drop.Item, Bytes); }
			Out.Blob("Item", Bytes.GetData(), static_cast<size_t>(Bytes.Num()));
		}
	}

	Out.List("Offer");
	for (const FGloamTraderOffer& Offer : Mode.Offers)
	{
		Out.Row();
		Out.Int("Price", Offer.Price);
		Out.Flag("Sold", Offer.bSold);
		if (Offer.bSold || !Offer.Item.IsValid()) { continue; }       // what is sold belongs to the hero now; its place stays empty
		TArray<uint8>& Bytes = Keeper.Notes.Things.FindOrAdd(Offer.Item.Id);
		if (Bytes.Num() == 0) { GloamFloorSave::WriteItem(Offer.Item, Bytes); }
		Out.Blob("Item", Bytes.GetData(), static_cast<size_t>(Bytes.Num()));
	}

	if (!Mode.Breakables) { return; }
	const TArray<AGloamBreakables::FThing>& All = Mode.Breakables->Things;
	TArray<uint8, TInlineAllocator<128>> Bits;                         // two for each: broken, and empty
	Bits.SetNumZeroed((All.Num() + 3) / 4);
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		Bits[Index / 4] |= ((All[Index].bBroken ? 1 : 0) | (All[Index].bEmpty ? 2 : 0)) << (Index % 4 * 2);
	}
	Out.List("Broken");
	Out.Row();
	Out.Int("Things", All.Num());
	Out.Blob("Bits", Bits.GetData(), static_cast<size_t>(Bits.Num()));
}

void FGloamFloorHand::WriteEvent(AGloamGameMode& Mode, FWriter& Out)
{
	using namespace GloamFloorHandLocal;
	const UGloamFloorEvent* Event = Mode.Event;
	if (!Event || Event->Kind == EGloamEvent::None) { return; }
	Out.List("Event");
	Out.Row();
	Out.Word("Kind", Word(Event->Kind));
	Out.Int("State", static_cast<int32>(Event->State));
	Out.Real("Clock", Event->Clock);
	Out.Real("NextWave", Event->NextWave);
	Out.Real("AwayFor", Event->AwayFor);
	Out.Flag("WarnedAway", Event->bWarnedAway);
	Out.Int("LampsLit", Event->LampsLit);
	Out.Int("GuardsDown", Event->GuardsDown);
	Out.Int("NestLeft", Event->NestLeft);
	Out.Int("PathAt", Event->PathAt);
	Out.Int("WavesSent", Event->WavesSent);
	Out.Real("CartHealth", Event->CartHealth);
	Out.Int("MarksFound", Event->MarksFound);
	Out.Flag("OtherMade", Event->bOtherMade);
	Out.Flag("KeeperMade", Event->bKeeperMade);
	Out.Flag("Greeted", Event->bGreeted);
	Out.List("EventThing");
	for (const TObjectPtr<AGloamUsable>& Thing : Event->Things)
	{
		Out.Row();
		if (IsValid(Thing)) { WriteLook(*Thing, Out); }
	}
	Out.List("EventPath");
	for (const FVector& Point : Event->Path) { Out.Row(); Put(Out, "At", Point); }
	Out.List("EventVoice");
	for (const float Voice : Event->Voices) { Out.Row(); Out.Real("Left", Voice); }
}

void FGloamFloorHand::WriteWorks(AGloamGameMode& Mode, FWriter& Out, bool bBossFight)
{
	using namespace GloamFloorHandLocal;
	if (const AGloamSetPieces* Pieces = bBossFight ? nullptr : Mode.SetPieces.Get())       // the arena of a fight that begins again is whole
	{
		Out.List("Arena");
		Out.Row();
		Out.Flag("Quiet", Pieces->bQuiet);
		Out.List("Work");
		for (const AGloamSetPieces::FWork& One : Pieces->Works)
		{
			Out.Row();
			Out.Int("State", One.State);
			Out.Real("Clock", One.Clock);
			Out.Real("Beat", One.Beat);
			if (const AGloamUsable* Handle = One.Handle.Get()) { WriteLook(*Handle, Out); }
		}
	}
	const AGloamRegionRooms* Region = AGloamRegionRooms::Find(&Mode);
	if (!Region) { return; }
	Out.List("Region");
	for (const AGloamRegionRooms::FWork& One : Region->Works)
	{
		Out.Row();
		Out.Int("State", One.State);
		Out.Real("Clock", One.Clock);
		Out.Real("Beat", One.Beat);
		Out.Int("Count", One.Count);
		Out.Real("Turn", One.Turn);
		Out.Real("Speed", One.Speed);
		if (const AGloamUsable* Handle = One.Handle.Get()) { WriteLook(*Handle, Out); }
	}
	Out.List("RegionTold");
	Out.Row();
	Out.Flag("Exit", Region->bShowsExit);
	Out.Flag("Chest", Region->bShowsChest);
	Put(Out, "ChestAt", Region->ChestAt);
	Out.List("RegionFound");
	for (const int32 One : Region->Found) { Out.Row(); Out.Int("Number", One + 1); }
	Out.List("RegionWayOut");
	for (const FVector& One : Region->WayOut) { Out.Row(); Put(Out, "At", One); }
	Out.List("RegionWayToChest");
	for (const FVector& One : Region->WayToChest) { Out.Row(); Put(Out, "At", One); }
}

// Those who live beside the game mode and listen to it.
void FGloamFloorHand::WriteOthers(AGloamGameMode& Mode, FWriter& Out)
{
	using namespace GloamFloorHandLocal;
	FGloamExtrasHand::Write(Mode, Out);
	if (const UGloamErrands* Errands = UGloamErrands::Get(&Mode))
	{
		Out.List("Errands");
		Out.Row();
		Out.Flag("EventSeen", Errands->bEventSeen);
		Out.Flag("Warned", Errands->bWarned);
		Out.Real("FightFor", Errands->FightFor);
		Out.Int("FreshFloor", Errands->FreshFloor);
		Out.List("ErrandThing");
		for (const UGloamErrands::FPlaced& One : Errands->Placed)
		{
			Out.Row();
			Out.Int("What", static_cast<int32>(One.What));
			Out.Word("Errand", TCHAR_TO_UTF8(*One.Errand.ToString()));
			Out.Place("Where", static_cast<float>(One.At.X), static_cast<float>(One.At.Y), static_cast<float>(One.At.Z));
			Out.Real("Stood", One.Stood);
			Out.Flag("Spent", One.bSpent || !One.Thing.IsValid());
			if (const AGloamUsable* Thing = One.Thing.Get()) { WriteLook(*Thing, Out); }
		}
		Out.List("Rung");
		for (const FVector& One : Errands->Rung) { Out.Row(); Put(Out, "At", One); }
	}
	if (const UGloamPartsBelow* Parts = UGloamPartsBelow::Get(&Mode))
	{
		Out.List("Parts");
		Out.Row();
		Out.Int("Left", Parts->Share.Left);
	}
	if (const UGloamBookWatch* Book = UGloamBookWatch::Get(&Mode))
	{
		Out.List("Book");
		Out.Row();
		Out.Flag("Woke", Book->bWoke);
		Out.Int("FloorFoes", Book->FloorFoes);
		Out.List("BookPack");
		for (const int32 Id : Book->BrokenPacks) { Out.Row(); Out.Int("Id", Id); }
	}
	const UGloamCompanionKeeper* Friends = UGloamCompanionKeeper::Get(&Mode);
	if (!Friends) { return; }
	Out.List("Friends");
	Out.Row();
	Out.Real("Spent", Friends->Spent);
	Out.Blob("Judged", Friends->Judged, sizeof(Friends->Judged));
	Out.Int("Tonics", Friends->Tonics);
	Out.Int("Dodges", Friends->Dodges);
	Out.Int("Smashed", Friends->Smashed);
	Out.Int("Felled", Friends->Felled);
	Out.Int("Priests", Friends->Priests);
	Out.Flag("Harmed", Friends->bHarmed);
	Out.Real("StoodFor", Friends->StoodFor);
	Out.Flag("Waits", Friends->Waits.IsValid() && Friends->WaitsTalk.IsValid());
	const AGloamCompanion* With = AGloamCompanion::With(&Mode);
	if (!With) { return; }
	Out.Word("With", Word(With->Who));
	Out.Flag("Guest", With->Post == AGloamCompanion::EPost::Guest);
	Out.Real("Share", With->HealthFraction());
	Out.Real("SkillA", With->SkillClock[0]);
	Out.Real("SkillB", With->SkillClock[1]);
	Out.Real("SkillC", With->SkillClock[2]);
}

// What the other parts of round five put on a floor. Each of them says itself what is worth keeping.
void FGloamFloorHand::WriteLater(AGloamGameMode& Mode, FWriter& Out)
{
	using namespace GloamFloorHandLocal;
#if __has_include("World/GloamFloorState.h")
	if (const AGloamFloorState* State = AGloamFloorState::Find(&Mode))
	{
		const AGloamFloorState::FKept Kept = State->Keep();
		Out.List("State");
		Out.Row();
		Out.Blob("Marks", Kept.Marks.GetData(), static_cast<size_t>(Kept.Marks.Num()));
		Out.Int("Spreads", Kept.Spreads);
		Out.Real("ValveRest", Kept.ValveRest);
		Out.List("StateLamp");
		for (const float Left : Kept.Lamps) { Out.Row(); Out.Real("Left", Left); }
	}
	if (const AGloamPastsBelow* Past = AGloamPastsBelow::Find(&Mode))
	{
		Out.List("Past");
		Out.Row();
		Out.Int("Read", Past->KeepRead());
	}
#endif
#if __has_include("Foes/GloamWild.h")
	Out.List("Wild");
	Out.Row();
	Out.Int("Signs", static_cast<int64>(UGloamWild::KeepSigns(&Mode)));
	if (const AGloamPlants* Plants = AGloamPlants::Find(&Mode)) { Out.Int("Plants", static_cast<int64>(Plants->Keep())); }
	Out.List("WildLure");
	for (const FVector& One : UGloamWild::KeepLures(&Mode)) { Out.Row(); Put(Out, "At", One); }
#endif
	if (const AGloamRoomPieces* Pieces = AGloamRoomPieces::Find(&Mode))
	{
		TArray<FGloamPieceState> Used;
		Pieces->Keep(Used);
		Out.List("Piece");
		for (const FGloamPieceState& One : Used)
		{
			Out.Row();
			Out.Int("Number", One.Number);
			Out.Word("Id", TCHAR_TO_UTF8(*One.Id.ToString()));
			Out.Int("Used", One.Used);
			Out.Int("Bits", One.Bits);
		}
	}
	const FGloamBelowFacts& Below = Mode.Info.Below;
	Out.List("Below");
	Out.Row();
	Out.Word("Journey", Word(Below.Journey));
	Out.Word("Light", Word(Below.Light));
	Out.Word("Weather", Word(Below.Weather));
	Out.Word("NextWeather", Word(Below.NextWeather));
	Out.Real("TurnsIn", Below.TurnsIn);
	Out.Real("WindYaw", Below.WindYaw);
	Out.Word("Watch", Word(Below.Watch));
	Out.Word("Machine", Word(Below.Machine));
	Out.Int("Sunk", Below.SunkLevel + 1);
	Out.Int("Arena", Below.Arena);
	if (Below.Border < EGloamBiome::Count) { Out.Word("Border", Word(Below.Border)); }
	Out.Flag("Walker", Below.bWalker);
	Out.Flag("Shoal", Below.bShoal);
	Out.Flag("Fishing", Below.bFishing);
	GloamFloorParts::Write(Mode, Out);
}

// ---------------------------------------------------------------- Making again, one: the plan

bool FGloamFloorHand::Begins(AGloamGameMode& Mode, UGloamHero& Hero)
{
	using namespace GloamFloorHandLocal;
	UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	if (!Keeper) { return false; }
	Keeper->Notes = UGloamFloorKeeper::FNotes();
	Keeper->Pending.Reset();
	if (Keeper->Held.empty() || !IsOwnFloor(&Mode)) { return false; }

	TUniquePtr<UGloamFloorKeeper::FPending> Waits = MakeUnique<UGloamFloorKeeper::FPending>();
	if (Waits->Floor.Open(Keeper->Held.data(), Keeper->Held.size()) != GloamFloorCodec::EFound::Good || !GloamFloorSave::IsOf(Waits->Floor.Head(), Hero.Data().Id))
	{
		Keeper->GiveUp(Mode, Hero, TEXT("its bytes make no sense"));
		return false;
	}
	const GloamFloorCodec::FHead& Head = Waits->Floor.Head();
	const FGloamHeroSave& Life = Hero.Data();
	if (Head.Floor != Mode.LoadFloor)
	{
		Keeper->Held.clear();                    // the player has chosen another floor: this one is left like any other
		return false;
	}
	const FRow Row = Waits->Floor.Row("Floor", 0);
	EGloamBiome Biome = EGloamBiome::Count;
	EGloamFoeKind Boss = EGloamFoeKind::Count;
	const TCHAR* Why = nullptr;
	if (TrialNow() <= 0) { Why = TEXT("floors are not kept any more"); }
	else if (Head.World != GloamFloorSave::WorldNumber) { Why = TEXT("this game makes other floors than the one that wrote it"); }
	else if (Head.Tries >= GloamFloorSave::MostTries) { Why = TEXT("it was opened twice and never got as far as being saved again"); }
	else if (Life.CurrentFloor != Head.Floor || Life.FloorVisits != Head.Visit || Life.HeroSeed != Head.HeroSeed || Head.Seed == 0) { Why = TEXT("it does not belong to this hero's present visit"); }
#if __has_include("Rules/GloamWays.h")
	else if (Life.Ways.Next.Floor != Head.Floor || Life.Ways.Next.Visit != Head.Visit || Life.Ways.Next.Seed != Head.Seed) { Why = TEXT("this hero has come to another floor"); }
#endif
	else if (Mode.ForcedSeed != 0 || Mode.ForcedStyle != INDEX_NONE || Mode.ForcedSet != INDEX_NONE || Mode.ForcedBiome != INDEX_NONE || Mode.ForcedBoss != EGloamFoeKind::Count) { Why = TEXT("the console asks for another one"); }
	else if (!Value(Row.Word("Biome"), Biome) || !Value(Row.Word("BossKind"), Boss)) { Why = TEXT("it names something unknown"); }
	if (Why)
	{
		Keeper->GiveUp(Mode, Hero, Why);
		return false;
	}

	Mode.ForcedBiome = static_cast<int32>(Biome);        // both only until Pins
	Mode.ForcedBoss = Boss;
	Hero.ClearBoons();                                   // SetFloor does it for a new floor
	Waits->Hero = Hero.Data();
	Keeper->Pending = MoveTemp(Waits);

	// Should the game die while this floor opens, the next start counts it. A floor that kills the game is given up after two tries.
	GloamFloorCodec::SetTries(Keeper->Held, static_cast<uint8>(Head.Tries + 1));
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(&Mode)) { Game->SaveHero(false); }
	return true;
}

int32 FGloamFloorHand::KeptSeed(const AGloamGameMode& Mode)
{
	const UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	return Keeper && Keeper->Pending ? Keeper->Pending->Floor.Head().Seed : 0;
}

void FGloamFloorHand::Pins(AGloamGameMode& Mode, UGloamHero& Hero)
{
	using namespace GloamFloorHandLocal;
	UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	if (!Keeper) { return; }
	const auto NoteSets = [Keeper, &Mode]() { Keeper->Notes.Sets.Reset(); for (const FGloamRoom& Room : Mode.Layout.Rooms) { Keeper->Notes.Sets.Add(static_cast<int32>(Room.Set)); } };
	if (!Keeper->Pending) { NoteSets(); return; }
	Mode.ForcedBiome = INDEX_NONE;
	Mode.ForcedBoss = EGloamFoeKind::Count;
	const FReader& In = Keeper->Pending->Floor;
	const FRow Row = In.Row("Floor", 0);
	bool bBad = !Value(Row.Word("Event"), Mode.Info.Event) || !Value(Row.Word("Road"), Mode.Info.Road);
	Mode.Info.Tide = Row.Int32("Tide");
	Mode.Info.Omens.Reset();
	for (uint32 Index = 0; Index < In.NumRows("Omen"); ++Index)
	{
		EGloamOmen One = EGloamOmen::None;
		if (Value(In.Row("Omen", Index).Word("Is"), One)) { Mode.Info.Omens.Add(One); } else { bBad = true; }
	}
	// The errands may have shaped a room, and may want another one by now. The same steps as GloamLayouts::ForceSet.
	const int32 NumRooms = Mode.Layout.Rooms.Num();
	bBad |= static_cast<int32>(In.NumRows("Room")) != NumRooms;
	for (int32 Index = 0; Index < NumRooms && !bBad; ++Index)
	{
		FGloamRoom& Room = Mode.Layout.Rooms[Index];
		const int32 Set = In.Row("Room", static_cast<uint32>(Index)).Int32("Set");
		if (static_cast<int32>(Room.Set) == Set) { continue; }
		Room.Set = static_cast<EGloamRoomSet>(Set);
		Mode.Layout.HazardCells.RemoveAll([&Room](const FIntPoint& Cell) { return Room.Cells.Contains(Cell); });
	}
	NoteSets();
	Keeper->Pending->bBad = bBad;
	SetFinds(Mode, In);                                  // before the first chest shows what lies in it
	Hero.ClearBoons();                                   // the omens of this moment gave theirs a few lines before
	GloamOmens::AddBoons(Hero, Mode.Info);
}

// What the hour, the harbour and the errands of that time had made of it. Before Pins, because a journey brings another plan.
bool FGloamFloorHand::PinsBelow(AGloamGameMode& Mode)
{
	using namespace GloamFloorHandLocal;
	const UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	if (!Keeper || !Keeper->Pending) { return false; }
	const FReader& In = Keeper->Pending->Floor;
	if (In.NumRows("Below") == 0) { return true; }
	const FRow Row = In.Row("Below", 0);
	FGloamBelowFacts Facts;
	bool bKnown = Value(Row.Word("Journey"), Facts.Journey) && Value(Row.Word("Light"), Facts.Light) && Value(Row.Word("Weather"), Facts.Weather);
	bKnown = bKnown && Value(Row.Word("NextWeather"), Facts.NextWeather) && Value(Row.Word("Watch"), Facts.Watch) && Value(Row.Word("Machine"), Facts.Machine);
	if (Row.Has("Border")) { bKnown = bKnown && Value(Row.Word("Border"), Facts.Border); }
	if (!bKnown) { return true; }                        // of a later version: the plan will not fit either, and then the floor is made anew
	Facts.TurnsIn = FMath::Clamp(Row.Real("TurnsIn"), 0.f, 3600.f);
	Facts.WindYaw = FMath::Clamp(Row.Real("WindYaw"), -360.f, 360.f);
	const int32 Sunk = Row.Int32("Sunk") - 1;
	Facts.SunkLevel = Sunk >= 0 && Sunk < Mode.Layout.Levels.Num() ? Sunk : INDEX_NONE;
	Facts.Arena = FMath::Clamp(Row.Int32("Arena"), 0, 2);
	Facts.bWalker = Row.Flag("Walker");
	Facts.bShoal = Row.Flag("Shoal");
	Facts.bFishing = Row.Flag("Fishing");
	Mode.Info.Below = Facts;
	return true;
}

// Takes the place of AGloamGameMode::FillFinds. Asked for twice: what is set up while loading may throw the cup and offer to the keeper.
void FGloamFloorHand::SetFinds(AGloamGameMode& Mode, const FReader& In)
{
	using namespace GloamFloorHandLocal;
	const FRow Row = In.Row("Finds", 0);
	GloamFinds::FLoad& Holds = Mode.Holds;
	Holds = GloamFinds::FLoad();
	Holds.Seed = Mode.Info.Seed;
	Holds.Floor = FMath::Max(1, Mode.Info.Floor);
	Holds.Tide = Mode.Info.Tide;
	Holds.bBossFloor = Mode.Info.bBossFloor;
	Holds.Luck = FMath::Clamp(Row.Real("Luck"), 0.f, 1000.f);
	Holds.bLampfail = Row.Flag("Lampfail");
	Holds.bSalvor = Row.Flag("Salvor");
	Holds.Region = Mode.Info.Biome;
	Holds.Boss = Mode.Info.bBossFloor ? Mode.Info.BossKind : EGloamFoeKind::Count;
	Holds.bKnowsFinder = Row.Flag("KnowsFinder");
	for (uint32 Index = 0; Index < In.NumRows("FindsFamily"); ++Index) { Holds.Finder.Lately.AddUnique(FName(*Text(In.Row("FindsFamily", Index).Word("Is")))); }
	for (uint32 Index = 0; Index < In.NumRows("FindsKind"); ++Index) { Holds.Finder.Kinds.AddUnique(FName(*Text(In.Row("FindsKind", Index).Word("Is")))); }
	Holds.MoreItems = FMath::Clamp(Row.Int32("MoreItems"), 0, 12);
	if (!Value(Row.Word("Class"), Holds.Class)) { Holds.Class = EGloamHeroClass::Count; }
	Holds.Eyes.Powers.Bits[0] = static_cast<uint64>(Row.Int("Powers"));
	Holds.Eyes.OtherPowers.Bits[0] = static_cast<uint64>(Row.Int("OtherPowers"));
	Holds.Eyes.Powers.Bits[1] = static_cast<uint64>(Row.Int("PowersHigh"));
	Holds.Eyes.Powers.Bits[2] = static_cast<uint64>(Row.Int("PowersThird"));
	Holds.Eyes.Powers.Bits[3] = static_cast<uint64>(Row.Int("PowersFourth"));
	Holds.Eyes.Powers.Bits[4] = static_cast<uint64>(Row.Int("PowersFifth"));
	Holds.Eyes.Powers.Bits[5] = static_cast<uint64>(Row.Int("PowersSixth"));
	Holds.Eyes.Powers.Bits[6] = static_cast<uint64>(Row.Int("PowersSeventh"));
	Holds.Eyes.Powers.Bits[7] = static_cast<uint64>(Row.Int("PowersEighth"));
	Holds.Eyes.OtherPowers.Bits[1] = static_cast<uint64>(Row.Int("OtherPowersHigh"));
	Holds.Eyes.OtherPowers.Bits[2] = static_cast<uint64>(Row.Int("OtherPowersThird"));
	Holds.Eyes.OtherPowers.Bits[3] = static_cast<uint64>(Row.Int("OtherPowersFourth"));
	Holds.Eyes.OtherPowers.Bits[4] = static_cast<uint64>(Row.Int("OtherPowersFifth"));
	Holds.Eyes.OtherPowers.Bits[5] = static_cast<uint64>(Row.Int("OtherPowersSixth"));
	Holds.Eyes.OtherPowers.Bits[6] = static_cast<uint64>(Row.Int("OtherPowersSeventh"));
	Holds.Eyes.OtherPowers.Bits[7] = static_cast<uint64>(Row.Int("OtherPowersEighth"));
	Holds.Eyes.Lines = static_cast<uint64>(Row.Int("Lines"));
	Holds.Eyes.OtherLines = static_cast<uint64>(Row.Int("OtherLines"));
	auto ReadSlot=[&Row](const char* Key)
	{
		const int64 Index=Row.Int(Key);
		return Index>0 && Index<GloamCount<EGloamSlot>()?static_cast<EGloamSlot>(Index):EGloamSlot::None;
	};
	Holds.Eyes.Focus=ReadSlot("LootFocus");
	Holds.Eyes.CatchUp=ReadSlot("LootCatchUp");
	Holds.Eyes.bFallenBehind=Row.Int("LootBehind")==1;
	Holds.Eyes.Protection=ReadSlot("LootProtection");
	for (uint32 Index = 0; Index < In.NumRows("FindsSet"); ++Index) { Holds.Eyes.Sets.AddUnique(FName(*Text(In.Row("FindsSet", Index).Word("Is")))); }
	for (uint32 Index = 0; Index < In.NumRows("FindsHelp"); ++Index)
	{
		const FRow One = In.Row("FindsHelp", Index);
		GloamFinds::FHelp Help;
		if (!Value(One.Word("Power"), Help.Power)) { continue; }
		Help.Times = FMath::Clamp(One.Real("Times"), 1.f, 100.f);
		Holds.Helps.Add(Help);
	}
	Mode.SlotsOfPast();
	Mode.OneStoried.Restore(Row.Flag("StoriedHeld"), static_cast<uint32>(Row.Int("StoriedLot")));
	TArray<int32> Counts;
	for (uint32 Index = 0; Index < In.NumRows("Cup"); ++Index) { Counts.Add(In.Row("Cup", Index).Int32("Is")); }
	if (!Mode.Cup.Unpack(Mode.Info.Seed, Counts)) { UE_LOG(LogGloam, Warning, TEXT("The dice of floor %d count from the beginning again."), Mode.Info.Floor); }
}

bool FGloamFloorHand::Differs(AGloamGameMode& Mode)
{
	UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Keeper || !Hero) { return false; }
	Keeper->Notes.Plan = PlanMark(Mode);
	UE_LOG(LogGloam, Log, TEXT("Plan of floor %d, seed %d%s: %s"), Mode.Info.Floor, Mode.Info.Seed, Keeper->Pending ? (Keeper->Pending->bBad ? TEXT(", opened again and unfit") : TEXT(", opened again")) : TEXT(""), *PlanParts(Mode));
	if (!Keeper->Pending) { return false; }
	const bool bSame = !Keeper->Pending->bBad && Mode.Info.Seed == Keeper->Pending->Floor.Head().Seed && Keeper->Notes.Plan == Keeper->Pending->Floor.Head().Plan;
	if (bSame) { return false; }
	UE_LOG(LogGloam, Error, TEXT("Floor %d, seed %d: the plan did not come out as it was when the hero left it. This must never happen within one version of the game"), Mode.Info.Floor, Mode.Info.Seed);
	Keeper->GiveUp(Mode, *Hero, TEXT("the same seed gives another plan now. WorldNumber should have been raised"));
	Mode.Holds = GloamFinds::FLoad();                    // that was the old floor's
	Mode.OneStoried = GloamFinds::FKeeper();
	return true;
}

// ---------------------------------------------------------------- Two: chests and foes, behind the cover

void FGloamFloorHand::NoteChest(AGloamGameMode& Mode, AGloamUsable& Chest, const GloamFinds::FGiver& Giver)
{
	if (UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode)) { Keeper->Notes.Chests.Add({ &Chest, Giver }); }
}

// As AGloamGameMode::PlaceChest, without its dice: what lies in it was decided long ago.
void FGloamFloorHand::PlaceChest(AGloamGameMode& Mode, const FRow& Row)
{
	using namespace GloamFloorHandLocal;
	GloamFinds::FGiver Giver;
	Giver.Kind = GloamFinds::EGiver::Chest;
	Giver.Who = static_cast<GloamDice::EWho>(static_cast<uint32>(Row.Int("Who")));
	Giver.Which = Row.Int32("Which");
	Giver.Count = FMath::Clamp(Row.Int32("Count"), 1, 12);
	if (!Value(Row.Word("AtLeast"), Giver.AtLeast)) { Giver.AtLeast = EGloamRarity::Plain; }
	AGloamUsable* Chest = Mode.PlaceUsable(EGloamUsable::SeaChest, Get(Row, "At"));
	if (!Chest) { return; }
	Chest->OnUsed.BindUObject(&Mode, &AGloamGameMode::OnChestUsed, Giver);
	NoteChest(Mode, *Chest, Giver);
	if (Row.Flag("Open"))
	{
		Chest->DressChest(GloamHdProps::GradeName(GloamFinds::Best(Mode.Holds, Giver, Mode.OneStoried)));
		Chest->SetReady(false);
		Chest->OpenLid();
		Chest->SetLight(Amber, 6.f);
		return;
	}
	Mode.ShowLid(*Chest, Giver);
}

bool FGloamFloorHand::PlacesChests(AGloamGameMode& Mode)
{
	const UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	if (!Keeper || !Keeper->Pending) { return false; }
	// Those behind a wall that is still shut in this moment come in Settles, when it is open.
	const FReader& In = Keeper->Pending->Floor;
	for (uint32 Index = 0; Index < In.NumRows("Chest"); ++Index)
	{
		const FRow Row = In.Row("Chest", Index);
		if (Mode.Info.IsOpen(Mode.Info.WorldToCell(GloamFloorHandLocal::Get(Row, "At")))) { PlaceChest(Mode, Row); }
	}
	return true;
}

bool FGloamFloorHand::QueuesFoes(AGloamGameMode& Mode)
{
	const UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	return Keeper && Keeper->Pending;
}

bool FGloamFloorHand::Raises(AGloamGameMode& Mode, double Seconds)
{
	UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	if (!Keeper || !Keeper->Pending) { return false; }
	UGloamFloorKeeper::FPending& Now = *Keeper->Pending;
#if __has_include("Foes/GloamWild.h")
	if (Now.NextFoe == 0)
	{
		// The first animal lays out what all of them live by, so what lies beside the nests has to be known before.
		TArray<FVector> Lures;
		for (uint32 Index = 0; Index < Now.Floor.NumRows("WildLure"); ++Index) { Lures.Add(GloamFloorHandLocal::Get(Now.Floor.Row("WildLure", Index), "At")); }
		UGloamWild::RestoreLures(&Mode, Lures);
	}
#endif
	if (Now.NextFoe == 0) { UGloamPowers::Begin(Mode); }         // the sides, before anybody has one
	const int32 All = static_cast<int32>(Now.Floor.NumRows("Foes"));
	const double Until = FPlatformTime::Seconds() + Seconds;
	while (Now.NextFoe < All)
	{
		Now.Foes.Add(RaiseOne(Mode, *Keeper, Now.Floor.Row("Foes", static_cast<uint32>(Now.NextFoe++))));
		if (FPlatformTime::Seconds() >= Until) { break; }
	}
	return Now.NextFoe < All;
}

// As AGloamGameMode::SpawnAs, without multiplying the shares of the floor in once more.
AGloamFoe* FGloamFloorHand::RaiseOne(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, const FRow& Row)
{
	using namespace GloamFloorHandLocal;
	FGloamFoeSpawn Spawn;
	if (!Value(Row.Word("Kind"), Spawn.Kind)) { return nullptr; }          // of a later game
	const FGloamFoeInfo& Table = GloamRules::Foe(Spawn.Kind);
	TSubclassOf<AGloamFoe> Type = AGloamFoe::ClassFor(Spawn.Kind);
	if (const char* Class = Row.Word("Class"); *Class)
	{
		UClass* Found = FindObject<UClass>(nullptr, *Text(Class));
		if (!Found || !Found->IsChildOf(AGloamFoe::StaticClass()) || Found->HasAnyClassFlags(CLASS_Abstract)) { return nullptr; }
		Type = Found;
	}
	if (!Type) { return nullptr; }
	Spawn.Number = Row.Int32("Number");
	Spawn.Floor = FMath::Max(1, Row.Int32("Floor"));
	Spawn.HealthScale = FMath::Max(0.01f, Row.Real("HealthScale"));
	Spawn.DamageScale = FMath::Max(0.f, Row.Real("DamageScale"));
	Spawn.bNoRewards = Row.Flag("NoRewards");
	Spawn.bLeader = Row.Flag("Leader");
	for (const char* Key : { "TraitA", "TraitB", "TraitC", "TraitD", "TraitE", "TraitF" })
	{
		EGloamTrait Trait = EGloamTrait::Kindled;
		if (Value(Row.Word(Key), Trait)) { Spawn.Traits.Add(Trait); }
	}
	// The number of a group also says which group it is. It gets a fresh one, or a group that is called later could be meant by it.
	if (const int32 Pack = Row.Int32("Pack"); Pack > 0)
	{
		int32& Fresh = Keeper.Pending->Packs.FindOrAdd(Pack);
		if (Fresh == 0) { Fresh = UGloamPacks::NextId(UGloamPacks::GroupOf(Pack)); }
		Spawn.Pack = Fresh;
	}

	const float Growth = Spawn.Traits.Num() > 0 && !Table.bBoss ? 1.2f : 1.f;
	const FVector Wanted = Get(Row, "At", Mode.Info.CellToWorld(Mode.Info.Exit));
	FVector Spot = Wanted;
	if (!Table.bBoss) { Mode.Flow.FindFreeNear(Wanted, Table.CapsuleRadius * Growth + 8.f, Spot); }
	Spot.Z = 0.0;
	Spawn.Location = Spot;
	const FTransform Place(FRotator(0.f, Row.Real("Yaw"), 0.f), Spot + FVector(0.0, 0.0, Table.CapsuleHalfHeight * Growth + 3.0));
	AGloamFoe* Foe = Mode.GetWorld()->SpawnActorDeferred<AGloamFoe>(Type, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Foe) { return nullptr; }
	Foe->Setup(Spawn);
	Foe->OnFallen.AddUObject(&Mode, &AGloamGameMode::HandleFoeFallen);
	Foe->FinishSpawning(Place);
	Mode.Foes.Add(Foe);

	// The numbers of that time win over what the tables say today: a foe does not change while the game is shut.
	const float Full = Row.Real("Full");
	if (Full > 0.f) { Foe->SetMaxHealth(Full, true); }
	const float Health = TrialNow() == 2 || Full <= 0.f ? Foe->MaxHealth : Row.Real("Health");
	Foe->Health = FMath::Clamp(Health, FMath::Min(1.f, Foe->MaxHealth), Foe->MaxHealth);
	if (Row.Real("Hit") > 0.f) { Foe->BaseHit = Row.Real("Hit"); }
	Foe->bRaised = Row.Flag("Raised");
	if (UGloamPacks* Packs = Spawn.Pack > 0 ? UGloamPacks::Get(&Mode) : nullptr) { Packs->Join(*Foe); }
#if __has_include("Foes/GloamWild.h")
	UGloamWild::Join(*Foe);
	UGloamWild::Restore(*Foe, static_cast<uint64>(Row.Int("Wild")), Get(Row, "Nest"));
	Foe->HarmTaken.Hero = FMath::Max(0.f, Row.Real("HarmHero"));
	Foe->HarmTaken.Foes = FMath::Max(0.f, Row.Real("HarmFoes"));
#endif
	UGloamPowers::RaiseFoe(*Foe, Row);
	if (const char* Name = Row.Word("Name"); *Name) { Foe->FoeName = FText::FromString(Text(Name)); }
	if (Foe->IsElite() && Mode.Info.HasOmen(EGloamOmen::LongNight)) { Foe->ShowGlow(FLinearColor(1.f, 0.72f, 0.35f), 0.9f); }
	if (Row.Flag("Beast")) { Mode.Beast = Foe; }
	if (Row.Flag("Boss"))
	{
		Mode.Boss = Foe;
		if (AGloamBoss* Great = Cast<AGloamBoss>(Foe)) { Great->OnStage.AddUObject(&Mode, &AGloamGameMode::BossTurned); }
	}
	return Foe;
}

// ---------------------------------------------------------------- Three: everything else, in the frame before the cover lifts

void FGloamFloorHand::OpenNooks(AGloamGameMode& Mode, const FReader& In)
{
	if (!Mode.Builder) { return; }
	for (uint32 Each = 0; Each < In.NumRows("Nook"); ++Each)
	{
		const int32 Index = In.Row("Nook", Each).Int32("Number") - 1;
		if (Index < 0 || Index >= Mode.Builder->NumNooks() || Mode.Builder->IsNookOpen(Index)) { continue; }
		// The quiet half of AGloamGameMode::OpenNook.
		const FGloamNook Nook = Mode.Builder->NookPlan(Index);
		const bool bVault = Mode.Builder->IsVault(Index);
		Mode.Builder->OpenNook(Index);
		GloamLayouts::OpenNook(Mode.Layout, Nook);
		Mode.Info.Cells = Mode.Layout.Cells;
		Mode.Flow.OpenCells(Nook.Cells, EGloamCell::Room);
		Mode.Flow.OpenCells({ Nook.Throat }, EGloamCell::Passage);
		if (!bVault || !Mode.Hazards) { continue; }

		// The traps of the vault stand where AGloamGameMode::OpenVault puts them: the same order, the same distances.
		TArray<FIntPoint> Cells = Nook.Cells;
		Cells.Sort([&Nook](const FIntPoint& A, const FIntPoint& B)
		{
			const int32 FarA = FMath::Abs(A.X - Nook.Throat.X) + FMath::Abs(A.Y - Nook.Throat.Y);
			const int32 FarB = FMath::Abs(B.X - Nook.Throat.X) + FMath::Abs(B.Y - Nook.Throat.Y);
			return FarA != FarB ? FarA > FarB : (A.X != B.X ? A.X < B.X : A.Y < B.Y);
		});
		const auto Apart = [](const TArray<FIntPoint>& List, const FIntPoint& C)
		{
			for (const FIntPoint& Other : List) { if (FMath::Max(FMath::Abs(C.X - Other.X), FMath::Abs(C.Y - Other.Y)) < 2) { return false; } }
			return true;
		};
		TArray<FIntPoint> Chests;
		for (const FIntPoint& Cell : Cells) { if (Chests.Num() < 3 && Apart(Chests, Cell)) { Chests.Add(Cell); } }
		TArray<FIntPoint> Traps;
		TArray<FVector> Spots;
		for (const FIntPoint& Cell : Cells)
		{
			if (Traps.Num() >= 5 || Chests.Contains(Cell) || !Apart(Traps, Cell) || !Apart({ Nook.Throat }, Cell)) { continue; }
			Traps.Add(Cell);
			Spots.Add(Mode.Info.CellToWorld(Cell));
		}
		Mode.Hazards->Fill(&Mode, Mode.Flow, Spots, Mode.Info.Biome);
	}
}

void FGloamFloorHand::BreakThings(AGloamGameMode& Mode, const FReader& In)
{
	AGloamBreakables* All = Mode.Breakables;
	const FRow Row = In.Row("Broken", 0);
	const uint8_t* Bits = nullptr;
	size_t Count = 0;
	if (!All || Row.Int32("Things") != All->Things.Num() || !Row.Blob("Bits", Bits, Count) || Count < static_cast<size_t>((All->Things.Num() + 3) / 4)) { return; }
	TSet<UInstancedStaticMeshComponent*> Changed;
	for (int32 Index = 0; Index < All->Things.Num(); ++Index)
	{
		AGloamBreakables::FThing& Thing = All->Things[Index];
		const uint8 State = (Bits[Index / 4] >> (Index % 4 * 2)) & 3;
		const bool bCrate = Thing.Kind == EGloamBreakable::Crate;
		if (State & 1)
		{
			// Gone without a sound: the quiet half of AGloamBreakables::Break.
			const FTransform Nothing(FQuat::Identity, Thing.At, FVector::ZeroVector);
			const int32 Kind = static_cast<int32>(Thing.Kind);
			if (UInstancedStaticMeshComponent* Sheet = All->Sheets.IsValidIndex(Kind) ? All->Sheets[Kind].Get() : nullptr)
			{
				Sheet->UpdateInstanceTransform(Thing.Index, Nothing, true, false, true);
				Changed.Add(Sheet);
			}
			if (UBoxComponent* Block = Thing.Block.Get()) { Block->DestroyComponent(); }
			if (All->Flow) { All->Flow->RemoveDisc(Thing.At); }
			Thing.bBroken = true;
		}
		if (State & 2) { Thing.bEmpty = true; }
		if (State != 0 && bCrate && All->Lids.IsValidIndex(Thing.Index) && All->LidSheet)
		{
			// The lid lies flat beside an open crate, and is gone with a broken one. Age 0 or more: it is no longer on its crate.
			AGloamBreakables::FLid& Lid = All->Lids[Thing.Index];
			Lid.Age = 1.f;
			Lid.Speed = FVector::ZeroVector;
			Lid.At = Thing.At + FRotator(0.f, Thing.Yaw, 0.f).Vector() * 70.0 + FVector(0.0, 0.0, 4.0);
			Lid.Turn = FQuat(FVector::UpVector, FMath::DegreesToRadians(static_cast<double>(Thing.Yaw) + 25.0));
			const FVector Size = (State & 1) ? FVector::ZeroVector : FVector(Lid.Scale);
			All->LidSheet->UpdateInstanceTransform(Thing.Index, All->LidFix * FTransform(Lid.Turn, Lid.At, Size), true, false, true);
			Changed.Add(All->LidSheet.Get());
		}
	}
	for (UInstancedStaticMeshComponent* Sheet : Changed) { Sheet->MarkRenderStateDirty(); }
}

void FGloamFloorHand::ReadLook(AGloamUsable& Thing, const FRow& Row, bool bMove)
{
	using namespace GloamFloorHandLocal;
	if (FCStringAnsi::Strcmp(Row.Word("Usable"), Word(Thing.Kind)) != 0) { return; }
	if (bMove) { Thing.SetActorLocationAndRotation(Get(Row, "At", Thing.GetActorLocation()), FRotator(0.f, Row.Real("Yaw"), 0.f)); }
	Thing.SetReady(Row.Flag("Ready"));
	if (Row.Flag("Lid")) { Thing.OpenLid(); } else { Thing.ShutLid(); }
	const FVector Colour = Get(Row, "Colour", FVector::OneVector);
	Thing.SetLight(FLinearColor(static_cast<float>(Colour.X), static_cast<float>(Colour.Y), static_cast<float>(Colour.Z)), Row.Real("Candela"), FMath::Max(50.f, Row.Real("Radius")));
	if (Row.Flag("Hidden"))
	{
		Thing.SetActorHiddenInGame(true);
		Thing.Unblock();
	}
}

void FGloamFloorHand::SetWorks(AGloamGameMode& Mode, const FReader& In)
{
	using namespace GloamFloorHandLocal;
	if (AGloamSetPieces* Pieces = Mode.SetPieces; Pieces && static_cast<int32>(In.NumRows("Work")) == Pieces->Works.Num())
	{
		if (In.Row("Arena", 0).Flag("Quiet")) { Pieces->Quiet(); }
		for (int32 Index = 0; Index < Pieces->Works.Num(); ++Index)
		{
			const FRow Row = In.Row("Work", static_cast<uint32>(Index));
			AGloamSetPieces::FWork& One = Pieces->Works[Index];
			const uint8 State = static_cast<uint8>(FMath::Clamp(Row.Int32("State"), 0, 3));
			const auto Away = [Pieces, &One]()
			{
				// Free, but not Hide: that one lets it burst again.
				One.State = WorkSpent;
				Pieces->Free(One);
				if (One.Body) { One.Body->SetVisibility(false); }
			};
			switch (One.Plan.Kind)
			{
			case EGloamWork::OilBarrel:
			case EGloamWork::RollBarrel:
			case EGloamWork::BookTower:
			case EGloamWork::IceBlock:
				if (State != 0) { Away(); }                 // begun is done: the blow it would have dealt is over
				break;
			case EGloamWork::InkVat:
				if (State != 0) { One.State = WorkSpent; }
				break;
			case EGloamWork::Chandelier:
				if (State != 0) { One.State = WorkSpent; if (One.Body) { One.Body->SetVisibility(false); } }
				break;
			case EGloamWork::Lift:
				One.State = State;                          // on its way it goes on, because foes and a chest come with it
				One.Clock = Row.Real("Clock");
				One.Beat = Row.Real("Beat");
				break;
			case EGloamWork::TiltRaft:
				One.Beat = Row.Real("Beat");                // it says only once what it does
				break;
			case EGloamWork::Lever:
			case EGloamWork::Valve:
			case EGloamWork::Fountain:
			case EGloamWork::Organ:
			case EGloamWork::Globe:
				One.State = State;
				One.Clock = Row.Real("Clock");
				One.Beat = Row.Real("Beat");
				if (AGloamUsable* Handle = One.Handle.Get()) { ReadLook(*Handle, Row, false); }
				break;
			default:
				break;                                      // coils fill again, vents have closed, lights turn, arena spots wait
			}
		}
	}

	AGloamRegionRooms* Region = AGloamRegionRooms::Find(&Mode);
	if (!Region || static_cast<int32>(In.NumRows("Region")) != Region->Works.Num()) { return; }
	for (int32 Index = 0; Index < Region->Works.Num(); ++Index)
	{
		const FRow Row = In.Row("Region", static_cast<uint32>(Index));
		AGloamRegionRooms::FWork& One = Region->Works[Index];
		if (One.Plan.Kind == EGloamRegionWork::PostTube) { continue; }      // whoever was in it has got out
		One.State = static_cast<uint8>(FMath::Clamp(Row.Int32("State"), 0, static_cast<int32>(AGloamRegionRooms::Spent)));
		One.Clock = Row.Real("Clock");
		One.Beat = Row.Real("Beat");
		One.Count = Row.Int32("Count");
		One.Turn = Row.Real("Turn");
		One.Speed = Row.Real("Speed");
		if (AGloamUsable* Handle = One.Handle.Get()) { ReadLook(*Handle, Row, false); }
	}
	const FRow Told = In.Row("RegionTold", 0);
	Region->bShowsExit = Told.Flag("Exit");
	Region->bShowsChest = Told.Flag("Chest");
	Region->ChestAt = Get(Told, "ChestAt");
	Region->Found.Reset();
	for (uint32 Index = 0; Index < In.NumRows("RegionFound"); ++Index) { Region->Found.Add(In.Row("RegionFound", Index).Int32("Number") - 1); }
	Region->WayOut.Reset();
	for (uint32 Index = 0; Index < In.NumRows("RegionWayOut"); ++Index) { Region->WayOut.Add(Get(In.Row("RegionWayOut", Index), "At")); }
	Region->WayToChest.Reset();
	for (uint32 Index = 0; Index < In.NumRows("RegionWayToChest"); ++Index) { Region->WayToChest.Add(Get(In.Row("RegionWayToChest", Index), "At")); }
}

void FGloamFloorHand::SetEvent(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, const FReader& In)
{
	using namespace GloamFloorHandLocal;
	UGloamFloorEvent* Event = Mode.Event;
	const FRow Row = In.Row("Event", 0);
	EGloamEvent Kind = EGloamEvent::None;
	if (!Event || !Value(Row.Word("Kind"), Kind) || Kind != Event->Kind) { return; }
	const EGloamEventState State = static_cast<EGloamEventState>(FMath::Clamp(Row.Int32("State"), 0, static_cast<int32>(EGloamEventState::Lost)));
	Event->State = State;
	Event->Clock = Row.Real("Clock");
	Event->NextWave = Row.Real("NextWave");
	Event->AwayFor = Row.Real("AwayFor");
	Event->bWarnedAway = Row.Flag("WarnedAway");
	Event->LampsLit = Row.Int32("LampsLit");
	Event->GuardsDown = Row.Int32("GuardsDown");
	Event->NestLeft = Row.Int32("NestLeft");
	Event->WavesSent = Row.Int32("WavesSent");
	Event->CartHealth = Row.Real("CartHealth");
	Event->MarksFound = Row.Int32("MarksFound");
	Event->bOtherMade = Row.Flag("OtherMade");
	Event->bKeeperMade = Row.Flag("KeeperMade");
	Event->bGreeted = Row.Flag("Greeted");
	Event->Path.Reset();
	for (uint32 Index = 0; Index < In.NumRows("EventPath"); ++Index) { Event->Path.Add(Get(In.Row("EventPath", Index), "At")); }
	Event->PathAt = FMath::Clamp(Row.Int32("PathAt"), 0, FMath::Max(0, Event->Path.Num() - 1));
	if (static_cast<int32>(In.NumRows("EventVoice")) == Event->Voices.Num())
	{
		for (int32 Index = 0; Index < Event->Voices.Num(); ++Index) { Event->Voices[Index] = In.Row("EventVoice", static_cast<uint32>(Index)).Real("Left"); }
	}

	const bool bMoves = Kind == EGloamEvent::Smuggler || Kind == EGloamEvent::StrayLantern;
	const bool bGone = (Kind == EGloamEvent::BeastNest && Event->NestLeft <= 0) || (Kind == EGloamEvent::Smuggler && State != EGloamEventState::Idle);
	for (int32 Index = 0; Index < Event->Things.Num(); ++Index)
	{
		AGloamUsable* Thing = Event->Things[Index];
		if (!IsValid(Thing)) { continue; }
		const FRow Look = In.Row("EventThing", static_cast<uint32>(Index));
		if (bGone && Index == 0) { Mode.Flow.RemoveDisc(Thing->GetActorLocation()); }       // from where it stood at first, before it moves
		if (Look.Has("Usable")) { ReadLook(*Thing, Look, bMoves); }
		else { Thing->SetReady(false); Thing->SetActorHiddenInGame(true); Thing->Unblock(); }     // it had been taken away
	}
	if (Kind == EGloamEvent::StrayLantern && State != EGloamEventState::Idle && State != EGloamEventState::Running)
	{
		if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->EndTrail(Event->LanternTrail); }
	}
	Event->Guards.Reset();
	Event->Other.Reset();
	const TArray<TWeakObjectPtr<AGloamFoe>>& Foes = Keeper.Pending->Foes;
	for (int32 Index = 0; Index < Foes.Num(); ++Index)
	{
		const FRow Who = In.Row("Foes", static_cast<uint32>(Index));
		if (!Foes[Index].IsValid()) { continue; }
		if (Who.Flag("Guard")) { Event->Guards.Add(Foes[Index]); }
		if (Who.Flag("Mirror")) { Event->Other = Foes[Index]; }
	}
}

void FGloamFloorHand::LayLoot(AGloamGameMode& Mode, const FReader& In, const FGloamHeroSave& Hero)
{
	using namespace GloamFloorHandLocal;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	TSet<FGuid> Laid;
	for (uint32 Index = 0; Index < In.NumRows("Loot"); ++Index)
	{
		const FRow Row = In.Row("Loot", Index);
		EGloamPickup What = EGloamPickup::Count;
		if (!Value(Row.Word("What"), What)) { continue; }
		FVector Rest = Get(Row, "At", Mode.Info.CellToWorld(Mode.Info.Start));
		if (!Mode.Flow.IsFree(Rest)) { Mode.Flow.FindFreeNear(Rest, 10.f, Rest); }          // never where nobody can reach it
		FGloamItem Item;
		FGloamLens Lens;
		EGloamPart Part = EGloamPart::None;
		if (What == EGloamPickup::Item)
		{
			if (!GloamFloorSave::ReadItem(Row, "Item", Item) || Laid.Contains(Item.Id) || IsTaken(&Mode, Hero, Item.Id)) { continue; }
			Laid.Add(Item.Id);
		}
		if (What == EGloamPickup::Lens && !GloamFloorSave::ReadLens(Row, "Lens", Lens)) { continue; }
		if (What == EGloamPickup::Part && (!Value(Row.Word("Part"), Part) || Part == EGloamPart::None)) { continue; }
		AGloamPickup* Drop = Mode.GetWorld()->SpawnActor<AGloamPickup>(AGloamPickup::StaticClass(), FVector(Rest.X, Rest.Y, 30.0), FRotator::ZeroRotator, Params);
		if (!Drop) { continue; }
		const int32 Amount = FMath::Max(1, Row.Int32("Amount"));
		switch (What)
		{
		case EGloamPickup::Item:
			Drop->HoldItem(Item, Rest);
			GloamShots::Treasure(Drop, Item.Rarity);
			Mode.Usables.Add(Drop);
			break;
		case EGloamPickup::Lens: Drop->HoldLens(Lens, Rest); break;
		case EGloamPickup::Part: Drop->HoldPart(Part, Amount, Rest); break;
		default:                 Drop->HoldLoose(What, Amount, Rest); break;
		}
	}
}

void FGloamFloorHand::SetHero(AGloamGameMode& Mode, const FReader& In)
{
	using namespace GloamFloorHandLocal;
	AGloamWizard* Wizard = AGloamWizard::Find(&Mode);
	const FRow Row = In.Row("Hero", 0);
	if (!Wizard || !Row.Has("At")) { return; }
	const bool bAtDoor = TrialNow() == 2;
	FVector Spot = Get(Row, bAtDoor ? "Door" : "At", Mode.Info.CellToWorld(Mode.Info.Start));
	FVector Free = Spot;
	if (!Mode.Flow.IsFree(Spot, 40.f)) { Spot = Mode.Flow.FindFreeNear(Spot, 45.f, Free) ? Free : Mode.Info.CellToWorld(Mode.Info.Start); }
	Spot.Z = Wizard->GetActorLocation().Z;               // SpawnWizard has put him on his feet
	Wizard->SetActorLocationAndRotation(Spot, FRotator(0.f, Row.Real("Yaw"), 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	Wizard->LastSafe = Spot * FVector(1.0, 1.0, 0.0);
	Wizard->FaceYaw = Row.Real("Yaw");

	// Never fallen, never above what he can have today.
	Wizard->Health = FMath::Clamp(Row.Real("Health"), FMath::Min(1.f, Wizard->MaxHealth), Wizard->MaxHealth);
	Wizard->Mana = FMath::Clamp(Row.Real("Mana"), 0.f, Wizard->GetMaxMana());
	Wizard->Tonics = FMath::Clamp(Row.Int32("Tonics"), 0, 12);
	Wizard->DodgeLeft = FMath::Clamp(Row.Real("DodgeLeft"), 0.f, 30.f);
	Wizard->DodgeTotal = FMath::Max(0.01f, Row.Real("DodgeTotal"));
	Wizard->DodgesReady = FMath::Clamp(Row.Int32("DodgesReady"), 0, 2);
	Wizard->TonicLeft = FMath::Clamp(Row.Real("TonicLeft"), 0.f, 30.f);
	Wizard->TonicTick = Row.Real("TonicTick");
	Wizard->TonicPerSecond = FMath::Max(0.f, Row.Real("TonicPerSecond"));
	Wizard->SafeLeft = SafeSeconds;
	Mode.TonicsSeen = Wizard->Tonics;
	if (UGloamSpellCaster* Caster = Wizard->GetCaster())
	{
		if (Row.Real("Ward") > 0.f)
		{
			Wizard->RaiseWard(Row.Real("Ward"));
			Caster->WardLeft = FMath::Clamp(Row.Real("WardLeft"), 0.f, 60.f);
			Caster->WardRank = FMath::Clamp(Row.Int32("WardRank"), 0, 5);
			Caster->LentLeft = FMath::Clamp(Row.Real("LentLeft"), 0.f, 60.f);
		}
		for (uint32 Index = 0; Index < In.NumRows("Cooldown"); ++Index)
		{
			const FRow One = In.Row("Cooldown", Index);
			EGloamSpell Skill = EGloamSpell::None;
			const int32 Which = Value(One.Word("Skill"), Skill) ? GloamIndex(Skill) : INDEX_NONE;
			if (Which < 0 || Which >= GloamCount<EGloamSpell>()) { continue; }
			Caster->Left[Which] = FMath::Clamp(One.Real("Left"), 0.f, 300.f);
			Caster->Total[Which] = FMath::Max(Caster->Left[Which], One.Real("Total"));
		}
	}
	Mode.HeroCell = Mode.Info.WorldToCell(Spot);
	Mode.Flow.FlowFrom(Mode.HeroCell);
}

void FGloamFloorHand::Settles(AGloamGameMode& Mode)
{
	using namespace GloamFloorHandLocal;
	UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Keeper || !Hero) { return; }
	Keeper->Notes.Furniture = FurnitureMark(Mode);
	if (!Keeper->Pending) { return; }
	const FReader& In = Keeper->Pending->Floor;
	const FRow Row = In.Row("Floor", 0);

	OpenNooks(Mode, In);
	FGloamExtrasHand::Read(Mode, In);
	if (Keeper->Notes.Furniture == In.Head().Furniture)
	{
		BreakThings(Mode, In);
		SetWorks(Mode, In);
	}
	else { UE_LOG(LogGloam, Warning, TEXT("The furniture of floor %d stands otherwise than it did. It is whole again; everything else is kept."), Mode.Info.Floor); }
	SetEvent(Mode, *Keeper, In);
	SetLater(Mode, In);
	for (uint32 Index = 0; Index < In.NumRows("Chest"); ++Index)
	{
		const FRow Chest = In.Row("Chest", Index);
		const FVector At = Get(Chest, "At");
		const bool bStands = Keeper->Notes.Chests.ContainsByPredicate([&At](const UGloamFloorKeeper::FChest& One) { return One.Thing.IsValid() && FVector::DistSquared2D(One.Thing->GetActorLocation(), At) < 4.0; });
		if (!bStands) { PlaceChest(Mode, Chest); }
	}
	for (uint32 Index = 0; Index < In.NumRows("Usable"); ++Index)
	{
		const FRow One = In.Row("Usable", Index);
		if (FCStringAnsi::Strcmp(One.Word("Kind"), "HomeBell") == 0)
		{
			if (AGloamUsable* Bell = Mode.PlaceUsable(EGloamUsable::HomeBell, Get(One, "At")))
			{
				Bell->OnUsed.BindUObject(&Mode, &AGloamGameMode::OnHomeBellUsed);
				Bell->SetLight(Quiet, 30.f, 800.f);
			}
			continue;
		}
		for (const TWeakObjectPtr<AGloamUsable>& Entry : Mode.Usables)
		{
			if (AGloamUsable* Shrine = Entry.Get(); Shrine && Shrine->Kind == EGloamUsable::Shrine) { ReadLook(*Shrine, One, false); }
		}
	}
	LayLoot(Mode, In, Keeper->Pending->Hero);

	// The map, last of the plan because opening a nook shows it.
	const FRow Seen = In.Row("Seen", 0);
	const uint8_t* Bits = nullptr;
	size_t Count = 0;
	if (Seen.Int32("Cells") == Mode.Info.Seen.Num() && Seen.Blob("Bits", Bits, Count) && Count >= static_cast<size_t>((Mode.Info.Seen.Num() + 7) / 8))
	{
		for (int32 Index = 0; Index < Mode.Info.Seen.Num(); ++Index) { Mode.Info.Seen[Index] = (Bits[Index / 8] >> (Index % 8)) & 1; }
	}

	Mode.bBossSeen = Row.Flag("BossSeen");
	Mode.WakeScale = Row.Real("WakeScale") > 0.f ? Row.Real("WakeScale") : 1.f;
	Mode.KillsTowardTonic = Row.Int32("KillsTowardTonic");
	Mode.Streak = Row.Int32("Streak");
	Mode.StreakLeft = Row.Real("StreakLeft");
	Mode.bTonicTaken = Row.Flag("TonicTaken");
	Mode.LastSkill = EGloamSpell::None;
	Value(Row.Word("LastSkill"), Mode.LastSkill);
	Mode.Hunger.StoodAt = Get(Row, "HungerAt");
	Mode.Hunger.StoodFor = Row.Real("HungerFor");
	Mode.Bounty = FGloamBountyState();
	if (Value(Row.Word("Goal"), Mode.Bounty.Kind))
	{
		Mode.Bounty.Have = Row.Int32("GoalHave");
		Mode.Bounty.Need = FMath::Max(1, Row.Int32("GoalNeed"));
		Mode.Bounty.SecondsLeft = Row.Real("GoalLeft");
		Mode.Bounty.bDone = Row.Flag("GoalDone");
		Mode.Bounty.bFailed = Row.Flag("GoalFailed");
	}
	if (Row.Flag("HatchOpen")) { Mode.OpenHatch(true); }

	// The very goods of that time, at the prices of that time.
	if (In.HasList("Offer") && Mode.Offers.Num() == static_cast<int32>(In.NumRows("Offer")))
	{
		for (int32 Index = 0; Index < Mode.Offers.Num(); ++Index)
		{
			const FRow One = In.Row("Offer", static_cast<uint32>(Index));
			FGloamTraderOffer& Offer = Mode.Offers[Index];
			Offer.Price = One.Int32("Price");
			Offer.bSold = One.Flag("Sold");
			FGloamItem Item;
			if (Offer.bSold) { continue; }
			if (GloamFloorSave::ReadItem(One, "Item", Item) && !IsTaken(&Mode, Keeper->Pending->Hero, Item.Id)) { Offer.Item = MoveTemp(Item); }
			else { Offer.bSold = true; }
		}
	}

	SetHero(Mode, In);
	Mode.ShrineKind = Row.Int32("Shrine") - 1;
	Mode.ShrineLeft = Row.Real("ShrineLeft");
	Mode.ShrineBoon = FGloamAffix();
	if (Value(Row.Word("ShrineStat"), Mode.ShrineBoon.Stat)) { Mode.ShrineBoon.Value = Row.Real("ShrineValue"); }
	if (Mode.ShrineKind != INDEX_NONE && Mode.ShrineBoon.Value > 0.f) { Hero->AddBoon(Mode.ShrineBoon); }
}

void FGloamFloorHand::SetLater(AGloamGameMode& Mode, const FReader& In)
{
	using namespace GloamFloorHandLocal;
#if __has_include("World/GloamFloorState.h")
	if (AGloamFloorState* State = AGloamFloorState::Find(&Mode))
	{
		const FRow Row = In.Row("State", 0);
		AGloamFloorState::FKept Kept;
		const uint8_t* Bytes = nullptr;
		size_t Count = 0;
		if (Row.Blob("Marks", Bytes, Count)) { Kept.Marks.Append(Bytes, static_cast<int32>(Count)); }
		Kept.Spreads = Row.Int32("Spreads");
		Kept.ValveRest = Row.Real("ValveRest");
		for (uint32 Index = 0; Index < In.NumRows("StateLamp"); ++Index) { Kept.Lamps.Add(In.Row("StateLamp", Index).Real("Left")); }
		State->Restore(Kept);
	}
	if (AGloamPastsBelow* Past = AGloamPastsBelow::Find(&Mode))
	{
		Past->RestoreRead(static_cast<uint32>(In.Row("Past", 0).Int("Read")));
		const TArray<TWeakObjectPtr<AGloamFoe>>& Foes = UGloamFloorKeeper::Get(&Mode)->Pending->Foes;
		for (int32 Index = 0; Index < Foes.Num(); ++Index)
		{
			if (AGloamFoe* Foe = Foes[Index].Get(); Foe && In.Row("Foes", static_cast<uint32>(Index)).Flag("Marked")) { Past->MarkAgain(*Foe); }
		}
	}
#endif
#if __has_include("Foes/GloamWild.h")
	const FRow Wild = In.Row("Wild", 0);
	UGloamWild::RestoreSigns(&Mode, static_cast<uint64>(Wild.Int("Signs")));
	if (AGloamPlants* Plants = Wild.Has("Plants") ? AGloamPlants::Find(&Mode) : nullptr) { Plants->Restore(static_cast<uint64>(Wild.Int("Plants"))); }
#endif
	if (AGloamRoomPieces* Pieces = AGloamRoomPieces::Find(&Mode))
	{
		// By number and name: one that has become another thing meanwhile is simply unused.
		TArray<FGloamPieceState> Used;
		for (uint32 Index = 0; Index < In.NumRows("Piece"); ++Index)
		{
			const FRow Row = In.Row("Piece", Index);
			FGloamPieceState& One = Used.AddDefaulted_GetRef();
			One.Number = Row.Int32("Number");
			One.Id = FName(*Text(Row.Word("Id")));
			One.Used = static_cast<uint8>(FMath::Clamp(Row.Int32("Used"), 0, 255));
			One.Bits = static_cast<uint8>(FMath::Clamp(Row.Int32("Bits"), 0, 255));
		}
		Pieces->Restore(Used);
	}
	GloamFloorParts::Read(Mode, In);
}

// ---------------------------------------------------------------- Four: those who listen, after the floor has been told

void FGloamFloorHand::SetErrands(AGloamGameMode& Mode, UGloamFloorKeeper& Keeper, const FReader& In)
{
	using namespace GloamFloorHandLocal;
	// An errand has put its own beast on the floor just now, although the one of that time stands there already.
	const TArray<TWeakObjectPtr<AGloamFoe>>& Mine = Keeper.Pending->Foes;
	for (int32 Index = Mode.Foes.Num() - 1; Index >= 0; --Index)
	{
		AGloamFoe* Foe = Mode.Foes[Index].Get();
		if (!Foe || Mine.Contains(Mode.Foes[Index])) { continue; }
		Mode.Foes.RemoveAt(Index);
		Foe->Destroy();
	}

	UGloamErrands* Errands = UGloamErrands::Get(&Mode);
	if (!Errands) { return; }
	const FRow Row = In.Row("Errands", 0);
	Errands->bEventSeen = Row.Flag("EventSeen");
	Errands->bWarned = Row.Flag("Warned");
	Errands->FightFor = Row.Real("FightFor");
	Errands->FreshFloor = Row.Int32("FreshFloor");
	Errands->Rung.Reset();
	for (uint32 Index = 0; Index < In.NumRows("Rung"); ++Index) { Errands->Rung.Add(Get(In.Row("Rung", Index), "At")); }

	// Everything has just been laid out new. Each thing that was still there finds its like, the nearest first; the rest had been taken.
	TArray<bool> Found;
	Found.SetNumZeroed(Errands->Placed.Num());
	for (uint32 Index = 0; Index < In.NumRows("ErrandThing"); ++Index)
	{
		const FRow Was = In.Row("ErrandThing", Index);
		if (Was.Flag("Spent")) { continue; }
		const FName Errand(*Text(Was.Word("Errand")));
		const FVector At = Get(Was, "Where");
		int32 Best = INDEX_NONE;
		for (int32 Each = 0; Each < Errands->Placed.Num(); ++Each)
		{
			const UGloamErrands::FPlaced& One = Errands->Placed[Each];
			if (Found[Each] || static_cast<int32>(One.What) != Was.Int32("What") || One.Errand != Errand) { continue; }
			if (Best == INDEX_NONE || FVector::DistSquared2D(One.At, At) < FVector::DistSquared2D(Errands->Placed[Best].At, At)) { Best = Each; }
		}
		if (Best == INDEX_NONE) { continue; }
		Found[Best] = true;
		Errands->Placed[Best].Stood = Was.Real("Stood");
	}
	for (int32 Each = 0; Each < Errands->Placed.Num(); ++Each)
	{
		UGloamErrands::FPlaced& One = Errands->Placed[Each];
		if (Found[Each]) { continue; }
		One.bSpent = true;
		AGloamUsable* Thing = One.Thing.Get();
		if (!Thing) { continue; }
		const bool bStays = One.What == UGloamErrands::EWhat::Lamp || One.What == UGloamErrands::EWhat::Lock || One.What == UGloamErrands::EWhat::Bell || One.What == UGloamErrands::EWhat::Depth;
		if (!bStays) { Thing->Destroy(); continue; }
		Thing->SetReady(false);
		if (One.What == UGloamErrands::EWhat::Lock) { Thing->OpenLid(); }
		Thing->SetLight(Amber, One.What == UGloamErrands::EWhat::Lamp ? 0.f : 6.f);
	}

	Errands->Hunted.Reset();
	Errands->Shot.Reset();
	for (int32 Index = 0; Index < Mine.Num(); ++Index)
	{
		AGloamFoe* Foe = Mine[Index].Get();
		const FRow Who = In.Row("Foes", static_cast<uint32>(Index));
		if (!Foe) { continue; }
		if (Who.Flag("Shot")) { Errands->Shot.Add(Foe); }
		const char* Errand = Who.Word("Errand");
		if (!*Errand) { continue; }
		Foe->OnFallen.AddUObject(Errands, &UGloamErrands::HuntedFell);
		Errands->Hunted.Add({ Foe, FName(*Text(Errand)) });
		if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->Trail(EGloamMote::Glint, Foe->GetRootComponent(), 7.f, 1.2f, Amber); }
	}
}

void FGloamFloorHand::SetCompanion(AGloamGameMode& Mode, const FReader& In)
{
	using namespace GloamFloorHandLocal;
	UGloamCompanionKeeper* Friends = UGloamCompanionKeeper::Get(&Mode);
	const FRow Row = In.Row("Friends", 0);
	if (!Friends) { return; }
	// It would arrive in the next frame and like the omens of this floor once more. It does so now, and is put right at once.
	Friends->Waiting.Reset();
	if (Friends->bArrives)
	{
		Friends->bArrives = false;
		Friends->Arrive();
	}
	Friends->Waiting.Reset();
	Friends->Spent = Row.Real("Spent");
	const uint8_t* Judged = nullptr;
	size_t Count = 0;
	if (Row.Blob("Judged", Judged, Count)) { FMemory::Memcpy(Friends->Judged, Judged, FMath::Min(Count, sizeof(Friends->Judged))); }
	Friends->Tonics = Row.Int32("Tonics");
	Friends->Dodges = Row.Int32("Dodges");
	Friends->Smashed = Row.Int32("Smashed");
	Friends->Felled = Row.Int32("Felled");
	Friends->Priests = Row.Int32("Priests");
	Friends->bHarmed = Row.Flag("Harmed");
	Friends->StoodFor = Row.Real("StoodFor");

	// The stranger has been met already, or has gone.
	if (Friends->Waits.IsValid() && !Row.Flag("Waits"))
	{
		if (AGloamUsable* Talk = Friends->WaitsTalk.Get()) { Talk->Destroy(); }
		if (AGloamCompanion* Stranger = Friends->Waits.Get()) { Stranger->Destroy(); }
		Friends->Waits.Reset();
		Friends->WaitsTalk.Reset();
	}
	EGloamCompanion Who = EGloamCompanion::None;
	if (!Value(Row.Word("With"), Who) || Who == EGloamCompanion::None) { return; }
	AGloamCompanion* With = AGloamCompanion::With(&Mode);
	if (!With && Row.Flag("Guest"))
	{
		With = Friends->BringAlong(Who);
		if (With) { With->Post = AGloamCompanion::EPost::Guest; }
	}
	if (!With || With->Who != Who) { return; }
	With->Health = FMath::Clamp(Row.Real("Share"), 0.1f, 1.f) * With->MaxHealth;      // whoever was down stands, but weakly
	With->SkillClock[0] = FMath::Max(0.f, Row.Real("SkillA"));
	With->SkillClock[1] = FMath::Max(0.f, Row.Real("SkillB"));
	With->SkillClock[2] = FMath::Max(0.f, Row.Real("SkillC"));
}

void FGloamFloorHand::Opened(AGloamGameMode& Mode)
{
	if (FGloamExtrasHand::IsInside(&Mode)) { return; }      // the floor above is still held
	using namespace GloamFloorHandLocal;
	UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Keeper || !Hero) { return; }
	UGloamUi* Ui = UGloamUi::Get(&Mode);
	const AGloamWizard* Wizard = AGloamWizard::Find(&Mode);
	const FVector Here = Wizard ? Wizard->GetActorLocation() * FVector(1.0, 1.0, 0.0) : Mode.Info.CellToWorld(Mode.Info.Start);
	Keeper->Notes.Door = Here;
	if (!Keeper->Pending)
	{
		Keeper->Held.clear();
		for (const FGloamItem& Item : Keeper->Owed) { Mode.DropItem(Item, Here); }
		Keeper->Owed.Reset();
		if (Keeper->bOwesWords && Ui) { Ui->Toast(LOCTEXT("Moved", "The floor has moved while you were away. What lay there has been kept for you."), Amber); }
		Keeper->bOwesWords = false;
		Keeper->bDue = true;
		return;
	}

	const FReader& In = Keeper->Pending->Floor;
	SetErrands(Mode, *Keeper, In);
	SetCompanion(Mode, In);
	if (UGloamPartsBelow* Parts = UGloamPartsBelow::Get(&Mode))
	{
		Parts->Share.Left = FMath::Max(0, In.Row("Parts", 0).Int32("Left"));
		SetDice(In, "Parts", Parts->Rng);
	}
	if (UGloamBookWatch* Book = UGloamBookWatch::Get(&Mode))
	{
		Book->bWoke = In.Row("Book", 0).Flag("Woke");
		Book->FloorFoes = In.Row("Book", 0).Int32("FloorFoes");
		Book->BrokenPacks.Reset();
		for (uint32 Index = 0; Index < In.NumRows("BookPack"); ++Index)
		{
			if (const int32* Fresh = Keeper->Pending->Packs.Find(In.Row("BookPack", Index).Int32("Id"))) { Book->BrokenPacks.Add(*Fresh); }
		}
	}

	// Arriving has counted, given and marked things. All of that had been done the first time, so the hero is again what he was.
	Hero->Change([Keeper](FGloamHeroSave& Data) { Data = Keeper->Pending->Hero; return true; });

	// Those who were after him still are. They need their time to get up, and he has his three seconds.
	if (TrialNow() != 2)
	{
		for (int32 Index = 0; Index < Keeper->Pending->Foes.Num(); ++Index)
		{
			AGloamFoe* Foe = Keeper->Pending->Foes[Index].Get();
			if (Foe && In.Row("Foes", static_cast<uint32>(Index)).Flag("Awake"))
			{
#if __has_include("Foes/GloamWild.h")
				UGloamWild::AfterHero(*Foe);
#endif
				Foe->Rouse(true);
			}
		}
	}

	// The dice last of all: everything above may have thrown them.
	SetFinds(Mode, In);
	SetDice(In, "Loot", Mode.LootRng);
	SetDice(In, "Event", Mode.EventRng);
	if (Mode.SetPieces) { SetDice(In, "Works", Mode.SetPieces->Dice); }
	if (AGloamRegionRooms* Region = AGloamRegionRooms::Find(&Mode)) { SetDice(In, "Region", Region->Dice); }

	const int32 Lost = Keeper->Pending->Foes.Num() - Mode.Foes.Num();
	UE_LOG(LogGloam, Log, TEXT("Floor %d is open again: %d foes, %d things on the ground, %d%% seen%s"), Mode.Info.Floor, Mode.Foes.Num(),
		static_cast<int32>(In.NumRows("Loot")), static_cast<int32>(In.Head().Seen), Lost > 0 ? *FString::Printf(TEXT(", %d foes could not come back"), Lost) : TEXT(""));
	Keeper->Pending.Reset();
	Keeper->Held.clear();
	Keeper->bGuards = true;
	Keeper->bDue = true;                                 // soon a fresh one: only then does this floor count as having opened well
	Keeper->DueSince = Keeper->LastWrite = FPlatformTime::Seconds();
	if (Ui) { Ui->Toast(LOCTEXT("Back", "Where you left it"), Amber); }
}

// ---------------------------------------------------------------- When a floor cannot come back

void FGloamFloorHand::HandOver(UGloamFloorKeeper& Keeper, UGloamHero& Hero, const FReader& In)
{
	using namespace GloamFloorHandLocal;
	if (!GloamFloorSave::IsOf(In.Head(), Hero.Data().Id) || Hero.Data().FloorVisits != In.Head().Visit) { return; }     // only once, and only his own
	TSet<FGuid> Given;
	int32 Filings = 0;
	for (uint32 Index = 0; Index < In.NumRows("Loot"); ++Index)
	{
		const FRow Row = In.Row("Loot", Index);
		EGloamPickup What = EGloamPickup::Count;
		if (!Value(Row.Word("What"), What)) { continue; }
		if (What == EGloamPickup::Filings) { Filings += FMath::Max(0, Row.Int32("Amount")); }
		if (What == EGloamPickup::Lens)
		{
			FGloamLens Lens;
			if (GloamFloorSave::ReadLens(Row, "Lens", Lens) && !Hero.AddLens(Lens)) { UE_LOG(LogGloam, Log, TEXT("The lens tray is full, one lens of the lost floor is gone")); }
		}
		if (What == EGloamPickup::Part)
		{
			EGloamPart Part = EGloamPart::None;
			const int32 Count = FMath::Clamp(Row.Int32("Amount"), 1, 99);
			if (Value(Row.Word("Part"), Part) && Part != EGloamPart::None) { Hero.Change([Part, Count](FGloamHeroSave& Data) { GloamParts::Add(Data, Part, Count); return true; }); }
		}
		if (What != EGloamPickup::Item) { continue; }
		FGloamItem Item;
		if (!GloamFloorSave::ReadItem(Row, "Item", Item) || Given.Contains(Item.Id) || IsTaken(&Keeper, Hero.Data(), Item.Id)) { continue; }
		Given.Add(Item.Id);
		if (!Hero.AddItem(Item)) { Keeper.Owed.Add(Item); }
	}
	if (Filings > 0) { Hero.AddFilings(Filings); }
}

#undef LOCTEXT_NAMESPACE
