#include "Rules/GloamBuilds.h"

#include "GloamRules.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamPaths.h"
#if __has_include("Rules/GloamCrossroads.h")
#include "Rules/GloamCrossroads.h"
#define GLOAM_HAS_CROSSROADS 1
#else
#define GLOAM_HAS_CROSSROADS 0
#endif

#define LOCTEXT_NAMESPACE "GloamBuilds"

namespace GloamBuildsLocal
{
	constexpr int32 MostPlaces = 4;
	// The same as in GloamHero.cpp.
	constexpr int32 AttributePointsPerLevel = 3;

	bool IsOwn(const FGloamClassInfo& Who, EGloamSpell Spell)
	{
		for (const EGloamSpell Each : Who.Spells) { if (Each == Spell && Spell != EGloamSpell::None) { return true; } }
		return false;
	}

	int32 GiftRank(const FGloamHeroSave& Hero, const FGloamClassInfo& Who, EGloamSpell Spell)
	{
		return GloamCalling::IsBorrowed(Hero, Spell) ? 1 : GloamRules::TrainingRank(Who, Spell);
	}

	bool SameRack(const FGloamLensRack& A, const FGloamLensRack& B)
	{
		return A.First.Kind == B.First.Kind && A.Second.Kind == B.Second.Kind;
	}

	template <typename TKey>
	bool SameCounts(const TMap<TKey, int32>& A, const TMap<TKey, int32>& B)
	{
		for (const TPair<TKey, int32>& Pair : A) { if (Pair.Value != B.FindRef(Pair.Key)) { return false; } }
		for (const TPair<TKey, int32>& Pair : B) { if (Pair.Value != A.FindRef(Pair.Key)) { return false; } }
		return true;
	}

	void PutGear(FGloamHeroSave& Hero, const FGloamSavedBuild& Build, GloamBuilds::FReport& Report)
	{
		const FGloamClassInfo& Who = GloamRules::Class(Hero.HeroClass);
		TMap<EGloamSlot, FGloamItem> Off = Hero.Worn;              // everything comes off first
		TArray<FGloamItem> Back;                                   // was found and cannot be worn
		Hero.Worn.Reset();
		for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
		{
			const EGloamSlot Slot = static_cast<EGloamSlot>(Index);
			const FGuid* Wanted = Build.Gear.Find(Slot);
			if (!Wanted || !Wanted->IsValid()) { continue; }
			FGloamItem Found;
			for (TPair<EGloamSlot, FGloamItem>& Pair : Off)
			{
				if (Pair.Value.IsValid() && Pair.Value.Id == *Wanted) { Found = Pair.Value; Pair.Value = FGloamItem(); }
			}
			if (!Found.IsValid())
			{
				for (FGloamItem& Cell : Hero.Pack) { if (Cell.IsValid() && Cell.Id == *Wanted) { Found = Cell; Cell = FGloamItem(); break; } }
			}
			const FGloamItemBase* Base = Found.IsValid() ? GloamRules::FindBase(Found.Base) : nullptr;
			if (Base && Base->ForClass(Who.HeroClass) && GloamRules::Fits(Found, Slot)) { Hero.Worn.Add(Slot, Found); }
			else
			{
				Report.Missing.Add(Slot);
				if (Found.IsValid()) { Back.Add(Found); }
			}
		}
		const auto Stow = [&Hero](const FGloamItem& Item)
		{
			const int32 Cell = Hero.Pack.IndexOfByPredicate([](const FGloamItem& One) { return !One.IsValid(); });
			if (Cell != INDEX_NONE) { Hero.Pack[Cell] = Item; }
			return Cell != INDEX_NONE;
		};
		for (const FGloamItem& Each : Back)
		{
			if (!Stow(Each)) { Report.Refused = LOCTEXT("NoRoom", "There is no room in your pack for what comes off"); return; }
		}
		// What is left goes into the pack. Whoever has no room there keeps wearing what the build leaves bare.
		for (TPair<EGloamSlot, FGloamItem>& Pair : Off)
		{
			if (!Pair.Value.IsValid() || Stow(Pair.Value)) { continue; }
			if (!Hero.Worn.Contains(Pair.Key)) { Hero.Worn.Add(Pair.Key, Pair.Value); }
			else { Report.Refused = LOCTEXT("NoRoomToo", "There is no room in your pack for what comes off"); return; }
		}
	}

	void PutAttributes(FGloamHeroSave& Hero, const FGloamSavedBuild& Build)
	{
		int32 Left = AttributePointsPerLevel * (Hero.Level - 1);
		for (int32 Index = 0; Index < GloamCount<EGloamAttribute>(); ++Index)
		{
			const EGloamAttribute Which = static_cast<EGloamAttribute>(Index);
			const int32 StartAttribute = GloamAttributeBase(Which);
			const int32* Found = Build.Attributes.Find(Which);
			const int32 Spent = FMath::Clamp((Found ? *Found : StartAttribute) - StartAttribute, 0, Left);
			Hero.Attributes.Add(Which, StartAttribute + Spent);
			Left -= Spent;
		}
		Hero.AttributePoints = Left;
	}

	void PutSkills(FGloamHeroSave& Hero, const FGloamSavedBuild& Build, GloamBuilds::FReport& Report)
	{
		const FGloamClassInfo& Who = GloamRules::Class(Hero.HeroClass);
		int32 Left = GloamCalling::SpellPointsFor(Hero);
		TMap<EGloamSpell, int32> Ranks;
		TArray<EGloamSpell> All;
		for (const EGloamSpell Each : Who.Spells) { if (Each != EGloamSpell::None) { All.AddUnique(Each); } }
		for (const EGloamSpell Each : Hero.SecondButtons) { if (GloamCalling::IsBorrowed(Hero, Each)) { All.AddUnique(Each); } }
		for (const EGloamSpell Each : All)
		{
			const int32 Gift = GiftRank(Hero, Who, Each);
			const int32 Most = Hero.Level >= GloamRules::Spell(Each).UnlockLevel || Gift > 0 ? GloamCalling::TopRank(Hero, Each) : 0;
			const int32 Rank = FMath::Min(FMath::Clamp(Build.SpellRanks.FindRef(Each), Gift, FMath::Max(Most, Gift)), Gift + Left);
			if (Rank > 0) { Ranks.Add(Each, Rank); }
			Left -= Rank - Gift;
		}
		for (const TPair<EGloamSpell, int32>& Pair : Build.SpellRanks) { if (Pair.Value > 0 && !All.Contains(Pair.Key)) { Report.bBorrowed = true; } }
		Hero.Crests.Reset();
		for (const EGloamSpell Each : Who.Spells)
		{
			const int32 Crest = Build.Crests.FindRef(Each);
			if (Crest >= 1 && Crest <= 3) { Hero.Crests.Add(Each, Crest); }
		}
		Hero.SpellRanks = Ranks;
		Hero.SpellPoints = Left;

		TArray<EGloamSpell> Buttons;
		for (int32 Index = 0; Index < GloamConst::SpellButtons; ++Index)
		{
			const EGloamSpell Each = Build.Buttons.IsValidIndex(Index) ? Build.Buttons[Index] : EGloamSpell::None;
			const bool bGood = IsOwn(Who, Each) && Each != Who.Spells[0] && Ranks.Contains(Each) && !Buttons.Contains(Each);
			Buttons.Add(bGood ? Each : EGloamSpell::None);
		}
		GloamRules::FillBar(Who, Buttons);
		Hero.Buttons = Buttons;

		// The borrowed three only trade places here. Another calling is Orla's business and costs filings.
		for (int32 Place = 0; Place < Build.SecondButtons.Num() && Place < GloamCalling::Places; ++Place)
		{
			if (GloamCalling::IsBorrowed(Hero, Build.SecondButtons[Place])) { GloamCalling::SetSecond(Hero, Place, Build.SecondButtons[Place]); }
		}
		for (const EGloamSpell Each : All)
		{
			const int32 Path = Build.Paths.FindRef(Each);
			if (Path > 0 && GloamPaths::IsThere(Each, Path)) { Hero.Paths.Add(Each, Path); }
			else if (Path == 0) { Hero.Paths.Remove(Each); }
		}
	}

	// All lenses come out, then each place takes the best one there is of its kind. The rest lies in the tray, so the number stays the same.
	void PutLenses(FGloamHeroSave& Hero, const FGloamSavedBuild& Build, GloamBuilds::FReport& Report)
	{
		TArray<FGloamLens> Loose = Hero.Lenses;
		for (const TPair<EGloamSpell, FGloamLensRack>& Pair : Hero.SetLenses)
		{
			if (Pair.Value.First.IsValid()) { Loose.Add(Pair.Value.First); }
			if (Pair.Value.Second.IsValid()) { Loose.Add(Pair.Value.Second); }
		}
		Hero.SetLenses.Reset();
		const auto TakeBest = [&Loose](const FGloamLens& Wanted)
		{
			int32 Best = INDEX_NONE;
			for (int32 Index = 0; Index < Loose.Num(); ++Index)
			{
				if (Loose[Index].Kind == Wanted.Kind && (Best == INDEX_NONE || Loose[Index].Quality > Loose[Best].Quality)) { Best = Index; }
			}
			FGloamLens Out;
			if (Best != INDEX_NONE)
			{
				Out = Loose[Best];
				Loose.RemoveAt(Best);
			}
			return Out;
		};
		const FGloamSheet Sheet = GloamRules::BuildSheet(Hero, TArray<FGloamAffix>());       // ranks from gear open lens places too
		for (const TPair<EGloamSpell, FGloamLensRack>& Pair : Build.Lenses)
		{
			const int32 Learned = Hero.SpellRanks.FindRef(Pair.Key);
			const int32 Room = Learned > 0 ? GloamRules::LensPlaces(Learned + Sheet.BonusRanks) : 0;
			FGloamLensRack Rack;
			const FGloamLens* const Wanted[] = { &Pair.Value.First, &Pair.Value.Second };
			FGloamLens* const Into[] = { &Rack.First, &Rack.Second };
			for (int32 Place = 0; Place < 2; ++Place)
			{
				if (!Wanted[Place]->IsValid()) { continue; }
				const bool bFits = Place < Room && GloamRules::LensFits(Wanted[Place]->Kind, Pair.Key) && !(Place == 1 && Rack.First.Kind == Wanted[1]->Kind && Rack.First.IsValid());
				if (bFits) { *Into[Place] = TakeBest(*Wanted[Place]); }
				if (!Into[Place]->IsValid()) { ++Report.LensesMissing; }
			}
			if (Rack.First.IsValid() || Rack.Second.IsValid()) { Hero.SetLenses.Add(Pair.Key, Rack); }
		}
		Hero.Lenses = Loose;
	}

	void PutMasteries(FGloamHeroSave& Hero, const FGloamSavedBuild& Build)
	{
		int32 Left = Hero.Level - 1;
		TMap<FName, int32> Kept;
		for (const FGloamMasteryNode& Node : GloamRules::Masteries(Hero.HeroClass))       // from top to bottom, as in the repair of a hero
		{
			const int32 Wanted = Build.Masteries.FindRef(Node.Id);
			const int32 Rank = FMath::Clamp(Wanted, 0, FMath::Min(Node.MaxRank > 0 ? Node.MaxRank : Left, Left));
			if (Rank > 0 && GloamRulesInner::MasteryOpen(Kept, Node))
			{
				Kept.Add(Node.Id, Rank);
				Left -= Rank;
			}
		}
#if GLOAM_HAS_CROSSROADS
		Left -= GloamCrossroads::Keep(Build.Masteries, Hero.HeroClass, Kept, Left);       // they stand beside the board, not on it
#endif
		Hero.Masteries = Kept;
		Hero.MasteryPoints = Left;
	}
}

int32 GloamBuilds::Places(const FGloamHeroSave& Hero) { return GloamLife::Has(Hero, EGloamLifeGift::FourthBuild) ? 4 : 3; }

const FGloamSavedBuild* GloamBuilds::At(const FGloamHeroSave& Hero, int32 Place)
{
	return Hero.Life.Builds.IsValidIndex(Place) && Hero.Life.Builds[Place].bKept ? &Hero.Life.Builds[Place] : nullptr;
}

FString GloamBuilds::NameFor(const FGloamHeroSave& Hero, int32 Place)
{
	EGloamSpell Best = EGloamSpell::None;
	int32 Most = 0;
	for (const EGloamSpell Each : GloamRules::Class(Hero.HeroClass).Spells)        // in the order of the class: the same hero always gets the same name
	{
		const int32 Rank = Hero.SpellRanks.FindRef(Each);
		if (Rank > Most) { Most = Rank; Best = Each; }
	}
	const FString Name = Best != EGloamSpell::None ? GloamRules::Spell(Best).Name.ToString() : FString(TEXT("Build"));
	// Two hooks with one name tell nobody apart.
	const auto IsTaken = [&](const FString& Word)
	{
		for (int32 Index = 0; Index < Hero.Life.Builds.Num(); ++Index) { if (Index != Place && Hero.Life.Builds[Index].bKept && Hero.Life.Builds[Index].Name == Word) { return true; } }
		return false;
	};
	FString Out = Name.Left(24);
	for (int32 Number = 2; Number < 10 && IsTaken(Out); ++Number) { Out = FString::Printf(TEXT("%s %d"), *Name.Left(22), Number); }
	return Out;
}

bool GloamBuilds::Keep(FGloamHeroSave& Hero, int32 Place, const FString& Name)
{
	if (Place < 0 || Place >= Places(Hero)) { return false; }
	while (Hero.Life.Builds.Num() <= Place) { Hero.Life.Builds.AddDefaulted(); }
	FGloamSavedBuild Out;
	Out.bKept = true;
	Out.Name = !Name.IsEmpty() ? Name.Left(24) : NameFor(Hero, Place);
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { if (Pair.Value.IsValid()) { Out.Gear.Add(Pair.Key, Pair.Value.Id); } }
	Out.Attributes = Hero.Attributes;
	Out.SpellRanks = Hero.SpellRanks;
	Out.Buttons = Hero.Buttons;
	Out.SecondButtons = Hero.SecondButtons;
	Out.Paths = Hero.Paths;
	Out.Crests = Hero.Crests;
	Out.Lenses = Hero.SetLenses;
	Out.Masteries = Hero.Masteries;
	Out.Marks = Hero.Life.Marks;
	Hero.Life.Builds[Place] = Out;
	Hero.Life.BuildOn = Place;
	return true;
}

bool GloamBuilds::Drop(FGloamHeroSave& Hero, int32 Place)
{
	if (!At(Hero, Place)) { return false; }
	Hero.Life.Builds[Place] = FGloamSavedBuild();
	if (Hero.Life.BuildOn == Place) { Hero.Life.BuildOn = INDEX_NONE; }
	return true;
}

GloamBuilds::FReport GloamBuilds::PutOn(FGloamHeroSave& Hero, int32 Place)
{
	using namespace GloamBuildsLocal;
	FReport Report;
	const FGloamSavedBuild* Found = At(Hero, Place);
	if (!Found || Place >= Places(Hero))
	{
		Report.Refused = LOCTEXT("Nothing", "Nothing is kept in this place");
		return Report;
	}
	const FGloamSavedBuild Build = *Found;
	FGloamHeroSave Next = Hero;
	PutGear(Next, Build, Report);
	if (!Report.Refused.IsEmpty()) { return Report; }
	PutAttributes(Next, Build);
	PutSkills(Next, Build, Report);
	PutMasteries(Next, Build);
	for (const TPair<FName, int32>& Pair : Build.Marks) { if (GloamLife::Mark(Pair.Key)) { Next.Life.Marks.Add(Pair.Key, Pair.Value); } }
	PutLenses(Next, Build, Report);                         // last: it asks for the ranks
	Next.Life.BuildOn = Place;
	Report.PointsOver = Next.AttributePoints + Next.SpellPoints + Next.MasteryPoints;
	Report.bDone = true;
	Hero = Next;
	return Report;
}

GloamBuilds::FReport GloamBuilds::Look(const FGloamHeroSave& Hero, int32 Place)
{
	FGloamHeroSave Copy = Hero;
	return PutOn(Copy, Place);
}

bool GloamBuilds::IsOn(const FGloamHeroSave& Hero, int32 Place)
{
	using namespace GloamBuildsLocal;
	const FGloamSavedBuild* Build = At(Hero, Place);
	if (!Build) { return false; }
	for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
	{
		const EGloamSlot Slot = static_cast<EGloamSlot>(Index);
		const FGloamItem* Worn = Hero.Worn.Find(Slot);
		if (!((Worn && Worn->IsValid() ? Worn->Id : FGuid()) == Build->Gear.FindRef(Slot))) { return false; }
	}
	if (!SameCounts(Hero.Attributes, Build->Attributes) || !SameCounts(Hero.SpellRanks, Build->SpellRanks) || !SameCounts(Hero.Masteries, Build->Masteries)
		|| !SameCounts(Hero.Crests, Build->Crests) || Hero.Buttons != Build->Buttons || Hero.SetLenses.Num() != Build->Lenses.Num())
	{
		return false;
	}
	// A mark the build knows nothing of stays as it is when the build goes on, so it does not count here either.
	for (const TPair<FName, int32>& Pair : Build->Marks) { if (Hero.Life.Marks.FindRef(Pair.Key) != Pair.Value && GloamLife::Mark(Pair.Key)) { return false; } }
	for (const TPair<EGloamSpell, FGloamLensRack>& Pair : Build->Lenses)
	{
		const FGloamLensRack* Rack = Hero.SetLenses.Find(Pair.Key);
		if (!Rack || !SameRack(*Rack, Pair.Value)) { return false; }
	}
	for (const EGloamSpell Each : GloamPaths::Skills())
	{
		if (Hero.SpellRanks.Contains(Each) && Hero.Paths.FindRef(Each) != Build->Paths.FindRef(Each)) { return false; }
	}
	return true;
}

void GloamBuilds::Repair(FGloamHeroSave& Hero)
{
	TArray<FGloamSavedBuild>& List = Hero.Life.Builds;
	while (List.Num() > GloamBuildsLocal::MostPlaces) { List.RemoveAt(List.Num() - 1); }       // the fourth stays while its mark sleeps
	for (FGloamSavedBuild& Each : List)
	{
		if (!Each.bKept) { Each = FGloamSavedBuild(); continue; }
		Each.Name = Each.Name.Left(24);
		if (Each.Name.IsEmpty()) { Each.Name = TEXT("Build"); }
	}
	if (!At(Hero, Hero.Life.BuildOn)) { Hero.Life.BuildOn = INDEX_NONE; }
}

#undef LOCTEXT_NAMESPACE
