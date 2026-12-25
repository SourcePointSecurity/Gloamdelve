#include "Rules/GloamFloorMenu.h"

#include "Math/RandomStream.h"
#include "Rules/GloamFirsts.h"
#include "Rules/GloamWays.h"

#define LOCTEXT_NAMESPACE "GloamFloorMenu"

namespace GloamFloorMenuLocal
{
	constexpr int32 BossEvery = 5;                      // GloamConst::BossEvery; this file knows no other header of the game

	TArray<FName>& Opened()
	{
		static TArray<FName> Names;
		return Names;
	}

	float Coin(int32 Seed, uint32 Salt)
	{
		FRandomStream Rng(static_cast<int32>(HashCombine(HashCombine(static_cast<uint32>(Seed), 0x4D656E75u), Salt)));
		Rng.FRand();                                    // the first one of near numbers is near itself
		return Rng.FRand();
	}
}

const TArray<GloamFloorMenu::FRow>& GloamFloorMenu::Rows()
{
	static const TArray<FRow> List = []()
	{
		TArray<FRow> R;
		auto Put = [&R](const TCHAR* Id, const FText& Name, float Share, int32 From, ERank Rank, int32 Round)
		{
			FRow& One = R.AddDefaulted_GetRef();
			One.Id = FName(Id);
			One.Name = Name;
			One.Share = Share;
			One.FromFloor = From;
			One.Rank = Rank;
			One.Round = Round;
		};
		// The shares stand in the files of the rounds. A share of 0: comes when its own part asks for it.
		Put(TEXT("SideDelve"), LOCTEXT("SideDelve", "a side delve"), 0.35f, GloamFirsts::Floor(EGloamFirst::SideDelve), ERank::World, 5);
		Put(TEXT("Machine"), LOCTEXT("Machine", "a great machine"), 0.30f, GloamFirsts::Floor(EGloamFirst::Machine), ERank::World, 5);
		Put(TEXT("LockedWing"), LOCTEXT("LockedWing", "a locked wing"), 0.40f, GloamFirsts::Floor(EGloamFirst::LockedWing), ERank::World, 5);
		Put(TEXT("Crossing"), LOCTEXT("Crossing", "a crossing"), 0.f, GloamFirsts::Floor(EGloamFirst::Crossing), ERank::Chain, 6);
		Put(TEXT("War"), LOCTEXT("War", "a war of two powers"), 0.25f, GloamFirsts::Floor(EGloamFirst::Powers), ERank::World, 6);
		Put(TEXT("Trail"), LOCTEXT("Trail", "a trail"), 0.f, GloamFirsts::Floor(EGloamFirst::Trail), ERank::Trail, 6);
		Put(TEXT("Riddle"), LOCTEXT("Riddle", "a riddle"), 0.f, 6, ERank::Riddle, 6);
		Put(TEXT("Turn"), LOCTEXT("Turn", "a turn of the floor"), 0.f, 8, ERank::World, 8);
		Put(TEXT("BossSign"), LOCTEXT("BossSign", "a sign of the boss"), 0.f, 6, ERank::Undertaking, 8);
		Put(TEXT("LentRule"), LOCTEXT("LentRule", "a rule from another land"), 0.20f, 36, ERank::Rule, 12);
		Put(TEXT("Champion"), LOCTEXT("Champion", "a champion's post"), 0.25f, 7, ERank::World, 13);
		Put(TEXT("BrokenHabit"), LOCTEXT("BrokenHabit", "a broken habit"), 0.f, 11, ERank::Rule, 13);
		Put(TEXT("BellRun"), LOCTEXT("BellRun", "a bell run"), 1.f / 7.f, 6, ERank::World, 14);
		Put(TEXT("Artefact"), LOCTEXT("Artefact", "the chance of an artifact"), 0.f, 1, ERank::Trail, 17);      // GloamWonderFate says on which floor; everybody's first is on floor 3
		Put(TEXT("PlaceDoor"), LOCTEXT("PlaceDoor", "the door of a place"), 0.f, 11, ERank::Door, 18);
		Put(TEXT("ChainStep"), LOCTEXT("ChainStep", "a step of a chain"), 0.f, 11, ERank::Chain, 18);
		return R;
	}();
	return List;
}

const GloamFloorMenu::FRow* GloamFloorMenu::Find(FName Id)
{
	return Rows().FindByPredicate([Id](const FRow& Row) { return Row.Id == Id; });
}

void GloamFloorMenu::Open(FName Id) { if (Find(Id)) { GloamFloorMenuLocal::Opened().AddUnique(Id); } }
void GloamFloorMenu::Shut(FName Id) { GloamFloorMenuLocal::Opened().Remove(Id); }
bool GloamFloorMenu::IsOpen(FName Id) { return GloamFloorMenuLocal::Opened().Contains(Id); }

GloamFloorMenu::FMenu GloamFloorMenu::Deal(int32 Floor, int32 Seed, const TArray<FName>& Due)
{
	using namespace GloamFloorMenuLocal;
	FMenu Out;
	TArray<const FRow*> Asking;
	for (const FName& Id : Due)
	{
		const FRow* Row = Find(Id);
		if (Row && IsOpen(Id) && !Asking.Contains(Row)) { Asking.Add(Row); }
		else if (!Id.IsNone()) { Out.Waiting.AddUnique(Id); }     // of a later version, or its part is switched off: not ours to throw away
	}
	// Whoever is due stands before the dice. Among equals the one that asked first, so that what waited longest comes first.
	Asking.StableSort([](const FRow& A, const FRow& B) { return A.Rank < B.Rank; });
	const bool bBoss = Floor % BossEvery == 0;
	for (const FRow* Row : Asking)
	{
		if (bBoss || Floor < Row->FromFloor || Out.Extras.Num() >= MostExtras) { Out.Waiting.AddUnique(Row->Id); }
		else { Out.Extras.Add(Row->Id); }
	}
	if (bBoss) { return Out; }

	Out.bPlain = Coin(Seed, 0u) < PlainShare;
	if (Out.bPlain) { return Out; }
	struct FHit { const FRow* Row; float Order; };
	TArray<FHit> Hits;
	for (const FRow& Row : Rows())
	{
		if (Row.Share <= 0.f || Floor < Row.FromFloor || !IsOpen(Row.Id) || Out.Extras.Contains(Row.Id)) { continue; }
		const uint32 Salt = GloamWays::Hash(Row.Id);
		// The empty floors take a fifth of everything, so the others give a little more and the share comes out right.
		if (Coin(Seed, Salt) < Row.Share / (1.f - PlainShare)) { Hits.Add({ &Row, Coin(Seed, Salt ^ 0x5Eu) }); }
	}
	// More than there is room for: the dice decide, not the order of the list, or its last row would hardly ever come.
	Hits.Sort([](const FHit& A, const FHit& B) { return A.Order < B.Order; });
	for (const FHit& Hit : Hits)
	{
		if (Out.Extras.Num() >= MostExtras) { break; }
		Out.Extras.Add(Hit.Row->Id);
	}
	return Out;
}

#undef LOCTEXT_NAMESPACE
