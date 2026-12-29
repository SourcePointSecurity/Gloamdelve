// Shared shapes keep an element recognizable in the roster and in combat.
#pragma once
#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

namespace GloamHeroParts
{
	// Every element keeps its symbol even when two colors look alike.
	inline void ElementMark(FGloamGui& G, EGloamElement Element, FVector2f Point, const FLinearColor& Tone)
	{
		using Kind = EGloamElement;
		const auto P = [Point](float X, float Y) { return Point + FVector2f(X, Y); };
		G.Disc(Point, 21.f, GloamStyle::WithAlpha(Tone, .085f));
		switch (Element)
		{
		case Kind::Force:
			G.Path({ P(0,-13), P(11,0), P(0,13), P(-11,0) }, Tone, 2.f, true);
			G.Disc(Point, 4.f, Tone);
			break;
		case Kind::Ember:
			G.Path({ P(-9,4), P(-1,-14), P(0,-3), P(6,-8), P(10,4), P(4,11), P(-4,11) }, Tone, 2.f, true);
			break;
		case Kind::Brine:
			for (float Y : { -5.f, 3.f }) { G.Path({ P(-13,Y), P(-6,Y-3), P(6,Y+3), P(13,Y) }, Tone, 2.5f); }
			break;
		case Kind::Volt:
			G.Path({ P(7,-12), P(-9,2), P(1,2), P(-6,13), P(10,-2), P(-1,-2) }, Tone, 2.f, true);
			break;
		case Kind::Frost:
			for (int32 I = 0; I < 3; ++I)
			{
				G.Line(GloamStyle::Around(Point,13.f,I*60.f), GloamStyle::Around(Point,13.f,180.f+I*60.f), Tone, 2.5f);
			}
			break;
		case Kind::Venom:
			G.Arc(P(0,4), 8.f, 90.f, 180.f, Tone, 2.f);
			G.Path({ P(-8,4), P(0,-12), P(8,4) }, Tone, 2.f);
			G.Disc(P(0,4), 2.5f, Tone);
			break;
		case Kind::Shade:
			G.Arc(Point, 12.f, 135.f, 270.f, Tone, 2.f);
			G.Arc(P(9,0), 9.f, 180.f, 180.f, Tone, 2.f);
			break;
		case Kind::Radiance:
			G.Disc(Point, 5.f, Tone);
			for (int32 I = 0; I < 8; ++I)
			{
				G.Line(GloamStyle::Around(Point,8.f,I*45.f), GloamStyle::Around(Point,14.f,I*45.f), Tone);
			}
			break;
		case Kind::Earth:
			G.Path({ P(-13,9), P(0,-12), P(13,9) }, Tone, 2.f, true);
			G.Line(P(-9,2), P(9,2), Tone);
			break;
		case Kind::Wind:
			G.Line(P(-13,-3), P(3,-3), Tone);
			G.Arc(P(3,-8), 5.f, -90.f, 270.f, Tone, 2.f);
			G.Line(P(-11,4), P(8,4), Tone);
			G.Arc(P(8,9), 5.f, 0.f, 260.f, Tone, 2.f);
			break;
		default: break;
		}
	}
}
