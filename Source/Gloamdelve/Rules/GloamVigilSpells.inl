// Included in GloamTablesLocal::Spells. The order in each row is RT, X, Y, RB, LB, LT and the two great skills.

// Tidecaller
PutFor(EGloamHeroClass::Tidecaller, MakeSpell(EGloamSpell::SaltNeedle, EGloamElement::Brine, 1, 0.10f, Numbers(1.08f, -4.f, 0.39f, 1400.f, 0.f, 0.f, 1),
	LOCTEXT("SaltNeedle", "Salt Needle"),
	LOCTEXT("SaltNeedleBlurb", "Fire an ice shard that chills its target and restores 4 Tide on impact."),
	LOCTEXT("SaltNeedle5", "Cuts through a second foe."),
	LOCTEXT("SaltNeedle10", "The shard roots chilled foes for a second.")));
PutFor(EGloamHeroClass::Tidecaller, MakeSpell(EGloamSpell::BoreWave, EGloamElement::Brine, 1, 0.11f, Numbers(2.f, 16.f, 2.3f, 990.f, 115.f, 0.f, 0),
	LOCTEXT("BoreWave", "Bore Wave"),
	LOCTEXT("BoreWaveBlurb", "A broad wave runs ahead in a straight line, chilling foes and pushing them away."),
	LOCTEXT("BoreWave5", "The wave is half again as wide."),
	LOCTEXT("BoreWave10", "A smaller wave runs back, pulling foes along.")));
PutFor(EGloamHeroClass::Tidecaller, MakeSpell(EGloamSpell::SoundingBell, EGloamElement::Force, 1, 0.11f, Numbers(1.5f, 18.f, 6.35f, 900.f, 300.f, 0.f, 0),
	LOCTEXT("SoundingBell", "Sounding Bell"),
	LOCTEXT("SoundingBellBlurb", "Strike a bell over the ground ahead. Its shock staggers foes and rings twice as hard against chilled targets."),
	LOCTEXT("SoundingBell5", "The bell jolts everyone it hits."),
	LOCTEXT("SoundingBell10", "A second toll strikes the same spot at half strength.")));
PutFor(EGloamHeroClass::Tidecaller, MakeSpell(EGloamSpell::Undertow, EGloamElement::Brine, 1, 0.11f, Numbers(0.79f, 20.f, 6.8f, 800.f, 410.f, 2.f, 0),
	LOCTEXT("Undertow", "Undertow"),
	LOCTEXT("UndertowBlurb", "A sinkhole draws nearby foes to its center and lashes them three times."),
	LOCTEXT("Undertow5", "Its first pull weakens foes for 4 seconds."),
	LOCTEXT("Undertow10", "The last lash roots foes for 2 seconds.")));
PutFor(EGloamHeroClass::Tidecaller, MakeSpell(EGloamSpell::FoamMantle, EGloamElement::Brine, 1, 0.11f, Numbers(1.4f, 18.f, 13.f, 0.f, 310.f, 4.f, 0),
	LOCTEXT("FoamMantle", "Foam Mantle"),
	LOCTEXT("FoamMantleBlurb", "Wrap yourself in a ward worth 20% of your health. When it breaks or expires, foam bursts outward and chills foes."),
	LOCTEXT("FoamMantle5", "The ward lasts 2 seconds longer."),
	LOCTEXT("FoamMantle10", "While wrapped, turn enemy shots back.")));
PutFor(EGloamHeroClass::Tidecaller, MakeSpell(EGloamSpell::RimeLattice, EGloamElement::Brine, 1, 0.11f, Numbers(2.12f, 24.f, 8.f, 850.f, 345.f, 2.f, 0),
	LOCTEXT("RimeLattice", "Rime Lattice"),
	LOCTEXT("RimeLatticeBlurb", "Raise a prison of ice that hurts and roots foes on impact."),
	LOCTEXT("RimeLattice5", "Roots last a second longer."),
	LOCTEXT("RimeLattice10", "The prison shatters in a second hit when it thaws.")));
PutFor(EGloamHeroClass::Tidecaller, MakeSpell(EGloamSpell::Moonwell, EGloamElement::Volt, 11, 0.11f, Numbers(0.56f, 36.f, 15.f, 850.f, 335.f, 6.f, 0),
	LOCTEXT("Moonwell", "Moonwell"),
	LOCTEXT("MoonwellBlurb", "Raise a well that jolts foes every 0.6 seconds and mends you while you stand in it."),
	LOCTEXT("Moonwell5", "The well reaches farther."),
	LOCTEXT("Moonwell10", "Each healing pulse grants 3 Tide.")));
PutFor(EGloamHeroClass::Tidecaller, MakeSpell(EGloamSpell::DrowningSky, EGloamElement::Brine, 14, 0.12f, Numbers(1.32f, 48.f, 17.f, 1000.f, 390.f, 0.f, 6),
	LOCTEXT("DrowningSky", "Drowning Sky"),
	LOCTEXT("DrowningSkyBlurb", "Six columns of falling water chase the nearest foe inside a great storm. Each impact chills and staggers."),
	LOCTEXT("DrowningSky5", "Two more columns fall."),
	LOCTEXT("DrowningSky10", "The last column deals double damage and pulls foes in.")));

// Ashsmith
PutFor(EGloamHeroClass::Ashsmith, MakeSpell(EGloamSpell::ForgeBlow, EGloamElement::Ember, 1, 0.10f, Numbers(1.46f, -7.f, 0.53f, 230.f, 0.f, 0.f, 0),
	LOCTEXT("ForgeBlow", "Forge Blow"),
	LOCTEXT("ForgeBlowBlurb", "Hammer a wide arc. Each foe struck adds 7 Heat. The third swing also scorches."),
	LOCTEXT("ForgeBlow5", "Every swing scorches."),
	LOCTEXT("ForgeBlow10", "The third swing mends 5% health if it connects.")));
PutFor(EGloamHeroClass::Ashsmith, MakeSpell(EGloamSpell::Crucible, EGloamElement::Ember, 1, 0.11f, Numbers(1.04f, 20.f, 5.f, 760.f, 235.f, 3.f, 0),
	LOCTEXT("Crucible", "Crucible"),
	LOCTEXT("CrucibleBlurb", "Spill molten iron on a spot. It sears anyone standing there every half second."),
	LOCTEXT("Crucible5", "The iron spreads 30% wider."),
	LOCTEXT("Crucible10", "The first splash roots foes for 1.5 seconds.")));
PutFor(EGloamHeroClass::Ashsmith, MakeSpell(EGloamSpell::CinderFan, EGloamElement::Ember, 1, 0.11f, Numbers(0.89f, 14.f, 2.7f, 900.f, 0.f, 0.f, 5),
	LOCTEXT("CinderFan", "Cinder Fan"),
	LOCTEXT("CinderFanBlurb", "Fling a fan of five coals that scorch what they hit."),
	LOCTEXT("CinderFan5", "Two extra coals."),
	LOCTEXT("CinderFan10", "Each coal passes through a second target.")));
PutFor(EGloamHeroClass::Ashsmith, MakeSpell(EGloamSpell::AnvilDrop, EGloamElement::Force, 1, 0.11f, Numbers(3.75f, 26.f, 7.f, 840.f, 285.f, 0.55f, 0),
	LOCTEXT("AnvilDrop", "Anvil Drop"),
	LOCTEXT("AnvilDropBlurb", "Drop a great anvil after a short pause. The blow staggers and hits scorched targets 50% harder."),
	LOCTEXT("AnvilDrop5", "The fall is faster."),
	LOCTEXT("AnvilDrop10", "Hits near the center always strike critically.")));
PutFor(EGloamHeroClass::Ashsmith, MakeSpell(EGloamSpell::IronApron, EGloamElement::Ember, 1, 0.11f, Numbers(1.5f, 20.f, 13.f, 0.f, 285.f, 4.f, 0),
	LOCTEXT("IronApron", "Iron Apron"),
	LOCTEXT("IronApronBlurb", "Take 45% less damage for 4 seconds. Throw off a ring of sparks when the apron cools."),
	LOCTEXT("IronApron5", "Blocks 60% of damage."),
	LOCTEXT("IronApron10", "The final ring is twice as hot if you took a hit.")));
PutFor(EGloamHeroClass::Ashsmith, MakeSpell(EGloamSpell::Quench, EGloamElement::Brine, 1, 0.11f, Numbers(1.8f, 15.f, 6.f, 0.f, 380.f, 0.f, 0),
	LOCTEXT("Quench", "Quench"),
	LOCTEXT("QuenchBlurb", "Flood the hearth around you. Scorched foes take double damage and release 5 Heat each."),
	LOCTEXT("Quench5", "Also weakens foes by 25% for 4 seconds."),
	LOCTEXT("Quench10", "Each scorched foe quenched mends 3% health, up to 15%.")));
PutFor(EGloamHeroClass::Ashsmith, MakeSpell(EGloamSpell::FurnaceMarch, EGloamElement::Ember, 11, 0.11f, Numbers(0.75f, 35.f, 15.f, 0.f, 290.f, 5.f, 0),
	LOCTEXT("FurnaceMarch", "Furnace March"),
	LOCTEXT("FurnaceMarchBlurb", "March 25% faster, trailing blasts of fire that scorch nearby foes every half second."),
	LOCTEXT("FurnaceMarch5", "The march lasts a second longer."),
	LOCTEXT("FurnaceMarch10", "Every third blast staggers.")));
PutFor(EGloamHeroClass::Ashsmith, MakeSpell(EGloamSpell::WhiteHeat, EGloamElement::Ember, 14, 0.12f, Numbers(8.f, 50.f, 16.f, 0.f, 495.f, 0.7f, 0),
	LOCTEXT("WhiteHeat", "White Heat"),
	LOCTEXT("WhiteHeatBlurb", "Detonate the forge around you after a short pause. Every foe caught in the blast burns."),
	LOCTEXT("WhiteHeat5", "The blast pulls foes in before it lands."),
	LOCTEXT("WhiteHeat10", "The blast leaves hot ground for 3 seconds.")));

// Thornkeeper
PutFor(EGloamHeroClass::Thornkeeper, MakeSpell(EGloamSpell::BriarArrow, EGloamElement::Force, 1, 0.10f, Numbers(1.12f, -4.f, 0.35f, 1450.f, 0.f, 0.f, 1),
	LOCTEXT("BriarArrow", "Briar Arrow"),
	LOCTEXT("BriarArrowBlurb", "Fire a living arrow. It restores 4 Sap and plants a seed that lasts 8 seconds."),
	LOCTEXT("BriarArrow5", "The arrow pierces another foe."),
	LOCTEXT("BriarArrow10", "A fresh seed also weakens its host by 20% for 2 seconds.")));
PutFor(EGloamHeroClass::Thornkeeper, MakeSpell(EGloamSpell::BramblePatch, EGloamElement::Brine, 1, 0.11f, Numbers(0.67f, 16.f, 5.5f, 940.f, 260.f, 4.f, 0),
	LOCTEXT("BramblePatch", "Bramble Patch"),
	LOCTEXT("BramblePatchBlurb", "Raise a bed of thorns that roots foes on entry and cuts them every half second."),
	LOCTEXT("BramblePatch5", "Thorns last 1 second longer."),
	LOCTEXT("BramblePatch10", "Each prick plants a seed.")));
PutFor(EGloamHeroClass::Thornkeeper, MakeSpell(EGloamSpell::SeedBurst, EGloamElement::Ember, 1, 0.11f, Numbers(1.82f, 20.f, 4.2f, 1100.f, 260.f, 0.f, 0),
	LOCTEXT("SeedBurst", "Seed Burst"),
	LOCTEXT("SeedBurstBlurb", "Burst every seed within reach. Each host erupts in flame. With no seeds, hit the ground ahead once."),
	LOCTEXT("SeedBurst5", "Bursts also scorch."),
	LOCTEXT("SeedBurst10", "Every burst is 30% wider.")));
PutFor(EGloamHeroClass::Thornkeeper, MakeSpell(EGloamSpell::SporeFlight, EGloamElement::Volt, 1, 0.11f, Numbers(0.82f, 18.f, 3.8f, 1020.f, 0.f, 0.f, 4),
	LOCTEXT("SporeFlight", "Spore Flight"),
	LOCTEXT("SporeFlightBlurb", "Send a flight of homing spores to sow seeds and jolt nearby foes. An isolated foe draws the whole flight."),
	LOCTEXT("SporeFlight5", "One extra spore."),
	LOCTEXT("SporeFlight10", "Spores root their target for a second.")));
PutFor(EGloamHeroClass::Thornkeeper, MakeSpell(EGloamSpell::Barkskin, EGloamElement::Force, 1, 0.11f, Numbers(0.78f, 18.f, 12.f, 0.f, 300.f, 4.f, 0),
	LOCTEXT("Barkskin", "Barkskin"),
	LOCTEXT("BarkskinBlurb", "Bark turns aside 35% of incoming damage. Blows shake loose a volley of thorns at most twice each second."),
	LOCTEXT("Barkskin5", "Bark lasts 2 seconds longer."),
	LOCTEXT("Barkskin10", "The thorns also plant seeds.")));
PutFor(EGloamHeroClass::Thornkeeper, MakeSpell(EGloamSpell::RootKnot, EGloamElement::Force, 1, 0.11f, Numbers(2.04f, 21.f, 7.f, 940.f, 80.f, 2.2f, 0),
	LOCTEXT("RootKnot", "Root Knot"),
	LOCTEXT("RootKnotBlurb", "Send a root through foes in a line. It holds them fast and plants seeds."),
	LOCTEXT("RootKnot5", "The line grows wider."),
	LOCTEXT("RootKnot10", "Seeded targets take 50% more damage.")));
PutFor(EGloamHeroClass::Thornkeeper, MakeSpell(EGloamSpell::WildOrchard, EGloamElement::Force, 11, 0.11f, Numbers(0.83f, 34.f, 16.f, 950.f, 420.f, 6.f, 0),
	LOCTEXT("WildOrchard", "Wild Orchard"),
	LOCTEXT("WildOrchardBlurb", "Grow a stand of saplings. Every half second it shoots the nearest foe in reach and plants a seed."),
	LOCTEXT("WildOrchard5", "The orchard lasts 2 seconds longer."),
	LOCTEXT("WildOrchard10", "Each hit mends you for 1% health.")));
PutFor(EGloamHeroClass::Thornkeeper, MakeSpell(EGloamSpell::CanopyFall, EGloamElement::Ember, 14, 0.12f, Numbers(5.95f, 46.f, 16.f, 960.f, 410.f, 0.6f, 0),
	LOCTEXT("CanopyFall", "Canopy Fall"),
	LOCTEXT("CanopyFallBlurb", "Drop the burning canopy. Its first tremor draws foes together. Seeded foes take 75% more damage."),
	LOCTEXT("CanopyFall5", "Roots everyone caught for 2 seconds."),
	LOCTEXT("CanopyFall10", "An aftershock hits again for half damage.")));

// Stormrunner
PutFor(EGloamHeroClass::Stormrunner, MakeSpell(EGloamSpell::ArcKnife, EGloamElement::Volt, 1, 0.10f, Numbers(0.79f, -3.f, 0.27f, 185.f, 0.f, 0.f, 0),
	LOCTEXT("ArcKnife", "Arc Knife"),
	LOCTEXT("ArcKnifeBlurb", "Slash with charged knives, restoring 3 Charge per hit. Every third cut jolts."),
	LOCTEXT("ArcKnife5", "Every cut jolts."),
	LOCTEXT("ArcKnife10", "A third cut chains to a second foe.")));
PutFor(EGloamHeroClass::Stormrunner, MakeSpell(EGloamSpell::ForkedSky, EGloamElement::Volt, 1, 0.11f, Numbers(1.9f, 14.f, 2.4f, 950.f, 410.f, 0.f, 4),
	LOCTEXT("ForkedSky", "Forked Sky"),
	LOCTEXT("ForkedSkyBlurb", "A bolt of lightning leaps between up to four foes and jolts them."),
	LOCTEXT("ForkedSky5", "The bolt can leap twice more."),
	LOCTEXT("ForkedSky10", "The final strike always hits critically.")));
PutFor(EGloamHeroClass::Stormrunner, MakeSpell(EGloamSpell::Cloudburst, EGloamElement::Brine, 1, 0.11f, Numbers(1.45f, 18.f, 5.5f, 750.f, 310.f, 0.f, 0),
	LOCTEXT("Cloudburst", "Cloudburst"),
	LOCTEXT("CloudburstBlurb", "Break a rain cloud over a spot. It chills foes. A lightning strike follows half a second later."),
	LOCTEXT("Cloudburst5", "The rain also weakens foes."),
	LOCTEXT("Cloudburst10", "The second strike deals double damage to jolted foes.")));
PutFor(EGloamHeroClass::Stormrunner, MakeSpell(EGloamSpell::FlashLine, EGloamElement::Volt, 1, 0.11f, Numbers(2.07f, 18.f, 5.5f, 610.f, 100.f, 0.23f, 0),
	LOCTEXT("FlashLine", "Flash Line"),
	LOCTEXT("FlashLineBlurb", "Flash through foes in a bolt of lightning. Jolt everything along the line. Walls stop the dash."),
	LOCTEXT("FlashLine5", "Move unharmed through the dash."),
	LOCTEXT("FlashLine10", "A second bolt strikes back along your path.")));
PutFor(EGloamHeroClass::Stormrunner, MakeSpell(EGloamSpell::StaticVeil, EGloamElement::Volt, 1, 0.11f, Numbers(1.24f, 16.f, 12.f, 0.f, 295.f, 3.f, 0),
	LOCTEXT("StaticVeil", "Static Veil"),
	LOCTEXT("StaticVeilBlurb", "Turn back enemy shots, take 30% less damage and release a jolt of lightning as the veil fades."),
	LOCTEXT("StaticVeil5", "The veil lasts 1 second longer."),
	LOCTEXT("StaticVeil10", "Activating the veil restores 20 Charge.")));
PutFor(EGloamHeroClass::Stormrunner, MakeSpell(EGloamSpell::Thunderclap, EGloamElement::Force, 1, 0.11f, Numbers(2.12f, 20.f, 6.f, 0.f, 395.f, 0.f, 0),
	LOCTEXT("Thunderclap", "Thunderclap"),
	LOCTEXT("ThunderclapBlurb", "Break the air around you. Stagger foes and hurl them back. Jolted foes take 60% more damage."),
	LOCTEXT("Thunderclap5", "The blast grows 25% wider."),
	LOCTEXT("Thunderclap10", "Leaves you 30% faster for 3 seconds.")));
PutFor(EGloamHeroClass::Stormrunner, MakeSpell(EGloamSpell::BallLightning, EGloamElement::Volt, 11, 0.11f, Numbers(0.77f, 34.f, 14.f, 950.f, 360.f, 5.f, 0),
	LOCTEXT("BallLightning", "Ball Lightning"),
	LOCTEXT("BallLightningBlurb", "Roll a ball of lightning toward your aim. It shocks nearby foes every half second along the way."),
	LOCTEXT("BallLightning5", "It draws foes inward as it rolls."),
	LOCTEXT("BallLightning10", "The ball bursts for triple damage at the end.")));
PutFor(EGloamHeroClass::Stormrunner, MakeSpell(EGloamSpell::SkyBreak, EGloamElement::Volt, 14, 0.12f, Numbers(1.48f, 44.f, 16.f, 920.f, 0.f, 0.f, 7),
	LOCTEXT("SkyBreak", "Sky Break"),
	LOCTEXT("SkyBreakBlurb", "Rain down seven bolts in quick succession, seeking a new foe each time or striking the same one again."),
	LOCTEXT("SkyBreak5", "Two more bolts fall."),
	LOCTEXT("SkyBreak10", "The last bolt explodes in a circle for double damage.")));

// Gravebinder
PutFor(EGloamHeroClass::Gravebinder, MakeSpell(EGloamSpell::SoulThread, EGloamElement::Volt, 1, 0.10f, Numbers(1.02f, -4.f, 0.41f, 1260.f, 36.f, 0.f, 0),
	LOCTEXT("SoulThread", "Soul Thread"),
	LOCTEXT("SoulThreadBlurb", "Pluck a thread from the nearest foe in a line. Restore 4 Vigil per hit. Every third hit binds a soul."),
	LOCTEXT("SoulThread5", "The thread pierces one extra foe."),
	LOCTEXT("SoulThread10", "Each hit restores 1% health.")));
PutFor(EGloamHeroClass::Gravebinder, MakeSpell(EGloamSpell::WakeFlame, EGloamElement::Ember, 1, 0.11f, Numbers(2.35f, 16.f, 3.f, 920.f, 235.f, 0.f, 0),
	LOCTEXT("WakeFlame", "Wake Flame"),
	LOCTEXT("WakeFlameBlurb", "Kindle a wake fire. Scorched foes burn twice in quick succession."),
	LOCTEXT("WakeFlame5", "The fire spreads 25% wider."),
	LOCTEXT("WakeFlame10", "Every foe the fire kills grants an extra soul.")));
PutFor(EGloamHeroClass::Gravebinder, MakeSpell(EGloamSpell::BoneChime, EGloamElement::Force, 1, 0.11f, Numbers(1.87f, 18.f, 5.f, 0.f, 365.f, 0.f, 0),
	LOCTEXT("BoneChime", "Bone Chime"),
	LOCTEXT("BoneChimeBlurb", "Ring a chime, staggering nearby foes. Bind a soul if anyone hears it."),
	LOCTEXT("BoneChime5", "Weaken all who hear by 20% for 4 seconds."),
	LOCTEXT("BoneChime10", "Bind a second soul on a hit.")));
PutFor(EGloamHeroClass::Gravebinder, MakeSpell(EGloamSpell::PaleRiders, EGloamElement::Force, 1, 0.11f, Numbers(1.06f, 22.f, 7.f, 1050.f, 0.f, 0.f, 3),
	LOCTEXT("PaleRiders", "Pale Riders"),
	LOCTEXT("PaleRidersBlurb", "Three spirits charge through your foes, piercing everything along their paths."),
	LOCTEXT("PaleRiders5", "A fourth spirit joins the charge."),
	LOCTEXT("PaleRiders10", "Each spirit chills those it passes.")));
PutFor(EGloamHeroClass::Gravebinder, MakeSpell(EGloamSpell::Shroud, EGloamElement::Brine, 1, 0.11f, Numbers(0.98f, 18.f, 13.f, 0.f, 325.f, 4.f, 0),
	LOCTEXT("Shroud", "Shroud"),
	LOCTEXT("ShroudBlurb", "Wrap yourself in a shroud worth 25% of your health and chill nearby foes."),
	LOCTEXT("Shroud5", "Gain 25% movement speed for its duration."),
	LOCTEXT("Shroud10", "Bind a soul when the shroud breaks or fades.")));
PutFor(EGloamHeroClass::Gravebinder, MakeSpell(EGloamSpell::MourningPool, EGloamElement::Brine, 1, 0.11f, Numbers(0.54f, 25.f, 8.f, 880.f, 325.f, 4.f, 0),
	LOCTEXT("MourningPool", "Mourning Pool"),
	LOCTEXT("MourningPoolBlurb", "Call up dark water that drains enemies twice a second. Each pulse that hits restores 1% health."),
	LOCTEXT("MourningPool5", "The pool lasts 1 second longer."),
	LOCTEXT("MourningPool10", "The first pulse roots for 2 seconds.")));
PutFor(EGloamHeroClass::Gravebinder, MakeSpell(EGloamSpell::LastRites, EGloamElement::Volt, 11, 0.11f, Numbers(5.65f, 35.f, 12.f, 1100.f, 215.f, 0.f, 0),
	LOCTEXT("LastRites", "Last Rites"),
	LOCTEXT("LastRitesBlurb", "A rite. Spend your souls to strike the weakest foe near your aim. Deals 60% more to a foe below half health."),
	LOCTEXT("LastRites5", "The bolt jolts everyone near its target."),
	LOCTEXT("LastRites10", "A killing blow restores two souls.")));
PutFor(EGloamHeroClass::Gravebinder, MakeSpell(EGloamSpell::FuneralPyre, EGloamElement::Ember, 14, 0.12f, Numbers(5.8f, 46.f, 17.f, 900.f, 400.f, 0.7f, 0),
	LOCTEXT("FuneralPyre", "Funeral Pyre"),
	LOCTEXT("FuneralPyreBlurb", "A rite. Spend your souls to call up a pyre. It draws in foes and scorches them. Each soul adds 10% damage."),
	LOCTEXT("FuneralPyre5", "The pyre erupts again at half damage."),
	LOCTEXT("FuneralPyre10", "Bind one soul for each foe caught, up to three.")));
