// Made by Ahead/Tools/make_home_rows.py from Tables/home_people.txt, home_words.txt, home_happenings.txt and home_things.txt.
// Change the tables and run it again; nothing here is written by hand.
#include "GloamCabin.h"
#include "GloamHappenings.h"
#include "GloamHome.h"

#define LOCTEXT_NAMESPACE "GloamHomeRows"

// One small function for each: a single list with four hundred texts in it would ask the compiler for a great deal of memory.
namespace GloamHomeRowsLocal
{
	using namespace GloamHome;

	void Hanne(FPerson& One)
	{
		One.Id = TEXT("Hanne");
		One.Name = LOCTEXT("Hanne_Name", "Hanne Latch");
		One.Trade = LOCTEXT("Hanne_Trade", "lock teacher");
		One.Body = TEXT("Slim");
		One.StandIn = TEXT("SK_Orla");
		One.Coat = FLinearColor(0.3f, 0.22f, 0.12f);
		One.Trouble = ETrouble::Caged;
		One.Likes[0] = TEXT("Chests");
		One.Likes[1] = TEXT("Secrets");
		One.Likes[2] = TEXT("Close");
		One.Hates[0] = TEXT("Smash");
		One.Hates[1] = TEXT("Falls");
		One.Custom = LOCTEXT("Hanne_Custom", "No door of the house is ever locked. She says it would be showing off.");
		One.Service[0] = TEXT("BestChest");
		One.Title[0] = LOCTEXT("BestChest_Title", "Reads lids");
		One.Does[0] = LOCTEXT("BestChest_Does", "Marks the best chest of each floor on your map");
		One.Service[1] = TEXT("SpareKey");
		One.Title[1] = LOCTEXT("SpareKey_Title", "Spare key");
		One.Does[1] = LOCTEXT("SpareKey_Does", "The first chest of each descent holds a lens as well");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Hanne_Meet0", "A cage without a lock to pick. Whoever built this had no manners at all."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Hanne_Ask0", "I teach locks. I have no pupils and no bed. You could mend one of those."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Hanne_Day0", "Every lock wants to open. It only wants to be asked properly."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Hanne_Day1", "I counted the hinges on this raft. Eleven. Two of them are lying."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Hanne_Day2", "The Office buys the same lock by the hundred. Bless them for it."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Hanne_Day3", "A chest with a new lid and old hinges has been opened before. Walk on."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Hanne_Day4", "I left a padlock on the table. If it is open by supper, somebody here has talent."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Hanne_Warm0", "I kept you a key. I do not know to what. That is the pleasant part."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Hanne_Warm1", "You wait and listen before you turn anything. I taught for thirty years to see that."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Hanne_Cold0", "You could have opened that. You chose to break it. I heard it from up here."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Hanne_Cold1", "I have put my picks away. They are nervous around you."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Hanne_Warn0", "One more descent like that, and I shall let myself out."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Hanne_Leave0", "The door was open. It always was. Goodbye."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Hanne_Letter0", "I found a door below with no wall round it. I opened it to be polite."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Hanne_Letter1", "The new house has a lock on the bread. I give it a week."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Hanne_Letter2", "A pupil asked who taught me patience. I said a hero, by being without it."));
	}

	void Dov(FPerson& One)
	{
		One.Id = TEXT("Dov");
		One.Name = LOCTEXT("Dov_Name", "Dov Pitch");
		One.Trade = LOCTEXT("Dov_Trade", "boat builder");
		One.Body = TEXT("Broad");
		One.StandIn = TEXT("SK_Bram");
		One.Coat = FLinearColor(0.16f, 0.2f, 0.14f);
		One.Trouble = ETrouble::Stuck;
		One.Likes[0] = TEXT("Slow");
		One.Likes[1] = TEXT("Errand");
		One.Likes[2] = TEXT("Works");
		One.Hates[0] = TEXT("Quick");
		One.Hates[1] = TEXT("Falls");
		One.Custom = LOCTEXT("Dov_Custom", "Nobody whistles on the raft. Whistling, he says, gives planks ideas.");
		One.Service[0] = TEXT("SwapRoad");
		One.Title[0] = LOCTEXT("SwapRoad_Title", "Knows the water");
		One.Does[0] = LOCTEXT("SwapRoad_Does", "Swap one road on the chart for another, once a descent");
		One.Service[1] = TEXT("EasyCrossing");
		One.Title[1] = LOCTEXT("EasyCrossing_Title", "Both banks");
		One.Does[1] = LOCTEXT("EasyCrossing_Does", "One crossing in each descent does not cost the road's reward");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Dov_Meet0", "She sank under me. Good boat, too. She waited until I had finished my soup."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Dov_Ask0", "This raft leaks in four places. Give me a bunk and it will leak in none."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Dov_Day0", "That is not a noise. That is the raft telling me about her day."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Dov_Day1", "I tarred the north side. Do not sit there. Not today, not tomorrow."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Dov_Day2", "A road on a chart is only somebody's opinion of the water."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Dov_Day3", "Bram gives me iron nails. I give them back. We are very polite about it."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Dov_Day4", "If a plank bends, praise it. If it does not bend, watch it."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Dov_Warm0", "I have carved your name under the waterline, where a boat keeps its secrets."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Dov_Warm1", "You take your time. The water respects it. So do I."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Dov_Cold0", "You ran through all that and saw none of it. I saw your wake from here."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Dov_Cold1", "I will talk to you when the tar is dry. It is wet tar. It is slow tar."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Dov_Warn0", "I have laid a keel for one. One more hasty descent and she floats."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Dov_Leave0", "She is small and she is dry, and she does not hurry. We are off."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Dov_Letter0", "She leaks in one place now. I left it in. A boat without a fault gets proud."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Dov_Letter1", "Tied up at a stair that goes nowhere. Best mooring I ever had."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Dov_Letter2", "I met a plank from your raft down here. It asked after you."));
	}

	void Ysmay(FPerson& One)
	{
		One.Id = TEXT("Ysmay");
		One.Name = LOCTEXT("Ysmay_Name", "Ysmay Tarn");
		One.Trade = LOCTEXT("Ysmay_Trade", "herb woman");
		One.Body = TEXT("Old");
		One.StandIn = TEXT("SK_Pell");
		One.Coat = FLinearColor(0.14f, 0.24f, 0.16f);
		One.Trouble = ETrouble::Lost;
		One.Likes[0] = TEXT("Tonics");
		One.Likes[1] = TEXT("Gentle");
		One.Likes[2] = TEXT("Pets");
		One.Hates[0] = TEXT("Crowds");
		One.Hates[1] = TEXT("Parts");
		One.Custom = LOCTEXT("Ysmay_Custom", "Soup at dusk for everybody, also for those who say they are not hungry.");
		One.Service[0] = TEXT("MoreBrew");
		One.Title[0] = LOCTEXT("MoreBrew_Title", "One more pot");
		One.Does[0] = LOCTEXT("MoreBrew_Does", "You carry one more brew of the garden in each descent");
		One.Service[1] = TEXT("Poultice");
		One.Title[1] = LOCTEXT("Poultice_Title", "Packed lunch");
		One.Does[1] = LOCTEXT("Poultice_Does", "Each descent begins with one tonic more than fits");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Ysmay_Meet0", "I followed a fern down here. It was not lost. I was."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Ysmay_Ask0", "I need a dry corner for my jars, and somebody who does not mind the smell."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Ysmay_Day0", "That one heals. That one kills. That one I put in the soup. I forget which is which."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Ysmay_Day1", "The lampblooms lean toward you when you come up the steps. I only mention it."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Ysmay_Day2", "Do not thank a plant out loud. It goes to their leaves."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Ysmay_Day3", "I dreamed the whole delve was a root, and we were living on the wrong end of it."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Ysmay_Day4", "Marrow asked what my tea costs. I told him an apology."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Ysmay_Warm0", "Sit. I made the good soup. No, not for the others. Sit."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Ysmay_Warm1", "You leave things standing down there. The moss told me."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Ysmay_Cold0", "You picked the place clean. Moss needs ten years to forgive that."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Ysmay_Cold1", "The soup is in the pot. You know where the pot is."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Ysmay_Warn0", "My jars are wrapped. If you come back like this again, I will carry them down."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Ysmay_Leave0", "I have left the kettle. A house needs a kettle more than it needs me."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Ysmay_Letter0", "Found a pool where nothing has a price. I stayed until something did."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Ysmay_Letter1", "The fern is well. It has a child. It has your posture."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Ysmay_Letter2", "Dry the red leaves in the dark. I forgot to say. Forgive the taste of last month."));
	}

	void Corrin(FPerson& One)
	{
		One.Id = TEXT("Corrin");
		One.Name = LOCTEXT("Corrin_Name", "Corrin Flint");
		One.Trade = LOCTEXT("Corrin_Trade", "powder maker");
		One.Body = TEXT("Small");
		One.StandIn = TEXT("SK_Tobit");
		One.Coat = FLinearColor(0.34f, 0.12f, 0.08f);
		One.Trouble = ETrouble::Stuck;
		One.Likes[0] = TEXT("Smash");
		One.Likes[1] = TEXT("Mixes");
		One.Likes[2] = TEXT("Crowds");
		One.Hates[0] = TEXT("Quiet");
		One.Hates[1] = TEXT("Sober");
		One.Custom = LOCTEXT("Corrin_Custom", "One small bang at noon. It is how the house knows that it is noon.");
		One.Service[0] = TEXT("Barrels");
		One.Title[0] = LOCTEXT("Barrels_Title", "Three of his best");
		One.Does[0] = LOCTEXT("Barrels_Does", "Three of his barrels stand in every boss hall");
		One.Service[1] = TEXT("Primer");
		One.Title[1] = LOCTEXT("Primer_Title", "A warm welcome");
		One.Does[1] = LOCTEXT("Primer_Does", "The first elite of each floor loses 15% of its health when it wakes");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Corrin_Meet0", "Mind the string. No, the other string. There. Now we have both been lucky."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Corrin_Ask0", "I want a room at the far end. You want me in a room at the far end."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Corrin_Day0", "It is not dangerous. It is only quick."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Corrin_Day1", "Eyebrows come back. Curiosity does not. Choose."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Corrin_Day2", "I called this mixture Patience. It is the fastest thing I ever made."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Corrin_Day3", "Damp powder sulks. I keep mine near the stove. Do not tell Bram."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Corrin_Day4", "That smell is progress. If it turns sweet, jump."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Corrin_Warm0", "I named a keg after you. It rolls straight and it finishes what it starts."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Corrin_Warm1", "They heard you three floors away. I wept a little. It was the smoke."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Corrin_Cold0", "You tiptoed. A whole descent, and you tiptoed past everything I love."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Corrin_Cold1", "Nothing went off. I listened. Nothing."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Corrin_Warn0", "One more silent descent and I pack my kegs. Carefully. But I pack them."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Corrin_Leave0", "I am leaving quietly. That should tell you how upset I am."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Corrin_Letter0", "Lost a bridge today. Well, not lost. I know where all of it is."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Corrin_Letter1", "The people here clap when it goes off. You could learn from them."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Corrin_Letter2", "I made one that gives blue smoke. Nobody asked for blue smoke. Sent you a thimble of it."));
	}

	void Bettany(FPerson& One)
	{
		One.Id = TEXT("Bettany");
		One.Name = LOCTEXT("Bettany_Name", "Old Bettany");
		One.Trade = LOCTEXT("Bettany_Trade", "judge");
		One.Body = TEXT("Old");
		One.StandIn = TEXT("SK_Marrow");
		One.Coat = FLinearColor(0.1f, 0.1f, 0.16f);
		One.Trouble = ETrouble::Owed;
		One.Likes[0] = TEXT("Errand");
		One.Likes[1] = TEXT("Stands");
		One.Likes[2] = TEXT("Sober");
		One.Hates[0] = TEXT("Tonics");
		One.Hates[1] = TEXT("Secrets");
		One.Custom = LOCTEXT("Bettany_Custom", "Quarrels are heard after supper and settled before the plates are dry.");
		One.Service[0] = TEXT("MoreCards");
		One.Title[0] = LOCTEXT("MoreCards_Title", "Hears both sides");
		One.Does[0] = LOCTEXT("MoreCards_Does", "One more card lies on the table when a habit is dealt");
		One.Service[1] = TEXT("FreeStrike");
		One.Title[1] = LOCTEXT("FreeStrike_Title", "Struck from the book");
		One.Does[1] = LOCTEXT("FreeStrike_Does", "Strike out one contract for another, free, once a descent");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Bettany_Meet0", "They fined me for judging without a court. I fined them for having one."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Bettany_Ask0", "I require a chair, a bed and a door that closes. In that order."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Bettany_Day0", "Guilty people talk first. Sit down. You were saying?"));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Bettany_Day1", "A promise is a small law that only one person has to obey. That is why it is hard."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Bettany_Day2", "I sentenced a man to an honest year once. He asked for the rope."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Bettany_Day3", "The twins had one argument in two voices. I ruled for the echo."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Bettany_Day4", "I do not hold with luck. It never signs anything."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Bettany_Warm0", "In the matter of you: I find for you. Do not make a face. It is entered."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Bettany_Warm1", "You said you would, and you did. I had stopped keeping a column for that."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Bettany_Cold0", "The court notes that you go through other people's walls."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Bettany_Cold1", "I am not angry. I am writing it down. That is worse."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Bettany_Warn0", "You are on notice. One more such descent and this court rises."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Bettany_Leave0", "Court is closed. I take the chair. It was always mine."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Bettany_Letter0", "Two ghosts sued each other over a staircase. I gave each of them a step."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Bettany_Letter1", "I have reread your case. There were circumstances. I may have been brisk."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Bettany_Letter2", "A clerk here bows to me. I do not trust it. I like it, but I do not trust it."));
	}

	void Dunns(FPerson& One)
	{
		One.Id = TEXT("Dunns");
		One.Name = LOCTEXT("Dunns_Name", "Dunn and Dunn");
		One.Trade = LOCTEXT("Dunns_Trade", "porters");
		One.Body = TEXT("Broad");
		One.StandIn = TEXT("SK_Bram");
		One.Coat = FLinearColor(0.22f, 0.18f, 0.1f);
		One.Trouble = ETrouble::Lost;
		One.Likes[0] = TEXT("Parts");
		One.Likes[1] = TEXT("Beasts");
		One.Likes[2] = TEXT("FriendUp");
		One.Hates[0] = TEXT("FriendHurt");
		One.Hates[1] = TEXT("Shrines");
		One.Custom = LOCTEXT("Dunns_Custom", "They count as one at table and as two at the pot.");
		One.Service[0] = TEXT("SecondStock");
		One.Title[0] = LOCTEXT("SecondStock_Title", "Behind the curtain");
		One.Does[0] = LOCTEXT("SecondStock_Does", "Marrow brings out other goods, once each visit");
		One.Service[1] = TEXT("TwoHands");
		One.Title[1] = LOCTEXT("TwoHands_Title", "Two for one");
		One.Does[1] = LOCTEXT("TwoHands_Does", "Two hired hands come for the fee of one");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Dunns_Meet0", "We were not lost. He was. I was with him."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Dunns_Ask0", "One bed will do. We sleep in turns. One of us always has."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Dunns_Day0", "He says it is heavy. I say it is only far."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Dunns_Day1", "We carried a piano down once. We carried it up again. Wrong piano."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Dunns_Day2", "People ask which of us is older. The other one."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Dunns_Day3", "We do not finish each other's sentences. We just"));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Dunns_Day4", "Give him the big one. He likes to be trusted. So do I."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Dunns_Warm0", "You picked up your friend before you picked up the gold. We both saw. Twice."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Dunns_Warm1", "We would carry you. He would take the feet."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Dunns_Cold0", "He is not talking to you. I am, but only to say that."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Dunns_Cold1", "You left somebody lying. We do not leave things lying. It is the whole trade."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Dunns_Warn0", "We have packed one bag. If it happens again, we pack the other."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Dunns_Leave0", "We are both going. He is sorry. I am not."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Dunns_Letter0", "We carried a door for a man who had no house. He was very happy with it."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Dunns_Letter1", "He misses the raft. I do not. We take turns at that, too."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Dunns_Letter2", "A thing down here weighs nothing and nobody can lift it. We are thinking."));
	}

	void Weir(FPerson& One)
	{
		One.Id = TEXT("Weir");
		One.Name = LOCTEXT("Weir_Name", "Captain Lorn Weir");
		One.Trade = LOCTEXT("Weir_Trade", "captain without a ship");
		One.Body = TEXT("Tall");
		One.StandIn = TEXT("SK_Diver");
		One.Coat = FLinearColor(0.08f, 0.14f, 0.26f);
		One.Trouble = ETrouble::Caged;
		One.Likes[0] = TEXT("Elites");
		One.Likes[1] = TEXT("Stands");
		One.Likes[2] = TEXT("Quick");
		One.Hates[0] = TEXT("Slow");
		One.Hates[1] = TEXT("Close");
		One.Custom = LOCTEXT("Weir_Custom", "The watch changes at eight. It is always the same person, but it changes.");
		One.Service[0] = TEXT("ShortJobs");
		One.Title[0] = LOCTEXT("ShortJobs_Title", "Knows the clerks");
		One.Does[0] = LOCTEXT("ShortJobs_Does", "Jobs from the board take one floor less");
		One.Service[1] = TEXT("ShortGoals");
		One.Title[1] = LOCTEXT("ShortGoals_Title", "Marching pace");
		One.Does[1] = LOCTEXT("ShortGoals_Does", "The side goal of a floor asks for a quarter less");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Weir_Meet0", "You there. Good. I was about to be rescued by somebody. Carry on."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Weir_Ask0", "I will sleep on deck if I must. I should like to must not."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Weir_Day0", "The Office has my ship on a shelf. In a bottle. I have seen the bottle."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Weir_Day1", "A plan is what you say loudly before the thing you do."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Weir_Day2", "Tobit salutes with the wrong hand. I have decided not to notice."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Weir_Day3", "I lost four ships and never a cook. Judge me by the cooks."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Weir_Day4", "The horizon is overrated. Below, at least, you know where the ceiling is."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Weir_Warm0", "If I had a ship, you would have a cabin. A small one. With a window."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Weir_Warm1", "Straight in, straight out, nobody lost. That is how it is done."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Weir_Cold0", "I have seen barnacles with more urgency."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Weir_Cold1", "You let it come within an inch of you. That is not courage. That is poor planning."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Weir_Warn0", "I am drawing up a list of better captains to sit beside. Do improve."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Weir_Leave0", "Permission to go ashore. Granted. Thank you, Captain. Not at all."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Weir_Letter0", "They gave me a rowing boat. I have given it a name longer than it is."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Weir_Letter1", "Sank an Office barge by asking the pilot a difficult question."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Weir_Letter2", "I still wake at eight for the watch. Somebody must. Give my regards to the deck."));
	}

	void Ebba(FPerson& One)
	{
		One.Id = TEXT("Ebba");
		One.Name = LOCTEXT("Ebba_Name", "Sister Ebba");
		One.Trade = LOCTEXT("Ebba_Trade", "left the Choir");
		One.Body = TEXT("Tall");
		One.StandIn = TEXT("SK_Cantor");
		One.Coat = FLinearColor(0.1f, 0.24f, 0.28f);
		One.Trouble = ETrouble::Caged;
		One.Likes[0] = TEXT("Finish");
		One.Likes[1] = TEXT("Shrines");
		One.Likes[2] = TEXT("Close");
		One.Hates[0] = TEXT("Crowds");
		One.Hates[1] = TEXT("Gentle");
		One.Custom = LOCTEXT("Ebba_Custom", "She hums while she washes up. Nobody at the table notices how calm they are.");
		One.Service[0] = TEXT("SungFor");
		One.Title[0] = LOCTEXT("SungFor_Title", "Knows the hymn");
		One.Does[0] = LOCTEXT("SungFor_Does", "A singer you stagger sings for you, once a floor: foes slow, you heal");
		One.Service[1] = TEXT("LastNote");
		One.Title[1] = LOCTEXT("LastNote_Title", "The last note");
		One.Does[1] = LOCTEXT("LastNote_Does", "The first singer you fell on a floor gives back a third of your health");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Ebba_Meet0", "They locked me in for singing off the page. It was the best thing I ever sang."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Ebba_Ask0", "I would like a room where nobody keeps time. Is there such a room?"));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Ebba_Day0", "The Choir has four hundred songs. All of them are the same instruction."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Ebba_Day1", "Low notes travel through water. High notes only through people."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Ebba_Day2", "I count my steps in sevens still. I am trying to stop at six."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Ebba_Day3", "If you hear them begin, do not listen to the words. There are none. That is the trick."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Ebba_Day4", "The cats sing better than the second altos did. They mean it more."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Ebba_Warm0", "I wrote a song that is not an order. You are in it, near the end."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Ebba_Warm1", "You hit on the beat. I am not sure you know that. I am sure they do."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Ebba_Cold0", "So many voices, all at once, and then none. I heard each of them stop."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Ebba_Cold1", "I am keeping silent. Please notice that it is not the pleasant kind."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Ebba_Warn0", "I hear the way down humming. If this goes on, I shall hum back."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Ebba_Leave0", "I am not going back to them. I am only going away from here."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Ebba_Letter0", "I sang in an empty hall and it answered a third above. I left before the verse."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Ebba_Letter1", "Four have left the Choir since spring. They cannot stand each other. It is lovely."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Ebba_Letter2", "Your raft is in the key of rain. I did not know it until I was dry."));
	}

	void Nineteen(FPerson& One)
	{
		One.Id = TEXT("Nineteen");
		One.Name = LOCTEXT("Nineteen_Name", "Clerk Nineteen");
		One.Trade = LOCTEXT("Nineteen_Trade", "mended usher");
		One.Body = TEXT("Tall");
		One.StandIn = TEXT("SK_Wizard");
		One.Coat = FLinearColor(0.32f, 0.26f, 0.12f);
		One.Trouble = ETrouble::Stuck;
		One.Likes[0] = TEXT("Craft");
		One.Likes[1] = TEXT("Parts");
		One.Likes[2] = TEXT("Quiet");
		One.Hates[0] = TEXT("Works");
		One.Hates[1] = TEXT("Wounds");
		One.Custom = LOCTEXT("Nineteen_Custom", "Every spoon has a number. Nobody has ever lost a spoon since.");
		One.Service[0] = TEXT("FalsePapers");
		One.Title[0] = LOCTEXT("FalsePapers_Title", "False papers");
		One.Does[0] = LOCTEXT("FalsePapers_Does", "In one descent of three the Brass Office takes you for one of its own");
		One.Service[1] = TEXT("Refund");
		One.Title[1] = LOCTEXT("Refund_Title", "A form that pays");
		One.Does[1] = LOCTEXT("Refund_Does", "Five of the region's own part, once a descent");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Nineteen_Meet0", "Error. Somebody has been kind. There is no box for that on this form."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Nineteen_Ask0", "This unit requests one shelf. A bed is a shelf for the undecided."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Nineteen_Day0", "I was Clerk Nineteen of forty. I have forgotten the others correctly."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Nineteen_Day1", "The Office does not lose people. It files them where nobody looks."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Nineteen_Day2", "Query: the small animal has sat upon me for two hours. Is this employment?"));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Nineteen_Day3", "I have stamped the soup. It is now official soup."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Nineteen_Day4", "They wound me with a key. You mended me with a spoon. I prefer the spoon."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Nineteen_Warm0", "I have opened a file on you. It contains one word. The word is approved."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Nineteen_Warm1", "Request: may I call this house Office? No. Then I shall call it house."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Nineteen_Cold0", "Damage recorded. Damage recorded. Damage recorded. I am running out of paper."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Nineteen_Cold1", "This unit is not sulking. This unit is closed for lunch."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Nineteen_Warn0", "Notice of removal, first and last. Please correct the attached behavior."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Nineteen_Leave0", "Form complete. Bed vacated. Spoon returned."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Nineteen_Letter0", "I have applied for a holiday. I granted it. I did not enjoy the sand."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Nineteen_Letter1", "Correction to my last letter: I miss the animal, not the employment."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Nineteen_Letter2", "An usher here winds down each evening. I have shown him the spoon."));
	}

	void Mirelle(FPerson& One)
	{
		One.Id = TEXT("Mirelle");
		One.Name = LOCTEXT("Mirelle_Name", "Mirelle Glasseye");
		One.Trade = LOCTEXT("Mirelle_Trade", "appraiser");
		One.Body = TEXT("Slim");
		One.StandIn = TEXT("SK_Pell");
		One.Coat = FLinearColor(0.26f, 0.1f, 0.24f);
		One.Trouble = ETrouble::Owed;
		One.Likes[0] = TEXT("Chests");
		One.Likes[1] = TEXT("Craft");
		One.Likes[2] = TEXT("Light");
		One.Hates[0] = TEXT("Wounds");
		One.Hates[1] = TEXT("Smash");
		One.Custom = LOCTEXT("Mirelle_Custom", "She looks at each new thing on the table first with one eye, then with the other.");
		One.Service[0] = TEXT("TwoLines");
		One.Title[0] = LOCTEXT("TwoLines_Title", "A second look");
		One.Does[0] = LOCTEXT("TwoLines_Does", "Shows two lines for one of your things. Choose one, or keep the old");
		One.Service[1] = TEXT("TrueValue");
		One.Title[1] = LOCTEXT("TrueValue_Title", "A fair price");
		One.Does[1] = LOCTEXT("TrueValue_Does", "Sells one thing for three times its worth, once a descent");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Mirelle_Meet0", "They took the good eye for the debt. This one sees more. Do not tell them."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Mirelle_Ask0", "Rent me a room with north light. I pay in truth. It is worth more some days."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Mirelle_Day0", "That ring is real. The story that came with it is not."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Mirelle_Day1", "Old brass smells of pennies. False brass smells of Marrow."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Mirelle_Day2", "I can tell you what a thing is worth. What it costs you is your own affair."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Mirelle_Day3", "This eye came from a doll. She had seen a great deal, for a doll."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Mirelle_Day4", "Never polish a lie. It only gets clearer."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Mirelle_Warm0", "I looked at you with the glass one. Hm. Better than the setting suggests."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Mirelle_Warm1", "You came home with all your edges. That is rare. I dislike chips."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Mirelle_Cold0", "Scratched. Dented. And that is only the hero."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Mirelle_Cold1", "I priced your manners this morning. I shall not say it before the others."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Mirelle_Warn0", "I do not live among breakages. One more, and I take my eye elsewhere."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Mirelle_Leave0", "Sold. To nobody. Going, going. That is me."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Mirelle_Letter0", "A lord down here owns forty masks and no mirror. I sold him one. He is not well."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Mirelle_Letter1", "I find I overcharged you once. By a button. Enclosed, in feeling."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Mirelle_Letter2", "The eye fogs when it rains above you. I have not told anybody that."));
	}

	void Tam(FPerson& One)
	{
		One.Id = TEXT("Tam");
		One.Name = LOCTEXT("Tam_Name", "Tam Oakum");
		One.Trade = LOCTEXT("Tam_Trade", "net boy");
		One.Body = TEXT("Small");
		One.StandIn = TEXT("SK_Tobit");
		One.Coat = FLinearColor(0.3f, 0.28f, 0.16f);
		One.Trouble = ETrouble::Lost;
		One.Likes[0] = TEXT("Beasts");
		One.Likes[1] = TEXT("Pets");
		One.Likes[2] = TEXT("Secrets");
		One.Hates[0] = TEXT("Falls");
		One.Hates[1] = TEXT("Quiet");
		One.Custom = LOCTEXT("Tam_Custom", "Whoever catches the biggest fish chooses who does the dishes. It is always him.");
		One.Service[0] = TEXT("Dish");
		One.Title[0] = LOCTEXT("Dish_Title", "Catch of the day");
		One.Does[0] = LOCTEXT("Dish_Does", "One free dish for each descent. You choose which");
		One.Service[1] = TEXT("Net");
		One.Title[1] = LOCTEXT("Net_Title", "The night net");
		One.Does[1] = LOCTEXT("Net_Does", "Three parts of a region you know hang in the net at each return");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Tam_Meet0", "I held my breath the whole time. Is it still today?"));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Tam_Ask0", "I eat a lot but I bring more than I eat. Tobit counted."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Tam_Day0", "I saw one with a lamp on its head! And it saw me! And we both screamed!"));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Tam_Day1", "The net had a boot in it. The boot had a crab in it. The crab had opinions."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Tam_Day2", "Orla says I will grow into the coat. I think the coat is growing too."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Tam_Day3", "If you put your ear on the deck, you can hear them down there. They are chewing."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Tam_Day4", "I am not scared of the dark. I just like to know who else is in it."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Tam_Warm0", "I told the fish about you. They went very quiet. I think it was respect."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Tam_Warm1", "When I am big I want to come back up as often as you do."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Tam_Cold0", "You did not come up. We all stood there. Then you did, but still."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Tam_Cold1", "I made you no fish. There was fish. I just made you none."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Tam_Warn0", "My bundle is packed. It is mostly string. I mean it, though."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Tam_Leave0", "I am going to live with my net. It never scares me."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Tam_Letter0", "I caught one as long as the letter it would take to tell you."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Tam_Letter1", "There is a boy here who can whistle under water. I said I know a hero."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Tam_Letter2", "The coat fits now. I do not like it. Can a coat be put back?"));
	}

	void Grist(FPerson& One)
	{
		One.Id = TEXT("Grist");
		One.Name = LOCTEXT("Grist_Name", "Grist");
		One.Trade = LOCTEXT("Grist_Trade", "wreck diver");
		One.Body = TEXT("Broad");
		One.StandIn = TEXT("SK_Diver");
		One.Coat = FLinearColor(0.12f, 0.16f, 0.18f);
		One.Trouble = ETrouble::Stuck;
		One.Likes[0] = TEXT("Parts");
		One.Likes[1] = TEXT("Wounds");
		One.Likes[2] = TEXT("Falls");
		One.Hates[0] = TEXT("Light");
		One.Hates[1] = TEXT("Craft");
		One.Custom = LOCTEXT("Grist_Custom", "Boots stay outside. His are nailed there, to be sure.");
		One.Service[0] = TEXT("Trade");
		One.Title[0] = LOCTEXT("Trade_Title", "Three for one");
		One.Does[0] = LOCTEXT("Trade_Does", "Trades three parts of one kind for one of a kind you choose");
		One.Service[1] = TEXT("Wreck");
		One.Title[1] = LOCTEXT("Wreck_Title", "Two for one");
		One.Does[1] = LOCTEXT("Wreck_Does", "The same trade costs two instead of three");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Grist_Meet0", "Hull came down on my hose. Been breathing slow. Thanks."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Grist_Ask0", "Bed. Hook for the suit. That is all of it."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Grist_Day0", "Cold down there. Good cold."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Grist_Day1", "Found a wedding ring on a chimney. Left it. Not mine to end."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Grist_Day2", "Wrecks do not mind you. That is what I like in a wreck."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Grist_Day3", "Do not talk below. Air is for coming back."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Grist_Day4", "Three brass for one silver. Fair. Do not ask Marrow what is fair."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Grist_Warm0", "You go deep. You come up bent. You go again. Hm. Good."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Grist_Warm1", "Made you a hook. Next to mine."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Grist_Cold0", "Not a scratch on you. What were you doing, reading?"));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Grist_Cold1", "Hm."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Grist_Warn0", "Suit is dry. Dry suit wants wet. Up to you."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Grist_Leave0", "Going under. Do not wait."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Grist_Letter0", "Found a ship inside a ship. Third one had a light on. Did not knock."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Grist_Letter1", "Air is good here. Company is mostly kelp. Good company."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Grist_Letter2", "Your anchor is dragging. Saw it from below. Fixed it. Go to sleep."));
	}

	void Bo(FPerson& One)
	{
		One.Id = TEXT("Bo");
		One.Name = LOCTEXT("Bo_Name", "Bo Halloran");
		One.Trade = LOCTEXT("Bo_Trade", "boxer");
		One.Body = TEXT("Broad");
		One.StandIn = TEXT("SK_Bram");
		One.Coat = FLinearColor(0.36f, 0.1f, 0.1f);
		One.Trouble = ETrouble::Caged;
		One.Likes[0] = TEXT("Close");
		One.Likes[1] = TEXT("Wounds");
		One.Likes[2] = TEXT("Stands");
		One.Hates[0] = TEXT("Tonics");
		One.Hates[1] = TEXT("Mixes");
		One.Custom = LOCTEXT("Bo_Custom", "Arguments about the last potato are settled with a handshake that lasts too long.");
		One.Service[0] = TEXT("Bout");
		One.Title[0] = LOCTEXT("Bout_Title", "Three rounds");
		One.Does[0] = LOCTEXT("Bout_Does", "Boxes with you on the deck, once a descent, for a prize");
		One.Service[1] = TEXT("HardBout");
		One.Title[1] = LOCTEXT("HardBout_Title", "The long count");
		One.Does[1] = LOCTEXT("HardBout_Does", "A harder bout. The prize is a lens as well");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Bo_Meet0", "Four of them on the door. I had three. I was getting to it."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Bo_Ask0", "I am quiet, I am clean, and I only hit people who say yes first."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Bo_Day0", "Watch the hips. The hands tell lies, but the hips never got the schooling."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Bo_Day1", "Lost my last fight to a lamp post. In fairness, it had the reach."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Bo_Day2", "Pell put a lens in my mouthpiece. I can see what I am biting now."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Bo_Day3", "Breathe out when it lands. Works for bad news, too."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Bo_Day4", "They called me the Kettle. I start slow and then you cannot hear yourself."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Bo_Warm0", "You slip a punch like you read it in yesterday's paper. Lovely to see."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Bo_Warm1", "Anybody says a word about you on this raft, I hold the coats."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Bo_Cold0", "You swallowed six bottles for a fight I would have done on tea."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Bo_Cold1", "One thing in one hand, that is a fight. You throw the whole kitchen."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Bo_Warn0", "Bell is about to ring on us two. One more bad round."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Bo_Leave0", "No hard feelings. Good fight. I am throwing in my own towel."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Bo_Letter0", "Boxed a thing with four arms. Told him to pick two. Decent fellow. He did."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Bo_Letter1", "I teach little ones now. They bite. I say, not in the first round."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Bo_Letter2", "Thought of a good answer to you at three in the morning. It was: fair enough."));
	}

	void Lune(FPerson& One)
	{
		One.Id = TEXT("Lune");
		One.Name = LOCTEXT("Lune_Name", "Lune Abery");
		One.Trade = LOCTEXT("Lune_Trade", "sleepwalker");
		One.Body = TEXT("Slim");
		One.StandIn = TEXT("SK_Orla");
		One.Coat = FLinearColor(0.2f, 0.2f, 0.34f);
		One.Trouble = ETrouble::Lost;
		One.Likes[0] = TEXT("Quiet");
		One.Likes[1] = TEXT("Secrets");
		One.Likes[2] = TEXT("Slow");
		One.Hates[0] = TEXT("Quick");
		One.Hates[1] = TEXT("Crowds");
		One.Custom = LOCTEXT("Lune_Custom", "If she stands at the rail at night, you turn her round gently and say nothing.");
		One.Service[0] = TEXT("TrueWord");
		One.Title[0] = LOCTEXT("TrueWord_Title", "Talks in her sleep");
		One.Does[0] = LOCTEXT("TrueWord_Does", "Tells one true thing about the next floor");
		One.Service[1] = TEXT("TwoWords");
		One.Title[1] = LOCTEXT("TwoWords_Title", "Talks twice");
		One.Does[1] = LOCTEXT("TwoWords_Does", "And one true thing about the floor after it");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Lune_Meet0", "Have we met? You were in the corridor with the moon in it. No? Not yet, then."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Lune_Ask0", "I shall need a bed. I do not use it, but it helps to know where I left from."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Lune_Day0", "I walked the stairs last night. There was one more than there is."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Lune_Day1", "Somebody down there dreams of a raft with a fire on it. They are very homesick."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Lune_Day2", "I woke up holding a spoon with a number on it. Please do not tell him."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Lune_Day3", "The sea is only the outside of something. I forget what. It was warm."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Lune_Day4", "I am awake now. I can tell by how much worse the light is."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Lune_Warm0", "I dreamed you came home. Then you came home. I had not finished being glad."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Lune_Warm1", "You walk softly. I can hear it in my sleep and it does not wake me."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Lune_Cold0", "You were so loud, down there, that I woke up. I never wake up."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Lune_Cold1", "In the dream you did not look back. You did not look back here, either."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Lune_Warn0", "Last night I got as far as the boat. Next time I may untie it."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Lune_Leave0", "Do not wake me. I am leaving. I would only be sad about it awake."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Lune_Letter0", "I am writing this asleep. If it is about otters, forgive me. It is about otters."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Lune_Letter1", "I found the last stair. It was in your kitchen all the time."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Lune_Letter2", "Tell the clerk I have three more spoons. I do not know how. He will know the numbers."));
	}

	void Quince(FPerson& One)
	{
		One.Id = TEXT("Quince");
		One.Name = LOCTEXT("Quince_Name", "Quince");
		One.Trade = LOCTEXT("Quince_Trade", "keeper of cats");
		One.Body = TEXT("Round");
		One.StandIn = TEXT("SK_Marrow");
		One.Coat = FLinearColor(0.34f, 0.24f, 0.14f);
		One.Trouble = ETrouble::Lost;
		One.Likes[0] = TEXT("Pets");
		One.Likes[1] = TEXT("Gentle");
		One.Likes[2] = TEXT("Secrets");
		One.Hates[0] = TEXT("Beasts");
		One.Hates[1] = TEXT("Smash");
		One.Custom = LOCTEXT("Quince_Custom", "The warmest chair belongs to whoever has four legs.");
		One.Service[0] = TEXT("Cat");
		One.Title[0] = LOCTEXT("Cat_Title", "A cat comes along");
		One.Does[0] = LOCTEXT("Cat_Does", "One of the cats walks with you and sits down before hidden walls");
		One.Service[1] = TEXT("Fetch");
		One.Title[1] = LOCTEXT("Fetch_Title", "It brings things");
		One.Does[1] = LOCTEXT("Fetch_Does", "The cat fetches what lies loose, too");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Quince_Meet0", "Hush. She was asleep on my foot. I have been here since Tuesday."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Quince_Ask0", "It is only me and the cats. Two cats. Well, that you can see."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Quince_Day0", "Thimble has chosen your coat. I would not wear it today. Or this month."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Quince_Day1", "They are not staring at nothing. They are staring at something and being discreet."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Quince_Day2", "Soot brought me half of something. I said thank you. One must."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Quince_Day3", "A cat does not come when it is called. It takes note of the call."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Quince_Day4", "Seven names for one cat, and she answers to the sound of the tin."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Quince_Warm0", "She let you touch her stomach. People have been knighted for less."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Quince_Warm1", "Mother cats carry you by the neck if they think you are theirs. Mind your collar."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Quince_Cold0", "They went under the stove when they heard you come up. All of them."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Quince_Cold1", "I am not cross. I am passing on what the cats think."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Quince_Warn0", "The basket is out. They know what the basket means. So should you."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Quince_Leave0", "We are going. Two of them have not decided. They will follow. They always say no first."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Quince_Letter0", "Eleven now. I do not know how to break it to the landlord."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Quince_Letter1", "One of them sits all day facing where your raft must be. I moved the tin. She did not."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Quince_Letter2", "Enclosed is a whisker. She lost it. It is lucky, or it is a whisker."));
	}

	void Pallas(FPerson& One)
	{
		One.Id = TEXT("Pallas");
		One.Name = LOCTEXT("Pallas_Name", "Doctor Pallas Moor");
		One.Trade = LOCTEXT("Pallas_Trade", "doctor");
		One.Body = TEXT("Tall");
		One.StandIn = TEXT("SK_Wizard");
		One.Coat = FLinearColor(0.3f, 0.3f, 0.3f);
		One.Trouble = ETrouble::Owed;
		One.Likes[0] = TEXT("Light");
		One.Likes[1] = TEXT("Sober");
		One.Likes[2] = TEXT("FriendUp");
		One.Hates[0] = TEXT("Wounds");
		One.Hates[1] = TEXT("Finish");
		One.Custom = LOCTEXT("Pallas_Custom", "Hands are washed before supper. She checks. She checks the captain twice.");
		One.Service[0] = TEXT("Scar");
		One.Title[0] = LOCTEXT("Scar_Title", "Needle and thread");
		One.Does[0] = LOCTEXT("Scar_Does", "Takes one scar away in each descent, or makes it mean more");
		One.Service[1] = TEXT("FirstFall");
		One.Title[1] = LOCTEXT("FirstFall_Title", "Not today");
		One.Does[1] = LOCTEXT("FirstFall_Does", "The first fall of each descent costs no experience");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Pallas_Meet0", "Hold this. Press there. No, on me. Good. You will do."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Pallas_Ask0", "You have no doctor. I have seen how you walk. Where may I put my bag?"));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Pallas_Day0", "It is broken in two places. I suggest that you stop going to those places."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Pallas_Day1", "I have three kinds of patient. The brave ones take the longest."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Pallas_Day2", "Ysmay's tea works. I do not know why, and it keeps me awake."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Pallas_Day3", "You may have the bone back, if you like. Some people like to have it back."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Pallas_Day4", "Sleep, water, and nobody hitting you. I can prescribe two of them."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Pallas_Warm0", "You came to me with nothing at all today. I hardly knew what to do with my hands."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Pallas_Warm1", "I have stopped keeping the big needle on the table. That is a compliment."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Pallas_Cold0", "I sewed that shut on Tuesday. On Tuesday!"));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Pallas_Cold1", "Put it on the table. All of it. No, I do not want to hear how it happened."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Pallas_Warn0", "I cannot mend somebody who does this for sport. Once more, and I stop trying."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Pallas_Leave0", "Change the dressing every day. I shall not be here to say it twice."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Pallas_Letter0", "Forty patients here and all of them do as they are told. It is dreadfully dull."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Pallas_Letter1", "How is the shoulder? Do not write that it is fine. Write how it is."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Pallas_Letter2", "I used your case in a lecture. Nobody believed it. I showed them the thread."));
	}

	void Sark(FPerson& One)
	{
		One.Id = TEXT("Sark");
		One.Name = LOCTEXT("Sark_Name", "Widow Sark");
		One.Trade = LOCTEXT("Sark_Trade", "lender");
		One.Body = TEXT("Round");
		One.StandIn = TEXT("SK_Marrow");
		One.Coat = FLinearColor(0.12f, 0.08f, 0.12f);
		One.Trouble = ETrouble::Caged;
		One.Likes[0] = TEXT("Chests");
		One.Likes[1] = TEXT("Elites");
		One.Likes[2] = TEXT("FriendHurt");
		One.Hates[0] = TEXT("Quiet");
		One.Hates[1] = TEXT("FriendUp");
		One.Custom = LOCTEXT("Sark_Custom", "Nobody owes anybody anything at table. After table, she has a small book.");
		One.Service[0] = TEXT("Debts");
		One.Title[0] = LOCTEXT("Debts_Title", "Two at a time");
		One.Does[0] = LOCTEXT("Debts_Does", "You may carry two debts at once, and the collectors are gentler");
		One.Service[1] = TEXT("Loan");
		One.Title[1] = LOCTEXT("Loan_Title", "From her own purse");
		One.Does[1] = LOCTEXT("Loan_Does", "Lends filings now. A fifth more goes back after the next boss");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Sark_Meet0", "Four husbands put me behind bars, one way or another. You are the first to open them."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Sark_Ask0", "I shall pay for the bed. You will find that I insist. You will find that it is a loan."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Sark_Day0", "Money is only a promise with a face on it."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Sark_Day1", "My second husband was a kind man. It ruined him."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Sark_Day2", "Marrow and I do not compete. We compare."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Sark_Day3", "You can tell a person by how they pay the last coin, never the first."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Sark_Day4", "I forgive everybody. I simply also write it down."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Sark_Warm0", "I tore a page out of the book today. Yours. Do not ask me to do it twice."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Sark_Warm1", "You settle things. In my trade, dear, that is what we call beautiful."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Sark_Cold0", "There is a word for people who come home with nothing. It is home. Think about that."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Sark_Cold1", "You are in the small book, dear. In the back."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Sark_Warn0", "I am calling something in. It is either your better side or my trunk."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Sark_Leave0", "We are even. I do so hate to be even with anybody."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Sark_Letter0", "Husband number five has asked. I have asked for his books first."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Sark_Letter1", "I hold the deed to a lighthouse now. It is under water. The view is remarkable."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Sark_Letter2", "You still owe me one supper. I am charging no interest. I must be ill."));
	}

	void Jory(FPerson& One)
	{
		One.Id = TEXT("Jory");
		One.Name = LOCTEXT("Jory_Name", "Jory Bell");
		One.Trade = LOCTEXT("Jory_Trade", "a bell caster's son");
		One.Body = TEXT("Slim");
		One.StandIn = TEXT("SK_Harrier");
		One.Coat = FLinearColor(0.28f, 0.2f, 0.08f);
		One.Trouble = ETrouble::Stuck;
		One.Likes[0] = TEXT("Stands");
		One.Likes[1] = TEXT("Finish");
		One.Likes[2] = TEXT("Mixes");
		One.Hates[0] = TEXT("Tonics");
		One.Hates[1] = TEXT("Smash");
		One.Custom = LOCTEXT("Jory_Custom", "He taps each glass before it is filled, and frowns at one of them.");
		One.Service[0] = TEXT("BossBell");
		One.Title[0] = LOCTEXT("BossBell_Title", "His father's bell");
		One.Service[1] = TEXT("Vow");
		One.Title[1] = LOCTEXT("Vow_Title", "Two promises");
		One.Does[1] = LOCTEXT("Vow_Does", "You may hold two vows at once");
		One.Does[0] = LOCTEXT("BossBell_Does", "It rings when a boss wakes: for 20 seconds that boss hits 15% weaker");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Jory_Meet0", "My father's bell fell on me. He would have said it was my fault. It was in tune, though."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Jory_Ask0", "I need a place to pour bronze. I will be careful. My father was careful."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Jory_Day0", "A bell is a promise that somebody can hit."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Jory_Day1", "The crack is where the good note was. That is what my father said about everything."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Jory_Day2", "The bell of the raft is a hair flat. Nobody else can hear it. I envy them."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Jory_Day3", "You never cast a bell on a day when you have lied. It hears."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Jory_Day4", "Ebba sings a note, I tap the glass, and the cats leave. We call it music."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Jory_Warm0", "I cast a small one with your name in it. It rings best when you are not here."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Jory_Warm1", "You said it, and then you did it. That is a clean note."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Jory_Cold0", "That was a wrong note. All of it, from the first stair down."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Jory_Cold1", "You drank your courage. My father did, too."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Jory_Warn0", "I am letting the mold cool. If I hear one more bad descent, I break it."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Jory_Leave0", "Listen. That is me, not being here."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Jory_Letter0", "They let me ring the drowned bell. Nobody heard it. It was perfect."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Jory_Letter1", "Found my father's mark on a bell at the very bottom. He never said."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Jory_Letter2", "I tuned the raft's bell before I left. Has nobody noticed? Nobody has noticed."));
	}

	void Nim(FPerson& One)
	{
		One.Id = TEXT("Nim");
		One.Name = LOCTEXT("Nim_Name", "Nim");
		One.Trade = LOCTEXT("Nim_Trade", "whom nobody counted");
		One.Body = TEXT("Small");
		One.StandIn = TEXT("SK_Tobit");
		One.Coat = FLinearColor(0.18f, 0.18f, 0.18f);
		One.Trouble = ETrouble::Lost;
		One.Likes[0] = TEXT("Secrets");
		One.Likes[1] = TEXT("Gentle");
		One.Likes[2] = TEXT("FriendUp");
		One.Hates[0] = TEXT("Crowds");
		One.Hates[1] = TEXT("Elites");
		One.Custom = LOCTEXT("Nim_Custom", "There is one plate too many each night, and it is empty in the morning.");
		One.Service[0] = TEXT("Gift");
		One.Title[0] = LOCTEXT("Gift_Title", "Something on the pillow");
		One.Does[0] = LOCTEXT("Gift_Does", "A small useful thing lies on your bed at each return");
		One.Service[1] = TEXT("TwoGifts");
		One.Title[1] = LOCTEXT("TwoGifts_Title", "Two things");
		One.Does[1] = LOCTEXT("TwoGifts_Does", "Two lie there. Take one");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Nim_Meet0", "You can see me? Say it again. Say that you can see me."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Nim_Ask0", "I do not need a bed. I only wanted to be asked."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Nim_Day0", "I was here the whole time. It is all right. It is nice, being surprised at."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Nim_Day1", "The Office has a list with everybody on it. I looked. I looked twice."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Nim_Day2", "I know where all the lost things go. They come and sit with me."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Nim_Day3", "If I stand very still, the gull lands on me. That counts, I think."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Nim_Day4", "Bram said good morning. He looked right at me. I had to sit down."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Nim_Warm0", "You laid a place for me. With a fork."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Nim_Warm1", "I had a birthday once. I should like it to be the day you found me."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Nim_Cold0", "You did not look behind the door. I was behind the door."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Nim_Cold1", "It is fine. I am used to it. That is the bad part."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Nim_Warn0", "I think I am getting hard to see again."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Nim_Leave0", "The bed is made and the plate is washed. Nobody saw anybody go."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Nim_Letter0", "This letter was here yesterday, too. You put a cup on it."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Nim_Letter1", "I found another one like me. We counted each other. It took all day."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Nim_Letter2", "The thing you were looking for is under the third step. I did not take it. I kept it company."));
	}

	void Osk(FPerson& One)
	{
		One.Id = TEXT("Osk");
		One.Name = LOCTEXT("Osk_Name", "Osk");
		One.Trade = LOCTEXT("Osk_Trade", "runaway bailiff");
		One.Body = TEXT("Broad");
		One.StandIn = TEXT("SK_Bram");
		One.Coat = FLinearColor(0.18f, 0.2f, 0.24f);
		One.Trouble = ETrouble::Caged;
		One.Likes[0] = TEXT("FriendUp");
		One.Likes[1] = TEXT("Elites");
		One.Likes[2] = TEXT("Works");
		One.Hates[0] = TEXT("Chests");
		One.Hates[1] = TEXT("Gentle");
		One.Custom = LOCTEXT("Osk_Custom", "He stands between the door and the table until everybody has sat down.");
		One.Service[0] = TEXT("Block");
		One.Title[0] = LOCTEXT("Block_Title", "Shield drill");
		One.Does[0] = LOCTEXT("Block_Does", "Your companion blocks one blow, and is ready again after 8 seconds");
		One.Service[1] = TEXT("Shove");
		One.Title[1] = LOCTEXT("Shove_Title", "And push");
		One.Does[1] = LOCTEXT("Shove_Does", "After a block it throws back whoever stands close");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Osk_Meet0", "They told me to guard this door. I looked at what was behind it. Then I would not."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Osk_Ask0", "I can stand all night. I would rather not have to. I never said that before."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Osk_Day0", "A shield is not for you. It is for whoever is beside you. They leave that out."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Osk_Day1", "I wore number 212. I have not decided what I am instead."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Osk_Day2", "The clerk and I do not talk about the old firm. We nod."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Osk_Day3", "Knees bent. No, more. There. Now I could not knock you over. I am a bit proud."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Osk_Day4", "I dreamed that I opened a door. That was the whole dream."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Osk_Warm0", "I would hold a door for you. You know what that means, from me."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Osk_Warm1", "You went back for your friend. The Office has no drill for that. I am writing one."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Osk_Cold0", "You opened every box down there. I used to do that for the Office. Ask me how I sleep."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Osk_Cold1", "I turned my back on people for eleven years. I know what it looks like."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Osk_Warn0", "I left one post because of this. I can leave two."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Osk_Leave0", "Relieved of duty. By myself."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Osk_Letter0", "I guard a bridge that nobody pays for. People say thank you. It is confusing."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Osk_Letter1", "Met a warden from the old firm. We drank tea. Then he put his number in the river."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Osk_Letter2", "Tell your companion: elbow in. It is always the elbow."));
	}

	void Thessa(FPerson& One)
	{
		One.Id = TEXT("Thessa");
		One.Name = LOCTEXT("Thessa_Name", "Thessa Wick");
		One.Trade = LOCTEXT("Thessa_Trade", "lamp maker");
		One.Body = TEXT("Slim");
		One.StandIn = TEXT("SK_Pell");
		One.Coat = FLinearColor(0.36f, 0.26f, 0.1f);
		One.Trouble = ETrouble::Lost;
		One.Likes[0] = TEXT("Shrines");
		One.Likes[1] = TEXT("Works");
		One.Likes[2] = TEXT("Light");
		One.Hates[0] = TEXT("Smash");
		One.Hates[1] = TEXT("Slow");
		One.Custom = LOCTEXT("Thessa_Custom", "The last one to bed does not blow out the lamp. It is asked to rest.");
		One.Service[0] = TEXT("Light");
		One.Title[0] = LOCTEXT("Light_Title", "A longer wick");
		One.Does[0] = LOCTEXT("Light_Does", "Dark floors are lighter for you, and no lighter for the foes");
		One.Service[1] = TEXT("ShrineLight");
		One.Title[1] = LOCTEXT("ShrineLight_Title", "Leaves one burning");
		One.Does[1] = LOCTEXT("ShrineLight_Does", "The shrine of each floor stands on your map from the start");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Thessa_Meet0", "My lamp went out. I had words with it. Then I had only words."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Thessa_Ask0", "A house this dark wants a lamp maker. I do not even need to ask, do I?"));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Thessa_Day0", "Wick, oil, glass. The dark is only what happens when you forget one."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Thessa_Day1", "The Lampwright below was my teacher's teacher. We do not mention him at supper."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Thessa_Day2", "Trim it short and it lives long. I have tried to live like that. It is dull."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Thessa_Day3", "That lamp there is sulking. Give it a minute and do not look."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Thessa_Day4", "Amber glass for home. White glass for bad news. I keep no white glass."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Thessa_Warm0", "I put a lamp in the window. It is lit when you are down there. Only then."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Thessa_Warm1", "You bring light back up with you. I can see it on the others."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Thessa_Cold0", "You broke a lamp. A lit one. It was doing nothing to you."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Thessa_Cold1", "I have turned your lamp down. You will find the bed by walking into it."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Thessa_Warn0", "I have oil for one more descent of this. Then I take my wicks."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Thessa_Leave0", "I have left them burning. Please ask them to rest. Ask nicely."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Thessa_Letter0", "I lit a street under the sea. Forty lamps. One of them winks. I let it."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Thessa_Letter1", "Is the one in the window still lit? It should be. I made it stubborn."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Thessa_Letter2", "They sell the dark in jars here. I bought one, and opened it at noon. Nothing. Cheats."));
	}

	void Perrin(FPerson& One)
	{
		One.Id = TEXT("Perrin");
		One.Name = LOCTEXT("Perrin_Name", "Perrin Caul");
		One.Trade = LOCTEXT("Perrin_Trade", "map thief");
		One.Body = TEXT("Slim");
		One.StandIn = TEXT("SK_Harrier");
		One.Coat = FLinearColor(0.12f, 0.24f, 0.22f);
		One.Trouble = ETrouble::Owed;
		One.Likes[0] = TEXT("Secrets");
		One.Likes[1] = TEXT("Quick");
		One.Likes[2] = TEXT("Chests");
		One.Hates[0] = TEXT("Slow");
		One.Hates[1] = TEXT("Errand");
		One.Custom = LOCTEXT("Perrin_Custom", "Orla locks up her ink before supper, and he passes it to her after.");
		One.Service[0] = TEXT("MoreSecret");
		One.Title[0] = LOCTEXT("MoreSecret_Title", "Reads between lines");
		One.Does[0] = LOCTEXT("MoreSecret_Does", "There is one more secret on each floor");
		One.Service[1] = TEXT("WholeMap");
		One.Title[1] = LOCTEXT("WholeMap_Title", "Borrowed sheet");
		One.Does[1] = LOCTEXT("WholeMap_Does", "One floor in each descent lies open on your map from the start");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Perrin_Meet0", "Those are not stolen. They are borrowed from people who were not using them."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Perrin_Ask0", "I shall be no trouble. Tell Orla I said that. From further away."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Perrin_Day0", "Every map has a lie in it, to catch thieves. I collect the lies."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Perrin_Day1", "Orla says I took her compass. I say she lost her way. We are both right."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Perrin_Day2", "The best part of any map is the edge, where they stopped being brave."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Perrin_Day3", "I once sold a man the map to his own house. He was very moved."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Perrin_Day4", "Walls are only rumors. Lean on one. No, not that one."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Perrin_Warm0", "I drew you a map of the way home. There is no lie in it. I checked twice, out of habit."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Perrin_Warm1", "You look behind things. I could cry. I could also pick your pocket, but I did not."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Perrin_Cold0", "You ran errands. Errands! There were walls down there with nothing written on them."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Perrin_Cold1", "I would tell you where it is, but you seem content with where it is not."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Perrin_Warn0", "I have a map with a way out of here on it. It is signed Orla. Do not make me use it."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Perrin_Leave0", "I was never here. I have the papers to prove it."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Perrin_Letter0", "Tell Orla her compass points at me. It always did. That was the trouble."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Perrin_Letter1", "Found a whole floor that nobody drew. I drew it badly, on purpose, to keep it."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Perrin_Letter2", "They have hired me to catch map thieves. I start with the lazy ones."));
	}

	void Una(FPerson& One)
	{
		One.Id = TEXT("Una");
		One.Name = LOCTEXT("Una_Name", "Una Strake");
		One.Trade = LOCTEXT("Una_Trade", "armorer");
		One.Body = TEXT("Round");
		One.StandIn = TEXT("SK_Orla");
		One.Coat = FLinearColor(0.2f, 0.16f, 0.2f);
		One.Trouble = ETrouble::Stuck;
		One.Likes[0] = TEXT("Craft");
		One.Likes[1] = TEXT("Wounds");
		One.Likes[2] = TEXT("Mixes");
		One.Hates[0] = TEXT("Light");
		One.Hates[1] = TEXT("Stands");
		One.Custom = LOCTEXT("Una_Custom", "Whatever is laid on the bench overnight is mended in the morning, also the cat's collar.");
		One.Service[0] = TEXT("FreeRaise");
		One.Title[0] = LOCTEXT("FreeRaise_Title", "On the house");
		One.Does[0] = LOCTEXT("FreeRaise_Does", "Raises one thing to your level without pay, once a descent");
		One.Service[1] = TEXT("ArmorRaise");
		One.Title[1] = LOCTEXT("ArmorRaise_Title", "She knows the fit");
		One.Does[1] = LOCTEXT("ArmorRaise_Does", "Raising helmets, coats, gloves and boots costs a quarter less");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Una_Meet0", "Careful, I am wedged between two breastplates. Mine both. It is a long story."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Una_Ask0", "Bram does weapons. I do whatever stands in front of weapons. You need both of us."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Una_Day0", "Armor is a letter to somebody who wants to hurt you. It says no."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Una_Day1", "That dent is good. That dent means it worked."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Una_Day2", "Bram says I hammer in the wrong rhythm. I hammer in mine."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Una_Day3", "A buckle should hold when you are frightened and open when you are tired."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Una_Day4", "Show me the back of it. Anybody can make a front."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Una_Warm0", "I put a stitch inside your collar. It does nothing. I wanted it there."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Una_Warm1", "You brought it home with the marks in it. That is how one says thank you to a smith."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Una_Cold0", "Not a mark on it. Did you carry my work round in a bag?"));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Una_Cold1", "It fits you. I do not know why I should keep saying that it suits you."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Una_Warn0", "My anvil has wheels. I do not say that to everybody."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Una_Leave0", "Keep it oiled. Keep it on. That is all I ever wanted from anybody."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Una_Letter0", "I made a helmet for a fellow with no head. We were both very practical about it."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Una_Letter1", "The iron here rings like yours did in the rain. I made a kettle of it."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Una_Letter2", "Check the left strap. I know you. It is the left strap."));
	}

	void Passenger(FPerson& One)
	{
		One.Id = TEXT("Passenger");
		One.Name = LOCTEXT("Passenger_Name", "The Passenger");
		One.Trade = LOCTEXT("Passenger_Trade", "nobody knows");
		One.Body = TEXT("Tall");
		One.StandIn = TEXT("SK_Cantor");
		One.Coat = FLinearColor(0.06f, 0.06f, 0.08f);
		One.Trouble = ETrouble::Owed;
		One.Likes[0] = TEXT("Quiet");
		One.Likes[1] = TEXT("Finish");
		One.Likes[2] = TEXT("Sober");
		One.Hates[0] = TEXT("Pets");
		One.Hates[1] = TEXT("Errand");
		One.Custom = LOCTEXT("Passenger_Custom", "One chair is always turned to the wall. In the morning it is turned back.");
		One.Service[0] = TEXT("Change");
		One.Title[0] = LOCTEXT("Change_Title", "One thing is different");
		One.Does[0] = LOCTEXT("Change_Does", "Changes one thing at each visit. It will not say what");
		One.Service[1] = TEXT("Changes");
		One.Title[1] = LOCTEXT("Changes_Title", "Two things are different");
		One.Does[1] = LOCTEXT("Changes_Does", "Changes two");
		One.Lines[static_cast<int32>(ELine::Meet)].Add(LOCTEXT("Passenger_Meet0", "You have paid. I had wondered who it would be."));
		One.Lines[static_cast<int32>(ELine::Ask)].Add(LOCTEXT("Passenger_Ask0", "I have a ticket for this place. It is dated today. It was dated today when I bought it."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Passenger_Day0", "It has been seen to."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Passenger_Day1", "You will not notice at first. That is the kind part."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Passenger_Day2", "I sat in another seat last night. The sea was on the other side."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Passenger_Day3", "There were seven stairs. Now there are the right number."));
		One.Lines[static_cast<int32>(ELine::Day)].Add(LOCTEXT("Passenger_Day4", "I get off at the end. We are not at the end."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Passenger_Warm0", "I changed nothing today. I wanted to see it as you left it."));
		One.Lines[static_cast<int32>(ELine::Warm)].Add(LOCTEXT("Passenger_Warm1", "Somebody has written your name on the ticket, under mine. It is my hand."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Passenger_Cold0", "Something was the same this morning. I left it so."));
		One.Lines[static_cast<int32>(ELine::Cold)].Add(LOCTEXT("Passenger_Cold1", "You will be asked where I sat. Say that you do not remember. You will not."));
		One.Lines[static_cast<int32>(ELine::Warn)].Add(LOCTEXT("Passenger_Warn0", "The next stop is announced."));
		One.Lines[static_cast<int32>(ELine::Leave)].Add(LOCTEXT("Passenger_Leave0", "Mine."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Passenger_Letter0", "The clock in your house is right now. It was not wrong. Now it is right."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Passenger_Letter1", "Arrived. It is the place that I set out from, seen from behind."));
		One.Lines[static_cast<int32>(ELine::Letter)].Add(LOCTEXT("Passenger_Letter2", "Do not answer this. You already have."));
	}

	using FFill = void (*)(FPerson&);
	const FFill Fillers[] =
	{
		&Hanne,
		&Dov,
		&Ysmay,
		&Corrin,
		&Bettany,
		&Dunns,
		&Weir,
		&Ebba,
		&Nineteen,
		&Mirelle,
		&Tam,
		&Grist,
		&Bo,
		&Lune,
		&Quince,
		&Pallas,
		&Sark,
		&Jory,
		&Nim,
		&Osk,
		&Thessa,
		&Perrin,
		&Una,
		&Passenger,
	};

	FWord Word(const TCHAR* Id, const TCHAR* Source, float Limit, bool bAtMost, const FText& Says, const FText& Pleased, const FText& Hurt)
	{
		FWord Out;
		Out.Id = Id;
		Out.Source = Source;
		Out.Limit = Limit;
		Out.bAtMost = bAtMost;
		Out.Says = Says;
		Out.Pleased = Pleased;
		Out.Hurt = Hurt;
		return Out;
	}

	using GloamHappenings::EDoes;
	using GloamHappenings::FDoes;
	FDoes Does(EDoes What, int32 Count, const TCHAR* Who = nullptr)
	{
		FDoes Out;
		Out.What = What;
		Out.Count = Count;
		if (Who) { Out.Who = Who; }
		return Out;
	}

	void Story(TArray<GloamHappenings::FRow>& Rows, const TCHAR* Id, int32 From, std::initializer_list<const TCHAR*> Who, const FText& Said)
	{
		GloamHappenings::FRow& Row = Rows.AddDefaulted_GetRef();
		Row.Id = Id;
		Row.From = From;
		Row.Story = Said;
		for (const TCHAR* One : Who) { Row.Who.Add(One); }
	}

	void Reply(TArray<GloamHappenings::FRow>& Rows, const FText& Said, std::initializer_list<FDoes> List)
	{
		GloamHappenings::FAnswer& New = Rows.Last().Answers.AddDefaulted_GetRef();
		New.Words = Said;
		for (const FDoes& One : List) { New.Does.Add(One); }
	}

	void Thing(TArray<GloamCabin::FThing>& Rows, const TCHAR* Id, const FText& Name, const TCHAR* Mesh, const TCHAR* StandIn, const FText& Asks)
	{
		GloamCabin::FThing& Row = Rows.AddDefaulted_GetRef();
		Row.Id = Id;
		Row.Name = Name;
		Row.Mesh = Mesh;
		Row.StandIn = StandIn;
		Row.Asks = Asks;
	}
	void Choice(TArray<GloamCabin::FThing>& Rows, const TCHAR* Id, const FText& Said)
	{
		GloamCabin::FAnswer& New = Rows.Last().Answers.AddDefaulted_GetRef();
		New.Id = Id;
		New.Words = Said;
	}
}

const TArray<GloamHome::FPerson>& GloamHome::People()
{
	static const TArray<FPerson> Rows = []
	{
		TArray<FPerson> Out;
		for (const GloamHomeRowsLocal::FFill Fill : GloamHomeRowsLocal::Fillers) { Fill(Out.AddDefaulted_GetRef()); }
		return Out;
	}();
	return Rows;
}

const TArray<GloamHome::FWord>& GloamHome::Words()
{
	using GloamHomeRowsLocal::Word;
	static const TArray<FWord> Rows =
	{
		Word(TEXT("Secrets"), TEXT("SecretFound"), 2.0f, false, LOCTEXT("Word_Secrets", "finding hidden places"), LOCTEXT("Pleased_Secrets", "You looked behind the walls."), LOCTEXT("Hurt_Secrets", "You had to pry behind every wall.")),
		Word(TEXT("Chests"), TEXT("ChestOpened"), 5.0f, false, LOCTEXT("Word_Chests", "opening chests"), LOCTEXT("Pleased_Chests", "You left no lid shut."), LOCTEXT("Hurt_Chests", "You opened everything that has a lid.")),
		Word(TEXT("Shrines"), TEXT("ShrineUsed"), 2.0f, false, LOCTEXT("Word_Shrines", "using shrines"), LOCTEXT("Pleased_Shrines", "You stopped at the shrines."), LOCTEXT("Hurt_Shrines", "You prayed at every corner.")),
		Word(TEXT("Smash"), TEXT("ThingSmashed"), 45.0f, false, LOCTEXT("Word_Smash", "smashing things"), LOCTEXT("Pleased_Smash", "You made some noise with the crockery."), LOCTEXT("Hurt_Smash", "You broke everything that stood there.")),
		Word(TEXT("Gentle"), TEXT("ThingSmashed"), 15.0f, true, LOCTEXT("Word_Gentle", "leaving things whole"), LOCTEXT("Pleased_Gentle", "You left things standing."), LOCTEXT("Hurt_Gentle", "You walked past all of it with your hands in your pockets.")),
		Word(TEXT("Beasts"), TEXT("BeastFelled"), 1.0f, false, LOCTEXT("Word_Beasts", "felling a marked beast"), LOCTEXT("Pleased_Beasts", "You brought down a great beast."), LOCTEXT("Hurt_Beasts", "You hunted down a beast that had done nothing.")),
		Word(TEXT("Works"), TEXT("PlaceUsed"), 4.0f, false, LOCTEXT("Word_Works", "using levers, bells and barrels"), LOCTEXT("Pleased_Works", "You made the old works move again."), LOCTEXT("Hurt_Works", "You pulled every lever you saw.")),
		Word(TEXT("Finish"), TEXT("FinishingMove"), 6.0f, false, LOCTEXT("Word_Finish", "finishing moves"), LOCTEXT("Pleased_Finish", "You ended it cleanly, again and again."), LOCTEXT("Hurt_Finish", "You made a show of every end.")),
		Word(TEXT("Close"), TEXT("LateDodge"), 6.0f, false, LOCTEXT("Word_Close", "dodging at the last moment"), LOCTEXT("Pleased_Close", "You let them come close, and then you were gone."), LOCTEXT("Hurt_Close", "You waited until the very last moment, each time.")),
		Word(TEXT("Falls"), TEXT("HeroFell"), 1.0f, false, LOCTEXT("Word_Falls", "falling"), LOCTEXT("Pleased_Falls", "You fell and came back."), LOCTEXT("Hurt_Falls", "You fell down there.")),
		Word(TEXT("Stands"), TEXT("HeroFell"), 0.0f, true, LOCTEXT("Word_Stands", "not falling once"), LOCTEXT("Pleased_Stands", "You did not fall once."), LOCTEXT("Hurt_Stands", "You never so much as stumbled.")),
		Word(TEXT("Tonics"), TEXT("TonicDrunk"), 9.0f, false, LOCTEXT("Word_Tonics", "drinking many tonics"), LOCTEXT("Pleased_Tonics", "You knew when to drink."), LOCTEXT("Hurt_Tonics", "You drank bottle after bottle.")),
		Word(TEXT("Sober"), TEXT("TonicDrunk"), 3.0f, true, LOCTEXT("Word_Sober", "drinking few tonics"), LOCTEXT("Pleased_Sober", "You hardly touched the bottle."), LOCTEXT("Hurt_Sober", "You left the good bottles full.")),
		Word(TEXT("Errand"), TEXT("ErrandEnded"), 1.0f, false, LOCTEXT("Word_Errand", "ending an errand"), LOCTEXT("Pleased_Errand", "You kept your word to somebody."), LOCTEXT("Hurt_Errand", "You ran errands for them.")),
		Word(TEXT("Craft"), TEXT("ItemImproved"), 2.0f, false, LOCTEXT("Word_Craft", "improving gear"), LOCTEXT("Pleased_Craft", "You took care of your things."), LOCTEXT("Hurt_Craft", "You hammered on things that were fine.")),
		Word(TEXT("Pets"), TEXT("AnimalPetted"), 1.0f, false, LOCTEXT("Word_Pets", "petting an animal"), LOCTEXT("Pleased_Pets", "You had a hand free for an animal."), LOCTEXT("Hurt_Pets", "You fussed over the animals.")),
		Word(TEXT("Mixes"), TEXT("Reaction"), 12.0f, false, LOCTEXT("Word_Mixes", "setting off reactions"), LOCTEXT("Pleased_Mixes", "You mixed things that ought not to be mixed."), LOCTEXT("Hurt_Mixes", "You mixed things that ought not to be mixed.")),
		Word(TEXT("Elites"), TEXT("Elites"), 8.0f, false, LOCTEXT("Word_Elites", "felling elites"), LOCTEXT("Pleased_Elites", "You went for the strong ones."), LOCTEXT("Hurt_Elites", "You went looking for the strong ones.")),
		Word(TEXT("Crowds"), TEXT("Foes"), 170.0f, false, LOCTEXT("Word_Crowds", "felling very many foes"), LOCTEXT("Pleased_Crowds", "You cleared the place out."), LOCTEXT("Hurt_Crowds", "So many of them, in one descent.")),
		Word(TEXT("Quiet"), TEXT("Foes"), 95.0f, true, LOCTEXT("Word_Quiet", "leaving many foes alone"), LOCTEXT("Pleased_Quiet", "You let a good many of them be."), LOCTEXT("Hurt_Quiet", "You sneaked past half of them.")),
		Word(TEXT("FriendUp"), TEXT("FriendUp"), 1.0f, false, LOCTEXT("Word_FriendUp", "helping a companion up"), LOCTEXT("Pleased_FriendUp", "You helped your friend up."), LOCTEXT("Hurt_FriendUp", "You had to pick up somebody again.")),
		Word(TEXT("FriendHurt"), TEXT("FriendDown"), 2.0f, false, LOCTEXT("Word_FriendHurt", "letting a companion go down"), LOCTEXT("Pleased_FriendHurt", "Your friend took the blows for you."), LOCTEXT("Hurt_FriendHurt", "Your friend went down, more than once.")),
		Word(TEXT("Wounds"), TEXT("Harm"), 5.0f, false, LOCTEXT("Word_Wounds", "taking many blows"), LOCTEXT("Pleased_Wounds", "You took a beating and went on."), LOCTEXT("Hurt_Wounds", "You came home in pieces.")),
		Word(TEXT("Light"), TEXT("Harm"), 1.5f, true, LOCTEXT("Word_Light", "taking few blows"), LOCTEXT("Pleased_Light", "You came home hardly scratched."), LOCTEXT("Hurt_Light", "You came home without a scratch. From what?")),
		Word(TEXT("Parts"), TEXT("PartFound"), 24.0f, false, LOCTEXT("Word_Parts", "bringing materials home"), LOCTEXT("Pleased_Parts", "You brought a full bag home."), LOCTEXT("Hurt_Parts", "You picked the place clean.")),
		Word(TEXT("Quick"), TEXT("Minutes"), 22.0f, true, LOCTEXT("Word_Quick", "a quick descent"), LOCTEXT("Pleased_Quick", "You did not dawdle."), LOCTEXT("Hurt_Quick", "You raced through it.")),
		Word(TEXT("Slow"), TEXT("Minutes"), 45.0f, false, LOCTEXT("Word_Slow", "taking your time"), LOCTEXT("Pleased_Slow", "You took your time."), LOCTEXT("Hurt_Slow", "You took for ever.")),
	};
	return Rows;
}

const TArray<GloamHappenings::FRow>& GloamHappenings::Rows()
{
	using namespace GloamHomeRowsLocal;
	static const TArray<FRow> All = []
	{
		TArray<FRow> Out;
		Story(Out, TEXT("Leak"), 1, {}, LOCTEXT("Story_Leak", "The raft has a leak. It is a small leak and it has already been given a name. Bram can mend it with iron today, or Orla can mend it with wax and an evening of everybody's time."));
		Reply(Out, LOCTEXT("Story_Leak_0", "Buy the iron"), { Does(EDoes::Filings, -40), Does(EDoes::LikeAll, 1) });
		Reply(Out, LOCTEXT("Story_Leak_1", "Spend the evening"), { Does(EDoes::Part, -4), Does(EDoes::Tonic, 1) });
		Story(Out, TEXT("Bottle"), 1, {}, LOCTEXT("Story_Bottle", "A bottle has come alongside. In it there is a letter from somebody below who thanks you for a lamp that you left burning. You do not remember the lamp. There is something wrapped in the letter."));
		Reply(Out, LOCTEXT("Story_Bottle_0", "Keep what is in it"), { Does(EDoes::Filings, 60) });
		Story(Out, TEXT("Stranger"), 1, {}, LOCTEXT("Story_Stranger", "A stranger slept in the boat last night. She was gone by morning. She left the boat cleaner than it was, and a coin on the seat that nobody here can read."));
		Reply(Out, LOCTEXT("Story_Stranger_0", "Hang the coin over the door"), { Does(EDoes::Tonic, 1) });
		Reply(Out, LOCTEXT("Story_Stranger_1", "Sell it to Marrow"), { Does(EDoes::Filings, 70) });
		Story(Out, TEXT("Gulls"), 1, {}, LOCTEXT("Story_Gulls", "The gulls have learned to lift the lid of the stew. Tobit has declared war. The gulls have not been told."));
		Reply(Out, LOCTEXT("Story_Gulls_0", "Make peace, with a fish each day"), { Does(EDoes::Part, -3), Does(EDoes::LikeAll, 1) });
		Reply(Out, LOCTEXT("Story_Gulls_1", "Let Tobit have his war"), { Does(EDoes::FoePart, 4), Does(EDoes::HurtAll, 1) });
		Story(Out, TEXT("Bell"), 1, {}, LOCTEXT("Story_Bell", "The bell rang in the night, by itself, once. Everybody came out and stood on the deck in their shirts. Nobody was missing. Somebody made tea, and it became rather a good night."));
		Reply(Out, LOCTEXT("Story_Bell_0", "Say goodnight"), { Does(EDoes::LikeAll, 1) });
		Story(Out, TEXT("Ice"), 1, {}, LOCTEXT("Story_Ice", "There was ice on the water this morning, in a ring round the raft, as wide as a street. It melted at noon. In the last piece of it a lens was frozen."));
		Reply(Out, LOCTEXT("Story_Ice_0", "Take it out"), { Does(EDoes::Lens, 1) });
		Story(Out, TEXT("Census"), 1, {}, LOCTEXT("Story_Census", "A clerk of the Brass Office rows round the raft and asks how many people live here. He has a form for each of them and a fine for each form. He looks tired."));
		Reply(Out, LOCTEXT("Story_Census_0", "Pay the fine for everybody"), { Does(EDoes::Filings, -80), Does(EDoes::LikeAll, 1) });
		Reply(Out, LOCTEXT("Story_Census_1", "Tell him that nobody lives here"), { Does(EDoes::Filings, 0), Does(EDoes::HurtAll, 1), Does(EDoes::Part, 5) });
		Story(Out, TEXT("Barge"), 1, {}, LOCTEXT("Story_Barge", "Marrow's cousin has moored next to us. He sells the same things as Marrow, for a little less, and he sings while he does it. Marrow has not come out all day."));
		Reply(Out, LOCTEXT("Story_Barge_0", "Send the cousin on his way"), { Does(EDoes::LikeAll, 1) });
		Reply(Out, LOCTEXT("Story_Barge_1", "Buy from him while he is here"), { Does(EDoes::Filings, -50), Does(EDoes::Lens, 1) });
		Story(Out, TEXT("Fog"), 1, {}, LOCTEXT("Story_Fog", "Three days of fog. Somebody out there answered the bell with another bell. In the morning a crate floated by, with our own name on it, spelled wrongly."));
		Reply(Out, LOCTEXT("Story_Fog_0", "Open the crate"), { Does(EDoes::Part, 7) });
		Story(Out, TEXT("Wedding"), 2, {}, LOCTEXT("Story_Wedding", "Two people from a raft down the stream want to be married on ours, because ours has a bell. They ask for the deck, and for one evening without any talk of the delve."));
		Reply(Out, LOCTEXT("Story_Wedding_0", "Give them the deck, and a present"), { Does(EDoes::Filings, -60), Does(EDoes::LikeAll, 1) });
		Reply(Out, LOCTEXT("Story_Wedding_1", "Give them the deck"), { Does(EDoes::Tonic, 1) });
		Story(Out, TEXT("Net"), 1, {}, LOCTEXT("Story_Net", "The net came up torn. Whatever tore it left a tooth in it as long as a hand. Orla has measured the tooth. Then she measured the raft."));
		Reply(Out, LOCTEXT("Story_Net_0", "Keep the tooth"), { Does(EDoes::FoePart, 6) });
		Reply(Out, LOCTEXT("Story_Net_1", "Throw it back, with respect"), { Does(EDoes::Tonic, 1) });
		Story(Out, TEXT("Song"), 2, {}, LOCTEXT("Story_Song", "There is a song about you now. A man in a passing boat sang it. It has eleven verses. In the sixth you lose a boot. Everybody here agrees that the sixth is the best."));
		Reply(Out, LOCTEXT("Story_Song_0", "Ask him to sing the sixth again"), { Does(EDoes::LikeAll, 1) });
		Reply(Out, LOCTEXT("Story_Song_1", "Pay him to forget the sixth"), { Does(EDoes::Filings, -30), Does(EDoes::Tonic, 1) });
		Story(Out, TEXT("Paint"), 1, {}, LOCTEXT("Story_Paint", "Somebody has painted a door on the side of the raft, at the waterline. It is a very good door. It has a handle. Nobody admits to it."));
		Reply(Out, LOCTEXT("Story_Paint_0", "Knock, to be polite"), { Does(EDoes::Filings, 50) });
		Reply(Out, LOCTEXT("Story_Paint_1", "Paint it over"), { Does(EDoes::Part, 5) });
		Story(Out, TEXT("Stove"), 1, {}, LOCTEXT("Story_Stove", "The stove went out in the night, and in the morning a small thing with too many legs was asleep in the ash. It has woken up. It is not angry. It is only warm."));
		Reply(Out, LOCTEXT("Story_Stove_0", "Let it stay by the stove"), { Does(EDoes::Tonic, 1) });
		Reply(Out, LOCTEXT("Story_Stove_1", "Carry it back down"), { Does(EDoes::FoePart, 5) });
		Story(Out, TEXT("Tide"), 3, {}, LOCTEXT("Story_Tide", "The water went down by a man's height, and there was a stair. Eleven steps, clean, with a lamp on the last one. Then the water came back. Pell drew it from memory."));
		Reply(Out, LOCTEXT("Story_Tide_0", "Buy Pell more paper"), { Does(EDoes::Filings, -40), Does(EDoes::Lens, 1) });
		Reply(Out, LOCTEXT("Story_Tide_1", "Dive for the lamp"), { Does(EDoes::Part, 6) });
		Story(Out, TEXT("Debt"), 2, {}, LOCTEXT("Story_Debt", "A man with wet boots stands on the deck. He says that you owe his master for a door. You do not remember a door. He has a drawing of it. It is broken in your handwriting."));
		Reply(Out, LOCTEXT("Story_Debt_0", "Pay for the door"), { Does(EDoes::Filings, -70), Does(EDoes::LikeAll, 1) });
		Reply(Out, LOCTEXT("Story_Debt_1", "Send him home"), { Does(EDoes::Filings, 0), Does(EDoes::Part, 4), Does(EDoes::HurtAll, 1) });
		Story(Out, TEXT("Seeds"), 1, {}, LOCTEXT("Story_Seeds", "The wind has brought seeds, blue ones, all over the deck. The cats sneeze. Orla says that they come up by themselves if one is kind, or that one can sell them if one is not."));
		Reply(Out, LOCTEXT("Story_Seeds_0", "Plant them by the rail"), { Does(EDoes::Tonic, 1) });
		Reply(Out, LOCTEXT("Story_Seeds_1", "Sweep them up and sell them"), { Does(EDoes::Filings, 60) });
		Story(Out, TEXT("Portrait"), 4, {}, LOCTEXT("Story_Portrait", "A painter wants to paint you. He asks you to look brave. Then he asks you to look less like that. It takes all afternoon, and the others watch and give advice."));
		Reply(Out, LOCTEXT("Story_Portrait_0", "Buy the picture"), { Does(EDoes::Filings, -50), Does(EDoes::LikeAll, 1) });
		Reply(Out, LOCTEXT("Story_Portrait_1", "Let him sell it"), { Does(EDoes::Filings, 80) });
		Story(Out, TEXT("Twine"), 3, {}, LOCTEXT("Story_Twine", "All the knots on the raft have been undone, and tied again, better. Orla does not like it. She has tried each of them. She will not say what she does not like about it."));
		Reply(Out, LOCTEXT("Story_Twine_0", "Leave the knots"), { Does(EDoes::Part, 5) });
		Reply(Out, LOCTEXT("Story_Twine_1", "Tie them again the old way"), { Does(EDoes::LikeAll, 1) });
		Story(Out, TEXT("Quiet"), 5, {}, LOCTEXT("Story_Quiet", "Nothing happened. All of them have thought about it, and nothing happened at all. Somebody baked, to mark the day."));
		Reply(Out, LOCTEXT("Story_Quiet_0", "Have a piece"), { Does(EDoes::Tonic, 1) });
		Story(Out, TEXT("Whistle"), 1, { TEXT("Dov") }, LOCTEXT("Story_Whistle", "Somebody whistled. Dov has not worked since. He sits by the plank and speaks to it. He says that it will take a week, or an apology, and that the apology has to be carved."));
		Reply(Out, LOCTEXT("Story_Whistle_0", "Carve the apology"), { Does(EDoes::Part, -4), Does(EDoes::Like, 1, TEXT("Dov")) });
		Reply(Out, LOCTEXT("Story_Whistle_1", "Say that it is only a plank"), { Does(EDoes::Filings, 40), Does(EDoes::Hurt, 1, TEXT("Dov")) });
		Story(Out, TEXT("Noon"), 1, { TEXT("Corrin") }, LOCTEXT("Story_Noon", "The bang at noon came at four in the morning. The gulls have gone. So has the washing. Corrin says it was the damp. He is very sorry, and he would like to do it again."));
		Reply(Out, LOCTEXT("Story_Noon_0", "Give him a shed of his own"), { Does(EDoes::Filings, -60), Does(EDoes::Like, 1, TEXT("Corrin")) });
		Reply(Out, LOCTEXT("Story_Noon_1", "Take the kegs away for a while"), { Does(EDoes::Part, 6), Does(EDoes::Hurt, 1, TEXT("Corrin")) });
		Story(Out, TEXT("Verdict"), 1, { TEXT("Bettany") }, LOCTEXT("Story_Verdict", "Bettany has held court over the last piece of cake. It took four hours. There were witnesses. She finds that it is yours, and that you ought to be ashamed of it."));
		Reply(Out, LOCTEXT("Story_Verdict_0", "Share it with everybody"), { Does(EDoes::LikeAll, 1) });
		Reply(Out, LOCTEXT("Story_Verdict_1", "Eat it before the court"), { Does(EDoes::Tonic, 1), Does(EDoes::Hurt, 1, TEXT("Bettany")) });
		Story(Out, TEXT("Piano"), 1, { TEXT("Dunns") }, LOCTEXT("Story_Piano", "The twins have carried a piano up. They were asked to carry down a table. The piano is under the stars now, and it is not in tune, and they are so proud that nobody has the heart."));
		Reply(Out, LOCTEXT("Story_Piano_0", "Keep the piano"), { Does(EDoes::Filings, -40), Does(EDoes::Like, 1, TEXT("Dunns")) });
		Reply(Out, LOCTEXT("Story_Piano_1", "Have them carry it down again"), { Does(EDoes::Part, 5), Does(EDoes::Hurt, 1, TEXT("Dunns")) });
		Story(Out, TEXT("Parade"), 1, { TEXT("Weir") }, LOCTEXT("Story_Parade", "The captain has held a parade. Everybody had to stand in line, and be told that they stood badly, and then he gave each of them a button from his coat. He has none left. The coat hangs open."));
		Reply(Out, LOCTEXT("Story_Parade_0", "Have new buttons made"), { Does(EDoes::Filings, -50), Does(EDoes::Like, 1, TEXT("Weir")) });
		Reply(Out, LOCTEXT("Story_Parade_1", "Salute, and keep yours"), { Does(EDoes::Tonic, 1) });
		Story(Out, TEXT("Encore"), 1, { TEXT("Ebba") }, LOCTEXT("Story_Encore", "Three from the Choir stood in a boat at the edge of the light and sang for Ebba to come home. She stood at the rail the whole night. She sang back one note. They left."));
		Reply(Out, LOCTEXT("Story_Encore_0", "Sit with her until morning"), { Does(EDoes::Like, 1, TEXT("Ebba")) });
		Reply(Out, LOCTEXT("Story_Encore_1", "Row out and take their boat"), { Does(EDoes::FoePart, 7), Does(EDoes::Hurt, 1, TEXT("Ebba")) });
		Story(Out, TEXT("Stamp"), 1, { TEXT("Nineteen") }, LOCTEXT("Story_Stamp", "The clerk has stamped everything. The cups, the mast, Tobit. He says that it is now all in order, and he looks at you as if he were waiting for something."));
		Reply(Out, LOCTEXT("Story_Stamp_0", "Ask him to stamp you, too"), { Does(EDoes::Like, 1, TEXT("Nineteen")) });
		Reply(Out, LOCTEXT("Story_Stamp_1", "Wash it off, all of it"), { Does(EDoes::Part, 4), Does(EDoes::Hurt, 1, TEXT("Nineteen")) });
		Story(Out, TEXT("Forgery"), 1, { TEXT("Mirelle") }, LOCTEXT("Story_Forgery", "Mirelle has looked at the picture over the table and says that it is false. The painter is false, the sea in it is false. The frame, she says, is worth more than the raft."));
		Reply(Out, LOCTEXT("Story_Forgery_0", "Sell the frame"), { Does(EDoes::Filings, 90) });
		Reply(Out, LOCTEXT("Story_Forgery_1", "Keep all of it, for the sea"), { Does(EDoes::Like, 1, TEXT("Mirelle")), Does(EDoes::LikeAll, 1) });
		Story(Out, TEXT("Whale"), 1, { TEXT("Tam") }, LOCTEXT("Story_Whale", "Tam says that he had a whale in the net. Nobody believes him. He has a hole in the net, as big as a whale, and he has been showing it to people since breakfast."));
		Reply(Out, LOCTEXT("Story_Whale_0", "Believe him"), { Does(EDoes::Like, 1, TEXT("Tam")) });
		Reply(Out, LOCTEXT("Story_Whale_1", "Ask to see the whale"), { Does(EDoes::FoePart, 4), Does(EDoes::Hurt, 1, TEXT("Tam")) });
		Story(Out, TEXT("Anchor"), 1, { TEXT("Grist") }, LOCTEXT("Story_Anchor", "Grist went down to look at the anchor and came up with another one. It is older and it is not ours. He says that something is still tied to it. He would like to know if he should pull."));
		Reply(Out, LOCTEXT("Story_Anchor_0", "Pull"), { Does(EDoes::FoePart, 6), Does(EDoes::Like, 1, TEXT("Grist")) });
		Reply(Out, LOCTEXT("Story_Anchor_1", "Cut it loose"), { Does(EDoes::Tonic, 1) });
		Story(Out, TEXT("Match"), 1, { TEXT("Bo") }, LOCTEXT("Story_Match", "A man from the next raft has come to fight Bo. He is half his size and twice as angry. Bo asks you, very quietly, whether he may lose."));
		Reply(Out, LOCTEXT("Story_Match_0", "Let him lose"), { Does(EDoes::Like, 1, TEXT("Bo")) });
		Reply(Out, LOCTEXT("Story_Match_1", "Bet on him, and tell him so"), { Does(EDoes::Filings, 100), Does(EDoes::Hurt, 1, TEXT("Bo")) });
		Story(Out, TEXT("Rail"), 1, { TEXT("Lune") }, LOCTEXT("Story_Rail", "Lune walked over the rail last night, and went on for a while. The water held. When she woke she was thirty steps out, and very surprised, and Tobit had to fetch her in the boat."));
		Reply(Out, LOCTEXT("Story_Rail_0", "Tie a bell to her sleeve"), { Does(EDoes::Filings, -30), Does(EDoes::Like, 1, TEXT("Lune")) });
		Reply(Out, LOCTEXT("Story_Rail_1", "Ask her what she saw"), { Does(EDoes::Lens, 1) });
		Story(Out, TEXT("Kitten"), 1, { TEXT("Quince") }, LOCTEXT("Story_Kitten", "There is one more cat. Quince says that there is not. She says it with her coat buttoned up to the chin, and the coat is purring."));
		Reply(Out, LOCTEXT("Story_Kitten_0", "Count the cats again, wrongly"), { Does(EDoes::Like, 1, TEXT("Quince")) });
		Reply(Out, LOCTEXT("Story_Kitten_1", "Ask her to open the coat"), { Does(EDoes::Tonic, 1), Does(EDoes::Hurt, 1, TEXT("Quince")) });
		Story(Out, TEXT("Fever"), 1, { TEXT("Pallas") }, LOCTEXT("Story_Fever", "Everybody has a cold. The doctor is as happy as anybody has ever seen her. She has made a list. You are on it, and you are not even ill."));
		Reply(Out, LOCTEXT("Story_Fever_0", "Take the medicine"), { Does(EDoes::Tonic, 1), Does(EDoes::Like, 1, TEXT("Pallas")) });
		Reply(Out, LOCTEXT("Story_Fever_1", "Say that you are never ill"), { Does(EDoes::Part, 4), Does(EDoes::Hurt, 1, TEXT("Pallas")) });
		Story(Out, TEXT("Ledger"), 1, { TEXT("Sark") }, LOCTEXT("Story_Ledger", "Somebody has read in the widow's little book. She knows, because the hair that she lays in it is gone. She is not angry. She has only asked everybody at table how they slept."));
		Reply(Out, LOCTEXT("Story_Ledger_0", "Say that it was you"), { Does(EDoes::Like, 1, TEXT("Sark")), Does(EDoes::HurtAll, 1) });
		Reply(Out, LOCTEXT("Story_Ledger_1", "Say that you slept well"), { Does(EDoes::Filings, 60) });
		Story(Out, TEXT("Cast"), 1, { TEXT("Jory") }, LOCTEXT("Story_Cast", "Jory has cast a bell and it has no sound. He strikes it, it shakes, and one hears nothing. But all the glasses in the house are full of small waves. He thinks that it is his best."));
		Reply(Out, LOCTEXT("Story_Cast_0", "Hang it next to the old one"), { Does(EDoes::Part, -4), Does(EDoes::Like, 1, TEXT("Jory")) });
		Reply(Out, LOCTEXT("Story_Cast_1", "Melt it down"), { Does(EDoes::Part, 8), Does(EDoes::Hurt, 1, TEXT("Jory")) });
		Story(Out, TEXT("Plate"), 1, { TEXT("Nim") }, LOCTEXT("Story_Plate", "You found a drawing on your bed. All of us are on it, around the fire, very small. You counted. There is one too many. Then you saw who had drawn it, and counted again. There is not."));
		Reply(Out, LOCTEXT("Story_Plate_0", "Hang it where all can see it"), { Does(EDoes::Like, 1, TEXT("Nim")), Does(EDoes::LikeAll, 1) });
		Story(Out, TEXT("Deserters"), 1, { TEXT("Osk") }, LOCTEXT("Story_Deserters", "Two young bailiffs stand on the deck in their stockings. They have heard that there is a man here who simply went away. They would like to know how it is done. Osk looks at you."));
		Reply(Out, LOCTEXT("Story_Deserters_0", "Give them bread and a boat"), { Does(EDoes::Filings, -60), Does(EDoes::Like, 1, TEXT("Osk")) });
		Reply(Out, LOCTEXT("Story_Deserters_1", "Send them back before they are missed"), { Does(EDoes::Part, 6), Does(EDoes::Hurt, 1, TEXT("Osk")) });
		Story(Out, TEXT("Window"), 1, { TEXT("Thessa") }, LOCTEXT("Story_Window", "A boat found us in the fog by Thessa's lamp. There were nine people in it, and they stayed for supper. When they had gone, there was another lamp in the window, next to hers. It is lit."));
		Reply(Out, LOCTEXT("Story_Window_0", "Trim it as she shows you"), { Does(EDoes::Like, 1, TEXT("Thessa")), Does(EDoes::Tonic, 1) });
		Reply(Out, LOCTEXT("Story_Window_1", "Ask what the glass is worth"), { Does(EDoes::Filings, 70), Does(EDoes::Hurt, 1, TEXT("Thessa")) });
		Story(Out, TEXT("Compass"), 2, { TEXT("Perrin") }, LOCTEXT("Story_Compass", "Orla's compass is gone. It is in Perrin's bag. Perrin's own map is gone. It is in Orla's drawer. They have both come to you, one after the other, and both of them whispered."));
		Reply(Out, LOCTEXT("Story_Compass_0", "Give each of them their own back"), { Does(EDoes::LikeAll, 1) });
		Reply(Out, LOCTEXT("Story_Compass_1", "Buy the map and say nothing"), { Does(EDoes::Filings, -50), Does(EDoes::Lens, 1), Does(EDoes::Like, 1, TEXT("Perrin")) });
		Story(Out, TEXT("Breastplate"), 1, { TEXT("Una") }, LOCTEXT("Story_Breastplate", "Una and Bram do not speak. It is about a hammer. They tell you so in turns, across the bench, while the other one stands there. Both are hammering, and it does sound quite good."));
		Reply(Out, LOCTEXT("Story_Breastplate_0", "Buy a second hammer"), { Does(EDoes::Filings, -50), Does(EDoes::Like, 1, TEXT("Una")) });
		Reply(Out, LOCTEXT("Story_Breastplate_1", "Ask them to go on, for the music"), { Does(EDoes::Tonic, 1) });
		Story(Out, TEXT("Seat"), 1, { TEXT("Passenger") }, LOCTEXT("Story_Seat", "The Passenger has sat in your chair. You are sure of that, because it is warm. You were gone for a whole descent. The Passenger says that it has only just got up."));
		Reply(Out, LOCTEXT("Story_Seat_0", "Sit down"), { Does(EDoes::Tonic, 1), Does(EDoes::Like, 1, TEXT("Passenger")) });
		Reply(Out, LOCTEXT("Story_Seat_1", "Take another chair"), { Does(EDoes::Lens, 1) });
		return Out;
	}();
	return All;
}

const TArray<GloamCabin::FThing>& GloamCabin::Things()
{
	using namespace GloamHomeRowsLocal;
	static const TArray<FThing> Rows = []
	{
		TArray<FThing> Out;
		Thing(Out, TEXT("MapTable"), LOCTEXT("Thing_MapTable", "Map table"), TEXT("SM_Cabin_MapTable"), TEXT("SM_Harbour_ChartTable"), LOCTEXT("Asks_MapTable", "One room of the next descent will be what you draw here"));
		Choice(Out, TEXT("A"), LOCTEXT("Pick_MapTable_A", "the first drawing"));
		Choice(Out, TEXT("B"), LOCTEXT("Pick_MapTable_B", "the second drawing"));
		Choice(Out, TEXT("C"), LOCTEXT("Pick_MapTable_C", "the third drawing"));
		Thing(Out, TEXT("Aquarium"), LOCTEXT("Thing_Aquarium", "Aquarium"), TEXT("SM_Cabin_Aquarium"), TEXT("SM_Harbour_AirBell"), LOCTEXT("Asks_Aquarium", "One fish may go as bait. A marked beast comes to it"));
		Choice(Out, TEXT("Two"), LOCTEXT("Pick_Aquarium_Two", "bait for the second floor"));
		Choice(Out, TEXT("Three"), LOCTEXT("Pick_Aquarium_Three", "bait for the third floor"));
		Choice(Out, TEXT("Four"), LOCTEXT("Pick_Aquarium_Four", "bait for the fourth floor"));
		Thing(Out, TEXT("Radio"), LOCTEXT("Thing_Radio", "Old radio"), TEXT("SM_Cabin_Radio"), TEXT("SM_TinkersBench"), LOCTEXT("Asks_Radio", "It catches a voice from one floor, long before you are there"));
		Choice(Out, TEXT("Two"), LOCTEXT("Pick_Radio_Two", "listen to the second floor"));
		Choice(Out, TEXT("Three"), LOCTEXT("Pick_Radio_Three", "listen to the third floor"));
		Choice(Out, TEXT("Four"), LOCTEXT("Pick_Radio_Four", "listen to the fourth floor"));
		Thing(Out, TEXT("TackleBox"), LOCTEXT("Thing_TackleBox", "Tackle box"), TEXT("SM_Cabin_TackleBox"), TEXT("SM_SpecimenCrate"), LOCTEXT("Asks_TackleBox", "The next six finds of one kind of material count double"));
		Choice(Out, TEXT("Region"), LOCTEXT("Pick_TackleBox_Region", "what lies about in the region"));
		Choice(Out, TEXT("Foe"), LOCTEXT("Pick_TackleBox_Foe", "what foes leave behind"));
		Thing(Out, TEXT("MedicineShelf"), LOCTEXT("Thing_MedicineShelf", "Medicine shelf"), TEXT("SM_Cabin_MedicineShelf"), TEXT("SM_Moor_LensBench"), LOCTEXT("Asks_MedicineShelf", "One bottle comes along for the first floor"));
		Choice(Out, TEXT("Tonic"), LOCTEXT("Pick_MedicineShelf_Tonic", "one tonic more than fits"));
		Choice(Out, TEXT("Ward"), LOCTEXT("Pick_MedicineShelf_Ward", "a ward of a third of your health"));
		Choice(Out, TEXT("Fresh"), LOCTEXT("Pick_MedicineShelf_Fresh", "a full gauge and a tonic"));
		Thing(Out, TEXT("Whetstone"), LOCTEXT("Thing_Whetstone", "Whetstone"), TEXT("SM_Cabin_Whetstone"), TEXT("SM_TinkersBench"), LOCTEXT("Asks_Whetstone", "Your edge holds for one floor. Give it one kind of bite"));
		Choice(Out, TEXT("Ember"), LOCTEXT("Pick_Whetstone_Ember", "12% ember for the first floor"));
		Choice(Out, TEXT("Brine"), LOCTEXT("Pick_Whetstone_Brine", "12% brine for the first floor"));
		Choice(Out, TEXT("Volt"), LOCTEXT("Pick_Whetstone_Volt", "12% volt for the first floor"));
		Choice(Out, TEXT("Force"), LOCTEXT("Pick_Whetstone_Force", "12% force for the first floor"));
		Thing(Out, TEXT("LetterDesk"), LOCTEXT("Thing_LetterDesk", "Letter desk"), TEXT("SM_Cabin_LetterDesk"), TEXT("SM_Harbour_ChartTable"), LOCTEXT("Asks_LetterDesk", "One kind word to somebody of the house. It counts when they next make up their minds"));
		Choice(Out, TEXT("First"), LOCTEXT("Pick_LetterDesk_First", "to whoever is coldest"));
		Choice(Out, TEXT("Last"), LOCTEXT("Pick_LetterDesk_Last", "to whoever is fondest"));
		Thing(Out, TEXT("Hourglass"), LOCTEXT("Thing_Hourglass", "Hourglass"), TEXT("SM_Cabin_Hourglass"), TEXT("SM_Harbour_Pot_Tall"), LOCTEXT("Asks_Hourglass", "On one floor the foes sleep deeper: you come a quarter nearer"));
		Choice(Out, TEXT("One"), LOCTEXT("Pick_Hourglass_One", "on the first floor"));
		Choice(Out, TEXT("Two"), LOCTEXT("Pick_Hourglass_Two", "on the second floor"));
		Choice(Out, TEXT("Three"), LOCTEXT("Pick_Hourglass_Three", "on the third floor"));
		Choice(Out, TEXT("Four"), LOCTEXT("Pick_Hourglass_Four", "on the fourth floor"));
		Thing(Out, TEXT("BirdCage"), LOCTEXT("Thing_BirdCage", "Bird cage"), TEXT("SM_Cabin_BirdCage"), TEXT("SM_Harbour_GullRoost"), LOCTEXT("Asks_BirdCage", "One bird flies ahead. It sits down where something is, on the first two floors"));
		Choice(Out, TEXT("Hatch"), LOCTEXT("Pick_BirdCage_Hatch", "by the way down"));
		Choice(Out, TEXT("Shrine"), LOCTEXT("Pick_BirdCage_Shrine", "by the shrine"));
		Choice(Out, TEXT("Chests"), LOCTEXT("Pick_BirdCage_Chests", "by the chests"));
		Thing(Out, TEXT("Strongbox"), LOCTEXT("Thing_Strongbox", "Strongbox"), TEXT("SM_Cabin_Strongbox"), TEXT("SM_SealedCabinet"), LOCTEXT("Asks_Strongbox", "Leave some filings here. A sixth more lies there after the boss"));
		Choice(Out, TEXT("Some"), LOCTEXT("Pick_Strongbox_Some", "a tenth of your filings"));
		Choice(Out, TEXT("Half"), LOCTEXT("Pick_Strongbox_Half", "half of your filings"));
		return Out;
	}();
	return Rows;
}

#undef LOCTEXT_NAMESPACE
