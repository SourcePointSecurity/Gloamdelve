// The great armoury of round eleven: families and kinds of weapons with their rows of blows, off-hands, clothes and their weight, named
// things, sets by name, mastery, quirks, pearls and engravings. Only rules; the kits, GloamMoves and GloamWorn play them.
// The rows stand in GloamArmouryRows.cpp, which Tools/make_arms_rows.py writes from Tables/arms_*. The twenty weapons of round four keep
// their strength from GloamArsenal and only get a family and a written row here. Design: ROUND_11.md.
#pragma once

#include "GloamRules.h"
#include "Rules/GloamFindPlace.h"

enum class EGloamMove : uint8 { Cut, Jab, Lunge, Spot, Slam, Ring, Pull, Shot, Fan, Cone, Toss, Load, Count };
enum class EGloamHurt : uint8 { Edge, Point, Weight, Count };
enum class EGloamHide : uint8 { None, Hard, Soft, Wrapped, Count };
enum class EGloamHeft : uint8 { Light, Middle, Heavy, Count };

// One blow. Reach in cm, Arc in degrees for Cut and Cone, the radius for Spot.
struct FGloamMove
{
	EGloamMove Shape = EGloamMove::Cut;
	float Reach = 0.f;
	float Seconds = 0.f;
	float Arc = 0.f;
	int32 Shots = 1;                                // of a Fan
	int32 Beats = 1;                                // of a held end or a step blow, Every seconds apart
	float Every = 0.f;
	float Weight = 1.f;                             // shifts damage inside a row
	FName Clip;                                     // None: the family's clip for that shape
};

// What something does, in one word and at most four numbers. Tables/arms_words.txt says what each number means and who plays the word.
struct FGloamArmWork
{
	FName Word;
	float A = 0.f;
	float B = 0.f;
	float C = 0.f;
	float D = 0.f;
};

struct FGloamFamilyRow
{
	FName Id;
	FText Name;
	uint32 ClassMask = 0;
	FName Hands;                                    // stance
	FName StandIn;                                  // stance of today until its own clips are there
	FName Borrow;                                   // base whose model and picture stand in for its new kinds
	float StopMs = 0.f;
	TArray<FGloamMove> Spare;                       // three; a stranger blow is one of them
};

struct FGloamKindRow
{
	FName Base;
	FName Family;
	FText Name;
	int32 From = 11;                                // round it came with: 1, 4, 10 or 11
	EGloamHurt Hurt = EGloamHurt::Edge;
	float Length = 0.f;                             // of the model, cm
	float Own = 0.f;                                // above 0: strength a second that GloamArsenal gave it, in place of the shapes
	float Fit = 1.f;                                // from the sums on paper: brings it to the middle of its class
	float SpareFit[3] = { 1.f, 1.f, 1.f };          // the same for the whole row with that stranger blow in it
	float Gather = 0.6f;
	TArray<FGloamMove> Row;
	TArray<FGloamMove> HeldEnd;                     // one, or two that follow each other
	FGloamMove StepBlow;
	TArray<FGloamArmWork> Habit;
	TArray<FGloamArmWork> HeldWork;
	TArray<FGloamArmWork> StepWork;
	FText HabitText;
	FText HeldText;
	FText StepText;
	TArray<FGloamAffix> Stats;                      // empty for those of rounds four and ten
	FName Mesh;
};

struct FGloamOffhandRow
{
	FName Base;
	FName Sort;
	FText Name;
	int32 From = 11;
	uint32 ClassMask = 0;
	TArray<FGloamAffix> Stats;                      // of new ones only
	FName Mesh;
	TArray<FGloamArmWork> Act;                         // empty for those of round four: their trait stands in GloamArsenal
	FText Blurb;
};

struct FGloamClothFamily
{
	FName Id;
	FText Name;
	EGloamHeft Heft = EGloamHeft::Middle;
	TArray<FGloamArmWork> One;                         // for each place that wears it
	TArray<FGloamArmWork> Four;
	FText OneText;
	FText FourText;
};

struct FGloamClothRow
{
	FName Base;
	FName Family;
	EGloamSlot Slot = EGloamSlot::None;
	int32 Weight = 0;                               // 0, 1, 2; the body counts twice
	int32 From = 11;
	FText Name;
	TArray<FGloamAffix> Stats;
};

struct FGloamJewelRow
{
	FName Base;
	FText Name;
	EGloamSlot Slot = EGloamSlot::None;
	TArray<FGloamAffix> Stats;
	FName Icon;                                     // older base whose picture stands in
};

struct FGloamHeftRow
{
	EGloamHeft Id = EGloamHeft::Middle;
	int32 From = 0;
	int32 To = 0;
	float Slip = 480.f;                             // cm
	float Ready = 1.f;                              // factor on the waiting time of Slipstep
	float Safe = 0.25f;                             // seconds nothing hurts
	float Late = 0.18f;                             // seconds before a blow in which a dodge is a late one
	float After = 0.f;                              // less harm for AfterSeconds behind Safe
	float AfterSeconds = 0.f;
	float Stumble = 0.f;                            // seconds
	float Heard = 1.f;                              // factor on how far foes notice you
	float Step = 0.f;                               // the step blow does more
	float HeldStagger = 0.f;
	float StopGauge = 0.f;                          // for each blow stopped or dodged
	float Shove = 0.f;                              // cm that Slipstep pushes small foes
	float ShoveShare = 0.f;                         // of weapon damage
};

struct FGloamGradeRow
{
	EGloamRarity Id = EGloamRarity::Plain;
	int32 Seats = 0;
	int32 MoreOneIn = 0;                            // one in so many has a seat more
	float Stranger = 0.f;
	float Named = 0.f;
};

struct FGloamNamedRow
{
	FName Id;                                       // never rename: saved
	FName Base;
	EGloamRarity Rarity = EGloamRarity::Storied;
	EGloamBiome Region = EGloamBiome::Count;
	EGloamFoeKind Boss = EGloamFoeKind::Count;
	TArray<FGloamArmWork> Work;
	FText Name;
	FText Blurb;
};

struct FGloamPairRow
{
	FName Id;
	FName First;
	FName Second;
	TArray<FGloamArmWork> Work;
	FText Blurb;
};

struct FGloamSetRow
{
	FName Id;                                       // never rename: saved in FGloamItem::Set
	FText Name;
	uint32 ClassMask = 0;
	TArray<FName> Pieces;                           // four or six
	TArray<FText> PieceNames;
	TArray<FGloamAffix> Two;                        // lines of two pieces
	TArray<FGloamArmWork> TwoWork;                     // or a word where no line of the sheet fits
	TArray<FGloamArmWork> Four;
	TArray<FGloamArmWork> Six;
	FText TwoText;                                  // only with TwoWork: lines speak for themselves
	FText FourText;
	FText SixText;
};

struct FGloamMasteryRow
{
	FName Family;
	int32 Grade = 5;
	int32 Choice = 1;                               // 1, 2; 0 at grade 20
	TArray<FGloamArmWork> Work;
	float Fit = 1.f;                                // on the damage of the blow it changes
	FText Blurb;
};

struct FGloamQuirkRow
{
	FName Id;
	FName Needs;                                    // any, rows, held
	TArray<FGloamArmWork> Work;
	FText Name;
	FText Blurb;
};

// What a pearl gives in one of its three places: a line of the sheet or a word.
struct FGloamPearlPart
{
	TArray<FGloamAffix> Stats;
	TArray<FGloamArmWork> Work;
	FText Blurb;
	bool bSafety = false;                           // which of the two limits it counts for
	bool bCounts = true;                            // luck and experience count for neither
	bool bBothGrow = false;                         // the second number of its word grows with the size too
	float Worth = 0.f;                              // percent at size one
};

struct FGloamPearlRow
{
	FName Id;
	FText Name;
	FGloamPearlPart Parts[3];                       // weapon, body, neck
};

struct FGloamChordRow
{
	FName Id;
	FName First;
	FName Second;
	TArray<FGloamArmWork> Work;
	FText Blurb;
};

struct FGloamEngravingRow
{
	FName Id;
	bool bOffhand = false;                          // else for clothes
	EGloamBiome Region = EGloamBiome::Count;
	TArray<FGloamArmWork> Work;
	FText Name;
	FText Blurb;
};

struct FGloamFoeHide
{
	EGloamFoeKind Foe = EGloamFoeKind::Count;
	EGloamHide Hide = EGloamHide::None;
};

// The row an item plays, with its stranger blow.
struct FGloamRowNow
{
	const FGloamKindRow* Kind = nullptr;
	TArray<FGloamMove> Row;
	int32 Stranger = INDEX_NONE;                    // place in Row
	float Fit = 1.f;
};

struct FGloamFindPick
{
	FName Base;
	FName Named;                                    // None: no name
};

// Everything that works on a hero right now. Made again when gear, the weapon in hand or a choice changes, never each frame.
struct FGloamWorks
{
	struct FOne
	{
		FGloamArmWork Work;
		FName Source;                               // id of the thing it comes from
	};

	TArray<FOne> All;
	TArray<FGloamAffix> Lines;                      // of pearls, for the sheet. Those of two pieces of a set come with the set itself
	float FamilyDamage = 0.f;                       // share more with the weapon in hand
	float StepFit = 1.f;                            // factors of the mastery choices on step blow, held end and row
	float HeldFit = 1.f;
	float RowFit = 1.f;

	const FGloamArmWork* Find(FName Word) const;       // the first
	float Sum(FName Word) const;                    // of the first numbers
	bool Has(FName Word) const { return Find(Word) != nullptr; }
};

namespace GloamArmoury
{
	// ---- Kinds of FGloamItemNote that belong to the armoury.
	namespace Notes
	{
		extern const FName Named;                   // Row: the named thing
		extern const FName Stranger;                // Row: family, Count: which of its spare blows
		extern const FName Notch;                   // Count: foes that fell to it
		extern const FName Quirk;                   // Row: quirk, Count: 1 or 2
		extern const FName Called;                  // Count: the two words its hero gave it
		extern const FName Pearl;                   // Row: pearl, Count: size 1 to 3
		extern const FName Engraved;                // Row: engraving
		extern const FName Dye;                     // Row: dye
	}

	inline constexpr int32 AwakeMost = 4;
	inline constexpr int32 TopGrade = 20;
	inline constexpr float GradeDamage = 0.004f;    // for each grade
	inline constexpr int32 FirstNotch = 120;
	inline constexpr int32 SecondNotch = 500;
	inline constexpr int32 NameNotch = 1000;
	inline constexpr int32 StoneMost = 500;
	inline constexpr int32 PearlSizes = 3;
	inline constexpr int32 PearlsWorking = 6;
	inline constexpr int32 ChordsMost = 2;
	inline constexpr float PearlCap = 9.f;          // percent, once for damage and once for safety
	inline constexpr int32 EngravingsMost = 3;
	inline constexpr int32 SecondWeaponLevel = 12;
	inline constexpr float NearReach = 420.f;
	inline constexpr float ShootReach = 700.f;

	// ---- Tables. A name that is not there gives nullptr.
	const TArray<FGloamFamilyRow>& Families();
	const TArray<FGloamKindRow>& Kinds();
	const TArray<FGloamOffhandRow>& Offhands();
	const TArray<FGloamClothFamily>& ClothFamilies();
	const TArray<FGloamClothRow>& Clothes();
	const TArray<FGloamJewelRow>& Jewels();
	const TArray<FGloamHeftRow>& Hefts();
	const TArray<FGloamGradeRow>& Grades();
	const TArray<FGloamNamedRow>& Named();
	const TArray<FGloamPairRow>& Pairs();
	const TArray<FGloamSetRow>& SetRows();
	const TArray<FGloamMasteryRow>& MasteryRows();
	const TArray<FGloamQuirkRow>& Quirks();
	const TArray<FGloamPearlRow>& Pearls();
	const TArray<FGloamChordRow>& Chords();
	const TArray<FGloamEngravingRow>& Engravings();
	const TArray<FGloamFoeHide>& Hides();

	const FGloamFamilyRow* Family(FName Id);
	const FGloamKindRow* Kind(FName Base);
	const FGloamOffhandRow* Offhand(FName Base);
	const FGloamClothFamily* ClothFamily(FName Id);
	const FGloamClothRow* Cloth(FName Base);
	const FGloamNamedRow* FindNamed(FName Id);
	const FGloamSetRow* FindSetRow(FName Id);
	const FGloamQuirkRow* Quirk(FName Id);
	const FGloamPearlRow* Pearl(FName Id);
	const FGloamEngravingRow* Engraving(FName Id);
	const FGloamGradeRow& Grade(EGloamRarity Rarity);
	uint32 ClassesOf(const FGloamKindRow& Kind);    // of its family; those of round four stay with their one class

	// ---- For the tables of the game. Call behind GloamArsenal::AddBases, and at the end of the sets.
	void AddBases(TArray<FGloamItemBase>& Rows);    // widens the classes of older weapons and off-hands, and adds the new ones
	void AddSets(TArray<FGloamSetInfo>& Rows, TMap<FName, TArray<FText>>& PieceNames);

	// ---- The sum behind each blow (11-A3). All in hits of the class's basic attack as its row in GloamTables lists them.
	float Share(const FGloamMove& Move);            // the more a shape can strike, the less it does
	float Nearness(const TArray<FGloamMove>& Row, EGloamHeroClass Who);
	bool IsNear(const TArray<FGloamMove>& Row, EGloamHeroClass Who);         // 10% less harm for a far class during the row
	FGloamRowNow RowOf(const FGloamItem& Item);     // an empty Kind when the item is no weapon of the table
	FGloamRowNow RowWith(const FGloamKindRow& Kind, int32 Spare);            // INDEX_NONE: the plain row
	float Worth(const FGloamRowNow& Now, int32 Blow, EGloamHeroClass Who);
	float HeldWorth(const FGloamRowNow& Now, EGloamHeroClass Who);           // all beats of a full held end on one foe together
	float HeldSeconds(const FGloamRowNow& Now);
	float RowRate(const FGloamRowNow& Now, EGloamHeroClass Who);             // hits a second of the whole row, for the sheet
	float GaugeShare(const FGloamRowNow& Now, int32 Blow, EGloamHeroClass Who);   // of the price or gain of one listed hit
	EGloamHide HideOf(EGloamFoeKind Foe);
	float HurtFactor(EGloamHurt Hurt, EGloamHide Hide);                      // basic attacks only

	// ---- Weight.
	int32 WeightOf(const FGloamHeroSave& Hero);     // 0 to 10
	const FGloamHeftRow& HeftRow(int32 Weight);
	const FGloamHeftRow& HeftWorn(const FGloamHeroSave& Hero);               // middle until the page was seen
	int32 PlacesOf(const FGloamHeroSave& Hero, FName ClothFamilyId);         // 0 to 4

	// ---- Finds. All rolls come from the given stream or from the item itself, so loading again gives the same.
	EGloamSlot RollSlot(FRandomStream& Rng);
	FGloamFindPick PickBase(FRandomStream& Rng, EGloamRarity Rarity, EGloamSlot Slot, EGloamHeroClass ForClass, const FGloamFindPlace& Place);
	void Finish(FGloamItem& Item, FName NamedId);   // writes the name and the stranger blow onto a new item
	FGloamFinder FinderOf(const FGloamHeroSave& Hero);
	void Held(FGloamHeroSave& Hero, FName Base);    // remembers families and kinds for fair finds

	// ---- Remarks.
	const FGloamItemNote* Note(const FGloamItem& Item, FName Kind, int32 Nth = 0);
	const FGloamNamedRow* NameOf(const FGloamItem& Item);                    // nullptr when it bears none, or one that does not fit it
	bool TakeStrangerOut(FGloamItem& Item);

	// ---- Named things: four awake at most.
	bool IsWorn(const FGloamHeroSave& Hero, FName NamedId);
	bool IsAwake(const FGloamHeroSave& Hero, FName NamedId);
	bool SetAwake(FGloamHeroSave& Hero, FName NamedId, bool bAwake);         // false when four are awake already or it is not worn
	bool WakeIfRoom(FGloamHeroSave& Hero, FName NamedId);                    // when it is put on
	bool PairWorks(const FGloamHeroSave& Hero, const FGloamPairRow& Pair);

	// ---- Mastery.
	int32 PointsFor(int32 Grade);                   // all points that a grade needs: 0, 30, 70 ... 2500
	int32 GradeOf(int32 Points);
	int32 GradeIn(const FGloamHeroSave& Hero, FName Family);
	bool AddUse(FGloamHeroSave& Hero, FName Family, bool bElite, bool bBoss);     // true when a grade was reached
	int32 Fork(const FGloamHeroSave& Hero, FName Family, int32 AtGrade);     // 0 open, 1, 2
	bool SetFork(FGloamHeroSave& Hero, FName Family, int32 AtGrade, int32 Choice);

	// ---- Notches, quirks and the whetstone.
	int32 Falls(const FGloamItem& Item);
	int32 AddFall(FGloamItem& Item);                // the notch that was reached with it: 1, 2, 3, else 0
	int32 QuirksOpen(const FGloamItem& Item);       // how many may still be chosen
	TArray<FName> QuirkOffers(const FGloamItem& Item, int32 NotchNumber);    // three, always the same for the same weapon
	TArray<FString> NameOffers(const FGloamItem& Item);                      // two, for the third notch
	bool TakeName(FGloamItem& Item, int32 Offer);   // then call GloamRulesInner::NameItem
	FString OwnName(const FGloamItem& Item);        // of a named thing or by its hero; empty: it is called as always
	bool TakeQuirk(FGloamItem& Item, FName QuirkId);
	void KeepStone(FGloamHeroSave& Hero, const FGloamItem& Salvaged);        // half of its count
	bool UseStone(FGloamHeroSave& Hero, FGloamItem& Item);

	// ---- Pearls.
	int32 Seats(const FGloamItem& Item);
	int32 PearlPlace(const FGloamItem& Item);       // 0 weapon, 1 body, 2 neck, INDEX_NONE for all others
	FName PearlKey(FName PearlId, int32 Size);      // "Salt2"
	float PearlStrength(int32 Size);                // 1, 1.6, 2.4
	bool SeatPearl(FGloamHeroSave& Hero, FGloamItem& Item, FName PearlId, int32 Size);
	bool TakePearl(FGloamHeroSave& Hero, FGloamItem& Item, int32 Seat);
	void PearlsBack(FGloamHeroSave& Hero, FGloamItem& Item);                 // before it is salvaged, sold or dropped for good
	bool JoinPearls(FGloamHeroSave& Hero, FName PearlId, int32 Size);        // three of a size into one of the next
	TArray<const FGloamChordRow*> ChordsWorn(const FGloamHeroSave& Hero);

	// ---- Engravings.
	int32 EngravePrice(float LevelFactor, bool bUna);
	bool CanEngrave(const FGloamHeroSave& Hero, const FGloamItem& Item, FName EngravingId);
	bool Engrave(FGloamHeroSave& Hero, FGloamItem& Item, FName EngravingId); // takes no money

	// ---- Sets of round eleven.
	int32 SetPieces(const FGloamHeroSave& Hero, FName SetId);                // different pieces, with the last step of round four

	// ---- All together.
	FGloamWorks WorksOf(const FGloamHeroSave& Hero);
	bool ToBack(FGloamHeroSave& Hero, int32 PackIndex);                      // a weapon of the pack and the one on the back change places; an empty cell takes it off
	bool SwapWeapons(FGloamHeroSave& Hero);         // in hand and on the back change places, so all that asks for Weapon stays right
	void RepairItem(FGloamItem& Item);              // from GloamRulesInner::RepairItem
	void RepairHero(FGloamHeroSave& Hero);          // from UGloamHero::Repair, behind the items
}
