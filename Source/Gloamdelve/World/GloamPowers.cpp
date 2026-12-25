#include "World/GloamPowers.h"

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
#include "Foes/GloamBrain.h"
#include "Foes/GloamHunters.h"
#include "World/GloamHireKeeper.h"
#include "Foes/GloamSides.h"
#include "Foes/GloamWild.h"
#if __has_include("Rules/GloamLife.h")
#include "Rules/GloamLife.h"
#endif
#include "Rules/GloamDeeds.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamStanding.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamFloorParts.h"
#include "World/GloamHatches.h"
#include "World/GloamOmens.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#if __has_include("World/GloamFloorExtras.h")
#include "World/GloamFloorExtras.h"
#endif

#if __has_include("Rules/GloamHome.h")
// Clerk Nineteen, who may live in the hero's house, writes papers for the Brass Office. Said here and not included, so that this file also builds where the house is not joined yet.
namespace GloamHome { void Provide(FName Service); bool PapersHold(const FGloamHeroSave& Hero); }
#endif

#define LOCTEXT_NAMESPACE "GloamPowers"

namespace GloamPowersLocal
{
	using namespace GloamPowerRules;

	TAutoConsoleVariable<bool> PowersSwitch(TEXT("Gloam.Trial.Powers"), true,
		TEXT("Trial: 1: the Brass Office, the Low Choir and the Free Hands have a will of their own; takes effect on the next floor"));

	constexpr float Beat = 0.2f;                // between two looks of the whole part
	constexpr float BeginsAt = 2250.f;          // the camera sees 1900: they are at it when they come into the picture
	constexpr float SettleSeconds = 1.f;        // a floor that has just come up
	constexpr float NearSight = 2600.f;         // from here on it has to do with the hero
	constexpr float CalmSeconds = 6.f;
	constexpr float TurnsRound = 150.f;         // from here his bell reaches them
	constexpr float CalmDistance = 420.f;
	constexpr float NeighboursLeast = 700.f;    // between the two hearts
	constexpr float NeighboursBest = 1150.f;
	constexpr float MostShare = 0.45f;          // of the floor's foes: the rest of the floor stays a floor
	constexpr float HalfCost = 0.5f;            // they wear each other out before the hero gets there
	constexpr float TraderTells = 5.f;
	constexpr int32 ChestThings = 2;

	constexpr float ComesBack = 3600.f;
	const char* const KeptList = "PartPowers";  // in a kept floor: never rename

	int32 Pair(int32 Side) { return 1 - Side; }

	// Whom they let pass: whoever they know, and whoever has papers that say so.
	bool IsWelcome(const FGloamHeroSave& Hero, EPower Power)
	{
		return GloamStanding::Mood(Hero, Power) >= GloamStanding::EMood::Known || UGloamPowers::HasPapers(Hero, Power);
	}

	bool IsBusy(const AGloamBrain* Brain) { return Brain && Brain->GetMind() != EGloamMind::Chase && Brain->GetMind() != EGloamMind::Hold; }
}

// ---------------------------------------------------------------- Finding it

UGloamPowers* UGloamPowers::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamPowers>() : nullptr;
}

bool UGloamPowers::IsOn() { return GloamPowersLocal::PowersSwitch.GetValueOnGameThread(); }

TStatId UGloamPowers::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamPowers, STATGROUP_Tickables); }

bool UGloamPowers::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

void UGloamPowers::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GloamFloorMenu::Open(TEXT("War"));
#if __has_include("Rules/GloamLife.h")
	GloamLife::Arrived(EGloamLifeNeed::Powers);                // origins and habits that need the powers may be dealt from now on
#endif
	Listening = GloamDeeds::OnDeed().AddUObject(this, &UGloamPowers::Heard);
}

void UGloamPowers::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(Listening);
	GloamSides::Reset();
	Super::Deinitialize();
}

UGloamPowers::FFighter* UGloamPowers::Find(const AActor* Who)
{
	return Who ? Fighters.FindByPredicate([Who](const FFighter& One) { return One.Foe.Get() == Who; }) : nullptr;
}

// A Chime Tender runs from whoever comes near, and strikes only who has caught him. The last of his side would run for ever, and
// the war with him: he turns round instead.
void UGloamPowers::KeepAway(AGloamFoe& Foe, bool bAsUsual) const
{
	if (Foe.GetKind() != EGloamFoeKind::ChimeTender) { return; }
	const AGloamFoe* Plain = Foe.GetClass()->GetDefaultObject<AGloamFoe>();
	Foe.NearLimit = bAsUsual ? Plain->NearLimit : 0.f;
	Foe.FarLimit = bAsUsual ? Plain->FarLimit : GloamPowersLocal::TurnsRound;
}

void UGloamPowers::SetDuty(AGloamFoe& Foe, EGloamDuty Duty) const
{
	if (Foe.Duty == Duty) { return; }
	const bool bWasOwn = GloamDuty::IsOwn(Foe.Duty);
	Foe.Duty = Duty;
	Foe.WarBite = 0.f;
	if (!GloamDuty::IsOwn(Duty)) { Foe.Opponent.Reset(); }
	if (Duty != EGloamDuty::War) { KeepAway(Foe, true); }
	// A blow that was meant for somebody else carries no warning for the hero, so it is not brought to its end.
	if (bWasOwn != GloamDuty::IsOwn(Duty) && Foe.IsUp() && Foe.IsAwake())
	{
		if (AGloamBrain* Brain = Foe.GetBrain()) { Brain->CutMove(); }
	}
}

// ---------------------------------------------------------------- Laying out a floor

bool UGloamPowers::HasPapers(const FGloamHeroSave& Hero, EPower Power)
{
#if __has_include("Rules/GloamHome.h")
	return Power == EPower::Office && GloamHome::PapersHold(Hero);
#else
	return false;
#endif
}

void UGloamPowers::LeaveFloor(const UObject* WorldContext)
{
	UGloamPowers* Me = Get(WorldContext);
	if (!Me) { return; }
	Me->Phase = EPhase::None;
	Me->War = GloamPowerRules::FWar();
	Me->Fighters.Reset();
	Me->Guests.Reset();
	Me->Trader = EPower::Count;
	Me->bTraderTold = false;
	Me->bPapersTold = false;
	Me->Clock = Me->WarClock = Me->Owed = Me->WorstIdle = 0.f;
	GloamSides::Reset();
}

void UGloamPowers::Begin(const AGloamGameMode& Mode)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	GloamSides::Reset();
	// Without a war they are of one mind against the hero, as they always were. They only have a side.
	GloamSides::UsePowers(IsOn() && !Info.IsMooring() && Info.Floor > 0);
	// Switched off: the hatches of this floor promise no war either.
	if (IsOn()) { GloamFloorMenu::Open(TEXT("War")); } else { GloamFloorMenu::Shut(TEXT("War")); }
#if __has_include("Rules/GloamHome.h")
	GloamHome::Provide(TEXT("FalsePapers"));                    // from now on somebody asks for them: HasPapers
#endif
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Hero || !IsOn()) { return; }
	Hero->Change([](FGloamHeroSave& Data)
	{
		const FName Before = Data.Powers.Origin;
		GloamStanding::Settle(Data);
		return Data.Powers.Origin != Before;
	});
}

float UGloamPowers::Plan(AGloamGameMode& Mode, float Budget, TArray<TArray<FIntPoint>>& Homes, TArray<FGloamFoeSpawn>& Waiting)
{
	using namespace GloamPowersLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	UGloamPowers* Me = Get(&Mode);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Me || !Hero || !IsOn() || Info.bBossFloor || Info.IsMooring() || Homes.Num() < 4) { return 0.f; }
#if __has_include("World/GloamFloorExtras.h")
	if (FGloamExtrasHand::IsInside(&Mode)) { return 0.f; }
#endif
	const bool bWanted = Me->bForced;
	Me->bForced = false;
	if (!bWanted && !GloamHatches::MenuOf(Hero->Data(), Info.Floor, Info.Seed).Has(TEXT("War"))) { return 0.f; }
	const FWar Wanted = WarOf(static_cast<uint32>(Info.Seed), GloamStanding::Start(Hero->Data()), FMath::Max(Info.Floor, bWanted ? WarFrom : 0));
	if (!Wanted.IsValid()) { return 0.f; }

	float Cost = 0.f;
	for (const int32 Which : Wanted.Which)
	{
		for (const FMuster::FPart& Part : Muster(Which).Parts) { if (Part.Count > 0) { Cost += Part.Count * GloamRules::Foe(GloamStanding::KindOf(Part.Which)).PackCost * HalfCost; } }
	}

	// Two rooms beside each other, and neither of them where the hero comes in: the game mode has left those out already.
	int32 First = INDEX_NONE;
	int32 Second = INDEX_NONE;
	double Best = UE_BIG_NUMBER;
	const auto HeartOf = [&Info](const TArray<FIntPoint>& Cells) { return Info.CellToWorld(Cells[Cells.Num() / 2]); };
	const auto Same = [](const TArray<FIntPoint>& One, const TArray<FIntPoint>& Other) { return One[0] == Other[0]; };       // a room may stand in the list twice
	for (int32 a = 0; a < Homes.Num(); ++a)
	{
		for (int32 b = a + 1; b < Homes.Num(); ++b)
		{
			// On another level they would never meet.
			if (Same(Homes[a], Homes[b]) || !Mode.Layout.Levels.IsSame(Homes[a][Homes[a].Num() / 2], Homes[b][Homes[b].Num() / 2])) { continue; }
			const double Far = FVector::Dist2D(HeartOf(Homes[a]), HeartOf(Homes[b]));
			// Small rooms are bad for twelve people.
			const double Score = FMath::Abs(Far - NeighboursBest) + (Far < NeighboursLeast ? 4000.0 : 0.0) - 25.0 * FMath::Min(FMath::Min(Homes[a].Num(), Homes[b].Num()), 16);
			if (Score < Best) { Best = Score; First = a; Second = b; }
		}
	}
	if (First == INDEX_NONE) { return 0.f; }

	Me->War = Wanted;
	Me->Phase = EPhase::Waiting;
	FDice Dice(static_cast<uint32>(Info.Seed), 0x53746421u);
	for (int32 s = 0; s < 2; ++s)
	{
		const TArray<FIntPoint>& Room = Homes[s == 0 ? First : Second];
		Me->Heart[s] = HeartOf(Room);
		const FMuster& Row = Muster(Wanted.Which[s]);
		const int32 Heads = HeadsOf(Row);
		int32 Place = 0;
		for (const FMuster::FPart& Part : Row.Parts)
		{
			for (int32 i = 0; i < Part.Count; ++i, ++Place)
			{
				FGloamFoeSpawn& Spawn = Waiting.AddDefaulted_GetRef();
				Spawn.Kind = GloamStanding::KindOf(Part.Which);
				Spawn.Floor = Info.Floor;
				Spawn.HealthScale = Wanted.Grit[s];
				Spawn.War = s + 1;
				const FRotator Turn(0.0, 360.0 * (Place + Dice.Unit() * 0.4) / FMath::Max(Heads, 1), 0.0);
				const FVector At = Me->Heart[s] + Turn.Vector() * (130.0 + 70.0 * Dice.Unit());
				Spawn.Location = Info.IsOpen(Info.WorldToCell(At)) ? At : Me->Heart[s];
			}
		}
	}
	Me->Middle = (Me->Heart[0] + Me->Heart[1]) * 0.5;
	// Nobody else is put into the two rooms, also where the list has them twice. One room at least stays: the packs that follow need it.
	const TArray<FIntPoint> Rooms[2] = { Homes[First], Homes[Second] };
	for (int32 i = Homes.Num() - 1; i >= 0 && Homes.Num() > 1; --i) { if (Same(Homes[i], Rooms[0]) || Same(Homes[i], Rooms[1])) { Homes.RemoveAt(i); } }
	GloamSides::SetRegard(GloamStanding::SideOf(Wanted.Side[0]), GloamStanding::SideOf(Wanted.Side[1]), EGloamRegard::Enemy);
	UE_LOG(LogGloam, Log, TEXT("powers: %s against %s on floor %d, musters %d and %d"), *GloamStanding::Id(Wanted.Side[0]).ToString(), *GloamStanding::Id(Wanted.Side[1]).ToString(), Info.Floor, Wanted.Which[0], Wanted.Which[1]);
	return FMath::Min(Cost, Budget * MostShare);
}

void UGloamPowers::Enlist(AGloamFoe& Foe, int32 Side, bool bRaised)
{
	FFighter& One = Fighters.AddDefaulted_GetRef();
	One.Foe = &Foe;
	One.Side = Side;
	One.Health = bRaised ? 0.f : Foe.GetMaxHealth();
	One.bRaised = bRaised;
	One.LastAt = Foe.GetActorLocation();
	Foe.OnFallen.AddUObject(this, &UGloamPowers::HandleFallen);
	SetDuty(Foe, EGloamDuty::War);
}

void UGloamPowers::Join(AGloamFoe& Foe)
{
	UGloamPowers* Me = Get(&Foe);
	const FGloamFoeSpawn& Spawn = Foe.GetSpawn();
	if (!Me || !IsOn()) { return; }
	if (Spawn.War > 0 && Me->Phase != EPhase::None)
	{
		Me->Enlist(Foe, FMath::Min(Spawn.War, 2) - 1, false);
		return;
	}
	const EPower Power = GloamStanding::OfKind(Spawn.Kind);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Foe);
	// Whoever is sent after the hero, or called by somebody, does what he was called for.
	if (Power >= EPower::Count || !Hero || Spawn.bAwake || Spawn.bNoRewards || Foe.IsBoss()) { return; }
	if (!GloamPowersLocal::IsWelcome(Hero->Data(), Power)) { return; }
	FGuest& Guest = Me->Guests.AddDefaulted_GetRef();
	Guest.Foe = &Foe;
	Guest.Power = Power;
	Me->SetDuty(Foe, EGloamDuty::Peace);
}

void UGloamPowers::NameTrader(const AGloamGameMode& Mode, TArray<FGloamTraderOffer>& Offers)
{
	using namespace GloamPowersLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	UGloamPowers* Me = Get(&Mode);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Me || !Hero || !IsOn() || Info.Floor < WarFrom || Offers.Num() == 0) { return; }
	FDice Dice(static_cast<uint32>(Info.Seed), 0x42617267u);
	Me->Trader = static_cast<EPower>(Dice.Below(NumPowers));
	Me->bTraderTold = false;
	const int32 Share = GloamStanding::PriceShare(Hero->Data(), Me->Trader);
	for (FGloamTraderOffer& Offer : Offers) { Offer.Price = static_cast<int32>(FMath::Min(static_cast<int64>(Offer.Price) * Share, static_cast<int64>(MAX_int32))); }
}

// ---------------------------------------------------------------- A floor that is kept

void UGloamPowers::KeepFoe(const AGloamFoe& Foe, GloamFloorCodec::FWriter& Out)
{
	UGloamPowers* Me = Get(&Foe);
	if (!Me) { return; }
	const FFighter* One = Me->Phase == EPhase::Waiting || Me->Phase == EPhase::Fight ? Me->Find(&Foe) : nullptr;
	if (One && One->bUp)
	{
		Out.Int("WarSide", One->Side + 1);
		Out.Real("WarCame", One->Health);
		Out.Real("WarByHero", One->ByHero);
		Out.Flag("WarRaised", One->bRaised);
		Out.Flag("WarAngry", Foe.Duty == EGloamDuty::Angry);
		return;
	}
	const FGuest* Guest = Foe.Duty == EGloamDuty::Peace ? Me->Guests.FindByPredicate([&Foe](const FGuest& Each) { return Each.Foe.Get() == &Foe; }) : nullptr;
	if (!Guest) { return; }
	Out.Int("PeaceWith", GloamPowerRules::Index(Guest->Power) + 1);
	Out.Flag("Passed", Guest->bPassed);
	Out.Flag("Thankful", Guest->bThankful);
}

void UGloamPowers::RaiseFoe(AGloamFoe& Foe, const GloamFloorCodec::FRow& Row)
{
	UGloamPowers* Me = Get(&Foe);
	if (!Me || !IsOn()) { return; }
	if (const int32 Side = Row.Int32("WarSide"); Side > 0)
	{
		Me->Enlist(Foe, FMath::Min(Side, 2) - 1, Row.Flag("WarRaised"));
		FFighter& One = Me->Fighters.Last();
		One.Health = FMath::Max(Row.Real("WarCame"), 0.f);
		One.ByHero = FMath::Max(Row.Real("WarByHero"), 0.f);
		One.Seen = Foe.GetHarm().Hero;
		if (Row.Flag("WarAngry")) { Me->SetDuty(Foe, EGloamDuty::Angry); }
		return;
	}
	const int32 With = Row.Int32("PeaceWith") - 1;
	if (With < 0 || With >= GloamPowerRules::NumPowers) { return; }
	FGuest& Guest = Me->Guests.AddDefaulted_GetRef();
	Guest.Foe = &Foe;
	Guest.Power = static_cast<EPower>(With);
	Guest.bPassed = Row.Flag("Passed");
	Guest.bThankful = Row.Flag("Thankful");
	Me->SetDuty(Foe, EGloamDuty::Peace);
}

// Those who had fallen are not in it: what they came with is written for their whole side, so that the verdict stays just.
void UGloamPowers::KeepWar(GloamFloorCodec::FWriter& Out) const
{
	using namespace GloamPowerRules;
	const bool bWar = (Phase == EPhase::Waiting || Phase == EPhase::Fight) && War.IsValid();
	Out.Row();
	Out.Int("Trader", Trader < EPower::Count ? Index(Trader) + 1 : 0);
	Out.Flag("TraderTold", bTraderTold);
	Out.Flag("PapersTold", bPapersTold);
	Out.Flag("War", bWar);
	if (!bWar) { return; }
	Out.Flag("Begun", Phase == EPhase::Fight);
	Out.Real("Clock", WarClock);
	for (int32 s = 0; s < 2; ++s)
	{
		Out.Row();
		Out.Int("Power", Index(War.Side[s]) + 1);
		Out.Int("Muster", War.Which[s] + 1);
		Out.Real("Grit", War.Grit[s]);
		Out.Place("Heart", static_cast<float>(Heart[s].X), static_cast<float>(Heart[s].Y), 0.f);
		float Came = 0.f;
		float ByHero = 0.f;
		for (const FFighter& One : Fighters) { if (One.Side == s && !One.bUp && !One.bRaised) { Came += One.Health; ByHero += One.ByHero; } }
		Out.Real("FallenCame", Came);
		Out.Real("FallenByHero", ByHero);
	}
}

void UGloamPowers::RaiseWar(const GloamFloorCodec::FReader& In)
{
	using namespace GloamPowerRules;
	const GloamFloorCodec::FRow Row = In.Row(GloamPowersLocal::KeptList, 0);
	if (const int32 Of = Row.Int32("Trader") - 1; Of >= 0 && Of < NumPowers) { Trader = static_cast<EPower>(Of); }
	bTraderTold = Row.Flag("TraderTold");
	bPapersTold = Row.Flag("PapersTold");
	bool bWhole = Row.Flag("War") && IsOn();
	for (int32 s = 0; s < 2 && bWhole; ++s)
	{
		const GloamFloorCodec::FRow Mine = In.Row(GloamPowersLocal::KeptList, static_cast<uint32>(s + 1));
		const int32 Of = Mine.Int32("Power") - 1;
		const int32 Which = Mine.Int32("Muster") - 1;
		bWhole = Of >= 0 && Of < NumPowers && Which >= 0 && Which < NumMusters();
		if (!bWhole) { break; }
		War.Side[s] = static_cast<EPower>(Of);
		War.Which[s] = Which;
		War.Grit[s] = FMath::Max(Mine.Real("Grit"), 0.1f);
		float X = 0.f;
		float Y = 0.f;
		float Z = 0.f;
		if (Mine.Place("Heart", X, Y, Z)) { Heart[s] = FVector(X, Y, 0.0); }
		if (const float Came = Mine.Real("FallenCame"); Came > 0.f)
		{
			// They stand for all of theirs who lie there already. Nobody looks for them: they are not up.
			FFighter& Fallen = Fighters.AddDefaulted_GetRef();
			Fallen.Side = s;
			Fallen.Health = Came;
			Fallen.ByHero = FMath::Max(Mine.Real("FallenByHero"), 0.f);
			Fallen.bUp = false;
		}
	}
	if (!bWhole || War.Side[0] == War.Side[1])
	{
		// A war that nobody knows any more: whoever would have fought in it is a foe like any other.
		War = FWar();
		Phase = EPhase::None;
		for (const FFighter& One : Fighters) { if (AGloamFoe* Foe = One.Foe.Get()) { SetDuty(*Foe, EGloamDuty::None); } }
		Fighters.Reset();
		return;
	}
	Middle = (Heart[0] + Heart[1]) * 0.5;
	Phase = Row.Flag("Begun") ? EPhase::Fight : EPhase::Waiting;
	WarClock = FMath::Clamp(Row.Real("Clock"), 0.f, MostWarSeconds);
	WorstIdle = 0.f;
	GloamSides::SetRegard(GloamStanding::SideOf(War.Side[0]), GloamStanding::SideOf(War.Side[1]), EGloamRegard::Enemy);
	UE_LOG(LogGloam, Log, TEXT("powers: the war goes on, %d of both sides, %.1f s old"), Fighters.Num(), WarClock);
}

uint32 UGloamPowers::MarkWar() const
{
	int32 Up = 0;
	for (const FFighter& One : Fighters) { Up += One.bUp ? 1 : 0; }
	return HashCombineFast(static_cast<uint32>(Phase), GetTypeHash(Up));
}

namespace GloamPowersLocal
{
	struct FPowersPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return KeptList; }
		virtual uint32 Mark(const AGloamGameMode& Mode) const override
		{
			const UGloamPowers* Powers = UGloamPowers::Get(&Mode);
			return Powers ? Powers->MarkWar() : 0u;
		}
		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
		{
			if (const UGloamPowers* Powers = UGloamPowers::Get(&Mode)) { Powers->KeepWar(Out); }
		}
		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override
		{
			if (UGloamPowers* Powers = UGloamPowers::Get(&Mode)) { Powers->RaiseWar(In); }
		}
	};
	FPowersPart PowersPart;
}

// ---------------------------------------------------------------- What foes and blows ask

bool UGloamPowers::IsOwnActor(const AActor* Who)
{
	const AGloamFoe* Foe = Cast<AGloamFoe>(Who);
	return Foe && Foe->KeepsToItself();
}

float UGloamPowers::WarShare(const AGloamFoe& By) { return By.WarBite; }

void UGloamPowers::Raised(const AGloamFoe& By, AGloamFoe& Back)
{
	UGloamPowers* Me = Get(&By);
	const FFighter* Singer = Me && (Me->Phase == EPhase::Fight || Me->Phase == EPhase::Waiting) ? Me->Find(&By) : nullptr;
	if (Singer) { Me->Enlist(Back, Singer->Side, true); }
	// Whom a helper calls helps as well.
	else if (By.Duty == EGloamDuty::Helper)
	{
		UGloamHireKeeper* Hired = UGloamHireKeeper::Get(&By);
		UGloamHunters* Hunters = UGloamHunters::Get(&By);
		if (!(Hired && Hired->Adopt(By, Back)) && Hunters) { Hunters->Adopt(By, Back); }
	}
}

void UGloamPowers::WasStruck(AGloamCreature& Victim, AActor* Causer)
{
	AGloamFoe* Foe = Cast<AGloamFoe>(&Victim);
	if (!Foe || Foe->Duty == EGloamDuty::None || Foe->Duty == EGloamDuty::Hunter) { return; }
	UGloamPowers* Me = Get(Foe);
	if (!Me) { return; }
	const bool bByHero = GloamSides::IsHeroSide(Causer);
	FFighter* One = Me->Find(Foe);
	if (One)
	{
		// Where prizes are shared out, fire, traps and a runner who bursts by himself count as the hero's. Nobody thanks him for those.
		const float Now = Foe->GetHarm().Hero;
		if (bByHero) { One->ByHero += FMath::Max(Now - One->Seen, 0.f); }
		One->Seen = Now;
	}
	if (!bByHero || Cast<AGloamFoe>(Causer)) { return; }
	if (Foe->Duty == EGloamDuty::Peace)
	{
		Me->EndPeace(*Foe, true);
		return;
	}
	if (!One) { return; }
	One->Calm = 0.f;
	if (Foe->Duty == EGloamDuty::War)
	{
		// He has made an enemy of this one. The others of its side have their hands full.
		Me->SetDuty(*Foe, EGloamDuty::Angry);
		Foe->WarBite = 0.f;
	}
}

void UGloamPowers::HandleFallen(AGloamCreature* Who, AActor* Causer)
{
	FFighter* One = Find(Who);
	if (!One || !One->bUp) { return; }
	One->bUp = false;
}

void UGloamPowers::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	if (World != GetWorld() || !IsOn()) { return; }
	if (Deed.What == EGloamDeed::SkillUsed && Deed.Count > 0)
	{
		if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this))
		{
			// Answered with no change, so that no screen is drawn anew for it: nobody can see this number. It is saved with the rest.
			Hero->Change([&Deed](FGloamHeroSave& Data)
			{
				GloamStanding::CountWay(Data, Deed.Skill, Deed.Count);
				return false;
			});
		}
	}
	else if (Deed.What == EGloamDeed::FloorDone)
	{
		if (const AGloamGameMode* Mode = AGloamGameMode::Get(this)) { PayPeace(*Mode); }
	}
}

// ---------------------------------------------------------------- Five times a second

void UGloamPowers::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || !Mode->IsFloorReady() || Mode->IsAtMooring()) { return; }
	Clock += DeltaTime;
	Owed += DeltaTime;
	if (Owed < GloamPowersLocal::Beat) { return; }
	const float Step = FMath::Min(Owed, 0.5f);
	Owed = 0.f;
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero) { return; }

	if (Trader < EPower::Count && !bTraderTold && Clock > GloamPowersLocal::TraderTells)
	{
		bTraderTold = true;
		const UGloamHero* Who = UGloamGameInstance::HeroOf(this);
		UGloamUi* Ui = UGloamUi::Get(this);
		if (Who && Ui)
		{
			const int32 Share = GloamStanding::PriceShare(Who->Data(), Trader);
			Ui->Toast(FText::Format(Share > 1 ? LOCTEXT("BargeDear", "The barge here sails for {0}. They ask double of you") : LOCTEXT("Barge", "The barge here sails for {0}"), GloamStanding::Name(Trader)), GloamStanding::Colour(Trader));
		}
	}
	if (!bPapersTold && Clock > GloamPowersLocal::TraderTells && Guests.ContainsByPredicate([](const FGuest& One) { return One.Power == EPower::Office; }))
	{
		bPapersTold = true;
		const UGloamHero* Who = UGloamGameInstance::HeroOf(this);
		UGloamUi* Ui = UGloamUi::Get(this);
		if (Who && Ui && GloamStanding::Mood(Who->Data(), EPower::Office) < GloamStanding::EMood::Known && HasPapers(Who->Data(), EPower::Office))
		{
			Ui->Toast(LOCTEXT("Papers", "Nineteen's papers hold in this descent: the Brass Office lets you pass"), GloamStanding::Colour(EPower::Office));
		}
	}
	if (Phase == EPhase::Waiting && Clock > GloamPowersLocal::SettleSeconds)
	{
		const FVector Here = Hero->GetActorLocation();
		const double Near = FMath::Min(FVector::DistSquared2D(Here, Heart[0]), FVector::DistSquared2D(Here, Heart[1]));
		// Or somebody has reached them from further away than they can see.
		const bool bTouched = Fighters.ContainsByPredicate([](const FFighter& One) { return !One.bUp || !One.Foe.IsValid() || One.Foe->Duty != EGloamDuty::War; });
		if (Near < FMath::Square(GloamPowersLocal::BeginsAt) || bTouched) { BeginWar(*Mode); }
	}
	if (Phase == EPhase::Fight) { TickWar(*Mode, *Hero, Step); }
	if (Guests.Num() > 0) { TickPeace(*Mode, *Hero); }
}

// ---------------------------------------------------------------- War

void UGloamPowers::BeginWar(AGloamGameMode& Mode)
{
	Phase = EPhase::Fight;
	WarClock = 0.f;
	WorstIdle = 0.f;
	for (int32 i = 0; i < Fighters.Num(); ++i)
	{
		AGloamFoe* Foe = Fighters[i].Foe.Get();
		if (!Foe || !Foe->IsUp()) { continue; }
		Foe->Rouse(true);
		Fighters[i].Look = 0.05f * i;                           // they do not all look at once
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::OmenToll, Middle, 1.25f); }
}

void UGloamPowers::PickAim(int32 Index)
{
	using namespace GloamPowersLocal;
	FFighter& Me = Fighters[Index];
	AGloamFoe* Foe = Me.Foe.Get();
	TArray<FSpot, TInlineAllocator<24>> Spots;
	TArray<AGloamFoe*, TInlineAllocator<24>> Whom;
	int32 Now = INDEX_NONE;
	for (const FFighter& Other : Fighters)
	{
		AGloamFoe* Enemy = Other.Foe.Get();
		if (Other.Side == Me.Side || !Other.bUp || !Enemy || !Enemy->IsUp()) { continue; }
		int32 On = 0;
		for (const FFighter& Friend : Fighters)
		{
			const AGloamFoe* Fellow = Friend.Foe.Get();
			On += Friend.Side == Me.Side && Friend.bUp && Fellow && Fellow->Opponent.Get() == Enemy ? 1 : 0;
		}
		if (Foe->Opponent.Get() == Enemy) { Now = Spots.Num(); }
		const FVector At = Enemy->GetActorLocation();
		Spots.Add({ static_cast<float>(At.X), static_cast<float>(At.Y), true, On });
		Whom.Add(Enemy);
	}
	const FVector Here = Foe->GetActorLocation();
	const int32 Best = GloamPowerRules::PickAim(static_cast<float>(Here.X), static_cast<float>(Here.Y), Spots.GetData(), Spots.Num(), Now);
	Foe->Opponent = Best >= 0 ? Whom[Best] : nullptr;
}

void UGloamPowers::TickWar(AGloamGameMode& Mode, const AGloamWizard& Hero, float DeltaTime)
{
	using namespace GloamPowersLocal;
	// The tide, the omens and the event of a floor change health and harm. Here they would only make the war longer or shorter.
	const float Share = HarmShare(Mode.GetFloorInfo().Floor, WarClock) * Mode.FoeHealthShare() / FMath::Max(Mode.FoeDamageShare(), 0.05f);
	int32 Up[2] = { 0, 0 };
	FVector Sum = FVector::ZeroVector;
	bool bAnyUp = false;
	bool bAble[2] = { false, false };                           // somebody up who goes for them by himself
	for (const FFighter& One : Fighters)
	{
		const AGloamFoe* Foe = One.bUp ? One.Foe.Get() : nullptr;
		bAble[One.Side] |= Foe && Foe->IsUp() && Foe->GetKind() != EGloamFoeKind::ChimeTender;
	}
	for (int32 i = 0; i < Fighters.Num(); ++i)
	{
		FFighter& One = Fighters[i];
		AGloamFoe* Foe = One.Foe.Get();
		if (!One.bUp || !Foe || !Foe->IsUp())
		{
			One.bUp = false;
			continue;
		}
		++Up[One.Side];
		const FVector At = Foe->GetActorLocation();
		Sum += At;
		if (Foe->Duty == EGloamDuty::Angry)
		{
			One.Calm += DeltaTime;
			if (One.Calm < CalmSeconds || FVector::DistSquared2D(At, Hero.GetActorLocation()) < FMath::Square(CalmDistance)) { continue; }
			SetDuty(*Foe, EGloamDuty::War);
		}
		if (!Foe->IsAwake())
		{
			// The hero ran far away, and they lay down. They get up again when he comes back.
			if (FVector::DistSquared2D(At, Hero.GetActorLocation()) > FMath::Square(ComesBack)) { continue; }
			Foe->Rouse(true);
		}
		bAnyUp = true;
		Foe->WarBite = Share;
		KeepAway(*Foe, bAble[One.Side]);
		One.Look -= DeltaTime;
		const AGloamFoe* Aim = Foe->Opponent.Get();
		if (One.Look <= 0.f || !Aim || !Aim->IsUp())
		{
			One.Look = AimEvery;
			PickAim(i);
		}
		const bool bMoved = FVector::DistSquared2D(At, One.LastAt) > FMath::Square(6.0) || IsBusy(Foe->GetBrain());
		One.LastAt = At;
		One.Idle = bMoved ? 0.f : One.Idle + DeltaTime;
		if (One.Idle > WorstIdle)
		{
			WorstIdle = One.Idle;
			const AGloamFoe* For = Foe->Opponent.Get();
			const FVector There = For ? For->GetActorLocation() : At;
			Idler = FString::Printf(TEXT("%s, %.0f from %s"), *GloamRules::Foe(Foe->GetKind()).Name.ToString(), FVector::Dist2D(At, There), For ? *GloamRules::Foe(For->GetKind()).Name.ToString() : TEXT("nobody"));
		}
	}
	if (bAnyUp) { WarClock += DeltaTime; }
	if (Up[0] + Up[1] > 0) { Middle = Sum / (Up[0] + Up[1]); }
	if (Up[0] == 0 || Up[1] == 0) { EndWar(Mode); }
}

void UGloamPowers::EndWar(AGloamGameMode& Mode)
{
	using namespace GloamPowersLocal;
	Phase = EPhase::Over;
	float Came[2] = { 0.f, 0.f };
	float ByHero[2] = { 0.f, 0.f };
	int32 Up[2] = { 0, 0 };
	for (const FFighter& One : Fighters)
	{
		Came[One.Side] += One.Health;
		if (!One.bRaised) { ByHero[One.Side] += One.ByHero; }
		Up[One.Side] += One.bUp ? 1 : 0;
	}
	const float Harm[2] = { Came[0] > 0.f ? ByHero[0] / Came[0] : 0.f, Came[1] > 0.f ? ByHero[1] / Came[1] : 0.f };
	const EVerdict Verdict = Judge(Harm[0], Harm[1]);
	const int32 Winner = Up[0] > 0 ? 0 : Up[1] > 0 ? 1 : INDEX_NONE;
	const int32 Helped = Verdict == EVerdict::HelpedFirst ? 0 : Verdict == EVerdict::HelpedSecond ? 1 : INDEX_NONE;
	Last = FString::Printf(TEXT("%s (%d up, hero took %.2f) against %s (%d up, hero took %.2f), %.1f s, longest idle %.1f s (%s)"),
		*GloamStanding::Id(War.Side[0]).ToString(), Up[0], Harm[0], *GloamStanding::Id(War.Side[1]).ToString(), Up[1], Harm[1], WarClock, WorstIdle, *Idler);
	UE_LOG(LogGloam, Log, TEXT("powers: %s"), *Last);

	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	// The quarrel is over, so a stray blow is no blow any more.
	GloamSides::SetRegard(GloamStanding::SideOf(War.Side[0]), GloamStanding::SideOf(War.Side[1]), EGloamRegard::Friend);
	for (const FFighter& One : Fighters)
	{
		AGloamFoe* Foe = One.bUp ? One.Foe.Get() : nullptr;
		if (!Foe || !Foe->IsUp()) { continue; }
		const bool bGrateful = One.Side == Helped;
		if (bGrateful || (Hero && IsWelcome(Hero->Data(), War.Side[One.Side])))
		{
			FGuest& Guest = Guests.AddDefaulted_GetRef();
			Guest.Foe = Foe;
			Guest.Power = War.Side[One.Side];
			Guest.bThankful = bGrateful;
			SetDuty(*Foe, EGloamDuty::Peace);
			Foe->Doze(false);
			Foe->Act(EGloamAct::Cheer, 1.8f, 0.4f);
		}
		else { SetDuty(*Foe, EGloamDuty::None); }
	}
	Fighters.Reset();
	if (Helped != INDEX_NONE)
	{
		const EPower Friend = War.Side[Helped];
		const EPower Other = War.Side[Pair(Helped)];
		GloamStanding::Tell(this, Friend, HelpGain);
		GloamStanding::Tell(this, Other, -HelpCost);
		OnHelped.Broadcast(Friend, Other);
		if (Winner == Helped)
		{
			// They leave one chest, and it is a good one: where they came from, not where they stand now. The place makes its dice.
			Mode.PlaceChest(Heart[Helped], ChestThings, EGloamRarity::Etched);
			if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(FText::Format(LOCTEXT("Chest", "A chest from {0}, where they came from"), GloamStanding::Name(Friend)), GloamStanding::Colour(Friend)); }
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Bell, Middle, 0.8f); }
}

bool UGloamPowers::ShowWar(FShown& Out) const
{
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (Phase != EPhase::Fight || !Hero) { return false; }
	const double Far = FVector::Dist2D(Hero->GetActorLocation(), Middle);
	if (Far > GloamPowersLocal::NearSight) { return false; }
	float Came[2] = { 0.f, 0.f };
	Out = FShown();
	for (const FFighter& One : Fighters)
	{
		Came[One.Side] += One.Health;
		const AGloamFoe* Foe = One.Foe.Get();
		if (!One.bUp || !Foe || !Foe->IsUp()) { continue; }
		++Out.Up[One.Side];
		Out.Health[One.Side] += Foe->GetHealth();
	}
	for (int32 s = 0; s < 2; ++s)
	{
		Out.Side[s] = War.Side[s];
		Out.Health[s] = Came[s] > 0.f ? FMath::Clamp(Out.Health[s] / Came[s], 0.f, 1.f) : 0.f;
	}
	Out.Age = WarClock;
	Out.Near = FMath::Clamp(static_cast<float>((GloamPowersLocal::NearSight - Far) / 500.0), 0.f, 1.f);
	return true;
}

// ---------------------------------------------------------------- Peace

void UGloamPowers::TickPeace(const AGloamGameMode& Mode, const AGloamWizard& Hero)
{
	using namespace GloamPowersLocal;
	const FVector Here = Hero.GetActorLocation();
	AGloamFoe* Pressed = nullptr;
	for (FGuest& Guest : Guests)
	{
		AGloamFoe* Foe = Guest.Foe.Get();
		if (!Foe || !Foe->IsUp() || Foe->Duty != EGloamDuty::Peace) { continue; }
		const double Far = FVector::DistSquared2D(Here, Foe->GetActorLocation());
		if (Far > FMath::Square(static_cast<double>(PeaceSeen))) { continue; }
		const bool bSees = (!Guest.bPassed || Far < FMath::Square(static_cast<double>(PeaceReach))) && Foe->SeesPoint(Here);
		Guest.bPassed |= bSees;
		// Those he has just fought beside do not mind him coming close.
		if (bSees && !Guest.bThankful && Hero.IsUp() && Far < FMath::Square(static_cast<double>(PeaceReach))) { Pressed = Foe; }
	}
	if (Pressed) { EndPeace(*Pressed, false); }
}

void UGloamPowers::EndPeace(AGloamFoe& First, bool bByBlow)
{
	const FGuest* Known = Guests.FindByPredicate([&First](const FGuest& One) { return One.Foe.Get() == &First; });
	if (!Known) { return; }
	const EPower Power = Known->Power;
	const FVector At = First.GetActorLocation();
	for (FGuest& Guest : Guests)
	{
		AGloamFoe* Foe = Guest.Foe.Get();
		if (!Foe || Guest.Power != Power || Foe->Duty != EGloamDuty::Peace) { continue; }
		if (Foe != &First && FVector::DistSquared2D(At, Foe->GetActorLocation()) > FMath::Square(static_cast<double>(GloamPowerRules::PeaceCalls))) { continue; }
		SetDuty(*Foe, EGloamDuty::None);
		if (Foe->IsUp()) { Foe->Rouse(true); }
	}
	Guests.RemoveAll([](const FGuest& One) { return !One.Foe.IsValid() || One.Foe->Duty != EGloamDuty::Peace; });
	if (bByBlow) { GloamStanding::Tell(this, Power, -GloamPowerRules::PeaceBroken); }
	else if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("TooNear", "Too near. They take it ill"), GloamStanding::Colour(Power)); }
}

// Whoever passes in peace has learned nearly as much as he who fights. Paid when he goes on, so nobody strikes them afterwards for both.
void UGloamPowers::PayPeace(const AGloamGameMode& Mode)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return; }
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const UGloamErrands* Errands = UGloamErrands::Get(this);
	const float Share = GloamPowerRules::PeaceXp * (Errands ? Errands->XpShare() : 1.f) * GloamOmens::XpShare(Info);
	float Sum = 0.f;
	int32 Heads = 0;
	for (const FGuest& Guest : Guests)
	{
		const AGloamFoe* Foe = Guest.Foe.Get();
		if (!Guest.bPassed || !Foe || !Foe->IsUp() || Foe->Duty != EGloamDuty::Peace) { continue; }
		Sum += Share * GloamRules::Foe(Foe->GetKind()).Xp * GloamRules::FoeXpScale(Foe->GetSpawn().Floor);
		++Heads;
	}
	Guests.Reset();
	if (Heads == 0) { return; }
	Hero->AddXp(Sum);
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(FText::Format(LOCTEXT("Passed", "Passed in peace: {0}. {1} experience"), Heads, FMath::RoundToInt32(Sum))); }
}

// ---------------------------------------------------------------- For tests and the console

bool UGloamPowers::ForceWar(EPower A, EPower B)
{
	using namespace GloamPowersLocal;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Hero || !Mode->IsFloorReady() || Mode->IsAtMooring() || A == B || A >= EPower::Count || B >= EPower::Count || Phase == EPhase::Fight) { return false; }
	const int32 Floor = FMath::Max(Mode->GetFloorInfo().Floor, WarFrom);
	War = FWar();
	War.Side[0] = A;
	War.Side[1] = B;
	for (int32 s = 0; s < 2; ++s)
	{
		TArray<int32> May;
		for (int32 i = 0; i < NumMusters(); ++i) { if (Muster(i).Power == War.Side[s] && Fits(Muster(i), Floor)) { May.Add(i); } }
		if (May.Num() == 0) { return false; }
		War.Which[s] = May[FMath::RandHelper(May.Num())];
	}
	for (int32 s = 0; s < 2; ++s) { War.Grit[s] = GritOf(War.Which[s], War.Which[1 - s]); }
	GloamSides::UsePowers(true);
	GloamSides::SetRegard(GloamStanding::SideOf(A), GloamStanding::SideOf(B), EGloamRegard::Enemy);
	Fighters.Reset();
	Phase = EPhase::Waiting;
	const FVector Here(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
	const FVector Ahead = Hero->GetAim().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Beside(-Ahead.Y, Ahead.X, 0.0);
	for (int32 s = 0; s < 2; ++s)
	{
		Heart[s] = Mode->ClampToFloor(Here, Here + Ahead * 650.0 + Beside * (s == 0 ? -450.0 : 450.0));
		for (const FMuster::FPart& Part : Muster(War.Which[s]).Parts)
		{
			for (int32 i = 0; i < Part.Count; ++i)
			{
				FGloamFoeSpawn Spawn;
				Spawn.Kind = GloamStanding::KindOf(Part.Which);
				Spawn.Floor = Mode->GetFloorInfo().Floor;
				Spawn.HealthScale = War.Grit[s];
				Spawn.War = s + 1;
				Spawn.Location = Mode->ClampToFloor(Heart[s], Heart[s] + FMath::VRand().GetSafeNormal2D(UE_SMALL_NUMBER, Beside) * 170.0);
				Mode->SpawnFoe(Spawn);
			}
		}
	}
	Middle = (Heart[0] + Heart[1]) * 0.5;
	BeginWar(*Mode);
	return true;
}

FString UGloamPowers::Report() const
{
	static const TCHAR* const Names[] = { TEXT("none"), TEXT("waiting"), TEXT("fight"), TEXT("over") };
	int32 Peace = 0;
	int32 Passed = 0;
	for (const FGuest& Guest : Guests)
	{
		Peace += Guest.Foe.IsValid() && Guest.Foe->IsUp() ? 1 : 0;
		Passed += Guest.bPassed ? 1 : 0;
	}
	return FString::Printf(TEXT("war: %s, %d fighters, %.1f s, longest idle %.1f s; at peace %d, passed %d; trader %s; last war: %s"), Names[static_cast<int32>(Phase)], Fighters.Num(), WarClock, WorstIdle,
		Peace, Passed, Trader < EPower::Count ? *GloamStanding::Id(Trader).ToString() : TEXT("none"), Last.IsEmpty() ? TEXT("none") : *Last);
}

#undef LOCTEXT_NAMESPACE
