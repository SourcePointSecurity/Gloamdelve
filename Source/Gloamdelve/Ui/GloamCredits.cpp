#include "Ui/GloamCredits.h"

#include "Ui/GloamWidgets.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/AutomationTest.h"

TArray<GloamCredits::FPart> GloamCredits::Parts()
{
	return {
		// The two sentences the engine's license asks of every game made with it. Change them only against the text of that license.
		{ TEXT("Made with Unreal Engine"),
			TEXT("Gloamdelve uses Unreal\u00AE Engine. Unreal\u00AE is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.\n")
			TEXT("Unreal\u00AE Engine, Copyright 1998 - 2026, Epic Games, Inc. All rights reserved.") },
		{ TEXT("Movement"),
			TEXT("People move with motion capture from the sample characters that come with Unreal Engine, by Epic Games, Inc.") },
		{ TEXT("Letters"),
			TEXT("Roboto, designed by Christian Robertson. Font data copyright Google. Letters that Roboto lacks come from Droid Sans Fallback. Copyright Google.\n")
			TEXT("Both are licensed under the Apache License, Version 2.0: www.apache.org/licenses/LICENSE-2.0. Roboto is a trademark of Google.") },
		{ TEXT("Shapes"),
			TEXT("Modeled for this game with Blender, free software of the Blender Foundation.") },
		{ TEXT("In the engine"),
			TEXT("Unreal Engine contains software by others, each under a license of its own.") },
	};
}

void GloamCredits::Draw(FGloamGui& G, const FString& Version)
{
	using namespace GloamStyle;
	G.Heading(96.f, 56.f, TEXT("Credits"), 40.f);
	G.Rule(102.f, 134.f, 700.f);
	const FSlateRect R(96.f, 164.f, 1824.f, 984.f);
	G.Plate(R, WithAlpha(GloamStyle::Plate, 0.94f), BrassDim, 20.f);
	constexpr float X = 144.f;
	constexpr float Room = 1632.f;
	G.Text(X, 196.f, TEXT("GLOAMDELVE"), 40.f, Amber, EGloamAlign::Left, EGloamFace::Bold, 90);
	G.Fit(FSlateRect(1200.f, 196.f, X + Room, 250.f), FString::Printf(TEXT("Version %s"), *Version), 20.f, InkDim, EGloamAlign::Right);
	float Y = 268.f;
	if (MadeBy[0] != TEXT('\0'))
	{
		G.Fit(Box(X, Y, Room, 40.f), MadeBy, 24.f, Ink);
		Y += 56.f;
	}
	for (const FPart& One : Parts())
	{
		G.Fit(Box(X, Y, Room, 34.f), One.Title, 22.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
		Y += 38.f;
		TArray<FString> Lines;
		FString(One.Text).ParseIntoArray(Lines, TEXT("\n"));
		for (const FString& Line : Lines) { Y += G.Para(X, Y, Room, Line, 20.f, Ink); }
		Y += 24.f;
	}
	G.Prompts({ { EGloamKey::Back, TEXT("Back") } }, 96.f);
}

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCreditsTest, "Gloamdelve.Title.Credits", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamCreditsTest::RunTest(const FString& Parameters)
{
	FString All;
	for (const GloamCredits::FPart& One : GloamCredits::Parts()) { All += FString(One.Text) + TEXT("\n"); }
	TestTrue(TEXT("The engine's trademark is named"), All.Contains(TEXT("Unreal\u00AE is a trademark or registered trademark of Epic Games, Inc.")));
	TestTrue(TEXT("And its copyright"), All.Contains(TEXT("Epic Games, Inc. All rights reserved.")));
	// The menus draw with the engine's own letters. Whoever changes that has to change the page as well.
	const FSlateFontInfo Letters = GloamStyle::Font(20.f);
	const FCompositeFont* Kind = Letters.GetCompositeFont();
	const FString File = Kind && Kind->DefaultTypeface.Fonts.Num() > 0 ? Kind->DefaultTypeface.Fonts[0].Font.GetFontFilename() : FString();
	TestTrue(TEXT("The letters are the ones that are named: ") + File, File.IsEmpty() || File.Contains(TEXT("Roboto")));
	return true;
}

#endif
