#include "World/GloamWatchesHarbour.h"

#include "Gloamdelve.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamUi.h"
#include "Rules/GloamBelow.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamFloorParts.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamWatchesHarbour"

namespace GloamWatchesHarbourLocal
{
	GloamWatches::FHomeLook Shown;
	bool bShown = false;

	const FLinearColor WordColour(0.62f, 0.80f, 0.86f);
}

// ---------------------------------------------------------------- Looks

GloamWatches::FHomeLook GloamWatches::HomeLookOf(EGloamWatch Watch, EGloamWeather Weather)
{
	FHomeLook Out;
	switch (Watch)
	{
	case EGloamWatch::Ebb:                              // morning
		Out.Mist = FLinearColor(0.045f, 0.036f, 0.034f);
		Out.Fill = FLinearColor(0.62f, 0.62f, 0.80f);
		Out.FillShare = 1.35f;
		Out.Key = FLinearColor(1.f, 0.78f, 0.52f);
		Out.KeyShare = 1.9f;
		Out.Lamps = 0.55f;
		Out.Bias = -0.15f;
		break;
	case EGloamWatch::Still:                            // the middle of the day
		Out.Mist = FLinearColor(0.030f, 0.040f, 0.048f);
		Out.Fill = FLinearColor(0.60f, 0.72f, 0.92f);
		Out.FillShare = 1.6f;
		Out.Key = FLinearColor(1.f, 0.95f, 0.84f);
		Out.KeyShare = 2.3f;
		Out.Lamps = 0.35f;
		Out.Bias = -0.3f;
		break;
	case EGloamWatch::Rising:                           // evening
		Out.Mist = FLinearColor(0.030f, 0.018f, 0.034f);
		Out.Fill = FLinearColor(0.52f, 0.44f, 0.80f);
		Out.FillShare = 1.1f;
		Out.Key = FLinearColor(1.f, 0.52f, 0.34f);
		Out.KeyShare = 1.3f;
		Out.Lamps = 0.9f;
		Out.Bias = -0.05f;
		break;
	default:                                            // night, as the harbour has always been, and its lamps lit
		Out.Mist = FLinearColor(0.007f, 0.016f, 0.032f);
		Out.Fill = FLinearColor(0.38f, 0.54f, 0.95f);
		Out.FillShare = 0.85f;
		Out.Key = FLinearColor(0.64f, 0.78f, 1.f);
		Out.KeyShare = 0.9f;
		Out.Lamps = 1.25f;
		break;
	}
	// Clouds take the colour out of the sun, and more of it by day than by night.
	const float Bright = Out.Key.R * 0.30f + Out.Key.G * 0.59f + Out.Key.B * 0.11f;
	const FLinearColor Cloudy(Bright * 0.92f, Bright * 0.98f, Bright * 1.06f);
	float Grey = 0.f;
	switch (Weather)
	{
	case EGloamWeather::Rain:   Grey = 0.6f;  Out.KeyShare *= 0.6f;  Out.Density *= 1.8f; Out.Lamps *= 1.15f; break;
	case EGloamWeather::Fog:    Grey = 0.7f;  Out.KeyShare *= 0.6f;  Out.Density *= 4.f;  Out.Mist *= 1.25f; Out.Lamps *= 1.2f; break;
	case EGloamWeather::Storm:  Grey = 0.8f;  Out.KeyShare *= 0.4f;  Out.Density *= 1.6f; Out.Lamps *= 1.2f; break;
	case EGloamWeather::Wind:   Grey = 0.2f;  Out.Density *= 0.8f;   break;
	case EGloamWeather::HotSun: Out.KeyShare *= 1.3f; Out.Density *= 0.8f; break;
	case EGloamWeather::Snow:   Grey = 0.5f;  Out.KeyShare *= 0.85f; Out.Density *= 1.5f; break;
	default: break;
	}
	Out.Key = FMath::Lerp(Out.Key, Cloudy, Grey);
	Out.Key.A = 1.f;
	return Out;
}

GloamWatches::FHomeLook GloamWatches::Between(const FHomeLook& A, const FHomeLook& B, float Share)
{
	FHomeLook Out;
	Out.Mist = FMath::Lerp(A.Mist, B.Mist, Share);
	Out.Density = FMath::Lerp(A.Density, B.Density, Share);
	Out.Fill = FMath::Lerp(A.Fill, B.Fill, Share);
	Out.FillShare = FMath::Lerp(A.FillShare, B.FillShare, Share);
	Out.Key = FMath::Lerp(A.Key, B.Key, Share);
	Out.KeyShare = FMath::Lerp(A.KeyShare, B.KeyShare, Share);
	Out.Lamps = FMath::Lerp(A.Lamps, B.Lamps, Share);
	Out.Bias = FMath::Lerp(A.Bias, B.Bias, Share);
	return Out;
}

EGloamSkyLight GloamWatches::LightOf(EGloamWatch Watch)
{
	switch (Watch)
	{
	case EGloamWatch::Dark:   return EGloamSkyLight::Moon;
	case EGloamWatch::Ebb:    return EGloamSkyLight::Morning;
	case EGloamWatch::Rising: return EGloamSkyLight::Dusk;
	default:                  return EGloamSkyLight::Noon;
	}
}

void GloamWatches::SetHome(const FHomeLook* Look)
{
	GloamWatchesHarbourLocal::bShown = Look != nullptr;
	if (Look) { GloamWatchesHarbourLocal::Shown = *Look; }
}

void GloamWatches::ToneHome(UExponentialHeightFogComponent& Fog, UPostProcessComponent& Post, UDirectionalLightComponent& Fill, UDirectionalLightComponent& Key)
{
	using namespace GloamWatchesHarbourLocal;
	if (!bShown) { return; }
	Fog.SetFogInscatteringColor(Shown.Mist);
	Fog.SetFogDensity(Shown.Density);
	Fill.SetLightColor(Shown.Fill);
	Key.SetLightColor(Shown.Key);
	Post.Settings.AutoExposureBias += Shown.Bias;
}

FVector2f GloamWatches::HomeSuns()
{
	using namespace GloamWatchesHarbourLocal;
	return bShown ? FVector2f(Shown.FillShare, Shown.KeyShare) : FVector2f(1.f, 1.f);
}

// ---------------------------------------------------------------- Words

FText GloamWatches::Outside(EGloamWeather Weather, EGloamWatch Watch)
{
	const bool bDark = Watch == EGloamWatch::Dark;
	switch (Weather)
	{
	case EGloamWeather::Rain:   return LOCTEXT("OutRain", "It rains on the rafts.");
	case EGloamWeather::Fog:    return LOCTEXT("OutFog", "Fog lies on the water.");
	case EGloamWeather::Storm:  return LOCTEXT("OutStorm", "A thunderstorm stands over the harbor.");
	case EGloamWeather::Wind:   return LOCTEXT("OutWind", "The wind pulls at every rope.");
	case EGloamWeather::HotSun: return bDark ? LOCTEXT("OutHotNight", "The planks are still warm from the day.") : LOCTEXT("OutHot", "The sun burns on the planks.");
	case EGloamWeather::Snow:   return LOCTEXT("OutSnow", "It snows on the rafts.");
	default:                    return FText::GetEmpty();
	}
}

FText GloamWatches::Advice(EGloamWeather Weather)
{
	switch (Weather)
	{
	case EGloamWeather::Rain:   return LOCTEXT("TakeRain", "Take lightning: everyone will be wet. Fire burns half as long.");
	case EGloamWeather::Fog:    return LOCTEXT("TakeFog", "Take something for close quarters: nobody will see far, and neither will you.");
	case EGloamWeather::Storm:  return LOCTEXT("TakeStorm", "Stand low: lightning goes for the tallest thing, and that can be a foe.");
	case EGloamWeather::Wind:   return LOCTEXT("TakeWind", "Take quick shots: the wind carries slow ones away, and gas and fire too.");
	case EGloamWeather::HotSun: return LOCTEXT("TakeHot", "Take fire: it will burn longer, and puddles dry.");
	case EGloamWeather::Snow:   return LOCTEXT("TakeSnow", "Read the prints in the snow: they show who went where.");
	default:                    return FText::GetEmpty();
	}
}

// ---------------------------------------------------------------- What stands there

AGloamHarbourHours* AGloamHarbourHours::Arrive(AGloamGameMode& InMode)
{
	UWorld* World = InMode.GetWorld();
	if (!World) { return nullptr; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamHarbourHours* Me = World->SpawnActor<AGloamHarbourHours>(AGloamHarbourHours::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return nullptr; }
	Me->Mode = &InMode;
	Me->Builder = GloamFindOne<AGloamFloorBuilder>(&InMode);
	Me->Begin();
	return Me;
}

void AGloamHarbourHours::Begin()
{
	const FGloamBelowFacts& Facts = Mode->GetFloorInfo().Below;
	Watch = Facts.Watch;
	Weather = Facts.Weather;
	From = Look = Goal = GloamWatches::HomeLookOf(Watch, Weather);
	Flock = Watch == EGloamWatch::Ebb ? 1.f : 0.f;
	for (int32 Index = 0; Index < MostGulls; ++Index)
	{
		FGull& Gull = Gulls[Index];
		Gull.Wide = 700.0 + 230.0 * Index;
		Gull.High = 300.0 + 55.0 * ((Index * 5) % 6);
		Gull.Angle = 1.1 * Index;
		Gull.Turn = (Index % 2 == 0 ? 1.0 : -1.0) * (0.55 - 0.05 * Index);
		Gull.Seat = MakeSeat(nullptr, FVector::ZeroVector, 0.f, FVector(0.9));
		if (UStaticMeshComponent* Body = MakeBody(Gull.Seat, TEXT("SM_CritterGull"))) { Body->SetCastShadow(false); }
		Gull.Seat->SetVisibility(false, true);
	}
	SendLook();
}

void AGloamHarbourHours::SendLook()
{
	GloamWatches::SetHome(&Look);
	if (Builder) { Builder->SetHour(Look.Lamps); }
}

void AGloamHarbourHours::EndPlay(const EEndPlayReason::Type Reason)
{
	GloamWatches::SetHome(nullptr);
	Super::EndPlay(Reason);
}

void AGloamHarbourHours::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode) { return; }
	const FGloamBelowFacts& Facts = Mode->GetFloorInfo().Below;
	if (Facts.Watch != Watch || Facts.Weather != Weather)
	{
		Watch = Facts.Watch;
		Weather = Facts.Weather;
		From = Look;
		Goal = GloamWatches::HomeLookOf(Watch, Weather);
		Turned = 0.f;
	}
	if (Turned < 1.f)
	{
		// The whole look is sent ten times a second: nobody sees the steps of a change that takes twenty.
		Turned = FMath::Min(1.f, Turned + DeltaTime * Step);
		LookIn -= DeltaTime;
		if (LookIn <= 0.f || Turned >= 1.f)
		{
			LookIn = 0.1f;
			Look = GloamWatches::Between(From, Goal, FMath::SmoothStep(0.f, 1.f, Turned));
			SendLook();
		}
	}

	// The gulls of the morning come down from above, and go up again when the day begins.
	const float Before = Flock;
	const bool bHere = Watch == EGloamWatch::Ebb && Weather != EGloamWeather::Storm;
	Flock = FMath::FInterpConstantTo(Flock, bHere ? 1.f : 0.f, DeltaTime, 0.12f);
	UGloamFx* Fx = GetFx();
	if (Flock > 0.f || Before > 0.f)
	{
		const double Lift = 1700.0 * FMath::Square(1.0 - Flock);
		for (int32 Index = 0; Index < MostGulls; ++Index)
		{
			FGull& Gull = Gulls[Index];
			if (!Gull.Seat) { continue; }
			Gull.Angle = FMath::Fmod(Gull.Angle + Gull.Turn * DeltaTime, UE_DOUBLE_TWO_PI);
			const double Side = Gull.Turn > 0.0 ? 1.0 : -1.0;
			const FVector At(FMath::Cos(Gull.Angle) * Gull.Wide + 250.0, FMath::Sin(Gull.Angle) * Gull.Wide * 0.8 + 250.0, Gull.High + Lift + FMath::Sin(Gull.Angle * 3.0 + Index) * 45.0);
			const double Heading = FMath::RadiansToDegrees(FMath::Atan2(FMath::Cos(Gull.Angle) * 0.8, -FMath::Sin(Gull.Angle))) + (Side > 0.0 ? 0.0 : 180.0);
			Gull.Seat->SetRelativeLocationAndRotation(At, FRotator(0.0, Heading, -22.0 * Side));
			if ((Before <= 0.f) != (Flock <= 0.f) || !Gull.Seat->IsVisible()) { Gull.Seat->SetVisibility(Flock > 0.f, true); }
		}
		if ((CryIn -= DeltaTime) <= 0.f && Flock > 0.4f)
		{
			CryIn = FMath::FRandRange(3.5f, 9.f);
			const FGull& Who = Gulls[FMath::RandHelper(MostGulls)];
			if (Fx && Who.Seat) { Fx->Cue(EGloamCue::GullCry, Who.Seat->GetComponentLocation(), FMath::FRandRange(0.95f, 1.2f)); }
		}
	}

	// Said once on each visit, after the banner.
	if (WordIn > 0.f && (WordIn -= DeltaTime) <= 0.f)
	{
		const FText Words = GloamWatches::Outside(Weather, Watch);
		if (!Words.IsEmpty())
		{
			Tell(Words, GloamWatchesHarbourLocal::WordColour);
			Tell(FText::Format(LOCTEXT("Likely", "The next floor under open sky may well be the same. {0}"), GloamWatches::Advice(Weather)), GloamWatchesHarbourLocal::WordColour);
		}
	}
}

// ---------------------------------------------------------------- The part

namespace GloamWatchesHarbourLocal
{
	struct FHarbourPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartHarbour"; }
		virtual int32 Order() const override { return 91; }
		virtual void Opens() override { GloamBelow::Open(GloamBelow::EPart::Harbour); }
		virtual void Home(AGloamGameMode& Mode) override
		{
			if (GloamBelow::IsOpen(GloamBelow::EPart::Harbour)) { AGloamHarbourHours::Arrive(Mode); }
		}
		virtual void Leave(AGloamGameMode& Mode) override { GloamWatches::SetHome(nullptr); }
	};
	FHarbourPart HarbourPart;
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamWatchesHarbourLocal
{
	FAutoConsoleCommandWithWorldAndArgs FastCommand(TEXT("Gloam.Watches.Fast"), TEXT("At the harbor: from now on the light changes in two seconds instead of twenty"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (AGloamHarbourHours* Hours = GloamFindOne<AGloamHarbourHours>(World)) { Hours->Hurry(); }
		}));

	FAutoConsoleCommandWithWorldAndArgs HarbourCommand(TEXT("Gloam.Watches.Harbour"), TEXT("Gloam.Watches.Harbour None, Rain, Fog, Storm, Wind, HotSun or Snow: light and advice of this weather, until one goes below. Rain and snow themselves come with Gloam.Mooring"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			AGloamGameMode* Mode = AGloamGameMode::Get(World);
			const int64 Value = Args.Num() > 0 ? StaticEnum<EGloamWeather>()->GetValueByNameString(Args[0]) : INDEX_NONE;
			if (!Mode || !Mode->IsAtMooring() || Value < 0 || Value >= GloamCount<EGloamWeather>()) { return; }
			const EGloamWeather Which = static_cast<EGloamWeather>(Value);
			FGloamExtrasHand::Info(*Mode).Below.Weather = Which;
			if (UGloamUi* Ui = UGloamUi::Get(World)) { Ui->Toast(GloamWatches::Outside(Which, Mode->GetFloorInfo().Below.Watch), WordColour); Ui->Toast(GloamWatches::Advice(Which), WordColour); }
		}));
}
#endif

#undef LOCTEXT_NAMESPACE
