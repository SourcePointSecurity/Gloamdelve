#include "Ui/GloamPowerMarks.h"

#include "GloamFoe.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Rules/GloamFast.h"
#include "Rules/GloamStanding.h"
#include "Ui/GloamWidgets.h"
#include "World/GloamPowers.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace GloamPowerMarksLocal
{
	using GloamPowerRules::EPower;

	constexpr float SleeperReach = 1500.f;      // of those who have not seen the hero: while there is still a choice
	constexpr float Over = 58.f;                // above the head, over the health bar

	// Two short strokes under a mark: this one lets him pass. One tooth: it has turned on him.
	void Peace(FGloamGui& G, const FVector2f& At, float Size, const FLinearColor& Colour)
	{
		for (const float Side : { -1.f, 1.f }) { G.Line(At + FVector2f(Side * Size * 0.25f, Size * 1.5f), At + FVector2f(Side * Size * 1.05f, Size * 1.5f), Colour, 3.f); }
	}
}

void GloamPowerMarks::Mark(FGloamGui& G, const FVector2f& At, float Size, GloamPowerRules::EPower Power, float A)
{
	using GloamPowerRules::EPower;
	using namespace GloamStyle;
	const FLinearColor Colour = WithAlpha(GloamStanding::Colour(Power), A);
	const FLinearColor Dark = WithAlpha(Night, 0.85f * A);
	switch (Power)
	{
	case EPower::Office:
	{
		// A square seal with a bar and a stop: stamped, signed.
		G.Rect(Box(At.X - Size - 2.f, At.Y - Size - 2.f, Size * 2.f + 4.f, Size * 2.f + 4.f), Dark);
		G.Rect(Box(At.X - Size, At.Y - Size, Size * 2.f, Size * 2.f), Colour);
		G.Rect(Box(At.X - Size * 0.6f, At.Y - Size * 0.55f, Size * 1.2f, Size * 0.4f), Dark);
		G.Rect(Box(At.X - Size * 0.2f, At.Y + Size * 0.1f, Size * 0.4f, Size * 0.5f), Dark);
		break;
	}
	case EPower::Choir:
	{
		// A ring with a drop in it: an open mouth, and the water.
		G.Disc(At, Size * 1.1f + 2.f, Dark);
		G.Band(At, Size * 0.72f, Size * 1.1f, 0.f, 360.f, Colour);
		const FVector2f Drop[] = { At + FVector2f(0.f, -Size * 0.55f), At + FVector2f(Size * 0.34f, Size * 0.12f), At + FVector2f(0.f, Size * 0.5f), At + FVector2f(-Size * 0.34f, Size * 0.12f) };
		G.Poly(Drop, Colour);
		break;
	}
	case EPower::Hands:
	{
		// An arrowhead pointing down, split in two: here, and each for himself.
		const FVector2f Under[] = { At + FVector2f(-Size * 1.35f, -Size - 2.f), At + FVector2f(Size * 1.35f, -Size - 2.f), At + FVector2f(0.f, Size * 1.3f + 2.f) };
		G.Poly(Under, Dark);
		const FVector2f LeftHalf[] = { At + FVector2f(-Size * 1.1f, -Size * 0.85f), At + FVector2f(-Size * 0.16f, -Size * 0.85f), At + FVector2f(-Size * 0.16f, Size * 0.75f) };
		const FVector2f RightHalf[] = { At + FVector2f(Size * 0.16f, -Size * 0.85f), At + FVector2f(Size * 1.1f, -Size * 0.85f), At + FVector2f(Size * 0.16f, Size * 0.75f) };
		G.Poly(LeftHalf, Colour);
		G.Poly(RightHalf, Colour);
		break;
	}
	default:
		break;
	}
}

void GloamPowerMarks::Draw(FGloamGui& G, const UObject* WorldContext)
{
	using namespace GloamPowerMarksLocal;
	using namespace GloamStyle;
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	const AGloamWizard* Hero = AGloamWizard::Find(WorldContext);
	if (!Mode || !Hero || Mode->IsAtMooring() || !UGloamPowers::IsOn()) { return; }
	const APlayerController* Player = Hero->GetWorld()->GetFirstPlayerController();
	const FVector Here = Hero->GetActorLocation();

	const auto One = [&](const AGloamFoe& Foe)
	{
		const EPower Power = GloamStanding::OfKind(Foe.GetKind());
		if (Power >= EPower::Count) { return; }
		const EGloamDuty Duty = Foe.GetDuty();
		// An ordinary foe that is up and after him needs no letter of introduction.
		if (Duty == EGloamDuty::None && Foe.IsAwake() && !Foe.IsUnaware()) { return; }
		const double Far = FVector::DistSquared2D(Here, Foe.GetActorLocation());
		if (Far > FMath::Square(Duty == EGloamDuty::War || Duty == EGloamDuty::Hunter ? 2600.0 : static_cast<double>(SleeperReach))) { return; }
		FVector2D Pixels;
		if (!GloamFast::ToPixels(Player, Foe.GetActorLocation() + FVector(0.0, 0.0, Foe.GetSimpleCollisionHalfHeight() + Over), Pixels)) { return; }
		FVector2f At = G.FromPixels(Pixels);
		At.Y -= Foe.IsElite() ? 46.f : 12.f;
		if (At.X < -40.f || At.Y < -40.f || At.X > G.Wide + 40.f || At.Y > G.High + 40.f) { return; }
		const bool bLoud = Duty != EGloamDuty::None;
		const float Size = bLoud ? 11.f : 8.f;
		Mark(G, At, Size, Power, bLoud ? 1.f : 0.6f);
		if (Duty == EGloamDuty::Peace) { Peace(G, At, Size, Teal); }
		else if (Duty == EGloamDuty::Helper) { G.Arc(At, Size * 1.9f, 0.f, 360.f, Teal, 3.f); }
		else if (Duty == EGloamDuty::Angry || Duty == EGloamDuty::Hunter)
		{
			const FVector2f Tooth[] = { At + FVector2f(-Size * 0.6f, Size * 1.45f), At + FVector2f(Size * 0.6f, Size * 1.45f), At + FVector2f(0.f, Size * 2.2f) };
			G.Poly(Tooth, Coral);
		}
	};
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && !Foe->IsBuried() && Foe->MayBeLocked()) { One(*Foe); }
	}
	for (const TWeakObjectPtr<AGloamCreature>& Entry : AGloamCreature::HeroSide(Hero->GetWorld()))
	{
		const AGloamFoe* Friend = Cast<AGloamFoe>(Entry.Get());
		if (Friend && Friend->IsUp()) { One(*Friend); }
	}

	const UGloamPowers* Powers = UGloamPowers::Get(WorldContext);
	UGloamPowers::FShown War;
	if (!Powers || !Powers->ShowWar(War)) { return; }
	// Both bars begin in the middle, so the longer one is seen without reading anything.
	const float Middle = G.Wide * 0.5f;
	const float A = War.Near;
	constexpr float Long = 190.f;
	G.Rect(Box(Middle - Long - 14.f, 16.f, Long * 2.f + 28.f, 14.f), WithAlpha(Night, 0.7f * A));
	for (int32 s = 0; s < 2; ++s)
	{
		const float Side = s == 0 ? -1.f : 1.f;
		const float Reach = Long * War.Health[s];
		const float Inner = Middle + Side * 4.f;
		const FLinearColor Colour = WithAlpha(GloamStanding::Colour(War.Side[s]), A);
		G.Rect(s == 0 ? FSlateRect(Inner - Reach, 19.f, Inner, 27.f) : FSlateRect(Inner, 19.f, Inner + Reach, 27.f), Colour);
		Mark(G, FVector2f(Middle + Side * (Long + 32.f), 23.f), 11.f, War.Side[s], A);
		if (War.Age < 8.f)
		{
			G.Shadowed(Middle + Side * (Long + 54.f), 12.f, GloamStanding::Title(War.Side[s]).ToString(), 18.f, Colour, s == 0 ? EGloamAlign::Right : EGloamAlign::Left, EGloamFace::Bold);
		}
	}
}
