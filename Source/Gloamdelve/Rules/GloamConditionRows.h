// The rows of the conditions. Private to GloamConditions.cpp and the file with the rows.
#pragma once

#include "Rules/GloamConditions.h"

namespace GloamConditionRows
{
	void Fill(TArray<GloamConditions::FRow>& R);
	void FillLands(TArray<GloamConditions::FRow>& R);      // of the Salt Stair and the Rootwell, after the others
	void FillAtlas(TArray<GloamConditions::FRow>& R);
}
