#include "GloamPracticeCore.h"

#include <cmath>

namespace GloamPracticeCore
{
	namespace
	{
		constexpr double PartSeconds = static_cast<double>(BestSpan) / BestParts;
		const FRun Nothing;

		double Bigger(double A, double B) { return A > B ? A : B; }
	}

	// ---------------------------------------------------------------- One run

	float FRun::Seconds() const
	{
		if (Number == 0) { return 0.f; }
		const double Long = Last - Began;
		const double Pause = Beats > 1 ? Long / (Beats - 1) : 0.0;
		return static_cast<float>(Bigger(Long + Pause, LeastSeconds));
	}

	float FRun::PerSecond() const { return Number > 0 ? static_cast<float>(Sum) / Seconds() : 0.f; }

	float FRun::BestPerSecond() const
	{
		const float Long = Seconds();
		return Long > BestSpan ? static_cast<float>(Best) / BestSpan : PerSecond();
	}

	float FRun::ShareOf(int Skill) const
	{
		return Skill >= 0 && Skill < MostSkills && Sum > 0.0 ? static_cast<float>(BySkill[Skill] / Sum) : 0.f;
	}

	int FRun::Top(int* Out, int Room) const
	{
		int Found = 0;
		for (int Skill = 0; Skill < MostSkills; ++Skill)
		{
			if (BySkill[Skill] <= 0.f) { continue; }
			int Place = Found < Room ? Found++ : Room;
			while (Place > 0 && BySkill[Out[Place - 1]] < BySkill[Skill])
			{
				if (Place < Room) { Out[Place] = Out[Place - 1]; }
				--Place;
			}
			if (Place < Room) { Out[Place] = Skill; }
		}
		return Found;
	}

	// ---------------------------------------------------------------- The meter

	void FMeter::Clear() { *this = FMeter(); }

	void FMeter::SetTargets(FTargets Next)
	{
		if (Targets.Same(Next)) { return; }
		if (bRunning) { End(); }
		Targets = Next;
		for (FRun& Champion : Champions) { Champion = FRun(); }
	}

	void FMeter::SetBuild(int Which)
	{
		if (bRunning) { End(); }
		BuildNow = Which < 0 ? 0 : (Which >= Builds ? Builds - 1 : Which);
	}

	void FMeter::Begin(double Now)
	{
		Current = FRun();
		Current.Number = ++Number;
		Current.Build = BuildNow;
		Current.Targets = Targets;
		Current.Began = Current.Last = Now;
		for (double& Part : Parts) { Part = 0.0; }
		Rolling = 0.0;
		PartNow = static_cast<int64_t>(std::floor(Now / PartSeconds));
		bRunning = true;
	}

	void FMeter::End()
	{
		bRunning = false;
		if (Current.Sum <= 0.0) { --Number; return; }           // only blows taken: that was no run
		Runs[At] = Current;
		At = (At + 1) % KeptRuns;
		if (Count < KeptRuns) { ++Count; }
		FRun& Champion = Champions[Current.Build];
		if (Current.IsFair() && (Champion.Number == 0 || Current.PerSecond() > Champion.PerSecond())) { Champion = Current; }
	}

	void FMeter::Struck(double Now, int Skill, float Amount, float Wasted, bool bCrit, bool bOwnBlow)
	{
		if (!(Amount > 0.f)) { return; }
		if (!bRunning) { Begin(Now); }
		if (Current.Beats == 0) { Current.Began = Now; }        // a run that began with a blow taken counts from the first one given
		const float Lost = Wasted > 0.f ? (Wasted < Amount ? Wasted : Amount) : 0.f;
		const float Done = Amount - Lost;
		const int Slot = Skill > 0 && Skill < MostSkills ? Skill : 0;
		if (Current.Beats == 0 || Now - Current.Last > SameBlow) { ++Current.Beats; }
		Current.Last = Now;
		Current.Sum += Done;
		Current.Wasted += Lost;
		Current.BySkill[Slot] += Done;
		if (bOwnBlow)
		{
			++Current.Hits;
			++Current.HitsBySkill[Slot];
			Current.Crits += bCrit ? 1 : 0;
		}

		// A ring of quarters of a second: what falls out of the last five is taken off again.
		const int64_t Part = static_cast<int64_t>(std::floor(Now / PartSeconds));
		if (Part - PartNow >= BestParts) { for (double& One : Parts) { One = 0.0; } Rolling = 0.0; }
		else
		{
			for (int64_t Each = PartNow + 1; Each <= Part; ++Each)
			{
				double& Old = Parts[Each % BestParts];
				Rolling -= Old;
				Old = 0.0;
			}
		}
		PartNow = Part;
		Parts[Part % BestParts] += Done;
		Rolling += Done;
		Current.Best = Bigger(Current.Best, Rolling);
	}

	void FMeter::Fell(double Now) { if (bRunning) { ++Current.Falls; Current.Last = Bigger(Current.Last, Now); } }
	void FMeter::Opened(double) { if (bRunning) { ++Current.Openings; } }

	void FMeter::Took(double Now, float Amount, bool bDeadly)
	{
		if (!bRunning) { Begin(Now); }
		++Current.BlowsTaken;
		Current.Taken += Amount;
		Current.Deaths += bDeadly ? 1 : 0;
	}

	bool FMeter::Step(double Now)
	{
		if (!bRunning || Now - Current.Last < QuietEnds) { return false; }
		const bool bCounts = Current.Sum > 0.0;
		End();
		return bCounts;
	}

	const FRun& FMeter::Kept(int Back) const
	{
		return Back >= 0 && Back < Count ? Runs[(At - 1 - Back + 2 * KeptRuns) % KeptRuns] : Nothing;
	}

	const FRun* FMeter::BestOf(int Which) const
	{
		return Which >= 0 && Which < Builds && Champions[Which].Number > 0 ? &Champions[Which] : nullptr;
	}

	bool FMeter::Compare(int& OutBetter, int& OutOther, float& OutMore) const
	{
		int First = -1;
		int Second = -1;
		for (int Which = 0; Which < Builds; ++Which)
		{
			if (Champions[Which].Number == 0) { continue; }
			const float Here = Champions[Which].PerSecond();
			if (First < 0 || Here > Champions[First].PerSecond()) { Second = First; First = Which; }
			else if (Second < 0 || Here > Champions[Second].PerSecond()) { Second = Which; }
		}
		if (Second < 0 || Champions[Second].PerSecond() <= 0.f) { return false; }
		OutBetter = First;
		OutOther = Second;
		OutMore = Champions[First].PerSecond() / Champions[Second].PerSecond() - 1.f;
		return true;
	}

	// ---------------------------------------------------------------- Places

	FSpot MiddleOf(EDummy Which)
	{
		switch (Which)
		{
		case EDummy::Crowd: return { -350.f, 1150.f };          // left in the picture
		case EDummy::Large: return { 1000.f, 1000.f };          // at the back, before the sign
		default:            return { 1150.f, -350.f };          // right
		}
	}

	FSpot CrowdSpot(int Index, int Size)
	{
		const FSpot Middle = MiddleOf(EDummy::Crowd);
		if (Index <= 0) { return Middle; }
		const int Inner = Size - 1 < 5 ? Size - 1 : 5;
		const bool bInner = Index <= Inner;
		const int Round = bInner ? Inner : Size - 1 - Inner;
		const int Place = bInner ? Index - 1 : Index - 1 - Inner;
		const float Turn = 6.2831853f * (static_cast<float>(Place) + (bInner ? 0.f : 0.5f)) / static_cast<float>(Round > 0 ? Round : 1);
		const float Out = bInner ? 150.f : 300.f;
		return { Middle.X + Out * std::cos(Turn), Middle.Y + Out * std::sin(Turn) };
	}

	const char* StateName(EState State)
	{
		switch (State)
		{
		case EState::Wet:   return "Wet";
		case EState::Oiled: return "Among oil";
		case EState::Cold:  return "Cold";
		default:            return "Plain";
		}
	}

	float WalkOut(float Radius) { return (Radius + 32.f) / 500.f; }
}
