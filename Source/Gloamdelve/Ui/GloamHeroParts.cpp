#include "Ui/GloamHeroParts.h"

#include "Foes/GloamCompanion.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamSkillHits.h"
#include "GloamUi.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamPaths.h"
#include "Ui/GloamFieldBookPage.h"

namespace GloamHeroParts
{
	using namespace GloamStyle;

	const FGloamItem& Nothing()
	{
		static const FGloamItem Empty;
		return Empty;
	}

	const FGloamItem& PackItem(const UGloamHero& Who, int32 Index)
	{
		const TArray<FGloamItem>& Pack = Who.Data().Pack;
		return Pack.IsValidIndex(Index) ? Pack[Index] : Nothing();
	}

	FString NameOf(const FGloamItem& Item)
	{
		if (!Item.Name.IsEmpty()) { return Item.Name; }
		const FGloamItemBase* Row = GloamRules::FindBase(Item.Base);
		return Row ? Row->Name.ToString() : Item.Base.ToString();
	}

	void Dark(FGloamGui& G)
	{
		G.Cover(FLinearColor(0.005f, 0.007f, 0.009f, 0.97f), FLinearColor(0.012f, 0.014f, 0.015f, 0.98f));
	}

	void Purse(FGloamGui& G, float Right, float MiddleY, int32 Filings)
	{
		const FString Words = FString::Printf(TEXT("%s filings"), *Short(Filings));
		const float Long = G.Measure(Words, 20.f, EGloamFace::Bold).X;
		G.Fit(FSlateRect(Right - Long - 4.f, MiddleY - 20.f, Right, MiddleY + 20.f), Words, 20.f, Amber, EGloamAlign::Right, EGloamFace::Bold);
		const FVector2f Heap[] = { FVector2f(Right - Long - 38.f, MiddleY + 10.f), FVector2f(Right - Long - 26.f, MiddleY - 9.f), FVector2f(Right - Long - 14.f, MiddleY + 10.f) };
		G.Poly(Heap, Brass);
	}

	void KeeperHeading(FGloamGui& G, EGloamFolk Who, const TCHAR* Elsewhere, bool bAtHome)
	{
		const FString Name = bAtHome ? GloamRules::FolkName(Who).ToString() : FString();
		const FString Trade = bAtHome ? GloamRules::FolkTrade(Who).ToString() : FString();
		if (Name.IsEmpty())
		{
			G.Heading(48.f, 34.f, Elsewhere, 34.f);
		}
		else
		{
			G.Fit(FSlateRect(48.f, 26.f, 520.f, 68.f), Name.ToUpper(), 28.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(48.f, 66.f, 520.f, 94.f), Trade, 18.f, InkDim);
		}
		G.Rule(54.f, 100.f, 760.f);
	}

	// ------------------------------------------------------------ Lenses

	void LensPicture(FGloamGui& G, const FGloamLens& Lens, const FSlateRect& R, float A)
	{
		if (!Lens.IsValid()) { return; }
		const FGloamLensInfo& Row = GloamRules::Lens(Lens.Kind);
		const float Side = R.Right - R.Left;
		G.Picture(EnumIcon(TEXT("T_Lens_"), Lens.Kind), Row.Name.ToString(), FSlateRect(R.Left + Side * 0.06f, R.Top, R.Right - Side * 0.06f, R.Bottom - Side * 0.12f), Row.Colour, A);
		const float Pitch = Side * 0.15f;
		const float Y = R.Bottom - Side * 0.09f;
		const float Small = Side * 0.055f;
		for (int32 i = 0; i < GloamConst::LensQualities; ++i)
		{
			const FVector2f At((R.Left + R.Right) * 0.5f + (i - (GloamConst::LensQualities - 1) * 0.5f) * Pitch, Y);
			const FVector2f Pip[] = { At + FVector2f(0.f, -Small), At + FVector2f(Small, 0.f), At + FVector2f(0.f, Small), At + FVector2f(-Small, 0.f) };
			G.Poly(Pip, i < Lens.Quality ? WithAlpha(Amber, A) : FLinearColor(0.10f, 0.09f, 0.07f, 0.9f * A));
		}
	}

	bool MaySet(const UGloamHero& Who, EGloamSpell Spell, int32 Place, EGloamLens Kind)
	{
		return Kind != EGloamLens::None && GloamRules::LensFits(Kind, Spell) && Who.LensOn(Spell, 1 - Place).Kind != Kind;
	}

	int32 FillablePlaces(const UGloamHero& Who)
	{
		const TArray<FGloamLens>& Tray = Who.Data().Lenses;
		if (Tray.Num() == 0) { return 0; }
		int32 Count = 0;
		for (int32 Row = 1; Row <= SkillRows(&Who); ++Row)
		{
			const EGloamSpell Spell = SkillInRow(&Who, Row);
			if (Spell == EGloamSpell::None) { continue; }
			const int32 Places = FMath::Min(2, GloamRules::LensPlaces(Who.RankOf(Spell)));
			for (int32 Place = 0; Place < Places; ++Place)
			{
				if (Who.LensOn(Spell, Place).IsValid()) { continue; }
				for (const FGloamLens& One : Tray)
				{
					if (MaySet(Who, Spell, Place, One.Kind)) { ++Count; break; }
				}
			}
		}
		return FMath::Min(Count, Tray.Num());
	}

	FGloamHeroSave LensesOnly(const FGloamHeroSave& Hero)
	{
		FGloamHeroSave Light;                                              // without the pack, which is large
		Light.HeroClass = Hero.HeroClass;
		Light.Level = Hero.Level;
		Light.SpellRanks = Hero.SpellRanks;
		Light.Masteries = Hero.Masteries;
		Light.SetLenses = Hero.SetLenses;
		Light.Paths = Hero.Paths;
		Light.Calling = Hero.Calling;                                      // the pair shapes what is borrowed
		Light.SecondButtons = Hero.SecondButtons;
		if (GloamCompanions::HasGift(Hero, EGloamCompanion::Isolt))        // her keepsake is in every range; her gear stays behind
		{
			FGloamCompanionState& Friend = Light.Companions.Add(EGloamCompanion::Isolt);
			Friend.bKnown = true;
			Friend.bKeepsake = true;
		}
		return Light;
	}

	int32 SkillRows(const UGloamHero* Who)
	{
		int32 Count = GloamConst::ClassSpellCount;
		if (Who && Who->Data().Calling != EGloamHeroClass::Count)
		{
			for (const EGloamSpell Each : GloamCalling::Lends(Who->Data().Calling)) { Count += GloamCalling::IsBorrowed(Who->Data(), Each) ? 1 : 0; }
		}
		return Count;
	}

	EGloamSpell SkillInRow(const UGloamHero* Who, int32 Row)
	{
		if (Row < 1) { return EGloamSpell::None; }
		if (Row <= GloamConst::ClassSpellCount) { return GloamRules::Class(Who ? Who->HeroClass() : EGloamHeroClass::Wizard).Spells[Row - 1]; }
		int32 Left = Row - GloamConst::ClassSpellCount;
		if (Who && Who->Data().Calling != EGloamHeroClass::Count)
		{
			for (const EGloamSpell Each : GloamCalling::Lends(Who->Data().Calling))
			{
				if (GloamCalling::IsBorrowed(Who->Data(), Each) && --Left == 0) { return Each; }
			}
		}
		return EGloamSpell::None;
	}

	int32& SkillRow()
	{
		static int32 Row = 1;
		return Row;
	}

	FSlateRect SkillRowBox(int32 Rows, int32 Row, float X, float Wide)
	{
		const float Pitch = Rows <= GloamConst::ClassSpellCount ? 109.f : 872.f / Rows;
		return Box(X, 122.f + (Row - 1) * Pitch, Wide, Pitch - (Rows <= GloamConst::ClassSpellCount ? 11.f : 7.f));
	}

	// ------------------------------------------------------------ Skills

	// What the numbers of a skill are called. Most keep the plain names.
	struct FSkillWords
	{
		const TCHAR* Damage = TEXT("Damage");
		const TCHAR* Range = TEXT("Range");
		const TCHAR* Radius = TEXT("Radius");
		const TCHAR* Seconds = TEXT("Lasts");
		const TCHAR* Count = TEXT("Count");
		const TCHAR* Gain = TEXT("%s from each hit");
		bool bHalfWidth = false;                  // Radius is half the width of a line
		bool bShare = false;                      // Damage is a share of the next hit, not of the weapon
		bool bPerSecond = false;                  // the cost is paid for as long as the button is held
	};

	FSkillWords WordsFor(EGloamSpell Spell)
	{
		FSkillWords W;
		auto Wide = [&W]() { W.bHalfWidth = true; W.Radius = TEXT("Width"); };
		switch (Spell)
		{
		case EGloamSpell::GlassLance:      Wide(); break;
		case EGloamSpell::VoltTether:      W.Radius = TEXT("Length of a jump"); W.Count = TEXT("Jumps"); break;
		case EGloamSpell::StillPool:       W.Damage = TEXT("Damage, twice a second"); break;
		case EGloamSpell::LensWard:        W.Damage = TEXT("Absorbs"); break;
		case EGloamSpell::Lodestar:        W.Seconds = TEXT("Falls after"); break;
		case EGloamSpell::LittleOrrery:    W.Count = TEXT("Bodies"); break;
		case EGloamSpell::MaulSwing:       W.Radius = TEXT("Radius of the third blow"); W.Count = TEXT("Blows"); break;
		case EGloamSpell::AnchorToss:      Wide(); break;
		case EGloamSpell::BreakerCharge:   Wide(); W.Seconds = TEXT("Rush takes"); break;
		case EGloamSpell::BrassGuard:      W.Damage = TEXT("Harm to those who strike you"); break;
		case EGloamSpell::Riptide:         W.Damage = TEXT("Damage of each turn"); W.Seconds = TEXT("One turn takes"); W.bPerSecond = true; break;
		case EGloamSpell::DeepToll:        W.Gain = TEXT("%s gained"); break;
		case EGloamSpell::FaultLine:       Wide(); break;
		case EGloamSpell::FanVolley:       W.Damage = TEXT("Damage of each bolt"); W.Count = TEXT("Bolts"); break;
		case EGloamSpell::ReelSnare:       W.Seconds = TEXT("Waits for"); W.Count = TEXT("Snares at once"); break;
		case EGloamSpell::HoundCall:       W.Damage = TEXT("Damage of the leap"); W.Seconds = TEXT("Hound stays roused"); break;
		case EGloamSpell::SmokeLamp:       W.Damage = TEXT("Damage, twice a second"); break;
		case EGloamSpell::PinningHarpoon:  Wide(); W.Seconds = TEXT("Pins for"); break;
		case EGloamSpell::GullFlock:       W.Damage = TEXT("Damage of each peck"); W.Count = TEXT("Gulls"); break;
		case EGloamSpell::BarbRain:        W.Damage = TEXT("Damage every 0.3 s"); break;
		// The Wickblade.
		case EGloamSpell::WickCut:         W.Range = TEXT("Reach"); W.Count = TEXT("Cuts in a row"); break;
		case EGloamSpell::LampToss:        W.Damage = TEXT("Damage of each pass"); W.Seconds = TEXT("Spins for"); W.Count = TEXT("Lamps"); break;
		case EGloamSpell::HeelTurn:        W.Count = TEXT("Knives"); break;
		case EGloamSpell::GutterOut:       W.Damage = TEXT("On the next hit"); W.bShare = true; W.Seconds = TEXT("Unseen for"); break;
		case EGloamSpell::HookAndPull:     Wide(); W.Range = TEXT("Length of the chain"); W.Count = TEXT("Hooks"); break;
		case EGloamSpell::ThousandWicks:   W.Damage = TEXT("Damage of each cut"); W.Radius = TEXT("Radius of the last burst"); W.Seconds = TEXT("Takes"); W.Count = TEXT("Cuts"); break;
		case EGloamSpell::LastLight:       W.Radius = TEXT("Scorch spreads"); W.Seconds = TEXT("Bursts after"); W.Count = TEXT("Foes marked"); break;
		// The Clockwright.
		case EGloamSpell::SpitterTurret:   W.Damage = TEXT("Damage of each shot"); W.Radius = TEXT("Radius of the last burst"); W.Seconds = TEXT("Stands for"); W.Count = TEXT("Turrets"); break;
		case EGloamSpell::ClockworkMice:   W.Damage = TEXT("Damage of each burst"); W.Radius = TEXT("Radius of a burst"); W.Seconds = TEXT("Run for up to"); W.Count = TEXT("Mice"); break;
		case EGloamSpell::CoilPost:        Wide(); W.Damage = TEXT("Damage of each arc"); W.Range = TEXT("Joins posts within"); W.Seconds = TEXT("Stands for"); W.Count = TEXT("Posts"); break;
		case EGloamSpell::Overwind:        W.Damage = TEXT("Burst of each machine"); W.Radius = TEXT("Radius of a burst"); break;
		case EGloamSpell::WalkingEngine:   W.Damage = TEXT("Damage of each blow"); W.Radius = TEXT("Radius of the stomp"); W.Seconds = TEXT("Stays for"); W.Count = TEXT("Engines"); break;
		case EGloamSpell::MagnetCrank:     W.Damage = TEXT("Damage, twice a second"); W.Radius = TEXT("Pulls from"); W.Seconds = TEXT("Pulls for"); break;
		case EGloamSpell::GreatOrrery:     W.Damage = TEXT("Damage of each pass"); W.Count = TEXT("Planets"); break;
		case EGloamSpell::SaltNeedle:      W.Count = TEXT("Shards"); break;
		case EGloamSpell::BoreWave:        Wide(); break;
		case EGloamSpell::Undertow:        W.Damage = TEXT("Damage per lash"); break;
		case EGloamSpell::FoamMantle:
		case EGloamSpell::IronApron:
		case EGloamSpell::StaticVeil:      W.Damage = TEXT("Damage on expiry"); break;
		case EGloamSpell::RimeLattice:     W.Seconds = TEXT("Roots for"); break;
		case EGloamSpell::Moonwell:
		case EGloamSpell::Crucible:
		case EGloamSpell::FurnaceMarch:
		case EGloamSpell::BramblePatch:
		case EGloamSpell::BallLightning:
		case EGloamSpell::MourningPool:    W.Damage = TEXT("Damage per pulse"); break;
		case EGloamSpell::DrowningSky:     W.Damage = TEXT("Damage per column"); W.Count = TEXT("Columns"); break;
		case EGloamSpell::ForgeBlow:
		case EGloamSpell::ArcKnife:        W.Range = TEXT("Reach"); break;
		case EGloamSpell::CinderFan:       W.Damage = TEXT("Damage per coal"); W.Count = TEXT("Coals"); break;
		case EGloamSpell::AnvilDrop:
		case EGloamSpell::WhiteHeat:
		case EGloamSpell::CanopyFall:
		case EGloamSpell::FuneralPyre:     W.Seconds = TEXT("Impact after"); break;
		case EGloamSpell::BriarArrow:      W.Count = TEXT("Arrows"); break;
		case EGloamSpell::SeedBurst:       W.Damage = TEXT("Damage per seed"); break;
		case EGloamSpell::SporeFlight:     W.Damage = TEXT("Damage per spore"); W.Count = TEXT("Spores"); break;
		case EGloamSpell::Barkskin:        W.Damage = TEXT("Damage per volley"); break;
		case EGloamSpell::RootKnot:        Wide(); W.Seconds = TEXT("Roots for"); break;
		case EGloamSpell::WildOrchard:     W.Damage = TEXT("Damage per shot"); W.Radius = TEXT("Firing range"); break;
		case EGloamSpell::ForkedSky:       W.Count = TEXT("Targets"); W.Radius = TEXT("Jump distance"); break;
		case EGloamSpell::Cloudburst:      W.Damage = TEXT("Damage per hit"); break;
		case EGloamSpell::FlashLine:       Wide(); W.Seconds = TEXT("Dash time"); break;
		case EGloamSpell::SkyBreak:        W.Damage = TEXT("Damage per bolt"); W.Count = TEXT("Bolts"); break;
		case EGloamSpell::SoulThread:      Wide(); break;
		case EGloamSpell::PaleRiders:      W.Damage = TEXT("Damage per rider"); W.Count = TEXT("Riders"); break;
		case EGloamSpell::LastRites:       W.Radius = TEXT("Jolt radius"); break;
		default: break;
		}
		return W;
	}

	const TCHAR* ElementName(EGloamElement Element)
	{
		static const TCHAR* const Names[] = {
			TEXT("Force"), TEXT("Ember"), TEXT("Brine"), TEXT("Volt"), TEXT("Frost"),
			TEXT("Venom"), TEXT("Shade"), TEXT("Radiance"), TEXT("Earth"), TEXT("Wind")
		};
		static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamElement::Count), "One name per element");
		return Names[FMath::Clamp(GloamIndex(Element), 0, GloamCount<EGloamElement>() - 1)];
	}

	TArray<FSkillLine> SkillLines(const UGloamHero& Who, EGloamSpell Spell, const FGloamHeroSave& SaveA, int32 RankA, const FGloamHeroSave& SaveB, int32 RankB)
	{
		TArray<FSkillLine> List;
		const FGloamSheet& Sheet = Who.Sheet();
		FGloamLensEffect EffectA;
		FGloamLensEffect EffectB;
		RankA = FMath::Max(1, RankA);
		RankB = FMath::Max(1, RankB);
		const FGloamPathInfo& WayA = GloamPaths::Row(Spell, GloamPaths::At(SaveA, Spell));      // the old skill is a row that changes nothing
		const FGloamPathInfo& WayB = GloamPaths::Row(Spell, GloamPaths::At(SaveB, Spell));
		const FGloamSpellNumbers A = GloamPaths::Shape(WayA, GloamRules::Tuned(SaveA, Spell, RankA, &EffectA));
		const FGloamSpellNumbers B = GloamPaths::Shape(WayB, GloamRules::Tuned(SaveB, Spell, RankB, &EffectB));
		const FSkillWords Words = WordsFor(Spell);
		const FString Gauge = GloamClassText::Gauge(Who.HeroClass());
		const bool bBasic = GloamRules::Class(Who.HeroClass()).Spells[0] == Spell;

		auto Line = [&List](const FString& Name, float Before, float After, TFunctionRef<FString(float)> Say, bool bLessIsGood = false)
		{
			FSkillLine One;
			One.Name = Name;
			One.Before = Say(Before);
			One.After = Say(After);
			if (One.Before != One.After) { One.Change = (After > Before) != bLessIsGood ? 1 : -1; }
			List.Add(MoveTemp(One));
		};
		auto Plain = [](float V) { return V != 0.f ? Short(V) : FString(TEXT("-")); };        // a dash: this rank does not do it yet
		auto Whole = [](float V) { return FString::Printf(TEXT("%.0f"), V); };
		auto Metres = [](float Cm) { return Cm > 0.f ? FString::Printf(TEXT("%.1f m"), Cm / 100.f) : FString(TEXT("-")); };
		auto Seconds = [](float S) { return FString::Printf(TEXT("%.2f s"), S); };
		auto Share = [](float V) { return V > 0.f ? Percent(V, 1) : FString(TEXT("-")); };

		if (Words.bShare) { Line(Words.Damage, A.Damage, B.Damage, [](float V) { return TEXT("+") + Percent(V); }); }
		else if (A.Damage > 0.f || B.Damage > 0.f)
		{
			Line(Words.Damage, GloamRules::TunedDamage(Sheet, SaveA, Spell, RankA) * WayA.Numbers.Damage,
				GloamRules::TunedDamage(Sheet, SaveB, Spell, RankB) * WayB.Numbers.Damage, Plain);
		}
		if (A.Mana < 0.f || B.Mana < 0.f) { Line(FString(Words.Gain).Replace(TEXT("%s"), *Gauge), -A.Mana, -B.Mana, Whole); }
		else if (A.Mana > 0.f || B.Mana > 0.f) { Line(Words.bPerSecond ? Gauge + TEXT(" per second") : TEXT("Costs ") + Gauge, A.Mana, B.Mana, Whole, true); }
		if (A.Cooldown > 0.f || B.Cooldown > 0.f)
		{
			const float Scale = bBasic ? 1.f / FMath::Max(0.1f, Sheet.CastRate) : Sheet.CooldownScale;
			Line(bBasic ? TEXT("Between attacks") : TEXT("Cooldown"), A.Cooldown * Scale, B.Cooldown * Scale, Seconds, true);
		}
		if (A.Range > 0.f || B.Range > 0.f) { Line(Words.Range, A.Range, B.Range, Metres); }
		if (A.Radius > 0.f || B.Radius > 0.f)
		{
			const float Twice = Words.bHalfWidth ? 2.f : 1.f;
			Line(Words.Radius, A.Radius * Twice, B.Radius * Twice, Metres);
		}
		if (A.Seconds > 0.f || B.Seconds > 0.f) { Line(Words.Seconds, A.Seconds, B.Seconds, Seconds); }
		if (A.Count > 1 || B.Count > 1) { Line(Words.Count, static_cast<float>(A.Count), static_cast<float>(B.Count), Whole); }
		else if (EffectA.Extra != 0 || EffectB.Extra != 0) { Line(TEXT("More at once"), static_cast<float>(EffectA.Extra), static_cast<float>(EffectB.Extra), Whole); }

		// What the lenses add beyond the numbers.
		const EGloamElement KindA = GloamRules::HitElement(Spell,RankA,EffectA.Element);
		const EGloamElement KindB = GloamRules::HitElement(Spell,RankB,EffectB.Element);
		if (KindA != KindB || EffectA.Element < EGloamElement::Count || EffectB.Element < EGloamElement::Count)
		{
			FSkillLine One;
			One.Name = TEXT("Element");
			One.Before = ElementName(KindA);
			One.After = ElementName(KindB);
			One.Change = One.Before != One.After ? 1 : 0;
			List.Add(MoveTemp(One));
		}
		if (EffectA.EchoChance > 0.f || EffectB.EchoChance > 0.f) { Line(TEXT("Casts again for nothing"), EffectA.EchoChance, EffectB.EchoChance, Share); }
		if (EffectA.Leech > 0.f || EffectB.Leech > 0.f) { Line(TEXT("Damage back as health"), EffectA.Leech, EffectB.Leech, Share); }
		if (EffectA.Gather > 0.f || EffectB.Gather > 0.f) { Line(TEXT("Draws foes in"), EffectA.Gather, EffectB.Gather, Metres); }
		if (EffectA.Shatter > 0.f || EffectB.Shatter > 0.f) { Line(TEXT("Burst, of weapon damage"), EffectA.Shatter, EffectB.Shatter, Share); }
		if (EffectA.Ward > 0.f || EffectB.Ward > 0.f) { Line(TEXT("Ward from each cast"), EffectA.Ward * Sheet.MaxHealth, EffectB.Ward * Sheet.MaxHealth, Plain); }
		return List;
	}

	// ------------------------------------------------------------ Contracts

	void ContractPicture(FGloamGui& G, const FGloamContractState& Contract, const FSlateRect& R, float A)
	{
		if (Contract.Kind == EGloamContract::ElitesWithSkill && Contract.Skill != EGloamSpell::None) { G.SpellPicture(Contract.Skill, R, A); return; }
		FName Icon;
		switch (Contract.Kind)
		{
		case EGloamContract::BeatOmen:         Icon = EnumIcon(TEXT("T_Omen_"), Contract.Omen); break;
		case EGloamContract::ReachFloorInTide: Icon = TEXT("T_Tab_Bell"); break;
		case EGloamContract::SmashMany:        Icon = TEXT("T_Bounty_SmashThings"); break;
		case EGloamContract::OpenChests:       Icon = TEXT("T_Bounty_OpenChests"); break;
		case EGloamContract::StreakOf:         Icon = TEXT("T_Bounty_FellFoes"); break;
		case EGloamContract::None:             return;
		default:                               Icon = EnumIcon(TEXT("T_Contract_"), Contract.Kind); break;
		}
		G.Picture(Icon, FString(), R, Brass, A);
	}

	void ChangeArrow(FGloamGui& G, const FVector2f& Middle, float Size, float Change)
	{
		if (FMath::Abs(Change) < 0.0005f)
		{
			G.Rect(FSlateRect(Middle.X - Size * 0.8f, Middle.Y - 2.f, Middle.X + Size * 0.8f, Middle.Y + 2.f), InkDim);
			return;
		}
		const float Up = Change > 0.f ? 1.f : -1.f;
		const FVector2f Shape[] = { Middle + FVector2f(0.f, -Size * Up), Middle + FVector2f(Size * 0.9f, Size * 0.7f * Up), Middle + FVector2f(-Size * 0.9f, Size * 0.7f * Up) };
		G.Poly(Shape, Change > 0.f ? Teal : Worse);
	}

	// ------------------------------------------------------------ The frame of the five tabs

	void FTabPage::Press(EGloamKey Key)
	{
		if (Key == EGloamKey::Prev) { Turn(-1); }
		else if (Key == EGloamKey::Next) { Turn(1); }
		else if (Key == EGloamKey::Satchel) { Jump(EGloamScreen::Satchel); }
		else if (Key == EGloamKey::Spells) { Jump(EGloamScreen::Spells); }
		else if (Key == EGloamKey::Lenses) { Jump(EGloamScreen::Lenses); }
		else if (Key == EGloamKey::Attributes) { Jump(EGloamScreen::Attributes); }
		else if (Key == EGloamKey::Masteries) { Jump(EGloamScreen::Masteries); }
	}

	void FTabPage::Accept(int32 Id, bool bByPad)
	{
		const int32 Index = Id - GloamHotId::TabBase;
		if (Index >= 0 && Index < TabCount) { Go(Tab(Index)); }
	}

	void FTabPage::StartKey()
	{
		if (UGloamUi* Screens = Ui()) { Screens->CloseScreen(); }
	}

	EGloamScreen FTabPage::Tab(int32 Index)
	{
		static const EGloamScreen All[TabCount] = { EGloamScreen::Satchel, EGloamScreen::Spells, EGloamScreen::Lenses, EGloamScreen::Attributes, EGloamScreen::Masteries };
		return All[FMath::Clamp(Index, 0, TabCount - 1)];
	}

	void FTabPage::Go(EGloamScreen Next)
	{
		UGloamUi* Screens = Ui();
		if (!Screens || Next == Screen) { return; }
		Cue(EGloamCue::UiMove);
		Screens->OpenScreen(Next);
	}

	void FTabPage::Turn(int32 By)
	{
		for (int32 i = 0; i < TabCount; ++i)
		{
			if (Tab(i) == Screen) { Go(Tab((i + By + TabCount) % TabCount)); return; }
		}
	}

	void FTabPage::Jump(EGloamScreen Next)
	{
		if (Next != Screen) { Go(Next); return; }
		Cue(EGloamCue::UiBack);
		StartKey();
	}

	void FTabPage::DrawFrame(FGloamGui& G, const UGloamHero& Who)
	{
		Dark(G);
		const bool bWizard = Who.HeroClass() == EGloamHeroClass::Wizard;
		const TCHAR* const Names[TabCount] = { TEXT("Satchel"), bWizard ? TEXT("Spells") : TEXT("Skills"), TEXT("Lenses"), TEXT("Attributes"), TEXT("Masteries") };
		const int32 Waiting[TabCount] = { 0, Who.Data().SpellPoints, FillablePlaces(Who), Who.Data().AttributePoints, Who.MasteryPoints() };
		float X = 48.f;
		X += G.Badge(X, 62.f, GloamNav::Label(EGloamKey::Prev, G.bPad)) + 12.f;
		for (int32 i = 0; i < TabCount; ++i)
		{
			const int32 Id = GloamHotId::TabBase + i;
			const FSlateRect R = Box(X, 34.f, 204.f, 56.f);
			const bool bHere = Tab(i) == Screen;
			const bool bOver = G.Hovered == Id && !G.bPad;
			G.Hot(Id, R, 0.f, true);
			G.Plate(R, bHere ? Lit : bOver ? Raised : GloamStyle::Plate, bHere ? Brass : BrassDim, 14.f, CutTL | CutTR);
			if (bHere) { G.Rect(FSlateRect(R.Left + 2.f, R.Bottom - 4.f, R.Right - 2.f, R.Bottom), Amber); }
			const FName Icon = EnumIcon(TEXT("T_Tab_"), Tab(i));
			const bool bIcon = G.HasPicture(Icon);
			if (bIcon) { G.Picture(Icon, FString(), Box(R.Left + 10.f, R.Top + 6.f, 42.f, 42.f), Brass, bHere || bOver ? 1.f : 0.7f); }
			const FString Words = Waiting[i] > 0 ? FString::Printf(TEXT("%s (%d)"), Names[i], Waiting[i]) : FString(Names[i]);
			G.Fit(FSlateRect(R.Left + (bIcon ? 56.f : 9.f), R.Top + 6.f, R.Right - 9.f, R.Bottom - 6.f), Words, 20.f, bHere || Waiting[i] > 0 ? Amber : bOver ? Ink : InkDim,
				bIcon ? EGloamAlign::Left : EGloamAlign::Centre, EGloamFace::Bold);
			X += 212.f;
		}
		G.Badge(X + 4.f, 62.f, GloamNav::Label(EGloamKey::Next, G.bPad));
		const float Right = 1872.f;
		G.ClassPicture(Who.HeroClass(), Box(1560.f, 36.f, 50.f, 50.f));
		GloamBookArt::NameFrameOf(G, FSlateRect(1236.f, 42.f, 1532.f, 82.f), Who);
		G.Fit(FSlateRect(1244.f, 42.f, 1524.f, 82.f), FString::Printf(TEXT("%s, level %d"), *Who.Data().HeroName, Who.Data().Level), 20.f, Ink, EGloamAlign::Right);
		Purse(G, Right, 62.f, Who.Data().Filings);
		G.Rect(FSlateRect(48.f, 90.f, Right, 92.f), BrassDim);
	}
}
