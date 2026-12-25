// Round five, 5-C1: the plate at a hatch. All hatches of the floor lie side by side; the plates that have not been read yet are
// covered and say where they are. Where the roads cross, the crossing stands below them, and the plates change with the road.
// The rules are in World/GloamHatches.h, the hatches themselves in World/GloamHatchesBelow.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"
#include "World/GloamHatches.h"

class UGloamHatchPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual void Press(EGloamKey Key) override;

private:
	enum : int32 { PlateId = 1, RoadId = 20 };                   // + index

	struct FCard
	{
		GloamHatches::FPlate Plate;
		bool bRead = false;
		FText Whither;
	};

	void Build();
	void TurnRoad(int32 By);
	void SetRoad(int32 Index);
	void DrawCard(FGloamGui& G, int32 Index, const FSlateRect& R);
	void DrawRoads(FGloamGui& G, const FSlateRect& R);

	TArray<FCard> Cards;
	TArray<EGloamRoad> Roads;                                    // the one the hero is on first; empty where no roads cross
	int32 RoadAt = 0;
	int32 Here = 0;                                              // the hatch the hero stands at
};
