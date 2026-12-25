// What a floor sounds like while nothing happens, and the moments at which its short tune is played. See GloamSoundscape.h.
#include "World/GloamSoundscape.h"

#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamSoundBank.h"
#include "Sound/SoundWavePCMBuffer.h"
#include "World/GloamFloorState.h"
#include "World/GloamLevelLinks.h"

namespace GloamSoundscapeLocal
{
	constexpr float LookEvery = 0.1f;                   // seconds
	constexpr int32 WaterLooks = 5;                     // the water is looked for in every fifth of them
	constexpr int32 WaterReach = 3;                     // cells round the hero
	constexpr float StrokeApart = 1.7f;
	constexpr float Still = 0.0006f;                    // quieter than this is not played at all
	constexpr float ParadeApart = 2.8f;

	FVector HeroAt(const UWorld& World)
	{
		const APlayerController* Player = World.GetFirstPlayerController();
		const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
		return Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector;
	}
}

// ---------------------------------------------------------------- One line for everybody

int32 GloamSound::Hum(const UObject* Owner, EGloamHum Which, const FVector& At, float Level, float Reach)
{
	UGloamSoundscape* Sound = UGloamSoundscape::Get(Owner);
	return Sound ? Sound->AddSource(Owner, Which, At, Level, Reach) : 0;
}

void GloamSound::Move(const UObject* WorldContext, int32 Number, const FVector& At)
{
	if (UGloamSoundscape* Sound = Number != 0 ? UGloamSoundscape::Get(WorldContext) : nullptr) { Sound->MoveSource(Number, At); }
}

void GloamSound::Louder(const UObject* WorldContext, int32 Number, float Level)
{
	if (UGloamSoundscape* Sound = Number != 0 ? UGloamSoundscape::Get(WorldContext) : nullptr) { Sound->SetSource(Number, Level); }
}

void GloamSound::End(const UObject* WorldContext, int32 Number)
{
	if (UGloamSoundscape* Sound = Number != 0 ? UGloamSoundscape::Get(WorldContext) : nullptr) { Sound->EndSource(Number); }
}

void GloamSound::Machine(const UObject* Owner, EGloamMachineKind Kind, const FVector& At, bool bOn)
{
	if (UGloamSoundscape* Sound = UGloamSoundscape::Get(Owner)) { Sound->SetMachine(Owner, Kind, At, bOn); }
}

void GloamSound::Water(const UObject* WorldContext, bool bRises, const FVector& At)
{
	if (UGloamFx* Fx = UGloamFx::Get(WorldContext)) { Fx->Cue(bRises ? EGloamCue::WaterRise : EGloamCue::WaterDrain, At); }
}

void GloamSound::Under(const UObject* WorldContext, bool bUnder)
{
	if (UGloamSoundscape* Sound = UGloamSoundscape::Get(WorldContext)) { Sound->SetUnder(bUnder); }
}

void GloamSound::Strokes(const UObject* WorldContext, EGloamWatch Watch)
{
	if (UGloamSoundscape* Sound = UGloamSoundscape::Get(WorldContext)) { Sound->Ring(Watch); }
}

void GloamSound::Found(const UObject* WorldContext) { Play(WorldContext, EGloamPhrase::Find); }

void GloamSound::Play(const UObject* WorldContext, EGloamPhrase Which)
{
	if (UGloamFx* Fx = UGloamFx::Get(WorldContext)) { Fx->Phrase(Which); }
}

// ---------------------------------------------------------------- Sources

UGloamSoundscape* UGloamSoundscape::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamSoundscape>() : nullptr;
}

bool UGloamSoundscape::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UGloamSoundscape::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamSoundscape, STATGROUP_Tickables); }

void UGloamSoundscape::Deinitialize()
{
	Hush(0.f);
	Super::Deinitialize();
}

UGloamSoundscape::FSource* UGloamSoundscape::FindSource(int32 Number)
{
	if (Number <= 0) { return nullptr; }
	FSource& Source = Sources[Number % MostSources];
	return Source.Number == Number ? &Source : nullptr;
}

int32 UGloamSoundscape::AddSource(const UObject* Owner, EGloamHum Which, const FVector& At, float Level, float Reach)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || Which >= EGloamHum::Count) { return 0; }
	for (int32 Index = 0; Index < MostSources; ++Index)
	{
		FSource& Source = Sources[Index];
		if (Source.Number != 0) { continue; }
		Source = FSource();
		Source.Number = ++Given * MostSources + Index;
		Source.Hum = Which;
		Source.At = At;
		Source.Level = FMath::Clamp(Level, 0.f, 1.f);
		Source.Reach = FMath::Clamp(Reach, 200.f, 9000.f);
		Source.Floor = Mode->GetFloorInfo().Seed;
		Source.Owner = Owner;
		return Source.Number;
	}
	return 0;                                            // thirty-two loops are enough for any floor
}

void UGloamSoundscape::MoveSource(int32 Number, const FVector& At)
{
	if (FSource* Source = FindSource(Number)) { Source->At = At; }
}

void UGloamSoundscape::SetSource(int32 Number, float Level)
{
	if (FSource* Source = FindSource(Number)) { Source->Level = FMath::Clamp(Level, 0.f, 1.f); }
}

void UGloamSoundscape::EndSource(int32 Number)
{
	if (FSource* Source = FindSource(Number)) { Free(*Source, 1.2f); }
}

void UGloamSoundscape::Free(FSource& Source, float Fade)
{
	if (UAudioComponent* Voice = Source.Voice.Get())
	{
		if (Fade > 0.f) { Voice->FadeOut(Fade, 0.f); }   // destroys itself when silent
		else { Voice->Stop(); }
	}
	Source = FSource();
}

void UGloamSoundscape::SetMachine(const UObject* Owner, EGloamMachineKind Kind, const FVector& At, bool bOn)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	const bool bRan = FindSource(MachineSource) != nullptr;
	EndSource(MachineSource);
	MachineSource = 0;
	const EGloamHum Loop = GloamHums::OfMachine(Kind);
	if (bOn && Loop != EGloamHum::Count) { MachineSource = AddSource(Owner, Loop, At, 1.f, 3400.f); }
	if (!Fx || !bArrived || bOn == bRan) { return; }     // while a floor is made it has been running for a long time
	Fx->Cue(!bOn ? EGloamCue::MachineRest : Kind == EGloamMachineKind::Sluice ? EGloamCue::SluiceTurn : Kind == EGloamMachineKind::Furnace ? EGloamCue::FurnaceLight : EGloamCue::FanStart, At);
	if (bOn) { Fx->Phrase(EGloamPhrase::Turn); }
}

void UGloamSoundscape::SetUnder(bool bIn)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	ToldUnder = Mode ? Mode->GetFloorInfo().Seed : 0;    // may be said while the floor is still being made
	bUnder = bIn;
}

void UGloamSoundscape::Ring(EGloamWatch Watch)
{
	StrokesLeft = FMath::Clamp(static_cast<int32>(Watch) + 1, 1, 4);
	NextStroke = 0.f;
}

void UGloamSoundscape::Try(EGloamHum Which, float Level)
{
	Tried = Which;
	TriedLevel = FMath::Clamp(Level, 0.f, 1.f);
}

void UGloamSoundscape::Parade(EGloamCue From)
{
	ParadeAt = ParadeAt == INDEX_NONE ? GloamIndex(From) : INDEX_NONE;
	ParadeNext = 0.f;
}

// ---------------------------------------------------------------- Ten times a second

float UGloamSoundscape::VolumeNow() const
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(GetWorld());
	return Game ? Game->GetOptions().MasterVolume * Game->GetOptions().AmbienceVolume : 1.f;
}

void UGloamSoundscape::Tick(float DeltaTime)
{
	using namespace GloamSoundscapeLocal;

	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	UGloamFx* Fx = UGloamFx::Get(World);
	UGloamSoundBank* Bank = UGloamSoundBank::Get(World);
	if (!World || !Fx || !Bank) { return; }
	if (World->IsPaused())                                     // the air goes on behind a page: softer, and it obeys the sliders at once
	{
		Clock += DeltaTime;
		if (Clock >= LookEvery) { Clock = 0.f; RunAir(*Bank, VolumeNow() * 0.7f); }
		return;
	}

	if (StrokesLeft > 0)
	{
		NextStroke -= DeltaTime;
		if (NextStroke <= 0.f)
		{
			NextStroke = StrokeApart;
			--StrokesLeft;
			Fx->Cue(EGloamCue::WatchBell, HeroAt(*World) + FVector(700.0, 500.0, 600.0));      // from above, not from a place one could walk to
		}
	}
	if (ParadeAt != INDEX_NONE)
	{
		ParadeNext -= DeltaTime;
		if (ParadeNext <= 0.f)
		{
			ParadeNext = ParadeApart;
			if (ParadeAt >= GloamCount<EGloamCue>()) { ParadeAt = INDEX_NONE; }
			else
			{
				const EGloamCue Which = static_cast<EGloamCue>(ParadeAt++);
				if (const GloamSynth::FLaterCue* Row = GloamSynth::LaterCue(Which)) { ParadeNext = FMath::Max(1.f, Row->Seconds + 0.4f); }
				Fx->CueUi(Which);
				UE_LOG(LogGloam, Display, TEXT("Gloam.Sound.Parade: %s"), *StaticEnum<EGloamCue>()->GetNameStringByValue(static_cast<int64>(Which)));
			}
		}
	}

	Clock += DeltaTime;
	if (Clock < LookEvery) { return; }
	AGloamGameMode* Mode = AGloamGameMode::Get(World);
	const bool bPlays = Mode && Mode->IsFloorReady() && Mode->GetFloorInfo().Floor > 0;
	if (bPlays) { Look(Mode, *Fx); }
	else
	{
		bArrived = false;
		Mix = GloamHums::FMix();
	}
	const float Loud = VolumeNow() * (1.f - 0.35f * Fx->GetDangerNow());          // a fight stands in front
	RunAir(*Bank, Loud);
	RunSources(*Bank, bPlays ? Loud : 0.f);
	Clock = 0.f;
}

void UGloamSoundscape::Look(AGloamGameMode* Mode, UGloamFx& Fx)
{
	using namespace GloamSoundscapeLocal;

	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamBelowFacts& Below = Info.Below;
	const bool bHome = Info.IsMooring();
	const bool bNew = !bArrived || FloorSeen != Info.Seed || AtFloor != Info.Floor;
	if (bNew)
	{
		bArrived = true;
		FloorSeen = Info.Seed;
		AtFloor = Info.Floor;
		if (ToldUnder != Info.Seed) { ToldUnder = 0; bUnder = false; }
		LastWeather = Below.Weather;
		LastWatch = Below.Watch;
		Calm = GloamHums::FCalm();
		StrokesLeft = 0;
		for (int32& Hatch : HatchSources) { EndSource(Hatch); Hatch = 0; }
		EndSource(WaterSource);
		WaterSource = 0;
		WaterHum = EGloamHum::Count;
		Looks = 0;
		// Cold air comes out of the ways down: one hears that there is one near. That of a boss is told by the game mode when it opens.
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(HatchSources) && !bHome && !Info.bBossFloor && !Below.HasOwnPlan(); ++Index)
		{
			if (Index > 0 && !Info.MoreExits.IsValidIndex(Index - 1)) { break; }
			const FIntPoint Cell = Index == 0 ? Info.Exit : Info.MoreExits[Index - 1];
			if (Info.InGrid(Cell)) { HatchSources[Index] = AddSource(this, EGloamHum::Draught, Info.CellToWorld(Cell), 0.75f, 1500.f); }
		}
	}

	const AGloamLevelsKeeper* Keeper = AGloamLevelsKeeper::Find(this);
	const int32 Level = Keeper ? Keeper->HeroLevel() : 0;
	if (ToldUnder == 0 && Below.SunkLevel != INDEX_NONE) { bUnder = Keeper && Level == Below.SunkLevel; }

	GloamHums::FAsk Ask;
	Ask.bHome = bHome;
	Ask.Place = bHome ? GloamSynth::HomePlace : GloamIndex(Info.Biome);
	if (const GloamConditions::FRow* Row = GloamConditions::Find(Info.Way.Condition)) { Ask.Rule = Row->Rule; }
	Ask.Weather = Below.Weather;
	Ask.Light = Below.Light;
	Ask.Watch = Below.Watch;
	Ask.Journey = Below.Journey;
	Ask.bUnder = bUnder;
	Ask.bBelow = Level > 0;
	Ask.bBoss = Mode->GetBoss() != nullptr;
	Ask.Seed = Info.Seed != 0 ? Info.Seed : 977;
	if (bNew || !(Ask == Asked))
	{
		Asked = Ask;
		GloamHums::Mix(Ask, Mix);
		Fx.SetMood(GloamHums::MoodOf(Ask));
	}
	if (bNew)
	{
		if (!bHome) { Fx.Phrase(EGloamPhrase::Arrive); }
		return;
	}

	// Gusts, thunder and the warning before it turns come from World/GloamSky, which knows where they are.
	if (LastWeather != Below.Weather)
	{
		LastWeather = Below.Weather;
		if (bHome || Below.IsOpenSky()) { Fx.Phrase(EGloamPhrase::Turn); }
	}

	if (LastWatch != Below.Watch)
	{
		LastWatch = Below.Watch;
		Ring(Below.Watch);
		Fx.Phrase(EGloamPhrase::Hour);
	}
	if (!bHome && Calm.Step(Fx.GetDangerNow(), LookEvery) && !Ask.bBoss) { Fx.Phrase(EGloamPhrase::Calm); }
	LookAround(*Mode);
}

// The water nearest to the hero is one source that goes with him along the bank.
void UGloamSoundscape::LookAround(const AGloamGameMode& Mode)
{
	using namespace GloamSoundscapeLocal;

	if (FSource* Source = FindSource(WaterSource)) { Source->At = FMath::Lerp(Source->At, WaterAim, 0.25); }
	if (++Looks % WaterLooks != 1) { return; }
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FVector Hero = HeroAt(*GetWorld());
	const FIntPoint Here = Info.WorldToCell(Hero);
	int32 Wet = 0;
	double Best = TNumericLimits<double>::Max();
	FVector Nearest = FVector::ZeroVector;
	EGloamWater Deepest = EGloamWater::Dry;
	for (int32 Y = -WaterReach; Y <= WaterReach && !Info.IsMooring(); ++Y)       // the harbour has water in its music
	{
		for (int32 X = -WaterReach; X <= WaterReach; ++X)
		{
			const FIntPoint Cell(Here.X + X, Here.Y + Y);
			if (!Info.InGrid(Cell)) { continue; }
			const FVector At = Info.CellToWorld(Cell);
			const EGloamWater Water = Info.Below.WaterAt(Info.ToIndex(Cell));
			if (Water == EGloamWater::Dry && (!Info.IsOpen(Cell) || Mode.SurfaceAt(At) != EGloamSurface::Water)) { continue; }
			++Wet;
			Deepest = FMath::Max(Deepest, Water);
			const double Far = FVector::DistSquared2D(At, Hero);
			if (Far < Best) { Best = Far; Nearest = At; }
		}
	}
	if (Wet == 0 || bUnder)
	{
		EndSource(WaterSource);
		WaterSource = 0;
		WaterHum = EGloamHum::Count;
		return;
	}
	const AGloamFloorState* State = AGloamFloorState::Find(this);
	FVector Pull = FVector::ZeroVector;
	const bool bRuns = State && State->PullAt(Nearest, Pull);
	const EGloamHum Which = GloamHums::OfWater(FMath::Max(Deepest, EGloamWater::Ankle), bRuns);
	const float Level = FMath::Clamp(0.25f + 0.05f * Wet, 0.25f, Deepest >= EGloamWater::Knee ? 0.95f : 0.70f);
	if (Which != WaterHum || !FindSource(WaterSource))
	{
		EndSource(WaterSource);
		WaterSource = AddSource(this, Which, Nearest, Level, 1500.f);
		WaterHum = Which;
	}
	WaterAim = Nearest;
	SetSource(WaterSource, Level);
}

void UGloamSoundscape::RunAir(UGloamSoundBank& Bank, float Loud)
{
	using namespace GloamSoundscapeLocal;

	if (Air.Num() != GloamHums::Num) { Air.Init(nullptr, GloamHums::Num); }
	for (int32 Index = 0; Index < GloamHums::Num; ++Index)
	{
		const EGloamHum Which = static_cast<EGloamHum>(Index);
		const float Wanted = Loud * (Tried == EGloamHum::Count ? Mix.Level[Index] : Tried == Which ? TriedLevel : 0.f);
		if (Wanted < Still)
		{
			if (IsValid(Air[Index])) { Air[Index]->FadeOut(2.5f, 0.f); }
			Air[Index] = nullptr;
			continue;
		}
		USoundWavePCMBuffer* Wave = Bank.PickHum(Which);         // every time: so the bank knows that it is still in use
		if (!IsValid(Air[Index]))
		{
			Air[Index] = Wave ? UGameplayStatics::CreateSound2D(GetWorld(), Wave) : nullptr;
			if (Air[Index]) { Air[Index]->FadeIn(3.f, Wanted, FMath::FRandRange(0.f, 9.f)); }
			AirNow[Index] = Wanted;
		}
		else if (!FMath::IsNearlyEqual(Wanted, AirNow[Index], 0.04f * AirNow[Index]))
		{
			Air[Index]->AdjustVolume(1.2f, Wanted);
			AirNow[Index] = Wanted;
		}
	}
}

void UGloamSoundscape::RunSources(UGloamSoundBank& Bank, float Loud)
{
	using namespace GloamSoundscapeLocal;

	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const int32 Floor = Mode ? Mode->GetFloorInfo().Seed : 0;
	const FVector Hero = HeroAt(*GetWorld());
	float Wanted[MostSources];
	for (int32 Index = 0; Index < MostSources; ++Index)
	{
		FSource& Source = Sources[Index];
		Wanted[Index] = 0.f;
		if (Source.Number == 0) { continue; }
		if (Source.Floor != Floor || Source.Owner.IsStale() || !Source.Owner.IsValid()) { Free(Source, 1.f); continue; }
		const float Near = FMath::Clamp(1.f - static_cast<float>(FVector::Dist2D(Source.At, Hero)) / Source.Reach, 0.f, 1.f);
		Wanted[Index] = Loud * Source.Level * Near * Near * (bUnder ? 0.35f : 1.f);
	}
	for (int32 Index = 0; Index < MostSources; ++Index)
	{
		FSource& Source = Sources[Index];
		if (Source.Number == 0) { continue; }
		int32 Louder = 0;
		for (int32 Other = 0; Other < MostSources; ++Other) { Louder += Wanted[Other] > Wanted[Index] || (Wanted[Other] == Wanted[Index] && Other < Index) ? 1 : 0; }
		UAudioComponent* Voice = Source.Voice.Get();
		if (Wanted[Index] < Still || Louder >= MostVoices)
		{
			if (Voice) { Voice->FadeOut(1.f, 0.f); }
			Source.Voice = nullptr;
			continue;
		}
		USoundWavePCMBuffer* Wave = Bank.PickHum(Source.Hum);
		if (!Voice)
		{
			if (!Wave) { continue; }
			// Not SpawnSoundAtLocation: that one plays at full height before it can be faded in.
			Voice = NewObject<UAudioComponent>(GetWorld()->GetWorldSettings());
			Voice->bAutoActivate = false;
			Voice->bAutoDestroy = true;
			Voice->bStopWhenOwnerDestroyed = false;
			Voice->bAllowSpatialization = true;
			Voice->AttenuationSettings = Bank.GetWhereabouts();
			Voice->SetSound(Wave);
			Voice->RegisterComponentWithWorld(GetWorld());
			Voice->SetWorldLocation(Source.At);
			Source.Voice = Voice;
			Voice->FadeIn(1.2f, Wanted[Index], FMath::FRandRange(0.f, 9.f));
			Source.Now = Wanted[Index];
			continue;
		}
		if (!Voice->GetComponentLocation().Equals(Source.At, 5.0)) { Voice->SetWorldLocation(Source.At); }
		if (!FMath::IsNearlyEqual(Wanted[Index], Source.Now, 0.05f * Source.Now))
		{
			Voice->AdjustVolume(0.25f, Wanted[Index]);
			Source.Now = Wanted[Index];
		}
	}
}

void UGloamSoundscape::Hush(float Fade)
{
	for (TObjectPtr<UAudioComponent>& One : Air)
	{
		if (IsValid(One)) { if (Fade > 0.f) { One->FadeOut(Fade, 0.f); } else { One->Stop(); } }
		One = nullptr;
	}
	for (FSource& Source : Sources) { if (Source.Number != 0) { Free(Source, Fade); } }
}

FString UGloamSoundscape::Report() const
{
	FString Out = FString::Printf(TEXT("floor %d, place %d, state %d, weather %d, watch %d, journey %d%s%s; air:"), AtFloor, Asked.Place, static_cast<int32>(Asked.Rule),
		static_cast<int32>(Asked.Weather), static_cast<int32>(Asked.Watch), static_cast<int32>(Asked.Journey), Asked.bUnder ? TEXT(", under water") : TEXT(""), Asked.bBoss ? TEXT(", boss") : TEXT(""));
	for (int32 Index = 0; Index < GloamHums::Num; ++Index)
	{
		if (Mix.Level[Index] <= 0.f) { continue; }
		Out += FString::Printf(TEXT(" %s %.2f%s"), GloamHums::Name(static_cast<EGloamHum>(Index)), Mix.Level[Index], Air.IsValidIndex(Index) && IsValid(Air[Index]) ? TEXT("") : TEXT(" (not yet)"));
	}
	Out += TEXT("; with a place:");
	for (const FSource& Source : Sources)
	{
		if (Source.Number != 0) { Out += FString::Printf(TEXT(" %s %.2f%s"), GloamHums::Name(Source.Hum), Source.Level, Source.Voice.IsValid() ? TEXT(" heard") : TEXT("")); }
	}
	const FGloamMood Mood = GloamHums::MoodOf(Asked);
	Out += FString::Printf(TEXT("; music: pitch %.2f, dull %.0f, bed %.2f, notes %.2f, least %.2f, far noises x%.1f"), Mood.Pitch, Mood.Dull, Mood.Bed, Mood.Notes, Mood.Least, Mood.FarPace);
	return Out;
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamSoundscapeLocal
{
	struct FCommands
	{
		static void Hum(const TArray<FString>& Args, UWorld* World)
		{
			UGloamSoundscape* Sound = UGloamSoundscape::Get(World);
			if (!Sound) { return; }
			const EGloamHum Which = Args.Num() > 0 ? GloamHums::Find(Args[0]) : EGloamHum::Count;
			Sound->Try(Which, Args.IsValidIndex(1) ? FCString::Atof(*Args[1]) : 0.8f);
			if (Which == EGloamHum::Count)
			{
				FString List;
				for (int32 Index = 0; Index < GloamHums::Num; ++Index) { List += FString(TEXT(" ")) + GloamHums::Name(static_cast<EGloamHum>(Index)); }
				UE_LOG(LogGloam, Display, TEXT("Gloam.Sound.Hum: the floor decides again. There are:%s"), *List);
			}
		}
		static void Tune(const TArray<FString>& Args, UWorld* World)
		{
			UGloamFx* Fx = UGloamFx::Get(World);
			const EGloamPhrase Which = Args.Num() > 0 ? GloamHums::FindPhrase(Args[0]) : EGloamPhrase::Arrive;
			if (Fx && Which != EGloamPhrase::Count) { Fx->Phrase(Which); }
			else { UE_LOG(LogGloam, Display, TEXT("Gloam.Sound.Tune: Arrive, Calm, Hour, Turn or Find")); }
		}
		static void All(const TArray<FString>& Args, UWorld* World)
		{
			if (UGloamSoundscape* Sound = UGloamSoundscape::Get(World))
			{
				const int64 From = Args.Num() > 0 ? StaticEnum<EGloamCue>()->GetValueByNameString(Args[0]) : INDEX_NONE;
				Sound->Parade(From >= 0 && From < GloamCount<EGloamCue>() ? static_cast<EGloamCue>(From) : EGloamCue::DoorOpen);
			}
		}
		static void Bell(const TArray<FString>& Args, UWorld* World)
		{
			GloamSound::Strokes(World, static_cast<EGloamWatch>(FMath::Clamp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) - 1 : 0, 0, 3)));
		}
		static void Under(const TArray<FString>& Args, UWorld* World)
		{
			GloamSound::Under(World, Args.Num() == 0 || FCString::Atoi(*Args[0]) != 0);
		}
		static void Run(const TArray<FString>& Args, UWorld* World)
		{
			UGloamSoundscape* Sound = UGloamSoundscape::Get(World);
			if (!Sound) { return; }
			const int32 Kind = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 3) : 1;
			Sound->SetMachine(Sound, static_cast<EGloamMachineKind>(Kind), HeroAt(*World) + FVector(350.0, 0.0, 0.0), !Args.IsValidIndex(1) || FCString::Atoi(*Args[1]) != 0);
		}
		static void Tell(const TArray<FString>& Args, UWorld* World)
		{
			if (const UGloamSoundscape* Sound = UGloamSoundscape::Get(World)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Sound.Report: %s"), *Sound->Report()); }
		}
	};

	static FAutoConsoleCommandWithWorldAndArgs HumCommand(TEXT("Gloam.Sound.Hum"), TEXT("One loop alone, whatever the floor is: <name> [0..1]; without a name the floor decides again"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Hum));
	static FAutoConsoleCommandWithWorldAndArgs TuneCommand(TEXT("Gloam.Sound.Tune"), TEXT("The short tune of this floor: <Arrive|Calm|Hour|Turn|Find>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Tune));
	static FAutoConsoleCommandWithWorldAndArgs ParadeCommand(TEXT("Gloam.Sound.Parade"), TEXT("Every cue from round five on, or from the one that is named: [ItemLands], one after the other, with its name in the log; again to stop"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::All));
	static FAutoConsoleCommandWithWorldAndArgs BellCommand(TEXT("Gloam.Sound.Bell"), TEXT("The bell of a watch: <1..4>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Bell));
	static FAutoConsoleCommandWithWorldAndArgs UnderCommand(TEXT("Gloam.Sound.Under"), TEXT("The head under water: [0 to come up]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Under));
	static FAutoConsoleCommandWithWorldAndArgs MachineCommand(TEXT("Gloam.Sound.Machine"), TEXT("A great machine next to the hero: <1 sluice|2 furnace|3 fan> [0 to stop it]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Run));
	static FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Sound.Report"), TEXT("Which loops run on this floor, and what it does to the music"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Tell));
}
#endif
