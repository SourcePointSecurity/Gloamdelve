#include "Ui/GloamNamePad.h"
#include "Ui/GloamMenus.h"

void FGloamNamePad::Open(const FString& Name, bool bGenerated)
{
	Draft = Name.Left(GloamMenus::MaxName);
	Key = First + Columns;
	bSelected = bGenerated && !Draft.IsEmpty();
	bOpen = true;
	Caret = Draft.Len();
	Capitalize();
}

void FGloamNamePad::Capitalize()
{
	bUpper = bSelected || Caret == 0 || Draft[Caret-1] == TEXT(' ') || Draft[Caret-1] == TEXT('-') || Draft[Caret-1] == TEXT('\'');
}

void FGloamNamePad::Cursor(int32 Step)
{
	Caret = bSelected ? (Step < 0 ? 0 : Draft.Len()) : FMath::Clamp(Caret + Step, 0, Draft.Len());
	bSelected = false;
	Capitalize();
}

void FGloamNamePad::Move(EGloamKey Direction)
{
	int32 Row = (Key - First) / Columns;
	int32 Col = (Key - First) % Columns;
	if (Direction == EGloamKey::Left || Direction == EGloamKey::Right)
	{
		Col = (Col + (Direction == EGloamKey::Left ? Columns-1 : 1)) % Columns;
	}
	else { Row = (Row + (Direction == EGloamKey::Up ? Rows-1 : 1)) % Rows; }
	Key = First + Row * Columns + Col;
}

bool FGloamNamePad::Write(TCHAR Letter)
{
	if (!FChar::IsAlnum(Letter) && Letter != TEXT(' ') && Letter != TEXT('-') && Letter != TEXT('\'')) { return false; }
	if (Letter == TEXT(' ') && (bSelected || Caret == 0 || Draft[Caret-1] == TEXT(' ') || (Caret < Draft.Len() && Draft[Caret] == TEXT(' ')))) { return false; }
	if (bSelected)
	{
		Draft.Reset();
		Caret = 0;
		bSelected = false;
	}
	if (Draft.Len() >= GloamMenus::MaxName) { return false; }
	Draft.InsertAt(Caret, Letter);
	++Caret;
	Capitalize();
	return true;
}

bool FGloamNamePad::Remove(bool bAhead)
{
	if (bSelected)
	{
		bSelected = false;
		Draft.Reset();
		Caret = 0;
	}
	else
	{
		const int32 At = bAhead ? Caret : Caret - 1;
		if (At < 0 || At >= Draft.Len()) { return false; }
		Draft.RemoveAt(At, 1);
		if (!bAhead) { --Caret; }
	}
	Capitalize();
	return true;
}

TCHAR FGloamNamePad::Glyph(int32 Id) const
{
	static constexpr TCHAR Letters[] = TEXT("1234567890QWERTYUIOPASDFGHJKL'ZXCVBNM- ");
	static_assert(UE_ARRAY_COUNT(Letters) == Columns*Rows);
	if (Id < First || Id >= Done) { return 0; }
	const TCHAR Letter = Letters[Id - First];
	return bUpper ? Letter : FChar::ToLower(Letter);
}

void FGloamNamePad::Draw(FGloamGui& G, EGloamHeroClass Hero) const
{
	using namespace GloamStyle;
	// Leave the letter grid clear, including the narrow gaps between keys.
	GloamMenus::Backdrop(G, FVector2f(119.f, 540.f), .33f);
	G.Heading(246.f, 53.f, TEXT("Name your hero"), 38.f);
	G.Fit(Box(1110.f, 58.f, 560.f, 50.f), GloamClassText::Word(Hero), 29.f, Brass, EGloamAlign::Right, EGloamFace::Bold);
	G.Rule(254.f, 131.f, 1410.f);
	G.Plate(Box(242.f, 162.f, 1436.f, 154.f), WithAlpha(GloamStyle::Plate,.94f), Brass, 15.f, CutTL | CutBR);
	G.Picture(GloamMenus::PortraitName(Hero), GloamClassText::Word(Hero), Box(260.f, 172.f, 132.f, 132.f), Brass);
	constexpr float TextLeft = 435.f;
	constexpr float PointSize = 37.f;
	const float Width = G.Measure(Draft, PointSize, EGloamFace::Bold).X;
	if (bSelected)
	{
		G.Plate(Box(TextLeft - 12.f, 182.f, Width + 24.f, 67.f), Lit, BrassDim, 8.f);
	}
	const FString Hint = bSelected ? TEXT("The first letter replaces this name. Move the cursor to edit it.") :
		Draft.IsEmpty() ? TEXT("Choose a letter to start.") : TEXT("New words start with a capital. Change case for the next letter.");
	G.Text(TextLeft, 187.f, Draft, PointSize, Ink, EGloamAlign::Left, EGloamFace::Bold);
	const float X = TextLeft + G.Measure(Draft.Left(Caret), PointSize, EGloamFace::Bold).X;
	if (!bSelected) { G.Rect(Box(X, 191.f, 3.f, 50.f), Amber); }
	G.Fit(Box(TextLeft, 258.f, 1040.f, 38.f), Hint, 20.f, InkDim);
	G.Fit(Box(1489.f, 203.f, 143.f, 57.f), FString::Printf(TEXT("%d / %d"), Draft.Len(), GloamMenus::MaxName), 24.f,
		Draft.Len() == GloamMenus::MaxName ? Amber : InkDim, EGloamAlign::Right, EGloamFace::Bold);


	for (int32 I=First; I<=Done; ++I)
	{
		const int32 Row=(I-First)/Columns, Col=(I-First)%Columns;
		const float AtX=243.f+145.f*Col, AtY=358.f+110.f*Row;
		const FSlateRect Rect=Box(AtX,AtY,129.f,96.f);
		const bool bFocus=Key==I, bOver=G.Hovered==I;
		const bool bWide = I == Done || Glyph(I) == TEXT(' ');
		const FString Title=I==Done ? FString(TEXT("Done")) : bWide ? FString(TEXT("Space")) : FString::Chr(Glyph(I));
		G.Hot(I,Rect);
		G.Plate(Rect, bFocus || bOver ? Lit : Raised, bFocus || bOver || I==Done ? Brass : BrassDim, 14.f, CutTL | CutBR, 1.6f);
		G.Fit(Box(AtX+6.f,AtY,117.f,96.f),Title,bWide?24.f:33.f,
			bFocus || bOver ? Amber : I==Done ? Teal : Ink,EGloamAlign::Centre,EGloamFace::Bold);
		if (bFocus) { G.FocusFrame(Rect,14.f); }
	}
	auto Action = [&](int32 Id, int32 Column, const TCHAR* Pad, const TCHAR* Word, bool bBright=false)
	{
		const float Left = 244.f+290.f*Column;
		const FSlateRect Area=Box(Left,831.f,274.f,77.f);
		const bool bOver=G.Hovered==Id;
		G.Hot(Id,Area,0.f,true);
		G.Plate(Area,bOver?Lit:Raised,bOver || bBright?Brass:BrassDim,15.f,CutTL|CutBR);
		float At = Left+10.f;
		if (G.bPad) { At += G.Badge(At+5.f,869.f,Pad,16.f,true)+15.f; }
		G.Fit(FSlateRect(At,836.f,Left+258.f,903.f),Word,21.f,bBright || bOver ? Amber : Ink,EGloamAlign::Centre,EGloamFace::Bold);
	};
	Action(Case,0,TEXT("Y"),bUpper?TEXT("Lowercase"):TEXT("Uppercase"));
	Action(Backspace,1,TEXT("X"),TEXT("Backspace"));
	Action(Space,2,TEXT("RT"),TEXT("Space"));
	Action(Cancel,3,TEXT("B"),TEXT("Cancel"));
	Action(Save,4,TEXT("Menu"),TEXT("Use name"),CanSave());
	G.Rule(254.f,956.f,1410.f);
	if (G.bPad)
	{
		G.Prompts({{EGloamKey::Accept,TEXT("Type")},{EGloamKey::Prev,TEXT("Cursor left")},{EGloamKey::Next,TEXT("Cursor right")},
			{EGloamKey::Drop,TEXT("Delete ahead")},{EGloamKey::Back,TEXT("Cancel")}},244.f,1014.f);
	}
	else
	{
		G.Fit(Box(245.f,982.f,1420.f,60.f), TEXT("Type or click letters. Use Home and End to move the cursor, Enter to finish or Esc to cancel."),20.f,InkDim,EGloamAlign::Centre);
	}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNamePadTest, "Gloamdelve.Ui.NamePad.Editing",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamNamePadTest::RunTest(const FString& Parameters)
{
	using Pad = FGloamNamePad;
	Pad Text;
	Text.Open(TEXT("Iris Bell"),true);
	TestTrue(TEXT("Suggested name selected"),Text.bSelected && Text.CanSave());
	TestFalse(TEXT("A leading space does not erase the suggestion"),Text.Write(TEXT(' ')));
	TestTrue(TEXT("First key replaces suggestion"),Text.Write(Text.Glyph(Text.Key)) && Text.Draft==TEXT("Q"));
	Text.Write(Text.Glyph(Text.Key));
	TestEqual(TEXT("Sentence case"),Text.Draft,FString(TEXT("Qq")));
	Text.Shift();
	Text.Write(Text.Glyph(Text.Key + 1));
	TestEqual(TEXT("Shift"),Text.Draft,FString(TEXT("QqW")));
	Text.Cursor(-1);
	Text.Write(TEXT(' '));
	TestTrue(TEXT("Word boundary selects capital"),Text.bUpper);
	TestFalse(TEXT("No double space"),Text.Write(TEXT(' ')));
	Text.Remove(true);
	Text.Write(Text.Glyph(Text.Key+2));
	TestEqual(TEXT("Forward delete and insertion"),Text.Draft,FString(TEXT("Qq E")));
	Text.Remove();
	TestEqual(TEXT("Backward delete"),Text.Draft,FString(TEXT("Qq ")));
	Text.Open(TEXT("Mara"),true);
	Text.Cursor(1);
	TestTrue(TEXT("Right on a suggestion keeps original"),Text.Write(TEXT('-')) && Text.bUpper && Text.Draft==TEXT("Mara-"));
	Text.Open(TEXT("Mara"),true);
	Text.Remove();
	TestTrue(TEXT("Can't save a blank name"),!Text.CanSave());
	TestFalse(TEXT("Forbidden punctuation"),Text.Write(TEXT('/')));
	for (int32 I=0; I<GloamMenus::MaxName; ++I) { TestTrue(TEXT("Within limit"),Text.Write(TEXT('A'))); }
	TestFalse(TEXT("Limit"),Text.Write(TEXT('x')));
	TestEqual(TEXT("Sixteen characters"),Text.Draft.Len(),GloamMenus::MaxName);
	Text.Open(TEXT("Orla"),false);
	Text.Cursor(-100);
	TestFalse(TEXT("At beginning"), Text.Remove());
	Text.Write(TEXT('T'));
	TestEqual(TEXT("Edit existing name"), Text.Draft,FString(TEXT("TOrla")));
	TSet<TCHAR> Symbols;
	TSet<int32> Keys;
	for (int32 Row=0; Row<Pad::Rows; ++Row)
	{
		for (int32 Col=0; Col<Pad::Columns; ++Col)
		{
			Keys.Add(Text.Key);
			if (Text.Key!=Pad::Done) { Symbols.Add(Text.Glyph(Text.Key)); }
			Text.Move(EGloamKey::Right);
		}
		Text.Move(EGloamKey::Down);
	}
	TestEqual(TEXT("Letter keys, digits, punctuation and space"),Symbols.Num(),39);
	TestEqual(TEXT("All keys including Done"),Keys.Num(),40);
	TestEqual(TEXT("Wrap to Q"),Text.Key,Pad::First+Pad::Columns);
	return true;
}
#endif
