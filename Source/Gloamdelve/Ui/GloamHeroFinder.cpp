#include "Ui/GloamHeroFinder.h"

#include "GloamRules.h"
#include "Rules/GloamElements.h"
#include "Rules/GloamWeaponMatch.h"
#include "Ui/GloamHeroParts.h"

namespace GloamHeroFinder
{
	namespace Private
	{
		struct FGroup
		{
			FString Title;
			FString Hint;
			TArray<EGloamHeroClass> Heroes;
			TArray<FString> Reasons; // Indexed by class, including non-matches.
		};

		FString FirstSkill(const FGloamClassInfo& Info, EGloamElement Element)
		{
			const FGloamSpellInfo* First = nullptr;
			int32 Count = 0;
			// Class spells are in unlock order, with the basic attack first.
			for (EGloamSpell Id : Info.Spells)
			{
				if (Id == EGloamSpell::None) { continue; }
				const auto& Skill = GloamRules::Spell(Id);
				if (Skill.Element != Element) { continue; }
				if (!First) { First = &Skill; }
				++Count;
			}
			if (!First) { return {}; }
			FString Result = FString::Printf(TEXT("Lv %d   %s"), First->UnlockLevel, *First->Name.ToString());
			if (Count > 1) { Result += FString::Printf(TEXT("   +%d"), Count - 1); }
			return Result;
		}

		TArray<FGroup> Build()
		{
			TArray<FGroup> Groups;
			// The reason itself determines membership so the list and card cannot disagree.
			auto Add = [&Groups](const FString& Title, const FString& Hint, auto Explain)
			{
				FGroup Row;
				Row.Title = Title;
				Row.Hint = Hint;
				for (int32 I = 0; I < GloamCount<EGloamHeroClass>(); ++I)
				{
					const auto Hero = static_cast<EGloamHeroClass>(I);
					if (!Row.Reasons.Add_GetRef(Explain(GloamRules::Class(Hero))).IsEmpty())
					{
						Row.Heroes.Add(Hero);
					}
				}
				if (Row.Heroes.Num() >= 2) { Groups.Add(MoveTemp(Row)); }
			};

			for (int32 I = 0; I < GloamCount<EGloamElement>(); ++I)
			{
				const auto Element = static_cast<EGloamElement>(I);
				const FString Hint = FString::Printf(TEXT("%s skills highlighted. %s"), GloamHeroParts::ElementName(Element), *GloamElements::Trait(Element));
				Add(GloamHeroParts::ElementName(Element), Hint, [Element](const FGloamClassInfo& Info)
				{
					return FirstSkill(Info, Element);
				});
			}

			for (int32 I = 0; I < GloamCount<EGloamHurt>(); ++I)
			{
				const auto Hurt = static_cast<EGloamHurt>(I);
				const FString Title = FString(GloamWeaponMatch::Name(Hurt)) + TEXT(" weapons");
				Add(Title, FString(TEXT("Starting weapon, basic hits only. ")) + GloamWeaponMatch::Guide(Hurt),
					[Hurt](const FGloamClassInfo& Info) -> FString
				{
					if (GloamWeaponMatch::Profile(Info.StartWeapon) != Hurt) { return {}; }
					const auto* Base = GloamRules::FindBase(Info.StartWeapon);
					return Base ? Base->Name.ToString() : Info.StartWeapon.ToString();
				});
			}

			// Weapon family and attack profile are different. Even two staves
			// can strike different hides, so show the profile with each weapon.
			for (const auto& Family : GloamArmoury::Families())
			{
				Add(Family.Name.ToString(), TEXT("Starting weapon and its basic attack type."),
					[Id = Family.Id](const FGloamClassInfo& Info) -> FString
				{
					const auto* Weapon = GloamArmoury::Kind(Info.StartWeapon);
					if (!Weapon || Weapon->Family != Id) { return {}; }
					return FString::Printf(TEXT("%s   /   %s"), *Weapon->Name.ToString(), GloamWeaponMatch::Name(Weapon->Hurt));
				});
			}

			Add(TEXT("Durable"), TEXT("At least 110 base health before gear and attributes."), [](const FGloamClassInfo& Info)
			{
				return Info.BaseHealth >= 110.f ? FString::Printf(TEXT("%.0f base HP   +%.1f per level"), Info.BaseHealth, Info.HealthPerLevel) : FString();
			});
			Add(TEXT("Swift"), TEXT("At least 555 base movement speed before gear and attributes."), [](const FGloamClassInfo& Info)
			{
				return Info.MoveSpeed >= 555.f ? FString::Printf(TEXT("%.0f base speed"), Info.MoveSpeed) : FString();
			});
			Add(TEXT("Long range"), TEXT("Basic attack reaches 15 metres or more at rank 1."), [](const FGloamClassInfo& Info)
			{
				const float Metres = GloamRules::SpellNumbers(Info.Spells[0], 1).Range * .01f;
				return Metres >= 15.f ? FString::Printf(TEXT("%s   %.1f m"), *GloamRules::Spell(Info.Spells[0]).Name.ToString(), Metres) : FString();
			});
			Add(TEXT("Quick strikes"), TEXT("Basic attack cooldown of 0.30 seconds or less at rank 1."), [](const FGloamClassInfo& Info)
			{
				const float Wait = GloamRules::SpellNumbers(Info.Spells[0], 1).Cooldown;
				return Wait > 0.f && Wait <= .30f ? FString::Printf(TEXT("%s   %.2f s"), *GloamRules::Spell(Info.Spells[0]).Name.ToString(), Wait) : FString();
			});
			Add(TEXT("Versatile"), TEXT("Three or more elements across all eight skills, including reserves."), [](const FGloamClassInfo& Info)
			{
				TSet<EGloamElement> Elements;
				for (EGloamSpell Id : Info.Spells)
				{
					if (Id != EGloamSpell::None) { Elements.Add(GloamRules::Spell(Id).Element); }
				}
				return Elements.Num() >= 3 ? FString::Printf(TEXT("%d elements   %s basic"), Elements.Num(),
					GloamHeroParts::ElementName(GloamRules::Spell(Info.Spells[0]).Element)) : FString();
			});
			return Groups;
		}

		const TArray<FGroup>& All()
		{
			static const TArray<FGroup> Groups = Build();
			return Groups;
		}
	}

	int32 CategoryCount() { return Private::All().Num(); }

	FString Label(int32 Category)
	{
		const auto& Rows = Private::All();
		return Rows.IsValidIndex(Category) ? Rows[Category].Title : FString();
	}

	FString Detail(int32 Category)
	{
		const auto& Rows = Private::All();
		return Rows.IsValidIndex(Category) ? Rows[Category].Hint : FString();
	}

	TArray<EGloamHeroClass> Matches(int32 Category)
	{
		const auto& Rows = Private::All();
		return Rows.IsValidIndex(Category) ? Rows[Category].Heroes : TArray<EGloamHeroClass>();
	}

	FString Reason(int32 Category, EGloamHeroClass Hero)
	{
		const auto& Rows = Private::All();
		const int32 Index = GloamIndex(Hero);
		if (!Rows.IsValidIndex(Category) || !Rows[Category].Reasons.IsValidIndex(Index)) { return {}; }
		return Rows[Category].Reasons[Index];
	}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHeroFinderTest, "Gloamdelve.Ui.HeroFinder",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamHeroFinderTest::RunTest(const FString& Parameters)
{
	using C = EGloamHeroClass;
	// Reference counts from the exported skill and weapon tables and class base stats.
	constexpr int32 Expected[] = {
		19, 17, 20, 17, 8, 10, 10, 13, 11, 12, // Force through Wind
		12, 34, 14,                            // Edge, Point, Weight
		13, 12, 12, 12, 11,                   // Staves, Mauls, Bows, Knives, Tools
		10, 14, 16, 12, 10                     // Durable through Versatile
	};
	const int32 Count = GloamHeroFinder::CategoryCount();
	TestEqual(TEXT("Filter count"), Count, static_cast<int32>(UE_ARRAY_COUNT(Expected)));
	TestEqual(TEXT("Roster size"), GloamCount<C>(), 60);

	TSet<C> ElementHeroes, WeaponHeroes, FamilyHeroes;
	constexpr int32 FirstFamily = GloamCount<EGloamElement>() + GloamCount<EGloamHurt>();
	TSet<FString> Labels;
	for (int32 I = 0; I < Count; ++I)
	{
		const FString Title = GloamHeroFinder::Label(I);
		const FString Hint = GloamHeroFinder::Detail(I);
		const auto Heroes = GloamHeroFinder::Matches(I);
		TestTrue(TEXT("Short distinct label"), !Title.IsEmpty() && Title.Len() <= 16 && !Labels.Contains(Title));
		Labels.Add(Title);
		TestTrue(Title + TEXT(" has a short hint"), !Hint.IsEmpty() && Hint.Len() <= 75);
		TestTrue(Title + TEXT(" offers a choice"), Heroes.Num() >= 2);
		if (I < static_cast<int32>(UE_ARRAY_COUNT(Expected)))
		{
			TestEqual(Title + TEXT(" match count"), Heroes.Num(), Expected[I]);
		}
		int32 Last = INDEX_NONE;
		for (C Hero : Heroes)
		{
			TestTrue(Title + TEXT(" distinct heroes in roster order"), Hero < C::Count && GloamIndex(Hero) > Last);
			Last = GloamIndex(Hero);
		}
		for (int32 J = 0; J < GloamCount<C>(); ++J)
		{
			const C Hero = static_cast<C>(J);
			const bool bFound = Heroes.Contains(Hero);
			const FString Why = GloamHeroFinder::Reason(I, Hero);
			const FString At = FString::Printf(TEXT("%s / hero %d"), *Title, J);
			TestTrue(At + TEXT(" reason for matches only"), bFound ? (!Why.IsEmpty() && Why.Len() <= 32) : Why.IsEmpty());
			const auto& Info = GloamRules::Class(Hero);
			if (I < GloamCount<EGloamElement>())
			{
				bool bLearned = false;
				for (EGloamSpell Id : Info.Spells)
				{
					if (Id != EGloamSpell::None && GloamIndex(GloamRules::Spell(Id).Element) == I) { bLearned = true; }
				}
				TestEqual(At + TEXT(" matches skill list"), bFound, bLearned);
				if (bFound) { ElementHeroes.Add(Hero); }
			}
			else if (I < FirstFamily)
			{
				const auto* Weapon = GloamArmoury::Kind(Info.StartWeapon);
				TestEqual(At + TEXT(" matches starter profile"), bFound, Weapon && GloamIndex(Weapon->Hurt) == I - GloamCount<EGloamElement>());
				if (bFound) { WeaponHeroes.Add(Hero); }
			}
			else if (I < FirstFamily + 5)
			{
				const auto* Weapon = GloamArmoury::Kind(Info.StartWeapon);
				const auto* Family = Weapon ? GloamArmoury::Family(Weapon->Family) : nullptr;
				TestEqual(At + TEXT(" matches starter family"), bFound, Family && Title == Family->Name.ToString());
				if (bFound) { FamilyHeroes.Add(Hero); }
			}
		}
	}
	TestEqual(TEXT("All heroes found by skill"), ElementHeroes.Num(), GloamCount<C>());
	TestEqual(TEXT("All heroes found by weapon"), WeaponHeroes.Num(), GloamCount<C>());
	TestEqual(TEXT("All heroes found by family"), FamilyHeroes.Num(), GloamCount<C>());
	TestTrue(TEXT("Out of range is safe"), GloamHeroFinder::Matches(-1).IsEmpty() && GloamHeroFinder::Matches(Count).IsEmpty()
		&& GloamHeroFinder::Reason(0, C::Count).IsEmpty() && GloamHeroFinder::Label(-1).IsEmpty() && GloamHeroFinder::Detail(Count).IsEmpty());
	return true;
}
#endif
