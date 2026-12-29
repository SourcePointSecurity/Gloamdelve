// Pause reference to the combat table, current skill bar and pinned pair.
#pragma once
#include "GloamTypes.h"

class FGloamGui;
class UGloamHero;
enum class EGloamKey : uint8;

class FGloamReactionGuide
{
public:
	static constexpr int32 SwapId = 401;
	static constexpr int32 PinId = 402;
	bool Pin(UGloamHero* Hero);
	void Read(const UGloamHero& Hero, bool bSecond, const UObject* Context = nullptr);
	bool Move(EGloamKey Key);
	bool Pick(int32 Id);
	void Draw(FGloamGui& G) const;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FGloamReactionGuideTest;
#endif
	using E = EGloamElement;
	static constexpr int32 Count = GloamCount<E>();
	static constexpr int32 FirstId = 410;
	static constexpr int32 NextId = FirstId + Count;
	struct FAttack
	{
		EGloamSpell Skill = EGloamSpell::None;
		EGloamInput Input = EGloamInput::Count;
	};
	FAttack Bar[Count];
	int32 Available = 0;
	E First = E::Force;
	E Next = E::Ember;
	bool bBorrowed = false;
	int32 Times[Count][Count] = {};
	int32 Recorded = 0;
	float BonusScale = 1.f;
	bool bDaily = false;
	E PinnedA = E::Count, PinnedB = E::Count;
	bool Untried();

	static EGloamSpell Bound(const UGloamHero& Hero, bool bOther, int32 Button);
	bool Has(E Kind) const { return Bar[GloamIndex(Kind)].Skill != EGloamSpell::None; }
	void SetFirst(E Kind);
	void BarPair();
};
