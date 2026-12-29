#include "Rules/GloamReachGear.h"
#include "Rules/GloamVigil.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Rules/GloamCrests.h"
#include "Rules/GloamVigilPowers.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamFinds.h"
#include "Rules/GloamCalling.h"
#include "GloamHero.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCrestTests,"Gloamdelve.Vigil.SkillCrests",EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamCrestTests::RunTest(const FString& Parameters)
{
	using namespace GloamCrests;
	TestEqual(TEXT("No early rank bonus"),Limit(59),20);
	TestEqual(TEXT("First two ranks"),Limit(60),22);
	TestEqual(TEXT("At the last region"),Limit(150),40);
	TestEqual(TEXT("Bounded at extreme levels"),Limit(100000),40);
	for (int32 Index=0; Index<GloamCount<EGloamHeroClass>(); ++Index)
	{
		FGloamHeroSave Save;
		Save.HeroClass=static_cast<EGloamHeroClass>(Index);
		Save.Level=180;
		Save.PointsGivenTo=180;
		const auto& Row=GloamRules::Class(Save.HeroClass);
		for (const auto Spell : Row.Spells)
		{
			Save.SpellRanks.Add(Spell,19);
			TestFalse(TEXT("A gear bonus cannot open a crest"),Cycle(Save,Spell));
			Save.SpellRanks.Add(Spell,40);
			const auto Base=GloamRules::Tuned(Save,Spell,40);
			TestTrue(TEXT("Surge unlocked"),Cycle(Save,Spell));
			const auto Surge=GloamRules::Tuned(Save,Spell,40);
			TestTrue(TEXT("Power or recovery"),Surge.Damage>Base.Damage || Surge.Cooldown<Base.Cooldown);
			Cycle(Save,Spell);
			const auto Reach=GloamRules::Tuned(Save,Spell,40);
			TestTrue(TEXT("Reach and recovery"), Reach.Range>=Base.Range && Reach.Radius>=Base.Radius && Reach.Cooldown<Base.Cooldown);
			Cycle(Save,Spell);
			const auto Flow=GloamRules::Tuned(Save,Spell,40);
			TestTrue(TEXT("Flow costs less or gives back more"), Flow.Mana<=Base.Mana && Flow.Cooldown<Reach.Cooldown);
		}
		UGloamHero* Live=NewObject<UGloamHero>();
		Live->LoadFrom(Save);
		TestEqual(TEXT("All eight crests survive repair"),Live->Data().Crests.Num(),8);
		TestEqual(TEXT("Paid ranks survive"),Live->Data().SpellRanks.FindRef(Row.Spells[7]),40);
		TestEqual(TEXT("No extra points on reload"),Live->Data().SpellPoints,GloamCalling::SpellPointsFor(Live->Data())-314);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVigilGearTests,"Gloamdelve.Vigil.Gear",EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamVigilGearTests::RunTest(const FString& Parameters)
{
	TArray<FGloamSetRow> Sets;
	GloamVigil::AddSets(Sets);
	GloamReachGear::AddSets(Sets);
	TestEqual(TEXT("New sets"),Sets.Num(),205);
	for (const auto& Set : Sets)
	{
		FGloamHeroSave Save;
		Save.HeroClass=static_cast<EGloamHeroClass>(FMath::CountTrailingZeros64(Set.ClassMask));
		for (FName Piece : Set.Pieces)
		{
			const auto* Base=GloamRules::FindBase(Piece);
			if (!TestTrue(*Piece.ToString(),Base && Base->ForClass(Save.HeroClass))) { continue; }
			FGloamItem Item=GloamRulesInner::PlainItem(Piece,50);
			Item.Rarity=EGloamRarity::Matched;
			Item.Set=Set.Id;
			TestTrue(TEXT("Matched item survives save validation"),GloamRulesInner::RepairItem(Item) && Item.Set==Set.Id);
			Save.Worn.Add(Base->Slot,Item);
		}
		TestEqual(TEXT("All six slots can be worn together"),Save.Worn.Num(),6);
		const auto Full=GloamRules::BuildSheet(Save,{});
		TestEqual(TEXT("Six-piece bonus"),Full.BonusRanks,2);
		Save.Worn.Remove(EGloamSlot::Helmet);
		TestEqual(TEXT("Losing a piece withdraws the bonus"),GloamRules::BuildSheet(Save,{}).BonusRanks,0);
	}
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVigilPowerTests,"Gloamdelve.Vigil.Storied",EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamVigilPowerTests::RunTest(const FString& Parameters)
{
	FGloamPowerMask Union;
	TestTrue(TEXT("Nothing equipped"), Union.IsEmpty());
	Union.Add(EGloamPower::None);
	Union.Add(EGloamPower::Count);
	TestTrue(TEXT("Invalid powers cannot set a bit"), Union.IsEmpty());
	for (int32 Index=GloamIndex(EGloamSpell::SaltNeedle); Index<=GloamIndex(EGloamSpell::LivingReef); ++Index)
	{
		const auto Skill=static_cast<EGloamSpell>(Index);
		const auto Power=GloamVigilPowers::PowerFor(Skill);
		const auto& Info=GloamRules::Spell(Skill);
		const auto& Row=GloamRulesInner::Power(Power);
		const FString At=Info.Name.ToString();
		TestFalse(At+TEXT(" has its own power"),Union.Has(Power));
		Union.Add(Power);
		TestEqual(At+TEXT(" maps both ways"),GloamVigilPowers::Skill(Power),Skill);
		const auto* Base=GloamRules::ItemBases().FindByPredicate([&](const FGloamItemBase& B)
		{
			return B.ForClass(Info.HeroClass) && (GloamRulesInner::SlotBit(B.Slot) & Row.Slots) != 0;
		});
		if (!TestTrue(At+TEXT(" has a fitting base"),Base!=nullptr)) { continue; }
		FGloamHeroSave Save;
		Save.Level=80;
		Save.HeroClass=Info.HeroClass;
		Save.Buttons={Skill};
		Save.SpellRanks.Add(Skill,20);
		const auto Plain=GloamRules::Tuned(Save,Skill,20);
		FGloamItem& Item=Save.Worn.Add(Base->Slot,GloamRulesInner::PlainItem(Base->Id,30));
		Item.Rarity=EGloamRarity::Storied;
		Item.Power=Power;
		TestTrue(At+TEXT(" suits a hero using this skill"),GloamFinds::EyesOf(Save).Powers.Has(Power));
		TestTrue(At+TEXT(" survives repair"),GloamRulesInner::RepairItem(Item) && Item.Power==Power);
		FGloamHeroSave Bare=Save;
		Bare.Worn.FindChecked(Base->Slot).Power=EGloamPower::None;
		const auto Before=GloamRules::Tuned(Bare,Skill,20);
		const auto After=GloamRules::Tuned(Save,Skill,20);
		TestTrue(At+TEXT(" changes combat"), Before.Count!=After.Count || Before.Damage!=After.Damage ||
			Before.Cooldown!=After.Cooldown || Before.Radius!=After.Radius || Before.Mana!=After.Mana ||
			Before.Range!=After.Range || Before.Seconds!=After.Seconds);
		TestTrue(At+TEXT(" has a usable cooldown"),After.Cooldown>0.f && After.Cooldown<=Plain.Cooldown*2.f);
	}
	for (int32 i=1; i<GloamCount<EGloamPower>(); ++i)
	{
		TestEqual(TEXT("No bit collisions across the boundary"),Union.Has(static_cast<EGloamPower>(i)),i>=GloamIndex(EGloamPower::SaltPrism) && i<=GloamIndex(EGloamPower::RelicLivingReef));
	}
	return true;
}
#endif
