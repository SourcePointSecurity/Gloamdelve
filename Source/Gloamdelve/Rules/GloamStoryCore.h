// Stories kept outside the program, the part that needs no Unreal: crossings, echoes, talks and rumours as they stand in
// Content/Stories/*.txt, and every rule about them. ROUND_6.md, C1 to C6 and H2.
// Rules/GloamStories.* reads the files and knows the hero; Rules/GloamChoices.* keeps what must be kept; Ahead/Core/Crossings
// builds and tests this file alone, and Tools/check_stories.py checks the texts.
//
// Words. A STEP is one floor entered for the first time, boss floors too: everything that waits is counted in steps, never in
// hours and never in depth, because a hero may travel. An answer PLANTS an echo; an echo ARRIVES.
// Nothing here throws, and nothing here rolls a die that is not made from a seed.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace GloamStoryCore
{
	enum class EKind : uint8_t { Crossing, Echo, Talk, Rumour, Count };
	enum class EMood : uint8_t { Mixed, Good, Bad };

	// How an echo comes. Letters and prices are there on arrival, visitors stand somewhere, ambushes wait in a room, help waits for a
	// bad moment.
	enum class EForm : uint8_t { None, Letter, Visitor, Trader, Ambush, Room, Help, Price, Elite, Gift };

	enum class EDo : uint8_t
	{
		Fight, Ambush, Elite,                            // now, awake; later, in a room; one with a name
		Loot, Chest, Lens, Parts, Tonic, Heal, Xp, Filings, Fine, Gamble, Boon, Shop,
		Show, Open,                                      // on the map; one secret room
		Hush, Loud, Dark, Wake,                          // how far foes notice, in percent; seconds; cm
		Helper, Carry,                                   // somebody fights beside you on this floor; carries that many foes off
		Power, Person, Trust,                            // other parts of round six, see GloamStories::Hooks
		Count
	};

	enum class ENeed : uint8_t { Trade, Class, Origin, Habit, Power, Companion };

	struct FDo
	{
		EDo Verb = EDo::Xp;
		std::string Name;                                // a foe, a rarity, a boon, a person
		int Amount = 0;
	};

	struct FNeed
	{
		ENeed Kind = ENeed::Trade;
		std::string Name;
		int Grade = 0;
	};

	// One group: at most one of its echoes comes. The chances are in percent, what is missing to 100 is nothing.
	struct FPlant
	{
		std::vector<std::pair<std::string, int>> Any;
	};

	struct FAnswer
	{
		std::string Id;                                  // saved with the crossing
		std::string Text;
		std::string Hint;
		std::string Reply;
		std::vector<FNeed> Needs;
		int Filings = 0;                                 // before Worth()
		int Tonics = 0;
		int Health = 0;                                  // percent; never fells anybody
		std::vector<FDo> Does;
		std::vector<FPlant> Plants;
		bool AsksNothing() const { return Needs.empty() && Filings == 0 && Tonics == 0 && Health == 0; }
	};

	// A figure or a thing that stands there.
	struct FLook
	{
		std::string Name;                                // SK_ for a body, SM_ for a thing
		std::string Act;                                 // bodies: what it does
		int Largest = 0;                                 // things: longest side in cm, 0 for their own size
		int Right = 0;                                   // cm from the middle
		int Back = 0;
	};

	struct FStory
	{
		EKind Kind = EKind::Crossing;
		std::string Id;                                  // saved: never renamed
		std::string Name;
		std::string Speaker;
		int Wave = 1;
		int FromFloor = 1;
		std::vector<std::string> Lands;                  // none: everywhere
		std::vector<FLook> Bodies;
		std::vector<FLook> Things;
		std::vector<std::string> Says;
		std::vector<FAnswer> Answers;
		std::vector<FDo> Does;                           // echoes and rumours: what comes with them
		EForm Form = EForm::None;
		EMood Mood = EMood::Mixed;
		int WhenFrom = 2;                                // steps
		int WhenTo = 6;
		std::string Why;
		std::string Found;                               // rumours: the line when it turns out to be true
		std::string Puts;                                // rumours: beast, piece, person, ambush or gift
		int Line = 0;                                    // where it begins, for complaints
	};

	class FBook
	{
	public:
		// Adds what one file holds. A story with a mistake is left out and named in Out, the others still count.
		void Read(std::string_view Text, std::string_view FileName, std::vector<std::string>& Out);
		// What only the whole book can tell: echoes that do not exist, crossings without an open answer, lines that are too long.
		void Check(std::vector<std::string>& Out) const;

		const FStory* Find(EKind Kind, std::string_view Id) const;
		std::vector<const FStory*> All(EKind Kind, std::string_view Starts = {}) const;
		int Num(EKind Kind) const;
		bool IsEmpty() const { return Stories.empty(); }
		void Reset() { Stories.clear(); Index.clear(); }

	private:
		std::vector<FStory> Stories;
		std::unordered_map<std::string, int> Index;      // kind and id
	};

	const char* WordOf(EDo Verb);
	const char* WordOf(EForm Form);
	int Words(std::string_view Text);
	int ReadingWords(const FStory& Story);                // everything on the box, answers and the longest reply

	// ------------------------------------------------------------ Dice

	uint32_t Hash(std::string_view Text);
	uint32_t Mix(uint32_t Seed, uint32_t A, uint32_t B = 0);
	int Below(uint32_t Seed, int Count);                  // 0..Count-1
	double Share(uint32_t Seed);                          // 0..1

	// ------------------------------------------------------------ Who asks

	// What the rules must know of a hero. A system that is not in the game yet hides its answers instead of greying them.
	struct FWho
	{
		std::string Class;
		std::string Origin;
		std::unordered_map<std::string, int> Trades;
		std::unordered_map<std::string, int> Powers;     // -100..100
		std::vector<std::string> Habits;
		bool bTrades = false;
		bool bOrigins = false;
		bool bPowers = false;
		bool bHabits = false;
		bool bCompanion = false;
		bool bFindsWords = false;                        // Listening 3: one more answer, see Offers
		int Filings = 0;
		int Tonics = 0;
		float Health = 1.f;                              // share
		int Floor = 1;
	};

	enum class EOpen : uint8_t { Open, Grey, Hidden };

	struct FOffer
	{
		int Answer = 0;
		EOpen State = EOpen::Open;
		std::string Why;                                 // grey: what is missing
		std::string Price;                               // what it costs now, in words; may be empty
		int Filings = 0;                                 // scaled to the floor
		int Tonics = 0;
		int Health = 0;
	};

	int Worth(int Filings, int Floor);                    // a price of floor one on this floor
	std::vector<FOffer> Offers(const FStory& Story, const FWho& Who);       // at most one grey, at least one open

	// ------------------------------------------------------------ Crossings

	inline constexpr int CrossingFrom = 6;                // the floor menu's row says the same
	inline constexpr int FloorsOfDescent = 5;             // four floors and a boss
	inline constexpr int CrossingsOfDescent = 2;

	bool IsCrossingStep(uint32_t HeroSeed, int Walk);     // Walk: how many normal floors the hero has entered, from 1
	// Pile: ids in the order they were met on this computer, oldest first. Null only when the book has none that may come.
	const FStory* PickCrossing(const FBook& Book, const std::vector<std::string>& Pile, uint32_t Seed, std::string_view Land, int Floor, int Waves);
	void MovePile(std::vector<std::string>& Pile, const std::string& Id);

	// ------------------------------------------------------------ Echoes

	inline constexpr int MostWaiting = 5;
	inline constexpr int OldestEcho = 8;                  // steps

	struct FWaiting
	{
		std::string Echo;
		std::string From;                                // the crossing or whatever planted it, for the life page
		int Planted = 0;                                 // step
		int Due = 0;                                     // step
	};

	bool IsBossDepth(int Floor);
	std::vector<std::string> Chosen(const FAnswer& Answer, uint32_t Seed);   // which echoes this answer plants, decided now and kept
	// Finds a step for it on which nothing else is due and which will not be a boss floor. False when five wait already.
	bool Plant(const FBook& Book, std::vector<FWaiting>& Waiting, const std::string& Echo, const std::string& From, int Step, int Floor, uint32_t Seed);
	int Arriving(const std::vector<FWaiting>& Waiting, int Step, int Floor);        // index, -1 for none. One on a floor, none on a boss floor

	// ------------------------------------------------------------ Those who kneel

	inline constexpr float KneelBelow = 0.25f;            // health
	inline constexpr float KneelChance = 0.35f;
	inline constexpr float KneelSeconds = 8.f;
	inline constexpr int PowerLetGo = 8;
	inline constexpr int PowerTake = -6;
	enum class EKneel : uint8_t { LetGo, Ask, Take, Come, Count };

	const char* WordOf(EKneel Answer);
	bool MayKneel(uint32_t FloorSeed, int Pack);          // the same answer however often it is asked
	FStory KneelTalk(const FBook& Book, std::string_view Foe, uint32_t Seed, bool bCome);    // the talk of this kind of foe with its answers
	bool AskTellsSecret(uint32_t Seed);                   // else: an ambush, shown on the map
	std::string KneelEcho(EKneel Answer, uint32_t Seed);  // empty for none

	// ------------------------------------------------------------ Debts

	inline constexpr int DebtSteps = 6;
	inline constexpr int DebtOnTop = 20;                  // percent
	inline constexpr int LeastLoan = 200;
	inline constexpr int MostLoan = 2000;

	enum class EWork : uint8_t { Foes, Elites, Chests, Count };              // saved as a number: never move
	enum class EDebt : uint8_t { None, Open, Late, Working };

	std::vector<int> Loans(int Floor);                    // what the trader would lend now, smallest first
	int Owed(int Borrowed);
	EDebt DebtNow(int Owing, int Due, int WorkUntil, int Step);
	EWork WorkFor(uint32_t Seed);
	int WorkCount(EWork Work, int Owing);
	const char* WordOf(EWork Work);

	// ------------------------------------------------------------ Rumours

	struct FHeard
	{
		std::string Id;
		int Road = 0;                                    // which of the roads offered
		int Floor = 0;                                   // which floor of that stretch, 0..3
		bool bTrue = true;
	};

	inline constexpr int RumoursHeard = 3;
	std::vector<FHeard> Hear(const FBook& Book, uint32_t Seed, int Roads, const std::vector<std::string>& Lately);
	std::string Filled(std::string Text, std::string_view Where);            // puts the road's name in the place of {where}
}
