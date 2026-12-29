#include "Fx/GloamSparks.h"

#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GloamGameInstance.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "NiagaraComponent.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Rules/GloamQuality.h"

namespace GloamSparksLocal
{
	TAutoConsoleVariable<int32> SparksSwitch(TEXT("Gloam.Look.Sparks"), 1,
		TEXT("1: real particles (Niagara) beside or in place of the drawn effects. 0: only the drawn effects, as before"));
	TAutoConsoleVariable<float> SparksGlow(TEXT("Gloam.Look.SparksGlow"), 1.f, TEXT("How bright the real particles are, 1 as made"));

	// In the order of EGloamSpray. Tools/ue_niagara.py makes them.
	const TCHAR* const SystemNames[] = {
		TEXT("NS_GloamSparks"), TEXT("NS_GloamEmbers"), TEXT("NS_GloamSplash"), TEXT("NS_GloamBubbles"), TEXT("NS_GloamSmoke"),
		TEXT("NS_GloamBolt"), TEXT("NS_GloamShards"), TEXT("NS_GloamLeaves"), TEXT("NS_GloamSwarm"), TEXT("NS_GloamRibbon"),
		TEXT("NS_GloamSweep"), TEXT("NS_GloamShock"), TEXT("NS_GloamColumn"), TEXT("NS_GloamFizz") };
	static_assert(UE_ARRAY_COUNT(SystemNames) == static_cast<int32>(EGloamSpray::Count), "one system for each spray");

	// By level: small, high, ultra.
	constexpr int32 MostLiving[] = { 24, 40, 64 };
	constexpr int32 MostHeld[] = { 10, 16, 24 };        // that are drawn; more may wait for the hero to come near
	constexpr int32 MostEachFrame[] = { 6, 8, 12 };
	constexpr int32 MostBends[] = { 1, 2, 3 };          // each reads the picture once more where it lies
	constexpr float MoreCount[] = { 1.f, 1.5f, 2.f };
	constexpr float MoreMass[] = { 0.f, 1.f, 2.6f };    // the graphics card throws nothing at the small level
	constexpr int32 MostWaiting = 48;
	constexpr int32 MostKept = 160;

	constexpr double SeenFar = 2800.0;                  // cm from the hero: the camera looks down on him, so no more is in the picture
	constexpr double HeldFar = 2600.0;
	constexpr double HeldGone = 3100.0;
	constexpr double RibbonPace = 260.0;                // cm/s; what is slower draws no ribbon
	constexpr int32 BehindWarnings = -3;                // warnings are drawn at 0, so they stay on top
	constexpr float BendStrength = 0.020f;

	constexpr int32 Slight = 0;                         // ranks
	constexpr int32 Common = 1;
	constexpr int32 Strong = 2;
	constexpr int32 Great = 3;

	int32 LevelNow()
	{
		return FMath::Clamp(GloamQuality::Level(), 0, 2);
	}

	FLinearColor Thick(const FLinearColor& Colour, float Alpha)
	{
		return FLinearColor(Colour.R, Colour.G, Colour.B, Alpha);
	}

	// Sparks and glints: they fly far, fall, and bounce.
	FGloamSpray SparkSpray(const FLinearColor& Colour, float Count, float Speed)
	{
		FGloamSpray Made;
		Made.Tint = Colour;
		Made.Glow = 5.f;
		Made.Count = Count;
		Made.Mass = Count * 2.5f;
		Made.Speed = Speed;
		Made.Size = 4.f;
		Made.Life = 0.75f;
		Made.Drag = 0.7f;
		Made.Bounce = 0.45f;
		return Made;
	}

	FGloamSpray EmberSpray(const FLinearColor& Colour, float Count, float Speed)
	{
		FGloamSpray Made;
		Made.Tint = Colour;
		Made.Glow = 4.5f;
		Made.Count = Count;
		Made.Mass = Count * 4.f;
		Made.Speed = Speed;
		Made.Spread = 0.8f;
		Made.Size = 8.f;
		Made.Life = 1.3f;
		Made.Pull = 170.f;
		Made.Drag = 2.2f;
		Made.Whirl = 260.f;
		return Made;
	}

	FGloamSpray SplashSpray(const FLinearColor& Colour, float Count, float Speed)
	{
		FGloamSpray Made;
		Made.Tint = Colour;
		Made.Glow = 1.8f;
		Made.Count = Count;
		Made.Mass = Count * 5.f;
		Made.Speed = Speed;
		Made.Spread = 0.55f;
		Made.Size = 7.f;
		Made.Life = 0.9f;
		Made.Drag = 0.35f;
		Made.Bounce = 0.12f;
		return Made;
	}

	FGloamSpray BubbleSpray(const FLinearColor& Colour, float Count, float Speed)
	{
		FGloamSpray Made;
		Made.Tint = Thick(Colour * 0.6f + FLinearColor(0.25f, 0.35f, 0.38f), 0.8f);
		Made.Glow = 1.4f;
		Made.Count = Count;
		Made.Mass = Count * 2.f;
		Made.Speed = Speed;
		Made.Spread = 0.9f;
		Made.Size = 13.f;
		Made.Life = 1.5f;
		Made.Pull = 190.f;
		Made.Drag = 2.6f;
		Made.Whirl = 300.f;
		return Made;
	}

	FGloamSpray SmokeSpray(const FLinearColor& Colour, float Count, float Size, float Heat)
	{
		FGloamSpray Made;
		Made.Tint = Colour;
		Made.Count = Count;
		Made.Mass = Heat > 0.f ? Count * 8.f : 0.f;     // small glowing dots inside
		Made.Speed = 110.f;
		Made.Spread = 0.9f;
		Made.Size = Size;
		Made.Life = 1.5f;
		Made.Pull = 60.f;
		Made.Drag = 1.6f;
		Made.Whirl = 60.f;
		Made.Heat = Heat;
		return Made;
	}

	FGloamSpray ShardSpray(const FLinearColor& Colour, float Count, float Speed)
	{
		FGloamSpray Made;
		Made.Tint = Colour;
		Made.Glow = 0.8f;
		Made.Count = Count;
		Made.Mass = Count * 4.f;
		Made.Speed = Speed;
		Made.Spread = 0.8f;
		Made.Size = 0.9f;                               // the mesh is 20 cm long
		Made.Life = 1.4f;
		Made.Drag = 0.4f;
		Made.Bounce = 0.38f;
		return Made;
	}

	FGloamSpray BoltSpray(const FLinearColor& Colour, const FVector& Reach, float Width)
	{
		FGloamSpray Made;
		Made.Tint = Colour;
		Made.Glow = 5.f;
		Made.Count = FMath::Clamp(static_cast<float>(Reach.Size() / 42.0), 6.f, 26.f);
		Made.Mass = Made.Count * 2.f;
		Made.Speed = 260.f;
		Made.Reach = Reach;
		Made.Size = Width;
		Made.Radius = FMath::Clamp(static_cast<float>(Reach.Size() * 0.07), 10.f, 46.f);
		Made.Life = 0.24f;
		Made.Pull = -500.f;
		return Made;
	}

	FGloamSpray ShockSpray(const FLinearColor& Colour, float Radius, float Seconds, float Bend)
	{
		FGloamSpray Made;
		Made.Tint = Thick(Colour, 0.5f);
		Made.Glow = 0.8f;
		Made.Count = Bend > 0.f ? 1.f : 0.f;
		Made.Mass = FMath::Clamp(Radius * 0.35f, 30.f, 260.f);
		Made.Radius = Radius;
		Made.Speed = FMath::Clamp(Radius * 2.4f / FMath::Max(Seconds, 0.15f), 200.f, 1800.f);
		Made.Life = FMath::Clamp(Seconds, 0.25f, 0.8f);
		Made.Size = 9.f;
		Made.Pull = -60.f;
		Made.Drag = 3.2f;
		Made.Heat = Bend;
		return Made;
	}

	// How rich a find looks. The colour comes with the call. There may be seven rarities, plain to rarest.
	struct FLootLook
	{
		float Count;                                    // motes a second
		float Mass;
		float Glow;
		float High;                                     // cm
		float Wide;
	};
	const FLootLook LootLooks[] = {
		{ 0.f, 0.f, 0.f, 0.f, 0.f },                    // plain: the spot on the floor is enough
		{ 5.f, 8.f, 2.4f, 170.f, 26.f },
		{ 9.f, 18.f, 3.0f, 260.f, 32.f },
		{ 13.f, 34.f, 3.4f, 360.f, 38.f },
		{ 17.f, 54.f, 3.8f, 420.f, 44.f },
		{ 21.f, 76.f, 4.2f, 480.f, 50.f },
		{ 26.f, 110.f, 4.8f, 560.f, 58.f } };

	// The colour of a trail. White means that the kind brings its own; black that it draws no ribbon.
	FLinearColor RibbonColour(EGloamMote Kind, const FLinearColor& Tint)
	{
		const bool bOwn = Tint.R > 0.98f && Tint.G > 0.98f && Tint.B > 0.98f;
		switch (Kind)
		{
		case EGloamMote::Ember: case EGloamMote::Coal:
			return bOwn ? GloamElementColour(EGloamElement::Ember) : Tint;
		case EGloamMote::Splash: case EGloamMote::Bubble: case EGloamMote::Frost:
			return bOwn ? GloamElementColour(EGloamElement::Brine) : Tint;
		case EGloamMote::Spark:
			return bOwn ? GloamElementColour(EGloamElement::Volt) : Tint;
		case EGloamMote::Glint: case EGloamMote::Star: case EGloamMote::Chip:
			return bOwn ? GloamElementColour(EGloamElement::Force) * 0.8f : Tint;
		default:
			return FLinearColor::Black;                 // smoke, dust, blood and leaves stay motes
		}
	}

	const FLinearColor Gold(1.f, 0.72f, 0.28f);
	const FLinearColor Brass(1.f, 0.62f, 0.24f);
	const FLinearColor Soot(0.09f, 0.08f, 0.08f, 0.55f);
	const FLinearColor Vapour(0.62f, 0.68f, 0.72f, 0.30f);
	const FLinearColor Dirt(0.30f, 0.27f, 0.23f, 0.40f);
	const FLinearColor Foliage(0.34f, 0.42f, 0.14f);
}

UGloamSparks* UGloamSparks::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamSparks>() : nullptr;
}

TStatId UGloamSparks::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamSparks, STATGROUP_Tickables);
}

bool UGloamSparks::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UGloamSparks::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Systems.Init(nullptr, static_cast<int32>(EGloamSpray::Count));
	if (!FApp::CanEverRender())
	{
		return;
	}
	for (int32 Index = 0; Index < Systems.Num(); ++Index)
	{
		const TCHAR* Name = GloamSparksLocal::SystemNames[Index];
		const FString Package = FString::Printf(TEXT("/Game/Fx/Niagara/%s"), Name);
		if (!FPackageName::DoesPackageExist(Package))
		{
			continue;                                    // not built yet: the drawn effect stays
		}
		UNiagaraSystem* Found = LoadObject<UNiagaraSystem>(nullptr, *(Package + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Found && Found->IsValid())
		{
			Systems[Index] = Found;
		}
	}
}

void UGloamSparks::Deinitialize()
{
	Living.Reset();                                      // the parts belong to the world and go with it
	Held.Reset();
	Waiting.Reset();
	Systems.Reset();
	Super::Deinitialize();
}

// ---------------------------------------------------------------- Making and taking away

bool UGloamSparks::IsOn() const
{
	return Systems.Num() > 0 && GloamSparksLocal::SparksSwitch.GetValueOnGameThread() != 0;
}

bool UGloamSparks::IsNear(const FVector& At, double Reach) const
{
	return FVector::DistSquared2D(At, Focus) < FMath::Square(Reach);
}

float UGloamSparks::Comfort() const
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(GetWorld());
	return Game ? FMath::Clamp(Game->GetOptions().ShakeScale, 0.f, 1.f) : 1.f;
}

UNiagaraComponent* UGloamSparks::Make(EGloamSpray Kind, const FVector& At, const FGloamSpray& Spray)
{
	UNiagaraSystem* System = Systems.IsValidIndex(static_cast<int32>(Kind)) ? Systems[static_cast<int32>(Kind)].Get() : nullptr;
	if (!System)
	{
		return nullptr;
	}
	UNiagaraComponent* Part = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, System, At, FRotator::ZeroRotator, FVector::OneVector,
		false, false, ENCPoolMethod::ManualRelease, false);
	if (!Part)
	{
		return nullptr;
	}
	const int32 Level = GloamSparksLocal::LevelNow();
	// A line needs its points, and a ring is one: only what flies gets more at the higher levels.
	const bool bExact = Kind == EGloamSpray::Bolt || Kind == EGloamSpray::Sweep || Kind == EGloamSpray::Shock || Kind == EGloamSpray::Ribbon;
	const float Bright = FMath::Clamp(GloamSparksLocal::SparksGlow.GetValueOnGameThread(), 0.f, 10.f);
	Part->SetVariableLinearColor(TEXT("User.Tint"), Spray.Tint);
	Part->SetVariableFloat(TEXT("User.Glow"), Spray.Glow * Bright);
	Part->SetVariableFloat(TEXT("User.Count"), Spray.Count * (bExact ? 1.f : GloamSparksLocal::MoreCount[Level]));
	Part->SetVariableFloat(TEXT("User.Mass"), FMath::Min(Spray.Mass * GloamSparksLocal::MoreMass[Level], 1500.f));
	Part->SetVariableVec3(TEXT("User.Way"), Spray.Way.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector));
	Part->SetVariableFloat(TEXT("User.Spread"), FMath::Clamp(Spray.Spread, 0.f, 1.f));
	Part->SetVariableFloat(TEXT("User.Speed"), Spray.Speed);
	Part->SetVariableFloat(TEXT("User.Size"), Spray.Size);
	Part->SetVariableFloat(TEXT("User.Life"), FMath::Max(Spray.Life, 0.05f));
	Part->SetVariableFloat(TEXT("User.Pull"), Spray.Pull);
	Part->SetVariableFloat(TEXT("User.Drag"), Spray.Drag);
	Part->SetVariableFloat(TEXT("User.Bounce"), Spray.Bounce);
	Part->SetVariableFloat(TEXT("User.Whirl"), Spray.Whirl);
	Part->SetVariableFloat(TEXT("User.Radius"), Spray.Radius);
	Part->SetVariableVec3(TEXT("User.Reach"), Spray.Reach);
	Part->SetVariableFloat(TEXT("User.FloorZ"), 0.f);
	Part->SetVariableFloat(TEXT("User.Heat"), Spray.Heat);
	Part->SetVariableFloat(TEXT("User.Degrees"), Spray.Degrees);
	// Bounds that are known need no counting back from the graphics card.
	const double Room = FMath::Clamp(Spray.Reach.Size() + Spray.Radius * 1.4 + Spray.Speed * Spray.Life + 150.0, 200.0, 4000.0);
	Part->SetSystemFixedBounds(FBox(FVector(-Room), FVector(Room)));
	Part->SetTranslucentSortPriority(GloamSparksLocal::BehindWarnings);
	Part->SetCastShadow(false);
	Part->Activate(true);
	++MadeNow;
	return Part;
}

void UGloamSparks::Release(UNiagaraComponent* Part)
{
	if (!IsValid(Part))
	{
		return;
	}
	Part->DeactivateImmediate();
	if (Part->PoolingMethod == ENCPoolMethod::ManualRelease)
	{
		Part->ReleaseToPool();
	}
	else if (Part->PoolingMethod == ENCPoolMethod::None)
	{
		Part->DestroyComponent();                        // the engine's pool is switched off
	}
}

bool UGloamSparks::Throw(EGloamSpray Kind, const FVector& At, const FGloamSpray& Spray, int32 Rank)
{
	if (!IsOn() || !IsNear(At, GloamSparksLocal::SeenFar) || (Spray.Count < 0.5f && Spray.Mass <= 0.f))
	{
		return false;
	}
	const int32 Level = GloamSparksLocal::LevelNow();
	if (MadeNow >= GloamSparksLocal::MostEachFrame[Level] + (Rank >= GloamSparksLocal::Strong ? 4 : 0))
	{
		++Refused;
		return false;
	}
	if (Living.Num() >= GloamSparksLocal::MostLiving[Level])
	{
		// The oldest of the least important makes room, but never for its equal: what has begun is seen to its end.
		int32 Victim = INDEX_NONE;
		for (int32 Index = 0; Index < Living.Num(); ++Index)
		{
			if (Living[Index].Rank < Rank && (Victim == INDEX_NONE || Living[Index].Rank < Living[Victim].Rank
				|| (Living[Index].Rank == Living[Victim].Rank && Living[Index].Age > Living[Victim].Age)))
			{
				Victim = Index;
			}
		}
		if (Victim == INDEX_NONE)
		{
			++Refused;
			return false;
		}
		Release(Living[Victim].Part.Get());
		Living.RemoveAtSwap(Victim);
	}
	UNiagaraComponent* Part = Make(Kind, At, Spray);
	if (!Part)
	{
		return false;
	}
	FLiving& Entry = Living.AddDefaulted_GetRef();
	Entry.Part = Part;
	Entry.Kind = Kind;
	Entry.Rank = Rank;
	Entry.Most = Spray.Life * 1.4f + 2.f;
	Most = FMath::Max(Most, Living.Num());
	return true;
}

void UGloamSparks::Later(float Wait, EGloamSpray Kind, const FVector& At, const FGloamSpray& Spray, int32 Rank)
{
	if (IsOn() && Waiting.Num() < GloamSparksLocal::MostWaiting)
	{
		FWaiting& Entry = Waiting.AddDefaulted_GetRef();
		Entry.Wait = Wait;
		Entry.Kind = Kind;
		Entry.At = At;
		Entry.Spray = Spray;
		Entry.Rank = Rank;
	}
}

void UGloamSparks::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	MadeNow = 0;
	const UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	if (const APawn* Hero = Player ? Player->GetPawn() : nullptr)
	{
		Focus = Hero->GetActorLocation();
	}
	for (int32 Index = Living.Num() - 1; Index >= 0; --Index)
	{
		FLiving& Entry = Living[Index];
		Entry.Age += DeltaTime;
		UNiagaraComponent* Part = Entry.Part.Get();
		if (!Part || Entry.Age > Entry.Most || (Entry.Age > 0.1f && Part->IsComplete()))
		{
			Release(Part);
			Living.RemoveAtSwap(Index);
		}
	}
	for (int32 Index = Waiting.Num() - 1; Index >= 0; --Index)
	{
		Waiting[Index].Wait -= DeltaTime;
		if (Waiting[Index].Wait <= 0.f)
		{
			const FWaiting Now = Waiting[Index];
			Waiting.RemoveAtSwap(Index);
			Throw(Now.Kind, Now.At, Now.Spray, Now.Rank);
		}
	}
	TickHeld(DeltaTime);
}

// ---------------------------------------------------------------- What lasts

void UGloamSparks::Hold(FHeld&& Thing)
{
	if (!IsOn() || Thing.Handle == 0 || !Systems[static_cast<int32>(Thing.Kind)])
	{
		return;
	}
	if (Held.Num() >= GloamSparksLocal::MostKept)
	{
		LetGo(Held[0]);
		Held.RemoveAt(0);
	}
	Held.Add(MoveTemp(Thing));                           // the next tick draws it, if it is near and there is room
}

void UGloamSparks::LetGo(FHeld& Thing)
{
	UNiagaraComponent* Part = Thing.Part.Get();
	Thing.Part = nullptr;
	if (!Part)
	{
		return;
	}
	Part->SetVariableFloat(TEXT("User.Count"), 0.f);     // throws no more; what is in the air finishes
	Part->SetVariableFloat(TEXT("User.Mass"), 0.f);
	Part->Deactivate();
	FLiving& Entry = Living.AddDefaulted_GetRef();
	Entry.Part = Part;
	Entry.Kind = Thing.Kind;
	Entry.Most = Thing.Spray.Life * 1.3f + 0.2f;
}

void UGloamSparks::TickHeld(float DeltaTime)
{
	const bool bOn = IsOn();
	const int32 Level = GloamSparksLocal::LevelNow();
	int32 Drawn = 0;
	for (const FHeld& Thing : Held)
	{
		Drawn += Thing.Part.IsValid() ? 1 : 0;
	}
	for (int32 Index = Held.Num() - 1; Index >= 0; --Index)
	{
		FHeld& Thing = Held[Index];
		const USceneComponent* Follow = Thing.Follow.Get();
		Thing.Left -= Thing.bTimed ? DeltaTime : 0.f;
		const bool bOver = Thing.bTimed && Thing.Left <= 0.f;
		if (!bOn || bOver || (Thing.bFollows && !IsValid(Follow)))
		{
			LetGo(Thing);
			Held.RemoveAt(Index);
			continue;
		}
		double Pace = 0.0;
		if (Thing.bFollows)
		{
			const FVector Here = Follow->GetComponentLocation();
			const double Step = FVector::Dist(Here, Thing.At);
			Pace = Step / FMath::Max(DeltaTime, 0.001f);
			Thing.At = Here;
			if (Thing.Kind == EGloamSpray::Ribbon && Step > 600.0)
			{
				LetGo(Thing);                            // moved to another place, not flown there: no ribbon in between
				Pace = 0.0;
			}
		}
		UNiagaraComponent* Part = Thing.Part.Get();
		if (Part)
		{
			if (!IsNear(Thing.At, GloamSparksLocal::HeldGone))
			{
				Release(Part);
				Thing.Part = nullptr;
				--Drawn;
			}
			else if (Thing.bFollows)
			{
				Part->SetWorldLocation(Thing.At);
			}
		}
		else if (Drawn < GloamSparksLocal::MostHeld[Level] && MadeNow < GloamSparksLocal::MostEachFrame[Level] && IsNear(Thing.At, GloamSparksLocal::HeldFar)
			&& (Thing.Kind != EGloamSpray::Ribbon || Pace > GloamSparksLocal::RibbonPace))
		{
			Thing.Part = Make(Thing.Kind, Thing.At, Thing.Spray);
			Drawn += Thing.Part.IsValid() ? 1 : 0;
		}
	}
}

void UGloamSparks::Move(int32 Handle, const FVector& At)
{
	for (FHeld& Thing : Held)
	{
		if (Thing.Handle == Handle && Handle != 0)
		{
			Thing.At = FVector(At.X, At.Y, Thing.At.Z);
			if (UNiagaraComponent* Part = Thing.Part.Get()) { Part->SetWorldLocation(Thing.At); }
		}
	}
}

void UGloamSparks::End(int32 Handle)
{
	for (int32 Index = Held.Num() - 1; Handle != 0 && Index >= 0; --Index)
	{
		if (Held[Index].Handle == Handle)
		{
			LetGo(Held[Index]);
			Held.RemoveAt(Index);
		}
	}
}

void UGloamSparks::Loot(int32 Handle, const FVector& At, int32 Rarity, const FLinearColor& Colour)
{
	const GloamSparksLocal::FLootLook& Look = GloamSparksLocal::LootLooks[FMath::Clamp(Rarity, 0, static_cast<int32>(UE_ARRAY_COUNT(GloamSparksLocal::LootLooks)) - 1)];
	if (Look.Count <= 0.f)
	{
		return;
	}
	FHeld Thing;
	Thing.Handle = Handle;
	Thing.Kind = EGloamSpray::Column;
	Thing.At = FVector(At.X, At.Y, 6.0);
	Thing.Spray.Tint = Colour;                           // only the colour of the rarity, nothing else mixed in
	Thing.Spray.Glow = Look.Glow;
	Thing.Spray.Count = Look.Count;
	Thing.Spray.Mass = Look.Mass;
	Thing.Spray.Radius = Look.Wide;
	Thing.Spray.Reach = FVector(0.0, 0.0, Look.High);
	Thing.Spray.Life = 1.9f;
	Thing.Spray.Size = 7.f;
	Thing.Spray.Speed = 0.f;
	Hold(MoveTemp(Thing));
}

void UGloamSparks::Pool(int32 Handle, const FVector& At, float Radius, EGloamElement Element)
{
	if (Element == EGloamElement::Force)
	{
		return;
	}
	const bool bWet = Element == EGloamElement::Brine;
	FHeld Thing;
	Thing.Handle = Handle;
	Thing.Kind = bWet ? EGloamSpray::Fizz : EGloamSpray::Column;
	Thing.At = FVector(At.X, At.Y, 5.0);
	Thing.Spray.Tint = GloamSparksLocal::Thick(GloamElementColour(Element), 0.8f);
	Thing.Spray.Glow = bWet ? 1.4f : 3.2f;
	Thing.Spray.Count = FMath::Clamp(Radius * 0.09f, 6.f, 30.f);
	Thing.Spray.Mass = FMath::Clamp(Radius * 0.35f, 15.f, 140.f);
	Thing.Spray.Radius = Radius * 0.92f;
	Thing.Spray.Reach = FVector(0.0, 0.0, bWet ? 60.0 : 130.0);        // low, so nobody in it is hidden
	Thing.Spray.Life = bWet ? 1.2f : 1.0f;
	Thing.Spray.Size = bWet ? 11.f : 7.f;
	Thing.Spray.Speed = 0.f;
	Hold(MoveTemp(Thing));
}

void UGloamSparks::Trail(int32 Handle, EGloamMote Kind, USceneComponent* Follow, float Scale, const FLinearColor& Tint)
{
	const FLinearColor Colour = GloamSparksLocal::RibbonColour(Kind, Tint);
	if (!IsValid(Follow) || Colour.GetMax() <= 0.01f)
	{
		return;
	}
	FHeld Thing;
	Thing.Handle = Handle;
	Thing.Kind = EGloamSpray::Ribbon;
	Thing.Follow = Follow;
	Thing.bFollows = true;
	Thing.At = Follow->GetComponentLocation();
	Thing.Spray.Tint = GloamSparksLocal::Thick(Colour, 0.85f);
	Thing.Spray.Glow = 2.6f;
	Thing.Spray.Count = 60.f;
	Thing.Spray.Mass = 45.f;
	Thing.Spray.Size = 26.f * FMath::Clamp(Scale, 0.4f, 1.6f);
	Thing.Spray.Life = 0.30f;
	Thing.Spray.Speed = 60.f;
	Thing.Spray.Radius = 10.f;
	Thing.Spray.Pull = -40.f;
	Thing.Spray.Whirl = 120.f;
	Thing.Spray.Reach = FVector(0.0, 0.0, 900.0);        // only for the bounds: the ribbon lies behind
	Hold(MoveTemp(Thing));
}

// ---------------------------------------------------------------- In place of the drawn effects

bool UGloamSparks::Hit(const FVector& At, const FVector& Direction, int32 Count, EGloamElement Element)
{
	const FLinearColor Colour = GloamElementColour(Element);
	const float Many = FMath::Clamp(static_cast<float>(Count), 2.f, 40.f);
	FGloamSpray Spray;
	EGloamSpray Kind = EGloamSpray::Sparks;
	switch (Element)
	{
	case EGloamElement::Ember:
		Kind = EGloamSpray::Embers;
		Spray = GloamSparksLocal::EmberSpray(Colour, Many * 1.2f, 460.f);
		Spray.Life = 0.9f;
		break;
	case EGloamElement::Brine:
		Kind = EGloamSpray::Splash;
		Spray = GloamSparksLocal::SplashSpray(Colour, Many * 1.2f, 480.f);
		break;
	case EGloamElement::Volt:
		Spray = GloamSparksLocal::SparkSpray(Colour, Many * 1.4f, 900.f);
		Spray.Life = 0.55f;
		break;
	case EGloamElement::Frost: case EGloamElement::Earth:
		Kind=EGloamSpray::Shards;
		Spray=GloamSparksLocal::ShardSpray(Colour,Many,Element==EGloamElement::Frost?519.f:344.f);
		break;
	case EGloamElement::Venom:
		Kind=EGloamSpray::Bubbles;
		Spray=GloamSparksLocal::BubbleSpray(Colour,Many*.94f,231.f);
		break;
	case EGloamElement::Shade:
		Kind=EGloamSpray::Smoke;
		Spray=GloamSparksLocal::SmokeSpray(Colour,FMath::Min(5.f,Many*.55f),31.f,.1f);
		break;
	case EGloamElement::Radiance:
		Spray=GloamSparksLocal::SparkSpray(Colour,Many*1.24f,535.f);
		Spray.Glow=4.f;
		break;
	case EGloamElement::Wind:
		Spray=GloamSparksLocal::SparkSpray(Colour,Many*.87f,765.f);
		Spray.Life=.29f;
		break;
	default:
		Spray = GloamSparksLocal::SparkSpray(Colour, Many * 1.2f, 650.f);
		Spray.Glow = 3.f;
		break;
	}
	Spray.Way = Direction;
	Spray.Spread = 0.5f;
	Spray.Radius = 8.f;
	return Throw(Kind, At, Spray, GloamSparksLocal::Slight);
}

bool UGloamSparks::Burst(const FVector& At, float Radius, EGloamElement Element, float Strength)
{
	const FLinearColor Colour = GloamElementColour(Element);
	const float Big = Strength * FMath::Clamp(Radius / 140.f, 0.35f, 2.2f);
	const float Push = FMath::Clamp(Radius * 3.4f, 220.f, 1100.f);
	const int32 Rank = Big > 1.4f ? GloamSparksLocal::Strong : GloamSparksLocal::Common;
	const auto Placed = [Radius](FGloamSpray Spray) { Spray.Radius = Radius * 0.25f; Spray.Spread = FMath::Max(Spray.Spread, 0.75f); return Spray; };
	bool bDrawn = false;
	switch (Element)
	{
	case EGloamElement::Ember:
		bDrawn = Throw(EGloamSpray::Embers, At, Placed(GloamSparksLocal::EmberSpray(Colour, 18.f * Big, Push)), Rank);
		if (bDrawn && Big > 0.5f)
		{
			Throw(EGloamSpray::Sparks, At, Placed(GloamSparksLocal::SparkSpray(Colour, 9.f * Big, Push * 1.2f)), GloamSparksLocal::Slight);
			Throw(EGloamSpray::Smoke, At, Placed(GloamSparksLocal::SmokeSpray(GloamSparksLocal::Soot, FMath::Min(4.f * Big, 9.f), FMath::Clamp(Radius * 0.45f, 40.f, 130.f), 1.f)), GloamSparksLocal::Slight);
		}
		break;
	case EGloamElement::Brine:
		bDrawn = Throw(EGloamSpray::Splash, At, Placed(GloamSparksLocal::SplashSpray(Colour, 18.f * Big, Push)), Rank);
		if (bDrawn && Big > 0.5f)
		{
			Throw(EGloamSpray::Bubbles, At, Placed(GloamSparksLocal::BubbleSpray(Colour, 8.f * Big, Push * 0.6f)), GloamSparksLocal::Slight);
			Throw(EGloamSpray::Smoke, At, Placed(GloamSparksLocal::SmokeSpray(GloamSparksLocal::Vapour, FMath::Min(3.f * Big, 6.f), FMath::Clamp(Radius * 0.4f, 40.f, 110.f), 0.f)), GloamSparksLocal::Slight);
		}
		break;
	case EGloamElement::Volt:
	{
		bDrawn = Throw(EGloamSpray::Sparks, At, Placed(GloamSparksLocal::SparkSpray(Colour, 22.f * Big, Push * 1.5f)), Rank);
		const int32 Leaps = bDrawn ? FMath::Clamp(FMath::RoundToInt32(2.f * Big), 1, 3) : 0;
		const double Turn = FMath::FRandRange(0.0, 360.0);
		for (int32 Leap = 0; Leap < Leaps; ++Leap)
		{
			const FVector Way = FRotator(FMath::FRandRange(-8.0, 25.0), Turn + 360.0 * Leap / Leaps, 0.0).Vector();
			Throw(EGloamSpray::Bolt, At, GloamSparksLocal::BoltSpray(Colour, Way * Radius * FMath::FRandRange(0.8, 1.15), 14.f), GloamSparksLocal::Slight);
		}
		break;
	}
	case EGloamElement::Frost:
	case EGloamElement::Earth:
		bDrawn=Throw(EGloamSpray::Shards,At,Placed(GloamSparksLocal::ShardSpray(Colour,16.f*Big,Push*.87f)),Rank);
		if (bDrawn && Big>.51f)
		{
			const auto Dust=Element==EGloamElement::Frost?GloamSparksLocal::Vapour:GloamSparksLocal::Dirt;
			Throw(EGloamSpray::Smoke,At,Placed(GloamSparksLocal::SmokeSpray(Dust,4.f*Big,FMath::Clamp(Radius*.25f,20.f,72.f),.21f)),GloamSparksLocal::Slight);
		}
		break;
	case EGloamElement::Venom:
		bDrawn=Throw(EGloamSpray::Bubbles,At,Placed(GloamSparksLocal::BubbleSpray(Colour,13.f*Big,Push*.51f)),Rank);
		if (bDrawn) { Throw(EGloamSpray::Splash,At,Placed(GloamSparksLocal::SplashSpray(Colour,5.f*Big,Push*.92f)),GloamSparksLocal::Slight); }
		break;
	case EGloamElement::Shade:
		bDrawn=Throw(EGloamSpray::Smoke,At,Placed(GloamSparksLocal::SmokeSpray(Colour,5.f*Big,FMath::Clamp(Radius*.35f,35.f,115.f),.05f)),Rank);
		if (bDrawn) { Throw(EGloamSpray::Embers,At,Placed(GloamSparksLocal::EmberSpray(Colour,6.f*Big,Push*.44f)),GloamSparksLocal::Slight); }
		break;
	case EGloamElement::Radiance:
		bDrawn=Throw(EGloamSpray::Sparks,At,Placed(GloamSparksLocal::SparkSpray(Colour,20.f*Big,Push)),Rank);
		if (bDrawn) { Throw(EGloamSpray::Embers,At,Placed(GloamSparksLocal::EmberSpray(Colour,7.f*Big,Push*.3f)),GloamSparksLocal::Slight); }
		break;
	case EGloamElement::Wind:
	{
		FGloamSpray Gust=GloamSparksLocal::SparkSpray(Colour,14.f*Big,Push*1.55f);
		Gust.Life=.32f;
		Gust.Radius=Radius*.5f;
		Gust.Spread=.96f;
		bDrawn=Throw(EGloamSpray::Sparks,At,Gust,Rank);
		break;
	}
	default:
		bDrawn = Throw(EGloamSpray::Sparks, At, Placed(GloamSparksLocal::SparkSpray(Colour, 14.f * Big, Push * 1.2f)), Rank);
		if (bDrawn && Big > 0.5f)
		{
			Throw(EGloamSpray::Smoke, At, Placed(GloamSparksLocal::SmokeSpray(GloamSparksLocal::Dirt, FMath::Min(4.f * Big, 8.f), FMath::Clamp(Radius * 0.4f, 40.f, 120.f), 0.f)), GloamSparksLocal::Slight);
		}
		break;
	}
	return bDrawn;
}

void UGloamSparks::Ring(const FVector& At, float Radius, float Seconds, EGloamElement Element)
{
	if (Radius < 120.f)
	{
		return;
	}
	int32 Bends = 0;
	for (const FLiving& Entry : Living)
	{
		Bends += Entry.Kind == EGloamSpray::Shock ? 1 : 0;
	}
	const float Bend = Bends < GloamSparksLocal::MostBends[GloamSparksLocal::LevelNow()] ? GloamSparksLocal::BendStrength * Comfort() : 0.f;
	FGloamSpray Spray = GloamSparksLocal::ShockSpray(GloamElementColour(Element) * 0.6f + GloamSparksLocal::Dirt * 0.4f, Radius, Seconds, Bend);
	if (Spray.Count > 0.f || GloamSparksLocal::LevelNow() > 0)
	{
		Throw(EGloamSpray::Shock, FVector(At.X, At.Y, 30.0), Spray, GloamSparksLocal::Common);
	}
}

void UGloamSparks::Beam(const FVector& From, const FVector& To, float Width, float Seconds, EGloamElement Element)
{
	const FVector Way = To - From;
	const FLinearColor Colour = GloamElementColour(Element);
	if (Element == EGloamElement::Volt)
	{
		FGloamSpray Spray = GloamSparksLocal::BoltSpray(Colour, Way, FMath::Clamp(Width * 1.6f, 10.f, 46.f));
		Spray.Life = FMath::Clamp(Seconds, 0.16f, 0.5f);
		Throw(EGloamSpray::Bolt, From, Spray, GloamSparksLocal::Common);
	}
	Hit(To, -Way.GetSafeNormal(), 8, Element);
}

void UGloamSparks::Sweep(const FVector& At, const FVector& Facing, float Radius, float Degrees, float Seconds, EGloamElement Element)
{
	FGloamSpray Spray;
	Spray.Tint = GloamSparksLocal::Thick(GloamElementColour(Element), 0.75f);
	Spray.Glow = 2.4f;
	Spray.Count = 28.f;
	Spray.Mass = FMath::Clamp(Radius * Degrees * 0.0022f, 20.f, 160.f);
	Spray.Way = Facing.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Spray.Radius = Radius;
	Spray.Degrees = FMath::Clamp(Degrees, 10.f, 355.f);
	Spray.Size = FMath::Clamp(Radius * 0.30f, 24.f, 90.f);
	Spray.Life = FMath::Clamp(Seconds * 1.3f, 0.16f, 0.6f);
	Spray.Speed = 520.f;
	Spray.Pull = -200.f;
	Throw(EGloamSpray::Sweep, At.Z < 5.0 ? At + FVector(0.0, 0.0, 78.0) : At + FVector(0.0, 0.0, 8.0), Spray, GloamSparksLocal::Common);
}

bool UGloamSparks::FallOf(const FVector& Middle, float Body, EGloamElement Killer, bool bElite)
{
	const FLinearColor Colour = GloamElementColour(Killer);
	const float Many = FMath::Clamp(Body / 45.f, 0.5f, 2.2f) * (bElite ? 1.5f : 1.f);
	const float Large = FMath::Clamp(Body / 50.f, 0.7f, 1.8f);
	const int32 Rank = bElite ? GloamSparksLocal::Strong : GloamSparksLocal::Common;
	const auto Placed = [Body](FGloamSpray Spray) { Spray.Radius = Body * 0.8f; Spray.Spread = 0.85f; return Spray; };
	bool bDrawn = false;
	switch (Killer)
	{
	case EGloamElement::Ember:                           // burnt out: coals, embers that rise, dark smoke that still glows inside
		bDrawn = Throw(EGloamSpray::Embers, Middle, Placed(GloamSparksLocal::EmberSpray(Colour, 30.f * Many, 300.f)), Rank);
		if (bDrawn)
		{
			Throw(EGloamSpray::Smoke, Middle, Placed(GloamSparksLocal::SmokeSpray(GloamSparksLocal::Soot, 5.f * Many, 65.f * Large, 1.f)), Rank);
			Throw(EGloamSpray::Sparks, Middle, Placed(GloamSparksLocal::SparkSpray(Colour, 9.f * Many, 430.f)), GloamSparksLocal::Slight);
		}
		break;
	case EGloamElement::Brine:                           // frozen or drowned: splinters of ice, water, bubbles
		bDrawn = Throw(EGloamSpray::Shards, Middle, Placed(GloamSparksLocal::ShardSpray(FLinearColor(0.45f, 0.78f, 0.95f), 14.f * Many, 430.f)), Rank);
		if (Throw(EGloamSpray::Splash, Middle, Placed(GloamSparksLocal::SplashSpray(Colour, 20.f * Many, 460.f)), Rank))
		{
			bDrawn = true;
			Throw(EGloamSpray::Bubbles, Middle, Placed(GloamSparksLocal::BubbleSpray(Colour, 8.f * Many, 200.f)), GloamSparksLocal::Slight);
		}
		break;
	case EGloamElement::Volt:                            // discharged: sparks, and what was in it leaps to the floor
		bDrawn = Throw(EGloamSpray::Sparks, Middle, Placed(GloamSparksLocal::SparkSpray(Colour, 34.f * Many, 880.f)), Rank);
		for (int32 Leap = 0; bDrawn && Leap < 3; ++Leap)
		{
			const FVector Way = FRotator(FMath::FRandRange(-20.0, 5.0), 120.0 * Leap + FMath::FRandRange(0.0, 90.0), 0.0).Vector();
			Later(0.05f * Leap, EGloamSpray::Bolt, Middle, GloamSparksLocal::BoltSpray(Colour, Way * Body * FMath::FRandRange(1.8, 3.0), 13.f), GloamSparksLocal::Slight);
		}
		break;
	case EGloamElement::Frost: case EGloamElement::Venom: case EGloamElement::Shade:
	case EGloamElement::Earth: case EGloamElement::Radiance: case EGloamElement::Wind:
		bDrawn=Burst(Middle,FMath::Clamp(Body*3.f,108.f,370.f),Killer,Many);
		break;
	default:                                             // broken: splinters and dust
		bDrawn = Throw(EGloamSpray::Shards, Middle, Placed(GloamSparksLocal::ShardSpray(FLinearColor(0.42f, 0.40f, 0.36f), 14.f * Many, 460.f)), Rank);
		if (Throw(EGloamSpray::Smoke, Middle, Placed(GloamSparksLocal::SmokeSpray(GloamSparksLocal::Dirt, 5.f * Many, 60.f * Large, 0.f)), Rank))
		{
			bDrawn = true;
			Throw(EGloamSpray::Sparks, Middle, Placed(GloamSparksLocal::SparkSpray(Colour, 8.f * Many, 520.f)), GloamSparksLocal::Slight);
		}
		break;
	}
	return bDrawn;
}

// ---------------------------------------------------------------- Hero and foes

// The mark of a class on whatever it casts. Small, at the hand or the feet: the skill itself is the larger picture.
void UGloamSparks::Cast(EGloamHeroClass Who, EGloamElement Element, const FVector& Hand, const FVector& Facing, const FVector& Feet, bool bBasic)
{
	if (!IsOn())
	{
		return;
	}
	const FLinearColor Colour = GloamElementColour(Element);
	const float Share = bBasic ? 0.45f : 1.f;
	const int32 Rank = bBasic ? GloamSparksLocal::Slight : GloamSparksLocal::Common;
	const FVector Ahead = Facing.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	switch (Who)
	{
	case EGloamHeroClass::Wizard:                        // motes that whirl off the staff
	{
		FGloamSpray Spray = GloamSparksLocal::EmberSpray(Colour, 16.f * Share, 230.f);
		Spray.Way = Ahead;
		Spray.Pull = 40.f;
		Spray.Whirl = 620.f;
		Spray.Life = 0.8f;
		Throw(EGloamSpray::Embers, Hand, Spray, Rank);
		break;
	}
	case EGloamHeroClass::Bellwarden:                    // the stroke of the bell runs through water and picture
	{
		FGloamSpray Spray = GloamSparksLocal::SplashSpray(Colour * 0.5f + FLinearColor(0.2f, 0.3f, 0.34f), 14.f * Share, 330.f);
		Spray.Radius = 45.f;
		Spray.Spread = 0.8f;
		Throw(EGloamSpray::Splash, FVector(Feet.X, Feet.Y, 14.0), Spray, Rank);
		if (!bBasic) { Ring(Feet, 190.f, 0.4f, Element); }
		break;
	}
	case EGloamHeroClass::Harrier:                       // leaves and silt are thrown up behind the runner
	{
		FGloamSpray Spray;
		Spray.Tint = GloamSparksLocal::Foliage;
		Spray.Count = 9.f * Share;
		Spray.Mass = 40.f;
		Spray.Way = FVector::UpVector - Ahead * 0.8;
		Spray.Spread = 0.55f;
		Spray.Speed = 330.f;
		Spray.Size = 11.f;
		Spray.Life = 2.2f;
		Spray.Pull = -150.f;
		Spray.Drag = 2.0f;
		Spray.Whirl = 320.f;
		Spray.Bounce = 0.f;
		Spray.Radius = 40.f;
		Throw(EGloamSpray::Leaves, FVector(Feet.X, Feet.Y, 16.0), Spray, Rank);
		break;
	}
	case EGloamHeroClass::Wickblade:                     // a wick is lit: embers, and a thread of smoke
	{
		FGloamSpray Spray = GloamSparksLocal::EmberSpray(Element == EGloamElement::Force ? GloamElementColour(EGloamElement::Ember) : Colour, 14.f * Share, 260.f);
		Spray.Way = Ahead + FVector(0.0, 0.0, 0.5);
		Throw(EGloamSpray::Embers, Hand, Spray, Rank);
		if (!bBasic)
		{
			Throw(EGloamSpray::Smoke, Hand, GloamSparksLocal::SmokeSpray(GloamSparksLocal::Soot, 3.f, 34.f, 0.8f), GloamSparksLocal::Slight);
		}
		break;
	}
	case EGloamHeroClass::Clockwright:                   // brass sparks that bounce, and now and then a splinter of the works
	{
		FGloamSpray Spray = GloamSparksLocal::SparkSpray(GloamSparksLocal::Brass, 13.f * Share, 480.f);
		Spray.Way = Ahead + FVector(0.0, 0.0, 0.6);
		Spray.Bounce = 0.6f;
		Throw(EGloamSpray::Sparks, Hand, Spray, Rank);
		if (!bBasic)
		{
			FGloamSpray Works = GloamSparksLocal::ShardSpray(GloamSparksLocal::Brass * 0.6f, 5.f, 320.f);
			Works.Mass = 0.f;
			Works.Size = 0.5f;
			Throw(EGloamSpray::Shards, Hand, Works, GloamSparksLocal::Slight);
		}
		break;
	}
	default:
		break;
	}
}

void UGloamSparks::LevelUp(const FVector& Feet)
{
	if (!IsOn())
	{
		return;
	}
	FGloamSpray Rise = GloamSparksLocal::EmberSpray(GloamSparksLocal::Gold, 46.f, 420.f);
	Rise.Radius = 60.f;
	Rise.Spread = 0.45f;
	Rise.Life = 1.9f;
	Throw(EGloamSpray::Embers, Feet + FVector(0.0, 0.0, 20.0), Rise, GloamSparksLocal::Great);
	FGloamSpray Fountain = GloamSparksLocal::SparkSpray(GloamSparksLocal::Gold, 34.f, 820.f);
	Fountain.Spread = 0.35f;
	Fountain.Life = 1.3f;
	Fountain.Bounce = 0.55f;
	Later(0.15f, EGloamSpray::Sparks, Feet + FVector(0.0, 0.0, 40.0), Fountain, GloamSparksLocal::Great);

	FHeld Light;                                         // a column that stands around the hero for a while
	Light.Handle = --OwnHandle;
	Light.Kind = EGloamSpray::Column;
	Light.At = Feet + FVector(0.0, 0.0, 5.0);
	Light.bTimed = true;
	Light.Left = 1.8f;
	Light.Spray.Tint = GloamSparksLocal::Gold;
	Light.Spray.Glow = 4.f;
	Light.Spray.Count = 38.f;
	Light.Spray.Mass = 260.f;
	Light.Spray.Radius = 95.f;
	Light.Spray.Reach = FVector(0.0, 0.0, 330.0);
	Light.Spray.Life = 1.3f;
	Light.Spray.Size = 8.f;
	Light.Spray.Speed = 0.f;
	Hold(MoveTemp(Light));
}

void UGloamSparks::BossWakes(USceneComponent* Body, float Size, const FLinearColor& Colour)
{
	if (!IsValid(Body))
	{
		return;
	}
	FHeld Flies;
	Flies.Handle = --OwnHandle;
	Flies.Kind = EGloamSpray::Swarm;
	Flies.Follow = Body;
	Flies.bFollows = true;
	Flies.At = Body->GetComponentLocation();
	Flies.Spray.Tint = GloamSparksLocal::Thick(Colour, 0.7f);
	Flies.Spray.Glow = 2.2f;
	Flies.Spray.Count = 9.f;                             // few: its warnings have to be read through them
	Flies.Spray.Mass = 45.f;
	Flies.Spray.Radius = FMath::Clamp(Size * 2.1f, 90.f, 420.f);
	Flies.Spray.Life = 2.4f;
	Flies.Spray.Size = 6.f;
	Flies.Spray.Speed = 0.f;
	Hold(MoveTemp(Flies));
}

// Three waves in one and a half seconds, on top of what every foe leaves.
void UGloamSparks::BossFall(const FVector& At, float Size, EGloamElement Killer)
{
	if (!IsOn())
	{
		return;
	}
	for (int32 Index = Held.Num() - 1; Index >= 0; --Index)
	{
		if (Held[Index].Kind == EGloamSpray::Swarm && FVector::DistSquared2D(Held[Index].At, At) < FMath::Square(300.0))
		{
			LetGo(Held[Index]);                          // its swarm scatters
			Held.RemoveAt(Index);
		}
	}
	const FLinearColor Colour = GloamElementColour(Killer);
	const float Body = FMath::Clamp(Size, 60.f, 260.f);
	const FVector Middle(At.X, At.Y, FMath::Max(At.Z, static_cast<double>(Body)));

	FGloamSpray Broken = GloamSparksLocal::ShardSpray(Colour * 0.4f + FLinearColor(0.25f, 0.25f, 0.25f), 44.f, 760.f);
	Broken.Radius = Body;
	Broken.Size = 1.7f;
	Broken.Life = 2.4f;
	Throw(EGloamSpray::Shards, Middle, Broken, GloamSparksLocal::Great);

	const double Turn = FMath::FRandRange(0.0, 360.0);
	for (int32 Leap = 0; Leap < 5; ++Leap)
	{
		const FVector Way = FRotator(FMath::FRandRange(-10.0, 25.0), Turn + 72.0 * Leap, 0.0).Vector();
		FGloamSpray Line = GloamSparksLocal::BoltSpray(Colour, Way * Body * FMath::FRandRange(3.0, 4.5), 26.f);
		Line.Life = 0.45f;                               // slow lines, one after the other: no flashing
		Later(0.12f + 0.13f * Leap, EGloamSpray::Bolt, Middle, Line, GloamSparksLocal::Strong);
	}
	FGloamSpray Rise = GloamSparksLocal::EmberSpray(Colour, 70.f, 620.f);
	Rise.Radius = Body;
	Rise.Life = 2.6f;
	Later(0.5f, EGloamSpray::Embers, Middle, Rise, GloamSparksLocal::Great);
	FGloamSpray Cloud = GloamSparksLocal::SmokeSpray(GloamSparksLocal::Soot, 12.f, 130.f, Killer == EGloamElement::Brine ? 0.f : 1.f);
	Cloud.Radius = Body;
	Cloud.Speed = 240.f;
	Cloud.Life = 2.4f;
	Later(0.55f, EGloamSpray::Smoke, Middle, Cloud, GloamSparksLocal::Strong);
	Later(0.5f, EGloamSpray::Shock, FVector(At.X, At.Y, 40.0),
		GloamSparksLocal::ShockSpray(Colour * 0.6f + GloamSparksLocal::Dirt * 0.4f, Body * 5.f, 0.8f, GloamSparksLocal::BendStrength * 1.3f * Comfort()), GloamSparksLocal::Great);

	FHeld Light;
	Light.Handle = --OwnHandle;
	Light.Kind = EGloamSpray::Column;
	Light.At = FVector(At.X, At.Y, 8.0);
	Light.bTimed = true;
	Light.Left = 4.f;
	Light.Spray.Tint = Colour;
	Light.Spray.Glow = 3.2f;
	Light.Spray.Count = 34.f;
	Light.Spray.Mass = 300.f;
	Light.Spray.Radius = Body * 1.5f;
	Light.Spray.Reach = FVector(0.0, 0.0, 520.0);
	Light.Spray.Life = 1.8f;
	Light.Spray.Size = 9.f;
	Light.Spray.Speed = 0.f;
	Hold(MoveTemp(Light));
}

// ---------------------------------------------------------------- Console

FString UGloamSparks::Report() const
{
	int32 Known = 0;
	FString Missing;
	for (int32 Index = 0; Index < Systems.Num(); ++Index)
	{
		if (Systems[Index]) { ++Known; }
		else { Missing += FString(Missing.IsEmpty() ? TEXT("") : TEXT(", ")) + GloamSparksLocal::SystemNames[Index]; }
	}
	int32 Drawn = 0;
	for (const FHeld& Thing : Held)
	{
		Drawn += Thing.Part.IsValid() ? 1 : 0;
	}
	const int32 Level = GloamSparksLocal::LevelNow();
	return FString::Printf(TEXT("sparks: %s, level %d, systems %d of %d%s%s, living %d of %d (most so far %d), held %d drawn of %d allowed, %d known, waiting %d, refused %d"),
		IsOn() ? TEXT("on") : TEXT("off"), Level, Known, static_cast<int32>(EGloamSpray::Count), Missing.IsEmpty() ? TEXT("") : TEXT(", missing "), *Missing,
		Living.Num(), GloamSparksLocal::MostLiving[Level], Most, Drawn, GloamSparksLocal::MostHeld[Level], Held.Num(), Waiting.Num(), Refused);
}

namespace GloamSparksLocal
{
	// Shows one thing in front of the hero, so each can be looked at alone.
	void SparksShow(const TArray<FString>& Args, UWorld* World)
	{
		UGloamSparks* Real = UGloamSparks::Get(World);
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* Hero = Player ? Player->GetPawn() : nullptr;
		if (!Real || !Hero)
		{
			return;
		}
		const FString What = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("burst"));
		const int32 Number = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 1;
		const EGloamElement Element = static_cast<EGloamElement>(FMath::Clamp(Number, 0, GloamCount<EGloamElement>() - 1));
		const FVector Here = Hero->GetActorLocation();
		const FVector Ahead = Hero->GetActorForwardVector();
		const FVector There = Here + Ahead * 260.0;
		const FVector Floor(There.X, There.Y, 0.0);
		bool bKnown = true;
		if (What == TEXT("burst")) { Real->Burst(There, 180.f, Element, 1.2f); }
		else if (What == TEXT("hit")) { Real->Hit(There, FVector::UpVector, 16, Element); }
		else if (What == TEXT("ring")) { Real->Ring(Floor, 420.f, 0.6f, Element); }
		else if (What == TEXT("beam")) { Real->Beam(Here, Here + Ahead * 800.0, 24.f, 0.35f, Element); }
		else if (What == TEXT("sweep")) { Real->Sweep(Here, Ahead, 240.f, 140.f, 0.3f, Element); }
		else if (What == TEXT("fall")) { Real->FallOf(There, 55.f, Element, false); }
		else if (What == TEXT("boss")) { Real->BossFall(There, 130.f, Element); }
		else if (What == TEXT("level")) { Real->LevelUp(FVector(Here.X, Here.Y, 0.0)); }
		else if (What == TEXT("cast")) { Real->Cast(static_cast<EGloamHeroClass>(FMath::Clamp(Number, 0, GloamCount<EGloamHeroClass>() - 1)), EGloamElement::Force, Here + Ahead * 60.0, Ahead, FVector(Here.X, Here.Y, 0.0), false); }
		else if (What == TEXT("loot"))
		{
			// All seven side by side, whatever the game knows today.
			static const FLinearColor Seven[] = { FLinearColor(0.7f, 0.7f, 0.7f), FLinearColor(0.12f, 0.8f, 0.2f), FLinearColor(1.f, 0.66f, 0.1f), FLinearColor(0.55f, 0.16f, 1.f),
				FLinearColor(1.f, 0.32f, 0.04f), FLinearColor(0.1f, 0.35f, 1.f), FLinearColor(1.f, 0.04f, 0.04f) };
			for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Seven)); ++Index)
			{
				Real->End(-100000 - Index);
				Real->Loot(-100000 - Index, Floor + FRotator(0.0, 90.0, 0.0).RotateVector(Ahead) * (Index - 3) * 130.0, Index, Seven[Index]);
			}
		}
		else if (What == TEXT("pool"))
		{
			Real->End(-100010);
			Real->Pool(-100010, Floor, 180.f, Element);
		}
		else if (What == TEXT("off"))
		{
			for (int32 Index = 0; Index <= 10; ++Index) { Real->End(-100000 - Index); }
		}
		else { bKnown = false; }
		UE_LOG(LogGloam, Display, TEXT("%s"), bKnown ? *Real->Report() : TEXT("Gloam.SparksShow burst|hit|ring|beam|sweep|fall|boss|pool <element 0-3>, cast <class 0-4>, level, loot, off"));
	}

	void SparksStats(UWorld* World)
	{
		if (const UGloamSparks* Real = UGloamSparks::Get(World))
		{
			UE_LOG(LogGloam, Display, TEXT("%s"), *Real->Report());
		}
	}

	FAutoConsoleCommandWithWorldAndArgs SparksShowCommand(TEXT("Gloam.SparksShow"),
		TEXT("Shows one real particle effect in front of the hero: burst, hit, ring, beam, sweep, fall, boss, pool <element>, cast <class>, level, loot, off"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SparksShow));
	FAutoConsoleCommandWithWorld SparksStatsCommand(TEXT("Gloam.SparksStats"), TEXT("Says how many real particle systems live and which are missing"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&SparksStats));
}
