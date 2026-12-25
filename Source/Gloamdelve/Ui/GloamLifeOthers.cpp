#include "Ui/GloamLifeOthers.h"

#include "GloamTypes.h"
#include "Rules/GloamHire.h"
#include "Rules/GloamStanding.h"
#include "Ui/GloamLifePages.h"

#define LOCTEXT_NAMESPACE "GloamLifeOthers"

namespace GloamLifeOthersLocal
{
	constexpr int32 Room = 6;                               // lines on that plate

	FText Mood(GloamStanding::EMood How, const FText& Name)
	{
		using EMood = GloamStanding::EMood;
		return FText::Format(How == EMood::Hunted ? LOCTEXT("Hunted", "Hunted by {0}") : How == EMood::Disliked ? LOCTEXT("Disliked", "Disliked by {0}")
			: How == EMood::Trusted ? LOCTEXT("Trusted", "Trusted by {0}") : LOCTEXT("Known", "Let pass by {0}"), Name);
	}

	void Lines(const FGloamHeroSave& Hero, TArray<GloamLifePages::FLine>& Out)
	{
		using EPower = GloamStanding::EPower;
		TArray<EPower> Who;
		for (int32 Index = 0; Index < static_cast<int32>(EPower::Count); ++Index)
		{
			if (GloamStanding::Mood(Hero, static_cast<EPower>(Index)) != GloamStanding::EMood::Stranger) { Who.Add(static_cast<EPower>(Index)); }
		}
		Who.StableSort([&Hero](EPower A, EPower B) { return FMath::Abs(GloamStanding::Get(Hero, A)) > FMath::Abs(GloamStanding::Get(Hero, B)); });
		// Who works for him first: the plate shows the first lines only, and the powers can wait.
		const int32 Hired = Hero.Hire.Here.Num();
		for (int32 Index = 0; Index < Hired; ++Index)          // one line each: two names side by side would be too small to read
		{
			GloamLifePages::FLine One;
			One.Name = Index == 0 ? LOCTEXT("Hired", "On your pay") : FText::GetEmpty();
			One.Value = GloamHire::NameOf(Hero.Hire.Here[Index]);
			Out.Insert(One, Index);
		}
		for (int32 Index = 0; Index < Who.Num() && Out.Num() < Room; ++Index)
		{
			GloamLifePages::FLine& One = Out.AddDefaulted_GetRef();
			One.Name = Index == 0 ? LOCTEXT("Powers", "Below") : FText::GetEmpty();
			One.Value = Mood(GloamStanding::Mood(Hero, Who[Index]), GloamStanding::Name(Who[Index]));
		}
	}
}

void GloamLifeOthers::Introduce() { GloamLifePages::AlsoShow(&GloamLifeOthersLocal::Lines); }

#undef LOCTEXT_NAMESPACE
