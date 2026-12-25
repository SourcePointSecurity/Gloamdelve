#include "GloamReactions.h"

#include "HAL/IConsoleManager.h"

namespace GloamReactionsLocal
{
	TAutoConsoleVariable<int32> TrialSwitch(TEXT("Gloam.Trial.Reactions"), 1,
		TEXT("1: brine makes foes wet, and volt on a wet foe leaps through everything wet. 0: as in round three"));

	TArray<GloamReactions::FRow> MakeTable()
	{
		using namespace GloamReactions;
		TArray<FRow> List;

		// The first row whose handler does something wins, so the strongest reaction stands first.
		FRow& Shock = List.AddDefaulted_GetRef();
		Shock.Reaction = EGloamReaction::Shock;
		Shock.Strikes = EGloamElement::Volt;
		Shock.Needs = Wet;
		Shock.Share = 0.6f;
		Shock.Least = 0.5f;
		Shock.Most = 1.5f;
		Shock.Rest = 1.f;
		Shock.Reach = 1800.f;
		Shock.BodyGap = 420.f;
		Shock.GroundGap = 150.f;
		Shock.StepSeconds = 0.08f;
		Shock.BodyKeep = 0.85f;
		Shock.GroundKeep = 0.95f;
		Shock.Weakest = 0.35f;
		Shock.MostJumps = 24;
		Shock.MostIdle = 6;

		// Waiting for their handlers. The numbers belong to whoever writes those.
		FRow& Steam = List.AddDefaulted_GetRef();
		Steam.Reaction = EGloamReaction::Steam;
		Steam.Strikes = EGloamElement::Ember;
		Steam.Needs = Chilled;
		Steam.bBlowOnly = true;

		FRow& Explosion = List.AddDefaulted_GetRef();
		Explosion.Reaction = EGloamReaction::Explosion;
		Explosion.Strikes = EGloamElement::Volt;
		Explosion.Needs = Scorched;
		return List;
	}

	const TArray<GloamReactions::FRow>& Rows()
	{
		static const TArray<GloamReactions::FRow> Made = MakeTable();
		return Made;
	}
}

bool GloamReactions::IsOn() { return GloamReactionsLocal::TrialSwitch.GetValueOnGameThread() != 0; }

TConstArrayView<GloamReactions::FRow> GloamReactions::Table() { return GloamReactionsLocal::Rows(); }

const GloamReactions::FRow& GloamReactions::RowOf(EGloamReaction Reaction)
{
	const TArray<FRow>& List = GloamReactionsLocal::Rows();
	for (const FRow& Row : List)
	{
		if (Row.Reaction == Reaction) { return Row; }
	}
	return List[0];
}

bool GloamReactions::Answers(const FRow& Row, EGloamElement Strikes, uint8 States, bool bBlow)
{
	return Row.Strikes == Strikes && Row.Needs != Dry && (States & Row.Needs) == Row.Needs && (bBlow || !Row.bBlowOnly);
}

double GloamReactions::Gap(const FNode& A, const FNode& B)
{
	const double X = FMath::Max(FMath::Abs(A.At.X - B.At.X) - A.Half - B.Half, 0.0);
	const double Y = FMath::Max(FMath::Abs(A.At.Y - B.At.Y) - A.Half - B.Half, 0.0);
	return FMath::Max(FMath::Sqrt(X * X + Y * Y) - A.Round - B.Round, 0.0);
}

bool GloamReactions::Links(const FNode& A, const FNode& B, const FRow& Row)
{
	const double Between = Gap(A, B);
	if (A.bBody && B.bBody) { return Between <= Row.BodyGap; }
	if (A.Half > 0.f && B.Half > 0.f)
	{
		// Two cells of water: only side by side. At a corner there may be a wall on either hand.
		const double Aside = FMath::Min(FMath::Abs(A.At.X - B.At.X), FMath::Abs(A.At.Y - B.At.Y));
		return Between <= 1.0 && Aside <= 1.0;
	}
	return Between <= Row.GroundGap;
}

FVector2D GloamReactions::Nearest(const FNode& Ground, const FVector2D& To)
{
	const FVector2D Square(FMath::Clamp(To.X, Ground.At.X - Ground.Half, Ground.At.X + Ground.Half),
		FMath::Clamp(To.Y, Ground.At.Y - Ground.Half, Ground.At.Y + Ground.Half));
	const FVector2D Out = To - Square;
	const double Far = Out.Size();
	return Far <= Ground.Round || Far < UE_KINDA_SMALL_NUMBER ? To : Square + Out * (Ground.Round / Far);
}

TArray<GloamReactions::FStep> GloamReactions::Spread(TConstArrayView<FNode> Nodes, int32 Start, const FRow& Row,
	TFunctionRef<bool(int32, int32)> MayPass)
{
	TArray<FStep> Found;
	if (!Nodes.IsValidIndex(Start)) { return Found; }

	// Everything that can be reached, nearest steps first.
	TArray<bool> Known;
	Known.Init(false, Nodes.Num());
	Known[Start] = true;
	Found.AddDefaulted_GetRef().Node = Start;
	struct FNear
	{
		double Far = 0.0;
		int32 Node = 0;
	};
	TArray<FNear> Near;
	const double Limit = FMath::Square(static_cast<double>(Row.Reach));
	for (int32 Index = 0; Index < Found.Num(); ++Index)
	{
		const FStep Here = Found[Index];            // a copy: the list grows
		Near.Reset();
		for (int32 Other = 0; Other < Nodes.Num(); ++Other)
		{
			if (Known[Other] || FVector2D::DistSquared(Nodes[Start].At, Nodes[Other].At) > Limit) { continue; }
			if (!Links(Nodes[Here.Node], Nodes[Other], Row)) { continue; }
			FNear& One = Near.AddDefaulted_GetRef();
			One.Far = FVector2D::DistSquared(Nodes[Here.Node].At, Nodes[Other].At);
			One.Node = Other;
		}
		Near.Sort([](const FNear& A, const FNear& B) { return A.Far < B.Far || (A.Far == B.Far && A.Node < B.Node); });
		for (const FNear& One : Near)
		{
			if (!MayPass(Here.Node, One.Node)) { continue; }
			Known[One.Node] = true;
			FStep& Made = Found.AddDefaulted_GetRef();
			Made.Node = One.Node;
			Made.From = Index;
			Made.Step = Here.Step + 1;
			Made.Strength = FMath::Max(Here.Strength * (Nodes[One.Node].bBody ? Row.BodyKeep : Row.GroundKeep), Row.Weakest);
		}
	}

	// The jumps go to foes first, each with the way that leads to it.
	TArray<bool> Kept;
	Kept.Init(false, Found.Num());
	Kept[0] = true;
	int32 Used = 0;
	for (int32 Index = 1; Index < Found.Num(); ++Index)
	{
		if (Kept[Index] || !Nodes[Found[Index].Node].bBody) { continue; }
		int32 Cost = 0;
		for (int32 Up = Index; !Kept[Up]; Up = Found[Up].From) { ++Cost; }
		if (Used + Cost > Row.MostJumps) { continue; }
		for (int32 Up = Index; !Kept[Up]; Up = Found[Up].From) { Kept[Up] = true; }
		Used += Cost;
	}
	if (Used > 0)
	{
		int32 Idle = 0;
		for (int32 Index = 1; Index < Found.Num() && Used < Row.MostJumps && Idle < Row.MostIdle; ++Index)
		{
			if (Kept[Index] || Nodes[Found[Index].Node].bBody || !Kept[Found[Index].From]) { continue; }
			Kept[Index] = true;
			++Used;
			++Idle;
		}
	}

	TArray<int32> Places;
	Places.Init(INDEX_NONE, Found.Num());
	TArray<FStep> Out;
	for (int32 Index = 0; Index < Found.Num(); ++Index)
	{
		if (!Kept[Index]) { continue; }
		Places[Index] = Out.Num();
		FStep& Made = Out.Add_GetRef(Found[Index]);
		Made.From = Made.From == INDEX_NONE ? INDEX_NONE : Places[Made.From];
	}
	return Out;
}
