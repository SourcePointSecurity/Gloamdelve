// Continuation of GloamGatekeepers::Write. Each move shares the same visible warning,
// collision and damage timing, regardless of the order drawn for the current stage.

	// The Sable Maw. The paired pools leave a dry channel that the two jaws then close.
	case InkSpill:
		W.Line(B, H + D * 216., 108.f, 0.f, 1.18f);
		for (int32 I = 0; I <= Stage; ++I)
		{
			const FVector Spit = H + D * (I * 250. - 140.);
			for (int32 Way : { -1, 1 }) { W.Pool(Spit + S * (Way * 305.), 116.f, 0.46f + I * 0.34f, 2.7f); }
		}
		for (int32 Way : { -1, 1 }) { W.Line(H + D * 305. + S * (Way * 350.), H, 62.f, 1.38f + Stage * 0.34f); }
		break;
	case Floodplain:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector At = H + W.Ray(I * 72.f) * 430.;
			W.Pour(At, 173.f, 0.f, EGloamBossFloor::Water);
			W.Line(At, At * 0.20 + H * 0.80, 57.f, 0.38f + I * 0.26f);
			W.Element(EGloamElement::Volt);
		}
		W.Track(154.f, 1.96f + Stage * 0.26f);
		break;
	case SnapTrap:
		for (int32 I = 0; I <= Stage + 1; ++I)
		{
			W.Across(H, W.Ray(I * 77.f), 471.f, 76.f, I * 0.63f);
			W.Dot(H + W.Ray(I * 77.f + 90.f) * 281., 139.f, I * 0.63f + 0.23f);
		}
		break;

	// The Facet Warden. Follow the cutter round the stone or step through a corner.
	case DiamondCut:
		for (int32 I = 0; I < 4; ++I)
		{
			W.Line(H + W.Ray(I * 90.f) * 437., H + W.Ray((I + 1) * 90.f) * 437., 64.f, I * 0.34f);
		}
		W.Dot(H, 201.f, 1.26f, 1.34f);
		for (int32 I = 0; I < Stage; ++I) { W.Track(127.f, 1.93f + I * 0.68f); }
		break;
	case PrismBurrow:
		W.Line(B, H + D * 172., 91.f, 0.f);
		W.Fan(H, 243.f, 852.f, 4 + Stage, 48.f, 32.f, 360.f / (4 + Stage), 0.89f, 0.17f);
		W.Dot(H, 217.f, 2.45f);
		break;
	case MineFall:
		for (int32 I = 0; I < 5 + Stage; ++I)
		{
			const FVector At = H + S * ((I - 2) * 202.) + D * ((I % 2) * 348. - 174.);
			W.Dot(At, 152.f, I * 0.24f);
			if (I % 2) { W.Line(At, At + D * 390., 45.f, I * 0.24f + 0.73f); }
		}
		break;

	// The Gale Rook. Twin stays sweep together. Only the final bolt comes broadside.
	case RopeStorm:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Wind = W.Ray(I * 33.f);
			const FVector Port(-Wind.Y, Wind.X, 0.);
			for (int32 Way : { -1, 1 }) { W.Across(H + Port * (Way * 225.), Wind, 830.f, 55.f, I * 0.54f); }
		}
		W.Across(H, S, 862.f, 89.f, 1.32f + Stage * 0.54f);
		W.Element(EGloamElement::Volt);
		break;
	case ThunderNest:
		W.Wheel(H, 451.f, 5 + Stage, 121.f, 36.f, 0.f, 0.19f);
		W.Line(B, H + D * 91., 63.f, 1.35f);
		W.Element(EGloamElement::Volt);
		W.Track(169.f, 2.07f);
		break;
	case CrossWind:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Across(H + S * (Hand * (I - 1) * 323.), D, 950.f, 71.f, I * 0.35f);
			W.Across(H + D * ((1 - I) * 288.), S, 770.f, 50.f, I * 0.35f + 0.18f);
		}
		break;

	// The Root Governor. A thrown tooth follows a spiral. Only the final thump hurts the hub.
	case LogSaw:
		W.Line(B, B + D * 808., 77.f, 0.f);
		for (int32 I = 0; I < 5 + Stage * 2; ++I)
		{
			W.Dot(B + W.Ray(39.f + I * 48.f) * (404. + I * 49.), 139.f, 0.41f + I * 0.25f);
		}
		W.Dot(B, 254.f, 1.95f + Stage * 0.5f, 1.31f);
		break;
	case Heartwood:
		W.Dot(H, 184.f, 0.f);
		W.Fan(H, 230.f, 710.f, 3 + Stage, 61.f, 60.f, 360.f / (3 + Stage), 0.70f, 0.f);
		W.Wheel(H, 501.f, 6, 117.f, 12.f, 1.64f, 0.18f);
		break;
	case RootFire:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Knot = H + S * (Hand * (I - 1) * 275.);
			W.Pour(Knot, 127.f, I * 0.16f, EGloamBossFloor::Oil);
			W.Across(Knot, W.Ray(22.f), 471.f, 47.f, 0.54f + I * 0.41f);
			W.Element(EGloamElement::Ember);
		}
		break;

	// The Censer Bear. The front paws pound the ice. Frost smoke drifts behind each print.
	case IncenseTrail:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Paw = H + D * ((1 - I) * 238.) + S * (Hand * (I % 2 == 0 ? 131. : -131.));
			W.Dot(Paw, 165.f, I * 0.57f, 1.16f);
			W.Pool(Paw + D * 188., 96.f, I * 0.57f + 0.64f, 2.1f);
		}
		break;
	case PawDrums:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Dot(B + D * 291. + S * ((I % 2 ? 1. : -1.) * 194.), 174.f, I * 0.63f);
			W.Track(147.f, 0.32f + I * 0.63f);
		}
		break;
	case ColdIdol:
		W.Arc(H, 397.f, 5 + Stage, 112.f, -114.f, 39.f, 0.f, 0.21f);
		W.Across(H, S, 629.f, 95.f, 1.46f);
		W.Pool(H, 176.f, 2.10f, 2.8f);
		break;

	// The Tide Empress. Two wave fronts stop at a moving gap. The broken tips of her crown land last.
	case ImperialTide:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Gap = H + D * ((I - 1) * 325.) + S * (Hand * (I % 2 ? 1. : -1.) * 116.);
			for (int32 Way : { -1, 1 })
			{
				W.Line(Gap + S * (Way * 985.), Gap + S * (Way * 238.), 85.f, I * 0.66f);
				W.Element(EGloamElement::Brine);
			}
		}
		for (int32 Way : { -1, 1 })
		{
			W.Dot(H + D * 94. + S * (Way * 319.), 151.f, 1.61f + Stage * 0.66f, 1.18f);
			W.Element(EGloamElement::Radiance);
		}
		break;
	case PearlEdict:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Track(146.f, I * 0.61f);
			W.Dot(B + W.Ray((I - 1) * 59.f) * 424., 119.f, I * 0.61f + 0.38f);
		}
		break;
	case ThroneRoom:
		W.Across(H + D * 390., S, 532.f, 68.f, 0.f);
		for (int32 Way : { -1, 1 }) { W.Across(H + S * (Way * 398.), D, 383.f, 71.f, 0.46f); }
		W.Fan(H, 195.f, 848.f, 3 + Stage, 54.f, 151.f - Stage * 14.f, 29.f, 1.28f, 0.23f);
		W.Dot(H, 199.f, 2.70f, 1.22f);
		break;

	// The Bell Diver. Take the empty ground where the diving bell fell.
	case Descent:
		W.Dot(H, 216.f, 0.f, 1.28f);
		W.Wheel(H, 435.f, 5 + Stage * 2, 117.f, 16.f, 0.93f, 0.12f);
		W.Track(128.f, 2.12f + Stage * 0.24f);
		break;
	case PistonWave:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Foot = H + D * ((I - 1) * 225.);
			W.Dot(Foot, 149.f, I * 0.35f);
			W.Line(Foot, Foot + S * ((I % 2 ? 1. : -1.) * 572.), 51.f, I * 0.35f + 0.70f);
		}
		break;
	case Countercurrent:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Offset = D * ((I - 1) * 315.);
			W.Line(H + Offset, H + Offset + S * (Hand * 781.), 84.f, I * 0.44f);
			W.Line(H - Offset, H - Offset - S * (Hand * 781.), 84.f, I * 0.44f + 0.21f);
		}
		break;

	// The Tangle Hart. The antlers fork and grow from where the hart comes to rest.
	case AntlerLock:
		W.Line(B, H + D * 155., 93.f, 0.f, 1.20f);
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			for (int32 Way : { -1, 1 })
			{
				const FVector Tine = H + D * (I * 123.) + S * (Way * (115. + I * 82.));
				W.Line(Tine, Tine + S * (Way * 237.) - D * (I * 82.), 58.f, 0.58f + I * 0.39f);
			}
		}
		break;
	case BriarStag:
		W.Arc(B, 523.f, 7 + Stage, 119.f, -111.f, 37.f, 0.f, 0.19f);
		W.Dot(B, 255.f, 1.23f + Stage * 0.19f);
		W.Fan(B, 238.f, 988.f, 3, 62.f, -34.f, 34.f, 2.37f, 0.f);
		break;
	case GreenHunt:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Track(150.f, I * 0.68f);
			W.Pool(H + W.Ray(I * 136.f) * 326., 109.f, 0.41f + I * 0.68f, 2.32f);
		}
		break;

	// The Piston Drake. The fire fans from left to right and two cinders stay red at its edges.
	case KilnBlast:
		W.Fan(B, 258.f, 1126.f, 3 + Stage * 2, 67.f, -29.f * (1 + Stage), 29.f, 0.f, 0.29f);
		for (int32 Way : { -1, 1 })
		{
			W.Pool(B + W.Ray(Way * (40.f + Stage * 22.f)) * 663., 156.f, 1.12f + Stage * 0.58f, 3.1f);
		}
		break;
	case BrokenValve:
		W.Pour(H, 251.f, 0.f, EGloamBossFloor::Water);
		W.Dot(H, 186.f, 0.45f);
		W.Fan(H, 205.f, 735.f, 4 + Stage, 54.f, 22.f, 360.f / (4 + Stage), 1.08f, 0.14f);
		break;
	case PitchDrift:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Pitch = H + D * (I * 202. - 160.) + S * (FMath::Sin(I * 2.f) * 271.);
			W.Pour(Pitch, 133.f, I * 0.23f, EGloamBossFloor::Oil);
			W.Dot(Pitch, 125.f, I * 0.41f + 0.90f);
		}
		break;

	// The Glass Scorpion. Both claws close slightly further each time. Save a step for the tail.
	case TwinClaws:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			for (int32 Way : { -1, 1 })
			{
				const FVector Tip = H + S * (Way * (472. - I * 112.));
				W.Line(Tip - D * 327., Tip + D * 413., 64.f, I * 0.55f);
			}
		}
		W.Track(179.f, 1.19f + Stage * 0.55f);
		break;
	case ShardWall:
		W.Across(H, S, 710.f, 78.f, 0.f);
		for (int32 I = 0; I < 5 + Stage * 2; ++I)
		{
			const FVector Shard = H + S * (Hand * (I - 2 - Stage) * 165.);
			W.Line(Shard, Shard + D * (I % 2 ? 571. : -571.), 48.f, 0.73f + I * 0.18f);
		}
		break;
	case VenomDrop:
		W.Dot(H, 187.f, 0.f);
		for (int32 I = 0; I < 3 + Stage; ++I) { W.Pool(H + W.Ray(I * 110.f) * 317., 116.f, I * 0.39f + 0.56f, 2.70f); }
		W.Track(127.f, 2.1f + Stage * 0.39f);
		break;

	// The Moon Harvester. An open crescent and the straight back of the sickle.
	case HalfMoon:
		W.Arc(H, 394.f, 6 + 2 * Stage, 115.f, -90.f - Stage * 33.f, 36.f, 0.f, 0.23f);
		W.Across(H, S, 572.f, 88.f, 1.60f + Stage * 0.46f);
		break;
	case CrescentWaltz:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Arc(B, 441.f, 4, 139.f, I * 105.f, 31.f, I * 0.68f, 0.16f);
			W.Dot(B + W.Ray(I * 105.f + 46.f) * 792., 167.f, I * 0.68f + 0.46f);
		}
		break;
	case StarRake:
		W.Fan(H, 181.f, 772.f, 5, 59.f, 18.f, 72.f, 0.f, 0.17f);
		W.Fan(H, 182.f, 775.f, 5, 54.f, 54.f, 72.f, 1.08f, 0.17f);
		for (int32 I = 0; I < Stage; ++I) { W.Track(169.f, 1.98f + I * 0.72f); }
		break;

	// The Black Quill. Fill in the grid a stroke at a time. The squares between stay clear.
	case CrossHatch:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const double Offset = (I - 1 - Stage * 0.5) * 322.;
			W.Across(H + S * (Hand * Offset), D, 835.f, 47.f, I * 0.55f);
			W.Across(H - D * Offset, S, 769.f, 52.f, 0.27f + I * 0.55f);
		}
		break;
	case Watermark:
		W.Pool(H, 162.f, 0.f, 3.f);
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Point = H + W.Ray(I * 90.f + 23.f) * (296. + I * 67.);
			W.Dot(Point, 127.f, I * 0.41f + 0.38f);
			W.Line(H, Point, 42.f, I * 0.41f + 0.75f);
		}
		break;
	case LastPage:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Offset = S * (Hand * I * 238.);
			W.Line(H - D * 870. + Offset, H + D * 244. + Offset, 72.f, I * 0.42f);
			W.Dot(H + D * 294. + Offset, 109.f, I * 0.42f + 0.25f);
		}
		W.Track(198.f, 1.74f + Stage * 0.42f);
		break;

	// The White Crucible. Each leaking valve throws a jet away from the furnace.
	case PressureLeak:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Pipe = W.Ray((I % 2 ? -1.f : 1.f) * ((I + 1) / 2) * 46.f);
			const FVector Valve = B + Pipe * 275.;
			W.Pour(Valve, 115.f, I * 0.49f, EGloamBossFloor::Water);
			W.Line(Valve, B + Pipe * 1194., 83.f, I * 0.49f + 0.21f, 1.18f);
			W.Element(EGloamElement::Frost);
		}
		break;
	case Permafrost:
		for (int32 I = 0; I < 4 + Stage; ++I) { W.Pool(H + W.Ray(I * 70.f) * 369., 119.f, I * 0.38f, 2.7f); }
		W.Across(H, W.Ray(38.f), 813.f, 51.f, 1.63f);
		W.Across(H, W.Ray(-38.f), 813.f, 51.f, 1.98f);
		break;
	case FreezeFrame:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Edge = W.Ray(I * 90.f);
			W.Line(H + Edge * 475., H + W.Ray(I * 90.f + 90.f) * 475., 86.f, I * 0.48f);
			W.Track(133.f, I * 0.48f + 0.66f);
		}
		break;

	// The Salt Matron. A crest forms at the end of each raised finger.
	case SaltFingers:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Tip = H + S * (Hand * (I - 1 - Stage * 0.5) * 256.) + D * (I % 2 ? 225. : 0.);
			W.Line(Tip - D * 476., Tip, 61.f, I * 0.41f);
			W.Dot(Tip, 137.f, I * 0.41f + 0.49f);
		}
		W.Dot(H, 187.f, 1.96f + Stage * 0.41f, 1.23f);
		break;
	case FallingSalt:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Track(134.f, I * 0.58f);
			W.Dot(H + W.Ray(I * 120.f) * 363., 162.f, I * 0.58f + 0.31f);
		}
		break;
	case ThinCrust:
		W.Line(B, H + D * 288., 94.f, 0.f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Crack = H + D * (I * 207. - 280.);
			W.Across(Crack, W.Ray(63.f + 18.f * I), 550.f, 46.f, I * 0.45f + 0.75f);
		}
		W.Wheel(H, 451.f, 5, 120.f, 36.f, 1.84f + Stage * 0.45f);
		break;

	// The Orchid Hydra. Three individual heads spit down the stems of poisonous flowers.
	case TripleBloom:
		for (int32 I = 0; I < 3; ++I)
		{
			const FVector Flower = H + W.Ray(I * 120.f - 60.f) * 332.;
			W.Pool(Flower, 115.f, I * 0.61f, 3.3f);
			W.Line(B + S * ((I - 1) * 132.), Flower, 62.f, I * 0.61f + 0.46f);
		}
		for (int32 I = 0; I < Stage; ++I) { W.Track(132.f, 2.20f + I * 0.65f); }
		break;
	case GrassCrown:
		W.Wheel(B, 461.f, 5 + Stage, 137.f, 24.f, 0.f, 0.22f);
		W.Dot(B, 271.f, 1.17f + Stage * 0.22f);
		W.Wheel(B, 659.f, 7, 162.f, 53.f, 2.10f + Stage * 0.22f, 0.13f);
		break;
	case Trellis:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Post = H + S * (Hand * (I - 1) * 309.);
			W.Line(Post - S * 152. - D * 470., Post + S * 152. + D * 470., 56.f, I * 0.51f);
			W.Line(Post + S * 152. - D * 420., Post - S * 152. + D * 420., 52.f, I * 0.51f + 0.39f);
		}
		break;

	// The Sapphire Judge. Two rails, a jury, and a hammer on the witness stand.
	case FinalAppeal:
		for (int32 Way : { -1, 1 }) { W.Across(H + S * (Way * 276.), D, 639.f, 52.f, 0.f); }
		W.Arc(H, 497.f, 2 + Stage, 147.f, -35.f - Stage * 26.f, 70.f, 0.61f, 0.28f);
		W.Dot(H, 231.f, 1.57f + Stage * 0.28f, 1.44f);
		break;
	case Dissent:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Juror = H + W.Ray(I * 77.f) * 645.;
			W.Line(Juror, H + (H - Juror) * 0.30, 63.f, I * 0.49f);
			W.Dot(Juror, 135.f, 0.75f + I * 0.49f);
		}
		break;
	case BrokenSeal:
		W.Wheel(H, 461.f, 7, 111.f, 18.f, 0.f);
		W.Fan(H, 250.f, 872.f, 3 + Stage, 55.f, 44.f, 360.f / (3 + Stage), 0.79f, 0.29f);
		W.Track(168.f, 2.1f + Stage * 0.29f);
		break;

	// The Bronze Abbot. Pairs of pilgrims file up the sides. The gong travels down the centre.
	case Procession:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			for (int32 Way : { -1, 1 }) { W.Dot(H + D * ((I - 1) * 219.) + S * (Way * 277.), 117.f, I * 0.44f); }
		}
		for (int32 I = 0; I <= Stage; ++I)
		{
			W.Across(H, W.Ray(I * 30.f), 918.f, 94.f, 1.45f + Stage * 0.44f + I * 0.59f);
		}
		break;
	case PrayerWheel:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			W.Fan(B, 278.f, 937.f, 3, 57.f, I * 26.f, 120.f, I * 0.51f, 0.f);
		}
		break;
	case HighChorus:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Singer = H + W.Ray(I * 138.f) * 545.;
			W.Dot(Singer, 114.f, I * 0.45f);
			W.Across(Singer, W.Ray(I * 138.f + 90.f), 651.f, 61.f, 0.61f + I * 0.45f);
		}
		W.Dot(H, 203.f, 2.08f + Stage * 0.45f);
		break;

	// The Flour Titan. The millstones converge, then a rake scrapes along the channel.
	case Millstones:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const double Step = (I + 1.) / (3. + Stage);
			for (int32 Way : { -1, 1 })
			{
				W.Dot(H + S * (Way * (710. - 573. * Step)) + D * (Way * (Step - 0.5) * 654.), 139.f, I * 0.55f);
			}
		}
		W.Across(H, D, 807.f, 89.f, 1.71f + Stage * 0.55f);
		break;
	case HotChaff:
		for (int32 I = 0; I < 5 + Stage; ++I)
		{
			W.Pool(H + W.Ray(I * 110.f) * (252. + I * 58.), 116.f, I * 0.38f, 2.47f);
		}
		W.Track(184.f, 1.93f + Stage * 0.38f);
		break;
	case GrindWheel:
		W.Wheel(H, 492.f, 8, 119.f, 0.f, 0.f, 0.21f);
		W.Across(H, W.Ray(45.f), 664.f, 84.f, 0.82f);
		W.Across(H, W.Ray(-45.f), 664.f, 84.f, 1.55f);
		for (int32 I = 0; I < Stage; ++I) { W.Track(168.f, 2.10f + I * 0.61f); }
		break;

	// The Night Porter. The hinge is always the same. The latch sweeps out a quarter turn.
	case GateLatch:
	{
		const FVector Hinge = H - D * 298.;
		for (int32 I = 0; I < 4 + Stage * 2; ++I)
		{
			W.Line(Hinge, Hinge + W.Ray(-45.f + I * (90.f / (3 + 2 * Stage))) * 995., 65.f, I * 0.34f);
		}
		W.Dot(Hinge, 219.f, 1.71f + Stage * 0.68f, 1.25f);
		break;
	}
	case SideDoor:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Door = H + D * ((I - 1) * 280.) + S * (Hand * (I % 2 ? 378. : -378.));
			W.Dot(Door, 165.f, I * 0.54f);
			W.Line(Door, Door - S * (Hand * (I % 2 ? 837. : -837.)), 49.f, 0.81f + I * 0.54f);
		}
		break;
	case Lockdown:
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector Lip = H + W.Ray(90.f * I) * (682. - I * 109.);
			W.Across(Lip, W.Ray(90.f * I + 90.f), 667.f, 75.f, I * 0.45f);
		}
		W.Track(150.f, 2.15f + Stage * 0.45f);
		break;

	// The Spool Hound. The running loom trails a thread that sparks twice.
	case Tripwire:
		W.Line(B, H + D * 265., 96.f, 0.f, 1.13f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			const FVector Pin = H + D * ((I - 1) * 304.);
			W.Across(Pin, S, 675.f, 45.f, 0.65f + I * 0.43f);
			W.Across(Pin, S, 675.f, 46.f, 1.28f + I * 0.43f);
		}
		W.Across(H, D, 880.f, 73.f, 2.49f + Stage * 0.43f);
		break;
	case Switchback:
	{
		FVector Start = B;
		for (int32 I = 0; I < 4 + Stage; ++I)
		{
			const FVector End = H + S * (Hand * (I % 2 ? 361. : -361.)) + D * ((I - 1) * 210.);
			W.Line(Start, End, 82.f, I * 0.46f);
			Start = End;
		}
		W.Dot(Start, 171.f, 2.02f + Stage * 0.46f);
		break;
	}
	case LiveThread:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Coil = H + W.Ray(I * 106.f) * 453.;
			W.Pour(Coil, 137.f, 0.f, EGloamBossFloor::Water);
			W.Line(Coil, B, 59.f, 0.52f + I * 0.42f);
		}
		W.Track(160.f, 1.93f + Stage * 0.42f);
		break;

	// The Royal Drone. Three drops of wax. Each catches fire after the previous one.
	case HoneyBomb:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Wax = H + W.Ray(I * 120.f) * (258. + I * 65.);
			W.Pour(Wax, 154.f, I * 0.17f, EGloamBossFloor::Oil);
			W.Dot(Wax, 133.f, 0.59f + I * 0.43f);
			W.Element(EGloamElement::Ember);
		}
		W.Track(172.f, 2.06f + Stage * 0.43f);
		break;
	case WaxSpires:
		W.Wheel(H, 365.f, 6, 109.f, 30.f, 0.f, 0.17f);
		W.Fan(H, 333.f, 853.f, 6, 53.f, 30.f, 60.f, 0.84f, 0.17f);
		for (int32 I = 0; I < Stage; ++I) { W.Track(142.f, 2.06f + I * 0.63f); }
		break;
	case BoilingWax:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector At = H + D * ((I - 1) * 261.);
			W.Pool(At, 121.f, I * 0.36f, 2.06f);
			W.Across(At, W.Ray(49.f), 577.f, 63.f, 0.68f + I * 0.47f);
			W.Element(EGloamElement::Ember);
		}
		break;

	// The Fen Oracle. Move from opening to opening. The last stolen step is a real warning too.
	case ReedMaze:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Gap = H + D * ((I - 1) * 298.) + S * (Hand * FMath::Sin(I * 1.63f) * 233.);
			for (int32 Way : { -1, 1 }) { W.Line(Gap + S * (Way * 718.), Gap + S * (Way * 174.), 52.f, I * 0.58f); }
		}
		W.Track(163.f, 1.72f + Stage * 0.58f);
		break;
	case SecondSight:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Track(126.f, I * 0.66f);
			W.Across(H, W.Ray(31.f + I * 78.f), 706.f, 57.f, 0.34f + I * 0.66f);
		}
		break;
	case ColdSmoke:
		W.Arc(H, 358.f, 5 + Stage, 127.f, 36.f, 54.f, 0.f, 0.22f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Pool(H + S * (Hand * (I - 1) * 271.), 133.f, 1.43f + I * 0.41f, 2.38f);
			W.Element(EGloamElement::Frost);
		}
		break;

	// The Ivory Carver. A single chisel stroke, then splinters, then the whole tusk splits.
	case ChiselStroke:
		W.Line(B, H + D * 92., 115.f, 0.f, 1.28f);
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			for (int32 Way : { -1, 1 })
			{
				const FVector Cut = H + D * 92.;
				W.Line(Cut, Cut + W.Ray(Way * (55.f + I * 27.f)) * 605., 56.f, 0.78f + I * 0.46f);
			}
		}
		W.Dot(H + D * 92., 212.f, 1.85f + Stage * 0.46f, 1.22f);
		break;
	case SplitTooth:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Fork = H + D * (I * 238. - 212.);
			for (int32 Way : { -1, 1 }) { W.Dot(Fork + S * (Way * (I + 1) * 129.), 131.f, I * 0.48f); }
		}
		W.Line(B, H + D * 712., 92.f, 1.53f + Stage * 0.48f);
		break;
	case SkullWheel:
		W.Fan(B, 246.f, 953.f, 6 + Stage, 57.f, 0.f, 360.f / (6 + Stage), 0.f, 0.24f);
		W.Wheel(B, 679.f, 6 + Stage, 139.f, 0.f, 0.48f, 0.24f);
		W.Dot(B, 278.f, 2.17f + Stage * 0.24f);
		break;

	// The Keeper of Dawn. After the first flash, dip inside the rising rays. The hub pulses once more at dusk.
	case Sunrise:
		W.Dot(B, 249.f, 0.f, 1.18f);
		W.Fan(B, 361.f, 1289.f, 5 + Stage * 2, 64.f, -71.f, 142.f / (4 + Stage * 2), 0.68f, 0.25f);
		for (int32 I = 0; I <= Stage; ++I) { W.Track(135.f, 1.33f + I * 0.68f); }
		W.Dot(B, 292.f, 2.36f + Stage * 0.56f, 1.27f);
		break;
	case SunPillar:
		for (int32 I = 0; I < 3 + Stage; ++I)
		{
			const FVector Pillar = H + W.Ray(I * 144.f) * (198. + I * 86.);
			W.Dot(Pillar, 153.f, I * 0.51f);
			W.Across(Pillar, W.Ray(I * 144.f + 90.f), 674.f, 65.f, 0.53f + I * 0.51f);
		}
		W.Track(174.f, 2.08f + Stage * 0.51f);
		break;
	case HaloBurst:
		for (int32 I = 0; I < 2 + Stage; ++I)
		{
			W.Wheel(H, 356.f + I * 189.f, 6 + I, 104.f + I * 13.f, I * 23.f, I * 0.75f);
		}
		W.Dot(H, 228.f, 1.77f + Stage * 0.75f, 1.21f);
		break;
