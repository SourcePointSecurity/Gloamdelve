// Gear for the outer coast. No lookups into the global item tables during construction.
#pragma once
#include "Rules/GloamArmoury.h"
#include "Rules/GloamArsenal.h"

namespace GloamVigil
{
	void AddWeapons(TArray<GloamArsenal::FWeapon>& Rows);
	void AddBases(TArray<FGloamItemBase>& Rows);
	void AddKinds(TArray<FGloamKindRow>& Rows);
	void AddOffhands(TArray<FGloamOffhandRow>& Rows);
	void AddClothes(TArray<FGloamClothRow>& Rows);
	void AddSets(TArray<FGloamSetRow>& Rows);
	void AddNames(TArray<FGloamNamedRow>& Rows);
	void Extend(uint64& Mask);
	FName Fitting(FName Base);
	void Apply(FGloamWorks& Out, const FGloamArmWork& Work);
}
