// Signature floor marks for the outer sea. Stage adds beats, never removes warning time.
	// The Baleen Monarch
	case SpoutRun:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Pair = H + D * (I * 284. - 196.);
			for (int32 Way : { -1, 1 }) { W.Dot(Pair + S * (Way * (248. + I * 36.)), 162.f, I * 0.47f); }
		}
		W.Line(B, H + D * 518., 108.f, 1.24f + Stage * 0.47f, 1.28f);
		break;
	case UndertowDrums:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Beat = H - D * (I * 214.);
			W.Dot(Beat, 128.f + I * 17.f, I * 0.49f);
			W.Across(Beat, S, 441.f, 56.f, I * 0.49f + 0.27f);
		}
		break;
	case WhaleFall:
		W.Dot(B, 296.f, 0.f, 1.36f);
		W.Arc(B, 577.f, 5 + Stage, 174.f, -117.f, 234.f / (4 + Stage), 0.79f, 0.22f);
		W.Track(203.f, 2.11f + Stage * 0.22f);
		break;

	// The Verdigris Lord
	case PennyRain:
		W.Wheel(H, 454.f, 5 + Stage, 121.f, 16.f, 0.f, 0.22f);
		W.Pool(H, 177.f, 1.27f + Stage * 0.22f, 2.87f);
		W.Dot(H, 260.f, 1.79f + Stage * 0.22f, 1.24f);
		for (int32 I = 0; I < Stage; ++I) { W.Track(119.f, 2.53f + I * 0.58f); }
		break;
	case VerdantRust:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Rust = H + W.Ray(42.f + I * 121.f) * (364. - I * 51.);
			W.Pool(Rust, 119.f, I * 0.52f, 2.65f);
			W.Element(EGloamElement::Venom);
		}
		W.Line(B, H, 72.f, 1.73f + Stage * 0.52f);
		break;
	case CopperTracks:
		for (int32 Way : { -1, 1 })
		{
			W.Line(B + S * (Way * 152.), H + S * (Way * 266.) + D * 348., 69.f, 0.f);
		}
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Across(H + D * (187. - I * 263.), S, 305.f, 57.f, 0.83f + I * 0.44f);
			W.Element(EGloamElement::Volt);
		}
		break;

	// The Skiff of Mirrors
	case GhostRace:
		for (int32 Way : { -1, 1 }) { W.Line(B + S * (Way * 335.), H + D * 353. + S * (Way * 335.), 83.f, 0.f); }
		W.Line(B, H + D * 353., 99.f, 0.92f, 1.13f);
		W.Dot(H, 154.f, 1.52f);
		for (int32 I = 0; I < Stage; ++I)
		{
			W.Across(H + D * (I ? -260. : 260.), S, 543.f, 58.f, 2.19f + I * 0.67f);
			W.Track(103.f, 2.56f + I * 0.67f);
		}
		break;
	case SilverKeel:
		W.Line(H + D * 317., B, 91.f, 0.f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Stern = B + D * (229. + I * 201.);
			W.Dot(Stern + S * 274., 146.f, 0.53f + I * 0.53f);
			W.Dot(Stern - S * 274., 146.f, 0.79f + I * 0.53f);
		}
		break;
	case MirrorVolley:
		W.Fan(B, 218.f, 1112.f, 3 + Stage, 57.f, -48.f, 96.f / (2 + Stage), 0.f, 0.14f);
		W.Fan(H, 217.f, 799.f, 3 + Stage, 51.f, 237.f, -114.f / (2 + Stage), 1.14f, 0.2f);
		break;

	// The Potter's Bull
	case KilnRush:
		W.Line(B, H + D * 238., 101.f, 0.f, 1.28f);
		W.Dot(H + D * 238., 192.f, 0.64f);
		W.Arc(H + D * 238., 321.f, 2 + Stage, 123.f, 116.f, 128.f / (Stage + 1), 1.55f, 0.27f);
		break;
	case GlazePool:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Glaze = H + D * (I * 252. - 102.) + S * (I % 2 ? -214. : 214.);
			W.Pour(Glaze, 162.f, I * 0.21f, EGloamBossFloor::Oil);
			W.Dot(Glaze, 194.f, 0.62f + I * 0.53f);
		}
		W.Across(H, D, 518.f, 83.f, 1.87f + Stage * 0.53f);
		break;
	case ClayFracture:
		W.Across(H, S, 574.f, 67.f, 0.f);
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Chip = H + S * ((I - 1) * 242.);
			W.Line(Chip, Chip + W.Ray(I % 2 ? 153.f : 23.f) * 426., 52.f, 0.56f + 0.34f * I);
		}
		break;

	// The Scarlet Sleeper
	case SleepWalk:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Bud = H + D * ((I - 2) * 232.) + S * (I % 2 ? 307. : -307.);
			W.Pool(Bud, 139.f, 0.31f * I, 2.55f);
		}
		W.Dot(H, 168.f, 1.04f);
		for (int32 I = 0; I < 2 + Stage; ++I) { W.Track(141.f, 1.62f + I * 0.57f); }
		break;
	case PetalDrift:
		W.Arc(H - D * 173., 378.f, 4 + Stage, 117.f, 62.f, 175.f / (3 + Stage), 0.f, 0.25f);
		W.Arc(H + D * 173., 437.f, 3 + Stage, 141.f, -81.f, 163.f / (2 + Stage), 1.33f, 0.27f);
		break;
	case PollenBlight:
		W.Pool(B, 235.f, 0.f, 3.51f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Track(130.f + 11.f * I, 0.43f + I * 0.69f);
			W.Pool(B + D * (273. + I * 209.), 111.f, 0.81f + I * 0.69f, 2.36f);
		}
		break;

	// The North Duelist
	case TrueNorth:
		W.Fan(H, 239.f, 843.f, 4, 55.f, 0.f, 90.f, 0.f, 0.f);
		for (int32 I = 0; I <= Stage; ++I)
		{
			W.Line(B, B + W.Ray(I * 39.f) * (Distance + 325.), 75.f, 0.95f + I * 0.54f, 1.19f);
		}
		break;
	case NeedleFlurry:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Point = H + D * 318. + S * (I % 2 ? 161. : -161.);
			W.Line(B + S * ((I - 1) * 117.), Point, 47.f, 0.36f * I);
		}
		W.Line(B, H + D * 504., 97.f, 1.49f + Stage * 0.36f, 1.21f);
		break;
	case FalseBearing:
		W.Fan(H, 291.f, 689.f, 4, 67.f, 45.f, 90.f, 0.f, 0.22f);
		W.Wheel(H, 290.f, 3 + Stage, 115.f, 0.f, 1.28f, 0.27f);
		W.Track(169.f, 2.21f + Stage * 0.27f);
		break;

	// The Dust Cantor
	case BellDust:
		W.Arc(H, 525.f, 5 + Stage, 117.f, 16.f, 144.f / (4 + Stage), 0.f, 0.19f);
		W.Track(145.f, 0.95f + 0.19f * Stage);
		W.Across(H - S * (Hand * 211.), D, 739.f, 107.f, 1.66f + 0.19f * Stage);
		break;
	case ChoirWings:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			for (int32 Wing : { -1, 1 })
			{
				const FVector Edge = W.Ray(Wing * (26.f + I * 29.f));
				W.Line(B + Edge * 158., B + Edge * 945., 86.f, I * 0.57f);
			}
		}
		W.Dot(B, 221.f, 1.34f + Stage * 0.57f);
		break;
	case QuietHour:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Note = W.Ray(180.f + I * 41.f);
			W.Dot(H + Note * 393., 158.f, I * 0.41f);
			W.Line(H + Note * 257., H - Note * 614., 53.f, 0.72f + I * 0.41f);
		}
		break;

	// Mother Tallow
	case WaxWake:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Wick = H + W.Ray(105.f * I) * (331. + 36. * I);
			W.Pour(Wick, 142.f, I * 0.16f, EGloamBossFloor::Oil);
			W.Dot(Wick, 171.f, 0.51f + I * 0.42f);
			W.Element(EGloamElement::Ember);
		}
		break;
	case LampMarch:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			W.Dot(H + D * ((I - 1) * 218.) + S * (I % 2 ? -258. : 258.), 132.f, 0.45f * I);
		}
		W.Line(B, H + D * 493., 91.f, 1.94f + 0.45f * Stage);
		break;
	case LanternFeast:
		W.Wheel(B, 472.f, 4 + Stage, 139.f, 21.f, 0.f, 0.27f);
		W.Dot(B, 284.f, 1.42f + Stage * 0.27f);
		W.Element(EGloamElement::Ember);
		for (int32 I = 0; I <= Stage; ++I) { W.Track(124.f, 1.97f + I * 0.43f); }
		break;

	// The Hook Marshal
	case HookSwing:
		W.Line(B, H, 62.f, 0.f);
		W.Dot(H, 165.f, 0.38f);
		for (int32 I = 0; I < 1 + Stage; ++I)
		{
			const FVector Tip = B + W.Ray((I + 1) * 37.f) * FMath::Max(Distance, 418.);
			W.Line(B, Tip, 52.f, 0.88f + I * 0.49f);
			W.Dot(Tip, 135.f, 1.14f + I * 0.49f);
		}
		W.Line(B, H + D * 201., 89.f, 2.01f + Stage * 0.49f);
		break;
	case DroppedCargo:
		W.Track(204.f, 0.f);
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Crate = H + D * ((I - 1) * 221.) + S * (I % 2 ? 255. : -255.);
			W.Dot(Crate, 167.f, 0.59f + I * 0.38f);
			W.Across(Crate, W.Ray(I * 83.f), 307.f, 54.f, 1.04f + I * 0.38f);
		}
		break;
	case WinchLock:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Cable = W.Ray(62.f + I * 73.f);
			W.Line(H + Cable * 679., H + Cable * 108., 57.f, 0.46f * I);
		}
		W.Dot(H, 223.f, 1.66f + Stage * 0.46f, 1.27f);
		break;

	// The Dynamo Ray
	case PowerLoop:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const float Gap = 360.f / (3 + Stage);
			const FVector Node = H + W.Ray(Gap * I) * 396.;
			W.Pour(Node, 126.f, 0.f, EGloamBossFloor::Water);
			W.Line(Node, H + W.Ray(Gap * (I + 1)) * 396., 63.f, 0.36f + I * 0.37f);
			W.Element(EGloamElement::Volt);
		}
		W.Dot(H, 176.f, 1.88f + Stage * 0.37f);
		break;
	case JumpStart:
		W.Pour(B, 235.f, 0.f, EGloamBossFloor::Water);
		W.Dot(B, 252.f, 0.59f, 1.19f);
		W.Fan(B, 297.f, 1079.f, 4 + Stage, 68.f, -87.f, 174.f / (3 + Stage), 1.13f, 0.23f);
		break;
	case SparkShoal:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Fry = H + W.Ray(I * 149.f) * 388.;
			W.Dot(Fry, 97.f, I * 0.28f);
			W.Line(Fry, H + W.Ray((I + 1) * 149.f) * 388., 43.f, 0.46f + I * 0.28f);
		}
		break;

	// The Reed Baron
	case LongTongue:
		W.Line(B, H + D * 168., 79.f, 0.f, 1.13f);
		W.Arc(H, 411.f, 2 + Stage, 144.f, 51.f, 258.f / (Stage + 1), 0.84f, 0.20f);
		W.Line(H + D * 168., B, 62.f, 1.55f + Stage * 0.20f);
		break;
	case PadLeap:
		W.Dot(H, 201.f, 0.f, 1.24f);
		W.Wheel(H, 352.f, 4 + Stage, 121.f, 37.f, 0.77f, 0.21f);
		W.Pour(H, 169.f, 1.18f, EGloamBossFloor::Water);
		break;
	case BubbleNest:
		W.Arc(H, 426.f, 4 + Stage, 159.f, -49.f, 236.f / (3 + Stage), 0.f, 0.28f);
		W.Dot(H, 208.f, 1.52f + Stage * 0.28f);
		W.Track(112.f, 2.14f + Stage * 0.28f);
		break;

	// The Noon Jackal
	case NoonShadow:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Axis = W.Ray(I * 58.f);
			W.Line(B + Axis * 172., B + Axis * 1016., 77.f, I * 0.58f);
			W.Pool(B + Axis * 383., 107.f, 0.46f + I * 0.58f, 1.97f);
		}
		break;
	case HourArc:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Across(B, W.Ray(I * 30.f), 994.f, 53.f, 0.48f * I);
		}
		W.Arc(B, 587.f, 4 + Stage, 124.f, -37.f, 38.f, 1.59f, 0.21f);
		break;
	case SearingSand:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Sun = H + S * ((I - 1) * 252.) + D * (I % 2 ? 141. : -141.);
			W.Pool(Sun, 128.f, 0.37f * I, 2.24f);
			W.Element(EGloamElement::Ember);
		}
		W.Line(H + D * 433., B, 96.f, 1.41f + Stage * 0.37f);
		break;

	// The Foam Sculptor
	case BasinFlow:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Basin = H + D * (I * 279. - 294.);
			W.Pour(Basin, 164.f, 0.24f * I, EGloamBossFloor::Water);
			W.Across(Basin, S, 542.f + 77.f * I, 88.f, 0.46f + 0.5f * I);
		}
		break;
	case MarbleColumns:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector RowAt = H + D * ((I - 1) * 307.);
			W.Dot(RowAt - S * 307., 157.f, I * 0.42f);
			W.Dot(RowAt + S * 307., 157.f, I * 0.42f);
		}
		W.Across(H, D, 824.f, 103.f, 1.56f + 0.42f * Stage);
		break;
	case LatherBurst:
		W.Pour(H, 198.f, 0.f, EGloamBossFloor::Water);
		W.Dot(H, 224.f, 0.36f);
		W.Wheel(H, 419.f, 5 + Stage, 143.f, 5.f, 1.09f, 0.17f);
		W.Element(EGloamElement::Frost);
		break;

	// The Basalt Albatross
	case Breakwater:
		for (int32 Way : { -1, 1 }) { W.Line(B, H + S * (Way * 328.) + D * 369., 93.f, 0.f); }
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			for (int32 Wing : { -1, 1 })
			{
				W.Dot(H + D * (I * 246. - 156.) + S * (Wing * (349. - 87. * I)), 124.f, 0.94f + I * 0.48f);
			}
		}
		break;
	case ClifftopGust:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Across(H + D * (324. - I * 238.), W.Ray(64.f + 12.f * I), 836.f - I * 57.f, 68.f, I * 0.44f);
		}
		W.Track(151.f, 1.61f + Stage * 0.44f);
		break;
	case FeatherFall:
		for (int32 I = 0; I < 5 + Stage; ++I)
		{
			const FVector Plume = H + W.Ray(I * 143.f + 42.f) * (219. + I * 53.);
			W.Dot(Plume, 123.f, 0.24f * I);
			if (I % 2) { W.Line(Plume, Plume - D * 476., 51.f, 0.51f + 0.24f * I); }
		}
		break;

	// The Sulfur Wyrm
	case VentRake:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Vent = H + S * ((I - 1 - Stage * 0.5) * 281.);
			W.Pour(Vent, 108.f, 0.28f * I, EGloamBossFloor::Oil);
			W.Across(Vent, D, 412.f, 68.f, 0.56f + 0.45f * I);
			W.Element(EGloamElement::Ember);
		}
		W.Track(158.f, 2.14f + Stage * 0.45f);
		break;
	case SulfurBreath:
		W.Fan(B, 197.f, 973.f, 4 + Stage, 63.f, -59.f, 118.f / (3 + Stage), 0.f, 0.25f);
		W.Pool(H, 181.f, 1.25f + Stage * 0.25f, 3.21f);
		W.Element(EGloamElement::Venom);
		break;
	case FaultLine:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Crack = H + D * (I * 233. - 405.) + S * (I % 2 ? -126. : 126.);
			W.Line(Crack, Crack + D * 233. + S * (I % 2 ? 252. : -252.), 82.f, 0.33f * I);
			W.Dot(Crack, 113.f, 0.69f + 0.33f * I);
		}
		break;

	// The Screw Pine
	case SpiralRoot:
		W.Dot(B, 213.f, 0.f);
		for (int32 I = 0; I < 5 + Stage * 2; ++I)
		{
			W.Pool(B + W.Ray(61.f * I) * (223. + I * 99.), 83.f + 6.f * I, I * 0.31f + 0.47f, 2.19f);
		}
		W.Dot(H, 210.f, 2.26f + Stage * 0.62f);
		break;
	case ThornCage:
		W.Fan(H, 306.f, 616.f, 5 + Stage, 72.f, -28.f, 360.f / (5 + Stage), 0.f, 0.12f);
		W.Dot(H, 284.f, 1.03f, 1.26f);
		W.Across(H, S, 718.f, 76.f, 1.97f);
		break;
	case NeedleBed:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Thorn = H + S * (I % 2 ? 278. : -278.) + D * (I * 287. - 327.);
			W.Pool(Thorn, 114.f, 0.35f * I, 3.31f);
			W.Line(Thorn, Thorn + S * (I % 2 ? -393. : 393.), 49.f, 0.5f + 0.35f * I);
		}
		break;

	// The Ruby Behemoth
	case RedRift:
		W.Line(B, H + D * 307., 109.f, 0.f, 1.22f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Split = B + D * (Distance * (I + 1) / (3 + Stage));
			for (int32 Way : { -1, 1 }) { W.Line(Split, Split + D * 103. + S * (Way * 423.), 62.f, 0.91f + I * 0.51f); }
		}
		W.Dot(H + D * 307., 241.f, 2.13f + Stage * 0.51f);
		break;
	case CrystalShoulder:
		W.Line(B, H + D * 301., 134.f, 0.f, 1.32f);
		W.Arc(H + D * 301., 482.f, 3 + Stage, 164.f, -81.f, 162.f / (2 + Stage), 0.87f, 0.29f);
		W.Element(EGloamElement::Earth);
		break;
	case ShatterPoint:
		W.Dot(H, 209.f, 0.f, 1.22f);
		W.Fan(H, 271.f, 739.f, 5 + Stage, 59.f, 31.f, 360.f / (5 + Stage), 0.79f, 0.18f);
		W.Track(141.f, 2.1f + Stage * 0.18f);
		break;

	// The Folded Admiral
	case PaperSquall:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Beak = H + S * (I % 2 ? 148. : -148.) + D * (I * 264. - 272.);
			W.Line(Beak - D * 391. + S * (I % 2 ? 477. : -477.), Beak, 52.f, 0.47f * I);
			W.Dot(Beak, 151.f, 0.47f * I + 0.48f);
		}
		break;
	case FoldLine:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Crease = H + D * (271. - I * 231.);
			W.Across(Crease, S, 631.f, 56.f, I * 0.61f);
			W.Line(Crease - S * (Hand * 413.), Crease + D * 407., 71.f, 0.32f + I * 0.61f);
		}
		break;
	case SparrowDive:
		W.Dot(H, 185.f, 0.f, 1.21f);
		W.Fan(H, 224.f, 624.f, 3 + Stage, 57.f, 119.f, 122.f / (2 + Stage), 0.84f, 0.22f);
		W.Across(H, S, 659.f, 61.f, 1.77f + Stage * 0.22f);
		break;

	// The Jar Bearer
	case HangingJars:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Pot = H + W.Ray(117.f * I + 27.f) * 329.;
			W.Line(B, Pot, 51.f, I * 0.62f);
			W.Dot(Pot, 196.f, 0.48f + I * 0.62f);
			W.Pour(Pot, 146.f, 1.12f + I * 0.62f, EGloamBossFloor::Water);
		}
		W.Track(152.f, 1.87f + Stage * 0.62f);
		break;
	case BrokenVessel:
		W.Pour(H, 239.f, 0.f, EGloamBossFloor::Water);
		W.Dot(H, 195.f, 0.52f);
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Rim = W.Ray(360.f * I / (4 + Stage));
			W.Line(H + Rim * 213., H + Rim * 731., 58.f, 1.13f + I * 0.24f);
		}
		break;
	case VesselRain:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Track(151.f, I * 0.6f);
			W.Pour(H + W.Ray(121.f * I) * 318., 139.f, 0.54f + I * 0.6f, EGloamBossFloor::Water);
		}
		W.Across(H, D, 609.f, 68.f, 1.92f + 0.6f * Stage);
		W.Element(EGloamElement::Volt);
		break;

	// The Reef Smith
	case CoralForge:
		W.Dot(H, 222.f, 0.f, 1.22f);
		for (int32 Side : { 0, 1 }) { W.Fan(H, 281.f, 827.f, 2 + Stage, 58.f, 180.f * Side - 27.f, 54.f / (1 + Stage), 0.87f + 0.61f * Side, 0.16f); }
		W.Dot(H, 189.f, 2.41f + Stage * 0.16f, 1.34f);
		break;
	case SmithsTongs:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Tip = H + D * (431. - I * 271.);
			for (int32 Arm : { -1, 1 })
			{
				W.Line(B + S * (Arm * 259.), Tip + S * (Arm * (226. - 62. * I)), 79.f, I * 0.62f);
			}
		}
		W.Dot(H, 164.f, 1.45f + Stage * 0.62f);
		break;
	case RedBlow:
		W.Dot(B + D * 271., 197.f, 0.f, 1.27f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Strike = H + S * (I % 2 ? -231. : 231.);
			W.Dot(Strike, 163.f, 0.64f + I * 0.54f);
			W.Pool(Strike + D * ((I - 1) * 245.), 125.f, 1.09f + I * 0.54f, 2.49f);
		}
		break;

	// The Iron Harpoon
	case SpearCast:
		W.Line(B, H + D * 486., 74.f, 0.f, 1.19f);
		W.Dot(H + D * 486., 175.f, 0.42f);
		for (int32 I = 0; I <= Stage; ++I)
		{
			const FVector Cable = H + D * (197. - 223. * I);
			for (int32 Way : { -1, 1 }) { W.Line(Cable, Cable + D * 195. + S * (Way * 241.), 56.f, 0.88f + I * 0.57f); }
		}
		W.Line(H + D * 486., B, 89.f, 1.72f + Stage * 0.57f);
		break;
	case NetClosing:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Axis = W.Ray(47.f + 89.f * I);
			W.Across(H + Axis * (493. - 74. * I), W.Ray(137.f + 89.f * I), 518.f, 61.f, 0.36f * I);
		}
		W.Track(198.f, 1.32f + 0.36f * Stage);
		break;
	case HuntingHorn:
		W.Arc(B, 369.f, 4, 137.f, -75.f, 50.f, 0.f, 0.16f);
		W.Arc(B, 729.f, 4 + Stage, 149.f, -84.f, 168.f / (3 + Stage), 0.85f, 0.23f);
		W.Line(B, H + D * 219., 76.f, 2.f + 0.23f * Stage);
		break;

	// The Lace Weaver
	case WindRose:
		W.Fan(B, 267.f, 1125.f, 4, 61.f, 0.f, 90.f, 0.f, 0.f);
		W.Fan(B, 310.f, 1072.f, 1 + 2 * Stage, 69.f, 45.f, 72.f, 0.71f, 0.38f);
		W.Dot(B, 299.f, 1.55f + 0.76f * Stage, 1.15f);
		break;
	case SailCloth:
		W.Line(B, H + D * 419., 66.f, 0.f);
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Rib = B + D * (Distance * (I + 1) / (3 + Stage));
			W.Line(Rib, Rib - D * 104. + S * (Hand * (251. + I * 113.)), 71.f, 0.51f + 0.41f * I);
		}
		W.Track(153.f, 1.86f + 0.41f * Stage);
		break;
	case MillRace:
		W.Line(B, H + D * 418., 87.f, 0.f, 1.19f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Across(H + D * (337. - 217. * I), W.Ray(36.f + 58.f * I), 573.f, 67.f, 0.81f + 0.5f * I);
		}
		break;

	// The Spine Colossus
	case PinCushion:
		for (int32 I = 0; I < 6 + 2 * Stage; ++I)
		{
			const FVector Thorn = W.Ray(I * 180.f / (3 + Stage));
			W.Line(H + Thorn * 812., H + Thorn * 256., 53.f, I * 0.19f);
		}
		W.Pool(H, 219.f, 1.51f + 0.38f * Stage, 2.74f);
		break;
	case BarbStorm:
		W.Fan(B, 241.f, 1104.f, 5 + Stage, 54.f, -118.f, 236.f / (4 + Stage), 0.f, 0.19f);
		for (int32 I = 0; I < 2 + Stage; ++I) { W.Track(111.f, 1.35f + I * 0.47f); }
		break;
	case NeedleRing:
		W.Wheel(H, 378.f, 5 + Stage, 109.f, 18.f, 0.f, 0.15f);
		W.Wheel(H, 623.f, 5 + Stage, 148.f, 43.f, 1.16f, 0.21f);
		W.Pool(H, 151.f, 2.39f + Stage * 0.21f, 2.69f);
		break;

	// The Fossil Queen
	case AmberDrop:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Pool(H + W.Ray(I * 137.f) * (275. + I * 58.), 136.f, 0.65f * I, 3.18f);
			W.Track(163.f, 0.36f + I * 0.65f);
		}
		break;
	case ResinVeins:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Vein = H + W.Ray(133.f * I) * 452.;
			W.Line(H, Vein, 57.f, I * 0.49f);
			W.Pool(Vein, 136.f, 0.47f + I * 0.49f, 3.22f);
		}
		break;
	case HiveWake:
		W.Wheel(B, 417.f, 6, 129.f, 30.f, 0.f, 0.13f);
		W.Fan(B, 203.f, 949.f, 3 + Stage, 61.f, -57.f, 114.f / (2 + Stage), 1.19f, 0.23f);
		W.Dot(B, 249.f, 2.07f + 0.23f * Stage);
		break;

	// The Fossil Ram
	case RamGate:
		W.Line(B, H + D * 228., 107.f, 0.f, 1.33f);
		for (int32 I = 0; I <= Stage; ++I)
		{
			const FVector Door = H - D * (I * 249.) + S * (I % 2 ? 171. : -171.);
			W.Line(Door - S * 687., Door - S * 169., 68.f, 0.93f + 0.54f * I);
			W.Line(Door + S * 169., Door + S * 687., 68.f, 0.93f + 0.54f * I);
		}
		W.Across(H + D * 228., S, 435.f, 74.f, 1.56f + Stage * 0.54f);
		W.Dot(H + D * 228., 215.f, 2.13f + Stage * 0.54f);
		break;
	case HornSweep:
		W.Arc(B, 347.f, 4 + Stage, 159.f, -104.f, 208.f / (3 + Stage), 0.f, 0.22f);
		W.Fan(B, 253.f, 957.f, 3 + Stage, 77.f, 76.f, -152.f / (2 + Stage), 1.04f, 0.27f);
		break;
	case WhiteMaze:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Wall = H + D * (I * 284. - 368.);
			W.Line(Wall + S * (I % 2 ? 594. : -594.), Wall + S * (I % 2 ? -186. : 186.), 67.f, I * 0.55f);
		}
		W.Across(H, D, 866.f, 88.f, 1.81f + Stage * 0.55f);
		break;

	// The Umbra Oracle
	case BlackHalo:
		W.Wheel(H, 462.f, 6 + Stage, 132.f, 0.f, 0.f, 0.13f);
		W.Dot(H, 291.f, 1.26f, 1.24f);
		for (int32 I = 0; I <= Stage; ++I) { W.Track(177.f, 1.91f + I * 0.7f); }
		break;
	case LunarPull:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Axis = W.Ray(41.f + 137.f * I);
			W.Line(B + Axis * 981., B + Axis * 184., 84.f, 0.47f * I);
		}
		W.Dot(B, 305.f, 1.5f + Stage * 0.47f, 1.31f);
		break;
	case CrescentRoad:
		W.Arc(H + S * (Hand * 334.), 411.f, 5 + Stage, 115.f, -176.f, 162.f / (4 + Stage), 0.f, 0.21f);
		W.Arc(H - S * (Hand * 334.), 455.f, 5 + Stage, 128.f, 171.f, -157.f / (4 + Stage), 1.1f, 0.24f);
		W.Track(150.f, 2.55f + Stage * 0.24f);
		break;

	// The Cinder Isle
	case IslandDrift:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Island = H + D * (I * 246. - 154.) + S * (I % 2 ? 561. : -561.);
			const FVector Stop = H + D * (I * 185. - 125.);
			W.Dot(Island, 181.f, 0.61f * I);
			W.Line(Island, Stop, 112.f, 0.39f + I * 0.61f);
			W.Pool(Stop, 143.f, 0.91f + I * 0.61f, 2.38f);
		}
		break;
	case PumiceRoll:
		W.Line(B, H + D * 381., 132.f, 0.f, 1.31f);
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Pool(H + D * (325. - 199. * I) + S * (I % 2 ? 153. : -153.), 122.f, 0.67f + I * 0.31f, 2.31f);
			W.Element(EGloamElement::Ember);
		}
		break;
	case SinkHole:
		W.Wheel(H, 547.f, 4 + Stage, 163.f, 0.f, 0.f, 0.15f);
		W.Dot(H, 277.f, 1.15f, 1.38f);
		W.Pool(H, 179.f, 1.81f, 2.78f);
		for (int32 I = 0; I < Stage; ++I) { W.Track(138.f, 2.21f + I * 0.62f); }
		break;

	// The Indigo Spinner
	case DyeThread:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Thread = H + D * (255. * I - 336.);
			const FVector End = Thread + D * 165. + S * (I % 2 ? -498. : 498.);
			W.Line(Thread * 2. - End, End, 52.f, 0.44f * I);
			W.Pool(End, 145.f, 0.55f + 0.44f * I, 2.9f);
		}
		W.Track(137.f, 2.1f + Stage * 0.44f);
		break;
	case BlueStain:
		W.Track(163.f, 0.f);
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Dye = H + W.Ray(53.f * I - 32.f) * (226. + I * 63.);
			W.Pool(Dye, 119.f, 0.53f + I * 0.37f, 3.29f);
		}
		break;
	case WeftKnife:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Weft = H + D * (I * 299. - 196.);
			W.Across(Weft, W.Ray(I % 2 ? 53.f : -53.f), 626.f, 49.f, I * 0.53f);
			W.Across(Weft + D * 84., W.Ray(I % 2 ? -53.f : 53.f), 548.f, 49.f, I * 0.53f + 0.26f);
		}
		W.Dot(H, 198.f, 1.55f + Stage * 0.53f);
		break;

	// The Blade Heron
	case ReedFencing:
		W.Line(B, H, 78.f, 0.f, 1.16f);
		W.Dot(H, 147.f, 0.42f);
		for (int32 I = 0; I <= Stage; ++I)
		{
			for (int32 Way : { -1, 1 })
			{
				W.Line(H + S * (Way * 561.), H + D * 355. - S * (Way * (41. + I * 97.)), 48.f, 0.92f + I * 0.63f);
			}
		}
		W.Line(B, H + D * 466., 93.f, 1.83f + Stage * 0.63f, 1.32f);
		break;
	case CraneStep:
		W.Dot(H, 146.f, 0.f, 1.15f);
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Wing = W.Ray(I * 58.f);
			W.Line(H + Wing * 148., H + Wing * 724., 72.f, 0.71f + I * 0.38f);
		}
		break;
	case ScissorGarden:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Stem = H + D * ((I - 1) * 341.);
			W.Across(Stem, W.Ray(47.f), 437.f, 52.f, I * 0.63f);
			W.Across(Stem, W.Ray(-47.f), 478.f, 57.f, I * 0.63f + 0.24f);
		}
		W.Across(H, S, 814.f, 83.f, 1.57f + Stage * 0.63f);
		break;

	// The Floe Breaker
	case BowWave:
		W.Line(B, H + D * 329., 94.f, 0.f, 1.24f);
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			for (int32 Way : { -1, 1 })
			{
				W.Dot(B + D * (Distance * (I + 1) / (3 + Stage)) + S * (Way * (202. + 103. * I)), 151.f, 0.51f + I * 0.38f);
			}
		}
		break;
	case IceFracture:
		W.Line(B, H + D * 378., 72.f, 0.f);
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector BreakAt = H + D * (I * 216. - 302.);
			W.Line(BreakAt, BreakAt - D * 123. + S * (I % 2 ? 423. : -423.), 63.f, 0.53f + I * 0.39f);
			W.Pour(BreakAt, 126.f, 1.19f + I * 0.39f, EGloamBossFloor::Water);
		}
		break;
	case FrozenCargo:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Block = H + S * (I % 2 ? 268. : -268.) + D * (I * 249. - 178.);
			W.Dot(Block, 187.f, I * 0.68f);
			W.Line(Block, Block + D * 571., 116.f, 0.53f + I * 0.68f);
		}
		W.Track(153.f, 1.89f + Stage * 0.68f);
		break;

	// The Spiral Singer
	case EchoChamber:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Arc(B, 319.f + I * 206.f, 3, 103.f + I * 8.f, -49.f + I * 8.f, 44.f, I * 0.63f, 0.12f);
		}
		break;
	case SonicShell:
		W.Dot(B, 236.f, 0.f);
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Pulse = B + D * (297. + I * 181.);
			W.Across(Pulse, S, 212.f + I * 111.f, 78.f, 0.51f + I * 0.35f);
		}
		break;
	case WhisperWall:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Centre = H + S * ((I - 1) * 306.);
			W.Line(Centre - D * 691., Centre - D * 119., 63.f, 0.47f * I);
			W.Line(Centre + D * 141., Centre + D * 738., 63.f, 0.47f * I + 0.25f);
		}
		W.Track(147.f, 1.68f + 0.47f * Stage);
		break;

	// The Sawtooth King
	case FrenzyRun:
		W.Line(B, H + D * 385., 111.f, 0.f, 1.31f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Jaw = H + D * (305. - 252. * I);
			for (int32 Way : { -1, 1 }) { W.Line(Jaw + S * (Way * 389.), Jaw - D * 169., 56.f, 0.83f + 0.41f * I); }
		}
		W.Dot(H + D * 385., 229.f, 1.8f + Stage * 0.41f);
		break;
	case JawClamp:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const double Gap = 373. - I * 89.;
			W.Across(H + S * Gap, D, 488.f, 81.f, I * 0.56f);
			W.Across(H - S * Gap, D, 488.f, 81.f, I * 0.56f);
		}
		W.Line(B, H + D * 461., 102.f, 1.41f + Stage * 0.56f, 1.29f);
		break;
	case FeedingGround:
		W.Pool(H, 197.f, 0.f, 3.04f);
		W.Arc(H, 449.f, 5 + Stage, 146.f, -72.f, 265.f / (4 + Stage), 0.67f, 0.22f);
		W.Line(H + D * 728., B, 87.f, 1.94f + 0.22f * Stage);
		break;

	// The Cage Mother
	case IronBasket:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const float Turn = 360.f / (4 + Stage);
			W.Line(H + W.Ray(I * Turn) * 512., H + W.Ray((I + 1) * Turn) * 512., 65.f, 0.27f * I);
		}
		W.Dot(H, 269.f, 1.17f + 0.27f * Stage, 1.23f);
		W.Dot(H - D * 146., 167.f, 1.75f + 0.27f * Stage);
		for (int32 I = 0; I <= Stage; ++I) { W.Track(122.f, 2.29f + I * 0.52f); }
		break;
	case WhitePearls:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Pearl = H + D * ((I - 1) * 229.) + S * (I % 2 ? -341. : 341.);
			W.Dot(Pearl, 132.f, 0.44f * I);
			W.Dot(Pearl + S * (I % 2 ? 276. : -276.), 158.f, 0.55f + 0.44f * I);
		}
		break;
	case DredgingHook:
		W.Line(B, H + D * 369., 59.f, 0.f);
		W.Arc(H, 372.f, 3 + Stage, 179.f, 0.f, 139.f / (2 + Stage), 0.49f, 0.34f);
		W.Line(H + W.Ray(139.f) * 372., B, 92.f, 1.78f + Stage * 0.34f, 1.14f);
		break;

	// The Lightning Stag
	case SkyBranch:
		W.Line(B, H + D * 109., 71.f, 0.f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector ForkAt = B + D * (Distance * (I + 1) / (3 + Stage));
			W.Pour(ForkAt, 119.f, 0.27f * I, EGloamBossFloor::Water);
			for (int32 Way : { -1, 1 })
			{
				W.Line(ForkAt, ForkAt + D * (417. - I * 53.) + S * (Way * (217. + 89. * I)), 62.f, 0.67f + 0.51f * I);
				W.Element(EGloamElement::Volt);
			}
		}
		break;
	case ForkFlash:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Split = H + D * (I * 241. - 316.);
			W.Line(B, Split, 51.f, I * 0.62f);
			W.Fan(Split, 93.f, 589.f, 2, 56.f, -34.f, 68.f, 0.34f + I * 0.62f, 0.f);
		}
		break;
	case ChargedGround:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Puddle = H + W.Ray(I * 137.f + 12.f) * 338.;
			W.Pour(Puddle, 159.f, 0.18f * I, EGloamBossFloor::Water);
			W.Dot(Puddle, 186.f, 0.64f + I * 0.46f);
			W.Element(EGloamElement::Volt);
		}
		W.Across(H, S, 723.f, 71.f, 1.95f + Stage * 0.46f);
		break;

	// The Emerald Meteor
	case StarCrash:
		W.Dot(H, 251.f, 0.f, 1.48f);
		W.Line(B, H, 78.f, 0.52f);
		W.Wheel(H, 492.f, 5 + Stage, 149.f, 24.f, 0.97f, 0.18f);
		for (int32 I = 0; I < Stage; ++I) { W.Track(145.f, 2.12f + I * 0.61f); }
		break;
	case GreenTail:
		W.Line(B, H + D * 491., 89.f, 0.f);
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			W.Pool(H + D * (385. - 207. * I), 147.f - 7.f * I, 0.59f + I * 0.32f, 2.78f);
			W.Element(EGloamElement::Venom);
		}
		break;
	case MeteorRain:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Rock = H + W.Ray(149.f * I - 31.f) * (238. + I * 68.);
			W.Dot(Rock, 164.f, I * 0.4f);
			W.Line(Rock - D * 394. + S * (Hand * 255.), Rock, 72.f, 0.48f + I * 0.4f);
		}
		W.Track(221.f, 1.83f + Stage * 0.4f);
		break;

	// The World Chain
	case WorldSink:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Link = H + W.Ray(I * 360.f / (3 + Stage)) * 756.;
			W.Line(Link, H, 74.f, 0.51f * I);
			W.Dot(Link, 173.f, 0.28f + I * 0.51f);
		}
		W.Pool(H, 128.f, 1.82f + Stage * 0.51f, 2.64f);
		W.Dot(H, 307.f, 2.41f + Stage * 0.51f, 1.5f);
		break;
	case BrokenChain:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Link = H + D * (I * 236. - 391.) + S * (I % 2 ? -141. : 141.);
			W.Dot(Link, 146.f, I * 0.36f);
			W.Across(Link, W.Ray(I % 2 ? -45.f : 45.f), 288.f, 64.f, I * 0.36f + 0.56f);
		}
		break;
	case DeepestDark:
		W.Pool(B, 252.f, 0.f, 3.4f);
		W.Wheel(H, 536.f, 5 + Stage, 163.f, 20.f, 0.37f, 0.19f);
		W.Dot(H, 274.f, 1.67f + Stage * 0.19f, 1.41f);
		for (int32 I = 0; I <= Stage; ++I) { W.Track(127.f, 2.34f + I * 0.46f); }
		break;

	// The Soot Hound
	case SootTrail:
		W.Line(B, H + D * 244., 88.f, 0.f, 1.18f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Paw = B + D * (Distance * (I + 1) / (2 + Stage)) + S * (I % 2 ? 132. : -132.);
			W.Pour(Paw, 105.f, 0.29f + 0.15f * I, EGloamBossFloor::Oil);
			W.Dot(Paw, 139.f, 0.92f + I * 0.42f);
			W.Element(EGloamElement::Ember);
		}
		W.Track(142.f, 2.03f + Stage * 0.42f);
		break;
	case SmogLeap:
		W.Dot(H, 197.f, 0.f, 1.23f);
		W.Pool(B, 169.f, 0.49f, 2.78f);
		W.Arc(H, 314.f, 3 + Stage, 113.f, 121.f, 118.f / (2 + Stage), 0.97f, 0.23f);
		break;
	case CharcoalBite:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Fang = H + S * (I % 2 ? -175. : 175.) + D * (I * 159. - 124.);
			W.Line(B, Fang, 64.f, I * 0.53f);
			W.Dot(Fang, 144.f, 0.42f + I * 0.53f);
		}
		W.Track(141.f, 1.61f + Stage * 0.53f);
		break;

	// The Thorn Bride
	case WeddingCircle:
		for (int32 I = 0; I < 5 + Stage; ++I)
		{
			W.Pool(H + W.Ray(24.f + I * 259.f / (4 + Stage)) * 456., 142.f, I * 0.16f, 2.48f);
		}
		W.Dot(H, 255.f, 1.19f + 0.16f * Stage);
		for (int32 I = 0; I <= Stage; ++I) { W.Track(148.f, 1.93f + 0.59f * I); }
		break;
	case BriarVeil:
		W.Arc(B, 552.f, 5 + Stage, 131.f, -115.f, 230.f / (4 + Stage), 0.f, 0.18f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Across(H + S * (I % 2 ? -226. : 226.), W.Ray(I * 43.f), 516.f, 57.f, 1.03f + 0.48f * I);
		}
		break;
	case WiltedBouquet:
		W.Dot(H, 219.f, 0.f);
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Petal = H + W.Ray(I * 360.f / (3 + Stage)) * 416.;
			W.Pool(Petal, 148.f, 0.71f + I * 0.22f, 2.06f);
			W.Line(Petal, H, 51.f, 1.27f + I * 0.22f);
		}
		break;

	// The Ossified Whaler
	case DeadWater:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Rib = H + D * (281. * I - 253.);
			W.Pour(Rib, 139.f, I * 0.28f, EGloamBossFloor::Water);
			W.Across(Rib, S, 357.f + 41.f * I, 59.f, 0.54f + I * 0.51f);
			W.Dot(Rib, 173.f, 1.12f + I * 0.51f);
		}
		W.Line(H + D * 561., B, 99.f, 2.15f + Stage * 0.51f);
		break;
	case RibBoat:
		for (int32 Way : { -1, 1 })
		{
			W.Line(B + S * (Way * 297.), H + D * 184., 83.f, 0.f);
		}
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Across(H - D * (236. * I), S, 207.f + I * 62.f, 62.f, 0.85f + I * 0.4f);
		}
		break;
	case WidowGong:
		W.Dot(B, 268.f, 0.f, 1.17f);
		W.Wheel(B, 498.f, 6 + Stage, 143.f, 15.f, 0.71f, 0.14f);
		W.Arc(B, 844.f, 4 + Stage, 194.f, -82.f, 164.f / (3 + Stage), 1.81f, 0.22f);
		break;

	// The Warden of Glass
	case GlassBars:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Cell = H + D * ((I - 1) * 316.);
			const double Gap = I % 2 ? 148. : -148.;
			W.Line(Cell - S * 733., Cell + S * (Gap - 171.), 68.f, I * 0.58f);
			W.Line(Cell + S * (Gap + 171.), Cell + S * 733., 68.f, I * 0.58f);
		}
		W.Across(H, D, 731.f, 96.f, 1.33f + Stage * 0.58f);
		W.Dot(H, 229.f, 2.f + Stage * 0.58f, 1.32f);
		break;
	case LightCell:
		for (int32 I = 0; I < 4; ++I)
		{
			const FVector SideAt = H + W.Ray(I * 90.f) * 388.;
			W.Across(SideAt, W.Ray(90.f + I * 90.f), 388.f, 54.f, 0.3f * I);
		}
		for (int32 I = 0; I < 2 + Stage; ++I) { W.Track(148.f, 1.36f + I * 0.58f); }
		break;
	case LastWindow:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Wall = H + D * (I * 297. - 179.);
			const double CrossAt = I % 2 ? 219. : -219.;
			W.Line(Wall - S * 705., Wall + S * (CrossAt - 205.), 77.f, 0.59f * I);
			W.Line(Wall + S * (CrossAt + 205.), Wall + S * 705., 77.f, 0.59f * I);
			W.Dot(Wall + S * CrossAt, 172.f, 0.69f + I * 0.59f);
		}
		break;

	// The Sailmaker
	case CanvasRip:
		W.Line(B, H + D * 148., 67.f, 0.f);
		for (int32 I = 0; I < 4 + 2 * Stage; ++I)
		{
			const FVector Seam = B + D * (Distance * (I + 1) / (5 + 2 * Stage));
			const double Stitch = I % 2 ? 287. : -287.;
			W.Line(Seam + S * Stitch, Seam + D * 126. - S * Stitch, 47.f, 0.57f + 0.26f * I);
		}
		W.Line(H + D * 148., B, 94.f, 1.96f + Stage * 0.52f);
		break;
	case RiggingKnife:
		W.Line(H - D * 624. - S * 398., H + D * 624. + S * 398., 54.f, 0.f);
		W.Line(H - D * 624. + S * 398., H + D * 624. - S * 398., 54.f, 0.41f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Across(H + S * ((I - 1) * 315.), D, 694.f, 76.f, 1.08f + 0.46f * I);
		}
		break;
	case LastGust:
		W.Fan(B, 174.f, 1163.f, 4 + Stage, 63.f, -77.f, 154.f / (3 + Stage), 0.f, 0.17f);
		W.Across(H + D * 289., S, 832.f, 96.f, 1.25f);
		W.Across(H - D * 226., S, 832.f, 93.f, 1.84f);
		W.Track(135.f, 2.38f);
		break;

	// The Drowned Heir
	case FrostDecree:
		W.Dot(H, 179.f, 0.f);
		W.Arc(H, 451.f, 3 + Stage, 148.f, -86.f, 172.f / (2 + Stage), 0.68f, 0.23f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Pool(H + W.Ray(127.f + I * 106.f / (1 + Stage)) * 364., 122.f, 1.36f + I * 0.21f, 2.12f);
		}
		W.Line(B, H, 119.f, 2.27f + Stage * 0.23f, 1.34f);
		break;
	case SilentCourt:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			for (int32 Way : { -1, 1 })
			{
				const FVector Courtier = B + D * (288. + I * 245.) + S * (Way * 321.);
				W.Dot(Courtier, 157.f, I * 0.56f);
			}
		}
		W.Line(B, H + D * 419., 108.f, 1.38f + Stage * 0.56f, 1.32f);
		break;
	case IceCoronet:
		W.Wheel(H, 407.f, 5 + Stage, 137.f, 33.f, 0.f, 0.19f);
		W.Fan(H, 221.f, 671.f, 3 + Stage, 64.f, 9.f, 360.f / (3 + Stage), 1.13f, 0.28f);
		W.Pool(H, 167.f, 2.04f + Stage * 0.28f, 2.47f);
		break;

	// The Bone Navigator
	case BluePassage:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Waypoint = H + D * (I * 259. - 176.) + S * (I % 2 ? 121. : -121.);
			for (int32 Way : { -1, 1 }) { W.Across(Waypoint + S * (Way * 312.), D, 319.f, 68.f, 0.73f * I); }
			W.Track(117.f, 0.73f * I + 0.43f);
		}
		break;
	case PoleStar:
		W.Dot(H, 189.f, 0.f, 1.12f);
		W.Fan(H, 246.f, 872.f, 5, 63.f, 18.f, 72.f, 0.66f, 0.18f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Line(B, B + W.Ray(33.f * I) * 986., 69.f, 1.83f + I * 0.53f);
		}
		break;
	case IceSounding:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Depth = B + D * (219. * (I + 1));
			W.Pour(Depth, 143.f, I * 0.32f, EGloamBossFloor::Water);
			W.Dot(Depth, 167.f, 0.72f + I * 0.48f);
			W.Element(EGloamElement::Frost);
		}
		W.Track(185.f, 2.1f + 0.48f * Stage);
		break;

	// The West Viper
	case CompassCoil:
		for (int32 I = 0; I < 6 + Stage * 2; ++I)
		{
			W.Dot(H + W.Ray(I * 68.f) * (639. - 53. * I), 162.f - I * 6.f, 0.27f * I);
		}
		for (int32 Way : { -1, 1 }) { W.Line(B + S * (Way * 183.), H, 64.f, 2.03f + Stage * 0.54f, 1.09f); }
		break;
	case Sidewinder:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Bend = H + D * (264. * I - 347.) + S * (I % 2 ? -285. : 285.);
			W.Line(Bend, Bend + D * 264. + S * (I % 2 ? 570. : -570.), 72.f, I * 0.39f);
			W.Dot(Bend, 113.f, 0.48f + I * 0.39f);
		}
		W.Track(149.f, 1.79f + 0.39f * Stage);
		break;
	case ThunderFangs:
		for (int32 Way : { -1, 1 })
		{
			const FVector Bite = H + S * (Way * 205.);
			W.Pour(Bite, 128.f, 0.f, EGloamBossFloor::Water);
			W.Line(B, Bite, 64.f, 0.47f);
			W.Dot(Bite, 172.f, 1.06f);
		}
		for (int32 I = 0; I <= Stage; ++I) { W.Across(H, W.Ray(90.f + 36.f * I), 591.f, 81.f, 1.62f + 0.58f * I); }
		break;

	// The White Narwhal
	case IvoryRush:
		W.Line(B, H + D * 317., 96.f, 0.f, 1.26f);
		for (int32 I = 0; I < 3 + Stage * 2; ++I)
		{
			W.Line(H + D * 317., H + D * 317. + W.Ray(115.f + I * 66.f) * 532., 58.f, 0.81f + I * 0.32f);
		}
		W.Line(H + D * 317., B, 77.f, 2.04f + 0.64f * Stage);
		break;
	case FrostWake:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Swell = H + D * (266. - I * 252.);
			for (int32 Way : { -1, 1 })
			{
				W.Line(Swell, Swell - D * 299. + S * (Way * (296. + I * 61.)), 71.f, I * 0.52f);
			}
		}
		W.Pool(H, 178.f, 1.89f + Stage * 0.52f, 2.34f);
		break;
	case TuskDrill:
		W.Line(B, H + D * 369., 103.f, 0.f, 1.26f);
		W.Arc(H, 287.f, 4 + Stage, 108.f, 0.f, 281.f / (3 + Stage), 0.78f, 0.25f);
		W.Arc(H, 548.f, 4 + Stage, 127.f, 294.f, -237.f / (3 + Stage), 1.84f, 0.21f);
		break;

	// The Star Cradle
	case FirstLight:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Star = B + W.Ray(I * 360.f / (3 + Stage)) * 357.;
			W.Dot(Star, 131.f, 0.51f * I);
			W.Line(Star, B + W.Ray(I * 360.f / (3 + Stage) + 41.f) * 976., 63.f, 0.51f * I + 0.37f);
		}
		for (int32 I = 0; I <= Stage; ++I) { W.Track(139.f, 1.87f + 0.59f * I); }
		break;
	case OrbitNest:
		W.Wheel(B, 564.f, 4 + Stage, 134.f, 0.f, 0.f, 0.24f);
		W.Wheel(B, 331.f, 3 + Stage, 119.f, 39.f, 1.07f, 0.28f);
		W.Track(171.f, 2.13f + 0.28f * Stage);
		break;
	case CradleSong:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const float Angle = I % 2 ? 68.f : -68.f;
			W.Arc(H, 362.f + I * 66.f, 3, 127.f, Angle - 44.f, 44.f, I * 0.65f, 0.17f);
		}
		W.Dot(H, 239.f, 1.55f + 0.65f * Stage, 1.28f);
		break;

	// The Petal Ronin
	case StoneDraw:
		W.Line(B, H + D * 392., 71.f, 0.f, 1.17f);
		for (int32 I = 0; I <= Stage; ++I)
		{
			const FVector Edge = W.Ray(44.f + I * 53.f);
			W.Across(H, Edge, 539.f, 55.f, 0.61f + I * 0.57f);
			W.Dot(H + Edge * 539., 143.f, 1.03f + I * 0.57f);
		}
		W.Across(H, S, 741.f, 82.f, 1.52f + Stage * 0.57f);
		W.Dot(H, 206.f, 2.15f + Stage * 0.57f, 1.37f);
		break;
	case SilentCut:
		W.Across(H, W.Ray(37.f), 866.f, 57.f, 0.f);
		W.Across(H, W.Ray(-37.f), 866.f, 57.f, 0.52f);
		for (int32 I = 0; I <= Stage; ++I)
		{
			W.Line(B + S * ((I - 1) * 243.), H + D * 343., 79.f, 1.17f + 0.57f * I, 1.15f);
		}
		break;
	case LastPetal:
		W.Arc(H, 507.f, 6 + Stage, 132.f, -101.f, 278.f / (5 + Stage), 0.f, 0.18f);
		W.Line(B, H + D * 151., 86.f, 1.34f);
		W.Dot(H, 219.f, 2.09f, 1.36f);
		break;

	// The Sun Below
	case FirstDawn:
		W.Wheel(B, 692.f, 4 + Stage, 163.f, 0.f, 0.f, 0.19f);
		W.Fan(B, 304.f, 1207.f, 4 + Stage, 69.f, 180.f / (4 + Stage), 360.f / (4 + Stage), 1.05f, 0.25f);
		for (int32 I = 0; I <= Stage; ++I) { W.Track(152.f, 2.15f + I * 0.62f); }
		W.Dot(B, 342.f, 2.91f + Stage * 0.62f, 1.54f);
		break;
	case SunWheel:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Axis = W.Ray(I * 47.f);
			W.Line(B + Axis * 218., B + Axis * 1052., 66.f, I * 0.46f);
			W.Line(B - Axis * 218., B - Axis * 1052., 66.f, I * 0.46f);
		}
		W.Dot(B, 284.f, 1.67f + 0.46f * Stage, 1.31f);
		break;
	case WorldsEnd:
		W.Wheel(H, 679.f, 6 + Stage, 174.f, 13.f, 0.f, 0.14f);
		W.Fan(H, 225.f, 883.f, 4 + Stage, 66.f, 0.f, 360.f / (4 + Stage), 1.17f, 0.23f);
		W.Dot(H, 316.f, 2.45f + Stage * 0.23f, 1.54f);
		W.Element(EGloamElement::Shade);
		W.Across(H, S, 811.f, 83.f, 3.19f + Stage * 0.23f);
		W.Element(EGloamElement::Radiance);
		break;
