// Opt-in QA for the game mix. Never stores samples or uses an input device.
#if !UE_BUILD_SHIPPING

#include "AudioDevice.h"
#include "AudioDeviceHandle.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GloamFx.h"
#include "HAL/IConsoleManager.h"
#include "ISubmixBufferListener.h"
#include <atomic>
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>
#endif

namespace GloamMixMeterLocal
{
	class FMeter final : public ISubmixBufferListener
	{
		// One audio render thread publishes running totals once per buffer.
		// No locks, logging, memory allocation or game objects in that thread.
		std::atomic<uint64> Samples{0}, Overs{0}, Bad{0};
		std::atomic<uint32> Serial{0};
		std::atomic<double> Energy{0.0};
		std::atomic<float> Peak{0.f};
		std::atomic<int32> Rate{0}, Channels{0};

	public:
		virtual void OnNewSubmixBuffer(const USoundSubmix*, float* Data, int32 Count, int32 Width, int32 Hz, double) override
		{
			if (!Data || Count <= 0) { return; }
			double Sum = 0.0;
			float Largest = Peak.load();
			int32 High = 0, Invalid = 0;
			for (int32 I = 0; I < Count; ++I)
			{
				const float V = FMath::Abs(Data[I]);
				if (!FMath::IsFinite(V)) { ++Invalid; continue; }
				Largest = FMath::Max(Largest, V);
				Sum += static_cast<double>(V) * V;
				if (V >= 1.f) { ++High; }
			}
			Serial.fetch_add(1);
			Rate.store(Hz);
			Channels.store(Width);
			Peak.store(Largest);
			Energy.store(Energy.load() + Sum);
			Overs.fetch_add(High);
			Bad.fetch_add(Invalid);
			Samples.fetch_add(Count);
			Serial.fetch_add(1);
		}

		struct FReading
		{
			uint64 Count, FullScale, NonFinite;
			int32 Width, Hz;
			float Highest;
			double RMS;
		};

		FReading Read() const
		{
			// Rarely, a buffer finishes as the tour closes a window. Read
			// again to keep the energy sum paired with the correct count.
			for (;;)
			{
				const uint32 Stamp = Serial.load();
				if (Stamp & 1u) { continue; }
				const uint64 Count = Samples.load();
				const double RMS = Count ? FMath::Sqrt(Energy.load() / static_cast<double>(Count)) : 0.;
				const FReading Snapshot{Count, Overs.load(), Bad.load(), Channels.load(), Rate.load(), Peak.load(), RMS};
				if (Serial.load() == Stamp) { return Snapshot; }
			}
		}

		void Report(const FString& Label) const
		{
			const FReading Window = Read();
			UE_LOG(LogTemp, Display, TEXT("Game mix %s samples %llu channels %d rate %d peak %.6f rms %.6f overs %llu invalid %llu"),
				*Label, Window.Count, Window.Width, Window.Hz, Window.Highest, Window.RMS, Window.FullScale, Window.NonFinite);
		}
	};

	static TSharedPtr<FMeter, ESPMode::ThreadSafe> Meter;
	static TWeakObjectPtr<UWorld> Listening;
	static FString Tag;

	static void Measure(const TArray<FString>& Args, UWorld* World)
	{
		if (Meter)
		{
			if (UWorld* Owner = Listening.Get())
			{
				FAudioDeviceHandle Device = Owner->GetAudioDevice();
				if (Device.IsValid())
				{
					Device->UnregisterSubmixBufferListener(Meter.ToSharedRef(), Device->GetMainSubmixObject());
				}
			}
			Meter->Report(Tag);
			Meter.Reset();
			Listening.Reset();
		}
		if (!World || !Args.Num() || Args[0].Equals(TEXT("end"), ESearchCase::IgnoreCase)) { return; }
		FAudioDeviceHandle Device = World->GetAudioDevice();
		if (!Device.IsValid()) { UE_LOG(LogTemp, Warning, TEXT("Mix meter requires audio")); return; }
		Tag = Args[0];
		Listening = World;
		Meter = MakeShared<FMeter, ESPMode::ThreadSafe>();
		Device->RegisterSubmixBufferListener(Meter.ToSharedRef(), Device->GetMainSubmixObject());
	}

	// Send simultaneous abilities, impacts and signatures through the same
	// distance model, variant picker and concurrency controls as a live cast.
	static void Probe(const TArray<FString>& Args, UWorld* World)
	{
		if (!Meter || !World || Listening.Get() != World || Args.Num() < 2) { return; }
		const APlayerController* PC = World->GetFirstPlayerController();
		const APawn* Hero = PC ? PC->GetPawn() : nullptr;
		UGloamFx* Fx = UGloamFx::Get(World);
		if (!Hero || !Fx) { return; }
		const float Distance = FMath::Clamp(FCString::Atof(*Args[0]), 0.f, 6000.f);
		const FVector At = Hero->GetActorLocation() + FVector::ForwardVector * Distance;
		for (int32 I = 1; I < Args.Num() && I <= 8; ++I)
		{
			const int64 Id = StaticEnum<EGloamCue>()->GetValueByNameString(Args[I]);
			if (Id >= 0 && Id < GloamCount<EGloamCue>()) { Fx->Cue(static_cast<EGloamCue>(Id), At); }
			else { UE_LOG(LogTemp, Warning, TEXT("Unknown probe sound %s"), *Args[I]); }
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs MeterCommand(TEXT("Gloam.Sound.Peak"),
		TEXT("Measure game output in a named window. Pass a fresh label for the next window or end to detach."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Measure));
	static FAutoConsoleCommandWithWorldAndArgs ProbeCommand(TEXT("Gloam.Sound.Probe"),
		TEXT("During a measurement, play up to eight simultaneous spatial cues: <cm> <cue> [cue...]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Probe));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMixMeterTest, "Gloamdelve.Sound.MixMeter",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamMixMeterTest::RunTest(const FString& Parameters)
{
	GloamMixMeterLocal::FMeter Probe;
	Probe.OnNewSubmixBuffer(nullptr, nullptr, 0, 2, 48000, 0.);
	TestTrue(TEXT("No data is quiet"), Probe.Read().Count == 0 && Probe.Read().RMS == 0.);
	float First[] = { -.5f, .5f, .5f, -.5f };
	Probe.OnNewSubmixBuffer(nullptr, First, 4, 2, 48000, .1);
	TestTrue(TEXT("Both channels count"), Probe.Read().Count == 4 && Probe.Read().RMS == .5);
	float Second[] = { -1.25f, 1.f, -1.f, 0.f, std::numeric_limits<float>::quiet_NaN(), .5f };
	Probe.OnNewSubmixBuffer(nullptr, Second, 6, 2, 48000, .2);
	const auto Total = Probe.Read();
	TestTrue(TEXT("Rate, channel and sample totals"), Total.Count == 10 && Total.Width == 2 && Total.Hz == 48000);
	TestTrue(TEXT("Count both polarities including exact full scale"), Total.FullScale == 3 && Total.Highest == 1.25f);
	TestTrue(TEXT("Non-finite input is counted and does not corrupt the sum"),
		Total.NonFinite == 1 && FMath::Abs(Total.RMS * Total.RMS - .48125) < 1.e-8);
	TestTrue(TEXT("Source buffer remains untouched"), Second[0] == -1.25f && !FMath::IsFinite(Second[4]));
	return true;
}
#endif
#endif
