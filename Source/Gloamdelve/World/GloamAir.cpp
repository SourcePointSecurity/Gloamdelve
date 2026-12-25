#include "World/GloamAir.h"

namespace GloamAirLocal
{
	constexpr int32 Sides = static_cast<int32>(GloamAir::EFrom::Count);

	struct FState
	{
		FVector Push[Sides];
		float Veil[Sides] = {};
		FVector Wind = FVector::ZeroVector;
		float Sight = 0.f;
		FState() { for (FVector& One : Push) { One = FVector::ZeroVector; } }
	};

	FState& State()
	{
		static FState One;
		return One;
	}
}

void GloamAir::Blow(EFrom Who, const FVector& Push)
{
	using namespace GloamAirLocal;
	if (Who >= EFrom::Count) { return; }
	FState& Air = State();
	Air.Push[static_cast<int32>(Who)] = Push.ContainsNaN() ? FVector::ZeroVector : FVector(Push.X, Push.Y, 0.0);
	FVector Sum = FVector::ZeroVector;
	for (const FVector& One : Air.Push) { Sum += One; }
	Air.Wind = Sum.GetClampedToMaxSize(MostWind);
}

FVector GloamAir::Wind() { return GloamAirLocal::State().Wind; }

void GloamAir::Veil(EFrom Who, float Sight)
{
	using namespace GloamAirLocal;
	if (Who >= EFrom::Count) { return; }
	FState& Air = State();
	Air.Veil[static_cast<int32>(Who)] = FMath::IsFinite(Sight) ? FMath::Max(0.f, Sight) : 0.f;
	Air.Sight = 0.f;
	for (const float One : Air.Veil) { if (One > 0.f && (Air.Sight <= 0.f || One < Air.Sight)) { Air.Sight = One; } }
}

float GloamAir::Sight() { return GloamAirLocal::State().Sight; }

float GloamAir::SightOf(float Usual)
{
	const float Most = Sight();
	return Most > 0.f ? FMath::Min(Usual, Most) : Usual;
}

void GloamAir::Clear() { GloamAirLocal::State() = GloamAirLocal::FState(); }
