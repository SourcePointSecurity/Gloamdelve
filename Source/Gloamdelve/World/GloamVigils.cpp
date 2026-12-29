#include "World/GloamVigils.h"
#if !UE_BUILD_SHIPPING
#include "Gloamdelve.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif

#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Rules/GloamAtlas.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamFloorMenu.h"
#include "Rules/GloamParts.h"
#include "World/GloamFloorParts.h"
#include "World/GloamHatches.h"
#include "World/GloamLayout.h"
#include "World/GloamUsable.h"
#include "World/GloamWaters.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "GloamVigils"

GloamVigils::FSite GloamVigils::Fit(const FGloamLayout& Layout, int32 RoomIndex, const TSet<FIntPoint>& Taken, FIntPoint Required)
{
	if (RoomIndex == Layout.StartRoom || RoomIndex == Layout.ExitRoom || !Layout.Rooms.IsValidIndex(RoomIndex)) { return {}; }
	const FGloamRoom& Room = Layout.Rooms[RoomIndex];
	if (Room.bHub || Room.Set >= EGloamRoomSet::Whale || Room.Cells.Num() < 11 || Room.Cells.Contains(Layout.EventCell)) { return {}; }
	// The whole ring fits a clear three by three square. Neither the beacon nor its halo has collision.
	for (int32 Index = -1; Index < Room.Cells.Num(); ++Index)
	{
		const FIntPoint Centre = Index < 0 ? Room.Centre : Room.Cells[Index];
		if (Required.X >= 0 && Centre != Required) { continue; }
		bool bFits = true;
		for (int32 Side = 0; Side < 9 && bFits; ++Side)
		{
			const FIntPoint C = Centre + FIntPoint(Side % 3 - 1, Side / 3 - 1);
			bFits = Layout.At(C) == EGloamCell::Room && Layout.Levels.IsSame(Centre, C) && !Taken.Contains(C);
			// A moving ring must never lead a player into a trap or over a
			// staircase. A saved encounter keeps its original seat.
			if (bFits && Required.X < 0)
			{
				bFits = !Layout.Levels.IsMouth(C, 1) && !GloamWaters::NearHazard(Layout, C)
					&& !Layout.Ways.Hatches.Contains(C) && !Layout.Ways.Kept.Contains(C);
			}
		}
		if (!bFits) { continue; }

		FSite Out;
		Out.Centre = Centre;
		// Entry points are in this same room, at least two steps from the beacon.
		for (const FIntPoint& C : Room.Cells)
		{
			const int32 Far = FMath::Square(C.X - Centre.X) + FMath::Square(C.Y - Centre.Y);
			if (Far >= 4 && Far <= 10 && !Taken.Contains(C) && Layout.IsOpen(C) && Layout.Levels.IsSame(Centre, C)) { Out.Edges.Add(C); }
		}
		if (Out.Found()) { return Out; }
	}
	return {};
}

float GloamVigils::RingHeight(const FGloamFloorInfo& Info, FIntPoint Centre)
{
	// The full circle can cross a cell boundary even if the statue is dry.
	// Read the changing water depths so machines can flood and drain a bay.
	float High = 0.f;
	if (!Info.Below.Water.IsEmpty())
	{
		for (int32 Side = 0; Side < 9; ++Side)
		{
			const FIntPoint At = Centre + FIntPoint(Side % 3 - 1, Side / 3 - 1);
			if (!Info.InGrid(At)) { continue; }
			const EGloamWater Depth = Info.Below.WaterAt(Info.ToIndex(At));
			if (Depth == EGloamWater::Deep) { High = GloamWaters::HeightOf(EGloamLie::Deep); break; }
			if (Depth == EGloamWater::Knee) { High = GloamWaters::HeightOf(EGloamLie::Knee); }
		}
	}
	return FMath::Max(12.f, High + 8.f);
}

GloamVigils::EMotion GloamVigils::Motion(int32 Seed)
{
	return static_cast<EMotion>(HashCombine(static_cast<uint32>(Seed), 0x4C414D50u) % static_cast<uint32>(EMotion::Count));
}

GloamVigils::EMotion GloamVigils::SavedMotion(EMotion Chosen, int32 Path)
{
	// Path is one-based. Earlier vigils used the same seed modulo three, with no path field.
	if (Path < 1 || Path > static_cast<int32>(EMotion::Count)) { return static_cast<EMotion>(static_cast<int32>(Chosen) % 3); }
	return static_cast<EMotion>(Path - 1);
}

float GloamVigils::Credit(float Total, float Gold)
{
	if (!FMath::IsFinite(Total) || !FMath::IsFinite(Gold)) { return 0.f; }
	return FMath::Clamp(Gold, 0.f, FMath::Clamp(Total, 0.f, BonusTime));
}

int32 GloamVigils::Stock(float Gold) { return Materials + (Credit(Duration, Gold) >= BonusTime ? 1 : 0); }

GloamVigils::FCircle GloamVigils::Circle(EMotion Pattern, float Held)
{
	const float Progress = FMath::Clamp(Held / Duration, 0.f, 1.f);
	FCircle Area;
	const float Angle = Progress * 2.f * PI;
	if (Pattern == EMotion::Closing) { Area.Radius = FMath::Lerp(515.f, 230.f, Progress); }
	if (Pattern == EMotion::Orbit)
	{
		// One revolution. The circle stops moving if the hero leaves it. Nothing can run away from a returning player.
		const float Radial = 280.f * FMath::Min(1.f, 4.f * Progress);
		Area.Offset = FVector(FMath::Cos(Angle) * Radial, FMath::Sin(Angle) * Radial, 0.0);
		Area.Radius = 245.f;
	}
	else if (Pattern == EMotion::Tide)
	{
		const float Reach = 299.f * FMath::Sin(Angle);
		Area.Offset = FVector(Reach * 0.707, -Reach * 0.707, 0.0);
		Area.Radius = 232.f;
	}
	else if (Pattern == EMotion::Crossing)
	{
		Area.Offset = FVector(255.f * FMath::Sin(Angle), 148.f * FMath::Sin(2.f * Angle), 0.0);
		Area.Radius = 235.f;
	}
	else if (Pattern == EMotion::Pulse)
	{
		Area.Offset = FVector(105.f * FMath::Sin(Angle), 65.f * FMath::Sin(2.f * Angle), 0.0);
		Area.Radius = 340.f + 105.f * FMath::Cos(3.f * Angle);
	}
	return Area;
}

float GloamVigils::Advance(float Held, float Seconds, bool bInside)
{
	return FMath::Clamp(Held + (bInside ? FMath::Clamp(Seconds, 0.f, 0.25f) : 0.f), 0.f, Duration);
}

int32 GloamVigils::WavesDue(float Held) { return Held >= 5.f ? 2 : Held >= 1.f ? 1 : 0; }

namespace GloamVigilPartLocal
{
	using GloamVigils::FSite;

	struct FPart final : FGloamFloorPart
	{
		FSite Plan;
		TWeakObjectPtr<AGloamVigil> Beacon;

		virtual const char* Id() const override { return "PartVigil"; }
		virtual int32 Order() const override { return 180; }

		virtual void Keep(AGloamGameMode& Mode) override
		{
			Plan = FSite();
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			const UGloamGameInstance* Game = UGloamGameInstance::Get(&Mode);
			const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
			if (!Game || !Hero || Game->IsLent() || Info.IsMooring() || Info.bBossFloor || Info.Below.HasOwnPlan()
				|| !GloamAtlas::IsDeep(Info.Biome) || GloamChart::StepOf(Info.Floor) != 3) { return; }
			FIntPoint Required(-1, -1);
			if (FGloamExtrasHand::IsReopening(Mode))
			{
				if (FGloamExtrasHand::KeptInt(Mode, Id(), "Present") != 1) { return; }
				Required = FIntPoint(FGloamExtrasHand::KeptInt(Mode, Id(), "X"), FGloamExtrasHand::KeptInt(Mode, Id(), "Y"));
				if (!Info.InGrid(Required)) { return; }
			}
			else
			{
				const auto Menu = GloamHatches::MenuOf(Hero->Data(), Info.Floor, Info.Seed);
#if !UE_BUILD_SHIPPING
				if (FParse::Param(FCommandLine::Get(),TEXT("GloamTraceRegions")))
				{
					UE_LOG(LogGloam, Display, TEXT("VIGIL plan floor %d plain %d, %d extras and %d fishing of %d, %d waiting"),
						Info.Floor, int32(Menu.bPlain), Menu.Extras.Num(), int32(Info.Below.bFishing), int32(GloamFloorMenu::MostExtras), Hero->Data().Ways.Waiting.Num());
				}
#endif
				if (Menu.bPlain || Menu.Extras.Num() + (Info.Below.bFishing ? 1 : 0) >= GloamFloorMenu::MostExtras) { return; }
			}

			const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
			const TSet<FIntPoint>* Taken = FGloamExtrasHand::Taken(Mode);
			if (!Taken || Layout.Rooms.IsEmpty()) { return; }
			const TArray<int32> Busy = FGloamExtrasHand::BusyRooms(Mode);
			const int32 First = static_cast<int32>(static_cast<uint32>(Info.Seed) % Layout.Rooms.Num());
			for (int32 Index = 0; Index < Layout.Rooms.Num(); ++Index)
			{
				const int32 Room = (First + Index) % Layout.Rooms.Num();
				if (Busy.Contains(Room) || FGloamExtrasHand::IsQuiet(Mode, Room)) { continue; }
				FSite Fit = GloamVigils::Fit(Layout, Room, *Taken, Required);
				if (!Fit.Found()) { continue; }
				if (Info.Below.WaterAt(Info.ToIndex(Fit.Centre)) == EGloamWater::Deep) { continue; }
				Plan = MoveTemp(Fit);
				break;
			}
#if !UE_BUILD_SHIPPING
			if (FParse::Param(FCommandLine::Get(),TEXT("GloamTraceRegions")))
			{
				UE_LOG(LogGloam, Display, TEXT("VIGIL rooms floor %d of %d, %d busy, %d reserved tiles, found %d"),
					Info.Floor, Layout.Rooms.Num(), Busy.Num(), Taken->Num(), Plan.Found()?1:0);
			}
#endif
			if (!Plan.Found()) { return; }
			TArray<FIntPoint> Open;
			for (int32 Side = 0; Side < 9; ++Side) { Open.Add(Plan.Centre + FIntPoint(Side % 3 - 1, Side / 3 - 1)); }
			Open.Add(Plan.Edges[0]);
			Open.Add(Plan.Edges.Last());
			FGloamExtrasHand::TakeCells(Mode, Open);
			FGloamExtrasHand::LeaveOpen(Mode, Open);
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (Plan.Found() && Mode.GetWorld())
			{
				Beacon = Mode.GetWorld()->SpawnActor<AGloamVigil>();
				if (AGloamVigil* Live = Beacon.Get()) { Live->PlaceIn(Mode, Plan); }
			}
		}

		virtual void Tick(AGloamGameMode& Mode, float Seconds) override { if (AGloamVigil* Live = Beacon.Get()) { Live->Step(Seconds); } }
		virtual void Leave(AGloamGameMode& Mode) override { Plan = FSite(); Beacon.Reset(); }
		virtual FText Line(const AGloamGameMode& Mode) const override { return Beacon.IsValid() ? Beacon->Objective() : FText::GetEmpty(); }
		virtual float Bar(const AGloamGameMode& Mode) const override { return Beacon.IsValid() ? Beacon->Bar() : -1.f; }
		virtual uint32 Mark(const AGloamGameMode& Mode) const override { return Beacon.IsValid() ? Beacon->Stamp() : 0u; }

		virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override
		{
			FVector At;
			if (Beacon.IsValid() && Beacon->Mark(At)) { Out.Add(At); }
		}

		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
		{
			if (!Beacon.IsValid()) { return; }
			Out.Row();
			Out.Int("Present", 1);
			Out.Int("X", Plan.Centre.X);
			Out.Int("Y", Plan.Centre.Y);
			Out.Flag("Lit", Beacon->WasLit());
			Out.Int("Waves", Beacon->WavesRaised());
			Out.Real("Held", Beacon->HeldFor());
			Out.Int("Path", Beacon->PathId());
			Out.Real("Gold", Beacon->EarnedTime());
		}

		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override
		{
			if (!Beacon.IsValid()) { return; }
			const auto State = In.Row(Id(), 0);
			Beacon->ReadPath(State.Int32("Path"));
			Beacon->Resume(State.Real("Held"), State.Int32("Waves"), State.Flag("Lit"), State.Real("Gold"));
		}
	};
	static FPart Vigil;
}

void AGloamVigil::PlaceIn(AGloamGameMode& InMode, const GloamVigils::FSite& Site)
{
	Mode = &InMode;
	SetActorTickEnabled(false); // The floor-part clock pauses with gameplay.
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	const GloamAtlas::FLand* Land = GloamAtlas::Find(Info.Biome);
	if (!Land) { return; }
	Centre = Info.CellToWorld(Site.Centre);
	RingZ = GloamVigils::RingHeight(Info, Site.Centre);
	Pattern = GloamVigils::Motion(Info.Seed);
	LightColour = Land->Lamp;
	for (const FIntPoint& Cell : Site.Edges) { Edges.Add(Info.CellToWorld(Cell)); }
	Handle = MakeHandle(Centre, LOCTEXT("Use", "Light the vigil"), 235.f);
	if (!Handle) { return; }
	Handle->OnUsed.BindUObject(this, &AGloamVigil::Light);
	Figure = MakeSeat(nullptr, Centre + FVector(0.0, 0.0, RingZ + 14.0), 225.f, FVector(0.29));
	UStaticMeshComponent* Statue = MakeBody(Figure, GloamAtlas::Landmark(Info.Biome));
	Statue->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Statue->SetCanEverAffectNavigation(false);
	Halo = MakeSeat(nullptr, Centre + FVector(0.0, 0.0, RingZ), 0.f);
	UStaticMeshComponent* Ring = MakeBody(Halo, TEXT("SM_FxRing"));
	Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ring->SetCanEverAffectNavigation(false);
	Ring->SetCastShadow(false);
	if (UMaterialInstanceDynamic* Skin = Ring->CreateDynamicMaterialInstance(0))
	{
		UGloamAssets::Paint(Skin, FLinearColor(0.18f, 0.93f, 0.76f), 2.7f);
	}
	Inner = MakeSeat(nullptr, Centre + FVector(0.0, 0.0, RingZ + 3.0), 0.f);
	UStaticMeshComponent* GoldRing = MakeBody(Inner, TEXT("SM_FxRing"));
	GoldRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GoldRing->SetCanEverAffectNavigation(false);
	GoldRing->SetCastShadow(false);
	if (UMaterialInstanceDynamic* Skin = GoldRing->CreateDynamicMaterialInstance(0))
	{
		UGloamAssets::Paint(Skin, FLinearColor(1.f, 0.58f, 0.075f), 3.1f);
	}
	Beacon = MakeLight(nullptr, Centre + FVector(0.0, 0.0, 186.0), LightColour, 12.f, 650.f);
	ShowCircle();
}

void AGloamVigil::ShowCircle()
{
	if (!Halo) { return; }
	const GloamVigils::FCircle Area = GloamVigils::Circle(Pattern, Held);
	const double Scale = Active() ? Area.Radius / 50.0 : 1.8;
	Halo->SetRelativeScale3D(FVector(Scale, Scale, 1.0));
	Halo->SetRelativeLocation(Centre + (Active() ? Area.Offset : FVector::ZeroVector) + FVector(0.0, 0.0, RingZ));
	if (Inner)
	{
		const bool bAttend = Active() && InGold < GloamVigils::BonusTime;
		if (Inner->IsVisible() != bAttend) { Inner->SetVisibility(bAttend, true); }
		if (bAttend)
		{
			const double Radius = Area.GoldRadius() / 50.0;
			Inner->SetRelativeScale3D(FVector(Radius, Radius, 1.0));
			Inner->SetRelativeLocation(Centre + Area.Offset + FVector(0.0, 0.0, RingZ + 3.0));
		}
	}
}

void AGloamVigil::Resume(float Seconds, int32 Waves, bool bWasLit, float Gold)
{
	bLit = bWasLit;
	Held = bLit && FMath::IsFinite(Seconds) ? FMath::Clamp(Seconds, 0.f, GloamVigils::Duration) : 0.f;
	Raised = FMath::Clamp(Waves, 0, GloamVigils::WavesDue(Held));
	InGold = GloamVigils::Credit(Held, Gold);
	if (Handle) { Handle->SetReady(!bLit); }
	if (Halo) { Halo->SetVisibility(!bLit || Active(), true); }
	if (Beacon) { Beacon->SetIntensity(Active() ? 30.f : bLit ? 2.f : 12.f); }
	if (Figure && bLit && !Active()) { Figure->SetRelativeLocation(Centre + FVector(0.0, 0.0, RingZ - 12.f)); }
	ShowCircle();
}

void AGloamVigil::Light(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (bLit || !Mode || !Mode->IsFloorReady() || !Wizard || !Wizard->IsUp() || Thing != Handle) { return; }
	Resume(0.f, 0, true);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::LampLit, Centre);
		Fx->Motes(EGloamMote::Star, Centre, FVector::UpVector, 24, 260.f, 0.6f, 1.2f, LightColour);
	}
	Tell(LOCTEXT("Hold", "Stay in the light for 9s. Hold gold for 5s to earn an extra part."), FLinearColor(0.45f, 1.f, 0.85f));
}

void AGloamVigil::Rise(const FVector& HeroAt)
{
	if (!Mode || Edges.IsEmpty()) { return; }
	// Keep a body and a full dodge between the hero and every arrival.
	TArray<FVector> Spots;
	const int32 Limit = Raised == 1 ? 2 : 3;
	for (int32 Index = 0; Index < Edges.Num() && Spots.Num() < Limit; ++Index)
	{
		const FVector& At = Edges[Raised == 1 ? Index : Edges.Num() - 1 - Index];
		if (FVector::DistSquared2D(HeroAt, At) < 750.0 * 750.0 || !Mode->IsWalkable(At)) { continue; }
		Spots.Add(At);
	}
	if (Spots.IsEmpty()) { return; }
	FGloamExtrasHand::InTurn(*Mode, 0x56470 + Raised, [&]()
	{
		FGloamExtrasHand::Rise(*Mode, Spots, Raised == 1 ? 2.6f : 3.9f, true, Spots.Num(), 0.86f, true);
	});
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::WispChime, Centre, Raised == 1 ? 0.82f : 1.12f);
		for (const FVector& Spot : Spots) { Fx->Beam(Centre + FVector(0.0, 0.0, 140.0), Spot, 6.f, 0.35f, EGloamElement::Brine); }
	}
}

void AGloamVigil::Finish()
{
	if (!Mode) { return; }
	Resume(GloamVigils::Duration, 2, true, InGold);
	const EGloamPart Part = GloamParts::OfRegion(Mode->GetFloorInfo().Biome);
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this))
	{
		int32 Received = 0;
		Hero->Change([&](FGloamHeroSave& Data)
		{
			Received = FMath::Min(GloamVigils::Stock(InGold), GloamParts::Most - GloamParts::Have(Data, Part));
			GloamParts::Add(Data, Part, Received);
			return Received > 0;
		});
		Tell(Received > 0 ? FText::Format(LOCTEXT("Earned", "Vigil kept    +{0} {1}"), Received, GloamParts::Name(Part))
			: LOCTEXT("Kept", "Vigil kept"), LightColour);
	}
	FGloamExtrasHand::InTurn(*Mode, 0x56473, [&]() { Mode->DropLoot(Centre, 1, 0.12f, EGloamRarity::Gilded); });
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::ContractDone, Centre);
		Fx->Ring(Centre, 640.f, 0.7f, EGloamElement::Brine);
		Fx->Motes(EGloamMote::Glint, Centre, FVector::UpVector, 46, 480.f, 0.85f, 1.45f, LightColour);
	}
}

void AGloamVigil::Step(float Seconds)
{
	if (!Mode || !Handle || !Mode->IsFloorReady() || (bLit && !Active())) { return; }
	const AGloamWizard* Wizard = GetHero();
	if (!Wizard) { return; }
	const FVector HeroAt = Wizard->GetActorLocation();
	bNear = FVector::DistSquared2D(HeroAt, Centre) < 1850.0 * 1850.0;
	if (!bNear) { return; }
	const auto& Info = Mode->GetFloorInfo();
	const float Target = GloamVigils::RingHeight(Info, Info.WorldToCell(Centre));
	if (RingZ != Target)
	{
		// Raise the paint before a wave reaches it and follow the receding water.
		RingZ = FMath::Max(Target, RingZ - 24.f * Seconds);
		ShowCircle();
	}
	Pulse = FMath::Fmod(Pulse + Seconds, 60.f);
	Figure->SetRelativeLocation(Centre + FVector(0.0, 0.0, RingZ + 14.0 + 9.0 * FMath::Sin(Pulse * 2.f)));
	Figure->SetRelativeRotation(FRotator(0.0, 225.0 + Pulse * 18.0, 0.0));
	NextSpark -= Seconds;
	if (NextSpark <= 0.f)
	{
		NextSpark = Active() ? 0.22f : 0.75f;
		if (UGloamFx* Fx = GetFx())
		{
			const FVector Light = Centre + GloamVigils::Circle(Pattern, Held).Offset;
			Fx->Motes(GloamAtlas::Drift(Mode->GetFloorInfo().Biome), Light, FVector::UpVector, 4, 160.f, 0.6f, 1.f, LightColour);
		}
	}
	if (!Active()) { return; }
	const GloamVigils::FCircle Area = GloamVigils::Circle(Pattern, Held);
	const double Distance = FVector::DistSquared2D(HeroAt, Centre + Area.Offset);
	bInside = Distance <= FMath::Square(static_cast<double>(Area.Radius));
	if (!bInside) { return; }
	const float Before = Held;
	Held = GloamVigils::Advance(Held, Seconds, true);
	if (InGold < GloamVigils::BonusTime && Distance <= FMath::Square(static_cast<double>(Area.GoldRadius())))
	{
		InGold = GloamVigils::Credit(Held, InGold + (Held - Before));
		if (InGold >= GloamVigils::BonusTime)
		{
			Tell(LOCTEXT("Gold", "Bonus earned    Finish the vigil for an extra part"), FLinearColor(1.f, 0.78f, 0.32f));
			if (UGloamFx* Fx = GetFx())
			{
				Fx->Cue(EGloamCue::WispChime, Centre, 1.4f);
				Fx->Motes(EGloamMote::Star, Centre + Area.Offset, FVector::UpVector, 20, 310.f, 0.54f, 1.15f, FLinearColor(1.f, 0.67f, 0.12f));
			}
		}
	}
	ShowCircle();
	if (Raised < GloamVigils::WavesDue(Held)) { ++Raised; Rise(HeroAt); }
	if (Held >= GloamVigils::Duration) { Finish(); }
}

uint32 AGloamVigil::Stamp() const
{
	// Update the objective immediately when stepping out or back in, even with a paused clock.
	return bLit ? 1u + static_cast<uint32>(Raised) * 64u + static_cast<uint32>(Held * 2.f)
		+ static_cast<uint32>(InGold) * 256u + (bNear ? 2048u : 0u) + (bInside ? 4096u : 0u) : 0u;
}

FText AGloamVigil::Objective() const
{
	if (!Active() || !bNear) { return FText::GetEmpty(); }
	if (!bInside) { return LOCTEXT("Pause", "Vigil paused    Return to the lit circle"); }
	if (InGold < GloamVigils::BonusTime)
	{
		return FText::Format(LOCTEXT("Goal", "Stay in the light    Gold {0}/5s for +1 part"), FMath::FloorToInt(InGold));
	}
	if (Pattern == GloamVigils::EMotion::Tide) { return LOCTEXT("Swing", "Follow the light as the tide turns"); }
	if (Pattern == GloamVigils::EMotion::Pulse) { return LOCTEXT("Pulse", "Stay close as the light pulses"); }
	if (Pattern == GloamVigils::EMotion::Orbit || Pattern == GloamVigils::EMotion::Crossing) { return LOCTEXT("Follow", "Follow the moving light"); }
	if (Pattern == GloamVigils::EMotion::Closing) { return LOCTEXT("Close", "Stay in the shrinking light"); }
	return LOCTEXT("Defend", "Stand in the light and defend the vigil");
}

float AGloamVigil::Bar() const { return Active() && bNear ? Held / GloamVigils::Duration : -1.f; }

bool AGloamVigil::Mark(FVector& Out) const
{
	if (!Mode || !Handle || (bLit && !Active())) { return false; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const int32 Cell = Info.ToIndex(Info.WorldToCell(Centre));
	if (!bLit && (!Info.Seen.IsValidIndex(Cell) || !Info.Seen[Cell])) { return false; }
	Out = Active() ? Centre + GloamVigils::Circle(Pattern, Held).Offset : Centre;
	return true;
}

#undef LOCTEXT_NAMESPACE
