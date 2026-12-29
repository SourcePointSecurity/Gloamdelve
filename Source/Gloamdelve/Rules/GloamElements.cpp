#include "Rules/GloamElements.h"
#include "Rules/GloamDiscoveries.h"

namespace GloamElements
{
	using E=EGloamElement;
	using K=EEffect;
	static constexpr FCombo Pairs[] =
	{
		{E::Force,E::Ember,TEXT("Flashpoint"),K::Impact,.36f,0},
		{E::Force,E::Brine,TEXT("Riptide"),K::Draw,.18f,0},
		{E::Force,E::Volt,TEXT("Thunderclap"),K::Stun,.16f,.57f},
		{E::Force,E::Frost,TEXT("Shatter"),K::Impact,.55f,0},
		{E::Force,E::Venom,TEXT("Rupture"),K::Poison,.14f,3},
		{E::Force,E::Shade,TEXT("Blackout"),K::Weaken,.15f,3.6f},
		{E::Force,E::Radiance,TEXT("Glare"),K::Expose,.17f,3.2f},
		{E::Force,E::Earth,TEXT("Fault"),K::Stun,.25f,.84f},
		{E::Force,E::Wind,TEXT("Shockwave"),K::Scatter,.22f,0},
		{E::Ember,E::Brine,TEXT("Steam"),K::Weaken,.2f,3.4f},
		{E::Ember,E::Volt,TEXT("Detonation"),K::Scatter,.38f,0},
		{E::Ember,E::Frost,TEXT("Thermal shock"),K::Impact,.48f,0},
		{E::Ember,E::Venom,TEXT("Ignition"),K::Burn,.21f,3},
		{E::Ember,E::Shade,TEXT("Black fire"),K::Weaken,.26f,2.7f},
		{E::Ember,E::Radiance,TEXT("Sun flare"),K::Expose,.24f,3.1f},
		{E::Ember,E::Earth,TEXT("Magma"),K::Slow,.23f,3.6f},
		{E::Ember,E::Wind,TEXT("Wildfire"),K::Burn,.18f,3.8f},
		{E::Brine,E::Volt,TEXT("Conduction"),K::WetShock,.12f,2.6f},
		{E::Brine,E::Frost,TEXT("Freeze"),K::Bind,.19f,2.4f},
		{E::Brine,E::Venom,TEXT("Blight"),K::Poison,.13f,3},
		{E::Brine,E::Shade,TEXT("Undertow"),K::Draw,.27f,0},
		{E::Brine,E::Radiance,TEXT("Refraction"),K::Expose,.19f,4.4f},
		{E::Brine,E::Earth,TEXT("Quagmire"),K::Bind,.19f,1.94f},
		{E::Brine,E::Wind,TEXT("Waterspout"),K::Scatter,.23f,0},
		{E::Volt,E::Frost,TEXT("Static ice"),K::Stun,.17f,1.17f},
		{E::Volt,E::Venom,TEXT("Nerve shock"),K::Slow,.22f,4.3f},
		{E::Volt,E::Shade,TEXT("Dark current"),K::Draw,.29f,0},
		{E::Volt,E::Radiance,TEXT("Plasma"),K::Surge,.21f,3.5f},
		{E::Volt,E::Earth,TEXT("Ground arc"),K::Stun,.21f,.79f},
		{E::Volt,E::Wind,TEXT("Squall"),K::Surge,.18f,4.7f},
		{E::Frost,E::Venom,TEXT("Cold blood"),K::Poison,.16f,3},
		{E::Frost,E::Shade,TEXT("Winter night"),K::Weaken,.24f,3.6f},
		{E::Frost,E::Radiance,TEXT("Sundog"),K::Expose,.18f,3.7f},
		{E::Frost,E::Earth,TEXT("Permafrost"),K::Bind,.16f,2.41f},
		{E::Frost,E::Wind,TEXT("Whiteout"),K::Slow,.25f,4.6f},
		{E::Venom,E::Shade,TEXT("Plague"),K::Poison,.19f,3},
		{E::Venom,E::Radiance,TEXT("Distill"),K::Expose,.26f,3.1f},
		{E::Venom,E::Earth,TEXT("Tangle"),K::Bind,.18f,1.76f},
		{E::Venom,E::Wind,TEXT("Miasma"),K::Weaken,.17f,4.7f},
		{E::Shade,E::Radiance,TEXT("Eclipse"),K::Impact,.52f,0},
		{E::Shade,E::Earth,TEXT("Burial"),K::Stun,.19f,1.08f},
		{E::Shade,E::Wind,TEXT("Vacuum"),K::Draw,.27f,0},
		{E::Radiance,E::Earth,TEXT("Sunstone"),K::Burn,.16f,3.4f},
		{E::Radiance,E::Wind,TEXT("Halo"),K::Expose,.17f,4.4f},
		{E::Earth,E::Wind,TEXT("Sandstorm"),K::Weaken,.21f,3.7f}
	};
	static_assert(UE_ARRAY_COUNT(Pairs)==GloamCount<E>()*(GloamCount<E>()-1)/2);
	TConstArrayView<FCombo> All() { return MakeArrayView(Pairs); }
	const FCombo* Find(E A,E B)
	{
		if (A==B || A>=E::Count || B>=E::Count) { return nullptr; }
		const int32 I=FMath::Min(GloamIndex(A),GloamIndex(B)), J=FMath::Max(GloamIndex(A),GloamIndex(B));
		const int32 Index=I*(2*GloamCount<E>()-I-1)/2+(J-I-1);
		checkSlow(GloamIndex(Pairs[Index].A)==I && GloamIndex(Pairs[Index].B)==J);
		return &Pairs[Index];
	}

	FString Trait(E Element)
	{
		switch (Element)
		{
		case E::Force: return TEXT("Follow with frost for a shattering hit.");
		case E::Ember: return TEXT("Scorches the target over time.");
		case E::Brine: return TEXT("Soaks and chills. Follow with lightning.");
		case E::Volt: return TEXT("Jolts foes. Lightning jumps across wet ground.");
		case E::Frost: return TEXT("Chills the target for 3 seconds.");
		case E::Venom: return TEXT("Poisons for 3 seconds. Stacks up to three times.");
		case E::Shade: return TEXT("Weakens enemy attacks for 2 seconds.");
		case E::Radiance: return TEXT("Exposes a foe to 12% more damage.");
		case E::Earth: return TEXT("Builds extra stagger with each impact.");
		case E::Wind: return TEXT("Carries foes away from your strike.");
		default: return {};
		}
	}

	FString ComboHint(E First,E Next)
	{
		return GloamDiscoveries::Hint(First,Next,1.f);
	}

	EGloamMote Primary(E Element)
	{
		using M=EGloamMote;
		static constexpr M Core[]={M::Spark,M::Ember,M::Splash,M::Spark,M::Frost,M::Spore,M::Smoke,M::Star,M::Chip,M::Leaf};
		static_assert(UE_ARRAY_COUNT(Core)==GloamCount<E>());
		return Element<E::Count?Core[GloamIndex(Element)]:M::Spark;
	}
	EGloamMote Secondary(E Element)
	{
		using M=EGloamMote;
		static constexpr M Fringe[]={M::Dust,M::Smoke,M::Bubble,M::Glint,M::Glint,M::Bubble,M::Ash,M::Glint,M::Dust,M::Feather};
		static_assert(UE_ARRAY_COUNT(Fringe)==GloamCount<E>());
		return Element<E::Count?Fringe[GloamIndex(Element)]:M::Dust;
	}

	void FPrimer::Step(float Dt)
	{
		if (Dt<=0.f) { return; }
		Left-=Dt;
		Wait=FMath::Max(0.,Wait-Dt);
		if (Wait<1.e-6) { Wait=0.; }
		if (Left<=1.e-6) { Last=E::Count; Left=0.; }
	}
	const FCombo* FPrimer::Preview(E Incoming) const
	{
		return Wait>0.f || Left<=0.f?nullptr:Find(Last,Incoming);
	}
	void FPrimer::Commit(E Incoming,bool Triggered)
	{
		if (Incoming>=E::Count) { return; }
		if (Triggered) { Last=E::Count; Left=0.f; Wait=Recovery; }
		else if (Wait<=0.f) { Last=Incoming; Left=Window; }
	}

	bool FDose::Add(float Raw)
	{
		if (!FMath::IsFinite(Raw) || Raw<=0.f) { return false; }
		const float Next=Raw*.055f;
		if (Layers>0 && Next<Damage*.55f) { return false; }
		if (!Layers) { UntilTick=.5f; }
		Damage=FMath::Max(Damage,Next);
		Left=3.f;
		Layers=FMath::Min(Layers+1,3);
		return true;
	}
	float FDose::Step(float Dt)
	{
		if (!Layers || Dt<=0.f) { return 0.f; }
		const double Active=FMath::Min(static_cast<double>(Dt),Left);
		Left-=Active;
		UntilTick-=Active;
		float Owed=0.f;
		while (UntilTick<=1.e-5f)
		{
			Owed+=Damage*(1.f+.4f*(Layers-1));
			UntilTick+=.5f;
		}
		if (Left<=1.e-5f) { *this={}; }
		return Owed;
	}
}


namespace GloamElements
{
	const TCHAR* EffectText(EEffect Kind)
	{
		switch (Kind)
		{
		case EEffect::Impact: return TEXT("The second hit deals extra damage immediately.");
		case EEffect::Slow: return TEXT("Chill the target to slow its movement.");
		case EEffect::Bind: return TEXT("Root the target in place.");
		case EEffect::Stun: return TEXT("Root the target and build extra stagger.");
		case EEffect::Scatter: return TEXT("Knock the target away from the blow.");
		case EEffect::Draw: return TEXT("Pull the target toward the attacker.");
		case EEffect::Expose: return TEXT("Expose the target so it takes more damage.");
		case EEffect::Weaken: return TEXT("Weaken the target to reduce its damage.");
		case EEffect::Poison: return TEXT("Apply poison. Up to three doses can stack.");
		case EEffect::Burn: return TEXT("Scorch the target for damage over time.");
		case EEffect::Surge: case EEffect::WetShock: return TEXT("Jolt the target so follow-up hits deal more damage.");
		default: return TEXT("");
		}
	}
}
