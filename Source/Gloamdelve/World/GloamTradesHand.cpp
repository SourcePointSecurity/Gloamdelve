#include "GloamTradesHand.h"

#include "Gloamdelve.h"
#include "GloamFloorBuilder.h"
#include "GloamFloorExtras.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPickup.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamBirthright.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamTrades.h"
#include "Rules/GloamKitchen.h"
#include "World/GloamDailyDive.h"
#include "World/GloamGroundTaken.h"
#include "EngineUtils.h"

#if __has_include("Rules/GloamLife.h")
#include "Rules/GloamLife.h"
#define GLOAM_HAS_LIFE 1
#else
#define GLOAM_HAS_LIFE 0
#endif

#if __has_include("GloamMeetings.h")
#include "GloamMeetings.h"
#define GLOAM_HAS_MEETINGS 1
#else
#define GLOAM_HAS_MEETINGS 0
#endif

#define LOCTEXT_NAMESPACE "GloamTradesHand"

namespace GloamTradesHandLocal
{
	const FLinearColor Brass(0.95f, 0.72f, 0.32f);

	bool HasGift(const FGloamHeroSave& Data, const FName Name)
	{
		static const TMap<FName, EGloamLifeGift> Names =
		{
			{ TEXT("SecondTry"), EGloamLifeGift::SecondTry }, { TEXT("StopTraps"), EGloamLifeGift::StopTraps },
			{ TEXT("ForceLids"), EGloamLifeGift::ForceLids }, { TEXT("CampAct"), EGloamLifeGift::CampAct },
			{ TEXT("FiveDishes"), EGloamLifeGift::FiveDishes }
		};
		const EGloamLifeGift* Which = Names.Find(Name);
		return Which && GloamLife::Has(Data, *Which);
	}

	bool GiveBirthright(FGloamHeroSave& Data)
	{
		if (!GloamTrades::Born(Data.Trades, Data.Life.Origin, GloamLife::OwnTrades(Data), GloamLife::LearnShare(Data) > 1.f)) { return false; }
		if (GloamLife::Has(Data, EGloamLifeGift::FiveDishes)) { GloamKitchen::KnowFromBirth(Data.Trades, Data.HeroSeed, 5); }
		return true;
	}
}

// ---------------------------------------------------------------- The floor

void FGloamTradesHand::Lens(AGloamGameMode& Mode, const FVector& At, float Luck) { Mode.DropLens(At, Luck); }
FRandomStream& FGloamTradesHand::Dice(AGloamGameMode& Mode) { return Mode.LootRng; }
AGloamFoe* FGloamTradesHand::Beast(AGloamGameMode& Mode, const FGloamFoeSpawn& Spawn) { return Mode.SpawnFoe(Spawn); }

bool FGloamTradesHand::IsSecretOpen(const AGloamGameMode& Mode, int32 Index)
{
	return !Mode.Builder || Index < 0 || Index >= Mode.Layout.Secrets.Num() || Index >= Mode.Builder->NumNooks() || Mode.Builder->IsNookOpen(Index);
}

bool FGloamTradesHand::OpenSecret(AGloamGameMode& Mode, int32 Index)
{
	if (IsSecretOpen(Mode, Index)) { return false; }
	Mode.OpenNook(Index);
	return true;
}

int32 FGloamTradesHand::Pack(AGloamGameMode& Mode, const FVector& Around, float Nearest, float Furthest, float Budget, bool bAnimals)
{
	return Mode.SpawnPack(Around, Nearest, Furthest, Budget, true, bAnimals, false);
}

void FGloamTradesHand::Bring(AGloamGameMode& Mode, const FVector& To, float Reach)
{
	for (const TWeakObjectPtr<AGloamUsable>& Entry : Mode.Usables)
	{
		AGloamPickup* Thing = Cast<AGloamPickup>(Entry.Get());
		if (Thing && !Thing->GetItem().IsValid() && FVector::DistSquared2D(Thing->GetActorLocation(), To) < FMath::Square(double(Reach))) { Thing->PullTo(To); }
	}
}

void FGloamTradesHand::Born(UGloamHero& Hero) { Hero.Change([](FGloamHeroSave& Data) { return GloamTradesHandLocal::GiveBirthright(Data); }); }
void FGloamTradesHand::Barred(const AGloamGameMode& Mode, TSet<FIntPoint>& Out) { GloamGroundTaken::Add(Mode.Layout, Mode.Info, Out); }

void FGloamTradesHand::KeepFree(AGloamGameMode& Mode, const TArray<FIntPoint>& Cells) { if (Mode.Builder) { Mode.Builder->Taken.Append(Cells); } }

bool FGloamTradesHand::HasPlace(const AGloamGameMode& Mode)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(&Mode);
	const UGloamDailyDive* Daily = UGloamDailyDive::Get(&Mode);
	return Game && !Game->IsLent() && !(Daily && Daily->IsOn()) && UGloamGameInstance::HeroOf(&Mode) && Mode.Info.Floor > 0 && !Mode.Info.IsMooring()
		&& !FGloamExtrasHand::IsInside(&Mode) && !GloamGroundTaken::IsJourney(Mode.Info);
}

// ---------------------------------------------------------------- Foes

bool FGloamTradesHand::IsAnimal(EGloamFoeKind Kind)
{
	return GloamBirthright::IsAnimal(Kind);
}

TArray<AGloamFoe*> FGloamTradesHand::SleepersIn(const AGloamGameMode& Mode, const TSet<FIntPoint>& Cells)
{
	TArray<AGloamFoe*> Out;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.Foes)
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && !Foe->IsAwake() && !Foe->IsBoss() && Cells.Contains(Mode.Info.WorldToCell(Foe->GetActorLocation()))) { Out.Add(Foe); }
	}
	return Out;
}

TArray<int32> FGloamTradesHand::CountRooms(const AGloamGameMode& Mode)
{
	TMap<FIntPoint, int32> RoomOf;
	for (int32 Room = 0; Room < Mode.Layout.Rooms.Num(); ++Room) { for (const FIntPoint& Cell : Mode.Layout.Rooms[Room].Cells) { RoomOf.Add(Cell, Room); } }
	TArray<int32> Out;
	Out.Init(0, Mode.Layout.Rooms.Num());
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.Foes)
	{
		const AGloamFoe* Foe = Entry.Get();
		const int32* Room = Foe && Foe->IsUp() ? RoomOf.Find(Mode.Info.WorldToCell(Foe->GetActorLocation())) : nullptr;
		if (Room) { ++Out[*Room]; }
	}
	return Out;
}

int32 FGloamTradesHand::Shift(AGloamGameMode& Mode, const TArray<AGloamFoe*>& Who, int32 ToRoom, int32 Seed)
{
	if (!Mode.Layout.Rooms.IsValidIndex(ToRoom) || Mode.Layout.Rooms[ToRoom].Cells.Num() == 0) { return 0; }
	const TArray<FIntPoint>& Cells = Mode.Layout.Rooms[ToRoom].Cells;
	FRandomStream Rng(Seed);
	int32 Moved = 0;
	for (AGloamFoe* Foe : Who)
	{
		const FVector Wanted = Mode.Info.CellToWorld(Cells[Rng.RandRange(0, Cells.Num() - 1)]) + FVector(Rng.FRandRange(-130.f, 130.f), Rng.FRandRange(-130.f, 130.f), 0.0);
		FVector Spot;
		if (!Mode.Flow.FindFreeNear(Wanted, Foe->GetSimpleCollisionRadius() + 10.f, Spot)) { continue; }
		Spot.Z = Foe->GetActorLocation().Z;
#if GLOAM_HAS_MEETINGS
		UGloamMeetings::Leave(*Foe);                    // who walked a round would be back there in the next frame
#endif
		if (Foe->TeleportTo(Spot, FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), false, true)) { ++Moved; }
	}
	return Moved;
}

AGloamFoe* FGloamTradesHand::NearestSleeper(const AGloamGameMode& Mode, const FVector& At, float Reach, bool bElite)
{
	AGloamFoe* Best = nullptr;
	double Least = FMath::Square(double(Reach));
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.Foes)
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsAwake() || Foe->IsBoss() || Foe->IsBuried() || (bElite && !Foe->IsElite())) { continue; }
		const double Far = FVector::DistSquared2D(Foe->GetActorLocation(), At);
		if (Far < Least) { Least = Far; Best = Foe; }
	}
	return Best;
}

int32 FGloamTradesHand::WakeGroup(AGloamGameMode& Mode, const FVector& At, float Reach)
{
	const AGloamFoe* First = NearestSleeper(Mode, At, Reach, false);
	if (!First) { return 0; }
	const FVector There = First->GetActorLocation();
	const int32 Group = First->GetSpawn().Pack;
	int32 Count = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : TArray<TWeakObjectPtr<AGloamFoe>>(Mode.Foes))
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsAwake() || Foe->IsBoss() || Count >= 7) { continue; }
		if ((Group > 0 && Foe->GetSpawn().Pack == Group) || FVector::DistSquared2D(Foe->GetActorLocation(), There) < FMath::Square(650.0)) { Foe->Wake(); ++Count; }
	}
	return Count;
}

void FGloamTradesHand::Interrupt(AGloamFoe& Foe, float Seconds) { Foe.Stagger(Seconds); }

void FGloamTradesHand::Cleanse(AGloamCreature& Who, bool bFire, bool bCold, bool bVolt)
{
	if (bFire) { Who.ScorchLeft = 0.f; Who.ScorchPerSecond = 0.f; }
	if (bCold) { Who.ChillLeft = 0.f; }
	if (bVolt) { Who.JoltLeft = 0.f; }
}

// ---------------------------------------------------------------- The hero

void FGloamTradesHand::Gauge(AGloamWizard& Wizard, float Amount) { Wizard.GainMana(Amount); }
void FGloamTradesHand::DodgeBack(AGloamWizard& Wizard) { Wizard.DodgeLeft = 0.f; Wizard.DodgesReady = FMath::Max(Wizard.DodgesReady, 1); }
void FGloamTradesHand::Safe(AGloamWizard& Wizard, float Seconds) { Wizard.SafeLeft = FMath::Max(Wizard.SafeLeft, Seconds); }
bool FGloamTradesHand::IsDrinking(const AGloamWizard& Wizard) { return Wizard.TonicLeft > 0.f; }
bool FGloamTradesHand::IsDodging(const AGloamWizard& Wizard) { return FGloamExtrasHand::Dodges(Wizard); }
FVector FGloamTradesHand::Toward(const AGloamWizard& Wizard) { return Wizard.RawAim; }

void FGloamTradesHand::Mend(AGloamWizard& Wizard, float Share, float Seconds)
{
	Wizard.TonicLeft = Seconds;
	Wizard.TonicPerSecond = Wizard.GetMaxHealth() * Share / FMath::Max(0.1f, Seconds);
}

bool FGloamTradesHand::TakeTonic(AGloamWizard& Wizard, int32 Count)
{
	if (Wizard.Tonics < Count) { return false; }
	Wizard.Tonics -= Count;
	return true;
}

// ---------------------------------------------------------------- What he is and has

bool FGloamTradesHand::Gift(const UGloamHero& Hero, const TCHAR* Name) { return GloamTradesHandLocal::HasGift(Hero.Data(), FName(Name)); }
const FGloamTradesSave& FGloamTradesHand::Of(const UGloamHero& Hero) { return Hero.Data().Trades; }

int32 FGloamTradesHand::Learn(AGloamGameMode& Mode, FName Trade, int32 Points, bool bAside)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	const GloamTrades::FTrade* Row = GloamTrades::Find(Trade);
	if (!Hero || !Row) { return 0; }
	const int32 Seed = Mode.Info.Seed;
	const int32 OwnBefore = Of(*Hero).Own.Num();
	int32 Grade = 0;
	Hero->Change([&](FGloamHeroSave& Data)
	{
		const int32 Before = GloamTrades::PointsOf(Data.Trades, Trade);
		Grade = bAside ? GloamTrades::LearnAside(Data.Trades, Trade, Seed) : GloamTrades::Learn(Data.Trades, Trade, Points);
		return GloamTrades::PointsOf(Data.Trades, Trade) != Before || Grade > 0;
	});
	UGloamUi* Ui = UGloamUi::Get(&Mode);
	if (Grade > 0 && Ui)
	{
		const FText& Brings = Grade >= 5 ? Row->At5 : Grade >= 3 ? Row->At3 : Row->At1;
		Ui->Toast(FText::Format(LOCTEXT("Grade", "{0} {1}. {2}"), Row->Name, Grade, Grade == 1 || Grade == 3 || Grade == 5 ? Brings : LOCTEXT("Surer", "Your hands are surer")),
			GloamTradesHandLocal::Brass);
		if (Of(*Hero).Own.Num() > OwnBefore) { Ui->Toast(FText::Format(LOCTEXT("Own", "{0} is one of your own trades from now on"), Row->Name), GloamTradesHandLocal::Brass); }
		if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->CueUi(EGloamCue::MasteryGained); }
	}
	return Grade;
}

bool FGloamTradesHand::PayParts(UGloamHero& Hero, EGloamBiome Biome, int32 Count)
{
	const EGloamPart Part = GloamParts::OfRegion(Biome);
	TMap<EGloamPart, int32> Price;
	Price.Add(Part, Count);
	return Hero.Change([&Price](FGloamHeroSave& Data) { return GloamParts::Pay(Data, Price); });
}

void FGloamTradesHand::GiveParts(UGloamHero& Hero, EGloamBiome Biome, int32 Count)
{
	const EGloamPart Part = GloamParts::OfRegion(Biome);
	Hero.Change([Part, Count](FGloamHeroSave& Data) { GloamParts::Add(Data, Part, Count); return true; });
}

#undef LOCTEXT_NAMESPACE
