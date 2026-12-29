// Every picture the pages ask for is there. A page draws letters or an older picture when one is missing, so nothing else tells:
// once forty portraits stayed out of an import and all tests were green.
#include "GloamTypes.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Texture2D.h"
#include "GloamRules.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamForge.h"
#include "Rules/GloamKitchen.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamPaths.h"
#include "Rules/GloamStories.h"
#include "Rules/GloamTrades.h"
#include "Rules/GloamVows.h"
#include "Ui/GloamHeroParts.h"

namespace GloamPicturesTestsLocal
{
	FString PathOf(const FString& Name) { return TEXT("/Game/Icons/") + Name; }

	void Talks(TSet<FString>& Out)
	{
		// As PictureOf in World/GloamCrossings.cpp: the first body of a story, else the letter.
		for (const GloamStoryCore::EKind Kind : { GloamStoryCore::EKind::Crossing, GloamStoryCore::EKind::Echo })
		{
			for (const GloamStoryCore::FStory* Story : GloamStories::Book().All(Kind))
			{
				const FString Body = Story->Bodies.empty() ? FString() : GloamStories::Text(Story->Bodies[0].Name);
				Out.Add(Body.Len() > 3 ? TEXT("T_Talk_") + Body.RightChop(3) : FString(TEXT("T_Talk_Letter")));
			}
		}
		// The five at the harbor with their errands, the lender below, the tavern, who comes to a camp fire, and who goes down on his knees.
		for (int32 i = 0; i < GloamCount<EGloamFolk>(); ++i) { Out.Add(GloamHeroParts::EnumIcon(TEXT("T_Talk_"), static_cast<EGloamFolk>(i)).ToString()); }
		for (const TCHAR* Each : { TEXT("TraderFolk"), TEXT("Village"), TEXT("Lampwright"), TEXT("Usher"), TEXT("Runner"), TEXT("CritterCat"), TEXT("Chime"), TEXT("Priest"), TEXT("Bailiff"), TEXT("Diver"), TEXT("Cantor") })
		{
			Out.Add(FString(TEXT("T_Talk_")) + Each);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPicturesThereTest, "Gloamdelve.Pictures.AllThere", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPicturesThereTest::RunTest(const FString& Parameters)
{
	using namespace GloamPicturesTestsLocal;
	TSet<FString> Names;
	const auto Add = [&Names](const TCHAR* Kind, FName Id) { Names.Add(Kind + Id.ToString()); };
	for (const FGloamLifeRow& Row : GloamLife::Origins()) { Add(TEXT("T_Icon_Life_"), Row.Id); }
	for (const FGloamLifeRow& Row : GloamLife::Memories()) { Add(TEXT("T_Icon_Life_"), Row.Id); }
	for (const auto& Row : GloamLife::Habits()) { Add(TEXT("T_Icon_Life_"), Row.Id); }
	for (const auto& Row : GloamLife::Scars()) { Add(TEXT("T_Icon_Life_"), Row.Id); }
	for (const auto& Row : GloamLife::Marks()) { for (const FGloamLifeRow& Side : Row.Sides) { Add(TEXT("T_Icon_Life_"), Side.Id); } }
	for (const GloamVows::FVow& Row : GloamVows::Vows()) { Add(TEXT("T_Icon_Life_"), Row.Id); }
	TestEqual(TEXT("Pictures of a life"), Names.Num(), 113);
	for (const FGloamCoreRow& Row : GloamForge::Cores()) { Names.Add(GloamForge::CoreIcon(Row).ToString()); }
	for (const FGloamStoryRow& Row : GloamForge::Stories()) { Add(TEXT("T_Icon_Story_"), Row.Id); }
	for (const auto& Row : GloamKitchen::Foods()) { Add(TEXT("T_Icon_Food_"), Row.Id); }
	for (const auto& Row : GloamTrades::All()) { Add(TEXT("T_Icon_Trade_"), Row.Id); }
	for (const auto& Row : GloamPaths::All()) { Add(TEXT("T_Icon_Path_"), Row.Id); }
	for (const auto& Row : GloamFieldBook::Goals()) { Add(TEXT("T_Icon_Goal_"), Row.Id); }
	for (const GloamCalling::FPair& Row : GloamCalling::Pairs()) { Names.Add(GloamCalling::Icon(Row.First, Row.Second).ToString()); }
	for (const FGloamItemBase& Row : GloamRules::ItemBases()) { Add(TEXT("T_Item_"), Row.Id); }
	for (const TCHAR* Kind : { TEXT("T_Class_"), TEXT("T_Portrait_"), TEXT("T_Figure_") })
	{
		for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i) { Names.Add(GloamHeroParts::EnumIcon(Kind, static_cast<EGloamHeroClass>(i)).ToString()); }
	}
	for (int32 i = 1; i < GloamCount<EGloamOmen>(); ++i) { Names.Add(GloamHeroParts::EnumIcon(TEXT("T_Omen_"), static_cast<EGloamOmen>(i)).ToString()); }
	for (int32 i = 1; i < GloamCount<EGloamCompanion>(); ++i) { Names.Add(GloamHeroParts::EnumIcon(TEXT("T_Icon_Friend_"), static_cast<EGloamCompanion>(i)).ToString()); }
	for (int32 i = 1; i < GloamCount<EGloamSpell>(); ++i) { Names.Add(GloamHeroParts::EnumIcon(TEXT("T_Spell_"), static_cast<EGloamSpell>(i)).ToString()); }
	Talks(Names);
	for (const FString& Name : Names) { TestTrue(Name + TEXT(" is there"), FPackageName::DoesPackageExist(PathOf(Name))); }
	AddInfo(FString::Printf(TEXT("%d pictures"), Names.Num()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPicturesFigureTest, "Gloamdelve.Pictures.Figures", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPicturesFigureTest::RunTest(const FString& Parameters)
{
	// The figure in the satchel: one for each class, no two the same, whole at once.
	TSet<FString> Seen;
	for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
	{
		const FString Name = GloamHeroParts::EnumIcon(TEXT("T_Figure_"), static_cast<EGloamHeroClass>(i)).ToString();
		UTexture2D* Picture = LoadObject<UTexture2D>(nullptr, *(GloamPicturesTestsLocal::PathOf(Name) + TEXT(".") + Name));
		if (!TestNotNull(Name, Picture)) { continue; }
		TestTrue(Name + TEXT(" is 1080 x 1692"), Picture->GetImportedSize() == FIntPoint(1080,1692));
		TestTrue(Name + TEXT(" has filtered mipmaps resident"), Picture->MipGenSettings==TMGS_SimpleAverage && Picture->NeverStream && Picture->Filter==TF_Trilinear);
		TestTrue(Name + TEXT(" retains its painted detail and colour"), Picture->LODGroup==TEXTUREGROUP_UI && Picture->CompressionSettings==TC_BC7 && Picture->SRGB && Picture->LODBias==0 && Picture->MaxTextureSize==0);
		Seen.Add(Picture->Source.GetId().ToString());
	}
	TestEqual(TEXT("a figure of its own for each class"), Seen.Num(), GloamCount<EGloamHeroClass>());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPicturesTalkTest, "Gloamdelve.Pictures.Portraits", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPicturesTalkTest::RunTest(const FString& Parameters)
{
	using namespace GloamPicturesTestsLocal;
	TSet<FString> Names;
	Talks(Names);
	for (const FString& Name : Names)
	{
		const UTexture2D* Picture = LoadObject<UTexture2D>(nullptr, *(PathOf(Name) + TEXT(".") + Name));
		if (!TestNotNull(Name, Picture)) { continue; }
		const FIntPoint Size = Picture->GetImportedSize();
		TestTrue(Name + TEXT(" is 1152 x 1536"), Size==FIntPoint(1152,1536));
		TestTrue(Name + TEXT(" has filtered mipmaps resident"), Picture->MipGenSettings==TMGS_SimpleAverage && Picture->NeverStream && Picture->Filter==TF_Trilinear);
		TestTrue(Name + TEXT(" retains its painted detail and colour"), Picture->LODGroup==TEXTUREGROUP_UI && Picture->CompressionSettings==TC_BC7 && Picture->SRGB && Picture->LODBias==0 && Picture->MaxTextureSize==0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPicturesGlassTest, "Gloamdelve.Pictures.Vitals", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamPicturesGlassTest::RunTest(const FString& Parameters)
{
	TSet<FString> Seen;
	for (const FString& Label : {FString(TEXT("LampOil")),FString(TEXT("LampFrame")),FString(TEXT("TonicReady")),FString(TEXT("TonicEmpty")),FString(TEXT("Bezel"))})
	{
		const FString Name=TEXT("T_Hud_")+Label;
		const auto* Picture=LoadObject<UTexture2D>(nullptr,*(GloamPicturesTestsLocal::PathOf(Name)+TEXT(".")+Name));
		if (!TestNotNull(Name,Picture)) { continue; }
		const FIntPoint Expected(1152, Label.StartsWith(TEXT("Lamp")) ? 2088 : Label.StartsWith(TEXT("Tonic")) ? 1920 : 1152);
		TestTrue(Name+TEXT(" aligns all layers"),Picture->GetImportedSize()==Expected);
		TestTrue(Name+TEXT(" trilinear, mipmapped and full resolution"),Picture->Filter==TF_Trilinear && Picture->MipGenSettings==TMGS_SimpleAverage && Picture->NeverStream && Picture->LODBias==0 && Picture->MaxTextureSize==0);
		TestTrue(Name+TEXT(" retains the original alpha"),Picture->SRGB && Picture->CompressionSettings==TC_BC7 && Picture->LODGroup==TEXTUREGROUP_UI && !Picture->CompressionNoAlpha);
		Seen.Add(Picture->Source.GetId().ToString());
	}
	TestEqual(TEXT("distinct empty, lit, frame, oil and bezel"),Seen.Num(),5);
	return true;
}

#endif
