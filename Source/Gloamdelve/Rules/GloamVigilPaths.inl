// Each route changes the mechanics of its spell in UGloamVigilKit as well as these numbers.
		{
			using S = EGloamSpell;
			auto Add = [&Put](S Spell, int32 Path, const TCHAR* Id, float Damage, const FText& Name, const FText& Blurb)
			{
				FGloamPathNumbers& N = Put(Spell, Path, Id, EGloamPathWay::Old, Name, Blurb);
				N.Damage = Damage;
				if (Path == 1)
				{
					if (Spell == S::BoreWave) { N.Range = 1.3f; }
					if (Spell == S::Moonwell || Spell == S::Crucible) { N.Radius = 0.8f; }
					if (Spell == S::ArcKnife) { N.Range = 1.4f; }
					if (Spell == S::ForkedSky) { N.Radius = 1.5f; }
					if (Spell == S::FlashLine) { N.Range = 1.35f; }
				}
				else
				{
					if (Spell == S::SoundingBell) { N.Radius = 0.66f; }
					if (Spell == S::ForgeBlow || Spell == S::RootKnot) { N.Range = 0.78f; }
					if (Spell == S::RootKnot) { N.Radius = 1.7f; }
					if (Spell == S::CinderFan) { N.Range = 1.25f; }
					if (Spell == S::Barkskin) { N.Radius = 1.3f; }
					if (Spell == S::FurnaceMarch) { N.Radius = 0.78f; }
				}
			};
			Add(S::SaltNeedle, 1, TEXT("VigilSaltNeedleA"), 0.65f, LOCTEXT("VigilSaltNeedleA", "Reef Needle"),
				LOCTEXT("VigilSaltNeedleAText", "The ice curves back to your hand and can strike twice. Each pass deals 65% damage."));
			Add(S::SaltNeedle, 2, TEXT("VigilSaltNeedleB"), 0.6f, LOCTEXT("VigilSaltNeedleB", "Ice Bouquet"),
				LOCTEXT("VigilSaltNeedleBText", "Shoot two more shards in a narrow fan. Each deals 60% damage."));
			Add(S::BoreWave, 1, TEXT("VigilBoreWaveA"), 1.f, LOCTEXT("VigilBoreWaveA", "Rip Channel"),
				LOCTEXT("VigilBoreWaveAText", "Both waves pull foes toward you. The channel runs 30% farther."));
			Add(S::BoreWave, 2, TEXT("VigilBoreWaveB"), 0.75f, LOCTEXT("VigilBoreWaveB", "Twin Breakers"),
				LOCTEXT("VigilBoreWaveBText", "Send two waves at angles to your aim. Each deals 75% damage."));
			Add(S::SoundingBell, 1, TEXT("VigilSoundingBellA"), 0.7f, LOCTEXT("VigilSoundingBellA", "Bronze Choir"),
				LOCTEXT("VigilSoundingBellAText", "The sound also rolls out from your feet. Both bells deal 70% damage."));
			Add(S::SoundingBell, 2, TEXT("VigilSoundingBellB"), 1.4f, LOCTEXT("VigilSoundingBellB", "Cracked Tongue"),
				LOCTEXT("VigilSoundingBellBText", "The bell deals 40% more damage but covers a smaller circle."));
			Add(S::Undertow, 1, TEXT("VigilUndertowA"), 1.f, LOCTEXT("VigilUndertowA", "Trawler"),
				LOCTEXT("VigilUndertowAText", "The whirlpool moves slowly back to your feet with each lash."));
			Add(S::Undertow, 2, TEXT("VigilUndertowB"), 0.75f, LOCTEXT("VigilUndertowB", "Whirlpool"),
				LOCTEXT("VigilUndertowBText", "The hole stays put and lashes five times at 75% damage."));
			Add(S::FoamMantle, 1, TEXT("VigilFoamMantleA"), 0.7f, LOCTEXT("VigilFoamMantleA", "Crest"),
				LOCTEXT("VigilFoamMantleAText", "A heavier ward holds 32% of your health, but the outward burst is weaker."));
			Add(S::FoamMantle, 2, TEXT("VigilFoamMantleB"), 0.75f, LOCTEXT("VigilFoamMantleB", "Spray"),
				LOCTEXT("VigilFoamMantleBText", "The cloak bursts when cast as well as when broken. Each burst roots for a second."));
			Add(S::RimeLattice, 1, TEXT("VigilRimeLatticeA"), 0.7f, LOCTEXT("VigilRimeLatticeA", "Ice Mirror"),
				LOCTEXT("VigilRimeLatticeAText", "The prison rises both around you and at your aim. Each deals 70% damage."));
			Add(S::RimeLattice, 2, TEXT("VigilRimeLatticeB"), 0.85f, LOCTEXT("VigilRimeLatticeB", "Still Heart"),
				LOCTEXT("VigilRimeLatticeBText", "The prison takes hold for twice as long but hits for 85% damage."));
			Add(S::Moonwell, 1, TEXT("VigilMoonwellA"), 1.f, LOCTEXT("VigilMoonwellA", "Low Moon"),
				LOCTEXT("VigilMoonwellAText", "The moonwell follows you, with a smaller radius."));
			Add(S::Moonwell, 2, TEXT("VigilMoonwellB"), 0.62f, LOCTEXT("VigilMoonwellB", "High Moon"),
				LOCTEXT("VigilMoonwellBText", "Strike twice as often for 62% damage. The well no longer heals."));
			Add(S::DrowningSky, 1, TEXT("VigilDrowningSkyA"), 1.f, LOCTEXT("VigilDrowningSkyA", "Sky Spout"),
				LOCTEXT("VigilDrowningSkyAText", "A single crushing column strikes at the center for the full storm's damage."));
			Add(S::DrowningSky, 2, TEXT("VigilDrowningSkyB"), 0.83f, LOCTEXT("VigilDrowningSkyB", "Cross Seas"),
				LOCTEXT("VigilDrowningSkyBText", "The storm follows you and pulls its targets together. Impacts are weaker."));
			Add(S::ForgeBlow, 1, TEXT("VigilForgeBlowA"), 0.62f, LOCTEXT("VigilForgeBlowA", "Split Face"),
				LOCTEXT("VigilForgeBlowAText", "A quicker double stroke. A second hammer follows after a beat. Each hit deals 62% damage."));
			Add(S::ForgeBlow, 2, TEXT("VigilForgeBlowB"), 0.93f, LOCTEXT("VigilForgeBlowB", "Hearth Ring"),
				LOCTEXT("VigilForgeBlowBText", "Whirl in a full circle with each blow, trading reach for coverage."));
			Add(S::Crucible, 1, TEXT("VigilCrucibleA"), 1.f, LOCTEXT("VigilCrucibleA", "Walking Kiln"),
				LOCTEXT("VigilCrucibleAText", "The molten pool moves with you. Smaller radius."));
			Add(S::Crucible, 2, TEXT("VigilCrucibleB"), 0.9f, LOCTEXT("VigilCrucibleB", "Iron Shower"),
				LOCTEXT("VigilCrucibleBText", "A final spout of sparks strikes for three pulses of damage."));
			Add(S::CinderFan, 1, TEXT("VigilCinderFanA"), 0.65f, LOCTEXT("VigilCinderFanA", "Bellows"),
				LOCTEXT("VigilCinderFanAText", "The coals fly back through their targets, dealing 65% damage on each pass."));
			Add(S::CinderFan, 2, TEXT("VigilCinderFanB"), 1.15f, LOCTEXT("VigilCinderFanB", "Concentrate"),
				LOCTEXT("VigilCinderFanBText", "A tighter, longer fan hits 15% harder."));
			Add(S::AnvilDrop, 1, TEXT("VigilAnvilDropA"), 1.16f, LOCTEXT("VigilAnvilDropA", "Smithy Door"),
				LOCTEXT("VigilAnvilDropAText", "The anvil crushes foes at your feet instead. A hit mends 8% of your health."));
			Add(S::AnvilDrop, 2, TEXT("VigilAnvilDropB"), 0.75f, LOCTEXT("VigilAnvilDropB", "Cracked Anvil"),
				LOCTEXT("VigilAnvilDropBText", "Two smaller anvils fall either side of the mark. Each deals 75% damage."));
			Add(S::IronApron, 1, TEXT("VigilIronApronA"), 0.75f, LOCTEXT("VigilIronApronA", "Burning Brass"),
				LOCTEXT("VigilIronApronAText", "A ring of sparks also strikes when the apron goes on."));
			Add(S::IronApron, 2, TEXT("VigilIronApronB"), 0.95f, LOCTEXT("VigilIronApronB", "Leather Roll"),
				LOCTEXT("VigilIronApronBText", "Move 30% faster under the apron. Its ring weakens foes for 5 seconds."));
			Add(S::Quench, 1, TEXT("VigilQuenchA"), 0.7f, LOCTEXT("VigilQuenchA", "Steam Cloud"),
				LOCTEXT("VigilQuenchAText", "Hot steam erupts a second time after half a second. Each hit deals 70% damage."));
			Add(S::Quench, 2, TEXT("VigilQuenchB"), 0.9f, LOCTEXT("VigilQuenchB", "Black Water"),
				LOCTEXT("VigilQuenchBText", "Quench roots scorched targets for 3 seconds and gathers them."));
			Add(S::FurnaceMarch, 1, TEXT("VigilFurnaceMarchA"), 0.85f, LOCTEXT("VigilFurnaceMarchA", "Cinder Road"),
				LOCTEXT("VigilFurnaceMarchAText", "Every second blast also leaves a second flash on the ground behind you."));
			Add(S::FurnaceMarch, 2, TEXT("VigilFurnaceMarchB"), 1.f, LOCTEXT("VigilFurnaceMarchB", "Sprint Furnace"),
				LOCTEXT("VigilFurnaceMarchBText", "March 55% faster. Each step costs you some reach."));
			Add(S::WhiteHeat, 1, TEXT("VigilWhiteHeatA"), 0.85f, LOCTEXT("VigilWhiteHeatA", "Cracked Hearth"),
				LOCTEXT("VigilWhiteHeatAText", "The blast also strikes from your initial position if you move away before it lands."));
			Add(S::WhiteHeat, 2, TEXT("VigilWhiteHeatB"), 0.34f, LOCTEXT("VigilWhiteHeatB", "Firestorm"),
				LOCTEXT("VigilWhiteHeatBText", "Four rapid blasts replace the single explosion, each at 34% damage."));
			Add(S::BriarArrow, 1, TEXT("VigilBriarArrowA"), 0.55f, LOCTEXT("VigilBriarArrowA", "Scatter Seed"),
				LOCTEXT("VigilBriarArrowAText", "Plant two additional arrows. Each deals 55% damage."));
			Add(S::BriarArrow, 2, TEXT("VigilBriarArrowB"), 0.7f, LOCTEXT("VigilBriarArrowB", "Wild Shoot"),
				LOCTEXT("VigilBriarArrowBText", "Arrows return to you and can strike twice. Each pass deals 70% damage."));
			Add(S::BramblePatch, 1, TEXT("VigilBramblePatchA"), 0.9f, LOCTEXT("VigilBramblePatchA", "Living Hedge"),
				LOCTEXT("VigilBramblePatchAText", "The thorns grow under your own feet and move with you."));
			Add(S::BramblePatch, 2, TEXT("VigilBramblePatchB"), 0.92f, LOCTEXT("VigilBramblePatchB", "Hooked Briar"),
				LOCTEXT("VigilBramblePatchBText", "The thorns pull foes to the center with every cut."));
			Add(S::SeedBurst, 1, TEXT("VigilSeedBurstA"), 1.45f, LOCTEXT("VigilSeedBurstA", "Long Fuse"),
				LOCTEXT("VigilSeedBurstAText", "Wait half a second before bursting seeds. Each burst hits 45% harder."));
			Add(S::SeedBurst, 2, TEXT("VigilSeedBurstB"), 0.8f, LOCTEXT("VigilSeedBurstB", "Sap Drop"),
				LOCTEXT("VigilSeedBurstBText", "Leave a second burst of 60% strength where each seed went off."));
			Add(S::SporeFlight, 1, TEXT("VigilSporeFlightA"), 0.75f, LOCTEXT("VigilSporeFlightA", "Bee Swarm"),
				LOCTEXT("VigilSporeFlightAText", "Launch three more spores that strike at 75% strength."));
			Add(S::SporeFlight, 2, TEXT("VigilSporeFlightB"), 1.1f, LOCTEXT("VigilSporeFlightB", "Red Spores"),
				LOCTEXT("VigilSporeFlightBText", "The spores carry a burning sting. Each hit scorches instead of jolting."));
			Add(S::Barkskin, 1, TEXT("VigilBarkskinA"), 1.f, LOCTEXT("VigilBarkskinA", "Wild Shell"),
				LOCTEXT("VigilBarkskinAText", "Every thorn volley roots foes for a second."));
			Add(S::Barkskin, 2, TEXT("VigilBarkskinB"), 0.87f, LOCTEXT("VigilBarkskinB", "Quill Coat"),
				LOCTEXT("VigilBarkskinBText", "Thorns also erupt on cast, in a wider circle."));
			Add(S::RootKnot, 1, TEXT("VigilRootKnotA"), 0.75f, LOCTEXT("VigilRootKnotA", "Forking Root"),
				LOCTEXT("VigilRootKnotAText", "Two roots grow diagonally, each at 75% damage."));
			Add(S::RootKnot, 2, TEXT("VigilRootKnotB"), 1.1f, LOCTEXT("VigilRootKnotB", "Taproot"),
				LOCTEXT("VigilRootKnotBText", "Sow a shorter, wider row which draws every foe back to its maker."));
			Add(S::WildOrchard, 1, TEXT("VigilWildOrchardA"), 0.91f, LOCTEXT("VigilWildOrchardA", "Walking Woods"),
				LOCTEXT("VigilWildOrchardAText", "The orchard follows you, firing at foes as you run."));
			Add(S::WildOrchard, 2, TEXT("VigilWildOrchardB"), 0.75f, LOCTEXT("VigilWildOrchardB", "Two Crowns"),
				LOCTEXT("VigilWildOrchardBText", "The orchard shoots two foes at once if it can. Each shot deals 75% damage."));
			Add(S::CanopyFall, 1, TEXT("VigilCanopyFallA"), 0.5f, LOCTEXT("VigilCanopyFallA", "Falling Leaves"),
				LOCTEXT("VigilCanopyFallAText", "Rain a trio of smaller blasts across the clearing instead of one. Each hits at 50% strength."));
			Add(S::CanopyFall, 2, TEXT("VigilCanopyFallB"), 0.94f, LOCTEXT("VigilCanopyFallB", "Mature Harvest"),
				LOCTEXT("VigilCanopyFallBText", "Each seeded foe hit restores 8 Sap and mends 3% of your health. Up to five foes."));
			Add(S::ArcKnife, 1, TEXT("VigilArcKnifeA"), 1.15f, LOCTEXT("VigilArcKnifeA", "Fencing Step"),
				LOCTEXT("VigilArcKnifeAText", "Reach 40% farther. Attacks hit a narrower arc for 15% more damage."));
			Add(S::ArcKnife, 2, TEXT("VigilArcKnifeB"), 0.8f, LOCTEXT("VigilArcKnifeB", "Storm Wheel"),
				LOCTEXT("VigilArcKnifeBText", "Each cut strikes a full circle around you at 80% damage."));
			Add(S::ForkedSky, 1, TEXT("VigilForkedSkyA"), 0.95f, LOCTEXT("VigilForkedSkyA", "Hot Wire"),
				LOCTEXT("VigilForkedSkyAText", "The chain jumps 50% farther. Foes it hits are weakened for 3 seconds."));
			Add(S::ForkedSky, 2, TEXT("VigilForkedSkyB"), 0.85f, LOCTEXT("VigilForkedSkyB", "Closed Circuit"),
				LOCTEXT("VigilForkedSkyBText", "The last bolt returns to strike the first foe for double damage."));
			Add(S::Cloudburst, 1, TEXT("VigilCloudburstA"), 1.f, LOCTEXT("VigilCloudburstA", "Follow Rain"),
				LOCTEXT("VigilCloudburstAText", "The storm breaks over you. Both pulses follow your movement."));
			Add(S::Cloudburst, 2, TEXT("VigilCloudburstB"), 0.95f, LOCTEXT("VigilCloudburstB", "Freezing Rain"),
				LOCTEXT("VigilCloudburstBText", "The first shower roots everyone caught in it for 2 seconds."));
			Add(S::FlashLine, 1, TEXT("VigilFlashLineA"), 0.93f, LOCTEXT("VigilFlashLineA", "Far Flash"),
				LOCTEXT("VigilFlashLineAText", "Dash 35% farther, and blast forward from the far end."));
			Add(S::FlashLine, 2, TEXT("VigilFlashLineB"), 1.f, LOCTEXT("VigilFlashLineB", "Aftershock"),
				LOCTEXT("VigilFlashLineBText", "Leave a small explosion where the dash started."));
			Add(S::StaticVeil, 1, TEXT("VigilStaticVeilA"), 1.f, LOCTEXT("VigilStaticVeilA", "Grounding"),
				LOCTEXT("VigilStaticVeilAText", "The veil stops 50% of damage but slows you down by 20%."));
			Add(S::StaticVeil, 2, TEXT("VigilStaticVeilB"), 0.78f, LOCTEXT("VigilStaticVeilB", "Spark Guard"),
				LOCTEXT("VigilStaticVeilBText", "When the veil rises, it sends out a burst that weakens foes."));
			Add(S::Thunderclap, 1, TEXT("VigilThunderclapA"), 0.92f, LOCTEXT("VigilThunderclapA", "Vacuum"),
				LOCTEXT("VigilThunderclapAText", "Thunder pulls instead of pushing. It also roots for a second."));
			Add(S::Thunderclap, 2, TEXT("VigilThunderclapB"), 0.75f, LOCTEXT("VigilThunderclapB", "Echo Valley"),
				LOCTEXT("VigilThunderclapBText", "A second clap follows at your new position a moment later."));
			Add(S::BallLightning, 1, TEXT("VigilBallLightningA"), 1.1f, LOCTEXT("VigilBallLightningA", "Orbital Storm"),
				LOCTEXT("VigilBallLightningAText", "The ball circles the place where you cast it instead of rolling away."));
			Add(S::BallLightning, 2, TEXT("VigilBallLightningB"), 0.72f, LOCTEXT("VigilBallLightningB", "Forked Ball"),
				LOCTEXT("VigilBallLightningBText", "Two smaller balls roll straight ahead on diverging paths."));
			Add(S::SkyBreak, 1, TEXT("VigilSkyBreakA"), 0.75f, LOCTEXT("VigilSkyBreakA", "Staccato"),
				LOCTEXT("VigilSkyBreakAText", "Call four more bolts at 75% damage, with less time between them."));
			Add(S::SkyBreak, 2, TEXT("VigilSkyBreakB"), 0.89f, LOCTEXT("VigilSkyBreakB", "Eye Strike"),
				LOCTEXT("VigilSkyBreakBText", "Keep striking the first foe until it falls. Each successive bolt hits harder."));
			Add(S::SoulThread, 1, TEXT("VigilSoulThreadA"), 0.85f, LOCTEXT("VigilSoulThreadA", "Long Thread"),
				LOCTEXT("VigilSoulThreadAText", "Pierce the entire line. Each hit deals 85% damage."));
			Add(S::SoulThread, 2, TEXT("VigilSoulThreadB"), 0.7f, LOCTEXT("VigilSoulThreadB", "Two Threads"),
				LOCTEXT("VigilSoulThreadBText", "Split the thread into a pair of rays for 70% damage each."));
			Add(S::WakeFlame, 1, TEXT("VigilWakeFlameA"), 0.75f, LOCTEXT("VigilWakeFlameA", "Below Deck"),
				LOCTEXT("VigilWakeFlameAText", "Kindle a second fire at your feet."));
			Add(S::WakeFlame, 2, TEXT("VigilWakeFlameB"), 1.4f, LOCTEXT("VigilWakeFlameB", "Slow Wake"),
				LOCTEXT("VigilWakeFlameBText", "Wait half a second to strike for 40% more damage."));
			Add(S::BoneChime, 1, TEXT("VigilBoneChimeA"), 1.f, LOCTEXT("VigilBoneChimeA", "Hollow Chime"),
				LOCTEXT("VigilBoneChimeAText", "Chime around your chosen spot instead of yourself."));
			Add(S::BoneChime, 2, TEXT("VigilBoneChimeB"), 0.8f, LOCTEXT("VigilBoneChimeB", "Processional"),
				LOCTEXT("VigilBoneChimeBText", "A second chime follows you as you walk, for 65% damage."));
			Add(S::PaleRiders, 1, TEXT("VigilPaleRidersA"), 0.68f, LOCTEXT("VigilPaleRidersA", "Pale Return"),
				LOCTEXT("VigilPaleRidersAText", "The spirits return through their foes, at 68% damage on each pass."));
			Add(S::PaleRiders, 2, TEXT("VigilPaleRidersB"), 0.8f, LOCTEXT("VigilPaleRidersB", "Pale Host"),
				LOCTEXT("VigilPaleRidersBText", "Two more spirits answer, at 80% damage each."));
			Add(S::Shroud, 1, TEXT("VigilShroudA"), 0.65f, LOCTEXT("VigilShroudA", "Funeral Cloth"),
				LOCTEXT("VigilShroudAText", "Raise a stronger shroud worth 38% of your maximum health."));
			Add(S::Shroud, 2, TEXT("VigilShroudB"), 0.8f, LOCTEXT("VigilShroudB", "White Veil"),
				LOCTEXT("VigilShroudBText", "When the shroud fades, chill and root foes around you again."));
			Add(S::MourningPool, 1, TEXT("VigilMourningPoolA"), 0.9f, LOCTEXT("VigilMourningPoolA", "Spirit Wake"),
				LOCTEXT("VigilMourningPoolAText", "The pool follows you and gathers foes inward."));
			Add(S::MourningPool, 2, TEXT("VigilMourningPoolB"), 0.6f, LOCTEXT("VigilMourningPoolB", "Eternal Rest"),
				LOCTEXT("VigilMourningPoolBText", "Each pulse casts twice at 60% strength. Only the first one heals."));
			Add(S::LastRites, 1, TEXT("VigilLastRitesA"), 0.8f, LOCTEXT("VigilLastRitesA", "Choir"),
				LOCTEXT("VigilLastRitesAText", "Strike the next weakest foe with a second bolt. Both bolts hit at 80% strength."));
			Add(S::LastRites, 2, TEXT("VigilLastRitesB"), 0.91f, LOCTEXT("VigilLastRitesB", "Forbearance"),
				LOCTEXT("VigilLastRitesBText", "Keep half the souls you spend, rounded up."));
			Add(S::FuneralPyre, 1, TEXT("VigilFuneralPyreA"), 1.1f, LOCTEXT("VigilFuneralPyreA", "Walking Pyre"),
				LOCTEXT("VigilFuneralPyreAText", "Call the pyre down on your own position as you move."));
			Add(S::FuneralPyre, 2, TEXT("VigilFuneralPyreB"), 0.82f, LOCTEXT("VigilFuneralPyreB", "Afterlife"),
				LOCTEXT("VigilFuneralPyreBText", "Ashes flare again after a second, dealing another 65% damage."));
		}
