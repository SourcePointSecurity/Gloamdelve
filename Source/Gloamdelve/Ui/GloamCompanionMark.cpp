#include "Ui/GloamCompanionMark.h"

#include "Foes/GloamCompanion.h"
#include "Rules/GloamFast.h"
#include "Ui/GloamWidgets.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void GloamCompanionMark::Draw(FGloamGui& G, const UObject* WorldContext)
{
	using namespace GloamStyle;
	const AGloamCompanion* Friend = AGloamCompanion::With(WorldContext);
	if (!Friend) { return; }
	const bool bDown = !Friend->IsUp();
	const float Share = Friend->HealthFraction();
	if (!bDown && Share > 0.95f) { return; }                // nothing to say
	const APlayerController* Player = Friend->GetWorld()->GetFirstPlayerController();
	FVector2D Pixels;
	const FVector Over = Friend->GetActorLocation() + FVector(0.0, 0.0, AGloamCompanion::HalfHeight(Friend->GetWho()) + 34.0);
	if (!GloamFast::ToPixels(Player, Over, Pixels)) { return; }
	const FVector2f At = G.FromPixels(Pixels);
	if (At.X < -60.f || At.Y < -60.f || At.X > G.Wide + 60.f || At.Y > G.High + 60.f) { return; }
	if (!bDown)
	{
		const FSlateRect Bar = Box(At.X - 27.f, At.Y - 3.f, 54.f, 5.f);
		G.Rect(Grow(Bar, 1.5f), WithAlpha(Night, 0.75f));
		G.Rect(FSlateRect(Bar.Left, Bar.Top, Bar.Left + (Bar.Right - Bar.Left) * Share, Bar.Bottom), Teal);
		return;
	}
	G.Disc(At, 21.f, WithAlpha(Night, 0.8f));
	G.Arc(At, 19.f, 0.f, 360.f, BrassDim, 3.f);
	const float Help = FMath::Clamp(Friend->HelpShare(), 0.f, 1.f);
	if (Help > 0.f) { G.Arc(At, 19.f, 0.f, 360.f * Help, Amber, 4.f); }
	G.Fit(Box(At.X - 18.f, At.Y - 14.f, 36.f, 28.f), FString::FromInt(FMath::CeilToInt32(Friend->DownLeft())), 18.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
}
