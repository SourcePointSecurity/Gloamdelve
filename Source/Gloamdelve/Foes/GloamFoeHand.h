// What the foes of round four share: a hand that may touch the inner side of another foe, the bonds that slow the hero down,
// bodies that take their new parts as soon as those are imported, and things that fly in a high curve.
#pragma once

#include "GloamFoe.h"

class AGloamBrain;
class AGloamWizard;
class UGloamPuppet;
class UGloamTraits;
class UStaticMeshComponent;

// A friend of AGloamFoe. A warden, a dancer or an elite's trait has to deal with other foes than itself.
struct FGloamFoeHand
{
	static AGloamBrain* Brain(const AGloamFoe& Foe);
	static UGloamTraits* Traits(const AGloamFoe& Foe);
	static const GloamElements::FPrimer& ReactionWindow(const AGloamFoe& Foe) { return Foe.Primer; }
	static void Stagger(AGloamFoe& Foe, float Seconds, bool bForce = false);
	static void Hasten(AGloamFoe& Foe, float Share, float Seconds);
	static void Say(AGloamFoe& Foe, EGloamVoice What);
	static void Act(AGloamFoe& Foe, EGloamAct What, float Seconds, float Strike);
	static void Hush(AGloamFoe& Foe);                          // it does not call its neighbours
	static void WakeQuietly(AGloamFoe& Foe, float Quiet);      // what AGloamFoe::WokeUp does, without a sound and without calling anybody
	static void NextIdle(AGloamFoe& Foe, float Seconds);       // until it makes a sound of its own accord
	static bool IsBusy(const AGloamFoe& Foe);                  // in the middle of an attack, or staggered
};

// Things that hold the hero back without rooting him: snares, sighs and whatever clings to him. One hero, so there is one list.
namespace GloamHeroBonds
{
	inline constexpr float ClingShare = 0.15f;                 // slower by this for each that clings
	inline constexpr int32 MostClinging = 3;
	inline constexpr float LeastSpeed = 0.35f;                 // together they never hold him tighter than this

	float ShareOf(float Slowness, int32 Clinging);                 // the rule alone, for the tests
	float SpeedShare(const AGloamWizard& Hero);                // AGloamWizard::RefreshSpeed multiplies with it
	void Slow(AGloamWizard& Hero, float Share, float Seconds); // the strongest one counts
	bool Cling(AGloamWizard& Hero, AGloamFoe& Who);            // false when he has as many as he can carry
	void LetGo(const AGloamFoe& Who);
	int32 NumClinging(const AGloamWizard& Hero);
	void DodgeBegan(AGloamWizard& Hero);                       // everything that clings is thrown off
}

namespace GloamFolk4
{
	// True when the mesh has been imported, also in its detailed form alone.
	bool HasArt(const UObject* WorldContext, FName Mesh);

	// The new part exactly on its joint, or, as long as there is none, an old one that sits as OldAt says.
	UStaticMeshComponent* Piece(UGloamPuppet& Puppet, FName Joint, FName Mesh, bool bMirrorY, FName OldMesh, const FTransform& OldAt = FTransform::Identity);

	// A mesh that belongs to the foe but lies or flies by itself. Hidden at first.
	UStaticMeshComponent* Loose(AGloamFoe& Foe, FName Mesh, FName OldMesh = NAME_None);

	// Up and down again between two points of the floor. Share 0..1.
	FVector OnCurve(const FVector& From, const FVector& To, float Share, float Height);

	FName Look(const TCHAR* Mesh, TCHAR Letter);               // SM_Lamprey_Body + B
}

// A mark on the floor that runs on its own clock and not on the brain's: it can be taken back, and it says once when it is over.
struct FGloamOwnMark
{
	FVector At = FVector::ZeroVector;
	float Left = 0.f;                                          // above zero while it runs

	void Circle(const AGloamFoe& Foe, const FVector& Middle, float Radius, float Seconds);
	void Line(const AGloamFoe& Foe, const FVector& From, const FVector& To, float Width, float Seconds);
	bool Step(float DeltaTime, const UObject* WorldContext);                                // true in the moment it is over
	void Cancel(const UObject* WorldContext);
	bool IsOn() const { return Left > 0.f; }

private:
	int32 Handle = 0;
};
