// The chart of Orla: a tall sheet on which the hero's way is an inked line, and below it the roads that lead to the next boss.
// What a road does and gives is decided in Rules/GloamChart.h, and when the page opens in World/GloamRoads.h. Here it is only shown.
//
// Six faces of one page:
//   Prize    three things wait from the end of a road: one is taken
//   Choose   a road for the next five floors
//   Cross    the third floor of a stretch: stay, or change over
//   Look     nothing to choose: the road under the feet and the ones that were left aside
//   Way      Y: every stretch that was walked, from the first
//   Atlas    LB: seals and conditions. X: local keepers, trophies and tools.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamFieldBook.h"
#include "Ui/GloamWidgets.h"

class UGloamChartPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }
	virtual void Focused(int32 Id, bool bByPad) override;
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Press(EGloamKey Key) override;
	virtual void Back() override;
	virtual void Scroll(float Amount) override;

private:
	enum class EFace : uint8 { Prize, Choose, Cross, Look, Way };
	enum : int32 { RoadBase = 10, PrizeBase = 30, EmptyId = 40, WayBase = 100, AtlasBase = 3000 };
	static constexpr int32 LinePoints = 25;
	static constexpr float HoldSeconds = 0.4f;
	static constexpr int32 WayShown = 4;                   // stretches above the roads

	// Everything a road says, worked out once when the page opens: which region lies on it takes a walk through the whole way.
	struct FRoadView
	{
		EGloamRoad Road = EGloamRoad::None;
		FString Name;
		FString Blurb;
		FString Lines[3];
		FString AtTheEnd;
		FString Region;
		FString LocalPart;
		EGloamBiome Biome = EGloamBiome::Count;
		bool bSealed = false;
		EGloamFoeKind Keeper = EGloamFoeKind::Count;
		FString Boss;                                      // from floor 36 on each road may lead to another one
		TArray<GloamFieldBook::FStroke> BossSign;
		FName Icon;
		FString Letter;
		FLinearColor Colour = FLinearColor::White;
		FLinearColor OnPaper = FLinearColor::Black;       // the same colour, dark enough to be ink
		FVector2f Line[LinePoints];                        // from where the hero stands to the boss
		FSlateRect Seat;
	};

	struct FWayView
	{
		int32 Stretch = 0;
		EGloamRoad Road = EGloamRoad::None;
		FString Name;
		FString Floors;
		FString Region;
		FString Boss;
		FString Aside;                                     // the other roads of that sheet
		FName Icon;
		FString Letter;
		FLinearColor Colour = FLinearColor::White;
	};

	void Build();                                          // reads the hero again
	void BuildSheet();
	void BuildLines();
	FWayView WayOf(const FGloamHeroSave& Life, int32 Which) const;
	void OpenWay();
	void OpenAtlas();
	void DrawAtlas(FGloamGui& G, const FGloamHeroSave& Life) const;
	void CloseAtlas();
	void Turn();                                           // the page shows something else now
	EFace FaceNow() const { return bWay ? EFace::Way : Face; }

	void TakeRoad(int32 Index);
	void TakePrize(int32 Index);
	void GoOn();                                           // down the hatch or to the bell, whichever brought the hero here
	void WithoutChoosing();
	void AskAgain();                                       // Orla draws the sheet once more

	void DrawPrizes(FGloamGui& G) const;
	void DrawSheet(FGloamGui& G) const;
	void DrawAbove(FGloamGui& G) const;
	void DrawRoad(FGloamGui& G, int32 Index) const;
	void DrawBoss(FGloamGui& G) const;
	void DrawCard(FGloamGui& G) const;
	void DrawWay(FGloamGui& G);
	void DrawSign(FGloamGui& G, const TArray<GloamFieldBook::FStroke>& Strokes, const FVector2f& Middle, float Size, const FLinearColor& Colour, float Thickness) const;
	void DrawPrompts(FGloamGui& G) const;

	EFace Face = EFace::Look;
	bool bWay = false;
	bool bAtlas = false;
	bool bFieldNotes = false;
	int32 AtlasIndex = 0;
	struct FRegionView
	{
		EGloamBiome Biome = EGloamBiome::Count;
		FString Name;
		TArray<GloamFieldBook::FStroke> Sign;
		int32 Road = INDEX_NONE;
		int32 LastSeen = 0;
	};
	TArray<FRegionView> Atlas;
	bool bPrizeLater = false;                              // left for another time, while this page is open
	bool bMayRedraw = false;
	int32 Stretch = 1;                                     // the one the roads belong to
	int32 HereStep = 0;                                    // 0: at its beginning; else the floor of the stretch the hero stands on
	int32 Selected = 0;
	EGloamRoad Taken = EGloamRoad::None;
	bool bCrossed = false;

	TArray<FRoadView> Roads;
	TArray<FWayView> Above;                                // the last few stretches
	TArray<FWayView> Walked;                               // all of them, only once Y was pressed
	int32 WayChosen = 0;
	FGloamScroll WayList;
	TArray<FGloamItem> Prizes;
	EGloamSlot PrizeSlots[3] = {};
	FString PrizeFrom;
	FString HereName;
	FString BossName;
	FString BossFloor;
	FString NextRoads;                                     // what will lie on the sheet after that, for whom Orla trusts
	FString CrossingWords;
	TArray<GloamFieldBook::FStroke> BossSign;

	// The sheet itself: an uneven edge and the stains of a long time, from the seed of the chart.
	TArray<FVector2f> Tears;                               // three for each
	struct FStain { FVector2f At; float Radius = 0.f; float Depth = 0.f; };
	TArray<FStain> Stains;
};
