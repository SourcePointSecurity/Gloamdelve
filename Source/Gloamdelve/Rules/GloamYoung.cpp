#include "Rules/GloamYoung.h"
#include "Rules/GloamAtlas.h"

#include "Rules/GloamDice.h"
#include "Rules/GloamTrust.h"

#define LOCTEXT_NAMESPACE "GloamYoung"

namespace GloamYoungLocal
{
	// Own dice, see GloamDice::EWho: never changed.
	constexpr GloamDice::EWho NestDice = static_cast<GloamDice::EWho>(0x4E657300);
	constexpr GloamDice::EWho BroodDice = static_cast<GloamDice::EWho>(0x42726F00);
	constexpr int32 MostEver = 24;                          // in a save, whatever happens to it

	template <typename T> const T* ById(const TArray<T>& All, FName Id) { return All.FindByPredicate([Id](const T& Each) { return Each.Id == Id; }); }
	template <typename T> const T& Any(const TArray<T>& All, FRandomStream& Rng) { return All[Rng.RandHelper(All.Num())]; }

	bool IsElement(FName Id)
	{
		static const FName All[] = { TEXT("Dripping"), TEXT("Sparky"), TEXT("Hotfoot") };
		return Id == All[0] || Id == All[1] || Id == All[2];
	}

	// Another trait beside that one.
	FName TraitBeside(FRandomStream& Rng, FName Other, FName Not = FName())
	{
		TArray<FName> Fit;
		for (const GloamYoung::FTrait& Each : GloamYoung::Traits()) { if (Each.Id != Not && GloamYoung::GoTogether(Each.Id, Other)) { Fit.Add(Each.Id); } }
		return Fit[Rng.RandHelper(Fit.Num())];
	}

	bool IsWorking(const FGloamHeroSave& Hero, int32 Id) { return Hero.Company.Jobs.ContainsByPredicate([Id](const FGloamJobRun& Each) { return Each.Young == Id && Each.Floors > 0; }); }
}

// ---------------------------------------------------------------- Tables

const GloamYoung::FKind* GloamYoung::Kind(FName Id) { return GloamYoungLocal::ById(Kinds(), Id); }
const GloamYoung::FTrait* GloamYoung::Trait(FName Id) { return GloamYoungLocal::ById(Traits(), Id); }
const GloamYoung::FColour* GloamYoung::Colour(FName Id) { return GloamYoungLocal::ById(Colours(), Id); }

bool GloamYoung::GoTogether(FName TraitA, FName TraitB)
{
	return TraitA != TraitB && !(GloamYoungLocal::IsElement(TraitA) && GloamYoungLocal::IsElement(TraitB));
}

// ---------------------------------------------------------------- The kennel

int32 GloamYoung::Places(int32 KennelStage) { return KennelStage <= 0 ? 0 : KennelStage == 1 ? 4 : KennelStage == 2 ? 6 : 8; }

const FGloamYoungOne* GloamYoung::Find(const FGloamHeroSave& Hero, int32 Id)
{
	return Id <= 0 ? nullptr : Hero.Company.Young.FindByPredicate([Id](const FGloamYoungOne& Each) { return Each.Id == Id; });
}

FGloamYoungOne* GloamYoung::Find(FGloamHeroSave& Hero, int32 Id)
{
	return Id <= 0 ? nullptr : Hero.Company.Young.FindByPredicate([Id](const FGloamYoungOne& Each) { return Each.Id == Id; });
}

const FGloamYoungOne* GloamYoung::Along(const FGloamHeroSave& Hero) { return Find(Hero, Hero.Company.YoungAlong); }

bool GloamYoung::Has(const FGloamYoungOne& One, FName TraitId) { return One.TraitA == TraitId || One.TraitB == TraitId; }

int32 GloamYoung::StageOf(const FGloamYoungOne& One) { return One.EggFloors > 0 ? 0 : One.Floors >= GrownAt ? 3 : One.Floors >= HalfGrownAt ? 2 : 1; }

float GloamYoung::SizeOf(const FGloamYoungOne& One)
{
	static const float Sizes[] = { 0.6f, 0.6f, 0.8f, 1.f };
	return Sizes[StageOf(One)];
}

int32 GloamYoung::FloorsToNext(const FGloamYoungOne& One)
{
	switch (StageOf(One))
	{
	case 0:  return One.EggFloors;
	case 1:  return HalfGrownAt - One.Floors;
	case 2:  return GrownAt - One.Floors;
	default: return 0;
	}
}

float GloamYoung::TrustOf(const FGloamHeroSave& Hero, const FGloamYoungOne& One)
{
	return One.Id == Hero.Company.YoungAlong ? GloamTrust::Now(Hero, EGloamCompanion::Young) : One.Trust;
}

FText GloamYoung::StageName(int32 Stage)
{
	switch (Stage)
	{
	case 0:  return LOCTEXT("Egg", "egg");
	case 1:  return LOCTEXT("Young", "young");
	case 2:  return LOCTEXT("Half", "half-grown");
	default: return LOCTEXT("Grown", "grown");
	}
}

FText GloamYoung::Describe(const FGloamYoungOne& One)
{
	const FKind* Which = Kind(One.Kind);
	const FColour* Look = Colour(One.Colour);
	if (!Which || !Look) { return LOCTEXT("Unknown", "an animal nobody can name"); }
	if (One.EggFloors > 0) { return FText::Format(LOCTEXT("EggOf", "egg of a {0}, {1}"), Which->Name, Look->Name); }
	return FText::Format(LOCTEXT("Whole", "{0} {1}, {2}"), StageName(StageOf(One)), Which->Name, Look->Name);
}

// ---------------------------------------------------------------- Finding one

bool GloamYoung::FloorHasOne(int32 FloorSeed, int32 Floor, bool bBossFloor)
{
	return !bBossFloor && Floor >= 2 && GloamDice::Stream(FloorSeed, GloamYoungLocal::NestDice, 0).FRand() < FindChance;
}

FGloamYoungOne GloamYoung::Roll(FRandomStream& Rng, EGloamBiome Biome, bool bEgg)
{
	FGloamYoungOne Out;
	TArray<FName> Home;
	for (const FKind& Each : Kinds())
	{
		// Three of four live here, the fourth has lost its way.
		const bool bHere = (Each.Homes & GloamAtlas::Mask(Biome)) != 0;
		for (int32 Times = bHere ? 6 : 1; Times > 0; --Times) { Home.Add(Each.Id); }
	}
	Out.Kind = Home[Rng.RandHelper(Home.Num())];
	Out.TraitA = GloamYoungLocal::Any(Traits(), Rng).Id;
	Out.TraitB = GloamYoungLocal::TraitBeside(Rng, Out.TraitA);
	Out.Colour = GloamYoungLocal::Any(Colours(), Rng).Id;
	Out.Name = GloamYoungLocal::Any(NameList(), Rng);
	Out.EggFloors = bEgg ? EggFloors : 0;
	return Out;
}

FGloamYoungOne GloamYoung::OfFloor(int32 FloorSeed, EGloamBiome Biome)
{
	FRandomStream Rng = GloamDice::Stream(FloorSeed, GloamYoungLocal::NestDice, 1);
	const bool bEgg = Rng.FRand() < 0.5f;
	return Roll(Rng, Biome, bEgg);
}

int32 GloamYoung::Take(FGloamHeroSave& Hero, const FGloamYoungOne& One, int32 KennelStage)
{
	if (Hero.Company.Young.Num() >= Places(KennelStage) || !Kind(One.Kind)) { return 0; }
	FGloamYoungOne New = One;
	New.Id = ++Hero.Company.LastYoung;
	// Two with one name in one kennel would answer both.
	const auto Taken = [&Hero](const FString& Name) { return Hero.Company.Young.ContainsByPredicate([&Name](const FGloamYoungOne& Each) { return Each.Name == Name; }); };
	for (int32 Index = 0; Index < NameList().Num() && Taken(New.Name); ++Index) { New.Name = NameList()[(New.Id * 7 + Index) % NameList().Num()]; }
	Hero.Company.Young.Add(New);
	return New.Id;
}

bool GloamYoung::Rename(FGloamHeroSave& Hero, int32 Id, const FString& Name)
{
	FGloamYoungOne* One = Find(Hero, Id);
	if (!One || Name.IsEmpty() || One->Name == Name) { return false; }
	One->Name = Name.Left(16);
	return true;
}

bool GloamYoung::LetGo(FGloamHeroSave& Hero, int32 Id)
{
	const bool bAlong = Hero.With == EGloamCompanion::Young && Hero.Company.YoungAlong == Id;
	if (!Find(Hero, Id) || bAlong || GloamYoungLocal::IsWorking(Hero, Id)) { return false; }
	Hero.Company.Young.RemoveAll([Id](const FGloamYoungOne& Each) { return Each.Id == Id; });
	if (Hero.Company.YoungAlong == Id) { Hero.Company.YoungAlong = 0; }
	return true;
}

// ---------------------------------------------------------------- Along

bool GloamYoung::MayCome(const FGloamHeroSave& Hero, int32 Id)
{
	const FGloamYoungOne* One = Find(Hero, Id);
	return One && One->EggFloors <= 0 && !GloamYoungLocal::IsWorking(Hero, Id) && !(Hero.With == EGloamCompanion::Young && Hero.Company.YoungAlong == Id);
}

bool GloamYoung::Choose(FGloamHeroSave& Hero, int32 Id)
{
	if (!MayCome(Hero, Id)) { return false; }
	FGloamCompanionState& State = Hero.Companions.FindOrAdd(EGloamCompanion::Young);
	if (Hero.Company.YoungAlong != Id)
	{
		// Trust belongs to the animal, the collar to whichever is along.
		if (FGloamYoungOne* Before = Find(Hero, Hero.Company.YoungAlong)) { Before->Trust = State.Liking; }
		const FGloamYoungOne* Now = Find(Hero, Id);
		State.Liking = Now->Trust;
		State.bKeepsake = Now->Trust >= GloamTrust::Most;
		Hero.Company.YoungAlong = Id;
		FGloamBond& Between = GloamTrust::BondFor(Hero, EGloamCompanion::Young);
		Between.Best = Now->Trust;
	}
	State.bKnown = true;
	if (State.Gear.Num() < 1) { State.Gear.SetNum(1); }
	return true;
}

void GloamYoung::FloorDone(FGloamHeroSave& Hero, TArray<FGrown>& OutGrown)
{
	for (FGloamYoungOne& Each : Hero.Company.Young)
	{
		const int32 Before = StageOf(Each);
		if (Each.Rest > 0) { --Each.Rest; }
		if (Each.EggFloors > 0) { --Each.EggFloors; }
		else if (Hero.With == EGloamCompanion::Young && Hero.Company.YoungAlong == Each.Id) { Each.Floors = FMath::Min(Each.Floors + 1, 1000000); }
		if (StageOf(Each) != Before)
		{
			FGrown Now;
			Now.Id = Each.Id;
			Now.Stage = StageOf(Each);
			OutGrown.Add(Now);
		}
	}
}

// ---------------------------------------------------------------- Young of their own

bool GloamYoung::MayPair(const FGloamHeroSave& Hero, int32 A, int32 B, int32 KennelStage, FText* OutWhy)
{
	const auto No = [OutWhy](const FText& Why) { if (OutWhy) { *OutWhy = Why; } return false; };
	const FGloamYoungOne* First = Find(Hero, A);
	const FGloamYoungOne* Second = Find(Hero, B);
	if (!First || !Second || A == B) { return No(LOCTEXT("WhyTwo", "It takes two")); }
	if (First->Kind != Second->Kind) { return No(LOCTEXT("WhyKind", "They are not of one kind")); }
	if (StageOf(*First) < 3 || StageOf(*Second) < 3) { return No(LOCTEXT("WhyYoung", "Both have to be grown")); }
	if (GloamYoungLocal::IsWorking(Hero, A) || GloamYoungLocal::IsWorking(Hero, B)) { return No(LOCTEXT("WhyWork", "One of them is at work")); }
	if (First->Rest > 0 || Second->Rest > 0) { return No(FText::Format(LOCTEXT("WhyRest", "They want to be left alone for {0} more floors"), FMath::Max(First->Rest, Second->Rest))); }
	if (Hero.Company.Young.Num() >= Places(KennelStage)) { return No(LOCTEXT("WhyFull", "The kennel is full")); }
	return true;
}

FGloamYoungOne GloamYoung::Child(FRandomStream& Rng, const FGloamYoungOne& A, const FGloamYoungOne& B, float NewShare)
{
	FGloamYoungOne Out;
	Out.Kind = A.Kind;
	// One from each. When both offer the same, or two that do not go together, another pair of the four is taken.
	TArray<TPair<FName, FName>> Fit;
	for (const FName One : { A.TraitA, A.TraitB })
	{
		for (const FName Two : { B.TraitA, B.TraitB }) { if (GoTogether(One, Two)) { Fit.Add(TPair<FName, FName>(One, Two)); } }
	}
	if (Fit.Num() > 0)
	{
		const TPair<FName, FName> Both = Fit[Rng.RandHelper(Fit.Num())];
		Out.TraitA = Both.Key;
		Out.TraitB = Both.Value;
	}
	else
	{
		Out.TraitA = Rng.FRand() < 0.5f ? A.TraitA : B.TraitA;
		Out.TraitB = GoTogether(Out.TraitA, B.TraitB) ? B.TraitB : GoTogether(Out.TraitA, A.TraitB) ? A.TraitB : GloamYoungLocal::TraitBeside(Rng, Out.TraitA);
	}
	if (Rng.FRand() < NewShare)
	{
		// Something neither of them has.
		TArray<FName> New;
		FName& Old = Rng.FRand() < 0.5f ? Out.TraitA : Out.TraitB;
		const FName Stays = &Old == &Out.TraitA ? Out.TraitB : Out.TraitA;
		for (const FTrait& Each : Traits()) { if (!Has(A, Each.Id) && !Has(B, Each.Id) && GoTogether(Each.Id, Stays)) { New.Add(Each.Id); } }
		if (New.Num() > 0) { Old = New[Rng.RandHelper(New.Num())]; }
	}
	Out.Colour = Rng.FRand() < 0.2f ? GloamYoungLocal::Any(Colours(), Rng).Id : Rng.FRand() < 0.5f ? A.Colour : B.Colour;
	Out.Name = GloamYoungLocal::Any(NameList(), Rng);
	Out.EggFloors = BroodFloors;
	return Out;
}

int32 GloamYoung::Pair(FGloamHeroSave& Hero, int32 A, int32 B, int32 KennelStage)
{
	if (!MayPair(Hero, A, B, KennelStage)) { return 0; }
	const FGloamYoungOne First = *Find(Hero, A);
	const FGloamYoungOne Second = *Find(Hero, B);
	const bool bLoved = TrustOf(Hero, First) >= GloamTrust::Most || TrustOf(Hero, Second) >= GloamTrust::Most;
	FRandomStream Rng = GloamDice::Stream(Hero.HeroSeed, GloamYoungLocal::BroodDice, Hero.Company.LastYoung + 1);
	const int32 New = Take(Hero, Child(Rng, First, Second, bLoved ? NewTraitLoved : NewTrait), KennelStage);
	if (New > 0) { Find(Hero, A)->Rest = Find(Hero, B)->Rest = BroodRest; }
	return New;
}

// ---------------------------------------------------------------- In a fight

GloamYoung::FPower GloamYoung::Power(const FGloamYoungOne& One)
{
	static const FName ThickHide(TEXT("ThickHide"));
	static const FName Quick(TEXT("Quick"));
	static const FName SharpTeeth(TEXT("SharpTeeth"));
	static const FName Dripping(TEXT("Dripping"));
	static const FName Sparky(TEXT("Sparky"));
	static const FName Hotfoot(TEXT("Hotfoot"));
	static const FName Shy(TEXT("Shy"));
	static const float Strong[] = { 0.7f, 0.7f, 0.85f, 1.f };
	FPower Out;
	const FKind* Which = Kind(One.Kind);
	if (!Which) { return Out; }
	const float Grown = Strong[StageOf(One)];
	Out.Health = Which->Health * Grown * (Has(One, ThickHide) ? 1.25f : 1.f);
	Out.Blow = Which->Blow * Grown * (Has(One, SharpTeeth) ? 1.15f : 1.f) * (Has(One, Shy) ? 0.9f : 1.f);
	Out.Every = Which->Every / (Has(One, Quick) ? 1.2f : 1.f);
	Out.Harm = Has(One, Shy) ? 0.5f : 1.f;
	Out.Element = Has(One, Dripping) ? EGloamElement::Brine : Has(One, Sparky) ? EGloamElement::Volt : Has(One, Hotfoot) ? EGloamElement::Ember : Which->Element;
	return Out;
}

// ---------------------------------------------------------------- Any save

void GloamYoung::Repair(FGloamHeroSave& Hero)
{
	FGloamCompany& All = Hero.Company;
	All.LastYoung = FMath::Max(All.LastYoung, 0);
	for (const FGloamYoungOne& Each : All.Young) { All.LastYoung = FMath::Max(All.LastYoung, Each.Id); }
	TArray<int32> Ids;
	for (int32 Index = 0; Index < All.Young.Num();)
	{
		FGloamYoungOne& Each = All.Young[Index];
		if (Each.Kind.IsNone() || Index >= GloamYoungLocal::MostEver) { All.Young.RemoveAt(Index); continue; }
		if (Each.Id <= 0 || Ids.Contains(Each.Id)) { Each.Id = ++All.LastYoung; }
		Ids.Add(Each.Id);
		++Index;
		Each.EggFloors = FMath::Clamp(Each.EggFloors, 0, BroodFloors);
		Each.Floors = FMath::Clamp(Each.Floors, 0, 1000000);
		Each.Rest = FMath::Clamp(Each.Rest, 0, BroodRest);
		Each.Trust = FMath::IsFinite(Each.Trust) ? FMath::Clamp(Each.Trust, 0.f, GloamTrust::Most) : 0.f;
		if (Each.Name.IsEmpty()) { Each.Name = NameList()[Each.Id % NameList().Num()]; }
		// A trait or a colour of a later version stays as it is: it does nothing, and it is there again when that version is.
		if (Each.TraitA.IsNone()) { Each.TraitA = Traits()[Each.Id % 3].Id; }
		if (Each.TraitB.IsNone() || Each.TraitB == Each.TraitA) { Each.TraitB = Traits()[3 + Each.Id % 4].Id; }
		if (Each.Colour.IsNone()) { Each.Colour = Colours()[Each.Id % Colours().Num()].Id; }
	}
	if (!Along(Hero)) { All.YoungAlong = 0; }
	if (Hero.With == EGloamCompanion::Young && (All.YoungAlong == 0 || !Kind(Along(Hero)->Kind) || Along(Hero)->EggFloors > 0)) { Hero.With = EGloamCompanion::None; }
}

#undef LOCTEXT_NAMESPACE
