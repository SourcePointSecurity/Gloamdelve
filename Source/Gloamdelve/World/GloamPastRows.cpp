// Written by Paper/hatches/make_rows.py from Tables/r5_pasts.txt. Change the table, not this file.
#include "World/GloamPastRows.h"

#define LOCTEXT_NAMESPACE "GloamPasts"

void GloamPastRows::Fill(TArray<GloamPasts::FRow>& R)
{
	using K = EGloamFoeKind;
	using EFind = GloamPasts::EFind;
	using EWay = GloamPasts::EWay;
	using EGive = GloamPasts::EGive;
	using EManner = GloamPasts::EManner;

	// ---- A Wedding
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("Wedding"); Row.Name = LOCTEXT("Wedding", "A Wedding"); Row.Manner = EManner::Pairs;
		Row.Words.Add(LOCTEXT("WeddingWord1", "Unlucky"));
		Row.Words.Add(LOCTEXT("WeddingWord2", "Salted"));
		Row.Words.Add(LOCTEXT("WeddingWord3", "Late"));
		Row.Words.Add(LOCTEXT("WeddingWord4", "Drowned"));
		Row.Words.Add(LOCTEXT("WeddingWord5", "Second"));
		Row.Words.Add(LOCTEXT("WeddingWord6", "Silent"));
		Row.Nouns.Add(LOCTEXT("WeddingNoun1", "Feast"));
		Row.Nouns.Add(LOCTEXT("WeddingNoun2", "Wedding"));
		Row.Nouns.Add(LOCTEXT("WeddingNoun3", "Toast"));
		Row.Nouns.Add(LOCTEXT("WeddingNoun4", "Vow"));
		Row.Foes = { K::DrownedDiver, K::TideCantor, K::WaxDancer, K::BellJelly };
		Row.Loot = { EGloamSlot::RingLeft, EGloamSlot::RingRight };
		Row.Clues.Add({ EWay::Ring, TEXT("SM_Halls_Table"), TEXT("SM_Moor_Seat"), 6, LOCTEXT("WeddingClue1", "The table is laid. All the glasses are full of water.") });
		Row.Clues.Add({ EWay::Pair, TEXT("SM_Moor_Seat"), TEXT("SM_HeldTideGlobe"), 1, LOCTEXT("WeddingClue2", "Two chairs face each other. One is still pushed back.") });
		Row.Clues.Add({ EWay::Row, TEXT("SM_SeatRow"), TEXT("SM_Harbour_Plant_Lampbloom"), 3, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_Moor_Gramophone"), TEXT("SM_Harbour_Pot_Round"), 2, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_SpecimenCrate"), TEXT("SM_LootSatchel"), 4, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Pair, TEXT("SM_LanternStand"), TEXT("SM_Harbour_Plant_Fern"), 2, FText::GetEmpty() });
		Row.Find = { EFind::Pair, TEXT("SM_Harbour_Token_NacrePearl"), 2, LOCTEXT("WeddingVerb", "Take the ring"), EGive::Item, 1,
			LOCTEXT("WeddingHint", "A ring lies on each side of the floor. They belong together."), LOCTEXT("WeddingDone", "Together again") };
	}

	// ---- A Mutiny
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("Mutiny"); Row.Name = LOCTEXT("Mutiny", "A Mutiny"); Row.Manner = EManner::None;
		Row.Words.Add(LOCTEXT("MutinyWord1", "Captain's Last"));
		Row.Words.Add(LOCTEXT("MutinyWord2", "Broken"));
		Row.Words.Add(LOCTEXT("MutinyWord3", "Bitter"));
		Row.Words.Add(LOCTEXT("MutinyWord4", "Quiet"));
		Row.Words.Add(LOCTEXT("MutinyWord5", "Locked"));
		Row.Words.Add(LOCTEXT("MutinyWord6", "Third"));
		Row.Nouns.Add(LOCTEXT("MutinyNoun1", "Watch"));
		Row.Nouns.Add(LOCTEXT("MutinyNoun2", "Order"));
		Row.Nouns.Add(LOCTEXT("MutinyNoun3", "Cabin"));
		Row.Nouns.Add(LOCTEXT("MutinyNoun4", "Knock"));
		Row.Foes = { K::BombRunner, K::DrownedDiver, K::ShieldBailiff, K::TinWarden };
		Row.Loot = { EGloamSlot::Weapon, EGloamSlot::Gloves };
		Row.Clues.Add({ EWay::Ring, TEXT("SM_Harbour_ChartTable"), TEXT("SM_HeldHookKnives_Plain_LT"), 5, LOCTEXT("MutinyClue1", "Five knives in the chart table, and nobody's names.") });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_SealedCabinet"), TEXT("SM_Moor_Barrels"), 2, LOCTEXT("MutinyClue2", "The cabin was barred from the outside.") });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_SeaChest"), TEXT("SM_BitWood"), 6, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Row, TEXT("SM_Moor_Barrels"), TEXT("SM_HeldBellHammer_Plain_LT"), 1, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Single, TEXT("SM_AnchorFallen"), NAME_None, 0, FText::GetEmpty() });
		Row.Find = { EFind::Dig, TEXT("SM_SeaChest"), 1, LOCTEXT("MutinyVerb", "Lift the boards"), EGive::Filings, 3,
			LOCTEXT("MutinyHint", "The captain hid the pay under a floor. Nobody found it."), LOCTEXT("MutinyDone", "The pay of a whole crew") };
	}

	// ---- An Auction
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("Auction"); Row.Name = LOCTEXT("Auction", "An Auction"); Row.Manner = EManner::None;
		Row.Words.Add(LOCTEXT("AuctionWord1", "Third and Last"));
		Row.Words.Add(LOCTEXT("AuctionWord2", "Unsold"));
		Row.Words.Add(LOCTEXT("AuctionWord3", "Hurried"));
		Row.Words.Add(LOCTEXT("AuctionWord4", "Honest"));
		Row.Words.Add(LOCTEXT("AuctionWord5", "Shabby"));
		Row.Words.Add(LOCTEXT("AuctionWord6", "Final"));
		Row.Nouns.Add(LOCTEXT("AuctionNoun1", "Bid"));
		Row.Nouns.Add(LOCTEXT("AuctionNoun2", "Lot"));
		Row.Nouns.Add(LOCTEXT("AuctionNoun3", "Hammer"));
		Row.Nouns.Add(LOCTEXT("AuctionNoun4", "Sale"));
		Row.Foes = { K::ShieldBailiff, K::WickAngler, K::MirrorEelet, K::BrassUsher };
		Row.Loot = { EGloamSlot::Amulet, EGloamSlot::Offhand };
		Row.Clues.Add({ EWay::Row, TEXT("SM_SeatRow"), TEXT("SM_HeldBellHammer_Plain_LT"), 3, LOCTEXT("AuctionClue1", "The rows are empty. The last bid was very high.") });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_SpecimenCrate"), TEXT("SM_Halls_Urn"), 5, LOCTEXT("AuctionClue2", "Each lot has a number. Lot nine is missing.") });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_TallMirror"), TEXT("SM_Halls_Urn"), 2, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Single, TEXT("SM_GlobeStand"), NAME_None, 0, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Pair, TEXT("SM_Halls_Statue"), TEXT("SM_SpecimenCrate"), 1, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_Harbour_Noticeboard"), TEXT("SM_BookPile"), 2, FText::GetEmpty() });
		Row.Find = { EFind::Choose, TEXT("SM_SpecimenCrate"), 3, LOCTEXT("AuctionVerb", "Open this lot"), EGive::Item, 1,
			LOCTEXT("AuctionHint", "Three lots were never fetched. You may open one."), LOCTEXT("AuctionDone", "Sold") };
	}

	// ---- The Last Shift
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("LastShift"); Row.Name = LOCTEXT("LastShift", "The Last Shift"); Row.Manner = EManner::OneByOne;
		Row.Words.Add(LOCTEXT("LastShiftWord1", "Stopped"));
		Row.Words.Add(LOCTEXT("LastShiftWord2", "Unpaid"));
		Row.Words.Add(LOCTEXT("LastShiftWord3", "Long"));
		Row.Words.Add(LOCTEXT("LastShiftWord4", "Seventh"));
		Row.Words.Add(LOCTEXT("LastShiftWord5", "Cold"));
		Row.Words.Add(LOCTEXT("LastShiftWord6", "Double"));
		Row.Nouns.Add(LOCTEXT("LastShiftNoun1", "Shift"));
		Row.Nouns.Add(LOCTEXT("LastShiftNoun2", "Whistle"));
		Row.Nouns.Add(LOCTEXT("LastShiftNoun3", "Hour"));
		Row.Nouns.Add(LOCTEXT("LastShiftNoun4", "Clock"));
		Row.Foes = { K::BrassUsher, K::ChimeTender, K::TinWarden, K::RustBoar };
		Row.Loot = { EGloamSlot::Gloves, EGloamSlot::Boots };
		Row.Clues.Add({ EWay::Wall, TEXT("SM_TinkersBench"), TEXT("SM_HeldBrassRod"), 4, LOCTEXT("LastShiftClue1", "Tools laid down side by side, all at once.") });
		Row.Clues.Add({ EWay::Row, TEXT("SM_Moor_Post"), TEXT("SM_LootSatchel"), 4, LOCTEXT("LastShiftClue2", "Coats on their hooks. It is cold outside, too.") });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_Gears"), TEXT("SM_HeldBrassRod"), 3, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Ring, TEXT("SM_Moor_Seat"), TEXT("SM_Harbour_Life_Bucket"), 3, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_PressEngine"), TEXT("SM_BitWood"), 3, FText::GetEmpty() });
		Row.Find = { EFind::Wind, TEXT("SM_UnwoundClock"), 1, LOCTEXT("LastShiftVerb", "Wind the shift clock"), EGive::Item, 1,
			LOCTEXT("LastShiftHint", "The clock stopped before the shift was over."), LOCTEXT("LastShiftDone", "The shift is over. Here is what they were owed") };
	}

	// ---- A Fever House
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("FeverHouse"); Row.Name = LOCTEXT("FeverHouse", "A Fever House"); Row.Manner = EManner::None;
		Row.Words.Add(LOCTEXT("FeverHouseWord1", "Closed"));
		Row.Words.Add(LOCTEXT("FeverHouseWord2", "White"));
		Row.Words.Add(LOCTEXT("FeverHouseWord3", "Whispering"));
		Row.Words.Add(LOCTEXT("FeverHouseWord4", "Forgotten"));
		Row.Words.Add(LOCTEXT("FeverHouseWord5", "Shivering"));
		Row.Words.Add(LOCTEXT("FeverHouseWord6", "Patient"));
		Row.Nouns.Add(LOCTEXT("FeverHouseNoun1", "Ward"));
		Row.Nouns.Add(LOCTEXT("FeverHouseNoun2", "Fever"));
		Row.Nouns.Add(LOCTEXT("FeverHouseNoun3", "House"));
		Row.Nouns.Add(LOCTEXT("FeverHouseNoun4", "Bed"));
		Row.Foes = { K::TideCantor, K::Swellcap, K::WickPriest, K::ClingLamprey };
		Row.Loot = { EGloamSlot::Chest, EGloamSlot::Helmet };
		Row.Clues.Add({ EWay::Row, TEXT("SM_Halls_Table"), TEXT("SM_Harbour_Life_Bucket"), 4, LOCTEXT("FeverHouseClue1", "Beds made of tables, and a bucket by each.") });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_Halls_Bookcase"), TEXT("SM_LootTonic"), 6, LOCTEXT("FeverHouseClue2", "Everything is gone from the shelf, down to the third.") });
		Row.Clues.Add({ EWay::Ring, TEXT("SM_VigilLamp"), TEXT("SM_Moor_Seat"), 4, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_Moor_Nets"), TEXT("SM_Harbour_Life_Bucket"), 3, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_StageCurtain"), TEXT("SM_Moor_Seat"), 1, FText::GetEmpty() });
		Row.Find = { EFind::Choose, TEXT("SM_LootTonic"), 3, LOCTEXT("FeverHouseVerb", "Drink this one"), EGive::Tonic, 2,
			LOCTEXT("FeverHouseHint", "Three bottles, no labels. One of them must have helped."), LOCTEXT("FeverHouseDone", "That was the right one") };
	}

	// ---- A Lost Expedition
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("LostExpedition"); Row.Name = LOCTEXT("LostExpedition", "A Lost Expedition"); Row.Manner = EManner::None;
		Row.Words.Add(LOCTEXT("LostExpeditionWord1", "Lost"));
		Row.Words.Add(LOCTEXT("LostExpeditionWord2", "Northern"));
		Row.Words.Add(LOCTEXT("LostExpeditionWord3", "Wrong"));
		Row.Words.Add(LOCTEXT("LostExpeditionWord4", "Hopeful"));
		Row.Words.Add(LOCTEXT("LostExpeditionWord5", "Missing"));
		Row.Words.Add(LOCTEXT("LostExpeditionWord6", "Second"));
		Row.Nouns.Add(LOCTEXT("LostExpeditionNoun1", "Camp"));
		Row.Nouns.Add(LOCTEXT("LostExpeditionNoun2", "Map"));
		Row.Nouns.Add(LOCTEXT("LostExpeditionNoun3", "Compass"));
		Row.Nouns.Add(LOCTEXT("LostExpeditionNoun4", "Expedition"));
		Row.Foes = { K::KelpHound, K::StarOwl, K::GlassHeron, K::InkRay, K::PearlDigger };
		Row.Loot = { EGloamSlot::Boots, EGloamSlot::Amulet };
		Row.Clues.Add({ EWay::Ring, TEXT("SM_Moor_FirePit"), TEXT("SM_LootSatchel"), 4, LOCTEXT("LostExpeditionClue1", "Four packs around a cold fire. Three were opened.") });
		Row.Clues.Add({ EWay::Single, TEXT("SM_Telescope"), TEXT("SM_Harbour_ChartSheet"), 1, LOCTEXT("LostExpeditionClue2", "Their map ends here. So does the handwriting.") });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_Moor_Barrels"), TEXT("SM_HeldLogbook"), 3, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Row, TEXT("SM_Moor_Post"), TEXT("SM_WispLantern"), 4, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Single, TEXT("SM_Moor_Boat"), TEXT("SM_Moor_Nets"), 1, FText::GetEmpty() });
		Row.Find = { EFind::Dig, TEXT("SM_SiltMound"), 1, LOCTEXT("LostExpeditionVerb", "Dig here"), EGive::Parts, 4,
			LOCTEXT("LostExpeditionHint", "They marked one spot. The ground there still glitters."), LOCTEXT("LostExpeditionDone", "They had found it after all") };
	}

	// ---- A Siege
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("Siege"); Row.Name = LOCTEXT("Siege", "A Siege"); Row.Manner = EManner::Gathered;
		Row.Words.Add(LOCTEXT("SiegeWord1", "Hundredth"));
		Row.Words.Add(LOCTEXT("SiegeWord2", "Held"));
		Row.Words.Add(LOCTEXT("SiegeWord3", "Hungry"));
		Row.Words.Add(LOCTEXT("SiegeWord4", "Broken"));
		Row.Words.Add(LOCTEXT("SiegeWord5", "Narrow"));
		Row.Words.Add(LOCTEXT("SiegeWord6", "Stubborn"));
		Row.Nouns.Add(LOCTEXT("SiegeNoun1", "Day"));
		Row.Nouns.Add(LOCTEXT("SiegeNoun2", "Gate"));
		Row.Nouns.Add(LOCTEXT("SiegeNoun3", "Wall"));
		Row.Nouns.Add(LOCTEXT("SiegeNoun4", "Siege"));
		Row.Foes = { K::ShieldBailiff, K::BombRunner, K::RustBoar, K::TinWarden };
		Row.Loot = { EGloamSlot::Chest, EGloamSlot::Weapon };
		Row.Clues.Add({ EWay::Wall, TEXT("SM_Moor_Rail"), TEXT("SM_SpecimenCrate"), 3, LOCTEXT("SiegeClue1", "Everything that could be carried stands before the door.") });
		Row.Clues.Add({ EWay::Row, TEXT("SM_CornerLow"), TEXT("SM_HeldHarpoonGun_Plain_LT"), 4, LOCTEXT("SiegeClue2", "The marks on the wall stop at one hundred.") });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_Halls_Rubble"), TEXT("SM_HeldHookKnives_Plain_LT"), 4, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Ring, TEXT("SM_OilBarrel"), TEXT("SM_Moor_Seat"), 3, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_Moor_Barrels"), TEXT("SM_Harbour_Life_Bucket"), 4, FText::GetEmpty() });
		Row.Find = { EFind::Gather, TEXT("SM_LootSatchel"), 3, LOCTEXT("SiegeVerb", "Take the ration"), EGive::Tonic, 2,
			LOCTEXT("SiegeHint", "They hid three rations, and meant to share them."), LOCTEXT("SiegeDone", "Enough for one more day") };
	}

	// ---- A Stolen Bell
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("StolenBell"); Row.Name = LOCTEXT("StolenBell", "A Stolen Bell"); Row.Manner = EManner::None;
		Row.Words.Add(LOCTEXT("StolenBellWord1", "Stolen"));
		Row.Words.Add(LOCTEXT("StolenBellWord2", "Silent"));
		Row.Words.Add(LOCTEXT("StolenBellWord3", "Wrong"));
		Row.Words.Add(LOCTEXT("StolenBellWord4", "Muffled"));
		Row.Words.Add(LOCTEXT("StolenBellWord5", "Heavy"));
		Row.Words.Add(LOCTEXT("StolenBellWord6", "Borrowed"));
		Row.Nouns.Add(LOCTEXT("StolenBellNoun1", "Bell"));
		Row.Nouns.Add(LOCTEXT("StolenBellNoun2", "Clapper"));
		Row.Nouns.Add(LOCTEXT("StolenBellNoun3", "Peal"));
		Row.Nouns.Add(LOCTEXT("StolenBellNoun4", "Tower"));
		Row.Foes = { K::ChimeTender, K::TideCantor, K::WaxDancer, K::BellJelly };
		Row.Loot = { EGloamSlot::Offhand, EGloamSlot::Helmet };
		Row.Clues.Add({ EWay::Single, TEXT("SM_Moor_Post"), TEXT("SM_HeldBellHammer_Plain_LT"), 1, LOCTEXT("StolenBellClue1", "The beam is worn where something heavy hung.") });
		Row.Clues.Add({ EWay::Row, TEXT("SM_RollBarrel"), TEXT("SM_Moor_Nets"), 3, LOCTEXT("StolenBellClue2", "Drag marks. They needed nine people and a plan.") });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_OrganPipes"), TEXT("SM_SeatRow"), 1, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_SpecimenCrate"), TEXT("SM_BitWood"), 4, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Single, TEXT("SM_SmugglerCart"), NAME_None, 0, FText::GetEmpty() });
		Row.Find = { EFind::Wind, TEXT("SM_ChoirBell"), 1, LOCTEXT("StolenBellVerb", "Ring it once"), EGive::Secrets, 2,
			LOCTEXT("StolenBellHint", "They hid it on this floor and never dared to ring it."), LOCTEXT("StolenBellDone", "It tells you what else is hidden here") };
	}

	// ---- A Birthday
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("Birthday"); Row.Name = LOCTEXT("Birthday", "A Birthday"); Row.Manner = EManner::None;
		Row.Words.Add(LOCTEXT("BirthdayWord1", "Seventh"));
		Row.Words.Add(LOCTEXT("BirthdayWord2", "Forgotten"));
		Row.Words.Add(LOCTEXT("BirthdayWord3", "Crooked"));
		Row.Words.Add(LOCTEXT("BirthdayWord4", "Hundredth"));
		Row.Words.Add(LOCTEXT("BirthdayWord5", "Paper"));
		Row.Words.Add(LOCTEXT("BirthdayWord6", "Early"));
		Row.Nouns.Add(LOCTEXT("BirthdayNoun1", "Birthday"));
		Row.Nouns.Add(LOCTEXT("BirthdayNoun2", "Candle"));
		Row.Nouns.Add(LOCTEXT("BirthdayNoun3", "Cake"));
		Row.Nouns.Add(LOCTEXT("BirthdayNoun4", "Present"));
		Row.Foes = { K::Siltling, K::Swellcap, K::WaxDancer, K::Dreamcalf };
		Row.Loot = { EGloamSlot::Amulet, EGloamSlot::RingLeft };
		Row.Clues.Add({ EWay::Ring, TEXT("SM_Halls_Table"), TEXT("SM_PaperLantern"), 7, LOCTEXT("BirthdayClue1", "Seven lanterns, seven chairs, one plate.") });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_SpecimenCrate"), TEXT("SM_LootSatchel"), 5, LOCTEXT("BirthdayClue2", "The presents were wrapped twice.") });
		Row.Clues.Add({ EWay::Pair, TEXT("SM_Moor_Gramophone"), TEXT("SM_Moor_Seat"), 2, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Row, TEXT("SM_PaperLantern"), TEXT("SM_Harbour_Pot_Round"), 4, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_Moor_Seat"), TEXT("SM_MachMouse"), 5, FText::GetEmpty() });
		Row.Find = { EFind::Gather, TEXT("SM_WarmMote"), 5, LOCTEXT("BirthdayVerb", "Blow it out"), EGive::Item, 1,
			LOCTEXT("BirthdayHint", "Five candles still burn. Somebody ought to make a wish."), LOCTEXT("BirthdayDone", "Do not say it aloud") };
	}

	// ---- A Burst Dam
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("BurstDam"); Row.Name = LOCTEXT("BurstDam", "A Burst Dam"); Row.Manner = EManner::None;
		Row.Words.Add(LOCTEXT("BurstDamWord1", "Rising"));
		Row.Words.Add(LOCTEXT("BurstDamWord2", "Sudden"));
		Row.Words.Add(LOCTEXT("BurstDamWord3", "Brown"));
		Row.Words.Add(LOCTEXT("BurstDamWord4", "Hourly"));
		Row.Words.Add(LOCTEXT("BurstDamWord5", "Last"));
		Row.Words.Add(LOCTEXT("BurstDamWord6", "Uneven"));
		Row.Nouns.Add(LOCTEXT("BurstDamNoun1", "Flood"));
		Row.Nouns.Add(LOCTEXT("BurstDamNoun2", "Dam"));
		Row.Nouns.Add(LOCTEXT("BurstDamNoun3", "Tide"));
		Row.Nouns.Add(LOCTEXT("BurstDamNoun4", "Valve"));
		Row.Foes = { K::LanternCrab, K::GutterEel, K::DrownedDiver, K::BellJelly, K::RustBoar };
		Row.Loot = { EGloamSlot::Boots, EGloamSlot::Gloves };
		Row.Clues.Add({ EWay::Heap, TEXT("SM_Halls_Rubble"), TEXT("SM_BitWood"), 8, LOCTEXT("BurstDamClue1", "The wall gave way from the inside.") });
		Row.Clues.Add({ EWay::Row, TEXT("SM_ValveWheel"), TEXT("SM_Harbour_Life_Bucket"), 4, LOCTEXT("BurstDamClue2", "Every valve was turned as far as it goes.") });
		Row.Clues.Add({ EWay::Single, TEXT("SM_Moor_Boat"), TEXT("SM_Moor_Seat"), 2, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_PumpEngine"), TEXT("SM_Harbour_Life_Bucket"), 3, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_SiltMound"), TEXT("SM_LootSatchel"), 3, FText::GetEmpty() });
		Row.Find = { EFind::Gather, TEXT("SM_Lever"), 3, LOCTEXT("BurstDamVerb", "Close the sluice"), EGive::Filings, 2,
			LOCTEXT("BurstDamHint", "Three sluices still leak. What the water took lies behind them."), LOCTEXT("BurstDamDone", "The water gives back what it took") };
	}

	// ---- A Card Game
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("CardGame"); Row.Name = LOCTEXT("CardGame", "A Card Game"); Row.Manner = EManner::Pairs;
		Row.Words.Add(LOCTEXT("CardGameWord1", "Marked"));
		Row.Words.Add(LOCTEXT("CardGameWord2", "Fifth"));
		Row.Words.Add(LOCTEXT("CardGameWord3", "Losing"));
		Row.Words.Add(LOCTEXT("CardGameWord4", "Polite"));
		Row.Words.Add(LOCTEXT("CardGameWord5", "Endless"));
		Row.Words.Add(LOCTEXT("CardGameWord6", "Crooked"));
		Row.Nouns.Add(LOCTEXT("CardGameNoun1", "Ace"));
		Row.Nouns.Add(LOCTEXT("CardGameNoun2", "Hand"));
		Row.Nouns.Add(LOCTEXT("CardGameNoun3", "Game"));
		Row.Nouns.Add(LOCTEXT("CardGameNoun4", "Stake"));
		Row.Foes = { K::MirrorEelet, K::WickAngler, K::ShieldBailiff, K::BrassUsher };
		Row.Loot = { EGloamSlot::RingRight, EGloamSlot::Gloves };
		Row.Clues.Add({ EWay::Ring, TEXT("SM_Halls_Table"), TEXT("SM_Moor_Seat"), 4, LOCTEXT("CardGameClue1", "Four hands of cards. Each of them has five aces.") });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_Moor_Seat"), TEXT("SM_LootFilings"), 5, LOCTEXT("CardGameClue2", "One of them stood up quickly.") });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_TallMirror"), TEXT("SM_Moor_Seat"), 1, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_Moor_Barrels"), TEXT("SM_LootTonic"), 5, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Pair, TEXT("SM_Moor_Seat"), TEXT("SM_SpecimenCrate"), 1, FText::GetEmpty() });
		Row.Find = { EFind::Choose, TEXT("SM_HeldLogbook"), 3, LOCTEXT("CardGameVerb", "Turn this card"), EGive::Lens, 1,
			LOCTEXT("CardGameHint", "Three cards lie face down. The stake is still on the table."), LOCTEXT("CardGameDone", "You win. Nobody is there to mind") };
	}

	// ---- A Homecoming
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("Homecoming"); Row.Name = LOCTEXT("Homecoming", "A Homecoming"); Row.Manner = EManner::None;
		Row.Words.Add(LOCTEXT("HomecomingWord1", "Long"));
		Row.Words.Add(LOCTEXT("HomecomingWord2", "Unexpected"));
		Row.Words.Add(LOCTEXT("HomecomingWord3", "Warm"));
		Row.Words.Add(LOCTEXT("HomecomingWord4", "Late"));
		Row.Words.Add(LOCTEXT("HomecomingWord5", "Empty"));
		Row.Words.Add(LOCTEXT("HomecomingWord6", "Last"));
		Row.Nouns.Add(LOCTEXT("HomecomingNoun1", "Homecoming"));
		Row.Nouns.Add(LOCTEXT("HomecomingNoun2", "Welcome"));
		Row.Nouns.Add(LOCTEXT("HomecomingNoun3", "Doorstep"));
		Row.Nouns.Add(LOCTEXT("HomecomingNoun4", "Letter"));
		Row.Foes = { K::DrownedDiver, K::KelpHound, K::BellJelly, K::StarOwl };
		Row.Loot = { EGloamSlot::Chest, EGloamSlot::Amulet };
		Row.Clues.Add({ EWay::Pair, TEXT("SM_LanternStand"), TEXT("SM_Moor_Seat"), 1, LOCTEXT("HomecomingClue1", "A lamp in the door, and a chair to wait in.") });
		Row.Clues.Add({ EWay::Ring, TEXT("SM_Halls_Table"), TEXT("SM_Moor_Seat"), 5, LOCTEXT("HomecomingClue2", "Five places laid. One has never been used.") });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_Halls_Bookcase"), TEXT("SM_HeldLogbook"), 4, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_Moor_Boat"), TEXT("SM_LootSatchel"), 3, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Single, TEXT("SM_Harbour_Noticeboard"), TEXT("SM_Harbour_Plant_Fern"), 2, FText::GetEmpty() });
		Row.Find = { EFind::Wind, TEXT("SM_VigilLamp"), 1, LOCTEXT("HomecomingVerb", "Light the lamp again"), EGive::Secrets, 1,
			LOCTEXT("HomecomingHint", "Light the lamp in the door, and somebody will find home."), LOCTEXT("HomecomingDone", "It shines as far as a room nobody knew") };
	}

	// ---- A Hunt
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("Hunt"); Row.Name = LOCTEXT("Hunt", "A Hunt"); Row.Manner = EManner::Marked;
		Row.Words.Add(LOCTEXT("HuntWord1", "Red"));
		Row.Words.Add(LOCTEXT("HuntWord2", "Long"));
		Row.Words.Add(LOCTEXT("HuntWord3", "Patient"));
		Row.Words.Add(LOCTEXT("HuntWord4", "White"));
		Row.Words.Add(LOCTEXT("HuntWord5", "Wounded"));
		Row.Words.Add(LOCTEXT("HuntWord6", "Third"));
		Row.Nouns.Add(LOCTEXT("HuntNoun1", "Hunt"));
		Row.Nouns.Add(LOCTEXT("HuntNoun2", "Trail"));
		Row.Nouns.Add(LOCTEXT("HuntNoun3", "Trap"));
		Row.Nouns.Add(LOCTEXT("HuntNoun4", "Quarry"));
		Row.Foes = { K::KelpHound, K::GlassHeron, K::RustBoar, K::StarOwl, K::GutterEel, K::Shutterback };
		Row.Loot = { EGloamSlot::Weapon, EGloamSlot::Boots };
		Row.Clues.Add({ EWay::Heap, TEXT("SM_Moor_Nets"), TEXT("SM_HeldReelBow_Plain_LT"), 2, LOCTEXT("HuntClue1", "The nets are torn, and from the inside.") });
		Row.Clues.Add({ EWay::Row, TEXT("SM_SpecimenCrate"), TEXT("SM_Moor_Nets"), 3, LOCTEXT("HuntClue2", "Three cages. The largest one stands open.") });
		Row.Clues.Add({ EWay::Single, TEXT("SM_BeastNest"), TEXT("SM_WhaleRib"), 1, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_SiltMound"), TEXT("SM_CritterRat"), 3, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Ring, TEXT("SM_Moor_FirePit"), TEXT("SM_HeldHarpoonGun_Plain_LT"), 3, FText::GetEmpty() });
		Row.Find = { EFind::Marked, TEXT("SM_HeldReelBow_Plain_LT"), 1, FText::GetEmpty(), EGive::Item, 1,
			LOCTEXT("HuntHint", "One of the animals wears the hunter's mark."), LOCTEXT("HuntDone", "The hunter would like you") };
	}

	// ---- A Strike
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("Strike"); Row.Name = LOCTEXT("Strike", "A Strike"); Row.Manner = EManner::Gathered;
		Row.Words.Add(LOCTEXT("StrikeWord1", "Patient"));
		Row.Words.Add(LOCTEXT("StrikeWord2", "Hundred-Day"));
		Row.Words.Add(LOCTEXT("StrikeWord3", "Folded"));
		Row.Words.Add(LOCTEXT("StrikeWord4", "Loud"));
		Row.Words.Add(LOCTEXT("StrikeWord5", "Unheard"));
		Row.Words.Add(LOCTEXT("StrikeWord6", "Even"));
		Row.Nouns.Add(LOCTEXT("StrikeNoun1", "Arms"));
		Row.Nouns.Add(LOCTEXT("StrikeNoun2", "Demand"));
		Row.Nouns.Add(LOCTEXT("StrikeNoun3", "Banner"));
		Row.Nouns.Add(LOCTEXT("StrikeNoun4", "Strike"));
		Row.Foes = { K::BombRunner, K::BrassUsher, K::WickPriest, K::TinWarden };
		Row.Loot = { EGloamSlot::Helmet, EGloamSlot::Gloves };
		Row.Clues.Add({ EWay::Row, TEXT("SM_Moor_Rail"), TEXT("SM_Harbour_Noticeboard"), 2, LOCTEXT("StrikeClue1", "They wanted two things, and wrote down only one.") });
		Row.Clues.Add({ EWay::Ring, TEXT("SM_OilBarrel"), TEXT("SM_Moor_Seat"), 6, LOCTEXT("StrikeClue2", "Six seats around a barrel that kept them warm.") });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_HeldBellHammer_Plain_LT"), TEXT("SM_HeldBrassRod"), 6, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_PressEngine"), TEXT("SM_SpecimenCrate"), 2, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Row, TEXT("SM_SeatRow"), TEXT("SM_LootSatchel"), 3, FText::GetEmpty() });
		Row.Find = { EFind::Buy, TEXT("SM_SeaChest"), 1, LOCTEXT("StrikeVerb", "Pay into the strike fund"), EGive::Item, 2,
			LOCTEXT("StrikeHint", "The strike fund is still open. It pays back."), LOCTEXT("StrikeDone", "They kept their word") };
	}

	// ---- A Rehearsal
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("Rehearsal"); Row.Name = LOCTEXT("Rehearsal", "A Rehearsal"); Row.Manner = EManner::Pairs;
		Row.Words.Add(LOCTEXT("RehearsalWord1", "Missed"));
		Row.Words.Add(LOCTEXT("RehearsalWord2", "Fourth"));
		Row.Words.Add(LOCTEXT("RehearsalWord3", "Silent"));
		Row.Words.Add(LOCTEXT("RehearsalWord4", "Prompted"));
		Row.Words.Add(LOCTEXT("RehearsalWord5", "Dusty"));
		Row.Words.Add(LOCTEXT("RehearsalWord6", "Grand"));
		Row.Nouns.Add(LOCTEXT("RehearsalNoun1", "Cue"));
		Row.Nouns.Add(LOCTEXT("RehearsalNoun2", "Act"));
		Row.Nouns.Add(LOCTEXT("RehearsalNoun3", "Rehearsal"));
		Row.Nouns.Add(LOCTEXT("RehearsalNoun4", "Curtain"));
		Row.Foes = { K::WaxDancer, K::ChimeTender, K::TideCantor, K::StarOwl, K::Swellcap };
		Row.Loot = { EGloamSlot::Helmet, EGloamSlot::Offhand };
		Row.Clues.Add({ EWay::Wall, TEXT("SM_StageCurtain"), TEXT("SM_LanternStand"), 2, LOCTEXT("RehearsalClue1", "The curtain is up. Nobody told the rest of them.") });
		Row.Clues.Add({ EWay::Row, TEXT("SM_SeatRow"), TEXT("SM_HeldLogbook"), 3, LOCTEXT("RehearsalClue2", "One seat has notes on it. They are not kind.") });
		Row.Clues.Add({ EWay::Pair, TEXT("SM_TallMirror"), TEXT("SM_Moor_Seat"), 1, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Heap, TEXT("SM_SpecimenCrate"), TEXT("SM_HeldLampstaff"), 3, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Ring, TEXT("SM_Moor_Gramophone"), TEXT("SM_Moor_Seat"), 4, FText::GetEmpty() });
		Row.Find = { EFind::Gather, TEXT("SM_LanternStand"), 3, LOCTEXT("RehearsalVerb", "Light the footlight"), EGive::Filings, 3,
			LOCTEXT("RehearsalHint", "Three footlights are dark. The play cannot begin."), LOCTEXT("RehearsalDone", "Applause, from somewhere, and coins") };
	}

	// ---- An Empty Court
	{
		GloamPasts::FRow& Row = R.AddDefaulted_GetRef();
		Row.Id = TEXT("EmptyCourt"); Row.Name = LOCTEXT("EmptyCourt", "An Empty Court"); Row.Manner = EManner::Gathered;
		Row.Words.Add(LOCTEXT("EmptyCourtWord1", "Empty"));
		Row.Words.Add(LOCTEXT("EmptyCourtWord2", "Adjourned"));
		Row.Words.Add(LOCTEXT("EmptyCourtWord3", "Blind"));
		Row.Words.Add(LOCTEXT("EmptyCourtWord4", "Seventh"));
		Row.Words.Add(LOCTEXT("EmptyCourtWord5", "Absent"));
		Row.Words.Add(LOCTEXT("EmptyCourtWord6", "Tall"));
		Row.Nouns.Add(LOCTEXT("EmptyCourtNoun1", "Court"));
		Row.Nouns.Add(LOCTEXT("EmptyCourtNoun2", "Verdict"));
		Row.Nouns.Add(LOCTEXT("EmptyCourtNoun3", "Throne"));
		Row.Nouns.Add(LOCTEXT("EmptyCourtNoun4", "Gavel"));
		Row.Foes = { K::ShieldBailiff, K::BrassUsher, K::WickPriest, K::PearlDigger, K::LanternCrab };
		Row.Loot = { EGloamSlot::Helmet, EGloamSlot::Chest };
		Row.Clues.Add({ EWay::Wall, TEXT("SM_SealedCabinet"), TEXT("SM_BookPile"), 4, LOCTEXT("EmptyCourtClue1", "All the files are about one person.") });
		Row.Clues.Add({ EWay::Row, TEXT("SM_SeatRow"), TEXT("SM_HeldLogbook"), 3, LOCTEXT("EmptyCourtClue2", "The jury left their hats. They mean to come back.") });
		Row.Clues.Add({ EWay::Pair, TEXT("SM_Halls_Statue"), TEXT("SM_Moor_Seat"), 1, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Ring, TEXT("SM_Halls_Table"), TEXT("SM_BookPile"), 5, FText::GetEmpty() });
		Row.Clues.Add({ EWay::Wall, TEXT("SM_Halls_Bookcase"), TEXT("SM_BookPile"), 3, FText::GetEmpty() });
		Row.Find = { EFind::Buy, TEXT("SM_Halls_Table"), 1, LOCTEXT("EmptyCourtVerb", "Pay the fine"), EGive::Item, 2,
			LOCTEXT("EmptyCourtHint", "There is one open fine. It has your name on it."), LOCTEXT("EmptyCourtDone", "Case closed") };
	}
}

#undef LOCTEXT_NAMESPACE
