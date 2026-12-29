// Satchel search is an index over the existing cells. It never sorts the
// player's inventory, marks items seen, or changes the equipped build.
#pragma once
#include "GloamTypes.h"

class UGloamHero;

class FGloamGearFinder
{
public:
	enum EFilter : uint8
	{
		All, Damage, Toughness, Stars, Favoured, Weapons, Shields, Armour, Jewellery,
		Sets, Rare, Locked, Count
	};
	struct FMatch
	{
		int32 Index = INDEX_NONE;
		EGloamSlot Slot = EGloamSlot::None;
		float Score = 0.f;
	};
	void Open(const UGloamHero& Who, int32 From);
	void Close() { bOpen = false; }
	bool Active() const { return bOpen; }
	EFilter Filter() const { return Choice; }
	int32 Total(EFilter Id) const { return Matches[Id].Num(); }
	int32 Position() const { return Current; }
	FMatch Selected() const { return Matches[Choice].IsValidIndex(Current) ? Matches[Choice][Current] : FMatch(); }
	bool Includes(int32 Index) const;
	bool Pick(int32 Index);
	void Group(int32 Which);
	void Next(int32 Step);
	static const TCHAR* Name(EFilter Filter);
	static const TCHAR* Tip(EFilter Filter);
private:
	TArray<FMatch> Matches[Count];
	bool bOpen = false;
	EFilter Choice = All;
	int32 Current = INDEX_NONE;
};
