// Shared by the files of Rules/GloamLife.h only.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"

namespace GloamLifeInner
{
	struct FOne
	{
		FName Id;
		float Weight = 1.f;
	};

	uint32 Seed(const FGloamHeroSave& Hero, const TCHAR* What, int32 At);              // belongs to the hero: loading again rolls the same
	TArray<FName> Deal(FRandomStream& Rng, TArray<FOne> From, int32 HowMany);          // by weight, none twice
	void SetAside(FGloamLife& Life, const TCHAR* Part, FName Name, int32 Number);
	bool IsHabitLevel(int32 Level);
	bool IsMemory(FName Id);
}
