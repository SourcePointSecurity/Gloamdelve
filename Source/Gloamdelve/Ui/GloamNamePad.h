// Controller naming stays local to the character creation page until Done.
#pragma once
#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

struct FGloamNamePad
{
	static constexpr int32 Columns = 10;
	static constexpr int32 Rows = 4;
	static constexpr int32 First = 800;
	static constexpr int32 Done = First + Rows * Columns - 1;
	static constexpr int32 Backspace = Done + 1;
	static constexpr int32 Case = Done + 2;
	static constexpr int32 Space = Done + 3;
	static constexpr int32 Save = Done + 4;
	static constexpr int32 Cancel = Done + 5;
	bool bOpen = false;
	bool bSelected = false;
	bool bUpper = true;
	FString Draft;
	int32 Key = First + Columns;
	int32 Caret = 0;

	void Open(const FString& Name, bool bGenerated);
	bool CanSave() const { return !Draft.TrimStartAndEnd().IsEmpty(); }
	void Cursor(int32 Step);
	void Move(EGloamKey Direction);
	void Shift() { bUpper = !bUpper; }
	bool Write(TCHAR Letter);
	bool Remove(bool bAhead = false);
	TCHAR Glyph(int32 Id) const;
	void Draw(FGloamGui& G, EGloamHeroClass Hero) const;
private:
	void Capitalize();
};
