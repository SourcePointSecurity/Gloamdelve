// Regression for the enum widths that changed between 1.0 and 2.0.
// Synthesizes only the old type tags, not an entire historical build.
// All bytes stay in memory. No real saves or game directories are read.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamSaveDisk.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/Package.h"

namespace GloamLegacyWidthLocal
{
	// UE's tagged archive stores enum values by name. In this fixture the
	// only 16-bit properties are EGloamSpell and EGloamPower. Emit the byte
	// type for those two leaves while UE calculates all parent sizes itself.
	struct FByteTags final : FObjectAndNameAsStringProxyArchive
	{
		explicit FByteTags(FArchive& Destination) : FObjectAndNameAsStringProxyArchive(Destination, false) {}
		using FObjectAndNameAsStringProxyArchive::operator<<;
		int32 Skills = 0;
		int32 Powers = 0;
		enum class EType : uint8 { Other, Skill, Power } Pending = EType::Other;

		virtual FArchive& operator<<(FName& Value) override
		{
			if (Value == FName(TEXT("EGloamSpell"))) { Pending = EType::Skill; }
			else if (Value == FName(TEXT("EGloamPower"))) { Pending = EType::Power; }
			else if (Value == FName(TEXT("UInt16Property")) && Pending != EType::Other)
			{
				if (Pending == EType::Skill) { ++Skills; }
				else { ++Powers; }
				Pending = EType::Other;
				FName Narrow(TEXT("ByteProperty"));
				return FNameAsStringProxyArchive::operator<<(Narrow);
			}
			return FNameAsStringProxyArchive::operator<<(Value);
		}
	};

	bool Write(UGloamSave& Source, TArray<uint8>& Bytes)
	{
		TArray<uint8> Body;
		if (!UGameplayStatics::SaveGameToMemory(&Source, Body)) { return false; }
		const int64 Header = UGameplayStatics::StripSaveGameHeader(Body).Tell();
		if (Header <= 0 || Header >= Body.Num()) { return false; }
		Body.SetNum(static_cast<int32>(Header));
		{
			FMemoryWriter Writer(Body, true, true);
			FByteTags Legacy(Writer);
			Source.Serialize(Legacy);
			// Refuse to pass if either kind was accidentally written as 2.0.
			if (Writer.IsError() || Legacy.IsError() || Legacy.Skills < 2 || Legacy.Powers < 1) { return false; }
		}
		Bytes.Reset();
		GloamSaveLocal::PutNumber(Bytes, GloamSaveLocal::Mark);
		GloamSaveLocal::PutNumber(Bytes, static_cast<uint32>(Body.Num()));
		GloamSaveLocal::PutNumber(Bytes, FCrc::MemCrc32(Body.GetData(), Body.Num()));
		Bytes.Append(Body);
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLegacyWidthTest, "Gloamdelve.Rules.LegacyWidths",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamLegacyWidthTest::RunTest(const FString& Parameters)
{
	using S = EGloamSpell;
	using P = EGloamPower;
	static_assert(sizeof(S) == 2 && sizeof(P) == 2);
	static_assert(static_cast<int32>(S::GreatOrrery) == 40 && static_cast<int32>(P::PocketOrbit) == 50);
	UGloamSave* Old = NewObject<UGloamSave>(GetTransientPackage());
	Old->Version = 1;
	FGloamHeroSave& Data = Old->Hero;
	Data.Id = FGuid(0x1ACED6, 1, 2, 3);
	Data.HeroName = TEXT("Proof");
	Data.Level = 36;
	Data.Filings = 777;
	Data.CurrentFloor = 9;
	Data.DeepestFloor = 11;
	Data.SpellRanks.Add(S::LampDart, 7);
	Data.SpellRanks.Add(S::GlassLance, 3);
	Data.SpellRanks.Add(S::LittleOrrery, 2);
	Data.SpellRanks.Add(S::LensWard, 1);
	Data.Paths.Add(S::LampDart, 2);
	Data.Buttons = { S::LensWard, S::None, S::LittleOrrery, S::GlassLance, S::None };
	FGloamItem Staff = GloamRulesInner::PlainItem(TEXT("Lampstaff"), 9);
	Staff.Rarity = EGloamRarity::Storied;
	Staff.Power = P::SplitWick;
	Data.Worn.Add(EGloamSlot::Weapon, Staff);

	TArray<uint8> Bytes;
	if (!TestTrue(TEXT("Wrote both legacy enum tag types"), GloamLegacyWidthLocal::Write(*Old, Bytes))) { return false; }
	const UGloamSave* Loaded = GloamSaveLocal::Unpack<UGloamSave>(Bytes);
	if (!TestNotNull(TEXT("2.0 opens old-width bytes"), Loaded)) { return false; }
	TestTrue(TEXT("Exact old button array before repair"), Loaded->Hero.Buttons == Data.Buttons);
	TestEqual(TEXT("Paid skill map length"), Loaded->Hero.SpellRanks.Num(), Data.SpellRanks.Num());
	UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
	Hero->LoadFrom(Loaded->Hero);
	const FGloamHeroSave& Fixed = Hero->Data();
	TestTrue(TEXT("Same GUID, name, floor and funds"), Fixed.Id == Data.Id && Fixed.HeroName == Data.HeroName &&
		Fixed.CurrentFloor == 9 && Fixed.DeepestFloor == 11 && Fixed.Filings == 777);
	for (const auto& Pair : Data.SpellRanks)
	{
		TestEqual(TEXT("Paid ranks retained"), Fixed.SpellRanks.FindRef(Pair.Key), Pair.Value);
	}
	TestEqual(TEXT("Path keyed by spell retained"), Fixed.Paths.FindRef(S::LampDart), 2);
	const FGloamItem* Worn = Fixed.Worn.Find(EGloamSlot::Weapon);
	TestTrue(TEXT("Item ID and power survive"), Worn && Worn->Id == Staff.Id && Worn->Power == P::SplitWick);
	if (!TestEqual(TEXT("Five occupied buttons after repair"), Fixed.Buttons.Num(), Data.Buttons.Num())) { return false; }
	for (int32 I = 0; I < Data.Buttons.Num(); ++I)
	{
		if (Data.Buttons[I] != S::None) { TestEqual(TEXT("Chosen button kept"), Fixed.Buttons[I], Data.Buttons[I]); }
		else { TestTrue(TEXT("Open button gains a learned skill"), Fixed.Buttons[I] != S::None && Fixed.SpellRanks.FindRef(Fixed.Buttons[I]) > 0); }
	}

	// Stress the raw decoder with every legacy symbol. This is a catalogue,
	// not a legal player build: it intentionally mixes all five classes.
	Data.SpellRanks.Reset();
	Data.Pack.Reset();
	for (int32 Index = 1; Index <= 40; ++Index) { Data.SpellRanks.Add(static_cast<S>(Index), Index + 2); }
	for (int32 Index = 1; Index <= 50; ++Index)
	{
		FGloamItem Item;
		Item.Power = static_cast<P>(Index);
		Item.LentPower = static_cast<P>(51 - Index);
		Data.Pack.Add(Item);
	}
	if (!TestTrue(TEXT("Wrote legacy catalogue"), GloamLegacyWidthLocal::Write(*Old, Bytes))) { return false; }
	Loaded = GloamSaveLocal::Unpack<UGloamSave>(Bytes);
	if (!TestNotNull(TEXT("Read legacy catalogue"), Loaded)) { return false; }
	TestEqual(TEXT("All 40 original skills"), Loaded->Hero.SpellRanks.Num(), 40);
	for (const auto& Pair : Data.SpellRanks) { TestEqual(TEXT("Map key and value"), Loaded->Hero.SpellRanks.FindRef(Pair.Key), Pair.Value); }
	if (!TestEqual(TEXT("All 50 original powers"), Loaded->Hero.Pack.Num(), 50)) { return false; }
	for (int32 I = 0; I < Data.Pack.Num(); ++I)
	{
		TestEqual(TEXT("Power in nested item"), Loaded->Hero.Pack[I].Power, Data.Pack[I].Power);
		TestEqual(TEXT("Lent power in nested item"), Loaded->Hero.Pack[I].LentPower, Data.Pack[I].LentPower);
	}

	// Ensure resaving the old catalogue under 2.0 adds no 8-bit truncation.
	const S HighSkill = static_cast<S>(GloamCount<S>() - 1);
	const P HighPower = static_cast<P>(GloamCount<P>() - 1);
	if (!TestTrue(TEXT("New names exceed the old byte"), GloamIndex(HighSkill) > 255 && GloamIndex(HighPower) > 255)) { return false; }
	UGloamSave* Updated = NewObject<UGloamSave>(GetTransientPackage());
	Updated->Version = GloamConst::SaveVersion;
	Updated->Hero = Loaded->Hero;
	Updated->Hero.SpellRanks.Add(HighSkill, 4);
	if (!TestTrue(TEXT("Legacy bar still present"), Updated->Hero.Buttons.IsValidIndex(0))) { return false; }
	Updated->Hero.Buttons[0] = HighSkill;
	Updated->Hero.Pack[0].Power = HighPower;
	const UGloamSave* Again = GloamSaveLocal::Unpack<UGloamSave>(GloamSaveLocal::Pack(Updated));
	if (!TestNotNull(TEXT("2.0 rereads the enlarged save"), Again)) { return false; }
	TestEqual(TEXT("High skill as a key"), Again->Hero.SpellRanks.FindRef(HighSkill), 4);
	TestTrue(TEXT("High skill in a bar"), Again->Hero.Buttons.IsValidIndex(0) && Again->Hero.Buttons[0] == HighSkill);
	TestTrue(TEXT("High power in a nested item"), Again->Hero.Pack.IsValidIndex(0) && Again->Hero.Pack[0].Power == HighPower);
	TestEqual(TEXT("Legacy key remains after 2.0 rewrite"), Again->Hero.SpellRanks.FindRef(S::GreatOrrery), 42);
	return true;
}

#endif
