// Two attacks per ocean creature. Values index EAttack, independent of persisted creature IDs.
			// BonePilot
			{ { BaleenFlight, 0.91f, 0.35f, 1.37f, 58.f, 626.f, true },
				EMark::Rush, EGloamElement::Brine, EGloamCue::ShoalRush, 0.87f, 176.f, 0, 0.f, 0.f, EFollow::Open },
			{ { IvorySpray, 0.87f, 0.34f, 1.58f, 16.f, 905.f, false },
				EMark::Fan, EGloamElement::Force, EGloamCue::WindGust, 0.49f, 101.f, 3, 23.f, 599.f, EFollow::Sidestep },
			// PennySlug
			{ { PennyCrush, 1.12f, 0.51f, 1.84f, 184.f, 67.f, true },
				EMark::Self, EGloamElement::Earth, EGloamCue::SnareSnap, 1.03f, 286.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { CopperSpit, 1.11f, 0.46f, 1.99f, 129.f, 712.f, false },
				EMark::Pair, EGloamElement::Venom, EGloamCue::PoolCast, 0.67f, 105.f, 0, 0.f, 0.f, EFollow::Pool },
			// EchoSailor
			{ { LookingGlass, 0.94f, 0.43f, 1.79f, 67.f, 821.f, false },
				EMark::Line, EGloamElement::Shade, EGloamCue::MapTurn, 0.88f, 116.f, 0, 0.f, 0.f, EFollow::Withdraw },
			{ { OarRecall, 1.03f, 0.41f, 1.83f, 16.f, 914.f, false },
				EMark::Fan, EGloamElement::Radiance, EGloamCue::Flicker, 0.51f, 109.f, 2, 32.f, 546.f, EFollow::Return },
			// GlazeTick
			{ { KilnHiss, 1.15f, 0.47f, 1.71f, 201.f, 32.f, true },
				EMark::Self, EGloamElement::Ember, EGloamCue::FurnaceLight, 0.94f, 251.f, 0, 0.f, 0.f, EFollow::Pool },
			{ { BiscuitRoll, 1.04f, 0.47f, 2.11f, 87.f, 517.f, true },
				EMark::Rush, EGloamElement::Force, EGloamCue::CrustCrack, 1.14f, 338.f, 0, 0.f, 0.f, EFollow::Roll },
			// DrowseBat
			{ { CrimsonSip, 0.93f, 0.41f, 1.59f, 137.f, 671.f, true },
				EMark::Jump, EGloamElement::Venom, EGloamCue::Plunge, 0.86f, 138.f, 0, 0.f, 0.f, EFollow::Siphon },
			{ { RedDust, 0.89f, 0.37f, 1.72f, 16.f, 913.f, false },
				EMark::Fan, EGloamElement::Shade, EGloamCue::SmokePuff, 0.50f, 89.f, 4, 18.f, 474.f, EFollow::Withdraw },
			// CompassSquire
			{ { NeedleBuckler, 1.10f, 0.41f, 1.71f, 119.f, 126.f, true },
				EMark::Pinch, EGloamElement::Force, EGloamCue::GuardHit, 0.98f, 241.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { DuelistFoil, 1.07f, 0.34f, 1.92f, 44.f, 558.f, true },
				EMark::Fork, EGloamElement::Volt, EGloamCue::KnifeCross, 0.72f, 172.f, 3, 31.f, 0.f, EFollow::Open },
			// HushMoth
			{ { SoftChime, 1.04f, 0.48f, 1.83f, 104.f, 805.f, false },
				EMark::Arch, EGloamElement::Wind, EGloamCue::WispChime, 0.59f, 173.f, 0, 0.f, 0.f, EFollow::Mend },
			{ { WingDust, 0.93f, 0.42f, 1.55f, 16.f, 932.f, false },
				EMark::Fan, EGloamElement::Shade, EGloamCue::WindGust, 0.47f, 99.f, 3, 28.f, 540.f, EFollow::Sidestep },
			// WaxDrifter
			{ { TaperDrip, 1.12f, 0.47f, 1.85f, 161.f, 921.f, false },
				EMark::Target, EGloamElement::Ember, EGloamCue::OilPour, 0.79f, 176.f, 0, 0.f, 0.f, EFollow::Pool },
			{ { VotiveStars, 0.97f, 0.40f, 1.90f, 16.f, 947.f, false },
				EMark::Fan, EGloamElement::Radiance, EGloamCue::WispChime, 0.46f, 85.f, 3, 24.f, 492.f, EFollow::Return },
			// ChainHauler
			{ { WinchCrush, 1.13f, 0.53f, 1.99f, 215.f, 77.f, true },
				EMark::Self, EGloamElement::Force, EGloamCue::DoorGrind, 1.18f, 404.f, 0, 0.f, 0.f, EFollow::Open },
			{ { ReturnHook, 1.07f, 0.39f, 1.80f, 71.f, 803.f, false },
				EMark::Line, EGloamElement::Earth, EGloamCue::HookThrow, 0.89f, -325.f, 0, 0.f, 0.f, EFollow::Brace },
			// BatteryFry
			{ { CellSkip, 0.88f, 0.34f, 1.58f, 62.f, 636.f, true },
				EMark::Rush, EGloamElement::Volt, EGloamCue::CoilHum, 0.90f, 112.f, 0, 0.f, 0.f, EFollow::Open },
			{ { DynamoPair, 1.f, 0.40f, 1.77f, 107.f, 762.f, false },
				EMark::Pair, EGloamElement::Volt, EGloamCue::ThunderStrike, 0.81f, 118.f, 0, 0.f, 0.f, EFollow::Sidestep },
			// LilyHopper
			{ { TongueSnare, 1.f, 0.37f, 1.67f, 63.f, 701.f, false },
				EMark::Line, EGloamElement::Brine, EGloamCue::SnareSnap, 0.89f, -237.f, 0, 0.f, 0.f, EFollow::Withdraw },
			{ { ReedVault, 1.06f, 0.43f, 1.85f, 146.f, 634.f, true },
				EMark::Jump, EGloamElement::Brine, EGloamCue::Plunge, 1.01f, 275.f, 0, 0.f, 0.f, EFollow::Pool },
			// SunScarab
			{ { HaloGuard, 1.12f, 0.51f, 1.99f, 194.f, 51.f, true },
				EMark::Self, EGloamElement::Radiance, EGloamCue::BellSlam, 1.06f, 299.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { DuneRoll, 1.f, 0.58f, 1.82f, 83.f, 599.f, true },
				EMark::Rush, EGloamElement::Earth, EGloamCue::CrustSink, 1.12f, 254.f, 0, 0.f, 0.f, EFollow::Roll },
			// SoapJelly
			{ { FoamBubble, 1.12f, 0.49f, 1.98f, 117.f, 916.f, false },
				EMark::Arch, EGloamElement::Brine, EGloamCue::PoolCast, 0.66f, 188.f, 0, 0.f, 0.f, EFollow::Sidestep },
			{ { SoapSplash, 1.05f, 0.37f, 1.89f, 121.f, 856.f, false },
				EMark::Pair, EGloamElement::Brine, EGloamCue::WaterRise, 0.73f, 121.f, 0, 0.f, 0.f, EFollow::Pool },
			// CliffGull
			{ { GullSwoop, 1.04f, 0.39f, 1.80f, 152.f, 716.f, true },
				EMark::Jump, EGloamElement::Wind, EGloamCue::GullCry, 1.04f, 192.f, 0, 0.f, 0.f, EFollow::Open },
			{ { FeatherDart, 0.87f, 0.36f, 1.53f, 16.f, 922.f, false },
				EMark::Fan, EGloamElement::Wind, EGloamCue::ShoalRush, 0.46f, 151.f, 3, 25.f, 657.f, EFollow::Sidestep },
			// VentImp
			{ { VentKick, 0.99f, 0.33f, 1.54f, 166.f, 66.f, true },
				EMark::Self, EGloamElement::Ember, EGloamCue::FurnaceLight, 0.86f, 219.f, 0, 0.f, 0.f, EFollow::Withdraw },
			{ { SulfurSpit, 1.12f, 0.45f, 1.90f, 167.f, 831.f, false },
				EMark::Target, EGloamElement::Venom, EGloamCue::GutterOut, 0.78f, 133.f, 0, 0.f, 0.f, EFollow::Pool },
			// SpindleCrab
			{ { CorkscrewVice, 1.17f, 0.49f, 2.f, 129.f, 139.f, true },
				EMark::Pinch, EGloamElement::Earth, EGloamCue::SnareSnap, 1.03f, 289.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { PineRake, 1.08f, 0.42f, 1.83f, 58.f, 542.f, true },
				EMark::Fork, EGloamElement::Venom, EGloamCue::RootCreak, 0.81f, 245.f, 2, 42.f, 0.f, EFollow::Open },
			// GarnetBorer
			{ { BoreThrough, 1.08f, 0.56f, 1.84f, 154.f, 578.f, true },
				EMark::Jump, EGloamElement::Earth, EGloamCue::WorkDig, 1.10f, 274.f, 0, 0.f, 0.f, EFollow::Burrow },
			{ { RubySplinters, 0.95f, 0.39f, 1.67f, 16.f, 783.f, false },
				EMark::Fan, EGloamElement::Earth, EGloamCue::SmashGlass, 0.55f, 103.f, 3, 31.f, 511.f, EFollow::Withdraw },
			// PaperSwift
			{ { PaperFold, 0.91f, 0.36f, 1.51f, 54.f, 714.f, true },
				EMark::Rush, EGloamElement::Wind, EGloamCue::PageRustle, 0.87f, 195.f, 0, 0.f, 0.f, EFollow::Open },
			{ { SwiftReturn, 1.02f, 0.43f, 1.80f, 16.f, 930.f, false },
				EMark::Fan, EGloamElement::Force, EGloamCue::MapTurn, 0.53f, 89.f, 3, 35.f, 581.f, EFollow::Return },
			// ChainPot
			{ { ClaySweep, 1.10f, 0.48f, 1.81f, 197.f, 59.f, true },
				EMark::Self, EGloamElement::Force, EGloamCue::StoneShake, 1.04f, 311.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { PotDrop, 1.13f, 0.50f, 1.94f, 169.f, 602.f, true },
				EMark::Jump, EGloamElement::Brine, EGloamCue::CrustCrack, 1.12f, 395.f, 0, 0.f, 0.f, EFollow::Open },
			// CoralAnvil
			{ { ForgeVice, 1.19f, 0.44f, 1.88f, 133.f, 132.f, true },
				EMark::Pinch, EGloamElement::Force, EGloamCue::GuardHit, 1.07f, -194.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { AnvilSparks, 1.15f, 0.37f, 2.12f, 48.f, 674.f, true },
				EMark::Fork, EGloamElement::Ember, EGloamCue::FurnaceLight, 0.69f, 204.f, 3, 29.f, 0.f, EFollow::Open },
			// NetRunner
			{ { CastMesh, 1.09f, 0.40f, 1.71f, 119.f, 898.f, false },
				EMark::Arch, EGloamElement::Force, EGloamCue::SnareSet, 0.62f, -132.f, 0, 0.f, 0.f, EFollow::Withdraw },
			{ { KeelBash, 1.01f, 0.52f, 2.04f, 91.f, 628.f, true },
				EMark::Rush, EGloamElement::Brine, EGloamCue::BargeHorn, 1.16f, 315.f, 0, 0.f, 0.f, EFollow::Open },
			// SailKite
			{ { SailDive, 1.06f, 0.45f, 1.77f, 146.f, 710.f, true },
				EMark::Jump, EGloamElement::Wind, EGloamCue::WindGust, 0.99f, 207.f, 0, 0.f, 0.f, EFollow::Open },
			{ { GustRibbon, 1.02f, 0.38f, 1.74f, 81.f, 945.f, false },
				EMark::Line, EGloamElement::Wind, EGloamCue::FanStart, 0.88f, 301.f, 0, 0.f, 0.f, EFollow::Sidestep },
			// BarbCreeper
			{ { ThornBurst, 1.11f, 0.48f, 1.92f, 209.f, 0.f, true },
				EMark::Self, EGloamElement::Venom, EGloamCue::BudOpen, 0.92f, 208.f, 0, 0.f, 0.f, EFollow::Pool },
			{ { BlackBarbs, 1.03f, 0.46f, 1.84f, 16.f, 845.f, false },
				EMark::Fan, EGloamElement::Venom, EGloamCue::SnareSnap, 0.51f, 91.f, 5, 19.f, 519.f, EFollow::Withdraw },
			// ResinWasp
			{ { AmberDart, 0.93f, 0.43f, 1.72f, 65.f, 685.f, true },
				EMark::Rush, EGloamElement::Earth, EGloamCue::ChargeRush, 1.02f, 147.f, 0, 0.f, 0.f, EFollow::Open },
			{ { ResinVolley, 0.97f, 0.45f, 1.84f, 16.f, 936.f, false },
				EMark::Fan, EGloamElement::Venom, EGloamCue::BudOpen, 0.48f, 99.f, 4, 23.f, 578.f, EFollow::Sidestep },
			// ChalkCrawler
			{ { ChalkRoll, 1.02f, 0.50f, 1.83f, 78.f, 622.f, true },
				EMark::Rush, EGloamElement::Force, EGloamCue::StoneShake, 1.12f, 308.f, 0, 0.f, 0.f, EFollow::Roll },
			{ { BoneDust, 1.03f, 0.44f, 1.66f, 181.f, 44.f, true },
				EMark::Self, EGloamElement::Earth, EGloamCue::SmokePuff, 0.84f, 221.f, 0, 0.f, 0.f, EFollow::Withdraw },
			// ShadowFry
			{ { MoonSip, 1.05f, 0.45f, 1.73f, 142.f, 768.f, true },
				EMark::Jump, EGloamElement::Shade, EGloamCue::Plunge, 0.88f, 103.f, 0, 0.f, 0.f, EFollow::Siphon },
			{ { NightScales, 0.88f, 0.47f, 1.91f, 16.f, 923.f, false },
				EMark::Fan, EGloamElement::Shade, EGloamCue::Flicker, 0.47f, 86.f, 3, 32.f, 565.f, EFollow::Return },
			// RaftLouse
			{ { IslandShell, 1.12f, 0.48f, 1.87f, 199.f, 39.f, true },
				EMark::Self, EGloamElement::Earth, EGloamCue::CrustCrack, 1.12f, 311.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { PumicePounce, 1.07f, 0.53f, 2.02f, 164.f, 596.f, true },
				EMark::Jump, EGloamElement::Ember, EGloamCue::CrustSink, 1.f, 284.f, 0, 0.f, 0.f, EFollow::Pool },
			// DyeLeech
			{ { IndigoDrain, 1.02f, 0.42f, 1.83f, 156.f, 113.f, true },
				EMark::Self, EGloamElement::Shade, EGloamCue::WaterDrain, 0.96f, -236.f, 0, 0.f, 0.f, EFollow::Siphon },
			{ { DyeJet, 0.98f, 0.41f, 1.62f, 77.f, 684.f, false },
				EMark::Line, EGloamElement::Venom, EGloamCue::GutterOut, 0.87f, 159.f, 0, 0.f, 0.f, EFollow::Withdraw },
			// SedgeMantis
			{ { SickleCut, 1.12f, 0.36f, 1.51f, 121.f, 151.f, true },
				EMark::Pinch, EGloamElement::Force, EGloamCue::KnifeCross, 1.09f, -213.f, 0, 0.f, 0.f, EFollow::Open },
			{ { ReedSpring, 0.93f, 0.42f, 1.58f, 63.f, 541.f, true },
				EMark::Rush, EGloamElement::Earth, EGloamCue::TapRoot, 1.11f, 229.f, 0, 0.f, 0.f, EFollow::Open },
			// IceOtter
			{ { FloeSlide, 0.92f, 0.42f, 1.70f, 74.f, 679.f, true },
				EMark::Rush, EGloamElement::Frost, EGloamCue::IceCrack, 1.03f, 239.f, 0, 0.f, 0.f, EFollow::Open },
			{ { OtterSplash, 1.03f, 0.39f, 1.72f, 114.f, 618.f, false },
				EMark::Pair, EGloamElement::Brine, EGloamCue::WaterRise, 0.77f, 176.f, 0, 0.f, 0.f, EFollow::Sidestep },
			// TrumpetSnail
			{ { ShellHymn, 1.07f, 0.48f, 1.99f, 83.f, 811.f, false },
				EMark::Line, EGloamElement::Brine, EGloamCue::Bell, 0.81f, 233.f, 0, 0.f, 0.f, EFollow::Mend },
			{ { TrumpetFan, 1.03f, 0.51f, 1.96f, 16.f, 930.f, false },
				EMark::Fan, EGloamElement::Wind, EGloamCue::GreatBreath, 0.53f, 106.f, 4, 19.f, 486.f, EFollow::Withdraw },
			// RazorFin
			{ { FangSnap, 1.08f, 0.38f, 1.77f, 173.f, 115.f, true },
				EMark::Self, EGloamElement::Force, EGloamCue::SnareSnap, 1.09f, -231.f, 0, 0.f, 0.f, EFollow::Siphon },
			{ { SawFin, 1.05f, 0.49f, 1.84f, 86.f, 681.f, true },
				EMark::Rush, EGloamElement::Brine, EGloamCue::ShoalRush, 1.19f, 293.f, 0, 0.f, 0.f, EFollow::Open },
			// OysterKnight
			{ { PearlMantle, 1.15f, 0.52f, 1.92f, 216.f, 49.f, true },
				EMark::Self, EGloamElement::Brine, EGloamCue::GuardHit, 1.15f, 375.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { CageProngs, 1.03f, 0.41f, 1.71f, 49.f, 609.f, true },
				EMark::Fork, EGloamElement::Force, EGloamCue::LanceCast, 0.77f, 248.f, 3, 34.f, 0.f, EFollow::Open },
			// RodKnight
			{ { SkyDrive, 1.11f, 0.56f, 2.02f, 94.f, 691.f, true },
				EMark::Rush, EGloamElement::Volt, EGloamCue::ChargeRush, 1.20f, 333.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { RaisedRod, 1.13f, 0.45f, 1.74f, 174.f, 808.f, false },
				EMark::Target, EGloamElement::Volt, EGloamCue::ThunderStrike, 0.81f, 238.f, 0, 0.f, 0.f, EFollow::Haste },
			// MeteorWisp
			{ { MeteorDive, 1.03f, 0.45f, 1.80f, 143.f, 722.f, true },
				EMark::Jump, EGloamElement::Ember, EGloamCue::FurnaceLight, 0.94f, 212.f, 0, 0.f, 0.f, EFollow::Pool },
			{ { CometTrail, 1.04f, 0.44f, 1.91f, 16.f, 948.f, false },
				EMark::Fan, EGloamElement::Radiance, EGloamCue::LodestarCall, 0.56f, 115.f, 2, 27.f, 603.f, EFollow::Return },
			// AnchorKeeper
			{ { ChainSlam, 1.21f, 0.53f, 2.08f, 222.f, 98.f, true },
				EMark::Self, EGloamElement::Force, EGloamCue::AnchorThrow, 1.26f, 428.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { ShacklePull, 1.04f, 0.47f, 1.87f, 93.f, 769.f, false },
				EMark::Line, EGloamElement::Shade, EGloamCue::MagnetPull, 0.97f, -327.f, 0, 0.f, 0.f, EFollow::Open },
			// AshProwler
			{ { HoundPounce, 0.98f, 0.44f, 1.70f, 146.f, 657.f, true },
				EMark::Jump, EGloamElement::Ember, EGloamCue::HoundBark, 1.04f, 241.f, 0, 0.f, 0.f, EFollow::Open },
			{ { SootBite, 1.06f, 0.40f, 1.76f, 173.f, 69.f, true },
				EMark::Self, EGloamElement::Ember, EGloamCue::SmokePuff, 0.95f, 154.f, 0, 0.f, 0.f, EFollow::Pool },
			// RotBud
			{ { BudCloud, 1.07f, 0.47f, 1.93f, 118.f, 794.f, false },
				EMark::Pair, EGloamElement::Venom, EGloamCue::BudOpen, 0.74f, 116.f, 0, 0.f, 0.f, EFollow::Pool },
			{ { BriarSoothe, 1.04f, 0.43f, 1.89f, 16.f, 892.f, false },
				EMark::Fan, EGloamElement::Earth, EGloamCue::TapRoot, 0.45f, 83.f, 4, 21.f, 513.f, EFollow::Mend },
			// GraveDiver
			{ { GravePlunge, 1.06f, 0.50f, 1.97f, 159.f, 663.f, true },
				EMark::Jump, EGloamElement::Shade, EGloamCue::Plunge, 1.02f, 237.f, 0, 0.f, 0.f, EFollow::Burrow },
			{ { IvoryTines, 1.f, 0.39f, 1.69f, 51.f, 734.f, false },
				EMark::Fork, EGloamElement::Force, EGloamCue::KnifeCross, 0.74f, 176.f, 2, 39.f, 0.f, EFollow::Sidestep },
			// PrismJailer
			{ { PrismBars, 1.04f, 0.43f, 1.94f, 47.f, 811.f, false },
				EMark::Fork, EGloamElement::Radiance, EGloamCue::SmashGlass, 0.67f, 204.f, 3, 33.f, 0.f, EFollow::Brace },
			{ { CellSeal, 1.11f, 0.46f, 2.14f, 106.f, 877.f, false },
				EMark::Arch, EGloamElement::Shade, EGloamCue::DoorLocked, 0.66f, -118.f, 0, 0.f, 0.f, EFollow::Pool },
			// CordWasp
			{ { NeedleSting, 0.91f, 0.36f, 1.62f, 61.f, 693.f, true },
				EMark::Rush, EGloamElement::Wind, EGloamCue::ShoalRush, 0.94f, 171.f, 0, 0.f, 0.f, EFollow::Open },
			{ { RiggingNet, 1.04f, 0.42f, 1.79f, 134.f, 818.f, false },
				EMark::Pair, EGloamElement::Force, EGloamCue::SnareSet, 0.74f, -181.f, 0, 0.f, 0.f, EFollow::Withdraw },
			// FrostPage
			{ { RoyalFavour, 1.05f, 0.43f, 1.87f, 151.f, 915.f, false },
				EMark::Target, EGloamElement::Frost, EGloamCue::WatchBell, 0.78f, 142.f, 0, 0.f, 0.f, EFollow::Mend },
			{ { CourtIce, 0.92f, 0.36f, 1.76f, 16.f, 926.f, false },
				EMark::Fan, EGloamElement::Frost, EGloamCue::IceCrack, 0.53f, 88.f, 3, 24.f, 527.f, EFollow::Sidestep },
			// BluePilot
			{ { SextantBite, 0.93f, 0.36f, 1.69f, 68.f, 681.f, true },
				EMark::Rush, EGloamElement::Frost, EGloamCue::ShoalRush, 0.99f, 173.f, 0, 0.f, 0.f, EFollow::Open },
			{ { BlueScales, 1.07f, 0.48f, 1.92f, 133.f, 837.f, false },
				EMark::Pair, EGloamElement::Brine, EGloamCue::WaterRise, 0.73f, 137.f, 0, 0.f, 0.f, EFollow::Haste },
			// RibbonAdder
			{ { MagnetFang, 1.08f, 0.39f, 1.67f, 116.f, 135.f, true },
				EMark::Pinch, EGloamElement::Volt, EGloamCue::MagnetPull, 0.96f, -183.f, 0, 0.f, 0.f, EFollow::Siphon },
			{ { RibbonLeap, 1.02f, 0.49f, 1.86f, 142.f, 649.f, true },
				EMark::Jump, EGloamElement::Volt, EGloamCue::CoilHum, 0.98f, 197.f, 0, 0.f, 0.f, EFollow::Burrow },
			// SpearFry
			{ { TuskLunge, 0.97f, 0.43f, 1.79f, 77.f, 689.f, true },
				EMark::Rush, EGloamElement::Force, EGloamCue::LanceCast, 1.09f, 284.f, 0, 0.f, 0.f, EFollow::Open },
			{ { IvoryFork, 1.07f, 0.39f, 1.87f, 51.f, 681.f, true },
				EMark::Fork, EGloamElement::Frost, EGloamCue::IceCrack, 0.75f, 172.f, 2, 37.f, 0.f, EFollow::Withdraw },
			// OrbitWisp
			{ { StarHymn, 1.08f, 0.49f, 1.92f, 109.f, 868.f, false },
				EMark::Arch, EGloamElement::Radiance, EGloamCue::WispChime, 0.61f, 136.f, 0, 0.f, 0.f, EFollow::Haste },
			{ { OrbitalRays, 1.04f, 0.42f, 2.06f, 16.f, 941.f, false },
				EMark::Fan, EGloamElement::Radiance, EGloamCue::Flicker, 0.43f, 89.f, 4, 25.f, 604.f, EFollow::Return },
			// StoneDueller
			{ { HeldStone, 1.09f, 0.42f, 1.73f, 191.f, 107.f, true },
				EMark::Self, EGloamElement::Earth, EGloamCue::GuardHit, 1.09f, 287.f, 0, 0.f, 0.f, EFollow::Brace },
			{ { DrawSword, 1.f, 0.48f, 1.82f, 81.f, 627.f, true },
				EMark::Rush, EGloamElement::Force, EGloamCue::KnifeCross, 1.19f, 296.f, 0, 0.f, 0.f, EFollow::Open },
			// AnchorSeraph
			{ { AnchorHymn, 1.08f, 0.48f, 1.94f, 87.f, 873.f, false },
				EMark::Line, EGloamElement::Radiance, EGloamCue::OmenToll, 0.83f, 197.f, 0, 0.f, 0.f, EFollow::Mend },
			{ { SunPinions, 0.92f, 0.46f, 1.91f, 16.f, 956.f, false },
				EMark::Fan, EGloamElement::Ember, EGloamCue::LodestarCall, 0.45f, 83.f, 5, 18.f, 623.f, EFollow::Sidestep },
