// Where the parts of a floor hang themselves in: weather, watches, water, machines, regions, journeys, fishing and the like.
// The game mode and the floor keeper call the functions of GloamFloorParts, one line each. A part is one object in its own .cpp:
//
//     struct FMySky : FGloamFloorPart
//     {
//         virtual const char* Id() const override { return "PartSky"; }
//         virtual void Opens() override { GloamBelow::Open(GloamBelow::EPart::Sky); }
//         virtual void Dress(AGloamGameMode& Mode) override { ... }
//     };
//     static FMySky MySky;
//
// So nobody has to touch a shared file for it. What a part puts on the floor are actors of its own (AGloamExtraThing); it reaches
// into the game mode through FGloamExtrasHand. The object itself outlives every floor: whatever it remembers of one goes in Leave.
// Docs/SEAMS_V5.md says who does what, and in which order.
#pragma once

#include "CoreMinimal.h"

class AGloamGameMode;
namespace GloamFloorCodec { class FReader; class FWriter; }

struct FGloamFloorPart
{
	FGloamFloorPart();                                  // enters itself in the list
	virtual ~FGloamFloorPart();
	FGloamFloorPart(const FGloamFloorPart&) = delete;
	FGloamFloorPart& operator=(const FGloamFloorPart&) = delete;

	virtual const char* Id() const = 0;                 // "Part" and a name: the list it has in a kept floor. Never rename: saved
	virtual int32 Order() const { return 100; }         // lower goes first; the order of equals must not matter

	// Once, before the first floor of the program: open what is finished (GloamBelow::Open, GloamFloorMenu::Open, GloamForecast::AddTable).
	virtual void Opens() {}

	// ---- Making a floor. Never called for a side delve. Info.Below is settled by then.
	// Another plan altogether, or another hall for a boss. Info has no cells yet: change Layout only. True: it is another one.
	virtual bool Make(AGloamGameMode& Mode) { return false; }
	// The plan with roads, hatches and side rooms in it, before the recipes. Cells of Layout may be opened, shut or marked; a way to
	// every hatch and every chest has to stay. The same number has to give the same result.
	virtual void Shape(AGloamGameMode& Mode) {}
	// The flow grid is loaded, the builder has the plan: block cells, and take those no furniture may stand on.
	virtual void Keep(AGloamGameMode& Mode) {}
	virtual void Dress(AGloamGameMode& Mode) {}         // the walls and all helpers stand: put your actors down
	virtual void Home(AGloamGameMode& Mode) {}          // the same at the harbour, in place of all four

	// ---- While it is played. Ready and Tick come at the harbour too: ask Info.IsMooring().
	virtual void Ready(AGloamGameMode& Mode) {}         // the hero stands there, and what was kept has been read
	virtual void Tick(AGloamGameMode& Mode, float DeltaTime) {}        // no allocation; not while the hero is down
	virtual void Leave(AGloamGameMode& Mode) {}         // before the actors go. Also after a floor that never became ready
	virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const {}       // on the small map
	virtual FText Line(const AGloamGameMode& Mode) const { return FText::GetEmpty(); }     // takes the place of the objective
	virtual float Bar(const AGloamGameMode& Mode) const { return -1.f; }    // 0 to 1, the bar under that line; below zero: none

	// ---- For a floor that is kept (5-A1). The list of Id is open already in Write: begin with Out.Row().
	virtual uint32 Mark(const AGloamGameMode& Mode) const { return 0; }     // another number: something worth a save has happened
	virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const {}
	virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) {}         // only when its list is there
};

namespace GloamFloorParts
{
	void Open();                                        // the game mode, when play begins
	bool Make(AGloamGameMode& Mode, bool bNeedsPlan);   // settles Info.Below, then asks each part. True: Layout is another one
	void Shape(AGloamGameMode& Mode);
	void Keep(AGloamGameMode& Mode);
	void Dress(AGloamGameMode& Mode);
	bool DressOne(AGloamGameMode& Mode, int32 Index);   // the same one by one, a picture for each long one; false: there is no such part
	void Harbour(AGloamGameMode& Mode);                 // settles Info.Below for the harbour
	void Home(AGloamGameMode& Mode);
	void Ready(AGloamGameMode& Mode);
	void Tick(AGloamGameMode& Mode, float DeltaTime);
	void Leave(AGloamGameMode& Mode);
	void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out);
	FText Line(const AGloamGameMode& Mode);
	float Bar(const AGloamGameMode& Mode);
	uint32 Marks(const AGloamGameMode& Mode);
	void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out);
	void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In);
	TArray<const FGloamFloorPart*> All();               // for the console and the tests
}
