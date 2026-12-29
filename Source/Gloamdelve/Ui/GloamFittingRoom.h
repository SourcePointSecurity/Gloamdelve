// A read-only view of the hero and one possible change to their equipment.
#pragma once
#include "GloamTypes.h"
#include "InputCoreTypes.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

class AGloamHeroStage;
class FGloamGui;
class UGloamHero;

class FGloamFittingRoom
{
public:
	static constexpr int32 CompareId=51, CloseId=52, CastId=53, OpenId=54;
	bool Open(UWorld* World,const UGloamHero& Who,int32 Index,EGloamSlot Preferred=EGloamSlot::None);
	bool Active() const { return Stage.IsValid(); }
	void Close();
	void Step(float Dt);
	void Compare(const UGloamHero& Who);
	void Play() { bPlaying=!bPlaying; }
	void Shift(int32 Delta);
	bool Analog(const FKey& Key,float Axis);
	bool KeyDown(const FKey& Key);
	void Draw(FGloamGui& G,const UGloamHero& Who);

private:
	TWeakObjectPtr<AGloamHeroStage> Stage;
	TStrongObjectPtr<UGloamHero> Sample;
	FSlateBrush Frame;
	EGloamSlot Focus=EGloamSlot::None;
	FGloamSheet After;
	float Spin=0.f, Zoom=0.f;
	int32 Skill=0;
	bool bTrying=false, bPlaying=false;
};
