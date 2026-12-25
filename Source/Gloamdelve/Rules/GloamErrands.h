// The errands of the five people of the Mooring: 25 of them, each with two ends, and what each end changes for good.
// Everything here is a plain rule on the saved hero. Who wants to know a result asks Chose, or one of the small functions
// below that have the figure in them; nobody is told. The world's part is in World/GloamErrandsBelow.h.
//
// Saved in Errands of the hero: one state for each id from Orla1 to Tobit5. After an errand has ended its Have is free, and
// remembers what the result needs to know ("once a stretch": the last stretch it was used in). A few notes that no single
// number can hold stand beside them under names that begin with an id and a dot: "Pell3.GlassLance.1".
#pragma once

#include "GloamTypes.h"

namespace GloamErrands
{
	inline constexpr int32 PerPerson = 5;
	inline constexpr int32 MostCarried = 3;
	inline constexpr int32 FirstFloor = 10;                        // as in Rules/GloamFirsts.h: what the player finds on his third visit
	inline constexpr int32 FloorsBetween = 3;                      // deeper than when the last one ended, or a boss

	enum EStage : int32 { Open = 0, Carried = 1, Done = 2, Ended = 3 };

	struct FErrand
	{
		FName Id;
		EGloamFolk Who = EGloamFolk::Orla;
		int32 Number = 1;                                          // 1..PerPerson
		int32 Need = 1;                                            // how often, how many
		bool bBring = false;                                       // counted at the Mooring from what the hero has, not below
		FText Name;
		FText Story;                                               // what they say when they ask
		FText Task;                                                // what to do, one line
		FText Back;                                                // what they say when it is done
		FText Pick[2];                                             // the two ends, a few words
		FText Gives[2];                                            // what each changes, in plain figures
		FText Thanks[2];                                           // what they say to it
		FText After[2];                                            // one of their lines from then on
	};

	const TArray<FErrand>& All();                                  // by person, then by number
	const FErrand* Find(FName Id);
	FName IdOf(EGloamFolk Who, int32 Number);                      // Number from 1

	// The one question everybody may ask: 0 when it has not ended, else 1 or 2.
	int32 Chose(const FGloamHeroSave& Hero, FName Id);

	// ---- The way of an errand.
	int32 StageOf(const FGloamHeroSave& Hero, FName Id);
	int32 HaveOf(const FGloamHeroSave& Hero, FName Id);            // for things to bring: what the hero has now
	bool IsCarried(const FGloamHeroSave& Hero, FName Id);          // and the task is not done yet
	int32 CountCarried(const FGloamHeroSave& Hero);                // of all people, done ones that wait for their end too
	TArray<FName> CarriedOnes(const FGloamHeroSave& Hero);
	FName NowOf(const FGloamHeroSave& Hero, EGloamFolk Who);       // the errand of this person that is open, carried or done; None: nothing now
	bool HasNews(const FGloamHeroSave& Hero, EGloamFolk Who);      // something new to ask, or something is done
	FText NextWhen(const FGloamHeroSave& Hero, EGloamFolk Who);    // when nothing is open: what has to happen first
	FText TaskLine(const FGloamHeroSave& Hero, FName Id);          // "Set off 30 reactions: 12"
	bool Take(FGloamHeroSave& Hero, FName Id);
	bool PutBack(FGloamHeroSave& Hero, FName Id);                  // keeps what was counted
	bool Count(FGloamHeroSave& Hero, FName Id, int32 By = 1);      // true when it changed something; only while carried
	bool SetHave(FGloamHeroSave& Hero, FName Id, int32 Have);      // for the ones that begin again when they are broken off
	bool Look(FGloamHeroSave& Hero);                               // at home: what was to be brought is here, or not any more
	bool AtHome(FGloamHeroSave& Hero);                             // the hero has just come to the Mooring: Look, and whether the pack is empty
	bool BossWon(FGloamHeroSave& Hero);                            // opens the next errand of whoever waits
	bool CountPathKill(FGloamHeroSave& Hero, EGloamSpell Skill, int32 Path);     // for Two Paths
	int32 PathKills(const FGloamHeroSave& Hero, EGloamSpell Skill, int32 Path);
	EGloamSpell BestPathSkill(const FGloamHeroSave& Hero);         // the one that is furthest, None before the first

	// What an end may ask for. Which of them it wants says Wants.
	enum class EWants : uint8 { Nothing, LensThree, LensFive, ItemFive, SetName };
	struct FEnd
	{
		EGloamLens Lens = EGloamLens::None;
		int32 PackIndex = INDEX_NONE;                              // ItemFive
		FName Set;                                                 // SetName
	};
	EWants Wants(FName Id, int32 Choice);
	// Choice 1 or 2. Takes what was to be brought and gives what is given at once. False changes nothing; OutWhy says why.
	bool End(FGloamHeroSave& Hero, FName Id, int32 Choice, const FEnd& With = FEnd(), FText* OutWhy = nullptr);
	TArray<int32> StepFiveItems(const FGloamHeroSave& Hero);       // places in the pack

	EGloamPart PartWanted(const FGloamHeroSave& Hero, FName Id, int32 Dice = 0);      // what an errand still lacks of things to bring, None when nothing
	void GiveWhatIsAsked(FGloamHeroSave& Hero, FName Id);          // for the console and the tests: the hero has all of it

	void Repair(FGloamHeroSave& Hero);                             // from UGloamHero::Repair, before the pack and the lenses

	// ---- What the ends do, with the figures in them. Without the end they give what is true for everybody.
	// Orla
	bool ShowsSecrets(const FGloamHeroSave& Hero, int32 Floor);    // Orla1, 1: first floor of a stretch
	bool ShowsHatch(const FGloamHeroSave& Hero, int32 Floor);      // Orla1, 2: third floor
	float CrossingKeeps(const FGloamHeroSave& Hero);               // Orla2, 1: share of the road's reward after a crossing, 0 or 0.5
	bool CrossesAt(const FGloamHeroSave& Hero, int32 Step);        // Orla2, 2: Step 1..5 inside the stretch; the third for everybody, the second too
	float RoadLuck(const FGloamHeroSave& Hero, EGloamRoad Road);   // Orla3, 1: to be added
	bool OmenRests(const FGloamHeroSave& Hero, EGloamRoad Road, int32 Floor);   // Orla3, 2: the road brings no omen here
	bool LightsFirstRoom(const FGloamHeroSave& Hero);              // Orla4, 1
	float FreshXp(const FGloamHeroSave& Hero, bool bFirstFloorOut);              // Orla4, 2: factor on experience
	bool SeesNextRoads(const FGloamHeroSave& Hero);                // Orla5, 1
	bool MayRedraw(const FGloamHeroSave& Hero);                    // Orla5, 2: still free in the stretch of the chart
	bool NoteRedrawn(FGloamHeroSave& Hero);
	// Bram
	int32 RaiseCost(const FGloamHeroSave& Hero, const FGloamItem& Item, int32 ToLevel);      // Bram1, 1
	int32 RerollCost(const FGloamHeroSave& Hero, const FGloamItem& Item);                    // Bram1, 2
	float OneMoreLine(const FGloamHeroSave& Hero);                 // Bram2, 1: chance for made gear
	int32 SalvageWorth(const FGloamHeroSave& Hero, const FGloamItem& Item);                  // Bram2, 2
	bool DoorShieldWaits(const FGloamHeroSave& Hero);              // Bram3, 1: the next bailiff drops it
	bool NoteDoorShield(FGloamHeroSave& Hero);
	FGloamItem DoorShield(const FGloamHeroSave& Hero);
	bool SellsProofCoat(const FGloamHeroSave& Hero);               // Bram3, 2
	FGloamItem ProofCoat(const FGloamHeroSave& Hero, EGloamSlot Slot);           // helmet, chest, gloves or boots; the same one until it is bought
	int32 ProofCoatPrice(const FGloamHeroSave& Hero, EGloamSlot Slot);
	bool BuyProofCoat(FGloamHeroSave& Hero, EGloamSlot Slot);
	const FGloamItemBase* OwnBase(FName Id);                       // the things only errands bring. GloamRules::FindBase asks here last; null for all others
	FName LooksLike(FName Base);                                   // the picture and the clothes of these are those of another thing
	bool IsShotProof(const FGloamItem& Item);
	float ShotScale(const FGloamHeroSave& Hero);                   // factor on harm from shots: 0.9 with one piece of it on, never less
	int32 PartsLess(const FGloamHeroSave& Hero);                   // Bram4, 2: off each kind of part an improvement asks for
	int32 SignOf(const FGloamItem& Item);                          // never 0
	bool IsSigned(const FGloamHeroSave& Hero, const FGloamItem& Item);           // Bram5, 1
	// Pell
	float JoinSkips(const FGloamHeroSave& Hero);                   // Pell1, 1: chance
	int32 GrindPrice(const FGloamHeroSave& Hero, EGloamLens Kind, int32 Quality);            // Pell1, 2
	float HeronWait(const FGloamHeroSave& Hero);                   // Pell2, 2: seconds more before a heron shoots
	bool PathsAnywhere(const FGloamHeroSave& Hero);                // Pell3, 1: at a bench everybody may change them
	int32 MoreRank(const FGloamHeroSave& Hero, EGloamSpell Skill); // Pell3, 2: 1 for one skill
	bool GrindsTwo(const FGloamHeroSave& Hero);                    // Pell4, 1: another lens with each that is ground
	EGloamLens SecondLens(const FGloamHeroSave& Hero, EGloamLens First);         // which one that is
	float FireHealth(const FGloamHeroSave& Hero);                  // Pell4, 2: share of health, 0 or 0.05
	int32 TrayRoom(const FGloamHeroSave& Hero);                    // Pell5, 2: 60 or 90
	// Marrow
	int32 MoreOffers(const FGloamHeroSave& Hero);                  // Marrow1, 1
	int32 OfferPrice(const FGloamHeroSave& Hero, int32 Price, bool bAtHome);     // Bram4, 1 and Marrow1, 2 and Marrow3, 2; 0 when it is free
	bool OfferIsFree(const FGloamHeroSave& Hero, bool bAtHome);
	bool NoteBought(FGloamHeroSave& Hero, bool bAtHome);           // uses up what was free
	bool BuysItems(const FGloamHeroSave& Hero);                    // Marrow2, 1
	int32 SellWorth(const FGloamHeroSave& Hero, const FGloamItem& Item);
	bool Sell(FGloamHeroSave& Hero, int32 PackIndex);
	bool Betters(const FGloamHeroSave& Hero, FGloamItem& Item);    // Marrow2, 2: rolls once for this item; true when it was made better
	bool WearsCoat(const FGloamHeroSave& Hero);                    // Marrow3, 1
	bool CoatOn(const FGloamHeroSave& Hero);                       // this hero has it on. Any hero may, once one of them has kept it
	bool SetCoat(FGloamHeroSave& Hero, bool bOn);
	struct FPartOffer { EGloamPart Part = EGloamPart::None; int32 Count = 0; int32 Price = 0; bool bSold = false; };
	TArray<FPartOffer> PartOffers(const FGloamHeroSave& Hero);     // Marrow4, 1: three kinds a stretch
	bool BuyParts(FGloamHeroSave& Hero, int32 Index);
	FName SetOrdered(const FGloamHeroSave& Hero);                  // Marrow4, 2
	bool OrderSet(FGloamHeroSave& Hero, FName Set);
	bool PieceWaits(const FGloamHeroSave& Hero);                   // one a stretch
	FGloamItem PieceOffer(const FGloamHeroSave& Hero);
	int32 OfferPriceOfPiece(const FGloamHeroSave& Hero, const FGloamItem& Item);
	bool BuyPiece(FGloamHeroSave& Hero);
	int32 PackRoom(const FGloamHeroSave& Hero);                    // Marrow5, 2: 40 or 48
	// Tobit
	int32 DiveAhead(const FGloamHeroSave& Hero);                   // Tobit1, 1: stretches further that he may dive, 0 or 2
	int32 StashRoom(const FGloamHeroSave& Hero);                   // Tobit1, 2: 120 or 160
	float BossStagger(const FGloamHeroSave& Hero);                 // Tobit2, 1: factor on what fills the bar of a boss
	FText WeakMoment(EGloamFoeKind Boss);                          // what he tells about it
	float BellBrings(const FGloamHeroSave& Hero);                  // Tobit2, 2: share of the loose things left lying
	float FriendUpSeconds(const FGloamHeroSave& Hero, float Plain = 40.f);       // Tobit3, 1
	float MoreBreath(const FGloamHeroSave& Hero);                  // Tobit3, 2: seconds
	float BareRing(const FGloamHeroSave& Hero);                    // Tobit4, 1: 0.06 while one ring place is empty
	float TonicScale(const FGloamHeroSave& Hero);                  // Tobit4, 2
	bool TobitWaits(const FGloamHeroSave& Hero, int32 Floor);      // Tobit5, 1: once a stretch at a boss
	bool NoteTobitCame(FGloamHeroSave& Hero, int32 Floor);
	int32 MoreTonics(const FGloamHeroSave& Hero);                  // Tobit5, 2: on top, after a visit to the Mooring

	// All that adds to the sheet by itself: Pell4 and Tobit4. GloamHarbour::Lasting takes them in and holds the caps.
	void Lasting(const FGloamHeroSave& Hero, float& InOutDamage, float& InOutHealth);

	inline constexpr int32 BigPack = 48;
	inline constexpr int32 BigTray = 90;
	inline constexpr int32 BigStash = 160;
}
