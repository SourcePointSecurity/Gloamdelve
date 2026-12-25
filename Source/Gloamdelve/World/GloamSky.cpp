#include "World/GloamSky.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamBelow.h"
#include "World/GloamAir.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamFloorParts.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamLayout.h"
#include "World/GloamSkyRules.h"
#include "World/GloamSkyThings.h"
#include "World/GloamWaters.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/HitResult.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamSky"

namespace GloamSkyLocal
{
	const FLinearColor Pale(0.72f, 0.88f, 1.f);
	const FRotator KeyUsually(-47.f, 104.f, 0.f);           // as AGloamFloorBuilder makes it
	constexpr int32 MostMasts = 7;

	// The look of the region as it was before the sky had a say in it, so that light can change over without building it anew.
	struct FBase
	{
		TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
		TWeakObjectPtr<UDirectionalLightComponent> Fill;
		TWeakObjectPtr<UDirectionalLightComponent> Key;
		FLinearColor Mist = FLinearColor::Black;
		FLinearColor FillColour = FLinearColor::White;
		FLinearColor KeyColour = FLinearColor::White;
		float Density = 0.03f;
		float FillLux = 2.f;
		float KeyLux = 2.f;
		float FillSoft = 1.f;                               // lamps that fail and the dials of the console
		float KeySoft = 1.f;
	};

	struct FState
	{
		bool bFloor = false;                                // a floor under open sky, with rules
		bool bHome = false;                                 // the harbour: seen, not felt
		EGloamSkyLight Hour = EGloamSkyLight::Roof;
		EGloamWeather Weather = EGloamWeather::None;
		EGloamWeather Before = EGloamWeather::None;
		float Turned = 1.f;                                 // 0 to 1, from Before to Weather
		float Open = 1.f;                                   // 1: the hero stands under the sky, 0: on a lower level
		float WindYaw = 0.f;
		float Clock = 0.f;
		float LookIn = 0.f;
		bool bTold = false;                                 // that it will turn
		TArray<FIntPoint> EdgeList;
		TSet<FIntPoint> Edges;
		TMap<FIntPoint, uint8> Gaps;
		TArray<FIntPoint> Masts;
		TWeakObjectPtr<const AGloamFoe> Going;              // is just being pushed over
	};

	FBase Base;
	FState State;

	// The suns and the fog outlive a floor, but not their world.
	void Forget() { State = FState(); }

	float Smooth(float Share) { return Share * Share * (3.f - 2.f * Share); }

	// Both weathers while one turns into the other.
	GloamSkyRules::FWeather Mixed()
	{
		const GloamSkyRules::FWeather& A = GloamSkyRules::Weather(State.Before);
		const GloamSkyRules::FWeather& B = GloamSkyRules::Weather(State.Weather);
		const float Share = Smooth(State.Turned);
		GloamSkyRules::FWeather Out = B;
		Out.Lux = FMath::Lerp(A.Lux, B.Lux, Share);
		Out.Grey = FMath::Lerp(A.Grey, B.Grey, Share);
		Out.Mist = FMath::Lerp(A.Mist, B.Mist, Share);
		return Out;
	}

	void ApplyColours()
	{
		UExponentialHeightFogComponent* Fog = Base.Fog.Get();
		UDirectionalLightComponent* Fill = Base.Fill.Get();
		UDirectionalLightComponent* Key = Base.Key.Get();
		if (!Fog || !Fill || !Key) { return; }
		if (!State.bFloor)
		{
			Key->SetRelativeRotation(KeyUsually);
			return;
		}
		const GloamSkyRules::FLight& Row = GloamSkyRules::Light(State.Hour);
		const GloamSkyRules::FWeather Air = Mixed();
		const float Share = Smooth(State.Open);
		const float Bright = Row.Key.R * 0.30f + Row.Key.G * 0.59f + Row.Key.B * 0.11f;
		const FLinearColor Cloudy(Bright * 0.92f, Bright * 0.98f, Bright * 1.06f);
		Key->SetLightColor(FMath::Lerp(Base.KeyColour, FMath::Lerp(Row.Key, Cloudy, Air.Grey), 0.92f * Share));
		Fill->SetLightColor(FMath::Lerp(Base.FillColour, Row.Fill, 0.85f * Share));
		Key->SetRelativeRotation(FRotator(FMath::Lerp(KeyUsually.Pitch, double(Row.Pitch), double(Share)), FMath::Lerp(KeyUsually.Yaw, double(Row.Yaw), double(Share)), 0.0));
		const float Fogged = GloamSky::Amount(EGloamWeather::Fog);
		// A little of the region stays in its air, or the edge of the sea would look the same everywhere.
		Fog->SetFogInscatteringColor(FMath::Lerp(Base.Mist, Row.Mist * (1.f + 0.9f * Fogged) + Base.Mist * 0.6f, Share));
		Fog->SetFogDensity(FMath::Lerp(Base.Density, Base.Density * 0.55f + Air.Mist, Share));
	}

	void ApplySuns()
	{
		UDirectionalLightComponent* Fill = Base.Fill.Get();
		UDirectionalLightComponent* Key = Base.Key.Get();
		if (!State.bFloor || !Fill || !Key) { return; }
		const GloamSkyRules::FLight& Row = GloamSkyRules::Light(State.Hour);
		const float Left = Mixed().Lux;
		const float Share = Smooth(State.Open);
		Key->SetIntensity(FMath::Lerp(Base.KeyLux, Row.KeyLux * Left * Base.KeySoft, Share));
		// Clouds take from the sun and give a part of it back from everywhere.
		Fill->SetIntensity(FMath::Lerp(Base.FillLux, Row.FillLux * FMath::Lerp(1.f, Left, 0.35f) * Base.FillSoft, Share));
	}

	void SetAir()
	{
		using GloamAir::EFrom;
		if (!State.bFloor) { return; }
		const float Windy = GloamSky::Amount(EGloamWeather::Wind) * GloamSkyRules::Weather(EGloamWeather::Wind).Wind * GloamSkyRules::Gust(State.Clock);
		GloamAir::Blow(EFrom::Weather, Windy > 5.f ? FRotator(0.0, State.WindYaw, 0.0).Vector() * Windy : FVector::ZeroVector);
		GloamAir::Veil(EFrom::Weather, GloamSky::Now() == EGloamWeather::Fog ? GloamSkyRules::Weather(EGloamWeather::Fog).Sight : 0.f);
	}

	void Say(const AGloamGameMode& Mode, const FText& Words) { if (UGloamUi* Ui = UGloamUi::Get(&Mode)) { Ui->Toast(Words, Pale); } }

	void TurnTo(AGloamGameMode& Mode, EGloamWeather Next)
	{
		FGloamBelowFacts& Below = FGloamExtrasHand::Info(Mode).Below;
		Below.Weather = Next;
		Below.NextWeather = EGloamWeather::None;
		Below.TurnsIn = 0.f;
		State.Before = State.Turned >= 0.5f ? State.Weather : State.Before;
		State.Weather = Next;
		State.Turned = 0.f;
		State.bTold = false;
		const FText Rule = GloamSkyRules::RuleOf(Next);
		Say(Mode, Rule.IsEmpty() ? LOCTEXT("Clears", "The sky clears.") : Rule);
	}

	void OpenEdges(AGloamGameMode& Mode)
	{
		FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
		State.EdgeList = GloamSkyRules::Edges(Layout, FGloamExtrasHand::Info(Mode).Seed);
		for (const FIntPoint& C : State.EdgeList) { Layout.Cells[C.Y * Layout.Width + C.X] = EGloamCell::Blocked; }
		State.Edges.Append(State.EdgeList);
	}
}

// ---------------------------------------------------------------- What others ask

EGloamWeather GloamSky::Now()
{
	using namespace GloamSkyLocal;
	if (!State.bFloor || State.Open < 0.5f) { return EGloamWeather::None; }
	return State.Turned >= 0.5f ? State.Weather : State.Before;
}

bool GloamSky::IsWet() { return GloamSkyRules::Weather(Now()).bWet; }
float GloamSky::Stay(EGloamElement Element, float Seconds) { return GloamSkyRules::Stay(Now(), Element, Seconds); }

FVector GloamSky::Carry(const FVector& Flight)
{
	const FVector Wind = GloamAir::Wind();
	return Wind.IsZero() ? FVector::ZeroVector : GloamSkyRules::Carry(Wind, static_cast<float>(Flight.Size2D()));
}

bool GloamSky::Drift(AActor& Lying, EGloamElement Element, float DeltaTime)
{
	const FVector Way = GloamSkyRules::Drift(GloamAir::Wind(), Element) * FMath::Min(DeltaTime, 0.1f);
	const AGloamGameMode* Mode = Way.IsNearlyZero(0.01) ? nullptr : AGloamGameMode::Get(&Lying);
	if (!Mode) { return false; }
	const FVector From = Lying.GetActorLocation();
	// Over the edge it is out of the world: a patch stops at the rail, where it lies until it is over.
	if (!Mode->IsWalkable(From + Way)) { return false; }
	Lying.SetActorLocation(From + Way);
	return true;
}

bool GloamSky::InSight(const FVector& From, const FVector& To, bool bAlways)
{
	const float Far = GloamAir::Sight();
	return Far <= 0.f || bAlways || FVector::DistSquared2D(From, To) <= FMath::Square(double(Far));
}

float GloamSky::FoeTaste(const FGloamFloorInfo& Info, EGloamFoeKind Kind)
{
	return Info.Below.IsOpenSky() ? GloamSkyRules::FoeTaste(Info.Below.Light, Info.Below.Weather, Kind) : 1.f;
}

bool GloamSky::IsOutside() { return GloamSkyLocal::State.bFloor; }
bool GloamSky::IsEdge(const FIntPoint& Cell) { return GloamSkyLocal::State.bFloor && GloamSkyLocal::State.Edges.Contains(Cell); }

bool GloamSky::IsGap(const FIntPoint& Cell, int32 Side)
{
	const uint8* Sides = GloamSkyLocal::State.bFloor && Side >= 0 && Side < 4 ? GloamSkyLocal::State.Gaps.Find(Cell) : nullptr;
	return Sides && (*Sides & GloamSkyRules::SideBit[Side]) != 0;
}

float GloamSky::Amount(EGloamWeather Which)
{
	using namespace GloamSkyLocal;
	if (!State.bFloor && !State.bHome) { return 0.f; }
	const float Share = Smooth(State.Turned);
	return ((State.Weather == Which ? Share : 0.f) + (State.Before == Which ? 1.f - Share : 0.f)) * Smooth(State.Open);
}

float GloamSky::OpenNow() { return GloamSkyLocal::State.Open; }
EGloamSkyLight GloamSky::HourOf() { return GloamSkyLocal::State.Hour; }
const TMap<FIntPoint, uint8>& GloamSky::GapsNow() { return GloamSkyLocal::State.Gaps; }
float GloamSky::WarnGlow() { return GloamAir::Sight() > 0.f ? 2.2f : 1.f; }

// ---------------------------------------------------------------- Over the edge

bool GloamSky::PushedOver(AGloamCreature& Who, const FHitResult& Block, const FVector& Push)
{
	using namespace GloamSkyLocal;
	if (!State.bFloor || State.Gaps.Num() == 0) { return false; }
	AGloamFoe* Foe = ::Cast<AGloamFoe>(&Who);
	const AGloamGameMode* Mode = Foe ? AGloamGameMode::Get(Foe) : nullptr;
	if (!Mode || !Mode->IsFloorReady() || !Foe->IsUp()) { return false; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector Here = Foe->GetActorLocation();
	const FIntPoint Cell = Info.WorldToCell(Here);
	const uint8* Sides = State.Gaps.Find(Cell);
	if (!Sides) { return false; }
	for (int32 Side = 0; Side < 4; ++Side)
	{
		if ((*Sides & GloamSkyRules::SideBit[Side]) == 0) { continue; }
		const FVector Out(GloamSkyRules::Ways[Side].X, GloamSkyRules::Ways[Side].Y, 0.0);
		if ((Block.Normal | Out) > -0.7) { continue; }                      // something else stood in the way
		const float Speed = static_cast<float>(Push | Out);
		const FGloamFoeInfo& Row = GloamRules::Foe(Foe->GetKind());
		const bool bWings = Foe->GetKind() == EGloamFoeKind::CinderMoth || Foe->GetKind() == EGloamFoeKind::StarOwl || Foe->GetKind() == EGloamFoeKind::InkRay || Foe->GetKind() == EGloamFoeKind::BellJelly;
		const bool bSpecial = Foe->IsBoss() || Foe->IsElite() || Foe->IsKept() || Foe->IsBuried() || bWings || Row.Speed <= 0.f;
		if (!GloamSkyRules::GoesOver(Row.CapsuleRadius, Speed, bSpecial)) { return false; }
		// It falls here, at the rim, so what it carried stays on the floor. Only its body goes down.
		State.Going = Foe;
		Foe->MarkRaised();                                                  // nobody calls it back from down there
		AActor* Causer = Foe->GetHarm().Hero > 0.f ? AGloamWizard::Find(Foe) : nullptr;
		FGloamSkyHand::Fell(*Foe, Causer);
		if (AGloamSky* Sky = AGloamSky::Find(Foe)) { Sky->SendOver(*Foe, Out, Speed); }
		State.Going.Reset();
		return true;
	}
	return false;
}

bool GloamSky::IsGoingOver(const AGloamFoe& Who) { return GloamSkyLocal::State.Going.Get() == &Who; }

// ---------------------------------------------------------------- The picture

void GloamSky::Tone(bool bHome, UExponentialHeightFogComponent& Fog, UPostProcessComponent& Post, UDirectionalLightComponent& Fill, UDirectionalLightComponent& Key)
{
	using namespace GloamSkyLocal;
	Base.Fog = &Fog;
	Base.Fill = &Fill;
	Base.Key = &Key;
	Base.Mist = Fog.FogInscatteringLuminance;
	Base.Density = Fog.FogDensity;
	Base.FillColour = Fill.GetLightColor();
	Base.KeyColour = Key.GetLightColor();
	if (!bHome && State.bFloor) { Post.Settings.AutoExposureBias += GloamSkyRules::Light(State.Hour).Bias; }
	ApplyColours();
}

void GloamSky::Suns(bool bHome, float Soft, float TuneFill, float TuneKey, UDirectionalLightComponent& Fill, UDirectionalLightComponent& Key)
{
	using namespace GloamSkyLocal;
	Base.FillLux = Fill.Intensity;
	Base.KeyLux = Key.Intensity;
	Base.FillSoft = Soft * TuneFill;
	Base.KeySoft = Soft * TuneKey;
	if (!bHome) { ApplySuns(); }
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamSkyLocal
{
	struct FSkyPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartSky"; }
		virtual int32 Order() const override { return 10; }

		virtual void Opens() override
		{
			GloamBelow::Open(GloamBelow::EPart::Sky);
			GloamBelow::Open(GloamBelow::EPart::Weather);
		}

		// Before the builder begins: it asks for the light, the edge and later the gaps.
		virtual void Shape(AGloamGameMode& Mode) override
		{
			Forget();
			const FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			if (!Info.Below.IsOpenSky()) { return; }
			State.bFloor = true;
			State.Hour = Info.Below.Light;
			State.Weather = State.Before = Info.Below.Weather;
			State.WindYaw = Info.Below.WindYaw;
			if (!Info.Below.HasOwnPlan()) { OpenEdges(Mode); }
		}

		virtual void Keep(AGloamGameMode& Mode) override
		{
			if (!State.bFloor || FGloamExtrasHand::Info(Mode).Below.HasOwnPlan()) { return; }
			const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
			// Somebody after us may have built where we had opened.
			for (auto It = State.Edges.CreateIterator(); It; ++It) { if (Layout.At(*It) != EGloamCell::Blocked) { It.RemoveCurrent(); } }
			State.Gaps = GloamSkyRules::Gaps(Layout, State.Edges, Layout.Seed);
			FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(Mode);
			// The same ground with every pond and every water of the machine at its highest: a mast may cut nothing off there either.
			FGloamFlowGrid High = Flow;
			const FGloamLies& Lies = GloamWaters::Now();
			for (int32 Index = 0; Index < Lies.Shut.Num() && Index < Layout.Cells.Num(); ++Index)
			{
				if (Lies.IsShut(Index) || Lies.IsBehind(Index)) { High.SetDeep(FIntPoint(Index % Layout.Width, Index / Layout.Width), true); }
			}
			for (const FIntPoint& C : GloamSkyRules::Masts(Layout, Layout.Seed))
			{
				if (State.Masts.Num() >= MostMasts) { break; }
				const FGloamFlowGrid::FMark Before = High.Save();
				High.BlockCell(C);
				if (!High.IsWhole(Layout.Start)) { High.Restore(Before); continue; }
				const FGloamFlowGrid::FMark Was = Flow.Save();
				Flow.BlockCell(C);
				if (!Flow.IsWhole(Layout.Start)) { Flow.Restore(Was); High.Restore(Before); continue; }
				FGloamExtrasHand::KeepClear(Mode, C);
				State.Masts.Add(C);
			}
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (!State.bFloor) { return; }
			if (AGloamSky* Sky = AGloamSky::Arrive(Mode, false)) { Sky->PutMasts(State.Masts); }
		}

		// Its light belongs to the hours (World/GloamWatches); rain, snow and wind are ours there too, but nobody feels them.
		virtual void Home(AGloamGameMode& Mode) override
		{
			Forget();
			const FGloamBelowFacts& Below = FGloamExtrasHand::Info(Mode).Below;
			if (Below.Weather == EGloamWeather::None) { return; }
			State.bHome = true;
			State.Hour = Below.Light;
			State.Weather = State.Before = Below.Weather;
			State.WindYaw = Below.WindYaw;
			AGloamSky::Arrive(Mode, true);
		}

		virtual void Ready(AGloamGameMode& Mode) override
		{
			if (!State.bFloor) { return; }
			const FGloamBelowFacts& Below = FGloamExtrasHand::Info(Mode).Below;
			State.WindYaw = Below.WindYaw;                  // the Salt Stair turns it to its own wind after our Shape
			const FText Rule = GloamSkyRules::RuleOf(Below.Weather);
			Say(Mode, Rule.IsEmpty() ? FText::Format(LOCTEXT("Out", "{0} under open sky."), GloamBelow::Name(Below.Light)) : FText::Format(LOCTEXT("OutIn", "{0}. {1}"), GloamBelow::Name(Below.Light), Rule));
			SetAir();
			if (AGloamSky* Sky = AGloamSky::Find(&Mode)) { Sky->LayTrails(); }
		}

		virtual void Tick(AGloamGameMode& Mode, float DeltaTime) override
		{
			if (!State.bFloor) { return; }
			FGloamBelowFacts& Below = FGloamExtrasHand::Info(Mode).Below;
			State.Clock += DeltaTime;

			// Somebody else may have changed it: the console, or a machine.
			if (Below.Weather != State.Weather) { TurnTo(Mode, Below.Weather); }
			if (Below.TurnsIn > 0.f)
			{
				// Not into the middle of a boss fight. What has been said comes.
				if (State.bTold || !Mode.GetBoss()) { Below.TurnsIn = FMath::Max(0.f, Below.TurnsIn - DeltaTime); }
				if (Below.TurnsIn <= 0.f) { TurnTo(Mode, Below.NextWeather); }
				else if (!State.bTold && Below.TurnsIn <= GloamSkyRules::TurnTold)
				{
					State.bTold = true;
					const FText Seconds = FText::AsNumber(FMath::CeilToInt32(Below.TurnsIn));
					Say(Mode, Below.NextWeather == EGloamWeather::None ? FText::Format(LOCTEXT("WillClear", "The sky will clear in {0} seconds."), Seconds)
						: FText::Format(LOCTEXT("WillTurn", "The weather turns in {0} seconds: {1}."), Seconds, GloamBelow::Name(Below.NextWeather)));
					const AGloamWizard* Hero = AGloamWizard::Find(&Mode);
					UGloamFx* Fx = UGloamFx::Get(&Mode);
					if (Fx && Hero) { Fx->Cue(Below.NextWeather == EGloamWeather::Storm ? EGloamCue::ThunderFar : EGloamCue::WindGust, Hero->GetActorLocation()); }
				}
			}

			// A lower level is under a roof. Stairs go down with the light, not from one frame to the next.
			const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
			const AGloamWizard* Hero = AGloamWizard::Find(&Mode);
			const bool bOut = !Hero || Layout.Levels.IsFlat() || Layout.Levels.LevelOf(Mode.GetFloorInfo().WorldToCell(Hero->GetActorLocation())) == 0;
			const float WasOpen = State.Open;
			const float WasTurned = State.Turned;
			State.Open = FMath::FInterpConstantTo(State.Open, bOut ? 1.f : 0.f, DeltaTime, 0.9f);
			State.Turned = FMath::Min(1.f, State.Turned + DeltaTime / GloamSkyRules::TurnTakes);
			SetAir();
			State.LookIn -= DeltaTime;
			const bool bChanges = WasOpen != State.Open || WasTurned != State.Turned;
			const bool bEnds = bChanges && (State.Open <= 0.f || State.Open >= 1.f) && State.Turned >= 1.f;
			if (bEnds || (bChanges && State.LookIn <= 0.f))
			{
				State.LookIn = 0.08f;
				ApplyColours();
				ApplySuns();
			}
		}

		virtual void Leave(AGloamGameMode& Mode) override
		{
			Forget();
			ApplyColours();                                 // the sun back to where every roof has it
		}

		virtual uint32 Mark(const AGloamGameMode& Mode) const override
		{
			const FGloamBelowFacts& Below = Mode.GetFloorInfo().Below;
			return static_cast<uint32>(Below.Weather) * 16u + static_cast<uint32>(Below.NextWeather);
		}
	};
	FSkyPart SkyPart;
}

#undef LOCTEXT_NAMESPACE
