// What they notice: thirty lines each for the five, and thirty that the raised animals share. One line for each subject, in the order
// of GloamNotice::Subjects. Fourteen words at most.
#include "Rules/GloamNotice.h"

#define LOCTEXT_NAMESPACE "GloamNoticeLines"

static const TArray<FName>& GloamFirstSubjects()
{
	// Saved. Never rename; new ones at the end, with a line for each of the six below.
	static const TArray<FName> All = {
		TEXT("DrownedHalls"), TEXT("KelpGardens"), TEXT("BoilerDeeps"), TEXT("GlassReef"), TEXT("StarVault"), TEXT("InkArchive"),
		TEXT("FrostedPumps"), TEXT("Town"), TEXT("Maw"), TEXT("Always1"), TEXT("Always2"), TEXT("Always3"),
		TEXT("Always4"), TEXT("Always5"), TEXT("Always6"), TEXT("Always7"), TEXT("Always8"), TEXT("Always9"),
		TEXT("Chest"), TEXT("Shrine"), TEXT("Secret"), TEXT("Elite"), TEXT("Low"), TEXT("Tonic"),
		TEXT("Room"), TEXT("Parts"), TEXT("Hasty"), TEXT("Thorough"), TEXT("Scar"), TEXT("Answer"),
	};
	return All;
}

static const TArray<FText>& GloamFirstLines(EGloamCompanion Who)
{
	static const TArray<FText> Wenna = {
		LOCTEXT("WennaDrownedHalls", "People lived here. You can tell by the doorsteps."),
		LOCTEXT("WennaKelpGardens", "Somebody planted this. Nobody told it to stop."),
		LOCTEXT("WennaBoilerDeeps", "Warm. The first landlord who ever paid for heating."),
		LOCTEXT("WennaGlassReef", "Glass walls. I could never have served a paper here."),
		LOCTEXT("WennaStarVault", "All that sky and not one window that opens."),
		LOCTEXT("WennaInkArchive", "All those files. Mine is in there somewhere."),
		LOCTEXT("WennaFrostedPumps", "I had a client who froze to his chair. He owed nothing."),
		LOCTEXT("WennaTown", "Shops. I know those shutters. I sealed two of them."),
		LOCTEXT("WennaMaw", "Whoever this belongs to has never been asked to leave."),
		LOCTEXT("WennaAlways1", "You walk like somebody who has paid."),
		LOCTEXT("WennaAlways2", "I count doors. It is not a hobby, it is a sentence."),
		LOCTEXT("WennaAlways3", "Do you ever knock? Just once, to see?"),
		LOCTEXT("WennaAlways4", "My boots have been dry twice this week. I noted it down."),
		LOCTEXT("WennaAlways5", "If I stop talking, it is because I am listening at a wall."),
		LOCTEXT("WennaAlways6", "That lamp of yours squeaks. No, leave it. I like knowing where you are."),
		LOCTEXT("WennaAlways7", "I had a good chair once. I think about it more than about people."),
		LOCTEXT("WennaAlways8", "Hinges on the left. Always stand on the right."),
		LOCTEXT("WennaAlways9", "You never ask what I did before. Thank you."),
		LOCTEXT("WennaChest", "Somebody hid that. I hope they were not coming back for it."),
		LOCTEXT("WennaShrine", "I do not pray. But I take my hat off, you will notice."),
		LOCTEXT("WennaSecret", "A door that nobody has knocked on. I have goose flesh."),
		LOCTEXT("WennaElite", "That one wore a badge. Did you see how he fell? Neatly."),
		LOCTEXT("WennaLow", "You are bleeding on my sleeve. Stand behind me a moment."),
		LOCTEXT("WennaTonic", "Slowly. Whoever drinks in a hurry spills half."),
		LOCTEXT("WennaRoom", "You let the house do it. I have never thought of that."),
		LOCTEXT("WennaParts", "What do you want with all that? No. I kept nails, too."),
		LOCTEXT("WennaHasty", "You rush. People who rush leave doors open behind them."),
		LOCTEXT("WennaThorough", "You look in every room. I did that too. For other reasons."),
		LOCTEXT("WennaScar", "That will be a scar. Wear it on the side people see."),
		LOCTEXT("WennaAnswer", "What you said to them back there. I would have said less."),
	};
	static const TArray<FText> Isolt = {
		LOCTEXT("IsoltDrownedHalls", "Good water, bad floors. Keep moving."),
		LOCTEXT("IsoltKelpGardens", "Weed like that grabs an oar and does not give it back."),
		LOCTEXT("IsoltBoilerDeeps", "Listen to that pressure. My mother had a pan like it."),
		LOCTEXT("IsoltGlassReef", "Reef. Never lean on it. It leans back."),
		LOCTEXT("IsoltStarVault", "You could steer by those, if they stood still."),
		LOCTEXT("IsoltInkArchive", "Paper and water. Somebody down here likes to suffer."),
		LOCTEXT("IsoltFrostedPumps", "Ice sings before it breaks. This one is humming."),
		LOCTEXT("IsoltTown", "A town. Look at them all, trusting the ground."),
		LOCTEXT("IsoltMaw", "It breathes. I told you they were not floors."),
		LOCTEXT("IsoltAlways1", "I sleep standing. You should see your face."),
		LOCTEXT("IsoltAlways2", "Three knots in a rope: one for me, one for you, one spare."),
		LOCTEXT("IsoltAlways3", "I have been dry for two days. I do not care for it."),
		LOCTEXT("IsoltAlways4", "Do not stand there. No reason. Just do not."),
		LOCTEXT("IsoltAlways5", "On a boat you would be good. For a passenger."),
		LOCTEXT("IsoltAlways6", "If I whistle, jump. If I stop whistling, jump further."),
		LOCTEXT("IsoltAlways7", "I threw a coin down a shaft on Monday. Still waiting."),
		LOCTEXT("IsoltAlways8", "You step on the left first. The left gives way first."),
		LOCTEXT("IsoltAlways9", "Somewhere above us it is raining on a deck. Lovely."),
		LOCTEXT("IsoltChest", "Salvage. The law of the sea says half of it is mine."),
		LOCTEXT("IsoltShrine", "You ask the stone. I ask the tide. Same answers."),
		LOCTEXT("IsoltSecret", "Behind the wall. They always hide it behind the wall."),
		LOCTEXT("IsoltElite", "That was a big fish. You have good arms."),
		LOCTEXT("IsoltLow", "You are listing. Sit down before you go over."),
		LOCTEXT("IsoltTonic", "Smells like the stuff we painted the hull with."),
		LOCTEXT("IsoltRoom", "See? The floor fights as well. You only have to ask."),
		LOCTEXT("IsoltParts", "Weigh the bag. Whatever makes you slow makes you dead."),
		LOCTEXT("IsoltHasty", "Fast. Good. A floor cannot give way if you have left it."),
		LOCTEXT("IsoltThorough", "We have been here for ages. I can feel it sagging."),
		LOCTEXT("IsoltScar", "Nice one. Mine is from a winch. Yours has a better story."),
		LOCTEXT("IsoltAnswer", "You spoke to them as if they could swim. That was kind."),
	};
	static const TArray<FText> Corvin = {
		LOCTEXT("CorvinDrownedHalls", "I lit these halls once. They were less damp, or I was."),
		LOCTEXT("CorvinKelpGardens", "Green as far as one can see. It rather makes one want tea."),
		LOCTEXT("CorvinBoilerDeeps", "Oh, it is warm. One forgets that one has hands."),
		LOCTEXT("CorvinGlassReef", "I see myself eleven times in here. I am sorry for all of us."),
		LOCTEXT("CorvinStarVault", "I used to know their names. The small one was called Edda."),
		LOCTEXT("CorvinInkArchive", "Do you mind if I read as we go? I have already started."),
		LOCTEXT("CorvinFrostedPumps", "My breath shows. It is so reassuring to have some."),
		LOCTEXT("CorvinTown", "I lit that street. Every evening at six. Good evening, street."),
		LOCTEXT("CorvinMaw", "Something very large is asleep. Let us have manners."),
		LOCTEXT("CorvinAlways1", "You hum when you think. Please do not stop on my account."),
		LOCTEXT("CorvinAlways2", "I have put your collar straight. You did not notice. Good."),
		LOCTEXT("CorvinAlways3", "I was never brave, you know. I was merely employed."),
		LOCTEXT("CorvinAlways4", "My sister would like you. She does not like people."),
		LOCTEXT("CorvinAlways5", "Such a nice shadow you have. It never pushes in front."),
		LOCTEXT("CorvinAlways6", "One lamp is company. Two are an argument."),
		LOCTEXT("CorvinAlways7", "I counted my steps today. Then I gave them back."),
		LOCTEXT("CorvinAlways8", "Did I wake you? You were walking. It is hard to tell."),
		LOCTEXT("CorvinAlways9", "I should like to be useful once before supper."),
		LOCTEXT("CorvinChest", "How exciting. I do hope it is a hat."),
		LOCTEXT("CorvinShrine", "Somebody has kept this one burning. I could kiss them."),
		LOCTEXT("CorvinSecret", "A room nobody has lit yet. May I go first?"),
		LOCTEXT("CorvinElite", "He was so cross. I expect nobody ever asked him why."),
		LOCTEXT("CorvinLow", "Forgive me, but you are rather pale. I speak as an expert."),
		LOCTEXT("CorvinTonic", "To your health. That is not a phrase, I mean it exactly."),
		LOCTEXT("CorvinRoom", "The whole room did as you asked. How do you do that?"),
		LOCTEXT("CorvinParts", "What a charming bag of horrors. May I carry it?"),
		LOCTEXT("CorvinHasty", "We are in a hurry? I had only just taken my hat off."),
		LOCTEXT("CorvinThorough", "You left no corner dark. I notice such things."),
		LOCTEXT("CorvinScar", "It will look distinguished. All mine do."),
		LOCTEXT("CorvinAnswer", "You answered them so gently. I have written it down."),
	};
	static const TArray<FText> Biscuit = {
		LOCTEXT("BiscuitDrownedHalls", "(Shakes himself. Everything that was dry is not any more.)"),
		LOCTEXT("BiscuitKelpGardens", "(Has met a plant that moves. They are no longer speaking.)"),
		LOCTEXT("BiscuitBoilerDeeps", "(Lies down on a warm pipe. This is where he lives now.)"),
		LOCTEXT("BiscuitGlassReef", "(Barks at the dog in the wall. It started it.)"),
		LOCTEXT("BiscuitStarVault", "(Looks up for so long that he sits down backward.)"),
		LOCTEXT("BiscuitInkArchive", "(Sneezes. Four hundred years of paper change places.)"),
		LOCTEXT("BiscuitFrostedPumps", "(Lifts one paw after the other. Looks at you.)"),
		LOCTEXT("BiscuitTown", "(Knows a butcher here. The butcher is not in.)"),
		LOCTEXT("BiscuitMaw", "(Walks so close that you can feel him think.)"),
		LOCTEXT("BiscuitAlways1", "(Carries a stone for you. It is a very good stone.)"),
		LOCTEXT("BiscuitAlways2", "(Stops. Listens. It was his own stomach.)"),
		LOCTEXT("BiscuitAlways3", "(Counts the group. Two. Counts again, to be sure.)"),
		LOCTEXT("BiscuitAlways4", "(Yawns with a sound like a gate.)"),
		LOCTEXT("BiscuitAlways5", "(Has something in his mouth. You decide not to ask.)"),
		LOCTEXT("BiscuitAlways6", "(Leans on your leg until one of you gives way.)"),
		LOCTEXT("BiscuitAlways7", "(Chases a drop down the wall. The drop wins.)"),
		LOCTEXT("BiscuitAlways8", "(Rolls in something. Offers to share it.)"),
		LOCTEXT("BiscuitAlways9", "(Looks at you as if you had just said something clever.)"),
		LOCTEXT("BiscuitChest", "(Puts his whole head into the box. Comes out delighted.)"),
		LOCTEXT("BiscuitShrine", "(Drinks from the holy basin. Nothing happens. Drinks again.)"),
		LOCTEXT("BiscuitSecret", "(Knew about that wall. He has been staring at it.)"),
		LOCTEXT("BiscuitElite", "(Growls at the fallen one, then covers it with some dust.)"),
		LOCTEXT("BiscuitLow", "(Licks your hand. It is a serious matter.)"),
		LOCTEXT("BiscuitTonic", "(Would like some as well. Shows you how well he can sit.)"),
		LOCTEXT("BiscuitRoom", "(Hides behind you until the room has finished.)"),
		LOCTEXT("BiscuitParts", "(Sniffs the bag from below. Knows exactly what is in it.)"),
		LOCTEXT("BiscuitHasty", "(Runs in front, runs back, runs in front. Finally somebody understands.)"),
		LOCTEXT("BiscuitThorough", "(Lies down. If we stay here, we stay here.)"),
		LOCTEXT("BiscuitScar", "(Licks the scar once. Now it has been seen to.)"),
		LOCTEXT("BiscuitAnswer", "(Did not follow the talk, but liked your tone.)"),
	};
	static const TArray<FText> Nan = {
		LOCTEXT("NanDrownedHalls", "(Remembers this hall with a roof on.)"),
		LOCTEXT("NanKelpGardens", "(Snips a stalk in passing. The garden makes room.)"),
		LOCTEXT("NanBoilerDeeps", "(Too warm for her. She lets everybody know.)"),
		LOCTEXT("NanGlassReef", "(Does not look at her own reflection. They have fallen out.)"),
		LOCTEXT("NanStarVault", "(One eye up, one eye on you. The stars can wait.)"),
		LOCTEXT("NanInkArchive", "(Walks over a law. On purpose.)"),
		LOCTEXT("NanFrostedPumps", "(Walks faster. For her this is a run.)"),
		LOCTEXT("NanTown", "(Owes nobody here anything. Looks into every window.)"),
		LOCTEXT("NanMaw", "(Turns her lamp down. The first sign of respect you have seen.)"),
		LOCTEXT("NanAlways1", "(Clicks twice. You have the feeling it was about you.)"),
		LOCTEXT("NanAlways2", "(Goes sideways. Expects the corridor to do the same.)"),
		LOCTEXT("NanAlways3", "(Turns her lamp a little, so that you can see your feet.)"),
		LOCTEXT("NanAlways4", "(Has stopped. She does that. She will go on.)"),
		LOCTEXT("NanAlways5", "(Rubs her shell on a pillar. The pillar comes off worse.)"),
		LOCTEXT("NanAlways6", "(Moves you aside with one claw. A tile falls where you stood.)"),
		LOCTEXT("NanAlways7", "(Eats something green. Offers you none.)"),
		LOCTEXT("NanAlways8", "(Taps the floor three times. Nods. Taps you once.)"),
		LOCTEXT("NanAlways9", "(Older than the stairs, and she takes them accordingly.)"),
		LOCTEXT("NanChest", "(Opens the hinge as well. It was in the way.)"),
		LOCTEXT("NanShrine", "(Leaves a pebble in front of the shrine. She always does.)"),
		LOCTEXT("NanSecret", "(Was already looking at that wall. Yesterday.)"),
		LOCTEXT("NanElite", "(Steps over it without looking. It was young.)"),
		LOCTEXT("NanLow", "(Stands in front of you. It is not a request.)"),
		LOCTEXT("NanTonic", "(Smells the flask and turns her eyes away, one by one.)"),
		LOCTEXT("NanRoom", "(Watches the room come down. Approves of the noise.)"),
		LOCTEXT("NanParts", "(Looks into your bag and puts a shell on top.)"),
		LOCTEXT("NanHasty", "(Will arrive when she arrives. You can hear it in her walk.)"),
		LOCTEXT("NanThorough", "(Checks the corners after you. You have missed none. A click.)"),
		LOCTEXT("NanScar", "(Shows you where hers is. Hers is bigger.)"),
		LOCTEXT("NanAnswer", "(Has listened to all of it and is on nobody's side.)"),
	};
	static const TArray<FText> Young = {
		LOCTEXT("YoungDrownedHalls", "(Splashes. Looks round to see who did it.)"),
		LOCTEXT("YoungKelpGardens", "(Tries to eat a plant. The plant tries as well.)"),
		LOCTEXT("YoungBoilerDeeps", "(Has found a warm spot and would like to be left there.)"),
		LOCTEXT("YoungGlassReef", "(Bumps into itself in the glass. Says sorry.)"),
		LOCTEXT("YoungStarVault", "(Tries to catch a star. Tries again.)"),
		LOCTEXT("YoungInkArchive", "(Has eaten a small piece of history.)"),
		LOCTEXT("YoungFrostedPumps", "(Creeps under your coat. There is hardly room for you.)"),
		LOCTEXT("YoungTown", "(Greets every lamp post, one after the other.)"),
		LOCTEXT("YoungMaw", "(Is very quiet and very close to your ankle.)"),
		LOCTEXT("YoungAlways1", "(Falls over its own feet. Was on purpose.)"),
		LOCTEXT("YoungAlways2", "(Brings you a button. You were not missing one.)"),
		LOCTEXT("YoungAlways3", "(Copies the way you walk. It is not flattering.)"),
		LOCTEXT("YoungAlways4", "(Has learned a new sound today. It practices it.)"),
		LOCTEXT("YoungAlways5", "(Falls asleep in the middle of a step.)"),
		LOCTEXT("YoungAlways6", "(Wants to be carried. It is no longer that small.)"),
		LOCTEXT("YoungAlways7", "(Has a secret. It has it in its mouth.)"),
		LOCTEXT("YoungAlways8", "(Looks at you. Looks at the bag. Looks at you.)"),
		LOCTEXT("YoungAlways9", "(Is proud of something. You will find out where.)"),
		LOCTEXT("YoungChest", "(Gets into the empty chest. It is a good chest.)"),
		LOCTEXT("YoungShrine", "(Falls silent in front of the light. For nearly a second.)"),
		LOCTEXT("YoungSecret", "(Runs into the hidden room as if it had built it.)"),
		LOCTEXT("YoungElite", "(Shows the fallen one its teeth, now that it is safe.)"),
		LOCTEXT("YoungLow", "(Presses against you and is warm. That is all it can do.)"),
		LOCTEXT("YoungTonic", "(Would like to know what that tastes like. Now it knows.)"),
		LOCTEXT("YoungRoom", "(Is still shaking dust off, and wants to see it again.)"),
		LOCTEXT("YoungParts", "(Counts your finds and hides one of them.)"),
		LOCTEXT("YoungHasty", "(Runs past you. It had no idea that this was allowed.)"),
		LOCTEXT("YoungThorough", "(Has looked under everything, too. Nothing was under it.)"),
		LOCTEXT("YoungScar", "(Looks at your scar for a long time. Then at its own leg.)"),
		LOCTEXT("YoungAnswer", "(Heard you talking and sat up straight.)"),
	};
	switch (Who)
	{
	case EGloamCompanion::Wenna:   return Wenna;
	case EGloamCompanion::Isolt:   return Isolt;
	case EGloamCompanion::Corvin:  return Corvin;
	case EGloamCompanion::Biscuit: return Biscuit;
	case EGloamCompanion::OldNan:  return Nan;
	default:                       return Young;
	}
}

#include "Rules/GloamAtlasNotice.inl"

const TArray<FName>& GloamNotice::Subjects()
{
	static const TArray<FName> All = []()
	{
		TArray<FName> Out = GloamFirstSubjects();
		Out.Append(MoreSubjects());
		for (const auto& Greeting : GloamAtlasNotice::All()) { Out.Add(Greeting.Place); }
		return Out;
	}();
	return All;
}

const TArray<FText>& GloamNotice::Lines(EGloamCompanion Who)
{
	static const auto Both = [](EGloamCompanion Each, int32 Voice)
	{
		TArray<FText> Out = GloamFirstLines(Each);
		Out.Append(MoreLines(Voice));
		for (const auto& Greeting : GloamAtlasNotice::All()) { Out.Add(Greeting.Voices[Voice]); }
		return Out;
	};
	static const TArray<FText> All[6] = { Both(EGloamCompanion::Wenna, 0), Both(EGloamCompanion::Isolt, 1), Both(EGloamCompanion::Corvin, 2),
		Both(EGloamCompanion::Biscuit, 3), Both(EGloamCompanion::OldNan, 4), Both(EGloamCompanion::Young, 5) };
	switch (Who)
	{
	case EGloamCompanion::Wenna:   return All[0];
	case EGloamCompanion::Isolt:   return All[1];
	case EGloamCompanion::Corvin:  return All[2];
	case EGloamCompanion::Biscuit: return All[3];
	case EGloamCompanion::OldNan:  return All[4];
	default:                       return All[5];
	}
}

#undef LOCTEXT_NAMESPACE
