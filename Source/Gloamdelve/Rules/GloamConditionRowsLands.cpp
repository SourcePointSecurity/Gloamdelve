// The states of the Salt Stair and the Rootwell, round five. Rows as in GloamConditionRows.cpp. The numbers of the rules that are
// their own stand in GloamConditions.h.
#include "Rules/GloamConditionRows.h"

#define LOCTEXT_NAMESPACE "GloamConditionRowsLands"

void GloamConditionRows::FillLands(TArray<GloamConditions::FRow>& R)
{
	using ERule = GloamConditions::ERule;
	using K = EGloamFoeKind;
	GloamConditions::FRow Row;

	Row = GloamConditions::FRow();
	Row.Id = TEXT("DustWind"); Row.Rule = ERule::DustWind; Row.Biome = EGloamBiome::Salt;
	Row.Name = LOCTEXT("DustWind", "Dust Wind"); Row.After = LOCTEXT("DustWindAfter", "in a dust wind");
	Row.Line = LOCTEXT("DustWindLine", "Nobody sees further than eight steps, neither you nor they.");
	Row.Under = LOCTEXT("DustWindUnder", "The wind has the whole sea bed in its hands today.");
	Row.Mist = FLinearColor(1.2f, 1.1f, 0.9f); Row.Light = FLinearColor(0.86f, 0.84f, 0.78f); Row.Lamp = FLinearColor(1.05f, 0.96f, 0.84f);
	Row.Fog = 2.6f; Row.Lamps = 1.15f; Row.Colour = 0.82f;
	Row.Wake = 0.6f;
	Row.Foes = { { K::KelpHound, 1.8f }, { K::BombRunner, 1.6f }, { K::GlassHeron, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Mirror"); Row.Rule = ERule::Mirror; Row.Biome = EGloamBiome::Salt;
	Row.Name = LOCTEXT("Mirror", "Mirror"); Row.After = LOCTEXT("MirrorAfter", "under a film of water");
	Row.Line = LOCTEXT("MirrorLine", "A film of water lies on the salt. Whoever stands in it is wet.");
	Row.Under = LOCTEXT("MirrorUnder", "The sky is under your feet.");
	Row.Mist = FLinearColor(0.9f, 1.05f, 1.15f); Row.Light = FLinearColor(0.96f, 1.02f, 1.08f); Row.Lamp = FLinearColor(1.f, 1.f, 1.02f);
	Row.Fog = 0.8f; Row.Lamps = 1.f; Row.Colour = 1.12f;
	Row.Soak = EGloamSoak::Water; Row.SoakShare = 0.3f; Row.bSoakRooms = false;
	Row.Foes = { { K::MirrorEelet, 2.f }, { K::GlassHeron, 1.6f }, { K::DrownedDiver, 1.5f }, { K::RustBoar, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("NightFrost"); Row.Rule = ERule::NightFrost; Row.Biome = EGloamBiome::Salt;
	Row.Name = LOCTEXT("NightFrost", "Night Frost"); Row.After = LOCTEXT("NightFrostAfter", "after a night of frost");
	Row.Line = LOCTEXT("NightFrostLine", "The cold has gone into the crust. It holds twice as long.");
	Row.Under = LOCTEXT("NightFrostUnder", "It rings when you walk on it.");
	Row.Mist = FLinearColor(0.78f, 0.92f, 1.25f); Row.Light = FLinearColor(0.72f, 0.86f, 1.2f); Row.Lamp = FLinearColor(0.9f, 0.96f, 1.1f);
	Row.Fog = 1.1f; Row.Lamps = 1.2f; Row.Colour = 0.86f;
	Row.Hazards = 0.7f;
	Row.Foes = { { K::LanternCrab, 1.8f }, { K::GlassUrchin, 1.7f }, { K::CinderMoth, 0.5f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("InBud"); Row.Rule = ERule::InBud; Row.Biome = EGloamBiome::Rootwell;
	Row.Name = LOCTEXT("InBud", "In Bud"); Row.After = LOCTEXT("InBudAfter", "in bud");
	Row.Line = LOCTEXT("InBudLine", "The buds are open. Each heals a scratch, for whoever comes first.");
	Row.Under = LOCTEXT("InBudUnder", "They turn to you when you pass.");
	Row.Mist = FLinearColor(0.95f, 1.15f, 0.9f); Row.Light = FLinearColor(1.f, 1.08f, 0.92f); Row.Lamp = FLinearColor(0.95f, 1.05f, 0.92f);
	Row.Fog = 0.9f; Row.Lamps = 1.15f; Row.Colour = 1.14f;
	Row.Foes = { { K::CinderMoth, 1.9f }, { K::BellJelly, 1.6f }, { K::Swellcap, 1.5f }, { K::WickPriest, 0.6f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("Drought"); Row.Rule = ERule::Drought; Row.Biome = EGloamBiome::Rootwell;
	Row.Name = LOCTEXT("Drought", "Drought"); Row.After = LOCTEXT("DroughtAfter", "in a drought");
	Row.Line = LOCTEXT("DroughtLine", "The roots are dry as straw. One spark is enough.");
	Row.Under = LOCTEXT("DroughtUnder", "It creaks with thirst from top to bottom.");
	Row.Mist = FLinearColor(1.2f, 1.02f, 0.8f); Row.Light = FLinearColor(1.1f, 1.f, 0.84f); Row.Lamp = FLinearColor(1.08f, 0.94f, 0.8f);
	Row.Fog = 0.7f; Row.Lamps = 1.f; Row.Colour = 0.9f;
	Row.Soak = EGloamSoak::Weed; Row.SoakShare = 0.14f; Row.bSoakRooms = false;
	Row.Foes = { { K::RustBoar, 1.7f }, { K::WickAngler, 1.7f }, { K::BellJelly, 0.5f }, { K::GutterEel, 0.5f } };
	R.Add(Row);

	Row = GloamConditions::FRow();
	Row.Id = TEXT("RootWar"); Row.Rule = ERule::RootWar; Row.Biome = EGloamBiome::Rootwell;
	Row.Name = LOCTEXT("RootWar", "Root War"); Row.After = LOCTEXT("RootWarAfter", "at war with itself");
	Row.Line = LOCTEXT("RootWarLine", "Two roots want the same well. Their doors change twice as often.");
	Row.Under = LOCTEXT("RootWarUnder", "Stay clear of what is growing.");
	Row.Mist = FLinearColor(1.08f, 0.92f, 0.88f); Row.Light = FLinearColor(1.02f, 0.94f, 0.9f); Row.Lamp = FLinearColor(1.06f, 0.92f, 0.84f);
	Row.Fog = 1.15f; Row.Lamps = 0.92f; Row.Colour = 1.04f;
	Row.Hazards = 1.4f;
	Row.Foes = { { K::RustBoar, 1.8f }, { K::ShieldBailiff, 1.6f }, { K::GutterEel, 1.5f }, { K::StarOwl, 0.6f } };
	R.Add(Row);
}

#undef LOCTEXT_NAMESPACE
