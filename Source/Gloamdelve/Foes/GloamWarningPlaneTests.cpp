#include "Foes/GloamWarningPlane.h"
#include "Ui/GloamBossTitle.h"
#include "Ui/GloamInteractionLayout.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamVisibilityTests
{
	struct FCount
	{
		int32 Surfaces = 0;
		int32 Corners = 0;
		int32 Titles = 0;
		int32 Prompts = 0;
	};

	const TCHAR* Exercise(FCount& Count)
	{
		using namespace GloamWarningPlane;
		FGloamFloorInfo Floor;
		Floor.Floor = 18;
		Floor.Width = 31;
		Floor.Height = 31;
		Floor.Start = FIntPoint(4, 6);
		Floor.Exit = FIntPoint(19, 6);
		Floor.MoreExits.Add(FIntPoint(9, 12));
		Floor.MoreExits.Add(FIntPoint(24, 27));
		const FVector Plate = Floor.CellToWorld(Floor.Start) + FVector(0., 0., 3.);
		const FVector Door = Floor.CellToWorld(Floor.Exit) + FVector(0., 0., 3.);
		const FVector Clear = Floor.CellToWorld(FIntPoint(13, 21)) + FVector(0., 0., 3.);
		auto Dot = [](const FVector& At) { return FMark{ At, At, 120.f, false }; };
		auto Check = [&](const FMark& Mark, float Expected)
		{
			++Count.Surfaces;
			return Mark.ExtraLift(Floor) == Expected;
		};
		if (!Check(Dot(Clear), 0.f) || !Check(Dot(Plate), Arrival) || !Check(Dot(Door), Hatch)
			|| !Check({ Plate, Plate, 30.f, true }, Arrival) || !Check({ Door, Plate, 30.f, true }, Hatch))
		{
			return TEXT("A mark disappeared under an entrance or rose above plain stone");
		}
		for (const FIntPoint& Other : Floor.MoreExits)
		{
			const FVector Centre = Floor.CellToWorld(Other);
			if (!Check(Dot(Centre), Hatch) || !Check({ Clear, Centre, 40.f, true }, Hatch))
			{
				return TEXT("A second or third way down hid a warning");
			}
		}
		const FVector A = Plate + FVector(-900., 220., 0.);
		const FVector B = Plate + FVector(900., 220., 0.);
		if (!Check(Dot(Plate + FVector(300., 0., 0.)), Arrival) || !Check(Dot(Plate + FVector(301., 0., 0.)), 0.f)
			|| !Check({ A, B, 40.f, true }, Arrival) || !Check({ B, A, 39.f, true }, 0.f)
			|| !Check({ Plate + FVector(-900., 0., 0.), Plate + FVector(-181., 0., 0.), 40.f, true }, 0.f)
			|| !Check({ A, Plate + FVector(-1., 220., 0.), 40.f, true }, 0.f))
		{
			return TEXT("Circle edge, stripe end or stripe corner chose the wrong warning surface");
		}
		Floor.Floor = 0;
		if (!Check(Dot(Plate), 0.f)) { return TEXT("Unloaded map changed mark depth"); }

		const FMark Across{ Plate, Door, 72.f, true };
		for (const FMark& Mark : { Dot(Plate), Dot(Door), Across, FMark{ Clear, Door, 24.f, true } })
		for (const float Lift : { Arrival, Arrival + 2.76f, Hatch, Hatch + 2.76f })
		for (const double High : { 480., 850., 1200., 1800., 3200. })
		for (const double X : { -840., -400., 0., 550., 1200. })
		for (const double Y : { -820., 0., 950. })
		{
			const FVector Eye = Mark.From + FVector(X, Y, High);
			const FMark Image = Mark.Raised(Eye, Lift);
			if (FMath::Abs(Image.From.Z - Mark.From.Z - Lift) > .0001 || Image.Radius <= 0.f || Image.bLine != Mark.bLine)
			{
				return TEXT("Raised warning lost its height or dimensions");
			}
			const FVector Along = Mark.bLine ? (Mark.To - Mark.From).GetSafeNormal2D() : FVector::ForwardVector;
			const FVector Side(-Along.Y, Along.X, 0.);
			for (const double Sign : { -1., 1. })
			for (const bool bFar : { false, true })
			{
				const FVector Normal = (Mark.bLine || bFar ? Side : Along) * Sign;
				const FVector Before = (bFar ? Mark.To : Mark.From) + Normal * Mark.Radius;
				const FVector After = (bFar ? Image.To : Image.From) + Normal * Image.Radius;
				// Extend the ray through the image back to the danger plane.
				const FVector Ground = Eye + (After - Eye) * ((Eye.Z - Before.Z) / (Eye.Z - After.Z));
				if (!Before.Equals(Ground, .001)) { return TEXT("Lifting a warning moved its on-screen danger boundary"); }
				++Count.Corners;
			}
		}
		const FMark Normal = Across.Raised(Plate, 1.2f);
		if (Normal.Radius != Across.Radius || FVector::DistSquared2D(Normal.From, Plate) > .001
			|| FVector::DistSquared2D(Normal.To, Door) > .001)
		{
			return TEXT("Ordinary mark changed shape");
		}

		using namespace GloamBossTitle;
		for (const float Width : { 800.f, 899.f, 900.f, 1024.f, 1280.f, 1440.f, 1920.f, 3440.f })
		for (const bool bEntrance : { false, true })
		for (const bool bSame : { false, true })
		for (const bool bNamed : { false, true })
		{
			const bool bCombined = AtBar(Width, bEntrance, bSame, bNamed);
			if (bCombined != (Width >= 900.f && bEntrance && bSame && bNamed))
			{
				return TEXT("Missing entrance, duplicate title, or unrelated banner suppressed");
			}
			++Count.Titles;
		}
		for (const float Width : { 1280.f, 1440.f, 1536.f, 1920.f, 2160.f, 2560.f, 3840.f })
		for (const bool bEntrance : { false, true })
		for (const bool bBoss : { false, true })
		for (const bool bOmen : { false, true })
		{
			const bool bUseTop = AbovePlay(Width, bEntrance, bBoss, bOmen);
			if (bUseTop != (Width >= 1440.f && !bEntrance && !bBoss && !bOmen))
			{
				return TEXT("Opening card used a lane already occupied by a boss or omen");
			}
			// The mission uses 384 on the right. Five two-line toasts
			// stack up from y=540. Lock-on needs four extra units above.
			if (bUseTop && (Width * .5f - OpeningHalf(Width) < 400.f || OpeningHalf(Width) < 288.f
				|| OpeningTop + OpeningHeight > 540.f - 4.f * 44.f - 5.f * 24.f - 8.f
				|| OpeningLock - 4.f < OpeningTop + OpeningHeight + 8.f || OpeningLock + 52.f > 276.f))
			{
				return TEXT("Opening obscured a mission, toast, lock-on or upper warning rim");
			}
			++Count.Titles;
		}
		float Prior = 1.f;
		for (int32 Frame = 0; Frame <= 120; ++Frame)
		{
			const float Value = Emphasis(Frame / 120.f);
			if (Value < 0.f || Value > Prior || (Frame <= 90 && Value != 1.f) || (Frame == 120 && Value != 0.f))
			{
				return TEXT("Boss title changed too early or stayed large after the entrance");
			}
			Prior = Value;
		}
		using namespace GloamInteractionLayout;
		// The lower edge of the barrel in the live late-guard capture was
		// 130 units above the bottom of a 1080p frame. Leave it exposed,
		// with breathing room above XP and below the material pickup line.
		if (PromptAboveBase + HalfHeight > 124.f
			|| PromptAboveBase - HalfHeight < XpAboveBase + XpHalfHeight + 8.f
			|| PartsAboveBase(true) - 29.f < PromptAboveBase + HalfHeight + 8.f
			|| PartsAboveBase(false) - 29.f < XpAboveBase + XpHalfHeight + 8.f)
		{
			return TEXT("Interaction, crafting news, XP or the late-dodge warning overlap");
		}
		constexpr float Line = (96.f / 72.f) * 1.22f;
		if (BadgeSize * Line + 6.f > 2.f * HalfHeight || VerbSize * Line > 2.f * HalfHeight)
		{
			return TEXT("Action badge or verb does not fit the prompt");
		}
		for (const float Width : { 1440.f, 1536.f, 1920.f, 2160.f, 2560.f, 3840.f })
		for (const float Key : { 34.f, 48.f, 72.f, 96.f, 145.f, 200.f })
		{
			const float Words = TextRoom(Width, Key);
			const float Edge = (Width - Key - 14.f - Words) * .5f - 20.f;
			if (Words < 440.f || Edge < 372.f || (Width >= 1920.f && Words != 560.f))
			{
				return TEXT("Interaction label intrudes into a side panel or lost usable width");
			}
			++Count.Prompts;
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamGateVisibilityTest, "Gloamdelve.Gatekeepers.Visibility",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamGateVisibilityTest::RunTest(const FString& Parameters)
{
	GloamVisibilityTests::FCount Count;
	if (const TCHAR* Error = GloamVisibilityTests::Exercise(Count)) { AddError(Error); return false; }
	AddInfo(FString::Printf(TEXT("%d surface contacts, %d projected corners, %d title states, %d prompt layouts"),
		Count.Surfaces, Count.Corners, Count.Titles, Count.Prompts));
	return true;
}
#endif
