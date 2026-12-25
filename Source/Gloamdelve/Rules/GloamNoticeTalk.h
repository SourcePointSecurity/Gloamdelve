// Which of the eight kinds of answers one was (6-F5). Between the stories and the remarks, so that neither has to know the other.
#pragma once

#include "Rules/GloamNotice.h"
#include "Rules/GloamStoryCore.h"

namespace GloamNotice
{
	inline FName OfStory(const GloamStoryCore::FStory* Story, const GloamStoryCore::FOffer* Offer)
	{
		using GloamStoryCore::EDo;
		if (!Story || !Offer || Offer->Answer < 0 || Offer->Answer >= static_cast<int>(Story->Answers.size())) { return TEXT("Answer"); }
		const GloamStoryCore::FAnswer& Answer = Story->Answers[Offer->Answer];
		FSaid Said;
		Said.Filings = Offer->Filings;
		Said.Tonics = Offer->Tonics;
		Said.Health = Offer->Health;
		for (const GloamStoryCore::FNeed& Need : Answer.Needs) { Said.bTrade = Said.bTrade || Need.Kind == GloamStoryCore::ENeed::Trade; }
		for (const GloamStoryCore::FDo& One : Answer.Does)
		{
			switch (One.Verb)
			{
			case EDo::Fight: case EDo::Elite: Said.bFight = true; break;
			case EDo::Loot: case EDo::Chest: case EDo::Lens: case EDo::Parts: case EDo::Tonic: case EDo::Filings: Said.bGains = Said.bGains || One.Amount > 0; break;
			case EDo::Person: case EDo::Power: case EDo::Trust: Said.bKind = Said.bKind || One.Amount >= 0; break;
			default: break;
			}
		}
		Said.bLater = !Answer.Plants.empty();
		return OfAnswer(Said);
	}
}
