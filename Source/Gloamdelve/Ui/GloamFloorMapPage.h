// Round five, 5-H1: the page of the map. One level fills the left side; LB and RB turn to the others. A cursor walks over it and says at
// the right what lies under it: the plate of a hatch, where a stair leads, how deep the water is. A sets the one mark of the hero's own
// and takes it away again, X goes from sign to sign, Y lays the map over the view and closes the page. Which levels there are and which
// one is shown is known to AGloamLevelsKeeper alone, as for the map over the view.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamFloorMapSigns.h"
#include "Ui/GloamFloorMapWords.h"
#include "Ui/GloamWidgets.h"

struct FGloamMapView;

class UGloamFloorMapPage : public FGloamPage
{
public:
	virtual ~UGloamFloorMapPage() override;
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual void Step(float DeltaTime) override;
	virtual void Closing() override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Drag(int32 Id, const FVector2f& At) override;
	virtual void Press(EGloamKey Key) override;
	virtual bool RawKey(const FKey& Key) override;

	// ---- For the console.
	static UGloamFloorMapPage* Current() { return Live; }            // null while it is shut
	void NextSignOn();
	void TurnTo(int32 Level);
	void Mark();
	void LookAgain();                                               // something was switched
	FString Report() const;

private:
	enum : int32 { MapId = 1, LevelId = 20 };                       // + index

	void Renew(bool bPlace);                                        // bPlace: the cursor goes to the hero, or to the middle of a level without him
	void Choose();                                                  // what lies under the cursor, and its card
	void LayOver();
	FVector2f HeroCells() const;                                    // where he stands, in cells
	bool IsHeroHere() const;                                        // on the level that is shown
	FIntPoint CursorCell() const;
	bool IsOnMark() const;                                          // the hero's own mark lies under it
	FGloamMapView ViewIn(const FSlateRect& R) const;
	void DrawHead(FGloamGui& G);
	void DrawLevels(FGloamGui& G, const FSlateRect& R);
	void DrawCard(FGloamGui& G, const FSlateRect& R);
	void DrawKey(FGloamGui& G, const FSlateRect& R);

	FGloamMapSheet Sheet;
	FGloamMapSigns Signs;
	FGloamMapCard Card;
	FVector2f AreaLow = FVector2f::ZeroVector;                      // the picture and the way of the cursor, in turned cells
	FVector2f AreaHigh = FVector2f::ZeroVector;
	TArray<int32> Paces;                                            // from the hero to every cell, over the stairs
	FVector2f Eye = FVector2f::ZeroVector;                          // the cursor, in turned cells
	int32 Chosen = INDEX_NONE;                                      // the sign under it, in Signs.Spots
	int32 Run = 0;                                                  // steps of the cursor without letting go
	double LastSteer = 0.0;
	float Wait = 0.f;
	bool bDragged = false;                                          // this press of the mouse has moved the cursor
	mutable FSlateRect MapBox;                                      // of the last picture, for the mouse

	static UGloamFloorMapPage* Live;
};
