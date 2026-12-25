// One fight, for marks and habits. Everything that needs a memory of the last few seconds is here, so that a test can play it.
#include "Rules/GloamLife.h"

namespace GloamLifeFightLocal
{
	constexpr float ElementHolds = 6.f;
	constexpr float ElementMore = 0.14f;
	constexpr float FreeEvery = 25.f;
	constexpr float DodgeEvery = 18.f;
	constexpr float BackWithin = 3.f;
	constexpr float BackEvery = 8.f;
	constexpr float HeavyFrom = 0.12f;          // of full health
	constexpr float BackShare = 1.f / 3.f;
	constexpr int32 SkillsForMore = 5;
	constexpr float Long = 100.f;
}

void FGloamLifeFight::Step(float DeltaTime, bool bAnyAwake)
{
	using namespace GloamLifeFightLocal;
	for (float& Age : ElementAge) { Age = FMath::Min(Age + DeltaTime, Long); }
	SinceHurt = FMath::Min(SinceHurt + DeltaTime, Long);
	FreeRest = FMath::Max(FreeRest - DeltaTime, 0.f);
	DodgeRest = FMath::Max(DodgeRest - DeltaTime, 0.f);
	OwedRest = FMath::Max(OwedRest - DeltaTime, 0.f);
	OwedLeft = FMath::Max(OwedLeft - DeltaTime, 0.f);
	if (bAnyAwake)
	{
		Seconds = FMath::Max(Seconds, 0.f) + DeltaTime;
		Quiet = 0.f;
		return;
	}
	if (Seconds < 0.f) { return; }
	Quiet += DeltaTime;
	if (Quiet < QuietAfter) { return; }
	Seconds = -1.f;
	Quiet = 0.f;
	bStruck = false;
	bBurstUsed = false;
	Elites.Reset();
}

float FGloamLifeFight::ElementShare(const FGloamLifeNow& Now, EGloamElement Element) const
{
	using namespace GloamLifeFightLocal;
	const int32 Mine = static_cast<int32>(Element);
	if (!Now.Has(EGloamLifeGift::ThirdElement) || Mine >= static_cast<int32>(UE_ARRAY_COUNT(ElementAge)) || ElementAge[Mine] < ElementHolds) { return 1.f; }
	int32 Others = 0;
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(ElementAge)); ++Index) { Others += Index != Mine && ElementAge[Index] < ElementHolds ? 1 : 0; }
	return Others >= 2 ? 1.f + ElementMore : 1.f;
}

FGloamLifeFight::FYield FGloamLifeFight::Landed(const FGloamLifeNow& Now, EGloamElement Element, EGloamSpell Skill, bool bStagger, bool bElite, uint32 Foe)
{
	using namespace GloamLifeFightLocal;
	FYield Out;
	bStruck = true;
	Seconds = FMath::Max(Seconds, 0.f);
	const int32 Mine = static_cast<int32>(Element);
	if (Mine < static_cast<int32>(UE_ARRAY_COUNT(ElementAge)))
	{
		// After the heavier blow the count begins anew, with this one as the first. Everything one skill strikes at once is one blow.
		if (ElementShare(Now, Element) > 1.f) { for (float& Age : ElementAge) { Age = Long; } }
		ElementAge[Mine] = 0.f;
	}
	if (OwedLeft > 0.f && Owed > 0.f && Now.Has(EGloamLifeGift::StrikeBack))
	{
		Out.Heal = Owed;
		Owed = 0.f;
		OwedLeft = 0.f;
		OwedRest = BackEvery;
	}
	Out.bBurst = bStagger && TakeBurst(Now);
	if (bElite && Skill != EGloamSpell::None && Now.Has(EGloamLifeGift::FiveSkills))
	{
		FOnElite* One = Elites.FindByPredicate([Foe](const FOnElite& Each) { return Each.Foe == Foe; });
		if (!One)
		{
			One = &Elites.AddDefaulted_GetRef();
			One->Foe = Foe;
		}
		if (!One->Skills.Contains(Skill))
		{
			One->Skills.Add(Skill);
			Out.bFifthSkill = One->Skills.Num() == SkillsForMore;
		}
	}
	return Out;
}

bool FGloamLifeFight::TakeBurst(const FGloamLifeNow& Now)
{
	if (bBurstUsed || !Now.Has(EGloamLifeGift::StaggerBurst)) { return false; }
	bBurstUsed = true;
	return true;
}

void FGloamLifeFight::Hurt(float Amount, float MaxHealth)
{
	using namespace GloamLifeFightLocal;
	if (Amount <= 0.f) { return; }
	SinceHurt = 0.f;
	if (Amount < HeavyFrom * MaxHealth || OwedRest > 0.f) { return; }
	Owed = Amount * BackShare;
	OwedLeft = BackWithin;
}

void FGloamLifeFight::SkillWentOff(EGloamSpell Skill, EGloamElement Element, bool bBasic)
{
	LastSkill = Skill;
	if (bBasic) { return; }
	Carried = Element;
	bCarried = true;
}

bool FGloamLifeFight::FreeSkill(const FGloamLifeNow& Now, float GaugeShare)
{
	if (!Now.Has(EGloamLifeGift::FreeSkill) || FreeRest > 0.f || GaugeShare < 0.995f) { return false; }
	FreeRest = GloamLifeFightLocal::FreeEvery;
	return true;
}

bool FGloamLifeFight::MayDodgeAgain(const FGloamLifeNow& Now) const { return Now.Has(EGloamLifeGift::SecondDodge) && DodgeRest <= 0.f; }

bool FGloamLifeFight::SecondDodge(const FGloamLifeNow& Now)
{
	if (!MayDodgeAgain(Now)) { return false; }
	DodgeRest = GloamLifeFightLocal::DodgeEvery;
	return true;
}
