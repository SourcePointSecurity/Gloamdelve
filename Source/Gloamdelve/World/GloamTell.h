// What the floor, the hero and its skills have to tell, in one line each for the places where it happens. The deeds
// themselves and who may listen: Rules/GloamDeeds.h. Everything that has to be counted before it can be told (whom one cast
// struck, whom a falling chandelier struck, how many blows the hero took from a boss) is counted here and nowhere else.
//
// Two deeds come a moment late, because their count is not known at once:
//   SkillUsed   1.5 s after the skill went off, when it is used again, or when a held one has ended.
//   PlaceUsed   when the thing has come to rest. Its Id is the name of GloamSetPieces::WorkName ("Chandelier", "Lever").
//               A lever or valve is told as well, with the foes that everything it moved has struck.
#pragma once

#include "GloamTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamTell.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamUsable;
class AGloamWizard;
struct FGloamWork;
enum class EGloamUsable : uint8;

namespace GloamTell
{
	// ---- From the game mode
	void Leaving(const UObject* WorldContext);                                     // the floor is about to be cleared: counts what still lies there
	void Arrived(const UObject* WorldContext, const FGloamFloorInfo& Info);        // a floor or the harbour is ready
	void FloorDone(const UObject* WorldContext, const FGloamFloorInfo& Info, const FGloamHeroSave& Hero);       // it lies behind the hero
	void FoeFell(const AGloamFoe& Foe, EGloamSpell Last, bool bBeast);
	void BossWoke(const UObject* WorldContext);
	void BossFell(const AGloamFoe& Foe);

	// ---- From the hero
	void HeroHurt(const AGloamWizard& Hero, float Share, bool bBlow);              // bBlow: not a tick of fire
	void SkillBegan(const UObject* WorldContext, EGloamSpell Spell);               // just before it goes off, since it strikes while it does
	void SkillFailed(const UObject* WorldContext, EGloamSpell Spell);              // it did not go off after all
	void SkillStruck(const UObject* WorldContext, EGloamSpell Spell, AGloamCreature* Victim);

	// ---- From the things in the rooms
	void Reaction(const UObject* WorldContext, FName Id, const FVector& At, int32 Reached);
	void PlaceBegan(const UObject* WorldContext, const FGloamWork& Work);          // the hero has set it off, or a thing that the hero set off
	void PlaceNotByHero(const UObject* WorldContext, const FGloamWork& Work);      // it was the boss: nothing is told
	void PlaceStruck(const UObject* WorldContext, const FGloamWork& Work, TConstArrayView<AGloamCreature*> Foes);
	void PlaceCaught(const UObject* WorldContext, const FGloamWork& Work, AGloamCreature* Foe);                // begins by itself, for things that never stop
	void Used(const AGloamUsable& Thing, EGloamUsable What);                       // the things of floor events
}

UCLASS()
class UGloamTells : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamTells* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void Flush();                                   // tells all that is still being counted, now
	void Forget();                                  // and this drops it
	void BeginSkill(EGloamSpell Spell);
	void DropSkill(EGloamSpell Spell);
	void AddStruck(EGloamSpell Spell, AGloamCreature* Victim);
	void BeginPlace(FName Id, const FVector& At, float Seconds, int32 Group, bool bHandle);
	void DropPlace(const FVector& At);
	bool IsPlaceOpen(const FVector& At) const;
	void AddPlaceStruck(const FVector& At, int32 Group, AGloamCreature* Victim);

	int32 BossBlows = 0;                            // since the boss woke
	int32 LeftBelow = 0;                            // loose things on the floor that was left last

private:
	using FStruck = TArray<TWeakObjectPtr<AGloamCreature>, TInlineAllocator<24>>;

	struct FSkillCount
	{
		EGloamSpell Spell = EGloamSpell::None;      // None: this one is free
		float Age = 0.f;
		FStruck Struck;
	};
	struct FPlaceCount
	{
		FName Id;                                   // None: free
		FVector At = FVector::ZeroVector;
		float Left = 0.f;
		int32 Group = INDEX_NONE;
		bool bHandle = false;
		FStruck Struck;
	};

	void EndSkill(FSkillCount& One);
	void EndPlace(FPlaceCount& One);

	FSkillCount Skills[8];
	FPlaceCount Places[16];
};
