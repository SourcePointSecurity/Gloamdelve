// The streets of Bellglass City while one plays: lamps that burn for a minute, panes that fall out of the bell, the houses one can
// enter and the doors one can knock at. One actor for the whole floor; GloamCity plans what stands where.
#pragma once

#include "GloamCity.h"
#include "GloamFloorExtras.h"
#include "GloamCityStreets.generated.h"

class AGloamFoe;
struct FGloamProwl;

UCLASS(NotPlaceable, Transient)
class AGloamCityStreets : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamCityStreets* Live(const UObject* WorldContext);            // null on every other floor. Cheap: every foe asks
	static void Arrive(AGloamGameMode& InMode);
	virtual void Tick(float DeltaTime) override;

	void Settle();                                                          // the hero stands there, and what was kept has been read
	bool InLight(const FVector& At) const;                                  // of a lamp that burns
	bool HasCoat() const;                                                   // the quiet one of the tailor
	void AddMarks(TArray<FVector>& Out) const;
	uint32 Mark() const { return Changes; }
	void Write(GloamFloorCodec::FWriter& Out) const;
	void Read(const GloamFloorCodec::FReader& In);

	// For the console and the tour.
	FString Report() const;
	bool HouseAt(EGloamHouse Kind, FVector& OutHandle) const;               // Count: the next one nobody has used
	bool UseHouse(EGloamHouse Kind);
	bool LampNear(const FVector& At, FVector& OutAt) const;
	bool FrontNear(const FVector& At, FVector& OutAt) const;
	void LightLamp(int32 Index, bool bQuiet);
	void LightNear(const FVector& At);
	void KnockNear(const FVector& At);
	bool DropPane(const FVector& At);

private:
	struct FLamp
	{
		FVector At = FVector::ZeroVector;
		UPointLightComponent* Light = nullptr;                              // these are kept by Parts
		TWeakObjectPtr<AGloamUsable> Handle;
		float Left = 0.f;                                                   // seconds it still burns
		float Rest = 0.f;                                                   // then this long until it takes the flame again
	};
	struct FHouseState
	{
		TWeakObjectPtr<AGloamUsable> Handle;
		TWeakObjectPtr<AGloamUsable> Drawers;
		TArray<TWeakObjectPtr<AGloamUsable>, TInlineAllocator<3>> Parcels;
		UPointLightComponent* Light = nullptr;
		int32 Used = 0;
		bool bSeen = false;
		bool bSearched = false;
	};
	struct FFrontState
	{
		TWeakObjectPtr<AGloamUsable> Handle;
		FVector At = FVector::ZeroVector;
		bool bKnocked = false;
	};
	enum class EPane : uint8 { Idle, Warned, Lying };
	struct FPane
	{
		EPane State = EPane::Idle;
		FVector At = FVector::ZeroVector;
		float Clock = 0.f;
		float Warn = GloamCity::PaneWarn;
		float Beat = 0.f;
		USceneComponent* Sheet = nullptr;                                   // the pane in the air
		USceneComponent* Shards = nullptr;                                  // and on the ground
	};

	void Build();
	void BuildLamps();
	void BuildHouses();
	void BuildFronts();
	void BuildSquares();
	void BuildAbove();                                                      // roofs and washing lines, as far as there are any
	void BuildPanes();
	UStaticMeshComponent* PutRich(FName Simple, const FVector& At, float Yaw, bool bOnlyRich);     // the detailed version where there is one

	void OnLamp(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OnHouse(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OnDrawers(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OnParcel(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OnKnock(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	bool Work(int32 Index, AGloamWizard& Wizard);                           // false: nothing happened, and it still works
	void LayParcels(int32 Index);
	void ShowSpent(int32 Index);
	void ShowTown();
	int32 CallFoes(AActor& Lure, float Reach, float Seconds);
	int32 AwakeNear(const FVector& At, float Reach) const;
	void SoundHorn();
	void GiveBread();

	void TickLamps(float DeltaTime);
	void TickPanes(float DeltaTime);
	void TickPane(FPane& One, float DeltaTime);
	bool PickPane(const AGloamWizard& Wizard, FVector& OutAt);
	bool StartPane(const FVector& At, float Warn);
	int32 Hurt(const FVector& At, float Reach, float HeroShare, float FoeShare, float Push, bool bHeavy);      // how many foes it struck
	void Hide(FPane& One);
	const GloamCity::FHome* HomeOf(int32 Index) const;

	GloamCity::FPlan Plan;                                                  // a copy: it outlives a floor that is being left
	TArray<FLamp> Lamps;
	TArray<FHouseState> Houses;
	TArray<FFrontState> Fronts;
	TArray<FPane> Panes;
	FRandomStream Dice;
	float PaneIn = GloamCity::PaneLeast;                                    // seconds to the next one
	float Lull = 0.f;                                                       // the glazier's
	float HornIn = 0.f;
	int32 LastHome = INDEX_NONE;
	uint32 Changes = 0;
	bool bPanes = true;
	bool bCracked = false;
	bool bWantsSleepers = false;                                            // they come when the floor is ready
	bool bSettled = false;
};

// What the brain of a foe asks.
namespace GloamCityFoes
{
	float WakeShare(const AGloamFoe& Foe);                                  // of the distance at which a sleeping foe notices the hero
	float Pace(const AGloamCreature& Who);                                  // of a foe that cannot bear light, while it stands in it
	// A foe that cannot bear light and whose prey stands in it: how it keeps out. False: it does as any other.
	bool KeepsOut(const AGloamFoe& Foe, const AActor& Prey, FGloamProwl& Out);
}

namespace GloamCityStreets { void Force(EGloamHouse Kind); }                 // for the console: this kind stands on every floor of the city from the next one on. Count: none
