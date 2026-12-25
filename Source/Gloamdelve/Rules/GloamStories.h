// Stories in the game: reads Content/Stories/*.txt once, and knows how a hero stands so that answers can be offered to him. The
// rules themselves are in Rules/GloamStoryCore.h, which has no Unreal in it.
//
// Other parts of round six are asked here and nowhere else in the choices: trades, origins, habits, the powers, the people of the
// floating village. A part that is not in the game yet has no answers; they are hidden, not grey.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamStoryCore.h"

class UGloamHero;

namespace GloamStories
{
	// ---- The book. Never empty: when the files are missing or broken, the copy inside the program is read.
	const GloamStoryCore::FBook& Book();
	void ReadAgain();                                   // for whoever is writing stories; Gloam.Stories does it
	const TArray<FString>& Complaints();                // of the last reading

	// Waves of texts that are in use. Raised when a later wave has been read by somebody who knows the game.
	inline constexpr int32 Waves = 2;

	// ---- Words from one side to the other
	std::string Std(FName Name);
	std::string Std(const FString& Text);
	FName Name(const std::string& Text);
	FString Text(const std::string& Text);

	const char* LandOf(EGloamBiome Biome);              // as it stands in the files: "KelpGardens"
	bool KindOf(const std::string& Word, EGloamFoeKind& Out);

	// ---- Who asks
	GloamStoryCore::FWho WhoIs(const FGloamHeroSave& Hero, int32 Floor, float Health, int32 Tonics);

	// ---- What other parts of round six do for the choices. Each returns false when that part is not there.
	int32 StandingOf(const FGloamHeroSave& Hero, const std::string& Power);     // Office, Choir, Hands; 0 without the powers
	bool MovePower(FGloamHeroSave& Hero, const std::string& Power, int32 By);
	bool MeetPerson(FGloamHeroSave& Hero, const std::string& Person);
	bool MoveTrust(FGloamHeroSave& Hero, int32 By);     // of whoever walks beside him
	int32 TradeOf(const FGloamHeroSave& Hero, const TCHAR* Trade);
	void Teach(FGloamHeroSave& Hero, const TCHAR* Trade, int32 Points);
	int32 DebtsAllowed(const FGloamHeroSave& Hero);     // one, and one more with Sark
	FName OriginEcho(const FGloamHeroSave& Hero);       // None: has none, or no origin
	bool IsDebtor(const FGloamHeroSave& Hero);
	// A piece with a story of its own, for a debt that was paid to the end or for somebody who was let go. False: none is due.
	bool StoryPiece(FGloamHeroSave& Hero, bool bSpared, int32 ItemLevel, uint32 Seed, FGloamItem& Out);
	bool MayHire(const FGloamHeroSave& Hero, const std::string& Power);         // of those who kneel: only once followers exist

	// Followers are made by another part (6-F6). It says so once: how to take somebody on, and whether there is room.
	struct FHire
	{
		TFunction<bool(const FGloamHeroSave&)> HasRoom;
		TFunction<bool(const UObject* World, EGloamFoeKind Kind, const FVector& At)> Take;
	};
	FHire& Hire();
}
