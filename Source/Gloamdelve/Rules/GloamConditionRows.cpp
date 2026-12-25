// Written by Paper/hatches/make_rows.py from Tables/r5_conditions.txt. Change the table, not this file.
#include "Rules/GloamConditionRows.h"

#define LOCTEXT_NAMESPACE "GloamConditions"

void GloamConditionRows::Fill(TArray<GloamConditions::FRow>& R)
{
	using ERule = GloamConditions::ERule;
	using K = EGloamFoeKind;
	GloamConditions::FRow Row;

	Row = GloamConditions::FRow();
	Row.Id = TEXT("LowWater"); Row.Rule = ERule::LowWater; Row.Biome = EGloamBiome::DrownedHalls;
	Row.Name = LOCTEXT("LowWater", "Low Water"); Row.After = LOCTEXT("LowWaterAfter", "at low water");
	Row.Line = LOCTEXT("LowWaterLine", "The halls are dry. Two rooms that are hidden elsewhere lie bare.");
	Row.Under = LOCTEXT("LowWaterUnder", "The water has gone out. Look what it left.");
	Row.Mist = FLinearColor(1.25f, 1.02f, 0.8f); Row.Light = FLinearColor(1.1f, 1.f, 0.86f); Row.Lamp = FLinearColor(1.05f, 1.f, 0.92f);
	Row.Fog = 0.7f; Row.Lamps = 1.1f; Row.Colour = 0.94f;
	Row.BareRooms = 2;
	Row.Foes = { { K::BrassUsher, 1.8f }, { K::ShieldBailiff, 1.6f }, { K::Siltling, 1.5f }, { K::BellJelly, 0.25f }, { K::DrownedDiver, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("HighWater"); Row.Rule = ERule::HighWater; Row.Biome = EGloamBiome::DrownedHalls;
	Row.Name = LOCTEXT("HighWater", "High Water"); Row.After = LOCTEXT("HighWaterAfter", "at high water");
	Row.Line = LOCTEXT("HighWaterLine", "Half the rooms stand knee-deep. You wade 12% slower there, and so do foes that are not large.");
	Row.Under = LOCTEXT("HighWaterUnder", "Knee-deep, and rising no further. Probably.");
	Row.Mist = FLinearColor(0.8f, 1.1f, 1.25f); Row.Light = FLinearColor(0.86f, 1.f, 1.12f); Row.Lamp = FLinearColor(1.f, 1.f, 1.f);
	Row.Fog = 1.3f; Row.Lamps = 0.92f; Row.Colour = 1.f;
	Row.HeroPace = 0.88f; Row.FoePace = 0.88f; Row.bLargeWade = true; Row.Soak = EGloamSoak::Water; Row.SoakShare = 0.5f;
	Row.Foes = { { K::BellJelly, 2.4f }, { K::DrownedDiver, 2.f }, { K::LanternCrab, 1.8f }, { K::BrassUsher, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Silted"); Row.Rule = ERule::Silted; Row.Biome = EGloamBiome::DrownedHalls;
	Row.Name = LOCTEXT("Silted", "Silted Up"); Row.After = LOCTEXT("SiltedAfter", "silted up");
	Row.Line = LOCTEXT("SiltedLine", "One passage in five is filled. Three blows open it.");
	Row.Under = LOCTEXT("SiltedUnder", "Somebody will have to dig, and it is you.");
	Row.Mist = FLinearColor(1.3f, 1.05f, 0.7f); Row.Light = FLinearColor(1.05f, 0.96f, 0.84f); Row.Lamp = FLinearColor(1.f, 0.92f, 0.78f);
	Row.Fog = 1.55f; Row.Lamps = 0.95f; Row.Colour = 0.86f;
	Row.Foes = { { K::Siltling, 2.2f }, { K::RustBoar, 1.8f }, { K::Swellcap, 1.5f }, { K::GlassHeron, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("InFlower"); Row.Rule = ERule::InFlower; Row.Biome = EGloamBiome::KelpGardens;
	Row.Name = LOCTEXT("InFlower", "In Flower"); Row.After = LOCTEXT("InFlowerAfter", "in flower");
	Row.Line = LOCTEXT("InFlowerLine", "Pollen hangs in the air. It hides you, and it hides them.");
	Row.Under = LOCTEXT("InFlowerUnder", "Everything is in flower. Breathe shallowly.");
	Row.Mist = FLinearColor(1.35f, 1.1f, 0.95f); Row.Light = FLinearColor(1.14f, 1.02f, 0.86f); Row.Lamp = FLinearColor(1.1f, 1.f, 0.8f);
	Row.Fog = 1.75f; Row.Lamps = 1.05f; Row.Colour = 1.14f;
	Row.Wake = 0.6f;
	Row.Foes = { { K::Swellcap, 2.2f }, { K::StarOwl, 1.6f }, { K::BellJelly, 1.6f }, { K::GlassHeron, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("DyingBack"); Row.Rule = ERule::DyingBack; Row.Biome = EGloamBiome::KelpGardens;
	Row.Name = LOCTEXT("DyingBack", "Dying Back"); Row.After = LOCTEXT("DyingBackAfter", "dying back");
	Row.Line = LOCTEXT("DyingBackLine", "Dry kelp lies in heaps. One spark, and it burns from heap to heap.");
	Row.Under = LOCTEXT("DyingBackUnder", "Dry kelp everywhere. Mind the lamps.");
	Row.Mist = FLinearColor(1.4f, 1.f, 0.6f); Row.Light = FLinearColor(1.15f, 0.95f, 0.72f); Row.Lamp = FLinearColor(1.1f, 0.9f, 0.66f);
	Row.Fog = 0.85f; Row.Lamps = 1.f; Row.Colour = 0.8f;
	Row.Soak = EGloamSoak::Weed; Row.SoakShare = 0.12f; Row.bSoakRooms = false;
	Row.Foes = { { K::KelpHound, 1.9f }, { K::WickAngler, 1.8f }, { K::GlassUrchin, 1.4f }, { K::GutterEel, 0.5f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Overgrown"); Row.Rule = ERule::Overgrown; Row.Biome = EGloamBiome::KelpGardens;
	Row.Name = LOCTEXT("Overgrown", "Overgrown"); Row.After = LOCTEXT("OvergrownAfter", "overgrown");
	Row.Line = LOCTEXT("OvergrownLine", "Curtains of kelp hang in the doorways. Nobody sees through them until they are cut.");
	Row.Under = LOCTEXT("OvergrownUnder", "It has not been cut for years.");
	Row.Mist = FLinearColor(0.75f, 1.15f, 0.9f); Row.Light = FLinearColor(0.8f, 1.05f, 0.85f); Row.Lamp = FLinearColor(0.9f, 1.05f, 0.9f);
	Row.Fog = 1.2f; Row.Lamps = 0.8f; Row.Colour = 1.1f;
	Row.Foes = { { K::GutterEel, 2.f }, { K::KelpHound, 1.8f }, { K::TideCantor, 1.5f }, { K::GlassHeron, 0.5f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("GoneCold"); Row.Rule = ERule::GoneCold; Row.Biome = EGloamBiome::BoilerDeeps;
	Row.Name = LOCTEXT("GoneCold", "Gone Cold"); Row.After = LOCTEXT("GoneColdAfter", "gone cold");
	Row.Line = LOCTEXT("GoneColdLine", "The vents rest and the furnaces are out. It is dark.");
	Row.Under = LOCTEXT("GoneColdUnder", "The fires are out. That was not in the plan.");
	Row.Mist = FLinearColor(0.45f, 0.85f, 1.6f); Row.Light = FLinearColor(0.66f, 0.88f, 1.28f); Row.Lamp = FLinearColor(0.66f, 0.86f, 1.2f);
	Row.Fog = 1.15f; Row.Lamps = 0.58f; Row.Colour = 0.7f;
	Row.Hazards = 0.f;
	Row.Foes = { { K::BrassUsher, 1.9f }, { K::DrownedDiver, 1.7f }, { K::BombRunner, 0.6f }, { K::CinderMoth, 0.25f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Overpressure"); Row.Rule = ERule::Overpressure; Row.Biome = EGloamBiome::BoilerDeeps;
	Row.Name = LOCTEXT("Overpressure", "Overpressure"); Row.After = LOCTEXT("OverpressureAfter", "under too much pressure");
	Row.Line = LOCTEXT("OverpressureLine", "The vents blow twice as often. A valve gives ten seconds of peace.");
	Row.Under = LOCTEXT("OverpressureUnder", "All needles are in the red. There are valves.");
	Row.Mist = FLinearColor(1.25f, 0.9f, 0.8f); Row.Light = FLinearColor(1.15f, 0.92f, 0.84f); Row.Lamp = FLinearColor(1.15f, 0.85f, 0.72f);
	Row.Fog = 1.35f; Row.Lamps = 1.08f; Row.Colour = 1.05f;
	Row.Hazards = 2.f;
	Row.Foes = { { K::WickPriest, 1.8f }, { K::BombRunner, 1.7f }, { K::BrassUsher, 1.3f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Leaking"); Row.Rule = ERule::Leaking; Row.Biome = EGloamBiome::BoilerDeeps;
	Row.Name = LOCTEXT("Leaking", "Leaking"); Row.After = LOCTEXT("LeakingAfter", "leaking oil");
	Row.Line = LOCTEXT("LeakingLine", "Oil lies on one cell in eight. It burns, and it comes back.");
	Row.Under = LOCTEXT("LeakingUnder", "There is oil on the floor. Mind your sparks.");
	Row.Mist = FLinearColor(0.9f, 0.8f, 0.72f); Row.Light = FLinearColor(0.94f, 0.9f, 0.86f); Row.Lamp = FLinearColor(1.f, 0.9f, 0.74f);
	Row.Fog = 1.1f; Row.Lamps = 0.88f; Row.Colour = 0.86f;
	Row.Soak = EGloamSoak::Oil; Row.SoakShare = 0.125f; Row.bSoakRooms = false;
	Row.Foes = { { K::BombRunner, 2.f }, { K::CinderMoth, 2.f }, { K::WickAngler, 1.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Singing"); Row.Rule = ERule::Singing; Row.Biome = EGloamBiome::GlassReef;
	Row.Name = LOCTEXT("Singing", "Singing"); Row.After = LOCTEXT("SingingAfter", "where the glass sings");
	Row.Line = LOCTEXT("SingingLine", "Volt runs on from crystal to crystal, and every one it reaches strikes.");
	Row.Under = LOCTEXT("SingingUnder", "The crystals hum before they strike.");
	Row.Mist = FLinearColor(1.f, 0.85f, 1.35f); Row.Light = FLinearColor(1.f, 0.92f, 1.18f); Row.Lamp = FLinearColor(0.92f, 0.86f, 1.22f);
	Row.Fog = 0.95f; Row.Lamps = 1.f; Row.Colour = 1.12f;
	Row.Foes = { { K::ChimeTender, 2.f }, { K::InkRay, 1.6f }, { K::MirrorEelet, 1.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Broken"); Row.Rule = ERule::Broken; Row.Biome = EGloamBiome::GlassReef;
	Row.Name = LOCTEXT("Broken", "Broken"); Row.After = LOCTEXT("BrokenAfter", "broken to pieces");
	Row.Line = LOCTEXT("BrokenLine", "Shards lie everywhere. Behind one wall more there is a room.");
	Row.Under = LOCTEXT("BrokenUnder", "Something large came through here.");
	Row.Mist = FLinearColor(1.05f, 1.05f, 1.05f); Row.Light = FLinearColor(1.02f, 1.02f, 1.02f); Row.Lamp = FLinearColor(1.f, 0.96f, 0.9f);
	Row.Fog = 0.8f; Row.Lamps = 0.94f; Row.Colour = 0.88f;
	Row.MoreSecrets = 1;
	Row.Foes = { { K::GlassUrchin, 2.2f }, { K::LanternCrab, 1.9f }, { K::ShieldBailiff, 1.5f }, { K::MirrorEelet, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Milky"); Row.Rule = ERule::Milky; Row.Biome = EGloamBiome::GlassReef;
	Row.Name = LOCTEXT("Milky", "Milky"); Row.After = LOCTEXT("MilkyAfter", "in milk-white fog");
	Row.Line = LOCTEXT("MilkyLine", "You see hardly a room's length. Crystals glow when somebody is near.");
	Row.Under = LOCTEXT("MilkyUnder", "Watch the crystals, not the fog.");
	Row.Mist = FLinearColor(1.6f, 1.6f, 1.55f); Row.Light = FLinearColor(0.95f, 1.f, 1.05f); Row.Lamp = FLinearColor(0.86f, 0.95f, 1.05f);
	Row.Fog = 2.6f; Row.Lamps = 0.86f; Row.Colour = 0.7f;
	Row.Wake = 0.75f;
	Row.Foes = { { K::InkRay, 1.9f }, { K::BellJelly, 1.9f }, { K::GlassHeron, 1.5f }, { K::WickAngler, 0.5f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Stopped"); Row.Rule = ERule::Stopped; Row.Biome = EGloamBiome::StarVault;
	Row.Name = LOCTEXT("Stopped", "Stopped"); Row.After = LOCTEXT("StoppedAfter", "stopped");
	Row.Line = LOCTEXT("StoppedLine", "Whatever is made of brass stands still until it is struck.");
	Row.Under = LOCTEXT("StoppedUnder", "Nothing ticks. Do not be the one who winds it.");
	Row.Mist = FLinearColor(0.9f, 0.95f, 1.1f); Row.Light = FLinearColor(0.92f, 0.95f, 1.05f); Row.Lamp = FLinearColor(0.9f, 0.95f, 1.05f);
	Row.Fog = 0.9f; Row.Lamps = 0.84f; Row.Colour = 0.74f;
	Row.Hazards = 0.6f;
	Row.Foes = { { K::BrassUsher, 3.f }, { K::ChimeTender, 2.2f }, { K::StarOwl, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Turning"); Row.Rule = ERule::Turning; Row.Biome = EGloamBiome::StarVault;
	Row.Name = LOCTEXT("Turning", "Turning"); Row.After = LOCTEXT("TurningAfter", "with its lights turning");
	Row.Line = LOCTEXT("TurningLine", "Beams of light go round and dazzle whoever they find.");
	Row.Under = LOCTEXT("TurningUnder", "The lights go round. Go with them.");
	Row.Mist = FLinearColor(1.1f, 1.f, 0.95f); Row.Light = FLinearColor(1.12f, 1.04f, 0.94f); Row.Lamp = FLinearColor(1.15f, 1.05f, 0.9f);
	Row.Fog = 1.45f; Row.Lamps = 1.08f; Row.Colour = 1.05f;
	Row.Foes = { { K::StarOwl, 2.f }, { K::MirrorEelet, 1.7f }, { K::InkRay, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("FallenStar"); Row.Rule = ERule::FallenStar; Row.Biome = EGloamBiome::StarVault;
	Row.Name = LOCTEXT("FallenStar", "Fallen Star"); Row.After = LOCTEXT("FallenStarAfter", "where a star came down");
	Row.Line = LOCTEXT("FallenStarLine", "In one room a star came down. It still burns, and something lies in it.");
	Row.Under = LOCTEXT("FallenStarUnder", "One of them fell. It is still hot.");
	Row.Mist = FLinearColor(1.4f, 0.92f, 0.8f); Row.Light = FLinearColor(1.14f, 0.94f, 0.86f); Row.Lamp = FLinearColor(1.12f, 0.88f, 0.76f);
	Row.Fog = 1.1f; Row.Lamps = 0.96f; Row.Colour = 1.05f;
	Row.Foes = { { K::CinderMoth, 2.2f }, { K::WickPriest, 1.9f }, { K::GlassHeron, 1.4f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("InkFlood"); Row.Rule = ERule::InkFlood; Row.Biome = EGloamBiome::InkArchive;
	Row.Name = LOCTEXT("InkFlood", "Ink Flood"); Row.After = LOCTEXT("InkFloodAfter", "ankle-deep in ink");
	Row.Line = LOCTEXT("InkFloodLine", "Ink stands ankle-deep and slows everybody by a tenth.");
	Row.Under = LOCTEXT("InkFloodUnder", "Mind the hem of your coat.");
	Row.Mist = FLinearColor(0.55f, 0.5f, 0.95f); Row.Light = FLinearColor(0.84f, 0.84f, 1.1f); Row.Lamp = FLinearColor(0.92f, 0.9f, 1.05f);
	Row.Fog = 1.2f; Row.Lamps = 0.84f; Row.Colour = 0.8f;
	Row.HeroPace = 0.9f; Row.FoePace = 0.9f; Row.Soak = EGloamSoak::Ink; Row.SoakShare = 0.6f;
	Row.Foes = { { K::InkRay, 2.4f }, { K::DrownedDiver, 1.8f }, { K::CinderMoth, 0.4f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Burnt"); Row.Rule = ERule::Burnt; Row.Biome = EGloamBiome::InkArchive;
	Row.Name = LOCTEXT("Burnt", "Burned Out"); Row.After = LOCTEXT("BurntAfter", "burned out");
	Row.Line = LOCTEXT("BurntLine", "Ash and embers. Shelves let go of their books by themselves.");
	Row.Under = LOCTEXT("BurntUnder", "What burns twice is not much of a book.");
	Row.Mist = FLinearColor(1.5f, 0.95f, 0.65f); Row.Light = FLinearColor(1.12f, 0.92f, 0.78f); Row.Lamp = FLinearColor(1.2f, 0.82f, 0.58f);
	Row.Fog = 1.5f; Row.Lamps = 0.9f; Row.Colour = 0.72f;
	Row.Foes = { { K::CinderMoth, 2.4f }, { K::WickPriest, 2.f }, { K::Swellcap, 1.4f }, { K::InkRay, 0.4f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("GoodOrder"); Row.Rule = ERule::GoodOrder; Row.Biome = EGloamBiome::InkArchive;
	Row.Name = LOCTEXT("GoodOrder", "In Good Order"); Row.After = LOCTEXT("GoodOrderAfter", "in good order");
	Row.Line = LOCTEXT("GoodOrderLine", "All lamps are lit, and those who live here make their rounds.");
	Row.Under = LOCTEXT("GoodOrderUnder", "Somebody has been tidying. They are still at it.");
	Row.Mist = FLinearColor(1.05f, 1.f, 0.92f); Row.Light = FLinearColor(1.06f, 1.02f, 0.95f); Row.Lamp = FLinearColor(1.1f, 1.02f, 0.9f);
	Row.Fog = 0.7f; Row.Lamps = 1.3f; Row.Colour = 1.05f;
	Row.Wake = 0.9f;
	Row.Foes = { { K::BrassUsher, 2.f }, { K::ShieldBailiff, 2.f }, { K::ChimeTender, 1.6f }, { K::Siltling, 0.5f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Thaw"); Row.Rule = ERule::Thaw; Row.Biome = EGloamBiome::FrostedPumps;
	Row.Name = LOCTEXT("Thaw", "Thaw"); Row.After = LOCTEXT("ThawAfter", "in the thaw");
	Row.Line = LOCTEXT("ThawLine", "The ice has turned to water. Volt runs through all of it.");
	Row.Under = LOCTEXT("ThawUnder", "Drip, drip, drip.");
	Row.Mist = FLinearColor(1.f, 1.05f, 1.f); Row.Light = FLinearColor(1.06f, 1.03f, 0.98f); Row.Lamp = FLinearColor(1.08f, 1.02f, 0.94f);
	Row.Fog = 1.4f; Row.Lamps = 1.05f; Row.Colour = 1.05f;
	Row.Hazards = 0.6f; Row.Soak = EGloamSoak::Water; Row.SoakShare = 0.45f;
	Row.Foes = { { K::DrownedDiver, 2.f }, { K::LanternCrab, 1.8f }, { K::TideCantor, 1.4f }, { K::GlassUrchin, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("DeepFreeze"); Row.Rule = ERule::DeepFreeze; Row.Biome = EGloamBiome::FrostedPumps;
	Row.Name = LOCTEXT("DeepFreeze", "Deep Freeze"); Row.After = LOCTEXT("DeepFreezeAfter", "in deep frost");
	Row.Line = LOCTEXT("DeepFreezeLine", "You slide, on every floor. Foes are a tenth slower, and so are their blows.");
	Row.Under = LOCTEXT("DeepFreezeUnder", "Glass-hard, all of it. Turn early.");
	Row.Mist = FLinearColor(0.8f, 1.05f, 1.4f); Row.Light = FLinearColor(0.86f, 1.f, 1.18f); Row.Lamp = FLinearColor(0.84f, 0.96f, 1.15f);
	Row.Fog = 0.9f; Row.Lamps = 0.95f; Row.Colour = 0.84f;
	Row.FoePace = 0.9f; Row.Hazards = 1.25f;
	Row.Foes = { { K::KelpHound, 1.7f }, { K::GlassUrchin, 1.8f }, { K::GlassHeron, 1.7f }, { K::DrownedDiver, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("PumpsRunning"); Row.Rule = ERule::PumpsRunning; Row.Biome = EGloamBiome::FrostedPumps;
	Row.Name = LOCTEXT("PumpsRunning", "Pumps Running"); Row.After = LOCTEXT("PumpsRunningAfter", "with the pumps running");
	Row.Line = LOCTEXT("PumpsRunningLine", "Currents run through the passages and carry whoever stands in them.");
	Row.Under = LOCTEXT("PumpsRunningUnder", "The pumps run. Let them carry you.");
	Row.Mist = FLinearColor(0.9f, 1.05f, 1.15f); Row.Light = FLinearColor(0.95f, 1.02f, 1.08f); Row.Lamp = FLinearColor(1.f, 0.98f, 1.f);
	Row.Fog = 1.15f; Row.Lamps = 1.05f; Row.Colour = 1.f;
	Row.Foes = { { K::BombRunner, 1.9f }, { K::RustBoar, 1.8f }, { K::BrassUsher, 1.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("LampsLit"); Row.Rule = ERule::LampsLit; Row.Biome = EGloamBiome::Town;
	Row.Name = LOCTEXT("LampsLit", "Lamps Lit"); Row.After = LOCTEXT("LampsLitAfter", "with all lamps lit");
	Row.Line = LOCTEXT("LampsLitLine", "All lamps burn. In their light foes notice you a fifth later, and some cannot bear it.");
	Row.Under = LOCTEXT("LampsLitUnder", "Every lamp is lit, and nobody lit them.");
	Row.Mist = FLinearColor(1.1f, 0.98f, 0.82f); Row.Light = FLinearColor(1.08f, 1.f, 0.88f); Row.Lamp = FLinearColor(1.1f, 0.96f, 0.8f);
	Row.Fog = 0.8f; Row.Lamps = 1.35f; Row.Colour = 1.08f;
	Row.Foes = { { K::WaxDancer, 1.9f }, { K::ShieldBailiff, 1.6f }, { K::TinWarden, 1.4f }, { K::StarOwl, 0.5f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("LampsOut"); Row.Rule = ERule::LampsOut; Row.Biome = EGloamBiome::Town;
	Row.Name = LOCTEXT("LampsOut", "Lamps Out"); Row.After = LOCTEXT("LampsOutAfter", "with all lamps out");
	Row.Line = LOCTEXT("LampsOutLine", "It is dark. Each lamp you light burns for a minute and keeps some of them away.");
	Row.Under = LOCTEXT("LampsOutUnder", "The lamps are cold, but there is oil in them.");
	Row.Mist = FLinearColor(0.7f, 0.85f, 1.3f); Row.Light = FLinearColor(0.72f, 0.86f, 1.2f); Row.Lamp = FLinearColor(0.85f, 0.92f, 1.1f);
	Row.Fog = 1.25f; Row.Lamps = 0.42f; Row.Colour = 0.78f;
	Row.Foes = { { K::StarOwl, 2.f }, { K::WickPriest, 1.8f }, { K::KelpHound, 1.6f }, { K::WaxDancer, 0.4f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("CrackedBell"); Row.Rule = ERule::CrackedBell; Row.Biome = EGloamBiome::Town;
	Row.Name = LOCTEXT("CrackedBell", "Cracked Bell"); Row.After = LOCTEXT("CrackedBellAfter", "under a cracked bell");
	Row.Line = LOCTEXT("CrackedBellLine", "The bell above leaks. The water spreads from street to street.");
	Row.Under = LOCTEXT("CrackedBellUnder", "It comes through the glass. Slowly, so far.");
	Row.Mist = FLinearColor(0.85f, 1.05f, 1.2f); Row.Light = FLinearColor(0.9f, 1.f, 1.1f); Row.Lamp = FLinearColor(0.95f, 1.f, 1.05f);
	Row.Fog = 1.35f; Row.Lamps = 0.92f; Row.Colour = 0.92f;
	Row.Hazards = 1.5f; Row.Soak = EGloamSoak::Water; Row.SoakShare = 0.1f; Row.bSoakRooms = false;
	Row.Foes = { { K::DrownedDiver, 2.4f }, { K::KelpHound, 1.6f }, { K::RustBoar, 1.5f }, { K::CinderMoth, 0.5f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Dreaming"); Row.Rule = ERule::Dreaming; Row.Biome = EGloamBiome::Maw;
	Row.Name = LOCTEXT("Dreaming", "Dreaming"); Row.After = LOCTEXT("DreamingAfter", "deep in a dream");
	Row.Line = LOCTEXT("DreamingLine", "It breathes only every 35 seconds, and it dreams.");
	Row.Under = LOCTEXT("DreamingUnder", "It is far away. Let it be.");
	Row.Mist = FLinearColor(1.05f, 0.9f, 1.3f); Row.Light = FLinearColor(1.f, 0.9f, 1.16f); Row.Lamp = FLinearColor(0.95f, 0.88f, 1.18f);
	Row.Fog = 1.25f; Row.Lamps = 0.9f; Row.Colour = 0.9f;
	Row.Wake = 0.85f;
	Row.Foes = { { K::Dreamcalf, 2.f }, { K::BellJelly, 1.8f }, { K::InkRay, 1.5f }, { K::GutterEel, 0.7f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Restless"); Row.Rule = ERule::Restless; Row.Biome = EGloamBiome::Maw;
	Row.Name = LOCTEXT("Restless", "Restless"); Row.After = LOCTEXT("RestlessAfter", "and restless");
	Row.Line = LOCTEXT("RestlessLine", "Every noise carries twice as far. Whoever is woken wakes more.");
	Row.Under = LOCTEXT("RestlessUnder", "It turns over. Tread softly.");
	Row.Mist = FLinearColor(1.15f, 0.95f, 0.9f); Row.Light = FLinearColor(1.06f, 0.96f, 0.92f); Row.Lamp = FLinearColor(1.05f, 0.92f, 0.86f);
	Row.Fog = 1.f; Row.Lamps = 1.f; Row.Colour = 1.05f;
	Row.Foes = { { K::ClingLamprey, 1.9f }, { K::PearlDigger, 1.6f }, { K::GutterEel, 1.5f }, { K::Dreamcalf, 0.5f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Feverish"); Row.Rule = ERule::Feverish; Row.Biome = EGloamBiome::Maw;
	Row.Name = LOCTEXT("Feverish", "Feverish"); Row.After = LOCTEXT("FeverishAfter", "in a fever");
	Row.Line = LOCTEXT("FeverishLine", "Steam bursts from the floor, and fire hurts everybody 15% more.");
	Row.Under = LOCTEXT("FeverishUnder", "It is too warm in here for both of you.");
	Row.Mist = FLinearColor(1.55f, 0.8f, 0.7f); Row.Light = FLinearColor(1.18f, 0.9f, 0.82f); Row.Lamp = FLinearColor(1.2f, 0.84f, 0.7f);
	Row.Fog = 1.6f; Row.Lamps = 1.05f; Row.Colour = 1.12f;
	Row.Hazards = 1.3f;
	Row.Foes = { { K::Swellcap, 1.8f }, { K::WickAngler, 1.8f }, { K::LanternCrab, 1.5f }, { K::BellJelly, 0.6f } };
	R.Add(Row);
}

#undef LOCTEXT_NAMESPACE
