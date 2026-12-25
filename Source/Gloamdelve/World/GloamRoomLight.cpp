#include "GloamRoomLight.h"

#include "Gloamdelve.h"
#include "GloamFloorBuilder.h"
#include "GloamGroundSkin.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamRoomLightLocal
{
	TAutoConsoleVariable<bool> LightSwitch(TEXT("Gloam.Trial.Light"), true,
		TEXT("1: one main light for each room, darker edges and one bright thing to walk toward. 0: the old even light. Changes the floor you stand on at once"));

	struct FDials
	{
		float Main = 1.f;
		float Focus = 1.f;
		float Lamps = 1.f;
		float Fill = 1.f;
		int32 Turned = 0;
	};
	FDials Dials;

	constexpr float LampsLeft = 0.55f;          // of the lanterns along the walls
	constexpr float GlowsLeft = 0.80f;          // of growth, crystals and furnaces
	constexpr float FillLeft = 0.72f;           // no less: a foe in a corner must stay a shape
	constexpr float KeyLeft = 0.62f;

	struct FWorth
	{
		const TCHAR* Part;
		float Weight;
		float High;
	};
	// The first row whose word is in the name counts, so what must never be chosen comes first.
	const FWorth Worths[] =
	{
		{ TEXT("Floor"), 0.f, 0.f }, { TEXT("Wall"), 0.f, 0.f }, { TEXT("Corner"), 0.f, 0.f }, { TEXT("Pillar"), 0.f, 0.f }, { TEXT("Rubble"), 0.f, 0.f },
		{ TEXT("ArrivalPlate"), 0.f, 0.f }, { TEXT("SiltMound"), 0.f, 0.f }, { TEXT("Rail"), 0.f, 0.f },
		{ TEXT("FrozenFountain"), 5.f, 240.f }, { TEXT("Fountain"), 5.f, 200.f }, { TEXT("OrganPipes"), 5.f, 300.f }, { TEXT("WhaleSkull"), 5.f, 200.f },
		{ TEXT("GlobeStand"), 5.f, 220.f }, { TEXT("Stage"), 3.f, 120.f }, { TEXT("PressEngine"), 4.f, 220.f }, { TEXT("PumpEngine"), 4.f, 240.f },
		{ TEXT("DivingSuit"), 4.f, 200.f }, { TEXT("AnchorFallen"), 4.f, 140.f }, { TEXT("ChoirBell"), 4.f, 160.f }, { TEXT("TallMirror"), 3.f, 230.f },
		{ TEXT("IceBlock"), 3.f, 180.f }, { TEXT("InkVat"), 2.f, 110.f }, { TEXT("BookTower"), 2.f, 220.f }, { TEXT("Gears"), 2.f, 200.f }, { TEXT("Seat"), 0.5f, 90.f },
		{ TEXT("Telescope"), 3.f, 200.f }, { TEXT("Statue"), 2.f, 300.f }, { TEXT("BrokenDial"), 1.5f, 60.f }, { TEXT("GrowthTall"), 2.f, 220.f }, { TEXT("GrowthCluster"), 1.f, 90.f },
		{ TEXT("Bookcase"), 0.8f, 260.f }, { TEXT("Table"), 1.f, 90.f }, { TEXT("BookPile"), 0.5f, 50.f },
		{ TEXT("_Big"), 2.5f, 240.f }, { TEXT("_Tall"), 2.f, 280.f }, { TEXT("_Low"), 0.8f, 70.f }, { TEXT("_Light"), 0.4f, 220.f }, { TEXT("LanternStand"), 0.4f, 220.f }
	};

	// Coloured light tires the eye and hides warnings, so every colour is mixed with some white.
	FLinearColor Soften(const FLinearColor& Colour, float White)
	{
		const float Most = FMath::Max3(Colour.R, Colour.G, FMath::Max(Colour.B, 0.01f));
		return FMath::Lerp(Colour * (1.f / Most), FLinearColor::White, White).CopyWithNewOpacity(1.f);
	}
}

bool GloamRoomLights::IsOn() { return GloamRoomLightLocal::LightSwitch.GetValueOnGameThread(); }

float GloamRoomLights::WeightOf(FName Mesh, float& High)
{
	const FString Name = Mesh.ToString();
	for (const GloamRoomLightLocal::FWorth& Row : GloamRoomLightLocal::Worths)
	{
		if (!Name.Contains(Row.Part)) { continue; }
		High = Row.High;
		return Row.Weight;
	}
	return 0.f;
}

const TCHAR* GloamRoomLights::MoodName(int32 Mood)
{
	static const TCHAR* Names[] = { TEXT("lamplight"), TEXT("cold shaft"), TEXT("living glow"), TEXT("dusk"), TEXT("two colors") };
	static_assert(UE_ARRAY_COUNT(Names) == Moods, "One name for each mood");
	return Names[FMath::Clamp(Mood, 0, Moods - 1)];
}

void GloamRoomLights::Plan(TArray<FRoom>& Rooms, const FColours& Colours, int32 Seed)
{
	using namespace GloamRoomLightLocal;
	FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x11Au)));
	TMap<FName, int32> Used;
	int32 LastMood = INDEX_NONE;
	for (FRoom& Room : Rooms)
	{
		Room.Mood = Dice.RandRange(0, Moods - 1);
		if (Room.Mood == LastMood) { Room.Mood = (Room.Mood + Dice.RandRange(1, Moods - 1)) % Moods; }
		LastMood = Room.Mood;

		// The bright thing. What has been bright in another room is less likely to be it again.
		float Sum = 0.f;
		TArray<float> Weights;
		for (const FOffer& Offer : Room.Offers)
		{
			const int32* Times = Used.Find(Offer.What);
			Weights.Add(FMath::Max(0.f, Offer.Weight) / (1.f + 2.f * (Times ? *Times : 0)));
			Sum += Weights.Last();
		}
		float Roll = Dice.FRand() * Sum;
		const float Turn = Dice.FRandRange(-38.f, 38.f);
		const float Side = Dice.FRandRange(-70.f, 70.f);
		const float Bright = Dice.FRandRange(0.85f, 1.2f);
		Room.bFocus = Sum > 0.f && !Room.bArena;
		if (Room.bFocus)
		{
			int32 Pick = INDEX_NONE;
			for (int32 Index = 0; Index < Weights.Num(); ++Index)
			{
				if (Weights[Index] <= 0.f) { continue; }
				Pick = Index;
				Roll -= Weights[Index];
				if (Roll <= 0.f) { break; }
			}
			const FOffer& Chosen = Room.Offers[Pick];
			Room.Bright = Chosen.What;
			++Used.FindOrAdd(Chosen.What);
			// From above and a little from the camera's side, or the side that is seen would be in its own shade.
			Room.Focus.At = Chosen.At + FVector(0.0, 0.0, Chosen.High * 0.35);
			Room.Focus.From = Chosen.At + FRotator(0.f, 225.f + Side, 0.f).Vector() * 230.0 + FVector(0.0, 0.0, Chosen.High + 560.0);
			Room.Focus.Lux = 17.f * Bright;
			Room.Focus.Angle = 17.f;
			Room.Focus.Haze = 2.2f;
		}

		// The main light comes over the far walls: it puts a bright rim on heroes and foes, and wet ground mirrors it to the camera.
		const float Radius = FMath::Clamp(Room.Radius, 450.f, 1500.f);
		const FVector Aim = Room.bFocus ? FMath::Lerp(Room.Middle, FVector(Room.Focus.At.X, Room.Focus.At.Y, 0.0), 0.22) : Room.Middle;
		Room.Main.At = Aim;
		Room.Main.From = Aim + FRotator(0.f, GloamConst::CameraYaw + Turn, 0.f).Vector() * (Radius * 0.62f) + FVector(0.0, 0.0, 620.0 + Radius * 0.55);
		const float Far = static_cast<float>(FVector::Dist(Room.Main.From, Aim));
		Room.Main.Angle = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Radius * (Room.bArena ? 1.25f : 0.92f), Far)), 26.f, 58.f);
		Room.Main.Haze = 0.55f;
		Room.Main.Lux = 5.5f * Dice.FRandRange(0.88f, 1.15f);

		switch (Room.bArena ? 0 : Room.Mood)
		{
		case 0:
			Room.Main.Colour = Soften(Colours.Lamp, 0.42f);
			Room.Focus.Colour = Soften(Colours.LampB, 0.20f);
			break;
		case 1:
			Room.Main.Colour = Soften(Colours.Key, 0.25f);
			Room.Focus.Colour = Soften(Colours.Lamp, 0.15f);
			break;
		case 2:
			Room.Main.Colour = Soften(FMath::Lerp(Colours.Key, Colours.Glow, 0.35f), 0.45f);
			Room.Focus.Colour = Soften(Colours.Glow, 0.30f);
			Room.Focus.Haze = 2.8f;
			break;
		case 3:                                                 // little but the bright thing
			Room.Main.Colour = Soften(Colours.Key, 0.30f);
			Room.Main.Lux *= 0.62f;
			Room.Focus.Colour = Soften(Colours.Lamp, 0.20f);
			Room.Focus.Lux *= 1.3f;
			break;
		default:
			Room.Main.Colour = Soften(Colours.LampB, 0.42f);
			Room.Focus.Colour = Soften(Colours.Lamp, 0.20f);
			break;
		}
	}
}

// ---------------------------------------------------------------- The lights

void UGloamRoomLight::Begin(TArray<GloamRoomLights::FRoom>&& InRooms, const GloamRoomLights::FColours& Colours, int32 Seed)
{
	Clear();
	Plan = MoveTemp(InRooms);
	GloamRoomLights::Plan(Plan, Colours, Seed);
}

bool UGloamRoomLight::IsStale() const
{
	return bLit != GloamRoomLights::IsOn() || (bLit && SeenDials != GloamRoomLightLocal::Dials.Turned);
}

void UGloamRoomLight::Add(AActor& Owner, USceneComponent& Base, const GloamRoomLights::FBeam& Beam, bool bFocus)
{
	const FVector Way = Beam.At - Beam.From;
	const float Far = static_cast<float>(Way.Size());
	const float Candela = Beam.Lux * FMath::Square(Far * 0.01f);
	USpotLightComponent* Light = NewObject<USpotLightComponent>(&Owner);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(&Base);
	Light->SetRelativeLocationAndRotation(Beam.From, Way.Rotation());
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Candela);
	Light->SetLightColor(Beam.Colour);
	Light->SetAttenuationRadius(Far * 1.8f);
	Light->SetInnerConeAngle(Beam.Angle * 0.35f);               // most of the cone is its soft edge
	Light->SetOuterConeAngle(Beam.Angle);
	Light->SetSourceRadius(bFocus ? 10.f : 28.f);
	Light->SetCastShadows(true);
	Light->SetVolumetricScatteringIntensity(Beam.Haze);
	Light->SetMaxDrawDistance(5200.f);
	Light->SetMaxDistanceFadeRange(900.f);
	Light->RegisterComponent();
	Beams.Add(Light);
	Strengths.Add(bFocus ? -Candela : Candela);                 // the sign says which dial it follows
}

void UGloamRoomLight::Apply(AActor& Owner, USceneComponent& Base)
{
	for (const TObjectPtr<USpotLightComponent>& Beam : Beams)
	{
		if (Beam) { Beam->DestroyComponent(); }
	}
	Beams.Empty();
	Strengths.Empty();
	SeenDials = GloamRoomLightLocal::Dials.Turned;
	bLit = GloamRoomLights::IsOn();
	if (!bLit) { return; }
	for (const GloamRoomLights::FRoom& Room : Plan)
	{
		if (Room.bMain) { Add(Owner, Base, Room.Main, false); }
		if (Room.bFocus) { Add(Owner, Base, Room.Focus, true); }
	}
	Send(LastShare);
	UE_LOG(LogGloam, Log, TEXT("Room light: %s"), *Report());
}

void UGloamRoomLight::Send(float Share)
{
	LastShare = Share;
	const GloamRoomLightLocal::FDials& Dial = GloamRoomLightLocal::Dials;
	for (int32 Index = 0; Index < Beams.Num(); ++Index)
	{
		const bool bFocus = Strengths[Index] < 0.f;
		if (Beams[Index]) { Beams[Index]->SetIntensity(FMath::Abs(Strengths[Index]) * Share * (bFocus ? Dial.Focus : Dial.Main)); }
	}
}

void UGloamRoomLight::Clear()
{
	for (const TObjectPtr<USpotLightComponent>& Beam : Beams)
	{
		if (Beam) { Beam->DestroyComponent(); }
	}
	Beams.Empty();
	Strengths.Empty();
	Plan.Empty();
	bLit = false;
	LastShare = 1.f;
}

float UGloamRoomLight::LampShare(float Candela) const
{
	using namespace GloamRoomLightLocal;
	return bLit ? (Candela >= 40.f ? LampsLeft : GlowsLeft) * Dials.Lamps : 1.f;
}

float UGloamRoomLight::FillShare() const { return bLit ? GloamRoomLightLocal::FillLeft * GloamRoomLightLocal::Dials.Fill : 1.f; }
float UGloamRoomLight::KeyShare() const { return bLit ? GloamRoomLightLocal::KeyLeft * GloamRoomLightLocal::Dials.Fill : 1.f; }

FString UGloamRoomLight::Report() const
{
	FString Text = FString::Printf(TEXT("%s, %d rooms, %d beams"), bLit ? TEXT("on") : TEXT("off"), Plan.Num(), Beams.Num());
	for (const GloamRoomLights::FRoom& Room : Plan)
	{
		Text += FString::Printf(TEXT("; %s: %s"), GloamRoomLights::MoodName(Room.Mood), Room.bFocus ? *Room.Bright.ToString() : TEXT("nothing"));
	}
	return Text;
}

// ---------------------------------------------------------------- The builder's part of it

// What every room holds that could be the bright thing. Called while the batches are still there.
void AGloamFloorBuilder::GatherLights(TArray<GloamRoomLights::FRoom>& Out) const
{
	TMap<FIntPoint, int32> RoomAt;
	for (int32 Index = 0; Index < Plan.Rooms.Num(); ++Index)
	{
		const FGloamRoom& Room = Plan.Rooms[Index];
		GloamRoomLights::FRoom& Made = Out.AddDefaulted_GetRef();
		FVector Sum = FVector::ZeroVector;
		TArray<FVector> Pools;
		for (const FIntPoint& C : Room.Cells)
		{
			RoomAt.Add(C, Index);
			Sum += Facts.CellToWorld(C);
			if (IsWet(C)) { Pools.Add(Facts.CellToWorld(C)); }
		}
		Made.Middle = Room.Cells.Num() > 0 ? Sum / Room.Cells.Num() : Facts.CellToWorld(Room.Centre);
		double Most = 0.0;
		for (const FIntPoint& C : Room.Cells) { Most = FMath::Max(Most, FVector::Dist2D(Facts.CellToWorld(C), Made.Middle)); }
		Made.Radius = static_cast<float>(Most) + 200.f;
		Made.bMain = !Room.bHub && Room.Cells.Num() >= 6;
		Made.bArena = Plan.Style == EGloamFloorStyle::Arena && Index == 0;
		if (Pools.Num() >= 4)
		{
			FVector Heart = FVector::ZeroVector;
			for (const FVector& At : Pools) { Heart += At; }
			Heart /= Pools.Num();
			Pools.Sort([&Heart](const FVector& A, const FVector& B) { return FVector::DistSquared2D(A, Heart) < FVector::DistSquared2D(B, Heart); });
			Made.Offers.Add({ TEXT("Water"), Pools[0], 10.f, 2.5f });
		}
	}
	auto Offer = [&Out, &RoomAt](const FIntPoint& Cell, const GloamRoomLights::FOffer& One)
	{
		if (const int32* Index = RoomAt.Find(Cell)) { Out[*Index].Offers.Add(One); }
	};
	for (const FBatch& Batch : Batches)
	{
		float High = 100.f;
		const float Weight = Batch.Nook == INDEX_NONE ? GloamRoomLights::WeightOf(Batch.Mesh, High) : 0.f;
		if (Weight <= 0.f) { continue; }
		for (const FTransform& Spot : Batch.Spots)
		{
			const FVector At = Spot.GetLocation();
			if (FMath::Abs(At.Z) < 60.0) { Offer(Facts.WorldToCell(At), { Batch.Mesh, FVector(At.X, At.Y, 0.0), High * static_cast<float>(Spot.GetScale3D().Z), Weight }); }
		}
	}
	for (const FIntPoint& C : Plan.ChestCells) { Offer(C, { TEXT("Chest"), Facts.CellToWorld(C), 70.f, 6.f }); }
	if (Plan.ShrineCell.X >= 0) { Offer(Plan.ShrineCell, { TEXT("Shrine"), Facts.CellToWorld(Plan.ShrineCell), 160.f, 12.f }); }
	if (Facts.EventCell.X >= 0) { Offer(Facts.EventCell, { TEXT("Event"), Facts.CellToWorld(Facts.EventCell), 140.f, 8.f }); }
	Offer(Plan.Exit, { TEXT("Hatch"), Facts.CellToWorld(Plan.Exit), 40.f, 12.f });
}

#if !UE_BUILD_SHIPPING
namespace GloamRoomLightLocal
{
	void DialCommand(const TArray<FString>& Args)
	{
		auto Part = [&Args](int32 Index) { return Args.IsValidIndex(Index) ? FMath::Max(0.f, FCString::Atof(*Args[Index])) : 1.f; };
		Dials.Main = Part(0);
		Dials.Focus = Part(1);
		Dials.Lamps = Part(2);
		Dials.Fill = Part(3);
		++Dials.Turned;
		UE_LOG(LogGloam, Display, TEXT("Gloam.Trial.LightDial <main> <bright thing> <lanterns> <fill>: now %.2f %.2f %.2f %.2f"), Dials.Main, Dials.Focus, Dials.Lamps, Dials.Fill);
	}

	FAutoConsoleCommand DialConsole(TEXT("Gloam.Trial.LightDial"), TEXT("Trial of the room light: Gloam.Trial.LightDial <main> <bright thing> <lanterns> <fill>, 1 is normal"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&DialCommand));
}
#endif

// ---------------------------------------------------------------- Tests

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRoomLightPlanTest, "Gloamdelve.Ground.RoomLight",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamRoomLightPlanTest::RunTest(const FString& Parameters)
{
	using namespace GloamRoomLights;
	float High = 0.f;
	TestTrue(TEXT("Walls are never the bright thing"), WeightOf(TEXT("SM_WallSlate"), High) <= 0.f && WeightOf(TEXT("SM_Kelp_Wall"), High) <= 0.f);
	TestTrue(TEXT("A fountain may be"), WeightOf(TEXT("SM_Fountain"), High) > 0.f && High > 100.f);

	auto Make = []()
	{
		TArray<FRoom> Rooms;
		for (int32 Index = 0; Index < 12; ++Index)
		{
			FRoom& Room = Rooms.AddDefaulted_GetRef();
			Room.Middle = FVector(2400.0 * Index, 0.0, 0.0);
			Room.Radius = 500.f + 80.f * Index;
			Room.bArena = Index == 0;
			Room.Offers.Add({ TEXT("Never"), Room.Middle, 100.f, 0.f });
			Room.Offers.Add({ TEXT("Chest"), Room.Middle + FVector(300.0, 0.0, 0.0), 70.f, 3.f });
			Room.Offers.Add({ TEXT("Statue"), Room.Middle + FVector(0.0, 300.0, 0.0), 300.f, 2.f });
			Room.Offers.Add({ TEXT("Water"), Room.Middle - FVector(0.0, 300.0, 0.0), 10.f, 2.f });
		}
		return Rooms;
	};
	TSet<FName> Chosen;
	TSet<int32> MoodsSeen;
	for (int32 Seed = 1; Seed <= 50; ++Seed)
	{
		TArray<FRoom> Rooms = Make();
		TArray<FRoom> Again = Make();
		Plan(Rooms, FColours(), Seed);
		Plan(Again, FColours(), Seed);
		for (int32 Index = 0; Index < Rooms.Num(); ++Index)
		{
			const FRoom& Room = Rooms[Index];
			TestTrue(TEXT("The same seed, the same bright thing"), Room.Bright == Again[Index].Bright && Room.Mood == Again[Index].Mood);
			TestTrue(TEXT("An arena has no bright thing, a room has one"), Room.bFocus != Room.bArena);
			TestTrue(TEXT("What has no weight is not chosen"), Room.Bright != FName(TEXT("Never")));
			TestTrue(TEXT("The main light hangs above the walls"), Room.Main.From.Z > GloamConst::WallHeight + 200.f);
			TestTrue(TEXT("No two rooms in a row have the same mood"), Index == 0 || Room.Mood != Rooms[Index - 1].Mood);
			if (Room.bFocus) { Chosen.Add(Room.Bright); }
			MoodsSeen.Add(Room.Mood);
		}
	}
	TestEqual(TEXT("All three are chosen at times"), Chosen.Num(), 3);
	TestEqual(TEXT("All moods turn up"), MoodsSeen.Num(), Moods);
	return true;
}
#endif
