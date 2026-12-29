#include "World/GloamWatches.h"
#include "Rules/GloamAtlas.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamWild.h"
#include "Foes/GloamWildRules.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFirsts.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamTravels.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamFloorParts.h"
#include "World/GloamFloorState.h"
#include "World/GloamWatchesBelow.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamWatches"

namespace GloamWatchesLocal
{
	constexpr float BeatTime = 0.25f;                   // seconds between two looks at the clock
	constexpr float LampPace = 0.12f;                   // of full light, a second: the lamps go down in three seconds
	constexpr float GuestsAfter = 6.f;                  // seconds after the bell, or after the floor began
	constexpr int32 DiceFrom = 700;                     // of EWho::Weather and EWho::Nook: whose numbers from 100 up are free
	constexpr int32 MostFoes = 105;                     // with more of them standing nobody else comes
	const FLinearColor BellColour(0.82f, 0.74f, 0.52f);

	// What there is to remember while a floor is played. The part itself outlives every floor.
	struct FNow
	{
		bool bRuns = false;                             // a hero of one's own, on a floor or at the harbour
		bool bWarned = false;
		bool bStorm = false;
		float Clock = 0.f;                              // the same as in the save
		float Beat = 0.f;
		float Wake = 1.f;
		float Lamps = 1.f;
		float LampGoal = 1.f;
		float GuestsIn = -1.f;                          // seconds; below zero nobody is on his way
		uint32 Guested = 0;                             // watches whose guests this floor has had, one bit each
		int32 KeptLeft = 0;                             // of a kept floor: so many of the guests had not appeared yet
		int32 Visit = 0;
		TArray<FGloamFoeSpawn> Coming;                  // one a beat, so that no frame has to carry them all
	};
	FNow Now;

	bool IsWalked(const FGloamFloorInfo& Info) { return Info.Floor > 0 && !Info.IsMooring() && !Info.bBossFloor && !Info.Below.HasOwnPlan(); }

	GloamWildRules::EWatch Theirs(EGloamWatch Watch) { return static_cast<GloamWildRules::EWatch>(FMath::Min(GloamIndex(Watch), 3)); }

	bool IsOnAndOurs(const AGloamGameMode& Mode)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(&Mode);
		return Game && !Game->IsLent() && UGloamGameInstance::HeroOf(&Mode) && GloamBelow::IsOpen(GloamBelow::EPart::Watches);
	}
}

// ---------------------------------------------------------------- What the hours do

float GloamWatches::WakeShare() { return GloamWatchesLocal::Now.Wake; }

float GloamWatches::LampShare(EGloamWatch Watch, const FGloamFloorInfo& Info)
{
	if (Watch != EGloamWatch::Dark || Info.bBossFloor) { return 1.f; }        // a boss is seen, whatever the hour
	const bool bFailing = Info.Event == EGloamEvent::Lampfail || Info.HasOmen(EGloamOmen::LongNight) || GloamState::LampShare(Info) < 0.8f;
	return bFailing ? DarkLampsAtLeast : DarkLamps;
}

float GloamWatches::LuckOf(EGloamWatch Watch, GloamFinds::EGiver Kind)
{
	const bool bFoe = Kind == GloamFinds::EGiver::Foe || Kind == GloamFinds::EGiver::Elite || Kind == GloamFinds::EGiver::Boss || Kind == GloamFinds::EGiver::Other;
	return Watch == EGloamWatch::Dark && bFoe ? DarkLuck : 0.f;
}

GloamWatches::FNight::FNight(GloamFinds::FLoad& InLoad, const GloamFinds::FGiver& Giver, const FGloamFloorInfo& Info) : Load(InLoad), Before(InLoad.Luck)
{
	Load.Luck += LuckOf(Info.Below.Watch, Giver.Kind);
}

bool GloamWatches::HasTide(EGloamWatch Watch) { return Watch == EGloamWatch::Rising || Watch == EGloamWatch::Dark; }

TArray<EGloamFoeKind> GloamWatches::GuestsOf(EGloamWatch Watch, int32 Floor, EGloamBiome Biome)
{
	TArray<EGloamFoeKind> Out;
	if (!HasTide(Watch)) { return Out; }
	const uint32 Hour = GloamWildRules::Bit(GloamWatchesLocal::Theirs(Watch));
	for (int32 Index = 0; Index < GloamWildRules::NumSorts; ++Index)
	{
		const GloamWildRules::FRow& Row = GloamWildRules::Row(static_cast<GloamWildRules::ESort>(Index));
		const EGloamFoeKind Kind = UGloamWild::KindOf(Row.Sort);
		if ((Row.Awake & Hour) == 0 || (Row.Homes & GloamAtlas::Mask(Biome)) == 0) { continue; }
		if (Floor < Row.MinFloor || Floor < GloamRules::Foe(Kind).MinFloor) { continue; }
		Out.Add(Kind);
	}
	return Out;
}

TArray<FIntPoint> GloamWatches::TideCells(const FGloamFloorInfo& Info, TConstArrayView<bool> Wet, int32 Seed)
{
	TArray<FIntPoint> Out;
	if (Info.Width <= 0 || Wet.Num() != Info.Width * Info.Height) { return Out; }
	FRandomStream Rng = GloamDice::Stream(Seed, GloamDice::EWho::Weather, GloamWatchesLocal::DiceFrom);
	TArray<bool> Had;
	Had.Append(Wet.GetData(), Wet.Num());
	static const FIntPoint Sides[] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) };
	// Two steps from the shore: every cell of the first, half of the second. So the new shore is not the old one again.
	int32 First = 0;
	for (int32 Ring = 0; Ring < 2 && Out.Num() < MostTideCells; ++Ring)
	{
		TArray<FIntPoint> Next;
		const auto Around = [&](const FIntPoint& From)
		{
			for (const FIntPoint& Side : Sides)
			{
				const FIntPoint Cell = From + Side;
				if (!Info.IsOpen(Cell) || Had[Info.ToIndex(Cell)]) { continue; }
				Had[Info.ToIndex(Cell)] = true;
				if (Ring == 0 || Rng.FRand() < 0.5f) { Next.Add(Cell); }
			}
		};
		if (Ring == 0) { for (int32 Index = 0; Index < Wet.Num(); ++Index) { if (Wet[Index]) { Around(FIntPoint(Index % Info.Width, Index / Info.Width)); } } }
		else { for (int32 Index = First; Index < Out.Num(); ++Index) { Around(Out[Index]); } }
		First = Out.Num();
		for (int32 Index = Next.Num() - 1; Index > 0; --Index) { Next.Swap(Index, Rng.RandRange(0, Index)); }
		for (const FIntPoint& Cell : Next) { if (Out.Num() < MostTideCells) { Out.Add(Cell); } }
	}
	return Out;
}

TArray<FIntPoint> GloamWatches::BareCells(const FGloamFloorInfo& Info, TConstArrayView<bool> Wet, int32 Seed, TFunctionRef<bool(const FIntPoint&)> May)
{
	constexpr int32 Apart = 6;
	TArray<FIntPoint> Out;
	if (Info.Width <= 0 || Wet.Num() != Info.Width * Info.Height) { return Out; }
	const auto Gap = [](const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); };
	TArray<FIntPoint> Soaked;
	TArray<FIntPoint> Dry;
	for (int32 Index = 0; Index < Wet.Num(); ++Index)
	{
		const FIntPoint Cell(Index % Info.Width, Index / Info.Width);
		if (Info.Cells[Index] != EGloamCell::Room || Info.Below.WaterAt(Index) > EGloamWater::Ankle) { continue; }
		if (Gap(Cell, Info.Start) < 3 || Gap(Cell, Info.Exit) < 3 || Gap(Cell, Info.EventCell) < 3 || Gap(Cell, Info.Below.MachineCell) < 3) { continue; }
		(Wet[Index] ? Soaked : Dry).Add(Cell);
	}
	FRandomStream Rng = GloamDice::Stream(Seed, GloamDice::EWho::Nook, GloamWatchesLocal::DiceFrom - 1);
	const int32 Wanted = MostBare - (Rng.FRand() < 0.5f ? 1 : 0);
	for (TArray<FIntPoint>* From : { &Soaked, &Dry })
	{
		while (Out.Num() < Wanted && From->Num() > 0)
		{
			const int32 Pick = Rng.RandRange(0, From->Num() - 1);
			const FIntPoint Cell = (*From)[Pick];
			From->RemoveAtSwap(Pick, EAllowShrinking::No);
			if (!Out.ContainsByPredicate([&](const FIntPoint& Other) { return Gap(Cell, Other) < Apart; }) && May(Cell)) { Out.Add(Cell); }
		}
	}
	return Out;
}

FText GloamWatches::Does(EGloamWatch Watch, bool bHome)
{
	switch (Watch)
	{
	case EGloamWatch::Still:  return bHome ? LOCTEXT("HomeStill", "The water lies flat, and somebody is mending a net") : LOCTEXT("DoesStill", "The foes sleep deeper");
	case EGloamWatch::Rising: return bHome ? LOCTEXT("HomeRising", "The rafts lift, one after the other") : LOCTEXT("DoesRising", "Shallow water spreads, and sea animals come up with it");
	case EGloamWatch::Dark:   return bHome ? LOCTEXT("HomeDark", "The lamps are lit") : LOCTEXT("DoesDark", "Lamps burn low, night animals come, foes leave better things behind");
	case EGloamWatch::Ebb:    return bHome ? LOCTEXT("HomeEbb", "Gulls over the rafts, and mud where the water was") : LOCTEXT("DoesEbb", "The water has gone: what was hidden lies bare");
	default: return FText::GetEmpty();
	}
}

FText GloamWatches::NextLine(const UObject* WorldContext)
{
	using namespace GloamWatchesLocal;
	if (!Now.bRuns || !WorldContext) { return FText::GetEmpty(); }
	const FText Next = GloamBelow::Name(GloamBelow::NextWatch(GloamBelow::WatchAt(Now.Clock)));
	const int32 Minutes = FMath::CeilToInt32(GloamBelow::WatchLeft(Now.Clock) / 60.f);
	return Minutes <= 1 ? FText::Format(LOCTEXT("NextSoon", "{0} within a minute"), Next) : FText::Format(LOCTEXT("NextIn", "{0} in {1} min"), Next, Minutes);
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamWatchesLocal
{
	// The one place that knows what a watch means for the floor that is played.
	void Settle(AGloamGameMode& Mode, EGloamWatch Watch, bool bAtOnce)
	{
		FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
		Info.Below.Watch = Watch;
		Now.Wake = Watch == EGloamWatch::Still && !Info.IsMooring() ? GloamWatches::StillHears : 1.f;
		if (UGloamWild* Wild = UGloamWild::Get(&Mode)) { Wild->SetWatch(Theirs(Watch)); }
		if (Info.IsMooring())
		{
			if (GloamBelow::IsOpen(GloamBelow::EPart::Harbour)) { Info.Below.Light = GloamWatches::LightOf(Watch); }
			return;                                     // the lamps there are the harbour's own business
		}
		Now.LampGoal = GloamWatches::LampShare(Watch, Info);
		if (bAtOnce)
		{
			Now.Lamps = Now.LampGoal;
			if (AGloamFloorBuilder* Builder = GloamFindOne<AGloamFloorBuilder>(&Mode)) { Builder->SetHour(Now.Lamps); }
		}
		if (AGloamWatchThings* Things = AGloamWatchThings::Find(&Mode)) { Things->SetHour(Watch, bAtOnce); }
		// Whoever comes with this hour, once on each floor.
		const uint32 Bit = 1u << GloamIndex(Watch);
		const bool bGuests = IsWalked(Info) && Info.Floor >= UGloamWild::FirstFloor && GloamWatches::HasTide(Watch) && (Now.Guested & Bit) == 0;
		Now.GuestsIn = bGuests ? GuestsAfter : -1.f;
	}

	void Strike(AGloamGameMode& Mode, EGloamWatch Watch)
	{
		Settle(Mode, Watch, false);
		Now.bWarned = false;
		const bool bHome = Mode.IsAtMooring();
		// The bell itself: UGloamSoundscape rings as soon as Info.Below.Watch is another one.
		if (UGloamUi* Ui = UGloamUi::Get(&Mode))
		{
			// In front of a boss a line has to do.
			if (Mode.GetBoss()) { Ui->Toast(GloamBelow::Name(Watch), BellColour); }
			else { Ui->Banner(GloamBelow::Name(Watch), GloamWatches::Does(Watch, bHome)); }
		}
	}

	int32 NumStanding(const AGloamGameMode& Mode)
	{
		int32 Count = 0;
		for (const TWeakObjectPtr<AGloamFoe>& Weak : Mode.GetFoes()) { const AGloamFoe* Foe = Weak.Get(); Count += Foe && Foe->IsUp() ? 1 : 0; }
		return Count;
	}

	// Decides who comes and where; they appear one after the other in the next beats.
	void Invite(AGloamGameMode& Mode, EGloamWatch Watch)
	{
		const FGloamFloorInfo& Info = Mode.GetFloorInfo();
		const AGloamWizard* Hero = AGloamWizard::Find(&Mode);
		Now.Guested |= 1u << GloamIndex(Watch);
		Now.Coming.Reset();
		const TArray<EGloamFoeKind> Kinds = GloamWatches::GuestsOf(Watch, Info.Floor, Info.Biome);
		if (!Hero || Kinds.Num() == 0 || NumStanding(Mode) >= MostFoes) { return; }
		FRandomStream Rng = GloamDice::Stream(Info.Seed, GloamDice::EWho::Weather, DiceFrom + 1 + GloamIndex(Watch));
		const AGloamFloorBuilder* Builder = GloamFindOne<AGloamFloorBuilder>(&Mode);
		const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);

		// The rooms far from the hero. Whoever came with the water likes to stand in it.
		struct FPlace { int32 Room = INDEX_NONE; float Worth = 0.f; };
		TArray<FPlace, TInlineAllocator<32>> Places;
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
		{
			const FVector Middle = Info.CellToWorld(Layout.Rooms[Room].Centre);
			const float Roll = Rng.FRand();                              // for every room, so that where the hero stands moves no dice
			if (Room == Layout.StartRoom || Room == Layout.ExitRoom || !Info.IsOpen(Layout.Rooms[Room].Centre) || FGloamExtrasHand::IsQuiet(Mode, Room)) { continue; }
			if (FVector::DistSquared2D(Middle, Hero->GetActorLocation()) < FMath::Square(double(GloamWatches::GuestsFar))) { continue; }
			int32 Wet = 0;
			for (const FIntPoint& Cell : Layout.Rooms[Room].Cells) { Wet += Builder && Builder->IsWet(Cell) ? 1 : 0; }
			Places.Add({ Room, Roll + (Watch == EGloamWatch::Rising ? FMath::Min(0.5f, Wet * 0.1f) : 0.f) });
		}
		if (Places.Num() == 0) { return; }
		Places.Sort([](const FPlace& A, const FPlace& B) { return A.Worth != B.Worth ? A.Worth > B.Worth : A.Room < B.Room; });

		float Left = GloamRules::FoeBudget(Info.Floor) * GloamWatches::GuestShare;
		for (int32 Place = 0; Place < FMath::Min(2, Places.Num()); ++Place)
		{
			// One kind to a room: they are kin, and do not begin by hunting each other.
			const EGloamFoeKind Kind = Kinds[Rng.RandHelper(Kinds.Num())];
			const float Cost = FMath::Max(0.25f, GloamRules::Foe(Kind).PackCost);
			const TArray<FIntPoint>& Cells = Layout.Rooms[Places[Place].Room].Cells;
			const int32 Heads = FMath::Clamp(FMath::RoundToInt32(Left * 0.5f / Cost), 1, GloamWatches::MostGuests / 2);
			for (int32 Head = 0, Tries = 0; Head < Heads && Tries < 24 && Cells.Num() > 0; ++Tries)
			{
				const FVector At = Info.CellToWorld(Cells[Rng.RandHelper(Cells.Num())]) + FVector(Rng.FRandRange(-90.f, 90.f), Rng.FRandRange(-90.f, 90.f), 0.0);
				if (!Mode.IsWalkable(At)) { continue; }
				FGloamFoeSpawn& Spawn = Now.Coming.AddDefaulted_GetRef();
				Spawn.Kind = Kind;
				Spawn.Floor = Info.Floor;
				Spawn.Location = At;
				++Head;
			}
		}
		// They appear from the last to the first, so whoever is still missing stands at the front.
		if (Now.KeptLeft > 0 && Now.Coming.Num() > Now.KeptLeft) { Now.Coming.SetNum(Now.KeptLeft); }
		Now.KeptLeft = 0;
		if (Now.Coming.Num() == 0) { return; }
		if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->Cue(EGloamCue::OmenToll, Hero->GetActorLocation(), 0.8f); }
		if (UGloamUi* Ui = UGloamUi::Get(&Mode))
		{
			Ui->Toast(Watch == EGloamWatch::Rising ? LOCTEXT("GuestsRising", "Something has come up with the water") : LOCTEXT("GuestsDark", "Something is awake that slept by light"), BellColour);
		}
	}

	void NextGuest(AGloamGameMode& Mode)
	{
		if (Now.Coming.Num() == 0) { return; }
		const FGloamFoeSpawn Spawn = Now.Coming.Pop(EAllowShrinking::No);
		if (const AGloamFoe* Foe = Mode.SpawnFoe(Spawn))
		{
			if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->Motes(Mode.GetFloorInfo().Below.Watch == EGloamWatch::Rising ? EGloamMote::Splash : EGloamMote::Dust, Foe->GetActorLocation(), FVector::UpVector, 10, 200.f, 0.7f); }
		}
	}

	// ---- The travel book.

	void NoteFloor(AGloamGameMode& Mode, UGloamHero& Hero)
	{
		const FGloamFloorInfo& Info = Mode.GetFloorInfo();
		// The recipe as the side delves keep it: enough to build the floor again.
		const TArray<FGloamFloorRecipe>& Past = Hero.Data().Sides.Past;
		if (Past.Num() == 0 || Past.Last().Seed != Info.Seed) { return; }
		FGloamTravelEntry Entry;
		Entry.Recipe = Past.Last();
		Entry.Visit = Hero.Data().FloorVisits;
		Entry.Past = Info.Way.Past;
		Entry.Condition = Info.Way.Condition;
		if (const AGloamFloorBuilder* Builder = GloamFindOne<AGloamFloorBuilder>(&Mode)) { Entry.Landmark = Builder->GetSight().Id; }
		Entry.Weather = Info.Below.Weather;
		Entry.Light = Info.Below.Light;
		if (const FGloamTravelEntry* Old = GloamTravels::Of(Hero.Data().Below, Entry.Visit); Old && Old->Recipe.Seed == Entry.Recipe.Seed) { return; }
		Hero.Change([&Entry](FGloamHeroSave& Data) { return GloamTravels::Begin(Data.Below, Entry); });
	}

	void CloseFloor(AGloamGameMode& Mode, UGloamHero& Hero)
	{
		// A chest that nobody opened waits on the old floor.
		const FIntPoint Chest = FGloamExtrasHand::LeftChest(Mode);
		const FGloamTravelEntry* Entry = GloamTravels::Of(Hero.Data().Below, Now.Visit);
		if (!Entry || Entry->Recipe.Seed != Mode.GetFloorInfo().Seed || Entry->Recipe.LeftChest == Chest) { return; }
		const int32 Visit = Now.Visit;
		Hero.Change([Visit, Chest](FGloamHeroSave& Data)
		{
			FGloamTravelEntry* Mine = GloamTravels::Of(Data.Below, Visit);
			if (Mine) { Mine->Recipe.LeftChest = Chest; }
			return Mine != nullptr;
		});
	}

	struct FWatchesPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartWatches"; }
		virtual int32 Order() const override { return 90; }         // after water, machines and regions: the tide asks where water is
		virtual void Opens() override { GloamBelow::Open(GloamBelow::EPart::Watches); }

		virtual void Dress(AGloamGameMode& Mode) override
		{
			Now = FNow();
			if (IsOnAndOurs(Mode) && IsWalked(Mode.GetFloorInfo())) { AGloamWatchThings::Arrive(Mode, GloamFindOne<AGloamFloorBuilder>(&Mode)); }
		}

		virtual void Home(AGloamGameMode& Mode) override { Now = FNow(); }

		virtual void Ready(AGloamGameMode& Mode) override
		{
			UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
			Now.bRuns = Hero && IsOnAndOurs(Mode);
			if (!Now.bRuns) { return; }
			Now.Clock = GloamBelow::Advance(Hero->Data().Below.WatchClock, 0.f);
			Now.bWarned = GloamBelow::WatchLeft(Now.Clock) < GloamWatches::WarnBefore;       // he will hear it soon enough
			Now.Visit = Hero->Data().FloorVisits;
			Settle(Mode, GloamBelow::WatchAt(Now.Clock), true);
			if (!Mode.IsAtMooring()) { NoteFloor(Mode, *Hero); }
		}

		virtual void Tick(AGloamGameMode& Mode, float DeltaTime) override
		{
			UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
			if (!Now.bRuns || !Hero) { return; }
			// The first hours of a new player stand still: on the early floors no bell rings.
			if (GloamFirsts::IsDue(&Mode, EGloamFirst::Watches, Mode.GetFloorInfo().Floor)) { Now.Clock = GloamBelow::Advance(Now.Clock, DeltaTime); }
			Hero->SetWatchClock(Now.Clock);
			const bool bHome = Mode.IsAtMooring();
			if (!bHome) { Hero->AddTravelTime(Now.Visit, DeltaTime); }
			if (!bHome && Now.Lamps != Now.LampGoal)
			{
				Now.Lamps = FMath::FInterpConstantTo(Now.Lamps, Now.LampGoal, DeltaTime, LampPace);
				if (AGloamFloorBuilder* Builder = GloamFindOne<AGloamFloorBuilder>(&Mode)) { Builder->SetHour(Now.Lamps); }
			}
			if ((Now.Beat += DeltaTime) < BeatTime) { return; }
			const float Step = Now.Beat;
			Now.Beat = 0.f;

			const FGloamBelowFacts& Facts = Mode.GetFloorInfo().Below;
			const EGloamWatch Watch = GloamBelow::WatchAt(Now.Clock);
			if (Watch != Facts.Watch) { Strike(Mode, Watch); }
			else if (!Now.bWarned && GloamBelow::WatchLeft(Now.Clock) < GloamWatches::WarnBefore)
			{
				Now.bWarned = true;
				if (UGloamUi* Ui = UGloamUi::Get(&Mode)) { Ui->Toast(FText::Format(LOCTEXT("Soon", "{0} comes in half a minute"), GloamBelow::Name(GloamBelow::NextWatch(Watch))), BellColour); }
			}
			// The weather may turn while one plays.
			if (const bool bStorm = Facts.Weather == EGloamWeather::Storm; bStorm != Now.bStorm)
			{
				Now.bStorm = bStorm;
				if (UGloamWild* Wild = UGloamWild::Get(&Mode)) { Wild->SetStorm(bStorm); }
			}
			if (Now.GuestsIn >= 0.f && (Now.GuestsIn -= Step) < 0.f)
			{
				Now.GuestsIn = -1.f;
				Invite(Mode, Watch);
			}
			NextGuest(Mode);
		}

		virtual void Leave(AGloamGameMode& Mode) override
		{
			UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
			if (Now.bRuns && Hero && !Mode.IsAtMooring()) { CloseFloor(Mode, *Hero); }
			if (UGloamWild* Wild = UGloamWild::Get(&Mode)) { Wild->SetStorm(false); }
			Now = FNow();
		}

		virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override
		{
			if (const AGloamWatchThings* Things = Now.bRuns && !Mode.IsAtMooring() ? AGloamWatchThings::Find(&Mode) : nullptr) { Things->AddMarks(Out); }
		}

		// ---- Kept: who has come already, and what was dug out. The hour itself is the hero's.
		virtual uint32 Mark(const AGloamGameMode& Mode) const override
		{
			const AGloamWatchThings* Things = AGloamWatchThings::Find(&Mode);
			return Now.Guested | (Things ? Things->TakenBits() << 8 : 0u);
		}

		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
		{
			const AGloamWatchThings* Things = AGloamWatchThings::Find(&Mode);
			Out.Row();
			// Guests who are still on their way come again with the floor.
			const uint32 Here = 1u << GloamIndex(Mode.GetFloorInfo().Below.Watch);
			Out.Int("Guested", Now.Coming.Num() > 0 ? Now.Guested & ~Here : Now.Guested);
			Out.Int("Left", Now.Coming.Num() > 0 ? Now.Coming.Num() : Now.KeptLeft);
			for (int32 Index = 0; Things && Index < Things->NumBare(); ++Index)
			{
				Out.Row();
				Out.Int("X", Things->BareCell(Index).X);
				Out.Int("Y", Things->BareCell(Index).Y);
				Out.Flag("Taken", Things->IsTaken(Index));
			}
		}

		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override
		{
			Now.Guested = static_cast<uint32>(In.Row(Id(), 0).Int32("Guested")) & 0xFu;
			Now.KeptLeft = FMath::Clamp(In.Row(Id(), 0).Int32("Left"), 0, GloamWatches::MostGuests);
			AGloamWatchThings* Things = AGloamWatchThings::Find(&Mode);
			if (!Things) { return; }
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			TArray<FIntPoint> Cells;
			uint32 Taken = 0;
			for (uint32 Index = 1; Index < In.NumRows(Id()) && Cells.Num() < GloamWatches::MostBare; ++Index)
			{
				const GloamFloorCodec::FRow Row = In.Row(Id(), Index);
				const FIntPoint Cell(Row.Int32("X"), Row.Int32("Y"));
				if (!Info.IsOpen(Cell)) { continue; }
				Taken |= Row.Flag("Taken") ? 1u << Cells.Num() : 0u;
				Cells.Add(Cell);
			}
			Things->SetBare(Cells, Taken);
		}
	};
	FWatchesPart WatchesPart;
}

void GloamWatches::NoteFind(const UObject* WorldContext, const FGloamItem& Item)
{
	using namespace GloamWatchesLocal;
	UGloamHero* Hero = Now.bRuns ? UGloamGameInstance::HeroOf(WorldContext) : nullptr;
	const FGloamTravelEntry* Entry = Hero ? GloamTravels::Of(Hero->Data().Below, Now.Visit) : nullptr;
	if (!Entry || !GloamTravels::IsBetter(*Entry, Item)) { return; }
	const int32 Visit = Now.Visit;
	Hero->Change([Visit, &Item](FGloamHeroSave& Data) { return GloamTravels::Found(Data.Below, Visit, Item); });
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamWatchesLocal
{
	using FCommand = FAutoConsoleCommandWithWorldAndArgs;
	using FHandler = FConsoleCommandWithWorldAndArgsDelegate;

	bool ReadWatch(const TArray<FString>& Args, EGloamWatch& Out)
	{
		const int64 Value = Args.Num() > 0 ? StaticEnum<EGloamWatch>()->GetValueByNameString(Args[0]) : INDEX_NONE;
		if (Value < 0 || Value >= GloamCount<EGloamWatch>()) { return false; }
		Out = static_cast<EGloamWatch>(Value);
		return true;
	}

	// The next beat of the part sees that the hour is another one, and does all that belongs to it.
	void SetClock(UWorld* World, float Clock)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { return; }
		Now.Clock = GloamBelow::Advance(Clock, 0.f);
		Now.bWarned = false;
		Hero->SetWatchClock(Now.Clock);
	}

	FCommand SetCommand(TEXT("Gloam.Watches.Set"), TEXT("Gloam.Watches.Set Still, Rising, Dark or Ebb: the bell rings and it is that hour"),
		FHandler::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			EGloamWatch Watch = EGloamWatch::Still;
			if (ReadWatch(Args, Watch)) { SetClock(World, GloamBelow::WatchSeconds * GloamIndex(Watch) + 1.f); }
		}));

	FCommand SkipCommand(TEXT("Gloam.Watches.Skip"), TEXT("Gloam.Watches.Skip [seconds]: the bell rings in so many seconds (3)"),
		FHandler::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const float Left = Args.Num() > 0 ? FMath::Clamp(FCString::Atof(*Args[0]), 0.5f, GloamBelow::WatchSeconds) : 3.f;
			SetClock(World, Now.Clock + GloamBelow::WatchLeft(Now.Clock) - Left);
		}));

	FCommand GuestsCommand(TEXT("Gloam.Watches.Guests"), TEXT("The animals of this hour come now, also a second time"),
		FHandler::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (AGloamGameMode* Mode = AGloamGameMode::Get(World); Mode && Now.bRuns && IsWalked(Mode->GetFloorInfo())) { Invite(*Mode, Mode->GetFloorInfo().Below.Watch); }
		}));

	FCommand GotoCommand(TEXT("Gloam.Watches.Goto"), TEXT("Gloam.Watches.Goto [number]: beside a place that lies bare in the Ebb. Secret walls come after the finds"),
		FHandler::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const AGloamWatchThings* Things = AGloamWatchThings::Find(World);
			AGloamWizard* Hero = AGloamWizard::Find(World);
			TArray<FVector> Places;
			if (Things) { Things->AddMarks(Places); }
			if (!Hero || Places.Num() == 0) { UE_LOG(LogGloam, Display, TEXT("Nothing lies bare here now")); return; }
			const FVector At = Places[(Args.Num() > 0 ? FMath::Max(0, FCString::Atoi(*Args[0])) : 0) % Places.Num()] - FVector(110.0, 110.0, 0.0);
			Hero->SetActorLocation(FVector(At.X, At.Y, Hero->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		}));

	FCommand ReportCommand(TEXT("Gloam.Watches.Report"), TEXT("The hour and what it does on this floor"),
		FHandler::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const AGloamGameMode* Mode = AGloamGameMode::Get(World);
			const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
			if (!Mode || !Hero) { return; }
			const FGloamFloorInfo& Info = Mode->GetFloorInfo();
			const AGloamWatchThings* Things = AGloamWatchThings::Find(World);
			UE_LOG(LogGloam, Display, TEXT("WATCHES %s: %s, %.0f s left, lamps %.2f, wake %.2f, luck of foes +%.2f, guests had %u, on their way %d, tide %d cells at %.2f, bare %d taken %u, weather %s, %d floors in the book"),
				Now.bRuns ? TEXT("run") : TEXT("stand still"), *GloamBelow::Name(Info.Below.Watch).ToString(), GloamBelow::WatchLeft(Now.Clock), Now.Lamps, Now.Wake,
				GloamWatches::LuckOf(Info.Below.Watch, GloamFinds::EGiver::Foe), Now.Guested, Now.Coming.Num(), Things ? Things->NumTide() : 0, Things ? Things->GetLevel() : 0.f,
				Things ? Things->NumBare() : 0, Things ? Things->TakenBits() : 0u, *GloamBelow::Name(Info.Below.Weather).ToString(), Hero->Data().Below.Travels.Num());
		}));
}
#endif

#undef LOCTEXT_NAMESPACE
