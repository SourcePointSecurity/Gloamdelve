#include "World/GloamFloorParts.h"

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamFloorMenu.h"
#include "World/GloamAir.h"
#include "World/GloamArrival.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamFloorKeeper.h"
#include "World/GloamHatches.h"
#include "HAL/IConsoleManager.h"

namespace GloamFloorPartsLocal
{
	// Made by whichever part comes first; the parts are objects that exist before the program begins.
	TArray<FGloamFloorPart*>& List()
	{
		static TArray<FGloamFloorPart*> Parts;
		return Parts;
	}

	bool& Started()
	{
		static bool bStarted = false;
		return bStarted;
	}

	// A side delve has rules and a plan of its own, and the floor above waits meanwhile.
	bool IsBusy(const AGloamGameMode& Mode) { return !FGloamExtrasHand::IsInside(&Mode); }

	EGloamWeather Forced = EGloamWeather::Count;
	EGloamSkyLight ForcedLight = EGloamSkyLight::Count;
	int32 ForcedJourney = INDEX_NONE;
}

FGloamFloorPart::FGloamFloorPart() { GloamFloorPartsLocal::List().Add(this); }
FGloamFloorPart::~FGloamFloorPart() { GloamFloorPartsLocal::List().Remove(this); }

void GloamFloorParts::Open()
{
	using namespace GloamFloorPartsLocal;
	if (Started()) { return; }
	Started() = true;
	// By order, and by name among equals: files are linked in any order, and a floor must not depend on that.
	List().Sort([](const FGloamFloorPart& A, const FGloamFloorPart& B)
	{
		return A.Order() != B.Order() ? A.Order() < B.Order() : FCStringAnsi::Strcmp(A.Id(), B.Id()) < 0;
	});
	for (int32 Index = 0; Index < List().Num(); ++Index)
	{
		for (int32 Other = 0; Other < Index; ++Other)
		{
			if (FCStringAnsi::Strcmp(List()[Index]->Id(), List()[Other]->Id()) == 0) { UE_LOG(LogGloam, Error, TEXT("Two parts of the floor are called %s"), ANSI_TO_TCHAR(List()[Index]->Id())); }
		}
		if (FCStringAnsi::Strncmp(List()[Index]->Id(), "Part", 4) != 0) { UE_LOG(LogGloam, Error, TEXT("The part %s might take the list of somebody else in a kept floor: its name has to begin with Part"), ANSI_TO_TCHAR(List()[Index]->Id())); }
		List()[Index]->Opens();
	}
	// These two are no parts, and World/GloamFloorExtras says it too late for the first floor: the menu is dealt here already.
	GloamFloorMenu::Open(TEXT("SideDelve"));
	GloamFloorMenu::Open(TEXT("LockedWing"));
}

bool GloamFloorParts::Make(AGloamGameMode& Mode, bool bNeedsPlan)
{
	using namespace GloamFloorPartsLocal;
	Open();
	FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
	UGloamGameInstance* Game = UGloamGameInstance::Get(&Mode);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Game || !Hero) { return false; }

	GloamBelow::FAsk Ask = GloamBelow::AskOf(Hero->Data(), Info.Floor, Info.Seed, Info.Biome);
	Ask.Levels = FGloamExtrasHand::Layout(Mode).Levels.Num();
	Ask.bNeedsPlan = bNeedsPlan;
	if (Game->IsLent())
	{
		// The daily floors are the same for everybody: nothing of the own hero may have a say.
		Ask.Harbour = EGloamWeather::None;
		Ask.Watch = EGloamWatch::Still;
		Ask.bNeedsPlan = true;
	}
	bool bFull = false;
	if (!Game->IsLent())
	{
		const GloamFloorMenu::FMenu Menu = GloamHatches::MenuOf(Hero->Data(), Info.Floor, Info.Seed);
		Ask.bMachine = Menu.Has(TEXT("Machine"));
		bFull = Menu.Extras.Num() >= GloamFloorMenu::MostExtras;
	}
	Info.Below = GloamBelow::Of(Ask);
	if (bFull) { Info.Below.bFishing = false; }                     // a pool takes time as well, and three things that do are enough
	if (ForcedJourney != INDEX_NONE && !Info.bBossFloor)
	{
		Info.Below = FGloamBelowFacts();
		Info.Below.Watch = Ask.Watch;
		Info.Below.Journey = static_cast<EGloamJourney>(ForcedJourney);
	}
	// After the journey, which starts from nothing: a floor walked under a forced sky keeps that sky.
	if (!Info.Below.HasOwnPlan() || ForcedJourney == INDEX_NONE)
	{
		if (Forced < EGloamWeather::Count) { Info.Below.Weather = Forced; Info.Below.NextWeather = EGloamWeather::None; Info.Below.TurnsIn = 0.f; }
		if (ForcedLight < EGloamSkyLight::Count) { Info.Below.Light = ForcedLight; }
	}
	const bool bAgain = FGloamFloorHand::PinsBelow(Mode);           // a kept floor has the weather and the hour it was left with
	// The weather of the harbour holds for one floor under open sky.
	if (!bAgain && Info.Below.IsOpenSky() && !Game->IsLent() && Hero->Data().Below.HarbourWeather != EGloamWeather::None)
	{
		Hero->Change([](FGloamHeroSave& Data) { Data.Below.HarbourWeather = EGloamWeather::None; return true; });
	}

	bool bOther = false;
	for (FGloamFloorPart* Part : List()) { bOther |= Part->Make(Mode); }
	return bOther;
}

void GloamFloorParts::Shape(AGloamGameMode& Mode) { for (FGloamFloorPart* Part : GloamFloorPartsLocal::List()) { Part->Shape(Mode); } }
void GloamFloorParts::Keep(AGloamGameMode& Mode) { for (FGloamFloorPart* Part : GloamFloorPartsLocal::List()) { Part->Keep(Mode); } }
void GloamFloorParts::Dress(AGloamGameMode& Mode) { for (FGloamFloorPart* Part : GloamFloorPartsLocal::List()) { Part->Dress(Mode); } }
bool GloamFloorParts::DressOne(AGloamGameMode& Mode, int32 Index)
{
	if (!GloamFloorPartsLocal::List().IsValidIndex(Index)) { return false; }
	FGloamFloorPart* Part = GloamFloorPartsLocal::List()[Index];
	const GloamArrival::FStep Timed(Part->Id());            // so that Gloam.Arrive.Report names the part that takes long
	Part->Dress(Mode);
	return true;
}
void GloamFloorParts::Home(AGloamGameMode& Mode) { for (FGloamFloorPart* Part : GloamFloorPartsLocal::List()) { Part->Home(Mode); } }

void GloamFloorParts::Harbour(AGloamGameMode& Mode)
{
	Open();
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Hero) { return; }
	FGloamBelowFacts& Facts = FGloamExtrasHand::Info(Mode).Below;
	if (GloamBelow::IsOpen(GloamBelow::EPart::Watches)) { Facts.Watch = GloamBelow::WatchAt(Hero->Data().Below.WatchClock); }
	if (!GloamBelow::IsOpen(GloamBelow::EPart::Harbour)) { return; }
	const EGloamWeather Weather = GloamFloorPartsLocal::Forced < EGloamWeather::Count ? GloamFloorPartsLocal::Forced : GloamBelow::HarbourWeather(Hero->Data().HeroSeed, Hero->Data().MooringVisits);
	Facts.Weather = Weather;
	// The rafts have the light of the hour.
	Facts.Light = Facts.Watch == EGloamWatch::Dark ? EGloamSkyLight::Moon : Facts.Watch == EGloamWatch::Ebb ? EGloamSkyLight::Morning
		: Facts.Watch == EGloamWatch::Rising ? EGloamSkyLight::Dusk : EGloamSkyLight::Noon;
	if (Hero->Data().Below.HarbourWeather != Weather) { Hero->Change([Weather](FGloamHeroSave& Data) { Data.Below.HarbourWeather = Weather; return true; }); }
}

void GloamFloorParts::Ready(AGloamGameMode& Mode)
{
	if (GloamFloorPartsLocal::IsBusy(Mode)) { for (FGloamFloorPart* Part : GloamFloorPartsLocal::List()) { Part->Ready(Mode); } }
}

void GloamFloorParts::Tick(AGloamGameMode& Mode, float DeltaTime)
{
	if (GloamFloorPartsLocal::IsBusy(Mode))
	{
		for (FGloamFloorPart* Part : GloamFloorPartsLocal::List())
		{
			const GloamArrival::FStep Timed(Part->Id());
			Part->Tick(Mode, DeltaTime);
		}
	}
}

void GloamFloorParts::Leave(AGloamGameMode& Mode)
{
	for (FGloamFloorPart* Part : GloamFloorPartsLocal::List()) { Part->Leave(Mode); }
	GloamAir::Clear();
}

void GloamFloorParts::AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out)
{
	if (GloamFloorPartsLocal::IsBusy(Mode)) { for (const FGloamFloorPart* Part : GloamFloorPartsLocal::List()) { Part->AddMarks(Mode, Out); } }
}

FText GloamFloorParts::Line(const AGloamGameMode& Mode)
{
	if (!GloamFloorPartsLocal::IsBusy(Mode)) { return FText::GetEmpty(); }
	for (const FGloamFloorPart* Part : GloamFloorPartsLocal::List())
	{
		const FText Words = Part->Line(Mode);
		if (!Words.IsEmpty()) { return Words; }
	}
	return FText::GetEmpty();
}

float GloamFloorParts::Bar(const AGloamGameMode& Mode)
{
	if (!GloamFloorPartsLocal::IsBusy(Mode)) { return -1.f; }
	for (const FGloamFloorPart* Part : GloamFloorPartsLocal::List())
	{
		const float Share = Part->Bar(Mode);
		if (Share >= 0.f) { return FMath::Min(Share, 1.f); }
	}
	return -1.f;
}

uint32 GloamFloorParts::Marks(const AGloamGameMode& Mode)
{
	uint32 Sum = 0xBE10u;
	for (const FGloamFloorPart* Part : GloamFloorPartsLocal::List()) { Sum = HashCombineFast(Sum, Part->Mark(Mode)); }
	return Sum;
}

void GloamFloorParts::Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out)
{
	for (const FGloamFloorPart* Part : GloamFloorPartsLocal::List())
	{
		Out.List(Part->Id());
		Part->Write(Mode, Out);
	}
}

void GloamFloorParts::Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In)
{
	for (FGloamFloorPart* Part : GloamFloorPartsLocal::List()) { if (In.NumRows(Part->Id()) > 0) { Part->Read(Mode, In); } }
}

TArray<const FGloamFloorPart*> GloamFloorParts::All()
{
	TArray<const FGloamFloorPart*> Out;
	for (const FGloamFloorPart* Part : GloamFloorPartsLocal::List()) { Out.Add(Part); }
	return Out;
}

// ---------------------------------------------------------------- The console

namespace GloamFloorPartsLocal
{
	template <typename TEnum>
	bool Read(const TArray<FString>& Args, TEnum& Out)
	{
		const int64 Value = Args.Num() > 0 ? StaticEnum<TEnum>()->GetValueByNameString(Args[0]) : INDEX_NONE;
		Out = Value >= 0 && Value < static_cast<int64>(TEnum::Count) ? static_cast<TEnum>(Value) : TEnum::Count;
		return Out != TEnum::Count;
	}

	FAutoConsoleCommand WeatherCommand(TEXT("Gloam.Below.Weather"), TEXT("None, Rain, Fog, Storm, Wind, HotSun or Snow for the next floors; without a word the dice again"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args) { Read(Args, Forced); }));
	FAutoConsoleCommand LightCommand(TEXT("Gloam.Below.Light"), TEXT("Roof, Morning, Noon, Dusk or Moon for the next floors; without a word the dice again"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args) { Read(Args, ForcedLight); }));
	FAutoConsoleCommand JourneyCommand(TEXT("Gloam.Below.Journey"), TEXT("Walk, Barge or Falling for the next floors; without a word the dice again"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			EGloamJourney Which = EGloamJourney::Count;
			ForcedJourney = Read(Args, Which) ? static_cast<int32>(Which) : INDEX_NONE;
		}));
	FAutoConsoleCommand PartsCommand(TEXT("Gloam.Below.Parts"), TEXT("Lists the parts of the floor and which facts are open"),
		FConsoleCommandDelegate::CreateLambda([]()
		{
			for (const FGloamFloorPart* Part : List()) { UE_LOG(LogGloam, Display, TEXT("Part %s, order %d"), ANSI_TO_TCHAR(Part->Id()), Part->Order()); }
			for (int32 Index = 0; Index < static_cast<int32>(GloamBelow::EPart::Count); ++Index)
			{
				const GloamBelow::EPart Which = static_cast<GloamBelow::EPart>(Index);
				UE_LOG(LogGloam, Display, TEXT("%s: %s"), GloamBelow::Row(Which).Id, GloamBelow::IsOpen(Which) ? TEXT("open") : TEXT("shut"));
			}
		}));
}
