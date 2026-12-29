// The words and the small drawings of the field book. Numbers and rules are in GloamFieldBook.cpp.
// Nothing here may be longer than four lines on the page: about 300 letters for the first two texts, 180 for the voice.
#include "Rules/GloamFieldBook.h"

#define LOCTEXT_NAMESPACE "GloamFieldBook"

// Row, who speaks, drawing, first step, second step, third step. The key of a text is the name of its row.
#define GLOAM_FOE(Id, Who, Sign, First, Next, Voice) \
	GloamFieldBookTextsLocal::Foe(Rows, EGloamFoeKind::Id, EGloamFolk::Who, TEXT(Sign), LOCTEXT(#Id "First", First), LOCTEXT(#Id "Next", Next), LOCTEXT(#Id "Voice", Voice));
#define GLOAM_REGION(Id, Who, Sign, First, Next, Voice) \
	GloamFieldBookTextsLocal::Region(Rows, EGloamBiome::Id, EGloamFolk::Who, TEXT(Sign), LOCTEXT(#Id "First", First), LOCTEXT(#Id "Next", Next), LOCTEXT(#Id "Voice", Voice));
#define GLOAM_OTHER(Page, IdName, Key, Who, Sign, Title, First, Next, Voice) \
	GloamFieldBookTextsLocal::Other(Rows, GloamFieldBook::EPage::Page, IdName, EGloamFolk::Who, TEXT(Sign), LOCTEXT(Key "Title", Title), LOCTEXT(Key "First", First), LOCTEXT(Key "Next", Next), LOCTEXT(Key "Voice", Voice));

namespace GloamFieldBookTextsLocal
{
	using GloamFieldBook::EPage;
	using GloamFieldBook::FEntry;

	FEntry& Fill(TArray<FEntry>& Rows, EPage Kind, FName Id, EGloamFolk Who, const TCHAR* Sign, const FText& First, const FText& Next, const FText& Voice)
	{
		FEntry& Made = Rows.AddDefaulted_GetRef();
		Made.Id = Id;
		Made.Kind = Kind;
		Made.Speaker = Who;
		Made.Sign = Sign;
		Made.First = First;
		Made.Next = Next;
		Made.Voice = Voice;
		return Made;
	}

	void Foe(TArray<FEntry>& Rows, EGloamFoeKind Which, EGloamFolk Who, const TCHAR* Sign, const FText& First, const FText& Next, const FText& Voice)
	{
		Fill(Rows, EPage::Foe, GloamFieldBook::IdOf(Which), Who, Sign, First, Next, Voice).Foe = Which;
	}

	void Region(TArray<FEntry>& Rows, EGloamBiome Which, EGloamFolk Who, const TCHAR* Sign, const FText& First, const FText& Next, const FText& Voice)
	{
		Fill(Rows, EPage::Region, GloamFieldBook::IdOf(Which), Who, Sign, First, Next, Voice).Region = Which;
	}

	void Other(TArray<FEntry>& Rows, EPage Kind, FName Id, EGloamFolk Who, const TCHAR* Sign, const FText& Title, const FText& First, const FText& Next, const FText& Voice)
	{
		Fill(Rows, Kind, Id, Who, Sign, First, Next, Voice).Name = Title;
	}

	void Foes(TArray<FEntry>& Rows)
	{
		GLOAM_FOE(Siltling, Marrow, "-8,3 -5,-3 2,-5 8,1 5,4 -8,3|-5,4 -7,8|0,4 0,8|4,4 6,8|d4,-1,1",
			"Comes in a crowd, low and quick, and ends each run with a short leap at your shins. One is a nuisance. There is never one.",
			"Anything wide. It folds at the first good blow, and its leap falls short if you step back instead of aside.",
			"They took my left boot. Next day they brought it back. I try not to think about why.")
		GLOAM_FOE(BrassUsher, Bram, "-4,-9 4,-9 4,-5 -4,-5 -4,-9|-6,-4 6,-4 5,8 -5,8 -6,-4|6,-2 9,-8|7,-10 10,-8 9,-5 6,-7 7,-10",
			"Once showed people to their seats. Now it brings the maul down in a wide circle, slowly, with excellent posture.",
			"Its patience. After the maul has landed it needs a long moment to lift it again, and you may use all of that moment.",
			"Good brass, honest rivets. I would hire it, if it could be talked out of the hammer.")
		GLOAM_FOE(WickAngler, Tobit, "-7,1 -2,-5 5,-3 8,1 4,5 -3,5 -7,1|-3,-5 -6,-9 -9,-6|d-9,-5,1.6|8,1 10,-3|8,1 10,5|d-3,-1,1",
			"Hangs in the air behind its own lamp, keeps its distance and spits slow embers. The light is not for your benefit.",
			"Being reached. It has no answer to anybody close by, and its embers can be walked around or knocked out of the air.",
			"Rule one of the deep: a light that waits for you is not a lamp. There is no rule two. Few got that far.")
		GLOAM_FOE(ChimeTender, Orla, "0,-9 0,-6|-5,2 -3,-6 3,-6 5,2 -5,2|d0,4,1.4|-9,-4 -8,0 -9,4|9,-4 8,0 9,4",
			"Fights nobody. It rings, and the others mend and hurry. When you come near it runs, with its bell held tight.",
			"Being first. Fell it before the rest and the whole crowd turns back into an ordinary crowd.",
			"It rang the hours before the water came. It still does. It has only lost count.")
		GLOAM_FOE(Swellcap, Marrow, "-8,0 -6,-6 0,-9 6,-6 8,0 -8,0|-2,0 -3,8 3,8 2,0|o-3,-4,1.2|o3,-3,1.6",
			"Runs up, takes a deep breath and bursts. The breath is your warning, the burst is not interested in who stands there.",
			"Company. It harms its friends just as gladly, so let it swell among them and be elsewhere.",
			"Do not eat it. I know somebody who sold somebody some. It was not me. It was close.")
		GLOAM_FOE(GlassHeron, Pell, "o0,-6,2.6|-1,-3 -2,2 4,2 6,-1|0,2 0,9|2,2 3,9|2,-6 10,-5",
			"Stands far off on one leg, gathers light in the lens of its head, then sends it along a line you can see beforehand.",
			"The time between the line and the light. Step out of it, or put a pillar in it. Up close it can only look offended.",
			"That lens is better than mine. Better than mine. Bring me the head. The head only.")
		GLOAM_FOE(OldMeridian, Orla, "o0,0,9|o0,0,6|o0,0,2.4|0,-9 0,-2|9,0 2,0|-6,6 -2,2",
			"A clock that measured the whole sky, turning still. Beams sweep around its rings, and now and then it wakes a floor full of Siltlings.",
			"Walking with the hand and never against it. The beams have gaps, and the gaps turn as steadily as the rest.",
			"I have its old tables. Every one ends on the same minute. We do not wind clocks to that minute here.")
		GLOAM_FOE(Underbloom, Marrow, "o0,-2,3|0,-5 -3,-9 3,-9 0,-5|-3,-2 -8,-5 -8,1 -3,-2|3,-2 8,-5 8,1 3,-2|0,1 0,6|-7,9 0,6 7,9",
			"Rooted, enormous and in flower. It broods Swellcaps and sends its roots under your feet while you count them.",
			"Its own children. A Swellcap that bursts beside it hurts it more than you do, so lead them home.",
			"I had a cutting of it once. The pot is still down there. I hear the pot is doing well.")
		GLOAM_FOE(KelpHound, Tobit, "-8,-2 -5,-6 -2,-3 6,-3 9,-7|-8,-2 -4,0 -4,7|6,-3 6,7|-4,1 6,0|d-6,-3,0.9",
			"Circles as a pack and never all from one side. While you watch the one in front, the one behind has already decided.",
			"A wall at your back, and nerve. Each leap is shown by a crouch, and a leap that misses leaves it lying there, thinking.",
			"They answer to a whistle. I know which one. I also know that they come when they answer.")
		GLOAM_FOE(LanternCrab, Bram, "-7,3 -5,-3 5,-3 7,3 -7,3|0,-3 0,-7|o0,-8,1.6|-7,1 -10,-3 -8,-6|7,1 10,-3 8,-6|-4,3 -6,8|4,3 6,8",
			"Walks sideways behind its own front plate, which turns most of what you throw at it, and answers with one large claw.",
			"Its back. It turns slowly and knows it. Pushes and pulls that show you its other side are worth more than strength.",
			"I measured the shell. I could not do it better. I did not say so in front of it.")
		GLOAM_FOE(GutterEel, Tobit, "-9,6 -6,2 -2,5 2,0 6,2 8,-4 5,-8 2,-6|d5,-6,0.9|-10,8 10,8",
			"Lives under the floor. A moving seam in the stones is the eel coming, and then it is up, with sparks.",
			"Being seen first. It comes up where you were, not where you are. Once above ground it is long, soft and surprised.",
			"Grilled, they taste of thunder. You get a story and no eyebrows.")
		GLOAM_FOE(CinderMoth, Pell, "0,-5 0,6|0,-3 -8,-7 -7,1 0,1|0,-3 8,-7 7,1 0,1|0,1 -5,6 0,4|0,1 5,6 0,4|0,-5 -2,-9|0,-5 2,-9",
			"Small, many, and on fire. They drop embers where they fly, so the floor fills up while you are busy looking up.",
			"Cold, wet and wide blows. One alone is nothing. Fight where they have not been yet.",
			"They come for the light. Everybody comes for the light. I grind them small windows.")
		GLOAM_FOE(GlassUrchin, Pell, "o0,1,4|0,-3 0,-9|4,1 10,1|-4,1 -10,1|3,-2 7,-6|-3,-2 -7,-6|3,4 7,8|-3,4 -7,8",
			"Sits where it sits and shoots its spikes in rings, twelve at a time, with a gap between each two.",
			"Standing still in the right place. The gaps grow with distance, and nothing about it can follow you.",
			"Twelve spikes. I counted. Then again, because one was in me.")
		GLOAM_FOE(InkRay, Orla, "0,-5 -9,1 -3,3 0,8 3,3 9,1 0,-5|-2,-3 -3,-7|2,-3 3,-7|0,8 1,10",
			"Glides over your head without a sound and lets ink fall. The pools chill your legs and stay longer than it does.",
			"Leaving the wet places. It is thin as paper, and fire has always had opinions about paper.",
			"It carries a page of my atlas in it somewhere. If you find north on one, that page is mine.")
		GLOAM_FOE(DrownedDiver, Tobit, "o0,-6,3.4|o0,-6,1.6|-4,-2 4,-2 5,7 -5,7 -4,-2|5,0 10,-9|8,-8 10,-9 10,-6",
			"Lead boots, a full helmet and a harpoon. It thrusts when you are near, throws when you are not, and then has to walk and fetch it.",
			"That walk. Without the harpoon it is a man in a pot. Be between the two of them.",
			"I know most of these helmets by name. Fell them kindly. They were only late to come up.")
		GLOAM_FOE(TideCantor, Orla, "-3,-9 3,-9 5,8 -5,8 -3,-9|-2,-5 2,-5|o0,-2,1.5|6,-6 9,-8|6,-3 10,-3|6,0 9,2",
			"Sings, and those who have fallen stand up again and look about for you. It stops only when it is made to.",
			"A blow that staggers: the song breaks and the fallen stay down. Fell the singer first, or fell everybody twice.",
			"It was a very good choir. We had the windows open on Sundays. On purpose, I mean.")
		GLOAM_FOE(Lampwright, Bram, "o0,-4,3|-4,-1 -6,8 6,8 4,-1|6,0 9,-6|7,-9 11,-9 10,-6 8,-6 7,-9|d9,-7.5,0.9|-6,1 -9,-3",
			"He keeps every lamp in the deep, and he keeps them burning. Fire on the floor, fire in the hand, and barrels he is very careful with.",
			"His barrels. He is right to be careful. What stands ready for you stands just as ready for him.",
			"He taught me to braze. He said: never look away from a flame. He has not looked away since.")
		GLOAM_FOE(MotherNacre, Pell, "2,0 1,-3 -3,-3 -4,2 1,5 7,1 5,-6 -3,-8 -9,-1 -7,7 3,9|d1,-0.5,1.2|5,-6 9,-8",
			"A shell the size of a chapel, and somebody at home. It charges, comes back off the walls, and rains pearls between two charges.",
			"Its guests. It closes the door while its crabs keep watch, so deal with the crabs, then be there when the door opens.",
			"Each pearl is a lens that nobody has looked through. Nobody. Do you see what I mean?")
		GLOAM_FOE(BellJelly, Tobit, "-7,0 -5,-6 0,-8 5,-6 7,0 -7,0|-5,0 -6,8|-2,0 -1,9|2,0 1,8|5,0 6,9",
			"Drifts. Its threads hang down to where you want to walk, and if you strike it from close by it stings all round.",
			"Distance, and a little patience. Let the ring go out, then step in. It has never hurried and will not start for you.",
			"Pretty as Sunday. I wore one as a hat for a whole minute. I remember most of the minute.")
		GLOAM_FOE(RustBoar, Bram, "-8,-1 -4,-6 6,-5 9,0 7,3 -5,3 -8,-1|-8,-1 -10,-4|-4,3 -5,8|5,3 6,8|d-5,-2,0.9",
			"Lowers its head, scrapes the floor and comes in a straight line. It is fully committed to the straight line.",
			"Walls. Stand before one, step aside late, and it rings like a gong and sits down for a while.",
			"Somebody riveted that together badly, and it has been angry since. I would be.")
		GLOAM_FOE(MirrorEelet, Pell, "-9,-4 -4,-7 1,-4 6,-7 9,-4|-9,2 -4,-1 1,2 6,-1 9,2|-9,8 -4,5 1,8 6,5 9,8",
			"A small bright school. Whatever you struck one with last, all of them have learned to bear by the time the next blow comes.",
			"Being surprised. Change what you strike with and the lesson is worthless. They only ever know the last one.",
			"They copy. They copy. I showed them a mirror and they were stuck for a week.")
		GLOAM_FOE(StarOwl, Orla, "-3,-7 -5,-9 -5,3 0,8 5,3 5,-9 3,-7 -3,-7|o-2,-4,1.4|o2,-4,1.4|0,-2 0,0|-5,-3 -10,3|5,-3 10,3",
			"You will not hear it. You will see its shadow on the floor, growing, and that is all the politeness you may expect.",
			"The shadow. Leave it at the last moment, and the owl arrives at floor level with nothing in its claws.",
			"It sits on the roof some nights and reads over my shoulder. It turns its head when I have to turn the page.")
		GLOAM_FOE(ShieldBailiff, Marrow, "-6,-9 6,-9 6,8 -6,8 -6,-9|-6,-1 6,-1|o4,2,0.9|0,-9 0,-1",
			"Carries somebody's front door and hides behind it. Shots from the front stay in the wood. Come close and he knocks. On you.",
			"Going around. Pulls, pushes and staggers move the door aside. So does he, when he knocks.",
			"He still serves papers. I have three. They are quite firm about a debt from before the water.")
		GLOAM_FOE(WickPriest, Orla, "0,-9 -4,-2 -5,8 5,8 4,-2 0,-9|d0,-5,1.2|-5,1 -10,-2|5,1 10,-2|o-10,-3,1|o10,-3,1",
			"Ties two others together with a thread of light. As long as it holds, they hardly notice what you do to them.",
			"Its thread. Fell or stagger the priest and it goes out. Strike those two first and you strike a cushion.",
			"He married half this harbor. Some of them are still tied, and not all of those are pleased.")
		GLOAM_FOE(BombRunner, Marrow, "-4,-3 4,-3 5,2 4,7 -4,7 -5,2 -4,-3|0,-3 1,-6 3,-7|d4,-8,1.2|-3,7 -6,10|3,7 6,9",
			"A barrel with legs and one idea. It will reach you if you let it, and then there will be neither barrel nor idea.",
			"A push. Knocked back it still goes off, only among its friends, who had not been told.",
			"Never buy a barrel that is warm. I will say no more. I bought two.")
		GLOAM_FOE(ChoirmasterEbb, Orla, "o0,-6,2.4|-4,-3 4,-3 7,8 -7,8 -4,-3|4,-2 9,-8|-4,-2 -9,-5|-3,1 3,1|-4,4 4,4",
			"Conducts the drowned choir and expects you to keep time. Waves follow the baton, voices come in from the sides, and nobody leaves early.",
			"The beat. Everything he does comes on it, so it can be learned. The rest between two bars belongs to you.",
			"I sang alto. He told me I was late. Now all of him is, and I would give a lot to be told again.")
		GLOAM_FOE(OrphanEngine, Bram, "-7,-6 7,-6 7,5 -7,5 -7,-6|o0,-1,3.4|o0,-1,1|-4,-6 -4,-10|4,-6 4,-9|-5,5 -7,9|5,5 7,9",
			"It was built to pump and nobody told it to stop. It strides, vents and stamps, and looks for the crew that wound it.",
			"Its valves. When it has let off steam it stands open and quiet, and that is the time to be loud.",
			"One man wound it every night. When he did not come, it went to look for him. I was off sick.")
		GLOAM_FOE(MayorOfTin, Bram, "-4,-9 4,-9 4,-6 -4,-6 -4,-9|o0,-4,2|-6,-2 6,-2 7,8 -7,8 -6,-2|-3,-2 0,3 3,-2|d0,4,1.3",
			"Runs a town of clockwork from inside a very fine coat. He plays its machines like an organ: trams, lamps, bells, and you in the middle.",
			"His doors. When the coat opens to be wound, the works lie bare. And stand close when he calls his tram: it does not stop for him either.",
			"I made that chain of office. It was meant as a joke. He put it on, and then the joke had a budget.")
		GLOAM_FOE(TheDream, Tobit, "-9,0 -5,-5 0,-6 5,-5 9,0 5,5 0,6 -5,5 -9,0|o0,0,3|d0,0,1.2|-9,-6 -6,-9|9,-6 6,-9",
			"You are not fighting the Sleeper. You are fighting what it dreams of you. Rooms you have left come back, and not in order.",
			"Your memory. Every trick in it is one you have met further up. It has only seen them once, and you got through.",
			"I slept in there, one night. I dreamed I was an old diver at a harbor. Pass the bread.")
		GLOAM_FOE(TinWarden, Marrow, "-3,-9 3,-9 3,-5 -3,-5 -3,-9|-4,-4 4,-4 4,8 -4,8 -4,-4|4,-2 7,-3|7,-3 11,-7|7,-3 11,1|-4,0 -8,5",
			"Walks its round with a lamp. If the cone finds you it whistles, and the street fills. Then it comes at you with the baton.",
			"Its key. After each dash it stops to wind itself, back open, for as long as winding takes. Or never be seen at all.",
			"I told it I live here. It asked for the street. I said yes. It wrote that down.")
		GLOAM_FOE(Shutterback, Marrow, "-7,9 -7,-6 0,-9 7,-6 7,9 -7,9|-4,9 -4,-2 4,-2 4,9|-7,-6 7,-6|d2,4,0.8|-3,3 -1,3",
			"Looks like a doorway between two others. It is the one without a draft. It throws slates, bites, and slams itself shut.",
			"The back door. The front shuts, the back never does. Go around it, as any tradesman would have told you.",
			"Nice house. Quiet, dry, good roof. I had paid a deposit.")
		GLOAM_FOE(WaxDancer, Pell, "o-5,-6,1.8|-5,-4 -6,3 -8,8|-6,3 -3,8|o5,-6,1.8|5,-4 6,3 8,8|6,3 3,8|-5,-1 0,-3 5,-1",
			"Two of them, joined by a thread, and the thread is what cuts. They waltz so that you are always between them.",
			"Fire makes the wax soft, and a wall or a pillar between the two breaks the thread. Alone, neither knows the steps.",
			"Two, three. Two, three. I made their eyes, and I could never find out who leads.")
		GLOAM_FOE(ClingLamprey, Tobit, "-9,5 -5,1 0,4 4,-1 7,-4|o8,-5,2.4|d8,-5,0.8|-9,5 -10,8",
			"Leaps from the wall and holds on. While it does, your gauge runs out through it, and it makes a small contented sound.",
			"A dodge shakes it off, at once and rather far. It lands on its back and needs a moment to find its good side.",
			"Do not pull. Roll. Then thank it, and leave quickly.")
		GLOAM_FOE(PearlDigger, Tobit, "-7,5 -6,-2 0,-6 6,-2 7,5 -7,5|-7,0 -10,3|7,0 10,3|o0,-1,2|d9,-7,1.4|d5,-9,1",
			"Digs in soft ground and lobs what it finds, in a high arc, to where you are about to be. Then it dives and comes up elsewhere.",
			"Its own stones. Strike one back at the right moment and the digger learns what it has been doing to people.",
			"We had one at the bank once. Best season ever. Then it threw the takings at me.")
		GLOAM_FOE(Dreamcalf, Orla, "-6,-3 -8,-7|6,-3 8,-7|-6,-3 0,-5 6,-3 4,4 0,6 -4,4 -6,-3|d-2,-1,0.8|d2,-1,0.8|-10,9 10,9",
			"Asks nothing of you. Strike it, and there are three, and all three are upset. Leave it in peace and it leaves you something.",
			"Your eyes. Only one of the three casts a shadow, and that one is the calf. Or the other way: walk past.",
			"It came up the stairs, ate a map of the coast and slept on the rest. I did not have the heart.")
		GLOAM_FOE(HookMan, Marrow, "d0,-7,1.6|-3,-4 3,-4 4,3 -4,3 -3,-4|3,-3 8,-6 9,-3 7,-2|-2,3 -3,9|2,3 3,9|-3,-2 -7,1",
			"Throws a hook on a rope and reels in whatever it finds. Then comes the anchor, in a wide swing, for whoever stands there now.",
			"Step off the line while he takes aim. After the throw his hands are full of rope, and that is your turn.",
			"He worked my quay for a year. Loaded faster than anybody. Unloaded faster still, at night.")
		GLOAM_FOE(LampThief, Marrow, "d0,-6,1.4|-2,-4 2,-4 3,3 -3,3 -2,-4|2,-2 6,0|d7,2,1.3|-2,3 -6,8|2,3 5,8",
			"Quick, thin, and past you before you look. A little of your filings goes with it, never more than a little.",
			"Do not chase it. It comes back for more, always in a straight line. Fell it and your filings lie there, all of them.",
			"I lock the till, the door and the lamp. It is the lamp they take.")

		GLOAM_FOE(KilnCaptain, Bram, "o0,-6,3|0,-3 0,9|-6,-1 6,-1|-7,3 -5,7 0,9 5,7 7,3|-8,6 -7,3 -4,4|4,4 7,3 8,6",
			"A baker in a diving helmet. He has taken the ovens of Ash Quay to sea. Now the tide smells of burned bread.",
			"When the anchor falls, leave both the circle and the chain. Cross back over the spent chain between its two flukes. Golden sparks mean a short opening for thirty per cent more harm.",
			"He paid in hot pennies. I still have one in the sole of my boot.")
		GLOAM_FOE(OrchardWidow, Orla, "o0,-3,5|o0,4,3|d-1,4,0.7|d1,4,0.7|-4,-4 -8,-7 -9,-4|-4,-1 -8,1 -9,6|4,-4 8,-7 9,-4|4,-1 8,1 9,6",
			"The black fruit grows legs in the autumn. Under each branch is a cradle and under each cradle a little pile of shoes.",
			"Her silk runs from two nests to a diamond about your old footprints. Stand just outside a nest as it bursts to keep a drone from hatching, then leave the threads.",
			"If it has a stem, pick it. If it has a stalk and a hundred eyes, leave it.")
		GLOAM_FOE(FerrymanOfRime, Pell, "-9,1 9,1 5,6 -6,6 -9,1|d1,-6,2|-2,1 1,-4 4,1|-8,-4 7,9|-8,8 7,-5",
			"He knows every name on the passenger list. He will let you aboard for yours. Nobody who takes the offer remembers the crossing.",
			"Leave the keel lane first. When the ice breaks, slip back into that lane before the wake spreads on either side. The wounded boat leaves a wider wake.",
			"I gave him a false name once. Somewhere out there, a fellow called Jeb is terribly put out.")
		GLOAM_FOE(MoonBroker, Tobit, "0,-7 0,8|-4,8 4,8|-8,-5 8,-5|o0,-5,2|-9,3 -6,-5 -3,3 -9,3|3,3 6,-5 9,3 3,3",
			"One scale holds your purse. The other holds the moon. The trick is in the thumb he keeps on the beam.",
			"Watch which end tips first and step off the beam altogether. The pivot drops last. Break the little gilded copy before it can call encouragement.",
			"The moon was wonderfully cheap. Delivery cost me a house.")
		GLOAM_FOE(OssuarySaint, Marrow, "o0,0,8|-5,-3 0,-6 5,-3 5,1 3,3 3,6 -3,6 -3,3 -5,1 -5,-3|d-2,0,1|d2,0,1|0,4 0,6",
			"Four tombs sing to the Saint at Coral Grave. The answering voice travels up through your feet.",
			"Two graves burst, then the other two. Stand between them, a little off the long cross. There is a lancer in that first verse. Mind where he points.",
			"As a lad I kept my ear to a shell for a week. I know the first verse by heart.")
		GLOAM_FOE(WireMother, Bram, "-8,-5 8,-5 8,5 -8,5 -8,-5|-5,-7 -5,7|-2,-7 -2,7|2,-7 2,7|5,-7 5,7|-9,3 9,-3",
			"The copper wheels keep winding long after the last of the old mills has stopped. Out comes a length of storm.",
			"Look for the first spool to light. A wire runs across from it. Move toward a thread that has gone dark. Water under a live thread can carry the spark.",
			"A pair of those wheels could light the town. The trouble would be persuading her.")
		GLOAM_FOE(PageTurner, Orla, "-9,-5 -3,-6 0,-3 3,-6 9,-5 9,5 3,4 0,7 -3,4 -9,5 -9,-5|0,-3 0,7|-6,-2 -3,-1|3,-1 6,-2",
			"When the last reader leaves the library, an old owl comes down from the rafters and sets about correcting the books.",
			"The two margins fall together. Walk the white strip between them until the next ink spot forms at your feet. Step out of it before you write back.",
			"I left my diary on a desk. In the morning it had an ending.")
		GLOAM_FOE(CombRegent, Bram, "0,-9 8,-4 8,4 0,9 -8,4 -8,-4 0,-9|0,-4 4,-2 4,2 0,4 -4,2 -4,-2 0,-4|d0,0,1",
			"A queen in a crown of wax. Six old cells open round her supper and the young crowd out to feed.",
			"Only the three large cells can hatch drones. Skirt the edge of one to spoil it. Cut through a spent cell before the centre breaks and rallies the brood.",
			"Heard the whole swarm fall quiet when she took a breath.")
		GLOAM_FOE(ChainStar, Pell, "o0,0,7|0,-6 2,-2 6,0 2,2 0,6 -2,2 -6,0 -2,-2 0,-6|-9,-8 9,8|-9,8 9,-8",
			"A star in irons. The chains hang upwards. As it drags you in, listen for the sound of the links coming tight.",
			"Walk away from the star through the first spent link. The next ones catch closer in. Keep clear of the final round seal at its feet.",
			"We did try the key. It turned in every lock but the one that held the star.")
		GLOAM_FOE(MireBeacon, Marrow, "-8,2 -3,-2 5,-2 9,2 5,7 -4,7 -8,2|-4,-1 -4,-6 0,-9 5,-7 5,-5|d5,-4,2|d-3,1,1|-5,4 6,4",
			"A warm lamp out in the fen. Under the lamp a mouth. Under the mouth a harbour for leeches.",
			"Three lights rise. Step between the beams and clear the pools where they sink. Keep moving if the next lights start to follow your feet.",
			"The last fellow who waved back had to be fished out with a gaff.")
		GLOAM_FOE(RibKing, Orla, "0,-8 0,8|-2,-6 -7,-4 -6,0|-2,-2 -7,1 -5,5|-2,2 -5,6 -3,8|2,-6 7,-4 6,0|2,-2 7,1 5,5|2,2 5,6 3,8",
			"The flats were a hunting ground before they were a desert. This is what got away.",
			"Step aside from the stampede. Wait for the ribs to rise across its path, then close on the gold sparks at the end of the run. The King takes thirty per cent more harm there.",
			"He knows the old trails. The dunes have moved three times since he wore a skin.")
		GLOAM_FOE(WellSinger, Pell, "-8,4 -5,1 -5,-4 -2,-7 2,-7 5,-4 5,1 8,4 -8,4|d0,6,2|o0,-8,1|-9,-3 -9,0|9,-3 9,0",
			"It took seven of us to carry the bell below. The first thing it learned to sing was the sound of our boots on the steps.",
			"Watch the circles grow out from the Singer. Move inward as one breaks. Later the waves can come back along their old line.",
			"I can make out my own limp in the chorus.")
		GLOAM_FOE(ShardHeron, Marrow, "-7,-6 -3,-8 1,-6 10,-4 1,-3 -3,-3 -3,3 -6,7|-3,2 2,5 6,2|d-2,-6,1",
			"It stalks the Needle Sea on legs as fine as the stems of glasses. For a moment before the dive you can see right through it.",
			"Leave the landing mark toward the bird. Ice splinters fan out on the far side. The gold glints after it lands last long enough for a heavy blow.",
			"I found a beak in the hull. Old Skarr is still using it for a needle.")
		GLOAM_FOE(TarAdmiral, Bram, "-9,-2 9,-2 4,5 -4,5 -9,-2|-6,-2 -6,-6 1,-6 1,-2|4,-2 4,-8 8,-8 8,-2|-8,9 -4,5 0,9 4,5 8,9",
			"A warship that walked home. There are six sets of muddy tracks up the side of Tar Wharf.",
			"Leave the row of fresh oil before the first mine catches. The last shot follows you, so save a step. A broadside rolls along the gun line one port at a time.",
			"Try telling a dockmaster his berth has got up and gone for a stroll.")
		GLOAM_FOE(EclipseTwin, Tobit, "o-2,0,6|o2,0,6|-2,-9 -2,-7|-2,7 -2,9|-9,0 -7,0|7,0 9,0|d1,0,1.4",
			"The sun goes by in one direction and the moon by the other. They meet at your shadow.",
			"Leave both hands on a diagonal when the sky dims. The next hand turns across that gap and a fresh shadow fixes on you. Take another step.",
			"An extra noon every day, and still nobody has time for lunch.")
		GLOAM_FOE(LastAurora, Orla, "-9,0 -6,-4 0,-5 5,-1 9,-4 8,0 9,4 5,1 2,4 -4,4 -9,0|d-5,-1,1|-6,-7 0,-9 6,-7",
			"A whale that carries its own night sky. Each time it dives, a little of the light stays on the water.",
			"Step back through the first wave. Watch the water under the next as it takes a charge. The last flash marks your new position. Near the end it burns.",
			"We put out every lamp on the shore. For a little while we had stars under the boat.")
		GLOAM_FOE(AshGunner, Bram, "o-3,2,5|-5,-3 2,-7 8,-4 3,1|o5,-5,3|d-3,2,1.6|-6,7 -8,9|0,6 3,9",
			"A small walking stove. It can put three hot coals through a door before you can shut it.",
			"At a distance, move off the round mortar mark. Up close, look for the gaps between three lines of fire.",
			"There are holes in every good apron I own.")
		GLOAM_FOE(ThornDrone, Orla, "o0,2,4|-4,0 -9,-3 -7,-7 0,-2 7,-7 9,-3 4,0|0,6 0,9|d-1,1,0.8|d1,1,0.8",
			"The little ones have not learned to spin silk. They have already learned to aim.",
			"Step aside from the short dart. When a drone pulls its wings tight and shows a circle, back away from the spines.",
			"There is a lovely hum in the orchard. Best heard from the other bank.")
		GLOAM_FOE(RimeOarsman, Pell, "o-3,-5,3|-6,5 -5,-1 0,-1 2,5 -6,5|6,-9 6,3|4,2 8,2 8,9 4,9 4,2",
			"Frost along the blade of the oar marks the edge of the ferry lane. The oarsman makes room for a passenger by sweeping the landing clean.",
			"Leave the straight wake and get behind the raised oar. A blow from the front loses much of its force while the oarsman prepares to swing.",
			"I have seen him turn a boat in a space no wider than my coat.")
		GLOAM_FOE(GiltDecoy, Tobit, "o0,-3,6|0,-7 4,-3 0,1 -4,-3 0,-7|-6,0 0,9 6,0|d0,-3,1",
			"An enormous coin with a very small purse. It calls the other things in the market to share your wealth.",
			"Break it before the bell rings. The call restores its friends and speeds them up. Two thrown coins leave a narrow gap down the middle.",
			"You can tell a false coin by the sound. This one shouts.")
		GLOAM_FOE(WireMite, Bram, "o0,0,5|o0,0,2|-4,-3 -8,-5 -9,-3|-5,0 -9,0|-4,3 -8,5 -9,7|4,-3 8,-5 9,-3|5,0 9,0|4,3 8,5 9,7",
			"A screw with feet and a taste for thunder. The coil on its back fills with light before it jumps.",
			"Walk out of the landing ring. When a mite gets close it empties the whole coil around itself.",
			"I spent a week chasing a loose screw. Then the screw began chasing me.")
		GLOAM_FOE(PaperKite, Orla, "0,-6 9,-9 6,2 0,5 -6,2 -9,-9 0,-6|0,-6 0,5 3,9|-8,-5 -3,-2|8,-5 3,-2",
			"A strip of a weather chart has escaped its binding. When it flies past you can still read the word fair.",
			"The three leaves come back. Move between their lines and stay clear until the return pass. Get too close and it folds up with a snap.",
			"The library charges a penny a day for a late return. I wonder who owes for this one.")
		GLOAM_FOE(BoneLancer, Marrow, "o-3,-5,3|-6,3 -5,-1 0,-1 0,3 -6,3|-5,3 -7,9|-2,3 1,9|-3,2 8,-6|3,-5 9,-8 6,-2",
			"A soldier carved from one long bone. It has polished the point of its lance on the floor of the flats.",
			"Sidestep the wide joust. During the next two seconds the lancer takes extra harm. At close quarters it thrusts without moving.",
			"His salute and his first thrust are very nearly the same thing.")
		GLOAM_FOE(TarLeech, Pell, "-8,1 -5,-4 2,-4 5,0 7,-3 9,-1 6,5 -4,6 -8,1|d-4,0,1|-7,3 -3,3|0,-3 1,5|d8,-5,1.5",
			"It lives in the cracks between the boards. The bead on its tail burns long after the tide comes in.",
			"Leave the puddle of pitch behind you. The bite pulls you close and mends the leech if it draws blood.",
			"When I light a match now I look down first.")
		GLOAM_FOE(SableMaw, Pell, "-9,0 -7,-4 -1,-3 4,-1 9,-5 8,3 5,5 0,6 -7,3 -9,0|d-5,-1,1|-9,1 -2,1",
			"Two ink barges vanished in the delta. The watch found a single white tooth wedged in a mooring post.",
			"A long lunge scatters pairs of ink pools. A second bite closes on the original target. Hit the keeper while it flashes gold for 30% extra damage.",
			"I asked how wide the jaws were. The boatman pointed at the bridge.")
		GLOAM_FOE(FacetWarden, Bram, "0,-9 6,-5 9,1 3,8 -3,8 -9,1 -6,-5 0,-9|-6,-5 6,-5 0,8 -6,-5|d0,-1,1",
			"An auger made to cut opal keeps boring long after the last miner clocked out.",
			"Four cuts trace a diamond. Crystal strikes the center, then follows each marked footfall. Hit the keeper while it flashes gold for 30% extra damage.",
			"You hear it through the soles of your boots first.")
		GLOAM_FOE(GaleRook, Orla, "-9,-5 -4,-4 0,-1 4,-4 9,-5 7,1 4,4 1,3 0,8 -2,3 -6,3 -9,-5|d0,-4,2",
			"The storm bird ties its nest together with rigging stripped from ships. Its song sounds like rope under strain.",
			"Ropes pull past in pairs. A lightning bolt crosses the space between them. Hit the keeper while it flashes gold for 30% extra damage.",
			"Every nest needs a little string. Surely not the whole mainsail.")
		GLOAM_FOE(RootGovernor, Tobit, "o0,0,6|o0,0,2|-7,-8 0,-6 4,-9|-7,8 0,6 6,9|-8,0 8,0",
			"The mill learned the sound of a tree falling. Soon it grew its own roots to reach the next one.",
			"A spinning blade cuts a widening spiral before the trunk slams near its feet. Hit the keeper while it flashes gold for 30% extra damage.",
			"A saw should know when to stop cutting.")
		GLOAM_FOE(CenserBear, Marrow, "o-5,-5,3|o5,-5,3|-8,0 -4,-5 4,-5 8,0 5,7 0,9 -5,7 -8,0|d-3,-1,1|d3,-1,1|o0,4,2",
			"Long winters have frozen the incense in its chains. The bear wakes when the temple doors start to thaw.",
			"Heavy paw prints alternate left and right. The censer trails a smaller frost patch behind each step. Hit the keeper while it flashes gold for 30% extra damage.",
			"There was a cub in that coat when I was a girl.")
		GLOAM_FOE(TideEmpress, Orla, "-8,-6 -4,-2 0,-8 4,-2 8,-6 6,2 -6,2 -8,-6|o0,5,3|d0,-2,1",
			"Her courtiers promised that the throne would stay dry. She still summons them at every tide.",
			"Each receding tide leaves a gap. The crest of a golden crown then strikes either side of the throne. Hit the keeper while it flashes gold for 30% extra damage.",
			"The pearl in her crown is always wet on one side.")
		GLOAM_FOE(BellDiver, Pell, "o0,-6,2|-7,4 -5,-2 0,-4 5,-2 7,4 9,7 -9,7 -7,4|o0,0,2",
			"A diving bell went down into the ballroom. It came back walking, with the air line tied in a knot.",
			"The cracked diving bell lands at your feet. Move through the splash into the center and watch for the last pressure vent. Hit the keeper while it flashes gold for 30% extra damage.",
			"I held the line until my hands bled.")
		GLOAM_FOE(TangleHart, Marrow, "-9,-9 -7,-3 -3,0 -3,6 0,9 3,6 3,0 7,-3 9,-9|-8,-5 -4,-6 -3,-9|8,-5 4,-6 3,-9|d0,3,1",
			"The kelp forest has one moving tree. Small crabs live between the tines of its crown.",
			"The hart charges between its antlers. Each branch then forks out from the last. Hit the keeper while it flashes gold for 30% extra damage.",
			"You can tell how old it is by the rings in its shadow.")
		GLOAM_FOE(PistonDrake, Bram, "-8,-2 -2,-7 5,-3 9,3 3,5 -4,4 -8,-2|-1,-6 -3,-9 2,-7|o-2,-1,2|3,0 8,3",
			"Sailors fed the engine scraps of iron. It grew a wing for every furnace they opened.",
			"Flames fan out from a hollow throat. Two hot cinders seal the far exits. Hit the keeper while it flashes gold for 30% extra damage.",
			"Drakes have a way of making a stoker redundant.")
		GLOAM_FOE(GlassScorpion, Tobit, "-8,-6 -6,-1 -3,0 0,4 6,2 9,-2 7,-7 4,-7 2,-4|d5,-5,1|o-4,3,2|-8,6 -5,4 -1,8",
			"The curve of its tail makes a fine lens. The drop at its point will etch stone.",
			"Two pincers snap inward in pairs. One last venom sting tracks you. Hit the keeper while it flashes gold for 30% extra damage.",
			"I saw my reflection in all six eyes.")
		GLOAM_FOE(MoonHarvester, Orla, "7,-8 0,-9 -7,-6 -9,1 -6,7 1,9 8,6 1,5 -4,0 -2,-5 7,-8|d4,0,2",
			"A mantis keeps the vault trimmed. Every month the moon grows back a little thinner.",
			"A sickle cuts a crescent around you. Its straight blade closes the back of the circle last. Hit the keeper while it flashes gold for 30% extra damage.",
			"Keep your fingers out of the starlight when it feeds.")
		GLOAM_FOE(BlackQuill, Pell, "-8,8 4,-7 9,-9 7,-2 0,4 -6,5 -8,8|-4,3 6,-6|-1,-2 0,1|o-6,8,1",
			"The ink of a thousand borrowed names runs through the black quill. The last page remains blank.",
			"The archivist draws horizontal and vertical strokes in staggered pairs. Walk into a square between them. Hit the keeper while it flashes gold for 30% extra damage.",
			"The one book I never want to sign.")
		GLOAM_FOE(WhiteCrucible, Bram, "o0,0,6|-6,0 6,0|0,-6 0,6|-8,-8 -5,-8 -4,-4|8,-8 5,-8 4,-4|-4,5 -6,9|4,5 6,9",
			"The white furnace burns ice. It needs a new valve every time it takes a breath.",
			"Water leaks from one valve after another. Frost fires out from the leak and away from the furnace. Hit the keeper while it flashes gold for 30% extra damage.",
			"That hiss means you have about a second.")
		GLOAM_FOE(SaltMatron, Marrow, "-9,0 -6,-5 5,-5 9,0 5,5 -6,5 -9,0|-8,1 -9,8 -5,6|8,1 9,8 5,6|d-2,-1,1|d2,-1,1",
			"Salt miners called her the first mother. Each crystal in her shell carries a whole tide.",
			"Rock spurs grow in parallel. Each fingertip bursts before salt gives way beneath the last mark. Hit the keeper while it flashes gold for 30% extra damage.",
			"Even the rust on my pick tastes of the sea.")
		GLOAM_FOE(OrchidHydra, Orla, "o0,-6,3|o-7,-3,2|o7,-3,2|0,-3 0,8|-7,-1 -4,4 0,8 4,4 7,-1|d0,-6,1",
			"Three flowers share a single root. A nectar moth can enter one mouth and emerge from another.",
			"Each hydra head plants a flower and spits at it. Poison blossoms linger after the stems land. Hit the keeper while it flashes gold for 30% extra damage.",
			"Cut a flower for the table and come home to three more.")
		GLOAM_FOE(SapphireJudge, Tobit, "0,-8 0,8|-8,8 8,8|-7,-5 7,-5|-7,-5 -9,1 -4,1 -7,-5|7,-5 4,1 9,1 7,-5",
			"When the court drowned the judge found a new jury among the oysters. No verdict has been overturned.",
			"Twin bands mark the witness stand. Jurors rise around it. A final hammer blow lands in the middle. Hit the keeper while it flashes gold for 30% extra damage.",
			"I would ask for a second opinion if the bench had a door.")
		GLOAM_FOE(BronzeAbbot, Bram, "o0,-8,1|-6,3 -4,-4 0,-7 4,-4 6,3 9,6 -9,6 -6,3|d0,8,1|0,-4 0,2",
			"Bronze bells hang from both wrists. The abbot counts each step until the last pilgrim catches up.",
			"Two ranks march past, then the bronze bell sounds down the aisle. More ranks and tolls follow each phase. Hit the keeper while it flashes gold for 30% extra damage.",
			"Twenty years in the foundry and I still know that note.")
		GLOAM_FOE(FlourTitan, Pell, "o0,1,7|o0,1,2|0,-9 0,-3|-5,-4 5,6|-5,6 5,-4|9,-5 5,-7",
			"For a hundred seasons the mill ground barley. After the last harvest it began grinding coal.",
			"Two stones roll inward along opposite edges. A bar of hot metal rakes the channel after them. Hit the keeper while it flashes gold for 30% extra damage.",
			"If the bread comes out black, do not light a match.")
		GLOAM_FOE(NightPorter, Tobit, "o-3,-4,5|d-3,-4,1|0,0 8,8|4,4 1,7|7,7 5,9",
			"The market closes at moonset. Its porter holds the only key to the exit until it opens again.",
			"A latch swings through a quarter turn. Leave the hinge before the lock drops. Hit the keeper while it flashes gold for 30% extra damage.",
			"He asked me to check my shadow at the door.")
		GLOAM_FOE(SpoolHound, Bram, "-7,-7 -2,-4 2,-4 7,-7 6,2 0,8 -6,2 -7,-7|o0,0,4|d0,4,1|-8,3 -4,6",
			"The loom reels in its hound after each chase. Loose wire winds itself back around the spindle.",
			"A charging hound pulls wire across its path. Return sparks travel down each strand on a delay. Hit the keeper while it flashes gold for 30% extra damage.",
			"Let the dog run. Watch the leash.")
		GLOAM_FOE(RoyalDrone, Pell, "o0,0,5|o-6,-4,3|o6,-4,3|-5,-1 5,-1|-5,2 5,2|-2,5 0,9 2,5",
			"Even a queen steps aside for this one. It carries a whole summer of honey under its wings.",
			"The drone flings wax on the ground and lights it. A last drop falls where you stand. Hit the keeper while it flashes gold for 30% extra damage.",
			"All the smoke in the world cannot keep it out of a sweet shop.")
		GLOAM_FOE(FenOracle, Marrow, "o-5,-3,3|o5,-3,3|d-5,-3,1|d5,-3,1|-8,1 -5,7 5,7 8,1|-6,2 0,4 6,2",
			"The oracle carries lamps for the lost. Each one shines on a different possible future.",
			"Reed walls leave an opening that moves with the wind. The oracle predicts your last step. Hit the keeper while it flashes gold for 30% extra damage.",
			"I followed a light and met myself walking back.")
		GLOAM_FOE(IvoryCarver, Orla, "-8,-3 -7,-7 -1,-6 0,-3 1,-6 7,-7 8,-3 5,4 1,3 0,9 -2,8 -2,3 -6,4 -8,-3|d-3,-2,1|d3,-2,1",
			"A giant carves the likeness of every traveler into the bone flats. Most are no taller than a thumb.",
			"One heavy stroke lands. Carved splinters fan sideways from the point of impact. Hit the keeper while it flashes gold for 30% extra damage.",
			"I found my own little face in a pile of shavings.")
		GLOAM_FOE(KeeperOfDawn, Marrow, "o0,0,5|d0,0,2|-9,0 -6,0|6,0 9,0|0,-9 0,-6|0,6 0,9|-7,-7 -4,-4|7,-7 4,-4|-7,7 -4,4|7,7 4,4",
			"At the horizon a golden wheel turns once a day. The keeper stands between the spokes and lifts the sun.",
			"The sun burns low, then sweeps rays over the floor. Step into the dark hub and leave before its second pulse. Hit the keeper while it flashes gold for 30% extra damage.",
			"It is strange to see the other side of morning.")
		GLOAM_FOE(SiltSkater, Pell, "o0,0,3|-2,-1 -7,-7|2,-1 7,-7|-2,1 -8,6|2,1 8,6|0,3 0,9",
			"The skater can cross an ink pool without leaving a mark.",
			"Dodge its rush sideways. When it kicks away from you, take a gap between its three poisoned darts.",
			"I once tried to catch one with a tea strainer.")
		GLOAM_FOE(OpalCrab, Bram, "-6,-4 6,-4 8,3 0,8 -8,3 -6,-4|o0,0,3|-7,-1 -9,-8 -4,-6|7,-1 9,-8 4,-6",
			"An opal miner knows a live seam by the pincers that come out of it.",
			"Move behind its shell during the windup. The claws leave it exposed after they close. At range, stay between the two crystal lines.",
			"They pinch harder than the foreman.")
		GLOAM_FOE(RiggingWasp, Orla, "-9,-6 0,-3 9,-6 5,2 0,0 -5,2 -9,-6|o0,-5,2|0,0 0,8",
			"This wasp braids wind into lengths of rope.",
			"Its narrow cable pulls sideways. The four darts come as it flies off, with gaps between them.",
			"We gave it a piece of red ribbon. It took the sail.")
		GLOAM_FOE(VineSaw, Bram, "o0,0,5|o0,0,2|-9,-2 -4,-4 -2,-9|9,2 4,4 2,9|-9,3 -3,9|9,-3 3,-9",
			"A spinning saw has taken root in an engine log.",
			"Leave the round mark when its leaves spread. A straight line warns of its rolling attack. Hit it while the blade winds down.",
			"It prunes the hedge and then it prunes the fence.")
		GLOAM_FOE(RimeAcolyte, Tobit, "-7,8 -5,-3 0,-9 5,-3 7,8 -7,8|o0,-2,2|-3,3 3,3",
			"The acolyte breathes out a hymn in little clouds of frost.",
			"Interrupt the hymn if you can. It heals and quickens nearby foes. The frost seal leaves a smaller patch behind.",
			"Everyone knows the second verse. Nobody can sing it without shivering.")
		GLOAM_FOE(PearlGuard, Marrow, "-8,-5 0,-8 8,-5 6,3 0,9 -6,3 -8,-5|o0,-1,3",
			"A pearl guard moves at every flick of the empress's wrist.",
			"Dodge the shield and strike from behind. The three short spear lines meet at the guard's hands.",
			"The pearls belonged to the first sailors to go missing.")
		GLOAM_FOE(DepthCharge, Pell, "o0,0,6|d0,0,3|-7,-7 -4,-4|7,-7 4,-4|-7,7 -4,4|7,7 4,4",
			"A round iron mine hops on four brass feet.",
			"Walk out of the splash. If it swells in place, back away before the pressure plate bursts and then move in to hit it.",
			"We marked them on the chart. They moved.")
		GLOAM_FOE(Mossback, Orla, "-8,2 -5,-4 1,-5 7,-2 9,4 -9,4 -8,2|-5,-4 -7,-8 0,-5 4,-9 5,-3|-4,4 -5,8|5,4 6,8",
			"Soft moss blankets a stubborn animal with a heavy head.",
			"Step to one side of the headbutt. Two seed beds sprout at range, and both leave venom pools.",
			"Three ferns and an onion grew out of one I saw.")
		GLOAM_FOE(CoalWorm, Bram, "-9,2 -6,-2 1,-2 5,-5 9,-2 7,4 -1,6 -9,2|-5,-2 -3,5|0,-2 2,5|d6,-1,1",
			"A glowing worm feeds on the last coals under the grate.",
			"The worm spits three cinders at a time. When its back disappears, leave the round mark and watch for hot ground.",
			"The hole in the coal bin goes all the way to the sea.")
		GLOAM_FOE(StarMoth, Marrow, "-8,-6 -2,-4 0,2 2,-4 8,-6 8,1 3,7 0,4 -3,7 -8,1 -8,-6|o-5,-1,1|o5,-1,1",
			"Travelers once mistook these moths for wandering stars.",
			"Two shards return the way they flew. Sidestep the dive and catch the moth as it lands.",
			"It flew into my lantern and stayed there all night.")
		GLOAM_FOE(InkSnail, Pell, "o-2,0,6|o-2,0,3|-8,6 5,6 9,1 6,-4 4,2|-5,0 -2,2 0,0|d7,-6,1",
			"A snail under a curled page eats words as it travels.",
			"Keep to the side of the ink spray. If the shell rocks backward, get out of the puddle it leaves behind.",
			"I put one on the rent book last spring.")
		GLOAM_FOE(ChoirMask, Tobit, "-7,-6 0,-8 7,-6 5,3 0,8 -5,3 -7,-6|d-3,-2,1|d3,-2,1|-2,3 2,3",
			"This mask still knows its part in the abbey choir.",
			"Sidestep the call. It quickens its allies, then two notes fall in line with you. Walk across their path.",
			"A fine tenor for a thing with no lungs.")
#include "GloamSeaPages.inl"
	}

	void Regions(TArray<FEntry>& Rows)
	{
		GLOAM_REGION(DrownedHalls, Orla, "-9,9 -9,-3 -5,-8 0,-3 0,9|0,-3 5,-8 9,-3 9,9|-10,6 10,6",
			"The upper rooms, where people danced, ate and quarreled before the water. The carpets still show where not to walk.",
			"Barrels and bookcases everywhere, and long rooms to use them in. A good place to learn that furniture is a weapon.",
			"I was married in the third hall. The clock there is right twice a day. We go down for one of them.")
		GLOAM_REGION(KelpGardens, Marrow, "-6,9 -7,3 -5,-2 -7,-9|0,9 1,3 -1,-3 1,-8|6,9 5,3 7,-3 5,-9|-9,9 9,9",
			"The hothouses. Somebody watered them once too often. Everything grows, and some of it grows toward you.",
			"What swells, bursts, and what bursts clears the way. Things that live here burn poorly and jolt well: everything is wet.",
			"Best soil in the world. I bring up a bucket now and then. I count my fingers after.")
		GLOAM_REGION(BoilerDeeps, Bram, "o0,1,7|-3,-5 -3,-10|3,-5 3,-9|o0,1,2.4|0,1 2,-1|-7,6 -10,9|7,6 10,9",
			"The boilers that kept the halls warm. They were never put out, only left alone, which is not the same thing.",
			"Vents blow on a beat. Learn it and let others stand on the grille. Fire sticks here, so bring a second plan.",
			"I started there as a boy. Forty degrees and the best bread in town. They baked it on number six.")
		GLOAM_REGION(GlassReef, Pell, "-8,9 -5,-4 -2,9|-2,9 1,-9 5,9|5,9 7,0 9,9|-10,9 10,9",
			"Glass that grew as coral does, one bright branch at a time. Beautiful, brittle and extremely sharp below the knee.",
			"Shards lie where you break things. Break them near others. Beams bend and shots split in here.",
			"I have been down once. Once. I looked, and then I had to learn grinding from the start.")
		GLOAM_REGION(StarVault, Orla, "0,-9 2,-2 9,-2 3,2 5,9 0,5 -5,9 -3,2 -9,-2 -2,-2 0,-9",
			"A cellar painted with the sky, so that the scholars could work on cloudy nights. Some of the stars have come loose.",
			"Rifts set you down elsewhere, and foes too. Look where one leads before you need to know.",
			"I checked it against the real sky. There is one star too many down there. It has moved since.")
		GLOAM_REGION(InkArchive, Orla, "-8,-7 0,-5 8,-7 8,7 0,9 -8,7 -8,-7|0,-5 0,9|-6,-2 -2,-1|2,-1 6,-2|-6,2 -2,3",
			"Every letter the town ever wrote, and all the ink it did not get round to using. The shelves are not steady.",
			"Tall shelves fall the way they are struck. Ink chills and hides hands in it, so choose your puddle.",
			"There are nine letters from me in there. Please do not read them to anybody.")
		GLOAM_REGION(FrostedPumps, Bram, "0,-9 0,9|-8,-5 8,5|-8,5 8,-5|-2,-7 0,-5 2,-7|-2,7 0,5 2,7",
			"The pumps that froze with their work half done. Ice on the floor, ice on the walls, ice in the tea.",
			"Ice carries you further than you meant, and them too. A foe that slides into a wall has had a lesson and a half.",
			"If one still runs, take your hat off. It has kept your boots dry since before you were born.")
		GLOAM_REGION(Town, Bram, "-10,9 -10,0 -6,-5 -2,0 -2,9|2,9 2,-3 6,-8 10,-3 10,9|-6,3 -6,6|6,1 6,4|-10,9 10,9",
			"Bellglass Town, dry under a dome of glass, with trams, lamps and tin people who greet you by a name that is not yours.",
			"Mind the rails and the lamps: the one runs over whatever stands there, the other tells the wardens. Both work for you as well.",
			"I had a stall on the square. They have a tin one of me there now. He sells more.")
		GLOAM_REGION(Maw, Tobit, "-10,-4 -5,-8 0,-9 5,-8 10,-4|-10,4 -5,8 0,9 5,8 10,4|-6,-7 -5,-2|0,-9 0,-3|6,-7 5,-2|-5,7 -4,3|5,7 4,3",
			"The Sleeper. You walked in by way of the mouth. It is warm, it is dim, and every so often the whole place breathes.",
			"The breath moves everything, so stand with it and not against it. What is soft here bounces, shots included.",
			"I dropped anchor on it for thirty years. A good holding ground, I always said. Never dragged once.")
		GLOAM_REGION(Salt, Tobit, "-10,9 -4,9 -4,4 2,4 2,-1 8,-1 8,-6|-8,-4 -3,-4 -4,-1 -7,-1 -8,-4|-5,-4 -5,-10|5,8 7,6 9,8",
			"The Salt Stair. The sea went out one evening and forgot to come back. Its ships still wait on the steps.",
			"White crust over a hole looks like white crust over nothing much. When it cracks, do not stand there to make sure.",
			"Wind from one side, always. Put it behind you before you throw anything you would not like to have back.")
		GLOAM_REGION(Rootwell, Pell, "-6,-10 -6,-3 -9,4 -8,10|0,-10 1,-2 -2,5 0,10|6,-10 5,-3 9,3 7,10|-6,-3 1,-2 5,-3|-3,1 3,1",
			"The Rootwell. Something up there was thirsty, and it has been reaching down ever since. Three floors of roots so far.",
			"Its doors grow shut and grow open again. Listen for the creak and you know which way it is about to change its mind.",
			"The pale buds heal a scratch. I have asked them how. They are shy.")
		GLOAM_REGION(AshQuay, Tobit, "-10,6 10,6|-8,6 -8,-2 -3,-2 -3,6|1,6 1,-7 5,-7 5,6|3,-10 8,-9|d-2,-6,1.5",
			"Ash Quay. The night boats sold coal by the bucket. Nobody told the boilers that the last boat had sailed.",
			"Steam vents blow you off your feet. Later, look for bubbles where the ink hands wait. The watch has a set route through the ash.",
			"Burned a hole straight through a perfectly good boot here. Every step after that squeaked.")
		GLOAM_REGION(PearlCourt, Pell, "o0,-2,5|-10,-2 -8,6 0,9 8,6 10,-2|-7,1 0,7 7,1|d-2,-4,1",
			"Pearl Court. Every petitioner had to leave a pearl. Here and there you can still see the floor.",
			"Keep moving as the rifts open. A death beside a crystal can send shards into the crowd. Stand back before the last blow.",
			"The oldest pearls hold a little daylight. I have one sewn into my reading cap.")
		GLOAM_REGION(BlackOrchard, Marrow, "-8,8 8,8|0,8 0,-5|-9,-5 -6,-8 0,-5 5,-9 9,-5|-7,0 -3,3 0,3 6,-2|d-6,-3,1.6|d5,-6,1.5",
			"Black Orchard. Nets cover the trees from root to crown. Something on the other side wants the fruit very badly.",
			"A snare catches whoever treads on it. Draw a pack over the leaves, then cut the curtain while they are held.",
			"Picked one for the walk home. There was another tree in my pocket by supper.")
		GLOAM_REGION(WhiteFerry, Tobit, "-10,2 10,2 6,7 -6,7 -10,2|0,2 0,-10 7,-6 0,-2|-10,10 -4,9 3,10 10,9",
			"The White Ferry. When the strait froze over, they put runners on the hull and charged twice the fare.",
			"Icicles warn you from above. Keep one way clear to the side. When the deck ices over, turn before you reach the rail.",
			"When I was a lad it cost a penny. That included the hot brick.")
		GLOAM_REGION(BrassAbbey, Bram, "-9,7 -7,4 -6,-4 -3,-7 3,-7 6,-4 7,4 9,7 -9,7|0,-7 0,-10|d0,9,1.5|-4,4 4,4",
			"Brass Abbey. It once took six brothers and a pair of oxen to wind the bell. The oxen have long gone home.",
			"Walk away from a rift as soon as it forms. On a day of stillness leave the brass guards sleeping until the choir is down.",
			"There's a split in the lip you could fit your arm through. Still rings true.")
		GLOAM_REGION(MoonMarket, Orla, "-9,9 -9,0 9,0 9,9|-10,0 -7,-5 7,-5 10,0|-5,1 -5,8|4,1 4,8|o0,-8,2",
			"Moon Market. The price here changes with the moon. The stalls open at dusk, even if the shutter bolts are on your side.",
			"Hands slap up through the ink. Let the guards come to you through the spill. In the dark a lamp buys a full minute of light.",
			"There are six stalls on my survey. A seventh paid its fee this afternoon.")
		GLOAM_REGION(CoralGrave, Pell, "-8,9 8,9|0,9 0,-9|-8,-4 -8,1 0,3 7,0 7,-5|-4,-8 -4,-3 0,-1 4,-4 4,-9",
			"Coral Grave. They buried their dead beneath white stones. The stones put down roots and turned red.",
			"Crystal bursts and snares hurt your pursuers too. When the reef sings, a single Volt strike can reach several crystals.",
			"The branches grow in rings. It takes eight winters to cover a name.")
		GLOAM_REGION(StormLoom, Bram, "-9,-7 9,-7|-9,7 9,7|-7,-10 -7,10|7,-10 7,10|2,-8 -4,0 1,0 -2,8 5,-2 1,-2 2,-8",
			"The Storm Loom. Sailcloth came off these spindles with the wind already in it. They kept the lightning for themselves.",
			"Red pressure valves quiet the vents for ten seconds. When the ice melts, use Volt along the wet ground and stay clear of its path.",
			"One thread on a weather vane will give you a week's warning.")
		GLOAM_REGION(PaleLibrary, Orla, "-9,7 -9,-5 -4,-8 -4,7 -9,7|-2,7 -2,-9 3,-9 3,7 -2,7|4,-5 7,-6 10,6 7,7 4,-5|-10,9 10,9",
			"The Pale Library. The librarians scrubbed every page clean to keep the stories from escaping. A little ink remained between the boards.",
			"A wobbling shelf gives you time to move. Keep walking past the ink bubbles and watch overhead for falling ice.",
			"If you warm a page over a lamp you can read the last line.")
		GLOAM_REGION(Hive, Marrow, "-9,-4 -5,-9 2,-9 6,-4 2,1 -5,1 -9,-4|-5,1 -9,6 -5,10 2,10 6,6 2,1|6,-4 10,-4|6,6 10,6",
			"The Honeycomb. A cell for each of the old queen's children. Wax still dribbles from the nurseries.",
			"Walk the dry edges to avoid snares. When the wax runs, it will hold your pursuers and take a flame. Leave before it fills again.",
			"We sold it in tins. The tins walked off the counter in the night.")
		GLOAM_REGION(StarPrison, Orla, "o0,0,9|-6,-7 -6,7|6,-7 6,7|-1,-5 1,-1 5,0 1,1 0,5 -2,1 -5,0 -1,-1 -1,-5",
			"Star Prison. The wardens counted the sky at roll call. When a star went missing they locked the doors from the outside.",
			"Standing still invites a rift. Follow behind a moving searchlight. Where a star has fallen, wait for the fire to die before taking the treasure.",
			"It is a dreadful place to take a bearing. Nothing holds still.")
		GLOAM_REGION(EmberMill, Bram, "o0,0,3|-10,-3 -5,-8 0,-4 0,-3|3,-10 8,-5 4,0 3,0|10,3 5,8 0,4 0,3|-3,10 -8,5 -4,0 -3,0",
			"Ember Mill. Paper by day and charcoal by night. A careless miller once swapped shifts and left the wheel running.",
			"Listen for rising steam. Work a valve if the needle is high. Three stout hits will shift a bank of soot from the passage.",
			"I made the iron teeth. Those little ones in the drain are somebody else's.")
		GLOAM_REGION(LanternFen, Tobit, "-4,-5 4,-5 5,4 -5,4 -4,-5|-5,-5 0,-10 5,-5|-6,6 6,6|0,6 0,10|-9,9 -8,-2|8,9 10,0|d0,0,1.5",
			"Lantern Fen. The lights were set to lead the mail boat home. The reeds learned the trick before the second winter.",
			"A glowing lamp will slow a hound. Watch for leaves closing underfoot, and keep a lane open when the reeds run dry enough to burn.",
			"You can always tell a real lantern. The handle is warm.")
		GLOAM_REGION(BoneFlats, Tobit, "-10,-6 -7,-9 -4,-7 6,4 9,4 10,7 7,10 4,8 -6,-3 -9,-3 -10,-6|-3,-3 5,6",
			"The Bone Flats. Sea giants came here in spring to shed their ribs. Salt has polished the oldest ones to mirrors.",
			"Lead a pursuer close to the splinters. Breaking something there sets them off. In the ribs a single shout can wake a whole line.",
			"Built a skiff out of three ribs. It kept trying to swim upriver.")
		GLOAM_REGION(EchoWells, Pell, "o0,3,6|o0,3,2|-9,2 -9,-6 0,-10 9,-6 9,2|-5,-5 5,-5",
			"Echo Wells. Each shaft answers to a different name. The deepest waits until you have forgotten the question.",
			"A rift grows under a patient listener. When the glass is singing, lead a crowd close before sending Volt through the crystals.",
			"I shouted down a well at twelve. It called me back on my wedding day.")
		GLOAM_REGION(NeedleSea, Pell, "-10,8 -6,-5 -4,8 1,-10 3,8 8,-6 10,8|-10,10 10,10|-8,4 -4,1|4,4 8,2",
			"The Needle Sea. In the cold months the waves freeze straight up. Slivers of last winter are still falling from the tips.",
			"Leave an icicle's shadow when the frost begins to fall. Step away before breaking anything near the splinters on shore.",
			"One of those points will cut a lens. I have to wait for a cold morning.")
		GLOAM_REGION(TarWharf, Marrow, "-9,8 9,8|-6,8 -6,-4 6,-4 6,8|-8,-7 8,-7 8,-4 -8,-4 -8,-7|0,-2 3,3 0,6 -3,3 0,-2",
			"Tar Wharf. Tar came up through the boards faster than the caulkers could barrel it. They charged the ships to tie up anyway.",
			"The bubbling hands can pin you over a vent or beside a burning pool. Cross the pitch as soon as a fire dies. It wells up again.",
			"One barrel came back empty with a perfectly good hat inside.")
		GLOAM_REGION(TideClock, Orla, "o0,0,9|0,-7 0,0 6,2|-9,-1 -6,-1|0,6 0,9|6,-1 9,-1|-7,4 -3,3 1,5 6,4",
			"The Tide Clock. The long hand counts floods. The short one counts the ships that came back.",
			"A still brass sentry wakes when struck. During flood hour let a current carry you clear of a rift. Give the sweeping light room to pass.",
			"The small hand went backwards yesterday. I have sent for another chart.")
		GLOAM_REGION(LastLight, Bram, "-10,7 10,7|-7,7 -6,2 -3,-1 3,-1 6,2 7,7|0,-4 0,-10|-5,-3 -9,-7|5,-3 9,-7|-9,2 -6,3|6,3 9,2",
			"Last Light. A pane from the first lighthouse stands on every island. At sunrise the whole chain used to burn gold.",
			"Foes shy from the lit lamps. When the sun falls, wait outside the ring until the flame dies. It leaves more than hot glass.",
			"My father worked the lamp here. That first flash in the morning was for us.")
		GLOAM_REGION(SableDelta, Tobit, "-10,8 -6,1 -1,-1 0,-8|9,8 5,1 1,-1 0,-8|-7,8 -3,4 0,4 3,8|-6,-3 -7,-8|-7,-5 -10,-6|6,-3 7,-8|7,-5 10,-6",
			"The Sable Delta. There were three mouths to the river when I last took soundings. The skaters cut a fourth through a rice field.",
			"Lead the skaters into pools of ink. Cross the mud banks with three blows, or ride a current around them.",
			"Should have known what the survey would cost us. Every line I drew on the chart appeared in the mud.")
		GLOAM_REGION(OpalMine, Marrow, "-9,-3 -4,-8 5,-8 10,-3 0,9 -9,-3 10,-3|-4,-8 -3,-3 0,9 4,-3 5,-8|-3,-3 0,-8 4,-3",
			"Opal Mine. The cutters liked to sit at the mouth of the shaft and trade away the colours they could see in a stone.",
			"When the vein sings, strike a crystal and listen for its neighbours. A rolling beam means the saw is still turning.",
			"I had a blue as deep as a well. Traded it for half a pie and a long walk home with the baker.")
		GLOAM_REGION(CrowsNest, Bram, "0,9 0,-10 8,-8 0,-6|-9,-2 9,-2 6,3 -6,3 -9,-2|-6,-2 -4,3|6,-2 4,3|-3,4 -5,10|3,4 5,10|-4,7 4,7",
			"Crow's Nest. The sound of the watch passing a warning used to come down the line of ships long before a storm.",
			"A call carries far in a squall. Look for a lamp to light if the watch has gone dark. Give a fallen star time to cool.",
			"Three bells for a storm. Four for a wreck. One for me to get down from there before my mother saw.")
		GLOAM_REGION(VerdantEngine, Orla, "-8,7 -8,0 -4,-4 2,-4 6,0 6,6 2,9 -5,9 -8,7|-4,4 -1,1 2,4 -1,7 -4,4|-1,4 -1,-5 3,-10 9,-10 6,-6 -1,-5|-8,-6 -4,-6 -1,-3",
			"The Verdant Engine. A sapling wedged in a broken axle. A year later the mill began to turn. Nobody has fed the boiler since.",
			"Cut through green leaves. Give dry ones a wide berth if there is a flame about. Turn a valve to quiet the traps.",
			"We marked a leaf with chalk. It went round six times and came back a flower.")
		GLOAM_REGION(RimeTemple, Pell, "-8,9 8,9|-6,6 6,6|-5,6 -5,-1|5,6 5,-1|-9,-2 -3,-5 0,-9 3,-5 9,-2 -9,-2|-2,2 2,2 0,5 -2,2|0,-1 0,2",
			"Rime Temple. Little gold slips descend from the rafters. The keeper wrote each name twice and burned one copy in a bowl of ice.",
			"Turn before you reach the end of an icy stair. When the ice thaws, draw a crowd onto the water before casting Volt.",
			"I have found the other copy of my name. I wish the keeper were here to tell me what that means.")
		GLOAM_REGION(SunkenThrone, Marrow, "-9,-7 -5,0 0,-8 5,0 9,-7 7,5 -7,5 -9,-7|-8,2 8,2|-10,9 -6,7 -2,9 2,7 6,9 10,7|d0,0,1.1",
			"The Sunken Throne. The petitioners stood on the shore with their cases sewn into scraps of lace. The sea kept every one.",
			"Look for open chambers as the tide retreats. Little enemies struggle in the flood. The tall guards will wade right through.",
			"One bit of lace caught on my sleeve. All it said was please.")
		GLOAM_REGION(WhaleRoad, Marrow, "-10,1 -7,-4 -1,-5 5,-1 10,-6 8,-1 10,3 5,1 0,6 -7,6 -10,1|d-6,0,1|-1,-5 -3,-10|0,-5 3,-9",
			"The Whale Road. For nine days every year the people here took in their lines and let the biggest travelers through.",
			"A flooded road favours tall enemies. Wading just far enough to draw the small ones into the water buys you room to turn.",
			"A whale could tell which of us had brought the good apples.")
		GLOAM_REGION(CopperMarsh, Bram, "-8,9 -5,2 -7,-6|0,9 2,3 0,-8|8,9 6,0 8,-5|o-7,-6,3|o0,-7,3|o8,-5,2|-10,8 10,8",
			"The Copper Marsh. A fourth of each copper penny went back into the wet ground. Two summers later a reed sprang up.",
			"Be careful with a stray spark when oil wells up between the stalks. Let a pursuing pack pick its way across the spill first.",
			"I put down a silver piece once. A snail made off with it.")
		GLOAM_REGION(MirrorDock, Orla, "-9,-8 -9,6 9,6 9,-8 -9,-8|0,-7 0,6|-6,3 -3,-4|6,3 3,-4|-5,10 5,10",
			"Mirror Dock. Ships tied to this wharf in pairs. Only one of each pair came in under its own power.",
			"If the air turns white, you may spot a pursuer by the glow of a nearby crystal. Move before it reaches your reflection.",
			"I put two docks on the map and made one of them very faint.")
		GLOAM_REGION(KilnBay, Bram, "-8,8 -8,0 -4,-5 -4,-9 4,-9 4,-5 8,0 8,8 -8,8|-3,8 -3,2 0,0 3,2 3,8|d0,5,1",
			"Kiln Bay. A potter could tell a bowl fired before the flood by the bubbles. Each tiny one held a breath of dry air.",
			"A valve will give you a short reprieve when the vents are under pressure. Use that time to cross a room or get behind a gunner.",
			"The blue bowls were for weddings. Our crew ate stew out of them.")
		GLOAM_REGION(PoppyBanks, Marrow, "o-4,-4,4|o4,-4,4|o0,2,4|d0,-2,2|0,5 0,10|-7,6 0,9 7,5",
			"The Poppy Banks. Every flower follows the nearest pair of closed eyes, even after it has been cut.",
			"The seed haze blurs the view on both sides. Pull one enemy into the clear before going in after the others.",
			"My gran used a single petal to put the cat to sleep on wash day.")
		GLOAM_REGION(CompassCourt, Pell, "o0,0,8|0,-11 3,-1 0,11 -3,1 0,-11|-11,0 -4,0|4,0 11,0|d0,0,1",
			"The Compass Court. The magistrates would accept a map as evidence. The needle on the stone floor gave its own account.",
			"When the brass comes to a standstill, leave it that way. Avoid throwing a wide spell until you have a clear route out.",
			"My needle went round and round. The court found me guilty.")
		GLOAM_REGION(MothBelfry, Tobit, "-8,6 -5,2 -5,-4 0,-9 5,-4 5,2 8,6 -8,6|o0,8,2|-5,-2 -10,-5 -9,1 -5,2|5,-2 10,-5 9,1 5,2",
			"The Moth Belfry. Every bell wears a layer of silk as thin as skin. A visitor can feel the hour pass under a fingertip.",
			"When a single sound rouses the flock, fight at a bend. Their numbers matter less when only the first few can reach you.",
			"I once heard a bell ring straight through its cocoon.")
		GLOAM_REGION(CandleDrift, Orla, "-5,-1 -5,6 5,6 5,-1 -5,-1|0,-1 -3,-4 0,-10 3,-4 0,-1|-10,5 -6,9 6,9 10,5",
			"The Candle Drift. Families launched a little boat of wax for every missing sailor. Each flame lasted the length of a voyage.",
			"A lamp you relight in darkness burns for a minute. Scout ahead and remember the way back to its pool of light.",
			"A few of these have been out longer than I have.")
		GLOAM_REGION(JettyNine, Bram, "-9,9 -4,-8 8,-8 -4,-1 1,9|-6,-4 4,-8|8,-8 8,0 5,2 6,5 9,5|-10,9 4,9",
			"Jetty Nine. Eight cranes bowed to the storm. The last lifted the sunken courthouse one stone at a time.",
			"Oil returns after it burns away. Wait for a burst of flame to die before crossing between the loading platforms.",
			"A dockhand showed me where to tap the arm to make it sing.")
		GLOAM_REGION(EelRun, Pell, "-9,-8 -1,-8 4,-3 0,0 -6,0 -9,4 -6,8 4,8 9,4|d-6,-6,1|8,-9 5,-4 10,-4 6,1",
			"The Eel Run. Children used to lay a spoon across two rails and wait for the shoals. The spoon lit up bright blue.",
			"Volt can race down a line of crystals. Take a step out of the line before you cast, and look where the last spark will land.",
			"For years my spoon still gave a little kick at suppertime.")
		GLOAM_REGION(LilySteps, Marrow, "-10,8 -5,8 -5,4 1,4 1,0 8,0|1,0 -5,-3 -8,-9 -1,-7 1,0 4,-8 9,-9 7,-3 1,0|-2,-4 1,-10 4,-4",
			"The Lily Steps. The gardeners raised one terrace every time the tide reached the nursery. The youngest flowers now grow on the roof.",
			"Low water uncovers two chambers. Check the lower terraces before taking the stairs to the next floor.",
			"We used to ferry a frog up every spring. Now they go by themselves.")
		GLOAM_REGION(Sundial, Orla, "o0,1,8|-6,6 3,-9 3,6 -6,6|3,5 9,8|0,-10 0,-7|-10,0 -7,0|7,0 10,0",
			"The Drowned Sundial. When the last patch of sky vanished, the clockmakers hired a boy to walk round the dial with a lantern.",
			"A turning beam can dazzle a hunter too. Lure enemies across its path, then close the distance while their sight is poor.",
			"He was always early on his way home.")
		GLOAM_REGION(MarbleBaths, Pell, "-10,0 10,0 7,7 -7,7 -10,0|-6,7 -8,10|6,7 8,10|-6,-3 -4,-6 -6,-9|0,-3 2,-6 0,-9|6,-3 8,-6 6,-9",
			"The Marble Baths. The attendants left out warm robes and a clean cake of soap, even on the day the doors went under.",
			"Follow the edges of a flooded bath. The small swimmers have a harder time catching you in the shallows.",
			"My bath token still says I have eleven minutes left.")
		GLOAM_REGION(GullRookery, Tobit, "-10,0 -7,-3 -3,-2 0,2 4,-3 8,-4 11,-1|0,2 -1,6 3,7|o-2,7,2|-9,-7 -6,-9 -3,-7",
			"The Gull Rookery. The oldest gulls know the names of the captains who used to fling them scraps of fish.",
			"When feathers fill the air, wait for the flock to come within reach. The wind slows them on the way in.",
			"I heard my father's name called from the top of the cliff.")
		GLOAM_REGION(Fumarole, Bram, "-10,9 -4,2 -3,-2 3,-2 5,3 10,9 -10,9|-4,-4 -6,-6 -4,-10|0,-5 1,-8 0,-10|5,-4 7,-7 5,-10",
			"The Fumarole. The steam here heated a city. A bath, a laundry and six bakeries stood on a single pipe.",
			"When the ground runs a fever, fire hurts everyone. Give the hot spots a wide berth and draw pursuers across them.",
			"A loaf from the far end always tasted a little of soap.")
		GLOAM_REGION(SpindleWood, Marrow, "-2,10 1,4 -3,-1 2,-6 0,-10|3,10 -1,4 4,-2 -2,-7 0,-10|-1,4 -8,0 -9,-5|3,3 8,0 9,-5|-9,10 9,10",
			"The Spindle Wood. A straight branch fetches a fortune in the stalls here. Every one of them has been imported.",
			"Dry heaps carry fire from one to the next. Light the far end first and keep a way back to bare ground.",
			"My walking stick had turned into a corkscrew by dawn.")
		GLOAM_REGION(RubyFissure, Orla, "-8,-4 0,-9 8,-4 5,4 0,10 -5,4 -8,-4|-7,-4 7,-4|1,-9 -2,-2 2,0 -1,4 0,10",
			"The Ruby Fissure. A seam split a survey post in two. The marks still line up across a gap wide enough for a ship.",
			"Loose shards can slow the approach to a hidden room. Circle the outside of the seam until you have seen the pattern.",
			"I can still read the numbers on the other half.")
		GLOAM_REGION(PaperFleet, Tobit, "-10,2 -3,0 -5,-6 0,-3 5,-8 4,0 10,2 6,7 -6,7 -10,2|-10,2 0,5 10,2|-3,0 4,0",
			"The Paper Fleet. A letter from a sailor was folded into a boat and set on the water. Some found their way home.",
			"When shelves char and their books come loose, keep to the middle of the aisle. Look behind the stacks when it is safe.",
			"A short note sails best, I think.")
		GLOAM_REGION(Cistern, Bram, "-8,-10 -5,-4|8,-10 5,-4|-8,-4 8,-4 6,5 0,10 -6,5 -8,-4|-6,0 -3,-1 1,1 6,0|d0,5,1.5",
			"The Hanging Cistern. Every family took a turn hauling the great tank up from the well. One day the chain kept coming back dry.",
			"If a bell leaks, the flood follows. Cross the low passages while you can still take them at a run.",
			"I have counted a hundred links and never found the first.")
		GLOAM_REGION(CoralKilns, Marrow, "-3,9 -3,-9 1,-9 1,9|-3,4 -8,0 -8,-6|-8,-1 -11,-4|1,2 7,-1 7,-7|7,-2 10,-6|o0,8,2",
			"The Coral Kilns. The glass workers waited for a branch to grow into the shape of a cup before they fired it.",
			"When the vents start to hurry, find the valve and turn it. The quiet lasts long enough for a short crossing.",
			"Each cup grows its own little handle.")
		GLOAM_REGION(ReefHunt, Pell, "-7,9 5,-5 9,-9 8,-2 5,-5 -1,-6 9,-9|-7,9 -8,3 -2,0|1,1 6,6 10,2",
			"The Reef Hunt. A whaling crew lived here for three winters. On the fourth they cut every rope and walked away.",
			"The camp wakes quickly if a hunt is on. Ease through narrow passages and face a few at a time.",
			"I tied that knot. I remember how cold my hands were.")
		GLOAM_REGION(WindFarm, Orla, "o0,0,2|-1,-2 -4,-9 0,-10 1,-2|2,-1 9,-4 10,0 2,1|1,2 4,9 0,10 -1,2|-2,1 -9,4 -10,0 -2,-1",
			"The Sea Fans. A sailmaker wove the weather into these vanes. Green thread for the spring gales, white for the snow.",
			"Give stopped mechanisms space. A stray hit can start a brass machine just as you pass its reach.",
			"The pattern on the smallest sail is a forecast for tomorrow.")
		GLOAM_REGION(UrchinBed, Tobit, "o0,0,6|0,-6 0,-10|0,6 0,10|-6,0 -10,0|6,0 10,0|-5,-5 -8,-8|5,-5 8,-8|-4,4 -8,8|4,4 8,8|d0,0,2",
			"The Urchin Bed. An empty spine makes a whistle too high for a grown person to hear. All the little fish come at once.",
			"Watch how the crystals light up in the mist. A second glow behind you means someone has taken the other path.",
			"The littlest one had a whole family of fish under it.")
		GLOAM_REGION(AmberWake, Marrow, "-1,-10 6,-4 6,4 0,10 -7,5 -8,-3 -1,-10|0,5 0,-4|0,-2 -4,-5 -5,0 0,2 4,0 4,-4 0,-2|d0,-4,1",
			"The Amber Wake. Look closely at the honey-coloured coffins and you will see the wing cases still trembling.",
			"When lamps already burn along the path, use the light to get close. The patrols take longer to notice an intruder.",
			"I would leave the lid on, if I were you.")
		GLOAM_REGION(ChalkMaze, Orla, "-10,9 -10,-9 9,-9 9,8 -5,8 -5,-4 4,-4 4,3 0,3 0,0",
			"The Chalk Maze. The surveyors drew the plan of the tunnels straight on the floor. Their boots erased it before supper.",
			"A blocked passage takes three blows to clear. A mark on your map will help you find the same junction again.",
			"My white pencil was of little use here.")
		GLOAM_REGION(MoonPool, Marrow, "o0,0,9|4,-8 -1,-5 -3,0 -1,5 4,8|d5,0,1.3|-10,9 -5,8 0,10 5,8 10,9",
			"The Moon Pool. The watchers marked each eclipse with a cup of water drawn from the middle of the pool.",
			"A fallen star holds its prize until it cools. Walk the rim and come back for it once the fire is out.",
			"No matter how long they waited, there was always a sliver of light in the cup.")
		GLOAM_REGION(PumiceReach, Bram, "-9,-3 -3,-8 5,-7 9,-2 6,5 -5,6 -9,-3|o-3,-2,2|o4,1,2|d3,-4,1|-10,8 -5,9 0,8 5,9 10,8",
			"The Pumice Reach. The mines have a name and a home port. A strong enough current takes the whole quarry to sea.",
			"When the pumps start, check the flow before committing to a passage. A current can help you leave a fight in a hurry.",
			"This rock has seen more of the world than most sailors.")
		GLOAM_REGION(DyeWorks, Tobit, "-8,-4 8,-4 6,9 -6,9 -8,-4|-7,0 -3,2 1,0 6,1|0,-3 5,-10|d-3,-8,2",
			"The Dye Works. Every spring the tide went out blue and brought back an island full of indigo sheep.",
			"Ink slows both sides. Cast from the dry edge while the dyers struggle across a spill.",
			"I still have a pair of blue socks that started off brown.")
		GLOAM_REGION(SwordGarden, Pell, "0,-10 -3,-5 0,5 3,-5 0,-10|-5,5 5,5|0,5 0,10|-4,4 -9,0 -10,-5 -5,-2 -4,4|4,4 9,0 10,-5 5,-2 4,4",
			"The Sword Garden. An old duellist planted a bent blade under a willow. By autumn she had a crop of swords.",
			"A cut through a curtain also opens a line of sight for the enemy. Step to one side before the first volley.",
			"My favourite blade was still green at the tip.")
		GLOAM_REGION(Icebreaker, Bram, "-9,-5 0,-9 9,-5 5,3 0,8 -5,3 -9,-5|0,-9 0,8|-10,9 -5,6 -1,10 4,6 10,9",
			"The Icebreaker. A shipwright fitted the bow with teeth cut from an old gate. The hinges groan on cold nights.",
			"On a frozen deck, give yourself room to slide. The hunters are slower too, even when they swing.",
			"The finest door in my workshop went into those teeth.")
		GLOAM_REGION(ConchHall, Marrow, "o-1,0,8|-9,0 -5,-5 0,-5 4,-2 3,3 -1,5 -4,2 -3,-1 0,0|6,-3 10,-6 10,7 5,5",
			"Conch Hall. An apprentice carved the first shell horn and filled the spiral with her name. Three towns heard it.",
			"A sound in the hall may carry far enough to wake an entire room. Fight where the walls narrow and the exits are in sight.",
			"The last syllable came back a week later.")
		GLOAM_REGION(SharkTeeth, Pell, "-10,-3 -7,4 0,9 7,4 10,-3 5,0 3,-5 0,0 -3,-5 -6,0 -10,-3|-7,-9 -4,-5 0,-10 4,-5 7,-9",
			"The Shark Teeth. Each generation has added a tooth to the stone jaw above the gate. A few have teeth of their own.",
			"Small foes slow down in deep water. Larger ones keep pace, so make a dry retreat before they get too close.",
			"I remember when I could walk through that gap without ducking.")
		GLOAM_REGION(OysterBanks, Tobit, "-10,0 -7,-6 0,-9 7,-6 10,0 7,6 0,9 -7,6 -10,0|-9,0 -4,2 0,3 4,2 9,0|o0,-1,3",
			"The Oyster Banks. A picker could tell the age of a pearl by rolling it down the lid of a shell and listening.",
			"Watch for open cages as the tide retreats. Low water leaves two rooms exposed for anyone quick enough to reach them.",
			"I picked the crooked pearl. It makes the nicest sound.")
		GLOAM_REGION(ThunderHead, Bram, "-9,-3 -6,-7 -2,-6 1,-10 6,-8 7,-4 10,-2 8,0 -8,0 -9,-3|0,0 -4,5 0,5 -2,11 6,3 2,3 4,0",
			"The Thunderhead. Six roofers ran a wire down to the sea. Every window on the island lit at the first strike.",
			"If the frost melts, Volt runs through the water. Stand on the dry side of the line when you cast.",
			"The wire sang for a full hour after the storm passed.")
		GLOAM_REGION(GlassComet, Orla, "o-4,4,5|-9,3 -3,-9|0,7 9,0|-6,-1 4,-8|0,2 9,-7|d-4,4,1.2",
			"The Glass Comet. For three nights the sky was green enough to read by. The fragments still light the way to the crater.",
			"Watch for a sweeping beam while crossing open ground. Move behind it and let its glare catch the creatures ahead of you.",
			"I traced its route on the back of a letter and forgot to post it.")
		GLOAM_REGION(WorldAnchor, Orla, "o0,-7,3|0,-4 0,10|-6,-2 6,-2|-10,1 -7,6 0,10 7,6 10,1|10,1 5,4|-10,1 -5,4",
			"The World Anchor. The oldest chart ends at its ring. An older hand has pencilled a tiny arrow pointing through it.",
			"The anchor marks the far end of the chart. Once every regional seal has been earned, your final delivery includes three of each material.",
			"I drew the next page on the way back.")
	}

	void Places(TArray<FEntry>& Rows)
	{
		using namespace GloamFieldBook;
		GLOAM_OTHER(Place, Place::OilBarrel, "OilBarrel", Marrow, "-5,-8 5,-8 6,0 5,8 -5,8 -6,0 -5,-8|-6,-3 6,-3|-6,3 6,3|d0,0,1.2", "Oil Barrel",
			"Red band, smells of lamps. Strike it and it burns and bursts, and it does not take sides.",
			"Lead three of them past it and be the one who is not standing there.",
			"I sell the empty ones. They were not empty when I got them. Slow work.")
		GLOAM_OTHER(Place, Place::RollBarrel, "RollBarrel", Bram, "o0,0,7|o0,0,3|-9,9 9,9|-9,-4 -7,-6|-10,0 -8,-1", "Rolling Barrel",
			"Lies on its side and only waits for a direction. A blow gives it one.",
			"It rolls the way you strike, through everything. Corridors were made for it.",
			"My hoops. If one ever comes off, tell me where, and I will go and shout at it.")
		GLOAM_OTHER(Place, Place::BookTower, "BookTower", Orla, "-6,9 -6,5 6,5 6,9 -6,9|-5,5 -5,1 7,1 7,5|-7,1 -7,-3 5,-3 5,1|-4,-3 -4,-7 6,-7 6,-3", "Tower of Books",
			"Somebody meant to put these back. Strike it, and knowledge comes down away from you.",
			"It falls the way you hit it. Stand on the reading side.",
			"Please, not the green one. The green one is out of print. Oh well.")
		GLOAM_OTHER(Place, Place::InkVat, "InkVat", Orla, "-7,-6 7,-6 5,8 -5,8 -7,-6|-7,-6 -9,-8|7,-6 9,-8|-6,-1 -2,1 2,-1 6,1", "Vat of Ink",
			"Tip it over and the floor turns black and cold. Whoever stands in it finds walking a serious subject.",
			"Slow first, strike after. A crowd in ink is a queue.",
			"Eight hundred letters in each. Or one, from my aunt.")
		GLOAM_OTHER(Place, Place::IceBlock, "IceBlock", Bram, "-7,-4 0,-8 7,-4 7,5 0,9 -7,5 -7,-4|-7,-4 0,0 7,-4|0,0 0,9", "Block of Ice",
			"Heavy, smooth, and easily persuaded. One good blow and it is on its way.",
			"It slides until a wall says no. Everybody on that road should have moved.",
			"There is a man's lunch in one of them. Cheese, I think. He never came back for it.")
		GLOAM_OTHER(Place, Place::Chandelier, "Chandelier", Pell, "0,-10 0,-4|-8,0 -4,3 4,3 8,0|0,-4 -8,0|0,-4 8,0|d-8,-2,0.9|d8,-2,0.9|d0,1,0.9", "Chandelier",
			"Hangs by one rope, which is tied to a cleat, which somebody can reach. You, for example.",
			"Look for the shadow it throws, wait until that is full, then let go.",
			"Two hundred and six drops. I ground each one. You may drop it. Once.")
		GLOAM_OTHER(Place, Place::VoltCoil, "VoltCoil", Bram, "-3,9 -3,5 3,5 3,9|0,5 0,-3|-3,3 3,1|-3,0 3,-2|o0,-6,2.4|4,-7 7,-9 7,-6 10,-8", "Volt Coil",
			"Hums, glows, and then hands it to everybody in the ring. Struck, it does so early.",
			"The hum is the warning. Wet feet carry it further, theirs as well as yours.",
			"It kept the lamps alight in the whole east wing. It still tries. The lamps are gone.")
		GLOAM_OTHER(Place, Place::Vent, "Vent", Bram, "-8,8 8,8|-6,8 -6,5 6,5 6,8|-4,2 -5,-2 -3,-5 -4,-9|0,2 -1,-2 1,-5 0,-9|4,2 3,-2 5,-5 4,-9", "Steam Vent",
			"A grille that breathes in, and then, after a polite pause, out. Hot.",
			"Count its breath once. After that it works for you: hold them there until it sneezes.",
			"Never whistle back at one. It is not superstition. It is valves.")
		GLOAM_OTHER(Place, Place::Lift, "Lift", Marrow, "-7,4 7,4 7,6 -7,6 -7,4|-7,4 -7,-9|7,4 7,-9|0,2 0,-6|-3,-3 0,-6 3,-3", "Lift",
			"Up, if you pull the lever. Everything standing on the plate comes along, asked or not.",
			"It throws, and what goes up comes down. Pull the lever when they are on it and you are not.",
			"Goods only, says the sign. I have always felt included.")
		GLOAM_OTHER(Place, Place::TurnLight, "TurnLight", Pell, "o-4,0,3|-4,3 -6,9 -2,9 -4,3|-1,-1 9,-6|-1,1 9,6", "Turning Light",
			"A lens on a post. Turn it, and whoever the beam finds stands blinking and soft for a while.",
			"Root them in the light, then strike. They take more harm while they are dazzled.",
			"One of mine. One of mine. Clean it if you pass. With the soft cloth.")
		GLOAM_OTHER(Place, Place::Fountain, "Fountain", Marrow, "-9,4 9,4 6,9 -6,9 -9,4|0,4 0,-3|0,-3 -4,-7 -6,-2|0,-3 4,-7 6,-2", "Fountain",
			"Clean water, for once. Drink, and a good part of what they did to you is undone.",
			"It works a single time. Leave it for the end of the fight, not for the start of a thirst.",
			"There are coins in it. I am told that is luck. I am told many things. There were coins in it.")
		GLOAM_OTHER(Place, Place::Organ, "Organ", Orla, "-8,8 -8,-4|-5,8 -5,-7|-2,8 -2,-9|2,8 2,-9|5,8 5,-7|8,8 8,-4|-9,8 9,8", "Organ",
			"One chord is left in it. Pull the stop, and everybody close by holds still to listen.",
			"Two and a half seconds is a long time if you spend it well. Gather them first, then play.",
			"It needs tuning. So does everybody who stood near it.")
		GLOAM_OTHER(Place, Place::Globe, "Globe", Orla, "o0,-1,7|-7,-1 7,-1|0,-8 -3,-1 0,6|0,-8 3,-1 0,6|-4,9 4,9|0,6 0,9", "Globe",
			"Spin it, and it shows the floor you stand on: what lies near is drawn on your map.",
			"Turn it early. A map is best before one is lost.",
			"I made the big one in the hall. There is a small harbor on it with a light. Look closely.")
		GLOAM_OTHER(Place, Place::Snare, "Snare", Marrow, "-9,5 -5,-1 -2,5 1,-1 4,5 7,-1 9,5|-9,5 9,5|o0,8,1", "Snare",
			"Weed or jaws, depending on the floor. It holds whoever steps in, and holds well.",
			"It is as glad of them as of you. Step around it, and let the ones behind you find it.",
			"Mine. I mean, I found it. I mean, watch your feet.")
		GLOAM_OTHER(Place, Place::Shards, "Shards", Pell, "-8,8 -5,-2 -3,8|-2,8 1,-7 3,8|4,8 7,0 9,8", "Shards",
			"Broken glass, point upward. It asks for a price for every step.",
			"Push them over it. It takes the same price from everybody and gives no credit.",
			"Do not sweep it up. I sort it by color. There are three blues.")
		GLOAM_OTHER(Place, Place::Rift, "Rift", Orla, "0,-9 -3,-3 1,0 -2,5 0,9|0,-9 4,-3 5,2 2,6 0,9|-7,-4 -9,-7|8,5 10,8", "Rift",
			"A seam in the floor of the star cellar. It pulls, it bites, and it does not say where the rest went.",
			"Everything near it leans toward it. Help it a little.",
			"I dropped a pencil into one. It came back on Tuesday, sharpened.")
		GLOAM_OTHER(Place, Place::InkHand, "InkHand", Orla, "-6,9 -5,0 -7,-6|-5,0 -2,-9|-3,0 1,-9|-1,1 5,-7|0,4 7,-1|0,4 1,9", "Hand of Ink",
			"Reaches out of a puddle and takes hold of whatever is there. A slow hand, and quite a strong one.",
			"It lets go of nobody it has, so give it somebody. Then use both of yours.",
			"The same hand wrote half the archive. Very regular letters. Wants company, I think.")
		GLOAM_OTHER(Place, Place::Icicles, "Icicles", Bram, "-9,-9 9,-9|-7,-9 -5,2 -3,-9|-2,-9 0,8 2,-9|3,-9 5,0 7,-9", "Icicles",
			"They hang there, they listen, and at the wrong noise they come down.",
			"The ring on the floor is where. The crack above is when. Both are also true for them.",
			"We used to knock them down with a broom each morning. That was my whole job, one winter.")
		GLOAM_OTHER(Place, Place::Shrine, "Shrine", Tobit, "-6,9 6,9 4,5 -4,5 -6,9|-3,5 -3,-2 3,-2 3,5|0,-3 -2,-6 0,-9 2,-6 0,-3", "Shrine",
			"Somebody lit this and left. Put your hands to it, and for a while you are more than you were.",
			"The gift runs by the clock. Open the door first, then pray, then go through it.",
			"I never pass one without a nod. It costs nothing, and once it nodded back.")
		GLOAM_OTHER(Place, Place::Crate, "Crate", Marrow, "-8,-6 8,-6 8,8 -8,8 -8,-6|-8,-6 8,8|8,-6 -8,8", "Crates and Jars",
			"What people packed when they thought they would be back by evening. Most of it breaks.",
			"Filings and tonics, now and then more. It is also the one enemy here that never hits back.",
			"Smash gently. I have to sell the pieces.")
		GLOAM_OTHER(Place, Place::TapRoot, "TapRoot", Pell, "-3,-10 -2,-2 0,6 2,-2 3,-10|-8,7 -4,9 4,9 8,7|-6,-8 -4,-4|6,-8 4,-4", "Tap Root",
			"It comes down from a height nobody has measured, and it does not look where it lands.",
			"The torn ring is where it has been, and where it will be again. Crumbs fall first. Let somebody else stand under them.",
			"It is not angry, you know. It is thirsty, and you were in the way. Most of us are, now and then.")
		GLOAM_OTHER(Place, Place::ThinCrust, "ThinCrust", Pell, "-9,-2 -4,-2 -2,1 0,-2 3,1 5,-2 9,-2|-2,1 -4,6|3,1 5,7|-8,5 -5,5|6,4 9,4", "Thin Crust",
			"Salt no thicker than a plate, over water no thinner than a cellar. Damp and smooth, where the rest is ridged.",
			"It cracks once, it cracks twice, and then it goes. The heavy ones go sooner. Walk before them and let them follow.",
			"What glints underneath was put there by somebody. Nobody ever says who, and I have stopped asking at table.")
		GLOAM_OTHER(Place, Place::Boom, "Boom", Bram, "0,9 0,-9|0,-3 10,-6|0,-1 8,-4|-4,9 4,9|-9,2 -8,6 -5,8", "Swinging Boom",
			"A spar on a mast that nobody lashed down. It waits for wind.",
			"First the gust sings, then the ring lies there, then the spar goes round. Once, and all the way. So lead them in, and leave.",
			"I would have tied it with two turns and a hitch. A whole fleet, and nobody had a yard of string.")
		GLOAM_OTHER(Place, Place::Hulk, "Hulk", Tobit, "-10,0 -8,6 7,6 10,-2 -10,0|-5,-1 -5,-9 0,-4|3,-1 3,-7|-6,3 6,3", "Stranded Ship",
			"Laid down on the steps when the sea left, with both ends open and the kettle still on the hook.",
			"Five kinds of them, and in each one thing still works: a bell, two nets, a chart, a gun. In the bare one, look into the hold.",
			"I sailed on two of these. I will not say which. She still leans the way I steered her.")
		GLOAM_OTHER(Place, Place::FallingPane, "FallingPane", Orla, "-5,-9 4,-7 2,2 -7,0 -5,-9|-1,-8 -3,1|-8,8 -5,5 -3,8|0,8 2,4 5,8|7,8 8,6 9,8", "Falling Pane",
			"The sky over the town is glass, and it is old. Now and then a square of it comes down to have a look at the street.",
			"Splinters glint first, inside the ring. After the pane the shards lie a while, and they cut whoever runs over them.",
			"We used to report each one to the council. The council had a glass roof as well, and then it had none.")
		GLOAM_OTHER(Place, Place::WarmSpring, "WarmSpring", Marrow, "-9,6 -5,9 5,9 9,6 5,4 -5,4 -9,6|-3,3 -4,-2 -2,-6|0,3 1,-3 -1,-8|3,3 4,-1 3,-6", "Warm Spring",
			"The skin swells, the skin shakes, and then it is up to the ceiling. Nobody asks what the water was before.",
			"Leave the ring, let them stand in it, then go and stand there yourself. It mends whoever wades in, them too, and not for ever.",
			"I bottled some once. The bottle was warm for a week, and then it sighed.")
	}

	void Animals(TArray<FEntry>& Rows)
	{
		using namespace GloamFieldBook;
		GLOAM_OTHER(Animal, IdOf(EAnimal::CatOne), "CatOne", Orla, "-5,-3 -6,-9 -2,-6 2,-6 6,-9 5,-3 3,1 -3,1 -5,-3|-3,1 -5,9 5,9 3,1|5,9 9,6 8,2", "The Cat by the Fire",
			"Owns the quay. Allows a harbor to be built around it.",
			"May be petted twice. The third time is a decision you make against advice.",
			"I do not feed her. I put a plate down and leave the room, and we both keep our pride.")
		GLOAM_OTHER(Animal, IdOf(EAnimal::CatTwo), "CatTwo", Marrow, "-8,4 -9,-1 -6,1 -3,-3 5,-3 8,2 6,6 -7,6 -8,4|8,2 10,-4|d-6,3,0.7", "The Cat on the Crates",
			"Asleep on the goods. Prices do not include the cat.",
			"Has a round of its own past every place where fish has ever been set down.",
			"Good at figures. Whenever I add something wrong, she lies down on it.")
		GLOAM_OTHER(Animal, IdOf(EAnimal::Gull), "Gull", Tobit, "-10,-3 -5,-7 0,-2 5,-7 10,-3|0,-2 -2,3 0,6 2,3 0,-2", "The Gull",
			"Looks at you with one eye, then with the other, in case the first one was too kind.",
			"Will be touched if you do it as if by accident. Then it walks about, and you may carry on as if by accident.",
			"He has stolen nine lunches from me. I have started to pack two.")
		GLOAM_OTHER(Animal, IdOf(EAnimal::Crab), "Crab", Bram, "-6,3 -4,-2 4,-2 6,3 -6,3|-6,1 -9,-3 -7,-6|6,1 9,-3 7,-6|-2,-2 -2,-5|2,-2 2,-5|-4,3 -6,7|4,3 6,7", "The Dock Crab",
			"Lives under the third plank. Has opinions about the third plank.",
			"Likes a finger on the shell and dislikes a finger anywhere else. It walks sideways, so mind what counts as behind.",
			"I offered him a little brass hat. He took it down under the plank. I have not seen it since. Good fit, though.")
		GLOAM_OTHER(Animal, IdOf(EAnimal::Rat), "Rat", Marrow, "-9,4 -6,0 0,-3 6,0 7,4 -9,4|7,3 10,0 9,-5|o-3,-3,1.6|d-7,2,0.6|-4,4 -5,6|4,4 5,6", "The Harbor Rat",
			"Came with the first boat and signed nothing.",
			"Sits still when it is stroked, and afterward counts its whiskers. Follow it once: it knows where everything is.",
			"My partner. Silent partner. He gets the crusts, and I get told nothing.")
		GLOAM_OTHER(Animal, IdOf(EAnimal::Moth), "Moth", Pell, "0,-3 0,5|0,-2 -7,-7 -9,-1 -4,2 0,1|0,-2 7,-7 9,-1 4,2 0,1|0,-3 -2,-7|0,-3 2,-7", "The Lamp Moth",
			"Circles the lamps and never the same one twice. It is the only one of its kind here that is not on fire.",
			"Will sit on a held-out hand for the length of a breath. Then it goes on its round, lamp by lamp.",
			"It reads the lamps to me. To me. I hold still, so that it can see me too.")
	}
}

TArray<GloamFieldBook::FEntry> GloamFieldBook::WriteRows()
{
	TArray<FEntry> Rows;
	GloamFieldBookTextsLocal::Foes(Rows);
	GloamFieldBookTextsLocal::Regions(Rows);
	GloamFieldBookTextsLocal::Places(Rows);
	GloamFieldBookTextsLocal::Animals(Rows);
	return Rows;
}

#undef GLOAM_FOE
#undef GLOAM_REGION
#undef GLOAM_OTHER
#undef LOCTEXT_NAMESPACE
