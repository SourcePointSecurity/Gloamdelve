#include "Ui/GloamPadCheck.h"
#include "Hero/GloamFamiliar.h"
#include "Rules/GloamPaths.h"
#include "Ui/GloamPages4.h"
#include "GloamHero.h"

#include "GloamController.h"
#include "GloamRules.h"
#include "Hero/GloamDeviceWatcher.h"
#include "Ui/GloamWidgets.h"
#include "Misc/AutomationTest.h"

namespace GloamPadCheckLocal
{
	using I = EGloamInput;
	static constexpr int32 Buttons = GloamIndex(I::SecondHand);
	static constexpr uint32 Moved = 1u << Buttons;
	static constexpr uint32 Aimed = Moved << 1u;
	static constexpr float LeaveAfter = .65f;
	static_assert(Buttons == 16, "Give any new control a place on the controller check");
	static uint32 Bit(I Input) { return 1u << GloamIndex(Input); }

	// Match GloamStyle::Around, clockwise from twelve. Sample a whole stick in
	// Tick, after both X and Y, so the diagonal sweep never invents an axis.
	static uint8 Sector(const FVector2f& Position)
	{
		if (Position.SizeSquared() < .85f * .85f) { return 0; }
		const float Angle = FMath::Atan2(Position.X, Position.Y);
		const int32 Cell = FMath::RoundToInt(FMath::RadiansToDegrees(Angle) / 45.f);
		return static_cast<uint8>(1u << ((Cell + 8) % 8));
	}

	struct FCell { I Input; const TCHAR* Title; };
	static constexpr FCell Cells[] = {
		{I::Basic,TEXT("Basic attack")}, {I::Spell1,TEXT("Skill 1")}, {I::Spell2,TEXT("Skill 2")},
		{I::Spell3,TEXT("Skill 3")}, {I::Spell4,TEXT("Skill 4")}, {I::Spell5,TEXT("Skill 5")},
		{I::Interact,TEXT("Use / pick up")}, {I::Dodge,TEXT("Slipstep")},
		{I::Tonic,TEXT("Drink a tonic")}, {I::Map,TEXT("Map")}, {I::Spells,TEXT("Skills")},
		{I::Attributes,TEXT("Attributes / familiars")}, {I::Satchel,TEXT("Satchel")}, {I::Pause,TEXT("Pause")},
		{I::Peek,TEXT("Peek / switch hand")}, {I::LockOn,TEXT("Lock on")},
	};
	static_assert(UE_ARRAY_COUNT(Cells) == Buttons);

	static EGloamSpell Bound(I Action, const FGloamHeroSave* Hero)
	{
		if (!Hero) { return EGloamSpell::None; }
		if (Action == I::Basic) { return GloamRules::Class(Hero->HeroClass).Spells[0]; }
		const int32 Index = GloamIndex(Action) - GloamIndex(I::Spell1);
		return Hero->Buttons.IsValidIndex(Index) ? Hero->Buttons[Index] : EGloamSpell::None;
	}
}

// The pause screen is also the controls reference. It does not add a focus stop
// or intercept gameplay. Read the same active hand and ranks used by the HUD.
void FGloamPadCheck::DrawBindings(FGloamGui& G, const UGloamHero& Hero, bool bSecond)
{
	using namespace GloamPadCheckLocal;
	using namespace GloamStyle;
	const bool bDual = GloamPages4::IsPeekTaken(Hero.Data());
	const bool bBorrowed = bDual && bSecond;
	const FString Class = GloamClassText::Word(bBorrowed ? Hero.Data().Calling : Hero.HeroClass());
	constexpr float X = 722.f;
	constexpr float W = 436.f;
	constexpr float Left = X + 18.f;
	G.Plate(Box(X,96.f,W,884.f), WithAlpha(GloamStyle::Plate,.96f), BrassDim, 20.f);
	G.Heading(Left,123.f,G.bPad ? TEXT("Controller") : TEXT("Controls"),28.f);
	G.Fit(Box(Left,175.f,400.f,31.f), Class + (bBorrowed ? TEXT("   /   second calling") : TEXT("   /   active skills")), 17.f, Ink);
	G.Rule(Left,214.f,400.f);
	for (int32 N = 0; N < 6; ++N)
	{
		const I Input = Cells[N].Input;
		const bool bOther = bBorrowed && N >= 1 && N <= 3;
		const EGloamSpell Skill = N == 0 ? GloamRules::Class(Hero.HeroClass()).Spells[0]
			: bOther ? Hero.SecondOn(N - 1) : Hero.SpellOn(N - 1);
		const float Y = 226.f + 61.f*N;
		const FString Key = AGloamController::ButtonLabel(Input, G.bPad).ToString();
		G.Rect(Box(Left,Y,400.f,57.f), WithAlpha(bOther ? Lit : Raised,.67f));
		G.Badge(Left+10.f,Y+28.5f,Key,16.f,true);
		if (Skill == EGloamSpell::None)
		{
			G.Fit(Box(Left+80.f,Y,300.f,57.f),TEXT("Assign a skill"),18.f,Ink);
			continue;
		}
		G.SpellPicture(Skill,Box(Left+72.f,Y+2.f,53.f,53.f));
		G.Fit(Box(Left+137.f,Y+2.f,253.f,29.f),GloamRules::Spell(Skill).Name.ToString(),18.f,Ink,EGloamAlign::Left,EGloamFace::Bold);
		const int32 Path = GloamPaths::At(Hero.Data(), Skill);
		FString Detail = FString::Printf(TEXT("Rank %d"),Hero.RankOf(Skill));
		if (Path) { Detail += TEXT("   /   ") + GloamPaths::Row(Skill,Path).Name.ToString(); }
		else if (N == 0) { Detail += TEXT("   /   Basic attack"); }
		else if (bOther) { Detail += TEXT("   /   Borrowed"); }
		G.Fit(Box(Left+137.f,Y+30.f,253.f,24.f),Detail,15.f,Amber);
	}
	G.Rule(Left,606.f,400.f);
	auto KeyValue = [&](int32 Slot, const FString& Key, const FString& Meaning)
	{
		const float L = Left + (Slot%2)*204.f;
		const float Y = 644.f + (Slot/2)*49.f;
		const float Used = G.Badge(L,Y,Key,14.f);
		G.Fit(FSlateRect(L+Used+8.f,Y-18.f,L+196.f,Y+18.f),Meaning,16.f,Ink);
	};
	KeyValue(0,G.bPad ? TEXT("LS") : TEXT("WASD"),TEXT("Move"));
	KeyValue(1,G.bPad ? TEXT("RS") : TEXT("Mouse"),TEXT("Aim"));
	for (int32 Index = 6; Index < Buttons; ++Index)
	{
		const I Input = Cells[Index].Input;
		FString Label = Cells[Index].Title;
		FString Key = AGloamController::ButtonLabel(Input,G.bPad).ToString();
		if (Input == I::Attributes) { Label = TEXT("Attributes"); }
		if (Input == I::Peek)
		{
			if (bDual) { Label = TEXT("Switch skills"); if (!G.bPad) { Key = AGloamController::ButtonLabel(I::SecondHand,false).ToString(); } }
			else { Label = Hero.MasteryPoints() > 0 ? TEXT("Masteries") : TEXT("Peek map"); }
		}
		if (G.bPad && Input == I::Satchel) { Key = TEXT("View"); }
		if (G.bPad && Input == I::Pause) { Key = TEXT("Menu"); }
		KeyValue(Index-4,Key,Label);
	}
	const FString Call = GloamFamiliar::CallName(Hero.Data());
	const FString Lesson = Call.IsEmpty() ? FString(TEXT("Learn and assign attacks in Skills")) :
		FString::Printf(TEXT("Hold %s in combat    /    %s"), *AGloamController::ButtonLabel(I::Interact,G.bPad).ToString(), *Call);
	G.Fit(Box(Left,914.f,400.f,29.f),Lesson,16.f,Amber,EGloamAlign::Centre,EGloamFace::Bold);
	G.Fit(Box(Left,943.f,400.f,26.f),Call.IsEmpty() ? (G.bPad ? TEXT("Hold L3 to peek at the map") : TEXT("Hold X to peek at the map"))
		: GloamFamiliar::CallDetail(Hero.Data()),15.f,Ink,EGloamAlign::Centre);
}

void FGloamPadCheck::Open()
{
	*this = FGloamPadCheck();
	bActive = true;
	bConnected = FGloamDeviceWatcher::HasConnectedPad();
	NextPoll = .4f;
}

void FGloamPadCheck::Close()
{
#if !UE_BUILD_SHIPPING
	UE_LOG(LogTemp,Display,TEXT("Gloam controller check %d/18, input mask 0x%05x, move 0x%02x aim 0x%02x travel %.0f/%.0f"),
		Count(), Seen, static_cast<uint32>(MoveSectors), static_cast<uint32>(AimSectors), LeftPeak*100.f, RightPeak*100.f);
#endif
	bActive = false;
	Held = 0;
}

bool FGloamPadCheck::Input(const FKey& Key, bool bDown)
{
	using namespace GloamPadCheckLocal;
	if (!bActive || !Key.IsGamepadKey()) { return false; }
	for (const auto& Cell : Cells)
	{
		if (Key != AGloamController::PadButton(Cell.Input)) { continue; }
		const uint32 Mask = Bit(Cell.Input);
		if (bDown)
		{
			Seen |= Mask;
			if (Cell.Input == I::Dodge && !(Held & Mask)) { LeaveHeld = 0.f; }
			Held |= Mask;
		}
		else
		{
			Held &= ~Mask;
			if (Cell.Input == I::Dodge)
			{
				if (LeaveHeld >= LeaveAfter) { Close(); }
				LeaveHeld = 0.f;
			}
		}
		break;
	}
	return true;
}

bool FGloamPadCheck::Analog(const FKey& Key, float Value)
{
	using namespace GloamPadCheckLocal;
	if (!bActive || !Key.IsGamepadKey()) { return false; }
	if (!FMath::IsFinite(Value)) { return true; }
	const float Unit = FMath::Clamp(Value,-1.f,1.f);
	if (Key == EKeys::Gamepad_LeftX) { Move.X = Unit; }
	else if (Key == EKeys::Gamepad_LeftY) { Move.Y = Unit; }
	else if (Key == EKeys::Gamepad_RightX) { Aim.X = Unit; }
	else if (Key == EKeys::Gamepad_RightY) { Aim.Y = Unit; }
	else if (Key == EKeys::Gamepad_LeftTriggerAxis)
	{
		LT = FMath::Max(0.f, Unit);
		LeftPeak = FMath::Max(LeftPeak, LT);
		if (LT >= .5f) { Seen |= Bit(I::Spell5); }
	}
	else if (Key == EKeys::Gamepad_RightTriggerAxis)
	{
		RT = FMath::Max(0.f, Unit);
		RightPeak = FMath::Max(RightPeak, RT);
		if (RT >= .5f) { Seen |= Bit(I::Basic); }
	}
	if (Move.SizeSquared() >= .36f) { Seen |= Moved; }
	if (Aim.SizeSquared() >= .36f) { Seen |= Aimed; }
	return true;
}

void FGloamPadCheck::Tick(float Seconds)
{
	using namespace GloamPadCheckLocal;
	if (!bActive) { return; }
	NextPoll -= Seconds;
	if (NextPoll <= 0.f)
	{
		NextPoll = .4f;
		const bool bNow = FGloamDeviceWatcher::HasConnectedPad();
		if (bConnected && !bNow)
		{
			// Retain recorded reach, but never leave a disconnected axis stuck at full travel.
			Move = Aim = FVector2f::ZeroVector;
			LT = RT = LeaveHeld = 0.f;
			Held = 0;
		}
		bConnected = bNow;
	}
	MoveSectors |= Sector(Move);
	AimSectors |= Sector(Aim);
	if (Held & Bit(I::Dodge)) { LeaveHeld = FMath::Min(LeaveAfter, LeaveHeld + Seconds); }
}

void FGloamPadCheck::Draw(FGloamGui& G, const FGloamOptions& Options, const FGloamHeroSave* Hero) const
{
	using namespace GloamStyle;
	using namespace GloamPadCheckLocal;
	G.Heading(96.f,51.f,TEXT("Controller check"),40.f);
	G.Rule(102.f,127.f,700.f);
	G.Disc(FVector2f(846.f, 86.f), 7.f, bConnected ? Teal : Brass);
	G.Fit(Box(867.f, 57.f, 451.f, 56.f), bConnected ? TEXT("Controller connected") : TEXT("Waiting for a controller"),
		21.f, bConnected ? Teal : InkDim, EGloamAlign::Left, EGloamFace::Bold);
	G.Shadowed(1824.f,62.f,FString::Printf(TEXT("%d / 18   inputs detected"),Count()),28.f,
		Count() == 18 ? Teal : Ink,EGloamAlign::Right,EGloamFace::Bold);
	G.Text(96.f,155.f,TEXT("Press each button, circle both sticks and squeeze each trigger fully. Green marks record your range."),23.f,Ink);

	for (int32 Index=0; Index < Buttons; ++Index)
	{
		const FCell& Cell = Cells[Index];
		const uint32 Mask = Bit(Cell.Input);
		const bool bHeld = (Held & Mask) != 0 || (Cell.Input == I::Basic && RT >= .5f) || (Cell.Input == I::Spell5 && LT >= .5f);
		const bool bSeen = (Seen & Mask) != 0;
		const float X = Index < 8 ? 96.f : 1344.f;
		const float Y = 225.f + 88.f * (Index % 8);
		const EGloamSpell Spell = Bound(Cell.Input,Hero);
		const FString Label = Spell != EGloamSpell::None ? GloamRules::Spell(Spell).Name.ToString() : FString(Cell.Title);
		G.Plate(Box(X,Y,480.f,76.f), bHeld ? FLinearColor(.11f,.065f,.018f) : GloamStyle::Plate,
			bHeld ? Amber : bSeen ? Teal : BrassDim,10.f);
		const FString Button = AGloamController::ButtonLabel(Cell.Input,true).ToString();
		G.Badge(X+15.f,Y+38.f, Button, 18.f, bHeld);
		const float Space = FMath::Max(Index >= 8 ? 146.f : 115.f, G.BadgeWidth(Button,18.f)+33.f);
		if (Spell != EGloamSpell::None) { G.SpellPicture(Spell,Box(X+106.f,Y+9.f,58.f,58.f)); }
		G.Fit(FSlateRect(X+(Spell != EGloamSpell::None ? 175.f : Space),Y+2.f,X+433.f,Y+74.f),
			Label,23.f,bHeld ? Amber : Ink,EGloamAlign::Left,EGloamFace::Bold);
		G.Disc(FVector2f(X+450.f,Y+38.f),8.f,bHeld ? Amber : bSeen ? Teal : InkDim);
	}

	G.Plate(Box(602.f,225.f,716.f,692.f),GloamStyle::Plate,BrassDim,16.f);
	const auto Dial = [&G,this](float X,const TCHAR* Name,FVector2f Raw,float Zone,uint32 Mask,uint8 Sectors)
	{
		const FVector2f Centre(X,448.f);
		const float Radius=115.f;
		const FVector2D Shaped = GloamStick::Shape(FVector2D(Raw),Zone);
		const bool bMoving = !Shaped.IsNearlyZero();
		G.Shadowed(X,252.f,FString::Printf(TEXT("%s    %d/8"),Name,static_cast<int32>(FMath::CountBits(static_cast<uint32>(Sectors)))),24.f,
			(Seen & Mask) ? Teal : Ink,EGloamAlign::Centre,EGloamFace::Bold);
		for (int32 N = 0; N < 8; ++N)
		{
			G.Band(Centre,Radius+6.f,Radius+12.f,N*45.f-20.5f,41.f,(Sectors & (1u<<N)) ? Teal : BrassDim);
		}
		G.Disc(Centre,Radius+2.f,(Seen & Mask) ? Teal : Brass);
		G.Disc(Centre,Radius,Night);
		G.Disc(Centre,Radius*Zone,BrassDim);
		G.Line(Centre-FVector2f(Radius,0.f),Centre+FVector2f(Radius,0.f),InkDim,1.f);
		G.Line(Centre-FVector2f(0.f,Radius),Centre+FVector2f(0.f,Radius),InkDim,1.f);
		const FVector2f P = Centre + FVector2f(Raw.X,-Raw.Y).GetClampedToMaxSize(1.f)*Radius;
		G.Disc(P,11.f,bMoving ? Amber : Ink);
		G.Text(X,591.f,FString::Printf(TEXT("Raw %.0f%%    Zone %.0f%%"),FMath::Min(Raw.Size(),1.f)*100.f,Zone*100.f),19.f,Ink,EGloamAlign::Centre);
		G.Text(X,626.f,FString::Printf(TEXT("Output   %.0f%%"),Shaped.Size()*100.0),21.f,bMoving ? Amber : InkDim,EGloamAlign::Centre);
	};
	Dial(790.f,TEXT("Move"),Move,Options.MoveDeadZone,Moved,MoveSectors);
	Dial(1130.f,TEXT("Aim"),Aim,Options.AimDeadZone,Aimed,AimSectors);
	const auto Travel = [&G](float Y, const TCHAR* Label,float Value,float Peak)
	{
		G.Badge(658.f,Y,Label,18.f,Value>.1f);
		constexpr float Width = 316.f;
		G.Rect(Box(727.f, Y - 9.f, Width, 18.f), Night);
		if (Value > 0.f) { G.Rect(Box(727.f, Y - 9.f, Width * Value, 18.f), Amber); }
		if (Peak > .02f) { G.Rect(Box(725.f + Width * Peak, Y - 14.f, 4.f, 28.f), Peak > .94f ? Teal : Ink); }
		G.Fit(Box(1062.f, Y - 22.f, 78.f, 44.f), FString::Printf(TEXT("%.0f%%"), Value * 100.f), 22.f, Ink, EGloamAlign::Right);
		G.Fit(Box(1154.f, Y - 22.f, 134.f, 44.f), FString::Printf(TEXT("Peak %.0f%%"), Peak * 100.f), 17.f,
			Peak > .94f ? Teal : InkDim, EGloamAlign::Right);
	};
	Travel(731.f,TEXT("LT"),LT,LeftPeak);
	Travel(800.f,TEXT("RT"),RT,RightPeak);
	G.Text(960.f,854.f,TEXT("Press A to test rumble when enabled."),19.f,InkDim,EGloamAlign::Centre);
	if (LeaveHeld > 0.f) { G.Rect(Box(96.f,952.f,1728.f*LeaveHeld/LeaveAfter,5.f),Amber); }
	G.Prompts({{EGloamKey::Back,LeaveHeld >= LeaveAfter ? TEXT("Release to return") :
		G.bPad ? TEXT("Hold to return to Options") : TEXT("Return to Options")}},96.f);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLiveCheckTest,"Gloamdelve.Controller.LiveCheck",EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamLiveCheckTest::RunTest(const FString& Parameters)
{
	using namespace GloamPadCheckLocal;
	FGloamPadCheck Check;
	TestFalse(TEXT("No interception outside check"),Check.Input(EKeys::Gamepad_FaceButton_Right,true));
	Check.Open();
	Check.Analog(EKeys::Gamepad_LeftX,.04f);
	Check.Analog(EKeys::Gamepad_RightY,-.03f);
	TestEqual(TEXT("Drift is ignored"),Check.Count(),0);
	for (const auto& Cell : Cells)
	{
		const FKey Button = AGloamController::PadButton(Cell.Input);
		TestTrue(TEXT("Pad key captured"),Check.Input(Button,true));
		Check.Tick(.1f);
		Check.Input(Button,false);
	}
	Check.Analog(EKeys::Gamepad_LeftX,1.f);
	Check.Analog(EKeys::Gamepad_RightY,-.75f);
	TestEqual(TEXT("All face buttons, triggers, shoulders, menus, D-pad and sticks"),Check.Count(),18);
	TestTrue(TEXT("Short B only tests it"),Check.IsOpen());
	Check.Input(EKeys::Gamepad_FaceButton_Right,true);
	Check.Tick(.42f);
	Check.Input(EKeys::Gamepad_FaceButton_Right,true); // a repeating key must not restart the exit timer
	Check.Tick(.28f);
	Check.Input(EKeys::Gamepad_FaceButton_Right,false);
	TestFalse(TEXT("Long B exits"),Check.IsOpen());
	Check.Open();
	TestEqual(TEXT("New session has no stale presses"),Check.Count(),0);
	TestTrue(TEXT("No stale stick travel"), Check.MoveSectors == 0 && Check.AimSectors == 0);
	for (int32 Direction=0;Direction<8;++Direction)
	{
		const FVector2f P = GloamStyle::Around(FVector2f::ZeroVector, 1.f, 45.f*Direction);
		TestTrue(TEXT("Includes all eight positions in dial order"), Sector(FVector2f(P.X,-P.Y)) == (1u << Direction));
		Check.Analog(EKeys::Gamepad_LeftX, P.X);
		Check.Analog(EKeys::Gamepad_LeftY, -P.Y);
		Check.Analog(EKeys::Gamepad_RightX, -P.X);
		Check.Analog(EKeys::Gamepad_RightY, P.Y);
		Check.Tick(1.f/60.f);
	}
	TestTrue(TEXT("Both sticks reached the whole rim"), Check.AimSectors == 255 && Check.MoveSectors == 255);
	Check.Analog(EKeys::Gamepad_LeftTriggerAxis, 1.03f);
	Check.Analog(EKeys::Gamepad_LeftTriggerAxis, -.02f);
	Check.Analog(EKeys::Gamepad_RightTriggerAxis, .90f);
	Check.Analog(EKeys::Gamepad_RightTriggerAxis, 0.f);
	TestTrue(TEXT("Both analog peaks survive release, even on a device without digital trigger events"),
		Check.Count() == 4 && Check.LeftPeak == 1.f && Check.RightPeak == .9f && Check.RT == 0.f && Check.LT == 0.f);
	Check.Close();
	return true;
}
#endif
