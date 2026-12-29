// Writes every sound of the game to files. Compiled and run by Tools/sound_lab.py; not part of the game.
#include "GloamSoundBank.cut.h"
#include "Rules/GloamScore.h"
#include "names.inl"

static FILE* Index = nullptr;
static std::string Folder;

static void Save(const std::string& Family, const std::string& Name, int32 Variant, const TArray<int16>& Samples, int32 Rate, int32 Channels, float Play, bool bLoop)
{
	const std::string File = Family + "_" + Name + "_" + std::to_string(Variant) + ".wav";
	FILE* Out = nullptr;
	fopen_s(&Out, (Folder + "/" + File).c_str(), "wb");
	if (!Out) { std::printf("cannot write %s\n", File.c_str()); std::exit(3); }
	const uint32 Bytes = static_cast<uint32>(Samples.Num() * 2);
	const auto Four = [Out](uint32 V) { fwrite(&V, 4, 1, Out); };
	const auto Two = [Out](uint16 V) { fwrite(&V, 2, 1, Out); };
	fwrite("RIFF", 1, 4, Out); Four(36 + Bytes); fwrite("WAVEfmt ", 1, 8, Out); Four(16); Two(1); Two(static_cast<uint16>(Channels));
	Four(Rate); Four(Rate * Channels * 2); Two(static_cast<uint16>(Channels * 2)); Two(16); fwrite("data", 1, 4, Out); Four(Bytes);
	fwrite(Samples.V.data(), 2, Samples.V.size(), Out);
	fclose(Out);
	std::fprintf(Index, "%s\t%s\t%d\t%d\t%d\t%.4f\t%d\t%s\n", Family.c_str(), Name.c_str(), Variant, Rate, Channels, Play, bLoop ? 1 : 0, File.c_str());
}

int main(int Count, char** Words)
{
	using namespace GloamSynth;
	Folder = Words[1];
	const std::string Wanted = Count > 2 ? Words[2] : "";       // families, joined by commas; empty: all
	const std::string Only = Count > 3 ? Words[3] : "";         // a part of the name
	const auto Asked = [&](const char* Family, const char* Name) { return (Wanted.empty() || Wanted.find(Family) != std::string::npos) && (Only.empty() || std::string(Name).find(Only) != std::string::npos); };
	fopen_s(&Index, (Folder + "/index.tsv").c_str(), "w");
	for (int32 One = 0; One < GloamCount<EGloamCue>(); ++One)
	{
		const EGloamCue Which = static_cast<EGloamCue>(One);
		if (!Asked("cue", CueNames[One])) { continue; }
		for (int32 Variant = 0; Variant < Variants(Which); ++Variant)
		{
			const TArray<int16> Samples = BakeCue(Which, Variant);
			Save("cue", CueNames[One], Variant, Samples, RateOf(Which), 1, Loudness(Which) * EvenLevel(Samples, RateOf(Which)), false);
		}
	}
	for (int32 One = 0; One < GloamCount<EGloamFoeKind>(); ++One)
	{
		if (!Asked("voice", FoeNames[One])) { continue; }
		for (int32 What = 0; What < GloamCount<EGloamVoice>(); ++What)
		{
			for (int32 Variant = 0; Variant < VoiceVariants; ++Variant)
			{
				Save("voice", std::string(FoeNames[One]) + "_" + VoiceNames[What], Variant, BakeVoice(static_cast<EGloamFoeKind>(One), static_cast<EGloamVoice>(What), Variant), VoiceRate, 1,
					VoiceLoudness(static_cast<EGloamFoeKind>(One), static_cast<EGloamVoice>(What)), false);
			}
		}
	}
	for (int32 One = 0; One < GloamCount<EGloamSurface>(); ++One)
	{
		if (!Asked("step", SurfaceNames[One])) { continue; }
		for (int32 Heavy = 0; Heavy < 2; ++Heavy)
		{
			for (int32 Variant = 0; Variant < StepVariants; ++Variant)
			{
				Save("step", std::string(SurfaceNames[One]) + (Heavy ? "_Heavy" : "_Light"), Variant, BakeStep(static_cast<EGloamSurface>(One), Heavy == 1, Variant), VoiceRate, 1, 0.09f + 0.46f * (Heavy ? 0.8f : 0.4f), false);
			}
		}
	}
	for (int32 One = 0; One < static_cast<int32>(EGloamFar::Count); ++One)
	{
		if (!Asked("far", FarNames[One])) { continue; }
		for (int32 Variant = 0; Variant < FarVariants; ++Variant) { Save("far", FarNames[One], Variant, BakeFar(static_cast<EGloamFar>(One), Variant), FarRate, 1, 0.65f, false); }
	}
	for (int32 One = 0; One < GloamCount<EGloamFolk>(); ++One)
	{
		if (!Asked("murmur", FolkNames[One])) { continue; }
		for (int32 Variant = 0; Variant < MurmurVariants; ++Variant) { Save("murmur", FolkNames[One], Variant, BakeMurmur(static_cast<EGloamFolk>(One), Variant), VoiceRate, 1, 0.42f, false); }
	}
	for (int32 One = 0; One < static_cast<int32>(EGloamHum::Count); ++One)
	{
		const EGloamHum Which = static_cast<EGloamHum>(One);
		if (Asked("hum", HumNames[One])) { Save("hum", HumNames[One], 0, BakeHum(Which), HumRate(Which), IsWide(Which) ? 2 : 1, HumLoudness(Which), true); }
	}
	for (int32 Place = 0; Place < MusicPlaces; ++Place)
	{
		const char* Name = Place < TitlePlace ? BiomeNames[Place] : Place == TitlePlace ? "Title" : "Home";
		if (!Asked("music", Name)) { continue; }
		for (int32 Layer = 0; Layer < static_cast<int32>(EGloamLayer::Count); ++Layer)
		{
			if (Place >= TitlePlace && Layer > 1) { continue; }
			const auto Which = static_cast<EGloamLayer>(Layer);
			const auto Samples = Place < TitlePlace ? GloamScore::Render(GloamScore::Write(Place, Place * 5 + 1, 827), Which) : BakeMusic(Place, Which);
			Save("music", std::string(Name) + "_" + LayerNames[Layer], 0, Samples, MusicRate, 2, 1.f, true);
		}
	}
	fclose(Index);
	return 0;
}
