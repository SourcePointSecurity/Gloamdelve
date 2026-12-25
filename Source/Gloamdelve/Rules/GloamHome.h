// The people a hero brings home, and what they think of him. Round six, G1 and G2.
//
// Twenty-four people live below. A hero can meet twelve of them, chosen at his birth. Whoever was helped asks for a bed; the harbour
// has six. Each brings one service and one custom, and a second service from the second step of liking on. When a boss has fallen,
// everybody weighs what the hero did on the way there and moves by one step at most; who stands at -3 packs, and goes if the next
// descent was no better. Whoever has gone writes letters.
//
// Everything here is a plain function on the saved hero. The people are rows (Tables/home_people.txt), not an enum: the five of the
// harbour stay the only EGloamFolk, and they never leave. World: World/GloamCrew (on the deck), World/GloamHomeBelow (in the delve).
#pragma once

#include "GloamTypes.h"

namespace GloamHome
{
	inline constexpr int32 Beds = 6;
	inline constexpr int32 Meets = 12;                  // of the twenty-four, for one hero
	inline constexpr int32 Lowest = -3;
	inline constexpr int32 Highest = 3;
	inline constexpr int32 SecondFrom = 2;              // the step that opens the second service
	inline constexpr int32 FriendFrom = 1;              // from here on they expect more than one good thing, and tell more about themselves
	inline constexpr int32 ServesFrom = -1;             // below this they do nothing for the hero until they think better of him
	inline constexpr int32 PutBy = 3;                   // materials that everybody who is fond of the hero lays aside after a boss
	inline constexpr int32 MostLetters = 20;

	enum EWhere : int32 { Waits = 0, LivesHere = 1, Gone = 2 };
	enum class ETrouble : uint8 { Caged, Lost, Owed, Stuck };
	enum class ELine : uint8 { Meet, Ask, Day, Warm, Cold, Warn, Leave, Letter, Count };

	// ---- The rows.
	struct FPerson
	{
		FName Id;
		FText Name;
		FText Trade;
		FName Body;                                     // one of six shared ones: SK_Crew_<Body>, with SM_CrewHead_<Id> on it
		FName StandIn;                                  // a body of round four
		FLinearColor Coat = FLinearColor::White;
		ETrouble Trouble = ETrouble::Lost;
		FName Likes[3];
		FName Hates[2];
		FText Custom;
		FName Service[2];
		FText Title[2];
		FText Does[2];
		TArray<FText> Lines[static_cast<int32>(ELine::Count)];
	};
	const TArray<FPerson>& People();                    // GloamHomeRows.cpp, made by Tools/make_home_rows.py
	const FPerson* Find(FName Id);
	const FPerson* Giver(FName Service, int32* OutWhich = nullptr);

	struct FWord
	{
		FName Id;
		FName Source;                                   // what is counted
		float Limit = 1.f;
		bool bAtMost = false;                           // counts when there was no more than that
		FText Says;                                     // "finding hidden places"
		FText Pleased;
		FText Hurt;
	};
	const TArray<FWord>& Words();
	const FWord* FindWord(FName Id);

	// ---- Dice. From the hero and from what is asked, so that loading again gives the same answer. FName has no hash that lasts.
	uint32 Mark(FName Word);
	int32 Dice(const FGloamHeroSave& Hero, FName What, int32 Which = 0, int32 Part = 0);
	int32 FloorPay(const FGloamHeroSave& Hero);         // about what a floor pays in filings where the hero is; prices and gifts go by it

	// ---- Meeting them.
	TArray<FName> MeetsOf(int32 HeroSeed);              // the twelve, in the order they turn up
	FName PersonOn(const FGloamHeroSave& Hero, int32 Floor);       // who is to be found on this floor; None: nobody
	bool MayMeet(const FGloamHeroSave& Hero, FName Id);            // one of the twelve, and not met yet
	int32 PriceOf(const FGloamHeroSave& Hero, FName Id);           // of their debt, for ETrouble::Owed
	bool Meet(FGloamHeroSave& Hero, FName Id);          // helped: from now on they wait for a bed
	const FGloamHomePerson* StateOf(const FGloamHeroSave& Hero, FName Id);
	FGloamHomePerson* StateOf(FGloamHeroSave& Hero, FName Id);

	// ---- Beds.
	TArray<FName> Those(const FGloamHeroSave& Hero, EWhere Where);
	bool Lives(const FGloamHeroSave& Hero, FName Id);
	using FMoreBeds = int32 (*)(const FGloamHeroSave&);
	void AlsoBeds(FMoreBeds Who);                       // an origin of round six gives one more: whoever knows says so here, once
	int32 BedsOf(const FGloamHeroSave& Hero);
	bool HasFreeBed(const FGloamHeroSave& Hero);
	bool TakeIn(FGloamHeroSave& Hero, FName Id, FName Instead = NAME_None);     // Instead: who goes; needed when all beds are taken
	bool SendOn(FGloamHeroSave& Hero, FName Id);        // no bed for a guest, or a bed taken away: letters from now on
	bool MayComeBack(const FGloamHeroSave& Hero, FName Id);        // left as a friend, and two descents ago
	bool AskBack(FGloamHeroSave& Hero, FName Id);       // waits for a bed again

	// ---- What they think.
	void Count(FGloamHeroSave& Hero, FName Source, float By);      // from the deeds; only while there is somebody to count for
	float Counted(const FGloamHeroSave& Hero, FName Source);
	bool IsTrue(const FGloamHeroSave& Hero, const FWord& Word);
	// Which way somebody on this step turns, by good things less bad ones. The higher they stand, the more it takes to rise and to stay, so
	// everybody settles where the way this hero plays puts them, and a different descent moves them. Paper/home/likes.py compares the rules.
	int32 TurnOf(int32 Step, int32 Sum, bool bBad);
	int32 Weigh(const FGloamHeroSave& Hero, const FPerson& Person, FName& OutWhy);        // -1, 0 or 1; what they would do now
	void Vote(FGloamHeroSave& Hero, FName Id, int32 By);           // something at the harbour pleased or hurt them
	struct FChange { FName Id; int32 By = 0; bool bWarned = false; bool bLeft = false; EGloamPart Part = EGloamPart::None; };      // Part: PutBy of it were laid aside
	EGloamPart PartAside(const FGloamHeroSave& Hero, FName Id);    // what this person would lay aside in this descent
	// A boss has fallen. Everybody weighs, somebody may leave, letters come, debts are paid, a new descent begins. Not the happening.
	TArray<FChange> EndDescent(FGloamHeroSave& Hero);
	FText StepName(int32 Step);                         // "cold" .. "fond"
	FText StepMeans(int32 Step);                        // what somebody does and expects on this step, in one line for the page
	FText WhyLine(const FGloamHomePerson& State);       // what they say about their last change; empty when there was none

	// ---- What they say.
	FText Line(FName Id, ELine Kind, int32 Which = 0);
	FText NextLine(FGloamHeroSave& Hero, FName Id);     // by their mood, none twice before all were said. Dice from the visit
	int32 Unread(const FGloamHeroSave& Hero);
	bool ReadLetter(FGloamHeroSave& Hero, int32 Index); // takes out what is enclosed

	// ---- Services. A service of which the other half belongs to a part of the game that is not there (hired hands, vows) is not
	// offered; then the person's second service is open from the start, so nobody ever comes with empty hands. Whoever makes that
	// part says Provide once at the start of the program.
	void Provide(FName Service);
	bool IsProvided(FName Service);
	bool IsOpen(const FGloamHeroSave& Hero, FName Service);        // the person lives here, and likes the hero well enough
	bool IsReady(const FGloamHeroSave& Hero, FName Service);       // and it was not used in this descent
	bool Use(FGloamHeroSave& Hero, FName Service);      // marks it
	bool IsFirstFloor(int32 Floor);                     // of a descent

	// One question for each that others have to ask. All give the plain value when nobody lives here who does it.
	int32 MoreBrews(const FGloamHeroSave& Hero);        // Ysmay
	int32 MoreCards(const FGloamHeroSave& Hero);        // Bettany, when a habit is dealt
	int32 FloorsLess(const FGloamHeroSave& Hero);       // Weir: of a job
	int32 GoalOf(const FGloamHeroSave& Hero, int32 Need);          // Weir: of the side goal
	bool PapersHold(const FGloamHeroSave& Hero);        // Nineteen: one descent in three
	int32 MoreScars(const FGloamHeroSave& Hero);        // Pallas: treatments in this descent that are still free
	int32 MoreDebts(const FGloamHeroSave& Hero);        // Sark
	int32 MoreHands(const FGloamHeroSave& Hero);        // Dunn and Dunn: hired hands for the same fee
	int32 MoreVows(const FGloamHeroSave& Hero);         // Jory
	float ArmorRaiseShare(const FGloamHeroSave& Hero);  // Una: on the price of raising what is worn on the body
	int32 MoreSecrets(const FGloamHeroSave& Hero);      // Perrin
	int32 OpenFloor(const FGloamHeroSave& Hero);        // Perrin: the step of this descent whose map lies open; 0: none
	float RoomLight(const FGloamHeroSave& Hero, float Share);      // Thessa: half of what is missing to 1 comes back
	float LossOfFall(FGloamHeroSave& Hero, float Share);           // Pallas: 0 for the first fall of a descent, and marks it
	int32 BarrelsAtBoss(const FGloamHeroSave& Hero);    // Corrin
	float BossWeak(const FGloamHeroSave& Hero);         // Jory

	// ---- Services that are pressed. False changes nothing.
	bool CanSwapRoad(const FGloamHeroSave& Hero);
	EGloamRoad RoadInstead(const FGloamHeroSave& Hero, EGloamRoad Offered);     // what Dov would lay there. None: nothing
	bool SwapRoad(FGloamHeroSave& Hero, EGloamRoad Offered);       // afterwards GloamRoadPick::Prepare
	bool KeepReward(FGloamHeroSave& Hero);              // Dov: one crossing a descent costs nothing. Before the road is paid out
	int32 TradePrice(const FGloamHeroSave& Hero);       // Grist: 3 or 2; 0 when he does not live here
	bool Trade(FGloamHeroSave& Hero, EGloamPart From, EGloamPart To);
	struct FDish { FName Id; FText Name; FText Does; EGloamStat Stat = EGloamStat::Health; float Value = 0.f; };
	const TArray<FDish>& Dishes();
	bool Cook(FGloamHeroSave& Hero, FName Dish);
	FGloamAffix DishLine(const FGloamHeroSave& Hero);   // Value 0: nothing was eaten
	int32 LoanOf(const FGloamHeroSave& Hero);           // Sark: what she would give now, 0 when she would not
	bool Borrow(FGloamHeroSave& Hero);
	bool StrikeContract(FGloamHeroSave& Hero, int32 Index);        // Bettany
	bool RaiseFree(FGloamHeroSave& Hero, int32 PackIndex);         // Una. The caller rebuilds the sheet
	EGloamPart FormPart(const FGloamHeroSave& Hero);    // Nineteen: what the form would pay in; None when he has done it already
	int32 FillForm(FGloamHeroSave& Hero);               // how many came of it
	int32 DearPrice(const FGloamHeroSave& Hero, int32 PackIndex);  // Mirelle, three times the worth; 0: she does not want it
	bool SellDear(FGloamHeroSave& Hero, int32 PackIndex);
	bool BeginBout(FGloamHeroSave& Hero, bool bHard);   // Bo: one a descent, plain or hard
	int32 WinBout(FGloamHeroSave& Hero, bool bHard, bool& bOutLens);     // filings, and a lens after a hard one
	// Mirelle's two lines: pay first, then look, then choose 0 the old one, 1 or 2.
	int32 LinesPrice(const FGloamHeroSave& Hero, int32 PackIndex, int32 LineIndex);
	bool LayLines(FGloamHeroSave& Hero, int32 PackIndex, int32 LineIndex);
	int32 LinesItem(const FGloamHeroSave& Hero);        // the cell of the thing that lies there; INDEX_NONE
	FGloamAffix LineOffer(const FGloamHeroSave& Hero, int32 Which);              // 0 to 2
	bool ChooseLine(FGloamHeroSave& Hero, int32 Which);

	// ---- Coming home. Once for each visit: the net, what the Passenger does. Returns the services that did something loud.
	TArray<FName> CameHome(FGloamHeroSave& Hero);
	struct FGift { FName Id; FText Name; int32 Count = 1; EGloamPart Part = EGloamPart::None; };
	TArray<FGift> GiftsNow(const FGloamHeroSave& Hero); // on the bed: none, one or two
	bool TakeGift(FGloamHeroSave& Hero, int32 Index);
	int32 TakeTonics(FGloamHeroSave& Hero);             // promised ones; the caller hands them out

	void Repair(FGloamHeroSave& Hero);                  // from UGloamHero::Repair
}
