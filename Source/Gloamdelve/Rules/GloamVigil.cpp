#include "Rules/GloamVigil.h"
#include "Rules/GloamReach.h"
#include "Rules/GloamReachGear.h"

namespace GloamVigil
{
	using H = EGloamHeroClass;
	using S = EGloamStat;
	using K = GloamArsenal::EKnack;
	using namespace GloamRulesInner;

	struct FCrew
	{
		H Hero, Model;
		const TCHAR* Family;
		const TCHAR* Mount;
		const TCHAR* Cloth;
		int32 Weight;
		const TCHAR* Gear[10];
		const TCHAR* Set;
		const TCHAR* Title;
		S Element, Trigger;
		const TCHAR* Four;
		float Tempo;
	};

	static const FCrew Crews[] = {
		{H::Tidecaller,H::Wizard,TEXT("Staves"),TEXT("Lampstaff"),TEXT("Oilcloth"),0,
			{TEXT("SaltCrook"),TEXT("BreakwaterRod"),TEXT("UndertideStaff"),TEXT("FoamGlass"),TEXT("MoonShell"),TEXT("ShoalCrown"),TEXT("ShoalMantle"),TEXT("ShoalGrips"),TEXT("ShoalTreads"),TEXT("WhorlSceptre")},
			TEXT("FoamCrest"),TEXT("Crown of the Shoal"),S::BrinePower,S::FullGauge,TEXT("At high gauge, deal 24% more damage."),.39f},
		{H::Ashsmith,H::Bellwarden,TEXT("Mauls"),TEXT("ClapperMaul"),TEXT("Boilerplate"),2,
			{TEXT("AnvilHammer"),TEXT("CinderRam"),TEXT("FurnaceMallet"),TEXT("CoalScuttle"),TEXT("SlagShield"),TEXT("KilnMask"),TEXT("KilnPlate"),TEXT("KilnFists"),TEXT("KilnSabatons"),TEXT("ForgeHeart")},
			TEXT("HearthDebt"),TEXT("Debt of the Kiln"),S::EmberPower,S::VersusClose,TEXT("Deal 24% more damage up close."),.53f},
		{H::Thornkeeper,H::Harrier,TEXT("Bows"),TEXT("ReelBow"),TEXT("Netmail"),1,
			{TEXT("BriarBow"),TEXT("RoseRecurve"),TEXT("YewLongbow"),TEXT("SporePod"),TEXT("ThornSheaf"),TEXT("GroveHood"),TEXT("GroveCoat"),TEXT("GroveWraps"),TEXT("GroveShoes"),TEXT("FoxgloveBow")},
			TEXT("GreenGraft"),TEXT("The Orchard in Exile"),S::ForcePower,S::VersusFar,TEXT("Deal 24% more damage at range."),.35f},
		{H::Stormrunner,H::Wickblade,TEXT("Knives"),TEXT("WickKnives"),TEXT("Gullfeather"),0,
			{TEXT("ArcKnives"),TEXT("SurgeFangs"),TEXT("FlashBlades"),TEXT("CoilGuard"),TEXT("SparkSpool"),TEXT("RelayVisor"),TEXT("RelayVest"),TEXT("RelayCuffs"),TEXT("RelayBoots"),TEXT("SkyShears")},
			TEXT("LiveWire"),TEXT("Run the Relay"),S::VoltPower,S::AfterDodge,TEXT("Deal 24% more damage after a dodge."),.27f},
		{H::Gravebinder,H::Wizard,TEXT("Staves"),TEXT("Lampstaff"),TEXT("Felt"),0,
			{TEXT("MourningStaff"),TEXT("BoneSpire"),TEXT("DirgeCrook"),TEXT("SoulCage"),TEXT("VeilBell"),TEXT("WakeMask"),TEXT("WakeShroud"),TEXT("WakeGauntlets"),TEXT("WakeSoles"),TEXT("NightCrozier")},
			TEXT("SilentWake"),TEXT("An Unfinished Dirge"),S::SpellPower,S::VersusAiling,TEXT("Deal 24% more damage to ailing foes."),.41f}
	};

	static constexpr int32 Hands[] = {0,1,2,9};
	static const EGloamSlot Seats[] = {EGloamSlot::Helmet,EGloamSlot::Chest,EGloamSlot::Gloves,EGloamSlot::Boots};
	static FName Mesh(const TCHAR* Id) { return FName(*(FString(TEXT("SM_Held")) + Id)); }
	static FText Name(const TCHAR* Id) { return FText::FromString(FName::NameToDisplayString(Id, false)); }
	static FGloamAffix Line(S Stat, float Value) { FGloamAffix L; L.Stat = Stat; L.Value = Value; return L; }
	static bool Melee(const FCrew& C) { return C.Hero == H::Ashsmith || C.Hero == H::Stormrunner; }

	void Extend(uint64& Mask)
	{
		for (const FCrew& C : Crews) { if (Mask & ClassBit(C.Model)) { Mask |= ClassBit(C.Hero); } }
		for (const auto& C : GloamReach::Crews()) { if (Mask & ClassBit(GloamReach::Parent(C.Hero))) { Mask |= ClassBit(C.Hero); } }
	}

	FName Fitting(FName Base)
	{
		static const TMap<FName,FName> Fittings = []()
		{
			TMap<FName,FName> Map;
			const FName Fits[] = { TEXT("TideGlobe"), TEXT("BrassBuckler"), TEXT("ReadingHood"), TEXT("OilclothRobe"), TEXT("WaxedGloves"), TEXT("FeltSlippers") };
			const FName Heavy[] = { TEXT("BarnacleHelm"), TEXT("BoilerplateCoat"), TEXT("HaulersGauntlets"), TEXT("LeadSoles") };
			for (const FCrew& C : Crews)
			{
				for (int32 J : Hands) { Map.Add(C.Gear[J],FName(C.Mount)); }
				for (int32 J=3; J<=8; ++J) { Map.Add(C.Gear[J],C.Weight == 2 && J>=5 ? Heavy[J-5] : Fits[J-3]); }
			}
			GloamReachGear::AddFittings(Map);
			return Map;
		}();
		const FName* Fitted = Fittings.Find(Base);
		return Fitted ? *Fitted : Base;
	}

	// Four ways to use the same basic skill. The last one changes the best place to stand.
	void AddWeapons(TArray<GloamArsenal::FWeapon>& Rows)
	{
		for (const FCrew& C : Crews)
		{
			for (int32 J : Hands)
			{
				GloamArsenal::FWeapon& W = Rows.AddDefaulted_GetRef();
				W.Who = C.Hero;
				W.Base = C.Gear[J];
				switch (J)
				{
				case 0: W.Knack = Melee(C) ? K::Drum : K::Stitch; break;
				case 1:
					W.Damage = .77f; W.Every = .82f; W.Reach = .87f; W.Size = .84f;
					W.Knack = C.Hero == H::Thornkeeper || C.Hero == H::Stormrunner ? K::Bleed : K::Opener;
					break;
				case 2:
					W.Damage = 1.26f; W.Every = 1.4f; W.Reach = 1.22f; W.Speed = 1.24f;
					W.Knack = Melee(C) ? K::Shockline : K::Far;
					break;
				default:
					W.Damage = .91f; W.Every = 1.08f; W.Reach = .94f; W.Round = 1.2f; W.Size = 1.22f;
					W.Knack = Melee(C) ? K::Near : K::Ricochet;
				}
			}
		}
	}

	void AddBases(TArray<FGloamItemBase>& Rows)
	{
		for (const FCrew& C : Crews)
		{
			for (int32 J : Hands)
			{
				FGloamItemBase& R = Rows.AddDefaulted_GetRef();
				R.Id = C.Gear[J]; R.Name = Name(C.Gear[J]); R.Slot = EGloamSlot::Weapon;
				R.Stats = { Line(S::WeaponDamage, J == 1 ? 11.5f : 12.f) };
				R.HeldMesh = Mesh(C.Gear[J]); R.ClassMask = ClassBit(C.Hero);
			}
		}
	}

	void AddKinds(TArray<FGloamKindRow>& Rows)
	{
		using M = EGloamMove;
		for (const FCrew& C : Crews)
		{
			for (int32 J : Hands)
			{
				FGloamKindRow& R = Rows.AddDefaulted_GetRef();
				R.Base = C.Gear[J]; R.Name = Name(C.Gear[J]); R.Family = C.Family;
				R.From = 4; // the Arsenal applies these to the hero's own basic attack
				R.Hurt = C.Hero == H::Ashsmith ? EGloamHurt::Weight : Melee(C) ? EGloamHurt::Edge : EGloamHurt::Point;
				R.Length = C.Hero == H::Stormrunner ? 69.f : C.Hero == H::Thornkeeper ? 150.f : 170.f;
				R.Mesh = Mesh(C.Gear[J]);
				const float Time = C.Tempo * (J == 1 ? .82f : J == 2 ? 1.4f : J == 9 ? 1.08f : 1.f);
				const FGloamMove Hit = Melee(C) ? FGloamMove{ M::Cut, 210.f, Time, 125.f } : FGloamMove{ M::Shot, 1400.f, Time };
				R.Row = {Hit,Hit,Hit,Hit};
				R.HeldEnd = {Melee(C) ? FGloamMove{M::Ring,270.f,.4f} : FGloamMove{M::Fan,1000.f,.4f,0.f,5}};
				R.StepBlow = Melee(C) ? FGloamMove{M::Lunge,300.f,.3f} : FGloamMove{M::Shot,1400.f,.3f};
				R.HeldText = FText::FromString(Melee(C) ? TEXT("Sweep the ground around you.") : TEXT("Fire a spread of five shots."));
				R.StepText = FText::FromString(Melee(C) ? TEXT("Lunge forward.") : TEXT("Fire on the move."));
			}
		}
	}

	static FGloamArmWork Bonus(S Stat, float Amount)
	{
		return { TEXT("VigilBonus"), Amount, static_cast<float>(GloamIndex(Stat)) };
	}
	void Apply(FGloamWorks& Out, const FGloamArmWork& Work)
	{
		if (Work.Word == TEXT("VigilBonus"))
		{
			Out.Lines.Add(Line(static_cast<S>(FMath::RoundToInt(Work.B)), Work.A));
		}
	}

	void AddOffhands(TArray<FGloamOffhandRow>& Rows)
	{
		for (const FCrew& C : Crews)
		{
			for (int32 J : {3,4})
			{
				FGloamOffhandRow& R = Rows.AddDefaulted_GetRef();
				R.Name = Name(C.Gear[J]); R.Base = C.Gear[J]; R.Sort = J == 3 ? TEXT("Lights") : TEXT("Shields");
				R.Mesh = Mesh(C.Gear[J]); R.ClassMask = ClassBit(C.Hero);
				R.Stats = { Line(J == 3 ? C.Element : S::Armour, J == 3 ? .06f : 7.f) };
				R.Act = { J == 3 ? Bonus(S::VersusLone,.11f) : Bonus(S::StillGuard,.07f) };
				R.Blurb = FText::FromString(J == 3 ? TEXT("11% more damage against a lone foe.") : TEXT("7% less harm while standing still."));
			}
		}
	}

	void AddClothes(TArray<FGloamClothRow>& Rows)
	{
		for (const FCrew& C : Crews)
		{
			for (int32 J = 0; J < 4; ++J)
			{
				FGloamClothRow& R = Rows.AddDefaulted_GetRef();
				R.Base = C.Gear[5+J]; R.Family = C.Cloth; R.Slot = Seats[J]; R.Weight = C.Weight; R.Name = Name(C.Gear[5+J]);
				const float Armour = J == 1 ? 5.f + 2.f * C.Weight : 1.f + C.Weight;
				R.Stats = { Line(S::Armour,Armour), Line(J % 2 ? C.Trigger : C.Element, J == 1 ? .065f : .036f),
					Line(J == 0 ? S::Luck : J == 1 ? S::DodgeRecharge : J == 2 ? S::CastSpeed : S::MoveSpeed, .018f) };
			}
		}
	}

	void AddSets(TArray<FGloamSetRow>& Rows)
	{
		for (const FCrew& C : Crews)
		{
			FGloamSetRow& R = Rows.AddDefaulted_GetRef();
			R.Id = C.Set; R.Name = FText::FromString(C.Title); R.ClassMask = ClassBit(C.Hero);
			for (int32 J : {0,3,5,6,7,8})
			{
				R.Pieces.Add(C.Gear[J]);
				R.PieceNames.Add(FText::FromString(TEXT("Vowed ") + Name(C.Gear[J]).ToString()));
			}
			R.Two = {Line(C.Element,.09f)};
			R.Four = {Bonus(C.Trigger,.24f)}; R.FourText = FText::FromString(C.Four);
			R.Six = {Bonus(S::SpellRanks,2.f),Bonus(S::DodgeRecharge,.14f)};
			R.SixText = FText::FromString(TEXT("Two ranks in every learned skill and 14% faster dodge recovery."));
		}
	}

	void AddNames(TArray<FGloamNamedRow>& Rows)
	{
		using B = EGloamBiome;
		using F = EGloamFoeKind;
		struct FTreasure { const TCHAR* Id; int32 Crew, Piece; B Coast; F Boss; S Stat; const TCHAR* Benefit; };
		static const FTreasure Treasures[] = {
			{TEXT("CoalsOfOffice"),1,7,B::AshQuay,F::KilnCaptain,S::LowHealth,TEXT("at low health")},
			{TEXT("WidowsPromise"),2,6,B::BlackOrchard,F::OrchardWidow,S::VersusAiling,TEXT("per chill, scorch or jolt")},
			{TEXT("TheFareUnpaid"),0,8,B::WhiteFerry,F::FerrymanOfRime,S::AfterDodge,TEXT("after a dodge")},
			{TEXT("BidOfMidnight"),3,5,B::MoonMarket,F::MoonBroker,S::VersusOpen,TEXT("against rooted or exposed foes")},
			{TEXT("ReliquaryOfSalt"),4,3,B::CoralGrave,F::OssuarySaint,S::FullGauge,TEXT("at high gauge")},
			{TEXT("BrightFilament"),3,1,B::StormLoom,F::WireMother,S::VersusClose,TEXT("up close")},
			{TEXT("FinalFootnote"),4,5,B::PaleLibrary,F::PageTurner,S::VersusLone,TEXT("against lone foes")},
			{TEXT("AmberThrone"),2,2,B::Hive,F::CombRegent,S::VersusFar,TEXT("at range")},
			{TEXT("CaptiveSun"),1,4,B::StarPrison,F::ChainStar,S::LowGauge,TEXT("at low gauge")},
			{TEXT("LostSignal"),0,2,B::LanternFen,F::MireBeacon,S::VersusAiling,TEXT("per chill, scorch or jolt")},
			{TEXT("RibOfTheFirst"),4,1,B::BoneFlats,F::RibKing,S::VersusFar,TEXT("at range")},
			{TEXT("ChorusUnderfoot"),2,8,B::EchoWells,F::WellSinger,S::AfterDodge,TEXT("after a dodge")},
			{TEXT("GlassPlumage"),0,5,B::NeedleSea,F::ShardHeron,S::FullGauge,TEXT("at high gauge")},
			{TEXT("FlagOfPitch"),1,6,B::TarWharf,F::TarAdmiral,S::VersusClose,TEXT("up close")},
			{TEXT("TwoMinutesLeft"),3,7,B::TideClock,F::EclipseTwin,S::LowGauge,TEXT("at low gauge")},
			{TEXT("AfterTheDawn"),4,6,B::LastLight,F::LastAurora,S::LowHealth,TEXT("at low health")}
		};
		for (const FTreasure& T : Treasures)
		{
			Rows.Add({T.Id, Crews[T.Crew].Gear[T.Piece], EGloamRarity::Storied, T.Coast,T.Boss,
				{Bonus(T.Stat,.18f)},Name(T.Id),FText::FromString(FString::Printf(TEXT("Deal 18%% more damage %s."),T.Benefit))});
		}
	}
}
