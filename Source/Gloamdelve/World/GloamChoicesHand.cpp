#include "World/GloamChoicesHand.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Engine/World.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamStories.h"
#include "World/GloamCrossings.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamGroundTaken.h"
#include "World/GloamGuest.h"
#include "World/GloamPickup.h"
#include "World/GloamUsable.h"
#include "Ui/GloamWords.h"

namespace GloamChoicesHandLocal
{
	using GloamStoryCore::EDo;

	constexpr int32 MostInAFight = 8;            // Tools/check_stories.py knows the same number
	constexpr double Least = 430.0;             // nobody appears nearer to the hero: time enough to see who it is
	constexpr double MostFar = 760.0;
	constexpr float DarkShare = 0.3f;

	const EGloamFoeKind People[] = { EGloamFoeKind::DrownedDiver, EGloamFoeKind::TideCantor, EGloamFoeKind::ShieldBailiff, EGloamFoeKind::WickPriest, EGloamFoeKind::BombRunner,
		EGloamFoeKind::WaxDancer, EGloamFoeKind::PearlDigger };

	bool LivesHere(EGloamFoeKind Kind, const FGloamFloorInfo& Info)
	{
		const FGloamFoeInfo& Row = GloamRules::Foe(Kind);
		return Row.MinFloor <= Info.Floor && (Row.BiomeMask & FGloamBiomeMask::Bit(Info.Biome)) != 0;
	}

	EGloamRarity RarityOf(const std::string& Word)
	{
		return Word == "Etched" ? EGloamRarity::Etched : Word == "Gilded" ? EGloamRarity::Gilded : Word == "Moonlit" ? EGloamRarity::Moonlit : EGloamRarity::Plain;
	}

	const TCHAR* PowerName(const std::string& Word) { return Word == "Office" ? TEXT("The Brass Office") : Word == "Choir" ? TEXT("The Low Choir") : TEXT("The Free Hands"); }
}

// ---------------------------------------------------------------- Places

bool FGloamChoicesHand::Free(AGloamGameMode& Mode, const FVector& Wanted, float Margin, FVector& OutAt) { return Mode.Flow.FindFreeNear(FVector(Wanted.X, Wanted.Y, 0.0), Margin, OutAt); }

bool FGloamChoicesHand::FindPlace(AGloamGameMode& Mode, FRandomStream& Rng, float Margin, TArray<FVector>& Taken, FVector& OutAt)
{
	const FGloamLayout& Plan = Mode.Layout;
	const FGloamFloorInfo& Info = Mode.Info;
	const int32 Rooms = Plan.Rooms.Num();
	if (Rooms == 0) { return false; }
	TSet<FIntPoint> Other;
	GloamGroundTaken::Add(Plan, Info, Other);
	// First where there is room for all of it and far from everything else; then wherever a person can stand.
	struct FPass { double Apart; float Room; };
	for (const FPass Pass : { FPass{ 1600.0, Margin }, FPass{ 900.0, Margin }, FPass{ 500.0, FMath::Min(Margin, 110.f) } })
	{
		const int32 From = Rng.RandHelper(Rooms);
		for (int32 Turn = 0; Turn < Rooms; ++Turn)
		{
			const int32 Index = (From + Turn) % Rooms;
			const FGloamRoom& Room = Plan.Rooms[Index];
			if (Index == Plan.StartRoom || Room.Cells.Num() == 0 || (Pass.Apart > 1000.0 && (Index == Plan.ExitRoom || Room.bHub))) { continue; }
			for (int32 Try = 0; Try < 10; ++Try)
			{
				const FIntPoint Cell = Room.Cells[Rng.RandHelper(Room.Cells.Num())];
				if (Plan.At(Cell) != EGloamCell::Room || Cell == Plan.EventCell || Cell == Plan.ShrineCell || Cell == Plan.Exit || Plan.LampCells.Contains(Cell) || Plan.ChestCells.Contains(Cell)
					|| Plan.HazardCells.Contains(Cell) || Other.Contains(Cell) || Mode.Flow.StepsAt(Cell) == MAX_int32) { continue; }
				const FVector Spot = Info.CellToWorld(Cell);
				if (!Mode.Flow.IsFree(Spot, Pass.Room) || Taken.ContainsByPredicate([&Spot, &Pass](const FVector& One) { return FVector::DistSquared2D(One, Spot) < FMath::Square(Pass.Apart); })) { continue; }
				Taken.Add(Spot);
				OutAt = Spot;
				return true;
			}
		}
	}
	return false;
}

bool FGloamChoicesHand::NearStart(AGloamGameMode& Mode, float Margin, FVector& OutAt)
{
	const FVector Start = Mode.Info.CellToWorld(Mode.Info.Start);
	for (int32 Index = 0; Index < 16; ++Index)
	{
		const FVector There = Mode.Flow.Inset(Start + FRotator(0.0, GloamConst::CameraYaw + 45.0 * Index, 0.0).Vector() * (Index < 8 ? 240.0 : 340.0));
		if (FVector::DistSquared2D(There, Start) > FMath::Square(170.0) && Mode.Flow.IsFree(There, Margin) && Mode.Flow.IsLineClear(Start, There)) { OutAt = There; return true; }
	}
	return false;
}

AGloamUsable* FGloamChoicesHand::Listener(AGloamGameMode& Mode, const FVector& At)
{
	AGloamUsable* Thing = Mode.PlaceUsable(EGloamUsable::Folk, At);
	if (Thing) { Thing->SetReach(240.f); }
	return Thing;
}

AGloamErrandThing* FGloamChoicesHand::Lay(AGloamGameMode& Mode, FName Mesh, float Largest, const FVector& At, float Turn)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamErrandThing* Thing = Mode.GetWorld()->SpawnActor<AGloamErrandThing>(AGloamErrandThing::StaticClass(), FVector(At.X, At.Y, 0.0), FRotator(0.f, GloamConst::CameraYaw + 180.f + Turn, 0.f), Params);
	if (!Thing) { return nullptr; }
	Thing->Configure(EGloamUsable::Loot);
	Thing->Show(Mesh, Largest > 0.f ? Largest : 120.f);
	Thing->SetReady(false);                         // scenery, until somebody says otherwise
	Mode.Usables.Add(Thing);                        // goes with the floor
	return Thing;
}

EGloamAct FGloamChoicesHand::ActOf(const std::string& Word)
{
	const int64 Value = Word.empty() ? -1 : StaticEnum<EGloamAct>()->GetValueByNameString(GloamStories::Text(Word));
	return Value > 0 && Value < static_cast<int64>(EGloamAct::Count) ? static_cast<EGloamAct>(Value) : EGloamAct::Fidget;
}

AGloamGuest* FGloamChoicesHand::Stand(AGloamGameMode& Mode, FName Body, const std::string& Act, const FVector& At, bool bBlocks)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamGuest* Guest = Mode.GetWorld()->SpawnActor<AGloamGuest>(AGloamGuest::StaticClass(), FVector(At.X, At.Y, AGloamGuest::HalfTall), FRotator(0.f, GloamConst::CameraYaw + 180.f, 0.f), Params);
	if (!Guest) { return nullptr; }
	Guest->Wear(Body, ActOf(Act));
	if (bBlocks) { Mode.Flow.AddDisc(At, AGloamGuest::Trunk0 + 6.f); }
	return Guest;
}

void FGloamChoicesHand::Unblock(AGloamGameMode& Mode, const FVector& At) { Mode.Flow.RemoveDisc(FVector(At.X, At.Y, 0.0)); }

bool FGloamChoicesHand::WasSeen(const AGloamGameMode& Mode, const FVector& At)
{
	const FIntPoint Cell = Mode.Info.WorldToCell(At);
	return Mode.Info.InGrid(Cell) && Mode.Info.Seen.IsValidIndex(Mode.Info.ToIndex(Cell)) && Mode.Info.Seen[Mode.Info.ToIndex(Cell)];
}

// ---------------------------------------------------------------- Marks

void FGloamChoicesHand::Secrets(const AGloamGameMode& Mode, TArray<FVector>& Out)
{
	if (!Mode.Builder) { return; }
	for (int32 Index = 0; Index < Mode.Builder->NumNooks(); ++Index) { if (!Mode.Builder->IsNookOpen(Index) && !Mode.Builder->IsVault(Index)) { Out.Add(Mode.Builder->NookWall(Index)); } }
}

void FGloamChoicesHand::Chests(const AGloamGameMode& Mode, TArray<FVector>& Out)
{
	for (const TWeakObjectPtr<AGloamUsable>& One : Mode.Usables)
	{
		const AGloamUsable* Thing = One.Get();
		if (Thing && Thing->GetKind() == EGloamUsable::SeaChest && Thing->CanUse()) { Out.Add(Thing->GetActorLocation()); }
	}
}

FVector FGloamChoicesHand::Hatch(const AGloamGameMode& Mode) { return Mode.Info.CellToWorld(Mode.Info.Exit); }

int32 FGloamChoicesHand::AwakeNear(const AGloamGameMode& Mode, float Reach)
{
	const AGloamWizard* Hero = AGloamWizard::Find(&Mode);
	return Hero ? Mode.CountAwakeNear(Hero->GetActorLocation(), Reach) : 0;
}

// ---------------------------------------------------------------- Foes

void FGloamChoicesHand::Name(AGloamFoe& Foe, const FText& Called) { Foe.FoeName = Called; }

void FGloamChoicesHand::SetHealth(AGloamFoe& Foe, float Health)
{
	AGloamCreature& Body = Foe;                     // the friend is the creature
	Body.Health = FMath::Clamp(Health, FMath::Min(1.f, Body.MaxHealth), Body.MaxHealth);
}

void FGloamChoicesHand::Spare(AGloamFoe& Foe, float LeastShare)
{
	AGloamCreature& Body = Foe;
	Body.ScorchLeft = 0.f;
	Body.ClearReactions();
	SetHealth(Foe, FMath::Max(Body.Health, Body.MaxHealth * LeastShare));
}

void FGloamChoicesHand::Quiet(AGloamGameMode& Mode, AGloamFoe& Foe) { Mode.ReturnAttackToken(&Foe); }

void FGloamChoicesHand::DropFrom(AGloamGameMode& Mode, const FVector& At, int32 Count, EGloamRarity AtLeast) { Mode.DropLoot(At, Count, 0.f, AtLeast); }

void FGloamChoicesHand::Stock(AGloamGameMode& Mode, int32 PricePercent)
{
	// A floor with a trader of its own has one stock: whoever offers it now only changes the price of what is there.
	if (Mode.Offers.Num() == 0) { Mode.RollOffers(4); }
	for (FGloamTraderOffer& One : Mode.Offers) { One.Price = FMath::Max(1, FMath::RoundToInt32(One.Price * PricePercent / 100.f)); }
}

int32 FGloamChoicesHand::Fight(AGloamGameMode& Mode, const std::string& Who, int32 Count, const FVector& At, bool bAwake, FRandomStream& Rng)
{
	using namespace GloamChoicesHandLocal;
	EGloamFoeKind Named = EGloamFoeKind::Count;
	const bool bNamed = GloamStories::KindOf(Who, Named);
	TArray<EGloamFoeKind> Folk;
	if (Who == "people") { for (const EGloamFoeKind One : People) { if (LivesHere(One, Mode.Info)) { Folk.Add(One); } } }

	const AGloamWizard* Hero = AGloamWizard::Find(&Mode);
	const FVector HeroAt = Hero ? Hero->GetActorLocation() : At;
	int32 Came = 0;
	for (int32 Index = 0; Index < FMath::Min(Count, MostInAFight); ++Index)
	{
		FGloamFoeSpawn Spawn;
		if (bNamed) { Spawn.Kind = Named; }
		else if (Folk.Num() > 0) { Spawn.Kind = Folk[Rng.RandHelper(Folk.Num())]; }
		else if (!Mode.PickKind(Rng, Mode.Info.Floor, 2.4f, Index == 1, Who == "animals" ? AGloamGameMode::EKin::Animal : AGloamGameMode::EKin::Any, Spawn.Kind)) { continue; }

		FVector Spot = At;
		bool bFound = false;
		for (int32 Try = 0; Try < 24 && !bFound; ++Try)
		{
			const FVector There = At + FRotator(0.0, Rng.FRandRange(0.f, 360.f), 0.0).Vector() * Rng.FRandRange(static_cast<float>(Least), static_cast<float>(MostFar));
			bFound = Mode.Flow.IsFree(There, 60.f) && Mode.Flow.StepsAt(Mode.Info.WorldToCell(There)) != MAX_int32 && FVector::DistSquared2D(There, HeroAt) > FMath::Square(Least)
				&& (Try > 14 || Mode.Flow.IsLineClear(At, There));
			if (bFound) { Spot = There; }
		}
		// A small room, and he stands in the middle of it: then they come in from next door. Whoever chose a fight gets one.
		for (int32 Try = 0; Try < 36 && !bFound; ++Try)
		{
			const FVector There = At + FRotator(0.0, Rng.FRandRange(0.f, 360.f), 0.0).Vector() * Rng.FRandRange(static_cast<float>(Least), static_cast<float>(MostFar) + 25.f * Try);
			bFound = Mode.Flow.IsFree(There, 45.f) && Mode.Flow.StepsAt(Mode.Info.WorldToCell(There)) != MAX_int32 && FVector::DistSquared2D(There, HeroAt) > FMath::Square(Least);
			if (bFound) { Spot = There; }
		}
		// No room around: only if the middle itself is far enough away. Better one foe less than one on top of the hero.
		if (!bFound && FVector::DistSquared2D(At, HeroAt) < FMath::Square(Least)) { continue; }
		Spawn.Floor = Mode.Info.Floor;
		Spawn.Location = Spot;
		Spawn.bAwake = bAwake;
		if (AGloamFoe* Foe = Mode.SpawnFoe(Spawn))
		{
			++Came;
			if (UGloamFx* Fx = bAwake ? UGloamFx::Get(&Mode) : nullptr) { Fx->Motes(EGloamMote::Smoke, Foe->GetActorLocation(), FVector::UpVector, 18, 110.f, 0.8f); }
		}
	}
	UE_LOG(LogGloam, Log, TEXT("CHOICES a fight out of a talk: %d of %d %s have come"), Came, FMath::Min(Count, MostInAFight), UTF8_TO_TCHAR(Who.c_str()));
	return Came;
}

AGloamFoe* FGloamChoicesHand::Elite(AGloamGameMode& Mode, const FString& Called, const FVector& At, FRandomStream& Rng, float Health, EGloamFoeKind Kind)
{
	FGloamFoeSpawn Spawn;
	Spawn.Kind = Kind;
	if (Kind == EGloamFoeKind::Count && !Mode.PickKind(Rng, Mode.Info.Floor, 100.f, false, AGloamGameMode::EKin::Any, Spawn.Kind)) { return nullptr; }
	Spawn.Floor = Mode.Info.Floor;
	Spawn.Traits = Mode.RollTraits(Rng, FMath::Max(1, GloamRules::EliteTraitCount(Mode.Info.Floor)), false);
	Spawn.HealthScale = Health;
	Spawn.bAwake = true;
	Spawn.Location = At;
	const AGloamWizard* Hero = AGloamWizard::Find(&Mode);
	if (Hero && FVector::DistSquared2D(Hero->GetActorLocation(), At) < FMath::Square(GloamChoicesHandLocal::Least))
	{
		// Out of the side that has the most room.
		double Best = 0.0;
		const FVector Here(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
		for (int32 Index = 0; Index < 12; ++Index)
		{
			const FVector There = Mode.Flow.Clamp(Here, Here + FRotator(0.0, 30.0 * Index, 0.0).Vector() * 620.0);
			if (const double Far = FVector::Dist2D(Here, There); Far > Best) { Best = Far; Spawn.Location = There; }
		}
	}
	AGloamFoe* Foe = Mode.SpawnFoe(Spawn);
	if (!Foe) { return nullptr; }
	if (!Called.IsEmpty()) { Name(*Foe, FText::FromString(Called)); }
	if (Called == TEXT("Madam Tally") && Foe->Figure && Foe->Figure->Dress(TEXT("SK_MadamTally"), EGloamStance::Shield))
	{
		Foe->Figure->Hold(false, TEXT("SM_TallyLedger"));
		Foe->Figure->Hold(true, TEXT("SM_TallyStamp"));
	}
	if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->Ring(Foe->GetActorLocation(), 260.f, 0.6f, EGloamElement::Ember); Fx->Trail(EGloamMote::Glint, Foe->GetRootComponent(), 6.f, 1.1f, FLinearColor(1.f, 0.58f, 0.22f)); }
	return Foe;
}

// ---------------------------------------------------------------- Doing

void FGloamChoicesHand::PayBody(AGloamGameMode& Mode, int32 Tonics, int32 HealthPercent)
{
	AGloamWizard* Hero = AGloamWizard::Find(&Mode);
	if (!Hero || !Hero->IsUp()) { return; }
	if (Tonics > 0) { Hero->AddTonic(-Tonics); }
	// His own choice, so no armour, ward or trait has a word in it, and it cannot fell him.
	AGloamCreature& Body = *Hero;
	if (HealthPercent > 0) { Body.Health = FMath::Max(FMath::Min(Body.Health, 1.f), Body.Health - Body.MaxHealth * HealthPercent / 100.f); }
}

FString FGloamChoicesHand::Do(AGloamGameMode& Mode, UGloamCrossings& Mine, const GloamStoryCore::FDo& What, const FVector& At, FRandomStream& Rng)
{
	using namespace GloamChoicesHandLocal;
	UGloamHero* Who = UGloamGameInstance::HeroOf(&Mode);
	AGloamWizard* Hero = AGloamWizard::Find(&Mode);
	if (!Who || !Hero) { return FString(); }
	UGloamFx* Fx = UGloamFx::Get(&Mode);
	const int32 Floor = Mode.Info.Floor;
	const int32 Amount = What.Amount;
	switch (What.Verb)
	{
	// ---- Trouble
	case EDo::Fight:  Fight(Mode, What.Name, Amount, At, true, Rng); return FString();
	case EDo::Ambush: Mine.AmbushLater(What); return FString();                                     // in another room of this floor
	case EDo::Elite:  Elite(Mode, GloamStories::Text(What.Name), At, Rng); return FString();
	case EDo::Wake:
	{
		int32 Up = 0;
		for (const TWeakObjectPtr<AGloamFoe>& One : TArray<TWeakObjectPtr<AGloamFoe>>(Mode.Foes))
		{
			AGloamFoe* Foe = One.Get();
			if (Foe && Foe->IsUp() && !Foe->IsAwake() && !Foe->IsBoss() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(static_cast<double>(Amount))) { Foe->Wake(); ++Up; }
		}
		return Up > 0 ? FString(TEXT("They have heard you")) : FString();
	}
	case EDo::Dark:   Mode.DimLights(DarkShare, static_cast<float>(Amount)); return TEXT("The lamps go down");
	case EDo::Loud:
	case EDo::Hush:
		Mode.WakeScale = FMath::Clamp(Mode.WakeScale * Amount / 100.f, 0.4f, 2.f);                  // back to 1 with the next floor
		return What.Verb == EDo::Loud ? TEXT("Foes notice you sooner on this floor") : TEXT("Foes notice you later on this floor");

	// ---- Goods
	case EDo::Loot:   Mode.DropLoot(At, Amount, 0.f, RarityOf(What.Name)); return FString();
	case EDo::Chest:  Mode.PlaceChest(At, Amount, RarityOf(What.Name)); return FString();
	case EDo::Lens:   for (int32 Index = 0; Index < Amount; ++Index) { Mode.DropLens(At, 0.2f); } return FString();
	case EDo::Parts:
	{
		const EGloamPart Part = GloamParts::OfRegion(Mode.Info.Biome);
		if (Part == EGloamPart::None || Amount <= 0) { return FString(); }
		Who->Change([Part, Amount](FGloamHeroSave& Data) { GloamParts::Add(Data, Part, Amount); return true; });
		if (Fx) { Fx->Cue(EGloamCue::Pickup, At); }
		return FString::Printf(TEXT("%d %s"), Amount, *GloamParts::Name(Part).ToString());
	}
	case EDo::Tonic:
		Hero->AddTonic(Amount);
		if (Fx) { Fx->CueUi(EGloamCue::Pickup); }
		return Amount == 1 ? FString(TEXT("One tonic")) : FString::Printf(TEXT("%d tonics"), Amount);
	case EDo::Filings:
	{
		const int32 Sum = GloamStoryCore::Worth(Amount, Floor);
		Who->AddFilings(Sum);
		if (Fx) { Fx->CueUi(EGloamCue::Filings); }
		return FString::Printf(TEXT("%s"), *GloamWords::Filings(Sum));
	}
	case EDo::Fine:
	{
		const int32 Sum = FMath::Min(Who->Data().Filings, GloamStoryCore::Worth(Amount, Floor));
		if (Sum <= 0 || !Who->SpendFilings(Sum)) { return FString(); }
		return FString::Printf(TEXT("%s are gone"), *GloamWords::Filings(Sum));
	}
	case EDo::Gamble:
	{
		if (Rng.FRand() >= 0.5f) { return TEXT("Not this time"); }
		const int32 Sum = GloamStoryCore::Worth(Amount, Floor);
		Who->AddFilings(Sum);
		if (Fx) { Fx->CueUi(EGloamCue::Filings); }
		return FString::Printf(TEXT("You have won: %s"), *GloamWords::Filings(Sum));
	}
	case EDo::Xp:     Who->AddXp(GloamRules::XpToNext(Who->Data().Level) * Amount / 100.f); return TEXT("Experience");
	case EDo::Shop:   Mine.OpenShop(FMath::Clamp(Amount, 10, 200)); return FString();

	// ---- The hero
	case EDo::Heal:
		if (Amount >= 0) { Hero->Heal(Hero->GetMaxHealth() * Amount / 100.f); return TEXT("You feel better"); }
		PayBody(Mode, 0, -Amount);
		return TEXT("That hurt");
	case EDo::Boon:
	{
		// Until the next floor. Each is about what a good piece of gear gives. Shares, as everywhere on the sheet: 0.12 is 12%.
		FGloamAffix Line;
		if (What.Name == "Swift") { Line.Stat = EGloamStat::MoveSpeed; Line.Value = 0.12f; }
		else if (What.Name == "Sharp") { Line.Stat = EGloamStat::SpellPower; Line.Value = 0.15f; }
		else if (What.Name == "Hale") { Line.Stat = EGloamStat::Health; Line.Value = FMath::RoundToFloat(Who->Sheet().MaxHealth * 0.15f); }
		else { Line.Stat = EGloamStat::Luck; Line.Value = 0.25f; }
		Who->AddBoon(Line);
		return FString::Printf(TEXT("%s until the next floor"), Line.Stat == EGloamStat::MoveSpeed ? TEXT("Faster") : Line.Stat == EGloamStat::SpellPower ? TEXT("Stronger")
			: Line.Stat == EGloamStat::Health ? TEXT("Tougher") : TEXT("Luckier"));
	}

	// ---- The floor
	case EDo::Show:   Mine.ShowOnMap(What.Name); return What.Name == "foes" ? TEXT("Your map shows who waits here") : TEXT("There is something new on your map");
	case EDo::Open:
	{
		if (!Mode.Builder) { return FString(); }
		TArray<FVector> Found;
		int32 Best = INDEX_NONE;
		double BestFar = 0.0;
		for (int32 Index = 0; Index < Mode.Builder->NumNooks(); ++Index)
		{
			if (Mode.Builder->IsNookOpen(Index) || Mode.Builder->IsVault(Index)) { continue; }
			const double Far = FVector::DistSquared2D(Mode.Builder->NookWall(Index), At);
			if (Best == INDEX_NONE || Far < BestFar) { Best = Index; BestFar = Far; }
		}
		if (Best == INDEX_NONE)
		{
			// All of them are open: the promise is kept with a chest.
			Mode.PlaceChest(At, 2, EGloamRarity::Etched);
			return FString();
		}
		const FVector Wall = Mode.Builder->NookWall(Best);
		Mode.OpenNook(Best);
		Mine.MarkForGood(Wall);
		return TEXT("Somewhere a wall gives way. It is on your map");
	}

	// ---- Friends
	case EDo::Helper: Mine.HelperComes(GloamStories::Name(What.Name), At); return FString();
	case EDo::Carry:  Mine.CarryLater(Amount); return FString();
	case EDo::Power:
	{
		const std::string Power = What.Name;
		const bool bMoved = Who->Change([&Power, Amount](FGloamHeroSave& Data) { return GloamStories::MovePower(Data, Power, Amount); });
		return bMoved ? FString::Printf(TEXT("%s will %s"), PowerName(Power), Amount > 0 ? TEXT("remember you kindly") : TEXT("not forget this")) : FString();
	}
	case EDo::Person:
	{
		const std::string Person = What.Name;
		const bool bMet = Who->Change([&Person](FGloamHeroSave& Data) { return GloamStories::MeetPerson(Data, Person); });
		return bMet ? FString::Printf(TEXT("%s will look for a bed at the harbor"), *GloamStories::Text(Person)) : FString();
	}
	case EDo::Trust:  Who->Change([Amount](FGloamHeroSave& Data) { return GloamStories::MoveTrust(Data, Amount); }); return FString();
	default:          return FString();
	}
}
