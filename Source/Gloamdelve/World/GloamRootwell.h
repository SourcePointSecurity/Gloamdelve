// The Rootwell while it is played, round five, 5-B4. Root doors that close while others open, root loops and tap roots, buds that
// heal, and what can be used in its three rooms. One actor for the whole floor; what is planned stands in GloamRootwellRules.
//
// GloamRootwell.cpp         the floor, the turns and the doors, and the part that hangs all of it in
// GloamRootwellHazards.cpp  loops, tap roots, fire in a drought, buds
// GloamRootwellRooms.cpp    root stair, well mouth and sap press
#pragma once

#include "GloamFloorExtras.h"
#include "GloamRootwellRules.h"
#include "GloamRootwell.generated.h"

class UInstancedStaticMeshComponent;

UCLASS(NotPlaceable, Transient)
class AGloamRootwell : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	AGloamRootwell();
	virtual void Tick(float DeltaTime) override;

	static AGloamRootwell* Find(const UObject* WorldContext);                // null on every other floor; costs nothing to ask
	static AGloamRootwell* FindOrMake(AGloamGameMode& InMode);

	// AGloamHazards::Fill asks first. False: another region. May be called again, for the hazards of a vault.
	static bool Take(AGloamGameMode* InMode, const TArray<FVector>& Spots, EGloamBiome Biome);
	static void Heard(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach);       // a blow of embers landed there
	static bool ShutBetween(const UObject* WorldContext, const FVector& A, const FVector& B);                 // nobody hears through a shut door

	void Dress();                                            // once the floor stands
	void GateAll(bool bShut);                                // in the grid, for a moment: see FGloamExtrasHand::ShutPlain
	void AddMarks(TArray<FVector>& Out) const;               // the doors that are about to move
	const FText& GetLine() const { return bCreaks ? Line : FText::GetEmpty(); }
	float GetBar() const { return bCreaks ? FMath::Clamp(Left / CreakSeconds, 0.f, 1.f) : -1.f; }
	uint32 Mark() const;
	void Write(GloamFloorCodec::FWriter& Out) const;
	void Read(const GloamFloorCodec::FReader& In);

	// For the console.
	bool TurnNow();                                          // the creaking begins. False: there is nothing to turn, or it creaks already
	bool PlaceOfDoor(bool bShut, const FVector& Near, FVector& Out) const;
	bool PlaceOfHazard(GloamRootwell::EHazard Kind, const FVector& Near, FVector& Out) const;
	bool PlaceOfBud(const FVector& Near, FVector& Out) const;
	bool PlaceOfRoom(EGloamRoomSet Set, FVector& Out) const;
	void SetOff(const FVector& At);                          // the hazards near it begin their warning
	bool UseRoom(EGloamRoomSet Set, AGloamWizard* Wizard);
	bool BurnNear(const FVector& At);                        // whatever the state of the floor
	FString Report() const;

private:
	enum class EDoor : uint8 { Open, Closing, Shut };
	enum class ESheet : uint8 { Loops, LoopsShut, TapRings, TapRoots, BudsShut, BudsOpen, Count };
	enum class EState : uint8 { Waiting, Warning, Acting, Resting };

	struct FFrame
	{
		USceneComponent* Seat = nullptr;                     // Parts keeps them all
		FVector Rest = FVector::ZeroVector;
		USceneComponent* Halves[2] = { nullptr, nullptr };
	};
	struct FDoor
	{
		FGloamDoorway Place;
		FVector At = FVector::ZeroVector;                    // on the line of the wall
		FVector Way = FVector::ForwardVector;                // from the room outwards
		float Half = 200.f;                                  // half its width
		float Share = 1.f;                                   // 0 shut, 1 open
		float Delay = 0.f;                                   // before it begins to close: not all in one frame
		EDoor State = EDoor::Open;
		bool bBurning = false;
		bool bBurnt = false;                                 // it stays open for good
		TArray<FFrame, TInlineAllocator<GloamRootwell::WidestDoor>> Frames;
		UBoxComponent* Block = nullptr;
		UPointLightComponent* Lamp = nullptr;
	};
	struct FHazard
	{
		GloamRootwell::EHazard Kind = GloamRootwell::EHazard::Loop;
		EState State = EState::Waiting;
		bool bBurning = false;
		bool bGone = false;
		FVector At = FVector::ZeroVector;
		float Yaw = 0.f;
		float Clock = 0.f;                                   // seconds in this state
		float Rest = 0.f;                                    // tap roots: how long it waits this time
		float Beat = 0.f;
		int32 Row = INDEX_NONE;                              // in its two sheets: both have one for each of its kind
		int32 Warned = 0;
	};
	struct FFire
	{
		FVector At = FVector::ZeroVector;
		int32 Door = INDEX_NONE;                             // what burns there: one of the two
		int32 Hazard = INDEX_NONE;
		float Clock = 0.f;
		float Beat = 0.f;
		bool bFlames = false;                                // false: it still only smokes
	};
	struct FBud
	{
		FVector At = FVector::ZeroVector;
		float Yaw = 0.f;
		int32 Row = INDEX_NONE;
		bool bSpent = false;
	};
	struct FRoomThing
	{
		EGloamRoomSet Set = EGloamRoomSet::None;
		FVector At = FVector::ZeroVector;
		int32 Uses = 0;
		TWeakObjectPtr<AGloamUsable> Handle;
	};
	using FBodies = TArray<AGloamCreature*, TInlineAllocator<48>>;

	// ---- Doors
	void BuildDoor(const FGloamDoorway& Place);
	void ShowDoor(FDoor& Door, float Shiver);
	void TickTurn(float DeltaTime, const FVector& Hero);
	void TickDoors(float DeltaTime, const FVector& Hero);
	void BeginCreak();
	void Creak(const FVector& Hero);
	void TakeTurn(int32 Number, bool bQuiet);
	void OpenDoor(int32 Index, bool bQuiet);
	void ShutDoor(int32 Index, bool bQuiet);
	void PutGate(const FDoor& Door, bool bShut);
	bool IsDoorwayFree(const FDoor& Door) const;
	uint32 BitsAt(int32 Number) const;
	float Every() const;
	static double Along(const FDoor& Door, const FVector& At) { return (At - Door.At) | Door.Way; }
	static double Aside(const FDoor& Door, const FVector& At) { return FMath::Abs((At - Door.At) | FVector(-Door.Way.Y, Door.Way.X, 0.0)); }

	// ---- Hazards, fire, buds
	void AddHazard(const FVector& At);
	void TickHazards(float DeltaTime, const FVector& Hero);
	void TickLoop(FHazard& One, float DeltaTime);
	void TickTap(FHazard& One, float DeltaTime);
	bool IsOtherNear(const FHazard& One) const;              // one of the other kind is about to strike close by
	void ShowLoop(const FHazard& One, bool bShut, float Lift);
	void ShowTap(const FHazard& One, float Height);          // of its point; below zero hides it
	void Kindle(const FVector& From, const FVector& To, float Reach);
	void KindleDoor(int32 Index);
	void KindleHazard(int32 Index);
	void TickFires(float DeltaTime);
	void BurnDown(const FFire& Fire, bool bQuiet);
	void PlaceBuds();
	void TickBuds(float DeltaTime, const FVector& Hero);
	void OpenBud(FBud& Bud, bool bQuiet);
	void Everyone(const FVector& At, float Reach, FBodies& Out) const;         // both sides, standing
	bool IsFelt(const FVector& At, float Reach) const;
	int32 Blow(const FVector& At, float Radius, float HeroShare, float FoeShare, EGloamElement Element, float Push, bool bStatus, TArray<AGloamCreature*>* OutStruck = nullptr);       // foes it met
	void Glare(const FVector& At, const FLinearColor& Colour, float Candela);
	UInstancedStaticMeshComponent* SheetOf(ESheet Which);
	int32 AddRow(ESheet Which, const FVector& At, float Yaw, bool bShown);
	void ShowRow(ESheet Which, int32 Row, const FVector& At, float Yaw, const FVector& Scale);

	// ---- Rooms
	void PlaceRooms();
	void OnRoom(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void UseStair(FRoomThing& Room);
	void UseWell(FRoomThing& Room, const FVector& From);
	void UsePress(FRoomThing& Room, const FVector& From);
	void RefreshRoom(int32 Index);                           // prompt and light, by what it has already given
	void TickGuests(float DeltaTime);
	FVector PlaceBefore(const FVector& Thing, const FVector& From, float Far) const;          // where a gift falls: on his side of it

	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sheets;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;     // shared: it jumps to whatever went off last

	TArray<FTransform> Fixes;                                // of the sheets
	TArray<FDoor> Doors;
	TArray<uint32> Order;                                    // which of them are shut, turn by turn
	TArray<FHazard> Hazards;
	TArray<FFire> Fires;
	TArray<FBud> Buds;
	TArray<FRoomThing> Rooms;
	TArray<FVector, TInlineAllocator<4>> Guests;             // where somebody is about to climb out of the well
	FText Line;
	FRandomStream Dice;                                      // for looks and for the pauses of tap roots, never for what is found
	static constexpr float CreakSeconds = 5.f;
	int32 Turn = 0;
	float Left = 90.f;                                       // seconds until the next turn
	float CreakBeat = 0.f;
	float LookClock = 0.f;                                   // the look whether a door parts anything after all
	float BudClock = 0.f;
	float GlintClock = 0.f;
	float GuestClock = 0.f;
	float FlashLeft = 0.f;
	float FlashFull = 0.f;
	uint32 Moving = 0;                                       // the doors that change with the next turn
	bool bDressed = false;
	bool bCreaks = false;
	bool bToldTurn = false;
	bool bToldShut = false;
	bool bSeenLoop = false;                                  // their pages in the field book are open
	bool bSeenTap = false;
};
