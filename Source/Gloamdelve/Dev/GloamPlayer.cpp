// A player that plays by itself, for proof and for balance. -GloamPlayer=<class|all>, or Gloam.Player in the console.
//
// It makes a hero for this session only, who is never saved, and plays him with a virtual pad through the same buttons and pages as a
// person: it finds its way over the floor, fights (Dev/GloamPlayerHead), picks up, wears, spends, opens, talks, takes the hatch,
// beats bosses, goes home and comes back, dies and goes on (pages: Dev/GloamPlayerPages). What it touches directly is little and
// always written down: making the hero, and the help when it is stuck.
//
// One table for each run, Saved/Player/<time>.csv: a line for every floor, a line for each class at the end, and a line with place and
// seed for all that went wrong. Tools/player.ps1 plays the classes one after the other and sums the tables up.
//
// It is an object of its own beside the world, ticked by the engine's core ticker, because it has to go on while a page holds the
// game. No reflected class, and nothing of it in a shipped game.
#include "Rules/GloamReach.h"
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Dev/GloamPlayerHead.h"
#include "Dev/GloamPlayerPages.h"
#include "Foes/GloamDummy.h"
#include "Foes/GloamSides.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamTradeHands.h"
#include "Rules/GloamPaths.h"
#include "World/GloamDoors.h"
#include "World/GloamFishing.h"
#include "World/GloamLevelLinks.h"
#include "World/GloamPickup.h"
#include "World/GloamUsable.h"
#include "World/GloamWaters.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "Internationalization/Text.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "UnrealClient.h"

namespace GloamPlayerLocal
{
	using namespace GloamPlayerRules;

	constexpr double SeesAwake = 1500.0;
	constexpr double SeesAsleep = 950.0;                // nearer than that it begins the fight itself
	constexpr double SeesLoose = 1100.0;                // filings and the like that lie about
	constexpr float HurryAfter = 540.f;                 // seconds on one floor: from then on only the way down counts
	constexpr float EnoughSeen = 0.9f;                  // share of the floor; the rest is not worth the way
	constexpr float LoadMost = 150.f;                   // on the wall
	constexpr float HomeMost = 150.f;
	constexpr int32 WallAfter = 8;                      // deaths on one floor: written down
	constexpr int32 WallEnds = 16;                      // so many tell nothing new any more: on to the next class
	constexpr int32 MostNotes = 60;                     // different troubles from the log in one run

	template <typename T> FString NameOf(T Value) { const UEnum* Names = StaticEnum<T>(); return Names ? Names->GetNameStringByValue(static_cast<int64>(Value)) : FString(); }
	FString Num(double Value, int32 Digits = 1) { return FString::Printf(TEXT("%.*f"), Digits, Value); }
	FVector2D Flat(const FVector& At) { return FVector2D(At.X, At.Y); }
	FVector Way(const FVector2D& On) { return FVector(On.X, On.Y, 0.0); }
	bool IsNear(EGloamHeroClass Class)
	{
		return GloamReach::Parent(Class) == EGloamHeroClass::Bellwarden || GloamReach::Parent(Class) == EGloamHeroClass::Wickblade ||
			Class == EGloamHeroClass::Ashsmith || Class == EGloamHeroClass::Stormrunner;
	}

	// Numbers tell what most skills are good for. Guards, leaps and what is set up are named, since no number says so.
	GloamPlayerHead::EUse UseOf(EGloamSpell Spell, const FGloamSpellNumbers& Numbers)
	{
		using GloamPlayerHead::EUse;
		switch (Spell)
		{
		case EGloamSpell::LensWard: case EGloamSpell::BrassGuard: case EGloamSpell::SmokeLamp: return EUse::Guard;
		case EGloamSpell::BreakerCharge: case EGloamSpell::FlickerStep: case EGloamSpell::HeelTurn: return EUse::Leap;
		case EGloamSpell::StillPool: case EGloamSpell::LittleOrrery: case EGloamSpell::HoundCall: case EGloamSpell::SpitterTurret: case EGloamSpell::ClockworkMice:
		case EGloamSpell::CoilPost: case EGloamSpell::Overwind: case EGloamSpell::WalkingEngine: case EGloamSpell::GreatOrrery: case EGloamSpell::GullFlock: return EUse::Lasting;
		default: return Numbers.Radius >= 180.f || Numbers.Count >= 4 ? EUse::Crowd : EUse::Single;
		}
	}

	// Hears every line of the log, from whatever thread, and keeps the bad ones.
	class FEar : public FOutputDevice
	{
	public:
		struct FLine { FString Text; bool bError = false; };
		virtual bool CanBeUsedOnAnyThread() const override { return true; }
		virtual bool CanBeUsedOnMultipleThreads() const override { return true; }
		virtual void Serialize(const TCHAR* Text, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			const ELogVerbosity::Type Level = static_cast<ELogVerbosity::Type>(Verbosity & ELogVerbosity::VerbosityMask);
			static const FName Ours(TEXT("LogGloam"));
			const bool bError = Level == ELogVerbosity::Error || Level == ELogVerbosity::Fatal;
			if (Level == ELogVerbosity::NoLogging || !(bError || (Level == ELogVerbosity::Warning && Category == Ours))) { return; }
			const FString Line(Text);
			if (Line.StartsWith(TEXT("PLAYER")) || Line.Contains(TEXT("[Callstack]")) || Line.Contains(TEXT("=== Handled ensure")) || Line.TrimStartAndEnd().IsEmpty() || Line.StartsWith(TEXT("Stack:"))) { return; }
			FScopeLock Lock(&Door);
			if (Heard.Num() < 500) { Heard.Add({ Category.ToString() + TEXT(": ") + Line, bError }); }
		}
		TArray<FLine> Take() { FScopeLock Lock(&Door); return MoveTemp(Heard); }
	private:
		FCriticalSection Door;
		TArray<FLine> Heard;
	};

	enum class EDo : uint8 { None, Use, Loot, Foe, Explore, Boss, Hatch, Home, Bell };
	const TCHAR* Word(EDo What)
	{
		static const TCHAR* const All[] = { TEXT("nothing"), TEXT("use"), TEXT("pick up"), TEXT("foe"), TEXT("explore"), TEXT("boss"), TEXT("hatch"), TEXT("home bell"), TEXT("diving bell") };
		return All[static_cast<int32>(What)];
	}

	struct FGoal
	{
		EDo Do = EDo::None;
		FVector At = FVector::ZeroVector;
		TWeakObjectPtr<AActor> Thing;
		FString Key;
		float Age = 0.f;
		float Most = 20.f;                              // seconds until it is given up for a while
		float Near = 0.f;                               // seconds that it has stood before it
		float Wait = 0.f;                               // after a press
		int32 Presses = 0;
	};

	class FPlayer
	{
	public:
		static FPlayer& Get() { static FPlayer One; return One; }
		void Listen();                                  // once, when the engine is ready
		bool Begin(const FPlan& InPlan, bool bInExits);
		void End(const TCHAR* Why);
		bool IsOn() const { return Stage != EStage::Off; }

	private:
		enum class EStage : uint8 { Off, First, Play, Between };

		bool Tick(float);
		void NextClass(UWorld& World);
		void EndClass(UWorld* World, const FString& Why);
		void Outfit(UGloamHero& Hero, int32 Floor) const;
		void Pace(UWorld* World, float Wanted);

		void FloorBegins(AGloamGameMode& Mode, const UGloamHero& Hero);
		void FloorEnds(const TCHAR* How);
		void Listeners(AGloamGameMode& Mode, AGloamWizard& Wizard);
		void Count(const UGloamHero& Hero);
		void Errors();
		void StandsStill(float Real, const TCHAR* Why);

		void Play(AGloamGameMode& Mode, AGloamWizard& Wizard, UGloamHero& Hero, float DeltaTime);
		void Work(UGloamTradeHands& Hands, float DeltaTime);
		void See(AGloamGameMode& Mode, AGloamWizard& Wizard, const UGloamHero& Hero);
		bool Fight(AGloamGameMode& Mode, AGloamWizard& Wizard, float DeltaTime);
		void Choose(AGloamGameMode& Mode, AGloamWizard& Wizard);
		void Follow(AGloamGameMode& Mode, AGloamWizard& Wizard, float DeltaTime);
		void Walk(AGloamGameMode& Mode, AGloamWizard& Wizard, const FVector& Direction, float DeltaTime);
		void Help(EHelp How, AGloamGameMode& Mode, AGloamWizard& Wizard);
		void Press(AGloamWizard& Wizard);
		FVector WayTo(const AGloamWizard& Wizard, const FVector& Goal, float DeltaTime);
		void CellWay(const AGloamWizard& Wizard, const FVector& Here, const FVector& To);
		void Drop(bool bShun, float Seconds = 60.f);
		bool IsShunned(const FString& Key) const { const double* Until = Shunned.Find(Key); return Until && *Until > Clock; }
		static FString VerbOf(const AGloamUsable& Thing);
		bool IsLink(const FVector& At) const;

		FString Place() const;
		void Write(const TCHAR* What, const FTally* Its, const TCHAR* How, const FString& Note);
		void Trouble(const TCHAR* What, const FString& Note);

		// ---- The run
		FPlan Plan;
		EStage Stage = EStage::Off;
		bool bExits = false;
		bool bKnowsTheEnd = false;
		FTSTicker::FDelegateHandle Ticks;
		int32 At = 0;                                   // in Plan.Classes
		FString File;
		FEar Ear;
		TMap<FString, int32> Kinds;                     // trouble from the log, by kind
		FGloamPlayerPad Pad;
		FGloamPlayerPages Pages;
		FGloamPlayerWish Wish;
		GloamPlayerHead::FHead Head;
		FRandomStream Dice;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<UWorld> Paced;
		float Given = 1.f;                              // our share of the time of the world
		double Began = 0.0;
		double Entered = 0.0;
		int32 GuardWas = 1;

		// ---- One class
		FTally Total;
		int32 FloorsBegun = 0;
		int32 HomeTrips = 0;
		int32 LastLevel = 0;
		TSet<FGuid> Owned;
		TMap<int32, int32> DeathsOn;

		// ---- One floor
		FTally Now;
		bool bOnFloor = false;
		bool bFell = false;
		int32 Floor = 0;
		int32 Seed = 0;
		EGloamBiome Region = EGloamBiome::DrownedHalls;
		bool bHome = false;
		double Clock = 0.0;                             // seconds of play since the class began; stands still while a page is open
		double WorldThen = 0.0;
		float Unready = 0.f;
		float Fallen = 0.f;
		float Still = 0.f;                              // on the wall: no page is open, and yet nothing moves
		float SinceHarm = 99.f;
		float SinceFoe = 99.f;
		FWatch Watch;
		FNearer Nearer;
		int32 SeenCells = 0;
		int32 OpenCells = 0;
		int32 Level = -1;
		FGoal Goal;
		TArray<FString> LastGoals;                          // the last goals, for the line that says where it stuck
		int32 Pictures = 0;
		bool bMeshWay = true;                               // the last way asked for: whole on the mesh, or over so many cells
		int32 CellSteps = INDEX_NONE;
		float Fishes = 0.f;
		float Chooses = 0.f;
		float Counts = 0.f;
		TMap<FString, double> Shunned;
		TMap<FString, int32> Used;
		int32 UsedHere = 0;
		TArray<TWeakObjectPtr<AGloamLevelLink>> Links;

		// ---- The body
		TArray<FVector> Path;
		FVector PathGoal = FVector::ZeroVector;
		float PathAge = 99.f;
		FVector LastAt = FVector::ZeroVector;
		float Blocked = 0.f;
		float Wander = 0.f;
		FVector WanderWay = FVector::ZeroVector;
		float Swings = 0.f;                             // hits at what is in the way
		float PressRest = 0.f;

		// ---- The fight
		GloamPlayerHead::FView View;
		uint32 HeldBefore = 0;
		uint32 Target = 0;
		float OnTarget = 0.f;
		float NoHarm = 0.f;
		TWeakObjectPtr<AGloamWizard> Heard;
		FDelegateHandle HeroHurt;
		FDelegateHandle HeroFell;
		void Deaf();                                    // listens to nobody any more
		struct FKnownFoe { double First = -1.0; FDelegateHandle Hurt; FDelegateHandle Fell; };
		TMap<TWeakObjectPtr<AGloamCreature>, FKnownFoe> Foes;

		// ---- Hands that hold on to something, and a lock
		bool bWorks = false;
		float Dial = 0.f;
		float DialWay = 1.f;
		float BestHum = 0.f;
		float LetGo = 0.f;
	};
}

// ---------------------------------------------------------------- On and off

namespace GloamPlayerLocal
{
void FPlayer::Listen()
{
	FString Why;
	FPlan Asked;
	const bool bAsked = ReadPlan(FCommandLine::Get(), Asked, Why);
	if (bAsked) { Begin(Asked, true); }
	else if (!Why.IsEmpty()) { UE_LOG(LogGloam, Error, TEXT("PLAYER does not begin: %s"), *Why); }
}

bool FPlayer::Begin(const FPlan& InPlan, bool bInExits)
{
	if (IsOn() || InPlan.Classes.Num() == 0) { return false; }
	Plan = InPlan;
	bExits = bInExits;
	At = 0;
	Stage = EStage::First;
	Entered = Began = FPlatformTime::Seconds();
	Kinds.Reset();
	const FString Folder = Plan.Folder.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("Player") : Plan.Folder;
	File = FPaths::ConvertRelativePathToFull(Folder / FString::Printf(TEXT("%s_%s_%d.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")),
		Plan.Classes.Num() == 1 ? *NameOf(Plan.Classes[0]) : TEXT("all"), Plan.From));
	if (!FFileHelper::SaveStringToFile(Row(Heads()) + LINE_TERMINATOR, *File)) { UE_LOG(LogGloam, Error, TEXT("PLAYER cannot write %s"), *File); }
	UE_LOG(LogGloam, Log, TEXT("PLAYER begins: %d classes, from floor %d, %d floors or %.0f minutes each, speed %.1f, skill %d, table %s"), Plan.Classes.Num(), Plan.From, Plan.Floors,
		Plan.Minutes, Plan.Speed, static_cast<int32>(Plan.Skill), *File);
	// The window may be off screen and is never active: without this the pad would be thrown away, and the game would pause.
	if (FSlateApplication::IsInitialized()) { FSlateApplication::Get().SetHandleDeviceInputWhenApplicationNotActive(true); }
	if (IConsoleVariable* Guard = IConsoleManager::Get().FindConsoleVariable(TEXT("Gloam.Trial.PadGuard"))) { GuardWas = Guard->GetInt(); Guard->Set(0, ECVF_SetByCode); }
	Pages.Trouble = [this](const FString& Line) { Trouble(TEXT("PAGE"), Line); };
	if (GLog) { GLog->AddOutputDevice(&Ear); }
	FTSTicker::RemoveTicker(Ticks);
	Ticks = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this, &FPlayer::Tick));
	// Whoever closes the window in the middle of it still gets the last floor, and the log does not talk to somebody who has gone.
	if (!bKnowsTheEnd) { bKnowsTheEnd = true; FCoreDelegates::OnEnginePreExit.AddLambda([this]() { if (IsOn()) { bExits = true; End(TEXT("the game was closed")); } }); }
	return true;
}

void FPlayer::End(const TCHAR* Why)
{
	if (!IsOn()) { return; }
	Pad.Calm();
	Pace(World.Get(), 1.f);
	if (bOnFloor) { FloorEnds(TEXT("run ends")); }
	Errors();
	Stage = EStage::Off;                                // the ticker sees it and goes
	if (GLog) { GLog->RemoveOutputDevice(&Ear); }
	Pages.Trouble = nullptr;
	Deaf();
	if (IConsoleVariable* Guard = IConsoleManager::Get().FindConsoleVariable(TEXT("Gloam.Trial.PadGuard"))) { Guard->Set(GuardWas, ECVF_SetByCode); }
	UE_LOG(LogGloam, Log, TEXT("PLAYER ends: %s, table %s"), Why, *File);
	if (bExits) { FPlatformMisc::RequestExitWithStatus(false, 0); }
	else if (AGloamGameMode* Mode = World.IsValid() ? AGloamGameMode::Get(World.Get()) : nullptr) { Mode->ReturnToTitle(); }
}

void FPlayer::Deaf()
{
	if (AGloamWizard* Wizard = Heard.Get()) { Wizard->OnHurt.Remove(HeroHurt); Wizard->OnFallen.Remove(HeroFell); }
	for (const TPair<TWeakObjectPtr<AGloamCreature>, FKnownFoe>& One : Foes)
	{
		if (AGloamCreature* Foe = One.Key.Get()) { Foe->OnHurt.Remove(One.Value.Hurt); Foe->OnFallen.Remove(One.Value.Fell); }
	}
	Foes.Reset();
	Heard.Reset();
}

// Only our own share is taken out and put in: others slow the world for a moment as well.
void FPlayer::Pace(UWorld* Where, float Wanted)
{
	if (Paced.Get() != Where) { Given = 1.f; }
	Paced = Where;
	if (!Where || FMath::IsNearlyEqual(Wanted, Given, 0.02f)) { return; }
	UGameplayStatics::SetGlobalTimeDilation(Where, UGameplayStatics::GetGlobalTimeDilation(Where) / Given * Wanted);
	Given = Wanted;
}

// A hero who begins further down has the level, the points and the plain gear of one who has walked there. The points he spends himself.
void FPlayer::Outfit(UGloamHero& Hero, int32 From) const
{
	FGloamHeroSave Data = Hero.Data();
	Data.HeroSeed = Plan.Seed;
	if (From > 1)
	{
		const int32 Wanted = LevelFor(From);
		Data.AttributePoints += 3 * FMath::Max(Wanted - Data.Level, 0);
		Data.SpellPoints += FMath::Max(Wanted - Data.Level, 0);
		Data.Level = Wanted;
		Data.CurrentFloor = Data.DeepestFloor = From;
		FRandomStream Gear(Plan.Seed * 7919 + From);
		for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
		{
			const EGloamSlot Slot = static_cast<EGloamSlot>(Index);
			const bool bGood = Slot == EGloamSlot::Weapon || Slot == EGloamSlot::Chest;
			FGloamItem Item = GloamRules::RollItem(Gear, FMath::Max(From - 1, 1), bGood ? EGloamRarity::Gilded : EGloamRarity::Etched, Slot, Data.HeroClass);
			Item.bSeen = true;
			if (Item.IsValid()) { Data.Worn.Add(Slot, MoveTemp(Item)); }
		}
	}
	Hero.LoadFrom(Data);
}

void FPlayer::NextClass(UWorld& Where)
{
	UGloamGameInstance* Game = UGloamGameInstance::Get(&Where);
	AGloamGameMode* Mode = AGloamGameMode::Get(&Where);
	const EGloamHeroClass Class = Plan.Classes[At];
	if (!Game || !Mode || !Game->CreateHero(TEXT("Lamplighter"), true, Class) || !Game->GetHero())
	{
		Trouble(TEXT("BROKEN"), TEXT("no hero could be made"));
		End(TEXT("no hero"));
		return;
	}
	Outfit(*Game->GetHero(), Plan.From);
	const int32 Lot = Plan.Seed * 31 + static_cast<int32>(Class);
	Dice.Initialize(Lot);
	Head.Begin(Plan.Skill, Lot);
	Pages.Begin(Lot);
	Pages.NewLevel();
	Pages.Opened = 0;
	Total = Now = FTally();
	Wish = FGloamPlayerWish();
	FloorsBegun = HomeTrips = 0;
	LastLevel = Game->GetHero()->Data().Level;
	bOnFloor = bFell = false;
	Clock = 0.0;
	WorldThen = Where.GetTimeSeconds();
	Unready = Fallen = Still = 0.f;
	DeathsOn.Reset();
	Shunned.Reset();
	Used.Reset();
	Owned.Reset();
	for (const FGloamItem& One : Game->GetHero()->Data().Pack) { if (One.IsValid()) { Owned.Add(One.Id); } }
	Began = FPlatformTime::Seconds();
	Stage = EStage::Play;
	UE_LOG(LogGloam, Log, TEXT("PLAYER is a %s of level %d now"), *NameOf(Class), LastLevel);
	Mode->BeginDelve(Plan.From);
}

void FPlayer::EndClass(UWorld* Where, const FString& Why)
{
	Pad.Calm();
	Pace(Where, 1.f);
	if (bOnFloor) { FloorEnds(TEXT("run ends")); }
	Errors();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(Where);
	const FString Kills = Hero ? FString::Printf(TEXT("%d kills, %d filings, deepest floor %d"), Hero->Data().Kills, Hero->Data().Filings, Hero->Data().DeepestFloor) : FString();
	Write(TEXT("run"), &Total, *Why, FString::Printf(TEXT("%d floors begun, %d trips home, %d pages, saw %d of %d marks, %s"), FloorsBegun, HomeTrips, Pages.Opened, Head.Noticed, Head.Marked, *Kills));
	UE_LOG(LogGloam, Log, TEXT("PLAYER %s is done: %s"), *NameOf(Plan.Classes[At]), *Why);
	if (++At >= Plan.Classes.Num()) { End(TEXT("all classes are done")); return; }
	Stage = EStage::Between;
	Entered = FPlatformTime::Seconds();
}

// ---------------------------------------------------------------- Every frame

bool FPlayer::Tick(float)
{
	if (!IsOn()) { return false; }
	const float Real = static_cast<float>(FApp::GetDeltaTime());
	UWorld* Where = nullptr;
	if (!GEngine) { return true; }
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if ((Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) && Context.World()) { Where = Context.World(); break; }
	}
	World = Where;
	Pad.Observe(Where);
	AGloamGameMode* Mode = Where ? AGloamGameMode::Get(Where) : nullptr;
	UGloamUi* Ui = Where ? UGloamUi::Get(Where) : nullptr;
	if (!Mode || !Ui)
	{
		if (FPlatformTime::Seconds() - Entered > LoadMost && Stage == EStage::First) { Trouble(TEXT("BROKEN"), TEXT("the game never came to its first page")); End(TEXT("no game")); return false; }
		return true;
	}
	Errors();

	if (Stage == EStage::First || Stage == EStage::Between)
	{
		// The first page of the game has to stand there for a moment; between two classes the floor has to be whole.
		const bool bMay = Stage == EStage::Between ? Mode->IsFloorReady() || Ui->GetScreen() != EGloamScreen::None : Ui->GetScreen() != EGloamScreen::None || Mode->IsFloorReady();
		if (bMay && FPlatformTime::Seconds() - Entered > 2.0) { NextClass(*Where); }
		else if (FPlatformTime::Seconds() - Entered > LoadMost) { Trouble(TEXT("BROKEN"), TEXT("neither a page nor a floor to begin from")); End(TEXT("no beginning")); }
		return IsOn();
	}

	const UGloamHero* Known = UGloamGameInstance::HeroOf(Where);
	const float Minutes = static_cast<float>(FPlatformTime::Seconds() - Began) / 60.f;
	if (!Known || Ui->GetScreen() == EGloamScreen::Title) { Trouble(TEXT("BROKEN"), TEXT("the game went back to its title")); EndClass(Where, TEXT("title")); return IsOn(); }
	if (Minutes > Plan.Minutes) { EndClass(Where, TEXT("time is up")); return IsOn(); }

	const double WorldNow = Where->GetTimeSeconds();
	const float DeltaTime = static_cast<float>(FMath::Clamp(WorldNow - WorldThen, 0.0, 0.5));
	WorldThen = WorldNow;

	if (!Mode->IsFloorReady())
	{
		if (bOnFloor) { FloorEnds(bFell ? TEXT("died") : TEXT("done")); }
		if (Unready <= 0.f) { Pad.Calm(); Pages.Forget(); Pace(Where, 1.f); }
		Unready += Real;
		Pad.Step(Real);
		if (Unready > LoadMost) { Trouble(TEXT("LOAD"), FString::Printf(TEXT("no floor after %.0f s"), Unready)); EndClass(Where, TEXT("a floor did not load")); }
		return IsOn();
	}
	UGloamHero* Hero = UGloamGameInstance::HeroOf(Where);
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (bOnFloor && (Info.Seed != Seed || Info.Floor != Floor || Info.IsMooring() != bHome)) { FloorEnds(TEXT("done")); }
	if (!bOnFloor)
	{
		// Up at the harbor there are errands first; whoever has done enough floors is done when he comes down again.
		if (Plan.Floors > 0 && !Info.IsMooring() && Hero->Data().CurrentFloor - Plan.From >= Plan.Floors) { EndClass(Where, TEXT("done")); return IsOn(); }
		FloorBegins(*Mode, *Hero);
	}
	Unready = 0.f;
	if (Hero->Data().Level != LastLevel) { LastLevel = Hero->Data().Level; Pages.NewLevel(); Watch.Moved(); }

	AGloamWizard* Wizard = AGloamWizard::Find(Where);
	if (!Wizard) { Pad.Step(Real); StandsStill(Real, TEXT("there is no hero on the floor")); return true; }
	Listeners(*Mode, *Wizard);

	if (Ui->GetScreen() != EGloamScreen::None)
	{
		HeldBefore = 0;
		Still = 0.f;
		Pages.Step(*Where, *Ui, Pad, Wish, Real);
		Pad.Step(Real);
		if (Ui->GetScreen() == EGloamScreen::None) { Watch.Moved(); }
		return true;
	}
	Pages.Forget();
	if (!Wizard->IsUp())
	{
		// The page of the fallen opens after a moment.
		Pad.Calm();
		Pad.Step(Real);
		Fallen += Real;
		if (Fallen > 20.f) { Trouble(TEXT("PAGE"), TEXT("the hero fell and no page came")); Fallen = 0.f; Mode->RetryFloor(); }
		return true;
	}
	Fallen = 0.f;
	bFell = false;                                      // somebody has set him on his feet again
	if (DeathsOn.FindRef(Floor) >= WallEnds) { EndClass(Where, TEXT("a wall")); return IsOn(); }
	if (Ui->IsPlayBlocked()) { Pad.Step(Real); StandsStill(Real, TEXT("play is held, and no page is open")); return true; }
	if (DeltaTime <= 0.f) { Pad.Step(Real); StandsStill(Real, TEXT("the world stands still, and no page is open")); return true; }
	Still = 0.f;

	Pace(Where, SpeedFor(Plan.Speed, Real));
	Clock += DeltaTime;
	Now.Seconds += DeltaTime;
	Total.Seconds += DeltaTime;
	if (Now.Seconds > 1.5f) { Now.Frames.Add(Real); Total.Frames.Add(Real); }        // the first frames of a floor belong to loading
	Play(*Mode, *Wizard, *Hero, DeltaTime);
	// Buttons in play are held for a time of the world, so that a press is as long for the rules as it always was.
	Pad.Step(FMath::Max(DeltaTime, UE_KINDA_SMALL_NUMBER));
	return true;
}

// ---------------------------------------------------------------- What is counted

void FPlayer::FloorBegins(AGloamGameMode& Mode, const UGloamHero& Hero)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	bOnFloor = true;
	bFell = false;
	const bool bStays = bHome && Info.IsMooring();              // the boat to the practice raft and back: still the same visit
	bHome = Info.IsMooring();
	const bool bNew = Info.Floor != Floor;
	Floor = Info.Floor;
	Seed = Info.Seed;
	Region = Info.Biome;
	Now = FTally();
	FloorsBegun += bHome ? 0 : 1;
	HomeTrips += bHome && !bStays ? 1 : 0;
	// On a barge or a course that falls away there are stretches with nothing to do but to ride along.
	Watch.Begin(Info.Below.HasOwnPlan() ? StuckAfter * 3.f : StuckAfter);
	Nearer.Clear();
	Goal = FGoal();
	LastGoals.Reset();
	Chooses = Counts = 0.f;
	Shunned.Reset();
	if ((bNew || bHome) && !bStays) { Used.Reset(); }
	UsedHere = 0;
	SeenCells = 0;
	OpenCells = 0;
	for (int32 Index = 0; Index < Info.Cells.Num(); ++Index) { OpenCells += Info.Cells[Index] == EGloamCell::Room || Info.Cells[Index] == EGloamCell::Passage ? 1 : 0; }
	Level = -1;
	PathAge = 99.f;
	Blocked = Wander = Swings = PressRest = 0.f;
	SinceHarm = SinceFoe = 99.f;
	Head.Calm();
	HeldBefore = 0;
	Target = 0;
	Links.Reset();
	for (TActorIterator<AGloamLevelLink> It(Mode.GetWorld()); It; ++It) { Links.Add(*It); }
	Count(Hero);
	for (int32& One : Now.Found) { One = 0; }           // what a hero brings along was not found here
	UE_LOG(LogGloam, Log, TEXT("PLAYER floor %d, seed %d, %s%s, level %d"), Floor, Seed, *NameOf(Region), bHome ? TEXT(", at home") : Info.bBossFloor ? TEXT(", a boss") : TEXT(""), Hero.Data().Level);
}

void FPlayer::FloorEnds(const TCHAR* How)
{
	if (!bOnFloor) { return; }
	bOnFloor = false;
	Total.Stuck += Now.Stuck;
	Write(bHome ? TEXT("home") : TEXT("floor"), &Now, How, FString());
	Pad.Calm();
}

// Whoever stands on the floor is listened to: harm done and taken, and how long a foe lives from the first blow on.
void FPlayer::Listeners(AGloamGameMode& Mode, AGloamWizard& Wizard)
{
	if (Heard.Get() != &Wizard)
	{
		if (AGloamWizard* Before = Heard.Get()) { Before->OnHurt.Remove(HeroHurt); Before->OnFallen.Remove(HeroFell); }
		Heard = &Wizard;
		HeroHurt = Wizard.OnHurt.AddLambda([this](AGloamCreature* Who, float Amount, const FGloamHit& Hit)
		{
			if (!IsOn() || Amount <= 0.f || !Who) { return; }
			const float Share = Amount / FMath::Max(Who->GetMaxHealth(), 1.f);
			for (FTally* Its : { &Now, &Total }) { Its->Blows += Hit.bStatus ? 1 : 0; Its->Lost += Share; }      // a tick of fire is no blow
		});
		HeroFell = Wizard.OnFallen.AddLambda([this](AGloamCreature*, AActor* Causer)
		{
			if (!IsOn()) { return; }
			bFell = true;
			++Now.Deaths;
			++Total.Deaths;
			const AGloamFoe* Foe = ::Cast<AGloamFoe>(Causer);
			const int32 Times = ++DeathsOn.FindOrAdd(Floor);
			Trouble(TEXT("death"), FString::Printf(TEXT("by %s"), Foe ? *NameOf(Foe->GetKind()) : TEXT("the floor itself")));
			if (Times == WallAfter) { Trouble(TEXT("WALL"), FString::Printf(TEXT("%d deaths on this floor"), Times)); }
			Wish.bScar = Total.Deaths == 3;
		});
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foes.Contains(Foe)) { continue; }
		const FDelegateHandle Hurt = Foe->OnHurt.AddLambda([this](AGloamCreature* Who, float Amount, const FGloamHit&)
		{
			if (!IsOn() || Amount <= 0.f) { return; }
			Now.Damage += Amount;
			Total.Damage += Amount;
			SinceHarm = 0.f;
			NoHarm = 0.f;
			Watch.Moved();
			if (FKnownFoe* Its = Foes.Find(Who); Its && Its->First < 0.0) { Its->First = Clock; }
		});
		const FDelegateHandle Fell = Foe->OnFallen.AddLambda([this](AGloamCreature* Who, AActor*)
		{
			const FKnownFoe* Its = Foes.Find(Who);
			if (!IsOn() || !Its) { return; }
			for (FTally* Sum : { &Now, &Total })
			{
				++Sum->Foes;
				if (Its->First >= 0.0) { ++Sum->LivesTimed; Sum->LivesSum += static_cast<float>(Clock - Its->First); }
			}
		});
		Foes.Add(Foe, { -1.0, Hurt, Fell });
	}
}

void FPlayer::Count(const UGloamHero& Hero)
{
	for (const FGloamItem& Item : Hero.Data().Pack)
	{
		if (!Item.IsValid() || Owned.Contains(Item.Id)) { continue; }
		Owned.Add(Item.Id);
		const int32 Index = FMath::Clamp(static_cast<int32>(Item.Rarity), 0, GloamCount<EGloamRarity>() - 1);
		++Now.Found[Index];
		++Total.Found[Index];
		Watch.Moved();
	}
	for (auto It = Foes.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } }
}

void FPlayer::Errors()
{
	for (const FEar::FLine& One : Ear.Take())
	{
		int32& Times = Kinds.FindOrAdd(Kind(One.Text));
		if (++Times == 1 && Kinds.Num() <= MostNotes) { Trouble(One.bError ? TEXT("ERROR") : TEXT("warning"), One.Text.Left(400)); }
		else if (Times == 100) { Trouble(One.bError ? TEXT("ERROR") : TEXT("warning"), TEXT("a hundred times: ") + One.Text.Left(300)); }
	}
}

// The watch counts seconds of play, so it does not see when there are none. A person would press something after a while.
void FPlayer::StandsStill(float Real, const TCHAR* Why)
{
	const float Before = Still;
	Still += Real;
	if (Before < StuckAfter && Still >= StuckAfter)
	{
		++Now.Stuck;
		Trouble(TEXT("STUCK"), FString::Printf(TEXT("%s, for %.0f s now"), Why, Still));
	}
	if (Still >= StuckAfter && FMath::FloorToInt32(Before / 5.f) != FMath::FloorToInt32(Still / 5.f))
	{
		Pad.Calm();
		Pad.Tap(FMath::FloorToInt32(Still / 5.f) % 2 == 0 ? EKeys::Gamepad_FaceButton_Bottom : EKeys::Gamepad_FaceButton_Right);
	}
}

FString FPlayer::Place() const
{
	const AGloamWizard* Wizard = World.IsValid() ? AGloamWizard::Find(World.Get()) : nullptr;
	const AGloamGameMode* Mode = World.IsValid() ? AGloamGameMode::Get(World.Get()) : nullptr;
	if (!Wizard || !Mode) { return FString(); }
	const FVector Here = Wizard->GetActorLocation();
	const FIntPoint Cell = Mode->GetFloorInfo().WorldToCell(Here);
	return FString::Printf(TEXT("cell %d %d at %.0f %.0f%s"), Cell.X, Cell.Y, Here.X, Here.Y, Level > 0 ? *FString::Printf(TEXT(" level %d"), Level) : TEXT(""));
}

void FPlayer::Write(const TCHAR* What, const FTally* Its, const TCHAR* How, const FString& Note)
{
	const UGloamHero* Hero = World.IsValid() ? UGloamGameInstance::HeroOf(World.Get()) : nullptr;
	const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();
	TArray<FString> Cells = { What, Plan.Classes.IsValidIndex(At) ? NameOf(Plan.Classes[At]) : FString(), Num((FPlatformTime::Seconds() - Began) / 60.0), FString::FromInt(Floor), FString::FromInt(Seed),
		NameOf(Region), Its ? FString() : Place(), Num(Its ? Its->Seconds : Now.Seconds, 0), How };
	if (Its)
	{
		Cells.Append({ FString::FromInt(Its->Deaths), FString::FromInt(Its->Blows), Num(Its->Lost, 2), FString::FromInt(Its->Tonics), Num(Its->PerSecond()), FString::FromInt(Its->Foes), Num(Its->FoeLife(), 2) });
	}
	else { Cells.AddDefaulted(7); }
	Cells.Add(Hero ? FString::FromInt(Hero->Data().Level) : FString());
	if (Its)
	{
		Cells.Append({ FString::FromInt(Its->Items()), Its->Best(), Its->FoundLine(), Num(OpenCells > 0 ? static_cast<double>(SeenCells) / OpenCells : 0.0, 2), Num(Its->Frames.Average()), Num(Its->Frames.Slow()), Num(Its->Frames.Worst()) });
	}
	else { Cells.AddDefaulted(7); }
	Cells.Append({ Num(Memory.UsedPhysical / 1048576.0, 0), Num(Memory.UsedVirtual / 1048576.0, 0), Its ? FString::FromInt(Its->Stuck) : FString(), Note });
	checkSlow(Cells.Num() == Heads().Num());
	// Each line at once: what a crash leaves behind is as good as the rest.
	FFileHelper::SaveStringToFile(Row(Cells) + LINE_TERMINATOR, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

void FPlayer::Trouble(const TCHAR* What, const FString& Note)
{
	Write(What, nullptr, TEXT(""), Note);
	UE_LOG(LogGloam, Warning, TEXT("PLAYER %s, floor %d seed %d, %s: %s"), What, Floor, Seed, *Place(), *Note);
	// What it looked like, beside the table. Not for each of a flood.
	if (Pictures < 24 && !FCString::Stricmp(What, TEXT("STUCK")) && !FScreenshotRequest::IsScreenshotRequested())
	{
		FScreenshotRequest::RequestScreenshot(FPaths::GetPath(File) / FPaths::GetBaseFilename(File) + FString::Printf(TEXT("_stuck%d_floor%d.png"), ++Pictures, Floor), true, false);
	}
}

// ---------------------------------------------------------------- One frame of play

void FPlayer::Play(AGloamGameMode& Mode, AGloamWizard& Wizard, UGloamHero& Hero, float DeltaTime)
{
	SinceHarm += DeltaTime;
	PathAge += DeltaTime;
	PressRest -= DeltaTime;
	if (Fishes >= 0.f || (Fishes += DeltaTime) >= 0.f)
	{
		// It gives a hole in the raft or the ice a moment, then says that it is enough. Else it would stand there for good.
		bool bFishes = false;
		for (TActorIterator<AGloamFishingHole> It(Mode.GetWorld()); It; ++It) { bFishes |= It->IsFishing(); }
		Fishes = bFishes ? Fishes + DeltaTime : -0.5f;
		if (Fishes > 4.f) { Fishes = 3.f; Pad.Calm(); Pad.Tap(EKeys::Gamepad_FaceButton_Right); }
	}
	if (SinceHarm < 3.f) { Now.FightSeconds += DeltaTime; Total.FightSeconds += DeltaTime; }
	if ((Counts -= DeltaTime) <= 0.f)
	{
		Counts = 0.5f;
		Count(Hero);
		int32 Seen = 0;
		const FGloamFloorInfo& Info = Mode.GetFloorInfo();
		for (int32 Index = 0; Index < Info.Seen.Num() && Index < Info.Cells.Num(); ++Index)
		{
			Seen += Info.Seen[Index] && (Info.Cells[Index] == EGloamCell::Room || Info.Cells[Index] == EGloamCell::Passage) ? 1 : 0;
		}
		if (Seen > SeenCells) { Watch.Moved(); }
		SeenCells = Seen;
	}

	AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(&Mode);
	if (Levels)
	{
		if (Levels->HeroLevel() != Level) { Level = Levels->HeroLevel(); PathAge = 99.f; Watch.Moved(); }
		if (Levels->IsGoing()) { Pad.Calm(); return; }
	}
	if (UGloamTradeHands* Hands = UGloamTradeHands::Get(&Mode); Hands && Hands->IsWorking()) { bWorks = true; Work(*Hands, DeltaTime); return; }
	if (bWorks) { bWorks = false; Dial = LetGo = BestHum = 0.f; Pad.Calm(); }

	const FVector Here = Wizard.GetActorLocation();
	const EHelp How = Watch.Step(DeltaTime);
	if (How != EHelp::None) { Help(How, Mode, Wizard); LastAt = Here; return; }

	See(Mode, Wizard, Hero);
	if (Fight(Mode, Wizard, DeltaTime)) { SinceFoe = 0.f; Goal.Age = 0.f; LastAt = Here; return; }
	SinceFoe += DeltaTime;
	if (Wander > 0.f)
	{
		Wander -= DeltaTime;
		Pad.Stick(true, WanderWay);
		LastAt = Here;
		return;
	}

	// Between two fights: what a person does with the pages.
	if (SinceFoe > 1.5f && Goal.Wait <= 0.f && !Pad.IsTapping() && PressRest <= 0.f)
	{
		const FGloamPlayerPages::FNeed Need = Pages.NeedOf(Hero);
		if (Need.Screen != EGloamScreen::None) { Pad.Calm(); Pad.Tap(Need.Key); PressRest = 1.2f; return; }
		// Once up by the pause page as well, not only by the bell a boss leaves behind.
		if (HomeTrips == 0 && FloorsBegun >= 2 && !bHome && !Mode.GetFloorInfo().bBossFloor && !Mode.GetFloorInfo().Below.HasOwnPlan() && Now.Seconds > 20.f && Now.Seconds < 60.f && Wizard.MayCallHome())
		{
			Wish.bHome = true;
			Pad.Calm();
			Pad.Tap(EKeys::Gamepad_Special_Right);
			PressRest = 3.f;
			return;
		}
	}
	if ((Chooses -= DeltaTime) <= 0.f || Goal.Do == EDo::None) { Chooses = 0.5f; Choose(Mode, Wizard); }
	Follow(Mode, Wizard, DeltaTime);
	LastAt = Here;
}

// Hands that hold on to something: the button stays down. In a lock the stick goes slowly round until the hum is strongest.
void FPlayer::Work(UGloamTradeHands& Hands, float DeltaTime)
{
	Pad.Stick(true, FVector::ZeroVector);
	Pad.Hold(EKeys::Gamepad_FaceButton_Bottom, true);
	Watch.Moved();
	if (!Hands.GetWork().bLock) { return; }
	if (LetGo > 0.f)
	{
		LetGo -= DeltaTime;
		Pad.RawStick(false, FVector2D::ZeroVector);
		BestHum = 0.f;
		return;
	}
	const GloamLockFeel::FPick& Pick = Hands.GetPick();
	const int32 Catch = FMath::Clamp(Pick.Done(), 0, GloamLockFeel::MostCatches - 1);
	const float Hum = Pick.Hum();
	if (Dial == 0.f) { Dial = Dice.FRandRange(1.f, 360.f); DialWay = 1.f; }
	if (Pick.IsTurned() && Hum >= GloamLockFeel::HumAt(GloamLockFeel::Width[Catch] * 0.5f, Catch)) { LetGo = 0.3f; Pad.RawStick(false, FVector2D::ZeroVector); return; }
	if (Hum < BestHum - 0.12f) { DialWay = -DialWay; BestHum = Hum; }          // it grew weaker: back again
	BestHum = FMath::Max(BestHum, Hum);
	Dial += DialWay * (Hum > 0.55f ? 45.f : 110.f) * DeltaTime;
	const float Angle = FMath::DegreesToRadians(Dial);
	Pad.RawStick(false, FVector2D(FMath::Sin(Angle), FMath::Cos(Angle)));
}

// ---------------------------------------------------------------- Seeing and fighting

void FPlayer::See(AGloamGameMode& Mode, AGloamWizard& Wizard, const UGloamHero& Hero)
{
	using namespace GloamPlayerHead;
	const UWorld* Where = Mode.GetWorld();
	const FVector Here = Wizard.GetActorLocation();
	const EGloamHeroClass Class = Wizard.HeroClass();
	const AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(&Mode);
	View.Me = Flat(Here);
	View.Health = Wizard.HealthFraction();
	View.Tonics = Wizard.GetTonics();
	View.bDodgeReady = Wizard.DodgeFraction() <= 0.f;
	View.Pace = GloamRules::Class(Class).MoveSpeed;
	View.Keeps = IsNear(Class) ? 50.f : Class == EGloamHeroClass::Clockwright ? 480.f : 600.f;
	View.BasicReach = IsNear(Class) ? 160.f : 800.f;
	View.ChangeLine = ChangeLineFor(Target, View.Keeps, NoHarm);
	const TWeakObjectPtr<AGloamGameMode> Ground = &Mode;
	View.Free = [Ground](const FVector2D& Spot) { return !Ground.IsValid() || Ground->IsWalkable(Way(Spot)); };

	View.Foes.Reset();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBuried() || Foe->IsEntering() || !Foe->MayBeLocked() || Foe->KeepsToItself() || Foe->IsUnaware() || !GloamSides::IsFoe(Foe)) { continue; }
		if (Foe->IsA<AGloamDummy>()) { continue; }                      // the practice raft: these are whole again at once, a fight with them never ends
		const FVector Its = Foe->GetActorLocation();
		const double Far = FVector::Dist2D(Its, Here);
		if (Far > (Foe->IsAwake() || Foe->IsBoss() ? SeesAwake : SeesAsleep)) { continue; }
		if (Levels && Levels->LevelAt(Its) != Levels->HeroLevel()) { continue; }
		if (IsShunned(FString::Printf(TEXT("foe %u"), Foe->GetUniqueID()))) { continue; }
		FHitResult Wall;
		const bool bClear = !Where->LineTraceSingleByObjectType(Wall, FVector(Here.X, Here.Y, 90.0), FVector(Its.X, Its.Y, 90.0), FCollisionObjectQueryParams(ECC_WorldStatic));
		if (!bClear && (!Foe->IsAwake() || Far > 1000.0)) { continue; }
		FFoe& One = View.Foes.AddDefaulted_GetRef();
		One.Id = Foe->GetUniqueID();
		One.At = Flat(Its);
		One.Radius = Foe->GetSimpleCollisionRadius();
		One.Health = Foe->HealthFraction();
		One.Weight = Foe->IsBoss() ? 9.f : Foe->IsElite() ? 4.f : 1.f;
		One.bAwake = Foe->IsAwake();
		// First try the normal attack, which can break props. For a fighter stuck
		// firing at cover, use the same line of sight as the controller's aim help.
		// Keep acquisition separate so the retry cannot make the target disappear.
		const bool bRetry = View.ChangeLine != 0 && One.Id == View.ChangeLine && Wizard.GetCaster();
		One.bClear = bRetry ? Wizard.GetCaster()->CanSee(FVector(Here.X, Here.Y, 0.0), Foe) : bClear;
	}

	View.Marks.Reset();
	if (const UGloamFx* Fx = UGloamFx::Get(&Mode))
	{
		Fx->EachWarning([this, &Here](const FVector& From, const FVector& To, float Half, bool bLine, float, float Left)
		{
			const FMark One{ Flat(From), Flat(To), Half, bLine, Left };
			if (Depth(One, Flat(Here)) > -700.f && View.Marks.Num() < 32) { View.Marks.Add(One); }
		});
	}

	for (int32 Index = 0; Index < Skills; ++Index)
	{
		FSkill& One = View.Skill[Index];
		One = FSkill();
		const EGloamSpell Spell = Hero.SpellOn(Index);
		if (Spell == EGloamSpell::None) { continue; }
		const int32 Rank = Hero.RankOf(Spell);
		const FGloamSpellNumbers Numbers = GloamRules::Tuned(Hero.Data(), Spell, Rank);
		One.Use = UseOf(Spell, Numbers);
		One.bReady = Rank > 0 && Wizard.CooldownLeft(Spell) <= 0.f && Wizard.CanAfford(Spell);
		One.Reach = Numbers.Range > 0.f ? Numbers.Range : FMath::Max(Numbers.Radius, 160.f);      // what goes off round the hero reaches as far as it is wide
		const int32 Chosen = Hero.PathOf(Spell);
		One.bHeld = Chosen > 0 && GloamPaths::Row(Spell, Chosen).Way == EGloamPathWay::Held;
	}
}

bool FPlayer::Fight(AGloamGameMode& Mode, AGloamWizard& Wizard, float DeltaTime)
{
	// The way round a wall to the one it fights.
	View.Round = FVector2D::ZeroVector;
	if (const GloamPlayerHead::FFoe* Foe = View.Foes.FindByPredicate([this](const GloamPlayerHead::FFoe& One) { return One.Id == Target; }); Foe && (View.ChangeLine != 0 || !Foe->bClear || FVector2D::Distance(Foe->At, View.Me) > View.BasicReach))
	{
		View.Round = Flat(WayTo(Wizard, Way(Foe->At), DeltaTime));
	}
	const GloamPlayerHead::FHands Hands = Head.Think(View, DeltaTime);
	if (Hands.bTonic) { Pad.Tap(EKeys::Gamepad_DPad_Up); ++Now.Tonics; ++Total.Tonics; }
	if (Hands.Target == 0 && !Hands.bFlees)
	{
		if (HeldBefore != 0 || Target != 0) { Pad.Calm(); Head.Calm(); PathAge = 99.f; }
		HeldBefore = 0;
		Target = 0;
		return false;
	}

	// Somebody who takes no harm for a long time, or whom no way leads to, is left alone for a while. That is worth a line.
	OnTarget = Hands.Target == Target ? OnTarget + DeltaTime : 0.f;
	const float Before = NoHarm;
	NoHarm = Hands.Target == Target ? NoHarm + DeltaTime : 0.f;
	Target = Hands.Target;
	const bool bTryingCloser = Before < GloamPlayerHead::ChangeLineAfter && GloamPlayerHead::ChangeLineFor(Target, View.Keeps, NoHarm) != 0;
	const AGloamFoe* Foe = nullptr;
	if (Target != 0 && (bTryingCloser || NoHarm > 22.f))
	{
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes()) { if (Entry.IsValid() && Entry->GetUniqueID() == Target) { Foe = Entry.Get(); break; } }
		if (Foe)
		{
			const UGloamSpellCaster* Caster = Wizard.GetCaster();
			const FVector Gap = Foe->GetActorLocation() - Wizard.GetActorLocation();
			UE_LOG(LogGloam, Display, TEXT("PLAYER sight %s vs %s idle %.1f s range %.0f cm visible %d aimDot %.3f assist %d held %u recent %d mana %.1f"),
				*NameOf(Wizard.HeroClass()), *NameOf(Foe->GetKind()), NoHarm, Gap.Size2D(), Caster && Caster->CanSee(FVector(Wizard.GetActorLocation().X, Wizard.GetActorLocation().Y, 0.0), Foe),
				Wizard.GetAim() | Gap.GetSafeNormal2D(), Wizard.GetAimTarget() == Foe, HeldBefore, Caster && Caster->CastRecently(), Wizard.GetMana());
		}
	}
	if (Target != 0 && NoHarm > 22.f)
	{
		const FIntPoint Cell = Foe ? Mode.GetFloorInfo().WorldToCell(Foe->GetActorLocation()) : FIntPoint::ZeroValue;
		Trouble(TEXT("FOE"), FString::Printf(TEXT("%s in cell %d %d took no harm in %.0f s, health %.2f, %s"), Foe ? *NameOf(Foe->GetKind()) : TEXT("somebody"), Cell.X, Cell.Y, NoHarm,
			Foe ? Foe->HealthFraction() : 0.f, Foe && Foe->IsAwake() ? TEXT("awake") : TEXT("asleep")));
		Shunned.Add(FString::Printf(TEXT("foe %u"), Target), Clock + (Foe && Foe->IsBoss() ? 6.0 : 45.0));
		NoHarm = 0.f;
	}

	Pad.Stick(true, Way(Hands.Move));
	Pad.Stick(false, Way(Hands.Aim));
	Pad.Trigger(false, (Hands.Held & 1u) != 0);
	static const FKey Buttons[] = { EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftShoulder };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Buttons); ++Index) { Pad.Hold(Buttons[Index], (Hands.Held & (2u << Index)) != 0); }
	Pad.Trigger(true, (Hands.Held & (2u << UE_ARRAY_COUNT(Buttons))) != 0);
	if (Hands.bDodge) { Pad.Tap(EKeys::Gamepad_FaceButton_Right); }
	HeldBefore = Hands.Held;

	// A corner or a crate between two fighters: whoever does not move although he wants to slips aside.
	const double Went = FVector::Dist2D(Wizard.GetActorLocation(), LastAt);
	Blocked = Hands.Move.SizeSquared() > 0.25 && Went < 60.0 * DeltaTime ? Blocked + DeltaTime : 0.f;
	if (Blocked > 1.2f) { Blocked = 0.f; Pad.Stick(true, FVector(-Hands.Move.Y, Hands.Move.X, 0.0)); Pad.Tap(EKeys::Gamepad_FaceButton_Right); }
	return true;
}

// ---------------------------------------------------------------- Where to

FString FPlayer::VerbOf(const AGloamUsable& Thing)
{
	const FText Verb = Thing.GetVerb();
	const FString* Source = FTextInspector::GetSourceString(Verb);
	return Source ? *Source : Verb.ToString();
}

// The ends of stairs, ladders, holes and lifts are things to use as well, but no goals: they are the way to one.
bool FPlayer::IsLink(const FVector& Spot) const
{
	const AGloamGameMode* Mode = World.IsValid() ? AGloamGameMode::Get(World.Get()) : nullptr;
	for (const TWeakObjectPtr<AGloamLevelLink>& Entry : Links)
	{
		const AGloamLevelLink* Link = Entry.Get();
		if (!Link || !Mode) { continue; }
		if (FVector::DistSquared2D(Link->MouthAt(true), Spot) < FMath::Square(100.0) || FVector::DistSquared2D(Link->MouthAt(false), Spot) < FMath::Square(100.0)) { return true; }
		if (Link->GetPlan().Kind == EGloamLink::Hole && FVector::DistSquared2D(Mode->GetFloorInfo().CellToWorld(Link->GetPlan().Shaft()), Spot) < FMath::Square(100.0)) { return true; }
	}
	return false;
}

void FPlayer::Drop(bool bShun, float Seconds)
{
	if (bShun && !Goal.Key.IsEmpty()) { Shunned.Add(Goal.Key, Clock + Seconds); }
	Goal = FGoal();
	Chooses = 0.f;
	PathAge = 99.f;
}

void FPlayer::Choose(AGloamGameMode& Mode, AGloamWizard& Wizard)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FVector Here = Wizard.GetActorLocation();
	const FIntPoint HereCell = Info.WorldToCell(Here);
	const bool bFalls = Info.Below.Journey == EGloamJourney::Falling;
	const bool bHurry = Now.Seconds > HurryAfter || bFalls || (bHome && (Now.Seconds > HomeMost || UsedHere > 16));

	// Steps over the open cells, so that what lies behind a wall is as far as it is on foot. Deep water and walls of ice shut the way
	// until a great machine is worked, a lock or a bolt until it is opened: what lies behind them is no goal, and no fault of the floor.
	const AGloamWaters* Waters = AGloamWaters::Find(&Mode);
	const AGloamDoors* Doors = AGloamDoors::Find(&Mode);
	bool bShutOff = false;
	TArray<int32> Steps;
	Steps.Init(MAX_int32, Info.Cells.Num());
	TArray<FIntPoint> Open;
	if (Info.InGrid(HereCell) && Steps.IsValidIndex(Info.ToIndex(HereCell))) { Steps[Info.ToIndex(HereCell)] = 0; Open.Add(HereCell); }
	static const FIntPoint Around[] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	for (int32 Index = 0; Index < Open.Num(); ++Index)
	{
		const FIntPoint Cell = Open[Index];
		for (const FIntPoint& By : Around)
		{
			const FIntPoint Next = Cell + By;
			if (!Info.IsOpen(Next) || Steps[Info.ToIndex(Next)] != MAX_int32) { continue; }
			if ((Waters && Waters->IsClosed(Info.ToIndex(Next))) || (Doors && Doors->IsLockedBetween(Info.CellToWorld(Cell), Info.CellToWorld(Next)))) { bShutOff = true; continue; }
			Steps[Info.ToIndex(Next)] = Steps[Info.ToIndex(Cell)] + 1;
			Open.Add(Next);
		}
	}
	bool bNoWay = false;                      // of the last spot asked for
	const auto Far = [&](const FVector& Spot)
	{
		const FIntPoint Cell = Info.WorldToCell(Spot);
		int32 Least = MAX_int32;
		if (Info.InGrid(Cell)) { Least = Steps[Info.ToIndex(Cell)]; }
		for (const FIntPoint& By : Around) { if (Least == MAX_int32 && Info.InGrid(Cell + By) && Steps[Info.ToIndex(Cell + By)] != MAX_int32) { Least = Steps[Info.ToIndex(Cell + By)] + 1; } }
		const double Straight = FVector::Dist2D(Spot, Here);
		bNoWay = Least == MAX_int32;
		return bNoWay ? Straight + 6000.0 : FMath::Max(Straight, Least * static_cast<double>(GloamConst::CellSize) * 0.75);
	};
	const auto IsSeen = [&Info, this](const FVector& Spot)
	{
		const FIntPoint Cell = Info.WorldToCell(Spot);
		return bHome || (Info.InGrid(Cell) && Info.Seen.IsValidIndex(Info.ToIndex(Cell)) && Info.Seen[Info.ToIndex(Cell)]);
	};

	FGoal Best;
	FGoal Frontier;
	FFrontierChoice Choice;
	double Least = TNumericLimits<double>::Max();
	const auto Offer = [&](EDo Do, const FVector& Spot, AActor* Thing, const FString& Key, double Extra)
	{
		if (IsShunned(Key)) { return; }
		const double Away = Far(Spot);
		if (bShutOff && bNoWay && Do != EDo::Hatch && Do != EDo::Boss && Do != EDo::Bell && Do != EDo::Home && !bHome) { return; }
		const double Cost = Away + Extra - (Key == Goal.Key ? 250.0 : 0.0);        // it does not change its mind for a few steps
		if (Do == EDo::Explore)
		{
			if (!Choice.Offer(Cost, Key == Goal.Key)) { return; }
		}
		else
		{
			if (Cost >= Least) { return; }
			Least = Cost;
		}
		FGoal& Pick = Do == EDo::Explore ? Frontier : Best;
		Pick.Do = Do;
		Pick.At = Spot;
		Pick.Thing = Thing;
		Pick.Key = Key;
		Pick.Most = 15.f + static_cast<float>(Away) / 180.f;
	};

	AGloamUsable* Down = nullptr;                       // the nearest hatch that is open, or the bell of the harbour
	double DownFar = TNumericLimits<double>::Max();
	for (TActorIterator<AGloamUsable> It(Mode.GetWorld()); It; ++It)
	{
		AGloamUsable* Thing = *It;
		const FVector Spot = Thing->GetActorLocation();
		const EGloamUsable Kind = Thing->GetKind();
		const FString Key = FString::Printf(TEXT("%s %.0f %.0f"), *NameOf(Kind), Spot.X, Spot.Y);
		const AGloamPickup* Lies = ::Cast<AGloamPickup>(Thing);
		if (Lies)
		{
			if (bHurry || !IsSeen(Spot) || Used.FindRef(Key) >= 3) { continue; }
			if (Lies->CanUse()) { Offer(EDo::Loot, Spot, Thing, Key, -900.0); }
			else if (FVector::DistSquared2D(Spot, Here) < FMath::Square(SeesLoose)) { Offer(EDo::Loot, Spot, Thing, Key, -300.0); }
			continue;
		}
		if (!Thing->CanUse()) { continue; }
		const FString Verb = Kind == EGloamUsable::Hatch || Kind == EGloamUsable::MooringBell ? FString() : VerbOf(*Thing);
		const bool bOut = Verb.StartsWith(TEXT("Back to the floor"));               // of a side delve
		if (Kind == EGloamUsable::Hatch || Kind == EGloamUsable::MooringBell || bOut)
		{
			if (IsShunned(Key)) { continue; }
			const double Away = Key == Goal.Key ? -1.0 : Far(Spot);         // the one it is on its way to stays: a stair to one and a hole to the other, and it stood between them
			if (Away < DownFar) { DownFar = Away; Down = Thing; }
			continue;
		}
		if (Kind == EGloamUsable::HomeBell) { Offer(EDo::Home, Spot, Thing, Key, 500.0); continue; }
		if (bHurry || !IsSeen(Spot) || Used.FindRef(Key) >= (bHome ? 1 : 2) || Verb == TEXT("Shut the door") || IsLink(Spot)) { continue; }
		Offer(EDo::Use, Spot, Thing, Key, 0.0);
	}

	if (!bHurry && !bHome)
	{
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes())
		{
			AGloamFoe* Foe = Entry.Get();
			if (!Foe || !Foe->IsUp() || Foe->IsBuried() || !Foe->MayBeLocked() || Foe->KeepsToItself() || Foe->IsUnaware() || !GloamSides::IsFoe(Foe) || Foe->IsBoss() || !IsSeen(Foe->GetActorLocation())) { continue; }
			Offer(EDo::Foe, Foe->GetActorLocation(), Foe, FString::Printf(TEXT("foe %u"), Foe->GetUniqueID()), 300.0);
		}
		if (OpenCells > 0 && static_cast<float>(SeenCells) / OpenCells < EnoughSeen)
		{
			for (int32 Index = 0; Index < Info.Cells.Num() && Index < Info.Seen.Num(); ++Index)
			{
				const FIntPoint Cell(Index % Info.Width, Index / Info.Width);
				if (Info.Seen[Index] || !Info.IsOpen(Cell)) { continue; }
				bool bEdge = false;
				for (const FIntPoint& By : Around) { bEdge |= Info.IsOpen(Cell + By) && Info.Seen[Info.ToIndex(Cell + By)]; }
				if (bEdge) { Offer(EDo::Explore, Info.CellToWorld(Cell), nullptr, FString::Printf(TEXT("cell %d %d"), Cell.X, Cell.Y), 700.0); }
			}
		}
	}

	// Staying with the same key below keeps its original deadline. A seen,
	// unreachable or shunned cell drops out because it no longer makes an offer.
	if (Choice.Beats(Least)) { Best = MoveTemp(Frontier); }
	if (Best.Do == EDo::None)
	{
		Least = TNumericLimits<double>::Max();
		const AGloamFoe* Boss = nullptr;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes()) { if (Entry.IsValid() && Entry->IsUp() && Entry->IsBoss()) { Boss = Entry.Get(); } }
		if (Down) { Offer(bHome ? EDo::Bell : EDo::Hatch, Down->GetActorLocation(), Down, FString::Printf(TEXT("%s %.0f %.0f"), *NameOf(Down->GetKind()), Down->GetActorLocation().X, Down->GetActorLocation().Y), 0.0); }
		else if (Boss) { Offer(EDo::Boss, Boss->GetActorLocation(), const_cast<AGloamFoe*>(Boss), TEXT("boss"), 0.0); }
		else { Offer(EDo::Boss, Info.CellToWorld(Info.Exit), nullptr, TEXT("exit"), 0.0); }
	}
	if (Best.Key == Goal.Key) { Goal.At = Best.At; Goal.Thing = Best.Thing; return; }
	if (Goal.Presses > 0 && Goal.Wait > 0.f) { return; }          // it has just pressed: what comes of it is waited for
	Goal = Best;
	PathAge = 99.f;
	if (LastGoals.Num() >= 6) { LastGoals.RemoveAt(0); }
	LastGoals.Add(FString::Printf(TEXT("%.0f s %s %s"), Now.Seconds, Word(Goal.Do), *Goal.Key));
}

// Over the middles of the open cells, for when the mesh knows no way.
void FPlayer::CellWay(const AGloamWizard& Wizard, const FVector& Here, const FVector& To)
{
	CellSteps = INDEX_NONE;
	const AGloamGameMode* Mode = AGloamGameMode::Get(Wizard.GetWorld());
	if (!Mode) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FIntPoint First = Info.WorldToCell(To);
	const FIntPoint Last = Info.WorldToCell(Here);
	if (!Info.InGrid(First) || !Info.InGrid(Last)) { return; }
	const AGloamWaters* Waters = AGloamWaters::Find(Mode);
	const AGloamDoors* Doors = AGloamDoors::Find(Mode);
	static const FIntPoint Sides[] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	TMap<FIntPoint, FIntPoint> Next;                    // from each cell towards the goal
	TArray<FIntPoint> Open = { First };
	Next.Add(First, First);
	for (int32 Index = 0; Index < Open.Num() && !Next.Contains(Last); ++Index)
	{
		const FIntPoint Cell = Open[Index];
		for (const FIntPoint& By : Sides)
		{
			const FIntPoint Side = Cell + By;
			if (Next.Contains(Side) || (Side != Last && (!Info.IsOpen(Side) || (Waters && Waters->IsClosed(Info.ToIndex(Side)))))) { continue; }
			if (Doors && Doors->IsLockedBetween(Info.CellToWorld(Cell), Info.CellToWorld(Side))) { continue; }
			Next.Add(Side, Cell);
			Open.Add(Side);
		}
	}
	if (!Next.Contains(Last)) { return; }
	CellSteps = 0;
	for (FIntPoint Cell = Last; Cell != First; Cell = Next[Cell], ++CellSteps) { Path.Add(Info.CellToWorld(Cell)); }
	Path.Add(To);
}

FVector FPlayer::WayTo(const AGloamWizard& Wizard, const FVector& To, float DeltaTime)
{
	const FVector Here = Wizard.GetActorLocation();
	if (PathAge > 0.5f || FVector::DistSquared2D(PathGoal, To) > FMath::Square(100.0))
	{
		PathAge = 0.f;
		PathGoal = To;
		Path.Reset();
		// A chest or a person cuts a hole into the mesh, and a goal in a hole has no way: so the nearest ground beside it is asked for.
		UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(Wizard.GetWorld());
		FNavLocation Ground;
		const FVector Beside = Nav && Nav->ProjectPointToNavigation(To, Ground, FVector(240.0, 240.0, 300.0)) ? Ground.Location : To;
		const UNavigationPath* Found = UNavigationSystemV1::FindPathToLocationSynchronously(Wizard.GetWorld(), Here, Beside);
		bMeshWay = Found && Found->IsValid() && !Found->IsPartial();
		if (bMeshWay) { Path = Found->PathPoints; }
		else { CellWay(Wizard, Here, To); }
		if (Path.Num() > 0) { Path.RemoveAt(0); }
	}
	while (Path.Num() > 1 && FVector::Dist2D(Path[0], Here) < 60.0) { Path.RemoveAt(0); }
	const FVector Next = Path.Num() > 0 && FVector::Dist2D(Path[0], Here) > 30.0 ? Path[0] : To;
	return (Next - Here).GetSafeNormal2D();
}

void FPlayer::Press(AGloamWizard& Wizard)
{
	if (PressRest > 0.f) { return; }
	PressRest = 0.6f;
	Pad.Tap(EKeys::Gamepad_FaceButton_Bottom);
}

void FPlayer::Follow(AGloamGameMode& Mode, AGloamWizard& Wizard, float DeltaTime)
{
	if (Goal.Do == EDo::None) { Pad.Stick(true, FVector::ZeroVector); return; }
	const FVector Here = Wizard.GetActorLocation();
	Goal.Age += DeltaTime;
	Goal.Wait -= DeltaTime;

	// On another level: first the stair, the ladder, the hole or the lift that leads there.
	const FVector Leg = AGloamLevelsKeeper::Toward(&Mode, Goal.At);
	if (!Leg.Equals(Goal.At, 1.0))
	{
		const double Away = FVector::Dist2D(Leg, Here);
		if (Nearer.Note(FString::Printf(TEXT("leg %.0f %.0f %s"), Leg.X, Leg.Y, *Goal.Key), static_cast<float>(Away))) { Watch.Moved(); }
		FText Verb;
		if (Away < 170.0 && Mode.GetInteractPrompt(&Wizard, Verb)) { Pad.Stick(true, FVector::ZeroVector); Press(Wizard); }
		else if (Away < 170.0)
		{
			// The mouth of a hole is the cell before it, and from its middle the rim is out of reach: one more step, as anybody would.
			FVector Rim = Leg;
			for (const TWeakObjectPtr<AGloamLevelLink>& Entry : Links)
			{
				const AGloamLevelLink* Link = Entry.Get();
				if (Link && Link->GetPlan().Kind == EGloamLink::Hole && FVector::DistSquared2D(Link->MouthAt(true), Leg) < FMath::Square(100.0)) { Rim = Mode.GetFloorInfo().CellToWorld(Link->GetPlan().Shaft()); }
			}
			Pad.Stick(true, (Rim - Here).GetSafeNormal2D());
			Press(Wizard);
		}
		else
		{
			Walk(Mode, Wizard, WayTo(Wizard, Leg, DeltaTime), DeltaTime);
			if (Away < 320.0 && Blocked > 0.3f) { Press(Wizard); }          // the rim of a hole
		}
		if (Goal.Age > Goal.Most + 40.f) { Drop(true); }
		return;
	}

	AGloamUsable* Thing = ::Cast<AGloamUsable>(Goal.Thing.Get());
	const double Away = FVector::Dist2D(Goal.At, Here);
	const bool bUses = Goal.Do == EDo::Use || Goal.Do == EDo::Loot || Goal.Do == EDo::Hatch || Goal.Do == EDo::Home || Goal.Do == EDo::Bell;
	if (Nearer.Note(Goal.Key, static_cast<float>(Away))) { Watch.Moved(); }
	if (bUses && (!Thing || (Goal.Do != EDo::Loot && !Thing->CanUse()))) { Drop(false); return; }        // somebody has used or taken it
	if (Goal.Do == EDo::Explore)
	{
		const FGloamFloorInfo& Info = Mode.GetFloorInfo();
		const FIntPoint Cell = Info.WorldToCell(Goal.At);
		if (Info.InGrid(Cell) && Info.Seen[Info.ToIndex(Cell)]) { Drop(false); return; }
		if (Away < 90.0) { Drop(true, 600.f); return; }
	}
	if (Goal.Do == EDo::Foe) { const AGloamFoe* Foe = ::Cast<AGloamFoe>(Goal.Thing.Get()); if (!Foe || !Foe->IsUp()) { Drop(false); return; } }
	if (Goal.Age > Goal.Most && Goal.Do != EDo::Boss) { Drop(true); return; }

	const double Reach = !bUses ? (Goal.Do == EDo::Explore ? 60.0 : 120.0) : Goal.Do == EDo::Loot && !Thing->CanUse() ? 30.0 : FMath::Max(Thing->GetReach() * (Goal.Presses > 0 ? 0.5 : 0.8), 80.0);
	if (Away > Reach && !(bUses && Away < Thing->GetReach() && Blocked > 0.4f))
	{
		Goal.Near = 0.f;
		Walk(Mode, Wizard, WayTo(Wizard, Goal.At, DeltaTime), DeltaTime);
		return;
	}
	Pad.Stick(true, FVector::ZeroVector);
	Pad.Stick(false, FVector::ZeroVector);
	if (!bUses) { if ((Goal.Near += DeltaTime) > 3.f) { Drop(true, 20.f); } return; }
	if (Goal.Do == EDo::Loot && !Thing->CanUse()) { if ((Goal.Near += DeltaTime) > 1.5f) { Used.FindOrAdd(Goal.Key) = 9; Drop(false); } return; }
	if ((Goal.Near += DeltaTime) < 0.25f || Goal.Wait > 0.f) { return; }
	if (Goal.Presses >= 4)
	{
		Used.FindOrAdd(Goal.Key) += 9;
		Drop(true, Goal.Do == EDo::Hatch || Goal.Do == EDo::Bell ? 8.f : 600.f);
		return;
	}
	if (Goal.Presses == 0)
	{
		++UsedHere;
		if (Used.FindOrAdd(Goal.Key)++ == 0) { Watch.Moved(); }
	}
	++Goal.Presses;
	Goal.Wait = 0.9f;
	PressRest = 0.f;
	Press(Wizard);
}

void FPlayer::Walk(AGloamGameMode& Mode, AGloamWizard& Wizard, const FVector& Direction, float DeltaTime)
{
	const double Went = FVector::Dist2D(Wizard.GetActorLocation(), LastAt);
	Blocked = DeltaTime > 0.f && Went < 60.0 * DeltaTime ? Blocked + DeltaTime : FMath::Max(0.f, Blocked - DeltaTime * 2.f);
	FText Verb;
	const bool bPrompt = PressRest <= 0.f && Mode.GetInteractPrompt(&Wizard, Verb);
	const FString* Source = bPrompt ? FTextInspector::GetSourceString(Verb) : nullptr;
	if (Source && *Source == TEXT("Open the crate")) { Press(Wizard); }       // everybody does that in passing
	Swings -= DeltaTime;
	Pad.Trigger(false, Swings > 0.f);
	Pad.Stick(false, Swings > 0.f ? Direction : FVector::ZeroVector);
	if (Blocked > 0.6f)
	{
		// A door to push, a crate to break, a corner to go round, and at last a slip: in this order.
		if (Blocked < 1.2f && bPrompt) { Press(Wizard); }
		else if (Blocked < 2.4f && Swings <= 0.f) { Swings = 0.5f; }
		else if (Blocked >= 2.4f)
		{
			WanderWay = Direction.RotateAngleAxis(Dice.FRand() < 0.5f ? 90.0 : -90.0, FVector::UpVector);
			Wander = Dice.FRandRange(0.3f, 0.8f);
			if (Blocked > 4.f) { Pad.Tap(EKeys::Gamepad_FaceButton_Right); Blocked = 0.6f; }
			PathAge = 99.f;
		}
	}
	Pad.Stick(true, Direction);
}

// ---------------------------------------------------------------- Stuck

void FPlayer::Help(EHelp How, AGloamGameMode& Mode, AGloamWizard& Wizard)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FVector Here = Wizard.GetActorLocation();
	FString Around;
	int32 Named = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Named >= 3 || FVector::Dist2D(Foe->GetActorLocation(), Here) > SeesAwake) { continue; }
		Around += FString::Printf(TEXT(" %s%s"), *NameOf(Foe->GetKind()), Foe->IsAwake() ? TEXT("") : TEXT(" asleep"));
		++Named;
	}
	FText Verb;
	const bool bPrompt = Mode.GetInteractPrompt(&Wizard, Verb);
	const FVector Next = Path.IsEmpty() ? PathGoal : Path[0];
	const FString Route = FString::Printf(TEXT(", goal age %.1f/%.1f s, blocked %.1f s, last path to %.0f %.0f via %.0f %.0f (%d points, %.1f s old)"),
		Goal.Age, Goal.Most, Blocked, PathGoal.X, PathGoal.Y, Next.X, Next.Y, Path.Num(), PathAge);
	const FString What = FString::Printf(TEXT("goal: %s %s, %.0f cm away%s%s%s%s, seen %d of %d cells"), Word(Goal.Do), *Goal.Key, Goal.Do == EDo::None ? 0.0 : FVector::Dist2D(Goal.At, Here),
		bPrompt ? *FString::Printf(TEXT(", prompt: %s"), *Verb.ToString()) : TEXT(""), Named > 0 ? TEXT(", near:") : TEXT(""), *Around, Info.Below.HasOwnPlan() ? TEXT(", a journey") : TEXT(""), SeenCells, OpenCells)
		+ (bMeshWay ? FString(TEXT(", the mesh has a way")) : CellSteps >= 0 ? FString::Printf(TEXT(", NO WAY ON THE MESH, %d cells"), CellSteps) : FString(TEXT(", NO WAY AT ALL"))) + Route + TEXT("; before: ") + FString::Join(LastGoals, TEXT(", "));
	Pad.Calm();
	PathAge = 99.f;
	switch (How)
	{
	case EHelp::Wander:
		++Now.Stuck;
		Trouble(TEXT("STUCK"), FString::Printf(TEXT("no progress for %.0f s; %s"), Watch.Idle(), *What));
		Drop(true, 90.f);
		WanderWay = FVector::ForwardVector.RotateAngleAxis(Dice.FRandRange(0.f, 360.f), FVector::UpVector);
		Wander = 2.5f;
		Pad.Tap(EKeys::Gamepad_FaceButton_Right);
		break;
	case EHelp::Carry:
	{
		// Set down somewhere else, on a cell it has seen: a person could not do that, so it is written down.
		FVector To = Here;
		for (int32 Try = 0; Try < 400; ++Try)
		{
			const FIntPoint Cell(Dice.RandHelper(FMath::Max(Info.Width, 1)), Dice.RandHelper(FMath::Max(Info.Height, 1)));
			const FVector Spot = Info.CellToWorld(Cell);
			if (!Info.IsOpen(Cell) || !(bHome || Info.Seen[Info.ToIndex(Cell)]) || !Mode.IsWalkable(Spot) || FVector::Dist2D(Spot, Here) < 900.0) { continue; }
			To = FVector(Spot.X, Spot.Y, Here.Z);
			break;
		}
		Trouble(TEXT("CARRIED"), FString::Printf(TEXT("still no progress after %.0f s, set down at %.0f %.0f; %s"), Watch.Idle(), To.X, To.Y, *What));
		Drop(true, 90.f);
		Wizard.SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
		break;
	}
	default:
		Trouble(TEXT("UNFINISHED"), FString::Printf(TEXT("cannot be finished: no progress for %.0f s; %s"), Watch.Idle(), *What));
		Watch.Moved();
		if (bHome) { if (const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode)) { Mode.TravelTo(Hero->Data().CurrentFloor); } }
		else { Mode.Descend(); }
		break;
	}
}

// ---------------------------------------------------------------- Switch and console

// Gloam.Player <class|all|off> [floors] [minutes] [from floor] [speed]
void Run(const TArray<FString>& Args, UWorld*)
{
	FPlayer& Player = FPlayer::Get();
	if (Args.Num() == 0 || Args[0].Equals(TEXT("off"), ESearchCase::IgnoreCase))
	{
		if (Player.IsOn()) { Player.End(TEXT("told to stop")); }
		else { UE_LOG(LogGloam, Display, TEXT("Gloam.Player <class[,class]|all|off> [floors] [minutes] [from floor] [speed 1-4]: a hero who is never saved is played by itself. The hero you play now is saved and let go first")); }
		return;
	}
	FPlan Asked;
	FString Why;
	FString Line = TEXT("-GloamPlayer=") + Args[0];
	static const TCHAR* const Names[] = { TEXT(" -GloamPlayerFloors="), TEXT(" -GloamPlayerMinutes="), TEXT(" -GloamPlayerFrom="), TEXT(" -GloamPlayerSpeed=") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names) && Args.IsValidIndex(Index + 1); ++Index) { Line += Names[Index] + Args[Index + 1]; }
	if (!ReadPlan(*Line, Asked, Why)) { UE_LOG(LogGloam, Warning, TEXT("Gloam.Player: %s"), *Why); return; }
	if (!Player.Begin(Asked, false)) { UE_LOG(LogGloam, Warning, TEXT("Gloam.Player plays already. Gloam.Player off stops it")); }
}

FAutoConsoleCommandWithWorldAndArgs Command(TEXT("Gloam.Player"), TEXT("Gloam.Player <class[,class]|all|off> [floors] [minutes] [from floor] [speed 1-4]: the game plays itself, see Dev/GloamPlayer.cpp"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run));

FDelayedAutoRegisterHelper Late(EDelayedRegisterRunPhase::EndOfEngineInit, []() { FPlayer::Get().Listen(); });
}

#endif
