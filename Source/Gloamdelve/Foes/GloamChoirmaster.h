// The Choirmaster Ebb, a boss of version three. Section 7.1 of DESIGN_V3.md.
#pragma once

#include "GloamBosses.h"
#include "GloamChoirmaster.generated.h"

// He conducts, and the floor plays. Four movements; the beat quickens with each.
UCLASS()
class AGloamChoirmaster : public AGloamBoss
{
	GENERATED_BODY()

public:
	AGloamChoirmaster(const FObjectInitializer& Init = FObjectInitializer::Get());
	int32 Movement() const;                 // 0..3

protected:
	virtual void BuildBody() override;
	virtual bool PickOwn(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void FuseLanded(const FGloamFuse& Fuse) override;
	virtual void StageBegan(int32 NewStage) override;

private:
	float Beat() const;
	float ScoreLength(int32 Which) const;   // seconds from the first note to the last
	void WriteRings();
	void WriteCones();
	void WriteLines();
	void AddNote(const FVector& At, float Radius, float Delay, float Fuse, bool bQuiet);
	void AddStaff(const FVector& Middle, const FVector& Along, float Shift, float Delay);
	void CallSingers();

	float SongLeft = 0.f;                   // above zero while he sings
	float SongRest = 9.f;
	float SongFrom = 0.f;                   // his health when he began
	float SongBeat = 0.f;
	float NoteRest = 0.f;                   // two notes that land together count once
	float BeatClock = 0.f;
	int32 BeatCount = 0;
};
