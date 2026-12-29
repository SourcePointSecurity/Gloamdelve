// The playable tables, exported from the same build used for the controller tests.
// Gloam.Catalogue writes TSV files into the isolated profile's Saved/Catalogue folder.
#include "GloamRules.h"
#include "Rules/GloamWeaponMatch.h"
#include "Rules/GloamCalling.h"
#include "Hero/GloamVisibleGear.h"
#include "Rules/GloamHdProps.h"

#if !UE_BUILD_SHIPPING
#include "Gloamdelve.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamCrossroads.h"
#include "Rules/GloamElements.h"
#include "Rules/GloamSkillHits.h"
#include "Rules/GloamPaths.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

namespace GloamCatalogue
{
	template<class T> static FString Key(T Value)
	{
		return StaticEnum<T>()->GetNameStringByValue(static_cast<int64>(Value));
	}

	struct FTable
	{
		FString Rows;
		explicit FTable(const TCHAR* Fields) : Rows(FString(Fields)+TEXT("\n")) {}
		void Add(std::initializer_list<FString> Fields)
		{
			bool bFirst=true;
			for (const FString& Field:Fields)
			{
				if (!bFirst) { Rows+=TEXT("\t"); }
				bFirst=false;
				Rows+=Field.Replace(TEXT("\r"),TEXT(" ")).Replace(TEXT("\n"),TEXT(" ")).Replace(TEXT("\t"),TEXT(" ")).TrimStartAndEnd();
			}
			Rows+=TEXT("\n");
		}
		bool Write(const TCHAR* Filename) const
		{
			return FFileHelper::SaveStringToFile(Rows,*(FPaths::ProjectSavedDir()/TEXT("Catalogue")/Filename),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		}
	};

	void Run()
	{
		IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Catalogue")),true);
		FTable Heroes(TEXT("id\tname\trole\tgauge\tweapon\tbody\tbranch1\tbranch2\tbranch3"));
		FTable Skills(TEXT("hero\tid\tname\telement\tbutton\tlevel\teffect\trank5\trank10\tpath1\teffect1\tpath2\teffect2\ticon1\ticon2\tdamage\tcost\tcooldown\treach\tradius\ttime\tcount\thits\topening"));
		FTable Gear(TEXT("id\tname\tslot\tmesh\twearers\tstats\ttrait\tability\tset\tattack\tmatch"));
		FTable Foes(TEXT("id\tname\tboss\tfirstFloor\thealth\tdamage\tspeed\thide"));
		FTable Regions(TEXT("id\tname"));
		FTable Nodes(TEXT("hero\tid\tname\teffect\tbranch\ttier\tlimit\tkeystone\tstat"));
		FTable Mixes(TEXT("first\tsecond\tname\thint\teffect\tduration"));
		FTable Pairs(TEXT("first\tsecond\ttitle\tknot\ticon\tspend\thit\tgain"));
		FTable Cross(TEXT("hero\tid\tname\teffect\twaits"));
		const TCHAR* Keys[]={TEXT("RT"),TEXT("X"),TEXT("Y"),TEXT("RB"),TEXT("LB"),TEXT("LT"),TEXT("Reserve 1"),TEXT("Reserve 2")};
		static_assert(UE_ARRAY_COUNT(Keys)==GloamConst::ClassSpellCount);
		for (int32 I=0;I<GloamCount<EGloamHeroClass>();++I)
		{
			const auto H=static_cast<EGloamHeroClass>(I);
			const FGloamClassInfo& Row=GloamRules::Class(H);
			Heroes.Add({Key(H),Row.Name.ToString(),Row.Blurb.ToString(),Row.GaugeName.ToString(),Row.StartWeapon.ToString(),
				Row.BodyMesh.ToString(),GloamRules::BranchName(H,0).ToString(),GloamRules::BranchName(H,1).ToString(),GloamRules::BranchName(H,2).ToString()});
			for (int32 J=0;J<GloamConst::ClassSpellCount;++J)
			{
				const auto Spell=Row.Spells[J];
				const auto& S=GloamRules::Spell(Spell);
				const auto& A=GloamPaths::Row(Spell,1);
				const auto& B=GloamPaths::Row(Spell,2);
				const auto Numbers=GloamRules::SpellNumbers(Spell,1);
				Skills.Add({Key(H),Key(Spell),S.Name.ToString(),Key(S.Element),Keys[J],FString::FromInt(S.UnlockLevel),
					S.Blurb.ToString(),S.RankFive.ToString(),S.RankTen.ToString(),A.Name.ToString(),A.Blurb.ToString(),
					B.Name.ToString(),B.Blurb.ToString(),A.Id.ToString(),B.Id.ToString(),FString::SanitizeFloat(Numbers.Damage),
					FString::SanitizeFloat(Numbers.Mana),FString::SanitizeFloat(Numbers.Cooldown),FString::SanitizeFloat(Numbers.Range),
					FString::SanitizeFloat(Numbers.Radius),FString::SanitizeFloat(Numbers.Seconds),FString::FromInt(Numbers.Count),GloamRules::DealsHarm(Spell) ? TEXT("1") : TEXT("0"),
					Key(GloamRules::HitElement(Spell,1,EGloamElement::Count))});
			}
			for (const auto& N:GloamRules::Masteries(H))
			{
				Nodes.Add({Key(H),N.Id.ToString(),N.Name.ToString(),N.Blurb.ToString(),FString::FromInt(N.Branch),
					FString::FromInt(N.Tier),FString::FromInt(N.MaxRank),Key(N.Keystone),N.Keystone==EGloamKeystone::None?GloamRules::StatLineFor(N.PerRank,H).ToString():FString()});
			}
			for (int32 J=0;J<GloamCrossroads::PerClass;++J)
			{
				if (const auto* N=GloamCrossroads::Row(H,J))
				{
					Cross.Add({Key(H),N->Id.ToString(),N->Name.ToString(),N->Text.ToString(),N->Waits.ToString()});
				}
			}
		}
		for (const auto& B:GloamRules::ItemBases())
		{
			TArray<FString> Fits;
			for (int32 I=0;I<GloamCount<EGloamHeroClass>();++I)
			{
				const auto H=static_cast<EGloamHeroClass>(I);
				if (B.ForClass(H)) { Fits.Add(Key(H)); }
			}
			// Select the primary variant. Random item GUIDs deliberately vary the
			// silhouette in combat but made repeated catalogue exports disagree.
			FGloamItem Primary;
			Primary.Base=B.Id;
			Primary.ItemLevel=1;
			Primary.Rarity=EGloamRarity::Plain;
			Primary.Id = FGuid();
			FName Mesh = B.HeldMesh;
			if (B.Slot == EGloamSlot::Weapon || B.Slot == EGloamSlot::Offhand) { Mesh = GloamHdProps::Held(B, Primary); }
			else
			{
				TArray<FName> Parts;
				UGloamVisibleGear::PiecesOf(Primary, B.Slot, false, Parts);
				for (FName Part : Parts)
				{
					if (Part.ToString().Contains(TEXT("Crest_"))) { Mesh = Part; break; }
				}
			}
			TArray<FString> Stats;
			for (const FGloamAffix& Line : B.Stats) { Stats.Add(GloamRules::StatLine(Line).ToString()); }
			FString Trait, Ability, SetName, Attack, Match;
			if (const auto* W = GloamArmoury::Kind(B.Id))
			{
				Trait = W->HabitText.ToString();
				Ability = W->HeldText.ToString();
				Attack = GloamWeaponMatch::Name(W->Hurt);
				Match = GloamWeaponMatch::Guide(W->Hurt);
			}
			else if (const auto* Side = GloamArmoury::Offhand(B.Id)) { Trait = Side->Blurb.ToString(); }
			else if (const auto* Cloth = GloamArmoury::Cloth(B.Id))
			{
				if (const auto* Family = GloamArmoury::ClothFamily(Cloth->Family))
				{
					SetName = Family->Name.ToString();
					Trait = Family->OneText.ToString();
					Ability = Family->FourText.ToString();
				}
			}
			Gear.Add({B.Id.ToString(), B.Name.ToString(), Key(B.Slot), Mesh.ToString(), FString::Join(Fits,TEXT("|")),
				FString::Join(Stats, TEXT("  /  ")), Trait, Ability, SetName, Attack, Match});
		}
		for (int32 I=0;I<GloamCount<EGloamFoeKind>();++I)
		{
			const auto F=static_cast<EGloamFoeKind>(I);
			const auto& Enemy=GloamRules::Foe(F);
			Foes.Add({Key(F),Enemy.Name.ToString(),FString::FromInt(Enemy.bBoss?1:0),FString::FromInt(Enemy.MinFloor),
				FString::SanitizeFloat(Enemy.Health),FString::SanitizeFloat(Enemy.Damage),FString::SanitizeFloat(Enemy.Speed),FString(GloamWeaponMatch::Name(GloamArmoury::HideOf(F)))});
		}
		for (int32 I=0;I<GloamCount<EGloamBiome>();++I)
		{
			const auto B=static_cast<EGloamBiome>(I);
			Regions.Add({Key(B),GloamRules::BiomeName(B).ToString()});
		}
		for (const auto& P:GloamElements::All())
		{
			Mixes.Add({Key(P.A),Key(P.B),P.Name,GloamElements::ComboHint(P.A,P.B),GloamElements::EffectText(P.Effect),FString::SanitizeFloat(P.Duration)});
		}
		for (const auto& Pair : GloamCalling::Pairs())
		{
			Pairs.Add({Key(Pair.First), Key(Pair.Second), Pair.Name.ToString(), Pair.Knot.ToString(),
				GloamCalling::Icon(Pair.First, Pair.Second).ToString(),
				FString::SanitizeFloat(Pair.Gauge), FString::SanitizeFloat(Pair.Damage), FString::SanitizeFloat(GloamCalling::GiveShare)});
		}
		const bool bWritten=Pairs.Write(TEXT("pairs.tsv")) && Heroes.Write(TEXT("heroes.tsv")) && Skills.Write(TEXT("skills.tsv")) && Gear.Write(TEXT("gear.tsv"))
			&& Foes.Write(TEXT("foes.tsv")) && Regions.Write(TEXT("regions.tsv")) && Nodes.Write(TEXT("masteries.tsv"))
			&& Mixes.Write(TEXT("reactions.tsv")) && Cross.Write(TEXT("crossroads.tsv"));
		if (bWritten)
		{
			UE_LOG(LogGloam,Display,TEXT("CATALOGUE classes %d skills %d bases %d weapon types %d armor %d offhands %d jewelry %d named %d"),
				GloamCount<EGloamHeroClass>(),GloamCount<EGloamSpell>()-1,GloamRules::ItemBases().Num(),GloamArmoury::Kinds().Num(),
				GloamArmoury::Clothes().Num(),GloamArmoury::Offhands().Num(),GloamArmoury::Jewels().Num(),GloamArmoury::Named().Num());
		}
		else { UE_LOG(LogGloam,Error,TEXT("CATALOGUE export failed")); }
	}
	static FAutoConsoleCommand Command(TEXT("Gloam.Catalogue"),TEXT("Export the playable tables to this test profile."),FConsoleCommandDelegate::CreateStatic(&Run));
}
#endif
