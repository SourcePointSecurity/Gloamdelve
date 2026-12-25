// What the five people of the Mooring say about the hour and the weather over the rafts. GloamFolkLines asks for them once, and says
// them in the same way as the others that fit the moment.
#include "World/GloamWatches.h"

#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "Rules/GloamBelow.h"
#include "World/GloamFolkOfMooring.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamWatchesTalk"

namespace GloamWatchesTalkLocal
{
	using GloamFolkLines::FMood;

	template <EGloamWatch Which>
	bool Hour(const FMood& M) { return GloamBelow::IsOpen(GloamBelow::EPart::Harbour) && GloamBelow::IsOpen(GloamBelow::EPart::Watches) && GloamBelow::WatchAt(M.Life.Below.WatchClock) == Which; }

	template <EGloamWeather Which>
	bool Sky(const FMood& M) { return GloamBelow::IsOpen(GloamBelow::EPart::Harbour) && M.Life.Below.HarbourWeather == Which; }
}

void GloamWatches::TellLines(TFunctionRef<void(EGloamFolk, FText, FWhen)> Say)
{
	using namespace GloamWatchesTalkLocal;

	// Orla is exact, and has marked the hours on her charts.
	Say(EGloamFolk::Orla, LOCTEXT("OrlaStill", "The Still Watch. They sleep deeper now. If you want to pass somebody, pass him now."), &Hour<EGloamWatch::Still>);
	Say(EGloamFolk::Orla, LOCTEXT("OrlaRising", "The water comes up. My lower chart is wrong until morning. It knows, and I know."), &Hour<EGloamWatch::Rising>);
	Say(EGloamFolk::Orla, LOCTEXT("OrlaDark", "In the Dark Watch what falls from them is better. I have counted for two years. Nobody asked me to."), &Hour<EGloamWatch::Dark>);
	Say(EGloamFolk::Orla, LOCTEXT("OrlaEbb", "At the ebb even walls forget themselves. Look for light in the cracks, and bring me the place."), &Hour<EGloamWatch::Ebb>);
	Say(EGloamFolk::Orla, LOCTEXT("OrlaRain", "Rain on fresh ink. I have drawn a river that is not there. I may leave it."), &Sky<EGloamWeather::Rain>);
	Say(EGloamFolk::Orla, LOCTEXT("OrlaFog", "I cannot see the bell from here. It is eleven steps. I trust it."), &Sky<EGloamWeather::Fog>);
	Say(EGloamFolk::Orla, LOCTEXT("OrlaStorm", "Lightning takes the tallest. That is a rule, and rules can be used. Bring somebody taller."), &Sky<EGloamWeather::Storm>);
	Say(EGloamFolk::Orla, LOCTEXT("OrlaWind", "Four stones on every map today. The fifth map is on its way to the coast."), &Sky<EGloamWeather::Wind>);
	Say(EGloamFolk::Orla, LOCTEXT("OrlaSun", "The ink dries before the pen is down. It is the first time I have been on schedule."), &Sky<EGloamWeather::HotSun>);
	Say(EGloamFolk::Orla, LOCTEXT("OrlaSnow", "Snow is an honest map. Everybody who walks draws a line on it."), &Sky<EGloamWeather::Snow>);

	// Bram talks to metal, and metal answers to the weather.
	Say(EGloamFolk::Bram, LOCTEXT("BramStill", "Quiet hour. I use the small hammer. The big one has opinions."), &Hour<EGloamWatch::Still>);
	Say(EGloamFolk::Bram, LOCTEXT("BramRising", "Hear the barrels knock? The rafts are lifting. Hold on to the vice, not to the forge."), &Hour<EGloamWatch::Rising>);
	Say(EGloamFolk::Bram, LOCTEXT("BramDark", "Lamps burn low down there at this hour. Brass shines anyway. Follow the brass."), &Hour<EGloamWatch::Dark>);
	Say(EGloamFolk::Bram, LOCTEXT("BramEbb", "At low water I walk the mud and pick up nails. You would not believe who loses nails."), &Hour<EGloamWatch::Ebb>);
	Say(EGloamFolk::Bram, LOCTEXT("BramRain", "Everything rusts today but you. A wet foe carries a spark a long way, remember that."), &Sky<EGloamWeather::Rain>);
	Say(EGloamFolk::Bram, LOCTEXT("BramFog", "I struck where the iron was. It was the cat's bowl. Fog."), &Sky<EGloamWeather::Fog>);
	Say(EGloamFolk::Bram, LOCTEXT("BramStorm", "Nobody lifts anything long today. I mean it. Put the harpoon down."), &Sky<EGloamWeather::Storm>);
	Say(EGloamFolk::Bram, LOCTEXT("BramWind", "Good draft. The forge has not needed the bellows since breakfast."), &Sky<EGloamWeather::Wind>);
	Say(EGloamFolk::Bram, LOCTEXT("BramSun", "Hot outside, hot inside. The anvil and I have stopped talking until evening."), &Sky<EGloamWeather::HotSun>);
	Say(EGloamFolk::Bram, LOCTEXT("BramSnow", "Cold brass is brittle and says so. Warm it in your hands first. It is only polite."), &Sky<EGloamWeather::Snow>);

	// Pell sees everything twice.
	Say(EGloamFolk::Pell, LOCTEXT("PellStill", "It is so still that I can hear the glass. It says hello."), &Hour<EGloamWatch::Still>);
	Say(EGloamFolk::Pell, LOCTEXT("PellRising", "Evening. There are two suns now, one of them in the water. I prefer that one."), &Hour<EGloamWatch::Rising>);
	Say(EGloamFolk::Pell, LOCTEXT("PellDark", "Do not be afraid of the dark. It is only light that has not decided yet."), &Hour<EGloamWatch::Dark>);
	Say(EGloamFolk::Pell, LOCTEXT("PellEbb", "Something glints in the mud. Something always glints. This time it may be worth your shoes."), &Hour<EGloamWatch::Ebb>);
	Say(EGloamFolk::Pell, LOCTEXT("PellRain", "Every drop is a lens. There is a very small harbor in each one, upside down."), &Sky<EGloamWeather::Rain>);
	Say(EGloamFolk::Pell, LOCTEXT("PellFog", "In fog nobody sees you either. That is the kind part of it."), &Sky<EGloamWeather::Fog>);
	Say(EGloamFolk::Pell, LOCTEXT("PellStorm", "Count after the flash. Then count again, in case the thunder made a mistake."), &Sky<EGloamWeather::Storm>);
	Say(EGloamFolk::Pell, LOCTEXT("PellWind", "The wind moves slow things. Throw quick ones."), &Sky<EGloamWeather::Wind>);
	Say(EGloamFolk::Pell, LOCTEXT("PellSun", "Please do not stand there. That lens is pointing at you, and the sun is behind it."), &Sky<EGloamWeather::HotSun>);
	Say(EGloamFolk::Pell, LOCTEXT("PellSnow", "I looked at one flake for an hour. It left in the middle of it."), &Sky<EGloamWeather::Snow>);

	// Marrow sees what every weather is worth.
	Say(EGloamFolk::Marrow, LOCTEXT("MarrowStill", "No customers, no gulls, no wind. I have sold myself a hat."), &Hour<EGloamWatch::Still>);
	Say(EGloamFolk::Marrow, LOCTEXT("MarrowRising", "The water rises, the prices do not. I call that character."), &Hour<EGloamWatch::Rising>);
	Say(EGloamFolk::Marrow, LOCTEXT("MarrowDark", "Best hour for finds, friend. They carry the good things when they think nobody looks."), &Hour<EGloamWatch::Dark>);
	Say(EGloamFolk::Marrow, LOCTEXT("MarrowEbb", "Morning! The mud is full of stock. I mean of things. Go and dig before I do."), &Hour<EGloamWatch::Ebb>);
	Say(EGloamFolk::Marrow, LOCTEXT("MarrowRain", "Umbrella? I have half of one. The other half is negotiable."), &Sky<EGloamWeather::Rain>);
	Say(EGloamFolk::Marrow, LOCTEXT("MarrowFog", "Feel free to look around. You will have to do it with your hands."), &Sky<EGloamWeather::Fog>);
	Say(EGloamFolk::Marrow, LOCTEXT("MarrowStorm", "I have taken the sign down. It was tall, and it was made of copper. I learn."), &Sky<EGloamWeather::Storm>);
	Say(EGloamFolk::Marrow, LOCTEXT("MarrowWind", "Two hats flew in this morning. Nobody has asked yet. They are both your size."), &Sky<EGloamWeather::Wind>);
	Say(EGloamFolk::Marrow, LOCTEXT("MarrowSun", "Cold drinks! They were cold. Drinks!"), &Sky<EGloamWeather::HotSun>);
	Say(EGloamFolk::Marrow, LOCTEXT("MarrowSnow", "Somebody was at my stall last night. Four toes on each foot. I respect an early customer."), &Sky<EGloamWeather::Snow>);

	// Tobit dived in every one of them.
	Say(EGloamFolk::Tobit, LOCTEXT("TobitStill", "We used to dive in the Still Watch. They snore, some of them. It helps you find the way."), &Hour<EGloamWatch::Still>);
	Say(EGloamFolk::Tobit, LOCTEXT("TobitRising", "When it rises, things come up that live on what stands in it. Do not stand in it."), &Hour<EGloamWatch::Rising>);
	Say(EGloamFolk::Tobit, LOCTEXT("TobitDark", "My lamp went out in the Dark Watch once. I saw a great deal. I never lit it again until I was home."), &Hour<EGloamWatch::Dark>);
	Say(EGloamFolk::Tobit, LOCTEXT("TobitLowWater", "Low water. That is when we found the doors nobody had built. The bell gives you eight minutes."), &Hour<EGloamWatch::Ebb>);
	Say(EGloamFolk::Tobit, LOCTEXT("TobitRain", "Wet above, wet below. A diver does not see the difference. A fire does."), &Sky<EGloamWeather::Rain>);
	Say(EGloamFolk::Tobit, LOCTEXT("TobitFog", "In fog we held the rope and counted knots. Count your steps back to the hatch."), &Sky<EGloamWeather::Fog>);
	Say(EGloamFolk::Tobit, LOCTEXT("TobitStorm", "You have a breath between the hum and the strike. Walk away from the mast, not toward it."), &Sky<EGloamWeather::Storm>);
	Say(EGloamFolk::Tobit, LOCTEXT("TobitWind", "Gas goes with the wind. So stand where it comes from. It took us three men to learn that."), &Sky<EGloamWeather::Wind>);
	Say(EGloamFolk::Tobit, LOCTEXT("TobitSun", "Sun is no good for a diver. Fire burns longer in it, and so does the back of your neck."), &Sky<EGloamWeather::HotSun>);
	Say(EGloamFolk::Tobit, LOCTEXT("TobitSnow", "Look behind you in the snow now and then. If there are two rows of prints, one is not yours."), &Sky<EGloamWeather::Snow>);
}

#if !UE_BUILD_SHIPPING
namespace GloamWatchesTalkLocal
{
	FAutoConsoleCommandWithWorldAndArgs SayCommand(TEXT("Gloam.Watches.Say"), TEXT("Gloam.Watches.Say [sky]: what the five say about this hour, or about the weather over the harbour"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
			UGloamUi* Ui = UGloamUi::Get(World);
			if (!Hero || !Ui) { return; }
			const int32 Wanted = Args.Num() > 0 ? 1 : 0;
			const FMood Mood{ Hero->Data(), EGloamFoeKind::OldMeridian, GloamConst::BossEvery };
			int32 Heard[static_cast<int32>(EGloamFolk::Count)] = {};
			GloamWatches::TellLines([&](EGloamFolk Who, FText Words, GloamWatches::FWhen When)
			{
				if (When && When(Mood) && Heard[GloamIndex(Who)]++ == Wanted) { Ui->Toast(Words); }
			});
		}));
}
#endif

#undef LOCTEXT_NAMESPACE
