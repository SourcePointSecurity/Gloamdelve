// Crossings, echoes, the collector and rumours, as far as they happen in the world (6-C1, C2, C5, C6). Puts the scene of a choice on
// the floor, opens the talk, and does what the answer says. Which crossing, which echo and what it costs is decided in
// Rules/GloamChoices.h on the save; what the words of an answer do stands in World/GloamChoicesHand.
//
// Nothing here is saved, and nothing here rolls anything twice: the save keeps the choice of the step, the dice come from it.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"
#include "Rules/GloamStoryCore.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamCrossings.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamGuest;
class AGloamUsable;
class AGloamWizard;
class UGloamHero;
struct FGloamDeed;
namespace GloamFloorCodec { class FWriter; }

UCLASS()
class UGloamCrossings : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamCrossings* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- For the game mode.
	static void Enter(const AGloamGameMode& Mode, UGloamHero& Hero, int32 Floor);      // when the floor is settled, before it is built
	void Arrived(AGloamGameMode& Mode);                                 // the floor is ready
	void AddMarks(TArray<FVector>& OutAt) const;

	// ---- For World/GloamChoicesHand and World/GloamKneel.
	void AmbushLater(const GloamStoryCore::FDo& What, bool bOnMap = false);
	void ShowNearestSecret(const FVector& At);
	void CarryLater(int32 Count) { Carry += Count; }
	void ShowOnMap(const std::string& What);
	void MarkForGood(const FVector& At) { Marked.Add(At); }
	void HelperComes(FName Body, const FVector& At);
	void OpenShop(int32 PricePercent);
	// Does a list of things once play goes on. Said: a line that stands before what they bring.
	void DoSoon(std::vector<GloamStoryCore::FDo> List, const FVector& At, uint32 Seed, const FString& Said = FString());
	void Tell(const FString& Line, const FLinearColor& Colour) const;

	bool StoryPiece(bool bSpared, const FVector& At);                    // a thing with a story of its own, if one is due

	// ---- For the console and the tours.
	bool Force(GloamStoryCore::EKind Kind, FName Id);                    // beside the hero, now. The save is not asked whether one is due; an answer counts like any other
	bool ForceCollector();
	bool WalkToNext();                                                   // he stands beside the next scene
	FString Report() const;

	// ---- A floor that is kept: World/GloamCrossingsKept.cpp.
	struct FKept                                    // one thing that an answer had set going
	{
		enum class EWhat : uint8 { Floor, Mark, Ambush, Collector, Shop, Doing };
		EWhat What = EWhat::Floor;
		FVector At = FVector::ZeroVector;
		GloamStoryCore::FDo Then;
		std::vector<GloamStoryCore::FDo> List;
		FString Said;
		FName Body;
		float Reach = 0.f;
		float After = 0.f;
		int32 Number = 0;
		int32 Debt = INDEX_NONE;
		bool bFlags[4] = { false, false, false, false };
	};
	void Keep(GloamFloorCodec::FWriter& Out) const;
	void Raise(AGloamGameMode& Mode, const TArray<FKept>& Kept);
	uint32 MarkKept() const { return static_cast<uint32>(Doings.Num()) + 16u * Scenes.Num() + 512u * Marked.Num() + (Helper.IsValid() ? 65536u : 0u); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	enum class EScene : uint8 { Crossing, Echo, Collector, Ambush, Rumour, Village };

	struct FScene
	{
		EScene What = EScene::Crossing;
		std::string Story;                          // its id; empty for an ambush that an answer has left
		GloamStoryCore::FDo Then;                   // of such an ambush
		FVector At = FVector::ZeroVector;
		float Reach = 0.f;                          // above zero: it begins when he comes this near
		float After = -1.f;                         // above zero: it begins by itself after so many seconds of play
		TWeakObjectPtr<AGloamUsable> Use;
		TArray<TWeakObjectPtr<AGloamGuest>> Folk;
		TArray<TWeakObjectPtr<AActor>> Things;
		bool bMarked = false;                       // on the map before he has seen the room
		bool bTrial = false;                        // from the console
		bool bDid = false;                          // what comes with it has been done; the answers may still be open
		bool bSpent = false;
		bool bShop = false;                         // over, but whoever sells is still there
	};

	struct FDoing
	{
		std::vector<GloamStoryCore::FDo> List;
		FVector At = FVector::ZeroVector;
		uint32 Seed = 0;
		FString Said;
		float Wait = 0.f;
	};

	AGloamGameMode* Delve() const;
	UGloamHero* Hero() const;
	const GloamStoryCore::FStory* StoryOf(const FScene& Scene) const;
	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void Forget();

	int32 Build(AGloamGameMode& Mode, EScene What, const GloamStoryCore::FStory& Story, const FVector& At);       // figures and things; the index of the scene
	void PlaceCrossing(AGloamGameMode& Mode, FName Id);
	void PlaceEcho(AGloamGameMode& Mode, FName Id);
	void PlaceCollector(AGloamGameMode& Mode);
	void PlaceRumour(AGloamGameMode& Mode);
	void ArriveHome(AGloamGameMode& Mode);

	void Used(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void Speak(int32 Index);                        // opens the talk of a scene
	FString Answered(int32 Index, const GloamStoryCore::FOffer& Offer);
	void Spoken(int32 Index, int32 Offer);          // the box has closed
	void Begins(int32 Index);                       // what needs no answer: ambush, room, price, elite, rumour
	void Ends(FScene& Scene, bool bGo, bool bAtOnce = false);        // people go, the prompt goes; things stay
	void EchoOver(const FScene& Scene);
	void SpeakCollector(int32 Index);
	void CollectorFights(int32 Index);
	void CollectorFell(AGloamCreature* Who, AActor* Causer);
	void SpeakVillage();
	void TickBadMoment(float Seconds);              // help and those who are carried off

	TArray<FScene> Scenes;
	TArray<FDoing> Doings;
	TArray<FVector> Taken;
	TArray<FVector> Marked;
	std::vector<GloamStoryCore::FOffer> Offered;    // of the talk that is open
	TWeakObjectPtr<AGloamGuest> Helper;
	FName HelperBody;
	TWeakObjectPtr<AGloamFoe> Collector;
	FDelegateHandle Ear;
	FName Help;                                     // an echo that waits for a bad moment
	int32 Carry = 0;
	int32 LateDebt = INDEX_NONE;
	float Beat = 0.f;
	float BadFor = 0.f;
	bool bSecrets = false;
	bool bChests = false;
	bool bHatch = false;
	bool bFoes = false;
};
