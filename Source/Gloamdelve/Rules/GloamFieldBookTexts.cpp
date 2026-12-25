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
