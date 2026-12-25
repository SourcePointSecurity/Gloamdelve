#include "Rules/GloamFieldBook.h"

#include "GloamRules.h"
#include "Rules/GloamHarbour.h"
#include "World/GloamOmens.h"

#define LOCTEXT_NAMESPACE "GloamFieldBook"

namespace GloamFieldBook::Place
{
	const FName OilBarrel(TEXT("Place_OilBarrel"));
	const FName RollBarrel(TEXT("Place_RollBarrel"));
	const FName BookTower(TEXT("Place_BookTower"));
	const FName InkVat(TEXT("Place_InkVat"));
	const FName IceBlock(TEXT("Place_IceBlock"));
	const FName Chandelier(TEXT("Place_Chandelier"));
	const FName VoltCoil(TEXT("Place_VoltCoil"));
	const FName Vent(TEXT("Place_Vent"));
	const FName Lift(TEXT("Place_Lift"));
	const FName TurnLight(TEXT("Place_TurnLight"));
	const FName Fountain(TEXT("Place_Fountain"));
	const FName Organ(TEXT("Place_Organ"));
	const FName Globe(TEXT("Place_Globe"));
	const FName Snare(TEXT("Place_Snare"));
	const FName Shards(TEXT("Place_Shards"));
	const FName Rift(TEXT("Place_Rift"));
	const FName InkHand(TEXT("Place_InkHand"));
	const FName Icicles(TEXT("Place_Icicles"));
	const FName Shrine(TEXT("Place_Shrine"));
	const FName Crate(TEXT("Place_Crate"));
	const FName TapRoot(TEXT("Place_TapRoot"));
	const FName ThinCrust(TEXT("Place_ThinCrust"));
	const FName Boom(TEXT("Place_Boom"));
	const FName Hulk(TEXT("Place_Hulk"));
	const FName FallingPane(TEXT("Place_FallingPane"));
	const FName WarmSpring(TEXT("Place_WarmSpring"));
}

namespace GloamFieldBookLocal
{
	using namespace GloamFieldBook;

	constexpr int32 MostCount = 1000000;                    // far past any need, far below an overflow
	constexpr int32 MostDays = 400;
	constexpr int32 MostGoalRows = 256;                     // a save with more has been damaged
	constexpr int32 OldFloors = 500;                        // enough to have seen everything

	const FName OldSpread(TEXT("Book.OldKills"));
	const FName WornDye(TEXT("Wear.Dye"));
	const FName WornFrame(TEXT("Wear.Frame"));

	int32 Sum(int32 A, int32 B) { return static_cast<int32>(FMath::Clamp<int64>(static_cast<int64>(A) + B, 0, MostCount)); }

	void GiveNeeds(FEntry& Entry)
	{
		switch (Entry.Kind)
		{
		case EPage::Foe:
			Entry.Name = GloamRules::Foe(Entry.Foe).Name;
			Entry.bBoss = GloamRules::Foe(Entry.Foe).bBoss;
			Entry.Two = Entry.bBoss ? 1 : 25;
			Entry.Three = Entry.bBoss ? 5 : 150;
			Entry.ThreeSecond = Entry.bBoss ? 0 : 10;
			Entry.bEither = true;
			break;
		case EPage::Region:
			Entry.Name = GloamRules::BiomeName(Entry.Region);
			Entry.Two = 5;
			Entry.Three = 15;
			Entry.ThreeSecond = 2;
			break;
		case EPage::Place:
			Entry.Two = 1;
			Entry.Three = 0;
			Entry.ThreeSecond = 3;
			// These strike nobody, so using them has to be enough.
			if (Entry.Id == Place::Fountain || Entry.Id == Place::Globe || Entry.Id == Place::Shrine) { Entry.Three = 4; Entry.ThreeSecond = 0; }
			if (Entry.Id == Place::Crate) { Entry.Two = 5; Entry.Three = 40; Entry.ThreeSecond = 0; }
			break;
		default:
			// Two of them have a name already, and the harbour gave it to them.
			if (Entry.Id == IdOf(EAnimal::CatOne)) { Entry.Name = GloamHarbour::CatName(0); }
			if (Entry.Id == IdOf(EAnimal::CatTwo)) { Entry.Name = GloamHarbour::CatName(1); }
			Entry.Two = 1;
			Entry.Three = 1;
			Entry.ThreeSecond = 1;
			break;
		}
	}

	// Id, class, reward and its number are saved or counted on: only ever add rows at the end of a class.
	TArray<FGoal> MakeGoals()
	{
		using EWho = EGloamHeroClass;
		TArray<FGoal> Rows;
		const auto Row = [&Rows](const TCHAR* Id, EWho Class, int32 Need, EReward Reward, int32 Which, const FText& Name, const FText& How)
		{
			FGoal& Made = Rows.AddDefaulted_GetRef();
			Made.Id = FName(Id);
			Made.Class = Class;
			Made.Need = Need;
			Made.Reward = Reward;
			Made.Which = Which;
			Made.Name = Name;
			Made.How = How;
		};
		Row(TEXT("CleanFall"), EWho::Count, 1, EReward::Dye, 1, LOCTEXT("CleanFall", "Clean Fall"), LOCTEXT("CleanFallHow", "Fell a boss without being struck once in the last third of its health."));
		Row(TEXT("HundredReactions"), EWho::Count, 100, EReward::Dye, 2, LOCTEXT("HundredReactions", "100 Reactions"), LOCTEXT("HundredReactionsHow", "Let two things meet that should not: volt and water, fire and ice. A hundred times."));
		Row(TEXT("LeadersFirst"), EWho::Count, 10, EReward::Frame, 1, LOCTEXT("LeadersFirst", "From the Top"), LOCTEXT("LeadersFirstHow", "Fell the leader of a group before anybody else in it. Ten groups."));
		Row(TEXT("AllRoads"), EWho::Count, 4, EReward::Frame, 2, LOCTEXT("AllRoads", "All Four Roads"), LOCTEXT("AllRoadsHow", "Walk a stretch on each of the four roads: gilded, still, hunting and the trader's."));
		Row(TEXT("TrueFriend"), EWho::Count, 100, EReward::Lamp, 1, LOCTEXT("TrueFriend", "A True Friend"), LOCTEXT("TrueFriendHow", "Bring a companion's liking for you up to 100. Do not let them do all the carrying."));
		Row(TEXT("BothHands"), EWho::Count, 10, EReward::Dye, 3, LOCTEXT("BothHands", "Both Hands"), LOCTEXT("BothHandsHow", "Learn one skill of your second calling up to rank 10."));
		Row(TEXT("FloorFifty"), EWho::Count, 50, EReward::Frame, 3, LOCTEXT("FloorFifty", "Fifty Down"), LOCTEXT("FloorFiftyHow", "Stand on floor 50. The way back up is not our department."));
		Row(TEXT("DrownedStretch"), EWho::Count, 1, EReward::Lamp, 2, LOCTEXT("DrownedStretch", "Under the Water"), LOCTEXT("DrownedStretchHow", "Walk one drowned stretch to its end. Remember to breathe."));

		Row(TEXT("SixInOneBurst"), EWho::Wizard, 1, EReward::Dye, 4, LOCTEXT("SixInOneBurst", "Six in One"), LOCTEXT("SixInOneBurstHow", "Strike six foes with one burst."));
		Row(TEXT("DryLanding"), EWho::Wizard, 1, EReward::Frame, 4, LOCTEXT("DryLanding", "Dry Throat"), LOCTEXT("DryLandingHow", "Go from the first floor of a stretch to its fallen boss without one tonic."));
		Row(TEXT("ThreeInOneSecond"), EWho::Wizard, 1, EReward::Lamp, 3, LOCTEXT("ThreeInOneSecond", "Three at Once"), LOCTEXT("ThreeInOneSecondHow", "Strike the same foe with three different spells inside one second."));
		Row(TEXT("BrightestStar"), EWho::Wizard, 1, EReward::Lamp, 4, LOCTEXT("BrightestStar", "The Brightest Star"), LOCTEXT("BrightestStarHow", "Bring the middle of a falling star down on a boss."));

		Row(TEXT("SixIntoOneWall"), EWho::Bellwarden, 1, EReward::Frame, 5, LOCTEXT("SixIntoOneWall", "Moving Day"), LOCTEXT("SixIntoOneWallHow", "Carry six foes into one wall with a single charge."));
		Row(TEXT("HeldPlace"), EWho::Bellwarden, 60, EReward::Lamp, 5, LOCTEXT("HeldPlace", "Not One Step"), LOCTEXT("HeldPlaceHow", "Fight for 60 seconds without leaving the place where you began."));
		Row(TEXT("ThirtyBlows"), EWho::Bellwarden, 30, EReward::Frame, 6, LOCTEXT("ThirtyBlows", "Thirty Dents"), LOCTEXT("ThirtyBlowsHow", "Take 30 blows on the shield without falling in between."));
		Row(TEXT("TwelveTolls"), EWho::Bellwarden, 12, EReward::Dye, 5, LOCTEXT("TwelveTolls", "Twelve o'Clock"), LOCTEXT("TwelveTollsHow", "Let one bell that you have set down ring twelve times."));

		Row(TEXT("EightInOneLine"), EWho::Harrier, 1, EReward::Lamp, 6, LOCTEXT("EightInOneLine", "Eight on a String"), LOCTEXT("EightInOneLineHow", "Strike eight foes with one barb."));
		Row(TEXT("FarFight"), EWho::Harrier, 1, EReward::Frame, 7, LOCTEXT("FarFight", "Good Distance"), LOCTEXT("FarFightHow", "Win a fight against six or more without letting one of them come near you."));
		Row(TEXT("TwoOnOneWall"), EWho::Harrier, 1, EReward::Dye, 6, LOCTEXT("TwoOnOneWall", "Hung Side by Side"), LOCTEXT("TwoOnOneWallHow", "Nail two foes to one wall with your harpoon."));
		Row(TEXT("LoyalHound"), EWho::Harrier, 20, EReward::Dye, 7, LOCTEXT("LoyalHound", "Good Dog"), LOCTEXT("LoyalHoundHow", "Let the hound stop 20 blows. Then tell it that it is good."));

		Row(TEXT("LongFlow"), EWho::Wickblade, 60, EReward::Dye, 8, LOCTEXT("LongFlow", "A Steady Flame"), LOCTEXT("LongFlowHow", "Keep your Flow at 60 or more for 60 seconds."));
		Row(TEXT("UnseenFloor"), EWho::Wickblade, 1, EReward::Dye, 9, LOCTEXT("UnseenFloor", "Nobody Was Here"), LOCTEXT("UnseenFloorHow", "Go from the landing to the hatch of a whole floor without one foe waking."));
		Row(TEXT("SixLastLights"), EWho::Wickblade, 1, EReward::Lamp, 7, LOCTEXT("SixLastLights", "Six Lights Out"), LOCTEXT("SixLastLightsHow", "Fell six foes with one Last Light."));
		Row(TEXT("AllEight"), EWho::Wickblade, 1, EReward::Frame, 8, LOCTEXT("AllEight", "The Whole Alphabet"), LOCTEXT("AllEightHow", "Use all eight skills inside ten seconds."));

		Row(TEXT("NineMachines"), EWho::Clockwright, 9, EReward::Lamp, 8, LOCTEXT("NineMachines", "Full Workshop"), LOCTEXT("NineMachinesHow", "Have nine machines of yours running at the same time. The bench helps."));
		Row(TEXT("CleanHands"), EWho::Clockwright, 1, EReward::Frame, 9, LOCTEXT("CleanHands", "Clean Hands"), LOCTEXT("CleanHandsHow", "Win a fight against six or more without firing a rivet yourself."));
		Row(TEXT("MachineKill"), EWho::Clockwright, 1, EReward::Dye, 10, LOCTEXT("MachineKill", "It Did That by Itself"), LOCTEXT("MachineKillHow", "Let a machine strike the last blow against a boss."));
		Row(TEXT("FiveTurns"), EWho::Clockwright, 5, EReward::Lamp, 9, LOCTEXT("FiveTurns", "Five Turns"), LOCTEXT("FiveTurnsHow", "Wind one and the same machine five times before it runs down."));
		return Rows;
	}

	// ---- Rewards
	struct FLook
	{
		FText Name;
		FLinearColor Colour;
	};

	const TArray<FLook>& Looks(EReward Kind)
	{
		static const TArray<FLook> Dyes = {
			{ LOCTEXT("Dye1", "Unmarked White"), FLinearColor(0.86f, 0.86f, 0.80f) },
			{ LOCTEXT("Dye2", "Thunder Violet"), FLinearColor(0.36f, 0.20f, 0.72f) },
			{ LOCTEXT("Dye3", "Two-handed Teal"), FLinearColor(0.08f, 0.52f, 0.48f) },
			{ LOCTEXT("Dye4", "Burst Amber"), FLinearColor(0.92f, 0.46f, 0.08f) },
			{ LOCTEXT("Dye5", "Bell Bronze"), FLinearColor(0.52f, 0.30f, 0.10f) },
			{ LOCTEXT("Dye6", "Harpoon Gray"), FLinearColor(0.24f, 0.30f, 0.36f) },
			{ LOCTEXT("Dye7", "Hound Russet"), FLinearColor(0.50f, 0.15f, 0.06f) },
			{ LOCTEXT("Dye8", "Candle Gold"), FLinearColor(0.88f, 0.66f, 0.16f) },
			{ LOCTEXT("Dye9", "Nobody's Black"), FLinearColor(0.05f, 0.05f, 0.08f) },
			{ LOCTEXT("Dye10", "Oil Blue"), FLinearColor(0.06f, 0.20f, 0.56f) } };
		static const TArray<FLook> Lamps = {
			{ LOCTEXT("Lamp1", "Lamp for Two"), FLinearColor(1.00f, 0.66f, 0.34f) },
			{ LOCTEXT("Lamp2", "Bubble Lamp"), FLinearColor(0.20f, 0.72f, 0.95f) },
			{ LOCTEXT("Lamp3", "Three-wick Lamp"), FLinearColor(1.00f, 0.42f, 0.12f) },
			{ LOCTEXT("Lamp4", "Little Star"), FLinearColor(0.78f, 0.82f, 1.00f) },
			{ LOCTEXT("Lamp5", "Anchor Light"), FLinearColor(1.00f, 0.24f, 0.14f) },
			{ LOCTEXT("Lamp6", "Glass Float"), FLinearColor(0.24f, 0.85f, 0.42f) },
			{ LOCTEXT("Lamp7", "The Last Light"), FLinearColor(0.70f, 0.34f, 1.00f) },
			{ LOCTEXT("Lamp8", "Workshop Lamp"), FLinearColor(1.00f, 0.80f, 0.42f) },
			{ LOCTEXT("Lamp9", "Wind-up Lamp"), FLinearColor(0.85f, 0.95f, 0.30f) } };
		static const TArray<FLook> Frames = {
			{ LOCTEXT("Frame1", "Bent Crown"), FLinearColor(0.80f, 0.52f, 0.16f) },
			{ LOCTEXT("Frame2", "Four Roads"), FLinearColor(0.40f, 0.62f, 0.46f) },
			{ LOCTEXT("Frame3", "Fifty Fathoms"), FLinearColor(0.16f, 0.40f, 0.72f) },
			{ LOCTEXT("Frame4", "Dry Page"), FLinearColor(0.74f, 0.66f, 0.48f) },
			{ LOCTEXT("Frame5", "Wall Plaster"), FLinearColor(0.62f, 0.58f, 0.54f) },
			{ LOCTEXT("Frame6", "Dented Brass"), FLinearColor(0.62f, 0.40f, 0.12f) },
			{ LOCTEXT("Frame7", "Far Horizon"), FLinearColor(0.44f, 0.68f, 0.86f) },
			{ LOCTEXT("Frame8", "Eight Wicks"), FLinearColor(0.96f, 0.56f, 0.24f) },
			{ LOCTEXT("Frame9", "White Gloves"), FLinearColor(0.84f, 0.84f, 0.84f) } };
		return Kind == EReward::Dye ? Dyes : Kind == EReward::Lamp ? Lamps : Frames;
	}

	const FName& WornKey(EReward Kind) { return Kind == EReward::Dye ? WornDye : WornFrame; }

	bool IsCallingSkill(const FGloamHeroSave& Hero, EGloamSpell Skill)
	{
		return Hero.Calling != EGloamHeroClass::Count && Hero.Calling != Hero.HeroClass && GloamRules::Spell(Skill).HeroClass == Hero.Calling;
	}
}

// ---------------------------------------------------------------- Pages

TArray<GloamFieldBook::FStroke> GloamFieldBook::ReadSign(const TCHAR* Sign)
{
	TArray<FStroke> Made;
	TArray<FString> Parts;
	FString(Sign).ParseIntoArray(Parts, TEXT("|"));
	for (const FString& Part : Parts)
	{
		FStroke Stroke;
		if (Part.StartsWith(TEXT("o")) || Part.StartsWith(TEXT("d")))
		{
			TArray<FString> Numbers;
			Part.Mid(1).ParseIntoArray(Numbers, TEXT(","));
			if (Numbers.Num() != 3) { continue; }
			Stroke.Points.Add(FVector2f(FCString::Atof(*Numbers[0]), FCString::Atof(*Numbers[1])));
			Stroke.Radius = FMath::Clamp(FCString::Atof(*Numbers[2]), 0.1f, 10.f);
			Stroke.bDot = Part[0] == TEXT('d');
		}
		else
		{
			TArray<FString> Spots;
			Part.ParseIntoArray(Spots, TEXT(" "));
			for (const FString& Spot : Spots)
			{
				FString X, Y;
				if (Spot.Split(TEXT(","), &X, &Y)) { Stroke.Points.Add(FVector2f(FCString::Atof(*X), FCString::Atof(*Y))); }
			}
			if (Stroke.Points.Num() < 2) { continue; }
		}
		Made.Add(MoveTemp(Stroke));
	}
	return Made;
}

const TArray<GloamFieldBook::FEntry>& GloamFieldBook::All()
{
	static const TArray<FEntry> Rows = []
	{
		TArray<FEntry> Made = WriteRows();
		for (FEntry& Entry : Made) { GloamFieldBookLocal::GiveNeeds(Entry); }
		return Made;
	}();
	return Rows;
}

TArray<const GloamFieldBook::FEntry*> GloamFieldBook::Of(EPage Kind)
{
	TArray<const FEntry*> Found;
	for (const FEntry& Entry : All()) { if (Entry.Kind == Kind) { Found.Add(&Entry); } }
	return Found;
}

const GloamFieldBook::FEntry* GloamFieldBook::Find(FName Id)
{
	static const TMap<FName, int32> Places = []
	{
		TMap<FName, int32> Made;
		for (int32 Index = 0; Index < All().Num(); ++Index) { Made.Add(All()[Index].Id, Index); }
		return Made;
	}();
	const int32* Index = Places.Find(Id);
	return Index ? &All()[*Index] : nullptr;
}

FName GloamFieldBook::IdOf(EGloamFoeKind Kind)
{
	// Asked for on every blow, so the names are made once.
	static const TArray<FName> Names = []
	{
		TArray<FName> Made;
		for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
		{
			Made.Add(FName(TEXT("Foe_") + StaticEnum<EGloamFoeKind>()->GetNameStringByValue(Index)));
		}
		return Made;
	}();
	return Names.IsValidIndex(static_cast<int32>(Kind)) ? Names[static_cast<int32>(Kind)] : NAME_None;
}

FName GloamFieldBook::IdOf(EGloamBiome Region)
{
	static const TArray<FName> Names = []
	{
		TArray<FName> Made;
		for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index)
		{
			Made.Add(FName(TEXT("Region_") + StaticEnum<EGloamBiome>()->GetNameStringByValue(Index)));
		}
		return Made;
	}();
	return Names.IsValidIndex(static_cast<int32>(Region)) ? Names[static_cast<int32>(Region)] : NAME_None;
}

FName GloamFieldBook::IdOf(EAnimal Which)
{
	static const FName Names[AnimalCount] = { FName(TEXT("Animal_CatOne")), FName(TEXT("Animal_CatTwo")), FName(TEXT("Animal_Gull")),
		FName(TEXT("Animal_Crab")), FName(TEXT("Animal_Rat")), FName(TEXT("Animal_Moth")) };
	const int32 Index = static_cast<int32>(Which);
	return Index >= 0 && Index < AnimalCount ? Names[Index] : NAME_None;
}

int32 GloamFieldBook::StepFor(const FEntry& Entry, const FGloamFieldPage& Page)
{
	int32 Step = FMath::Clamp(Page.Step, 0, Full);
	if (Step < 1 && (Page.Count > 0 || Page.Second > 0)) { Step = 1; }
	const bool bCount = Page.Count >= Entry.Three;
	const bool bSecond = Page.Second >= Entry.ThreeSecond;
	const bool bThree = Entry.bEither ? bCount || (Entry.ThreeSecond > 0 && bSecond) : bCount && bSecond && Page.Count > 0;
	if (Step < 2 && Page.Count >= Entry.Two) { Step = 2; }
	return bThree ? Full : Step;
}

int32 GloamFieldBook::StepOf(const FGloamHarbourSave& Harbour, FName Id)
{
	const FGloamFieldPage* Page = Harbour.Pages.Find(Id);
	return Page ? FMath::Clamp(Page->Step, 0, Full) : 0;
}

bool GloamFieldBook::IsFull(const FGloamHarbourSave& Harbour, FName Id) { return StepOf(Harbour, Id) >= Full; }

int32 GloamFieldBook::Note(FGloamHarbourSave& Harbour, FName Id, int32 Count, int32 Second)
{
	const FEntry* Entry = Find(Id);
	if (!Entry) { return 0; }
	FGloamFieldPage& Page = Harbour.Pages.FindOrAdd(Id);
	const int32 Before = Page.Step;
	Page.Count = GloamFieldBookLocal::Sum(Page.Count, FMath::Max(Count, 0));
	Page.Second = GloamFieldBookLocal::Sum(Page.Second, FMath::Max(Second, 0));
	Page.Step = FMath::Max(StepFor(*Entry, Page), 1);
	return Page.Step > Before ? Page.Step : 0;
}

int32 GloamFieldBook::Raise(FGloamHarbourSave& Harbour, FName Id)
{
	const FEntry* Entry = Find(Id);
	if (!Entry || IsFull(Harbour, Id)) { return 0; }
	FGloamFieldPage& Page = Harbour.Pages.FindOrAdd(Id);
	Page.Step = FMath::Clamp(Page.Step, 0, Full - 1) + 1;
	return Page.Step;
}

FText GloamFieldBook::NextStep(const FEntry& Entry, const FGloamFieldPage& Page)
{
	if (Page.Step >= Full) { return FText::GetEmpty(); }
	const bool bTwo = Page.Step < 2;
	switch (Entry.Kind)
	{
	case EPage::Foe:
		if (Page.Step < 1) { return LOCTEXT("NotMet", "Not met yet"); }
		if (bTwo) { return FText::Format(LOCTEXT("FellSome", "Fell {0}: {1} so far"), Entry.Two, Page.Count); }
		if (Entry.bBoss) { return FText::Format(LOCTEXT("FellSome", "Fell {0}: {1} so far"), Entry.Three, Page.Count); }
		return FText::Format(LOCTEXT("FellMany", "Fell {0}: {1} so far. Or {2} that lead or stand out: {3}"), Entry.Three, Page.Count, Entry.ThreeSecond, Page.Second);
	case EPage::Region:
		if (Page.Step < 1) { return LOCTEXT("NotEntered", "Not entered yet"); }
		if (bTwo) { return FText::Format(LOCTEXT("SomeFloors", "Finish {0} floors here: {1} so far"), Entry.Two, Page.Count); }
		return FText::Format(LOCTEXT("ManyFloors", "Finish {0} floors here: {1} so far. Find {2} secrets: {3}"), Entry.Three, Page.Count, Entry.ThreeSecond, Page.Second);
	case EPage::Place:
		if (Page.Step < 1) { return LOCTEXT("NotSeen", "Not seen yet"); }
		if (bTwo && Entry.Two <= 1) { return LOCTEXT("UseOnce", "Make use of it once"); }
		if (Entry.ThreeSecond > 0) { return FText::Format(LOCTEXT("UseOnFoes", "Use it against {0} foes: {1} so far"), Entry.ThreeSecond, Page.Second); }
		return FText::Format(LOCTEXT("UseOften", "Make use of it {0} times: {1} so far"), bTwo ? Entry.Two : Entry.Three, Page.Count);
	default:
		if (Page.Step < 1) { return LOCTEXT("NotSeen", "Not seen yet"); }
		return bTwo ? LOCTEXT("PetIt", "Pet it, if it lets you") : LOCTEXT("FollowIt", "Walk along with it on its round");
	}
}

FText GloamFieldBook::Gift(const FEntry& Entry, float PlaceFactor)
{
	switch (Entry.Kind)
	{
	case EPage::Foe:
		return FText::Format(LOCTEXT("FoeGift", "+{0}% damage to its kind, and its attacks warn you {1} s longer"), FMath::RoundToInt32(FoeDamage * 100.f), FText::FromString(TEXT("0.05")));
	case EPage::Region: return FText::Format(LOCTEXT("RegionGift", "+{0}% Luck in this region"), FMath::RoundToInt32(RegionLuck * 100.f));
	case EPage::Place:
	{
		const int32 Percent = FMath::RoundToInt32(PlaceShare * PlaceFactor * 100.f);
		if (Entry.Id == Place::Shrine) { return FText::Format(LOCTEXT("ShrineGift", "What it gives lasts {0}% longer"), Percent); }
		if (Entry.Id == Place::Crate) { return FText::Format(LOCTEXT("CrateGift", "Something lies in them {0}% more often"), Percent); }
		if (Entry.Id == Place::Globe) { return LOCTEXT("GlobeGift", "It shows the ground around the hatch twice as far"); }
		return FText::Format(LOCTEXT("PlaceGift", "What it does is {0}% stronger, for you and against them"), Percent);
	}
	default: return FText::Format(LOCTEXT("AnimalGift", "+{0} to the most your gauge can hold"), FMath::RoundToInt32(AnimalGauge));
	}
}

int32 GloamFieldBook::CountFull(const FGloamHarbourSave& Harbour, EPage Kind)
{
	int32 Found = 0;
	for (const FEntry& Entry : All()) { Found += Entry.Kind == Kind && IsFull(Harbour, Entry.Id) ? 1 : 0; }
	return Found;
}

float GloamFieldBook::DamageTo(const FGloamHarbourSave& Harbour, EGloamFoeKind Kind) { return IsFull(Harbour, IdOf(Kind)) ? 1.f + FoeDamage : 1.f; }

float GloamFieldBook::WarnsLonger(const FGloamHarbourSave& Harbour, EGloamFoeKind Kind) { return IsFull(Harbour, IdOf(Kind)) ? FoeWarning : 0.f; }

float GloamFieldBook::LuckIn(const FGloamHarbourSave& Harbour, EGloamBiome Region) { return IsFull(Harbour, IdOf(Region)) ? RegionLuck : 0.f; }

float GloamFieldBook::GaugeMore(const FGloamHarbourSave& Harbour) { return AnimalGauge * CountFull(Harbour, EPage::Animal); }

float GloamFieldBook::PlaceStrength(const FGloamHarbourSave& Harbour, FName PlaceId)
{
	return IsFull(Harbour, PlaceId) ? 1.f + PlaceShare * FMath::Clamp(GloamHarbour::PlacePages(Harbour), 1.f, 2.f) : 1.f;
}

void GloamFieldBook::Repair(FGloamHarbourSave& Harbour)
{
	using namespace GloamFieldBookLocal;
	for (auto It = Harbour.Pages.CreateIterator(); It; ++It)
	{
		FGloamFieldPage& Page = It.Value();
		Page.Step = FMath::Clamp(Page.Step, 0, Full);
		Page.Count = FMath::Clamp(Page.Count, 0, MostCount);
		Page.Second = FMath::Clamp(Page.Second, 0, MostCount);
		if (It.Key().IsNone()) { It.RemoveCurrent(); continue; }
		// A page this version does not know stays as it is: a later version may have written it.
		if (const FEntry* Entry = Find(It.Key())) { Page.Step = StepFor(*Entry, Page); }
	}

	TArray<FGloamDay> Kept;
	for (FGloamDay Day : Harbour.Days)
	{
		if (Day.Date <= 0 || Day.Date > FDateTime::MaxValue().GetTicks() / ETimespan::TicksPerDay || Day.Class >= EGloamHeroClass::Count) { continue; }
		Day.Best = FMath::Clamp(Day.Best, 0, 100000);
		Day.Seconds = FMath::IsFinite(Day.Seconds) ? FMath::Clamp(Day.Seconds, 0.f, 86400.f) : 0.f;
		FGloamDay* Same = Kept.FindByPredicate([&Day](const FGloamDay& Each) { return Each.Date == Day.Date && Each.Class == Day.Class; });
		if (!Same) { Kept.Add(Day); continue; }
		const bool bBox = Same->bBox || Day.bBox;
		if (Day.Best > Same->Best) { *Same = Day; }
		Same->bBox = bBox;
	}
	Kept.StableSort([](const FGloamDay& A, const FGloamDay& B) { return A.Date < B.Date; });
	if (Kept.Num() > MostDays) { Kept.RemoveAt(0, Kept.Num() - MostDays); }
	Harbour.Days = MoveTemp(Kept);
}

bool GloamFieldBook::SpreadOld(FGloamHeroSave& Hero, FGloamHarbourSave& Harbour)
{
	using namespace GloamFieldBookLocal;
	if (Hero.Goals.FindRef(OldSpread) > 0) { return false; }
	Hero.Goals.Add(OldSpread, 1);
	const int32 Deepest = FMath::Clamp(Hero.DeepestFloor, 1, OldFloors);
	if (Hero.Kills <= 0 && Hero.BossesFelled <= 0 && Deepest <= 1) { return true; }

	// Never past the second step: the last one is to be earned with the book open.
	const auto Lift = [&Harbour](FName Id, int32 By)
	{
		const FEntry* Entry = Find(Id);
		if (!Entry || By <= 0) { return; }
		FGloamFieldPage& Page = Harbour.Pages.FindOrAdd(Id);
		Page.Count = FMath::Max(Page.Count, FMath::Min(Sum(Page.Count, By), FMath::Max(Entry->Three - 1, 1)));
		Page.Step = StepFor(*Entry, Page);
	};

	uint32 Seen = 0;
	int32 Floors[static_cast<int32>(EGloamBiome::Count)] = {};
	for (int32 Floor = 1; Floor <= Deepest; ++Floor)
	{
		const int32 Region = FMath::Clamp(static_cast<int32>(GloamRules::BiomeFor(Floor, Hero.HeroSeed)), 0, GloamCount<EGloamBiome>() - 1);
		Seen |= 1u << Region;
		++Floors[Region];
	}
	for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index) { Lift(IdOf(static_cast<EGloamBiome>(Index)), Floors[Index]); }

	float Weights = 0.f;
	const auto WeightOf = [Seen, Deepest](EGloamFoeKind Kind)
	{
		const FGloamFoeInfo& Row = GloamRules::Foe(Kind);
		return !Row.bBoss && Row.MinFloor <= Deepest && (Row.BiomeMask & Seen) != 0 ? FMath::Max(Row.SpawnWeight, 0.f) : 0.f;
	};
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index) { Weights += WeightOf(static_cast<EGloamFoeKind>(Index)); }
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>() && Weights > 0.f; ++Index)
	{
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(Index);
		Lift(IdOf(Kind), static_cast<int32>(FMath::Min(static_cast<float>(Hero.Kills) * WeightOf(Kind) / Weights, static_cast<float>(MostCount))));
	}

	int32 Felled = Hero.BossesFelled;
	for (int32 Floor = GloamConst::BossEvery; Floor < Deepest && Felled > 0; Floor += GloamConst::BossEvery, --Felled)
	{
		Lift(IdOf(GloamOmens::BossOf(Floor, Hero.HeroSeed)), 1);
	}
	return true;
}

// ---------------------------------------------------------------- Goals

const TArray<GloamFieldBook::FGoal>& GloamFieldBook::Goals()
{
	static const TArray<FGoal> Rows = GloamFieldBookLocal::MakeGoals();
	return Rows;
}

const GloamFieldBook::FGoal* GloamFieldBook::FindGoal(FName Id)
{
	return Goals().FindByPredicate([Id](const FGoal& Each) { return Each.Id == Id; });
}

bool GloamFieldBook::IsFor(const FGoal& Goal, EGloamHeroClass Class) { return Goal.Class == EGloamHeroClass::Count || Goal.Class == Class; }

int32 GloamFieldBook::Have(const FGloamHeroSave& Hero, FName Goal) { return FMath::Max(Hero.Goals.FindRef(Goal), 0); }

bool GloamFieldBook::IsDone(const FGloamHeroSave& Hero, FName Goal)
{
	const FGoal* Row = FindGoal(Goal);
	return Row && Have(Hero, Goal) >= Row->Need;
}

bool GloamFieldBook::AddTo(FGloamHeroSave& Hero, FName Goal, int32 By)
{
	const FGoal* Row = FindGoal(Goal);
	if (!Row || By <= 0 || !IsFor(*Row, Hero.HeroClass)) { return false; }
	const int32 Before = Have(Hero, Goal);
	if (Before >= Row->Need) { return false; }
	const int32 Now = FMath::Min(GloamFieldBookLocal::Sum(Before, By), Row->Need);
	Hero.Goals.Add(Goal, Now);
	return Now >= Row->Need;
}

bool GloamFieldBook::Look(FGloamHeroSave& Hero, TArray<FName>& OutDone)
{
	bool bMoved = false;
	const auto Reach = [&Hero, &OutDone, &bMoved](const TCHAR* Id, int32 Now)
	{
		const FName Goal(Id);
		const int32 Before = Have(Hero, Goal);
		if (AddTo(Hero, Goal, Now - Before)) { OutDone.Add(Goal); }
		bMoved |= Have(Hero, Goal) != Before;
	};
	int32 Roads = 0;
	for (const EGloamRoad Road : { EGloamRoad::Gilded, EGloamRoad::Still, EGloamRoad::Hunting, EGloamRoad::Trader }) { Roads += Hero.Chart.Walked.Contains(Road) ? 1 : 0; }
	Reach(TEXT("AllRoads"), Roads);
	if (Hero.Chart.Walked.Contains(EGloamRoad::Drowned)) { Reach(TEXT("DrownedStretch"), 1); }
	float Liking = 0.f;
	for (const TPair<EGloamCompanion, FGloamCompanionState>& Each : Hero.Companions) { Liking = FMath::Max(Liking, Each.Value.Liking); }
	Reach(TEXT("TrueFriend"), FMath::FloorToInt32(FMath::Clamp(Liking, 0.f, 100.f) + 0.001f));
	int32 Borrowed = 0;
	for (const TPair<EGloamSpell, int32>& Each : Hero.SpellRanks)
	{
		if (GloamFieldBookLocal::IsCallingSkill(Hero, Each.Key)) { Borrowed = FMath::Max(Borrowed, Each.Value); }
	}
	Reach(TEXT("BothHands"), Borrowed);
	Reach(TEXT("FloorFifty"), Hero.DeepestFloor);
	return bMoved;
}

void GloamFieldBook::Repair(FGloamHeroSave& Hero)
{
	using namespace GloamFieldBookLocal;
	for (auto It = Hero.Goals.CreateIterator(); It; ++It)
	{
		const FGoal* Row = FindGoal(It.Key());
		It.Value() = FMath::Clamp(It.Value(), 0, Row ? Row->Need : MostCount);
		if (It.Key().IsNone() || It.Value() == 0 || (!Row && Hero.Goals.Num() > MostGoalRows)) { It.RemoveCurrent(); }
	}
	for (const EReward Kind : { EReward::Dye, EReward::Frame })
	{
		const int32 On = Hero.Goals.FindRef(WornKey(Kind));
		if (On != 0 && !Owns(Hero, Kind, On)) { Hero.Goals.Remove(WornKey(Kind)); }
	}
}

// ---------------------------------------------------------------- Rewards

bool GloamFieldBook::Owns(const FGloamHeroSave& Hero, EReward Kind, int32 Which)
{
	const FGoal* Row = Goals().FindByPredicate([Kind, Which](const FGoal& Each) { return Each.Reward == Kind && Each.Which == Which; });
	return Row && IsDone(Hero, Row->Id);
}

int32 GloamFieldBook::Worn(const FGloamHeroSave& Hero, EReward Kind)
{
	return Kind == EReward::Lamp ? 0 : FMath::Clamp(Hero.Goals.FindRef(GloamFieldBookLocal::WornKey(Kind)), 0, Kind == EReward::Dye ? DyeCount : FrameCount);
}

bool GloamFieldBook::Wear(FGloamHeroSave& Hero, EReward Kind, int32 Which)
{
	if (Kind == EReward::Lamp || (Which != 0 && !Owns(Hero, Kind, Which))) { return false; }
	if (Which == 0) { Hero.Goals.Remove(GloamFieldBookLocal::WornKey(Kind)); }
	else { Hero.Goals.Add(GloamFieldBookLocal::WornKey(Kind), Which); }
	return true;
}

FText GloamFieldBook::RewardName(EReward Kind, int32 Which)
{
	const TArray<GloamFieldBookLocal::FLook>& Rows = GloamFieldBookLocal::Looks(Kind);
	return Rows.IsValidIndex(Which - 1) ? Rows[Which - 1].Name : FText::GetEmpty();
}

FText GloamFieldBook::RewardKind(EReward Kind)
{
	return Kind == EReward::Dye ? LOCTEXT("Dye", "Dye") : Kind == EReward::Lamp ? LOCTEXT("Lamp", "Harbor lamp") : LOCTEXT("Frame", "Name frame");
}

FLinearColor GloamFieldBook::RewardColour(EReward Kind, int32 Which)
{
	const TArray<GloamFieldBookLocal::FLook>& Rows = GloamFieldBookLocal::Looks(Kind);
	return Rows.IsValidIndex(Which - 1) ? Rows[Which - 1].Colour : FLinearColor::White;
}

#undef LOCTEXT_NAMESPACE
