// See GloamAshore.h.
#include "GloamAshore.h"

#include "GloamHome.h"
#include "GloamRules.h"
#include "Math/RandomStream.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamParts.h"

#define LOCTEXT_NAMESPACE "GloamAshore"

namespace GloamAshoreLocal
{
	constexpr int32 MostHelped = 60;

	// By name: two of these classes come with round ten, and this file must not wait for them.
	enum class EHelp : uint8 { Lens, Ward, Hunt, Secret, Parts, Word, Tonics };
	struct FRow { const TCHAR* Class; EHelp Help; FText Offers; };
	const TArray<FRow>& Rows()
	{
		static const TArray<FRow> All =
		{
			{ TEXT("Wizard"),      EHelp::Lens,   LOCTEXT("OfferWizard", "Polishes one loose lens: a quality better, up to 3") },
			{ TEXT("Bellwarden"),  EHelp::Ward,   LOCTEXT("OfferWarden", "Blesses you: a ward of a third of your health on the next floor") },
			{ TEXT("Harrier"),     EHelp::Hunt,   LOCTEXT("OfferHarrier", "Went hunting: four of what foes leave behind") },
			{ TEXT("Wickblade"),   EHelp::Secret, LOCTEXT("OfferWick", "Knows a wall: one hidden room of the next floor is on your map") },
			{ TEXT("Clockwright"), EHelp::Parts,  LOCTEXT("OfferWright", "Takes old things apart: six materials of your region") },
			{ TEXT("Scrivener"),   EHelp::Word,   LOCTEXT("OfferScrivener", "Puts in a word for you with whoever is coldest") },
			{ TEXT("Stillkeeper"), EHelp::Tonics, LOCTEXT("OfferStill", "Two small tonics for the next floor") },
			{ TEXT("Tidecaller"),  EHelp::Ward,   LOCTEXT("OfferTide", "A bubble ward protects a third of your health on the next floor") },
			{ TEXT("Ashsmith"),    EHelp::Parts,  LOCTEXT("OfferAsh", "Salvages six materials from this region") },
			{ TEXT("Thornkeeper"), EHelp::Tonics, LOCTEXT("OfferThorn", "Brews two small tonics for the next floor") },
			{ TEXT("Stormrunner"), EHelp::Secret, LOCTEXT("OfferStorm", "Marks one hidden room on your map of the next floor") },
			{ TEXT("Gravebinder"), EHelp::Word,   LOCTEXT("OfferGrave", "Reconciles you with your least friendly companion") },
		};
		return All;
	}
	const FRow* RowOf(const FGloamAshore& One) { return Rows().FindByPredicate([&One](const FRow& Row) { return FName(Row.Class) == One.Class; }); }

	FName NameOf(EGloamHeroClass Class)
	{
		const UEnum* Names = StaticEnum<EGloamHeroClass>();
		return Names && Class < EGloamHeroClass::Count ? FName(*Names->GetNameStringByValue(static_cast<int64>(Class))) : FName(NAME_None);
	}

	void Why(FText* Out, const FText& Words) { if (Out) { *Out = Words; } }
}

const FGloamAshore* GloamAshore::Find(const TArray<FGloamAshore>& All, const FGuid& HeroId)
{
	return All.FindByPredicate([&HeroId](const FGloamAshore& One) { return One.Id == HeroId; });
}

bool GloamAshore::MaySettle(const TArray<FGloamAshore>& All, const FGloamHeroSave& Hero, FText* OutWhy)
{
	using namespace GloamAshoreLocal;
	if (!Hero.Id.IsValid() || Find(All, Hero.Id)) { Why(OutWhy, LOCTEXT("Already", "This hero lives ashore already.")); return false; }
	if (Hero.Level < LevelNeeded) { Why(OutWhy, FText::Format(LOCTEXT("TooYoung", "From level {0} on."), LevelNeeded)); return false; }
	if (All.Num() >= Most) { Why(OutWhy, FText::Format(LOCTEXT("Full", "{0} heroes live ashore. One of them would have to go below again first."), Most)); return false; }
	return true;
}

bool GloamAshore::Settle(TArray<FGloamAshore>& All, const FGloamHeroSave& Hero, FName Origin, FName Habit)
{
	if (!MaySettle(All, Hero)) { return false; }
	FGloamAshore& New = All.AddDefaulted_GetRef();
	New.Id = Hero.Id;
	New.HeroName = Hero.HeroName;
	New.Class = GloamAshoreLocal::NameOf(Hero.HeroClass);
	New.Level = Hero.Level;
	New.Deepest = Hero.DeepestFloor;
	New.Origin = Origin;
	New.Habit = Habit;
	return true;
}

bool GloamAshore::ComeBack(TArray<FGloamAshore>& All, const FGuid& HeroId)
{
	return All.RemoveAll([&HeroId](const FGloamAshore& One) { return One.Id == HeroId; }) > 0;
}

EGloamHeroClass GloamAshore::ClassOf(const FGloamAshore& One)
{
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		if (GloamAshoreLocal::NameOf(static_cast<EGloamHeroClass>(Index)) == One.Class) { return static_cast<EGloamHeroClass>(Index); }
	}
	return EGloamHeroClass::Count;
}

FText GloamAshore::Offers(const FGloamAshore& One)
{
	const GloamAshoreLocal::FRow* Row = GloamAshoreLocal::RowOf(One);
	return Row ? Row->Offers : LOCTEXT("OfferNone", "Watches the water");
}

bool GloamAshore::MayHelp(const FGloamAshore& One, const FGloamHeroSave& Hero, FText* OutWhy)
{
	using namespace GloamAshoreLocal;
	const FRow* Row = RowOf(One);
	if (!Row || One.Id == Hero.Id) { Why(OutWhy, LOCTEXT("Nothing", "Nothing to be done here.")); return false; }
	const int32* Last = One.Helped.Find(Hero.Id);
	if (Last && *Last == Hero.Home.Descent) { Why(OutWhy, LOCTEXT("Later", "Again after the next boss.")); return false; }
	if (Row->Help == EHelp::Lens && !Hero.Lenses.ContainsByPredicate([](const FGloamLens& Lens) { return Lens.IsValid() && Lens.Quality < 3; }))
	{
		Why(OutWhy, LOCTEXT("NoLens", "You carry no loose lens below quality 3."));
		return false;
	}
	if (Row->Help == EHelp::Word && GloamHome::Those(Hero, GloamHome::LivesHere).Num() == 0) { Why(OutWhy, LOCTEXT("NoHouse", "There is nobody in your house yet.")); return false; }
	return true;
}

bool GloamAshore::Help(FGloamAshore& One, FGloamHeroSave& Hero, FText& OutLine)
{
	using namespace GloamAshoreLocal;
	if (!MayHelp(One, Hero)) { return false; }
	FRandomStream Rng(GloamHome::Dice(Hero, TEXT("Ashore"), Hero.Home.Descent, static_cast<int32>(GetTypeHash(One.Id))));
	switch (RowOf(One)->Help)
	{
	case EHelp::Lens:
	{
		TArray<int32> Dull;
		for (int32 Index = 0; Index < Hero.Lenses.Num(); ++Index) { if (Hero.Lenses[Index].IsValid() && Hero.Lenses[Index].Quality < 3) { Dull.Add(Index); } }
		FGloamLens& Lens = Hero.Lenses[Dull[Rng.RandHelper(Dull.Num())]];
		++Lens.Quality;
		OutLine = FText::Format(LOCTEXT("DidLens", "{0} is quality {1} now"), GloamRules::Lens(Lens.Kind).Name, Lens.Quality);
		break;
	}
	case EHelp::Ward:
		Hero.Home.Promised.AddUnique(TEXT("Ward"));
		OutLine = LOCTEXT("DidWard", "It will hold on the next floor");
		break;
	case EHelp::Secret:
		Hero.Home.Promised.AddUnique(TEXT("Secret"));
		OutLine = LOCTEXT("DidSecret", "Look at your map on the next floor");
		break;
	case EHelp::Tonics:
		Hero.Home.MoreTonics = FMath::Min(Hero.Home.MoreTonics + 2, 5);
		OutLine = LOCTEXT("DidTonics", "Two tonics more on the next floor");
		break;
	case EHelp::Word:
	{
		const FGloamHomePerson* Coldest = nullptr;
		for (const FGloamHomePerson& Each : Hero.Home.People)
		{
			if (Each.Where == GloamHome::LivesHere && GloamHome::Find(Each.Id) && (!Coldest || Each.Step < Coldest->Step)) { Coldest = &Each; }
		}
		const FName Who = Coldest->Id;
		GloamHome::Vote(Hero, Who, 1);
		OutLine = FText::Format(LOCTEXT("DidWord", "{0} has listened"), GloamHome::Find(Who)->Name);
		break;
	}
	default:
	{
		const bool bHunt = RowOf(One)->Help == EHelp::Hunt;
		TArray<EGloamPart> Kinds;
		for (int32 Index = 1; bHunt && Index < GloamCount<EGloamPart>(); ++Index)
		{
			if (GloamParts::GroupOf(static_cast<EGloamPart>(Index)) == GloamParts::EGroup::Foe) { Kinds.Add(static_cast<EGloamPart>(Index)); }
		}
		const EGloamPart Part = bHunt ? Kinds[Rng.RandHelper(Kinds.Num())] : GloamParts::OfRegion(GloamChart::BiomeAt(Hero, FMath::Max(1, Hero.CurrentFloor)));
		const int32 Count = bHunt ? 4 : 6;
		GloamParts::Add(Hero, Part, Count);
		OutLine = FText::Format(LOCTEXT("DidParts", "{0} {1}"), Count, GloamParts::Name(Part));
		break;
	}
	}
	if (One.Helped.Num() >= MostHelped) { One.Helped.Empty(); }
	One.Helped.Add(Hero.Id, Hero.Home.Descent);
	return true;
}

FText GloamAshore::Line(const FGloamAshore& One, int32 Roll)
{
	switch (static_cast<uint32>(Roll) % 8u)
	{
	case 0:  return FText::Format(LOCTEXT("Line0", "I got as far as floor {0}. I remember every stair of it, and I do not miss one."), One.Deepest);
	case 1:  return LOCTEXT("Line1", "People ask whether I will go down again. I say yes. Then I sit down again.");
	case 2:  return LOCTEXT("Line2", "The first thing you unlearn is counting the exits. There is only one here. It is the sea.");
	case 3:  return LOCTEXT("Line3", "You walk like somebody who is listening behind him. That goes away. Mostly.");
	case 4:  return LOCTEXT("Line4", "I planted something. It came up. I had forgotten that things do that by themselves.");
	case 5:  return LOCTEXT("Line5", "My old gear hangs over the stove. It drips when you are in trouble. I have not told Orla.");
	case 6:  return LOCTEXT("Line6", "Bring somebody home. That was the only thing worth carrying, in the end.");
	default: return LOCTEXT("Line7", "If you need me below, say so. The hook with my coat is by the door.");
	}
}

TArray<GloamAshore::FCard> GloamAshore::Cards(const TArray<FGloamAshore>& All)
{
	TArray<FCard> Out;
	for (const FGloamAshore& One : All)
	{
		if (One.Origin.IsNone() && One.Habit.IsNone()) { continue; }
		if (Out.ContainsByPredicate([&One](const FCard& Card) { return Card.Origin == One.Origin && Card.Habit == One.Habit; })) { continue; }
		FCard& Card = Out.AddDefaulted_GetRef();
		Card.From = One.Id;
		Card.Origin = One.Origin;
		Card.Habit = One.Habit;
		Card.Who = FText::FromString(One.HeroName);
	}
	return Out;
}

void GloamAshore::Repair(TArray<FGloamAshore>& All)
{
	TArray<FGloamAshore> Kept;
	for (FGloamAshore& One : All)
	{
		if (!One.Id.IsValid() || Find(Kept, One.Id) || Kept.Num() >= Most) { continue; }
		One.Level = FMath::Clamp(One.Level, 1, 1000000);
		One.Deepest = FMath::Clamp(One.Deepest, 1, 1000000);
		if (One.Helped.Num() > GloamAshoreLocal::MostHelped) { One.Helped.Empty(); }
		Kept.Add(One);
	}
	All = MoveTemp(Kept);
}

#undef LOCTEXT_NAMESPACE
