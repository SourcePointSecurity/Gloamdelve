// Who the five companions are, what they like, what they wear, and what they say. Docs/DESIGN_V4.md 6.5.
// Everything here is a plain rule on the saved hero; the bodies are in Foes/GloamCompanion.cpp.
#include "Foes/GloamCompanion.h"

#include "Foes/GloamYoungBody.h"
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamTrust.h"

#define LOCTEXT_NAMESPACE "GloamCompanions"

namespace GloamCompanionRulesLocal
{
	using EWho = EGloamCompanion;
	using EWhat = EGloamCompanionLikes;
	using ETalk = EGloamCompanionTalk;

	const FGloamItem& NoItem()
	{
		static const FGloamItem Empty;
		return Empty;
	}

	float Sound(float Value, float Least, float Most) { return FMath::IsFinite(Value) ? FMath::Clamp(Value, Least, Most) : Least; }

	TArray<FGloamCompanionRow> MakeRows()
	{
		TArray<FGloamCompanionRow> Out;
		Out.SetNum(GloamCount<EGloamCompanion>());

		{
			FGloamCompanionRow& R = Out[GloamIndex(EWho::Wenna)];
			R.Who = EWho::Wenna;
			R.Name = LOCTEXT("WennaName", "Wenna Tarrow");
			R.Short = LOCTEXT("WennaShort", "Wenna");
			R.Trade = LOCTEXT("WennaTrade", "bailiff without a badge");
			R.Story = LOCTEXT("WennaStory", "She was sent to put a family out of their house. She came back without the family, without the badge, and with the front door. She has carried it ever since, in case somebody needs one.");
			R.MeetWhere = LOCTEXT("WennaWhere", "Somebody with a green front door has been seen from floor 7 down.");
			R.Health = 1.30f; R.Blow = 0.30f; R.Every = 1.2f; R.Reach = 120.f;
			R.Skills[0] = { LOCTEXT("HoldTheDoor", "Hold the Door"), LOCTEXT("HoldTheDoorBlurb", "Stands before you for 3 seconds. No shot gets past the door."), 14.f };
			R.Skills[1] = { LOCTEXT("NotToday", "Not Today"), LOCTEXT("NotTodayBlurb", "A foe that winds up a heavy blow beside her is knocked out of it."), 10.f };
			R.Skills[2] = { LOCTEXT("OpenHouse", "Open House"), LOCTEXT("OpenHouseBlurb", "Throws the door. Wide, 1.5 times weapon damage, and it shakes the guard of large foes."), 20.f };
			R.Likes[0] = { EWhat::FinishingMove, 2.f, LOCTEXT("LikeFinishing", "felling a large foe while it stands open") };
			R.Likes[1] = { EWhat::TradersRoad, 4.f, LOCTEXT("LikeTrader", "the Trader's Road") };
			R.Likes[2] = { EWhat::HarbourThingBroken, -2.f, LOCTEXT("DislikeBroken", "breaking what belongs to the harbor folk") };
			R.Likes[3] = { EWhat::EliteLeft, -2.f, LOCTEXT("DislikeEliteLeft", "leaving elites behind that still stand") };
			R.GiftName = LOCTEXT("WennaGiftName", "The Badge, Bent Double");
			R.Gift = LOCTEXT("WennaGift", "Shots hurt you 5% less.");
		}
		{
			FGloamCompanionRow& R = Out[GloamIndex(EWho::Isolt)];
			R.Who = EWho::Isolt;
			R.Name = LOCTEXT("IsoltName", "Isolt Fenn");
			R.Short = LOCTEXT("IsoltShort", "Isolt");
			R.Trade = LOCTEXT("IsoltTrade", "harpooner who does not trust floors");
			R.Story = LOCTEXT("IsoltStory", "Born on a boat, raised on a boat, and once, for one bad year, a tenant. A floor that does not rock is waiting for something, she says. So far the delve has proved her right every day.");
			R.MeetWhere = LOCTEXT("IsoltWhere", "From floor 11 down, wherever there is water on the floor, listen for somebody arguing with the ground.");
			R.Health = 0.80f; R.Blow = 0.45f; R.Every = 1.0f; R.Reach = 900.f;
			R.Skills[0] = { LOCTEXT("LineOut", "Line Out"), LOCTEXT("LineOutBlurb", "A harpoon on a rope pins the foe nearest to you for 1.5 seconds."), 12.f };
			R.Skills[1] = { LOCTEXT("WetWork", "Wet Work"), LOCTEXT("WetWorkBlurb", "Her next three harpoons are Brine and leave foes wet. Volt likes that."), 14.f };
			R.Skills[2] = { LOCTEXT("HighTide", "High Tide"), LOCTEXT("HighTideBlurb", "Five harpoons, one after the other, straight through everything in the way."), 25.f };
			R.Likes[0] = { EWhat::Secret, 3.f, LOCTEXT("LikeSecret", "hidden rooms") };
			R.Likes[1] = { EWhat::WaterReaction, 1.f, LOCTEXT("LikeWater", "foes shocked through water") };
			R.Likes[2] = { EWhat::BoilerDeeps, -2.f, LOCTEXT("DislikeBoiler", "the Boiler Deeps") };
			R.Likes[3] = { EWhat::StoodStill, -1.f, LOCTEXT("DislikeStill", "standing still in a fight") };
			R.GiftName = LOCTEXT("IsoltGiftName", "A Fathom of Her Own Rope");
			R.Gift = LOCTEXT("IsoltGift", "Your skills reach 5% further.");
		}
		{
			FGloamCompanionRow& R = Out[GloamIndex(EWho::Corvin)];
			R.Who = EWho::Corvin;
			R.Name = LOCTEXT("CorvinName", "Corvin Thrupp");
			R.Short = LOCTEXT("CorvinShort", "Corvin");
			R.Trade = LOCTEXT("CorvinTrade", "priest of the wick, retired");
			R.Story = LOCTEXT("CorvinStory", "For nineteen years he tied people together by a burning wick and told them it was comfort. One evening he looked at the knots. He resigned in writing, thanked everybody, and took his lamp pole with him.");
			R.MeetWhere = LOCTEXT("CorvinWhere", "From floor 16 down, a Wick Priest who falls sometimes leaves behind one who has had enough.");
			R.Health = 0.70f; R.Blow = 0.30f; R.Every = 1.1f; R.Reach = 700.f;
			R.Element = EGloamElement::Ember;
			R.Skills[0] = { LOCTEXT("BorrowedLight", "Borrowed Light"), LOCTEXT("BorrowedLightBlurb", "Mends 6% of your health when you are under half."), 18.f };
			R.Skills[1] = { LOCTEXT("Unlinking", "Unlinking"), LOCTEXT("UnlinkingBlurb", "Breaks priest links and interrupts songs, healing and speed boosts."), 15.f };
			R.Skills[2] = { LOCTEXT("GoodNight", "Good Night"), LOCTEXT("GoodNightBlurb", "Puts the light out for every foe close by. For 2 seconds they strike at nothing."), 30.f };
			R.Likes[0] = { EWhat::Shrine, 2.f, LOCTEXT("LikeShrine", "shrines") };
			R.Likes[1] = { EWhat::ErrandEnded, 4.f, LOCTEXT("LikeErrand", "errands brought to their end") };
			R.Likes[2] = { EWhat::ManyTonics, -2.f, LOCTEXT("DislikeTonics", "more than two tonics on one floor") };
			R.Likes[3] = { EWhat::Omens, -1.f, LOCTEXT("DislikeOmens", "omens") };
			R.GiftName = LOCTEXT("CorvinGiftName", "A Lamp That Asks for Nothing");
			R.Gift = LOCTEXT("CorvinGift", "Out of a fight you mend 1% of your health every 5 seconds.");
		}
		{
			FGloamCompanionRow& R = Out[GloamIndex(EWho::Biscuit)];
			R.Who = EWho::Biscuit;
			R.bAnimal = true;
			R.Name = LOCTEXT("BiscuitName", "Biscuit");
			R.Short = LOCTEXT("BiscuitShort", "Biscuit");
			R.Trade = LOCTEXT("BiscuitTrade", "young kelp hound with one white ear");
			R.Story = LOCTEXT("BiscuitStory", "The smallest of a litter that nobody will admit to having fed. He learned to swim by falling in, to fetch by stealing, and to sit by getting tired. He has never once been told that he is dangerous.");
			R.MeetWhere = LOCTEXT("BiscuitWhere", "He comes when the harbor has a kennel with straw in it.");
			R.Health = 0.90f; R.Blow = 0.35f; R.Every = 0.8f; R.Reach = 95.f;
			R.Skills[0] = { LOCTEXT("FetchName", "Fetch"), LOCTEXT("FetchBlurb", "Brings you what lies about, up to 12 meters away."), 4.f };
			R.Skills[1] = { LOCTEXT("HerdName", "Herd"), LOCTEXT("HerdBlurb", "Runs once round a group of foes and drives them together."), 16.f };
			R.Skills[2] = { LOCTEXT("HowlName", "Howl"), LOCTEXT("HowlBlurb", "You move 10% faster and strike 8% harder for 5 seconds."), 24.f };
			R.Likes[0] = { EWhat::LongStreak, 2.f, LOCTEXT("LikeStreak", "ten foes in one breath") };
			R.Likes[1] = { EWhat::Smashing, 1.f, LOCTEXT("LikeSmash", "smashing things") };
			R.Likes[2] = { EWhat::LeftDown, -2.f, LOCTEXT("DislikeLeft", "being left lying") };
			R.Likes[3] = { EWhat::VoltStorm, -1.f, LOCTEXT("DislikeVolt", "volt in the air") };
			R.GiftName = LOCTEXT("BiscuitGiftName", "The Other Boot");
			R.Gift = LOCTEXT("BiscuitGift", "You move 4% faster.");
		}
		{
			FGloamCompanionRow& R = Out[GloamIndex(EWho::OldNan)];
			R.Who = EWho::OldNan;
			R.bAnimal = true;
			R.Name = LOCTEXT("NanName", "Old Nan");
			R.Short = LOCTEXT("NanShort", "Old Nan");
			R.Trade = LOCTEXT("NanTrade", "lantern crab the size of a barrel");
			R.Story = LOCTEXT("NanStory", "She was here before the harbor. She has outlived four bells, two mayors and every cat, and she holds all of it against somebody. When she sulks the lamp on her back goes brown.");
			R.MeetWhere = LOCTEXT("NanWhere", "She moves in when the kennel gets its run.");
			R.Health = 1.60f; R.Blow = 0.55f; R.Every = 1.6f; R.Reach = 115.f;
			R.Skills[0] = { LOCTEXT("ShellName", "Shell"), LOCTEXT("ShellBlurb", "Takes half the harm of one large blow that was meant for you."), 12.f };
			R.Skills[1] = { LOCTEXT("LampOut", "Lamp Out"), LOCTEXT("LampOutBlurb", "Her lamp shows hidden ways, traps and buried foes within 9 meters. Always."), 0.f };
			R.Skills[2] = { LOCTEXT("SnipName", "Snip"), LOCTEXT("SnipBlurb", "Twice weapon damage. Plates and shields come apart."), 14.f };
			R.Likes[0] = { EWhat::Chest, 2.f, LOCTEXT("LikeChest", "chests") };
			R.Likes[1] = { EWhat::NoHarmTaken, 4.f, LOCTEXT("LikeNoHarm", "a floor on which nothing touched you") };
			R.Likes[2] = { EWhat::Fire, -1.f, LOCTEXT("DislikeFire", "fire") };
			R.Likes[3] = { EWhat::ManyDodges, -2.f, LOCTEXT("DislikeDodges", "more than thirty dodges on one floor") };
			R.GiftName = LOCTEXT("NanGiftName", "A Plate of Her Old Shell");
			R.Gift = LOCTEXT("NanGift", "You have 6% more armor.");
		}
		return Out;
	}

	using FTalk = TMap<int32, TArray<FText>>;
	int32 TalkKey(EWho Who, ETalk When) { return GloamIndex(Who) * 64 + static_cast<int32>(When); }

	FTalk MakeTalk()
	{
		FTalk Out;
		const auto Put = [&Out](EWho Who, ETalk When, std::initializer_list<FText> Lines) { Out.Add(TalkKey(Who, When), TArray<FText>(Lines)); };

		Put(EWho::Wenna, ETalk::Met, {
			LOCTEXT("WMet1", "Mind the door. It is the only one down here that still opens for people."),
			LOCTEXT("WMet2", "I used to put folk out of their homes. Now I carry the home. Shall we?") });
		Put(EWho::Wenna, ETalk::Comes, { LOCTEXT("WComes1", "Right. You knock, I will hold."), LOCTEXT("WComes2", "Let me get my door. No, it does not fold.") });
		Put(EWho::Wenna, ETalk::Stays, { LOCTEXT("WStays1", "Somebody has to mind the fire. Shut the hatch behind you.") });
		Put(EWho::Wenna, ETalk::Leaves, { LOCTEXT("WLeaves1", "You have company already. I will be at the fire, being patient about it.") });
		Put(EWho::Wenna, ETalk::Floor, {
			LOCTEXT("WFloor1", "New floor. Nobody has paid rent here in ages."),
			LOCTEXT("WFloor2", "I once served a notice on a house like this. The house ignored it."),
			LOCTEXT("WFloor3", "Stay behind the door and in front of the trouble."),
			LOCTEXT("WFloor4", "If anybody asks, we are inspecting the drains.") });
		Put(EWho::Wenna, ETalk::Boss, { LOCTEXT("WBoss1", "That one never opens to a polite knock."), LOCTEXT("WBoss2", "Big tenant. Bigger notice.") });
		Put(EWho::Wenna, ETalk::Quiet, {
			LOCTEXT("WQuiet1", "It is a good door. Oak, two coats of green, and a porthole for the look of it."),
			LOCTEXT("WQuiet2", "I gave the badge back. They charged me for the pin."),
			LOCTEXT("WQuiet3", "You can tell a lot about a place by how it takes a knock.") });
		Put(EWho::Wenna, ETalk::Liked, { LOCTEXT("WLiked1", "Now that is what I call served."), LOCTEXT("WLiked2", "Fair dealing. I had nearly forgotten what it looks like.") });
		Put(EWho::Wenna, ETalk::Disliked, { LOCTEXT("WDisliked1", "Somebody owned that."), LOCTEXT("WDisliked2", "We are leaving that one standing? I would have written it down.") });
		Put(EWho::Wenna, ETalk::SkillTwo, { LOCTEXT("WTwo1", "I have been watching how they swing. Next time I say no.") });
		Put(EWho::Wenna, ETalk::SkillThree, { LOCTEXT("WThree1", "It turns out a door goes a long way if you let go of it.") });
		Put(EWho::Wenna, ETalk::Keepsake, { LOCTEXT("WKeep1", "They sent the badge back to me. I bent it double. You have it.") });
		Put(EWho::Wenna, ETalk::Down, { LOCTEXT("WDown1", "Sitting. Only sitting."), LOCTEXT("WDown2", "Hold the door a moment, would you?") });
		Put(EWho::Wenna, ETalk::Up, { LOCTEXT("WUp1", "Where were we."), LOCTEXT("WUp2", "Still on my feet. Still employed, in a way.") });
		Put(EWho::Wenna, ETalk::HeroLow, { LOCTEXT("WLow1", "Behind me. Now."), LOCTEXT("WLow2", "You are leaking. Get behind the door.") });

		Put(EWho::Isolt, ETalk::Met, {
			LOCTEXT("IMet1", "You walk on this? By choice? Take me with you, I want to see how it ends."),
			LOCTEXT("IMet2", "Wet floor. Finally, one that is honest about it.") });
		Put(EWho::Isolt, ETalk::Comes, { LOCTEXT("IComes1", "I will come. I will not like the floor."), LOCTEXT("IComes2", "Rope, harpoon, spare rope. Ready.") });
		Put(EWho::Isolt, ETalk::Stays, { LOCTEXT("IStays1", "Good. The raft at least admits that it moves.") });
		Put(EWho::Isolt, ETalk::Leaves, { LOCTEXT("ILeaves1", "Two is a crew, three is a sinking. Find me at the fire.") });
		Put(EWho::Isolt, ETalk::Floor, {
			LOCTEXT("IFloor1", "It is quiet. Floors are quiet before they do it."),
			LOCTEXT("IFloor2", "Keep moving. What stands still down here gets counted as furniture."),
			LOCTEXT("IFloor3", "I knocked on it. It knocked back. I do not wish to discuss it."),
			LOCTEXT("IFloor4", "If it gives way, grab the rope. If the rope gives way, grab me.") });
		Put(EWho::Isolt, ETalk::Boss, { LOCTEXT("IBoss1", "Large, angry, and standing on a floor. I know whose side I am on."), LOCTEXT("IBoss2", "I have pulled bigger out of colder.") });
		Put(EWho::Isolt, ETalk::Quiet, {
			LOCTEXT("IQuiet1", "I rented a room once. The floor creaked at me every night. In my own language."),
			LOCTEXT("IQuiet2", "A boat tells you when it is unhappy. A floor just stops being there."),
			LOCTEXT("IQuiet3", "Count the tiles if you like. I count the gaps.") });
		Put(EWho::Isolt, ETalk::Liked, { LOCTEXT("ILiked1", "Ha! The wall was lying too."), LOCTEXT("ILiked2", "Water does the work. We only have to ask it.") });
		Put(EWho::Isolt, ETalk::Disliked, { LOCTEXT("IDisliked1", "Move! Do you want to take root?"), LOCTEXT("IDisliked2", "Hot floors. As if cold ones were not bad enough.") });
		Put(EWho::Isolt, ETalk::SkillTwo, { LOCTEXT("ITwo1", "I have a skin of brine left. Let us make them all as wet as I would like to be.") });
		Put(EWho::Isolt, ETalk::SkillThree, { LOCTEXT("IThree1", "Five in the quiver, one breath. My mother called that a high tide.") });
		Put(EWho::Isolt, ETalk::Keepsake, { LOCTEXT("IKeep1", "A fathom of rope. I cut it from my own. Do not make me explain it.") });
		Put(EWho::Isolt, ETalk::Down, { LOCTEXT("IDown1", "I knew it. I knew the floor was in on it."), LOCTEXT("IDown2", "I am lying on it. Get me off it.") });
		Put(EWho::Isolt, ETalk::Up, { LOCTEXT("IUp1", "Good. Up is good."), LOCTEXT("IUp2", "We never speak of that.") });
		Put(EWho::Isolt, ETalk::HeroLow, { LOCTEXT("ILow1", "You are going under. Kick!"), LOCTEXT("ILow2", "Back to the shallows, quick.") });

		Put(EWho::Corvin, ETalk::Met, {
			LOCTEXT("CMet1", "Please do not get up. I only wished to apologize for my colleagues."),
			LOCTEXT("CMet2", "I have resigned, you see. In writing. May I walk with you a little way?") });
		Put(EWho::Corvin, ETalk::Comes, { LOCTEXT("CComes1", "With pleasure. I shall try not to be a burden."), LOCTEXT("CComes2", "How kind of you to ask. Nobody ever used to ask.") });
		Put(EWho::Corvin, ETalk::Stays, { LOCTEXT("CStays1", "Of course. I shall keep the kettle on, and my opinions to myself.") });
		Put(EWho::Corvin, ETalk::Leaves, { LOCTEXT("CLeaves1", "I see you are in good hands. I shall find my own way up, thank you so much.") });
		Put(EWho::Corvin, ETalk::Floor, {
			LOCTEXT("CFloor1", "After you. No, truly, after you."),
			LOCTEXT("CFloor2", "I used to have a prayer for this. I find I manage without."),
			LOCTEXT("CFloor3", "Forgive the pole. One gets used to having something to hold."),
			LOCTEXT("CFloor4", "It is rather dark, is it not. I say that as somebody who was paid to disagree.") });
		Put(EWho::Corvin, ETalk::Boss, { LOCTEXT("CBoss1", "Oh dear. I believe it has noticed us."), LOCTEXT("CBoss2", "I am sure it has its reasons. Shall we decline them together?") });
		Put(EWho::Corvin, ETalk::Quiet, {
			LOCTEXT("CQuiet1", "The trick with a wick is to know when it has had enough. The trick with people too."),
			LOCTEXT("CQuiet2", "I wrote to the order. They answered that nobody has ever left. I found that rather sad."),
			LOCTEXT("CQuiet3", "You have a very restful way of not asking questions.") });
		Put(EWho::Corvin, ETalk::Liked, { LOCTEXT("CLiked1", "That was well done. If I may say so."), LOCTEXT("CLiked2", "A promise kept. One could start believing in things again.") });
		Put(EWho::Corvin, ETalk::Disliked, { LOCTEXT("CDisliked1", "Another tonic? I do not wish to pry."), LOCTEXT("CDisliked2", "An omen. I used to write those. We made them up on Tuesdays.") });
		Put(EWho::Corvin, ETalk::SkillTwo, { LOCTEXT("CTwo1", "I know how those knots are tied. I am afraid I tied a great many. I can untie them now.") });
		Put(EWho::Corvin, ETalk::SkillThree, { LOCTEXT("CThree1", "Should it all become too much, I could simply put the lights out. With your permission.") });
		Put(EWho::Corvin, ETalk::Keepsake, { LOCTEXT("CKeep1", "This lamp asks for nothing in return. I thought you should have the first one I ever lit that does.") });
		Put(EWho::Corvin, ETalk::Down, { LOCTEXT("CDown1", "Do go on without me. I shall just sit. How embarrassing."), LOCTEXT("CDown2", "My apologies. I seem to be on the floor.") });
		Put(EWho::Corvin, ETalk::Up, { LOCTEXT("CUp1", "Much better. Thank you for waiting."), LOCTEXT("CUp2", "There. Hardly singed.") });
		Put(EWho::Corvin, ETalk::HeroLow, { LOCTEXT("CLow1", "You look unwell. Please, take some of this light."), LOCTEXT("CLow2", "Forgive me for mentioning it, but you are bleeding.") });

		// The animals do not speak. Somebody writes down what they do.
		Put(EWho::Biscuit, ETalk::Met, { LOCTEXT("BMet1", "(Sits on your foot. That seems to settle it.)") });
		Put(EWho::Biscuit, ETalk::Comes, { LOCTEXT("BComes1", "(Runs three circles round you and brings somebody's boot.)"), LOCTEXT("BComes2", "(Is already at the hatch.)") });
		Put(EWho::Biscuit, ETalk::Stays, { LOCTEXT("BStays1", "(Lies down with his back to you. Looks to see whether you noticed.)") });
		Put(EWho::Biscuit, ETalk::Leaves, { LOCTEXT("BLeaves1", "(Goes home by himself, very slowly.)") });
		Put(EWho::Biscuit, ETalk::Floor, {
			LOCTEXT("BFloor1", "(Smells the wall. Sneezes at it.)"), LOCTEXT("BFloor2", "(Carries a bone that was not his.)"),
			LOCTEXT("BFloor3", "(Barks at his own echo and wins.)") });
		Put(EWho::Biscuit, ETalk::Boss, { LOCTEXT("BBoss1", "(Growls, from behind your leg.)") });
		Put(EWho::Biscuit, ETalk::Quiet, { LOCTEXT("BQuiet1", "(Scratches the white ear. Then, to be fair, the brown one.)"), LOCTEXT("BQuiet2", "(Has found a stick. It is a lever. He is keeping it.)") });
		Put(EWho::Biscuit, ETalk::Liked, { LOCTEXT("BLiked1", "(His whole back half is wagging.)"), LOCTEXT("BLiked2", "(Again! he says, in every way but words.)") });
		Put(EWho::Biscuit, ETalk::Disliked, { LOCTEXT("BDisliked1", "(Shows you the paw that hurts. Then the other three.)"), LOCTEXT("BDisliked2", "(All his fur stands up. He does not care for it.)") });
		Put(EWho::Biscuit, ETalk::SkillTwo, { LOCTEXT("BTwo1", "(Has been practicing on the cats. He can herd now.)") });
		Put(EWho::Biscuit, ETalk::SkillThree, { LOCTEXT("BThree1", "(Puts his head back and howls. Everything in you gets up.)") });
		Put(EWho::Biscuit, ETalk::Keepsake, { LOCTEXT("BKeep1", "(Brings you the other boot. He has thought about this for a long time.)") });
		Put(EWho::Biscuit, ETalk::Down, { LOCTEXT("BDown1", "(Lies down and looks at you.)") });
		Put(EWho::Biscuit, ETalk::Up, { LOCTEXT("BUp1", "(Shakes himself, all over you.)") });
		Put(EWho::Biscuit, ETalk::HeroLow, { LOCTEXT("BLow1", "(Whines, and pulls at your sleeve.)") });

		Put(EWho::OldNan, ETalk::Met, { LOCTEXT("NMet1", "(Looks you over with one eye at a time. Neither is pleased. She stays.)") });
		Put(EWho::OldNan, ETalk::Comes, { LOCTEXT("NComes1", "(Sighs through all her joints and gets up.)"), LOCTEXT("NComes2", "(Snaps at your bootlace. That means yes.)") });
		Put(EWho::OldNan, ETalk::Stays, { LOCTEXT("NStays1", "(Is back in the bath before you have finished the sentence.)") });
		Put(EWho::OldNan, ETalk::Leaves, { LOCTEXT("NLeaves1", "(Turns round. It takes a while. It is meant to be seen.)") });
		Put(EWho::OldNan, ETalk::Floor, {
			LOCTEXT("NFloor1", "(Has been here before. It was better then.)"), LOCTEXT("NFloor2", "(Turns up her lamp by as little as possible.)"),
			LOCTEXT("NFloor3", "(Clicks. It sounds like a complaint about the stairs.)") });
		Put(EWho::OldNan, ETalk::Boss, { LOCTEXT("NBoss1", "(Opens the big claw, slowly, like a book she knows.)") });
		Put(EWho::OldNan, ETalk::Quiet, { LOCTEXT("NQuiet1", "(Is sulking. The lamp has gone brown.)"), LOCTEXT("NQuiet2", "(Counts something on her small claw. Loses count. Blames you.)") });
		Put(EWho::OldNan, ETalk::Liked, { LOCTEXT("NLiked1", "(Taps the lid of the chest twice. High praise.)"), LOCTEXT("NLiked2", "(Her lamp burns yellow for a moment. She would deny it.)") });
		Put(EWho::OldNan, ETalk::Disliked, { LOCTEXT("NDisliked1", "(Smells singed, and wants you to know who did it.)"), LOCTEXT("NDisliked2", "(Is dizzy from watching you hop about.)") });
		Put(EWho::OldNan, ETalk::SkillTwo, { LOCTEXT("NTwo1", "(Wipes the glass of her lamp for the first time in years. You can see a great deal.)") });
		Put(EWho::OldNan, ETalk::SkillThree, { LOCTEXT("NThree1", "(Has sharpened the big claw. On the anchor. The anchor is shorter now.)") });
		Put(EWho::OldNan, ETalk::Keepsake, { LOCTEXT("NKeep1", "(Pushes a plate of her old shell toward you and looks the other way.)") });
		Put(EWho::OldNan, ETalk::Down, { LOCTEXT("NDown1", "(Pulls everything in and shuts the lid.)") });
		Put(EWho::OldNan, ETalk::Up, { LOCTEXT("NUp1", "(One eye. Then the other. Then, grudgingly, the legs.)") });
		Put(EWho::OldNan, ETalk::HeroLow, { LOCTEXT("NLow1", "(Pushes herself in front of you. Do not make a thing of it.)") });
		return Out;
	}

	const FTalk& Talk()
	{
		static const FTalk All = MakeTalk();
		return All;
	}

	// The slot decides what a piece does by itself, its lines go through GloamCraft so that improved ones count as they are read.
	FGloamCompanionStrength Sum(const FGloamHeroSave& Hero, EWho Who, TConstArrayView<const FGloamItem*> Worn)
	{
		FGloamCompanionStrength Out;
		const FGloamCompanionRow& R = GloamCompanions::Row(Who);
		const int32 Level = FMath::Max(Hero.Level, 1);
		const float HeroLife = FMath::Max(GloamRules::Class(Hero.HeroClass).BaseHealth + GloamRules::Class(Hero.HeroClass).HealthPerLevel * Level, 1.f);
		const EGloamStat Own[] = { EGloamStat::ForcePower, EGloamStat::EmberPower, EGloamStat::BrinePower, EGloamStat::VoltPower,
		EGloamStat::FrostPower, EGloamStat::VenomPower, EGloamStat::ShadePower, EGloamStat::RadiancePower, EGloamStat::EarthPower, EGloamStat::WindPower };
		for (const FGloamItem* Item : Worn)
		{
			const FGloamItemBase* Base = Item && Item->IsValid() ? GloamRules::FindBase(Item->Base) : nullptr;
			if (!Base) { continue; }
			const float Fine = GloamRules::RarityStrength(Item->Rarity);
			if (Base->Slot == EGloamSlot::Weapon)
			{
				// A plain weapon of the hero's level is worth a fifth more, a fine and deep one a little over a third.
				Out.Damage += 0.20f * FMath::Clamp(Fine * GloamRules::ItemOffence(Item->ItemLevel) / FMath::Max(GloamRules::ItemOffence(Level), 0.01f), 0.f, 1.75f);
			}
			else
			{
				const float Fit = FMath::Clamp(Fine * GloamRules::ItemDefence(Item->ItemLevel) / FMath::Max(GloamRules::ItemDefence(Level), 0.01f), 0.f, 1.5f);
				Out.Health += (R.bAnimal ? 0.15f : 0.12f) * Fit;
				if (R.bAnimal) { Out.Damage += 0.10f * Fit; }              // a collar has to do for both
			}
			for (const FGloamAffix& Line : GloamCraft::Lines(*Item))
			{
				const float Half = FMath::IsFinite(Line.Value) ? Line.Value * GloamCompanions::LineShare : 0.f;
				switch (Line.Stat)
				{
				case EGloamStat::SpellPower: Out.Damage += Half; break;
				case EGloamStat::Insight:    Out.Damage += 0.01f * Half; break;
				case EGloamStat::CritDamage: Out.Damage += 0.15f * Half; break;
				case EGloamStat::CritChance: Out.CritChance += Half; break;
				case EGloamStat::CastSpeed:  Out.Pace += Half; break;
				case EGloamStat::Reflex:     Out.CritChance += 0.001f * Half; break;
				case EGloamStat::Vigor:      Out.Health += 4.f * Half / HeroLife; break;
				case EGloamStat::Health:     Out.Health += Half / HeroLife; break;
				case EGloamStat::Armour:     Out.Armour += Half; break;
				default:
					if (Line.Stat == Own[GloamIndex(R.Element)]) { Out.Damage += Half; }
					break;
				}
			}
		}
		// Whatever is found one day, the hero stays the one who does the work.
		Out.Damage = Sound(Out.Damage, 1.f, 1.6f);
		Out.Health = Sound(Out.Health, 1.f, 1.6f);
		Out.Pace = Sound(Out.Pace, 1.f, 1.25f);
		Out.CritChance = Sound(Out.CritChance, 0.f, 0.15f);
		Out.Armour = FMath::Max(Sound(Out.Armour, 0.f, 1.0e9f), 0.f);
		return Out;
	}

	bool PutInPack(FGloamHeroSave& Hero, const FGloamItem& Item)
	{
		for (FGloamItem& Cell : Hero.Pack)
		{
			if (!Cell.IsValid()) { Cell = Item; return true; }
		}
		return false;
	}
}

// ---------------------------------------------------------------- The table

bool GloamCompanions::IsReal(EGloamCompanion Who) { return Who > EGloamCompanion::None && Who < EGloamCompanion::Count; }

const FGloamCompanionRow& GloamCompanions::Row(EGloamCompanion Who)
{
	static const TArray<FGloamCompanionRow> Rows = GloamCompanionRulesLocal::MakeRows();
	if (Who == EGloamCompanion::Young) { return GloamYoungBody::Row(); }    // whichever raised animal is along
	return Rows[IsReal(Who) ? GloamIndex(Who) : 0];
}

EGloamCompanion GloamCompanions::FromName(const FString& Word)
{
	for (int32 Index = 1; Index < GloamCount<EGloamCompanion>(); ++Index)
	{
		const EGloamCompanion Who = static_cast<EGloamCompanion>(Index);
		if (StaticEnum<EGloamCompanion>()->GetNameStringByValue(Index).Equals(Word, ESearchCase::IgnoreCase)) { return Who; }
	}
	return Word.Equals(TEXT("Nan"), ESearchCase::IgnoreCase) ? EGloamCompanion::OldNan : EGloamCompanion::None;
}

// ---------------------------------------------------------------- Knowing and liking

bool GloamCompanions::Known(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	const FGloamCompanionState* State = IsReal(Who) ? Hero.Companions.Find(Who) : nullptr;
	return State && State->bKnown;
}

float GloamCompanions::Liking(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	return IsReal(Who) ? GloamTrust::Now(Hero, Who) : 0.f;                  // round six: it goes below zero too
}

int32 GloamCompanions::SkillsOpen(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	if (Who == EGloamCompanion::Young) { return GloamYoungBody::SkillsOpen(Hero); }         // by growing, not by liking
	const float Now = GloamTrust::Best(Hero, Who);                          // what was opened once stays open
	int32 Open = 1;
	for (int32 Index = 1; Index < 3; ++Index) { if (Now >= SkillAt[Index]) { Open = Index + 1; } }
	return Open;
}

bool GloamCompanions::HasGift(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	const FGloamCompanionState* State = IsReal(Who) ? Hero.Companions.Find(Who) : nullptr;
	return State && State->bKnown && State->bKeepsake;
}

bool GloamCompanions::Meet(FGloamHeroSave& Hero, EGloamCompanion Who)
{
	if (!IsReal(Who) || Known(Hero, Who)) { return false; }
	FGloamCompanionState& State = Hero.Companions.FindOrAdd(Who);
	State.bKnown = true;
	State.Gear.SetNum(Places(Who));
	return true;
}

bool GloamCompanions::Come(FGloamHeroSave& Hero, EGloamCompanion Who)
{
	if (!GloamTrust::IsHere(Hero, Who) || Hero.With == Who) { return false; }                // not from a job, nor when they have left
	Hero.With = Who;
	return true;
}

bool GloamCompanions::Stay(FGloamHeroSave& Hero)
{
	if (Hero.With == EGloamCompanion::None) { return false; }
	Hero.With = EGloamCompanion::None;
	return true;
}

float GloamCompanions::Like(FGloamHeroSave& Hero, EGloamCompanion Who, float By)
{
	if (!Known(Hero, Who) || !FMath::IsFinite(By) || By == 0.f) { return 0.f; }
	float Free = 0.f;
	return GloamTrust::Move(Hero, Who, By, Free, 1000.f).By;                // no limit of a floor here: LikeOnFloor has it
}

const FGloamCompanionLike* GloamCompanions::Judge(EGloamCompanion Who, EGloamCompanionLikes What)
{
	if (What == EGloamCompanionLikes::None) { return nullptr; }
	for (const FGloamCompanionLike& Each : Row(Who).Likes) { if (Each.What == What) { return &Each; } }
	return nullptr;
}

float GloamCompanions::LikeOnFloor(FGloamHeroSave& Hero, EGloamCompanion Who, float By, float AnimalFactor, float& InOutSpent)
{
	if (!FMath::IsFinite(By)) { return 0.f; }
	float Step = By;
	if (Step > 0.f && Row(Who).bAnimal) { Step *= GloamCompanionRulesLocal::Sound(AnimalFactor, 1.f, 3.f); }
	// Both ways have the same room: nobody is won over or lost on one floor.
	return GloamTrust::Move(Hero, Who, Step, InOutSpent, MostAFloor).By;
}

bool GloamCompanions::KnowsLike(const FGloamHeroSave& Hero, EGloamCompanion Who, int32 Index)
{
	// The first like and the first dislike show early, the others when you have been about together for a while.
	static const float From[4] = { 0.f, 30.f, 10.f, 50.f };
	return Known(Hero, Who) && Index >= 0 && Index < 4 && (GloamTrust::Best(Hero, Who) >= From[Index] || HasGift(Hero, Who));
}

// ---------------------------------------------------------------- Gear

int32 GloamCompanions::Places(EGloamCompanion Who) { return !IsReal(Who) ? 0 : Row(Who).bAnimal ? 1 : 2; }

EGloamSlot GloamCompanions::SlotOf(EGloamCompanion Who, int32 Place)
{
	if (Place < 0 || Place >= Places(Who)) { return EGloamSlot::None; }
	if (Row(Who).bAnimal) { return EGloamSlot::Amulet; }                   // worn as a collar
	return Place == 0 ? EGloamSlot::Weapon : EGloamSlot::RingLeft;
}

const FGloamItem& GloamCompanions::GearAt(const FGloamHeroSave& Hero, EGloamCompanion Who, int32 Place)
{
	const FGloamCompanionState* State = IsReal(Who) ? Hero.Companions.Find(Who) : nullptr;
	return State && State->Gear.IsValidIndex(Place) ? State->Gear[Place] : GloamCompanionRulesLocal::NoItem();
}

bool GloamCompanions::MayGive(const FGloamHeroSave& Hero, EGloamCompanion Who, int32 Place, const FGloamItem& Item, FText* OutWhy)
{
	const auto No = [OutWhy](const FText& Why) { if (OutWhy) { *OutWhy = Why; } return false; };
	const EGloamSlot Slot = SlotOf(Who, Place);
	if (!Known(Hero, Who) || Slot == EGloamSlot::None) { return No(LOCTEXT("WhyNobody", "There is nobody to give it to")); }
	const FGloamItemBase* Base = Item.IsValid() ? GloamRules::FindBase(Item.Base) : nullptr;
	if (!Base || !GloamRules::Fits(Item, Slot)) { return No(LOCTEXT("WhySlot", "That does not go there")); }
	if (!Base->ForClass(Hero.HeroClass)) { return No(LOCTEXT("WhyClass", "Only what you could wear yourself")); }
	if (Item.bLocked) { return No(LOCTEXT("WhyLocked", "It is locked")); }
	return true;
}

bool GloamCompanions::Give(FGloamHeroSave& Hero, EGloamCompanion Who, int32 Place, int32 PackIndex)
{
	if (!Hero.Pack.IsValidIndex(PackIndex) || !MayGive(Hero, Who, Place, Hero.Pack[PackIndex])) { return false; }
	FGloamCompanionState& State = Hero.Companions.FindChecked(Who);
	if (State.Gear.Num() < Places(Who)) { State.Gear.SetNum(Places(Who)); }
	Swap(State.Gear[Place], Hero.Pack[PackIndex]);
	State.Gear[Place].bSeen = true;
	if (Hero.Pack[PackIndex].IsValid()) { Hero.Pack[PackIndex].bSeen = true; }
	return true;
}

bool GloamCompanions::TakeBack(FGloamHeroSave& Hero, EGloamCompanion Who, int32 Place)
{
	FGloamCompanionState* State = IsReal(Who) ? Hero.Companions.Find(Who) : nullptr;
	if (!State || !State->Gear.IsValidIndex(Place) || !State->Gear[Place].IsValid()) { return false; }
	if (!GloamCompanionRulesLocal::PutInPack(Hero, State->Gear[Place])) { return false; }
	State->Gear[Place].Clear();
	return true;
}

FGloamCompanionStrength GloamCompanions::Strength(const FGloamHeroSave& Hero, EGloamCompanion Who)
{
	return StrengthWith(Hero, Who, INDEX_NONE, GloamCompanionRulesLocal::NoItem());
}

FGloamCompanionStrength GloamCompanions::StrengthWith(const FGloamHeroSave& Hero, EGloamCompanion Who, int32 Place, const FGloamItem& Item)
{
	TArray<const FGloamItem*, TInlineAllocator<2>> Worn;
	for (int32 Index = 0; Index < Places(Who); ++Index) { Worn.Add(Index == Place ? &Item : &GearAt(Hero, Who, Index)); }
	return GloamCompanionRulesLocal::Sum(Hero, Who, Worn);
}

// ---------------------------------------------------------------- What others ask

float GloamCompanions::FoeHealthShare(const UObject* WorldContext)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(WorldContext);
	return Hero && Known(Hero->Data(), Hero->Data().With) ? FoeHealth : 1.f;
}

float GloamCompanions::RangeShare(const FGloamHeroSave& Hero) { return HasGift(Hero, EGloamCompanion::Isolt) ? IsoltRangeShare : 1.f; }

bool GloamCompanions::IsShot(const AGloamCreature& Victim, const FGloamHit& Hit, const AActor* Causer)
{
	// A shot strikes from right before its victim while whoever threw it stands far away. Blows come from where the foe stands.
	if (!Hit.bStatus || !Causer) { return false; }
	const FVector Here = Victim.GetActorLocation();
	return FVector::DistSquared2D(Here, Hit.Origin) < FMath::Square(200.0) && FVector::DistSquared2D(Here, Causer->GetActorLocation()) > FMath::Square(330.0);
}

float GloamCompanions::HeroHarmShare(AGloamWizard& Me, const FGloamHit& Hit, const AActor* Causer, float Amount)
{
	if (Amount <= 0.f) { return 1.f; }
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Me);
	if (!Hero) { return 1.f; }
	float Share = HasGift(Hero->Data(), EGloamCompanion::Wenna) && IsShot(Me, Hit, Causer) ? WennaShotShare : 1.f;
	if (AGloamCompanion* Friend = AGloamCompanion::With(&Me)) { Share *= Friend->HarmShare(Me, Hit, Amount * Share); }
	return Share;
}

// ---------------------------------------------------------------- Any save

void GloamCompanions::Repair(FGloamHeroSave& Hero)
{
	using namespace GloamCompanionRulesLocal;
	TSet<FGuid> Ids;
	for (const FGloamItem& Item : Hero.Pack) { if (Item.IsValid()) { Ids.Add(Item.Id); } }
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn) { if (Pair.Value.IsValid()) { Ids.Add(Pair.Value.Id); } }

	for (auto It = Hero.Companions.CreateIterator(); It; ++It)
	{
		const EGloamCompanion Who = It.Key();
		FGloamCompanionState& State = It.Value();
		TArray<FGloamItem> Loose;
		if (!IsReal(Who))
		{
			Loose = MoveTemp(State.Gear);
		}
		else
		{
			State.Liking = FMath::IsFinite(State.Liking) ? FMath::Clamp(State.Liking, Who == EGloamCompanion::Young ? 0.f : GloamTrust::Least, GiftAt) : 0.f;
			State.bKeepsake = State.bKeepsake || State.Liking >= GiftAt;
			if (State.bKeepsake || State.Liking != 0.f) { State.bKnown = true; }      // nobody likes a stranger
			TArray<FGloamItem> Kept;
			Kept.SetNum(Places(Who));
			for (int32 Index = 0; Index < State.Gear.Num(); ++Index)
			{
				FGloamItem& Item = State.Gear[Index];
				if (!Item.IsValid()) { continue; }
				if (Kept.IsValidIndex(Index) && GloamRules::FindBase(Item.Base) && GloamRules::Fits(Item, SlotOf(Who, Index))) { Kept[Index] = MoveTemp(Item); }
				else { Loose.Add(MoveTemp(Item)); }
			}
			State.Gear = MoveTemp(Kept);
			for (FGloamItem& Item : State.Gear)
			{
				if (!Item.IsValid()) { continue; }
				if (!GloamRulesInner::RepairItem(Item))
				{
					UE_LOG(LogGloam, Warning, TEXT("Dropped an unknown item '%s' that a companion wore."), *Item.Base.ToString());
					Item.Clear();
					continue;
				}
				if (Ids.Contains(Item.Id)) { Item.Id = FGuid::NewGuid(); }
				Ids.Add(Item.Id);
			}
		}
		for (FGloamItem& Item : Loose)
		{
			if (!Item.IsValid() || !GloamRulesInner::RepairItem(Item)) { continue; }
			if (Ids.Contains(Item.Id)) { Item.Id = FGuid::NewGuid(); }
			Ids.Add(Item.Id);
			if (!PutInPack(Hero, Item)) { UE_LOG(LogGloam, Warning, TEXT("No room for '%s' that a companion wore."), *Item.Name); }
		}
		if (!IsReal(Who)) { It.RemoveCurrent(); }
	}
	if (!Known(Hero, Hero.With)) { Hero.With = EGloamCompanion::None; }
}

// ---------------------------------------------------------------- Words

int32 GloamCompanions::LineCount(EGloamCompanion Who, EGloamCompanionTalk When)
{
	if (Who == EGloamCompanion::Young) { return GloamYoungBody::LineCount(When); }
	const TArray<FText>* Lines = GloamCompanionRulesLocal::Talk().Find(GloamCompanionRulesLocal::TalkKey(Who, When));
	return Lines ? Lines->Num() : 0;
}

FText GloamCompanions::Line(EGloamCompanion Who, EGloamCompanionTalk When, int32 Pick)
{
	if (Who == EGloamCompanion::Young) { return GloamYoungBody::Line(When, Pick); }
	const TArray<FText>* Lines = GloamCompanionRulesLocal::Talk().Find(GloamCompanionRulesLocal::TalkKey(Who, When));
	return Lines && Lines->Num() > 0 ? (*Lines)[((Pick % Lines->Num()) + Lines->Num()) % Lines->Num()] : FText();
}

#undef LOCTEXT_NAMESPACE
