#include "Rules/GloamCrossroads.h"
#include "Rules/GloamLinks.h"

#include "GloamRules.h"

#define LOCTEXT_NAMESPACE "GloamCrossroads"

namespace GloamCrossroadsLocal
{
	using FRows = TArray<GloamCrossroads::FRow>;

	void Add(FRows& Rows, const TCHAR* Id, const FText& Name, const FText& Text, const FText& Waits = FText::GetEmpty())
	{
		GloamCrossroads::FRow& One = Rows.AddDefaulted_GetRef();
		One.Id = FName(Id);
		One.Name = Name;
		One.Text = Text;
		One.Waits = Waits;
	}

	// In the order of the classes. Ids and words as in Tables/board_crossroads.csv of round ten; Core/Crossroads compares them.
	const FRows& All()
	{
		static const FRows Rows = []()
		{
			FRows Out;
			Add(Out, TEXT("WizardCross1"), LOCTEXT("Wizard1", "Long Steam"), LOCTEXT("Wizard1T", "Your steam weakens foes for 6 seconds and heals nearby allies for 5% every 6 seconds."));
			Add(Out, TEXT("WizardCross2"), LOCTEXT("Wizard2", "Wet Glass"), LOCTEXT("Wizard2T", "A ward that is up drips: foes that strike it are wet and chilled."));
			Add(Out, TEXT("WizardCross3"), LOCTEXT("Wizard3", "Burning Glass"), LOCTEXT("Wizard3T", "Glass Lance through burning ground scorches all it strikes."));
			Add(Out, TEXT("WardenCross1"), LOCTEXT("Warden1", "Ringing Hull"), LOCTEXT("Warden1T", "A blow you take on Brass Guard rings for 40% weapon damage, once a second."));
			Add(Out, TEXT("WardenCross2"), LOCTEXT("Warden2", "Bell Water"), LOCTEXT("Warden2T", "Bell Slam leaves its ring as shallow water for 3 seconds."));
			Add(Out, TEXT("WardenCross3"), LOCTEXT("Warden3", "Warm Tanks"), LOCTEXT("Warden3T", "Above 60% Pressure you mend 0.5% health a second."));
			Add(Out, TEXT("HarrierCross1"), LOCTEXT("Harrier1", "Pointed Prey"), LOCTEXT("Harrier1T", "+10% damage to the foe your hound is biting."));
			Add(Out, TEXT("HarrierCross2"), LOCTEXT("Harrier2", "Still Trap"), LOCTEXT("Harrier2T", "A snare that has lain for 5 seconds does 30% more."));
			Add(Out, TEXT("HarrierCross3"), LOCTEXT("Harrier3", "Dragged Home"), LOCTEXT("Harrier3T", "Your hound drags foes it bites toward your nearest snare."));
			Add(Out, TEXT("WickCross1"), LOCTEXT("Wick1", "Cut from Nowhere"), LOCTEXT("Wick1T", "A cut out of the dark scorches and bleeds."));
			Add(Out, TEXT("WickCross2"), LOCTEXT("Wick2", "Borrowed Breath"), LOCTEXT("Wick2T", "While unseen your Flow does not drain."));
			Add(Out, TEXT("WickCross3"), LOCTEXT("Wick3", "Fifth Knife"), LOCTEXT("Wick3T", "The fifth different skill in a row also throws a knife for 80% weapon damage."));
			Add(Out, TEXT("WrightCross1"), LOCTEXT("Wright1", "Wound Together"), LOCTEXT("Wright1T", "A machine you build while another stands within 3 meters works 10% faster."));
			Add(Out, TEXT("WrightCross2"), LOCTEXT("Wright2", "Pocket Storm"), LOCTEXT("Wright2T", "A critical hit of yours lets the nearest coil spark for 40% weapon damage."));
			Add(Out, TEXT("WrightCross3"), LOCTEXT("Wright3", "Small Orbit"), LOCTEXT("Wright3T", "Your turrets shoot 25% further while a ring of yours turns."));
			static_assert(GloamLinks::Count==GloamCrossroads::PerClass);
			for (int32 I=GloamIndex(EGloamHeroClass::Tidecaller); I<GloamCount<EGloamHeroClass>(); ++I)
			{
				const auto Hero=static_cast<EGloamHeroClass>(I);
				for (int32 J=0;J<GloamLinks::Count;++J)
				{
					const auto& Link=*GloamLinks::Rule(Hero,J);
					const FString Id=StaticEnum<EGloamHeroClass>()->GetNameStringByValue(I)+TEXT("Cross")+FString::FromInt(J+1);
					Add(Out,*Id,FText::FromString(Link.Title),FText::FromString(GloamLinks::Explain(Hero,Link)));
				}
			}
			return Out;
		}();
		return Rows;
	}
}

const GloamCrossroads::FRow* GloamCrossroads::Row(EGloamHeroClass Which, int32 Index)
{
	const GloamCrossroadsLocal::FRows& Rows = GloamCrossroadsLocal::All();
	const int32 At = static_cast<int32>(Which) * PerClass + Index;
	return Index >= 0 && Index < PerClass && Rows.IsValidIndex(At) ? &Rows[At] : nullptr;
}

int32 GloamCrossroads::FirstBranch(int32 Index) { return Index == 1 ? 1 : 0; }
int32 GloamCrossroads::SecondBranch(int32 Index) { return Index == 0 ? 1 : 2; }

int32 GloamCrossroads::PointsIn(const TMap<FName, int32>& Masteries, EGloamHeroClass Which, int32 Branch)
{
	int32 Sum = 0;
	for (const FGloamMasteryNode& Node : GloamRules::Masteries(Which))
	{
		const int32* Rank = Node.Branch == Branch ? Masteries.Find(Node.Id) : nullptr;
		Sum += Rank ? *Rank : 0;
	}
	return Sum;
}

bool GloamCrossroads::Has(const FGloamHeroSave& Hero, int32 Index)
{
	const FRow* One = Row(Hero.HeroClass, Index);
	const int32* Rank = One ? Hero.Masteries.Find(One->Id) : nullptr;
	return Rank && *Rank > 0;
}

uint8 GloamCrossroads::Lit(const FGloamHeroSave& Hero)
{
	uint8 Bits = 0;
	for (int32 Index = 0; Index < PerClass; ++Index) { if (Has(Hero, Index)) { Bits |= static_cast<uint8>(1 << Index); } }
	return Bits;
}

GloamCrossroads::EWhy GloamCrossroads::WhyNot(const FGloamHeroSave& Hero, int32 Index)
{
	const FRow* One = Row(Hero.HeroClass, Index);
	if (!One) { return EWhy::None; }
	if (Has(Hero, Index)) { return EWhy::Lit; }
	if (!One->Waits.IsEmpty()) { return EWhy::Waits; }
	if (PointsIn(Hero.Masteries, Hero.HeroClass, FirstBranch(Index)) < Needs) { return EWhy::FirstBranch; }
	if (PointsIn(Hero.Masteries, Hero.HeroClass, SecondBranch(Index)) < Needs) { return EWhy::SecondBranch; }
	return Hero.MasteryPoints < Cost ? EWhy::Points : EWhy::Open;
}

bool GloamCrossroads::Light(FGloamHeroSave& Hero, int32 Index)
{
	if (WhyNot(Hero, Index) != EWhy::Open) { return false; }
	Hero.MasteryPoints -= Cost;
	Hero.Masteries.Add(Row(Hero.HeroClass, Index)->Id, 1);
	return true;
}

int32 GloamCrossroads::Keep(const TMap<FName, int32>& Before, EGloamHeroClass Which, TMap<FName, int32>& Kept, int32 Most)
{
	int32 Spent = 0;
	for (int32 Index = 0; Index < PerClass; ++Index)
	{
		const FRow* One = Row(Which, Index);
		const int32* Rank = One ? Before.Find(One->Id) : nullptr;
		if (!Rank || *Rank <= 0 || Spent + Cost > Most) { continue; }
		if (PointsIn(Kept, Which, FirstBranch(Index)) < Needs || PointsIn(Kept, Which, SecondBranch(Index)) < Needs) { continue; }
		Kept.Add(One->Id, 1);
		Spent += Cost;
	}
	return Spent;
}

#undef LOCTEXT_NAMESPACE
