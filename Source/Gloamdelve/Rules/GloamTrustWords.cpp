// The secrets of the five and who they can become. A line is one breath: fourteen words at most.
#include "Rules/GloamTrust.h"

#define LOCTEXT_NAMESPACE "GloamTrustWords"

namespace GloamTrustWordsLocal
{
	using GloamTrust::FEnding;
	using GloamTrust::FSecret;

	const TArray<FSecret> NoSecrets{};

	TArray<FSecret> OfWenna()
	{
		return {
			{ TEXT("WennaKeys"), LOCTEXT("WKeys", "The key she kept"),
				{ LOCTEXT("WKeys1", "I still have the key to that house. They changed nothing. I checked."),
					LOCTEXT("WKeys2", "The family lives above a net shop now. Four in one room."),
					LOCTEXT("WKeys3", "When I hold a door, I hold that one.") },
				TEXT("LeaderFelled"), 3, LOCTEXT("WKeysWish", "Fell three who give the orders"),
				LOCTEXT("WKeysClose", "Three who gave orders. None of them signed anything. Thank you."), 0 },
			{ TEXT("WennaLedger"), LOCTEXT("WLedger", "Forty-one doors"),
				{ LOCTEXT("WLedger1", "Forty-one doors. I wrote each of them down, in good ink."),
					LOCTEXT("WLedger2", "The last one I took off its hinges and walked away with it."),
					LOCTEXT("WLedger3", "Some nights I knock on it from the outside. Nobody lets me in."),
					LOCTEXT("WLedger4", "So let us knock on somebody who has earned it.") },
				TEXT("EliteFelled"), 8, LOCTEXT("WLedgerWish", "Fell eight elites"),
				LOCTEXT("WLedgerClose", "I have torn a page out of my book. It feels lighter."), 1 },
			{ TEXT("WennaBrother"), LOCTEXT("WBrother", "The other bailiff"),
				{ LOCTEXT("WBrother1", "My brother took the badge the day I gave it back."),
					LOCTEXT("WBrother2", "If you meet a bailiff with my chin, leave him to me."),
					LOCTEXT("WBrother3", "No. Leave him standing. I will do the talking.") },
				TEXT("CleanFloor"), 2, LOCTEXT("WBrotherWish", "Look into every corner: leave nobody standing on two floors"),
				LOCTEXT("WBrotherClose", "He was not among them. I had to be sure. Thank you."), 0 },
		};
	}

	TArray<FSecret> OfIsolt()
	{
		return {
			{ TEXT("IsoltTenant"), LOCTEXT("ITenant", "The bad year"),
				{ LOCTEXT("ITenant1", "The year I lived ashore, the floor gave way under the cradle."),
					LOCTEXT("ITenant2", "I caught her. By one hand, by the rope of the lamp."),
					LOCTEXT("ITenant3", "She sails now. She laughs at me. I have never let go.") },
				TEXT("LateDodge"), 12, LOCTEXT("ITenantWish", "Step aside at the last moment twelve times"),
				LOCTEXT("ITenantClose", "You are quick. Quick is what counts. She would like you."), 0 },
			{ TEXT("IsoltWhale"), LOCTEXT("IWhale", "The one that looked at her"),
				{ LOCTEXT("IWhale1", "I had it on the rope once. The big one. It looked at me."),
					LOCTEXT("IWhale2", "I cut the line. The crew never forgave me, and they were right."),
					LOCTEXT("IWhale3", "I will not cut it a second time.") },
				TEXT("BeastFelled"), 2, LOCTEXT("IWhaleWish", "Bring down two rare beasts"),
				LOCTEXT("IWhaleClose", "Two. And I did not look away. That is that, then."), 1 },
			{ TEXT("IsoltMap"), LOCTEXT("IMap", "What she writes down"),
				{ LOCTEXT("IMap1", "I draw every floor we cross. Where it is thin. Where it hums."),
					LOCTEXT("IMap2", "They are not floors. Put side by side, they are ribs."),
					LOCTEXT("IMap3", "Do not tell the others. They sleep badly as it is.") },
				TEXT("RoomUsed"), 6, LOCTEXT("IMapWish", "Let the room strike three at once, six times"),
				LOCTEXT("IMapClose", "You see? It moves when you push it. Everything here does."), 0 },
		};
	}

	TArray<FSecret> OfCorvin()
	{
		return {
			{ TEXT("CorvinLetter"), LOCTEXT("CLetter", "A letter he never sent"),
				{ LOCTEXT("CLetter1", "I tied my own sister to an old man who feared the dark."),
					LOCTEXT("CLetter2", "It was a very good knot. That is rather the trouble."),
					LOCTEXT("CLetter3", "I have written to her nineteen times. The stamps alone.") },
				TEXT("AnimalPetted"), 6, LOCTEXT("CLetterWish", "Six kind hands for the animals of the harbor"),
				LOCTEXT("CLetterClose", "I posted the letter. All nineteen, in fact. It was quite a parcel."), 0 },
			{ TEXT("CorvinFlame"), LOCTEXT("CFlame", "What the light is made of"),
				{ LOCTEXT("CFlame1", "May I say something dreadful? The wick does not burn oil."),
					LOCTEXT("CFlame2", "It burns whatever people meant to say to one another."),
					LOCTEXT("CFlame3", "I should so like to put every one of them out.") },
				TEXT("BigReaction"), 6, LOCTEXT("CFlameWish", "Six reactions that reach four"),
				LOCTEXT("CFlameClose", "Such a noise, and then such quiet. Thank you. I mean the quiet."), 1 },
			{ TEXT("CorvinGarden"), LOCTEXT("CGarden", "The plot he pays for"),
				{ LOCTEXT("CGarden1", "I rent a garden, two meters by one. It has never had light."),
					LOCTEXT("CGarden2", "I bring it something from below whenever I can. It is not fussy."),
					LOCTEXT("CGarden3", "Something white has come up. I have not dared to name it.") },
				TEXT("PartsGathered"), 4, LOCTEXT("CGardenWish", "Carry four useful things home from a floor, four times"),
				LOCTEXT("CGardenClose", "It has opened. It smells of rain. Neither of us was prepared."), 0 },
		};
	}

	TArray<FSecret> OfBiscuit()
	{
		return {
			{ TEXT("BiscuitLitter"), LOCTEXT("BLitter", "Six bowls"),
				{ LOCTEXT("BLitter1", "(Leads you to a hollow behind the kennel. Six bowls stand in it.)"),
					LOCTEXT("BLitter2", "(Five are dry. He pushes his food into the sixth, and waits.)"),
					LOCTEXT("BLitter3", "(Then he looks toward the hatch. He would know them by the smell.)") },
				TEXT("LeaderFelled"), 3, LOCTEXT("BLitterWish", "Fell three who lead a pack"),
				LOCTEXT("BLitterClose", "(Carries the sixth bowl to the kennel. It is his own now.)"), 0 },
			{ TEXT("BiscuitHoard"), LOCTEXT("BHoard", "Where the boots go"),
				{ LOCTEXT("BHoard1", "(Digs. Eleven boots, a teaspoon, and somebody's spectacles.)"),
					LOCTEXT("BHoard2", "(They are laid out in pairs. One of each pair is missing.)"),
					LOCTEXT("BHoard3", "(He is not stealing them. He is looking for the owners.)") },
				TEXT("HurriedFloor"), 3, LOCTEXT("BHoardWish", "Three floors at a run, each in under three minutes"),
				LOCTEXT("BHoardClose", "(Has found the other spectacles. Nobody asks how.)"), 1 },
			{ TEXT("BiscuitName"), LOCTEXT("BName", "The collar"),
				{ LOCTEXT("BName1", "(Shows you the old collar under his fur. There is a name on it.)"),
					LOCTEXT("BName2", "(It is not Biscuit. He watches you read it.)"),
					LOCTEXT("BName3", "(You say Biscuit. His tail starts before you have finished.)") },
				TEXT("AnimalPetted"), 5, LOCTEXT("BNameWish", "Five kind hands, for him or any other animal"),
				LOCTEXT("BNameClose", "(The old collar lies at the bottom of the harbor. He pushed it.)"), 0 },
		};
	}

	TArray<FSecret> OfNan()
	{
		return {
			{ TEXT("NanFirst"), LOCTEXT("NFirst", "Older than the harbor"),
				{ LOCTEXT("NFirst1", "(Scratches the lid of her shell clean. Under the weed there is a date.)"),
					LOCTEXT("NFirst2", "(The harbor was built forty years after it.)"),
					LOCTEXT("NFirst3", "(She taps the hatch once. She knew the one who made it.)") },
				TEXT("CleanFloor"), 2, LOCTEXT("NFirstWish", "Tidy up: leave nobody standing on two floors"),
				LOCTEXT("NFirstClose", "(Closes both eyes at once. You have not seen her do that before.)"), 0 },
			{ TEXT("NanLamp"), LOCTEXT("NLamp", "Who lit the lamp"),
				{ LOCTEXT("NLamp1", "(Turns her lamp right up. A small hand is drawn on the glass.)"),
					LOCTEXT("NLamp2", "(It has been traced over again and again, so that it stays.)"),
					LOCTEXT("NLamp3", "(She turns it down. That was the only time today.)") },
				TEXT("PartsGathered"), 4, LOCTEXT("NLampWish", "Carry four useful things home from a floor, four times"),
				LOCTEXT("NLampClose", "(There is a second hand on the glass. It looks like yours.)"), 0 },
			{ TEXT("NanGrudge"), LOCTEXT("NGrudge", "The missing tip"),
				{ LOCTEXT("NGrudge1", "(Shows you the tip that is missing from the big claw.)"),
					LOCTEXT("NGrudge2", "(Then something in a jar. It is the ear of a very large animal.)"),
					LOCTEXT("NGrudge3", "(The jar has room for one more.)") },
				TEXT("BeastFelled"), 2, LOCTEXT("NGrudgeWish", "Bring down two rare beasts"),
				LOCTEXT("NGrudgeClose", "(Shuts the jar. Puts it where the cats can see it.)"), 1 },
		};
	}

	TArray<FEnding> MakeEndings()
	{
		return {
			{ TEXT("WennaDoor"), LOCTEXT("WDoor", "The Door"), LOCTEXT("WDoorTitle", "Wenna, who lets people in"),
				LOCTEXT("WDoorDoes", "Hold the Door lasts 4.5 seconds instead of 3, and the door covers a third more."),
				{ LOCTEXT("WDoorA", "I thought I was guarding a door. I was guarding whoever stood behind it."),
					LOCTEXT("WDoorB", "I am having hinges made. Somebody is going to live there.") },
				{ TEXT("BackToWall"), TEXT("Improved"), TEXT("AnimalPetted"), TEXT("CleanFloor") } },
			{ TEXT("WennaKnocker"), LOCTEXT("WKnocker", "The Knocker"), LOCTEXT("WKnockerTitle", "Wenna, who knocks first"),
				LOCTEXT("WKnockerDoes", "Her own blows are a fifth stronger. Not Today strikes twice as hard and stuns for 1.4 seconds."),
				{ LOCTEXT("WKnockerA", "Forty-one times I knocked for the wrong people."),
					LOCTEXT("WKnockerB", "Now I choose the doors. And I have stopped waiting for an answer.") },
				{ TEXT("LeaderFelled"), TEXT("EliteFelled"), TEXT("HurriedFloor"), TEXT("BigReaction") } },

			{ TEXT("IsoltAnchor"), LOCTEXT("IAnchor", "The Anchor"), LOCTEXT("IAnchorTitle", "Isolt, who holds on"),
				LOCTEXT("IAnchorDoes", "Line Out pins two foes at once, for 2.2 seconds instead of 1.5."),
				{ LOCTEXT("IAnchorA", "A floor gives way because nobody holds it. So I will hold it."),
					LOCTEXT("IAnchorB", "Tie the end round your belt. No, tighter. There.") },
				{ TEXT("LateDodge"), TEXT("RoomUsed"), TEXT("CleanFloor"), TEXT("PartsGathered") } },
			{ TEXT("IsoltHarpoon"), LOCTEXT("IHarpoon", "The Harpoon"), LOCTEXT("IHarpoonTitle", "Isolt, who does not cut the line"),
				LOCTEXT("IHarpoonDoes", "High Tide throws eight harpoons instead of five."),
				{ LOCTEXT("IHarpoonA", "I have been running from floors. Let them try running from me."),
					LOCTEXT("IHarpoonB", "Eight in the quiver now. My mother had no name for that.") },
				{ TEXT("BeastFelled"), TEXT("LeaderFelled"), TEXT("HurriedFloor"), TEXT("EliteFelled") } },

			{ TEXT("CorvinLight"), LOCTEXT("CLight", "The Lamplighter"), LOCTEXT("CLightTitle", "Corvin, who asks for nothing"),
				LOCTEXT("CLightDoes", "Borrowed Light mends 8% instead of 6%, and comes as soon as you are under 65%."),
				{ LOCTEXT("CLightA", "I shall light them again. Only the lamps this time. No knots."),
					LOCTEXT("CLightB", "Would you hold the ladder? People always held the ladder. I had forgotten.") },
				{ TEXT("AnimalPetted"), TEXT("PartsGathered"), TEXT("Improved"), TEXT("LateDodge") } },
			{ TEXT("CorvinDark"), LOCTEXT("CDark", "The Snuffer"), LOCTEXT("CDarkTitle", "Corvin, who puts it out"),
				LOCTEXT("CDarkDoes", "Good Night lasts 3 seconds instead of 2 and comes round sooner."),
				{ LOCTEXT("CDarkA", "The dark never tied anybody to anything. I find I trust it."),
					LOCTEXT("CDarkB", "I shall go round and say good night to all of them. By name.") },
				{ TEXT("BigReaction"), TEXT("EliteFelled"), TEXT("LeaderFelled"), TEXT("CleanFloor") } },

			{ TEXT("BiscuitGuard"), LOCTEXT("BGuard", "The Guard Dog"), LOCTEXT("BGuardTitle", "Biscuit, of nobody's doorstep but yours"),
				LOCTEXT("BGuardDoes", "His bite is a quarter stronger, and he herds more often."),
				{ LOCTEXT("BGuardA", "(Sleeps across the threshold now. You step over him. He counts you.)"),
					LOCTEXT("BGuardB", "(Something growled out there. He growled back, and it stopped.)") },
				{ TEXT("LeaderFelled"), TEXT("EliteFelled"), TEXT("BackToWall"), TEXT("CleanFloor") } },
			{ TEXT("BiscuitFetch"), LOCTEXT("BFetch", "The Retriever"), LOCTEXT("BFetchTitle", "Biscuit, finder of the other boot"),
				LOCTEXT("BFetchDoes", "He fetches from 20 meters instead of 12, and his Howl lasts 7 seconds instead of 5."),
				{ LOCTEXT("BFetchA", "(Has decided what he is for. It is bringing things back.)"),
					LOCTEXT("BFetchB", "(Even you. He has practiced on a sack of the same weight.)") },
				{ TEXT("HurriedFloor"), TEXT("PartsGathered"), TEXT("AnimalPetted"), TEXT("LateDodge") } },

			{ TEXT("NanShell"), LOCTEXT("NShell", "The Shell"), LOCTEXT("NShellTitle", "Old Nan, who was here first"),
				LOCTEXT("NShellDoes", "Shell answers smaller blows, from 9% of your health instead of 12%, and comes round sooner."),
				{ LOCTEXT("NShellA", "(Moves over in her bath. By a hand's width. It is meant for you.)"),
					LOCTEXT("NShellB", "(From today on whatever wants you has to ask her.)") },
				{ TEXT("CleanFloor"), TEXT("PartsGathered"), TEXT("Improved"), TEXT("AnimalPetted") } },
			{ TEXT("NanClaw"), LOCTEXT("NClaw", "The Claw"), LOCTEXT("NClawTitle", "Old Nan, who has had enough"),
				LOCTEXT("NClawDoes", "Snip is worth 2.6 times weapon damage instead of 2 and comes round sooner."),
				{ LOCTEXT("NClawA", "(Has sharpened the big claw on the bell. The bell is a semitone higher.)"),
					LOCTEXT("NClawB", "(The harbor pretends not to have heard it. Wisely.)") },
				{ TEXT("BeastFelled"), TEXT("EliteFelled"), TEXT("BackToWall"), TEXT("LeaderFelled") } },
		};
	}
}

const TArray<GloamTrust::FSecret>& GloamTrust::Secrets(EGloamCompanion Who)
{
	using namespace GloamTrustWordsLocal;
	static const TArray<FSecret> Wenna = OfWenna();
	static const TArray<FSecret> Isolt = OfIsolt();
	static const TArray<FSecret> Corvin = OfCorvin();
	static const TArray<FSecret> Biscuit = OfBiscuit();
	static const TArray<FSecret> Nan = OfNan();
	switch (Who)
	{
	case EGloamCompanion::Wenna:   return Wenna;
	case EGloamCompanion::Isolt:   return Isolt;
	case EGloamCompanion::Corvin:  return Corvin;
	case EGloamCompanion::Biscuit: return Biscuit;
	case EGloamCompanion::OldNan:  return Nan;
	default:                       return NoSecrets;
	}
}

const GloamTrust::FEnding* GloamTrust::Endings(EGloamCompanion Who)
{
	static const TArray<FEnding> All = GloamTrustWordsLocal::MakeEndings();
	return IsOneOfFive(Who) ? &All[(GloamIndex(Who) - 1) * 2] : nullptr;
}

FText GloamTrust::AwayWords(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	const FGloamBond& Between = Bond(Hero, Who);
	if (!Between.bAway) { return FText(); }
	FName Likes[2];
	FName Dislike;
	Temper(Hero, Who, Likes, Dislike);
	const int32 Floors = FMath::Max(AwayLeast - Between.AwayFloors, 0);
	if (Between.Amends >= AmendsNeed)
	{
		return Floors > 0 ? FText::Format(LOCTEXT("AwayWon", "Has heard good things of you. {0} more floors, then they are back."), Floors)
			: LOCTEXT("AwaySoon", "Is on the way back.");
	}
	return FText::Format(LOCTEXT("AwayWants", "Has left. What would be heard of: {0}, or {1}. Without that they come by themselves after {2} floors."),
		Deed(Likes[0])->Good, Deed(Likes[1])->Good, FMath::Max(AwayMost - Between.AwayFloors, 0));
}

#undef LOCTEXT_NAMESPACE
