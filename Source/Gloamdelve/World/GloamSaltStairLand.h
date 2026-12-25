// The Salt Stair while one plays, 5-B3. One actor for the floor: crust, finds, ships, wind, booms and what its four rooms can do.
// The rules and the plan are in GloamSaltStair.h. Three files: GloamSaltStairLand (crust, finds, keeping), GloamSaltStairShips
// (hulls and rooms), GloamSaltStairWind (wind, vanes, booms).
#pragma once

#include "GloamFloorExtras.h"
#include "GloamSaltStair.h"
#include "GloamSaltStairLand.generated.h"

class AGloamCreature;
class UInstancedStaticMeshComponent;
struct FGloamHit;
struct FGloamSetPlan;

UCLASS(NotPlaceable, Transient)
class AGloamSaltStair : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;

	static AGloamSaltStair* Find(const UObject* WorldContext);
	// AGloamHazards::Fill asks first. False: this is another region. May be called again, for the hazards of a vault.
	static bool Take(AGloamGameMode* InMode, const TArray<FVector>& Spots, EGloamBiome Biome);

	// ---- For the part of the floor.
	static AGloamSaltStair* FindOrMake(AGloamGameMode& InMode);
	void Build(const GloamSaltStair::FPlan& InPlan, bool bInHall);
	void Lend();                                             // masts in another region (World/GloamBorders): gusts swing them, and no wind pushes anybody
	void AddMarks(TArray<FVector>& Out) const;               // what is buried, once a chart has told
	uint32 Mark() const;
	void Write(GloamFloorCodec::FWriter& Out) const;
	void Read(const GloamFloorCodec::FReader& In);

	// ---- For the console.
	bool FindSpot(const FString& What, FVector& Out) const;  // crust, find, boom, vane, mill, pans, rig, ship or the name of a hull
	void Crack(const FVector& Near);                         // the nearest crust begins to sink
	void Dig(const FVector& Near);                           // the nearest find comes out
	bool UseNear(AGloamWizard* Wizard);                      // the nearest thing with a handle, but no find
	void GustNow();
	FString Report() const;

private:
	enum EStage : uint8 { Firm, Warned, Sunk };
	enum ELater : uint8 { Powder, Grip, Net, Shot };
	enum EWork : uint8 { Mill, Pans, Rig };
	enum ESwing : uint8 { Hangs, Creaks, Swings };
	enum EAir : uint8 { Lull, Rising, Gust };
	enum class EPlace : uint8 { Crust, Boom, Hulk };

	struct FCrust
	{
		FIntPoint Cell = FIntPoint(-1, -1);
		FVector At = FVector::ZeroVector;
		int32 Steps = 0;
		uint8 Stage = Firm;
		float Clock = 0.f;
		int32 Buried = INDEX_NONE;
	};
	struct FTread                                            // somebody on the crust
	{
		TWeakObjectPtr<AGloamCreature> Who;
		int32 On = INDEX_NONE;
		FVector Last = FVector::ZeroVector;
		float Walked = 0.f;
	};
	struct FDug
	{
		GloamSaltStair::FBuried Plan;
		FVector At = FVector::ZeroVector;
		FVector Lies = FVector::ZeroVector;                  // where its things fall
		int32 Pulls = 0;
		float Rest = 0.f;
		bool bDone = false;
		TWeakObjectPtr<AGloamUsable> Handle;
		USceneComponent* Seat = nullptr;                     // these two are kept by Parts
		UBoxComponent* Block = nullptr;
	};
	struct FLater                                            // announced, and on its way
	{
		uint8 Kind = Powder;
		int32 Which = 0;
		float Left = 0.f;
		FVector At = FVector::ZeroVector;
		FVector To = FVector::ZeroVector;
	};
	struct FTallPart
	{
		USceneComponent* Seat = nullptr;                     // kept by Parts
		FVector At = FVector::ZeroVector;
		float High = 0.f;
		float Radius = 0.f;
		float Down = 0.f;
	};
	struct FHullState
	{
		GloamSaltStair::FShip Plan;
		FVector At = FVector::ZeroVector;
		TArray<FTallPart> Tall;
		TWeakObjectPtr<AGloamUsable> Handle;
		USceneComponent* Nets[2] = {};                       // kept by Parts
		float NetLeft[2] = {};
		float Rest = 0.f;
		int32 Used = 0;
		bool bSeen = false;
	};
	struct FWorkPlace
	{
		uint8 Kind = Mill;
		FIntPoint Cell = FIntPoint(-1, -1);
		FVector At = FVector::ZeroVector;
		float Yaw = 0.f;
		int32 Used = 0;
		float Rest = 0.f;
		float Turn = 0.f;                                    // degrees of the sails
		float Down = 0.f;
		USceneComponent* Sails = nullptr;                    // kept by Parts
		TWeakObjectPtr<AGloamUsable> Handle;
	};
	struct FBoom
	{
		FVector At = FVector::ZeroVector;
		USceneComponent* Arm = nullptr;                      // kept by Parts
		uint8 Stage = Hangs;
		float Clock = 0.f;
		float Yaw = 0.f;
		float From = 0.f;
		int32 Foes = 0;                                      // struck in this swing
		float Owed = 0.f;                                    // of a gust: less than one in the frost, so it lets some pass
		TArray<TWeakObjectPtr<AGloamCreature>, TInlineAllocator<24>> Inside;   // whom it has not passed yet
	};

	// ---- GloamSaltStairLand.cpp
	void BuildCrust();
	void BuildFinds();
	void Show(int32 Index);
	int32 CrustOf(const FIntPoint& Cell) const;
	void TickCrust(float DeltaTime, AGloamWizard& Wizard);
	void Tread(AGloamCreature& Body, int32 Weight);
	void Step(int32 Index, int32 Weight);
	void Warn(int32 Index);
	void Sink(int32 Index, bool bQuiet);
	FVector RimFor(const FCrust& One, const FVector& From) const;
	void Everyone(const FVector& At, float Reach, TArray<AGloamCreature*, TInlineAllocator<48>>& Out) const;     // both sides, standing on the ground
	void Strike(AGloamCreature& Body, const FVector& From, float HeroShare, float FoeShare, EGloamElement Element, float Push) const;
	void StrikeCircle(const FVector& At, float Radius, float HeroShare, float FoeShare, EGloamElement Element, float Push) const;
	FGloamHit HitFor(bool bHero, const FVector& From, float Share, EGloamElement Element, float Push) const;
	void OpenFind(int32 Index);                              // now it can be reached
	void OnPull(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void Haul(int32 Index);
	void PutAway(FDug& One);
	void ShowPulls(FDug& One);
	void TickFinds(float DeltaTime, const FVector& Hero);
	void TickLater(float DeltaTime);
	void AddLater(ELater Kind, int32 Which, float Seconds, const FVector& At, const FVector& To = FVector::ZeroVector);
	int32 RiseAround(const FVector& At, int32 Which, float Share, int32 Most);
	float HazardWarn() const;
	void NoteSeen(EPlace Which);                             // opens its page in the field book
	void NoteStruck(EPlace Which, int32 Foes) const;
	float BookShare(EPlace Which) const;                     // what a full page adds to the harm done to foes

	// ---- GloamSaltStairShips.cpp
	void BuildShips();
	void BuildWorks();
	void TickShips(float DeltaTime, const FVector& Hero);
	void TickWorks(float DeltaTime, const FVector& Hero);
	void OnShip(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OnWork(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void NetFalls(int32 Ship, const FVector& At);
	void ReachFor(USceneComponent* Seat, const FVector& At, const FVector& Hero, float High, float Radius, float DeltaTime, float& Down) const;     // sinks what hides the hero
	void ShotLands(const FVector& From, const FVector& To);

	// ---- GloamSaltStairWind.cpp
	void BuildWind();
	void AddBoom(const FVector& At);
	void TickWind(float DeltaTime, const FVector& Hero);
	void TickBooms(float DeltaTime, const FVector& Hero);
	void PlaceArm(FBoom& One);
	void HoldBreath(float Seconds);
	void SetVeil() const;
	FVector WindWay() const { return GloamSaltStair::WayOf(LandPlan.Side + Turns * 2); }

	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sheets;      // of the crust: whole, cracked, sunk, brine
	TArray<FTransform> SheetFix;

	GloamSaltStair::FPlan LandPlan;
	TArray<FCrust> Crust;
	TMap<int32, int32> CrustAt;                              // by cell
	TArray<FTread> Treads;
	TArray<FDug> Dugs;
	TArray<FLater> Laters;
	TArray<FHullState> Hulls;
	TArray<FWorkPlace> Works;
	TArray<FBoom> Booms;
	TArray<USceneComponent*> VaneHeads;                      // kept by Parts
	FRandomStream Air;                                       // when the gusts come: moves nothing that is kept
	FVector Now = FVector::ZeroVector;                       // the wind as it blows
	int32 Turns = 0;                                         // quarters the mill has turned it by
	int32 CrustHolds = GloamSaltStair::Holds;
	GloamSaltStair::FWind Force = { 0.f, 0.f };              // of this floor in its state
	float Calm = 0.f;
	float AirClock = 0.f;
	float NextGust = 6.f;
	float NextDust = 0.f;
	float NextGlint = 0.f;
	float Beat = 0.f;
	float VaneYaw = 0.f;
	uint8 Sky = Lull;
	bool bHall = false;                                      // of a boss: only wind and booms
	bool bBuilt = false;
	bool bDust = false;                                      // Dust Wind
	bool bMirror = false;
	bool bKnown = false;                                     // a chart or a log has told where things lie
	bool bWarnedOnce = false;
	uint8 Noted = 0;                                         // pages of the field book this floor has opened, by EPlace
};
