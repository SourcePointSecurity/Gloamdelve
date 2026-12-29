// A quick follow-up for the enemy held with R3. All timing comes from actual hits.
#pragma once
class AGloamWizard;
class AGloamFoe;
class FGloamGui;
class UGloamHero;
struct FGloamHandTurn;

namespace GloamReactionCue
{
	void Draw(FGloamGui& G, const AGloamWizard& Wizard, const AGloamFoe& Foe, const UGloamHero& Hero,
		const FGloamHandTurn& Hand, float Middle, float Top);
}
