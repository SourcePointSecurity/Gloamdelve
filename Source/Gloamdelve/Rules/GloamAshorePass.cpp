#include "Rules/GloamAshorePass.h"

namespace GloamAshorePassLocal
{
	const TCHAR* const Nobody = TEXT("Nobody");              // the origin that always lies there: no card has to bring it

	template <typename TFits>
	const FGloamAshore* AnyOf(const TArray<FGloamAshore>& All, const FGloamHeroSave& Hero, TFits Fits)
	{
		TArray<const FGloamAshore*> Found;
		for (const FGloamAshore& One : All) { if (One.Id != Hero.Id && Fits(One)) { Found.Add(&One); } }
		return Found.Num() > 0 ? Found[static_cast<int32>(static_cast<uint32>(Hero.HeroSeed) % static_cast<uint32>(Found.Num()))] : nullptr;
	}
}

FName GloamAshore::HabitToPass(const FGloamHeroSave& Hero)
{
	for (const FGloamLifeHabit& One : Hero.Life.Habits) { if (!One.Habit.IsNone()) { return One.Habit; } }
	return FName();
}

bool GloamAshore::PassOrigin(const TArray<FGloamAshore>& All, FGloamHeroSave& Hero, FMay May)
{
	using namespace GloamAshorePassLocal;
	TArray<FName>& Cards = Hero.Life.Origins.Cards;
	// Only the first hand: whoever has said no to all of it gets three others.
	if (!Hero.Life.Origin.IsNone() || Hero.Life.Origins.At != 0 || Cards.Num() < 2) { return false; }
	const auto Fits = [May](const FGloamAshore& One) { return !One.Origin.IsNone() && One.Origin != FName(Nobody) && May(One.Origin); };
	if (AnyOf(All, Hero, [&Fits, &Cards](const FGloamAshore& One) { return Fits(One) && Cards.Contains(One.Origin); })) { return false; }
	const FGloamAshore* One = AnyOf(All, Hero, Fits);
	if (!One) { return false; }
	Cards[1] = One->Origin;
	return true;
}

bool GloamAshore::PassHabit(const TArray<FGloamAshore>& All, FGloamHeroSave& Hero, FMay May)
{
	using namespace GloamAshorePassLocal;
	TArray<FName>& Cards = Hero.Life.HabitCards.Cards;
	if (Hero.Life.Origin.IsNone() || Hero.Life.Habits.Num() > 0 || Cards.Num() == 0) { return false; }
	const auto Fits = [May, &Hero](const FGloamAshore& One) { return One.Origin == Hero.Life.Origin && !One.Habit.IsNone() && May(One.Habit); };
	if (AnyOf(All, Hero, [&Fits, &Cards](const FGloamAshore& One) { return Fits(One) && Cards.Contains(One.Habit); })) { return false; }
	const FGloamAshore* One = AnyOf(All, Hero, Fits);
	if (!One) { return false; }
	Cards.Last() = One->Habit;
	return true;
}

const FGloamAshore* GloamAshore::PassedBy(const TArray<FGloamAshore>& All, const FGloamHeroSave& Hero, FName Card)
{
	if (Card.IsNone() || Card == FName(GloamAshorePassLocal::Nobody)) { return nullptr; }
	return All.FindByPredicate([Card, &Hero](const FGloamAshore& One) { return One.Id != Hero.Id && (One.Origin == Card || (One.Habit == Card && One.Origin == Hero.Life.Origin)); });
}
