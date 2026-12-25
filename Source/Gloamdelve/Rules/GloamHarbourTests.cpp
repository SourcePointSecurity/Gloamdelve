// Automation tests of the growing harbour: building, what it gives, its file, and where its places stand.
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Harbour; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Kismet/GameplayStatics.h"
#include "PlatformFeatures.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"
#include "SaveGameSystem.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamHarbourRafts.h"
#include "World/GloamLayout.h"
#include "World/GloamMooring.h"
#include "World/GloamSetPieces.h"

#include <limits>

namespace GloamHarbourTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const TCHAR* const TestSlot = TEXT("GloamTestHarbour");         // never the player's own file

	FGloamHarbourSave Fresh()
	{
		FGloamHarbourSave Out;
		GloamHarbour::Repair(Out);
		return Out;
	}

	FGloamHeroSave Person(int32 Level = 20)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid::NewGuid();
		Data.HeroName = TEXT("Test");
		Data.Level = Level;
		Data.HeroSeed = 5;
		return Data;
	}

	void Fill(FGloamHeroSave& Hero, int32 Count, int32 Filings)
	{
		for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index) { GloamParts::Add(Hero, static_cast<EGloamPart>(Index), Count); }
		Hero.Filings = Filings;
	}

	void Clean()
	{
		TArray<FString> Slots;
		ISaveGameSystem* System = IPlatformFeaturesModule::Get().GetSaveGameSystem();
		if (System) { System->GetSaveGameNames(Slots, 0); }
		for (const FString& Slot : Slots) { if (Slot.StartsWith(TestSlot)) { UGameplayStatics::DeleteGameInSlot(Slot, 0); } }
	}

	UGloamHarbour* Open(UGloamGameInstance* Game)
	{
		UGloamHarbour* Harbour = NewObject<UGloamHarbour>(Game);
		Harbour->UseSlot(TestSlot);
		Harbour->Load();
		return Harbour;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHarbourBuildTest, "Gloamdelve.Harbour.ItIsBuiltBitByBit", GloamHarbourTestsLocal::Flags)
bool FGloamHarbourBuildTest::RunTest(const FString& Parameters)
{
	using namespace GloamHarbourTestsLocal;
	for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index)
	{
		const EGloamPlace Place = static_cast<EGloamPlace>(Index);
		const FString At = GloamHarbour::Name(Place).ToString();
		FGloamHarbourSave Harbour = Fresh();
		FGloamHeroSave Hero = Person();
		TestFalse(At + TEXT(": empty hands build nothing"), GloamHarbour::Give(Hero, Harbour, Place, true));
		for (int32 Rung = 1; Rung <= GloamHarbour::TopStage; ++Rung)
		{
			const GloamHarbour::FCost Cost = GloamHarbour::CostOf(Place, Rung);
			TestTrue(At + TEXT(": every stage asks for more regions and more foes"), Cost.Parts.Num() == Rung * 2 && Cost.Filings > 0);
			TestFalse(At + TEXT(": every stage gives something"), GloamHarbour::Gives(Place, Rung).IsEmpty() || GloamHarbour::StageName(Place, Rung).IsEmpty());
			// In small portions: progress only ever rises, and nothing is taken that is not missing.
			float Before = 0.f;
			TMap<EGloamPart, int32> Paid;
			int32 Trips = 0;
			while (GloamHarbour::Stage(Harbour, Place) < Rung && ++Trips < 60)
			{
				Fill(Hero, 3, 250);
				const TMap<EGloamPart, int32> Had = Hero.Parts;
				if (!GloamHarbour::Give(Hero, Harbour, Place, true)) { AddError(At + TEXT(": something is missing, but nothing was taken")); break; }
				for (const TPair<EGloamPart, int32>& One : Had) { Paid.FindOrAdd(One.Key) += One.Value - GloamParts::Have(Hero, One.Key); }
				const float Share = GloamHarbour::Progress(Harbour, Place);
				if (GloamHarbour::Stage(Harbour, Place) < Rung && Share < Before) { AddError(At + TEXT(": progress went back")); }
				Before = Share;
				Hero.Parts.Reset();
			}
			TestEqual(At + TEXT(": the stage stands"), GloamHarbour::Stage(Harbour, Place), Rung);
			int32 Tokens = 0;
			for (const TPair<EGloamPart, int32>& One : Paid)
			{
				if (GloamParts::GroupOf(One.Key) == GloamParts::EGroup::Boss) { Tokens += One.Value; }
				else if (One.Value != Cost.Parts.FindRef(One.Key)) { AddError(FString::Printf(TEXT("%s stage %d: %d of %s were taken"), *At, Rung, One.Value, *GloamParts::Name(One.Key).ToString())); }
			}
			TestEqual(At + TEXT(": the tokens"), Tokens, Cost.Tokens);
		}
		Fill(Hero, 50, 9999);
		TestFalse(At + TEXT(": a finished place takes nothing"), GloamHarbour::Give(Hero, Harbour, Place, true));
		TestEqual(At + TEXT(": and all is still there"), Hero.Filings, 9999);
	}
	// Without filings only the parts go.
	FGloamHarbourSave Harbour = Fresh();
	FGloamHeroSave Hero = Person();
	Fill(Hero, 50, 5000);
	TestTrue(TEXT("only parts"), GloamHarbour::Give(Hero, Harbour, EGloamPlace::Dock, false) && Hero.Filings == 5000 && GloamHarbour::Stage(Harbour, EGloamPlace::Dock) == 0);
	TestTrue(TEXT("the filings finish it"), GloamHarbour::Give(Hero, Harbour, EGloamPlace::Dock, true) && GloamHarbour::Stage(Harbour, EGloamPlace::Dock) == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHarbourRepairTest, "Gloamdelve.Harbour.AbsurdFilesArePutRight", GloamHarbourTestsLocal::Flags)
bool FGloamHarbourRepairTest::RunTest(const FString& Parameters)
{
	using namespace GloamHarbourTestsLocal;
	FGloamHarbourSave Bad;
	Bad.Stages.Add(EGloamPlace::Garden, 900);
	Bad.Stages.Add(EGloamPlace::Dock, -4);
	Bad.Stages.Add(EGloamPlace::Count, 2);
	Bad.Seen.Add(EGloamPlace::Dock, 3);
	Bad.Given.FindOrAdd(EGloamPlace::Kennel).Filings = -500;
	Bad.Given.FindOrAdd(EGloamPlace::Kennel).Parts.Add(EGloamPart::NacrePearl, 40);
	Bad.Given.FindOrAdd(EGloamPlace::Garden).Filings = 10;
	Bad.Brews = { static_cast<EGloamBrew>(77) };
	Bad.Tokens = { EGloamPart::MeridianEye, EGloamPart::MeridianEye, EGloamPart::KelpCord, static_cast<EGloamPart>(180) };
	Bad.DiveFor = EGloamPart::Quill;
	Bad.Guests.Add(FGuid(), FGloamHarbourGuest());
	GloamHarbour::Repair(Bad);
	TestEqual(TEXT("garden"), GloamHarbour::Stage(Bad, EGloamPlace::Garden), GloamHarbour::TopStage);
	TestEqual(TEXT("dock"), GloamHarbour::Stage(Bad, EGloamPlace::Dock), 0);
	TestEqual(TEXT("nobody saw what is not there"), Bad.Seen.FindRef(EGloamPlace::Dock), 0);
	TestTrue(TEXT("a kennel without debts"), GloamHarbour::Missing(Bad, EGloamPlace::Kennel).Filings == GloamHarbour::CostOf(EGloamPlace::Kennel, 1).Filings);
	TestTrue(TEXT("two pots that hold something"), Bad.Brews.Num() == GloamHarbour::Pots && Bad.Brews[0] < EGloamBrew::Count);
	TestEqual(TEXT("each token once"), Bad.Tokens.Num(), 1);
	TestTrue(TEXT("a dive is for a region"), Bad.DiveFor == EGloamPart::None);
	const FString Once = FString::Printf(TEXT("%d %d %d"), Bad.Stages.Num(), Bad.Given.Num(), Bad.Tokens.Num());
	GloamHarbour::Repair(Bad);
	TestEqual(TEXT("putting right twice changes nothing"), FString::Printf(TEXT("%d %d %d"), Bad.Stages.Num(), Bad.Given.Num(), Bad.Tokens.Num()), Once);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHarbourGiftsTest, "Gloamdelve.Harbour.WhatItGives", GloamHarbourTestsLocal::Flags)
bool FGloamHarbourGiftsTest::RunTest(const FString& Parameters)
{
	using namespace GloamHarbourTestsLocal;
	FGloamHarbourSave Harbour = Fresh();
	FGloamHeroSave Hero = Person(45);
	Hero.CurrentFloor = 12;
	Hero.DeepestFloor = 12;
	const auto Set = [&Harbour](EGloamPlace Place, int32 Rung) { Harbour.Stages.Add(Place, Rung); };

	TestTrue(TEXT("nothing at first"), GloamHarbour::TonicsMore(Hero, Harbour) == 0 && GloamHarbour::BrewsLeft(Hero, Harbour) == 0 && !GloamHarbour::AnimalsCome(Harbour)
		&& !GloamHarbour::GullBrings(Harbour) && GloamHarbour::RoadsOffered(Harbour) == 3 && GloamHarbour::Lasting(Hero, Harbour).Num() == 0 && GloamHarbour::NextBrew(Hero, Harbour) == EGloamBrew::Count);
	Set(EGloamPlace::Garden, 1);
	TestTrue(TEXT("one brew, and no salt"), GloamHarbour::BrewsLeft(Hero, Harbour) == 1 && !GloamHarbour::MayBrew(Harbour, EGloamBrew::Salt));
	Set(EGloamPlace::Garden, 3);
	TestTrue(TEXT("two brews, salt, one tonic more"), GloamHarbour::BrewsLeft(Hero, Harbour) == 2 && GloamHarbour::MayBrew(Harbour, EGloamBrew::Salt) && GloamHarbour::TonicsMore(Hero, Harbour) == 1);
	FGloamHarbourGuest& Guest = Harbour.Guests.FindOrAdd(Hero.Id);
	Guest.Stretch = GloamHarbour::StretchOf(Hero);
	Guest.Drunk = 2;
	TestEqual(TEXT("drunk"), GloamHarbour::BrewsLeft(Hero, Harbour), 0);
	Hero.CurrentFloor = 16;
	TestEqual(TEXT("a new stretch fills the pots"), GloamHarbour::BrewsLeft(Hero, Harbour), 2);
	Hero.CurrentFloor = 12;

	TestFalse(TEXT("no stop yet"), GloamHarbour::BellStops(Hero, Harbour, 3));
	Set(EGloamPlace::Dock, 1);
	TestTrue(TEXT("the third floors of stretches that are done"), GloamHarbour::BellStops(Hero, Harbour, 3) && GloamHarbour::BellStops(Hero, Harbour, 8)
		&& !GloamHarbour::BellStops(Hero, Harbour, 13) && !GloamHarbour::BellStops(Hero, Harbour, 4) && !GloamHarbour::BellStops(Hero, Harbour, -2));
	Set(EGloamPlace::Dock, 3);
	TestEqual(TEXT("four roads"), GloamHarbour::RoadsOffered(Harbour), 4);
	Set(EGloamPlace::Kennel, 3);
	TestTrue(TEXT("animals and the gull"), GloamHarbour::AnimalsCome(Harbour) && GloamHarbour::GullBrings(Harbour) && GloamHarbour::AnimalLiking(Harbour) > 1.4f);
	Set(EGloamPlace::Museum, 1);
	TestTrue(TEXT("pages of places are doubled"), GloamHarbour::PlacePages(Harbour) > 1.9f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHarbourCapTest, "Gloamdelve.Harbour.LastingBonusesHaveACap", GloamHarbourTestsLocal::Flags)
bool FGloamHarbourCapTest::RunTest(const FString& Parameters)
{
	using namespace GloamHarbourTestsLocal;
	GloamHarbour::FSum Huge;
	Huge.Damage = Huge.Health = Huge.Luck = Huge.Speed = Huge.Armour = 9.f;
	Huge.Gauge = 500.f;
	const GloamHarbour::FSum Held = GloamHarbour::Capped(Huge);
	TestTrue(TEXT("held down"), Held.Damage <= GloamHarbour::MostDamage && Held.Health <= GloamHarbour::MostHealth && Held.Luck <= GloamHarbour::MostLuck
		&& Held.Speed <= GloamHarbour::MostSpeed && Held.Armour <= GloamHarbour::MostArmour && Held.Gauge <= GloamHarbour::MostGauge);
	Huge.Damage = -1.f;
	Huge.Health = std::numeric_limits<float>::quiet_NaN();
	TestTrue(TEXT("never below nothing"), GloamHarbour::Capped(Huge).Damage == 0.f && GloamHarbour::Capped(Huge).Health == 0.f);

	// Six cases are six in a hundred more health, on the sheet and not only on paper.
	FGloamHarbourSave Harbour = Fresh();
	Harbour.Stages.Add(EGloamPlace::Museum, 2);
	for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
	{
		if (GloamParts::GroupOf(static_cast<EGloamPart>(Index)) == GloamParts::EGroup::Boss) { Harbour.Tokens.Add(static_cast<EGloamPart>(Index)); }
	}
	const FGloamHeroSave Hero = Person(50);
	const float Bare = GloamRules::BuildSheet(Hero, {}).MaxHealth;
	const float With = GloamRules::BuildSheet(Hero, GloamHarbour::Lasting(Hero, Harbour)).MaxHealth;
	const float Wanted = FMath::Min(0.01f * Harbour.Tokens.Num(), GloamHarbour::MostHealth);
	TestTrue(FString::Printf(TEXT("health %.1f becomes %.1f"), Bare, With), FMath::Abs(With / FMath::Max(1.f, Bare) - 1.f - Wanted) < 0.005f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHarbourFileTest, "Gloamdelve.Harbour.TheFile", GloamHarbourTestsLocal::Flags)
bool FGloamHarbourFileTest::RunTest(const FString& Parameters)
{
	using namespace GloamHarbourTestsLocal;
	AddExpectedMessage(TEXT("could not be read"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	Clean();
	UGloamGameInstance* Game = NewObject<UGloamGameInstance>(GEngine);
	if (!TestTrue(TEXT("hero"), Game->CreateHero(TEXT("Harbor Test")))) { return false; }
	UGloamHero* Hero = Game->GetHero();
	const FGuid Who = Hero->Data().Id;
	Hero->Change([](FGloamHeroSave& Data) { Fill(Data, 200, 20000); return true; });
	UGloamHarbour* Harbour = Open(Game);
	TestTrue(TEXT("empty at first"), Harbour->Stage(EGloamPlace::Museum) == 0 && Harbour->IsUsable() && !Harbour->WasUnreadable());
	TestFalse(TEXT("nobody gives nothing"), Harbour->Give(nullptr, EGloamPlace::Museum, true));
	for (int32 Rung = 1; Rung <= GloamHarbour::TopStage; ++Rung) { TestTrue(TEXT("given"), Harbour->Give(Hero, EGloamPlace::Museum, true)); }
	TestEqual(TEXT("the museum stands"), Harbour->Stage(EGloamPlace::Museum), GloamHarbour::TopStage);
	TestTrue(TEXT("a token"), Harbour->ShowToken(Hero, EGloamPart::BloomHeart) && !Harbour->ShowToken(Hero, EGloamPart::BloomHeart) && !Harbour->ShowToken(Hero, EGloamPart::KelpCord));

	// One Storied thing, in the museum or in the pack and never in both.
	FRandomStream Rng(42);
	FGloamItem Item;
	for (int32 Try = 0; Try < 200 && Item.Power == EGloamPower::None; ++Try) { Item = GloamRules::RollItem(Rng, 30, EGloamRarity::Storied); }
	Hero->AddItem(Item);
	const auto CellOf = [Hero, &Item]() { return Hero->Data().Pack.IndexOfByPredicate([&Item](const FGloamItem& One) { return One.IsValid() && One.Id == Item.Id; }); };
	TestTrue(TEXT("it hangs"), Harbour->Hang(Hero, CellOf()) && Harbour->Holds(Item.Id) && CellOf() == INDEX_NONE);

	Game->ListHeroes();                          // waits for what is on its way
	Harbour->Load();
	TestTrue(TEXT("round trip"), Harbour->Stage(EGloamPlace::Museum) == 3 && Harbour->Holds(Item.Id) && Harbour->Data().Tokens.Contains(EGloamPart::BloomHeart));

	// A damaged file: the backup steps in, and the damaged one is kept.
	TestTrue(TEXT("a second save"), Harbour->Save(true));
	TArray<uint8> Junk;
	Junk.Init(0x5A, 400);
	UGameplayStatics::SaveDataToSlot(Junk, TestSlot, 0);
	Harbour->Load();
	TestTrue(TEXT("from the backup"), Harbour->Stage(EGloamPlace::Museum) == 3 && Harbour->Holds(Item.Id) && Harbour->IsUsable());
	UGameplayStatics::SaveDataToSlot(Junk, TestSlot, 0);
	UGameplayStatics::SaveDataToSlot(Junk, FString(TestSlot) + TEXT("_bak"), 0);
	Harbour->Load();
	TestTrue(TEXT("both damaged: a new one that works"), Harbour->Stage(EGloamPlace::Museum) == 0 && Harbour->WasUnreadable() && Harbour->IsUsable());
	TArray<uint8> Still;
	TestTrue(TEXT("loading writes nothing"), UGameplayStatics::LoadDataFromSlot(Still, TestSlot, 0) && Still == Junk);
	TestTrue(TEXT("it can be written"), Harbour->Change([](FGloamHarbourSave& Data) { Data.Stages.Add(EGloamPlace::Garden, 1); return true; }) && Harbour->Save(true));
	TArray<FString> Slots;
	if (ISaveGameSystem* System = IPlatformFeaturesModule::Get().GetSaveGameSystem()) { System->GetSaveGameNames(Slots, 0); }
	int32 Kept = 0;
	for (const FString& Slot : Slots)
	{
		TArray<uint8> Bytes;
		if (Slot.StartsWith(TestSlot) && Slot.Contains(TEXT("_kept_")) && UGameplayStatics::LoadDataFromSlot(Bytes, Slot, 0)) { Kept += Bytes == Junk ? 1 : 0; }
	}
	TestTrue(TEXT("the damaged files were kept"), Kept >= 2);

	// The gull only remembers the best, and only with a roost.
	FGloamItem Dull = GloamRules::RollItem(Rng, 10, EGloamRarity::Plain);
	Harbour->NoteLeft(Dull);
	TestFalse(TEXT("no roost, no gull"), Harbour->TakeFound().IsValid());
	Harbour->Change([](FGloamHarbourSave& Data) { Data.Stages.Add(EGloamPlace::Kennel, 3); return true; });
	const FGloamItem Fine = GloamRules::RollItem(Rng, 10, EGloamRarity::Gilded);
	Harbour->NoteLeft(Dull);
	Harbour->NoteLeft(Fine);
	Harbour->NoteLeft(Dull);
	TestTrue(TEXT("the best one, once"), Harbour->TakeFound().Id == Fine.Id && !Harbour->TakeFound().IsValid());

	Harbour->Flush(true);
	Game->DeleteHero(Who);
	Clean();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHarbourPlacesTest, "Gloamdelve.Harbour.EveryPlaceIsInReach", GloamHarbourTestsLocal::Flags)
bool FGloamHarbourPlacesTest::RunTest(const FString& Parameters)
{
	const FGloamLayout Layout = GloamLayouts::MakeMooring();
	FGloamFloorInfo Info;
	Info.Floor = 1;
	Info.Style = Layout.Style;
	Info.Width = Layout.Width;
	Info.Height = Layout.Height;
	Info.Cells = Layout.Cells;
	Info.Start = Layout.Start;
	Info.Exit = Layout.Exit;
	FGloamFlowGrid Grid;
	Grid.Load(Info);
	FGloamSetPlan Plan;
	GloamMooring::Plan(Info, Plan);
	TSet<FIntPoint> Taken = { Layout.Start, Layout.Exit };
	TSet<FIntPoint> KeepOpen;
	FRandomStream Dice(1);
	GloamSetPieces::FScene Scene{ Layout, Info, EGloamBiome::DrownedHalls, Dice, Grid, Taken, KeepOpen };
	for (const FGloamSetThing& One : Plan.Things)
	{
		if (One.bSolid && Info.IsOpen(Info.WorldToCell(One.At))) { GloamSetPieces::Claim(Scene, One.Size, One.At, One.Yaw); }
	}
	const FVector Board = GloamHarbourRafts::BoardAt();
	TestTrue(TEXT("The noticeboard has room"), Grid.IsFree(Board, 60.f));
	Grid.AddDisc(Board, 80.f);
	Grid.FlowFrom(Layout.Start);
	TestTrue(TEXT("The raft is whole with the noticeboard"), Grid.IsWhole(Layout.Start));

	const auto CanStandNear = [&](const FVector& At, double Hand)
	{
		for (int32 Index = 0; Index < 48; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * (Index % 16) / 16.0;
			const FVector Stand = At + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * (Hand * (Index / 16 + 1) / 3.0);
			if (Grid.IsFree(Stand, 34.f) && Grid.StepsAt(Info.WorldToCell(Stand)) != MAX_int32) { return true; }
		}
		return false;
	};
	TestTrue(TEXT("The noticeboard can be read"), CanStandNear(Board, 220.0));
	for (int32 Index = 0; Index < GloamCount<EGloamPlace>(); ++Index)
	{
		const EGloamPlace Place = static_cast<EGloamPlace>(Index);
		const FVector At = GloamHarbourRafts::UseAt(Place);
		const FString Name = GloamHarbour::Name(Place).ToString();
		TestTrue(Name + TEXT(" can be used from inside"), CanStandNear(At, 210.0));
		TestTrue(Name + TEXT(" lies where it is used"), FVector::Dist2D(GloamHarbourRafts::PlaceAt(Place).GetLocation(), At) < 620.0);
		TestFalse(Name + TEXT(" floats beside the deck, not on it"), Info.IsOpen(Info.WorldToCell(GloamHarbourRafts::PlaceAt(Place).GetLocation())));
		for (int32 Other = 0; Other < Index; ++Other)
		{
			const FVector There = GloamHarbourRafts::PlaceAt(static_cast<EGloamPlace>(Other)).GetLocation();
			TestTrue(Name + TEXT(" keeps its distance"), FVector::Dist2D(There, GloamHarbourRafts::PlaceAt(Place).GetLocation()) > 700.0);
		}
		TSet<FString> Lines;
		for (int32 Rung = 1; Rung <= GloamHarbour::TopStage; ++Rung) { Lines.Add(GloamHarbourRafts::LineFor(Place, Rung).ToString()); }
		TestTrue(Name + TEXT(" is talked about, each time in other words"), Lines.Num() == GloamHarbour::TopStage && !Lines.Contains(FString()));
	}
	return true;
}

#endif
