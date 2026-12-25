// Tests of the floor behind the hero: files in memory only, no game, no world. What the hand puts back on a real floor is
// tested by playing, see Join/r5-save.md.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamGameInstance.h"
#include "GloamRules.h"
#include "Rules/GloamSaveDisk.h"
#include "Rules/GloamFloorSave.h"
#include "UObject/Package.h"

namespace GloamFloorSaveTestLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FGuid Me(11, 22, 33, 44);

	TArray<uint8> HeroFile(int32 Level)
	{
		UGloamSave* Object = NewObject<UGloamSave>(GetTransientPackage());
		Object->Version = GloamConst::SaveVersion;
		Object->Hero.Id = Me;
		Object->Hero.HeroName = TEXT("Halfway");
		Object->Hero.Level = Level;
		Object->Hero.CurrentFloor = 23;
		return GloamSaveLocal::Pack(Object);
	}

	std::vector<uint8> Floor(int32 Number, uint32 World = GloamFloorSave::WorldNumber, uint8 Tries = 0)
	{
		GloamFloorCodec::FHead Head;
		Head.World = World;
		GloamFloorSave::Sign(Head, Me);
		Head.Floor = Number;
		Head.Seen = 50;
		Head.Tries = Tries;
		GloamFloorCodec::FWriter Out;
		Out.Reset();
		Out.List("Floor");
		Out.Row();
		Out.Word("Biome", GloamFloorSave::Word(EGloamBiome::Maw));
		std::vector<uint8> Bytes;
		Out.Finish(Head, Bytes);
		return Bytes;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFloorSaveFileTest, "Gloamdelve.World.FloorSave.File", GloamFloorSaveTestLocal::Flags)
bool FGloamFloorSaveFileTest::RunTest(const FString& Parameters)
{
	using namespace GloamFloorSaveTestLocal;
	const TArray<uint8> Plain = HeroFile(17);
	TestTrue(TEXT("a hero without a floor"), GloamFloorSave::Take(Plain, Me).empty() && !GloamFloorSave::Glance(Plain).bWaits);

	TArray<uint8> File = Plain;
	const std::vector<uint8> First = Floor(23);
	TestTrue(TEXT("a floor behind him"), GloamFloorSave::Attach(File, First));
	TestTrue(TEXT("the file is whole"), GloamSaveLocal::IsWhole(File));
	const UGloamSave* Read = GloamSaveLocal::Unpack<UGloamSave>(File);
	TestTrue(TEXT("the hero loads as if nothing stood behind him"), Read && Read->Hero.Level == 17 && Read->Hero.HeroName == TEXT("Halfway"));
	TestTrue(TEXT("the floor is the same"), GloamFloorSave::Take(File, Me) == First);
	TestTrue(TEXT("but not for another hero"), GloamFloorSave::Take(File, FGuid(5, 6, 7, 8)).empty());
	const GloamFloorSave::FGlance Look = GloamFloorSave::Glance(File);
	TestTrue(TEXT("the title page knows of it"), Look.bWaits && Look.Floor == 23 && Look.Seen == 50);

	const int32 Long = File.Num();
	TestTrue(TEXT("a second one takes the place of the first"), GloamFloorSave::Attach(File, Floor(23)) && File.Num() == Long);
	TestTrue(TEXT("a floor of another world is not promised"), GloamFloorSave::Attach(File, Floor(23, GloamFloorSave::WorldNumber + 1)) && !GloamFloorSave::Glance(File).bWaits);
	TestTrue(TEXT("nor one that failed twice"), GloamFloorSave::Attach(File, Floor(23, GloamFloorSave::WorldNumber, 2)) && !GloamFloorSave::Glance(File).bWaits);

	const TArray<uint8> Before = File;
	TestFalse(TEXT("rubbish is not attached"), GloamFloorSave::Attach(File, std::vector<uint8>(300, 7)));
	TestTrue(TEXT("and the file stays as it was"), File == Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFloorSaveThingsTest, "Gloamdelve.World.FloorSave.Things", GloamFloorSaveTestLocal::Flags)
bool FGloamFloorSaveThingsTest::RunTest(const FString& Parameters)
{
	using namespace GloamFloorSaveTestLocal;
	// Every item the rules make has to come back with every field.
	FRandomStream Dice(4711);
	for (int32 Index = 0; Index < 200; ++Index)
	{
		const FGloamItem Item = GloamRules::RollItem(Dice, 1 + Index, static_cast<EGloamRarity>(Index % GloamCount<EGloamRarity>()));
		TArray<uint8> Bytes;
		GloamFloorSave::WriteItem(Item, Bytes);
		GloamFloorCodec::FHead Head;
		GloamFloorCodec::FWriter Out;
		Out.Reset();
		Out.List("Loot");
		Out.Row();
		Out.Blob("Item", Bytes.GetData(), static_cast<size_t>(Bytes.Num()));
		std::vector<uint8> Piece;
		GloamFloorCodec::FReader In;
		FGloamItem Back;
		if (!Out.Finish(Head, Piece) || In.Open(Piece.data(), Piece.size()) != GloamFloorCodec::EFound::Good || !GloamFloorSave::ReadItem(In.Row("Loot", 0), "Item", Back))
		{
			AddError(FString::Printf(TEXT("item %d did not come back"), Index));
			return false;
		}
		if (!FGloamItem::StaticStruct()->CompareScriptStruct(&Item, &Back, 0)) { AddError(FString::Printf(TEXT("item %d is another one now"), Index)); return false; }
	}

	EGloamSpell Skill = EGloamSpell::None;
	TestTrue(TEXT("a skill by its word"), GloamFloorSave::Value(GloamFloorSave::Word(EGloamSpell::BarbRain), Skill) && Skill == EGloamSpell::BarbRain);
	TestFalse(TEXT("a word of a later game"), GloamFloorSave::Value("SomethingNew", Skill));
	TestTrue(TEXT("changes nothing"), Skill == EGloamSpell::BarbRain);
	return true;
}

#endif
