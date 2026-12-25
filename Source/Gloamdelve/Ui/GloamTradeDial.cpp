#include "Ui/GloamTradeDial.h"

#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "Hero/GloamTradeHands.h"
#include "Rules/GloamKitchen.h"
#include "Ui/GloamWidgets.h"
#include "World/GloamListening.h"
#include "World/GloamTracks.h"
#include "World/GloamTradePlaces.h"
#include "World/GloamTradesHand.h"
#include "GameFramework/PlayerController.h"

namespace GloamTradeDialLocal
{
	constexpr float AbovePrompt = 224.f;                // from the lower edge, like the prompt itself at 170

	void Ring(FGloamGui& G, float Share, const FString& Name, const FLinearColor& Colour)
	{
		using namespace GloamStyle;
		const FVector2f C(G.Wide * 0.5f, G.High - 196.f);
		G.Disc(C, 46.f, FLinearColor(0.006f, 0.008f, 0.010f, 0.82f));
		G.Arc(C, 38.f, 0.f, 360.f, BrassDim, 7.f);
		G.Arc(C, 38.f, 0.f, 360.f * Share, Colour, 7.f);
		G.Shadowed(C.X, C.Y + 54.f, Name, 20.f, Ink, EGloamAlign::Centre);
	}

	// Who is behind the wall: a figure that lies, one that stands, one that stands with a crest. Three shapes, not three colours.
	void Heard(FGloamGui& G, const AGloamListening& Ear, const AGloamWizard& Wizard)
	{
		using namespace GloamStyle;
		const APlayerController* Player = Cast<APlayerController>(Wizard.GetController());
		if (!Player) { return; }
		G.Alpha = 0.85f * Ear.Strength();
		for (const AGloamListening::FShape& One : Ear.GetShapes())
		{
			FVector2D Pixels;
			if (!Player->ProjectWorldLocationToScreen(One.At, Pixels, true)) { continue; }
			const FVector2f C = G.FromPixels(Pixels);
			if (C.X < -60.f || C.X > G.Wide + 60.f || C.Y < -60.f || C.Y > G.High + 60.f) { continue; }
			const FLinearColor Tone(0.62f, 0.72f, 1.f);
			if (One.Who == AGloamListening::EWho::Sleeps)
			{
				G.Plate(Box(C.X - 26.f, C.Y - 6.f, 44.f, 16.f), WithAlpha(Tone, 0.35f), Tone, 7.f);
				G.Disc(FVector2f(C.X + 27.f, C.Y + 1.f), 9.f, WithAlpha(Tone, 0.6f));
				continue;
			}
			const bool bLeads = One.Who == AGloamListening::EWho::Leads;
			const float S = bLeads ? 1.35f : 1.f;
			G.Plate(Box(C.X - 11.f * S, C.Y - 18.f * S, 22.f * S, 42.f * S), WithAlpha(Tone, 0.35f), Tone, 7.f, CutTL | CutTR);
			G.Disc(FVector2f(C.X, C.Y - 28.f * S), 9.f * S, WithAlpha(Tone, 0.7f));
			if (bLeads) { G.Path({ { C.X - 14.f, C.Y - 52.f }, { C.X - 7.f, C.Y - 66.f }, { C.X, C.Y - 54.f }, { C.X + 7.f, C.Y - 66.f }, { C.X + 14.f, C.Y - 52.f } }, Amber, 3.f); }
		}
		G.Alpha = 1.f;
	}

	// The hand feels the catch: the picture only tells how close he is, the same that the motor says, and never which way to turn.
	void Lock(FGloamGui& G, const UGloamTradeHands& Hands)
	{
		using namespace GloamStyle;
		const GloamLockFeel::FPick& Pick = Hands.GetPick();
		const float R = 104.f;
		const FVector2f C(G.Wide * 0.5f, G.High - 262.f);
		G.Disc(C, R + 26.f, FLinearColor(0.006f, 0.008f, 0.010f, 0.86f));
		G.Arc(C, R + 24.f, 0.f, 360.f, Brass, 3.f);
		for (int32 Tick = 0; Tick < 24; ++Tick) { G.Line(Around(C, R + 8.f, Tick * 15.f), Around(C, R + 17.f, Tick * 15.f), BrassDim, 2.f); }
		// Light grows with the hum.
		G.Disc(C, 30.f + 26.f * Pick.Hum(), FLinearColor(1.f, 0.58f, 0.22f, 0.10f + 0.5f * Pick.Hum()));
		if (Pick.IsTurned())
		{
			G.Line(Around(C, 18.f, Pick.Angle()), Around(C, R, Pick.Angle()), FMath::Lerp(Ink, Amber, Pick.Hum()), 6.f);
			G.Disc(Around(C, R, Pick.Angle()), 8.f, FMath::Lerp(Ink, Amber, Pick.Hum()));
		}
		const int32 Catches = Pick.Lock().Catches;
		for (int32 At = 0; At < Catches; ++At)
		{
			const FVector2f Dot(C.X + (At - (Catches - 1) * 0.5f) * 30.f, C.Y + R + 50.f);
			if (At < Pick.Done()) { G.Disc(Dot, 10.f, Teal); }
			else { G.Arc(Dot, 9.f, 0.f, 360.f, Brass, 3.f); }
		}
		for (int32 At = 0; At < GloamLockFeel::MostMisses; ++At)
		{
			const FVector2f Dot(C.X - R - 54.f, C.Y + (At - 1) * 30.f);
			const FLinearColor Colour = At < Pick.Misses() ? Coral : BrassDim;
			G.Line(Dot + FVector2f(-8.f, -8.f), Dot + FVector2f(8.f, 8.f), Colour, 4.f);
			G.Line(Dot + FVector2f(-8.f, 8.f), Dot + FVector2f(8.f, -8.f), Colour, 4.f);
		}
		const FString How = G.bPad ? TEXT("Hold A. Turn the right stick slowly, and let it go where it hums most") : TEXT("Hold E. Turn the mouse round slowly, and let go of E where it glows most");
		const float Half = G.Measure(How, 19.f).X * 0.5f + 18.f;
		G.Plate(FSlateRect(C.X - Half, C.Y - R - 70.f, C.X + Half, C.Y - R - 34.f), FLinearColor(0.006f, 0.008f, 0.010f, 0.80f), BrassDim, 8.f);
		G.Shadowed(C.X, C.Y - R - 64.f, How, 19.f, Ink, EGloamAlign::Centre);
	}
}

bool GloamTradeDial::HidesPrompt(const UObject* WorldContext) { const UGloamTradeHands* Hands = UGloamTradeHands::Get(WorldContext); return Hands && Hands->IsWorking(); }

void GloamTradeDial::Draw(FGloamGui& G, const UObject* WorldContext, bool bPrompt)
{
	using namespace GloamStyle;
	if (const UGloamTradeHands* Hands = UGloamTradeHands::Get(WorldContext); Hands && Hands->IsWorking())
	{
		if (Hands->GetWork().bLock) { GloamTradeDialLocal::Lock(G, *Hands); }
		else { GloamTradeDialLocal::Ring(G, Hands->Share(), Hands->GetWork().Name.ToString(), Amber); }
		return;
	}
	const AGloamWizard* Wizard = AGloamWizard::Find(WorldContext);
	if (!Wizard) { return; }
	const FLinearColor Quiet(0.62f, 0.72f, 1.f);
	if (const AGloamListening* Ear = AGloamListening::Find(WorldContext))
	{
		if (Ear->GetShapes().Num() > 0) { GloamTradeDialLocal::Heard(G, *Ear, *Wizard); }
		else if (!bPrompt && Ear->StoodShare() > 0.15f) { GloamTradeDialLocal::Ring(G, Ear->StoodShare(), TEXT("Listening"), Quiet); }
	}
	const AGloamTracks* Tracks = AGloamTracks::Find(WorldContext);
	if (Tracks && Tracks->CalmShare() > 0.f) { GloamTradeDialLocal::Ring(G, Tracks->CalmShare(), TEXT("It lets you stay"), FLinearColor(0.45f, 1.f, 0.6f)); return; }
	if (!bPrompt) { return; }
	const AGloamTradePlaces* Places = AGloamTradePlaces::Find(WorldContext);
	AGloamTradePlaces::FSays Says;
	if (!(Places && Places->Describe(*Wizard, Says)) && !(Tracks && Tracks->Describe(*Wizard, Says.Name, Says.Gives, Says.Needs, Says.Colour))) { return; }
	const FString Name = Says.Name.ToString(), Gives = Says.Gives.ToString(), Needs = Says.Needs.ToString();
	const float Room = FMath::Clamp(FMath::Max3(G.Measure(Name, 22.f, EGloamFace::Bold).X, G.Measure(Gives, 19.f).X, G.Measure(Needs, 17.f).X), 260.f, 620.f);
	const int32 Lines = FMath::Max(1, G.Wrap(Gives, 19.f, Room).Num());
	const float High = 46.f + Lines * G.LineHigh(19.f) + (Needs.IsEmpty() ? 12.f : 38.f);
	const float Bottom = G.High - GloamTradeDialLocal::AbovePrompt;
	const FSlateRect R((G.Wide - Room) * 0.5f - 24.f, Bottom - High, (G.Wide + Room) * 0.5f + 24.f, Bottom);
	G.Plate(R, FLinearColor(0.006f, 0.008f, 0.010f, 0.84f), Says.Colour, 14.f, CutTL | CutBR);
	// The sign of the trade hangs on the left edge of the plate.
	if (const FName Sign(*(TEXT("T_Icon_Trade_") + Says.Trade.ToString())); !Says.Trade.IsNone() && G.HasPicture(Sign))
	{
		const float Half = 38.f, Y = (R.Top + R.Bottom) * 0.5f;
		G.Picture(Sign, FString(), FSlateRect(R.Left - Half * 1.6f, Y - Half, R.Left + Half * 0.4f, Y + Half), FLinearColor::White);
	}
	G.Fit(FSlateRect(R.Left + 24.f, R.Top + 8.f, R.Right - 24.f, R.Top + 42.f), Name, 22.f, Says.Colour, EGloamAlign::Centre, EGloamFace::Bold);
	G.ParaIn(FSlateRect(R.Left + 24.f, R.Top + 44.f, R.Right - 24.f, R.Bottom - (Needs.IsEmpty() ? 8.f : 34.f)), Gives, 19.f, Ink);
	if (!Needs.IsEmpty()) { G.Fit(FSlateRect(R.Left + 24.f, R.Bottom - 34.f, R.Right - 24.f, R.Bottom - 8.f), Needs, 17.f, InkDim, EGloamAlign::Centre); }
}

void GloamTradeDial::Flasks(FGloamGui& G, const UObject* WorldContext, float X, float Y, float Pitch, int32 Tonics)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(WorldContext);
	if (!Hero) { return; }
	const TArray<FName>& Flasks = FGloamTradesHand::Of(*Hero).Flasks;
	// The right one is drunk first, and the first brew is the next to be drunk.
	for (int32 At = 0; At < FMath::Min(Flasks.Num(), Tonics); ++At)
	{
		const GloamKitchen::FMeal* Brew = GloamKitchen::FindMeal(Flasks[At]);
		const GloamKitchen::FFood* Food = Brew ? GloamKitchen::FindFood(Brew->First) : nullptr;
		if (!Food) { continue; }
		const float Vx = X + (Tonics - 1 - At) * Pitch;
		G.Rect(FSlateRect(Vx - 9.f, Y + 17.f, Vx + 9.f, Y + 37.f), Food->Colour);
		G.Line(FVector2f(Vx - 9.f, Y + 27.f), FVector2f(Vx + 9.f, Y + 27.f), GloamStyle::Night, 2.f);      // a band as well: not by colour alone
	}
}
