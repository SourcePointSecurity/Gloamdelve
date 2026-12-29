// Each local smith supplies nine hand weapons, four offhands, three four-part suits and five jewels.
// Do not consult the item, family or set registries during their own construction.
#include "Rules/GloamReachGear.h"
#include "Rules/GloamReach.h"

namespace GloamReachGear
{
	using namespace GloamReach;
	using GloamRulesInner::ClassBit;
	using S = EGloamStat;
	using L = EGloamSlot;
	using K = GloamArsenal::EKnack;
	using M = EGloamMove;
	using W = GloamArsenal::FWeapon;
	constexpr L Parts[] = {L::Helmet, L::Chest, L::Gloves, L::Boots};
	constexpr S Traits[] = {S::Might,S::Spirit,S::Fortitude,S::Fortune,S::Cunning,S::Discipline,S::Agility,S::Bond};
	static const TCHAR* const Grips[] = {TEXT("Lampstaff"),TEXT("ClapperMaul"),TEXT("ReelBow"),TEXT("WickKnives"),TEXT("WindingKey")};
	static const TCHAR* const Families[] = {TEXT("Staves"),TEXT("Mauls"),TEXT("Bows"),TEXT("Knives"),TEXT("Tools")};

	static int32 FamilyOf(const FCrew& C) { return Index(C.Hero)%5; }
	static int32 StartCloth(int32 Weight) { return 13 + 4 * Weight; }
	static FName ClothId(const FCrew& C, int32 Weight) { return FName(*(FString(C.Name) + C.Motifs[Weight+1] + TEXT("Suit"))); }
	static FName Held(const TCHAR* Id) { return FName(*(FString(TEXT("SM_Held")) + Id)); }
	static FText Name(const TCHAR* Id) { return FText::FromString(FName::NameToDisplayString(Id, false)); }
	static FGloamAffix Line(S Stat, float Value) { FGloamAffix A; A.Stat=Stat; A.Value=Value; return A; }
	static FGloamArmWork Bonus(S Stat, float Value) { return {TEXT("VigilBonus"),Value,static_cast<float>(GloamIndex(Stat))}; }

	void AddFittings(TMap<FName,FName>& Fittings)
	{
		// Each voyager's instrument has its own mesh, together with a legacy
		// mount for cooks that do not yet contain that mesh.
		for (const TCHAR* NameOf : {TEXT("FogChime"), TEXT("BeaconVane"), TEXT("EmberCage"), TEXT("ReefHarp"), TEXT("Hailglass")})
		{
			Fittings.Add(NameOf, FName(TEXT("TideGlobe")));
		}
		Fittings.Add(TEXT("MoonTarge"), FName(TEXT("BrassBuckler")));
		static const FName Light[] = {TEXT("ReadingHood"), TEXT("OilclothRobe"), TEXT("WaxedGloves"), TEXT("FeltSlippers")};
		static const FName Heavy[] = {TEXT("BarnacleHelm"), TEXT("BoilerplateCoat"), TEXT("HaulersGauntlets"), TEXT("LeadSoles")};
		for (const auto& C : Crews())
		{
			for (int32 J=0; J<9; ++J) { Fittings.Add(C.Gear[J], FName(Grips[FamilyOf(C)])); }
			for (int32 J=9; J<13; ++J) { Fittings.Add(C.Gear[J], FName((J&1) ? TEXT("TideGlobe") : TEXT("BrassBuckler"))); }
			for (int32 J=13; J<25; ++J) { Fittings.Add(C.Gear[J], (J<21 ? Light : Heavy)[(J-13)%4]); }
			for (int32 J=25; J<30; ++J) { Fittings.Add(C.Gear[J],FName(J<28? TEXT("CogRing") : TEXT("PlumbPendant"))); }
		}
	}

	static W Strike(const FCrew& C, int32 J)
	{
		W R;
		R.Who=C.Hero;
		R.Base=C.Gear[J];
		const bool Close=FamilyOf(C)==1 || FamilyOf(C)==3;
		const bool Beam = Techniques()[Index(C.Hero)*Width].Form == EForm::Ray;
		// Spend attack speed on reach and impact or favour frequent elemental reactions.
		switch (J)
		{
		case 0: R.Knack=Close ? K::Drum : K::Stitch; break;
		case 1: R.Damage=.78f; R.Every=.78f; R.Reach=.87f; R.Knack=K::Bleed; break;
		case 2: R.Damage=1.16f; R.Every=1.23f; R.Reach=1.25f; R.Arc=1.22f; R.Knack=Close?K::Tip:K::Far; break;
		case 3: R.Damage=Close?.94f:1.02f; R.Every=1.08f; R.Reach=.95f; R.Round=1.3f; R.Size=1.3f; R.Knack=Close?K::Shockline:K::Ricochet; break;
		case 4: R.Damage=1.42f; R.Every=1.48f; R.Push=1.85f; R.Speed=1.45f; R.Knack=K::Opener; break;
		case 5: R.Damage=.87f; R.Every=.93f; R.Reach=.86f; R.Push=-1.2f; R.Knack=K::Near; break;
		case 6:
			R.Damage=.97f; R.Every=1.08f; R.Reach=1.13f; R.Arc=1.28f; R.Knack=K::Swell;
			if (!Close && !Beam) { R.Pierce=2; R.Size=1.22f; }
			break;
		case 7:
			R.Damage=.79f; R.Every=1.12f; R.Knack=Close ? K::Drum : K::Far;
			if (Close || Beam) { R.Damage=1.12f; R.Reach=1.13f; R.Arc=.85f; }
			else { R.Shots=1; R.Spread=12.f; }
			break;
		default:
			R.Damage=1.23f; R.Every=1.34f; R.Reach=1.17f; R.Speed=1.38f; R.Knack=Close?K::Shockline:K::Salvo;
			if (!Close && !Beam) { R.bReturns=true; R.Damage=.78f; }
			break;
		}
		return R;
	}

	void AddWeapons(TArray<W>& Rows)
	{
		for (const auto& C : Crews())
		{
			for (int32 J=0; J<9; ++J) { Rows.Add(Strike(C,J)); }
		}
	}

	void AddBases(TArray<FGloamItemBase>& Rows)
	{
		for (const auto& C : Crews())
		{
			for (int32 J=0; J<9; ++J)
			{
				auto& B=Rows.AddDefaulted_GetRef();
				B.Id=C.Gear[J]; B.Name=Name(C.Gear[J]); B.Slot=L::Weapon; B.ClassMask=ClassBit(C.Hero);
				B.HeldMesh=Held(C.Gear[J]);
				B.Stats={Line(S::WeaponDamage,J==1 ? 11.5f : 12.f)};
			}
		}
	}

	void AddKinds(TArray<FGloamKindRow>& Rows)
	{
		for (const auto& C : Crews())
		{
			const int32 Family=FamilyOf(C);
			const bool Close=Family==1 || Family==3;
			const auto& Basic=Techniques()[Width*Index(C.Hero)].Base;
			for (int32 J=0; J<9; ++J)
			{
				auto& R=Rows.AddDefaulted_GetRef();
				const W Attack=Strike(C,J);
				R.Base=C.Gear[J]; R.Family=Families[Family]; R.Name=Name(C.Gear[J]); R.From=4;
				R.Hurt=Family==1 ? EGloamHurt::Weight : Family==3 ? EGloamHurt::Edge : EGloamHurt::Point;
				R.Length=Family==3 ? 69.f : Family==4 ? 105.f : Family==2 ? 150.f : 168.f;
				R.Mesh=Held(C.Gear[J]);
				const float Time=Basic.Cooldown*Attack.Every;
				const float Span=Basic.Range*Attack.Reach;
				const FGloamMove Hit=Close ? FGloamMove{M::Cut,Span,Time,125.f*Attack.Arc} : FGloamMove{M::Shot,Span,Time};
				R.Row={Hit,Hit,Hit,Hit};
				R.HeldEnd={Close ? FGloamMove{M::Ring,270.f*Attack.Round,.4f} : FGloamMove{M::Fan,Span,.45f,0.f,5}};
				R.StepBlow=Close ? FGloamMove{M::Lunge,300.f,.3f} : FGloamMove{M::Shot,Span,.29f};
				R.HeldText=FText::FromString(Close ? TEXT("Sweep the ground around you.") : TEXT("Send a fan of five shots."));
				R.StepText=FText::FromString(Close ? TEXT("Lunge out of a dodge.") : TEXT("Fire as you land."));
			}
		}
	}

	void AddOffhands(TArray<FGloamOffhandRow>& Rows)
	{
		for (const auto& C : Crews())
		{
			for (int32 J=0; J<4; ++J)
			{
				auto& R=Rows.AddDefaulted_GetRef();
				const TCHAR* Id=C.Gear[J+9];
				R.Name=Name(Id); R.Base=Id; R.Sort=(J&1)?TEXT("Shields"):TEXT("Lights");
				R.Mesh=Held(Id); R.ClassMask=ClassBit(C.Hero);
				switch (J)
				{
				case 0: R.Stats={Line(C.Power,.062f)}; R.Act={Bonus(S::FullGauge,.16f)}; R.Blurb=FText::FromString(TEXT("16% more damage at high gauge.")); break;
				case 1: R.Stats={Line(S::Armour,8.f)}; R.Act={Bonus(S::StillGuard,.08f)}; R.Blurb=FText::FromString(TEXT("Take 8% less damage while standing still.")); break;
				case 2: R.Stats={Line(C.Other,.069f)}; R.Act={Bonus(S::AfterDodge,.19f)}; R.Blurb=FText::FromString(TEXT("19% more damage after dodging.")); break;
				default: R.Stats={Line(S::Bond,4.f)}; R.Act={Bonus(S::VersusLone,.14f)}; R.Blurb=FText::FromString(TEXT("14% more damage against a lone enemy.")); break;
				}
			}
		}
		// Two more choices for each class. All sixty can find a Fog Chime.
		// Each of the other instruments is shared across a combat style, so
		// the later classes can find the same off-hand as the original heroes.
		uint64 Eligible[5]{}, Everyone = 0;
		for (int32 I = 0; I < GloamCount<EGloamHeroClass>(); ++I)
		{
			const auto Hero = static_cast<EGloamHeroClass>(I);
			Eligible[GloamIndex(Parent(Hero)) % 5] |= ClassBit(Hero);
			Everyone |= ClassBit(Hero);
		}
		auto Instrument = [&](const TCHAR* Id, const TCHAR* Sort, uint64 Mask, FGloamAffix Base,
			FGloamArmWork Trigger, FGloamArmWork Rider, const TCHAR* Text)
		{
			FGloamOffhandRow& Row = Rows.AddDefaulted_GetRef();
			Row.Base = Id;
			Row.Name = Name(Id);
			Row.Mesh = Held(Id);
			Row.Sort = Sort;
			Row.ClassMask = Mask;
			Row.Stats = {Base};
			Row.Act = {Trigger, Rider};
			Row.Blurb = FText::FromString(Text);
		};
		Instrument(TEXT("FogChime"), TEXT("Voices"), Everyone, Line(S::Bond, 3.f),
			Bonus(S::VersusOpen, .09f), Bonus(S::VersusLone, .07f),
			TEXT("Deal 9% more damage to rooted or exposed foes and 7% more to isolated foes."));
		Instrument(TEXT("EmberCage"), TEXT("Lights"), Eligible[0], Line(S::EmberPower, .056f),
			Bonus(S::LowGauge, .11f), Bonus(S::VersusAiling, .04f),
			TEXT("+11% damage below one third gauge. Add 4% for each chill, scorch and jolt on the foe."));
		Instrument(TEXT("MoonTarge"), TEXT("Shields"), Eligible[1], Line(S::Armour, 7.f),
			Bonus(S::StillGuard, .055f), Bonus(S::PerFoeNear, .024f),
			TEXT("Take 5.5% less damage while still. Deal 2.4% more per nearby foe, up to 12%."));
		Instrument(TEXT("BeaconVane"), TEXT("Glasses"), Eligible[2], Line(S::MoveSpeed, .034f),
			Bonus(S::VersusFar, .10f), Bonus(S::AfterDodge, .082f),
			TEXT("+10% damage past 7 metres and +8.2% for two seconds after dodging."));
		Instrument(TEXT("Hailglass"), TEXT("Glasses"), Eligible[3], Line(S::FrostPower, .06f),
			Bonus(S::VersusClose, .072f), Bonus(S::AfterDodge, .116f),
			TEXT("+7.2% damage within 2.5 metres and +11.6% for two seconds after dodging."));
		Instrument(TEXT("ReefHarp"), TEXT("Voices"), Eligible[4], Line(S::CooldownCut, .024f),
			Bonus(S::FullGauge, .075f), Bonus(S::Weave, .16f),
			TEXT("+7.5% damage above two thirds gauge. After three basic hits, skills deal 16% more for 1.5 seconds."));
	}

	void AddClothFamilies(TArray<FGloamClothFamily>& Rows)
	{
		for (const auto& C : Crews())
		{
			for (int32 Weight=0; Weight<3; ++Weight)
			{
				auto& R=Rows.AddDefaulted_GetRef();
				R.Id=ClothId(C,Weight);
				R.Name=FText::FromString(FString(C.Motifs[Weight+1])+(Weight==0 ? TEXT(" Silk") : Weight==1 ? TEXT(" Hide") : TEXT(" Mail")));
				R.Heft=static_cast<EGloamHeft>(Weight);
				const S Stat=Weight==0?C.Other:Weight==1?C.Power:S::StillGuard;
				R.One={Bonus(Stat,Weight==2?.018f:.028f)};
				// Do not look up affixes here. Gear is also consulted while item tables are being built.
				R.OneText=FText::FromString(Weight==2?FString(TEXT("Each piece cuts damage by 1.8% when still.")):
					FString::Printf(TEXT("Each piece adds 2.8%% %s damage."),*StaticEnum<EGloamElement>()->GetNameStringByValue(static_cast<int64>(Weight==0?C.Secondary:C.Primary))));
				if (Weight==0) { R.Four={Bonus(S::CastSpeed,.11f),Bonus(S::DodgeRecharge,.12f)}; R.FourText=FText::FromString(TEXT("11% faster casting and 12% quicker dodge recovery.")); }
				if (Weight==1) { R.Four={Bonus(S::AfterDodge,.22f),Bonus(S::CritChance,.04f)}; R.FourText=FText::FromString(TEXT("22% more damage after dodging and 4% critical chance.")); }
				if (Weight==2) { R.Four={Bonus(S::VersusClose,.2f),Bonus(S::HealthOnKill,3.f)}; R.FourText=FText::FromString(TEXT("20% more damage up close and 3 health per kill.")); }
			}
		}
	}

	void AddClothes(TArray<FGloamClothRow>& Rows)
	{
		constexpr S PerSlot[]={S::Luck,S::DodgeRecharge,S::CastSpeed,S::MoveSpeed};
		for (const auto& C : Crews())
		{
			for (int32 Weight=0; Weight<3; ++Weight)
			for (int32 J=0; J<4; ++J)
			{
				const TCHAR* Id=C.Gear[StartCloth(Weight)+J];
				auto& R=Rows.AddDefaulted_GetRef();
				R.Base=Id; R.Name=Name(Id); R.Slot=Parts[J]; R.Weight=Weight; R.Family=ClothId(C,Weight);
				const int32 Local=Index(C.Hero);
				const int32 Lead=(Local+J+2*Weight)%8;
				const int32 Follow=(Lead+1+Local/8)%8;
				const float Protection=J==1?6.f+2.f*Weight:1.5f+Weight;
				R.Stats={Line(S::Armour,Protection),Line(Traits[Lead],J==1?4.f:2.f),
					Line(Traits[Follow],1.f),Line(PerSlot[J],.024f-.005f*Weight)};
			}
		}
	}

	void AddJewels(TArray<FGloamJewelRow>& Rows)
	{
		for (const auto& C : Crews())
		{
			for (int32 J=0; J<5; ++J)
			{
				const TCHAR* Id=C.Gear[25+J];
				auto& R=Rows.AddDefaulted_GetRef();
				R.Base=Id; R.Name=Name(Id); R.Icon=J<3?TEXT("HawserRing"):TEXT("PlumbPendant");
				R.Slot=J<3?L::RingLeft:L::Amulet;
				const int32 Local=Index(C.Hero);
				const S Lead=Traits[Local%8];
				const S Follow=Traits[(Local%8+1+Local/8)%8];
				switch (J)
				{
				case 0: R.Stats={Line(C.Power,.067f),Line(Lead,2.f),Line(Follow,1.f),Line(S::FullGauge,.02f)}; break;
				case 1: R.Stats={Line(C.Other,.067f),Line(Lead,2.f),Line(Follow,1.f),Line(S::AfterDodge,.02f)}; break;
				case 2: R.Stats={Line(Lead,3.f),Line(Follow,1.f),Line(S::Luck,.045f)}; break;
				case 3: R.Stats={Line(Lead,5.f),Line(Follow,3.f),Line(S::StillGuard,.014f)}; break;
				default: R.Stats={Line(C.Power,.052f),Line(C.Other,.052f),Line(Lead,2.f),Line(Follow,1.f)}; break;
				}
			}
		}
	}

	// Every crew has a light, mixed, heavy and travelling set. Even the travelling
	// set uses six distinct sockets, so it can be completed without a second weapon.
	void AddSets(TArray<FGloamSetRow>& Rows)
	{
		struct FSet
		{
			int32 Pieces[6];
			const TCHAR* Title;
			S Trigger;
			const TCHAR* Four;
			S Finish;
			const TCHAR* Six;
		};
		static const FSet Looks[] = {
			{{1,9,13,14,15,16},TEXT(" Court"),S::AfterDodge,TEXT("After dodging deal 24% more damage."),S::DodgeRecharge,TEXT("Gain two skill ranks and 14% faster dodge recovery.")},
			{{3,10,17,18,19,20},TEXT(" Hunt"),S::VersusOpen,TEXT("Deal 24% more damage to rooted or exposed foes."),S::CastSpeed,TEXT("Gain two skill ranks and 14% faster casting.")},
			{{5,11,21,22,23,24},TEXT(" Bulwark"),S::VersusClose,TEXT("Deal 24% more damage at close range."),S::ManaRegen,TEXT("Gain two skill ranks and 14% more gauge regeneration.")},
			{{7,12,17,14,27,29},TEXT(" Caravan"),S::VersusLone,TEXT("Deal 24% more damage to lone foes."),S::Luck,TEXT("Gain two skill ranks and 14% more luck.")}
		};
		for (const auto& C : Crews())
		for (int32 J=0; J<4; ++J)
		{
			const FSet& Look=Looks[J];
			auto& R=Rows.AddDefaulted_GetRef();
			R.Id=FName(*(FString(TEXT("Constellation")) + C.Name + C.Motifs[J]));
			R.Name=FText::FromString(FString(C.Motifs[J]) + Look.Title);
			R.ClassMask=ClassBit(C.Hero);
			for (const int32 Id : Look.Pieces)
			{
				R.Pieces.Add(C.Gear[Id]);
				R.PieceNames.Add(FText::FromString(FString(C.Branches[J%3]) + TEXT(" ") + Name(C.Gear[Id]).ToString()));
			}
			R.Two={Line(J%2 ? C.Power : C.Other,.10f)};
			R.Four={Bonus(Look.Trigger,.24f)};
			R.FourText=FText::FromString(Look.Four);
			R.Six={Bonus(S::SpellRanks,2.f),Bonus(Look.Finish,.14f)};
			R.SixText=FText::FromString(Look.Six);
		}
	}

	static FName TreasureId(const FCrew& C, int32 Slot)
	{
		return FName(*FString::Printf(TEXT("Keepsake%s%d"), C.Name, Slot));
	}

	void AddNames(TArray<FGloamNamedRow>& Rows)
	{
		using Q=EGloamRarity;
		struct FHeirloom
		{
			const TCHAR* Title;
			int32 Piece;
			Q Rarity;
			S Stat;
			float Amount;
			const TCHAR* Text;
		};
		static const FHeirloom Heirlooms[] = {
			{TEXT("First Light of the %s"),2,Q::Moonlit,S::FullGauge,.16f,TEXT("Deal 16% more damage at high gauge.")},
			{TEXT("The %s's Debt"),4,Q::Storied,S::LowGauge,.23f,TEXT("Deal 23% more damage at low gauge.")},
			{TEXT("Last Word of the %s"),6,Q::Abyssal,S::CritDamage,.38f,TEXT("Critical hits deal 38% extra damage.")},
			{TEXT("The %s's Defiance"),8,Q::Storied,S::VersusLone,.21f,TEXT("Deal 21% more damage to lone targets.")},
			{TEXT("The %s's Lantern"),9,Q::Moonlit,S::VersusFar,.14f,TEXT("Deal 14% more damage at range.")},
			{TEXT("Wall of the %s"),10,Q::Storied,S::StillGuard,.1f,TEXT("Take 10% less damage when standing still.")},
			{TEXT("Mask of the %s"),13,Q::Moonlit,S::Fortune,8.f,TEXT("Gain 8 Fortune.")},
			{TEXT("The %s's Bargain"),18,Q::Abyssal,S::LowHealth,.32f,TEXT("Deal 32% more damage at low health.")},
			{TEXT("The %s's Touch"),23,Q::Storied,S::VersusClose,.23f,TEXT("Deal 23% more damage in close combat.")},
			{TEXT("Tracks of the %s"),16,Q::Moonlit,S::AfterDodge,.17f,TEXT("Deal 17% more damage after dodging.")},
			{TEXT("The %s's Legacy"),25,Q::Storied,S::VersusOpen,.24f,TEXT("Deal 24% more to rooted or exposed foes.")},
			{TEXT("The %s's Lament"),26,Q::Abyssal,S::VersusAiling,.13f,TEXT("Deal 13% more damage per active ailment.")},
			{TEXT("The %s's Promise"),28,Q::Moonlit,S::Bond,9.f,TEXT("Gain 9 Bond.")},
			{TEXT("Remember the %s"),29,Q::Abyssal,S::SpellRanks,2.f,TEXT("Gain two ranks in every learned skill.")}
		};
		TArray<EGloamFoeKind> Guardians;
		for (int32 I=0; I<GloamCount<EGloamFoeKind>(); ++I)
		{
			const auto Enemy=static_cast<EGloamFoeKind>(I);
			if (GloamRules::Foe(Enemy).bBoss) { Guardians.Add(Enemy); }
		}
		check(!Guardians.IsEmpty());
		for (const auto& C : Crews())
		for (int32 J=0; J<UE_ARRAY_COUNT(Heirlooms); ++J)
		{
			const auto& H=Heirlooms[J];
			const int32 IndexInBook=Index(C.Hero)*14 + J;
			const auto Coast=static_cast<EGloamBiome>((IndexInBook*7+1)%GloamCount<EGloamBiome>());
			const auto Boss=Guardians[(IndexInBook*11+3)%Guardians.Num()];
			const FString Display=FString(H.Title).Replace(TEXT("%s"),C.Name);
			Rows.Add({TreasureId(C,J),C.Gear[H.Piece],H.Rarity,Coast,Boss,{Bonus(H.Stat,H.Amount)},
				FText::FromString(Display),FText::FromString(H.Text)});
		}
	}

	void AddPairs(TArray<FGloamPairRow>& Rows)
	{
		for (const auto& C : Crews())
		{
			Rows.Add({FName(*(FString(C.Name)+TEXT("Dawn"))),TreasureId(C,0),TreasureId(C,4),
				{Bonus(C.Power,.24f),Bonus(S::ManaRegen,.18f)},FText::FromString(TEXT("First Light and Lantern grant 24% primary element damage and 18% gauge regeneration."))});
			Rows.Add({FName(*(FString(C.Name)+TEXT("Truce"))),TreasureId(C,10),TreasureId(C,12),
				{Bonus(C.Other,.24f),Bonus(S::Bond,10.f)},FText::FromString(TEXT("Legacy and Promise grant 24% secondary element damage and 10 Bond."))});
			Rows.Add({FName(*(FString(C.Name)+TEXT("Dusk"))),TreasureId(C,2),TreasureId(C,11),
				{Bonus(S::CritChance,.07f),Bonus(S::VersusLone,.19f)},FText::FromString(TEXT("Last Word and Lament grant 7% critical chance and 19% more damage to lone foes."))});
		}
	}
}
