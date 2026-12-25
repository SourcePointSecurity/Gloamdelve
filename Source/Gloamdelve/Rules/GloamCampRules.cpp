#include "GloamCampRules.h"

#include "Math/RandomStream.h"

#define LOCTEXT_NAMESPACE "GloamCamp"

const TArray<GloamCampRules::FAct>& GloamCampRules::Acts()
{
	static const TArray<FAct> Table =
	{
		{ Eat,   LOCTEXT("Eat", "Eat"),     LOCTEXT("EatLine", "Cook one dish. It lasts until the next fire or the harbor. Flasks can be filled too.") },
		{ Mend,  LOCTEXT("Mend", "Mend"),   LOCTEXT("MendLine", "Full health, a full gauge, and every tonic back.") },
		{ Plan,  LOCTEXT("Plan", "Plan"),   LOCTEXT("PlanLine", "The bench: skills, paths and gear. All points can be taken back for nothing.") },
		{ Talk,  LOCTEXT("Talk", "Talk"),   LOCTEXT("TalkLine", "Who walks with you says what he does not say by day. The trust grows.") },
		{ Watch, LOCTEXT("Watch", "Watch"), LOCTEXT("WatchLine", "What waits behind the hatches of this floor. And nobody surprises you tonight.") },
	};
	return Table;
}

const GloamCampRules::FAct* GloamCampRules::FindAct(FName Id) { return Acts().FindByPredicate([Id](const FAct& One) { return One.Id == Id; }); }
bool GloamCampRules::MayLight(const FGloamTradesSave& Save, int32 Stretch) { return Save.CampStretch != Stretch; }
bool GloamCampRules::IsHere(const FGloamTradesSave& Save, int32 Stretch, int32 FloorSeed) { return Save.CampStretch == Stretch && Save.CampSeed == FloorSeed && FloorSeed != 0; }
int32 GloamCampRules::LeftToDo(const FGloamTradesSave& Save, int32 More) { return FMath::Max(0, PlainActs + FMath::Clamp(More, 0, 3) - Save.CampActs.Num()); }
bool GloamCampRules::MayDo(const FGloamTradesSave& Save, FName Act, int32 More) { return FindAct(Act) && !Save.CampActs.Contains(Act) && LeftToDo(Save, More) > 0; }

bool GloamCampRules::Do(FGloamTradesSave& Save, FName Act, int32 More)
{
	if (!MayDo(Save, Act, More)) { return false; }
	Save.CampActs.Add(Act);
	return true;
}

void GloamCampRules::Light(FGloamTradesSave& Save, int32 Stretch, int32 FloorSeed)
{
	Save.CampStretch = Stretch;
	Save.CampSeed = FloorSeed;
	Save.CampActs.Empty();
	Save.Night = FName();
	Save.bNightDone = false;
	Save.Dish = FName();                                // the last one is over
	Save.DishSpent = 0;
}

// ---------------------------------------------------------------- Visitors

const TArray<GloamCampRules::FVisitor>& GloamCampRules::Visitors()
{
	using G = EGives;
	static const TArray<FVisitor> Table =
	{
		// Good. One answer, no price.
		{ TEXT("LampWoman"), ESort::Good, LOCTEXT("LampWoman", "The lamp woman"),
			LOCTEXT("LampWomanS", "She trims your wick without asking and hums. Then she draws in the ash where the walls of this floor run, wipes her hands and picks up her ladder. There are four hundred lamps left before morning."),
			{ { LOCTEXT("LampWomanA", "Thank her, and look at the drawing"), {}, G::Map, G::Tonic } }, 1 },
		{ TEXT("OldCook"), ESort::Good, LOCTEXT("OldCook", "A cook without a ship"),
			LOCTEXT("OldCookS", "He smells your pot from three rooms away and is offended. He will not sit down until it is done properly. While he talks he empties his pockets into your bag: roots, a dried fin, something that still moves."),
			{ { LOCTEXT("OldCookA", "Let him show you how it is done"), {}, G::Recipe, G::Herbs } }, 1 },
		{ TEXT("FreedMan"), ESort::Good, LOCTEXT("FreedMan", "Somebody who owes you"),
			LOCTEXT("FreedManS", "You know the face. He has carried it all this way under his coat, and it has not been easy. He puts it down beside the fire, nods, and is gone before you have found the right words."),
			{ { LOCTEXT("FreedManA", "Take it, and say his name"), {}, G::Gift, G::Nothing } }, 1 },
		{ TEXT("GreyCat"), ESort::Good, LOCTEXT("GreyCat", "A gray cat"),
			LOCTEXT("GreyCatS", "It walks in as if the fire were its own, turns round twice on your coat and sleeps. In the morning it is gone. Where it lay the coat is warm, and in the pocket is a coin that you never put there."),
			{ { LOCTEXT("GreyCatA", "Sleep on the bare floor, then"), {}, G::Luck, G::Mended } }, 1 },
		{ TEXT("BellGirl"), ESort::Good, LOCTEXT("BellGirl", "A girl with a cracked bell"),
			LOCTEXT("BellGirlS", "She is on her way to have it recast and has lost the road. You show her on the chart. She lets it ring once, very softly, against the wall. Somewhere behind the stones something answers."),
			{ { LOCTEXT("BellGirlA", "Listen where the answer came from"), {}, G::Secret, G::Nothing } }, 3 },

		// With a choice. The price stands on the answer, and what comes of it too.
		{ TEXT("Pedlar"), ESort::Choice, LOCTEXT("Pedlar", "A peddler with one box"),
			LOCTEXT("PedlarS", "He sells one box a night and does not know what is in it. That is the honest part, he says. The other part is the price. He holds it to the light, shakes it for you, and smiles with three teeth."),
			{ { LOCTEXT("PedlarA", "Buy the box: one thing, Gilded at least"), { 14, 0, 0, 0 }, G::Gift, G::Nothing },
			  { LOCTEXT("PedlarB", "Swap three herbs for what rolls about in his sleeve: a lens"), { 0, 0, 3, 0 }, G::Lens, G::Nothing },
			  { LOCTEXT("PedlarC", "Wish him a good road"), {}, G::Leave, G::Nothing } }, 1 },
		{ TEXT("HurtBailiff"), ESort::Choice, LOCTEXT("HurtBailiff", "A bailiff who bleeds"),
			LOCTEXT("HurtBailiffS", "He has lost his shield, his men and a good deal of blood. He does not beg. He says only that he knows which way his people walk tonight, and that he would remember a kindness, and also the other thing."),
			{ { LOCTEXT("HurtBailiffA", "Give him a tonic. He will come back"), { 0, 1, 0, 0 }, G::Friend, G::Map },
			  { LOCTEXT("HurtBailiffB", "Bind him up with herbs, and hear where the hidden room is"), { 0, 0, 2, 0 }, G::Secret, G::Nothing },
			  { LOCTEXT("HurtBailiffC", "Send him on, and keep what he dropped"), {}, G::Parts, G::Footpads } }, 6 },
		{ TEXT("MapChild"), ESort::Choice, LOCTEXT("MapChild", "A child with a map"),
			LOCTEXT("MapChildS", "The map is drawn on the back of a bill. It is a good map. The child wants something hot for it, or something shiny, and has all night, and has already sat down, and is looking at your pot."),
			{ { LOCTEXT("MapChildA", "Something hot: two herbs for the whole map"), { 0, 0, 2, 0 }, G::Map, G::Secret },
			  { LOCTEXT("MapChildB", "Something shiny: filings, and a coin of luck back"), { 8, 0, 0, 0 }, G::Luck, G::Nothing },
			  { LOCTEXT("MapChildC", "Give your place by the fire, and ask for nothing"), {}, G::Friend, G::Nothing } }, 1 },
		{ TEXT("ScrapPair"), ESort::Choice, LOCTEXT("ScrapPair", "Two sisters with a handcart"),
			LOCTEXT("ScrapPairS", "One pulls, one counts. They take what others leave, and tonight they have too much of one thing and too little of another. They unfold a blanket on the stones and lay everything on it in rows."),
			{ { LOCTEXT("ScrapPairA", "Two parts for a thing that is Gilded at least"), { 0, 0, 0, 2 }, G::Gift, G::Nothing },
			  { LOCTEXT("ScrapPairB", "Filings for five parts of this region"), { 9, 0, 0, 0 }, G::Parts, G::Nothing },
			  { LOCTEXT("ScrapPairC", "Help them with the cart, and pass"), {}, G::Friend, G::Nothing } }, 4 },

		// Bad. Four seconds from the first sound, and every one of them leaves something behind.
		{ TEXT("Footpads"), ESort::Bad, LOCTEXT("FootpadsN", "Soft shoes"),
			LOCTEXT("FootpadsS", "The fire is too bright, and somebody has counted your bags. Shoes on stone, three pairs. Get up."), {}, 2 },
		{ TEXT("NightWarden"), ESort::Bad, LOCTEXT("NightWardenN", "The night warden"),
			LOCTEXT("NightWardenS", "Open fires are forbidden on this floor. He has come alone, because so far that has always been enough. Get up."), {}, 5 },
		{ TEXT("HungryOnes"), ESort::Bad, LOCTEXT("HungryOnesN", "Eyes beyond the light"),
			LOCTEXT("HungryOnesS", "They have smelled the pot. First two eyes, then ten, low above the ground, and a scratching from all sides. Get up."), {}, 1 },
	};
	return Table;
}

const GloamCampRules::FVisitor* GloamCampRules::FindVisitor(FName Id) { return Visitors().FindByPredicate([Id](const FVisitor& One) { return One.Id == Id; }); }

FName GloamCampRules::Visitor(const FGloamTradesSave& Save, int32 HeroSeed, int32 Stretch, int32 Floor)
{
	if (Save.CampActs.Contains(Watch)) { return FName(); }
	if (Save.Friends > 0) { return TEXT("FreedMan"); }
	FRandomStream Rng(static_cast<int32>(HashCombine(HashCombine(static_cast<uint32>(HeroSeed), 0xCA3Bu), static_cast<uint32>(Stretch))));
	if (Rng.FRand() >= VisitShare) { return FName(); }
	// First the kind of night, so that a sort does not come oftener because it has more rows: 45% good, 35% a choice, 20% bad.
	const float Roll = Rng.FRand();
	const ESort Sort = Roll < 0.45f ? ESort::Good : Roll < 0.8f ? ESort::Choice : ESort::Bad;
	TArray<FName> Left, Old;
	for (const FVisitor& One : Visitors())
	{
		// Who owes him nothing does not come: that one has a night of his own.
		if (One.Sort != Sort || Floor < One.FromFloor || One.Id == TEXT("FreedMan")) { continue; }
		(Save.Nights.Contains(One.Id) ? Old : Left).Add(One.Id);
	}
	const float Pick = Rng.FRand();
	const TArray<FName>& From = Left.Num() > 0 ? Left : Old;
	return From.Num() > 0 ? From[FMath::Min(From.Num() - 1, static_cast<int32>(Pick * From.Num()))] : FName();
}

FName GloamCampRules::Settle(FGloamTradesSave& Save, int32 HeroSeed, int32 Stretch, int32 Floor)
{
	Save.Night = Visitor(Save, HeroSeed, Stretch, Floor);
	Save.bNightDone = Save.Night.IsNone();
	if (Save.Night.IsNone()) { return Save.Night; }
	if (Save.Night == TEXT("FreedMan")) { Save.Friends = FMath::Max(0, Save.Friends - 1); }
	Save.Nights.Remove(Save.Night);
	Save.Nights.Add(Save.Night);
	while (Save.Nights.Num() > FGloamTradesSave::MostNights) { Save.Nights.RemoveAt(0); }
	return Save.Night;
}

int32 GloamCampRules::PriceOf(const FPrice& Price, int32 Floor, float Share)
{
	return Price.Filings <= 0 ? 0 : FMath::Max(1, static_cast<int32>(Price.Filings * (10.f + FMath::Clamp(Floor, 1, 900)) * Share + 0.5f));
}

#undef LOCTEXT_NAMESPACE
