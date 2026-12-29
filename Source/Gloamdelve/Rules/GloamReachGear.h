#pragma once
#include "Rules/GloamArmoury.h"
#include "Rules/GloamArsenal.h"

namespace GloamReachGear
{
	void AddWeapons(TArray<GloamArsenal::FWeapon>& Rows);
	void AddBases(TArray<FGloamItemBase>& Rows);
	void AddKinds(TArray<FGloamKindRow>& Rows);
	void AddOffhands(TArray<FGloamOffhandRow>& Rows);
	void AddClothes(TArray<FGloamClothRow>& Rows);
	void AddClothFamilies(TArray<FGloamClothFamily>& Rows);
	void AddJewels(TArray<FGloamJewelRow>& Rows);
	void AddSets(TArray<FGloamSetRow>& Rows);
	void AddNames(TArray<FGloamNamedRow>& Rows);
	void AddPairs(TArray<FGloamPairRow>& Rows);
	void AddFittings(TMap<FName,FName>& Fittings);
}
