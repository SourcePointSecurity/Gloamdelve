// The words of the 25 errands, in the voices of the five. Only the table; the rules are in GloamErrands.cpp.
#include "Rules/GloamErrands.h"

#define LOCTEXT_NAMESPACE "GloamErrands"

namespace GloamErrandTexts
{
	struct FWay
	{
		FText Pick;
		FText Gives;
		FText Thanks;
		FText After;
	};

	void Put(TArray<GloamErrands::FErrand>& Out, EGloamFolk Who, int32 Number, int32 Need, bool bBring,
		const FText& Name, const FText& Story, const FText& Task, const FText& Back, const FWay& First, const FWay& Second)
	{
		GloamErrands::FErrand& One = Out.AddDefaulted_GetRef();
		One.Id = GloamErrands::IdOf(Who, Number);
		One.Who = Who;
		One.Number = Number;
		One.Need = Need;
		One.bBring = bBring;
		One.Name = Name;
		One.Story = Story;
		One.Task = Task;
		One.Back = Back;
		const FWay* const Ways[2] = { &First, &Second };
		for (int32 Index = 0; Index < 2; ++Index)
		{
			One.Pick[Index] = Ways[Index]->Pick;
			One.Gives[Index] = Ways[Index]->Gives;
			One.Thanks[Index] = Ways[Index]->Thanks;
			One.After[Index] = Ways[Index]->After;
		}
	}

	// Exact, and a little proud of it.
	void Orla(TArray<GloamErrands::FErrand>& Out)
	{
		constexpr EGloamFolk Who = EGloamFolk::Orla;
		Put(Out, Who, 1, 1, false,
			LOCTEXT("O1Name", "The Missing Sheet"),
			LOCTEXT("O1Story", "My atlas goes from sheet eleven to sheet thirteen. I did not miscount. Somebody tore twelve out and took it below, and people who steal charts hide them behind walls. Look there."),
			LOCTEXT("O1Task", "Find a torn chart in a secret room"),
			LOCTEXT("O1Back", "That is my hand, and my coffee. Sheet twelve. It shows what lies behind the walls. Now I have to decide what it is for, and I would rather you did."),
			{ LOCTEXT("O1PickA", "Keep it whole"), LOCTEXT("O1GivesA", "Your map shows the secret rooms on the first floor of each stretch."),
				LOCTEXT("O1ThanksA", "Whole, then. I will put it back between eleven and thirteen, where it always was."),
				LOCTEXT("O1AfterA", "Sheet twelve is back. The first floor after every boss has no secrets from you now. Try to look surprised.") },
			{ LOCTEXT("O1PickB", "Cut it up for her maps"), LOCTEXT("O1GivesB", "The hatch of each third floor is on your map from the start."),
				LOCTEXT("O1ThanksB", "Scissors, then. It hurt less than I had calculated."),
				LOCTEXT("O1AfterB", "I glued a piece of sheet twelve to every third floor. You will know the hatch before you know the room.") });
		Put(Out, Who, 2, 3, false,
			LOCTEXT("O2Name", "Wrong Depths"),
			LOCTEXT("O2Story", "Tobit says my depths are wrong. He measured with a rope and his own knees. I need three readings from three floors, each at the highest place. I have sent marks ahead. Stand still on them until the needle does."),
			LOCTEXT("O2Task", "Stand on Orla's mark at the highest place of three floors"),
			LOCTEXT("O2Back", "Three readings. Two agree with me and one agrees with Tobit, which proves nothing about either. We need one set of numbers. Whose?"),
			{ LOCTEXT("O2PickA", "Trust her numbers"), LOCTEXT("O2GivesA", "Changing roads at a crossing costs only half of the reward at the end."),
				LOCTEXT("O2ThanksA", "Thank you. I will tell him gently. Twice."),
				LOCTEXT("O2AfterA", "With the right depths a crossing is no loss, only a correction. You keep half of what the road owed you.") },
			{ LOCTEXT("O2PickB", "Trust Tobit's numbers"), LOCTEXT("O2GivesB", "A crossing is offered at the second and the third floor of a stretch."),
				LOCTEXT("O2ThanksB", "His? Hm. The knees, then. I will write them down in my own hand, so that they are at least legible."),
				LOCTEXT("O2AfterB", "Tobit's numbers found a crossing one floor higher. I have congratulated him. It was short.") });
		Put(Out, Who, 3, 1, false,
			LOCTEXT("O3Name", "A Road Nobody Walked"),
			LOCTEXT("O3Story", "There is a road on the chart that everybody admires and nobody finishes. Rich, gilded, and it ends in the middle of a sentence. I cannot draw a road that has no end. Walk one. Then tell me."),
			LOCTEXT("O3Task", "Finish one Gilded Road, down to its boss"),
			LOCTEXT("O3Back", "So it does have an end. You smell of gold and bad luck. A finished road needs a name on the chart, or a reason to have none."),
			{ LOCTEXT("O3PickA", "Name it after you"), LOCTEXT("O3GivesA", "Gilded Roads give 10% more Luck."),
				LOCTEXT("O3ThanksA", "It is in ink now. You may not move away."),
				LOCTEXT("O3AfterA", "Your road is well thought of. Things lie about on it that used to be shy.") },
			{ LOCTEXT("O3PickB", "Leave it nameless"), LOCTEXT("O3GivesB", "The first floor of a Gilded Road has no omen of the road."),
				LOCTEXT("O3ThanksB", "No name. Then the omens will not know what to call out. Clever, if you meant it."),
				LOCTEXT("O3AfterB", "What has no name is hard to curse. The first floor of that road is quiet now.") });
		Put(Out, Who, 4, 1, false,
			LOCTEXT("O4Name", "The Drowned Surveyor"),
			LOCTEXT("O4Story", "My teacher went down with a good lamp and a bad opinion of my handwriting. She was measuring the Archive, or something below floor twenty-five. She did not come back. The lamp would. It was very well made."),
			LOCTEXT("O4Task", "Find the surveyor's lamp in the Ink Archive or on any floor from 26"),
			LOCTEXT("O4Back", "Yes. That is hers. She scratched the depth into the handle every evening. The last one is only half a number. Give me a moment. Then we will find it something to do."),
			{ LOCTEXT("O4PickA", "Give her the lamp"), LOCTEXT("O4GivesA", "The room you arrive in is lit, and it is on your map at once."),
				LOCTEXT("O4ThanksA", "I will send its light ahead of you. She always went ahead. It annoyed me for years."),
				LOCTEXT("O4AfterA", "The lamp knows where you will be standing. I have stopped asking how. She would have measured it.") },
			{ LOCTEXT("O4PickB", "Light it at the harbor"), LOCTEXT("O4GivesB", "8% more experience on the first floor after you leave the Mooring."),
				LOCTEXT("O4ThanksB", "Up there, then, where everybody who leaves can see it. She taught people by standing where they could see her."),
				LOCTEXT("O4AfterB", "You learn more on the first floor when that lamp is behind you. So did I.") });
		Put(Out, Who, 5, 7, true,
			LOCTEXT("O5Name", "Blank Paper"),
			LOCTEXT("O5Story", "The last pages of the atlas are blank, and it is not modesty. Bring me something from every region: brass, kelp, slag, glass, silver, vellum, frost. I draw better when I can hold the place in my hand."),
			LOCTEXT("O5Task", "Bring one part of each of the seven regions"),
			LOCTEXT("O5Back", "All seven, on one table. It has never been this untidy. Now one of us has to hold the pen."),
			{ LOCTEXT("O5PickA", "She draws what is below"), LOCTEXT("O5GivesA", "The chart also shows the roads of the stretch after next."),
				LOCTEXT("O5ThanksA", "Good. Sit down. This will take all night, and you will be in the light."),
				LOCTEXT("O5AfterA", "The roads of the stretch after this one are drawn already. Do not tell the floors.") },
			{ LOCTEXT("O5PickB", "You draw it"), LOCTEXT("O5GivesB", "Once a stretch you may ask for other roads on the chart."),
				LOCTEXT("O5ThanksB", "You? Your hand shakes. No. Give it here. No, keep it. That line is rather good."),
				LOCTEXT("O5AfterB", "Your pages are wrong in an interesting way. If you do not like the roads, draw others. Once. I have a rule about it.") });
	}

	// Practical. Talks to metal.
	void Bram(TArray<GloamErrands::FErrand>& Out)
	{
		constexpr EGloamFolk Who = EGloamFolk::Bram;
		Put(Out, Who, 1, 10, true,
			LOCTEXT("B1Name", "Cold Forge"),
			LOCTEXT("B1Story", "Hear that? No. That is the trouble. The forge went out in the night and she will not take wood. She wants boiler slag. If you are still up in the halls, hall brass will do. Ten pieces. She counts."),
			LOCTEXT("B1Task", "Bring 10 Boiler Slag, or 10 Hall Brass if you take this before floor 11"),
			LOCTEXT("B1Back", "Listen to her. She is purring. I can keep her hot, or I can keep her slow. Not both. She is a forge, not a politician."),
			{ LOCTEXT("B1PickA", "A hot fire"), LOCTEXT("B1GivesA", "Raising an item costs 15% less."),
				LOCTEXT("B1ThanksA", "Hot. Stand back. Further. That was your eyebrow."),
				LOCTEXT("B1AfterA", "She runs hot since you fed her. Lifting an old piece takes half the hammering. Nearly half.") },
			{ LOCTEXT("B1PickB", "A slow fire"), LOCTEXT("B1GivesB", "Rolling one line again costs 15% less."),
				LOCTEXT("B1ThanksB", "Slow. Good. The metal gets time to think about what it wants to be."),
				LOCTEXT("B1AfterB", "Slow fire, patient metal. It minds a second try much less now.") });
		Put(Out, Who, 2, 1, false,
			LOCTEXT("B2Name", "His Father's Hammer"),
			LOCTEXT("B2Story", "My father had a hammer. It was better at this than either of us. Something big down there carries it now and hits people with the wrong side. I do not want revenge. I want the hammer."),
			LOCTEXT("B2Task", "Fell the champion that carries the hammer"),
			LOCTEXT("B2Back", "Hello, old girl. Look at that face, they used her on stone. She could work again. Or she could rest. I have asked her and she says it is up to you."),
			{ LOCTEXT("B2PickA", "He uses it"), LOCTEXT("B2GivesA", "One in four things made at the bench has one line more."),
				LOCTEXT("B2ThanksA", "Then let us see what she remembers."),
				LOCTEXT("B2AfterA", "Sometimes the hammer puts in one blow that I did not ask for. I leave those in.") },
			{ LOCTEXT("B2PickB", "It hangs on the wall"), LOCTEXT("B2GivesB", "Salvage gives 15% more filings."),
				LOCTEXT("B2ThanksB", "Up there, over the scrap. She always hated waste. She can keep an eye on me."),
				LOCTEXT("B2AfterB", "I sweep the floor twice since she hangs there. You would not believe what we used to throw away.") });
		Put(Out, Who, 3, 1, false,
			LOCTEXT("B3Name", "The Order from Below"),
			LOCTEXT("B3Story", "Somebody below is ordering doors. Good ones. I know because half of my rivets are in them. The Shield Bailiffs carry them about, and a bailiff never moves without paper. Turn out a pocket for me."),
			LOCTEXT("B3Task", "Find the bill in the pocket of a Shield Bailiff"),
			LOCTEXT("B3Back", "Forty doors, no address, signed with a wet thumb. They want them from me. They would even pay. I can take the order, or I can take the hint."),
			{ LOCTEXT("B3PickA", "Fulfill it"), LOCTEXT("B3GivesA", "The next Shield Bailiff you fell drops his door: an off-hand for every class."),
				LOCTEXT("B3ThanksA", "Forty doors. I will make the hinges weak on one side. Ask the next bailiff to lend you his."),
				LOCTEXT("B3AfterA", "Thirty-nine doors delivered. One is yours. I have told them it is on its way.") },
			{ LOCTEXT("B3PickB", "Refuse it"), LOCTEXT("B3GivesB", "Bram sells shutter armor: you take 10% less from shots while you wear a piece."),
				LOCTEXT("B3ThanksB", "No doors for them. I will hammer the plates into something you can wear instead. Let them shoot at that."),
				LOCTEXT("B3AfterB", "Shutter plate. It was going to be a door. It still stops things, it only does it more personally.") });
		Put(Out, Who, 4, 12, false,
			LOCTEXT("B4Name", "Bad Iron"),
			LOCTEXT("B4Story", "I sold a dozen barrels last winter and the iron was bad. I knew it by spring. They will split one day beside somebody decent. Split them first. Beside somebody who is not."),
			LOCTEXT("B4Task", "Break 12 oil or roll barrels so that they strike foes"),
			LOCTEXT("B4Back", "All twelve? I heard some of them from up here. That leaves the question of who I tell. A smith who admits bad iron is either honest or hungry."),
			{ LOCTEXT("B4PickA", "Tell the buyers"), LOCTEXT("B4GivesA", "Marrow's prices fall by 5%."),
				LOCTEXT("B4ThanksA", "Everybody, then. Marrow will have to drop his prices before noon. He bought six."),
				LOCTEXT("B4AfterA", "I told them all. Nobody shouted. One of them brought soup. Marrow's prices are still down.") },
			{ LOCTEXT("B4PickB", "Tell only Bram"), LOCTEXT("B4GivesB", "Improving an item costs one part less of each kind."),
				LOCTEXT("B4ThanksB", "Between us and the forge. Then I will make it good where I can: on your own things."),
				LOCTEXT("B4AfterB", "I use one part less than I used to. The good iron goes in first now. I check it twice.") });
		Put(Out, Who, 5, 1, true,
			LOCTEXT("B5Name", "One Good Piece"),
			LOCTEXT("B5Story", "Everybody brings me things that are nearly finished. Just once I want to hold one that is. Take something as far as it goes, five times under the hammer, and bring it here. I will not melt it. I promise the metal, not you."),
			LOCTEXT("B5Task", "Bring an item improved to step 5 in your pack"),
			LOCTEXT("B5Back", "Quiet, please. There. Do you see it? No, you were not looking at the edge. That is as good as I can do, and you did half. What becomes of it?"),
			{ LOCTEXT("B5PickA", "He signs it"), LOCTEXT("B5GivesA", "That one item stays yours: it can never be salvaged, sold or dropped, and bears his mark."),
				LOCTEXT("B5ThanksA", "There. My name, very small. Nobody melts a thing with a name on it. Not even me."),
				LOCTEXT("B5AfterA", "Do you still have the signed one? Good. Do not tell me if it has a scratch. I felt it.") },
			{ LOCTEXT("B5PickB", "He copies it"), LOCTEXT("B5GivesB", "A second one, Gilded and at step 4, goes into your pack. The chest can hand it to another hero."),
				LOCTEXT("B5ThanksB", "A twin. Not quite as proud, but it will learn. Put it in the chest for one of the others."),
				LOCTEXT("B5AfterB", "Two of them now. The copy asked about its sister. I said she is out. Working.") });
	}

	// Quiet. Sees everything twice.
	void Pell(TArray<GloamErrands::FErrand>& Out)
	{
		constexpr EGloamFolk Who = EGloamFolk::Pell;
		Put(Out, Who, 1, 30, false,
			LOCTEXT("P1Name", "Dust in the Glass"),
			LOCTEXT("P1Story", "There is dust in my glass and it is not dust. When brine meets volt, or ember meets brine, something is left over. It is very fine, and it is what lenses dream of. Make it happen thirty times. It will be in your clothes."),
			LOCTEXT("P1Task", "Set off 30 reactions between elements"),
			LOCTEXT("P1Back", "Stand on the paper, please. Now shake. Thank you. This much. I can pour it into clear glass or into colored glass. It is the same dust. It will not be the same after."),
			{ LOCTEXT("P1PickA", "Clear glass"), LOCTEXT("P1GivesA", "Joining two lenses has a 10% chance to skip a quality."),
				LOCTEXT("P1ThanksA", "Clear. Then the lenses can see each other coming."),
				LOCTEXT("P1AfterA", "Sometimes two lenses like each other so much that they skip a step. I look away when it happens.") },
			{ LOCTEXT("P1PickB", "Colored glass"), LOCTEXT("P1GivesB", "Ember, Brine and Volt lenses are ground at half price."),
				LOCTEXT("P1ThanksB", "Colored. Red, green, the other one. They will be cheap, because they grind themselves now."),
				LOCTEXT("P1AfterB", "The colored ones cost half. They are not worse. They are only less shy.") });
		Put(Out, Who, 2, 1, false,
			LOCTEXT("P2Name", "The Eye that Moved"),
			LOCTEXT("P2Story", "A Glass Heron looks at you before it shoots. In that moment, only then, there is a splinter in its eye that is perfectly clear. Fell one while it still looks. After the shot it is only glass."),
			LOCTEXT("P2Task", "Fell a Glass Heron before it has shot"),
			LOCTEXT("P2Back", "Do not hold it up. It is still looking for you. There. Hush. I can grind it, and it will look for you as a friend. Or the sea can have it back."),
			{ LOCTEXT("P2PickA", "She grinds it"), LOCTEXT("P2GivesA", "A lens of quality 3 of the kind you choose, now."),
				LOCTEXT("P2ThanksA", "It blinked, once. Then it was a lens. Take it."),
				LOCTEXT("P2AfterA", "Does it still move, your clear one? Only a little? That is all right. So do I.") },
			{ LOCTEXT("P2PickB", "Return it to the sea"), LOCTEXT("P2GivesB", "Glass Herons wait half a second longer before they shoot."),
				LOCTEXT("P2ThanksB", "It went down very slowly. The others will have seen. They notice who gives things back."),
				LOCTEXT("P2AfterB", "The herons take their time with you now. I would call it manners. You may call it a target.") });
		Put(Out, Who, 3, 80, false,
			LOCTEXT("P3Name", "Two Paths"),
			LOCTEXT("P3Story", "Every skill has two ways to go on, and people take one and forget the other. I see both. It is tiring. Would you walk both, with one skill? Forty each. Then tell me what I look like from there."),
			LOCTEXT("P3Task", "Fell 40 foes with each of the two paths of one skill"),
			LOCTEXT("P3Back", "So that is how it is. One of them was warmer. Do not say which. I can write both down, or you can forget which of them was which. Both help."),
			{ LOCTEXT("P3PickA", "Note them down"), LOCTEXT("P3GivesA", "You may change the path of a skill anywhere below, not only here or at a bench."),
				LOCTEXT("P3ThanksA", "Written. On both sides of the page. You have to turn it to read it."),
				LOCTEXT("P3AfterA", "Any corner will do for turning round. I put a small mirror in your bag. Two, in fact.") },
			{ LOCTEXT("P3PickB", "Forget them"), LOCTEXT("P3GivesB", "The skill you did it with has one more rank for good."),
				LOCTEXT("P3ThanksB", "Good. Now it is not two paths any more, it is only yours. You will be surprised how much room that makes."),
				LOCTEXT("P3AfterB", "You do that one without thinking now. I watched your hand. It thinks for itself.") });
		Put(Out, Who, 4, 3, false,
			LOCTEXT("P4Name", "Night Shift"),
			LOCTEXT("P4Story", "I grind at night, because the lamps are quiet then. Now three of them have gone. They like the dark floors, and the floors with an omen. A lamp wants to be needed. Take them by the handle and do not blow."),
			LOCTEXT("P4Task", "Find three of Pell's lamps. They stand on the way down, most of them where it is dark or an omen holds"),
			LOCTEXT("P4Back", "One, two, three. They have been burning for somebody. I will not ask. Where do they stand from now on? They can hear us, so be kind."),
			{ LOCTEXT("P4PickA", "Light for her"), LOCTEXT("P4GivesA", "With every lens you have ground, Pell gives you one of another kind."),
				LOCTEXT("P4ThanksA", "Then I can see both sides of the wheel at once. I will grind two. It is no trouble."),
				LOCTEXT("P4AfterA", "Three lamps, two hands, two lenses. The third lamp is for the cat.") },
			{ LOCTEXT("P4PickB", "Light for all"), LOCTEXT("P4GivesB", "The Mooring's fire warms you all the way down: 5% more health."),
				LOCTEXT("P4ThanksB", "By the fire, where people come up cold. Yes. I can work with less. I have good eyes. I have two pairs."),
				LOCTEXT("P4AfterB", "Sit by the fire before you go. It is warmer than it was. You take some of it with you.") });
		Put(Out, Who, 5, 5, true,
			LOCTEXT("P5Name", "A Lens for Nobody"),
			LOCTEXT("P5Story", "Once I would like to grind a lens for nobody. No skill, no order, no purpose. For that I need five very good ones, all different, of quality four or better. They will be gone afterward. That is what nobody costs."),
			LOCTEXT("P5Task", "Bring five loose lenses of quality 4 or better, all of different kinds. Pell keeps them"),
			LOCTEXT("P5Back", "Look. It does nothing at all. It is the most beautiful thing I have made. But it is lonely, I think. We could make it useful. Or put it where it can be seen."),
			{ LOCTEXT("P5PickA", "A lens for you"), LOCTEXT("P5GivesA", "A lens of quality 5 of the kind you choose, now."),
				LOCTEXT("P5ThanksA", "It says it does not mind being for somebody, if the somebody is you."),
				LOCTEXT("P5AfterA", "I made one for nobody and gave it to you. Please do not take that the wrong way round. Or do.") },
			{ LOCTEXT("P5PickB", "A lens for the lighthouse"), LOCTEXT("P5GivesB", "Your lens tray holds 90 lenses."),
				LOCTEXT("P5ThanksB", "Up there it is for everybody, which is nearly the same as nobody. In its light I found room for thirty more."),
				LOCTEXT("P5AfterB", "Ninety places. When the light comes round, every one of them winks. I wink back.") });
	}

	// Cheerful about everything that has fallen off somebody.
	void Marrow(TArray<GloamErrands::FErrand>& Out)
	{
		constexpr EGloamFolk Who = EGloamFolk::Marrow;
		Put(Out, Who, 1, 1, false,
			LOCTEXT("M1Name", "Lost Cart"),
			LOCTEXT("M1Story", "My cousin's man has lost a cart. Not lost, he is standing next to it, but he will not push it past the noises. It rolls by itself if somebody walks in front and looks unpleasant. I thought of you at once. Warmly."),
			LOCTEXT("M1Task", "Bring the Smuggler's cart to the hatch"),
			LOCTEXT("M1Back", "Look at it! Both wheels. And hardly anything has crawled out. By rights half of it is my cousin's. By rights. Listen to me, I sound like Orla."),
			{ LOCTEXT("M1PickA", "Half for him"), LOCTEXT("M1GivesA", "Marrow has two more offers, always."),
				LOCTEXT("M1ThanksA", "Half and half. He was so moved that he sent me two crates more. We are a very emotional family."),
				LOCTEXT("M1AfterA", "Ten things today. My cousin sends the extra two. He says hello. He says it at a price.") },
			{ LOCTEXT("M1PickB", "All for him"), LOCTEXT("M1GivesB", "One offer of your choice at Marrow's stall is free, once a stretch."),
				LOCTEXT("M1ThanksB", "All of it? For him? He cried. Then he told me to give you something for nothing, now and again. I cried too."),
				LOCTEXT("M1AfterB", "One of these is free today. My cousin insists. I am not allowed to say which. That one. No. Any.") });
		Put(Out, Who, 2, 5, false,
			LOCTEXT("M2Name", "Fair Scales"),
			LOCTEXT("M2Story", "People say my scales are false. My scales! They were a gift. I want to know what a thing weighs in a chest that somebody took care to lock. Five of those. Locked, sealed, guarded by something rude, I am not particular."),
			LOCTEXT("M2Task", "Open five locked or trapped chests, cabinets or vaults"),
			LOCTEXT("M2Back", "I have weighed it all, and here is the awful thing. The scales are a little wrong. They always were. I could have them put right. Or we could never speak of it, to our mutual advantage."),
			{ LOCTEXT("M2PickA", "True scales"), LOCTEXT("M2GivesA", "Marrow also buys items, at twice their salvage worth."),
				LOCTEXT("M2ThanksA", "Honest scales. I feel so light. That was a joke about the weights. Bring me things, I pay now."),
				LOCTEXT("M2AfterA", "I buy, too. Me! Twice what the smith gives. Lay it on the scales. Go on, they cannot lie any more, poor things.") },
			{ LOCTEXT("M2PickB", "False scales"), LOCTEXT("M2GivesB", "15% of what you buy from Marrow turns out one rarity better."),
				LOCTEXT("M2ThanksB", "They stay as they are. But for you they shall be wrong in the other direction. Now and then. Discreetly."),
				LOCTEXT("M2AfterB", "If something looks better at home than it did here, you did not read the scales. Neither did I.") });
		Put(Out, Who, 3, 1, false,
			LOCTEXT("M3Name", "The Coat"),
			LOCTEXT("M3Story", "There is a coat going about down there. Without anybody in it, I mean. Heavy, good wool, and a name sewn into the collar in blue thread. I sold it once and it went back. I should like to see that coat again."),
			LOCTEXT("M3Task", "Find the coat with a name sewn in"),
			LOCTEXT("M3Back", "That is the one! Read the collar. I know that name. He sits at our fire some nights, by the edge, and is rather easy to see through. And there is a buyer. There is always a buyer."),
			{ LOCTEXT("M3PickA", "Give it back to its owner"), LOCTEXT("M3GivesA", "He leaves it to you: the named coat, a look for all your heroes. Put it on or off on this page."),
				LOCTEXT("M3ThanksA", "He put it on. He was warm, you could see it. Then he hung it over the bench for all of you and was not there. I have something in my eye. Wool."),
				LOCTEXT("M3AfterA", "It suits you, that coat. It suited him too. He waves sometimes. Wave back, it costs nothing, and I do not often say that.") },
			{ LOCTEXT("M3PickB", "Sell it"), LOCTEXT("M3GivesB", "600 filings now, and Marrow owes you one: the next offer you take is free."),
				LOCTEXT("M3ThanksB", "Sold! Six hundred. I kept nothing. Well, I owe you one. I will write it down, so that it is a debt and not a feeling."),
				LOCTEXT("M3AfterB", "The coat came back again. I am not selling it a third time. I have hung it up and I apologize to it in the mornings.") });
		Put(Out, Who, 4, 1, false,
			LOCTEXT("M4Name", "Somebody's Debt"),
			LOCTEXT("M4Story", "I owe somebody something. It is written on a bill, and the bill is in the coat of a large person with a temper who collects for a living. If he were to fall over, and the paper were to be found by a friend..."),
			LOCTEXT("M4Task", "Fell the collector that carries Marrow's bill"),
			LOCTEXT("M4Back", "There it is. My own signature, look how young it is. I could pay it. I have the money, that is the embarrassing part. Or it is cold tonight and paper burns."),
			{ LOCTEXT("M4PickA", "Pay it"), LOCTEXT("M4GivesA", "Marrow sells parts: three kinds in every stretch."),
				LOCTEXT("M4ThanksA", "Paid. To the last filing. They were so surprised that they opened their stores to me. Honesty! Nobody warned me."),
				LOCTEXT("M4AfterA", "Parts! I have parts now. Clean ones, with papers. I hardly know myself.") },
			{ LOCTEXT("M4PickB", "Burn it"), LOCTEXT("M4GivesB", "Marrow finds you Matched pieces of a set you name: one in every stretch."),
				LOCTEXT("M4ThanksB", "What bill? Now, you did me a favor, and I know where some matched things are. Name me a set. I will ask about."),
				LOCTEXT("M4AfterB", "I asked about for your set. Do not ask where. They come in ones, because I can only run with one.") });
		Put(Out, Who, 5, 1, false,
			LOCTEXT("M5Name", "Empty Shelf"),
			LOCTEXT("M5Story", "Do you know what frightens me? You, with a full pack. You carry it all up, you carry it all down. Come back once with nothing. Nothing at all in the pack. I want to see what your shoulders do."),
			LOCTEXT("M5Task", "Come back to the Mooring with an empty pack"),
			LOCTEXT("M5Back", "Look at that. Empty. You stand quite differently. I have a shelf like that and I never dared to leave it. What do we do with all this lovely nothing?"),
			{ LOCTEXT("M5PickA", "Fill it with him"), LOCTEXT("M5GivesA", "Three Gilded items from Marrow's own shelf, now."),
				LOCTEXT("M5ThanksA", "Hold it open. This, and this, and I was keeping this one, never mind. There. Now you look like yourself."),
				LOCTEXT("M5AfterA", "I still miss that third one. It is well looked after, is it? Do not tell me what you melted.") },
			{ LOCTEXT("M5PickB", "Leave it empty"), LOCTEXT("M5GivesB", "Your pack gets a sixth row: 48 places."),
				LOCTEXT("M5ThanksB", "Then I will sew you a pocket for it. One more row. For nothing. The nothing has to go somewhere."),
				LOCTEXT("M5AfterB", "How is the extra row? Full already? Of course it is. It was such a beautiful nothing.") });
	}

	// Dived before there was a bell.
	void Tobit(TArray<GloamErrands::FErrand>& Out)
	{
		constexpr EGloamFolk Who = EGloamFolk::Tobit;
		Put(Out, Who, 1, 10, true,
			LOCTEXT("T1Name", "Hose and Knot"),
			LOCTEXT("T1Story", "My hose has more knots than hose. Each knot is a story, and stories let water in. Kelp cord makes a good one. Ten lengths. Do not cut it with an iron knife, it holds a grudge. There is some washed down on most floors."),
			LOCTEXT("T1Task", "Bring 10 Kelp Cord"),
			LOCTEXT("T1Back", "Aye, that is cord. Smells of home, before home was wet. I can twist it long, or I can twist it strong. A hose is like a man there. You get one of the two."),
			{ LOCTEXT("T1PickA", "A long hose"), LOCTEXT("T1GivesA", "Tobit can dive for parts of the regions two stretches further down than you have been."),
				LOCTEXT("T1ThanksA", "Long, then. Ten floors past your last mark. If I tug twice, pull. If I tug once, I am waving at something."),
				LOCTEXT("T1AfterA", "With the long hose I have been under places you have not seen yet. I left you the good chair.") },
			{ LOCTEXT("T1PickB", "A strong hose"), LOCTEXT("T1GivesB", "The chest holds 160 things, for all your heroes."),
				LOCTEXT("T1ThanksB", "Strong. Strong enough to haul up the other half of the chest. Did you think that was all of it?"),
				LOCTEXT("T1AfterB", "The rest of the chest came up last night. Forty more places. There was a crab in it. He has moved out.") });
		Put(Out, Who, 2, 3, false,
			LOCTEXT("T2Name", "The Bell that Answered"),
			LOCTEXT("T2Story", "Forty years ago I rang a bell at the bottom, for luck. Another one answered. There was nobody there to ring it. Ring three on one floor for me. Then hold your tongue and listen. I want to know if it still does."),
			LOCTEXT("T2Task", "Ring three bells on one floor"),
			LOCTEXT("T2Back", "It did, did it not. I heard it up here. In the knee. I could answer it, after all this time. Or I could leave it be. An old man may be rude to a bell."),
			{ LOCTEXT("T2PickA", "He answers"), LOCTEXT("T2GivesA", "Tobit tells you the weak moment of the next boss, and its stagger bar fills 10% faster."),
				LOCTEXT("T2ThanksA", "I rang back. It talked all night. It hangs near the big ones and it hears when they are tired. I will pass it on."),
				LOCTEXT("T2AfterA", "The bell below told me something about the next big one. Come here, I will say it in your good ear.") },
			{ LOCTEXT("T2PickB", "He stays silent"), LOCTEXT("T2GivesB", "When you leave a floor by the bell, 30% of the loose filings and items left there come with you."),
				LOCTEXT("T2ThanksB", "I said nothing. It rang once more, lower. I think it took it well. It has started sending things up."),
				LOCTEXT("T2AfterB", "What you leave lying, the bell brings up. Not all. It is only one bell and it has no hands.") });
		Put(Out, Who, 3, 5, false,
			LOCTEXT("T3Name", "Air for Two"),
			LOCTEXT("T3Story", "I always dived alone. I was good at it, and it was a mistake. Take somebody with you, a whole stretch, five floors and no floor without them. Animals count. Some of them count better."),
			LOCTEXT("T3Task", "Walk five floors in a row with a companion"),
			LOCTEXT("T3Back", "You came up breathing in step. I saw it. That can be taught, both ways. I can show them how to get up, or I can show you how to hold on."),
			{ LOCTEXT("T3PickA", "He teaches them"), LOCTEXT("T3GivesA", "A companion that has gone down is up again after 20 seconds, not 40."),
				LOCTEXT("T3ThanksA", "Good. First lesson: the floor is not a bed. The dog understood it at once."),
				LOCTEXT("T3AfterA", "They get up quicker now, your friends. It is all in the knees. Theirs, I mean. Never use mine.") },
			{ LOCTEXT("T3PickB", "He teaches you"), LOCTEXT("T3GivesB", "One breath more: 4% health on dry floors, 15 seconds of air on drowned ones."),
				LOCTEXT("T3ThanksB", "Breathe out. All of it. Now a little more. There, that little more is the one you never knew you had."),
				LOCTEXT("T3AfterB", "One breath more. It does not sound like much. I have lived forty years on it.") });
		Put(Out, Who, 4, 5, false,
			LOCTEXT("T4Name", "What the Eel Took"),
			LOCTEXT("T4Story", "An eel took my ring, and the finger thought about going too. Then one took my knife. Not the same one, I think, but they talk. Five of them, and in the water, mind. On the dry it is not a conversation."),
			LOCTEXT("T4Task", "Fell five Gutter Eels in water"),
			LOCTEXT("T4Back", "Ha! Both. The ring and the knife, and a tooth I do not recognize. I only need one of them. I am used to the gap. Take the other."),
			{ LOCTEXT("T4PickA", "His ring"), LOCTEXT("T4GivesA", "6% more damage as long as one of your two ring places is empty."),
				LOCTEXT("T4ThanksA", "It does not go on a finger. It goes where a ring is missing. You will see. The hand gets angry."),
				LOCTEXT("T4AfterA", "Keep one finger bare and it remembers that something was taken. That is where the strength is.") },
			{ LOCTEXT("T4PickB", "His knife"), LOCTEXT("T4GivesB", "Tonics heal 10% more."),
				LOCTEXT("T4ThanksB", "For the wax. You people pull tonics open with your teeth and spill the best of it. Cut clean, drink all."),
				LOCTEXT("T4AfterB", "You cut the wax clean now, I can see it. No more spilling. A tonic is a tonic, but the last drop is a friend.") });
		Put(Out, Who, 5, 1, true,
			LOCTEXT("T5Name", "The Last Dive"),
			LOCTEXT("T5Story", "One more, then I sit. Floor fifty. I left something there and I never said what, because I do not know any more. Bring it. If you cannot, show me a token of each of the six great ones. Then I will know it is quiet enough to sit."),
			LOCTEXT("T5Task", "Bring what Tobit left on floor 50 or below, or show him the tokens of the six great ones"),
			LOCTEXT("T5Back", "Well. There it is. Smaller than I remember. I could go down again for this. Or I could stay on the chest and look at the water. What do you think, you who still have knees?"),
			{ LOCTEXT("T5PickA", "He goes along"), LOCTEXT("T5GivesA", "Once a stretch Tobit turns up at the boss and fills a third of its stagger bar."),
				LOCTEXT("T5ThanksA", "Then get the helmet. No, the bucket. I will be there when it counts, and gone before it argues."),
				LOCTEXT("T5AfterA", "I still go down, now and then. Only for the big ones. You hold them, I knock.") },
			{ LOCTEXT("T5PickB", "He stays ashore"), LOCTEXT("T5GivesB", "Every return to the Mooring sends you off with one tonic more."),
				LOCTEXT("T5ThanksB", "I stay. Somebody has to fill the bottles. I have the recipe from a diver who no longer needed it. Me."),
				LOCTEXT("T5AfterB", "One bottle more for the way. I made it myself. If it moves, shake it first.") });
	}
}

const TArray<GloamErrands::FErrand>& GloamErrands::All()
{
	static const TArray<FErrand> Rows = []()
	{
		TArray<FErrand> Out;
		Out.Reserve(GloamCount<EGloamFolk>() * PerPerson);
		GloamErrandTexts::Orla(Out);
		GloamErrandTexts::Bram(Out);
		GloamErrandTexts::Pell(Out);
		GloamErrandTexts::Marrow(Out);
		GloamErrandTexts::Tobit(Out);
		return Out;
	}();
	return Rows;
}

// Told by Tobit after his second errand, and by nobody else. What each of them does stands in the files of the bosses.
FText GloamErrands::WeakMoment(EGloamFoeKind Boss)
{
	switch (Boss)
	{
	case EGloamFoeKind::OldMeridian:    return LOCTEXT("WeakMeridian", "Old Meridian turns his beams once round, then he stands and counts. Walk with the gap, and strike while he counts.");
	case EGloamFoeKind::Underbloom:     return LOCTEXT("WeakUnderbloom", "When the Underbloom shuts, it lives by its vines. Fell all of them and it stands stunned. That is your time.");
	case EGloamFoeKind::Lampwright:     return LOCTEXT("WeakLampwright", "The Lampwright swings wide. Close to him it is safe, and after the hammer he has to pick the chain up again. Then.");
	case EGloamFoeKind::MotherNacre:    return LOCTEXT("WeakNacre", "Mother Nacre in her shell hardly feels you. Take the crabs away from her and she has to come out. Then.");
	case EGloamFoeKind::ChoirmasterEbb: return LOCTEXT("WeakEbb", "Choirmaster Ebb never strikes off the beat. After the last bar he lowers his arms and takes a breath. Take it from him.");
	case EGloamFoeKind::OrphanEngine:   return LOCTEXT("WeakEngine", "The Orphan Engine stands on its legs like anybody. Break them, and the door over its heart opens.");
	case EGloamFoeKind::MayorOfTin:     return LOCTEXT("WeakMayor", "The Mayor of Tin lets his machines work for him. While one of them winds down he is only a man in a tin coat.");
	case EGloamFoeKind::TheDream:       return LOCTEXT("WeakDream", "The Dream changes the room when it is afraid. In the moment the room is new, it does not know its way about either.");
	default:                            return FText::GetEmpty();
	}
}

#undef LOCTEXT_NAMESPACE
