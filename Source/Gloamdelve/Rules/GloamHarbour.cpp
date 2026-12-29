// The growing harbour: what each place costs, what it gives, and the file it is kept in. See GloamHarbour.h.
#include "GloamHarbour.h"
#include "Rules/GloamChoices.h"
#include "Rules/GloamLife.h"

#include "Async/Async.h"
#include "GloamChart.h"
#include "GloamCabin.h"
#include "GloamErrands.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamParts.h"
#include "GloamRules.h"
#include "GloamSaveDisk.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "Rules/GloamFish.h"
#include "Rules/GloamAshore.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamLedger.h"
#include "UObject/Package.h"
#include "World/GloamDailyDive.h"

#define LOCTEXT_NAMESPACE "GloamHarbour"

namespace GloamHarbourLocal
{
	struct FPlaceRow
	{
		EGloamPlace Place;
		EGloamPart Regions[3];
		EGloamPart Foes[3];
	};

	// Stage 1 asks for the first of each three, stage 2 for the first two, stage 3 for all of them.
	const FPlaceRow PlaceRows[] =
	{
		{ EGloamPlace::Garden, { EGloamPart::KelpCord, EGloamPart::ReefSplinter, EGloamPart::PumpFrost },       { EGloamPart::MothWax, EGloamPart::ShellPlate, EGloamPart::EelNerve } },
		{ EGloamPlace::Kennel, { EGloamPart::HallBrass, EGloamPart::KelpCord, EGloamPart::BoilerSlag },         { EGloamPart::BoarTusk, EGloamPart::Quill, EGloamPart::ShellPlate } },
		{ EGloamPlace::Dock,   { EGloamPart::HallBrass, EGloamPart::BoilerSlag, EGloamPart::KelpCord },         { EGloamPart::ToothedWheel, EGloamPart::EelNerve, EGloamPart::BoarTusk } },
		{ EGloamPlace::Museum, { EGloamPart::ArchiveVellum, EGloamPart::VaultSilver, EGloamPart::ReefSplinter }, { EGloamPart::Quill, EGloamPart::ToothedWheel, EGloamPart::MothWax } },
	};
	static_assert(UE_ARRAY_COUNT(PlaceRows) == static_cast<int32>(EGloamPlace::Count), "one row for every place");

	const FPlaceRow* PlaceRow(EGloamPlace Place)
	{
		for (const FPlaceRow& Row : PlaceRows) { if (Row.Place == Place) { return &Row; } }
		return nullptr;
	}

	constexpr int32 MostGuests = 300;
	constexpr int32 MostHeard = 200;
	constexpr int32 TopCount = 100000000;

	bool IsToken(EGloamPart Part) { return GloamParts::GroupOf(Part) == GloamParts::EGroup::Boss; }

	bool OwnsPower(const FGloamHeroSave& Hero, EGloamPower Power)
	{
		for (const FGloamItem& Item : Hero.Pack) { if (Item.IsValid() && Item.Power == Power) { return true; } }
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { if (Pair.Value.IsValid() && Pair.Value.Power == Power) { return true; } }
		return false;
	}

	bool HasKeepsake(const FGloamHeroSave& Hero, EGloamCompanion Who)
	{
		const FGloamCompanionState* Found = Hero.Companions.Find(Who);
		return Found && Found->bKeepsake;
	}

	// What hangs under the dome while the hero with this id plays.
	struct FHungNote
	{
		FGuid HeroId;
		EGloamPower Power = EGloamPower::None;
	};
	FHungNote HungNote;

	EGloamPower HungFor(const FGloamHeroSave& Hero)
	{
		return HungNote.Power != EGloamPower::None && Hero.Id == HungNote.HeroId && Hero.Level >= GloamHarbour::HangLevel && !OwnsPower(Hero, HungNote.Power)
			? HungNote.Power : EGloamPower::None;
	}

	bool SameLines(const TArray<FGloamAffix>& A, const TArray<FGloamAffix>& B)
	{
		if (A.Num() != B.Num()) { return false; }
		for (int32 Index = 0; Index < A.Num(); ++Index)
		{
			if (A[Index].Stat != B[Index].Stat || !FMath::IsNearlyEqual(A[Index].Value, B[Index].Value, 0.0005f)) { return false; }
		}
		return true;
	}
}

// ---------------------------------------------------------------- Building

int32 GloamHarbour::Stage(const FGloamHarbourSave& Harbour, EGloamPlace Place)
{
	const int32* Found = Harbour.Stages.Find(Place);
	return Found ? FMath::Clamp(*Found, 0, TopStage) : 0;
}

GloamHarbour::FCost GloamHarbour::CostOf(EGloamPlace Place, int32 Step)
{
	FCost Cost;
	const GloamHarbourLocal::FPlaceRow* Row = GloamHarbourLocal::PlaceRow(Place);
	if (!Row || Step < 1 || Step > TopStage) { return Cost; }
	constexpr int32 Filings[] = { 300, 1200, 4000 };
	constexpr int32 PerRegion[] = { 12, 20, 30 };
	constexpr int32 PerFoe[] = { 6, 10, 15 };
	constexpr int32 PerToken[] = { 0, 1, 3 };
	Cost.Filings = Filings[Step - 1];
	Cost.Tokens = PerToken[Step - 1];
	for (int32 Index = 0; Index < Step; ++Index)
	{
		Cost.Parts.Add(Row->Regions[Index], PerRegion[Step - 1]);
		Cost.Parts.Add(Row->Foes[Index], PerFoe[Step - 1]);
	}
	return Cost;
}

GloamHarbour::FCost GloamHarbour::Missing(const FGloamHarbourSave& Harbour, EGloamPlace Place)
{
	FCost Left = CostOf(Place, Stage(Harbour, Place) + 1);
	const FGloamGiven* Given = Harbour.Given.Find(Place);
	if (!Given) { return Left; }
	Left.Filings = FMath::Max(0, Left.Filings - Given->Filings);
	for (const TPair<EGloamPart, int32>& One : Given->Parts)
	{
		if (GloamHarbourLocal::IsToken(One.Key))
		{
			if (One.Value > 0) { Left.Tokens = FMath::Max(0, Left.Tokens - 1); }
		}
		else if (int32* Need = Left.Parts.Find(One.Key)) { *Need -= One.Value; }
	}
	for (auto It = Left.Parts.CreateIterator(); It; ++It) { if (It->Value <= 0) { It.RemoveCurrent(); } }
	return Left;
}

float GloamHarbour::Progress(const FGloamHarbourSave& Harbour, EGloamPlace Place)
{
	const FCost Whole = CostOf(Place, Stage(Harbour, Place) + 1);
	if (Whole.IsNothing()) { return 1.f; }
	const FCost Left = Missing(Harbour, Place);
	// Every kind weighs the same, whether it is counted in hundreds or in ones.
	float Sum = 1.f - static_cast<float>(Left.Filings) / FMath::Max(1, Whole.Filings);
	int32 Kinds = 1;
	for (const TPair<EGloamPart, int32>& One : Whole.Parts)
	{
		Sum += 1.f - static_cast<float>(Left.Parts.FindRef(One.Key)) / FMath::Max(1, One.Value);
		++Kinds;
	}
	if (Whole.Tokens > 0) { Sum += 1.f - static_cast<float>(Left.Tokens) / Whole.Tokens; ++Kinds; }
	return FMath::Clamp(Sum / Kinds, 0.f, 1.f);
}

GloamHarbour::FCost GloamHarbour::WouldGive(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour, EGloamPlace Place, bool bFilings)
{
	const FCost Left = Missing(Harbour, Place);
	FCost Now;
	Now.Filings = bFilings ? FMath::Clamp(Hero.Filings, 0, Left.Filings) : 0;
	for (const TPair<EGloamPart, int32>& One : Left.Parts)
	{
		if (const int32 Count = FMath::Min(One.Value, GloamParts::Have(Hero, One.Key)); Count > 0) { Now.Parts.Add(One.Key, Count); }
	}
	// Tokens: one of each kind counts. The ones there are most of go first, so that rare ones stay for the museum.
	TArray<EGloamPart> Tokens;
	const FGloamGiven* Given = Harbour.Given.Find(Place);
	for (int32 Index = 1; Index < static_cast<int32>(EGloamPart::Count); ++Index)
	{
		const EGloamPart Part = static_cast<EGloamPart>(Index);
		if (GloamHarbourLocal::IsToken(Part) && GloamParts::Have(Hero, Part) > 0 && !(Given && Given->Parts.FindRef(Part) > 0)) { Tokens.Add(Part); }
	}
	Tokens.StableSort([&Hero](EGloamPart A, EGloamPart B) { return GloamParts::Have(Hero, A) > GloamParts::Have(Hero, B); });
	for (int32 Index = 0; Index < FMath::Min(Left.Tokens, Tokens.Num()); ++Index)
	{
		Now.Parts.Add(Tokens[Index], 1);
		++Now.Tokens;
	}
	return Now;
}

bool GloamHarbour::Give(FGloamHeroSave& Hero, FGloamHarbourSave& Harbour, EGloamPlace Place, bool bFilings)
{
	const FCost Now = WouldGive(Hero, Harbour, Place, bFilings);
	if (Now.IsNothing() || !GloamParts::Pay(Hero, Now.Parts)) { return false; }
	Hero.Filings -= Now.Filings;
	FGloamGiven& Given = Harbour.Given.FindOrAdd(Place);
	Given.Filings += Now.Filings;
	for (const TPair<EGloamPart, int32>& One : Now.Parts) { Given.Parts.FindOrAdd(One.Key) += One.Value; }
	if (Missing(Harbour, Place).IsNothing())
	{
		Harbour.Stages.Add(Place, Stage(Harbour, Place) + 1);
		Harbour.Given.Remove(Place);
	}
	return true;
}

bool GloamHarbour::HasGateCrown(const FGloamHarbourSave& Harbour)
{
	// Derive the unlock even on returning saves. Duplicates and unrelated parts never stand in.
	if (Stage(Harbour, EGloamPlace::Museum) < 2 || Harbour.Tokens.Num() < GloamCabin::TrophyCount) { return false; }
	for (int32 I = 1; I < GloamCount<EGloamPart>(); ++I)
	{
		const EGloamPart Token = static_cast<EGloamPart>(I);
		if (GloamHarbourLocal::IsToken(Token) && !Harbour.Tokens.Contains(Token)) { return false; }
	}
	return true;
}

bool GloamHarbour::ToggleGateCrown(FGloamHarbourSave& Harbour)
{
	if (!HasGateCrown(Harbour)) { return false; }
	Harbour.bHideGateCrown = !Harbour.bHideGateCrown;
	return true;
}

void GloamHarbour::Repair(FGloamHarbourSave& Harbour)
{
	for (auto It = Harbour.Stages.CreateIterator(); It; ++It)
	{
		if (It->Key >= EGloamPlace::Count) { It.RemoveCurrent(); }
		else { It->Value = FMath::Clamp(It->Value, 0, TopStage); }
	}
	for (auto It = Harbour.Seen.CreateIterator(); It; ++It)
	{
		if (It->Key >= EGloamPlace::Count) { It.RemoveCurrent(); }
		else { It->Value = FMath::Clamp(It->Value, 0, Stage(Harbour, It->Key)); }
	}
	for (auto It = Harbour.Given.CreateIterator(); It; ++It)
	{
		const FCost Cost = It->Key < EGloamPlace::Count ? CostOf(It->Key, Stage(Harbour, It->Key) + 1) : FCost();
		if (Cost.IsNothing()) { It.RemoveCurrent(); continue; }
		It->Value.Filings = FMath::Clamp(It->Value.Filings, 0, Cost.Filings);
		int32 Tokens = 0;
		for (auto Part = It->Value.Parts.CreateIterator(); Part; ++Part)
		{
			const bool bToken = GloamHarbourLocal::IsToken(Part->Key);
			const int32 Most = bToken ? (Tokens < Cost.Tokens ? 1 : 0) : Cost.Parts.FindRef(Part->Key);
			Part->Value = FMath::Clamp(Part->Value, 0, Most);
			if (Part->Value <= 0) { Part.RemoveCurrent(); }
			else if (bToken) { ++Tokens; }
		}
	}
	// A file that was changed by hand could have everything given and still wait for the last gift.
	for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index)
	{
		const EGloamPlace Place = static_cast<EGloamPlace>(Index);
		if (Stage(Harbour, Place) < TopStage && Missing(Harbour, Place).IsNothing())
		{
			Harbour.Stages.Add(Place, Stage(Harbour, Place) + 1);
			Harbour.Given.Remove(Place);
		}
	}

	constexpr EGloamBrew Usual[Pots] = { EGloamBrew::Red, EGloamBrew::Blue };
	while (Harbour.Brews.Num() < Pots) { Harbour.Brews.Add(Usual[Harbour.Brews.Num()]); }
	Harbour.Brews.SetNum(Pots);
	for (EGloamBrew& Brew : Harbour.Brews) { if (Brew >= EGloamBrew::Count || !MayBrew(Harbour, Brew)) { Brew = EGloamBrew::Red; } }

	TArray<EGloamPart> Shown;
	for (const EGloamPart Token : Harbour.Tokens) { if (GloamHarbourLocal::IsToken(Token)) { Shown.AddUnique(Token); } }
	Harbour.Tokens = MoveTemp(Shown);
	if (GloamParts::GroupOf(Harbour.DiveFor) != GloamParts::EGroup::Region) { Harbour.DiveFor = EGloamPart::None; }
	GloamFieldBook::Repair(Harbour);
	GloamChoices::RepairPile(Harbour.Crossings);
	GloamAshore::Repair(Harbour.Ashore);
	GloamFish::RepairWall(Harbour.Fish);

	for (auto It = Harbour.Guests.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid() || Harbour.Guests.Num() > GloamHarbourLocal::MostGuests) { It.RemoveCurrent(); continue; }
		It->Value.Stretch = FMath::Clamp(It->Value.Stretch, 0, GloamHarbourLocal::TopCount);
		It->Value.Drunk = FMath::Clamp(It->Value.Drunk, 0, Pots + 1);
		It->Value.KillsAtDive = FMath::Clamp(It->Value.KillsAtDive, 0, GloamHarbourLocal::TopCount);
		It->Value.Dives = FMath::Clamp(It->Value.Dives, 0, GloamHarbourLocal::TopCount);
	}
	TArray<FName> Heard;
	for (const FName& Line : Harbour.HeardLines) { if (!Line.IsNone() && Heard.Num() < GloamHarbourLocal::MostHeard) { Heard.AddUnique(Line); } }
	Harbour.HeardLines = MoveTemp(Heard);
	for (auto It = Harbour.Pages.CreateIterator(); It; ++It)
	{
		if (It->Key.IsNone()) { It.RemoveCurrent(); continue; }
		It->Value.Step = FMath::Clamp(It->Value.Step, 0, 3);
		It->Value.Count = FMath::Clamp(It->Value.Count, 0, GloamHarbourLocal::TopCount);
		It->Value.Second = FMath::Clamp(It->Value.Second, 0, GloamHarbourLocal::TopCount);
	}
}

void GloamHarbour::Repair(FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour)
{
	if (!Harbour.Hangs.IsValid() || !Harbour.Hangs.Id.IsValid()) { return; }
	const auto Settle = [&Harbour](FGloamItem& Item)
	{
		if (!Item.IsValid() || Item.Id != Harbour.Hangs.Id) { return; }
		UE_LOG(LogGloam, Warning, TEXT("'%s' hangs in the museum, so the hero does not have it."), *Item.Name);
		Item.Clear();
	};
	for (FGloamItem& Item : Hero.Pack) { Settle(Item); }
	for (TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { Settle(Pair.Value); }
	for (TPair<EGloamCompanion, FGloamCompanionState>& Pair : Hero.Companions) { for (FGloamItem& Item : Pair.Value.Gear) { Settle(Item); } }
}

// ---------------------------------------------------------------- What the places give

int32 GloamHarbour::StretchOf(const FGloamHeroSave& Hero)
{
	return (FMath::Max(1, Hero.CurrentFloor) - 1) / GloamConst::BossEvery + 1;
}

int32 GloamHarbour::TonicsMore(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour)
{
	return (Stage(Harbour, EGloamPlace::Garden) >= 3 ? 1 : 0) + GloamErrands::MoreTonics(Hero) + GloamLife::MoreTonics(Hero);
}

int32 GloamHarbour::BrewsAStretch(const FGloamHarbourSave& Harbour)
{
	return FMath::Min(Stage(Harbour, EGloamPlace::Garden), Pots);
}

int32 GloamHarbour::BrewsLeft(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour)
{
	const FGloamHarbourGuest* Guest = Harbour.Guests.Find(Hero.Id);
	const int32 Drunk = Guest && Guest->Stretch == StretchOf(Hero) ? Guest->Drunk : 0;
	return FMath::Clamp(BrewsAStretch(Harbour) + GloamHome::MoreBrews(Hero) - Drunk, 0, Pots + 1);
}

EGloamBrew GloamHarbour::NextBrew(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour)
{
	const int32 Left = BrewsLeft(Hero, Harbour);
	const int32 Pot = BrewsAStretch(Harbour) + GloamHome::MoreBrews(Hero) - Left;
	if (Left <= 0) { return EGloamBrew::Count; }
	const EGloamBrew Wanted = Harbour.Brews.IsValidIndex(Pot) ? Harbour.Brews[Pot] : EGloamBrew::Red;
	return MayBrew(Harbour, Wanted) ? Wanted : EGloamBrew::Red;
}

bool GloamHarbour::MayBrew(const FGloamHarbourSave& Harbour, EGloamBrew Brew)
{
	return Brew < EGloamBrew::Count && (Brew != EGloamBrew::Salt || Stage(Harbour, EGloamPlace::Garden) >= 2);
}

bool GloamHarbour::AnimalsCome(const FGloamHarbourSave& Harbour) { return Stage(Harbour, EGloamPlace::Kennel) >= 1; }
float GloamHarbour::AnimalLiking(const FGloamHarbourSave& Harbour) { return Stage(Harbour, EGloamPlace::Kennel) >= 2 ? 1.5f : 1.f; }
bool GloamHarbour::GullBrings(const FGloamHarbourSave& Harbour) { return Stage(Harbour, EGloamPlace::Kennel) >= 3; }
int32 GloamHarbour::RoadsOffered(const FGloamHarbourSave& Harbour) { return Stage(Harbour, EGloamPlace::Dock) >= 3 ? 4 : 3; }
float GloamHarbour::PlacePages(const FGloamHarbourSave& Harbour) { return Stage(Harbour, EGloamPlace::Museum) >= 1 ? 2.f : 1.f; }

bool GloamHarbour::BellStops(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour, int32 Floor)
{
	// Walked: the boss at the end of that stretch lies behind the hero.
	return Stage(Harbour, EGloamPlace::Dock) >= 1 && Floor > 0 && Floor % GloamConst::BossEvery == 3 && Hero.DeepestFloor > Floor + 2;
}

EGloamPower GloamHarbour::HungPower(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour)
{
	const EGloamPower Power = Stage(Harbour, EGloamPlace::Museum) >= 3 && Harbour.Hangs.IsValid() ? Harbour.Hangs.Power : EGloamPower::None;
	return Power != EGloamPower::None && Power < EGloamPower::Count && Hero.Level >= HangLevel && !GloamHarbourLocal::OwnsPower(Hero, Power) ? Power : EGloamPower::None;
}

void GloamHarbour::NoteHung(const FGuid& HeroId, const FGloamHarbourSave* Harbour)
{
	using namespace GloamHarbourLocal;
	HungNote = FHungNote();
	if (Harbour && Stage(*Harbour, EGloamPlace::Museum) >= TopStage && Harbour->Hangs.IsValid() && Harbour->Hangs.Power < EGloamPower::Count)
	{
		HungNote.HeroId = HeroId;
		HungNote.Power = Harbour->Hangs.Power;
	}
}

FGloamPowerMask GloamHarbour::HungBits(const FGloamHeroSave& Hero)
{
	const EGloamPower Power = GloamHarbourLocal::HungFor(Hero);
	FGloamPowerMask Result;
	Result.Add(Power);
	return Result;
}

float GloamHarbour::HungPowerShare(const FGloamHeroSave& Hero, EGloamPower Power)
{
	return Power != EGloamPower::None && GloamHarbourLocal::HungFor(Hero) == Power ? HungShare : 0.f;
}

TArray<EGloamPart> GloamHarbour::DiveChoices(const FGloamHeroSave& Hero)
{
	TArray<EGloamPart> Out;
	const int32 Deepest = Hero.DeepestFloor + GloamErrands::DiveAhead(Hero) * GloamConst::BossEvery;
	// Every region has come round after a hundred floors, so nobody has to look at a thousand.
	for (int32 Floor = 1; Floor <= FMath::Min(Deepest, 100); Floor += GloamConst::BossEvery)
	{
		const EGloamPart Part = GloamParts::OfRegion(GloamChart::BiomeAt(Hero, Floor));
		if (Part != EGloamPart::None) { Out.AddUnique(Part); }
	}
	return Out;
}

FText GloamHarbour::CatName(int32 Which)
{
	return Which % 2 == 0 ? LOCTEXT("CatOne", "Thimble") : LOCTEXT("CatTwo", "Soot");
}

// ---------------------------------------------------------------- Lasting bonuses

GloamHarbour::FSum GloamHarbour::Uncapped(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour, EGloamBiome Here)
{
	FSum All;
	// The museum's cases.
	if (Stage(Harbour, EGloamPlace::Museum) >= 2) { All.Health += 0.01f * Harbour.Tokens.Num(); }
	// What errands left behind. The Luck of a road belongs to the chart, which knows the road.
	GloamErrands::Lasting(Hero, All.Damage, All.Health);
	// Keepsakes of the friends that are a plain number. The others are played by the companions themselves.
	if (GloamHarbourLocal::HasKeepsake(Hero, EGloamCompanion::Biscuit)) { All.Speed += 0.04f; }
	if (GloamHarbourLocal::HasKeepsake(Hero, EGloamCompanion::OldNan)) { All.Armour += 0.06f; }
	// Full pages of the field book: the region the hero stands in, and the animals of the harbour.
	All.Luck += GloamFieldBook::LuckIn(Harbour, Here);
	All.Gauge += GloamFieldBook::GaugeMore(Harbour);
	All.Luck += GloamFish::LuckOf(Harbour.Fish);
	return All;
}

GloamHarbour::FSum GloamHarbour::Capped(const FSum& All)
{
	const auto Held = [](float Value, float Most) { return FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.f, Most) : 0.f; };
	FSum Out;
	Out.Damage = Held(All.Damage, MostDamage);
	Out.Health = Held(All.Health, MostHealth);
	Out.Luck = Held(All.Luck, MostLuck);
	Out.Speed = Held(All.Speed, MostSpeed);
	Out.Armour = Held(All.Armour, MostArmour);
	Out.Gauge = Held(All.Gauge, MostGauge);
	return Out;
}

TArray<FGloamAffix> GloamHarbour::Lasting(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour)
{
	return Lasting(Hero, Harbour, EGloamBiome::Count);
}

// A share of health means a share of what the hero has without it, and the sheet knows only points, so the points are worked out here.
TArray<FGloamAffix> GloamHarbour::Lasting(const FGloamHeroSave& Hero, const FGloamHarbourSave& Harbour, EGloamBiome Here)
{
	FSum Sum = Capped(Uncapped(Hero, Harbour, Here));
	GloamLedger::FLedger Ledger;
	Ledger.Enter(GloamLedger::ESource::Shared, Sum.Damage, Sum.Health);
	// Each later round enters its line here and nowhere else.
	const GloamLedger::FLine All = Ledger.Sum();
	Sum.Damage = All.Damage;
	Sum.Health = All.Health;
	TArray<FGloamAffix> Lines;
	const auto Put = [&Lines](EGloamStat Stat, float Value)
	{
		if (Value <= 0.f) { return; }
		FGloamAffix& Line = Lines.AddDefaulted_GetRef();
		Line.Stat = Stat;
		Line.Value = Value;
	};
	if (Sum.Health > 0.f || Sum.Damage > 0.f || Sum.Armour > 0.f)
	{
		const FGloamSheet Bare = GloamRules::BuildSheet(Hero, {});
		if (Sum.Health > 0.f)
		{
			FGloamAffix Probe;
			Probe.Stat = EGloamStat::Health;
			Probe.Value = 100.f;
			const float PerPoint = (GloamRules::BuildSheet(Hero, { Probe }).MaxHealth - Bare.MaxHealth) / Probe.Value;     // masteries raise every point
			Put(EGloamStat::Health, Bare.MaxHealth * Sum.Health / FMath::Max(PerPoint, 0.1f));
		}
		if (Sum.Damage > 0.f)
		{
			// Added to the share that Insight and lines already give. The weakest element decides, so none gets more than the share.
			float Least = Bare.ElementScale[0];
			for (const float Scale : Bare.ElementScale) { Least = FMath::Min(Least, Scale); }
			Put(EGloamStat::SpellPower, Sum.Damage * Least);
		}
		Put(EGloamStat::Armour, Sum.Armour * FMath::Max(0.f, Bare.Totals[GloamIndex(EGloamStat::Armour)]));
	}
	Put(EGloamStat::Luck, Sum.Luck);
	Put(EGloamStat::MoveSpeed, Sum.Speed);
	Put(EGloamStat::Mana, Sum.Gauge);
	return Lines;
}

// ---------------------------------------------------------------- Words

FText GloamHarbour::Name(EGloamPlace Place)
{
	switch (Place)
	{
	case EGloamPlace::Garden: return LOCTEXT("Garden", "The Garden");
	case EGloamPlace::Kennel: return LOCTEXT("Kennel", "The Kennel");
	case EGloamPlace::Dock:   return LOCTEXT("Dock", "The Dock");
	case EGloamPlace::Museum: return LOCTEXT("Museum", "The Museum");
	default:                  return FText();
	}
}

FText GloamHarbour::StageName(EGloamPlace Place, int32 Step)
{
	static const FText Names[4][TopStage] =
	{
		{ LOCTEXT("Garden1", "Three pots"), LOCTEXT("Garden2", "The glass roof"), LOCTEXT("Garden3", "The lamp tree") },
		{ LOCTEXT("Kennel1", "Straw and a gate"), LOCTEXT("Kennel2", "The run"), LOCTEXT("Kennel3", "The gull roost") },
		{ LOCTEXT("Dock1", "A second boat"), LOCTEXT("Dock2", "Tobit's crane"), LOCTEXT("Dock3", "The mast light") },
		{ LOCTEXT("Museum1", "One dry room"), LOCTEXT("Museum2", "The cases"), LOCTEXT("Museum3", "The dome") },
	};
	return Place < EGloamPlace::Count && Step >= 1 && Step <= TopStage ? Names[static_cast<int32>(Place)][Step - 1] : LOCTEXT("NothingYet", "Nothing yet but water");
}

FText GloamHarbour::Gives(EGloamPlace Place, int32 Step)
{
	static const FText Lines[4][TopStage] =
	{
		{
			LOCTEXT("GiveGarden1", "One free brew on every stretch, drunk before your tonics. Choose Red, Blue or Still."),
			LOCTEXT("GiveGarden2", "Two free brews on every stretch, and Salt can be brewed."),
			LOCTEXT("GiveGarden3", "You carry four tonics instead of three."),
		},
		{
			LOCTEXT("GiveKennel1", "Animals can come along as companions. The harbor's cats get their names."),
			LOCTEXT("GiveKennel2", "Animals grow fond of you half as fast again."),
			LOCTEXT("GiveKennel3", "A gull brings the best thing you left lying on your last floor."),
		},
		{
			LOCTEXT("GiveDock1", "The bell also goes to the third floor of every stretch you have finished."),
			LOCTEXT("GiveDock2", "Tobit dives while you are away: 2 to 5 parts of a region you choose, each time you come back from a fight."),
			LOCTEXT("GiveDock3", "The chart offers four roads instead of three."),
		},
		{
			LOCTEXT("GiveMuseum1", "The pages of the field book hang here. What full pages of places give is doubled."),
			LOCTEXT("GiveMuseum2", "Each different token adds 1% health, up to the shared 10% cap. Show all 96 for the Crown of the Last Light."),
			LOCTEXT("GiveMuseum3", "One Storied thing can hang here. From level 40 its power works at half strength for every hero who has none like it."),
		},
	};
	return Place < EGloamPlace::Count && Step >= 1 && Step <= TopStage ? Lines[static_cast<int32>(Place)][Step - 1] : FText();
}

FText GloamHarbour::BrewName(EGloamBrew Brew)
{
	switch (Brew)
	{
	case EGloamBrew::Red:   return LOCTEXT("BrewRed", "Red");
	case EGloamBrew::Blue:  return LOCTEXT("BrewBlue", "Blue");
	case EGloamBrew::Still: return LOCTEXT("BrewStill", "Still");
	case EGloamBrew::Salt:  return LOCTEXT("BrewSalt", "Salt");
	default:                return FText();
	}
}

FText GloamHarbour::BrewBlurb(EGloamBrew Brew)
{
	switch (Brew)
	{
	case EGloamBrew::Red:   return LOCTEXT("BlurbRed", "Heals half of your health over 6 seconds, a tenth more than a tonic.");
	case EGloamBrew::Blue:  return LOCTEXT("BlurbBlue", "Gives 40 of your gauge at once and heals a fifth. Can be drunk at full health.");
	case EGloamBrew::Still: return LOCTEXT("BlurbStill", "Heals like a tonic, and nothing can harm you for 1 second.");
	case EGloamBrew::Salt:  return LOCTEXT("BlurbSalt", "Heals like a tonic, and your next reaction is twice as strong.");
	default:                return FText();
	}
}

FLinearColor GloamHarbour::BrewColour(EGloamBrew Brew)
{
	switch (Brew)
	{
	case EGloamBrew::Red:   return FLinearColor(1.f, 0.22f, 0.14f);
	case EGloamBrew::Blue:  return FLinearColor(0.20f, 0.45f, 1.f);
	case EGloamBrew::Still: return FLinearColor(0.45f, 1.f, 0.75f);
	case EGloamBrew::Salt:  return FLinearColor(0.92f, 0.94f, 1.f);
	default:                return FLinearColor::White;
	}
}

// ---------------------------------------------------------------- The live harbour and its file

UGloamHarbour* UGloamHarbour::Get(const UObject* WorldContext)
{
	const UGloamGameInstance* Owner = UGloamGameInstance::Get(WorldContext);
	return Owner ? Owner->GetHarbour() : nullptr;
}

int32 UGloamHarbour::MostTonics(const UObject* WorldContext)
{
	if (const int32 Lent = UGloamDailyDive::TonicLimit(WorldContext); Lent >= 0) { return Lent; }       // a daily dive with one tonic
	const UGloamHarbour* Harbour = Get(WorldContext);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(WorldContext);
	return GloamConst::MaxTonics + (Harbour && Hero ? GloamHarbour::TonicsMore(Hero->Data(), Harbour->Data()) : 0);
}

UGloamGameInstance* UGloamHarbour::Game() const
{
	return GetTypedOuter<UGloamGameInstance>();
}

void UGloamHarbour::Load()
{
	FTSTicker::RemoveTicker(Timer);
	Timer.Reset();
	Now = FGloamHarbourSave();
	Found.Clear();
	LastLines.Reset();
	bDirty = bUnreadable = bWasUnreadable = bRefused = bPlayAlong = false;

	UGloamGameInstance* Owner = Game();
	if (!Owner)
	{
		GloamHarbour::Repair(Now);
		return;
	}
	Owner->Disk().Finish();
	const FString Backup = Slot + GloamSaveLocal::BackupEnd;
	TArray<uint8> Bytes;
	const UGloamHarbourFile* File = GloamSaveLocal::Read<UGloamHarbourFile>(Slot, &Bytes);
	if (!File)
	{
		bUnreadable = UGameplayStatics::DoesSaveGameExist(Slot, 0);
		File = GloamSaveLocal::Read<UGloamHarbourFile>(Backup, &Bytes);
		bWasUnreadable = !File && (bUnreadable || UGameplayStatics::DoesSaveGameExist(Backup, 0));
		bUnreadable |= bWasUnreadable;
	}
	Owner->Disk().SetGood(Slot, MoveTemp(Bytes));
	if (File)
	{
		Now = File->Harbour;
		if (Now.Hangs.IsValid() && !GloamRulesInner::RepairItem(Now.Hangs))
		{
			// Something this version does not know. The file is copied before it is written again, so nothing is thrown away.
			UE_LOG(LogGloam, Warning, TEXT("Something unknown hangs in the museum, '%s'."), *Now.Hangs.Base.ToString());
			Now.Hangs.Clear();
			bUnreadable = true;
		}
	}
	GloamHarbour::Repair(Now);
	if (bUnreadable)
	{
		UE_LOG(LogGloam, Warning, TEXT("The harbor file could not be read in full. The old file will be kept under another name."));
	}
}

bool UGloamHarbour::SetAside()
{
	const FString Stamp = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
	for (const FString& Which : { Slot, Slot + GloamSaveLocal::BackupEnd })
	{
		if (!UGameplayStatics::DoesSaveGameExist(Which, 0)) { continue; }
		TArray<uint8> Bytes;
		const bool bRead = UGameplayStatics::LoadDataFromSlot(Bytes, Which, 0);
		if (!bRead || (Bytes.Num() > 0 && !GloamSaveLocal::PutSlot(Which + TEXT("_kept_") + Stamp, Bytes)))
		{
			bRefused = true;                 // it cannot even be copied, so nothing may be written over it
			UE_LOG(LogGloam, Error, TEXT("The harbor file %s could not be copied. The harbor stays as it is until the game is started again."), *Which);
			return false;
		}
	}
	bUnreadable = false;
	return true;
}

bool UGloamHarbour::Save(bool bBlocking)
{
	FTSTicker::RemoveTicker(Timer);
	Timer.Reset();
	UGloamGameInstance* Owner = Game();
	if (!Owner || bRefused) { return false; }
	bDirty = false;
	if (bPlayAlong) { return true; }
	if (bUnreadable && !SetAside()) { return false; }
	UGloamHarbourFile* File = NewObject<UGloamHarbourFile>(GetTransientPackage());
	File->Version = GloamConst::SaveVersion;
	File->Harbour = Now;
	UE::Tasks::TTask<bool> Task = Owner->Disk().Write(Slot, Slot + GloamSaveLocal::BackupEnd, GloamSaveLocal::Pack(File),
		[WeakOwner = TWeakObjectPtr<UGloamGameInstance>(Owner)]()
		{
			AsyncTask(ENamedThreads::GameThread, [WeakOwner]()
			{
				if (UGloamGameInstance* Still = WeakOwner.Get()) { Still->NoteSaveFailed(); }
			});
		});
	return bBlocking ? Task.GetResult() : true;
}

void UGloamHarbour::Touch(bool bAtOnce)
{
	const UGloamGameInstance* Owner = Game();
	bPlayAlong |= Owner && Owner->bTemporaryHero;    // a hero that is never saved must not build for the others
	bDirty = true;
	if (bAtOnce) { Save(false); }
	else if (Owner && !Timer.IsValid())
	{
		Timer = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
		{
			Timer.Reset();
			Save(false);
			return false;
		}), 2.f);
	}
}

bool UGloamHarbour::Change(TFunctionRef<bool(FGloamHarbourSave&)> Edit)
{
	if (!Edit(Now)) { return false; }
	Touch(false);
	RefreshLasting();
	OnChanged.Broadcast();
	return true;
}

bool UGloamHarbour::MayTouch(const UGloamHero* Hero) const
{
	const UGloamGameInstance* Owner = Game();
	return Owner && Hero && Owner->GetHero() == Hero && !bRefused;
}

bool UGloamHarbour::WriteHero() const
{
	UGloamGameInstance* Owner = Game();
	return bPlayAlong || (Owner && Owner->WriteHero(true));
}

bool UGloamHarbour::Give(UGloamHero* Hero, EGloamPlace Place, bool bFilings)
{
	if (!MayTouch(Hero)) { return false; }
	const FGloamHarbourSave Before = Now;
	const int32 HadFilings = Hero->Data().Filings;
	const TMap<EGloamPart, int32> HadParts = Hero->Data().Parts;
	FGloamHeroSave After = Hero->Data();
	if (!GloamHarbour::Give(After, Now, Place, bFilings)) { return false; }
	bPlayAlong |= Game()->bTemporaryHero;
	if (!Save(true))
	{
		Now = Before;
		return false;
	}
	Hero->Change([&After](FGloamHeroSave& Data)
	{
		Data.Filings = After.Filings;
		Data.Parts = After.Parts;
		return true;
	});
	if (!WriteHero())
	{
		// The hero's file still has everything, so the harbour gives it back.
		Now = Before;
		Save(false);
		Hero->Change([&](FGloamHeroSave& Data)
		{
			Data.Filings = HadFilings;
			Data.Parts = HadParts;
			return true;
		});
		return false;
	}
	RefreshLasting();
	OnChanged.Broadcast();
	const int32 NowAt = Stage(Place);
	if (NowAt > GloamHarbour::Stage(Before, Place)) { OnStage.Broadcast(Place, NowAt); }
	return true;
}

bool UGloamHarbour::ShowToken(UGloamHero* Hero, EGloamPart Token)
{
	if (!MayTouch(Hero) || Stage(EGloamPlace::Museum) < 2 || !GloamHarbourLocal::IsToken(Token) || Now.Tokens.Contains(Token) || GloamParts::Have(Hero->Data(), Token) < 1)
	{
		return false;
	}
	bPlayAlong |= Game()->bTemporaryHero;
	Now.Tokens.Add(Token);
	if (!Save(true))
	{
		Now.Tokens.Remove(Token);
		return false;
	}
	Hero->Change([Token](FGloamHeroSave& Data) { GloamParts::Add(Data, Token, -1); return true; });
	if (!WriteHero())
	{
		Now.Tokens.Remove(Token);
		Save(false);
		Hero->Change([Token](FGloamHeroSave& Data) { GloamParts::Add(Data, Token, 1); return true; });
		return false;
	}
	RefreshLasting();
	OnChanged.Broadcast();
	return true;
}

// The harbour is written first when it takes and last when it gives, so a cut leaves the thing in both files and never in none.
// Repair then says that the museum has it.
bool UGloamHarbour::Hang(UGloamHero* Hero, int32 PackIndex)
{
	if (!MayTouch(Hero) || Stage(EGloamPlace::Museum) < GloamHarbour::TopStage || !Hero->Data().Pack.IsValidIndex(PackIndex)) { return false; }
	const FGloamItem Item = Hero->Data().Pack[PackIndex];
	if (!Item.IsValid() || Item.bLocked || Item.Rarity != EGloamRarity::Storied || Item.Power == EGloamPower::None) { return false; }
	if (Now.Hangs.IsValid() && !TakeDown(Hero)) { return false; }
	bPlayAlong |= Game()->bTemporaryHero;
	Now.Hangs = Item;
	Now.Hangs.bSeen = true;
	if (!Save(true))
	{
		Now.Hangs.Clear();
		return false;
	}
	Hero->TakeFromPack(PackIndex);
	if (!WriteHero())
	{
		Now.Hangs.Clear();
		Save(false);
		Hero->AddItem(Item);
		return false;
	}
	RefreshLasting();
	OnChanged.Broadcast();
	return true;
}

bool UGloamHarbour::TakeDown(UGloamHero* Hero)
{
	if (!MayTouch(Hero) || !Now.Hangs.IsValid() || Hero->FreeCells() <= 0) { return false; }
	bPlayAlong |= Game()->bTemporaryHero;
	const FGloamItem Item = Now.Hangs;
	if (!Hero->AddItem(Item)) { return false; }
	if (!WriteHero())
	{
		const int32 Cell = Hero->Data().Pack.IndexOfByPredicate([&Item](const FGloamItem& One) { return One.IsValid() && One.Id == Item.Id; });
		if (Cell != INDEX_NONE) { Hero->TakeFromPack(Cell); }
		return false;
	}
	Now.Hangs.Clear();
	Save(true);
	RefreshLasting();
	OnChanged.Broadcast();
	return true;
}

void UGloamHarbour::NoteLeft(const FGloamItem& Item)
{
	if (!Item.IsValid() || !GloamHarbour::GullBrings(Now)) { return; }
	const bool bBetter = !Found.IsValid() || GloamRarityRank(Item.Rarity) > GloamRarityRank(Found.Rarity)
		|| (Item.Rarity == Found.Rarity && Item.ItemLevel > Found.ItemLevel);
	if (bBetter) { Found = Item; }
}

FGloamItem UGloamHarbour::TakeFound()
{
	const FGloamItem Item = Found;
	Found.Clear();
	return Item;
}

// ---------------------------------------------------------------- With the hero

void UGloamHarbour::HeroCame(UGloamHero* Hero)
{
	Watched = Hero;
	LastLines.Reset();
	Found.Clear();
	if (!Hero) { return; }
	Hero->OnChanged.AddUObject(this, &UGloamHarbour::HeroChanged);
	RefreshLasting();
}

void UGloamHarbour::HeroWent()
{
	if (UGloamHero* Hero = Watched.Get()) { Hero->OnChanged.RemoveAll(this); }
	Watched.Reset();
	GloamHarbour::NoteHung(FGuid(), nullptr);
	LastLines.Reset();
	Found.Clear();
	if (bPlayAlong)
	{
		Load();
		OnChanged.Broadcast();
	}
	else { Flush(false); }
}

void UGloamHarbour::HeroChanged()
{
	if (!bRefreshing) { RefreshLasting(); }
}

void UGloamHarbour::RefreshLasting()
{
	UGloamHero* Hero = Watched.Get();
	if (!Hero || bRefreshing) { return; }
	TGuardValue<bool> Guard(bRefreshing, true);
	const FGloamPowerMask HungBefore = GloamHarbour::HungBits(Hero->Data());
	GloamHarbour::NoteHung(Hero->Data().Id, &Now);
	const bool bHungMoved = GloamHarbour::HungBits(Hero->Data()) != HungBefore;

	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const bool bBelow = Mode && Mode->IsFloorReady() && !Mode->GetFloorInfo().IsMooring();
	TArray<FGloamAffix> Lines = GloamHarbour::Lasting(Hero->Data(), Now, bBelow ? Mode->GetFloorInfo().Biome : EGloamBiome::Count);
	if (!bHungMoved && GloamHarbourLocal::SameLines(Lines, LastLines)) { return; }
	LastLines = MoveTemp(Lines);
	Hero->SetLasting(LastLines);
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamHarbourLocal
{
	EGloamPlace PlaceOf(const FString& Word)
	{
		for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index)
		{
			if (StaticEnum<EGloamPlace>()->GetNameStringByValue(Index).Equals(Word, ESearchCase::IgnoreCase)) { return static_cast<EGloamPlace>(Index); }
		}
		return EGloamPlace::Count;
	}

	void ShowHarbour(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHarbour* Harbour = UGloamHarbour::Get(World);
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Harbour) { return; }
		for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index)
		{
			const EGloamPlace Place = static_cast<EGloamPlace>(Index);
			const GloamHarbour::FCost Left = GloamHarbour::Missing(Harbour->Data(), Place);
			FString Line = FString::Printf(TEXT("HARBOR %s: stage %d, %.0f%% of the next. Missing %d filings, %d tokens"), *GloamHarbour::Name(Place).ToString(),
				Harbour->Stage(Place), 100.f * GloamHarbour::Progress(Harbour->Data(), Place), Left.Filings, Left.Tokens);
			for (const TPair<EGloamPart, int32>& One : Left.Parts) { Line += FString::Printf(TEXT(", %d %s"), One.Value, *GloamParts::Name(One.Key).ToString()); }
			UE_LOG(LogGloam, Display, TEXT("%s"), *Line);
		}
		if (!Hero) { return; }
		FString Bag;
		for (const TPair<EGloamPart, int32>& One : Hero->Data().Parts) { Bag += FString::Printf(TEXT(" %s %d"), *GloamParts::Name(One.Key).ToString(), One.Value); }
		UE_LOG(LogGloam, Display, TEXT("HARBOR bag:%s"), Bag.IsEmpty() ? TEXT(" empty") : *Bag);
		UE_LOG(LogGloam, Display, TEXT("HARBOR gives: %d brews left, next %s, %d tonics, %d tokens shown, hangs '%s'"), GloamHarbour::BrewsLeft(Hero->Data(), Harbour->Data()),
			*GloamHarbour::BrewName(GloamHarbour::NextBrew(Hero->Data(), Harbour->Data())).ToString(), UGloamHarbour::MostTonics(World), Harbour->Data().Tokens.Num(), *Harbour->Data().Hangs.Name);
		for (const FGloamAffix& Line : GloamHarbour::Lasting(Hero->Data(), Harbour->Data()))
		{
			UE_LOG(LogGloam, Display, TEXT("HARBOR lasting: %s %+.3f"), *StaticEnum<EGloamStat>()->GetNameStringByValue(static_cast<int64>(Line.Stat)), Line.Value);
		}
	}

	void SetStage(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHarbour* Harbour = UGloamHarbour::Get(World);
		if (!Harbour || Args.Num() < 2) { UE_LOG(LogGloam, Display, TEXT("Gloam.Harbour.Stage <Garden|Kennel|Dock|Museum|all> <0..3> [seen]")); return; }
		const EGloamPlace Only = PlaceOf(Args[0]);
		const int32 To = FMath::Clamp(FCString::Atoi(*Args[1]), 0, GloamHarbour::TopStage);
		const bool bSeen = Args.Num() > 2;
		Harbour->Change([&](FGloamHarbourSave& Data)
		{
			for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index)
			{
				const EGloamPlace Place = static_cast<EGloamPlace>(Index);
				if (Only != EGloamPlace::Count && Only != Place) { continue; }
				Data.Stages.Add(Place, To);
				Data.Given.Remove(Place);
				Data.Seen.Add(Place, bSeen ? To : FMath::Max(0, To - 1));
			}
			GloamHarbour::Repair(Data);
			return true;
		});
	}

	void FillBag(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { return; }
		const int32 Count = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 50;
		Hero->Change([Count](FGloamHeroSave& Data)
		{
			for (int32 Index = 1; Index < static_cast<int32>(EGloamPart::Count); ++Index) { GloamParts::Add(Data, static_cast<EGloamPart>(Index), Count); }
			return true;
		});
	}

	void GiveNow(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHarbour* Harbour = UGloamHarbour::Get(World);
		const EGloamPlace Place = Args.Num() > 0 ? PlaceOf(Args[0]) : EGloamPlace::Garden;
		const bool bDone = Harbour && Place != EGloamPlace::Count && Harbour->Give(UGloamGameInstance::HeroOf(World), Place, true);
		UE_LOG(LogGloam, Display, TEXT("HARBOR %s, stage %d"), bDone ? TEXT("given") : TEXT("nothing to give"), Harbour && Place != EGloamPlace::Count ? Harbour->Stage(Place) : 0);
	}

	void SetBrew(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHarbour* Harbour = UGloamHarbour::Get(World);
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Harbour || !Hero) { return; }
		const int64 Brew = Args.Num() > 0 ? StaticEnum<EGloamBrew>()->GetValueByNameString(Args[0]) : 0;
		if (Brew < 0 || Brew >= static_cast<int64>(EGloamBrew::Count)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Harbour.Brew <Red|Blue|Still|Salt>")); return; }
		Harbour->Change([&](FGloamHarbourSave& Data)
		{
			Data.Stages.Add(EGloamPlace::Garden, FMath::Max(GloamHarbour::Stage(Data, EGloamPlace::Garden), 2));
			for (EGloamBrew& Pot : Data.Brews) { Pot = static_cast<EGloamBrew>(Brew); }
			Data.Guests.Remove(Hero->Data().Id);
			return true;
		});
	}

	void ShowTokens(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHarbour* Harbour = UGloamHarbour::Get(World);
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		int32 Shown = 0;
		for (int32 Index = 1; Harbour && Hero && Index < static_cast<int32>(EGloamPart::Count); ++Index) { Shown += Harbour->ShowToken(Hero, static_cast<EGloamPart>(Index)) ? 1 : 0; }
		UE_LOG(LogGloam, Display, TEXT("HARBOR %d tokens put into their cases"), Shown);
	}

	void HangFirst(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHarbour* Harbour = UGloamHarbour::Get(World);
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Harbour || !Hero) { return; }
		const int32 Cell = Hero->Data().Pack.IndexOfByPredicate([](const FGloamItem& Item) { return Item.IsValid() && Item.Rarity == EGloamRarity::Storied && Item.Power != EGloamPower::None; });
		const bool bDone = Cell != INDEX_NONE ? Harbour->Hang(Hero, Cell) : Harbour->TakeDown(Hero);
		UE_LOG(LogGloam, Display, TEXT("HARBOR %s: hangs '%s'"), bDone ? TEXT("done") : TEXT("not possible"), *Harbour->Data().Hangs.Name);
	}

	FAutoConsoleCommandWithWorldAndArgs ShowCommand(TEXT("Gloam.Harbour.Show"), TEXT("Stages, what is missing, the bag and all lasting bonuses, in the log."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShowHarbour));
	FAutoConsoleCommandWithWorldAndArgs StageCommand(TEXT("Gloam.Harbour.Stage"), TEXT("Gloam.Harbour.Stage <Garden|Kennel|Dock|Museum|all> <0..3> [seen]: sets a stage. Without 'seen' the scene plays."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetStage));
	FAutoConsoleCommandWithWorldAndArgs FillCommand(TEXT("Gloam.Parts.Fill"), TEXT("Gloam.Parts.Fill [count]: so many of every part."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FillBag));
	FAutoConsoleCommandWithWorldAndArgs GiveCommand(TEXT("Gloam.Harbour.Give"), TEXT("Gloam.Harbour.Give <place>: gives all the hero has of what is missing."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GiveNow));
	FAutoConsoleCommandWithWorldAndArgs BrewCommand(TEXT("Gloam.Harbour.Brew"), TEXT("Gloam.Harbour.Brew <Red|Blue|Still|Salt>: both pots hold it and are full. Drink with the tonic button."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetBrew));
	FAutoConsoleCommandWithWorldAndArgs TokensCommand(TEXT("Gloam.Harbour.Tokens"), TEXT("Puts every boss token the hero has into its case."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShowTokens));
	FAutoConsoleCommandWithWorldAndArgs HangCommand(TEXT("Gloam.Harbour.Hang"), TEXT("Hangs the first Storied thing of the pack in the museum, or takes down what hangs there."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&HangFirst));
}
#endif

#undef LOCTEXT_NAMESPACE
