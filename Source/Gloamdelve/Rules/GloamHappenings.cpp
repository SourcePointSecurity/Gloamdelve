// See GloamHappenings.h.
#include "GloamHappenings.h"

#include "GloamHome.h"
#include "GloamRules.h"
#include "Math/RandomStream.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamParts.h"

#define LOCTEXT_NAMESPACE "GloamHappenings"

namespace GloamHappeningsLocal
{
	using namespace GloamHappenings;

	int32 FilingsOf(const FGloamHeroSave& Hero, int32 Hundredths) { return FMath::RoundToInt32(GloamHome::FloorPay(Hero) * 0.01f * Hundredths); }
}

const GloamHappenings::FRow* GloamHappenings::Find(FName Id)
{
	return Id.IsNone() ? nullptr : Rows().FindByPredicate([Id](const FRow& Row) { return Row.Id == Id; });
}

bool GloamHappenings::MayHappen(const FGloamHeroSave& Hero, const FRow& Row)
{
	if (Hero.Home.Descent < Row.From) { return false; }
	for (const FName& Who : Row.Who) { if (!GloamHome::Lives(Hero, Who)) { return false; } }
	return true;
}

bool GloamHappenings::Deal(FGloamHeroSave& Hero)
{
	FGloamHome& Home = Hero.Home;
	if (Find(Home.Event)) { return false; }
	const int32 Lately = FMath::Max(0, Home.Past.Num() - Apart);
	// What belongs to somebody of the house counts three times, or the house would hardly ever be about those who live in it.
	TArray<FName> Hat;
	FName Oldest;
	int32 OldestAt = MAX_int32;
	for (const FRow& Row : Rows())
	{
		if (!MayHappen(Hero, Row)) { continue; }
		const int32 At = Home.Past.FindLast(Row.Id);
		if (At < OldestAt) { OldestAt = At; Oldest = Row.Id; }
		if (At != INDEX_NONE && At >= Lately) { continue; }
		for (int32 Count = Row.Who.Num() > 0 ? 3 : 1; Count > 0; --Count) { Hat.Add(Row.Id); }
	}
	FRandomStream Rng(GloamHome::Dice(Hero, TEXT("Happening"), Home.Descent));
	Home.Event = Hat.Num() > 0 ? Hat[Rng.RandHelper(Hat.Num())] : Oldest;
	if (Home.Event.IsNone()) { return false; }
	Home.Past.Add(Home.Event);
	while (Home.Past.Num() > 40) { Home.Past.RemoveAt(0); }
	return true;
}

const GloamHappenings::FRow* GloamHappenings::Now(const FGloamHeroSave& Hero) { return Find(Hero.Home.Event); }

EGloamPart GloamHappenings::PartFor(const FGloamHeroSave& Hero, bool bOfFoe)
{
	if (!bOfFoe) { return GloamParts::OfRegion(GloamChart::BiomeAt(Hero, FMath::Max(1, Hero.CurrentFloor - 1))); }
	TArray<EGloamPart> Known;
	TArray<EGloamPart> Any;
	for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
	{
		const EGloamPart Part = static_cast<EGloamPart>(Index);
		if (GloamParts::GroupOf(Part) != GloamParts::EGroup::Foe) { continue; }
		Any.Add(Part);
		if (GloamParts::Have(Hero, Part) > 0) { Known.Add(Part); }
	}
	const TArray<EGloamPart>& From = Known.Num() > 0 ? Known : Any;
	if (From.Num() == 0) { return EGloamPart::None; }
	return From[static_cast<int32>(static_cast<uint32>(GloamHome::Dice(Hero, TEXT("HappeningPart"), Hero.Home.Past.Num(), Hero.Home.Descent)) % static_cast<uint32>(From.Num()))];
}

FText GloamHappenings::WhatItDoes(const FGloamHeroSave& Hero, const FAnswer& Answer)
{
	FString Out;
	const auto Say = [&Out](const FText& One)
	{
		if (!Out.IsEmpty()) { Out += TEXT(". "); }
		Out += One.ToString();
	};
	for (const FDoes& One : Answer.Does)
	{
		const GloamHome::FPerson* Who = GloamHome::Find(One.Who);
		switch (One.What)
		{
		case EDoes::Filings:
		{
			const int32 Sum = GloamHappeningsLocal::FilingsOf(Hero, One.Count);
			if (Sum == 0) { Say(LOCTEXT("Free", "Costs nothing")); break; }
			Say(FText::Format(Sum > 0 ? LOCTEXT("Get", "+{0} filings") : LOCTEXT("Pay", "-{0} filings"), GloamRules::ShortNumber(FMath::Abs(Sum))));
			break;
		}
		case EDoes::Part:
		case EDoes::FoePart:
			Say(FText::Format(One.Count > 0 ? LOCTEXT("GetPart", "+{0} {1}") : LOCTEXT("PayPart", "-{0} {1}"), FMath::Abs(One.Count), GloamParts::Name(PartFor(Hero, One.What == EDoes::FoePart))));
			break;
		case EDoes::Lens:    Say(LOCTEXT("Lens", "A lens")); break;
		case EDoes::Tonic:   Say(LOCTEXT("Tonic", "One tonic more on the next floor")); break;
		case EDoes::Like:    if (Who) { Say(FText::Format(LOCTEXT("Like", "{0} will like it"), Who->Name)); } break;
		case EDoes::Hurt:    if (Who) { Say(FText::Format(LOCTEXT("Hurt", "{0} will not like it"), Who->Name)); } break;
		case EDoes::LikeAll: Say(LOCTEXT("LikeAll", "The house will like it")); break;
		default:             Say(LOCTEXT("HurtAll", "The house will not like it")); break;
		}
	}
	return FText::FromString(Out);
}

bool GloamHappenings::CanAnswer(const FGloamHeroSave& Hero, int32 Which)
{
	const FRow* Row = Now(Hero);
	if (Row && Which == LetItBe && Row->Answers.Num() > 1) { return true; }
	if (!Row || !Row->Answers.IsValidIndex(Which)) { return false; }
	for (const FDoes& One : Row->Answers[Which].Does)
	{
		if (One.What == EDoes::Filings && Hero.Filings + GloamHappeningsLocal::FilingsOf(Hero, One.Count) < 0) { return false; }
		if ((One.What == EDoes::Part || One.What == EDoes::FoePart) && GloamParts::Have(Hero, PartFor(Hero, One.What == EDoes::FoePart)) + One.Count < 0) { return false; }
	}
	return true;
}

bool GloamHappenings::Answer(FGloamHeroSave& Hero, int32 Which)
{
	if (!CanAnswer(Hero, Which)) { return false; }
	if (Which == LetItBe) { Hero.Home.Event = NAME_None; return true; }
	const FAnswer& Taken = Now(Hero)->Answers[Which];
	const auto VoteAll = [&Hero](int32 By) { for (const FName& Id : GloamHome::Those(Hero, GloamHome::LivesHere)) { GloamHome::Vote(Hero, Id, By); } };
	// Which material is meant goes by what the hero carries, so all of them are looked up before the first one moves.
	const EGloamPart Region = PartFor(Hero, false);
	const EGloamPart OfFoe = PartFor(Hero, true);
	for (const FDoes& One : Taken.Does)
	{
		switch (One.What)
		{
		case EDoes::Filings: Hero.Filings = FMath::Clamp(Hero.Filings + GloamHappeningsLocal::FilingsOf(Hero, One.Count), 0, 2000000000); break;
		case EDoes::Part:
		case EDoes::FoePart:
		{
			const EGloamPart Part = One.What == EDoes::Part ? Region : OfFoe;
			if (One.Count > 0) { GloamParts::Add(Hero, Part, One.Count); break; }
			TMap<EGloamPart, int32> Bill;
			Bill.Add(Part, -One.Count);
			GloamParts::Pay(Hero, Bill);
			break;
		}
		case EDoes::Lens:
		{
			FRandomStream Rng(GloamHome::Dice(Hero, TEXT("HappeningLens"), Hero.Home.Descent));
			const FGloamLens Lens = GloamRules::RollLens(Rng, FMath::Max(1, Hero.DeepestFloor), 0.f);
			// A full tray must not hold up the whole house: then it is worth what Pell would give.
			if (Hero.Lenses.Num() < GloamErrands::TrayRoom(Hero)) { Hero.Lenses.Add(Lens); }
			else { Hero.Filings = FMath::Min(Hero.Filings, 1999000000) + GloamRules::LensWorth(Lens.Quality); }
			break;
		}
		case EDoes::Tonic:   Hero.Home.MoreTonics = FMath::Min(Hero.Home.MoreTonics + One.Count, 5); break;
		case EDoes::Like:    GloamHome::Vote(Hero, One.Who, 1); break;
		case EDoes::Hurt:    GloamHome::Vote(Hero, One.Who, -1); break;
		case EDoes::LikeAll: VoteAll(1); break;
		default:             VoteAll(-1); break;
		}
	}
	Hero.Home.Event = NAME_None;
	return true;
}

#undef LOCTEXT_NAMESPACE
