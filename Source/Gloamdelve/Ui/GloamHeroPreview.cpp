#include "Ui/GloamHeroPreview.h"
#include "Ui/GloamPathCards.h"
#include "Rules/GloamPaths.h"

#include "GloamController.h"
#include "GloamRules.h"
#include "Rules/GloamSkillHits.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Rules/GloamReach.h"
#include "Rules/GloamElements.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamMenus.h"
#include "Ui/GloamWidgets.h"

namespace GloamPreviewLocal
{
	using namespace GloamStyle;
	using namespace GloamHeroPreview;

	enum class EPattern : uint8
	{
		Shot, Fan, Chain, Cut, Dash, Guard, Ring, Pull, Rain, Field, Trap, Ally, Beam, Orbit, Other
	};

	EPattern Pattern(EGloamSpell Spell)
	{
		using P = EPattern;
		if (!GloamReach::Is(Spell))
		{
			// The starter callings use hand-written kits. Keep these in save order.
			static constexpr P Original[][Cards] = {
				{ P::Shot, P::Beam, P::Ring, P::Chain, P::Field, P::Guard, P::Rain, P::Orbit },
				{ P::Cut, P::Shot, P::Ring, P::Dash, P::Guard, P::Pull, P::Ring, P::Beam },
				{ P::Shot, P::Fan, P::Trap, P::Ally, P::Field, P::Beam, P::Ally, P::Rain },
				{ P::Cut, P::Dash, P::Shot, P::Fan, P::Guard, P::Pull, P::Cut, P::Dash },
				{ P::Shot, P::Ally, P::Ally, P::Trap, P::Guard, P::Ally, P::Pull, P::Orbit },
				{ P::Shot, P::Fan, P::Ring, P::Pull, P::Guard, P::Field, P::Field, P::Rain },
				{ P::Cut, P::Ring, P::Fan, P::Rain, P::Guard, P::Ring, P::Dash, P::Ring },
				{ P::Shot, P::Trap, P::Ring, P::Fan, P::Guard, P::Shot, P::Field, P::Rain },
				{ P::Cut, P::Chain, P::Ring, P::Dash, P::Guard, P::Ring, P::Orbit, P::Rain },
				{ P::Shot, P::Field, P::Ring, P::Ally, P::Guard, P::Field, P::Pull, P::Ring }
			};
			static_assert(UE_ARRAY_COUNT(Original) == GloamReach::Start);
			const int32 Index = GloamIndex(Spell) - 1;
			if (Index < 0 || Index >= GloamReach::Start * Cards) { return P::Other; }
			return Original[Index / Cards][Index % Cards];
		}
		using F = GloamReach::EForm;
		switch (GloamReach::Technique(Spell).Form)
		{
		case F::Arrow: case F::Bolts: case F::Needle: case F::Spark: case F::Piercer: case F::Stake:
			return P::Shot;
		case F::Fan: case F::Volley: case F::Cone: case F::Barrage: case F::Blossom: case F::Star: case F::Flood:
			return P::Fan;
		case F::Chain: case F::Fork: case F::Ricochet: case F::Tether: case F::Cascade:
			return P::Chain;
		case F::Cross: case F::Sweep: case F::Twin: case F::Scissor: case F::Execution: case F::Jaw: case F::Harvest:
			return P::Cut;
		case F::Blink: case F::Dash: case F::Jump: case F::Lunge: case F::Retreat: case F::Wake:
			return P::Dash;
		case F::Parry: case F::Mantle: case F::Shell: case F::Veil: case F::Haven:
			return P::Guard;
		case F::Quake: case F::Slam: case F::Ring:
			return P::Ring;
		case F::Hook: case F::Vortex: case F::Maelstrom:
			return P::Pull;
		case F::Rain: case F::Avalanche: case F::Meteor:
			return P::Rain;
		case F::Field: case F::Garden: case F::Lattice: case F::Cairn:
			return P::Field;
		case F::Trap: case F::Snare: case F::Mine:
			return P::Trap;
		case F::Hunt: case F::Turret: case F::Nest:
			return P::Ally;
		case F::Line: case F::Ray: case F::SweepRay: case F::Meridian:
			return P::Beam;
		case F::Orbit: case F::Orrery: case F::Cyclone: case F::Hurricane:
			return P::Orbit;
		default: return P::Other;
		}
	}

	const TCHAR* PatternName(EPattern Shape)
	{
		switch (Shape)
		{
		case EPattern::Shot:  return TEXT("Projectile");
		case EPattern::Fan:   return TEXT("Spread");
		case EPattern::Chain: return TEXT("Linked targets");
		case EPattern::Cut:   return TEXT("Melee arc");
		case EPattern::Dash:  return TEXT("Movement");
		case EPattern::Guard: return TEXT("Protection");
		case EPattern::Ring:  return TEXT("Shockwave");
		case EPattern::Pull:  return TEXT("Pull");
		case EPattern::Rain:  return TEXT("From above");
		case EPattern::Field: return TEXT("Ground effect");
		case EPattern::Trap:  return TEXT("Trap");
		case EPattern::Ally:  return TEXT("Summon");
		case EPattern::Beam:  return TEXT("Line");
		case EPattern::Orbit: return TEXT("Orbit");
		default:              return TEXT("Skill");
		}
	}

	// A small moving diagram beside the rank-one numbers. The diamond is the
	// hero. The enclosed circles show the targets. Distances are illustrative.
	void Diagram(FGloamGui& G, const FVector2f& Center, const FGloamSpellInfo& Row, const FGloamSpellNumbers& Numbers)
	{
		using P = EPattern;
		const P Shape = Pattern(Row.Spell);
		const FLinearColor Light = FMath::Lerp(GloamElementColour(Row.Element), Ink, .18f);
		const float Phase = static_cast<float>(FMath::Fmod(G.Time, 2.8) / 2.8);
		const float T = FMath::SmoothStep(.05f, .79f, Phase);
		const float Fade = FMath::SmoothStep(0.f, .12f, Phase) * (1.f - FMath::SmoothStep(.72f, .99f, Phase));
		const float Angle = Phase * 2.f * UE_PI;
		const auto Point = [](float A, float Radius) { return FVector2f(FMath::Cos(A), FMath::Sin(A)) * Radius; };
		const auto Seed = [&](FVector2f At, float Size, float Bright)
		{
			G.Disc(At, Size * 2.5f, WithAlpha(Light, Bright * .16f));
			G.Disc(At, Size, WithAlpha(Light, Bright));
			G.Disc(At, Size * .48f, WithAlpha(Ink, Bright));
		};
		const auto Trail = [&](FVector2f A, FVector2f B, float Width, float Strength)
		{
			if ((A - B).SizeSquared() < .1f) { return; }
			G.Line(A, B, WithAlpha(Light, Strength * .18f), Width * 3.f);
			G.Line(A, B, WithAlpha(Light, Strength), Width);
		};
		const auto Ring = [&](FVector2f At, float Radius, float Strength)
		{
			G.Disc(At, Radius, WithAlpha(Light, Strength * .11f));
			G.Arc(At, Radius, 0.f, 360.f, WithAlpha(Light, Strength), 2.5f);
		};
		const auto Target = [&](FVector2f At)
		{
			G.Disc(At, 7.f, Night);
			G.Arc(At, 6.f, 0.f, 360.f, WithAlpha(Coral, .92f), 2.f);
			G.Disc(At, 2.f, Coral);
		};
		for (int32 i = 1; i <= 3; ++i)
		{
			G.Arc(Center, 32.f * i, 0.f, 360.f, WithAlpha(Brass, .27f), 1.f);
		}
		for (int32 i = 0; i < 8; ++i)
		{
			const float A = i * UE_PI * .25f;
			G.Line(Center + Point(A, 90.f), Center + Point(A, 99.f), BrassDim, 1.5f);
		}
		FVector2f From = Center + FVector2f(-84.f, 15.f);
		const FVector2f Aim = Center + FVector2f(48.f, -16.f);
		const int32 Count = Numbers.Count > 0 ? FMath::Clamp(Numbers.Count, 1, 7) : 4;
		switch (Shape)
		{
		case P::Fan:
		case P::Shot:
		case P::Beam:
		{
			const int32 Rays = Shape == P::Fan ? FMath::Max(3, Count) : 1;
			for (int32 i = 0; i < Rays; ++i)
			{
				const float A = Rays == 1 ? -.19f : -.58f + .94f * i / (Rays - 1);
				const FVector2f Tip = From + Point(A, 155.f);
				Target(Tip);
				if (Shape == P::Beam) { Trail(From, Tip + Point(A, 26.f), 5.f, Fade); }
				else
				{
					const FVector2f Fly = FMath::Lerp(From, Tip, T);
					Trail(FMath::Lerp(From, Tip, FMath::Max(0.f, T - .27f)), Fly, 3.f, Fade);
					Seed(Fly, 4.f, Fade);
				}
			}
			break;
		}
		case P::Chain:
		{
			FVector2f Last = From;
			for (const FVector2f& Offset : { FVector2f(-19.f, -37.f), FVector2f(47.f, 39.f), FVector2f(80.f, -31.f) })
			{
				const FVector2f Next = Center + Offset;
				Target(Next);
				FVector2f Start = Last;
				for (int32 j = 1; j <= 5; ++j)
				{
					const FVector2f End = FMath::Lerp(Last, Next, .2f * j) + FVector2f(0.f, j == 5 ? 0.f : (j % 2 ? -6.f : 6.f));
					Trail(Start, End, 2.7f, Fade);
					Start = End;
				}
				Seed(FMath::Lerp(Last, Next, T), 4.f, Fade);
				Last = Next;
			}
			break;
		}
		case P::Cut:
		{
			From = Center - FVector2f(27.f, 0.f);
			for (float A : { -.8f, 0.f, .8f }) { Target(From + Point(A, 69.f)); }
			const float Stop = -68.f + T * 142.f;
			G.Arc(From, 70.f, Stop - 64.f, 64.f, WithAlpha(Light, Fade), 6.f);
			G.Arc(From, 77.f, Stop - 49.f, 49.f, WithAlpha(Light, Fade * .8f), 2.f);
			Seed(From + Point(FMath::DegreesToRadians(Stop), 70.f), 5.f, Fade);
			break;
		}
		case P::Dash:
		{
			const FVector2f To = Center + FVector2f(83.f, -27.f);
			Target(Aim);
			const FVector2f Travel = FMath::Lerp(From, To, T);
			for (int32 i = -1; i <= 1; ++i)
			{
				const FVector2f Shift(0.f, i * 9.f);
				Trail(From + Shift, Travel + Shift, 2.6f, Fade);
			}
			From = Travel;
			break;
		}
		case P::Guard:
		case P::Ring:
		case P::Pull:
		case P::Orbit:
		{
			From = Center;
			if (Shape == P::Guard)
			{
				Ring(From, 54.f + T * 8.f, .74f);
				for (int32 i = 0; i < 6; ++i) { G.Arc(From, 72.f, Phase * 60.f + i * 60.f, 45.f, Light, 3.f); }
			}
			else if (Shape == P::Ring)
			{
				Ring(From, 14.f + 77.f * T, Fade);
				Ring(From, 10.f + 61.f * T, Fade * .5f);
			}
			else if (Shape == P::Orbit)
			{
				Ring(From, 69.f, .4f);
				for (int32 i = 0; i < Count; ++i)
				{
					const float A = Angle + 2.f * UE_PI * i / Count;
					G.Arc(From, 69.f, FMath::RadiansToDegrees(A) - 27.f, 27.f, WithAlpha(Light, .56f), 4.f);
					Seed(From + Point(A, 69.f), 6.f, 1.f);
				}
			}
			if (Shape != P::Guard)
			{
				for (int32 i = 0; i < 4; ++i)
				{
					const float A = .44f + i * UE_PI * .5f;
					const FVector2f End = From + Point(A, Shape == P::Pull ? 87.f - 67.f * T : 74.f);
					if (Shape == P::Pull) { Trail(From + Point(A, 89.f), End, 3.f, Fade); }
					Target(End);
				}
			}
			break;
		}
		case P::Rain:
		{
			for (int32 i = 0; i < 6; ++i)
			{
				const float Progress = FMath::Frac(Phase * 2.f + .37f * i);
				const FVector2f Spot = Center + Point(i * UE_PI / 3.f, 42.f) + FVector2f(26.f, 19.f);
				const FVector2f Fall = Spot + FVector2f(24.f, -87.f) * (1.f - Progress);
				Trail(Fall, Fall + FVector2f(4.f, -14.f), 2.3f, Fade);
				Seed(Fall, 3.5f, Fade);
				if (Progress > .8f) { Ring(Spot, Progress * 14.f, Fade); }
			}
			Target(Aim);
			break;
		}
		case P::Ally:
		{
			const FVector2f Helper = Center + FVector2f(-26.f, -24.f);
			Ring(Helper, 14.f, .9f);
			Seed(Helper, 7.f, 1.f);
			Target(Aim);
			Trail(Helper, FMath::Lerp(Helper, Aim, T), 2.f, Fade);
			Seed(FMath::Lerp(Helper, Aim, T), 4.f, Fade);
			break;
		}
		case P::Trap:
		case P::Field:
		default:
		{
			const FVector2f Here = Center + FVector2f(31.f, -4.f);
			Ring(Here, 56.f, .85f);
			Ring(Here, Shape == P::Trap ? 52.f - 38.f * T : 9.f + 39.f * T, Fade);
			for (int32 i = 0; i < 6; ++i) { Seed(Here + Point(Angle + i * UE_PI / 3.f, 47.f), 3.f, .8f); }
			Target(Here);
			break;
		}
		}
		const FVector2f Diamond[] = { From + FVector2f(0.f,-10.f), From + FVector2f(8.f,0.f), From + FVector2f(0.f,10.f), From + FVector2f(-8.f,0.f) };
		G.Poly(Diamond, Amber);
		G.Disc(From, 3.5f, Night);
	}

}

namespace GloamPreviewLocal
{
	FString Binding(int32 Slot, const FGloamSpellInfo& Row, bool bPad)
	{
		if (Slot > GloamConst::SpellButtons) { return FString::Printf(TEXT("Level %d"), Row.UnlockLevel); }
		const EGloamInput Action = Slot == 0 ? EGloamInput::Basic : static_cast<EGloamInput>(GloamIndex(EGloamInput::Spell1) + Slot - 1);
		return AGloamController::ButtonLabel(Action, bPad).ToString();
	}

	void Hero(FGloamGui& G, const FGloamClassInfo& Kind, const TCHAR* Style, bool bAttack, const FSlateBrush* Live)
	{
		const FSlateRect Left(96.f, 113.f, 756.f, 972.f);
		const FLinearColor Tint = FMath::Lerp(Kind.GaugeColour, Ink, .22f);
		G.Plate(Left, WithAlpha(Night, .94f), BrassDim, 24.f, CutTL | CutBR);
		G.Fit(Box(116.f, 129.f, 620.f, 59.f), Kind.Name.ToString(), 38.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
		const TCHAR* Help=G.bPad?TEXT("Right stick to turn and zoom"):TEXT("A / D to turn     W / S to zoom");
		G.Fit(Box(116.f, 185.f, 620.f, 39.f), Live?Help:Style, 22.f, Ink, EGloamAlign::Centre);

		const FVector2f Center(426.f, 533.f);
		for (int32 i = 6; i > 0; --i) { G.Disc(Center, i * 47.f, WithAlpha(Tint, .025f)); }
		G.Arc(Center, 255.f, 0.f, 360.f, WithAlpha(Tint, .28f), 1.f);
		for (int32 k = 0; k < 16; ++k)
		{
			G.Arc(Center, 271.f, k * 22.5f + 2.f, 18.5f, WithAlpha(Brass, .4f), 1.5f);
			const float A = UE_PI * k / 8.f;
			const FVector2f Axis(FMath::Cos(A), FMath::Sin(A));
			G.Line(Center + Axis * 252.f, Center + Axis * (k % 4 == 0 ? 283.f : 264.f), BrassDim, 2.f);
		}
		const FName Action = GloamHeroParts::EnumIcon(TEXT("T_Action_"), Kind.HeroClass);
		const bool bPosed = bAttack && G.HasPicture(Action);
		const FName Art = bPosed ? Action : GloamHeroParts::EnumIcon(TEXT("T_Figure_"), Kind.HeroClass);
		const float Width = bPosed ? 609.f : 609.f * 600.f / 940.f;
		const FSlateRect Scene = Box(Center.X - .5f * Width, 228.f, Width, 609.f);
		if (Live)
		{
			const FSlateRect Film=Box(Center.X-304.5f,228.f,609.f,609.f);
			G.Icon(Live,Film);
			G.Fade(Box(Film.Left,Film.Top,609.f,24.f),WithAlpha(Night,.94f),WithAlpha(Night,0.f));
			G.Fade(Box(Film.Left,Film.Bottom-24.f,609.f,24.f),WithAlpha(Night,0.f),WithAlpha(Night,.94f));
			G.Hot(ToggleId,Film,0.f,true);
		}
		else
		{
			G.Picture(Art, Kind.Name.ToString(), Scene, Brass);
			G.Hot(ToggleId, Scene, 0.f, true);
		}
		G.Rule(147.f, 852.f, 558.f);
		const FGloamItemBase* Weapon = GloamRules::FindBase(Kind.StartWeapon);
		G.Fit(Box(110.f, 863.f, 632.f, 44.f), Weapon ? Weapon->Name.ToString() : Kind.StartWeapon.ToString(), 25.f, Tint, EGloamAlign::Centre, EGloamFace::Bold);
		G.Fit(Box(110.f, 912.f, 632.f, 37.f), FString::Printf(TEXT("%.0f health     /     %.0f speed     /     %s"),
			Kind.BaseHealth, Kind.MoveSpeed, *Kind.GaugeName.ToString()), 19.f, Ink, EGloamAlign::Centre);
	}

	void Skills(FGloamGui& G, const FGloamClassInfo& Kind, int32 Active)
	{
		for (int32 i = 0; i < Cards; ++i)
		{
			const FGloamSpellInfo& Row = GloamRules::Spell(Kind.Spells[i]);
			const int32 Id = SkillBase + i;
			const bool bHere = Active == i;
			const bool bOver = G.Hovered == Id;
			const FLinearColor Accent = FMath::Lerp(GloamElementColour(Row.Element), Ink, .25f);
			const FSlateRect Card = Box(786.f + (i % Columns) * 262.f, 275.f + (i / Columns) * 118.f, 252.f, 108.f);
			G.Hot(Id, Card);
			G.Plate(Card, bHere ? FMath::Lerp(Night, Accent, .019f) : bOver ? Raised : GloamStyle::Plate,
				bHere || bOver ? Accent : BrassDim, 13.f, CutTL | CutBR, bHere ? 2.5f : 1.5f);
			G.SpellPicture(Row.Spell, Box(Card.Left + 9.f, Card.Top + 13.f, 82.f, 82.f), bHere ? 1.f : .78f);
			const float X = Card.Left + 99.f;
			const FString Key = Binding(i, Row, G.bPad);
			if (i <= GloamConst::SpellButtons)
			{
				G.Badge(X, Card.Top + 26.f, Key, 15.f, bHere);
			}
			else
			{
				G.Fit(Box(X, Card.Top + 8.f, 142.f, 32.f), Key, 16.f, Brass);
			}
			G.Caption(Box(X, Card.Top + 43.f, 142.f, 54.f), Row.Name.ToString(), 17.f, bHere ? Amber : Ink, EGloamAlign::Left);
			if (bHere) { G.FocusFrame(Card, 14.f); }
		}
	}

	const FGloamMasteryNode* Keystone(EGloamHeroClass Hero, int32 Branch)
	{
		return GloamRules::Masteries(Hero).FindByPredicate([Branch](const FGloamMasteryNode& Node)
		{
			return Node.Branch == Branch && Node.Keystone != EGloamKeystone::None;
		});
	}

	// These cards are read-only. Do not create or configure a save to inspect a path.
	void StudyCards(FGloamGui& G, EGloamHeroClass HeroClass, EGloamSpell Skill, EStudy Page)
	{
		const bool bPaths = Page == EStudy::Paths;
		const auto& Spell = GloamRules::Spell(Skill);
		const FLinearColor Tone = FMath::Lerp(bPaths ? GloamElementColour(Spell.Element) : GloamRules::Class(HeroClass).GaugeColour, Ink, .42f);
		G.Plate(FSlateRect(786.f, 521.f, 1824.f, 972.f), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
		G.Fit(Box(812.f, 532.f, 427.f, 53.f), bPaths ? Spell.Name.ToString() : FString(TEXT("Mastery keystones")),
			25.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(Box(1248.f, 532.f, 545.f, 53.f), bPaths ? FString::Printf(TEXT("Choose one path at skill rank %d"), GloamPaths::FirstRank)
			: FString(TEXT("Earn mastery points from level 2")), 19.f, Brass, EGloamAlign::Right);
		G.Rule(812.f, 585.f, 980.f);
		if (bPaths)
		{
			for (int32 Choice = 1; Choice <= 2; ++Choice)
			{
				if (!GloamPaths::IsThere(Skill, Choice)) { continue; }
				const auto& Path = GloamPaths::Row(Skill, Choice);
				const float Y = 599.f + (Choice - 1) * 179.f;
				G.Rect(Box(811.f, Y, 988.f, 166.f), WithAlpha(Tone, .05f));
				G.Rect(Box(811.f, Y, 3.f, 166.f), WithAlpha(Tone, .55f));
				GloamPathCards::Picture(G, Path, Box(830.f, Y + 21.f, 124.f, 124.f));
				G.Fit(Box(972.f, Y + 4.f, 566.f, 43.f), Path.Name.ToString(), 23.f, Tone, EGloamAlign::Left, EGloamFace::Bold);
				const TCHAR* Use = Path.Way == EGloamPathWay::Held ? TEXT("Hold the button") :
					Path.Way == EGloamPathWay::Standing ? TEXT("Press twice") : nullptr;
				if (Use) { G.Fit(Box(1547.f, Y + 5.f, 230.f, 42.f), Use, 17.f, Brass, EGloamAlign::Right); }
				G.ParaIn(Box(972.f, Y + 50.f, 801.f, 111.f), Path.Blurb.ToString(), 19.f, Ink);
			}
			return;
		}
		for (int32 Branch = 0; Branch < 3; ++Branch)
		{
			const auto* Node = Keystone(HeroClass, Branch);
			if (!Node) { continue; }
			const float Y = 599.f + Branch * 119.f;
			G.Rect(Box(811.f, Y, 988.f, 110.f), WithAlpha(Tone, .05f));
			G.Rect(Box(811.f, Y, 3.f, 110.f), WithAlpha(Tone, .55f));
			G.Picture(GloamHeroParts::EnumIcon(TEXT("T_Keystone_"), Node->Keystone), FString(), Box(829.f, Y + 9.f, 92.f, 92.f), Tone);
			G.Fit(Box(935.f, Y + 11.f, 240.f, 35.f), GloamRules::BranchName(HeroClass, Branch).ToString(), 17.f, Brass);
			G.Fit(Box(935.f, Y + 43.f, 250.f, 51.f), Node->Name.ToString(), 21.f, Tone, EGloamAlign::Left, EGloamFace::Bold);
			G.ParaIn(Box(1197.f, Y + 12.f, 586.f, 92.f), Node->Blurb.ToString(), 19.f, Ink);
		}
	}

	FString SupportTip(EGloamSpell Skill)
	{
		switch (Skill)
		{
		case EGloamSpell::LensWard: return TEXT("Absorbs damage. The ward itself cannot trigger a reaction.");
		case EGloamSpell::GutterOut: return TEXT("Strike after hiding. The next hit can trigger a reaction.");
		case EGloamSpell::SmokeLamp: return TEXT("Smoke weakens foes. Use a damaging skill to trigger a reaction.");
		case EGloamSpell::Overwind: return TEXT("Speeds up your machines and casting. A damaging hit can trigger a reaction.");
		default: return FString();
		}
	}

	void Details(FGloamGui& G, const FGloamClassInfo& Kind, int32 Active)
	{
		const EGloamSpell Skill = Kind.Spells[Active];
		const FGloamSpellInfo& Row = GloamRules::Spell(Skill);
		const FGloamSpellNumbers Numbers = GloamRules::SpellNumbers(Skill, 1);
		const EGloamElement Opening = GloamRules::HitElement(Skill,1,EGloamElement::Count);
		const FLinearColor Colour = FMath::Lerp(GloamElementColour(Opening), Ink, .27f);
		const FSlateRect Panel(786.f, 521.f, 1824.f, 972.f);
		G.Plate(Panel, GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
		G.SpellPicture(Skill, Box(812.f, 544.f, 92.f, 92.f));
		G.Fit(Box(926.f, 544.f, 547.f, 51.f), Row.Name.ToString(), 28.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		const FString Element = GloamHeroParts::ElementName(Opening);
		const FString Role = Active == 0 ? TEXT("Basic attack") : Active <= GloamConst::SpellButtons ? TEXT("Starting skill") : TEXT("Unlockable skill");
		G.Fit(Box(926.f, 593.f, 555.f, 39.f), Role + TEXT("     /     ") + Element + TEXT("     /     ") + Binding(Active, Row, G.bPad),
			18.f, Colour, EGloamAlign::Left, EGloamFace::Bold);
		G.ParaIn(Box(814.f, 639.f, 664.f, 82.f), Row.Blurb.ToString(), 20.f, Ink);
		// The initial strike on RT primes the next element. Read the same rule
		// as combat so a change in a reaction is reflected in this guide.
		const EGloamElement Start = GloamRules::HitElement(Kind.Spells[0],1,EGloamElement::Count);
		const bool bSame = Start == Opening;
		const bool bStrike = GloamRules::DealsHarm(Skill);
		const FString Combination = !bStrike ? FString(TEXT("Support")) : bSame ? Element + TEXT(" effect") :
			FString(GloamHeroParts::ElementName(Start)) + TEXT(" + ") + Element;
		const FString Hint = !bStrike ? SupportTip(Skill) : bSame ? GloamElements::Trait(Opening) : GloamElements::ComboHint(Start, Opening);
		G.Rect(Box(811.f, 724.f, 667.f, 60.f), WithAlpha(Colour, .088f));
		G.Rect(Box(811.f, 724.f, 3.f, 60.f), Colour);
		G.Caption(Box(821.f, 726.f, 177.f, 56.f), Combination, 16.f, Colour, EGloamAlign::Centre);
		G.Caption(Box(1009.f, 726.f, 459.f, 56.f), Hint, 17.f, Ink, EGloamAlign::Left);
		const auto Milestone = [&](int32 Rank, const FText& Words, float Top)
		{
			G.Fit(Box(814.f, Top, 107.f, 72.f), FString::Printf(TEXT("Rank %d"), Rank), 18.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			const FString Effect = Words.ToString();
			const FSlateRect TextBox = Box(923.f, Top, 547.f, 72.f);
			// Match the label baseline for short effects. Longer entries
			// still use the paragraph layout, including its wrap checks.
			if (G.Measure(Effect, 18.f).X <= 547.f) { G.Fit(TextBox, Effect, 18.f, Ink); }
			else { G.ParaIn(TextBox, Effect, 18.f, Ink); }
		};
		Milestone(5, Row.RankFive, 790.f);
		Milestone(10, Row.RankTen, 874.f);
		G.Rect(Box(1492.f, 547.f, 1.f, 399.f), BrassDim);
		G.Fit(Box(1503.f, 539.f, 310.f, 36.f), PatternName(Pattern(Skill)), 19.f, Colour, EGloamAlign::Centre, EGloamFace::Bold);
		Diagram(G, FVector2f(1659.f, 682.f), Row, Numbers);

		const auto Fact = [&](float Y, const FString& Label, const FString& Value)
		{
			G.Fit(Box(1518.f, Y, 133.f, 42.f), Label, 18.f, InkDim);
			G.Fit(Box(1654.f, Y, 145.f, 42.f), Value, 19.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
		};
		Fact(796.f, Kind.GaugeName.ToString(), Numbers.Mana < 0.f ? TEXT("+") + Short(-Numbers.Mana) : Numbers.Mana > 0.f ? Short(Numbers.Mana) : FString(TEXT("Free")));
		Fact(847.f, TEXT("Cooldown"), Numbers.Cooldown > 0.f ? FString::Printf(TEXT("%.2f s"), Numbers.Cooldown) : FString(TEXT("None")));
		if (Numbers.Range > 0.f) { Fact(898.f, TEXT("Range"), FString::Printf(TEXT("%.1f m"), Numbers.Range * .01f)); }
		else if (Numbers.Radius > 0.f) { Fact(898.f, TEXT("Radius"), FString::Printf(TEXT("%.1f m"), Numbers.Radius * .01f)); }
		else if (Numbers.Seconds > 0.f) { Fact(898.f, TEXT("Duration"), FString::Printf(TEXT("%.1f s"), Numbers.Seconds)); }
		else { Fact(898.f, TEXT("Level"), FString::FromInt(Row.UnlockLevel)); }
	}
}

void GloamHeroPreview::Draw(FGloamGui& G, EGloamHeroClass Which, int32 Skill, bool bAttack, const TCHAR* Style, const TCHAR* Resource, const FSlateBrush* Live, EStudy Study)
{
	using namespace GloamStyle;
	const FGloamClassInfo& Kind = GloamRules::Class(Which);
	GloamMenus::Backdrop(G, FVector2f(426.f, 541.f), .37f);
	G.Fit(Box(96.f,30.f,319.f,62.f),TEXT("HERO PREVIEW"),31.f,Brass,EGloamAlign::Left,EGloamFace::Bold);
	const auto Mode=Box(427.f,34.f,218.f,54.f);
	G.Hot(ModelId,Mode,0.f,true);
	G.Plate(Mode,G.Hovered==ModelId ? Lit : Raised,Live?Amber:BrassDim,9.f,CutTL|CutBR);
	G.Fit(Grow(Mode,-5.f),FString(G.bPad?TEXT("R3  "):TEXT("V  "))+(Live?TEXT("Show artwork"):TEXT("Live model")),18.f,Amber,EGloamAlign::Centre,EGloamFace::Bold);
	G.Fit(Box(660.f, 30.f, 178.f, 62.f), FString::Printf(TEXT("Hero %02d of %02d"), GloamIndex(Which) + 1, GloamCount<EGloamHeroClass>()),
		20.f, Brass, EGloamAlign::Right, EGloamFace::Bold);
	G.Fit(Box(887.f, 34.f, 302.f, 54.f), G.bPad ? TEXT("D-pad or LT / RT for skills") : TEXT("Arrows or mouse for skills"), 18.f, InkDim);
	const auto Tab = Box(1210.f, 34.f, 246.f, 54.f);
	G.Hot(StudyId, Tab, 0.f, true);
	G.Plate(Tab, G.Hovered == StudyId ? Lit : Raised, Study == EStudy::Overview ? BrassDim : Amber, 9.f, CutTL | CutBR);
	const TCHAR* PageName = Study == EStudy::Overview ? TEXT("Skill paths") : Study == EStudy::Paths ? TEXT("Masteries") : TEXT("Overview");
	G.Fit(Grow(Tab, -5.f), FString(G.bPad ? TEXT("L3  ") : TEXT("P  ")) + PageName, 19.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
	const FSlateRect Pick = Box(1481.f, 31.f, 343.f, 60.f);
	G.Hot(ChooseId, Pick, 0.f, true);
	G.Plate(Pick, G.Hovered == ChooseId ? Lit : Raised, Brass, 12.f, CutTL | CutBR);
	G.Fit(Pick, TEXT("Select this hero"), 21.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
	GloamPreviewLocal::Hero(G, Kind, Style, bAttack,Live);
	G.Plate(Box(786.f, 113.f, 1038.f, 146.f), GloamStyle::Plate, BrassDim, 18.f, CutTL | CutBR);
	G.ClassPicture(Which, Box(800.f, 129.f, 113.f, 113.f));
	const FString Description = GloamReach::Is(Which) ? FString(GloamReach::Crew(Which).Trait) : Kind.Blurb.ToString();
	// A 19 pt line needs 31 design pixels. Leave room for three lines
	// before the short resource note or the three mastery names.
	G.ParaIn(Box(936.f, 121.f, 865.f, 96.f), Description, 19.f, Ink);
	FString Trait;
	if (GloamReach::Is(Which))
	{
		const GloamReach::FCrew& Crew = GloamReach::Crew(Which);
		Trait = FString::Printf(TEXT("%s    /    %s    /    %s"), Crew.Branches[0], Crew.Branches[1], Crew.Branches[2]);
	}
	else { Trait = Kind.GaugeName.ToString() + TEXT(". ") + Resource; }
	G.Fit(Box(936.f, 218.f, 865.f, 34.f), Trait, 17.f, FMath::Lerp(Kind.GaugeColour, Ink, .48f));
	GloamPreviewLocal::Skills(G, Kind, Skill);
	if (Study == EStudy::Overview) { GloamPreviewLocal::Details(G, Kind, Skill); }
	else { GloamPreviewLocal::StudyCards(G, Which, Kind.Spells[Skill], Study); }
	G.Prompts({ { EGloamKey::Accept, TEXT("Select hero"), 0.f, false },
		{ EGloamKey::Prev, TEXT("Previous hero") }, { EGloamKey::Next, TEXT("Next hero") },
		{ EGloamKey::Act, Live ? (bAttack ? TEXT("Idle stance") : TEXT("Show cast")) : (bAttack ? TEXT("Standing pose") : TEXT("Attack pose")) }, { EGloamKey::Back, TEXT("Roster") } }, 96.f);
}


#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHeroPreviewTest, "Gloamdelve.Ui.HeroPreviews",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamHeroPreviewTest::RunTest(const FString& Parameters)
{
	using namespace GloamPreviewLocal;
	TSet<EGloamSpell> SkillsSeen;
	TSet<EPattern> Patterns;
	for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
	{
		const EGloamHeroClass Which = static_cast<EGloamHeroClass>(i);
		const FGloamClassInfo& Kind = GloamRules::Class(Which);
		const FString Name = GloamClassText::Word(Which);
		const FGloamItemBase* Weapon = GloamRules::FindBase(Kind.StartWeapon);
		TestTrue(Name + TEXT(" can wield its starter"), Weapon && Weapon->ForClass(Which) && !Weapon->HeldMesh.IsNone());
		TestTrue(Name + TEXT(" has visible class text"), !Kind.Name.IsEmpty() && !Kind.Blurb.IsEmpty() && !Kind.GaugeName.IsEmpty());
		for (int32 Branch = 0; Branch < 3; ++Branch)
		{
			const FGloamMasteryNode* Node = Keystone(Which, Branch);
			TestTrue(Name + TEXT(" has a readable mastery card"), Node && !Node->Name.IsEmpty() && !Node->Blurb.IsEmpty()
				&& !GloamRules::BranchName(Which, Branch).IsEmpty());
		}
		TSet<FString> Pad;
		for (int32 j = 0; j < GloamHeroPreview::Cards; ++j)
		{
			const EGloamSpell Skill = Kind.Spells[j];
			if (!TestTrue(Name + TEXT(" valid skill"), Skill > EGloamSpell::None && Skill < EGloamSpell::Count)) { continue; }
			const FGloamSpellInfo& Row = GloamRules::Spell(Skill);
			const FString Label = Name + TEXT(" / ") + Row.Name.ToString();
			const bool bBlow = GloamRules::DealsHarm(Skill);
			TestTrue(Label + TEXT(" support guidance agrees with combat"), bBlow == SupportTip(Skill).IsEmpty());
			TestTrue(Label + TEXT(" the basic primes a reaction"), j > 0 || bBlow);
			const FGloamSpellNumbers Numbers = GloamRules::SpellNumbers(Skill, 1);
			SkillsSeen.Add(Skill);
			Patterns.Add(Pattern(Skill));
			TestTrue(Label + TEXT(" belongs to hero"), Row.HeroClass == Which);
			TestTrue(Label + TEXT(" has preview and combat cue"), !Row.Name.IsEmpty() && !Row.Blurb.IsEmpty() && Pattern(Skill) != EPattern::Other);
			const EGloamElement First = GloamRules::HitElement(Kind.Spells[0],1,EGloamElement::Count);
			const EGloamElement Opening = GloamRules::HitElement(Skill,1,EGloamElement::Count);
			const FString Tip = GloamElements::ComboHint(First, Opening);
			TestTrue(Label + TEXT(" contextual elemental guidance"), !Tip.IsEmpty());
			if (First == Opening) { TestEqual(Label + TEXT(" matching elements show trait"), Tip, GloamElements::Trait(First)); }
			TestTrue(Label + TEXT(" finite cost and delay"), FMath::IsFinite(Numbers.Mana) && FMath::IsFinite(Numbers.Cooldown));
			TestTrue(Label + TEXT(" complete rank milestones"), !Row.RankFive.IsEmpty() && !Row.RankTen.IsEmpty());
			for (int32 Choice = 1; Choice <= 2; ++Choice)
			{
				if (!TestTrue(Label + TEXT(" has a path to preview"), GloamPaths::IsThere(Skill, Choice))) { continue; }
				const auto& Path = GloamPaths::Row(Skill, Choice);
				TestTrue(Label + TEXT(" has an illustrated path"), !Path.Blurb.IsEmpty() && !Path.Name.IsEmpty() && !GloamPathCards::Icon(Path).IsNone());
			}
			const FString Input = Binding(j, Row, true);
			if (j <= GloamConst::SpellButtons)
			{
				TestTrue(Label + TEXT(" begins on the bar"), !Input.IsEmpty() && GloamRules::TrainingRank(Kind, Skill) == 1);
				Pad.Add(Input);
			}
			else { TestTrue(Label + TEXT(" unlock level shown"), Input.Contains(FString::FromInt(Row.UnlockLevel))); }
		}
		TestEqual(Name + TEXT(" has six different controller bindings"), Pad.Num(), GloamConst::SpellButtons + 1);
	}
	TestEqual(TEXT("All hero skills previewed"), SkillsSeen.Num(), GloamCount<EGloamHeroClass>() * GloamHeroPreview::Cards);
	TestEqual(TEXT("All combat diagrams exercised"), Patterns.Num(), static_cast<int32>(EPattern::Other));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHeroPortraitTest, "Gloamdelve.Ui.HeroArt",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamHeroPortraitTest::RunTest(const FString& Parameters)
{
	TSet<FName> Art;
	for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
	{
		const EGloamHeroClass Which = static_cast<EGloamHeroClass>(i);
		const FGloamClassInfo& Kind = GloamRules::Class(Which);
		Art.Add(GloamMenus::PortraitName(Which));
		Art.Add(GloamClassText::IconName(Which));
		Art.Add(GloamHeroParts::EnumIcon(TEXT("T_Figure_"), Which));
		Art.Add(GloamHeroParts::EnumIcon(TEXT("T_Action_"), Which));
		for (EGloamSpell Skill : Kind.Spells) { Art.Add(GloamHeroParts::EnumIcon(TEXT("T_Spell_"), Skill)); }
		const FGloamItemBase* Weapon = GloamRules::FindBase(Kind.StartWeapon);
		if (TestNotNull(Kind.Name.ToString() + TEXT(" starter"), Weapon))
		{
			const FString Mesh = TEXT("/Game/Meshes/") + Weapon->HeldMesh.ToString();
			TestTrue(Mesh, FPackageName::DoesPackageExist(Mesh));
		}
	}
	for (FName Name : Art)
	{
		const FString Icon = TEXT("/Game/Icons/") + Name.ToString();
		TestTrue(Icon, FPackageName::DoesPackageExist(Icon));
	}
	TestEqual(TEXT("Unique class and skill art"), Art.Num(), (4 + GloamHeroPreview::Cards) * GloamCount<EGloamHeroClass>());
	return true;
}
#endif
