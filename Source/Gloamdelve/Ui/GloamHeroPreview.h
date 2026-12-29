// Inspect a calling and its spells before committing a hero to a save slot.
#pragma once

#include "GloamTypes.h"

class FGloamGui;
struct FSlateBrush;

namespace GloamHeroPreview
{
	inline constexpr int32 SkillBase = 200;
	inline constexpr int32 ChooseId = 220;
	inline constexpr int32 ToggleId = 221;
	inline constexpr int32 ModelId = 222;
	inline constexpr int32 StudyId = 223;
	enum class EStudy : uint8 { Overview, Paths, Masteries };
	constexpr EStudy NextStudy(EStudy Page)
	{
		return Page == EStudy::Overview ? EStudy::Paths : Page == EStudy::Paths ? EStudy::Masteries : EStudy::Overview;
	}
	inline constexpr int32 Columns = 4;
	inline constexpr int32 Cards = GloamConst::ClassSpellCount;
	inline bool IsSkill(int32 Id) { return Id >= SkillBase && Id < SkillBase + Cards; }
	void Draw(FGloamGui& G, EGloamHeroClass Which, int32 Skill, bool bAttack, const TCHAR* Style, const TCHAR* Resource, const FSlateBrush* Live, EStudy Study);
}
