#include "Rules/GloamCalling.h"
#include "Rules/GloamCrests.h"

#include "GloamRules.h"
#include "Rules/GloamErrands.h"

#define LOCTEXT_NAMESPACE "GloamCalling"

namespace GloamCallingLocal
{
	constexpr int32 GreatFrom = 11;                      // level at which the great skills are learned
	constexpr int32 PriceBase = 100;
	constexpr int32 PricePerLevel = 10;
	constexpr float StartDamage = 0.9f;                  // every pair, until the sweeps say otherwise

	// The one place where a pair is tuned. Gauge: 0.7 to 1.4. Damage: 0.8 to 1.1. The tests hold both.
	TArray<GloamCalling::FPair> MakePairs()
	{
		using C = EGloamHeroClass;
		TArray<GloamCalling::FPair> Rows;
		Rows.Reserve(GloamCount<C>() * (GloamCount<C>() - 1));
		const auto Put = [&Rows](C First, C Second, float Gauge, float Damage, FText&& Name, FText&& Knot)
		{
			GloamCalling::FPair& Row = Rows.AddDefaulted_GetRef();
			Row.First = First;
			Row.Second = Second;
			Row.Gauge = Gauge;
			Row.Damage = Damage;
			Row.Name = MoveTemp(Name);
			Row.Knot = MoveTemp(Knot);
		};

		Put(C::Wizard, C::Bellwarden, 0.75f, StartDamage, LOCTEXT("LamplitBell", "Lamplit Bell"),
			LOCTEXT("LamplitBellKnot", "A borrowed skill that hits fills your next Lamp Dart: three seals or moths at once, or 60% more damage when the dart has no path."));
		Put(C::Wizard, C::Harrier, 0.70f, StartDamage, LOCTEXT("SnareAndStar", "Snare and Star"),
			LOCTEXT("SnareAndStarKnot", "The first spell you cast on a foe that a borrowed skill holds, pins or nets costs half."));
		Put(C::Wizard, C::Wickblade, 0.80f, StartDamage, LOCTEXT("QuietLantern", "Quiet Lantern"),
			LOCTEXT("QuietLanternKnot", "A spell within 1.5 seconds after a borrowed skill is cast 40% faster."));
		Put(C::Wizard, C::Clockwright, 0.85f, StartDamage, LOCTEXT("OrreryKeeper", "Orrery Keeper"),
			LOCTEXT("OrreryKeeperKnot", "Your darts make the nearest machine shoot at the same foe for 2 seconds, and your wards cover machines within 3 meters."));

		Put(C::Bellwarden, C::Wizard, 1.40f, StartDamage, LOCTEXT("TideBell", "Tide Bell"),
			LOCTEXT("TideBellKnot", "Each borrowed spell that hits three foes or more gives 10 Pressure."));
		Put(C::Bellwarden, C::Harrier, 0.80f, StartDamage, LOCTEXT("PierWarden", "Pier Warden"),
			LOCTEXT("PierWardenKnot", "The third blow of the maul staggers every foe that a borrowed skill holds, the large ones too."));
		Put(C::Bellwarden, C::Wickblade, 1.10f, StartDamage, LOCTEXT("BurningAnchor", "Burning Anchor"),
			LOCTEXT("BurningAnchorKnot", "A foe you pulled, hooked or changed places with burns when the maul meets it."));
		Put(C::Bellwarden, C::Clockwright, 1.20f, StartDamage, LOCTEXT("BoilerHand", "Boiler Hand"),
			LOCTEXT("BoilerHandKnot", "The maul winds a machine it touches: 40% faster for 3 seconds. The machine takes no harm."));

		Put(C::Harrier, C::Wizard, 1.40f, StartDamage, LOCTEXT("StormFletcher", "Storm Fletcher"),
			LOCTEXT("StormFletcherKnot", "Your next barb after a borrowed spell carries its element and can set off a reaction."));
		Put(C::Harrier, C::Bellwarden, 1.20f, StartDamage, LOCTEXT("DeckHunter", "Deck Hunter"),
			LOCTEXT("DeckHunterKnot", "Your barbs push foes closer than 2.5 meters, and a borrowed blow that staggers gives your dodge back."));
		Put(C::Harrier, C::Wickblade, 1.40f, StartDamage, LOCTEXT("NightPoacher", "Night Poacher"),
			LOCTEXT("NightPoacherKnot", "The first barb after a borrowed skill is always a critical hit."));
		Put(C::Harrier, C::Clockwright, 1.40f, StartDamage, LOCTEXT("TrapWright", "Trap Wright"),
			LOCTEXT("TrapWrightKnot", "Snares and nets count as posts for Coil Post, and machines aim at what the hound bites."));

		Put(C::Wickblade, C::Wizard, 1.20f, StartDamage, LOCTEXT("CandleThief", "Candle Thief"),
			LOCTEXT("CandleThiefKnot", "A borrowed spell that differs from the skill before it gives 14 Flow in place of 8."));
		Put(C::Wickblade, C::Bellwarden, 0.90f, StartDamage, LOCTEXT("LoudShadow", "Loud Shadow"),
			LOCTEXT("LoudShadowKnot", "At 60 Flow or more a borrowed skill staggers small foes."));
		Put(C::Wickblade, C::Harrier, 0.75f, StartDamage, LOCTEXT("BarbAndWick", "Barb and Wick"),
			LOCTEXT("BarbAndWickKnot", "On a foe that bleeds or is pinned, every cut is a crossed cut."));
		Put(C::Wickblade, C::Clockwright, 1.05f, StartDamage, LOCTEXT("ClockCutter", "Clock Cutter"),
			LOCTEXT("ClockCutterKnot", "Cut a machine of yours and it bursts for 100% weapon damage, 1.6 meters around, and gives 12 Flow. Once a second at most."));

		Put(C::Clockwright, C::Wizard, 1.15f, StartDamage, LOCTEXT("SkyMender", "Sky Mender"),
			LOCTEXT("SkyMenderKnot", "A borrowed spell that passes a machine is copied by it at 20% strength. One machine for each cast."));
		Put(C::Clockwright, C::Bellwarden, 0.85f, StartDamage, LOCTEXT("Ironmonger", "Ironmonger"),
			LOCTEXT("IronmongerKnot", "A borrowed skill mends all machines within 4 meters by 15%."));
		Put(C::Clockwright, C::Harrier, 0.70f, StartDamage, LOCTEXT("KennelSmith", "Kennel Smith"),
			LOCTEXT("KennelSmithKnot", "The hound counts as a machine while it is there, and what it bites is marked for the others."));
		Put(C::Clockwright, C::Wickblade, 0.95f, StartDamage, LOCTEXT("LanternFitter", "Lantern Fitter"),
			LOCTEXT("LanternFitterKnot", "A machine that ends its life leaves a flame of 100% weapon damage, 1.5 meters around, and gives 6 Tension."));

		// For a Vigil pairing each calling brings one part of the knot. Cost and damage
		// follow the lender. Keep the original twenty pairs and their tuning untouched.
		struct FPart { FText Source, Companion, Gift, Reply; float Price, Power; };
		const FPart Parts[] = {
			{ LOCTEXT("SourceWizard", "Lamplit"), LOCTEXT("CompanionWizard", "Reader"),
				LOCTEXT("GiftWizard", "Mend 2% of your health."), LOCTEXT("ReplyWizard", "Gain a 6% ward for 3 seconds."), 1.15f, 0.92f },
			{ LOCTEXT("SourceBellwarden", "Brass"), LOCTEXT("CompanionBellwarden", "Keeper"),
				LOCTEXT("GiftBellwarden", "Gain 4 Pressure."), LOCTEXT("ReplyBellwarden", "Push foes within 3 meters away."), 0.90f, 0.95f },
			{ LOCTEXT("SourceHarrier", "Reef"), LOCTEXT("CompanionHarrier", "Scout"),
				LOCTEXT("GiftHarrier", "Gain 4 Focus."), LOCTEXT("ReplyHarrier", "Root the nearest foe within 7 meters for 1 second."), 0.80f, 0.92f },
			{ LOCTEXT("SourceWickblade", "Veiled"), LOCTEXT("CompanionWickblade", "Blade"),
				LOCTEXT("GiftWickblade", "Mend 2% of your health."), LOCTEXT("ReplyWickblade", "Weaken nearby foes by 15% for 3 seconds."), 1.00f, 0.92f },
			{ LOCTEXT("SourceClockwright", "Clockwork"), LOCTEXT("CompanionClockwright", "Tinker"),
				LOCTEXT("GiftClockwright", "Gain 4 Tension."), LOCTEXT("ReplyClockwright", "Gain 6 more gauge."), 1.05f, 0.95f },
			{ LOCTEXT("SourceTidecaller", "Salt"), LOCTEXT("CompanionTidecaller", "Diver"),
				LOCTEXT("GiftTidecaller", "Gain 4 Tide."), LOCTEXT("ReplyTidecaller", "Call a small wave that chills nearby foes."), 1.08f, 0.91f },
			{ LOCTEXT("SourceAshsmith", "Tempered"), LOCTEXT("CompanionAshsmith", "Smith"),
				LOCTEXT("GiftAshsmith", "Gain 4 Heat."), LOCTEXT("ReplyAshsmith", "Cast a shower of sparks that burns nearby foes."), 0.91f, 0.93f },
			{ LOCTEXT("SourceThornkeeper", "Wild"), LOCTEXT("CompanionThornkeeper", "Gardener"),
				LOCTEXT("GiftThornkeeper", "Gain 4 Sap."), LOCTEXT("ReplyThornkeeper", "Mend 3% of your health."), 1.00f, 0.93f },
			{ LOCTEXT("SourceStormrunner", "Tempest"), LOCTEXT("CompanionStormrunner", "Dancer"),
				LOCTEXT("GiftStormrunner", "Gain 4 Charge."), LOCTEXT("ReplyStormrunner", "Jolt the nearest foe within 8 meters."), 1.06f, 0.92f },
			{ LOCTEXT("SourceGravebinder", "Hollow"), LOCTEXT("CompanionGravebinder", "Mourner"),
				LOCTEXT("GiftGravebinder", "Gain 4 Vigil."), LOCTEXT("ReplyGravebinder", "Mend 5% of your health if you are below half."), 1.04f, 0.92f },
#include "Rules/GloamReachPairs.inl"
		};
		static_assert(UE_ARRAY_COUNT(Parts) == static_cast<int32>(C::Count), "Every calling needs a pair of gifts");
		for (int32 i = 0; i < GloamCount<C>(); ++i)
		{
			for (int32 j = 0; j < GloamCount<C>(); ++j)
			{
				if (i == j || (i < GloamIndex(C::Tidecaller) && j < GloamIndex(C::Tidecaller))) { continue; }
				const FPart& One = Parts[i];
				const FPart& Two = Parts[j];
				Put(static_cast<C>(i), static_cast<C>(j), Two.Price, Two.Power,
					FText::Format(LOCTEXT("VigilPair", "{0} {1}"), One.Source, Two.Companion),
					FText::Format(LOCTEXT("VigilKnot", "After a borrowed skill succeeds, receive both gifts. {0} {1}"), One.Gift, Two.Reply));
			}
		}
		return Rows;
	}

	bool IsRealClass(EGloamHeroClass Which) { return Which < EGloamHeroClass::Count; }

	bool CanLend(EGloamHeroClass Which, EGloamSpell Spell)
	{
		return Spell != EGloamSpell::None && IsRealClass(Which) && GloamCalling::Lends(Which).Contains(Spell);
	}

	bool HasSecond(const FGloamHeroSave& Hero)
	{
		return IsRealClass(Hero.Calling) && Hero.Calling != Hero.HeroClass;
	}

	// The same three of the same class, in whatever order.
	bool IsSameThree(const FGloamHeroSave& Hero, EGloamHeroClass Which, const TArray<EGloamSpell>& Three)
	{
		if (!HasSecond(Hero) || Hero.Calling != Which || Three.Num() != Hero.SecondButtons.Num())
		{
			return false;
		}
		for (const EGloamSpell Each : Three)
		{
			if (!Hero.SecondButtons.Contains(Each)) { return false; }
		}
		return true;
	}

	bool Stays(EGloamSpell Spell, EGloamHeroClass Which, const TArray<EGloamSpell>& Three)
	{
		return Three.Contains(Spell) && CanLend(Which, Spell);
	}

	// Lenses that would come out of the skills that leave.
	int32 LensesOut(const FGloamHeroSave& Hero, EGloamHeroClass Which, const TArray<EGloamSpell>& Three)
	{
		int32 Count = 0;
		for (const EGloamSpell Each : Hero.SecondButtons)
		{
			const FGloamLensRack* Rack = HasSecond(Hero) && !Stays(Each, Which, Three) ? Hero.SetLenses.Find(Each) : nullptr;
			Count += Rack ? (Rack->First.IsValid() ? 1 : 0) + (Rack->Second.IsValid() ? 1 : 0) : 0;
		}
		return Count;
	}

	// A contract that asks for a skill the hero no longer has could never be ended: it takes another one, and keeps its count.
	void MendContracts(FGloamHeroSave& Hero)
	{
		for (FGloamContractState& Each : Hero.Contracts)
		{
			if (Each.Kind != EGloamContract::ElitesWithSkill || GloamCalling::Knows(Hero, Each.Skill))
			{
				continue;
			}
			const EGloamSpell* Other = Hero.SecondButtons.FindByPredicate([](EGloamSpell Spell) { return GloamRules::LensFits(EGloamLens::Hungry, Spell); });
			Each.Skill = Other ? *Other : GloamRules::Class(Hero.HeroClass).Spells[0];
		}
	}
}

// ---------------------------------------------------------------- The table

const TArray<GloamCalling::FPair>& GloamCalling::Pairs()
{
	static const TArray<FPair> Rows = GloamCallingLocal::MakePairs();
	return Rows;
}

const GloamCalling::FPair& GloamCalling::Pair(EGloamHeroClass First, EGloamHeroClass Second)
{
	static const FPair Nobody{};
	const FPair* Found = Pairs().FindByPredicate([First, Second](const FPair& Each) { return Each.First == First && Each.Second == Second; });
	return Found ? *Found : Nobody;
}

const GloamCalling::FPair& GloamCalling::Of(const FGloamHeroSave& Hero)
{
	return Pair(Hero.HeroClass, Hero.Calling);
}

bool GloamCalling::HasKnot(const FGloamHeroSave& Hero, EGloamHeroClass First, EGloamHeroClass Second)
{
	return Second < EGloamHeroClass::Count && Hero.HeroClass == First && Hero.Calling == Second && First != Second;
}

FName GloamCalling::Icon(EGloamHeroClass First, EGloamHeroClass Second)
{
	const UEnum* Names = StaticEnum<EGloamHeroClass>();
	return FName(TEXT("T_Icon_Calling_") + Names->GetNameStringByValue(static_cast<int64>(First)) + Names->GetNameStringByValue(static_cast<int64>(Second)));
}

TConstArrayView<EGloamSpell> GloamCalling::Lends(EGloamHeroClass Which)
{
	if (!GloamCallingLocal::IsRealClass(Which))
	{
		return TConstArrayView<EGloamSpell>();
	}
	const FGloamClassInfo& Row = GloamRules::Class(Which);     // the table lives as long as the game does
	return TConstArrayView<EGloamSpell>(&Row.Spells[1], GloamConst::ClassSpellCount - 1);
}

bool GloamCalling::IsGreat(EGloamSpell Spell)
{
	return Spell != EGloamSpell::None && Spell < EGloamSpell::Count && GloamRules::Spell(Spell).UnlockLevel >= GloamCallingLocal::GreatFrom;
}

// ---------------------------------------------------------------- Choosing

bool GloamCalling::MayChoose(const FGloamHeroSave& Hero)
{
	return Hero.Level >= FirstLevel;
}

int32 GloamCalling::Cost(const FGloamHeroSave& Hero)
{
	return GloamCallingLocal::HasSecond(Hero) ? GloamCallingLocal::PriceBase + GloamCallingLocal::PricePerLevel * FMath::Clamp(Hero.Level, 1, 100000) : 0;
}

int32 GloamCalling::PriceOf(const FGloamHeroSave& Hero, EGloamHeroClass Which, const TArray<EGloamSpell>& Three)
{
	return GloamCallingLocal::IsSameThree(Hero, Which, Three) ? 0 : Cost(Hero);
}

int32 GloamCalling::PointsBack(const FGloamHeroSave& Hero, EGloamHeroClass Which, const TArray<EGloamSpell>& Three)
{
	int32 Points = 0;
	for (const EGloamSpell Each : Hero.SecondButtons)
	{
		if (IsBorrowed(Hero, Each) && !GloamCallingLocal::Stays(Each, Which, Three))
		{
			Points += FMath::Max(Hero.SpellRanks.FindRef(Each) - 1, 0);       // the first rank was a gift
		}
	}
	return Points;
}

FText GloamCalling::WhyNot(const FGloamHeroSave& Hero, EGloamHeroClass Which, const TArray<EGloamSpell>& Three)
{
	using namespace GloamCallingLocal;
	if (!MayChoose(Hero))
	{
		return FText::Format(LOCTEXT("TooEarly", "The second calling opens at level {0}."), FirstLevel);
	}
	if (!IsRealClass(Which) || Which == Hero.HeroClass)
	{
		return LOCTEXT("OtherClass", "It has to be another class than your own.");
	}
	if (Three.Num() != Places)
	{
		return LOCTEXT("NotThree", "Choose three skills.");
	}
	int32 Great = 0;
	for (int32 Index = 0; Index < Three.Num(); ++Index)
	{
		if (!CanLend(Which, Three[Index]))
		{
			return LOCTEXT("NotLent", "Choose three skills of that class. It keeps its basic attack to itself.");
		}
		if (Three.Find(Three[Index]) != Index)
		{
			return LOCTEXT("Twice", "Choose three different skills.");
		}
		Great += IsGreat(Three[Index]) ? 1 : 0;
	}
	if (Great > 1)
	{
		return LOCTEXT("TwoGreat", "Only one of the three may be a great skill.");
	}
	if (Hero.Calling == Which && Hero.SecondButtons == Three)
	{
		return LOCTEXT("SameThree", "You have these three already.");
	}
	const int32 Price = PriceOf(Hero, Which, Three);
	if (Hero.Filings < Price)
	{
		return FText::Format(LOCTEXT("TooDear", "That costs {0} filings, and you have {1}."), GloamRules::ShortNumber(Price), GloamRules::ShortNumber(Hero.Filings));
	}
	const int32 Out = LensesOut(Hero, Which, Three);
	if (Out > 0 && Hero.Lenses.Num() + Out > GloamErrands::TrayRoom(Hero))
	{
		return FText::Format(LOCTEXT("TrayFull", "Your lens tray has no room for the {0} {0}|plural(one=lens,other=lenses) in the skills that leave."), Out);
	}
	return FText::GetEmpty();
}

bool GloamCalling::Choose(FGloamHeroSave& Hero, EGloamHeroClass Which, const TArray<EGloamSpell>& Three)
{
	if (!WhyNot(Hero, Which, Three).IsEmpty())
	{
		return false;
	}
	const TArray<EGloamSpell> Chosen = Three;                  // may be the hero's own list
	Hero.Filings -= PriceOf(Hero, Which, Chosen);
	Hero.SpellPoints += PointsBack(Hero, Which, Chosen);
	for (const EGloamSpell Each : Hero.SecondButtons)
	{
		if (!IsBorrowed(Hero, Each) || GloamCallingLocal::Stays(Each, Which, Chosen))
		{
			continue;
		}
		Hero.SpellRanks.Remove(Each);                          // its path stays in Paths and wakes when the skill comes back
		FGloamLensRack Rack;
		if (Hero.SetLenses.RemoveAndCopyValue(Each, Rack))
		{
			if (Rack.First.IsValid()) { Hero.Lenses.Add(Rack.First); }
			if (Rack.Second.IsValid()) { Hero.Lenses.Add(Rack.Second); }
		}
	}
	Hero.Calling = Which;
	Hero.SecondButtons = Chosen;
	for (const EGloamSpell Each : Chosen)
	{
		int32& Rank = Hero.SpellRanks.FindOrAdd(Each, 1);
		Rank = FMath::Clamp(Rank, 1, TopBorrowed);
	}
	GloamCallingLocal::MendContracts(Hero);
	return true;
}

bool GloamCalling::SetSecond(FGloamHeroSave& Hero, int32 Place, EGloamSpell Spell)
{
	const int32 Before = IsBorrowed(Hero, Spell) ? Hero.SecondButtons.Find(Spell) : INDEX_NONE;
	if (Before == INDEX_NONE || !Hero.SecondButtons.IsValidIndex(Place) || Before == Place)
	{
		return false;
	}
	Hero.SecondButtons.Swap(Before, Place);
	return true;
}

// ---------------------------------------------------------------- Whose skill it is

bool GloamCalling::IsOwn(const FGloamHeroSave& Hero, EGloamSpell Spell)
{
	return Spell > EGloamSpell::None && Spell < EGloamSpell::Count && GloamRules::Spell(Spell).HeroClass == Hero.HeroClass;
}

bool GloamCalling::IsBorrowed(const FGloamHeroSave& Hero, EGloamSpell Spell)
{
	return Spell != EGloamSpell::None && GloamCallingLocal::HasSecond(Hero) && Hero.SecondButtons.Contains(Spell);
}

bool GloamCalling::Knows(const FGloamHeroSave& Hero, EGloamSpell Spell)
{
	return IsOwn(Hero, Spell) || IsBorrowed(Hero, Spell);
}

int32 GloamCalling::TopRank(const FGloamHeroSave& Hero, EGloamSpell Spell)
{
	return IsOwn(Hero, Spell) ? GloamCrests::Limit(Hero.Level) : IsBorrowed(Hero, Spell) ? TopBorrowed : 0;
}

void GloamCalling::Shape(const FGloamHeroSave& Hero, EGloamSpell Spell, FGloamSpellNumbers& Numbers, FGloamLensEffect& Effect)
{
	if (!IsBorrowed(Hero, Spell))
	{
		return;
	}
	const FPair& Row = Of(Hero);
	Numbers.Mana *= Numbers.Mana > 0.f ? Row.Gauge : GiveShare;
	if (Spell != EGloamSpell::LensWard)                        // its "damage" is the health that the pane holds
	{
		Numbers.Damage *= Row.Damage;
		Effect.DamageScale *= Row.Damage;
	}
}

// ---------------------------------------------------------------- Points

int32 GloamCalling::SpellPointsFor(const FGloamHeroSave& Hero)
{
	const int32 PaidTo = FMath::Clamp(Hero.PointsGivenTo, 0, Hero.Level);
	return Hero.Level - 1 + FMath::Max(PaidTo - (FirstLevel - 1), 0);
}

int32 GloamCalling::PayPoints(FGloamHeroSave& Hero)
{
	const int32 Before = SpellPointsFor(Hero);
	Hero.PointsGivenTo = FMath::Max(Hero.Level, 1);
	const int32 More = SpellPointsFor(Hero) - Before;
	Hero.SpellPoints += More;
	return More;
}

// ---------------------------------------------------------------- Loading

void GloamCalling::Repair(FGloamHeroSave& Hero)
{
	using namespace GloamCallingLocal;
	Hero.PointsGivenTo = FMath::Max(Hero.Level, 1);            // the hero's own Repair counts the unspent points anew from this
	if (!HasSecond(Hero) || !MayChoose(Hero))
	{
		Hero.Calling = EGloamHeroClass::Count;
		Hero.SecondButtons.Init(EGloamSpell::None, Places);
		return;
	}

	// What is sound stays on its button; a hole is filled with the first skill of that class that is free, so there are always three.
	Hero.SecondButtons.SetNum(Places);
	bool bGreat = false;
	for (int32 Index = 0; Index < Places; ++Index)
	{
		EGloamSpell& Each = Hero.SecondButtons[Index];
		const bool bTwice = Hero.SecondButtons.Find(Each) < Index;
		if (!CanLend(Hero.Calling, Each) || bTwice || (IsGreat(Each) && bGreat))
		{
			Each = EGloamSpell::None;
		}
		bGreat |= IsGreat(Each);
	}
	for (int32 Index = 0; Index < Places; ++Index)
	{
		if (Hero.SecondButtons[Index] != EGloamSpell::None)
		{
			continue;
		}
		for (const EGloamSpell Other : Lends(Hero.Calling))
		{
			if (Other != EGloamSpell::None && !IsGreat(Other) && !Hero.SecondButtons.Contains(Other))
			{
				Hero.SecondButtons[Index] = Other;
				break;
			}
		}
	}
}

#undef LOCTEXT_NAMESPACE
